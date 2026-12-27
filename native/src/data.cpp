// Tables, selection of many items, charts.
#include "internal.h"

using namespace mg;

// ---- table ----------------------------------------------------------------------------

static std::string layout_text(const Table& s) {
    std::string o = std::to_string(s.sort) + (s.desc ? "d" : "a");
    char b[32];
    for (size_t i = 0; i < s.weight.size(); i++) {
        snprintf(b, sizeof b, ";%d,%.3f,%d", s.order[i], (double)s.weight[i], s.hidden[i] ? 1 : 0);
        o += b;
    }
    return o;
}
static void layout_reset(Table& s, int n) {
    s.weight.assign((size_t)n, 1); s.order.resize((size_t)n); s.hidden.assign((size_t)n, 0); s.live.assign((size_t)n, 0);
    s.weight[0] = 1.5f;
    for (int i = 0; i < n; i++) s.order[(size_t)i] = i;
}
// Saved files can be damaged, so nothing is used before all of it is checked.
static bool layout_parse(Table& s, const std::string& text) {
    size_t n = s.weight.size();
    std::vector<int> order; std::vector<float> weight; std::vector<char> hidden, seen(n, 0);
    char* e;
    const char* p = text.c_str();
    long sort = strtol(p, &e, 10);
    if (e == p || (*e != 'a' && *e != 'd') || sort < -1 || sort >= (long)n) return false;
    bool desc = *e == 'd', any = false;
    p = e + 1;
    while (*p == ';') {
        long o = strtol(p + 1, &e, 10);
        if (*e != ',' || o < 0 || o >= (long)n || seen[(size_t)o]) return false;
        seen[(size_t)o] = 1;
        float w = strtof(e + 1, &e);
        if (*e != ',' || !(w >= .05f && w <= 100)) return false;
        long h = strtol(e + 1, &e, 10);
        order.push_back((int)o); weight.push_back(w); hidden.push_back(h != 0);
        any = any || h == 0;
        p = e;
    }
    if (*p || order.size() != n || !any) return false;
    s.order = order; s.weight = weight; s.hidden = hidden; s.sort = (int)sort; s.desc = desc;
    return true;
}

