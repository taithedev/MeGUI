// Smaller parts of pages: messages, people, steps, paths, page numbers, key caps, placeholders, empty pages, folds, and the gallery of backgrounds.
#include "internal.h"
#include "backgrounds.h"

using namespace mg;

namespace {

std::string shown(const char* s) { return s ? std::string(s, label_end(s)) : std::string(); }
const char* level_icon(int level) { return level == MG_SUCCESS ? "check-circle" : level == MG_WARNING ? "warning" : level == MG_ERROR ? "x-circle" : "info"; }

std::string initials(const std::string& name) { // of the first and the last word
    std::string o;
    size_t from = name.find_last_of(' ');
    for (size_t p : {(size_t)0, from == name.npos ? name.size() : from + 1}) {
        while (p < name.size() && name[p] == ' ') p++;
        if (p >= name.size()) continue;
        size_t e = p + 1;
        while (e < name.size() && ((unsigned char)name[e] & 0xC0) == 0x80) e++;
        std::string c = name.substr(p, e - p);
        if (c.size() == 1) c[0] = (char)toupper((unsigned char)c[0]);
        if (o.empty() || p) o += c;
    }
    return o;
}
Col color_of(const std::string& name) { // always the same for the same name
    static const u32 c[] = {0x3B82F6FF, 0xE5484DFF, 0x12A594FF, 0x8E4EC6FF, 0xF76B15FF, 0x30A46CFF, 0xD6409FFF, 0x5B5BD6FF, 0xBD8B00FF, 0x0090C8FF};
    return hex(c[hash(7, name.c_str()) % (sizeof c / sizeof *c)]);
}
} // namespace

void mg::face(const std::string& name, float cx, float cy, float size, int state, const Col* own) {
    const Col c = own ? *own : color_of(name);
    const Rect r{cx - size * .5f, cy - size * .5f, size, size};
    gradient(r, size * .5f, mix(c, {1, 1, 1, 1}, .18f), c, true);
    const std::string s = initials(name);
    if (s.empty()) icon("user", cx, cy, size * .55f, {1, 1, 1, 1});
    else text_center(r, size * .38f, 1, {1, 1, 1, 1}, s.c_str());
    if (state <= 0) return;
    const float d = std::max(4.f, size * .15f), x = cx + size * .35f, y = cy + size * .35f;
    circle(x, y, d + 2, T(MG_COL_CARD));
    circle(x, y, d, state == 1 ? T(MG_COL_SUCCESS) : state == 2 ? T(MG_COL_WARNING) : T(MG_COL_DANGER));
}
namespace {

// A moving picture of a background, wherever it comes from.
void picture(const char* name, const Rect& r, float rd) {
    rect(r, rd, mix(T(MG_COL_BACKGROUND), T(MG_COL_BACKGROUND2), .15f));
    if (!strcmp(name, "none")) icon("x", r.cx(), r.cy(), 18, T(MG_COL_TEXT_FAINT));
    else effect(name, r, rd, 1);
}

} // namespace

