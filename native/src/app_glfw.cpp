// The ready-made app window, built on GLFW.
#include "internal.h"

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

namespace mg { bool save_shot(); }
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
static void close_all() {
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
    glfwWindowHint(GLFW_TRANSPARENT_FRAMEBUFFER, flags & MG_APP_TRANSPARENT ? GLFW_TRUE : GLFW_FALSE);
    glfwWindowHint(GLFW_RESIZABLE, flags & MG_APP_FIXED_SIZE ? GLFW_FALSE : GLFW_TRUE);
    appFlags = flags;
    win = glfwCreateWindow(std::max(64, w), std::max(64, h), title ? title : "MeGUI", nullptr, nullptr);
    if (!win) { std::string e = g_error; close_all(); g_error = e.empty() ? "The window could not be created" : e; return 0; }
    glfwMakeContextCurrent(win);
    glfwSwapInterval(flags & (MG_APP_NO_VSYNC | MG_APP_HIDDEN) ? 0 : 1);
    if (!create([](const char* n) { return (void*)glfwGetProcAddress(n); }, false)) { std::string e = g_error; close_all(); g_error = e; return 0; }
    g->rounded = (flags & MG_APP_BORDERLESS) && (flags & MG_APP_TRANSPARENT) && glfwGetWindowAttrib(win, GLFW_TRANSPARENT_FRAMEBUFFER);
    const int shapes[] = {GLFW_ARROW_CURSOR, GLFW_IBEAM_CURSOR, GLFW_POINTING_HAND_CURSOR, GLFW_RESIZE_EW_CURSOR, GLFW_RESIZE_NS_CURSOR, GLFW_RESIZE_NWSE_CURSOR};
    for (int i = 0; i < 6; i++) cursors[i] = glfwCreateStandardCursor(shapes[i]);
    curCursor = -1;

    glfwSetCursorPosCallback(win, [](GLFWwindow*, double x, double y) { float s = content_scale(); mg_input_mouse((float)x / s, (float)y / s); });
    glfwSetCursorEnterCallback(win, [](GLFWwindow*, int in) { if (!in && g && !g->down[0]) mg_input_mouse(-1e6f, -1e6f); });
    glfwSetMouseButtonCallback(win, [](GLFWwindow*, int b, int a, int) { mg_input_button(b, a == GLFW_PRESS); });
    glfwSetScrollCallback(win, [](GLFWwindow*, double x, double y) { mg_input_scroll((float)x, (float)y); });
    glfwSetKeyCallback(win, [](GLFWwindow*, int k, int, int a, int m) { mg_input_key(k, a != GLFW_RELEASE, m); });
    glfwSetCharCallback(win, [](GLFWwindow*, unsigned c) { mg_input_char(c); });
    glfwSetWindowFocusCallback(win, [](GLFWwindow*, int f) { if (!f) for (int i = 0; i < 5; i++) if (g && g->down[i]) mg_input_button(i, 0); });
    glfwSetWindowRefreshCallback(win, [](GLFWwindow*) { if (g) g->idleFrames = 0; });
    glfwSetFramebufferSizeCallback(win, [](GLFWwindow*, int, int) { if (g) g->idleFrames = 0; });
    mg_clipboard_hooks([]() -> const char* { return glfwGetClipboardString(win); }, [](const char* s) { glfwSetClipboardString(win, s); });

    if (!(flags & MG_APP_HIDDEN)) {
        if (GLFWmonitor* m = glfwGetPrimaryMonitor()) {
            int x, y, mw, mh, ww, wh;
            glfwGetMonitorWorkarea(m, &x, &y, &mw, &mh);
            glfwGetWindowSize(win, &ww, &wh);
            glfwSetWindowPos(win, x + (mw - ww) / 2, y + std::max(0, (mh - wh) / 2));
        }
        glfwShowWindow(win);
    }
    last = glfwGetTime();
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

    float s = content_scale(), lw = ww / s, lh = wh / s;
    double now = glfwGetTime();
    float dt = hidden ? 1.f / 60 : (float)(now - last); // off-screen frames advance at a fixed rate
    last = now;
    frame_begin(lw, lh, lw > 0 ? fw / lw : 1, dt);
    g->fbw = fw; g->fbh = fh;
    return 1;
}

void mg_app_end(void) {
    if (!win || !g) return;
    Col bg = g->rounded ? Col{0, 0, 0, 0} : g->th.c[MG_COL_BACKGROUND];
    gl_clear(bg.r, bg.g, bg.b, bg.a);
    frame_end();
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
void mg_app_quit(void) { if (win) glfwSetWindowShouldClose(win, 1); }
void mg_app_close(void) { if (!win) return; destroy(); close_all(); }
void* mg_app_handle(void) { return win; }
}
