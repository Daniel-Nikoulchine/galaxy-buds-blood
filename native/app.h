#pragma once
#include <gio/gio.h>
#include <stdint.h>

// Preferences (src/tools.blood).
int pref(const char *key);
void pref_set(const char *key, int value);

// Event queue of main.blood. Negative codes come from the desktop, positive ones
// belong to buttons of the current page.
void desktop_event(int code);

// Texts are written in English and looked up in the chosen language (i18n.c).
const char *buds_text(const char *source);
const char **languages(void);

typedef struct {
  int left, right, cradle, placement, charging;
  char name[96];
} Levels;
extern Levels levels;

void buds_wake(void);                               // tools.c
uintptr_t buds_bus_get(int type, uintptr_t cancel, uintptr_t error); // tools.c
void buds_spatial_apply(void);                      // spatial.c
void buds_popup_show(void);
void compat_start(GDBusConnection *bus);            // src/compat.blood
void compat_update(const char *json);
void compat_enable(void);
