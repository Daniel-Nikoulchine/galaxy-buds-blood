#include "../native/app.h"
#include "../native/audio.h"
#include <arpa/inet.h>
#include <assert.h>
#include <glib/gstdio.h>
#include <math.h>
#include <sys/socket.h>
#include <unistd.h>

// Drives the tools as the window does: they record their page here, and the test
// answers with the commands of the controls.
void console_raw(int outgoing, const unsigned char *data, size_t length);
void buds_tools_init(void);
void buds_tools_save(void);
int buds_settings_revision(void);
void buds_tools(int code, const char *arg, size_t n);
void buds_tool_visit(int code, const char *arg, size_t n, int open);
void buds_tool_draw(int code, uint64_t page);
void buds_tool_event(const char *command, size_t n, int value, const char *text, size_t size);
void buds_tools_action(int slot);
int buds_preferred(const char *addr, size_t n);
int buds_terminal(char *out, size_t cap);
void buds_monitor(int outgoing, int id, const unsigned char *p, size_t n);
void buds_pose(int64_t x, int64_t y, int64_t z, int64_t w, int reset);
uintptr_t buds_store_get(const char *key);
void buds_popup_demo(void);
uintptr_t buds_bus_get(int type, uintptr_t cancel, uintptr_t error);

static int event;
void desktop_event(int code) { event = code; }
void compat_enable(void) {}
int buds_model(const char *addr, size_t n, const char *model, size_t size,
               char *out, size_t cap) {
  (void)addr, (void)n, (void)model, (void)size, (void)out, (void)cap;
  return 0;
}
int buds_paired(char *out, size_t cap) {
  return (int)g_strlcpy(out, "11:22:33:44:55:66\tHeadphones\n", cap);
}
static int chosen;
void buds_firmware_chosen(const char *path, size_t n) {
  g_autofree char *name = g_strndup(path, n);
  chosen = g_file_test(name, G_FILE_TEST_EXISTS);
}

// One line per control: kind|text|command|enabled or value.
static GString *page;
static int shapes, changes;
static uint64_t add(const char *kind, const char *text, size_t n, const char *command, size_t size, int value) {
  g_string_append_printf(page, "%s|%.*s|%.*s|%d\n", kind, (int)n, text, (int)size, command, value);
  return 1;
}
uint64_t buds_box(uint64_t a, int b, int c, const char *style, size_t n, int d, int e) {
  (void)a, (void)b, (void)c, (void)d, (void)e;
  return add("box", style, n, "", 0, 0);
}
void buds_label(uint64_t a, const char *text, size_t n, const char *style, size_t size, int b) { (void)a, (void)b, add("label", text, n, style, size, 0); }
void buds_page_hint(uint64_t a, const char *title, size_t n, const char *text, size_t size) { (void)a, add("hint", title, n, text, size, 0); }
uint64_t buds_row(uint64_t a, const char *text, size_t n, int on) { (void)a; return add("row", text, n, "", 0, on); }
void buds_page_setting(uint64_t a, const char *key, const char *title, const char *choices, int on) { (void)a, (void)choices, add("setting", title, strlen(title), key, strlen(key), on); }
void buds_tool_button(uint64_t a, const char *text, size_t n, const char *style, size_t s, const char *command, size_t size, int on) { (void)a, (void)style, (void)s, add("button", text, n, command, size, on); }
void buds_tool_switch(uint64_t a, int on, const char *command, size_t size) { (void)a, add("switch", "", 0, command, size, on); }
void buds_tool_choice(uint64_t a, const char *text, size_t n, const char *options, size_t s, int selected, const char *command, size_t size) { (void)a, (void)options, (void)s, add("choice", text, n, command, size, selected); }
void buds_tool_field(uint64_t a, const char *hint, size_t n, const char *value, size_t v, const char *command, size_t size, const char *send, size_t s) { (void)a, (void)hint, (void)n, (void)send, (void)s, add("field", value, v, command, size, 0); }
void buds_tool_record(uint64_t a, int active, const char *command, size_t size) { (void)a, add("record", "", 0, command, size, active); }
void buds_tool_log(uint64_t a, const char *text, size_t n, int rows, const char *command, size_t size) { (void)a, add("log", text, n, command, size, rows); }
uint64_t buds_tool_plot(uint64_t a, int height, const char *command, size_t size) { (void)a; return add("plot", "", 0, command, size, height); }
void buds_tool_rect(uint64_t a, double x, double y, double w, double h, uint32_t color, double alpha, int above) { (void)a, (void)color, (void)above; assert(x >= 0 && y >= 0 && w >= 0 && h >= 0 && alpha <= 1); }
void buds_tool_line(uint64_t a, double x, double y, double to_x, double to_y, uint32_t color) { (void)a, (void)color; assert(isfinite(x + y + to_x + to_y)); shapes++; }
void buds_tool_mark(uint64_t a, double x, double y, const char *text, size_t n, double alpha, int above) { (void)a, (void)x, (void)y, (void)alpha, (void)above, add("mark", text, n, "", 0, 0); }
int buds_tool_width(void) { return 600; }
void buds_tool_changed(void) { changes++; }
void buds_tool_copy(const char *text, size_t n) { add("copied", text, n, "", 0, 0); }
void buds_tool_file(const char *command, size_t n, int save, const char *name, size_t size) { add("file", name, size, command, n, save); }
static int shown;
void buds_tool_show(int place, int code, const char *arg, size_t n) { (void)arg, (void)n; shown = place * 100 + code; }
int buds_key_name(uint32_t letter, char *out, size_t cap) { return (int)g_snprintf(out, cap, "%c", (int)letter); }
int buds_layers(void) { return 1; }
static int popups;
void buds_popup_open(const char *name, size_t n, int left, int right, int cradle, int placement) {
  (void)cradle, (void)placement;
  assert(n == strlen("Galaxy Buds2") && !memcmp(name, "Galaxy Buds2", n) && left == 83 && right == 78);
  popups++;
}

