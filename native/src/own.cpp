// Backgrounds and themes that people make themselves. They are kept in the form, so they go wherever it goes, and in a collection of the user.
#include "internal.h"
#include "form.h"

namespace mg {
namespace {
int studio_tab = 0;
struct Recipe { // a background made with sliders; the code is written from it
    int kind = 0; float scale = 1, speed = 1, angle = 0, strength = .8f, grain = .2f, edges = .3f, mouse = 0; bool colors = false; float a[4] = {.04f, .06f, .12f, 1}, b[4] = {.2f, .3f, .9f, 1}, c[4] = {.5f, .9f, 1, 1};
};
struct Kind { const char *id, *title, *code; }; // v: how much of the second color, s: how much of the third
const Kind KINDS[] = {
    {"gradient", "Gradient", "v = smoothstep(-.7, .7, p.y + .12 * sin(p.x * 2. + t * .5)); s = .12 * exp(-4. * dot(p, p));"},
    {"clouds", "Clouds", "float n = fbm(p * 1.6 + vec2(t * .08, -t * .05)); float m = fbm(p * 2.2 + n * 1.8 + vec2(-t * .06, t * .04)); v = m * m * 1.9; s = pow(n * m, 3.) * 2.;"},
    {"blobs", "Soft lights", "for (int i = 0; i < 5; i++) { float k = float(i) * 1.7; vec2 o = p - vec2(.75 * sin(t * .21 + k * 2.1), .42 * cos(t * .17 + k * 1.3)); float g = exp(-7. * dot(o, o)); v += g * .8; s += g * (.12 + .1 * sin(k)); }"},
    {"waves", "Waves", "for (int i = 0; i < 6; i++) { float k = float(i); float y = p.y + .08 * k - .2 + .09 * sin(p.x * (2. + k * .35) + t * (.5 + k * .09) + k * 1.9); float w = smoothstep(.0, .22, y); v = mix(v, .18 + .14 * k, w); s += .05 * exp(-abs(y) * 60.); }"},
    {"stars", "Stars", "v = .35 * smoothstep(.6, -.6, p.y); for (int i = 0; i < 3; i++) { float k = float(i) + 1.; vec2 q = p * (7. + 5. * k) + vec2(t * .12 * k, 11. * k); vec2 e = floor(q), f = fract(q) - .5; float r = corner(e); vec2 o = f - (vec2(r, corner(e + 31.)) - .5) * .7; s += step(.62, r) * exp(-dot(o, o) * (190. + 260. * r)) * (.55 + .45 * sin(t * (1. + r * 2.) + r * 40.)); }"},
    {"grid", "Grid", "vec2 q = abs(fract(p * 9. + vec2(0., t * .15)) - .5); float w = smoothstep(.485, .5, max(q.x, q.y)); v = .35 + .3 * p.y; s = w * .3 + .22 * exp(-5. * dot(p, p)) * w * 3.;"},
    {"dots", "Dots", "vec2 q = p * 16.; vec2 e = floor(q), f = fract(q) - .5; float r = .1 + .2 * (.5 + .5 * sin(e.x * .55 + e.y * .4 + t)); v = .3; s = .5 * smoothstep(r, r - .06, length(f));"},
    {"stripes", "Stripes", "float q = fract(p.x * 5. + t * .08); v = smoothstep(.0, .03, q) * smoothstep(.5, .47, q) * .7; s = .04;"},
    {"rings", "Rings", "float r = length(p); float w = .5 + .5 * sin(r * 24. - t * 1.6); v = w * exp(-1.6 * r); s = pow(w, 12.) * exp(-2.4 * r) * .7;"},
    {"rain", "Falling light", "for (int i = 0; i < 3; i++) { float k = float(i) + 1.; float x = p.x * (14. + 9. * k); float e = floor(x); float r = corner(vec2(e, k)); float y = fract(p.y * .6 - t * (.12 + .2 * r) + r * 7.); s += smoothstep(.82, 1., y) * smoothstep(.5, .1, abs(fract(x) - .5)) * step(.45, r) * .55; } v = .5 - .5 * p.y;"},
    {"plasma", "Plasma", "float w = sin(p.x * 4. + t * .7) + sin(p.y * 5. - t * .5) + sin((p.x + p.y) * 3.5 + t * .4) + sin(length(p) * 8. - t); v = .5 + .22 * w; s = .35 * smoothstep(.55, 1., .5 + .5 * sin(w * 1.8));"},
    {"cells", "Cells", "vec2 q = p * 4.; vec2 e = floor(q), f = fract(q); float n = 8., m = 8.; for (int y = -1; y < 2; y++) for (int x = -1; x < 2; x++) { vec2 g = vec2(float(x), float(y)); float r = corner(e + g), z = corner(e + g + 57.); vec2 o = g + .5 + .4 * vec2(sin(t * .6 + r * 6.3), cos(t * .5 + z * 6.3)) - f; float l = dot(o, o); if (l < n) { m = n; n = l; } else if (l < m) { m = l; } } v = clamp(1. - sqrt(n), 0., 1.); s = .55 * smoothstep(.12, .0, sqrt(m) - sqrt(n));"},
};
constexpr int KIND_COUNT = (int)(sizeof KINDS / sizeof *KINDS);

std::string dec(float v) { char b[32]; snprintf(b, sizeof b, "%.3f", (double)v); for (char* p = b; *p; p++) if (*p == ',') *p = '.'; return b; }
std::string recipe_line(const Recipe& r) {
    std::string o = std::string("// megui background kind=") + KINDS[r.kind].id + " scale=" + dec(r.scale) + " speed=" + dec(r.speed) + " angle=" + dec(r.angle) + " strength=" + dec(r.strength) + " grain=" + dec(r.grain) + " edges=" + dec(r.edges) + " mouse=" + dec(r.mouse);
    if (r.colors) for (auto& c : {std::make_pair("a", r.a), std::make_pair("b", r.b), std::make_pair("c", r.c)}) { char h[16]; snprintf(h, sizeof h, "#%08X", (unsigned)unhex({c.second[0], c.second[1], c.second[2], 1})); o += std::string(" ") + c.first + "=" + h; }
    return o;
}
std::string recipe_code(const Recipe& r) {
    const float w = r.angle * PI / 180;
    auto three = [](const float* c) { return "vec3(" + dec(c[0]) + ", " + dec(c[1]) + ", " + dec(c[2]) + ")"; };
    std::string o = recipe_line(r) + "\nvec3 effect(vec2 uv, float aspect, float time) {\n    float t = time * " + dec(r.speed) + ", v = 0., s = 0.;\n    vec2 p = uv - vec2(.5 * aspect, .5);\n";
    if (r.mouse > 0) o += "    p += (clamp(MOUSE, vec2(0., 0.), vec2(aspect, 1.)) - vec2(.5 * aspect, .5)) * " + dec(r.mouse * .3f) + ";\n";
    if (r.angle != 0) o += "    p = vec2(p.x * " + dec(cosf(w)) + " + p.y * " + dec(sinf(w)) + ", p.y * " + dec(cosf(w)) + " - p.x * " + dec(sinf(w)) + ");\n";
    if (r.scale != 1) o += "    p *= " + dec(1 / std::max(.05f, r.scale)) + ";\n";
    o += std::string("    ") + KINDS[r.kind].code + "\n";
    o += "    vec3 c = mix(" + (r.colors ? three(r.a) + ", " + three(r.b) : std::string("BACK, BACK2")) + ", clamp(v * " + dec(r.strength) + ", 0., 1.)) + " + (r.colors ? three(r.c) : std::string("ACCENT")) + " * max(s, 0.) * " + dec(r.strength) + ";\n";
    if (r.edges > 0) o += "    vec2 edge = uv / vec2(aspect, 1.) - .5;\n    c *= 1. - " + dec(r.edges) + " * smoothstep(.2, .75, length(edge));\n";
    if (r.grain > 0) o += "    c += (hash(uv * 917. + fract(time) * 13.) - .5) * " + dec(r.grain * .12f) + ";\n";
    return o + "    return clamp(c, 0., 1.);\n}\n";
}
bool recipe_read(const std::string& code, Recipe& r) {
    if (code.compare(0, 20, "// megui background ") != 0) return false;
    std::vector<std::pair<std::string, std::string>> all;
    if (!form_words(code.substr(20, code.find('\n') - 20), all)) return false;
    r = Recipe();
    bool any = false;
    for (auto& q : all) {
        float v = 0;
        unsigned c = 0;
        if (q.first == "kind") { for (int k = 0; k < KIND_COUNT; k++) if (q.second == KINDS[k].id) { r.kind = k; any = true; } }
        else if (form_read_num(q.second, v)) for (auto& s : {std::make_pair("scale", &r.scale), std::make_pair("speed", &r.speed), std::make_pair("angle", &r.angle), std::make_pair("strength", &r.strength), std::make_pair("grain", &r.grain), std::make_pair("edges", &r.edges), std::make_pair("mouse", &r.mouse)}) if (q.first == s.first) *s.second = clampf(v, -360, 360);
        for (auto& s : {std::make_pair("a", r.a), std::make_pair("b", r.b), std::make_pair("c", r.c)}) if (q.first == s.first && form_read_color(q.second, c)) { const Col q2 = hex(c); s.second[0] = q2.r; s.second[1] = q2.g; s.second[2] = q2.b; r.colors = true; }
    }
    return any;
}

// ---- the collection -----------------------------------------------------------------------

enum { MINE_BACKGROUND = 0, MINE_THEME = 1, MINE_ELEMENT = 2 };
const char* const MINE_WORDS[] = {"background", "theme", "element"};
struct Mine { int theme = 0; std::string name, text; }; // theme: which of the three it is
std::vector<Mine>& mine() { static std::vector<Mine> m; return m; }
std::string mine_file() { return user_file("MeGUI", "own.txt"); }
void mine_load() {
    static bool once = false;
    if (once) return;
    once = true;
    std::string s;
    if (!form_read(mine_file().c_str(), s)) return;
    for (auto& l : form_lines(s)) {
        std::vector<std::pair<std::string, std::string>> all;
        if (!form_words(l, all)) continue;
        Mine m;
        for (int k = 0; k < 3; k++) if (l.compare(0, strlen(MINE_WORDS[k]) + 1, std::string(MINE_WORDS[k]) + " ") == 0) m.theme = k;
        for (auto& q : all) { if (q.first == "name") m.name = q.second; if (q.first == "text") m.text = q.second; }
        if (!m.name.empty() && !m.text.empty() && mine().size() < 500) mine().push_back(m);
    }
}
bool mine_keep(const Mine& m) {
    mine_load();
    bool there = false;
    for (auto& q : mine()) if (q.theme == m.theme && q.name == m.name) { q.text = m.text; there = true; }
    if (!there) mine().push_back(m);
    std::string s = "megui own 1\n";
    for (auto& q : mine()) s += std::string(MINE_WORDS[q.theme]) + " name=" + form_quote(q.name) + " text=" + form_quote(q.text) + "\n";
    return form_write(mine_file().c_str(), s);
}
void mine_drop(int theme, const std::string& name) {
    mine().erase(std::remove_if(mine().begin(), mine().end(), [&](const Mine& q) { return q.theme == theme && q.name == name; }), mine().end());
    std::string s = "megui own 1\n";
    for (auto& q : mine()) s += std::string(MINE_WORDS[q.theme]) + " name=" + form_quote(q.name) + " text=" + form_quote(q.text) + "\n";
    form_write(mine_file().c_str(), s);
}

bool built_in_theme(const std::string& n) { for (int k = 0; k < theme_count(); k++) if (n == theme_name(k)) return true; return false; }
bool built_in_background(const std::string& n) { for (int k = 0; k < mg_background_count(); k++) if (n == mg_background_name(k)) return true; return n == "none"; }
std::string free_name(const std::string& wanted, bool theme) { std::string n = wanted.empty() ? "mine" : wanted.substr(0, 40); while (theme ? built_in_theme(n) : built_in_background(n)) n = "my " + n; return n; }
}

std::vector<OwnElement> own_elements() { mine_load(); std::vector<OwnElement> o; for (auto& q : mine()) if (q.theme == MINE_ELEMENT) o.push_back({q.name, q.text}); return o; }
bool own_element_keep(const std::string& name, const std::string& text) {
    Form f; std::string err;
    if (name.empty() || name.size() > 60 || !form_parse(f, text.c_str(), err)) { g_error = name.empty() ? "It needs a name" : err; return false; }
    if (f.items.empty()) { g_error = "There is nothing in it"; return false; }
    if (!mine_keep({MINE_ELEMENT, name, form_text(f)})) { g_error = "The list of your elements cannot be written"; return false; }
    return true;
}
void own_element_drop(const std::string& name) { mine_load(); mine_drop(MINE_ELEMENT, name); }

bool own_plain(const std::string& code, std::string& clean) { Recipe r; if (!recipe_read(code, r)) return false; clean = recipe_code(r); return true; }
std::string own_sample(int kind) { Recipe r; r.kind = kind; r.angle = 20; r.scale = 1.5f; r.mouse = .5f; r.colors = kind % 2 != 0; return kind < 0 || kind >= KIND_COUNT ? "" : recipe_code(r); }
bool own_background(const std::string& name, const std::string& code, std::string& err) { // compiles it, once
    struct Made { std::string code, err; bool ok; const void* in; size_t place; };
    static std::map<std::string, Made> made;
    auto it = made.find(name);
    const bool there = std::find(g->customFx.begin(), g->customFx.end(), name) != g->customFx.end();
    if (it != made.end() && it->second.in == &g->customFx && it->second.code == code && (there || !it->second.ok)) { err = it->second.err; return it->second.ok; }
    Made m{code, "", false, &g->customFx, 0};
    if (built_in_background(name)) m.err = "There is a background with this name";
    else if (code.size() > 20000) m.err = "The code is too long";
    else { m.ok = mg_effect_register(name.c_str(), code.c_str()) != 0; if (!m.ok) m.err = g_error; }
    err = m.err;
    const bool ok = m.ok;
    made[name] = std::move(m);
    return ok;
}
void form_own(const Form& f) { // before it is drawn: what only this form has
    if (!g) return;
    std::string err;
    if (!f.shader.empty() && !f.background.empty()) own_background(f.background, f.shader, err);
    if (!f.palette.empty() && !f.theme.empty() && !built_in_theme(f.theme)) {
        Theme t = theme_make(0);
        if (theme_read(t, f.palette)) {
            auto same = [&](const std::pair<std::string, Theme>& q) { return q.first == f.theme; };
            auto it = std::find_if(g->themes.begin(), g->themes.end(), same);
            if (it == g->themes.end()) g->themes.push_back({f.theme, t}); else it->second = t;
        }
    }
}
Theme theme_from(Col accent, bool light, float tint) { // a whole theme that goes with one color
    Theme t = theme_make(0);
    float h = 0, s = 0, v = 0; // a gray leaves the hue as it is
    to_hsv(accent, h, s, v);
    const float k = clampf(tint, 0, 1) * std::min(1.f, s * 1.4f);
    auto of = [&](float sat, float val, float a = 1) { Col c = from_hsv(h, clampf(sat * k, 0, 1), val); c.a = a; return c; };
    if (light) {
        int day = 0;
        for (int n = 0; n < theme_count(); n++) if (!strcmp(theme_name(n), "light")) day = n;
        t = theme_make(day);
        const std::pair<int, Col> all[] = {{MG_COL_BACKGROUND, of(.10f, .92f)}, {MG_COL_BACKGROUND2, of(.42f, .90f)}, {MG_COL_WINDOW, of(.015f, .99f)}, {MG_COL_SIDEBAR, of(.045f, .965f)}, {MG_COL_CARD, of(0, 1)}, {MG_COL_FIELD, of(.05f, .955f)}, {MG_COL_BORDER, of(.8f, .25f, .12f)}, {MG_COL_TEXT, of(.55f, .13f)}, {MG_COL_TEXT_DIM, of(.35f, .38f)}, {MG_COL_TEXT_FAINT, of(.25f, .56f)}};
        for (auto& q : all) t.c[q.first] = q.second;
        while (v > .3f && readable(accent, t.c[MG_COL_WINDOW]) < 4.2f) { v -= .02f; accent = from_hsv(h, std::min(1.f, s * 1.05f), v); }
    } else {
        const std::pair<int, Col> all[] = {{MG_COL_BACKGROUND, of(.60f, .075f)}, {MG_COL_BACKGROUND2, of(.85f, .55f)}, {MG_COL_WINDOW, of(.45f, .115f)}, {MG_COL_SIDEBAR, of(.50f, .092f)}, {MG_COL_CARD, of(.40f, .165f)}, {MG_COL_FIELD, of(.36f, .22f)}, {MG_COL_BORDER, of(.15f, 1, .09f)}, {MG_COL_TEXT, of(.05f, .965f)}, {MG_COL_TEXT_DIM, of(.13f, .73f)}, {MG_COL_TEXT_FAINT, of(.20f, .50f)}};
        for (auto& q : all) t.c[q.first] = q.second;
        if (v < .55f) { v = .55f; accent = from_hsv(h, s, v); }
    }
    accent.a = 1;
    t.c[MG_COL_ACCENT] = accent;
    t.c[MG_COL_ACCENT2] = from_hsv(h + .06f > 1 ? h - .94f : h + .06f, s * .72f, light ? v : std::min(1.f, v * 1.18f));
    const Col white{1, 1, 1, 1}, dark = from_hsv(h, .6f * k, .09f);
    t.c[MG_COL_ON_ACCENT] = readable(white, accent) >= 3.4f || readable(white, accent) >= readable(dark, accent) ? white : dark;
    return t;
}

// ---- the studio ---------------------------------------------------------------------------

void own_studio_open(int tab) { studio_tab = tab; mg_modal_open("own studio"); }
bool own_studio(Form& f) { // 1 = the form changed
    static Recipe r;
    static std::vector<char> code(24000), name(48), palette(12000);
    static std::string tried, err, themeText;
    static Theme t;
    static float one[4] = {.3f, .5f, 1, 1};
    static int light = 0, page = 0;
    static float tint = .7f;
    static bool open = false;
    if (!mg_modal_begin("own studio", "Your own look", 940)) { open = false; return false; }
    bool changed = false;
    const char* const TABS[] = {"Background", "Theme"};
    auto put = [](std::vector<char>& b, const std::string& s) { std::fill(b.begin(), b.end(), '\0'); memcpy(b.data(), s.data(), std::min(s.size(), b.size() - 1)); };
    auto fresh = [&] {
        mine_load();
        page = 0; err.clear(); tried.clear();
        if (studio_tab == 0) { const std::string s = f.shader.empty() ? "" : f.shader; if (s.empty() || !recipe_read(s, r)) { if (s.empty()) r = Recipe(), r.kind = 1; else page = 1; } put(code, s.empty() ? recipe_code(r) : s); put(name, f.shader.empty() ? "" : f.background); }
        else { t = theme_make(0); for (int k = 0; k < theme_count(); k++) if (f.theme == theme_name(k)) t = theme_make(k); if (!f.palette.empty()) theme_read(t, f.palette); put(palette, theme_text(t)); put(name, f.palette.empty() ? "" : f.theme); }
    };
    if (mg_tabs("studio", TABS, 2, &studio_tab) || !open) { open = true; fresh(); }
    const Rect all = alloc(0, 470);
    const float half = floorf(all.w * .5f) - 8;
    const Rect left{all.x, all.y, half, all.h}, right{all.x + half + 16, all.y, all.w - half - 16, all.h};
    if (studio_tab == 0) {
        const std::string now = code.data();
        if (now != tried && (!g->down[0] || tried.empty())) { tried = now; own_background("own studio", now, err); }
        effect("own studio", {left.x, left.y, left.w, 300}, M(MG_METRIC_CARD_RADIUS), 1);
        border({left.x, left.y, left.w, 300}, M(MG_METRIC_CARD_RADIUS), 1, T(MG_COL_BORDER));
        g->animating = true;
        lay_push(Flow::V, {left.x, left.y + 312, left.w, left.h - 312}, M(MG_METRIC_GAP));
        if (!err.empty()) mg_alert("This cannot be drawn", err.substr(0, 200).c_str(), MG_WARNING, nullptr);
        else mg_text_muted("Its colors come from the theme, unless you choose your own.");
        lay_pop();
        lay_push(Flow::V, right, M(MG_METRIC_GAP));
        const char* const HOW[] = {"Sliders", "Code", "Mine"};
        mg_tabs("background by", HOW, 3, &page);
        mg_scroll_begin("background settings", right.b() - top().y);
        if (page == 0) {
            const Recipe was = r;
            std::vector<const char*> it;
            for (auto& k : KINDS) it.push_back(k.title);
            mg_combo("Kind", &r.kind, it.data(), KIND_COUNT);
            mg_slider_float("Size", &r.scale, .2f, 4, "%.2f"); mg_slider_float("Speed", &r.speed, 0, 5, "%.2f"); mg_slider_float("Angle", &r.angle, 0, 360, "%.0f");
            mg_slider_float("Strength", &r.strength, 0, 2, "%.2f"); mg_slider_float("Dark edges", &r.edges, 0, 1, "%.2f"); mg_slider_float("Grain", &r.grain, 0, 1, "%.2f"); mg_slider_float("Follows the mouse", &r.mouse, 0, 1, "%.2f");
            int own = r.colors;
            if (mg_toggle("Own colors", &own)) r.colors = own != 0;
            if (r.colors) { mg_color("First", r.a); mg_color("Second", r.b); mg_color("Light", r.c); }
            if (recipe_line(was) != recipe_line(r)) put(code, recipe_code(r));
        } else if (page == 1) {
            mg_text_area("shader", code.data(), (int)code.size(), 330, MG_TEXT_CODE | MG_TEXT_LINE_NUMBERS);
            mg_text_muted("uv goes from 0 to 1 downwards and from 0 to aspect across. There are BACK, BACK2, ACCENT, MOUSE, MUSIC, HIT, PUSH, hash, vnoise and fbm.");
        } else {
            int n = 0;
            std::string gone;
            for (auto& q : mine()) if (q.theme == MINE_BACKGROUND) { n++; mg_row_begin(2); if (mg_button_ex((q.name + "##own").c_str(), "image", 0)) { put(code, q.text); put(name, q.name); if (recipe_read(q.text, r)) page = 0; else page = 1; } if (mg_button_ex(("Remove##" + q.name).c_str(), "trash", MG_BUTTON_GHOST)) gone = q.name; mg_row_end(); }
            if (!gone.empty()) mine_drop(MINE_BACKGROUND, gone);
            if (!n) mg_empty("image", "Nothing yet", "Keep a background, and it is here for all your forms.", 160);
        }
        mg_scroll_end();
        lay_pop();
    } else {
        Form look = f;
        look.theme = "own studio theme"; look.palette = theme_text(t);
        form_own(look);
        lay_push(Flow::V, left, M(MG_METRIC_GAP));
        form_mini(look, {left.x, left.y, left.w, left.h}, true);
        lay_pop();
        lay_push(Flow::V, right, M(MG_METRIC_GAP));
        const char* const HOW[] = {"One color", "Colors", "Shapes", "Code", "Mine"};
        mg_tabs("theme by", HOW, 5, &page);
        mg_scroll_begin("theme settings", right.b() - top().y);
        const std::string was = theme_text(t);
        if (page == 0) {
            mg_text_muted("Choose a color. The rest follows, and text stays readable.");
            bool go = mg_color("Color", one) != 0;
            const char* const DAY[] = {"Dark", "Light"};
            go = mg_tabs("day", DAY, 2, &light) != 0 || go;
            go = mg_slider_float("How colorful", &tint, 0, 1, "%.2f") != 0 || go;
            if (go) { const Theme shape = t; t = theme_from({one[0], one[1], one[2], 1}, light != 0, tint); for (int k = 0; k < MG_METRIC_COUNT; k++) if (k != MG_METRIC_GLOW) t.m[k] = shape.m[k]; }
        } else if (page == 1) for (int k = 0; k < MG_COL_COUNT; k++) { Col& c = t.c[k]; float v[4] = {c.r, c.g, c.b, c.a}; if (mg_color(COLOR_TITLES[k], v)) c = {v[0], v[1], v[2], v[3]}; }
        else if (page == 2) for (int k = 0; k < MG_METRIC_COUNT; k++) mg_slider_float(METRIC_INFO[k].label, &t.m[k], METRIC_INFO[k].lo, METRIC_INFO[k].hi, METRIC_INFO[k].f);
        else if (page == 3) { if (mg_text_area("theme text", palette.data(), (int)palette.size(), 360, MG_TEXT_CODE)) { Theme n = t; if (theme_read(n, palette.data())) t = n; } }
        else {
            int n = 0;
            std::string gone;
            for (auto& q : mine()) if (q.theme == MINE_THEME) { n++; mg_row_begin(2); if (mg_button_ex((q.name + "##own").c_str(), "palette", 0)) { theme_read(t, q.text); put(name, q.name); } if (mg_button_ex(("Remove##" + q.name).c_str(), "trash", MG_BUTTON_GHOST)) gone = q.name; mg_row_end(); }
            if (!gone.empty()) mine_drop(MINE_THEME, gone);
            if (!n) mg_empty("palette", "Nothing yet", "Keep a theme, and it is here for all your forms.", 160);
        }
        if (page != 3 && theme_text(t) != was) put(palette, theme_text(t));
        mg_scroll_end();
        lay_pop();
    }
    mg_row_begin(3);
    mg_input_text("##own name", name.data(), (int)name.size(), "Its name", 0);
    const std::string called = free_name(name.data(), studio_tab == 1);
    if (mg_button_ex("Keep for later", "bookmark", 0)) mg_notify(mine_keep({studio_tab == 1, called, studio_tab ? theme_text(t) : std::string(code.data())}) ? MG_SUCCESS : MG_ERROR, "Your collection", called.c_str(), 3);
    if (mg_button_ex("Use in this form", "check", MG_BUTTON_ACCENT) && (studio_tab == 1 || err.empty())) {
        if (studio_tab == 0) { f.background = called; f.shader = code.data(); } else { f.theme = called; f.palette = theme_text(t); }
        form_own(f);
        changed = true;
        mg_popup_close();
    }
    mg_row_end();
    mg_modal_end();
    return changed;
}
} // namespace mg

// ---- elements of your own: a few controls that belong together, under one name ---------------------------

extern "C" {
int mg_element_count(void) { return (int)mg::own_elements().size(); }
const char* mg_element_name(int index) { static std::string o; auto v = mg::own_elements(); o = index >= 0 && index < (int)v.size() ? v[(size_t)index].name : ""; return o.c_str(); }
const char* mg_element_text(const char* name) { static std::string o; o.clear(); if (name) for (auto& e : mg::own_elements()) if (e.name == name) o = e.text; return o.c_str(); }
int mg_element_save(const char* name, const char* text) { return name && text && mg::own_element_keep(name, text); }
void mg_element_remove(const char* name) { if (name) mg::own_element_drop(name); }
}
