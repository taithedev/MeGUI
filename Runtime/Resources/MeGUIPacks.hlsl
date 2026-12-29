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
#elif MEGUI_PACK == 8

vec3 fx_raindrops(vec2 u, float a, float t) {
    vec2 far = u * 3. + vec2(0., t * .02);
    vec3 c = ink(base(u), mix(ACCENT, TWIN, vnoise(far)), fbm(far) * .55);
    for (int i = 0; i < 3; i++) {
        float f = float(i), n = 8. + f * 6.;
        vec2 g = u * vec2(n, n * .5);
        float h = corner(vec2(floor(g.x), f + 40.));
        g.y += h * 9. - t * (.1 + .2 * h);
        float k = corner(vec2(floor(g.x) + 300. * f, floor(g.y) + 5000.)), on = step(.4, k), s = .1 + .15 * k;
        vec2 q = vec2(fract(g.x) - .5 - (k - .7) * .5, (fract(g.y) - .7) * 2.);
        float r = length(q), drop = smoothstep(s, s * .8, r) * on;
        c = ink(c, ACCENT, smoothstep(s * .5, 0., abs(q.x)) * smoothstep(-1.3, 0., q.y) * step(q.y, 0.) * on * .22);
        c = mix(c, dim(c, .55), drop * smoothstep(.4, -1., (q.x + q.y) / s));
        c = ink(c, mix(ACCENT, vec3(1., 1., 1.), .7), drop * (smoothstep(0., 1.3, (q.x + q.y) / s) * .5 + exp(-dot(q / s + .35, q / s + .35) * 14.) * .8));
    }
    return c;
}
vec3 fx_candles(vec2 u, float a, float t) {
    vec3 c = dim(base(u), .85);
    for (int i = 0; i < 9; i++) {
        float f = float(i), h = corner(vec2(f, 3.)), w = .018 + .012 * corner(vec2(f, 9.)), flick = .9 + .1 * sin(t * 9. + f * 5.) * sin(t * 5.3 + f * 2.);
        vec2 q = u - vec2((.055 + .111 * f + .02 * (h - .5)) * a, .6 + .3 * h);
        c = ink(c, vec3(1., .55, .2), exp(-length(q + vec2(0., .04)) * 7.) * .42 * flick);
        c = mix(c, mix(mix(BACK2, ACCENT, .45), vec3(1., .72, .42), exp(-max(q.y, 0.) * 9.) * .75), cover(max(abs(q.x) - w, -q.y)) * (1. - .35 * smoothstep(0., w, q.x)));
        vec2 p = vec2(q.x + .006 * sin(t * 3. + f * 2.) * clamp(-q.y * 18., 0., 1.), q.y + .036);
        float e = length(vec2(p.x / (.013 * clamp(.55 + p.y * 14., .15, 1.)), p.y / (.034 * flick)));
        c = mix(c, mix(vec3(1., .5, .1), vec3(1., .95, .7), smoothstep(1., .2, e)), smoothstep(1.05, .8, e));
    }
    return c;
}
vec3 fx_sunrays(vec2 u, float a, float t) {
    vec2 q = u - vec2(.12 * a, -.18);
    float g = ATAN2(q.y, q.x), r = length(q), ray = vnoise(vec2(g * 9. + t * .06, 4. + t * .08)) * .6 + vnoise(vec2(g * 24. - t * .09, 30.)) * .4;
    vec3 c = ink(base(u), mix(ACCENT, vec3(1., .9, .6), .45), smoothstep(.3, .85, ray) * exp(-r * .85) * 1.1 + exp(-r * 4.) * .7);
    return ink(c, vec3(1., .95, .8), sky(u + vec2(t * .012, 9. - t * .007), 20., t) * (.2 + ray) * .8);
}
vec3 fx_dandelion(vec2 u, float a, float t) {
    vec3 c = ink(base(u), mix(ACCENT, vec3(1., .9, .6), .3), exp(-distance(u, vec2(.8 * a, .2)) * 2.6) * .4);
    for (int i = 0; i < 20; i++) {
        float f = float(i), h = corner(vec2(f, 2.)), s = .028 + .05 * h * h;
        vec2 at = vec2(fract(corner(vec2(f, 5.)) + t * (.006 + .012 * h)) * 1.2 * a - .1 * a, fract(corner(vec2(f, 11.)) - t * .011) * 1.3 - .15 + .03 * sin(t * .5 + f * 2.)), q = turn(u - at, .35 * sin(t * .4 + f)) / s;
        float r = length(q), g = ATAN2(q.y, q.x);
        float fan = pow(.5 + .5 * cos(g * 16.), 5.) * smoothstep(1., .85, r) * smoothstep(.12, .3, r) * smoothstep(.1, -.1, q.y);
        float stem = smoothstep(.06, .02, abs(q.x)) * step(0., q.y) * step(q.y, 1.);
        c = ink(c, mix(ACCENT, vec3(1., 1., 1.), .7 * (1. - smoothstep(.4, .6, dot(BACK, vec3(.299, .587, .114))))), (fan * .9 + exp(-r * r * 5.) * .22 + stem * .55 + exp(-sq(q.x * 9.) - sq((q.y - 1.05) * 5.))) * (.4 + .6 * h));
    }
    return c;
}
vec3 fx_meadow(vec2 u, float a, float t) {
    vec3 c = mix(base(u), mix(BACK2, ACCENT, .4), smoothstep(.1, .9, u.y));
    c = ink(c, mix(ACCENT, vec3(1., .9, .6), .5), exp(-distance(u, vec2(.72 * a, .34)) * 4.) * .5);
    for (int i = 0; i < 4; i++) {
        float f = float(i), x = u.x * (30. - f * 5.) + f * 3.7;
        for (int k = 0; k < 5; k++) {
            float id = floor(x) + float(k) - 2., h = corner(vec2(id + 60., f)), up = (1.02 - u.y) / (.5 - f * .085 + .13 * (h - .5));
            float lean = up * up * (.75 * sin(t * .8 + id * .3 + f) + 1.3 * (h - .5)), w = .36 * (1. - up);
            float blade = smoothstep(w, w - .14, abs(x - id - .5 - lean)) * step(up, 1.);
            c = mix(c, mix(mix(ACCENT, vec3(.25, .75, .4), .45), dim(BACK, .6), .25 + f * .18 - up * .2), blade);
        }
    }
    for (int w2 = 0; w2 < 9; w2++) {
        float f = float(w2), h = corner(vec2(f, 21.));
        vec2 q = u - vec2(fract(h + .03 * sin(t * .3 + f)) * a, .45 + .4 * corner(vec2(f, 8.)) + .03 * sin(t * .7 + f * 2.));
        c = ink(c, vec3(1., .95, .55), exp(-dot(q, q) * 9000.) * (.5 + .5 * sin(t * 1.4 + f * 4.)));
    }
    return c;
}
vec3 fx_pond(vec2 u, float a, float t) {
    vec3 c = mix(base(u), mix(BACK2, ACCENT, .35), fbm(u * 3. + t * .04) * .9);
    for (int i = 0; i < 5; i++) {
        float f = float(i), life = t * .11 + f * .2, age = fract(life), r = distance(u, spot(vec2(f, floor(life) + 3.)) * vec2(a, 1.));
        c = ink(c, ACCENT, (smoothstep(.012, 0., abs(r - age * .42)) + .5 * smoothstep(.012, 0., abs(r - age * .3))) * sq(1. - age) * .6);
    }
    for (int w2 = 0; w2 < 11; w2++) {
        float f = float(w2), h = corner(vec2(f, 4.)), s = .055 + .075 * h;
        vec2 at = vec2(fract(f * .381 + .07) * a, fract(f * .618 + .1)) + .006 * vec2(sin(t * .4 + f), cos(t * .33 + f * 2.)), q = turn(u - at, h * 6.3 + .06 * sin(t * .3 + f)) / s;
        float r = length(q), g = ATAN2(q.y, q.x), leaf = smoothstep(1., .95, r) * smoothstep(.2, .27, abs(g));
        c = dim(c, 1. - .35 * smoothstep(1.25, .8, length(u - at - vec2(.012, .016)) / s));
        c = mix(c, mix(mix(ACCENT, vec3(.2, .65, .35), .6), BACK, .3 + .25 * h) * (.82 + .18 * abs(cos(g * 5.))) * (.85 + .2 * r), leaf);
        float petal = .5 * (.62 + .38 * abs(cos(g * 4.)));
        c = mix(c, mix(vec3(1., .96, .98), TWIN, clamp(r * 1.4, 0., .7)), smoothstep(petal, petal - .05, r) * step(.62, h));
        c = mix(c, vec3(1., .85, .35), smoothstep(.13, .09, r) * step(.62, h));
    }
    return c;
}
vec3 fx_moonlake(vec2 u, float a, float t) {
    float shore = .6, m = distance(u, vec2(.62 * a, .26));
    vec3 c = mix(dim(BACK, .85), mix(BACK2, ACCENT, .3), smoothstep(0., shore, u.y)), pale = mix(ACCENT, vec3(1., 1., .95), .75);
    c = ink(c, vec3(1., 1., 1.), sky(u, 32., t) * .7);
    c = ink(c, pale, cover(m - .085) * (.95 - .25 * vnoise(u * 22.)) + exp(-m * 6.) * .35);
    c = mix(c, mix(dim(BACK, .7), ACCENT, .12), cover(shore - .05 - .16 * fbm(vec2(u.x * 2.4, 2.)) - u.y));
    c = mix(c, dim(BACK, .55), cover(shore + .03 - .1 * fbm(vec2(u.x * 5., 9.)) - u.y));
    float d = max(u.y - shore, 0.), lines = vnoise(vec2(u.x * 7. / (.25 + d), 26. * log(d + .06) - t * .7));
    vec3 lake = mix(mix(BACK2, ACCENT, .3), dim(BACK, .8), smoothstep(0., .4, d));
    lake = ink(lake, ACCENT, smoothstep(.6, .9, lines) * .18);
    lake = ink(lake, pale, smoothstep(.45, .8, lines) * exp(-sq((u.x - .62 * a) / (.05 + d * .35))) * .9);
    return mix(c, lake, cover(shore - u.y));
}
vec3 fx_dawn(vec2 u, float a, float t) {
    vec3 c = mix(mix(BACK, ACCENT, .12), mix(ACCENT, vec3(1., .7, .45), .6), smoothstep(.05, 1.05, u.y) * .75);
    float r = distance(u, vec2(.5 * a, .8 - .02 * sin(t * .1)));
    c = ink(c, vec3(1., .85, .6), cover(r - .13) * .75 + exp(-r * 3.) * .5);
    c = mix(c, mix(mix(BACK2, TWIN, .35), vec3(1., .8, .7), .25), smoothstep(.45, .8, fbm(vec2(u.x * 1.5 + t * .012, u.y * 9.))) * .5);
    for (int i = 0; i < 8; i++) {
        float f = float(i), h = corner(vec2(f, 6.)), s = .012 + .012 * h, side = sin(t * (3. + h * 2.) + f * 2.);
        vec2 q = (u - vec2(fract(.15 + f * .05 + h * .12 + t * .008) * 1.2 * a - .1 * a, .24 + .16 * h + .03 * sin(f * 3.) + .01 * sin(t * .4 + f))) / s;
        float x = abs(q.x), wing = -x * (.7 + .5 * side) + x * x * (.6 + .25 * side);
        c = mix(c, dim(BACK, .4), smoothstep(.2, .08, abs(q.y - wing)) * step(x, 1.) * .85);
    }
    return c;
}
vec3 fx_beach(vec2 u, float a, float t) {
    float edge = .52 + .06 * sin(t * .45) + .07 * vnoise(vec2(u.x * 2.6, 3. + t * .15)) + .012 * sin(u.x * 11. + t * .8), d = edge - u.y;
    vec3 sand = mix(BACK2, vec3(.93, .77, .53), .5) * (.94 + .1 * corner(floor(u * 300.))) * (.92 + .14 * fbm(u * 5.));
    vec3 c = dim(sand, 1. - .32 * smoothstep(-.17, 0., d));
    c = mix(c, mix(mix(BACK, ACCENT, .75), vec3(.35, .85, .85), .3 * exp(-max(d, 0.) * 7.)) * (.8 + .35 * fbm(u * vec2(5., 9.) + vec2(t * .08, -t * .1))), smoothstep(0., .02, d) * (.75 + .25 * smoothstep(0., .2, d)));
    float foam = smoothstep(.03, 0., abs(d - .006) - .012 * vnoise(u * 30.)) + smoothstep(.52, .7, fbm(u * 13. + vec2(0., t * .12))) * exp(-max(d, 0.) * 8.) * step(0., d);
    float back = smoothstep(.02, 0., abs(d - .2 - .05 * vnoise(vec2(u.x * 4., t * .2)))) * smoothstep(.35, .7, vnoise(vec2(u.x * 9., t * .3)));
    return mix(c, vec3(1., 1., 1.), clamp(foam * .85 + back * .5, 0., 1.) * .85);
}
vec3 fx_candyfloss(vec2 u, float a, float t) {
    vec3 c = mix(mix(BACK, ACCENT, .3), mix(BACK, TWIN, .4), u.y);
    c = ink(c, vec3(1., 1., 1.), sky(u, 18., t) * .5);
    for (int i = 0; i < 5; i++) {
        float f = float(i), n = 6. - f * .7, x = u.x * n + f * 2.3 + t * .03 * (1. + f * .5), top = 0.;
        for (int k = 0; k < 3; k++) {
            float g = x * (1. + float(k) * .37) + float(k) * 4.1, h = corner(vec2(floor(g) + 20., f * 5. + float(k)));
            top = max(top, sqrt(max(0., .25 - sq(fract(g) - .5))) * (.85 + .45 * h));
        }
        float d = .34 + .16 * f - top / n * 1.15 - u.y;
        vec3 puff = mix(mix(ACCENT, TWIN, MOD(f, 2.) * .8), vec3(1., .95, 1.), .4);
        c = mix(c, mix(puff, mix(BACK2, puff, .45), clamp(-d * 4.5, 0., 1.)), cover(d));
    }
    return c;
}
vec3 fx_embers(vec2 u, float a, float t) {
    float heat = fbm(vec2(u.x * 4., u.y * 3. + t * .25));
    vec3 c = ink(dim(base(u), .75), vec3(1., .36, .1), pow(clamp(u.y, 0., 1.), 3.) * (.4 + heat) * .95), hot = mix(vec3(1., .55, .15), ACCENT, .2);
    c = mix(c, dim(c, .5), smoothstep(.5, .8, fbm(u * vec2(2., 3.) + vec2(t * .03, t * .12))) * .5);
    for (int i = 0; i < 34; i++) {
        float f = float(i), h = corner(vec2(f, 3.)), life = fract(corner(vec2(f, 19.)) + t * (.04 + .07 * h)), s = .0025 + .005 * h * h;
        vec2 q = u - vec2(fract(corner(vec2(f, 7.)) + .05 * sin(t * (.4 + h) + f) * life) * a, 1.05 - life * 1.1);
        c = ink(c, hot, (exp(-dot(q, q) / (s * s)) * 1.4 + exp(-length(q) / (s * 4.)) * .4) * (1. - life) * (.65 + .35 * sin(t * 7. * h + f * 9.)));
    }
    return c;
}
vec3 fx_hills(vec2 u, float a, float t) {
    vec3 c = mix(base(u), mix(BACK2, ACCENT, .35), smoothstep(0., .7, u.y));
    c = mix(c, mix(BACK2, vec3(1., 1., 1.), .35), smoothstep(.5, .8, fbm(vec2(u.x * 2. + t * .02, u.y * 6.))) * smoothstep(.55, .1, u.y) * .6);
    for (int i = 0; i < 4; i++) {
        float f = float(i), x = u.x * (1.5 - f * .12) + f * 5. + t * .004 * (f + 1.), n = 9. - f * 1.6, id = floor(x * n), h = corner(vec2(id + 70., f));
        float y = .5 + f * .13 + .05 * sin(x * 2.1) + .03 * sin(x * 4.7 + f), mid = (id + .5 + .4 * (h - .5)) / n, ground = .5 + f * .13 + .05 * sin(mid * 2.1) + .03 * sin(mid * 4.7 + f);
        vec3 k = mix(mix(ACCENT, vec3(.3, .75, .4), .5), BACK, .62 - f * .14);
        vec2 q = vec2((x - mid) / (1.5 - f * .12), u.y - ground);
        float s = (.012 + .016 * h) * (1. + f * .5), tree = min(length(q + vec2(.004 * sin(t + id), s * 1.9)) - s, max(abs(q.x) - s * .16, abs(q.y + s * .6) - s * 1.1));
        c = mix(c, mix(k, dim(BACK, .6), .35), cover(tree) * step(.35, h));
        c = mix(c, mix(k * 1.12, k * .8, clamp((u.y - y) * 3.5, 0., 1.)), cover(y - u.y));
        c = mix(c, mix(BACK2, ACCENT, .3), exp(-max(u.y - y, 0.) * 16.) * step(y, u.y) * (.32 - f * .06));
    }
    return c;
}
vec3 fx_balloons(vec2 u, float a, float t) {
    vec3 c = mix(base(u), mix(BACK2, ACCENT, .45), smoothstep(0., 1.1, u.y));
    c = mix(c, mix(BACK2, vec3(1., 1., 1.), .4), smoothstep(.48, .8, fbm(vec2(u.x * 1.7 + t * .015, u.y * 4.))) * .5);
    for (int i = 0; i < 9; i++) {
        float f = float(i), h = corner(vec2(f, 5.)), s = .03 + .055 * h * h + .005 * f;
        vec2 at = vec2((.07 + .86 * fract(f * .381 + .2)) * a + .02 * sin(t * .2 + f), 1.3 - fract(corner(vec2(f, 12.)) + t * (.008 + .008 * h)) * 1.7), q = (u - at) / s;
        float r = length(vec2(q.x, q.y * (q.y > 0. ? .8 : 1.))), narrow = q.y > 0. ? 1. - .45 * q.y * q.y : 1., gore = q.x / max(.05, sqrt(max(0., 1. - q.y * q.y * .7)));
        float skin = smoothstep(1., .96, length(vec2(q.x / max(narrow, .2), q.y * (q.y > 0. ? .82 : 1.)))), stripe = step(0., sin(gore * 7.5 + 1.57));
        vec3 k = mix(mix(ACCENT, rainbow(h + .1), .6), vec3(1., .97, .9), stripe * .8);
        c = mix(c, k * (.72 + .4 * smoothstep(.9, -.9, q.x + q.y * .5)), skin);
        c = mix(c, dim(BACK, .5), smoothstep(.05, .01, abs(abs(q.x) - .26 + (q.y - 1.2) * .2)) * step(1.1, q.y) * step(q.y, 1.6) * .8);
        c = mix(c, vec3(.55, .36, .2), smoothstep(.05, 0., max(abs(q.x) - .2, abs(q.y - 1.72) - .15)));
        c = ink(c, vec3(1., .7, .3), exp(-dot(q - vec2(0., 1.25), q - vec2(0., 1.25)) * 14.) * (.35 + .35 * sin(t * 2. + f * 5.)));
    }
    return c;
}
vec3 fx_bamboo(vec2 u, float a, float t) {
    vec3 c = ink(base(u), mix(ACCENT, vec3(.6, 1., .6), .4), exp(-distance(u, vec2(.55 * a, .3)) * 2.4) * .5);
    for (int i = 0; i < 13; i++) {
        float f = float(i), near = f / 13., h = corner(vec2(f, 8.)), w = .008 + .02 * near, seg = .13 + .08 * h;
        float x = u.x - fract(f * .618 + .05) * a - .02 * (1. - u.y) * sin(t * .5 + f * 1.7), y = u.y / seg + h * 5., knot = abs(fract(y) - .5) * 2.;
        vec3 k = mix(mix(BACK2, ACCENT, .35), mix(ACCENT, vec3(.4, .8, .35), .55), near);
        float round = clamp(1. - sq(x / w), 0., 1.);
        c = mix(c, k * (.45 + .65 * sqrt(round)) * (1. - .45 * smoothstep(.9, .97, knot) * smoothstep(1.01, .98, knot)), cover(abs(x) - w - w * .18 * smoothstep(.9, 1., knot)) * (.35 + .65 * near));
        for (int j = 0; j < 3; j++) {
            float g = float(j), side = MOD(g + f, 2.) * 2. - 1.;
            vec2 q = turn(vec2(x - side * w, u.y - .18 - .27 * g - .1 * h), -side * (.5 + .12 * sin(t * .9 + f + g)) + (side < 0. ? 3.14159 : 0.));
            float l = .07 + .07 * near, p = q.x / l;
            c = mix(c, k * (.75 + .3 * step(0., q.y)), cover(abs(q.y) - .16 * l * p * (1. - p) * 3. * step(0., p) * step(p, 1.)) * step(.01, p) * step(p, 1.) * (.3 + .7 * near));
        }
    }
    return c;
}
vec3 fx_zen(vec2 u, float a, float t) {
    float flow = u.y * 34. + .8 * sin(u.x * 2. + t * .05), ring = 0., k = 0.;
    vec3 c = mix(BACK2, mix(BACK, vec3(.9, .82, .7), .4), .7);
    for (int i = 0; i < 4; i++) {
        float f = float(i), s = .06 + .05 * corner(vec2(f, 2.));
        float r = length((u - vec2((.16 + .24 * f) * a, .3 + .42 * fract(f * .618 + .3))) * vec2(1., 1.15)), near = smoothstep(s + .115, s + .105, r);
        flow = mix(flow, r * 34. / .8, near);
    }
    float rake = .5 + .5 * sin(flow * 6.28318);
    c = mix(dim(c, .8), c * 1.12, rake) * (.97 + .06 * corner(floor(u * 280.)));
    c = ink(c, ACCENT, .1 + .1 * sin(u.x * 1.5 + t * .15));
    for (int w2 = 0; w2 < 4; w2++) {
        float f = float(w2), s = .06 + .05 * corner(vec2(f, 2.));
        vec2 q = (u - vec2((.16 + .24 * f) * a, .3 + .42 * fract(f * .618 + .3))) * vec2(1., 1.15);
        float r = length(q) + .012 * vnoise(q * 14. + f * 9.);
        c = dim(c, 1. - .45 * smoothstep(s * 1.35, s * .8, length(q - vec2(.014, .02))));
        c = mix(c, mix(mix(BACK2, ACCENT, .2), vec3(.5, .5, .52), .45) * (.7 + .55 * smoothstep(s, -s, q.x + q.y)) * (.9 + .2 * fbm(q * 30. + f)), cover(r - s));
    }
    return c;
}
vec3 effect(vec2 uv, float aspect, float time) {
    int n = int(vUV.w + .5);
    if (n == 0) return fx_raindrops(uv, aspect, time);
    if (n == 1) return fx_candles(uv, aspect, time);
    if (n == 2) return fx_sunrays(uv, aspect, time);
    if (n == 3) return fx_dandelion(uv, aspect, time);
    if (n == 4) return fx_meadow(uv, aspect, time);
    if (n == 5) return fx_pond(uv, aspect, time);
    if (n == 6) return fx_moonlake(uv, aspect, time);
    if (n == 7) return fx_dawn(uv, aspect, time);
    if (n == 8) return fx_beach(uv, aspect, time);
    if (n == 9) return fx_candyfloss(uv, aspect, time);
    if (n == 10) return fx_embers(uv, aspect, time);
    if (n == 11) return fx_hills(uv, aspect, time);
    if (n == 12) return fx_balloons(uv, aspect, time);
    if (n == 13) return fx_bamboo(uv, aspect, time);
    if (n == 14) return fx_zen(uv, aspect, time);
    return BACK;
}
#elif MEGUI_PACK == 9

