// MeGUI inside a plain Win32 and Direct3D 12 program, without GLFW.
// Drag the window over the edge: outside_begin and outside_end give it a desktop window of its own.
//   megui_direct3d12                    run it
//   megui_direct3d12 --shot out.bmp     render one frame without a window, on any computer, and report every debug layer message
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>
#include <d3d12.h>
#include <dxgi1_4.h>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>
#include <megui.hpp>
namespace ui = megui;

#define IID(p) __uuidof(**(p)), (void**)(p)
template <class T> static void drop(T*& p) { if (p) p->Release(); p = nullptr; }

constexpr int FRAMES = 2; // the GPU works on one while the program records the other
static ID3D12Device* device;
static ID3D12CommandQueue* queue;
static ID3D12GraphicsCommandList* list;
static ID3D12CommandAllocator* allocators[FRAMES];
static ID3D12Fence* fence;
static UINT64 passed[FRAMES], value;
static IDXGIFactory4* factory;
static ID3D12DescriptorHeap* views; // one render target view, written again for each clear
static int width = 960, height = 620;
static HWND app;

static void wait_for(UINT64 v) { if (fence->GetCompletedValue() < v) fence->SetEventOnCompletion(v, nullptr); }
static void wait_idle() { queue->Signal(fence, ++value); wait_for(value); }
static void transition(ID3D12Resource* r, D3D12_RESOURCE_STATES from, D3D12_RESOURCE_STATES to) {
    D3D12_RESOURCE_BARRIER b{};
    b.Transition = {r, D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES, from, to};
    list->ResourceBarrier(1, &b);
}
// Clears it and tells MeGUI to draw there next.
static void draw_to(ID3D12Resource* target) {
    const float black[4] = {0, 0, 0, 1};
    const D3D12_CPU_DESCRIPTOR_HANDLE v = views->GetCPUDescriptorHandleForHeapStart();
    device->CreateRenderTargetView(target, nullptr, v);
    list->ClearRenderTargetView(v, black, 0, nullptr);
    mg_d3d12_target(list, target, 0);
}

struct Window {
    unsigned id = 0;
    HWND window = nullptr;
    IDXGISwapChain3* chain = nullptr;
    ID3D12Resource* back[FRAMES] = {};
    int w = 0, h = 0;

    bool open(HWND o, int nw, int nh) {
        window = o; w = nw; h = nh;
        DXGI_SWAP_CHAIN_DESC1 d{};
        d.Width = (UINT)w; d.Height = (UINT)h; d.Format = DXGI_FORMAT_R8G8B8A8_UNORM; d.SampleDesc.Count = 1; d.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT; d.BufferCount = FRAMES; d.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
        IDXGISwapChain1* c = nullptr;
        if (!o || FAILED(factory->CreateSwapChainForHwnd(queue, o, &d, nullptr, nullptr, &c))) return false;
        c->QueryInterface(IID(&chain));
        c->Release();
        factory->MakeWindowAssociation(o, DXGI_MWA_NO_ALT_ENTER);
        return chain && buffers();
    }
    bool buffers() { for (UINT i = 0; i < FRAMES; i++) if (FAILED(chain->GetBuffer(i, IID(&back[i])))) return false; return true; }
    // The GPU must be idle for these two.
    bool resize(int nw, int nh) { w = nw; h = nh; for (auto& b : back) drop(b); return SUCCEEDED(chain->ResizeBuffers(0, (UINT)w, (UINT)h, DXGI_FORMAT_UNKNOWN, 0)) && buffers(); }
    void close() { for (auto& b : back) drop(b); drop(chain); }
    ID3D12Resource* next() const { return back[chain->GetCurrentBackBufferIndex()]; }
};
static Window main_window;
static std::vector<Window> outside; // everything that left the app: panels, menus and tooltips

