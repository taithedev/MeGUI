// MeGUI internals. Not part of the public API.
#pragma once
#include "megui.h"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <algorithm>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace mg {

using u8 = unsigned char;
using u32 = uint32_t;
using u64 = uint64_t;

constexpr float PI = 3.14159265358979f;
constexpr float FAR_AWAY = 1e6f;

inline float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }
inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }

FILE* open_file(const char* utf8_path, const char* mode); // null if it cannot be opened
void web_keep(const char* path); // web only
bool web_restore(const char* path);
void keep_file(const char* path);                        // in a browser, files last until the page is closed unless this is called

struct Rect {
    float x = 0, y = 0, w = 0, h = 0;
    float r() const { return x + w; }
    float b() const { return y + h; }
    float cx() const { return x + w * .5f; }
    float cy() const { return y + h * .5f; }
    bool has(float px, float py) const { return px >= x && py >= y && px < x + w && py < y + h; }
    Rect inset(float d) const { return {x + d, y + d, w - 2 * d, h - 2 * d}; }
};
inline Rect intersect(const Rect& a, const Rect& b) {
    float x0 = std::max(a.x, b.x), y0 = std::max(a.y, b.y), x1 = std::min(a.r(), b.r()), y1 = std::min(a.b(), b.b());
    return {x0, y0, std::max(0.f, x1 - x0), std::max(0.f, y1 - y0)};
}

struct Col {
    float r = 0, g = 0, b = 0, a = 1;
};
inline Col hex(u32 c) { return {((c >> 24) & 255) / 255.f, ((c >> 16) & 255) / 255.f, ((c >> 8) & 255) / 255.f, (c & 255) / 255.f}; }
inline u32 unhex(Col c) {
    auto q = [](float v) { return (u32)(clampf(v, 0, 1) * 255.f + .5f); };
    return (q(c.r) << 24) | (q(c.g) << 16) | (q(c.b) << 8) | q(c.a);
}
inline Col fade(Col c, float a) { c.a *= a; return c; }
inline Col mix(Col a, Col b, float t) { return {lerpf(a.r, b.r, t), lerpf(a.g, b.g, t), lerpf(a.b, b.b, t), lerpf(a.a, b.a, t)}; }

// ---- drawing --------------------------------------------------------------

enum Kind { K_RECT, K_GLYPH, K_LINE, K_ARC, K_SHADOW, K_SV, K_HUE, K_IMAGE, K_BLUR, K_CHECKER, K_AREA, K_AURORA, K_SILK, K_ECLIPSE, K_WAVES, K_GRID, K_NEBULA, K_CUSTOM, K_EDGE, K_SHINE, K_GLASS, K_RIM, K_MASK, K_FLOW, K_FIGURE };
enum Corner { C_TL = 1, C_TR = 2, C_BR = 4, C_BL = 8, C_ALL = 15 };

// One instance per primitive, in physical pixels. The whole UI is a single
// instanced draw call unless a user texture or a glass panel splits it.
struct Inst {
    float rect[4];
    float uv[4];
    float clip[4]; // x0 y0 x1 y1, or x1 y1 x0 y0 when it was made inside of something that is turned
    u32 c0, c1, c2, corners; // corners: bits 0-3 which are round, 8-15 how much it glows, 16 too small to block glow, 17-23 smoothing, 4-7 and 24-31 how far it is turned around its middle
    float radius, border, soft, kind; // soft: for filled shapes four radii as 6-bit parts of radius, 0 = all the same
    float mask[4]; // x y w h of a mask around it, see mask_from
    u32 how;       // which mask, 0 = none
};
static_assert(sizeof(Inst) == 100, "instance layout is shared with the shader");

struct Cmd {
    int start = 0;
    unsigned tex = 0;
    bool blur = false; // capture and blur what is already drawn before this command
    int fx = 0;        // custom shader effect, 0 = none, FX_PACK and up = a pack of backgrounds.h
};
constexpr int FX_PACK = 1000;
// A pack draws nothing but its backgrounds, so it never shares a command with other shapes.
inline bool same_fx(int a, int b) { return a == b || ((!a || !b) && a < FX_PACK && b < FX_PACK); }

