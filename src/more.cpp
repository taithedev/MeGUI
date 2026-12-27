// More controls: for signing in, for games, for shops, and parts that tell something.
#include "qr.h"
#include <cctype>
#include <map>

using namespace mg;

namespace {

bool ready() { return g && !g->lay.empty(); }
float num(float v, float other = 0) { return std::isfinite(v) ? v : other; }
bool titled(const char* label) { return label_end(label) != label && top().flow != Flow::H; }
// A line for the label, and below it the box of the control.
bool place(const char* label, float high, Row& o, Rect& box) {
    const bool has = titled(label);
    if (!row(label, high + (has ? 20.f : 0.f), o)) return false;
    if (has) text_fit(o.r.x, o.r.y + 8, o.r.w, fsz() - .5f, 0, T(MG_COL_TEXT_DIM), label, label_end(label));
    box = {o.r.x, o.r.y + (has ? 20.f : 0.f), o.r.w, high};
    return true;
}
std::vector<std::string> cut(const char* s) { // "Title | detail | time"
    std::vector<std::string> o(1);
    for (; s && *s; s++) if (*s == '|') o.emplace_back(); else o.back() += *s;
    for (auto& p : o) { const size_t a = p.find_first_not_of(' '), b = p.find_last_not_of(' '); p = a == p.npos ? "" : p.substr(a, b - a + 1); }
    return o;
}
Col calm(float k) { return fade(T(MG_COL_TEXT), (light_theme() ? .07f : .1f) + k); } // a surface that fits on any theme
void cross(float x, float y, float s, float k, Col c) { // a plus that becomes a minus
    line(x - s, y, x + s, y, 1.8f, c);
    const float a = PI / 2 * (1 - k);
    if (k < .98f) line(x - cosf(a) * s, y - sinf(a) * s, x + cosf(a) * s, y + sinf(a) * s, 1.8f, c);
}

} // namespace

