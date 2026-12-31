#include "app.h"
#include <glib-unix.h>
#include <stdint.h>
#include <string.h>
#include <sys/socket.h>

// Mutable connection state for src/bluetooth.blood. The restored layout starts
// with link_fd = -1 for the initial disconnected state.
typedef struct {
  int link_fd;
  int state;
  void *pending;
  unsigned generation;
  unsigned reached;
  void *outbox;
  int64_t since;
} BluetoothState;

static BluetoothState storage = {.link_fd = -1};

void *buds_bluetooth_state(void) { return &storage; }

// What BlueZ last said about its devices. NULL once something changed.
static GVariant *objects;
void buds_objects_keep(GVariant *reply) {
  g_clear_pointer(&objects, g_variant_unref);
  if (reply) objects = g_variant_ref(reply);
}
GVariant *buds_objects(void) { return objects; }
static void outdated(GDBusConnection *bus, const char *sender, const char *path, const char *interface,
                     const char *signal, GVariant *args, void *data) {
  (void)bus, (void)sender, (void)path, (void)interface, (void)signal, (void)args, (void)data;
  buds_objects_keep(NULL);
}

// BlueZ tells when a device connects. The buds are called then instead of all the time.
static GDBusConnection *bluez;
static char joined[18];
static void device_changed(GDBusConnection *bus, const char *sender, const char *path, const char *interface,
                           const char *signal, GVariant *args, void *data) {
  (void)bus, (void)sender, (void)interface, (void)signal, (void)data;
  const char *address = strstr(path, "/dev_");
  g_autoptr(GVariant) changes = g_variant_get_child_value(args, 1);
  for (const char **key = (const char *[]){"Paired", "Name", "Alias", NULL}; *key; key++) {
    g_autoptr(GVariant) found = g_variant_lookup_value(changes, *key, NULL);
    if (found) buds_objects_keep(NULL);
  }
  gboolean connected = FALSE;
  if (!address || strlen(address) != 22 || !g_variant_lookup(changes, "Connected", "b", &connected) || !connected) return;
  g_strlcpy(joined, address + 5, sizeof joined);
  g_strdelimit(joined, "_", ':');
  buds_wake();
}
void buds_bluez_watch(GDBusConnection *bus) {
  if (bluez) return;
  bluez = g_object_ref(bus);
  g_dbus_connection_signal_subscribe(bus, "org.bluez", "org.freedesktop.DBus.Properties", "PropertiesChanged", NULL,
                                     "org.bluez.Device1", G_DBUS_SIGNAL_FLAGS_NONE, device_changed, NULL, NULL);
  g_dbus_connection_signal_subscribe(bus, "org.bluez", "org.freedesktop.DBus.ObjectManager", NULL, NULL, NULL,
                                     G_DBUS_SIGNAL_FLAGS_NONE, outdated, NULL, NULL);
  g_dbus_connection_signal_subscribe(bus, "org.freedesktop.DBus", "org.freedesktop.DBus", "NameOwnerChanged", NULL,
                                     "org.bluez", G_DBUS_SIGNAL_FLAGS_NONE, outdated, NULL, NULL);
}
// The first question. A slow BlueZ must not hold up the window: the answer then arrives as
// the event that also follows a changed device list.
static int asking, late, refused;
static void answered(GVariant *reply) {
  buds_objects_keep(reply);
  asking = 0;
  refused = !reply;
  if (late) desktop_event(-11);
}
static void got_objects(GObject *source, GAsyncResult *result, void *data) {
  (void)data;
  g_autoptr(GVariant) reply = g_dbus_connection_call_finish(G_DBUS_CONNECTION(source), result, NULL);
  answered(reply);
}
static void got_bus(GObject *source, GAsyncResult *result, void *data) {
  (void)source, (void)data;
  g_autoptr(GDBusConnection) bus = g_bus_get_finish(result, NULL);
  if (!bus) {
    answered(NULL);
    return;
  }
  buds_bluez_watch(bus);
  g_dbus_connection_call(bus, "org.bluez", "/", "org.freedesktop.DBus.ObjectManager", "GetManagedObjects", NULL,
                         G_VARIANT_TYPE("(a{oa{sa{sv}}})"), G_DBUS_CALL_FLAGS_NONE, 10000, NULL, got_objects, NULL);
}
static gboolean patience_over(void *data) {
  (void)data;
  return G_SOURCE_REMOVE;
}
// 1 if the answer came within `patience` ms, else it follows.
int buds_objects_ask(int patience) {
  asking = 1;
  g_bus_get(G_BUS_TYPE_SYSTEM, NULL, got_bus, NULL);
  gint64 end = g_get_monotonic_time() + patience * 1000ll;
  guint timer = g_timeout_add((guint)patience, patience_over, NULL);
  while (asking && g_get_monotonic_time() < end) g_main_context_iteration(NULL, TRUE);
  if (g_main_context_find_source_by_id(NULL, timer)) g_source_remove(timer);
  late = asking;
  return !asking;
}
// 1 once after the first question failed.
int buds_objects_refused(void) {
  int was = refused;
  refused = 0;
  return was;
}

// 1 once after this device has connected to the computer.
int buds_joined(const char *address, size_t length) {
  int same = length == 17 && !memcmp(joined, address, length);
  if (same) joined[0] = 0;
  return same;
}

// The main loop sleeps until the link has something to say. Every report ends the watch and
// the next receive starts it again, so unread data cannot keep the loop busy. With `sending`
// it also reports room for the outbox, and looks after a radio that takes nothing at all.
enum { STALLED_MS = 1600 };
static guint watch, stalled;
static int watched;
static gboolean link_news(int fd, GIOCondition condition, void *data) {
  (void)fd, (void)condition, (void)data;
  watch = 0;
  buds_wake();
  return G_SOURCE_REMOVE;
}
static gboolean link_stalled(void *data) {
  (void)data;
  stalled = 0;
  buds_wake();
  return G_SOURCE_REMOVE;
}
void buds_link_rest(void) {
  if (watch) g_source_remove(watch);
  if (stalled) g_source_remove(stalled);
  watch = stalled = 0;
}
void buds_link_watch(int fd, int sending) {
  if (watch && watched != sending) {
    g_source_remove(watch);
    watch = 0;
  }
  watched = sending;
  if (!watch)
    watch = g_unix_fd_add(fd, G_IO_IN | G_IO_HUP | G_IO_ERR | (sending ? G_IO_OUT : 0), link_news, NULL);
  if (sending && !stalled) stalled = g_timeout_add(STALLED_MS, link_stalled, NULL);
}

// Only used by the tests of src/bluetooth.blood.
int buds_test_pair(int domain, int type, int protocol, int *fds) {
  return socketpair(domain, type, protocol, fds);
}

// SDP workers can overlap when a connection is cancelled.
int buds_channel_cache(const void *peer, const void *service, int channel) {
  static GMutex lock;
  static unsigned char address[6], uuid[20];
  static int saved;
  g_mutex_lock(&lock);
  bool same = !memcmp(peer, address, sizeof address) && !memcmp(service, uuid, sizeof uuid);
  if (channel > 0 && channel <= 30) {
    memcpy(address, peer, sizeof address);
    memcpy(uuid, service, sizeof uuid);
    saved = channel;
  } else if (channel < 0 && same) {
    saved = 0;
  }
  int result = same ? saved : 0;
  g_mutex_unlock(&lock);
  return result;
}
