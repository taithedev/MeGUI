// The ready-made app in a browser: MeGUI fills a <canvas>, drawn with WebGL 2. Built with Emscripten instead of app_glfw.cpp.
#if defined(__EMSCRIPTEN__)
#include "internal.h"
#include <emscripten.h>

using namespace mg;

EM_JS_DEPS(megui_web, "$GL,$FS,$UTF8ToString,$stringToUTF8,$lengthBytesUTF8");

// Finds the canvas and listens to it. 1 = ready
EM_JS(int, web_open, (const char* title, int width, int height, int gamepad), {
    const m = Module.megui = {pads: gamepad, pad: 0, axes: [0, 0], off: [], x: 0, y: 0, turn: 0, frames: 0, ended: false};
    let canvas = Module["canvas"] || document.getElementById("canvas");
    if (!canvas) { // a page of its own
        canvas = document.createElement("canvas");
        canvas.style.cssText = "position:fixed;left:0;top:0;width:100%;height:100%;display:block";
        document.body.appendChild(canvas);
        document.title = UTF8ToString(title);
        m.made = canvas;
    } else {
        // Without a size from the page, the size of the picture would be the size on screen, and each would follow the other.
        const before = canvas.clientWidth, was = canvas.width;
        canvas.width = was + 64;
        const loose = canvas.clientWidth !== before;
        canvas.width = was;
        if (loose) { canvas.style.width = width + "px"; canvas.style.maxWidth = "100%"; canvas.style.height = height + "px"; }
    }
    m.canvas = canvas;
    const gl = GL.createContext(canvas, {majorVersion: 2, minorVersion: 0, alpha: true, premultipliedAlpha: true, antialias: false, depth: false, stencil: false, preserveDrawingBuffer: false, powerPreference: "default", enableExtensionsByDefault: 1});
    if (!gl) return 0;
    GL.makeContextCurrent(gl);
    m.gl = gl;
    if (canvas.tabIndex < 0) canvas.tabIndex = 0;
    const old = [canvas.style.outline, canvas.style.touchAction, canvas.style.cursor];
    canvas.style.outline = "none";
    canvas.style.touchAction = "none"; // MeGUI scrolls by itself
    m.off.push(() => { [canvas.style.outline, canvas.style.touchAction, canvas.style.cursor] = old; });

    // Typing goes through a text field nobody sees, which brings on-screen keyboards, input methods and dead keys.
    const field = m.field = document.createElement("textarea");
    field.setAttribute("autocapitalize", "off"); field.setAttribute("autocomplete", "off"); field.setAttribute("autocorrect", "off"); field.setAttribute("spellcheck", "false"); field.setAttribute("aria-label", "Text");
    field.style.cssText = "position:fixed;left:0;top:0;width:1px;height:1px;padding:0;border:0;margin:0;opacity:0;font-size:16px;resize:none;overflow:hidden;pointer-events:none;outline:none";
    field.tabIndex = -1;
    (canvas.parentNode || document.body).appendChild(field);
    const HOLD = "\u200b\u200b"; // something to delete, so on-screen keyboards report it
    const refill = () => { field.value = HOLD; field.setSelectionRange(2, 2); };
    refill();

    const on = (target, name, fn, options) => { target.addEventListener(name, fn, options); m.off.push(() => target.removeEventListener(name, fn, options)); };
    const mac = /Mac|iPhone|iPad/.test(navigator.platform || "");
    const mods = (e) => (e.shiftKey ? 1 : 0) | (e.ctrlKey || (mac && e.metaKey) ? 2 : 0) | (e.altKey ? 4 : 0) | (e.metaKey && !mac ? 8 : 0);
    const place = (e) => { const r = canvas.getBoundingClientRect(); m.x = e.clientX - r.left - canvas.clientLeft; m.y = e.clientY - r.top - canvas.clientTop; };
    const ours = () => document.activeElement === canvas || document.activeElement === field;
    const wake = () => { if (m.audio && m.audio.state === "suspended") m.audio.resume(); m.used = true; };

    on(canvas, "pointermove", (e) => { place(e); _mgweb_pointer(e.pointerType === "touch" ? 1 : 0, 0, 0, m.x, m.y, mods(e)); });
    on(canvas, "pointerdown", (e) => {
        wake();
        if (e.pointerType === "touch" && !e.isPrimary) return;
        place(e);
        if (!ours()) canvas.focus({preventScroll: true});
        try { canvas.setPointerCapture(e.pointerId); } catch {}
        _mgweb_pointer(e.pointerType === "touch" ? 1 : 0, 1, [0, 2, 1, 3, 4][e.button] | 0, m.x, m.y, mods(e));
        e.preventDefault();
    });
    const up = (e) => { if (e.pointerType === "touch" && !e.isPrimary) return; place(e); wake(); _mgweb_pointer(e.pointerType === "touch" ? 1 : 0, e.type === "pointercancel" ? 3 : 2, [0, 2, 1, 3, 4][e.button] | 0, m.x, m.y, mods(e)); };
    on(canvas, "pointerup", up);
    on(canvas, "pointercancel", up);
    on(canvas, "pointerleave", (e) => { if (e.pointerType !== "touch" && !e.buttons) _mgweb_pointer(0, 4, 0, 0, 0, mods(e)); });
    on(canvas, "contextmenu", (e) => e.preventDefault());
    on(canvas, "wheel", (e) => {
        if (!_mg_wants_mouse()) return; // the page may scroll
        const k = e.deltaMode === 1 ? 1 / 3 : e.deltaMode === 2 ? 5 : 1 / 100;
        let x = e.deltaX * k, y = e.deltaY * k;
        if (e.shiftKey && !x) { x = y; y = 0; }
        _mgweb_scroll(-x, -y, mods(e));
        e.preventDefault();
    }, {passive: false});

    const NAMES = {Escape: 256, Enter: 257, Tab: 258, Backspace: 259, Insert: 260, Delete: 261, ArrowRight: 262, ArrowLeft: 263, ArrowDown: 264, ArrowUp: 265, PageUp: 266, PageDown: 267, Home: 268, End: 269, CapsLock: 280, ScrollLock: 281, NumLock: 282, PrintScreen: 283, Pause: 284};
    const CODES = {Space: 32, Quote: 39, Comma: 44, Minus: 45, Period: 46, Slash: 47, Semicolon: 59, Equal: 61, BracketLeft: 91, Backslash: 92, BracketRight: 93, Backquote: 96, NumpadDecimal: 330, NumpadDivide: 331, NumpadMultiply: 332, NumpadSubtract: 333, NumpadAdd: 334, NumpadEnter: 335, NumpadEqual: 336,
        ShiftLeft: 340, ControlLeft: 341, AltLeft: 342, MetaLeft: 343, ShiftRight: 344, ControlRight: 345, AltRight: 346, MetaRight: 347, ContextMenu: 348};
    const code = (e) => {
        if (NAMES[e.key]) return NAMES[e.key];
        if (/^[a-z]$/i.test(e.key)) return e.key.toUpperCase().charCodeAt(0); // Ctrl+Z is where the user's keyboard has it
        if (/^F[0-9]+$/.test(e.key)) return 289 + +e.key.slice(1);
        if (/^Key[A-Z]$/.test(e.code)) return e.code.charCodeAt(3);
        if (/^Digit[0-9]$/.test(e.code)) return e.code.charCodeAt(5);
        if (/^Numpad[0-9]$/.test(e.code)) return 320 + +e.code[6];
        return CODES[e.code] || 0;
    };
    const keep = (e) => /^F[0-9]+$/.test(e.key) || ((e.ctrlKey || e.metaKey) && /^[rtnwl0+=-]$/i.test(e.key)) || (e.altKey && /^Arrow(Left|Right)$/.test(e.key)); // these belong to the browser
    let deleted = false;
    const typed = (s) => { for (const c of s) _mg_input_char(c.codePointAt(0)); };
    const down = (e) => {
        wake();
        const k = code(e), b = mods(e), command = b & 2 && !(e.altKey && e.key.length === 1); // AltGr counts as Ctrl+Alt
        if (e.isComposing || e.keyCode === 229) return;
        if (command && k === 86) return; // the paste event brings the text
        if (k) _mg_input_key(k, 1, b);
        deleted = k === 259;
        if (keep(e)) return;
        if (e.key.length === 1 && !command && !(b & 8)) {
            if (e.target === field) return; // comes as an input event
            typed(e.key);
        }
        if (k !== 258 || _mgweb_tab()) e.preventDefault();
    };
    const release = (e) => { const k = code(e); if (k) _mg_input_key(k, 0, mods(e)); };
    for (const t of [canvas, field]) {
        on(t, "keydown", down);
        on(t, "keyup", release);
        on(t, "blur", (e) => { if (e.relatedTarget !== canvas && e.relatedTarget !== field) _mgweb_blur(); });
    }
    const enter = (e) => {
        if (e.isComposing) return;
        const s = field.value;
        if (e.inputType && e.inputType.startsWith("delete")) { if (!deleted) { _mg_input_key(259, 1, 0); _mg_input_key(259, 0, 0); } }
        else if (e.inputType === "insertLineBreak") { _mg_input_key(257, 1, 0); _mg_input_key(257, 0, 0); }
        else typed(s.split("\u200b").join(""));
        refill();
    };
    on(field, "input", enter);
    on(field, "compositionend", () => { typed(field.value.split("\u200b").join("")); field.value = ""; setTimeout(refill); });
    const paste = (text) => { const n = lengthBytesUTF8(text) + 1, p = _malloc(n); if (!p) return; stringToUTF8(text, p, n); _mgweb_paste(p); _free(p); };
    on(document, "paste", (e) => { if (!ours() || !e.clipboardData) return; paste(e.clipboardData.getData("text/plain")); e.preventDefault(); });

    on(canvas, "webglcontextlost", (e) => { e.preventDefault(); _mgweb_context(0); });
    on(canvas, "webglcontextrestored", () => _mgweb_context(1));
    on(window, "gamepadconnected", () => { m.pad = 1; });
    const tick = () => { m.frames++; m.raf = requestAnimationFrame(tick); };
    m.raf = requestAnimationFrame(tick);
    m.off.push(() => cancelAnimationFrame(m.raf));
    return 1;
});
EM_JS(void, web_close, (void), {
    const m = Module.megui;
    if (!m) return;
    for (const f of m.off) f();
    if (m.field) m.field.remove();
    if (m.audio) m.audio.close();
    if (m.gl) GL.deleteContext(m.gl);
    if (m.made) m.made.remove();
    Module.megui = null;
});
// Makes the picture as sharp as the screen: size = width and height in pixels, then in the units of the page.
EM_JS(void, web_size, (int* size), {
    const c = Module.megui.canvas, dpr = window.devicePixelRatio || 1, w = c.clientWidth, h = c.clientHeight;
    const pw = Math.max(0, Math.round(w * dpr)), ph = Math.max(0, Math.round(h * dpr));
    if (pw && ph && (c.width !== pw || c.height !== ph)) { c.width = pw; c.height = ph; }
    HEAP32[size >> 2] = pw; HEAP32[(size >> 2) + 1] = ph; HEAP32[(size >> 2) + 2] = w; HEAP32[(size >> 2) + 3] = h;
});
// After the browser took the graphics away: what was made with them is gone.
EM_JS(void, web_forget, (void), { for (const t of ["buffers", "textures", "framebuffers", "programs", "shaders", "vaos"]) if (GL[t]) GL[t] = [null]; });
EM_JS(void, web_cursor, (int shape), { Module.megui.canvas.style.cursor = ["default", "text", "pointer", "ew-resize", "ns-resize", "nwse-resize"][shape] || "default"; });
// Text is being edited: the hidden field takes the keyboard and sits where the text is.
EM_JS(void, web_typing, (int on), {
    const m = Module.megui, a = document.activeElement;
    if (on && a === m.canvas) {
        const r = m.canvas.getBoundingClientRect();
        m.field.style.left = Math.max(0, Math.min(innerWidth - 2, r.left + m.x)) + "px";
        m.field.style.top = Math.max(0, Math.min(innerHeight - 20, r.top + m.y)) + "px";
        m.field.focus({preventScroll: true});
    } else if (!on && a === m.field) m.canvas.focus({preventScroll: true});
});
EM_JS(void, web_copy, (const char* text), {
    const s = UTF8ToString(text), old = document.activeElement;
    const simple = () => { const t = document.createElement("textarea"); t.value = s; t.style.cssText = "position:fixed;opacity:0"; document.body.appendChild(t); t.select(); try { document.execCommand("copy"); } catch {} t.remove(); if (old) old.focus({preventScroll: true}); };
    if (navigator.clipboard && navigator.clipboard.writeText) navigator.clipboard.writeText(s).catch(simple); else simple();
});
EM_JS(unsigned, web_gamepad, (float* stick), {
    const m = Module.megui;
    let bits = 0, x = 0, y = 0;
    if (m.pads && m.pad && document.hasFocus()) for (const p of navigator.getGamepads()) {
        if (!p || p.mapping !== "standard") continue;
        [0, 1, 12, 13, 14, 15, 5, 4].forEach((b, i) => { if (p.buttons[b] && p.buttons[b].pressed) bits |= 1 << i; }); // in the order of mg_pad_button
        if (Math.abs(p.axes[0]) > Math.abs(x)) x = p.axes[0];
        if (Math.abs(p.axes[1]) > Math.abs(y)) y = p.axes[1];
    }
    HEAPF32[stick >> 2] = x; HEAPF32[(stick >> 2) + 1] = y;
    return bits;
});
// Changes when the browser had a chance to do its own work.
EM_JS(int, web_turn, (void), { const m = Module.megui; if (!m.waiting) { m.waiting = true; m.turn++; setTimeout(() => { m.waiting = false; }); } return m.turn; });
EM_JS(int, web_frames, (void), { return Module.megui.frames; });
EM_JS(void, web_offer, (const char* path), { // a file of the program, as a download
    const p = UTF8ToString(path), a = document.createElement("a");
    a.href = URL.createObjectURL(new Blob([FS.readFile(p)]));
    a.download = p.split("/").pop();
    a.click();
    setTimeout(() => URL.revokeObjectURL(a.href), 10000);
});
// Small files such as settings live in the storage of the site.
EM_JS(void, web_store, (const char* path), {
    if (typeof localStorage === "undefined") return;
    const p = UTF8ToString(path);
    try { const b = FS.readFile(p); let s = ""; for (const x of b) s += String.fromCharCode(x); localStorage.setItem("megui:" + p, s); } catch (e) { console.warn("MeGUI: " + p + " could not be kept: " + e); }
});
EM_JS(int, web_fetch, (const char* path), {
    const p = UTF8ToString(path);
    try {
        const s = localStorage.getItem("megui:" + p);
        if (s === null) return 0;
        const at = p.lastIndexOf("/");
        if (at > 0) FS.mkdirTree(p.slice(0, at));
        FS.writeFile(p, Uint8Array.from(s, (c) => c.charCodeAt(0)));
        return 1;
    } catch { return 0; }
});