extern "C" {

int mg_table_begin(const char* label, const char* const* heads, int n, float h) {
    Opening scope(Sc::Table);
    if (!g || g->lay.empty() || !heads || n <= 0) return 0;
    if (g->table.cols) g->tablesAround.push_back(g->table); // a table inside of a table
    auto& t = g->table;
    size_t N = (size_t)n;
    t.id = widget_id(label);
    t.cols = n; t.cell = 0; t.rows = 0; t.visible = t.selected = t.inCell = false; t.height = 31;
    Table& s = g->tables[t.id];
    if (s.weight.size() != N) { layout_reset(s, n); s.sort = -1; s.drag = -1; }
    int ch = 0;
    std::string now = layout_text(s);
    if (persist(t.id, 's', 0, nullptr, &now)) {
        int was = s.sort; bool d = s.desc;
        layout_parse(s, now);
        ch = s.sort != was || s.desc != d;
    }
    Rect r = alloc(0, 30);
    t.x.assign(N, 0); t.w.assign(N, 0);
    std::vector<int> seen;
    float total = 0, x = r.x;
    for (int i : s.order) if (!s.hidden[(size_t)i]) { seen.push_back(i); total += s.weight[(size_t)i]; }
    float unit = r.w / std::max(.01f, total);
    for (int i : seen) { t.x[(size_t)i] = x; t.w[(size_t)i] = unit * s.weight[(size_t)i]; x += t.w[(size_t)i]; }
    rect(r, M(MG_METRIC_FIELD_RADIUS), fade(T(MG_COL_TEXT), .045f));
    u64 menu = hash(t.id, "columns");

    // Edges first: they are narrower than the headers they sit between.
    for (size_t k = 0; k + 1 < seen.size(); k++) {
        size_t a = (size_t)seen[k], b = (size_t)seen[k + 1];
        u64 id = hash(hash(t.id, "edge"), std::to_string(a).c_str());
        float ex = t.x[b];
        Hit e = hit(id, {ex - 4, r.y, 8, r.h}, false);
        if (e.hover || e.held) g->cursor = 3;
        float v = anim(id, 0, e.held ? 1.f : e.hover ? .7f : 0.f);
        rect({ex - .5f, r.y + 8, 1, r.h - 16}, 0, mix(T(MG_COL_BORDER), T(MG_COL_ACCENT2), v));
        if (e.held && unit > 0) {
            float pair = s.weight[a] + s.weight[b], least = std::min(pair * .5f, 40 / unit);
            float w = clampf((g->mx - t.x[a]) / unit, least, pair - least);
            s.weight[a] = w; s.weight[b] = pair - w;
            g->animating = true;
        }
    }
    for (int i : seen) {
        size_t I = (size_t)i;
        Rect c{t.x[I], r.y, t.w[I], r.h};
        Hit k = hit(hash(t.id, std::to_string(i).c_str()), c);
        if (k.held && g->pressed[0]) { s.drag = i; s.moved = false; }
        if (k.held && s.drag == i) {
            if (fabsf(g->mx - g->lastClickX) > 8) s.moved = true;
            if (s.moved) { // swap places once the mouse passes the middle of a neighbor
                g->cursor = 3;
                size_t at = 0;
                while (seen[at] != i) at++;
                int other = at > 0 && g->mx < t.x[(size_t)seen[at - 1]] + std::min(t.w[(size_t)seen[at - 1]] * .5f, t.w[I]) ? seen[at - 1]
                          : at + 1 < seen.size() && g->mx > t.x[(size_t)seen[at + 1]] + std::max(t.w[(size_t)seen[at + 1]] * .5f, t.w[(size_t)seen[at + 1]] - t.w[I]) ? seen[at + 1] : -1;
                if (other >= 0) std::iter_swap(std::find(s.order.begin(), s.order.end(), i), std::find(s.order.begin(), s.order.end(), other));
            }
        }
        if (k.click && !(s.drag == i && s.moved)) {
            if (s.sort != i) { s.sort = i; s.desc = false; } else if (!s.desc) s.desc = true; else { s.sort = -1; s.desc = false; }
            ch = 1;
        }
        bool moving = s.drag == i && s.moved && k.held;
        if (moving) rect(c.inset(2), 5, fade(T(MG_COL_ACCENT), .25f));
        float w = text_fit(c.x + 10, c.cy(), c.w - 26, fsz() - 1.5f, 1, k.hover || s.sort == i || moving ? T(MG_COL_TEXT) : T(MG_COL_TEXT_FAINT), heads[i], label_end(heads[i]));
        if (s.sort == i) icon(s.desc ? "chevron-down" : "chevron-up", c.x + 18 + w, c.cy(), 11, T(MG_COL_ACCENT2));
        focus_ring(k, c.inset(2), 5);
    }
    if (!g->down[0]) s.drag = -1;
    if (mouse_in(r) && g->pressed[1] && g->active == 0) popup_open(menu, false);
    if (popup_is_open(menu)) {
        State& q = st(menu);
        if (g->popups.back()->opened == g->frame) { q.a[2] = g->mx; q.a[3] = g->my; }
        if (popup_begin(menu, {q.a[2], q.a[3] - 4, 1, 1}, 200, 420)) {
            for (int i = 0; i < n; i++)
                if (option(*heads[i] ? heads[i] : "-", !s.hidden[(size_t)i], true, i) && (s.hidden[(size_t)i] || seen.size() > 1)) s.hidden[(size_t)i] = !s.hidden[(size_t)i];
            mg_separator();
            if (mg_menu_item("Reset columns", "refresh", nullptr)) { int c = s.sort; bool d = s.desc; layout_reset(s, n); s.sort = c; s.desc = d; }
            popup_end();
        }
    }
    now = layout_text(s);
    persist(t.id, 's', 0, nullptr, &now);

    t.scroll = h > 0;
    if (t.scroll) {
        Layout& l = top();
        l.y -= l.gap;
        Rect b = alloc(0, std::max(30.f, h - 30));
        scroll_begin(t.id, b, 0, 0, false);
        top().y += 2;
    } else { Layout l = top(); lay_push(Flow::V, {l.x, l.y - l.gap + 2, l.w, l.h}, 0); }
    return ch;
}
void mg_table_sort(int* c, int* d) {
    if (!g) return;
    Table& s = g->tables[g->table.id];
    if (c) *c = s.sort;
    if (d) *d = s.desc;
}
void mg_table_row_height(float h) { if (g) g->table.height = clampf(h, 16, 400); }
int mg_table_row(int sel) {
    if (!within(Sc::Table) || !g->table.cols) return 0;
    auto& t = g->table;
    t.row = alloc(0, t.height);
    t.cell = 0;
    t.selected = sel != 0;
    int n = t.rows++;
    const Rect& c = g->clips.back();
    t.visible = t.row.b() > c.y && t.row.y < c.b(); // off-screen rows cost almost nothing
    if (!t.visible) return 0;
    char b[16];
    snprintf(b, sizeof b, "r%d", n);
    u64 id = hash(t.id, b);
    // Clicks in cells with controls belong to those controls.
    bool live = false;
    Table& s = g->tables[t.id];
    for (size_t i = 0; i < s.live.size(); i++) live = live || (s.live[i] && t.w[i] > 0 && g->mx >= t.x[i] && g->mx < t.x[i] + t.w[i]);
    Hit h = live ? Hit() : hit(id, t.row, false);
    if (live) h.hover = mouse_in(t.row) && g->active == 0;
    if (sel) rect(t.row, 6, fade(T(MG_COL_ACCENT), .2f)); else if (h.hover) rect(t.row, 6, fade(T(MG_COL_TEXT), .045f));
    rect({t.row.x + 6, t.row.b() - .5f, t.row.w - 12, .5f}, 0, T(MG_COL_BORDER));
    set_last(id, t.row, h.hover);
    return h.click;
}
void mg_table_cell(const char* s) {
    if (!within(Sc::Table)) return;
    if (!g) return;
    auto& t = g->table;
    size_t i = (size_t)t.cell++;
    if (!t.visible || i >= t.x.size() || t.w[i] <= 0) return;
    text_fit(t.x[i] + 10, t.row.cy(), t.w[i] - 14, fsz() - .5f, 0, i == 0 || t.selected ? T(MG_COL_TEXT) : T(MG_COL_TEXT_DIM), s);
}
void mg_table_cell_badge(const char* s, int level) {
    if (!within(Sc::Table)) return;
    if (!g) return;
    auto& t = g->table;
    size_t i = (size_t)t.cell++;
    if (!t.visible || i >= t.x.size() || !s || t.w[i] <= 0) return;
    clip_push({t.x[i], t.row.y, t.w[i], t.row.h});
    pill(t.x[i] + 8, t.row.cy(), s, level);
    clip_pop();
}
int mg_table_cell_begin(void) {
    if (!within(Sc::Table) || !g->table.cols || g->table.inCell) return 0;
    Opening scope(Sc::Cell);
    auto& t = g->table;
    size_t i = (size_t)t.cell++;
    if (i >= t.x.size()) return 0;
    g->tables[t.id].live[i] = 1;
    if (!t.visible || t.w[i] <= 0) return 0;
    char b[32];
    snprintf(b, sizeof b, "r%dc%d", t.rows - 1, (int)i);
    id_push(b);
    t.inCell = true;
    t.plain = g->plain;
    g->plain = true; // rows change places, so their controls are not saved by position
    clip_push({t.x[i], t.row.y, t.w[i], t.row.h});
    lay_push(Flow::Cell, {t.x[i] + 8, t.row.y, std::max(1.f, t.w[i] - 16), t.row.h}, 0);
    return 1;
}
void mg_table_cell_end(void) {
    if (!close_scope(Sc::Cell)) return;
    if (!g || !g->table.inCell) return;
    g->table.inCell = false;
    g->plain = g->table.plain;
    lay_pop();
    clip_pop();
    id_pop();
}
void mg_table_end(void) {
    if (!close_scope(Sc::Table)) return;
    if (!g || !g->table.cols) return;
    g->table.cols = 0;
    if (g->table.scroll) scroll_end();
    else { float y = top().y; lay_pop(); top().y = y + top().gap; }
    if (!g->tablesAround.empty()) { g->table = std::move(g->tablesAround.back()); g->tablesAround.pop_back(); }
}

// ---- selection --------------------------------------------------------------------------

int mg_multi_select(const char* id, int clicked, int index, unsigned char* sel, int count) {
    if (!g || !sel || index < 0 || index >= count) return 0;
    u64 list = hash_id(id);
    State& s = st(list);
    bool ch = false;
    auto set = [&](int i, bool on) { if ((sel[i] != 0) != on) { sel[i] = on; ch = true; } };
    if (clicked) {
        bool ctrl = (g->mods & (2 | 8)) != 0, shift = (g->mods & 1) != 0 && g->selectList == list;
        int from = std::max(0, std::min(count - 1, (int)s.a[0]));
        if (shift) for (int i = 0; i < count; i++) { bool in = i >= std::min(from, index) && i <= std::max(from, index); if (in || !ctrl) set(i, in); }
        else if (ctrl) set(index, !sel[index]);
        else for (int i = 0; i < count; i++) set(i, i == index);
        if (!shift) s.a[0] = (float)index;
        g->selectList = list;
    }
    if (g->selectList == list && !g->edit.id && (take_key('A', 2) || take_key('A', 8))) for (int i = 0; i < count; i++) set(i, true);
    return ch;
}
}

