// JSON, as much as the marketplace and megui_mcp need.
#pragma once
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

namespace mg {

inline std::string json_num(double n) { char b[40]; snprintf(b, sizeof b, n == floor(n) && fabs(n) < 1e15 ? "%.0f" : "%.7g", n); for (char* p = b; *p; p++) if (*p == ',') *p = '.'; return b; }
struct Json {
    enum Kind { Null, Bool, Number, String, Array, Object } kind = Null;
    bool b = false; double n = 0; std::string s; std::vector<Json> a; std::vector<std::pair<std::string, Json>> o;
    const Json& operator[](const char* k) const { static const Json none; for (auto& q : o) if (q.first == k) return q.second; return none; }
    std::string text(const std::string& other = "") const { if (kind == String) return s; if (kind == Bool) return b ? "true" : "false"; if (kind == Number) return json_num(n); return other; }
};
struct JsonReader {
    const std::string& t; size_t p = 0; bool ok = true;
    void space() { while (p < t.size() && (t[p] == ' ' || t[p] == '\t' || t[p] == '\n' || t[p] == '\r')) p++; }
    bool take(char c) { space(); if (p < t.size() && t[p] == c) { p++; return true; } return false; }
    unsigned hex4() { unsigned v = 0; if (p + 4 > t.size()) { ok = false; return 0; } for (int k = 0; k < 4; k++) { const char c = t[p++]; if (!isxdigit((unsigned char)c)) ok = false; v = v * 16 + (unsigned)(c <= '9' ? c - '0' : (c | 32) - 'a' + 10); } return v; }
    std::string string() {
        std::string o;
        p++;
        while (ok && p < t.size() && t[p] != '"') {
            if (t[p] != '\\') { o += t[p++]; continue; }
            if (++p >= t.size()) break;
            const char c = t[p++];
            if (c == 'u') {
                unsigned v = hex4();
                if (v >= 0xD800 && v < 0xDC00 && p + 1 < t.size() && t[p] == '\\' && t[p + 1] == 'u') { p += 2; const unsigned w = hex4(); v = w >= 0xDC00 && w < 0xE000 ? 0x10000 + ((v - 0xD800) << 10) + (w - 0xDC00) : 0xFFFD; }
                else if (v >= 0xD800 && v < 0xE000) v = 0xFFFD;
                if (v < 0x80) o += (char)v; else if (v < 0x800) { o += (char)(0xC0 | v >> 6); o += (char)(0x80 | (v & 63)); }
                else if (v < 0x10000) { o += (char)(0xE0 | v >> 12); o += (char)(0x80 | (v >> 6 & 63)); o += (char)(0x80 | (v & 63)); }
                else { o += (char)(0xF0 | v >> 18); o += (char)(0x80 | (v >> 12 & 63)); o += (char)(0x80 | (v >> 6 & 63)); o += (char)(0x80 | (v & 63)); }
            } else if (const char* q = strchr("\"\"\\\\//b\bf\fn\nr\rt\t", c)) o += c == '"' || c == '\\' || c == '/' ? c : q[1]; else ok = false;
        }
        if (p >= t.size()) ok = false;
        p++;
        return o;
    }
    Json value(int depth = 0) {
        Json j;
        space();
        if (p >= t.size() || depth > 60) { ok = false; return j; }
        if (t[p] == '"') { j.kind = Json::String; j.s = string(); }
        else if (take('{')) { j.kind = Json::Object; if (!take('}')) do { space(); if (p >= t.size() || t[p] != '"') { ok = false; break; } std::string k = string(); if (!take(':')) { ok = false; break; } j.o.push_back({k, value(depth + 1)}); } while (ok && take(',')); else return j; if (!take('}')) ok = false; }
        else if (take('[')) { j.kind = Json::Array; if (!take(']')) do j.a.push_back(value(depth + 1)); while (ok && take(',')); else return j; if (!take(']')) ok = false; }
        else if (!t.compare(p, 4, "true")) { j.kind = Json::Bool; j.b = true; p += 4; } else if (!t.compare(p, 5, "false")) { j.kind = Json::Bool; p += 5; } else if (!t.compare(p, 4, "null")) p += 4;
        else { char* e = nullptr; j.kind = Json::Number; j.n = strtod(t.c_str() + p, &e); if (e == t.c_str() + p || !std::isfinite(j.n)) ok = false; else p = (size_t)(e - t.c_str()); }
        return j;
    }
};
inline std::string json_str(const std::string& s) { // as JSON. What is no UTF-8 becomes a question mark
    std::string o = "\"";
    for (size_t k = 0; k < s.size(); k++) {
        const unsigned char c = (unsigned char)s[k];
        if (c == '"' || c == '\\') { o += '\\'; o += (char)c; } else if (c == '\n') o += "\\n"; else if (c == '\t') o += "\\t";
        else if (c < 32) { char b[8]; snprintf(b, sizeof b, "\\u%04x", c); o += b; }
        else if (c < 128) o += (char)c;
        else { const size_t n = c >= 0xF0 && c < 0xF5 ? 4 : c >= 0xE0 ? 3 : c >= 0xC2 ? 2 : 0; bool good = n && c < 0xF5 && k + n <= s.size(); for (size_t q = 1; good && q < n; q++) good = ((unsigned char)s[k + q] & 0xC0) == 0x80; if (good) { o.append(s, k, n); k += n - 1; } else o += '?'; }
    }
    return o + "\"";
}
inline bool json_read(const std::string& text, Json& out) { JsonReader r{text}; out = r.value(); r.space(); return r.ok && r.p >= text.size(); }

} // namespace mg
