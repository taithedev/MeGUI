// The zoomable canvas and what is built on it: the node editor. Also the curve editor and the timeline.
#include "internal.h"

using namespace mg;

namespace {

// ---- canvas ----------------------------------------------------------------------------

struct Canvas { u64 id; Rect view; float cz, z, ox, oy; float *x, *y, *zoom; bool nodes; };
std::vector<Canvas> canvases;

// Zoom moves in steps of an eighth of a doubling, so text is only drawn in a few sizes.
float snap_zoom(float z) { return powf(2, roundf(log2f(clampf(std::isfinite(z) ? z : 1, .25f, 4)) * 8) / 8); }

void grid(const Rect& whole, float ox, float oy, float s) {
    const Rect v = intersect(whole, g->clips.back());
    if (v.w <= 0 || v.h <= 0) return;
    float step = 24;
    while (step * g->cz < 11) step *= 4;
    for (int k = 0; k < 2; k++, step *= 4) {
        Col c = fade(T(MG_COL_TEXT), k ? .05f : .028f);
        float t = std::max(1.f, floorf(g->scale0)) / s;
        const float x0 = ox + ceilf((v.x - ox) / step) * step, y0 = oy + ceilf((v.y - oy) / step) * step;
        const int nx = (int)clampf((v.r() - x0) / step + 1, 0, 2000), ny = (int)clampf((v.b() - y0) / step + 1, 0, 2000);
        for (int i = 0; i < nx; i++) if (float x = x0 + (float)i * step; x < v.r()) rect({floorf(x * s) / s, v.y, t, v.h}, 0, c);
        for (int i = 0; i < ny; i++) if (float y = y0 + (float)i * step; y < v.b()) rect({v.x, floorf(y * s) / s, v.w, t}, 0, c);
    }
}

void canvas_open(u64 id, const Rect& view, float* x, float* y, float* zoom, bool nodes) {
    if (!std::isfinite(*x)) *x = 0;
    if (!std::isfinite(*y)) *y = 0;
    *zoom = snap_zoom(*zoom);
    Canvas c{id, view, g->cz, *zoom, 0, 0, x, y, zoom, nodes};
    clip_push(view);
    Rect q = g->clips.back();
    float z = c.z;
    view_zoom(c.cz * z);
    c.ox = floorf((view.x / z - *x) * g->scale + .5f) / g->scale; // whole pixels keep text sharp
    c.oy = floorf((view.y / z - *y) * g->scale + .5f) / g->scale;
    g->clips.push_back({q.x / z, q.y / z, q.w / z, q.h / z});
    lay_push(Flow::V, {c.ox, c.oy, view.w / z, view.h / z}, M(MG_METRIC_GAP));
    canvases.push_back(c);
    grid({view.x / z, view.y / z, view.w / z, view.h / z}, c.ox, c.oy, g->scale);
}
void canvas_shut() {
    Canvas c = canvases.back();
    canvases.pop_back();
    lay_pop();
    g->clips.pop_back();
    if (g->hasJump) { Rect& j = g->jump; j = {j.x * c.z, j.y * c.z, j.w * c.z, j.h * c.z}; }
    view_zoom(c.cz);
    bool over = mouse_in(c.view);
    if (over && g->wheel != 0) {
        State& s = st(hash(c.id, "zoom")); // slow wheels add up
        s.a[0] += clampf(g->wheel, -3, 3) * 1.5f;
        int n = (int)s.a[0];
        s.a[0] -= n;
        float z = snap_zoom(c.z * powf(2, n / 8.f)), wx = *c.x + (g->mx - c.view.x) / c.z, wy = *c.y + (g->my - c.view.y) / c.z;
        if (z != c.z) { *c.zoom = z; *c.x = wx - (g->mx - c.view.x) / z; *c.y = wy - (g->my - c.view.y) / z; }
        g->wheel = 0;
        g->animating = true;
    }
    for (int b = 0; b < 3; b += 2) {
        if (b == 0 && c.nodes && !(g->mods & 4)) continue;
        int cur = g->cursor;
        Hit h = hit(hash(c.id, b ? "pan" : "drag"), c.view, false, b);
        g->cursor = cur;
        if (h.held && !g->pressed[b]) { *c.x -= (g->mx - g->pmx / c.cz) / c.z; *c.y -= (g->my - g->pmy / c.cz) / c.z; g->animating = true; }
    }
    clip_pop();
    set_last(c.id, c.view, over && g->active == 0);
}

// ---- nodes --------------------------------------------------------------------------------

struct Node { Rect r; int z = 0, frame = -1; bool sel = false; DrawList dl; };
struct Pin { float x = 0, y = 0; Col c; bool out = false; int node = 0, frame = -1; };
struct Link { int id, a, b; };
struct Graph {
    float x = -40, y = -40, zoom = 1;
    std::unordered_map<int, Node> nodes;
    std::unordered_map<int, Pin> pins;
    std::vector<Link> links, old; // old: those of the last frame, for the pins
    std::vector<int> killNodes, killLinks;
    int killFrame = 0, order = 0, used = 0;
    int hot = 0; bool hasHot = false, focused = false, moving = false, miniOn = false;
    int from = 0; bool wiring = false;
    int link = 0; bool hasLink = false; // selected
    bool box = false; float bx = 0, by = 0;
    float dx = 0, dy = 0;
    Rect mini;
};
std::unordered_map<u64, std::unique_ptr<Graph>> graphs;
Graph* gr = nullptr;     // open now
Graph* seen = nullptr;   // the last one, for questions after the end
DrawList* under = nullptr;
int current = 0; u64 nodeKey = 0; Rect head; size_t back = 0; bool inNode = false; std::string headText, headIcon;

bool take(std::vector<int>& v, int id) {
    auto it = std::find(v.begin(), v.end(), id);
    if (it == v.end()) return false;
    v.erase(it);
    return true;
}
void wire(float ax, float ay, float bx, float by, Col a, Col b, float t) {
    float k = std::max(30.f, std::min(140.f, fabsf(bx - ax) * .5f + fabsf(by - ay) * .12f)), x = ax, y = ay;
    int n = std::max(8, std::min(36, (int)((fabsf(bx - ax) + fabsf(by - ay)) * g->cz / 12)));
    for (int i = 1; i <= n; i++) {
        float q = (float)i / n, u = 1 - q, w0 = u * u * u, w1 = 3 * u * u * q, w2 = 3 * u * q * q, w3 = q * q * q;
        float X = w0 * ax + w1 * (ax + k) + w2 * (bx - k) + w3 * bx, Y = (w0 + w1) * ay + (w2 + w3) * by;
        line(x, y, X, Y, t, mix(a, b, q));
        x = X; y = Y;
    }
}
float wire_distance(float ax, float ay, float bx, float by, float mx, float my) {
    float k = std::max(30.f, std::min(140.f, fabsf(bx - ax) * .5f + fabsf(by - ay) * .12f)), x = ax, y = ay, best = 1e30f;
    for (int i = 1; i <= 24; i++) {
        float q = i / 24.f, u = 1 - q, w0 = u * u * u, w1 = 3 * u * u * q, w2 = 3 * u * q * q, w3 = q * q * q;
        float X = w0 * ax + w1 * (ax + k) + w2 * (bx - k) + w3 * bx, Y = (w0 + w1) * ay + (w2 + w3) * by;
        float dx = X - x, dy = Y - y, l = dx * dx + dy * dy, t = l > 0 ? clampf(((mx - x) * dx + (my - y) * dy) / l, 0, 1) : 0;
        float ex = mx - x - dx * t, ey = my - y - dy * t;
        best = std::min(best, ex * ex + ey * ey);
        x = X; y = Y;
    }
    return sqrtf(best);
}
void pin(int id, const char* label, mg_color_t color, bool out) {
    if (!gr || !inNode) return;
    Rect r = alloc(0, 22);
    Pin& p = gr->pins[id];
    p.c = color ? hex(color) : T(MG_COL_ACCENT2);
    p.out = out; p.node = current; p.frame = g->frame;
    p.x = out ? head.r() : head.x; p.y = r.cy();
    float fs = fsz() - 1;
    const char* e = label_end(label);
    if (label && e != label) {
        float w = std::min(r.w, text_w(label, e, fs, 0));
        text_fit(out ? r.r() - w : r.x, r.cy(), r.w, fs, 0, T(MG_COL_TEXT_DIM), label, e);
    }
    char b[24];
    snprintf(b, sizeof b, "pin%d", id);
    Hit h = hit(hash(nodeKey, b), {p.x - 11, p.y - 11, 22, 22}, false);
    if (h.held && g->pressed[0]) {
        gr->wiring = true;
        gr->from = id;
        if (!out) for (auto& l : gr->old) if (l.b == id) { gr->from = l.a; gr->killLinks.push_back(l.id); gr->killFrame = g->frame; break; } // pull the wire off
    }
    bool on = false;
    for (auto& l : gr->old) on = on || l.a == id || l.b == id;
    float dx = g->mx - p.x, dy = g->my - p.y;
    bool aim = gr->wiring && gr->from != id && dx * dx + dy * dy < 16 * 16;
    float v = anim(hash(nodeKey, b), 0, h.hover || h.held || aim ? 1.f : 0.f);
    if (v > 0) shadow({p.x - 5, p.y - 5, 10, 10}, 5, 9, fade(p.c, .7f * v));
    Col bg = T(MG_COL_WINDOW); bg.a = 1;
    circle(p.x, p.y, 6 + v, bg);
    circle(p.x, p.y, 4.6f + v, p.c);
    if (!on) circle(p.x, p.y, 2.4f + v * .5f, bg);
}

} // namespace

