// Written by tools~/port.mjs from src/backgrounds.h of the cpp branch.
#define MG_PACK
#define TWIN mix(ACCENT, ACCENT.brg, .6)
// k laid over c: as light on a dark theme, as color on a light one.
vec3 ink(vec3 c, vec3 k, float v) {
    float day = smoothstep(.4, .6, dot(BACK, vec3(.299, .587, .114)));
    v = max(v, 0.);
    return mix(c + (1. - c) * k * v, mix(c, k, min(v, 1.) * .5), day);
}
// c made darker, k = what is left of it. A light theme gets a little of its accent instead of turning gray.
vec3 dim(vec3 c, float k) { return mix(c * k, mix(c, mix(BACK2, ACCENT, .3), 1. - k), smoothstep(.4, .6, dot(BACK, vec3(.299, .587, .114)))); }
vec3 base(vec2 u) { return mix(BACK, BACK2, clamp(u.y, 0., 1.) * .55); }
vec2 turn(vec2 p, float r) { float c = cos(r), s = sin(r); return vec2(c * p.x - s * p.y, s * p.x + c * p.y); }
vec2 spot(vec2 cell) { return vec2(corner(cell), corner(cell + vec2(57., 113.))); }
vec3 rainbow(float h) { return clamp(abs(MOD(h * 6. + vec3(0., 4., 2.), 6.) - 3.) - 1., 0., 1.); }
float sq(float x) { return x * x; }
float cover(float d) { return clamp(.5 - d * vRect.w, 0., 1.); }
float sky(vec2 u, float n, float t) {
    vec2 c = floor(u * n), f = fract(u * n) - .5, s = (spot(c) - .5) * .7;
    float k = corner(c + vec2(31., 17.));
    return step(.8, k) * exp(-dot(f - s, f - s) * 160.) * (.55 + .45 * sin(t * (1. + k * 2.) + k * 90.));
}
#if MEGUI_PACK == 0

vec3 fx_galaxy(vec2 u, float a, float t) {
    vec2 q = turn(u - vec2(.5 * a, .5), -.35); q.y *= 1.9;
    float r = length(q), g = ATAN2(q.y, q.x);
    float arm = .5 + .5 * cos(2. * g - log(r + .03) * 5.5 - t * .12);
    float n = fbm(turn(q, t * .02 - r * 2.) * 9.);
    vec3 c = ink(base(u), mix(ACCENT, TWIN, clamp(r * 1.8, 0., 1.)), pow(arm, 2.5) * exp(-r * 3.4) * (.35 + n * 1.3));
    c = ink(c, mix(ACCENT, vec3(1., 1., 1.), .6), exp(-r * r * 90.) * .9 + exp(-r * 7.) * .3);
    return ink(c, vec3(1., 1., 1.), sky(u, 38., t) * .8);
}
vec3 fx_blackhole(vec2 u, float a, float t) {
    vec2 q = u - vec2(.5 * a, .52);
    float r = length(q), bend = .035 / max(r, .05);
    vec2 d = vec2(q.x, q.y * 4.2);
    float e = length(d);
    vec3 c = ink(BACK, vec3(1., 1., 1.), sky(u + q * bend * 3., 34., t) * .7);
    float swirl = .45 + .8 * fbm(turn(d, t * .5 + 1.2 / max(e, .1)) * 7.);
    float disk = smoothstep(.2, .3, e) * exp(-max(e - .28, 0.) * 5.) * swirl, side = 1.1 - q.x * 1.3;
    float hole = smoothstep(.142, .15, r);
    c = ink(c, ACCENT, disk * side * (q.y < 0. ? hole : 1.));
    c = mix(c, BACK * .15, (1. - hole) * (1. - clamp(disk * side * step(0., q.y), 0., 1.)));
    c = ink(c, mix(ACCENT, vec3(1., 1., 1.), .5), exp(-abs(r - .162) * 130.) * .9);
    return ink(c, TWIN, exp(-abs(r - .2) * 14.) * .18);
}
vec3 fx_warp(vec2 u, float a, float t) {
    vec2 q = u - vec2(.5 * a, .5);
    float r = length(q), g = ATAN2(q.y, q.x) / 6.2831853 + .5, v = 0.;
    for (int i = 0; i < 3; i++) {
        float n = 70. + 40. * float(i), k = floor(g * n), h = corner(vec2(MOD(k, n), float(i) * 7.));
        float z = fract(h * 13. - t * (.12 + .1 * h) + .25 / max(r, .03) * .12), w = abs(fract(g * n) - .5);
        v += step(.55, h) * smoothstep(.12 , .0, w) * pow(1. - z, 7.) * smoothstep(.02, .45, r);
    }
    vec3 c = ink(BACK, BACK2, exp(-r * 2.5) * .8);
    return ink(ink(c, mix(ACCENT, vec3(1., 1., 1.), .35), v), ACCENT, exp(-r * 9.) * .4);
}
vec3 fx_meteors(vec2 u, float a, float t) {
    vec3 c = ink(base(u), vec3(1., 1., 1.), sky(u, 36., t) * .6);
    vec2 q = turn(u, .62);
    for (int i = 0; i < 7; i++) {
        float f = float(i), s = t * (.16 + .03 * f) + f * .37, k = floor(s), p = fract(s);
        float y = (corner(vec2(k, f)) - .5) * (1. + a) * 1.1, x = -.7 + p * (a + 2.4);
        vec2 d = q - vec2(x, y);
        float tail = d.x < 0. ? exp(d.x * 5.) : exp(-d.x * 300.);
        c = ink(c, mix(ACCENT, vec3(1., 1., 1.), exp(-abs(d.x) * 22.)), tail * exp(-abs(d.y) * 380.) * 1.1 + exp(-dot(d, d) * 5000.));
    }
    return c;
}
vec3 fx_comet(vec2 u, float a, float t) {
    vec3 c = ink(base(u), vec3(1., 1., 1.), sky(u, 40., t) * .7);
    vec2 h = vec2(a * (.68 + .04 * sin(t * .13)), .36 + .03 * cos(t * .17)), q = turn(u - h, -2.62);
    float x = max(q.x, 0.), n = fbm(vec2(x * 5. - t * .5, q.y * 22.)), w = .012 + x * .19;
    float tail = exp(-x * 2.1) * exp(-q.y * q.y / (w * w)) * smoothstep(-.01, .02, q.x);
    c = ink(c, ACCENT, tail * (.35 + n));
    c = ink(c, TWIN, exp(-x * 3.4) * exp(-sq(abs(q.y - x * .22) / (w * .5))) * smoothstep(-.01, .02, q.x) * .5);
    float r = length(u - h);
    return ink(c, mix(ACCENT, vec3(1., 1., 1.), .75), exp(-r * 70.) + exp(-r * 13.) * .35);
}
vec3 fx_planet(vec2 u, float a, float t) {
    vec2 q = u - vec2(.72 * a, .6);
    float R = .3, r = length(q);
    vec3 c = ink(base(u), vec3(1., 1., 1.), sky(u, 36., t) * .7);
    vec2 k = turn(q, .42); k.y *= 3.8;
    float e = length(k), ring = smoothstep(.38, .4, e) * smoothstep(.6, .57, e) * (.45 + .55 * vnoise(vec2(e * 90., 2.)));
    if (k.y < 0.) c = ink(c, TWIN, ring * .55);
    if (r < R) {
        float z = sqrt(max(R * R - r * r, 0.)) / R;
        float sun = clamp(dot(vec3(q / R, z), vec3(-.62, -.5, .6)), 0., 1.), band = fbm(vec2(k.y * 5., k.x * 1.5 + t * .03) * vec2(2.2, 1.));
        c = mix(c, mix(BACK * .3, mix(ACCENT, TWIN, band), sun * .85 + .04), cover(r - R));
    }
    c = ink(c, ACCENT, exp(-abs(r - R) * 26.) * .4 * clamp(.5 - (q.x + q.y) * 1.6, 0., 1.));
    if (k.y >= 0.) c = ink(c, TWIN, ring * .7);
    return c;
}
vec3 fx_constellation(vec2 u, float a, float t) {
    vec3 c = ink(base(u), vec3(1., 1., 1.), sky(u, 44., t) * .4);
    vec2 g = u * 6., b = floor(g);
    vec2 o = b + .5 + (spot(b) - .5) * .8;
    for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) {
        vec2 k = b + vec2(float(x), float(y)), p = k + .5 + (spot(k) - .5) * .8, r = k + vec2(1., 0.), d = k + vec2(0., 1.);
        r = r + .5 + (spot(r) - .5) * .8; d = d + .5 + (spot(d) - .5) * .8;
        float h = corner(k + 9.), l = 0.;
        if (h > .35) l = max(l, exp(-seg(g, p, r) * 80.) * smoothstep(1.6, .7, distance(p, r)));
        if (h < .6) l = max(l, exp(-seg(g, p, d) * 80.) * smoothstep(1.6, .7, distance(p, d)));
        c = ink(c, ACCENT, l * .4);
        float s = dot(g - p, g - p), tw = .65 + .35 * sin(t * (.6 + h) + h * 40.);
        c = ink(c, mix(ACCENT, vec3(1., 1., 1.), .6), (exp(-s * 700.) + exp(-s * 45.) * .25) * tw);
    }
    return ink(c, ACCENT, exp(-dot(g - o, g - o) * 6.) * .03);
}
vec3 fx_supernova(vec2 u, float a, float t) {
    vec2 q = u - vec2(.5 * a, .5);
    float r = length(q), n = fbm(q * 5. + vec2(t * .05, 0.)), m = fbm(q * 11. - vec2(0., t * .07) + n * 2.);
    float shell = exp(-sq((r - .29 - n * .13) * 11.)), wide = exp(-sq((r - .2 - m * .2) * 5.));
    vec3 c = ink(base(u), vec3(1., 1., 1.), sky(u, 40., t) * .6);
    c = ink(c, ACCENT, shell * (.3 + m * 1.2));
    c = ink(c, TWIN, wide * m * m * 1.3);
    float g = ATAN2(q.y, q.x), ray = pow(.5 + .5 * sin(g * 6.), 24.) + pow(.5 + .5 * sin(g * 6. + 3.1416), 60.) * .5;
    return ink(c, mix(ACCENT, vec3(1., 1., 1.), .7), exp(-r * 26.) + exp(-r * 9.) * (.2 + ray * .4) * (.9 + .1 * sin(t * 1.3)));
}
vec3 fx_wormhole(vec2 u, float a, float t) {
    vec2 q = u - vec2(.5 * a + .05 * sin(t * .3), .5 + .04 * cos(t * .23));
    float r = max(length(q), .01), z = .28 / r + t * .35;
    vec2 w = turn(q / r, z * .5);
    float n = fbm(vec2(w.x * 2.5 + 7., z * 1.4)) * .6 + fbm(vec2(w.y * 2.5 + 3., z * 1.4 + 5.)) * .6;
    float l = pow(clamp(n * 1.5 - .25, 0., 1.), 3.), deep = smoothstep(.02, .5, r);
    vec3 c = ink(mix(dim(BACK, .6), BACK2, deep * .5), mix(TWIN, ACCENT, deep), l * deep * 1.2);
    return ink(c, mix(ACCENT, vec3(1., 1., 1.), .6), exp(-r * 13.) * .8);
}
vec3 fx_moon(vec2 u, float a, float t) {
    vec2 q = u - vec2(.74 * a, .3);
    float R = .15, r = length(q);
    vec3 c = ink(base(u), vec3(1., 1., 1.), sky(u, 38., t) * .8), k = mix(mix(ACCENT, vec3(1., 1., 1.), .75), BACK2, .1);
    c = ink(c, ACCENT, exp(-max(r - R, 0.) * 6.) * .35);
    float m = fbm(q * 16. + 4.) * .7 + fbm(q * 40.) * .3;
    c = mix(c, mix(k, BACK2, clamp(m * 1.3 - .35, 0., 1.) * .6), cover(r - R));
    float veil = fbm(vec2(u.x * 2.2 - t * .025, u.y * 7.)) * smoothstep(.05, .5, u.y);
    return mix(c, mix(BACK2, ACCENT, .12), clamp(veil * 1.6 - .55, 0., 1.) * .75);
}
vec3 fx_sunburst(vec2 u, float a, float t) {
    vec2 q = u - vec2(.5 * a, 1.08);
    float r = length(q), g = ATAN2(q.y, q.x) * 14. / 3.1415927 + t * .12;
    float w = abs(fract(g) - .5) * 2., px = 14. / 3.1415927 / max(r * vRect.w, 1.);
    float ray = smoothstep(.5 - px * 1.5, .5 + px * 1.5, w);
    vec3 c = mix(base(u), mix(BACK, ACCENT, .22), ray * smoothstep(1.7, .1, r));
    return ink(c, ACCENT, exp(-r * 3.2) * .75);
}
vec3 fx_orbits(vec2 u, float a, float t) {
    vec2 q = turn(u - vec2(.5 * a, .5), -.22); q.y *= 1.75;
    float r = length(q);
    vec3 c = ink(base(u), vec3(1., 1., 1.), sky(u, 42., t) * .5);
    for (int i = 1; i < 7; i++) {
        float f = float(i), R = .06 + f * .085 + f * f * .004, g = t * .9 / (f * .7 + .6) + f * 2.4;
        float behind = ATAN2(q.y, q.x) - g, trail = fract(behind / 6.2831853);
        c = ink(c, ACCENT, exp(-abs(r - R) * 420.) * (.16 + .6 * pow(trail, 6.)));
        vec2 d = (q - vec2(cos(g), sin(g)) * R) * vec2(1., .5714);
        float s = .006 + .0035 * MOD(f * 1.7, 2.);
        c = mix(c, MOD(f, 2.) < .5 ? TWIN : ACCENT, cover(length(d) - s));
        c = ink(c, ACCENT, exp(-length(d) * 60.) * .3);
    }
    return ink(c, mix(ACCENT, vec3(1., 1., 1.), .5), exp(-r * 30.) + exp(-r * 8.) * .3);
}
vec3 fx_stardust(vec2 u, float a, float t) {
    float n = fbm(u * 2.2 + vec2(t * .015, 0.)), lane = exp(-sq((u.y - .5 + (u.x - .5 * a) * .35 + (n - .5) * .3) * 3.6));
    vec3 c = ink(base(u), mix(ACCENT, TWIN, n), lane * n * .55);
    for (int i = 0; i < 4; i++) {
        float f = float(i);
        c = ink(c, mix(vec3(1., 1., 1.), ACCENT, .25 * f), sky(u + vec2(t * .003 * (f + 1.), f * 3.3), 26. + f * 22., t) * (.35 + lane * .9) * (1. - f * .15));
    }
    return c;
}
vec3 fx_curtains(vec2 u, float a, float t) {
    vec3 c = ink(base(u), vec3(1., 1., 1.), sky(u, 40., t) * .5);
    for (int i = 0; i < 3; i++) {
        float f = float(i), x = u.x * (1.3 + f * .3) + f * 3.1;
        float y = .62 - .13 * f + .1 * sin(x * 2.1 + t * .16 + f) + .06 * sin(x * 4.7 - t * .11), d = y - u.y;
        float folds = .45 + .55 * vnoise(vec2(x * 13. + sin(t * .2 + u.y * 2.) * .8, f * 9. + t * .12));
        float v = d > 0. ? exp(-d * (4.2 + f)) : exp(d * 48.);
        c = ink(c, mix(ACCENT, TWIN, clamp(d * 2.8, 0., 1.)), v * folds * (.7 - .12 * f));
    }
    return c;
}
vec3 effect(vec2 uv, float aspect, float time) {
    int n = int(vUV.w + .5);
    if (n == 0) return fx_galaxy(uv, aspect, time);
    if (n == 1) return fx_blackhole(uv, aspect, time);
    if (n == 2) return fx_warp(uv, aspect, time);
    if (n == 3) return fx_meteors(uv, aspect, time);
    if (n == 4) return fx_comet(uv, aspect, time);
    if (n == 5) return fx_planet(uv, aspect, time);
    if (n == 6) return fx_constellation(uv, aspect, time);
    if (n == 7) return fx_supernova(uv, aspect, time);
    if (n == 8) return fx_wormhole(uv, aspect, time);
    if (n == 9) return fx_moon(uv, aspect, time);
    if (n == 10) return fx_sunburst(uv, aspect, time);
    if (n == 11) return fx_orbits(uv, aspect, time);
    if (n == 12) return fx_stardust(uv, aspect, time);
    if (n == 13) return fx_curtains(uv, aspect, time);
    return BACK;
}
#elif MEGUI_PACK == 1

