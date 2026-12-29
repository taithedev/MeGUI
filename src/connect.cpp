// Lets programs with an AI find MeGUI: looks which of them are on this computer, and writes megui_mcp into their settings.
// Only the entry "megui" is touched. Everything else in those files stays as it is, byte by byte, and the file from before is kept beside it.
#define _CRT_SECURE_NO_WARNINGS
#include "connect.h"
#include "json.h"
#include <algorithm>
#if defined(_WIN32)
#define NOMINMAX
#include <windows.h>
#else
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace mg {
namespace {

#if defined(_WIN32)
std::wstring wide(const std::string& s) { std::wstring w((size_t)MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0), 0); MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), &w[0], (int)w.size()); return w; }
std::string narrow(const wchar_t* w) { const int n = (int)wcslen(w); std::string s((size_t)WideCharToMultiByte(CP_UTF8, 0, w, n, nullptr, 0, nullptr, nullptr), 0); WideCharToMultiByte(CP_UTF8, 0, w, n, &s[0], (int)s.size(), nullptr, nullptr); return s; }
std::string place(const wchar_t* name) { std::vector<wchar_t> b(32768); const DWORD n = GetEnvironmentVariableW(name, b.data(), 32768); return n && n < 32768 ? narrow(b.data()) : ""; }
bool is_folder(const std::string& p) { const DWORD a = GetFileAttributesW(wide(p).c_str()); return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY); }
bool is_file(const std::string& p) { const DWORD a = GetFileAttributesW(wide(p).c_str()); return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY); }
bool make_folder(const std::string& p) { return CreateDirectoryW(wide(p).c_str(), nullptr) || is_folder(p); }
bool put_in_place(const std::string& from, const std::string& to) { return MoveFileExW(wide(from).c_str(), wide(to).c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0; }
void drop_file(const std::string& p) { DeleteFileW(wide(p).c_str()); }
#else
std::string place(const char* name) { const char* v = getenv(name); return v ? v : ""; }
bool is_folder(const std::string& p) { struct stat s; return stat(p.c_str(), &s) == 0 && S_ISDIR(s.st_mode); }
bool is_file(const std::string& p) { struct stat s; return stat(p.c_str(), &s) == 0 && S_ISREG(s.st_mode); }
bool make_folder(const std::string& p) { return mkdir(p.c_str(), 0755) == 0 || is_folder(p); }
bool put_in_place(const std::string& from, const std::string& to) { // a link stays a link, and who may read it stays the same
    std::string real = to;
    if (char* r = realpath(to.c_str(), nullptr)) { real = r; free(r); }
    struct stat s;
    if (stat(real.c_str(), &s) == 0) (void)!chmod(from.c_str(), s.st_mode & 0777);
    return rename(from.c_str(), real.c_str()) == 0;
}
void drop_file(const std::string& p) { unlink(p.c_str()); }
#endif

std::string home() {
#if defined(_WIN32)
    return place(L"USERPROFILE");
#else
    return place("HOME");
#endif
}
std::string settings() { // where programs keep what belongs to the user
#if defined(_WIN32)
    return place(L"APPDATA");
#elif defined(__APPLE__)
    return home() + "/Library/Application Support";
#else
    const std::string x = place("XDG_CONFIG_HOME");
    return x.empty() ? home() + "/.config" : x;
#endif
}
std::string store_claude() { // Claude from the Microsoft Store keeps its settings in a folder of its own
#if defined(_WIN32)
    const std::string all = place(L"LOCALAPPDATA") + "/Packages/";
    WIN32_FIND_DATAW f;
    const HANDLE h = FindFirstFileW(wide(all + "Claude_*").c_str(), &f);
    if (h != INVALID_HANDLE_VALUE) { FindClose(h); const std::string p = all + narrow(f.cFileName) + "/LocalCache/Roaming/Claude"; if (is_folder(p)) return p; }
#endif
    return "";
}
std::string shown(std::string p) {
#if defined(_WIN32)
    std::replace(p.begin(), p.end(), '/', '\\');
#endif
    return p;
}

// ---- JSON: only one place of the text changes ----------------------------------------------

struct Member { std::string key; size_t from, value, end; }; // from: where its name starts
bool members(const std::string& t, size_t at, std::vector<Member>& out, size_t& close) { // of the object that starts at "at"
    JsonReader r{t};
    r.p = at;
    if (!r.take('{')) return false;
    if (r.take('}')) { close = r.p - 1; return true; }
    do {
        r.space();
        if (r.p >= t.size() || t[r.p] != '"') return false;
        Member m;
        m.from = r.p; m.key = r.string();
        if (!r.ok || !r.take(':')) return false;
        r.space();
        m.value = r.p;
        r.value();
        if (!r.ok) return false;
        m.end = r.p;
        out.push_back(m);
    } while (r.take(','));
    if (!r.take('}')) return false;
    close = r.p - 1;
    return true;
}
bool whole_object(const std::string& t) { JsonReader r{t}; const Json j = r.value(); r.space(); return r.ok && j.kind == Json::Object && r.p == t.size(); }
bool json_place(std::string& t, const std::string& group, const std::string& name, const std::string& value) {
    std::vector<Member> top, in;
    size_t close = 0;
    if (t.find_first_not_of(" \t\r\n") == t.npos) t = "{\n}\n";
    if (!whole_object(t) || !members(t, t.find('{'), top, close)) return false;
    auto add = [&](const std::vector<Member>& there, size_t end, const std::string& key, const std::string& v, const std::string& space) { // as the last one
        const std::string text = "\n" + space + json_str(key) + ": " + v;
        if (there.empty()) t.replace(t.rfind('{', end) + 1, end - t.rfind('{', end) - 1, text + "\n" + space.substr(2));
        else t.insert(there.back().end, "," + text);
    };
    for (auto& m : top) if (m.key == group) {
        if (t[m.value] != '{' || !members(t, m.value, in, close)) return false;
        for (auto& q : in) if (q.key == name) { t.replace(q.value, q.end - q.value, value); return true; }
        add(in, close, name, value, "    ");
        return true;
    }
    add(top, close, group, "{\n    " + json_str(name) + ": " + value + "\n  }", "  ");
    return true;
}
bool json_remove(std::string& t, const std::string& group, const std::string& name) {
    std::vector<Member> top, in;
    size_t close = 0;
    if (!whole_object(t) || !members(t, t.find('{'), top, close)) return false;
    for (auto& m : top) if (m.key == group && t[m.value] == '{' && members(t, m.value, in, close))
        for (size_t k = 0; k < in.size(); k++) if (in[k].key == name) {
            if (k + 1 < in.size()) t.erase(in[k].from, in[k + 1].from - in[k].from);
            else if (k) t.erase(in[k - 1].end, in[k].end - in[k - 1].end);
            else t.erase(m.value + 1, close - m.value - 1);
            return true;
        }
    return true;
}
bool json_there(const std::string& t, const std::string& group, const std::string& name, std::string& command) {
    JsonReader r{t};
    const Json j = r.value();
    const Json& e = j[group.c_str()][name.c_str()];
    command = e["command"].text();
    return r.ok && e.kind == Json::Object;
}

// ---- TOML, for Codex: a table is the lines from its name to the next one -----------------------

std::string toml_name(const std::string& line) { // "[mcp_servers.megui] # x" is "mcp_servers.megui"
    size_t a = line.find_first_not_of(" \t");
    if (a == line.npos || line[a] != '[' || line.compare(a, 2, "[[") == 0) return a != line.npos && line[a] == '[' ? "[[" : "";
    const size_t b = line.rfind(']');
    std::string o;
    if (b != line.npos) for (char c : line.substr(a + 1, b - a - 1)) if (c != ' ' && c != '\t' && c != '"' && c != '\'') o += c;
    return o.empty() ? "[" : o;
}
void toml_text(const std::string& line, bool& text) { for (const char* q : {"\"\"\"", "'''"}) for (size_t k = line.find(q); k != line.npos; k = line.find(q, k + 3)) text = !text; }
void toml_remove(std::string& t, const std::string& table) { // and the tables below it
    std::string o;
    bool in = false, text = false; // text: inside of a string over several lines, where a line like [this] is no table
    for (size_t p = 0; p < t.size();) {
        const size_t e = std::min(t.size(), t.find('\n', p) == t.npos ? t.size() : t.find('\n', p) + 1);
        const std::string line = t.substr(p, e - p), n = text ? "" : toml_name(line);
        if (!n.empty()) in = n == table || n.compare(0, table.size() + 1, table + ".") == 0;
        toml_text(line, text);
        if (!in) o += line;
        p = e;
    }
    t = o;
}
bool toml_there(const std::string& t, const std::string& table, std::string& command) {
    bool in = false, found = false, text = false;
    for (size_t p = 0; p < t.size();) {
        const size_t e = t.find('\n', p) == t.npos ? t.size() : t.find('\n', p);
        const std::string line = t.substr(p, e - p), n = text ? "" : toml_name(line);
        toml_text(line, text);
        if (!n.empty()) { in = n == table; found = found || in; }
        else if (in && line.compare(0, 7, "command") == 0) { const size_t a = line.find_first_of("\"'"), b = line.find_last_of("\"'"); if (a != line.npos && b > a) command = line[a] == '\'' ? line.substr(a + 1, b - a - 1) : [&] { const std::string q = line.substr(a, b - a + 1); JsonReader r{q}; return r.value().text(); }(); }
        p = e + 1;
    }
    return found;
}

bool read_all(const std::string& p, std::string& s) {
    s.clear();
#if defined(_WIN32)
    FILE* f = _wfopen(wide(p).c_str(), L"rb");
#else
    FILE* f = fopen(p.c_str(), "rb");
#endif
    if (!f) return false;
    char b[65536];
    for (size_t n; (n = fread(b, 1, sizeof b, f)) > 0 && s.size() < (64u << 20);) s.append(b, n);
    const bool ok = !ferror(f) && s.size() < (64u << 20);
    fclose(f);
    return ok;
}
bool save(const std::string& path, const std::string& was, const std::string& now, bool there, std::string& err) {
    const std::string next = path + ".megui-new";
    if (there && !form_write((path + ".before-megui").c_str(), was)) { err = "Its settings cannot be kept beside " + shown(path); return false; }
    std::string again;
    if (!form_write(next.c_str(), now) || !read_all(next, again) || again != now) { drop_file(next); err = "Nothing can be written beside " + shown(path); return false; }
    if (there && (!read_all(path, again) || again != was)) { drop_file(next); err = "The program changed its settings just now. Try again"; return false; }
    if (!put_in_place(next, path)) { drop_file(next); err = shown(path) + " cannot be written. Close the program and try again"; return false; }
    return true;
}

} // namespace

