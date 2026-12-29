// Reads program code and draws what it asks for: the calls of MeGUI in any of its languages, and those of Dear ImGui.
// It does not run anything. It looks for calls such as button("Save"), their texts, numbers and lists, and what is inside what.
#include "form.h"
#include <set>

namespace mg {
namespace {

struct Tok { char t; std::string s; double n = 0; int line = 0, col = 0, dent = 0; bool cut = false; }; // w word, s text, n number, p sign, e end; cut: the text has \0 between its parts
const char CUT = 1;

bool word_char(char c) { return isalnum((u8)c) || c == '_' || (u8)c >= 0x80; }
void put_utf8(std::string& o, unsigned c) {
    if (c < 0x80) o += (char)c;
    else if (c < 0x800) { o += (char)(0xC0 | c >> 6); o += (char)(0x80 | (c & 63)); }
    else if (c < 0x10000) { o += (char)(0xE0 | c >> 12); o += (char)(0x80 | (c >> 6 & 63)); o += (char)(0x80 | (c & 63)); }
    else if (c < 0x110000) { o += (char)(0xF0 | c >> 18); o += (char)(0x80 | (c >> 12 & 63)); o += (char)(0x80 | (c >> 6 & 63)); o += (char)(0x80 | (c & 63)); }
}
std::string unescape(const std::string& s) {
    std::string o;
    for (size_t i = 0; i < s.size(); i++) {
        if (s[i] != '\\' || i + 1 >= s.size()) { o += s[i]; continue; }
        const char c = s[++i];
        if (c == 'n') o += '\n'; else if (c == 't') o += ' '; else if (c == 'r' || c == '\n') {} else if (c == '0') o += CUT;
        else if (c == 'u' || c == 'U' || c == 'x') {
            size_t k = i + 1; const bool brace = k < s.size() && s[k] == '{'; if (brace) k++;
            unsigned v = 0; int n = 0;
            for (const int most = brace ? 6 : c == 'u' ? 4 : c == 'U' ? 8 : 2; k < s.size() && n < most && isxdigit((u8)s[k]); k++, n++) v = v * 16 + (unsigned)(isdigit((u8)s[k]) ? s[k] - '0' : tolower((u8)s[k]) - 'a' + 10);
            if (brace && k < s.size() && s[k] == '}') k++;
            if (n && c != 'x' && (v < 0xD800 || v > 0xDFFF)) put_utf8(o, v);
            i = k - 1;
        } else o += c;
    }
    return o;
}

std::vector<Tok> split(const std::string& s) {
    std::vector<Tok> out;
    int line = 0, dent = 0;
    size_t bol = 0;
    auto dent_at = [&](size_t p) { int n = 0; for (; p < s.size() && (s[p] == ' ' || s[p] == '\t'); p++) n += s[p] == '\t' ? 4 : 1; return n; };
    dent = dent_at(0);
    auto over = [&](size_t a, size_t b) { for (; a < b && a < s.size(); a++) if (s[a] == '\n') { line++; bol = a + 1; dent = dent_at(bol); } };
    auto add = [&](char t, const std::string& v, size_t at) -> Tok& { Tok k; k.t = t; k.s = v; k.line = line; k.col = (int)(at - bol); k.dent = dent; out.push_back(k); return out.back(); };
    auto text = [&](size_t at, size_t from, size_t to, size_t next, bool raw) { // the text is s[from, to)
        if (!out.empty() && out.back().t == 'w' && at > 0 && word_char(s[at - 1]) && out.back().s.size() <= 2) out.pop_back(); // f"", u8"", L""
        std::string v = s.substr(from, to - from);
        if (!raw) v = unescape(v);
        Tok& k = add('s', v, at);
        k.cut = v.find(CUT) != v.npos;
        over(at, next);
    };
    for (size_t i = 0; i < s.size() && out.size() < 400000;) {
        const char c = s[i], d = i + 1 < s.size() ? s[i + 1] : 0;
        const bool fresh = i == 0 || strchr(" \t\r\n", s[i - 1]);
        if (c == '\n') { over(i, i + 1); i++; continue; }
        if ((u8)c <= ' ') { i++; continue; }
        if ((c == '/' && d == '/') || (c == '#' && fresh) || (c == '-' && d == '-' && fresh && !(i + 2 < s.size() && word_char(s[i + 2])))) {
            if (c == '-' && s.compare(i, 4, "--[[") == 0) { size_t e = s.find("]]", i); e = e == s.npos ? s.size() : e + 2; over(i, e); i = e; continue; }
            while (i < s.size() && s[i] != '\n') i++;
            continue;
        }
        if (c == '/' && d == '*') { size_t e = s.find("*/", i + 2); e = e == s.npos ? s.size() : e + 2; over(i, e); i = e; continue; }
        if (c == '"' || c == '`' || c == '\'') {
            if (c == '"' && i && s[i - 1] == 'R') { // R"x( )x"
                size_t p = s.find('(', i);
                if (p != s.npos && p - i < 20) { std::string e = ")" + s.substr(i + 1, p - i - 1) + "\""; size_t q = s.find(e, p); if (q == s.npos) q = s.size(); size_t next = std::min(s.size(), q + e.size()); text(i, p + 1, q, next, true); i = next; continue; }
            }
            if (c != '`' && s.compare(i, 3, std::string(3, c)) == 0) { size_t q = s.find(std::string(3, c), i + 3); if (q == s.npos) q = s.size(); size_t next = std::min(s.size(), q + 3); text(i, i + 3, q, next, false); i = next; continue; }
            const bool twice = c == '"' && i && (s[i - 1] == '@' || (s[i - 1] == '$' && i > 1 && s[i - 2] == '@')); // @"" of C#
            size_t q = i + 1;
            for (; q < s.size(); q++) {
                if (twice) { if (s[q] == c) { if (q + 1 < s.size() && s[q + 1] == c) q++; else break; } }
                else if (s[q] == '\\') q++;
                else if (s[q] == c || (s[q] == '\n' && c != '`')) break;
            }
            q = std::min(q, s.size());
            if (c == '\'' && (q >= s.size() || s[q] != c)) { add('p', "'", i); i++; continue; } // a lifetime of Rust
            const size_t next = q < s.size() && s[q] == c ? q + 1 : q;
            text(i, i + 1, q, next, twice);
            if (twice) { std::string& v = out.back().s; for (size_t p = 0; (p = v.find("\"\"", p)) != v.npos; p++) v.erase(p, 1); }
            i = next;
            continue;
        }
        if (c == '[' && (d == '[' || d == '=')) { // [[ ]] and [=[ ]=] of Lua
            size_t p = i + 1; while (p < s.size() && s[p] == '=') p++;
            if (p < s.size() && s[p] == '[') { const std::string e = "]" + std::string(p - i - 1, '=') + "]"; size_t q = s.find(e, p); if (q != s.npos) { text(i, p + 1, q, q + e.size(), true); i = q + e.size(); continue; } }
        }
        const bool after = !out.empty() && (out.back().t == 'n' || (out.back().t == 'w' && out.back().s != "return") || (out.back().t == 'p' && (out.back().s == ")" || out.back().s == "]")));
        if (isdigit((u8)c) || (c == '.' && isdigit((u8)d)) || (c == '-' && !after && (isdigit((u8)d) || d == '.'))) {
            size_t p = i + (c == '-');
            double v = 0, part = .1;
            if (s[p] == '0' && p + 1 < s.size() && (s[p + 1] == 'x' || s[p + 1] == 'X')) { for (p += 2; p < s.size() && (isxdigit((u8)s[p]) || s[p] == '_'); p++) if (s[p] != '_') v = v * 16 + (isdigit((u8)s[p]) ? s[p] - '0' : tolower((u8)s[p]) - 'a' + 10); }
            else {
                for (; p < s.size() && (isdigit((u8)s[p]) || s[p] == '_'); p++) if (s[p] != '_') v = v * 10 + (s[p] - '0');
                if (p < s.size() && s[p] == '.' && !(p + 1 < s.size() && (s[p + 1] == '.' || isalpha((u8)s[p + 1])))) for (p++; p < s.size() && isdigit((u8)s[p]); p++, part *= .1) v += (s[p] - '0') * part;
            }
            while (p < s.size() && word_char(s[p])) p++; // 1.0f, 3u, 0.5f32
            if (p == i) { i++; continue; }
            add('n', s.substr(i, p - i), i).n = std::min(v, 1e9) * (c == '-' ? -1 : 1);
            i = p;
            continue;
        }
        if (word_char(c)) { size_t p = i; while (p < s.size() && word_char(s[p])) p++; add('w', s.substr(i, p - i), i); i = p; continue; }
        const char* const LONG[] = {"..=", "::", "==", "!=", "<=", ">=", "=>", "->", "..", ":=", "||", "+=", "-="};
        std::string sign(1, c);
        for (const char* l : LONG) if (s.compare(i, strlen(l), l) == 0) { sign = l; break; }
        add('p', sign, i);
        i += sign.size();
    }
    add('e', "", s.size());
    return out;
}

// What a call makes. Below 0: not a control.
enum { C_NONE = -1, C_WINDOW = -2, C_ROW = -3, C_COLUMNS = -4, C_NEXT = -5, C_PAGE = -6, C_END = -7, C_SAME_LINE = -8, C_TIP = -9, C_TABLE_ROW = -10, C_CELL = -11, C_LEFT_OUT = -12 };
struct Word { const char* name; int kind, style; bool bare; }; // bare: also without a text
const Word WORDS[] = {
    {"label", F_LABEL, 0, false}, {"text", F_LABEL, 0, false}, {"textunformatted", F_LABEL, 0, false}, {"textwrapped", F_LABEL, 0, false}, {"bullettext", F_LABEL, 0, false}, {"labeltext", F_LABEL, 0, false}, {"textcolored", F_LABEL, 2, false},
    {"textmuted", F_LABEL, 1, false}, {"textdim", F_LABEL, 1, false}, {"textdisabled", F_LABEL, 1, false}, {"muted", F_LABEL, 1, false}, {"describe", F_LABEL, 1, false},
    {"heading", F_LABEL, 3, false}, {"title", F_LABEL, 3, false}, {"separatortext", F_LABEL, 3, false}, {"brand", F_LABEL, 3, false},
    {"markdown", F_MARKDOWN, 0, false}, {"richtext", F_MARKDOWN, 0, false}, {"icon", F_ICON, 0, false}, {"badge", F_BADGE, 0, false}, {"separator", F_SEPARATOR, 0, true}, {"line", F_SEPARATOR, 0, false},
    {"button", F_BUTTON, 0, false}, {"buttonex", F_BUTTON, 0, false}, {"smallbutton", F_BUTTON, 0, false}, {"iconbutton", F_BUTTON, 0, false},
    {"toggle", F_TOGGLE, 0, false}, {"switch", F_TOGGLE, 0, false}, {"checkbox", F_CHECKBOX, 0, false}, {"tile", F_TILE, 0, false}, {"radio", F_RADIO, 0, false}, {"radiobutton", F_RADIO, 0, false},
    {"combo", F_COMBO, 0, false}, {"combobox", F_COMBO, 0, false}, {"dropdown", F_COMBO, 0, false}, {"multicombo", F_MULTI, 0, false}, {"multi", F_MULTI, 0, false}, {"multiselect", F_MULTI, 0, false}, {"chips", F_CHIPS, 0, false}, {"rating", F_RATING, 0, false}, {"stars", F_RATING, 0, false},
    {"input", F_INPUT, 0, false}, {"inputtext", F_INPUT, 0, false}, {"inputtextwithhint", F_INPUT, 0, false}, {"inputsuggest", F_INPUT, 0, false}, {"textbox", F_INPUT, 0, false}, {"password", F_PASSWORD, 0, false}, {"search", F_INPUT, 3, false},
    {"textarea", F_TEXTAREA, 0, false}, {"inputtextmultiline", F_TEXTAREA, 0, false}, {"codeeditor", F_TEXTAREA, 1, false}, {"code", F_TEXTAREA, 1, false},
    {"number", F_NUMBER, 0, false}, {"inputint", F_NUMBER, 0, false}, {"inputfloat", F_NUMBER, 0, false}, {"inputdouble", F_NUMBER, 0, false}, {"dragfloat", F_NUMBER, 0, false}, {"dragint", F_NUMBER, 0, false},
    {"slider", F_SLIDER, 0, false}, {"sliderfloat", F_SLIDER, 0, false}, {"sliderint", F_SLIDER, 0, false}, {"slidervertical", F_SLIDER, 0, false}, {"slideangle", F_SLIDER, 0, false},
    {"range", F_RANGE, 0, false}, {"dragfloatrange2", F_RANGE, 0, false}, {"dragintrange2", F_RANGE, 0, false}, {"knob", F_KNOB, 0, false}, {"date", F_DATE, 0, false}, {"datepicker", F_DATE, 0, false},
    {"color", F_COLOR, 0, false}, {"coloredit3", F_COLOR, 0, false}, {"coloredit4", F_COLOR, 0, false}, {"colorpicker3", F_COLOR, 0, false}, {"colorpicker4", F_COLOR, 0, false}, {"keybind", F_KEY, 0, false}, {"key", F_KEY, 0, false}, {"iconpicker", F_ICONPICKER, 0, false},
    {"progress", F_PROGRESS, 0, false}, {"progressbar", F_PROGRESS, 0, true}, {"gauge", F_GAUGE, 0, false}, {"spinner", F_SPINNER, 0, true}, {"stat", F_STAT, 0, false}, {"list", F_LIST, 0, false}, {"listbox", F_LIST, 0, false},
    {"table", F_TABLE, 0, false}, {"chart", F_CHART, 0, false}, {"plotline", F_CHART, 0, false}, {"plotlines", F_CHART, 0, false}, {"plotbars", F_CHART, 2, false}, {"plothistogram", F_CHART, 2, false}, {"donut", F_DONUT, 0, false},
    {"segmented", F_SEGMENTED, 0, false}, {"hold", F_HOLD, 0, false}, {"pin", F_PIN, 0, false}, {"clock", F_TIME, 0, false}, {"timepicker", F_TIME, 0, false}, {"calendar", F_CALENDAR, 0, false}, {"joystick", F_JOYSTICK, 0, false}, {"bubble", F_BUBBLE, 0, false}, {"countdown", F_COUNTDOWN, 0, false},
    {"ticker", F_TICKER, 0, false}, {"activity", F_ACTIVITY, 0, false}, {"price", F_PRICE, 0, false}, {"qr", F_QR, 0, false}, {"health", F_HEALTH, 0, false}, {"visualizer", F_VISUALIZER, 0, false}, {"levels", F_VISUALIZER, 0, false}, {"faq", F_FAQ, 0, false}, {"slots", F_SLOTS, 0, false}, {"equalizer", F_EQUALIZER, 0, false}, {"radar", F_RADAR, 0, false},
    {"quote", F_QUOTE, 0, false}, {"codebox", F_CODEBOX, 0, false}, {"voice", F_VOICE, 0, false}, {"model", F_MODEL, 0, false}, {"stepper", F_STEPPER, 0, false}, {"like", F_LIKE, 0, false}, {"swatches", F_SWATCHES, 0, false}, {"compass", F_COMPASS, 0, false},
    {"carousel", F_CAROUSEL, 0, false}, {"wheel", F_WHEEL, 0, false}, {"player", F_PLAYER, 0, false}, {"microphonebutton", F_MIC, 0, false}, {"microphone", F_MIC, 0, false}, {"battery", F_BATTERY, 0, false}, {"rings", F_RINGS, 0, false}, {"trend", F_TREND, 0, false},
    {"card", F_CARD, 0, false}, {"cardtoggle", F_CARD, 0, false}, {"panel", F_CARD, 0, false}, {"child", F_CARD, 0, false}, {"collapsingheader", F_CARD, 0, false}, {"treenode", F_CARD, 0, false}, {"tabs", F_TABS, 0, false}, {"tabbar", C_NONE, 0, false}, {"tabitem", C_PAGE, 0, false},
    {"window", C_WINDOW, 0, false}, {"begin", C_WINDOW, 0, false}, {"run", C_WINDOW, 1, false}, {"appopen", C_WINDOW, 1, false}, {"page", C_PAGE, 0, false}, {"tab", C_PAGE, 0, false},
    {"row", C_ROW, 0, true}, {"columns", C_COLUMNS, 0, true}, {"nextcolumn", C_NEXT, 0, true}, {"columnnext", C_NEXT, 0, true}, {"sameline", C_SAME_LINE, 0, true}, {"tooltip", C_TIP, 0, false}, {"settooltip", C_TIP, 0, false},
    {"tablerow", C_TABLE_ROW, 0, true}, {"tablenextrow", C_TABLE_ROW, 0, true}, {"tablecell", C_CELL, 0, false},
    {"nav", C_LEFT_OUT, 0, false}, {"navitem", C_LEFT_OUT, 0, false}, {"menuitem", C_LEFT_OUT, 0, false}, {"selectable", C_LEFT_OUT, 0, false}, {"heatmap", C_LEFT_OUT, 0, false}, {"curve", C_LEFT_OUT, 0, false}, {"timeline", C_LEFT_OUT, 0, false}, {"nodes", C_LEFT_OUT, 0, false}, {"vector", C_LEFT_OUT, 0, false},
};
std::string plain(const std::string& s) { // mg_slider_float, SliderFloat and slider_float are the same
    std::string o;
    for (char c : s) if (c != '_') o += (char)tolower((u8)c);
    if (s.compare(0, 3, "mg_") == 0) o.erase(0, 2);
    return o;
}
bool ends_block(const std::string& p) { return p == "end" || (p.size() > 3 && (p.compare(0, 3, "end") == 0 || p.compare(p.size() - 3, 3, "end") == 0)); }
const Word* word(const std::string& name, bool* begins = nullptr) {
    static const std::map<std::string, const Word*> all = [] { std::map<std::string, const Word*> m; for (auto& one : WORDS) m[one.name] = &one; return m; }();
    std::string p = plain(name);
    auto it = all.find(p);
    if (it == all.end() && p.size() > 5) {
        if (p.compare(0, 5, "begin") == 0) p.erase(0, 5); else if (p.compare(p.size() - 5, 5, "begin") == 0) p.resize(p.size() - 5); else return nullptr;
        it = all.find(p);
        if (begins) *begins = it != all.end();
    }
    return it == all.end() ? nullptr : it->second;
}

struct Arg { char t = 0; std::string s, name, var; std::vector<std::string> texts; std::vector<double> nums; bool on = false, cut = false, range = false; std::vector<Arg> fields; }; // s text, n number, b yes or no, l list, w word, f something with controls inside
struct Node { int kind = 0, style = 0, count = 0, col = 0; std::string text, var; std::vector<Arg> args; std::vector<std::unique_ptr<Node>> in; Node* up = nullptr; std::string cells, tip; };
struct Open { Node* node; char how; int at; }; // p: until token at; i: while lines are further in than at; e: until its end; s: until the next group

struct Reader {
    std::vector<Tok> k;
    std::vector<int> close;  // the other end of a bracket
    std::vector<int> next;   // the next control from here
    std::map<std::string, Arg> vars;
    Node root;
    std::vector<Open> open;
    std::map<std::string, Node*> named;
    std::map<int, Node*> made; // by the bracket that ends the call
    std::string title;
    double wide = 0, high = 0;
    bool window = false;
    int count = 0;
    std::set<std::string> left;