vec3 fx_ocean(vec2 u, float a, float t) {
    float h = .42;
    vec2 sun = vec2(.5 * a, h - .1);
    vec3 c = ink(mix(BACK, BACK2, clamp(u.y / h, 0., 1.)), ACCENT, exp(-distance(u, sun) * 6.) * .55);
    c = mix(c, mix(ACCENT, vec3(1., 1., 1.), .35), cover(distance(u, sun) - .045) * .9);
    if (u.y > h) {
        float d = u.y - h, z = .12 / (d + .012);
        vec2 p = vec2((u.x - .5 * a) * z * 3., z * 5.);
        float w = vnoise(p * vec2(1., 1.6) + vec2(t * .3, t * .9)) + .5 * vnoise(p * vec2(2.4, 3.1) - vec2(t * .4, -t * 1.1));
        float glint = pow(clamp(w * .72, 0., 1.), 5.), path = exp(-sq((u.x - .5 * a) / (.05 + d * .55)));
        c = mix(BACK2, BACK, clamp(d * 1.9, 0., 1.));
        c = ink(c, ACCENT, w * .1 + glint * (.18 + path * 1.5));
    }
    return ink(c, ACCENT, exp(-abs(u.y - h) * 190.) * .35);
}
vec3 fx_clouds(vec2 u, float a, float t) {
    vec2 q = vec2(u.x * 1.5 - t * .025, u.y * 2.4);
    float n = fbm(q + fbm(q * 1.7 + t * .01) * .9), l = fbm(q + vec2(.12, .16) + fbm(q * 1.7 + t * .01) * .9);
    float d = smoothstep(.36, .72, n);
    vec3 c = mix(mix(BACK2, ACCENT, .1), BACK, u.y), k = mix(BACK2, mix(ACCENT, vec3(1., 1., 1.), .5), .3 + clamp((n - l) * 3.4, -.25, .55));
    return mix(c, k, d * .75);
}
vec3 fx_fog(vec2 u, float a, float t) {
    vec3 c = base(u);
    for (int i = 0; i < 4; i++) {
        float f = float(i), n = fbm(vec2(u.x * (1.1 + f * .4) - t * (.02 + .012 * f) + f * 5., u.y * (2.6 + f) + f * 2.));
        c = mix(c, mix(BACK2, ACCENT, .1 + .06 * f), smoothstep(.32, .85, n) * smoothstep(.05, .95, u.y + .1 * f) * .5);
    }
    return c;
}
vec3 fx_lightning(vec2 u, float a, float t) {
    float n = fbm(vec2(u.x * 1.6 - t * .03, u.y * 2.6)), v = 0., lit = 0.;
    for (int i = 0; i < 2; i++) {
        float f = float(i), s = t * .33 + f * .5, k = floor(s), p = fract(s), on = exp(-p * 9.) * (.7 + .3 * sin(p * 90.)) * step(.25, corner(vec2(k, f + 3.)));
        float x = a * (.15 + .7 * corner(vec2(k, f))) + (fbm(vec2(u.y * 4., k * 3. + f)) - .47) * .5 + (vnoise(vec2(u.y * 26., k)) - .5) * .045;
        float low = .55 + .4 * corner(vec2(k, 8.)), d = abs(u.x - x);
        v += on * exp(-d * 260.) * smoothstep(low, low - .1, u.y) * 1.6; lit += on * exp(-d * 3.) * (1. - u.y * .6);
    }
    vec3 c = mix(base(u), mix(BACK2, ACCENT, .08), smoothstep(.35, .8, n) * (1. - u.y * .7));
    c = ink(c, ACCENT, lit * (.12 + n * .5));
    return ink(c, mix(ACCENT, vec3(1., 1., 1.), .65), v);
}
vec3 fx_fire(vec2 u, float a, float t) {
    float y = 1. - u.y;
    vec2 q = vec2(u.x * 3.2, u.y * 2.1 + t * .55);
    float n = fbm(q + vec2(0., fbm(q * 1.9 + t * .3) * .9)), h = clamp(n * 1.55 - y * 1.15 + .12, 0., 1.);
    vec3 warm = mix(ACCENT, vec3(1., .34, .04), .86), c = mix(base(u), warm, clamp(h * h * 1.7, 0., 1.));
    c = mix(c, vec3(1., .82, .36), clamp(pow(h, 4.) * 1.5, 0., .95));
    vec2 e = vec2(u.x * 16. + sin(u.y * 9. + t) * .5, u.y * 9. + t * 1.4), b = floor(e), f = fract(e) - .5;
    return ink(c, warm, step(.93, corner(b)) * exp(-dot(f, f) * 90.) * smoothstep(0., .6, u.y));
}
vec3 fx_smoke(vec2 u, float a, float t) {
    vec2 q = vec2((u.x - .5 * a) * 1.8, u.y * 1.7 + t * .09);
    float n = fbm(q * 1.4 + vec2(fbm(q * 2.1), fbm(q * 2.1 + 9.)) * 1.7), m = fbm(q * 3. + n * 2.6);
    float v = smoothstep(.28, .8, n * .65 + m * .45);
    return mix(BACK, mix(BACK2, mix(ACCENT, vec3(.6, .6, .6), .45), v * .55), v * .85);
}
vec3 fx_bubbles(vec2 u, float a, float t) {
    vec3 c = base(u);
    for (int i = 0; i < 4; i++) {
        float f = float(i), n = 3. + f * 1.6;
        vec2 p = vec2(u.x * n + f * 3.7, u.y * n + t * (.12 + .05 * f)), b = floor(p);
        float h = corner(b + f * 31.), r = .13 + .2 * corner(b + 7.);
        vec2 q = fract(p) - .5 - vec2(sin(t * .5 + h * 30.) * .12, (corner(b + 3.) - .5) * .25);
        float d = length(q), in_ = clamp((r - d) * vRect.w / n + .5, 0., 1.);
        if (h > .45) {
            c = ink(c, mix(ACCENT, TWIN, h), in_ * (.05 + pow(clamp(d / r, 0., 1.), 5.) * .42));
            c = ink(c, vec3(1., 1., 1.), exp(-dot(q + r * .38, q + r * .38) * 900. / (n * r * 3.)) * in_ * .55);
        }
    }
    return c;
}
float leaf(vec2 q, float s) { q.y = abs(q.y); return length(q + vec2(0., s * .75)) - s * 1.25; }
vec3 fx_leaves(vec2 u, float a, float t) {
    vec3 c = base(u);
    for (int i = 0; i < 4; i++) {
        float f = float(i), n = 2.6 + f * 1.1;
        vec2 p = vec2(u.x * n + f * 2.3 + sin(t * .35 + f) * .3, u.y * n - t * (.2 + .06 * f)), b = floor(p);
        float h = corner(b + f * 17.);
        vec2 q = fract(p) - .5 - (spot(b) - .5) * .3;
        q.x += sin(t * .8 + h * 40.) * .08;
        q = turn(q, h * 6.28 + t * (h - .5) * 1.6); q.y /= .45 + .55 * abs(cos(t * .7 + h * 20.));
        float d = leaf(q, .15) * vRect.w / n, m = clamp(.5 - d, 0., 1.) * step(.42, h);
        float rib = exp(-abs(q.y) * 60.) * .35;
        c = mix(c, mix(mix(ACCENT, TWIN, corner(b + 5.)), BACK, .3 + .12 * f - rib), m * .75);
    }
    return c;
}
vec3 fx_sunset(vec2 u, float a, float t) {
    vec2 s = vec2(.5 * a, .6);
    float r = distance(u, s), h = .72;
    vec3 warm = mix(ACCENT, vec3(1., .42, .2), .8), c = mix(BACK, mix(BACK2, warm, .5), smoothstep(0., h, u.y));
    c = ink(c, warm, exp(-r * 4.) * .5);
    c = mix(c, mix(warm, vec3(1., .9, .6), .55), cover(r - .13));
    float n = fbm(vec2(u.x * 1.7 - t * .012, u.y * 13.));
    c = mix(c, mix(TWIN, BACK2, .5), smoothstep(.5, .72, n) * smoothstep(.1, .5, u.y) * .6);
    if (u.y > h) {
        float d = u.y - h, w = vnoise(vec2(u.x * 7. + t * .2, d * 90. - t * 1.2)), path = exp(-sq((u.x - s.x + (w - .5) * .1) / (.12 + d * .2)));
        c = ink(mix(mix(BACK2, warm, .2), BACK, clamp(d * 3.2, 0., 1.)), warm, path * smoothstep(.35, .7, w) * .8);
    }
    return c;
}
vec3 fx_mountains(vec2 u, float a, float t) {
    vec3 c = mix(BACK, mix(BACK2, ACCENT, .25), smoothstep(0., .8, u.y));
    float r = distance(u, vec2(.7 * a, .3));
    c = ink(c, mix(ACCENT, vec3(1., 1., 1.), .4), cover(r - .055) * .8 + exp(-r * 7.) * .3);
    for (int i = 0; i < 5; i++) {
        float f = float(i), x = u.x * (1.1 + f * .35) + f * 7.3 + t * .006 * (f + 1.);
        float y = .42 + f * .115 - (fbm(vec2(x * 1.6, f)) - .4) * (.42 - f * .045);
        vec3 k = mix(mix(BACK2, ACCENT, .3), dim(BACK, .75), .2 + f * .2);
        c = mix(c, mix(k, mix(BACK2, ACCENT, .3), clamp((u.y - y) * 1.6, 0., 1.) * .5), cover(y - u.y));
    }
    return c;
}
vec3 fx_dunes(vec2 u, float a, float t) {
    vec3 c = ink(base(u), ACCENT, exp(-distance(u, vec2(.3 * a, .22)) * 5.) * .4);
    for (int i = 0; i < 5; i++) {
        float f = float(i), x = u.x * (.9 + f * .25) + f * 2.7 + t * .01 * (f + 1.);
        float y = .38 + f * .13 + .075 * sin(x * 1.9 + f) + .035 * sin(x * 3.7 + f * 2.), s = .075 * 1.9 * cos(x * 1.9 + f) + .035 * 3.7 * cos(x * 3.7 + f * 2.), d = u.y - y;
        float grain = .5 + .5 * sin((d + s * .1) * 190. + sin(x * 9.) * 1.3 + t * .3);
        vec3 k = mix(BACK2, ACCENT, clamp(.2 + .09 * f - s * 1.3, .04, .6));
        c = mix(c, mix(k, BACK, clamp(d * 2.2, 0., .7)) + ACCENT * grain * .018, cover(-d));
    }
    return c;
}
vec3 fx_underwater(vec2 u, float a, float t) {
    vec3 c = mix(mix(BACK2, ACCENT, .28), BACK, smoothstep(0., 1., u.y));
    vec2 p = u * 5.; float v = 0.;
    for (int i = 0; i < 4; i++) { float f = float(i); p += vec2(sin(p.y * 1.3 + t * .4 + f), cos(p.x * 1.4 - t * .35 + f * 1.7)) * .55; v += 1. / (1. + 34. * abs(sin(p.x * .8) * cos(p.y * .8))); }
    c = ink(c, mix(ACCENT, vec3(1., 1., 1.), .3), v * .22 * exp(-u.y * 1.4));
    float g = (u.x - .3 * a) / (u.y + .55), ray = fbm(vec2(g * 5. + t * .05, t * .07));
    return ink(c, ACCENT, smoothstep(.42, .8, ray) * exp(-u.y * 1.9) * .5);
}
vec3 fx_ripples(vec2 u, float a, float t) {
    float v = 0.;
    for (int i = 0; i < 6; i++) {
        float f = float(i), s = t * .22 + f / 6., k = floor(s), p = fract(s);
        vec2 o = vec2(corner(vec2(k, f)) * a, corner(vec2(f, k + 40.)));
        float d = distance(u, o) - p * .62;
        v += sin(d * 95.) * exp(-abs(d) * 17.) * (1. - p) * smoothstep(0., .1, p);
    }
    vec3 c = mix(base(u), ACCENT, clamp(-v, 0., 1.) * .06);
    return ink(c, ACCENT, max(v, 0.) * .55);
}
vec3 fx_petals(vec2 u, float a, float t) {
    vec3 pink = mix(ACCENT, vec3(1., .62, .76), .65), c = ink(base(u), pink, exp(-distance(u, vec2(.1 * a, .05)) * 2.2) * .2);
    for (int i = 0; i < 5; i++) {
        float f = float(i), n = 3.4 + f * 1.3;
        vec2 p = vec2(u.x * n - t * (.12 + .03 * f) + f * 1.9, u.y * n - t * (.2 + .05 * f)), b = floor(p);
        float h = corner(b + f * 23.);
        vec2 q = fract(p) - .5 - (spot(b + 2.) - .5) * .4;
        q = turn(q, h * 6.28 + t * (h - .4)); q.y /= .5 + .5 * abs(sin(t * .9 + h * 30.));
        float d = length(q * vec2(1., 1.55)) - .115 + .05 * exp(-dot(q - vec2(.12, 0.), q - vec2(.12, 0.)) * 700.);
        c = mix(c, mix(pink, BACK, .08 + .13 * f - q.x), clamp(.5 - d * vRect.w / n, 0., 1.) * step(.5, h) * .85);
    }
    return c;
}
vec3 effect(vec2 uv, float aspect, float time) {
    int n = int(vUV.w + .5);
    if (n == 0) return fx_ocean(uv, aspect, time);
    if (n == 1) return fx_clouds(uv, aspect, time);
    if (n == 2) return fx_fog(uv, aspect, time);
    if (n == 3) return fx_lightning(uv, aspect, time);
    if (n == 4) return fx_fire(uv, aspect, time);
    if (n == 5) return fx_smoke(uv, aspect, time);
    if (n == 6) return fx_bubbles(uv, aspect, time);
    if (n == 7) return fx_leaves(uv, aspect, time);
    if (n == 8) return fx_sunset(uv, aspect, time);
    if (n == 9) return fx_mountains(uv, aspect, time);
    if (n == 10) return fx_dunes(uv, aspect, time);
    if (n == 11) return fx_underwater(uv, aspect, time);
    if (n == 12) return fx_ripples(uv, aspect, time);
    if (n == 13) return fx_petals(uv, aspect, time);
    return BACK;
}
#elif MEGUI_PACK == 2

