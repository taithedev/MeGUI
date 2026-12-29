// The MeGUI designer. Inside Visual Studio (visualstudio/) it has everything MeGUI Hub has. On its own, use the Hub: it also has the timeline (hub.cpp, which includes this file).
//   megui_designer [form.megui] [--project <file>]
// With --project, an editor such as Unity runs beside it. It gets a line in that file for each thing it should do: "scripts <form>" or "function <control> <form>", with tabs between.
#include <megui.hpp>
#include <cstdio>
#include <string>
#include <vector>
namespace ui = megui;
#ifdef MEGUI_CREATOR // examples/hub.cpp
static const char* const APP = "MeGUI Hub";
static const unsigned MORE = MG_DESIGNER_HUB;
#else
static const char* const APP = "MeGUI Designer";
static const unsigned MORE = 0;
#endif

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#include <shellapi.h>
#include <fcntl.h>
#include <io.h>
#include <mutex>
#include <thread>

// Inside an editor such as Visual Studio:  megui_designer --inside <window>
// The editor has the file. Each line it writes here is "name ...", "text ..." (the form) or "theme ...". Lines from here: "ready", "text ...",
// "code ..." (it is a program, and this is the form in it), "bad ..." (it is no form), "function <control>\n<what it gives>\n<its label>", "scripts", "save", "focus" and "key ..." (a key that belongs to the editor). Line breaks are written as \n.
namespace {
HWND window, parent;
WNDPROC before;
std::mutex lock;
std::vector<std::string> lines;
bool closed = false, active = false;

void say(const std::string& s) {
    std::string o;
    for (char c : s) if (c == '\n') o += "\\n"; else if (c == '\\') o += "\\\\"; else if (c != '\r') o += c;
    std::fprintf(stdout, "%s\n", o.c_str());
    std::fflush(stdout);
}
std::string plain(const std::string& s) {
    std::string o;
    for (size_t i = 0; i < s.size(); i++) if (s[i] == '\\' && i + 1 < s.size()) { i++; o += s[i] == 'n' ? '\n' : s[i]; } else if (s[i] != '\r') o += s[i];
    return o;
}
void listen() {
    std::string l;
    for (int c; (c = std::fgetc(stdin)) != EOF;) {
        if (c != '\n') { l += (char)c; continue; }
        { std::lock_guard<std::mutex> g(lock); lines.push_back(l); }
        l.clear();
        PostMessageW(window, WM_NULL, 0, 0);
    }
    { std::lock_guard<std::mutex> g(lock); closed = true; }
    PostMessageW(window, WM_NULL, 0, 0);
}
LRESULT CALLBACK on_message(HWND w, UINT m, WPARAM a, LPARAM b) {
    if ((m == WM_LBUTTONDOWN || m == WM_RBUTTONDOWN || m == WM_MBUTTONDOWN) && GetFocus() != w) SetFocus(w); // a window inside another one gets no focus by itself
    if (m == WM_MOUSEACTIVATE) return MA_ACTIVATE; // the first click counts too
    if (m == WM_KILLFOCUS && (GetCapture() == w || GetKeyState(VK_LBUTTON) < 0)) return 0; // the editor moves the focus around during a click and gives it back: the click goes on
    if (m == WM_LBUTTONUP || m == WM_RBUTTONUP) { const LRESULT r = CallWindowProcW(before, w, m, a, b); if (!active) { active = true; say("focus"); } return r; } // the editor marks its tab only after the click
    if (m == WM_KILLFOCUS) active = false;
    if (m == WM_KEYDOWN && (a == VK_F5 || (a == 'B' && GetKeyState(VK_CONTROL) < 0 && GetKeyState(VK_SHIFT) < 0)))
        say("key " + std::to_string((int)a) + (GetKeyState(VK_CONTROL) < 0 ? " ctrl" : "") + (GetKeyState(VK_SHIFT) < 0 ? " shift" : ""));
    return CallWindowProcW(before, w, m, a, b);
}
int inside(const char* where) {
    _setmode(_fileno(stdin), _O_BINARY);
    mg_pro_find();
    std::string id = "form";
    parent = (HWND)(intptr_t)std::strtoll(where, nullptr, 10);
    if (!IsWindow(parent)) return 2;
    RECT r;
    GetClientRect(parent, &r);
    if (!mg_app_open("MeGUI Designer", 800, 600, MG_APP_LATER | MG_APP_SINGLE_WINDOW | MG_APP_POWER_SAVE | MG_APP_NO_GAMEPAD)) { say(std::string("bad ") + mg_error()); return 1; }
    EnumThreadWindows(GetCurrentThreadId(), [](HWND w, LPARAM) -> BOOL { wchar_t c[32] = {}; GetClassNameW(w, c, 32); wchar_t t[32] = {}; GetWindowTextW(w, t, 32); if (!wcsncmp(c, L"GLFW", 4) && !wcscmp(t, L"MeGUI Designer")) window = w; return !window; }, 0);
    if (!window) return 3;
    SetWindowLongPtrW(window, GWL_STYLE, WS_CHILD | WS_CLIPSIBLINGS | WS_CLIPCHILDREN);
    SetWindowLongPtrW(window, GWL_EXSTYLE, 0);
    if (!SetParent(window, parent)) { say("bad The editor's window cannot be used"); return 4; }
    SetWindowPos(window, nullptr, 0, 0, r.right, r.bottom, SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
    before = (WNDPROC)SetWindowLongPtrW(window, GWLP_WNDPROC, (LONG_PTR)on_message);
    ShowWindow(window, SW_SHOWNA);
    std::thread(listen).detach();
    say("ready " + std::to_string((long long)(intptr_t)window));
    std::string last;
    bool shown = false;
    while (mg_app_begin()) {
        std::vector<std::string> todo;
        bool stop;
        { std::lock_guard<std::mutex> g(lock); todo.swap(lines); stop = closed; }
        if (stop || !IsWindow(parent)) break;
        for (auto& l : todo) {
            if (l.compare(0, 5, "name ") == 0) id = plain(l.substr(5));
            else if (l.compare(0, 5, "text ") == 0) {
                std::string t = plain(l.substr(5));
                if (t.find_first_not_of(" \t\n") == t.npos) t = std::string("megui form 1\nform title=\"") + id + "\" size=420,300\n"; // a new file is empty
                if (mg_form_parse(id.c_str(), t.c_str())) { shown = true; last = mg_form_source(id.c_str()); }
                else {
                    const std::string why = mg_error();
                    const size_t first = t.find_first_not_of(" \t\n");
                    const bool broken = t.compare(first, 11, "megui form ") == 0 || t.compare(first, 14, "megui project ") == 0; // a form with a mistake: nothing is guessed
                    shown = false;
                    if (!broken && mg_form_from_code("taken", t.c_str())) say(std::string("code ") + mg_form_source("taken"));
                    else say((broken ? "bad " : "none ") + why);
                }
            } else if (l.compare(0, 6, "theme ") == 0) mg_theme(plain(l.substr(6)).c_str());
        }
        if (shown) {
            if (mg_designer(id.c_str(), MG_WINDOW_FILL | MG_DESIGNER_INSIDE | MG_DESIGNER_CREATOR | MG_DESIGNER_SCRIPTS)) say("save");
            const std::string wish = mg_designer_wish(id.c_str());
            if (wish.compare(0, 9, "function ") == 0) { std::string who = wish.substr(9); if (!*mg_form_gives(id.c_str(), who.c_str())) who = who.substr(who.find_last_of('/') + 1); say(wish + "\n" + mg_form_gives(id.c_str(), who.c_str()) + "\n" + mg_form_text(id.c_str(), who.c_str())); }
            else if (!wish.empty()) say(wish);
            const std::string now = mg_form_source(id.c_str());
            if (now != last) { last = now; say("text " + now); }
        }
        mg_app_end();
    }
    mg_app_close();
    std::fflush(stdout);
    ExitProcess(0); // the other thread still waits for a line
}
} // namespace
#endif

int main(int argc, char** argv) {
#ifdef _WIN32
    if (argc > 2 && std::string(argv[1]) == "--inside") return inside(argv[2]);
#endif
    std::vector<std::string> args(argv, argv + argc);
#ifdef _WIN32
    if (LPWSTR* wide = CommandLineToArgvW(GetCommandLineW(), &argc)) { // file names in any language
        args.assign((size_t)argc, "");
        for (int i = 0; i < argc; i++) { char b[4096] = {}; WideCharToMultiByte(CP_UTF8, 0, wide[i], -1, b, sizeof b - 1, nullptr, nullptr); args[(size_t)i] = b; }
        LocalFree(wide);
    }
#endif
    mg_pro_find();
#ifdef MEGUI_CREATOR
    mg_update(); // looks once for a newer Hub
#endif
    const std::string path = args.size() > 1 ? args[1] : "", project = args.size() > 3 && args[2] == "--project" ? args[3] : "";
    if (!path.empty() && !mg_form_load("form", path.c_str())) std::fprintf(stderr, "%s\n", mg_error());
    const size_t at = path.find_last_of("/\\") + 1; // 0 without a folder
    const std::string title = path.empty() ? APP : path.substr(at) + " - " + APP;
    return ui::run(title.c_str(), 1280, 820, [&] {
        mg_designer("form", MG_WINDOW_FILL | MORE | (project.empty() ? 0u : (unsigned)MG_DESIGNER_SCRIPTS));
        std::string wish = mg_designer_wish("form");
        if (wish.empty() || project.empty()) return;
        const size_t space = wish.find(' ');
        if (space != wish.npos) wish[space] = '\t';
#ifdef _WIN32
        wchar_t wide[4096] = {};
        MultiByteToWideChar(CP_UTF8, 0, project.c_str(), -1, wide, 4095);
        FILE* f = nullptr;
        if (_wfopen_s(&f, wide, L"ab")) f = nullptr;
#else
        FILE* f = std::fopen(project.c_str(), "ab");
#endif
        if (f) { std::fprintf(f, "%s\t%s\n", wish.c_str(), mg_form_get("form", "", "path")); std::fclose(f); mg_notify(MG_SUCCESS, "Scripts", "Look at your editor.", 3); }
    });
}
