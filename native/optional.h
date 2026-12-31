// Define FUNCTIONS and LIBRARY before including this file. Resolve the
// complete API once, before starting any audio callbacks or checking a file.
#include <dlfcn.h>
#define DECLARE(name) __typeof__(&name) name;
static struct { FUNCTIONS(DECLARE) } api;
#undef DECLARE

static bool available(void) {
  static gsize state;
  if (g_once_init_enter(&state)) {
    void *lib = dlopen(LIBRARY, RTLD_NOW | RTLD_LOCAL);
#ifdef FALLBACK
    if (!lib) lib = dlopen(FALLBACK, RTLD_NOW | RTLD_LOCAL);
#undef FALLBACK
#endif
    bool ok = lib != NULL;
#define LOAD(name) if (ok) { api.name = dlsym(lib, #name); ok = api.name != NULL; }
    FUNCTIONS(LOAD)
#undef LOAD
    g_once_init_leave(&state, ok ? 1 : 2);
  }
  return state == 1;
}
#undef FUNCTIONS
#undef LIBRARY
