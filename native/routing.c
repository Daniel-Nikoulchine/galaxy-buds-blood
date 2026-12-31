#define _GNU_SOURCE
#include <pipewire/pipewire.h>
#include <glib.h>

#define FUNCTIONS(X) \
  X(pw_context_connect) \
  X(pw_context_destroy) \
  X(pw_context_new) \
  X(pw_core_disconnect) \
  X(pw_init) \
  X(pw_main_loop_destroy) \
  X(pw_main_loop_get_loop) \
  X(pw_main_loop_new) \
  X(pw_main_loop_quit) \
  X(pw_main_loop_run) \
  X(pw_proxy_destroy) \
  X(pw_proxy_get_bound_id)
#define LIBRARY "libpipewire-0.3.so.0"
#include "optional.h"
// Each operation uses a private loop. Wait for the server to acknowledge
// the link before removing any part of the old audio path.
struct Change {
  struct pw_main_loop *loop;
  int seq;
  bool done, failed;
  uint32_t source, sink, link;
};

static void done(void *data, uint32_t id, int seq) {
  struct Change *c = data;
  if (id == PW_ID_CORE && seq == c->seq) {
    c->done = true;
    api.pw_main_loop_quit(c->loop);
  }
}

static void failure(void *data, uint32_t id, int seq, int res, const char *message) {
  (void)id; (void)seq; (void)res; (void)message;
  struct Change *c = data;
  c->failed = true;
  api.pw_main_loop_quit(c->loop);
}

static void timeout(void *data, uint64_t count) {
  (void)count;
  api.pw_main_loop_quit(((struct Change *)data)->loop);
}

static void found(void *data, uint32_t id, uint32_t permissions, const char *type,
                  uint32_t version, const struct spa_dict *props) {
  (void)permissions; (void)version;
  struct Change *c = data;
  if (!props || strcmp(type, PW_TYPE_INTERFACE_Link)) return;
  const char *out = spa_dict_lookup(props, PW_KEY_LINK_OUTPUT_PORT);
  const char *in = spa_dict_lookup(props, PW_KEY_LINK_INPUT_PORT);
  if (out && in && g_ascii_strtoull(out, NULL, 10) == c->source &&
      g_ascii_strtoull(in, NULL, 10) == c->sink) c->link = id;
}

static bool sync_change(struct Change *c, struct pw_core *core) {
  c->done = false;
  c->seq = pw_core_sync(core, PW_ID_CORE, 0);
  return c->seq >= 0 && api.pw_main_loop_run(c->loop) >= 0 && c->done && !c->failed;
}

int buds_route_link(uint32_t source, uint32_t sink, int remove_link) {
  static const struct pw_core_events events = {
    PW_VERSION_CORE_EVENTS, .done = done, .error = failure
  };
  static const struct pw_registry_events registry_events = {
    PW_VERSION_REGISTRY_EVENTS, .global = found
  };
  struct spa_hook hook = {}, watcher = {};
  struct Change c = {.source = source, .sink = sink, .link = PW_ID_ANY};
  if (!available()) return -1;
  api.pw_init(NULL, NULL);
  c.loop = api.pw_main_loop_new(NULL);
  if (!c.loop) return -1;
  struct pw_loop *loop = api.pw_main_loop_get_loop(c.loop);
  struct pw_context *ctx = api.pw_context_new(loop, NULL, 0);
  struct pw_core *core = ctx ? api.pw_context_connect(ctx, NULL, 0) : NULL;
  int result = -1;
  if (core) {
    struct spa_source *timer = pw_loop_add_timer(loop, timeout, &c);
    struct timespec limit = {.tv_sec = 1};
    pw_core_add_listener(core, &hook, &events, &c);
    if (timer && pw_loop_update_timer(loop, timer, &limit, NULL, false) >= 0) {
      result = 0;
      if (remove_link) {
        struct pw_registry *reg = pw_core_get_registry(core, PW_VERSION_REGISTRY, 0);
        if (reg) {
          pw_registry_add_listener(reg, &watcher, &registry_events, &c);
          if (sync_change(&c, core) && c.link != PW_ID_ANY &&
              pw_registry_destroy(reg, c.link) >= 0) result = sync_change(&c, core);
          api.pw_proxy_destroy((struct pw_proxy *)reg);
        }
      } else {
        char from[16], to[16];
        g_snprintf(from, sizeof from, "%u", source);
        g_snprintf(to, sizeof to, "%u", sink);
        struct spa_dict_item items[] = {
          SPA_DICT_ITEM_INIT(PW_KEY_LINK_OUTPUT_PORT, from),
          SPA_DICT_ITEM_INIT(PW_KEY_LINK_INPUT_PORT, to),
          SPA_DICT_ITEM_INIT(PW_KEY_OBJECT_LINGER, "true")
        };
        struct spa_dict props = SPA_DICT_INIT_ARRAY(items);
        struct pw_proxy *link = pw_core_create_object(core, "link-factory",
            PW_TYPE_INTERFACE_Link, PW_VERSION_LINK, &props, 0);
        if (link) {
          result = sync_change(&c, core) && api.pw_proxy_get_bound_id(link) != PW_ID_ANY;
          api.pw_proxy_destroy(link);
        }
      }
    }
    if (timer) pw_loop_destroy_source(loop, timer);
    api.pw_core_disconnect(core);
  }
  if (ctx) api.pw_context_destroy(ctx);
  api.pw_main_loop_destroy(c.loop);
  return result;
}
