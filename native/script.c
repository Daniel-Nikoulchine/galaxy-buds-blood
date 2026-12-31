#include <glib.h>
#include <lauxlib.h>
#include <lua.h>
#include <lualib.h>
#include <stddef.h>
#include <stdlib.h>

// Script state shared with src/lua.blood. VM management lives in Blood.
typedef struct {
  lua_State *vms[16];
  lua_State *vm;
  int pending;
  char *last;
  size_t last_len;
} BudsScriptState;
BudsScriptState buds_script_state;

// Lua is loaded on the first script, so installations without scripts do not
// map the library. Every call below goes through this table.
#define FUNCTIONS(X) \
  X(luaL_newstate) \
  X(lua_close) \
  X(lua_getallocf) \
  X(lua_setallocf) \
  X(lua_gc) \
  X(lua_pcallk) \
  X(luaL_checklstring) \
  X(luaL_error) \
  X(lua_pushboolean) \
  X(lua_pushlstring) \
  X(lua_pushinteger) \
  X(lua_pushnil) \
  X(lua_pushstring) \
  X(lua_pushcclosure) \
  X(lua_createtable) \
  X(lua_rawset) \
  X(luaL_requiref) \
  X(luaL_loadbufferx) \
  X(lua_sethook) \
  X(lua_getglobal) \
  X(lua_setglobal) \
  X(lua_settop) \
  X(lua_tolstring) \
  X(luaopen_base) \
  X(luaopen_string) \
  X(luaopen_table) \
  X(luaopen_utf8) \
  X(luaopen_math)
#define LIBRARY "liblua.so.5.5"
#define FALLBACK "liblua.so"
#include "optional.h"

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
  if (!available()) return NULL;
  lua_State *L = api.luaL_newstate();
  Meter *m = L ? calloc(1, sizeof *m) : NULL;
  if (!m) {
    if (L)
      api.lua_close(L);
    return NULL;
  }
  m->inner = api.lua_getallocf(L, &m->data);
  m->used = api.lua_gc(L, LUA_GCCOUNT) * 1024ll + api.lua_gc(L, LUA_GCCOUNTB);
  api.lua_setallocf(L, metered, m);
  return L;
}
void buds_lua_close(lua_State *L) {
  void *m;
  api.lua_getallocf(L, &m);
  api.lua_close(L);
  free(m);
}
int buds_lua_call(lua_State *L, int count) {
  void *ud;
  api.lua_getallocf(L, &ud);
  Meter *m = ud;
  m->strict = 1;
  int status = api.lua_pcallk(L, count, 0, 0, 0, NULL);
  m->strict = 0;
  if (status == LUA_OK && count == 0)
    api.lua_gc(L, LUA_GCCOLLECT);
  return status;
}

int buds_script_command(const char *key, size_t n);

int buds_lua_command(lua_State *L) {
  size_t n;
  const char *key = api.luaL_checklstring(L, 1, &n);
  int accepted = buds_script_command(key, n);
  if (accepted < 0)
    return api.luaL_error(L, "unknown command: %s", key);
  api.lua_pushboolean(L, accepted);
  return 1;
}

void buds_lua_timeout(lua_State *L, lua_Debug *ar) {
  (void)ar;
  api.luaL_error(L, "instruction limit exceeded");
}

void buds_lua_requiref(lua_State *L, const char *name, lua_CFunction open, int global) {
  api.luaL_requiref(L, name, open, global);
}
int buds_lua_loadbuffer(lua_State *L, const char *data, size_t size, const char *name, const char *mode) {
  return api.luaL_loadbufferx(L, data, size, name, mode);
}
void buds_lua_sethook(lua_State *L, lua_Hook hook, int mask, int count) {
  api.lua_sethook(L, hook, mask, count);
}
const char *buds_lua_tolstring(lua_State *L, int index, size_t *size) {
  return api.lua_tolstring(L, index, size);
}
int buds_lua_getglobal(lua_State *L, const char *name) {
  return api.lua_getglobal(L, name);
}
void buds_lua_setglobal(lua_State *L, const char *name) {
  api.lua_setglobal(L, name);
}
void buds_lua_settop(lua_State *L, int index) {
  api.lua_settop(L, index);
}
void buds_lua_pushnil(lua_State *L) {
  api.lua_pushnil(L);
}
const char *buds_lua_pushstring(lua_State *L, const char *text) {
  return api.lua_pushstring(L, text);
}
const char *buds_lua_pushlstring(lua_State *L, const char *data, size_t size) {
  return api.lua_pushlstring(L, data, size);
}
void buds_lua_pushinteger(lua_State *L, lua_Integer value) {
  api.lua_pushinteger(L, value);
}
void buds_lua_pushboolean(lua_State *L, int value) {
  api.lua_pushboolean(L, value);
}
void buds_lua_pushcclosure(lua_State *L, lua_CFunction function, int count) {
  api.lua_pushcclosure(L, function, count);
}
void buds_lua_createtable(lua_State *L, int array, int fields) {
  api.lua_createtable(L, array, fields);
}
void buds_lua_rawset(lua_State *L, int index) {
  api.lua_rawset(L, index);
}
int buds_lua_open_base(lua_State *L) { return api.luaopen_base(L); }
int buds_lua_open_string(lua_State *L) { return api.luaopen_string(L); }
int buds_lua_open_table(lua_State *L) { return api.luaopen_table(L); }
int buds_lua_open_utf8(lua_State *L) { return api.luaopen_utf8(L); }
int buds_lua_open_math(lua_State *L) { return api.luaopen_math(L); }
