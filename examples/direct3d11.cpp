// MeGUI inside a plain Win32 and Direct3D 11 program, without GLFW.
// Drag the window over the edge: outside_begin and outside_end give it a desktop window of its own.
//   megui_direct3d11                    run it
//   megui_direct3d11 --shot out.bmp     render one frame without a window, on any computer
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <windowsx.h>
#include <d3d11.h>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>
#include <megui.hpp>
namespace ui = megui;

static ID3D11Device* device;
static ID3D11DeviceContext* context;
static IDXGISwapChain* chain;
static ID3D11RenderTargetView* target;
static int width = 960, height = 620;

// One desktop window for everything that left the app: panels, menus and tooltips.
struct Outside { unsigned id; HWND window; IDXGISwapChain* chain; ID3D11RenderTargetView* target; int w, h; };
static std::vector<Outside> outside;
static HWND app;

static void view_target() {
    ID3D11Texture2D* back = nullptr;
    chain->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&back);
    device->CreateRenderTargetView(back, nullptr, &target);
    back->Release();
}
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
        if (w == app && chain && a != SIZE_MINIMIZED) {
            width = LOWORD(b); height = HIWORD(b);
            if (target) target->Release();
            target = nullptr;
            chain->ResizeBuffers(0, 0, 0, DXGI_FORMAT_UNKNOWN, 0);
            view_target();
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
static void outside_release(Outside& o) {
    if (o.target) o.target->Release();
    if (o.chain) o.chain->Release();
    DestroyWindow(o.window);
}
static bool outside_view(Outside& o) {
    ID3D11Texture2D* back = nullptr;
    if (FAILED(o.chain->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&back))) return false;
    device->CreateRenderTargetView(back, nullptr, &o.target);
    back->Release();
    return o.target != nullptr;
}
// After a frame: one window for each entry, with its picture.
static void outside_end() {
    IDXGIDevice* dxgi = nullptr; IDXGIAdapter* adapter = nullptr; IDXGIFactory* factory = nullptr;
    device->QueryInterface(__uuidof(IDXGIDevice), (void**)&dxgi);
    dxgi->GetAdapter(&adapter);
    adapter->GetParent(__uuidof(IDXGIFactory), (void**)&factory);
    std::vector<Outside> now;
    for (int i = 0; i < mg_outside_count(); i++) {
        mg_outside e;
        mg_outside_get(i, &e);
        const int x = (int)std::floor(e.x + .5f), y = (int)std::floor(e.y + .5f), w = e.pixel_width, h = e.pixel_height;
        Outside o{e.id, nullptr, nullptr, nullptr, w, h};
        for (auto& q : outside) if (q.id == e.id) { o = q; q.id = 0; }
        bool fresh = !o.window;
        if (fresh) {
            o.window = CreateWindowExA(WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE | (e.kind != MG_OUTSIDE_WINDOW ? WS_EX_TOPMOST : 0), "megui", e.title, WS_POPUP, x, y, w, h, app, nullptr, GetModuleHandle(nullptr), nullptr);
            DXGI_SWAP_CHAIN_DESC s{};
            s.BufferCount = 2; s.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM; s.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT; s.OutputWindow = o.window; s.SampleDesc.Count = 1; s.Windowed = TRUE; s.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
            if (!o.window || FAILED(factory->CreateSwapChain(device, &s, &o.chain)) || !outside_view(o)) { outside_release(o); continue; }
        } else if (o.w != w || o.h != h) {
            o.target->Release(); o.target = nullptr;
            o.chain->ResizeBuffers(0, (UINT)w, (UINT)h, DXGI_FORMAT_UNKNOWN, 0);
            o.w = w; o.h = h;
            if (!outside_view(o)) { outside_release(o); continue; }
        }
        const float black[4] = {0, 0, 0, 1};
        context->OMSetRenderTargets(1, &o.target, nullptr);
        context->ClearRenderTargetView(o.target, black);
        mg_outside_render(i);
        SetWindowPos(o.window, nullptr, x, y, w, h, SWP_NOZORDER | SWP_NOACTIVATE);
        o.chain->Present(0, 0);
        if (fresh) ShowWindow(o.window, SW_SHOWNOACTIVATE);
        now.push_back(o);
    }
    for (auto& q : outside) if (q.id) outside_release(q);
    outside.swap(now);
    factory->Release(); adapter->Release(); dxgi->Release();
}