    bool is(int i, const char* s) const { return i >= 0 && i < (int)k.size() && k[(size_t)i].t == 'p' && k[(size_t)i].s == s; }
    bool word_at(int i) const { return i >= 0 && k[(size_t)i].t == 'w'; }

    // The call at token i, or none
    const Word* call(int i, int* from = nullptr, bool* begins = nullptr) const {
        if (!word_at(i)) return nullptr;
        const Word* w = word(k[(size_t)i].s, begins);
        if (!w) return nullptr;
        const bool of = is(i - 1, ".") || is(i - 1, ":") || is(i - 1, "::") || is(i - 1, "->");
        const bool first = i == 0 || k[(size_t)i - 1].line != k[(size_t)i].line;
        int a = i + 1;
        const bool direct = k[(size_t)a].t == 's' && k[(size_t)a].line == k[(size_t)i].line && (of || first); // button "Save"
        if (!direct && !is(a, "(")) return nullptr;
        if (of && word_at(i - 2)) { static const std::set<std::string> OTHER{"form", "console", "std", "string", "os", "io", "json", "math", "system", "debug", "fs", "path", "logger", "log", "game"}; if (OTHER.count(plain(k[(size_t)i - 2].s))) return nullptr; }
        if (!of && !first && word_at(i - 1)) { static const std::set<std::string> FINE{"return", "if", "and", "or", "not", "await", "else", "elif", "do", "then", "in", "with", "while", "when", "yield"}; if (!FINE.count(k[(size_t)i - 1].s)) return nullptr; } // void button(
        if (!w->bare && !direct) { // the first thing must be a text, or something that becomes one
            int f = a + 1;
            while (is(f, "&") || is(f, "{") || is(f, "$") || is(f, "@") || (word_at(f) && (is(f + 1, "=") || is(f + 1, ":")))) f += word_at(f) ? 2 : 1;
            const bool id = w->kind == F_LIST || w->kind == F_CHIPS || w->kind == F_TABS || w->kind == F_RADIO || w->kind == F_ACTIVITY || w->kind == F_FAQ;
            if (k[(size_t)f].t != 's' && !(word_at(f) && !is(f + 1, ".") && vars.count(k[(size_t)f].s) && vars.at(k[(size_t)f].s).t == 's') && !(id && (is(f, "[") || word_at(f))) && !(w->kind == F_LABEL && word_at(f) && of)) return nullptr;
        }
        if (from) *from = a;
        return w;
    }