// ---- charts --------------------------------------------------------------------------------

namespace {

struct Series { int kind; std::string name; std::vector<float> x, y; Col color; bool hidden; u64 id; };
struct Axis { std::string label, format; float lo = 0, hi = 0; };
struct View { float x0 = 0, x1 = 0, y0 = 0, y1 = 0; bool freeX = false, freeY = false; float gx0 = 0, gx1 = 0, gy0 = 0, gy1 = 0; int used = 0; };
struct Chart { u64 id = 0; bool open = false; Rect r; unsigned flags = 0; std::vector<Series> series; Axis axis[2]; Col next; bool hasNext = false; };

Chart chart;
std::unordered_map<u64, View> views;

Col series_color(size_t i) {
    static const u32 set[] = {0x4C9BE8FF, 0xF0A33EFF, 0x3FBF8FFF, 0xE0679BFF, 0x9A7BEBFF, 0xD9CB4AFF, 0x58C4D6FF, 0xE5734FFF};
    if (i == 0) return T(MG_COL_ACCENT2);
    // The accent is already used, so its nearest neighbor is skipped.
    Col a = T(MG_COL_ACCENT2);
    size_t skip = 0;
    float best = 9;
    for (size_t k = 0; k < 8; k++) { Col c = hex(set[k]); float d = fabsf(c.r - a.r) + fabsf(c.g - a.g) + fabsf(c.b - a.b); if (d < best) { best = d; skip = k; } }
    size_t k = (i - 1) % 7;
    return hex(set[k >= skip ? k + 1 : k]);
}
float nice_step(float span, int most) {
    float raw = span / std::max(1, most), p = powf(10, floorf(log10f(raw))), m = raw / p;
    return p * (m <= 1 ? 1 : m <= 2 ? 2 : m <= 5 ? 5 : 10);
}
std::string number(const std::string& f, float v, float step) {
    if (!f.empty()) return fmt_float(f.c_str(), v);
    if (fabsf(v) >= 1e6f || (step > 0 && step < 1e-4f)) return fmt_float("%.3g", v);
    int d = step > 0 ? std::max(0, std::min(4, (int)ceilf(-log10f(step) - .001f))) : 2;
    const char* const F[] = {"%.0f", "%.1f", "%.2f", "%.3f", "%.4f"};
    return fmt_float(F[d], v);
}
Col popup_bg() { Col bg = mix(T(MG_COL_WINDOW), T(MG_COL_FIELD), .5f); bg.a = 1; return bg; }
bool inside_scroller() { // would the wheel scroll the page?
    for (auto& f : g->scrollStack) { auto& s = g->scrolls[f.id]; if (s.content > f.view.h + 1) return true; }
    return false;
}

} // namespace

