// The shaders, written once in the part of GLSL and HLSL that both share. Each backend adds its own prelude.
// Used by render_gl.cpp, render_d3d11.cpp and render_d3d12.cpp, and handed out by mg_shader_source for custom renderers.
#pragma once

// ---- OpenGL 3.3 ---------------------------------------------------------------------

#define MG_GLSL_VERTEX R"(#version 330 core
layout(location=0) in vec4 iRect;
layout(location=1) in vec4 iUV;
layout(location=2) in vec4 iClip;
layout(location=3) in vec4 iC0;
layout(location=4) in vec4 iC1;
layout(location=5) in vec4 iC2;
layout(location=6) in uint iCorners;
layout(location=7) in vec4 iP;
uniform vec2 uView;
flat out vec4 vRect, vUV, vClip, vC0, vC1, vC2, vP;
flat out uint vCorners;
out vec2 vPos, vTex;
void main() {
    vec2 c = vec2(gl_VertexID & 1, gl_VertexID >> 1);
    int k = int(iP.w + .5);
    float grow = k == 4 ? iP.z * 2. : (k == 1 || k == 10) ? 0. : 1.;
    vec2 p = iRect.xy - grow + c * (iRect.zw + 2. * grow);
    vPos = p;
    vTex = mix(iUV.xy, iUV.zw, c);
    vRect = iRect; vUV = iUV; vClip = iClip; vC0 = iC0; vC1 = iC1; vC2 = iC2; vP = iP; vCorners = iCorners;
    gl_Position = vec4(p.x / uView.x * 2. - 1., 1. - p.y / uView.y * 2., 0., 1.);
}
)"

#define MG_GLSL_PRELUDE R"(#version 330 core
flat in vec4 vRect, vUV, vClip, vC0, vC1, vC2, vP;
flat in uint vCorners;
in vec2 vPos, vTex;
out vec4 oColor;
uniform sampler2D uAtlas, uTex, uBlur;
uniform vec2 uView;
uniform float uTime, uEmit;
#define ATLAS(p) texture(uAtlas, p).r
#define IMAGE(p) texture(uTex, p)
#define BEHIND(p) texture(uBlur, vec2((p).x, uView.y - (p).y) / uView).rgb
#define ATAN2(y, x) atan(y, x)
#define MOD(x, y) mod(x, y)
)"
#define MG_GLSL_MAIN "void main() { shade(); emission(); }\n"

#define MG_GLSL_POST_VERTEX R"(#version 330 core
out vec2 vUV;
void main() { vec2 p = vec2((gl_VertexID << 1) & 2, gl_VertexID & 2); vUV = p; gl_Position = vec4(p * 2. - 1., 0., 1.); }
)"
#define MG_GLSL_POST_PRELUDE R"(#version 330 core
in vec2 vUV;
out vec4 oColor;
uniform sampler2D uSrc, uLit;
uniform vec2 uPx, uDir;
uniform float uMode, uGain;
#define LIT(p) texture(uLit, p).rgb
#define SRC(p) texture(uSrc, p).rgb
)"
#define MG_GLSL_POST_MAIN "void main() { oColor = post(vUV); }\n"

// ---- Direct3D 11 and 12 ------------------------------------------------------

#define MG_HLSL_TYPES R"(
#define vec2 float2
#define vec3 float3
#define vec4 float4
#define mix lerp
#define fract frac
#define ATAN2(y, x) atan2(y, x)
#define MOD(x, y) ((x) - (y) * floor((x) / (y)))
)"
#define MG_HLSL_PRELUDE MG_HLSL_TYPES R"(
cbuffer Frame : register(b0) { float2 uView; float uTime; float uEmit; };
Texture2D uAtlas : register(t0);
Texture2D uTex : register(t1);
Texture2D uBlur : register(t2);
SamplerState sNear : register(s0);
SamplerState sLinear : register(s1);
struct In {
    float4 rect : A; float4 uv : B; float4 clip : C; float4 c0 : D; float4 c1 : E; float4 c2 : F; uint corners : G; float4 p : H;
    uint id : SV_VertexID;
};
struct V2P {
    float4 pos : SV_Position;
    nointerpolation float4 rect : A; nointerpolation float4 uv : B; nointerpolation float4 clip : C;
    nointerpolation float4 c0 : D; nointerpolation float4 c1 : E; nointerpolation float4 c2 : F;
    nointerpolation uint corners : G; nointerpolation float4 p : H;
    float2 at : I; float2 tex : J;
};
static float4 vRect, vUV, vClip, vC0, vC1, vC2, vP, oColor;
static uint vCorners;
static float2 vPos, vTex;
#define ATLAS(p) uAtlas.SampleLevel(sNear, p, 0).r
#define IMAGE(p) uTex.SampleLevel(sLinear, p, 0)
#define BEHIND(p) uBlur.SampleLevel(sLinear, (p) / uView, 0).rgb
)"
#define MG_HLSL_MAIN R"(
V2P vs(In i) {
    V2P o;
    float2 c = float2(i.id & 1, i.id >> 1);
    int k = int(i.p.w + .5);
    float grow = k == 4 ? i.p.z * 2. : (k == 1 || k == 10) ? 0. : 1.;
    float2 p = i.rect.xy - grow + c * (i.rect.zw + 2. * grow);
    o.at = p; o.tex = lerp(i.uv.xy, i.uv.zw, c);
    o.rect = i.rect; o.uv = i.uv; o.clip = i.clip; o.c0 = i.c0; o.c1 = i.c1; o.c2 = i.c2; o.corners = i.corners; o.p = i.p;
    o.pos = float4(p.x / uView.x * 2. - 1., 1. - p.y / uView.y * 2., 0., 1.);
    return o;
}
float4 ps(V2P i) : SV_Target {
    vRect = i.rect; vUV = i.uv; vClip = i.clip; vC0 = i.c0; vC1 = i.c1; vC2 = i.c2; vCorners = i.corners; vP = i.p; vPos = i.at; vTex = i.tex;
    oColor = float4(0, 0, 0, 0);
    shade();
    emission();
    return oColor;
}
)"
#define MG_HLSL_POST_PRELUDE MG_HLSL_TYPES R"(
cbuffer Post : register(b0) { float2 uPx; float2 uDir; float uMode; float uGain; float2 uPad; };
Texture2D uSrc : register(t0);
Texture2D uLit : register(t1);
SamplerState sLinear : register(s0);
#define LIT(p) uLit.SampleLevel(sLinear, p, 0).rgb
#define SRC(p) uSrc.SampleLevel(sLinear, p, 0).rgb
)"
#define MG_HLSL_POST_MAIN R"(
struct V2P { float4 pos : SV_Position; float2 uv : A; };
V2P vs(uint id : SV_VertexID) { V2P o; float2 p = float2((id << 1) & 2, id & 2); o.uv = p; o.pos = float4(p.x * 2. - 1., 1. - p.y * 2., 0., 1.); return o; }
float4 ps(V2P i) : SV_Target { return post(i.uv); }
)"

