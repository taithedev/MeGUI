// Opens files by UTF-8 path. Separate from the rest because windows.h defines many short names.
#include "form.h"
#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <commdlg.h>
#else
#include <cstdlib>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

namespace mg {

FILE* open_file(const char* path, const char* mode) {
    if (!path || !*path) return nullptr;
#if defined(_WIN32)
    FILE* f = nullptr;
    int n = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path, -1, nullptr, 0);
    if (n <= 0) return fopen_s(&f, path, mode) ? nullptr : f; // not UTF-8, so it is in the system encoding
    std::vector<wchar_t> wide((size_t)n);
    MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path, -1, wide.data(), n);
    wchar_t m[4] = {};
    for (int i = 0; i < 3 && mode[i]; i++) m[i] = (wchar_t)mode[i];
    return _wfopen_s(&f, wide.data(), m) ? nullptr : f;
#else
#if defined(__EMSCRIPTEN__)
    if (*mode == 'r') { if (FILE* f = fopen(path, mode)) return f; if (!web_restore(path)) return nullptr; }
#endif
    return fopen(path, mode);
#endif
}

void keep_file(const char* path) {
#if defined(__EMSCRIPTEN__)
    web_keep(path);
#else
    (void)path;
#endif
}

// A name for a file or folder: nothing that leads elsewhere or that a system does not allow.
static std::string plain_name(const char* s) {
    std::string o;
    for (; s && *s && o.size() < 100; s++) o += (unsigned char)*s < 32 || strchr("\\/:*?\"<>|", *s) ? '_' : *s;
    while (!o.empty() && (o.back() == '.' || o.back() == ' ')) o.pop_back();
    return o.empty() ? "megui" : o;
}
bool resource_read(const char* name, std::string& out) {
#if defined(_WIN32)
    std::wstring w = L"F_"; // names of resources are plain, so the rest is written as _C3. nuget/MeGUI.Cpp.targets does the same
    for (const char* c = name; *c; c++) {
        const unsigned char u = (unsigned char)*c;
        if (isalnum(u) || strchr("-_.~'", u)) { w += (wchar_t)u; continue; }
        const char* const HEX = "0123456789ABCDEF";
        w += L'_'; w += (wchar_t)HEX[u >> 4]; w += (wchar_t)HEX[u & 15];
    }
    HRSRC r = FindResourceW(nullptr, w.c_str(), L"MEGUI");
    HGLOBAL m = r ? LoadResource(nullptr, r) : nullptr;
    const void* p = m ? LockResource(m) : nullptr;
    if (!p) return false;
    out.assign((const char*)p, SizeofResource(nullptr, r));
    while (!out.empty() && !out.back()) out.pop_back();
    if (out.compare(0, 3, "\xEF\xBB\xBF") == 0) out.erase(0, 3);
    return true;
#else
    (void)name; (void)out;
    return false;
#endif
}
std::string program_beside(const char* name) {
    std::string me;
#if defined(_WIN32)
    wchar_t w[2048] = {};
    char b[6144] = {};
    if (GetModuleFileNameW(nullptr, w, 2047) && WideCharToMultiByte(CP_UTF8, 0, w, -1, b, sizeof b, nullptr, nullptr) > 0) me = b;
    const char* const END = ".exe";
#else
    const char* const END = "";
#if defined(__linux__) && !defined(__EMSCRIPTEN__)
    char b[4096] = {};
    if (readlink("/proc/self/exe", b, sizeof b - 1) > 0) me = b;
#endif
#endif
    const size_t p = me.find_last_of("/\\");
    if (p == me.npos) return name;
    const std::string there = me.substr(0, p + 1) + name + END;
    if (FILE* f = open_file(there.c_str(), "rb")) { fclose(f); return there; }
    return name;
}
std::string user_file(const char* app, const char* name) {
    const std::string a = plain_name(app), n = plain_name(name);
#if defined(_WIN32)
    wchar_t dir[32768];
    const DWORD len = GetEnvironmentVariableW(L"APPDATA", dir, 32768);
    if (!len || len >= 32768) return n;
    std::wstring wide(dir, len), sub((size_t)MultiByteToWideChar(CP_UTF8, 0, a.c_str(), -1, nullptr, 0), 0);
    MultiByteToWideChar(CP_UTF8, 0, a.c_str(), -1, &sub[0], (int)sub.size());
    sub.resize(sub.size() - 1); // without the end mark
    wide += L"\\" + sub;
    CreateDirectoryW(wide.c_str(), nullptr);
    std::string out((size_t)WideCharToMultiByte(CP_UTF8, 0, wide.c_str(), -1, nullptr, 0, nullptr, nullptr), 0);
    WideCharToMultiByte(CP_UTF8, 0, wide.c_str(), -1, &out[0], (int)out.size(), nullptr, nullptr);
    out.resize(out.size() - 1);
    return out + "\\" + n;
#elif defined(__EMSCRIPTEN__)
    return a + "-" + n; // the page is the folder
#else
    const char* home = getenv("HOME");
#if defined(__APPLE__)
    if (!home || !*home) return n;
    std::string dir = std::string(home) + "/Library/Application Support";
#else
    const char* config = getenv("XDG_CONFIG_HOME");
    if ((!config || *config != '/') && (!home || !*home)) return n;
    std::string dir = config && *config == '/' ? std::string(config) : std::string(home) + "/.config";
    mkdir(dir.c_str(), 0700);
#endif
    dir += "/" + a;
    mkdir(dir.c_str(), 0755);
    return dir + "/" + n;
#endif
}

