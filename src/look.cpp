// What the people who use a program changed about its look: controls for it, and one small text that holds all of it.
#if defined(_MSC_VER) && !defined(_CRT_SECURE_NO_WARNINGS)
#define _CRT_SECURE_NO_WARNINGS // sscanf
#endif
#include "internal.h"

namespace mg {
namespace {

struct Range { const char* name; float lo, hi; };
const Range VALUES[Look::COUNT] = {{"size", .5f, 2}, {"text", 10, 20}, {"space", .7f, 1.4f}, {"corners", 0, 24}, {"glass", 0, 1}, {"frost", 0, 1}, {"glow", 0, 1}, {"calm", 0, 1}, {"sound", 0, 1}};
bool set(float v) { return !std::isnan(v); }

float channel(float c) { c = clampf(c, 0, 1); return c <= .04045f ? c / 12.92f : powf((c + .055f) / 1.055f, 2.4f); }
float light(Col c) { return .2126f * channel(c.r) + .7152f * channel(c.g) + .0722f * channel(c.b); }
float contrast(Col a, Col b) { const float x = light(a) + .05f, y = light(b) + .05f; return x > y ? x / y : y / x; } // as WCAG counts it
Col over(Col top, Col under) { Col c = mix(under, top, top.a); c.a = 1; return c; }

int find_theme(const std::string& name) {
    const auto& o = g->look.offer;
    if (name.empty() || (!o.empty() && std::find(o.begin(), o.end(), name) == o.end())) return -1;
    for (int i = 0; i < mg_theme_count(); i++) if (name == mg_theme_name(i)) return i;
    return -1;
}
void write_with(Theme& t, Col tx) { // text, and everything that is a weaker kind of it
    const Col w = over(t.c[MG_COL_WINDOW], t.c[MG_COL_BACKGROUND]);
    t.c[MG_COL_TEXT] = tx;
    t.c[MG_COL_TEXT_DIM] = mix(tx, w, .28f);
    t.c[MG_COL_TEXT_FAINT] = mix(tx, w, .5f);
    t.c[MG_COL_BORDER] = fade(tx, .09f);
}
// Backgrounds may be see-through, so what counts is the color people see.
Col seen(const Theme& t, int slot) {
    const Col w = over(t.c[MG_COL_WINDOW], t.c[MG_COL_BACKGROUND]);
    return slot == MG_COL_WINDOW ? w : over(t.c[slot], w);
}
float worst(const Theme& t) {
    float c = 21;
    for (int k : {MG_COL_WINDOW, MG_COL_CARD, MG_COL_FIELD}) c = std::min(c, contrast(t.c[MG_COL_TEXT], seen(t, k)));
    return c;
}

Look& change() {
    Look& k = g->look;
    if (!k.on) { k.on = true; k.base = g->thTo; }
    k.dirty = true;
    return k;
}
void apply() {
    Look& k = g->look;
    if (!k.on) return;
    g->follow &= ~FOLLOW_THEME;
    bool some = !k.theme.empty();
    for (bool h : k.has) some = some || h;
    for (float v : k.v) some = some || set(v);
    if (some) g->thTo = look_over(k.base);
    else { g->thTo = k.base; k.on = false; }
    if (g->frame == 0) g->th = g->thTo;
}
void outside_theme() { // the zoom and the sounds are no part of a theme
    const Look& k = g->look;
    zoom_to(k.zoom0 * (set(k.v[Look::SIZE]) ? k.v[Look::SIZE] : 1));
    sound_ui_set(set(k.v[Look::SOUND]) ? k.v[Look::SOUND] : k.sound0);
}
void clear_choices(Look& k) {
    k.theme.clear();
    for (bool& h : k.has) h = false;
    for (float& v : k.v) v = NAN;
}

void save() {
    Look& k = g->look;
    k.dirty = false;
    if (k.path.empty()) return;
    const std::string s = mg_look_text();
    if (FILE* f = open_file(k.path.c_str(), "wb")) {
        fwrite(s.data(), 1, s.size(), f);
        if (fclose(f) == 0) keep_file(k.path.c_str());
    }
}

// ---- the controls ----

void preview(const Rect& r, float rad, const Theme& t) {
    gradient(r, rad, t.c[MG_COL_BACKGROUND], t.c[MG_COL_BACKGROUND2], true);
    const Rect w{r.x + r.w * .13f, r.y + r.h * .2f, r.w * .87f, r.h * .8f};
    const float wr = std::min(7.f, t.m[MG_METRIC_WINDOW_RADIUS] * .4f);
    Radii own;
    own.on = true;
    own.v[0] = wr; own.v[2] = rad; // the window reaches the bottom right corner of the picture
    {
        Shape use(own);
        rect(w, rad, seen(t, MG_COL_WINDOW));
        border(w, rad, 1, fade(t.c[MG_COL_TEXT], .16f));
    }
    clip_push(r);
    const float x = w.x + 7, right = r.r() - 7;
    rect({x, w.y + 7, (right - x) * .5f, 3.5f}, 1.7f, t.c[MG_COL_TEXT]);
    rect({x, w.y + 14, (right - x) * .34f, 3}, 1.5f, t.c[MG_COL_TEXT_DIM]);
    const Rect c{x, w.y + 22, right - x, w.b() - w.y - 28};
    rect(c, std::min(4.f, t.m[MG_METRIC_CARD_RADIUS] * .35f), seen(t, MG_COL_CARD));
    const float y = c.cy();
    rect({c.x + 6, y - 1.5f, c.w - 38, 3}, 1.5f, t.c[MG_COL_FIELD].a < 1 ? seen(t, MG_COL_FIELD) : t.c[MG_COL_FIELD]);
    rect({c.x + 6, y - 1.5f, (c.w - 38) * .6f, 3}, 1.5f, t.c[MG_COL_ACCENT]);
    rect({c.r() - 24, y - 4.5f, 17, 9}, std::min(4.5f, t.m[MG_METRIC_FIELD_RADIUS]), t.c[MG_COL_ACCENT]);
    circle(c.r() - 11.5f, y, 2.8f, t.c[MG_COL_ON_ACCENT]);
    clip_pop();
}
bool tile(const Rect& r, const char* id, const char* name, const Theme& t, bool on) {
    const u64 key = widget_id(id);
    const Hit h = hit(key, r);
    const float a = anim(key, 0, on ? 1.f : 0.f), hv = anim(key, 1, h.hover ? 1.f : 0.f), rad = std::min(10.f, M(MG_METRIC_CARD_RADIUS));
    const Rect p{r.x + 3, r.y + 3, r.w - 6, r.h - 25};
    preview(p, rad, t);
    border(p, rad, 1, fade(T(MG_COL_TEXT), .12f + .2f * hv));
    if (a > .01f) border({p.x - 3 * a, p.y - 3 * a, p.w + 6 * a, p.h + 6 * a}, rad + 3 * a, 2, fade(T(MG_COL_ACCENT), a));
    const float s = fsz() - 1.5f, tw = std::min(p.w, text_w(name, nullptr, s, on) + 2);
    std::string shown = name;
    if (!shown.empty() && shown[0] >= 'a' && shown[0] <= 'z') shown[0] = (char)(shown[0] - 32);
    text_fit(p.cx() - tw * .5f, r.b() - 10, p.w, s, on, mix(T(MG_COL_TEXT_DIM), T(MG_COL_TEXT), std::max(a, hv)), shown.c_str());
    focus_ring(h, p, rad);
    set_last(key, r, h.hover);
    return h.click;
}
bool themes() {
    Look& k = g->look;
    std::vector<int> list = {-1}; // the look of the program comes first
    for (int i = 0; i < mg_theme_count(); i++) if (k.offer.empty() || find_theme(mg_theme_name(i)) >= 0) list.push_back(i);
    const Theme& own = k.on ? k.base : g->thTo;
    const int now = find_theme(k.theme), n = (int)list.size();
    const float gap = 8;
    const int cols = std::max(2, std::min(6, (int)((top().w + gap) / (104 + gap)))), few = cols * 2;
    const bool cut = n > few + cols && !k.all, long_ = k.all && n > few + cols * 4; // a long list gets a place of its own
    if (long_) {
        static char want[48];
        mg_search("##theme search", want, sizeof want, "Find a theme, for example nature or glass");
        std::string w = want;
        for (char& c : w) c = (char)tolower((unsigned char)c);
        if (!w.empty()) list.erase(std::remove_if(list.begin(), list.end(), [&](int i) { std::string q = i < 0 ? "original" : std::string(mg_theme_name(i)) + " " + mg_theme_group(mg_theme_name(i)); for (char& c : q) c = (char)tolower((unsigned char)c); return q.find(w) == q.npos; }), list.end());
        mg_scroll_begin("##all themes", 330);
        if (list.empty()) mg_text_muted("Nothing has that name");
    }
    const float full = top().w;
    if (cut) {
        const auto at = std::find(list.begin(), list.end(), now);
        if (at - list.begin() >= few) std::swap(list[(size_t)few - 1], *at); // what is in use is always in sight
        list.resize((size_t)few);
    }
    const float w = (full - gap * (cols - 1)) / cols, h = 86;
    bool ch = false;
    Rect line;
    for (int i = 0; i < (int)list.size(); i++) {
        if (i % cols == 0) line = alloc(0, h);
        const int t = list[(size_t)i];
        if (long_ && intersect(line, g->clips.back()).h <= 0) continue;
        const std::string name = t < 0 ? "original" : mg_theme_name(t);
        if (tile({line.x + (i % cols) * (w + gap), line.y, w, h}, ("theme " + std::to_string(t)).c_str(), name.c_str(), t < 0 ? own : theme_at(t), t == now)) {
            Look& c = change();
            c.theme = t < 0 ? "" : name;
            // A theme is chosen to be seen as it is.
            for (bool& b : c.has) b = false;
            for (int v : {Look::LIQUID, Look::FROST, Look::GLOW, Look::CORNERS}) c.v[v] = NAN;
            ch = true;
        }
    }
    if (long_) mg_scroll_end();
    if (n > few + cols && mg_button_ex(k.all ? "Fewer themes" : ("All " + std::to_string(n) + " themes##all").c_str(), k.all ? "chevron-up" : "chevron-down", MG_BUTTON_GHOST)) k.all = !k.all;
    return ch;
}
bool accents() {
    static const u32 some[] = {0x3B82F6FF, 0x7C5CF5FF, 0xC04FD8FF, 0xEC4899FF, 0xE5484DFF, 0xF0713AFF, 0xE8A917FF, 0x4FA83DFF, 0x12A594FF, 0x0EA5C6FF, 0x8A93A3FF};
    const int n = (int)(sizeof some / sizeof *some);
    const float size = 24, room = top().w - 4 - size;
    const int cols = std::max(2, std::min(n, (int)(room / 29) + 1)); // on one line where possible
    const float step = std::min(38.f, room / (cols - 1));
    bool ch = false;
    Rect line;
    for (int i = 0; i < n; i++) {
        if (i % cols == 0) line = alloc(0, size + 4);
        const Rect r{line.x + 2 + (i % cols) * step, line.y + 2, size, size};
        const u64 id = widget_id(("accent " + std::to_string(i)).c_str());
        const Hit h = hit(id, r);
        const Col c = hex(some[i]);
        const bool on = unhex(g->thTo.c[MG_COL_ACCENT]) == some[i];
        const float a = anim(id, 0, on ? 1.f : 0.f), hv = anim(id, 1, h.hover ? 1.f : 0.f), d = size * .5f - 3 * a + hv * (1 - a);
        circle(r.cx(), r.cy(), d, c);
        if (a > .01f) border(r, size * .5f, 2, fade(c, a));
        focus_ring(h, r, size * .5f);
        set_last(id, r, h.hover);
        if (h.click) { Look& k = change(); k.has[MG_COL_ACCENT] = true; k.c[MG_COL_ACCENT] = c; ch = true; }
    }
    return ch;
}
bool color(const char* label, int slot) {
    const Col c = g->thTo.c[slot];
    float v[4] = {c.r, c.g, c.b, c.a};
    if (!mg_color(label, v)) return false;
    Look& k = change();
    k.has[slot] = true;
    k.c[slot] = {v[0], v[1], v[2], slot == MG_COL_ACCENT || slot == MG_COL_TEXT ? 1 : v[3]}; // nobody should lose sight of these
    return true;
}
bool slider(const char* label, int which, float now, const char* f, float scale = 1) {
    float v = now * scale;
    if (!mg_slider_float(label, &v, VALUES[which].lo * scale, VALUES[which].hi * scale, f)) return false;
    change().v[which] = v / scale;
    return true;
}

} // namespace

Theme look_over(const Theme& base) {
    const Look& k = g->look;
    const int at = find_theme(k.theme);
    Theme t = at < 0 ? base : theme_at(at);
    const bool dark = light(t.c[MG_COL_TEXT]) > light(over(t.c[MG_COL_WINDOW], t.c[MG_COL_BACKGROUND]));

    if (set(k.v[Look::LIQUID])) {
        const bool on = k.v[Look::LIQUID] > .5f;
        if (on && t.m[MG_METRIC_LIQUID] < .5f) {
            t.m[MG_METRIC_LIQUID] = t.m[MG_METRIC_GLASS] = 1;
            t.m[MG_METRIC_SMOOTHING] = std::max(t.m[MG_METRIC_SMOOTHING], .6f);
            t.c[MG_COL_WINDOW] = fade(over(t.c[MG_COL_WINDOW], t.c[MG_COL_BACKGROUND]), dark ? .42f : .56f);
            t.c[MG_COL_SIDEBAR] = t.c[MG_COL_WINDOW];
            t.c[MG_COL_CARD] = dark ? Col{1, 1, 1, .08f} : Col{1, 1, 1, .4f};
            t.c[MG_COL_FIELD] = fade(t.c[MG_COL_TEXT], dark ? .15f : .11f);
        } else if (!on && t.m[MG_METRIC_LIQUID] > .5f) {
            t.m[MG_METRIC_LIQUID] = t.m[MG_METRIC_GLASS] = 0;
            const Col w = dark ? mix(over(t.c[MG_COL_WINDOW], t.c[MG_COL_BACKGROUND]), {0, 0, 0, 1}, .2f) : mix(over(t.c[MG_COL_WINDOW], t.c[MG_COL_BACKGROUND]), {1, 1, 1, 1}, .5f);
            t.c[MG_COL_WINDOW] = t.c[MG_COL_SIDEBAR] = w;
            t.c[MG_COL_CARD] = dark ? mix(w, t.c[MG_COL_TEXT], .05f) : Col{1, 1, 1, 1};
            t.c[MG_COL_FIELD] = mix(w, t.c[MG_COL_TEXT], .09f);
        }
    }
    if (set(k.v[Look::FROST])) t.m[MG_METRIC_GLASS_BLUR] = k.v[Look::FROST];
    if (set(k.v[Look::GLOW])) t.m[MG_METRIC_GLOW] = k.v[Look::GLOW];
    if (set(k.v[Look::CALM]) && k.v[Look::CALM] > .5f) { t.m[MG_METRIC_MOTION_SPEED] = 20; t.m[MG_METRIC_BOUNCE] = 0; }

    // Colors that were not chosen follow the ones that were.
    if (k.has[MG_COL_ACCENT]) {
        const Col c = k.c[MG_COL_ACCENT];
        t.c[MG_COL_ACCENT] = c;
        t.c[MG_COL_ACCENT2] = dark ? mix(c, {1, 1, 1, 1}, .25f) : mix(c, {0, 0, 0, 1}, .08f);
        on_accent(t);
    }
    if (k.has[MG_COL_BACKGROUND]) { t.c[MG_COL_BACKGROUND] = k.c[MG_COL_BACKGROUND]; t.c[MG_COL_BACKGROUND2] = mix(k.c[MG_COL_BACKGROUND], t.c[MG_COL_ACCENT], .35f); }
    for (int s : {MG_COL_WINDOW, MG_COL_CARD, MG_COL_FIELD}) if (k.has[s]) t.c[s] = k.c[s];
    if (k.has[MG_COL_WINDOW]) {
        const Col w = t.c[MG_COL_WINDOW], solid = over(w, t.c[MG_COL_BACKGROUND]);
        const bool night = contrast(solid, {1, 1, 1, 1}) >= contrast(solid, {0, 0, 0, 1});
        const Col ink = night ? Col{1, 1, 1, 1} : Col{0, 0, 0, 1};
        t.c[MG_COL_SIDEBAR] = mix(w, {0, 0, 0, w.a}, night ? .16f : .035f);
        if (!k.has[MG_COL_CARD]) { t.c[MG_COL_CARD] = night ? mix(w, ink, .045f) : mix(w, {1, 1, 1, 1}, .6f); t.c[MG_COL_CARD].a = w.a; }
        if (!k.has[MG_COL_FIELD]) { t.c[MG_COL_FIELD] = mix(w, ink, night ? .1f : .07f); t.c[MG_COL_FIELD].a = w.a; }
    }
    if (k.has[MG_COL_TEXT]) write_with(t, k.c[MG_COL_TEXT]);
    else if ((k.has[MG_COL_WINDOW] || k.has[MG_COL_CARD] || k.has[MG_COL_FIELD] || k.has[MG_COL_BACKGROUND]) && worst(t) < 4.5f) {
        Theme a = t, b = t;
        write_with(a, hex(0xF2F4F8FF));
        write_with(b, hex(0x14171CFF));
        t = worst(a) >= worst(b) ? a : b;
    }

    if (set(k.v[Look::CORNERS])) {
        const float c = k.v[Look::CORNERS];
        t.m[MG_METRIC_CARD_RADIUS] = c; t.m[MG_METRIC_WINDOW_RADIUS] = c * 1.25f; t.m[MG_METRIC_FIELD_RADIUS] = c * .7f;
        t.m[MG_METRIC_POPUP_RADIUS] = t.m[MG_METRIC_BUTTON_RADIUS] = -1;
        if (c < 2) t.m[MG_METRIC_SWITCH_RADIUS] = t.m[MG_METRIC_CHECK_RADIUS] = t.m[MG_METRIC_KNOB_RADIUS] = c;
    }
    if (set(k.v[Look::SPACE])) {
        const float f = k.v[Look::SPACE];
        t.m[MG_METRIC_PADDING] *= f; t.m[MG_METRIC_GAP] *= f;
        t.m[MG_METRIC_ROW_HEIGHT] *= .5f + .5f * f;
    }
    if (set(k.v[Look::TEXT])) {
        const float more = k.v[Look::TEXT] - t.m[MG_METRIC_FONT_SIZE];
        t.m[MG_METRIC_FONT_SIZE] += more;
        t.m[MG_METRIC_ROW_HEIGHT] += more * 1.4f;
        t.m[MG_METRIC_HEADER_HEIGHT] += std::max(0.f, more * 1.4f);
    }
    t.m[MG_METRIC_ROW_HEIGHT] = std::max(18.f, t.m[MG_METRIC_ROW_HEIGHT]);
    return t;
}
std::string laterFile; // both can be called before the app is open
std::vector<std::string> laterThemes;
void look_frame() {
    if (!laterThemes.empty()) { std::vector<const char*> v; for (auto& s : laterThemes) v.push_back(s.c_str()); mg_look_themes(v.data(), (int)v.size()); laterThemes.clear(); }
    if (!laterFile.empty()) { const std::string s = std::move(laterFile); laterFile.clear(); mg_look_file(s.c_str()); }
    if (g->look.dirty && !g->down[0]) save(); // not at every step of a drag
}
void look_close() { if (g->look.dirty) save(); }

} // namespace mg

