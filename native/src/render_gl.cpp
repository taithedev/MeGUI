// OpenGL 3.3 core backend. Loads its own functions, so it needs no GL headers or loader library.
#include "internal.h"
#include "shader.h"
#if defined(__EMSCRIPTEN__)
#include <GLES3/gl3.h>
#endif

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
    X(void, GetIntegerv, (GLenum, GLint*)) X(void, GetFloatv, (GLenum, float*)) X(void, PixelStorei, (GLenum, GLint)) X(GLenum, GetError, ()) X(void, Flush, ()) \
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

struct Prog { GLuint id = 0; GLint view = -1, time = -1, emit = -1; };
Prog prog;
std::vector<Prog> custom; // one per mg_effect_register
GLuint postProg = 0, vao = 0, vbo = 0, atlasTex = 0;
GLint pDir, pMode, pPx, pGain;

constexpr int BLOOM = 6;
struct Target { GLuint tex = 0, fbo = 0; int w = 0, h = 0; };
// Every size on screen keeps its own set, because separate windows would otherwise resize one set all the time.
struct Chain { Target blur[3], bloom[BLOOM]; int w = 0, h = 0, used = 0; };
std::vector<Chain> chains;
Target *blur = nullptr, *bloom = nullptr;
struct Sheet { u32 id; Target t; };
std::vector<Sheet> sheets; // the pictures of separate windows

