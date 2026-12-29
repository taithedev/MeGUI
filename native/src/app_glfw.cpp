// The ready-made app window, built on GLFW.
#include "internal.h"

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#if defined(_WIN32)
#define GLFW_EXPOSE_NATIVE_WIN32
#include <GLFW/glfw3native.h>
#endif

using namespace mg;

static GLFWwindow* win = nullptr;
static GLFWcursor* cursors[6] = {};
static unsigned appFlags = 0;
static double last = 0;
static int curCursor = -1;
static bool moving = false;
static int sizing = 0;
static double grabX = 0, grabY = 0;
static int grabW = 0, grabH = 0;

static float content_scale() {
#if defined(__APPLE__)
    return 1; // macOS window coordinates are already logical
#else
    float x = 1, y = 1;
    glfwGetWindowContentScale(win, &x, &y);
    return x > 0 ? x : 1;
#endif
}

// ---- separate windows ----

// Desktop windows are reused, because making one with its context takes several frames.
struct Out { GLFWwindow* w; u32 id = 0; int kind = -1, x = 0, y = 0, pw = 0, ph = 0; bool shown = false, live = false; double set = 0; };
static std::vector<std::unique_ptr<Out>> outs;
static GLFWwindow* lastFocus = nullptr; // the app or a panel, never a popup
static bool outOk = false, wasOver = false, wasFocused = true;
static std::vector<float> monitors;
static double monitorsAt = 0;
static float lastScale = 0;

static bool any_focus() {
    if (glfwGetWindowAttrib(win, GLFW_FOCUSED)) return true;
    for (auto& o : outs) if (o->shown && glfwGetWindowAttrib(o->w, GLFW_FOCUSED)) return true;
    return false;
}
static void on_input(GLFWwindow* w) {
    glfwSetMouseButtonCallback(w, [](GLFWwindow*, int b, int a, int) { mg_input_button(b, a == GLFW_PRESS); });
    glfwSetScrollCallback(w, [](GLFWwindow*, double x, double y) { mg_input_scroll((float)x, (float)y); });
    glfwSetKeyCallback(w, [](GLFWwindow*, int k, int, int a, int m) {
#ifdef __APPLE__ // Command does what Ctrl does elsewhere
        if (m & GLFW_MOD_SUPER) m = (m & ~GLFW_MOD_SUPER) | GLFW_MOD_CONTROL;
        if (k == GLFW_KEY_LEFT_SUPER || k == GLFW_KEY_RIGHT_SUPER) k -= 2;
#endif
        mg_input_key(k, a != GLFW_RELEASE, m);
    });
    glfwSetCharCallback(w, [](GLFWwindow*, unsigned c) { mg_input_char(c); });
    glfwSetWindowRefreshCallback(w, [](GLFWwindow*) { if (g) g->idleFrames = 0; });
    glfwSetFramebufferSizeCallback(w, [](GLFWwindow*, int, int) { if (g) g->idleFrames = 0; });
}
static Out* new_out() {
    glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
    glfwWindowHint(GLFW_SCALE_TO_MONITOR, GLFW_FALSE);
    glfwWindowHint(GLFW_DECORATED, GLFW_FALSE);
    glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);
    glfwWindowHint(GLFW_TRANSPARENT_FRAMEBUFFER, GLFW_TRUE); // round corners
    glfwWindowHint(GLFW_FOCUS_ON_SHOW, GLFW_FALSE);
    glfwWindowHint(GLFW_FOCUSED, GLFW_FALSE);
    GLFWwindow* w = glfwCreateWindow(64, 64, "", nullptr, win);
    glfwWindowHint(GLFW_FOCUS_ON_SHOW, GLFW_TRUE);
    glfwWindowHint(GLFW_FOCUSED, GLFW_TRUE);
    if (!w) return nullptr;
    glfwMakeContextCurrent(w);
    glfwSwapInterval(0); // only the app window waits for the screen
    glfwMakeContextCurrent(win);
#if defined(_WIN32)
    // Stays above the app, minimizes with it and has no taskbar button.
    HWND h = glfwGetWin32Window(w);
    SetWindowLongPtrW(h, GWLP_HWNDPARENT, (LONG_PTR)glfwGetWin32Window(win));
    SetWindowLongPtrW(h, GWL_EXSTYLE, (GetWindowLongPtrW(h, GWL_EXSTYLE) & ~(LONG_PTR)WS_EX_APPWINDOW) | WS_EX_TOOLWINDOW);
