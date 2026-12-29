// Forms: read from text, shown with the normal controls, and asked for their values by name.
#include "form.h"

namespace mg {

const FormKindInfo FORM_KINDS[F_KIND_COUNT] = {
    {"shape", "Shape", "star", "Create", 120, 120, true, false, 0, "style", "Box|Ellipse|Triangle|Star|Polygon|Heart|Cross|Ring"},
    {"drawing", "Drawing", "edit", "Create", 260, 180, true, false, 0, "", ""},
    {"particles", "Particles", "sparkles", "Create", 160, 160, true, false, 'n', "", ""},
    {"label", "Label", "text-size", "Show", 160, 0, false, false, 0, "text style", "Normal|Dim|Accent|Title|Shimmer|Wave|Rainbow|Gradient"},
    {"markdown", "Rich text", "align-left", "Show", 240, 0, false, false, 0, "text", ""},
    {"icon", "Icon", "star", "Show", 32, 32, true, false, 0, "icon style", "Normal|Dim|Accent"},
    {"badge", "Badge", "tag", "Show", 200, 0, false, false, 0, "text hint style", "Info|Success|Warning|Error"},
    {"separator", "Line", "minus", "Show", 240, 0, false, false, 0, "", ""},
    {"alert", "Message", "info", "Show", 300, 0, false, false, 0, "text hint style", "Info|Success|Warning|Error"},
    {"avatar", "Person", "user", "Show", 220, 0, false, false, 0, "text hint style", "Nothing|Online|Away|Busy"},
    {"steps", "Steps", "list-check", "Show", 320, 0, false, false, 'i', "items value", ""},
    {"crumbs", "Path", "chevron-right", "Show", 280, 0, false, false, 'i', "items value", ""},
    {"pages", "Page numbers", "layers", "Show", 280, 0, false, false, 'n', "max value", ""},
    {"keys", "Key caps", "keyboard", "Show", 180, 0, false, false, 0, "text hint", ""},
    {"skeleton", "Placeholder", "hourglass", "Show", 240, 60, true, false, 0, "style", "Text|Block|Round"},
    {"empty", "Empty state", "inbox", "Show", 280, 150, true, false, 0, "text hint icon", ""},
    {"effect", "Moving picture", "sparkles", "Show", 260, 140, true, false, 's', "value", ""},
    {"bubble", "Chat bubble", "chat", "Show", 300, 0, false, false, 0, "text hint style", "Theirs|Mine"},
    {"ticker", "Running text", "arrow-left", "Show", 320, 0, false, false, 0, "text step", ""},
    {"activity", "What happened", "clock", "Show", 300, 0, false, false, 'i', "items value", ""},
    {"faq", "Questions", "help", "Show", 340, 0, false, false, 'i', "items value", ""},
    {"price", "Price", "tag", "Show", 230, 0, false, false, 's', "text hint icon items value", ""},
    {"countdown", "Countdown", "hourglass", "Show", 340, 0, false, false, 'n', "text value", ""},
    {"qr", "QR code", "barcode", "Show", 150, 150, true, false, 's', "text value", ""},
    {"quote", "Quote", "quote", "Show", 320, 0, false, false, 0, "text hint", ""},
    {"codebox", "Code to copy", "code", "Show", 340, 0, false, false, 0, "text items", ""},
    {"voice", "Who speaks", "headphones", "Show", 230, 0, true, false, 'n', "text hint value style", "Person|Circle|Bars|Line"},
    {"model", "3D body", "box", "Show", 240, 200, true, false, 'n', "text step value style", "Ball|Cube|Gem|Pyramid|Ring|Cylinder|Knot|Wave"},
    {"button", "Button", "play", "Input", 130, 32, true, false, 0, "text icon style", "Normal|Accent|Ghost|Danger|Glass"},
    {"toggle", "Switch", "toggle-on", "Input", 220, 0, false, false, 'b', "text value", ""},
    {"checkbox", "Checkbox", "check-square", "Input", 200, 0, false, false, 'b', "text value", ""},
    {"tile", "Tile", "grid", "Input", 210, 0, false, false, 'b', "text hint icon value", ""},
    {"radio", "Radio buttons", "circle", "Input", 200, 0, false, false, 'i', "items value", ""},
    {"combo", "Drop-down", "chevron-down", "Input", 240, 0, false, false, 'i', "text items value", ""},
    {"multi", "Multiple choice", "list", "Input", 240, 0, false, false, 'm', "text items value", ""},
    {"chips", "Chips", "tag", "Input", 280, 0, false, false, 'm', "items value", ""},
    {"rating", "Stars", "star", "Input", 240, 0, false, false, 'n', "text max value", ""},
    {"segmented", "Segments", "layout", "Input", 280, 0, false, false, 'i', "text items value", ""},
    {"hold", "Hold to confirm", "lock", "Input", 220, 0, false, false, 0, "text icon step style", "Danger|Accent"},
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
    {"pin", "Code of digits", "hash", "Input", 320, 0, false, false, 's', "text max value style", "Digits|Hidden"},
    {"password", "Password", "lock", "Input", 280, 0, false, false, 's', "text hint value", ""},
    {"time", "Time", "clock", "Input", 260, 0, false, false, 's', "text value", ""},
    {"calendar", "Calendar", "calendar", "Input", 270, 0, false, false, 'd', "value", ""},
    {"joystick", "Joystick", "gamepad", "Input", 140, 150, true, false, 'r', "text", ""},
    {"slots", "Inventory", "grid", "Input", 330, 0, false, false, 'i', "text items max value", ""},
    {"equalizer", "Equalizer", "sliders", "Input", 340, 160, true, false, 's', "items min max value", ""},
    {"stepper", "Minus and plus", "plus", "Input", 260, 0, false, false, 'n', "text min max step format value", ""},
    {"like", "Heart", "heart", "Input", 120, 0, false, false, 'b', "text icon hint value", ""},
    {"swatches", "Color choice", "palette", "Input", 240, 0, false, false, 'i', "text items value", ""},
    {"compass", "Compass", "compass", "Input", 140, 150, true, false, 'n', "text value", ""},
    {"carousel", "Cards to swipe", "layers", "Input", 320, 170, true, false, 'i', "text items value", ""},
    {"wheel", "Wheel", "refresh", "Input", 180, 170, true, false, 'i', "text items value", ""},
    {"player", "Music player", "music", "Input", 360, 0, false, false, 'n', "text hint max value", ""},
    {"microphone", "Microphone", "mic", "Input", 200, 0, false, false, 'b', "text style", "Button|Round"},
    {"progress", "Progress", "refresh", "Data", 260, 0, false, false, 'n', "text min max value", ""},
    {"gauge", "Gauge", "gauge", "Data", 130, 0, false, false, 'n', "text min max format value", ""},
    {"spinner", "Spinner", "refresh", "Data", 32, 0, false, false, 0, "", ""},
    {"stat", "Big number", "trending-up", "Data", 190, 0, false, false, 's', "text hint value style", "Info|Success|Warning|Error"},
    {"list", "List", "list", "Data", 220, 140, true, false, 'i', "items icon value", ""},
    {"table", "Table", "table", "Data", 340, 170, true, false, 'i', "items value", ""},
    {"chart", "Chart", "chart", "Data", 320, 160, true, false, 0, "text items style", "Line|Area|Bars|Points"},
    {"donut", "Donut", "pie-chart", "Data", 300, 170, true, false, 0, "items", ""},
    {"health", "Health bar", "heart", "Data", 260, 0, false, false, 'n', "text icon max value style", "Health|Energy|Shield|Parts"},
    {"radar", "Radar", "target", "Data", 280, 210, true, false, 0, "items max", ""},
    {"visualizer", "Sound bars", "activity", "Data", 280, 80, true, false, 0, "style", "Bars|Mirror|Line|Dots"},
    {"battery", "Battery", "battery", "Data", 240, 0, false, false, 'n', "text value style", "Normal|Charging"},
    {"rings", "Rings", "target", "Data", 300, 150, true, false, 0, "text items max", ""},
    {"trend", "Number with history", "trending-up", "Data", 220, 0, false, false, 's', "text hint items value", ""},
    {"card", "Card", "square", "Groups", 280, 180, true, true, 0, "text icon", ""},
    {"tabs", "Tabs", "folder", "Groups", 320, 220, true, true, 'i', "items value", ""},
};

namespace {
std::map<std::string, std::unique_ptr<Form>>& forms() { static std::map<std::string, std::unique_ptr<Form>> f; return f; }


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
    if (kind == F_JOYSTICK) i.num[1] = 0;
    if (kind == F_PIN || kind == F_SLOTS) i.hi = 6;
    if (kind == F_EQUALIZER) { i.lo = -12; i.hi = 12; }
    if (kind == F_TIME) i.str = "12:00";
    if (kind == F_TICKER) i.step = 50;
    if (kind == F_FAQ) i.num[0] = -1;
    if (kind == F_RATING) i.hi = 5;
    if (kind == F_SHAPE) { i.lo = 45; i.hi = 5; i.step = 90; } // how far in the inner points are, points, direction of the gradient
    if (kind == F_PARTICLES) i.num[0] = 100;
    if (kind == F_PAGES) i.num[0] = 1;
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
bool read_color(const std::string& s, unsigned& out) { // #RRGGBB or #RRGGBBAA
    std::string h = !s.empty() && s[0] == '#' ? s.substr(1) : s;
    if (h.size() == 6) h += "FF";
    if (h.size() != 8 || h.find_first_not_of("0123456789abcdefABCDEF") != std::string::npos) return false;
    out = (unsigned)strtoul(h.c_str(), nullptr, 16);
    return true;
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
        for (const char* k : FORM_KEYS) { std::string v = form_prop(i, k); if (v != form_prop(d, k)) o += std::string(" ") + k + "=" + quote(v); }
        o += "\n";
        write_items(f, i.id, depth + 1, o);
    }
}

} // namespace

