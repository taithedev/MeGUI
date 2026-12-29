// Written by tools~/port.mjs from src/shader.h of the cpp branch.

#define vec2 float2
#define vec3 float3
#define vec4 float4
#define mix lerp
#define fract frac
#define ATAN2(y, x) atan2(y, x)
#define MOD(x, y) ((x) - (y) * floor((x) / (y)))

float box(vec2 q, vec2 hs, float r) { vec2 d = abs(q) - hs + r; return min(max(d.x, d.y), 0.) + length(max(d, vec2(0., 0.))) - r; }
float seg(vec2 p, vec2 a, vec2 b) { vec2 pa = p - a, ba = b - a; float l = dot(ba, ba); return length(pa - ba * (l > 0. ? clamp(dot(pa, ba) / l, 0., 1.) : 0.)); }
float hash(vec2 p) { p = fract(p * vec2(123.34, 456.21)); p += dot(p, p + 45.32); return fract(p.x * p.y); }
// For whole numbers. Exact on every graphics card: with hash, some compilers get another value for the same corner of two neighboring cells.
float corner(vec2 p) { uint h = uint(int(p.x)) * 374761393u + uint(int(p.y)) * 668265263u; h = (h ^ (h >> 13)) * 1274126177u; h ^= h >> 16; return float(h & 65535u) / 65536.; }
float vnoise(vec2 p) {
    vec2 i = floor(p), f = fract(p); f = f * f * (3. - 2. * f);
    return mix(mix(corner(i), corner(i + vec2(1., 0.)), f.x), mix(corner(i + vec2(0., 1.)), corner(i + vec2(1., 1.)), f.x), f.y);
}
float fbm(vec2 p) { float v = 0., a = .5; for (int i = 0; i < 4; i++) { v += a * vnoise(p); p = p * 2.03 + 17.1; a *= .5; } return v; }
vec4 pre(vec4 c, float a) { a *= c.a; return vec4(c.rgb * a, a); }
#define BACK vC0.rgb
#define BACK2 vC1.rgb
#define ACCENT vC2.rgb
#define MOUSE vUV.yz
#define MUSIC vC1.a // what a custom effect hears: how loud it is, 0 to 1
#define HIT vC2.a // 1 when a key or a mouse button goes down, then it fades
#define PUSH vP.yz // how the app window moves, about -1 to 1
#if defined(MEGUI_PACK)
#include "MeGUIPacks.hlsl"
#elif !defined(MEGUI_EFFECT)
vec3 effect(vec2 uv, float aspect, float time) { return BACK; }
#else
vec3 effect(vec2 uv, float aspect, float time);
#endif

