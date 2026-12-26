// Direct3D 11 backend. Uses the host's device and draws to the render target that is bound.
#include "internal.h"
#include "shader.h"

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <d3d11.h>
#include <d3dcompiler.h>
#include <cstddef>

namespace mg {
namespace {

template <class T> void drop(T*& p) { if (p) p->Release(); p = nullptr; }

struct Target { ID3D11Texture2D* tex = nullptr; ID3D11RenderTargetView* rtv = nullptr; ID3D11ShaderResourceView* srv = nullptr; int w = 0, h = 0; DXGI_FORMAT f = DXGI_FORMAT_UNKNOWN; };
struct FrameData { float view[2], time, emit; };
struct PostData { float px[2], dir[2], mode, gain, pad[2]; };
constexpr int BLOOM = 6;

HMODULE compilerDll = nullptr;
pD3DCompile compile = nullptr;
ID3D11Device* dev = nullptr;
ID3D11DeviceContext* ctx = nullptr;
ID3D11VertexShader *vs = nullptr, *postVs = nullptr;
ID3D11PixelShader *ps = nullptr, *postPs = nullptr;
std::vector<ID3D11PixelShader*> custom;
ID3D11InputLayout* layout = nullptr;
ID3D11Buffer *instances = nullptr, *frameCb = nullptr, *postCb = nullptr;
size_t capacity = 0;
ID3D11SamplerState *nearest = nullptr, *linear = nullptr;
ID3D11BlendState *blendOver = nullptr, *blendNone = nullptr, *blendAdd = nullptr, *blendScreen = nullptr;
ID3D11RasterizerState* raster = nullptr;
ID3D11DepthStencilState* depth = nullptr;
ID3D11Texture2D* atlas = nullptr;
ID3D11ShaderResourceView* atlasView = nullptr;
std::vector<ID3D11ShaderResourceView*> textures; // texture ids are positions in here, plus one
// Every size on screen keeps its own set, because separate windows would otherwise resize one set all the time.
struct Chain { Target blur[3], bloom[BLOOM]; int w = 0, h = 0, used = 0; };
std::vector<Chain> chains;
Target *blur = nullptr, *bloom = nullptr;

ID3DBlob* build(const std::string& src, const char* entry, const char* target, std::string& err) {
    ID3DBlob *out = nullptr, *log = nullptr;
    HRESULT hr = compile(src.data(), src.size(), "megui", nullptr, nullptr, entry, target, D3DCOMPILE_OPTIMIZATION_LEVEL2, 0, &out, &log);
    if (FAILED(hr)) { err = "Shader error: " + (log ? std::string((const char*)log->GetBufferPointer(), log->GetBufferSize()) : std::string("unknown")); drop(out); }
    drop(log);
    return out;
}
std::string main_source(const char* effect) { return std::string(MG_HLSL_PRELUDE MG_SHADER_HELPERS) + effect + MG_SHADER_EFFECTS + MG_SHADER_SHADE MG_HLSL_MAIN; }

void free_target(Target& t) { drop(t.srv); drop(t.rtv); drop(t.tex); t = Target(); }
void free_chain(Chain& c) { for (auto& t : c.blur) free_target(t); for (auto& t : c.bloom) free_target(t); }
void use_chain(int w, int h) {
    int frame = g->frame;
    for (size_t i = chains.size(); i-- > 0;) if (chains[i].used < frame - 120 || (chains[i].used < frame - 1 && (chains[i].w != w || chains[i].h != h))) { free_chain(chains[i]); chains.erase(chains.begin() + (long)i); }
    Chain* c = nullptr;
    for (auto& q : chains) if (q.w == w && q.h == h) c = &q;
    if (!c) { chains.emplace_back(); c = &chains.back(); c->w = w; c->h = h; }
    c->used = frame;
    blur = c->blur; bloom = c->bloom;
}
bool ensure(Target& t, int w, int h, DXGI_FORMAT f) {
    if (t.tex && t.w == w && t.h == h && t.f == f) return true;
    free_target(t);
    D3D11_TEXTURE2D_DESC d{};
    d.Width = (UINT)w; d.Height = (UINT)h; d.MipLevels = d.ArraySize = 1; d.Format = f; d.SampleDesc.Count = 1;
    d.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
    if (FAILED(dev->CreateTexture2D(&d, nullptr, &t.tex)) || FAILED(dev->CreateRenderTargetView(t.tex, nullptr, &t.rtv)) || FAILED(dev->CreateShaderResourceView(t.tex, nullptr, &t.srv))) { free_target(t); return false; }
    t.w = w; t.h = h; t.f = f;
    return true;
}
template <class T> void upload(ID3D11Buffer* b, const T& v) {
    D3D11_MAPPED_SUBRESOURCE m;
    if (SUCCEEDED(ctx->Map(b, 0, D3D11_MAP_WRITE_DISCARD, 0, &m))) { memcpy(m.pData, &v, sizeof v); ctx->Unmap(b, 0); }
}
void viewport(int w, int h) { D3D11_VIEWPORT v{0, 0, (float)w, (float)h, 0, 1}; ctx->RSSetViewports(1, &v); }

void post(const Target& src, ID3D11ShaderResourceView* lit, ID3D11RenderTargetView* dst, int w, int h, float mode, float dx, float dy, float gain) {
    ID3D11ShaderResourceView* none[2] = {};
    ctx->PSSetShaderResources(0, 2, none);
    ctx->OMSetRenderTargets(1, &dst, nullptr);
    ID3D11ShaderResourceView* in[2] = {src.srv, lit};
    ctx->PSSetShaderResources(0, 2, in);
    viewport(w, h);
    upload(postCb, PostData{{1.f / src.w, 1.f / src.h}, {dx, dy}, mode, gain, {0, 0}});
    ctx->Draw(3, 0);
}
void begin_post() {
    ctx->VSSetShader(postVs, nullptr, 0); ctx->PSSetShader(postPs, nullptr, 0);
    ctx->IASetInputLayout(nullptr);
    ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ctx->PSSetConstantBuffers(0, 1, &postCb);
    ctx->PSSetSamplers(0, 1, &linear);
}
void begin_main(int w, int h, float time, float emit) {
    UINT stride = sizeof(Inst), zero = 0;
    ID3D11SamplerState* s[2] = {nearest, linear};
    ctx->VSSetShader(vs, nullptr, 0);
    ctx->IASetInputLayout(layout);
    ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
    ctx->IASetVertexBuffers(0, 1, &instances, &stride, &zero);
    ctx->VSSetConstantBuffers(0, 1, &frameCb); ctx->PSSetConstantBuffers(0, 1, &frameCb);
    ctx->PSSetSamplers(0, 2, s);
    upload(frameCb, FrameData{{(float)w, (float)h}, time, emit});
}
void do_blur(ID3D11RenderTargetView* target, int w, int h) {
    int qw = std::max(1, w / 4), qh = std::max(1, h / 4);
    ID3D11Resource* res = nullptr;
    target->GetResource(&res);
    ID3D11Texture2D* tex = nullptr;
    res->QueryInterface(__uuidof(ID3D11Texture2D), (void**)&tex);
    drop(res);
    if (!tex) return;
    D3D11_TEXTURE2D_DESC td; tex->GetDesc(&td);
    D3D11_RENDER_TARGET_VIEW_DESC vd; target->GetDesc(&vd);
    int tw = std::max(1, (int)td.Width), th = std::max(1, (int)td.Height);
    if (ensure(blur[0], tw, th, vd.Format) && ensure(blur[1], qw, qh, DXGI_FORMAT_R8G8B8A8_UNORM) && ensure(blur[2], qw, qh, DXGI_FORMAT_R8G8B8A8_UNORM)) {
        ctx->OMSetRenderTargets(0, nullptr, nullptr);
        if (td.SampleDesc.Count > 1) ctx->ResolveSubresource(blur[0].tex, 0, tex, 0, vd.Format);
        else ctx->CopySubresourceRegion(blur[0].tex, 0, 0, 0, 0, tex, 0, nullptr);
        begin_post();
        ctx->OMSetBlendState(blendNone, nullptr, ~0u);
        post(blur[0], nullptr, blur[1].rtv, qw, qh, 0, 0, 0, 1);
        post(blur[1], nullptr, blur[2].rtv, qw, qh, 1, 1, 0, 1);
        post(blur[2], nullptr, blur[1].rtv, qw, qh, 1, 0, 1, 1);
        post(blur[1], nullptr, blur[2].rtv, qw, qh, 1, 1.7f, 0, 1);
        post(blur[2], nullptr, blur[1].rtv, qw, qh, 1, 0, 1.7f, 1);
        ID3D11ShaderResourceView* none[2] = {};
        ctx->PSSetShaderResources(0, 2, none);
        ctx->OMSetBlendState(blendOver, nullptr, ~0u);
    }
    drop(tex);
    ctx->OMSetRenderTargets(1, &target, nullptr);
    viewport(w, h);
}
void draw_all(const DrawList& dl, ID3D11RenderTargetView* target, int w, int h, float time, float emit) {
    begin_main(w, h, time, emit);
    ID3D11ShaderResourceView* behind = emit > 0 ? nullptr : blur[1].srv;
    for (size_t i = 0; i < dl.cmds.size(); i++) {
        const Cmd& c = dl.cmds[i];
        int end = i + 1 < dl.cmds.size() ? dl.cmds[i + 1].start : (int)dl.v.size();
        if (end <= c.start) continue;
        if (c.blur && emit <= 0) { do_blur(target, w, h); begin_main(w, h, time, emit); behind = blur[1].srv; }
        ID3D11PixelShader* p = c.fx > 0 && (size_t)c.fx <= custom.size() && custom[(size_t)c.fx - 1] ? custom[(size_t)c.fx - 1] : ps;
        ID3D11ShaderResourceView* in[3] = {atlasView, c.tex && c.tex <= textures.size() ? textures[c.tex - 1] : nullptr, behind};
        ctx->PSSetShader(p, nullptr, 0);
        ctx->PSSetShaderResources(0, 3, in);
        ctx->DrawInstanced(4, (UINT)(end - c.start), 0, (UINT)c.start);
    }
}
void do_bloom(const DrawList& dl, ID3D11RenderTargetView* target, int w, int h, float time, float strength, float radius) {
    int n = 0, bw = std::max(1, w / 2), bh = std::max(1, h / 2);
    for (; n < BLOOM && std::min(bw, bh) >= 4; n++, bw /= 2, bh /= 2) if (!ensure(bloom[n], bw, bh, DXGI_FORMAT_R16G16B16A16_FLOAT)) return;
    if (n < 2) return;
    ID3D11ShaderResourceView* none[3] = {};
    const float zero[4] = {};
    ctx->PSSetShaderResources(0, 3, none);
    ctx->OMSetRenderTargets(1, &bloom[0].rtv, nullptr);
    ctx->ClearRenderTargetView(bloom[0].rtv, zero);
    viewport(bloom[0].w, bloom[0].h);
    draw_all(dl, bloom[0].rtv, w, h, time, 1);
    begin_post();
    ctx->OMSetBlendState(blendNone, nullptr, ~0u);
    for (int i = 1; i < n; i++) post(bloom[i - 1], nullptr, bloom[i].rtv, bloom[i].w, bloom[i].h, 2, 0, 0, 1);
    ctx->OMSetBlendState(blendAdd, nullptr, ~0u);
    for (int i = n - 1; i > 1; i--) post(bloom[i], nullptr, bloom[i - 1].rtv, bloom[i - 1].w, bloom[i - 1].h, 3, 0, 0, radius);
    ctx->OMSetBlendState(blendScreen, nullptr, ~0u);
    post(bloom[1], bloom[0].srv, target, w, h, 4, 0, 0, strength);
}

// Everything this backend touches, so the host's next draw call sees its own state.
struct Saved {
    ID3D11VertexShader* v = nullptr; ID3D11PixelShader* p = nullptr; ID3D11GeometryShader* gs = nullptr; ID3D11HullShader* hs = nullptr; ID3D11DomainShader* ds = nullptr;
    ID3D11InputLayout* il = nullptr; ID3D11Buffer *vb = nullptr, *vc = nullptr, *pc = nullptr; UINT stride = 0, offset = 0; D3D11_PRIMITIVE_TOPOLOGY topo;
    ID3D11ShaderResourceView* sr[3] = {}; ID3D11SamplerState* sa[2] = {}; ID3D11RasterizerState* rs = nullptr;
    ID3D11BlendState* bs = nullptr; float bf[4]; UINT mask = 0, ref = 0; ID3D11DepthStencilState* dss = nullptr;
    ID3D11RenderTargetView* rt[D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT] = {}; ID3D11DepthStencilView* dsv = nullptr;
    UINT vps = D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE; D3D11_VIEWPORT vp[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE];
    Saved() {
        ctx->VSGetShader(&v, nullptr, nullptr); ctx->PSGetShader(&p, nullptr, nullptr); ctx->GSGetShader(&gs, nullptr, nullptr); ctx->HSGetShader(&hs, nullptr, nullptr); ctx->DSGetShader(&ds, nullptr, nullptr);
        ctx->IAGetInputLayout(&il); ctx->IAGetVertexBuffers(0, 1, &vb, &stride, &offset); ctx->IAGetPrimitiveTopology(&topo);
        ctx->VSGetConstantBuffers(0, 1, &vc); ctx->PSGetConstantBuffers(0, 1, &pc); ctx->PSGetShaderResources(0, 3, sr); ctx->PSGetSamplers(0, 2, sa);
        ctx->RSGetState(&rs); ctx->RSGetViewports(&vps, vp); ctx->OMGetBlendState(&bs, bf, &mask); ctx->OMGetDepthStencilState(&dss, &ref);
        ctx->OMGetRenderTargets(D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT, rt, &dsv);
    }
    ~Saved() {
        ID3D11ShaderResourceView* none[3] = {};
        ctx->PSSetShaderResources(0, 3, none);
        ctx->OMSetRenderTargets(D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT, rt, dsv);
        ctx->VSSetShader(v, nullptr, 0); ctx->PSSetShader(p, nullptr, 0); ctx->GSSetShader(gs, nullptr, 0); ctx->HSSetShader(hs, nullptr, 0); ctx->DSSetShader(ds, nullptr, 0);
        ctx->IASetInputLayout(il); ctx->IASetVertexBuffers(0, 1, &vb, &stride, &offset); ctx->IASetPrimitiveTopology(topo);
        ctx->VSSetConstantBuffers(0, 1, &vc); ctx->PSSetConstantBuffers(0, 1, &pc); ctx->PSSetShaderResources(0, 3, sr); ctx->PSSetSamplers(0, 2, sa);
        ctx->RSSetState(rs); ctx->RSSetViewports(vps, vps ? vp : nullptr); ctx->OMSetBlendState(bs, bf, mask); ctx->OMSetDepthStencilState(dss, ref);
        drop(v); drop(p); drop(gs); drop(hs); drop(ds); drop(il); drop(vb); drop(vc); drop(pc); drop(rs); drop(bs); drop(dss); drop(dsv);
        for (auto& x : sr) drop(x);
        for (auto& x : sa) drop(x);
        for (auto& x : rt) drop(x);
    }
};

void dx_render(const DrawList& dl, int w, int h, float time) {
    if (w <= 0 || h <= 0 || dl.v.empty()) return;
    use_chain(w, h);
    Saved saved;
    ID3D11RenderTargetView* target = saved.rt[0];
    if (!target) return;
    if (capacity < dl.v.size()) {
        drop(instances);
        capacity = 0;
        D3D11_BUFFER_DESC d{};
        d.ByteWidth = (UINT)((dl.v.size() + 2048) * sizeof(Inst)); d.Usage = D3D11_USAGE_DYNAMIC; d.BindFlags = D3D11_BIND_VERTEX_BUFFER; d.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
        if (FAILED(dev->CreateBuffer(&d, nullptr, &instances))) return;
        capacity = dl.v.size() + 2048;
    }
    D3D11_MAPPED_SUBRESOURCE m;
    if (FAILED(ctx->Map(instances, 0, D3D11_MAP_WRITE_DISCARD, 0, &m))) return;
    memcpy(m.pData, dl.v.data(), dl.v.size() * sizeof(Inst));
    ctx->Unmap(instances, 0);
    Atlas& a = g->atlas;
    if (a.dirty1 > a.dirty0) {
        D3D11_BOX b{0, (UINT)a.dirty0, 0, Atlas::SIZE, (UINT)a.dirty1, 1};
        ctx->UpdateSubresource(atlas, 0, &b, a.px.data() + (size_t)a.dirty0 * Atlas::SIZE, Atlas::SIZE, 0);
        a.dirty0 = Atlas::SIZE; a.dirty1 = 0;
    }
    ctx->GSSetShader(nullptr, nullptr, 0); ctx->HSSetShader(nullptr, nullptr, 0); ctx->DSSetShader(nullptr, nullptr, 0);
    ctx->RSSetState(raster);
    ctx->OMSetDepthStencilState(depth, 0);
    ctx->OMSetBlendState(blendOver, nullptr, ~0u);
    ctx->OMSetRenderTargets(1, &target, nullptr);
    viewport(w, h);
    draw_all(dl, target, w, h, time, 0);
    if (g->bloom > 0 && glows(dl)) do_bloom(dl, target, w, h, time, g->bloom, lerpf(.35f, 1.1f, g->bloomRadius));
}

void dx_shutdown() {
    for (auto& c : chains) free_chain(c);
    chains.clear();
    blur = bloom = nullptr;
    for (auto& t : textures) drop(t);
    for (auto& p : custom) drop(p);
    textures.clear(); custom.clear();
    drop(atlasView); drop(atlas); drop(depth); drop(raster); drop(blendOver); drop(blendNone); drop(blendAdd); drop(blendScreen);
    drop(nearest); drop(linear); drop(instances); drop(frameCb); drop(postCb); drop(layout); drop(vs); drop(ps); drop(postVs); drop(postPs);
    capacity = 0;
    drop(ctx); drop(dev);
    compile = nullptr;
    if (compilerDll) FreeLibrary(compilerDll);
    compilerDll = nullptr;
}
bool dx_read(std::vector<u8>&, int, int) { return false; } // the host owns the target

unsigned add_texture(ID3D11ShaderResourceView* v) {
    for (size_t i = 0; i < textures.size(); i++) if (!textures[i]) { textures[i] = v; return (unsigned)i + 1; }
    textures.push_back(v);
    return (unsigned)textures.size();
}
unsigned dx_texture(const u8* px, int w, int h) {
    D3D11_TEXTURE2D_DESC d{};
    d.Width = (UINT)w; d.Height = (UINT)h; d.MipLevels = d.ArraySize = 1; d.Format = DXGI_FORMAT_R8G8B8A8_UNORM; d.SampleDesc.Count = 1; d.Usage = D3D11_USAGE_IMMUTABLE; d.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    D3D11_SUBRESOURCE_DATA s{px, (UINT)w * 4, 0};
    ID3D11Texture2D* t = nullptr;
    ID3D11ShaderResourceView* v = nullptr;
    if (FAILED(dev->CreateTexture2D(&d, &s, &t))) return 0;
    HRESULT hr = dev->CreateShaderResourceView(t, nullptr, &v);
    drop(t);
    return FAILED(hr) ? 0 : add_texture(v);
}
void dx_texture_free(unsigned t) { if (t && t <= textures.size()) drop(textures[t - 1]); }
unsigned dx_wrap(void* native) {
    auto* v = (ID3D11ShaderResourceView*)native;
    for (size_t i = 0; i < textures.size(); i++) if (textures[i] == v) return (unsigned)i + 1;
    v->AddRef();
    return add_texture(v);
}
bool dx_effect(int index, const char* code, std::string& err) {
    ID3DBlob* b = build(main_source(code), "ps", "ps_4_0", err);
    if (!b) return false;
    ID3D11PixelShader* p = nullptr;
    HRESULT hr = dev->CreatePixelShader(b->GetBufferPointer(), b->GetBufferSize(), nullptr, &p);
    drop(b);
    if (FAILED(hr)) { err = "Direct3D could not create the effect"; return false; }
    if (custom.size() <= (size_t)index) custom.resize((size_t)index + 1);
    drop(custom[(size_t)index]);
    custom[(size_t)index] = p;
    return true;
}
const Renderer DX = {dx_render, dx_shutdown, dx_read, dx_texture, dx_texture_free, dx_wrap, dx_effect};

bool start(std::string& err) {
    // Loaded by name, so programs that never use Direct3D do not depend on it.
    compilerDll = LoadLibraryA("d3dcompiler_47.dll");
    if (compilerDll) compile = (pD3DCompile)(void*)GetProcAddress(compilerDll, "D3DCompile");
    if (!compile) { err = "d3dcompiler_47.dll was not found"; return false; }
    const std::string src = main_source(MG_SHADER_NO_EFFECT), psrc = MG_HLSL_POST_PRELUDE MG_SHADER_POST MG_HLSL_POST_MAIN;
    ID3DBlob *a = build(src, "vs", "vs_4_0", err), *b = a ? build(src, "ps", "ps_4_0", err) : nullptr, *c = b ? build(psrc, "vs", "vs_4_0", err) : nullptr, *d = c ? build(psrc, "ps", "ps_4_0", err) : nullptr;
    bool ok = d != nullptr;
    if (ok) {
        auto at = [](const char* name, DXGI_FORMAT f, size_t offset) { return D3D11_INPUT_ELEMENT_DESC{name, 0, f, 0, (UINT)offset, D3D11_INPUT_PER_INSTANCE_DATA, 1}; };
        const DXGI_FORMAT f4 = DXGI_FORMAT_R32G32B32A32_FLOAT, c4 = DXGI_FORMAT_R8G8B8A8_UNORM;
        const D3D11_INPUT_ELEMENT_DESC el[] = {
            at("A", f4, offsetof(Inst, rect)), at("B", f4, offsetof(Inst, uv)), at("C", f4, offsetof(Inst, clip)), at("D", c4, offsetof(Inst, c0)), at("E", c4, offsetof(Inst, c1)),
            at("F", c4, offsetof(Inst, c2)), at("G", DXGI_FORMAT_R32_UINT, offsetof(Inst, corners)), at("H", f4, offsetof(Inst, radius))};
        auto cb = [](size_t n) { D3D11_BUFFER_DESC q{}; q.ByteWidth = (UINT)n; q.Usage = D3D11_USAGE_DYNAMIC; q.BindFlags = D3D11_BIND_CONSTANT_BUFFER; q.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE; return q; };
        const D3D11_BUFFER_DESC fd = cb(sizeof(FrameData)), pd = cb(sizeof(PostData));
        auto sampler = [](D3D11_FILTER f) { D3D11_SAMPLER_DESC q{}; q.Filter = f; q.AddressU = q.AddressV = q.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP; q.ComparisonFunc = D3D11_COMPARISON_NEVER; q.MaxLOD = D3D11_FLOAT32_MAX; return q; };
        const D3D11_SAMPLER_DESC sn = sampler(D3D11_FILTER_MIN_MAG_MIP_POINT), sl = sampler(D3D11_FILTER_MIN_MAG_MIP_LINEAR);
        auto blend = [](bool on, D3D11_BLEND dst, D3D11_BLEND srcA, D3D11_BLEND dstA) {
            D3D11_BLEND_DESC q{};
            auto& t = q.RenderTarget[0];
            t.BlendEnable = on; t.SrcBlend = D3D11_BLEND_ONE; t.DestBlend = dst; t.SrcBlendAlpha = srcA; t.DestBlendAlpha = dstA; t.BlendOp = t.BlendOpAlpha = D3D11_BLEND_OP_ADD; t.RenderTargetWriteMask = 15;
            return q;
        };
        const D3D11_BLEND_DESC b0 = blend(true, D3D11_BLEND_INV_SRC_ALPHA, D3D11_BLEND_ONE, D3D11_BLEND_INV_SRC_ALPHA), b1 = blend(false, D3D11_BLEND_ZERO, D3D11_BLEND_ONE, D3D11_BLEND_ZERO),
                               b2 = blend(true, D3D11_BLEND_ONE, D3D11_BLEND_ONE, D3D11_BLEND_ONE), b3 = blend(true, D3D11_BLEND_INV_SRC_COLOR, D3D11_BLEND_ZERO, D3D11_BLEND_ONE);
        D3D11_RASTERIZER_DESC rd{}; rd.FillMode = D3D11_FILL_SOLID; rd.CullMode = D3D11_CULL_NONE; rd.DepthClipEnable = TRUE; rd.MultisampleEnable = TRUE;
        D3D11_DEPTH_STENCIL_DESC dd{}; dd.DepthFunc = D3D11_COMPARISON_ALWAYS;
        D3D11_TEXTURE2D_DESC td{}; td.Width = td.Height = Atlas::SIZE; td.MipLevels = td.ArraySize = 1; td.Format = DXGI_FORMAT_R8_UNORM; td.SampleDesc.Count = 1; td.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        ok = SUCCEEDED(dev->CreateVertexShader(a->GetBufferPointer(), a->GetBufferSize(), nullptr, &vs)) && SUCCEEDED(dev->CreatePixelShader(b->GetBufferPointer(), b->GetBufferSize(), nullptr, &ps)) &&
             SUCCEEDED(dev->CreateVertexShader(c->GetBufferPointer(), c->GetBufferSize(), nullptr, &postVs)) && SUCCEEDED(dev->CreatePixelShader(d->GetBufferPointer(), d->GetBufferSize(), nullptr, &postPs)) &&
             SUCCEEDED(dev->CreateInputLayout(el, 8, a->GetBufferPointer(), a->GetBufferSize(), &layout)) && SUCCEEDED(dev->CreateBuffer(&fd, nullptr, &frameCb)) && SUCCEEDED(dev->CreateBuffer(&pd, nullptr, &postCb)) &&
             SUCCEEDED(dev->CreateSamplerState(&sn, &nearest)) && SUCCEEDED(dev->CreateSamplerState(&sl, &linear)) &&
             SUCCEEDED(dev->CreateBlendState(&b0, &blendOver)) && SUCCEEDED(dev->CreateBlendState(&b1, &blendNone)) && SUCCEEDED(dev->CreateBlendState(&b2, &blendAdd)) && SUCCEEDED(dev->CreateBlendState(&b3, &blendScreen)) &&
             SUCCEEDED(dev->CreateRasterizerState(&rd, &raster)) && SUCCEEDED(dev->CreateDepthStencilState(&dd, &depth)) &&
             SUCCEEDED(dev->CreateTexture2D(&td, nullptr, &atlas)) && SUCCEEDED(dev->CreateShaderResourceView(atlas, nullptr, &atlasView));
        if (!ok) err = "Direct3D could not create MeGUI's resources";
    }
    drop(a); drop(b); drop(c); drop(d);
    return ok;
}

} // namespace

bool d3d11_init(void* device, void* context, std::string& err) {
    if (!device || !context) { err = "A Direct3D 11 device and context are required"; return false; }
    dev = (ID3D11Device*)device; ctx = (ID3D11DeviceContext*)context;
    dev->AddRef(); ctx->AddRef();
    if (!start(err)) { dx_shutdown(); return false; }
    g->rd = &DX;
    return true;
}

} // namespace mg
#else
namespace mg {
bool d3d11_init(void*, void*, std::string& err) { err = "Direct3D 11 is only available on Windows"; return false; }
}
#endif
