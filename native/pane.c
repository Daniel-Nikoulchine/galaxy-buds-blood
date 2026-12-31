#define _GNU_SOURCE
#include <link.h>
#include "app.h"
#include <cairo.h>
#include <fontconfig/fontconfig.h>
#include <webp/decode.h>
#include <errno.h>
#include <fontconfig/fontconfig.h>
#include <malloc.h>
#include <string.h>
#include <sys/epoll.h>
#include <sys/mman.h>
#include <sys/prctl.h>
#include <unistd.h>

// Small allocations in the Blood runtime would otherwise fault in whole 2 MiB
// transparent huge pages and keep the unused part resident.
__attribute__((constructor)) static void small_pages(void) {
  prctl(PR_SET_THP_DISABLE, 1, 0, 0, 0);
}
#include <wayland-client.h>
#include <xkbcommon/xkbcommon.h>

// Lets the pkg/ui window sleep on everything GLib waits for: D-Bus, Bluetooth,
// timers and child processes. One epoll descriptor stands for all of them.
// Large blocks come straight from the kernel and go back to it. Without the fixed limit
// glibc raises it after the first picture and keeps everything.
void buds_memory_setup(void) {
  mallopt(M_ARENA_MAX, 2);
  mallopt(M_MMAP_THRESHOLD, 128 * 1024);
}
// The Vulkan driver keeps LLVM and most of its library pages after the last
// window closes, and the program keeps code for pages it no longer shows.
// Drop only complete, immutable file pages. The loader owns writable segments,
// including relocations, and they must survive a reopen.
static int release_readonly(struct dl_phdr_info *object, size_t size, void *data) {
  (void)size;
  const char *path = object->dlpi_name;
  const char *name = path[0] ? strrchr(path, '/') : NULL;
  if (path[0] && (!name || (strcmp(name + 1, "libwgpu_native.so") &&
                           !g_str_has_prefix(name + 1, "libLLVM.so.")))) return 0;
  uintptr_t page = *(const uintptr_t *)data;
  for (int i = 0; i < object->dlpi_phnum; i++) {
    const ElfW(Phdr) *header = object->dlpi_phdr + i;
    if (header->p_type != PT_LOAD || (header->p_flags & PF_W)) continue;
    uintptr_t base = object->dlpi_addr + header->p_vaddr;
    uintptr_t start = (base + page - 1) & ~(page - 1);
    uintptr_t end = (base + header->p_filesz) & ~(page - 1);
    if (end > start) madvise((void *)start, end - start, MADV_DONTNEED);
  }
  return 0;
}

void ui_measure_clear(void);

// Called when the last window has closed.
void buds_memory_trim(void) {
  ui_measure_clear();
  FcFini();
  malloc_trim(0);
  uintptr_t page = (uintptr_t)getpagesize();
  dl_iterate_phdr(release_readonly, &page);
}

enum { MAX_FDS = 64 };
static int pump = -1;
static int pump_timeout = -1;

int buds_pump_fd(void) {
  static GPollFD old[MAX_FDS];
  static int old_count = 0;
  GMainContext *context = g_main_context_default();
  // Kept for good: other threads only wake a context that has an owner.
  static gboolean owned = FALSE;
  if (!owned && !(owned = g_main_context_acquire(context))) return -1;
  if (pump < 0) pump = epoll_create1(EPOLL_CLOEXEC);
  int priority = 0;
  GPollFD fds[MAX_FDS];
  gboolean ready = g_main_context_prepare(context, &priority);
  int count = g_main_context_query(context, G_MAXINT, &pump_timeout, fds, MAX_FDS);
  if (count > MAX_FDS) {
    // Too many sources for the table: fall back to short waits.
    count = MAX_FDS;
    pump_timeout = 20;
  }
  for (int i = 0; i < count; i++) fds[i].revents = 0;
  // Ends a read that a source prepared; the real one follows in the next iteration.
  if (g_main_context_check(context, priority, fds, count) || ready) pump_timeout = 0;
  // GLib may list a descriptor more than once with different conditions.
  int kept = 0;
  for (int i = 0; i < count; i++) {
    int j = 0;
    while (j < kept && fds[j].fd != fds[i].fd) j++;
    if (j < kept) fds[j].events |= fds[i].events;
    else fds[kept++] = fds[i];
  }
  for (int i = 0; i < old_count; i++) {
    int j = 0;
    while (j < kept && (fds[j].fd != old[i].fd || fds[j].events != old[i].events)) j++;
    if (j == kept) epoll_ctl(pump, EPOLL_CTL_DEL, old[i].fd, NULL);
  }
  // Added every time: the kernel drops a closed descriptor, and its number may belong to a new
  // one by now. One that is still there just reports EEXIST.
  old_count = 0;
  for (int i = 0; i < kept; i++) {
    struct epoll_event event = {.events = fds[i].events, .data.fd = fds[i].fd};
    if (epoll_ctl(pump, EPOLL_CTL_ADD, fds[i].fd, &event) == 0 || errno == EEXIST) old[old_count++] = fds[i];
  }
  return pump;
}
int buds_pump_timeout(void) { return pump_timeout; }