namespace mg {
void views_clear() { canvases.clear(); graphs.clear(); gr = seen = nullptr; inNode = false; }
void views_frame() { // a frame that ended early leaves nothing open
    canvases.clear(); gr = nullptr; inNode = false;
    if (graphs.size() > 32) for (auto it = graphs.begin(); it != graphs.end();) it = it->second->used < g->frame - 3600 ? graphs.erase(it) : std::next(it);
}
}

extern "C" {

void mg_canvas_begin(const char* id, float h, float* x, float* y, float* zoom) {
    Opening scope(Sc::Canvas);
    if (!g || g->lay.empty() || !x || !y || !zoom || canvases.size() >= 4) return;
    if (h <= 0) h = std::max(80.f, top().bottom - top().y);
    u64 i = widget_id(id);
    Rect r = alloc(0, h);
    panel(r, M(MG_METRIC_FIELD_RADIUS), fade(T(MG_COL_FIELD), .5f), T(MG_COL_BORDER));
    canvas_open(i, r.inset(1), x, y, zoom, false);
}
void mg_canvas_item(float x, float y, float width) {
    if (!g || canvases.empty()) return;
    const Canvas& c = canvases.back();
    Layout& l = top();
    l.x = l.x0 = c.ox + x; l.y = c.oy + y; l.w = width > 0 ? width : 200;
}
void mg_canvas_point(float x, float y, float* sx, float* sy) {
    bool on = g && !canvases.empty();
    if (sx) *sx = on ? canvases.back().ox + x : x;
    if (sy) *sy = on ? canvases.back().oy + y : y;
}
void mg_canvas_mouse(float* x, float* y) {
    bool on = g && !canvases.empty();
    if (x) *x = !g ? 0 : on ? g->mx - canvases.back().ox : g->mx;
    if (y) *y = !g ? 0 : on ? g->my - canvases.back().oy : g->my;
}
void mg_canvas_end(void) { if (!close_scope(Sc::Canvas)) return; if (g && !canvases.empty() && !canvases.back().nodes) canvas_shut(); }

void mg_nodes_begin(const char* id, float h) {
    Opening scope(Sc::Nodes);
    if (!g || g->lay.empty() || gr || canvases.size() >= 4) return;
    if (h <= 0) h = std::max(80.f, top().bottom - top().y);
    u64 i = widget_id(id);
    auto& slot = graphs[i];
    if (!slot) slot = std::make_unique<Graph>();
    gr = seen = slot.get();
    gr->used = g->frame;
    if (g->frame - gr->killFrame > 2) { gr->killNodes.clear(); gr->killLinks.clear(); }
    Rect r = alloc(0, h);
    panel(r, M(MG_METRIC_FIELD_RADIUS), fade(T(MG_COL_FIELD), .5f), T(MG_COL_BORDER));
    gr->dx = gr->dy = 0;
    if (!g->down[0]) gr->moving = false;
    if (gr->moving && !g->pressed[0]) { gr->dx = (g->mx - g->pmx / g->cz) / gr->zoom; gr->dy = (g->my - g->pmy / g->cz) / gr->zoom; g->animating = true; }
    Rect v = r.inset(1);
    bool mini = gr->miniOn && gr->mini.has(g->mx, g->my);
    under = g->dl;
    canvas_open(i, v, &gr->x, &gr->y, &gr->zoom, true);
    // Only the node on top reacts to the mouse.
    const Canvas& c = canvases.back();
    gr->hasHot = false;
    int z = -1;
    float mx = g->mx - c.ox, my = g->my - c.oy;
    for (int pass = 0; pass < 2 && !gr->hasHot && !mini; pass++) // pins stick out a little
        for (auto& n : gr->nodes) if (n.second.frame == g->frame - 1 && n.second.z > z) {
            Rect q = n.second.r;
            if (pass) q = {q.x - 12, q.y, q.w + 24, q.h};
            if (q.has(mx, my)) { gr->hasHot = true; gr->hot = n.first; z = n.second.z; }
        }
    if (mini || (g->mods & 4)) { gr->hasHot = false; g->block = true; }
    gr->old.swap(gr->links);
    gr->links.clear();
}
void mg_node_begin(int id, const char* title, const char* ic, float* x, float* y, float width) {
    if (!x || !y || !within(Sc::Nodes) || !gr || inNode) return;
    Opening scope(Sc::Node);
    inNode = true;
    current = id;
    headText = title ? title : ""; headIcon = ic ? ic : "";
    char b[24];
    snprintf(b, sizeof b, "node%d", id);
    nodeKey = widget_id(b);
    float pos[2] = {std::isfinite(*x) ? *x : 0, std::isfinite(*y) ? *y : 0};
    persist(nodeKey, 'f', 2, pos, nullptr);
    Node& n = gr->nodes[id];
    if (n.frame < 0) n.z = ++gr->order;
    if (n.sel) { pos[0] += gr->dx; pos[1] += gr->dy; }
    persist(nodeKey, 'f', 2, pos, nullptr);
    *x = pos[0]; *y = pos[1];
    n.frame = g->frame;
    n.dl.clear();
    g->dl = &n.dl;
    g->block = !(gr->hasHot && gr->hot == id);
    const Canvas& c = canvases.back();
    float s = g->scale;
    head = {floorf((c.ox + *x) * s + .5f) / s, floorf((c.oy + *y) * s + .5f) / s, width > 0 ? width : 190, 34};
    back = placeholder();
    id_push(b);
    lay_push(Flow::V, {head.x + 14, head.b() + 7, head.w - 28, 0}, 5);
}
void mg_node_input(int id, const char* label, mg_color_t color) { pin(id, label, color, false); }
void mg_node_output(int id, const char* label, mg_color_t color) { pin(id, label, color, true); }
int mg_node_end(void) {
    if (!close_scope(Sc::Node)) return 0;
    if (!gr || !inNode) return 0;
    inNode = false;
    Node& n = gr->nodes[current];
    float h = std::max(head.h + 12, top().y - top().gap - head.y + 12);
    lay_pop();
    id_pop();
    Rect r{head.x, head.y, head.w, h};
    const Canvas& c = canvases.back();
    n.r = {r.x - c.ox, r.y - c.oy, r.w, r.h};
    int cur = g->cursor;
    Hit k = hit(nodeKey, r, false);
    g->cursor = cur;
    if (k.held && g->pressed[0]) {
        bool add = (g->mods & (1 | 2 | 8)) != 0;
        if (add && n.sel) n.sel = false;
        else { if (!add && !n.sel) for (auto& q : gr->nodes) q.second.sel = false; n.sel = true; }
        n.z = ++gr->order;
        gr->moving = n.sel; gr->focused = true; gr->hasLink = false;
    }
    if (g->pressed[1] && k.hover && !n.sel) { for (auto& q : gr->nodes) q.second.sel = false; n.sel = true; }
    // The pins were drawn inside, so the box goes into the slot reserved before them.
    float rd = std::min(12.f, M(MG_METRIC_CARD_RADIUS)), v = anim(nodeKey, 0, n.sel ? 1.f : 0.f), hv = anim(nodeKey, 1, k.hover ? 1.f : 0.f);
    Col bg = mix(T(MG_COL_WINDOW), T(MG_COL_FIELD), .45f); bg.a = 1;
    auto& d = n.dl.v;
    size_t from = d.size();
    shadow({r.x, r.y + 3, r.w, r.h}, rd, 16, T(MG_COL_SHADOW));
    if (v > 0) shadow(r, rd, 12, fade(T(MG_COL_ACCENT), .55f * v * std::max(.4f, M(MG_METRIC_GLOW))));
    panel(r, rd, bg, mix(mix(T(MG_COL_BORDER), T(MG_COL_TEXT), .1f + .15f * hv), T(MG_COL_ACCENT), v));
    rect({head.x + 1, head.y + 1, head.w - 2, head.h - 2}, rd - 1, fade(T(MG_COL_ACCENT), .13f + .08f * v), C_TL | C_TR);
    float tx = head.x + 13;
    if (has_icon(headIcon.c_str())) { icon(headIcon.c_str(), tx + 7, head.cy(), 14, T(MG_COL_ACCENT2)); tx += 23; }
    text_fit(tx, head.cy(), head.r() - tx - 10, fsz(), 1, T(MG_COL_TEXT), headText.c_str(), label_end(headText.c_str()));
    if (d.size() > from) {
        std::vector<Inst> box(d.begin() + (long)from, d.end());
        d.resize(from);
        d.erase(d.begin() + (long)back);
        d.insert(d.begin() + (long)back, box.begin(), box.end());
        // Commands start later by as much as was put in front of them.
        for (auto& q : n.dl.cmds) if (q.start > (int)back) q.start += (int)box.size() - 1;
    }
    g->dl = under;
    g->block = (g->mods & 4) != 0 || (gr->miniOn && gr->mini.has(g->mx * g->cz, g->my * g->cz));
    set_last(nodeKey, r, k.hover);
    return take(gr->killNodes, current);
}
int mg_node_link(int id, int from, int to) {
    if (!gr) return 0;
    if (take(gr->killLinks, id)) { if (gr->hasLink && gr->link == id) gr->hasLink = false; return 1; }
    gr->links.push_back({id, from, to});
    return 0;
}
int mg_node_selected(int id) {
    if (!g || !seen) return 0;
    auto it = seen->nodes.find(id);
    return it != seen->nodes.end() && it->second.sel;
}
int mg_nodes_end(int* from, int* to) {
    if (!close_scope(Sc::Nodes)) return 0;
    if (!gr) return 0;
    if (inNode) mg_node_end();
    Graph& q = *gr;
    const Canvas c = canvases.back();
    int made = 0;
    auto live = [&](int id) -> Pin* { auto it = q.pins.find(id); return it != q.pins.end() && it->second.frame == g->frame ? &it->second : nullptr; };

    // Wires go under the nodes.
    bool free_ = !q.hasHot && !g->block && mouse_in({c.view.x / c.z, c.view.y / c.z, c.view.w / c.z, c.view.h / c.z});
    int near_ = -1;
    float best = 7 / c.z;
    if (free_ && !q.wiring && !q.box && g->active == 0)
        for (size_t i = 0; i < q.links.size(); i++) {
            Pin *a = live(q.links[i].a), *b = live(q.links[i].b);
            if (!a || !b) continue;
            float d = wire_distance(a->x, a->y, b->x, b->y, g->mx, g->my);
            if (d < best) { best = d; near_ = (int)i; }
        }
    for (size_t i = 0; i < q.links.size(); i++) {
        Pin *a = live(q.links[i].a), *b = live(q.links[i].b);
        if (!a || !b) continue;
        bool on = q.hasLink && q.link == q.links[i].id;
        if (on || (int)i == near_) wire(a->x, a->y, b->x, b->y, fade(T(MG_COL_TEXT), .25f), fade(T(MG_COL_TEXT), .25f), 7);
        wire(a->x, a->y, b->x, b->y, a->c, b->c, on ? 3.4f : 2.4f);
    }
    std::vector<Node*> order;
    for (auto it = q.nodes.begin(); it != q.nodes.end();) {
        if (it->second.frame < g->frame - 600) { it = q.nodes.erase(it); continue; }
        if (it->second.frame == g->frame) order.push_back(&it->second); else it->second.sel = false;
        ++it;
    }
    std::sort(order.begin(), order.end(), [](Node* a, Node* b) { return a->z < b->z; });
    for (Node* n : order) append_list(*g->dl, n->dl);
    for (auto it = q.pins.begin(); it != q.pins.end();) it = it->second.frame < g->frame - 600 ? q.pins.erase(it) : std::next(it);

    // Pulling a new wire.
    if (q.wiring) {
        g->animating = true;
        Pin* a = live(q.from);
        Pin* hit_ = nullptr;
        int hid = 0;
        float d2 = 18 * 18;
        if (a) for (auto& p : q.pins) {
            if (p.second.frame != g->frame || p.second.out == a->out || p.second.node == a->node) continue;
            float dx = g->mx - p.second.x, dy = g->my - p.second.y;
            if (dx * dx + dy * dy < d2) { d2 = dx * dx + dy * dy; hit_ = &p.second; hid = p.first; }
        }
        if (a) {
            float ex = hit_ ? hit_->x : g->mx, ey = hit_ ? hit_->y : g->my;
            Col e = hit_ ? hit_->c : a->c;
            if (a->out) wire(a->x, a->y, ex, ey, a->c, e, 2.6f); else wire(ex, ey, a->x, a->y, e, a->c, 2.6f);
        }
        if (!g->down[0]) {
            q.wiring = false;
            if (a && hit_) {
                int f = a->out ? q.from : hid, t = a->out ? hid : q.from;
                bool had = false;
                for (auto& l : q.links) had = had || (l.a == f && l.b == t);
                if (!had) { made = 1; if (from) *from = f; if (to) *to = t; }
            }
        }
    }

    // Selecting on the empty part.
    if (free_ && g->active == 0 && g->pressed[0] && !g->pressClaimed && near_ >= 0) {
        q.hasLink = true; q.link = q.links[(size_t)near_].id; q.focused = true; g->pressClaimed = true;
        for (auto& n : q.nodes) n.second.sel = false;
    } else if (!g->block) {
        int cur = g->cursor;
        Hit h = hit(hash(c.id, "box"), {c.view.x / c.z, c.view.y / c.z, c.view.w / c.z, c.view.h / c.z}, false);
        g->cursor = near_ >= 0 ? 2 : cur;
        if (h.held && g->pressed[0]) {
            q.box = q.focused = true; q.hasLink = false;
            q.bx = g->mx - c.ox; q.by = g->my - c.oy;
            if (!(g->mods & (1 | 2 | 8))) for (auto& n : q.nodes) n.second.sel = false;
        }
        if (q.box && h.held) {
            float ax = c.ox + q.bx, ay = c.oy + q.by;
            Rect b{std::min(ax, g->mx), std::min(ay, g->my), fabsf(ax - g->mx), fabsf(ay - g->my)};
            if (b.w + b.h > 6) {
                panel(b, 3, fade(T(MG_COL_ACCENT), .12f), T(MG_COL_ACCENT));
                for (Node* n : order) { Rect i = intersect(n->r, {b.x - c.ox, b.y - c.oy, b.w, b.h}); if (i.w > 0 && i.h > 0) n->sel = true; else if (!(g->mods & (1 | 2 | 8))) n->sel = false; }
            }
        }
    }
    if (!g->down[0]) q.box = false;
    if (g->pressed[0] && !mouse_in({c.view.x / c.z, c.view.y / c.z, c.view.w / c.z, c.view.h / c.z})) q.focused = false;

    bool typing = g->edit.id && g->focus == g->edit.id;
    if (q.focused && !typing && g->popups.empty()) {
        if (take_key(261) || take_key(259)) {
            q.killFrame = g->frame;
            if (q.hasLink) q.killLinks.push_back(q.link);
            for (auto& n : q.nodes) if (n.second.sel && n.second.frame == g->frame) q.killNodes.push_back(n.first);
            for (auto& l : q.links) {
                Pin *a = live(l.a), *b = live(l.b);
                if ((a && q.nodes[a->node].sel) || (b && q.nodes[b->node].sel)) q.killLinks.push_back(l.id);
            }
            g->animating = true;
        }
        if (take_key('A', 2) || take_key('A', 8)) for (Node* n : order) n->sel = true;
    }
    float x0 = 1e30f, y0 = 1e30f, x1 = -1e30f, y1 = -1e30f;
    for (Node* n : order) { x0 = std::min(x0, n->r.x); y0 = std::min(y0, n->r.y); x1 = std::max(x1, n->r.r()); y1 = std::max(y1, n->r.b()); }
    bool any = !order.empty(), right = free_ && g->pressed[1] && near_ < 0;
    g->block = false;
    canvas_shut();
    if (!any) right = right || (g->last.hover && g->pressed[1]);
    if (any && q.focused && !typing && g->popups.empty() && take_key(268)) mg_nodes_fit();

    // A small map when something is out of view.
    float vw = c.view.w / q.zoom, vh = c.view.h / q.zoom;
    q.miniOn = any && c.view.w > 360 && c.view.h > 240 && (x0 < q.x || y0 < q.y || x1 > q.x + vw || y1 > q.y + vh);
    if (q.miniOn) {
        Rect m = q.mini = {c.view.r() - 160, c.view.b() - 110, 150, 100};
        float ax = std::min(x0, q.x), ay = std::min(y0, q.y), bx = std::max(x1, q.x + vw), by = std::max(y1, q.y + vh);
        float k = std::min((m.w - 12) / (bx - ax), (m.h - 12) / (by - ay)), ox = m.cx() - (ax + bx) * .5f * k, oy = m.cy() - (ay + by) * .5f * k;
        Col bg = T(MG_COL_WINDOW); bg.a = .88f;
        panel(m, 8, bg, T(MG_COL_BORDER));
        for (Node* n : order) rect({ox + n->r.x * k, oy + n->r.y * k, std::max(2.f, n->r.w * k), std::max(2.f, n->r.h * k)}, 1.5f, n->sel ? T(MG_COL_ACCENT2) : fade(T(MG_COL_TEXT), .4f));
        border(intersect({ox + q.x * k, oy + q.y * k, vw * k, vh * k}, m), 3, 1.2f, T(MG_COL_ACCENT));
        Hit h = hit(hash(c.id, "map"), m, false);
        if (h.held) { q.x = (g->mx - ox) / k - vw * .5f; q.y = (g->my - oy) / k - vh * .5f; g->animating = true; }
    }
    g->last.right = right;
    gr = nullptr;
    return made;
}
void mg_nodes_fit(void) {
    if (!g || !seen) return;
    auto it = std::find_if(graphs.begin(), graphs.end(), [](auto& p) { return p.second.get() == seen; });
    if (it == graphs.end()) return;
    float x0 = 1e30f, y0 = 1e30f, x1 = -1e30f, y1 = -1e30f;
    for (auto& n : seen->nodes) if (n.second.frame >= g->frame - 1) { const Rect& r = n.second.r; x0 = std::min(x0, r.x); y0 = std::min(y0, r.y); x1 = std::max(x1, r.r()); y1 = std::max(y1, r.b()); }
    if (x0 > x1 || g->last.id != it->first) return;
    Rect v = g->last.r;
    float z = std::min(1.f, std::min(v.w / (x1 - x0 + 60), v.h / (y1 - y0 + 60)));
    seen->zoom = snap_zoom(z);
    if (seen->zoom > z) seen->zoom = snap_zoom(z / 1.0905f);
    seen->x = (x0 + x1) * .5f - v.w * .5f / seen->zoom; seen->y = (y0 + y1) * .5f - v.h * .5f / seen->zoom;
    g->idleFrames = 0; g->animating = true;
}

// ---- curve ------------------------------------------------------------------------------------
}

