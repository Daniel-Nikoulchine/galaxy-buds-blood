#include <stdint.h>

// State shared with src/desktop_dbus.blood. The tray and D-Bus logic lives in
// Blood.
typedef struct {
  void *bus;
  char *status;
  char *title;
  uint32_t registered;
  int32_t shown;
} BudsDesktopState;

BudsDesktopState buds_desktop_state = {0, 0, 0, 0, -1};