// The distance to the edge of a hexagon of size 1 in x, and its cell in y, z.
vec3 hexa(vec2 p) {
    vec2 s = vec2(1., 1.7320508), a = p / s, ca = floor(a) + .5, cb = floor(a - .5) + 1.;
    vec2 qa = p - ca * s, qb = p - cb * s;
    bool first = dot(qa, qa) < dot(qb, qb);
    vec2 q = abs(first ? qa : qb), c = first ? ca * 2. : cb * 2. + 101.;
    return vec3(.5 - max(q.x, dot(q, s * .5)), c.x, c.y);
}
vec3 fx_hexagons(vec2 u, float a, float t) {
    vec3 h = hexa(u * 9.);
    float k = corner(floor(h.yz)), on = pow(.5 + .5 * sin(t * (.4 + k * .5) + k * 50.), 6.);
    float px = 9. / vRect.w, w = clamp((.045 - h.x) / px + .5, 0., 1.);
    vec3 c = ink(base(u), ACCENT, on * smoothstep(.0, .5, h.x) * .7 + on * .1);
    float m = exp(-dot(u - MOUSE, u - MOUSE) * 14.);
    return ink(c, ACCENT, w * (.13 + .4 * on + .6 * m));
}
vec3 fx_triangles(vec2 u, float a, float t) {
    vec2 p = u * 7.; p.x += p.y * .57735; p.y *= 1.1547;
    vec2 b = floor(p), f = fract(p);
    float up = step(f.x, f.y), k = corner(b * 2. + vec2(up, 0.)), g = fbm(b * .23 + vec2(t * .06, up * .2));
    float v = .5 + .5 * sin(k * 6.28 + t * .35);
    vec3 c = mix(BACK, mix(BACK2, ACCENT, .5), clamp(g * .9 + v * .25 - .15, 0., 1.) * .75);
    float e = min(min(f.x, f.y), min(min(1. - f.x, 1. - f.y), abs(f.x - f.y)));
    return ink(c, ACCENT, clamp(1. - e * vRect.w / 8., 0., 1.) * .16);
}
vec3 fx_voronoi(vec2 u, float a, float t) {
    vec2 p = u * 5.5, b = floor(p), f = fract(p), near_ = vec2(0., 0.), id = b;
    float d = 9., e = 9.;
    for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) {
        vec2 k = vec2(float(x), float(y)), o = k + .5 + .38 * sin(t * .35 + 6.2831 * spot(b + k)) - f;
        float r = dot(o, o); if (r < d) { d = r; near_ = o; id = b + k; }
    }
    for (int y = -2; y <= 2; y++) for (int x = -2; x <= 2; x++) {
        vec2 k = vec2(float(x), float(y)), o = k + .5 + .38 * sin(t * .35 + 6.2831 * spot(b + k)) - f, w = o - near_;
        if (dot(w, w) > .0001) e = min(e, dot(.5 * (o + near_), normalize(w)));
    }
    float h = corner(id + 5.);
    vec3 c = mix(BACK, mix(BACK2, mix(ACCENT, TWIN, h), .3), .25 + h * .55);
    c *= 1. - .25 * exp(-e * 9.);
    return ink(c, ACCENT, smoothstep(.035, .012, e) * .6 + exp(-e * 16.) * .1);
}
vec3 fx_cubes(vec2 u, float a, float t) {
    vec3 h = hexa(u * 6. + vec2(t * .04, 0.));
    vec2 p = u * 6. + vec2(t * .04, 0.), s = vec2(1., 1.7320508), k = (h.y > 50. ? (h.yz - 101.) * .5 : h.yz * .5) * s, q = p - k;
    float g = ATAN2(q.x, -q.y) / 6.2831853 + .5, side = floor(fract(g + 1. / 6. + .5) * 3.);
    float z = corner(floor(h.yz) + 3.), v = side < .5 ? .5 : side < 1.5 ? .28 : .12;
    vec3 c = mix(BACK, mix(BACK2, ACCENT, .55), v + (.5 + .5 * sin(t * .5 + z * 40.)) * .22);
    return ink(c, ACCENT, smoothstep(.03, 0., h.x) * .1);
}
vec3 fx_circles(vec2 u, float a, float t) {
    vec3 c = base(u);
    for (int i = 0; i < 3; i++) {
        float f = float(i);
        vec2 o = vec2(a * (.2 + .3 * f) + .12 * sin(t * .13 + f * 2.), .5 + .28 * cos(t * .17 + f * 2.6));
        float r = distance(u, o) * 13. - t * .25, w = abs(fract(r) - .5) * 2., px = 26. / vRect.w;
        c = ink(c, MOD(f, 2.) < .5 ? ACCENT : TWIN, smoothstep(px * 1.6, 0., w - .03) * .42 * exp(-distance(u, o) * 1.7));
    }
    return c;
}
vec3 fx_stripes(vec2 u, float a, float t) {
    float x = (u.x + u.y) * 7. - t * .22, k = floor(x), f = fract(x), px = 10. / vRect.w;
    float h = corner(vec2(MOD(k, 64.), 3.)), e = clamp(min(f, 1. - f) / px, 0., 1.);
    vec3 c = mix(BACK, mix(BACK2, ACCENT, .15 + h * .4), .2 + .6 * h);
    c = mix(BACK, c, e);
    return ink(c, ACCENT, exp(-f * 9.) * .16);
}
vec3 fx_checkers(vec2 u, float a, float t) {
    vec2 p = turn(u - vec2(.5 * a, .5), .3) * 7. + vec2(t * .12, t * .08), b = floor(p), f = abs(fract(p) - .5);
    float s = .5 + .5 * sin(t * .6 + (b.x + b.y) * .55), k = MOD(b.x + b.y, 2.), z = .3 + .2 * s, px = 7. / vRect.w;
    float m = clamp((z - max(f.x, f.y)) / px + .5, 0., 1.);
    return mix(base(u), k < .5 ? mix(BACK2, ACCENT, .16 + .2 * s) : mix(BACK, BACK2, .8), m * .85);
}
vec3 fx_mosaic(vec2 u, float a, float t) {
    vec2 p = u * 16., b = floor(p), f = abs(fract(p) - .5);
    float n = fbm(b * .13 + vec2(t * .07, -t * .04)), h = corner(b), v = clamp(n * 1.7 - .4 + (h - .5) * .25, 0., 1.), px = 16. / vRect.w;
    float m = clamp((.455 - max(f.x, f.y)) / px + .5, 0., 1.);
    vec3 c = mix(mix(BACK, BACK2, .5 + h * .3), mix(ACCENT, TWIN, h * .7), v * v * .75);
    return mix(BACK, c, m);
}
vec3 fx_kaleidoscope(vec2 u, float a, float t) {
    vec2 q = u - vec2(.5 * a, .5);
    float r = length(q), g = ATAN2(q.y, q.x) + t * .04, w = 6.2831853 / 8.;
    g = abs(MOD(g, w) - w * .5);
    vec2 p = vec2(cos(g), sin(g)) * r * 4.5; float v = 0.;
    for (int i = 0; i < 4; i++) { p = abs(p) - vec2(.62 + .1 * sin(t * .21), .42 + .1 * cos(t * .17)); p = turn(p, .7 + float(i) * .3); v += exp(-abs(p.x) * 13.) * .5; }
    vec3 c = ink(base(u), mix(ACCENT, TWIN, .5 + .5 * sin(r * 7. - t * .5)), v * .75 * exp(-r * .8));
    return ink(c, ACCENT, exp(-r * 6.) * .15);
}
vec3 fx_maze(vec2 u, float a, float t) {
    vec2 p = u * 9., b = floor(p), f = fract(p);
    if (corner(b) > .5) f.x = 1. - f.x;
    float d = min(abs(length(f) - .5), abs(length(f - 1.) - .5)), px = 9. / vRect.w, m = clamp((.085 - d) / px + .5, 0., 1.);
    float g = pow(.5 + .5 * sin((u.x - u.y) * 5. - t * .8), 5.);
    vec3 c = mix(base(u), mix(BACK2, ACCENT, .3), m * .7);
    return ink(c, ACCENT, m * g * .75 + exp(-d * 9.) * g * .12);
}
vec3 fx_weave(vec2 u, float a, float t) {
    vec2 p = turn(u, .7853982) * 11., b = floor(p), f = fract(p) - .5;
    bool over = MOD(b.x + b.y, 2.) < .5;
    float x = over ? f.x : f.y, y = over ? f.y : f.x, lit = sqrt(max(1. - x * x * 5.4, 0.)) * (.62 + .38 * cos(y * 3.1416));
    float g = .5 + .5 * sin(dot(b, vec2(.21, .33)) + t * .5), edge_ = smoothstep(.43, .4, abs(x));
    vec3 k = over ? mix(BACK2, ACCENT, .18 + .26 * g) : mix(BACK, BACK2, .85);
    return mix(dim(BACK, .7), k * (.45 + .6 * lit), edge_);
}
vec3 fx_halftone(vec2 u, float a, float t) {
    vec2 p = turn(u, .5235988) * 30., b = floor(p) + .5, q = turn(b / 30., -.5235988);
    float n = fbm(q * 2.1 + vec2(t * .05, t * .03)), s = clamp((n - .25) * 1.5 * (.35 + q.y * .9), 0., 1.) * .62, d = length(p - b) - s;
    return ink(base(u), mix(ACCENT, TWIN, clamp(q.x / a, 0., 1.)), clamp(.5 - d * vRect.w / 30., 0., 1.) * .55);
}
vec3 fx_contours(vec2 u, float a, float t) {
    vec2 q = u * 1.9 + vec2(t * .012, t * .008);
    float n = fbm(q + .4 * fbm(q * 1.3)), e = .002;
    float nx = fbm(q + vec2(e, 0.) + .4 * fbm((q + vec2(e, 0.)) * 1.3)), ny = fbm(q + vec2(0., e) + .4 * fbm((q + vec2(0., e)) * 1.3));
    float s = max(length(vec2(nx - n, ny - n)) / e * 1.9 / vRect.w, 1e-5), v = n * 17., l = abs(fract(v) - .5) / (s * 17.), big = MOD(floor(v), 5.) < .5 ? 1. : 0.;
    vec3 c = mix(BACK, BACK2, clamp(n * 1.5 - .3, 0., 1.) * .8);
    return ink(c, ACCENT, clamp(1.1 + big * .5 - l, 0., 1.) * (.28 + .4 * big));
}
vec3 fx_spiral(vec2 u, float a, float t) {
    vec2 q = u - vec2(.5 * a, .5);
    float r = max(length(q), .002), g = ATAN2(q.y, q.x), s = (g * 3. + log(r) * 9. - t * .7) / 6.2831853, w = abs(fract(s) - .5) * 2.;
    float px = 3. / max(r * vRect.w, 1.);
    vec3 c = mix(base(u), mix(BACK2, ACCENT, .35), smoothstep(.5 - px, .5 + px, w) * smoothstep(0., .12, r) * .55);
    return ink(c, ACCENT, exp(-abs(w - .5) * 14.) * .2 * smoothstep(0., .15, r));
}
vec3 effect(vec2 uv, float aspect, float time) {
    int n = int(vUV.w + .5);
    if (n == 0) return fx_hexagons(uv, aspect, time);
    if (n == 1) return fx_triangles(uv, aspect, time);
    if (n == 2) return fx_voronoi(uv, aspect, time);
    if (n == 3) return fx_cubes(uv, aspect, time);
    if (n == 4) return fx_circles(uv, aspect, time);
    if (n == 5) return fx_stripes(uv, aspect, time);
    if (n == 6) return fx_checkers(uv, aspect, time);
    if (n == 7) return fx_mosaic(uv, aspect, time);
    if (n == 8) return fx_kaleidoscope(uv, aspect, time);
    if (n == 9) return fx_maze(uv, aspect, time);
    if (n == 10) return fx_weave(uv, aspect, time);
    if (n == 11) return fx_halftone(uv, aspect, time);
    if (n == 12) return fx_contours(uv, aspect, time);
    if (n == 13) return fx_spiral(uv, aspect, time);
    return BACK;
}
#elif MEGUI_PACK == 3