static int mods() { return (GetKeyState(VK_SHIFT) < 0 ? 1 : 0) | (GetKeyState(VK_CONTROL) < 0 ? 2 : 0) | (GetKeyState(VK_MENU) < 0 ? 4 : 0); }
// MeGUI uses GLFW key codes. Letters and digits are the same in both.
static int key_code(WPARAM k) {
    switch (k) {
    case VK_ESCAPE: return 256; case VK_RETURN: return 257; case VK_TAB: return 258; case VK_BACK: return 259; case VK_INSERT: return 260; case VK_DELETE: return 261;
    case VK_RIGHT: return 262; case VK_LEFT: return 263; case VK_DOWN: return 264; case VK_UP: return 265; case VK_PRIOR: return 266; case VK_NEXT: return 267; case VK_HOME: return 268; case VK_END: return 269;
    default: return k >= VK_F1 && k <= VK_F12 ? 290 + (int)(k - VK_F1) : (int)k;
    }
}
static LRESULT CALLBACK on_message(HWND w, UINT m, WPARAM a, LPARAM b) {
    switch (m) {
    case WM_MOUSEACTIVATE: if (w != app) return MA_NOACTIVATE; break; // the app window keeps the keyboard
    case WM_CLOSE: for (auto& o : outside) if (o.window == w) { mg_outside_close(o.id); return 0; } break;
    case WM_LBUTTONDOWN: SetCapture(w); mg_input_button(0, 1); return 0;
    case WM_LBUTTONUP: ReleaseCapture(); mg_input_button(0, 0); return 0;
    case WM_RBUTTONDOWN: mg_input_button(1, 1); return 0;
    case WM_RBUTTONUP: mg_input_button(1, 0); return 0;
    case WM_MOUSEWHEEL: mg_input_scroll(0, GET_WHEEL_DELTA_WPARAM(a) / 120.f); return 0;
    case WM_KEYDOWN: mg_input_key(key_code(a), 1, mods()); return 0;
    case WM_KEYUP: mg_input_key(key_code(a), 0, mods()); return 0;
    case WM_CHAR: mg_input_char((unsigned)a); return 0;
    case WM_SIZE:
        if (w == app && main_window.chain && a != SIZE_MINIMIZED) {
            width = LOWORD(b); height = HIWORD(b);
            wait_idle();
            main_window.resize(width, height);
        }
        return 0;
    case WM_DESTROY: if (w == app) PostQuitMessage(0); return 0;
    }
    return DefWindowProcA(w, m, a, b);
}

// Before a frame: where the app and the monitors are, and which window the mouse is in.
static void outside_begin() {
    std::vector<float> monitors;
    EnumDisplayMonitors(nullptr, nullptr, [](HMONITOR m, HDC, LPRECT, LPARAM p) -> BOOL {
        MONITORINFO i{}; i.cbSize = sizeof i;
        GetMonitorInfoA(m, &i);
        const RECT& r = i.rcWork;
        for (LONG v : {r.left, r.top, r.right - r.left, r.bottom - r.top}) ((std::vector<float>*)p)->push_back((float)v);
        return TRUE;
    }, (LPARAM)&monitors);
    POINT origin{0, 0}, mouse;
    ClientToScreen(app, &origin);
    mg_outside_frame((float)origin.x, (float)origin.y, monitors.data(), (int)monitors.size() / 4);
    if (!GetCursorPos(&mouse)) return;
    HWND under = WindowFromPoint(mouse);
    unsigned id = 0;
    for (auto& o : outside) if (o.window == under) id = o.id;
    mg_outside_mouse(id);
    if (id || under == app || GetCapture()) mg_input_mouse((float)(mouse.x - origin.x), (float)(mouse.y - origin.y));
    else mg_input_mouse(-1e6f, -1e6f);
}
// After a frame: one window for each entry, with its picture in the same command list.
static void outside_end() {
    std::vector<Window> now;
    bool idle = false;
    auto settle = [&] { if (!idle) wait_idle(); idle = true; };
    for (int i = 0; i < mg_outside_count(); i++) {
        mg_outside e;
        mg_outside_get(i, &e);
        const int x = (int)std::floor(e.x + .5f), y = (int)std::floor(e.y + .5f), w = e.pixel_width, h = e.pixel_height;
        Window o;
        for (auto& q : outside) if (q.id == e.id) { o = q; q.id = 0; }
        if (!o.window) {
            HWND v = CreateWindowExA(WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE | (e.kind != MG_OUTSIDE_WINDOW ? WS_EX_TOPMOST : 0), "megui", e.title, WS_POPUP, x, y, w, h, app, nullptr, GetModuleHandle(nullptr), nullptr);
            if (!o.open(v, w, h)) { o.close(); if (v) DestroyWindow(v); continue; }
        } else if (o.w != w || o.h != h) {
            settle();
            if (!o.resize(w, h)) { o.close(); DestroyWindow(o.window); continue; }
        }
        o.id = e.id;
        transition(o.next(), D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET);
        draw_to(o.next());
        mg_outside_render(i);
        transition(o.next(), D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PRESENT);
        SetWindowPos(o.window, nullptr, x, y, w, h, SWP_NOZORDER | SWP_NOACTIVATE);
        now.push_back(o);
    }
    for (auto& q : outside) if (q.id) { settle(); q.close(); DestroyWindow(q.window); }
    outside.swap(now);
}

