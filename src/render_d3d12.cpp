// Direct3D 12 backend. Records into the host's command list and draws to the resource it names.
#if defined(_WIN32)
#include "d3d.h"
#include <d3d12.h>

namespace mg {
namespace {

struct Target { ID3D12Resource* tex = nullptr; UINT srv = 0, rtv = 0; D3D12_RESOURCE_STATES state = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE; int w = 0, h = 0; DXGI_FORMAT f = DXGI_FORMAT_UNKNOWN; };
struct Surface12 { ID3D12Resource* tex; D3D12_CPU_DESCRIPTOR_HANDLE rtv; DXGI_FORMAT f; UINT samples; };
struct Texture { ID3D12Resource* tex = nullptr; UINT srv = 0; };
// Every size on screen keeps its own set, because separate windows would otherwise resize one set all the time.
struct Chain { Target blur[3], bloom[BLOOM]; int w = 0, h = 0, used = 0; };

constexpr UINT VIEWS = 16384, TARGETS = 1024;
struct Heap {
    ID3D12DescriptorHeap* heap = nullptr;
    UINT step = 0, next = 0, size = 0;
    std::vector<UINT> unused;
    bool open(ID3D12Device* d, D3D12_DESCRIPTOR_HEAP_TYPE type, UINT n, bool visible) {
        D3D12_DESCRIPTOR_HEAP_DESC h{type, n, visible ? D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE : D3D12_DESCRIPTOR_HEAP_FLAG_NONE, 0};
        step = d->GetDescriptorHandleIncrementSize(type); size = n; next = 0;
        return SUCCEEDED(d->CreateDescriptorHeap(&h, __uuidof(ID3D12DescriptorHeap), (void**)&heap));
    }
    void close() { drop(heap); unused.clear(); next = 0; }
    bool take(UINT& i) {
        if (!unused.empty()) { i = unused.back(); unused.pop_back(); return true; }
        if (next >= size) return false;
        i = next++;
        return true;
    }
    D3D12_CPU_DESCRIPTOR_HANDLE cpu(UINT i) const { auto h = heap->GetCPUDescriptorHandleForHeapStart(); h.ptr += (SIZE_T)i * step; return h; }
    D3D12_GPU_DESCRIPTOR_HANDLE gpu(UINT i) const { auto h = heap->GetGPUDescriptorHandleForHeapStart(); h.ptr += (UINT64)i * step; return h; }
};
// What one frame uses. It is used again when the GPU has passed its fence value.
struct Page { ID3D12Resource* buffer; u8* data; size_t size; };
struct Slot { std::vector<Page> pages; size_t at = 0; std::vector<IUnknown*> dead; std::vector<UINT> views; UINT64 done = 0; };
struct Pso { int kind; DXGI_FORMAT f; UINT samples; ID3D12PipelineState* p; }; // kind: 0 shapes, 1 and up the custom effects, below 0 a Blend
enum Blend { NONE = -1, ADD = -2, SCREEN = -3 };

Compiler compiler;
HMODULE runtime = nullptr;
ID3D12Device* dev = nullptr;
ID3D12CommandQueue* queue = nullptr;
ID3D12Fence* fence = nullptr;
UINT64 fenceValue = 0;
std::vector<Slot> slots;
int current = -1, currentFrame = 0;
Heap views, rtvs;
ID3D12RootSignature *mainRoot = nullptr, *postRoot = nullptr;
ID3DBlob *vs = nullptr, *ps = nullptr, *postVs = nullptr, *postPs = nullptr;
std::vector<ID3DBlob*> custom;
std::vector<Pso> psos;
Target atlas;
std::vector<Texture> textures; // texture ids are positions in here, plus one
std::vector<Chain> chains;
Target *blur = nullptr, *bloom = nullptr;
UINT nothing = 0; // a view of no texture
// Set by mg_d3d12_target for the next render only.
ID3D12GraphicsCommandList* list = nullptr;
ID3D12Resource* hostTarget = nullptr;
DXGI_FORMAT hostFormat = DXGI_FORMAT_UNKNOWN;

void recycle(Slot& s) {
    for (auto& d : s.dead) drop(d);
    s.dead.clear();
    views.unused.insert(views.unused.end(), s.views.begin(), s.views.end());
    s.views.clear();
    for (size_t i = 0; i + 1 < s.pages.size(); i++) drop(s.pages[i].buffer); // the last page is the largest
    if (s.pages.size() > 1) s.pages.erase(s.pages.begin(), s.pages.end() - 1);
    s.at = 0;
}
// The host submits its list before the next frame starts, so a signal sent now comes after the last frame's work.
Slot& slot() {
    if (current >= 0 && currentFrame == g->frame) return slots[(size_t)current];
    if (current >= 0) { slots[(size_t)current].done = ++fenceValue; queue->Signal(fence, fenceValue); }
    currentFrame = g->frame;
    const UINT64 passed = fence->GetCompletedValue();
    for (size_t i = 0; i < slots.size(); i++) if ((int)i != current && slots[i].done <= passed) { current = (int)i; recycle(slots[i]); return slots[i]; }
    slots.emplace_back();
    current = (int)slots.size() - 1;
    return slots.back();
}
template <class T> void later(T*& p) { if (p) slot().dead.push_back(p); p = nullptr; }
void later_view(UINT& v) { if (v) slot().views.push_back(v); v = 0; }

D3D12_HEAP_PROPERTIES heap_of(D3D12_HEAP_TYPE t) { D3D12_HEAP_PROPERTIES h{}; h.Type = t; h.CreationNodeMask = h.VisibleNodeMask = 1; return h; }
ID3D12Resource* buffer(size_t size) {
    const D3D12_HEAP_PROPERTIES h = heap_of(D3D12_HEAP_TYPE_UPLOAD);
    D3D12_RESOURCE_DESC d{};
    d.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER; d.Width = size; d.Height = d.DepthOrArraySize = d.MipLevels = 1; d.SampleDesc.Count = 1; d.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    ID3D12Resource* r = nullptr;
    dev->CreateCommittedResource(&h, D3D12_HEAP_FLAG_NONE, &d, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, __uuidof(ID3D12Resource), (void**)&r);
    return r;
}
ID3D12Resource* texture2d(int w, int h, DXGI_FORMAT f, bool target, D3D12_RESOURCE_STATES state) {
    const D3D12_HEAP_PROPERTIES hp = heap_of(D3D12_HEAP_TYPE_DEFAULT);
    D3D12_RESOURCE_DESC d{};
    d.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D; d.Width = (UINT64)w; d.Height = (UINT)h; d.DepthOrArraySize = d.MipLevels = 1; d.Format = f; d.SampleDesc.Count = 1;
    if (target) d.Flags = D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;
    D3D12_CLEAR_VALUE clear{}; clear.Format = f;
    ID3D12Resource* r = nullptr;
    dev->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &d, state, target ? &clear : nullptr, __uuidof(ID3D12Resource), (void**)&r);
    return r;
}
struct Upload { ID3D12Resource* buffer = nullptr; u8* data = nullptr; size_t offset = 0; };
Upload upload(size_t size) {
    Slot& s = slot();
    s.at = (s.at + 511) & ~size_t(511); // enough for texture rows too
    if (s.pages.empty() || s.at + size > s.pages.back().size) {
        Page p{nullptr, nullptr, std::max(size + size / 2, s.pages.empty() ? size_t(1) << 18 : s.pages.back().size * 2)};
        p.buffer = buffer(p.size);
        const D3D12_RANGE unread{0, 0};
        if (!p.buffer || FAILED(p.buffer->Map(0, &unread, (void**)&p.data))) { drop(p.buffer); return {}; }
        s.pages.push_back(p);
        s.at = 0;
    }
    Upload u{s.pages.back().buffer, s.pages.back().data + s.at, s.at};
    s.at += size;
    return u;
}
void barrier(ID3D12GraphicsCommandList* l, ID3D12Resource* r, D3D12_RESOURCE_STATES from, D3D12_RESOURCE_STATES to, UINT sub = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES) {
    if (from == to) return;
    D3D12_RESOURCE_BARRIER b{};
    b.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    b.Transition.pResource = r; b.Transition.Subresource = sub; b.Transition.StateBefore = from; b.Transition.StateAfter = to;
    l->ResourceBarrier(1, &b);
}
void to(Target& t, D3D12_RESOURCE_STATES s) { barrier(list, t.tex, t.state, s); t.state = s; }

void free_target(Target& t) { later(t.tex); later_view(t.srv); if (t.rtv) rtvs.unused.push_back(t.rtv); t = Target(); }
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
    t.tex = texture2d(w, h, f, true, t.state);
    if (!t.tex || !views.take(t.srv) || !rtvs.take(t.rtv)) { free_target(t); return false; }
    dev->CreateShaderResourceView(t.tex, nullptr, views.cpu(t.srv));
    dev->CreateRenderTargetView(t.tex, nullptr, rtvs.cpu(t.rtv));
    t.w = w; t.h = h; t.f = f;
    return true;
}
Surface12 surface(const Target& t) { return {t.tex, rtvs.cpu(t.rtv), t.f, 1}; }

