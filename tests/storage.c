#include "../native/app.h"
#include <assert.h>
#include <glib/gstdio.h>
#include <stddef.h>
#include <string.h>
Levels levels;
static int compat = 1;
int pref(const char *key) { return !strcmp(key, "compat") && compat; }
void media(const char *method) { (void)method; }
static GData *store;
uintptr_t buds_store_get(const char *key) { return (uintptr_t)g_datalist_get_data(&store, key); }
void buds_store_set(const char *key, uintptr_t value) { g_datalist_set_data(&store, key, (gpointer)value); }
const char *buds_text(const char *text) { return text; }
void tools_action(int code) { (void)code; }
void desktop_event(int code) { (void)code; }
int buds_autostart(int set);
int buds_model(const char *, size_t, const char *, size_t, char *, size_t);
int buds_history(const char *, size_t, const char *, size_t, char *, size_t);

int buds_prune_history(const char *, size_t, uint64_t);

void compat_start(GDBusConnection *bus);
void compat_update(const char *json);
void compat_enable(void);

static int announced;
static char worn[32];
static void changed(GDBusConnection *bus, const char *sender, const char *path,
                    const char *interface, const char *name, GVariant *args,
                    gpointer data) {
  (void)bus, (void)sender, (void)path, (void)interface, (void)name, (void)data;
  g_autoptr(GVariant) values = g_variant_get_child_value(args, 1);
  const char *state;
  announced = (int)g_variant_n_children(values);
  worn[0] = 0;
  if (g_variant_lookup(values, "WearStateLeft", "&s", &state))
    g_strlcpy(worn, state, sizeof worn);
}
static int battery;
static void answered(GObject *bus, GAsyncResult *result, gpointer data) {
  (void)data;
  g_autoptr(GVariant) reply = g_dbus_connection_call_finish(G_DBUS_CONNECTION(bus), result, NULL);
  assert(reply);
  g_autoptr(GVariant) value = NULL;
  g_variant_get(reply, "(v)", &value);
  battery = g_variant_get_int32(value);
}
static void spin(void) {
  announced = 0;
  for (int i = 0; i < 40; i++) {
    while (g_main_context_iteration(NULL, FALSE)) {
    }
    g_usleep(2000);
  }
}
// Levels change before the update runs, as in publish() of the application.
static void compat_test(void) {
  g_autoptr(GTestDBus) daemon = g_test_dbus_new(G_TEST_DBUS_NONE);
  g_test_dbus_up(daemon);
  GDBusConnection *bus = g_bus_get_sync(G_BUS_TYPE_SESSION, NULL, NULL);
  assert(bus);
  compat_start(bus);
  g_dbus_connection_signal_subscribe(
      bus, NULL, "org.freedesktop.DBus.Properties", "PropertiesChanged", NULL,
      NULL, G_DBUS_SIGNAL_FLAGS_NONE, changed, NULL, NULL);
  const char *json = "{\"left\":80,\"right\":70}";
  levels = (Levels){80, 70, 50, 0x11, 0, "Buds"};
  compat_update(json);
  spin();
  assert(announced && !strcmp(worn, "Wearing"));
  levels.placement = 0x21;
  compat_update(json);
  spin();
  assert(announced == 1 && !strcmp(worn, "Idle"));
  compat_update(json);
  spin();
  assert(!announced);
  compat_update("{}");
  spin();
  assert(announced && !strcmp(worn, "Disconnected"));
  // Switched off, a new status is only read when somebody asks for it.
  compat = 0;
  compat_enable();
  compat_update(json);
  spin();
  assert(!announced);
  g_dbus_connection_call(bus, g_dbus_connection_get_unique_name(bus), "/me/timschneeberger/galaxybudsclient/device",
                         "org.freedesktop.DBus.Properties", "Get",
                         g_variant_new("(ss)", "me.timschneeberger.GalaxyBudsClient.Device", "BatteryLeft"),
                         G_VARIANT_TYPE("(v)"), 0, 1000, NULL, answered, NULL);
  spin();
  assert(battery == 80 && announced);
  compat_update("{}");
  compat = 1;
  compat_enable();
  spin();
  assert(announced && !strcmp(worn, "Disconnected"));
  g_object_unref(bus);
  g_test_dbus_stop(daemon);
}

