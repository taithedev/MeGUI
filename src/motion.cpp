// Animation values, transitions for groups of controls, item effects, bursts and animated text.
#include "internal.h"

namespace mg {

float ease(int e, float t) {
    t = clampf(t, 0, 1);
    float u = 1 - t;
    switch (e) {
    case MG_EASE_LINEAR: return t;
    case MG_EASE_IN: return t * t * t;
    case MG_EASE_IN_OUT: return t < .5f ? 4 * t * t * t : 1 - 4 * u * u * u;
    case MG_EASE_BACK: return 1 + 2.70158f * -(u * u * u) + 1.70158f * u * u;
    case MG_EASE_ELASTIC: return t <= 0 ? 0.f : t >= 1 ? 1.f : powf(2, -10 * t) * sinf((t * 10 - .75f) * 2 * PI / 3) + 1;
    case MG_EASE_BOUNCE: {
        const float n = 7.5625f, d = 2.75f;
        if (t < 1 / d) return n * t * t;
        if (t < 2 / d) { t -= 1.5f / d; return n * t * t + .75f; }
        if (t < 2.5f / d) { t -= 2.25f / d; return n * t * t + .9375f; }
        t -= 2.625f / d;
        return n * t * t + .984375f;
    }
    default: return 1 - u * u * u;
    }
}

static Tween* tween(const char* id, const char* kind) {
    Tween& t = g->tweens[hash(hash_id(id ? id : ""), kind)];
    t.fresh = t.used < 0;
    t.gap = t.used < g->frame - 1;
    t.used = g->frame;
    return &t;
}

// Moves, stretches, turns and fades everything drawn since `from`. Input still uses the final positions.
void transform(DrawList& d, size_t from, float px, float py, const Turn& t, const Rect& outer) {
    const float a = clampf(t.alpha, 0, 1), sx = std::max(0.f, fabsf(t.sx)), sy = std::max(0.f, fabsf(t.sy)), s = std::min(sx, sy);
    const float round = t.angle / 360 - floorf(t.angle / 360);
    const u32 by = (u32)lroundf(round * 4096) & 4095;
    if (from >= d.v.size() || (t.dx == 0 && t.dy == 0 && sx == 1 && sy == 1 && a == 1 && !by)) return;
    const float k = g->scale, co = cosf((float)by * PI / 2048), si = sinf((float)by * PI / 2048);
    px *= k; py *= k;
    const float dx = floorf(t.dx * k + .5f), dy = floorf(t.dy * k + .5f); // whole pixels keep text sharp
    const float oc[4] = {outer.x * k, outer.y * k, outer.r() * k, outer.b() * k};
    auto fadeCol = [&](u32& c) { c = (c & 0xFFFFFF) | ((u32)((c >> 24) * a + .5f) << 24); };
    for (size_t i = from; i < d.v.size(); i++) {
        Inst& q = d.v[i];
        const int kind = (int)(q.kind + .5f);
        const u32 had = (q.corners >> 4 & 15) | (q.corners >> 20 & 4080);
        const float kx = had ? sqrtf(sx * sy) : sx, ky = had ? kx : sy; // what is turned already cannot be stretched to one side
        const float mx = q.rect[0] + q.rect[2] * .5f, my = q.rect[1] + q.rect[3] * .5f, rx = (mx - px) * sx, ry = (my - py) * sy; // its middle goes around the pivot, the rest is relative to the middle
        const float cx = px + rx * co - ry * si + dx, cy = py + rx * si + ry * co + dy;
        auto X = [&](float x) { return cx + (x - mx) * kx; };
        auto Y = [&](float y) { return cy + (y - my) * ky; };
        q.rect[0] = X(q.rect[0]); q.rect[1] = Y(q.rect[1]); q.rect[2] *= kx; q.rect[3] *= ky;
        if (!by && !had) { // Clips made inside the group move with it; the group never leaves the area it sits in.
            for (int c = 0; c < 4; c++) {
                const float v = q.clip[c] == oc[c] ? oc[c] : c & 1 ? Y(q.clip[c]) : X(q.clip[c]);
                q.clip[c] = c < 2 ? std::max(v, oc[c]) : std::min(v, oc[c]);
            }
        } else if (q.clip[0] > q.clip[2]) for (int c = 0; c < 4; c++) q.clip[c] = c & 1 ? Y(q.clip[c]) : X(q.clip[c]); // turned before
        else if (memcmp(q.clip, oc, sizeof oc) && !had) { // a clip of its own turns with it. The ends that are those of the surroundings go far away
            const float c0[4] = {q.clip[0] == oc[0] ? -1e6f : X(q.clip[0]), q.clip[1] == oc[1] ? -1e6f : Y(q.clip[1]), q.clip[2] == oc[2] ? 1e6f : X(q.clip[2]), q.clip[3] == oc[3] ? 1e6f : Y(q.clip[3])};
            q.clip[0] = c0[2]; q.clip[1] = c0[3]; q.clip[2] = c0[0]; q.clip[3] = c0[1];
        }
        if (q.how) { // the mask goes along
            const bool own = q.how >> 20 & 1;
            if (by || own) { q.mask[0] = X(q.mask[0]); q.mask[1] = Y(q.mask[1]); q.mask[2] *= kx; q.mask[3] *= ky; q.how |= 1u << 20; }
            else { q.mask[0] = px + (q.mask[0] - px) * sx + dx; q.mask[1] = py + (q.mask[1] - py) * sy + dy; q.mask[2] *= sx; q.mask[3] *= sy; }
        }
        if (kind == K_LINE) { q.uv[0] = X(q.uv[0]); q.uv[1] = Y(q.uv[1]); q.uv[2] = X(q.uv[2]); q.uv[3] = Y(q.uv[3]); }
        else if (kind == K_AREA) for (float& v : q.uv) v = Y(v);
        else if (kind == K_SHINE) q.uv[0] *= kx;
        else if (kind == K_GLASS && q.uv[2] > 0) { q.uv[0] = X(q.uv[0]); q.uv[1] = Y(q.uv[1]); q.uv[2] *= kx; q.uv[3] *= ky; q.border *= s; }
        q.radius *= had ? kx : s;
        if (kind == K_SHADOW || kind == K_SHINE || kind == K_CHECKER || kind == K_FIGURE) q.soft *= s;
        if (kind == K_ARC || kind == K_EDGE || kind == K_FIGURE) q.border *= s;
        if (by) { const u32 to = (had + by) & 4095; q.corners = (q.corners & ~(15u << 4 | 255u << 24)) | (to & 15) << 4 | (to >> 4) << 24; }
        if (a < 1) { fadeCol(q.c0); fadeCol(q.c1); fadeCol(q.c2); }
    }
}
void transform(DrawList& d, size_t from, float px, float py, float dx, float dy, float s, float a, const Rect& outer) { Turn t; t.dx = dx; t.dy = dy; t.sx = t.sy = s; t.alpha = a; transform(d, from, px, py, t, outer); }

static void bounds(const DrawList& d, size_t from, float& cx, float& cy, Rect* all = nullptr) {
    float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;
    for (size_t i = from; i < d.v.size(); i++) {
        const Inst& q = d.v[i];
        if (q.rect[2] <= 0) continue;
        x0 = std::min(x0, q.rect[0]); y0 = std::min(y0, q.rect[1]);
        x1 = std::max(x1, q.rect[0] + q.rect[2]); y1 = std::max(y1, q.rect[1] + q.rect[3]);
    }
    cx = x1 > x0 ? (x0 + x1) * .5f / g->scale : 0;
    cy = y1 > y0 ? (y0 + y1) * .5f / g->scale : 0;
    if (all && x1 > x0) { const float s = g->scale; *all = {x0 / s, y0 / s, (x1 - x0) / s, (y1 - y0) / s}; }
}

// Applies an entrance at progress t (0 = hidden, 1 = in place).
void motion(DrawList& d, size_t from, int kind, float t, const Rect& outer) {
    if (t >= 1) return;
    g->animating = true;
    float e = ease(kind == MG_MOTION_POP ? MG_EASE_BACK : kind == MG_MOTION_DROP || kind == MG_MOTION_BOUNCE ? MG_EASE_BOUNCE : kind == MG_MOTION_ELASTIC ? MG_EASE_ELASTIC : MG_EASE_OUT, t), a = ease(MG_EASE_OUT, clampf(t * 1.4f, 0, 1)), dx = 0, dy = 0, s = 1, cx, cy;
    bounds(d, from, cx, cy);
    float off = 28 * (1 - e);
    switch (kind) {
    case MG_MOTION_UP: dy = off; break;
    case MG_MOTION_DOWN: dy = -off; break;
    case MG_MOTION_LEFT: dx = off * 1.4f; break;
    case MG_MOTION_RIGHT: dx = -off * 1.4f; break;
    case MG_MOTION_ZOOM: s = .88f + .12f * e; break;
    case MG_MOTION_POP: s = .6f + .4f * e; break;
    case MG_MOTION_DROP: dy = -2.4f * off; break;
    case MG_MOTION_BOUNCE: dy = 2 * off; break;
    case MG_MOTION_ELASTIC: s = .7f + .3f * e; break;
    case MG_MOTION_SHRINK: s = 1.3f - .3f * e; break;
    case MG_MOTION_RISE: dy = 3.4f * off; break;
    case MG_MOTION_GLIDE: dx = -5 * off; break;
    default: break;
    }
    transform(d, from, cx, cy, dx, dy, s, a, outer);
}

// ---- item effects ----------------------------------------------------------------

static float rnd(int i, int k) {
    u32 h = (u32)i * 374761393u + (u32)k * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return ((h ^ (h >> 16)) & 0xFFFFFF) / 16777216.f;
}
static float part(float x) { return x - floorf(x); }
static Col spectrum(float h, float a) { auto c = [&](float o) { return clampf(fabsf(fmodf(h * 6 + o, 6.f) - 3) - 1, 0, 1) * .8f + .2f; }; return {c(0), c(4), c(2), a}; }
static void along(const Rect& r, float p, float& x, float& y) { // the point a part of the way around the border, from the top left
    float d = part(p) * 2 * (r.w + r.h);
    if (d < r.w) { x = r.x + d; y = r.y; return; }
    if ((d -= r.w) < r.h) { x = r.r(); y = r.y + d; return; }
    if ((d -= r.h) < r.w) { x = r.r() - d; y = r.b(); return; }
    x = r.x; y = r.b() - (d - r.w);
}
static void runner(const Rect& r, float rd, float at, float length, float k, Col a, Col b) { // a light running along the border
    if (Inst* i = push(K_EDGE, r, fade(b, clampf(k, 0, 1)))) {
        i->c1 = pack_color(fade(a, clampf(k, 0, 1)));
        i->uv[0] = part(at); i->uv[1] = length;
        i->radius = std::min(rd, std::min(r.w, r.h) * .5f) * g->scale; i->border = 1.6f * g->scale;
    }
}

static void item_effect(const char* name, float k) {
    const Item it = g->last;
    if (!it.id || !name || k <= 0) return;
    Rect r = it.r;
    float rd = it.radius >= 0 ? it.radius : M(MG_METRIC_FIELD_RADIUS), t = g->animOn ? g->time : 0;
    Col a = T(MG_COL_ACCENT), b = T(MG_COL_ACCENT2);
    u64 id = hash(it.id, name);
    float em = g->emit;
    if (!strcmp(name, "glow")) {
        float v = anim(id, 0, it.hover ? 1.f : .55f);
        shadow(r, rd, 18, fade(a, .55f * k * v), true);
        g->emit = .7f * k * v;
        border(r, rd, 1.2f, fade(b, .7f * k * v));
    } else if (!strcmp(name, "edge")) {
        g->effects = g->effects || g->animOn;
        g->emit = k;
        if (Inst* i = push(K_EDGE, r, fade(mix(b, hex(0xFFFFFFFF), .25f), clampf(k, 0, 1)))) {
            i->c1 = pack_color(fade(a, clampf(k, 0, 1)));
            i->uv[0] = t * .22f - floorf(t * .22f); i->uv[1] = .12f;
            i->radius = std::min(rd, std::min(r.w, r.h) * .5f) * g->scale; i->border = 1.6f * g->scale;
        }
    } else if (!strcmp(name, "shine")) {
        g->effects = g->effects || g->animOn;
        float span = r.w + r.h, p = t * .38f, x = (p - floorf(p)) * (span * 2.6f) - span * .3f;
        if (g->animOn)
            if (Inst* i = push(K_SHINE, r, {1, 1, 1, .26f * k})) {
                i->uv[0] = x * g->scale; i->soft = 26 * g->scale;
                i->radius = std::min(rd, std::min(r.w, r.h) * .5f) * g->scale;
            }
    } else if (!strcmp(name, "pulse")) {
        g->effects = g->effects || g->animOn;
        float p = t * .7f; p -= floorf(p);
        g->emit = 1;
        if (g->animOn) border(r.inset(-10 * ease(MG_EASE_OUT, p)), rd + 10 * p, 1.6f, fade(b, (1 - p) * (1 - p) * k));
    } else if (!strcmp(name, "ripple")) {
        State& s = st(id);
        if (it.hover && g->pressed[0]) { s.a[0] = g->mx - r.x; s.a[1] = g->my - r.y; s.a[2] = g->time; s.gear = 1; }
        float p = s.gear == 1 ? (g->time - s.a[2]) / .55f : 1;
        if (p < 1 && g->animOn) {
            g->animating = true;
            float reach = std::max(r.w, r.h) * 1.1f * ease(MG_EASE_OUT, p);
            clip_push(r.inset(1));
            circle(r.x + s.a[0], r.y + s.a[1], reach, {1, 1, 1, .22f * k * (1 - p)});
            clip_pop();
        }
    } else if (!strcmp(name, "burst")) {
        if (g->animOn && it.hover && g->pressed[0]) mg_burst("sparks", g->mx, g->my);
    } else if (!strcmp(name, "spotlight")) {
        const float v = anim(id, 0, it.hover ? 1.f : 0.f);
        State& s = st(id);
        if (it.hover) { s.a[1] = g->mx; s.a[2] = g->my; }
        if (v > .01f) {
            clip_push(r.inset(1));
            for (int i = 0; i < 6; i++) circle(s.a[1], s.a[2], 14 + 13.f * (float)i, fade(b, .055f * k * v));
            clip_pop();
            border(r, rd, 1.2f, fade(b, .5f * k * v));
        }
    } else if (!strcmp(name, "breathe")) {
        g->effects = g->effects || g->animOn;
        const float v = .5f - .5f * cosf(t * 1.9f);
        shadow(r, rd, 10 + 16 * v, fade(a, (.2f + .45f * v) * k), true);
        border(r, rd, 1.2f, fade(b, (.25f + .5f * v) * k));
    } else if (!strcmp(name, "neon")) {
        g->effects = g->effects || g->animOn;
        const float off = g->animOn && rnd((int)(t * 14), 5) > .93f && part(t * .19f) < .3f ? .35f : 1.f; // a tube that is not quite well
        g->emit = k * off;
        shadow(r, rd, 16, fade(a, .6f * k * off), true);
        border(r, rd, 2.2f, fade(b, .95f * k * off));
        border(r.inset(4), std::max(0.f, rd - 4), 1, fade(b, .4f * k * off));
    } else if (!strcmp(name, "rainbow")) {
        g->effects = g->effects || g->animOn;
        g->emit = .8f * k;
        for (int i = 0; i < 6; i++) { const Col c = spectrum((float)i / 6, 1); runner(r, rd, (float)i / 6 + t * .15f, .17f, k, c, c); }
    } else if (!strcmp(name, "chase")) {
        g->effects = g->effects || g->animOn;
        g->emit = k;
        for (int i = 0; i < 3; i++) runner(r, rd, t * .35f + (float)i / 3, .09f, k, a, mix(b, hex(0xFFFFFFFF), .3f));
    } else if (!strcmp(name, "rings")) {
        g->effects = g->effects || g->animOn;
        g->emit = 1;
        if (g->animOn) for (int i = 0; i < 3; i++) { const float p = part(t * .45f + (float)i / 3); border(r.inset(-16 * p), rd + 16 * p, 1.4f, fade(i % 2 ? a : b, (1 - p) * (1 - p) * .8f * k)); }
    } else if (!strcmp(name, "corners")) {
        g->effects = g->effects || g->animOn;
        g->emit = .7f * k;
        const Rect q = r.inset(-4 - 2 * sinf(t * 3)); const float n = std::min({14.f, q.w * .3f, q.h * .4f}); const Col c = fade(b, k);
        for (int i = 0; i < 4; i++) {
            const float x = i % 2 ? q.r() : q.x, y = i > 1 ? q.b() : q.y;
            line(x, y, x + (i % 2 ? -n : n), y, 2, c); line(x, y, x, y + (i > 1 ? -n : n), 2, c);
        }
    } else if (!strcmp(name, "dash")) {
        g->effects = g->effects || g->animOn;
        const int n = std::min(120, std::max(6, (int)((r.w + r.h) / 7)));
        const Rect q = r.inset(-3);
        for (int i = 0; i < n; i++) {
            float x0, y0, x1, y1; const float p = ((float)i + part(t * 1.4f)) / (float)n;
            along(q, p, x0, y0); along(q, p + .5f / (float)n, x1, y1);
            if (x0 == x1 || y0 == y1) line(x0, y0, x1, y1, 1.6f, fade(b, .9f * k)); // not across a corner
        }
    } else if (!strcmp(name, "orbit")) {
        g->effects = g->effects || g->animOn;
        g->emit = k;
        for (int i = 0; i < 3; i++) for (int j = 0; j < 7; j++) { float x, y; along(r, t * .16f + (float)i / 3 - (float)j * .008f, x, y); circle(x, y, 3.2f - .35f * (float)j, fade(i == 1 ? a : b, (1 - (float)j / 7) * k)); }
    } else if (!strcmp(name, "sparkle")) {
        g->effects = g->effects || g->animOn;
        g->emit = k;
        for (int i = 0; i < 9; i++) {
            const float s = t * .7f + rnd(i, 1), p = part(s), v = sinf(p * PI); const int n = (int)floorf(s);
            float x, y; along(r.inset(4 - 10 * rnd(i, n + 9)), rnd(i, n + 2), x, y);
            const float q = (2.5f + 4 * rnd(i, n + 5)) * v; const Col c = fade(mix(b, hex(0xFFFFFFFF), .6f), v * k);
            line(x - q, y, x + q, y, 1.3f, c); line(x, y - q, x, y + q, 1.3f, c);
        }
    } else if (!strcmp(name, "electric")) {
        g->effects = g->effects || g->animOn;
        g->emit = k;
        const int n = std::min(90, std::max(10, (int)((r.w + r.h) / 6))), beat = (int)(t * 16);
        float x0 = 0, y0 = 0, fx = 0, fy = 0;
        for (int i = 0; i <= n; i++) {
            float x, y; along(r, (float)i / (float)n, x, y);
            x += (rnd(i, beat) - .5f) * 7; y += (rnd(i, beat + 77) - .5f) * 7;
            if (i == n) { x = fx; y = fy; }
            if (i) line(x0, y0, x, y, 1.3f, fade(mix(b, hex(0xFFFFFFFF), .35f), (.45f + .55f * rnd(i / 5, beat)) * k)); else { fx = x; fy = y; }
            x0 = x; y0 = y;
        }
    } else if (!strcmp(name, "scan") || !strcmp(name, "embers") || !strcmp(name, "bubbles")) { // inside the item
        g->effects = g->effects || g->animOn;
        if (!g->animOn) { g->emit = em; return; }
        clip_push(r.inset(1));
        if (*name == 's') {
            const float y = r.y + r.h * (.5f - .5f * cosf(t * 1.7f));
            g->emit = .6f * k;
            for (int i = 0; i < 5; i++) rect({r.x, y - 1 - 3.f * (float)i, r.w, 2 + 6.f * (float)i}, 0, fade(b, (i ? .07f : .8f) * k));
        } else {
            const bool hot = *name == 'e'; const int n = std::min(40, std::max(8, (int)(r.w / 9)));
            g->emit = hot ? k : 0;
            for (int i = 0; i < n; i++) {
                const float p = part(rnd(i, 1) + t * (.25f + .4f * rnd(i, 2))), x = r.x + r.w * rnd(i, 3) + sinf(t * 2 + (float)i) * 4, y = r.b() + 4 - (r.h + 8) * p, q = hot ? 1.8f * (1 - p) + .4f : 1.5f + 3.5f * rnd(i, 4);
                if (hot) circle(x, y, q, fade(mix(T(MG_COL_WARNING), T(MG_COL_DANGER), p), (1 - p) * k)); else border({x - q, y - q, q * 2, q * 2}, q, 1, fade(b, .7f * (1 - p * p) * k));
            }
        }
        clip_pop();
    }
    g->emit = em;
}

// ---- bursts ----------------------------------------------------------------------

void draw_bursts() {
    float em = g->emit;
    for (size_t n = 0; n < g->bursts.size();) {
        Burst& b = g->bursts[n];
        float t = g->time - b.start, life = b.kind == 0 ? 2.2f : b.kind == 1 ? .8f : .7f, p = t / life;
        if (p >= 1 || !g->animOn) { g->bursts.erase(g->bursts.begin() + (long)n); continue; }
        g->animating = true;
        n++;
        Col acc[4] = {T(MG_COL_ACCENT), T(MG_COL_ACCENT2), T(MG_COL_SUCCESS), T(MG_COL_WARNING)};
        if (b.kind == 0) { // confetti: thrown up, slowed by air, falling and tumbling
            for (int i = 0; i < 90; i++) {
                float a = -PI / 2 + (rnd(i, b.seed) - .5f) * 2.4f, v = 260 + 420 * rnd(i, b.seed + 1), drag = (1 - expf(-2.6f * t)) / 2.6f;
                float x = b.x + cosf(a) * v * drag + sinf(t * 3 + i) * 6, y = b.y + sinf(a) * v * 1.25f * drag + 150 * t * t;
                float spin = t * (4 + 9 * rnd(i, 3)) + i, len = 2 + 3 * rnd(i, 4), sx = cosf(spin) * len, sy = sinf(spin * .8f) * len;
                g->emit = .5f;
                line(x - sx, y - sy, x + sx, y + sy, 3.6f, fade(acc[i % 4], std::min(1.f, (1 - p) * 3)));
            }
        } else if (b.kind == 1) { // sparks
            g->emit = 1;
            for (int i = 0; i < 36; i++) {
                float a = rnd(i, b.seed) * 2 * PI, v = 90 + 240 * rnd(i, b.seed + 1);
                auto at = [&](float q, float& x, float& y) { float d = (1 - expf(-5 * q)) / 5; x = b.x + cosf(a) * v * d; y = b.y + sinf(a) * v * d + 120 * q * q; };
                float x0, y0, x1, y1;
                at(std::max(0.f, t - .06f), x0, y0); at(t, x1, y1);
                line(x0, y0, x1, y1, 1.8f * (1 - p) + .4f, fade(mix(acc[1], hex(0xFFFFFFFF), .4f * (1 - p)), 1 - p));
            }
        } else { // ring
            g->emit = 1;
            float r = 8 + 90 * ease(MG_EASE_OUT, p);
            border({b.x - r, b.y - r, r * 2, r * 2}, r, 5 * (1 - p) + .5f, fade(acc[1], 1 - p));
        }
    }
    g->emit = em;
}

} // namespace mg