ID3D12PipelineState* pipeline(int kind, DXGI_FORMAT f, UINT samples) {
    for (auto& p : psos) if (p.kind == kind && p.f == f && p.samples == samples) return p.p;
    auto at = [](const char* name, DXGI_FORMAT q, size_t offset) { return D3D12_INPUT_ELEMENT_DESC{name, 0, q, 0, (UINT)offset, D3D12_INPUT_CLASSIFICATION_PER_INSTANCE_DATA, 1}; };
    const DXGI_FORMAT f4 = DXGI_FORMAT_R32G32B32A32_FLOAT, c4 = DXGI_FORMAT_R8G8B8A8_UNORM;
    const D3D12_INPUT_ELEMENT_DESC el[] = {
        at("A", f4, offsetof(Inst, rect)), at("B", f4, offsetof(Inst, uv)), at("C", f4, offsetof(Inst, clip)), at("D", c4, offsetof(Inst, c0)), at("E", c4, offsetof(Inst, c1)),
        at("F", c4, offsetof(Inst, c2)), at("G", DXGI_FORMAT_R32_UINT, offsetof(Inst, corners)), at("H", f4, offsetof(Inst, radius)), at("K", f4, offsetof(Inst, mask)), at("L", DXGI_FORMAT_R32_UINT, offsetof(Inst, how))};
    const bool shapes = kind >= 0;
    ID3DBlob *v = shapes ? vs : postVs, *x = kind > 0 ? custom[(size_t)kind - 1] : shapes ? ps : postPs;
    D3D12_GRAPHICS_PIPELINE_STATE_DESC d{};
    d.pRootSignature = shapes ? mainRoot : postRoot;
    d.VS = {v->GetBufferPointer(), v->GetBufferSize()};
    d.PS = {x->GetBufferPointer(), x->GetBufferSize()};
    if (shapes) d.InputLayout = {el, 10};
    auto& t = d.BlendState.RenderTarget[0];
    t.BlendEnable = kind != NONE;
    t.SrcBlend = D3D12_BLEND_ONE; t.BlendOp = t.BlendOpAlpha = D3D12_BLEND_OP_ADD; t.LogicOp = D3D12_LOGIC_OP_NOOP; t.RenderTargetWriteMask = 15;
    t.DestBlend = shapes ? D3D12_BLEND_INV_SRC_ALPHA : kind == ADD ? D3D12_BLEND_ONE : kind == SCREEN ? D3D12_BLEND_INV_SRC_COLOR : D3D12_BLEND_ZERO;
    t.SrcBlendAlpha = kind == SCREEN ? D3D12_BLEND_ZERO : D3D12_BLEND_ONE;
    t.DestBlendAlpha = shapes ? D3D12_BLEND_INV_SRC_ALPHA : kind == NONE ? D3D12_BLEND_ZERO : D3D12_BLEND_ONE;
    d.SampleMask = ~0u;
    d.RasterizerState.FillMode = D3D12_FILL_MODE_SOLID; d.RasterizerState.CullMode = D3D12_CULL_MODE_NONE; d.RasterizerState.DepthClipEnable = TRUE; d.RasterizerState.MultisampleEnable = samples > 1;
    d.DepthStencilState.DepthFunc = D3D12_COMPARISON_FUNC_ALWAYS;
    d.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
    d.NumRenderTargets = 1; d.RTVFormats[0] = f; d.SampleDesc.Count = samples;
    ID3D12PipelineState* p = nullptr;
    if (FAILED(dev->CreateGraphicsPipelineState(&d, __uuidof(ID3D12PipelineState), (void**)&p))) return nullptr;
    psos.push_back({kind, f, samples, p});
    return p;
}