GLuint build(const char* v, const std::string& f, std::string& err) {
    GLuint p = gl.CreateProgram(), s[2];
    const char* src[] = {v, f.c_str()};
    char log[1024] = "";
#if defined(__EMSCRIPTEN__)
    std::string es[2]; // the same shaders with the head of WebGL 2
    for (int i = 0; i < 2; i++) {
        es[i] = src[i];
        es[i].replace(0, es[i].find('\n'), "#version 300 es\nprecision highp float; precision highp int; precision highp sampler2D;");
        src[i] = es[i].c_str();
    }
#endif
    for (int i = 0; i < 2; i++) {
        s[i] = gl.CreateShader(i ? 0x8B30 : 0x8B31);
        gl.ShaderSource(s[i], 1, &src[i], nullptr);
        gl.CompileShader(s[i]);
        GLint ok = 0;
        gl.GetShaderiv(s[i], 0x8B81, &ok);
        if (!ok) { gl.GetShaderInfoLog(s[i], sizeof log, nullptr, log); err = std::string("Shader error: ") + log; gl.DeleteShader(s[i]); gl.DeleteProgram(p); return 0; }
        gl.AttachShader(p, s[i]);
    }
    gl.LinkProgram(p);
    GLint ok = 0;
    gl.GetProgramiv(p, 0x8B82, &ok);
    if (!ok) { gl.GetProgramInfoLog(p, sizeof log, nullptr, log); err = std::string("Shader link error: ") + log; gl.DeleteProgram(p); return 0; }
    for (GLuint x : s) gl.DeleteShader(x);
    return p;
}
bool build_main(Prog& p, const char* effect, std::string& err) {
    p.id = build(MG_GLSL_VERTEX, mg_join({MG_GLSL_PRELUDE, MG_SHADER_HELPERS, effect, MG_SHADER_EFFECTS, MG_SHADER_SHADE, MG_GLSL_MAIN}), err);
    if (!p.id) return false;
    p.view = gl.GetUniformLocation(p.id, "uView");
    p.time = gl.GetUniformLocation(p.id, "uTime");
    p.emit = gl.GetUniformLocation(p.id, "uEmit");
    GLint last;
    gl.GetIntegerv(0x8B8D, &last);
    gl.UseProgram(p.id);
    gl.Uniform1i(gl.GetUniformLocation(p.id, "uAtlas"), 0);
    gl.Uniform1i(gl.GetUniformLocation(p.id, "uTex"), 1);
    gl.Uniform1i(gl.GetUniformLocation(p.id, "uBlur"), 2);
    gl.Uniform1i(gl.GetUniformLocation(p.id, "uSharp"), 3);
    gl.UseProgram((GLuint)last);
    return true;
}
GLuint make_tex(int w, int h, unsigned internal, unsigned format, const void* data, unsigned filter, unsigned type = UBYTE) {
    GLuint t;
    gl.GenTextures(1, &t);
    gl.BindTexture(TEX2D, t);
    gl.TexParameteri(TEX2D, 0x2801, (GLint)filter);
    gl.TexParameteri(TEX2D, 0x2800, (GLint)filter);
    gl.TexParameteri(TEX2D, 0x2802, CLAMP);
    gl.TexParameteri(TEX2D, 0x2803, CLAMP);
    gl.TexImage2D(TEX2D, 0, (GLint)internal, w, h, 0, format, type, data);
    return t;
}
void free_target(Target& t) {
    if (t.tex) { gl.DeleteTextures(1, &t.tex); gl.DeleteFramebuffers(1, &t.fbo); }
    t = Target();
}
void ensure(Target& t, int w, int h, bool hdr) {
    if (t.w == w && t.h == h) return;
    free_target(t);
    t.tex = hdr ? make_tex(w, h, 0x881A, RGBA, nullptr, LINEAR, FLOAT) : make_tex(w, h, RGBA8, RGBA, nullptr, LINEAR);
    gl.GenFramebuffers(1, &t.fbo);
    gl.BindFramebuffer(FBO, t.fbo);
    gl.FramebufferTexture2D(FBO, 0x8CE0, TEX2D, t.tex, 0);
    t.w = w; t.h = h;
}
void use_chain(int w, int h) {
    int frame = g->frame;
    for (size_t i = chains.size(); i-- > 0;) if (chains[i].used < frame - 120 || (chains[i].used < frame - 1 && (chains[i].w != w || chains[i].h != h))) {
        for (auto& t : chains[i].blur) free_target(t);
        for (auto& t : chains[i].bloom) free_target(t);
        chains.erase(chains.begin() + (long)i);
    }
    Chain* c = nullptr;
    for (auto& q : chains) if (q.w == w && q.h == h) c = &q;
    if (!c) { chains.emplace_back(); c = &chains.back(); c->w = w; c->h = h; }
    c->used = frame;
    blur = c->blur; bloom = c->bloom;
}
void post(const Target& src, GLuint dst, int w, int h, float mode, float dx, float dy, float gain) {
    gl.BindFramebuffer(FBO, dst);
    gl.Viewport(0, 0, w, h);
    gl.BindTexture(TEX2D, src.tex);
    gl.Uniform1f(pMode, mode);
    gl.Uniform2f(pPx, 1.f / src.w, 1.f / src.h);
    gl.Uniform2f(pDir, dx, dy);
    gl.Uniform1f(pGain, gain);
    gl.DrawArrays(4, 0, 3);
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
    gl.VertexAttribPointer(8, 4, FLOAT, 0, sizeof(Inst), at(80));
    gl.VertexAttribIPointer(9, 1, UINT, sizeof(Inst), at(96));
}
void do_blur(GLuint target, int w, int h) {
    int qw = std::max(1, w / 4), qh = std::max(1, h / 4);
    gl.ActiveTexture(TEX0 + 2);
    ensure(blur[0], w, h, false); ensure(blur[1], qw, qh, false); ensure(blur[2], qw, qh, false);
    gl.BindFramebuffer(READ_FBO, target);
    gl.BindFramebuffer(DRAW_FBO, blur[0].fbo);
    gl.BlitFramebuffer(0, 0, w, h, 0, 0, w, h, 0x4000, NEAREST);
    gl.Disable(BLEND);
    gl.UseProgram(postProg);
    post(blur[0], blur[1].fbo, qw, qh, 0, 0, 0, 1);
    post(blur[1], blur[2].fbo, qw, qh, 1, 1, 0, 1);
    post(blur[2], blur[1].fbo, qw, qh, 1, 0, 1, 1);
    post(blur[1], blur[2].fbo, qw, qh, 1, 1.7f, 0, 1);
    post(blur[2], blur[1].fbo, qw, qh, 1, 0, 1.7f, 1);
    gl.BindTexture(TEX2D, blur[1].tex);
    gl.ActiveTexture(TEX0 + 3);
    gl.BindTexture(TEX2D, blur[0].tex);
    gl.BindFramebuffer(FBO, target);
    gl.Viewport(0, 0, w, h);
    gl.Enable(BLEND);
}
void draw_all(const DrawList& dl, GLuint target, int w, int h, float time, float emit) {
    GLuint cur = 0;
    for (size_t i = 0; i < dl.cmds.size(); i++) {
        const Cmd& c = dl.cmds[i];
        int end = i + 1 < dl.cmds.size() ? dl.cmds[i + 1].start : (int)dl.v.size();
        if (end <= c.start) continue;
        if (c.blur && emit <= 0) { do_blur(target, w, h); cur = 0; }
        const Prog& p = c.fx > 0 && (size_t)c.fx <= custom.size() && custom[(size_t)c.fx - 1].id ? custom[(size_t)c.fx - 1] : prog;
        if (cur != p.id) {
            gl.UseProgram(cur = p.id);
            gl.Uniform2f(p.view, (float)w, (float)h);
            gl.Uniform1f(p.time, time);
            gl.Uniform1f(p.emit, emit);
        }
        gl.ActiveTexture(TEX0 + 1);
        gl.BindTexture(TEX2D, c.tex);
        attribs((size_t)c.start);
        gl.DrawArraysInstanced(5, 0, 4, end - c.start);
    }
}
// Glow comes only from what is marked as emitting, so white text and bright photos stay crisp.
void do_bloom(const DrawList& dl, GLuint target, int w, int h, float time, float strength, float radius) {
    int n = 0, bw = std::max(1, w / 2), bh = std::max(1, h / 2);
    gl.ActiveTexture(TEX0 + 2);
    for (; n < BLOOM && std::min(bw, bh) >= 4; n++, bw /= 2, bh /= 2) ensure(bloom[n], bw, bh, true);
    if (n < 2) return;
    gl.BindTexture(TEX2D, 0); // never sample what is being drawn to
    gl.BindFramebuffer(FBO, bloom[0].fbo);
    gl.Viewport(0, 0, bloom[0].w, bloom[0].h);
    gl.ClearColor(0, 0, 0, 0);
    gl.Clear(0x4000);
    draw_all(dl, bloom[0].fbo, w, h, time, 1);
    gl.UseProgram(postProg);
    gl.ActiveTexture(TEX0 + 2);
    gl.Disable(BLEND);
    for (int i = 1; i < n; i++) post(bloom[i - 1], bloom[i].fbo, bloom[i].w, bloom[i].h, 2, 0, 0, 1);
    gl.Enable(BLEND);
    gl.BlendFuncSeparate(1, 1, 1, 1);
    for (int i = n - 1; i > 1; i--) post(bloom[i], bloom[i - 1].fbo, bloom[i - 1].w, bloom[i - 1].h, 3, 0, 0, radius);
    gl.BlendFuncSeparate(1, 0x0301, 0, 1); // screen: brightens without clipping, keeps the target's alpha
    gl.ActiveTexture(TEX0 + 1);
    gl.BindTexture(TEX2D, bloom[0].tex);
    gl.ActiveTexture(TEX0 + 2);
    post(bloom[1], target, w, h, 4, 0, 0, strength);
}