struct DrawList {
    std::vector<Inst> v;
    std::vector<Cmd> cmds;
    void clear() { v.clear(); cmds.clear(); }
};

struct Atlas {
    static constexpr int SIZE = 2048;
    std::vector<u8> px;
    int penX = 1, penY = 1, rowH = 0;
    int dirty0 = 0, dirty1 = SIZE; // dirty row range
    bool full = false;
};

struct Glyph {
    float ox = 0, oy = 0, w = 0, h = 0; // offset from pen and size, in physical pixels
    float u = 0, v = 0;                 // atlas position in texels
};

// Renderer backend. Headless when there is none.
struct Renderer {
    void (*render)(const DrawList& dl, int fbw, int fbh, float time);
    void (*shutdown)();
    bool (*read)(std::vector<u8>& rgba, int w, int h);
    unsigned (*texture)(const u8* rgba, int w, int h);
    void (*texture_free)(unsigned t);
    unsigned (*wrap)(void* native);
    bool (*effect)(int index, const char* code, std::string& err); // compile a custom shader effect
};
// They set g->rd when they succeed.
bool gl_init(mg_gl_loader loader, std::string& err);
bool d3d11_init(void* device, void* context, std::string& err);
bool d3d12_init(void* device, void* queue, std::string& err);
void d3d12_target(void* list, void* resource, int format);
bool direct3d_shaders_ready(); // dxbc.inc has all of them
unsigned vulkan_shader_hash(); // of the sources spirv.inc was made from
bool vulkan_init(void* instance, void* gpu, void* device, void* queue, void* get, int frames, std::string& err);
void vulkan_target(void* cmd, unsigned long long image, unsigned long long view, int format, int w, int h, int samples);
void gl_clear(float r, float g, float b, float a);
bool save_shot();
bool save_png(const char* path, const std::vector<u8>& rgba, int w, int h, int channels);
// Separate windows of the ready-made app: drawn into a texture by the main context, then copied by the context of the window.
void gl_surface(u32 id, const DrawList& dl, int w, int h, float time);
void gl_surface_present(u32 id, int fbw, int fbh);
void gl_surface_free(u32 id);
bool gl_surface_read(u32 id, std::vector<u8>& rgba, int& w, int& h);

// ---- theme ----------------------------------------------------------------

struct Theme {
    Col c[MG_COL_COUNT];
    float m[MG_METRIC_COUNT];
    float square = 0; // 1 = square slider knobs
};
const char* theme_name(int index); // the built-in ones, below theme_count()
extern const char* const COLOR_NAMES[];
extern const char* const METRIC_NAMES[];
extern const char* const COLOR_TITLES[];
struct MetricInfo { const char *label, *name; float lo, hi; const char* f; };
extern const MetricInfo METRIC_INFO[];
std::string theme_text(const Theme& t);
bool theme_read(Theme& t, const std::string& s); // 0 = it is no theme. Lines left out keep their value
float readable(const Col& a, const Col& b);      // how well one is seen on the other, from 1 to 21
void to_hsv(const Col& c, float& h, float& s, float& v);
Col from_hsv(float h, float s, float v);
int theme_count();
Theme theme_make(int index);
Theme theme_at(int index); // also those the program added
void on_accent(Theme& t);  // black or white, whichever can be read

// What the person at the screen changed, see mg_look. NAN and colors that are not set follow the program.
struct Look {
    enum { SIZE, TEXT, SPACE, CORNERS, LIQUID, FROST, GLOW, CALM, SOUND, COUNT };
    std::string theme, path, source;
    bool has[MG_COL_COUNT] = {};
    Col c[MG_COL_COUNT];
    float v[COUNT] = {NAN, NAN, NAN, NAN, NAN, NAN, NAN, NAN, NAN};
    Theme base;                    // of the program
    float zoom0 = 1, sound0 = 0;   // of the program
    bool on = false, dirty = false, all = false;
    std::vector<std::string> offer; // empty = every theme
    bool any() const { return on; }
};
Theme look_over(const Theme& base);
void look_frame();
void zoom_to(float factor);
void look_close();

// ---- context --------------------------------------------------------------

