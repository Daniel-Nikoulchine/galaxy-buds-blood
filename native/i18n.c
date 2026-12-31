#define _GNU_SOURCE
#include "app.h"
#include <stddef.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

#include "translations.h"

static const char *names[] = {
    "Deutsch",    "English",    "العربية",    "Português (Brasil)",
    "简体中文",   "Čeština",    "Español",    "فارسی",
    "Français",   "Ελληνικά",   "Magyar",     "עברית",
    "Indonesia",  "Italiano",   "日本語",     "한국어",
    "Nederlands", "Polski",     "Português",  "Română",
    "Русский",    "Slovenčina", "Svenska",    "Türkçe",
    "繁體中文",   "Українська", "Tiếng Việt", "Custom (language.tsv)",
    NULL};

typedef struct {
  GHashTable *words;
  GString *filled;
  GString *lines;
  int current;
} I18nState;

int buds_settings_revision(void);
int buds_current_language(void) {
  static int revision = -1, language;
  int now = buds_settings_revision();
  if (revision != now) {
    language = pref("language");
    revision = now;
  }
  return language;
}

static I18nState state = {NULL, NULL, NULL, -1};

I18nState *buds_i18n_state(void) { return &state; }
// Keep the legacy German key migration in Blood for custom files only.
uintptr_t buds_i18n_load(const char *code, size_t *size) {
  bool custom = !strcmp(code, "custom");
  GString *legacy = custom ? g_string_new(NULL) : NULL;
  *size = 0;
  for (size_t i = 0; i < G_N_ELEMENTS(ranges); ++i) {
    if (strcmp(ranges[i].code, custom ? "de" : code)) continue;
    const char *p = data + ranges[i].start;
    const char *end = data + ranges[i].end;
    while (p < end) {
      unsigned offset = (unsigned char)p[0] | ((unsigned char)p[1] << 8);
      const char *key = data + offset;
      const char *value = p + 2;
      if (legacy)
        g_string_append_printf(legacy, "de\t%s\t%s\n", key, value);
      else
        g_hash_table_replace(state.words, g_strdup(key), g_strdup(value));
      p = value + strlen(value) + 1;
    }
    uintptr_t page = (uintptr_t)getpagesize();
    uintptr_t first = ((uintptr_t)(data + ranges[i].start) + page - 1) & ~(page - 1);
    uintptr_t last = (uintptr_t)end & ~(page - 1);
    if (last > first) madvise((void *)first, last - first, MADV_DONTNEED);
    break;
  }
  if (!legacy) return 0;
  *size = legacy->len;
  return (uintptr_t)g_string_free(legacy, FALSE);
}
uintptr_t buds_text_separator(const char *text, int byte) { return (uintptr_t)strchr(text, byte); }
const char *buds_i18n_cstr(const void *pointer) {
  return (const char *)pointer;
}
const char **languages(void) { return names; }
