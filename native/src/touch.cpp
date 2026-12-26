// Controls known from phones: a floating tab bar, tiles, chips, stars, rings, and a picker for icons.
#include "internal.h"

using namespace mg;

static std::string label_of(const char* s) { return s ? std::string(s, label_end(s)) : std::string(); }

extern "C" {

int mg_tab_bar(const char* label, const char* const* items, const char* const* icons, int n, int* cur) {
    if (!g || !g->win || !items || !cur || n <= 0) return 0;
    Window& w = *g->win;
    const u64 id = widget_id(label ? label : "tab bar");
    { float v = (float)*cur; if (persist(id, 'f', 1, &v, nullptr)) *cur = (int)v; }
    *cur = std::max(0, std::min(n - 1, *cur));
    const float bottom = w.footerFrame >= g->frame - 1 ? w.footerH : 0, high = 54, each = std::min(86.f, (w.body.w - 32) / n);
    const Rect r{w.body.cx() - (each * n + 8) * .5f, w.r.b() - bottom - high - 12, each * n + 8, high};
    w.bar = r; w.barFrame = g->frame;
    g->onBar = true;
    const float rd = std::min(high * .5f, size_or(MG_METRIC_BUTTON_RADIUS, high * .5f));
    shadow(r, rd, 18 * M(MG_METRIC_SHADOW), fade(T(MG_COL_SHADOW), .7f), true);
    glass(r, rd, fade(T(MG_COL_WINDOW), liquid() ? .9f : .5f));
    const float to = each * *cur, at = glide(id, 0, to, 20), moving = anim(id, 1, fabsf(at - to) > 1.5f ? 1.f : 0.f, 16);
    const Rect pill{r.x + 4 + clampf(at, -3, each * (n - 1) + 3), r.y + 4, each, high - 8};
    rect(pill, rd - 4, fade(T(MG_COL_TEXT), (light_theme() ? .08f : .16f) * (1 - moving)));
    bool ch = false;
    for (int i = 0; i < n; i++) {
        const Rect c{r.x + 4 + each * i, r.y + 4, each, high - 8};
        const u64 tid = hash(id, std::to_string(i).c_str());
        const Hit h = hit(tid, c);
        if (h.click && *cur != i) { *cur = i; ch = true; cue(MG_SOUND_TAB); }
        const float on = anim(tid, 0, *cur == i ? 1.f : 0.f), hv = anim(tid, 1, h.hover ? 1.f : 0.f), pr = glide(tid, 2, h.held ? 1.f : 0.f, 30);
        const Col k = mix(mix(T(MG_COL_TEXT_DIM), T(MG_COL_TEXT), .5f + .5f * hv), light_theme() ? T(MG_COL_ACCENT) : T(MG_COL_ACCENT2), on);
        const std::string name = label_of(items[i]);
        const char* ic = icons ? icons[i] : nullptr;
        if (has_icon(ic)) { icon(ic, c.cx(), c.y + (name.empty() ? c.h * .5f : 17), 21 - 2 * pr, k); text_center({c.x + 2, c.y + 30, c.w - 4, 12}, fsz() - 3, 1, k, name.c_str()); }
        else text_center(c, fsz(), 1, k, name.c_str());
        focus_ring(h, c, rd - 4);
    }
    if (moving > .02f) glass(pill.inset(-5 * moving), rd - 4 + 5 * moving, {1, 1, 1, .05f}, {moving, 0, 0});
    g->onBar = false;
    if (g->win) { w.pageNext += "/"; w.pageNext += label_of(items[*cur]); }
    float v = (float)*cur;
    persist(id, 'f', 1, &v, nullptr);
    g->last = {id, r, mouse_in(r), false};
    return ch;
}

int mg_tile(const char* label, const char* detail, const char* ic, int* on) {
    Row o;
    if (!label || !on) return 0;
    const bool pane = on_wallpaper();
    if (!row(label, 62, o)) return 0;
    const Radii own = take_corners();
    Shape use(own);
    float f = (float)*on;
    int ch = persist(o.id, 'f', 1, &f, nullptr);
    if (ch) *on = f != 0;
    Rect r = o.r;
    r.h = 62;
    const Hit h = hit(o.id, r);
    if (h.click) { *on = !*on; ch = 1; cue(*on ? MG_SOUND_ON : MG_SOUND_OFF); }
    const float a = anim(o.id, 0, *on ? 1.f : 0.f, 18), hv = anim(o.id, 1, h.hover ? 1.f : 0.f), pr = glide(o.id, 2, h.held ? 1.f : 0.f, 30);
    const float rd = std::min(31.f, M(MG_METRIC_CARD_RADIUS) + 4);
    const Rect b = r.inset(1.5f * pr);
    if (pane) glass(b, rd, T(MG_COL_WINDOW), {1, 1, .25f * hv + .6f * clampf(pr, 0, 1)});
    else if (liquid()) rect(b, rd, fade(T(MG_COL_TEXT), (light_theme() ? .06f : .1f) + .05f * hv));
    else panel(b, rd, mix(T(MG_COL_CARD), T(MG_COL_FIELD), .4f + .6f * hv), mix(T(MG_COL_BORDER), fade(T(MG_COL_ACCENT), .5f), a));
    const float cx = b.x + 32, cy = b.cy(), size = 19 + 1.5f * pr;
    if (a > 0) shadow({cx - size, cy - size, size * 2, size * 2}, size, 10, fade(T(MG_COL_ACCENT), .45f * a * M(MG_METRIC_GLOW)));
    circle(cx, cy, size, mix(fade(T(MG_COL_TEXT), .13f), T(MG_COL_ACCENT), a));
    icon(ic, cx, cy, 20, mix(T(MG_COL_TEXT), T(MG_COL_ON_ACCENT), a));
    const bool two = detail && *detail;
    text_fit(b.x + 61, cy - (two ? 8.f : 0.f), b.w - 72, fsz(), 1, T(MG_COL_TEXT), label, label_end(label));
    if (two) text_fit(b.x + 61, cy + 9, b.w - 72, fsz() - 1.5f, 0, T(MG_COL_TEXT_DIM), detail);
    focus_ring(h, r, rd);
    set_last(o.id, r, h.hover);
    f = (float)*on;
    persist(o.id, 'f', 1, &f, nullptr);
    return ch;
}

int mg_chips(const char* label, const char* const* items, int n, unsigned* mask) {
    if (!g || g->lay.empty() || !label || !items || !mask || n <= 0 || filtered(label)) return 0;
    n = std::min(n, 32);
    const u64 id = widget_id(label);
    float f[2] = {(float)(*mask & 0xFFFF), (float)(*mask >> 16)};
    int ch = persist(id, 'f', 2, f, nullptr);
    if (ch) *mask = (unsigned)f[0] | ((unsigned)f[1] << 16);
    const Layout& l = top();
    const float room = l.flow == Flow::Cells ? (l.w - l.gap * (l.cols - 1)) / l.cols : l.flow == Flow::H ? 1e9f : l.w, high = 28, gap = 6;
    std::vector<Rect> at((size_t)n);
    float x = 0, y = 0, wide = 0;
    for (int i = 0; i < n; i++) {
        const float w = std::min(room, text_w(items[i], label_end(items[i]), fsz() - .5f, 0) + 26 + 16 * anim(hash(id, std::to_string(i).c_str()), 0, *mask >> i & 1u ? 1.f : 0.f, 20));
        if (x > 0 && x + w > room) { x = 0; y += high + gap; }
        at[(size_t)i] = {x, y, w, high};
        x += w + gap; wide = std::max(wide, x - gap);
    }
    const Rect o = alloc(l.flow == Flow::H ? wide : 0.f, y + high);
    const float rd = std::min(high * .5f, size_or(MG_METRIC_BUTTON_RADIUS, high * .5f));
    for (int i = 0; i < n; i++) {
        Rect c = at[(size_t)i];
        c.x += o.x; c.y += o.y;
        const u64 cid = hash(id, std::to_string(i).c_str());
        const Hit h = hit(cid, c);
        if (h.click) { *mask ^= 1u << i; ch = 1; cue(*mask >> i & 1u ? MG_SOUND_ON : MG_SOUND_OFF); }
        const float a = anim(cid, 0, *mask >> i & 1u ? 1.f : 0.f, 20), hv = anim(cid, 1, h.hover ? 1.f : 0.f), pr = glide(cid, 2, h.held ? 1.f : 0.f, 34);
        rect(c.inset(pr), rd, mix(fade(T(MG_COL_TEXT), (light_theme() ? .075f : .12f) + .05f * hv), T(MG_COL_ACCENT), a));
        const Col k = mix(T(MG_COL_TEXT), T(MG_COL_ON_ACCENT), a);
        if (a > .02f) icon("check", c.x + 16, c.cy(), 11 * a, fade(k, a));
        text_fit(c.x + 13 + 16 * a, c.cy(), c.w - 24 - 16 * a, fsz() - .5f, 0, k, items[i], label_end(items[i]));
        focus_ring(h, c, rd);
    }
    f[0] = (float)(*mask & 0xFFFF); f[1] = (float)(*mask >> 16);
    persist(id, 'f', 2, f, nullptr);
    g->last = {id, o, mouse_in(o), false};
    return ch;
}

int mg_rating(const char* label, int* v, int most) {
    Row o;
    if (!label || !v || !row(label, 30, o)) return 0;
    most = most <= 0 ? 5 : std::min(most, 10);
    float f = (float)*v;
    int ch = persist(o.id, 'f', 1, &f, nullptr);
    if (ch) *v = (int)f;
    const float size = 22;
    const Rect s{o.r.r() - size * most, o.cy - 13, size * most, 26};
    const Hit h = hit(o.id, s);
    const int under = h.hover ? std::max(1, std::min(most, 1 + (int)((g->mx - s.x) / size))) : 0;
    int to = *v;
    if (h.click && under) to = *v == under ? 0 : under; // the same star again: none
    if (h.focus) to += (take_key(262) ? 1 : 0) - (take_key(263) ? 1 : 0);
    to = std::max(0, std::min(most, to));
    if (to != *v) { *v = to; ch = 1; cue(MG_SOUND_SLIDE); }
    text_fit(o.r.x, o.cy, o.r.w - s.w - 8, fsz(), 0, T(MG_COL_TEXT_DIM), label, label_end(label));
    const Col gold = T(MG_COL_WARNING);
    for (int i = 0; i < most; i++) {
        const u64 sid = hash(o.id, std::to_string(i).c_str());
        const float a = anim(sid, 0, i < *v ? 1.f : 0.f, 18), near_ = anim(sid, 1, i < under ? 1.f : 0.f, 24), pop = glide(sid, 2, i < *v ? 1.f : 0.f, 24);
        const float x = s.x + size * (i + .5f), big = 17 + 2 * near_ + 2 * (pop - a);
        icon("star", x, o.cy, big, mix(fade(T(MG_COL_TEXT), .28f), gold, std::max(a, near_ * .6f)));
        if (a > .02f) { // filled: the star again and again, smaller
            for (float k = .8f; k > .1f; k -= .22f) icon("star", x, o.cy, big * k * a, gold);
        }
    }
    focus_ring(h, s, 6);
    set_last(o.id, o.r, mouse_in(o.r));
    f = (float)*v;
    persist(o.id, 'f', 1, &f, nullptr);
    return ch;
}

void mg_rings(const char* label, const char* const* names, const float* v, int n, float high) {
    if (!g || g->lay.empty() || !v || n <= 0) return;
    n = std::min(n, 6);
    const u64 id = widget_id(label ? label : "rings");
    if (g->cards.size()) g->cards.back().items++;
    const Rect o = alloc(0, high > 0 ? high : 130);
    const float size = std::min(o.h, names ? o.w * .55f : o.w), th = std::min(size * .115f, size * .42f / n), cx = names ? o.x + size * .5f : o.cx(), cy = o.cy();
    const int slots[] = {MG_COL_DANGER, MG_COL_SUCCESS, MG_COL_ACCENT, MG_COL_WARNING, MG_COL_ACCENT2, MG_COL_TEXT};
    const float lh = std::min(38.f, o.h / n), ly = cy - lh * n * .5f, lx = o.x + size + 20;
    for (int i = 0; i < n; i++) {
        const float k = anim(hash(id, std::to_string(i).c_str()), 0, std::isfinite(v[i]) ? std::max(0.f, v[i]) : 0.f, 6), rd = size * .5f - th * .5f - 1 - i * (th + 2);
        const Col c = T(slots[i]), end = mix(c, hex(0xFFFFFFFF), .25f);
        if (rd <= th * .5f) break;
        arc(cx, cy, rd, th, 0, 2 * PI - .001f, fade(c, .2f), fade(c, .2f));
        const float turn = std::min(k, 1.f) * 2 * PI, over = k > 1 ? fmodf(k, 1.f) * 2 * PI : 0;
        if (turn > .01f) arc(cx, cy, rd, th, -PI / 2, -PI / 2 + std::min(turn, 2 * PI - .001f), c, end);
        if (over > .01f) { // past a full round: the head lies on top, with a little shadow
            shadow({cx + sinf(over) * rd - th * .4f, cy - cosf(over) * rd - th * .4f, th * .8f, th * .8f}, th * .4f, 5, {0, 0, 0, .5f});
            arc(cx, cy, rd, th, -PI / 2 + std::max(0.f, over - .8f), -PI / 2 + over, end, end);
        }
        if (names && names[i]) {
            char b[16];
            snprintf(b, sizeof b, "%.0f%%", (double)k * 100);
            const float y = ly + lh * (i + .5f);
            text_fit(lx, y - 7, o.r() - lx, fsz() - 1, 0, T(MG_COL_TEXT_DIM), names[i]);
            text_fit(lx, y + 9, o.r() - lx, fsz() + 1, 1, mix(c, T(MG_COL_TEXT), .2f), b);
        }
    }
    g->last = {id, o, mouse_in(o), false};
}

int mg_icon_picker(const char* label, char* name, int cap) {
    Row o;
    if (!label || !name || cap < 2 || !row(label, 34, o)) return 0;
    std::string v = name;
    int ch = persist(o.id, 's', 0, nullptr, &v);
    if (ch) snprintf(name, (size_t)cap, "%s", v.c_str());
    Rect f = o.r;
    f.h = 34;
    const Hit h = hit(o.id, f);
    const u64 pid = hash(o.id, "icons");
    if (h.click) { popup_open(pid, false); g->iconFind[0] = 0; g->iconFresh = true; }
    const float hv = anim(o.id, 0, h.hover ? 1.f : 0.f), a = anim(o.id, 1, popup_is_open(pid) ? 1.f : 0.f);
    field(f, hv, a);
    const float lw = std::min(text_w(label, label_end(label), fsz(), 0), f.w * .5f), nw = std::min(f.w - lw - 80, text_w(name, nullptr, fsz(), 0));
    text_fit(f.x + 11, f.cy(), f.w * .5f, fsz(), 0, T(MG_COL_TEXT_DIM), label, label_end(label));
    text_fit(f.r() - 14 - nw, f.cy(), f.w - lw - 80, fsz(), 0, T(MG_COL_TEXT), name);
    icon(name, f.r() - 30 - nw, f.cy(), 18, T(MG_COL_ACCENT2));
    focus_ring(h, f, M(MG_METRIC_FIELD_RADIUS));
    const Item keep = {o.id, f, h.hover, h.hover && g->pressed[1]};
    if (popup_begin(pid, f, std::max(f.w, 300.f), 360)) {
        mg_search("##find", g->iconFind, sizeof g->iconFind, "Search");
        if (g->iconFresh) { g->focus = g->last.id; g->focusVisible = g->iconFresh = false; } // ready to type
        std::vector<int> found;
        const int all = mg_icon_count();
        for (int i = 0; i < all; i++) if (strstr(mg_icon_name(i), g->iconFind)) found.push_back(i);
        const int cols = std::max(1, (int)(top().w / 42)), rows = ((int)found.size() + cols - 1) / cols;
        int from = 0, to = 0;
        mg_list_begin("##all", 262, std::max(1, rows), 42, &from, &to);
        const Layout l = top();
        const float cell = l.w / cols;
        std::string tip;
        for (int y = from; y < to; y++) {
            const Rect line = alloc(0, 42);
            for (int x = 0; x < cols && y * cols + x < (int)found.size(); x++) {
                const char* s = mg_icon_name(found[(size_t)(y * cols + x)]);
                const Rect c{line.x + cell * x + 2, line.y + 2, cell - 4, 38};
                const u64 cid = hash(pid, s);
                const Hit q = hit(cid, c);
                const bool on = !strcmp(s, name);
                const float qh = anim(cid, 0, q.hover ? 1.f : 0.f, 26);
                if (on) rect(c, 10, T(MG_COL_ACCENT)); else if (qh > 0) rect(c, 10, fade(T(MG_COL_TEXT), .1f * qh));
                icon(s, c.cx(), c.cy(), 20 + 2 * qh, on ? T(MG_COL_ON_ACCENT) : T(MG_COL_TEXT));
                g->last = {cid, c, q.hover, false};
                if (q.hover) mg_tooltip(s);
                if (q.click) { tip = s; }
            }
        }
        if (found.empty()) { const Rect line = alloc(0, 42); text_center(line, fsz(), 0, T(MG_COL_TEXT_FAINT), "No icon has that name"); }
        mg_list_end();
        if (!tip.empty()) { ch = tip != name; snprintf(name, (size_t)cap, "%s", tip.c_str()); mg_popup_close(); }
        popup_end();
    }
    g->last = keep;
    v = name;
    persist(o.id, 's', 0, nullptr, &v);
    return ch;
}
}
