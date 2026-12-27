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
    return fopen(path, mode);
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
