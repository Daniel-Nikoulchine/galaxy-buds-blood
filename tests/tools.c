#include "../native/app.h"
#include <arpa/inet.h>
#include <assert.h>
#include <math.h>
#include <sys/socket.h>
#include <unistd.h>

// Drives the windows through their widgets, as a user would.
void tools_init(void);
void buds_tools(int code, const char *arg, size_t n);
int buds_preferred(const char *addr, size_t n);
int buds_terminal(char *out, size_t cap);
void buds_monitor(int outgoing, int id, const unsigned char *p, size_t n);
void buds_pose(int64_t x, int64_t y, int64_t z, int64_t w, int reset);

void buds_bridge_popup_demo(void);

static GtkWindow *main_window;
static int event;
GtkWindow *buds_window(void) { return main_window; }
void desktop_event(int code) { event = code; }
GtkWidget *bud_image(int right, int pixels) {
  (void)right, (void)pixels;
  return gtk_image_new();
}
void bud_colors(GtkWidget *row) { (void)row; }
void compat_enable(void) {}
int buds_model(const char *addr, size_t n, const char *model, size_t size,
               char *out, size_t cap) {
  (void)addr, (void)n, (void)model, (void)size, (void)out, (void)cap;
  return 0;
}
GtkWidget *ui_embed(void) { return NULL; }
GtkWidget *ui_chevron(void) { return gtk_image_new(); }
void rename_open(const char *name) { (void)name; }
static int chosen;
void firmware_chosen(const char *path) {
  chosen = g_file_test(path, G_FILE_TEST_EXISTS);
}
int buds_paired(char *out, size_t cap) {
  return (int)g_strlcpy(out, "11:22:33:44:55:66\tKopfhörer\n", cap);
}

static void spin(void) {
  for (int i = 0; i < 60; i++) {
    while (g_main_context_iteration(NULL, FALSE)) {
    }
    g_usleep(5000);
  }
}
static GtkWidget *window(const char *title) {
  GListModel *all = gtk_window_get_toplevels();
  for (guint i = 0; i < g_list_model_get_n_items(all); i++) {
    g_autoptr(GtkWindow) w = g_list_model_get_item(all, i);
    if (!g_strcmp0(gtk_window_get_title(w), title))
      return GTK_WIDGET(w);
  }
  return NULL;
}
static GtkWidget *find(GtkWidget *w, GType type, const char *text) {
  if (!w)
    return NULL;
  const char *own = GTK_IS_BUTTON(w)  ? gtk_button_get_label(GTK_BUTTON(w))
                    : GTK_IS_LABEL(w) ? gtk_label_get_text(GTK_LABEL(w))
                    : GTK_IS_ENTRY(w)
                        ? gtk_entry_get_placeholder_text(GTK_ENTRY(w))
                        : NULL;
  if (GTK_IS_ENTRY(w) && !own)
    own = gtk_editable_get_text(GTK_EDITABLE(w));
  if (g_type_is_a(G_OBJECT_TYPE(w), type) &&
      (!text || (own && strstr(own, text))))
    return w;
  for (GtkWidget *c = gtk_widget_get_first_child(w); c;
       c = gtk_widget_get_next_sibling(c)) {
    GtkWidget *hit = find(c, type, text);
    if (hit)
      return hit;
  }
  return NULL;
}
static void click(GtkWidget *root, const char *label) {
  g_printerr("click %s\n", label);
  GtkWidget *b = find(root, GTK_TYPE_BUTTON, label);
  assert(b);
  g_signal_emit_by_name(b, "clicked");
}
static void type(GtkWidget *root, const char *placeholder, const char *text) {
  GtkWidget *e = find(root, GTK_TYPE_ENTRY, placeholder);
  assert(e);
  gtk_editable_set_text(GTK_EDITABLE(e), text);
}
static void expect_line(const char *text) {
  char line[256] = {0};
  assert(event == -20);
  int n = buds_terminal(line, sizeof line);
  assert(n == (int)strlen(text) && !strcmp(line, text));
  assert(!buds_terminal(line, sizeof line));
  event = 0;
}
static int listen_on(int port) {
  int s = socket(AF_INET, SOCK_DGRAM | SOCK_NONBLOCK, 0);
  struct sockaddr_in at = {.sin_family = AF_INET,
                           .sin_port = htons(port),
                           .sin_addr.s_addr = htonl(INADDR_LOOPBACK)};
  if (bind(s, (struct sockaddr *)&at, sizeof at)) {
    close(s);
    return -1;
  }
  return s;
}
static float network_float(const unsigned char *p) {
  uint32_t bits;
  float value;
  memcpy(&bits, p, 4);
  bits = ntohl(bits);
  memcpy(&value, &bits, 4);
  return value;
}