// ---- shared ------------------------------------------------------------------------------

// Helpers a custom effect may use too.
#define MG_SHADER_HELPERS R"(
float box(vec2 q, vec2 hs, float r) { vec2 d = abs(q) - hs + r; return min(max(d.x, d.y), 0.) + length(max(d, vec2(0., 0.))) - r; }
float seg(vec2 p, vec2 a, vec2 b) { vec2 pa = p - a, ba = b - a; float l = dot(ba, ba); return length(pa - ba * (l > 0. ? clamp(dot(pa, ba) / l, 0., 1.) : 0.)); }
float hash(vec2 p) { p = fract(p * vec2(123.34, 456.21)); p += dot(p, p + 45.32); return fract(p.x * p.y); }
float vnoise(vec2 p) {
    vec2 i = floor(p), f = fract(p); f = f * f * (3. - 2. * f);
    return mix(mix(hash(i), hash(i + vec2(1., 0.)), f.x), mix(hash(i + vec2(0., 1.)), hash(i + vec2(1., 1.)), f.x), f.y);
}
float fbm(vec2 p) { float v = 0., a = .5; for (int i = 0; i < 4; i++) { v += a * vnoise(p); p = p * 2.03 + 17.1; a *= .5; } return v; }
vec4 pre(vec4 c, float a) { a *= c.a; return vec4(c.rgb * a, a); }
#define BACK vC0.rgb
#define BACK2 vC1.rgb
#define ACCENT vC2.rgb
#define MOUSE vUV.yz
)"
#define MG_SHADER_NO_EFFECT "vec3 effect(vec2 uv, float aspect, float time) { return BACK; }\n"

#define MG_SHADER_EFFECTS R"(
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
    float s = hash(cell), tw = .6 + .4 * sin(t * (1. + s * 2.) + s * 40.);
    return c + step(.965, s) * tw * exp(-dot(f, f) * 90.) * .9;
}
)"

#define MG_SHADER_SHADE R"(
void shade() {
    if (vPos.x < vClip.x || vPos.y < vClip.y || vPos.x > vClip.z || vPos.y > vClip.w) discard;
    int k = int(vP.w + .5);
    if (k == 1) { oColor = pre(vC0, pow(max(ATLAS(vTex / 2048.), 0.), .88)); return; }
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
    uint corner = q.x < 0. ? (q.y < 0. ? 1u : 8u) : (q.y < 0. ? 2u : 4u);
    float r = (vCorners & corner) != 0u ? vP.x : 0.;
    float d = box(q, hs, r);
    if (k == 4) {
        float s = vP.z, x = clamp(d / (2. * s) * .5 + .5, 0., 1.);
        float a = 1. - x * x * (3. - 2. * x);
        a *= a * 1.25;
        if (vUV.x > .5) a *= clamp(d + .5, 0., 1.);
        oColor = pre(vC0, min(a, 1.));
        return;
    }
    float m = clamp(.5 - d, 0., 1.);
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
        c = vec4(mix(BEHIND(vPos), vC0.rgb, vC0.a), 1.);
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
        else e = effect(a, asp, vUV.x);
        e += (hash(vPos + fract(uTime)) - .5) / 128.;
        c = vec4(clamp(e, 0., 1.), vC0.a);
    }
    oColor = pre(c, m);
}
// In the bloom pass every primitive is drawn again: glowing ones in color, the rest in black, so they still cover what is behind.
void emission() {
    if (uEmit < .5) return;
    float e = float((vCorners >> 8) & 255u) / 255.;
    // Labels and knobs are left out, or they would cut holes in the glow of the shape they sit on.
    if (e <= 0. && (vCorners & 65536u) != 0u) { oColor = vec4(0., 0., 0., 0.); return; }
    int k = int(vP.w + .5);
    if (k >= 11 && k <= 17) e *= smoothstep(.45, 1., max(oColor.r, max(oColor.g, oColor.b))) * .6;
    oColor.rgb *= e;
}
)"

// 0: 4x4 box down to a quarter. 1: wide gauss along uDir. 2: soft halving. 3: tent up. 4: the final bloom, held back on the glowing shapes themselves so labels on them stay readable. Used for glass and for bloom.
#define MG_SHADER_POST R"(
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
)"