    Arg read(int a, int b, int deep = 0) const {
        Arg r;
        if (a < b && word_at(a) && (is(a + 1, "=") || is(a + 1, ":")) && a + 2 < b) { r = read(a + 2, b, deep + 1); r.name = plain(k[(size_t)a].s); return r; }
        if (a >= b || deep > 6) return r;
        if (next[(size_t)a] < b) { r.t = 'f'; return r; }
        int stop = std::min(b, a + 3000);
        for (int i = a + 1; i < stop; i++) { // x as number
            if (word_at(i) && (k[(size_t)i].s == "as" || k[(size_t)i].s == "satisfies")) stop = i;
            else if (is(i, "(") || is(i, "[") || is(i, "{")) i = std::max(i, close[(size_t)i]);
        }
        while (a < stop && (is(a, "&") || is(a, "*") || is(a, "$") || is(a, "@") || (word_at(a) && (k[(size_t)a].s == "ref" || k[(size_t)a].s == "out" || k[(size_t)a].s == "mut" || k[(size_t)a].s == "new")))) a++;
        if (a >= stop) return r;
        const Tok& f = k[(size_t)a];
        if (f.t == 's') { r.t = 's'; r.s = f.s; r.cut = f.cut; for (int i = a + 1; i < stop && k[(size_t)i].t == 's'; i++) r.s += k[(size_t)i].s; return r; }
        if (f.t == 'n') {
            r.t = 'n'; r.nums = {f.n};
            if ((is(a + 1, "..") || is(a + 1, "..=")) && a + 2 < stop && k[(size_t)a + 2].t == 'n') { r.range = true; r.nums.push_back(k[(size_t)a + 2].n); }
            if (is(a + 1, "/") && a + 2 < stop && k[(size_t)a + 2].t == 'n' && k[(size_t)a + 2].n != 0) r.nums[0] /= k[(size_t)a + 2].n;
            return r;
        }
        if (f.t == 'w' && a + 1 == stop) {
            const std::string p = plain(f.s);
            if (p == "true" || p == "false") { r.t = 'b'; r.on = p == "true"; return r; }
        }
        // a list: { }, [ ], new[] { }, vec![ ], List.of( )
        int list = -1;
        for (int i = a; i < stop && list < 0; i++) {
            if (is(i, "{")) list = i;
            else if (is(i, "[")) { if (close[(size_t)i] == i + 1) i++; else if (i == a || is(i - 1, "!")) list = i; }
            else if (is(i, "(") && word_at(i - 1)) { const std::string p = plain(k[(size_t)i - 1].s); if (p == "of" || p == "aslist" || p == "listof") list = i; else i = close[(size_t)i]; }
        }
        if (list >= 0) {
            r.t = 'l';
            const int e = std::min(close[(size_t)list], stop);
            int n = 0;
            for (int i = list + 1; i < e && n < 1000; n++) {
                int j = i;
                while (j < e && !is(j, ",") && !is(j, ";")) j = is(j, "(") || is(j, "[") || is(j, "{") ? close[(size_t)j] + 1 : j + 1;
                j = std::min(j, e);
                Arg x = read(i, j, deep + 1);
                if (!x.name.empty()) r.fields.push_back(x);
                else if (x.t == 's') r.texts.push_back(x.s);
                else if (x.t == 'n') r.nums.push_back(x.nums[0]);
                i = j + 1;
            }
            return r;
        }
        r.t = 'w';
        for (int i = a; i < stop; i++) {
            if (is(i, "(")) { for (int j = i + 1; j < std::min(close[(size_t)i], stop) && r.s.empty(); j++) if (k[(size_t)j].t == 's') r.s = k[(size_t)j].s; i = close[(size_t)i]; continue; }
            if (word_at(i) && !is(i + 1, "(") && !is(i + 1, "[")) r.var = k[(size_t)i].s;
            else if (word_at(i) && is(i + 1, "[")) { r.var = k[(size_t)i].s; i = close[(size_t)i + 1]; }
        }
        if (!r.s.empty()) { r.t = 's'; return r; } // std::string("x"), format("x", 1)
        auto v = vars.find(r.var);
        if (v != vars.end()) { const std::string n = r.var; r = v->second; r.var = n; }
        return r;
    }