struct State {
    float a[6] = {0, 0, 0, 0, 0, 0};
    float v[3] = {0, 0, 0}; // speed of the first three, for glide
    unsigned set = 0;
    int frame = -1;
    int gear = -10;
    int over = -10; // the last frame the mouse was on it
    int used = 0;
    int dup = 0;
};

struct Value {
    char type = 0; // f: up to 4 floats, s: text
    int n = 0;
    float f[4] = {0, 0, 0, 0};
    std::string s;
};
struct Saved {
    std::string path;
    Value v;
    int frame = -1;
};
// One change made by the user. Changes of the same press or key belong together.
struct Undo { u64 id; std::string path; Value from, to; int gesture, session; };

enum class Flow { V, H, Cells, Cell }; // Cell: a table cell, items are centered in it
struct Layout {
    Flow flow = Flow::V;
    float x = 0, y = 0, w = 0, h = 0;
    float gap = 0, x0 = 0, y0 = 0, bottom = 0;
    int cols = 1, col = 0;
    float rowMax = 0;
};

struct ColumnSet { int n, cur; float x, y, w, maxY, gap; };

// Four radii instead of one, asked for with mg_corners.
struct Radii { float v[4] = {0, 0, 0, 0}; bool on = false; float most() const { return std::max(std::max(v[0], v[1]), std::max(v[2], v[3])); } };

struct Window {
    u64 id = 0, owner = 0; // a floating dock panel stays above the window that owns it
    std::string title;
    bool outside = false; // has a desktop window of its own
    Rect r, body;
    float minW = 320, minH = 200;
    unsigned flags = 0;
    int frame = -1;
    float open = 0, opacity = 1;
    DrawList dl;
    float footerH = 0; int footerFrame = -10;
    Radii corners;
    float navV[4] = {};
    std::string pageNext, page;
    float pageAnim = 1, pageStart = 0; int cardIndex = 0;
    // navigation highlight
    Rect navTarget, navRect; bool navSeen = false, navInit = false;
    // drag
    int dragEdge = 0; bool dragging = false;
    float grabX = 0, grabY = 0; Rect grabRect;
    float rightW = 0, bottomH = 0; // sizes measured last frame
    float savedAlpha = 1; bool inContent = false;
    float fitW = 0, fitH = 0; bool fitting = false; // a form in it: the size it should have, and it is on its way there
    Rect bar; int barFrame = -10; // the floating tab bar, it covers the page
    bool bare = false; // liquid glass without a sheet of its own: its sidebar and cards are the glass
    size_t clipDepth = 0, layDepth = 0, idDepth = 0;
};

struct Scroll {
    float pos = 0, target = 0, content = 0, view = 0;
    bool stick = true, dragging = false;
    float grab = 0, speed = 0, over = 0; // over: pulled past an end
};
struct ScrollFrame { u64 id; Rect view; float y0, pad; bool stick; };

struct Popup {
    u64 id = 0;
    Rect r;
    bool modal = false;
    int opened = 0, frame = 0;
    bool menu = false, sub = false, outside = false, ready = false;
    float t = 0, s = .9f, sv = 0, px = 0, py = 0; // fade, size and its speed, the point it grows from
    DrawList dl;
};
struct Layer { u64 layer; DrawList* dl; int popups; float alpha; bool inPopup; size_t clips, layouts, ids; bool outside; float cz = 1; bool block = false, plain = false; size_t disabled = 0; };

// What just closed keeps its last picture while it fades out.
struct Ghost { DrawList dl; Rect r; float t, x, y; };
// One change of the look that is taken back later.
struct Style { int slot; bool metric; Col c; float m; };

struct Toast { int level; std::string title, text; float left, total, t; };

struct Key { int key, mods; };

struct Card {
    size_t inst, cmds;
    Rect r;
    int items; bool match, panel, dim;
    float alpha;
    u64 id;
    Radii corners;
    int glass = 0; // 1 = below each other, 2 = in one line
    bool pane = false; // a card that is a sheet of glass itself
};

struct TextState {
    u64 id = 0;
    int cur = 0, sel = 0;
    float sx = 0, sy = 0, blink = 0, wantX = -1;
    struct Snap { std::string s; int cur; };
    std::vector<Snap> undo, redo;
    int typing = 0; // 1 inserting, 2 deleting: runs of the same kind undo together
    bool reveal = false, eatsTab = false, dragging = false;
};

