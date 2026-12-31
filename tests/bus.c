// Theme, media keys and file dialogs against a portal and players of our own.
#include "../native/app.h"
#include <assert.h>
#include <string.h>

void buds_watch_scheme(void);
int buds_system_dark(void);
void media(const char *method);
static int theme, updates;
int buds_abi_pref(const char *key) { assert(!strcmp(key, "systemdark")); return theme; }
void buds_abi_pref_set(const char *key, int value) { assert(!strcmp(key, "systemdark")); theme = value; }
const char *buds_text(const char *text) { return text; }
static GData *store;
uintptr_t buds_store_get(const char *key) { return (uintptr_t)g_datalist_get_data(&store, key); }
void buds_store_set(const char *key, uintptr_t value) { g_datalist_set_data(&store, key, (gpointer)value); }
uintptr_t buds_bus_get(int type, uintptr_t cancel, uintptr_t error) {
  (void)cancel; (void)error;
  return (uintptr_t)g_bus_get_sync(type, NULL, NULL);
}
void desktop_event(int code) { assert(code == -10); ++updates; }

static GDBusMethodInvocation *pending;
static void read_scheme(GDBusConnection *bus, const char *sender, const char *path,
                        const char *iface, const char *method, GVariant *args,
                        GDBusMethodInvocation *invocation, gpointer data) {
  (void)bus; (void)sender; (void)path; (void)iface; (void)args; (void)data;
  assert(g_str_equal(method, "Read"));
  pending = invocation;
}
static void spin(int ms) {
  gint64 end = g_get_monotonic_time() + ms * 1000;
  while (g_get_monotonic_time() < end) {
    g_main_context_iteration(NULL, FALSE);
    g_usleep(500);
  }
}

// File dialogs
void buds_file_dialog(const char *command, size_t length, int save, const char *name, size_t size);
static int results, last_state;
static char last_command[64], last_path[256];
void buds_file_result(const char *command, size_t length, int state, const char *path, size_t size) {
  ++results;
  last_state = state;
  g_snprintf(last_command, sizeof last_command, "%.*s", (int)length, command);
  g_snprintf(last_path, sizeof last_path, "%.*s", (int)size, path);
}
static GDBusConnection *portal_bus;
static char request[256], asked[32], title[32], suggested[64];
static gboolean early, refuse;
static void respond(guint code, const char *uri) {
  GVariantBuilder values;
  g_variant_builder_init(&values, G_VARIANT_TYPE("a{sv}"));
  if (uri) {
    const char *uris[] = {uri, NULL};
    g_variant_builder_add(&values, "{sv}", "uris", g_variant_new_strv(uris, -1));
  }
  assert(g_dbus_connection_emit_signal(portal_bus, NULL, request, "org.freedesktop.portal.Request", "Response",
                                       g_variant_new("(ua{sv})", code, &values), NULL));
}
static void choose(GDBusConnection *bus, const char *sender, const char *path, const char *iface,
                   const char *method, GVariant *args, GDBusMethodInvocation *invocation, gpointer data) {
  (void)bus; (void)path; (void)iface; (void)data;
  g_autoptr(GVariant) options = NULL;
  const char *parent, *text, *token, *name = "";
  g_variant_get(args, "(&s&s@a{sv})", &parent, &text, &options);
  assert(!*parent && g_variant_lookup(options, "handle_token", "&s", &token));
  g_variant_lookup(options, "current_name", "&s", &name);
  g_strlcpy(asked, method, sizeof asked);
  g_strlcpy(title, text, sizeof title);
  g_strlcpy(suggested, name, sizeof suggested);
  g_autofree char *me = g_strdelimit(g_strdup(sender + 1), ".", '_');
  g_snprintf(request, sizeof request, "/org/freedesktop/portal/desktop/request/%s/%s", me, token);
  if (refuse) {
    g_dbus_method_invocation_return_dbus_error(invocation, "org.test.Refused", "no");
    return;
  }
  if (early) respond(0, "file:///tmp/early");
  g_dbus_method_invocation_return_value(invocation, g_variant_new("(o)", request));
}
static void dialogs(GDBusConnection *bus) {
  portal_bus = bus;
  g_autoptr(GDBusNodeInfo) node = g_dbus_node_info_new_for_xml(
      "<node><interface name='org.freedesktop.portal.FileChooser'><method name='OpenFile'>"
      "<arg type='s' direction='in'/><arg type='s' direction='in'/><arg type='a{sv}' direction='in'/>"
      "<arg type='o' direction='out'/></method><method name='SaveFile'>"
      "<arg type='s' direction='in'/><arg type='s' direction='in'/><arg type='a{sv}' direction='in'/>"
      "<arg type='o' direction='out'/></method></interface></node>", NULL);
  static const GDBusInterfaceVTable table = {.method_call = choose};
  assert(g_dbus_connection_register_object(bus, "/org/freedesktop/portal/desktop", node->interfaces[0], &table, NULL, NULL, NULL));
  buds_file_dialog("job-1xx", 5, 1, "log.txtyy", 7);
  spin(100);
  assert(!strcmp(asked, "SaveFile") && !strcmp(title, "Save as …") && !strcmp(suggested, "log.txt") && !results);
  respond(0, "file:///tmp/a%20b%C3%A4");
  spin(100);
  assert(results == 1 && last_state == 1 && !strcmp(last_command, "job-1") && !strcmp(last_path, "/tmp/a b\xc3\xa4"));
  respond(0, "file:///tmp/again");
  spin(100);
  assert(results == 1);
  // Two at once: each answer finds its own request.
  buds_file_dialog("one", 3, 0, "", 0);
  spin(50);
  char first[256];
  g_strlcpy(first, request, sizeof first);
  assert(!strcmp(asked, "OpenFile") && !strcmp(title, "Open …") && !*suggested);
  buds_file_dialog("two", 3, 0, "", 0);
  spin(50);
  assert(strcmp(first, request));
  respond(1, NULL);
  spin(50);
  assert(results == 2 && last_state == 0 && !strcmp(last_command, "two") && !*last_path);
  g_strlcpy(request, first, sizeof request);
  respond(0, "file:///tmp/%FF");
  spin(50);
  assert(results == 3 && last_state == 1 && !strcmp(last_command, "one") && !strcmp(last_path, "/tmp/\xff"));
  // The answer may overtake the reply to the call.
  early = TRUE;
  buds_file_dialog("early", 5, 0, "", 0);
  spin(100);
  assert(results == 4 && last_state == 1 && !strcmp(last_path, "/tmp/early"));
  early = FALSE;
  refuse = TRUE;
  buds_file_dialog("refused", 7, 0, "", 0);
  spin(100);
  assert(results == 5 && last_state == -1 && !strcmp(last_command, "refused"));
}