#endif
    on_input(w);
    glfwSetCursorPosCallback(w, [](GLFWwindow*, double, double) { if (g) g->idleFrames = 0; });
    outs.push_back(std::make_unique<Out>());
    outs.back()->w = w;
    return outs.back().get();
}
static void hide_out(Out& o) {
    if (o.shown) {
        // Otherwise the system picks the next window, which can be another program.
        if (glfwGetWindowAttrib(o.w, GLFW_FOCUSED)) glfwFocusWindow(o.kind == MG_OUTSIDE_WINDOW || !lastFocus ? win : lastFocus);
        glfwHideWindow(o.w);
    }
    if (lastFocus == o.w) lastFocus = win;
    if (o.id) gl_surface_free(o.id);
    o.shown = false; o.id = 0; o.kind = -1;
}
static void read_monitors(float s) {
    int n = 0;
    GLFWmonitor** m = glfwGetMonitors(&n);
    monitors.clear();
    for (int i = 0; i < n; i++) {
        int x, y, w, h;
        glfwGetMonitorWorkarea(m[i], &x, &y, &w, &h);
        for (int v : {x, y, w, h}) monitors.push_back((float)v / s);
    }
    monitorsAt = glfwGetTime();
}
// Before a frame: where the app is, which window the mouse is in, and what the system did to the separate windows.
static void outs_begin(float s, bool hidden) {
    if (!outOk) return;
    if (hidden) {
        const float desk[4] = {-4000, -4000, 12000, 12000};
        mg_outside_frame(0, 0, desk, 1);
        return;
    }
    int x, y;
    glfwGetWindowPos(win, &x, &y);
    if (s != lastScale || glfwGetTime() - monitorsAt > 1) read_monitors(s);
    if (lastScale > 0 && s != lastScale) outside_rescale(lastScale / s);
    lastScale = s;
    mg_outside_frame((float)x / s, (float)y / s, monitors.data(), (int)monitors.size() / 4);

    bool down = false, over = glfwGetWindowAttrib(win, GLFW_HOVERED) != 0, label = false;
    u32 in = 0;
    for (int b = 0; b < 3; b++) down = down || glfwGetMouseButton(win, b) == GLFW_PRESS;
    if (glfwGetWindowAttrib(win, GLFW_FOCUSED)) lastFocus = win;
    for (auto& o : outs) {
        if (!o->shown) continue;
        for (int b = 0; b < 3; b++) down = down || glfwGetMouseButton(o->w, b) == GLFW_PRESS;
        if (glfwGetWindowAttrib(o->w, GLFW_HOVERED)) { if (o->kind == MG_OUTSIDE_LABEL) label = true; else { in = o->id; over = true; } }
        if (o->kind == MG_OUTSIDE_WINDOW && glfwGetWindowAttrib(o->w, GLFW_FOCUSED)) lastFocus = o->w;
        if (glfwWindowShouldClose(o->w)) { glfwSetWindowShouldClose(o->w, 0); if (o->kind == MG_OUTSIDE_WINDOW) mg_outside_close(o->id); }
        // Moved or resized with the keyboard or by the window manager.
        int wx, wy, ww, wh;
        glfwGetWindowPos(o->w, &wx, &wy); glfwGetWindowSize(o->w, &ww, &wh);
        if (o->kind == MG_OUTSIDE_WINDOW && !g->down[0] && ww > 0 && wh > 0 && glfwGetTime() - o->set > .4 && (wx != o->x || wy != o->y || ww != o->pw || wh != o->ph)) {
            float k = 1 / (s * g->zoom);
            surface_moved(o->id, {(wx - x) * k, (wy - y) * k, ww * k, wh * k});
            o->x = wx; o->y = wy; o->pw = ww; o->ph = wh;
        }
    }
    if (label && !over) return;
    if (!g->surfaces.empty() || down) { // events of several windows do not share one origin
        if (over || down) {
            double mx, my;
            glfwGetCursorPos(win, &mx, &my);
            float nx = (float)mx / s / g->zoom, ny = (float)my / s / g->zoom;
            if (nx != g->mx || ny != g->my) mg_input_mouse((float)mx / s, (float)my / s);
        } else if (wasOver) mg_input_mouse(-FAR_AWAY, -FAR_AWAY);
        if (over || wasOver) g->mouseSurface = in;
    }
    wasOver = over || down;
    bool focus = any_focus();
    if (!focus && wasFocused) for (int i = 0; i < 5; i++) if (g->down[i]) mg_input_button(i, 0);
    wasFocused = focus;
}
// After a frame: give everything outside the app a desktop window with its picture.
static void outs_end(bool hidden) {
    if (!outOk) return;
    for (auto& f : g->surfaces) gl_surface(f.id, f.dl, f.pw, f.ph, g->time);
    if (hidden) return;
    int x, y, ww, wh;
    glfwGetWindowPos(win, &x, &y);
    glfwGetWindowSize(win, &ww, &wh);
    float px = g->fbw > 0 ? (float)ww / g->fbw : 1; // window units per pixel, not 1 on macOS
    for (auto& o : outs) o->live = false;
    for (auto& f : g->surfaces) for (auto& o : outs) if (o->id == f.id) o->live = true;
    for (auto& o : outs) if (!o->live && o->kind >= 0) hide_out(*o);
    bool focus = any_focus();
    for (auto& f : g->surfaces) {
        Out* o = nullptr;
        for (auto& q : outs) if (q->id == f.id) o = q.get();
        if (!o) for (auto& q : outs) if (q->kind < 0) { o = q.get(); break; }
        if (!o && !(o = new_out())) { outOk = false; mg_outside_frame(0, 0, nullptr, 0); return; } // everything goes back into the app
        if (o->kind != f.kind) glfwSetWindowAttrib(o->w, GLFW_FLOATING, f.kind != MG_OUTSIDE_WINDOW);
#if !defined(_WIN32)
        if (o->kind != f.kind) glfwSetWindowAttrib(o->w, GLFW_MOUSE_PASSTHROUGH, f.kind == MG_OUTSIDE_LABEL);
        // No owner here, so panels float above the app while it is in use.
        if (f.kind == MG_OUTSIDE_WINDOW && (glfwGetWindowAttrib(o->w, GLFW_FLOATING) != 0) != focus) glfwSetWindowAttrib(o->w, GLFW_FLOATING, focus);
#endif
        if (o->id != f.id) { o->id = f.id; glfwSetWindowTitle(o->w, f.title.c_str()); }
        o->kind = f.kind;
        int nx = x + (int)floorf(floorf(f.r.x * g->scale + .5f) * px + .5f), ny = y + (int)floorf(floorf(f.r.y * g->scale + .5f) * px + .5f);
        int nw = std::max(1, (int)ceilf(f.pw * px - .01f)), nh = std::max(1, (int)ceilf(f.ph * px - .01f));
        if (!o->shown || nw != o->pw || nh != o->ph) { glfwSetWindowSize(o->w, nw, nh); o->pw = nw; o->ph = nh; o->set = glfwGetTime(); }
        if (!o->shown || nx != o->x || ny != o->y) { glfwSetWindowPos(o->w, nx, ny); o->x = nx; o->y = ny; o->set = glfwGetTime(); }
        glfwMakeContextCurrent(o->w);
        int fw, fh;
        glfwGetFramebufferSize(o->w, &fw, &fh);
        gl_surface_present(f.id, fw, fh);
        glfwSwapBuffers(o->w);
        glfwSetCursor(o->w, cursors[g->cursor]);
        if (!o->shown) { glfwShowWindow(o->w); o->shown = true; }
    }
    glfwMakeContextCurrent(win);
    // A few stay ready for the next menu or tooltip.
    int spare = 0;
    for (size_t i = outs.size(); i-- > 0;) if (outs[i]->kind < 0 && ++spare > 3) { glfwDestroyWindow(outs[i]->w); outs.erase(outs.begin() + (long)i); }
    (void)focus;
}
static void close_all() {
    for (auto& o : outs) glfwDestroyWindow(o->w);
    outs.clear();
    monitors.clear();
    lastFocus = nullptr; outOk = wasOver = false; wasFocused = true; lastScale = 0; monitorsAt = 0;
    for (auto& c : cursors) { if (c) glfwDestroyCursor(c); c = nullptr; }
    if (win) glfwDestroyWindow(win);
    win = nullptr;
    glfwTerminate();
}