struct Table {
    int sort = -1; bool desc = false;
    std::vector<float> weight;   // share of the width of each column
    std::vector<int> order;      // columns from left to right
    std::vector<char> hidden, live; // live: cells with controls inside
    int drag = -1; bool moved = false;
};

struct Item { u64 id = 0; Rect r; bool hover = false, right = false; float ctl = 0; bool gear = false; float radius = -1; };

struct Hit { bool hover = false, held = false, click = false, focus = false; };

struct DockNode {
    std::unique_ptr<DockNode> a, b; // both or neither
    bool vertical = false, center = false, shown = false;
    float ratio = .5f;
    int side = 0; // where the panels that made this group asked to go
    std::vector<std::string> tabs;
    std::string active;
    Rect r;
    std::vector<Rect> slots; // tab positions in this frame
};
struct DockFloat { std::unique_ptr<DockNode> node; Rect r; u64 id = 0; bool outside = false; };
struct DockPanel { std::string icon; int frame = -1; bool closable = false; };
struct Dock {
    u64 id = 0, owner = 0;
    Rect r;
    int frame = -1, last = -1;
    std::unique_ptr<DockNode> root;
    std::vector<std::unique_ptr<DockFloat>> floats;
    std::unordered_map<std::string, DockPanel> panels;
    std::string label, drag, previous, saved;
    std::vector<std::string> closing;
    float grabX = 0, grabY = 0;
    Rect show; // where a dragged panel would land
    bool dirty = false;
    bool outside = false; // the dock itself is in a separate window
};
struct DockRun { Dock* dock; bool open, floating; Layer saved; };

struct Tween {
    float from = 0, to = 0, v = 0, start = 0;
    u32 c0 = 0, c1 = 0, cv = 0;
    int used = -1;
    bool fresh = false, gap = false;
};
// Something that left the app window. Coordinates are those of the app, so (0, 0) is the app's top left corner.
struct Surface { u32 id; int kind; Rect r; int pw, ph; DrawList dl; std::string title; };

struct Turn { float dx = 0, dy = 0, sx = 1, sy = 1, angle = 0, alpha = 1; }; // angle: degrees, clockwise
struct Group { DrawList* dl; size_t from; float x, y, s, a; int motion; float t; Rect clip; bool turns = false; Turn turn; float px = .5f, py = .5f; Rect box; };
struct Burst { int kind; float x, y, start; int seed; };

// What can be open, see core.cpp. A function that begins something declares an Opening first: it sees by itself whether that worked.
enum class Sc : unsigned char { Window, Sidebar, Header, Content, Columns, Row, Card, Glass, Scroll, List, Split, Popup, Palette, Dock, DockPanel, Tree, Table, Cell, Chart, Canvas, Nodes, Node, Timeline, Group, Id, Fold };
struct Opening { Sc kind; const bool* flag; size_t depth; bool was; Opening(Sc k, const bool* flag = nullptr); ~Opening(); };
bool close_scope(Sc k);
bool within(Sc k);
void close_loose(); // what was left open outside of windows; names and groups can go around windows

// What all surfaces have in common: the letters that are drawn already, and what the program has added.
struct Shared {
    Atlas atlas;
    std::vector<std::pair<std::string, Theme>> themes; // added by the program
    std::vector<std::string> customFx;
    signed char packs[16] = {}; // of backgrounds.h: 0 not made yet, 1 ready, -1 the graphics card refused it
};
constexpr u64 ID_SEED = 14695981039346656037ull;
enum { FOLLOW_THEME = 1, FOLLOW_MOTION = 2, FOLLOW_GLOW = 4 };

