// Docking: panels as tabs in a tree of splits. Tabs drag to other groups, to new splits, or out as floating panels.
#include "internal.h"

namespace mg {

using Node = DockNode;
using NodeP = std::unique_ptr<Node>;
static constexpr float GAP = 6, STRIP = 34;

// ---- tree -----------------------------------------------------------------------

template <class F> static void leaves(Node& n, F&& f) { if (n.a) { leaves(*n.a, f); leaves(*n.b, f); } else f(n); }
template <class F> static void every_leaf(Dock& d, F&& f) { leaves(*d.root, f); for (auto& q : d.floats) leaves(*q->node, f); }
static bool has_tab(const Node& n, const std::string& t) { return std::find(n.tabs.begin(), n.tabs.end(), t) != n.tabs.end(); }
static Node* find_leaf(Dock& d, const std::string& t) { Node* r = nullptr; every_leaf(d, [&](Node& n) { if (has_tab(n, t)) r = &n; }); return r; }
static bool alive(Dock& d, const std::string& t) { auto it = d.panels.find(t); return it != d.panels.end() && it->second.frame >= d.last; }

static NodeP new_leaf(const std::string& tab, int side = 0) {
    NodeP n = std::make_unique<Node>();
    n->tabs.push_back(tab); n->active = tab; n->side = side;
    return n;
}
// Puts `add` next to what `n` holds now. The node keeps its address and becomes the split.
static void split(Node& n, NodeP add, int side, float size) {
    NodeP old = std::make_unique<Node>(std::move(n));
    n = Node();
    n.vertical = side == MG_DOCK_TOP || side == MG_DOCK_BOTTOM;
    bool first = side == MG_DOCK_LEFT || side == MG_DOCK_TOP;
    n.ratio = first ? size : 1 - size;
    n.a = std::move(first ? add : old);
    n.b = std::move(first ? old : add);
}
// Drops empty leaves. The center one stays, so there is always a tree.
static void prune(NodeP& n) {
    if (!n->a) return;
    prune(n->a); prune(n->b);
    auto empty = [](const Node& q) { return !q.a && q.tabs.empty() && !q.center; };
    if (empty(*n->a)) { NodeP k = std::move(n->b); n = std::move(k); }
    else if (empty(*n->b)) { NodeP k = std::move(n->a); n = std::move(k); }
}
static void remove_tab(Dock& d, const std::string& t) {
    every_leaf(d, [&](Node& n) {
        auto it = std::find(n.tabs.begin(), n.tabs.end(), t);
        if (it == n.tabs.end()) return;
        size_t i = (size_t)(it - n.tabs.begin());
        n.tabs.erase(it);
        if (n.active == t) n.active = n.tabs.empty() ? "" : n.tabs[std::min(i, n.tabs.size() - 1)];
    });
    prune(d.root);
    for (size_t i = d.floats.size(); i-- > 0;) if (d.floats[i]->node->tabs.empty()) d.floats.erase(d.floats.begin() + (long)i);
}
static void add_float(Dock& d, const std::string& t, Rect r, bool outside) {
    auto f = std::make_unique<DockFloat>();
    f->node = new_leaf(t);
    f->outside = outside;
    r.w = clampf(r.w, 200, outside ? 8000.f : std::max(200.f, g->w)); r.h = clampf(r.h, 120, outside ? 8000.f : std::max(120.f, g->h));
    f->r = r;
    f->id = hash(hash(d.id, "float"), t.c_str());
    // The group this tab was dragged out of may still have the id.
    auto taken = [&] { for (auto& q : d.floats) if (q->id == f->id) return true; return false; };
    while (taken()) f->id = hash(f->id, "+");
    d.floats.push_back(std::move(f));
}

// ---- saving -------------------------------------------------------------------------

static void put_text(std::string& o, const std::string& s) {
    for (char c : s) { if (strchr("%|[](){},", c)) { char b[8]; snprintf(b, sizeof b, "%%%02X", (unsigned)(u8)c); o += b; } else o += c; }
}
static void write_node(std::string& o, const Node& n) {
    char b[32];
    if (n.a) {
        snprintf(b, sizeof b, "(%c%.4f,", n.vertical ? 'v' : 'h', (double)n.ratio);
        o += b; write_node(o, *n.a); write_node(o, *n.b); o += ')';
        return;
    }
    snprintf(b, sizeof b, "[%c%d", n.center ? 'c' : 'n', n.side);
    o += b;
    o += '|'; put_text(o, n.active);
    for (auto& t : n.tabs) { o += '|'; put_text(o, t); }
    o += ']';
}
static std::string write_dock(const Dock& d) {
    std::string o;
    write_node(o, *d.root);
    for (auto& f : d.floats) {
        char b[96];
        snprintf(b, sizeof b, "{%s%.1f,%.1f,%.1f,%.1f,", f->outside ? "!" : "", (double)f->r.x, (double)f->r.y, (double)f->r.w, (double)f->r.h);
        o += b; write_node(o, *f->node); o += '}';
    }
    return o;
}
// The text may come from a file somebody edited, so nothing in it is trusted.
struct Reader {
    const char* p;
    std::vector<std::string> seen;
    bool ok = true, center = false;
    std::string word() {
        std::string s;
        while (*p && !strchr("|](),{}", *p)) {
            if (*p == '%' && isxdigit((u8)p[1]) && isxdigit((u8)p[2])) { char h[3] = {p[1], p[2], 0}; s += (char)strtol(h, nullptr, 16); p += 3; }
            else s += *p++;
        }
        return s;
    }
    float num() { char* e; float v = strtof(p, &e); if (e == p || !std::isfinite(v)) { ok = false; return 0; } p = e; if (*p == ',') p++; return v; }
    NodeP node(int depth) {
        NodeP n = std::make_unique<Node>();
        if (depth > 40) { ok = false; return n; }
        if (*p == '(') {
            p++;
            n->vertical = *p++ == 'v';
            n->ratio = clampf(num(), .05f, .95f);
            if (!ok) return n;
            n->a = node(depth + 1);
            if (ok) n->b = node(depth + 1);
            if (!ok || *p++ != ')') { ok = false; n->a = nullptr; n->b = nullptr; }
            return n;
        }
        if (*p != '[' || !p[1] || !p[2]) { ok = false; return n; }
        if (p[1] == 'c' && !center) n->center = center = true;
        n->side = clampf((float)(p[2] - '0'), 0, 6) > 0 ? p[2] - '0' : 0;
        p += 3;
        bool first = true;
        while (ok && *p == '|') {
            p++;
            std::string t = word();
            if (first) { n->active = t; first = false; continue; }
            if (std::find(seen.begin(), seen.end(), t) == seen.end()) { seen.push_back(t); n->tabs.push_back(t); }
        }
        if (*p++ != ']') ok = false;
        if (!has_tab(*n, n->active)) n->active = n->tabs.empty() ? "" : n->tabs[0];
        return n;
    }
};
static bool read_dock(Dock& d, const std::string& s) {
    Reader r{s.c_str(), {}};
    NodeP root = r.node(0);
    std::vector<std::unique_ptr<DockFloat>> floats;
    while (r.ok && *r.p == '{') {
        r.p++;
        bool outside = *r.p == '!';
        if (outside) r.p++;
        Rect q{r.num(), r.num(), r.num(), r.num()};
        NodeP n = r.node(38);
        if (!r.ok || *r.p++ != '}' || n->a) { r.ok = false; break; }
        if (n->tabs.empty()) continue;
        auto f = std::make_unique<DockFloat>();
        f->id = hash(hash(d.id, "float"), n->tabs[0].c_str());
        f->node = std::move(n);
        f->r = {clampf(q.x, -FAR_AWAY, FAR_AWAY), clampf(q.y, -FAR_AWAY, FAR_AWAY), clampf(q.w, 200, 8000), clampf(q.h, 120, 8000)};
        f->outside = outside;
        floats.push_back(std::move(f));
    }
    if (!r.ok || *r.p) return false;
    d.root = std::move(root);
    d.floats = std::move(floats);
    if (!r.center) { bool first = true; leaves(*d.root, [&](Node& n) { if (first) n.center = true; first = false; }); }
    prune(d.root);
    return true;
}

// ---- layout and drawing ----------------------------------------------------------------

static bool shown(Dock& d, Node& n) {
    if (n.a) { bool a = shown(d, *n.a), b = shown(d, *n.b); return n.shown = a || b; }
    n.shown = false;
    for (auto& t : n.tabs) if (alive(d, t)) n.shown = true;
    if (n.shown && !alive(d, n.active)) for (auto& t : n.tabs) if (alive(d, t)) { n.active = t; break; }
    return n.shown;
}
static void layout(Dock& d, Node& n, const Rect& r, u64 id) {
    n.r = r;
    if (!n.a) return;
    if (!n.a->shown || !n.b->shown) { layout(d, n.a->shown ? *n.a : *n.b, r, hash(id, n.a->shown ? "a" : "b")); return; }
    float len = n.vertical ? r.h : r.w, room = std::max(1.f, len - GAP), least = std::min(90.f, room * .45f);
    Rect bar = n.vertical ? Rect{r.x, r.y + room * n.ratio, r.w, GAP} : Rect{r.x + room * n.ratio, r.y, GAP, r.h};
    Hit h = d.drag.empty() ? hit(id, bar, false) : Hit();
    if (h.held) {
        float want = clampf(((n.vertical ? g->my - r.y : g->mx - r.x) - GAP * .5f) / room, least / room, 1 - least / room);
        if (want != n.ratio) { n.ratio = want; d.dirty = true; g->animating = true; }
    }
    if (h.hover || h.held) g->cursor = n.vertical ? 4 : 3;
    float a = clampf(room * n.ratio, least, room - least), v = anim(id, 0, h.held ? 1.f : h.hover ? .7f : 0.f);
    if (v > 0) rect(n.vertical ? Rect{bar.cx() - 22, bar.cy() - 1.5f, 44, 3} : Rect{bar.cx() - 1.5f, bar.cy() - 22, 3, 44}, 1.5f, fade(T(MG_COL_ACCENT), v));
    Rect ra = n.vertical ? Rect{r.x, r.y, r.w, a} : Rect{r.x, r.y, a, r.h};
    Rect rb = n.vertical ? Rect{r.x, r.y + a + GAP, r.w, r.h - a - GAP} : Rect{r.x + a + GAP, r.y, r.w - a - GAP, r.h};
    layout(d, *n.a, ra, hash(id, "a"));
    layout(d, *n.b, rb, hash(id, "b"));
}

// Background and tab strip of one group.
static void draw_group(Dock& d, Node& n, bool floating, bool outside = false) {
    Rect r = n.r;
    float rd = M(MG_METRIC_CARD_RADIUS), fs = M(MG_METRIC_FONT_SIZE);
    if (floating) {
        if (!outside) shadow(r, rd, 26, T(MG_COL_SHADOW));
        Col bg = T(MG_COL_WINDOW); bg.a = 1;
        rect(r, rd, bg);
    }
    panel(r, rd, T(MG_COL_CARD), T(MG_COL_BORDER));
    rect({r.x + 1, r.y + STRIP - 1, r.w - 2, 1}, 0, T(MG_COL_BORDER));
    float total = 0;
    std::vector<std::pair<std::string, float>> tabs;
    for (auto& t : n.tabs) {
        if (!alive(d, t)) continue;
        const DockPanel& p = d.panels[t];
        float w = text_w(t.c_str(), label_end(t.c_str()), fs, 0) + 22 + (has_icon(p.icon.c_str()) ? 20 : 0) + (p.closable ? 18 : 0);
        tabs.push_back({t, w});
        total += w + 2;
    }
    float squeeze = total > r.w - 10 ? std::max(.05f, (r.w - 10) / total) : 1, x = r.x + 5;
    clip_push({r.x, r.y, r.w, STRIP});
    n.slots.clear();
    for (auto& q : tabs) {
        const DockPanel& p = d.panels[q.first];
        bool on = n.active == q.first, moving = d.drag == q.first;
        Rect c{x, r.y + 5, q.second * squeeze, STRIP - 10};
        n.slots.push_back(c);
        u64 id = hash(hash(d.id, "tab"), q.first.c_str());
        Rect cross{c.r() - 21, c.cy() - 9, 18, 18};
        bool closing = false;
        if (p.closable && c.w > 44) {
            Hit hc = hit(hash(id, "close"), cross, false);
            if (hc.click) { d.closing = q.first; closing = true; }
            if (hc.hover || on || mouse_in(c)) icon("x", cross.cx(), cross.cy(), 11, hc.hover ? T(MG_COL_TEXT) : T(MG_COL_TEXT_FAINT));
        }
        Hit h = closing || (p.closable && c.w > 44 && cross.has(g->mx, g->my) && g->active != id) ? Hit() : hit(id, c);
        if (h.held && g->pressed[0]) { d.grabX = g->mx; d.grabY = g->my; }
        if (h.held && d.drag.empty() && fabsf(g->mx - d.grabX) + fabsf(g->my - d.grabY) > 7) d.drag = q.first;
        if (h.click && !on && d.drag.empty()) { n.active = q.first; d.dirty = true; }
        float s = anim(id, 0, on ? 1.f : 0.f), hv = anim(id, 1, h.hover ? 1.f : 0.f), fr = M(MG_METRIC_FIELD_RADIUS);
        if (s + hv > 0) rect(c, fr, fade(T(MG_COL_TEXT), std::max(.07f * s, .04f * hv)));
        if (s > 0) rect({c.cx() - (c.w * .5f - 9) * s, r.y + STRIP - 2.5f, std::max(0.f, c.w - 18) * s, 2.5f}, 1.2f, fade(T(MG_COL_ACCENT), s));
        Col tc = mix(T(MG_COL_TEXT_DIM), T(MG_COL_TEXT), std::max(s, hv * .7f));
        if (moving) tc = fade(tc, .4f);
        float tx = c.x + 11;
        if (has_icon(p.icon.c_str())) { icon(p.icon.c_str(), tx + 6, c.cy(), 14, fade(mix(T(MG_COL_TEXT_DIM), T(MG_COL_ACCENT2), s), moving ? .4f : 1.f)); tx += 20; }
        text_fit(tx, c.cy(), std::max(0.f, c.r() - tx - (p.closable ? 20 : 6)), fs, 0, tc, q.first.c_str(), label_end(q.first.c_str()));
        focus_ring(h, c, fr);
        x += c.w + 2;
    }
    clip_pop();
}

struct Drop { Node* at = nullptr; bool edge = false; int side = -1; int index = -1; Rect show; };

static Rect half(const Rect& r, int side, float k) {
    switch (side) {
    case MG_DOCK_LEFT: return {r.x, r.y, r.w * k, r.h};
    case MG_DOCK_RIGHT: return {r.r() - r.w * k, r.y, r.w * k, r.h};
    case MG_DOCK_TOP: return {r.x, r.y, r.w, r.h * k};
    case MG_DOCK_BOTTOM: return {r.x, r.b() - r.h * k, r.w, r.h * k};
    default: return r;
    }
}
// Shows where the dragged panel can go and returns the spot under the mouse.
static Drop drop_targets(Dock& d) {
    Drop o;
    Node* over = nullptr;
    bool inFloat = false;
    // The front-most floating panel under the mouse wins.
    for (size_t i = g->windows.size(); i-- > 0 && !over;)
        for (auto& f : d.floats) if (f->id == g->windows[i]->id && f->node->shown && f->r.has(g->mx, g->my)) { over = f->node.get(); inFloat = true; }
    if (!over) leaves(*d.root, [&](Node& n) { if (n.shown && n.r.has(g->mx, g->my)) over = &n; });
    const float s = 34, step = 40;
    Node* source = find_leaf(d, d.drag);
    auto spot = [&](float cx, float cy, int side, Node* at, bool edge, const Rect& show) {
        Rect b{cx - s / 2, cy - s / 2, s, s};
        bool hot = b.has(g->mx, g->my);
        if (hot) { o.at = at; o.edge = edge; o.side = side; o.show = show; }
        Col bg = mix(T(MG_COL_WINDOW), T(MG_COL_TEXT), .06f); bg.a = .96f;
        shadow(b, 8, 10, T(MG_COL_SHADOW));
        panel(b, 8, hot ? T(MG_COL_ACCENT) : bg, hot ? T(MG_COL_ACCENT2) : T(MG_COL_BORDER));
        Rect q = b.inset(9);
        Col line = hot ? T(MG_COL_ON_ACCENT) : T(MG_COL_TEXT_DIM);
        border(q, 3, 1.4f, line);
        rect(half(q, side, .5f), 3, fade(line, side == MG_DOCK_CENTER ? .45f : .9f));
    };
    if (over) {
        Rect r = over->r;
        if (Rect{r.x, r.y, r.w, STRIP}.has(g->mx, g->my)) {
            o.at = over; o.side = MG_DOCK_CENTER; o.index = 0;
            float x = r.x + 5;
            for (auto& c : over->slots) { if (g->mx > c.cx()) { o.index++; x = c.r() + 1; } }
            o.show = {x - 1.5f, r.y + 5, 3, STRIP - 10};
        } else if (!(over == source && over->tabs.size() == 1)) {
            float cx = r.cx(), cy = r.cy() + STRIP * .4f;
            spot(cx, cy, MG_DOCK_CENTER, over, false, r);
            if (!inFloat) {
                spot(cx - step, cy, MG_DOCK_LEFT, over, false, half(r, MG_DOCK_LEFT, .5f));
                spot(cx + step, cy, MG_DOCK_RIGHT, over, false, half(r, MG_DOCK_RIGHT, .5f));
                spot(cx, cy - step, MG_DOCK_TOP, over, false, half(r, MG_DOCK_TOP, .5f));
                spot(cx, cy + step, MG_DOCK_BOTTOM, over, false, half(r, MG_DOCK_BOTTOM, .5f));
            }
        }
    }
    if (d.root->shown) {
        const Rect& r = d.r;
        spot(r.x + 24, r.cy(), MG_DOCK_LEFT, d.root.get(), true, half(r, MG_DOCK_LEFT, .25f));
        spot(r.r() - 24, r.cy(), MG_DOCK_RIGHT, d.root.get(), true, half(r, MG_DOCK_RIGHT, .25f));
        spot(r.cx(), r.y + 24, MG_DOCK_TOP, d.root.get(), true, half(r, MG_DOCK_TOP, .25f));
        spot(r.cx(), r.b() - 24, MG_DOCK_BOTTOM, d.root.get(), true, half(r, MG_DOCK_BOTTOM, .25f));
    } else if (!inFloat) spot(d.r.cx(), d.r.cy(), MG_DOCK_CENTER, d.root.get(), true, d.r);
    return o;
}
static void drop(Dock& d, const Drop& o) {
    const std::string t = d.drag, mark = "\x01" + t;
    Node* from = find_leaf(d, t);
    if (!from) return;
    if (!o.at) { // not on a target: becomes, or moves as, a floating panel
        Rect r = from->r;
        bool alone = false;
        for (auto& f : d.floats) alone = alone || (f->node.get() == from && from->tabs.size() == 1);
        if (!alone) { r.w = clampf(r.w, 240, 460); r.h = clampf(r.h, 180, 380); }
        remove_tab(d, t);
        r.x = floorf(g->mx - 60); r.y = floorf(g->my - 16);
        add_float(d, t, r, g->outOn && (d.outside || leaves_app(r)));
        return;
    }
    if (o.at == from && from->tabs.size() == 1) return;
    // Insert first and remove second, so the target cannot vanish in between.
    if (o.side == MG_DOCK_CENTER && !o.at->a) {
        auto& v = o.at->tabs;
        size_t pos = v.size();
        if (o.index >= 0) { // the index counts visible tabs only
            int seen = 0;
            for (pos = 0; pos < v.size() && seen < o.index; pos++) if (alive(d, v[pos])) seen++;
        }
        v.insert(v.begin() + (long)std::min(pos, v.size()), mark);
        o.at->active = mark;
    } else if (o.side == MG_DOCK_CENTER) leaves(*o.at, [&](Node& n) { if (n.center) { n.tabs.push_back(mark); n.active = mark; } });
    else split(*o.at, new_leaf(mark), o.side, o.edge ? .25f : .5f);
    remove_tab(d, t);
    every_leaf(d, [&](Node& n) { for (auto& q : n.tabs) if (q == mark) q = t; if (n.active == mark) n.active = t; });
}

static void place_new(Dock& d, const std::string& t, int side, float size) {
    size = size > 0 && size < 1 ? size : side == MG_DOCK_BELOW ? .5f : .25f;
    if (side == MG_DOCK_FLOAT || side == MG_DOCK_OUTSIDE) {
        float k = 30.f * d.floats.size();
        bool out = g->outOn && (side == MG_DOCK_OUTSIDE || d.outside);
        // Next to the app. If there is no room, keep_reachable moves it onto the monitor.
        add_float(d, t, out ? Rect{g->w + 16 + k, 40 + k, 340, 380} : Rect{d.r.cx() - 160 + k, d.r.cy() - 120 + k, 320, 240}, out);
        return;
    }
    Node* at = nullptr;
    if (side == MG_DOCK_BELOW) {
        at = d.previous.empty() ? nullptr : find_leaf(d, d.previous);
        if (at) for (auto& f : d.floats) if (f->node.get() == at) at = nullptr;
        if (at) { split(*at, new_leaf(t), MG_DOCK_BOTTOM, size); return; }
        side = MG_DOCK_CENTER;
    }
    if (side < MG_DOCK_LEFT || side > MG_DOCK_BOTTOM) leaves(*d.root, [&](Node& n) { if (n.center) at = &n; });
    else leaves(*d.root, [&](Node& n) { if (n.side == side && !at) at = &n; });
    if (at) { at->tabs.push_back(t); if (at->active.empty()) at->active = t; }
    else split(*d.root, new_leaf(t, side), side, size);
}
static void reset(Dock& d) {
    d.root = std::make_unique<Node>();
    d.root->center = true;
    d.floats.clear();
    d.drag.clear();
    d.previous.clear();
    d.dirty = true;
}

static void float_end() {
    DockRun& run = g->docks.back();
    Layer l = run.saved;
    g->clips.resize(l.clips);
    g->lay.resize(l.layouts);
    g->layer = l.layer; g->dl = l.dl; g->alpha = l.alpha; g->outside = l.outside;
    run.floating = false;
}
void dock_recover() {
    while (!g->docks.empty()) { if (g->docks.back().open) mg_dock_panel_end(); mg_dock_end(); }
}

} // namespace mg

