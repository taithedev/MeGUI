// Controls, text, feedback, data views and custom items.
#include "internal.h"

using namespace mg;

namespace mg {

Col level_col(int l) { return l == MG_SUCCESS ? T(MG_COL_SUCCESS) : l == MG_WARNING ? T(MG_COL_WARNING) : l == MG_ERROR ? T(MG_COL_DANGER) : T(MG_COL_ACCENT2); }

// Reserves a labelled row. Returns false when the filter hides it.
bool row(const char* label, float h, Row& o, float maxText) {
    if (!g || g->lay.empty() || filtered(label)) return false;
    o.id = widget_id(label);
    o.desc.swap(g->desc);
    g->desc.clear();
    float extra = 0;
    std::vector<std::pair<const char*, const char*>> lines;
    float dw = 0;
    if (!o.desc.empty()) {
        const Layout& l = top();
        dw = (l.flow == Flow::Cells ? (l.w - l.gap * (l.cols - 1)) / l.cols : l.w) - maxText;
        lines = wrap(o.desc.c_str(), dw, fsz() - 2, 0);
        extra = lines.size() * (fsz() + 1) + 2;
    }
    o.r = alloc(top().flow == Flow::H ? 170.f : 0.f, h + extra);
    o.cy = o.r.y + h * .5f;
    for (size_t i = 0; i < lines.size(); i++)
        text(o.r.x, o.r.y + h + (i + .5f) * (fsz() + 1) - 3, fsz() - 2, 0, T(MG_COL_TEXT_FAINT), lines[i].first, lines[i].second);
    return true;
}
void set_last(u64 id, const Rect& r, bool hover, float ctl) {
    g->last.id = id; g->last.r = r; g->last.hover = hover; g->last.right = hover && g->pressed[1]; g->last.ctl = ctl; g->last.gear = ctl > 0;
}
static bool on_gear(u64 id, float ctl, float y, float h) {
    if (st(id).gear < g->frame - 1) return false;
    return Rect{ctl - 28, y, 24, h}.has(g->mx, g->my);
}
void field(const Rect& r, float hv, float on) {
    float fr = M(MG_METRIC_FIELD_RADIUS);
    if (liquid()) { // a plain dent, no outline
        rect(r, fr, mix(T(MG_COL_FIELD), fade(T(MG_COL_TEXT), .2f), .35f * hv));
        if (on > 0) border(r, fr, 1.5f, fade(T(MG_COL_ACCENT), .8f * on));
        return;
    }
    if (on > 0) shadow(r, fr, 9, fade(T(MG_COL_ACCENT), .3f * on * M(MG_METRIC_GLOW)));
    panel(r, fr, mix(T(MG_COL_FIELD), mix(T(MG_COL_FIELD), T(MG_COL_TEXT), .06f), hv), mix(T(MG_COL_BORDER), T(MG_COL_ACCENT), on));
}
Rect switch_rect(float right, float cy) {
    if (!liquid()) return {right - 34, cy - 9.5f, 34, 19};
    const float h = std::max(19.f, M(MG_METRIC_KNOB_SIZE) + 4), w = std::max(34.f, knob_width(h - 4) + 4 + h * .75f);
    return {right - w, cy - h * .5f, w, h};
}
void switch_track(const Rect& sw, float a, float hv) {
    const Col off = liquid() ? mix(T(MG_COL_FIELD), fade(T(MG_COL_TEXT), .24f), .4f + .2f * hv) : mix(T(MG_COL_FIELD), T(MG_COL_TEXT), .1f + .06f * hv);
    const float half = sw.h * .5f, sr = std::min(half, size_or(MG_METRIC_SWITCH_RADIUS, half));
    if (a > 0) shadow(sw, sr, 9, fade(T(MG_COL_ACCENT), .5f * a * M(MG_METRIC_GLOW)));
    if (liquid()) { // green, unless a style asks for its own accent
        Col on = T(MG_COL_SUCCESS);
        for (auto& s : g->styles) if (!s.metric && s.slot == MG_COL_ACCENT) on = T(MG_COL_ACCENT);
        rect(sw, sr, mix(off, on, a));
    } else gradient(sw, sr, mix(off, T(MG_COL_ACCENT), a), mix(off, T(MG_COL_ACCENT2), a), false);
}

// The part of a switch that moves. With liquid glass it lifts off as a clear drop while it is held or under way.
void switch_knob(u64 id, const Rect& sw, bool on, bool held, Col c) {
    const float ks = std::min(M(MG_METRIC_KNOB_SIZE), sw.h), pad = (sw.h - ks) * .5f, lift = anim(id, 3, held ? 1.f : 0.f, 22), wd = ks + 3 * lift;
    const float t = glide(id, 2, on ? 1.f : 0.f), kr = size_or(MG_METRIC_KNOB_RADIUS, ks * .5f), speed = std::min(1.f, fabsf(st(id).v[2]) * .12f);
    if (liquid()) {
        const float w = knob_width(ks), up = std::max(lift, speed);
        Rect k{sw.x + pad + clampf(t, -.06f, 1.06f) * (sw.w - 2 * pad - w), sw.y + pad, w, ks};
        shadow({k.x, k.y + 1, k.w, k.h}, kr, 4, {0, 0, 0, .22f * (1 - up)});
        if (up < .98f) rect(k, kr, fade(hex(0xFFFFFFFF), 1 - up));
        if (up > .02f) glass(k.inset(-4.5f * up), kr + 4.5f * up, {1, 1, 1, .08f}, {up, 0, 0});
        return;
    }
    Rect k{sw.x + pad + clampf(t, -.12f, 1.12f) * (sw.w - 2 * pad - wd) - speed * 2, sw.y + pad, wd + speed * 4, ks};
    rect(k, kr, c);
}

// Track with a filled part and knobs. lo/hi are 0..1.
static float knob_room() { return liquid() ? knob_width(M(MG_METRIC_KNOB_SIZE)) * .5f : 0; } // a wide knob stops at the ends of its track
static float track_at(const Rect& t) { const float in = std::min(knob_room(), t.w * .4f); return clampf((g->mx - t.x - in) / std::max(1.f, t.w - 2 * in), 0, 1); }
static void track(u64 id, const Rect& t, float lo, float hi, bool range, const Hit& h, int hot) {
    float cy = t.cy(), th = M(MG_METRIC_TRACK_HEIGHT);
    Rect bg{t.x, cy - th / 2, t.w, th};
    rect(bg, th / 2, liquid() ? mix(T(MG_COL_FIELD), fade(T(MG_COL_TEXT), .24f), .4f) : mix(T(MG_COL_FIELD), T(MG_COL_TEXT), .07f));
    const float in = std::min(knob_room(), t.w * .4f), x0_ = t.x + in, span = t.w - 2 * in;
    float x0 = x0_ + span * lo, x1 = x0_ + span * hi;
    if (!range) x0 = t.x;
    Rect f{x0, cy - th / 2, std::max(0.f, x1 - x0), th};
    float glow = M(MG_METRIC_GLOW), hv = anim(id, 1, h.held ? 1.f : h.hover ? .6f : 0.f);
    if (glow > 0 && f.w > 3) shadow(f, th / 2, 8, fade(T(MG_COL_ACCENT), (.35f + .35f * hv) * glow));
    gradient(f, th / 2, range || liquid() ? T(MG_COL_ACCENT) : mix(T(MG_COL_ACCENT), T(MG_COL_FIELD), .35f), T(MG_COL_ACCENT2), false);
    auto knob = [&](float x, bool a) {
        float k = a ? hv : 0, r = M(MG_METRIC_KNOB_SIZE) * .5f + k * 1.2f, kr = size_or(MG_METRIC_KNOB_RADIUS, r);
        Col c = g->thTo.c[MG_COL_WINDOW].r > .8f ? T(MG_COL_ACCENT) : hex(0xFFFFFFFF);
        if (g->th.square > 0) { rect({x - 4 - k * .5f, cy - 6.5f - k * .7f, 8 + k, 13 + k * 1.4f}, 2.5f, c); return; }
        if (liquid()) { // a white pill. Held, it becomes a clear lens over the track
            const float up = a ? anim(id, 3, h.held ? 1.f : 0.f, 20) : 0, hh = M(MG_METRIC_KNOB_SIZE) * .5f, hw = knob_width(hh), kr2 = size_or(MG_METRIC_KNOB_RADIUS, hh);
            shadow({x - hw, cy - hh + 1.5f, hw * 2, hh * 2}, kr2, 5, {0, 0, 0, .3f * (1 - up * .6f)});
            if (up < .98f) rect({x - hw, cy - hh, hw * 2, hh * 2}, kr2, fade(hex(0xFFFFFFFF), 1 - up));
            if (up > .02f) glass({x - hw - 5 * up, cy - hh - 4 * up, (hw + 5 * up) * 2, (hh + 4 * up) * 2}, kr2 + 4 * up, {1, 1, 1, .05f}, {up, 0, 0});
            return;
        }
        shadow({x - r, cy - r + 1, r * 2, r * 2}, kr, 4, {0, 0, 0, .35f});
        rect({x - r, cy - r, r * 2, r * 2}, kr, c);
    };
    if (range) knob(x0, hot == 0);
    knob(x1, !range || hot == 1);
}

// Shows a value; double-click or Ctrl+click to type a new one.
bool value_text(u64 id, const Rect& r, const std::string& shown, float cur, float* out) {
    u64 nid = hash(id, "num");
    if (g->numId == nid) {
        bool done = false;
        if (g->numStart) { g->focus = nid; g->numStart = false; g->focusVisible = false; }
        Rect f{r.r() - 64, r.cy() - 10, 64, 20};
        panel(f, 5, T(MG_COL_FIELD), T(MG_COL_ACCENT));
        edit_line(nid, {f.x + 6, f.y + 1, f.w - 12, f.h - 2}, g->numBuf, sizeof g->numBuf, nullptr, 0, false, &done);
        if (done || g->focus != nid) {
            char* e;
            float v = strtof(g->numBuf, &e);
            g->numId = 0;
            if (e != g->numBuf && std::isfinite(v)) { *out = v; return true; }
        }
        return false;
    }
    float w = text_w(shown.c_str(), nullptr, fsz() - .5f, 0);
    Rect t{r.r() - w - 4, r.y, w + 4, r.h};
    bool hv = mouse_in(t) && !disabled();
    text(r.r() - w, r.cy(), fsz() - .5f, 0, hv ? T(MG_COL_TEXT) : mix(T(MG_COL_TEXT), T(MG_COL_TEXT_DIM), .35f), shown.c_str());
    if (hv) g->cursor = 1;
    if (hv && g->pressed[0] && (g->dbl || (g->mods & 2))) {
        g->numId = nid;
        g->numStart = true;
        g->pressClaimed = true;
        snprintf(g->numBuf, sizeof g->numBuf, "%g", (double)cur);
    }
    return false;
}

static int slider(const char* label, float* v, float lo, float hi, const char* f, bool integer) {
    Row o;
    if (!row(label, 38, o)) return 0;
    if (hi < lo) std::swap(lo, hi);
    bool ch = persist(o.id, 'f', 1, v, nullptr);
    float before = *v;
    Rect t{o.r.x, o.r.y + 21, o.r.w, 16};
    Hit h = hit(o.id, t);
    if (h.held || h.click) *v = lerpf(lo, hi, track_at(t));
    if (h.focus) {
        float step = integer ? 1.f : (hi - lo) / 100;
        if (take_key(263)) *v -= step;
        if (take_key(262)) *v += step;
    }
    float typed;
    std::string s = integer ? fmt_int(f, (int)lroundf(*v)) : fmt_float(f, *v);
    if (value_text(o.id, {o.r.x, o.r.y, o.r.w, 20}, s, *v, &typed)) *v = typed;
    if (*v != before) { *v = clampf(*v, lo, hi); if (integer) *v = roundf(*v); }
    float k = hi > lo ? clampf((*v - lo) / (hi - lo), 0, 1) : 0;
    float shown = h.held ? k : anim(o.id, 0, k, 22);
    if (h.held) { State& q = st(o.id); q.a[0] = k; q.set |= 1; }
    text_fit(o.r.x, o.r.y + 10, o.r.w - 70, fsz(), 0, T(MG_COL_TEXT_DIM), label, label_end(label));
    track(o.id, t, 0, shown, false, h, 1);
    focus_ring(h, t.inset(1), 6);
    set_last(o.id, o.r, mouse_in(o.r));
    ch |= *v != before;
    if (*v != before && hi > lo && (int)((before - lo) / (hi - lo) * 24) != (int)((*v - lo) / (hi - lo) * 24)) cue(MG_SOUND_SLIDE);
    persist(o.id, 'f', 1, v, nullptr);
    return ch;
}

static void rgb_hsv(float r, float gg, float b, float& h, float& s, float& v) {
    float mx = std::max(r, std::max(gg, b)), mn = std::min(r, std::min(gg, b)), d = mx - mn;
    v = mx;
    s = mx > 0 ? d / mx : 0;
    if (d <= 0) return; // keep the previous hue for greys
    h = mx == r ? fmodf((gg - b) / d + 6, 6.f) : mx == gg ? (b - r) / d + 2 : (r - gg) / d + 4;
    h /= 6;
}
static void hsv_rgb(float h, float s, float v, float& r, float& gg, float& b);
Col from_hsv(float h, float s, float v) { Col c{0, 0, 0, 1}; hsv_rgb(h, s, v, c.r, c.g, c.b); return c; }
void to_hsv(const Col& c, float& h, float& s, float& v) { rgb_hsv(c.r, c.g, c.b, h, s, v); }
static void hsv_rgb(float h, float s, float v, float& r, float& gg, float& b) {
    auto f = [&](float n) { float k = fmodf(n + h * 6, 6.f); return v - v * s * clampf(std::min(k, 4 - k), 0, 1); };
    r = f(5); gg = f(3); b = f(1);
}

bool option(const char* label, bool on, bool multi, int i) {
    u64 id = hash(hash_id(label), std::to_string(i).c_str());
    Rect r = alloc(0, rh(29));
    Hit h = hit(id, r);
    float hv = anim(id, 0, h.hover ? 1.f : 0.f, 26), a = anim(id, 1, on ? 1.f : 0.f);
    if (hv > 0 || a > 0) rect(r, M(MG_METRIC_FIELD_RADIUS) - 1, mix(fade(T(MG_COL_TEXT), .07f * hv), fade(T(MG_COL_ACCENT), .2f), a));
    text_fit(r.x + 10, r.cy(), r.w - 36, fsz(), 0, mix(T(MG_COL_TEXT_DIM), T(MG_COL_TEXT), std::max(hv, a)), label, label_end(label));
    if (a > .01f) icon("check", r.r() - 16, r.cy(), 13, fade(T(MG_COL_ACCENT2), a));
    focus_ring(h, r.inset(2), 5);
    if (h.click && !multi) mg_popup_close();
    return h.click;
}

// Shared by combo and multi_combo: the closed field. Returns whether the list is open.
static bool combo_field(const char* label, const std::string& value, Row& o, Rect& f) {
    f = o.r;
    f.h = rh(34);
    Hit h = hit(o.id, f);
    u64 pid = hash(o.id, "list");
    bool open = popup_is_open(pid);
    if (h.click) { popup_open(pid, false); open = true; }
    float hv = anim(o.id, 0, h.hover ? 1.f : 0.f), a = anim(o.id, 1, open ? 1.f : 0.f);
    field(f, hv, a);
    float lw = std::min(text_w(label, label_end(label), fsz(), 0), f.w * .55f);
    if (label_end(label) != label) text_fit(f.x + 11, f.cy(), f.w * .55f, fsz(), 0, T(MG_COL_TEXT_DIM), label, label_end(label)); else lw = 0;
    icon("chevrons", f.r() - 17, f.cy(), 13, mix(T(MG_COL_TEXT_FAINT), T(MG_COL_TEXT), std::max(a, hv)));
    float room = f.w - lw - 52, vw = std::min(room, text_w(value.c_str(), nullptr, fsz(), 0));
    text_fit(lw > 0 ? f.r() - 30 - vw : f.x + 11, f.cy(), room, fsz(), 0, T(MG_COL_TEXT), value.c_str());
    focus_ring(h, f, M(MG_METRIC_FIELD_RADIUS));
    set_last(o.id, f, h.hover);
    return open;
}

static int press_button(const char* label, const char* ic, int style) {
    Row o;
    if (!row(label, rh(34), o)) return 0;
    Rect r = o.r;
    const Radii own = take_corners();
    Shape use(own);
    if (top().flow == Flow::H) { // size to the label in headers
        float w = text_w(label, label_end(label), fsz(), 0) + (has_icon(ic) ? 48.f : 28.f);
        top().x -= r.w - w;
        r.w = w;
    }
    r.h = rh(34);
    Hit h = hit(o.id, r);
    float hv = anim(o.id, 0, h.hover ? 1.f : 0.f), pr = glide(o.id, 1, h.held ? 1.f : 0.f, 34), fr = std::min(button_radius(), r.h * .5f);
    const bool glassy = style == MG_BUTTON_GLASS;
    Rect b = r.inset(liquid() && (glassy || style == MG_BUTTON_ACCENT) ? -1.6f * pr : pr * .8f); // glass swells under the finger
    Col fg = T(MG_COL_TEXT);
    if (style == MG_BUTTON_ACCENT) {
        shadow({b.x, b.y + 2, b.w, b.h - 2}, fr, 13, fade(T(MG_COL_ACCENT), (.45f + .3f * hv) * M(MG_METRIC_GLOW)));
        if (liquid()) { rect(b, fr, mix(T(MG_COL_ACCENT), hex(0xFFFFFFFF), .08f * hv + .1f * clampf(pr, 0, 1))); rim(b, fr, .55f); }
        else gradient(b, fr, mix(T(MG_COL_ACCENT2), hex(0xFFFFFFFF), hv * .1f), mix(T(MG_COL_ACCENT), T(MG_COL_ACCENT2), hv * .3f), true);
        fg = T(MG_COL_ON_ACCENT);
    } else if (style == MG_BUTTON_GLASS) {
        shadow(b, fr, 10 * M(MG_METRIC_SHADOW), fade(T(MG_COL_SHADOW), .6f), true);
        glass(b, fr, fade(T(MG_COL_WINDOW).r > .6f ? Col{1, 1, 1, 1} : mix(T(MG_COL_FIELD), T(MG_COL_TEXT), .25f), .14f + .1f * hv), {1, .6f, clampf(pr, 0, 1)});
    } else if (style == MG_BUTTON_DANGER) {
        panel(b, fr, fade(T(MG_COL_DANGER), .14f + .14f * hv), fade(T(MG_COL_DANGER), .45f));
        fg = mix(T(MG_COL_DANGER), T(MG_COL_TEXT), .25f);
    } else if (style == MG_BUTTON_GHOST) {
        rect(b, fr, fade(T(MG_COL_TEXT), .07f * hv));
        fg = mix(T(MG_COL_TEXT_DIM), T(MG_COL_TEXT), hv);
    } else if (liquid()) {
        rect(b, fr, fade(T(MG_COL_TEXT), (light_theme() ? .075f : .14f) + .06f * hv));
    } else {
        const float old = M(MG_METRIC_FIELD_RADIUS);
        g->th.m[MG_METRIC_FIELD_RADIUS] = fr;
        field(b, hv, 0);
        g->th.m[MG_METRIC_FIELD_RADIUS] = old;
    }
    float w = text_w(label, label_end(label), fsz(), 0), iw = has_icon(ic) ? 22.f : 0.f;
    float x = b.cx() - std::min(b.w - 16, w + iw) * .5f;
    if (iw > 0) icon(ic, x + 7, b.cy(), 15, fg);
    text_fit(x + iw, b.cy(), b.r() - 6 - x - iw, fsz(), 0, fg, label, label_end(label));
    focus_ring(h, r, fr);
    set_last(o.id, r, h.hover);
    return h.click;
}

float pill_w(const char* s) { return text_w(s, nullptr, fsz() - 1.5f, 1) + 16; }
void pill(float x, float cy, const char* s, int level) {
    Col c = level_col(level);
    Rect r{x, cy - 10, pill_w(s), 20};
    rect(r, 7, fade(c, .15f));
    text_center(r, fsz() - 1.5f, 1, mix(c, T(MG_COL_TEXT), .2f), s);
}

void bounds(const float* v, int n, float& lo, float& hi) {
    if (lo < hi) return;
    lo = 1e30f; hi = -1e30f;
    for (int i = 0; i < n; i++) if (std::isfinite(v[i])) { lo = std::min(lo, v[i]); hi = std::max(hi, v[i]); }
    if (lo > hi) { lo = 0; hi = 1; }
    float p = (hi - lo) * .12f;
    if (p <= 0) p = 1;
    lo -= p; hi += p;
}

} // namespace mg