extern "C" {

int mg_alert(const char* title, const char* s, int level, int* open) {
    if (!g || g->lay.empty() || !title || (open && !*open)) return 0;
    if (g->cards.size()) g->cards.back().items++;
    const Layout& l = top();
    const std::string head = shown(title);
    const float room = (l.flow == Flow::Cells ? (l.w - l.gap * (float)(l.cols - 1)) / (float)l.cols : l.flow == Flow::H ? 300.f : l.w), tw = std::max(20.f, room - 50 - (open ? 28.f : 0.f)), step = fsz() * 1.4f;
    const auto lines = s && *s ? wrap(s, tw, fsz(), 0) : std::vector<std::pair<const char*, const char*>>();
    const u64 id = widget_id(title);
    const Rect r = alloc(l.flow == Flow::H ? room : 0.f, 22 + (head.empty() ? 0.f : step) + step * (float)lines.size());
    const Col c = level_col(level);
    const float rd = std::min(M(MG_METRIC_FIELD_RADIUS) + 2, r.h * .5f);
    panel(r, rd, fade(c, light_theme() ? .13f : .12f), fade(c, .35f));
    icon(level_icon(level), r.x + 22, r.y + 11 + step * .5f, 18, c);
    float y = r.y + 11 + step * .5f;
    if (!head.empty()) { text_fit(r.x + 40, y, tw, fsz(), 1, T(MG_COL_TEXT), head.c_str()); y += step; }
    for (auto& q : lines) { text(r.x + 40, y, fsz(), 0, head.empty() ? T(MG_COL_TEXT) : T(MG_COL_TEXT_DIM), q.first, q.second); y += step; }
    int closed = 0;
    if (open) {
        const Rect x{r.r() - 32, r.y + 7, 24, 24};
        const Hit h = hit(hash(id, "close"), x);
        if (h.hover) rect(x, 6, fade(T(MG_COL_TEXT), .1f));
        icon("x", x.cx(), x.cy(), 13, h.hover ? T(MG_COL_TEXT) : T(MG_COL_TEXT_DIM));
        focus_ring(h, x, 6);
        if (h.click) { *open = 0; closed = 1; cue(MG_SOUND_CLOSE); }
    }
    g->last = {id, r, mouse_in(r), false};
    g->last.radius = rd;
    return closed;
}

int mg_avatar(const char* name, float size, int state) {
    if (!g || g->lay.empty() || !name) return 0;
    size = size > 0 ? std::min(size, 512.f) : 36;
    const u64 id = widget_id(name);
    const Rect r = alloc(size, size), f{r.x, r.y, size, size};
    const Hit h = hit(id, f, false);
    face(shown(name), f.cx(), f.cy(), size, state);
    g->last = {id, f, h.hover, h.hover && g->pressed[1]};
    g->last.radius = size * .5f;
    return h.click;
}
int mg_avatars(const char* label, const char* const* names, int n, float size, int most) {
    if (!g || g->lay.empty() || !names || n <= 0) return -1;
    size = size > 0 ? std::min(size, 256.f) : 32;
    most = most > 0 ? std::min(most, n) : n;
    const u64 id = widget_id(label ? label : "avatars");
    const float step = size * .82f, wide = step * (float)(most - 1 + (most < n ? 1 : 0)) + size;
    const Rect o = alloc(top().flow == Flow::H ? wide : 0.f, size);
    int over = -1, clicked = -1;
    for (int k = 0; k < most; k++) if (Rect{o.x + step * (float)k, o.y, k == most - 1 ? size : step, size}.has(g->mx, g->my)) over = k;
    for (int k = 0; k < most; k++) {
        const u64 fid = hash(id, std::to_string(k).c_str());
        const Hit h = hit(fid, {o.x + step * (float)k, o.y, k == most - 1 ? size : step, size}, false);
        if (h.click) clicked = k;
        const float up = 3 * anim(fid, 0, h.hover ? 1.f : 0.f), x = o.x + step * (float)k + size * .5f, y = o.y + size * .5f - up;
        circle(x, y, size * .5f + 2, T(MG_COL_CARD));
        face(names[k] ? names[k] : "", x, y, size, 0);
    }
    if (most < n) {
        const float x = o.x + step * (float)most + size * .5f;
        circle(x, o.cy(), size * .5f + 2, T(MG_COL_CARD));
        circle(x, o.cy(), size * .5f, T(MG_COL_FIELD));
        text_center({x - size * .5f, o.y, size, size}, size * .34f, 1, T(MG_COL_TEXT_DIM), ("+" + std::to_string(n - most)).c_str());
    }
    g->last = {id, o, over >= 0 && mouse_in(o), false};
    if (over >= 0 && names[over]) { g->last.r = {o.x + step * (float)over, o.y, size, size}; mg_tooltip(names[over]); }
    return clicked;
}
void mg_person(const char* name, const char* detail, int state) {
    Row o;
    if (!name || !row(name, 44, o)) return;
    const bool two = detail && *detail;
    face(shown(name), o.r.x + 19, o.cy, 38, state);
    text_fit(o.r.x + 50, o.cy - (two ? 8.f : 0.f), o.r.w - 50, fsz(), 1, T(MG_COL_TEXT), name, label_end(name));
    if (two) text_fit(o.r.x + 50, o.cy + 9, o.r.w - 50, fsz() - 1.5f, 0, T(MG_COL_TEXT_DIM), detail);
    set_last(o.id, o.r, mouse_in(o.r));
}

int mg_steps(const char* label, const char* const* items, int n, int* cur) {
    if (!g || g->lay.empty() || !items || !cur || n <= 0 || filtered(label ? label : "")) return 0;
    n = std::min(n, 32);
    const u64 id = widget_id(label ? label : "steps");
    float f = (float)*cur;
    int ch = persist(id, 'f', 1, &f, nullptr);
    *cur = std::max(0, std::min(n, ch ? (int)f : *cur));
    if (g->cards.size()) g->cards.back().items++;
    const Rect o = alloc(top().flow == Flow::H ? 90.f * (float)n : 0.f, 54);
    const float each = o.w / (float)n, y = o.y + 15, R = 13;
    const float at = glide(id, 0, (float)*cur, 14);
    for (int k = 0; k + 1 < n; k++) { // the way between them fills up
        const Rect w{o.x + each * ((float)k + .5f) + R + 5, y - 1, std::max(0.f, each - 2 * R - 10), 2};
        rect(w, 1, fade(T(MG_COL_TEXT), .14f));
        const float k0 = clampf(at - (float)k, 0, 1);
        if (k0 > 0) rect({w.x, w.y, w.w * k0, 2}, 1, T(MG_COL_ACCENT));
    }
    for (int k = 0; k < n; k++) {
        const float cx = o.x + each * ((float)k + .5f);
        const u64 sid = hash(id, std::to_string(k).c_str());
        const Rect area{o.x + each * (float)k, o.y, each, o.h};
        const Hit h = hit(sid, area);
        if (h.click && *cur != k) { *cur = k; ch = 1; cue(MG_SOUND_TAB); }
        const float done = anim(sid, 0, k < *cur ? 1.f : 0.f, 16), now = anim(sid, 1, k == *cur ? 1.f : 0.f, 16), hv = anim(sid, 2, h.hover ? 1.f : 0.f);
        if (now > 0) circle(cx, y, R + 4 * now, fade(T(MG_COL_ACCENT), .22f * now));
        circle(cx, y, R, mix(mix(T(MG_COL_FIELD), T(MG_COL_TEXT), .06f + .08f * hv), T(MG_COL_ACCENT), std::max(done, now)));
        if (done > .5f) icon("check", cx, y, 15 * done, T(MG_COL_ON_ACCENT));
        else text_center({cx - R, y - R, 2 * R, 2 * R}, fsz() - 1, 1, mix(T(MG_COL_TEXT_DIM), T(MG_COL_ON_ACCENT), now), std::to_string(k + 1).c_str());
        const std::string s = shown(items[k]);
        const float w = std::min(each - 6, text_w(s.c_str(), nullptr, fsz() - 1, k == *cur));
        text_fit(cx - w * .5f, o.y + 43, each - 6, fsz() - 1, k == *cur, mix(T(MG_COL_TEXT_DIM), T(MG_COL_TEXT), std::max(now, .4f * hv)), s.c_str());
        focus_ring(h, {cx - R - 3, y - R - 3, 2 * R + 6, 2 * R + 6}, R + 3);
    }
    f = (float)*cur;
    persist(id, 'f', 1, &f, nullptr);
    g->last = {id, o, mouse_in(o), false};
    return ch;
}

int mg_breadcrumbs(const char* label, const char* const* items, int n) {
    if (!g || g->lay.empty() || !items || n <= 0) return -1;
    n = std::min(n, 64);
    const u64 id = widget_id(label ? label : "path");
    std::vector<std::string> s;
    std::vector<float> w;
    float all = 0;
    for (int k = 0; k < n; k++) { s.push_back(shown(items[k])); w.push_back(text_w(s.back().c_str(), nullptr, fsz(), k == n - 1) + 12); all += w.back() + (k ? 16.f : 0.f); }
    const Rect o = alloc(top().flow == Flow::H ? all : 0.f, 28);
    int from = 1, clicked = -1; // when it is too long the ones after the first become ...
    while (from < n - 1 && all > o.w) { all -= w[(size_t)from] + 16; if (from == 1) all += 40; from++; }
    float x = o.x;
    for (int k = 0; k < n; k++) {
        if (k >= 1 && k < from) { if (k == 1) { icon("chevron-right", x + 8, o.cy(), 12, T(MG_COL_TEXT_FAINT)); x += 16; text(x + 6, o.cy(), fsz(), 0, T(MG_COL_TEXT_FAINT), "..."); x += 24; } continue; }
        if (k) { icon("chevron-right", x + 8, o.cy(), 12, T(MG_COL_TEXT_FAINT)); x += 16; }
        const float room = std::min(w[(size_t)k], std::max(16.f, o.r() - x));
        const Rect r{x, o.y + 2, room, 24};
        const bool last = k == n - 1;
        Hit h;
        if (!last) { h = hit(hash(id, std::to_string(k).c_str()), r); if (h.click) { clicked = k; cue(MG_SOUND_CLICK); } if (h.hover) rect(r, 6, fade(T(MG_COL_TEXT), .08f)); focus_ring(h, r, 6); }
        text_fit(x + 6, o.cy(), room - 8, fsz(), last, last || h.hover ? T(MG_COL_TEXT) : T(MG_COL_TEXT_DIM), s[(size_t)k].c_str());
        x += room;
    }
    g->last = {id, o, mouse_in(o), false};
    return clicked;
}

int mg_pages(const char* label, int* page, int count) {
    if (!g || g->lay.empty() || !page) return 0;
    count = std::max(1, std::min(count, 1000000));
    const u64 id = widget_id(label ? label : "pages");
    float f = (float)*page;
    int ch = persist(id, 'f', 1, &f, nullptr);
    *page = std::max(1, std::min(count, ch ? (int)f : *page));
    const float c = 30, gap = 4;
    const Rect o = alloc(top().flow == Flow::H ? 9 * (c + gap) : 0.f, c);
    const int fit = std::max(1, std::min(count, (int)((o.w + gap) / (c + gap)) - 2)); // how many numbers there is room for
    std::vector<int> show; // 0 = ...
    if (count <= fit) for (int k = 1; k <= count; k++) show.push_back(k);
    else if (fit < 5) { const int a = std::max(1, std::min(count - fit + 1, *page - fit / 2)); for (int k = 0; k < fit; k++) show.push_back(a + k); }
    else {
        const int mid = fit - 4, a = std::max(3, std::min(count - 1 - mid, *page - mid / 2)); // 1 ... middle ... last
        show.push_back(1); show.push_back(a > 3 ? 0 : 2);
        for (int k = 0; k < mid; k++) show.push_back(a + k);
        show.push_back(a + mid < count - 1 ? 0 : count - 1); show.push_back(count);
    }
    float x = o.x;
    const int before = *page;
    auto cell = [&](const std::string& key, int to, const char* ic, const std::string& s, bool on, bool off) {
        const Rect r{x, o.y, c, c};
        const u64 cid = hash(id, key.c_str());
        Hit h;
        if (!off) h = hit(cid, r);
        const float a = anim(cid, 0, on ? 1.f : 0.f, 18), hv = anim(cid, 1, h.hover ? 1.f : 0.f);
        const float rd = std::min(c * .5f, button_radius());
        rect(r, rd, mix(fade(T(MG_COL_TEXT), .1f * hv), T(MG_COL_ACCENT), a));
        const Col k = fade(mix(mix(T(MG_COL_TEXT_DIM), T(MG_COL_TEXT), hv), T(MG_COL_ON_ACCENT), a), off && *ic ? .35f : 1.f);
        if (*ic) icon(ic, r.cx(), r.cy(), 15, k);
        else text_center(r, s.size() > 3 ? fsz() - 3 : fsz(), on, k, s.c_str());
        focus_ring(h, r, rd);
        if (h.click) *page = to;
        x += c + gap;
    };
    cell("<", before - 1, "chevron-left", "", false, before <= 1);
    for (size_t k = 0; k < show.size(); k++) cell(show[k] ? std::to_string(show[k]) : "gap" + std::to_string(k), show[k], "", show[k] ? std::to_string(show[k]) : "...", show[k] == before, !show[k]);
    cell(">", before + 1, "chevron-right", "", false, before >= count);
    if (*page != before) { ch = 1; cue(MG_SOUND_TAB); }
    f = (float)*page;
    persist(id, 'f', 1, &f, nullptr);
    g->last = {id, o, mouse_in(o), false};
    return ch;
}

void mg_key_caps(const char* keys, const char* label) {
    if (!g || g->lay.empty() || !keys) return;
    std::vector<std::string> k(1);
    for (const char* p = keys; *p; p++) if (*p == '+' && !k.back().empty() && p[1]) k.emplace_back(); else k.back() += *p;
    const float fs = fsz() - 1.5f;
    float w = 0;
    for (auto& s : k) w += std::max(24.f, text_w(s.c_str(), nullptr, fs, 1) + 14) + 5;
    w -= 5;
    const std::string s = shown(label);
    const u64 id = widget_id(label && *label ? label : keys);
    const Rect o = alloc(top().flow == Flow::H ? w + (s.empty() ? 0.f : text_w(s.c_str(), nullptr, fsz(), 0) + 12) : 0.f, 28);
    float x = s.empty() ? o.x : std::max(o.x, o.r() - w);
    if (!s.empty()) text_fit(o.x, o.cy(), o.w - w - 10, fsz(), 0, T(MG_COL_TEXT_DIM), s.c_str());
    for (auto& q : k) {
        const Rect r{x, o.cy() - 12, std::max(24.f, text_w(q.c_str(), nullptr, fs, 1) + 14), 22};
        rect({r.x, r.y + 2, r.w, r.h}, 6, mix(T(MG_COL_FIELD), {0, 0, 0, 1}, light_theme() ? .2f : .5f)); // its side
        panel(r, 6, mix(T(MG_COL_FIELD), T(MG_COL_TEXT), .05f), fade(T(MG_COL_TEXT), .16f));
        text_center(r, fs, 1, T(MG_COL_TEXT), q.c_str());
        x += r.w + 5;
    }
    g->last = {id, o, mouse_in(o), false};
}

void mg_skeleton(int kind, float width, float height) {
    if (!g || g->lay.empty()) return;
    height = height > 0 ? height : kind == MG_SKELETON_TEXT ? 60.f : 80.f;
    const Rect r = alloc(width, height);
    const Col base = fade(T(MG_COL_TEXT), light_theme() ? .1f : .09f), lit = fade(T(MG_COL_TEXT), light_theme() ? .17f : .19f);
    const float t = g->animOn ? fmodf(g->time * .75f, 1.6f) - .3f : -1, wide = std::max(60.f, r.w * .45f), mid = r.x + t * r.w;
    if (g->animOn) g->effects = true; // keeps moving in a program that saves power
    auto bar = [&](const Rect& b, float rd) { // a light runs over all of them together
        if (b.w <= 0 || b.h <= 0) return;
        rect(b, rd, base);
        if (!g->animOn) return;
        clip_push(intersect(b, {mid - wide * .5f, b.y, wide, b.h}));
        const Rect a{mid - wide * .5f, b.y, wide * .5f, b.h}, z{mid, b.y, wide * .5f, b.h};
        const Col none = fade(lit, 0);
        gradient(intersect(a, b).w > 0 ? a : Rect{b.x, b.y, 0, 0}, 0, none, lit, false);
        gradient(intersect(z, b).w > 0 ? z : Rect{b.x, b.y, 0, 0}, 0, lit, none, false);
        clip_pop();
    };
    if (kind == MG_SKELETON_BLOCK) bar(r, std::min(M(MG_METRIC_FIELD_RADIUS), r.h * .5f));
    else {
        float x = r.x;
        if (kind == MG_SKELETON_PERSON) { const float d = std::min(r.h, 44.f); rect({r.x, r.y, d, d}, d * .5f, base); x += d + 12; }
        const int lines = std::max(1, (int)((r.h + 9) / 21));
        for (int k = 0; k < lines; k++) bar({x, r.y + 3 + 21.f * (float)k, (r.r() - x) * (k == lines - 1 && lines > 1 ? .6f : k % 2 ? .9f : 1.f), 12}, 6);
    }
    g->last = {hash_id("skeleton"), r, mouse_in(r), false};
}

void mg_empty(const char* ic, const char* title, const char* s, float height) {
    if (!g || g->lay.empty()) return;
    if (g->cards.size()) g->cards.back().items++;
    const Rect r = alloc(0, height > 0 ? height : 160);
    const auto lines = s && *s ? wrap(s, std::max(40.f, std::min(r.w - 20, 340.f)), fsz(), 0) : std::vector<std::pair<const char*, const char*>>();
    const float step = fsz() * 1.4f, high = 58 + (title && *title ? 26.f : 0.f) + step * (float)lines.size();
    float y = r.cy() - high * .5f + 23;
    clip_push(r);
    circle(r.cx(), y, 23, fade(T(MG_COL_ACCENT), .14f));
    icon(ic && *ic ? ic : "inbox", r.cx(), y, 23, T(MG_COL_ACCENT2));
    y += 44;
    if (title && *title) { const float w = std::min(r.w, text_w(title, nullptr, fsz() + 2, 1)); text_fit(r.cx() - w * .5f, y, r.w, fsz() + 2, 1, T(MG_COL_TEXT), title); y += 24; }
    for (auto& q : lines) { text_center({r.x, y - step * .5f, r.w, step}, fsz(), 0, T(MG_COL_TEXT_DIM), q.first, q.second); y += step; }
    clip_pop();
    g->last = {hash_id("empty"), r, mouse_in(r), false};
}

int mg_fold_begin(const char* label, const char* ic, int* open) {
    int is = 0;
    bool began = false;
    Opening scope(Sc::Fold, &began);
    Row o;
    if (!label || !open || !row(label, 32, o)) return 0;
    float f = (float)*open;
    if (persist(o.id, 'f', 1, &f, nullptr)) *open = f != 0;
    const Hit h = hit(o.id, o.r);
    if (h.click) { *open = !*open; cue(*open ? MG_SOUND_OPEN : MG_SOUND_CLOSE); }
    const float a = anim(o.id, 0, *open ? 1.f : 0.f, 18), hv = anim(o.id, 1, h.hover ? 1.f : 0.f);
    if (hv > 0) rect(o.r, M(MG_METRIC_FIELD_RADIUS), fade(T(MG_COL_TEXT), .06f * hv));
    float x = o.r.x + 8;
    if (has_icon(ic)) { icon(ic, x + 8, o.cy, 15, mix(T(MG_COL_TEXT_DIM), T(MG_COL_ACCENT2), a)); x += 26; }
    text_fit(x, o.cy, o.r.r() - x - 28, fsz(), 1, mix(T(MG_COL_TEXT_DIM), T(MG_COL_TEXT), std::max(a, .5f + .5f * hv)), label, label_end(label));
    icon(*open ? "chevron-up" : "chevron-down", o.r.r() - 14, o.cy, 13, T(MG_COL_TEXT_DIM));
    focus_ring(h, o.r, M(MG_METRIC_FIELD_RADIUS));
    set_last(o.id, o.r, h.hover);
    f = (float)*open;
    persist(o.id, 'f', 1, &f, nullptr);
    is = *open != 0;
    if (is) { id_push(label); began = true; }
    return is;
}
void mg_fold_end(void) { if (close_scope(Sc::Fold)) id_pop(); }

int mg_opacity(const char* label, float* v) {
    Row o;
    if (!label || !v || !row(label, 38, o)) return 0;
    int ch = persist(o.id, 'f', 1, v, nullptr);
    float to = std::isfinite(*v) ? clampf(*v, 0, 1) : 1;
    const Rect t{o.r.x, o.r.y + 21, o.r.w, 16}, bar{t.x, t.cy() - 5, t.w, 10};
    const Hit h = hit(o.id, t);
    if (h.held || h.click) to = clampf((g->mx - t.x - 7) / std::max(1.f, t.w - 14), 0, 1);
    if (h.focus) to = clampf(to + .01f * ((take_key(262) ? 1.f : 0.f) - (take_key(263) ? 1.f : 0.f)), 0, 1);
    to = roundf(to * 100) / 100;
    const std::string s = std::to_string((int)lroundf(to * 100)) + "%";
    const float w = text_w(s.c_str(), nullptr, fsz() - .5f, 0), hv = anim(o.id, 0, h.hover || h.held ? 1.f : 0.f);
    text(o.r.r() - w, o.r.y + 10, fsz() - .5f, 0, mix(T(MG_COL_TEXT), T(MG_COL_TEXT_DIM), .35f), s.c_str());
    text_fit(o.r.x, o.r.y + 10, o.r.w - w - 8, fsz(), 0, T(MG_COL_TEXT_DIM), label, label_end(label));
    if (Inst* i = push(K_CHECKER, bar, hex(0xFFFFFFFF))) { i->radius = 5 * g->scale; i->soft = 5 * g->scale; }
    gradient(bar, 5, fade(T(MG_COL_ACCENT), 0), T(MG_COL_ACCENT), false);
    border(bar, 5, 1, fade(T(MG_COL_TEXT), .16f));
    const float x = t.x + 7 + to * (t.w - 14);
    circle(x, bar.cy(), 7.5f + hv, {0, 0, 0, .3f});
    circle(x, bar.cy(), 6.5f + hv, {1, 1, 1, 1});
    focus_ring(h, t.inset(1), 6);
    set_last(o.id, o.r, mouse_in(o.r));
    if (to != *v) { *v = to; ch = 1; cue(MG_SOUND_SLIDE); }
    persist(o.id, 'f', 1, v, nullptr);
    return ch;
}

int mg_background_picker(const char* label, char* name, int cap) {
    Row o;
    if (!label || !name || cap < 2 || !row(label, 34, o)) return 0;
    std::string v = name;
    int ch = persist(o.id, 's', 0, nullptr, &v);
    if (ch) snprintf(name, (size_t)cap, "%s", v.c_str());
    Rect f = o.r;
    f.h = 34;
    const Hit h = hit(o.id, f);
    const u64 pid = hash(o.id, "backgrounds");
    if (h.click) { popup_open(pid, false); g->iconFind[0] = 0; g->iconFresh = true; }
    field(f, anim(o.id, 0, h.hover ? 1.f : 0.f), anim(o.id, 1, popup_is_open(pid) ? 1.f : 0.f));
    const char* const now = *name ? name : "none";
    const Rect small{f.r() - 47, f.y + 5, 40, 24};
    picture(now, small, 6);
    const float lw = std::min(text_w(label, label_end(label), fsz(), 0), f.w * .5f), nw = std::min(std::max(10.f, f.w - lw - 80), text_w(now, nullptr, fsz(), 0));
    text_fit(f.x + 11, f.cy(), f.w * .5f, fsz(), 0, T(MG_COL_TEXT_DIM), label, label_end(label));
    text_fit(small.x - 9 - nw, f.cy(), nw + 1, fsz(), 0, T(MG_COL_TEXT), now);
    focus_ring(h, f, M(MG_METRIC_FIELD_RADIUS));
    const Item keep = {o.id, f, h.hover, h.hover && g->pressed[1]};
    if (popup_begin(pid, f, std::max(f.w, 420.f), 470)) {
        mg_search("##find", g->iconFind, sizeof g->iconFind, "Search, for example space or rain");
        if (g->iconFresh) { g->focus = g->last.id; g->focusVisible = g->iconFresh = false; }
        std::string find = g->iconFind;
        for (char& c : find) c = (char)tolower((unsigned char)c);
        struct Entry { std::string name, group; };
        std::vector<Entry> all{{"none", ""}};
        for (auto& n : g->customFx) all.push_back({n, "Yours"});
        for (auto& b : MG_BACKGROUNDS) if (std::find(g->customFx.begin(), g->customFx.end(), b.name) == g->customFx.end()) all.push_back({b.name, b.group});
        all.erase(std::remove_if(all.begin(), all.end(), [&](const Entry& e) { std::string t = e.name + " " + e.group; for (char& c : t) c = (char)tolower((unsigned char)c); return t.find(find) == t.npos; }), all.end());
        std::string chosen;
        mg_scroll_begin("##gallery", 372);
        const int cols = std::max(1, (int)((top().w + 8) / 128));
        const float w = (top().w - 8 * (float)(cols - 1)) / (float)cols, high = w * .6f;
        top().gap = 8;
        for (size_t k = 0; k < all.size();) {
            if (!all[k].group.empty() && (k == 0 || all[k].group != all[k - 1].group)) { const Rect r = alloc(0, 20); text(r.x + 2, r.cy() + 1, fsz() - 1.5f, 1, T(MG_COL_TEXT_FAINT), all[k].group.c_str()); }
            const Rect line = alloc(0, high + 18);
            const bool seen = intersect(line, g->clips.back()).h > 0;
            const std::string group = all[k].group;
            for (int x = 0; x < cols && k < all.size() && all[k].group == group; x++, k++) {
                if (!seen) continue; // each picture is drawn by the graphics card, so only those that show
                const Rect c{line.x + (w + 8) * (float)x, line.y, w, high};
                const u64 cid = hash(pid, all[k].name.c_str());
                const Hit q = hit(cid, {c.x, c.y, c.w, line.h});
                const bool on = all[k].name == now;
                const float a = anim(cid, 0, q.hover ? 1.f : 0.f, 24);
                picture(all[k].name.c_str(), c, 8);
                border(c, 8, on ? 2.f : 1.f, on ? T(MG_COL_ACCENT) : mix(T(MG_COL_BORDER), fade(T(MG_COL_ACCENT), .8f), a));
                text_center({c.x, c.b() + 1, c.w, 16}, fsz() - 2, on, on ? T(MG_COL_ACCENT2) : mix(T(MG_COL_TEXT_DIM), T(MG_COL_TEXT), a), all[k].name.c_str());
                focus_ring(q, c, 8);
                if (q.click) chosen = all[k].name;
            }
        }
        if (all.empty()) { const Rect line = alloc(0, 42); text_center(line, fsz(), 0, T(MG_COL_TEXT_FAINT), "No background has that name"); }
        mg_scroll_end();
        if (!chosen.empty()) {
            if (chosen == "none") chosen.clear();
            ch = chosen != name;
            snprintf(name, (size_t)cap, "%s", chosen.c_str());
            mg_popup_close();
        }
        popup_end();
    }
    g->last = keep;
    v = name;
    persist(o.id, 's', 0, nullptr, &v);
    return ch;
}

} // extern "C"