    void find_vars() { // volume = 0.6f; items[] = {"Low", "High"}; let mut on: bool = true; bool on{true}
        for (int i = 1; i + 1 < (int)k.size(); i++) {
            int v = -1, from = i + 1;
            if (is(i, "=") || is(i, ":=")) {
                v = i - 1;
                if (is(v, "]")) v = close[(size_t)v] - 1;
                if (is(v, ">") && is(i, "=")) for (int q = v; q > v - 12 && q > 2; q--) if (is(q, "<")) { v = q - 1; break; } // Array<string>
                auto call = [&] { for (int q = v; q >= 0 && q > v - 400 && k[(size_t)q].line == k[(size_t)v].line; q--) if (is(q, "(") && close[(size_t)q] > i) return true; return false; }; // an argument with a name is no variable
                for (int q = v; q > 1 && q > v - 6; q--) if (is(q, ":") && word_at(q - 1) && k[(size_t)q].line == k[(size_t)v].line && !is(q - 2, "(") && !(is(q - 2, ",") && call())) { v = q - 1; break; } // name: type = 1
            } else if (is(i, "{") && word_at(i - 1) && word_at(i - 2) && close[(size_t)i] == i + 2) v = i - 1;
            if (v < 0 || !word_at(v)) continue;
            int e = from;
            for (; e < (int)k.size() && e < from + 3000 && k[(size_t)e].t != 'e' && !is(e, ";") && !is(e, ",") && !is(e, ")") && !is(e, "}") && !(e > from && k[(size_t)e].line != k[(size_t)e - 1].line && !is(e - 1, "="));) { const bool in = is(e, "(") || is(e, "[") || is(e, "{"); e = in ? close[(size_t)e] + 1 : e + 1; }
            Arg a = read(from, std::min(e, (int)k.size() - 1));
            if (a.t && strchr("snbl", a.t)) { a.name.clear(); vars.emplace(k[(size_t)v].s, a); }
        }
    }

    Node* inside() { return open.empty() ? &root : open.back().node; }
    static bool holds(int kind) { return kind == F_CARD || kind == C_ROW || kind == C_COLUMNS || kind == C_PAGE || kind == C_WINDOW; }
    int depth(const Node* n) { int d = 0; for (; n; n = n->up) d++; return d; }
    Node* add(Node* to, int kind) { to->in.push_back(std::make_unique<Node>()); Node* n = to->in.back().get(); n->kind = kind; n->up = to; n->col = to->count < 0 ? -to->count - 1 : 0; return n; }

    void walk() {
        const int n = (int)k.size() - 1;
        std::vector<Node*> waiting; // using (a) using (b) { }
        for (int i = 0; i < n; i++) {
            const Tok& t = k[(size_t)i];
            // what ends here
            while (!open.empty() && open.back().how == 'p' && i >= open.back().at) { while (!open.empty() && open.back().how == 'p' && i >= open.back().at) open.pop_back(); }
            if (i && k[(size_t)i - 1].line != t.line) while (!open.empty() && open.back().how == 'i' && t.dent <= open.back().at) open.pop_back();
            for (size_t q = 0; q < open.size(); q++) if (open[q].how == 'p' && i >= open[q].at) { open.resize(q); break; }
            if (is(i, "{") && !waiting.empty()) { for (Node* each : waiting) open.push_back({each, 'p', close[(size_t)i]}); waiting.clear(); continue; }
            if (t.t == 'w' && is(i + 1, "(") && ends_block(plain(t.s))) {
                for (int q = (int)open.size() - 1; q >= 0 && open[(size_t)q].how != 'p' && open[(size_t)q].how != 'i'; q--) if (open[(size_t)q].how == 'e') { open.resize((size_t)q); break; }
                continue;
            }
            int a = 0; bool begins = false;
            const Word* c = call(i, &a, &begins);
            if (!c || c->kind == C_NONE) continue;
            if (count > 5000) return;
            const bool direct = k[(size_t)a].t == 's';
            const int e = direct ? a : close[(size_t)a];
            std::vector<Arg> args;
            if (direct) args.push_back(read(a, a + 1));
            else for (int j = a + 1; j < e && args.size() < 64;) {
                int q = j;
                while (q < e && !is(q, ",")) q = is(q, "(") || is(q, "[") || is(q, "{") ? close[(size_t)q] + 1 : q + 1;
                q = std::min(q, e);
                Arg x = read(j, q);
                if (x.t == 'l' && !x.fields.empty()) for (auto& y : x.fields) args.push_back(y); // { min = 0, max = 1 }
                else args.push_back(x);
                j = q + 1;
            }
            // whom it is said to: a group with a name, the call before, or whatever is open
            Node* to = nullptr;
            if (is(i - 1, ".") || is(i - 1, ":") || is(i - 1, "->")) {
                if (word_at(i - 2)) { auto it = named.find(k[(size_t)i - 2].s); if (it != named.end()) to = it->second; }
                else if (is(i - 2, ")")) { auto it = made.find(i - 2); if (it != made.end()) to = it->second; }
            }
            if (!to) to = inside();
            const int kind = c->kind;
            if (kind == C_LEFT_OUT) { left.insert(t.s); continue; }
            if (kind == C_TIP) { if (!to->in.empty() && !args.empty()) to->in.back()->tip = args[0].s; continue; }
            if (kind == C_NEXT) { for (Node* q = to; q; q = q->up) if (q->kind == C_COLUMNS) { q->count--; break; } continue; }
            if (kind == C_SAME_LINE) { if (!to->in.empty()) to->style = 100; continue; }
            if (kind == C_TABLE_ROW || kind == C_CELL) { for (Node* q = to; q; q = q->up) if (!q->in.empty() && q->in.back()->kind == F_TABLE) { std::string& s = q->in.back()->cells; if (kind == C_TABLE_ROW) s += "\n"; else { if (!s.empty() && s.back() != '\n') s += " | "; s += args.empty() ? "" : args[0].s; } break; } continue; }
            if (kind == C_WINDOW) {
                std::vector<double> z;
                for (auto& x : args) if (x.t == 'n' && x.name.empty()) for (double v : x.nums) z.push_back(v);
                std::string s; for (auto& x : args) if (x.t == 's' && (x.name.empty() || x.name == "title")) { s = x.s; break; }
                if (!s.empty() && (title.empty() || c->style == 0)) title = s.substr(0, s.find("##"));
                if (z.size() >= 2 && z[0] >= 80 && z[1] >= 60) { wide = z[0]; high = z[1]; window = c->style == 0; }
            }
            if (holds(kind) && depth(to) > 16) continue;
            Node* m;
            if (kind == C_WINDOW) m = to;
            else {
                if (holds(kind) && kind != C_ROW && kind != C_COLUMNS && open.size() && open.back().how == 's' && open.back().node == to) { open.pop_back(); to = to->up ? to->up : &root; } // the next card of a plain list
                if (kind == F_RADIO && !to->in.empty() && to->in.back()->kind == F_RADIO && args.size() > 1 && args[1].t != 'l') { // one of several that share a value
                    Node* r = to->in.back().get();
                    if (r->var == args[1].var && args[0].t == 's') { to->style = 0; r->text += "\n" + args[0].s; continue; }
                }
                if (to->style == 100) { // on one line with the one before
                    to->style = 0;
                    if (to->in.back()->kind != C_ROW || !to->in.back()->style) { auto old = std::move(to->in.back()); to->in.pop_back(); Node* row = add(to, C_ROW); row->style = 1; old->up = row; row->in.push_back(std::move(old)); }
                    to = to->in.back().get();
                }
                while (!open.empty() && open.back().how == 'n' && open.back().node == to && (int)to->in.size() >= std::max(1, to->count)) { open.pop_back(); to = to->up ? to->up : &root; } // row(2) with two in it is full
                m = add(to, kind);
                count++;
                m->style = c->style; m->args = args;
                for (auto& x : args) if (x.t == 's' && (x.name.empty() || x.name == "text" || x.name == "label" || x.name == "title")) { m->text = x.s; break; }
                for (auto& x : args) if (m->var.empty() && !x.var.empty() && x.name.empty() && x.t != 'l') m->var = x.var;
                if (kind == C_ROW || kind == C_COLUMNS) for (auto& x : args) if (x.t == 'n') { m->count = (int)clampd(x.nums[0], 1, 12); break; }
                if (kind == C_COLUMNS) { m->style = std::max(1, m->count); m->count = -1; }
                const std::string p = plain(t.s);
                if (p == "iconbutton") { m->text.clear(); m->style = 0; }
            }
            if (!holds(kind)) continue;
            made[e] = m;
            // where its inside ends
            int after = e + 1;
            const bool chain = is(after, ".") || (is(after, ":") && word_at(after + 1) && k[(size_t)after + 1].line == k[(size_t)after].line);
            int s0 = i; while (s0 > 0 && s0 > i - 40 && k[(size_t)s0 - 1].line == t.line && !is(s0 - 1, ";") && !is(s0 - 1, "{") && !is(s0 - 1, "}")) s0--;
            bool uses = false; std::string var;
            for (int q = s0; q < i; q++) { if (word_at(q) && (k[(size_t)q].s == "using" || k[(size_t)q].s == "with")) uses = true; if (is(q, "=") && word_at(q - 1)) var = k[(size_t)q - 1].s; }
            if (!var.empty() && !chain) named[var] = m;
            if (next[(size_t)i + 1] < e) { open.push_back({m, 'p', e}); continue; } // its inside is a function in the call
            while (is(after, ")")) after++;
            if (chain) continue;
            if (is(after, "{")) { waiting.push_back(m); continue; }
            if (uses && word_at(after) && (k[(size_t)after].s == "using" || k[(size_t)after].s == "with")) { waiting.push_back(m); continue; }
            if (uses && (is(after, ":") || is(after, ",") || word_at(after))) { open.push_back({m, 'i', t.dent}); continue; }
            if (begins) { open.push_back({m, 'e', 0}); continue; }
            if (uses) { int d = i, up = 0; for (; d < n; d++) { if (is(d, "{")) { d = close[(size_t)d]; continue; } if (is(d, "}")) { up = d; break; } } open.push_back({m, 'p', up ? up : n}); continue; }
            if (var.empty() && kind != C_WINDOW) open.push_back({m, kind == C_ROW && m->count ? 'n' : 's', 0});
        }
    }
    static double clampd(double v, double a, double b) { return v < a ? a : v > b ? b : v; }