struct Ctx {
    explicit Ctx(Shared& s) : atlas(s.atlas), themes(s.themes), customFx(s.customFx), packs(s.packs) {}
    int surface = 0;    // see mg_surface
    unsigned follow = 0; // what it takes from surface 0 as long as it has nothing of its own
    u64 seed = ID_SEED;  // so that equal names on two surfaces are two things
    std::vector<Sc> scopes;
    int refused = 0; // windows that were begun inside of a window
    // frame
    int frame = 0;
    float time = 0, dt = 0, fps = 0;
    float w = 0, h = 0, scale = 1, zoom = 1;
    int fbw = 0, fbh = 0;
    const Renderer* rd = nullptr;
    bool animOn = true, animating = false, effects = false, inFrame = false;
    bool entered = false; // Enter was pressed in a text box of one line
    int idleFrames = 0;
    // input
    float mx = -1e6f, my = -1e6f, pmx = 0, pmy = 0, wheel = 0, wheelX = 0;
    bool down[5] = {}, pressed[5] = {}, released[5] = {}, dbl = false;
    struct MouseEvent { int button; bool down; float x, y; }; // button -1: moved
    std::vector<MouseEvent> late; // happened too fast for one frame, so later frames get them
    float lastClick = -10, lastClickX = 0, lastClickY = 0;
    int mods = 0;
    std::vector<Key> keys;
    std::string chars;
    bool keyCapture = false; // a keybind control is listening
    u64 capId = 0; int capFrame = 0;
    char hexBuf[16] = {};
    int cursor = 0;          // 0 arrow, 1 text, 2 hand, 3 ew, 4 ns, 5 nwse
    struct Feel { float music = 0, hit = 0, pushX = 0, pushY = 0, x = 0, y = 0, vx = 0, vy = 0; bool placed = false, forced = false; } feel; // for backgrounds that react, see mg_input_window
    struct Masked { DrawList* dl; size_t from, depth; float y; int shape; float round; int sides; float amount; int frame; };
    std::vector<Masked> masks; // open mg_mask_begin
    // identity
    struct IdSave { size_t len; u64 h; };
    std::vector<IdSave> ids;
    u64 idHash = ID_SEED;
    std::string lastLabel; int lastDup = 0; // a copy of the label: bindings pass temporary strings
    std::unordered_map<u64, State> states;
    std::unordered_map<u64, Scroll> scrolls;
    std::unordered_map<u64, Table> tables;
    std::string curPath;
    // interaction
    u64 active = 0, focus = 0, layer = 0, hoverLayer = 0, wheelLayer = 0;
    int activeFrame = 0;
    bool focusVisible = false, focusJump = false, pressClaimed = false;
    struct Foc { u64 id; Rect r; };
    std::vector<Foc> focusOrder;
    Rect jump; bool hasJump = false;
    bool navFocus = false, navJump = false; // the focus came from the keyboard or a gamepad
    unsigned pad = 0; float padHeld = 0;
    Item last;
    // structure
    std::vector<std::unique_ptr<Window>> windows; // back to front
    Window* win = nullptr;
    bool hasNextPos = false; float nextX = 0, nextY = 0, nextAlpha = 1;
    std::vector<Layout> lay;
    std::vector<Rect> clips;
    std::vector<ColumnSet> columns;
    std::vector<Card> cards;
    std::vector<ScrollFrame> scrollStack;
    std::vector<std::unique_ptr<Popup>> popups, closedPopups; // closed ones stay until the frame ends: one of them may be the one being drawn
    std::vector<Layer> layers;
    int popLevel = 0;
    std::vector<int> disabled;
    std::vector<Toast> toasts;
    float alpha = 1;
    // sidebar
    int sideStyle = 0; Rect side; float sideBottomY = 0; bool sideBottom = false;
    float headerX = 0; bool headerRight = false;
    bool onBar = false; // the tab bar itself is being drawn
    char iconFind[48] = {};
    bool iconFresh = false;
    // splits
    struct Split { u64 id; bool vertical; Rect r; float ratio; int part; };
    std::vector<Split> splits;
    // docking
    std::unordered_map<u64, std::unique_ptr<Dock>> dockspaces;
    std::vector<DockRun> docks;
    std::vector<std::pair<float, float>> lists; // end position, item height
    // separate windows
    bool outOn = false;     // the host can show them
    bool outside = false;   // what is being built now is in one
    bool outInit = false; float outX = 0, outY = 0;
    std::vector<Rect> areas; // the monitors
    std::vector<Surface> surfaces;
    u32 mouseSurface = 0;    // the one under the mouse, 0 = the app window
    Rect tipR, tagR;
    // drag and drop
    bool dragOn = false; u64 dragFrom = 0; std::string dragType, dragLabel; int dragPayload = 0;
    // table
    struct TableRun { u64 id = 0; int cols = 0, cell = 0; Rect row; std::vector<float> x, w; int rows = 0; bool visible = false, scroll = false, selected = false, inCell = false, plain = false; float height = 31; };
    TableRun table;
    std::vector<TableRun> tablesAround;
    u64 selectList = 0; // the last list clicked with mg_multi_select
    int logRows = 0;
    int treeDepth = 0;
    // text
    TextState edit;
    char numBuf[64] = {}; u64 numId = 0; bool numStart = false;
    std::string desc, filter, tooltip;
    float tipTimer = 0; u64 tipId = 0; bool tipSeen = false;
    // persistence
    std::unordered_map<u64, Saved> saved;
    std::unordered_map<std::string, Value> pending;
    std::vector<Undo> undo, redo;
    int gesture = 0, session = 0;
    bool plain = false; // controls made now are not saved or undone
    // zoomed canvas: everything inside is measured in canvas units
    float cz = 1, scale0 = 1, mx0 = 0, my0 = 0, lcx0 = 0, lcy0 = 0;
    bool block = false; // something else is under the mouse
    // inspector
    bool inspect = false; u64 inspId = 0, inspShown = 0; Rect inspR; std::string inspPath, inspPathShown;
    // draw
    DrawList back, over, out;
    DrawList every, tip, tag; // shown on all windows; a tooltip or drag label outside the app
    DrawList* dl = nullptr;
    Atlas& atlas;
    Theme th, thTo;
    int themeIndex = 0;
    Look look;
    std::vector<std::pair<std::string, Theme>>& themes;
    std::vector<Style> styles;
    Radii corners;           // for the next shape or control
    const Radii* shape = nullptr; // what is drawn now has these radii
    std::vector<Ghost> ghosts;
    // motion and glow
    std::unordered_map<u64, Tween> tweens;
    std::vector<Group> groups;
    std::vector<Burst> bursts;
    std::vector<std::string>& customFx;
    signed char (&packs)[16];
    float bloom = 0, bloomRadius = .6f;
    float align = 0;      // where paragraphs begin: 0 left, .5 in the middle, 1 right
    float emit = -1;      // how much the next primitives glow; below 0 = accent colors glow by themselves
    bool emitted = false; // something glows this frame
    int pageMotion = -1; float pageSeconds = 0, pageStagger = 0;
    mg_clipboard_get_fn clipGet = nullptr;
    mg_clipboard_set_fn clipSet = nullptr;
    std::string clip;
    std::string shot;
    int drawCalls = 0, prims = 0;
    // app window actions requested by the UI
    bool rounded = false;    // the app window is borderless with rounded corners
    bool borderless = false;
    bool page = false;       // part of a web page: nothing to minimize or close
    int cue = -1, lastCue = -1; // what the user did in this frame, for sounds
    int wantOsEdge = 0;
    bool wantOsMove = false, wantMinimize = false, wantClose = false;
};
extern Ctx* g;
extern std::string g_error;

