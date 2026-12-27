// Forms: read from text, shown with the normal controls, and asked for their values by name.
#include "form.h"

namespace mg {

const FormKindInfo FORM_KINDS[F_KIND_COUNT] = {
    {"label", "Label", "text-size", "Show", 160, 0, false, false, 0, "text style", "Normal|Dim|Accent|Title"},
    {"markdown", "Rich text", "align-left", "Show", 240, 0, false, false, 0, "text", ""},
    {"icon", "Icon", "star", "Show", 32, 32, true, false, 0, "icon style", "Normal|Dim|Accent"},
    {"badge", "Badge", "tag", "Show", 200, 0, false, false, 0, "text hint style", "Info|Success|Warning|Error"},
    {"separator", "Line", "minus", "Show", 240, 0, false, false, 0, "", ""},
    {"button", "Button", "play", "Input", 130, 32, true, false, 0, "text icon style", "Normal|Accent|Ghost|Danger|Glass"},
    {"toggle", "Switch", "toggle-on", "Input", 220, 0, false, false, 'b', "text value", ""},
    {"checkbox", "Checkbox", "check-square", "Input", 200, 0, false, false, 'b', "text value", ""},
    {"tile", "Tile", "grid", "Input", 210, 0, false, false, 'b', "text hint icon value", ""},
    {"radio", "Radio buttons", "circle", "Input", 200, 0, false, false, 'i', "items value", ""},
    {"combo", "Drop-down", "chevron-down", "Input", 240, 0, false, false, 'i', "text items value", ""},
    {"multi", "Multiple choice", "list", "Input", 240, 0, false, false, 'm', "text items value", ""},
    {"chips", "Chips", "tag", "Input", 280, 0, false, false, 'm', "items value", ""},
    {"rating", "Stars", "star", "Input", 240, 0, false, false, 'n', "text max value", ""},
    {"input", "Text box", "edit", "Input", 260, 0, false, false, 's', "text hint value style", "Normal|Password|Read only|Search"},
    {"textarea", "Text area", "file-text", "Input", 280, 110, true, false, 's', "value style", "Normal|Code|Read only"},
    {"number", "Number", "hash", "Input", 240, 0, false, false, 'n', "text min max step format value", ""},
    {"slider", "Slider", "sliders", "Input", 260, 0, false, false, 'n', "text min max format value", ""},
    {"range", "Range", "sliders", "Input", 260, 0, false, false, 'r', "text min max format value", ""},
    {"knob", "Knob", "disc", "Input", 90, 0, false, false, 'n', "text min max format value", ""},
    {"date", "Date", "calendar", "Input", 260, 0, false, false, 'd', "text value", ""},
    {"color", "Color", "palette", "Input", 260, 0, false, false, 'c', "text value", ""},
    {"key", "Key", "keyboard", "Input", 240, 0, false, false, 'k', "text value", ""},
    {"iconpicker", "Icon picker", "star", "Input", 240, 0, false, false, 's', "text value", ""},
    {"progress", "Progress", "refresh", "Data", 260, 0, false, false, 'n', "text min max value", ""},
    {"gauge", "Gauge", "gauge", "Data", 130, 0, false, false, 'n', "text min max format value", ""},
    {"spinner", "Spinner", "refresh", "Data", 32, 0, false, false, 0, "", ""},
    {"stat", "Big number", "trending-up", "Data", 190, 0, false, false, 's', "text hint value style", "Info|Success|Warning|Error"},
    {"list", "List", "list", "Data", 220, 140, true, false, 'i', "items icon value", ""},
    {"table", "Table", "table", "Data", 340, 170, true, false, 'i', "items value", ""},
    {"chart", "Chart", "chart", "Data", 320, 160, true, false, 0, "text items style", "Line|Area|Bars|Points"},
    {"donut", "Donut", "pie-chart", "Data", 300, 170, true, false, 0, "items", ""},
    {"card", "Card", "square", "Groups", 280, 180, true, true, 0, "text icon", ""},
    {"tabs", "Tabs", "folder", "Groups", 320, 220, true, true, 'i', "items value", ""},
};

namespace {
std::map<std::string, std::unique_ptr<Form>>& forms() { static std::map<std::string, std::unique_ptr<Form>> f; return f; }

const char* const THE_KEYS[] = {"text", "icon", "hint", "items", "value", "min", "max", "step", "style", "format", "tooltip", "page", "anchor", "enabled", "visible"};

// Numbers are read and written here, because the C library follows the language of the system.
bool read_num(const std::string& s, float& out) {
    size_t i = 0;
    while (i < s.size() && s[i] == ' ') i++;
    bool neg = false, any = false;
    if (i < s.size() && (s[i] == '-' || s[i] == '+')) neg = s[i++] == '-';
    double v = 0, part = .1;
    for (; i < s.size() && isdigit((u8)s[i]); i++) { v = v * 10 + (s[i] - '0'); any = true; }
    if (i < s.size() && s[i] == '.') for (i++; i < s.size() && isdigit((u8)s[i]); i++, part *= .1) { v += (s[i] - '0') * part; any = true; }
    if (!any) return false;
    v = std::min(v, 1e9);
    out = (float)(neg ? -v : v);
    return true;
}
float to_num(const std::string& s, float other = 0) { read_num(s, other); return other; }
bool to_bool(const std::string& s) { return s == "true" || s == "1" || s == "yes" || s == "on"; }
std::string lower(std::string s) { for (char& c : s) c = (char)tolower((u8)c); return s; }
bool has_word(const char* list, const std::string& w) {
    for (const char* p = list; (p = strstr(p, w.c_str())); p++) if ((p == list || p[-1] == ' ') && (!p[w.size()] || p[w.size()] == ' ')) return true;
    return false;
}
int index_in(const char* list, const std::string& s) {
    int n = 0;
    std::string word;
    for (const char* p = list;; p++) {
        if (*p == '|' || !*p) { if (!word.empty() && lower(word) == lower(s)) return n; n++; word.clear(); if (!*p) return -1; }
        else word += *p;
    }
}
std::string word_at(const char* list, int n) {
    for (; n > 0; n--) { list = strchr(list, '|'); if (!list) return ""; list++; }
    const char* e = strchr(list, '|');
    return e ? std::string(list, e) : std::string(list);
}
std::string name_of(const std::string& s) { // letters, digits and _, so it is a name in every language
    std::string o;
    for (char c : s) if (isalnum((u8)c) || c == '_') o += c; else if (c == ' ' || c == '-') o += '_';
    if (o.empty() || isdigit((u8)o[0])) o = "c" + o;
    return o.substr(0, 60);
}

std::string value_text(const FormItem& i) {
    char b[48];
    switch (FORM_KINDS[i.kind].value) {
    case 'b': return i.num[0] > .5f ? "true" : "false";
    case 'n': return form_num(i.num[0]);
    case 'r': return form_num(i.num[0]) + "," + form_num(i.num[1]);
    case 'i': case 'k': return std::to_string((int)i.num[0]);
    case 'm': { std::string o; for (int k = 0; k < 24; k++) if ((int)i.num[0] >> k & 1) o += (o.empty() ? "" : ",") + std::to_string(k); return o.empty() ? "none" : o; }
    case 's': return i.str;
    case 'c': snprintf(b, sizeof b, "#%08X", unhex({i.num[0], i.num[1], i.num[2], i.num[3]})); return b;
    case 'd': snprintf(b, sizeof b, "%04d-%02d-%02d", (int)i.num[0], (int)i.num[1], (int)i.num[2]); return b;
    default: return "";
    }
}
void value_set(FormItem& i, const std::string& s) {
    switch (FORM_KINDS[i.kind].value) {
    case 'b': i.num[0] = to_bool(s) ? 1.f : 0.f; break;
    case 'n': i.num[0] = to_num(s); break;
    case 'r': i.num[0] = to_num(s); i.num[1] = s.find(',') == std::string::npos ? i.num[1] : to_num(s.substr(s.find(',') + 1)); break;
    case 'i': i.num[0] = clampf(to_num(s), -1, 1e6f); break;
    case 'k': i.num[0] = clampf(to_num(s), 0, 400); break;
    case 'm': {
        int m = 0; float v = 0;
        for (size_t p = 0; p <= s.size();) { size_t e = std::min(s.find(',', p), s.size()); if (read_num(s.substr(p, e - p), v) && v >= 0 && v < 24) m |= 1 << (int)v; p = e + 1; }
        i.num[0] = (float)m;
        break;
    }
    case 's': i.str = s; break;
    case 'c': {
        std::string h = !s.empty() && s[0] == '#' ? s.substr(1) : s;
        if (h.size() == 6) h += "FF";
        if (h.size() != 8 || h.find_first_not_of("0123456789abcdefABCDEF") != std::string::npos) break;
        Col c = hex((u32)strtoul(h.c_str(), nullptr, 16));
        i.num[0] = c.r; i.num[1] = c.g; i.num[2] = c.b; i.num[3] = c.a;
        break;
    }
    case 'd': { const size_t a = s.find('-'), b = a == s.npos ? a : s.find('-', a + 1);
        float y = 0, m = 0, d = 0;
        if (b != s.npos && read_num(s.substr(0, a), y) && read_num(s.substr(a + 1, b - a - 1), m) && read_num(s.substr(b + 1), d) && y >= 1 && y < 10000 && m >= 1 && m < 13 && d >= 1 && d < 32) { i.num[0] = floorf(y); i.num[1] = floorf(m); i.num[2] = floorf(d); }
        break;
     }
    default: break;
    }
}
void fresh(FormItem& i, int kind) {
    const FormKindInfo& k = FORM_KINDS[kind];
    i.kind = kind; i.w = k.w; i.h = k.h;
    if (k.value == 'c') { i.num[0] = .24f; i.num[1] = .48f; i.num[2] = .95f; i.num[3] = 1; }
    if (k.value == 'd') { i.num[0] = 2026; i.num[1] = i.num[2] = 1; }
    if (k.value == 'r') i.num[1] = 100;
    if (kind == F_RATING) i.hi = 5;
    if (kind == F_LIST || kind == F_TABLE) i.num[0] = -1; // no row is chosen
}

std::string quote(const std::string& s) {
    bool plain = !s.empty();
    for (char c : s) if (!(isalnum((u8)c) || strchr("_-.,#%/+", c))) plain = false;
    if (plain) return s;
    std::string o = "\"";
    for (char c : s) { if (c == '"' || c == '\\') { o += '\\'; o += c; } else if (c == '\n') o += "\\n"; else if (c != '\r') o += c; }
    return o + "\"";
}
struct Pair { std::string key, value; bool word = false; }; // word: without a value
bool read_pairs(const std::string& line, std::vector<Pair>& out) { // words, and key=value
    size_t i = 0;
    while (true) {
        while (i < line.size() && (line[i] == ' ' || line[i] == '\t')) i++;
        if (i >= line.size() || (line[i] == '#' && (out.empty() || line[i - 1] == ' '))) return true;
        Pair p;
        while (i < line.size() && line[i] != '=' && line[i] != ' ' && line[i] != '\t') p.key += line[i++];
        if (i < line.size() && line[i] == '=') {
            i++;
            if (i < line.size() && line[i] == '"') {
                for (i++;; i++) {
                    if (i >= line.size()) return false; // the quote never ends
                    if (line[i] == '"') { i++; break; }
                    if (line[i] == '\\' && i + 1 < line.size()) { i++; p.value += line[i] == 'n' ? '\n' : line[i]; }
                    else p.value += line[i];
                }
            } else while (i < line.size() && line[i] != ' ' && line[i] != '\t') p.value += line[i++];
        } else { p.value = "true"; p.word = true; }
        out.push_back(p);
    }
}
bool two(const std::string& s, float& a, float& b) { size_t c = s.find(','); float x = 0, y = 0; if (c == std::string::npos || !read_num(s.substr(0, c), x) || !read_num(s.substr(c + 1), y)) return false; a = x; b = y; return true; }
void place(FormItem& i) { i.x = clampf(i.x, -10000, 10000); i.y = clampf(i.y, -10000, 10000); i.w = clampf(i.w, 8, 10000); i.h = clampf(i.h, 0, 10000); }
void write_items(const Form& f, int parent, int depth, std::string& o) {
    if (depth > 32) return;
    for (auto& i : f.items) if (i.parent == parent) {
        FormItem d;
        fresh(d, i.kind);
        o += std::string((size_t)depth * 2, ' ') + FORM_KINDS[i.kind].id + " " + i.name + " at=" + form_num(i.x) + "," + form_num(i.y) + " size=" + form_num(i.w) + "," + form_num(i.h);
        for (const char* k : THE_KEYS) { std::string v = form_prop(i, k); if (v != form_prop(d, k)) o += std::string(" ") + k + "=" + quote(v); }
        o += "\n";
        write_items(f, i.id, depth + 1, o);
    }
}

} // namespace

Form* form_get(const char* name) { auto it = forms().find(name ? name : ""); return it == forms().end() ? nullptr : it->second.get(); }
Form& form_make(const char* name) {
    auto& p = forms()[name ? name : ""];
    if (!p) { p = std::make_unique<Form>(); p->name = name ? name : ""; }
    return *p;
}
std::string form_num(float v) {
    if (!std::isfinite(v)) return "0";
    long long k = llroundf(clampf(v, -1e9f, 1e9f) * 1.f), t = llround((double)v * 1000);
    if (t % 1000 == 0) return std::to_string(k);
    std::string o = std::to_string(t < 0 ? -t : t);
    while (o.size() < 4) o = "0" + o;
    o.insert(o.size() - 3, ".");
    while (o.back() == '0') o.pop_back();
    return (t < 0 ? "-" : "") + o;
}
std::vector<std::string> form_lines(const std::string& s) {
    std::vector<std::string> v;
    for (size_t p = 0; p < s.size();) { size_t e = std::min(s.find('\n', p), s.size()); v.push_back(s.substr(p, e - p)); p = e + 1; }
    return v;
}
bool form_read(const char* path, std::string& out) {
    FILE* f = open_file(path, "rb");
    if (!f) return false;
    out.clear();
    char b[4096];
    for (size_t n; (n = fread(b, 1, sizeof b, f)) > 0 && out.size() < 16u << 20;) out.append(b, n);
    fclose(f);
    if (out.compare(0, 3, "\xEF\xBB\xBF") == 0) out.erase(0, 3);
    return true;
}
bool form_write(const char* path, const std::string& s) {
    FILE* f = open_file(path, "wb");
    if (!f) return false;
    bool ok = fwrite(s.data(), 1, s.size(), f) == s.size();
    return fclose(f) == 0 && ok;
}

std::string form_prop(const FormItem& i, const std::string& k) {
    if (k == "text") return i.text;
    if (k == "name") return i.name;
    if (k == "icon") return i.icon;
    if (k == "hint") return i.hint;
    if (k == "items") return i.items;
    if (k == "tooltip") return i.tooltip;
    if (k == "format") return i.format;
    if (k == "value") return value_text(i);
    if (k == "min") return form_num(i.lo);
    if (k == "max") return form_num(i.hi);
    if (k == "step") return form_num(i.step);
    if (k == "style") return lower(word_at(FORM_KINDS[i.kind].styles, i.style));
    if (k == "page") return std::to_string(i.page);
    if (k == "enabled") return i.enabled ? "true" : "false";
    if (k == "visible") return i.visible ? "true" : "false";
    if (k == "x") return form_num(i.x);
    if (k == "y") return form_num(i.y);
    if (k == "width") return form_num(i.w);
    if (k == "height") return form_num(i.h);
    if (k == "at") return form_num(i.x) + "," + form_num(i.y);
    if (k == "size") return form_num(i.w) + "," + form_num(i.h);
    if (k == "kind") return FORM_KINDS[i.kind].id;
    if (k == "anchor") {
        std::string o;
        for (auto& a : {std::make_pair(ANCHOR_LEFT, "left"), std::make_pair(ANCHOR_TOP, "top"), std::make_pair(ANCHOR_RIGHT, "right"), std::make_pair(ANCHOR_BOTTOM, "bottom")})
            if (i.anchor & a.first) o += (o.empty() ? "" : ",") + std::string(a.second);
        return o.empty() ? "none" : o;
    }
    return "";
}
bool form_prop_set(Form& f, FormItem& i, const std::string& k, const std::string& v) {
    if (k == "text") i.text = v;
    else if (k == "name") i.name = form_unique(f, v, i.id);
    else if (k == "icon") i.icon = v;
    else if (k == "hint") i.hint = v;
    else if (k == "items") i.items = v;
    else if (k == "tooltip") i.tooltip = v;
    else if (k == "format") { // it goes to printf: exactly one %f, and nothing longer than a label
        int marks = 0; bool ok = v.size() < 24;
        for (size_t p = 0; p < v.size(); p++) if (v[p] == '%') {
            if (p + 1 < v.size() && v[p + 1] == '%') { p++; continue; }
            size_t q = p + 1;
            if (q < v.size() && v[q] == '.') { q++; if (q < v.size() && isdigit((u8)v[q])) q++; }
            ok = ok && q < v.size() && v[q] == 'f'; marks++; p = q;
        }
        if (!v.empty() && (!ok || marks != 1)) return false;
        i.format = v;
    }
    else if (k == "value") value_set(i, v);
    else if (k == "min") i.lo = to_num(v, i.lo);
    else if (k == "max") i.hi = to_num(v, i.hi);
    else if (k == "step") i.step = std::max(0.f, to_num(v, i.step));
    else if (k == "style") { int n = index_in(FORM_KINDS[i.kind].styles, v); if (n < 0) return false; i.style = n; }
    else if (k == "page") i.page = (int)clampf(to_num(v), 0, 99);
    else if (k == "enabled") i.enabled = to_bool(v);
    else if (k == "visible") i.visible = to_bool(v);
    else if (k == "x") i.x = to_num(v, i.x);
    else if (k == "y") i.y = to_num(v, i.y);
    else if (k == "width") i.w = to_num(v, i.w);
    else if (k == "height") i.h = to_num(v, i.h);
    else if (k == "at") { if (!two(v, i.x, i.y)) return false; }
    else if (k == "size") { if (!two(v, i.w, i.h)) return false; }
    else if (k == "anchor") {
        i.anchor = 0;
        std::string s = "," + v + ",";
        if (s.find(",left,") != s.npos) i.anchor |= ANCHOR_LEFT;
        if (s.find(",top,") != s.npos) i.anchor |= ANCHOR_TOP;
        if (s.find(",right,") != s.npos) i.anchor |= ANCHOR_RIGHT;
        if (s.find(",bottom,") != s.npos) i.anchor |= ANCHOR_BOTTOM;
    }
    else return false;
    place(i);
    return true;
}
std::string form_unique(Form& f, const std::string& base, int except) {
    std::string n = name_of(base), o = n;
    auto taken = [&] { for (auto& i : f.items) if (i.id != except && i.name == o) return true; return false; };
    if (!taken()) return o;
    while (!n.empty() && isdigit((u8)n.back())) n.pop_back();
    if (n.empty()) n = "c";
    for (int k = 2; taken(); k++) o = n + std::to_string(k);
    return o;
}
FormItem& form_add(Form& f, int kind, int parent, float x, float y) {
    FormItem i;
    fresh(i, kind);
    const FormKindInfo& k = FORM_KINDS[kind];
    i.id = f.next++; i.parent = parent; i.x = x; i.y = y;
    i.name = form_unique(f, k.id);
    if (has_word(k.props, "text")) i.text = k.title;
    if (kind == F_MARKDOWN) i.text = "Some **bold** text and a [link](https://example.com).";
    if (kind == F_ICON) i.icon = "star";
    if (kind == F_TILE) { i.icon = "wifi"; i.hint = "On"; i.num[0] = 1; }
    if (kind == F_BADGE) i.hint = "New";
    if (kind == F_STAT) { i.str = "1,280"; i.hint = "+12%"; i.style = 1; }
    if (kind == F_GAUGE || kind == F_PROGRESS || kind == F_SLIDER || kind == F_KNOB) i.num[0] = 50;
    if (kind == F_RATING) i.num[0] = 4;
    if (kind == F_RANGE) { i.num[0] = 20; i.num[1] = 80; }
    if (kind == F_ICONPICKER) i.str = "star";
    if (kind == F_CHART) i.items = "3\n7\n4\n9\n6\n11\n8";
    else if (kind == F_DONUT) i.items = "Music = 40\nGames = 35\nWork = 25";
    else if (kind == F_TABLE) i.items = "Name | Size | Kind\nPhotos | 2.4 GB | Folder\nNotes | 12 KB | Text";
    else if (kind == F_TABS) i.items = "General\nMore";
    else if (has_word(k.props, "items")) i.items = "First\nSecond\nThird";
    f.items.push_back(i);
    return f.items.back();
}

bool form_parse(Form& f, const char* text, std::string& err) {
    Form n;
    n.name = f.name; n.path = f.path;
    std::string all = text ? text : "";
    std::vector<std::pair<int, int>> open; // indentation and id of the controls around this line
    int line = 0;
    bool head = false;
    auto fail = [&](const std::string& why) { err = "Line " + std::to_string(line) + ": " + why; return false; };
    for (auto& raw : form_lines(all)) {
        line++;
        std::string s = raw;
        if (!s.empty() && s.back() == '\r') s.pop_back();
        std::vector<Pair> p;
        if (!read_pairs(s, p)) return fail("a quote is missing at the end");
        if (p.empty()) continue;
        if (!head) {
            if (p[0].key != "megui" || p.size() < 3 || p[1].key != "form") return fail("this is not a MeGUI form");
            float v = 0;
            if (!read_num(p[2].key, v) || v > 1) return fail("this form was made by a newer version of MeGUI");
            head = true;
            continue;
        }
        if (p[0].key == "form") {
            for (size_t k = 1; k < p.size(); k++) {
                auto& q = p[k];
                if (q.key == "title") n.title = q.value;
                else if (q.key == "size") { if (!two(q.value, n.w, n.h)) return fail("size needs two numbers"); }
                else if (q.key == "theme") n.theme = q.value;
                else if (q.key == "background") n.background = q.value;
                else if (q.key == "titlebar") n.titlebar = to_bool(q.value);
                else if (q.key == "resize") n.resize = to_bool(q.value);
            }
            n.w = clampf(n.w, 80, 10000); n.h = clampf(n.h, 60, 10000);
            continue;
        }
        int kind = -1;
        for (int k = 0; k < F_KIND_COUNT; k++) if (p[0].key == FORM_KINDS[k].id) kind = k;
        if (kind < 0) return fail("there is no control called \"" + p[0].key + "\"");
        if (n.items.size() >= 5000) return fail("too many controls");
        int dent = (int)(s.find_first_not_of(" \t"));
        while (!open.empty() && open.back().first >= dent) open.pop_back();
        if (open.size() > 30) return fail("too many controls inside each other");
        FormItem i;
        fresh(i, kind);
        i.id = n.next++;
        if (!open.empty()) i.parent = open.back().second;
        size_t k = 1;
        i.name = form_unique(n, k < p.size() && p[k].word ? p[k++].key : std::string(FORM_KINDS[kind].id));
        std::string value; bool has = false;
        for (; k < p.size(); k++) { // the value last: it may need the items. What a newer version added is skipped
            if (p[k].key == "value") { value = p[k].value; has = true; }
            else if (p[k].key != "name") form_prop_set(n, i, p[k].key, p[k].value);
        }
        if (has) value_set(i, value);
        n.items.push_back(i);
        if (FORM_KINDS[kind].box) open.push_back({dent, i.id});
    }
    if (!head) { err = "The form is empty"; return false; }
    f = std::move(n);
    return true;
}
std::string form_text(const Form& f) {
    std::string o = "megui form 1\nform title=" + quote(f.title) + " size=" + form_num(f.w) + "," + form_num(f.h);
    if (!f.theme.empty()) o += " theme=" + quote(f.theme);
    if (!f.background.empty()) o += " background=" + quote(f.background);
    if (!f.titlebar) o += " titlebar=false";
    if (!f.resize) o += " resize=false";
    o += "\n";
    write_items(f, 0, 0, o);
    return o;
}

// ---- showing ------------------------------------------------------------------------------

static bool draw_text_box(FormItem& i, int room, const std::function<int(char*, int)>& f) {
    std::vector<char> b(i.str.size() + (size_t)room);
    memcpy(b.data(), i.str.c_str(), i.str.size() + 1);
    if (!f(b.data(), (int)b.size())) return false;
    i.str = b.data();
    return true;
}
static void draw_items(Form& f, int parent, int page, float ox, float oy, float dx, float dy, const FormView& view, int depth);

static bool draw_item(Form& f, FormItem& i, const Rect& r, float dx, float dy, const FormView& view, int depth) {
    const std::string label = i.text + "##" + i.name;
    const char* l = label.c_str();
    const char* fmt = i.format.empty() ? "%.0f" : i.format.c_str();
    std::vector<std::string> lines = form_lines(i.items);
    std::vector<const char*> it;
    for (auto& s : lines) it.push_back(s.c_str());
    const int n = (int)it.size();
    const float lo = i.lo, hi = i.hi > i.lo ? i.hi : i.lo + 1;
    int v = (int)i.num[0];
    bool ch = false;
    switch (i.kind) {
    case F_LABEL:
        if (i.style == 3) mg_heading(i.text.c_str());
        else if (i.style == 2) mg_text_colored(i.text.c_str(), unhex(T(MG_COL_ACCENT2)));
        else if (i.style == 1) mg_text_muted(i.text.c_str());
        else mg_text(i.text.c_str());
        break;
    case F_MARKDOWN: ch = mg_markdown(i.text.c_str()) != nullptr; break;
    case F_ICON: {
        Rect q = alloc(0, r.h);
        icon(i.icon.c_str(), q.cx(), q.cy(), std::min(q.w, q.h), T(i.style == 1 ? MG_COL_TEXT_DIM : i.style == 2 ? MG_COL_ACCENT2 : MG_COL_TEXT));
        set_last(hash_id(l), q, mouse_in(q));
        break;
    }
    case F_BADGE: mg_badge(l, i.hint.c_str(), i.style); break;
    case F_SEPARATOR: mg_separator(); break;
    case F_BUTTON: {
        const bool own = r.h > 0;
        if (own) mg_style_metric(MG_METRIC_ROW_HEIGHT, std::max(16.f, r.h - 4)); // a button is 4 higher than a row
        ch = mg_button_ex(l, i.icon.c_str(), i.style) != 0;
        if (own) mg_style_pop(1);
        break;
    }
    case F_TOGGLE: ch = mg_toggle(l, &v) != 0; i.num[0] = (float)v; break;
    case F_CHECKBOX: ch = mg_checkbox(l, &v) != 0; i.num[0] = (float)v; break;
    case F_TILE: ch = mg_tile(l, i.hint.c_str(), i.icon.c_str(), &v) != 0; i.num[0] = (float)v; break;
    case F_RADIO: for (int k = 0; k < n; k++) ch |= mg_radio((lines[(size_t)k] + "##" + i.name + std::to_string(k)).c_str(), &v, k) != 0; i.num[0] = (float)v; break;
    case F_COMBO: if (n) { v = std::max(-1, std::min(n - 1, v)); ch = mg_combo(l, &v, it.data(), n) != 0; i.num[0] = (float)v; } break;
    case F_MULTI: case F_CHIPS: if (n) {
        unsigned m = (unsigned)v;
        const int k = std::min(n, 24);
        ch = (i.kind == F_CHIPS ? mg_chips(l, it.data(), k, &m) : mg_multi_combo(l, &m, it.data(), k)) != 0;
        i.num[0] = (float)m;
        break;
    } break;
    case F_RATING: ch = mg_rating(l, &v, (int)clampf(i.hi, 1, 10)) != 0; i.num[0] = (float)v; break;
    case F_INPUT:
        ch = draw_text_box(i, 4096, [&](char* b, int c) { return i.style == 3 ? mg_search(l, b, c, i.hint.c_str()) : mg_input_text(l, b, c, i.hint.c_str(), i.style == 1 ? MG_TEXT_PASSWORD : i.style == 2 ? MG_TEXT_READ_ONLY : 0); });
        break;
    case F_TEXTAREA: ch = draw_text_box(i, 65536, [&](char* b, int c) { return mg_text_area(l, b, c, r.h > 0 ? r.h : 110, i.style == 1 ? MG_TEXT_CODE | MG_TEXT_LINE_NUMBERS : i.style == 2 ? MG_TEXT_READ_ONLY : 0); }); break;
    case F_NUMBER: ch = mg_number(l, &i.num[0], i.step > 0 ? i.step : 1, lo, hi, fmt) != 0; break;
    case F_SLIDER: ch = mg_slider_float(l, &i.num[0], lo, hi, fmt) != 0; break;
    case F_RANGE: ch = mg_range(l, &i.num[0], &i.num[1], lo, hi, fmt) != 0; break;
    case F_KNOB: ch = mg_knob(l, &i.num[0], lo, hi, fmt) != 0; break;
    case F_DATE: { int y = v, m = (int)i.num[1], d = (int)i.num[2]; ch = mg_date(l, &y, &m, &d) != 0; i.num[0] = (float)y; i.num[1] = (float)m; i.num[2] = (float)d; break; }
    case F_COLOR: ch = mg_color(l, i.num) != 0; break;
    case F_KEY: ch = mg_keybind(l, &v) != 0; i.num[0] = (float)v; break;
    case F_ICONPICKER: ch = draw_text_box(i, 64, [&](char* b, int c) { return mg_icon_picker(l, b, c); }); break;
    case F_PROGRESS: mg_progress(l, (i.num[0] - lo) / (hi - lo)); break;
    case F_GAUGE: mg_gauge(l, fmt_float(fmt, i.num[0]).c_str(), clampf((i.num[0] - lo) / (hi - lo), 0, 1)); break;
    case F_SPINNER: mg_spinner(std::min(r.w, 64.f)); break;
    case F_STAT: mg_stat(l, i.str.c_str(), i.hint.c_str(), i.style, nullptr, 0); break;
    case F_LIST:
        mg_scroll_begin(l, r.h > 0 ? r.h : 140);
        for (int k = 0; k < n; k++) if (mg_selectable((lines[(size_t)k] + "##" + std::to_string(k)).c_str(), i.icon.c_str(), v == k)) { i.num[0] = (float)k; ch = true; }
        mg_scroll_end();
        break;
    case F_TABLE: if (n) { // cells are separated by |, the first line is the header
        auto cells = [](const std::string& s) {
            std::vector<std::string> c;
            for (size_t p = 0; p <= s.size();) { size_t e = std::min(s.find('|', p), s.size()), a = p, b = e; while (a < b && s[a] == ' ') a++; while (b > a && s[b - 1] == ' ') b--; c.push_back(s.substr(a, b - a)); p = e + 1; }
            if (c.size() > 16) c.resize(16);
            return c;
        };
        std::vector<std::string> head = cells(lines[0]);
        std::vector<const char*> hp;
        for (auto& s : head) hp.push_back(s.c_str());
        mg_table_begin(l, hp.data(), (int)hp.size(), r.h > 0 ? r.h : 170);
        std::vector<int> order;
        for (int k = 1; k < n; k++) order.push_back(k);
        int col = -1, down = 0;
        mg_table_sort(&col, &down);
        if (col >= 0) std::stable_sort(order.begin(), order.end(), [&](int a, int b) {
            auto x = cells(lines[(size_t)(down ? b : a)]), y = cells(lines[(size_t)(down ? a : b)]);
            std::string p = (size_t)col < x.size() ? x[(size_t)col] : "", q = (size_t)col < y.size() ? y[(size_t)col] : "";
            float fp, fq;
            return read_num(p, fp) && read_num(q, fq) && fp != fq ? fp < fq : lower(p) < lower(q);
        });
        for (int k : order) {
            if (mg_table_row(v == k - 1)) { i.num[0] = (float)(k - 1); ch = true; }
            auto c = cells(lines[(size_t)k]);
            for (size_t q = 0; q < head.size(); q++) mg_table_cell(q < c.size() ? c[q].c_str() : "");
        }
        mg_table_end();
        break;
    } break;
    case F_CHART: {
        std::vector<float> y;
        for (auto& s : lines) y.push_back(to_num(s));
        mg_chart_begin(l, r.h > 0 ? r.h : 160, view.design ? MG_CHART_FIXED | MG_CHART_NO_LEGEND : MG_CHART_NO_LEGEND);
        if (!y.empty()) mg_chart_series(i.style, i.text.c_str(), nullptr, y.data(), (int)y.size());
        mg_chart_end();
        break;
    }
    case F_DONUT: {
        std::vector<std::string> names;
        std::vector<float> y;
        for (auto& s : lines) { size_t e = s.find('='); names.push_back(e == s.npos ? s : s.substr(0, s.find_last_not_of(" =", e) + 1)); y.push_back(e == s.npos ? 1 : std::max(0.f, to_num(s.substr(e + 1)))); }
        std::vector<const char*> p;
        for (auto& s : names) p.push_back(s.c_str());
        if (!p.empty()) mg_donut(l, p.data(), y.data(), (int)p.size(), r.h > 0 ? r.h : 170);
        break;
    }
    case F_CARD: {
        mg_panel_begin(l, i.icon.c_str(), r.h > 0 ? r.h : 180);
        i.inner = {top().x, top().y, top().w, 0};
        draw_items(f, i.id, -1, top().x, top().y, dx, dy, view, depth + 1);
        mg_panel_end();
        break;
    }
    case F_TABS: {
        if (n) { v = std::max(0, std::min(n - 1, v)); ch = mg_tabs(l, it.data(), n, &v) != 0; i.num[0] = (float)v; }
        clip_push({r.x - 8, top().y - 4, r.w + 16, std::max(0.f, r.b() - top().y + 8)});
        i.inner = {r.x, top().y, r.w, 0};
        id_push(std::to_string(v).c_str());
        draw_items(f, i.id, v, r.x, top().y, dx, dy, view, depth + 1);
        id_pop();
        clip_pop();
        top().y = std::max(top().y, r.b() + top().gap);
        break;
    }
    default: break;
    }
    return ch;
}

// dx, dy: how much larger the surroundings are than they were drawn. page -1 = all.
static void draw_items(Form& f, int parent, int page, float ox, float oy, float dx, float dy, const FormView& view, int depth) {
    float low = top().y;
    if (depth > 32) return;
    for (size_t k = 0; k < f.items.size(); k++) {
        FormItem& i = f.items[k];
        if (i.parent != parent) continue;
        i.shown = {};
        if ((page >= 0 && i.page != page) || (!i.visible && !view.design)) continue;
        const bool L = i.anchor & ANCHOR_LEFT, R = i.anchor & ANCHOR_RIGHT, U = i.anchor & ANCHOR_TOP, D = i.anchor & ANCHOR_BOTTOM;
        const float mx = L ? 0 : R ? dx : dx * .5f, my = U ? 0 : D ? dy : dy * .5f, gw = L && R ? dx : 0, gh = U && D && FORM_KINDS[i.kind].tall && i.h > 0 ? dy : 0;
        const Rect r{ox + i.x + mx, oy + i.y + my, std::max(8.f, i.w + gw), i.h > 0 ? std::max(8.f, i.h + gh) : 0};
        lay_push(Flow::V, r, M(MG_METRIC_GAP));
        const float gap = i.kind == F_RADIO ? 4.f : top().gap;
        top().gap = gap;
        const float a = g->alpha;
        if (!i.visible) g->alpha *= .35f;
        if (!i.enabled) mg_disabled_begin(1);
        const size_t depthId = g->ids.size();
        id_push(i.name.c_str());
        const bool ch = draw_item(f, i, r, gw, gh, view, depth);
        while (g->ids.size() > depthId) id_pop();
        if (!i.enabled) mg_disabled_end();
        if (!i.tooltip.empty() && !view.design && !FORM_KINDS[i.kind].box) mg_tooltip(i.tooltip.c_str());
        g->alpha = a;
        i.shown = {r.x, r.y, r.w, std::max({r.h, top().y - gap - r.y, 8.f})};
        lay_pop();
        if (ch && !view.design) i.event = true;
        low = std::max(low, i.shown.b() + top().gap);
    }
    top().y = low; // so the surroundings can scroll to everything
}

void form_draw(Form& f, const Rect& area, const FormView& view) {
    for (auto& i : f.items) { i.event = false; i.shown = {}; }
    id_push(("form:" + f.name).c_str());
    draw_items(f, 0, -1, area.x, area.y, area.w - f.w, area.h > 0 ? area.h - f.h : 0, view, 0);
    id_pop();
}

} // namespace mg