static void languages_test(void) {
  pref_set("language", 1);
  assert(!strcmp(buds_text("Hinweis"), "Hint"));
  assert(!strcmp(buds_text("vor 3 min"), "3 min ago"));
  assert(!strcmp(buds_text("Links: {0}, Rechts: {1}\t5\tAus"),
                 "Left: 5, Right: Off"));
  assert(!strcmp(buds_text("Aus\nEin"), "Off\nOn"));
  const char *own = "Mein Kopfhörer";
  assert(buds_text(own) == own);
  pref_set("language", 8);
  assert(!strcmp(buds_text("Links"), "Gauche"));
  // Not translated by the original, so English remains.
  assert(!strcmp(buds_text("Paketmonitor"), "Packet monitor"));
  pref_set("language", 2);
  buds_text("Links");
  assert(gtk_widget_get_default_direction() == GTK_TEXT_DIR_RTL);
  pref_set("language", 0);
  assert(!strcmp(buds_text("Links"), "Links"));
  assert(gtk_widget_get_default_direction() == GTK_TEXT_DIR_LTR);
  g_autofree char *path = g_build_filename(g_get_user_config_dir(),
                                           "galaxy-buds-blood", "language.tsv", NULL);
  assert(g_file_set_contents(path, "Links\tCustom left\nmalformed\n", -1, NULL));
  pref_set("language", 27);
  assert(!strcmp(buds_text("Links"), "Custom left"));
  assert(!strcmp(buds_text("Paketmonitor"), "Packet monitor"));
  for (int i = 0; languages()[i]; i++) {
    pref_set("language", i);
    assert(*buds_text("Einstellungen"));
  }
  pref_set("language", 1);
}
static void console_test(const char *mac) {
  buds_tools(3, mac, 17);
  spin();
  GtkWidget *w = window(buds_text("Entwickleroptionen"));
  assert(w);
  buds_monitor(0, 173, (unsigned char[]){0xab, 0xcd}, 2);
  buds_monitor(1, 160, (unsigned char[]){0x12}, 1);
  GtkTextBuffer *buffer = gtk_text_view_get_buffer(
      GTK_TEXT_VIEW(find(w, GTK_TYPE_TEXT_VIEW, NULL)));
  GtkTextIter a, b;
  gtk_text_buffer_get_bounds(buffer, &a, &b);
  g_autofree char *text = gtk_text_buffer_get_text(buffer, &a, &b, FALSE);
  assert(strstr(text, "privat") && !strstr(text, "AB CD"));
  assert(strstr(text, "FIND_MY_EARBUDS_START") && strstr(text, "12 "));
  type(w, "STATUS_UPDATED", "0x60");
  type(w, "01 A0", "01 a0");
  click(w, "Send");
  char line[64] = {0};
  assert(event == -20 && buds_terminal(line, sizeof line));
  assert(g_str_has_prefix(line, "raw 96 0 "));
  assert(!g_ascii_strcasecmp(line + 9, "01A0") ||
         !g_ascii_strcasecmp(line + 9, "01 A0"));
  event = 0;
  type(w, "STATUS_UPDATED", "300");
  click(w, "Send");
  assert(!event && find(w, GTK_TYPE_LABEL, "Invalid ID"));
  gtk_window_destroy(GTK_WINDOW(w));
  spin();
}
static void hidden_test(void) {
  buds_tools(13, "", 0);
  spin();
  GtkWidget *w = window(buds_text("Versteckte Systemeinstellungen"));
  assert(w);
  GtkWidget *write = find(w, GTK_TYPE_BUTTON, "Write");
  assert(!gtk_widget_get_sensitive(write));
  click(w, "Read");
  expect_line("000C");
  const char *reply = "AT+SERIALNO\r\n+SERIALNO:1,RFABCDEFGHJ\r\nOK";
  buds_monitor(0, 19, (const unsigned char *)reply, strlen(reply));
  assert(gtk_widget_get_sensitive(write));
  g_signal_emit_by_name(write, "clicked");
  assert(!event);
  g_signal_emit_by_name(write, "clicked");
  expect_line("000B RFABCDEFGHJ");
  click(w, buds_text("Ausschalten"));
  assert(!event);
  type(w, "F012", "F012");
  click(w, "Send");
  expect_line("F012");
  gtk_window_destroy(GTK_WINDOW(w));
  spin();
}
static void pose_test(void) {
  int osc = listen_on(9000), track = listen_on(4242);
  pref_set("osc", 1);
  pref_set("opentrack", 1);
  spatial_apply();
  buds_pose(0, 0, 0, 10000, 1);
  // A quarter turn to the left around the vertical axis.
  for (int i = 0; i < 60; i++)
    buds_pose(0, 0, 7071, 7071, 0);
  unsigned char packet[128];
  if (osc >= 0) {
    ssize_t n;
    float yaw = 0;
    int turns = 0, quats = 0;
    while ((n = recv(osc, packet, sizeof packet, 0)) > 0)
      if (!strcmp((char *)packet, "/spatial/ypr")) {
        assert(n == 36 && !strcmp((char *)packet + 16, ",fff"));
        yaw = network_float(packet + 24);
        turns++;
      } else {
        assert(!strcmp((char *)packet, "/spatial/quaternion") && n == 44);
        assert(!strcmp((char *)packet + 20, ",ffff"));
        quats++;
      }
    assert(turns && quats && fabsf(yaw + 90) < 2);
    close(osc);
  }
  if (track >= 0) {
    ssize_t n;
    double pose[6] = {0};
    while ((n = recv(track, packet, sizeof packet, 0)) > 0) {
      assert(n == 48);
      memcpy(pose, packet, 48);
    }
    assert(fabs(pose[3] + 90) < 2 && fabs(pose[4]) < 1 && fabs(pose[5]) < 1);
    close(track);
  }
}