const std::vector<const char*> FORM_KEYS = {"text", "icon", "hint", "items", "value", "min", "max", "step", "style", "format", "tooltip", "page", "anchor", "enabled", "visible", "locked", "anim", "plays", "goes", "does", "sound", "enter",
    "opacity", "color", "accent", "fill", "edge", "radius", "line", "shadow", "glow", "font", "effect", "motion", "delay", "turn", "align", "mask", "cut", "fade", "fading"};
const std::vector<const char*> FORM_HEAD_KEYS = {"title", "size", "animations", "theme", "background", "backdrop", "titlebar", "resize", "opacity", "color", "accent", "fill", "edge", "radius", "line", "shadow", "font", "sounds", "music", "shader", "palette", "glass", "bloom"};
const char* const FORM_STYLE_KEYS[FORM_STYLE_COUNT] = {"opacity", "color", "accent", "fill", "edge", "radius", "line", "shadow", "glow", "font", "effect", "motion", "delay", "turn", "align", "mask", "cut", "fade", "fading"};
const char* const FORM_ALIGNS = "left|center|right";
const char* const FORM_MASKS = "none|round|ellipse|diamond|hexagon|star|heart|slant|arch|ticket";
const char* const FORM_FADES = "none|left|top|right|bottom|sides|ends|all";
int fade_sides(int f) { static const int S[] = {0, MG_SIDE_LEFT, MG_SIDE_TOP, MG_SIDE_RIGHT, MG_SIDE_BOTTOM, MG_SIDE_LEFT | MG_SIDE_RIGHT, MG_SIDE_TOP | MG_SIDE_BOTTOM, 15}; return f > 0 && f < 8 ? S[f] : 0; }
const char* const FORM_EFFECTS = "none|glow|edge|shine|pulse|ripple|breathe|neon|rainbow|chase|rings|sparkle|orbit|dash|corners|scan|embers|bubbles|electric|spotlight|burst";
const char* const FORM_MOTIONS = "none|fade|up|down|left|right|zoom|pop|drop|bounce|elastic|shrink|rise|glide";

std::string style_get(const FormStyle& s, const std::string& k) {
    auto color = [](unsigned c) { char b[16]; snprintf(b, sizeof b, "#%08X", c); return c ? std::string(b) : std::string(); };
    auto size = [](float v) { return v < 0 ? std::string() : form_num(v); };
    if (k == "opacity") return form_num(s.opacity);
    if (k == "color") return color(s.color);
    if (k == "accent") return color(s.accent);
    if (k == "fill") return color(s.fill);
    if (k == "edge") return color(s.edge);
    if (k == "radius") return size(s.radius);
    if (k == "line") return size(s.line);
    if (k == "shadow") return form_num(s.shadow);
    if (k == "glow") return form_num(s.glow);
    if (k == "font") return s.font > 0 ? form_num(s.font) : "";
    if (k == "effect") return word_at(FORM_EFFECTS, s.effect);
    if (k == "motion") return word_at(FORM_MOTIONS, s.motion);
    if (k == "delay") return form_num(s.delay);
    if (k == "turn") return form_num(s.turn);
    if (k == "align") return word_at(FORM_ALIGNS, s.align);
    if (k == "mask") return word_at(FORM_MASKS, s.mask);
    if (k == "cut") return form_num(s.cut);
    if (k == "fade") return word_at(FORM_FADES, s.fade);
    if (k == "fading") return form_num(s.fading);
    return "";
}
bool style_set(FormStyle& s, const std::string& k, const std::string& v) {
    auto color = [&](unsigned& c) {
        if (v.empty() || v == "none") { c = 0; return true; }
        unsigned n = 0;
        if (!read_color(v, n)) return false;
        c = n ? n : 0x01010100u; // 0 stands for the theme
        return true;
    };
    auto number = [&](float& to, float lo, float hi, float none) {
        if (v.empty()) { to = none; return true; }
        float n = 0;
        if (!read_num(v, n)) return false;
        to = clampf(n, lo, hi);
        return true;
    };
    auto word = [&](int& to, const char* list) { const int n = index_in(list, v.empty() ? "none" : v); if (n >= 0) to = n; return n >= 0; };
    if (k == "opacity") return number(s.opacity, 0, 100, 100);
    if (k == "color") return color(s.color);
    if (k == "accent") return color(s.accent);
    if (k == "fill") return color(s.fill);
    if (k == "edge") return color(s.edge);
    if (k == "radius") return number(s.radius, 0, 200, -1);
    if (k == "line") return number(s.line, 0, 20, -1);
    if (k == "shadow") return number(s.shadow, 0, 100, 0);
    if (k == "glow") return number(s.glow, 0, 100, 0);
    if (k == "font") { const bool ok = number(s.font, 0, 72, 0); if (s.font > 0) s.font = std::max(6.f, s.font); return ok; }
    if (k == "effect") return word(s.effect, FORM_EFFECTS);
    if (k == "motion") return word(s.motion, FORM_MOTIONS);
    if (k == "delay") return number(s.delay, 0, 10, 0);
    if (k == "turn") return number(s.turn, -360, 360, 0);
    if (k == "align") { const int n = index_in(FORM_ALIGNS, v.empty() ? "left" : v); if (n >= 0) s.align = n; return n >= 0; }
    if (k == "mask") return word(s.mask, FORM_MASKS);
    if (k == "cut") return number(s.cut, 0, 100, 30);
    if (k == "fade") return word(s.fade, FORM_FADES);
    if (k == "fading") return number(s.fading, 0, 100, 30);
    return false;
}
void style_theme(const FormStyle& s, bool window) {
    Col* c = g->th.c; float* m = g->th.m;
    if (s.color) { const Col k = hex(s.color); c[MG_COL_TEXT] = k; c[MG_COL_TEXT_DIM] = fade(k, .74f); c[MG_COL_TEXT_FAINT] = fade(k, .5f); }
    if (s.accent) {
        const Col k = hex(s.accent);
        c[MG_COL_ACCENT] = k; c[MG_COL_ACCENT2] = mix(k, {1, 1, 1, k.a}, .22f);
        c[MG_COL_ON_ACCENT] = k.r * .299f + k.g * .587f + k.b * .114f > .62f ? hex(0x14181BFF) : hex(0xFFFFFFFF);
    }
    if (s.fill) { const Col k = hex(s.fill); if (window) c[MG_COL_WINDOW] = k; else c[MG_COL_CARD] = c[MG_COL_FIELD] = k; }
    if (s.edge) c[MG_COL_BORDER] = hex(s.edge);
    if (s.line >= 0) m[MG_METRIC_BORDER_WIDTH] = s.line;
    if (s.font > 0) m[MG_METRIC_FONT_SIZE] = s.font;
    if (s.radius >= 0) {
        if (window) m[MG_METRIC_WINDOW_RADIUS] = s.radius;
        else m[MG_METRIC_CARD_RADIUS] = m[MG_METRIC_FIELD_RADIUS] = m[MG_METRIC_BUTTON_RADIUS] = s.radius;
    }
}