using namespace mg;
extern "C" {
const char* mg_look_text(void) {
    static std::string out;
    out.clear();
    if (!g || !g->look.on) return "";
    const Look& k = g->look;
    char b[96];
    out = "megui-look 1\n";
    if (!k.theme.empty()) out += "theme " + k.theme + "\n";
    for (int i = 0; i < MG_COL_COUNT; i++) if (k.has[i]) { snprintf(b, sizeof b, "color %s #%08X\n", COLOR_NAMES[i], (unsigned)unhex(k.c[i])); out += b; }
    for (int i = 0; i < Look::COUNT; i++) if (set(k.v[i])) { snprintf(b, sizeof b, "value %s %d\n", VALUES[i].name, (int)lroundf(k.v[i] * 1000)); out += b; } // thousandths: some languages write a comma in 0.5
    return out.c_str();
}
int mg_look_apply(const char* text) {
    if (!g || !text) return 0;
    while (*text && strchr(" \t\r\n", *text)) text++;
    if (strncmp(text, "megui-look 1", 12) || (text[12] && !strchr(" \r\n", text[12]))) return 0;
    Look& k = change();
    clear_choices(k);
    for (const char* p = text; *p;) {
        const char* e = strchr(p, '\n');
        std::string s(p, e ? (size_t)(e - p) : strlen(p));
        p = e ? e + 1 : p + s.size();
        while (!s.empty() && strchr(" \t\r", s.back())) s.pop_back();
        char name[32];
        unsigned c;
        int v;
        if (!s.compare(0, 6, "theme ")) k.theme = s.substr(6, 64);
        else if (s.size() < 80 && sscanf(s.c_str(), "color %31s #%8x", name, &c) == 2) { for (int i = 0; i < MG_COL_COUNT; i++) if (!strcmp(name, COLOR_NAMES[i])) { k.has[i] = true; k.c[i] = hex(c); } }
        else if (s.size() < 80 && sscanf(s.c_str(), "value %31s %9d", name, &v) == 2) { for (int i = 0; i < Look::COUNT; i++) if (!strcmp(name, VALUES[i].name)) k.v[i] = clampf((float)v / 1000, VALUES[i].lo, VALUES[i].hi); }
    }
    apply();
    outside_theme();
    return 1;
}
void mg_look_reset(void) {
    if (!g || !g->look.on) return;
    clear_choices(change());
    apply();
    outside_theme();
}
int mg_look_file(const char* path) {
    if (!path || !*path) return 0;
    if (!g) { laterFile = path; return 0; }
    Look& k = g->look;
    if (k.dirty) save();
    k.path = path;
    FILE* f = open_file(path, "rb");
    if (!f) return 0;
    std::string s;
    char b[1024];
    for (size_t n; s.size() < 65536 && (n = fread(b, 1, sizeof b, f)) > 0;) s.append(b, n);
    fclose(f);
    const int ok = mg_look_apply(s.c_str());
    k.dirty = false;
    return ok;
}
void mg_look_themes(const char* const* names, int count) {
    if (!g) { laterThemes.clear(); for (int i = 0; names && i < count; i++) if (names[i]) laterThemes.push_back(names[i]); return; }
    g->look.offer.clear();
    for (int i = 0; names && i < count; i++) if (names[i]) g->look.offer.push_back(names[i]);
    apply();
}
int mg_look(unsigned parts) {
    if (!g || g->lay.empty()) return 0;
    if (!(parts & 511)) parts = 511;
    Look& k = g->look;
    const bool plain = g->plain;
    g->plain = true; // saved here, not with the controls of the program
    id_push("look");
    bool ch = false;
    int drawn = 0;
    auto part = [&](unsigned p, const char* title) {
        if (!(parts & p)) return false;
        if (drawn++) mg_separator();
        mg_heading(title);
        return true;
    };
    if (part(MG_LOOK_THEME, "Theme")) ch = themes() || ch;
    if (part(MG_LOOK_ACCENT | MG_LOOK_COLORS, "Colors")) {
        if (parts & MG_LOOK_ACCENT) { ch = accents() || ch; ch = color("Accent", MG_COL_ACCENT) || ch; }
        if (parts & MG_LOOK_COLORS) {
            ch = color("Background", MG_COL_BACKGROUND) || ch;
            ch = color("Windows", MG_COL_WINDOW) || ch;
            ch = color("Cards", MG_COL_CARD) || ch;
            ch = color("Fields", MG_COL_FIELD) || ch;
            ch = color("Text", MG_COL_TEXT) || ch;
            if (k.has[MG_COL_TEXT] && worst(g->thTo) < 3) {
                mg_text_colored("This text is hard to read here.", unhex(T(MG_COL_WARNING)));
                if (mg_button_ex("Choose for me", "wand", MG_BUTTON_DEFAULT)) { change().has[MG_COL_TEXT] = false; ch = true; }
            }
        }
    }
    if (part(MG_LOOK_SIZE | MG_LOOK_SHAPE, "Size and shape")) {
        if (parts & MG_LOOK_SIZE) {
            static const float steps[] = {.75f, .9f, 1, 1.1f, 1.25f, 1.5f, 1.75f, 2};
            static const char* const names[] = {"75%", "90%", "100%", "110%", "125%", "150%", "175%", "200%"};
            const float now = set(k.v[Look::SIZE]) ? k.v[Look::SIZE] : 1;
            int at = 0;
            for (int i = 1; i < 8; i++) if (fabsf(steps[i] - now) < fabsf(steps[at] - now)) at = i;
            if (mg_combo("Size of everything", &at, names, 8)) { change().v[Look::SIZE] = steps[at]; ch = true; }
            ch = slider("Text size", Look::TEXT, g->thTo.m[MG_METRIC_FONT_SIZE], "%.1f") || ch;
        }
        if (parts & MG_LOOK_SHAPE) {
            ch = slider("Corners", Look::CORNERS, g->thTo.m[MG_METRIC_CARD_RADIUS], "%.0f") || ch;
            ch = slider("Spacing", Look::SPACE, set(k.v[Look::SPACE]) ? k.v[Look::SPACE] : 1, "%.0f%%", 100) || ch;
        }
    }
    if (part(MG_LOOK_GLASS | MG_LOOK_MOTION | MG_LOOK_SOUND, "Effects")) {
        if (parts & MG_LOOK_GLASS) {
            int on = g->thTo.m[MG_METRIC_LIQUID] > .5f;
            if (mg_toggle("Liquid glass", &on)) { change().v[Look::LIQUID] = (float)on; ch = true; }
            if (on) ch = slider("Frosting", Look::FROST, g->thTo.m[MG_METRIC_GLASS_BLUR], "%.0f%%", 100) || ch;
            ch = slider("Glow", Look::GLOW, g->thTo.m[MG_METRIC_GLOW], "%.0f%%", 100) || ch;
        }
        if (parts & MG_LOOK_MOTION) {
            int calm = set(k.v[Look::CALM]) && k.v[Look::CALM] > .5f;
            if (mg_toggle("Less movement", &calm)) { change().v[Look::CALM] = calm ? 1.f : NAN; ch = true; }
        }
        if (parts & MG_LOOK_SOUND) ch = slider("Sounds", Look::SOUND, sound_ui(), "%.0f%%", 100) || ch;
    }
    if (drawn) mg_separator();
    mg_row_begin(parts & MG_LOOK_SHARE ? 3 : 1);
    if (parts & MG_LOOK_SHARE) {
        if (mg_button_ex("Copy", "copy", MG_BUTTON_GHOST)) {
            clipboard_set(k.on ? mg_look_text() : "megui-look 1\n");
            mg_notify(MG_SUCCESS, "Copied", "Send it to someone, who can paste it here", 3);
        }
        if (mg_button_ex("Paste", "clipboard", MG_BUTTON_GHOST)) {
            const char* s = clipboard_get();
            if (mg_look_apply(s ? s : "")) ch = true;
            else mg_notify(MG_WARNING, "Nothing to paste", "Copy a look first", 3);
        }
    }
    mg_disabled_begin(!k.on);
    if (mg_button_ex("Reset", "undo", MG_BUTTON_GHOST)) { mg_look_reset(); ch = true; }
    mg_disabled_end();
    mg_row_end();
    id_pop();
    g->plain = plain;
    if (ch) { apply(); outside_theme(); }
    return ch;
}
int mg_look_button(unsigned parts) {
    if (!g || g->lay.empty()) return 0;
    id_push("lookbutton");
    const bool open = mg_icon_button("look", "palette", "Appearance") != 0;
    const Item it = g->last;
    const u64 pid = hash(it.id, "look");
    if (open) popup_open(pid, false);
    int ch = 0;
    if (popup_begin(pid, it.r, 388, 540)) {
        Layout& l = top();
        l.x += 9; l.x0 += 9; l.w -= 18;
        alloc(0, 1);
        ch = mg_look(parts);
        alloc(0, 1);
        popup_end();
    }
    g->last = it;
    id_pop();
    return ch;
}
}
