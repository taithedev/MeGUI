// OpenGL 3.3 core backend. Loads its own functions, so it needs no GL headers or loader library.
#include "internal.h"

#if defined(_WIN32) && !defined(_WIN64)
#define GLAPI_CALL __stdcall
#else
#define GLAPI_CALL
#endif

namespace mg {
namespace {

using GLenum = unsigned; using GLuint = unsigned; using GLint = int; using GLsizei = int; using GLboolean = unsigned char;

#define GL_FUNCS(X) \
    X(void, Enable, (GLenum)) X(void, Disable, (GLenum)) X(GLboolean, IsEnabled, (GLenum)) \
    X(void, BlendFuncSeparate, (GLenum, GLenum, GLenum, GLenum)) X(void, BlendEquation, (GLenum)) \
    X(void, Viewport, (GLint, GLint, GLsizei, GLsizei)) X(void, ClearColor, (float, float, float, float)) X(void, Clear, (unsigned)) \
    X(void, GetIntegerv, (GLenum, GLint*)) X(void, PixelStorei, (GLenum, GLint)) X(GLenum, GetError, ()) \
    X(void, ReadPixels, (GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, void*)) \
    X(void, GenTextures, (GLsizei, GLuint*)) X(void, DeleteTextures, (GLsizei, const GLuint*)) X(void, BindTexture, (GLenum, GLuint)) \
    X(void, TexImage2D, (GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void*)) \
    X(void, TexSubImage2D, (GLenum, GLint, GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, const void*)) \
    X(void, TexParameteri, (GLenum, GLenum, GLint)) X(void, ActiveTexture, (GLenum)) \
    X(GLuint, CreateShader, (GLenum)) X(void, ShaderSource, (GLuint, GLsizei, const char* const*, const GLint*)) X(void, CompileShader, (GLuint)) \
    X(void, GetShaderiv, (GLuint, GLenum, GLint*)) X(void, GetShaderInfoLog, (GLuint, GLsizei, GLsizei*, char*)) X(void, DeleteShader, (GLuint)) \
    X(GLuint, CreateProgram, ()) X(void, AttachShader, (GLuint, GLuint)) X(void, LinkProgram, (GLuint)) X(void, GetProgramiv, (GLuint, GLenum, GLint*)) \
    X(void, GetProgramInfoLog, (GLuint, GLsizei, GLsizei*, char*)) X(void, UseProgram, (GLuint)) X(void, DeleteProgram, (GLuint)) \
    X(GLint, GetUniformLocation, (GLuint, const char*)) X(void, Uniform1i, (GLint, GLint)) X(void, Uniform1f, (GLint, float)) X(void, Uniform2f, (GLint, float, float)) \
    X(void, GenVertexArrays, (GLsizei, GLuint*)) X(void, BindVertexArray, (GLuint)) X(void, DeleteVertexArrays, (GLsizei, const GLuint*)) \
    X(void, GenBuffers, (GLsizei, GLuint*)) X(void, BindBuffer, (GLenum, GLuint)) X(void, DeleteBuffers, (GLsizei, const GLuint*)) X(void, BufferData, (GLenum, ptrdiff_t, const void*, GLenum)) \
    X(void, EnableVertexAttribArray, (GLuint)) X(void, VertexAttribPointer, (GLuint, GLint, GLenum, GLboolean, GLsizei, const void*)) \
    X(void, VertexAttribIPointer, (GLuint, GLint, GLenum, GLsizei, const void*)) X(void, VertexAttribDivisor, (GLuint, GLuint)) \
    X(void, DrawArrays, (GLenum, GLint, GLsizei)) X(void, DrawArraysInstanced, (GLenum, GLint, GLsizei, GLsizei)) \
    X(void, GenFramebuffers, (GLsizei, GLuint*)) X(void, BindFramebuffer, (GLenum, GLuint)) X(void, DeleteFramebuffers, (GLsizei, const GLuint*)) \
    X(void, FramebufferTexture2D, (GLenum, GLenum, GLenum, GLuint, GLint)) X(void, BlitFramebuffer, (GLint, GLint, GLint, GLint, GLint, GLint, GLint, GLint, unsigned, GLenum))

#define X(ret, name, args) ret(GLAPI_CALL* name) args = nullptr;
struct Api { GL_FUNCS(X) } gl;
#undef X

enum : unsigned {
    TEX2D = 0x0DE1, TEX0 = 0x84C0, ARRAY = 0x8892, FBO = 0x8D40, READ_FBO = 0x8CA8, DRAW_FBO = 0x8CA9, BLEND = 0x0BE2, SCISSOR = 0x0C11, DEPTH = 0x0B71, CULL = 0x0B44, STENCIL = 0x0B90, SRGB = 0x8DB9,
    RGBA = 0x1908, RGBA8 = 0x8058, RED = 0x1903, R8 = 0x8229, UBYTE = 0x1401, FLOAT = 0x1406, UINT = 0x1405, LINEAR = 0x2601, NEAREST = 0x2600, CLAMP = 0x812F,
};

GLuint prog = 0, blurProg = 0, vao = 0, vbo = 0, atlasTex = 0, blurTex[3] = {}, blurFbo[3] = {};
int blurW = 0, blurH = 0;
GLint uView, uTime, bDir, bMode, bPx;

const char* const VS = R"(#version 330 core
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
)";

const char* const FS = R"(#version 330 core
flat in vec4 vRect, vUV, vClip, vC0, vC1, vC2, vP;
flat in uint vCorners;
in vec2 vPos, vTex;
out vec4 oColor;
uniform sampler2D uAtlas, uTex, uBlur;
uniform vec2 uView;
uniform float uTime;

float box(vec2 q, vec2 hs, float r) { vec2 d = abs(q) - hs + r; return min(max(d.x, d.y), 0.) + length(max(d, 0.)) - r; }
float seg(vec2 p, vec2 a, vec2 b) { vec2 pa = p - a, ba = b - a; float l = dot(ba, ba); return length(pa - ba * (l > 0. ? clamp(dot(pa, ba) / l, 0., 1.) : 0.)); }
float hash(vec2 p) { p = fract(p * vec2(123.34, 456.21)); p += dot(p, p + 45.32); return fract(p.x * p.y); }
float noise(vec2 p) {
    vec2 i = floor(p), f = fract(p); f = f * f * (3. - 2. * f);
    return mix(mix(hash(i), hash(i + vec2(1, 0)), f.x), mix(hash(i + vec2(0, 1)), hash(i + vec2(1, 1)), f.x), f.y);
}
float fbm(vec2 p) { float v = 0., a = .5; for (int i = 0; i < 4; i++) { v += a * noise(p); p = p * 2.03 + 17.1; a *= .5; } return v; }
vec4 pre(vec4 c, float a) { a *= c.a; return vec4(c.rgb * a, a); }

vec3 aurora(vec2 u, float t) {
    float w = fbm(u * 1.6 + vec2(t * .03, -t * .02));
    vec2 q = u + (w - .5) * .55;
    float a = exp(-3.2 * dot(q - vec2(.18 + .1 * sin(t * .13), .15), q - vec2(.18 + .1 * sin(t * .13), .15)));
    float b = exp(-4.5 * dot(q - vec2(.95, .6 + .12 * cos(t * .11)), q - vec2(.95, .6 + .12 * cos(t * .11))));
    float c = exp(-6. * dot(q - vec2(.5 + .15 * cos(t * .09), .75), q - vec2(.5 + .15 * cos(t * .09), .75)));
    return mix(vC0.rgb, vC1.rgb, clamp(a * .85 + b * .8, 0., 1.)) + (1. - vC0.rgb) * vC2.rgb * (c * .22 + b * .12);
}
vec3 silk(vec2 u, float t) {
    vec2 q = u * 2.6;
    for (int i = 1; i < 5; i++) q += vec2(.55, .42) * sin(q.yx * 1.25 + vec2(t * .16, t * .11) + float(i) * 1.7) / (float(i) * .55 + .4);
    float f = .5 + .5 * sin(q.x * 1.4 + q.y * 1.9), s = pow(f, 7.);
    return mix(vC0.rgb, vC1.rgb, f * f * .85) + (1. - vC0.rgb) * vC2.rgb * s * .28;
}
vec3 eclipse(vec2 u, float asp, float t) {
    vec2 q = u - vec2(.5 * asp, .66);
    float r = .17, d = length(q) - r;
    vec3 c = vC0.rgb + vC1.rgb * exp(-5. * dot(q, q)) * .55;
    float rim = exp(-max(d, 0.) * 46.) * (.55 + .45 * smoothstep(.12, -.2, q.y)), halo = exp(-max(d, 0.) * 7.) * .22;
    float band = exp(-abs(q.y - .02 + .1 * q.x * q.x) * 95.) * exp(-q.x * q.x * 7.) * (.85 + .15 * noise(vec2(q.x * 26. - t * .8, 3.)));
    c += vC2.rgb * (rim * .9 + halo);
    c *= mix(.012, 1., smoothstep(-.004, .003, d));
    return c + vC2.rgb * band * .8;
}

void main() {
    if (vPos.x < vClip.x || vPos.y < vClip.y || vPos.x > vClip.z || vPos.y > vClip.w) discard;
    int k = int(vP.w + .5);
    if (k == 1) { float a = texture(uAtlas, vTex / 2048.).r; oColor = pre(vC0, pow(a, .88)); return; }
    vec2 hs = vRect.zw * .5, q = vPos - vRect.xy - hs, u = (vPos - vRect.xy) / max(vRect.zw, vec2(1e-4));
    if (k == 2) { oColor = pre(vC0, clamp(vP.x + .5 - seg(vPos, vUV.xy, vUV.zw), 0., 1.)); return; }
    if (k == 3) {
        float mid = (vUV.x + vUV.y) * .5, ap = (vUV.y - vUV.x) * .5, ang = atan(q.y, q.x);
        float cm = cos(mid), sm = sin(mid);
        vec2 p = vec2(-q.x * sm + q.y * cm, q.x * cm + q.y * sm);
        float side = p.x; p.x = abs(p.x);
        vec2 sc = vec2(sin(ap), cos(ap));
        float d = (sc.y * p.x > sc.x * p.y ? length(p - sc * vP.x) : abs(length(p) - vP.x)) - vP.y;
        float t = clamp(.5 + atan(side, p.y) / max(2. * ap, 1e-4), 0., 1.);
        oColor = pre(mix(vC0, vC1, t), clamp(.5 - d, 0., 1.));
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
    if (k == 5) c = vec4(mix(vec3(1), vC0.rgb, clamp(u.x, 0., 1.)) * (1. - clamp(u.y, 0., 1.)), vC0.a);
    else if (k == 6) c = vec4(clamp(abs(mod(u.x * 6. + vec3(0, 4, 2), 6.) - 3.) - 1., 0., 1.), vC0.a);
    else if (k == 7) { c = texture(uTex, u); c = vec4(c.rgb, c.a * vC0.a); }
    else if (k == 8) {
        vec3 b = texture(uBlur, vec2(vPos.x, uView.y - vPos.y) / uView).rgb;
        // vC0 carries the tint and window opacity; the panel itself is opaque once it has faded in.
        c = vec4(mix(b, vC0.rgb, vC0.a), 1.);
        c.rgb += (hash(vPos) - .5) * .012;
        oColor = c * m * vC1.a;
        return;
    }
    else if (k == 9) { vec2 g = floor((vPos - vRect.xy) / max(vP.z, 1.)); c = vec4(vec3(mod(g.x + g.y, 2.) < .5 ? .75 : .5), vC0.a); }
    else {
        vec2 a = (vPos - vRect.xy) / max(vRect.w, 1.);
        float asp = vRect.z / max(vRect.w, 1.);
        vec3 e = k == 11 ? aurora(vec2(a.x / asp, a.y), vUV.x) : k == 12 ? silk(a, vUV.x) : eclipse(a, asp, vUV.x);
        e += (hash(vPos + fract(uTime)) - .5) / 128.;
        c = vec4(clamp(e, 0., 1.), vC0.a);
    }
    oColor = pre(c, m);
}
)";

const char* const BVS = R"(#version 330 core
out vec2 vUV;
void main() { vec2 p = vec2((gl_VertexID << 1) & 2, gl_VertexID & 2); vUV = p; gl_Position = vec4(p * 2. - 1., 0., 1.); }
)";
const char* const BFS = R"(#version 330 core
in vec2 vUV;
out vec4 oColor;
uniform sampler2D uSrc;
uniform vec2 uPx, uDir;
uniform int uMode;
void main() {
    vec3 s = vec3(0);
    if (uMode == 0) { for (int y = 0; y < 4; y++) for (int x = 0; x < 4; x++) s += texture(uSrc, vUV + (vec2(x, y) * 2. - 3.) * uPx).rgb; oColor = vec4(s / 16., 1); return; }
    float w = 0.;
    for (int i = -8; i <= 8; i++) { float g = exp(-float(i * i) / 26.); s += texture(uSrc, vUV + uDir * uPx * float(i) * 1.35).rgb * g; w += g; }
    oColor = vec4(s / w, 1);
}
)";

