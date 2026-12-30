#include <stdint.h>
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

// Only used by the tests of src/bluetooth.blood.
int buds_test_pair(int domain, int type, int protocol, int *fds) {
  return socketpair(domain, type, protocol, fds);
}
