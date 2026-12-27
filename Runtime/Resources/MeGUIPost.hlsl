// Written by tools~/port.mjs from src/shader.h of the cpp branch.

#define vec2 float2
#define vec3 float3
#define vec4 float4
#define mix lerp
#define fract frac
#define ATAN2(y, x) atan2(y, x)
#define MOD(x, y) ((x) - (y) * floor((x) / (y)))

float lum(vec3 c) { return max(c.r, max(c.g, c.b)); }
vec4 post(vec2 p) {
    vec3 s = vec3(0., 0., 0.);
    if (uMode < .5) {
        for (int y = 0; y < 4; y++) for (int x = 0; x < 4; x++) s += SRC(p + (vec2(float(x), float(y)) * 2. - 3.) * uPx);
        return vec4(s / 16., 1.);
    }
    if (uMode < 1.5) {
        float w = 0.;
        for (int i = -8; i <= 8; i++) { float g = exp(-float(i * i) / 26.); s += SRC(p + uDir * uPx * float(i) * 1.35) * g; w += g; }
        return vec4(s / w, 1.);
    }
    if (uMode < 2.5) {
        s = SRC(p) * .25;
        for (int j = 0; j < 4; j++) {
            vec2 o = vec2(j < 2 ? -1. : 1., (j == 0 || j == 2) ? -1. : 1.);
            s += SRC(p + o * uPx) * .125 + SRC(p + vec2(o.x + o.y, o.x - o.y) * uPx) * .0625;
        }
        return vec4(s, 1.);
    }
    for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) s += SRC(p + vec2(float(x), float(y)) * uPx) * ((x == 0 ? 2. : 1.) * (y == 0 ? 2. : 1.) / 16.);
    if (uMode > 3.5) s *= 1. - .85 * clamp(lum(LIT(p)) * 1.4, 0., 1.);
    return vec4(s * uGain, 1.);
}