bool open_link(const std::string& s) {
    if (s.size() > 2000 || (s.compare(0, 8, "https://") && s.compare(0, 7, "http://"))) return false;
    for (char c : s) if ((unsigned char)c <= 32 || (unsigned char)c > 126 || strchr("\"'`<>|\\^", c)) return false;
#if defined(_WIN32)
    using Fn = HINSTANCE(WINAPI*)(HWND, LPCWSTR, LPCWSTR, LPCWSTR, LPCWSTR, INT);
    HMODULE lib = LoadLibraryExW(L"shell32.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    auto open = lib ? reinterpret_cast<Fn>(reinterpret_cast<void*>(GetProcAddress(lib, "ShellExecuteW"))) : nullptr;
    const std::wstring w(s.begin(), s.end());
    return open && reinterpret_cast<INT_PTR>(open(nullptr, L"open", w.c_str(), nullptr, nullptr, SW_SHOWNORMAL)) > 32;
#elif defined(__EMSCRIPTEN__)
    return false;
#else
    const pid_t p = fork();
    if (p == 0) {
        if (fork() == 0) {
#if defined(__APPLE__)
            execlp("open", "open", s.c_str(), (char*)nullptr);
#else
            execlp("xdg-open", "xdg-open", s.c_str(), (char*)nullptr);
#endif
        }
        _exit(0);
    }
    if (p > 0) waitpid(p, nullptr, 0);
    return p > 0;
#endif
}

bool has_file_dialog() {
#if defined(_WIN32)
    return GetActiveWindow() != nullptr;
#else
    return false;
#endif
}
std::string file_dialog(bool save, const char* name, const char* ext) {
#if defined(_WIN32)
    using Fn = BOOL(WINAPI*)(LPOPENFILENAMEW);
    HMODULE lib = LoadLibraryExW(L"comdlg32.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!lib) return "";
    std::string out;
    if (auto ask = reinterpret_cast<Fn>(reinterpret_cast<void*>(GetProcAddress(lib, save ? "GetSaveFileNameW" : "GetOpenFileNameW")))) {
        std::wstring filter, e(ext, ext + strlen(ext)), n(name, name + strlen(name));
        filter = n + L" (*." + e + L")" + L'\0' + L"*." + e + L'\0' + L"All files" + L'\0' + L"*.*" + L'\0';
        wchar_t file[2048] = {};
        OPENFILENAMEW o = {};
        o.lStructSize = sizeof o;
        o.hwndOwner = GetActiveWindow();
        o.lpstrFilter = filter.c_str(); o.lpstrFile = file; o.nMaxFile = 2048; o.lpstrDefExt = e.c_str();
        o.Flags = OFN_EXPLORER | OFN_NOCHANGEDIR | OFN_HIDEREADONLY | (save ? OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST : OFN_FILEMUSTEXIST);
        if (ask(&o)) {
            char b[6144];
            if (WideCharToMultiByte(CP_UTF8, 0, file, -1, b, sizeof b, nullptr, nullptr) > 0) out = b;
        }
    }
    FreeLibrary(lib);
    return out;
#else
    (void)save; (void)name; (void)ext;
    return "";
#endif
}

} // namespace mg

extern "C" int mg_open_link(const char* address) { return address && mg::open_link(address); }
extern "C" const char* mg_user_file(const char* app, const char* name) {
    static std::string out;
    out = mg::user_file(app, name);
    return out.c_str();
}
