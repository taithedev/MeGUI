// MeGUI for Lua. Works with Lua 5.1 to 5.4 and LuaJIT.
//
// Lua errors use longjmp, so no function here may own a C++ object that needs a destructor.
#include "megui.h"
#include <vector>
#include <cstdio>
#include <cstring>
extern "C" {
#include <lauxlib.h>
#include <lua.h>
#include <lualib.h>
}
#if LUA_VERSION_NUM < 502
#define lua_rawlen lua_objlen
#endif
// Lua 5.1 has no luaL_setfuncs, but LuaJIT does and also reports version 5.1.
static void set_functions(lua_State* L, const luaL_Reg* l) { for (; l->name; l++) { lua_pushcfunction(L, l->func); lua_setfield(L, -2, l->name); } }
#if defined(_WIN32)
#define EXPORT extern "C" __declspec(dllexport)
#else
#define EXPORT extern "C" __attribute__((visibility("default")))
#endif

namespace {
bool running = false; // the core has one global context

const char* str(lua_State* L, int i) { return luaL_checkstring(L, i); }
const char* opt(lua_State* L, int i, const char* d = "") { return luaL_optstring(L, i, d); }
float num(lua_State* L, int i) { return (float)luaL_checknumber(L, i); }
float optnum(lua_State* L, int i, double d) { return (float)luaL_optnumber(L, i, d); }
int integer(lua_State* L, int i) { return (int)luaL_checknumber(L, i); }
unsigned color(lua_State* L, int i) { return (unsigned)(long long)luaL_checknumber(L, i); }
int boolean(lua_State* L, bool b) { lua_pushboolean(L, b); return 1; }
const char* const LEVELS[] = {"info", "success", "warning", "error", nullptr};
int level(lua_State* L, int i, const char* d = "info") { return luaL_checkoption(L, i, d, LEVELS); }

// Runs the function at i, then closes the part, also when the function fails.
int body(lua_State* L, int i, void (*end)(), int args = 0) {
    if (!lua_isfunction(L, i)) { end(); return luaL_argerror(L, i, "function expected"); }
    lua_pushvalue(L, i);
    if (args) lua_insert(L, -1 - args);
    int bad = lua_pcall(L, args, 0, 0);
    end();
    return bad ? lua_error(L) : 0;
}
// Lets title, icon and the function be given as (title, fn) or (title, icon, fn).
int find_function(lua_State* L, int from) {
    for (int i = from; i <= lua_gettop(L); i++) if (lua_isfunction(L, i)) return i;
    return luaL_argerror(L, from, "function expected");
}
const char* before(lua_State* L, int i, int fn) { return i < fn ? opt(L, i) : ""; }
float before_num(lua_State* L, int i, int fn, float d) { return i < fn ? optnum(L, i, d) : d; }

// Copies a list of strings to memory owned by Lua. The strings stay alive through the list.
const char** list(lua_State* L, int i, int* n) {
    luaL_checktype(L, i, LUA_TTABLE);
    *n = (int)lua_rawlen(L, i);
    auto items = (const char**)lua_newuserdata(L, sizeof(char*) * (size_t)(*n + 1));
    for (int k = 0; k < *n; k++) {
        lua_rawgeti(L, i, k + 1);
        if (lua_type(L, -1) != LUA_TSTRING) luaL_error(L, "item %d must be a string", k + 1);
        items[k] = lua_tostring(L, -1);
        lua_pop(L, 1);
    }
    return items;
}
const float* floats(lua_State* L, int i, int* n) {
    if (lua_isnoneornil(L, i)) { *n = 0; return nullptr; }
    luaL_checktype(L, i, LUA_TTABLE);
    *n = (int)lua_rawlen(L, i);
    auto v = (float*)lua_newuserdata(L, sizeof(float) * (size_t)(*n + 1));
    for (int k = 0; k < *n; k++) { lua_rawgeti(L, i, k + 1); v[k] = (float)lua_tonumber(L, -1); lua_pop(L, 1); }
    return v;
}
char* buffer(lua_State* L, int i, size_t room, int* cap) {
    size_t n = 0;
    const char* s = lua_isnoneornil(L, i) ? "" : luaL_checklstring(L, i, &n);
    n = strlen(s); // the core stops at a zero byte
    auto b = (char*)lua_newuserdata(L, n + room);
    memset(b, 0, n + room);
    memcpy(b, s, n);
    *cap = (int)(n + room);
    return b;
}

// ---- app ----------------------------------------------------------------------

bool option(lua_State* L, int t, const char* name) {
    if (!lua_istable(L, t)) return false;
    lua_getfield(L, t, name);
    bool v = lua_toboolean(L, -1) != 0;
    lua_pop(L, 1);
    return v;
}
int traceback(lua_State* L) {
    if (!lua_isstring(L, 1)) return 1;
    lua_getglobal(L, "debug");
    if (!lua_istable(L, -1)) return lua_settop(L, 1), 1;
    lua_getfield(L, -1, "traceback");
    lua_pushvalue(L, 1);
    lua_pushinteger(L, 2);
    lua_call(L, 2, 1);
    return 1;
}
#ifndef MEGUI_LUA_NO_APP
int run(lua_State* L) {
    const char* title = str(L, 1);
    int w = integer(L, 2), h = integer(L, 3), fn = find_function(L, 4);
    if (running) return luaL_error(L, "MeGUI is already running");
    unsigned flags = option(L, 4, "system_frame") ? 0u : unsigned(MG_APP_BORDERLESS | MG_APP_TRANSPARENT);
    if (option(L, 4, "fixed_size")) flags |= MG_APP_FIXED_SIZE;
    if (option(L, 4, "no_vsync")) flags |= MG_APP_NO_VSYNC;
    if (option(L, 4, "hidden")) flags |= MG_APP_HIDDEN;
    if (option(L, 4, "power_save")) flags |= MG_APP_POWER_SAVE;
    if (option(L, 4, "square")) flags |= MG_APP_SQUARE;
    if (option(L, 4, "single_window")) flags |= MG_APP_SINGLE_WINDOW;
    if (option(L, 4, "no_gamepad")) flags |= MG_APP_NO_GAMEPAD;
    if (!mg_app_open(title, w, h, flags)) return luaL_error(L, "MeGUI: %s", mg_error());
    running = true;
    int bad = 0;
    while (!bad && mg_app_begin()) {
        lua_pushcfunction(L, traceback);
        lua_pushvalue(L, fn);
        bad = lua_pcall(L, 0, 0, -2);
        mg_app_end();
        if (!bad) lua_pop(L, 1);
    }
    mg_app_close();
    running = false;
    return bad ? lua_error(L) : 0;
}
int quit(lua_State*) { mg_app_quit(); return 0; }
#endif

// ---- structure -------------------------------------------------------------------

int window(lua_State* L) {
    const char* title = str(L, 1);
    int fn = find_function(L, 2);
    float w = before_num(L, 2, fn, 0), h = before_num(L, 3, fn, 0);
    unsigned flags = w > 0 ? 0u : unsigned(MG_WINDOW_FILL);
    if (fn > 4) {
        if (option(L, 4, "no_move")) flags |= MG_WINDOW_NO_MOVE;
        if (option(L, 4, "no_resize")) flags |= MG_WINDOW_NO_RESIZE;
        if (option(L, 4, "glass")) flags |= MG_WINDOW_GLASS;
        if (option(L, 4, "no_shadow")) flags |= MG_WINDOW_NO_SHADOW;
    }
    if (!mg_window_begin(title, w, h, flags)) { mg_window_end(); return 0; }
    return body(L, fn, mg_window_end);
}
int window_position(lua_State* L) { mg_window_position(num(L, 1), num(L, 2)); return 0; }
int window_controls(lua_State* L) { return boolean(L, mg_window_controls()); }
int sidebar(lua_State* L) {
    static const char* const STYLES[] = {"full", "stacked", "icons", nullptr};
    int fn = find_function(L, 1), style = fn > 1 ? luaL_checkoption(L, 1, "full", STYLES) : 0;
    mg_sidebar_begin(style, before_num(L, 2, fn, 0));
    return body(L, fn, mg_sidebar_end);
}
int sidebar_bottom(lua_State*) { mg_sidebar_bottom(); return 0; }
int brand(lua_State* L) { mg_brand(str(L, 1), opt(L, 2), opt(L, 3)); return 0; }
int nav_group(lua_State* L) { mg_nav_group(str(L, 1)); return 0; }
// (label, icon, current, value) -> current, clicked
int choose(lua_State* L, int (*f)(const char*, const char*, int*, int)) {
    const char *label = str(L, 1), *icon = opt(L, 2);
    luaL_checkany(L, 4);
    int cur = lua_rawequal(L, 3, 4), was = cur;
    int r = f(label, icon, &cur, 1);
    lua_pushvalue(L, !was && cur ? 4 : 3);
    lua_pushboolean(L, r);
    return 2;
}
int nav(lua_State* L) { return choose(L, mg_nav_item); }
int leaf(lua_State* L) { return choose(L, mg_tree_leaf); }
int radio(lua_State* L) {
    const char* label = str(L, 1);
    luaL_checkany(L, 3);
    int cur = lua_rawequal(L, 2, 3), was = cur, r = mg_radio(label, &cur, 1);
    lua_pushvalue(L, !was && cur ? 3 : 2);
    lua_pushboolean(L, r);
    return 2;
}
// (label, icon, selected, value, fn(selected) -> selected) -> selected
int tree(lua_State* L) {
    const char *label = str(L, 1), *icon = opt(L, 2);
    luaL_checktype(L, 5, LUA_TFUNCTION);
    lua_settop(L, 5);
    int cur = lua_rawequal(L, 3, 4), was = cur, open = mg_tree_begin(label, icon, &cur, 1);
    lua_pushvalue(L, !was && cur ? 4 : 3);
    if (!open) return 1;
    lua_pushvalue(L, 5);
    lua_pushvalue(L, 6);
    int bad = lua_pcall(L, 1, 1, 0);
    mg_tree_end();
    if (bad) return lua_error(L);
    if (lua_isnil(L, -1)) lua_pop(L, 1);
    return 1;
}
int profile(lua_State* L) { return boolean(L, mg_profile(str(L, 1), opt(L, 2))); }
int header(lua_State* L) { mg_header_begin(); return body(L, 1, mg_header_end); }
int header_right(lua_State*) { mg_header_right(); return 0; }
int title(lua_State* L) { mg_title(str(L, 1), opt(L, 2)); return 0; }
int icon_button(lua_State* L) { return boolean(L, mg_icon_button(str(L, 1), str(L, 2), opt(L, 3))); }
int footer(lua_State* L) { mg_footer(str(L, 1), opt(L, 2)); return 0; }
int content(lua_State* L) { mg_content_begin(); return body(L, 1, mg_content_end); }
int columns(lua_State* L) { mg_columns_begin(integer(L, 1)); return body(L, 2, mg_columns_end); }
int next_column(lua_State*) { mg_column_next(); return 0; }
int row(lua_State* L) { mg_row_begin(integer(L, 1)); return body(L, 2, mg_row_end); }
int card(lua_State* L) { int fn = find_function(L, 2); mg_card_begin(str(L, 1), before(L, 2, fn)); return body(L, fn, mg_card_end); }
int card_toggle(lua_State* L) {
    const char *t = str(L, 1), *icon = opt(L, 2);
    luaL_checktype(L, 4, LUA_TFUNCTION);
    int v = lua_toboolean(L, 3);
    mg_card_toggle_begin(t, icon, &v);
    body(L, 4, mg_card_end);
    return boolean(L, v != 0);
}
int panel(lua_State* L) { int fn = find_function(L, 2); mg_panel_begin(str(L, 1), before(L, 2, fn), before_num(L, 3, fn, 0)); return body(L, fn, mg_panel_end); }
int scroll(lua_State* L) { int fn = find_function(L, 2); mg_scroll_begin(str(L, 1), before_num(L, 2, fn, 0)); return body(L, fn, mg_scroll_end); }
// (id, direction, ratio, first, second [, height]) -> ratio
int split(lua_State* L) {
    static const char* const DIRS[] = {"side", "stacked", nullptr};
    const char* id = str(L, 1);
    int dir = luaL_checkoption(L, 2, "side", DIRS);
    float ratio = num(L, 3), height = optnum(L, 6, 0);
    luaL_checktype(L, 4, LUA_TFUNCTION);
    luaL_checktype(L, 5, LUA_TFUNCTION);
    mg_split_begin(id, dir, &ratio, height);
    lua_pushvalue(L, 4);
    int bad = lua_pcall(L, 0, 0, 0);
    mg_split_next();
    if (!bad) { lua_pushvalue(L, 5); bad = lua_pcall(L, 0, 0, 0); }
    mg_split_end();
    if (bad) return lua_error(L);
    lua_pushnumber(L, ratio);
    return 1;
}

// ---- controls ------------------------------------------------------------------------

int button(lua_State* L) {
    static const char* const STYLES[] = {"default", "accent", "ghost", "danger", "glass", nullptr};
    return boolean(L, mg_button_ex(str(L, 1), opt(L, 3), luaL_checkoption(L, 2, "default", STYLES)));
}
int two_state(lua_State* L, int (*f)(const char*, int*)) {
    int v = lua_toboolean(L, 2), r = f(str(L, 1), &v);
    lua_pushboolean(L, v);
    lua_pushboolean(L, r);
    return 2;
}
int toggle(lua_State* L) { return two_state(L, mg_toggle); }
int checkbox(lua_State* L) { return two_state(L, mg_checkbox); }
int number_result(lua_State* L, double v, int r) { lua_pushnumber(L, v); lua_pushboolean(L, r); return 2; }
int slider(lua_State* L) {
    float v = num(L, 2), was = v;
    int r = mg_slider_float(str(L, 1), &v, num(L, 3), num(L, 4), opt(L, 5, "%.2f"));
    if (v == was) { lua_pushvalue(L, 2); lua_pushboolean(L, r); return 2; } // keep the exact number
    return number_result(L, v, r);
}
int slider_int(lua_State* L) {
    int v = integer(L, 2), r = mg_slider_int(str(L, 1), &v, integer(L, 3), integer(L, 4), opt(L, 5, "%d"));
    lua_pushinteger(L, v);
    lua_pushboolean(L, r);
    return 2;
}
int range(lua_State* L) {
    float a = num(L, 2), b = num(L, 3);
    int r = mg_range(str(L, 1), &a, &b, num(L, 4), num(L, 5), opt(L, 6, "%.0f"));
    lua_pushnumber(L, a);
    lua_pushnumber(L, b);
    lua_pushboolean(L, r);
    return 3;
}
int number(lua_State* L) {
    float v = num(L, 2), was = v;
    int r = mg_number(str(L, 1), &v, optnum(L, 3, 1), optnum(L, 4, -1e9), optnum(L, 5, 1e9), opt(L, 6, "%.0f"));
    if (v == was) { lua_pushvalue(L, 2); lua_pushboolean(L, r); return 2; }
    return number_result(L, v, r);
}
// Lua lists start at 1.
int pick(lua_State* L, int (*f)(const char*, const char* const*, int, int*)) {
    const char* id = str(L, 1);
    int cur = integer(L, 2) - 1, n;
    const char** items = list(L, 3, &n);
    int r = f(id, items, n, &cur);
    lua_pushinteger(L, cur + 1);
    lua_pushboolean(L, r);
    return 2;
}
int combo_order(const char* l, const char* const* items, int n, int* cur) { return mg_combo(l, cur, items, n); }
int combo(lua_State* L) { return pick(L, combo_order); }
int tabs(lua_State* L) { return pick(L, mg_tabs); }
// (id, current, items, icons) -> current, changed
int tab_bar(lua_State* L) {
    int n, k;
    const char** items = list(L, 3, &n);
    const char** icons = list(L, 4, &k);
    if (k != n) return luaL_argerror(L, 4, "one icon for each item");
    int at = integer(L, 2) - 1, r = mg_tab_bar(str(L, 1), items, icons, n, &at);
    lua_pushinteger(L, at + 1);
    lua_pushboolean(L, r);
    return 2;
}
// (label, value, icon [, detail]) -> value, changed
int tile(lua_State* L) {
    int v = lua_toboolean(L, 2), r = mg_tile(str(L, 1), opt(L, 4), str(L, 3), &v);
    lua_pushboolean(L, v);
    lua_pushboolean(L, r);
    return 2;
}
int rating(lua_State* L) {
    int v = integer(L, 2), r = mg_rating(str(L, 1), &v, (int)luaL_optnumber(L, 3, 5));
    lua_pushinteger(L, v);
    lua_pushboolean(L, r);
    return 2;
}
// (label, set, items) -> changed. Updates set[item] = true or nil.
template <class F> int some(lua_State* L, F&& control) {
    const char* label = str(L, 1);
    luaL_checktype(L, 2, LUA_TTABLE);
    int n;
    const char** items = list(L, 3, &n);
    if (n > 32) return luaL_argerror(L, 3, "at most 32 items");
    unsigned mask = 0;
    for (int i = 0; i < n; i++) { lua_getfield(L, 2, items[i]); if (lua_toboolean(L, -1)) mask |= 1u << i; lua_pop(L, 1); }
    unsigned was = mask;
    int r = control(label, &mask, items, n);
    for (int i = 0; i < n; i++) if ((mask ^ was) >> i & 1) { if (mask >> i & 1) lua_pushboolean(L, 1); else lua_pushnil(L); lua_setfield(L, 2, items[i]); }
    return boolean(L, r);
}
int multi_combo(lua_State* L) { return some(L, mg_multi_combo); }
int chips(lua_State* L) { return some(L, [](const char* l, unsigned* m, const char* const* i, int n) { return mg_chips(l, i, n, m); }); }
int keybind(lua_State* L) {
    int k = (int)luaL_optnumber(L, 2, 0), r = mg_keybind(str(L, 1), &k);
    lua_pushinteger(L, k);
    lua_pushboolean(L, r);
    return 2;
}
// (label, {r, g, b, a}) -> changed. Updates the table.
int color_control(lua_State* L) {
    const char* label = str(L, 1);
    luaL_checktype(L, 2, LUA_TTABLE);
    float c[4], was[4];
    for (int i = 0; i < 4; i++) { lua_rawgeti(L, 2, i + 1); was[i] = c[i] = lua_isnil(L, -1) ? 1.f : (float)lua_tonumber(L, -1); lua_pop(L, 1); }
    int r = mg_color(label, c);
    if (memcmp(c, was, sizeof c)) for (int i = 0; i < 4; i++) { lua_pushnumber(L, c[i]); lua_rawseti(L, 2, i + 1); }
    return boolean(L, r);
}
int selectable(lua_State* L) { return boolean(L, mg_selectable(str(L, 1), opt(L, 3), lua_toboolean(L, 2))); }
int text_result(lua_State* L, int from, const char* b, int r) {
    if (r) lua_pushstring(L, b); else if (lua_isnoneornil(L, from)) lua_pushliteral(L, ""); else lua_pushvalue(L, from);
    lua_pushboolean(L, r);
    return 2;
}
unsigned text_flags(lua_State* L, int t) {
    return (option(L, t, "password") ? MG_TEXT_PASSWORD : 0u) | (option(L, t, "read_only") ? MG_TEXT_READ_ONLY : 0u) | (option(L, t, "line_numbers") ? MG_TEXT_LINE_NUMBERS : 0u) | (option(L, t, "code") ? MG_TEXT_CODE : 0u);
}
int search(lua_State* L) {
    int cap;
    const char *id = str(L, 1), *hint = opt(L, 3, "Search");
    char* b = buffer(L, 2, 512, &cap);
    return text_result(L, 2, b, mg_search(id, b, cap, hint));
}
int input(lua_State* L) {
    int cap;
    const char *label = str(L, 1), *hint = opt(L, 3);
    unsigned flags = text_flags(L, 4);
    char* b = buffer(L, 2, 4096, &cap);
    return text_result(L, 2, b, mg_input_text(label, b, cap, hint, flags));
}
int text_area(lua_State* L) {
    int cap;
    const char* id = str(L, 1);
    float h = optnum(L, 3, 0);
    unsigned flags = text_flags(L, 4);
    char* b = buffer(L, 2, 65536, &cap);
    return text_result(L, 2, b, mg_text_area(id, b, cap, h, flags));
}

// ---- text, feedback and data -----------------------------------------------------------

int text(lua_State* L) { if (lua_isnoneornil(L, 2)) mg_text(str(L, 1)); else mg_text_colored(str(L, 1), color(L, 2)); return 0; }
int muted(lua_State* L) { mg_text_muted(str(L, 1)); return 0; }
int heading(lua_State* L) { mg_heading(str(L, 1)); return 0; }
int badge(lua_State* L) { mg_badge(str(L, 1), str(L, 2), level(L, 3)); return 0; }
int separator(lua_State*) { mg_separator(); return 0; }
int space(lua_State* L) { mg_space(num(L, 1)); return 0; }
int describe(lua_State* L) { mg_describe(str(L, 1)); return 0; }
int tooltip(lua_State* L) { mg_tooltip(str(L, 1)); return 0; }
int progress(lua_State* L) { mg_progress(str(L, 1), num(L, 2)); return 0; }
int spinner(lua_State* L) { mg_spinner(optnum(L, 1, 22)); return 0; }
int notify(lua_State* L) { mg_notify(level(L, 1), str(L, 2), opt(L, 3), optnum(L, 4, 4)); return 0; }
int loading(lua_State* L) { mg_loading(str(L, 1), opt(L, 2), optnum(L, 3, -1)); return 0; }
// (id, headers, [height,] fn(sort_column, descending))
int table(lua_State* L) {
    const char* id = str(L, 1);
    int fn = find_function(L, 3), n, c, d;
    float h = before_num(L, 3, fn, 0);
    const char** heads = list(L, 2, &n);
    mg_table_begin(id, heads, n, h);
    mg_table_sort(&c, &d);
    if (c >= 0) lua_pushinteger(L, c + 1); else lua_pushnil(L);
    lua_pushboolean(L, d);
    return body(L, fn, mg_table_end, 2);
}
int table_row(lua_State* L) { return boolean(L, mg_table_row(lua_toboolean(L, 1))); }
int cell(lua_State* L) { if (lua_isnoneornil(L, 2)) mg_table_cell(str(L, 1)); else mg_table_cell_badge(str(L, 1), level(L, 2)); return 0; }
int log(lua_State* L) { int fn = find_function(L, 2); mg_log_begin(str(L, 1), before_num(L, 2, fn, 0)); return body(L, fn, mg_log_end); }
int log_line(lua_State* L) { mg_log_line(level(L, 1), str(L, 2), str(L, 3)); return 0; }
int stat(lua_State* L) { int n, l = level(L, 4, "success"); const char *a = str(L, 1), *b = str(L, 2), *c = opt(L, 3); const float* v = floats(L, 5, &n); mg_stat(a, b, c, l, v, n); return 0; }
int plot(lua_State* L, void (*f)(const char*, const float*, int, float, float, float)) {
    const char* id = str(L, 1);
    float h = optnum(L, 3, 130), lo = optnum(L, 4, 0), hi = optnum(L, 5, 0);
    int n;
    luaL_checktype(L, 2, LUA_TTABLE);
    const float* v = floats(L, 2, &n);
    f(id, v, n, lo, hi, h);
    return 0;
}
int plot_line(lua_State* L) { return plot(L, mg_plot_line); }
int plot_bars(lua_State* L) { return plot(L, mg_plot_bars); }
int gauge(lua_State* L) { mg_gauge(str(L, 1), str(L, 2), num(L, 3)); return 0; }

// ---- popups -----------------------------------------------------------------------------------

int settings(lua_State* L) { luaL_checktype(L, 1, LUA_TFUNCTION); return mg_settings_begin() ? body(L, 1, mg_settings_end) : 0; }
int open_popup(lua_State* L) { mg_popup_open(str(L, 1)); return 0; }
int popup(lua_State* L) { int fn = find_function(L, 2); return mg_popup_begin(str(L, 1), before_num(L, 2, fn, 200)) ? body(L, fn, mg_popup_end) : 0; }
int open_modal(lua_State* L) { mg_modal_open(str(L, 1)); return 0; }
int modal(lua_State* L) { int fn = find_function(L, 3); return mg_modal_begin(str(L, 1), str(L, 2), before_num(L, 3, fn, 380)) ? body(L, fn, mg_modal_end) : 0; }
int close_popup(lua_State*) { mg_popup_close(); return 0; }
int context_menu(lua_State* L) {
    const char* id = str(L, 1);
    luaL_checktype(L, 2, LUA_TFUNCTION);
    if (mg_item_right_clicked()) mg_popup_open(id);
    return mg_popup_begin(id, 190) ? body(L, 2, mg_popup_end) : 0;
}

// ---- docking, menus, drag and drop, long lists --------------------------------------------------

int dock(lua_State* L) { int fn = find_function(L, 2); mg_dock_begin(str(L, 1), before_num(L, 2, fn, 0)); return body(L, fn, mg_dock_end); }
// (title, icon, { side, size, open }, fn) -> open
int dock_panel(lua_State* L) {
    static const char* const SIDES[] = {"center", "left", "right", "top", "bottom", "below", "float", "outside", nullptr};
    const char *title = str(L, 1), *icon = opt(L, 2);
    int fn = find_function(L, 2), side = 0, open = 1;
    if (fn == 2) icon = "";
    float size = 0;
    bool closable = false;
    if (fn > 3 && lua_istable(L, 3)) {
        lua_getfield(L, 3, "side"); side = luaL_checkoption(L, -1, "center", SIDES); lua_pop(L, 1);
        lua_getfield(L, 3, "size"); size = (float)lua_tonumber(L, -1); lua_pop(L, 1);
        lua_getfield(L, 3, "open"); closable = !lua_isnil(L, -1); if (closable) open = lua_toboolean(L, -1); lua_pop(L, 1);
    }
    if (mg_dock_panel_begin(title, icon, closable ? &open : nullptr, side, size)) body(L, fn, mg_dock_panel_end);
    return boolean(L, open != 0);
}
int dock_show(lua_State* L) { mg_dock_show(str(L, 1), str(L, 2)); return 0; }
int dock_reset(lua_State* L) { mg_dock_reset(str(L, 1)); return 0; }
int menu(lua_State* L) { const char* l = str(L, 1); luaL_checktype(L, 2, LUA_TFUNCTION); return mg_menu_begin(l) ? body(L, 2, mg_menu_end) : 0; }
int menu_item(lua_State* L) { return boolean(L, mg_menu_item(str(L, 1), opt(L, 2), opt(L, 3))); }
int drag_source(lua_State* L) { return boolean(L, mg_drag_source(str(L, 1), integer(L, 2), opt(L, 3))); }
int drop_target(lua_State* L) { int v = 0; if (mg_drop_target(str(L, 1), &v)) lua_pushinteger(L, v); else lua_pushnil(L); return 1; }
// (id, height, count, row_height, fn(i))
int list_(lua_State* L) {
    const char* id = str(L, 1);
    float h = num(L, 2), rh = num(L, 4);
    int n = integer(L, 3), a, b, bad = 0;
    luaL_checktype(L, 5, LUA_TFUNCTION);
    mg_list_begin(id, h, n, rh, &a, &b);
    for (int i = a; i < b && !bad; i++) { lua_pushvalue(L, 5); lua_pushinteger(L, i + 1); bad = lua_pcall(L, 1, 0, 0); }
    mg_list_end();
    return bad ? lua_error(L) : 0;
}

// ---- number fields, dates, suggestions ---------------------------------------------------------------

// Returns the exact number that was given when nothing changed.
int same_number(lua_State* L, int i, float v, float was, int r) { if (v == was) { lua_pushvalue(L, i); lua_pushboolean(L, r); return 2; } return number_result(L, v, r); }
// (label, {x, y, z}) -> changed. Updates the table.
int vector(lua_State* L) {
    const char *label = str(L, 1), *format = opt(L, 4, "%.2f");
    float step = optnum(L, 3, .1), v[4] = {}, was[4];
    luaL_checktype(L, 2, LUA_TTABLE);
    int n = (int)lua_rawlen(L, 2);
    if (n < 1 || n > 4) return luaL_argerror(L, 2, "1 to 4 numbers");
    for (int i = 0; i < n; i++) { lua_rawgeti(L, 2, i + 1); v[i] = (float)lua_tonumber(L, -1); lua_pop(L, 1); }
    memcpy(was, v, sizeof v);
    int r = mg_vector(label, v, n, step, format);
    for (int i = 0; i < n; i++) if (v[i] != was[i]) { lua_pushnumber(L, v[i]); lua_rawseti(L, 2, i + 1); }
    return boolean(L, r);
}
int knob(lua_State* L) { float v = num(L, 2), was = v; int r = mg_knob(str(L, 1), &v, num(L, 3), num(L, 4), opt(L, 5, "%.2f")); return same_number(L, 2, v, was, r); }
int slider_vertical(lua_State* L) { float v = num(L, 2), was = v; int r = mg_slider_vertical(str(L, 1), &v, num(L, 3), num(L, 4), optnum(L, 5, 160), opt(L, 6, "%.2f")); return same_number(L, 2, v, was, r); }
int date(lua_State* L) {
    int y = integer(L, 2), m = integer(L, 3), d = integer(L, 4), r = mg_date(str(L, 1), &y, &m, &d);
    lua_pushinteger(L, y);
    lua_pushinteger(L, m);
    lua_pushinteger(L, d);
    lua_pushboolean(L, r);
    return 4;
}
int icon_picker(lua_State* L) {
    int cap;
    const char* label = str(L, 1);
    char* b = buffer(L, 2, 64, &cap);
    return text_result(L, 2, b, mg_icon_picker(label, b, cap));
}
int input_suggest(lua_State* L) {
    int cap, n;
    const char *label = str(L, 1), *hint = opt(L, 4);
    const char** items = list(L, 3, &n);
    char* b = buffer(L, 2, 4096, &cap);
    return text_result(L, 2, b, mg_input_suggest(label, b, cap, hint, items, n));
}

// ---- charts, and tables with controls -----------------------------------------------------------------

int chart(lua_State* L) {
    int fn = find_function(L, 2);
    unsigned flags = fn > 3 ? (option(L, 3, "fixed") ? MG_CHART_FIXED : 0u) | (option(L, 3, "no_legend") ? MG_CHART_NO_LEGEND : 0u) : 0u;
    mg_chart_begin(str(L, 1), before_num(L, 2, fn, 220), flags);
    return body(L, fn, mg_chart_end);
}
int axis(lua_State* L, int which) { mg_chart_axis(which, opt(L, 1), optnum(L, 2, 0), optnum(L, 3, 0), opt(L, 4)); return 0; }
int axis_x(lua_State* L) { return axis(L, 0); }
int axis_y(lua_State* L) { return axis(L, 1); }
// (kind, name, y [, x [, color]])
int series(lua_State* L) {
    static const char* const KINDS[] = {"line", "area", "bars", "scatter", nullptr};
    int kind = luaL_checkoption(L, 1, nullptr, KINDS), n, across;
    const char* name = str(L, 2);
    luaL_checktype(L, 3, LUA_TTABLE);
    lua_settop(L, 5); // the copies below go on top
    const float *y = floats(L, 3, &n), *x = floats(L, 4, &across);
    if (x && across < n) n = across;
    if (!lua_isnoneornil(L, 5)) mg_chart_color(color(L, 5));
    mg_chart_series(kind, name, x, y, n);
    return 0;
}
// (id, {{"Name", 12}, ...} [, height])
template <class F> int parts(lua_State* L, F&& control) {
    const char* id = str(L, 1);
    float h = optnum(L, 3, 170);
    luaL_checktype(L, 2, LUA_TTABLE);
    int n = (int)lua_rawlen(L, 2);
    auto items = (const char**)lua_newuserdata(L, sizeof(char*) * (size_t)(n + 1));
    auto v = (float*)lua_newuserdata(L, sizeof(float) * (size_t)(n + 1));
    for (int i = 0; i < n; i++) {
        lua_rawgeti(L, 2, i + 1);
        if (!lua_istable(L, -1)) return luaL_error(L, "part %d must be a table with a name and a number", i + 1);
        lua_rawgeti(L, -1, 1);
        lua_rawgeti(L, -2, 2);
        if (lua_type(L, -2) != LUA_TSTRING || !lua_isnumber(L, -1)) return luaL_error(L, "part %d must be a table with a name and a number", i + 1);
        items[i] = lua_tostring(L, -2);
        v[i] = (float)lua_tonumber(L, -1);
        lua_pop(L, 3);
    }
    control(id, items, v, n, h);
    return 0;
}
int donut(lua_State* L) { return parts(L, mg_donut); }
int rings(lua_State* L) { return parts(L, mg_rings); }
// (id, { {row}, {row} } [, height, min, max])
int heatmap(lua_State* L) {
    const char* id = str(L, 1);
    float h = optnum(L, 3, 0), lo = optnum(L, 4, 0), hi = optnum(L, 5, 0);
    luaL_checktype(L, 2, LUA_TTABLE);
    int rows = (int)lua_rawlen(L, 2), across = 0;
    if (rows) { lua_rawgeti(L, 2, 1); luaL_checktype(L, -1, LUA_TTABLE); across = (int)lua_rawlen(L, -1); lua_pop(L, 1); }
    auto v = (float*)lua_newuserdata(L, sizeof(float) * ((size_t)rows * (size_t)across + 1));
    for (int r = 0; r < rows; r++) {
        lua_rawgeti(L, 2, r + 1);
        if (!lua_istable(L, -1) || (int)lua_rawlen(L, -1) != across) return luaL_error(L, "every row needs the same length");
        for (int c = 0; c < across; c++) { lua_rawgeti(L, -1, c + 1); v[r * across + c] = (float)lua_tonumber(L, -1); lua_pop(L, 1); }
        lua_pop(L, 1);
    }
    mg_heatmap(id, v, rows, across, lo, hi, h);
    return 0;
}
int cell_control(lua_State* L) { luaL_checktype(L, 1, LUA_TFUNCTION); return mg_table_cell_begin() ? body(L, 1, mg_table_cell_end) : 0; }
int table_row_height(lua_State* L) { mg_table_row_height(num(L, 1)); return 0; }
// (id, clicked, index, selected, count) -> changed. Updates selected[index] = true or nil.
int multi_select(lua_State* L) {
    static struct { unsigned id; double time; } asked[32] = {};
    const char* id = str(L, 1);
    int clicked = lua_toboolean(L, 2), index = integer(L, 3) - 1, n = integer(L, 5);
    luaL_checktype(L, 4, LUA_TTABLE);
    if (n < 0) n = 0;
    unsigned h = 2166136261u;
    for (const char* c = id; *c; c++) h = (h ^ (unsigned char)*c) * 16777619u;
    auto& last = asked[h % 32];
    double now = mg_time() + 1; // 0 is an empty slot
    if (!clicked && last.id == h && last.time == now) return boolean(L, false); // once a frame is enough for Ctrl+A
    last.id = h;
    last.time = now;
    auto flags = (unsigned char*)lua_newuserdata(L, (size_t)n + 1);
    for (int i = 0; i < n; i++) { lua_rawgeti(L, 4, i + 1); flags[i] = lua_toboolean(L, -1) ? 1 : 0; lua_pop(L, 1); }
    int r = mg_multi_select(id, clicked, index, flags, n);
    if (r) for (int i = 0; i < n; i++) { if (flags[i]) lua_pushboolean(L, 1); else lua_pushnil(L); lua_rawseti(L, 4, i + 1); }
    return boolean(L, r);
}

// ---- canvas, nodes, curves, timeline --------------------------------------------------------------------

// (id, [height,] view, fn). Updates view.x, view.y and view.zoom.
int canvas(lua_State* L) {
    const char* id = str(L, 1);
    int fn = find_function(L, 3), t = fn - 1;
    float h = t > 2 ? optnum(L, 2, 0) : 0, v[3] = {0, 0, 1};
    const char* const F[] = {"x", "y", "zoom"};
    luaL_checktype(L, t, LUA_TTABLE);
    for (int i = 0; i < 3; i++) { lua_getfield(L, t, F[i]); if (lua_isnumber(L, -1)) v[i] = (float)lua_tonumber(L, -1); lua_pop(L, 1); }
    mg_canvas_begin(id, h, &v[0], &v[1], &v[2]);
    body(L, fn, mg_canvas_end);
    for (int i = 0; i < 3; i++) { lua_pushnumber(L, v[i]); lua_setfield(L, t, F[i]); }
    return 0;
}
int two_numbers(lua_State* L, float a, float b) { lua_pushnumber(L, a); lua_pushnumber(L, b); return 2; }
int canvas_item(lua_State* L) { mg_canvas_item(num(L, 1), num(L, 2), num(L, 3)); return 0; }
int canvas_point(lua_State* L) { float a = 0, b = 0; mg_canvas_point(num(L, 1), num(L, 2), &a, &b); return two_numbers(L, a, b); }
int canvas_mouse(lua_State* L) { float a = 0, b = 0; mg_canvas_mouse(&a, &b); return two_numbers(L, a, b); }
int link_from, link_to, link_made, node_gone;
void nodes_end() { link_made = mg_nodes_end(&link_from, &link_to); }
void node_end() { node_gone = mg_node_end(); }
// (id, [height,] fn) -> from, to
int nodes(lua_State* L) {
    int fn = find_function(L, 2);
    mg_nodes_begin(str(L, 1), before_num(L, 2, fn, 0));
    body(L, fn, nodes_end);
    if (!link_made) return 0;
    lua_pushinteger(L, link_from);
    lua_pushinteger(L, link_to);
    return 2;
}
// (node, title, icon, x, y, [width,] fn) -> x, y, deleted
int node(lua_State* L) {
    int n = integer(L, 1), fn = find_function(L, 6);
    const char *title = str(L, 2), *icon = opt(L, 3);
    float x = num(L, 4), y = num(L, 5), wasx = x, wasy = y;
    mg_node_begin(n, title, icon, &x, &y, before_num(L, 6, fn, 190));
    body(L, fn, node_end);
    if (x == wasx) lua_pushvalue(L, 4); else lua_pushnumber(L, x);
    if (y == wasy) lua_pushvalue(L, 5); else lua_pushnumber(L, y);
    lua_pushboolean(L, node_gone);
    return 3;
}
unsigned optcolor(lua_State* L, int i) { return lua_isnoneornil(L, i) ? 0u : color(L, i); }
int node_input(lua_State* L) { mg_node_input(integer(L, 1), str(L, 2), optcolor(L, 3)); return 0; }
int node_output(lua_State* L) { mg_node_output(integer(L, 1), str(L, 2), optcolor(L, 3)); return 0; }
int node_link(lua_State* L) { return boolean(L, mg_node_link(integer(L, 1), integer(L, 2), integer(L, 3))); }
int node_selected(lua_State* L) { return boolean(L, mg_node_selected(integer(L, 1))); }
int nodes_fit(lua_State*) { mg_nodes_fit(); return 0; }
// Reads { {x, y}, {x, y} } with room for more.
float* points(lua_State* L, int i, int* n, int* room) {
    luaL_checktype(L, i, LUA_TTABLE);
    *n = (int)lua_rawlen(L, i);
    *room = *n < 31 ? 32 : *n + 1;
    auto v = (float*)lua_newuserdata(L, sizeof(float) * 2 * (size_t)*room);
    for (int k = 0; k < *n; k++) {
        lua_rawgeti(L, i, k + 1);
        if (!lua_istable(L, -1)) luaL_error(L, "point %d must be a table with x and y", k + 1);
        for (int c = 0; c < 2; c++) { lua_rawgeti(L, -1, c + 1); v[k * 2 + c] = (float)lua_tonumber(L, -1); lua_pop(L, 1); }
        lua_pop(L, 1);
    }
    return v;
}
// (label, { {x, y}, ... } [, height]) -> changed. Updates the table.
int curve(lua_State* L) {
    const char* label = str(L, 1);
    float h = optnum(L, 3, 150);
    int n, room;
    float* v = points(L, 2, &n, &room);
    int was = n, r = mg_curve(label, v, &n, room, h);
    if (r) {
        for (int k = 0; k < n; k++) {
            lua_createtable(L, 2, 0);
            for (int c = 0; c < 2; c++) { lua_pushnumber(L, v[k * 2 + c]); lua_rawseti(L, -2, c + 1); }
            lua_rawseti(L, 2, k + 1);
        }
        for (int k = was; k > n; k--) { lua_pushnil(L); lua_rawseti(L, 2, k); }
    }
    return boolean(L, r);
}
int curve_at(lua_State* L) { int n, room; float x = num(L, 2); const float* v = points(L, 1, &n, &room); lua_pushnumber(L, mg_curve_at(v, n, x)); return 1; }
// (id, time, length, [height,] fn) -> time, changed
int timeline(lua_State* L) {
    int fn = find_function(L, 4);
    float t = num(L, 2), was = t;
    int r = mg_timeline_begin(str(L, 1), &t, num(L, 3), before_num(L, 4, fn, 0));
    body(L, fn, mg_timeline_end);
    return same_number(L, 2, t, was, r);
}
int track(lua_State* L) { mg_timeline_track(str(L, 1), opt(L, 2)); return 0; }
// (label, start, end [, color]) -> start, end, changed
int clip(lua_State* L) {
    float a = num(L, 2), b = num(L, 3);
    int r = mg_timeline_clip(str(L, 1), &a, &b, optcolor(L, 4));
    if (r) two_numbers(L, a, b); else { lua_pushvalue(L, 2); lua_pushvalue(L, 3); }
    lua_pushboolean(L, r);
    return 3;
}
int track_key(lua_State* L) { float t = num(L, 2), was = t; int r = mg_timeline_key(str(L, 1), &t); return same_number(L, 2, t, was, r); }

// ---- commands, undo, Markdown, developer tools ------------------------------------------------------------

int submenu(lua_State* L) { int fn = find_function(L, 2); return mg_submenu_begin(str(L, 1), before(L, 2, fn)) ? body(L, fn, mg_submenu_end) : 0; }
int menu_check(lua_State* L) { int v = lua_toboolean(L, 2), r = mg_menu_check(str(L, 1), &v, opt(L, 3)); lua_pushboolean(L, v); lua_pushboolean(L, r); return 2; }
int palette(lua_State* L) { int fn = find_function(L, 1); return mg_palette_begin(before(L, 1, fn)) ? body(L, fn, mg_palette_end) : 0; }
int command(lua_State* L) { return boolean(L, mg_palette_item(str(L, 1), opt(L, 2), opt(L, 3))); }
int open_palette(lua_State*) { mg_palette_open(); return 0; }
int undo(lua_State* L) { return boolean(L, mg_undo()); }
int redo(lua_State* L) { return boolean(L, mg_redo()); }
int can_undo(lua_State* L) { return boolean(L, mg_can_undo()); }
int can_redo(lua_State* L) { return boolean(L, mg_can_redo()); }
int undo_keys(lua_State*) { mg_undo_keys(); return 0; }
int markdown(lua_State* L) { lua_pushstring(L, mg_markdown(str(L, 1))); return 1; } // nil without a link
int inspector(lua_State* L) { int v = lua_isnoneornil(L, 1) || lua_toboolean(L, 1); mg_inspector(&v); return boolean(L, v); }
unsigned look_parts(lua_State* L) {
    static const char* const NAMES[] = {"theme", "accent", "colors", "size", "shape", "glass", "motion", "sound", "share", nullptr};
    unsigned bits = 0;
    for (int i = 1; i <= lua_gettop(L); i++) bits |= 1u << luaL_checkoption(L, i, nullptr, NAMES);
    return bits;
}
int look(lua_State* L) { return boolean(L, mg_look(look_parts(L))); }
int look_button(lua_State* L) { return boolean(L, mg_look_button(look_parts(L))); }
int look_file(lua_State* L) { mg_look_file(str(L, 1)); return 0; }
int look_themes(lua_State* L) {
    std::vector<const char*> names;
    for (int i = 1; i <= lua_gettop(L); i++) names.push_back(luaL_checkstring(L, i));
    mg_look_themes(names.data(), (int)names.size());
    return 0;
}
int look_text(lua_State* L) { lua_pushstring(L, mg_look_text()); return 1; }
int look_apply(lua_State* L) { lua_pushboolean(L, mg_look_apply(str(L, 1))); return 1; }
int look_reset(lua_State*) { mg_look_reset(); return 0; }
int user_file(lua_State* L) { lua_pushstring(L, mg_user_file(str(L, 1), str(L, 2))); return 1; }
int theme_editor(lua_State* L) { return boolean(L, mg_theme_editor()); }

// ---- animation and effects ------------------------------------------------------------------------

int easing(lua_State* L, int i, const char* d = "out") {
    static const char* const E[] = {"linear", "in", "out", "in_out", "back", "elastic", "bounce", nullptr};
    return luaL_checkoption(L, i, d, E);
}
const char* const MOTIONS[] = {"fade", "up", "down", "left", "right", "zoom", "pop", "drop", "bounce", "elastic", "shrink", "rise", "glide", nullptr};
int animate(lua_State* L) { lua_pushnumber(L, mg_animate(str(L, 1), num(L, 2), optnum(L, 3, .25), easing(L, 4))); return 1; }
int animate_color(lua_State* L) { lua_pushnumber(L, mg_animate_color(str(L, 1), color(L, 2), optnum(L, 3, .25), easing(L, 4))); return 1; }
int spring(lua_State* L) { lua_pushnumber(L, mg_spring(str(L, 1), num(L, 2), optnum(L, 3, 200), optnum(L, 4, 18))); return 1; }
int ease(lua_State* L) { lua_pushnumber(L, mg_ease(easing(L, 1), num(L, 2))); return 1; }
int loop(lua_State* L) { lua_pushnumber(L, mg_loop(num(L, 1))); return 1; }
int pulse(lua_State* L) { lua_pushnumber(L, mg_pulse(num(L, 1))); return 1; }
// ({ time, value, time, value, ... }, time [, ease])
int keyframes(lua_State* L) {
    int n, e = easing(L, 3, "in_out");
    float t = num(L, 2);
    luaL_checktype(L, 1, LUA_TTABLE);
    const float* v = floats(L, 1, &n);
    lua_pushnumber(L, mg_keyframes(v, n / 2, t, e));
    return 1;
}
// (id, kind, [seconds, [delay,]] fn)
int motion(lua_State* L) {
    const char* id = str(L, 1);
    int kind = luaL_checkoption(L, 2, nullptr, MOTIONS), fn = find_function(L, 3);
    mg_motion_begin(id, kind, before_num(L, 3, fn, .35f), before_num(L, 4, fn, 0));
    return body(L, fn, mg_motion_end);
}
int replay(lua_State* L) { mg_motion_replay(str(L, 1)); return 0; }
int page_motion(lua_State* L) { mg_page_motion(luaL_checkoption(L, 1, nullptr, MOTIONS), optnum(L, 2, .4), optnum(L, 3, .05)); return 0; }
int group(lua_State* L) { float x = num(L, 1), y = num(L, 2), s = num(L, 3), o = num(L, 4); mg_group_begin(x, y, s, o); return body(L, 5, mg_group_end); }
int bloom(lua_State* L) { mg_bloom(num(L, 1), optnum(L, 2, .6)); return 0; }
int emission(lua_State* L) { mg_emission(optnum(L, 1, -1)); return 0; }
int effect(lua_State* L) { mg_item_effect(str(L, 1), optnum(L, 2, 1)); return 0; }
int burst(lua_State* L) { float x = 0, y = 0; mg_mouse(&x, &y); mg_burst(str(L, 1), optnum(L, 2, x), optnum(L, 3, y)); return 0; }
int text_effect(lua_State* L) { mg_text_effect(str(L, 1), str(L, 2), optnum(L, 3, 0)); return 0; }
int register_effect(lua_State* L) {
    if (mg_effect_register(str(L, 1), str(L, 2))) return boolean(L, true);
    lua_pushboolean(L, 0);
    lua_pushstring(L, mg_error());
    return 2;
}

// ---- look and utilities -------------------------------------------------------------------------

int theme(lua_State* L) { return boolean(L, mg_theme(str(L, 1))); }
int names(lua_State* L, int n, const char* (*f)(int)) { lua_createtable(L, n, 0); for (int i = 0; i < n; i++) { lua_pushstring(L, f(i)); lua_rawseti(L, -2, i + 1); } return 1; }
int themes(lua_State* L) { return names(L, mg_theme_count(), mg_theme_name); }
int icons(lua_State* L) { return names(L, mg_icon_count(), mg_icon_name); }
int accent(lua_State* L) { unsigned c = color(L, 1); mg_accent(c, lua_isnoneornil(L, 2) ? c : color(L, 2)); return 0; }
int zoom(lua_State* L) { mg_zoom(num(L, 1)); return 0; }
int background(lua_State* L) { mg_background(str(L, 1)); return 0; }
const char* const METRICS[] = {"window_radius", "card_radius", "field_radius", "font_size", "row_height", "padding", "gap", "glass", "glow", "solid", "smoothing", "border_width", "shadow", "popup_radius", "button_radius", "switch_radius", "check_radius", "knob_radius", "knob_size", "track_height", "scrollbar", "header_height", "icon_stroke", "motion_speed", "bounce", "liquid", "glass_blur", "glass_refraction", "glass_dispersion", "glass_highlight", "glass_depth", "glass_light", nullptr};
const char* const COLORS[] = {"background", "background2", "window", "sidebar", "card", "field", "border", "text", "text_dim", "text_faint", "accent", "accent2", "on_accent", "danger", "success", "warning", "shadow", nullptr};
const char* const EVENTS[] = {"hover", "type", "slide", "click", "tab", "on", "off", "open", "close", "info", "success", "warning", "error", nullptr};
int theme_metric(lua_State* L) {
    int slot = luaL_checkoption(L, 1, nullptr, METRICS);
    if (!lua_isnoneornil(L, 2)) { mg_theme_metric(slot, num(L, 2)); return 0; }
    lua_pushnumber(L, mg_theme_metric_get(slot));
    return 1;
}
int theme_color(lua_State* L) {
    int slot = luaL_checkoption(L, 1, nullptr, COLORS);
    if (!lua_isnoneornil(L, 2)) { mg_theme_color(slot, color(L, 2)); return 0; }
    lua_pushnumber(L, mg_theme_color_get(slot));
    return 1;
}
int theme_add(lua_State* L) { return boolean(L, mg_theme_add(str(L, 1))); }
int theme_save(lua_State* L) { return boolean(L, mg_theme_save(str(L, 1))); }
int theme_load(lua_State* L) { return boolean(L, mg_theme_load(str(L, 1))); }
int position(const char* const* names, const char* s) { for (int i = 0; names[i]; i++) if (!strcmp(names[i], s)) return i; return -1; }
// ({ accent = 0xFF8800FF, button_radius = 12 }, fn)
int styled(lua_State* L) {
    luaL_checktype(L, 1, LUA_TTABLE);
    luaL_checktype(L, 2, LUA_TFUNCTION);
    int n = 0;
    for (lua_pushnil(L); lua_next(L, 1); lua_pop(L, 1)) {
        const char* k = lua_type(L, -2) == LUA_TSTRING ? lua_tostring(L, -2) : "?";
        const int m = position(METRICS, k), c = position(COLORS, k);
        if ((m < 0 && c < 0) || !lua_isnumber(L, -1)) { mg_style_pop(n); return luaL_error(L, "\"%s\" is not a color or size of the theme with a number", k); }
        if (m >= 0) mg_style_metric(m, (float)lua_tonumber(L, -1)); else mg_style_color(c, (unsigned)(long long)lua_tonumber(L, -1));
        n++;
    }
    lua_pushvalue(L, 2);
    int bad = lua_pcall(L, 0, 0, 0);
    mg_style_pop(n);
    return bad ? lua_error(L) : 0;
}
int corners(lua_State* L) { mg_corners(num(L, 1), num(L, 2), num(L, 3), num(L, 4)); return 0; }
int glass(lua_State* L) { int fn = find_function(L, 2); mg_glass_begin(str(L, 1), before_num(L, 2, fn, 0)); return body(L, fn, mg_glass_end); }
int draw_glass(lua_State* L) { mg_draw_glass(num(L, 1), num(L, 2), num(L, 3), num(L, 4), num(L, 5), color(L, 6)); return 0; }
int draw_glass_pair(lua_State* L) {
    int a, b;
    const float *p = floats(L, 1, &a), *q = floats(L, 2, &b);
    if (a != 4 || b != 4) return luaL_error(L, "each shape needs {x, y, width, height}");
    mg_draw_glass_pair(p, q, num(L, 3), num(L, 4), color(L, 5));
    return 0;
}
int draw_rim(lua_State* L) { mg_draw_rim(num(L, 1), num(L, 2), num(L, 3), num(L, 4), num(L, 5), optnum(L, 6, 1)); return 0; }

// ---- sound ----------------------------------------------------------------------

int ui_sounds(lua_State* L) { mg_ui_sounds(num(L, 1)); return 0; }
int ui_sound(lua_State* L) { mg_ui_sound(luaL_checkoption(L, 1, nullptr, EVENTS), lua_isnoneornil(L, 2) ? nullptr : str(L, 2)); return 0; }
int ui_event(lua_State* L) { int e = mg_ui_event(); if (e < 0) lua_pushnil(L); else lua_pushstring(L, EVENTS[e]); return 1; }
int voice(lua_State* L, int n) { if (n) lua_pushinteger(L, n); else lua_pushnil(L); return 1; }
int play(lua_State* L) { return voice(L, mg_sound_play(str(L, 1), optnum(L, 2, 1), optnum(L, 3, 1), optnum(L, 4, 0))); }
int play_loop(lua_State* L) { return voice(L, mg_sound_loop(str(L, 1), optnum(L, 2, 1), optnum(L, 3, 1), optnum(L, 4, 0))); }
int set_sound(lua_State* L) { mg_sound_set(integer(L, 1), num(L, 2), optnum(L, 3, 1), optnum(L, 4, 0)); return 0; }
int stop_sound(lua_State* L) { mg_sound_stop((int)luaL_optnumber(L, 1, 0), optnum(L, 2, 0)); return 0; }
int is_playing(lua_State* L) { return boolean(L, mg_sound_playing((int)luaL_optnumber(L, 1, 0))); }
int sound_volume(lua_State* L) { mg_sound_volume(num(L, 1)); return 0; }
int load_sound(lua_State* L) { return boolean(L, mg_sound_load(str(L, 1), str(L, 2))); }
int create_sound(lua_State* L) {
    int n, channels = (int)luaL_optnumber(L, 3, 1);
    const float* v = floats(L, 2, &n);
    return boolean(L, channels > 0 && mg_sound_create(str(L, 1), v, n / channels, channels, (int)luaL_optnumber(L, 4, 48000)));
}
int create_tone(lua_State* L) {
    static const char* const WAVES[] = {"sine", "triangle", "square", "saw", "noise", nullptr};
    return boolean(L, mg_sound_tone(str(L, 1), luaL_checkoption(L, 2, "sine", WAVES), num(L, 3), num(L, 4), num(L, 5), optnum(L, 6, 1)));
}
int sound_level(lua_State* L) { float l = 0, r = 0; mg_sound_level(&l, &r); lua_pushnumber(L, l); lua_pushnumber(L, r); return 2; }
int sound_spectrum(lua_State* L) {
    int n = integer(L, 1);
    if (n < 1 || n > 1024) return luaL_argerror(L, 1, "1 to 1024 bands");
    float v[1024];
    mg_sound_spectrum(v, n);
    lua_createtable(L, n, 0);
    for (int i = 0; i < n; i++) { lua_pushnumber(L, v[i]); lua_rawseti(L, -2, i + 1); }
    return 1;
}
int visualizer(lua_State* L) { mg_visualizer(str(L, 1), (int)luaL_optnumber(L, 2, 32), optnum(L, 3, 64)); return 0; }

int window_effect(lua_State* L) { mg_window_effect(str(L, 1), optnum(L, 2, 1)); return 0; }
int window_opacity(lua_State* L) { mg_window_opacity(num(L, 1)); return 0; }
int backgrounds(lua_State* L) {
    lua_newtable(L);
    for (int i = 0; i < mg_background_count(); i++) { lua_pushstring(L, mg_background_name(i)); lua_rawseti(L, -2, i + 1); }
    return 1;
}
int background_group(lua_State* L) { lua_pushstring(L, mg_background_group(str(L, 1))); return 1; }
int background_picker(lua_State* L) {
    int cap;
    const char* label = str(L, 1);
    char* b = buffer(L, 2, 128, &cap);
    return text_result(L, 2, b, mg_background_picker(label, b, cap));
}

// ---- parts of pages -----------------------------------------------------------

const char* const PRESENCE[] = {"nothing", "online", "away", "busy", nullptr};
const char* const SKELETONS[] = {"text", "block", "person", nullptr};
int alert(lua_State* L) { // (title [, text, level, open]) -> open
    const char *title = str(L, 1), *text = opt(L, 2);
    int l = level(L, 3), open = lua_isnoneornil(L, 4) || lua_toboolean(L, 4);
    mg_alert(title, text, l, lua_isnoneornil(L, 4) ? nullptr : &open);
    return boolean(L, open != 0);
}
int clicked(lua_State* L, int i) { if (i < 0) lua_pushnil(L); else lua_pushinteger(L, i + 1); return 1; }
int avatar(lua_State* L) { const char* name = str(L, 1); return boolean(L, mg_avatar(name, optnum(L, 2, 0), luaL_checkoption(L, 3, "nothing", PRESENCE)) != 0); }
int avatars(lua_State* L) {
    int n;
    const char* id = str(L, 1);
    float size = optnum(L, 3, 0);
    int most = (int)luaL_optnumber(L, 4, 0);
    const char** names = list(L, 2, &n);
    return clicked(L, mg_avatars(id, names, n, size, most));
}
int person(lua_State* L) { const char *name = str(L, 1), *detail = opt(L, 2); mg_person(name, detail, luaL_checkoption(L, 3, "nothing", PRESENCE)); return 0; }
int steps(lua_State* L) { return pick(L, mg_steps); }
int breadcrumbs(lua_State* L) { int n; const char* id = str(L, 1); const char** items = list(L, 2, &n); return clicked(L, mg_breadcrumbs(id, items, n)); }
int pages(lua_State* L) {
    const char* id = str(L, 1);
    int page = integer(L, 2), r = mg_pages(id, &page, integer(L, 3));
    lua_pushinteger(L, page);
    lua_pushboolean(L, r);
    return 2;
}
int key_caps(lua_State* L) { mg_key_caps(str(L, 1), opt(L, 2)); return 0; }
int skeleton(lua_State* L) { int kind = luaL_checkoption(L, 1, "text", SKELETONS); mg_skeleton(kind, optnum(L, 2, 0), optnum(L, 3, 0)); return 0; }
int empty(lua_State* L) { mg_empty(str(L, 1), str(L, 2), opt(L, 3), optnum(L, 4, 0)); return 0; }
int fold(lua_State* L) { // (label, [icon,] open, fn) -> open
    int fn = find_function(L, 2);
    const char* label = str(L, 1);
    int open = lua_toboolean(L, fn - 1);
    if (mg_fold_begin(label, fn > 3 ? opt(L, 2) : "", &open)) body(L, fn, mg_fold_end);
    return boolean(L, open != 0);
}
int opacity(lua_State* L) {
    float v = num(L, 2), was = v;
    int r = mg_opacity(str(L, 1), &v);
    if (v == was) { lua_pushvalue(L, 2); lua_pushboolean(L, r); return 2; }
    return number_result(L, v, r);
}
int animations(lua_State* L) { mg_animations(lua_toboolean(L, 1)); return 0; }
int disabled(lua_State* L) { mg_disabled_begin(lua_toboolean(L, 1)); return body(L, 2, mg_disabled_end); }
int id(lua_State* L) { mg_push_id(str(L, 1)); return body(L, 2, mg_pop_id); }
int filter(lua_State* L) { mg_filter(opt(L, 1)); return 0; }
int item_hovered(lua_State* L) { return boolean(L, mg_item_hovered()); }
int shortcut(lua_State* L) {
    int key = lua_type(L, 1) == LUA_TSTRING ? (unsigned char)lua_tostring(L, 1)[0] : integer(L, 1), mods = 0;
    if (key >= 'a' && key <= 'z') key -= 32;
    if (option(L, 2, "shift")) mods |= 1;
    if (option(L, 2, "ctrl")) mods |= 2;
    if (option(L, 2, "alt")) mods |= 4;
    if (option(L, 2, "super")) mods |= 8;
    return boolean(L, mg_shortcut(key, mods));
}
int key_name(lua_State* L) { lua_pushstring(L, mg_key_name(integer(L, 1))); return 1; }
int time_(lua_State* L) { lua_pushnumber(L, mg_time()); return 1; }
int fps(lua_State* L) { lua_pushnumber(L, mg_fps()); return 1; }
int stats(lua_State* L) { lua_pushinteger(L, mg_stat_draw_calls()); lua_pushinteger(L, mg_stat_primitives()); return 2; }
int save_state(lua_State* L) { return boolean(L, mg_state_save(str(L, 1))); }
int load_state(lua_State* L) { return boolean(L, mg_state_load(str(L, 1))); }
int screenshot(lua_State* L) { return boolean(L, mg_screenshot(str(L, 1))); }
int font(lua_State* L) { return boolean(L, mg_font(str(L, 1), opt(L, 2))); }
int font_fallback(lua_State* L) { return boolean(L, mg_font_fallback(str(L, 1))); }
int register_icon(lua_State* L) { mg_icon_register(str(L, 1), str(L, 2)); return 0; }
// (id, width, height) -> { x, y, w, h, hovered, held, clicked, right_clicked }
int item(lua_State* L) {
    float r[4] = {};
    int s = mg_item(str(L, 1), num(L, 2), num(L, 3), r);
    lua_createtable(L, 0, 8);
    const char* const F[] = {"x", "y", "w", "h"};
    for (int i = 0; i < 4; i++) { lua_pushnumber(L, r[i]); lua_setfield(L, -2, F[i]); }
    const char* const S[] = {"hovered", "held", "clicked", "right_clicked"};
    for (int i = 0; i < 4; i++) { lua_pushboolean(L, s >> i & 1); lua_setfield(L, -2, S[i]); }
    return 1;
}
int mouse(lua_State* L) { float x = 0, y = 0; mg_mouse(&x, &y); lua_pushnumber(L, x); lua_pushnumber(L, y); return 2; }
int draw_rect(lua_State* L) { mg_draw_rect(num(L, 1), num(L, 2), num(L, 3), num(L, 4), num(L, 5), color(L, 6)); return 0; }
int draw_line(lua_State* L) { mg_draw_line(num(L, 1), num(L, 2), num(L, 3), num(L, 4), num(L, 5), color(L, 6)); return 0; }
int draw_circle(lua_State* L) { mg_draw_circle(num(L, 1), num(L, 2), num(L, 3), color(L, 4)); return 0; }
int draw_text(lua_State* L) { mg_draw_text(num(L, 1), num(L, 2), num(L, 3), lua_toboolean(L, 6), color(L, 4), str(L, 5)); return 0; }
int draw_icon(lua_State* L) { mg_draw_icon(num(L, 1), num(L, 2), num(L, 3), color(L, 4), str(L, 5)); return 0; }
int text_width(lua_State* L) { lua_pushnumber(L, mg_text_width(str(L, 1), num(L, 2), lua_toboolean(L, 3))); return 1; }

// ---- controls of 1.13 -------------------------------------------------------------------

int segmented_order(const char* l, const char* const* items, int n, int* cur) { return mg_segmented(l, items, n, cur); }
int segmented(lua_State* L) { return pick(L, segmented_order); }
int pin(lua_State* L) { // (label, code [, digits, options])
    int cap;
    const char* label = str(L, 1);
    int digits = (int)luaL_optnumber(L, 3, 6);
    unsigned flags = text_flags(L, 4);
    char* b = buffer(L, 2, 64, &cap);
    return text_result(L, 2, b, mg_pin(label, b, cap, digits, flags));
}
int password(lua_State* L) {
    int cap;
    const char *label = str(L, 1), *hint = opt(L, 3);
    char* b = buffer(L, 2, 512, &cap);
    return text_result(L, 2, b, mg_password(label, b, cap, hint));
}
int password_strength(lua_State* L) { lua_pushinteger(L, mg_password_strength(str(L, 1))); return 1; }
int clock_(lua_State* L) {
    int h = integer(L, 2), m = integer(L, 3), r = mg_clock(str(L, 1), &h, &m);
    lua_pushinteger(L, h);
    lua_pushinteger(L, m);
    lua_pushboolean(L, r);
    return 3;
}
int calendar(lua_State* L) {
    int y = integer(L, 2), m = integer(L, 3), d = integer(L, 4), r = mg_calendar(str(L, 1), &y, &m, &d);
    lua_pushinteger(L, y);
    lua_pushinteger(L, m);
    lua_pushinteger(L, d);
    lua_pushboolean(L, r);
    return 4;
}
int joystick(lua_State* L) {
    float x = optnum(L, 2, 0), y = optnum(L, 3, 0);
    int r = mg_joystick(str(L, 1), &x, &y, optnum(L, 4, 0));
    lua_pushnumber(L, x);
    lua_pushnumber(L, y);
    lua_pushboolean(L, r);
    return 3;
}
int hold(lua_State* L) { const char *label = str(L, 1), *icon = opt(L, 2); return boolean(L, mg_hold(label, icon, optnum(L, 3, 1), lua_toboolean(L, 4)) != 0); }
int bubble(lua_State* L) { const char *text = str(L, 1), *name = opt(L, 3), *time = opt(L, 4); mg_bubble(text, name, time, lua_toboolean(L, 2)); return 0; }
int countdown(lua_State* L) { const char* label = str(L, 1); mg_countdown(label, num(L, 2)); return 0; }
int ticker(lua_State* L) { const char *id = str(L, 1), *text = str(L, 2); mg_ticker(id, text, optnum(L, 3, 50)); return 0; }
int activity(lua_State* L) {
    int n;
    const char* id = str(L, 1);
    int current = (int)luaL_optnumber(L, 3, 0) - 1;
    const char** items = list(L, 2, &n);
    mg_activity(id, items, n, current);
    return 0;
}
int price(lua_State* L) { // (label, price, items [, per, button, badge])
    int n;
    const char *label = str(L, 1), *price = str(L, 2), *per = opt(L, 4), *button = opt(L, 5, "Choose"), *badge = opt(L, 6);
    const char** items = list(L, 3, &n);
    return boolean(L, mg_price(label, price, per, badge, items, n, button) != 0);
}
int qr(lua_State* L) { const char *label = str(L, 1), *text = str(L, 2); mg_qr(label, text, optnum(L, 3, 0)); return 0; }
// One of a list that counts from 1, where nil is none.
int maybe_from(lua_State* L, int i) { return (int)luaL_optnumber(L, i, 0) - 1; }
int maybe_result(lua_State* L, int v, int r) { clicked(L, v); lua_pushboolean(L, r); return 2; }
int faq(lua_State* L) { // (label, {{"Question", "Answer"}, ...} [, open])
    const char* label = str(L, 1);
    int open = maybe_from(L, 3);
    luaL_checktype(L, 2, LUA_TTABLE);
    int n = (int)lua_rawlen(L, 2);
    auto text = (const char**)lua_newuserdata(L, sizeof(char*) * (size_t)(2 * n + 1));
    for (int i = 0; i < n; i++) {
        lua_rawgeti(L, 2, i + 1);
        for (int k = 0; k < 2; k++) {
            if (!lua_istable(L, -1 - k)) return luaL_error(L, "question %d must be a table with a question and its answer", i + 1);
            lua_rawgeti(L, -1 - k, k + 1);
            if (lua_type(L, -1) != LUA_TSTRING) return luaL_error(L, "question %d must be a table with a question and its answer", i + 1);
            text[k * n + i] = lua_tostring(L, -1);
        }
        lua_pop(L, 3);
    }
    int r = mg_faq(label, text, text + n, n, &open);
    return maybe_result(L, open, r);
}
int health(lua_State* L) { // (label, value [, most, icon, style])
    static const char* const STYLES[] = {"auto", "accent", "accent2", "parts", nullptr};
    const char *label = str(L, 1), *icon = opt(L, 4, "heart");
    mg_health(label, icon, num(L, 2), optnum(L, 3, 100), luaL_checkoption(L, 5, "auto", STYLES));
    return 0;
}
int slots(lua_State* L) { // (label, icons [, selected, counts, columns])
    int n;
    const char* label = str(L, 1);
    int selected = maybe_from(L, 3), columns = (int)luaL_optnumber(L, 5, 0), *counts = nullptr;
    const char** icons = list(L, 2, &n);
    if (!lua_isnoneornil(L, 4)) {
        luaL_checktype(L, 4, LUA_TTABLE);
        if ((int)lua_rawlen(L, 4) < n) return luaL_argerror(L, 4, "one count for each icon");
        counts = (int*)lua_newuserdata(L, sizeof(int) * (size_t)(n + 1));
        for (int i = 0; i < n; i++) { lua_rawgeti(L, 4, i + 1); counts[i] = (int)lua_tonumber(L, -1); lua_pop(L, 1); }
    }
    int r = mg_slots(label, icons, counts, n, columns, &selected);
    return maybe_result(L, selected, r);
}

// ---- since 1.14 -------------------------------------------------------------------

int stepper(lua_State* L) { // (label, value [, min, max, step, format])
    float v = num(L, 2), was = v;
    int r = mg_stepper(str(L, 1), &v, optnum(L, 3, 0), optnum(L, 4, 100), optnum(L, 5, 1), opt(L, 6, "%.0f"));
    return same_number(L, 2, v, was, r);
}
int like(lua_State* L) { // (label, on [, count, icon])
    int on = lua_toboolean(L, 2), r = mg_like(str(L, 1), opt(L, 4, "heart"), &on, (int)luaL_optnumber(L, 3, -1));
    lua_pushboolean(L, on);
    lua_pushboolean(L, r);
    return 2;
}
int one_of(lua_State* L, int at, int r) { lua_pushinteger(L, at + 1); lua_pushboolean(L, r); return 2; }
int swatches(lua_State* L) { // (label, index, colors)
    luaL_checktype(L, 3, LUA_TTABLE);
    int n = (int)lua_rawlen(L, 3), at = integer(L, 2) - 1;
    auto v = (unsigned*)lua_newuserdata(L, sizeof(unsigned) * (size_t)(n + 1));
    for (int i = 0; i < n; i++) { lua_rawgeti(L, 3, i + 1); v[i] = (unsigned)(long long)lua_tonumber(L, -1); lua_pop(L, 1); }
    int r = mg_swatches(str(L, 1), v, n, &at);
    return one_of(L, at, r);
}
int compass(lua_State* L) { float v = num(L, 2), was = v; int r = mg_compass(str(L, 1), &v, optnum(L, 3, 0)); return same_number(L, 2, v, was, r); }
int battery(lua_State* L) { mg_battery(str(L, 1), num(L, 2), lua_toboolean(L, 3)); return 0; }
int player(lua_State* L) { // (id, title, artist, position, length, playing) -> position, playing, action
    static const char* const ACTIONS[] = {"play", "back", "next", "seek"};
    float at = num(L, 4);
    int on = lua_toboolean(L, 6), r = mg_player(str(L, 1), str(L, 2), str(L, 3), &at, num(L, 5), &on);
    lua_pushnumber(L, at);
    lua_pushboolean(L, on);
    if (r > 0 && r <= 4) lua_pushstring(L, ACTIONS[r - 1]); else lua_pushnil(L);
    return 3;
}
int quote(lua_State* L) { const char* text = str(L, 1); mg_quote(text, lua_isnoneornil(L, 2) ? nullptr : str(L, 2)); return 0; }
int code_box(lua_State* L) { const char *label = str(L, 1), *code = str(L, 2); return boolean(L, mg_code_box(label, code) != 0); }
int carousel(lua_State* L) { int n, at = integer(L, 2) - 1; const char* label = str(L, 1); const float h = optnum(L, 4, 0); const char** all = list(L, 3, &n); int r = mg_carousel(label, all, n, &at, h); return one_of(L, at, r); }
int wheel(lua_State* L) { int n, at = integer(L, 2) - 1; const char* label = str(L, 1); const float h = optnum(L, 4, 0); const char** all = list(L, 3, &n); int r = mg_wheel(label, all, n, &at, h); return one_of(L, at, r); }
int trend(lua_State* L) { int n; const char *label = str(L, 1), *value = str(L, 2), *change = opt(L, 3); const float* v = floats(L, 4, &n); mg_trend(label, value, change, v, n); return 0; }
int model(lua_State* L) { // (label, shape [, turn, style, height]) -> turn, changed
    static const char* const SHAPES[] = {"sphere", "cube", "gem", "pyramid", "torus", "cylinder", "knot", "wave", nullptr};
    static const char* const STYLES[] = {"wire", "dots", "both", "bold", nullptr};
    int shape = luaL_checkoption(L, 2, nullptr, SHAPES), style = luaL_checkoption(L, 4, "wire", STYLES);
    float v = optnum(L, 3, 0);
    int r = mg_model(str(L, 1), shape, style, &v, optnum(L, 5, 0));
    lua_pushnumber(L, v);
    lua_pushboolean(L, r);
    return 2;
}
int mask(lua_State* L) { // (shape [, {round =, left =, top =, right =, bottom =, percent =}], fn)
    static const char* const SHAPES[] = {"none", "round", "ellipse", "diamond", "hexagon", "star", "heart", "slant", "arch", "ticket", nullptr};
    int shape = luaL_checkoption(L, 1, "none", SHAPES), fn = find_function(L, 2);
    float round = 0, percent = 20;
    if (lua_istable(L, 2)) {
        lua_getfield(L, 2, "round"); if (lua_isnumber(L, -1)) round = (float)lua_tonumber(L, -1);
        lua_getfield(L, 2, "percent"); if (lua_isnumber(L, -1)) percent = (float)lua_tonumber(L, -1);
        lua_pop(L, 2);
    }
    int sides = (option(L, 2, "left") ? 1 : 0) | (option(L, 2, "top") ? 2 : 0) | (option(L, 2, "right") ? 4 : 0) | (option(L, 2, "bottom") ? 8 : 0);
    mg_mask_begin(shape, round, sides, percent);
    return body(L, fn, mg_mask_end);
}
int numbers(lua_State* L, const float* v, int n) { lua_createtable(L, n, 0); for (int i = 0; i < n; i++) { lua_pushnumber(L, v[i]); lua_rawseti(L, -2, i + 1); } return 1; }
int microphone(lua_State* L) { return boolean(L, mg_microphone(lua_toboolean(L, 1)) != 0); }
int microphone_state(lua_State* L) { static const char* const STATES[] = {"off", "starts", "on", "refused", "missing"}; lua_pushstring(L, STATES[mg_microphone_state()]); return 1; }
int microphone_level(lua_State* L) { lua_pushnumber(L, mg_microphone_level()); return 1; }
int microphone_speaking(lua_State* L) { return boolean(L, mg_microphone_speaking() != 0); }
int microphone_tune(lua_State* L) { mg_microphone_tune(optnum(L, 1, .16), optnum(L, 2, 1)); return 0; }
int microphone_read(lua_State* L) {
    int most = (int)luaL_optnumber(L, 1, 4800);
    if (most < 1 || most > 480000) return luaL_argerror(L, 1, "1 to 480000 samples");
    auto v = (float*)lua_newuserdata(L, sizeof(float) * (size_t)most);
    int n = mg_microphone_read(v, most);
    return numbers(L, v, n);
}
int microphone_spectrum(lua_State* L) {
    int n = (int)luaL_optnumber(L, 1, 32);
    if (n < 1 || n > 1024) return luaL_argerror(L, 1, "1 to 1024 bands");
    float v[1024];
    mg_microphone_spectrum(v, n);
    return numbers(L, v, n);
}
int microphone_button(lua_State* L) { int on = lua_toboolean(L, 2), r = mg_microphone_button(str(L, 1), &on, lua_toboolean(L, 3)); lua_pushboolean(L, on); lua_pushboolean(L, r); return 2; }
int voice(lua_State* L) { // (label [, detail, level, style, height])
    static const char* const STYLES[] = {"ring", "orb", "bars", "line", nullptr};
    const char *label = str(L, 1), *detail = opt(L, 2);
    return boolean(L, mg_voice(label, detail, optnum(L, 3, -1), luaL_checkoption(L, 4, "ring", STYLES), optnum(L, 5, 0)) != 0);
}
int theme_group(lua_State* L) { lua_pushstring(L, mg_theme_group(str(L, 1))); return 1; }
int background_music(lua_State* L) { mg_background_music(num(L, 1)); return 0; }
int bloom_preset(lua_State* L) { return boolean(L, mg_bloom_preset(str(L, 1)) != 0); }
int glass_preset(lua_State* L) { return boolean(L, mg_glass_preset(str(L, 1)) != 0); }
int all_names(lua_State* L, int n, const char* (*name)(int)) { lua_createtable(L, n, 0); for (int i = 0; i < n; i++) { lua_pushstring(L, name(i)); lua_rawseti(L, -2, i + 1); } return 1; }
int bloom_presets(lua_State* L) { return all_names(L, mg_bloom_preset_count(), mg_bloom_preset_name); }
int glass_presets(lua_State* L) { return all_names(L, mg_glass_preset_count(), mg_glass_preset_name); }

int radar(lua_State* L) { // (label, {{"Name", 3}, ...} [, height, most])
    float most = optnum(L, 4, 0), h = optnum(L, 3, 0);
    return parts(L, [most, h](const char* label, const char* const* names, const float* v, int n, float) { mg_radar(label, names, v, n, most, h); });
}
int equalizer(lua_State* L) { // (label, names, values [, min, max, height]) changes the values
    int n, m;
    const char* label = str(L, 1);
    float lo = optnum(L, 4, -12), hi = optnum(L, 5, 12), h = optnum(L, 6, 0);
    const char** names = list(L, 2, &n);
    auto v = (float*)floats(L, 3, &m); // a copy
    if (n > m) n = m;
    int r = mg_equalizer(label, v, names, n, lo, hi, h);
    if (r) for (int i = 0; i < n; i++) {
        lua_rawgeti(L, 3, i + 1);
        bool other = (float)lua_tonumber(L, -1) != v[i];
        lua_pop(L, 1);
        if (other) { lua_pushnumber(L, v[i]); lua_rawseti(L, 3, i + 1); }
    }
    return boolean(L, r != 0);
}
int levels(lua_State* L) { // (label [, levels, height, style])
    static const char* const STYLES[] = {"bars", "mirror", "line", "dots", nullptr};
    int n;
    const char* label = str(L, 1);
    float h = optnum(L, 3, 0);
    int style = luaL_checkoption(L, 4, "bars", STYLES);
    const float* v = floats(L, 2, &n);
    mg_levels(label, v, n, h, style);
    return 0;
}
int clipboard(lua_State* L) { lua_pushstring(L, mg_clipboard_get()); return 1; }
int set_clipboard(lua_State* L) { mg_clipboard_set(str(L, 1)); return 0; }
int open_link(lua_State* L) { return boolean(L, mg_open_link(str(L, 1)) != 0); }
int sound_pack(lua_State* L) { return boolean(L, mg_ui_sound_pack(str(L, 1)) != 0); }
int sound_packs(lua_State* L) {
    lua_newtable(L);
    for (int i = 0;; i++) { const char* s = mg_ui_sound_pack_name(i); if (!*s) return 1; lua_pushstring(L, s); lua_rawseti(L, -2, i + 1); }
}
void field(lua_State* L, const char* name, const char* value) { lua_pushstring(L, value); lua_setfield(L, -2, name); }
int sounds(lua_State* L) {
    lua_newtable(L);
    for (int i = 0; i < mg_sound_preset_count(); i++) { lua_newtable(L); field(L, "name", mg_sound_preset(i)); field(L, "group", mg_sound_preset_group(i)); lua_rawseti(L, -2, i + 1); }
    return 1;
}
int soundtrack(lua_State* L) { const char* name = str(L, 1); return boolean(L, mg_soundtrack(name, optnum(L, 2, .5)) != 0); }
int soundtracks(lua_State* L) {
    lua_newtable(L);
    for (int i = 0; i < mg_soundtrack_count(); i++) {
        lua_newtable(L);
        field(L, "name", mg_soundtrack_name(i)); field(L, "group", mg_soundtrack_group(i)); field(L, "about", mg_soundtrack_about(i));
        lua_rawseti(L, -2, i + 1);
    }
    return 1;
}
int presets(lua_State* L) {
    lua_newtable(L);
    for (int i = 0; i < mg_preset_count(); i++) {
        const char* name = mg_preset_name(i);
        lua_newtable(L);
        field(L, "name", name); field(L, "group", mg_preset_group(name)); field(L, "about", mg_preset_about(name));
        lua_pushboolean(L, mg_preset_whole(name)); lua_setfield(L, -2, "whole");
        lua_rawseti(L, -2, i + 1);
    }
    return 1;
}
int preset(lua_State* L) { const char* s = mg_preset_text(str(L, 1)); if (*s) lua_pushstring(L, s); else lua_pushnil(L); return 1; }
int theme_text(lua_State* L) { lua_pushstring(L, mg_theme_text()); return 1; }
int theme_parse(lua_State* L) { const char *name = str(L, 1), *text = str(L, 2); return boolean(L, mg_theme_parse(name, text) != 0); }

// ---- forms ----------------------------------------------------------------------------------------------

// A form is a table { name = "..." }, whose methods are below.
const char* form(lua_State* L) {
    luaL_checktype(L, 1, LUA_TTABLE);
    lua_getfield(L, 1, "name");
    const char* s = lua_tostring(L, -1);
    if (!s) luaL_argerror(L, 1, "form expected, use form:method()");
    lua_replace(L, 1); // keeps the text alive
    return s;
}
int form_new(lua_State* L, const char* name, int ok) {
    if (!ok) return luaL_error(L, "MeGUI: %s", mg_error());
    lua_newtable(L);
    lua_pushstring(L, name);
    lua_setfield(L, -2, "name");
    luaL_getmetatable(L, "megui.Form");
    lua_setmetatable(L, -2);
    return 1;
}
int form_load(lua_State* L) { const char* p = str(L, 1); return form_new(L, p, mg_form_load(p, p)); }
int form_parse(lua_State* L) { const char* p = str(L, 1); return form_new(L, p, mg_form_parse(p, str(L, 2))); }
int form_from_code(lua_State* L) { const char* p = str(L, 1); return form_new(L, p, mg_form_from_code(p, str(L, 2))); }
#ifndef MEGUI_LUA_NO_APP
int form_frame(lua_State* L) { // the name and the function are its upvalues
    const char* f = lua_tostring(L, lua_upvalueindex(1));
    mg_form_live(f);
    mg_form_window(f, MG_WINDOW_FILL);
    lua_pushvalue(L, lua_upvalueindex(2));
    lua_call(L, 0, 0);
    return 0;
}
int form_run(lua_State* L) { // form:run([options,] fn)
    int fn = find_function(L, 2);
    const char* f = form(L);
    float w = 0, h = 0;
    mg_form_size(f, &w, &h);
    lua_pushcfunction(L, run);
    lua_pushstring(L, mg_form_title(f));
    lua_pushinteger(L, (int)w);
    lua_pushinteger(L, (int)h);
    if (fn > 2) lua_pushvalue(L, 2); else lua_newtable(L);
    lua_pushvalue(L, 1);
    lua_pushvalue(L, fn);
    lua_pushcclosure(L, form_frame, 2);
    lua_call(L, 5, 0);
    return 0;
}
#endif
int form_window(lua_State* L) { bool fill = lua_isnoneornil(L, 2) || lua_toboolean(L, 2); lua_pushinteger(L, mg_form_window(form(L), fill ? unsigned(MG_WINDOW_FILL) : 0u)); return 1; }
int form_show(lua_State* L) { lua_pushinteger(L, mg_form_show(form(L))); return 1; }
int form_live(lua_State* L) { return boolean(L, mg_form_live(form(L)) != 0); }
int form_size(lua_State* L) { float w = 0, h = 0; mg_form_size(form(L), &w, &h); lua_pushnumber(L, w); lua_pushnumber(L, h); return 2; }
int form_title(lua_State* L) { lua_pushstring(L, mg_form_title(form(L))); return 1; }
int form_controls(lua_State* L) {
    const char* f = form(L);
    lua_newtable(L);
    for (int i = 0;; i++) { const char* s = mg_form_control(f, i); if (!*s) return 1; lua_pushstring(L, s); lua_rawseti(L, -2, i + 1); }
}
int form_gives(lua_State* L) { const char* c = str(L, 2); lua_pushstring(L, mg_form_gives(form(L), c)); return 1; }
int form_event(lua_State* L) { const char* c = str(L, 2); return boolean(L, mg_form_event(form(L), c) != 0); }
int form_events(lua_State* L) {
    const char* f = form(L);
    lua_newtable(L);
    for (int i = 0;; i++) { const char* s = mg_form_event_name(f, i); if (!*s) return 1; lua_pushstring(L, s); lua_rawseti(L, -2, i + 1); }
}
int form_on(lua_State* L) { const char* c = str(L, 2); return boolean(L, mg_form_number(form(L), c, 0) != 0); }
int form_number(lua_State* L) { const char* c = str(L, 2); int part = (int)luaL_optnumber(L, 3, 0); lua_pushnumber(L, mg_form_number(form(L), c, part)); return 1; }
int form_text(lua_State* L) { const char* c = str(L, 2); lua_pushstring(L, mg_form_text(form(L), c)); return 1; }
int form_set(lua_State* L) { // form:set(control, text or number or boolean [, part])
    const char *c = str(L, 2), *f = form(L);
    int part = (int)luaL_optnumber(L, 4, 0);
    if (lua_type(L, 3) == LUA_TSTRING) return boolean(L, mg_form_set_text(f, c, lua_tostring(L, 3)) != 0);
    float v = lua_isboolean(L, 3) ? (float)lua_toboolean(L, 3) : num(L, 3);
    return boolean(L, mg_form_set_number(f, c, part, v) != 0);
}
int form_property(lua_State* L) { const char *c = str(L, 2), *p = str(L, 3); lua_pushstring(L, mg_form_get(form(L), c, p)); return 1; }
int set_property(lua_State* L, const char* p, int value) {
    const char* c = str(L, 2);
    const char* v = lua_isboolean(L, value) ? (lua_toboolean(L, value) ? "true" : "false") : str(L, value);
    return boolean(L, mg_form_set(form(L), c, p, v) != 0);
}
int form_set_property(lua_State* L) { return set_property(L, str(L, 3), 4); }
int form_enable(lua_State* L) { if (lua_gettop(L) < 3) lua_pushboolean(L, 1); return set_property(L, "enabled", 3); }
int form_visible(lua_State* L) { if (lua_gettop(L) < 3) lua_pushboolean(L, 1); return set_property(L, "visible", 3); }
int form_rect(lua_State* L) {
    const char* c = str(L, 2);
    float r[4];
    if (!mg_form_rect(form(L), c, r)) return 0;
    for (float v : r) lua_pushnumber(L, v);
    return 4;
}
int form_save(lua_State* L) { const char* p = str(L, 2); return boolean(L, mg_form_save(form(L), p) != 0); }
int form_source(lua_State* L) { lua_pushstring(L, mg_form_source(form(L))); return 1; }
int form_designer(lua_State* L) { return boolean(L, mg_designer(form(L), MG_WINDOW_FILL) != 0); }
int form_set_opacity(lua_State* L) { char v[16]; snprintf(v, sizeof v, "%.0f", luaL_checknumber(L, 2) * 100); return boolean(L, mg_form_set(form(L), "", "opacity", v) != 0); }
int form_host(lua_State* L) { // form:host(your_name [, port, this_computer]) -> invitation
    const char* name = str(L, 2);
    int port = (int)luaL_optnumber(L, 3, 0);
    unsigned flags = lua_toboolean(L, 4) ? unsigned(MG_COLLAB_THIS_COMPUTER) : 0u;
    const char* f = form(L);
    if (!mg_collab_host(f, name, port, flags)) return luaL_error(L, "MeGUI: %s", mg_error());
    lua_pushstring(L, mg_collab_invitation(f));
    return 1;
}
int form_join(lua_State* L) { const char *invitation = str(L, 2), *name = str(L, 3); return boolean(L, mg_collab_join(form(L), invitation, name) != 0); }
int form_leave(lua_State* L) { mg_collab_leave(form(L)); return 0; }
int form_sharing(lua_State* L) { // -> state, message
    static const char* const STATES[] = {"off", "connecting", "hosting", "joined"};
    const char* f = form(L);
    lua_pushstring(L, STATES[mg_collab_state(f) & 3]);
    lua_pushstring(L, mg_collab_message(f));
    return 2;
}
int form_members(lua_State* L) { // -> { { name = , doing = }, ... }
    const char* f = form(L);
    lua_newtable(L);
    for (int i = 0; i < mg_collab_count(f); i++) {
        lua_newtable(L);
        lua_pushstring(L, mg_collab_member(f, i)); lua_setfield(L, -2, "name");
        lua_pushstring(L, mg_collab_doing(f, i)); lua_setfield(L, -2, "doing");
        lua_rawseti(L, -2, i + 1);
    }
    return 1;
}
int form_items(lua_State* L) { // form:items(control, { "one", "two" })
    const char *f = form(L), *c = str(L, 2);
    luaL_checktype(L, 3, LUA_TTABLE);
    luaL_Buffer b;
    luaL_buffinit(L, &b);
    for (int i = 1, n = (int)lua_rawlen(L, 3); i <= n; i++) {
        if (i > 1) luaL_addlstring(&b, "\n", 1);
        lua_rawgeti(L, 3, i);
        luaL_addvalue(&b);
    }
    luaL_pushresult(&b);
    return boolean(L, mg_form_set(f, c, "items", lua_tostring(L, -1)) != 0);
}
int form_line(lua_State* L) { // Form.line(text)
    luaL_gsub(L, str(L, 1), "\r\n", " ");
    luaL_gsub(L, lua_tostring(L, -1), "\n", " ");
    luaL_gsub(L, lua_tostring(L, -1), "\r", " ");
    luaL_gsub(L, lua_tostring(L, -1), "|", "/");
    luaL_gsub(L, lua_tostring(L, -1), "##", "# #");
    return 1;
}
int form_insert(lua_State* L) { const char *text = str(L, 2), *into = opt(L, 3); lua_pushinteger(L, mg_form_insert(form(L), text, into, optnum(L, 4, 0), optnum(L, 5, 0))); return 1; }
int form_animations(lua_State* L) {
    const char* f = form(L);
    lua_newtable(L);
    for (int i = 0;; i++) { const char* s = mg_form_animation(f, i); if (!*s) return 1; lua_pushstring(L, s); lua_rawseti(L, -2, i + 1); }
}
int form_play(lua_State* L) { const char* a = str(L, 2); return boolean(L, (lua_toboolean(L, 3) ? mg_form_play_back : mg_form_play)(form(L), a) != 0); }
int form_stop(lua_State* L) { return boolean(L, mg_form_stop(form(L), opt(L, 2)) != 0); }
int form_seek(lua_State* L) { const char* a = str(L, 2); return boolean(L, mg_form_seek(form(L), a, num(L, 3)) != 0); }
int form_playing(lua_State* L) { return boolean(L, mg_form_playing(form(L), opt(L, 2)) != 0); }
int form_page(lua_State* L) { lua_pushstring(L, mg_project_now(form(L))); return 1; }
int form_pages(lua_State* L) {
    const char* f = form(L);
    lua_newtable(L);
    for (int i = 0; i < mg_project_page_count(f); i++) { lua_pushstring(L, mg_project_page(f, i)); lua_rawseti(L, -2, i + 1); }
    return 1;
}
int form_go(lua_State* L) { const char* page = str(L, 2); return boolean(L, mg_project_go(form(L), page) != 0); }
int form_back(lua_State* L) { return boolean(L, mg_project_back(form(L)) != 0); }

const luaL_Reg FORM[] = {{"load", form_load}, {"parse", form_parse}, {"from_code", form_from_code},
#ifndef MEGUI_LUA_NO_APP
    {"run", form_run},
#endif
    {"window", form_window}, {"show", form_show}, {"live", form_live}, {"size", form_size}, {"title", form_title}, {"controls", form_controls}, {"gives", form_gives}, {"event", form_event}, {"events", form_events}, {"on", form_on}, {"number", form_number},
    {"text", form_text}, {"set", form_set}, {"property", form_property}, {"set_property", form_set_property}, {"enable", form_enable}, {"visible", form_visible}, {"rect", form_rect}, {"save", form_save},
    {"source", form_source}, {"designer", form_designer},
    {"set_opacity", form_set_opacity}, {"host", form_host}, {"join", form_join}, {"leave", form_leave}, {"sharing", form_sharing}, {"members", form_members},
    {"items", form_items}, {"line", form_line}, {"insert", form_insert}, {"animations", form_animations}, {"play", form_play}, {"stop", form_stop}, {"seek", form_seek}, {"playing", form_playing}, {"page", form_page}, {"pages", form_pages}, {"go", form_go}, {"back", form_back}, {nullptr, nullptr}};

// ---- headless, for tests -----------------------------------------------------------------------------

int test_start(lua_State* L) {
    if (running) return luaL_error(L, "MeGUI is already running");
    if (!mg_embed_init(nullptr)) return luaL_error(L, "MeGUI: %s", mg_error());
    mg_sound_external(1); // tests stay silent
    running = true;
    return 0;
}
int test_stop(lua_State*) { if (running) mg_embed_shutdown(); running = false; return 0; }
int test_frame(lua_State* L) { mg_frame_begin(800, 600, 1, 1 / 60.f); return body(L, 1, mg_frame_end); }
int test_mouse(lua_State* L) { mg_input_mouse(num(L, 1), num(L, 2)); return 0; }
int test_button(lua_State* L) { mg_input_button(integer(L, 1), lua_toboolean(L, 2)); return 0; }
int test_key(lua_State* L) { mg_input_key(integer(L, 1), lua_toboolean(L, 2), (int)luaL_optnumber(L, 3, 0)); return 0; }
int test_gamepad(lua_State* L) { mg_input_gamepad((unsigned)integer(L, 1), optnum(L, 2, 0), optnum(L, 3, 0)); return 0; }
int test_char(lua_State* L) { mg_input_char((unsigned)integer(L, 1)); return 0; }

const luaL_Reg TEST[] = {{"start", test_start}, {"stop", test_stop}, {"frame", test_frame}, {"mouse", test_mouse}, {"button", test_button}, {"key", test_key}, {"char", test_char}, {"gamepad", test_gamepad}, {nullptr, nullptr}};
#define F(n) {#n, n}
const luaL_Reg FUNCS[] = {
#ifndef MEGUI_LUA_NO_APP
    F(run), F(quit),
#endif
    F(window), F(window_position), F(window_controls), F(sidebar), F(sidebar_bottom), F(brand), F(nav_group), F(nav), F(leaf), F(radio), F(tree), F(profile),
    F(header), F(header_right), F(title), F(icon_button), F(footer), F(content), F(columns), F(next_column), F(row), F(card), F(card_toggle), F(panel), F(scroll), F(split),
    F(button), F(toggle), F(checkbox), F(slider), F(slider_int), F(range), F(number), F(combo), F(tabs), F(tab_bar), F(tile), F(chips), F(rating), F(icon_picker), F(rings), F(multi_combo), F(keybind), {"color", color_control}, F(selectable), F(search), F(input), F(text_area),
    F(text), F(muted), F(heading), F(badge), F(separator), F(space), F(describe), F(tooltip), F(progress), F(spinner), F(notify), F(loading), F(table), F(table_row), F(cell), F(log), F(log_line), F(stat), F(plot_line), F(plot_bars), F(gauge),
    F(settings), F(open_popup), F(popup), F(open_modal), F(modal), F(close_popup), F(context_menu),
    F(dock), F(dock_panel), F(dock_show), F(dock_reset), F(menu), F(menu_item), F(drag_source), F(drop_target), {"list", list_},
    F(vector), F(knob), F(slider_vertical), F(date), F(input_suggest), F(chart), F(axis_x), F(axis_y), F(series), F(donut), F(heatmap), F(cell_control), F(table_row_height), F(multi_select),
    F(canvas), F(canvas_item), F(canvas_point), F(canvas_mouse), F(nodes), F(node), F(node_input), F(node_output), F(node_link), F(node_selected), F(nodes_fit), F(curve), F(curve_at), F(timeline), F(track), F(clip), F(track_key),
    F(submenu), F(menu_check), F(palette), F(command), F(open_palette), F(undo), F(redo), F(can_undo), F(can_redo), F(undo_keys), F(markdown), F(inspector), F(theme_editor), F(look), F(look_button), F(look_file), F(look_themes), F(look_text), F(look_apply), F(look_reset), F(user_file),
    F(animate), F(animate_color), F(spring), F(ease), F(loop), F(pulse), F(keyframes), F(motion), F(replay), F(page_motion), F(group), F(bloom), F(emission), F(effect), F(burst), F(text_effect), F(register_effect),
    F(theme_metric), F(theme_color), F(theme_add), F(theme_save), F(theme_load), F(styled), F(corners), F(glass), F(draw_glass), F(draw_glass_pair), F(draw_rim),
    F(ui_sounds), F(ui_sound), F(ui_event), F(play), F(play_loop), F(set_sound), F(stop_sound), F(is_playing), F(sound_volume), F(load_sound), F(create_sound), F(create_tone), F(sound_level), F(sound_spectrum), F(visualizer),
    F(segmented), F(pin), F(password), F(password_strength), F(calendar), F(joystick), F(hold), F(bubble), F(countdown), F(ticker), F(activity), F(price), F(qr), F(faq), F(health), F(slots), F(radar), F(equalizer), F(levels), F(clipboard), F(set_clipboard), F(open_link), F(sound_pack), F(sound_packs), F(sounds), F(soundtrack), F(soundtracks), F(presets), F(preset), F(theme_text), F(theme_parse), {"clock", clock_},
    F(stepper), F(like), F(swatches), F(compass), F(battery), F(player), F(quote), F(code_box), F(carousel), F(wheel), F(trend), F(model), F(mask), F(microphone), F(microphone_state), F(microphone_level), F(microphone_speaking), F(microphone_tune), F(microphone_read), F(microphone_spectrum), F(microphone_button), F(voice), F(theme_group), F(background_music), F(bloom_preset), F(bloom_presets), F(glass_preset), F(glass_presets),
    F(theme), F(themes), F(icons), F(accent), F(zoom), F(background), F(backgrounds), F(background_group), F(background_picker), F(window_effect), F(window_opacity),
    F(alert), F(avatar), F(avatars), F(person), F(steps), F(breadcrumbs), F(pages), F(key_caps), F(skeleton), F(empty), F(fold), F(opacity), F(animations), F(disabled), F(id), F(filter), F(item_hovered), F(shortcut), F(key_name), {"time", time_}, F(fps), F(stats),
    F(save_state), F(load_state), F(screenshot), F(font), F(font_fallback), F(register_icon), F(item), F(mouse), F(draw_rect), F(draw_line), F(draw_circle), F(draw_text), F(draw_icon), F(text_width),
    {nullptr, nullptr}};
} // namespace

EXPORT int luaopen_megui(lua_State* L) {
    lua_newtable(L);
    set_functions(L, FUNCS);
    lua_newtable(L);
    set_functions(L, TEST);
    lua_setfield(L, -2, "test");
    lua_newtable(L);
    set_functions(L, FORM);
    luaL_newmetatable(L, "megui.Form");
    lua_pushvalue(L, -2);
    lua_setfield(L, -2, "__index");
    lua_pop(L, 1);
    lua_setfield(L, -2, "Form");
    lua_pushstring(L, mg_version());
    lua_setfield(L, -2, "version");
    return 1;
}