static void frame() {
    static bool vsync = true, hdr = false;
    static float scale = .8f, tint[4] = {.4f, .6f, 1, 1};
    static int quality = 2;
    ui::bloom(.7f);
    ui::background("waves");
    ui::window("Direct3D 12", 560, 400, [] {
        ui::header([] { ui::title("Direct3D 12", "The same UI on another renderer"); });
        ui::content([] {
            ui::columns(2, [] {
                ui::card("Display", "monitor", vsync, [] {
                    ui::slider("Render scale", scale, .5f, 1);
                    ui::toggle("High dynamic range", hdr);
                    ui::combo("Quality", quality, {"Low", "Medium", "High"});
                });
                ui::next_column();
                ui::card("Look", "palette", [] {
                    ui::color("Tint", tint);
                    ui::progress("Shader cache", .72f);
                    if (ui::button("Celebrate", ui::Button::Accent, "star")) ui::burst("confetti");
                    ui::effect("shine");
                });
            });
        });
    });
}

// A texture to draw to without a window, and a buffer to read it back.
static ID3D12Resource *picture, *readback;
static bool open_picture() {
    D3D12_HEAP_PROPERTIES gpu{}, cpu{};
    gpu.Type = D3D12_HEAP_TYPE_DEFAULT; cpu.Type = D3D12_HEAP_TYPE_READBACK;
    D3D12_RESOURCE_DESC d{};
    d.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D; d.Width = (UINT64)width; d.Height = (UINT)height; d.DepthOrArraySize = d.MipLevels = 1; d.Format = DXGI_FORMAT_B8G8R8A8_UNORM; d.SampleDesc.Count = 1; d.Flags = D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;
    const D3D12_CLEAR_VALUE black{d.Format, {{0, 0, 0, 1}}};
    if (FAILED(device->CreateCommittedResource(&gpu, D3D12_HEAP_FLAG_NONE, &d, D3D12_RESOURCE_STATE_RENDER_TARGET, &black, IID(&picture)))) return false;
    D3D12_RESOURCE_DESC b{};
    b.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER; b.Width = (UINT64)width * 4 * (UINT64)height; b.Height = b.DepthOrArraySize = b.MipLevels = 1; b.SampleDesc.Count = 1; b.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    return SUCCEEDED(device->CreateCommittedResource(&cpu, D3D12_HEAP_FLAG_NONE, &b, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID(&readback)));
}
static void copy_picture() {
    D3D12_TEXTURE_COPY_LOCATION to{}, from{};
    to.pResource = readback; to.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
    to.PlacedFootprint.Footprint = {DXGI_FORMAT_B8G8R8A8_UNORM, (UINT)width, (UINT)height, 1, (UINT)width * 4}; // the width is a multiple of 64, so rows need no padding
    from.pResource = picture; from.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
    transition(picture, D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_COPY_SOURCE);
    list->CopyTextureRegion(&to, 0, 0, 0, &from, nullptr);
    transition(picture, D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_RENDER_TARGET);
}
static bool save_picture(const char* path) {
    const DWORD size = (DWORD)(width * height * 4);
    void* data = nullptr;
    FILE* f = nullptr;
    if (FAILED(readback->Map(0, nullptr, &data)) || fopen_s(&f, path, "wb") || !f) return false;
    const BITMAPFILEHEADER h{0x4D42, 54 + size, 0, 0, 54};
    const BITMAPINFOHEADER i{40, width, -height, 1, 32, BI_RGB, 0, 0, 0, 0, 0};
    fwrite(&h, 14, 1, f); fwrite(&i, 40, 1, f); fwrite(data, size, 1, f);
    fclose(f);
    readback->Unmap(0, nullptr);
    return true;
}
static int debug_messages() {
    ID3D12InfoQueue* info = nullptr;
    if (FAILED(device->QueryInterface(IID(&info)))) return 0; // the debug layer is not installed
    const UINT64 n = info->GetNumStoredMessages();
    for (UINT64 i = 0; i < n; i++) {
        SIZE_T size = 0;
        info->GetMessage(i, nullptr, &size);
        std::vector<char> room(size);
        auto* m = (D3D12_MESSAGE*)room.data();
        if (SUCCEEDED(info->GetMessage(i, m, &size))) std::fprintf(stderr, "%s\n", m->pDescription);
    }
    info->Release();
    return (int)n;
}