extern "C" {

int mg_app_open(const char* title, int w, int h, unsigned flags) {
    if (win || g) { g_error = "MeGUI is already running"; return 0; }
    g_error.clear();
    glfwSetErrorCallback([](int, const char* m) { g_error = m; });
    if (!glfwInit()) return 0;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
    glfwWindowHint(GLFW_SAMPLES, 0);
    glfwWindowHint(GLFW_DEPTH_BITS, 0);
    glfwWindowHint(GLFW_STENCIL_BITS, 0);
    glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
    glfwWindowHint(GLFW_SCALE_TO_MONITOR, flags & MG_APP_HIDDEN ? GLFW_FALSE : GLFW_TRUE);
    glfwWindowHint(GLFW_DECORATED, flags & MG_APP_BORDERLESS ? GLFW_FALSE : GLFW_TRUE);
    const bool round = flags & MG_APP_BORDERLESS && !(flags & MG_APP_SQUARE);
    glfwWindowHint(GLFW_TRANSPARENT_FRAMEBUFFER, round || flags & MG_APP_TRANSPARENT ? GLFW_TRUE : GLFW_FALSE);
    glfwWindowHint(GLFW_RESIZABLE, flags & MG_APP_FIXED_SIZE ? GLFW_FALSE : GLFW_TRUE);
    appFlags = flags;
    win = glfwCreateWindow(std::max(64, w), std::max(64, h), title ? title : "MeGUI", nullptr, nullptr);
    if (!win) { std::string e = g_error; close_all(); g_error = e.empty() ? "The window could not be created" : e; return 0; }
    glfwMakeContextCurrent(win);
    glfwSwapInterval(flags & (MG_APP_NO_VSYNC | MG_APP_HIDDEN) ? 0 : 1);
    if (!create([](const char* n) { return (void*)glfwGetProcAddress(n); }, false)) { std::string e = g_error; close_all(); g_error = e; return 0; }
    sound_quiet((flags & MG_APP_HIDDEN) != 0);
    g->borderless = (flags & MG_APP_BORDERLESS) != 0;
    g->rounded = round && glfwGetWindowAttrib(win, GLFW_TRANSPARENT_FRAMEBUFFER);
    const int shapes[] = {GLFW_ARROW_CURSOR, GLFW_IBEAM_CURSOR, GLFW_POINTING_HAND_CURSOR, GLFW_RESIZE_EW_CURSOR, GLFW_RESIZE_NS_CURSOR, GLFW_RESIZE_NWSE_CURSOR};
    for (int i = 0; i < 6; i++) cursors[i] = glfwCreateStandardCursor(shapes[i]);
    curCursor = -1;

    glfwSetCursorPosCallback(win, [](GLFWwindow*, double x, double y) { float s = content_scale(); mg_input_mouse((float)x / s, (float)y / s); });
    glfwSetCursorEnterCallback(win, [](GLFWwindow*, int in) { if (!in && g && !g->down[0]) mg_input_mouse(-1e6f, -1e6f); });
    on_input(win);
    glfwSetWindowFocusCallback(win, [](GLFWwindow*, int f) { if (!f && !outOk) for (int i = 0; i < 5; i++) if (g && g->down[i]) mg_input_button(i, 0); });
    // Wayland does not let programs place their windows.
    outOk = !(flags & MG_APP_SINGLE_WINDOW) && glfwGetPlatform() != GLFW_PLATFORM_WAYLAND;
    lastFocus = win;
    mg_clipboard_hooks([]() -> const char* { return glfwGetClipboardString(win); }, [](const char* s) { glfwSetClipboardString(win, s); });

    if (!(flags & MG_APP_HIDDEN)) {
        if (GLFWmonitor* m = glfwGetPrimaryMonitor()) {
            int x, y, mw, mh, ww, wh;
            glfwGetMonitorWorkarea(m, &x, &y, &mw, &mh);
            glfwGetWindowSize(win, &ww, &wh);
            glfwSetWindowPos(win, x + (mw - ww) / 2, y + std::max(0, (mh - wh) / 2));
        }
        if (!(flags & MG_APP_LATER)) glfwShowWindow(win);
    }
    last = glfwGetTime();
    return 1;
}

int mg_form_open(const char* form) {
    float w, h;
    if (!mg_form_size(form, &w, &h)) { g_error = "There is no form with this name"; return 0; }
    const std::string title = mg_form_title(form);
    if (!mg_app_open(title.c_str(), (int)w, (int)h, MG_APP_BORDERLESS | MG_APP_TRANSPARENT)) return 0;
    mg_form_size(form, &w, &h);
    return 1;
}
int mg_app_begin(void) {
    if (!win || !g) return 0;
    bool hidden = (appFlags & MG_APP_HIDDEN) != 0;
    // Nothing is moving: wait for input instead of redrawing the same picture.
    if ((appFlags & MG_APP_POWER_SAVE) && !hidden && g->idleFrames > 3 && !g->effects) { glfwWaitEventsTimeout(.25); last = glfwGetTime() - 1. / 60; }
    else glfwPollEvents();
    int fw, fh, ww, wh;
    glfwGetFramebufferSize(win, &fw, &fh);
    if (fw == 0 || fh == 0) for (auto& o : outs) if (o->shown) { glfwHideWindow(o->w); o->shown = false; } // back with the app
    while ((fw == 0 || fh == 0) && !glfwWindowShouldClose(win)) { glfwWaitEventsTimeout(.1); glfwGetFramebufferSize(win, &fw, &fh); last = glfwGetTime(); }
    if (glfwWindowShouldClose(win)) return 0;
    glfwGetWindowSize(win, &ww, &wh);

    // Borderless windows are moved and resized from the UI.
    if ((moving || sizing) && glfwGetMouseButton(win, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS) {
        double x, y;
        glfwGetCursorPos(win, &x, &y);
        if (moving) { int wx, wy; glfwGetWindowPos(win, &wx, &wy); glfwSetWindowPos(win, wx + (int)(x - grabX), wy + (int)(y - grabY)); }
        else glfwSetWindowSize(win, std::max(320, grabW + (sizing & 2 ? (int)(x - grabX) : 0)), std::max(200, grabH + (sizing & 4 ? (int)(y - grabY) : 0)));
    } else { moving = false; sizing = 0; }

    outs_begin(content_scale(), hidden);
    if (!hidden && !(appFlags & MG_APP_NO_GAMEPAD) && any_focus()) {
        unsigned b = 0;
        float px = 0, py = 0;
        for (int j = GLFW_JOYSTICK_1; j <= GLFW_JOYSTICK_4; j++) {
            GLFWgamepadstate p;
            if (!glfwJoystickIsGamepad(j) || !glfwGetGamepadState(j, &p)) continue;
            const int map[][2] = {{GLFW_GAMEPAD_BUTTON_A, MG_PAD_ACCEPT}, {GLFW_GAMEPAD_BUTTON_B, MG_PAD_BACK}, {GLFW_GAMEPAD_BUTTON_DPAD_UP, MG_PAD_UP}, {GLFW_GAMEPAD_BUTTON_DPAD_DOWN, MG_PAD_DOWN}, {GLFW_GAMEPAD_BUTTON_DPAD_LEFT, MG_PAD_LEFT}, {GLFW_GAMEPAD_BUTTON_DPAD_RIGHT, MG_PAD_RIGHT}, {GLFW_GAMEPAD_BUTTON_RIGHT_BUMPER, MG_PAD_NEXT}, {GLFW_GAMEPAD_BUTTON_LEFT_BUMPER, MG_PAD_PREVIOUS}};
            for (auto& m : map) if (p.buttons[m[0]]) b |= (unsigned)m[1];
            if (fabsf(p.axes[0]) > fabsf(px)) px = p.axes[0];
            if (fabsf(p.axes[1]) > fabsf(py)) py = p.axes[1];
        }
        mg_input_gamepad(b, px, py);
    }
    float s = content_scale(), lw = ww / s, lh = wh / s;
    double now = glfwGetTime();
    float dt = hidden ? 1.f / 60 : (float)(now - last); // off-screen frames advance at a fixed rate
    last = now;
    if (!hidden) { int wx, wy; glfwGetWindowPos(win, &wx, &wy); mg_input_window((float)wx / s, (float)wy / s); }
    frame_begin(lw, lh, lw > 0 ? fw / lw : 1, dt);
    g->fbw = fw; g->fbh = fh;
    return 1;
}

void mg_app_end(void) {
    if (!win || !g) return;
    Col bg = appFlags & MG_APP_TRANSPARENT ? Col{0, 0, 0, 0} : g->th.c[MG_COL_BACKGROUND];
    gl_clear(bg.r, bg.g, bg.b, bg.a);
    frame_end();
    outs_end((appFlags & MG_APP_HIDDEN) != 0);
    if (!g->shot.empty() && !mg::save_shot()) g_error = "The screenshot could not be written";
    if (g->cursor != curCursor) { curCursor = g->cursor; glfwSetCursor(win, cursors[curCursor]); }
    if (g->wantOsMove || g->wantOsEdge) {
        moving = g->wantOsMove;
        sizing = g->wantOsEdge;
        glfwGetCursorPos(win, &grabX, &grabY);
        glfwGetWindowSize(win, &grabW, &grabH);
        if (!(appFlags & MG_APP_BORDERLESS)) { moving = false; sizing = 0; }
    }
    if (g->wantMinimize) glfwIconifyWindow(win);
    if (g->wantClose) glfwSetWindowShouldClose(win, 1);
    g->wantOsMove = g->wantMinimize = g->wantClose = false;
    g->wantOsEdge = 0;
    glfwSwapBuffers(win);
}
void mg_app_run(mg_frame_fn frame, void* user) {
    while (frame && mg_app_begin()) { frame(user); mg_app_end(); }
    mg_app_close();
}
void mg_app_quit(void) { if (win) glfwSetWindowShouldClose(win, 1); }
void mg_app_close(void) { if (!win) return; destroy(); close_all(); }
void* mg_app_handle(void) { return win; }
}