#ifndef MG_PACK
vec3 aurora(vec2 u, float t) {
    float w = fbm(u * 1.6 + vec2(t * .03, -t * .02));
    vec2 q = u + (w - .5) * .55;
    vec2 pa = q - vec2(.18 + .1 * sin(t * .13), .15), pb = q - vec2(.95, .6 + .12 * cos(t * .11)), pc = q - vec2(.5 + .15 * cos(t * .09), .75);
    float a = exp(-3.2 * dot(pa, pa)), b = exp(-4.5 * dot(pb, pb)), c = exp(-6. * dot(pc, pc));
    return mix(BACK, BACK2, clamp(a * .85 + b * .8, 0., 1.)) + (1. - BACK) * ACCENT * (c * .22 + b * .12);
}
vec3 silk(vec2 u, float t) {
    vec2 q = u * 2.6;
    for (int i = 1; i < 5; i++) q += vec2(.55, .42) * sin(q.yx * 1.25 + vec2(t * .16, t * .11) + float(i) * 1.7) / (float(i) * .55 + .4);
    float f = .5 + .5 * sin(q.x * 1.4 + q.y * 1.9), s = f * f * f; s *= s * f;
    return mix(BACK, BACK2, f * f * .85) + (1. - BACK) * ACCENT * s * .28;
}
vec3 eclipse(vec2 u, float asp, float t) {
    vec2 q = u - vec2(.5 * asp, .66);
    float r = .17, d = length(q) - r;
    vec3 c = BACK + BACK2 * exp(-5. * dot(q, q)) * .55;
    float rim = exp(-max(d, 0.) * 46.) * (.55 + .45 * smoothstep(-.12, .2, -q.y)), halo = exp(-max(d, 0.) * 7.) * .22;
    float band = exp(-abs(q.y - .02 + .1 * q.x * q.x) * 95.) * exp(-q.x * q.x * 7.) * (.85 + .15 * vnoise(vec2(q.x * 26. - t * .8, 3.)));
    c += ACCENT * (rim * .9 + halo);
    c *= mix(.012, 1., smoothstep(-.004, .003, d));
    return c + ACCENT * band * .8;
}
vec3 waves(vec2 u, float t) {
    vec3 c = mix(BACK, BACK2, u.y * .6);
    for (int i = 0; i < 5; i++) {
        float f = float(i);
        float y = .5 + .095 * f + .07 * sin(u.x * (2.2 + f * .45) + t * (.22 + .05 * f) + f * 1.3) + .022 * sin(u.x * 6. + t * .4 + f * 2.1);
        float d = u.y - y;
        c = mix(c, mix(BACK, ACCENT, .07 + .045 * f), clamp(d * 300. + .5, 0., 1.) * .6);
        c += (1. - BACK) * ACCENT * exp(-abs(d) * 220.) * (.3 + .08 * f) + (1. - BACK) * ACCENT * exp(-abs(d) * 26.) * .05;
    }
    return c;
}
vec3 grid(vec2 u, float asp, float t) {
    float h = .54, x = u.x - .5 * asp, v = u.y - h;
    vec3 c = mix(BACK, BACK2, clamp(u.y / h, 0., 1.) * .8);
    if (v > 0.) {
        float z = .3 / (v + .02), px = 1. / max(vRect.w, 1.);
        vec2 p = vec2(x * z * 2.2, z * 1.6 + t * .7), w = vec2(z * 2.2, .48 / ((v + .02) * (v + .02))) * px;
        vec2 l = abs(fract(p - .5) - .5);
        vec2 a = 1. - clamp((l - w * .6) / max(w, vec2(1e-4, 1e-4)), 0., 1.);
        a *= clamp(.5 / max(w * 3., vec2(1e-4, 1e-4)), 0., 1.);
        c = BACK + (1. - BACK) * ACCENT * max(a.x, a.y) * exp(-z * .16) * .9;
    }
    return c + (1. - BACK) * ACCENT * (exp(-abs(v) * 14.) * .3 + exp(-abs(v) * 420.) * .7);
}
vec3 nebula(vec2 u, float t) {
    vec2 q = u * 1.7;
    float a = fbm(q + vec2(t * .02, 0.)), b = fbm(q * 1.4 + a * 2.2 + vec2(0., t * .025)), n = fbm(q + b * 1.8);
    vec3 c = mix(BACK, BACK2, clamp(n * 1.3 - .2, 0., 1.)) + (1. - BACK) * ACCENT * (pow(clamp(b, 0., 1.), 3.) * .55 + pow(clamp(n, 0., 1.), 5.) * .8);
    vec2 cell = floor(u * 46.), f = fract(u * 46.) - .5;
    float s = corner(cell), tw = .6 + .4 * sin(t * (1. + s * 2.) + s * 40.);
    return c + step(.965, s) * tw * exp(-dot(f, f) * 90.) * .9;
}
// Broad ribbons laid over each other, like the wallpaper of a phone. Clear edges, so glass has something to bend.
vec3 flow(vec2 u, float asp, float t) {
    float x = u.x / max(asp, .1);
    vec3 warm = ACCENT.brg, c = mix(BACK2, BACK, clamp(u.y * 1.1, 0., 1.));
    for (int i = 0; i < 6; i++) {
        float f = float(i), y = -.06 + .19 * f + (.34 - x * .62) * (f < 3. ? 1. : -.8) + .11 * sin(x * (2.6 + f * .5) + f * 1.9 + t * .09) + .03 * sin(x * 7. - f * 2.3 + t * .13);
        float d = u.y - y;
        vec3 k = mix(MOD(f, 3.) < .5 ? ACCENT : MOD(f, 3.) < 1.5 ? mix(warm, BACK2, .25) : mix(ACCENT, BACK2, .6), warm, .35 * clamp(x + .2 * f - .7, 0., 1.));
        float lit = exp(-max(d, 0.) * (4.5 + f * .5));
        c = mix(c, mix(mix(c, BACK, .55), k, .12 + .88 * lit), clamp(d * vRect.w * .7 + .5, 0., 1.) * .92);
        float over = clamp(d * vRect.w * .7 + .5, 0., 1.);
        c *= 1. - .22 * exp(-max(-d, 0.) * 26.) * (1. - over);
        c += (1. - c) * .35 * exp(-max(d, 0.) * 150.) * over;
    }
    return c;
}
#endif

