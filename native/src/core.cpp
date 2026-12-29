// Frame lifecycle, input, identity, layout, scrolling, popups, persistence.
#include "internal.h"
#include "collab.h"
#include "shader.h"

namespace mg {

Ctx* g = nullptr;
std::string g_error;

static constexpr u64 POPUP_LAYER = 1000000;

// ---- identity -----------------------------------------------------------------

u64 hash(u64 h, const char* s, const char* e) {
    for (; e ? s < e : *s != 0; s++) h = (h ^ (u8)*s) * 1099511628211ull;
    return h ? h : 1;
}
u64 hash_id(const char* label) { return hash(g->idHash, label ? label : ""); }

State& st(u64 id) {
    State& s = g->states[id];
    s.used = g->frame;
    return s;
}
// Two controls with the same label in the same place get distinct ids by order,
// so duplicates never fight over state.
u64 widget_id(const char* label) {
    if (!label) label = "";
    u64 h = hash_id(label);
    State& s = st(h);
    g->lastLabel = label ? label : "";
    g->lastDup = 0;
    if (s.frame != g->frame) { s.frame = g->frame; s.dup = 0; return h; }
    g->lastDup = ++s.dup;
    char b[16];
    snprintf(b, sizeof b, "#%d", s.dup);
    h = hash(h, b);
    st(h).frame = g->frame;
    return h;
}
const char* label_end(const char* s) {
    if (!s) return s;
    const char* p = strstr(s, "##");
    return p ? p : s + strlen(s);
}
void id_push(const char* s) {
    if (!s) s = "";
    g->ids.push_back({g->curPath.size(), g->idHash});
    g->curPath += s;
    g->curPath += '/';
    g->idHash = hash(hash(g->idHash, s), "/");
}
void id_pop() {
    if (g->ids.empty()) return;
    g->curPath.resize(g->ids.back().len);
    g->idHash = g->ids.back().h;
    g->ids.pop_back();
}

float anim(u64 id, int slot, float target, float speed) {
    State& s = st(id);
    float& v = s.a[slot];
    if (!(s.set >> slot & 1) || !g->animOn) { s.set |= 1u << slot; v = target; return v; }
    if (v == target) return v;
    v += (target - v) * (1 - expf(-speed * motion_dt()));
    if (fabsf(target - v) < .002f * std::max(1.f, fabsf(target))) v = target;
    else g->animating = true;
    return v;
}

float motion_dt() { return g->dt * M(MG_METRIC_MOTION_SPEED); }
bool swing(float& v, float& speed, float target, float rate, float bounce, float eps) {
    if (!g->animOn || !std::isfinite(v)) { v = target; speed = 0; return false; }
    if (v == target && speed == 0) return false;
    const float damp = 2 * rate * (1 - .6f * clampf(bounce, 0, 1));
    for (float left = std::min(motion_dt(), .25f); left > 0; left -= 1.f / 240) {
        const float h = std::min(left, 1.f / 240);
        speed += ((target - v) * rate * rate - speed * damp) * h;
        v += speed * h;
    }
    if (fabsf(target - v) < eps && fabsf(speed) < eps * rate) { v = target; speed = 0; return false; }
    g->animating = true;
    return true;
}
float glide(u64 id, int slot, float target, float speed) {
    State& s = st(id);
    if (!(s.set >> slot & 1)) { s.set |= 1u << slot; s.a[slot] = target; s.v[slot] = 0; }
    swing(s.a[slot], s.v[slot], target, speed, M(MG_METRIC_BOUNCE), .002f * std::max(1.f, fabsf(target)));
    return s.a[slot];
}
void fade_out(const DrawList& d, const Rect& r, float x, float y) {
    if (!g->animOn || d.v.empty() || g->ghosts.size() > 8) return;
    g->ghosts.push_back({d, r, 1, x, y});
}

// ---- interaction -----------------------------------------------------------------

bool disabled() { return !g->disabled.empty() && g->disabled.back(); }
bool mouse_in(const Rect& r) {
    if (g->win && !g->onBar && g->layer == g->win->id && g->win->barFrame >= g->frame - 1 && g->win->bar.has(g->mx, g->my)) return false;
    return !g->block && g->layer == g->hoverLayer && r.has(g->mx, g->my) && g->clips.back().has(g->mx, g->my);
}

static u64 top_layer() { return g->popups.empty() ? 0 : POPUP_LAYER + g->popups.size() - 1; }

void view_zoom(float z) {
    Ctx& c = *g;
    c.cz = z;
    c.scale = c.scale0 * z;
    c.mx = c.mx0 / z; c.my = c.my0 / z;
    c.lastClickX = c.lcx0 / z; c.lastClickY = c.lcy0 / z;
}
static void navigate(int key) {
    Ctx& c = *g;
    const Ctx::Foc* at = nullptr;
    for (auto& f : c.focusOrder) if (f.id == c.focus) at = &f;
    if (!at) { if (!c.focusOrder.empty()) { c.focus = c.focusOrder[0].id; c.focusVisible = c.navFocus = c.navJump = true; } return; }
    bool side = key == 262 || key == 263, fwd = key == 262 || key == 264;
    const Rect& a = at->r;
    float best = 1e30f;
    u64 to = 0;
    for (auto& f : c.focusOrder) {
        const Rect& r = f.r;
        float along = side ? r.cx() - a.cx() : r.cy() - a.cy();
        if (f.id == c.focus || (fwd ? along : -along) < 3) continue;
        float gap = std::max(0.f, side ? (fwd ? r.x - a.r() : a.x - r.r()) : (fwd ? r.y - a.b() : a.y - r.b()));
        float off = std::max(0.f, side ? std::max(r.y - a.b(), a.y - r.b()) : std::max(r.x - a.r(), a.x - r.r()));
        if (side && off > 0) continue; // left and right stay on the same line
        float score = gap + off * 3 + fabsf(along) * .1f + (side ? fabsf(r.cy() - a.cy()) : fabsf(r.x - a.x)) * .05f;
        if (score < best) { best = score; to = f.id; }
    }
    if (to) { c.focus = to; c.focusVisible = c.navFocus = c.navJump = true; c.idleFrames = 0; c.animating = true; }
}

bool take_key(int key, int mods, bool any) {
    if (g->keyCapture) return false;
    for (size_t i = 0; i < g->keys.size(); i++)
        if (g->keys[i].key == key && (any || g->keys[i].mods == mods)) { g->keys.erase(g->keys.begin() + (long)i); return true; }
    return false;
}

// A tap can begin and end between two frames, and a mouse can be far away before the frame that shows the click. What does
// not fit into one frame waits for the next, so that every control sees the press, the release and the way in between.
static bool must_wait(const Ctx::MouseEvent& e) {
    if (e.button >= 0) return e.down ? g->released[e.button] : g->pressed[e.button];
    if (e.x / g->zoom == g->mx && e.y / g->zoom == g->my) return false;
    for (int i = 0; i < 5; i++) if (g->pressed[i] || g->released[i]) return true;
    return false;
}
static void take_event(const Ctx::MouseEvent& e) {
    if (e.button < 0) { g->mx = e.x / g->zoom; g->my = e.y / g->zoom; return; }
    if (e.down) g->pressed[e.button] = true; else if (g->down[e.button]) g->released[e.button] = true;
    g->down[e.button] = e.down;
}
static void mouse_event(const Ctx::MouseEvent& e) {
    g->idleFrames = 0;
    if (g->late.empty() && !must_wait(e)) take_event(e);
    else if (e.button < 0 && !g->late.empty() && g->late.back().button < 0) g->late.back() = e;
    else if (g->late.size() < 64 || !e.down) g->late.push_back(e);
}
static void late_events() {
    size_t n = 0;
    while (n < g->late.size() && !must_wait(g->late[n])) take_event(g->late[n++]);
    if (n) { g->late.erase(g->late.begin(), g->late.begin() + (long)n); g->idleFrames = 0; }
}

// What is open. Everything that begins is noted here, so that a forgotten end closes itself, and an end without a beginning is
// ignored, wherever the program goes wrong. Windows and popups are borders: nothing inside closes something outside.
Opening::Opening(Sc k, const bool* f) : kind(k), flag(f), depth(g ? g->lay.size() + g->ids.size() + g->groups.size() : 0), was(f && *f) {}
Opening::~Opening() { if (g && (flag ? *flag && !was : g->lay.size() + g->ids.size() + g->groups.size() > depth)) g->scopes.push_back(kind); }
static void shut_last() {
    const size_t n = g->scopes.size();
    int a, b;
    switch (g->scopes.back()) {
        case Sc::Window: g->refused = 0; mg_window_end(); break;
        case Sc::Sidebar: mg_sidebar_end(); break;
        case Sc::Header: mg_header_end(); break;
        case Sc::Content: mg_content_end(); break;
        case Sc::Columns: mg_columns_end(); break;
        case Sc::Row: mg_row_end(); break;
        case Sc::Card: mg_card_end(); break;
        case Sc::Glass: mg_glass_end(); break;
        case Sc::Scroll: mg_scroll_end(); break;
        case Sc::List: mg_list_end(); break;
        case Sc::Split: mg_split_end(); break;
        case Sc::Popup: mg_popup_end(); break;
        case Sc::Palette: mg_palette_end(); break;
        case Sc::Dock: mg_dock_end(); break;
        case Sc::DockPanel: mg_dock_panel_end(); break;
        case Sc::Tree: mg_tree_end(); break;
        case Sc::Fold: mg_fold_end(); break;
        case Sc::Table: mg_table_end(); break;
        case Sc::Cell: mg_table_cell_end(); break;
        case Sc::Chart: mg_chart_end(); break;
        case Sc::Canvas: mg_canvas_end(); break;
        case Sc::Nodes: mg_nodes_end(&a, &b); break;
        case Sc::Node: mg_node_end(); break;
        case Sc::Timeline: mg_timeline_end(); break;
        case Sc::Group: mg_group_end(); break;
        case Sc::Id: id_pop(); break;
    }
    if (g->scopes.size() >= n) g->scopes.resize(n - 1);
}
static bool border_scope(Sc k) { return k == Sc::Window || k == Sc::Popup || k == Sc::Palette; }
// Closes everything inside the last scope of this kind, and marks that one as closed.
bool close_scope(Sc k) {
    if (!g) return false;
    size_t i = g->scopes.size();
    while (i > 0 && g->scopes[i - 1] != k) if (border_scope(g->scopes[--i]) && k != Sc::Window) return false;
    if (!i) return false;
    while (g->scopes.size() > i) shut_last();
    g->scopes.pop_back();
    return true;
}
// Closes what was forgotten inside the last scope of this kind. Names and groups can go around several parts of one scope.
bool within(Sc k) {
    if (!g) return false;
    size_t i = g->scopes.size(), keep = 0;
    while (i > 0 && g->scopes[i - 1] != k) {
        const Sc s = g->scopes[--i];
        if (border_scope(s)) return false;
        if (!keep && s != Sc::Id && s != Sc::Group) keep = i + 1;
    }
    if (!i) return false;
    if (keep) while (g->scopes.size() > i) shut_last();
    return true;
}

void close_loose() {
    size_t i = 0;
    while (i < g->scopes.size() && (g->scopes[i] == Sc::Id || g->scopes[i] == Sc::Group)) i++;
    while (g->scopes.size() > i) shut_last();
}

Hit hit(u64 id, const Rect& r, bool focusable, int button) {
    Hit h;
    if (disabled()) return h;
    bool in = mouse_in(r);
    if (focusable && (g->popups.empty() || g->layer == top_layer())) g->focusOrder.push_back({id, {r.x * g->cz, r.y * g->cz, r.w * g->cz, r.h * g->cz}});
    h.hover = in && (g->active == 0 || g->active == id);
    if (g->inspect && in) {
        g->inspId = id; g->inspR = {r.x * g->cz, r.y * g->cz, r.w * g->cz, r.h * g->cz};
        g->inspPath = g->curPath + g->lastLabel;
    }
    if (in && g->active == 0 && g->pressed[button]) {
        g->active = id;
        g->pressClaimed = true;
        g->focusVisible = g->navFocus = false;
        g->focus = focusable ? id : 0;
    }
    if (g->active == id) {
        g->activeFrame = g->frame;
        h.held = g->down[button];
        if (!g->down[button]) { h.click = in; g->active = 0; }
    }
    if (g->focus == id) {
        h.focus = g->focusVisible;
        if (g->focusJump) { g->jump = r; g->hasJump = true; g->focusJump = false; }
        if (h.focus && (take_key(32) || take_key(257))) h.click = true;
    }
    if (h.hover) {
        g->cursor = 2;
        State& s = st(id);
        if (focusable && s.over < g->frame - 1) cue(MG_SOUND_HOVER);
        s.over = g->frame;
    }
    if (h.click && focusable) cue(MG_SOUND_CLICK);
    return h;
}
void focus_ring(const Hit& h, const Rect& r, float radius) {
    if (h.focus) border(r.inset(-2.5f), radius + 2.5f, 1.5f, fade(T(MG_COL_ACCENT2), .9f));
}

// ---- layout ----------------------------------------------------------------------

Layout& top() { return g->lay.back(); }
void lay_push(Flow f, const Rect& r, float gap) {
    Layout l;
    l.flow = f; l.x = l.x0 = r.x; l.y = l.y0 = r.y; l.w = r.w; l.h = r.h; l.gap = gap; l.bottom = r.b();
    g->lay.push_back(l);
}
void lay_pop() { if (g->lay.size() > 1) g->lay.pop_back(); }

Rect alloc(float w, float h) {
    w = std::isfinite(w) ? clampf(w, -1e5f, 1e5f) : 0;
    h = std::isfinite(h) ? clampf(h, -1e5f, 1e5f) : 0;
    Layout& l = top();
    Rect r;
    switch (l.flow) {
    case Flow::V:
        r = {l.x, l.y, w > 0 ? std::min(w, l.w) : l.w, h};
        l.y += h + l.gap;
        break;
    case Flow::H:
        if (w <= 0) w = 120;
        r = {l.x, l.y + (l.h - h) * .5f, w, h};
        l.x += w + l.gap;
        break;
    case Flow::Cell:
        r = {l.x, l.y + (l.h - h) * .5f, w > 0 ? std::min(w, l.w) : l.w, h};
        break;
    case Flow::Cells: {
        float cw = (l.w - l.gap * (l.cols - 1)) / l.cols;
        r = {l.x0 + l.col * (cw + l.gap), l.y, w > 0 ? std::min(w, cw) : cw, h};
        l.rowMax = std::max(l.rowMax, h);
        if (++l.col >= l.cols) { l.col = 0; l.y += l.rowMax + l.gap; l.rowMax = 0; }
        break;
    }
    }
    return r;
}

size_t placeholder() {
    DrawList& d = *g->dl;
    if (d.cmds.empty()) d.cmds.push_back({(int)d.v.size(), 0, false});
    d.v.emplace_back();
    memset(&d.v.back(), 0, sizeof(Inst));
    return d.v.size() - 1;
}
void fill_panel(size_t at, const Rect& r, float radius, Col fill, Col edge) {
    auto& v = g->dl->v;
    size_t n = v.size();
    panel(r, radius, fill, edge);
    if (v.size() > n) { v[at] = v.back(); v.pop_back(); }
}

// ---- scrolling --------------------------------------------------------------------

void scroll_begin(u64 id, const Rect& view, float pad, float gap, bool stick) {
    Scroll& s = g->scrolls[id];
    float mx = std::max(0.f, s.content - view.h);
    if (stick && s.stick) s.target = mx;
    s.target = clampf(s.target, 0, mx);
    if (!g->animOn || s.dragging) s.pos = s.target;
    else swing(s.pos, s.speed, s.target, 24, 0, .3f);
    if (s.pos < 0 || s.pos > mx) { s.pos = clampf(s.pos, 0, mx); s.speed = 0; }
    float none = 0;
    if (s.over != 0) { if (!g->animOn) s.over = 0; swing(s.over, none, 0, 18, 0, .3f); if (s.over != 0) s.over *= expf(-10 * motion_dt()); }
    clip_push(view);
    float y0 = view.y + pad - floorf((s.pos + s.over) * g->scale + .5f) / g->scale;
    lay_push(Flow::V, {view.x + pad, y0, std::max(1.f, view.w - 2 * pad), view.h - 2 * pad}, gap);
    g->scrollStack.push_back({id, view, y0, pad, stick});
}
void scroll_end() {
    if (g->scrollStack.empty()) return;
    ScrollFrame f = g->scrollStack.back();
    g->scrollStack.pop_back();
    Layout l = top();
    lay_pop();
    Scroll& s = g->scrolls[f.id];
    s.content = std::max(0.f, l.y - l.gap - f.y0) + 2 * f.pad;
    s.view = f.view.h;
    float mx = std::max(0.f, s.content - s.view);
    if (mx > .5f) {
        bool over = mouse_in(f.view);
        if (over && g->wheel != 0) {
            float t = clampf(s.target - g->wheel * 64, 0, mx);
            if (t != s.target) { s.target = t; g->wheel = 0; g->animating = true; }
            else if (g->scrollStack.empty() && g->animOn && !f.stick) { s.over = clampf(s.over - g->wheel * 14, -44, 44); g->wheel = 0; g->animating = true; } // the end gives a little
            s.stick = f.stick && s.target >= mx - 2;
        }
        if (g->hasJump && g->jump.y >= f.y0 - 1) {
            if (g->jump.y < f.view.y + 8) s.target = clampf(s.target - (f.view.y + 8 - g->jump.y), 0, mx);
            else if (g->jump.b() > f.view.b() - 8) s.target = clampf(s.target + g->jump.b() - f.view.b() + 8, 0, mx);
            g->hasJump = false;
        }
        float th = std::max(24.f, (s.view - 8) * s.view / s.content), span = s.view - 8 - th;
        u64 bid = hash(f.id, "bar");
        Rect track{f.view.r() - 9, f.view.y + 4, 9, s.view - 8};
        Hit h = hit(bid, track, false);
        if (h.held) {
            if (!s.dragging) {
                float ty = track.y + span * (s.pos / mx);
                s.dragging = true;
                s.grab = g->my >= ty && g->my < ty + th ? g->my - ty : th * .5f;
            }
            s.target = clampf((g->my - s.grab - track.y) / std::max(1.f, span) * mx, 0, mx);
            s.stick = f.stick && s.target >= mx - 2;
        } else s.dragging = false;
        float a = anim(bid, 0, h.hover || h.held ? 1.f : over ? .55f : .28f), wd = M(MG_METRIC_SCROLLBAR) * lerpf(.6f, 1, a);
        rect({f.view.r() - 3 - wd, track.y + span * clampf(s.pos / mx, 0, 1), wd, th}, wd * .5f, fade(T(MG_COL_TEXT_DIM), .25f + .4f * a));
    } else s.stick = true;
    clip_pop();
}

// ---- popups ------------------------------------------------------------------------

void popups_drop(size_t keep) {
    while (g->popups.size() > keep) { g->closedPopups.push_back(std::move(g->popups.back())); g->popups.pop_back(); }
}
void popups_cut(size_t keep) {
    for (size_t i = keep; i < g->popups.size(); i++) {
        const Popup& p = *g->popups[i];
        if (p.ready && !p.outside && p.frame >= g->frame - 1 && p.t > .3f) fade_out(p.dl, p.r, p.px, p.py);
    }
    if (g->popups.size() > keep) { if (g->popups[keep]->ready) cue(MG_SOUND_CLOSE); }
    popups_drop(keep);
}
void popup_open(u64 id, bool modal) {
    popups_cut((size_t)g->popLevel);
    cue(MG_SOUND_OPEN);
    auto p = std::make_unique<Popup>();
    p->id = id; p->modal = modal; p->opened = p->frame = g->frame;
    g->scrolls.erase(hash(id, "pop"));
    g->popups.push_back(std::move(p));
}
bool popup_is_open(u64 id) { return g->popups.size() > (size_t)g->popLevel && g->popups[(size_t)g->popLevel]->id == id; }

void close_menus() {
    int i = g->popLevel - 1;
    for (; i > 0 && g->popups[(size_t)i]->sub; i--) g->popups[(size_t)i]->opened = -1;
    if (i >= 0) g->popups[(size_t)i]->opened = -1;
}

bool popup_begin(u64 id, const Rect& anchor, float width, float maxH, bool side) {
    if (!popup_is_open(id)) return false;
    // Popups of a zoomed canvas keep their normal size.
    float cz = g->cz;
    Rect a{anchor.x * cz, anchor.y * cz, anchor.w * cz, anchor.h * cz};
    if (cz != 1) { width = std::max(width * cz, std::min(width, 180.f)); view_zoom(1); }
    Popup& p = *g->popups[(size_t)g->popLevel];
    float pad = p.modal ? 18.f : 6.f;
    Scroll& s = g->scrolls[hash(id, "pop")];
    float h = std::min(maxH, std::max(20.f, s.content));
    // A popup of a separate window gets one too, because it is often larger than that window.
    bool out = p.outside = g->outside;
    Rect home = everywhere();
    if (out) for (auto& w : g->windows) if (w->outside && w->r.has(a.x, a.y)) home = w->r;
    if (out && p.modal) for (auto& w : g->windows) if (w->id == g->layer) home = w->r;
    Rect in = out ? (p.modal ? screen_at(home.cx(), home.cy()) : screen_at(a.cx(), a.cy())) : app_rect();
    width = std::min(width, in.w - 16);
    h = std::min(h, in.h - 16);
    Rect r{a.x, a.b() + 6, width, h};
    if (side) {
        r.x = a.r() + 5; r.y = a.y - 6;
        if (r.r() > in.r() - 8 && a.x - 5 - width > in.x + 8) r.x = a.x - 5 - width;
    } else if (p.modal) {
        const Rect& c = out && home.w < FAR_AWAY ? home : in;
        r = {c.cx() - width * .5f, c.cy() - h * .5f, width, h};
    } else if (r.b() > in.b() - 8 && a.y - 6 - h > in.y + 8) r.y = a.y - 6 - h;
    if (!p.modal || out) {
        r.x = clampf(r.x, in.x + 8, std::max(in.x + 8, in.r() - 8 - r.w));
        r.y = clampf(r.y, in.y + 8, std::max(in.y + 8, in.b() - 8 - r.h));
    }
    bool sized = p.ready = s.content > 0;
    if (!g->animOn) p.t = p.s = 1;
    else if (sized) { p.t = p.t < 1 ? p.t + (1.02f - p.t) * (1 - expf(-22 * motion_dt())) : 1; if (p.t > .99f) p.t = 1; swing(p.s, p.sv, 1, 26, M(MG_METRIC_BOUNCE), .001f); }
    if (p.t < 1) g->animating = true;
    p.px = p.modal ? r.cx() : clampf(side ? r.x : a.cx(), r.x, r.r());
    p.py = p.modal ? r.cy() : side ? a.cy() : r.y >= a.b() ? r.y : r.b();
    p.r = r;
    p.frame = g->frame;
    g->layers.push_back({g->layer, g->dl, g->popLevel, g->alpha, true, g->clips.size(), g->lay.size(), g->ids.size(), g->outside, cz, g->block, g->plain});
    g->block = g->plain = false;
    g->layer = POPUP_LAYER + (u64)g->popLevel;
    g->popLevel++;
    g->dl = &p.dl;
    p.dl.clear();
    g->alpha = 1;
    g->layers.back().disabled = g->disabled.size();
    g->disabled.push_back(0);
    g->clips.push_back(out ? everywhere() : app_rect());
    if (p.modal && !out) rect({0, 0, g->w, g->h}, 0, {0, 0, 0, .5f * p.t});
    g->alpha = sized ? p.t : 0;
    Col bg = mix(T(MG_COL_WINDOW), T(MG_COL_FIELD), .35f), base = T(MG_COL_WINDOW);
    // Glass themes have translucent surfaces; popups stay readable by going nearly opaque.
    if (M(MG_METRIC_GLASS) > .01f) bg = mix(base, T(MG_COL_BACKGROUND2), .12f);
    bg.a = 1;
    float rd = p.modal ? M(MG_METRIC_WINDOW_RADIUS) : size_or(MG_METRIC_POPUP_RADIUS, M(MG_METRIC_FIELD_RADIUS) + 2), sh = M(MG_METRIC_SHADOW);
    if (!out) shadow(r, rd, (p.modal ? 34.f : 20.f) * sh, T(MG_COL_SHADOW), liquid());
    if (liquid() && !out) { bg.a = .62f; glass(r, rd, bg); }
    else panel(r, rd, bg, fade(T(MG_COL_BORDER), 1.4f));
    id_push("popup");
    scroll_begin(hash(id, "pop"), r, pad, p.modal ? 10.f : 2.f, false);
    return true;
}
void popup_end() {
    if (g->layers.empty()) return;
    scroll_end();
    id_pop();
    Layer l = g->layers.back();
    g->layers.pop_back();
    g->clips.resize(l.clips);
    g->disabled.resize(l.disabled);
    if (g->popups.size() > (size_t)l.popups) {
        Popup& p = *g->popups[(size_t)l.popups];
        if (p.s != 1 && !p.outside) transform(p.dl, p.modal ? 1 : 0, p.px, p.py, 0, 0, p.s, 1, app_rect()); // a modal's first shape is the dimmed background
    }
    g->layer = l.layer; g->dl = l.dl; g->popLevel = l.popups; g->alpha = l.alpha; g->outside = l.outside; g->block = l.block; g->plain = l.plain;
    if (l.cz != g->cz) view_zoom(l.cz);
}

// ---- formatting ----------------------------------------------------------------------

// Formats come from callers in any language, so only one conversion of the right type is accepted.
static bool fmt_ok(const char* f, const char* types) {
    int n = 0;
    for (const char* p = f; *p; p++) {
        if (*p != '%') continue;
        if (p[1] == '%') { p++; continue; }
        p++;
        while (*p && strchr("+- #0", *p)) p++;
        int digits = 0;
        while ((*p >= '0' && *p <= '9') || *p == '.') { p++; if (++digits > 5) return false; }
        if (!*p || !strchr(types, *p)) return false;
        n++;
    }
    return n == 1;
}
#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wformat-nonliteral"
#endif
std::string fmt_float(const char* f, float v) {
    char b[128];
    snprintf(b, sizeof b, f && fmt_ok(f, "fFgGeE") ? f : "%.2f", (double)v);
    if (!strncmp(b, "-0", 2) && strtof(b, nullptr) == 0) return b + 1;
    return b;
}
std::string fmt_int(const char* f, int v) {
    char b[128];
    snprintf(b, sizeof b, f && fmt_ok(f, "di") ? f : "%d", v);
    return b;
}
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

// ---- filter, clipboard, persistence -----------------------------------------------------

static bool contains_ci(const char* s, const std::string& f) {
    if (!s) return false;
    std::string a(s, label_end(s)), b = f;
    auto low = [](std::string& x) { for (char& c : x) if (c >= 'A' && c <= 'Z') c = (char)(c + 32); };
    low(a); low(b);
    return a.find(b) != std::string::npos;
}
bool filtered(const char* label) {
    if (!g->filter.empty() && !g->layers.size()) {
        if (!(g->cards.size() && g->cards.back().match) && !contains_ci(label, g->filter)) { g->desc.clear(); return true; }
    }
    if (g->cards.size()) g->cards.back().items++;
    return false;
}
const char* clipboard_get() {
    if (g->clipGet) { const char* s = g->clipGet(); return s ? s : ""; }
    return g->clip.c_str();
}
void clipboard_set(const std::string& s) { g->clip = s; if (g->clipSet) g->clipSet(s.c_str()); }

static bool same(const Value& a, char type, int n, const float* f, const std::string* s) {
    if (type == 's') return a.s == *s;
    for (int i = 0; i < n && i < 4; i++) if (a.f[i] != f[i]) return false;
    return true;
}
static void record(u64 id, const Saved& v, int n, const float* f, const std::string* s) {
    auto& u = g->undo;
    Value to = v.v;
    if (v.v.type == 's') to.s = *s; else for (int i = 0; i < n && i < 4; i++) to.f[i] = f[i];
    g->redo.clear();
    bool typing = g->edit.id && g->focus == g->edit.id;
    for (size_t i = u.size(); i-- > 0 && (u[i].gesture == g->gesture || (i + 1 == u.size() && typing && v.v.type == 's' && u[i].session == g->session));)
        if (u[i].id == id) { u[i].to = to; return; } // one drag or one stretch of typing is one step
    if (u.size() >= 1000) u.erase(u.begin(), u.begin() + 100);
    u.push_back({id, v.path, v.v, to, g->gesture, g->session});
}

// Call right after widget_id, and again after the control changed the value.
// Applies a loaded value once, then keeps the latest one. The second call is what makes undo work.
bool persist(u64 id, char type, int n, float* f, std::string* s) {
    if (g->plain) return false;
    bool changed = false;
    Saved& v = g->saved[id];
    if (v.v.type != type || (type != 's' && v.v.n != n)) v = Saved(); // another kind of control took over the name
    if (v.frame != g->frame && !g->pending.empty()) {
        std::string path = g->curPath + g->lastLabel;
        if (g->lastDup) path += "#" + std::to_string(g->lastDup);
        auto it = g->pending.find(path);
        if (it != g->pending.end()) {
            if (it->second.type == type && (type == 's' || it->second.n == n)) {
                if (type == 's') { changed = *s != it->second.s; *s = it->second.s; }
                else for (int i = 0; i < n; i++) { if (f[i] != it->second.f[i]) changed = true; f[i] = it->second.f[i]; }
            }
            g->pending.erase(it);
        }
    }
    if (v.path.empty()) {
        v.path = g->curPath + g->lastLabel;
        if (g->lastDup) v.path += "#" + std::to_string(g->lastDup);
        v.v.type = type; v.v.n = n;
    } else if (v.frame == g->frame && !same(v.v, type, n, f, s)) record(id, v, n, f, s);
    v.frame = g->frame;
    if (type == 's') { if (v.v.s != *s) v.v.s = *s; }
    else for (int i = 0; i < n && i < 4; i++) v.v.f[i] = f[i];
    return changed;
}

static std::string esc(const std::string& s) {
    std::string o;
    for (char c : s) { if (c == '\\') o += "\\\\"; else if (c == '\n') o += "\\n"; else if (c == '\t') o += "\\t"; else if (c == '\r') o += "\\r"; else o += c; }
    return o;
}
static std::string unesc(const std::string& s) {
    std::string o;
    for (size_t i = 0; i < s.size(); i++) {
        if (s[i] != '\\' || i + 1 >= s.size()) { o += s[i]; continue; }
        char c = s[++i];
        o += c == 'n' ? '\n' : c == 't' ? '\t' : c == 'r' ? '\r' : c;
    }
    return o;
}

// ---- toasts and tooltip --------------------------------------------------------------------

static Col level_color(int l) { return l == MG_SUCCESS ? T(MG_COL_SUCCESS) : l == MG_WARNING ? T(MG_COL_WARNING) : l == MG_ERROR ? T(MG_COL_DANGER) : T(MG_COL_ACCENT2); }

void drag_tag(const char* s, const char* e) {
    float fs = M(MG_METRIC_FONT_SIZE);
    Rect r{floorf(g->mx) + 12, floorf(g->my) + 10, ceilf(text_w(s, e, fs, 0)) + 24, 28};
    bool out = g->outOn && (g->mouseSurface || !app_rect().has(g->mx, g->my));
    g->dl = out ? &g->tag : &g->over;
    if (out) g->tagR = r;
    g->alpha = 1;
    g->clips.push_back(out ? everywhere() : app_rect());
    Col bg = T(MG_COL_WINDOW); bg.a = .97f;
    if (!out) shadow(r, 8, 14, T(MG_COL_SHADOW));
    panel(r, 8, bg, T(MG_COL_ACCENT));
    text(r.x + 12, r.cy(), fs, 0, T(MG_COL_TEXT), s, e);
    g->clips.pop_back();
}

static void draw_overlay() {
    g->alpha = 1;
    g->dl = &g->every;
    g->clips.assign(1, everywhere());
    if (g->inspect && g->inspId) {
        rect(g->inspR, 3, fade(T(MG_COL_ACCENT), .18f));
        border(g->inspR, 3, 1.5f, T(MG_COL_ACCENT2));
    }
    draw_bursts();
    if (g->dragOn && !g->dragLabel.empty()) drag_tag(g->dragLabel.c_str(), nullptr);
    g->dl = &g->over;
    g->clips.assign(1, app_rect());
    float y = g->h - 18, fs = M(MG_METRIC_FONT_SIZE);
    Col bg = mix(T(MG_COL_WINDOW), T(MG_COL_FIELD), .5f);
    bg.a = 1;
    for (size_t i = g->toasts.size(); i-- > 0;) {
        Toast& t = g->toasts[i];
        t.left -= g->dt;
        float want = t.left > 0 ? 1.f : 0.f;
        t.t += (want - t.t) * (g->animOn ? 1 - expf(-12 * g->dt) : 1);
        g->animating = true;
        if (t.left <= 0 && t.t < .02f) { g->toasts.erase(g->toasts.begin() + (long)i); continue; }
        float w = std::min(310.f, g->w - 36);
        auto lines = t.text.empty() ? std::vector<std::pair<const char*, const char*>>{} : wrap(t.text.c_str(), w - 62, fs - 1, 0);
        float h = 40 + lines.size() * (fs + 3.5f);
        y -= h * t.t;
        Rect r{g->w - 18 - w + (1 - t.t) * 40, y, w, h};
        g->alpha = t.t;
        const float rd = size_or(MG_METRIC_POPUP_RADIUS, 10);
        shadow(r, rd, 20 * M(MG_METRIC_SHADOW), T(MG_COL_SHADOW), liquid());
        if (liquid()) glass(r, rd, fade(bg, .6f)); else panel(r, rd, bg, fade(T(MG_COL_BORDER), 1.4f));
        Col c = level_color(t.level);
        rect({r.x + 12, r.y + 9, 22, 22}, 7, fade(c, .16f));
        icon(t.level == MG_SUCCESS ? "success" : t.level == MG_WARNING ? "warning" : t.level == MG_ERROR ? "error" : "info", r.x + 23, r.y + 20, 14, c);
        text_fit(r.x + 44, r.y + 20, w - 60, fs, 1, T(MG_COL_TEXT), t.title.c_str());
        for (size_t k = 0; k < lines.size(); k++) text(r.x + 44, r.y + 38 + k * (fs + 3.5f), fs - 1, 0, T(MG_COL_TEXT_DIM), lines[k].first, lines[k].second);
        float f = clampf(t.left / t.total, 0, 1);
        rect({r.x + 12, r.b() - 3, (w - 24) * f, 1.5f}, .75f, fade(c, .7f));
        g->alpha = 1;
        y -= 10 * t.t;
    }
    if (!g->tooltip.empty()) {
        g->tipTimer += g->dt;
        g->animating = true;
        float a = clampf((g->tipTimer - .35f) * 8, 0, 1);
        if (a > 0) {
            auto lines = wrap(g->tooltip.c_str(), 260, fs - 1, 0);
            float w = 0;
            for (auto& l : lines) w = std::max(w, text_w(l.first, l.second, fs - 1, 0));
            Rect r{g->mx + 14, g->my + 18, w + 18, lines.size() * (fs + 4) + 11};
            bool out = g->outOn && g->mouseSurface;
            Rect in = out ? screen_at(g->mx, g->my) : app_rect();
            r.x = clampf(r.x, in.x + 6, std::max(in.x + 6, in.r() - r.w - 6));
            if (r.b() > in.b() - 6) r.y = g->my - r.h - 8;
            g->alpha = a;
            if (out) { r = {floorf(r.x), floorf(r.y), ceilf(r.w), ceilf(r.h)}; g->tipR = r; g->dl = &g->tip; g->clips.assign(1, everywhere()); }
            else shadow(r, 7, 12, T(MG_COL_SHADOW));
            panel(r, 7, bg, fade(T(MG_COL_BORDER), 1.5f));
            for (size_t k = 0; k < lines.size(); k++) text(r.x + 9, r.y + 5.5f + (k + .5f) * (fs + 4), fs - 1, 0, T(MG_COL_TEXT), lines[k].first, lines[k].second);
            g->alpha = 1;
        }
    } else g->tipTimer = 0;
}

// ---- separate windows ----------------------------------------------------------------------------

static u32 surface_id(u64 id) { return (u32)(id ^ id >> 32) | 1u; }
static u64 popup_surface(const Popup& p) { return hash(p.id, "popup"); }

Rect app_rect() { return {0, 0, g->w, g->h}; }
bool inside_app(const Rect& r) { return r.x >= 0 && r.y >= 0 && r.r() <= g->w && r.b() <= g->h; }
bool leaves_app(const Rect& r) { return g->outOn && !inside_app(r); }
Rect screen_at(float x, float y) {
    Rect best = everywhere();
    float d = 1e30f;
    for (auto& a : g->areas) {
        float dx = std::max(0.f, std::max(a.x - x, x - a.r())), dy = std::max(0.f, std::max(a.y - y, y - a.b())), q = dx * dx + dy * dy;
        if (q < d) { d = q; best = a; }
    }
    return best;
}
// A window from a saved layout may belong on a monitor that is gone.
void keep_reachable(Rect& r) {
    if (g->areas.empty()) return;
    for (auto& a : g->areas) { Rect q = intersect({r.x, r.y, r.w, 28}, a); if (q.w >= 40 && q.h >= 20) return; }
    Rect a = screen_at(r.cx(), r.y + 14);
    r.x = clampf(r.x, a.x, std::max(a.x, a.r() - r.w));
    r.y = clampf(r.y, a.y, std::max(a.y, a.b() - r.h));
}
void bring_inside(Rect& r) {
    r.x = clampf(r.x, 0, std::max(0.f, g->w - r.w)); r.y = clampf(r.y, 0, std::max(0.f, g->h - r.h));
}
bool glows(const DrawList& d) {
    for (auto& i : d.v) if (i.corners >> 8 & 255) return true;
    return false;
}
template <class F> static void outside_rects(F&& f) {
    for (auto& w : g->windows) if (w->outside) f(w->r);
    for (auto& w : g->windows) if (w->outside && w->dragging) f(w->grabRect);
    for (auto& p : g->popups) if (p->outside) f(p->r);
    for (auto& d : g->dockspaces) for (auto& q : d.second->floats) if (q->outside) { f(q->r); d.second->dirty = true; }
}
void outside_rescale(float k) {
    outside_rects([&](Rect& r) { r.x *= k; r.y *= k; });
    g->outX *= k; g->outY *= k;
}
void surface_moved(u32 id, const Rect& r) {
    for (auto& w : g->windows) if (w->outside && surface_id(w->id) == id) w->r = r;
    for (auto& d : g->dockspaces) for (auto& q : d.second->floats) if (q->outside && surface_id(q->id) == id) { q->r = r; d.second->dirty = true; }
    g->idleFrames = 0;
}

// ---- frame -----------------------------------------------------------------------------------

void append_list(DrawList& out, const DrawList& d) {
    int base = (int)out.v.size();
    out.v.insert(out.v.end(), d.v.begin(), d.v.end());
    for (Cmd c : d.cmds) {
        c.start += base;
        if (!out.cmds.empty() && !c.blur) {
            Cmd& p = out.cmds.back();
            if ((!c.tex || !p.tex || c.tex == p.tex) && same_fx(c.fx, p.fx)) { if (c.tex) p.tex = c.tex; if (c.fx) p.fx = c.fx; continue; }
        }
        out.cmds.push_back(c);
    }
}

static std::map<int, std::unique_ptr<Ctx>>& surfaces() { static std::map<int, std::unique_ptr<Ctx>> s; return s; } // 0 is the one that is always there
void frame_begin(float w, float h, float scale, float dt) {
    Ctx& c = *g;
    look_frame();
    collab_frame();
    if (c.follow) {
        const Ctx& m = *surfaces()[0];
        if (c.follow & FOLLOW_THEME) { c.thTo = m.thTo; c.themeIndex = m.themeIndex; if (!c.frame) c.th = c.thTo; }
        if (c.follow & FOLLOW_MOTION) { c.animOn = m.animOn; c.pageMotion = m.pageMotion; c.pageSeconds = m.pageSeconds; c.pageStagger = m.pageStagger; }
        if (c.follow & FOLLOW_GLOW) { c.bloom = m.bloom; c.bloomRadius = m.bloomRadius; }
    }
    c.zoom = clampf(c.zoom, .4f, 4);
    c.fbw = (int)(w * scale + .5f); c.fbh = (int)(h * scale + .5f);
    c.scale = c.scale0 = scale * c.zoom;
    c.cz = 1; c.block = c.plain = false;
    c.w = w / c.zoom; c.h = h / c.zoom;
    c.dt = clampf(dt, 0, .1f);
    c.time += c.dt;
    if (dt > 0) c.fps = c.fps <= 0 ? 1 / dt : lerpf(c.fps, 1 / dt, .06f);
    c.frame++;
    c.inFrame = true;
    c.animating = false;
    c.effects = false;
    c.emitted = false;
    c.emit = -1;
    c.groups.clear();
    c.cursor = 0;
    c.hasJump = false;
    c.focusJump = c.navJump;
    c.navJump = false;
    if (c.pressed[0] || c.pressed[1] || !c.keys.empty()) c.gesture++;
    c.pressClaimed = false;
    c.tooltip.clear();
    c.desc.clear();
    atlas_frame();

    { // what backgrounds can react to
        auto& f = c.feel;
        float l = 0, r = 0;
        if (!f.forced) { mg_sound_level(&l, &r); l = std::max({l, r, mg_microphone_level()}); f.music = lerpf(f.music, clampf(l * 1.5f, 0, 1), 1 - expf(-c.dt * (l * 1.5f > f.music ? 28.f : 7.f))); }
        f.hit = c.pressed[0] || c.pressed[1] || !c.keys.empty() ? 1 : f.hit * expf(-c.dt * 2.6f);
        if (f.hit < .004f) f.hit = 0;
        // the content stays behind when the window moves, and swings back
        f.vx += (-f.pushX * 95 - f.vx * 7) * c.dt; f.vy += (-f.pushY * 95 - f.vy * 7) * c.dt;
        f.pushX = clampf(f.pushX + f.vx * c.dt, -1, 1); f.pushY = clampf(f.pushY + f.vy * c.dt, -1, 1);
        if (fabsf(f.pushX) + fabsf(f.vx) < .003f) f.pushX = f.vx = 0;
        if (fabsf(f.pushY) + fabsf(f.vy) < .003f) f.pushY = f.vy = 0;
    }
    float k = c.animOn ? 1 - expf(-9 * motion_dt()) : 1;
    for (int i = 0; i < MG_COL_COUNT; i++) {
        Col &a = c.th.c[i], b = c.thTo.c[i];
        float d = fabsf(a.r - b.r) + fabsf(a.g - b.g) + fabsf(a.b - b.b) + fabsf(a.a - b.a);
        if (d < .004f) a = b; else { a = mix(a, b, k); c.animating = true; }
    }
    for (int i = 0; i < MG_METRIC_COUNT; i++) {
        float &a = c.th.m[i], b = c.thTo.m[i];
        if (fabsf(a - b) < .01f) a = b; else { a = lerpf(a, b, k); c.animating = true; }
    }
    c.th.square = c.thTo.square;

    // Which layer is under the mouse?
    c.hoverLayer = 0;
    bool blocked = false;
    size_t keep = 0;
    // Separate windows can overlap the app, so the host says which one the mouse is in.
    auto under = [&](bool outside, u64 id) { return outside ? c.mouseSurface == surface_id(id) : !c.mouseSurface; };
    for (size_t i = c.popups.size(); i-- > 0;) {
        Popup& p = *c.popups[i];
        if (p.r.has(c.mx, c.my) && under(p.outside, popup_surface(p))) { c.hoverLayer = POPUP_LAYER + i; blocked = true; keep = i + 1; break; }
        if (p.modal) { blocked = true; keep = i + 1; break; }
    }
    if (!blocked)
        for (size_t i = c.windows.size(); i-- > 0;)
            if (c.windows[i]->frame == c.frame - 1 && c.windows[i]->r.has(c.mx, c.my) && under(c.windows[i]->outside, c.windows[i]->id)) { c.hoverLayer = c.windows[i]->id; break; }
    if (c.pressed[0] || c.pressed[1]) {
        if (c.popups.size() > keep && c.active == 0) {
            popups_cut(keep);
            // The click that dismisses a popup does nothing else.
            if (!blocked) { c.pressed[0] = c.pressed[1] = false; c.pressClaimed = true; }
        } else if (!blocked)
            for (size_t i = 0; i < c.windows.size(); i++)
                if (c.windows[i]->id == c.hoverLayer && !(c.windows[i]->flags & MG_WINDOW_FILL)) {
                    std::rotate(c.windows.begin() + (long)i, c.windows.begin() + (long)i + 1, c.windows.end());
                    // Floating dock panels stay above the window they belong to.
                    std::stable_partition(c.windows.begin(), c.windows.end(), [&](const std::unique_ptr<Window>& w) { return !w->owner || w->owner != c.hoverLayer; });
                    break;
                }
        if (c.pressed[0]) {
            c.dbl = c.time - c.lastClick < .35f && fabsf(c.mx - c.lastClickX) + fabsf(c.my - c.lastClickY) < 6;
            c.lastClick = c.dbl ? -10 : c.time;
            c.lastClickX = c.mx; c.lastClickY = c.my;
        }
    }
    if (!c.popups.empty() && take_key(256)) popups_cut(c.popups.size() - 1);

    if (!c.keyCapture && !(c.edit.id && c.focus == c.edit.id && c.edit.eatsTab)) {
        bool back = take_key(258, 1), fwd = !back && take_key(258);
        if ((back || fwd) && !c.focusOrder.empty()) {
            int n = (int)c.focusOrder.size(), at = -1;
            for (int i = 0; i < n; i++) if (c.focusOrder[(size_t)i].id == c.focus) { at = i; break; }
            at = at < 0 ? (back ? n - 1 : 0) : (at + (back ? n - 1 : 1)) % n;
            c.focus = c.focusOrder[(size_t)at].id;
            c.focusVisible = c.focusJump = c.navFocus = true;
        }
    }
    c.focusOrder.clear();
    c.mx0 = c.mx; c.my0 = c.my; c.lcx0 = c.lastClickX; c.lcy0 = c.lastClickY;
    c.inspShown = c.inspect ? c.inspId : 0; c.inspPathShown = c.inspPath; c.inspId = 0;
    views_frame();

    c.back.clear(); c.over.clear(); c.out.clear(); c.every.clear(); c.tip.clear(); c.tag.clear();
    c.outside = false;
    c.dl = &c.back;
    c.layer = 0;
    c.alpha = 1;
    c.popLevel = 0;
    c.clips.assign(1, {0, 0, c.w, c.h});
    c.lay.clear();
    lay_push(Flow::V, {16, 16, c.w - 32, c.h - 32}, M(MG_METRIC_GAP));
    c.ids.clear(); c.curPath.clear(); c.idHash = c.seed;
    c.closedPopups.clear(); c.scopes.clear(); c.tablesAround.clear(); c.table.cols = 0; c.refused = 0; c.cards.clear(); c.columns.clear(); c.scrollStack.clear(); c.layers.clear(); c.disabled.clear(); c.splits.clear(); c.docks.clear(); c.lists.clear();
    c.win = nullptr;
    c.treeDepth = 0;
    c.last = Item();
}

void frame_end() {
    Ctx& c = *g;
    if (!c.inFrame) return;
    while (!c.scopes.empty()) shut_last();
    c.refused = 0;
    c.inFrame = false;
    mg_style_pop((int)c.styles.size());
    c.corners.on = false; c.shape = nullptr;
    if (c.cz != 1) view_zoom(1);
    c.block = c.plain = false;
    if (c.active && c.activeFrame < c.frame) c.active = 0;
    if (c.navFocus && !c.keyCapture)
        for (auto& k : c.keys) if (!k.mods && k.key >= 262 && k.key <= 265) { navigate(k.key); break; }
    if (c.pressed[0] && !c.pressClaimed) { c.focus = 0; c.focusVisible = c.navFocus = false; }
    for (size_t i = 0; i < c.popups.size(); i++)
        if (c.popups[i]->frame < c.frame || c.popups[i]->opened < 0) { popups_cut(i); break; }
    if (c.keyCapture && c.capFrame < c.frame) c.keyCapture = false;
    draw_overlay();
    if (c.dragOn) { c.animating = true; if (!c.down[0]) c.dragOn = false; }
    append_list(c.out, c.back);
    c.surfaces.clear();
    auto leave = [&](u64 id, int kind, const Rect& r, const DrawList& d, const std::string& title) {
        float x = floorf(r.x * c.scale + .5f), y = floorf(r.y * c.scale + .5f);
        Surface s{surface_id(id), kind, r, std::max(1, (int)ceilf(r.w * c.scale - .01f)), std::max(1, (int)ceilf(r.h * c.scale - .01f)), {}, title};
        append_list(s.dl, d);
        if (kind == MG_OUTSIDE_WINDOW) append_list(s.dl, c.every);
        transform(s.dl, 0, 0, 0, -x / c.scale, -y / c.scale, 1, 1, everywhere());
        c.surfaces.push_back(std::move(s));
    };
    for (auto& w : c.windows) if (w->frame == c.frame) { if (w->outside) leave(w->id, MG_OUTSIDE_WINDOW, w->r, w->dl, w->title); else append_list(c.out, w->dl); }
    for (auto& p : c.popups) { if (!p->outside) append_list(c.out, p->dl); else if (p->ready) leave(popup_surface(*p), MG_OUTSIDE_POPUP, p->r, p->dl, ""); }
    if (!c.tip.v.empty()) leave(2, MG_OUTSIDE_LABEL, c.tipR, c.tip, "");
    if (!c.tag.v.empty()) leave(4, MG_OUTSIDE_LABEL, c.tagR, c.tag, "");
    for (auto& w : c.windows) if (w->frame == c.frame - 1 && !w->outside && !(w->flags & MG_WINDOW_FILL) && w->open > .3f) fade_out(w->dl, w->r, w->r.cx(), w->r.cy());
    for (size_t i = 0; i < c.ghosts.size();) {
        Ghost& q = c.ghosts[i];
        q.t -= motion_dt() / .16f;
        if (q.t <= 0 || !c.animOn) { c.ghosts.erase(c.ghosts.begin() + (long)i); continue; }
        DrawList d = q.dl;
        transform(d, 0, q.x, q.y, 0, 0, .95f + .05f * q.t, q.t * q.t, app_rect());
        append_list(c.out, d);
        c.animating = true;
        i++;
    }
    append_list(c.out, c.every);
    append_list(c.out, c.over);
    c.drawCalls = (int)c.out.cmds.size();
    c.prims = (int)c.out.v.size();
    bool there = !c.mouseSurface;
    for (auto& s : c.surfaces) { c.drawCalls += (int)s.dl.cmds.size(); c.prims += (int)s.dl.v.size(); there = there || s.id == c.mouseSurface; }
    if (!there) c.mouseSurface = 0;
    if (c.rd) c.rd->render(c.out, c.fbw, c.fbh, c.time);

    sound_frame();
    c.lastCue = c.cue;
    c.cue = -1;
    c.idleFrames = c.animating ? 0 : c.idleFrames + 1;
    for (int i = 0; i < 5; i++) c.pressed[i] = c.released[i] = false;
    c.dbl = false;
    c.wheel = c.wheelX = 0;
    c.keys.clear();
    c.chars.clear();
    c.pmx = c.mx; c.pmy = c.my;
    late_events();
    if (c.frame % 900 == 0)
        for (auto it = c.tweens.begin(); it != c.tweens.end();) it = it->second.used < c.frame - 3600 ? c.tweens.erase(it) : std::next(it);
    if (c.frame % 900 == 0)
        for (auto it = c.states.begin(); it != c.states.end();) it = it->second.used < c.frame - 3600 ? c.states.erase(it) : std::next(it);
}

static std::unique_ptr<Shared> shared;
bool create(mg_gl_loader loader, bool headless) {
    if (g) { g_error = "MeGUI is already running"; return false; }
    shared = std::make_unique<Shared>();
    surfaces()[0] = std::make_unique<Ctx>(*shared);
    g = surfaces()[0].get();
    if (!fonts_init()) { g_error = "The built-in font could not be read"; destroy(); return false; }
    g->th = g->thTo = theme_make(0);
    g->clips.assign(1, {0, 0, 0, 0});
    sound_quiet(false);
    if (!headless) {
        if (!gl_init(loader, g_error)) { destroy(); return false; }
    }
    return true;
}
void zoom_to(float f) {
    const float z = clampf(f, .4f, 4), k = g->zoom / z;
    if (k == 1) return;
    g->mx *= k; g->my *= k; g->mx0 *= k; g->my0 *= k;
    outside_rects([&](Rect& r) { r.x *= k; r.y *= k; });
    g->zoom = z;
}
void destroy() {
    if (!g) return;
    g = surfaces()[0].get();
    look_close();
    collab_close();
    if (g->rd) g->rd->shutdown();
    sound_close();
    fonts_shutdown();
    views_clear();
    charts_clear();
    extra_clear();
    g = nullptr;
    surfaces().clear();
    shared.reset();
}

} // namespace mg

