// megui_mcp: lets an AI work on MeGUI forms. It speaks the Model Context Protocol on its standard input and output, so Claude, Codex, Gemini and Copilot can start it.
//   megui_mcp [--folder <where the forms are>]     megui_mcp --setup    prints how to connect each of them
// It reads and writes only .megui files inside that folder. It opens no network connection.
#include "../src/internal.h"
#include "../src/form.h"
#include "../src/collab.h"
#include <cstdio>
#include <filesystem>
#include <iostream>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#include <shellapi.h>
#include <fcntl.h>
#include <io.h>
#endif
namespace fs = std::filesystem;
using namespace mg;

// ---- JSON -----------------------------------------------------------------------------------
struct Json {
    enum Kind { Null, Bool, Number, String, Array, Object } kind = Null;
    bool b = false; double n = 0; std::string s; std::vector<Json> a; std::vector<std::pair<std::string, Json>> o;
    const Json& operator[](const char* k) const { static const Json none; for (auto& q : o) if (q.first == k) return q.second; return none; }
    std::string text(const std::string& other = "") const { if (kind == String) return s; if (kind == Bool) return b ? "true" : "false"; if (kind == Number) return form_num((float)n); return other; }
};
struct Reader {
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
std::string str(const std::string& s) { // as JSON. What is no UTF-8 becomes a question mark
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
std::string id_text(const Json& j) { if (j.kind == Json::String) return str(j.s); if (j.kind == Json::Number) { char b[32]; snprintf(b, sizeof b, j.n == floor(j.n) ? "%.0f" : "%g", j.n); return b; } return "null"; }

// ---- files ----------------------------------------------------------------------------------
struct Wrong { std::string why; };
fs::path folder;
std::string utf8(const fs::path& p) { const auto s = p.generic_u8string(); return std::string(s.begin(), s.end()); }
fs::path inside(const std::string& name) {
    if (name.empty()) throw Wrong{"path is missing"};
    fs::path p = fs::u8path(name);
    if (!p.has_extension()) p += ".megui";
    if (p.extension() != ".megui") throw Wrong{"Only .megui files can be used"};
    std::error_code e;
    p = fs::weakly_canonical(p.is_absolute() ? p : folder / p, e);
    const fs::path rel = p.lexically_relative(folder);
    if (e || rel.empty() || *rel.begin() == "..") throw Wrong{"That file is outside of " + utf8(folder) + ". megui_mcp works only in its folder, see --folder"};
    return p;
}
struct Work { fs::path path; bool many = false; Project p; Form f; int page = 0; }; // f: the page that is meant
std::string kinds_near(const std::string&) { std::string o; for (auto& k : FORM_KINDS) o += (o.empty() ? "" : ", ") + std::string(k.id); return o; }
Work open(const Json& in) {
    Work w;
    std::string s, err;
    w.path = inside(in["path"].text());
    if (!form_read(utf8(w.path).c_str(), s)) throw Wrong{"There is no file " + utf8(w.path) + ". Make it with create_form"};
    w.many = is_project(s);
    if (!w.many) { if (!form_parse(w.f, s.c_str(), err)) throw Wrong{err}; if (in["page"].kind == Json::String && !in["page"].s.empty()) throw Wrong{"This file is one form without pages. Add pages with the tool pages"}; return w; }
    if (!project_parse(w.p, s, err)) throw Wrong{err};
    const std::string page = in["page"].text();
    w.page = page.empty() ? w.p.start : w.p.find(page);
    if (w.page < 0) { std::string all; for (auto& q : w.p.pages) all += (all.empty() ? "" : ", ") + q.name; throw Wrong{"There is no page \"" + page + "\". There are: " + all}; }
    form_parse(w.f, w.p.pages[(size_t)w.page].text.c_str(), err);
    return w;
}
void save(Work& w) {
    if (w.many) w.p.pages[(size_t)w.page].text = form_text(w.f);
    if (!form_write(utf8(w.path).c_str(), w.many ? project_text(w.p) : form_text(w.f))) throw Wrong{"Cannot write " + utf8(w.path)};
}
void show(Form& f, int frames, const char* picture) { // draws it where nobody sees it
    Form& v = form_make("look");
    const std::string t = form_text(f);
    std::string err;
    form_parse(v, t.c_str(), err);
    float w = 0, h = 0;
    v.themed = nullptr;
    static bool headless = false;
    if (g) { if (headless) mg_embed_shutdown(); else mg_app_close(); }
    mg_form_size("look", &w, &h);
    headless = !mg_app_open("megui_mcp", (int)clampf(w, 80, 2400), (int)clampf(h, 60, 1800), MG_APP_HIDDEN);
    if (headless && (picture || !mg_embed_init(nullptr))) throw Wrong{std::string("Nothing can be drawn on this computer: ") + mg_error()};
    mg_sound_external(1); // silent
    mg_form_size("look", &w, &h);
    for (int k = 0; k < frames; k++) {
        if (headless) mg_frame_begin(w, h, 1, 1.f / 30); else if (!mg_app_begin()) break;
        if (picture && k == frames - 1) mg_screenshot(picture);
        mg_form_window("look", MG_WINDOW_FILL);
        if (headless) mg_frame_end(); else mg_app_end();
    }
    for (auto& i : f.items) if (const FormItem* q = v.find(i.name.c_str())) { i.shown = q->shown; i.inner = q->inner; i.high = q->high; }
}
std::string problems(Work& w) {
    show(w.f, 3, nullptr);
    std::string o;
    auto p = form_problems(w.f);
    for (auto& i : w.f.items) if (!i.goes.empty() && i.goes != "back" && i.goes != "close" && i.goes.compare(0, 4, "http") && (!w.many || w.p.find(i.goes) < 0)) p.push_back({i.id, i.name + " goes to a page that does not exist: " + i.goes});
    for (auto& q : p) o += "\n- " + q.text;
    return p.empty() ? "No problems: nothing overlaps or sticks out." : std::to_string(p.size()) + " problems:" + o;
}
std::string base64(const std::string& s) {
    static const char* const T64 = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string o;
    for (size_t k = 0; k < s.size(); k += 3) {
        const unsigned v = (unsigned)(unsigned char)s[k] << 16 | (k + 1 < s.size() ? (unsigned)(unsigned char)s[k + 1] << 8 : 0) | (k + 2 < s.size() ? (unsigned char)s[k + 2] : 0);
        o += T64[v >> 18]; o += T64[v >> 12 & 63]; o += k + 1 < s.size() ? T64[v >> 6 & 63] : '='; o += k + 2 < s.size() ? T64[v & 63] : '=';
    }
    return o;
}
bool has(std::string all, std::string part) { auto low = [](std::string& s) { for (char& c : s) c = (char)tolower((unsigned char)c); }; low(all); low(part); return all.find(part) != all.npos; }

// ---- what the AI can do ---------------------------------------------------------------------
void set_props(Form& f, FormItem* i, const Json& props) {
    if (props.kind != Json::Object) return;
    for (int round = 0; round < 2; round++) for (auto& q : props.o) { // the value last: it may need the items
        if ((q.first == "value") != (round == 1)) continue;
        std::string v = q.second.text();
        if (q.second.kind == Json::Array) for (auto& l : q.second.a) v += (v.empty() ? "" : "\n") + l.text();
        const auto& known = i ? FORM_KEYS : FORM_HEAD_KEYS;
        bool there = false;
        for (const char* k : known) there = there || q.first == k;
        for (const char* k : {"x", "y", "width", "height", "at", "size"}) there = there || (q.first == k && (i || (q.first != "x" && q.first != "y" && q.first != "at")));
        if (!there) throw Wrong{(i ? i->name : std::string("The form")) + " has no property \"" + q.first + "\". There are: " + [&] { std::string o = i ? "x, y, width, height" : "width, height"; for (const char* k : known) o += std::string(", ") + k; return o; }()};
        if (!(i ? form_prop_set(f, *i, q.first, v) : form_head_set(f, q.first, v))) throw Wrong{(i ? i->name : std::string("The form")) + ": \"" + v.substr(0, 60) + "\" is no " + q.first + (i && q.first == "style" ? std::string(". There are: ") + FORM_KINDS[i->kind].styles : "")};
        if (!i && q.first == "theme" && !v.empty() && props["palette"].kind == Json::Null) { bool ok = false; for (int k = 0; k < theme_count(); k++) ok = ok || v == THEME_NAMES[k]; if (!ok) throw Wrong{"There is no theme \"" + v + "\", see list_looks"}; f.palette.clear(); }
        if (!i && q.first == "background" && props["shader"].kind == Json::Null) { bool ok = v.empty(); for (int k = 0; k < mg_background_count(); k++) ok = ok || v == mg_background_name(k); if (!ok) throw Wrong{"There is no background \"" + v + "\", see list_looks"}; f.shader.clear(); }
        if (i && q.first == "icon" && !v.empty()) { bool ok = false; for (int k = 0; k < mg_icon_count(); k++) ok = ok || v == mg_icon_name(k); if (!ok) throw Wrong{i->name + ": there is no icon \"" + v + "\", see list_looks with what=icons"}; }
    }
}
FormItem& find(Form& f, const std::string& name) { if (FormItem* i = f.find(name.c_str())) return *i; std::string o; for (auto& i : f.items) o += (o.empty() ? "" : ", ") + i.name; throw Wrong{"There is no control \"" + name + "\". There are: " + (o.empty() ? "none" : o)}; }
int box(Form& f, const std::string& into) { if (into.empty()) return 0; FormItem& b = find(f, into); if (!FORM_KINDS[b.kind].box) throw Wrong{into + " cannot hold other controls. A card or tabs can"}; return b.id; }
const Preset& known_preset(const std::string& name) { const Preset* p = preset(name.c_str()); if (!p) throw Wrong{"There is no preset \"" + name + "\", see list_presets"}; return *p; }
void erase(Form& f, int id) { for (size_t k = 0; k < f.items.size();) if (f.items[k].parent == id) { erase(f, f.items[k].id); k = 0; } else k++; f.items.erase(std::remove_if(f.items.begin(), f.items.end(), [&](const FormItem& i) { return i.id == id; }), f.items.end()); }
std::string change(Form& f, const Json& c) {
    const std::string what = c["do"].text(), name = c["name"].text();
    if (what == "add") {
        int kind = -1;
        for (int k = 0; k < F_KIND_COUNT; k++) if (c["kind"].text() == FORM_KINDS[k].id) kind = k;
        if (kind < 0) throw Wrong{"There is no kind \"" + c["kind"].text() + "\". There are: " + kinds_near("")};
        const int parent = box(f, c["into"].text());
        if (f.items.size() >= 2000) throw Wrong{"Too many controls"};
        FormItem& i = form_add(f, kind, parent, 0, 0);
        const int id = i.id;
        if (!name.empty()) i.name = form_unique(f, name, id);
        i.page = (int)clampf((float)c["tab"].n, 0, 99);
        set_props(f, f.find(id), c["props"]);
        return "added " + f.find(id)->name;
    }
    if (what == "set") { set_props(f, name.empty() ? nullptr : &find(f, name), c["props"]); return "changed " + (name.empty() ? "the form" : name); }
    if (what == "remove") { erase(f, find(f, name).id); return "removed " + name; }
    if (what == "rename") { FormItem& i = find(f, name); i.name = form_unique(f, c["to"].text(), i.id); return "renamed " + name + " to " + i.name; }
    if (what == "move") { FormItem& i = find(f, name); const int to = box(f, c["into"].text()); if (to && f.inside(to, i.id)) throw Wrong{name + " cannot go into itself"}; i.parent = to; i.page = (int)clampf((float)c["tab"].n, 0, 99); set_props(f, &i, c["props"]); return "moved " + name; }
    if (what == "front" || what == "back") { const FormItem i = find(f, name); f.items.erase(f.items.begin() + (&find(f, name) - f.items.data())); f.items.insert(what == "front" ? f.items.end() : f.items.begin(), i); return "moved " + name + " to the " + what; }
    if (what == "insert") {
        Form b;
        std::string err;
        const std::string t = c["text"].kind == Json::String ? c["text"].s : known_preset(c["preset"].text()).text;
        if (!form_parse(b, t.c_str(), err)) throw Wrong{err};
        std::string o;
        for (int id : form_insert(f, b, box(f, c["into"].text()), (int)clampf((float)c["tab"].n, 0, 99), (float)c["x"].n, (float)c["y"].n)) o += (o.empty() ? "" : ", ") + f.find(id)->name;
        return "inserted " + o;
    }
    throw Wrong{"do is add, set, remove, rename, move, front, back or insert, not \"" + what + "\""};
}
struct Answer { std::string text, picture; };
struct Tool { const char *name, *title, *about, *schema; bool reads; std::function<Answer(const Json&)> run; };
#define PATH_ "\"path\":{\"type\":\"string\",\"description\":\"The .megui file, relative to the folder\"}"
#define PAGE_ "\"page\":{\"type\":\"string\",\"description\":\"Of a project: which page. Without it, the first one\"}"

std::string guide() {
    std::string o = "MeGUI forms are windows for programs in C++, C, C#, Python, JavaScript, Java, Lua, Rust, Luau and Unity. A .megui file is text:\n\n"
        "megui form 1\nform title=\"Sign in\" size=360,240 theme=nord\ninput user at=0,0 size=332 text=Name hint=\"you@example.com\"\nbutton ok at=0,70 size=332,40 text=\"Sign in\" icon=log-in style=accent anchor=left,right\n\n"
        "- Units are pixels at 100%. size of the form is the room inside; at=0,0 is its top left corner. Controls inside of a card or tabs are indented by two spaces and count from inside of it.\n"
        "- A property is key=value, with quotes around text with spaces. In quotes, \\n separates lines: items=\"One\\nTwo\". Programs find a control by its name, so give good names.\n"
        "- anchor: left, top, right, bottom. Two opposite sides stretch it with the window.\n"
        "- goes=<page>, back, close or https://... is where a click leads. sound=<name> is heard with it. Pages are in a project, see the tool pages.\n"
        "- Every control: tooltip, enabled, visible, opacity (0-100), color, accent, fill, edge (#RRGGBBAA), radius, line, shadow, glow, font, turn, effect (" + std::string(FORM_EFFECTS) + "), motion (" + FORM_MOTIONS + "), delay.\n"
        "- Of the form: title, size, theme, background, backdrop (0-100), titlebar, resize, sounds, music, and shader or palette for its own background or theme.\n"
        "- A row is about 38 high and a label 20. Leave 8 to 16 between controls. After changes, use look_at_form and mend what overlaps.\n\nKinds: id (usual size) properties [styles]\n";
    for (auto& k : FORM_KINDS) o += std::string("- ") + k.id + ": " + k.title + " (" + form_num(k.w) + (k.h > 0 ? " x " + form_num(k.h) : "") + ") " + k.props + (*k.styles ? std::string(" [") + k.styles + "]" : "") + (k.box ? " holds other controls" : "") + "\n";
    return o;
}
std::vector<Tool>& tools() {
    static std::vector<Tool> all = {
        {"megui_guide", "How forms work", "Read this first: the text format, all kinds of controls and their properties.", "{\"type\":\"object\",\"properties\":{}}", true, [](const Json&) { return Answer{guide(), ""}; }},
        {"list_forms", "Forms in the folder", "Lists the .megui files in the folder.", "{\"type\":\"object\",\"properties\":{}}", true, [](const Json&) {
            std::string o;
            int n = 0, looked = 0;
            std::error_code e;
            for (fs::recursive_directory_iterator it(folder, fs::directory_options::skip_permission_denied, e), end; it != end && n < 200 && looked < 50000; it.increment(e)) {
                looked++;
                const std::string name = utf8(it->path().filename());
                if (it->is_directory(e) && (name == "node_modules" || name == ".git" || name == "bin" || name == "obj" || name == "Library")) { it.disable_recursion_pending(); continue; }
                if (it->path().extension() == ".megui") { o += utf8(it->path().lexically_relative(folder)) + "\n"; n++; }
            }
            return Answer{n ? o : "No forms in " + utf8(folder) + " yet. Make one with create_form.", ""};
        }},
        {"list_presets", "Forms and blocks that are ready", "Whole forms to start with, and blocks to insert. Far better than starting with nothing.", "{\"type\":\"object\",\"properties\":{\"what\":{\"type\":\"string\",\"enum\":[\"forms\",\"blocks\"]},\"search\":{\"type\":\"string\"}}}", true, [](const Json& in) {
            std::string o;
            for (int k = 0; k < PRESET_COUNT; k++) { const Preset& p = *preset(k); if (in["what"].kind == Json::String && (in["what"].s == "forms") != p.whole) continue; const std::string l = std::string(p.name) + " (" + (p.whole ? "form, " : "block, ") + p.group + "): " + p.about; if (has(l, in["search"].text())) o += l + "\n"; }
            return Answer{o.empty() ? "None" : o, ""};
        }},
        {"list_looks", "Themes, backgrounds, icons, sounds", "The names that can be used.", "{\"type\":\"object\",\"properties\":{\"what\":{\"type\":\"string\",\"enum\":[\"themes\",\"backgrounds\",\"icons\",\"sounds\",\"soundtracks\",\"control sounds\"]},\"search\":{\"type\":\"string\"}},\"required\":[\"what\"]}", true, [](const Json& in) {
            const std::string w = in["what"].text();
            std::string o;
            auto add = [&](const char* n) { if (has(n, in["search"].text())) o += (o.empty() ? "" : ", ") + std::string(n); };
            if (w == "themes") for (int k = 0; k < theme_count(); k++) add(THEME_NAMES[k]);
            else if (w == "backgrounds") for (int k = 0; k < mg_background_count(); k++) add(mg_background_name(k));
            else if (w == "icons") for (int k = 0; k < mg_icon_count(); k++) add(mg_icon_name(k));
            else if (w == "sounds") for (int k = 0; k < mg_sound_preset_count(); k++) add(mg_sound_preset(k));
            else if (w == "soundtracks") for (int k = 0; k < mg_soundtrack_count(); k++) add((std::string(mg_soundtrack_name(k)) + " (" + mg_soundtrack_about(k) + ")").c_str());
            else if (w == "control sounds") for (int k = 0; *mg_ui_sound_pack_name(k); k++) add(mg_ui_sound_pack_name(k));
            else throw Wrong{"what is themes, backgrounds, icons, sounds, soundtracks or control sounds"};
            return Answer{o.empty() ? "None" : o, ""};
        }},
        {"create_form", "New form", "Makes a new file, from a preset or empty. It never overwrites one.", "{\"type\":\"object\",\"properties\":{" PATH_ ",\"preset\":{\"type\":\"string\"},\"props\":{\"type\":\"object\",\"description\":\"Of the form: title, size as \\\"480,360\\\", theme, background ...\"}},\"required\":[\"path\"]}", false, [](const Json& in) {
            Work w;
            std::string err;
            w.path = inside(in["path"].text());
            std::error_code e;
            if (fs::exists(w.path, e)) throw Wrong{utf8(w.path) + " is there already. Change it with edit_form"};
            form_parse(w.f, in["preset"].text().empty() ? "megui form 1\nform title=\"New form\" size=480,360\n" : known_preset(in["preset"].text()).text, err);
            set_props(w.f, nullptr, in["props"]);
            fs::create_directories(w.path.parent_path(), e);
            save(w);
            return Answer{"Made " + utf8(w.path) + "\n\n" + form_text(w.f), ""};
        }},
        {"read_form", "Read a form", "The text of a form, or of one page, and the names of the pages.", "{\"type\":\"object\",\"properties\":{" PATH_ "," PAGE_ "},\"required\":[\"path\"]}", true, [](const Json& in) {
            Work w = open(in);
            std::string o;
            if (w.many) { o = "A project with the pages "; for (auto& q : w.p.pages) o += (&q == &w.p.pages[0] ? "" : ", ") + q.name; o += ". It starts with " + w.p.pages[(size_t)w.p.start].name + ". This is " + w.p.pages[(size_t)w.page].name + ":\n\n"; }
            return Answer{o + form_text(w.f), ""};
        }},
        {"edit_form", "Change a form", "Changes a form step by step. Either all steps happen or none. The designer shows it at once when it has the file open. do: add (kind, name, into, tab, props), set (name, props; without a name the form itself), remove (name), rename (name, to), move (name, into, tab, props), front, back, insert (preset or text, into, x, y).", "{\"type\":\"object\",\"properties\":{" PATH_ "," PAGE_ ",\"changes\":{\"type\":\"array\",\"items\":{\"type\":\"object\",\"properties\":{\"do\":{\"type\":\"string\",\"enum\":[\"add\",\"set\",\"remove\",\"rename\",\"move\",\"front\",\"back\",\"insert\"]},\"kind\":{\"type\":\"string\"},\"name\":{\"type\":\"string\"},\"to\":{\"type\":\"string\"},\"into\":{\"type\":\"string\",\"description\":\"The card or tabs it belongs to\"},\"tab\":{\"type\":\"number\"},\"props\":{\"type\":\"object\",\"description\":\"For example {\\\"at\\\":\\\"0,40\\\",\\\"size\\\":\\\"200,38\\\",\\\"text\\\":\\\"Save\\\",\\\"icon\\\":\\\"save\\\"}\"},\"preset\":{\"type\":\"string\"},\"text\":{\"type\":\"string\"},\"x\":{\"type\":\"number\"},\"y\":{\"type\":\"number\"}},\"required\":[\"do\"]}}},\"required\":[\"path\",\"changes\"]}", false, [](const Json& in) {
            Work w = open(in);
            std::string o;
            if (in["changes"].kind != Json::Array || in["changes"].a.empty()) throw Wrong{"changes is a list with at least one step"};
            for (size_t k = 0; k < in["changes"].a.size(); k++) try { o += change(w.f, in["changes"].a[k]) + "\n"; } catch (Wrong& e) { throw Wrong{"Step " + std::to_string(k + 1) + ": " + e.why + ". Nothing was changed"}; }
            save(w);
            return Answer{o + problems(w), ""};
        }},
        {"write_form", "Write a whole form", "Replaces the text of a form or page. It has to be right, or nothing changes.", "{\"type\":\"object\",\"properties\":{" PATH_ "," PAGE_ ",\"text\":{\"type\":\"string\"}},\"required\":[\"path\",\"text\"]}", false, [](const Json& in) {
            Work w = open(in);
            std::string err;
            Form n;
            if (is_project(in["text"].text())) throw Wrong{"This is a whole project. Write its pages one by one"};
            if (!form_parse(n, in["text"].text().c_str(), err)) throw Wrong{err + ". Nothing was changed"};
            w.f = n;
            save(w);
            return Answer{"Written. " + problems(w), ""};
        }},
        {"pages", "Pages of a project", "Adds, removes or renames a page, or chooses the first one. Adding a page to a single form makes a project of it. Controls lead to a page with goes=<page>.", "{\"type\":\"object\",\"properties\":{" PATH_ ",\"do\":{\"type\":\"string\",\"enum\":[\"add\",\"remove\",\"rename\",\"start\"]},\"page\":{\"type\":\"string\"},\"to\":{\"type\":\"string\"},\"preset\":{\"type\":\"string\"}},\"required\":[\"path\",\"do\",\"page\"]}", false, [](const Json& in) {
            Json file = in;
            file.o.erase(std::remove_if(file.o.begin(), file.o.end(), [](const std::pair<std::string, Json>& q) { return q.first == "page"; }), file.o.end());
            Work w = open(file);
            const std::string what = in["do"].text(), page = in["page"].text();
            std::string said, err;
            if (!w.many) { if (what != "add") throw Wrong{"This file is one form without pages"}; w.many = true; w.p.title = w.f.title; w.p.pages.push_back({"home", form_text(w.f)}); w.page = 0; said = "The form is the page home now. "; }
            const int k = w.p.find(page);
            if (what == "add") {
                if (k >= 0) throw Wrong{"There is a page " + page + " already"};
                if (w.p.pages.size() >= 100) throw Wrong{"Too many pages"};
                Form n;
                form_parse(n, in["preset"].text().empty() ? ("megui form 1\nform title=" + form_quote(w.f.title) + " size=" + form_head(w.f, "size") + "\n").c_str() : known_preset(in["preset"].text()).text, err);
                if (n.theme.empty()) { n.theme = w.f.theme; n.palette = w.f.palette; }
                if (n.background.empty()) { n.background = w.f.background; n.shader = w.f.shader; n.backdrop = w.f.backdrop; }
                w.p.pages.push_back({page_name(w.p, page, -1), form_text(n)});
                said += "Added " + w.p.pages.back().name;
            } else {
                if (k < 0) throw Wrong{"There is no page \"" + page + "\""};
                if (what == "start") { w.p.start = k; said = "It starts with " + page; }
                else if (what == "remove") { if (w.p.pages.size() < 2) throw Wrong{"The last page stays"}; w.p.pages.erase(w.p.pages.begin() + k); if (w.p.start > k || w.p.start >= (int)w.p.pages.size()) w.p.start = std::max(0, w.p.start - 1); if (w.page >= k) w.page = 0; form_parse(w.f, w.p.pages[0].text.c_str(), err); w.page = 0; said = "Removed " + page; }
                else if (what == "rename") { const std::string to = page_name(w.p, in["to"].text(), k); w.p.pages[(size_t)k].name = to; for (auto& q : w.p.pages) { Form n; if (form_parse(n, q.text.c_str(), err)) { for (auto& i : n.items) if (i.goes == page) i.goes = to; q.text = form_text(n); } } form_parse(w.f, w.p.pages[(size_t)w.page].text.c_str(), err); said = "It is " + to + " now, also where controls lead to it"; }
                else throw Wrong{"do is add, remove, rename or start"};
            }
            save(w);
            return Answer{said + ".", ""};
        }},
        {"look_at_form", "Look at a form", "A picture of the form as it looks, and what overlaps or sticks out.", "{\"type\":\"object\",\"properties\":{" PATH_ "," PAGE_ "},\"required\":[\"path\"]}", true, [](const Json& in) {
            Work w = open(in);
            Answer a;
            a.text = problems(w);
            std::error_code e;
            const fs::path file = fs::temp_directory_path(e) / ("megui_mcp_" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + ".png");
            show(w.f, 45, utf8(file).c_str());
            if (!form_read(utf8(file).c_str(), a.picture)) a.text += "\nThere is no picture: " + std::string(mg_error());
            fs::remove(file, e);
            return a;
        }},
        {"form_code", "Code for a form", "A program that shows the form and reacts to its controls.", "{\"type\":\"object\",\"properties\":{" PATH_ ",\"language\":{\"type\":\"string\",\"enum\":[\"C++\",\"C\",\"C#\",\"Rust\",\"Lua\",\"Python\",\"JavaScript\",\"TypeScript\",\"Java\",\"Unity\",\"Luau\"]},\"embed\":{\"type\":\"boolean\",\"description\":\"With the form inside of the code, so the program needs no file\"}},\"required\":[\"path\",\"language\"]}", true, [](const Json& in) {
            Work w = open(in);
            const std::pair<const char*, int> L[] = {{"C++", MG_CODE_CPP}, {"C", MG_CODE_C}, {"C#", MG_CODE_CSHARP}, {"Rust", MG_CODE_RUST}, {"Lua", MG_CODE_LUA}, {"Python", MG_CODE_PYTHON}, {"JavaScript", MG_CODE_JAVASCRIPT}, {"TypeScript", MG_CODE_TYPESCRIPT}, {"Java", MG_CODE_JAVA}, {"Unity", MG_CODE_UNITY}, {"Luau", MG_CODE_LUAU}};
            for (auto& l : L) if (in["language"].text() == l.first) { w.f.path = w.p.path = utf8(w.path); return Answer{w.many ? project_code(w.p, l.second, in["embed"].b) : form_code(w.f, l.second, in["embed"].b), ""}; }
            throw Wrong{"There is no language \"" + in["language"].text() + "\""};
        }},
    };
    return all;
}

void setup(const std::string& me) {
    std::string esc;
    for (char c : me) { if (c == '\\') esc += '\\'; esc += c; }
    std::printf("Start each of these in the folder of your project.\n\n"
        "Claude Code\n  claude mcp add megui -- \"%s\"\n\n"
        "Claude for the desktop: Settings, Developer, Edit config\n  { \"mcpServers\": { \"megui\": { \"command\": \"%s\", \"args\": [\"--folder\", \"C:/your/project\"] } } }\n\n"
        "ChatGPT: in Codex\n  codex mcp add megui -- \"%s\"\n\n"
        "Gemini CLI\n  gemini mcp add megui \"%s\"\n\n"
        "GitHub Copilot: .vscode/mcp.json for Visual Studio Code, or .mcp.json beside the solution for Visual Studio\n  { \"servers\": { \"megui\": { \"type\": \"stdio\", \"command\": \"%s\", \"args\": [\"--folder\", \"${workspaceFolder}\"] } } }\n  Visual Studio does not know ${workspaceFolder}: write the folder there.\n", me.c_str(), esc.c_str(), me.c_str(), me.c_str(), esc.c_str());
}

int main(int argc, char** argv) {
    std::error_code e;
    folder = fs::current_path(e);
    std::vector<fs::path> args(argv, argv + argc);
#ifdef _WIN32
    if (LPWSTR* wide = CommandLineToArgvW(GetCommandLineW(), &argc)) { args.assign(wide, wide + argc); LocalFree(wide); } // folders in any language
#endif
    for (int k = 1; k < argc; k++) {
        const std::string a = utf8(args[(size_t)k]);
        if (a == "--setup") { setup(utf8(fs::absolute(args[0], e).make_preferred())); return 0; }
        if (a == "--folder" && k + 1 < argc) folder = args[(size_t)++k];
    }
    folder = fs::weakly_canonical(folder, e);
    if (!fs::is_directory(folder, e)) { std::fprintf(stderr, "There is no folder %s\n", utf8(folder).c_str()); return 2; }
#ifdef _WIN32
    _setmode(_fileno(stdin), _O_BINARY);
    _setmode(_fileno(stdout), _O_BINARY);
#endif
    std::string line;
    auto say = [](const std::string& s) { std::fwrite(s.data(), 1, s.size(), stdout); std::fputc('\n', stdout); std::fflush(stdout); };
    while (std::getline(std::cin, line)) {
        if (line.find_first_not_of(" \t\r") == line.npos) continue;
        Reader r{line};
        const Json m = r.value();
        if (!r.ok || m.kind != Json::Object) { say("{\"jsonrpc\":\"2.0\",\"id\":null,\"error\":{\"code\":-32700,\"message\":\"This is no JSON\"}}"); continue; }
        const std::string method = m["method"].text(), id = id_text(m["id"]);
        if (m["id"].kind == Json::Null) continue; // it wants no answer
        const Json& p = m["params"];
        auto answer = [&](const std::string& result) { say("{\"jsonrpc\":\"2.0\",\"id\":" + id + ",\"result\":" + result + "}"); };
        auto fail = [&](int code, const std::string& why) { say("{\"jsonrpc\":\"2.0\",\"id\":" + id + ",\"error\":{\"code\":" + std::to_string(code) + ",\"message\":" + str(why) + "}}"); };
        if (method == "initialize") {
            std::string v = "2025-06-18";
            for (const char* k : {"2024-11-05", "2025-03-26", "2025-06-18", "2025-11-25"}) if (p["protocolVersion"].text() == k) v = k;
            answer("{\"protocolVersion\":" + str(v) + ",\"capabilities\":{\"tools\":{}},\"serverInfo\":{\"name\":\"megui\",\"title\":\"MeGUI\",\"version\":" + str(mg_version()) + "},\"instructions\":\"MeGUI makes windows for programs. Read megui_guide once, start with a preset, change it with edit_form, and look at the result with look_at_form.\"}");
        } else if (method == "ping") answer("{}");
        else if (method == "tools/list") {
            std::string o;
            for (auto& t : tools()) o += (o.empty() ? "" : ",") + std::string("{\"name\":") + str(t.name) + ",\"title\":" + str(t.title) + ",\"description\":" + str(t.about) + ",\"inputSchema\":" + t.schema + ",\"annotations\":{\"readOnlyHint\":" + (t.reads ? "true" : "false") + ",\"destructiveHint\":" + (strcmp(t.name, "write_form") && strcmp(t.name, "edit_form") && strcmp(t.name, "pages") ? "false" : "true") + ",\"openWorldHint\":false}}";
            answer("{\"tools\":[" + o + "]}");
        } else if (method == "tools/call") {
            const Tool* t = nullptr;
            for (auto& q : tools()) if (p["name"].text() == q.name) t = &q;
            if (!t) { fail(-32602, "There is no tool \"" + p["name"].text() + "\""); continue; }
            try {
                const Answer a = t->run(p["arguments"]);
                answer("{\"content\":[" + (a.picture.empty() ? "" : "{\"type\":\"image\",\"mimeType\":\"image/png\",\"data\":\"" + base64(a.picture) + "\"},") + "{\"type\":\"text\",\"text\":" + str(a.text) + "}]}");
            } catch (const Wrong& w) { answer("{\"content\":[{\"type\":\"text\",\"text\":" + str(w.why) + "}],\"isError\":true}"); }
            catch (const std::exception& x) { answer("{\"content\":[{\"type\":\"text\",\"text\":" + str(x.what()) + "}],\"isError\":true}"); }
        } else fail(-32601, "There is no method \"" + method + "\"");
    }
    return 0;
}
