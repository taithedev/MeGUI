// MeGUI Pro: five people in a form instead of four, and more icons and sounds. A license is a signed text, so it is checked without asking anybody.
#include "account.h"
#include "ed25519.h"
#include "pro.h"
#include <ctime>

namespace mg {

std::string pro_public = MG_PRO_PUBLIC_KEY;
static License now;           // the one that is in use
static bool looked = false;

static std::string bytes_of(const std::string& hex) {
    std::string o;
    for (size_t k = 0; k + 1 < hex.size(); k += 2) {
        int v = 0;
        for (int n = 0; n < 2; n++) { const char c = (char)tolower((unsigned char)hex[k + (size_t)n]); if (!isxdigit((unsigned char)c)) return ""; v = v * 16 + (c <= '9' ? c - '0' : c - 'a' + 10); }
        o += (char)v;
    }
    return o;
}
static bool base64(const std::string& s, std::string& out) { // the kind for addresses, without = at the end
    unsigned v = 0;
    int bits = 0;
    out.clear();
    for (char c : s) {
        const int d = c >= 'A' && c <= 'Z' ? c - 'A' : c >= 'a' && c <= 'z' ? c - 'a' + 26 : c >= '0' && c <= '9' ? c - '0' + 52 : c == '-' ? 62 : c == '_' ? 63 : -1;
        if (d < 0) return false;
        v = (v << 6 | (unsigned)d) & 0xFFFFFF; bits += 6;
        if (bits >= 8) { bits -= 8; out += (char)(v >> bits & 255); }
    }
    return !bits || !(v & ((1u << bits) - 1)); // only one way to write the same
}
static int today() { const time_t t = time(nullptr); tm n{};
#ifdef _WIN32
    gmtime_s(&n, &t);
#else
    gmtime_r(&t, &n);
#endif
    return (n.tm_year + 1900) * 10000 + (n.tm_mon + 1) * 100 + n.tm_mday;
}

// MEGUI-<text>.<signature>, and the text says: pro <number of the license> <last day, or 0>
License license_read(const std::string& typed) {
    License l;
    std::string s;
    for (char c : typed) if ((unsigned char)c > 32) s += c;
    const size_t dot = s.find('.');
    std::string text, sign;
    if (s.compare(0, 6, "MEGUI-") || dot == s.npos || s.size() > 1000 || !base64(s.substr(6, dot - 6), text) || !base64(s.substr(dot + 1), sign)) { l.why = "A license starts with MEGUI- and has a dot in it"; return l; }
    if (pro_public.empty()) { l.why = "This copy of MeGUI was built without the key that licenses are checked with"; return l; }
    if (!signature_ok(text, sign, bytes_of(pro_public))) { l.why = "This license is not right. Copy all of it, from MEGUI- to the end"; return l; }
    const size_t a = text.find(' '), b = text.rfind(' ');
    if (a == text.npos || a == b || text.compare(0, a, "pro")) { l.why = "This license is for something else"; return l; }
    const int until = atoi(text.c_str() + b + 1);
    l.id = text.substr(a + 1, b - a - 1); l.until = until; l.key = s;
    if (until && until < today()) { l.why = "This license ended on " + std::to_string(until / 10000) + "-" + (until / 100 % 100 < 10 ? "0" : "") + std::to_string(until / 100 % 100) + "-" + (until % 100 < 10 ? "0" : "") + std::to_string(until % 100); return l; }
    l.ok = true;
    return l;
}

void pro_drop() { now = License(); looked = true; }
static std::string license_file() { return user_file("MeGUI", "license.txt"); }

} // namespace mg

using namespace mg;

extern "C" {
int mg_pro_unlock(const char* license) {
    const License l = license_read(license ? license : "");
    if (!l.ok) { g_error = l.why; return 0; }
    now = l; looked = true;
    return 1;
}
int mg_pro_keep(void) { return now.ok && form_write(license_file().c_str(), now.key + "\n"); }
int mg_pro_find(void) {
    account_start(); // the designer renews it, if somebody is signed in
    if (!looked) { looked = true; std::string s; if (form_read(license_file().c_str(), s)) mg_pro_unlock(s.c_str()); looked = true; }
    return mg_pro();
}
void mg_pro_forget(void) {
    std::string s;
    now = License(); looked = true;
    if (form_read(license_file().c_str(), s) && !s.empty()) form_write(license_file().c_str(), "");
}
int mg_pro(void) { return now.ok && (!now.until || now.until >= today()); }
int mg_pro_until(void) { return now.until; }
int mg_pro_pack(void) {
#ifdef MEGUI_PRO
    return 1;
#else
    return 0;
#endif
}
}
