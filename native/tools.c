#include "app.h"

Levels levels = {255, 255, 255, 0, 0, ""};

// C ABI wrappers and small bridges for the Blood implementation in
// src/tools.blood. Names in package ffi.symbols use the buds_ prefix.

int buds_abi_pref(const char *key);
void buds_abi_pref_set(const char *key, int value);
uintptr_t buds_abi_pref_text(const char *group, const char *key);
void buds_abi_pref_set_text(const char *group, const char *key,
                            const char *value);
uintptr_t buds_abi_ui_pane(const char *title, int width, int height);
uintptr_t buds_abi_ui_caption(const char *text);
uintptr_t buds_abi_ui_hint(uintptr_t box, const char *title, const char *text);
uintptr_t buds_abi_ui_line(uintptr_t box, const char *text);
uintptr_t buds_abi_ui_note(uintptr_t box, const char *text);
uintptr_t buds_abi_ui_button(uintptr_t row, const char *label,
                             uintptr_t clicked, uintptr_t data);
uintptr_t buds_abi_ui_choices(uintptr_t items);
uintptr_t buds_abi_ui_selector(uintptr_t row, const char *key,
                               uintptr_t items);
uintptr_t buds_abi_ui_card(uintptr_t box, const char *title);
uintptr_t buds_abi_ui_item(uintptr_t box, const char *text,
                           uintptr_t clicked, uintptr_t data);
void buds_abi_tools_init(void);
int buds_abi_tools_close_to_tray(void);
void buds_abi_notify(const char *title, const char *text, size_t n);

int pref(const char *key) { return buds_abi_pref(key); }
void pref_set(const char *key, int value) { buds_abi_pref_set(key, value); }
char *pref_text(const char *group, const char *key) {
  return (char *)buds_abi_pref_text(group, key);
}
void pref_set_text(const char *group, const char *key, const char *value) {
  buds_abi_pref_set_text(group, key, value);
}

GtkWidget *ui_pane(const char *title, int width, int height) {
  return (GtkWidget *)buds_abi_ui_pane(title, width, height);
}
GtkWidget *ui_caption(const char *text) {
  return (GtkWidget *)buds_abi_ui_caption(text);
}
GtkWidget *ui_hint(GtkWidget *box, const char *title, const char *text) {
  return (GtkWidget *)buds_abi_ui_hint((uintptr_t)box, title, text);
}
GtkWidget *ui_line(GtkWidget *box, const char *text) {
  return (GtkWidget *)buds_abi_ui_line((uintptr_t)box, text);
}
GtkWidget *ui_note(GtkWidget *box, const char *text) {
  return (GtkWidget *)buds_abi_ui_note((uintptr_t)box, text);
}
GtkWidget *ui_button(GtkWidget *row, const char *label, GCallback clicked,
                     gpointer data) {
  return (GtkWidget *)buds_abi_ui_button((uintptr_t)row, label,
                                         (uintptr_t)clicked, (uintptr_t)data);
}
GtkWidget *ui_choices(const char **items) {
  return (GtkWidget *)buds_abi_ui_choices((uintptr_t)items);
}
GtkWidget *ui_selector(GtkWidget *row, const char *key, const char **items) {
  return (GtkWidget *)buds_abi_ui_selector((uintptr_t)row, key,
                                           (uintptr_t)items);
}
GtkWidget *ui_card(GtkWidget *box, const char *title) {
  return (GtkWidget *)buds_abi_ui_card((uintptr_t)box, title);
}
GtkWidget *ui_item(GtkWidget *box, const char *text, GCallback clicked,
                   gpointer data) {
  return (GtkWidget *)buds_abi_ui_item((uintptr_t)box, text,
                                       (uintptr_t)clicked, (uintptr_t)data);
}
void tools_init(void) { buds_abi_tools_init(); }
int tools_close_to_tray(void) { return buds_abi_tools_close_to_tray(); }
void notify(const char *title, const char *text, size_t n) {
  buds_abi_notify(title, text, n);
}

uintptr_t buds_bridge_embed(void) { return (uintptr_t)ui_embed(); }
uintptr_t buds_bridge_chevron(void) { return (uintptr_t)ui_chevron(); }
void buds_bridge_colors(uintptr_t row) { bud_colors((GtkWidget *)row); }
void buds_bridge_accessible_label(uintptr_t widget, const char *label) {
  gtk_accessible_update_property(GTK_ACCESSIBLE((GtkWidget *)widget),
                                 GTK_ACCESSIBLE_PROPERTY_LABEL, label, -1);
}
void buds_bridge_spatial_apply(void) { spatial_apply(); }
void buds_bridge_compat_enable(void) { compat_enable(); }
void buds_bridge_action(int slot) { tools_action(slot); }
void buds_bridge_console_packet(int outgoing, int id,
                                const unsigned char *data, size_t n) {
  console_packet(outgoing, id, data, n);
}
void buds_bridge_console_open(const char *mode) { console_open(mode); }
void buds_bridge_chart_open(const char *address) { chart_open(address); }
void buds_bridge_keys_open(void) { keys_open(); }
void buds_bridge_pair_open(void) { pair_open(); }
void buds_bridge_hidden_open(void) { hidden_open(); }
void buds_bridge_rename_open(const char *name) { rename_open(name); }
void buds_bridge_action_open(int slot) { action_open(slot); }
void buds_bridge_firmware_chosen(const char *path) { firmware_chosen(path); }
void buds_bridge_popup_show(void) { popup_show(); }
void buds_bridge_popup_demo(void) {
  // Example values are only for this one popup.
  Levels real = levels;
  if (!*levels.name)
    levels = (Levels){83, 78, 51, 0x22, 0, "Galaxy Buds2"};
  popup_show();
  levels = real;
}
uintptr_t buds_bridge_languages(void) { return (uintptr_t)languages(); }