void form_fresh(FormItem& i, int kind) { fresh(i, kind); }
bool form_read_num(const std::string& s, float& out) { return read_num(s, out); }
bool form_read_color(const std::string& s, unsigned& out) { return read_color(s, out); }
Form* form_get(const char* name) {
    auto it = forms().find(name ? name : "");
    if (it != forms().end()) return it->second.get();
    Project* p = project_get(name);
    return p ? project_form(*p, p->now) : nullptr;
}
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
struct Inside { std::string text, source; };
static std::map<std::string, Inside>& embedded() { static auto* m = new std::map<std::string, Inside>; return *m; } // it is filled before main starts
static std::string last_part(const std::string& path) { const size_t p = path.find_last_of("/\\"); return p == path.npos ? path : path.substr(p + 1); }
bool form_embedded(const char* path, std::string& out, std::string& source) {
    const std::string name = last_part(path ? path : "");
    auto it = embedded().find(name);
    if (it != embedded().end()) { out = it->second.text; source = it->second.source; return true; }
    return !name.empty() && resource_read(name.c_str(), out);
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
    if (k == "locked") return i.locked ? "true" : "false";
    if (k == "x") return form_num(i.x);
    if (k == "y") return form_num(i.y);
    if (k == "width") return form_num(i.w);
    if (k == "height") return form_num(i.h);
    if (k == "at") return form_num(i.x) + "," + form_num(i.y);
    if (k == "size") return form_num(i.w) + "," + form_num(i.h);
    if (k == "kind") return FORM_KINDS[i.kind].id;
    if (k == "anim") return anim_text(i);
    if (k == "plays") return plays_text(i);
    if (k == "goes") return i.goes;
    if (k == "does") return i.does;
    if (k == "enter") return i.enter;
    if (k == "sound") return i.sound;
    if (k == "anchor") {
        std::string o;
        for (auto& a : {std::make_pair(ANCHOR_LEFT, "left"), std::make_pair(ANCHOR_TOP, "top"), std::make_pair(ANCHOR_RIGHT, "right"), std::make_pair(ANCHOR_BOTTOM, "bottom")})
            if (i.anchor & a.first) o += (o.empty() ? "" : ",") + std::string(a.second);
        return o.empty() ? "none" : o;
    }
    return style_get(i.look, k);
}
std::string form_head(const Form& f, const std::string& k) {
    if (k == "title") return f.title;
    if (k == "size") return form_num(f.w) + "," + form_num(f.h);
    if (k == "width") return form_num(f.w);
    if (k == "height") return form_num(f.h);
    if (k == "theme") return f.theme;
    if (k == "background") return f.background;
    if (k == "backdrop") return form_num(f.backdrop);
    if (k == "titlebar") return f.titlebar ? "true" : "false";
    if (k == "resize") return f.resize ? "true" : "false";
    if (k == "path") return f.path;
    if (k == "animations") return clips_text(f);
    if (k == "sounds") return f.sounds;
    if (k == "music") return f.music;
    if (k == "shader") return f.shader;
    if (k == "palette") return f.palette;
    if (k == "glass") return f.glass;
    if (k == "bloom") return f.bloom;
    return style_get(f.look, k);
}
bool form_head_set(Form& f, const std::string& k, const std::string& v) {
    if (k == "title") f.title = v;
    else if (k == "size") { if (!two(v, f.w, f.h)) return false; }
    else if (k == "width") f.w = to_num(v, f.w);
    else if (k == "height") f.h = to_num(v, f.h);
    else if (k == "theme") f.theme = v;
    else if (k == "background") f.background = v;
    else if (k == "backdrop") f.backdrop = clampf(to_num(v, 70), 0, 100);
    else if (k == "titlebar") f.titlebar = to_bool(v);
    else if (k == "resize") f.resize = to_bool(v);
    else if (k == "animations") clips_read(f, v);
    else if (k == "sounds") f.sounds = v.substr(0, 60);
    else if (k == "music") f.music = v.substr(0, 60);
    else if (k == "shader") f.shader = v.substr(0, 20000);
    else if (k == "palette") f.palette = v.substr(0, 12000);
    else if (k == "glass") f.glass = v == "none" ? "" : v.substr(0, 30);
    else if (k == "bloom") f.bloom = v.substr(0, 30);
    else if (k == "play") return form_play(f, v); // so every language can do it
    else if (k == "stop") return form_stop(f, v);
    else return style_set(f.look, k, v);
    f.w = clampf(f.w, 80, 10000); f.h = clampf(f.h, 60, 10000);
    return true;
}
bool form_prop_set(Form& f, FormItem& i, const std::string& k, const std::string& v) {
    if (k == "text") i.text = v;
    else if (k == "name") form_rename(f, i, v);
    else if (k == "icon") i.icon = v;
    else if (k == "hint") i.hint = v;
    else if (k == "items") i.items = v;
    else if (k == "tooltip") i.tooltip = v;
    else if (k == "anim") anim_read(i, v);
    else if (k == "plays") plays_read(i, v);
    else if (k == "goes") i.goes = v.substr(0, 1000);
    else if (k == "does") { i.does.clear(); for (char c : v.substr(0, 200)) if ((u8)c >= 32) i.does += c; }
    else if (k == "enter") i.enter = v.substr(0, 200);
    else if (k == "sound") i.sound = v.substr(0, 60);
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
    else if (k == "locked") i.locked = to_bool(v);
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
    else return style_set(i.look, k, v);
    place(i);
    return true;
}
void form_rename(Form& f, FormItem& i, const std::string& name) { // Enter still presses it
    const std::string was = i.name;
    i.name = form_unique(f, name, i.id);
    for (auto& o : f.items) if (!was.empty() && o.enter == was) o.enter = i.name;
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
    if (kind == F_SHAPE) i.style = 3;
    if (kind == F_PARTICLES) i.items = particles_text(Particles());
    if (kind == F_TILE) { i.icon = "wifi"; i.hint = "On"; i.num[0] = 1; }
    if (kind == F_BADGE) i.hint = "New";
    if (kind == F_ALERT) { i.text = "Good to know"; i.hint = "Something people should read."; }
    if (kind == F_AVATAR) { i.text = "Ada Lovelace"; i.hint = "Engineer"; i.style = 1; }
    if (kind == F_PAGES) { i.hi = 10; i.num[0] = 1; }
    if (kind == F_KEYS) { i.text = "Search"; i.hint = "Ctrl+K"; }
    if (kind == F_EMPTY) { i.text = "Nothing here yet"; i.hint = "What you add shows up here."; i.icon = "inbox"; }
    if (kind == F_BUBBLE) { i.text = "See you at eight?"; i.hint = "Ada | 19:42"; }
    if (kind == F_TICKER) i.text = "Something new, something loud, something that runs through";
    if (kind == F_PRICE) { i.text = "Pro"; i.hint = "$20 | a month"; i.icon = "Most chosen"; i.str = "Take Pro"; }
    if (kind == F_COUNTDOWN) { i.text = "It starts in"; i.num[0] = 93784; }
    if (kind == F_QR) { i.text = ""; i.str = "https://github.com/taithedev/MeGUI"; }
    if (kind == F_HOLD) { i.text = "Hold to delete"; i.icon = "trash"; }
    if (kind == F_PIN) i.text = "Code from your phone";
    if (kind == F_PASSWORD) i.hint = "At least 12 characters";
    if (kind == F_SLOTS) { i.text = "Bag"; i.num[0] = 0; }
    if (kind == F_EQUALIZER) i.str = "3,5,2,-1,-2,1,4,6";
    if (kind == F_HEALTH) { i.icon = "heart"; i.num[0] = 75; }
    if (kind == F_ACTIVITY) i.num[0] = 2;
    if (kind == F_FAQ) i.num[0] = 0;
    if (kind == F_EFFECT) i.str = "galaxy";
    if (kind == F_QUOTE) { i.text = "It is done when nothing is left to take away."; i.hint = "Somebody who took things away"; }
    if (kind == F_CODEBOX) i.text = "hello.py";
    if (kind == F_VOICE) { i.text = "Ada"; i.hint = "Listening"; }
    if (kind == F_MODEL) i.text = "";
    if (kind == F_STEPPER) { i.text = "Guests"; i.hi = 12; i.num[0] = 2; }
    if (kind == F_LIKE) { i.text = ""; i.icon = "heart"; i.hint = "128"; i.num[0] = 1; }
    if (kind == F_COMPASS) i.num[0] = 45;
    if (kind == F_CAROUSEL || kind == F_WHEEL) i.text = "";
    if (kind == F_WHEEL) i.num[0] = 2;
    if (kind == F_PLAYER) { i.text = "Night bus"; i.hint = "MeGUI"; i.hi = 214; i.num[0] = 73; }
    if (kind == F_BATTERY) i.num[0] = 72;
    if (kind == F_TREND) { i.text = "Visitors"; i.str = "8,412"; i.hint = "+4.1%"; }
    if (kind == F_STEPS) i.num[0] = 1;
    if (kind == F_CRUMBS) i.num[0] = 2;
    if (kind == F_STAT) { i.str = "1,280"; i.hint = "+12%"; i.style = 1; }
    if (kind == F_GAUGE || kind == F_PROGRESS || kind == F_SLIDER || kind == F_KNOB) i.num[0] = 50;
    if (kind == F_RATING) i.num[0] = 4;
    if (kind == F_RANGE) { i.num[0] = 20; i.num[1] = 80; }
    if (kind == F_ICONPICKER) i.str = "star";
    if (kind == F_CHART) i.items = "3\n7\n4\n9\n6\n11\n8";
    else if (kind == F_DONUT) i.items = "Music = 40\nGames = 35\nWork = 25";
    else if (kind == F_TABLE) i.items = "Name | Size | Kind\nPhotos | 2.4 GB | Folder\nNotes | 12 KB | Text";
    else if (kind == F_TABS) i.items = "General\nMore";
    else if (kind == F_ACTIVITY) i.items = "Ordered | Paid by card | 9:02\nPacked | In the warehouse | 11:40\nOn its way | Arrives tomorrow | 14:15\nAt your door";
    else if (kind == F_FAQ) i.items = "Can I stop at any time? | Yes, with one click. You keep what you made.\nIs there a free plan? | Yes, and it stays free.\nWho sees my data? | Only you.";
    else if (kind == F_PRICE) i.items = "Everything in Free\n5 people at once\nExtra icons and sounds\n- A phone call at night";
    else if (kind == F_SEGMENTED) i.items = "Day\nWeek\nMonth";
    else if (kind == F_SLOTS) i.items = "sword\nshield\nheart = 5\nkey = 2\nstar = 12\n\n\n\n\n\n\n";
    else if (kind == F_EQUALIZER) i.items = "60\n150\n400\n1k\n2k\n5k\n10k\n16k";
    else if (kind == F_RADAR) i.items = "Speed = 80\nPower = 55\nRange = 70\nArmor = 40\nLuck = 90\nMagic = 60";
    else if (kind == F_CODEBOX) i.items = "for name in people:\n    print(\"Hello\", name)";
    else if (kind == F_SWATCHES) i.items = "#3B82F6\n#12A594\n#E9A23B\n#E5484D\n#8E4EC6\n#6B7280";
    else if (kind == F_CAROUSEL) i.items = "map-pin | Lisbon | Three nights, by the water\ncloud-sun | Oslo | Long days in June\nstar | Kyoto | Gardens before breakfast";
    else if (kind == F_WHEEL) i.items = "Monday\nTuesday\nWednesday\nThursday\nFriday\nSaturday\nSunday";
    else if (kind == F_RINGS) i.items = "Move = 82\nTrain = 60\nStand = 45";
    else if (kind == F_TREND) i.items = "4\n6\n5\n9\n8\n12\n11\n15";
    else if (kind == F_CRUMBS) i.items = "Home\nProjects\nMeGUI";
    else if (kind == F_STEPS) i.items = "Account\nAddress\nDone";
    else if (has_word(k.props, "items")) i.items = "First\nSecond\nThird";
    f.items.push_back(i);
    return f.items.back();
}