vec3 fx_matrix(vec2 u, float a, float t) {
    vec2 p = vec2(u.x * 34., u.y * 24.), b = floor(p), f = fract(p);
    float h = corner(vec2(b.x, 1.)), z = fract(b.y / 24. * (.5 + h * .4) - t * (.09 + .13 * h) + h * 9.), v = pow(z, 5.);
    vec2 g = floor(f * vec2(5., 7.)); // a small sign of 3 by 5 dots
    float in_ = step(1., g.x) * step(g.x, 3.) * step(1., g.y) * step(g.y, 5.);
    float on = step(.48, corner(g + b * 11. + floor(t * (1.5 + h * 3.) + corner(b) * 9.) * 3.)) * in_;
    vec2 e = abs(fract(f * vec2(5., 7.)) - .5); on *= smoothstep(.5, .36, max(e.x, e.y));
    vec3 c = ink(BACK, BACK2, u.y * .3);
    return ink(c, mix(ACCENT, vec3(1., 1., 1.), smoothstep(.93, 1., z) * .75), on * (v + .05));
}
vec3 fx_circuit(vec2 u, float a, float t) {
    vec2 p = u * 11., b = floor(p), f = fract(p) - .5;
    float h = corner(b), d = 9., px = 11. / vRect.w;
    // Each side of a cell has a wire or not, and both neighbors agree on it.
    float r = step(.45, corner(b * 2. + vec2(1., 0.))), l = step(.45, corner(b * 2. - vec2(1., 0.))), o = step(.45, corner(b * 2. + vec2(0., 1.))), n = step(.45, corner(b * 2. - vec2(0., 1.)));
    if (r > .5) d = min(d, seg(f, vec2(0., 0.), vec2(.5, 0.)));
    if (l > .5) d = min(d, seg(f, vec2(0., 0.), vec2(-.5, 0.)));
    if (o > .5) d = min(d, seg(f, vec2(0., 0.), vec2(0., .5)));
    if (n > .5) d = min(d, seg(f, vec2(0., 0.), vec2(0., -.5)));
    float s = r + l + o + n, pad = abs(length(f) - .15) - .035;
    vec3 c = mix(base(u), mix(BACK2, ACCENT, .32), clamp((.032 - d) / px + .5, 0., 1.) * .8);
    if (s < 1.5 || h > .82) { c = mix(c, base(u), clamp((.13 - length(f)) / px + .5, 0., 1.)); c = mix(c, mix(BACK2, ACCENT, .5), clamp(.5 - pad / px, 0., 1.)); }
    float run = pow(.5 + .5 * sin((p.x + p.y) * .9 - t * 2.2 + floor(p.y - p.x) * .7), 24.);
    return ink(c, ACCENT, run * (clamp((.032 - d) / px + .5, 0., 1.) + exp(-d * 13.) * .3));
}
vec3 fx_scanlines(vec2 u, float a, float t) {
    vec2 q = u / vec2(a, 1.) - .5;
    float l = .5 + .5 * sin(u.y * min(vRect.w * .8, 900.)), roll = exp(-abs(fract(u.y - t * .07) - .5) * 9.), n = hash(floor(vPos * .5) + fract(t) * 91.);
    vec3 c = ink(base(u), ACCENT, fbm(u * 2. + t * .05) * .5 + roll * .34);
    c = mix(c, BACK, (1. - l) * .42);
    c = ink(c, ACCENT, n * .035);
    return dim(c, 1. - dot(q, q) * .75);
}
vec3 fx_radar(vec2 u, float a, float t) {
    vec2 q = u - vec2(.5 * a, .5);
    float r = length(q), g = ATAN2(q.y, q.x) / 6.2831853, s = fract(t * .11 - g), px = 1. / vRect.w, v = 0.;
    v += clamp(1. - (abs(fract(r * 8. + .5) - .5) / 8. - px * .3) / px, 0., 1.) * .28;
    v += (clamp(1. - abs(q.x) / px, 0., 1.) + clamp(1. - abs(q.y) / px, 0., 1.)) * .16;
    vec3 c = ink(base(u), ACCENT, (v + pow(1. - s, 7.) * .4) * smoothstep(.72, .6, r) + exp(-s * r * 900.) * .5 * step(r, .66));
    for (int i = 0; i < 6; i++) {
        float f = float(i), w = corner(vec2(f, 3.)), R = .12 + .45 * corner(vec2(f, 8.));
        float age = fract(t * .11 - w), d = distance(q, vec2(cos(w * 6.2831853), sin(w * 6.2831853)) * R);
        c = ink(c, mix(ACCENT, vec3(1., 1., 1.), .4), (exp(-d * d * 9000.) + exp(-d * 45.) * .3) * exp(-age * 5.));
    }
    return c;
}
vec3 fx_hologram(vec2 u, float a, float t) {
    float jump = step(.93, vnoise(vec2(t * 2.3, 4.))) * (vnoise(vec2(u.y * 30., floor(t * 14.))) - .5) * .05;
    vec2 q = u + vec2(jump, 0.);
    float x = q.x - .5 * a, w = .0;
    for (int i = 0; i < 5; i++) { float f = float(i), y = .3 + .1 * f + .06 * sin(x * 5. + t * .6 + f * 1.1) * cos(x * 2. - t * .3); w += exp(-abs(q.y - y) * 150.) * .5; }
    float col = exp(-sq(abs(fract(q.x * 9.) - .5) * 2. - 1.) * 700.), l = .7 + .3 * sin(q.y * 420. + t * 5.);
    vec3 c = ink(base(u), mix(ACCENT, TWIN, .5 + .5 * sin(q.y * 6. + t * .4)), (w + col * .1 + exp(-x * x * 2.5) * .16) * l);
    return ink(c, ACCENT, exp(-abs(fract(q.y - t * .09) - .5) * 60.) * .22);
}
vec3 fx_synthwave(vec2 u, float a, float t) {
    float h = .58, x = u.x - .5 * a, r = distance(u, vec2(.5 * a, .38)), px = 1. / vRect.w;
    vec3 c = ink(mix(BACK, BACK2, u.y / h), vec3(1., 1., 1.), sky(u, 38., t) * .5 * step(u.y, h));
    vec3 hot = mix(ACCENT, vec3(1., .25, .6), .4);
    c = ink(c, hot, exp(-max(r - .24, 0.) * 7.) * .35);
    float cut = smoothstep(0., .02, abs(fract(u.y * 21. - t * .12) - .5) - (u.y - .3) * .85);
    c = mix(c, mix(vec3(1., .78, .35), hot, clamp((u.y - .16) * 2.6, 0., 1.)), cover(r - .23) * (u.y < .33 ? 1. : cut) * step(u.y, h));
    if (u.y > h) {
        float d = u.y - h, z = .17 / (d + .012);
        vec2 p = vec2(x * z * 3.4, z * 2.6 + t * .8), w = vec2(z * 3.4, .44 / ((d + .012) * (d + .012))) * px, l = abs(fract(p - .5) - .5);
        vec2 g = (1. - clamp((l - w * .7) / max(w, vec2(1e-4, 1e-4)), 0., 1.)) * clamp(.45 / max(w * 3., vec2(1e-4, 1e-4)), 0., 1.);
        c = ink(mix(BACK2, BACK, clamp(d * 3., 0., 1.)), hot, max(g.x, g.y) * .9 * exp(-z * .1) + exp(-x * x * 7. - d * 6.) * .3);
    }
    return ink(c, hot, exp(-abs(u.y - h) * 120.) * .8);
}
vec3 fx_tunnel(vec2 u, float a, float t) {
    vec2 q = u - vec2(.5 * a + .06 * sin(t * .27), .5 + .05 * cos(t * .21));
    q = turn(q, t * .05);
    float m = max(abs(q.x), abs(q.y)), z = .22 / max(m, .004) + t * .55, px = 1. / vRect.w, k = floor(z), f = fract(z);
    float s = (abs(q.x) > abs(q.y) ? q.y : q.x) / max(m, .004), dz = .22 / max(m * m, 1e-5) * px, fade_ = smoothstep(.0, .3, m);
    float l = clamp(1.3 - min(f, 1. - f) / max(dz, 1e-4), 0., 1.) + clamp(1.3 - abs(fract(s * 2. + .5) - .5) / (2. * px / max(m, .004)), 0., 1.) * .5;
    float h = corner(vec2(k, floor(s * 2. + .5) + (q.x > q.y ? 11. : 0.) + (q.x > -q.y ? 23. : 0.)));
    vec3 c = mix(BACK, mix(BACK2, ACCENT, .3), step(.72, h) * fade_ * .8);
    return ink(ink(c, ACCENT, l * fade_ * .5), ACCENT, exp(-m * 16.) * .5);
}
vec3 fx_glitch(vec2 u, float a, float t) {
    float s = floor(t * 7.), row_ = floor(u.y * 26.), h = corner(vec2(row_, s)), g = step(.86, h) * (corner(vec2(s, row_ + 5.)) - .5) * .35;
    vec2 q = vec2(u.x + g, u.y);
    float n = fbm(q * 2.4 + vec2(t * .06, 0.)), r = fbm((q + vec2(.03, 0.)) * 2.4 + vec2(t * .06, 0.));
    vec3 c = mix(BACK, BACK2, n), k = mix(ACCENT, TWIN, step(.93, h));
    c = ink(c, ACCENT, smoothstep(.5, .8, n) * .4); c = ink(c, TWIN, smoothstep(.5, .8, r) * .3);
    vec2 b = vec2(floor(q.x * 9.), row_);
    return dim(ink(c, k, step(.955, corner(b + s * 3.)) * step(.5, corner(vec2(s, 2.))) * .55), .92 + .08 * sin(u.y * 500.));
}
float pulse_at(float x) { x = fract(x); return .035 * exp(-sq((x - .22) * 26.)) - .05 * exp(-sq((x - .365) * 75.)) + .27 * exp(-sq((x - .4) * 70.)) - .1 * exp(-sq((x - .44) * 70.)) + .055 * exp(-sq((x - .63) * 19.)); }
vec3 fx_heartbeat(vec2 u, float a, float t) {
    float px = 1. / vRect.w, x = u.x * 1.25, e = .0015, y = .52 - pulse_at(x), s = (pulse_at(x + e) - pulse_at(x - e)) / (2. * e) * 1.25;
    float d = abs(u.y - y) / sqrt(1. + s * s), head = fract(t * .16) * (a + .5), age = head - u.x; age += age < 0. ? a + .5 : 0.;
    vec2 g = abs(fract(u * 16. - .5) - .5) / 16.;
    vec3 c = ink(base(u), ACCENT, clamp(1. - min(g.x, g.y) / px, 0., 1.) * .09);
    float lit = exp(-age * 1.5);
    c = ink(c, ACCENT, (clamp(1.6 - d / px, 0., 1.) + exp(-d * 60.) * .35) * (lit + .06));
    float b = distance(u, vec2(head, .52 - pulse_at(head * 1.25)));
    return ink(c, mix(ACCENT, vec3(1., 1., 1.), .6), exp(-b * 120.) + exp(-b * 22.) * .35);
}
vec2 node_at(vec2 k, float t) { vec2 h = spot(k); return k + .5 + .32 * vec2(sin(t * (.3 + h.x * .4) + h.y * 40.), cos(t * (.3 + h.y * .4) + h.x * 40.)); }
vec3 fx_network(vec2 u, float a, float t) {
    vec2 p = u * 5.5, b = floor(p), o = node_at(b, t);
    vec3 c = base(u); float px = 5.5 / vRect.w;
    for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) {
        vec2 k = b + vec2(float(x), float(y)), n = node_at(k, t);
        for (int j = 0; j < 3; j++) {
            vec2 m = node_at(k + (j == 0 ? vec2(1., 0.) : j == 1 ? vec2(0., 1.) : vec2(1., 1.)), t), run = mix(n, m, fract(t * .35 + corner(k + float(j) * 5.)));
            float near_ = smoothstep(1.7, .55, distance(n, m));
            c = ink(c, ACCENT, clamp(1.2 - seg(p, n, m) / px, 0., 1.) * near_ * .42);
            c = ink(c, mix(ACCENT, vec3(1., 1., 1.), .5), exp(-dot(p - run, p - run) * 900.) * near_ * .9);
        }
        float d = distance(p, n);
        c = ink(c, ACCENT, clamp((.045 - d) / px + .5, 0., 1.) * .9 + exp(-d * 11.) * .16);
    }
    return c;
}
vec3 fx_streams(vec2 u, float a, float t) {
    float x = u.x * 42., k = floor(x), f = abs(fract(x) - .5), h = corner(vec2(k, 5.)), px = 42. / vRect.w;
    float z = fract((corner(vec2(k, 9.)) < .5 ? u.y : 1. - u.y) * (.5 + h) - t * (.1 + .22 * h) + h * 17.);
    float w = clamp((.06 - f) / px + .7, 0., 1.);
    vec3 c = ink(base(u), ACCENT, w * .07);
    c = ink(c, h > .6 ? TWIN : ACCENT, (w + exp(-f * 11.) * .18) * pow(z, 9.) * step(.3, h));
    return ink(c, vec3(1., 1., 1.), w * smoothstep(.985, 1., z) * step(.3, h) * .7);
}
vec3 fx_blueprint(vec2 u, float a, float t) {
    float px = 1. / vRect.w;
    vec2 s = abs(fract(u * 24. - .5) - .5) / 24., l = abs(fract(u * 4.8 - .5) - .5) / 4.8;
    vec3 c = mix(BACK, mix(BACK2, ACCENT, .18), .7);
    c = ink(c, ACCENT, clamp(1. - min(s.x, s.y) / px, 0., 1.) * .1 + clamp(1.1 - min(l.x, l.y) / px, 0., 1.) * .18);
    vec2 q = u - vec2(.68 * a, .48);
    float r = length(q), g = ATAN2(q.y, q.x) + t * .06, gear = abs(r - .235 - .018 * smoothstep(-.35, .35, sin(g * 14.))), v = 0.;
    v += clamp(1.4 - gear / px, 0., 1.) + clamp(1.2 - abs(r - .17) / px, 0., 1.) * .6 + clamp(1.2 - abs(r - .06) / px, 0., 1.);
    v += clamp(1. - min(abs(q.x), abs(q.y)) / px, 0., 1.) * step(.5, fract((abs(q.x) + abs(q.y)) * 22.)) * step(r, .33) * .6;
    vec2 k = u - vec2(.24 * a, .52);
    v += clamp(1.4 - abs(box(turn(k, .12 * sin(t * .1)), vec2(.17, .12), .02)) / px, 0., 1.) + clamp(1.1 - abs(length(k) - .07) / px, 0., 1.) * .7;
    return ink(c, mix(ACCENT, vec3(1., 1., 1.), .5), v * .5);
}
vec3 fx_equalizer(vec2 u, float a, float t) {
    float n = 30. * a, x = u.x * 30., k = floor(x), f = abs(fract(x) - .5), px = 30. / vRect.w;
    float h = .1 + .62 * vnoise(vec2(k * .37, t * 1.1)) * (.55 + .45 * sin(k * .23 + t * .7)) + .06 * vnoise(vec2(k * 3.1, t * 4.));
    float y = 1. - u.y, r = floor(y * 30.) / 30., on = step(r, h), g = abs(fract(y * 30.) - .5);
    float m = clamp((.36 - f) / px + .5, 0., 1.) * clamp((.36 - g) / px + .5, 0., 1.);
    vec3 c = ink(base(u), ACCENT, m * .035);
    c = ink(c, mix(ACCENT, TWIN, clamp(r / .7, 0., 1.)), m * on * (.28 + .5 * r));
    return ink(c, ACCENT, exp(-y * 3.) * .1 + n * 0.);
}
vec3 fx_lasers(vec2 u, float a, float t) {
    float n = fbm(u * vec2(2., 3.) - vec2(t * .06, 0.)); vec3 c = base(u);
    for (int i = 0; i < 6; i++) {
        float f = float(i), g = (f - 2.5) * .24 + .34 * sin(t * (.21 + .03 * f) + f * 1.7);
        vec2 o = vec2(a * (.1 + .16 * f), 1.05), d = vec2(sin(g), -cos(g)), q = u - o;
        float w = abs(q.x * d.y - q.y * d.x), l = max(dot(q, d), 0.);
        c = ink(c, MOD(f, 2.) < .5 ? ACCENT : TWIN, (exp(-w * 420.) * .8 + exp(-w * 38.) * .3 * (.4 + n)) * exp(-l * .55));
    }
    return c;
}
vec3 effect(vec2 uv, float aspect, float time) {
    int n = int(vUV.w + .5);
    if (n == 0) return fx_matrix(uv, aspect, time);
    if (n == 1) return fx_circuit(uv, aspect, time);
    if (n == 2) return fx_scanlines(uv, aspect, time);
    if (n == 3) return fx_radar(uv, aspect, time);
    if (n == 4) return fx_hologram(uv, aspect, time);
    if (n == 5) return fx_synthwave(uv, aspect, time);
    if (n == 6) return fx_tunnel(uv, aspect, time);
    if (n == 7) return fx_glitch(uv, aspect, time);
    if (n == 8) return fx_heartbeat(uv, aspect, time);
    if (n == 9) return fx_network(uv, aspect, time);
    if (n == 10) return fx_streams(uv, aspect, time);
    if (n == 11) return fx_blueprint(uv, aspect, time);
    if (n == 12) return fx_equalizer(uv, aspect, time);
    if (n == 13) return fx_lasers(uv, aspect, time);
    return BACK;
}
#elif MEGUI_PACK == 4