// 1 inside of a box with its middle at 0, soft by one pixel. n = how many units are on the height of the shape.
float slab(vec2 q, vec2 s, float n) { vec2 d = abs(q) - s; return clamp(.5 - max(d.x, d.y) * vRect.w / n, 0., 1.); }
// The signs of playing cards: 0 heart, 1 diamond, 2 spade, 3 club. Below 0 is inside.
float suit(vec2 q, float k) {
    if (k > .5 && k < 1.5) return abs(q.x) * 1.35 + abs(q.y) - .95;
    if (k > 2.5) {
        float d = min(length(q - vec2(0., -.42)) - .4, length(vec2(abs(q.x), q.y) - vec2(.45, .15)) - .4);
        return min(d, max(abs(q.x) - .07 - .22 * sq(max(q.y, 0.)), abs(q.y - .4) - .5));
    }
    vec2 p = k < .5 ? vec2(abs(q.x), -q.y) : vec2(abs(q.x), q.y + .12);
    float d = p.y + p.x > .75 ? length(p - vec2(.42, .33)) - .5 : max(p.x * .75 - p.y * .62 - .52, p.y - .75);
    return k < .5 ? d : min(d, max(abs(q.x) - .06 - .2 * sq(max(q.y, 0.)), abs(q.y - .45) - .47));
}
vec3 fx_bricks(vec2 u, float a, float t) {
    vec2 g = u * vec2(6., 13.);
    g.x += .5 * MOD(floor(g.y), 2.);
    vec2 id = floor(g), q = fract(g) - .5;
    float h = corner(id), gap = min((.5 - abs(q.x)) / 6., (.5 - abs(q.y)) / 13.), face = smoothstep(.003, .008, gap);
    vec3 k = mix(mix(BACK2, ACCENT, .28 + .25 * h), vec3(.7, .35, .25), .25) * (.8 + .3 * fbm(g * 3.));
    vec3 c = mix(dim(BACK, .7), k * (1. + .25 * (q.y < 0. ? 1. : -1.) * smoothstep(.02, .006, gap)), face);
    float light = exp(-distance(u, vec2((.5 + .35 * sin(t * .25)) * a, .4 + .2 * sin(t * .33))) * 2.2);
    return ink(dim(c, .55 + .45 * light), ACCENT, light * .16 * face);
}
vec3 fx_dungeon(vec2 u, float a, float t) {
    vec2 g = u * vec2(5., 8.);
    g.x += corner(vec2(floor(g.y), 3.));
    vec2 id = floor(g), q = fract(g) - .5;
    float gap = min((.5 - abs(q.x)) / 5., (.5 - abs(q.y)) / 8.) + .008 * (vnoise(g * 5.) - .5), face = smoothstep(.004, .02, gap);
    vec3 c = mix(dim(BACK, .45), mix(BACK2, vec3(.5, .5, .55), .22 + .2 * corner(id)) * (.6 + .7 * fbm(g * 2.5)), face), fire = vec3(1., .52, .18);
    float lit = .25;
    for (int i = 0; i < 3; i++) {
        float f = float(i), r = distance(u, vec2((.16 + .34 * f) * a, .38));
        lit += exp(-r * 3.4) * (1. + .12 * sin(t * 8. + f * 4.) * sin(t * 5.1 + f));
    }
    c = ink(dim(c, clamp(lit, 0., 1.)), fire, clamp(lit - .25, 0., 1.) * .3);
    for (int w2 = 0; w2 < 3; w2++) {
        float f = float(w2);
        vec2 p = u - vec2((.16 + .34 * f) * a, .38);
        c = mix(c, vec3(.3, .2, .13), cover(max(abs(p.x) - .008 + .03 * max(p.y - .02, 0.), abs(p.y - .08) - .06)));
        p += vec2(.01 * sin(t * 6. + f * 3. + p.y * 30.) * clamp(-p.y * 14., 0., 1.), .02);
        float e = length(vec2(p.x / (.024 * clamp(.7 + p.y * 9., .1, 1.)), p.y / (.052 + .006 * sin(t * 11. + f))));
        c = mix(c, mix(fire, vec3(1., .93, .6), smoothstep(.9, .2, e)), smoothstep(1.05, .7, e));
    }
    return c;
}
vec3 fx_invaders(vec2 u, float a, float t) {
    vec3 c = ink(dim(base(u), .8), vec3(1., 1., 1.), sky(u, 30., t) * .4);
    float beat = floor(t * 1.5), march = abs(MOD(beat, 16.) - 8.);
    vec2 g = (u - vec2((march - 4.) * .012, .06)) * 8., id = floor(g), q = (fract(g) - .5) * 11.;
    if (id.y >= 0. && id.y < 5. && u.x > .06 && u.x < a - .06) {
        vec2 p = vec2(floor(abs(q.x)), floor(q.y + 4.)), body = vec2(p.x, p.y);
        float on = step(p.x, 4.) * step(0., p.y) * step(p.y, 7.), kind = id.y, wave = MOD(beat, 2.);
        float cell = step(.42 + .07 * abs(p.y - 3.5) + .05 * p.x, corner(body + vec2(kind * 17. + 3., 90. + (p.y > 5. ? wave * 7. : 0.))));
        cell = max(cell, step(p.x, 2.) * step(1., p.y) * step(p.y, 4.));
        if (p.y > 1.5 && p.y < 2.5 && p.x > .5 && p.x < 1.5) cell = 0.;
        c = ink(c, mix(ACCENT, TWIN, id.y / 4.), on * cell * step(.12, corner(id + vec2(1., floor(t / 40.) * 9.))) * .9);
    }
    float x = (.5 + .36 * sin(t * .5)) * a, shot = fract(t * .7), from = (.5 + .36 * sin((t - shot / .7) * .5)) * a;
    c = ink(c, mix(ACCENT, vec3(1., 1., 1.), .5), max(slab(u - vec2(x, .93), vec2(.045, .012), 1.), slab(u - vec2(x, .912), vec2(.01, .018), 1.)));
    return ink(c, vec3(1., 1., 1.), slab(u - vec2(from, .9 - shot * .9), vec2(.0025, .014), 1.));
}
vec3 fx_blocks(vec2 u, float a, float t) {
    float n = 18.;
    vec2 g = u * n, id = floor(g), q = fract(g) - .5;
    vec3 c = ink(base(u), ACCENT, (1. - slab(q, vec2(.47, .47), n)) * .08);
    float pile = floor(corner(vec2(id.x, 6.)) * 3.5 + 1.5 * corner(vec2(floor(id.x / 3.), 2.))), on = step(n - pile, id.y), hue = corner(vec2(floor(id.x / 2.), floor(id.y / 2.) + 7.));
    for (int i = 0; i < 9; i++) {
        float f = float(i), life = t * (.05 + .03 * corner(vec2(f, 1.))) + corner(vec2(f, 4.)), turnNr = floor(life), kind = floor(corner(vec2(f, turnNr + 10.)) * 5.);
        vec2 p = id - vec2(floor(corner(vec2(f + 50., turnNr)) * (n * a - 3.)), floor(fract(life) * (n + 6.)) - 4.);
        float x = p.x, y = p.y, hit = 0.;
        if (kind < .5) hit = step(0., x) * step(x, 1.) * step(0., y) * step(y, 1.);
        else if (kind < 1.5) hit = step(0., y) * step(y, 3.) * step(abs(x), .1);
        else if (kind < 2.5) hit = max(step(0., x) * step(x, 2.) * step(abs(y), .1), step(abs(x - 1.), .1) * step(abs(y - 1.), .1));
        else if (kind < 3.5) hit = max(step(1., x) * step(x, 2.) * step(abs(y), .1), step(0., x) * step(x, 1.) * step(abs(y - 1.), .1));
        else hit = max(step(0., y) * step(y, 2.) * step(abs(x), .1), step(abs(x - 1.), .1) * step(abs(y - 2.), .1));
        if (hit > .5) { on = 1.; hue = kind / 5.; }
    }
    vec3 k = mix(ACCENT, rainbow(hue), .5);
    float edge = max(abs(q.x), abs(q.y)), high = step(.36, edge) * (q.x + q.y < 0. ? 1. : -1.);
    return mix(c, mix(k, high > 0. ? vec3(1., 1., 1.) : BACK, abs(high) * .35), on * slab(q, vec2(.47, .47), n) * .9);
}
vec3 fx_pong(vec2 u, float a, float t) {
    vec3 c = base(u), k = mix(ACCENT, vec3(1., 1., 1.), .35 * (1. - smoothstep(.4, .6, dot(BACK, vec3(.299, .587, .114)))));
    c = ink(c, ACCENT, slab(vec2(u.x - .5 * a, fract(u.y * 14.) / 14. - .035), vec2(.003, .018), 1.) * .5);
    for (int i = 11; i >= 0; i--) {
        float s = t - float(i) * .035, x = abs(fract(s * .21) * 2. - 1.), y = abs(fract(s * .137 + .3) * 2. - 1.);
        vec2 at = vec2(.07 * a + x * .86 * a, .08 + y * .84);
        if (i == 0) {
            float hold = abs(fract((floor(t * .42 + 1.) / .42) * .137 + .3) * 2. - 1.), way = smoothstep(.5, .95, fract(t * .42));
            c = ink(c, k, slab(u - vec2(.045 * a, .5 + (y - .5) * .84 * (1. - .75 * x)), vec2(.009, .085), 1.));
            c = ink(c, k, slab(u - vec2(a - .045 * a, .5 + (y - .5) * .84 * (.25 + .75 * x)), vec2(.009, .085), 1.));
            c = ink(c, k, exp(-distance(u, at) * 16.) * .4);
        }
        c = ink(c, i == 0 ? k : ACCENT, slab(u - at, vec2(.016, .016), 1.) * (i == 0 ? 1. : .22 * (1. - float(i) / 12.)));
    }
    return c;
}
vec3 fx_hearts(vec2 u, float a, float t) {
    vec3 c = ink(base(u), mix(ACCENT, vec3(1., .3, .5), .5), exp(-sq(u.y - 1.1) * 2.5) * .35);
    for (int i = 0; i < 26; i++) {
        float f = float(i), h = corner(vec2(f, 3.)), s = .014 + .05 * h * h, life = fract(corner(vec2(f, 9.)) + t * (.02 + .03 * (1. - h)));
        vec2 q = turn(u - vec2(corner(vec2(f, 14.)) * a + .03 * sin(t * .6 + f), 1.1 - life * 1.25), .3 * sin(t * .7 + f * 2.)) / (s * (1. + .08 * sin(t * 3. + f)));
        float d = suit(q, 0.);
        vec3 k = mix(mix(ACCENT, vec3(1., .25, .45), .55), TWIN, .4 * corner(vec2(f, 22.)));
        c = ink(c, k, exp(-max(d, 0.) * 3.) * .18);
        c = mix(c, mix(k, vec3(1., .9, .95), smoothstep(.5, 0., distance(q, vec2(-.4, -.4))) * .7), smoothstep(.04, -.04, d) * (.45 + .5 * h) * smoothstep(1., .75, life));
    }
    return c;
}
vec3 fx_coins(vec2 u, float a, float t) {
    vec3 c = ink(base(u), mix(ACCENT, vec3(1., .8, .3), .6), exp(-distance(u, vec2(.5 * a, 1.1)) * 1.8) * .4), gold = mix(vec3(1., .76, .22), ACCENT, .15);
    for (int i = 0; i < 24; i++) {
        float f = float(i), h = corner(vec2(f, 6.)), s = .02 + .032 * h, w = cos(t * (1.6 + h) + f * 2.4);
        vec2 q = (u - vec2(corner(vec2(f, 2.)) * a, fract(corner(vec2(f, 10.)) + t * (.05 + .06 * h)) * 1.2 - .1)) / s;
        float wide = max(abs(w), .08), r = length(vec2(q.x / wide, q.y)), rim = length(vec2((q.x - .12 * (w > 0. ? 1. : -1.) * (1. - wide)) / wide, q.y));
        c = mix(c, gold * .5, smoothstep(1.03, .97, rim));
        c = mix(c, gold * (.8 + .35 * smoothstep(-.6, .6, w * q.x / wide - q.y * .5)), smoothstep(1.03, .97, r));
        c = mix(c, gold * .62, smoothstep(.05, .02, abs(r - .76)) + smoothstep(.05, .0, max(abs(q.x / wide) - .1, abs(q.y) - .42)));
        c = ink(c, vec3(1., 1., .85), smoothstep(1., .9, r) * pow(max(0., cos(t * (1.6 + h) + f * 2.4 + .3)), 40.) * .8);
    }
    return c;
}
vec3 fx_cards(vec2 u, float a, float t) {
    vec2 g = turn(u - vec2(.5 * a, .5), .785) * 5. + vec2(t * .06, t * .06), id = floor(g), q = turn(fract(g) - .5, -.785);
    float k = MOD(id.x + 2. * MOD(id.y, 2.) + 400., 4.), h = corner(id + 300.), d = suit(q / .27, k), light = .5 + .5 * sin(t * .8 + h * 6.3);
    vec3 c = mix(base(u), mix(BACK2, ACCENT, .14), MOD(id.x + id.y, 2.));
    c = ink(c, ACCENT, smoothstep(.018, .0, .5 - max(abs(fract(g.x) - .5), abs(fract(g.y) - .5))) * .25);
    vec3 red = mix(ACCENT, vec3(1., .3, .4), .55);
    return mix(ink(c, red, exp(-max(d, 0.) * 5.) * .2 * light), k < 1.5 ? red : mix(ACCENT, vec3(.85, .9, 1.), .5), smoothstep(.05, -.05, d) * (.4 + .5 * light));
}
vec3 fx_target(vec2 u, float a, float t) {
    vec3 c = ink(base(u), ACCENT, exp(-distance(u, vec2(.5 * a, .5)) * 2.) * .25);
    for (int i = 0; i < 7; i++) {
        float f = float(i), life = t * .16 + f * .143 + corner(vec2(f, 1.)) * .1, nr = floor(life), p = fract(life), h = corner(vec2(f, nr + 3.));
        float s = (.07 + .08 * h) * smoothstep(0., .08, p) * smoothstep(1., .93, p) + .0001;
        vec2 at = vec2((.1 + .8 * fract(f * .381 + nr * .27)) * a, .16 + .68 * corner(vec2(nr + 9., f))), q = (u - at) / s;
        float r = length(q), ring = MOD(floor(r * 5.), 2.);
        c = dim(c, 1. - .3 * smoothstep(1.2, .9, length(q - vec2(.08, .1))));
        c = mix(c, mix(vec3(.97, .97, .95), mix(ACCENT, vec3(1., .2, .2), .45), 1. - ring) * (.9 + .15 * smoothstep(1., -1., q.x + q.y)), smoothstep(1.02, .98, r));
        vec2 hit = vec2(.22 * sin(f * 9.), .18 * cos(f * 5.));
        c = mix(c, dim(BACK, .3), smoothstep(.09, .06, distance(q, hit)) * step(.45, p));
        c = ink(c, vec3(1., .9, .6), exp(-sq(length(q - hit) - (p - .45) * 6.) * 30.) * step(.45, p) * exp(-(p - .45) * 22.));
    }
    return c;
}
vec3 fx_comic(vec2 u, float a, float t) {
    vec2 q = u - vec2(.5 * a, .5);
    float r = length(q), g = ATAN2(q.y, q.x), nr = floor(t * 6.), ray = floor((g + 3.14159) * 14.), h = corner(vec2(ray, nr));
    vec3 c = mix(mix(BACK2, ACCENT, .45), mix(BACK, ACCENT, .15), smoothstep(.1, .8, r));
    vec2 dots = turn(u, .5) * 48.;
    c = mix(c, mix(ACCENT, vec3(1., 1., 1.), .25), smoothstep(.06, -.06, length(fract(dots) - .5) - .52 * smoothstep(.15, .95, r)) * .55);
    float thin = abs(fract((g + 3.14159) * 14.) - .5), from = .36 + .35 * h;
    c = mix(c, dim(BACK, .35), smoothstep(.02, 0., thin - .34 * smoothstep(from, from + .6, r)) * step(.25, h) * step(from, r));
    float star = .2 + .055 * abs(fract(g * 1.9099 + t * .05) - .5) * 4. + .008 * sin(nr * 3.);
    c = mix(c, dim(BACK, .35), cover(r - star - .016));
    c = mix(c, mix(vec3(1., .9, .3), ACCENT, .25), cover(r - star));
    return mix(c, vec3(1., 1., .92), cover(r - star * .72));
}
vec3 fx_ledwall(vec2 u, float a, float t) {
    float n = 34.;
    vec2 id = floor(u * n), q = fract(u * n) - .5, p = (id + .5) / n;
    float wave = .5 + .22 * sin(p.x * 4. + t * 1.1) + .12 * sin(p.x * 9. - t * 1.7), v = smoothstep(.0, .5, p.y - wave) + smoothstep(.05, .0, abs(p.y - wave)) + .6 * smoothstep(.72, .85, vnoise(p * 5. + vec2(t * .3, -t * .2)));
    v = floor(clamp(v, 0., 1.) * 5.) / 5.;
    float dotty = smoothstep(.4, .3, length(q));
    vec3 k = mix(ACCENT, TWIN, clamp(p.y * 1.2 - .1 + .2 * sin(t * .4), 0., 1.));
    return ink(ink(dim(base(u), .7), k, dotty * (.07 + v)), k, exp(-dot(q, q) * 3.) * v * .25);
}
vec3 fx_vinyl(vec2 u, float a, float t) {
    vec2 q = u - vec2(.5 * a, .5);
    float r = length(q), g = ATAN2(q.y, q.x), groove = .5 + .5 * sin(r * 520. + .4 * sin(g * 3.));
    vec3 c = ink(base(u), ACCENT, exp(-max(r - .43, 0.) * 7.) * .3);
    c = dim(c, 1. - .5 * smoothstep(.5, .43, length(q - vec2(.012, .02))));
    float shine = pow(abs(cos(g - .8)), 26.) + .6 * pow(abs(cos(g + .7 + .1 * sin(t))), 40.);
    vec3 disk = vec3(.045, .045, .055) * (.7 + .6 * groove) + mix(ACCENT, vec3(1., 1., 1.), .4) * shine * (.1 + .12 * groove) * (1. - smoothstep(.008, .0, abs(MOD(r, .075) - .037)) * .6);
    c = mix(c, disk, cover(r - .43));
    vec2 p = turn(q, -t * 1.6);
    float g2 = ATAN2(p.y, p.x);
    vec3 label = mix(ACCENT, TWIN, step(0., p.y) * .7) * (.85 + .15 * step(.02, abs(r - .11)));
    label = mix(label, vec3(1., 1., 1.), slab(p - vec2(0., -.07), vec2(.055, .006), 1.) * .85 + slab(p - vec2(0., .075), vec2(.035, .004), 1.) * .7 + smoothstep(.004, 0., abs(r - .135)) * step(0., cos(g2 * 20.)) * .5);
    c = mix(c, label, cover(r - .15));
    return mix(c, BACK, cover(r - .012));
}
vec3 fx_finish(vec2 u, float a, float t) {
    float w = sin(u.x * 4. - t * 1.6 + u.y * 1.2), w2 = sin(u.x * 7.3 - t * 2.3 - u.y * 2.);
    vec2 g = (u + vec2(.02 * w2, .035 * w + .015 * w2)) * 8.;
    float odd = MOD(floor(g.x) + floor(g.y), 2.), slope = cos(u.x * 4. - t * 1.6 + u.y * 1.2) * .7 + cos(u.x * 7.3 - t * 2.3 - u.y * 2.) * .3;
    vec3 c = mix(mix(dim(BACK, .7), ACCENT, .06), mix(ACCENT, vec3(1., 1., 1.), .35), odd);
    c = dim(c, .72 + .28 * smoothstep(-1., .3, slope));
    return ink(c, vec3(1., 1., 1.), pow(max(0., slope), 6.) * .25);
}
vec3 fx_dice(vec2 u, float a, float t) {
    vec2 g = u * 5. + vec2(t * .05, 0.), id = floor(g), q = (fract(g) - .5) * 2.;
    float h = corner(id + 90.), turns = t * (.12 + .1 * h) + h * 7., nr = floor(turns), roll = smoothstep(.0, .12, fract(turns));
    q = turn(q, (1. - roll) * 1.57 + .12 * (h - .5)) * (1. + .25 * sin(roll * 3.14159));
    float n = floor(corner(vec2(id.x + 40. * id.y, nr + 5.)) * 6.) + 1.;
    vec2 b = max(abs(q) - vec2(.46, .46), 0.);
    float d = length(b) - .2;
    vec3 c = ink(base(u), ACCENT, exp(-max(d, 0.) * 5.) * .1), k = h > .6 ? mix(ACCENT, TWIN, corner(id + 7.)) : mix(BACK2, vec3(1., 1., 1.), .82);
    c = dim(c, 1. - .4 * smoothstep(.2, -.05, length(max(abs(q - vec2(.07, .1)) - vec2(.46, .46), 0.)) - .2));
    c = mix(c, k * (.86 + .2 * smoothstep(.7, -.7, q.x + q.y)), smoothstep(.02, -.02, d));
    float pips = MOD(n, 2.) > .5 ? length(q) : 9.;
    if (n > 1.5) pips = min(pips, min(distance(q, vec2(-.34, -.34)), distance(q, vec2(.34, .34))));
    if (n > 3.5) pips = min(pips, min(distance(q, vec2(.34, -.34)), distance(q, vec2(-.34, .34))));
    if (n > 5.5) pips = min(pips, min(distance(q, vec2(-.34, 0.)), distance(q, vec2(.34, 0.))));
    return mix(c, h > .6 ? vec3(1., 1., 1.) : vec3(.1, .1, .14), smoothstep(.125, .095, pips));
}
vec3 fx_platforms(vec2 u, float a, float t) {
    float n = 96.;
    vec2 p = (floor(u * n) + .5) / n;
    vec3 c = mix(mix(BACK, ACCENT, .22), mix(BACK2, TWIN, .35), smoothstep(0., 1., p.y));
    c = mix(c, mix(BACK2, vec3(1., 1., 1.), .55), step(.57, vnoise(vec2(p.x * 4. + t * .08, floor(p.y * 14.) * .9))) * step(.08, p.y) * step(p.y, .34) * .6);
    for (int i = 0; i < 2; i++) {
        float f = float(i), x = p.x * (2. + f) + t * (.05 + .05 * f) + f * 9.;
        c = mix(c, mix(mix(BACK2, ACCENT, .4), BACK, .2 + .25 * f), step(.62 + .1 * f - .2 * abs(fract(x * .5) - .5) - .16 * abs(fract(x * .83 + .3) - .5), p.y));
    }
    float x = p.x + floor(t * .12 * n) / n;
    vec2 g = vec2(x, p.y) * 12., id = floor(g), q = fract(g);
    float hole = step(.88, corner(vec2(floor(id.x / 2.), 4.))), part = floor(id.x / 4.), high = 5. + floor(corner(vec2(part, 8.)) * 4.), there = step(.45, corner(vec2(part, 15.))) * step(MOD(id.x, 4.), 2.);
    float ground = step(10., id.y) * (1. - hole), shelf = there * step(abs(id.y - high), .1);
    vec3 earth = mix(vec3(.62, .4, .25), BACK2, .3) * (.8 + .3 * step(.5, corner(floor(g * 8.)))), grass = mix(ACCENT, vec3(.35, .85, .4), .5);
    c = mix(c, id.y < 10.5 && q.y < .3 + .12 * step(.5, corner(vec2(floor(g.x * 8.), 3.))) ? grass : earth, ground);
    c = mix(c, (q.x < .12 || q.y < .12 ? mix(ACCENT, vec3(1., 1., 1.), .5) : q.x > .88 || q.y > .88 ? dim(ACCENT, .5) : mix(ACCENT, vec3(1., .7, .3), .35)), shelf);
    float spin = max(.15, abs(cos(t * 2.5 + id.x))), coin = length(vec2((q.x - .5) / spin, q.y - .55));
    return mix(c, coin > .2 ? vec3(.95, .65, .15) : vec3(1., .88, .4), there * step(abs(id.y - high + 1.), .1) * step(coin, .32));
}
vec3 effect(vec2 uv, float aspect, float time) {
    int n = int(vUV.w + .5);
    if (n == 0) return fx_bricks(uv, aspect, time);
    if (n == 1) return fx_dungeon(uv, aspect, time);
    if (n == 2) return fx_invaders(uv, aspect, time);
    if (n == 3) return fx_blocks(uv, aspect, time);
    if (n == 4) return fx_pong(uv, aspect, time);
    if (n == 5) return fx_hearts(uv, aspect, time);
    if (n == 6) return fx_coins(uv, aspect, time);
    if (n == 7) return fx_cards(uv, aspect, time);
    if (n == 8) return fx_target(uv, aspect, time);
    if (n == 9) return fx_comic(uv, aspect, time);
    if (n == 10) return fx_ledwall(uv, aspect, time);
    if (n == 11) return fx_vinyl(uv, aspect, time);
    if (n == 12) return fx_finish(uv, aspect, time);
    if (n == 13) return fx_dice(uv, aspect, time);
    if (n == 14) return fx_platforms(uv, aspect, time);
    return BACK;
}
#elif MEGUI_PACK == 10