using namespace mg;

namespace {
FormItem* item(const char* form, const char* control) { Form* f = form_get(form); return f ? f->find(control) : nullptr; }
std::string answer; // the last text that was handed out
const char* give(std::string s) { answer = std::move(s); return answer.c_str(); }
}

extern "C" {

int mg_form_parse(const char* form, const char* text) {
    std::string err;
    const bool isNew = !form_get(form);
    if (form_parse(form_make(form), text, err)) return 1;
    if (isNew) forms().erase(form ? form : "");
    g_error = "Form: " + err;
    return 0;
}
int mg_form_load(const char* form, const char* path) {
    std::string s;
    if (!form_read(path, s)) { g_error = std::string("Cannot read ") + (path ? path : ""); return 0; }
    if (!mg_form_parse(form, s.c_str())) return 0;
    Form& f = form_make(form);
    f.path = path; f.file = s;
    return 1;
}
// Keeps what people entered; only what the file itself changed is taken over.
int mg_form_live(const char* form) {
    Form* f = form_get(form);
    if (!f || f->path.empty()) return 0;
    const auto now = std::chrono::steady_clock::now();
    if (now - f->looked < std::chrono::milliseconds(400)) return 0;
    f->looked = now;
    std::string s;
    if (!form_read(f->path.c_str(), s) || s == f->file) return 0;
    const bool first = f->file.empty();
    Form was, next;
    std::string err;
    if (first) { f->file = s; return 0; }
    if (!form_parse(next, s.c_str(), err)) return 0; // half written, or wrong: keep showing the old one
    form_parse(was, f->file.c_str(), err);
    for (auto& i : next.items) {
        const FormItem *o = f->find(i.name.c_str()), *w = was.find(i.name.c_str());
        if (o && w && o->kind == i.kind && w->kind == i.kind && form_prop(*w, "value") == form_prop(i, "value")) { memcpy(i.num, o->num, sizeof i.num); i.str = o->str; }
    }
    next.name = f->name; next.path = f->path; next.looked = now; next.file = s;
    if (next.theme == f->theme) next.themed = f->themed;
    *f = std::move(next);
    return 1;
}
int mg_form_save(const char* form, const char* path) {
    Form* f = form_get(form);
    if (!f || !form_write(path, form_text(*f))) { g_error = std::string("Cannot write ") + (path ? path : ""); return 0; }
    f->path = path;
    return 1;
}
const char* mg_form_source(const char* form) { Form* f = form_get(form); return give(f ? form_text(*f) : ""); }
void mg_form_free(const char* form) { forms().erase(form ? form : ""); }
int mg_form_size(const char* form, float* w, float* h) {
    Form* f = form_get(form);
    const float p = 2 * (g ? M(MG_METRIC_PADDING) : 14.f);
    if (w) *w = f ? f->w + p : 0;
    if (h) *h = f ? f->h + p + (f->titlebar ? (g ? M(MG_METRIC_HEADER_HEIGHT) : 54.f) : 0) : 0;
    return f != nullptr;
}
const char* mg_form_title(const char* form) { Form* f = form_get(form); return give(f ? f->title : ""); }

int mg_form_show(const char* form) {
    Form* f = form_get(form);
    if (!g || !f || g->lay.empty()) return 0;
    Layout& l = top();
    form_draw(*f, {l.x, l.y, l.w, std::max(0.f, l.bottom - l.y)}, {});
    int n = 0;
    for (auto& i : f->items) n += i.event;
    return n;
}
int mg_form_window(const char* form, unsigned flags) {
    Form* f = form_get(form);
    if (!g || !f || g->win) return 0;
    if (f->themed != g) { f->themed = g; if (!f->theme.empty()) mg_theme(f->theme.c_str()); }
    if (!f->background.empty() && flags & MG_WINDOW_FILL) mg_background(f->background.c_str());
    float w, h;
    mg_form_size(form, &w, &h);
    if (!f->resize) flags |= MG_WINDOW_NO_RESIZE;
    for (auto& i : f->items) i.event = false;
    int n = 0;
    if (mg_window_begin((f->title + "##" + f->name).c_str(), w, h, flags)) {
        if (f->titlebar) {
            mg_header_begin();
            mg_title(f->title.c_str(), "");
            if (flags & MG_WINDOW_FILL) { mg_header_right(); mg_window_controls(); }
            mg_header_end();
        }
        mg_content_begin();
        n = mg_form_show(form);
        mg_content_end();
    }
    mg_window_end();
    return n;
}

int mg_form_event(const char* form, const char* control) { FormItem* i = item(form, control); return i && i->event; }
const char* mg_form_event_name(const char* form, int index) {
    if (Form* f = form_get(form)) for (auto& i : f->items) if (i.event && index-- == 0) return give(i.name);
    return "";
}
float mg_form_number(const char* form, const char* control, int part) { FormItem* i = item(form, control); return i && part >= 0 && part < 4 ? i->num[part] : 0; }
int mg_form_set_number(const char* form, const char* control, int part, float value) {
    FormItem* i = item(form, control);
    if (!i || part < 0 || part > 3 || !std::isfinite(value)) return 0;
    i->num[part] = value;
    return 1;
}
const char* mg_form_text(const char* form, const char* control) {
    FormItem* i = item(form, control);
    if (!i) return "";
    const char v = FORM_KINDS[i->kind].value;
    if (v == 's') return give(i->str);
    if (v == 'i') { auto l = form_lines(i->items); const size_t k = (size_t)(int)i->num[0] + (i->kind == F_TABLE ? 1 : 0); return give(i->num[0] >= 0 && k < l.size() ? l[k] : ""); }
    return give(v ? form_prop(*i, "value") : i->text);
}
int mg_form_set_text(const char* form, const char* control, const char* text) {
    FormItem* i = item(form, control);
    if (!i || !text) return 0;
    const char v = FORM_KINDS[i->kind].value;
    if (v == 's') i->str = text;
    else if (v == 'i') {
        auto l = form_lines(i->items);
        auto at = std::find(l.begin() + (i->kind == F_TABLE && !l.empty() ? 1 : 0), l.end(), std::string(text));
        if (at == l.end()) return 0;
        i->num[0] = (float)(at - l.begin() - (i->kind == F_TABLE ? 1 : 0));
    } else i->text = text;
    return 1;
}
int mg_form_rect(const char* form, const char* control, float* r) {
    FormItem* i = item(form, control);
    if (!r || !i || i->shown.w <= 0) return 0;
    r[0] = i->shown.x; r[1] = i->shown.y; r[2] = i->shown.w; r[3] = i->shown.h;
    return 1;
}
const char* mg_form_get(const char* form, const char* control, const char* property) { FormItem* i = item(form, control); return give(i && property ? form_prop(*i, property) : ""); }
int mg_form_set(const char* form, const char* control, const char* property, const char* value) {
    Form* f = form_get(form);
    FormItem* i = f ? f->find(control) : nullptr;
    return i && property && value && form_prop_set(*f, *i, property, value);
}
const char* mg_form_code(const char* form, int language, int embed) { Form* f = form_get(form); return give(f ? form_code(*f, language, embed != 0) : ""); }

} // extern "C"