// Media keys
typedef struct { const char *status; char keys[128]; GDBusConnection *bus; gboolean hang; } Player;
static void press(GDBusConnection *bus, const char *sender, const char *path, const char *iface,
                  const char *method, GVariant *args, GDBusMethodInvocation *invocation, gpointer data) {
  (void)bus; (void)sender; (void)path; (void)iface;
  Player *player = data;
  if (!strcmp(method, "Get")) {
    const char *of, *name;
    g_variant_get(args, "(&s&s)", &of, &name);
    assert(!strcmp(of, "org.mpris.MediaPlayer2.Player") && !strcmp(name, "PlaybackStatus"));
    if (player->hang) { g_object_unref(invocation); return; }
    g_dbus_method_invocation_return_value(invocation, g_variant_new("(v)", g_variant_new_string(player->status)));
    return;
  }
  g_strlcat(player->keys, method, sizeof player->keys);
  g_strlcat(player->keys, " ", sizeof player->keys);
  if (!strcmp(method, "Pause")) player->status = "Paused";
  if (!strcmp(method, "Play")) player->status = "Playing";
  g_dbus_method_invocation_return_value(invocation, NULL);
}
static GDBusConnection *connection(void) {
  g_autofree char *address = g_dbus_address_get_for_bus_sync(G_BUS_TYPE_SESSION, NULL, NULL);
  GDBusConnection *bus = g_dbus_connection_new_for_address_sync(address,
      G_DBUS_CONNECTION_FLAGS_AUTHENTICATION_CLIENT | G_DBUS_CONNECTION_FLAGS_MESSAGE_BUS_CONNECTION, NULL, NULL, NULL);
  assert(bus);
  return bus;
}
static void player(Player *p, const char *name) {
  static GDBusNodeInfo *node;
  if (!node) node = g_dbus_node_info_new_for_xml(
      "<node><interface name='org.mpris.MediaPlayer2.Player'><method name='Play'/><method name='Pause'/>"
      "<method name='PlayPause'/><method name='Next'/></interface>"
      "<interface name='org.freedesktop.DBus.Properties'><method name='Get'><arg type='s' direction='in'/>"
      "<arg type='s' direction='in'/><arg type='v' direction='out'/></method></interface></node>", NULL);
  static const GDBusInterfaceVTable table = {.method_call = press};
  p->bus = connection();
  // Without this GDBus answers Properties calls itself.
  for (int i = 0; i < 2; i++)
    assert(g_dbus_connection_register_object(p->bus, "/org/mpris/MediaPlayer2", node->interfaces[i], &table, p, NULL, NULL));
  g_autoptr(GVariant) reply = g_dbus_connection_call_sync(p->bus, "org.freedesktop.DBus", "/org/freedesktop/DBus",
      "org.freedesktop.DBus", "RequestName", g_variant_new("(su)", name, 4u), G_VARIANT_TYPE("(u)"), 0, 1000, NULL, NULL);
  assert(reply);
}
static void keys(void) {
  media("Next");  // nobody is there
  spin(100);
  static Player a = {.status = "Playing"}, b = {.status = "Paused"};
  player(&a, "org.mpris.MediaPlayer2.a");
  player(&b, "org.mpris.MediaPlayer2.b");
  media("Play");  // already playing
  media("Next");
  media("Pause");
  spin(200);
  assert(!strcmp(a.keys, "Next Pause ") && !*b.keys);
  b.status = "Playing";
  media("Pause");
  spin(100);
  assert(!strcmp(a.keys, "Next Pause ") && !strcmp(b.keys, "Pause "));
  // Nobody plays: the one paused last goes on.
  media("Pause");
  media("Play");
  spin(200);
  assert(!strcmp(a.keys, "Next Pause ") && !strcmp(b.keys, "Pause Play "));
  // A player that never answers holds a key up only briefly.
  a.hang = TRUE;
  media("Next");
  spin(600);
  assert(!strcmp(b.keys, "Pause Play Next "));
}

