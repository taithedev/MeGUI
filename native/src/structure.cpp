// Windows, sidebar, header, content, cards, columns, splits and popups.
#include "internal.h"

using namespace mg;

static Window* find_window(const char* title, u64 id) {
    for (auto& w : g->windows) if (w->id == id) return w.get();
    g->windows.push_back(std::make_unique<Window>());
    Window* w = g->windows.back().get();
    w->id = id;
    w->title.assign(title, label_end(title));
    return w;
}
static void body_layout() {
    Window& w = *g->win;
    float p = M(MG_METRIC_PADDING);
    Layout& l = g->lay[w.layDepth];
    l = Layout();
    l.x = l.x0 = w.body.x + p; l.y = l.y0 = w.body.y + p;
    l.w = w.body.w - 2 * p; l.h = w.body.h - 2 * p; l.gap = M(MG_METRIC_GAP); l.bottom = w.body.b() - p;
}
static float win_radius() { return g->win->flags & MG_WINDOW_FILL ? (g->rounded ? M(MG_METRIC_WINDOW_RADIUS) : 0.f) : M(MG_METRIC_WINDOW_RADIUS); }

static const float SIDE_GAP = 8; // around a floating sidebar
bool mg::on_wallpaper() { return g->win && g->win->bare && g->cards.empty() && g->layers.empty(); }