void gl_render(const DrawList& dl, int w, int h, float time);
void gl_shutdown();
bool gl_read(std::vector<u8>& px, int w, int h);
unsigned gl_texture(const u8* p, int w, int h);
void gl_texture_free(unsigned t);
unsigned gl_wrap(void* native) { return (unsigned)(uintptr_t)native; }
bool gl_effect(int index, const char* code, std::string& err) {
    Prog p;
    if (!build_main(p, code, err)) return false;
    if (custom.size() <= (size_t)index) custom.resize((size_t)index + 1);
    if (custom[(size_t)index].id) gl.DeleteProgram(custom[(size_t)index].id);
    custom[(size_t)index] = p;
    return true;
}
const Renderer GL = {gl_render, gl_shutdown, gl_read, gl_texture, gl_texture_free, gl_wrap, gl_effect};

} // namespace

bool gl_init(mg_gl_loader load, std::string& err) {
#if defined(__EMSCRIPTEN__)
    (void)load;
#define X(ret, name, args) gl.name = reinterpret_cast<decltype(gl.name)>(&::gl##name);
    GL_FUNCS(X)
#undef X
#else
#define X(ret, name, args) gl.name = reinterpret_cast<decltype(gl.name)>(load("gl" #name)); if (!gl.name) { err = "OpenGL 3.3 is required: gl" #name " is missing"; return false; }
    GL_FUNCS(X)
#undef X
#endif
    if (!build_main(prog, MG_SHADER_NO_EFFECT, err) || !(postProg = build(MG_GLSL_POST_VERTEX, mg_join({MG_GLSL_POST_PRELUDE, MG_SHADER_POST, MG_GLSL_POST_MAIN}), err))) return false;
    pDir = gl.GetUniformLocation(postProg, "uDir");
    pMode = gl.GetUniformLocation(postProg, "uMode");
    pPx = gl.GetUniformLocation(postProg, "uPx");
    pGain = gl.GetUniformLocation(postProg, "uGain");
    GLint last;
    gl.GetIntegerv(0x8B8D, &last);
    gl.UseProgram(postProg);
    gl.Uniform1i(gl.GetUniformLocation(postProg, "uSrc"), 2);
    gl.Uniform1i(gl.GetUniformLocation(postProg, "uLit"), 1);
    gl.UseProgram((GLuint)last);
    gl.GenVertexArrays(1, &vao);
    gl.GenBuffers(1, &vbo);
    gl.PixelStorei(0x0CF5, 1);
    atlasTex = make_tex(Atlas::SIZE, Atlas::SIZE, R8, RED, nullptr, NEAREST);
    g->rd = &GL;
    return true;
}