static void frame() {
    static bool vsync = true, hdr = false;
    static float scale = .8f, tint[4] = {.4f, .6f, 1, 1};
    static int quality = 2;
    ui::bloom(.7f);
    ui::background("waves");
    ui::window("Direct3D 11", 560, 400, [] {
        ui::header([] { ui::title("Direct3D 11", "The same UI on another renderer"); });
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

static bool save_bitmap(const char* path) {
    ID3D11Resource* r = nullptr;
    target->GetResource(&r);
    D3D11_TEXTURE2D_DESC d;
    ((ID3D11Texture2D*)r)->GetDesc(&d);
    d.Usage = D3D11_USAGE_STAGING; d.BindFlags = 0; d.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    ID3D11Texture2D* copy = nullptr;
    D3D11_MAPPED_SUBRESOURCE m;
    device->CreateTexture2D(&d, nullptr, &copy);
    context->CopyResource(copy, r);
    r->Release();
    FILE* f = nullptr;
    if (FAILED(context->Map(copy, 0, D3D11_MAP_READ, 0, &m)) || fopen_s(&f, path, "wb") || !f) return false;
    BITMAPFILEHEADER h{0x4D42, 54u + d.Width * d.Height * 4, 0, 0, 54};
    BITMAPINFOHEADER i{40, (LONG)d.Width, -(LONG)d.Height, 1, 32, BI_RGB, 0, 0, 0, 0, 0};
    fwrite(&h, 14, 1, f); fwrite(&i, 40, 1, f);
    for (UINT y = 0; y < d.Height; y++) fwrite((char*)m.pData + y * m.RowPitch, d.Width * 4, 1, f);
    fclose(f);
    context->Unmap(copy, 0);
    copy->Release();
    return true;
}

int main(int argc, char** argv) {
    const char* shot = argc > 2 && !std::strcmp(argv[1], "--shot") ? argv[2] : nullptr;
    if (shot) {
        if (FAILED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT, nullptr, 0, D3D11_SDK_VERSION, &device, nullptr, &context))) return 1;
        D3D11_TEXTURE2D_DESC d{};
        d.Width = (UINT)width; d.Height = (UINT)height; d.MipLevels = d.ArraySize = 1; d.Format = DXGI_FORMAT_B8G8R8A8_UNORM; d.SampleDesc.Count = 1; d.BindFlags = D3D11_BIND_RENDER_TARGET;
        ID3D11Texture2D* t = nullptr;
        device->CreateTexture2D(&d, nullptr, &t);
        device->CreateRenderTargetView(t, nullptr, &target);
        t->Release();
    } else {
        WNDCLASSA c{};
        c.lpfnWndProc = on_message; c.hInstance = GetModuleHandle(nullptr); c.lpszClassName = "megui"; c.hCursor = LoadCursor(nullptr, IDC_ARROW);
        RegisterClassA(&c);
        RECT r{0, 0, width, height};
        AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
        app = CreateWindowA("megui", "MeGUI on Direct3D 11", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left, r.bottom - r.top, nullptr, nullptr, c.hInstance, nullptr);
        DXGI_SWAP_CHAIN_DESC s{};
        s.BufferCount = 2; s.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM; s.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT; s.OutputWindow = app; s.SampleDesc.Count = 1; s.Windowed = TRUE; s.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
        if (FAILED(D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION, &s, &chain, &device, nullptr, &context))) return 1;
        view_target();
        ShowWindow(app, SW_SHOW);
    }
    if (!mg_embed_init_d3d11(device, context)) { std::fprintf(stderr, "MeGUI: %s\n", mg_error()); return 1; }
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
        const float black[4] = {0, 0, 0, 1};
        context->OMSetRenderTargets(1, &target, nullptr);
        context->ClearRenderTargetView(target, black);
        if (!shot) outside_begin();
        mg_frame_begin((float)width, (float)height, 1, dt);
        frame();
        mg_frame_end();
        if (!shot) outside_end();
        if (shot && n == 60) { ok = save_bitmap(shot); break; }
        if (chain) chain->Present(1, 0);
    }
    mg_embed_shutdown();
    for (auto& o : outside) outside_release(o);
    if (target) target->Release();
    if (chain) chain->Release();
    context->Release(); device->Release();
    return ok ? 0 : 1;
}