static bool open_device(bool shot) {
    if (shot) {
        ID3D12Debug* debug = nullptr;
        if (SUCCEEDED(D3D12GetDebugInterface(IID(&debug)))) debug->EnableDebugLayer();
        drop(debug);
    }
    if (FAILED(CreateDXGIFactory2(0, IID(&factory)))) return false;
    IDXGIAdapter* software = nullptr;
    if (shot) factory->EnumWarpAdapter(IID(&software));
    const bool ok = SUCCEEDED(D3D12CreateDevice(software, D3D_FEATURE_LEVEL_11_0, IID(&device)));
    drop(software);
    if (!ok) return false;
    const D3D12_COMMAND_QUEUE_DESC q{};
    const D3D12_DESCRIPTOR_HEAP_DESC h{D3D12_DESCRIPTOR_HEAP_TYPE_RTV, 1, D3D12_DESCRIPTOR_HEAP_FLAG_NONE, 0};
    if (FAILED(device->CreateCommandQueue(&q, IID(&queue))) || FAILED(device->CreateDescriptorHeap(&h, IID(&views))) || FAILED(device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID(&fence)))) return false;
    for (auto& a : allocators) if (FAILED(device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID(&a)))) return false;
    return SUCCEEDED(device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, allocators[0], nullptr, IID(&list))) && SUCCEEDED(list->Close());
}

int main(int argc, char** argv) {
    const char* shot = argc > 2 && !std::strcmp(argv[1], "--shot") ? argv[2] : nullptr;
    if (!open_device(shot != nullptr)) { std::fprintf(stderr, "Direct3D 12 is not available\n"); return 1; }
    if (shot) {
        if (!open_picture()) return 1;
    } else {
        WNDCLASSA c{};
        c.lpfnWndProc = on_message; c.hInstance = GetModuleHandle(nullptr); c.lpszClassName = "megui"; c.hCursor = LoadCursor(nullptr, IDC_ARROW);
        RegisterClassA(&c);
        RECT r{0, 0, width, height};
        AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
        app = CreateWindowA("megui", "MeGUI on Direct3D 12", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left, r.bottom - r.top, nullptr, nullptr, c.hInstance, nullptr);
        if (!main_window.open(app, width, height)) return 1;
        ShowWindow(app, SW_SHOW);
    }
    if (!mg_embed_init_d3d12(device, queue)) { std::fprintf(stderr, "MeGUI: %s\n", mg_error()); return 1; }
    ui::theme("ocean");
    bool ok = true;
    LARGE_INTEGER freq, last, now;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&last);
    for (int n = 0; ; n++) {
        MSG m;
        bool quit = false;
        while (PeekMessage(&m, nullptr, 0, 0, PM_REMOVE)) { quit |= m.message == WM_QUIT; TranslateMessage(&m); DispatchMessage(&m); }
        if (quit) break;
        QueryPerformanceCounter(&now);
        float dt = shot ? 1.f / 60 : (float)(now.QuadPart - last.QuadPart) / freq.QuadPart;
        last = now;

        const int k = n % FRAMES;
        wait_for(passed[k]);
        allocators[k]->Reset();
        list->Reset(allocators[k], nullptr);
        ID3D12Resource* target = shot ? picture : main_window.next();
        if (!shot) { transition(target, D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET); outside_begin(); }
        draw_to(target);
        mg_frame_begin((float)width, (float)height, 1, dt);
        frame();
        mg_frame_end();
        if (shot) { if (n == 60) copy_picture(); }
        else { transition(target, D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PRESENT); outside_end(); }
        list->Close();
        ID3D12CommandList* lists[] = {list};
        queue->ExecuteCommandLists(1, lists);
        if (!shot) {
            for (auto& o : outside) { o.chain->Present(0, 0); if (!IsWindowVisible(o.window)) ShowWindow(o.window, SW_SHOWNOACTIVATE); }
            main_window.chain->Present(1, 0);
        }
        queue->Signal(fence, passed[k] = ++value);
        if (shot && n == 60) break;
    }
    mg_embed_shutdown();
    wait_idle();
    if (shot) ok = save_picture(shot) && !debug_messages();
    for (auto& o : outside) { o.close(); DestroyWindow(o.window); }
    main_window.close();
    drop(picture); drop(readback); drop(list); drop(fence); drop(views); drop(queue); drop(factory);
    for (auto& a : allocators) drop(a);
    device->Release();
    return ok ? 0 : 1;
}
