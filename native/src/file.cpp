// Opens files by UTF-8 path. Separate from the rest because windows.h defines many short names.
#include "internal.h"
#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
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

} // namespace mg