// Embedded artwork lives in the program file. Once decoded, its complete file
// pages are no longer needed until the window opens again.
static void release_pages(const unsigned char *data, size_t size) {
  uintptr_t page = (uintptr_t)getpagesize();
  uintptr_t start = ((uintptr_t)data + page - 1) & ~(page - 1);
  uintptr_t end = ((uintptr_t)data + size) & ~(page - 1);
  if (end > start) madvise((void *)start, end - start, MADV_DONTNEED);
}

typedef struct {
  const unsigned char *data;
  size_t left;
} Source;
static cairo_status_t take(void *closure, unsigned char *out, unsigned size) {
  Source *source = closure;
  if (size > source->left) return CAIRO_STATUS_READ_ERROR;
  memcpy(out, source->data, size);
  source->data += size;
  source->left -= size;
  return CAIRO_STATUS_SUCCESS;
}

// Decode artwork to straight RGBA, centred in a square so that it keeps its proportions in the
// square slot of the page. `ink` replaces its colours unless negative. Returns the edge of the
// square, or 0 if it does not fit.
int buds_picture_rgba(uintptr_t data, size_t size, int ink, unsigned char *out, size_t cap) {
  const unsigned char *bytes = (const unsigned char *)data;
  if (size >= 12 && !memcmp(bytes, "RIFF", 4) && !memcmp(bytes + 8, "WEBP", 4)) {
    int w, h;
    if (!WebPGetInfo(bytes, size, &w, &h)) return 0;
    int edge = MAX(w, h);
    size_t n = (size_t)edge * edge * 4;
    if (n > cap) return 0;
    memset(out, 0, n);
    size_t offset = ((size_t)((edge - h) / 2) * edge + (edge - w) / 2) * 4;
    if (!WebPDecodeRGBAInto(bytes, size, out + offset, n - offset, edge * 4)) return 0;
    // Embedded WebPs already have Cairo's rounding (tools/artwork.py).
    if (ink >= 0)
      for (size_t i = 0; i < n; i += 4) memset(out + i, ink, 3);
    release_pages(bytes, size);
    return edge;
  }
  Source source = {bytes, size};
  cairo_surface_t *png = cairo_image_surface_create_from_png_stream(take, &source);
  int width = cairo_image_surface_get_width(png), height = cairo_image_surface_get_height(png);
  int edge = MAX(width, height), result = 0;
  cairo_format_t format = cairo_image_surface_get_format(png);
  if (cairo_surface_status(png) == CAIRO_STATUS_SUCCESS && width > 0 && height > 0 &&
      (format == CAIRO_FORMAT_ARGB32 || format == CAIRO_FORMAT_RGB24) &&
      (size_t)edge * (size_t)edge * 4 <= cap) {
    const unsigned char *pixels = cairo_image_surface_get_data(png);
    int stride = cairo_image_surface_get_stride(png);
    memset(out, 0, (size_t)edge * (size_t)edge * 4);
    for (int y = 0; y < height; y++) {
      const uint32_t *line = (const uint32_t *)(const void *)(pixels + y * stride);
      unsigned char *to = out + ((size_t)(y + (edge - height) / 2) * (size_t)edge + (size_t)(edge - width) / 2) * 4;
      for (int x = 0; x < width; x++, to += 4) {
        uint32_t c = line[x], alpha = format == CAIRO_FORMAT_RGB24 ? 255 : c >> 24;
        // Cairo stores colours multiplied by their coverage.
        for (int i = 0; i < 3; i++) {
          uint32_t part = c >> (16 - 8 * i) & 255;
          to[i] = (unsigned char)(ink >= 0 ? ink : alpha ? MIN(255, (part * 255 + alpha / 2) / alpha) : 0);
        }
        to[3] = (unsigned char)alpha;
      }
    }
    result = edge;
  }
  cairo_surface_destroy(png);
  if (result > 0) release_pages(bytes, size);
  return result;
}