GLuint build(const char* v, const char* f, std::string& err) {
    GLuint p = gl.CreateProgram(), s[2];
    const char* src[] = {v, f};
    char log[1024] = "";
    for (int i = 0; i < 2; i++) {
        s[i] = gl.CreateShader(i ? 0x8B30 : 0x8B31);
        gl.ShaderSource(s[i], 1, &src[i], nullptr);
        gl.CompileShader(s[i]);
        GLint ok = 0;
        gl.GetShaderiv(s[i], 0x8B81, &ok);
        if (!ok) { gl.GetShaderInfoLog(s[i], sizeof log, nullptr, log); err = std::string("Shader error: ") + log; return 0; }
        gl.AttachShader(p, s[i]);
    }
    gl.LinkProgram(p);
    GLint ok = 0;
    gl.GetProgramiv(p, 0x8B82, &ok);
    if (!ok) { gl.GetProgramInfoLog(p, sizeof log, nullptr, log); err = std::string("Shader link error: ") + log; return 0; }
    for (GLuint x : s) gl.DeleteShader(x);
    return p;
}
GLuint make_tex(int w, int h, unsigned internal, unsigned format, const void* data, unsigned filter) {
    GLuint t;
    gl.GenTextures(1, &t);
    gl.BindTexture(TEX2D, t);
    gl.TexParameteri(TEX2D, 0x2801, (GLint)filter);
    gl.TexParameteri(TEX2D, 0x2800, (GLint)filter);
    gl.TexParameteri(TEX2D, 0x2802, CLAMP);
    gl.TexParameteri(TEX2D, 0x2803, CLAMP);
    gl.TexImage2D(TEX2D, 0, (GLint)internal, w, h, 0, format, UBYTE, data);
    return t;
}
void free_blur() {
    if (blurTex[0]) { gl.DeleteTextures(3, blurTex); gl.DeleteFramebuffers(3, blurFbo); }
    memset(blurTex, 0, sizeof blurTex);
    blurW = blurH = 0;
}
void attribs(size_t first) {
    size_t base = first * sizeof(Inst);
    auto at = [&](size_t o) { return (const void*)(base + o); };
    gl.VertexAttribPointer(0, 4, FLOAT, 0, sizeof(Inst), at(0));
    gl.VertexAttribPointer(1, 4, FLOAT, 0, sizeof(Inst), at(16));
    gl.VertexAttribPointer(2, 4, FLOAT, 0, sizeof(Inst), at(32));
    gl.VertexAttribPointer(3, 4, UBYTE, 1, sizeof(Inst), at(48));
    gl.VertexAttribPointer(4, 4, UBYTE, 1, sizeof(Inst), at(52));
    gl.VertexAttribPointer(5, 4, UBYTE, 1, sizeof(Inst), at(56));
    gl.VertexAttribIPointer(6, 1, UINT, sizeof(Inst), at(60));
    gl.VertexAttribPointer(7, 4, FLOAT, 0, sizeof(Inst), at(64));
}
void do_blur(GLuint target, int w, int h) {
    int qw = std::max(1, w / 4), qh = std::max(1, h / 4);
    if (blurW != w || blurH != h) {
        free_blur();
        gl.GenFramebuffers(3, blurFbo);
        for (int i = 0; i < 3; i++) {
            blurTex[i] = make_tex(i ? qw : w, i ? qh : h, RGBA8, RGBA, nullptr, LINEAR);
            gl.BindFramebuffer(FBO, blurFbo[i]);
            gl.FramebufferTexture2D(FBO, 0x8CE0, TEX2D, blurTex[i], 0);
        }
        blurW = w; blurH = h;
    }
    gl.BindFramebuffer(READ_FBO, target);
    gl.BindFramebuffer(DRAW_FBO, blurFbo[0]);
    gl.BlitFramebuffer(0, 0, w, h, 0, 0, w, h, 0x4000, NEAREST);
    gl.Disable(BLEND);
    gl.UseProgram(blurProg);
    gl.ActiveTexture(TEX0 + 2);
    gl.Viewport(0, 0, qw, qh);
    auto pass = [&](int src, int dst, int mode, float dx, float dy) {
        gl.BindFramebuffer(FBO, blurFbo[dst]);
        gl.BindTexture(TEX2D, blurTex[src]);
        gl.Uniform1i(bMode, mode);
        gl.Uniform2f(bPx, 1.f / (src ? qw : w), 1.f / (src ? qh : h));
        gl.Uniform2f(bDir, dx, dy);
        gl.DrawArrays(4, 0, 3);
    };
    pass(0, 1, 0, 0, 0);
    pass(1, 2, 1, 1, 0);
    pass(2, 1, 1, 0, 1);
    pass(1, 2, 1, 1.7f, 0);
    pass(2, 1, 1, 0, 1.7f);
    gl.BindTexture(TEX2D, blurTex[1]);
    gl.BindFramebuffer(FBO, target);
    gl.Viewport(0, 0, w, h);
    gl.Enable(BLEND);
    gl.UseProgram(prog);
}

} // namespace

