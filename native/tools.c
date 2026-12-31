#include "app.h"
#include <stdatomic.h>

Levels levels = {255, 255, 255, 0, 0, ""};

int buds_abi_pref(const char *key);
void buds_abi_pref_set(const char *key, int value);
int pref(const char *key) { return buds_abi_pref(key); }
void pref_set(const char *key, int value) { buds_abi_pref_set(key, value); }

// The main loop owns GKeyFile. Only immutable snapshots go to the writer.
// Keep at most one waiting snapshot, always the newest one.
typedef struct {
  char *path, *text;
  gsize length;
} Snapshot;
static GMutex save_lock;
static GCond saved;
static Snapshot pending;
static gboolean writing;

static gpointer write_snapshots(gpointer unused) {
  (void)unused;
  g_mutex_lock(&save_lock);
  while (pending.text) {
    Snapshot next = pending;
    pending = (Snapshot){0};
    g_mutex_unlock(&save_lock);
    g_autoptr(GError) error = NULL;
    if (!g_file_set_contents(next.path, next.text, next.length, &error))
      g_warning("Saving preferences: %s", error->message);
    g_free(next.text);
    g_free(next.path);
    g_mutex_lock(&save_lock);
  }
  writing = FALSE;
  g_cond_signal(&saved);
  g_mutex_unlock(&save_lock);
  return NULL;
}

void buds_save_snapshot(GKeyFile *file, const char *path) {
  Snapshot next = {.path = g_strdup(path)};
  next.text = g_key_file_to_data(file, &next.length, NULL);
  g_mutex_lock(&save_lock);
  g_free(pending.path);
  g_free(pending.text);
  pending = next;
  if (!writing) {
    writing = TRUE;
    g_thread_unref(g_thread_new("preferences", write_snapshots, NULL));
  }
  g_mutex_unlock(&save_lock);
}

void buds_finish_saves(void) {
  g_mutex_lock(&save_lock);
  while (writing) g_cond_wait(&saved, &save_lock);
  g_mutex_unlock(&save_lock);
}

// One shared connection per bus; callers receive their own reference.
uintptr_t buds_bus_get(int type, uintptr_t cancel, uintptr_t error) {
  (void)cancel, (void)error;
  static GDBusConnection *session, *system;
  GDBusConnection **slot = type == G_BUS_TYPE_SESSION ? &session : type == G_BUS_TYPE_SYSTEM ? &system : NULL;
  if (!slot) return 0;
  if (!*slot) *slot = g_bus_get_sync((GBusType)type, NULL, NULL);
  return *slot ? (uintptr_t)g_object_ref(*slot) : 0;
}

// State of the Blood modules that has to outlive a call, by name.
static GData *store;
uintptr_t buds_store_get(const char *key) {
  return (uintptr_t)g_datalist_get_data(&store, key);
}
void buds_store_set(const char *key, uintptr_t value) {
  g_datalist_set_data(&store, key, (gpointer)value);
}

// Counts the changes of the settings, for what is only worked out again after one.
static int revision;
void buds_settings_changed(void) { revision++; }
int buds_settings_revision(void) { return revision; }

// Ends the wait of the main loop: the earbuds, the audio filter or a page have news.
// Any thread may call this.
static atomic_int awake;
void buds_wake(void) {
  atomic_store(&awake, 1);
  g_main_context_wakeup(NULL);
}
int buds_woken(void) { return atomic_exchange(&awake, 0); }

void buds_popup_demo(void) {
  // Example values are only for this one popup.
  Levels real = levels;
  if (!*levels.name)
    levels = (Levels){83, 78, 51, 0x22, 0, "Galaxy Buds2"};
  buds_popup_show();
  levels = real;
}

uintptr_t buds_languages(void) { return (uintptr_t)languages(); }
