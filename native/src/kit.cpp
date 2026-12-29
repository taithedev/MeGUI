// Controls for whole apps: a music player, cards to swipe through, a wheel to pick from, rings, solid bodies one can turn, and masks around anything.
#include "internal.h"
#include <functional>
#include <map>

using namespace mg;

namespace {

bool ready() { return g && !g->lay.empty(); }
float num(float v, float other = 0) { return std::isfinite(v) ? v : other; }
bool titled(const char* label) { return label_end(label) != label && top().flow != Flow::H; }
bool place(const char* label, float high, Row& o, Rect& box) { // a line for the label, below it the control
    const bool has = titled(label);
    if (!row(label, high + (has ? 20.f : 0.f), o)) return false;
    if (has) text_fit(o.r.x, o.r.y + 8, o.r.w, fsz() - .5f, 0, T(MG_COL_TEXT_DIM), label, label_end(label));
    box = {o.r.x, o.r.y + (has ? 20.f : 0.f), o.r.w, high};
    return true;
}
std::vector<std::string> cut(const char* s) { // "icon | title | text"
    std::vector<std::string> o(1);
    for (; s && *s; s++) if (*s == '|') o.emplace_back(); else o.back() += *s;
    for (auto& p : o) { const size_t a = p.find_first_not_of(' '), b = p.find_last_not_of(' '); p = a == p.npos ? "" : p.substr(a, b - a + 1); }
    return o;
}
Col calm(float k = 0) { return fade(T(MG_COL_TEXT), (light_theme() ? .07f : .1f) + k); }
bool press(u64 id, const Rect& r, const char* what, float size, bool strong = false) { // a round button with a symbol
    const Hit h = hit(id, r);
    const float v = anim(id, 0, h.hover ? 1.f : 0.f), d = anim(id, 1, h.held ? 1.f : 0.f, 24), rd = std::min(r.w, r.h) * .5f;
    if (strong) gradient({r.x + d, r.y + d, r.w - 2 * d, r.h - 2 * d}, rd, mix(T(MG_COL_ACCENT2), {1, 1, 1, 1}, .1f * v), T(MG_COL_ACCENT), true);
    else if (v > 0) rect(r, rd, calm(-.02f + .03f * v - .02f * (1 - v)));
    icon(what, r.cx(), r.cy(), size * (1 - .08f * d), strong ? T(MG_COL_ON_ACCENT) : mix(T(MG_COL_TEXT_DIM), T(MG_COL_TEXT), v));
    focus_ring(h, r, rd);
    if (h.click) cue(MG_SOUND_CLICK);
    return h.click;
}
std::string clock_text(float s) { char b[24]; const int n = (int)clampf(num(s), 0, 359999); if (n >= 3600) snprintf(b, sizeof b, "%d:%02d:%02d", n / 3600, n / 60 % 60, n % 60); else snprintf(b, sizeof b, "%d:%02d", n / 60, n % 60); return b; }

// ---- solid bodies ------------------------------------------------------------------------
struct P3 { float x, y, z; };
struct Body { std::vector<P3> p; std::vector<std::pair<int, int>> e; };
void around(Body& b, int rows, int cols, bool closed, const std::function<P3(float, float)>& at) { // a net of points over a surface
    const int n = closed ? rows : rows + 1;
    for (int r = 0; r < n; r++) for (int c = 0; c < cols; c++) b.p.push_back(at((float)r / (float)rows, (float)c / (float)cols));
    for (int r = 0; r < n; r++) for (int c = 0; c < cols; c++) {
        b.e.push_back({r * cols + c, r * cols + (c + 1) % cols});
        if (r + 1 < n || closed) b.e.push_back({r * cols + c, (r + 1) % n * cols + c});
    }
}
Body make_body(int shape) {
    Body b;
    const float W = 2 * PI;
    switch (shape) {
    case MG_MODEL_CUBE:
        for (int k = 0; k < 8; k++) b.p.push_back({k & 1 ? .62f : -.62f, k & 2 ? .62f : -.62f, k & 4 ? .62f : -.62f});
        for (int k = 0; k < 8; k++) for (int w : {1, 2, 4}) if (!(k & w)) b.e.push_back({k, k | w});
        break;
    case MG_MODEL_GEM: {
        for (int k = 0; k < 8; k++) b.p.push_back({cosf(W * (float)k / 8) * .85f, .22f, sinf(W * (float)k / 8) * .85f});
        for (int k = 0; k < 8; k++) b.p.push_back({cosf(W * ((float)k + .5f) / 8) * .5f, .58f, sinf(W * ((float)k + .5f) / 8) * .5f});
        b.p.push_back({0, -.85f, 0});
        for (int k = 0; k < 8; k++) for (auto q : {std::pair<int, int>{k, (k + 1) % 8}, {8 + k, 8 + (k + 1) % 8}, {k, 8 + k}, {8 + k, (k + 1) % 8}, {k, 16}}) b.e.push_back(q);
        break;
    }
    case MG_MODEL_PYRAMID:
        for (int k = 0; k < 4; k++) b.p.push_back({cosf(W * ((float)k + .5f) / 4) * .95f, -.55f, sinf(W * ((float)k + .5f) / 4) * .95f});
        b.p.push_back({0, .8f, 0});
        for (int k = 0; k < 4; k++) { b.e.push_back({k, (k + 1) % 4}); b.e.push_back({k, 4}); }
        break;
    case MG_MODEL_TORUS: around(b, 28, 12, true, [&](float u, float v) { const float r = .66f + .27f * cosf(W * v); return P3{r * cosf(W * u), .27f * sinf(W * v), r * sinf(W * u)}; }); break;
    case MG_MODEL_CYLINDER: around(b, 6, 24, false, [&](float u, float v) { return P3{.55f * cosf(W * v), 1.5f * u - .75f, .55f * sinf(W * v)}; }); break;
    case MG_MODEL_KNOT: around(b, 72, 6, true, [&](float u, float v) {
        const float a = W * u, r = .5f + .2f * cosf(3 * a), n = W * v;
        const P3 c{r * cosf(2 * a), .32f * sinf(3 * a), r * sinf(2 * a)};
        const float w = .11f; return P3{c.x + w * cosf(n) * cosf(2 * a), c.y + w * sinf(n), c.z + w * cosf(n) * sinf(2 * a)}; }); break;
    case MG_MODEL_WAVE:
        for (int z = 0; z < 15; z++) for (int x = 0; x < 15; x++) {
            b.p.push_back({(float)x / 7 - 1, 0, (float)z / 7 - 1});
            if (x) b.e.push_back({z * 15 + x - 1, z * 15 + x});
            if (z) b.e.push_back({(z - 1) * 15 + x, z * 15 + x});
        }
        break;
    default: around(b, 14, 22, false, [&](float u, float v) { const float a = PI * u; return P3{.82f * sinf(a) * cosf(W * v), .82f * cosf(a), .82f * sinf(a) * sinf(W * v)}; }); break;
    }
    return b;
}

} // namespace