int main(void) {
  gtk_init();
  main_window = GTK_WINDOW(gtk_window_new());
  tools_init();
  assert(pref("popuppos") == 5 && pref("angle") == 30);
  const char *mac = "11:22:33:44:55:66";
  buds_tools(6, mac, 17);
  assert(buds_preferred(mac, 17));
  languages_test();

  buds_tools(1, "", 0);
  spin();
  GtkWidget *w = window(buds_text("Tastaturabkürzungen"));
  assert(w);
  click(w, buds_text("Bearbeiten"));
  type(w, "SUPER + SHIFT + N", "SUPER + F9");
  click(w, buds_text("Speichern"));
  g_autofree char *path = g_build_filename(
      g_get_user_config_dir(), "galaxy-buds-blood", "keys.lua", NULL);
  g_autofree char *lua = NULL;
  assert(g_file_get_contents(path, &lua, NULL, NULL));
  assert(strstr(lua, "hl.bind(\"SUPER + F9\", "
                     "hl.dsp.exec_cmd(\"buds-control noise\"))"));
  click(w, buds_text("Bearbeiten"));
  type(w, "SUPER + SHIFT + N", "X\") os.exit(\"");
  click(w, buds_text("Speichern"));
  assert(find(w, GTK_TYPE_LABEL, "Invalid keyboard shortcut"));
  // A combination of another own action is refused.
  type(w, "SUPER + SHIFT + N", "SHIFT + SUPER + E");
  click(w, buds_text("Speichern"));
  assert(find(w, GTK_TYPE_LABEL, "Already taken: SHIFT + SUPER + E"));
  g_autofree char *kept = NULL;
  assert(g_file_get_contents(path, &kept, NULL, NULL) && !strcmp(kept, lua));
  gtk_window_destroy(GTK_WINDOW(w));

  pref_set("left", 2);
  pref_set("bixby", 3);
  buds_monitor(0, 147, (unsigned char[]){5}, 1);
  assert(event == -4);
  buds_monitor(0, 154, (unsigned char[]){1}, 1);
  assert(event == -5);
  pref_set("middle", 9);
  tools_action(3);
  assert(event == -12);
  event = 0;
  console_test(mac);
  hidden_test();
  pose_test();

  buds_tools(12, "", 0);
  spin();
  w = window(buds_text("Gerät von Hand zuordnen"));
  assert(w && find(w, GTK_TYPE_LABEL, "Kopfhörer"));
  gtk_window_destroy(GTK_WINDOW(w));

  g_autofree char *dir =
      g_build_filename(g_get_user_state_dir(), "galaxy-buds-blood", NULL);
  g_mkdir_with_parents(dir, 0700);
  g_autofree char *data = g_strdup_printf("%s/%s.csv", dir, mac);
  gint64 now = g_get_real_time() / G_USEC_PER_SEC;
  // Old six column rows, new rows, the end of a connection and a broken row.
  g_autofree char *csv = g_strdup_printf(
      "unix,left,right,case,placement,charging\n%ld,80,70,,17,0\n"
      "%ld,79,69,50,17,0,1,1\n%ld,,,,0,0,,\nbroken\n%ld,60,61,,34,0,2,0\n",
      (long)now - 9000, (long)now - 6000, (long)now - 5000, (long)now - 60);
  assert(g_file_set_contents(data, csv, -1, NULL));
  buds_tools(4, mac, 17);
  spin();
  w = window(buds_text("Akkustatistik"));
  assert(w && find(w, GTK_TYPE_LABEL,
                   buds_text(
                       "Die App sammelt Akkustände und einfache Nutzungsdaten, "
                       "damit du den Verbrauch auswerten kannst. Das geht nur, "
                       "solange sie im Hintergrund läuft und die Ohrhörer mit "
                       "diesem Gerät verbunden sind.")));
  gtk_window_destroy(GTK_WINDOW(w));

  pref_set("downgrade", 1);
  buds_tools(5, "Buds2\tR177XXU0AVDA", 18);
  spin();
  w = window(buds_text("Firmware-Updates"));
  assert(w);
  assert(find(w, GTK_TYPE_LABEL, "R177XXU0AYF1"));
  assert(!find(w, GTK_TYPE_LABEL, "danger"));
  assert(!find(w, GTK_TYPE_LABEL, "MISMATCH"));
  gtk_list_box_select_row(
      GTK_LIST_BOX(find(w, GTK_TYPE_LIST_BOX, NULL)),
      gtk_list_box_get_row_at_index(
          GTK_LIST_BOX(find(w, GTK_TYPE_LIST_BOX, NULL)), 0));
  click(w, buds_text("Installieren"));
  spin();
  assert(chosen);
  // A second download replaces the first file, a foreign one stays.
  g_autofree char *cache =
      g_build_filename(g_get_user_cache_dir(), "galaxy-buds-blood", NULL);
  g_autofree char *foreign = g_build_filename(cache, "notes.txt", NULL);
  assert(g_file_set_contents(foreign, "x", -1, NULL));
  click(w, buds_text("Installieren"));
  spin();
  g_autoptr(GDir) list = g_dir_open(cache, 0, NULL);
  int files = 0;
  while (g_dir_read_name(list))
    files++;
  assert(files == 2 && g_file_test(foreign, G_FILE_TEST_EXISTS));

  // The preview must not leave example values behind.
  levels = (Levels){255, 255, 255, 0, 0, ""};
  buds_bridge_popup_demo();
  assert(!*levels.name && levels.left == 255);
  levels = (Levels){83, 78, 51, 0x11, 0, "Galaxy Buds2"};
  popup_show();
  gtk_window_destroy(main_window);
  spin();
  return 0;
}