void viewport(int w, int h) {
    const D3D12_VIEWPORT v{0, 0, (float)w, (float)h, 0, 1};
    const D3D12_RECT r{0, 0, w, h};
    list->RSSetViewports(1, &v);
    list->RSSetScissorRects(1, &r);
}
void post(Target& src, Target* lit, const Surface12& dst, Blend blend, int w, int h, float mode, float dx, float dy, float gain) {
    ID3D12PipelineState* p = pipeline(blend, dst.f, dst.samples);
    if (!p) return;
    to(src, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
    if (lit) to(*lit, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
    list->OMSetRenderTargets(1, &dst.rtv, FALSE, nullptr);
    viewport(w, h);
    list->SetPipelineState(p);
    const PostData data{{1.f / src.w, 1.f / src.h}, {dx, dy}, mode, gain, {0, 0}};
    list->SetGraphicsRoot32BitConstants(0, sizeof data / 4, &data, 0);
    list->SetGraphicsRootDescriptorTable(1, views.gpu(src.srv));
    list->SetGraphicsRootDescriptorTable(2, views.gpu(lit ? lit->srv : nothing));
    list->DrawInstanced(3, 1, 0, 0);
}
void post(Target& src, Target* lit, Target& dst, Blend blend, float mode, float dx, float dy, float gain) {
    to(dst, D3D12_RESOURCE_STATE_RENDER_TARGET);
    post(src, lit, surface(dst), blend, dst.w, dst.h, mode, dx, dy, gain);
}
void begin_post() { list->SetGraphicsRootSignature(postRoot); list->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST); }
void begin_main(const D3D12_VERTEX_BUFFER_VIEW& vb, int w, int h, float time, float emit) {
    const FrameData data{{(float)w, (float)h}, time, emit};
    list->SetGraphicsRootSignature(mainRoot);
    list->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
    list->IASetVertexBuffers(0, 1, &vb);
    list->SetGraphicsRoot32BitConstants(0, sizeof data / 4, &data, 0);
    list->SetGraphicsRootDescriptorTable(1, views.gpu(atlas.srv));
}
void do_blur(const Surface12& target, int w, int h) {
    int qw = std::max(1, w / 4), qh = std::max(1, h / 4);
    const D3D12_RESOURCE_DESC td = target.tex->GetDesc();
    if (ensure(blur[0], std::max(1, (int)td.Width), std::max(1, (int)td.Height), target.f) && ensure(blur[1], qw, qh, DXGI_FORMAT_R8G8B8A8_UNORM) && ensure(blur[2], qw, qh, DXGI_FORMAT_R8G8B8A8_UNORM)) {
        const bool ms = target.samples > 1;
        const D3D12_RESOURCE_STATES from = ms ? D3D12_RESOURCE_STATE_RESOLVE_SOURCE : D3D12_RESOURCE_STATE_COPY_SOURCE;
        barrier(list, target.tex, D3D12_RESOURCE_STATE_RENDER_TARGET, from, 0);
        to(blur[0], ms ? D3D12_RESOURCE_STATE_RESOLVE_DEST : D3D12_RESOURCE_STATE_COPY_DEST);
        if (ms) list->ResolveSubresource(blur[0].tex, 0, target.tex, 0, target.f);
        else {
            D3D12_TEXTURE_COPY_LOCATION a{}, b{};
            a.pResource = blur[0].tex; b.pResource = target.tex;
            a.Type = b.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
            list->CopyTextureRegion(&a, 0, 0, 0, &b, nullptr);
        }
        barrier(list, target.tex, from, D3D12_RESOURCE_STATE_RENDER_TARGET, 0);
        begin_post();
        post(blur[0], nullptr, blur[1], NONE, 0, 0, 0, 1);
        post(blur[1], nullptr, blur[2], NONE, 1, 1, 0, 1);
        post(blur[2], nullptr, blur[1], NONE, 1, 0, 1, 1);
        post(blur[1], nullptr, blur[2], NONE, 1, 1.7f, 0, 1);
        post(blur[2], nullptr, blur[1], NONE, 1, 0, 1.7f, 1);
        to(blur[1], D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
    }
    list->OMSetRenderTargets(1, &target.rtv, FALSE, nullptr);
    viewport(w, h);
}
void draw_all(const DrawList& dl, const D3D12_VERTEX_BUFFER_VIEW& vb, const Surface12& target, int w, int h, float time, float emit) {
    begin_main(vb, w, h, time, emit);
    UINT behind = emit <= 0 && blur[1].tex && blur[1].state == D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE ? blur[1].srv : nothing, sharp = behind != nothing ? blur[0].srv : nothing;
    ID3D12PipelineState* last = nullptr;
    for (size_t i = 0; i < dl.cmds.size(); i++) {
        const Cmd& c = dl.cmds[i];
        int end = i + 1 < dl.cmds.size() ? dl.cmds[i + 1].start : (int)dl.v.size();
        if (end <= c.start) continue;
        if (c.blur && emit <= 0) { do_blur(target, w, h); begin_main(vb, w, h, time, emit); behind = blur[1].tex ? blur[1].srv : nothing; sharp = blur[1].tex ? blur[0].srv : nothing; last = nullptr; }
        ID3D12PipelineState* p = pipeline(c.fx > 0 && (size_t)c.fx <= custom.size() && custom[(size_t)c.fx - 1] ? c.fx : 0, target.f, target.samples);
        if (!p) continue;
        if (p != last) list->SetPipelineState(last = p);
        list->SetGraphicsRootDescriptorTable(2, views.gpu(c.tex && c.tex <= textures.size() ? textures[c.tex - 1].srv : nothing));
        list->SetGraphicsRootDescriptorTable(3, views.gpu(behind));
        list->SetGraphicsRootDescriptorTable(4, views.gpu(sharp));
        list->DrawInstanced(4, (UINT)(end - c.start), 0, (UINT)c.start);
    }
}
void do_bloom(const DrawList& dl, const D3D12_VERTEX_BUFFER_VIEW& vb, const Surface12& target, int w, int h, float time, float strength, float radius) {
    int n = 0, bw = std::max(1, w / 2), bh = std::max(1, h / 2);
    for (; n < BLOOM && std::min(bw, bh) >= 4; n++, bw /= 2, bh /= 2) if (!ensure(bloom[n], bw, bh, DXGI_FORMAT_R16G16B16A16_FLOAT)) return;
    if (n < 2) return;
    const float zero[4] = {};
    const Surface12 first = surface(bloom[0]);
    to(bloom[0], D3D12_RESOURCE_STATE_RENDER_TARGET);
    list->OMSetRenderTargets(1, &first.rtv, FALSE, nullptr);
    list->ClearRenderTargetView(first.rtv, zero, 0, nullptr);
    viewport(bloom[0].w, bloom[0].h);
    draw_all(dl, vb, first, w, h, time, 1);
    begin_post();
    for (int i = 1; i < n; i++) post(bloom[i - 1], nullptr, bloom[i], NONE, 2, 0, 0, 1);
    for (int i = n - 1; i > 1; i--) post(bloom[i], nullptr, bloom[i - 1], ADD, 3, 0, 0, radius);
    post(bloom[1], &bloom[0], target, SCREEN, w, h, 4, 0, 0, strength);
}
void copy_rows(ID3D12GraphicsCommandList* l, ID3D12Resource* dst, const Upload& u, DXGI_FORMAT f, int w, int y, int rows, UINT pitch) {
    D3D12_TEXTURE_COPY_LOCATION a{}, b{};
    a.pResource = dst; a.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
    b.pResource = u.buffer; b.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
    b.PlacedFootprint = {u.offset, {f, (UINT)w, (UINT)rows, 1, pitch}};
    l->CopyTextureRegion(&a, 0, (UINT)y, 0, &b, nullptr);
}

void render_to(const DrawList& dl, int w, int h, float time) {
    if (w <= 0 || h <= 0 || dl.v.empty() || !list || !hostTarget) return;
    const D3D12_RESOURCE_DESC td = hostTarget->GetDesc();
    const Surface12 target{hostTarget, rtvs.cpu(0), hostFormat != DXGI_FORMAT_UNKNOWN ? hostFormat : td.Format, std::max(1u, td.SampleDesc.Count)};
    D3D12_RENDER_TARGET_VIEW_DESC rd{};
    rd.Format = target.f; rd.ViewDimension = target.samples > 1 ? D3D12_RTV_DIMENSION_TEXTURE2DMS : D3D12_RTV_DIMENSION_TEXTURE2D;
    dev->CreateRenderTargetView(hostTarget, &rd, target.rtv);
    use_chain(w, h);
    const size_t bytes = dl.v.size() * sizeof(Inst);
    const Upload u = upload(bytes);
    if (!u.buffer) return;
    memcpy(u.data, dl.v.data(), bytes);
    const D3D12_VERTEX_BUFFER_VIEW vb{u.buffer->GetGPUVirtualAddress() + u.offset, (UINT)bytes, (UINT)sizeof(Inst)};
    Atlas& a = g->atlas;
    if (a.dirty1 > a.dirty0) {
        const size_t rows = (size_t)(a.dirty1 - a.dirty0);
        const Upload q = upload(rows * Atlas::SIZE);
        if (q.buffer) {
            memcpy(q.data, a.px.data() + (size_t)a.dirty0 * Atlas::SIZE, rows * Atlas::SIZE);
            to(atlas, D3D12_RESOURCE_STATE_COPY_DEST);
            copy_rows(list, atlas.tex, q, DXGI_FORMAT_R8_UNORM, Atlas::SIZE, a.dirty0, (int)rows, Atlas::SIZE);
            to(atlas, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
            a.dirty0 = Atlas::SIZE; a.dirty1 = 0;
        }
    }
    list->SetDescriptorHeaps(1, &views.heap);
    list->OMSetRenderTargets(1, &target.rtv, FALSE, nullptr);
    viewport(w, h);
    draw_all(dl, vb, target, w, h, time, 0);
    if (g->bloom > 0 && glows(dl)) do_bloom(dl, vb, target, w, h, time, g->bloom, lerpf(.35f, 1.1f, g->bloomRadius));
}
void dx_render(const DrawList& dl, int w, int h, float time) {
    render_to(dl, w, h, time);
    list = nullptr; hostTarget = nullptr;
}

void dx_shutdown() {
    if (fence && queue && SUCCEEDED(queue->Signal(fence, ++fenceValue)) && fence->GetCompletedValue() < fenceValue) fence->SetEventOnCompletion(fenceValue, nullptr); // waits
    auto free_now = [](Target& t) { drop(t.tex); };
    for (auto& c : chains) { for (auto& t : c.blur) free_now(t); for (auto& t : c.bloom) free_now(t); }
    chains.clear();
    blur = bloom = nullptr;
    for (auto& s : slots) { for (auto& d : s.dead) drop(d); for (auto& p : s.pages) drop(p.buffer); }
    slots.clear();
    current = -1;
    for (auto& t : textures) drop(t.tex);
    for (auto& c : custom) drop(c);
    for (auto& p : psos) drop(p.p);
    textures.clear(); custom.clear(); psos.clear();
    drop(atlas.tex); atlas = Target();
    views.close(); rtvs.close();
    drop(mainRoot); drop(postRoot); drop(vs); drop(ps); drop(postVs); drop(postPs); drop(fence); drop(queue); drop(dev);
    fenceValue = 0; nothing = 0;
    list = nullptr; hostTarget = nullptr;
    compiler.close();
    if (runtime) FreeLibrary(runtime);
    runtime = nullptr;
}
bool dx_read(std::vector<u8>&, int, int) { return false; } // the host owns the target

unsigned add_texture(const Texture& t) {
    for (size_t i = 0; i < textures.size(); i++) if (!textures[i].tex) { textures[i] = t; return (unsigned)i + 1; }
    textures.push_back(t);
    return (unsigned)textures.size();
}
unsigned dx_texture(const u8* px, int w, int h) {
    if (w > D3D12_REQ_TEXTURE2D_U_OR_V_DIMENSION || h > D3D12_REQ_TEXTURE2D_U_OR_V_DIMENSION) return 0;
    Texture t;
    if (!views.take(t.srv)) return 0;
    const UINT row = (UINT)w * 4, pitch = (row + 255) & ~255u;
    Upload u;
    ID3D12CommandAllocator* alloc = nullptr;
    ID3D12GraphicsCommandList* l = nullptr;
    t.tex = texture2d(w, h, DXGI_FORMAT_R8G8B8A8_UNORM, false, D3D12_RESOURCE_STATE_COPY_DEST);
    u.buffer = buffer((size_t)pitch * (size_t)h);
    bool ok = t.tex && u.buffer && SUCCEEDED(u.buffer->Map(0, nullptr, (void**)&u.data)) && SUCCEEDED(dev->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, __uuidof(ID3D12CommandAllocator), (void**)&alloc)) &&
              SUCCEEDED(dev->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, alloc, nullptr, __uuidof(ID3D12GraphicsCommandList), (void**)&l));
    if (ok) {
        for (int y = 0; y < h; y++) memcpy(u.data + (size_t)y * pitch, px + (size_t)y * row, row);
        u.buffer->Unmap(0, nullptr);
        copy_rows(l, t.tex, u, DXGI_FORMAT_R8G8B8A8_UNORM, w, 0, h, pitch);
        barrier(l, t.tex, D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
        ok = SUCCEEDED(l->Close());
    }
    if (ok) {
        ID3D12CommandList* run[] = {l};
        queue->ExecuteCommandLists(1, run);
        dev->CreateShaderResourceView(t.tex, nullptr, views.cpu(t.srv));
    }
    later(l); later(alloc); later(u.buffer); // the GPU may still be reading
    if (!ok) { later(t.tex); later_view(t.srv); return 0; }
    return add_texture(t);
}
void dx_texture_free(unsigned id) { if (id && id <= textures.size()) { later(textures[id - 1].tex); later_view(textures[id - 1].srv); } }
unsigned dx_wrap(void* native) {
    Texture t;
    t.tex = (ID3D12Resource*)native;
    for (size_t i = 0; i < textures.size(); i++) if (textures[i].tex == t.tex) return (unsigned)i + 1;
    const D3D12_RESOURCE_DESC d = t.tex->GetDesc();
    if (d.Dimension != D3D12_RESOURCE_DIMENSION_TEXTURE2D || d.SampleDesc.Count > 1 || !views.take(t.srv)) return 0;
    D3D12_SHADER_RESOURCE_VIEW_DESC v{};
    v.Format = d.Format == DXGI_FORMAT_R8G8B8A8_TYPELESS ? DXGI_FORMAT_R8G8B8A8_UNORM : d.Format == DXGI_FORMAT_B8G8R8A8_TYPELESS ? DXGI_FORMAT_B8G8R8A8_UNORM : d.Format == DXGI_FORMAT_R16G16B16A16_TYPELESS ? DXGI_FORMAT_R16G16B16A16_FLOAT : d.Format;
    v.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D; v.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING; v.Texture2D.MipLevels = (UINT)-1;
    dev->CreateShaderResourceView(t.tex, &v, views.cpu(t.srv));
    t.tex->AddRef();
    return add_texture(t);
}
bool dx_effect(int index, const char* code, std::string& err) {
    ID3DBlob* b = compiler.build(main_source(code), "ps", "ps_5_0", err);
    if (!b) return false;
    if (custom.size() <= (size_t)index) custom.resize((size_t)index + 1);
    drop(custom[(size_t)index]);
    custom[(size_t)index] = b;
    for (size_t i = psos.size(); i-- > 0;) if (psos[i].kind == index + 1) { later(psos[i].p); psos.erase(psos.begin() + (long)i); }
    return true;
}
const Renderer DX = {dx_render, dx_shutdown, dx_read, dx_texture, dx_texture_free, dx_wrap, dx_effect};

// Constants, then one table for each texture.
ID3D12RootSignature* root(PFN_D3D12_SERIALIZE_ROOT_SIGNATURE serialize, bool post) {
    D3D12_DESCRIPTOR_RANGE range[4]{};
    D3D12_ROOT_PARAMETER p[5]{};
    p[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS; p[0].Constants.Num32BitValues = post ? sizeof(PostData) / 4 : sizeof(FrameData) / 4;
    for (UINT i = 0; i < 4; i++) {
        range[i].RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV; range[i].NumDescriptors = 1; range[i].BaseShaderRegister = i;
        p[i + 1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE; p[i + 1].DescriptorTable = {1, &range[i]}; p[i + 1].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
    }
    D3D12_STATIC_SAMPLER_DESC s[2]{};
    for (UINT i = 0; i < 2; i++) {
        s[i].Filter = i == 0 && !post ? D3D12_FILTER_MIN_MAG_MIP_POINT : D3D12_FILTER_MIN_MAG_MIP_LINEAR;
        s[i].AddressU = s[i].AddressV = s[i].AddressW = D3D12_TEXTURE_ADDRESS_MODE_CLAMP; s[i].ComparisonFunc = D3D12_COMPARISON_FUNC_NEVER; s[i].MaxLOD = D3D12_FLOAT32_MAX;
        s[i].ShaderRegister = i; s[i].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
    }
    const D3D12_ROOT_SIGNATURE_DESC d{post ? 3u : 5u, p, post ? 1u : 2u, s, D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT};
    ID3DBlob *b = nullptr, *log = nullptr;
    ID3D12RootSignature* r = nullptr;
    if (SUCCEEDED(serialize(&d, D3D_ROOT_SIGNATURE_VERSION_1, &b, &log))) dev->CreateRootSignature(0, b->GetBufferPointer(), b->GetBufferSize(), __uuidof(ID3D12RootSignature), (void**)&r);
    drop(b); drop(log);
    return r;
}
bool start(std::string& err) {
    if (!compiler.open(err)) return false;
    runtime = LoadLibraryA("d3d12.dll");
    auto serialize = runtime ? (PFN_D3D12_SERIALIZE_ROOT_SIGNATURE)(void*)GetProcAddress(runtime, "D3D12SerializeRootSignature") : nullptr;
    if (!serialize) { err = "d3d12.dll was not found"; return false; }
    const std::string src = main_source(MG_SHADER_NO_EFFECT), psrc = post_source();
    if (!(vs = compiler.build(src, "vs", "vs_5_0", err)) || !(ps = compiler.build(src, "ps", "ps_5_0", err)) || !(postVs = compiler.build(psrc, "vs", "vs_5_0", err)) || !(postPs = compiler.build(psrc, "ps", "ps_5_0", err))) return false;
    UINT host = 0;
    mainRoot = root(serialize, false); postRoot = root(serialize, true);
    bool ok = mainRoot && postRoot && SUCCEEDED(dev->CreateFence(0, D3D12_FENCE_FLAG_NONE, __uuidof(ID3D12Fence), (void**)&fence)) &&
              views.open(dev, D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, VIEWS, true) && rtvs.open(dev, D3D12_DESCRIPTOR_HEAP_TYPE_RTV, TARGETS, false) && views.take(nothing) && rtvs.take(host) && views.take(atlas.srv);
    if (ok) ok = (atlas.tex = texture2d(Atlas::SIZE, Atlas::SIZE, DXGI_FORMAT_R8_UNORM, false, atlas.state)) != nullptr;
    if (!ok) { err = "Direct3D could not create MeGUI's resources"; return false; }
    D3D12_SHADER_RESOURCE_VIEW_DESC v{};
    v.Format = DXGI_FORMAT_R8G8B8A8_UNORM; v.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D; v.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING; v.Texture2D.MipLevels = 1;
    dev->CreateShaderResourceView(nullptr, &v, views.cpu(nothing));
    dev->CreateShaderResourceView(atlas.tex, nullptr, views.cpu(atlas.srv));
    return true;
}

} // namespace

bool d3d12_init(void* device, void* commandQueue, std::string& err) {
    if (!device || !commandQueue) { err = "A Direct3D 12 device and command queue are required"; return false; }
    dev = (ID3D12Device*)device; queue = (ID3D12CommandQueue*)commandQueue;
    dev->AddRef(); queue->AddRef();
    if (!start(err)) { dx_shutdown(); return false; }
    g->rd = &DX;
    return true;
}
void d3d12_target(void* commandList, void* resource, int format) {
    if (!dev) return;
    list = (ID3D12GraphicsCommandList*)commandList; hostTarget = (ID3D12Resource*)resource; hostFormat = (DXGI_FORMAT)format;
}

} // namespace mg
#else
#include "internal.h"
namespace mg {
bool d3d12_init(void*, void*, std::string& err) { err = "Direct3D 12 is only available on Windows"; return false; }
void d3d12_target(void*, void*, int) {}
}
#endif
