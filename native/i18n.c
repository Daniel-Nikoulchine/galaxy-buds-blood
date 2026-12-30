#include "app.h"
#include <stddef.h>

// C side of src/i18n.blood: only embedded translation data, the language name
// list and the persistent state/buffers whose addresses survive buds_text.
static const char table[] = {
#embed "../assets/languages.tsv" suffix(, 0)
};

static const char *names[] = {
    "Deutsch",    "English",    "العربية",    "Português (Brasil)",
    "简体中文",   "Čeština",    "Español",    "فارسی",
    "Français",   "Ελληνικά",   "Magyar",     "עברית",
    "Indonesia",  "Italiano",   "日本語",     "한국어",
    "Nederlands", "Polski",     "Português",  "Română",
    "Русский",    "Slovenčina", "Svenska",    "Türkçe",
    "繁體中文",   "Українська", "Tiếng Việt", "Eigene (language.tsv)",
    NULL};

typedef struct {
  GHashTable *words;
  GString *filled;
  GString *lines;
  GString *out;
  int current;
} I18nState;

static I18nState state = {NULL, NULL, NULL, NULL, -1};

I18nState *buds_i18n_state(void) { return &state; }
const unsigned char *buds_i18n_table(void) {
  return (const unsigned char *)table;
}
size_t buds_i18n_table_size(void) { return sizeof table - 1; }
const char *buds_i18n_cstr(const void *pointer) {
  return (const char *)pointer;
}
const char **languages(void) { return names; }
