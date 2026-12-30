#include <lauxlib.h>
#include <lua.h>
#include <stddef.h>
#include <stdlib.h>

// State shared with src/lua.blood. VM management lives in Blood.
typedef struct {
  lua_State *vms[16];
  lua_State *vm;
  int pending;
  char *last;
  size_t last_len;
} BudsScriptState;
BudsScriptState buds_script_state;

// Every script may use up to 64 MiB. The limit only applies inside a protected
// call, because Lua ends the whole program when an unprotected one fails.
#define SCRIPT_MEMORY (64ll << 20)
typedef struct {
  lua_Alloc inner;
  void *data;
  long long used;
  int strict;
} Meter;

static void *metered(void *ud, void *ptr, size_t old, size_t size) {
  Meter *m = ud;
  long long before = ptr ? (long long)old : 0;
  long long after = m->used - before + (long long)size;
  if (m->strict && (long long)size > before && after > SCRIPT_MEMORY)
    return NULL;
  void *result = m->inner(m->data, ptr, old, size);
  if (result || !size)
    m->used = after;
  return result;
}
lua_State *buds_lua_new(void) {
  lua_State *L = luaL_newstate();
  Meter *m = L ? calloc(1, sizeof *m) : NULL;
  if (!m) {
    if (L)
      lua_close(L);
    return NULL;
  }
  m->inner = lua_getallocf(L, &m->data);
  m->used = lua_gc(L, LUA_GCCOUNT) * 1024ll + lua_gc(L, LUA_GCCOUNTB);
  lua_setallocf(L, metered, m);
  return L;
}
void buds_lua_close(lua_State *L) {
  void *m;
  lua_getallocf(L, &m);
  lua_close(L);
  free(m);
}
int buds_lua_call(lua_State *L, int count) {
  void *ud;
  lua_getallocf(L, &ud);
  Meter *m = ud;
  m->strict = 1;
  int status = lua_pcall(L, count, 0, 0);
  m->strict = 0;
  return status;
}

int buds_script_command(const char *key, size_t n);

int buds_lua_command(lua_State *L) {
  size_t n;
  const char *key = luaL_checklstring(L, 1, &n);
  int accepted = buds_script_command(key, n);
  if (accepted < 0)
    return luaL_error(L, "unknown command: %s", key);
  lua_pushboolean(L, accepted);
  return 1;
}

void buds_lua_timeout(lua_State *L, lua_Debug *ar) {
  (void)ar;
  luaL_error(L, "instruction limit exceeded");
}
