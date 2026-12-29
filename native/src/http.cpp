// One question over HTTPS, with what the system has for it: WinHTTP, or libcurl. Both are loaded when they are needed, so programs that never ask do not depend on them.
#include "form.h"
#include <atomic>
#include <mutex>
#include <thread>
#if defined(_WIN32)
#define NOMINMAX
#include <windows.h>
#include <winhttp.h>
#elif !defined(__EMSCRIPTEN__) && !defined(__ANDROID__)
#include <dlfcn.h>
#endif

namespace mg {

static const size_t MOST = 4u << 20;

static bool may_ask(const std::string& url) { // plain HTTP only on this computer and in the own network
    if (url.compare(0, 8, "https://") == 0) return true;
    if (url.compare(0, 7, "http://") != 0) return false;
    const std::string host = url.substr(7, url.find_first_of(":/", 7) - 7);
    return host == "localhost" || host.compare(0, 4, "127.") == 0 || host.compare(0, 8, "192.168.") == 0 || host.compare(0, 3, "10.") == 0;
}

#if defined(_WIN32)

static std::wstring wide(const std::string& s) { std::wstring w((size_t)MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0), 0); MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), w.data(), (int)w.size()); return w; }
Reply http(const char* method, const std::string& url, const std::string& body, const std::string& secret, const std::vector<std::string>& heads, int seconds) {
    Reply r;
    r.error = "That address does not work. It has to start with https://";
    if (!may_ask(url)) return r;
    static const HMODULE lib = LoadLibraryExW(L"winhttp.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!lib) return r;
#define FN(name) const auto name = reinterpret_cast<decltype(&::name)>(reinterpret_cast<void*>(GetProcAddress(lib, #name)))
    FN(WinHttpCrackUrl); FN(WinHttpOpen); FN(WinHttpSetTimeouts); FN(WinHttpConnect); FN(WinHttpOpenRequest); FN(WinHttpSendRequest); FN(WinHttpReceiveResponse); FN(WinHttpQueryHeaders); FN(WinHttpReadData); FN(WinHttpCloseHandle); FN(WinHttpSetOption);
#undef FN
    const std::wstring w = wide(url), verb = wide(method);
    URL_COMPONENTS u = {};
    u.dwStructSize = sizeof u;
    u.dwHostNameLength = u.dwUrlPathLength = u.dwExtraInfoLength = (DWORD)-1;
    if (!WinHttpCrackUrl(w.c_str(), 0, 0, &u)) return r;
    const std::wstring host(u.lpszHostName, u.dwHostNameLength), path = std::wstring(u.lpszUrlPath, u.dwUrlPathLength) + std::wstring(u.lpszExtraInfo, u.dwExtraInfoLength);
    std::wstring head = L"Accept: application/json\r\n";
    if (!body.empty()) head += L"Content-Type: application/json\r\n";
    if (!secret.empty()) head += L"Authorization: Bearer " + wide(secret) + L"\r\n";
    for (auto& q : heads) if (q.find_first_of("\r\n") == q.npos) head += wide(q) + L"\r\n";
    r.error = heads.empty() && seconds == 15 ? "The marketplace does not answer" : "No answer came";
    const HINTERNET all = WinHttpOpen(L"MeGUI", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, nullptr, nullptr, 0);
    const HINTERNET to = all && WinHttpSetTimeouts(all, 8000, 8000, 15000, seconds * 1000) ? WinHttpConnect(all, host.c_str(), u.nPort, 0) : nullptr;
    const HINTERNET q = to ? WinHttpOpenRequest(to, verb.c_str(), path.empty() ? L"/" : path.c_str(), nullptr, nullptr, nullptr, u.nScheme == INTERNET_SCHEME_HTTPS ? WINHTTP_FLAG_SECURE : 0) : nullptr;
    DWORD never = WINHTTP_OPTION_REDIRECT_POLICY_NEVER;
    if (q && WinHttpSetOption(q, WINHTTP_OPTION_REDIRECT_POLICY, &never, sizeof never) && WinHttpSendRequest(q, head.c_str(), (DWORD)head.size(), body.empty() ? nullptr : (void*)body.data(), (DWORD)body.size(), (DWORD)body.size(), 0) && WinHttpReceiveResponse(q, nullptr)) {
        DWORD status = 0, size = sizeof status, got = 0;
        WinHttpQueryHeaders(q, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, nullptr, &status, &size, nullptr);
        char b[8192];
        bool whole = true;
        while ((whole = WinHttpReadData(q, b, sizeof b, &got) != 0) && got && r.body.size() <= MOST) r.body.append(b, got);
        if (whole && r.body.size() <= MOST) { r.status = (int)status; r.error.clear(); }
    }
    if (q) WinHttpCloseHandle(q);
    if (to) WinHttpCloseHandle(to);
    if (all) WinHttpCloseHandle(all);
    return r;
}

#elif !defined(__EMSCRIPTEN__) && !defined(__ANDROID__)

static size_t take(char* p, size_t one, size_t n, void* to) { std::string& s = *(std::string*)to; if (s.size() + one * n > MOST) return 0; s.append(p, one * n); return one * n; }
Reply http(const char* method, const std::string& url, const std::string& body, const std::string& secret, const std::vector<std::string>& heads, int seconds) {
    Reply r;
    r.error = "That address does not work. It has to start with https://";
    if (!may_ask(url)) return r;
    static void* const lib = [] { void* l = nullptr; for (const char* n : {"libcurl.so.4", "libcurl-gnutls.so.4", "libcurl.4.dylib", "/usr/lib/libcurl.4.dylib", "libcurl.so"}) if (!l) l = dlopen(n, RTLD_NOW | RTLD_LOCAL); return l; }();
    r.error = "libcurl is needed for this. It is in the package libcurl4";
    if (!lib) return r;
    const auto begin = (int (*)(long))dlsym(lib, "curl_global_init");
    const auto init = (void* (*)())dlsym(lib, "curl_easy_init");
    const auto set = (int (*)(void*, int, ...))dlsym(lib, "curl_easy_setopt");
    const auto go = (int (*)(void*))dlsym(lib, "curl_easy_perform");
    const auto info = (int (*)(void*, int, ...))dlsym(lib, "curl_easy_getinfo");
    const auto end = (void (*)(void*))dlsym(lib, "curl_easy_cleanup");
    const auto add = (void* (*)(void*, const char*))dlsym(lib, "curl_slist_append");
    const auto drop = (void (*)(void*))dlsym(lib, "curl_slist_free_all");
    if (!begin || !init || !set || !go || !info || !end || !add || !drop) return r;
    static const int ready = begin(3);
    void* c = ready ? nullptr : init();
    if (!c) return r;
    // numbers of the options as in curl.h; they never change
    set(c, 10002, url.c_str()); set(c, 10036, method); set(c, 20011, take); set(c, 10001, &r.body); set(c, 99, 1L); set(c, 13, (long)seconds + 10); set(c, 78, 8L); set(c, 181, 3L); set(c, 10018, "MeGUI");
    void* list = add(nullptr, "Accept: application/json");
    if (!body.empty()) { list = add(list, "Content-Type: application/json"); set(c, 60, (long)body.size()); set(c, 10015, body.c_str()); }
    if (!secret.empty()) list = add(list, ("Authorization: Bearer " + secret).c_str());
    for (auto& q : heads) if (q.find_first_of("\r\n") == q.npos) list = add(list, q.c_str());
    set(c, 10023, list);
    long status = 0;
    r.error = heads.empty() && seconds == 15 ? "The marketplace does not answer" : "No answer came";
    if (go(c) == 0 && info(c, 0x200002, &status) == 0) { r.status = (int)status; r.error.clear(); }
    drop(list);
    end(c);
    return r;
}

#else

Reply http(const char*, const std::string&, const std::string&, const std::string&, const std::vector<std::string>&, int) { Reply r; (void)may_ask; (void)MOST; r.error = "This does not work here"; return r; }

#endif

} // namespace mg