extern "C" {

int mg_stepper(const char* label, float* value, float min, float max, float step, const char* format) {
    if (!ready() || !label || !value) return 0;
    Row o;
    if (!row(label, rh(30), o, .5f)) return 0;
    if (!(max > min)) max = min + 1;
    step = num(step) > 0 ? step : 1;
    const float high = std::min(30.f, o.r.h), wide = clampf(o.r.w * .5f, 96, 170);
    const Rect b{o.r.r() - wide, o.r.cy() - high * .5f, wide, high}, less{b.x + 2, b.y + 2, high - 4, high - 4}, more{b.r() - high + 2, b.y + 2, high - 4, high - 4};
    text_fit(o.r.x, o.r.cy(), o.r.w - wide - 10, fsz(), 0, T(MG_COL_TEXT), label, label_end(label));
    field(b, 0, 0);
    float v = clampf(num(*value, min), min, max);
    const float was = v;
    if (press(hash(o.id, "less"), less, "minus", 13)) v = std::max(min, v - step);
    if (press(hash(o.id, "more"), more, "plus", 13)) v = std::min(max, v + step);
    int ch = v != was || v != *value;
    *value = v;
    ch |= (int)persist(o.id, 'f', 1, value, nullptr);
    char t[64]; snprintf(t, sizeof t, format && *format ? format : "%.0f", (double)*value);
    const float way = glide(o.id, 0, *value, 30) - *value; // the number rolls to its new value
    clip_push({less.r(), b.y, more.x - less.r(), b.h});
    text_center({less.r(), b.y + clampf(way / step, -1, 1) * 8, more.x - less.r(), b.h}, fsz(), 1, fade(T(MG_COL_TEXT), 1 - clampf(fabsf(way / step), 0, 1) * .6f), t);
    clip_pop();
    set_last(o.id, o.r, mouse_in(o.r), wide);
    return ch;
}

int mg_like(const char* label, const char* ic, int* on, int count) {
    if (!ready() || !label || !on || filtered(label)) return 0;
    const u64 id = widget_id(label);
    char n[32] = ""; if (count >= 0) snprintf(n, sizeof n, count >= 10000 ? "%.0fk" : "%.0f", count >= 10000 ? count / 1000. : (double)count);
    const float lw = label_end(label) > label ? text_w(label, label_end(label), fsz(), 0) + 8 : 0, nw = *n ? text_w(n, nullptr, fsz(), 1) + 8 : 0, wide = 36 + lw + nw;
    const Rect o = alloc(top().flow == Flow::H ? wide : 0.f, rh(32)), b{o.x, o.y, std::min(wide, o.w), o.h};
    const Hit h = hit(id, b);
    if (h.click) { *on = !*on; cue(*on ? MG_SOUND_ON : MG_SOUND_OFF); st(id).a[3] = 1; }
    float v = (float)*on;
    const int ch = (int)h.click | (int)persist(id, 'f', 1, &v, nullptr);
    *on = v != 0;
    const float a = anim(id, 0, v), hv = anim(id, 1, h.hover ? 1.f : 0.f), wave = anim(id, 3, 0, 5), size = 16 * (1 + .35f * sinf(wave * PI));
    const Col c = T(MG_COL_DANGER);
    rect(b, b.h * .5f, mix(calm(-.03f + .03f * hv), fade(c, .14f + .04f * hv), a));
    const float x = b.x + 19, y = b.cy();
    if (*on && wave > .02f) for (int k = 0; k < 7; k++) { const float t = 1 - wave, q = 2 * PI * (float)k / 7; circle(x + cosf(q) * (6 + 14 * t), y + sinf(q) * (6 + 14 * t), 2 * wave, fade(c, wave)); }
    icon(ic && *ic ? ic : "heart", x, y, size, mix(T(MG_COL_TEXT_DIM), c, a));
    if (lw > 0) text_fit(x + 14, y, std::max(1.f, b.r() - x - 14 - nw), fsz(), 0, T(MG_COL_TEXT), label, label_end(label));
    if (nw > 0) text(b.r() - nw, y, fsz(), 1, mix(T(MG_COL_TEXT_DIM), c, a), n);
    focus_ring(h, b, b.h * .5f);
    set_last(id, b, h.hover);
    return ch;
}

int mg_swatches(const char* label, const unsigned* colors, int count, int* index) {
    if (!ready() || !label || !colors || count <= 0 || !index) return 0;
    count = std::min(count, 256);
    const float size = 26, step = size + 8;
    const int cols = std::max(1, (int)((top().flow == Flow::H ? 260.f : top().w + 8) / step));
    Row o; Rect b;
    if (!place(label, (float)((count + cols - 1) / cols) * step - 8, o, b)) return 0;
    int ch = 0;
    for (int k = 0; k < count; k++) {
        const Rect q{b.x + (float)(k % cols) * step, b.y + (float)(k / cols) * step, size, size};
        const u64 id = hash(o.id, std::to_string(k).c_str());
        const Hit h = hit(id, q);
        if (h.click && *index != k) { *index = k; ch = 1; cue(MG_SOUND_CLICK); }
    }
    float v = (float)*index;
    ch |= (int)persist(o.id, 'f', 1, &v, nullptr);
    *index = (int)v;
    for (int k = 0; k < count; k++) {
        const Rect q{b.x + (float)(k % cols) * step, b.y + (float)(k / cols) * step, size, size};
        const u64 id = hash(o.id, std::to_string(k).c_str());
        const float on = anim(id, 0, k == *index ? 1.f : 0.f), hv = anim(id, 1, mouse_in(q) ? 1.f : 0.f), in = 3.5f * on - 1.f * hv * (1 - on);
        const Col c = hex(colors[k]);
        if (on > 0) border(q, size * .5f, 2, fade(c, on));
        circle(q.cx(), q.cy(), size * .5f - std::max(0.f, in), c);
        if (on < 1) border({q.x + in, q.y + in, q.w - 2 * in, q.h - 2 * in}, size * .5f - in, 1, fade(T(MG_COL_BORDER), 1 - on));
    }
    set_last(o.id, o.r, mouse_in(o.r));
    return ch;
}

int mg_compass(const char* label, float* degrees, float size) {
    if (!ready() || !label || !degrees || filtered(label)) return 0;
    const bool has = label_end(label) != label;
    size = clampf(num(size) > 0 ? size : 130, 50, 600);
    const u64 id = widget_id(label);
    const Rect o = alloc(top().flow == Flow::H ? size : 0.f, size + (has ? 20.f : 0.f));
    const float s = std::min(size, o.w), cx = o.cx(), cy = o.y + size * .5f, big = s * .5f - 1;
    const Rect all{cx - big, cy - big, 2 * big, 2 * big};
    const Hit h = hit(id, all);
    float v = num(*degrees); v -= floorf(v / 360) * 360;
    const float was = v;
    if (h.held && !disabled()) { const float dx = g->mx - cx, dy = g->my - cy; if (dx * dx + dy * dy > 9) { v = atan2f(dx, -dy) * 180 / PI; if (v < 0) v += 360; if (g->mods & 1) v = fmodf(roundf(v / 15) * 15, 360); } }
    else if (h.focus) { v += (take_key(262) ? 5.f : 0.f) - (take_key(263) ? 5.f : 0.f); v -= floorf(v / 360) * 360; }
    int ch = v != was; *degrees = v;
    ch |= (int)persist(id, 'f', 1, degrees, nullptr);
    circle(cx, cy, big, calm(-.02f));
    arc(cx, cy, big - .5f, 1.2f, 0, 2 * PI - .001f, T(MG_COL_BORDER), T(MG_COL_BORDER));
    const char* const NAMES[] = {"N", "E", "S", "W"};
    for (int k = 0; k < 36; k++) {
        const float a = (float)k * PI / 18, sa = sinf(a), ca = -cosf(a);
        if (k % 9 == 0) { const float r = big - s * .12f; text_center({cx + sa * r - 10, cy + ca * r - 10, 20, 20}, s * .1f, 1, k ? T(MG_COL_TEXT_DIM) : T(MG_COL_DANGER), NAMES[k / 9]); }
        else { const float l = k % 3 ? .03f : .06f; line(cx + sa * (big - 4), cy + ca * (big - 4), cx + sa * (big - 4 - s * l), cy + ca * (big - 4 - s * l), 1.2f, T(MG_COL_TEXT_FAINT)); }
    }
    const float a = *degrees * PI / 180, sa = sinf(a), ca = -cosf(a), len = big * .56f;
    for (int k = -4; k <= 4; k++) { const float w = (float)k * s * .008f; line(cx - ca * w, cy + sa * w, cx + sa * len, cy + ca * len, 1.6f, mix(T(MG_COL_ACCENT), T(MG_COL_ACCENT2), ((float)k + 4) / 8)); line(cx - ca * w, cy + sa * w, cx - sa * len, cy - ca * len, 1.6f, fade(T(MG_COL_TEXT_FAINT), .5f)); }
    circle(cx, cy, s * .055f, T(MG_COL_CARD)); circle(cx, cy, s * .03f, T(MG_COL_ACCENT));
    if (has) text_center({o.x, o.b() - 18, o.w, 18}, fsz() - .5f, 0, T(MG_COL_TEXT_DIM), label, label_end(label));
    focus_ring(h, all, big);
    set_last(id, o, h.hover);
    return ch;
}

void mg_battery(const char* label, float percent, int charging) {
    Row o;
    if (!ready() || !label || !row(label, rh(28), o)) return;
    percent = clampf(num(percent), 0, 100);
    const float v = anim(o.id, 0, percent / 100, 6), w = 46, x = o.r.r() - w - 4, y = o.r.cy();
    const Col c = percent <= 15 && !charging ? T(MG_COL_DANGER) : percent <= 35 && !charging ? T(MG_COL_WARNING) : T(MG_COL_SUCCESS);
    text_fit(o.r.x, y, o.r.w - w - 60, fsz(), 0, T(MG_COL_TEXT), label, label_end(label));
    char t[16]; snprintf(t, sizeof t, "%.0f%%", (double)percent);
    text(x - 8 - text_w(t, nullptr, fsz(), 1), y, fsz(), 1, T(MG_COL_TEXT_DIM), t);
    border({x, y - 10, w, 20}, 6, 1.6f, T(MG_COL_TEXT_FAINT));
    rect({x + w + 1.5f, y - 4, 2.5f, 8}, 1, T(MG_COL_TEXT_FAINT));
    const float full = (w - 7) * v;
    if (full > 1) rect({x + 3.5f, y - 6.5f, full, 13}, std::min(3.f, full * .5f), c);
    if (charging) { if (full > 6) { g->animating = true; const float at = g->animOn ? fmodf(g->time * .7f, 1.f) : .5f; clip_push({x + 3.5f, y - 6.5f, full, 13}); rect({x + 3.5f + at * (full + 16) - 16, y - 6.5f, 16, 13}, 3, {1, 1, 1, .28f}); clip_pop(); } icon("zap", x + w * .5f, y, 14, T(MG_COL_TEXT)); }
    set_last(o.id, o.r, mouse_in(o.r));
}

int mg_player(const char* label, const char* title, const char* artist, float* position, float length, int* playing) {
    if (!ready() || !label || !position || !playing) return 0;
    const u64 id = widget_id(label);
    const float high = 92;
    const Rect o = alloc(top().flow == Flow::H ? 320.f : 0.f, high);
    length = std::max(1.f, num(length, 1));
    *position = clampf(num(*position), 0, length);
    int did = 0;
    const float rd = std::min(M(MG_METRIC_CARD_RADIUS), high * .5f), pic = high - 24;
    panel(o, rd, T(MG_COL_CARD), T(MG_COL_BORDER));
    const Rect a{o.x + 12, o.y + 12, pic, pic};
    gradient(a, std::min(10.f, rd), T(MG_COL_ACCENT2), T(MG_COL_ACCENT), true);
    if (*playing) g->animating = true;
    const float on = anim(id, 0, *playing ? 1.f : 0.f, 8);
    for (int k = 0; k < 4; k++) { // small bars that dance while it plays
        const float t = g->animOn ? g->time : 0, h = pic * (.12f + on * .3f * (.5f + .5f * sinf(t * (5 + (float)k * 1.7f) + (float)k * 2)));
        rect({a.cx() - 15 + (float)k * 8, a.cy() - h * .5f, 5, h}, 2.5f, fade(T(MG_COL_ON_ACCENT), .92f));
    }
    const float x = a.r() + 12, right = o.r() - 14, bw = 96;
    text_fit(x, o.y + 23, right - x - bw - 8, fsz() + .5f, 1, T(MG_COL_TEXT), title ? title : "");
    text_fit(x, o.y + 42, right - x - bw - 8, fsz() - 1, 0, T(MG_COL_TEXT_DIM), artist ? artist : "");
    if (press(hash(id, "back"), {right - 96, o.y + 19, 26, 26}, "skip-back", 14)) did = MG_PLAYER_BACK;
    if (press(hash(id, "play"), {right - 65, o.y + 15, 34, 34}, *playing ? "pause" : "play", 15, true)) { *playing = !*playing; did = MG_PLAYER_PLAY; }
    if (press(hash(id, "next"), {right - 26, o.y + 19, 26, 26}, "skip-forward", 14)) did = MG_PLAYER_NEXT;
    const std::string now = clock_text(*position), all = clock_text(length);
    const float tw = std::max(text_w(now.c_str(), nullptr, 11, 0), text_w(all.c_str(), nullptr, 11, 0)), y = o.b() - 20;
    const Rect bar{x + tw + 8, y - 8, std::max(8.f, right - x - 2 * tw - 16), 16};
    const Hit h = hit(hash(id, "at"), bar, false);
    if (h.held) { const float to = clampf((g->mx - bar.x) / bar.w, 0, 1) * length; if (to != *position) { *position = to; did = MG_PLAYER_SEEK; } }
    const float f = *position / length, hv = anim(id, 1, h.hover || h.held ? 1.f : 0.f);
    text(x, y, 11, 0, T(MG_COL_TEXT_DIM), now.c_str()); text(right - text_w(all.c_str(), nullptr, 11, 0), y, 11, 0, T(MG_COL_TEXT_DIM), all.c_str());
    rect({bar.x, y - 2, bar.w, 4}, 2, calm(.04f));
    if (f > 0) rect({bar.x, y - 2, std::max(4.f, bar.w * f), 4}, 2, T(MG_COL_ACCENT));
    circle(bar.x + bar.w * f, y, 3 + 3 * hv, T(MG_COL_ACCENT2));
    set_last(id, o, mouse_in(o));
    return did;
}

void mg_quote(const char* s, const char* who) {
    if (!ready() || !s) return;
    const Layout& l = top();
    const float size = fsz() + 3, step = size * 1.45f, room = l.flow == Flow::H ? 300.f : l.flow == Flow::Cells ? (l.w - l.gap * (float)(l.cols - 1)) / (float)l.cols : l.w;
    const auto lines = wrap(s, std::max(20.f, room - 22), size, 0);
    const bool by = who && *who;
    const u64 id = widget_id(s);
    const Rect r = alloc(l.flow == Flow::H ? room : 0.f, step * (float)lines.size() + (by ? 24.f : 4.f));
    rect({r.x, r.y, 3, r.h}, 1.5f, T(MG_COL_ACCENT));
    float y = r.y + step * .5f;
    for (auto& q : lines) { text(r.x + 18, y, size, 0, T(MG_COL_TEXT), q.first, q.second); y += step; }
    if (by) text_fit(r.x + 18, r.b() - 10, r.w - 20, fsz() - .5f, 1, T(MG_COL_TEXT_DIM), who);
    set_last(id, r, mouse_in(r));
}

int mg_code_box(const char* label, const char* code) {
    if (!ready() || !label || !code) return 0;
    const u64 id = widget_id(label);
    std::vector<std::pair<const char*, const char*>> lines;
    for (const char* a = code;;) { const char* e = strchr(a, '\n'); lines.push_back({a, e ? e : a + strlen(a)}); if (!e || lines.size() > 400) break; a = e + 1; }
    const float step = fsz() * 1.45f, head = 30;
    const Rect r = alloc(top().flow == Flow::H ? 340.f : 0.f, head + step * (float)lines.size() + 16);
    const float rd = std::min(M(MG_METRIC_FIELD_RADIUS) + 2, 16.f);
    panel(r, rd, T(MG_COL_FIELD), T(MG_COL_BORDER));
    line(r.x + 1, r.y + head, r.r() - 1, r.y + head, 1, T(MG_COL_BORDER));
    text_fit(r.x + 12, r.y + head * .5f, r.w - 60, fsz() - 1, 0, T(MG_COL_TEXT_DIM), label, label_end(label));
    const float done = anim(id, 0, 0, .8f);
    const bool copied = press(hash(id, "copy"), {r.r() - 30, r.y + 3, 24, 24}, done > .25f ? "check" : "copy", 13);
    if (copied) { clipboard_set(code); st(id).a[0] = 1; }
    clip_push({r.x + 8, r.y + head, r.w - 16, r.h - head});
    float y = r.y + head + 8 + step * .5f;
    for (auto& q : lines) { if (y > g->clips.back().y - step && y < g->clips.back().b() + step) code_text(r.x + 12, y, fsz() - .5f, q.first, q.second); y += step; }
    clip_pop();
    set_last(id, r, mouse_in(r));
    return copied;
}

int mg_carousel(const char* label, const char* const* items, int count, int* index, float height) {
    if (!ready() || !label || !items || count <= 0 || !index) return 0;
    height = clampf(num(height) > 0 ? height : 150, 60, 2000);
    Row o; Rect b;
    if (!place(label, height, o, b)) return 0;
    float v = clampf((float)*index, 0, (float)count - 1);
    int ch = persist(o.id, 'f', 1, &v, nullptr);
    const int was = (int)clampf(v, 0, (float)count - 1);
    int now = was;
    const Rect card{b.x, b.y, b.w, b.h - 18};
    const Hit h = hit(o.id, card);
    State& s = st(o.id);
    static float from = 0;
    if (h.held && g->pressed[0]) from = g->mx;
    const float pull = h.held ? g->mx - from : 0;
    if (!h.held && fabsf(s.a[3]) > card.w * .15f) now += s.a[3] < 0 ? 1 : -1; // it was let go far enough
    s.a[3] = pull;
    if (h.focus) now += (take_key(262) ? 1 : 0) - (take_key(263) ? 1 : 0);
    if (card.w > 180) {
        if (press(hash(o.id, "<"), {card.x + 6, card.cy() - 14, 28, 28}, "chevron-left", 15)) now--;
        if (press(hash(o.id, ">"), {card.r() - 34, card.cy() - 14, 28, 28}, "chevron-right", 15)) now++;
    }
    for (int k = 0; k < count && count <= 40; k++) { const float step = std::min(14.f, b.w / (float)count); if (hit(hash(o.id, std::to_string(k).c_str()), {b.cx() + ((float)k - (float)count * .5f) * step, b.b() - 14, step, 14}, false).click) now = k; }
    now = std::max(0, std::min(count - 1, now));
    if (now != was) { ch = 1; v = (float)now; persist(o.id, 'f', 1, &v, nullptr); cue(MG_SOUND_CLICK); }
    *index = now;
    const float at = glide(o.id, 0, (float)now, 16) - pull / card.w, rd = std::min(M(MG_METRIC_CARD_RADIUS), card.h * .5f);
    clip_push(card);
    for (int k = std::max(0, (int)at - 1); k < std::min(count, (int)at + 3); k++) {
        const float off = (float)k - at;
        if (fabsf(off) >= 1) continue;
        const Rect q{card.x + off * (card.w + 10), card.y, card.w, card.h};
        const auto p = cut(items[k]);
        const bool pic = has_icon(p[0].c_str());
        const std::string title = pic ? p.size() > 1 ? p[1] : "" : p[0], more = p.size() > (pic ? 2u : 1u) ? p[pic ? 2 : 1] : "";
        panel(q, rd, T(MG_COL_CARD), T(MG_COL_BORDER));
        const float inner = q.w - 88, th = (pic ? 34.f : 0.f) + 22 + (more.empty() ? 0.f : 20.f);
        float y = q.cy() - th * .5f;
        if (pic) { icon(p[0].c_str(), q.cx(), y + 13, 26, T(MG_COL_ACCENT2)); y += 34; }
        const float tw = std::min(inner, text_w(title.c_str(), nullptr, fsz() + 2, 1)), mw = std::min(inner, text_w(more.c_str(), nullptr, fsz(), 0));
        text_fit(q.cx() - tw * .5f, y + 11, inner, fsz() + 2, 1, T(MG_COL_TEXT), title.c_str());
        if (!more.empty()) text_fit(q.cx() - mw * .5f, y + 32, inner, fsz(), 0, T(MG_COL_TEXT_DIM), more.c_str());
    }
    clip_pop();
    if (card.w > 180) { if (now > 0) icon("chevron-left", card.x + 20, card.cy(), 15, T(MG_COL_TEXT_DIM)); if (now + 1 < count) icon("chevron-right", card.r() - 20, card.cy(), 15, T(MG_COL_TEXT_DIM)); }
    if (count <= 40) for (int k = 0; k < count; k++) {
        const float step = std::min(14.f, b.w / (float)count), near = clampf(1 - fabsf((float)k - at), 0, 1), w = std::min(step - 2, 6 + 6 * near);
        rect({b.cx() + ((float)k + .5f - (float)count * .5f) * step - w * .5f, b.b() - 10, w, 5}, 2.5f, mix(calm(.1f), T(MG_COL_ACCENT), near));
    }
    focus_ring(h, card, rd);
    set_last(o.id, o.r, mouse_in(o.r));
    return ch;
}

int mg_wheel(const char* label, const char* const* items, int count, int* index, float height) {
    if (!ready() || !label || !items || count <= 0 || !index) return 0;
    height = clampf(num(height) > 0 ? height : 150, 60, 1000);
    Row o; Rect b;
    if (!place(label, height, o, b)) return 0;
    const float step = 30;
    float v = clampf((float)*index, 0, (float)count - 1);
    int ch = persist(o.id, 'f', 1, &v, nullptr);
    const int was = (int)clampf(v, 0, (float)count - 1);
    int now = was;
    const Hit h = hit(o.id, b);
    State& s = st(o.id);
    static float from = 0;
    static bool drags = false;
    if (h.held && g->pressed[0]) { from = g->my; drags = false; }
    if (h.held && fabsf(g->my - from) > 4) drags = true;
    const float pull = h.held && drags ? g->my - from : 0;
    if (h.hover && g->wheel != 0 && !disabled()) { now -= g->wheel > 0 ? 1 : -1; g->wheel = 0; }
    if (h.click && !drags) now += (int)roundf((g->my - b.cy()) / step);
    if (!h.held && s.a[3] != 0) now -= (int)roundf(s.a[3] / step);
    s.a[3] = pull;
    if (h.focus) now += (take_key(264) ? 1 : 0) - (take_key(265) ? 1 : 0);
    now = std::max(0, std::min(count - 1, now));
    if (now != was) { ch = 1; v = (float)now; persist(o.id, 'f', 1, &v, nullptr); cue(MG_SOUND_CLICK); }
    *index = now;
    const float at = glide(o.id, 0, (float)now, 22) - pull / step, half = b.h * .5f, rd = std::min(M(MG_METRIC_FIELD_RADIUS), 12.f);
    rect({b.x, b.cy() - step * .5f, b.w, step}, rd, fade(T(MG_COL_ACCENT), .16f));
    clip_push(b);
    for (int k = std::max(0, (int)(at - half / step * 1.6f)); k < count; k++) {
        const float a = ((float)k - at) * step / half; // items lie on a drum
        if (a > 1.55f) break;
        if (a < -1.55f) continue;
        const float y = b.cy() + sinf(a) * half, c = cosf(a), size = (fsz() + 1) * (.7f + .3f * c);
        const float w = std::min(b.w - 12, text_w(items[k], nullptr, size, k == now));
        text_fit(b.cx() - w * .5f, y, b.w - 12, size, k == now, fade(mix(T(MG_COL_TEXT_DIM), T(MG_COL_TEXT), k == now ? 1.f : 0.f), c * c), items[k]);
    }
    clip_pop();
    focus_ring(h, b, rd);
    set_last(o.id, o.r, mouse_in(o.r));
    return ch;
}

void mg_trend(const char* label, const char* value, const char* change, const float* history, int count) {
    if (!ready() || !label) return;
    const u64 id = widget_id(label);
    const Rect r = alloc(top().flow == Flow::H ? 220.f : 0.f, 96);
    const float rd = std::min(M(MG_METRIC_CARD_RADIUS), 48.f);
    panel(r, rd, T(MG_COL_CARD), T(MG_COL_BORDER));
    const bool down = change && *change == '-';
    const Col c = down ? T(MG_COL_DANGER) : T(MG_COL_SUCCESS);
    text_fit(r.x + 14, r.y + 19, r.w - 28, fsz() - 1, 0, T(MG_COL_TEXT_DIM), label, label_end(label));
    const float cw = change && *change ? text_w(change, nullptr, fsz() - 1, 1) + 18 : 0;
    text_fit(r.x + 14, r.y + 44, r.w - 34 - cw, fsz() + 9, 1, T(MG_COL_TEXT), value ? value : "");
    if (cw > 0) { icon(down ? "arrow-down" : "arrow-up", r.r() - 14 - cw + 6, r.y + 44, 11, c); text(r.r() - cw + 2, r.y + 44, fsz() - 1, 1, c, change); }
    if (history && count > 1) {
        count = std::min(count, 400);
        float lo = 1e30f, hi = -1e30f;
        for (int k = 0; k < count; k++) { lo = std::min(lo, num(history[k])); hi = std::max(hi, num(history[k])); }
        if (hi - lo < 1e-6f) hi = lo + 1;
        float px = 0, py = 0;
        for (int k = 0; k < count; k++) {
            const float x = r.x + 14 + (r.w - 28) * (float)k / (float)(count - 1), y = r.b() - 12 - 20 * (num(history[k]) - lo) / (hi - lo);
            if (k) line(px, py, x, y, 1.8f, fade(c, .35f + .65f * (float)k / (float)count));
            px = x; py = y;
        }
        circle(px, py, 3, c);
    }
    set_last(id, r, mouse_in(r));
}

int mg_model(const char* label, int shape, int style, float* turn, float height) {
    if (!ready() || !label || !turn) return 0;
    height = clampf(num(height) > 0 ? height : 200, 40, 2000);
    Row o; Rect b;
    if (!place(label, height, o, b)) return 0;
    shape = std::max(0, std::min((int)MG_MODEL_COUNT - 1, shape));
    static std::map<int, Body> made;
    auto found = made.find(shape);
    if (found == made.end()) found = made.emplace(shape, make_body(shape)).first;
    const Body& body = found->second;
    const Hit h = hit(o.id, b);
    State& s = st(o.id);
    static float fromX = 0, fromY = 0;
    if (h.held && g->pressed[0]) { fromX = g->mx; fromY = g->my; }
    const float was = num(*turn);
    float yaw = was;
    if (h.held) { yaw += (g->mx - fromX) * .6f; s.a[4] = clampf(s.a[4] + (g->my - fromY) * .01f, -1.3f, 1.3f); fromX = g->mx; fromY = g->my; }
    if (h.focus) yaw += (take_key(262) ? 8.f : 0.f) - (take_key(263) ? 8.f : 0.f);
    yaw -= floorf(yaw / 360) * 360;
    *turn = yaw;
    if (g->animOn && !h.held) { s.a[5] += g->dt * 14; if (s.a[5] > 360) s.a[5] -= 360; g->animating = true; }
    const float a = (yaw + s.a[5]) * PI / 180, t = .42f + s.a[4], ca = cosf(a), sa = sinf(a), ct = cosf(t), sn = sinf(t), big = std::min(b.w, b.h) * .5f, em = g->emit;
    std::vector<P3> p(body.p.size());
    for (size_t k = 0; k < p.size(); k++) {
        P3 q = body.p[k];
        if (shape == MG_MODEL_WAVE) q.y = .16f * sinf(q.x * 4 + g->time * 1.6f) + .12f * sinf(q.z * 5 - g->time * 1.2f);
        const float x = q.x * ca + q.z * sa, z = q.z * ca - q.x * sa, y = q.y * ct - z * sn, d = q.y * sn + z * ct, near = 3.2f / (3.2f - d);
        p[k] = {b.cx() + x * near * big, b.cy() - y * near * big, clampf(.5f + d * .5f, 0, 1)};
    }
    auto shade = [&](float d) { return fade(mix(T(MG_COL_ACCENT), T(MG_COL_ACCENT2), d), .10f + .9f * d * d); }; // what is behind fades
    clip_push(b);
    if (style != MG_MODEL_DOTS) for (auto& e : body.e) { const P3 &m = p[(size_t)e.first], &n = p[(size_t)e.second]; const float d = (m.z + n.z) * .5f; line(m.x, m.y, n.x, n.y, style == MG_MODEL_BOLD ? 1 + 3 * d : .8f + d, shade(d)); }
    if (style != MG_MODEL_WIRE) { std::vector<size_t> order(p.size()); for (size_t k = 0; k < order.size(); k++) order[k] = k; std::sort(order.begin(), order.end(), [&](size_t x, size_t y) { return p[x].z < p[y].z; }); for (size_t k : order) circle(p[k].x, p[k].y, .8f + 2.4f * p[k].z, shade(p[k].z)); }
    clip_pop();
    g->emit = em;
    focus_ring(h, b, 8);
    set_last(o.id, o.r, h.hover);
    return yaw != was;
}

// ---- masks -------------------------------------------------------------------------------
void mg_mask_begin(int shape, float round, int fade_sides, float fade_percent) {
    if (!ready()) return;
    if (g->masks.size() < 64) g->masks.push_back({g->dl, g->dl->v.size(), g->lay.size(), top().y, shape, round, fade_sides, fade_percent, g->frame});
}
void mg_mask_end(void) {
    if (!g || g->masks.empty()) return;
    const auto m = g->masks.back();
    g->masks.pop_back();
    if (g->lay.empty() || m.frame != g->frame || m.dl != g->dl || m.depth != g->lay.size() || m.from > g->dl->v.size()) return; // it was opened somewhere else
    const Layout& l = top();
    mask_from(m.from, {l.x, m.y, l.w, std::max(0.f, l.y - l.gap - m.y)}, m.shape, m.round, m.sides, m.amount);
}

} // extern "C"