bool gl_init(mg_gl_loader load, std::string& err) {
#define X(ret, name, args) gl.name = reinterpret_cast<decltype(gl.name)>(load("gl" #name)); if (!gl.name) { err = "OpenGL 3.3 is required: gl" #name " is missing"; return false; }
    GL_FUNCS(X)
#undef X
    if (!(prog = build(VS, FS, err)) || !(blurProg = build(BVS, BFS, err))) return false;
    uView = gl.GetUniformLocation(prog, "uView");
    uTime = gl.GetUniformLocation(prog, "uTime");
    bDir = gl.GetUniformLocation(blurProg, "uDir");
    bMode = gl.GetUniformLocation(blurProg, "uMode");
    bPx = gl.GetUniformLocation(blurProg, "uPx");
    GLint last;
    gl.GetIntegerv(0x8B8D, &last);
    gl.UseProgram(prog);
    gl.Uniform1i(gl.GetUniformLocation(prog, "uAtlas"), 0);
    gl.Uniform1i(gl.GetUniformLocation(prog, "uTex"), 1);
    gl.Uniform1i(gl.GetUniformLocation(prog, "uBlur"), 2);
    gl.UseProgram(blurProg);
    gl.Uniform1i(gl.GetUniformLocation(blurProg, "uSrc"), 2);
    gl.UseProgram((GLuint)last);
    gl.GenVertexArrays(1, &vao);
    gl.GenBuffers(1, &vbo);
    gl.PixelStorei(0x0CF5, 1);
    atlasTex = make_tex(Atlas::SIZE, Atlas::SIZE, R8, RED, nullptr, NEAREST);
    return true;
}

