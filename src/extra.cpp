// Vectors, knobs, dates, suggestions, submenus, the command palette, Markdown, undo, gamepad, inspector and theme editor.
#include "internal.h"

using namespace mg;

namespace {

// Drag sideways to change, click to type. Returns true when v changed.
bool drag_number(u64 id, const Rect& r, float& v, float step, const char* format, const char* mark, Col markColor) {
    u64 nid = hash(id, "num");
    float before = v, tx = r.x;
    State& s = st(id);
    bool typing = g->numId == nid;
    float hv = anim(id, 0, mouse_in(r) || typing ? 1.f : 0.f);
    field(r, hv, typing ? 1.f : 0.f);
    if (mark) {
        rect({r.x + 1, r.y + 1, 18, r.h - 2}, std::max(0.f, M(MG_METRIC_FIELD_RADIUS) - 1), fade(markColor, .16f), C_TL | C_BL);
        text_center({r.x, r.y, 19, r.h}, fsz() - 2, 1, markColor, mark);
        tx += 19;
    }
    Rect in{tx + 5, r.y + 2, std::max(8.f, r.r() - tx - 10), r.h - 4};
    if (typing) {
        bool done = false;
        if (g->numStart) { g->focus = nid; g->numStart = false; g->focusVisible = false; }
        edit_line(nid, in, g->numBuf, sizeof g->numBuf, nullptr, 0, false, &done);
        if (done || g->focus != nid) {
            char* e;
            float q = strtof(g->numBuf, &e);
            if (e != g->numBuf && std::isfinite(q)) v = q;
            g->numId = 0;
        }
        return v != before;
    }
    Hit h = hit(id, r);
    if (h.hover || h.held) g->cursor = 3;
    if (h.held && g->pressed[0]) { s.a[2] = v; s.a[3] = 0; }
    if (h.held && !g->pressed[0]) {
        float d = g->mx - g->lastClickX;
        if (fabsf(d) > 3) s.a[3] = 1;
        if (s.a[3] > 0) v = s.a[2] + roundf(d / 3) * step * (g->mods & 1 ? 10.f : g->mods & 4 ? .1f : 1.f);
    }
    bool type = h.click && !(s.a[3] > 0);
    if (h.click) s.a[3] = 0;
    if (h.focus) { if (take_key(262)) v += step; if (take_key(263)) v -= step; }
    if (type) { g->numId = nid; g->numStart = true; g->animating = true; snprintf(g->numBuf, sizeof g->numBuf, "%g", (double)v); }
    text_fit(in.x, in.cy(), in.w, fsz() - .5f, 0, T(MG_COL_TEXT), fmt_float(format, v).c_str());
    focus_ring(h, r, M(MG_METRIC_FIELD_RADIUS));
    return v != before;
}

int days_in(int y, int m) {
    static const int d[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    return m == 2 && ((y % 4 == 0 && y % 100 != 0) || y % 400 == 0) ? 29 : d[(m - 1) % 12];
}
int weekday(int y, int m, int d) { // Monday = 0
    static const int t[] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
    if (m < 3) y--;
    return (y + y / 4 - y / 100 + y / 400 + t[m - 1] + d + 6) % 7;
}
const char* const MONTHS[] = {"January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December"};

char lower(char c) { return c >= 'A' && c <= 'Z' ? (char)(c + 32) : c; }
// How well the typed letters match, in order. 0 = not at all.
int match(const char* s, const char* e, const std::string& q) {
    if (q.empty()) return 1;
    int score = 0, run = 0;
    size_t k = 0;
    for (const char* p = s; p < e && k < q.size(); p++) {
        if (q[k] == ' ') { k++; run = 0; if (k >= q.size()) break; }
        bool start = p == s || p[-1] == ' ' || p[-1] == ':' || p[-1] == '-' || p[-1] == '/';
        if (lower(*p) == lower(q[k])) { score += 1 + run * 3 + (start ? 6 : 0) + (p == s ? 4 : 0); run++; k++; } else run = 0;
    }
    while (k < q.size() && q[k] == ' ') k++;
    return k < q.size() ? 0 : score * 8 + std::max(1, 40 - (int)(e - s) / 2);
}

struct Entry { u64 id; std::string label, icon, key; int score; };
struct Palette { bool open = false, fresh = false; u64 chosen = 0; int chosenFrame = 0; char text[128] = {}; int at = 0; std::vector<Entry> items; bool drawing = false; } pal;

struct Mark { const char *s, *e; int bold; int link; bool dim, code; };

} // namespace

namespace mg {
void extra_clear() { pal = Palette(); }
}

namespace mg {
const char* const COLOR_TITLES[] = {"Background", "Background 2", "Window", "Sidebar", "Card", "Field", "Border", "Text", "Text, dim", "Text, faint", "Accent", "Accent 2", "On accent", "Danger", "Success", "Warning", "Shadow"};
const MetricInfo METRIC_INFO[] = {
        {"Window corners", "MG_METRIC_WINDOW_RADIUS", 0, 40, "%.0f"}, {"Card corners", "MG_METRIC_CARD_RADIUS", 0, 30, "%.0f"}, {"Field corners", "MG_METRIC_FIELD_RADIUS", 0, 17, "%.0f"},
        {"Font size", "MG_METRIC_FONT_SIZE", 10, 20, "%.1f"}, {"Row height", "MG_METRIC_ROW_HEIGHT", 20, 48, "%.0f"}, {"Padding", "MG_METRIC_PADDING", 4, 30, "%.0f"},
        {"Gap", "MG_METRIC_GAP", 2, 26, "%.0f"}, {"Glass", "MG_METRIC_GLASS", 0, 1, "%.2f"}, {"Glow", "MG_METRIC_GLOW", 0, 1, "%.2f"}, {"Solid selection", "MG_METRIC_SOLID", 0, 1, "%.0f"},
        {"Corner smoothing", "MG_METRIC_SMOOTHING", 0, 1, "%.2f"}, {"Border width", "MG_METRIC_BORDER_WIDTH", 0, 4, "%.1f"}, {"Shadow", "MG_METRIC_SHADOW", 0, 2, "%.2f"},
        {"Menu corners", "MG_METRIC_POPUP_RADIUS", -1, 30, "%.0f"}, {"Button corners", "MG_METRIC_BUTTON_RADIUS", -1, 24, "%.0f"}, {"Switch corners", "MG_METRIC_SWITCH_RADIUS", -1, 10, "%.0f"},
        {"Checkbox corners", "MG_METRIC_CHECK_RADIUS", -1, 10, "%.0f"}, {"Knob corners", "MG_METRIC_KNOB_RADIUS", -1, 10, "%.0f"}, {"Knob size", "MG_METRIC_KNOB_SIZE", 6, 19, "%.0f"},
        {"Track height", "MG_METRIC_TRACK_HEIGHT", 1, 16, "%.0f"}, {"Scrollbar", "MG_METRIC_SCROLLBAR", 0, 12, "%.0f"}, {"Header height", "MG_METRIC_HEADER_HEIGHT", 36, 90, "%.0f"},
        {"Icon lines", "MG_METRIC_ICON_STROKE", .8f, 3.5f, "%.1f"}, {"Motion speed", "MG_METRIC_MOTION_SPEED", .1f, 4, "%.2f"}, {"Bounce", "MG_METRIC_BOUNCE", 0, 1, "%.2f"}, {"Liquid glass", "MG_METRIC_LIQUID", 0, 1, "%.0f"},
        {"Glass blur", "MG_METRIC_GLASS_BLUR", 0, 1, "%.2f"}, {"Glass refraction", "MG_METRIC_GLASS_REFRACTION", 0, 1, "%.2f"}, {"Glass color fringes", "MG_METRIC_GLASS_DISPERSION", 0, 1, "%.2f"},
        {"Glass highlight", "MG_METRIC_GLASS_HIGHLIGHT", 0, 1, "%.2f"}, {"Glass edge width", "MG_METRIC_GLASS_DEPTH", 2, 60, "%.0f"}, {"Glass light angle", "MG_METRIC_GLASS_LIGHT", -1, 360, "%.0f"}};
static_assert(sizeof COLOR_TITLES / sizeof *COLOR_TITLES == MG_COL_COUNT && sizeof METRIC_INFO / sizeof *METRIC_INFO == MG_METRIC_COUNT, "one line for each");
}
extern "C" {

// ---- numbers -------------------------------------------------------------------------------

int mg_vector(const char* label, float* v, int n, float step, const char* format) {
    Row o;
    if (!v || !label || n < 1) return 0;
    n = std::min(n, 4);
    bool has = label_end(label) != label, wide = false;
    if (has && g && !g->lay.empty()) wide = (top().flow == Flow::V || top().flow == Flow::Cell) && top().w > 130.f + n * 74;
    if (!row(label, has && !wide ? 52.f : 30.f, o)) return 0;
    float was[4], x[4];
    for (int i = 0; i < n; i++) was[i] = v[i];
    bool ch = persist(o.id, 'f', n, v, nullptr);
    if (step <= 0) step = .1f;
    Rect r{o.r.x, o.r.y, o.r.w, 30};
    if (has) {
        if (wide) { float lw = std::max(110.f, o.r.w - n * 110.f); text_fit(r.x, r.cy(), lw - 8, fsz(), 0, T(MG_COL_TEXT_DIM), label, label_end(label)); r.x += lw; r.w -= lw; }
        else { text_fit(r.x, r.y + 8, r.w, fsz(), 0, T(MG_COL_TEXT_DIM), label, label_end(label)); r.y += 21; }
    }
    static const char* const marks[] = {"X", "Y", "Z", "W"};
    const Col cs[] = {T(MG_COL_DANGER), T(MG_COL_SUCCESS), mix(hex(0x4C8DFFFF), T(MG_COL_ACCENT2), .2f), T(MG_COL_WARNING)};
    float gap = 6, w = (r.w - gap * (n - 1)) / n;
    for (int i = 0; i < n; i++) {
        x[i] = v[i];
        if (drag_number(hash(o.id, marks[i]), {r.x + i * (w + gap), r.y, w, 30}, x[i], step, format, n > 1 ? marks[i] : nullptr, cs[i])) ch = true;
        v[i] = std::isfinite(x[i]) ? x[i] : was[i];
    }
    set_last(o.id, o.r, mouse_in(o.r));
    persist(o.id, 'f', n, v, nullptr);
    return ch;
}
int mg_knob(const char* label, float* v, float lo, float hi, const char* format) {
    Row o;
    if (!v || !label || !g || g->lay.empty()) return 0;
    if (hi < lo) std::swap(lo, hi);
    if (filtered(label)) return 0;
    o.id = widget_id(label);
    g->desc.clear();
    o.r = alloc(top().flow == Flow::H ? 74.f : 0.f, 104);
    bool ch = persist(o.id, 'f', 1, v, nullptr);
    float before = *v, cx = o.r.cx(), cy = o.r.y + 38, rd = 28;
    State& s = st(o.id);
    Hit h = hit(o.id, {cx - 36, o.r.y + 2, 72, 72});
    if (h.held && g->pressed[0]) { s.a[2] = *v; s.a[3] = g->my; }
    if (h.held && !g->pressed[0]) {
        float d = (s.a[3] - g->my + g->mx - g->lastClickX) / (g->mods & 1 ? 1100.f : 170.f);
        *v = clampf(s.a[2] + d * (hi - lo), lo, hi);
        g->cursor = 4;
    }
    if (h.focus) { float d = (take_key(262) ? 1.f : 0.f) - (take_key(263) ? 1.f : 0.f); if (d != 0) *v = clampf(*v + d * (hi - lo) / 100, lo, hi); }
    float typed;
    std::string t = fmt_float(format, *v);
    float tw = std::max(64.f, text_w(t.c_str(), nullptr, fsz() - .5f, 0) + 4), right = g->numId == hash(o.id, "num") ? cx + 32 : cx + text_w(t.c_str(), nullptr, fsz() - .5f, 0) * .5f;
    if (value_text(o.id, {right - tw, o.r.y + 85, tw, 18}, t, *v, &typed)) *v = clampf(typed, lo, hi);
    float k = hi > lo ? clampf((*v - lo) / (hi - lo), 0, 1) : 0;
    float a = h.held ? k : anim(o.id, 0, k, 20), hv = anim(o.id, 1, h.held ? 1.f : h.hover ? .6f : 0.f);
    if (h.held) { s.a[0] = k; s.set |= 1; }
    float from = PI * .75f, sweep = PI * 1.5f, at = from + sweep * a;
    arc(cx, cy, rd + 4, 4, from, from + sweep, fade(T(MG_COL_TEXT), .1f), fade(T(MG_COL_TEXT), .1f));
    if (a > .003f) arc(cx, cy, rd + 4, 4, from, at, T(MG_COL_ACCENT), T(MG_COL_ACCENT2));
    shadow({cx - 20, cy - 17, 40, 40}, 20, 9, T(MG_COL_SHADOW));
    Col top_ = mix(T(MG_COL_FIELD), T(MG_COL_TEXT), .14f + .06f * hv), low = mix(T(MG_COL_FIELD), T(MG_COL_TEXT), .03f);
    top_.a = low.a = 1;
    gradient({cx - 21, cy - 21, 42, 42}, 21, top_, low, true);
    line(cx + cosf(at) * 9, cy + sinf(at) * 9, cx + cosf(at) * 16, cy + sinf(at) * 16, 3, T(MG_COL_ACCENT2));
    text_center({o.r.x, o.r.y + 68, o.r.w, 18}, fsz() - .5f, 0, T(MG_COL_TEXT_DIM), label, label_end(label));
    focus_ring(h, {cx - 34, cy - 34, 68, 68}, 34);
    set_last(o.id, o.r, mouse_in(o.r));
    ch = ch || *v != before;
    persist(o.id, 'f', 1, v, nullptr);
    return ch;
}
int mg_slider_vertical(const char* label, float* v, float lo, float hi, float height, const char* format) {
    if (!v || !label || !g || g->lay.empty() || filtered(label)) return 0;
    if (hi < lo) std::swap(lo, hi);
    if (height <= 0) height = 160;
    u64 id = widget_id(label);
    g->desc.clear();
    Rect r = alloc(top().flow == Flow::H ? 54.f : 0.f, height);
    bool ch = persist(id, 'f', 1, v, nullptr), has = label_end(label) != label;
    float before = *v, cx = r.cx();
    Rect t{cx - 2.5f, r.y + 30, 5, std::max(10.f, r.h - 40 - (has ? 20.f : 0.f))};
    Hit h = hit(id, {cx - 14, t.y - 8, 28, t.h + 16});
    if (h.held || h.click) *v = lerpf(hi, lo, clampf((g->my - t.y) / t.h, 0, 1));
    if (h.focus) { if (take_key(265)) *v += (hi - lo) / 100; if (take_key(264)) *v -= (hi - lo) / 100; }
    if (*v != before) *v = clampf(*v, lo, hi);
    float k = hi > lo ? clampf((*v - lo) / (hi - lo), 0, 1) : 0, a = h.held ? k : anim(id, 0, k, 22), hv = anim(id, 1, h.held ? 1.f : h.hover ? .6f : 0.f);
    if (h.held) { State& s = st(id); s.a[0] = k; s.set |= 1; }
    rect(t, 2.5f, mix(T(MG_COL_FIELD), T(MG_COL_TEXT), .07f));
    float y = t.b() - t.h * a;
    Rect f{t.x, y, t.w, t.b() - y};
    if (f.h > 3) { shadow(f, 2.5f, 8, fade(T(MG_COL_ACCENT), (.35f + .35f * hv) * M(MG_METRIC_GLOW))); gradient(f, 2.5f, T(MG_COL_ACCENT2), mix(T(MG_COL_ACCENT), T(MG_COL_FIELD), .35f), true); }
    float rd = 6.5f + 1.2f * hv;
    shadow({cx - rd, y - rd + 1, rd * 2, rd * 2}, rd, 4, {0, 0, 0, .35f});
    circle(cx, y, rd, g->thTo.c[MG_COL_WINDOW].r > .8f ? T(MG_COL_ACCENT) : hex(0xFFFFFFFF));
    text_center({r.x, r.y + 2, r.w, 16}, fsz() - 1, 0, T(MG_COL_TEXT), fmt_float(format, *v).c_str());
    if (has) text_center({r.x, r.b() - 18, r.w, 18}, fsz() - 1, 0, T(MG_COL_TEXT_DIM), label, label_end(label));
    focus_ring(h, {cx - 12, t.y - 8, 24, t.h + 16}, 12);
    set_last(id, r, mouse_in(r));
    ch = ch || *v != before;
    persist(id, 'f', 1, v, nullptr);
    return ch;
}

// ---- date -----------------------------------------------------------------------------------------

// One month to choose a day from. s.a[0] and s.a[1]: the month on show.
static bool month_page(u64 pid, State& s, int& y, int& m, int& d) {
    bool ch = false;
    int vy = std::max(1, std::min(9999, (int)s.a[0])), vm = std::max(1, std::min(12, (int)s.a[1]));
    Rect hd = alloc(0, 32);
    for (int i = 0; i < 2; i++) {
        Rect b{i ? hd.r() - 30 : hd.x + 2, hd.y + 2, 28, 28};
        Hit k = hit(hash(pid, i ? "next" : "prev"), b);
        if (k.hover) rect(b, 6, fade(T(MG_COL_TEXT), .08f));
        icon(i ? "chevron-right" : "chevron-left", b.cx(), b.cy(), 13, T(MG_COL_TEXT_DIM));
        focus_ring(k, b, 6);
        if (k.click) { vm += i ? 1 : -1; if (vm < 1) { vm = 12; vy--; } if (vm > 12) { vm = 1; vy++; } vy = std::max(1, std::min(9999, vy)); s.a[0] = (float)vy; s.a[1] = (float)vm; }
    }
    text_center(hd, fsz(), 1, T(MG_COL_TEXT), (std::string(MONTHS[vm - 1]) + " " + std::to_string(vy)).c_str());
    Rect wk = alloc(0, 20);
    float cw = wk.w / 7;
    static const char* const names[] = {"Mo", "Tu", "We", "Th", "Fr", "Sa", "Su"};
    for (int i = 0; i < 7; i++) text_center({wk.x + cw * i, wk.y, cw, 20}, fsz() - 2, 0, T(MG_COL_TEXT_FAINT), names[i]);
    int first = weekday(vy, vm, 1), n = days_in(vy, vm);
    Rect grid = alloc(0, 6 * 32.f);
    for (int i = 1; i <= n; i++) {
        int at = first + i - 1;
        Rect c{grid.x + cw * (at % 7) + 2, grid.y + 32.f * (at / 7) + 2, cw - 4, 28};
        std::string num = std::to_string(i);
        Hit k = hit(hash(pid, num.c_str()), c);
        bool on = i == d && vm == m && vy == y;
        if (on) gradient(c, 7, T(MG_COL_ACCENT2), T(MG_COL_ACCENT), true); else if (k.hover) rect(c, 7, fade(T(MG_COL_TEXT), .08f));
        text_center(c, fsz() - .5f, on, on ? T(MG_COL_ON_ACCENT) : at % 7 > 4 ? T(MG_COL_TEXT_DIM) : T(MG_COL_TEXT), num.c_str());
        focus_ring(k, c, 7);
        if (k.click) { ch = true; y = vy; m = vm; d = i; }
    }
    return ch;
}

int mg_calendar(const char* label, int* year, int* month, int* day) {
    if (!g || g->lay.empty() || !label || !year || !month || !day || filtered(label)) return 0;
    const u64 id = widget_id(label);
    float f[3] = {(float)*year, (float)*month, (float)*day};
    int ch = persist(id, 'f', 3, f, nullptr);
    int y = std::max(1, std::min(9999, (int)f[0])), m = std::max(1, std::min(12, (int)f[1])), d = std::max(1, std::min(days_in(y, m), (int)f[2]));
    State& s = st(hash(id, "page")); // a[2], a[3]: what was chosen, so a new day from outside turns the page
    if ((int)s.a[0] < 1 || (int)s.a[2] != y || (int)s.a[3] != m) { s.a[0] = s.a[2] = (float)y; s.a[1] = s.a[3] = (float)m; }
    const Rect o = alloc(top().flow == Flow::H ? 252.f : 0.f, 272);
    panel(o, M(MG_METRIC_CARD_RADIUS), mix(T(MG_COL_CARD), T(MG_COL_FIELD), .4f), T(MG_COL_BORDER));
    lay_push(Flow::V, o.inset(8), 4);
    if (month_page(id, s, y, m, d)) { ch = ch || y != (int)f[0] || m != (int)f[1] || d != (int)f[2]; s.a[2] = (float)y; s.a[3] = (float)m; }
    lay_pop();
    set_last(id, o, mouse_in(o));
    f[0] = (float)y; f[1] = (float)m; f[2] = (float)d;
    persist(id, 'f', 3, f, nullptr);
    if (ch) { *year = y; *month = m; *day = d; }
    return ch;
}
int mg_date(const char* label, int* year, int* month, int* day) {
    Row o;
    if (!year || !month || !day || !label || !row(label, 34, o)) return 0;
    float f[3] = {(float)*year, (float)*month, (float)*day};
    int ch = persist(o.id, 'f', 3, f, nullptr);
    int y = std::max(1, std::min(9999, (int)f[0])), m = std::max(1, std::min(12, (int)f[1])), d = std::max(1, std::min(days_in(y, m), (int)f[2]));
    Rect r = o.r;
    r.h = 34;
    u64 pid = hash(o.id, "calendar");
    Hit h = hit(o.id, r);
    State& s = st(pid); // a[0], a[1]: the month on show
    if (h.click) { popup_open(pid, false); s.a[0] = (float)y; s.a[1] = (float)m; }
    float a = anim(o.id, 0, popup_is_open(pid) ? 1.f : 0.f), hv = anim(o.id, 1, h.hover ? 1.f : 0.f);
    field(r, hv, a);
    text_fit(r.x + 11, r.cy(), r.w * .5f, fsz(), 0, T(MG_COL_TEXT_DIM), label, label_end(label));
    std::string t = std::to_string(d) + " " + std::string(MONTHS[m - 1], 3) + " " + std::to_string(y);
    float w = text_w(t.c_str(), nullptr, fsz(), 0);
    text(label_end(label) != label ? r.r() - 34 - w : r.x + 11, r.cy(), fsz(), 0, T(MG_COL_TEXT), t.c_str());
    icon("calendar", r.r() - 18, r.cy(), 14, mix(T(MG_COL_TEXT_FAINT), T(MG_COL_TEXT), std::max(a, hv)));
    focus_ring(h, r, M(MG_METRIC_FIELD_RADIUS));
    set_last(o.id, r, h.hover);
    Item keep = g->last;
    if (popup_begin(pid, {r.r() - 252, r.y, 252, r.h}, 252, 330)) {
        const int was[3] = {y, m, d};
        if (month_page(pid, s, y, m, d)) { ch = ch || y != was[0] || m != was[1] || d != was[2]; mg_popup_close(); }
        popup_end();
    }
    g->last = keep;
    f[0] = (float)y; f[1] = (float)m; f[2] = (float)d;
    persist(o.id, 'f', 3, f, nullptr);
    if (ch) { *year = y; *month = m; *day = d; }
    return ch;
}

// ---- suggestions -------------------------------------------------------------------------------------

int mg_input_suggest(const char* label, char* buf, int cap, const char* hint, const char* const* items, int n) {
    if (!g || g->lay.empty() || !buf || cap < 2 || !label) return 0;
    // The field takes Enter and the arrows for itself, so the list gets them first.
    u64 id = hash_id(label), pid = hash(id, "suggest");
    State& s = st(pid); // a[0]: chosen line, a[1]: open
    bool open = popup_is_open(pid), enter = false;
    int move = 0;
    if (open) { if (take_key(264)) move = 1; if (take_key(265)) move = -1; enter = take_key(257) || take_key(335); }
    int ch = mg_input_text(label, buf, cap, hint, 0);
    Item keep = g->last;
    if (keep.id != id) return ch; // hidden by the filter
    std::vector<std::pair<int, int>> found;
    std::string q = buf;
    for (int i = 0; items && i < n; i++) if (int m = match(items[i], label_end(items[i]), q)) if (std::string(items[i], label_end(items[i])) != q) found.push_back({-m, i});
    std::stable_sort(found.begin(), found.end(), [](auto& a, auto& b) { return a.first < b.first; });
    if (found.size() > 8) found.resize(8);
    bool on = g->focus == id;
    if (on && ch && !q.empty() && !found.empty() && !open) { popup_open(pid, false); s.a[0] = 0; open = true; }
    if (open && (!on || q.empty() || found.empty())) { popups_drop((size_t)g->popLevel); open = false; }
    if (!open) return ch;
    int at = std::max(0, std::min((int)found.size() - 1, (int)s.a[0] + move)), pick = -1;
    if (ch) at = 0;
    if (popup_begin(pid, keep.r, keep.r.w, 292)) {
        for (int i = 0; i < (int)found.size(); i++) {
            const char* t = items[found[(size_t)i].second];
            Rect r = alloc(0, 29);
            bool over = mouse_in(r);
            if (over && (g->mx != g->pmx || g->my != g->pmy)) at = i;
            if (i == at) rect(r, M(MG_METRIC_FIELD_RADIUS) - 1, fade(T(MG_COL_ACCENT), .2f));
            text_fit(r.x + 10, r.cy(), r.w - 20, fsz(), 0, i == at ? T(MG_COL_TEXT) : T(MG_COL_TEXT_DIM), t, label_end(t));
            if (over && g->pressed[0]) { pick = i; g->pressClaimed = true; g->pressed[0] = false; }
        }
        popup_end();
    }
    if (enter) pick = at;
    s.a[0] = (float)at;
    if (pick >= 0) {
        const char* t = items[found[(size_t)pick].second];
        size_t len = std::min((size_t)(label_end(t) - t), (size_t)cap - 1);
        while (len > 0 && ((u8)t[len] & 0xC0) == 0x80) len--;
        memcpy(buf, t, len);
        buf[len] = 0;
        g->edit.cur = g->edit.sel = (int)len;
        popups_drop((size_t)g->popLevel);
        std::string v = buf;
        persist(id, 's', 0, nullptr, &v);
        ch = 1;
    }
    g->last = keep;
    return ch;
}

// ---- menus ---------------------------------------------------------------------------------------------------

int mg_submenu_begin(const char* label, const char* ic) {
    Opening scope(Sc::Popup);
    if (!g || g->lay.empty() || !label) return 0;
    float fs = fsz(), fr = M(MG_METRIC_FIELD_RADIUS);
    u64 id = widget_id(label);
    Rect r = alloc(0, rh(30));
    bool open = popup_is_open(id);
    Hit h = hit(id, r);
    State& s = st(id);
    s.a[3] = h.hover && !open ? s.a[3] + g->dt : 0;
    if (h.hover && !open) g->animating = true;
    bool other = g->popups.size() > (size_t)g->popLevel; // moving over it while the next menu is open is not a wish for this one yet
    if (!open && (h.click || s.a[3] > (other ? .22f : .08f) || (h.focus && take_key(262)))) { popup_open(id, false); g->popups.back()->sub = true; open = true; }
    float v = anim(id, 0, open || h.hover ? 1.f : 0.f, 24);
    if (v > 0) rect(r, fr, fade(T(MG_COL_ACCENT), .22f * v));
    icon(ic, r.x + 16, r.cy(), 14, mix(T(MG_COL_TEXT_DIM), T(MG_COL_ACCENT2), v));
    text_fit(r.x + 32, r.cy(), r.w - 56, fs, 0, T(MG_COL_TEXT), label, label_end(label));
    icon("chevron-right", r.r() - 13, r.cy(), 12, T(MG_COL_TEXT_FAINT));
    focus_ring(h, r, fr);
    set_last(id, r, h.hover);
    return popup_begin(id, r, 200, 420, true);
}
void mg_submenu_end(void) { if (!close_scope(Sc::Popup)) return; if (g) popup_end(); }
int mg_menu_check(const char* label, int* v, const char* shortcut) {
    if (!g || !v) return 0;
    int ch = mg_menu_item(label, *v ? "check" : nullptr, shortcut);
    if (ch) *v = !*v;
    return ch;
}

// ---- command palette ----------------------------------------------------------------------------------------------

void mg_palette_open(void) {
    if (!g || pal.open) return;
    pal.open = pal.fresh = true;
    pal.text[0] = 0; pal.at = 0;
    g->idleFrames = 0;
}
int mg_palette_begin(const char* hint) {
    Opening scope(Sc::Palette);
    if (!g) return 0;
    if (pal.drawing) return 0; // begun twice
    u64 id = hash(78, "##palette");
    if (!pal.open && g->popups.empty() && (take_key('K', 2) || take_key('K', 8))) mg_palette_open();
    pal.items.clear();
    pal.drawing = false;
    if (pal.chosen && pal.chosenFrame < g->frame - 1) pal.chosen = 0;
    if (pal.fresh) { int l = g->popLevel; g->popLevel = 0; popup_open(id, true); g->popLevel = l; }
    else if (pal.open && !popup_is_open(id)) pal.open = false; // closed with Escape or a click outside
    if (pal.open && popup_begin(id, {}, 520, g->h - 40)) {
        pal.drawing = true;
        Rect r = alloc(0, 38);
        u64 field_ = hash(id, "text");
        if (pal.fresh) { g->focus = field_; g->focusVisible = false; pal.fresh = false; }
        if (take_key(264)) pal.at++;
        if (take_key(265)) pal.at--;
        if (take_key(257) || take_key(335)) pal.at |= 1 << 20; // run it once the list is known
        field(r, 0, 1);
        icon("search", r.x + 19, r.cy(), 15, T(MG_COL_TEXT_DIM));
        if (edit_line(field_, {r.x + 38, r.y + 2, r.w - 50, r.h - 4}, pal.text, sizeof pal.text, hint && *hint ? hint : "Type a command", 0, false, nullptr)) pal.at = 0;
    }
    return pal.open || pal.chosen;
}
int mg_palette_item(const char* label, const char* ic, const char* shortcut) {
    if (!g || !label) return 0;
    u64 id = hash(79, label);
    if (pal.chosen == id) { pal.chosen = 0; return 1; }
    if (pal.drawing) if (int m = match(label, label_end(label), pal.text)) pal.items.push_back({id, std::string(label, label_end(label)), ic ? ic : "", shortcut ? shortcut : "", m});
    return 0;
}
void mg_palette_end(void) {
    if (!close_scope(Sc::Palette)) return;
    if (!g || !pal.drawing) return;
    pal.drawing = false;
    auto& v = pal.items;
    std::stable_sort(v.begin(), v.end(), [](const Entry& a, const Entry& b) { return a.score > b.score; });
    bool run = pal.at > 1 << 19;
    int n = (int)v.size(), shown = std::min(n, 9);
    int at = run ? pal.at & ((1 << 20) - 1) : pal.at;
    at = n ? (at % n + n) % n : 0;
    int first = std::max(0, std::min(n - shown, at - 4));
    for (int i = first; i < first + shown; i++) {
        const Entry& e = v[(size_t)i];
        Rect r = alloc(0, 34);
        bool over = mouse_in(r);
        if (over && (g->mx != g->pmx || g->my != g->pmy)) at = i;
        if (i == at) rect(r, M(MG_METRIC_FIELD_RADIUS), fade(T(MG_COL_ACCENT), .2f));
        icon(e.icon.c_str(), r.x + 17, r.cy(), 15, i == at ? T(MG_COL_ACCENT2) : T(MG_COL_TEXT_DIM));
        float w = e.key.empty() ? 0 : text_w(e.key.c_str(), nullptr, fsz() - 2, 0) + 14;
        if (w > 0) { rect({r.r() - w - 6, r.cy() - 10, w, 20}, 5, fade(T(MG_COL_TEXT), .07f)); text(r.r() - w + 1, r.cy(), fsz() - 2, 0, T(MG_COL_TEXT_DIM), e.key.c_str()); }
        text_fit(r.x + 36, r.cy(), r.w - 50 - w, fsz(), 0, i == at ? T(MG_COL_TEXT) : mix(T(MG_COL_TEXT_DIM), T(MG_COL_TEXT), .5f), e.label.c_str());
        if (over) g->cursor = 2;
        if (over && g->pressed[0]) { at = i; run = true; g->pressClaimed = true; }
    }
    if (!n) { Rect r = alloc(0, 40); text_center(r, fsz(), 0, T(MG_COL_TEXT_FAINT), "Nothing found"); }
    pal.at = at;
    if (run && n) { pal.chosen = v[(size_t)at].id; pal.chosenFrame = g->frame; pal.open = false; g->animating = true; mg_popup_close(); }
    popup_end();
    if (!pal.open) g->focus = 0;
}

// ---- Markdown -----------------------------------------------------------------------------------------------------------

const char* mg_markdown(const char* src) {
    static std::string clicked;
    if (!g || g->lay.empty() || !src) return nullptr;
    const char* result = nullptr;
    u64 id = widget_id("##markdown");
    std::vector<std::string> urls;
    float fs = fsz();
    const Layout& L = top();
    float left = L.x, full = L.flow == Flow::Cells ? (L.w - L.gap * (L.cols - 1)) / L.cols : L.w;

    // Lays out words of mixed style and returns the height.
    auto flow = [&](const char* s, const char* e, float x0, float w, float size, int bold, Col color, Rect r) {
        std::vector<Mark> marks;
        const char* p = s; const char* from = s;
        int strong = 0; bool soft = false;
        auto cut = [&](const char* to) { if (to > from) marks.push_back({from, to, bold || strong, -1, soft, false}); };
        while (p < e) {
            if (*p == '\\' && p + 1 < e && ispunct((u8)p[1])) { cut(p); from = p + 1; p += 2; }
            else if (*p == '*' && p + 1 < e && p[1] == '*') { cut(p); strong = !strong; p += 2; from = p; }
            else if (*p == '*' && ((soft && p > s && p[-1] != ' ') || (!soft && p + 1 < e && p[1] != ' '))) { cut(p); soft = !soft; p++; from = p; }
            else if (*p == '`') {
                const char* q = (const char*)memchr(p + 1, '`', (size_t)(e - p - 1));
                if (!q) { p++; continue; }
                cut(p); marks.push_back({p + 1, q, 2, -1, false, true}); p = q + 1; from = p;
            } else if (*p == '[') {
                const char* q = (const char*)memchr(p, ']', (size_t)(e - p));
                const char* z = q && q + 1 < e && q[1] == '(' ? (const char*)memchr(q, ')', (size_t)(e - q)) : nullptr;
                if (!z) { p++; continue; }
                cut(p); urls.emplace_back(q + 2, z); marks.push_back({p + 1, q, bold || strong, (int)urls.size() - 1, false, false}); p = z + 1; from = p;
            } else p++;
        }
        cut(e);
        float lh = floorf(size * 1.55f), x = 0, y = 0;
        bool draw = r.w > 0;
        for (auto& m : marks) {
            const char* q = m.s;
            while (q < m.e) {
                const char* z = q;
                while (z < m.e && *z == ' ') z++;
                while (z < m.e && *z != ' ') z++;
                float sz = m.code ? size - .5f : size, ww = text_w(q, z, sz, m.bold);
                if (x > 0 && x + ww > w) { x = 0; y += lh; while (q < z && *q == ' ') q++; ww = text_w(q, z, sz, m.bold); }
                while (ww > w && z > q + 1) { z--; while (z > q + 1 && ((u8)*z & 0xC0) == 0x80) z--; ww = text_w(q, z, sz, m.bold); } // a word wider than the line
                if (draw && z > q) {
                    float X = x0 + x, Y = r.y + y + lh * .5f;
                    Col c = m.dim ? T(MG_COL_TEXT_DIM) : color;
                    if (m.code) { rect({X - 2, Y - lh * .4f, ww + 4, lh * .8f}, 4, fade(T(MG_COL_TEXT), .08f)); c = mix(T(MG_COL_ACCENT2), T(MG_COL_TEXT), .35f); }
                    if (m.link >= 0) {
                        Hit h = hit(hash(id, ("link" + std::to_string(m.link)).c_str()), {X, Y - lh * .5f, ww, lh}, m.s == q);
                        c = mix(T(MG_COL_ACCENT2), T(MG_COL_TEXT), h.hover ? .35f : 0.f);
                        rect({X, Y + size * .55f, ww, 1}, 0, fade(c, h.hover ? .9f : .35f));
                        if (h.click) { clicked = urls[(size_t)m.link]; result = clicked.c_str(); }
                    }
                    text(X, Y, sz, m.bold, c, q, z);
                }
                x += ww;
                q = z;
            }
        }
        return y + lh;
    };
    auto block = [&](const char* s, const char* e, float indent, float size, int bold, Col c) {
        size_t n = urls.size();
        float h = flow(s, e, 0, full - indent, size, bold, c, {});
        urls.resize(n); // measured first, then drawn
        Rect r = alloc(0, h);
        flow(s, e, r.x + indent, full - indent, size, bold, c, {r.x, r.y, std::max(1.f, r.w), h});
        return r;
    };
    const char* p = src;
    std::string para;
    auto finish = [&] { if (!para.empty()) { std::string t; t.swap(para); block(t.data(), t.data() + t.size(), 0, fs, 0, T(MG_COL_TEXT)); } };
    (void)left;
    while (*p) {
        const char* e = p;
        while (*e && *e != '\n') e++;
        const char* next = *e ? e + 1 : e;
        const char* z = e;
        while (z > p && (z[-1] == '\r' || z[-1] == ' ')) z--;
        const char* s = p;
        while (s < z && (*s == ' ' || *s == '\t')) s++;
        float indent = std::min(4.f, (float)((s - p) / 2)) * 16;
        int hashes = 0;
        while (s + hashes < z && s[hashes] == '#') hashes++;
        const char* num = s;
        while (num < z && isdigit((u8)*num)) num++;
        if (z - s >= 3 && !strncmp(s, "```", 3)) {
            finish();
            const char* a = next; const char* b = a;
            while (*b) { const char* q = b; while (*q == ' ') q++; if (!strncmp(q, "```", 3)) break; while (*b && *b != '\n') b++; if (*b) b++; }
            int lines = 0;
            for (const char* q = a; q < b; q++) lines += *q == '\n';
            float lh = floorf(fs * 1.5f);
            Rect r = alloc(0, std::max(1, lines) * lh + 16);
            panel(r, M(MG_METRIC_FIELD_RADIUS), fade(T(MG_COL_FIELD), .8f), T(MG_COL_BORDER));
            clip_push(r);
            float y = r.y + 8 + lh * .5f;
            for (const char* q = a; q < b; y += lh) { const char* w = q; while (w < b && *w != '\n') w++; code_text(r.x + 12, y, fs - .5f, q, w); q = w < b ? w + 1 : w; }
            clip_pop();
            next = b;
            while (*next && *next != '\n') next++;
            if (*next) next++;
        } else if (s == z) finish();
        else if (hashes >= 1 && hashes <= 6 && s + hashes < z && s[hashes] == ' ') { finish(); block(s + hashes + 1, z, 0, fs + (hashes == 1 ? 9.f : hashes == 2 ? 5.f : 2.f), 1, T(MG_COL_TEXT)); }
        else if (z - s >= 3 && (size_t)(z - s) == strspn(s, "-")) { finish(); mg_separator(); }
        else if ((*s == '-' || *s == '*' || *s == '+') && s + 1 < z && s[1] == ' ') {
            finish();
            Rect r = block(s + 2, z, indent + 18, fs, 0, T(MG_COL_TEXT));
            circle(r.x + indent + 7, r.y + floorf(fs * 1.55f) * .5f, 2.4f, T(MG_COL_ACCENT2));
        } else if (num > s && num < z && *num == '.') {
            finish();
            Rect r = block(num + 1 + (num + 1 < z && num[1] == ' '), z, indent + 24, fs, 0, T(MG_COL_TEXT));
            text(r.x + indent + 4, r.y + floorf(fs * 1.55f) * .5f, fs, 0, T(MG_COL_ACCENT2), s, num + 1);
        } else if (*s == '>') {
            finish();
            Rect r = block(s + 1 + (s + 1 < z && s[1] == ' '), z, 16, fs, 0, T(MG_COL_TEXT_DIM));
            rect({r.x + 2, r.y, 3, r.h}, 1.5f, T(MG_COL_ACCENT));
        } else { if (!para.empty()) para += ' '; para.append(s, z); }
        p = next;
    }
    finish();
    return result;
}

// ---- undo -------------------------------------------------------------------------------------------------------------------

static int step(std::vector<Undo>& from, std::vector<Undo>& to, bool redo) {
    if (from.empty()) return 0;
    int gesture = from.back().gesture;
    while (!from.empty() && from.back().gesture == gesture) {
        Undo u = std::move(from.back());
        from.pop_back();
        g->pending[u.path] = redo ? u.to : u.from; // the control takes it the next time it is shown
        to.push_back(std::move(u));
    }
    g->idleFrames = 0;
    g->animating = true;
    return 1;
}
int mg_undo(void) { return g ? step(g->undo, g->redo, false) : 0; }
int mg_redo(void) { return g ? step(g->redo, g->undo, true) : 0; }
int mg_can_undo(void) { return g && !g->undo.empty(); }
int mg_can_redo(void) { return g && !g->redo.empty(); }
void mg_undo_keys(void) {
    if (!g || (g->edit.id && g->focus == g->edit.id)) return; // text fields have their own
    for (int cmd = 2; cmd <= 8; cmd += 6) {
        if (take_key('Z', cmd | 1) || take_key('Y', cmd)) mg_redo();
        else if (take_key('Z', cmd)) mg_undo();
    }
}

// ---- gamepad -----------------------------------------------------------------------------------------------------------------

void mg_input_gamepad(unsigned b, float x, float y) {
    if (!g) return;
    if (fabsf(x) > .55f || fabsf(y) > .55f) b |= fabsf(x) > fabsf(y) ? (x > 0 ? MG_PAD_RIGHT : MG_PAD_LEFT) : (y > 0 ? MG_PAD_DOWN : MG_PAD_UP);
    const unsigned dirs = MG_PAD_UP | MG_PAD_DOWN | MG_PAD_LEFT | MG_PAD_RIGHT;
    unsigned now = b & ~g->pad;
    if (b) g->idleFrames = 0;
    if ((b & dirs) && (b & dirs) == (g->pad & dirs)) { // repeat while held
        g->padHeld += g->dt;
        if (g->padHeld > .4f) { now |= b & dirs; g->padHeld -= .08f; }
    } else g->padHeld = 0;
    g->pad = b;
    if (!now) return;
    static const struct { unsigned bit; int key, mods; } keys[] = {
        {MG_PAD_ACCEPT, 257, 0}, {MG_PAD_BACK, 256, 0}, {MG_PAD_UP, 265, 0}, {MG_PAD_DOWN, 264, 0}, {MG_PAD_LEFT, 263, 0}, {MG_PAD_RIGHT, 262, 0}, {MG_PAD_NEXT, 258, 0}, {MG_PAD_PREVIOUS, 258, 1}};
    for (auto& k : keys) if (now & k.bit) g->keys.push_back({k.key, k.mods});
    if (!(now & MG_PAD_BACK)) g->navFocus = g->focusVisible = true;
}

// ---- tools for developers ---------------------------------------------------------------------------------------------------------

void mg_inspector(int* open) {
    if (!g) return;
    if (open && !*open) { g->inspect = false; return; }
    static float ms[120]; static int at = 0; static bool pick = false;
    ms[at++ % 120] = g->dt * 1000;
    mg_window_position(g->w - 356, 24);
    bool plain = g->plain;
    g->plain = true;
    if (mg_window_begin("Inspector##megui", 332, 470, 0)) {
        mg_header_begin();
        mg_title("Inspector", mg_version());
        mg_header_right();
        if (open && mg_icon_button("close", "x", nullptr)) *open = 0;
        mg_header_end();
        mg_content_begin();
        char b[96];
        snprintf(b, sizeof b, "%.0f fps", (double)g->fps); mg_badge("Speed", b, g->fps > 50 ? MG_SUCCESS : MG_WARNING);
        snprintf(b, sizeof b, "%d", g->drawCalls); mg_badge("Draw calls", b, MG_INFO);
        snprintf(b, sizeof b, "%d", g->prims); mg_badge("Shapes", b, MG_INFO);
        float view[120];
        for (int i = 0; i < 120; i++) view[i] = ms[(at + i) % 120];
        mg_chart_begin("##ms", 110, MG_CHART_FIXED | MG_CHART_NO_LEGEND);
        mg_chart_axis(1, "Milliseconds", 0, 0, "%.0f");
        mg_chart_series(MG_CHART_AREA, "ms", nullptr, view, 120);
        mg_chart_end();
        int p = pick;
        mg_describe("Shows what is under the mouse");
        mg_toggle("Pick a control", &p);
        pick = p != 0;
        mg_separator();
        static std::string path; static Rect r; static u64 id = 0;
        if (g->inspShown) { path = g->inspPathShown; r = g->inspR; id = g->inspShown; }
        if (id && pick) {
            mg_text(path.c_str());
            snprintf(b, sizeof b, "%.0f, %.0f   %.0f x %.0f", (double)r.x, (double)r.y, (double)r.w, (double)r.h); mg_text_muted(b);
            snprintf(b, sizeof b, "id %016llx", (unsigned long long)id); mg_text_muted(b);
            auto it = g->saved.find(id);
            if (it != g->saved.end()) {
                const Value& v = it->second.v;
                std::string t = "value ";
                if (v.type == 's') t += v.s.substr(0, 60); else for (int i = 0; i < v.n && i < 4; i++) t += (i ? ", " : "") + fmt_float("%.3f", v.f[i]);
                mg_text_muted(t.c_str());
            }
            mg_separator();
        }
        snprintf(b, sizeof b, "%d windows, %d popups", (int)g->windows.size(), (int)g->popups.size()); mg_text_muted(b);
        snprintf(b, sizeof b, "%d saved values, %d undo steps", (int)g->saved.size(), (int)g->undo.size()); mg_text_muted(b);
        snprintf(b, sizeof b, "Glyph sheet %d%% full", (int)(100.f * (float)g->atlas.penY / Atlas::SIZE)); mg_text_muted(b);
        mg_content_end();
    }
    mg_window_end();
    g->plain = plain;
    g->inspect = pick && !(open && !*open);
    if (g->inspect) g->animating = true;
}

int mg_theme_editor(void) {
    if (!g || g->lay.empty()) return 0;
    static const char* const names[] = {"MG_COL_BACKGROUND", "MG_COL_BACKGROUND2", "MG_COL_WINDOW", "MG_COL_SIDEBAR", "MG_COL_CARD", "MG_COL_FIELD", "MG_COL_BORDER", "MG_COL_TEXT", "MG_COL_TEXT_DIM", "MG_COL_TEXT_FAINT", "MG_COL_ACCENT", "MG_COL_ACCENT2", "MG_COL_ON_ACCENT", "MG_COL_DANGER", "MG_COL_SUCCESS", "MG_COL_WARNING", "MG_COL_SHADOW"};
    int ch = 0;
    id_push("theme");
    std::vector<const char*> list;
    for (int i = 0; i < mg_theme_count(); i++) list.push_back(mg_theme_name(i));
    int now = g->themeIndex;
    if (mg_combo("Start from", &now, list.data(), (int)list.size())) { mg_theme(mg_theme_name(now)); ch = 1; }
    for (int i = 0; i < MG_COL_COUNT; i++) {
        const Col c = g->thTo.c[i];
        float v[4] = {c.r, c.g, c.b, c.a};
        if (mg_color(COLOR_TITLES[i], v)) { mg_theme_color(i, unhex({v[0], v[1], v[2], v[3]})); g->th.c[i] = g->thTo.c[i]; ch = 1; }
    }
    mg_separator();
    for (int i = 0; i < MG_METRIC_COUNT; i++) {
        float v = g->thTo.m[i];
        if (mg_slider_float(METRIC_INFO[i].label, &v, METRIC_INFO[i].lo, METRIC_INFO[i].hi, METRIC_INFO[i].f)) { mg_theme_metric(i, v); ch = 1; }
    }
    if (mg_button_ex("Copy as code", "copy", MG_BUTTON_ACCENT)) {
        std::string o = std::string("mg_theme(\"") + mg_theme_name(g->themeIndex) + "\");\n";
        Theme base = theme_at(g->themeIndex);
        char b[128];
        for (int i = 0; i < MG_COL_COUNT; i++) if (unhex(g->thTo.c[i]) != unhex(base.c[i])) { snprintf(b, sizeof b, "mg_theme_color(%s, 0x%08X);\n", names[i], (unsigned)unhex(g->thTo.c[i])); o += b; }
        for (int i = 0; i < MG_METRIC_COUNT; i++) if (g->thTo.m[i] != base.m[i]) { snprintf(b, sizeof b, "mg_theme_metric(%s, %gf);\n", METRIC_INFO[i].name, (double)g->thTo.m[i]); o += b; }
        clipboard_set(o);
        mg_notify(MG_SUCCESS, "Copied", "Paste it after your app opens", 3);
    }
    id_pop();
    return ch;
}
}