using namespace mg;
extern "C" {

const char* mg_error(void) { return g_error.c_str(); }
const char* mg_version(void) { return "1.14.0"; }

int mg_embed_init(mg_gl_loader loader) { return create(loader, loader == nullptr); }
int mg_embed_init_d3d11(void* device, void* context) {
    if (!create(nullptr, true)) return 0;
    if (!d3d11_init(device, context, g_error)) { destroy(); return 0; }
    return 1;
}
int mg_embed_init_d3d12(void* device, void* queue) {
    if (!create(nullptr, true)) return 0;
    if (!d3d12_init(device, queue, g_error)) { destroy(); return 0; }
    return 1;
}
void mg_d3d12_target(void* list, void* resource, int format) { if (g) d3d12_target(list, resource, format); }
int mg_embed_init_vulkan(void* instance, void* gpu, void* device, void* queue, void* get, int frames) {
    if (!create(nullptr, true)) return 0;
    if (!vulkan_init(instance, gpu, device, queue, get, frames, g_error)) { destroy(); return 0; }
    return 1;
}
void mg_vulkan_target(void* cmd, unsigned long long image, unsigned long long view, int format, int w, int h, int samples) { if (g) vulkan_target(cmd, image, view, format, w, h, samples); }
static const mg_draw_list* export_list(const DrawList& o, int w, int h) {
    static mg_draw_list d;
    static std::vector<mg_draw_command> cmds;
    cmds.clear();
    for (size_t i = 0; i < o.cmds.size(); i++) {
        int end = i + 1 < o.cmds.size() ? o.cmds[i + 1].start : (int)o.v.size();
        if (end > o.cmds[i].start) cmds.push_back({o.cmds[i].start, end - o.cmds[i].start, o.cmds[i].tex, o.cmds[i].blur, o.cmds[i].fx});
    }
    Atlas& a = g->atlas;
    int rows = std::max(0, a.dirty1 - a.dirty0);
    d = {o.v.data(), (int)o.v.size(), (int)sizeof(Inst), cmds.data(), (int)cmds.size(), a.px.data(), Atlas::SIZE, rows ? a.dirty0 : 0, rows, w, h, g->time, glows(o) ? g->bloom : 0, g->bloomRadius};
    if (!g->rd) { a.dirty0 = Atlas::SIZE; a.dirty1 = 0; }
    return &d;
}
const mg_draw_list* mg_draw_data(void) { return g ? export_list(g->out, g->fbw, g->fbh) : nullptr; }

void mg_outside_frame(float x, float y, const float* monitors, int count) {
    if (!g) return;
    float z = g->zoom, dx = (x - g->outX) / z, dy = (y - g->outY) / z;
    g->outOn = monitors && count > 0;
    // Separate windows stay where they are on the desktop when the app moves.
    if (g->outInit && (dx != 0 || dy != 0)) outside_rects([&](Rect& r) { r.x -= dx; r.y -= dy; });
    g->outX = x; g->outY = y; g->outInit = true;
    g->areas.clear();
    for (int i = 0; monitors && i < count; i++) { const float* m = monitors + i * 4; g->areas.push_back({(m[0] - x) / z, (m[1] - y) / z, m[2] / z, m[3] / z}); }
}
int mg_outside_count(void) { return g ? (int)g->surfaces.size() : 0; }
int mg_outside_get(int i, mg_outside* o) {
    if (!g || !o || i < 0 || i >= (int)g->surfaces.size()) return 0;
    const Surface& s = g->surfaces[(size_t)i];
    float z = g->zoom;
    *o = {s.id, s.kind, g->outX + s.r.x * z, g->outY + s.r.y * z, s.r.w * z, s.r.h * z, s.pw, s.ph, s.title.c_str()};
    return 1;
}
void mg_outside_render(int i) {
    if (!g || !g->rd || i < 0 || i >= (int)g->surfaces.size()) return;
    const Surface& s = g->surfaces[(size_t)i];
    g->rd->render(s.dl, s.pw, s.ph, g->time);
}
const mg_draw_list* mg_outside_draw_data(int i) {
    if (!g || i < 0 || i >= (int)g->surfaces.size()) return nullptr;
    const Surface& s = g->surfaces[(size_t)i];
    return export_list(s.dl, s.pw, s.ph);
}
void mg_outside_mouse(unsigned id) { if (g) g->mouseSurface = id; }
void mg_outside_close(unsigned id) {
    if (!g) return;
    for (auto& w : g->windows) if (w->outside && !w->owner && surface_id(w->id) == id) { w->outside = false; bring_inside(w->r); } // back into the app
    for (auto& q : g->dockspaces)
        for (auto& f : q.second->floats) if (f->outside && surface_id(f->id) == id) dock_close(*q.second, *f);
    g->idleFrames = 0;
}
const char* mg_shader_source(int which) {
    switch (which) {
    case MG_SHADER_GLSL_VERTEX: return MG_GLSL_VERTEX;
    case MG_SHADER_GLSL_FRAGMENT: { static const std::string s = mg_join({MG_GLSL_PRELUDE, MG_SHADER_HELPERS, MG_SHADER_NO_EFFECT, MG_SHADER_EFFECTS, MG_SHADER_SHADE, MG_GLSL_MAIN}); return s.c_str(); }
    case MG_SHADER_GLSL_POST_VERTEX: return MG_GLSL_POST_VERTEX;
    case MG_SHADER_GLSL_POST_FRAGMENT: { static const std::string s = mg_join({MG_GLSL_POST_PRELUDE, MG_SHADER_POST, MG_GLSL_POST_MAIN}); return s.c_str(); }
    case MG_SHADER_VULKAN_VERTEX: return MG_VK_VERTEX;
    case MG_SHADER_VULKAN_FRAGMENT: { static const std::string s = mg_join({MG_VK_PRELUDE, MG_SHADER_HELPERS, MG_SHADER_NO_EFFECT, MG_SHADER_EFFECTS, MG_SHADER_SHADE, MG_GLSL_MAIN}); return s.c_str(); }
    case MG_SHADER_VULKAN_POST_VERTEX: return MG_VK_POST_VERTEX;
    case MG_SHADER_VULKAN_POST_FRAGMENT: { static const std::string s = mg_join({MG_VK_POST_PRELUDE, MG_SHADER_POST, MG_GLSL_POST_MAIN}); return s.c_str(); }
    case MG_SHADER_HLSL: { static const std::string s = mg_join({MG_HLSL_TYPES, MG_HLSL_PRELUDE, MG_SHADER_HELPERS, MG_SHADER_NO_EFFECT, MG_SHADER_EFFECTS, MG_SHADER_SHADE, MG_HLSL_MAIN}); return s.c_str(); }
    case MG_SHADER_HLSL_POST: { static const std::string s = mg_join({MG_HLSL_TYPES, MG_HLSL_POST_PRELUDE, MG_SHADER_POST, MG_HLSL_POST_MAIN}); return s.c_str(); }
    default: return "";
    }
}
void mg_embed_shutdown(void) { destroy(); }
int mg_surface(int id) {
    if (!g || id < 0) return 0;
    if (id == g->surface) return 1;
    if (g->inFrame) { g_error = "Choose the surface before mg_frame_begin, or after mg_frame_end"; return 0; }
    auto& at = surfaces()[id];
    if (!at) {
        const Ctx& m = *surfaces()[0];
        at = std::make_unique<Ctx>(*shared);
        at->surface = id;
        at->follow = FOLLOW_THEME | FOLLOW_MOTION | FOLLOW_GLOW;
        at->seed = hash(ID_SEED ^ (u64)id, "surface");
        at->rd = m.rd; at->clipGet = m.clipGet; at->clipSet = m.clipSet; at->clip = m.clip;
        at->th = at->thTo = m.thTo;
        at->clips.assign(1, {0, 0, 0, 0});
    }
    g = at.get();
    return 1;
}
int mg_surface_now(void) { return g ? g->surface : 0; }
void mg_surface_free(int id) {
    if (!g || id <= 0) return;
    auto it = surfaces().find(id);
    if (it == surfaces().end()) return;
    if (g == it->second.get()) { if (g->inFrame) return; g = surfaces()[0].get(); }
    surfaces().erase(it);
}
void mg_frame_begin(float w, float h, float scale, float dt) { if (g) frame_begin(w, h, scale > 0 ? scale : 1, dt); }
void mg_frame_end(void) { if (g) frame_end(); }

void mg_input_mouse(float x, float y) { if (g) mouse_event({-1, false, x, y}); }
void mg_input_button(int b, int down) {
    if (!g || b < 0 || b > 4) return;
    mouse_event({b, down != 0, 0, 0});
}
void mg_input_scroll(float x, float y) { if (g) { g->wheelX += x; g->wheel += y; g->idleFrames = 0; } }
void mg_input_key(int key, int down, int mods) {
    if (!g) return;
    mods &= 15;
    // Some platforms report modifiers as they were before the event.
    if (key >= 340 && key <= 347) { int bit = 1 << ((key - 340) % 4); mods = down ? mods | bit : mods & ~bit; }
    g->mods = mods;
    if (down) g->keys.push_back({key, mods});
    g->idleFrames = 0;
}
void mg_input_window(float x, float y) { // where the app window is on the desktop
    if (!g || !std::isfinite(x + y)) return;
    auto& f = g->feel;
    if (f.placed) { const float dx = x - f.x, dy = y - f.y; if (fabsf(dx) + fabsf(dy) < 600) { f.vx = clampf(f.vx + dx * .10f, -14, 14); f.vy = clampf(f.vy + dy * .10f, -14, 14); } }
    f.x = x; f.y = y; f.placed = true;
}
void mg_background_music(float level) { if (g) { g->feel.forced = level >= 0; if (level >= 0) g->feel.music = clampf(level, 0, 1); } }
void mg_input_char(unsigned cp) {
    if (!g || cp < 32 || cp == 127 || cp > 0x10FFFF) return;
    std::string& s = g->chars;
    if (cp < 0x80) s += (char)cp;
    else if (cp < 0x800) { s += (char)(0xC0 | cp >> 6); s += (char)(0x80 | (cp & 63)); }
    else if (cp < 0x10000) { s += (char)(0xE0 | cp >> 12); s += (char)(0x80 | ((cp >> 6) & 63)); s += (char)(0x80 | (cp & 63)); }
    else { s += (char)(0xF0 | cp >> 18); s += (char)(0x80 | ((cp >> 12) & 63)); s += (char)(0x80 | ((cp >> 6) & 63)); s += (char)(0x80 | (cp & 63)); }
    g->idleFrames = 0;
}
int mg_wants_mouse(void) { return g && (g->hoverLayer || g->active || !g->popups.empty()); }
int mg_cursor(void) { return g ? g->cursor : 0; }
int mg_wants_keyboard(void) { return g && (g->keyCapture || !g->popups.empty() || (g->edit.id && g->focus == g->edit.id)); }
void mg_clipboard_hooks(mg_clipboard_get_fn get, mg_clipboard_set_fn set) { if (g) { g->clipGet = get; g->clipSet = set; } }

void mg_push_id(const char* s) { Opening scope(Sc::Id); if (g) id_push(s); }
void mg_pop_id(void) { if (g && !g->scopes.empty() && g->scopes.back() == Sc::Id) { g->scopes.pop_back(); id_pop(); } }
void mg_disabled_begin(int d) { if (!g) return; bool was = disabled(); g->disabled.push_back(d || was); if (d && !was) g->alpha *= .42f; }
void mg_disabled_end(void) {
    if (!g || g->disabled.size() <= (g->layers.empty() ? 0 : g->layers.back().disabled + 1)) return;
    bool d = g->disabled.back();
    g->disabled.pop_back();
    if (d && !disabled()) g->alpha /= .42f;
}
void mg_filter(const char* s) { if (g) g->filter = s ? s : ""; }
int mg_item_hovered(void) { return g && g->last.hover; }
int mg_item_right_clicked(void) { return g && g->last.right; }
void mg_clipboard_set(const char* text) { if (g) clipboard_set(text ? text : ""); }
const char* mg_clipboard_get(void) { static std::string s; s = g ? std::string(clipboard_get()) : std::string(); return s.c_str(); }
int mg_shortcut(int key, int mods) { return g && take_key(key, mods); }
float mg_time(void) { return g ? g->time : 0; }
float mg_fps(void) { return g ? g->fps : 0; }
int mg_stat_draw_calls(void) { return g ? g->drawCalls : 0; }
int mg_stat_primitives(void) { return g ? g->prims : 0; }
void mg_zoom(float f) {
    if (!g || !std::isfinite(f)) return;
    g->look.zoom0 = clampf(f, .4f, 4);
    zoom_to(g->look.zoom0 * (std::isnan(g->look.v[Look::SIZE]) ? 1 : g->look.v[Look::SIZE]));
}
void mg_animations(int e) { if (g) { g->animOn = e != 0; g->follow &= ~FOLLOW_MOTION; } }
void mg_mouse(float* x, float* y) { if (x) *x = g ? g->mx : 0; if (y) *y = g ? g->my : 0; }
void mg_tooltip(const char* t) { if (g && t && g->last.hover && g->active == 0) { if (g->tipId != g->last.id) { g->tipId = g->last.id; g->tipTimer = 0; } g->tooltip = t; } }
void mg_notify(int level, const char* title, const char* text, float secs) {
    if (!g) return;
    cue(MG_SOUND_INFO + std::max(0, std::min(3, level)));
    if (secs <= 0) secs = 4;
    if (g->toasts.size() >= 6) g->toasts.erase(g->toasts.begin());
    g->toasts.push_back({level, title ? title : "", text ? text : "", secs, secs, 0});
}
int mg_background_count(void) { return MG_BACKGROUND_COUNT; }
const char* mg_background_name(int i) { return i >= 0 && i < MG_BACKGROUND_COUNT ? MG_BACKGROUNDS[i].name : ""; }
const char* mg_background_group(const char* name) { const int i = name ? mg_background_find(name) : -1; return i < 0 ? "" : MG_BACKGROUNDS[i].group; }
const char* mg_background_shader(int effect) { return effect >= FX_PACK && effect < FX_PACK + MG_PACK_COUNT ? mg_pack_source(effect - FX_PACK).c_str() : ""; }
void mg_background(const char* e) {
    if (!g) return;
    DrawList* d = g->dl; g->dl = &g->back;
    if (e && (!strcmp(e, "stars") || !strcmp(e, "particles") || !strcmp(e, "snow") || !strcmp(e, "lights") || !strcmp(e, "rain") || !strcmp(e, "fireflies") || !strcmp(e, "confetti") || !strcmp(e, "none")))
        gradient({0, 0, g->w, g->h}, 0, mix(T(MG_COL_BACKGROUND), T(MG_COL_BACKGROUND2), .25f), T(MG_COL_BACKGROUND), true);
    effect(e, {0, 0, g->w, g->h}, 0, 1);
    g->dl = d;
}
unsigned mg_texture_create(const unsigned char* p, int w, int h) { return g && g->rd && p && w > 0 && h > 0 ? g->rd->texture(p, w, h) : 0; }
unsigned mg_texture_wrap(void* native) { return g && g->rd && native ? g->rd->wrap(native) : 0; }
void mg_texture_destroy(unsigned t) { if (g && g->rd && t) g->rd->texture_free(t); }

int mg_state_save(const char* path) {
    if (!g) return 0;
    FILE* f = open_file(path, "wb");
    if (!f) return 0;
    std::vector<std::pair<std::string, const Value*>> all;
    for (auto& kv : g->saved) if (!g->pending.count(kv.second.path)) all.push_back({kv.second.path, &kv.second.v});
    for (auto& kv : g->pending) all.push_back({kv.first, &kv.second}); // loaded but not shown yet
    std::sort(all.begin(), all.end(), [](auto& a, auto& b) { return a.first < b.first; });
    fputs("megui-state 1\n", f);
    for (auto& kv : all) {
        const Value& v = *kv.second;
        fprintf(f, "%s\t%c", esc(kv.first).c_str(), v.type);
        if (v.type == 's') fprintf(f, "\t%s", esc(v.s).c_str());
        else for (int i = 0; i < v.n && i < 4; i++) fprintf(f, "\t%.9g", (double)v.f[i]);
        fputc('\n', f);
    }
    bool ok = !ferror(f);
    ok = fclose(f) == 0 && ok;
    if (ok) keep_file(path);
    return ok;
}
int mg_state_load(const char* path) {
    if (!g) return 0;
    FILE* f = open_file(path, "rb");
    if (!f) return 0;
    std::string all;
    char buf[4096];
    size_t n;
    while ((n = fread(buf, 1, sizeof buf, f)) > 0) all.append(buf, n);
    fclose(f);
    if (all.compare(0, 14, "megui-state 1\n") != 0) return 0;
    size_t p = 14;
    g->undo.clear(); g->redo.clear();
    while (p < all.size()) {
        size_t e = all.find('\n', p);
        if (e == std::string::npos) e = all.size();
        std::vector<std::string> parts;
        size_t q = p;
        while (true) {
            size_t t = all.find('\t', q);
            if (t == std::string::npos || t >= e) { parts.push_back(all.substr(q, e - q)); break; }
            parts.push_back(all.substr(q, t - q));
            q = t + 1;
        }
        p = e + 1;
        if (parts.size() < 3 || parts[1].size() != 1) continue;
        Value v;
        v.type = parts[1][0];
        if (v.type == 's') v.s = unesc(parts[2]);
        else if (v.type == 'f') for (size_t i = 2; i < parts.size() && v.n < 4; i++) v.f[v.n++] = strtof(parts[i].c_str(), nullptr);
        else continue;
        g->pending[unesc(parts[0])] = v;
    }
    return 1;
}
}