void gl_render(const DrawList& dl, int w, int h, float time) {
    if (w <= 0 || h <= 0 || dl.v.empty()) return;
    // Remember the host program's state.
    GLint oProg, oVao, oBuf, oDraw, oRead, oAct, oView[4], oTex[3], oUnpack, oRow, oBlend[4], oEq;
    gl.GetIntegerv(0x8B8D, &oProg); gl.GetIntegerv(0x85B5, &oVao); gl.GetIntegerv(0x8894, &oBuf); gl.GetIntegerv(0x8CA6, &oDraw); gl.GetIntegerv(0x8CAA, &oRead);
    gl.GetIntegerv(0x84E0, &oAct); gl.GetIntegerv(0x0BA2, oView); gl.GetIntegerv(0x0CF5, &oUnpack); gl.GetIntegerv(0x0CF2, &oRow); gl.GetIntegerv(0x8009, &oEq);
    gl.GetIntegerv(0x80C9, &oBlend[0]); gl.GetIntegerv(0x80C8, &oBlend[1]); gl.GetIntegerv(0x80CB, &oBlend[2]); gl.GetIntegerv(0x80CA, &oBlend[3]);
    const GLenum caps[] = {BLEND, SCISSOR, DEPTH, CULL, STENCIL, SRGB};
    GLboolean oCap[6];
    for (int i = 0; i < 6; i++) { oCap[i] = gl.IsEnabled(caps[i]); gl.Disable(caps[i]); }
    for (int i = 0; i < 3; i++) { gl.ActiveTexture(TEX0 + (GLenum)i); gl.GetIntegerv(0x8069, &oTex[i]); }

    Atlas& a = g->atlas;
    gl.ActiveTexture(TEX0);
    gl.BindTexture(TEX2D, atlasTex);
    if (a.dirty1 > a.dirty0) {
        gl.PixelStorei(0x0CF5, 1);
        gl.PixelStorei(0x0CF2, 0);
        gl.TexSubImage2D(TEX2D, 0, 0, a.dirty0, Atlas::SIZE, a.dirty1 - a.dirty0, RED, UBYTE, a.px.data() + (size_t)a.dirty0 * Atlas::SIZE);
        a.dirty0 = Atlas::SIZE; a.dirty1 = 0;
    }
    gl.Enable(BLEND);
    gl.BlendEquation(0x8006);
    gl.BlendFuncSeparate(1, 0x0303, 1, 0x0303);
    gl.Viewport(0, 0, w, h);
    gl.BindVertexArray(vao);
    gl.BindBuffer(ARRAY, vbo);
    gl.BufferData(ARRAY, (ptrdiff_t)(dl.v.size() * sizeof(Inst)), dl.v.data(), 0x88E0);
    for (GLuint i = 0; i < 8; i++) { gl.EnableVertexAttribArray(i); gl.VertexAttribDivisor(i, 1); }
    gl.UseProgram(prog);
    gl.Uniform2f(uView, (float)w, (float)h);
    gl.Uniform1f(uTime, time);
    for (size_t i = 0; i < dl.cmds.size(); i++) {
        const Cmd& c = dl.cmds[i];
        int end = i + 1 < dl.cmds.size() ? dl.cmds[i + 1].start : (int)dl.v.size();
        if (end <= c.start) continue;
        if (c.blur) do_blur((GLuint)oDraw, w, h);
        gl.ActiveTexture(TEX0 + 1);
        gl.BindTexture(TEX2D, c.tex);
        attribs((size_t)c.start);
        gl.DrawArraysInstanced(5, 0, 4, end - c.start);
    }

    for (int i = 0; i < 3; i++) { gl.ActiveTexture(TEX0 + (GLenum)i); gl.BindTexture(TEX2D, (GLuint)oTex[i]); }
    gl.ActiveTexture((GLenum)oAct);
    for (int i = 0; i < 6; i++) if (oCap[i]) gl.Enable(caps[i]); else gl.Disable(caps[i]);
    gl.BlendEquation((GLenum)oEq);
    gl.BlendFuncSeparate((GLenum)oBlend[0], (GLenum)oBlend[1], (GLenum)oBlend[2], (GLenum)oBlend[3]);
    gl.PixelStorei(0x0CF5, oUnpack); gl.PixelStorei(0x0CF2, oRow);
    gl.BindVertexArray((GLuint)oVao);
    gl.BindBuffer(ARRAY, (GLuint)oBuf);
    gl.UseProgram((GLuint)oProg);
    gl.BindFramebuffer(DRAW_FBO, (GLuint)oDraw); gl.BindFramebuffer(READ_FBO, (GLuint)oRead);
    gl.Viewport(oView[0], oView[1], oView[2], oView[3]);
}