std::string form_quote(const std::string& s) { return quote(s); }
bool form_words(const std::string& line, std::vector<std::pair<std::string, std::string>>& out) { std::vector<Pair> p; if (!read_pairs(line, p)) return false; for (auto& q : p) if (!q.word) out.push_back({q.key, q.value}); return true; }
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
                if (!form_head_set(n, q.key, q.value) && q.key == "size") return fail("size needs two numbers"); // what a newer version added is skipped
            }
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
    const Form d;
    std::string o = "megui form 1\nform title=" + quote(f.title) + " size=" + form_num(f.w) + "," + form_num(f.h);
    for (const char* k : FORM_HEAD_KEYS) if (strcmp(k, "title") && strcmp(k, "size")) { const std::string v = form_head(f, k); if (v != form_head(d, k)) o += std::string(" ") + k + "=" + quote(v); }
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
void turn_point(const Turn& t, float px, float py, float& x, float& y) { // where a point was before everything around px, py was turned
    const float a = -t.angle * PI / 180, dx = x - px, dy = y - py, sx = std::max(.001f, t.sx), sy = std::max(.001f, t.sy);
    x = px + (dx * cosf(a) - dy * sinf(a)) / sx; y = py + (dx * sinf(a) + dy * cosf(a)) / sy;
}