static bool opened = false, closing = false, lost = false, driven = false;
static unsigned appFlags = 0;
static double last = 0;
static int curCursor = -1, turn = 0, same = 0;
// A finger scrolls when it moves up or down first, and is a mouse otherwise.
static struct { int state = 0; float x = 0, y = 0, py = 0, speed = 0; double at = 0, moved = 0; bool release = false; } finger; // state: 1 down, 2 scrolls, 3 is a mouse
constexpr float WHEEL = 64; // pixels of one step, see scroll_begin

static bool editing() { return g && g->edit.id && g->focus == g->edit.id; }
static void finger_press() { mg_input_mouse(finger.x, finger.y); mg_input_button(0, 1); }

extern "C" {
EMSCRIPTEN_KEEPALIVE void mgweb_pointer(int touch, int what, int button, float x, float y, int mods) { // what: 0 move, 1 down, 2 up, 3 cancel, 4 leave
    if (!g) return;
    g->mods = mods;
    if (what == 4) { if (!g->down[0]) mg_input_mouse(-1e6f, -1e6f); return; }
    if (!touch) {
        mg_input_mouse(x, y);
        if (what) mg_input_button(button, what == 1);
        return;
    }
    const double now = emscripten_get_now();
    auto& f = finger;
    if (what == 1) { f = {}; f.state = 1; f.x = x; f.y = f.py = y; f.at = f.moved = now; mg_input_mouse(x, y); return; }
    if (!f.state) return;
    if (what == 0) {
        if (f.state == 1 && fabsf(x - f.x) + fabsf(y - f.y) > 9) {
            const bool scroll = fabsf(y - f.y) > 1.2f * fabsf(x - f.x);
            f.state = scroll ? 2 : 3;
            if (!scroll) finger_press();
        }
        if (f.state == 2) {
            const float d = y - f.py;
            f.speed = lerpf(f.speed, d / (float)std::max(1., now - f.moved), .4f);
            mg_input_scroll(0, d / WHEEL / g->zoom);
        } else if (f.state == 3) mg_input_mouse(x, y);
        f.py = y; f.moved = now;
        return;
    }
    if (f.state == 1 && what == 2) { finger_press(); f.release = true; }     // a tap: let go in the next frame
    else if (f.state == 3) { mg_input_mouse(x, y); f.release = true; }
    if (f.state != 2 || now - f.moved > 60) f.speed = 0;
    f.state = 0;
}
EMSCRIPTEN_KEEPALIVE void mgweb_scroll(float x, float y, int mods) { if (g) { g->mods = mods; finger.speed = 0; mg_input_scroll(x, y); } }
EMSCRIPTEN_KEEPALIVE void mgweb_blur(void) { if (!g) return; g->mods = 0; for (int i = 0; i < 5; i++) if (g->down[i]) mg_input_button(i, 0); }
EMSCRIPTEN_KEEPALIVE void mgweb_paste(const char* s) { if (!g) return; g->clip = s; mg_input_key(86, 1, 2); mg_input_key(86, 0, 2); }
// Tab moves through the controls. With nothing to move through, it goes on in the page.
EMSCRIPTEN_KEEPALIVE int mgweb_tab(void) { return g && !g->focusOrder.empty(); }
EMSCRIPTEN_KEEPALIVE void mgweb_context(int back) {
    if (!g) return;
    lost = !back;
    if (!back) return;
    web_forget();
    g->rd->shutdown();
    if (!gl_init(nullptr, g_error)) { closing = true; return; }
    g->atlas.dirty0 = 0; g->atlas.dirty1 = Atlas::SIZE;
}

int mg_app_open(const char* title, int w, int h, unsigned flags) {
    if (opened || g) { g_error = "MeGUI is already running"; return 0; }
    g_error.clear();
    if (!web_open(title ? title : "MeGUI", std::max(64, w), std::max(64, h), !(flags & MG_APP_NO_GAMEPAD))) { web_close(); g_error = "This browser has no WebGL 2"; return 0; }
    if (!create([](const char*) -> void* { return nullptr; }, false)) { const std::string e = g_error; web_close(); g_error = e; return 0; }
    sound_quiet((flags & MG_APP_HIDDEN) != 0);
    g->page = true;
    mg_clipboard_hooks(nullptr, [](const char* s) { web_copy(s); });
    appFlags = flags;
    opened = true;
    closing = lost = driven = false;
    curCursor = -1; turn = same = 0;
    finger = {};
    last = emscripten_get_now();
    return 1;
}
int mg_form_open(const char* form) {
    float w, h;
    if (!mg_form_size(form, &w, &h)) { g_error = "There is no form with this name"; return 0; }
    return mg_app_open(mg_form_title(form), (int)w, (int)h, MG_APP_BORDERLESS | MG_APP_TRANSPARENT);
}
int mg_app_begin(void) {
    if (!opened || !g || closing) return 0;
    if (!driven) {
        // A plain loop never lets the browser draw, except when the program was built with -sASYNCIFY.
        if (emscripten_has_asyncify() == 1) { for (const int f = web_frames(); web_frames() == f;) emscripten_sleep(1); }
        else if (const int t = web_turn(); t != turn) { turn = t; same = 0; }
        else if (++same > 200) {
            emscripten_log(EM_LOG_ERROR, "MeGUI: this loop never returns to the browser. Use mg_app_run or megui::run, or build with -sASYNCIFY.");
            return 0;
        }
    }
    int size[4];
    web_size(size);
    const double now = emscripten_get_now();
    const float dt = (float)std::min(1., (now - last) / 1000);
    last = now;
    auto& f = finger;
    if (f.state == 1 && now - f.at > 220) { f.state = 3; finger_press(); } // held still: like a mouse button
    if (!f.state && fabsf(f.speed) > .02f) { mg_input_scroll(0, f.speed * dt * 1000 / WHEEL / g->zoom); f.speed *= powf(.05f, dt); }
    float stick[2];
    const unsigned pad = web_gamepad(stick);
    if (!(appFlags & MG_APP_NO_GAMEPAD)) mg_input_gamepad(pad, stick[0], stick[1]);
    const float lw = (float)std::max(1, size[2]), lh = (float)std::max(1, size[3]);
    frame_begin(lw, lh, size[2] > 0 ? (float)size[0] / lw : 1, dt);
    g->fbw = size[0]; g->fbh = size[1];
    return 1;
}
void mg_app_end(void) {
    if (!opened || !g) return;
    const bool show = !lost && g->fbw > 0 && g->fbh > 0;
    if (show) {
        const Col bg = appFlags & MG_APP_TRANSPARENT ? Col{0, 0, 0, 0} : g->th.c[MG_COL_BACKGROUND];
        gl_clear(bg.r, bg.g, bg.b, bg.a);
    } else g->fbw = g->fbh = 0;
    frame_end();
    if (show && !g->shot.empty()) {
        const std::string path = g->shot;
        if (mg::save_shot()) web_offer(path.c_str()); else g_error = "The screenshot could not be written";
    }
    if (g->cursor != curCursor) web_cursor(curCursor = g->cursor);
    web_typing(editing());
    if (finger.release) {
        if (g->down[0] && !g->pressed[0]) { mg_input_button(0, 0); finger.release = false; }
        else if (!g->down[0]) finger.release = false;
    }
    if (g->wantClose) closing = true;
    g->wantOsMove = g->wantMinimize = g->wantClose = false;
    g->wantOsEdge = 0;
}
void mg_app_quit(void) { closing = true; }
void mg_app_close(void) {
    if (!opened) return;
    destroy();
    web_close();
    opened = false;
}
void* mg_app_handle(void) { return nullptr; }

static mg_frame_fn runFrame = nullptr;
void mg_app_run(mg_frame_fn frame, void* user) {
    if (!opened || !frame) return;
    driven = true;
    runFrame = frame;
    emscripten_set_main_loop_arg([](void* u) {
        if (mg_app_begin()) { runFrame(u); mg_app_end(); return; }
        emscripten_cancel_main_loop();
        mg_app_close();
    }, user, 0, 1);
}
}

namespace mg {
void web_keep(const char* path) { web_store(path); }
bool web_restore(const char* path) { return web_fetch(path) != 0; }
}
#else
namespace mg { extern const int not_a_browser; const int not_a_browser = 1; } // an empty file would be a warning
#endif
