#include <stdint.h>

// State shared with src/compat.blood. The D-Bus interface logic lives in Blood.
typedef struct {
  void *bus;
  void *node;
  void *state;
  void *waiting;
  uint64_t owner;
  int32_t wanted_noise;
  int32_t wanted_volume;
  uint32_t limit;
  void *last;
} BudsCompatState;

typedef struct {
  char bytes[24];
} BudsCompatAddress;

BudsCompatState buds_compat_state;
BudsCompatAddress buds_compat_address;