static bool draw_item(Form& f, FormItem& i, const Rect& r, float dx, float dy, const FormView& view, int depth, const Theme& around, float reveal) { // around: the theme without what this control changes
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
    case F_SHAPE: {
        const Rect q = alloc(0, r.h > 0 ? r.h : 120);
        const FormStyle& s = i.look;
        const Col a = s.fill ? hex(s.fill) : T(MG_COL_ACCENT), b = s.accent ? hex(s.accent) : a, e = s.edge ? hex(s.edge) : T(MG_COL_TEXT), dark{0, 0, 0, .3f + s.shadow * .005f};
        const float thick = std::max(0.f, s.line), rd = std::max(0.f, s.radius), in = clampf(i.lo, 2, 98) / 100;
        const int points = i.style == 1 || i.style == 7 ? (int)FIG_ELLIPSE : i.style == 2 ? 3 : i.style == 5 ? (int)FIG_HEART : i.style == 6 ? (int)FIG_CROSS : (int)clampf(i.hi, 3, 24);
        const float inner = i.style == 3 || i.style == 6 || i.style == 7 ? in : 1.f, em = g->emit;
        if (i.style == 0) {
            if (s.shadow > 0) shadow({q.x, q.y + s.shadow * .06f, q.w, q.h}, rd, 6 + s.shadow * .3f, dark);
            if (s.glow > 0) shadow(q, rd, 6 + s.glow * .3f, fade(a, .3f + s.glow * .007f));
            g->emit = s.glow / 100;
            const float w = i.step * PI / 180;
            const bool down = fabsf(sinf(w)) >= fabsf(cosf(w)), back = (down ? sinf(w) : cosf(w)) < 0;
            gradient(q, rd, back ? b : a, back ? a : b, down);
            if (thick > 0) border(q, rd, thick, e);
        } else {
            if (s.shadow > 0) figure({q.x, q.y + s.shadow * .06f, q.w, q.h}, points, inner, dark, dark, 0, rd, 0, dark, 3 + s.shadow * .15f);
            if (s.glow > 0) { const Col c = fade(a, .3f + s.glow * .007f); figure(q, points, inner, c, c, 0, rd, 0, c, 3 + s.glow * .15f); }
            g->emit = s.glow / 100;
            figure(q, points, inner, a, b, i.step, rd, thick, e);
        }
        g->emit = em;
        set_last(hash_id(l), q, mouse_in(q));
        break;
    }
    case F_DRAW: { const Rect q = alloc(0, r.h > 0 ? r.h : 180); strokes_draw(strokes_read(i.items), q, reveal); set_last(hash_id(l), q, mouse_in(q)); break; }
    case F_PARTICLES: {
        const Rect q = alloc(0, r.h > 0 ? r.h : 160);
        particles_draw(particles_read(i.items), q, i.num[0], view.clip ? view.time : g->animOn ? g->time : .7f, i.id);
        set_last(hash_id(l), q, mouse_in(q));
        break;
    }
    case F_LABEL:
        g->align = (float)i.look.align * .5f;
        if (i.style > 3) { const char* const HOW[] = {"shimmer", "wave", "rainbow", "gradient"}; mg_text_effect(i.text.c_str(), HOW[std::min(i.style - 4, 3)], i.look.font > 0 ? i.look.font : fsz() + 5); }
        else if (i.style == 3) mg_heading(i.text.c_str());
        else if (i.style == 2) mg_text_colored(i.text.c_str(), unhex(T(MG_COL_ACCENT2)));
        else if (i.style == 1) mg_text_muted(i.text.c_str());
        else mg_text(i.text.c_str());
        g->align = 0;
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
    case F_ALERT: mg_alert(l, i.hint.c_str(), i.style, nullptr); break;
    case F_AVATAR: mg_person(l, i.hint.c_str(), i.style); break;
    case F_STEPS: if (n) { v = std::max(0, std::min(n, v)); ch = mg_steps(l, it.data(), n, &v) != 0; i.num[0] = (float)v; } break;
    case F_CRUMBS: if (n) { const int k = mg_breadcrumbs(l, it.data(), n); if (k >= 0) { ch = true; i.num[0] = (float)k; } } break;
    case F_PAGES: ch = mg_pages(l, &v, (int)clampf(i.hi, 1, 9999)) != 0; i.num[0] = (float)v; break;
    case F_KEYS: mg_key_caps(i.hint.c_str(), l); break;
    case F_SKELETON: mg_skeleton(i.style, 0, r.h > 0 ? r.h : 60); break;
    case F_EMPTY: mg_empty(i.icon.c_str(), i.text.c_str(), i.hint.c_str(), r.h > 0 ? r.h : 150); break;
    case F_EFFECT: {
        const Rect q = alloc(0, r.h > 0 ? r.h : 140);
        rect(q, M(MG_METRIC_CARD_RADIUS), T(MG_COL_BACKGROUND));
        effect(i.str.c_str(), q, M(MG_METRIC_CARD_RADIUS), 1);
        if (i.look.edge || i.look.line > 0) border(q, M(MG_METRIC_CARD_RADIUS), M(MG_METRIC_BORDER_WIDTH), T(MG_COL_BORDER));
        set_last(hash_id(l), q, mouse_in(q));
        break;
    }
    case F_BUBBLE: case F_PRICE: { // the hint has two parts: name | time, and price | for how long
        auto trim = [](const std::string& s) { const size_t a = s.find_first_not_of(' '), b = s.find_last_not_of(' '); return a == s.npos ? std::string() : s.substr(a, b - a + 1); };
        const size_t c = i.hint.find('|');
        const std::string one = trim(i.hint.substr(0, c)), other = c == i.hint.npos ? "" : trim(i.hint.substr(c + 1));
        if (i.kind == F_BUBBLE) mg_bubble(i.text.c_str(), one.c_str(), other.c_str(), i.style == 1);
        else ch = mg_price(l, one.c_str(), other.c_str(), i.icon.c_str(), it.data(), n, i.str.c_str()) != 0;
        break;
    }
    case F_TICKER: mg_ticker(l, i.text.c_str(), i.step); break;
    case F_ACTIVITY: if (n) mg_activity(l, it.data(), n, v); break;
    case F_FAQ: if (n) {
        std::vector<std::string> q, a;
        for (auto& s : lines) { const size_t c = s.find('|'); q.push_back(s.substr(0, c == s.npos ? c : s.find_last_not_of(' ', c ? c - 1 : 0) + 1)); a.push_back(c == s.npos ? "" : s.substr(std::min(s.size(), s.find_first_not_of(' ', c + 1)))); }
        std::vector<const char*> qp, ap;
        for (int k = 0; k < n; k++) { qp.push_back(q[(size_t)k].c_str()); ap.push_back(a[(size_t)k].c_str()); }
        ch = mg_faq(l, qp.data(), ap.data(), n, &v) != 0; i.num[0] = (float)v;
        break;
    } break;
    case F_COUNTDOWN: {
        if (!view.design && i.num[0] > 0) { i.num[0] = std::max(0.f, i.num[0] - g->dt); g->animating = true; ch = i.num[0] <= 0; } // it says so once, at the end
        mg_countdown(l, i.num[0]);
        break;
    }
    case F_QR: mg_qr(l, i.str.c_str(), std::min(r.w, (r.h > 0 ? r.h : 150) - (i.text.empty() ? 0.f : 22.f))); break;
    case F_SEGMENTED: if (n) { ch = mg_segmented(l, it.data(), n, &v) != 0; i.num[0] = (float)v; } break;
    case F_HOLD: ch = mg_hold(l, i.icon.c_str(), i.step, i.style) != 0; break;
    case F_PIN: ch = draw_text_box(i, 32, [&](char* b, int c) { return mg_pin(l, b, c, (int)clampf(i.hi, 1, 12), i.style == 1 ? MG_TEXT_PASSWORD : 0); }); break;
    case F_PASSWORD: ch = draw_text_box(i, 1024, [&](char* b, int c) { return mg_password(l, b, c, i.hint.c_str()); }); break;
    case F_TIME: {
        const size_t c = i.str.find(':');
        int hh = (int)clampf(to_num(i.str.substr(0, c)), 0, 23), mm = c == i.str.npos ? 0 : (int)clampf(to_num(i.str.substr(c + 1)), 0, 59);
        ch = mg_clock(l, &hh, &mm) != 0;
        if (ch) { char b[16]; snprintf(b, sizeof b, "%02d:%02d", hh, mm); i.str = b; }
        break;
    }
    case F_CALENDAR: { int y = v, m = (int)i.num[1], d = (int)i.num[2]; ch = mg_calendar(l, &y, &m, &d) != 0; if (ch) { i.num[0] = (float)y; i.num[1] = (float)m; i.num[2] = (float)d; } break; }
    case F_JOYSTICK: ch = mg_joystick(l, &i.num[0], &i.num[1], std::min(r.w, (r.h > 0 ? r.h : 150) - (i.text.empty() ? 0.f : 20.f))) != 0; break;
    case F_SLOTS: if (!i.items.empty()) {
        std::vector<std::string> what;
        std::vector<int> many;
        for (auto& s : form_lines(i.items)) { const size_t e = s.find('='); what.push_back(e == s.npos ? s : e ? s.substr(0, s.find_last_not_of(" =", e) + 1) : ""); many.push_back(e == s.npos ? 1 : (int)clampf(to_num(s.substr(e + 1)), 0, 1e6f)); }
        std::vector<const char*> p;
        for (auto& s : what) p.push_back(s.c_str());
        ch = mg_slots(l, p.data(), many.data(), (int)p.size(), (int)clampf(i.hi, 1, 40), &v) != 0; i.num[0] = (float)v;
    } break;
    case F_EQUALIZER: if (n) {
        std::vector<float> y((size_t)n);
        size_t p = 0;
        for (int k = 0; k < n; k++) { const size_t e = std::min(i.str.find(',', p), i.str.size()); y[(size_t)k] = p < i.str.size() ? clampf(to_num(i.str.substr(p, e - p)), lo, hi) : 0; p = std::min(e + 1, i.str.size()); }
        ch = mg_equalizer(l, y.data(), it.data(), n, lo, hi, r.h > 0 ? r.h : 160) != 0;
        if (ch) { i.str.clear(); for (float q : y) i.str += (i.str.empty() ? "" : ",") + form_num(roundf(q * 100) / 100); }
        break;
    } break;
    case F_HEALTH: mg_health(l, i.icon.c_str(), i.num[0], hi, i.style); break;
    case F_RADAR: {
        std::vector<std::string> names;
        std::vector<float> y;
        for (auto& s : lines) { const size_t e = s.find('='); names.push_back(e == s.npos ? s : s.substr(0, s.find_last_not_of(" =", e) + 1)); y.push_back(e == s.npos ? 0 : to_num(s.substr(e + 1))); }
        std::vector<const char*> p;
        for (auto& s : names) p.push_back(s.c_str());
        mg_radar(l, p.data(), y.data(), (int)p.size(), i.hi, r.h > 0 ? r.h : 210);
        break;
    }
    case F_QUOTE: mg_quote(i.text.c_str(), i.hint.c_str()); break;
    case F_CODEBOX: mg_code_box(l, i.items.c_str()); break;
    case F_VOICE: { // below 0: the microphone of this computer
        const float hear = i.num[0] < 0 ? mg_microphone_level() : view.design ? .7f : i.num[0];
        mg_voice(l, i.hint.c_str(), hear, i.style, r.h); break;
    }
    case F_MODEL: ch = mg_model(l, i.style, (int)clampf(i.step, 0, 3), &i.num[0], (r.h > 0 ? r.h : 200) - (i.text.empty() ? 0.f : 20.f)) != 0; break;
    case F_STEPPER: ch = mg_stepper(l, &i.num[0], lo, hi, i.step, fmt) != 0; break;
    case F_LIKE: ch = mg_like(l, i.icon.c_str(), &v, i.hint.empty() ? -1 : (int)clampf(to_num(i.hint), 0, 2e9f) + (v && !view.design && i.num[0] == 0)) != 0; i.num[0] = (float)v; break;
    case F_SWATCHES: {
        std::vector<unsigned> c;
        for (auto& s : lines) { unsigned q = 0; c.push_back(read_color(s, q) ? q : 0x808080FFu); }
        if (!c.empty()) { ch = mg_swatches(l, c.data(), (int)c.size(), &v) != 0; i.num[0] = (float)v; }
        break;
    }
    case F_COMPASS: ch = mg_compass(l, &i.num[0], std::min(r.w, (r.h > 0 ? r.h : 150) - (i.text.empty() ? 0.f : 20.f))) != 0; break;
    case F_CAROUSEL: if (n) { ch = mg_carousel(l, it.data(), n, &v, (r.h > 0 ? r.h : 170) - (i.text.empty() ? 0.f : 20.f)) != 0; i.num[0] = (float)v; } break;
    case F_WHEEL: if (n) { ch = mg_wheel(l, it.data(), n, &v, (r.h > 0 ? r.h : 170) - (i.text.empty() ? 0.f : 20.f)) != 0; i.num[0] = (float)v; } break;
    case F_PLAYER: {
        int on = i.num[1] != 0;
        if (on && !view.design) { i.num[0] = std::min(hi, i.num[0] + g->dt); if (i.num[0] >= hi) on = 0; }
        ch = mg_player(l, i.text.c_str(), i.hint.c_str(), &i.num[0], hi, &on) != 0; i.num[1] = (float)on;
        break;
    }
    case F_MIC: { // a file never switches it on, only a click does
        if (v && !view.design && mg_microphone_state() == MG_MIC_OFF) v = 0;
        ch = mg_microphone_button(l, &v, i.style) != 0; i.num[0] = (float)v;
        break;
    }
    case F_BATTERY: mg_battery(l, i.num[0], i.style == 1); break;
    case F_RINGS: case F_TREND: {
        std::vector<std::string> name; std::vector<const char*> np; std::vector<float> q;
        for (auto& s : lines) { const size_t e = s.rfind('='); name.push_back(e == s.npos || i.kind == F_TREND ? "" : s.substr(0, s.find_last_not_of(' ', e ? e - 1 : 0) + 1)); q.push_back(to_num(e == s.npos ? s : s.substr(e + 1))); }
        for (auto& s : name) np.push_back(s.c_str());
        if (i.kind == F_TREND) mg_trend(l, i.str.c_str(), i.hint.c_str(), q.data(), (int)q.size());
        else if (!q.empty()) { for (float& w : q) w /= std::max(.001f, i.hi); mg_rings(l, np.data(), q.data(), std::min(6, (int)q.size()), r.h > 0 ? r.h : 150); }
        break;
    }
    case F_VISUALIZER: mg_levels(l, nullptr, 0, r.h > 0 ? r.h : 80, i.style); break;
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
    case F_INPUT: {
        const u64 focus = g->focus;
        g->entered = false;
        ch = draw_text_box(i, 4096, [&](char* b, int c) { return i.style == 3 ? mg_search(l, b, c, i.hint.c_str()) : mg_input_text(l, b, c, i.hint.c_str(), i.style == 1 ? MG_TEXT_PASSWORD : i.style == 2 ? MG_TEXT_READ_ONLY : 0); });
        if (g->entered && !i.enter.empty() && !view.design) { f.enters = i.enter; g->focus = focus; } // the next one can be typed at once
        break;
    }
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
        const Theme mine = g->th; // what is inside takes over the text and the accent, not the surface
        g->th = around;
        { FormStyle s; s.color = i.look.color; s.accent = i.look.accent; s.font = i.look.font; style_theme(s, false); }
        draw_items(f, i.id, -1, top().x, top().y, dx, dy, view, depth + 1);
        g->th = mine;
        mg_panel_end();
        break;
    }
    case F_TABS: {
        if (n) { v = std::max(0, std::min(n - 1, v)); ch = mg_tabs(l, it.data(), n, &v) != 0; i.num[0] = (float)v; }
        clip_push({r.x - 8, top().y - 4, r.w + 16, std::max(0.f, r.b() - top().y + 8)});
        i.inner = {r.x, top().y, r.w, 0};
        id_push(std::to_string(v).c_str());
        const Theme mine = g->th;
        g->th = around;
        { FormStyle s; s.color = i.look.color; s.accent = i.look.accent; s.font = i.look.font; style_theme(s, false); }
        draw_items(f, i.id, v, r.x, top().y, dx, dy, view, depth + 1);
        g->th = mine;
        id_pop();
        clip_pop();
        top().y = std::max(top().y, r.b() + top().gap);
        break;
    }
    default: break;
    }
    return ch;
}