static void spin(void) {
  for (int i = 0; i < 60; i++) {
    while (g_main_context_iteration(NULL, FALSE)) {
    }
    g_usleep(5000);
  }
}
static void visit(int code, const char *arg, int open) { buds_tool_visit(code, arg, strlen(arg), open); }
static const char *draw(int code) {
  g_string_truncate(page, 0);
  buds_tool_draw(code, 1);
  return page->str;
}
static void press(const char *command, int value, const char *text) {
  g_printerr("%s %d %s\n", command, value, text);
  buds_tool_event(command, strlen(command), value, text, strlen(text));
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
    g_printerr("SKIPPED: port %d is in use, its head tracking output was not checked\n", port);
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
  // Compare every embedded entry with the editable source through the public API.
  const char *codes[] = {"de", "en", "ar", "br", "cn", "cz", "es", "fa", "fr",
                         "gr", "hu", "il", "in", "it", "ja", "ko", "nl", "pl",
                         "pt", "ro", "ru", "sk", "sv", "tr", "tw", "ua", "vn"};
  g_autofree char *tsv = NULL;
  assert(g_file_get_contents("assets/languages.tsv", &tsv, NULL, NULL));
  g_auto(GStrv) rows = g_strsplit(tsv, "\n", -1);
  int current = -1;
  for (int i = 0; rows[i]; i++) {
    if (!*rows[i]) continue;
    g_auto(GStrv) fields = g_strsplit(rows[i], "\t", 3);
    assert(g_strv_length(fields) == 3);
    int index = 0;
    while (index < (int)G_N_ELEMENTS(codes) && strcmp(fields[0], codes[index])) index++;
    assert(index < (int)G_N_ELEMENTS(codes));
    if (index != current) {
      current = index;
      pref_set("language", current);
    }
    assert(!strcmp(buds_text(fields[1]), fields[2]));
  }
  pref_set("language", 1);
  assert(!strcmp(buds_text("Hint"), "Hint"));
  assert(!strcmp(buds_text("3 min ago"), "3 min ago"));
  assert(!strcmp(buds_text("Left: {0}, Right: {1}\t5\tOff"),
                 "Left: 5, Right: Off"));
  assert(!strcmp(buds_text("Off\nOn"), "Off\nOn"));
  const char *own = "My headphones";
  assert(buds_text(own) == own);
  pref_set("language", 8);
  assert(!strcmp(buds_text("Left"), "Gauche"));
  // Not translated by the original, so English remains.
  assert(!strcmp(buds_text("Packet monitor"), "Packet monitor"));
  pref_set("language", 2);
  buds_text("Left");
  assert(buds_store_get("rtl"));
  pref_set("language", 0);
  assert(!strcmp(buds_text("Left"), "Links"));
  assert(!buds_store_get("rtl"));
  g_autofree char *path = g_build_filename(g_get_user_config_dir(),
                                           "galaxy-buds-blood", "language.tsv", NULL);
  assert(g_file_set_contents(path, "Left\tCustom left\nRechts\tLegacy right\nmalformed\n", -1, NULL));
  pref_set("language", 27);
  assert(!strcmp(buds_text("Left"), "Custom left"));
  assert(!strcmp(buds_text("Right"), "Legacy right"));
  assert(!strcmp(buds_text("Packet monitor"), "Packet monitor"));
  for (int i = 0; languages()[i]; i++) {
    pref_set("language", i);
    assert(*buds_text("Settings"));
  }
  pref_set("language", 1);
}
static void console_test(const char *mac) {
  buds_tools(3, mac, 17);
  assert(shown == 303);
  // Nothing is kept while the console is closed.
  buds_monitor(1, 160, (unsigned char[]){0x77}, 1);
  visit(3, mac, 1);
  buds_monitor(0, 173, (unsigned char[]){0xab, 0xcd}, 2);
  buds_monitor(1, 160, (unsigned char[]){0x12}, 1);
  const char *text = draw(3);
  assert(strstr(text, "[private]") && !strstr(text, "AB CD") && !strstr(text, "77"));
  assert(strstr(text, "FIND_MY_EARBUDS_START") && strstr(text, "12"));
  // Scrolling back stops following the end.
  assert(strstr(text, "switch||console-follow|1"));
  for (int i = 0; i < 40; i++) buds_monitor(1, 161, (unsigned char[]){i}, 1);
  assert(!strstr(draw(3), "FIND_MY_EARBUDS_START"));
  for (int i = 0; i < 20; i++) press("console-log:wheel", -1, "");
  text = draw(3);
  assert(strstr(text, "FIND_MY_EARBUDS_START") && strstr(text, "switch||console-follow|0"));
  press("console-id", 0, "0x60");
  press("console-data", 0, "01 a0");
  press("console-send", 0, "");
  char line[64] = {0};
  assert(event == -20 && buds_terminal(line, sizeof line));
  assert(g_str_has_prefix(line, "raw 96 0 "));
  assert(!g_ascii_strcasecmp(line + 9, "01A0") ||
         !g_ascii_strcasecmp(line + 9, "01 A0"));
  event = 0;
  press("console-id", 0, "300");
  press("console-send", 0, "");
  assert(!event && strstr(draw(3), "Invalid ID"));
  g_autofree char *file = g_build_filename(g_get_user_config_dir(), "galaxy-buds-blood", "capture.bin", NULL);
  const unsigned char capture[] = {0, 0xfd, 0x11, 0xdd, 0, 0xff};
  console_raw(0, capture, 2);
  console_raw(1, capture, 2);
  console_raw(0, capture + 2, sizeof capture - 2);
  press("console-saved", 1, file);
  g_autofree char *bytes = NULL;
  gsize size = 0;
  assert(g_file_get_contents(file, &bytes, &size, NULL));
  assert(size == sizeof capture && !memcmp(bytes, capture, size));
  GStatBuf info;
  assert(!g_stat(file, &info) && (info.st_mode & 0777) == 0600);
  press("console-clear", 0, "");
  assert(!strstr(draw(3), "FIND_MY"));
  visit(3, mac, 0);
}
static void hidden_test(void) {
  visit(13, "", 1);
  assert(strstr(draw(13), "Write …|hidden-write:0|0"));
  press("hidden-read:0", 0, "");
  expect_line("000C");
  const char *reply = "AT+SERIALNO\r\n+SERIALNO:1,RFABCDEFGHJ\r\nOK";
  buds_monitor(0, 19, (const unsigned char *)reply, strlen(reply));
  const char *text = draw(13);
  assert(strstr(text, "Write …|hidden-write:0|1") && strstr(text, "field|RFABCDEFGHJ|hidden-value:0"));
  assert(strstr(text, "Write …|hidden-write:1|0"));
  // Writing asks once more, and only values of the right length pass.
  press("hidden-value:0", 0, "SHORT");
  press("hidden-write:0", 0, "");
  press("hidden-write:0", 0, "");
  assert(!event && strstr(draw(13), "Required number of characters: 11"));
  press("hidden-value:0", 0, "RFABCDEFGHJ");
  press("hidden-write:0", 0, "");
  assert(!event && strstr(draw(13), "Really do it|hidden-write:0"));
  press("hidden-write:0", 0, "");
  expect_line("000B RFABCDEFGHJ");
  press("hidden-power:2", 0, "");
  assert(!event);
  press("hidden-command", 0, "F012");
  press("hidden-send", 0, "");
  expect_line("F012");
  visit(13, "", 0);
}
static void pose_test(void) {
  int osc = listen_on(9000), track = listen_on(4242);
  pref_set("osc", 1);
  pref_set("opentrack", 1);
  buds_spatial_apply();
  buds_pose(0, 0, 0, 10000, 1);
  // A quarter turn to the left around the vertical axis.
  for (int i = 0; i < 60; i++) {
    g_usleep(10000);
    buds_pose(0, 0, 7071, 7071, 0);
  }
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

static void keys_test(void) {
  visit(1, "", 1);
  assert(strstr(draw(1), "row|SUPER + SHIFT + N"));
  press("keys-edit:0", 0, "");
  press("keys-combo", 0, "SUPER + F9");
  press("keys-store", 0, "");
  g_autofree char *path = g_build_filename(
      g_get_user_config_dir(), "galaxy-buds-blood", "keys.lua", NULL);
  g_autofree char *lua = NULL;
  assert(g_file_get_contents(path, &lua, NULL, NULL));
  assert(strstr(lua, "hl.bind(\"SUPER + F9\", "
                     "hl.dsp.exec_cmd(\"buds-control noise\"))"));
  press("keys-edit:0", 0, "");
  press("keys-combo", 0, "X\") os.exit(\"");
  press("keys-store", 0, "");
  assert(strstr(draw(1), "Invalid keyboard shortcut"));
  // A combination of another own action is refused.
  press("keys-combo", 0, "SHIFT + SUPER + E");
  press("keys-store", 0, "");
  assert(strstr(draw(1), "Already taken: SHIFT + SUPER + E"));
  g_autofree char *kept = NULL;
  assert(g_file_get_contents(path, &kept, NULL, NULL) && !strcmp(kept, lua));
  // Recorded keys fill the field; Escape leaves it alone.
  press("keys-record", 1, "");
  assert(strstr(draw(1), "record||keys-record|1"));
  press("keys-record", 2, "3 #107");
  assert(strstr(draw(1), "field|SUPER + CTRL + K|keys-combo") && strstr(page->str, "record||keys-record|0"));
  press("keys-record", 1, "");
  press("keys-record", 0, "");
  assert(strstr(draw(1), "field|SUPER + CTRL + K|keys-combo") && strstr(page->str, "record||keys-record|0"));
  visit(1, "", 0);
}
static void chart_test(const char *mac) {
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
  visit(4, mac, 1);
  assert(strstr(draw(4), "Hover over a data point") && shapes > 0);
  press("chart-plot:move", 0, "9999.0 100.0 0");
  assert(strstr(draw(4), "60 %"));
  for (int overlay = 0; overlay < 4; overlay++) {
    press("chart-overlay", overlay, "");
    draw(4);
  }
  assert(strstr(page->str, "Host device: Left"));
  press("chart-plot:wheel", -1, "300.0 100.0 0");
  press("chart-plot:wheel", 1, "300.0 100.0 1");
  press("chart-tool", 1, "");
  press("chart-plot:down", 0, "100.0 100.0 0");
  press("chart-plot:move", 0, "300.0 100.0 0");
  press("chart-plot:up", 0, "300.0 100.0 0");
  assert(strstr(draw(4), "Time span: 0"));
  // Another identity must not leave the folder.
  shapes = 0;
  visit(4, "../../etc/passwd!", 1);
  draw(4);
  assert(!shapes);
  visit(4, "", 0);
}
static void updates_test(void) {
  pref_set("downgrade", 1);
  visit(5, "Buds2\tR177XXU0AVDA", 1);
  spin();
  const char *text = draw(5);
  assert(strstr(text, "updates-install:R177XXU0AYF1|1"));
  assert(!strstr(text, "danger") && !strstr(text, "MISMATCH"));
  press("updates-install:R177XXU0AYF1", 0, "");
  assert(strstr(draw(5), "updates-install:R177XXU0AYF1|0"));
  spin();
  assert(chosen);
  visit(5, "", 0);
  visit(5, "Buds2\tR177XXU0AVDA", 1);
  assert(strstr(draw(5), "updates-install:R177XXU0AYF1|1"));
  chosen = 0;
  // The same build is available synchronously and a foreign file stays.
  g_autofree char *cache =
      g_build_filename(g_get_user_cache_dir(), "galaxy-buds-blood", NULL);
  g_autofree char *foreign = g_build_filename(cache, "notes.txt", NULL);
  assert(g_file_set_contents(foreign, "x", -1, NULL));
  press("updates-install:R177XXU0AYF1", 0, "");
  assert(chosen);
  spin();
  g_autoptr(GDir) list = g_dir_open(cache, 0, NULL);
  int files = 0;
  while (g_dir_read_name(list))
    files++;
  assert(files == 2 && g_file_test(foreign, G_FILE_TEST_EXISTS));
  visit(5, "", 0);
}

// Compare a warm room with one forced to rebuild its coefficients every block.
static void audio_test(void) {
  Room room = {0}, reference = {0};
  float x[256], y[256], left[256], right[256], a[256], b[256];
  for (int j = 0; j < 256; ++j) {
    x[j] = sinf(j * .1f);
    y[j] = cosf(j * .2f);
  }
  for (int i = 0; i < 300; ++i) {
    unsigned n = i % 3 ? 256 : 63;
    float rate = i % 17 ? 48000 : 44100;
    float width = i % 23 ? .5f : .65f;
    float goal = i < 100 ? 0 : i < 200 ? sinf(i * .05f) : .2f;
    float wet = i % 7 ? .12f : 0;
    reference.cached_rate = 0;
    buds_render_audio(&room, x, n, y, n, left, n, right, n, n, rate, width, wet, goal);
    buds_render_audio(&reference, x, n, y, n, a, n, b, n, n, rate, width, wet, goal);
    assert(!memcmp(left, a, n * sizeof(float)) && !memcmp(right, b, n * sizeof(float)));
  }
}

int main(void) {
  page = g_string_new(NULL);
  buds_tools_init();
  assert(pref("popuppos") == 5 && pref("angle") == 30);
  const char *mac = "11:22:33:44:55:66";
  buds_tools(6, mac, 17);
  assert(buds_preferred(mac, 17));
  // Every caller shares the same connection and still owns a reference.
  GDBusConnection *first = (GDBusConnection *)buds_bus_get(2, 0, 0);
  GDBusConnection *second = (GDBusConnection *)buds_bus_get(2, 0, 0);
  assert(first && first == second);
  g_object_unref(first);
  g_object_unref(second);
  audio_test();
  languages_test();
  keys_test();

  pref_set("left", 2);
  pref_set("bixby", 3);
  buds_monitor(0, 147, (unsigned char[]){5}, 1);
  assert(event == -4);
  buds_monitor(0, 154, (unsigned char[]){1}, 1);
  assert(event == -5);
  pref_set("middle", 9);
  buds_tools_action(3);
  assert(event == -12);
  event = 0;
  buds_tools(20, "", 0);
  assert(shown == 220 && strstr(draw(20), "action-select:0"));
  console_test(mac);
  hidden_test();
  pose_test();

  buds_tools(12, "", 0);
  assert(shown == 212 && strstr(draw(12), "choice|Headphones|devices-model:11:22:33:44:55:66|0"));
  chart_test(mac);
  updates_test();
  assert(changes > 0);

  // The preview must not leave example values behind.
  levels = (Levels){255, 255, 255, 0, 0, ""};
  buds_popup_demo();
  assert(!*levels.name && levels.left == 255 && popups == 1);
  levels = (Levels){83, 78, 51, 0x11, 0, "Galaxy Buds2"};
  buds_popup_show();
  assert(popups == 2);
  buds_tools_save();
  for (int i = 0; i < 100; ++i) pref_set("test-burst", i);
  uintptr_t timer = buds_store_get("buds_tools_unsaved");
  assert(timer);
  int rev = buds_settings_revision();
  pref_set("test-burst", 99);
  assert(buds_settings_revision() == rev && buds_store_get("buds_tools_unsaved") == timer);
  buds_tools_save();
  assert(!buds_store_get("buds_tools_unsaved"));
  pref_set("test-burst", 99);
  assert(!buds_store_get("buds_tools_unsaved"));
  g_autoptr(GKeyFile) saved = g_key_file_new();
  g_autofree char *config = g_build_filename(g_get_user_config_dir(), "galaxy-buds-blood", "desktop.ini", NULL);
  assert(g_key_file_load_from_file(saved, config, G_KEY_FILE_NONE, NULL));
  assert(g_key_file_get_integer(saved, "Desktop", "test-burst", NULL) == 99);
  return 0;
}