// What the compositor offers: layer surfaces for the battery popup and the keys of the
// real keyboard. Asked once over a connection of its own.
static struct {
  gboolean asked, layers;
  struct wl_seat *seat;
  struct wl_keyboard *keyboard;
  struct xkb_context *context;
  struct xkb_keymap *keys;
} desk;

static void keymap(void *data, struct wl_keyboard *keyboard, uint32_t format, int fd, uint32_t size) {
  (void)data, (void)keyboard;
  char *text = format == WL_KEYBOARD_KEYMAP_FORMAT_XKB_V1
                   ? mmap(NULL, size, PROT_READ, MAP_PRIVATE, fd, 0) : MAP_FAILED;
  if (text != MAP_FAILED) {
    if (!desk.keys)
      desk.keys = xkb_keymap_new_from_buffer(desk.context, text, size && !text[size - 1] ? size - 1 : size,
                                             XKB_KEYMAP_FORMAT_TEXT_V1, XKB_KEYMAP_COMPILE_NO_FLAGS);
    munmap(text, size);
  }
  close(fd);
}
static void enter(void *a, struct wl_keyboard *b, uint32_t c, struct wl_surface *d, struct wl_array *e) { (void)a, (void)b, (void)c, (void)d, (void)e; }
static void leave(void *a, struct wl_keyboard *b, uint32_t c, struct wl_surface *d) { (void)a, (void)b, (void)c, (void)d; }
static void press(void *a, struct wl_keyboard *b, uint32_t c, uint32_t d, uint32_t e, uint32_t f) { (void)a, (void)b, (void)c, (void)d, (void)e, (void)f; }
static void modifiers(void *a, struct wl_keyboard *b, uint32_t c, uint32_t d, uint32_t e, uint32_t f, uint32_t g) { (void)a, (void)b, (void)c, (void)d, (void)e, (void)f, (void)g; }
static const struct wl_keyboard_listener keyboard_events = {
    .keymap = keymap, .enter = enter, .leave = leave, .key = press, .modifiers = modifiers};

static void capabilities(void *data, struct wl_seat *seat, uint32_t offered) {
  (void)data;
  if (desk.keyboard || !(offered & WL_SEAT_CAPABILITY_KEYBOARD)) return;
  desk.keyboard = wl_seat_get_keyboard(seat);
  wl_keyboard_add_listener(desk.keyboard, &keyboard_events, NULL);
}
static const struct wl_seat_listener seat_events = {.capabilities = capabilities};

static void offered(void *data, struct wl_registry *registry, uint32_t name,
                    const char *interface, uint32_t version) {
  (void)data, (void)version;
  if (!strcmp(interface, "zwlr_layer_shell_v1")) desk.layers = TRUE;
  if (!strcmp(interface, "wl_seat") && !desk.seat) {
    desk.seat = wl_registry_bind(registry, name, &wl_seat_interface, 1);
    wl_seat_add_listener(desk.seat, &seat_events, NULL);
  }
}
static void withdrawn(void *data, struct wl_registry *registry, uint32_t name) {
  (void)data, (void)registry, (void)name;
}
static const struct wl_registry_listener registry_events = {.global = offered, .global_remove = withdrawn};