// Curves have more numbers than other controls, so they are kept as text.
static bool curve_persist(u64 id, float* p, int& n, int cap) {
    std::string s;
    char b[48];
    for (int i = 0; i < n; i++) { snprintf(b, sizeof b, "%s%.5g,%.5g", i ? ";" : "", (double)p[i * 2], (double)p[i * 2 + 1]); s += b; }
    if (!persist(id, 's', 0, nullptr, &s)) return false;
    std::vector<float> v;
    const char* c = s.c_str();
    char* e;
    while (*c) {
        float f = strtof(c, &e);
        if (e == c || !(f >= 0 && f <= 1) || (*e && *e != (v.size() % 2 ? ';' : ','))) return false;
        if (v.size() % 2 == 0 && v.size() >= 2 && f < v[v.size() - 2]) return false;
        v.push_back(f);
        c = *e ? e + 1 : e;
    }
    if (v.size() < 4 || v.size() % 2 || (int)v.size() / 2 > cap) return false;
    std::copy(v.begin(), v.end(), p);
    n = (int)v.size() / 2;
    return true;
}

extern "C" {

float mg_curve_at(const float* p, int n, float x) {
    if (!p || n <= 0) return 0;
    if (n == 1 || x <= p[0]) return p[1];
    if (x >= p[n * 2 - 2]) return p[n * 2 - 1];
    int i = 0;
    while (i + 2 < n && x > p[i * 2 + 2]) i++;
    // Monotone: the curve never shoots past the points it connects.
    auto slope = [&](int k) { float d = p[k * 2 + 2] - p[k * 2]; return d > 1e-9f ? (p[k * 2 + 3] - p[k * 2 + 1]) / d : 0.f; };
    auto tangent = [&](int k) {
        if (k == 0) return slope(0);
        if (k == n - 1) return slope(n - 2);
        float a = slope(k - 1), b = slope(k);
        if (a * b <= 0) return 0.f;
        float w0 = p[k * 2] - p[k * 2 - 2], w1 = p[k * 2 + 2] - p[k * 2];
        return 3 * (w0 + w1) / ((2 * w1 + w0) / a + (w1 + 2 * w0) / b);
    };
    float d = p[i * 2 + 2] - p[i * 2];
    if (d <= 1e-9f) return p[i * 2 + 3];
    float t = (x - p[i * 2]) / d, u = t * t, w = u * t, a = p[i * 2 + 1], b = p[i * 2 + 3];
    return (2 * w - 3 * u + 1) * a + (w - 2 * u + t) * d * tangent(i) + (3 * u - 2 * w) * b + (w - u) * d * tangent(i + 1);
}
int mg_curve(const char* label, float* p, int* count, int cap, float h) {
    Row o;
    if (!p || !count || cap < 2 || !label) return 0;
    if (h <= 0) h = 150;
    bool has = label_end(label) != label, ch = false;
    if (!row(label, h + (has ? 20 : 0), o)) return 0;
    int n = std::max(0, std::min(*count, cap));
    if (n < 2) { p[0] = p[1] = 0; p[2] = p[3] = 1; n = 2; ch = true; }
    for (int i = 0; i < n * 2; i++) p[i] = std::isfinite(p[i]) ? clampf(p[i], 0, 1) : 0;
    for (int i = 1; i < n; i++) if (p[i * 2] < p[i * 2 - 2]) p[i * 2] = p[i * 2 - 2];
    ch = curve_persist(o.id, p, n, cap) || ch;
    if (has) text_fit(o.r.x, o.r.y + 8, o.r.w, fsz(), 0, T(MG_COL_TEXT_DIM), label, label_end(label));
    Rect f{o.r.x, o.r.b() - h, o.r.w, h}, r = f.inset(10);
    panel(f, M(MG_METRIC_FIELD_RADIUS), fade(T(MG_COL_FIELD), .6f), T(MG_COL_BORDER));
    for (int i = 0; i <= 4; i++) {
        Col c = fade(T(MG_COL_TEXT), i % 4 ? .035f : .08f);
        rect({floorf(r.x + r.w * i / 4), r.y, 1, r.h}, 0, c);
        rect({r.x, floorf(r.y + r.h * i / 4), r.w, 1}, 0, c);
    }
    State& s = st(o.id); // a[2]: the point being dragged, plus one
    auto X = [&](int i) { return r.x + p[i * 2] * r.w; };
    auto Y = [&](int i) { return r.b() - p[i * 2 + 1] * r.h; };
    int hot = -1;
    float best = 13 * 13;
    if (mouse_in(f)) for (int i = 0; i < n; i++) { float dx = g->mx - X(i), dy = g->my - Y(i), d = dx * dx + dy * dy; if (d < best) { best = d; hot = i; } }
    int cur = g->cursor;
    Hit k = hit(o.id, f);
    g->cursor = hot >= 0 || k.held ? 2 : cur;
    float mx = clampf((g->mx - r.x) / r.w, 0, 1), my = clampf(1 - (g->my - r.y) / r.h, 0, 1);
    if (k.held && g->pressed[0]) {
        s.a[2] = hot + 1.f;
        if (hot < 0 && g->dbl && n < cap) { // a new point
            int i = n;
            while (i > 0 && p[i * 2 - 2] > mx) { p[i * 2] = p[i * 2 - 2]; p[i * 2 + 1] = p[i * 2 - 1]; i--; }
            i = std::max(1, std::min(n - 1, i));
            p[i * 2] = mx; p[i * 2 + 1] = my;
            n++; ch = true; hot = i;
            s.a[2] = i + 1.f;
        }
    }
    int held = k.held ? (int)s.a[2] - 1 : -1;
    if (held >= 0 && held < n) {
        float x = held == 0 || held == n - 1 ? p[held * 2] : clampf(mx, p[held * 2 - 2] + .001f, std::max(p[held * 2 - 2] + .001f, p[held * 2 + 2] - .001f));
        if (x != p[held * 2] || my != p[held * 2 + 1]) { p[held * 2] = x; p[held * 2 + 1] = my; ch = true; }
        hot = held;
    }
    if (hot > 0 && hot < n - 1 && !k.held && g->pressed[1] && mouse_in(f)) { // right-click removes
        for (int i = hot; i + 1 < n; i++) { p[i * 2] = p[i * 2 + 2]; p[i * 2 + 1] = p[i * 2 + 3]; }
        n--; ch = true; hot = -1;
    }
    float y0 = r.b() - mg_curve_at(p, n, 0) * r.h, x0 = r.x;
    int steps = std::max(16, std::min(160, (int)(r.w / 3)));
    for (int i = 1; i <= steps; i++) {
        float t = (float)i / steps, x = r.x + t * r.w, y = r.b() - clampf(mg_curve_at(p, n, t), 0, 1) * r.h;
        line(x0, y0, x, y, 2, mix(T(MG_COL_ACCENT), T(MG_COL_ACCENT2), t));
        x0 = x; y0 = y;
    }
    for (int i = 0; i < n; i++) {
        if (i == hot) shadow({X(i) - 6, Y(i) - 6, 12, 12}, 6, 9, fade(T(MG_COL_ACCENT), .8f));
        circle(X(i), Y(i), i == hot ? 6.5f : 5.f, T(MG_COL_ACCENT2));
        circle(X(i), Y(i), i == hot ? 3.8f : 2.8f, hex(0xFFFFFFFF));
    }
    if (held >= 0) { char b[48]; snprintf(b, sizeof b, "%.2f, %.2f", (double)p[held * 2], (double)p[held * 2 + 1]); float w = text_w(b, nullptr, fsz() - 2, 0); text(r.r() - w, r.y + 6, fsz() - 2, 0, T(MG_COL_TEXT_DIM), b); }
    focus_ring(k, f, M(MG_METRIC_FIELD_RADIUS));
    set_last(o.id, f, mouse_in(f) && hot < 0);
    curve_persist(o.id, p, n, cap);
    *count = n;
    return ch;
}

// ---- timeline --------------------------------------------------------------------------------------
}