inline Col T(int slot) { return g->th.c[slot]; }
inline float M(int slot) { return g->th.m[slot]; }

// ---- draw.cpp ---------------------------------------------------------------

bool fonts_init();
void fonts_shutdown();
bool font_replace(const char* regular, const char* bold);
bool font_add_fallback(const char* path);
void atlas_frame();

Inst* push(Kind k, const Rect& r, Col c0);
void rect(const Rect& r, float radius, Col c, int corners = C_ALL);
void gradient(const Rect& r, float radius, Col a, Col b, bool vertical, int corners = C_ALL);
void border(const Rect& r, float radius, float t, Col c, int corners = C_ALL);
void panel(const Rect& r, float radius, Col fill, Col edge, int corners = C_ALL);
void shadow(const Rect& r, float radius, float blur, Col c, bool hollow = false);
void line(float x1, float y1, float x2, float y2, float t, Col c);
void circle(float x, float y, float rad, Col c);
// Ellipse, Heart and Cross, or the number of points: 3 to 24. inner: 1 = a plain polygon, less = a star, a ring or the width of a cross.
enum { FIG_ELLIPSE = 0, FIG_HEART = 1, FIG_CROSS = 2 };
void figure(const Rect& r, int points, float inner, Col a, Col b, float angle, float round, float line, Col edge, float soft = 0);
void arc(float x, float y, float rad, float t, float a0, float a1, Col c0, Col c1);
void blur_behind();
void blur_rect(const Rect& r, float radius, Col tint, int corners = C_ALL);
// blur: part of the frosting of the theme. press: how strongly it lights up under the mouse.
struct Pane { float amount = 1, blur = 1, press = 0; };
void glass(const Rect& r, float radius, Col tint, Pane how = {}, const Rect* with = nullptr, float blend = 0);
Inst glass_inst(const Rect& r, float radius, Col tint, Pane how = {});
void backdrop(const Rect& r); // glass on r needs what is drawn so far
void rim(const Rect& r, float radius, float strength);
bool on_wallpaper(); // directly on the background of a window that has no sheet of glass itself
void mask(const Rect& r, float radius); // cuts away everything outside
bool glass_look(const char* name, Theme& t); // 0 = no such look
void mask_from(size_t from, const Rect& r, int shape, float round, int sides, float amount); // the same for what was drawn since then, in the shape of an mg_mask
struct Shape { const Radii* old; Shape(const Radii& r) : old(g->shape) { if (r.on) g->shape = &r; } ~Shape() { g->shape = old; } };
Radii take_corners();
void icon(const char* name, float cx, float cy, float size, Col c);
// Text is placed by its vertical center. Returns the advance.
float text(float x, float cy, float size, int bold, Col c, const char* s, const char* e = nullptr);
float text_fit(float x, float cy, float maxw, float size, int bold, Col c, const char* s, const char* e = nullptr);
void text_center(const Rect& r, float size, int bold, Col c, const char* s, const char* e = nullptr);
float text_w(const char* s, const char* e, float size, int bold);
std::vector<std::pair<const char*, const char*>> wrap(const char* s, float width, float size, int bold);
int utf8(const char*& p, const char* e);
void clip_push(const Rect& r);
void clip_pop();
void effect(const char* name, const Rect& r, float radius, float opacity);
bool has_icon(const char* name);
u32 pack_color(Col c); // with the current fade applied

