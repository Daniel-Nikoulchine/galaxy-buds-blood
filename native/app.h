#pragma once
#include <gtk/gtk.h>
#include <stdint.h>

// Main window and event queue (linux.c). Negative codes are handled in
// main.blood, positive ones belong to buttons of the current page.
GtkWindow *buds_window(void);
void desktop_event(int code);
int buds_dispatch(const char *key, size_t n);
GtkWidget *bud_image(int right, int pixels);
void bud_colors(GtkWidget *row);
void rename_open(const char *name);
void firmware_chosen(const char *path);

// Preferences and small widgets (tools.c).
int pref(const char *key);
void pref_set(const char *key, int value);
char *pref_text(const char *group, const char *key);
void pref_set_text(const char *group, const char *key, const char *value);
// Title and description are separated by a line break.
GtkWidget *ui_caption(const char *text);
GtkWidget *ui_chevron(void);
GtkWidget *ui_item(GtkWidget *box, const char *text, GCallback clicked,
                   gpointer data);
// The box for content inside the main window, or NULL for a window.
GtkWidget *ui_embed(void);
// Card with a heading and an explanation.
GtkWidget *ui_hint(GtkWidget *box, const char *title, const char *text);
GtkWidget *ui_pane(const char *title, int width, int height);
GtkWidget *ui_line(GtkWidget *box, const char *label);
GtkWidget *ui_card(GtkWidget *box, const char *title);
GtkWidget *ui_note(GtkWidget *box, const char *text);
GtkWidget *ui_button(GtkWidget *row, const char *label, GCallback clicked,
                     gpointer data);
GtkWidget *ui_selector(GtkWidget *row, const char *key, const char **items);
GtkWidget *ui_choices(const char **items);
void notify(const char *title, const char *text, size_t n);
void media(const char *method);
void tools_action(int slot);


// Texts are written in German and looked up in the chosen language (i18n.c).
int buds_english(const char *de, size_t n, char *out, size_t cap);
const char *buds_text(const char *german);
const char **languages(void);

typedef struct {
  int left, right, cradle, placement, charging;
  char name[96];
} Levels;
extern Levels levels;

void popup_show(void);
void chart_open(const char *address);
void keys_open(void);                               // keys.c
void action_open(int slot);
void console_open(const char *mode);
void console_packet(int outgoing, int id, const unsigned char *data, size_t n);
void console_raw(int outgoing, const unsigned char *data, size_t n);
void hidden_open(void);
void pair_open(void);
void compat_start(GDBusConnection *bus);            // compat.c
void compat_update(const char *json);
void compat_enable(void);
void spatial_apply(void);                           // spatial.c
int buds_demo(int enable);
