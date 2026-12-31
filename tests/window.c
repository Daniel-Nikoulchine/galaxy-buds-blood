#include "../native/app.h"
#include <assert.h>

GSource *buds_timer(unsigned interval);
int buds_picture_index(int id, int product);
int buds_picture_count(void);
int buds_picture_model(int index);
int buds_picture_standard(int index);
int buds_picture_id(int index);

int main(void) {
  for (int model = -1; model <= 12; ++model) {
    for (int id = -1; id <= 400; ++id) {
      int expected = -1;
      for (int i = 0; i < buds_picture_count(); ++i) {
        if (buds_picture_model(i) != model) continue;
        if (id < 0 ? buds_picture_standard(i) : buds_picture_id(i) == id) {
          expected = i;
          break;
        }
      }
      assert(buds_picture_index(id, model) == expected);
    }
  }
  for (int i = 0; i < 100; ++i) {
    GSource *timer = buds_timer(i % 2 ? 0 : 60000);
    assert(!g_source_is_destroyed(timer));
    if (i % 2) {
      g_main_context_iteration(NULL, TRUE);
      assert(g_source_is_destroyed(timer));
    }
    g_source_destroy(timer);
    g_source_unref(timer);
  }
  g_print("5628 artwork lookups and 100 timer lifecycles passed\n");
}