// These have a surface of their own that takes the colors and corners. The others get one laid behind them.
static bool has_surface(int kind) {
    switch (kind) {
    case F_BUTTON: case F_TILE: case F_COMBO: case F_MULTI: case F_INPUT: case F_TEXTAREA: case F_NUMBER: case F_LIST: case F_TABLE: case F_STAT: case F_CARD: case F_ICONPICKER: case F_ALERT: case F_EFFECT: case F_SHAPE: case F_CAROUSEL: case F_PLAYER: case F_TREND: case F_CODEBOX: return true;
    default: return false;
    }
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
        const Pose now = form_pose(f, i, view);
        const Rect r{ox + i.x + mx + now.x, oy + i.y + my + now.y, std::max(8.f, i.w + gw + now.w), i.h > 0 ? std::max(8.f, i.h + gh + now.h) : 0};
        struct Kept { FormStyle look; std::string text; float value; } kept;
        if (now.any) { // it is drawn as it is now, and stays what it was
            kept = {i.look, now.reveal < 1 ? i.text : "", i.num[0]};
            i.look = now.look;
            if (now.has >> A_VALUE & 1 && (FORM_KINDS[i.kind].value == 'n' || FORM_KINDS[i.kind].value == 'b' || FORM_KINDS[i.kind].value == 'i')) i.num[0] = now.value;
            if (now.reveal < 1 && !i.text.empty()) {
                const char *p = i.text.c_str(), *e = p + i.text.size();
                int all = 0;
                for (const char* q = p; q < e; all++) utf8(q, e);
                int show = (int)((float)all * now.reveal + .001f);
                const char* q = p;
                while (show-- > 0) utf8(q, e);
                i.text.resize((size_t)(q - p));
            }
        }
        i.turned = Turn(); i.turned.angle = i.look.turn + now.turn; i.turned.sx = now.scale * now.sx; i.turned.sy = now.scale * now.sy;
        const bool turns = i.turned.angle != 0 || i.turned.sx != 1 || i.turned.sy != 1;
        const size_t from = g->dl->v.size();
        const float mouseX = g->mx, mouseY = g->my;
        if (turns && !view.design) turn_point(i.turned, r.cx(), r.y + std::max(r.h, i.high) * .5f, g->mx, g->my); // clicks hit what one sees
        lay_push(Flow::V, r, M(MG_METRIC_GAP));
        const float gap = i.kind == F_RADIO ? 4.f : top().gap;
        top().gap = gap;
        const float a = g->alpha;
        g->alpha *= clampf(i.look.opacity, 0, 100) / 100 * now.fade;
        if (!i.visible) g->alpha *= .35f;
        const bool enters = i.look.motion > 0 && !view.design;
        if (enters) mg_motion_begin((f.name + ":" + i.name).c_str(), i.look.motion - 1, .5f, i.look.delay);
        const bool styled = !i.look.plain();
        Theme around;
        if (styled) {
            around = g->th;
            style_theme(i.look, false);
            const FormStyle& s = i.look;
            const Rect q{r.x, r.y, r.w, std::max(r.h, i.high)};
            const float rd = std::min({M(i.kind == F_CARD ? MG_METRIC_CARD_RADIUS : MG_METRIC_FIELD_RADIUS), q.w * .5f, q.h * .5f});
            if (q.h > 0 && s.shadow > 0 && i.kind != F_SHAPE) shadow({q.x, q.y + s.shadow * .06f, q.w, q.h}, rd, 6 + s.shadow * .3f, {0, 0, 0, .25f + s.shadow * .005f}, true);
            if (q.h > 0 && s.glow > 0 && i.kind != F_SHAPE) shadow(q, rd, 6 + s.glow * .3f, fade(T(MG_COL_ACCENT), .3f + s.glow * .007f), true);
            if (q.h > 0 && !has_surface(i.kind)) {
                if (s.fill) rect(q, rd, hex(s.fill));
                if (s.edge || s.line > 0) border(q, rd, s.line >= 0 ? s.line : 1.f, s.edge ? hex(s.edge) : T(MG_COL_BORDER));
            }
        }
        if (!i.enabled) mg_disabled_begin(1);
        const size_t depthId = g->ids.size();
        id_push(i.name.c_str());
        const bool ch = draw_item(f, i, r, gw + now.w, gh + now.h, view, depth, styled ? around : g->th, now.reveal);
        while (g->ids.size() > depthId) id_pop();
        if (!i.enabled) mg_disabled_end();
        if (i.look.mask || i.look.fade) mask_from(from, {r.x, r.y, r.w, std::max({r.h, top().y - gap - r.y, 1.f})}, i.look.mask, i.look.cut, fade_sides(i.look.fade), i.look.fading);
        if (!i.tooltip.empty() && !view.design && !FORM_KINDS[i.kind].box) mg_tooltip(i.tooltip.c_str());
        if (i.look.effect > 0) {
            g->last.r = {r.x, r.y, r.w, std::max(r.h, i.high)}; g->last.radius = M(i.kind == F_CARD ? MG_METRIC_CARD_RADIUS : MG_METRIC_FIELD_RADIUS);
            mg_item_effect(word_at(FORM_EFFECTS, i.look.effect).c_str(), 1);
        }
        if (enters) mg_motion_end();
        if (styled) g->th = around;
        g->alpha = a;
        i.shown = {r.x, r.y, r.w, std::max({r.h, top().y - gap - r.y, 8.f})};
        i.high = i.shown.h;
        lay_pop();
        if (ch && !view.design) i.event = true;
        if (!view.design && i.enabled && (!i.goes.empty() || !i.sound.empty())) {
            const char* gives = form_gives(i);
            if (*gives ? ch : mouse_in(i.shown) && g->pressed[0]) { if (!i.sound.empty()) mg_sound_play(i.sound.c_str(), 1, 1, 0); f.went = i.goes; }
        }
        if (!view.design && !i.plays.empty()) {
            const bool over = mouse_in(i.shown), clicks = form_acts(i.kind);
            for (size_t p = 0; p < i.plays.size(); p++) {
                const int e = i.plays[p].first;
                if (e == EV_CLICK ? (clicks ? ch : over && g->pressed[0]) : e == EV_CHANGE ? ch : over && !i.over) form_play(f, i.plays[p].second, 1, e == EV_HOVER ? -1.f : 0.f);
                else if (e == EV_HOVER && !over && i.over) form_play(f, i.plays[p].second, -1, -1); // back again
            }
            i.over = over;
        }
        if (turns) { g->mx = mouseX; g->my = mouseY; transform(*g->dl, from, i.shown.cx(), i.shown.cy(), i.turned, g->clips.back()); }
        if (now.any) { i.look = kept.look; if (now.reveal < 1) i.text = kept.text; if (view.design) i.num[0] = kept.value; }
        low = std::max(low, i.shown.b() - now.y + top().gap); // one that flies in does not make the form longer
    }
    top().y = low; // so the surroundings can scroll to everything
}