// ---- motion.cpp -------------------------------------------------------------

float ease(int easing, float t);
void transform(DrawList& d, size_t from, float px, float py, float dx, float dy, float scale, float alpha, const Rect& outer);
void transform(DrawList& d, size_t from, float px, float py, const Turn& t, const Rect& outer); // turns and stretches too
void motion(DrawList& d, size_t from, int kind, float t, const Rect& outer);
void draw_bursts();

// ---- core.cpp ---------------------------------------------------------------

u64 hash(u64 seed, const char* s, const char* e = nullptr);
u64 hash_id(const char* label);   // no bookkeeping
u64 widget_id(const char* label); // unique within the frame
const char* label_end(const char* label);
State& st(u64 id);
float anim(u64 id, int slot, float target, float speed = 16.f);
float glide(u64 id, int slot, float target, float speed = 26.f); // for parts that move: may swing past the target, slots 0 to 2
bool swing(float& v, float& speed, float target, float rate, float bounce, float eps); // one step, false when it has arrived
float motion_dt();
void fade_out(const DrawList& d, const Rect& r, float x, float y);
bool mouse_in(const Rect& r);
void id_push(const char* s);
void id_pop();
size_t placeholder();
void fill_panel(size_t at, const Rect& r, float radius, Col fill, Col edge);
Hit hit(u64 id, const Rect& r, bool focusable = true, int button = 0);
void view_zoom(float z); // units inside a canvas; 1 = normal
void close_menus();
bool take_key(int key, int mods = 0, bool anyMods = false);
void focus_ring(const Hit& h, const Rect& r, float radius);
void popups_cut(size_t keep); // closes the others
void popups_drop(size_t keep); // the same without a sound or a last picture
inline void cue(int event) { g->cue = std::max(g->cue, event); }
Layout& top();
Rect alloc(float w, float h);
void lay_push(Flow f, const Rect& r, float gap);
void lay_pop();
void scroll_begin(u64 id, const Rect& view, float pad, float gap, bool stick);
void scroll_end();
void popup_open(u64 id, bool modal);
bool popup_is_open(u64 id);
bool popup_begin(u64 id, const Rect& anchor, float width, float maxH, bool side = false);
void popup_end();
Rect app_rect();
bool inside_app(const Rect& r);             // completely
bool leaves_app(const Rect& r);             // it may, and it does
Rect screen_at(float x, float y);           // the monitor there, or the nearest one
void keep_reachable(Rect& r);
void dock_close(Dock& d, DockFloat& f);
void bring_inside(Rect& r);
bool glows(const DrawList& d);
void drag_tag(const char* s, const char* e); // the label that follows the mouse
void outside_rescale(float k);               // the app moved to a monitor with another scale
void surface_moved(u32 id, const Rect& r);  // the system moved the window