void mg::mask_from(size_t from, const Rect& r, int shape, float round, int sides, float amount) {
    shape = std::max(0, std::min((int)MG_MASK_COUNT - 1, shape));
    amount = clampf(num(amount), 0, 100); sides &= 15;
    if (r.w <= 0 || r.h <= 0 || (!shape && (!sides || amount <= 0))) return;
    const u32 how = 1u << 31 | (u32)shape | (u32)(clampf(num(round), 0, 100) * .63f + .5f) << 4 | (u32)(amount > 0 ? sides : 0) << 10 | (u32)(amount * .63f + .5f) << 14;
    const float s = g->scale;
    for (size_t k = from; k < g->dl->v.size(); k++) {
        Inst& i = g->dl->v[k];
        if (i.how) continue; // the inner one wins
        i.mask[0] = r.x * s; i.mask[1] = r.y * s; i.mask[2] = r.w * s; i.mask[3] = r.h * s; i.how = how;
    }
}

// ---- looks of glass and light ------------------------------------------------------------
namespace {
struct GlassLook { const char* name; float blur, refraction, dispersion, highlight, depth, light; }; // light below 0 follows the mouse
const GlassLook GLASS[] = {
    {"clear", .04f, .75f, .10f, .65f, 22, 235}, {"frosted", .85f, .35f, 0, .45f, 16, 235}, {"thick", .15f, 1, .25f, .8f, 44, 235}, {"thin", .12f, .3f, 0, .35f, 8, 235},
    {"crystal", 0, 1, .9f, 1, 34, 220}, {"water", .10f, .95f, .15f, .55f, 40, -1}, {"ice", .45f, .7f, .35f, .95f, 26, 250}, {"smoked", .6f, .5f, .05f, .3f, 20, 235},
    {"prism", .05f, .85f, 1, .75f, 30, -1}, {"milk", 1, .15f, 0, .25f, 12, 270}, {"bubble", .02f, 1, .55f, .9f, 60, -1}, {"acrylic", .7f, .1f, 0, .15f, 6, 270},
    {"lens", 0, 1, .3f, .5f, 70, 235}, {"rain", .35f, 1, .45f, .6f, 18, 260}, {"edge", .2f, .2f, .1f, 1, 10, -1}, {"soft", .5f, .45f, .08f, .4f, 30, 235},
};
struct BloomLook { const char* name; float strength, radius; };
const BloomLook BLOOM[] = {
    {"none", 0, .5f}, {"hint", .25f, .35f}, {"soft", .5f, .7f}, {"dreamy", .9f, 1}, {"crisp", .8f, .15f}, {"neon", 1.4f, .5f}, {"arcade", 1.8f, .3f}, {"cinema", .7f, .85f},
    {"laser", 2.2f, .12f}, {"haze", 1.1f, 1}, {"candle", .6f, .55f}, {"stage", 1.6f, .8f}, {"overdrive", 3, .6f}, {"halo", 1.2f, .95f},
};
} // namespace
bool mg::glass_look(const char* name, Theme& t) {
    if (name) for (auto& q : GLASS) if (!strcmp(q.name, name)) {
        t.m[MG_METRIC_GLASS_BLUR] = q.blur; t.m[MG_METRIC_GLASS_REFRACTION] = q.refraction; t.m[MG_METRIC_GLASS_DISPERSION] = q.dispersion;
        t.m[MG_METRIC_GLASS_HIGHLIGHT] = q.highlight; t.m[MG_METRIC_GLASS_DEPTH] = q.depth; t.m[MG_METRIC_GLASS_LIGHT] = q.light;
        return true;
    }
    return false;
}
extern "C" {
int mg_glass_preset(const char* name) { if (!g || !glass_look(name, g->thTo)) return 0; glass_look(name, g->th); g->follow &= ~FOLLOW_THEME; return 1; }
int mg_glass_preset_count(void) { return (int)(sizeof GLASS / sizeof *GLASS); }
const char* mg_glass_preset_name(int k) { return k >= 0 && k < mg_glass_preset_count() ? GLASS[k].name : ""; }
int mg_bloom_preset(const char* name) { if (name) for (auto& q : BLOOM) if (!strcmp(q.name, name)) { mg_bloom(q.strength, q.radius); return 1; } return 0; }
int mg_bloom_preset_count(void) { return (int)(sizeof BLOOM / sizeof *BLOOM); }
const char* mg_bloom_preset_name(int k) { return k >= 0 && k < mg_bloom_preset_count() ? BLOOM[k].name : ""; }
}