// vPos is measured as if nothing was turned. This is where p really is on the screen.
vec2 mgAt(vec2 p) {
    float a = float(((vCorners >> 4) & 15u) | ((vCorners >> 20) & 4080u)) * .0015339808;
    if (a <= 0.) return p;
    vec2 m = vRect.xy + vRect.zw * .5, q = p - m;
    return m + vec2(q.x * cos(a) - q.y * sin(a), q.x * sin(a) + q.y * cos(a));
}
// A clip with its ends swapped was made inside of what is turned, so it is turned too.
bool mgCut() {
    if (vClip.x > vClip.z) return vPos.x < vClip.z || vPos.y < vClip.w || vPos.x > vClip.x || vPos.y > vClip.y;
    vec2 p = mgAt(vPos);
    return p.x < vClip.x || p.y < vClip.y || p.x > vClip.z || p.y > vClip.w;
}
// The corner is a circle, or with smoothing a curve that bends in slowly, like the ones of macOS.
float mgBend(vec2 q, vec2 hs, float r) {
    float s = float((vCorners >> 17) & 127u) / 127.;
    if (r > 0.) s = min(s, max(min(hs.x, hs.y) / r - 1., 0.) / .45); // a side without room for the curve gets a round end, so a pill stays a pill
    if (s <= .001 || r <= 0.) return box(q, hs, r);
    r = min(r * (1. + .45 * s), min(hs.x, hs.y));
    float n = 2. + 1.6 * s;
    vec2 d = abs(q) - hs + r, e = max(d, vec2(0., 0.)) / r;
    return min(max(d.x, d.y), 0.) + pow(pow(e.x, n) + pow(e.y, n), 1. / n) * r - r;
}
// The radius of the corner nearest to q. four: 0, or a part of vP.x for each corner.
float mgCorner(vec2 q, float four) {
    int at = q.x < 0. ? (q.y < 0. ? 0 : 3) : (q.y < 0. ? 1 : 2);
    if (((vCorners >> uint(at)) & 1u) == 0u) return 0.;
    if (four <= 0.) return vP.x;
    return vP.x * float((int(four + .5) >> (at * 6)) & 63) / 63.;
}
#ifdef MG_PACK
// A pack of backgrounds.h draws only those: small enough to be made while the program runs.
void shade() {
    if (mgCut()) discard;
    vec2 hs = vRect.zw * .5, q = vPos - vRect.xy - hs;
    float m = clamp(.5 - mgBend(q, hs, mgCorner(q, 0.)), 0., 1.);
    if (m <= 0.) discard;
    vec3 e = effect((vPos - vRect.xy) / max(vRect.w, 1.), vRect.z / max(vRect.w, 1.), vUV.x);
    e += (hash(vPos + fract(uTime)) - .5) / 128.;
    oColor = pre(vec4(clamp(e, 0., 1.), vC0.a), m);
}
#else
// Distance to the edge of one sheet of glass, or of two that flow together.
float mgPane(vec2 p) {
    vec2 hs = vRect.zw * .5, q = p - vRect.xy - hs;
    float d = mgBend(q, hs, mgCorner(q, vP.z));
    if (vUV.z <= 0.) return d;
    vec2 ho = vUV.zw * .5;
    float o = mgBend(p - vUV.xy - ho, ho, min(vP.x, min(ho.x, ho.y))), h = clamp(.5 + .5 * (o - d) / vP.y, 0., 1.);
    return mix(o, d, h) - vP.y * h * (1. - h);
}
// What is seen through the glass at p. amount: 0 = clear, 1 = frosted. split: how far red and blue lie apart, each look takes one color of the rainbow between them.
vec3 mgThrough(vec2 p, vec2 split, float amount) {
    float r = min(amount * 1.6, 1.) * 9.;
    bool plain = dot(split, split) < .1;
    if (r < .3 && plain) return SHARP(mgAt(p));
    float turn = r < .3 ? 0. : fract(52.9829189 * fract(dot(floor(vPos), vec2(.06711056, .00583715)))) * 2.4;
    vec3 s = vec3(0., 0., 0.), w = vec3(0., 0., 0.);
    for (int i = 0; i < 18; i++) {
        float k = (float(i) + .5) / 18., a = float(i) * 2.399963 + turn, l = sqrt(k), v = fract(float(i) * .618034 + .3);
        vec3 g = plain ? vec3(1., 1., 1.) : vec3(clamp(v * 2. - .7, 0., 1.), 1. - abs(v * 2. - 1.), clamp(1.3 - v * 2., 0., 1.));
        g *= 1. - k * .7;
        s += SHARP(mgAt(p + vec2(cos(a), sin(a)) * l * r + split * (v * 2. - 1.))) * g; w += g;
    }
    return mix(s / w, BEHIND(mgAt(p)), smoothstep(.3, .95, amount));
}
// Light on the rim: a thin seam where the edge faces the light and one where the light leaves on the other side. In between it fades away.
float mgShine(vec2 n, float d, float depth, float angle) {
    float f = dot(n, vec2(cos(angle), sin(angle))), a = pow(abs(f), 7.) * (f > 0. ? 1. : .65), seam = clamp(1.5 - abs(d + .9), 0., 1.);
    return seam * (.07 + .93 * a) + exp(d / max(depth * .22, 1.)) * .25 * a;
}
void mgLiquid(int k) {
    float d = mgPane(vPos), m = clamp(.5 - d, 0., 1.);
    if (m <= 0.) discard;
    float half_ = max(min(vRect.z, vRect.w) * .5, 1.), depth = clamp(vC2.g * 128., 1., half_), little = clamp(half_ / (depth * 2.4), 0., 1.); // a small piece bends less, or it would show things twice
    vec2 n = vec2(mgPane(vPos + vec2(.75, 0.)) - mgPane(vPos - vec2(.75, 0.)), mgPane(vPos + vec2(0., .75)) - mgPane(vPos - vec2(0., .75)));
    float slope = length(n);
    n /= max(slope, 1e-3);
    float light = mgShine(n, d, depth, vC2.b * 6.2831853);
    if (k == 21) { oColor = vec4(1., 1., 1., 1.) * clamp(light, 0., 1.) * m * vC0.a; return; }
    // A slab with a rounded edge. Flat inside. Along the edge it bends so hard that what lies further in shows up there once more, the other way round.
    float t = 1. - clamp(-d / depth, 0., 1.), lens = t * t * sqrt(t) * vC1.r * depth * 2.1 * little * smoothstep(.2, 1.2, slope); // where two sides meet there is no slope to bend at
    vec3 c = mgThrough(vPos - n * lens, n * (lens * vC1.g * .22), vC2.r);
    float grey = dot(c, vec3(.2126, .7152, .0722));
    c = clamp(mix(vec3(grey, grey, grey), c, 1.35), 0., 1.);
    c = mix(c, vC0.rgb, vC0.a);
    c *= 1. - .16 * exp(d / max(depth * .35, 1.)) * vC1.b; // the edge is thicker, so it lets less light through
    if (vC2.a > 0.) { vec2 q = (vPos - vUV.xy) / max(vRect.w * .9, 1.); c += (1. - c) * exp(-dot(q, q) * 2.) * vC2.a * .45; } // it lights up under the finger
    c += (mix(c, vec3(1., 1., 1.), .75) + .1 - c * .9) * light * vC1.b;
    c += (hash(vPos) - .5) * .008;
    oColor = vec4(clamp(c, 0., 1.), 1.) * m * vC1.a;
}
// Figures in a box from -1 to 1. vUV.x: 0 ellipse, 1 heart, 2 cross, from 3 on the points of a star. vUV.y: how far in the inner points are, or how thick it is.
float mgFigure(vec2 p) {
    if (vUV.x < .5) { float l = length(p); return vUV.y < 1. ? max(l - 1., vUV.y - l) : l - 1.; }
    if (vUV.x < 1.5) {
        p = vec2(abs(p.x) * .60355, (1. - p.y) * .55178);
        if (p.x + p.y > 1.) return length(p - vec2(.25, .75)) - .353553;
        vec2 a = p - vec2(0., 1.), b = p - .5 * max(p.x + p.y, 0.);
        return sqrt(min(dot(a, a), dot(b, b))) * (p.x < p.y ? -1. : 1.);
    }
    if (vUV.x < 2.5) { p = abs(p); return min(box(p, vec2(1., vUV.y), 0.), box(p, vec2(vUV.y, 1.), 0.)); }
    float an = 3.14159265 / vUV.x, bn = MOD(ATAN2(p.x, -p.y) + an, 2. * an) - an;
    vec2 w = length(p) * vec2(abs(sin(bn)), cos(bn)) - vec2(0., 1.), e = vUV.y * vec2(sin(an), cos(an)) - vec2(0., 1.);
    return length(w - e * clamp(dot(w, e) / dot(e, e), 0., 1.)) * (e.x * w.y - e.y * w.x < 0. ? -1. : 1.);
}
float mgFigurePx(vec2 q, vec2 hs) { // the same in pixels
    float r = min(vP.x / max(min(hs.x, hs.y), 1.), .9);
    vec2 s = 1. / (max(hs, vec2(1., 1.)) * (1. - r)), p = q * s;
    float d = mgFigure(p), x = mgFigure(p + vec2(s.x, 0.)) - mgFigure(p - vec2(s.x, 0.)), y = mgFigure(p + vec2(0., s.y)) - mgFigure(p - vec2(0., s.y));
    return d / max(length(vec2(x, y)) * .5, min(s.x, s.y) * .25) - r * min(hs.x, hs.y);
}
void shade() {
    if (mgCut()) discard;
    int k = int(vP.w + .5);
    if (k == 1) {
        float v;
        vec2 lo = min(vUV.xy, vUV.zw), hi = max(vUV.xy, vUV.zw);
        if ((vCorners & 4278190320u) == 0u && abs(vRect.z - (hi.x - lo.x)) < .01 && abs(vRect.w - (hi.y - lo.y)) < .01) v = ATLAS(vTex / 2048.);
        else { // turned or stretched: between four texels, never those of another letter
            vec2 t = vTex - .5, f = fract(t), a = floor(t) + .5, b = a + 1.;
            #define MG_TEXEL(x_, y_) ((x_) < lo.x || (y_) < lo.y || (x_) > hi.x || (y_) > hi.y ? 0. : ATLAS(vec2(x_, y_) / 2048.))
            v = mix(mix(MG_TEXEL(a.x, a.y), MG_TEXEL(b.x, a.y), f.x), mix(MG_TEXEL(a.x, b.y), MG_TEXEL(b.x, b.y), f.x), f.y);
        }
        oColor = pre(vC0, pow(max(v, 0.), .88));
        return;
    }
    vec2 hs = vRect.zw * .5, q = vPos - vRect.xy - hs, u = (vPos - vRect.xy) / max(vRect.zw, vec2(1e-4, 1e-4));
    if (k == 2) { oColor = pre(vC0, clamp(vP.x + .5 - seg(vPos, vUV.xy, vUV.zw), 0., 1.)); return; }
    if (k == 3) {
        float mid = (vUV.x + vUV.y) * .5, ap = (vUV.y - vUV.x) * .5;
        float cm = cos(mid), sm = sin(mid);
        vec2 p = vec2(-q.x * sm + q.y * cm, q.x * cm + q.y * sm);
        float side = p.x; p.x = abs(p.x);
        vec2 sc = vec2(sin(ap), cos(ap));
        float ad = (sc.y * p.x > sc.x * p.y ? length(p - sc * vP.x) : abs(length(p) - vP.x)) - vP.y;
        float t = clamp(.5 + ATAN2(side, p.y) / max(2. * ap, 1e-4), 0., 1.);
        oColor = pre(mix(vC0, vC1, t), clamp(.5 - ad, 0., 1.));
        return;
    }
    if (k == 10) {
        float y = mix(vUV.x, vUV.y, clamp(u.x, 0., 1.)), t = clamp((vPos.y - vUV.z) / max(vUV.w - vUV.z, 1.), 0., 1.);
        oColor = pre(mix(vC0, vC1, t), clamp(vPos.y - y + .5, 0., 1.));
        return;
    }
    if (k == 20 || k == 21) { mgLiquid(k); return; }
    if (k == 24) {
        float d = mgFigurePx(q, hs);
        if (vP.z > 0.) { float x = clamp(d / (4. * vP.z) + .5, 0., 1.), a = 1. - x * x * (3. - 2. * x); oColor = pre(vC0, min(a * a * 1.25, 1.)); return; }
        float m = clamp(.5 - d, 0., 1.), an = vUV.z * 6.2831853;
        vec2 way = vec2(cos(an), sin(an));
        vec4 c = mix(vC0, vC1, clamp(dot(u - .5, way) / (abs(way.x) + abs(way.y)) + .5, 0., 1.));
        c.rgb *= c.a;
        if (vP.y > 0.) { float e = vC2.a * (1. - clamp(.5 - (d + vP.y), 0., 1.)); c = vec4(vC2.rgb * e, e) + c * (1. - e); }
        oColor = c * m;
        return;
    }
    float d = mgBend(q, hs, mgCorner(q, k == 4 ? vUV.y : (k == 0 || k == 7 || k == 8 || k == 22) ? vP.z : 0.));
    if (k == 4) {
        float s = vP.z, x = clamp(d / (2. * s) * .5 + .5, 0., 1.);
        float a = 1. - x * x * (3. - 2. * x);
        a *= a * 1.25;
        if (vUV.x > .5) a *= clamp(d + .5, 0., 1.);
        oColor = pre(vC0, min(a, 1.));
        return;
    }
    float m = clamp(.5 - d, 0., 1.);
    if (k == 22) { oColor = vec4(m, m, m, m); return; }
    if (m <= 0.) discard;
    vec4 c = vC0;
    if (k == 0) {
        c = mix(vC0, vC1, clamp(dot(u, vUV.xy), 0., 1.));
        c.rgb *= c.a;
        if (vP.y > 0.) {
            float e = vC2.a * (1. - clamp(.5 - (d + vP.y), 0., 1.));
            c = vec4(vC2.rgb * e, e) + c * (1. - e);
        }
        if (vUV.x + vUV.y > 0.) c.rgb += (hash(vPos) - .5) / 255. * c.a; // hides gradient banding
        oColor = c * m;
        return;
    }
    if (k == 8) {
        // vC0 carries the tint and window opacity; the panel itself is opaque once it has faded in.
        c = vec4(mix(BEHIND(mgAt(vPos)), vC0.rgb, vC0.a), 1.);
        c.rgb += (hash(vPos) - .5) * .012;
        oColor = c * m * vC1.a;
        return;
    }
    if (k == 18) {
        // A band of light around the edge, brightest at one angle that travels.
        float edge = clamp(vP.y * .5 + .5 - abs(d + vP.y * .5), 0., 1.);
        float a = fract(ATAN2(q.y, q.x) / 6.2831853 - vUV.x), v = max(exp(-a * 5.), exp(-(1. - a) * 22.));
        oColor = pre(mix(vC1, vC0, v), edge * (vUV.y + (1. - vUV.y) * v));
        return;
    }
    if (k == 19) {
        float a = (u.x * hs.x * 2. + u.y * hs.y) - vUV.x, g = exp(-a * a / max(vP.z * vP.z, 1.));
        oColor = pre(vC0, g * m);
        return;
    }
    if (k == 5) c = vec4(mix(vec3(1., 1., 1.), vC0.rgb, clamp(u.x, 0., 1.)) * (1. - clamp(u.y, 0., 1.)), vC0.a);
    else if (k == 6) c = vec4(clamp(abs(MOD(u.x * 6. + vec3(0., 4., 2.), 6.) - 3.) - 1., 0., 1.), vC0.a);
    else if (k == 7) { c = IMAGE(u); c = vec4(c.rgb, c.a * vC0.a); }
    else if (k == 9) { vec2 g = floor((vPos - vRect.xy) / max(vP.z, 1.)); float v = MOD(g.x + g.y, 2.) < .5 ? .75 : .5; c = vec4(v, v, v, vC0.a); }
    else {
        vec2 a = (vPos - vRect.xy) / max(vRect.w, 1.);
        float asp = vRect.z / max(vRect.w, 1.);
        vec3 e;
        if (k == 11) e = aurora(vec2(a.x / asp, a.y), vUV.x);
        else if (k == 12) e = silk(a, vUV.x);
        else if (k == 13) e = eclipse(a, asp, vUV.x);
        else if (k == 14) e = waves(a, vUV.x);
        else if (k == 15) e = grid(a, asp, vUV.x);
        else if (k == 16) e = nebula(a, vUV.x);
        else if (k == 23) e = flow(a, asp, vUV.x);
        else e = effect(a, asp, vUV.x);
        e += (hash(vPos + fract(uTime)) - .5) / 128.;
        c = vec4(clamp(e, 0., 1.), vC0.a);
    }
    oColor = pre(c, m);
}
#endif
// A mask around several shapes, see mask_from. vHow: bits 0-3 the shape, 4-9 how round, 10-13 the sides that fade, 14-19 how far, 20 it is turned with its shape, 31 there is one.
float mgMask() {
    vec2 p = ((vHow >> 20) & 1u) != 0u ? vPos : mgAt(vPos), hs = max(vMask.zw * .5, vec2(.5, .5)), q = p - vMask.xy - hs, n = q / hs;
    int shape = int(vHow & 15u);
    float soft = float((vHow >> 4) & 63u) / 63., small_ = min(hs.x, hs.y), d = -1.;
    if (shape == 1) d = box(q, hs, soft * small_);
    else if (shape == 2) { float k = length(n); d = (k - 1.) * small_ * mix(1., .5, soft); }
    else if (shape == 3) d = (abs(n.x) + abs(n.y) - 1.) * small_ * .7;
    else if (shape == 4) { vec2 h = abs(q) / small_; d = (max(h.x * .866 + h.y * .5, h.y) - .98) * small_; }
    else if (shape == 5) { // folded five times, then the distance to one side
        vec2 h = vec2(abs(q.x), -q.y) / small_, k = vec2(.809017, -.587785), g = vec2(-k.x, k.y);
        h -= 2. * max(dot(k, h), 0.) * k; h -= 2. * max(dot(g, h), 0.) * g;
        h.x = abs(h.x); h.y -= 1.;
        vec2 e = mix(.38, .8, soft) * vec2(-k.y, k.x) - vec2(0., 1.);
        d = length(h - e * clamp(dot(h, e) / dot(e, e), 0., 1.)) * (h.y * e.x - h.x * e.y < 0. ? -1. : 1.) * small_;
    }
    else if (shape == 6) { vec2 h = vec2(abs(q.x), .22 * small_ - q.y) / small_ * 1.12; float s = h.y - .62 * sqrt(max(h.x, 0.)); d = (sqrt(h.x * h.x + s * s) - .78) * small_ * .8; }
    else if (shape == 7) d = (abs(q.x + q.y * mix(.15, .6, soft)) - (hs.x - hs.y * mix(.15, .6, soft))) * .9;
    else if (shape == 8) { vec2 h = vec2(q.x, min(q.y + hs.y - hs.x, 0.)); d = q.y + hs.y < hs.x ? length(h) - hs.x : abs(q.x) - hs.x; }
    else if (shape == 9) { float r = .16 * small_ + .18 * small_ * soft; d = max(box(q, hs, .12 * small_), r - length(vec2(hs.x - abs(q.x), q.y))); }
    float m = clamp(.5 - d, 0., 1.);
    uint side = (vHow >> 10) & 15u;
    if (side != 0u) {
        vec2 u = (p - vMask.xy) / max(vMask.zw, vec2(1., 1.));
        float far = max(float((vHow >> 14) & 63u) / 63., .01), f = 1.;
        if ((side & 1u) != 0u) f *= clamp(u.x / far, 0., 1.);
        if ((side & 2u) != 0u) f *= clamp(u.y / far, 0., 1.);
        if ((side & 4u) != 0u) f *= clamp((1. - u.x) / far, 0., 1.);
        if ((side & 8u) != 0u) f *= clamp((1. - u.y) / far, 0., 1.);
        m *= f * f * (3. - 2. * f);
    }
    return m;
}
// In the bloom pass every primitive is drawn again: glowing ones in color, the rest in black, so they still cover what is behind.
void emission() {
    if (vHow != 0u) oColor *= mgMask();
    if (uEmit < .5) return;
    float e = float((vCorners >> 8) & 255u) / 255.;
    // Labels and knobs are left out, or they would cut holes in the glow of the shape they sit on.
    if (e <= 0. && (vCorners & 65536u) != 0u) { oColor = vec4(0., 0., 0., 0.); return; }
    int k = int(vP.w + .5);
    if (k >= 11 && k <= 17) e *= smoothstep(.45, 1., max(oColor.r, max(oColor.g, oColor.b))) * .6;
    oColor.rgb *= e;
}