void gl_shutdown() {
    free_blur();
    if (atlasTex) gl.DeleteTextures(1, &atlasTex);
    if (vbo) gl.DeleteBuffers(1, &vbo);
    if (vao) gl.DeleteVertexArrays(1, &vao);
    if (prog) gl.DeleteProgram(prog);
    if (blurProg) gl.DeleteProgram(blurProg);
    atlasTex = vbo = vao = prog = blurProg = 0;
}
bool gl_read(std::vector<u8>& px, int w, int h) {
    std::vector<u8> t((size_t)w * h * 4);
    gl.PixelStorei(0x0D05, 1);
    gl.ReadPixels(0, 0, w, h, RGBA, UBYTE, t.data());
    px.resize(t.size());
    for (int y = 0; y < h; y++) memcpy(&px[(size_t)y * w * 4], &t[(size_t)(h - 1 - y) * w * 4], (size_t)w * 4);
    return true;
}
unsigned gl_texture(const u8* p, int w, int h) {
    GLint o, al, rl;
    gl.GetIntegerv(0x8069, &o); gl.GetIntegerv(0x0CF5, &al); gl.GetIntegerv(0x0CF2, &rl);
    gl.PixelStorei(0x0CF5, 1); gl.PixelStorei(0x0CF2, 0);
    GLuint t = make_tex(w, h, RGBA8, RGBA, p, LINEAR);
    gl.PixelStorei(0x0CF5, al); gl.PixelStorei(0x0CF2, rl);
    gl.BindTexture(TEX2D, (GLuint)o);
    return t;
}
void gl_texture_free(unsigned t) { gl.DeleteTextures(1, &t); }
void gl_clear(float r, float gg, float b, float a) { gl.ClearColor(r, gg, b, a); gl.Clear(0x4000); }