vec3 fx_plasma(vec2 u, float a, float t) {
    vec2 q = u * 3.;
    float v = sin(q.x * 1.7 + t * .4) + sin(q.y * 2.1 - t * .33) + sin((q.x + q.y) * 1.3 + t * .27) + sin(length(q - vec2(1.5 * a + sin(t * .2), 1.5)) * 3.2 - t * .5);
    float s = .5 + .5 * sin(v * 1.7), k = .5 + .5 * cos(v * 1.2 + 1.);
    return ink(mix(BACK, BACK2, k), mix(ACCENT, TWIN, k), s * s * .5);
}
vec3 fx_lava(vec2 u, float a, float t) {
    float v = 0.;
    for (int i = 0; i < 9; i++) {
        float f = float(i), h = corner(vec2(f, 2.)), s = t * (.05 + .05 * h) + h * 9.;
        vec2 o = vec2(a * (.08 + .84 * corner(vec2(f, 6.))) + .07 * sin(s * 2.3), .5 + .62 * sin(s + f)), d = (u - o) * vec2(1., .82);
        float r = .06 + .075 * corner(vec2(f, 4.)); v += r * r / max(dot(d, d), 1e-4);
    }
    float m = smoothstep(.96, 1.04, v), in_ = clamp((v - 1.) * .45, 0., 1.);
    vec3 c = ink(base(u), ACCENT, clamp(v, 0., 1.) * clamp(v, 0., 1.) * .16);
    return mix(c, mix(mix(ACCENT, TWIN, u.y), mix(BACK2, ACCENT, .4), in_ * .55), m * .8);
}
vec3 fx_mesh(vec2 u, float a, float t) {
    vec2 q = vec2(u.x / max(a, .1), u.y);
    vec3 c = BACK * .02; float w = .02;
    for (int i = 0; i < 6; i++) {
        float f = float(i);
        vec2 o = vec2(.5 + .52 * sin(t * (.07 + .013 * f) + f * 2.1), .5 + .5 * cos(t * (.09 - .008 * f) + f * 1.4));
        float k = exp(-dot(q - o, q - o) * 7.);
        c += (i == 0 ? BACK2 : i == 1 ? mix(BACK, ACCENT, .55) : i == 2 ? BACK : i == 3 ? mix(BACK, TWIN, .5) : i == 4 ? mix(BACK2, ACCENT, .25) : BACK) * k; w += k;
    }
    return c / w;
}
vec3 fx_chrome(vec2 u, float a, float t) {
    vec2 q = u * 1.6;
    for (int i = 1; i < 5; i++) { float f = float(i); q += vec2(sin(q.y * 1.6 * f + t * .16 + f), cos(q.x * 1.5 * f - t * .13 + f * 2.)) * .42 / f; }
    float n = q.x * .9 + q.y * 1.1, s = .5 + .5 * sin(n * 4.), l = pow(.5 + .5 * sin(n * 4. + 1.1), 14.), d = pow(.5 + .5 * sin(n * 8. + 2.4), 4.);
    vec3 c = mix(dim(BACK, .7), mix(BACK2, vec3(.62, .65, .7), .22), s);
    c = dim(c, 1. - d * .3);
    return ink(ink(c, ACCENT, s * s * .14), mix(ACCENT, vec3(1., 1., 1.), .72), l * .5);
}
vec3 fx_marble(vec2 u, float a, float t) {
    vec2 q = u * 1.8 + vec2(t * .006, 0.);
    float n = fbm(q * 1.5 + fbm(q * 2.) * 1.8), v = abs(sin((q.x * .9 + q.y * 1.4 + n * 3.1) * 2.2)), w = abs(sin((q.x * 1.7 - q.y + n * 4.) * 3.1));
    vec3 c = mix(BACK, BACK2, n * .8);
    c = ink(c, ACCENT, pow(1. - v, 9.) * .55);
    return ink(c, mix(ACCENT, vec3(1., .85, .6), .5), pow(1. - w, 11.) * .16);
}
vec3 fx_ink(vec2 u, float a, float t) {
    vec2 q = u * 1.5 + vec2(3., 1.), p = vec2(fbm(q + t * .035), fbm(q + vec2(5.2, 1.3) - t * .03)), r = vec2(fbm(q + p * 3. + vec2(1.7, 9.2)), fbm(q + p * 3. + vec2(8.3, 2.8) + t * .02));
    float n = fbm(q + r * 2.6), v = smoothstep(.36, .74, n);
    vec3 c = mix(BACK, mix(BACK2, ACCENT, .45), v * .85);
    return ink(c, TWIN, smoothstep(.45, .8, r.x) * v * .4);
}
vec3 fx_dusk(vec2 u, float a, float t) {
    float w = .06 * sin(u.x * 2.1 + t * .1) + .04 * sin(u.x * 4.3 - t * .07), y = clamp(u.y + w, 0., 1.);
    vec3 c = mix(BACK, BACK2, smoothstep(0., .45, y));
    c = mix(c, mix(BACK2, TWIN, .45), smoothstep(.35, .75, y));
    c = mix(c, mix(BACK2, ACCENT, .65), smoothstep(.65, 1.05, y));
    return ink(c, vec3(1., 1., 1.), sky(u, 34., t) * .5 * (1. - smoothstep(.1, .5, y)));
}
vec3 fx_bokeh(vec2 u, float a, float t) {
    vec3 c = base(u);
    for (int i = 0; i < 16; i++) {
        float f = float(i), h = corner(vec2(f, 1.)), s = corner(vec2(f, 2.)), r = .035 + .11 * s * s;
        vec2 o = vec2(fract(h + t * .006 * (s - .4)) * (a + .3) - .15, .5 + .55 * sin(corner(vec2(f, 5.)) * 6.28 + t * (.05 + .05 * h)));
        float d = length(u - o), soft = .002 + .018 * corner(vec2(f, 3.)), m = smoothstep(r + soft, r - soft, d), pul = .65 + .35 * sin(t * (.3 + h * .5) + f);
        c = ink(c, corner(vec2(f, 7.)) < .6 ? ACCENT : TWIN, m * (.09 + .16 * smoothstep(r * .7, r, d)) * pul);
    }
    return c;
}
vec3 fx_spotlight(vec2 u, float a, float t) {
    vec3 c = mix(BACK, BACK2, .2); float n = fbm(u * 3. + vec2(t * .05, -t * .03));
    for (int i = 0; i < 3; i++) {
        float f = float(i), g = .42 * sin(t * (.2 + .05 * f) + f * 2.1) + (1. - f) * .22;
        vec2 q = turn(u - vec2(a * (.2 + .3 * f), -.12), g);
        float w = .05 + max(q.y, 0.) * .2, v = exp(-sq(q.x / w)) * exp(-max(q.y, 0.) * 1.3) * step(0., q.y);
        c = ink(c, MOD(f, 2.) < .5 ? ACCENT : TWIN, v * (.4 + n * .55));
    }
    return ink(c, ACCENT, exp(-sq((u.y - .97) * 9.)) * .07);
}
vec3 fx_prism(vec2 u, float a, float t) {
    vec2 q = turn(u - vec2(.5 * a, .5), -.45 + .08 * sin(t * .12));
    float n = (vnoise(vec2(q.x * 2. + t * .08, 3.)) - .5) * .12, y = q.y + n + q.x * q.x * .1, w = .13 + .05 * sin(q.x * 1.6 + t * .2), h = y / w * .5 + .5;
    float m = smoothstep(0., .22, h) * smoothstep(1., .78, h);
    vec3 c = ink(base(u), mix(rainbow(clamp(h, 0., 1.) * .8), ACCENT, .3), m * .42);
    c = ink(c, vec3(1., 1., 1.), exp(-abs(y + w * 1.35) * 240.) * .4 * exp(-abs(q.x) * .8));
    float s = y - .33, k = s / .05 * .5 + .5;
    return ink(c, rainbow(clamp(k, 0., 1.) * .8), smoothstep(0., .4, k) * smoothstep(1., .6, k) * .14);
}
vec3 fx_ribbons(vec2 u, float a, float t) {
    vec3 c = base(u);
    for (int i = 0; i < 24; i++) {
        float f = float(i) / 24., x = u.x * 1.5;
        float y = .5 + .23 * sin(x * 1.3 + t * .18 + f * 1.3) * cos(x * .7 - t * .09) + (f - .5) * .5 * sin(x * .9 + t * .12 + 1.);
        c = ink(c, mix(ACCENT, TWIN, f), exp(-abs(u.y - y) * 330.) * .32 + exp(-abs(u.y - y) * 40.) * .018);
    }
    return c;
}
vec3 fx_oil(vec2 u, float a, float t) {
    vec2 q = u * 1.3;
    float n = fbm(q + vec2(t * .02, 0.)), m = fbm(q * 1.6 + n * 2.4 + vec2(0., t * .025)), l = fbm(q * 2.2 + m * 2.2);
    vec3 film = rainbow(fract(m * 1.9 + l * .8 + t * .01));
    vec3 c = mix(BACK, BACK2, n * .6);
    return ink(c, mix(film, ACCENT, .5), smoothstep(.3, .75, l) * .38);
}
vec3 fx_velvet(vec2 u, float a, float t) {
    float x = u.x * 7. + sin(u.y * 2.4 + t * .18) * .4 + .3 * sin(u.y * 5. - t * .1), s = .5 + .5 * sin(x + .6 * sin(x * .5 + t * .1));
    float l = pow(s, 3.), n = vnoise(vPos * .45) * .03;
    vec3 c = mix(dim(BACK, .75), mix(BACK2, ACCENT, .4), l * .75);
    return dim(ink(c, ACCENT, pow(s, 16.) * .22 + n), 1. - .3 * u.y);
}
vec3 fx_neon(vec2 u, float a, float t) {
    vec2 q = u - vec2(.5 * a, .5);
    vec3 c = mix(BACK, BACK2, .35 * exp(-dot(q, q) * 2.));
    float brick = step(.93, fract(u.y * 15.)) + step(.96, fract(u.x * 7. + .5 * floor(MOD(u.y * 15., 2.))));
    c = ink(c, BACK2, min(brick, 1.) * .25);
    for (int i = 0; i < 4; i++) {
        float f = float(i), g = .1 * sin(t * .15 + f), d = abs(box(turn(q, g + f * .1), vec2(.17 + .13 * f, .1 + .085 * f), .07)), on = .82 + .18 * sin(t * (1. + f * .4) + f * 2.);
        if (i == 2) on *= step(.12, vnoise(vec2(t * 3., 1.)));
        c = ink(c, MOD(f, 2.) < .5 ? ACCENT : TWIN, exp(-d * 24.) * .22 * on);
        c = ink(c, mix(MOD(f, 2.) < .5 ? ACCENT : TWIN, vec3(1., 1., 1.), .45), clamp(1.7 - d * vRect.w * .7, 0., 1.) * on * .85);
    }
    return c;
}
vec3 effect(vec2 uv, float aspect, float time) {
    int n = int(vUV.w + .5);
    if (n == 0) return fx_plasma(uv, aspect, time);
    if (n == 1) return fx_lava(uv, aspect, time);
    if (n == 2) return fx_mesh(uv, aspect, time);
    if (n == 3) return fx_chrome(uv, aspect, time);
    if (n == 4) return fx_marble(uv, aspect, time);
    if (n == 5) return fx_ink(uv, aspect, time);
    if (n == 6) return fx_dusk(uv, aspect, time);
    if (n == 7) return fx_bokeh(uv, aspect, time);
    if (n == 8) return fx_spotlight(uv, aspect, time);
    if (n == 9) return fx_prism(uv, aspect, time);
    if (n == 10) return fx_ribbons(uv, aspect, time);
    if (n == 11) return fx_oil(uv, aspect, time);
    if (n == 12) return fx_velvet(uv, aspect, time);
    if (n == 13) return fx_neon(uv, aspect, time);
    return BACK;
}
#elif MEGUI_PACK == 5