int main(void) {
  g_autoptr(GDBusConnection) bus = g_bus_get_sync(G_BUS_TYPE_SESSION, NULL, NULL);
  assert(bus);
  const char *path = "/org/freedesktop/portal/desktop";
  const char *iface = "org.freedesktop.portal.Settings";
  g_autoptr(GDBusNodeInfo) node = g_dbus_node_info_new_for_xml(
      "<node><interface name='org.freedesktop.portal.Settings'><method name='Read'>"
      "<arg type='s' direction='in'/><arg type='s' direction='in'/>"
      "<arg type='v' direction='out'/></method></interface></node>", NULL);
  static const GDBusInterfaceVTable table = {.method_call = read_scheme};
  assert(g_dbus_connection_register_object(bus, path, node->interfaces[0], &table, NULL, NULL, NULL));
  g_autoptr(GVariant) name = g_dbus_connection_call_sync(bus, "org.freedesktop.DBus",
      "/org/freedesktop/DBus", "org.freedesktop.DBus", "RequestName",
      g_variant_new("(su)", "org.freedesktop.portal.Desktop", 4u),
      G_VARIANT_TYPE("(u)"), 0, 1000, NULL, NULL);
  assert(name);
  buds_watch_scheme();
  gint64 start = g_get_monotonic_time();
  assert(buds_system_dark());
  gint64 elapsed = g_get_monotonic_time() - start;
  g_print("Initial theme read: %" G_GINT64_FORMAT " us\n", elapsed);
  assert(elapsed < 250000);
  spin(150);
  assert(pending);
  g_dbus_connection_emit_signal(bus, NULL, path, iface, "SettingChanged",
      g_variant_new("(ssv)", "org.freedesktop.appearance", "color-scheme", g_variant_new_uint32(2)), NULL);
  spin(100);
  assert(!buds_system_dark() && updates == 1);
  // A stale dark read cannot overwrite the more recent light signal.
  g_dbus_method_invocation_return_value(pending, g_variant_new("(v)", g_variant_new_uint32(1)));
  spin(100);
  assert(!buds_system_dark() && updates == 1);
  dialogs(bus);
  keys();
}