// ---- PNG -------------------------------------------------------------------------------

// Fixed-Huffman deflate with run-length matches: small, dependency-free and good enough for UI captures.
static bool write_png(const char* path, const std::vector<u8>& px, int w, int h) {
    std::vector<u8> raw;
    raw.reserve((size_t)h * (w * 3 + 1));
    for (int y = 0; y < h; y++) {
        raw.push_back(2); // "up" filter
        for (int x = 0; x < w; x++)
            for (int c = 0; c < 3; c++) {
                size_t i = ((size_t)y * w + x) * 4 + c;
                raw.push_back((u8)(px[i] - (y ? px[i - (size_t)w * 4] : 0)));
            }
    }
    std::vector<u8> z = {0x78, 0x01};
    u32 bits = 0; int nb = 0;
    auto put = [&](u32 v, int n) { bits |= v << nb; nb += n; while (nb >= 8) { z.push_back((u8)bits); bits >>= 8; nb -= 8; } };
    auto rev = [&](u32 v, int n) { u32 r = 0; for (int i = 0; i < n; i++) r |= ((v >> i) & 1) << (n - 1 - i); put(r, n); };
    auto sym = [&](int s) { if (s < 144) rev(0x30u + s, 8); else if (s < 256) rev(0x190u + s - 144, 9); else if (s < 280) rev((u32)s - 256, 7); else rev(0xC0u + s - 280, 8); };
    static const int lb[] = {3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258};
    static const int le[] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};
    put(1, 1); put(1, 2);
    for (size_t i = 0; i < raw.size();) {
        size_t n = 0;
        if (i >= 3) while (n < 258 && i + n < raw.size() && raw[i + n] == raw[i + n - 3]) n++;
        if (n >= 3) {
            int k = 28;
            while (lb[k] > (int)n) k--;
            sym(257 + k); put((u32)((int)n - lb[k]), le[k]); rev(2, 5); // distance 3 = one pixel back
            i += n;
        } else sym(raw[i++]);
    }
    sym(256);
    if (nb) put(0, 8 - nb);
    u32 a = 1, b = 0;
    for (u8 c : raw) { a = (a + c) % 65521; b = (b + a) % 65521; }
    for (int s = 24; s >= 0; s -= 8) z.push_back((u8)(((b << 16) | a) >> s));
    u32 table[256];
    for (u32 n = 0; n < 256; n++) { u32 c = n; for (int k = 0; k < 8; k++) c = c & 1 ? 0xEDB88320u ^ (c >> 1) : c >> 1; table[n] = c; }