static void ask_desk(void) {
  if (desk.asked) return;
  desk.asked = TRUE;
  desk.context = xkb_context_new(XKB_CONTEXT_NO_FLAGS);
  struct wl_display *display = wl_display_connect(NULL);
  if (display) {
    struct wl_registry *registry = wl_display_get_registry(display);
    wl_registry_add_listener(registry, &registry_events, NULL);
    for (int i = 0; i < 3 && wl_display_roundtrip(display) >= 0; i++) {}
    if (desk.keyboard) wl_keyboard_destroy(desk.keyboard);
    if (desk.seat) wl_seat_destroy(desk.seat);
    wl_registry_destroy(registry);
    wl_display_disconnect(display);
  }
  if (!desk.keys && desk.context)
    desk.keys = xkb_keymap_new_from_names(desk.context, NULL, XKB_KEYMAP_COMPILE_NO_FLAGS);
}

int buds_layers(void) {
  ask_desk();
  return desk.layers;
}

// Name of the key that types `letter`. Hotkeys count the key itself, so for Shift + 1 this
// is "1" and not "exclam".
int buds_key_name(uint32_t letter, unsigned char *out, size_t cap) {
  ask_desk();
  xkb_keysym_t wanted = xkb_utf32_to_keysym(letter), plain = wanted;
  gboolean found = FALSE;
  xkb_keycode_t low = desk.keys ? xkb_keymap_min_keycode(desk.keys) : 1;
  xkb_keycode_t high = desk.keys ? xkb_keymap_max_keycode(desk.keys) : 0;
  // The lower levels first: a digit row wins over the third level of another key.
  for (xkb_level_index_t level = 0; level < 4 && !found; level++)
    for (xkb_keycode_t key = low; key <= high && !found; key++) {
      const xkb_keysym_t *list, *base;
      if (xkb_keymap_key_get_syms_by_level(desk.keys, key, 0, level, &list) != 1 || list[0] != wanted) continue;
      if (xkb_keymap_key_get_syms_by_level(desk.keys, key, 0, 0, &base) != 1) continue;
      plain = base[0];
      found = TRUE;
    }
  char name[64];
  int size = xkb_keysym_get_name(plain, name, sizeof name);
  if (size <= 0 || (size_t)size >= sizeof name || (size_t)size > cap) return 0;
  memcpy(out, name, (size_t)size);
  return size;
}

// Corner of the next window that opens as a layer, or -1 for none (pkg/ui, wayland_linux.c).
typedef struct {
  uint32_t layer, anchors;
  int32_t top, right, bottom, left, zone;
  uint32_t keyboard, output;
} LayerRequest;
void blood_linux_stage_layer(const LayerRequest *request, uint64_t count);
void buds_popup_place(int place) {
  uint32_t side = place % 3 == 0 ? 4 : place % 3 == 2 ? 8 : 0;
  LayerRequest request = {.layer = 3, .anchors = (place < 3 ? 1 : 2) | side, .top = 20,
                          .right = 20, .bottom = 20, .left = 20, .output = UINT32_MAX};
  blood_linux_stage_layer(place < 0 ? NULL : &request, place < 0 ? 0 : 1);
}

// Family of the system font for a script the main window cannot draw with its
// usual fonts: 0 is Chinese, Japanese and Korean, 1 is Arabic and Persian.
int buds_font_family(int script, int language, unsigned char *out, size_t cap) {
  if (!FcInit()) return 0;
  const char *code = script ? "ar" : language == 14 ? "ja" : language == 15 ? "ko" : language == 24 ? "zh-tw" : "zh-cn";
  FcPattern *wanted = FcPatternCreate();
  FcLangSet *languages = FcLangSetCreate();
  FcLangSetAdd(languages, (const FcChar8 *)code);
  FcPatternAddString(wanted, FC_FAMILY, (const FcChar8 *)"sans-serif");
  FcPatternAddLangSet(wanted, FC_LANG, languages);
  FcConfigSubstitute(NULL, wanted, FcMatchPattern);
  FcDefaultSubstitute(wanted);
  FcResult result = FcResultNoMatch;
  FcPattern *found = FcFontMatch(NULL, wanted, &result);
  FcChar8 *family = NULL;
  int size = 0;
  if (found && FcPatternGetString(found, FC_FAMILY, 0, &family) == FcResultMatch) {
    size = (int)strlen((const char *)family);
    if ((size_t)size <= cap) memcpy(out, family, (size_t)size);
    else size = 0;
  }
  if (found) FcPatternDestroy(found);
  FcLangSetDestroy(languages);
  FcPatternDestroy(wanted);
  return size;
}
