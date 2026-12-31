#include "app.h"
#include "images.h"
#include <fcntl.h>
#include <glib/gstdio.h>
#include <string.h>

// Thin C bridge kept for:
//   * C callers whose symbol names are not part of package ffi.symbols
//   * varargs / pointer-to-out-parameter GLib APIs
//   * embedded device artwork generated into images.h
// The window, drawing, dialogs and event logic live in src/pane.blood and src/window.blood.

// Keep one reference so a simultaneous action and timeout are safe to inspect.
static gboolean expire(gpointer unused) {
  (void)unused;
  return G_SOURCE_REMOVE;
}
GSource *buds_timer(unsigned interval) {
  GSource *source = g_timeout_source_new(interval);
  g_source_set_callback(source, expire, NULL, NULL);
  g_source_attach(source, NULL);
  return source;
}

int buds_pref(const char *key) { return pref(key); }
void buds_pref_set(const char *key, int value) { pref_set(key, value); }

// Artwork lookup. Device bitmaps stay in images.h; the two line drawings are
// embedded here only because Blood has no #embed directive.
int buds_picture_index(int id, int product) {
  if (id < 0)
    return (unsigned)product < G_N_ELEMENTS(default_picture) ? default_picture[product] - 1 : -1;
  unsigned offset = (unsigned)id - FIRST_PICTURE_ID;
  if (offset >= G_N_ELEMENTS(picture_by_id)) return -1;
  int i = picture_by_id[offset] - 1;
  return i >= 0 && pictures[i].model == product ? i : -1;
}
int buds_picture_count(void) { return (int)G_N_ELEMENTS(pictures); }
int buds_picture_id(int i) { return pictures[i].id; }
int buds_picture_model(int i) { return pictures[i].model; }
int buds_picture_standard(int i) { return pictures[i].standard ? 1 : 0; }
const char *buds_picture_name(int i) { return pictures[i].name; }
uintptr_t buds_picture_data(int i, int right) {
  return (uintptr_t)pictures[i].data[right ? 1 : 0];
}
size_t buds_picture_size(int i, int right) {
  return pictures[i].size[right ? 1 : 0];
}

static const unsigned char beans_0[] = {
#embed "../assets/line/left_beans.png"
};
static const unsigned char beans_1[] = {
#embed "../assets/line/right_beans.png"
};
static const unsigned char pro_0[] = {
#embed "../assets/line/left_pro.png"
};
static const unsigned char pro_1[] = {
#embed "../assets/line/right_pro.png"
};
uintptr_t buds_lineart_data(int live, int right) {
  if (live) return (uintptr_t)(right ? beans_1 : beans_0);
  return (uintptr_t)(right ? pro_1 : pro_0);
}
size_t buds_lineart_size(int live, int right) {
  if (live) return right ? sizeof beans_1 : sizeof beans_0;
  return right ? sizeof pro_1 : sizeof pro_0;
}

// Subprocess helpers: GError** and argv arrays cannot be expressed in the
// direct FFI surface without raw pointer dereferences.
static void copy_error(char *out, size_t cap, GError *error,
                       const char *fallback) {
  if (cap)
    g_strlcpy(out, error && error->message ? error->message : fallback, cap);
}
uintptr_t buds_spawn_log(const char *exe, const char *device, int coredump,
                         int fd, char *err, size_t cap) {
  if (cap) err[0] = 0;
  g_autoptr(GError) error = NULL;
  g_autoptr(GSubprocessLauncher) launcher =
      g_subprocess_launcher_new(G_SUBPROCESS_FLAGS_STDERR_PIPE);
  g_subprocess_launcher_take_stdout_fd(launcher, fd);
  GSubprocess *child = g_subprocess_launcher_spawn(
      launcher, &error, exe, "--device", device,
      coredump ? "--coredump" : "--trace", NULL);
  if (!child)
    copy_error(err, cap, error, "");
  return (uintptr_t)child;
}
uintptr_t buds_spawn_job(const char *exe, int operation, const char *device,
                         const char *value, char *err, size_t cap) {
  if (cap) err[0] = 0;
  const char *args[7] = {exe, "--device", device, "--rename", value, NULL,
                         NULL};
  if (operation == 1) {
    args[1] = "--firmware";
    args[2] = value;
    args[3] = NULL;
  } else if (operation != 0) {
    args[3] = "--flash";
    args[4] = value;
    args[5] = "--confirm";
  }
  g_autoptr(GError) error = NULL;
  GSubprocess *child = g_subprocess_newv(
      args,
      G_SUBPROCESS_FLAGS_STDOUT_PIPE | G_SUBPROCESS_FLAGS_STDERR_PIPE,
      &error);
  if (!child)
    copy_error(err, cap, error, "");
  return (uintptr_t)child;
}
int buds_communicate_finish(uintptr_t child, uintptr_t result, int with_out,
                            char *out, size_t outcap, char *err, size_t errcap,
                            char *fail, size_t failcap) {
  if (outcap) out[0] = 0;
  if (errcap) err[0] = 0;
  if (failcap) fail[0] = 0;
  char *stdout_buf = NULL, *stderr_buf = NULL;
  GError *error = NULL;
  gboolean done = g_subprocess_communicate_utf8_finish(
      G_SUBPROCESS(child), (GAsyncResult *)result,
      with_out ? &stdout_buf : NULL, &stderr_buf, &error);
  if (with_out && outcap)
    g_strlcpy(out, stdout_buf ? stdout_buf : "", outcap);
  if (errcap)
    g_strlcpy(err, stderr_buf ? stderr_buf : "", errcap);
  if (failcap)
    g_strlcpy(fail, error && error->message ? error->message : "", failcap);
  g_free(stdout_buf);
  g_free(stderr_buf);
  g_clear_error(&error);
  return done ? 1 : 0;
}

int buds_existing_action(const char *action) {
  g_autoptr(GDBusConnection) bus = (GDBusConnection *)buds_bus_get(G_BUS_TYPE_SESSION, 0, 0);
  if (!bus)
    return 0;
  g_autoptr(GVariant) reply = g_dbus_connection_call_sync(
      bus, "io.github.blood.GalaxyBuds", "/StatusNotifierItem",
      "io.github.blood.GalaxyBuds", "Action", g_variant_new("(s)", action),
      G_VARIANT_TYPE_UNIT, G_DBUS_CALL_FLAGS_NO_AUTO_START, 1000, NULL, NULL);
  return reply != NULL;
}