extern "C" {

void mg_window_position(float x, float y) { if (g && std::isfinite(x) && std::isfinite(y)) { g->hasNextPos = true; g->nextX = x; g->nextY = y; } }

void mg_window_opacity(float opacity) { if (g) g->nextAlpha = std::isfinite(opacity) ? clampf(opacity, 0, 1) : 1; }
int mg_window_begin(const char* title, float width, float height, unsigned flags) {
    if (!g) return 0;
    if (g->win) { g->refused++; return 0; } // its mg_window_end must not close the window around it
    close_loose();
    Opening scope(Sc::Window);
    if (!title) title = "Window";
    width = std::isfinite(width) ? clampf(width, 1, 16384) : 480;
    height = std::isfinite(height) ? clampf(height, 1, 16384) : 360;
    u64 id = hash(hash(14695981039346656037ull, "window:"), title);
    Window& w = *find_window(title, id);
    bool fill = (flags & MG_WINDOW_FILL) != 0;
    bool fresh = w.frame < 0;
    if (fresh) {
        w.r = {(g->w - width) * .5f, (g->h - height) * .5f, width, height};
        if (g->hasNextPos) {
            w.r.x = g->nextX; w.r.y = g->nextY;
            Rect seen = intersect(w.r, app_rect());
            w.outside = g->outOn && !fill && (seen.w <= 0 || seen.h <= 0);
        }
        w.open = g->animOn ? 0.f : 1.f;
        w.pageStart = g->time - g->dt;
        w.minW = std::min(320.f, width); w.minH = std::min(180.f, height);
    } else if (w.frame < g->frame - 1) { w.open = g->animOn ? 0.f : 1.f; w.pageStart = g->time - g->dt; }
    g->hasNextPos = false;
    w.flags = flags;
    w.frame = g->frame;
    w.corners = take_corners();
    g->win = &w;
    g->layer = id;
    g->dl = &w.dl;
    w.dl.clear();

    const int cursors[] = {0, 3, 3, 0, 4, 0, 5, 0, 4};
    int edge = 0;
    bool canSize = !(flags & (MG_WINDOW_NO_RESIZE | MG_WINDOW_FILL)) || (fill && g->borderless && !(flags & MG_WINDOW_NO_RESIZE));
    if (canSize && g->hoverLayer == id && g->active == 0) {
        Rect o = w.r;
        if (g->mx > o.r() - 6) edge |= 2;
        if (g->my > o.b() - 6) edge |= 4;
        if (g->mx > o.r() - 14 && g->my > o.b() - 14) edge = 6;
        if (edge) g->cursor = cursors[edge];
        if (edge && g->pressed[0]) {
            g->pressClaimed = true;
            if (fill) g->wantOsEdge = edge;
            else { w.dragging = true; w.dragEdge = edge; w.grabX = g->mx; w.grabY = g->my; w.grabRect = w.r; }
            g->active = id; g->activeFrame = g->frame;
        }
    }
    if (g->active == id) {
        g->activeFrame = g->frame;
        if (!g->down[0]) { g->active = 0; w.dragging = false; }
    }
    if (fill) w.r = {0, 0, g->w, g->h};
    else {
        if (w.dragging) {
            float dx = g->mx - w.grabX, dy = g->my - w.grabY;
            if (!w.dragEdge) { w.r.x = w.grabRect.x + dx; w.r.y = w.grabRect.y + dy; }
            if (w.dragEdge & 2) w.r.w = std::max(w.minW, w.grabRect.w + dx);
            if (w.dragEdge & 4) w.r.h = std::max(w.minH, w.grabRect.h + dy);
            if (w.dragEdge) g->cursor = cursors[w.dragEdge];
        }
        // Dragged over the edge it leaves the app, and dropped completely inside it comes back.
        if (w.dragging && leaves_app(w.r)) w.outside = true;
        if (w.outside && !g->outOn) { w.outside = false; bring_inside(w.r); }
        if (w.outside && !g->down[0] && inside_app(w.r)) w.outside = false;
        if (w.outside) {
            w.r.w = std::min(w.r.w, 8000.f); w.r.h = std::min(w.r.h, 8000.f);
            if (!w.dragging) keep_reachable(w.r);
        } else {
            w.r.w = std::min(w.r.w, std::max(w.minW, g->w)); w.r.h = std::min(w.r.h, std::max(w.minH, g->h));
            w.r.x = clampf(w.r.x, 60 - w.r.w, std::max(0.f, g->w - 60)); // always leave a grip on screen
            w.r.y = clampf(w.r.y, 0, std::max(0.f, g->h - 40));
        }
    }
    bool out = g->outside = w.outside = w.outside && !fill;
    if (w.open < 1) { w.open += (1.02f - w.open) * (1 - expf(-14 * motion_dt())); if (w.open > .99f) w.open = 1; g->animating = true; }
    w.opacity = g->nextAlpha; g->nextAlpha = 1;
    g->alpha = w.open * w.opacity;
    w.body = w.r;
    w.pageNext.clear();
    w.navSeen = false;
    w.inContent = false;
    w.cardIndex = 0;
    Shape use(w.corners);
    const float rd = win_radius();
    const bool wet = liquid() || flags & MG_WINDOW_GLASS, see = !out && !(fill && g->borderless && g->back.v.empty()); // something is behind it
    if (!fill && !out && !(flags & MG_WINDOW_NO_SHADOW)) shadow(w.r, rd, 34 * M(MG_METRIC_SHADOW), T(MG_COL_SHADOW), true);
    Col bg = T(MG_COL_WINDOW);
    w.bare = liquid() && see && fill;
    if (w.bare) rect(w.r, rd, fade(T(MG_COL_BACKGROUND), light_theme() ? .12f : .22f));
    else if (wet && see) mg::glass(w.r, rd, fade(bg, liquid() ? 1.f : .5f));
    else if (M(MG_METRIC_GLASS) > .01f && see) {
        blur_behind();
        blur_rect(w.r, rd, fade(bg, 1.f));
        border(w.r, rd, M(MG_METRIC_BORDER_WIDTH), T(MG_COL_BORDER));
    } else {
        if ((fill && g->borderless) || out) bg.a = std::max(bg.a, .97f); // nothing behind it to blur
        panel(w.r, rd, bg, fill && !g->rounded ? Col{0, 0, 0, 0} : T(MG_COL_BORDER));
    }
    w.clipDepth = g->clips.size();
    w.layDepth = g->lay.size();
    w.idDepth = g->ids.size();
    g->clips.push_back(w.r);
    lay_push(Flow::V, w.body, 0);
    body_layout();
    id_push(title);
    return 1;
}

void mg_window_end(void) {
    if (g && g->refused > 0) { g->refused--; return; }
    if (!close_scope(Sc::Window)) return;
    if (!g || !g->win) return;
    Window& w = *g->win;
    // Recover from missing *_end calls instead of corrupting the frame.
    while (!g->layers.empty()) popup_end();
    dock_recover();
    while (!g->scrollStack.empty()) scroll_end();
    g->cards.clear(); g->columns.clear(); g->splits.clear(); g->disabled.clear();
    while (g->ids.size() > w.idDepth) id_pop();
    g->lay.resize(w.layDepth);
    g->clips.resize(w.clipDepth);
    g->alpha = 1;
    bool fill = (w.flags & MG_WINDOW_FILL) != 0;
    if (w.open < 1 && !fill && !w.outside) transform(w.dl, 0, w.r.cx(), w.r.cy(), 0, 0, .95f + .05f * w.open, 1, app_rect());
    if (g->hoverLayer == w.id && g->pressed[0] && g->active == 0 && !g->pressClaimed && !(w.flags & MG_WINDOW_NO_MOVE)) {
        g->pressClaimed = true;
        g->focus = 0;
        if (fill) { if (g->my < M(MG_METRIC_HEADER_HEIGHT) + 2 || g->mx < w.body.x) g->wantOsMove = true; }
        else {
            g->active = w.id; g->activeFrame = g->frame;
            w.dragging = true; w.dragEdge = 0; w.grabX = g->mx; w.grabY = g->my; w.grabRect = w.r;
        }
    }
    g->win = nullptr;
    g->outside = false;
    g->layer = 0;
    g->dl = &g->back;
}

int mg_window_controls(void) {
    if (!g || !g->win) return 0;
    bool fill = (g->win->flags & MG_WINDOW_FILL) != 0, closed = false;
    if ((fill && g->page) || g->win->flags & MG_WINDOW_NO_CONTROLS) return 0;
    if (fill && mg_icon_button("##minimize", "minus", nullptr)) g->wantMinimize = true;
    if (mg_icon_button("##close", "x", nullptr)) { closed = true; if (fill) g->wantClose = true; }
    return closed;
}

// ---- sidebar ---------------------------------------------------------------------

void mg_sidebar_begin(int style, float width) {
    if (!g || !g->win || !within(Sc::Window)) return;
    Opening scope(Sc::Sidebar);
    Window& w = *g->win;
    g->sideStyle = style;
    if (width <= 0) width = (style == MG_SIDEBAR_FULL ? 176.f : style == MG_SIDEBAR_STACKED ? 92.f : 60.f) + (liquid() ? 2 * SIDE_GAP : 0);
    width = std::min(width, w.body.w * .5f);
    g->side = {w.body.x, w.body.y, width, w.body.h};
    float rd = win_radius();
    bool leftmost = w.body.x == w.r.x;
    const float gap = liquid() ? SIDE_GAP : 0;
    if (liquid()) { // it floats inside the window
        const Rect pane = g->side.inset(gap);
        const float pr = std::max(0.f, M(MG_METRIC_WINDOW_RADIUS) - gap * .5f);
        if (w.bare) { shadow(pane, pr, 14 * M(MG_METRIC_SHADOW), fade(T(MG_COL_SHADOW), .5f), true); mg::glass(pane, pr, T(MG_COL_SIDEBAR)); }
        else rect(pane, pr, fade(T(MG_COL_TEXT), .05f));
    } else {
        { Shape use(w.corners); rect(g->side, rd, T(MG_COL_SIDEBAR), leftmost ? C_TL | C_BL : 0); }
        rect({g->side.r() - 1, g->side.y + 1, 1, g->side.h - 2}, 0, T(MG_COL_BORDER));
    }
    g->clips.push_back(intersect(g->side, g->clips.back()));
    float p = (style == MG_SIDEBAR_FULL ? 12.f : 9.f) + gap;
    lay_push(Flow::V, {g->side.x + p, g->side.y + 14 + gap, width - 2 * p, g->side.h - 28 - 2 * gap}, style == MG_SIDEBAR_FULL ? 3.f : 6.f);
    g->sideBottom = false;
    // Sliding highlight behind the selected item.
    if (w.navInit) {
        Rect &a = w.navRect, b = w.navTarget;
        const float to[4] = {b.x, b.y, b.w, b.h};
        float* at[4] = {&a.x, &a.y, &a.w, &a.h};
        for (int i = 0; i < 4; i++) swing(*at[i], w.navV[i], to[i], 24, M(MG_METRIC_BOUNCE), .2f);
        Rect r{w.r.x + a.x, w.r.y + a.y, a.w, a.h};
        float fr = M(MG_METRIC_FIELD_RADIUS);
        if (M(MG_METRIC_SOLID) > .5f) {
            if (M(MG_METRIC_GLOW) > 0) shadow(r, fr, 12, fade(T(MG_COL_ACCENT), .25f * M(MG_METRIC_GLOW)));
            rect(r, fr, T(MG_COL_ACCENT));
        } else if (liquid()) rect(r, std::min(r.h * .5f, style == MG_SIDEBAR_FULL ? button_radius() : fr + 4), fade(T(MG_COL_TEXT), light_theme() ? .09f : .15f));
        else if (style == MG_SIDEBAR_FULL) {
            panel(r, fr, fade(T(MG_COL_TEXT), .07f), T(MG_COL_BORDER));
            rect({r.x, r.cy() - 8, 3, 16}, 1.5f, T(MG_COL_ACCENT));
        } else {
            shadow({r.cx() - 10, r.y + 8, 20, 20}, 10, 16, fade(T(MG_COL_ACCENT), .55f * M(MG_METRIC_GLOW)));
            panel(r, fr + 2, fade(T(MG_COL_ACCENT), .16f), fade(T(MG_COL_ACCENT), .3f));
        }
    }
}
void mg_sidebar_bottom(void) {
    if (!within(Sc::Sidebar)) return;
    if (!g || !g->win || g->sideBottom) return;
    Layout& l = top();
    g->sideBottom = true;
    g->sideBottomY = std::max(l.y, g->side.b() - 14 - (liquid() ? SIDE_GAP : 0) - g->win->bottomH);
    l.y = g->sideBottomY;
}
void mg_sidebar_end(void) {
    if (!close_scope(Sc::Sidebar)) return;
    if (!g || !g->win) return;
    Window& w = *g->win;
    if (g->sideBottom) w.bottomH = top().y - top().gap - g->sideBottomY;
    if (w.navSeen && !w.navInit) { w.navRect = w.navTarget; w.navInit = true; }
    lay_pop();
    clip_pop();
    w.body.x += g->side.w;
    w.body.w -= g->side.w;
    body_layout();
}
void mg_brand(const char* title, const char* sub, const char* ic) {
    if (!g || g->lay.empty()) return;
    bool full = g->sideStyle == MG_SIDEBAR_FULL;
    float fs = M(MG_METRIC_FONT_SIZE);
    if (top().flow == Flow::H) {
        Rect r = alloc(text_w(title, nullptr, fs + 1, 1) + 28, 28);
        icon(ic, r.x + 9, r.cy(), 17, T(MG_COL_TEXT));
        text(r.x + 26, r.cy(), fs + 1, 1, T(MG_COL_TEXT), title);
        return;
    }
    Rect r = alloc(0, full ? 40.f : 46.f);
    if (full) {
        float x = r.x + 4;
        if (has_icon(ic)) {
            Rect b{x, r.y + 1, 30, 30};
            if (M(MG_METRIC_GLOW) > 0) shadow(b, 9, 12, fade(T(MG_COL_ACCENT), .4f * M(MG_METRIC_GLOW)));
            gradient(b, 9, T(MG_COL_ACCENT2), T(MG_COL_ACCENT), true);
            icon(ic, b.cx(), b.cy(), 17, T(MG_COL_ON_ACCENT));
            x += 40;
        }
        bool two = sub && *sub;
        text_fit(x, r.y + (two ? 9.f : 16.f), r.r() - x, fs + 1.5f, 1, T(MG_COL_TEXT), title);
        if (two) text_fit(x, r.y + 25, r.r() - x, fs - 2.5f, 0, T(MG_COL_TEXT_FAINT), sub);
    } else {
        icon(ic, r.cx(), r.y + 14, 24, T(MG_COL_TEXT));
        if (g->sideStyle == MG_SIDEBAR_STACKED) text_center({r.x - 6, r.y + 30, r.w + 12, 12}, fs - 2.5f, 1, T(MG_COL_TEXT), title);
    }
    mg_space(g->sideStyle == MG_SIDEBAR_ICONS ? 0.f : 6.f);
}
void mg_nav_group(const char* label) {
    if (!g || !g->win) return;
    if (g->sideStyle != MG_SIDEBAR_FULL) { Rect r = alloc(0, 7); rect({r.x + 8, r.cy(), r.w - 16, 1}, 0, T(MG_COL_BORDER)); return; }
    Rect r = alloc(0, 24);
    text_fit(r.x + 8, r.y + 15, r.w - 8, M(MG_METRIC_FONT_SIZE) - 2, 1, T(MG_COL_TEXT_FAINT), label, label_end(label));
}
int mg_nav_item(const char* label, const char* ic, int* cur, int value) {
    if (!g || !g->win || !label) return 0;
    Window& w = *g->win;
    int style = g->sideStyle;
    float fs = M(MG_METRIC_FONT_SIZE);
    u64 id = widget_id(label);
    Rect r = alloc(0, style == MG_SIDEBAR_FULL ? 33.f : style == MG_SIDEBAR_STACKED ? 58.f : 42.f);
    Hit h = hit(id, r);
    bool ch = false;
    if (h.click && cur && *cur != value) { *cur = value; ch = true; cue(MG_SOUND_TAB); }
    bool on = cur && *cur == value;
    if (on) {
        w.navTarget = {r.x - w.r.x, r.y - w.r.y, r.w, r.h};
        w.navSeen = true;
        w.pageNext.assign(label, label_end(label));
    }
    float hv = anim(id, 0, h.hover ? 1.f : 0.f), sel = anim(id, 1, on ? 1.f : 0.f);
    float fr = M(MG_METRIC_FIELD_RADIUS);
    if (hv > 0 && sel < 1) rect(r, liquid() ? std::min(r.h * .5f, style == MG_SIDEBAR_FULL ? button_radius() : fr + 4) : fr, fade(T(MG_COL_TEXT), .045f * hv * (1 - sel)));
    Col idle = mix(T(MG_COL_TEXT_DIM), T(MG_COL_TEXT), hv * .7f), lit = M(MG_METRIC_SOLID) > .5f ? T(MG_COL_ON_ACCENT) : T(MG_COL_TEXT);
    Col ci = mix(idle, M(MG_METRIC_SOLID) > .5f ? lit : mix(T(MG_COL_ACCENT2), T(MG_COL_TEXT), .15f), sel), ct = mix(idle, lit, sel);
    if (style == MG_SIDEBAR_FULL) {
        icon(ic, r.x + 20, r.cy(), 16, ci);
        text_fit(r.x + 37, r.cy(), r.w - 42, fs, 0, ct, label, label_end(label));
    } else if (style == MG_SIDEBAR_STACKED) {
        icon(ic, r.cx(), r.y + 22, 20, ci);
        text_center({r.x + 2, r.y + 38, r.w - 4, 12}, fs - 2.5f, 1, ct, label, label_end(label));
    } else icon(ic, r.cx(), r.cy(), 19, ci);
    focus_ring(h, r, fr);
    g->last = {id, r, h.hover, h.hover && g->pressed[1]};
    if (style == MG_SIDEBAR_ICONS) { std::string t(label, label_end(label)); mg_tooltip(t.c_str()); }
    return ch;
}
int mg_profile(const char* name, const char* detail) {
    if (!g || !name) return 0;
    u64 id = widget_id(name);
    bool full = g->sideStyle == MG_SIDEBAR_FULL || top().flow == Flow::H;
    float fs = M(MG_METRIC_FONT_SIZE);
    Rect r = alloc(top().flow == Flow::H ? 150.f : 0.f, 42);
    Hit h = hit(id, r);
    float hv = anim(id, 0, h.hover ? 1.f : 0.f), fr = M(MG_METRIC_FIELD_RADIUS);
    if (full) panel(r, fr, fade(T(MG_COL_TEXT), .035f + .04f * hv), T(MG_COL_BORDER));
    float ax = full ? r.x + 21 : r.cx();
    gradient({ax - 13, r.cy() - 13, 26, 26}, 13, T(MG_COL_ACCENT2), T(MG_COL_ACCENT), true);
    const char* e = name;
    if (*e) utf8(e, nullptr);
    std::string ini(name, e);
    if (ini.size() == 1) ini[0] = (char)toupper((u8)ini[0]);
    text_center({ax - 13, r.cy() - 13, 26, 26}, fs - 1, 1, T(MG_COL_ON_ACCENT), ini.c_str());
    if (full) {
        bool two = detail && *detail;
        text_fit(r.x + 42, r.cy() - (two ? 7.f : 0.f), r.w - 48, fs - .5f, 1, T(MG_COL_TEXT), name);
        if (two) text_fit(r.x + 42, r.cy() + 8, r.w - 48, fs - 2.5f, 0, T(MG_COL_TEXT_FAINT), detail);
    }
    focus_ring(h, r, fr);
    g->last = {id, r, h.hover, h.hover && g->pressed[1]};
    return h.click;
}

// ---- header and footer ------------------------------------------------------------

void mg_header_begin(void) {
    if (!g || !g->win || !within(Sc::Window)) return;
    Opening scope(Sc::Header);
    Window& w = *g->win;
    float hh = M(MG_METRIC_HEADER_HEIGHT);
    Rect r{w.body.x, w.body.y, w.body.w, hh};
    if (!liquid()) rect({r.x, r.b() - 1, r.w, 1}, 0, T(MG_COL_BORDER));
    float p = M(MG_METRIC_PADDING) + 2;
    lay_push(Flow::H, {r.x + p, r.y, r.w - 2 * p, hh}, 8);
    g->headerRight = false;
}
void mg_header_right(void) {
    if (!within(Sc::Header)) return;
    if (!g || !g->win || g->headerRight || top().flow != Flow::H) return;
    Layout& l = top();
    g->headerRight = true;
    g->headerX = std::max(l.x, l.x0 + l.w - g->win->rightW);
    l.x = g->headerX;
}
void mg_header_end(void) {
    if (!close_scope(Sc::Header)) return;
    if (!g || !g->win || top().flow != Flow::H) return;
    if (g->headerRight) g->win->rightW = top().x - top().gap - g->headerX;
    lay_pop();
    g->win->body.y += M(MG_METRIC_HEADER_HEIGHT);
    g->win->body.h -= M(MG_METRIC_HEADER_HEIGHT);
    body_layout();
}
void mg_title(const char* title, const char* sub) {
    if (!g || g->lay.empty()) return;
    float fs = M(MG_METRIC_FONT_SIZE);
    bool two = sub && *sub;
    float w = std::max(text_w(title, nullptr, fs + 2, 1), two ? text_w(sub, nullptr, fs - 2, 0) : 0.f);
    Rect r = alloc(w + 8, 36);
    text(r.x, r.cy() - (two ? 7.f : 0.f), fs + 2, 1, T(MG_COL_TEXT), title);
    if (two) text(r.x, r.cy() + 10, fs - 2, 0, T(MG_COL_TEXT_FAINT), sub);
}
int mg_tabs(const char* label, const char* const* items, int n, int* cur) {
    if (!g || !items || n <= 0 || !cur) return 0;
    float fs = M(MG_METRIC_FONT_SIZE), hgt = 32;
    u64 id = widget_id(label);
    { float v = (float)*cur; if (persist(id, 'f', 1, &v, nullptr)) *cur = (int)v; }
    *cur = std::max(0, std::min(n - 1, *cur));
    std::vector<float> ws((size_t)n);
    float tw = 6;
    for (int i = 0; i < n; i++) tw += ws[(size_t)i] = text_w(items[i], label_end(items[i]), fs, 0) + 26;
    bool H = top().flow == Flow::H;
    Rect r = alloc(H ? tw : 0.f, hgt);
    if (!H) { float cw = (r.w - 6) / n; for (float& w : ws) w = cw; }
    float fr = liquid() ? std::min(hgt * .5f, size_or(MG_METRIC_BUTTON_RADIUS, hgt * .5f)) : M(MG_METRIC_FIELD_RADIUS) + 1;
    if (!liquid()) panel(r, fr, fade(T(MG_COL_FIELD), .7f), T(MG_COL_BORDER));
    else if (on_wallpaper()) glass(r, fr, fade(T(MG_COL_WINDOW), .8f));
    else rect(r, fr, T(MG_COL_FIELD));
    float x = r.x + 3, sx = 0;
    for (int i = 0; i < *cur; i++) sx += ws[(size_t)i];
    float ax = glide(id, 0, sx, 24), aw = std::max(8.f, glide(id, 1, ws[(size_t)*cur], 24));
    if (g->animOn) ax = clampf(ax, -2, std::max(0.f, r.w - 4 - aw));
    const float drop = liquid() ? anim(id, 2, fabsf(ax - sx) > 1.5f ? 1.f : 0.f, 16) : 0; // it travels as a drop of glass
    Rect pill{r.x + 3 + ax, r.y + 3, aw, hgt - 6};
    bool ch = false;
    if (M(MG_METRIC_SOLID) > .5f) rect(pill, fr - 2, T(MG_COL_ACCENT));
    else if (liquid()) {
        shadow({pill.x, pill.y + 1, pill.w, pill.h}, fr - 3, 4, {0, 0, 0, .16f * (1 - drop)});
        rect(pill, fr - 3, fade(light_theme() ? hex(0xFFFFFFFF) : fade(T(MG_COL_TEXT), .24f), 1 - .75f * drop));
    } else {
        shadow(pill, fr - 2, 10, fade(T(MG_COL_ACCENT), .35f * M(MG_METRIC_GLOW)));
        gradient(pill, fr - 2, T(MG_COL_ACCENT2), T(MG_COL_ACCENT), true);
    }
    for (int i = 0; i < n; i++) {
        Rect c{x, r.y + 3, ws[(size_t)i], hgt - 6};
        u64 tid = hash(id, std::to_string(i).c_str());
        Hit h = hit(tid, c);
        if (h.click && *cur != i) { *cur = i; ch = true; cue(MG_SOUND_TAB); }
        float s = anim(tid, 0, *cur == i ? 1.f : 0.f), hv = anim(tid, 1, h.hover ? 1.f : 0.f);
        text_center(c, fs, 0, mix(mix(T(MG_COL_TEXT_DIM), T(MG_COL_TEXT), hv), T(liquid() && M(MG_METRIC_SOLID) <= .5f ? MG_COL_TEXT : MG_COL_ON_ACCENT), s), items[i], label_end(items[i]));
        focus_ring(h, c, fr - 2);
        x += ws[(size_t)i];
    }
    if (drop > .02f) glass(pill.inset(-5 * drop), fr - 3 + 5 * drop, {1, 1, 1, .05f}, {drop, 0, 0});
    if (g->win && !g->win->inContent) { g->win->pageNext += "/"; g->win->pageNext.append(items[*cur], label_end(items[*cur])); }
    g->last = {id, r, mouse_in(r), false};
    return ch;
}
int mg_search(const char* label, char* buf, int cap, const char* hint) {
    if (!g || !buf || cap < 2) return 0;
    u64 id = widget_id(label);
    Rect r = alloc(top().flow == Flow::H ? 200.f : 0.f, 32);
    if (g->popups.empty() && take_key('F', 2)) { g->focus = id; }
    bool on = g->focus == id;
    float a = anim(id, 0, on ? 1.f : 0.f), hv = anim(id, 1, mouse_in(r) ? 1.f : 0.f), fr = M(MG_METRIC_FIELD_RADIUS);
    if (liquid()) { fr = std::min(r.h * .5f, size_or(MG_METRIC_BUTTON_RADIUS, r.h * .5f)); if (on_wallpaper()) glass(r, fr, fade(T(MG_COL_WINDOW), .8f)); else rect(r, fr, T(MG_COL_FIELD)); if (a > .01f) border(r, fr, 1.5f, fade(T(MG_COL_ACCENT), .8f * a)); }
    else panel(r, fr, mix(fade(T(MG_COL_FIELD), .7f), T(MG_COL_FIELD), std::max(a, hv)), mix(T(MG_COL_BORDER), T(MG_COL_ACCENT), a));
    icon("search", r.x + 17, r.cy(), 14, mix(T(MG_COL_TEXT_FAINT), T(MG_COL_TEXT), a));
    bool ch = false;
    if (*buf) {
        Rect x{r.r() - 27, r.y + 4, 24, 24};
        Hit h = hit(hash(id, "clear"), x, false);
        icon("x", x.cx(), x.cy(), 12, h.hover ? T(MG_COL_TEXT) : T(MG_COL_TEXT_FAINT));
        if (h.click) { *buf = 0; ch = true; }
    }
    ch |= edit_line(id, {r.x + 32, r.y + 2, r.w - 62, r.h - 4}, buf, cap, hint, 0, false, nullptr);
    g->last = {id, r, mouse_in(r), false};
    return ch;
}
int mg_icon_button(const char* label, const char* ic, const char* tip) {
    if (!g) return 0;
    u64 id = widget_id(label);
    Rect r = alloc(32, 32);
    Hit h = hit(id, r);
    float hv = anim(id, 0, h.hover ? 1.f : 0.f), fr = M(MG_METRIC_FIELD_RADIUS);
    if (liquid()) {
        fr = std::min(r.h * .5f, size_or(MG_METRIC_BUTTON_RADIUS, r.h * .5f));
        const float pr = glide(id, 1, h.held ? 1.f : 0.f, 34);
        if (top().flow == Flow::H && on_wallpaper()) glass(r.inset(-2 * pr), fr + 2 * pr, fade(T(MG_COL_WINDOW), .8f), {1, 1, .3f * hv + .7f * clampf(pr, 0, 1)});
        else if (hv > 0) rect(r, fr, fade(T(MG_COL_TEXT), .12f * hv));
    } else if (hv > 0) rect(r, fr, fade(T(MG_COL_TEXT), (h.held ? .13f : .08f) * hv));
    icon(ic, r.cx(), r.cy(), h.held ? 16.f : 17.f, mix(T(MG_COL_TEXT_DIM), T(MG_COL_TEXT), hv));
    focus_ring(h, r, fr);
    g->last = {id, r, h.hover, h.hover && g->pressed[1]};
    if (tip && *tip) mg_tooltip(tip);
    return h.click;
}
void mg_footer(const char* left, const char* right) {
    if (!g || !g->win) return;
    Window& w = *g->win;
    float fh = 30, fs = M(MG_METRIC_FONT_SIZE) - 2, p = M(MG_METRIC_PADDING) + 2;
    Rect r{w.body.x, w.r.b() - fh, w.body.w, fh};
    if (!liquid()) rect({r.x, r.y, r.w, 1}, 0, T(MG_COL_BORDER));
    if (left) text_fit(r.x + p, r.cy(), r.w * .6f, fs, 0, T(MG_COL_TEXT_FAINT), left);
    if (right) text(r.r() - p - text_w(right, nullptr, fs, 0), r.cy(), fs, 0, T(MG_COL_TEXT_FAINT), right);
    w.footerH = fh;
    w.footerFrame = g->frame;
}

// ---- content -----------------------------------------------------------------------

void mg_content_begin(void) {
    if (!g || !g->win || g->win->inContent || !within(Sc::Window)) return;
    Opening scope(Sc::Content);
    Window& w = *g->win;
    w.inContent = true;
    Rect v = w.body;
    if (w.footerFrame >= g->frame - 1) v.h -= w.footerH;
    if (w.page != w.pageNext) { if (!w.page.empty() && g->animOn && g->pageMotion < 0) w.pageAnim = 0; w.page = w.pageNext; w.pageStart = g->time - g->dt; }
    if (w.pageAnim < 1) { w.pageAnim += (1.02f - w.pageAnim) * (1 - expf(-13 * motion_dt())); if (w.pageAnim > .99f) w.pageAnim = 1; g->animating = true; }
    w.savedAlpha = g->alpha;
    g->alpha *= w.pageAnim;
    id_push(w.page.c_str());
    scroll_begin(hash_id("content"), v, M(MG_METRIC_PADDING), M(MG_METRIC_GAP), false);
    top().y += (1 - w.pageAnim) * 10;
}
void mg_content_end(void) {
    if (!close_scope(Sc::Content)) return;
    if (!g || !g->win || !g->win->inContent) return;
    if (g->win->barFrame >= g->frame - 1) top().y += 66; // room to scroll out from under the tab bar
    scroll_end();
    id_pop();
    g->alpha = g->win->savedAlpha;
    g->win->inContent = false;
}

void mg_columns_begin(int n) {
    Opening scope(Sc::Columns);
    if (!g || g->lay.empty()) return;
    Layout& l = top();
    n = std::max(1, std::min(n, 8));
    while (n > 1 && (l.w - l.gap * (n - 1)) / n < 210) n--;
    float w = (l.w - l.gap * (n - 1)) / n;
    g->columns.push_back({n, 0, l.x, l.y, w, l.y, l.gap});
    float b = l.bottom, x = l.x, y = l.y, h = l.h, gp = l.gap;
    lay_push(Flow::V, {x, y, w, h}, gp);
    top().bottom = b;
}
void mg_column_next(void) {
    if (!within(Sc::Columns)) return;
    if (!g || g->columns.empty()) return;
    ColumnSet& c = g->columns.back();
    Layout& l = top();
    c.maxY = std::max(c.maxY, l.y);
    c.cur = (c.cur + 1) % c.n;
    if (c.cur == 0) c.y = c.maxY; // wrapped onto a new line, also when columns were stacked
    l.x = l.x0 = c.x + c.cur * (c.w + c.gap);
    l.y = c.y;
}
void mg_columns_end(void) {
    if (!close_scope(Sc::Columns)) return;
    if (!g || g->columns.empty()) return;
    ColumnSet c = g->columns.back();
    g->columns.pop_back();
    c.maxY = std::max(c.maxY, top().y);
    lay_pop();
    top().y = c.maxY;
}
void mg_row_begin(int n) {
    Opening scope(Sc::Row);
    if (!g || g->lay.empty()) return;
    Layout l = top();
    lay_push(Flow::Cells, {l.x, l.y, l.w, l.h}, std::max(8.f, l.gap));
    top().cols = std::max(1, n);
    top().bottom = l.bottom;
}
void mg_row_end(void) {
    if (!close_scope(Sc::Row)) return;
    if (!g || top().flow != Flow::Cells) return;
    Layout l = top();
    float gp = l.gap;
    if (l.col > 0) l.y += l.rowMax + gp;
    lay_pop();
    top().y = std::max(top().y, l.y - gp + top().gap);
}

static void card_head(const char* title, const char* ic, int* enabled, bool isPanel, float height) {
    float p = M(MG_METRIC_PADDING), fs = M(MG_METRIC_FONT_SIZE);
    u64 id = widget_id(title);
    Layout l = top();
    Rect r{l.x, l.y, l.w, height};
    if (l.flow == Flow::Cells) { float cw = (l.w - l.gap * (l.cols - 1)) / l.cols; r.x = l.x0 + l.col * (cw + l.gap); r.w = cw; }
    Card c;
    c.cmds = g->dl->cmds.size();
    c.pane = on_wallpaper();
    if (c.pane) backdrop({r.x, r.y, r.w, height > 0 ? height : 4000});
    c.inst = placeholder();
    c.r = r;
    c.items = 0;
    c.panel = isPanel;
    c.dim = false;
    c.alpha = g->alpha;
    c.id = id;
    c.corners = take_corners();
    c.match = false;
    if (!g->filter.empty()) {
        std::string a(title ? title : ""), f = g->filter;
        for (char& k : a) k = (char)tolower((u8)k);
        for (char& k : f) k = (char)tolower((u8)k);
        c.match = a.find(f) != std::string::npos;
    }
    float y = r.y + p;
    const char* te = label_end(title);
    if (title && te != title) {
        float tx = r.x + p, cy = r.y + p + 8, right = r.r() - p;
        if (has_icon(ic)) { icon(ic, tx + 7, cy, 15, T(MG_COL_ACCENT2)); tx += 23; }
        bool click = false;
        Item it;
        it.id = id;
        if (enabled) {
            float v = (float)*enabled;
            if (persist(id, 'f', 1, &v, nullptr)) *enabled = v != 0;
            Rect sw = switch_rect(right, cy), hr{r.x, r.y, r.w, p + 22};
            Rect gear{sw.x - 28, cy - 11, 22, 22};
            bool onGear = st(id).gear >= g->frame - 1 && gear.has(g->mx, g->my);
            Hit h = onGear ? Hit() : hit(id, hr);
            click = h.click;
            if (click) { *enabled = !*enabled; cue(*enabled ? MG_SOUND_ON : MG_SOUND_OFF); }
            v = (float)*enabled;
            persist(id, 'f', 1, &v, nullptr);
            float a = anim(id, 0, *enabled ? 1.f : 0.f, 18);
            const float sr = std::min(sw.h * .5f, size_or(MG_METRIC_SWITCH_RADIUS, sw.h * .5f));
            switch_track(sw, a, 0);
            switch_knob(id, sw, *enabled != 0, h.held, mix(T(MG_COL_TEXT_DIM), T(MG_COL_ON_ACCENT), a));
            focus_ring(h, sw, sr);
            it.hover = h.hover;
            it.ctl = sw.x;
            right = sw.x - 8;
        } else it.ctl = right + 6;
        it.r = {r.x, r.y, r.w, p + 22};
        it.right = it.hover && g->pressed[1];
        g->last = it;
        text_fit(tx, cy, right - tx, fs + .5f, 1, T(MG_COL_TEXT), title, te);
        y += 28;
        if (g->desc.size()) {
            for (auto& w : wrap(g->desc.c_str(), r.w - 2 * p, fs - 2, 0)) { text(r.x + p, y - 4, fs - 2, 0, T(MG_COL_TEXT_FAINT), w.first, w.second); y += fs + 1; }
            y += 4;
            g->desc.clear();
        }
    }
    g->cards.push_back(c);
    id_push(title);
    if (isPanel) scroll_begin(hash_id("panel"), {r.x + 1, y - 6, r.w - 2, std::max(10.f, r.b() - y + 5)}, 6, 5, false);
    else {
        lay_push(Flow::V, {r.x + p, y, r.w - 2 * p, 0}, 5);
        top().bottom = l.bottom - p;
    }
    if (isPanel) { Layout& q = top(); q.x = q.x0 = r.x + p; q.w = r.w - 2 * p; }
    if (enabled && !*enabled) { g->cards.back().dim = true; mg_disabled_begin(1); }
}

void mg_card_begin(const char* title, const char* ic) { Opening scope(Sc::Card); if (g && g->lay.size()) card_head(title ? title : "", ic, nullptr, false, 0); }
int mg_card_toggle_begin(const char* title, const char* ic, int* on) {
    Opening scope(Sc::Card);
    if (!g || g->lay.empty() || !on) return 0;
    card_head(title ? title : "", ic, on, false, 0);
    return *on != 0;
}
void mg_panel_begin(const char* title, const char* ic, float height) {
    Opening scope(Sc::Card);
    if (!g || g->lay.empty()) return;
    if (height <= 0) height = std::max(80.f, top().bottom - top().y);
    card_head(title ? title : "", ic, nullptr, true, height);
}
void mg_card_end(void) {
    if (!close_scope(Sc::Card)) return;
    if (!g || g->cards.empty()) return;
    Card c = g->cards.back();
    g->cards.pop_back();
    if (c.dim) mg_disabled_end();
    float p = M(MG_METRIC_PADDING);
    if (c.panel) scroll_end();
    else { c.r.h = std::max(2 * p, top().y - top().gap - c.r.y + p); lay_pop(); }
    id_pop();
    if (!c.panel && !g->filter.empty() && !c.items && !c.match) { // nothing matched: leave no trace
        g->dl->v.resize(c.inst);
        g->dl->cmds.resize(std::max(c.cmds, (size_t)1));
        return;
    }
    {
        Shape use(c.corners);
        if (c.pane) g->dl->v[c.inst] = glass_inst(c.r, M(MG_METRIC_CARD_RADIUS), T(MG_COL_WINDOW));
        else fill_panel(c.inst, c.r, M(MG_METRIC_CARD_RADIUS), T(MG_COL_CARD), liquid() ? Col{0, 0, 0, 0} : T(MG_COL_BORDER));
    }
    alloc(0, c.r.h);
    if (g->win && g->cards.empty() && g->layers.empty() && g->pageMotion >= 0 && g->animOn)
        motion(*g->dl, c.inst, g->pageMotion, clampf((g->time - g->win->pageStart - g->win->cardIndex++ * g->pageStagger) / std::max(.01f, g->pageSeconds), 0, 1), g->clips.back());
    g->last = {c.id, c.r, mouse_in(c.r), false};
    g->last.right = g->last.hover && g->pressed[1];
    g->last.radius = M(MG_METRIC_CARD_RADIUS);
}
void mg_panel_end(void) { mg_card_end(); }

void mg_scroll_begin(const char* id, float h) {
    Opening scope(Sc::Scroll);
    if (!g || g->lay.empty()) return;
    if (h <= 0) h = std::max(40.f, top().bottom - top().y);
    u64 i = widget_id(id);
    Rect r = alloc(0, h);
    scroll_begin(i, r, 0, 5, false);
    top().w -= 10; // room for the bar
}
void mg_scroll_end(void) { if (!close_scope(Sc::Scroll)) return; if (g) scroll_end(); }

void mg_split_begin(const char* label, int vertical, float* ratio, float h) {
    Opening scope(Sc::Split);
    if (!g || g->lay.empty() || !ratio) return;
    if (h <= 0) h = std::max(60.f, top().bottom - top().y);
    u64 id = widget_id(label);
    persist(id, 'f', 1, ratio, nullptr);
    Rect r = alloc(0, h);
    *ratio = clampf(*ratio, .08f, .92f);
    float gp = 10, len = vertical ? r.h : r.w, a = (len - gp) * *ratio;
    Rect bar = vertical ? Rect{r.x, r.y + a, r.w, gp} : Rect{r.x + a, r.y, gp, r.h};
    Hit hh = hit(id, bar, false);
    if (hh.held) { *ratio = clampf(((vertical ? g->my - r.y : g->mx - r.x) - gp * .5f) / std::max(1.f, len - gp), .08f, .92f); g->animating = true; }
    if (hh.hover || hh.held) g->cursor = vertical ? 4 : 3;
    float v = anim(id, 0, hh.held ? 1.f : hh.hover ? .7f : 0.f);
    float cx = bar.cx(), cy = bar.cy();
    Rect grip = vertical ? Rect{cx - 16, cy - 1.5f, 32, 3} : Rect{cx - 1.5f, cy - 16, 3, 32};
    rect(grip, 1.5f, mix(T(MG_COL_BORDER), T(MG_COL_ACCENT), v));
    g->splits.push_back({id, vertical != 0, r, *ratio, 0});
    Rect pane = vertical ? Rect{r.x, r.y, r.w, a} : Rect{r.x, r.y, a, r.h};
    clip_push(pane);
    lay_push(Flow::V, pane, M(MG_METRIC_GAP));
}
void mg_split_next(void) {
    if (!within(Sc::Split)) return;
    if (!g || g->splits.empty() || g->splits.back().part) return;
    auto& s = g->splits.back();
    s.part = 1;
    lay_pop();
    clip_pop();
    float gp = 10, len = s.vertical ? s.r.h : s.r.w, a = (len - gp) * s.ratio + gp;
    Rect pane = s.vertical ? Rect{s.r.x, s.r.y + a, s.r.w, s.r.h - a} : Rect{s.r.x + a, s.r.y, s.r.w - a, s.r.h};
    clip_push(pane);
    lay_push(Flow::V, pane, M(MG_METRIC_GAP));
}
void mg_split_end(void) {
    if (!close_scope(Sc::Split)) return;
    if (!g || g->splits.empty()) return;
    g->splits.pop_back();
    lay_pop();
    clip_pop();
}

// ---- popups ------------------------------------------------------------------------------

int mg_settings_begin(void) {
    Opening scope(Sc::Popup);
    if (!g || !g->last.id) return 0;
    Item it = g->last;
    u64 id = hash(it.id, "gear");
    st(it.id).gear = g->frame;
    float right = it.ctl > 0 ? it.ctl : it.r.r();
    Rect r{right - 28, it.r.cy() - 11, 22, 22};
    if (it.r.h > 34 && it.gear) r.y = it.r.y + 2; // rows with a description keep controls on the first line
    Hit h = hit(id, r);
    bool open = popup_is_open(id);
    float a = anim(id, 0, h.hover || open ? 1.f : 0.f);
    icon("settings", r.cx(), r.cy(), 14, mix(T(MG_COL_TEXT_FAINT), T(MG_COL_TEXT), a));
    focus_ring(h, r, 5);
    if (h.click) popup_open(id, false);
    if (!popup_begin(id, {r.x - 100, r.y, r.w, r.h}, 250, 420)) return 0;
    top().x += 6; top().x0 += 6; top().w -= 12; top().y += 4; top().gap = 5;
    return 1;
}
void mg_settings_end(void) { if (!close_scope(Sc::Popup)) return; if (g) { top().y += 4; popup_end(); } }
void mg_popup_open(const char* id) { if (g) popup_open(hash(77, id ? id : ""), false); }
int mg_popup_begin(const char* id, float width) {
    Opening scope(Sc::Popup);
    if (!g) return 0;
    u64 h = hash(77, id ? id : "");
    if (!popup_is_open(h)) return 0;
    State& s = st(h);
    if (g->popups[(size_t)g->popLevel]->opened >= g->frame - 1 && s.frame != g->popups[(size_t)g->popLevel]->opened) { s.frame = g->popups[(size_t)g->popLevel]->opened; s.a[0] = g->mx; s.a[1] = g->my; }
    return popup_begin(h, {s.a[0], s.a[1] - 4, 1, 1}, width > 0 ? width : 200, 460);
}
void mg_popup_end(void) { if (!close_scope(Sc::Popup)) return; if (g) popup_end(); }
void mg_popup_close(void) { if (g && g->popLevel > 0) g->popups[(size_t)g->popLevel - 1]->opened = -1; }
void mg_modal_open(const char* id) { if (g) { int l = g->popLevel; g->popLevel = 0; popup_open(hash(78, id ? id : ""), true); g->popLevel = l; } }
int mg_modal_begin(const char* id, const char* title, float width) {
    Opening scope(Sc::Popup);
    if (!g) return 0;
    if (!popup_begin(hash(78, id ? id : ""), {}, width > 0 ? width : 380, g->h - 40)) return 0;
    if (title && *title) {
        Rect r = alloc(0, 22);
        text_fit(r.x, r.cy(), r.w, M(MG_METRIC_FONT_SIZE) + 2.5f, 1, T(MG_COL_TEXT), title);
    }
    return 1;
}
void mg_modal_end(void) { if (!close_scope(Sc::Popup)) return; if (g) popup_end(); }

// ---- menus, drag and drop, long lists ---------------------------------------------------------

int mg_menu_begin(const char* label) {
    Opening scope(Sc::Popup);
    if (!g || g->lay.empty() || !label) return 0;
    float fs = M(MG_METRIC_FONT_SIZE), fr = M(MG_METRIC_FIELD_RADIUS);
    u64 id = widget_id(label);
    Rect r = alloc(text_w(label, label_end(label), fs, 0) + 20, 30);
    bool open = popup_is_open(id);
    Hit h = hit(id, r);
    // With one menu open, pointing at its neighbor switches to it.
    bool other = !open && g->popLevel == 0 && !g->popups.empty() && g->popups[0]->menu;
    if (h.click || (other && h.hover)) { popup_open(id, false); g->popups.back()->menu = true; open = true; }
    float v = anim(id, 0, open || h.hover ? 1.f : 0.f);
    if (v > 0) rect(r, fr, fade(T(MG_COL_TEXT), .08f * v));
    text_center(r, fs, 0, mix(T(MG_COL_TEXT_DIM), T(MG_COL_TEXT), v), label, label_end(label));
    focus_ring(h, r, fr);
    g->last = {id, r, h.hover, false};
    return popup_begin(id, r, 220, 480);
}
void mg_menu_end(void) { if (!close_scope(Sc::Popup)) return; if (g) popup_end(); }
int mg_menu_item(const char* label, const char* ic, const char* shortcut) {
    if (!g || g->lay.empty() || !label) return 0;
    float fs = M(MG_METRIC_FONT_SIZE), fr = M(MG_METRIC_FIELD_RADIUS);
    u64 id = widget_id(label);
    Rect r = alloc(0, rh(30));
    Hit h = hit(id, r);
    float v = anim(id, 0, h.hover ? 1.f : 0.f, 24);
    if (v > 0) rect(r, fr, fade(T(MG_COL_ACCENT), .22f * v));
    icon(ic, r.x + 16, r.cy(), 14, mix(T(MG_COL_TEXT_DIM), T(MG_COL_ACCENT2), v));
    float sw = shortcut && *shortcut ? text_w(shortcut, nullptr, fs - 2, 0) + 10 : 0;
    if (sw > 0) text(r.r() - sw, r.cy(), fs - 2, 0, T(MG_COL_TEXT_FAINT), shortcut);
    text_fit(r.x + 32, r.cy(), r.w - 40 - sw, fs, 0, T(MG_COL_TEXT), label, label_end(label));
    focus_ring(h, r, fr);
    g->last = {id, r, h.hover, h.hover && g->pressed[1]};
    // Resting on another item closes an open submenu.
    State& q = st(id);
    q.a[3] = h.hover ? q.a[3] + g->dt : 0;
    if (q.a[3] > .22f && g->popups.size() > (size_t)g->popLevel && g->popups[(size_t)g->popLevel]->sub) popups_cut((size_t)g->popLevel);
    if (h.click) close_menus();
    return h.click;
}

int mg_drag_source(const char* type, int payload, const char* label) {
    if (!g || !type || !g->last.id) return 0;
    if (g->dragOn) return g->dragFrom == g->last.id;
    if (g->active != g->last.id || !g->down[0] || fabsf(g->mx - g->lastClickX) + fabsf(g->my - g->lastClickY) < 7) return 0;
    g->dragOn = true; g->dragFrom = g->last.id; g->dragType = type; g->dragPayload = payload; g->dragLabel = label ? label : "";
    return 1;
}
int mg_drop_target(const char* type, int* payload) {
    if (!g || !type || !g->dragOn || !g->last.id || g->dragFrom == g->last.id || g->dragType != type || !mouse_in(g->last.r)) return 0;
    float rd = g->last.radius >= 0 ? g->last.radius : M(MG_METRIC_FIELD_RADIUS);
    panel(g->last.r, rd, fade(T(MG_COL_ACCENT), .12f), T(MG_COL_ACCENT));
    if (g->down[0]) return 0;
    if (payload) *payload = g->dragPayload;
    return 1;
}

void mg_list_begin(const char* id, float height, int count, float itemHeight, int* first, int* last) {
    Opening scope(Sc::List);
    if (first) *first = 0;
    if (last) *last = 0;
    if (!g || g->lay.empty()) return;
    mg_scroll_begin(id, height);
    count = std::max(0, count);
    itemHeight = std::max(4.f, itemHeight);
    Layout& l = top();
    l.gap = 0;
    const ScrollFrame& f = g->scrollStack.back();
    int a = std::max(0, std::min(count, (int)((f.view.y - f.y0) / itemHeight))), b = std::max(a, std::min(count, a + (int)(f.view.h / itemHeight) + 2));
    if (first) *first = a;
    if (last) *last = b;
    g->lists.push_back({f.y0 + count * itemHeight, itemHeight});
    l.y = f.y0 + a * itemHeight;
}
void mg_list_end(void) {
    if (!close_scope(Sc::List)) return;
    if (!g || g->lists.empty()) return;
    if (!g->scrollStack.empty()) { top().y = g->lists.back().first; scroll_end(); }
    g->lists.pop_back();
}

void mg_glass_begin(const char* id, float height) {
    Opening scope(Sc::Glass);
    if (!g || g->lay.empty()) return;
    Layout l = top();
    Card c;
    c.items = 0; c.match = c.panel = c.dim = false; c.alpha = g->alpha;
    c.id = widget_id(id ? id : "glass");
    c.corners = take_corners();
    c.glass = height > 0 ? 2 : 1;
    c.r = {l.x, l.y, l.w, height > 0 ? height : 0};
    c.cmds = g->dl->cmds.size();
    c.inst = placeholder(); // its shadow
    backdrop({l.x, l.y, l.w, height > 0 ? height : 4000});
    placeholder();
    g->cards.push_back(c);
    id_push(id);
    const float p = M(MG_METRIC_PADDING);
    if (height > 0) lay_push(Flow::H, {l.x + p, l.y, l.w - 2 * p, height}, 8);
    else { lay_push(Flow::V, {l.x + p, l.y + p, l.w - 2 * p, 0}, 5); top().bottom = l.bottom - p; }
}
void mg_glass_end(void) {
    if (!close_scope(Sc::Glass)) return;
    if (!g || g->cards.empty() || !g->cards.back().glass) return;
    Card c = g->cards.back();
    g->cards.pop_back();
    if (c.glass == 1) c.r.h = std::max(2 * M(MG_METRIC_PADDING), top().y - top().gap - c.r.y + M(MG_METRIC_PADDING));
    lay_pop();
    id_pop();
    Shape use(c.corners);
    const float rd = std::min(M(MG_METRIC_CARD_RADIUS) + (c.glass == 2 ? 6.f : 0.f), c.r.h * .5f);
    auto& v = g->dl->v;
    const size_t n = v.size();
    shadow(c.r, rd, 16 * M(MG_METRIC_SHADOW), fade(T(MG_COL_SHADOW), .7f), true);
    if (v.size() > n) { v[c.inst] = v.back(); v.resize(n); }
    v[c.inst + 1] = glass_inst(c.r, rd, fade(T(MG_COL_WINDOW), liquid() ? .8f : .3f));
    alloc(0, c.r.h);
    g->last = {c.id, c.r, mouse_in(c.r), false};
    g->last.radius = rd;
}

void mg_window_effect(const char* e, float op) {
    if (!g || !g->win) return;
    Shape use(g->win->corners);
    effect(e, g->win->r.inset(1), std::max(0.f, win_radius() - 1), op);
}
}