    bool load(const std::string& s) {
        k = split(s);
        const int n = (int)k.size();
        close.assign((size_t)n, n - 1);
        std::vector<int> st;
        for (int i = 0; i < n; i++) {
            if (is(i, "(") || is(i, "[") || is(i, "{")) st.push_back(i);
            else if (is(i, ")") || is(i, "]") || is(i, "}")) {
                const char want = k[(size_t)i].s[0] == ')' ? '(' : k[(size_t)i].s[0] == ']' ? '[' : '{';
                for (int q = (int)st.size() - 1; q >= 0 && q > (int)st.size() - 64; q--) if (k[(size_t)st[(size_t)q]].s[0] == want) { close[(size_t)st[(size_t)q]] = i; close[(size_t)i] = st[(size_t)q]; for (size_t z = (size_t)q + 1; z < st.size(); z++) close[(size_t)st[z]] = i; st.resize((size_t)q); break; }
                if (close[(size_t)i] == n - 1) close[(size_t)i] = i; // it closes nothing
            }
        }
        next.assign((size_t)n + 1, n);
        find_vars();
        for (int i = n - 1; i >= 0; i--) { const Word* c = call(i); next[(size_t)i] = c && c->kind != C_NONE ? i : next[(size_t)i + 1]; }
        walk();
        return count > 0;
    }
};

// ---- from the calls to a form --------------------------------------------------------------------------------------

const float GAP = 10;
bool is_icon(const std::string& s) { static const std::set<std::string> all = [] { std::set<std::string> o; for (int i = 0; i < mg_icon_count(); i++) o.insert(mg_icon_name(i)); return o; }(); return all.count(s.substr(0, s.find('+'))) > 0; }
std::string id_of(const std::string& s) {
    std::string o;
    for (char c : s) { if (isalnum((u8)c) || c == '_') o += (char)c; else if (!o.empty() && o.back() != '_') o += '_'; if (o.size() >= 24) break; }
    while (!o.empty() && o.back() == '_') o.pop_back();
    if (!o.empty() && isdigit((u8)o[0])) o = "n" + o;
    return o;
}
std::string joined(const std::vector<std::string>& v) { std::string o; for (auto& s : v) { std::string t = s; for (char& c : t) if (c == '\n' || c == CUT) c = ' '; o += (o.empty() ? "" : "\n") + t; } return o; }

struct Maker {
    Form& f;
    std::map<std::string, int> used; // how often a name was wanted
    std::string unique(const std::string& base, int id) { int& c = used[base]; std::string s = c++ ? base + std::to_string(c) : base; while (true) { FormItem* o = f.find(s.c_str()); if (!o || o->id == id) return s; s = base + std::to_string(++c); } }