#if defined(_WIN32)
    FILE* f = nullptr;
    if (fopen_s(&f, path, "wb")) return false;
#else
    FILE* f = fopen(path, "wb");
#endif
    if (!f) return false;
    auto chunk = [&](const char* t, const u8* d, size_t n) {
        std::vector<u8> o;
        auto be = [&](u32 v) { for (int s = 24; s >= 0; s -= 8) o.push_back((u8)(v >> s)); };
        be((u32)n);
        o.insert(o.end(), t, t + 4);
        o.insert(o.end(), d, d + n);
        u32 c = ~0u;
        for (size_t i = 4; i < o.size(); i++) c = table[(c ^ o[i]) & 255] ^ (c >> 8);
        be(~c);
        fwrite(o.data(), 1, o.size(), f);
    };
    fwrite("\x89PNG\r\n\x1a\n", 1, 8, f);
    u8 hd[13] = {(u8)(w >> 24), (u8)(w >> 16), (u8)(w >> 8), (u8)w, (u8)(h >> 24), (u8)(h >> 16), (u8)(h >> 8), (u8)h, 8, 2, 0, 0, 0};
    chunk("IHDR", hd, 13);
    chunk("IDAT", z.data(), z.size());
    chunk("IEND", hd, 0);
    bool ok = !ferror(f);
    return fclose(f) == 0 && ok;
}
bool save_shot() {
    std::vector<u8> px;
    std::string p;
    p.swap(g->shot);
    return gl_read(px, g->fbw, g->fbh) && write_png(p.c_str(), px, g->fbw, g->fbh);
}

} // namespace mg

extern "C" int mg_screenshot(const char* path) {
    if (!mg::g || !mg::g->gl || !path || !*path) return 0;
    mg::g->shot = path;
    return 1;
}