extern "C" {

int mg_segmented(const char* label, const char* const* items, int n, int* index) {
    Row o;
    Rect b;
    if (!ready() || !label || !items || n <= 0 || !index) return 0;
    n = std::min(n, 12);
    if (!place(label, 36, o, b)) return 0;
    float f = (float)*index;
    int ch = persist(o.id, 'f', 1, &f, nullptr);
    if (ch) *index = (int)f;
    const float w = (b.w - 6) / (float)n, rd = std::min(18.f, size_or(MG_METRIC_BUTTON_RADIUS, M(MG_METRIC_FIELD_RADIUS) + 2));
    const Hit h = hit(o.id, b);
    const int under = h.hover ? std::max(0, std::min(n - 1, (int)((g->mx - b.x - 3) / w))) : -1;
    int to = *index;
    if (h.click && under >= 0) to = under;
    if (h.focus) to += (take_key(262) ? 1 : 0) - (take_key(263) ? 1 : 0);
    to = std::max(-1, std::min(n - 1, to));
    if (to != *index && (to >= 0 || *index >= n)) { *index = to; ch = 1; cue(MG_SOUND_TAB); }
    rect(b, rd, calm(0));
    if (*index >= 0 && *index < n) {
        const float at = glide(o.id, 0, (float)*index, 22), press = anim(o.id, 3, h.held ? 1.f : 0.f, 30);
        const Rect k{b.x + 3 + w * at + press, b.y + 3 + press, w - 2 * press, b.h - 6 - 2 * press};
        shadow({k.x, k.y + 1, k.w, k.h}, rd - 3, 7, {0, 0, 0, .22f});
        gradient(k, std::max(0.f, rd - 3), mix(T(MG_COL_ACCENT), T(MG_COL_ACCENT2), .35f), T(MG_COL_ACCENT), true);
    }
    for (int i = 0; i < n; i++) {
        const u64 id = hash(o.id, std::to_string(i).c_str());
        const float on = anim(id, 0, i == *index ? 1.f : 0.f, 20), hv = anim(id, 1, i == under ? 1.f : 0.f, 24);
        const Rect c{b.x + 3 + w * (float)i, b.y, w, b.h};
        if (i && i != *index && i - 1 != *index) rect({c.x - .5f, b.cy() - 7, 1, 14}, 0, calm(.04f));
        const char* s = items[i] ? items[i] : "";
        const float tw = std::min(w - 10, text_w(s, label_end(s), fsz(), 0));
        text_fit(c.cx() - tw * .5f, c.cy(), w - 10, fsz(), 0, mix(mix(T(MG_COL_TEXT_DIM), T(MG_COL_TEXT), hv), T(MG_COL_ON_ACCENT), on), s, label_end(s));
    }
    focus_ring(h, b, rd);
    set_last(o.id, o.r, h.hover);
    f = (float)*index;
    persist(o.id, 'f', 1, &f, nullptr);
    return ch;
}

int mg_pin(const char* label, char* buf, int cap, int digits, unsigned flags) {
    Row o;
    Rect b;
    if (!ready() || !label || !buf || cap < 2) return 0;
    digits = std::max(1, std::min(std::min(digits <= 0 ? 6 : digits, 12), cap - 1));
    if (!place(label, 48, o, b)) return 0;
    std::string s;
    for (const char* p = buf; *p && (int)s.size() < digits; p++) if (isdigit((u8)*p)) s += *p; // never saved: it is a secret, and works once
    const std::string before = s;
    const bool pair = digits >= 6 && digits % 2 == 0; // 123 - 456
    const float gap = 7, mid = pair ? 12.f : 0.f, w = std::min(76.f, (b.w - gap * (float)(digits - 1) - mid) / (float)digits);
    const Rect all{b.x, b.y, w * (float)digits + gap * (float)(digits - 1) + mid, b.h};
    const Hit h = hit(o.id, all);
    if (h.hover) g->cursor = 1;
    const bool on = g->focus == o.id && !disabled();
    if (on) {
        g->edit.id = o.id; g->edit.eatsTab = false;
        if (!(flags & MG_TEXT_READ_ONLY)) {
            while (take_key(259)) if (!s.empty()) s.pop_back();
            if (take_key('V', 2) || take_key('V', 8)) { std::string c; for (const char* p = clipboard_get(); p && *p; p++) if (isdigit((u8)*p)) c += *p; if (!c.empty()) s = c.substr(0, (size_t)digits); }
            for (char c : g->chars) if (isdigit((u8)c) && (int)s.size() < digits) s += c;
            g->chars.clear();
        }
    } else if (g->edit.id == o.id) g->edit.id = 0;
    const int ch = s != before;
    if (ch) { snprintf(buf, (size_t)cap, "%s", s.c_str()); cue(MG_SOUND_TYPE); }
    const float rd = std::min(12.f, M(MG_METRIC_FIELD_RADIUS) + 2);
    for (int i = 0; i < digits; i++) {
        const Rect c{b.x + (w + gap) * (float)i + (pair && i >= digits / 2 ? mid : 0.f), b.y, w, b.h};
        const u64 id = hash(o.id, std::to_string(i).c_str());
        const bool filled = i < (int)s.size(), here = on && i == std::min((int)s.size(), digits - 1);
        const float a = anim(id, 0, here ? 1.f : 0.f, 24), k = glide(id, 1, filled ? 1.f : 0.f, 30);
        field(c, h.hover ? .6f : 0.f, 0);
        if (filled) border(c, rd, 1, fade(T(MG_COL_ACCENT), .45f));
        if (a > .01f) { shadow(c, rd, 9, fade(T(MG_COL_ACCENT), .3f * a)); border(c, rd, 1.6f, fade(T(MG_COL_ACCENT), a)); }
        if (filled) {
            if (flags & MG_TEXT_PASSWORD) circle(c.cx(), c.cy(), 5 * std::max(0.f, k), T(MG_COL_TEXT));
            else { const char d[2] = {s[(size_t)i], 0}; text_center({c.x, c.y + 6 * (1 - k), c.w, c.h}, fsz() + 7, 1, fade(T(MG_COL_TEXT), clampf(k, 0, 1)), d); }
        } else if (here) {
            g->animating = true;
            if (fmodf(g->time, 1.1f) < .6f || !g->animOn) rect({c.cx() - .75f, c.cy() - 10, 1.5f, 20}, .75f, T(MG_COL_ACCENT2));
        }
        if (pair && i == digits / 2 - 1) rect({c.r() + (gap + mid) * .5f - 5, c.cy() - 1, 10, 2}, 1, T(MG_COL_TEXT_FAINT));
    }
    set_last(o.id, all, h.hover);
    return ch;
}

int mg_password_strength(const char* s) {
    if (!s || !*s) return 0;
    int kinds[4] = {}, n = 0, same = 0, steps = 0;
    std::string low;
    for (const char* p = s; *p; p++) {
        const u8 c = (u8)*p;
        if ((c & 0xC0) == 0x80) continue;
        n++;
        kinds[islower(c) ? 0 : isupper(c) ? 1 : isdigit(c) ? 2 : 3] = 1;
        if (p != s) { same += c == (u8)p[-1]; steps += c == (u8)p[-1] + 1 || c == (u8)p[-1] - 1; }
        low += (char)tolower(c);
    }
    float bits = (float)(n - same - steps * 3 / 4) * log2f((float)(kinds[0] * 26 + kinds[1] * 26 + kinds[2] * 10 + kinds[3] * 33));
    for (const char* bad : {"password", "passwort", "qwert", "asdf", "letmein", "iloveyou", "admin", "welcome", "dragon", "monkey", "1234", "abc123"}) if (low.find(bad) != low.npos) bits -= 4.f * (float)strlen(bad);
    return bits < 28 ? 1 : bits < 48 ? 2 : bits < 70 ? 3 : 4;
}

int mg_password(const char* label, char* buf, int cap, const char* hint) {
    Row o;
    Rect b;
    if (!ready() || !label || !buf || cap < 2 || !place(label, 54, o, b)) return 0;
    const Rect f{b.x, b.y, b.w, 34}, eye{f.r() - 34, f.y, 34, 34};
    State& s = st(hash(o.id, "shown")); // a[0]: it can be read
    const float a = anim(o.id, 0, g->focus == o.id ? 1.f : 0.f), hv = anim(o.id, 1, mouse_in(f) ? 1.f : 0.f);
    field(f, hv, a);
    const int ch = edit_line(o.id, {f.x + 11, f.y + 2, f.w - 48, f.h - 4}, buf, cap, hint, s.a[0] > .5f ? 0u : (unsigned)MG_TEXT_PASSWORD, false, nullptr);
    const Hit h = hit(hash(o.id, "eye"), eye);
    if (h.click) s.a[0] = s.a[0] > .5f ? 0.f : 1.f;
    icon(s.a[0] > .5f ? "eye-off" : "eye", eye.cx() - 2, eye.cy(), 15, h.hover ? T(MG_COL_TEXT) : T(MG_COL_TEXT_DIM));
    focus_ring(h, eye.inset(4), 6);
    static const char* const SAYS[] = {"", "Easy to guess", "Could be better", "Good", "Very good"};
    const int slots[] = {MG_COL_TEXT_FAINT, MG_COL_DANGER, MG_COL_WARNING, MG_COL_SUCCESS, MG_COL_SUCCESS};
    const int strong = mg_password_strength(buf);
    const float words = 104, w = (b.w - words - 12) / 4;
    for (int i = 0; i < 4; i++) {
        const Rect p{b.x + (w + 4) * (float)i, f.b() + 9, std::max(2.f, w), 4};
        rect(p, 2, calm(0));
        const float k = anim(hash(o.id, std::to_string(i).c_str()), 0, i < strong ? 1.f : 0.f, 12);
        if (k > .01f) rect({p.x, p.y, p.w * k, p.h}, 2, T(slots[strong ? strong : 1]));
    }
    const float tw = text_w(SAYS[strong], nullptr, fsz() - 2, 0);
    text(b.r() - tw, f.b() + 11, fsz() - 2, 0, T(slots[strong]), SAYS[strong]);
    set_last(o.id, f, mouse_in(f));
    return ch;
}

int mg_clock(const char* label, int* hour, int* minute) {
    Row o;
    if (!ready() || !label || !hour || !minute || !row(label, 34, o)) return 0;
    float f[2] = {(float)*hour, (float)*minute};
    int ch = persist(o.id, 'f', 2, f, nullptr);
    int hh = std::max(0, std::min(23, (int)f[0])), mm = std::max(0, std::min(59, (int)f[1]));
    Rect r = o.r;
    r.h = 34;
    const u64 pid = hash(o.id, "clock");
    const Hit h = hit(o.id, r);
    if (h.click) popup_open(pid, false);
    if (h.focus) { const int d = (take_key(265) ? 1 : 0) - (take_key(264) ? 1 : 0); if (d) { const int all = (hh * 60 + mm + d + 1440) % 1440; hh = all / 60; mm = all % 60; ch = 1; cue(MG_SOUND_SLIDE); } }
    const float a = anim(o.id, 0, popup_is_open(pid) ? 1.f : 0.f), hv = anim(o.id, 1, h.hover ? 1.f : 0.f);
    field(r, hv, a);
    text_fit(r.x + 11, r.cy(), r.w * .6f, fsz(), 0, T(MG_COL_TEXT_DIM), label, label_end(label));
    char t[16];
    snprintf(t, sizeof t, "%02d:%02d", hh, mm);
    text(label_end(label) != label ? r.r() - 34 - text_w(t, nullptr, fsz(), 0) : r.x + 11, r.cy(), fsz(), 0, T(MG_COL_TEXT), t);
    icon("clock", r.r() - 18, r.cy(), 14, mix(T(MG_COL_TEXT_FAINT), T(MG_COL_TEXT), std::max(a, hv)));
    focus_ring(h, r, M(MG_METRIC_FIELD_RADIUS));
    set_last(o.id, r, h.hover);
    const Item keep = g->last;
    if (popup_begin(pid, {r.r() - 268, r.y, 268, r.h}, 268, 380)) {
        text_center(alloc(0, 40), fsz() + 12, 1, T(MG_COL_TEXT), t);
        for (int part = 0; part < 2; part++) {
            const Rect hd = alloc(0, 18);
            text(hd.x + 4, hd.cy(), fsz() - 2, 0, T(MG_COL_TEXT_FAINT), part ? "Minute" : "Hour");
            const int rows = part ? 2 : 4;
            const Rect grid = alloc(0, 30.f * (float)rows);
            const float cw = grid.w / 6;
            for (int i = 0; i < rows * 6; i++) {
                const int v = part ? i * 5 : i;
                const Rect c{grid.x + cw * (float)(i % 6) + 2, grid.y + 30.f * (float)(i / 6) + 1, cw - 4, 28};
                snprintf(t, sizeof t, "%02d", v);
                const Hit k = hit(hash(pid, (std::string(part ? "m" : "h") + t).c_str()), c);
                const bool on = v == (part ? mm : hh);
                if (on) gradient(c, 7, T(MG_COL_ACCENT2), T(MG_COL_ACCENT), true); else if (k.hover) rect(c, 7, calm(0));
                text_center(c, fsz() - .5f, on, on ? T(MG_COL_ON_ACCENT) : T(MG_COL_TEXT), t);
                focus_ring(k, c, 7);
                if (k.click) { ch = ch || !on; if (part) { mm = v; mg_popup_close(); } else hh = v; }
            }
        }
        popup_end();
    }
    g->last = keep;
    f[0] = (float)hh; f[1] = (float)mm;
    persist(o.id, 'f', 2, f, nullptr);
    if (ch) { *hour = hh; *minute = mm; }
    return ch;
}

int mg_joystick(const char* label, float* x, float* y, float size) {
    if (!ready() || !label || !x || !y || filtered(label)) return 0;
    const bool has = label_end(label) != label;
    size = clampf(num(size) > 0 ? size : 130, 40, 600);
    const u64 id = widget_id(label);
    const Rect o = alloc(top().flow == Flow::H ? size : 0.f, size + (has ? 20.f : 0.f));
    const float s = std::min(size, o.w), cx = o.cx(), cy = o.y + size * .5f, big = s * .5f, small = s * .19f, way = big - small - 3;
    const Rect all{cx - big, cy - big, s, s};
    const Hit h = hit(id, all);
    float nx = 0, ny = 0;
    if (h.held && way > 0) {
        nx = (g->mx - cx) / way; ny = (cy - g->my) / way;
        const float d = sqrtf(nx * nx + ny * ny);
        if (d > 1) { nx /= d; ny /= d; }
    } else if (h.focus) { nx = (take_key(262) ? 1.f : 0.f) - (take_key(263) ? 1.f : 0.f); ny = (take_key(265) ? 1.f : 0.f) - (take_key(264) ? 1.f : 0.f); }
    if (disabled()) { nx = num(*x); ny = num(*y); }
    const int ch = nx != *x || ny != *y;
    *x = nx; *y = ny;
    const float on = anim(id, 3, h.held ? 1.f : 0.f, 18), hv = anim(id, 4, h.hover ? 1.f : 0.f);
    float px = nx, py = ny;
    if (!h.held) { px = glide(id, 0, nx, 30); py = glide(id, 1, ny, 30); } else { State& t = st(id); t.a[0] = nx; t.a[1] = ny; t.set |= 3; t.v[0] = t.v[1] = 0; }
    circle(cx, cy, big, calm(.02f * hv));
    arc(cx, cy, big - 1, 1.5f, 0, 2 * PI - .001f, mix(T(MG_COL_BORDER), T(MG_COL_ACCENT), on * .7f), mix(T(MG_COL_BORDER), T(MG_COL_ACCENT2), on * .7f));
    for (int i = 0; i < 4; i++) { // the four ways
        const float a = (float)i * PI / 2, lit = clampf(px * cosf(a) - py * sinf(a), 0, 1);
        const char* const ways[] = {"chevron-right", "chevron-down", "chevron-left", "chevron-up"};
        icon(ways[i], cx + cosf(a) * (big - 11), cy + sinf(a) * (big - 11), std::max(8.f, s * .1f), mix(T(MG_COL_TEXT_FAINT), T(MG_COL_ACCENT2), clampf(i % 2 ? sinf(a) * -py : lit, 0, 1)));
    }
    const float kx = cx + px * way, ky = cy - py * way;
    shadow({kx - small, ky - small + 3, small * 2, small * 2}, small, 12, {0, 0, 0, .35f});
    if (on > 0) shadow({kx - small, ky - small, small * 2, small * 2}, small, 14, fade(T(MG_COL_ACCENT), .6f * on * M(MG_METRIC_GLOW)));
    gradient({kx - small, ky - small, small * 2, small * 2}, small, T(MG_COL_ACCENT2), T(MG_COL_ACCENT), true);
    circle(kx, ky, small * .55f, fade({1, 1, 1, 1}, .16f));
    if (has) { const Rect t{o.x, o.b() - 18, o.w, 18}; const float w = std::min(t.w, text_w(label, label_end(label), fsz() - .5f, 0)); text_fit(t.cx() - w * .5f, t.cy(), t.w, fsz() - .5f, 0, T(MG_COL_TEXT_DIM), label, label_end(label)); }
    focus_ring(h, all, big);
    set_last(id, o, h.hover);
    return ch;
}

int mg_hold(const char* label, const char* ic, float seconds, int style) {
    if (!ready() || !label || filtered(label)) return 0;
    seconds = clampf(num(seconds) > 0 ? seconds : 1, .1f, 60);
    const u64 id = widget_id(label);
    const bool pic = ic && *ic;
    const float high = M(MG_METRIC_ROW_HEIGHT) + 6, tw = text_w(label, label_end(label), fsz(), 1);
    const Rect b = alloc(top().flow == Flow::H ? tw + (pic ? 56.f : 34.f) : 0.f, high);
    const Hit h = hit(id, b);
    State& s = st(hash(id, "held")); // a[0]: how far it is, a[1]: it is done and waits until it is let go
    const float step = std::min(g->dt, .1f) / seconds;
    int done = 0;
    if (h.held && h.hover) { if (s.a[1] < .5f) s.a[0] += step; }
    else { s.a[1] = 0; if (h.focus && h.click) s.a[0] += .4f; else s.a[0] -= std::min(step * 2.5f, g->dt * .8f); } // with the keyboard: three times, one after the other
    if (s.a[0] >= 1) { done = 1; s.a[0] = 0; s.a[1] = 1; cue(MG_SOUND_SUCCESS); }
    s.a[0] = clampf(s.a[0], 0, 1);
    if (s.a[0] > 0) g->animating = true;
    const float k = s.a[0], hv = anim(id, 0, h.hover ? 1.f : 0.f), ok = anim(id, 1, s.a[1], 14), rd = std::min(high * .5f, button_radius());
    const Col c = T(style == 1 ? MG_COL_ACCENT : MG_COL_DANGER);
    const float shake = k > .6f ? sinf(g->time * 60) * (k - .6f) * 2.2f : 0;
    const Rect r{b.x + shake, b.y, b.w, b.h};
    rect(r, rd, fade(c, .16f + .07f * hv));
    clip_push({r.x, r.y - 20, r.w * std::max(k, ok), r.h + 40});
    if (k > 0) shadow(r, rd, 12, fade(c, .5f * k * M(MG_METRIC_GLOW)));
    rect(r, rd, c);
    clip_pop();
    border(r, rd, 1, fade(c, .55f));
    const float x = r.cx() - (std::min(tw, r.w - 20) + (pic ? 22 : 0)) * .5f;
    const Col t = mix(mix(c, T(MG_COL_TEXT), .55f), {1, 1, 1, 1}, clampf(k * 2, 0, 1));
    if (pic) icon(ok > .5f ? "check" : ic, x + 7, r.cy(), 15, t);
    text_fit(x + (pic ? 22.f : 0.f), r.cy(), r.w - 20 - (pic ? 22.f : 0.f), fsz(), 1, t, label, label_end(label));
    focus_ring(h, b, rd);
    set_last(id, b, h.hover);
    return done;
}

void mg_bubble(const char* s, const char* name, const char* time, int mine) {
    if (!ready() || !s) return;
    const std::string id = std::string(s).substr(0, 40);
    if (filtered(id.c_str())) return;
    const bool named = name && *name && !mine, timed = time && *time;
    const float room = top().flow == Flow::H ? 240.f : top().w, left = mine || !name || !*name ? 0.f : 40.f, most = std::max(40.f, std::min(room * .8f, 460.f) - left - 26), line = fsz() + 5;
    const auto lines = wrap(s, most, fsz(), 0);
    float wide = 12;
    for (auto& l : lines) wide = std::max(wide, text_w(l.first, l.second, fsz(), 0));
    if (timed) wide = std::max(wide, text_w(time, nullptr, fsz() - 3, 0));
    const float high = (float)lines.size() * line + 16 + (timed ? 13.f : 0.f), over = named ? 17.f : 0.f;
    const Rect o = alloc(top().flow == Flow::H ? room : 0.f, high + over);
    const Rect b{mine ? o.r() - wide - 26 : o.x + left, o.y + over, wide + 26, high};
    const float rd = std::min(17.f, high * .5f);
    if (named) { text_fit(b.x + 4, o.y + 7, most, fsz() - 2, 1, T(MG_COL_TEXT_DIM), name); face(name, o.x + 15, o.b() - 15, 30, 0); }
    if (mine) { gradient(b, rd, mix(T(MG_COL_ACCENT), T(MG_COL_ACCENT2), .3f), T(MG_COL_ACCENT), true, C_TL | C_TR | C_BL); gradient({b.r() - rd, b.b() - rd, rd, rd}, 5, T(MG_COL_ACCENT), T(MG_COL_ACCENT), true, C_BR); }
    else { rect(b, rd, calm(.02f), C_TL | C_TR | C_BR); }
    const Col c = mine ? T(MG_COL_ON_ACCENT) : T(MG_COL_TEXT);
    for (size_t i = 0; i < lines.size(); i++) text(b.x + 13, b.y + 8 + line * ((float)i + .5f), fsz(), 0, c, lines[i].first, lines[i].second);
    if (timed) text(b.r() - 13 - text_w(time, nullptr, fsz() - 3, 0), b.b() - 11, fsz() - 3, 0, fade(c, .65f), time);
    set_last(hash_id(id.c_str()), b, mouse_in(b));
}

void mg_countdown(const char* label, float seconds) {
    Row o;
    Rect b;
    if (!ready() || !label || !place(label, 66, o, b)) return;
    const int all = (int)ceilf(clampf(num(seconds), 0, 8.6e6f)), v[4] = {all / 86400, all / 3600 % 24, all / 60 % 60, all % 60};
    static const char* const names[] = {"Days", "Hours", "Minutes", "Seconds"};
    const int from = v[0] ? 0 : 1, n = 4 - from;
    const float gap = 8, w = std::min(180.f, (b.w - gap * (float)(n - 1)) / (float)n);
    for (int i = 0; i < n; i++) {
        const Rect c{b.x + (w + gap) * (float)i, b.y, w, b.h};
        panel(c, std::min(12.f, M(MG_METRIC_CARD_RADIUS)), mix(T(MG_COL_CARD), T(MG_COL_FIELD), .6f), T(MG_COL_BORDER));
        State& s = st(hash(o.id, names[i + from])); // a[0]: what is on show, a[1]: what was before, a[2]: how far the change is, a[3]: not new
        const float now = (float)v[i + from];
        if (s.a[3] < .5f) { s.a[0] = s.a[1] = now; s.a[2] = 1; s.a[3] = 1; }
        if (s.a[0] != now) { s.a[1] = s.a[0]; s.a[0] = now; s.a[2] = 0; }
        if (!g->animOn) s.a[2] = 1;
        if (s.a[2] < 1) { s.a[2] = std::min(1.f, s.a[2] + g->dt * 4); g->animating = true; }
        const float k = 1 - (1 - s.a[2]) * (1 - s.a[2]) * (1 - s.a[2]), size = std::min(fsz() + 12, w * .44f);
        char t[8];
        const Rect d{c.x, c.y + 5, c.w, 38};
        clip_push(d);
        if (k < 1) { snprintf(t, sizeof t, "%02d", (int)s.a[1]); text_center({d.x, d.y - 30 * k, d.w, d.h}, size, 1, fade(T(MG_COL_TEXT), 1 - k), t); }
        snprintf(t, sizeof t, "%02d", v[i + from]);
        text_center({d.x, d.y + 30 * (1 - k), d.w, d.h}, size, 1, fade(all ? T(MG_COL_TEXT) : T(MG_COL_DANGER), k), t);
        clip_pop();
        text_center({c.x, c.b() - 22, c.w, 14}, fsz() - 3, 0, T(MG_COL_TEXT_FAINT), names[i + from]);
    }
    set_last(o.id, o.r, mouse_in(o.r));
}

void mg_ticker(const char* id, const char* s, float speed) {
    if (!ready() || !id || !s || filtered(id)) return;
    const u64 key = widget_id(id);
    const Rect r = alloc(top().flow == Flow::H ? 240.f : 0.f, 30);
    speed = clampf(num(speed), -2000, 2000);
    const float w = std::max(1.f, text_w(s, nullptr, fsz(), 0)), all = w + 46;
    State& t = st(key); // a[0]: how far it has run
    if (g->animOn && speed != 0 && !mouse_in(r)) { t.a[0] = fmodf(t.a[0] + speed * std::min(g->dt, .1f), all); g->animating = true; } // it waits for people who read
    rect(r, std::min(15.f, M(MG_METRIC_FIELD_RADIUS) + 2), calm(0));
    clip_push(r.inset(1));
    int n = 0;
    for (float x = r.x + 12 - (t.a[0] < 0 ? t.a[0] + all : t.a[0]); x < r.r() && n < 200; x += all, n++) {
        if (x + all < r.x) continue;
        text(x, r.cy(), fsz(), 0, T(MG_COL_TEXT), s);
        circle(x + w + 23, r.cy(), 2.2f, T(MG_COL_ACCENT));
    }
    clip_pop();
    set_last(key, r, mouse_in(r));
}

void mg_activity(const char* id, const char* const* items, int n, int current) {
    if (!ready() || !id || !items || n <= 0 || filtered(id)) return;
    n = std::min(n, 200);
    const u64 key = widget_id(id);
    std::vector<std::vector<std::string>> all;
    float high = 0;
    for (int i = 0; i < n; i++) { all.push_back(cut(items[i])); high += all.back().size() > 1 && !all.back()[1].empty() ? 48.f : 34.f; }
    const Rect r = alloc(top().flow == Flow::H ? 260.f : 0.f, high);
    float y = r.y;
    for (int i = 0; i < n; i++) {
        const auto& p = all[(size_t)i];
        const bool two = p.size() > 1 && !p[1].empty(), done = current >= 0 && i < current, now = i == current;
        const float h = two ? 48.f : 34.f, x = r.x + 11, cy = y + 13;
        if (i + 1 < n) rect({x - 1, cy + 11, 2, h - 22}, 1, done ? T(MG_COL_ACCENT) : calm(.03f));
        if (done) { circle(x, cy, 8, T(MG_COL_ACCENT)); icon("check", x, cy, 10, T(MG_COL_ON_ACCENT)); }
        else {
            if (now) { const float beat = g->animOn ? .5f + .5f * sinf(g->time * 3) : .5f; circle(x, cy, 8 + 2 * beat, fade(T(MG_COL_ACCENT), .25f)); g->animating = true; }
            circle(x, cy, now ? 6.f : 5.f, now || current < 0 ? T(MG_COL_ACCENT) : calm(.12f));
            circle(x, cy, 2.4f, now || current < 0 ? T(MG_COL_ON_ACCENT) : T(MG_COL_CARD));
        }
        float tw = 0;
        if (p.size() > 2) { tw = std::min(r.w * .4f, text_w(p[2].c_str(), nullptr, fsz() - 2, 0)); text_fit(r.r() - tw, cy, tw + 1, fsz() - 2, 0, T(MG_COL_TEXT_DIM), p[2].c_str()); }
        text_fit(r.x + 30, cy, r.w - 38 - tw, fsz(), 1, current >= 0 && i > current ? T(MG_COL_TEXT_DIM) : T(MG_COL_TEXT), p[0].c_str());
        if (two) text_fit(r.x + 30, cy + 17, r.w - 34, fsz() - 1.5f, 0, T(MG_COL_TEXT_DIM), p[1].c_str());
        y += h;
    }
    set_last(key, r, mouse_in(r));
}

int mg_price(const char* label, const char* price, const char* per, const char* badge, const char* const* items, int n, const char* button) {
    if (!ready() || !label || filtered(label)) return 0;
    n = items ? std::max(0, std::min(n, 40)) : 0;
    const bool top_ = badge && *badge, press = button && *button;
    const u64 id = widget_id(label);
    const Rect r = alloc(top().flow == Flow::H ? 230.f : 0.f, 88 + 24.f * (float)n + (press ? 54.f : 12.f));
    const float rd = M(MG_METRIC_CARD_RADIUS), hv = anim(id, 0, mouse_in(r) ? 1.f : 0.f);
    if (top_) shadow(r, rd, 16 + 6 * hv, fade(T(MG_COL_ACCENT), (.22f + .12f * hv) * std::max(.4f, M(MG_METRIC_GLOW))));
    panel(r, rd, top_ ? mix(T(MG_COL_CARD), fade(T(MG_COL_ACCENT), 1), .1f) : T(MG_COL_CARD), top_ ? T(MG_COL_ACCENT) : mix(T(MG_COL_BORDER), T(MG_COL_TEXT_FAINT), hv * .6f));
    const float x = r.x + 16, w = r.w - 32;
    float bw = 0;
    if (top_) { bw = std::min(w * .55f, text_w(badge, nullptr, fsz() - 2.5f, 1)); const Rect p{r.r() - 14 - bw - 16, r.y + 13, bw + 16, 20}; gradient(p, 10, T(MG_COL_ACCENT2), T(MG_COL_ACCENT), false); text_fit(p.x + 8, p.cy(), bw + 1, fsz() - 2.5f, 1, T(MG_COL_ON_ACCENT), badge); bw += 24; }
    text_fit(x, r.y + 23, w - bw, fsz() + .5f, 1, T(MG_COL_TEXT_DIM), label, label_end(label));
    const float pw = text_fit(x, r.y + 56, w * .8f, fsz() + 14, 1, T(MG_COL_TEXT), price ? price : "");
    if (per && *per) text_fit(x + pw + 6, r.y + 62, w - pw - 6, fsz() - 1, 0, T(MG_COL_TEXT_FAINT), per);
    for (int i = 0; i < n; i++) {
        const char* s = items[i] ? items[i] : "";
        const bool no = *s == '-'; // "- not in this one"
        if (no) for (s++; *s == ' '; s++) {}
        const float cy = r.y + 92 + 24.f * (float)i;
        circle(x + 8, cy, 8, no ? calm(0) : fade(T(MG_COL_ACCENT), .2f));
        icon(no ? "minus" : "check", x + 8, cy, 10, no ? T(MG_COL_TEXT_FAINT) : T(MG_COL_ACCENT2));
        text_fit(x + 24, cy, w - 24, fsz() - .5f, 0, no ? T(MG_COL_TEXT_FAINT) : T(MG_COL_TEXT), s);
    }
    int click = 0;
    if (press) {
        id_push(std::to_string(id).c_str());
        lay_push(Flow::V, {x, r.b() - 48, w, 36}, 0);
        click = mg_button_ex(button, nullptr, top_ ? MG_BUTTON_ACCENT : 0);
        lay_pop();
        id_pop();
    }
    set_last(id, r, mouse_in(r));
    return click;
}

void mg_qr(const char* label, const char* s, float size) {
    if (!ready() || !label || filtered(label)) return;
    static std::map<std::string, Qr> made; // the last few
    const u64 id = widget_id(label);
    const bool has = label_end(label) != label;
    size = clampf(num(size) > 0 ? size : 150, 40, 2000);
    const Rect o = alloc(top().flow == Flow::H ? size : 0.f, size + (has ? 22.f : 0.f));
    const float k = g->scale > 0 ? g->scale : 1;
    const std::string t = s ? s : "";
    auto it = made.find(t);
    if (it == made.end()) { if (made.size() > 32) made.clear(); it = made.emplace(t, qr_make(t)).first; }
    const Qr& q = it->second;
    const float room = std::min(size, o.w);
    const Rect b{o.cx() - room * .5f, o.y, room, room};
    rect(b, std::min(12.f, M(MG_METRIC_CARD_RADIUS)), {1, 1, 1, 1}); // always dark on white: phones cannot read it the other way round
    if (!q.n) { const Col c{.35f, .35f, .4f, 1}; icon("qrcode", b.cx(), b.cy() - 8, room * .3f, c); text_center({b.x, b.b() - 34, b.w, 20}, fsz() - 2, 0, c, t.empty() ? "No text yet" : "Too much text"); }
    else {
        const float cell = std::max(1.f, floorf(room * k / (float)(q.n + 6))) / k, x0 = roundf((b.cx() - cell * (float)q.n * .5f) * k) / k, y0 = roundf((b.cy() - cell * (float)q.n * .5f) * k) / k; // whole pixels, so there are no lines between them
        const Col ink{.05f, .05f, .08f, 1};
        for (int y = 0; y < q.n; y++) for (int x = 0; x < q.n;) {
            int e = x;
            while (e < q.n && q.at(e, y)) e++;
            if (e > x) rect({x0 + cell * (float)x, y0 + cell * (float)y, cell * (float)(e - x), cell}, 0, ink);
            x = e + 1;
        }
    }
    if (has) { const float w = std::min(o.w, text_w(label, label_end(label), fsz() - .5f, 0)); text_fit(o.cx() - w * .5f, o.b() - 8, o.w, fsz() - .5f, 0, T(MG_COL_TEXT_DIM), label, label_end(label)); }
    set_last(id, o, mouse_in(o));
}

void mg_health(const char* label, const char* ic, float v, float most, int style) {
    Row o;
    if (!ready() || !label) return;
    const bool pic = ic && *ic, has = label_end(label) != label;
    if (!row(label, has ? 38.f : 20.f, o)) return;
    most = num(most) > 0 ? most : 100;
    v = clampf(num(v), 0, most);
    const float k = v / most, x = o.r.x + (pic ? 28.f : 0.f), w = o.r.w - (pic ? 28.f : 0.f);
    const float now = anim(o.id, 0, k, 22), late = k > st(o.id).a[1] ? anim(o.id, 1, k, 22) : anim(o.id, 1, k, 3); // what was lost goes a moment later
    const Col c = style == 1 ? T(MG_COL_ACCENT) : style == 2 ? T(MG_COL_ACCENT2) : k > .5f ? mix(T(MG_COL_WARNING), T(MG_COL_SUCCESS), clampf(k * 2.5f - 1.25f, 0, 1)) : mix(T(MG_COL_DANGER), T(MG_COL_WARNING), clampf(k * 4 - 1, 0, 1));
    const bool low = k > 0 && k <= .25f && (style == 0 || style == 3);
    const float beat = low && g->animOn ? .5f + .5f * sinf(g->time * 7) : 0;
    if (low) g->animating = true;
    if (has) {
        char t[48];
        snprintf(t, sizeof t, "%.0f / %.0f", (double)v, (double)most);
        const float tw = text_w(t, nullptr, fsz() - 1.5f, 1);
        text(o.r.r() - tw, o.r.y + 9, fsz() - 1.5f, 1, T(MG_COL_TEXT), t);
        text_fit(x, o.r.y + 9, w - tw - 8, fsz() - .5f, 0, T(MG_COL_TEXT_DIM), label, label_end(label));
    }
    const Rect b{x, o.r.y + (has ? 21.f : 3.f), w, 14};
    const float rd = style == 3 ? 3.f : 7.f;
    const int parts = style != 3 ? 1 : most <= 12 && most >= 2 && most == floorf(most) ? (int)most : 10; // 3 of 5 lives: five pieces
    const float gap = 3, pw = (b.w - gap * (float)(parts - 1)) / (float)parts;
    if (now > .01f) shadow({b.x, b.y, b.w * now, b.h}, rd, 9, fade(c, (.3f + .3f * beat) * M(MG_METRIC_GLOW)));
    for (int i = 0; i < parts; i++) {
        const Rect p{b.x + (pw + gap) * (float)i, b.y, pw, b.h};
        const float a = clampf(now * (float)parts - (float)i, 0, 1), l = clampf(late * (float)parts - (float)i, 0, 1);
        rect(p, rd, calm(.02f));
        if (l > a) { clip_push({p.x, p.y, p.w * l, p.h}); rect(p, rd, mix(fade(T(MG_COL_DANGER), .8f), {1, 1, 1, .9f}, .35f)); clip_pop(); }
        if (a > .001f) { clip_push({p.x, p.y, p.w * a, p.h}); gradient(p, rd, mix(c, {1, 1, 1, 1}, .22f + .25f * beat), c, true); clip_pop(); }
    }
    if (pic) icon(ic, o.r.x + 11, b.cy() - (has ? 6.f : 0.f), 19 + 2.5f * beat, c);
    set_last(o.id, o.r, mouse_in(o.r));
}

int mg_slots(const char* label, const char* const* icons, const int* counts, int n, int columns, int* chosen) {
    if (!ready() || !label || !icons || n <= 0 || filtered(label)) return 0;
    n = std::min(n, 400);
    columns = columns <= 0 ? 6 : std::min(columns, 40);
    const u64 id = widget_id(label);
    const bool has = titled(label);
    const float room = top().flow == Flow::H ? 48.f * (float)columns : top().flow == Flow::Cells ? (top().w - top().gap * (float)(top().cols - 1)) / (float)top().cols : top().w, gap = 6;
    const float size = std::max(8.f, std::min(64.f, (room - gap * (float)(columns - 1)) / (float)columns)), rd = std::min(size * .22f, M(MG_METRIC_CARD_RADIUS));
    const int rows = (n + columns - 1) / columns;
    const Rect o = alloc(top().flow == Flow::H ? room : 0.f, (size + gap) * (float)rows - gap + (has ? 20.f : 0.f));
    if (has) text_fit(o.x, o.y + 8, o.w, fsz() - .5f, 0, T(MG_COL_TEXT_DIM), label, label_end(label));
    int ch = 0;
    for (int i = 0; i < n; i++) {
        const Rect c{o.x + (size + gap) * (float)(i % columns), o.y + (has ? 20.f : 0.f) + (size + gap) * (float)(i / columns), size, size};
        const u64 cid = hash(id, std::to_string(i).c_str());
        const Hit h = hit(cid, c);
        if (h.click && chosen) { *chosen = *chosen == i ? -1 : i; ch = 1; }
        const bool full = icons[i] && *icons[i];
        const float on = anim(cid, 0, chosen && *chosen == i ? 1.f : 0.f, 20), hv = anim(cid, 1, h.hover ? 1.f : 0.f, 22), pr = glide(cid, 2, h.held ? 1.f : 0.f, 34);
        if (on > .01f) shadow(c, rd, 9, fade(T(MG_COL_ACCENT), .5f * on * std::max(.3f, M(MG_METRIC_GLOW))));
        panel(c, rd, mix(mix(T(MG_COL_FIELD), T(MG_COL_CARD), .3f), fade(T(MG_COL_ACCENT), .3f), std::max(on, hv * .35f)), mix(T(MG_COL_BORDER), T(MG_COL_ACCENT), on));
        if (full) {
            icon(icons[i], c.cx(), c.cy() - (counts && counts[i] > 1 ? size * .05f : 0), size * (.46f + .05f * hv - .04f * pr), mix(T(MG_COL_TEXT), T(MG_COL_ACCENT2), on));
            if (counts && counts[i] > 1) { const std::string t = counts[i] > 999 ? std::to_string(counts[i] / 1000) + "k" : std::to_string(counts[i]); const float fs = std::max(8.f, std::min(fsz() - 2.5f, size * .26f)); text(c.r() - 5 - text_w(t.c_str(), nullptr, fs, 1), c.b() - fs * .75f, fs, 1, T(MG_COL_TEXT), t.c_str()); }
        }
        focus_ring(h, c, rd);
    }
    set_last(id, o, mouse_in(o));
    return ch;
}

void mg_radar(const char* label, const char* const* names, const float* v, int n, float most, float high) {
    if (!ready() || !label || !v || n < 3 || filtered(label)) return;
    n = std::min(n, 24);
    const u64 id = widget_id(label);
    const Rect o = alloc(top().flow == Flow::H ? 240.f : 0.f, clampf(num(high) > 0 ? high : 200, 40, 4000));
    if (!(num(most) > 0)) { most = 0; for (int i = 0; i < n; i++) most = std::max(most, num(v[i])); if (most <= 0) most = 1; }
    const float cx = o.cx(), cy = o.cy(), rad = std::max(4.f, std::min(o.h * .5f - (names ? 22.f : 4.f), o.w * .5f - (names ? 56.f : 4.f)));
    auto dir = [&](int i) { return -PI / 2 + 2 * PI * (float)i / (float)n; };
    for (int ring = 1; ring <= 4; ring++) for (int i = 0; i < n; i++) {
        const float a = dir(i), b = dir(i + 1), q = rad * (float)ring / 4;
        line(cx + cosf(a) * q, cy + sinf(a) * q, cx + cosf(b) * q, cy + sinf(b) * q, 1, calm(ring == 4 ? .08f : 0));
    }
    std::vector<float> px((size_t)n), py((size_t)n);
    for (int i = 0; i < n; i++) {
        const float a = dir(i), k = anim(hash(id, std::to_string(i).c_str()), 0, clampf(num(v[i]) / most, 0, 1), 8);
        line(cx, cy, cx + cosf(a) * rad, cy + sinf(a) * rad, 1, calm(0));
        px[(size_t)i] = cx + cosf(a) * rad * k; py[(size_t)i] = cy + sinf(a) * rad * k;
    }
    const float step = 1 / std::max(.5f, g->scale), y0 = floorf(std::max(cy - rad, g->clips.back().y) / step) * step, y1 = std::min(cy + rad, g->clips.back().b()); // filled line by line, where one can see it
    const int rows = y1 > y0 ? (int)std::min((y1 - y0) / step + 1, 20000.f) : 0;
    for (int row = 0; row < rows; row++) {
        const float y = y0 + (float)row * step;
        float lo = 1e9f, hi = -1e9f;
        for (int i = 0; i < n; i++) {
            const size_t a = (size_t)i, b = (size_t)((i + 1) % n);
            const float m = y + step * .5f;
            if ((py[a] <= m) == (py[b] <= m)) continue;
            const float x = px[a] + (px[b] - px[a]) * (m - py[a]) / (py[b] - py[a]);
            lo = std::min(lo, x); hi = std::max(hi, x);
        }
        if (hi > lo) rect({lo, y, hi - lo, step}, 0, fade(T(MG_COL_ACCENT), .26f));
    }
    for (int i = 0; i < n; i++) { const size_t a = (size_t)i, b = (size_t)((i + 1) % n); line(px[a], py[a], px[b], py[b], 2, T(MG_COL_ACCENT)); }
    for (int i = 0; i < n; i++) {
        const size_t a = (size_t)i;
        const Rect dot{px[a] - 8, py[a] - 8, 16, 16};
        const float hv = anim(hash(id, ("dot" + std::to_string(i)).c_str()), 0, mouse_in(dot) ? 1.f : 0.f, 24);
        circle(px[a], py[a], 3.4f + 1.6f * hv, T(MG_COL_ACCENT2));
        if (!names || !names[i]) continue;
        const float d = dir(i), x = cx + cosf(d) * (rad + 9), y = cy + sinf(d) * (rad + 11);
        const std::string t = hv > .5f ? fmt_float("%.0f", num(v[i])) : names[i];
        const float w = std::min(text_w(t.c_str(), nullptr, fsz() - 2, 0), std::max(20.f, rad + 40));
        text_fit(fabsf(cosf(d)) < .2f ? x - w * .5f : cosf(d) < 0 ? x - w : x, y, w + 1, fsz() - 2, 0, T(MG_COL_TEXT_DIM), t.c_str());
    }
    set_last(id, o, mouse_in(o));
}

int mg_faq(const char* label, const char* const* questions, const char* const* answers, int n, int* open) {
    if (!ready() || !label || !questions || !answers || n <= 0 || !open || filtered(label)) return 0;
    n = std::min(n, 100);
    const u64 id = widget_id(label);
    const float w = top().flow == Flow::H ? 280.f : top().flow == Flow::Cells ? (top().w - top().gap * (float)(top().cols - 1)) / (float)top().cols : top().w, line = fsz() + 5, head = 42;
    struct One { std::vector<std::pair<const char*, const char*>> lines; float k = 0, high = 0; };
    std::vector<One> all((size_t)n);
    float high = 0;
    for (int i = 0; i < n; i++) {
        One& q = all[(size_t)i];
        q.lines = wrap(answers[i] ? answers[i] : "", std::max(20.f, w - 32), fsz() - .5f, 0);
        q.k = anim(hash(id, std::to_string(i).c_str()), 0, *open == i ? 1.f : 0.f, 14);
        q.high = head + q.k * ((float)q.lines.size() * line + 14);
        high += q.high + (i ? 6.f : 0.f);
    }
    const Rect o = alloc(top().flow == Flow::H ? w : 0.f, high);
    const float rd = std::min(12.f, M(MG_METRIC_FIELD_RADIUS) + 3);
    float y = o.y;
    int ch = 0;
    for (int i = 0; i < n; i++) {
        One& q = all[(size_t)i];
        const Rect r{o.x, y, o.w, q.high}, top_{o.x, y, o.w, head};
        const u64 qid = hash(id, ("q" + std::to_string(i)).c_str());
        const Hit h = hit(qid, top_);
        if (h.click) { *open = *open == i ? -1 : i; ch = 1; cue(*open == i ? MG_SOUND_OPEN : MG_SOUND_CLOSE); }
        const float hv = anim(qid, 1, h.hover ? 1.f : 0.f);
        panel(r, rd, mix(T(MG_COL_CARD), T(MG_COL_ACCENT), .04f * std::max(hv, q.k)), T(MG_COL_BORDER));
        if (q.k > .01f) rect({r.x, r.y + 9, 3, (r.h - 18)}, 1.5f, fade(T(MG_COL_ACCENT), q.k));
        text_fit(r.x + 16, top_.cy(), r.w - 52, fsz(), 1, T(MG_COL_TEXT), questions[i] ? questions[i] : "");
        const float px = r.r() - 20, size = 5.5f;
        const Col c = mix(T(MG_COL_TEXT_DIM), T(MG_COL_ACCENT2), q.k);
        cross(px, top_.cy(), size, q.k, c);
        if (q.k > .02f) { clip_push(r); for (size_t l = 0; l < q.lines.size(); l++) text(r.x + 16, r.y + head + line * ((float)l + .5f) - 2, fsz() - .5f, 0, fade(T(MG_COL_TEXT_DIM), q.k), q.lines[l].first, q.lines[l].second); clip_pop(); }
        focus_ring(h, top_, rd);
        y += q.high + 6;
    }
    set_last(id, o, mouse_in(o));
    return ch;
}

int mg_equalizer(const char* label, float* v, const char* const* names, int n, float lo, float hi, float high) {
    if (!ready() || !label || !v || n <= 0 || filtered(label)) return 0;
    n = std::min(n, 64);
    if (!(num(hi) > num(lo))) { lo = -12; hi = 12; }
    const u64 id = widget_id(label);
    const Rect o = alloc(top().flow == Flow::H ? 34.f * (float)n : 0.f, clampf(num(high) > 0 ? high : 150, 60, 2000));
    const float under = names ? 18.f : 4.f, w = o.w / (float)n, way = std::max(1.f, o.h - under - 16);
    auto y_of = [&](float x) { return o.y + 8 + way * (1 - (clampf(num(x), lo, hi) - lo) / (hi - lo)); };
    const float zero = y_of(clampf(0, lo, hi));
    line(o.x, zero, o.r(), zero, 1, calm(.02f));
    int ch = 0;
    std::vector<float> at((size_t)n);
    for (int i = 0; i < n; i++) {
        const Rect c{o.x + w * (float)i, o.y, w, o.h - under};
        const u64 cid = hash(id, std::to_string(i).c_str());
        const Hit h = hit(cid, c);
        float to = num(v[i]);
        if (h.held) to = g->dbl && g->pressed[0] ? clampf(0, lo, hi) : lo + (hi - lo) * clampf(1 - (g->my - o.y - 8) / way, 0, 1);
        if (h.hover && fabsf(to) < (hi - lo) * .02f && lo < 0 && hi > 0) to = 0; // it likes to stay in the middle
        if (h.focus) to = clampf(to + ((take_key(265) ? 1.f : 0.f) - (take_key(264) ? 1.f : 0.f)) * (hi - lo) / 24, lo, hi);
        if (to != v[i] && !disabled()) { if (h.held || h.focus || h.hover || !std::isfinite(v[i])) { v[i] = to; ch = 1; cue(MG_SOUND_SLIDE); } }
        const float y = at[(size_t)i] = o.y + 8 + anim(cid, 0, y_of(v[i]) - o.y - 8, h.held ? 60.f : 18.f), hv = anim(cid, 1, h.hover || h.held ? 1.f : 0.f), x = c.cx();
        rect({x - 2, o.y + 8, 4, way}, 2, calm(0));
        const Rect f{x - 2, std::min(y, zero), 4, fabsf(y - zero)};
        if (f.h > .5f) gradient(f, 2, T(MG_COL_ACCENT2), T(MG_COL_ACCENT), true);
        if (hv > .01f) shadow({x - 7, y - 7, 14, 14}, 7, 10, fade(T(MG_COL_ACCENT), .6f * hv));
        circle(x, y, 6.5f + 1.5f * hv, T(MG_COL_ACCENT));
        circle(x, y, 3 + .5f * hv, {1, 1, 1, .95f});
        if (names && names[i]) { const std::string t = hv > .5f ? fmt_float(hi - lo > 2 ? "%.0f" : "%.2f", v[i]) : names[i]; const float tw = std::min(w, text_w(t.c_str(), nullptr, fsz() - 3, 0)); text_fit(x - tw * .5f, o.b() - 8, w + 1, fsz() - 3, 0, hv > .5f ? T(MG_COL_TEXT) : T(MG_COL_TEXT_FAINT), t.c_str()); }
        focus_ring(h, c.inset(2), 6);
    }
    for (int i = 0; i + 1 < n; i++) line(o.x + w * ((float)i + .5f), at[(size_t)i], o.x + w * ((float)i + 1.5f), at[(size_t)i + 1], 1.5f, fade(T(MG_COL_ACCENT2), .35f));
    set_last(id, o, mouse_in(o));
    return ch;
}

void mg_levels(const char* label, const float* levels, int n, float high, int style) {
    if (!ready() || !label || filtered(label)) return;
    n = std::max(3, std::min(n <= 0 ? 32 : n, 256));
    const u64 id = widget_id(label);
    const Rect o = alloc(top().flow == Flow::H ? 220.f : 0.f, clampf(num(high) > 0 ? high : 80, 16, 2000));
    std::vector<float> now((size_t)n);
    if (levels) for (int i = 0; i < n; i++) now[(size_t)i] = clampf(num(levels[i]), 0, 1);
    else {
        mg_sound_spectrum(now.data(), n);
        if (*std::max_element(now.begin(), now.end()) < .01f) { // nothing plays: it breathes
            const float t = g->animOn ? g->time : 1;
            for (int i = 0; i < n; i++) { const float x = (float)i / (float)n; now[(size_t)i] = .16f + .13f * sinf(x * 9 + t * 1.7f) * sinf(x * 4 - t * 1.1f); }
        }
        g->animating = true;
    }
    const float w = o.w / (float)n, gap = std::min(3.f, w * .3f), em = g->emit;
    float lx = 0, ly = 0;
    for (int i = 0; i < n; i++) {
        const u64 k = hash(id, std::to_string(i).c_str());
        const float v = clampf(anim(k, 0, now[(size_t)i], now[(size_t)i] > st(k).a[0] ? 45.f : 9.f), 0, 1), x = o.x + w * (float)i;
        const Col c = mix(T(MG_COL_ACCENT), T(MG_COL_ACCENT2), (float)i / (float)(n - 1));
        g->emit = v * .8f;
        if (style == 1) { const float h = std::max(w - gap, v * o.h); rect({x + gap * .5f, o.cy() - h * .5f, w - gap, h}, (w - gap) * .5f, c); }
        else if (style == 2) { const float px = x + w * .5f, py = o.b() - 3 - v * (o.h - 6); if (i) line(lx, ly, px, py, 2.4f, c); lx = px; ly = py; }
        else if (style == 3) { const float d = std::max(2.f, w - gap), s = d + 2; const int all = std::max(1, (int)(o.h / s)), lit = (int)ceilf(v * (float)all); for (int q = 0; q < all; q++) { if (q >= lit) g->emit = 0; rect({x + gap * .5f, o.b() - s * (float)(q + 1) + 2, d, d}, d * .3f, q < lit ? c : calm(-.03f)); } }
        else { const float h = std::max((w - gap) * .5f, v * o.h); gradient({x + gap * .5f, o.b() - h, w - gap, h}, std::min(4.f, (w - gap) * .5f), mix(c, {1, 1, 1, 1}, .25f * v), fade(c, .45f + .55f * v), true); }
    }
    g->emit = em;
    set_last(id, o, mouse_in(o));
}

}