    int item(const Node& n, int parent, int page) {
        FormItem& i = form_add(f, n.kind, parent, 0, 0);
        i.page = page; i.style = n.style; i.tooltip = n.tip;
        memset(i.num, 0, sizeof i.num); i.str.clear(); i.hint.clear(); i.icon.clear();
        std::string text = n.text, id = text;
        const size_t hide = text.find("##");
        if (hide != text.npos) { id = text.substr(text.find_first_not_of('#', hide) == text.npos ? hide : text.find_first_not_of('#', hide)); text.resize(hide); }
        for (char& c : text) if (c == CUT) c = ' ';
        const bool named = n.kind == F_BUTTON || n.kind == F_CARD || n.kind == F_TABS || n.kind == F_LABEL || n.kind == F_STAT || n.kind == F_BADGE || n.var.empty();
        std::string low; if (named) for (char c : id) low += (char)tolower((u8)c); else low = n.var;
        low = id_of(low);
        i.name = unique(low.empty() ? FORM_KINDS[n.kind].id : low, i.id);
        const bool plain_text = n.kind != F_RADIO && n.kind != F_CHIPS && n.kind != F_LIST && n.kind != F_TABLE && n.kind != F_TABS && n.kind != F_DONUT && n.kind != F_TEXTAREA && n.kind != F_ICON && n.kind != F_ACTIVITY && n.kind != F_FAQ && n.kind != F_RADAR && n.kind != F_EQUALIZER && n.kind != F_VISUALIZER && n.kind != F_CALENDAR;
        i.text = plain_text ? text : "";

        std::vector<const Arg*> texts, words; const Arg *list = nullptr, *var = nullptr;
        std::vector<double> z; std::vector<const Arg*> held; bool range = false, on = false; size_t before = 0; std::string value;
        bool first = true;
        auto style = [&](std::string s) {
            s = plain(s);
            auto has = [&](const char* w) { return s.find(w) != s.npos; };
            if (n.kind == F_BUTTON) { if (has("accent") || has("primary")) i.style = 1; else if (has("ghost")) i.style = 2; else if (has("danger")) i.style = 3; else if (has("glass")) i.style = 4; else return false; return true; }
            if (n.kind == F_INPUT) { if (has("password")) i.style = 1; else if (has("readonly")) i.style = 2; else if (has("search")) i.style = 3; else return false; return true; }
            if (n.kind == F_TEXTAREA) { if (has("code")) i.style = 1; else if (has("readonly")) i.style = 2; else return false; return true; }
            if (n.kind == F_BADGE || n.kind == F_STAT) { if (has("success")) i.style = 1; else if (has("warning")) i.style = 2; else if (has("error") || has("danger")) i.style = 3; else return has("info"); return true; }
            return false;
        };
        for (auto& x : n.args) {
            if (!x.name.empty()) {
                const std::string& q = x.name;
                if (q == "min" || q == "minimum") { if (x.t == 'n') i.lo = (float)x.nums[0]; }
                else if (q == "max" || q == "maximum") { if (x.t == 'n') i.hi = (float)x.nums[0]; }
                else if (q == "step") { if (x.t == 'n') i.step = (float)x.nums[0]; }
                else if (q == "hint" || q == "placeholder" || q == "detail" || q == "subtitle") i.hint = x.s;
                else if (q == "icon") i.icon = x.s;
                else if (q == "format") i.format = x.s;
                else if (q == "style") { if (!style(x.s)) style(x.var); }
                else if (q == "password" && x.on) i.style = 1;
                else if (q == "readonly" && x.on) i.style = 2;
                else if (q == "accent" && x.on && n.kind == F_BUTTON) i.style = 1;
                else if (x.t == 'l') list = &x;
                else if (q == "value" || q == "default" || q == "current" || q == "checked" || q == "selected") { var = &x; if (x.t == 's') value = x.s; }
                continue;
            }
            if (x.t == 's' && x.var.empty()) { if (first) first = false; else if (!style(x.s)) texts.push_back(&x); continue; }
            if (x.t == 'l' && x.nums.size() >= 3 && n.kind == F_COLOR) { var = &x; continue; }
            if (x.t == 'l') { list = &x; continue; }
            if (x.t == 'n' && x.var.empty()) { if (x.range) range = true; for (double v : x.nums) z.push_back(v); if (!list) before = z.size(); continue; }
            if (x.t == 'b' && x.var.empty()) { on = x.on; if (!var) var = &x; continue; }
            if (style(x.var) || (n.kind == F_LABEL && first)) continue;
            held.push_back(&x);
            if (!var) var = &x;
        }
        for (auto* t : texts) if (t->s.find('%') != std::string::npos && *FORM_KINDS[n.kind].props && strstr(FORM_KINDS[n.kind].props, "format")) i.format = t->s;
        auto one = [&](const Arg* x) { return x && x->t == 'n' && !x->nums.empty(); };
        std::vector<std::string> l; if (list) l = list->texts;
        if (l.empty() && !texts.empty() && texts.back()->cut) { std::string p; for (char c : texts.back()->s) { if (c == CUT) { if (!p.empty()) l.push_back(p); p.clear(); } else p += c; } if (!p.empty()) l.push_back(p); }
        auto icon_text = [&] { for (auto* t : texts) if (is_icon(t->s)) { i.icon = t->s; return; } };
        switch (n.kind) {
        case F_BUTTON: case F_CARD: icon_text(); break;
        case F_HOLD: icon_text(); if (!z.empty()) i.step = clampf((float)z[0], .1f, 60); break;
        case F_HEALTH: icon_text(); if (one(var)) i.num[0] = (float)var->nums[0]; else if (!z.empty()) i.num[0] = (float)z[0]; if (z.size() > (one(var) ? 0u : 1u)) i.hi = std::max(1.f, (float)z[one(var) ? 0 : 1]); break;
        case F_BUBBLE: { std::string who = texts.empty() ? "" : texts[0]->s; if (texts.size() > 1 && !texts[1]->s.empty()) who += " | " + texts[1]->s; i.hint = who; i.style = on || (!z.empty() && z.back() != 0); break; }
        case F_TICKER: if (texts.empty()) break; i.text = texts[0]->s; if (!z.empty()) i.step = (float)z.back(); break;
        case F_PRICE: i.hint = i.icon = ""; if (!texts.empty()) i.hint = texts[0]->s; if (texts.size() > 1) i.hint += " | " + texts[1]->s; if (texts.size() > 2 && texts[2] != list) i.icon = texts[2]->s; if (!l.empty()) i.items = joined(l); if (texts.size() > 3) i.str = texts.back()->s; break;
        case F_QR: if (!texts.empty()) i.str = texts[0]->s; else { i.str = i.text; i.text = ""; } break;
        case F_COUNTDOWN: i.num[0] = one(var) ? (float)var->nums[0] : z.empty() ? 3600 : (float)z[0]; break;
        case F_PIN: if (!z.empty() && z.back() >= 1 && z.back() <= 12) i.hi = (float)z.back(); i.str.clear(); break;
        case F_PASSWORD: if (i.hint.empty() || !texts.empty()) i.hint = texts.empty() ? "" : texts[0]->s; break;
        case F_TIME: if (held.size() > 1 && one(held[0]) && one(held[1])) { char b[16]; snprintf(b, sizeof b, "%02d:%02d", (int)clampf((float)held[0]->nums[0], 0, 23), (int)clampf((float)held[1]->nums[0], 0, 59)); i.str = b; } break;
        case F_ICON: i.icon = is_icon(text) ? text : "star"; break;
        case F_TILE: icon_text(); if (!texts.empty() && texts[0]->s != i.icon) i.hint = texts[0]->s; [[fallthrough]];
        case F_TOGGLE: case F_CHECKBOX: i.num[0] = var ? var->on || (one(var) && var->nums[0] != 0) : on; break;
        case F_RADIO: i.items = list ? joined(l) : text; if (i.items.empty()) i.items = "First\nSecond"; if (one(var)) i.num[0] = (float)var->nums[0]; break;
        case F_COMBO: case F_LIST: case F_TABS: case F_MULTI: case F_CHIPS: case F_SEGMENTED: case F_ACTIVITY: case F_WHEEL: case F_CAROUSEL:
            if (!l.empty()) i.items = joined(l);
            if (n.kind != F_MULTI && n.kind != F_CHIPS) i.num[0] = one(var) ? (float)var->nums[0] : before && list ? (float)z[0] : 0;
            for (size_t q = 0; q < l.size(); q++) if (!value.empty() && l[q] == value) i.num[0] = (float)q;
            i.num[0] = clampf(i.num[0], 0, (float)std::max<size_t>(1, form_lines(i.items).size()) - 1);
            break;
        case F_INPUT: if (i.hint.empty()) for (auto* t : texts) { i.hint = t->s; break; } if (var && var->t == 's') i.str = var->s; break;
        case F_TEXTAREA: if (var && var->t == 's') i.str = var->s; break;
        case F_RATING: i.hi = z.empty() ? 5.f : clampf((float)z.back(), 1, 10); i.num[0] = one(var) ? (float)var->nums[0] : 0; break;
        case F_NUMBER: case F_SLIDER: case F_KNOB: case F_RANGE: case F_PROGRESS: case F_GAUGE: {
            if (n.kind == F_PROGRESS || n.kind == F_GAUGE) { double v = one(var) ? var->nums[0] : z.empty() ? 0 : z[0]; i.lo = 0; i.hi = 100; i.num[0] = (float)(v <= 1 ? v * 100 : v); break; }
            const bool two = n.kind == F_RANGE;
            const size_t mine = held.empty() && !(var && !var->name.empty()) && !range ? (two ? 2 : 1) : 0; // the value itself may be a number
            std::vector<double> v; if (z.size() > 2 || (z.size() == 1 && mine) || (two && z.size() > 3)) { for (size_t q = 0; q < mine && q < z.size(); q++) v.push_back(z[q]); }
            std::vector<double> r(z.begin() + (std::ptrdiff_t)v.size(), z.end());
            if (n.kind == F_NUMBER && (r.size() == 1 || r.size() > 2)) { i.step = (float)r[0]; r.erase(r.begin()); }
            if (r.size() >= 2 && r[1] > r[0]) { i.lo = (float)r[0]; i.hi = (float)r[1]; }
            for (auto* x : held) if (one(x)) v.push_back(x->nums[0]);
            if (var && !var->name.empty() && one(var)) v = {var->nums[0]};
            i.num[0] = v.empty() ? i.lo : (float)v[0];
            i.num[1] = two ? (v.size() > 1 ? (float)v[1] : i.hi) : 0;
            if (n.kind != F_NUMBER) { i.num[0] = clampf(i.num[0], i.lo, i.hi); if (two) i.num[1] = clampf(i.num[1], i.num[0], i.hi); }
            if (i.format.empty() && i.hi - i.lo <= 2) i.format = "%.2f";
            break;
        }
        case F_COLOR: { const Arg* c = var ? var : nullptr; const float base[4] = {.35f, .6f, 1, 1}; for (int q = 0; q < 4; q++) i.num[q] = c && (size_t)q < c->nums.size() ? clampf((float)c->nums[(size_t)q], 0, 1) : base[q]; break; }
        case F_DATE: case F_CALENDAR: { const float base[3] = {2026, 1, 1}; for (int q = 0; q < 3; q++) i.num[q] = (size_t)q < held.size() && one(held[(size_t)q]) ? (float)held[(size_t)q]->nums[0] : base[q]; i.num[1] = clampf(i.num[1], 1, 12); i.num[2] = clampf(i.num[2], 1, 28); i.num[0] = clampf(i.num[0], 1, 9999); break; }
        case F_BADGE: i.hint = texts.empty() ? "" : texts[0]->s; break;
        case F_STAT: if (!texts.empty()) i.str = texts[0]->s; else if (!z.empty()) i.str = form_num((float)z[0]); if (texts.size() > 1) i.hint = texts[1]->s; break;
        case F_ICONPICKER: i.str = var && var->t == 's' ? var->s : "star"; break;
        case F_TABLE: {
            std::string s; for (auto& c : l) s += (s.empty() ? "" : " | ") + c;
            if (!s.empty()) i.items = s;
            if (!n.cells.empty()) i.items = (s.empty() ? std::string("Name") : s) + (n.cells[0] == '\n' ? "" : "\n") + n.cells;
            i.num[0] = -1;
            break;
        }
        case F_CHART: if (list && !list->nums.empty()) { i.items.clear(); for (double v : list->nums) i.items += (i.items.empty() ? "" : "\n") + form_num((float)v); } break;
        default: break;
        }
        if (n.kind == F_LABEL && i.text.empty()) i.text = n.args.empty() || n.args[0].var.empty() ? "Text" : "{" + n.args[0].var + "}";
        return i.id;
    }
    static float height(const FormItem& i) {
        switch (i.kind) {
        case F_LABEL: return i.style == 3 ? 28.f : 19.f; case F_MARKDOWN: return 20.f * (float)form_lines(i.text).size(); case F_SEPARATOR: return 9; case F_BADGE: return 26; case F_BUTTON: return 34; case F_TILE: return 62;
        case F_TOGGLE: case F_CHECKBOX: case F_CHIPS: return 28; case F_RADIO: return 29.f * (float)form_lines(i.items).size(); case F_COMBO: case F_MULTI: case F_DATE: case F_ICONPICKER: case F_PROGRESS: return 34;
        case F_RATING: case F_COLOR: case F_KEY: return 30; case F_INPUT: return i.text.empty() ? 34.f : 54.f; case F_NUMBER: case F_SPINNER: case F_ICON: return 32; case F_SLIDER: case F_RANGE: return 38;
        case F_SEGMENTED: return i.text.empty() ? 36.f : 56.f; case F_HOLD: return 36; case F_PIN: return i.text.empty() ? 48.f : 68.f; case F_PASSWORD: return i.text.empty() ? 54.f : 74.f; case F_TIME: return 34; case F_CALENDAR: return 272; case F_BUBBLE: return 62; case F_COUNTDOWN: return i.text.empty() ? 66.f : 86.f;
        case F_TICKER: return 30; case F_ACTIVITY: return 48.f * (float)form_lines(i.items).size(); case F_FAQ: return 48.f * (float)form_lines(i.items).size() + 70; case F_PRICE: return 142 + 24.f * (float)form_lines(i.items).size(); case F_HEALTH: return 38; case F_SLOTS: return 130;
        case F_QUOTE: return 76; case F_CODEBOX: return 46 + 20.f * (float)form_lines(i.items).size(); case F_VOICE: return 46; case F_LIKE: return 34; case F_SWATCHES: return 54; case F_PLAYER: return 94; case F_MIC: return 38; case F_BATTERY: return 30; case F_TREND: return 98;
        case F_KNOB: return 104; case F_GAUGE: return 124; case F_STAT: return 92; default: return std::max(32.f, i.h);
        }
    }
    float place(const Node& n, int parent, int page, float x, float y, float w, bool full = true) { // gives its height
        w = floorf(std::max(24.f, w));
        if (n.kind == C_ROW || n.kind == C_COLUMNS) return row(n, parent, page, x, y, w);
        if (n.kind == C_PAGE || n.kind == C_WINDOW) return stack(n, parent, page, x, y, w);
        const int id = item(n, parent, page);
        float h = height(*f.find(id));
        if (n.kind == F_CARD) h = std::max(20.f, stack(n, id, 0, 0, 0, w - 28)) + 56;
        if (n.kind == F_TABS) h = std::max(h, 120.f);
        FormItem& i = *f.find(id);
        const bool small = n.kind == F_ICON || n.kind == F_SPINNER || n.kind == F_KNOB || n.kind == F_GAUGE;
        i.x = floorf(x); i.y = floorf(y); i.w = small ? std::min(w, FORM_KINDS[n.kind].w) : w;
        if (FORM_KINDS[n.kind].tall) i.h = h;
        if (!small && full && x < 1) i.anchor |= ANCHOR_RIGHT;
        return h;
    }
    float row(const Node& n, int parent, int page, float x, float y, float w) {
        const bool cols = n.kind == C_COLUMNS;
        const int c = std::max(1, cols ? n.style : n.count ? n.count : (int)n.in.size());
        const float each = floorf((w - GAP * (float)(c - 1)) / (float)c);
        std::vector<float> low((size_t)c, y);
        float top = y, tall = 0;
        for (size_t k = 0; k < n.in.size(); k++) {
            const int q = cols ? std::min(n.in[k]->col, c - 1) : (int)k % c;
            if (!cols && k && q == 0) { top += tall + GAP; tall = 0; }
            const float at = cols ? low[(size_t)q] : top, h = place(*n.in[k], parent, page, x + (each + GAP) * (float)q, at, each, c == 1);
            tall = std::max(tall, h); low[(size_t)q] = at + h + GAP;
        }
        return cols ? std::max(0.f, *std::max_element(low.begin(), low.end()) - GAP - y) : top + tall - y;
    }
    float stack(const Node& n, int parent, int page, float x, float y, float w) {
        const float y0 = y;
        for (size_t k = 0; k < n.in.size();) {
            size_t e = k; // cards beside each other when there is room
            while (e < n.in.size() && n.in[e]->kind == F_CARD) e++;
            size_t pages = k; while (pages < n.in.size() && n.in[pages]->kind == C_PAGE) pages++;
            if (pages > k + 1 || (pages > k && parent)) { // pages become tabs
                Node t; t.kind = F_TABS; t.text = "pages";
                const int id = item(t, parent, page);
                std::vector<std::string> names; float h = 60;
                for (size_t q = k; q < pages; q++) { names.push_back(n.in[q]->text.empty() ? "Page" : n.in[q]->text.substr(0, n.in[q]->text.find("##"))); h = std::max(h, stack(*n.in[q], id, (int)(q - k), 0, 0, w)); }
                FormItem& i = *f.find(id);
                i.items = joined(names); i.x = x; i.y = floorf(y); i.w = w; i.h = h + 44; i.anchor |= ANCHOR_RIGHT;
                y += i.h + GAP; k = pages;
                continue;
            }
            const int c = std::min((int)(e - k), (int)((w + GAP) / 270));
            if (c > 1) {
                const float each = floorf((w - GAP * (float)(c - 1)) / (float)c);
                std::vector<float> low((size_t)c, y);
                for (; k < e; k++) { const size_t q = (size_t)(std::min_element(low.begin(), low.end()) - low.begin()); low[q] += place(*n.in[k], parent, page, x + (each + GAP) * (float)q, low[q], each, false) + GAP; }
                y = *std::max_element(low.begin(), low.end());
                continue;
            }
            const float h = place(*n.in[k], parent, page, x, y, w);
            y += h > 0 ? h + GAP : 0;
            k++;
        }
        return std::max(0.f, y - y0 - GAP);
    }
};

// A program of the designer can have the form inside. The form then says more than the code around it.
std::string embedded(const std::string& s, size_t p) {
    const std::string mark = "megui form";
    std::string o;
    size_t b = p; while (b && strchr(" \n\r", s[b - 1])) b--;
    auto before = [&](const char* t) { const size_t n = strlen(t); return b >= n && s.compare(b - n, n, t) == 0; };
    auto until = [&](const std::string& e, size_t from) { size_t q = s.find(e, from); return s.substr(from, q == s.npos ? s.npos : q - from); };
    if (before("\"\"\"")) return unescape(until("\"\"\"", p)); // Python and Java; both let a line be indented
    if (before("(")) { o = until(")megui\"", p); for (size_t q = p + o.size(); s.compare(q, 8, ")megui\"\n") == 0 && s.compare(q + 8, 8, "R\"megui(") == 0;) { std::string m = until(")megui\"", q + 16); o += m; q += 16 + m.size(); } return o; }
    for (const char q : {'\'', '"'}) if (b >= 2 && s[b - 1] == q && (q == '\'' ? s[b - 2] == ' ' : s[b - 2] == ' ' && s.find("End Module", p) != s.npos)) { // PowerShell and Visual Basic: a quote is written twice
        for (size_t k = p; k < s.size(); k++) {
            if (q == '\'' && s.compare(k, 2, "\xE2\x80") == 0 && k + 2 < s.size() && (u8)s[k + 2] >= 0x98 && (u8)s[k + 2] <= 0x9B && s.compare(k, 3, s, k + 3, 3) == 0) { o.append(s, k, 3); k += 5; continue; }
            if (s[k] == q) {
                if (k + 1 < s.size() && s[k + 1] == q) k++;
                else if (q == '"' && s.compare(k + 1, 8, " & ChrW(") == 0) { // a quote of a typesetter
                    const int c = atoi(s.c_str() + k + 9);
                    const size_t e = s.find(") & \"", k);
                    if (e == s.npos || c < 0x2000 || c > 0x203F) break;
                    o += "\xE2\x80"; o += (char)(0x80 + c - 0x2000); k = e + 4; continue;
                } else break;
            }
            o += s[k];
        }
        return o;
    }
    if (before("@\"")) { for (size_t q = p; q < s.size(); q++) { if (s[q] == '"') { if (q + 1 < s.size() && s[q + 1] == '"') q++; else break; } o += s[q]; } return o; }
    if (before("[")) { size_t a = b - 1; while (a && s[a - 1] == '=') a--; return until("]" + std::string(b - 1 - a, '=') + "]", p); }
    if (before("`")) { size_t q = p; while (q < s.size() && s[q] != '`') q += s[q] == '\\' ? 2 : 1; return unescape(s.substr(p, std::min(q, s.size()) - p)); }
    if (b >= 2 && s[b - 1] == '"' && (s[b - 2] == '#' || s[b - 2] == 'r')) { size_t a = b - 1; while (a && s[a - 1] == '#') a--; return until("\"" + std::string(b - 1 - a, '#'), p); }
    if (before("\"")) { for (auto& t : split(s.substr(b - 1))) { if (t.t != 's') break; o += t.s; } return o; } // C: one text per line
    return s.substr(p);
}
bool form_line(const std::string& l) { // button ok at=0,0 ...
    const size_t a = l.find_first_not_of(" \t");
    if (a == l.npos) return false;
    size_t b = a; while (b < l.size() && word_char(l[b])) b++;
    const std::string w = l.substr(a, b - a);
    if (w == "megui" || w == "form") return b < l.size() && l[b] == ' ' && (l.compare(b, 6, " form ") == 0 || l.find('=') != l.npos) && l.find('(') == l.npos;
    if (l.find(" at=") == l.npos) return false;
    for (auto& k : FORM_KINDS) if (w == k.id) return true;
    return false;
}

} // namespace

std::string form_inside(const std::string& code) {
    std::string t;
    for (char c : code) if (c != '\r') t += c;
    const size_t p = std::min(t.find("megui form "), t.find("megui project "));
    if (p == t.npos) return "";
    return p == t.find_first_not_of(" \t\n") ? t : embedded(t, p);
}
// Changes f only when it could make something of the text. note: what it left out.
bool form_from_code(Form& f, const std::string& text, std::string& err, std::string& note) {
    note.clear();
    if (text.size() > 4000000) { err = "That is too much code"; return false; }
    Form n; n.name = f.name; n.path = f.path;
    std::string t;
    for (char c : text) if (c != '\r') t += c;
    const size_t first = t.find_first_not_of(" \t\n"), p = t.find("megui form ");
    if (first == t.npos) { err = "Write something, for example  button(\"Save\")"; return false; }
    const bool whole = p == first;
    std::string why;
    if (p != t.npos) {
        if (form_parse(n, whole ? t.c_str() : embedded(t, p).c_str(), why)) { f = std::move(n); return true; }
        if (!whole) { err = why; return false; }
    }
    // lines of a form stay what they are, and calls are added below
    std::string lines, code;
    for (auto& l : form_lines(t)) { const bool form = form_line(l); (form ? lines : code) += l + "\n"; (form ? code : lines) += form ? "\n" : ""; }
    Form old; old.name = f.name; old.path = f.path; old.title = f.title; old.theme = f.theme; old.background = f.background; old.titlebar = f.titlebar; old.resize = f.resize; old.w = f.w;
    const bool some = !lines.empty();
    if (some) { if (lines.compare(0, 11, "megui form ") != 0 && lines.find("\nmegui form ") == lines.npos) lines = "megui form 1\n" + lines; if (!form_parse(old, lines.c_str(), why)) { err = why; return false; } }
    Reader r;
    const bool any = r.load(code);
    if (!any && !(some && code.find_first_not_of(" \t\n") == code.npos)) {
        err = whole && !why.empty() ? why : some ? "The new lines have no control in them yet, for example  button(\"Save\")" : "No controls found yet. Write for example  button(\"Save\")  or  slider(\"Volume\", 50, 0, 100)";
        return false;
    }
    if (!r.title.empty()) old.title = r.title;
    if (r.wide > 0 && !some) old.w = clampf((float)r.wide - 28, 160, 900);
    else if (!some) { int cards = 0; for (auto& c : r.root.in) cards += c->kind == F_CARD; old.w = cards > 1 ? 560.f : 360.f; }
    float y = 0;
    if (some) for (auto& i : old.items) if (!i.parent) y = std::max(y, i.y + (i.h > 0 ? i.h : Maker::height(i)) + GAP);
    Maker m{old, {}};
    const float h = m.stack(r.root, 0, 0, 0, y, old.w);
    old.h = clampf(std::max(some ? std::max(old.h, y + h) : h, r.window ? (float)r.high - 82 : 0.f), 60, 10000);
    if (old.items.size() > 5000) { err = "That is too many controls"; return false; }
    std::string s = form_text(old); // through the file format: what the designer shows is what will be saved
    if (!form_parse(n, s.c_str(), err)) return false;
    for (auto& l : r.left) note += (note.empty() ? "" : ", ") + l;
    f = std::move(n);
    return true;
}

} // namespace mg