// ---- a newer version ------------------------------------------------------------------------------------
namespace mg {
bool version_newer(const std::string& a, const std::string& b) { // a comes after b
    const char *p = a.c_str(), *q = b.c_str();
    for (int k = 0; k < 3; k++) {
        char *e, *u;
        const long x = strtol(p, &e, 10), y = strtol(q, &u, 10);
        if (x != y) return x > y;
        p = *e == '.' ? e + 1 : e; q = *u == '.' ? u + 1 : u;
    }
    return false;
}
std::string version_in(const std::string& reply) { // "tag_name": "v1.14.0", and nothing else than numbers and dots
    size_t p = reply.find("\"tag_name\"");
    if (p == reply.npos || (p = reply.find(':', p)) == reply.npos || (p = reply.find('"', p)) == reply.npos) return "";
    if (reply[++p] == 'v') p++;
    const size_t e = reply.find_first_not_of("0123456789.", p);
    return e == reply.npos || reply[e] != '"' || e == p || e - p > 20 ? "" : reply.substr(p, e - p);
}
} // namespace mg
static std::string found; // written once by the thread, read only after `ready`
static std::atomic<bool> ready{false};
std::string mg::version_found() { return ready ? found : ""; }
extern "C" const char* mg_update(void) {
#ifndef __EMSCRIPTEN__
    static std::once_flag once;
    std::call_once(once, [] {
        std::thread([] {
            const mg::Reply r = mg::http("GET", "https://api.github.com/repos/taithedev/MeGUI/releases/latest");
            const std::string v = r.status == 200 ? mg::version_in(r.body) : "";
            if (!v.empty() && mg::version_newer(v, mg_version())) { found = v; ready = true; }
        }).detach();
    });
#endif
    return ready ? found.c_str() : "";
}