inline Rect everywhere() { return {-FAR_AWAY, -FAR_AWAY, 2 * FAR_AWAY, 2 * FAR_AWAY}; }
bool persist(u64 id, char type, int n, float* f, std::string* s);
bool filtered(const char* label);
bool disabled();
std::string fmt_float(const char* f, float v);
std::string fmt_int(const char* f, int v);
const char* clipboard_get();
void clipboard_set(const std::string& s);
void frame_begin(float w, float h, float scale, float dt);
void frame_end();
bool create(mg_gl_loader loader, bool headless);
void destroy();
void append_list(DrawList& out, const DrawList& d);

// ---- data.cpp, graph.cpp, extra.cpp -------------------------------------------

void charts_clear();
void views_clear();
void views_frame();
void extra_clear();

// ---- dock.cpp ----------------------------------------------------------------

void dock_recover();

// ---- sound.cpp ---------------------------------------------------------------

void sound_quiet(bool on); // never open the system's output: tests and hidden windows
void sound_frame();
void spectrum_of(const float* samples, float* bands, int count); // of 1024 samples
void sound_close();
void sound_ui_set(float volume);
float sound_ui(); // volume of the sounds of controls

// ---- widgets.cpp -------------------------------------------------------------

struct Row { u64 id; Rect r; float cy; std::string desc; };
inline float fsz() { return M(MG_METRIC_FONT_SIZE); }
inline float rh(float h) { return std::max(16.f, h + M(MG_METRIC_ROW_HEIGHT) - 30); } // heights are made for rows of 30
inline float size_or(int slot, float automatic) { return M(slot) < 0 ? automatic : M(slot); }
inline float button_radius() { return size_or(MG_METRIC_BUTTON_RADIUS, M(MG_METRIC_FIELD_RADIUS)); }
void switch_knob(u64 id, const Rect& track, bool on, bool held, Col c);
inline bool liquid() { return M(MG_METRIC_LIQUID) > .5f; }
void face(const std::string& name, float cx, float cy, float size, int state, const Col* own = nullptr); // the round picture of a person
inline bool light_theme() { return T(MG_COL_TEXT).r + T(MG_COL_TEXT).g + T(MG_COL_TEXT).b < 1.5f; }
inline float knob_width(float size) { return liquid() ? size * 1.55f : size; } // glass themes have wide knobs
Rect switch_rect(float right, float cy); // the switch that ends at right
void switch_track(const Rect& sw, float on, float hover);
Col level_col(int level);
bool row(const char* label, float h, Row& o, float maxText = 0); // false when the filter hides it
void set_last(u64 id, const Rect& r, bool hover, float ctl = 0);
void field(const Rect& r, float hover, float on);
bool value_text(u64 id, const Rect& r, const std::string& shown, float cur, float* out);
bool option(const char* label, bool on, bool multi, int i);
float pill_w(const char* s);
void pill(float x, float cy, const char* s, int level);
void bounds(const float* v, int n, float& lo, float& hi);

// ---- text.cpp -----------------------------------------------------------------

// Edits buf in place inside r. Returns true when the text changed.
bool edit_line(u64 id, const Rect& r, char* buf, int cap, const char* hint, unsigned flags, bool center, bool* done);
bool edit_area(u64 id, const Rect& r, char* buf, int cap, unsigned flags);
void code_text(float x, float cy, float size, const char* s, const char* e); // one colored line

} // namespace mg