vec3 fx_skyline(vec2 u, float a, float t) {
    vec3 c = ink(base(u), TWIN, exp(-sq(u.y - .8) * 9.) * .35);
    c = ink(c, vec3(1., 1., 1.), sky(u, 30., t) * (1. - u.y) * .8);
    for (int i = 0; i < 3; i++) {
        float f = float(i), x = u.x * (11. - f * 3.) + f * 17. + t * .03 * (f + 1.), k = floor(x), q = fract(x);
        float top = .4 + f * .14 + .3 * corner(vec2(k, f * 5.)), wall = step(top, u.y) * step(.03, q) * step(q, .97);
        c = mix(c, mix(dim(BACK, .8 - f * .2), ACCENT, .13 - f * .03), wall);
        vec2 w = vec2(q * 6., (u.y - top) * (46. - f * 9.)), id = floor(w), e = fract(w);
        float h = corner(id + vec2(k * 7., f * 31.)), on = step(.56, h) * step(.08, fract(h * 9. + t * .02));
        on *= step(.25, e.x) * step(e.x, .75) * step(.3, e.y) * step(e.y, .75) * step(1., id.x) * step(id.x, 4.) * step(1., id.y);
        c = ink(c, mix(vec3(1., .8, .45), ACCENT, fract(h * 23.) * .6), on * wall * (.4 + f * .15));
    }
    return c;
}
vec3 fx_highway(vec2 u, float a, float t) {
    vec3 c = base(u);
    vec2 q = u - vec2(.5 * a, .42);
    c = ink(c, TWIN, exp(-abs(q.y) * 9.) * .5);
    c = ink(c, vec3(1., 1., 1.), sky(u, 34., t) * step(q.y, 0.) * .6);
    if (q.y < 0.) return c;
    float z = .22 / max(q.y, .004), x = q.x * z * 4.5, near = smoothstep(.0, .2, q.y);
    c = mix(c, dim(BACK, .6), step(abs(x), 3.) * near);
    c = ink(c, ACCENT, smoothstep(.1, .03, abs(abs(x) - 3.)) * near * .9);
    c = ink(c, vec3(1., 1., 1.), step(abs(x), .05) * step(.5, fract(z * 1.6 + t * 1.4)) * near * .6);
    for (int i = 0; i < 4; i++) {
        float f = float(i), lane = f - 1.5, dir = lane < 0. ? 1. : -1.;
        float p = z * .5 + t * dir * (.7 + .2 * f) + f * .37, v = dir > 0. ? fract(p) : 1. - fract(p), trail = pow(v, 7.) * smoothstep(1., .9, v) * 1.6;
        c = ink(c, lane < 0. ? vec3(1., .25, .2) : mix(vec3(1., .95, .8), ACCENT, .3), exp(-sq(abs(x - lane * 1.45) - .28) * 160.) * trail * near * 1.3);
    }
    return c;
}
vec3 fx_forest(vec2 u, float a, float t) {
    vec3 c = ink(base(u), ACCENT, exp(-sq(u.y - .5) * 6.) * .28);
    c = ink(c, vec3(1., 1., 1.), exp(-dot(u - vec2(a * .72, .24), u - vec2(a * .72, .24)) * 90.) * .5);
    for (int i = 0; i < 4; i++) {
        float f = float(i), x = u.x * (9. - f * 1.7) + f * 9.3 + t * .02 * (f + 1.), k = floor(x), q = abs(fract(x) - .5);
        float h = .34 + f * .13 + .16 * corner(vec2(k, f * 3.)), y = u.y - h, steps = .5 + .5 * abs(fract(y * 13.) - .0);
        float tree = smoothstep(.02, -.02, q - max(y, 0.) * .95 * steps) * step(0., y), ground = smoothstep(-.02, .02, u.y - (.72 + f * .08));
        c = mix(c, mix(dim(BACK, .85 - f * .2), ACCENT, .2 - f * .045), max(tree, ground));
        c = ink(c, ACCENT, fbm(vec2(u.x * 3. + t * .05 * (f + 1.), u.y * 7. + f * 4.)) * exp(-sq(u.y - .62 - f * .1) * 60.) * .16);
    }
    return c;
}
vec3 fx_volcano(vec2 u, float a, float t) {
    vec2 q = u - vec2(a * .5, .4);
    vec3 hot = vec3(1., .35, .08), c = ink(base(u), hot, exp(-dot(q, q) * 7.) * .45);
    c = ink(c, vec3(.6, .55, .55), fbm(vec2(q.x * 4. / (.6 - q.y), q.y * 5. + t * .3)) * exp(-sq(q.x / (.16 - q.y * .7)) * 2.) * step(q.y, .02) * .5);
    for (int i = 0; i < 22; i++) {
        float f = float(i), h = corner(vec2(f, 3.)), p = fract(t * (.25 + .2 * h) + h * 7.), v = (corner(vec2(f, 9.)) - .5) * .9;
        vec2 at = vec2(v * p, -p * (.75 + .3 * h) + p * p * 1.1);
        c = ink(c, mix(vec3(1., .85, .4), hot, p), exp(-dot(q - at, q - at) * 9000.) * (1. - p) * 1.6);
    }
    float w = .07 + max(q.y, 0.) * .85 + .02 * vnoise(vec2(u.y * 20., 2.)), cone = smoothstep(.005, -.005, abs(q.x) - w) * step(0., q.y);
    float crack = abs(q.x + .1 * sin(q.y * 11.) * q.y - .03) - .012 - q.y * .02;
    c = mix(c, dim(BACK, .4), cone);
    c = ink(c, hot, cone * (smoothstep(.02, -.01, crack) * (.6 + .5 * vnoise(vec2(u.x * 20., u.y * 14. - t * 1.2))) + exp(-q.y * 26.) * .8));
    return c;
}
vec3 fx_waterfall(vec2 u, float a, float t) {
    float x = u.x / a - .5, edge = .2 + .03 * vnoise(vec2(u.y * 9., 1.)), inside = smoothstep(edge + .015, edge - .015, abs(x));
    float rock = fbm(u * vec2(5., 9.));
    vec3 c = mix(dim(base(u), .55), ACCENT, rock * .16);
    float flow = fbm(vec2(u.x * 26., u.y * 2.6 - t * 1.6)) * .7 + vnoise(vec2(u.x * 60., u.y * 5. - t * 3.)) * .3;
    c = mix(c, mix(BACK2, ACCENT, .35 + flow * .4), inside);
    c = ink(c, vec3(1., 1., 1.), inside * smoothstep(.5, .85, flow) * .6);
    float mist = fbm(vec2(u.x * 4. + t * .1, u.y * 5. + t * .25)) * smoothstep(.55, 1., u.y) * exp(-x * x * 5.);
    return ink(c, mix(ACCENT, vec3(1., 1., 1.), .6), mist * 1.1);
}
vec3 fx_blizzard(vec2 u, float a, float t) {
    vec3 c = ink(base(u), mix(ACCENT, vec3(1., 1., 1.), .5), fbm(vec2(u.x * 2. - t * .6, u.y * 4. + u.x)) * .3);
    for (int i = 0; i < 5; i++) {
        float f = float(i), n = 22. - f * 3.4;
        vec2 p = vec2(u.x + u.y * .55 + t * (.35 + f * .16), u.y - t * (.22 + f * .1)) * n + f * 13., id = floor(p), e = fract(p) - .5;
        vec2 s = (spot(id) - .5) * .6;
        vec2 d = turn(e - s, .5) * vec2(.55, 1.2);
        c = ink(c, vec3(1., 1., 1.), smoothstep(.09, .02, length(d)) * step(.45, corner(id + 7.)) * (.25 + f * .13));
    }
    return ink(c, vec3(1., 1., 1.), smoothstep(.86, 1.05, u.y + .04 * fbm(vec2(u.x * 5., 1.))) * .6);
}
vec3 fx_fireworks(vec2 u, float a, float t) {
    vec3 c = ink(base(u), vec3(1., 1., 1.), sky(u, 30., t) * .4);
    for (int i = 0; i < 5; i++) {
        float f = float(i), s = t * .33 + f * .23, k = floor(s), p = fract(s), h = corner(vec2(k, f * 3.));
        vec2 at = vec2((.12 + .76 * h) * a, .16 + .34 * corner(vec2(f, k + 5.))), q = u - at;
        vec3 color = mix(rainbow(h * 3.7), ACCENT, .35);
        float up = smoothstep(0., .22, p);
        if (p < .22) { c = ink(c, color, exp(-sq(u.x - at.x) * 90000.) * smoothstep(.1, 0., u.y - mix(1.05, at.y, up)) * step(mix(1.05, at.y, up), u.y)); continue; }
        float b = (p - .22) / .78, r = .3 * (1. - exp(-4. * b)); q.y -= b * b * .12;
        float g = ATAN2(q.y, q.x) / 6.2831853 + .5, n = 26., ray = abs(fract(g * n) - .5), l = length(q);
        float len = r * (.75 + .25 * corner(vec2(floor(g * n), k)));
        c = ink(c, color, smoothstep(.26, 0., ray * l * 9.) * smoothstep(len, len * .97, l) * smoothstep(len * (.35 + .5 * b), len, l) * (1. - b) * 1.7);
        c = ink(c, color, exp(-dot(q, q) * 14.) * (1. - b) * (1. - b) * .3);
    }
    return c;
}
vec3 fx_lanterns(vec2 u, float a, float t) {
    vec3 c = ink(base(u), vec3(1., .5, .2), exp(-sq(u.y - 1.1) * 3.) * .3);
    c = ink(c, vec3(1., 1., 1.), sky(u, 30., t) * .4);
    for (int i = 0; i < 26; i++) {
        float f = float(i), h = corner(vec2(f, 1.)), s = .012 + .034 * h * h, p = fract(corner(vec2(f, 7.)) - t * (.012 + s * .5));
        vec2 at = vec2(fract(corner(vec2(f, 13.)) + .02 * sin(t * .3 + f)) * a, p * 1.3 - .15), q = (u - at) / s;
        float body = smoothstep(.1, -.1, max(abs(q.x) - .62 + .16 * q.y, abs(q.y) - .9));
        c = ink(c, vec3(1., .5, .18), exp(-dot(q, q) * .28) * .35);
        c = mix(c, mix(vec3(1., .42, .14), vec3(1., .86, .5), clamp(.5 + q.y * .6, 0., 1.)), body * (.55 + .45 * h) * (.9 + .1 * sin(t * 5. + f * 3.)));
    }
    return c;
}
vec3 fx_rainbow(vec2 u, float a, float t) {
    vec3 c = mix(base(u), BACK2, .5);
    c = ink(c, ACCENT, smoothstep(.4, .8, fbm(u * vec2(2., 4.) + vec2(t * .03, 0.))) * .35);
    float r = length((u - vec2(a * .5, 1.12)) * vec2(1. / max(a * .62, .6), 1.)), h = (r - .7) / .26;
    float on = smoothstep(0., .12, h) * smoothstep(1., .88, h) * (.75 + .25 * fbm(u * 5. - vec2(t * .1, 0.)));
    c = ink(c, rainbow(.78 * (1. - clamp(h, 0., 1.))), on * .75);
    c = ink(c, vec3(1., 1., 1.), exp(-r * r * 5.) * .12);
    return ink(c, vec3(1., 1., 1.), smoothstep(.5, .85, fbm(u * vec2(3., 6.) + vec2(t * .05, 3.))) * smoothstep(.6, 1., u.y) * .5);
}
vec3 fx_island(vec2 u, float a, float t) {
    float sea = .64;
    vec2 sun = u - vec2(a * .68, .38);
    vec3 gold = vec3(1., .72, .38), c = ink(mix(base(u), TWIN, .1), gold, exp(-dot(sun, sun) * 9.) * .6 + smoothstep(.09, .085, length(sun)) * .8);
    if (u.y > sea) {
        float d = u.y - sea, w = vnoise(vec2(u.x * 12. / (.15 + d), d * 60. - t * 1.5));
        c = mix(dim(BACK2, .8), ACCENT, .2 + .25 * w * exp(-d * 4.));
        c = ink(c, gold, smoothstep(.55, .8, w) * exp(-sq(sun.x) * 26. / (.2 + d * 3.)) * .7);
    }
    vec3 dark = dim(BACK, .35);
    float hill = (u.y - sea) + .09 * exp(-sq(u.x - a * .28) * 26.) - .0;
    c = mix(c, dark, step(0., hill) * step(u.y, sea + .012) * step(abs(u.x - a * .28), .34));
    for (int i = 0; i < 2; i++) {
        float f = float(i), top = .3 + f * .1, foot = a * .28 + f * .09 - .03, bend = (u.y - top) * (u.y - top);
        float x = foot + .16 * (f < .5 ? 1. : -.7) * (1. - (u.y - top) / (sea - top)) * .5 + sin(t * .6 + f) * .006;
        c = mix(c, dark, smoothstep(.009, .006, abs(u.x - x)) * step(top, u.y) * step(u.y, sea));
        vec2 q = u - vec2(foot + .08 * (f < .5 ? 1. : -.7) + sin(t * .6 + f) * .006, top);
        for (int k = 0; k < 7; k++) {
            float j = float(k) - 3., len = .15 - .012 * abs(abs(j) - 1.5), l = q.x * (j < 0. ? -1. : 1.) / len, way = clamp(l, 0., 1.); // leaves rise, then hang down
            float y = (j < -.5 || j > .5 ? (abs(j) - 2.3) * .035 : -.09) * way + (.05 + .02 * abs(j)) * way * way + .004 * sin(t * 1.3 + j) * way;
            c = mix(c, dark, smoothstep(.002, -.002, abs(q.y - y) - .011 * sin(3.14 * min(way + .12, 1.))) * step(0., l) * step(l, 1.));
        }
    }
    return c;
}
vec3 fx_tornado(vec2 u, float a, float t) {
    float y = clamp(u.y, 0., 1.), mid = a * .5 + sin(y * 5. + t * .7) * .05 * (1.2 - y), w = .035 + .42 * pow(1. - y, 2.4);
    float x = (u.x - mid) / w, tube = smoothstep(1.15, .7, abs(x));
    vec3 c = mix(base(u), dim(BACK, .7), fbm(u * 3. + vec2(t * .2, 0.)) * .8);
    float s = fbm(vec2(x * 1.6 + t * 2.2 + y * 5., y * 13. - t * .5));
    c = mix(c, mix(dim(BACK2, .8), ACCENT, .2 + s * .5), tube * .9);
    c = ink(c, vec3(1., 1., 1.), tube * smoothstep(.55, .8, s) * .25 * (1. - abs(x)));
    float flash = step(.93, corner(vec2(floor(t * 3.), 4.))) * fract(t * 3.);
    c = ink(c, ACCENT, flash * (1. - y) * .5);
    float dust = fbm(vec2(u.x * 5. + t * 1.4, y * 8.)) * smoothstep(.75, 1., y) * exp(-sq(u.x - mid) * 7.);
    return ink(c, mix(ACCENT, BACK2, .4), dust * 1.2);
}
vec3 fx_jellyfish(vec2 u, float a, float t) {
    vec3 c = ink(dim(base(u), .8), ACCENT, (1. - u.y) * .18);
    for (int i = 0; i < 6; i++) {
        float f = float(i), h = corner(vec2(f, 2.)), s = .05 + .06 * h, beat = sin(t * (1.2 + h) + f * 2.);
        vec2 at = vec2((.1 + .8 * fract(f * .381 + .1)) * a + .03 * sin(t * .3 + f), 1.2 - fract(f * .27 + t * (.02 + .012 * h)) * 1.5), q = (u - at) / s;
        vec3 color = mix(ACCENT, TWIN, h);
        q.x *= 1. + .12 * beat;
        float r = length(q * vec2(1., 1.25)), bell = smoothstep(1.04, .96, r) * smoothstep(.22, .1, q.y);
        c = ink(c, color, exp(-dot(q, q) * .5) * .22);
        c = ink(c, color, bell * (.25 + .75 * smoothstep(.4, 1., r)));
        for (int k = 0; k < 5; k++) {
            float g = float(k) - 2., x = g * .34 * (1. - .1 * q.y) + .12 * sin(q.y * 2.6 - t * 2. + g + f) * q.y * .5;
            c = ink(c, color, smoothstep(.09, .0, abs(q.x - x)) * step(.1, q.y) * exp(-q.y * .75) * .55);
        }
    }
    return ink(c, vec3(1., 1., 1.), sky(u + vec2(0., t * .01), 26., t) * .25);
}
vec3 effect(vec2 uv, float aspect, float time) {
    int n = int(vUV.w + .5);
    if (n == 0) return fx_skyline(uv, aspect, time);
    if (n == 1) return fx_highway(uv, aspect, time);
    if (n == 2) return fx_forest(uv, aspect, time);
    if (n == 3) return fx_volcano(uv, aspect, time);
    if (n == 4) return fx_waterfall(uv, aspect, time);
    if (n == 5) return fx_blizzard(uv, aspect, time);
    if (n == 6) return fx_fireworks(uv, aspect, time);
    if (n == 7) return fx_lanterns(uv, aspect, time);
    if (n == 8) return fx_rainbow(uv, aspect, time);
    if (n == 9) return fx_island(uv, aspect, time);
    if (n == 10) return fx_tornado(uv, aspect, time);
    if (n == 11) return fx_jellyfish(uv, aspect, time);
    return BACK;
}
#elif MEGUI_PACK == 6