int main(void) {
  const char *address = "00:11:22:33:44:55";
  char out[1024] = {0};
  g_unsetenv("FLATPAK_ID");
  assert(buds_autostart(-1) == 0);
  g_autofree char *image = g_build_filename(g_get_user_config_dir(), "Test Buds.AppImage", NULL);
  g_mkdir_with_parents(g_get_user_config_dir(), 0700);
  assert(g_file_set_contents(image, "", 0, NULL));
  g_setenv("APPIMAGE", image, TRUE);
  assert(buds_autostart(1) == 1);
  assert(buds_autostart(-1) == 1);
  g_autofree char *entry = g_build_filename(g_get_user_config_dir(), "autostart", "galaxy-buds-blood.desktop", NULL);
  g_autofree char *contents = NULL;
  assert(g_file_get_contents(entry, &contents, NULL, NULL) && strstr(contents, image));
  g_unsetenv("APPIMAGE");
  assert(buds_autostart(0) == 0);
  // An update replaces the running program, and Linux then marks its old path.
  g_autofree char *self = g_file_read_link("/proc/self/exe", NULL);
  assert(self && !g_unlink(self) && g_file_set_contents(self, "", 0, NULL));
  assert(buds_autostart(1) == 1);
  g_autofree char *updated = NULL;
  assert(g_file_get_contents(entry, &updated, NULL, NULL));
  assert(strstr(updated, self) && !strstr(updated, "(deleted)"));
  assert(buds_autostart(0) == 0);
  // A quote would end the command in the entry early.
  g_autofree char *quoted = g_build_filename(g_get_user_config_dir(), "a\" b.AppImage", NULL);
  assert(g_file_set_contents(quoted, "", 0, NULL));
  g_setenv("APPIMAGE", quoted, TRUE);
  assert(buds_autostart(1) == -1 && buds_autostart(-1) == 0);
  g_unsetenv("APPIMAGE");
  g_setenv("FLATPAK_ID", "test", TRUE);
  assert(buds_autostart(1) == -1);
  g_unsetenv("FLATPAK_ID");
  assert(buds_model(address, 17, "Galaxy Buds2", 12, out, sizeof(out)) == 0);
  assert(buds_model(address, 17, "", 0, out, sizeof(out)) == 12);
  assert(!memcmp(out, "Galaxy Buds2", 12));
  GStatBuf info;
  g_autofree char *state = g_build_filename(g_get_user_state_dir(), "galaxy-buds-blood", NULL);
  assert(!g_stat(state, &info) && (info.st_mode & 0777) == 0700);
  // Shaped like an address, but these characters would leave the folder.
  assert(buds_model("../../../../../ab", 17, "x", 1, out, sizeof(out)) == -1);
  assert(buds_model("..:/.:./:..:/.:./", 17, "x", 1, out, sizeof(out)) == -1);
  assert(buds_model("0g:11:22:33:44:55", 17, "x", 1, out, sizeof(out)) == -1);
  int n = buds_history(address, 17, "a\n", 2, out, sizeof(out));
  assert(n > 2);
  assert(buds_history(address, 17, "b\n", 2, out, sizeof(out)) == n + 2);
  assert(!memcmp(out + n - 2, "a\nb\n", 4));
  // Samples up to the cutoff go, the header and newer ones stay.
  assert(buds_history(address, 17, "100,1,1,,0,0,,\n90200,2,2,,0,0,,\n", 32, out, sizeof(out)) > 0);
  assert(buds_prune_history(address, 17, 100) == 0);
  assert(buds_prune_history(address, 17, 86500) == 1);
  assert(buds_prune_history(address, 17, 100) == 0);
  memset(out, 0, sizeof out);
  assert(buds_history(address, 17, "300,3,3,,0,0,,\n", 15, out, sizeof(out)) > 0);
  assert(g_str_has_prefix(out, "unix,") && !strstr(out, "100,1") && strstr(out, "\n90200,2,2"));
  assert(buds_prune_history("66:77:88:99:AA:BB", 17, 100) == 0);
  assert(buds_prune_history("../../../../etc/x", 17, 100) == 0);
  compat_test();
}