namespace {
struct Time { u64 id = 0; bool open = false; Rect r, lane, row; float t0 = 0, t1 = 1, len = 1, side = 120, step = 1, now = 0; int rows = 0; };
Time tl;
float tx(float t) { return tl.lane.x + (t - tl.t0) / (tl.t1 - tl.t0) * tl.lane.w; }
float snapped(float t) { return g->mods & 1 ? roundf(t / (tl.step * .1f)) * tl.step * .1f : t; } // Shift snaps
float moved() { return (g->mx - g->lastClickX) / tl.lane.w * (tl.t1 - tl.t0); }
std::string clock_(float t, float step) {
    char b[32];
    if (step < 1) snprintf(b, sizeof b, step < .1f ? "%.2f" : "%.1f", (double)t);
    else snprintf(b, sizeof b, "%d:%02d", (int)(t + .001f) / 60, (int)(t + .001f) % 60);
    return b;
}
}

extern "C" {

int mg_timeline_begin(const char* label, float* now, float length, float h) {
    Opening scope(Sc::Timeline);
    if (!g || g->lay.empty() || tl.open || !now) return 0;
    if (h <= 0) h = std::max(100.f, top().bottom - top().y);
    tl = Time();
    tl.id = widget_id(label);
    tl.open = true;
    tl.len = length > 0 && std::isfinite(length) ? length : 1;
    if (!std::isfinite(*now)) *now = 0;
    Rect r = tl.r = alloc(0, h);
    tl.side = std::min(140.f, r.w * .3f);
    State& s = st(tl.id); // a[0], a[1]: the part of the time that is shown
    if (s.a[1] <= s.a[0]) { s.a[0] = 0; s.a[1] = 1; }
    tl.t0 = s.a[0] * tl.len; tl.t1 = s.a[1] * tl.len;
    panel(r, M(MG_METRIC_FIELD_RADIUS), fade(T(MG_COL_FIELD), .5f), T(MG_COL_BORDER));
    tl.lane = {r.x + tl.side + 8, r.y + 27, std::max(20.f, r.w - tl.side - 20), r.h - 28};
    Rect ruler{tl.lane.x, r.y + 1, tl.lane.w, 26};

    // Zoom with the wheel on the ruler, or with Ctrl anywhere. Pan with the middle button.
    Rect area{tl.lane.x, r.y, tl.lane.w, r.h};
    bool ctrl = (g->mods & (2 | 8)) != 0;
    if (g->wheel != 0 && ((mouse_in(area) && ctrl) || mouse_in(ruler))) {
        float at = lerpf(s.a[0], s.a[1], clampf((g->mx - area.x) / area.w, 0, 1)), span = clampf((s.a[1] - s.a[0]) * powf(.85f, clampf(g->wheel, -8, 8)), .002f, 1), k = span / (s.a[1] - s.a[0]);
        s.a[0] = clampf(at - (at - s.a[0]) * k, 0, 1 - span); s.a[1] = s.a[0] + span;
        g->wheel = 0; g->animating = true;
    }
    Hit pan = hit(hash(tl.id, "pan"), area, false, 2);
    if (pan.held && !g->pressed[2]) { float d = (g->mx - g->pmx / g->cz) / area.w * (s.a[1] - s.a[0]), span = s.a[1] - s.a[0]; s.a[0] = clampf(s.a[0] - d, 0, 1 - span); s.a[1] = s.a[0] + span; g->animating = true; }

    float raw = (tl.t1 - tl.t0) / std::max(1.f, tl.lane.w / 70);
    const float steps[] = {.01f, .02f, .05f, .1f, .2f, .5f, 1, 2, 5, 10, 15, 30, 60, 120, 300, 600, 1800, 3600};
    tl.step = 3600 * std::max(1.f, ceilf(raw / 3600));
    for (float q : steps) if (q >= raw) { tl.step = q; break; }
    clip_push({ruler.x - 1, r.y, ruler.w + 2, r.h});
    int k0 = (int)floorf(tl.t0 / tl.step);
    for (int k = 0; k < 200; k++) {
        float t = (k0 + k) * tl.step, x = tx(t);
        if (t > tl.t1 + tl.step * .01f) break;
        rect({floorf(x), r.y + 19, 1, 8}, 0, fade(T(MG_COL_TEXT), .3f));
        rect({floorf(x), ruler.b(), 1, r.b() - ruler.b()}, 0, fade(T(MG_COL_TEXT), .04f));
        for (int j = 1; j < 5; j++) rect({floorf(tx(t + tl.step * j / 5)), r.y + 23, 1, 4}, 0, fade(T(MG_COL_TEXT), .15f));
        text(x + 4, r.y + 12, fsz() - 3, 0, T(MG_COL_TEXT_FAINT), clock_(t, tl.step).c_str());
    }
    clip_pop();
    rect({r.x + 1, ruler.b(), r.w - 2, 1}, 0, T(MG_COL_BORDER));
    text_fit(r.x + 12, ruler.cy(), tl.side - 16, fsz() - 1, 1, T(MG_COL_TEXT), clock_(*now, .01f).c_str());

    bool ch = persist(tl.id, 'f', 1, now, nullptr);
    Hit h2 = hit(hash(tl.id, "ruler"), ruler, false);
    if (h2.held) { float t = clampf(snapped(lerpf(tl.t0, tl.t1, (g->mx - ruler.x) / ruler.w)), 0, tl.len); if (t != *now) { *now = t; ch = true; } }
    persist(tl.id, 'f', 1, now, nullptr);
    tl.now = *now;
    id_push(label);
    scroll_begin(hash(tl.id, "rows"), {r.x + 1, ruler.b() + 1, r.w - 2, std::max(10.f, r.b() - ruler.b() - 2)}, 0, 0, false);
    return ch;
}
void mg_timeline_track(const char* label, const char* ic) {
    if (!within(Sc::Timeline)) return;
    if (!g || !tl.open) return;
    Rect r = tl.row = alloc(0, 32);
    if (tl.rows++ % 2) rect(r, 0, fade(T(MG_COL_TEXT), .018f));
    rect({r.x, r.b() - 1, r.w, 1}, 0, fade(T(MG_COL_BORDER), .6f));
    float x = r.x + 11;
    if (has_icon(ic)) { icon(ic, x + 6, r.cy(), 13, T(MG_COL_ACCENT2)); x += 20; }
    text_fit(x, r.cy(), tl.r.x + tl.side - x, fsz() - 1, 0, T(MG_COL_TEXT_DIM), label, label_end(label));
}
int mg_timeline_clip(const char* label, float* a, float* b, mg_color_t color) {
    if (!g || !tl.open || !tl.rows || !a || !b) return 0;
    u64 id = widget_id(label);
    if (!std::isfinite(*a)) *a = 0;
    if (!std::isfinite(*b)) *b = *a;
    if (*b < *a) std::swap(*a, *b);
    float v[2] = {*a, *b};
    bool ch = persist(id, 'f', 2, v, nullptr);
    float was[2] = {v[0], v[1]};
    State& s = st(id);
    auto box = [&] { return Rect{tx(v[0]), tl.row.y + 4, std::max(4.f, tx(v[1]) - tx(v[0])), tl.row.h - 9}; };
    Rect r = box();
    clip_push({tl.lane.x - 1, tl.row.y, tl.lane.w + 2, tl.row.h});
    float edge = std::min(7.f, r.w * .25f);
    int cur = g->cursor, part = g->mx < r.x + edge ? 1 : g->mx > r.r() - edge ? 2 : 0;
    Hit h = hit(id, r, false);
    g->cursor = cur;
    if (h.held && g->pressed[0]) { s.a[2] = v[0]; s.a[3] = v[1]; s.a[4] = (float)part; }
    if (h.held) part = (int)s.a[4];
    if (h.hover || h.held) g->cursor = part ? 3 : 2;
    if (h.held && !g->pressed[0]) {
        float d = moved(), least = (tl.t1 - tl.t0) / tl.lane.w * 5, len = s.a[3] - s.a[2];
        if (part == 0) { v[0] = clampf(snapped(s.a[2] + d), 0, std::max(0.f, tl.len - len)); v[1] = v[0] + len; }
        else if (part == 1) v[0] = clampf(snapped(s.a[2] + d), 0, v[1] - least);
        else v[1] = clampf(snapped(s.a[3] + d), v[0] + least, tl.len);
    }
    ch = ch || v[0] != was[0] || v[1] != was[1];
    persist(id, 'f', 2, v, nullptr);
    if (ch) { *a = v[0]; *b = v[1]; }
    r = box();
    Col c = color ? hex(color) : T(MG_COL_ACCENT);
    float hv = anim(id, 0, h.held ? 1.f : h.hover ? .6f : 0.f);
    panel(r, 5, fade(c, .38f + .2f * hv), mix(c, T(MG_COL_TEXT), .3f * hv));
    rect({r.x + 2, r.y + 4, 2, r.h - 8}, 1, c); rect({r.r() - 4, r.y + 4, 2, r.h - 8}, 1, c);
    if (r.w > 26) text_fit(std::max(r.x, tl.lane.x) + 9, r.cy(), r.r() - std::max(r.x, tl.lane.x) - 14, fsz() - 2, 0, T(MG_COL_TEXT), label, label_end(label));
    clip_pop();
    set_last(id, r, h.hover);
    return ch;
}
int mg_timeline_key(const char* label, float* t) {
    if (!g || !tl.open || !tl.rows || !t) return 0;
    u64 id = widget_id(label);
    if (!std::isfinite(*t)) *t = 0;
    bool ch = persist(id, 'f', 1, t, nullptr);
    float was = *t;
    State& s = st(id);
    float x = tx(*t), y = tl.row.cy();
    clip_push({tl.lane.x - 6, tl.row.y, tl.lane.w + 12, tl.row.h});
    Hit h = hit(id, {x - 8, y - 9, 16, 18}, false);
    if (h.held && g->pressed[0]) s.a[2] = *t;
    if (h.held && !g->pressed[0]) *t = clampf(snapped(s.a[2] + moved()), 0, tl.len);
    ch = ch || *t != was;
    persist(id, 'f', 1, t, nullptr);
    x = tx(*t);
    float k = 5 + 1.5f * anim(id, 0, h.hover || h.held ? 1.f : 0.f);
    Col c = h.held ? T(MG_COL_TEXT) : T(MG_COL_ACCENT2);
    for (float q = k; q > .5f; q -= 1.4f) { line(x - q, y, x, y - q, 1.6f, c); line(x, y - q, x + q, y, 1.6f, c); line(x + q, y, x, y + q, 1.6f, c); line(x, y + q, x - q, y, 1.6f, c); }
    clip_pop();
    set_last(id, {x - 8, y - 9, 16, 18}, h.hover);
    return ch;
}
void mg_timeline_end(void) {
    if (!close_scope(Sc::Timeline)) return;
    if (!g || !tl.open) return;
    tl.open = false;
    scroll_end();
    id_pop();
    float x = tx(tl.now);
    if (x >= tl.lane.x - 1 && x <= tl.lane.r() + 1) {
        Col c = T(MG_COL_ACCENT2);
        shadow({x - 1, tl.r.y + 12, 2, tl.r.h - 14}, 1, 7, fade(T(MG_COL_ACCENT), .6f * M(MG_METRIC_GLOW)));
        rect({floorf(x) - .5f, tl.r.y + 14, 1.5f, tl.r.h - 16}, 0, c);
        rect({x - 5, tl.r.y + 4, 10, 13}, 3, c);
    }
    set_last(tl.id, tl.r, mouse_in(tl.r));
}
}