vec3 fx_portal(vec2 u, float a, float t) {
    vec2 q = u - vec2(.5 * a, .5);
    float r = length(q * vec2(1.25, 1.)), g = ATAN2(q.y, q.x), n = fbm(vec2(g * 1.2 + 4. * sin(g * .5), r * 9. - t * .9)), e = r - .3 - .035 * n;
    vec3 c = ink(base(u), ACCENT, exp(-abs(e) * 9.) * .4);
    float s = fbm(turn(q, r * 9. - t * .8) * 8.);
    c = mix(c, mix(dim(BACK, .5), TWIN, s * .7 * smoothstep(0., .3, r)), smoothstep(.01, -.01, e));
    c = ink(c, mix(ACCENT, vec3(1., 1., 1.), .4), exp(-abs(e) * (55. - 30. * n)) * 1.2);
    for (int i = 0; i < 14; i++) {
        float f = float(i), p = fract(t * .22 + corner(vec2(f, 1.))), k = f * 2.4 + t * .5 + p * 2.;
        vec2 d = q * vec2(1.25, 1.) - vec2(cos(k), sin(k)) * mix(.55, .28, p);
        c = ink(c, ACCENT, exp(-dot(d, d) * 14000.) * sin(p * 3.14));
    }
    return c;
}
vec3 fx_shield(vec2 u, float a, float t) {
    vec2 q = u - vec2(.5 * a, .5);
    vec2 p = q * 11., s = vec2(1., 1.7320508), h = MOD(p, s) - s * .5, k = MOD(p - s * .5, s) - s * .5, e = dot(h, h) < dot(k, k) ? h : k;
    vec2 id = p - e, w = abs(e);
    float d = .5 - max(dot(w, s * .5), w.x), r = length(id / 11.), wave = exp(-abs(r - fract(t * .22) * 1.3) * 11.) * (1. - fract(t * .22));
    float hit = pow(.5 + .5 * sin(t * (.6 + corner(id * 4. + 50.)) + corner(id * 4. + 90.) * 40.), 12.);
    vec3 c = ink(base(u), ACCENT, exp(-r * r * 5.) * .22);
    c = ink(c, ACCENT, smoothstep(.07, .01, d) * (.16 + wave * 1.2));
    return ink(c, mix(ACCENT, vec3(1., 1., 1.), .3), (wave * .45 + hit * .28) * smoothstep(.02, .2, d));
}
vec3 fx_crystals(vec2 u, float a, float t) {
    vec3 c = base(u);
    for (int i = 0; i < 16; i++) {
        float f = float(i), h = corner(vec2(f, 5.)), up = step(.5, fract(f * .5)), x = (f + .5) / 16. * a + (h - .5) * .08;
        vec2 q = vec2(u.x - x, up > .25 ? u.y : 1. - u.y);
        q = turn(q, (h - .5) * .8);
        float len = .16 + .32 * corner(vec2(f, 8.)), w = .025 + .04 * h, body = max(abs(q.x) - w * clamp((len - q.y) / w * .6, 0., 1.), q.y - len);
        float face = q.x < -w * .3 ? .3 : q.x < w * .35 ? .75 : .5, on = smoothstep(.002, -.002, body);
        vec3 color = mix(ACCENT, TWIN, corner(vec2(f, 11.)));
        c = ink(c, color, exp(-max(body, 0.) * 26.) * .16);
        c = mix(c, mix(dim(BACK2, .8), color, face * (.6 + .15 * sin(t * .8 + f))), on * .92);
        c = ink(c, vec3(1., 1., 1.), on * exp(-abs(fract(q.y * 1.2 - t * .12 + h) - .5) * 40.) * .4);
    }
    return c;
}
vec3 fx_runes(vec2 u, float a, float t) {
    vec2 q = u - vec2(.5 * a, .5);
    float r = length(q), g = ATAN2(q.y, q.x) / 6.2831853;
    vec3 c = ink(base(u), ACCENT, exp(-r * 4.) * .3);
    for (int i = 0; i < 3; i++) {
        float f = float(i), at = .16 + f * .115, n = 10. + f * 8., v = (g + t * (.012 + .008 * f) * (MOD(f, 2.) < .5 ? 1. : -1.)) * n, k = floor(v);
        c = ink(c, ACCENT, (exp(-abs(r - at - .045) * 420.) + exp(-abs(r - at + .045) * 420.)) * .55);
        vec2 e = vec2(fract(v) - .5, (r - at) / .062);
        float h = corner(vec2(MOD(k, n) + 3., f * 9.)), s = 1.;
        s = min(s, abs(e.x + .2) + step(.42, abs(e.y)));
        s = min(s, (h > .3 ? abs(e.x - .16 + e.y * (h - .5)) : 1.) + step(.4, abs(e.y)));
        s = min(s, abs(e.y - (h - .5) * .7) * .6 + step(.2, abs(e.x)));
        s = min(s, (h < .6 ? abs(e.y + e.x * 1.4 - .1) * .5 : 1.) + step(.22, abs(e.x)));
        c = ink(c, mix(ACCENT, vec3(1., 1., 1.), .35), smoothstep(.09, .03, s) * (.35 + .65 * pow(.5 + .5 * sin(t * 1.4 + k * 1.7 + f * 2.), 3.)));
    }
    vec2 p = turn(q, t * .1); float star = 1.;
    for (int i = 0; i < 3; i++) { vec2 e = turn(p, float(i) * 2.0943951); star = min(star, abs(e.y - .052) + step(.09, abs(e.x))); star = min(star, abs(e.y + .052) + step(.09, abs(e.x))); }
    return ink(c, ACCENT, smoothstep(.004, .001, star) * .8);
}
vec3 fx_dna(vec2 u, float a, float t) {
    vec3 c = ink(base(u), TWIN, exp(-sq(u.y - .5) * 10.) * .16);
    for (int k = 0; k < 2; k++) {
        float z = float(k), size = 1. - z * .45;
        vec2 q = turn(u - vec2(.5 * a, .5 + z * .22), .25 - z * .6) / size;
        float w = q.x * 7. + t * (.7 - z * .3), y = .17 * sin(w), depth = cos(w), bright = .85 - z * .55;
        float cell = floor(w * 2.2) + .5, bw = cell / 2.2, by = .17 * sin(bw), x = (bw - t * (.7 - z * .3)) / 7.;
        c = ink(c, mix(ACCENT, TWIN, .5), smoothstep(.0035, .001, abs(q.x - x)) * step(abs(q.y), abs(by)) * .45 * bright);
        c = ink(c, ACCENT, smoothstep(.012, .006, abs(q.y - y)) * (.6 + .4 * depth) * bright);
        c = ink(c, TWIN, smoothstep(.012, .006, abs(q.y + y)) * (.6 - .4 * depth) * bright);
        c = ink(c, mix(ACCENT, vec3(1., 1., 1.), .4), (smoothstep(.02, .014, length(q - vec2(x, by))) * (.65 + .35 * cos(bw)) + smoothstep(.02, .014, length(q - vec2(x, -by))) * (.65 - .35 * cos(bw))) * bright);
    }
    return c;
}
vec3 fx_atom(vec2 u, float a, float t) {
    vec2 q = u - vec2(.5 * a, .5);
    vec3 c = ink(base(u), ACCENT, exp(-length(q) * 5.) * .4);
    for (int i = 0; i < 4; i++) {
        float f = float(i);
        vec2 p = turn(q, f * .7853982 + t * .05), e = p / vec2(.4, .13);
        float l = length(e), d = abs(l - 1.) * .13, k = t * (1.3 + f * .17) + f * 1.9;
        c = ink(c, mix(ACCENT, TWIN, f / 3.), smoothstep(.006, .0, d) * .45);
        for (int j = 0; j < 6; j++) {
            float b = float(j); vec2 s = p - vec2(cos(k - b * .07) * .4, sin(k - b * .07) * .13);
            c = ink(c, mix(ACCENT, vec3(1., 1., 1.), .5), exp(-dot(s, s) * (5000. + b * 2500.)) * (1. - b * .15));
        }
    }
    for (int i = 0; i < 7; i++) {
        float f = float(i); vec2 s = q - vec2(cos(f * 2.4 + t * .4), sin(f * 2.4 + t * .4)) * .026 * sqrt(f * .5);
        c = mix(c, mix(MOD(f, 2.) < .5 ? ACCENT : TWIN, vec3(1., 1., 1.), clamp(.4 - (s.y + s.x) * 14., 0., .8)), smoothstep(.023, .02, length(s)));
    }
    return c;
}
vec3 fx_reactor(vec2 u, float a, float t) {
    vec2 q = u - vec2(.5 * a, .5);
    float r = length(q), g = ATAN2(q.y, q.x) / 6.2831853, beat = .75 + .25 * sin(t * 2.4);
    vec3 c = ink(base(u), ACCENT, exp(-r * 4.5) * .5 * beat);
    c = ink(c, mix(ACCENT, vec3(1., 1., 1.), .6), exp(-r * r * 260.) * 1.3 * beat);
    for (int i = 0; i < 5; i++) {
        float f = float(i), at = .11 + f * .075, n = 3. + f * 2., v = fract((g + t * (.03 + .02 * f) * (MOD(f, 2.) < .5 ? 1. : -1.)) * n);
        float arc = smoothstep(.0, .01, v) * smoothstep(.72 - .1 * f, .71 - .1 * f, v);
        c = ink(c, mix(ACCENT, TWIN, f * .22), smoothstep(.014 - f * .0015, .01 - f * .0015, abs(r - at)) * (.1 + arc * .75));
        c = ink(c, ACCENT, exp(-abs(r - at) * 90.) * arc * .25);
    }
    float tick = step(.8, fract(g * 72.)) * step(.47, r) * step(r, .49);
    return ink(c, ACCENT, tick * .5 + exp(-abs(r - fract(t * .4) * .7) * 40.) * .25 * (1. - fract(t * .4)));
}
vec3 fx_pixels(vec2 u, float a, float t) {
    float n = 26.;
    vec2 p = u * n, id = floor(p), e = abs(fract(p) - .5);
    float h = corner(id), y = 1. - (id.y + .5) / n, hill = .16 + .5 * vnoise(vec2(id.x * .16 + t * .25, t * .1)), v = smoothstep(.25, -.25, y - hill);
    float up = fract(h * 5. + t * (.1 + .12 * h)), loose = step(.86, h) * step(hill, y) * (1. - y) * sin(up * 3.14);
    vec3 c = base(u), color = mix(ACCENT, TWIN, clamp(y * 1.6 + (h - .5) * .5, 0., 1.));
    float box = smoothstep(.46, .42, max(e.x, e.y));
    c = ink(c, color, box * (v * (.3 + .5 * pow(.5 + .5 * sin(t * (1. + h) + h * 40.), 2.)) + loose * .8));
    return ink(c, vec3(1., 1., 1.), box * v * step(.97, corner(id + vec2(floor(t * 2.), 3.))) * .5);
}
vec3 fx_vortex(vec2 u, float a, float t) {
    vec2 q = u - vec2(.5 * a, .5);
    float r = length(q), g = ATAN2(q.y, q.x), l = log(r + .02);
    float s = .5 + .5 * sin(g * 3. + l * 7. + t * 1.1), k = .5 + .5 * sin(g * 5. - l * 4. + t * .7), n = fbm(turn(q, l * 2. + t * .3) * 6.);
    vec3 c = mix(base(u), dim(BACK, .5), exp(-r * 6.));
    c = ink(c, ACCENT, pow(s, 4.) * (.25 + n * .8) * smoothstep(.02, .25, r));
    c = ink(c, TWIN, pow(k, 6.) * n * .8 * smoothstep(.02, .3, r));
    return ink(c, vec3(1., 1., 1.), pow(s, 24.) * .35 * smoothstep(.04, .2, r) * exp(-r * 1.5));
}
vec3 fx_sparks(vec2 u, float a, float t) {
    vec3 hot = mix(vec3(1., .6, .2), ACCENT, .35), c = ink(base(u), hot, exp(-sq(u.y - 1.05) * 6.) * .35);
    for (int i = 0; i < 40; i++) {
        float f = float(i), h = corner(vec2(f, 1.)), k = corner(vec2(f, 6.)), p = fract(h * 9. + t * (.12 + .16 * k)), wind = .06 * sin(p * 6. + f) + .1 * p;
        vec2 at = vec2(fract(h * 3. + .1) * a + wind, 1.06 - p * (.7 + .45 * k)), q = turn(u - at, .25 * cos(p * 6. + f));
        c = ink(c, mix(hot, vec3(1., 1., .8), .5 * (1. - p)), exp(-sq(q.x) * 160000. * (.4 + k)) * exp(-sq(q.y) * 6000.) * (1. - p) * 1.6);
    }
    return c;
}
vec3 fx_magma(vec2 u, float a, float t) {
    vec2 p = u * 5. + vec2(t * .05, t * .03), id = floor(p), e = fract(p);
    float d1 = 9., d2 = 9.; vec2 own = id;
    for (int y = -1; y < 2; y++) for (int x = -1; x < 2; x++) {
        vec2 k = vec2(float(x), float(y)), s = k + .5 + (spot(id + k + 40.) - .5) * .85 - e; float d = dot(s, s);
        if (d < d1) { d2 = d1; d1 = d; own = id + k; } else if (d < d2) d2 = d;
    }
    float gap = sqrt(d2) - sqrt(d1) + (fbm(p * 3.) - .5) * .12, heat = .6 + .4 * sin(t * .7 + corner(own + 40.) * 6.);
    vec3 hot = vec3(1., .32, .06), c = mix(dim(BACK, .55), BACK2, .25 * fbm(p * 5.) + .1 * corner(own + 60.));
    c = ink(c, hot, exp(-max(gap, 0.) * 9.) * .75 * heat);
    return ink(c, vec3(1., .85, .4), smoothstep(.07, .0, gap) * heat);
}
vec3 fx_frost(vec2 u, float a, float t) {
    vec3 white = mix(ACCENT, vec3(1., 1., 1.), .65), c = base(u);
    float edge = min(min(u.x, a - u.x), min(u.y, 1. - u.y)), v = 0.;
    vec2 p = u * 3.2;
    for (int i = 0; i < 5; i++) {
        p = abs(fract(p * .5 + .13 * float(i)) * 2. - 1.); p = turn(p, 1.0471976);
        v += exp(-abs(p.x - .3) * 30.) * (.6 - .08 * float(i)); p *= 1.7;
    }
    float grow = smoothstep(.42 + .05 * sin(t * .3), .0, edge + .16 * fbm(u * 6.));
    c = ink(c, white, v * grow * .55 + grow * .12);
    float g = corner(floor(u * 70.)); vec2 e = fract(u * 70.) - .5;
    return ink(c, vec3(1., 1., 1.), step(.95, g) * smoothstep(.3, 0., length(e)) * pow(.5 + .5 * sin(t * 2. + g * 900.), 6.) * (.2 + grow));
}
vec3 effect(vec2 uv, float aspect, float time) {
    int n = int(vUV.w + .5);
    if (n == 0) return fx_portal(uv, aspect, time);
    if (n == 1) return fx_shield(uv, aspect, time);
    if (n == 2) return fx_crystals(uv, aspect, time);
    if (n == 3) return fx_runes(uv, aspect, time);
    if (n == 4) return fx_dna(uv, aspect, time);
    if (n == 5) return fx_atom(uv, aspect, time);
    if (n == 6) return fx_reactor(uv, aspect, time);
    if (n == 7) return fx_pixels(uv, aspect, time);
    if (n == 8) return fx_vortex(uv, aspect, time);
    if (n == 9) return fx_sparks(uv, aspect, time);
    if (n == 10) return fx_magma(uv, aspect, time);
    if (n == 11) return fx_frost(uv, aspect, time);
    return BACK;
}
#elif MEGUI_PACK == 7