static bool form_usable(Form& f, const FormItem& i) { for (const FormItem* p = &i; p; p = f.find(p->parent)) if (!p->enabled || !p->visible) return false; return true; }
void form_draw(Form& f, const Rect& area, const FormView& view) {
    const Theme before = g->th;
    { FormStyle s = f.look; s.fill = s.edge = 0; s.radius = s.line = -1; style_theme(s, true); } // the rest is for the window around it
    for (auto& i : f.items) { i.event = false; i.shown = {}; }
    f.went.clear(); f.enters.clear();
    if (!view.design) form_advance(f);
    id_push(("form:" + f.name).c_str());
    draw_items(f, 0, -1, area.x, area.y, area.w - f.w, area.h > 0 ? area.h - f.h : 0, view, 0);
    id_pop();
    if (FormItem* i = f.enters.empty() ? nullptr : f.find(f.enters.c_str())) if (i->kind == F_BUTTON && i->shown.w > 0 && form_usable(f, *i) && !i->event) { // as if it was clicked
        i->event = true; f.went = i->goes;
        if (!i->sound.empty()) mg_sound_play(i->sound.c_str(), 1, 1, 0);
        for (size_t p = 0; p < i->plays.size(); p++) if (i->plays[p].first == EV_CLICK) form_play(f, i->plays[p].second, 1, 0);
    }
    g->th = before;
}

void form_takeover(Form& f, Form& next, const std::string& before) {
    Form was;
    std::string err;
    form_parse(was, before.c_str(), err);
    for (auto& i : next.items) {
        const FormItem *o = f.find(i.name.c_str()), *w = was.find(i.name.c_str());
        if (o && w && o->kind == i.kind && w->kind == i.kind && form_prop(*w, "value") == form_prop(i, "value")) { memcpy(i.num, o->num, sizeof i.num); i.str = o->str; }
    }
    next.name = f.name; next.window = f.window;
    if (next.theme == f.theme) next.themed = f.themed;
    next.runs = f.runs; next.drawn = f.drawn;
    f = std::move(next);
}

std::vector<FormProblem> form_problems(Form& f) { // what people would trip over
    std::vector<FormProblem> o;
    for (size_t k = 0; k < f.items.size() && o.size() < 50; k++) {
        FormItem& i = f.items[k];
        if (!i.enter.empty()) if (FormItem* b = f.find(i.enter.c_str()); !b || b->kind != F_BUTTON) o.push_back({i.id, "Enter in " + i.name + " presses \"" + i.enter.substr(0, 40) + "\", but there is no such button"});
        const Rect r = form_box(i);
        FormItem* p = f.find(i.parent);
        const float w = p ? p->inner.w : f.w, h = p ? p->shown.b() - p->inner.y : f.h;
        if (!i.visible) continue;
        if (w > 0 && h > 0 && i.shown.w > 0) {
            if (r.x >= w || r.y >= h || r.r() <= 0 || r.b() <= 0) o.push_back({i.id, i.name + " is outside of " + (p ? p->name : "the form")});
            else if (r.x < -1 || r.r() > w + 1 || r.y < -1 || r.b() > h + 1) o.push_back({i.id, i.name + " sticks out of " + (p ? p->name : "the form")});
        }
        if (i.look.opacity < 10) o.push_back({i.id, i.name + " can hardly be seen"});
        if (i.kind == F_BUTTON && i.text.empty() && i.icon.empty()) o.push_back({i.id, i.name + " has no text and no icon"});
        if (i.kind == F_INPUT && i.text.empty() && i.hint.empty()) o.push_back({i.id, i.name + " does not say what belongs in it"});
        if (std::string(FORM_KINDS[i.kind].props).find("min max") != std::string::npos && i.lo >= i.hi) o.push_back({i.id, i.name + ": Max has to be more than Min"});
        auto free = [](const FormItem& q) { return q.kind == F_EFFECT || q.kind == F_PARTICLES || q.kind == F_DRAW || q.kind == F_SHAPE; }; // made to lie over others
        if (i.shown.w > 0 && !free(i) && f.items.size() < 400) for (size_t q = k + 1; q < f.items.size(); q++) {
            FormItem& z = f.items[q];
            if (z.parent != i.parent || z.page != i.page || !z.visible || z.shown.w <= 0 || free(z)) continue;
            const Rect c = intersect(r, form_box(z));
            if (c.w > 4 && c.h > 4) { o.push_back({z.id, z.name + " covers " + i.name}); break; }
        }
    }
    return o;
}

} // namespace mg

using namespace mg;

namespace {
Form* place(const char* form, const char*& control, bool event = false) { // the page it is on. event: only the one that was drawn. control: its name there, "" = the page itself
    Project* p = control ? project_get(form) : nullptr;
    if (!p) return form_get(form);
    const char* cut = strchr(control, '/');
    const int page = cut ? p->find(std::string(control, cut)) : event ? p->drawn : p->asked;
    Form* f = event && page != p->drawn ? nullptr : project_form(*p, page);
    if (cut) control = cut + 1;
    return f;
}
FormItem* item(const char* form, const char* control, bool event = false) { Form* f = place(form, control, event); return f ? f->find(control) : nullptr; }
Form* drawn(const char* form) { Project* p = project_get(form); return p ? project_form(*p, p->drawn) : form_get(form); }
std::string answer; // the last text that was handed out
const char* give(std::string s) { answer = std::move(s); return answer.c_str(); }
}

