// megui: runs a Lua script with MeGUI built in.  megui app.lua [arguments]
#include <cstdio>
#include <cstring>
extern "C" {
#include <lauxlib.h>
#include <lua.h>
#include <lualib.h>
int luaopen_megui(lua_State* L);
}

static int start(lua_State* L) {
    int argc = (int)lua_tointeger(L, 1);
    char** argv = (char**)lua_touserdata(L, 2);
    luaL_openlibs(L);
    luaL_getsubtable(L, LUA_REGISTRYINDEX, LUA_PRELOAD_TABLE);
    lua_pushcfunction(L, luaopen_megui);
    lua_setfield(L, -2, "megui");
    lua_createtable(L, argc, 1);
    for (int i = 0; i < argc; i++) { lua_pushstring(L, argv[i]); lua_rawseti(L, -2, i - 1); }
    lua_setglobal(L, "arg");
    // require() also finds files beside the script
    const char *script = argv[1], *slash = nullptr;
    for (const char* p = script; *p; p++) if (*p == '/' || *p == '\\') slash = p;
    lua_getglobal(L, "package");
    lua_pushlstring(L, slash ? script : "./", slash ? (size_t)(slash - script) + 1 : 2);
    lua_pushliteral(L, "?.lua;");
    lua_getfield(L, -3, "path");
    lua_concat(L, 3);
    lua_setfield(L, -2, "path");
    if (luaL_loadfile(L, script)) return lua_error(L);
    for (int i = 2; i < argc; i++) lua_pushstring(L, argv[i]);
    lua_call(L, argc - 2, 0);
    return 0;
}
static int message(lua_State* L) {
    const char* m = lua_tostring(L, 1);
    if (m && strstr(m, "\nstack traceback:")) return 1; // ui.run already added one
    luaL_traceback(L, L, m ? m : "error", 1);
    return 1;
}

int main(int argc, char** argv) {
    if (argc < 2 || !strcmp(argv[1], "--help")) { printf("Usage: megui script.lua [arguments]\n"); return argc < 2; }
    lua_State* L = luaL_newstate();
    if (!L) return 1;
    lua_pushcfunction(L, message);
    lua_pushcfunction(L, start);
    lua_pushinteger(L, argc);
    lua_pushlightuserdata(L, argv);
    int bad = lua_pcall(L, 2, 0, 1);
    if (bad) fprintf(stderr, "megui: %s\n", lua_tostring(L, -1));
    lua_close(L);
    return bad != 0;
}