using namespace mg;
extern "C" {

void mg_dock_begin(const char* label, float height) {
    if (!g || g->lay.empty()) return;
    if (height <= 0) height = std::max(120.f, top().bottom - top().y);
    u64 id = widget_id(label);
    auto& slot = g->dockspaces[id];
    if (!slot) { slot = std::make_unique<Dock>(); slot->id = id; slot->label = label ? label : ""; reset(*slot); slot->saved = write_dock(*slot); }
    Dock& d = *slot;
    if (persist(id, 's', 0, nullptr, &d.saved) && !read_dock(d, d.saved)) { reset(d); d.saved = write_dock(d); }
    d.r = alloc(0, height);
    d.last = d.frame; // panels shown in the previous frame of this dock are the live ones
    d.frame = g->frame;
    d.previous.clear();
    d.owner = g->layer;
    d.outside = g->outside;
    g->docks.push_back({&d, false, false, {}});
    id_push(label);
    shown(d, *d.root);
    for (auto& f : d.floats) shown(d, *f->node);
    if (d.root->shown) layout(d, *d.root, d.r, hash(id, "split"));
    leaves(*d.root, [&](Node& n) { if (n.shown) draw_group(d, n, false); });
}
int mg_dock_panel_begin(const char* title, const char* ic, int* open, int side, float size) {
    if (!g || g->docks.empty() || g->docks.back().open || !title || !*title) return 0;
    Dock& d = *g->docks.back().dock;
    std::string t = title;
    if (t[0] == '\x01') t[0] = ' ';
    if (open && d.closing == t) { *open = 0; d.closing.clear(); }
    if (open && !*open) return 0;
    Node* n = find_leaf(d, t);
    if (!n) { place_new(d, t, side, size); n = find_leaf(d, t); d.dirty = true; g->animating = true; }
    DockPanel& p = d.panels[t];
    if (p.frame == g->frame) return 0; // the same title twice
    bool was = p.frame >= d.last && p.frame >= 0;
    p.frame = g->frame; p.icon = ic ? ic : ""; p.closable = open != nullptr;
    d.previous = t;
    if (!was || !n || n->active != t || !n->shown) { g->animating = g->animating || !was; return 0; }
    DockRun& run = g->docks.back();
    DockFloat* f = nullptr;
    for (auto& q : d.floats) if (q->node.get() == n) f = q.get();
    if (f) {
        Window* w = nullptr;
        for (auto& q : g->windows) if (q->id == f->id) w = q.get();
        if (!w) { g->windows.push_back(std::make_unique<Window>()); w = g->windows.back().get(); w->id = f->id; }
        w->owner = d.owner;
        run.floating = true;
        run.saved = {g->layer, g->dl, g->popLevel, g->alpha, false, g->clips.size(), g->lay.size(), g->ids.size(), g->outside};
        g->layer = f->id;
        g->dl = &w->dl;
        w->dl.clear();
        w->frame = g->frame;
        w->flags = 0;
        w->title = t.substr(0, (size_t)(label_end(t.c_str()) - t.c_str()));
        // Moved over the edge it leaves the app, and dropped completely inside it comes back.
        bool was_out = f->outside;
        if (!g->outOn) { if (was_out) bring_inside(f->r); f->outside = false; }
        else if (d.outside) f->outside = true;
        else if (f->outside && !g->down[0] && inside_app(f->r)) f->outside = false;
        if (was_out != f->outside) d.dirty = true;
        g->clips.push_back(f->outside ? everywhere() : app_rect());
        Rect grip{f->r.r() - 16, f->r.b() - 16, 16, 16};
        Hit hs = d.drag.empty() ? hit(hash(f->id, "size"), grip, false) : Hit();
        if (hs.hover || hs.held) g->cursor = 5;
        if (hs.held && g->pressed[0]) { d.grabX = f->r.r() - g->mx; d.grabY = f->r.b() - g->my; }
        else if (hs.held) { f->r.w = std::max(200.f, g->mx + d.grabX - f->r.x); f->r.h = std::max(120.f, g->my + d.grabY - f->r.y); d.dirty = true; }
        if (hs.held && !f->outside && leaves_app(f->r)) f->outside = true;
        if (f->outside) {
            f->r.w = std::min(f->r.w, 8000.f); f->r.h = std::min(f->r.h, 8000.f);
            if (!g->down[0]) keep_reachable(f->r);
        } else {
            f->r.w = std::min(f->r.w, std::max(200.f, g->w)); f->r.h = std::min(f->r.h, std::max(120.f, g->h));
            f->r.x = clampf(f->r.x, 60 - f->r.w, std::max(0.f, g->w - 60));
            f->r.y = clampf(f->r.y, 0, std::max(0.f, g->h - 40));
        }
        g->outside = w->outside = f->outside;
        w->r = n->r = f->r;
        draw_group(d, *n, true, f->outside);
        Hit hm = d.drag.empty() ? hit(hash(f->id, "move"), {f->r.x, f->r.y, f->r.w, STRIP}, false) : Hit(); // tabs were asked first
        if (hm.held && g->pressed[0]) { d.grabX = g->mx - f->r.x; d.grabY = g->my - f->r.y; }
        else if (hm.held) { f->r.x = g->mx - d.grabX; f->r.y = g->my - d.grabY; d.dirty = true; if (leaves_app(f->r)) f->outside = true; }
        for (int i = 0; i < 2; i++) line(f->r.r() - 6 - i * 4.f, f->r.b() - 4, f->r.r() - 4, f->r.b() - 6 - i * 4.f, 1.2f, T(MG_COL_TEXT_FAINT));
        n = f->node.get();
    }
    if (n->active != t) { if (run.floating) float_end(); return 0; } // its own tab strip just switched away
    run.open = true;
    id_push(title);
    scroll_begin(hash_id("dock"), {n->r.x + 1, n->r.y + STRIP, n->r.w - 2, std::max(1.f, n->r.h - STRIP - 1)}, 10, M(MG_METRIC_GAP) * .7f, false);
    return 1;
}
void mg_dock_panel_end(void) {
    if (!g || g->docks.empty() || !g->docks.back().open) return;
    scroll_end();
    id_pop();
    if (g->docks.back().floating) float_end();
    g->docks.back().open = false;
}
void mg_dock_end(void) {
    if (!g || g->docks.empty()) return;
    if (g->docks.back().open) mg_dock_panel_end();
    Dock& d = *g->docks.back().dock;
    g->docks.pop_back();
    id_pop();
    d.closing.clear();
    if (!d.drag.empty()) {
        g->animating = true;
        DrawList* dl = g->dl;
        float al = g->alpha;
        size_t clips = g->clips.size();
        g->dl = &g->every; g->alpha = 1; // the targets can be in any window
        g->clips.push_back(everywhere());
        // The preview glides from place to place, one frame behind so it stays under the buttons.
        u64 pid = hash(d.id, "preview");
        const float want[4] = {d.show.x, d.show.y, d.show.w, d.show.h};
        bool hot = d.show.w > 0;
        float at[4], on = anim(pid, 4, hot ? 1.f : 0.f, 22);
        for (int i = 0; i < 4; i++) at[i] = hot ? anim(pid, i, want[i], 26) : st(pid).a[i];
        if (on > 0) panel({at[0], at[1], at[2], at[3]}, M(MG_METRIC_CARD_RADIUS), fade(T(MG_COL_ACCENT), (at[2] < 8 ? .9f : .2f) * on), fade(T(MG_COL_ACCENT2), .8f * on));
        Drop o = drop_targets(d);
        d.show = o.at ? o.show : Rect();
        drag_tag(d.drag.c_str(), label_end(d.drag.c_str()));
        g->clips.resize(clips); g->dl = dl; g->alpha = al;
        bool cancel = take_key(256);
        if (cancel) g->active = 0;
        if (cancel || !g->down[0]) {
            if (!cancel) { drop(d, o); d.dirty = true; }
            d.drag.clear();
            d.show = Rect();
        }
    }
    if (d.dirty) { d.dirty = false; d.saved = write_dock(d); auto it = g->saved.find(d.id); if (it != g->saved.end()) it->second.v.s = d.saved; g->animating = true; }
}
// These find the dock by its name alone, so a toolbar elsewhere can call them too.
void mg_dock_reset(const char* label) {
    if (g && label) for (auto& q : g->dockspaces) if (q.second->label == label) reset(*q.second);
}
void mg_dock_show(const char* label, const char* title) {
    if (!g || !label || !title) return;
    for (auto& q : g->dockspaces)
        if (q.second->label == label)
            if (Node* n = find_leaf(*q.second, title)) { n->active = title; q.second->dirty = true; }
}
}