vec2 hand(float a) { vec2 m = MOUSE; return m.x < -1. || m.y < -1. || m.x > a + 1. || m.y > 2. ? vec2(.5 * a, .5) : m; } // the mouse, or the middle when it is somewhere else
vec3 fx_torch(vec2 u, float a, float t) {
    vec2 m = hand(a), g = u * 15., id = floor(vec2(g.x + .5 * MOD(floor(g.y), 2.), g.y)), q = fract(vec2(g.x + .5 * MOD(floor(g.y), 2.), g.y)) - .5;
    float d = distance(u, m), light = exp(-d * d * (9. - 3. * HIT)) * (1. + .06 * sin(t * 9.) * sin(t * 5.3)), edge = smoothstep(.5, .43, max(abs(q.x), abs(q.y) * 1.05));
    vec3 wall = mix(BACK, BACK2, .25 + .3 * corner(id)) * (.75 + .25 * edge);
    float relief = dot(normalize(m - u + .001), sign(q) * step(.4, abs(q))) * edge;
    return ink(dim(wall, .55), mix(ACCENT, vec3(1., .85, .6), .55), light * (.35 + .5 * edge + .25 * relief));
}
vec3 fx_magnet(vec2 u, float a, float t) {
    vec2 m = hand(a), id = floor(u * 22.), at = (id + .5) / 22., q = (u - at) * 22., to = m - at;
    float d = length(to), g = ATAN2(to.y, to.x) + (1. - exp(-d * 3.)) * (vnoise(at * 3. + t * .1) - .5) * 3. + HIT * 1.57 * exp(-d * 4.);
    q = turn(q, -g);
    float near = exp(-d * 3.2), bar = smoothstep(.09, .03, abs(q.y)) * smoothstep(.12 + .3 * near, .08 + .26 * near, abs(q.x));
    return ink(base(u), mix(ACCENT, TWIN, step(0., q.x)), bar * (.18 + .9 * near));
}
vec3 fx_wake(vec2 u, float a, float t) {
    vec2 m = hand(a) - PUSH * .1;
    float d = distance(u, m), h = 0.;
    h += sin(d * 46. - t * 6.) * exp(-d * 4.5) * (.45 + 1.4 * HIT + MUSIC);
    h += .28 * sin(dot(u, vec2(9., 5.)) + t * .8) + .22 * sin(dot(u, vec2(-6., 11.)) - t * .65);
    float e = cos(d * 46. - t * 6.) * exp(-d * 4.5) * (.45 + 1.4 * HIT + MUSIC) + .3 * cos(dot(u, vec2(9., 5.)) + t * .8);
    return ink(mix(base(u), mix(BACK2, ACCENT, .25), .5 + .28 * h), mix(ACCENT, vec3(1., 1., 1.), .4), pow(max(e, 0.), 3.) * .5);
}
vec3 fx_dotwave(vec2 u, float a, float t) {
    vec2 m = hand(a), id = floor(u * 30.), at = (id + .5) / 30., q = u - at;
    float d = distance(at, m), ring = exp(-sq((d - (1. - HIT) * 1.3) * 9.)) * HIT;
    float s = .10 + .24 * exp(-d * d * 14.) + .32 * ring + .12 * MUSIC * (.5 + .5 * sin(d * 20. - t * 8.));
    return ink(base(u), mix(ACCENT, TWIN, clamp(d, 0., 1.)), smoothstep(s + .05, s - .05, length(q) * 30.) * (.22 + 1.4 * (s - .1)));
}
vec3 fx_jelly(vec2 u, float a, float t) {
    vec2 m = hand(a);
    float v = 0.;
    for (int i = 0; i < 6; i++) {
        float f = float(i), h = corner(vec2(f, 3.));
        vec2 at = vec2((.12 + .76 * fract(f * .381 + .1)) * a, .2 + .6 * h) + .1 * vec2(sin(t * (.4 + .1 * f) + f), cos(t * (.33 + .08 * f) + f * 2.)) - PUSH * (.12 + .1 * h);
        at += (m - at) * .22 * exp(-distance(m, at) * 3.);
        v += sq((.11 + .05 * h) * (1. + .35 * MUSIC + .15 * HIT)) / max(dot(u - at, u - at), .0004);
    }
    v += .006 / max(dot(u - m, u - m), .0006);
    float in_ = smoothstep(.95, 1.05, v), rim = exp(-sq((v - 1.1) * 3.));
    return ink(mix(base(u), mix(ACCENT, TWIN, u.y), in_ * .72), vec3(1., 1., 1.), rim * in_ * .35);
}
vec3 fx_bassline(vec2 u, float a, float t) {
    vec2 q = u - vec2(.5 * a, .5) + PUSH * .05;
    float r = length(q), g = ATAN2(q.y, q.x) / 6.28318 + .5, n = 72., id = floor(g * n), f = abs(fract(g * n) - .5);
    float up = abs(id / n - .5) * 2., v = MUSIC * (.35 + .65 * vnoise(vec2(up * 9., t * 5.))) + .08 * vnoise(vec2(up * 6., t * .8)) + .1 * HIT;
    float bar = smoothstep(.36, .28, f) * step(.2, r) * smoothstep(.21 + v * .32, .2 + v * .32, r);
    return ink(ink(base(u), ACCENT, exp(-r * 5.) * (.1 + .6 * MUSIC)), mix(ACCENT, TWIN, up), bar * .9);
}
vec3 fx_pulsegrid(vec2 u, float a, float t) {
    vec2 g = u * 12., id = floor(g), q = abs(fract(g) - .5);
    float h = corner(id), on = smoothstep(1. - MUSIC * .75 - .3 * HIT, 1.02 - MUSIC * .5 - .3 * HIT, vnoise(vec2(h * 90., t * (1. + h)))), d = distance(u, hand(a));
    float tile = smoothstep(.46, .42, max(q.x, q.y));
    return ink(dim(base(u), .92), mix(ACCENT, TWIN, h), tile * (.05 + .85 * on + .45 * exp(-d * d * 30.)));
}
vec3 fx_keystorm(vec2 u, float a, float t) {
    vec3 c = base(u);
    for (int i = 0; i < 3; i++) {
        float f = float(i), n = 26. + 14. * f, col = floor(u.x * n), h = corner(vec2(col, f + 1.)), x = abs(fract(u.x * n) - .5);
        float y = fract(u.y * .5 - t * (.10 + .22 * h) + h * 7.), tail = pow(y, 14. - 8. * HIT);
        c = ink(c, mix(ACCENT, TWIN, h), tail * smoothstep(.2, .02, x) * (.16 + 1.1 * HIT * step(.3, h) + .4 * MUSIC) * (1. - .25 * f));
    }
    return c;
}
vec3 fx_shockwave(vec2 u, float a, float t) {
    vec2 m = hand(a), q = u - m;
    float d = length(q), wave = exp(-sq((d - (1. - HIT) * 1.5) * 8.)) * HIT;
    vec2 p = u + q / max(d, .001) * wave * .09 - PUSH * .04, g = abs(fract(p * 14.) - .5);
    float line_ = smoothstep(.46, .5, max(g.x, g.y));
    return ink(ink(base(u), ACCENT, line_ * (.13 + .2 * exp(-d * 3.))), mix(ACCENT, vec3(1., 1., 1.), .4), wave * (.25 + .6 * line_));
}
vec3 fx_gravity(vec2 u, float a, float t) {
    vec2 m = hand(a), q = u - m;
    float d = length(q), pull = (.012 + .02 * HIT) / max(d, .04);
    vec2 p = m + turn(q, pull * 3.) * (1. - pull) + vec2(t * .012, 0.) - PUSH * .06;
    float s = sky(p, 16., t) + .7 * sky(p + 9., 30., t) + .4 * sky(p + 23., 52., t);
    vec3 c = ink(mix(BACK, BACK2, .3 * fbm(p * 2.2)), mix(vec3(1., 1., 1.), ACCENT, .35), s);
    c = ink(c, ACCENT, exp(-sq((d - .09) * 34.)) * (.55 + .5 * MUSIC));
    return dim(c, smoothstep(.03, .085, d) * .85 + .15);
}
vec3 fx_slosh(vec2 u, float a, float t) {
    vec2 m = hand(a);
    vec3 c = base(u);
    for (int i = 0; i < 4; i++) {
        float f = float(i), x = u.x / a - .5;
        float y = .46 + .13 * f + x * PUSH.x * (1.2 - .2 * f) + PUSH.y * .12 + .022 * sin(u.x * (5. + f) + t * (1. + .3 * f) + f * 2.) * (1. + 3. * abs(PUSH.x) + 2. * MUSIC);
        y += .05 * exp(-sq((u.x - m.x) * 6.)) * sin(t * 5. - f) * (.3 + 1.5 * HIT);
        c = mix(c, mix(mix(BACK2, ACCENT, .3 + .18 * f), BACK, .12), smoothstep(-.002, .002, u.y - y) * .62);
        c = ink(c, mix(ACCENT, vec3(1., 1., 1.), .5), exp(-abs(u.y - y) * 260.) * .4);
    }
    return c;
}
vec3 fx_grass(vec2 u, float a, float t) {
    vec2 m = hand(a);
    vec3 c = mix(BACK, BACK2, u.y * .5);
    for (int i = 0; i < 4; i++) {
        float f = float(i), n = 58. - 9. * f, foot = 1.02 + .02 * f, y = foot - u.y;
        float wind = .05 * sin(t * 1.1 + u.x * 3. + f) + .03 * sin(t * 2.7 + u.x * 8.) - PUSH.x * .3 + .12 * MUSIC * sin(t * 6. + u.x * 5.), near = (u.x - m.x) * exp(-sq((u.x - m.x) * 4.)) * exp(-max(.6 - m.y, 0.) * 5.) * 1.1;
        float x = u.x - (wind + near) * y * y * 4., id = floor(x * n), h = corner(vec2(id, f + 4.)), tall = .16 + .22 * h + .05 * (3. - f);
        float blade = smoothstep(.5, .3, abs(fract(x * n) - .5) / max(1. - y / tall, .001)) * step(y, tall);
        c = mix(c, mix(mix(BACK2, ACCENT, .28 + .2 * f), TWIN, h * .22) * (.55 + .6 * y / tall), blade);
    }
    return c;
}
vec3 fx_voiceprint(vec2 u, float a, float t) {
    float x = u.x / a, v = MUSIC, env = sin(x * 3.14159), y = u.y - .5;
    vec3 c = ink(base(u), ACCENT, exp(-abs(y) * 7.) * (.06 + .3 * v));
    for (int i = 0; i < 5; i++) {
        float f = float(i), k = 1. - f * .18, w = (sin(x * (13. + f * 2.) + t * (3. + f * .7)) * .6 + sin(x * (29. - f * 3.) - t * 4.2) * .4) * env * env * (.012 + .3 * v + .06 * HIT) * k;
        c = ink(c, mix(ACCENT, TWIN, f * .25), smoothstep(.006 + .002 * v, .0, abs(y - w)) * k * .85);
    }
    return c;
}
vec3 fx_speaker(vec2 u, float a, float t) {
    vec2 q = u - vec2(.5 * a, .5), m = hand(a) - vec2(.5 * a, .5);
    float r = length(q), kick = MUSIC * .035 + HIT * .012;
    vec2 mesh = abs(fract(turn(u, .785) * 58.) - .5);
    vec3 c = dim(base(u), .72 + .28 * smoothstep(.2, .3, max(mesh.x, mesh.y)));
    vec3 cone = mix(BACK2, BACK, .55);
    c = mix(c, dim(cone, .55), cover(r - .43));
    c = mix(c, mix(cone, ACCENT, .06) * (.85 + .3 * dot(normalize(q + .0001), normalize(m + .001))), cover(r - .39));
    c = ink(c, ACCENT, exp(-sq((r - .39 - kick) * 70.)) * (.25 + .8 * MUSIC));
    c = mix(c, dim(cone, .8 - .3 * smoothstep(.14, .3, r)), cover(r - .3 - kick));
    c = mix(c, mix(cone, ACCENT, .4), cover(r - .12 - kick * 1.4));
    return ink(c, vec3(1., 1., 1.), exp(-dot(q - m * .06 + .03, q - m * .06 + .03) * 700.) * .25);
}
vec3 fx_lens(vec2 u, float a, float t) {
    vec2 m = hand(a), q = u - m;
    float size = .16 + .03 * HIT + .03 * MUSIC, d = length(q) / size, in_ = step(d, 1.);
    vec2 p = mix(u, m + q * (.45 + .4 * d * d), in_) + vec2(t * .01, 0.) - PUSH * .03, g = p * 9., id = floor(g);
    float way = step(.5, corner(id)), k = min(abs(length(fract(g) - vec2(way, 0.)) - .5), abs(length(fract(g) - vec2(1. - way, 1.)) - .5));
    vec3 c = ink(mix(base(u), mix(BACK, ACCENT, .07), in_), ACCENT, smoothstep(.13, .09, k) * (.16 + .5 * in_));
    c = ink(c, vec3(1., 1., 1.), exp(-sq((d - .98) * 26.)) * .4 + in_ * exp(-dot(q / size + .45, q / size + .45) * 14.) * .3);
    return dim(c, 1. - .25 * smoothstep(1.35, 1., d) * step(1., d));
}
vec3 fx_swarm(vec2 u, float a, float t) {
    vec2 m = hand(a);
    vec3 c = base(u);
    for (int i = 0; i < 26; i++) {
        float f = float(i), h = corner(vec2(f, 7.)), g = t * (.5 + h) * (h > .5 ? 1. : -1.) + f * 2.4, far = .07 + .32 * corner(vec2(f, 19.)) + .22 * HIT + .1 * MUSIC * sin(t * 7. + f);
        vec2 at = m + far * vec2(cos(g), sin(g * 1.13)) + .03 * vec2(sin(t * 2.1 + f), cos(t * 1.7 + f)) - PUSH * (.1 + .25 * h);
        float d2 = dot(u - at, u - at);
        c = ink(c, mix(ACCENT, TWIN, h), exp(-d2 * 5200.) * .95 + exp(-d2 * 420.) * .14);
    }
    return c;
}
vec3 fx_parting(vec2 u, float a, float t) {
    vec2 m = hand(a);
    float d = u.x - m.x, open = (.05 + .07 * HIT) * exp(-d * d * 30.) * (d < 0. ? 1. : -1.) * smoothstep(1.2, .2, abs(u.y - m.y));
    float x = u.x + open + .012 * sin(u.y * 5. + t) - PUSH.x * .15 * u.y, fold = .5 + .5 * sin(x * 44. + .8 * sin(x * 9.));
    vec3 cloth = mix(mix(BACK2, ACCENT, .35), BACK, .55 - .5 * fold);
    return ink(cloth, mix(ACCENT, vec3(1., .95, .85), .5), exp(-d * d * 900.) * smoothstep(.9, .1, abs(u.y - m.y)) * .55 + pow(fold, 9.) * .09 + MUSIC * .1 * fold);
}
vec3 fx_tilt(vec2 u, float a, float t) {
    vec2 m = hand(a), id = floor(u * 9.), at = (id + .5) / 9., q = (u - at) * 9., to = m - at + PUSH * .5;
    float d = length(to), near = exp(-d * 2.4);
    vec2 lean = to / max(d, .001) * near;
    float s = .43 - .09 * near + .05 * HIT * near, box_ = max(abs(q.x - lean.x * .06), abs(q.y - lean.y * .06));
    float under = max(abs(q.x + lean.x * .13), abs(q.y + lean.y * .13));
    vec3 c = dim(base(u), 1. - .35 * smoothstep(s + .1, s - .06, under));
    vec3 k = mix(mix(BACK, BACK2, .5), ACCENT, .1 + .55 * near * near + .25 * MUSIC * corner(id));
    return mix(c, ink(k, vec3(1., 1., 1.), max(dot(lean, q), 0.) * .5), smoothstep(s + .012, s - .012, box_));
}
vec3 effect(vec2 uv, float aspect, float time) {
    int n = int(vUV.w + .5);
    if (n == 0) return fx_torch(uv, aspect, time);
    if (n == 1) return fx_magnet(uv, aspect, time);
    if (n == 2) return fx_wake(uv, aspect, time);
    if (n == 3) return fx_dotwave(uv, aspect, time);
    if (n == 4) return fx_jelly(uv, aspect, time);
    if (n == 5) return fx_bassline(uv, aspect, time);
    if (n == 6) return fx_pulsegrid(uv, aspect, time);
    if (n == 7) return fx_keystorm(uv, aspect, time);
    if (n == 8) return fx_shockwave(uv, aspect, time);
    if (n == 9) return fx_gravity(uv, aspect, time);
    if (n == 10) return fx_slosh(uv, aspect, time);
    if (n == 11) return fx_grass(uv, aspect, time);
    if (n == 12) return fx_voiceprint(uv, aspect, time);
    if (n == 13) return fx_speaker(uv, aspect, time);
    if (n == 14) return fx_lens(uv, aspect, time);
    if (n == 15) return fx_swarm(uv, aspect, time);
    if (n == 16) return fx_parting(uv, aspect, time);
    if (n == 17) return fx_tilt(uv, aspect, time);
    return BACK;
}
#elif MEGUI_PACK == 11