extern "C" {

int mg_form_parse(const char* form, const char* text) {
    if (text && is_project(text)) return mg_project_parse(form, text);
    std::string err;
    const bool isNew = !form_get(form);
    if (form_parse(form_make(form), text, err)) { if (project_get(form)) mg_project_free(form); designer_forget(form); return 1; }
    if (isNew) forms().erase(form ? form : "");
    g_error = "Form: " + err;
    return 0;
}
int mg_form_embed(const char* name, const char* text, const char* source) {
    if (!name || !*name || !text) return 0;
    embedded()[last_part(name)] = {text, source ? source : ""};
    return 1;
}
int mg_form_load(const char* form, const char* path) {
    std::string s, source;
    if (form_embedded(path, s, source)) {
        if (!mg_form_parse(form, s.c_str())) return 0;
        if (Project* p = project_get(form)) { p->path = source; p->file = s; } else { Form& f = form_make(form); f.path = source; f.file = s; }
        return 1;
    }
    if (!form_read(path, s)) { g_error = std::string("Cannot read ") + (path ? path : ""); return 0; }
    if (is_project(s)) return mg_project_load(form, path);
    if (!mg_form_parse(form, s.c_str())) return 0;
    Form& f = form_make(form);
    f.path = path; f.file = s;
    return 1;
}
// Keeps what people entered; only what the file itself changed is taken over.
int mg_form_live(const char* form) {
    if (Project* p = project_get(form)) {
        const auto t = std::chrono::steady_clock::now();
        std::string s, err;
        if (p->path.empty() || t - p->looked < std::chrono::milliseconds(400)) return 0;
        p->looked = t;
        if (!form_read(p->path.c_str(), s) || s == p->file) return 0;
        Project next, was;
        next.name = was.name = p->name;
        if (!project_parse(next, s, err)) return 0;
        project_parse(was, p->file, err);
        const std::string now = p->now >= 0 ? p->pages[(size_t)p->now].name : "";
        for (auto& q : p->pages) if (next.find(q.name) < 0) mg_form_free((p->name + "/" + q.name).c_str());
        for (auto& q : next.pages) {
            Form made;
            form_parse(made, q.text.c_str(), err);
            const int k = was.find(q.name);
            Form& f = form_make((p->name + "/" + q.name).c_str());
            form_takeover(f, made, k < 0 ? "" : was.pages[(size_t)k].text);
            f.window = p->name;
        }
        next.path = p->path; next.file = s; next.looked = t; next.was = p->was;
        next.now = next.find(now) < 0 ? next.start : next.find(now);
        next.drawn = next.asked = next.now;
        *p = std::move(next);
        return 1;
    }
    Form* f = form_get(form);
    if (!f || f->path.empty()) return 0;
    const auto now = std::chrono::steady_clock::now();
    if (now - f->looked < std::chrono::milliseconds(400)) return 0;
    f->looked = now;
    std::string s;
    if (!form_read(f->path.c_str(), s) || s == f->file) return 0;
    const bool first = f->file.empty();
    Form next;
    std::string err;
    if (first) { f->file = s; return 0; }
    if (!form_parse(next, s.c_str(), err)) return 0; // half written, or wrong: keep showing the old one
    next.path = f->path; next.looked = now; next.file = s;
    form_takeover(*f, next, f->file);
    return 1;
}
int mg_form_save(const char* form, const char* path) {
    std::string whole;
    if (designer_whole(form, whole)) { if (!form_write(path, whole)) { g_error = std::string("Cannot write ") + (path ? path : ""); return 0; } form_get(form)->path = path; return 1; }
    if (project_get(form)) return mg_project_save(form, path);
    Form* f = form_get(form);
    if (!f || !form_write(path, form_text(*f))) { g_error = std::string("Cannot write ") + (path ? path : ""); return 0; }
    f->path = path;
    return 1;
}
const char* mg_form_source(const char* form) { std::string whole; if (designer_whole(form, whole)) return give(whole); if (project_get(form)) return mg_project_source(form); Form* f = form_get(form); return give(f ? form_text(*f) : ""); }
void mg_form_free(const char* form) { if (project_get(form)) mg_project_free(form); else forms().erase(form ? form : ""); }
static void window_size(const Form& f, float& w, float& h) { const float p = 2 * (g ? M(MG_METRIC_PADDING) : 14.f); w = f.w + p; h = f.h + p + (f.titlebar ? (g ? M(MG_METRIC_HEADER_HEIGHT) : 54.f) : 0); }
int mg_form_size(const char* form, float* w, float* h) {
    Form* f = form_get(form);
    float a = 0, b = 0;
    if (f) window_size(*f, a, b);
    if (Project* p = project_get(form)) for (size_t k = 0; k < p->pages.size(); k++) if (Form* q = project_form(*p, (int)k)) { float c, d; window_size(*q, c, d); a = std::max(a, c); b = std::max(b, d); } // room for every page
    if (w) *w = a;
    if (h) *h = b;
    return f != nullptr;
}
static void window_fit(Window& w, float width, float height) { // it takes the size of the page that is shown, unless somebody made it larger or smaller
    if (w.fitW != width || w.fitH != height) {
        w.fitting = w.fitW > 0 && (w.fitting || (fabsf(w.r.w - w.fitW) < 1 && fabsf(w.r.h - w.fitH) < 1));
        w.fitW = width; w.fitH = height;
    }
    if (w.dragging && w.dragEdge) w.fitting = false;
    if (!w.fitting) return;
    const float toW = w.outside ? width : std::min(width, std::max(w.minW, g->w)), toH = w.outside ? height : std::min(height, std::max(w.minH, g->h)), k = g->animOn ? 1 - expf(-16 * motion_dt()) : 1.f;
    float dw = (toW - w.r.w) * k, dh = (toH - w.r.h) * k;
    if (fabsf(toW - w.r.w) < .5f && fabsf(toH - w.r.h) < .5f) { dw = toW - w.r.w; dh = toH - w.r.h; w.fitting = false; if (toW != width || toH != height) { w.fitW = width; w.fitH = height; } }
    w.r.x -= dw / 2; w.r.y -= dh / 2; w.r.w += dw; w.r.h += dh;
    if (!w.outside) { w.r.x = clampf(w.r.x, 0, std::max(0.f, g->w - w.r.w)); w.r.y = clampf(w.r.y, 0, std::max(0.f, g->h - w.r.h)); }
    g->animating = true;
}
const char* mg_form_title(const char* form) { Form* f = form_get(form); return give(f ? f->title : ""); }

static void form_sounds(const Form& f) {
    if (!f.sounds.empty() && mg_ui_sound_pack(f.sounds.c_str()) && sound_ui() <= 0) mg_ui_sounds(.5f);
    if (!f.music.empty()) mg_soundtrack(f.music == "none" ? "" : f.music.c_str(), .6f);
}
const char* mg_form_goes(const char* form) { Form* f = form_get(form); return give(f ? f->went : ""); }
int mg_form_show(const char* form) {
    Form* f = form_get(form);
    if (!g || !f || g->lay.empty()) return 0;
    Layout& l = top();
    if (f->themed != g) { f->themed = g; form_own(*f); if (!f->theme.empty() && !g->win) mg_theme(f->theme.c_str()); form_sounds(*f); }
    Rect area{l.x, l.y, l.w, std::max(0.f, l.bottom - l.y)};
    const float solid = g->alpha;
    if (f->came < 1) { // a page that comes in
        f->came = std::min(1.f, f->came + std::min(g->dt, .05f) / .26f);
        g->animating = true;
        const float left = powf(1 - f->came, 3);
        g->alpha *= 1 - left;
        if (f->comes == 2) area.y += 36 * left; else area.x += 60 * left * (float)f->comes;
    }
    form_draw(*f, area, {});
    g->alpha = solid;
    if (f->went.compare(0, 8, "https://") == 0 || f->went.compare(0, 7, "http://") == 0) { open_link(f->went); f->went.clear(); }
    else if (f->went == "close") { g->wantClose = true; f->went.clear(); }
    int n = 0;
    for (auto& i : f->items) n += i.event;
    if (Project* p = project_get(form)) project_follow(*p);
    return n;
}
int mg_form_window(const char* form, unsigned flags) {
    Form* f = form_get(form);
    if (!g || !f || g->win) return 0;
    if (f->themed != g) { f->themed = g; form_own(*f); if (!f->theme.empty()) mg_theme(f->theme.c_str()); form_sounds(*f); }
    const Theme before = g->th;
    style_theme(f->look, true);
    const float seen = clampf(f->look.opacity, 0, 100) / 100;
    if (!f->background.empty() && flags & MG_WINDOW_FILL && liquid()) { const float a = g->alpha; g->alpha *= seen; mg_background(f->background.c_str()); g->alpha = a; } // glass shows what is behind it
    if (f->look.shadow > 0) g->th.m[MG_METRIC_SHADOW] = f->look.shadow / 40;
    if (!f->glass.empty()) glass_look(f->glass.c_str(), g->th);
    if (!f->bloom.empty()) mg_bloom_preset(f->bloom.c_str());
    mg_window_opacity(seen);
    float w, h;
    window_size(*f, w, h);
    if (!f->resize) flags |= MG_WINDOW_NO_RESIZE;
    for (auto& i : f->items) i.event = false;
    int n = 0;
    const std::string title = f->title + "##" + (f->window.empty() ? f->name : f->window);
    if (!(flags & MG_WINDOW_FILL)) for (auto& q : g->windows) if (q->id == hash(hash(g->seed, "window:"), title.c_str()) && q->frame >= 0) window_fit(*q, w, h);
    if (mg_window_begin(title.c_str(), w, h, flags)) {
        if (!(flags & MG_WINDOW_FILL) && g->win->fitW <= 0) { g->win->fitW = w; g->win->fitH = h; }
        if (!f->background.empty() && !(flags & MG_WINDOW_FILL && liquid())) mg_window_effect(f->background.c_str(), f->backdrop / 100);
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
    g->th = before;
    return n;
}

int mg_form_event(const char* form, const char* control) { FormItem* i = item(form, control, true); return i && i->event; }
const char* mg_form_control(const char* form, int index) {
    if (Project* p = project_get(form)) { // of all pages
        for (size_t k = 0; k < p->pages.size() && index >= 0; k++) if (Form* f = project_form(*p, (int)k)) { if (index < (int)f->items.size()) return give(p->pages[k].name + "/" + f->items[(size_t)index].name); index -= (int)f->items.size(); }
        return "";
    }
    Form* f = form_get(form);
    return give(f && index >= 0 && index < (int)f->items.size() ? f->items[(size_t)index].name : "");
}
const char* mg_form_gives(const char* form, const char* control) { FormItem* i = item(form, control); return i ? form_gives(*i) : ""; }
const char* mg_form_event_name(const char* form, int index) {
    if (Form* f = drawn(form)) for (auto& i : f->items) if (i.event && index-- == 0) { Project* p = project_get(form); return give(p && p->drawn >= 0 && p->drawn < (int)p->pages.size() ? p->pages[(size_t)p->drawn].name + "/" + i.name : i.name); }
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
const char* mg_form_get(const char* form, const char* control, const char* property) {
    Form* f = place(form, control);
    if (control && !*control) return give(f && property ? form_head(*f, property) : "");
    FormItem* i = f ? f->find(control) : nullptr;
    return give(i && property ? form_prop(*i, property) : "");
}
int mg_form_set(const char* form, const char* control, const char* property, const char* value) {
    Form* f = place(form, control);
    if (f && control && !*control) return property && value && form_head_set(*f, property, value);
    FormItem* i = f ? f->find(control) : nullptr;
    return i && property && value && form_prop_set(*f, *i, property, value);
}
int mg_form_from_code(const char* form, const char* code) {
    if (!form || !code) { g_error = "There is no code"; return 0; }
    std::string t = code;
    if (t.compare(0, 3, "\xEF\xBB\xBF") == 0) t.erase(0, 3);
    const std::string whole = form_inside(t);
    if (!whole.empty()) return mg_form_parse(form, whole.c_str());
    Form f; f.name = form; f.title = form;
    std::string err, left;
    if (!form_from_code(f, t, err, left)) { g_error = err; return 0; }
    return mg_form_parse(form, form_text(f).c_str());
}
const char* mg_form_code(const char* form, int language, int embed) { if (Project* p = project_get(form)) { mg_project_source(form); return give(project_code(*p, language, embed != 0)); } Form* f = form_get(form); return give(f ? form_code(*f, language, embed != 0) : ""); }

} // extern "C"