vec3 fx_caustics(vec2 u, float a, float t) {
    vec2 p = MOD(u * 6.2831853 + 100., 6.2831853) - 250., q = p; float v = 0.;
    for (int i = 0; i < 5; i++) {
        float f = (t * .4 + 23.) * (1. - 3.5 / float(i + 1));
        q = p + vec2(cos(f - q.x) + sin(f + q.y), sin(f - q.y) + cos(f + q.x));
        vec2 d = p / vec2(sin(q.x + f), cos(q.y + f));
        v += 200. / max(length(d), .001);
    }
    v = pow(abs(1.17 - pow(v * .2, 1.4)), 9.);
    vec3 c = ink(mix(base(u), ACCENT, .12), ACCENT, min(v, 1.4) * .4);
    return ink(c, vec3(1., 1., 1.), smoothstep(.8, 2.4, v) * .3);
}
vec3 fx_liquid(vec2 u, float a, float t) {
    vec2 p = u * 2.4;
    for (int i = 1; i < 5; i++) { float f = float(i); p += vec2(.55 / f * sin(f * p.y * 1.7 + t * .3 + f), .55 / f * cos(f * p.x * 1.5 + t * .26)); }
    float v = .5 + .5 * sin(p.x * 2.2 + p.y * 1.4), l = .5 + .5 * sin(p.x * 3.1 - p.y * 2.3);
    vec3 c = mix(BACK, mix(ACCENT, TWIN, l), smoothstep(.2, 1., v) * .6);
    c = mix(c, dim(BACK, .6), smoothstep(.4, 0., v) * .6);
    return ink(c, vec3(1., 1., 1.), pow(max(0., sin(p.x * 2.2 + p.y * 1.4 + .6)), 22.) * .4);
}
vec3 fx_origami(vec2 u, float a, float t) {
    vec2 p = turn(u, .3) * 4.5, id = floor(p), e = fract(p);
    float flip = MOD(id.x + id.y, 2.), d = flip < .5 ? e.x - e.y : e.x + e.y - 1., side = step(0., d);
    float h = corner(id * 2. + side + 80.), tilt = .5 + .5 * sin(t * .5 + h * 6.2831853);
    vec3 c = mix(mix(BACK, BACK2, h), mix(ACCENT, TWIN, corner(id + side * 9. + 30.)), .1 + .35 * tilt * h);
    c = dim(c, 1. - .28 * smoothstep(.35, 0., abs(d)) * side);
    c = ink(c, vec3(1., 1., 1.), smoothstep(.02, .0, abs(d)) * .16 + smoothstep(.02, 0., min(min(e.x, 1. - e.x), min(e.y, 1. - e.y))) * .1);
    return c;
}
vec3 fx_paper(vec2 u, float a, float t) {
    vec3 c = base(u);
    for (int i = 0; i < 6; i++) {
        float f = float(i), y = .12 + f * .16 + .07 * sin(u.x * (2.1 + f * .4) + f * 2. + t * .12) + .035 * sin(u.x * 5. - f + t * .09), d = u.y - y;
        c = dim(c, 1. - .5 * exp(-max(-d, 0.) * 26.) * step(d, 0.));
        c = mix(c, mix(mix(BACK2, ACCENT, .12 + f * .11), TWIN, f * .05), smoothstep(-.0015, .0015, d));
        c = ink(c, vec3(1., 1., 1.), exp(-abs(d - .002) * 500.) * .16);
    }
    return ink(c, vec3(1., 1., 1.), (corner(floor(u * 420.)) - .5) * .035);
}
vec3 fx_moire(vec2 u, float a, float t) {
    vec2 q = u - vec2(.5 * a, .5), s = vec2(.16 * cos(t * .17), .11 * sin(t * .23));
    float n = 150., v = sin(length(q - s) * n) * sin(length(q + s) * n), w = smoothstep(-.35, .35, v);
    vec3 c = ink(base(u), mix(ACCENT, TWIN, clamp(length(q) * 1.5, 0., 1.)), w * .34);
    return ink(c, ACCENT, exp(-dot(q, q) * 6.) * .14);
}
vec3 fx_zebra(vec2 u, float a, float t) {
    float n = fbm(u * 1.7 + vec2(t * .02, 0.)), v = sin((u.y * 5. + n * 9. + u.x * 1.2) * 4.), on = smoothstep(-.12, .12, v);
    vec3 c = mix(dim(BACK, .7), mix(BACK2, ACCENT, .3 + .3 * u.y), on);
    return ink(c, vec3(1., 1., 1.), smoothstep(.16, 0., abs(v)) * .1);
}
vec3 fx_waveform(vec2 u, float a, float t) {
    vec3 c = ink(base(u), ACCENT, exp(-sq(u.y - .5) * 16.) * .14);
    float x = u.x / a;
    for (int i = 0; i < 9; i++) {
        float f = float(i), amp = .24 * sin(3.14159 * clamp(x, 0., 1.)) * (.35 + .65 * vnoise(vec2(t * .6 + f * .2, 2.)));
        float y = .5 + amp * sin(x * (9. + f * .5) + t * 1.3 + f * .24) * cos(x * 4. - t * .5 + f * .13), d = abs(u.y - y);
        c = ink(c, mix(ACCENT, TWIN, f / 8.), smoothstep(.0045, .001, d) * (.75 - f * .06) + exp(-d * 70.) * .07);
    }
    return c;
}
vec3 fx_orbs(vec2 u, float a, float t) {
    vec3 c = base(u);
    for (int i = 0; i < 8; i++) {
        float f = float(i), h = corner(vec2(f, 4.)), s = .07 + .13 * h;
        vec2 at = vec2((.08 + .84 * fract(f * .618)) * a + .05 * sin(t * (.2 + .1 * h) + f), .5 + .36 * sin(t * (.13 + .08 * h) + f * 2.3)), q = (u - at) / s;
        float r = length(q), on = smoothstep(1.01, .98, r), z = sqrt(max(1. - r * r, 0.)), light = clamp(dot(vec3(q, z), vec3(-.5, -.62, .6)), 0., 1.);
        vec3 color = mix(ACCENT, TWIN, corner(vec2(f, 9.)));
        c = dim(c, 1. - .35 * exp(-dot(q - vec2(.1, .3), q - vec2(.1, .3)) * 1.1) * (1. - on));
        c = mix(c, mix(dim(BACK, .6), color, .15 + .85 * light), on);
        c = ink(c, vec3(1., 1., 1.), on * (pow(light, 30.) * .8 + pow(1. - z, 4.) * .18));
    }
    return c;
}
vec3 fx_beams(vec2 u, float a, float t) {
    vec3 c = base(u);
    for (int i = 0; i < 7; i++) {
        float f = float(i), h = corner(vec2(f, 3.)), x = (f + .5) / 7. * a + .07 * sin(t * .25 + f * 1.7), d = abs(u.x + (u.y - .5) * .22 - x), w = .02 + .06 * h;
        float run = pow(.5 + .5 * sin(u.y * 3. - t * (.8 + h) + f * 2.), 3.);
        c = ink(c, mix(ACCENT, TWIN, h), smoothstep(w, w * .85, d) * (.12 + .22 * run) + exp(-abs(d - w) * 260.) * (.2 + .6 * run) + exp(-max(d - w, 0.) * 22.) * .08);
    }
    return c;
}
vec3 fx_scales(vec2 u, float a, float t) {
    vec3 c = BACK; float n = 6.;
    vec2 p = u * vec2(n, n * 4.2); float row = floor(p.y);
    for (int k = 0; k >= -1; k--) {
        float y = row + float(k), x = p.x + .5 * MOD(y, 2.), id = floor(x); vec2 q = vec2(fract(x) - .5, (p.y - y) / 4.2);
        float r = length(vec2(q.x, q.y)), on = step(0., p.y - y) * smoothstep(.51, .495, r), h = corner(vec2(id + 9., y + 9.));
        float shine = pow(.5 + .5 * sin(id * .7 + y * .45 - t * .9), 5.);
        vec3 one = mix(mix(BACK, BACK2, .7), mix(ACCENT, TWIN, h), .12 + .3 * r + .4 * shine);
        c = mix(c, ink(one, vec3(1., 1., 1.), smoothstep(.4, .49, r) * .14), on);
    }
    return c;
}
vec3 fx_terrazzo(vec2 u, float a, float t) {
    vec3 c = mix(BACK, BACK2, .6 + .1 * vnoise(u * 60.));
    for (int k = 0; k < 3; k++) {
        float f = float(k), n = 5. + f * 5.; vec2 p = u * n + f * 7. + vec2(t * .02 * (3. - f), 0.), id = floor(p), q = fract(p) - .5 - (spot(id + 20.) - .5) * .4;
        float h = corner(id + f * 17. + 3.), g = ATAN2(q.y, q.x) + h * 9., r = length(q) * (1. + .22 * cos(g * 3.) + .12 * cos(g * 5. + h * 7.));
        vec3 color = h < .35 ? ACCENT : h < .6 ? TWIN : h < .8 ? mix(BACK2, vec3(1., 1., 1.), .35) : dim(BACK, .4);
        c = mix(c, mix(c, color, .75), smoothstep(.0, -.03, r - .15 - .15 * h) * step(.15, h));
    }
    return c;
}
vec3 fx_satin(vec2 u, float a, float t) {
    vec2 q = turn(u, .5);
    float f = q.y * 3. + .7 * sin(q.x * 2.2 + t * .22) + .35 * sin(q.x * 4.7 - t * .17 + q.y * 3.), s = sin(f * 3.14159), k = cos(f * 3.14159 + .6 * sin(q.x * 3.));
    vec3 c = mix(dim(BACK, .75), mix(BACK2, ACCENT, .55), .5 + .5 * s);
    c = dim(c, 1. - .4 * pow(max(0., -k), 3.));
    return ink(c, mix(ACCENT, vec3(1., 1., 1.), .55), pow(max(0., s * k), 2.) * .8);
}
vec3 effect(vec2 uv, float aspect, float time) {
    int n = int(vUV.w + .5);
    if (n == 0) return fx_caustics(uv, aspect, time);
    if (n == 1) return fx_liquid(uv, aspect, time);
    if (n == 2) return fx_origami(uv, aspect, time);
    if (n == 3) return fx_paper(uv, aspect, time);
    if (n == 4) return fx_moire(uv, aspect, time);
    if (n == 5) return fx_zebra(uv, aspect, time);
    if (n == 6) return fx_waveform(uv, aspect, time);
    if (n == 7) return fx_orbs(uv, aspect, time);
    if (n == 8) return fx_beams(uv, aspect, time);
    if (n == 9) return fx_scales(uv, aspect, time);
    if (n == 10) return fx_terrazzo(uv, aspect, time);
    if (n == 11) return fx_satin(uv, aspect, time);
    return BACK;
}
#endif