namespace mg {
void charts_clear() { chart = Chart(); views.clear(); }
}

extern "C" {

void mg_chart_begin(const char* label, float h, unsigned flags) {
    Opening scope(Sc::Chart, &chart.open);
    if (!g || g->lay.empty() || chart.open) return;
    chart = Chart();
    chart.id = widget_id(label);
    chart.open = true;
    chart.flags = flags;
    if (g->cards.size()) g->cards.back().items++;
    chart.r = alloc(0, h > 0 ? h : 220);
}
void mg_chart_axis(int axis, const char* label, float lo, float hi, const char* format) {
    if (!g || !chart.open || axis < 0 || axis > 1) return;
    chart.axis[axis] = {label ? label : "", format ? format : "", lo, hi};
}
void mg_chart_color(mg_color_t c) { if (g) { chart.next = hex(c); chart.hasNext = true; } }
void mg_chart_series(int kind, const char* name, const float* x, const float* y, int n) {
    if (!g || !chart.open || !y || n <= 0) return;
    Series s;
    s.kind = kind;
    s.name = name ? name : "";
    s.id = hash(hash(chart.id, "series"), s.name.c_str());
    s.color = chart.hasNext ? chart.next : series_color(chart.series.size());
    chart.hasNext = false;
    s.hidden = st(s.id).a[2] > 0;
    s.y.assign(y, y + n);
    if (x) s.x.assign(x, x + n);
    else { s.x.resize((size_t)n); for (int i = 0; i < n; i++) s.x[(size_t)i] = (float)i; }
    chart.series.push_back(std::move(s));
}
void mg_chart_end(void) {
    if (!close_scope(Sc::Chart)) return;
    if (!g || !chart.open) return;
    chart.open = false;
    Chart& c = chart;
    Rect o = c.r;
    float fs = fsz() - 2;
    View& v = views[c.id];
    v.used = g->frame;
    if (views.size() > 64) for (auto it = views.begin(); it != views.end();) it = it->second.used < g->frame - 3600 ? views.erase(it) : std::next(it);

    // Legend: click a name to hide or show it.
    float top_ = o.y + 4;
    if (!(c.flags & MG_CHART_NO_LEGEND)) {
        float x = o.x + 4;
        bool any = false;
        for (auto& s : c.series) {
            const char* e = label_end(s.name.c_str());
            if (e == s.name.c_str()) continue;
            float w = text_w(s.name.c_str(), e, fs, 0) + 26;
            if (any && x + w > o.r()) { x = o.x + 4; top_ += 20; }
            any = true;
            Hit h = hit(s.id, {x, top_, w, 18});
            if (h.click) { State& q = st(s.id); q.a[2] = q.a[2] > 0 ? 0.f : 1.f; s.hidden = q.a[2] > 0; }
            float a = s.hidden ? .35f : 1.f;
            rect({x + 4, top_ + 5, 9, 9}, 3, fade(s.color, a));
            text(x + 18, top_ + 9.5f, fs, 0, fade(h.hover ? T(MG_COL_TEXT) : T(MG_COL_TEXT_DIM), a), s.name.c_str(), e);
            focus_ring(h, {x, top_, w, 18}, 5);
            x += w + 6;
        }
        if (any) top_ += 24;
    }

    // Ranges: what the program asked for, then what the user zoomed to, then what fits the data.
    float x0 = 1e30f, x1 = -1e30f, y0 = 1e30f, y1 = -1e30f;
    bool bars = false;
    int nbars = 0;
    for (auto& s : c.series) {
        if (s.hidden) continue;
        if (s.kind == MG_CHART_BARS) { bars = true; nbars++; }
        for (float q : s.x) if (std::isfinite(q)) { x0 = std::min(x0, q); x1 = std::max(x1, q); }
    }
    if (x0 > x1) { x0 = 0; x1 = 1; }
    float gap = x1 - x0;
    for (auto& s : c.series) if (s.kind == MG_CHART_BARS && !s.hidden) for (size_t i = 1; i < s.x.size(); i++) { float d = fabsf(s.x[i] - s.x[i - 1]); if (d > 0) gap = std::min(gap, d); }
    if (gap <= 0) gap = 1;
    if (bars) { x0 -= gap * .55f; x1 += gap * .55f; }
    else for (auto& s : c.series) if (s.kind == MG_CHART_SCATTER && !s.hidden) { float p = (x1 - x0) * .03f; x0 -= p; x1 += p; break; }
    if (x1 - x0 <= 0) { x0 -= .5f; x1 += .5f; }
    if (c.axis[0].lo < c.axis[0].hi) { x0 = c.axis[0].lo; x1 = c.axis[0].hi; }
    float fx0 = x0, fx1 = x1;
    if (v.freeX && v.x1 > v.x0) { x0 = v.x0; x1 = v.x1; }
    for (auto& s : c.series) {
        if (s.hidden) continue;
        for (size_t i = 0; i < s.y.size(); i++) if (std::isfinite(s.y[i]) && s.x[i] >= x0 && s.x[i] <= x1) { y0 = std::min(y0, s.y[i]); y1 = std::max(y1, s.y[i]); }
        if (s.kind == MG_CHART_BARS || s.kind == MG_CHART_AREA) { y0 = std::min(y0, 0.f); y1 = std::max(y1, 0.f); }
    }
    if (y0 > y1) { y0 = 0; y1 = 1; }
    float pad = (y1 - y0) * .08f;
    if (pad <= 0) pad = std::max(1.f, fabsf(y0) * .1f);
    if (y0 != 0 || !bars) y0 -= pad;
    if (y1 != 0 || !bars) y1 += pad;
    if (c.axis[1].lo < c.axis[1].hi) { y0 = c.axis[1].lo; y1 = c.axis[1].hi; }
    float fy0 = y0, fy1 = y1;
    if (v.freeY && v.y1 > v.y0) { y0 = v.y0; y1 = v.y1; }

    bool lx = !c.axis[0].label.empty(), ly = !c.axis[1].label.empty();
    float bottom = o.b() - 22 - (lx ? 16.f : 0.f), high = std::max(20.f, bottom - top_ - (ly ? 16.f : 4.f));
    float sy = nice_step(y1 - y0, std::max(2, (int)(high / 24)));
    float left = 0;
    for (float q = ceilf(y0 / sy) * sy, k = 0; q <= y1 + sy * .01f && k < 40; q += sy, k++) left = std::max(left, text_w(number(c.axis[1].format, q, sy).c_str(), nullptr, fs - .5f, 0));
    Rect r{o.x + left + 14, bottom - high, std::max(20.f, o.w - left - 22), high};
    auto X = [&](float q) { return r.x + (q - x0) / (x1 - x0) * r.w; };
    auto Y = [&](float q) { return r.b() - (q - y0) / (y1 - y0) * r.h; };

    // Pan and zoom. The new view shows from the next frame on.
    u64 pid = hash(c.id, "plot");
    Hit h;
    bool over = mouse_in(r) && g->active == 0, onY = mouse_in({o.x, r.y, r.x - o.x, r.h}) && g->active == 0;
    if (!(c.flags & MG_CHART_FIXED)) {
        int cur = g->cursor;
        h = hit(pid, r, false);
        g->cursor = cur;
        if (h.held && g->pressed[0]) {
            v.gx0 = x0; v.gx1 = x1; v.gy0 = y0; v.gy1 = y1;
            if (g->dbl) { v.freeX = v.freeY = false; h.held = false; }
        }
        float dx = g->mx - g->lastClickX, dy = g->my - g->lastClickY;
        if (h.held && !g->dbl && g->lastClick > 0 && fabsf(dx) + fabsf(dy) > 4) {
            float mx = dx / r.w * (v.gx1 - v.gx0), my = dy / r.h * (v.gy1 - v.gy0);
            v.freeX = true; v.x0 = v.gx0 - mx; v.x1 = v.gx1 - mx;
            if (v.freeY) { v.y0 = v.gy0 + my; v.y1 = v.gy1 + my; }
            g->cursor = 3;
        }
        bool ctrl = (g->mods & (2 | 8)) != 0;
        if ((over || onY) && g->wheel != 0 && (ctrl || !inside_scroller())) {
            float k = powf(.85f, clampf(g->wheel, -8, 8));
            if (onY || (g->mods & 1)) {
                float at = lerpf(y1, y0, clampf((g->my - r.y) / r.h, 0, 1)), span = (y1 - y0) * k;
                if (span > (fy1 - fy0) * 1e-3f && span < (fy1 - fy0) * 20) { v.freeY = true; v.y0 = at - (at - y0) * k; v.y1 = at + (y1 - at) * k; }
            } else {
                float at = lerpf(x0, x1, (g->mx - r.x) / r.w), span = (x1 - x0) * k;
                if (span > (fx1 - fx0) * 1e-4f && span < (fx1 - fx0) * 20) { v.freeX = true; v.x0 = at - (at - x0) * k; v.x1 = at + (x1 - at) * k; }
            }
            g->wheel = 0;
            g->idleFrames = 0;
            g->animating = true;
        }
    }

    // Grid and numbers.
    for (float q = ceilf(y0 / sy) * sy, k = 0; q <= y1 + sy * .01f && k < 40; q += sy, k++) {
        float y = Y(q);
        std::string t = number(c.axis[1].format, fabsf(q) < sy * .01f ? 0 : q, sy);
        rect({r.x, floorf(y), r.w, 1}, 0, fade(T(MG_COL_TEXT), fabsf(q) < sy * .01f ? .14f : .055f));
        text(r.x - 8 - text_w(t.c_str(), nullptr, fs - .5f, 0), y, fs - .5f, 0, T(MG_COL_TEXT_FAINT), t.c_str());
    }
    float widest = text_w(number(c.axis[0].format, x1, (x1 - x0) / 8).c_str(), nullptr, fs - .5f, 0) + 26;
    float sx = nice_step(x1 - x0, std::max(2, (int)(r.w / std::max(48.f, widest))));
    for (float q = ceilf(x0 / sx) * sx, k = 0; q <= x1 && k < 60; q += sx, k++) {
        float x = X(q);
        std::string t = number(c.axis[0].format, fabsf(q) < sx * .01f ? 0 : q, sx);
        float w = text_w(t.c_str(), nullptr, fs - .5f, 0);
        rect({floorf(x), r.y, 1, r.h}, 0, fade(T(MG_COL_TEXT), .035f));
        text(clampf(x - w * .5f, r.x - 8, o.r() - w), r.b() + 12, fs - .5f, 0, T(MG_COL_TEXT_FAINT), t.c_str());
    }
    if (lx) { float w = text_w(c.axis[0].label.c_str(), nullptr, fs, 0); text(r.cx() - w * .5f, o.b() - 8, fs, 0, T(MG_COL_TEXT_DIM), c.axis[0].label.c_str()); }
    if (ly) text(o.x + 4, r.y - 9, fs, 0, T(MG_COL_TEXT_DIM), c.axis[1].label.c_str());

    // The point nearest to the mouse decides which x the tooltip shows.
    float at = 0;
    bool has = false;
    if (over && !h.held) {
        float best = 1e30f;
        for (auto& s : c.series) {
            if (s.hidden) continue;
            for (size_t i = 0; i < s.x.size(); i++) {
                if (!(s.x[i] >= x0 && s.x[i] <= x1) || !std::isfinite(s.y[i])) continue;
                float d = fabsf(X(s.x[i]) - g->mx) + (s.kind == MG_CHART_SCATTER ? fabsf(Y(s.y[i]) - g->my) : 0);
                if (d < best) { best = d; at = s.x[i]; has = true; }
            }
        }
    }

    clip_push({r.x, r.y - 3, r.w, r.h + 5});
    float base = clampf(Y(0), r.y, r.b()), bw = gap / (x1 - x0) * r.w * .78f / std::max(1, nbars);
    int bar = 0;
    for (auto& s : c.series) {
        if (s.hidden) continue;
        size_t n = s.y.size();
        if (s.kind == MG_CHART_BARS) {
            float off = (bar++ - (nbars - 1) * .5f) * bw, w = std::max(1.f, bw - (nbars > 1 ? 2.f : 0.f));
            for (size_t i = 0; i < n; i++) {
                if (!std::isfinite(s.y[i])) continue;
                float x = X(s.x[i]) + off - w * .5f, y = clampf(Y(s.y[i]), r.y - 8, r.b() + 8);
                if (x > r.r() || x + w < r.x) continue;
                bool hot = has && s.x[i] == at, up = y <= base;
                gradient({x, std::min(y, base), w, fabsf(base - y)}, std::min(4.f, w * .3f), fade(s.color, hot ? 1.f : .9f), fade(s.color, hot ? .8f : .55f), true, up ? C_TL | C_TR : C_BL | C_BR);
            }
        } else if (s.kind == MG_CHART_SCATTER) {
            for (size_t i = 0; i < n; i++) if (std::isfinite(s.y[i]) && s.x[i] >= x0 && s.x[i] <= x1) circle(X(s.x[i]), Y(s.y[i]), has && s.x[i] == at ? 4.5f : 3.f, fade(s.color, .85f));
        } else {
            // With more points than pixels, each column shows its lowest and highest value, so no spike gets lost.
            std::vector<std::pair<float, float>> p; // screen points
            bool dense = n > (size_t)(r.w * 2);
            float col = -1e30f, lo = 0, hi = 0, first = 0, last = 0;
            auto flush = [&] {
                if (col < -1e29f) return;
                p.push_back({col, first});
                if (hi - lo > .5f) { p.push_back({col, lo}); p.push_back({col, hi}); }
                p.push_back({col, last});
            };
            for (size_t i = 0; i < n; i++) {
                // Keep one point beyond each side, so lines run to the edge.
                if ((i + 1 < n && s.x[i + 1] < x0) || (i > 0 && s.x[i - 1] > x1)) continue;
                if (!std::isfinite(s.y[i])) { flush(); col = -1e30f; p.push_back({NAN, NAN}); continue; }
                float x = X(s.x[i]), y = clampf(Y(s.y[i]), r.y - r.h * 4, r.b() + r.h * 4);
                if (!dense) { p.push_back({x, y}); continue; }
                x = floorf(x);
                if (x != col) { flush(); col = x; first = lo = hi = y; }
                lo = std::min(lo, y); hi = std::max(hi, y); last = y;
            }
            if (dense) flush();
            float sc = g->scale;
            if (s.kind == MG_CHART_AREA)
                for (size_t i = 1; i < p.size(); i++) {
                    if (!(p[i].first > p[i - 1].first)) continue; // also skips gaps
                    float a = std::max(p[i - 1].first, r.x), b = std::min(p[i].first, r.r());
                    if (b <= a) continue;
                    auto line_at = [&](float x) { return lerpf(p[i - 1].second, p[i].second, (x - p[i - 1].first) / (p[i].first - p[i - 1].first)); };
                    float ya = clampf(line_at(a), r.y, r.b()), yb = clampf(line_at(b), r.y, r.b());
                    a = floorf(a * sc + .5f) / sc; b = floorf(b * sc + .5f) / sc;
                    if (b <= a) continue;
                    if (Inst* q = push(K_AREA, {a, std::min(ya, yb) - 1, b - a, r.b() - std::min(ya, yb) + 1}, fade(s.color, .38f))) {
                        q->c1 = q->c0 & 0xFFFFFFu;
                        q->uv[0] = ya * sc; q->uv[1] = yb * sc; q->uv[2] = r.y * sc; q->uv[3] = r.b() * sc;
                    }
                }
            for (size_t i = 1; i < p.size(); i++) if (std::isfinite(p[i].second) && std::isfinite(p[i - 1].second)) line(p[i - 1].first, p[i - 1].second, p[i].first, p[i].second, 1.8f, s.color);
            if (p.size() == 1) circle(p[0].first, p[0].second, 3, s.color);
        }
    }
    if (has) rect({X(at) - .5f, r.y, 1, r.h}, 0, fade(T(MG_COL_TEXT), bars ? .06f : .22f));
    clip_pop();
    if (has) {
        struct Line { Col c; std::string name, value; };
        std::vector<Line> lines;
        float w1 = 0, w2 = 0;
        for (auto& s : c.series) {
            if (s.hidden || lines.size() >= 12) continue;
            for (size_t i = 0; i < s.x.size(); i++) if (s.x[i] == at && std::isfinite(s.y[i])) {
                if (s.kind != MG_CHART_BARS && s.y[i] >= y0 && s.y[i] <= y1) { circle(X(at), Y(s.y[i]), 4.5f, T(MG_COL_WINDOW)); circle(X(at), Y(s.y[i]), 3, s.color); }
                lines.push_back({s.color, std::string(s.name.c_str(), label_end(s.name.c_str())), number(c.axis[1].format, s.y[i], s.y[i] == roundf(s.y[i]) ? 1.f : sy * .1f)});
                w1 = std::max(w1, text_w(lines.back().name.c_str(), nullptr, fs, 0)); w2 = std::max(w2, text_w(lines.back().value.c_str(), nullptr, fs, 1));
                break;
            }
        }
        std::string head = (lx ? c.axis[0].label + " " : "") + number(c.axis[0].format, at, at == roundf(at) ? 1.f : sx * .1f);
        float w = std::max(text_w(head.c_str(), nullptr, fs, 1), 18 + w1 + 16 + w2) + 20, hh = 26 + lines.size() * 18.f;
        Rect b{X(at) + 12, clampf(g->my - hh * .5f, r.y, std::max(r.y, r.b() - hh)), w, hh};
        if (b.r() > o.r()) b.x = X(at) - 12 - w;
        shadow(b, 7, 12, T(MG_COL_SHADOW));
        panel(b, 7, popup_bg(), fade(T(MG_COL_BORDER), 1.5f));
        text(b.x + 10, b.y + 13, fs, 1, T(MG_COL_TEXT), head.c_str());
        for (size_t i = 0; i < lines.size(); i++) {
            float y = b.y + 31 + i * 18;
            circle(b.x + 14, y, 3.5f, lines[i].c);
            text(b.x + 24, y, fs, 0, T(MG_COL_TEXT_DIM), lines[i].name.c_str());
            text(b.r() - 10 - text_w(lines[i].value.c_str(), nullptr, fs, 1), y, fs, 1, T(MG_COL_TEXT), lines[i].value.c_str());
        }
    }
    if (c.series.empty()) text_center(r, fs + 1, 0, T(MG_COL_TEXT_FAINT), "No data");
    set_last(c.id, o, mouse_in(o));
    c.series.clear();
}

void mg_donut(const char* label, const char* const* names, const float* v, int n, float h) {
    if (!g || g->lay.empty() || !names || !v || n <= 0) return;
    u64 id = widget_id(label);
    if (g->cards.size()) g->cards.back().items++;
    Rect o = alloc(0, h > 0 ? h : 170);
    float total = 0, fs = fsz() - 1;
    for (int i = 0; i < n; i++) if (v[i] > 0 && std::isfinite(v[i])) total += v[i];
    float size = std::min(o.h, o.w * .5f), th = std::max(8.f, size * .13f), rd = size * .5f - th * .5f - 2, cx = o.x + size * .5f, cy = o.cy();
    float dx = g->mx - cx, dy = g->my - cy, d = sqrtf(dx * dx + dy * dy), ang = atan2f(dx, -dy);
    if (ang < 0) ang += 2 * PI;
    bool over = mouse_in(o);
    int hot = -1;
    float lx = o.x + size + 18, lh = std::min(24.f, o.h / n), ly = o.cy() - lh * n * .5f, from = 0;
    for (int i = 0; i < n && total > 0; i++) {
        float k = std::max(0.f, v[i]) / total * 2 * PI;
        if (over && ((fabsf(d - rd) < th && ang >= from && ang < from + k) || Rect{lx, ly + lh * i, o.r() - lx, lh}.has(g->mx, g->my))) hot = i;
        from += k;
    }
    arc(cx, cy, rd, th, 0, 2 * PI - .001f, fade(T(MG_COL_TEXT), .06f), fade(T(MG_COL_TEXT), .06f));
    from = 0;
    float grown = anim(id, 0, 1, 7);
    for (int i = 0; i < n && total > 0; i++) {
        float k = std::max(0.f, v[i]) / total * 2 * PI * grown, half = th * .5f / rd, space = k > half * 2.6f ? half + .025f : k * .4f;
        Col c = fade(series_color((size_t)i), hot < 0 || hot == i ? 1.f : .4f);
        if (k > .001f) arc(cx, cy, rd, hot == i ? th + 3 : th, from + space - PI * .5f, from + std::max(space + .001f, k - space) - PI * .5f, c, c);
        from += k;
        std::string p = std::to_string((int)lroundf(total > 0 ? std::max(0.f, v[i]) / total * 100 : 0)) + "%";
        float y = ly + lh * (i + .5f), w = text_w(p.c_str(), nullptr, fs, 1);
        rect({lx, y - 4.5f, 9, 9}, 3, c);
        text_fit(lx + 16, y, o.r() - lx - 24 - w, fs, 0, hot == i ? T(MG_COL_TEXT) : T(MG_COL_TEXT_DIM), names[i], label_end(names[i]));
        text(o.r() - w - 2, y, fs, 1, T(MG_COL_TEXT), p.c_str());
    }
    float shown = hot >= 0 ? v[hot] : total;
    text_center({cx - rd, cy - 18, rd * 2, 22}, fs + 6, 1, T(MG_COL_TEXT), number("", shown, shown == floorf(shown) ? 1.f : .1f).c_str());
    text_center({cx - rd + th, cy + 4, (rd - th) * 2, 16}, fs - 1.5f, 0, T(MG_COL_TEXT_FAINT), hot >= 0 ? names[hot] : "Total", hot >= 0 ? label_end(names[hot]) : nullptr);
    set_last(id, o, over);
}

void mg_heatmap(const char* label, const float* v, int rows, int cols, float lo, float hi, float h) {
    if (!g || g->lay.empty() || !v || rows <= 0 || cols <= 0) return;
    u64 id = widget_id(label);
    if (g->cards.size()) g->cards.back().items++;
    Rect o = alloc(0, h > 0 ? h : std::min(320.f, rows * 22.f));
    if (!(lo < hi)) {
        lo = 1e30f; hi = -1e30f;
        for (int i = 0; i < rows * cols; i++) if (std::isfinite(v[i])) { lo = std::min(lo, v[i]); hi = std::max(hi, v[i]); }
        if (!(lo < hi)) { lo = lo > 1e29f ? 0 : lo - 1; hi = lo + 2; }
    }
    float cw = o.w / cols, chh = o.h / rows, gap = std::min(cw, chh) > 7 ? 2.f : 0.f;
    int hx = -1, hy = -1;
    if (mouse_in(o) && g->active == 0) { hx = std::min(cols - 1, (int)((g->mx - o.x) / cw)); hy = std::min(rows - 1, (int)((g->my - o.y) / chh)); }
    Col a = mix(T(MG_COL_FIELD), T(MG_COL_ACCENT), .06f), b = mix(T(MG_COL_ACCENT), T(MG_COL_FIELD), .15f), c = mix(T(MG_COL_ACCENT2), T(MG_COL_TEXT), .35f);
    a.a = 1;
    float glow = g->emit;
    g->emit = 0; // a wall of accent color would drown everything in light
    for (int y = 0; y < rows; y++)
        for (int x = 0; x < cols; x++) {
            float q = v[y * cols + x];
            if (!std::isfinite(q)) continue;
            float k = clampf((q - lo) / (hi - lo), 0, 1);
            Rect e{o.x + x * cw, o.y + y * chh, cw - gap, chh - gap};
            if (gap == 0) e = {e.x, e.y, cw + .5f, chh + .5f};
            rect(e, gap > 0 ? 3.f : 0.f, k < .6f ? mix(a, b, k / .6f) : mix(b, c, (k - .6f) / .4f));
            if (x == hx && y == hy) border(e, gap > 0 ? 3.f : 0.f, 1.5f, T(MG_COL_TEXT));
        }
    g->emit = glow;
    set_last(id, o, hx >= 0);
    if (hx >= 0) mg_tooltip(("Row " + std::to_string(hy + 1) + ", column " + std::to_string(hx + 1) + ": " + number("", v[hy * cols + hx], (hi - lo) * .01f)).c_str());
}
}