namespace {
void gl_render(const DrawList& dl, int w, int h, float time) {
    if (w <= 0 || h <= 0 || dl.v.empty()) return;
    use_chain(w, h);
    // Remember the host program's state.
    float oClear[4];
    gl.GetFloatv(0x0C22, oClear);
    GLint oProg, oVao, oBuf, oDraw, oRead, oAct, oView[4], oTex[4], oUnpack, oRow, oBlend[4], oEq;
    gl.GetIntegerv(0x8B8D, &oProg); gl.GetIntegerv(0x85B5, &oVao); gl.GetIntegerv(0x8894, &oBuf); gl.GetIntegerv(0x8CA6, &oDraw); gl.GetIntegerv(0x8CAA, &oRead);
    gl.GetIntegerv(0x84E0, &oAct); gl.GetIntegerv(0x0BA2, oView); gl.GetIntegerv(0x0CF5, &oUnpack); gl.GetIntegerv(0x0CF2, &oRow); gl.GetIntegerv(0x8009, &oEq);
    gl.GetIntegerv(0x80C9, &oBlend[0]); gl.GetIntegerv(0x80C8, &oBlend[1]); gl.GetIntegerv(0x80CB, &oBlend[2]); gl.GetIntegerv(0x80CA, &oBlend[3]);
#if defined(__EMSCRIPTEN__)
    constexpr int CAPS = 5; // WebGL has no switch for sRGB
#else
    constexpr int CAPS = 6;
#endif
    const GLenum caps[] = {BLEND, SCISSOR, DEPTH, CULL, STENCIL, SRGB};
    GLboolean oCap[6];
    for (int i = 0; i < CAPS; i++) { oCap[i] = gl.IsEnabled(caps[i]); gl.Disable(caps[i]); }
    for (int i = 0; i < 4; i++) { gl.ActiveTexture(TEX0 + (GLenum)i); gl.GetIntegerv(0x8069, &oTex[i]); }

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
    for (GLuint i = 0; i < 10; i++) { gl.EnableVertexAttribArray(i); gl.VertexAttribDivisor(i, 1); }
    draw_all(dl, (GLuint)oDraw, w, h, time, 0);
    if (g->bloom > 0 && glows(dl)) do_bloom(dl, (GLuint)oDraw, w, h, time, g->bloom, lerpf(.35f, 1.1f, g->bloomRadius));

    if (g->rounded && &dl == &g->out) { // the corners of a borderless window
        DrawList cut, *old = g->dl;
        g->dl = &cut;
        g->alpha = 1;
        g->clips.assign(1, app_rect());
        Radii own;
        for (auto& q : g->windows) if (q->frame == g->frame && q->flags & MG_WINDOW_FILL) own = q->corners;
        Shape use(own);
        mask(app_rect(), M(MG_METRIC_WINDOW_RADIUS));
        g->dl = old;
        gl.BlendFuncSeparate(0, 0x0302, 0, 0x0302);
        gl.BufferData(ARRAY, (ptrdiff_t)(cut.v.size() * sizeof(Inst)), cut.v.data(), 0x88E0);
        draw_all(cut, (GLuint)oDraw, g->fbw, h, time, 0);
    }

    for (int i = 0; i < 4; i++) { gl.ActiveTexture(TEX0 + (GLenum)i); gl.BindTexture(TEX2D, (GLuint)oTex[i]); }
    gl.ActiveTexture((GLenum)oAct);
    for (int i = 0; i < CAPS; i++) if (oCap[i]) gl.Enable(caps[i]); else gl.Disable(caps[i]);
    gl.BlendEquation((GLenum)oEq);
    gl.BlendFuncSeparate((GLenum)oBlend[0], (GLenum)oBlend[1], (GLenum)oBlend[2], (GLenum)oBlend[3]);
    gl.PixelStorei(0x0CF5, oUnpack); gl.PixelStorei(0x0CF2, oRow);
    gl.BindVertexArray((GLuint)oVao);
    gl.BindBuffer(ARRAY, (GLuint)oBuf);
    gl.UseProgram((GLuint)oProg);
    gl.BindFramebuffer(DRAW_FBO, (GLuint)oDraw); gl.BindFramebuffer(READ_FBO, (GLuint)oRead);
    gl.Viewport(oView[0], oView[1], oView[2], oView[3]);
    gl.ClearColor(oClear[0], oClear[1], oClear[2], oClear[3]);
}

void gl_shutdown() {
    for (auto& c : chains) { for (auto& t : c.blur) free_target(t); for (auto& t : c.bloom) free_target(t); }
    for (auto& s : sheets) free_target(s.t);
    chains.clear(); sheets.clear();
    blur = bloom = nullptr;
    if (atlasTex) gl.DeleteTextures(1, &atlasTex);
    if (vbo) gl.DeleteBuffers(1, &vbo);
    if (vao) gl.DeleteVertexArrays(1, &vao);
    if (prog.id) gl.DeleteProgram(prog.id);
    for (auto& p : custom) if (p.id) gl.DeleteProgram(p.id);
    if (postProg) gl.DeleteProgram(postProg);
    custom.clear();
    prog = Prog();
    atlasTex = vbo = vao = postProg = 0;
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
} // namespace

// Vertex arrays and framebuffers belong to one context, but textures are shared. So the main context draws every
// separate window into a texture, and the context of that window only has to copy it.
void gl_surface(u32 id, const DrawList& dl, int w, int h, float time) {
    Sheet* s = nullptr;
    for (auto& q : sheets) if (q.id == id) s = &q;
    if (!s) { sheets.push_back({id, {}}); s = &sheets.back(); }
    GLint fb, tx;
    gl.GetIntegerv(0x8CA6, &fb); gl.GetIntegerv(0x8069, &tx);
    ensure(s->t, w, h, false);
    gl.BindTexture(TEX2D, (GLuint)tx);
    gl.BindFramebuffer(FBO, s->t.fbo);
    gl.Viewport(0, 0, w, h);
    gl_clear(0, 0, 0, 0);
    gl_render(dl, w, h, time);
    gl.BindFramebuffer(FBO, (GLuint)fb);
    gl.Flush(); // other contexts see it from here on
}
void gl_surface_present(u32 id, int fbw, int fbh) {
    gl.Viewport(0, 0, fbw, fbh);
    gl_clear(0, 0, 0, 0);
    for (auto& s : sheets) {
        if (s.id != id) continue;
        GLuint f;
        gl.GenFramebuffers(1, &f);
        gl.BindFramebuffer(READ_FBO, f);
        gl.FramebufferTexture2D(READ_FBO, 0x8CE0, TEX2D, s.t.tex, 0);
        int w = std::min(s.t.w, fbw), h = std::min(s.t.h, fbh); // from the top left corner while the sizes differ
        gl.BlitFramebuffer(0, s.t.h - h, w, s.t.h, 0, fbh - h, w, fbh, 0x4000, NEAREST);
        gl.BindFramebuffer(READ_FBO, 0);
        gl.DeleteFramebuffers(1, &f);
    }
}
void gl_surface_free(u32 id) {
    for (size_t i = sheets.size(); i-- > 0;) if (sheets[i].id == id) { free_target(sheets[i].t); sheets.erase(sheets.begin() + (long)i); }
}
bool gl_surface_read(u32 id, std::vector<u8>& px, int& w, int& h) {
    for (auto& s : sheets) {
        if (s.id != id) continue;
        GLint fb;
        gl.GetIntegerv(0x8CAA, &fb);
        gl.BindFramebuffer(READ_FBO, s.t.fbo);
        bool ok = gl_read(px, w = s.t.w, h = s.t.h);
        gl.BindFramebuffer(READ_FBO, (GLuint)fb);
        return ok;
    }
    return false;
}
void gl_clear(float r, float gg, float b, float a) { gl.ClearColor(r, gg, b, a); gl.Clear(0x4000); }

} // namespace mg