using namespace mg;
extern "C" {

float mg_ease(int e, float t) { return ease(e, std::isfinite(t) ? t : 1); }

float mg_animate(const char* id, float target, float seconds, int easing) {
    if (!g || !std::isfinite(target)) return target;
    Tween& t = *tween(id, "tween");
    if (t.fresh || !g->animOn) { t.from = t.to = t.v = target; t.start = -1e6f; return target; }
    if (t.to != target) { t.from = t.v; t.to = target; t.start = g->time - g->dt; }
    float p = seconds > 0 ? (g->time - t.start) / seconds : 1;
    if (p < 1) { t.v = t.from + (t.to - t.from) * ease(easing, p); g->animating = true; } else t.v = t.to;
    return t.v;
}
float mg_spring(const char* id, float target, float stiffness, float damping) {
    if (!g || !std::isfinite(target)) return target;
    Tween& t = *tween(id, "spring");
    if (t.fresh || !g->animOn) { t.v = target; t.from = 0; return target; }
    stiffness = clampf(stiffness, 1, 2000); damping = clampf(damping, .5f, 200);
    // Small fixed steps keep a stiff spring stable at any frame rate.
    float left = g->dt;
    while (left > 0) {
        float h = std::min(left, 1.f / 480);
        t.from += ((target - t.v) * stiffness - t.from * damping) * h; // t.from holds the velocity
        t.v += t.from * h;
        left -= h;
    }
    if (!std::isfinite(t.v) || (fabsf(target - t.v) < 1e-3f * std::max(1.f, fabsf(target)) && fabsf(t.from) < 1e-2f * std::max(1.f, fabsf(target)))) { t.v = target; t.from = 0; }
    else g->animating = true;
    return t.v;
}
mg_color_t mg_animate_color(const char* id, mg_color_t target, float seconds, int easing) {
    if (!g) return target;
    Tween& t = *tween(id, "color");
    if (t.fresh || !g->animOn) { t.c0 = t.c1 = t.cv = target; t.start = -1e6f; return target; }
    if (t.c1 != target) { t.c0 = t.cv; t.c1 = target; t.start = g->time - g->dt; }
    float p = seconds > 0 ? (g->time - t.start) / seconds : 1;
    if (p < 1) { t.cv = unhex(mix(hex(t.c0), hex(t.c1), ease(easing, p))); g->animating = true; } else t.cv = t.c1;
    return t.cv;
}
float mg_loop(float seconds) {
    if (!g || !g->animOn || seconds <= 0) return 0;
    g->animating = true;
    return fmodf(g->time, seconds) / seconds;
}
float mg_pulse(float seconds) { return g && g->animOn ? .5f - .5f * cosf(mg_loop(seconds) * 2 * PI) : 0; }
float mg_keyframes(const float* keys, int count, float time, int easing) {
    if (!keys || count <= 0) return 0;
    if (!(time > keys[0])) return keys[1];
    for (int i = 1; i < count; i++) {
        float t0 = keys[i * 2 - 2], t1 = keys[i * 2];
        if (time < t1) return lerpf(keys[i * 2 - 1], keys[i * 2 + 1], ease(easing, t1 > t0 ? (time - t0) / (t1 - t0) : 1));
    }
    return keys[count * 2 - 1];
}

void mg_group_begin(float x, float y, float scale, float opacity) {
    Opening scope(Sc::Group);
    if (!g || !g->dl) return;
    g->groups.push_back({g->dl, g->dl->v.size(), x, y, scale, opacity, -1, 0, g->clips.back()});
}
void mg_group_begin_ex(float x, float y, float sx, float sy, float degrees, float opacity, float px, float py) {
    Opening scope(Sc::Group);
    if (!g || !g->dl) return;
    Group q{g->dl, g->dl->v.size(), 0, 0, 1, 1, -1, 0, g->clips.back()};
    auto ok = [](float v, float other) { return std::isfinite(v) ? clampf(v, -1e5f, 1e5f) : other; };
    q.turns = true; q.turn.dx = ok(x, 0); q.turn.dy = ok(y, 0); q.turn.sx = ok(sx, 1); q.turn.sy = ok(sy, 1); q.turn.angle = ok(degrees, 0); q.turn.alpha = ok(opacity, 1);
    q.px = ok(px, .5f); q.py = ok(py, .5f);
    g->groups.push_back(q);
}
void mg_motion_begin(const char* id, int kind, float seconds, float delay) {
    Opening scope(Sc::Group);
    if (!g || !g->dl) return;
    Tween& t = *tween(id, "motion");
    if (t.fresh || t.gap) t.start = g->time - g->dt; // shown for the first time, or again after it was hidden
    float p = !g->animOn || seconds <= 0 ? 1.f : clampf((g->time - t.start - delay) / seconds, 0, 1);
    g->groups.push_back({g->dl, g->dl->v.size(), 0, 0, 1, 1, kind, p, g->clips.back()});
}
void mg_group_end(void) {
    if (!close_scope(Sc::Group)) return;
    if (!g || g->groups.empty()) return;
    Group q = g->groups.back();
    if (q.dl != g->dl) return; // closed in another window: ignore
    g->groups.pop_back();
    if (q.motion >= 0) { motion(*q.dl, q.from, q.motion, q.t, q.clip); return; }
    float cx, cy;
    Rect box = q.box;
    bounds(*q.dl, q.from, cx, cy, q.turns && box.w <= 0 ? &box : nullptr);
    if (q.turns) transform(*q.dl, q.from, box.x + box.w * q.px, box.y + box.h * q.py, q.turn, q.clip);
    else transform(*q.dl, q.from, cx, cy, q.x, q.y, q.s, q.a, q.clip);
}
void mg_motion_end(void) { mg_group_end(); }
void mg_motion_replay(const char* id) { if (g) g->tweens[hash(hash_id(id ? id : ""), "motion")].used = -1; }
void mg_page_motion(int kind, float seconds, float stagger) {
    if (!g) return;
    g->follow &= ~FOLLOW_MOTION;
    g->pageMotion = seconds > 0 ? kind : -1; g->pageSeconds = seconds; g->pageStagger = std::max(0.f, stagger);
}

void mg_bloom(float strength, float radius) { if (g) { g->follow &= ~FOLLOW_GLOW; g->bloom = clampf(strength, 0, 4); g->bloomRadius = clampf(radius, 0, 1); } }
void mg_emission(float amount) { if (g) g->emit = amount < 0 ? -1 : std::min(amount, 1.f); }
void mg_item_effect(const char* effect, float strength) { if (g && g->dl) item_effect(effect, strength); }
void mg_burst(const char* kind, float x, float y) {
    if (!g || !kind) return;
    int k = !strcmp(kind, "confetti") ? 0 : !strcmp(kind, "sparks") ? 1 : !strcmp(kind, "ring") ? 2 : -1;
    if (k < 0 || !std::isfinite(x) || !std::isfinite(y)) return;
    if (g->bursts.size() >= 12) g->bursts.erase(g->bursts.begin());
    g->bursts.push_back({k, x * g->cz, y * g->cz, g->time, (int)g->bursts.size() * 7 + g->frame});
}
void mg_text_effect(const char* s, const char* effect, float size) {
    if (!g || g->lay.empty() || !s || !effect) return;
    if (size <= 0) size = M(MG_METRIC_FONT_SIZE);
    float w = text_w(s, nullptr, size, 1), t = g->animOn ? g->time : 0;
    Rect r = alloc(top().flow == Flow::H ? w : 0.f, size * 1.55f);
    r.x += std::max(0.f, r.w - w) * g->align;
    int kind = !strcmp(effect, "shimmer") ? 0 : !strcmp(effect, "wave") ? 1 : !strcmp(effect, "rainbow") ? 2 : !strcmp(effect, "type") ? 3 : !strcmp(effect, "gradient") ? 4 : -1;
    Col a = T(MG_COL_ACCENT), b = T(MG_COL_ACCENT2), base = T(MG_COL_TEXT);
    float x = r.x, em = g->emit;
    int limit = 1 << 30, i = 0;
    if (kind == 3) {
        Tween& q = *tween(s, "type");
        if (q.fresh || q.gap) q.start = g->time;
        limit = g->animOn ? (int)((g->time - q.start) * 28) : limit;
    }
    if (kind >= 0 && kind <= 2) g->effects = g->effects || g->animOn;
    for (const char *p = s, *e = s + strlen(s); p < e; i++) {
        const char* n = p;
        utf8(n, e);
        float cw = text_w(p, n, size, 1), u = w > 0 ? (x - r.x) / w : 0, y = r.cy();
        Col c = base;
        g->emit = em;
        if (kind == 0) { float d = u - (fmodf(t * .55f, 1.6f) - .3f); float k = expf(-d * d * 60); c = mix(mix(base, T(MG_COL_TEXT_DIM), .5f), mix(b, hex(0xFFFFFFFF), .4f), k); g->emit = k; }
        else if (kind == 1) { y += sinf(t * 4 - i * .55f) * size * .13f; c = mix(b, base, .35f); }
        else if (kind == 2) { float h = u - t * .25f; auto ch = [&](float o) { return .62f + .38f * cosf(2 * PI * (h + o)); }; c = {ch(0), ch(.67f), ch(.33f), 1}; g->emit = .6f; }
        else if (kind == 4) { c = mix(b, a, u); g->emit = .5f; }
        if (i >= limit) { rect({x + 1, r.cy() - size * .5f, 1.5f, size}, 0, b); g->animating = true; break; }
        text(x, y, size, 1, c, p, n);
        x += cw;
        p = n;
    }
    g->emit = em;
}
const char* mg_effect_name(int effect) { return g && effect > 0 && effect <= (int)g->customFx.size() ? g->customFx[(size_t)effect - 1].c_str() : ""; }
int mg_effect_register(const char* name, const char* code) {
    if (!g || !name || !*name || !code) return 0;
    int at = -1;
    for (size_t i = 0; i < g->customFx.size(); i++) if (g->customFx[i] == name) at = (int)i;
    int index = at < 0 ? (int)g->customFx.size() : at;
    if (index >= FX_PACK - 1) { g_error = "Too many effects"; return 0; }
    if (g->rd && !g->rd->effect(index, code, g_error)) return 0; // an earlier version of the effect keeps working
    if (at < 0) g->customFx.push_back(name);
    return 1;
}
}
