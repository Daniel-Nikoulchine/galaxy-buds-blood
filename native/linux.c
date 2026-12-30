#include "app.h"
#include "images.h"
#include <fcntl.h>
#include <glib/gstdio.h>
#include <string.h>

// Thin C bridge kept for:
//   * C callers whose symbol names are not part of package ffi.symbols
//   * varargs / pointer-to-out-parameter GLib and GTK APIs
//   * embedded device artwork generated into images.h
// The window, widgets, drawing, dialogs and event logic live in src/window.blood.

extern void tools_init(void);
extern int tools_close_to_tray(void);

extern uintptr_t buds_blood_chevron(void);
extern uintptr_t buds_blood_embed(void);
extern void buds_blood_colors(uintptr_t row);
extern uintptr_t buds_blood_image(int right, int pixels);
extern void buds_blood_rename(const char *name);
extern void buds_blood_firmware(const char *path);

GtkWidget *ui_chevron(void) { return (GtkWidget *)buds_blood_chevron(); }
GtkWidget *ui_embed(void) { return (GtkWidget *)buds_blood_embed(); }
void bud_colors(GtkWidget *row) { buds_blood_colors((uintptr_t)row); }
GtkWidget *bud_image(int right, int pixels) {
  return (GtkWidget *)buds_blood_image(right, pixels);
}
void rename_open(const char *name) { buds_blood_rename(name); }
void firmware_chosen(const char *path) { buds_blood_firmware(path); }

int buds_pref(const char *key) { return pref(key); }
void buds_pref_set(const char *key, int value) { pref_set(key, value); }
void buds_tools_init(void) { tools_init(); }
int buds_close_to_tray(void) { return tools_close_to_tray(); }

uintptr_t buds_ui_caption(const char *text) {
  return (uintptr_t)ui_caption(text);
}
uintptr_t buds_ui_hint(uintptr_t box, const char *title, const char *text) {
  return (uintptr_t)ui_hint((GtkWidget *)box, title, text);
}
uintptr_t buds_ui_pane(const char *title, int width, int height) {
  return (uintptr_t)ui_pane(title, width, height);
}
uintptr_t buds_ui_line(uintptr_t box, const char *label) {
  return (uintptr_t)ui_line((GtkWidget *)box, label);
}
uintptr_t buds_ui_button(uintptr_t row, const char *label, uintptr_t clicked,
                         uintptr_t data) {
  return (uintptr_t)ui_button((GtkWidget *)row, label, (GCallback)clicked,
                              (gpointer)data);
}
uintptr_t buds_ui_choices(const char *joined, size_t n) {
  g_autofree char *text = g_strndup(joined, n);
  g_auto(GStrv) items = g_strsplit(text, "\n", -1);
  return (uintptr_t)ui_choices((const char **)items);
}
void buds_accessible_label(uintptr_t widget, const char *label) {
  gtk_accessible_update_property(GTK_ACCESSIBLE((GtkWidget *)widget),
                                 GTK_ACCESSIBLE_PROPERTY_LABEL, label, -1);
}

// Artwork lookup. Device bitmaps stay in images.h; the two line drawings are
// embedded here only because Blood has no #embed directive.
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