extern "C" {

// ---- buttons and switches ------------------------------------------------------------

int mg_button(const char* l) { return press_button(l ? l : "", nullptr, MG_BUTTON_DEFAULT); }
int mg_button_ex(const char* l, const char* ic, int style) { return press_button(l ? l : "", ic, style); }

int mg_toggle(const char* label, int* v) {
    Row o;
    if (!v || !label || !row(label, rh(28), o, switch_rect(0, 0).w + 10)) return 0;
    if (top().flow == Flow::Cell && label_end(label) == label) o.r.w = std::min(o.r.w, switch_rect(0, 0).w);
    float f = (float)*v;
    int ch = persist(o.id, 'f', 1, &f, nullptr);
    if (ch) *v = f != 0;
    Rect sw = switch_rect(o.r.r(), o.cy);
    Hit h = on_gear(o.id, sw.x, o.r.y, rh(28)) ? Hit() : hit(o.id, o.r);
    if (h.click) { *v = !*v; ch = 1; cue(*v ? MG_SOUND_ON : MG_SOUND_OFF); }
    float a = anim(o.id, 0, *v ? 1.f : 0.f, 18), hv = anim(o.id, 1, h.hover ? 1.f : 0.f);
    text_fit(o.r.x, o.cy, o.r.w - (st(o.id).gear >= g->frame - 1 ? sw.w + 38 : sw.w + 10), fsz(), 0, mix(mix(T(MG_COL_TEXT_DIM), T(MG_COL_TEXT), hv * .6f), T(MG_COL_TEXT), a), label, label_end(label));
    const float sr = std::min(sw.h * .5f, size_or(MG_METRIC_SWITCH_RADIUS, sw.h * .5f));
    switch_track(sw, a, hv);
    switch_knob(o.id, sw, *v != 0, h.held, mix(T(MG_COL_TEXT_DIM), T(MG_COL_ON_ACCENT), a));
    focus_ring(h, sw, sr);
    set_last(o.id, o.r, h.hover, sw.x);
    f = (float)*v;
    persist(o.id, 'f', 1, &f, nullptr);
    return ch;
}
int mg_checkbox(const char* label, int* v) {
    Row o;
    if (!v || !label || !row(label, rh(28), o, 30)) return 0;
    if (top().flow == Flow::Cell && label_end(label) == label) o.r.w = std::min(o.r.w, 19.f);
    float f = (float)*v;
    int ch = persist(o.id, 'f', 1, &f, nullptr);
    if (ch) *v = f != 0;
    Rect b{o.r.r() - 19, o.cy - 9.5f, 19, 19};
    Hit h = on_gear(o.id, b.x, o.r.y, rh(28)) ? Hit() : hit(o.id, o.r);
    if (h.click) { *v = !*v; ch = 1; cue(*v ? MG_SOUND_ON : MG_SOUND_OFF); }
    float a = anim(o.id, 0, *v ? 1.f : 0.f, 20), hv = anim(o.id, 1, h.hover ? 1.f : 0.f), rd = std::min(9.5f, size_or(MG_METRIC_CHECK_RADIUS, std::min(6.f, M(MG_METRIC_FIELD_RADIUS)))), pop = glide(o.id, 2, *v ? 1.f : 0.f, 24);
    text_fit(o.r.x, o.cy, o.r.w - 56, fsz(), 0, mix(mix(T(MG_COL_TEXT_DIM), T(MG_COL_TEXT), hv * .6f), T(MG_COL_TEXT), a), label, label_end(label));
    if (a > 0) shadow(b, rd, 9, fade(T(MG_COL_ACCENT), .5f * a * M(MG_METRIC_GLOW)));
    panel(b, rd, mix(mix(T(MG_COL_FIELD), T(MG_COL_TEXT), .06f * hv), T(MG_COL_ACCENT), a), mix(fade(T(MG_COL_TEXT), .16f), T(MG_COL_ACCENT2), a));
    if (a > .02f) icon("check", b.cx(), b.cy(), clampf(9 + 5 * pop, 4, 17), fade(T(MG_COL_ON_ACCENT), a));
    focus_ring(h, b, rd);
    set_last(o.id, o.r, h.hover, b.x);
    f = (float)*v;
    persist(o.id, 'f', 1, &f, nullptr);
    return ch;
}
int mg_radio(const char* label, int* cur, int value) {
    Row o;
    if (!cur || !label || !row(label, rh(26), o)) return 0;
    Hit h = hit(o.id, o.r);
    float f = (float)*cur;
    int ch = persist(o.id, 'f', 1, &f, nullptr);
    if (ch) *cur = (int)f;
    if (h.click && *cur != value) { *cur = value; f = (float)value; ch = 1; }
    persist(o.id, 'f', 1, &f, nullptr);
    float a = anim(o.id, 0, *cur == value ? 1.f : 0.f, 20), hv = anim(o.id, 1, h.hover ? 1.f : 0.f), cx = o.r.x + 9;
    Rect c{cx - 8.5f, o.cy - 8.5f, 17, 17};
    if (a > 0) shadow(c, 8.5f, 8, fade(T(MG_COL_ACCENT), .45f * a * M(MG_METRIC_GLOW)));
    panel(c, 8.5f, mix(mix(T(MG_COL_FIELD), T(MG_COL_TEXT), .06f * hv), T(MG_COL_ACCENT), a), mix(fade(T(MG_COL_TEXT), .16f), T(MG_COL_ACCENT2), a));
    if (a > .02f) circle(cx, o.cy, 3.4f * clampf(glide(o.id, 2, *cur == value ? 1.f : 0.f, 24), 0, 1.4f), T(MG_COL_ON_ACCENT));
    text_fit(o.r.x + 27, o.cy, o.r.w - 27, fsz(), 0, mix(mix(T(MG_COL_TEXT_DIM), T(MG_COL_TEXT), hv * .6f), T(MG_COL_TEXT), a), label, label_end(label));
    focus_ring(h, c, 8.5f);
    set_last(o.id, o.r, h.hover);
    return ch;
}

// ---- numbers ----------------------------------------------------------------------------

int mg_slider_float(const char* label, float* v, float lo, float hi, const char* f) { return v && label ? slider(label, v, lo, hi, f, false) : 0; }
int mg_slider_int(const char* label, int* v, int lo, int hi, const char* f) {
    if (!v || !label) return 0;
    float x = (float)*v;
    int ch = slider(label, &x, (float)lo, (float)hi, f, true);
    if (ch) *v = (int)lroundf(x);
    return ch;
}
int mg_range(const char* label, float* a, float* b, float lo, float hi, const char* f) {
    Row o;
    if (!a || !b || !label || !row(label, 38, o)) return 0;
    if (hi < lo) std::swap(lo, hi);
    float v[2] = {*a, *b};
    bool ch = persist(o.id, 'f', 2, v, nullptr);
    float before[2] = {v[0], v[1]};
    Rect t{o.r.x, o.r.y + 21, o.r.w, 16};
    Hit h = hit(o.id, t);
    State& s = st(o.id);
    float span = std::max(1e-9f, hi - lo), m = lerpf(lo, hi, track_at(t));
    if (g->pressed[0] && (h.held || h.click)) s.a[2] = fabsf(m - v[0]) < fabsf(m - v[1]) || (v[0] == v[1] && m < v[0]) ? 0.f : 1.f;
    int hot = (int)s.a[2];
    if (h.held) v[hot] = hot == 0 ? std::min(m, v[1]) : std::max(m, v[0]);
    if (h.focus) {
        float d = (take_key(262) ? 1.f : 0.f) - (take_key(263) ? 1.f : 0.f);
        if (d != 0) v[hot] = hot == 0 ? clampf(v[0] + d * span / 100, lo, v[1]) : clampf(v[1] + d * span / 100, v[0], hi);
        if (h.click && !g->pressed[0] && !g->released[0]) s.a[2] = hot ? 0.f : 1.f; // Space or Enter: the other knob
    }
    std::string tx = fmt_float(f, v[0]) + " - " + fmt_float(f, v[1]);
    float w = text_w(tx.c_str(), nullptr, fsz() - .5f, 0);
    text(o.r.r() - w, o.r.y + 10, fsz() - .5f, 0, mix(T(MG_COL_TEXT), T(MG_COL_TEXT_DIM), .35f), tx.c_str());
    text_fit(o.r.x, o.r.y + 10, o.r.w - w - 8, fsz(), 0, T(MG_COL_TEXT_DIM), label, label_end(label));
    track(o.id, t, clampf((v[0] - lo) / span, 0, 1), clampf((v[1] - lo) / span, 0, 1), true, h, hot);
    focus_ring(h, t.inset(1), 6);
    set_last(o.id, o.r, mouse_in(o.r));
    ch = ch || v[0] != before[0] || v[1] != before[1];
    persist(o.id, 'f', 2, v, nullptr);
    if (ch) { *a = v[0]; *b = v[1]; }
    return ch;
}
int mg_number(const char* label, float* v, float step, float lo, float hi, const char* f) {
    Row o;
    if (!v || !label || !row(label, 32, o)) return 0;
    if (hi < lo) std::swap(lo, hi);
    bool ch = persist(o.id, 'f', 1, v, nullptr);
    float before = *v;
    const float bw = std::min(116.f, std::max(70.f, o.r.w)); // narrow places get a narrow box
    Rect b{o.r.r() - bw, o.r.y + 1, bw, 30};
    field(b, mouse_in(b) ? .6f : 0.f, 0);
    const char* ic[] = {"minus", "plus"};
    for (int i = 0; i < 2; i++) {
        Rect k{i ? b.r() - 28 : b.x, b.y, 28, b.h};
        u64 id = hash(o.id, ic[i]);
        Hit h = hit(id, k, false);
        State& s = st(id);
        s.a[1] = h.held ? s.a[1] + g->dt : 0;
        bool rep = s.a[1] > .4f && fmodf(s.a[1], .06f) < g->dt;
        if (h.held) g->animating = true;
        if ((g->pressed[0] && (h.held || h.click)) || rep) *v += i ? step : -step;
        icon(ic[i], k.cx(), k.cy(), 12, h.hover || h.held ? T(MG_COL_TEXT) : T(MG_COL_TEXT_DIM));
    }
    u64 nid = hash(o.id, "num");
    if (g->numId == nid) {
        bool done = false;
        if (g->numStart) { g->focus = nid; g->numStart = false; g->focusVisible = false; }
        edit_line(nid, {b.x + 30, b.y + 2, b.w - 60, b.h - 4}, g->numBuf, sizeof g->numBuf, nullptr, 0, true, &done);
        if (done || g->focus != nid) {
            char* e;
            float x = strtof(g->numBuf, &e);
            if (e != g->numBuf && std::isfinite(x)) *v = x;
            g->numId = 0;
        }
    } else {
        Rect m{b.x + 28, b.y, b.w - 56, b.h};
        Hit h = hit(o.id, m);
        if (h.hover) g->cursor = 1;
        if (h.click) { g->numId = nid; g->numStart = true; snprintf(g->numBuf, sizeof g->numBuf, "%g", (double)*v); g->animating = true; }
        if (h.focus) { if (take_key(262)) *v += step; if (take_key(263)) *v -= step; }
        text_center(m, fsz(), 0, T(MG_COL_TEXT), fmt_float(f, *v).c_str());
        focus_ring(h, b, M(MG_METRIC_FIELD_RADIUS));
    }
    if (*v != before) *v = clampf(*v, lo, hi);
    text_fit(o.r.x, o.cy, o.r.w - 126, fsz(), 0, T(MG_COL_TEXT_DIM), label, label_end(label));
    set_last(o.id, o.r, mouse_in(o.r));
    ch |= *v != before;
    persist(o.id, 'f', 1, v, nullptr);
    return ch;
}

// ---- choices ------------------------------------------------------------------------------

int mg_combo(const char* label, int* cur, const char* const* items, int n) {
    Row o;
    if (!cur || !items || !label || !row(label, rh(34), o)) return 0;
    float f = (float)*cur;
    int ch = persist(o.id, 'f', 1, &f, nullptr);
    if (ch) *cur = std::max(0, std::min(n - 1, (int)f));
    Rect r;
    bool open = combo_field(label, *cur >= 0 && *cur < n ? std::string(items[*cur], label_end(items[*cur])) : "None", o, r);
    Item keep = g->last;
    if (open && popup_begin(hash(o.id, "list"), r, r.w, 292)) {
        for (int i = 0; i < n; i++) if (option(items[i], i == *cur, false, i) && i != *cur) { *cur = i; ch = 1; }
        popup_end();
    }
    g->last = keep;
    f = (float)*cur;
    persist(o.id, 'f', 1, &f, nullptr);
    return ch;
}
int mg_multi_combo(const char* label, unsigned* mask, const char* const* items, int n) {
    Row o;
    if (!mask || !items || !label || !row(label, rh(34), o)) return 0;
    n = std::min(n, 32);
    float f[2] = {(float)(*mask & 0xFFFF), (float)(*mask >> 16)}; // floats hold 24 bits exactly
    int ch = persist(o.id, 'f', 2, f, nullptr);
    if (ch) *mask = (unsigned)f[0] | ((unsigned)f[1] << 16);
    std::string v;
    for (int i = 0; i < n; i++) if (*mask >> i & 1u) { if (!v.empty()) v += ", "; v.append(items[i], label_end(items[i])); }
    Rect r;
    bool open = combo_field(label, v.empty() ? "None" : v, o, r);
    Item keep = g->last;
    if (open && popup_begin(hash(o.id, "list"), r, r.w, 292)) {
        for (int i = 0; i < n; i++) if (option(items[i], (*mask >> i & 1u) != 0, true, i)) { *mask ^= 1u << i; ch = 1; }
        popup_end();
    }
    g->last = keep;
    f[0] = (float)(*mask & 0xFFFF); f[1] = (float)(*mask >> 16);
    persist(o.id, 'f', 2, f, nullptr);
    return ch;
}
int mg_selectable(const char* label, const char* ic, int on) {
    Row o;
    if (!label || !row(label, rh(32), o)) return 0;
    Hit h = hit(o.id, o.r);
    float hv = anim(o.id, 0, h.hover ? 1.f : 0.f, 24), a = anim(o.id, 1, on ? 1.f : 0.f), fr = M(MG_METRIC_FIELD_RADIUS);
    rect(o.r, fr, mix(fade(T(MG_COL_TEXT), .06f * hv), fade(T(MG_COL_ACCENT), .2f), a));
    float x = o.r.x + 10;
    Col c = mix(mix(T(MG_COL_TEXT_DIM), T(MG_COL_TEXT), hv), T(MG_COL_TEXT), a);
    if (has_icon(ic)) { icon(ic, x + 7, o.cy, 15, mix(c, T(MG_COL_ACCENT2), a)); x += 24; }
    text_fit(x, o.cy, o.r.r() - x - 8, fsz(), 0, c, label, label_end(label));
    focus_ring(h, o.r, fr);
    set_last(o.id, o.r, h.hover);
    return h.click;
}

// ---- text input ------------------------------------------------------------------------------

int mg_input_text(const char* label, char* buf, int cap, const char* hint, unsigned flags) {
    Row o;
    if (!buf || cap < 2 || !label) return 0;
    bool has = label_end(label) != label && top().flow != Flow::H;
    if (!row(label, has ? 54.f : 34.f, o)) return 0;
    std::string s = buf;
    int ch = 0;
    if (!(flags & MG_TEXT_PASSWORD) && persist(o.id, 's', 0, nullptr, &s)) { // passwords are never written to disk
        ch = 1;
        size_t n = std::min(s.size(), (size_t)cap - 1);
        while (n < s.size() && n > 0 && ((u8)s[n] & 0xC0) == 0x80) n--;
        memcpy(buf, s.data(), n);
        buf[n] = 0;
    }
    if (has) text_fit(o.r.x, o.r.y + 8, o.r.w, fsz() - .5f, 0, T(MG_COL_TEXT_DIM), label, label_end(label));
    Rect f{o.r.x, o.r.y + (has ? 20.f : 0.f), o.r.w, 34};
    float a = anim(o.id, 0, g->focus == o.id ? 1.f : 0.f), hv = anim(o.id, 1, mouse_in(f) ? 1.f : 0.f);
    field(f, hv, a);
    if (edit_line(o.id, {f.x + 11, f.y + 2, f.w - 22, f.h - 4}, buf, cap, hint, flags, false, nullptr)) ch = 1;
    set_last(o.id, f, mouse_in(f));
    if (ch && !(flags & MG_TEXT_PASSWORD)) { s = buf; persist(o.id, 's', 0, nullptr, &s); }
    return ch;
}
int mg_text_area(const char* label, char* buf, int cap, float h, unsigned flags) {
    if (!g || !buf || cap < 2) return 0;
    if (h <= 0) h = std::max(80.f, top().bottom - top().y);
    u64 id = widget_id(label);
    Rect r = alloc(0, h);
    float a = anim(id, 0, g->focus == id ? 1.f : 0.f);
    panel(r, M(MG_METRIC_FIELD_RADIUS), fade(T(MG_COL_FIELD), .6f), mix(T(MG_COL_BORDER), fade(T(MG_COL_ACCENT), .7f), a));
    int ch = edit_area(id, r, buf, cap, flags);
    set_last(id, r, mouse_in(r));
    return ch;
}

const char* mg_key_name(int k) {
    static char b[16];
    if (k < 0) {
        static const char* const m[] = {"Mouse 1", "Mouse 2", "Mouse 3", "Mouse 4", "Mouse 5"};
        return -k - 1 < 5 ? m[-k - 1] : "?";
    }
    if (k == 0) return "None";
    if (k == 32) return "Space";
    if (k > 32 && k < 127) { b[0] = (char)k; b[1] = 0; return b; }
    if (k >= 290 && k <= 314) { snprintf(b, sizeof b, "F%d", k - 289); return b; }
    if (k >= 320 && k <= 329) { snprintf(b, sizeof b, "Num %d", k - 320); return b; }
    switch (k) {
    case 256: return "Esc"; case 257: return "Enter"; case 258: return "Tab"; case 259: return "Backspace";
    case 260: return "Insert"; case 261: return "Delete"; case 262: return "Right"; case 263: return "Left";
    case 264: return "Down"; case 265: return "Up"; case 266: return "Page Up"; case 267: return "Page Down";
    case 268: return "Home"; case 269: return "End"; case 280: return "Caps Lock"; case 281: return "Scroll Lock";
    case 282: return "Num Lock"; case 283: return "Print Screen"; case 284: return "Pause";
    case 330: return "Num ."; case 331: return "Num /"; case 332: return "Num *"; case 333: return "Num -"; case 334: return "Num +"; case 335: return "Num Enter";
    case 340: return "Shift"; case 341: return "Ctrl"; case 342: return "Alt"; case 343: return "Super";
    case 344: return "R Shift"; case 345: return "R Ctrl"; case 346: return "R Alt"; case 347: return "R Super"; case 348: return "Menu";
    }
    snprintf(b, sizeof b, "Key %d", k);
    return b;
}
int mg_keybind(const char* label, int* key) {
    Row o;
    if (!key || !label || !row(label, 30, o)) return 0;
    float f = (float)*key;
    int ch = persist(o.id, 'f', 1, &f, nullptr);
    if (ch) *key = (int)f;
    bool cap = g->keyCapture && g->capId == o.id;
    if (cap) {
        g->capFrame = g->frame;
        g->animating = true;
        int got = 0;
        bool end = false;
        if (!g->keys.empty()) { got = g->keys[0].key == 256 ? 0 : g->keys[0].key; end = true; g->keys.clear(); g->chars.clear(); }
        for (int i = 1; i < 5 && !end; i++) if (g->pressed[i]) { got = -(i + 1); end = true; }
        if (end) { if (*key != got) { *key = got; ch = 1; } g->keyCapture = false; }
        else if (g->pressed[0]) g->keyCapture = false;
        cap = g->keyCapture;
    }
    std::string t = cap ? "Press a key" : mg_key_name(*key);
    float w = std::max(46.f, text_w(t.c_str(), nullptr, fsz() - .5f, 0) + 22), a = anim(o.id, 0, w, 22);
    Rect b{o.r.r() - a, o.r.y + 2, a, 26};
    Hit h = hit(o.id, b);
    if (h.click && !cap) { g->keyCapture = true; g->capId = o.id; g->capFrame = g->frame; g->animating = true; }
    field(b, anim(o.id, 1, h.hover ? 1.f : 0.f), cap ? .6f + .4f * sinf(g->time * 6) : 0.f);
    text_center(b, fsz() - .5f, 0, cap ? T(MG_COL_ACCENT2) : T(MG_COL_TEXT), t.c_str());
    text_fit(o.r.x, o.cy, o.r.w - a - 10, fsz(), 0, T(MG_COL_TEXT_DIM), label, label_end(label));
    focus_ring(h, b, M(MG_METRIC_FIELD_RADIUS));
    set_last(o.id, o.r, mouse_in(o.r));
    f = (float)*key;
    persist(o.id, 'f', 1, &f, nullptr);
    return ch;
}

// ---- color --------------------------------------------------------------------------------------

int mg_color(const char* label, float* c) {
    Row o;
    if (!c || !label || !row(label, 30, o)) return 0;
    int ch = persist(o.id, 'f', 4, c, nullptr);
    Col col{c[0], c[1], c[2], c[3]};
    char hx[16], al[16];
    snprintf(hx, sizeof hx, "#%06X", (unsigned)(unhex(col) >> 8));
    snprintf(al, sizeof al, "%d%%", (int)lroundf(clampf(c[3], 0, 1) * 100));
    float aw = text_w(al, nullptr, fsz() - 1, 0), hw = text_w(hx, nullptr, fsz() - 1, 0);
    Rect sw{o.r.r() - 21, o.cy - 10.5f, 21, 21}, area{sw.x - aw - hw - 32, o.r.y, o.r.r() - sw.x + aw + hw + 32, 30};
    Hit h = hit(o.id, area);
    u64 pid = hash(o.id, "pick");
    if (h.click) popup_open(pid, false);
    float hv = anim(o.id, 0, h.hover ? 1.f : 0.f);
    Col tx = mix(T(MG_COL_TEXT_DIM), T(MG_COL_TEXT), .4f + .6f * hv);
    text(sw.x - 10 - aw, o.cy, fsz() - 1, 0, tx, al);
    text(sw.x - 22 - aw - hw, o.cy, fsz() - 1, 0, tx, hx);
    if (Inst* i = push(K_CHECKER, sw, hex(0xFFFFFFFF))) { i->radius = 10.5f * g->scale; i->soft = 5 * g->scale; }
    shadow(sw, 10.5f, 8, fade({c[0], c[1], c[2], 1}, .5f * c[3] * M(MG_METRIC_GLOW)));
    panel(sw, 10.5f, col, fade(T(MG_COL_TEXT), .25f + .3f * hv));
    text_fit(o.r.x, o.cy, area.x - o.r.x - 6, fsz(), 0, T(MG_COL_TEXT_DIM), label, label_end(label));
    focus_ring(h, sw, 10.5f);
    set_last(o.id, o.r, mouse_in(o.r));
    Item keep = g->last;
    State& s = st(pid); // hue, saturation, value and the rgb they came from
    if (popup_begin(pid, {sw.r() - 232, area.y, 1, 30}, 232, 400)) {
        top().gap = 8;
        float r2, g2, b2;
        hsv_rgb(s.a[0], s.a[1], s.a[2], r2, g2, b2);
        if (fabsf(r2 - c[0]) + fabsf(g2 - c[1]) + fabsf(b2 - c[2]) > .006f) rgb_hsv(c[0], c[1], c[2], s.a[0], s.a[1], s.a[2]);
        bool ed = false;
        Rect sv = alloc(0, 150);
        Hit a = hit(hash(pid, "sv"), sv, false);
        if (a.held || a.click) { s.a[1] = clampf((g->mx - sv.x) / sv.w, 0, 1); s.a[2] = 1 - clampf((g->my - sv.y) / sv.h, 0, 1); ed = true; }
        Col hue;
        hsv_rgb(s.a[0], 1, 1, hue.r, hue.g, hue.b);
        if (Inst* i = push(K_SV, sv, hue)) i->radius = 7 * g->scale;
        float kx = clampf(sv.x + s.a[1] * sv.w, sv.x + 6, sv.r() - 6), ky = clampf(sv.y + (1 - s.a[2]) * sv.h, sv.y + 6, sv.b() - 6);
        shadow({kx - 7, ky - 7, 14, 14}, 7, 4, {0, 0, 0, .5f});
        circle(kx, ky, 7, hex(0xFFFFFFFF));
        circle(kx, ky, 5, {c[0], c[1], c[2], 1});
        for (int k = 0; k < 2; k++) {
            Rect b = alloc(0, 14);
            Hit q = hit(hash(pid, k ? "alpha" : "hue"), b, false);
            float v = clampf((g->mx - b.x) / b.w, 0, 1);
            if (q.held || q.click) { if (k) { c[3] = v; ch = 1; } else { s.a[0] = std::min(v, .9999f); ed = true; } }
            if (k) {
                if (Inst* i = push(K_CHECKER, b, hex(0xFFFFFFFF))) { i->radius = 7 * g->scale; i->soft = 5 * g->scale; }
                gradient(b, 7, {c[0], c[1], c[2], 0}, {c[0], c[1], c[2], 1}, false);
            } else if (Inst* i = push(K_HUE, b, hex(0xFFFFFFFF))) i->radius = 7 * g->scale;
            float x = clampf(b.x + (k ? c[3] : s.a[0]) * b.w, b.x + 7, b.r() - 7);
            shadow({x - 6, b.cy() - 6, 12, 12}, 6, 4, {0, 0, 0, .5f});
            circle(x, b.cy(), 7, hex(0xFFFFFFFF));
        }
        if (ed) { hsv_rgb(s.a[0], s.a[1], s.a[2], c[0], c[1], c[2]); ch = 1; }
        Rect f = alloc(0, 30);
        u64 hid = hash(pid, "hex");
        if (g->focus != hid) snprintf(g->hexBuf, sizeof g->hexBuf, "#%08X", (unsigned)unhex({c[0], c[1], c[2], c[3]}));
        field(f, 0, g->focus == hid ? 1.f : 0.f);
        if (edit_line(hid, {f.x + 10, f.y + 2, f.w - 20, f.h - 4}, g->hexBuf, 10, "#RRGGBBAA", 0, false, nullptr)) {
            const char* p = g->hexBuf + (g->hexBuf[0] == '#');
            size_t n = strlen(p);
            if ((n == 6 || n == 8) && strspn(p, "0123456789abcdefABCDEF") == n) {
                u32 v = (u32)strtoul(p, nullptr, 16);
                Col q = hex(n == 6 ? (v << 8) | 255u : v);
                c[0] = q.r; c[1] = q.g; c[2] = q.b;
                if (n == 8) c[3] = q.a;
                ch = 1;
            }
        }
        popup_end();
    }
    g->last = keep;
    persist(o.id, 'f', 4, c, nullptr);
    return ch;
}

// ---- text and feedback -------------------------------------------------------------------------------

static void paragraph(const char* s, float size, int bold, Col c) {
    if (!g || g->lay.empty() || !s) return;
    if (top().flow == Flow::H) { float w = text_w(s, nullptr, size, bold); Rect r = alloc(w, 20); text(r.x, r.cy(), size, bold, c, s); return; }
    const Layout& l = top();
    float w = l.flow == Flow::Cells ? (l.w - l.gap * (l.cols - 1)) / l.cols : l.w, lh = floorf(size * 1.45f);
    auto lines = wrap(s, w, size, bold);
    Rect r = alloc(0, lines.size() * lh);
    for (size_t i = 0; i < lines.size(); i++) text(r.x + (g->align > 0 ? std::max(0.f, w - text_w(lines[i].first, lines[i].second, size, bold)) * g->align : 0), r.y + (i + .5f) * lh, size, bold, c, lines[i].first, lines[i].second);
}
void mg_text(const char* s) { if (g) paragraph(s, fsz(), 0, T(MG_COL_TEXT)); }
void mg_text_muted(const char* s) { if (g) paragraph(s, fsz() - .5f, 0, T(MG_COL_TEXT_DIM)); }
void mg_text_colored(const char* s, mg_color_t c) { if (g) paragraph(s, fsz(), 0, hex(c)); }
void mg_heading(const char* s) { if (g) paragraph(s, fsz() + 4, 1, T(MG_COL_TEXT)); }
void mg_describe(const char* s) { if (g) g->desc = s ? s : ""; }
void mg_separator(void) {
    if (!g || g->lay.empty()) return;
    if (top().flow == Flow::H) { Rect r = alloc(1, 20); rect(r, 0, T(MG_COL_BORDER)); return; }
    Rect r = alloc(0, 9);
    rect({r.x, floorf(r.cy()), r.w, 1}, 0, T(MG_COL_BORDER));
}
void mg_space(float h) { if (g && g->lay.size()) { Layout& l = top(); if (l.flow == Flow::H) l.x += h; else l.y += h; } }
void mg_badge(const char* label, const char* value, int level) {
    Row o;
    if (!label || !value || !row(label, 26, o)) return;
    float w = pill_w(value);
    text_fit(o.r.x, o.cy, o.r.w - w - 8, fsz(), 0, T(MG_COL_TEXT_DIM), label, label_end(label));
    pill(o.r.r() - w, o.cy, value, level);
    set_last(o.id, o.r, mouse_in(o.r));
}
void mg_progress(const char* label, float k) {
    Row o;
    if (!label) label = "";
    bool has = label_end(label) != label;
    if (!row(label, has ? 34.f : 12.f, o)) return;
    k = clampf(k, 0, 1);
    float a = anim(o.id, 0, k, 9);
    if (has) {
        std::string p = std::to_string((int)lroundf(k * 100)) + "%";
        float w = text_w(p.c_str(), nullptr, fsz() - .5f, 0);
        text(o.r.r() - w, o.r.y + 10, fsz() - .5f, 0, T(MG_COL_TEXT), p.c_str());
        text_fit(o.r.x, o.r.y + 10, o.r.w - w - 8, fsz(), 0, T(MG_COL_TEXT_DIM), label, label_end(label));
    }
    Rect b{o.r.x, o.r.y + (has ? 24.f : 3.f), o.r.w, 6}, f{b.x, b.y, b.w * a, 6};
    rect(b, 3, mix(T(MG_COL_FIELD), T(MG_COL_TEXT), .07f));
    if (f.w > 2) { shadow(f, 3, 8, fade(T(MG_COL_ACCENT), .45f * M(MG_METRIC_GLOW))); gradient(f, 3, T(MG_COL_ACCENT), T(MG_COL_ACCENT2), false); }
    set_last(o.id, o.r, mouse_in(o.r));
}
void mg_spinner(float size) {
    if (!g || g->lay.empty()) return;
    if (size <= 0) size = 22;
    Rect r = alloc(size, size);
    float a = g->time * 5, rd = size * .5f - 2;
    g->animating = true;
    arc(r.cx(), r.cy(), rd, 2.4f, 0, 2 * PI - .001f, fade(T(MG_COL_TEXT), .1f), fade(T(MG_COL_TEXT), .1f));
    arc(r.cx(), r.cy(), rd, 2.4f, a, a + 1.7f, fade(T(MG_COL_ACCENT), .2f), T(MG_COL_ACCENT2));
}
void mg_loading(const char* title, const char* status, float k) {
    if (!g || g->lay.empty()) return;
    Rect r = g->win ? g->win->body : Rect{0, 0, g->w, g->h};
    float cx = r.cx(), cy = r.cy(), fs = fsz();
    u64 id = widget_id("##loading");
    if (k < 0) {
        g->animating = true;
        for (int i = 0; i < 12; i++) {
            float a = i / 12.f * 2 * PI, ph = fmodf(g->time * 1.1f - i / 12.f + 2, 1.f), v = powf(1 - ph, 2.2f);
            float x = cx + cosf(a) * 26, y = cy - 34 + sinf(a) * 26;
            shadow({x - 3, y - 3, 6, 6}, 3, 8, fade(T(MG_COL_ACCENT), v * M(MG_METRIC_GLOW)));
            circle(x, y, 2 + 1.6f * v, mix(fade(T(MG_COL_TEXT), .18f), T(MG_COL_ACCENT2), v));
        }
        if (title) text_center({r.x + 20, cy + 14, r.w - 40, 22}, fs + 2, 1, T(MG_COL_TEXT), title);
    } else {
        float a = anim(id, 0, clampf(k, 0, 1), 8), w = std::min(360.f, r.w - 80);
        if (title) text_center({r.x + 20, cy - 44, r.w - 40, 24}, fs + 4, 1, T(MG_COL_TEXT), title);
        Rect b{cx - w / 2, cy - 2, w, 5}, f{b.x, b.y, w * a, 5};
        rect(b, 2.5f, fade(T(MG_COL_TEXT), .12f));
        if (f.w > 2) { shadow(f, 2.5f, 12, fade(T(MG_COL_ACCENT), .7f * M(MG_METRIC_GLOW))); gradient(f, 2.5f, T(MG_COL_ACCENT), T(MG_COL_ACCENT2), false); }
        std::string p = std::to_string((int)lroundf(a * 100)) + "%";
        text_center({cx - 40, cy + 12, 80, 16}, fs - 1, 0, T(MG_COL_TEXT_DIM), p.c_str());
    }
    if (status) text_center({r.x + 20, cy + 36, r.w - 40, 18}, fs - 1, 0, T(MG_COL_TEXT_FAINT), status);
}

// ---- tree --------------------------------------------------------------------------------------------------

static bool tree_row(const char* label, const char* ic, int* sel, int value, bool branch, bool& open) {
    Row o;
    if (!label || !row(label, 27, o)) return false;
    State& s = st(o.id);
    if (!(s.set & 32)) { s.set |= 32; s.a[5] = 1; }
    Rect ar{o.r.x, o.r.y, 20, o.r.h};
    bool folded = false;
    if (branch) {
        Hit a = hit(hash(o.id, "fold"), ar, false);
        folded = a.click;
        if (a.click) s.a[5] = s.a[5] > 0 ? 0.f : 1.f;
    }
    Hit h = hit(o.id, o.r);
    if (h.click && sel) *sel = value;
    if (branch && h.click && (!sel || g->dbl)) s.a[5] = s.a[5] > 0 ? 0.f : 1.f;
    if (branch && h.focus) { if (take_key(263)) s.a[5] = 0; if (take_key(262)) s.a[5] = 1; }
    (void)folded;
    open = s.a[5] > 0;
    bool on = sel && *sel == value;
    float hv = anim(o.id, 0, h.hover ? 1.f : 0.f, 26), a = anim(o.id, 1, on ? 1.f : 0.f);
    rect(o.r, 6, mix(fade(T(MG_COL_TEXT), .055f * hv), fade(T(MG_COL_ACCENT), .22f), a));
    if (branch) icon(open ? "chevron-down" : "chevron-right", o.r.x + 11, o.cy, 12, T(MG_COL_TEXT_FAINT));
    float x = o.r.x + 22;
    if (has_icon(ic)) { icon(ic, x + 7, o.cy, 14, mix(T(MG_COL_TEXT_DIM), T(MG_COL_ACCENT2), std::max(a, branch ? .5f : 0.f))); x += 21; }
    text_fit(x, o.cy, o.r.r() - x - 6, fsz(), 0, mix(mix(T(MG_COL_TEXT_DIM), T(MG_COL_TEXT), .35f + hv * .5f), T(MG_COL_TEXT), a), label, label_end(label));
    focus_ring(h, o.r, 6);
    set_last(o.id, o.r, h.hover);
    return h.click;
}
int mg_tree_begin(const char* label, const char* ic, int* sel, int value) {
    Opening scope(Sc::Tree);
    bool open = false;
    if (!g || g->lay.empty()) return 0;
    tree_row(label, ic, sel, value, true, open);
    if (!open) return 0;
    id_push(label);
    Layout l = top();
    lay_push(Flow::V, {l.x + 14, l.y, l.w - 14, l.h}, 1);
    top().bottom = l.bottom;
    g->treeDepth++;
    return 1;
}
void mg_tree_end(void) {
    if (!close_scope(Sc::Tree)) return;
    if (!g || g->treeDepth <= 0) return;
    g->treeDepth--;
    float y = top().y;
    lay_pop();
    if (y > top().y) top().y = y;
    id_pop();
}
int mg_tree_leaf(const char* label, const char* ic, int* sel, int value) { bool o; return g && tree_row(label, ic, sel, value, false, o); }

// ---- log ---------------------------------------------------------------------------------------------------------------

void mg_log_begin(const char* label, float h) {
    Opening scope(Sc::Scroll);
    if (!g || g->lay.empty()) return;
    if (h <= 0) h = std::max(60.f, top().bottom - top().y);
    u64 id = widget_id(label);
    Rect r = alloc(0, h);
    panel(r, M(MG_METRIC_FIELD_RADIUS), fade(T(MG_COL_FIELD), .55f), T(MG_COL_BORDER));
    scroll_begin(id, r.inset(1), 9, 0, true);
}
void mg_log_line(int level, const char* time, const char* s) {
    if (!g || g->lay.empty()) return;
    Rect r = alloc(0, floorf(fsz() * 1.6f));
    const Rect& c = g->clips.back();
    if (r.b() < c.y || r.y > c.b()) return;
    float x = r.x, fs = fsz() - 1;
    if (time && *time) x += text(x, r.cy(), fs, 2, T(MG_COL_TEXT_FAINT), time) + 10;
    circle(x + 3, r.cy(), 2.5f, level_col(level));
    text_fit(x + 13, r.cy(), r.r() - x - 20, fs, 2, level == MG_ERROR ? mix(T(MG_COL_DANGER), T(MG_COL_TEXT), .3f) : level == MG_WARNING ? mix(T(MG_COL_WARNING), T(MG_COL_TEXT), .3f) : T(MG_COL_TEXT_DIM), s);
}
void mg_log_end(void) { if (!close_scope(Sc::Scroll)) return; if (g) scroll_end(); }

// ---- charts ----------------------------------------------------------------------------------------------------------------

static void curve(const Rect& r, const float* v, int n, float lo, float hi, Col c, float t) {
    if (n < 2) return;
    int m = std::min(n, std::max(2, (int)(r.w / 2)));
    float sc = g->scale;
    auto at = [&](int i) { // average the samples each point covers
        int a = (int)((int64_t)i * (n - 1) / (m - 1)), b = std::max(a + 1, (int)((int64_t)(i + 1) * (n - 1) / (m - 1)));
        float s = 0; int k = 0;
        for (int j = a; j < std::min(b, n); j++) if (std::isfinite(v[j])) { s += v[j]; k++; }
        return r.b() - clampf(((k ? s / k : lo) - lo) / (hi - lo), 0, 1) * r.h;
    };
    auto xs = [&](int i) { return floorf((r.x + r.w * i / (m - 1)) * sc + .5f) / sc; };
    float y0 = at(0);
    for (int i = 1; i < m; i++) {
        float y1 = at(i), x0 = xs(i - 1), x1 = xs(i), ty = std::min(y0, y1);
        if (Inst* q = push(K_AREA, {x0, ty - 1, x1 - x0, r.b() - ty + 1}, fade(c, .3f))) {
            q->c1 = q->c0 & 0xFFFFFFu;
            q->uv[0] = y0 * sc; q->uv[1] = y1 * sc; q->uv[2] = r.y * sc; q->uv[3] = r.b() * sc;
        }
        y0 = y1;
    }
    y0 = at(0);
    for (int i = 1; i < m; i++) { float y1 = at(i); line(xs(i - 1), y0, xs(i), y1, t, c); y0 = y1; }
}
static void chart_tip(const Rect& r, float x, float y, float v) {
    std::string s = fmt_float(fabsf(v) >= 100 ? "%.0f" : "%.2f", v);
    float w = text_w(s.c_str(), nullptr, fsz() - 1, 1) + 14;
    Rect b{clampf(x - w / 2, r.x, r.r() - w), std::max(r.y, y - 28), w, 20};
    Col bg = mix(T(MG_COL_WINDOW), T(MG_COL_FIELD), .5f);
    bg.a = 1;
    panel(b, 5, bg, fade(T(MG_COL_BORDER), 2));
    text_center(b, fsz() - 1, 1, T(MG_COL_TEXT), s.c_str());
}
static void chart_grid(const Rect& r, float lo, float hi) {
    for (int i = 0; i <= 3; i++) {
        float y = r.y + r.h * i / 3, v = lerpf(hi, lo, i / 3.f);
        rect({r.x, floorf(y), r.w, 1}, 0, fade(T(MG_COL_TEXT), .05f));
        std::string s = fmt_float(hi - lo >= 20 ? "%.0f" : hi - lo >= 2 ? "%.1f" : "%.2f", v);
        text(r.x - 8 - text_w(s.c_str(), nullptr, fsz() - 3, 0), y, fsz() - 3, 0, T(MG_COL_TEXT_FAINT), s.c_str());
    }
}
void mg_plot_line(const char* label, const float* v, int n, float lo, float hi, float h) {
    if (!g || g->lay.empty() || !v || n < 1) return;
    u64 id = widget_id(label);
    if (g->cards.size()) g->cards.back().items++;
    Rect o = alloc(0, h > 0 ? h : 130), r{o.x + 34, o.y + 8, o.w - 38, o.h - 16};
    bounds(v, n, lo, hi);
    chart_grid(r, lo, hi);
    clip_push({r.x - 2, r.y - 4, r.w + 4, r.h + 8});
    curve(r, v, n, lo, hi, T(MG_COL_ACCENT2), 1.8f);
    clip_pop();
    if (mouse_in(r) && n > 1 && g->active == 0) {
        int i = std::max(0, std::min(n - 1, (int)lroundf((g->mx - r.x) / r.w * (n - 1))));
        float x = r.x + r.w * i / (n - 1), y = r.b() - clampf((v[i] - lo) / (hi - lo), 0, 1) * r.h;
        rect({x - .5f, r.y, 1, r.h}, 0, fade(T(MG_COL_TEXT), .2f));
        circle(x, y, 4.5f, T(MG_COL_WINDOW));
        circle(x, y, 3, T(MG_COL_ACCENT2));
        chart_tip(r, x, y, v[i]);
    }
    set_last(id, o, mouse_in(o));
}
void mg_plot_bars(const char* label, const float* v, int n, float lo, float hi, float h) {
    if (!g || g->lay.empty() || !v || n < 1) return;
    u64 id = widget_id(label);
    if (g->cards.size()) g->cards.back().items++;
    Rect o = alloc(0, h > 0 ? h : 130), r{o.x + 34, o.y + 8, o.w - 38, o.h - 16};
    if (!(lo < hi)) { bounds(v, n, lo, hi); lo = std::min(0.f, lo + (hi - lo) * .097f); }
    chart_grid(r, lo, hi);
    float step = r.w / n, w = std::max(1.f, std::min(26.f, step * .62f));
    int hot = mouse_in(r) && g->active == 0 ? std::min(n - 1, (int)((g->mx - r.x) / step)) : -1;
    for (int i = 0; i < n; i++) {
        float k = clampf((v[i] - lo) / (hi - lo), 0, 1) * r.h, x = r.x + step * (i + .5f);
        Rect b{x - w / 2, r.b() - k, w, k};
        gradient(b, std::min(4.f, w * .35f), i == hot ? T(MG_COL_ACCENT2) : mix(T(MG_COL_ACCENT2), T(MG_COL_ACCENT), .3f), fade(T(MG_COL_ACCENT), i == hot ? .9f : .55f), true, C_TL | C_TR);
    }
    if (hot >= 0) chart_tip(r, r.x + step * (hot + .5f), r.b() - clampf((v[hot] - lo) / (hi - lo), 0, 1) * r.h, v[hot]);
    set_last(id, o, mouse_in(o));
}
void mg_stat(const char* label, const char* value, const char* change, int level, const float* hist, int n) {
    if (!g || g->lay.empty() || !label) return;
    u64 id = widget_id(label);
    Rect r = alloc(0, 92);
    float p = M(MG_METRIC_PADDING), fs = fsz();
    panel(r, M(MG_METRIC_CARD_RADIUS), T(MG_COL_CARD), T(MG_COL_BORDER));
    if (hist && n > 1) {
        float lo = 0, hi = 0;
        bounds(hist, n, lo, hi);
        curve({r.x + r.w * .5f, r.y + 42, r.w * .5f - p, r.h - 54}, hist, n, lo, hi, T(MG_COL_ACCENT2), 1.6f);
    }
    text_fit(r.x + p, r.y + 21, r.w - 2 * p - 60, fs - .5f, 0, T(MG_COL_TEXT_DIM), label, label_end(label));
    text_fit(r.x + p, r.y + 58, r.w * .55f, fs + 9, 1, T(MG_COL_TEXT), value);
    if (change && *change) pill(r.r() - p - pill_w(change) + 4, r.y + 21, change, level);
    set_last(id, r, mouse_in(r));
}
void mg_gauge(const char* label, const char* value, float k) {
    if (!g || g->lay.empty() || !label) return;
    u64 id = widget_id(label);
    if (g->cards.size()) g->cards.back().items++;
    Rect r = alloc(0, 124);
    float a = anim(id, 0, clampf(k, 0, 1), 8), s = PI * .75f, sweep = PI * 1.5f, cy = r.y + 60, rd = 44;
    arc(r.cx(), cy, rd, 7, s, s + sweep, fade(T(MG_COL_TEXT), .09f), fade(T(MG_COL_TEXT), .09f));
    if (a > .004f) {
        arc(r.cx(), cy, rd, 7, s, s + sweep * a, T(MG_COL_ACCENT), T(MG_COL_ACCENT2));
        float e = s + sweep * a, ex = r.cx() + cosf(e) * rd, ey = cy + sinf(e) * rd;
        shadow({ex - 5, ey - 5, 10, 10}, 5, 10, fade(T(MG_COL_ACCENT2), .7f * M(MG_METRIC_GLOW)));
    }
    text_center({r.cx() - 38, cy - 12, 76, 24}, fsz() + 5, 1, T(MG_COL_TEXT), value);
    text_center({r.x, r.b() - 21, r.w, 18}, fsz() - .5f, 0, T(MG_COL_TEXT_DIM), label, label_end(label));
    set_last(id, r, mouse_in(r));
}

// ---- custom items ----------------------------------------------------------------------------------------------------------------

int mg_item(const char* label, float w, float h, float* out) {
    if (!g || g->lay.empty()) return 0;
    u64 id = widget_id(label);
    if (h <= 0) h = std::max(20.f, top().bottom - top().y);
    Rect r = alloc(w, h);
    Hit k = hit(id, r);
    focus_ring(k, r, M(MG_METRIC_FIELD_RADIUS));
    set_last(id, r, k.hover);
    if (out) { out[0] = r.x; out[1] = r.y; out[2] = r.w; out[3] = r.h; }
    return (k.hover ? MG_ITEM_HOVERED : 0) | (k.held ? MG_ITEM_HELD : 0) | (k.click ? MG_ITEM_CLICKED : 0) | (g->last.right ? MG_ITEM_RIGHT_CLICKED : 0);
}
}