vec3 fx_linen(vec2 u, float a, float t) {
    float x = sin(u.x * 820.) * (.6 + .8 * vnoise(vec2(u.x * 160., u.y * 7.))), y = sin(u.y * 820.) * (.6 + .8 * vnoise(vec2(u.x * 7., u.y * 160.)));
    return ink(dim(base(u), .95 + .05 * x), mix(ACCENT, vec3(1., 1., 1.), .6), max(y, 0.) * .045 + .05 * vnoise(u * 3.));
}
vec3 fx_concrete(vec2 u, float a, float t) {
    float n = fbm(u * 5.) * .6 + fbm(u * 21. + 7.) * .4, hole = 1.;
    vec2 p = u * 2.2, q = fract(p) - .5;
    float seam = smoothstep(.492, .5, max(abs(q.x), abs(q.y)));
    for (int i = 0; i < 4; i++) { vec2 k = vec2(i < 2 ? -.38 : .38, MOD(float(i), 2.) < .5 ? -.38 : .38); hole = min(hole, smoothstep(.016, .022, distance(q, k))); }
    float pit = smoothstep(.80, .86, vnoise(u * 90.));
    return dim(mix(BACK, BACK2, .15 + .5 * n), (1. - .3 * seam) * (.5 + .5 * hole) * (1. - .14 * pit));
}
vec3 fx_woodgrain(vec2 u, float a, float t) {
    float board = floor(u.y * 6.), h = corner(vec2(board, 5.)), y = fract(u.y * 6.);
    vec2 p = vec2(u.x * .7 + h * 9., u.y * 6. + h * 30.);
    float ring = sin((p.y + fbm(vec2(p.x * 1.6, p.y * .8)) * 3.4) * 9.), fine = vnoise(vec2(u.x * 14. + h * 50., u.y * 420.));
    vec3 k = mix(mix(BACK2, ACCENT, .30 + .12 * h), BACK, .30 + .16 * ring + .16 * fine);
    float joint = smoothstep(.02, .0, min(y, 1. - y)) + smoothstep(.0025, .0, abs(fract(u.x * .45 + h) - .5) / .45);
    return dim(k, 1. - .45 * clamp(joint, 0., 1.));
}
vec3 fx_brushed(vec2 u, float a, float t) {
    float n = vnoise(vec2(u.x * 5., u.y * 700.)) * .6 + vnoise(vec2(u.x * 17., u.y * 330.)) * .4, s = exp(-sq((u.x / a - .3 - .5 * u.y + .02 * sin(t * .3)) * 3.));
    return ink(mix(BACK, BACK2, .3 + .3 * n), vec3(1., 1., 1.), s * (.06 + .10 * n));
}
vec3 fx_graphpaper(vec2 u, float a, float t) {
    vec2 s = abs(fract(u * 40.) - .5), b = abs(fract(u * 8.) - .5);
    float small_ = smoothstep(.5 - 40. / max(vRect.w, 1.) , .5, max(s.x, s.y)), big = smoothstep(.5 - 10. / max(vRect.w, 1.), .5, max(b.x, b.y));
    return mix(mix(BACK, BACK2, .12), ACCENT, small_ * .13 + big * .20);
}
vec3 fx_polka(vec2 u, float a, float t) {
    vec2 g = turn(u, .785) * 9.;
    return mix(mix(BACK, BACK2, .35), mix(ACCENT, BACK, .35), smoothstep(.02, -.02, length(fract(g) - .5) - .19) * .75);
}
vec3 fx_gingham(vec2 u, float a, float t) {
    vec2 s = step(.5, fract(u * 9.));
    float weave = .92 + .08 * step(.5, fract((u.x + u.y) * 130.));
    return mix(mix(BACK, BACK2, .1), mix(ACCENT, BACK2, .25), (s.x + s.y) * .27 * weave);
}
vec3 fx_herringbone(vec2 u, float a, float t) {
    vec2 g = u * 13.;
    float col = floor(g.x), up = MOD(col, 2.) < .5 ? 1. : -1., k = g.y * 1.6 + up * (fract(g.x) - .5) * 1.6 + col * .5, id = floor(k), f = fract(k);
    float gap = smoothstep(.07, .02, min(f, 1. - f)) + smoothstep(.05, .01, .5 - abs(fract(g.x) - .5));
    return dim(mix(mix(BACK, BACK2, .55), ACCENT, .06 + .16 * corner(vec2(col, id))), 1. - .4 * clamp(gap, 0., 1.));
}
vec3 fx_tartan(vec2 u, float a, float t) {
    vec2 g = fract(u * 3.2), wide = step(abs(g - .5), vec2(.17, .17)), thin = step(abs(abs(g - .5) - .36), vec2(.012, .012));
    float twill = step(.5, fract((u.x - u.y) * 95.));
    vec3 c = mix(BACK, BACK2, .5);
    c = mix(c, ACCENT, (wide.x * (.4 + .25 * twill) + wide.y * (.65 - .25 * twill)) * .5);
    return mix(c, mix(TWIN, vec3(1., 1., 1.), .35), (thin.x * twill + thin.y * (1. - twill)) * .6);
}
vec3 fx_blinds(vec2 u, float a, float t) {
    vec2 p = vec2(u.x - .35 * u.y, u.y + .12 * u.x);
    float win = smoothstep(.0, .04, p.x - .12 * a) * smoothstep(.0, .04, .82 * a - p.x) * smoothstep(.0, .05, p.y - .1) * smoothstep(.0, .05, .95 - p.y);
    float slat = smoothstep(.25, .42, abs(fract(p.y * 15. + .05 * sin(t * .4)) - .5)), post = 1. - smoothstep(.014, .006, abs(p.x - .47 * a));
    return ink(dim(base(u), .85), mix(ACCENT, vec3(1., .92, .75), .7), win * slat * post * (.26 + .04 * sin(t * .5)));
}
vec3 fx_leafshade(vec2 u, float a, float t) {
    float v = 0.;
    for (int i = 0; i < 3; i++) {
        float f = float(i);
        vec2 p = turn(u + .012 * vec2(sin(t * .7 + f), cos(t * .5 + f * 2.)), .5 + f * .9) * (4.5 + 1.5 * f), id = floor(p), q = turn(fract(p) - .5, (corner(id + f) - .5) * 1.5);
        v = max(v, smoothstep(.09, -.05, abs(q.y) - .24 * (1. - sq(q.x * 2.4))) * step(.35, corner(id + 40. + f)) * (1. - .22 * f));
    }
    return dim(ink(base(u), mix(ACCENT, vec3(1., .95, .8), .7), .12 * (1. - v)), 1. - .24 * v);
}
vec3 fx_corrugated(vec2 u, float a, float t) {
    float s = sin(u.x * 95. + .2 * vnoise(u * 20.)), l = cos(u.x * 95. - .7);
    return dim(ink(mix(BACK, BACK2, .45), mix(ACCENT, vec3(1., 1., 1.), .5), max(l, 0.) * .09), .87 + .13 * s);
}
vec3 fx_washi(vec2 u, float a, float t) {
    float v = 0.;
    for (int i = 0; i < 4; i++) { float f = float(i); vec2 p = turn(u, f * .8 + .3); v += smoothstep(.02, .0, abs(vnoise(vec2(p.x * 5. + f * 9., p.y * 26.)) - .5)) * step(.45, vnoise(p * 4. + f * 5.)); }
    return ink(mix(BACK, BACK2, .2 + .2 * fbm(u * 3.)), mix(ACCENT, vec3(1., 1., 1.), .65), v * .10);
}
vec3 fx_skylight(vec2 u, float a, float t) {
    float s = 0.;
    for (int i = 0; i < 4; i++) { float f = float(i), x = u.x - .3 * u.y - (.2 + .22 * f) * a; s += smoothstep(.09, .06, abs(x)) * (.6 + .4 * vnoise(vec2(f * 7., t * .15))); }
    return ink(dim(base(u), .9), mix(ACCENT, vec3(1., .95, .85), .6), s * .2 * smoothstep(1.15, .1, u.y) + .025 * smoothstep(.93, .97, vnoise(u * 46. + vec2(t * .3, -t * .2))) );
}
vec3 effect(vec2 uv, float aspect, float time) {
    int n = int(vUV.w + .5);
    if (n == 0) return fx_linen(uv, aspect, time);
    if (n == 1) return fx_concrete(uv, aspect, time);
    if (n == 2) return fx_woodgrain(uv, aspect, time);
    if (n == 3) return fx_brushed(uv, aspect, time);
    if (n == 4) return fx_graphpaper(uv, aspect, time);
    if (n == 5) return fx_polka(uv, aspect, time);
    if (n == 6) return fx_gingham(uv, aspect, time);
    if (n == 7) return fx_herringbone(uv, aspect, time);
    if (n == 8) return fx_tartan(uv, aspect, time);
    if (n == 9) return fx_blinds(uv, aspect, time);
    if (n == 10) return fx_leafshade(uv, aspect, time);
    if (n == 11) return fx_corrugated(uv, aspect, time);
    if (n == 12) return fx_washi(uv, aspect, time);
    if (n == 13) return fx_skylight(uv, aspect, time);
    return BACK;
}
#endif