std::vector<AiProgram> ai_programs() {
    const std::string h = home(), s = settings();
    std::vector<AiProgram> all;
    auto add = [&](const char* id, const char* title, const char* icon, const std::string& file, bool here, const char* group, const char* then) { all.push_back({id, title, icon, shown(file), group, then, here, false, false, ""}); };
    const std::string store = store_claude(), desk = store.empty() ? s + "/Claude" : store;
    if (h.empty()) return all;
    add("claude-code", "Claude Code", "code", h + "/.claude.json", is_file(h + "/.claude.json") || is_folder(h + "/.claude"), "mcpServers", "Start a new session, then say what you want to see");
    add("claude", "Claude for the desktop", "chat", desk + "/claude_desktop_config.json", is_folder(desk), "mcpServers", "Quit Claude and open it again");
    const std::string own = [] {
#if defined(_WIN32)
        return place(L"CODEX_HOME");
#else
        return place("CODEX_HOME");
#endif
    }(), codex = own.empty() ? h + "/.codex" : own;
    add("codex", "Codex and ChatGPT", "robot", codex + "/config.toml", is_folder(codex), "", "Start a new session in Codex");
    add("gemini", "Gemini CLI", "sparkles", h + "/.gemini/settings.json", is_folder(h + "/.gemini"), "mcpServers", "Start gemini again");
    add("cursor", "Cursor", "edit", h + "/.cursor/mcp.json", is_folder(h + "/.cursor"), "mcpServers", "Cursor asks once if it may use it");
    add("vscode", "Copilot in Visual Studio Code", "code", s + "/Code/User/mcp.json", is_folder(s + "/Code/User"), "servers", "Open the chat in agent mode");
    add("windsurf", "Windsurf", "edit", h + "/.codeium/windsurf/mcp_config.json", is_folder(h + "/.codeium/windsurf"), "mcpServers", "Press refresh in its list of tools");
    for (auto& p : all) {
        std::string t;
        if (!p.here || !read_all(p.file, t)) continue;
        p.connected = p.group.empty() ? toml_there(t, "mcp_servers.megui", p.command) : json_there(t, p.group, "megui", p.command);
        p.gone = p.connected && !is_file(p.command);
    }
    return all;
}
bool ai_connect(const std::string& id, const std::string& exe, const std::string& folder, std::string& err) {
    err.clear();
    if (!is_file(exe)) { err = "megui_mcp was not found. It belongs beside this program"; return false; }
    if (!is_folder(folder) && !make_folder(folder)) { err = "There is no folder " + folder; return false; }
    for (auto& p : ai_programs()) if (p.id == id) {
        if (!p.here) { err = p.title + " is not on this computer"; return false; }
        std::string was;
        const bool there = is_file(p.file);
        if (there && !read_all(p.file, was)) { err = p.file + " cannot be read"; return false; }
        std::string now = was;
        const std::string run = shown(exe), args = "[\"--folder\", " + json_str(shown(folder)) + "]"; // strings in JSON are strings in TOML too
        if (p.group.empty()) {
            toml_remove(now, "mcp_servers.megui");
            while (!now.empty() && (now.back() == '\n' || now.back() == '\r')) now.pop_back();
            now += std::string(now.empty() ? "" : "\n\n") + "[mcp_servers.megui]\ncommand = " + json_str(run) + "\nargs = " + args + "\n";
        } else {
            const bool type = id == "claude-code" || id == "vscode";
            if (!json_place(now, p.group, "megui", std::string("{ ") + (type ? "\"type\": \"stdio\", " : "") + "\"command\": " + json_str(run) + ", \"args\": " + args + " }") || !whole_object(now)) { err = p.file + " has something in it that MeGUI does not understand, for example comments. Nothing was changed. Copy the text below into it"; return false; }
        }
        return now == was || save(p.file, was, now, there, err);
    }
    err = "MeGUI does not know a program called " + id;
    return false;
}
bool ai_disconnect(const std::string& id, std::string& err) {
    err.clear();
    for (auto& p : ai_programs()) if (p.id == id) {
        std::string was;
        if (!p.connected || !read_all(p.file, was)) return true;
        std::string now = was;
        if (p.group.empty()) toml_remove(now, "mcp_servers.megui");
        else if (!json_remove(now, p.group, "megui") || !whole_object(now)) { err = p.file + " cannot be understood. Nothing was changed"; return false; }
        return now == was || save(p.file, was, now, true, err);
    }
    err = "MeGUI does not know a program called " + id;
    return false;
}
std::string ai_folder(const std::string& form) { // where it may work: beside the form, or a folder of its own
    const size_t p = form.find_last_of("/\\");
    std::string dir = p == form.npos ? home() + "/MeGUI" : form.substr(0, p);
#ifdef _WIN32
    std::replace(dir.begin(), dir.end(), '/', '\\');
#endif
    return dir;
}

} // namespace mg
