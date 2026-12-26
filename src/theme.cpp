#if defined(_MSC_VER) && !defined(_CRT_SECURE_NO_WARNINGS)
#define _CRT_SECURE_NO_WARNINGS // sscanf
#endif
#include "internal.h"

namespace mg {

const char* const THEME_NAMES[] = {"ocean", "violet", "rose", "frost", "crimson", "eclipse", "lunar", "emerald", "graphite", "light", "liquid", "liquid light"};
const char* const COLOR_NAMES[] = {"background", "background2", "window", "sidebar", "card", "field", "border", "text", "text_dim", "text_faint", "accent", "accent2", "on_accent", "danger", "success", "warning", "shadow"};
const char* const METRIC_NAMES[] = {"window_radius", "card_radius", "field_radius", "font_size", "row_height", "padding", "gap", "glass", "glow", "solid", "smoothing", "border_width", "shadow", "popup_radius", "button_radius",
    "switch_radius", "check_radius", "knob_radius", "knob_size", "track_height", "scrollbar", "header_height", "icon_stroke", "motion_speed", "bounce", "liquid", "glass_blur", "glass_refraction", "glass_dispersion", "glass_highlight", "glass_depth", "glass_light"};
static_assert(sizeof COLOR_NAMES / sizeof *COLOR_NAMES == MG_COL_COUNT && sizeof METRIC_NAMES / sizeof *METRIC_NAMES == MG_METRIC_COUNT, "one name for each");
int theme_count() { return (int)(sizeof(THEME_NAMES) / sizeof(*THEME_NAMES)); }

Theme theme_make(int i) {
    Theme t;
    auto set = [&](u32 bg, u32 bg2, u32 win, u32 side, u32 card, u32 field, u32 edge, u32 tx, u32 dim, u32 faint, u32 acc, u32 acc2, u32 on) {
        u32 v[] = {bg, bg2, win, side, card, field, edge, tx, dim, faint, acc, acc2, on, 0xF0565BFF, 0x3FCF8EFF, 0xF2B24CFF, 0x00000090};
        for (int k = 0; k < MG_COL_COUNT; k++) t.c[k] = hex(v[k]);
    };
    static const float m[MG_METRIC_COUNT] = {14, 11, 8, 13.5f, 30, 14, 12, 0, .55f, 0, 0, 1, 1, -1, -1, -1, -1, -1, 13, 5, 5, 54, 1.8f, 1, .25f, 0, .5f, .8f, .2f, .75f, 18, 235};
    memcpy(t.m, m, sizeof m);
    auto liquid = [&] {
        t.m[MG_METRIC_LIQUID] = t.m[MG_METRIC_GLASS] = 1; t.m[MG_METRIC_SMOOTHING] = .7f; t.m[MG_METRIC_WINDOW_RADIUS] = 26; t.m[MG_METRIC_CARD_RADIUS] = 22; t.m[MG_METRIC_FIELD_RADIUS] = 11;
        t.m[MG_METRIC_POPUP_RADIUS] = 18; t.m[MG_METRIC_BUTTON_RADIUS] = 99; t.m[MG_METRIC_GLOW] = 0; t.m[MG_METRIC_BOUNCE] = .5f; t.m[MG_METRIC_KNOB_SIZE] = 18; t.m[MG_METRIC_TRACK_HEIGHT] = 6; t.m[MG_METRIC_PADDING] = 16;
    };
    switch (i) {
    default:
    case 0: set(0x0A1520FF, 0x1E4A63FF, 0x0E1116F5, 0x0B0E12F0, 0x13171EFF, 0x1A1F28FF, 0xFFFFFF12, 0xE9EDF3FF, 0x98A2B0FF, 0x5D6673FF, 0x3B82F6FF, 0x60A5FAFF, 0xFFFFFFFF); break;
    case 1: set(0x0B0818FF, 0x4B2F9EFF, 0x100E19F2, 0x0D0B15F0, 0x161422FF, 0x1E1B2DFF, 0xFFFFFF10, 0xECEAF7FF, 0x9A95B3FF, 0x625D7AFF, 0x6D63D8FF, 0x8F87F5FF, 0xFFFFFFFF); t.square = 1; break;
    case 2: set(0xE7B7A8FF, 0x8E4A78FF, 0x141314F7, 0x111011F5, 0x1A191AFF, 0x232123FF, 0xFFFFFF10, 0xEFEBECFF, 0xA39B9DFF, 0x665F61FF, 0x9E6B76FF, 0xC08A95FF, 0xFFFFFFFF); t.m[MG_METRIC_GLOW] = .2f; break;
    case 3: set(0x18222AFF, 0x7E97A3FF, 0x0D1114B8, 0x0A0D1070, 0xFFFFFF0D, 0xFFFFFF12, 0xFFFFFF1C, 0xF4F7F9FF, 0xB3BCC2FF, 0x7D878EFF, 0xF1F4F6FF, 0xFFFFFFFF, 0x14181BFF); t.m[MG_METRIC_GLASS] = 1; t.m[MG_METRIC_GLOW] = .35f; t.m[MG_METRIC_SOLID] = 1; break;
    case 4: set(0x3A0F1EFF, 0xB8455EFF, 0x14162AEE, 0x10122200, 0x1A1C33C8, 0x22253FFF, 0xFFFFFF12, 0xF1EDF5FF, 0xA5A3BDFF, 0x67668AFF, 0xC93F68FF, 0xEE6C8CFF, 0xFFFFFFFF); t.m[MG_METRIC_GLASS] = .6f; break;
    case 5: set(0x05060AFF, 0x232842FF, 0x070708F4, 0x05050600, 0x0F0F11B8, 0x18181BE0, 0xFFFFFF14, 0xF5F5F6FF, 0x9D9DA3FF, 0x5C5C63FF, 0xF4F4F5FF, 0xFFFFFFFF, 0x0B0B0CFF); t.m[MG_METRIC_SOLID] = 1; t.m[MG_METRIC_GLOW] = .4f; break;
    case 6: set(0x0B0712FF, 0x4A2A66FF, 0x130F18F0, 0x100C1500, 0x1B1522C8, 0x251D2EFF, 0xFFFFFF10, 0xF2ECF7FF, 0xA79CB3FF, 0x6B6078FF, 0xA970E8FF, 0xD3A6FFFF, 0xFFFFFFFF); t.m[MG_METRIC_GLASS] = .5f; break;
    case 7: set(0x07140FFF, 0x1D5C46FF, 0x0D1211F5, 0x0A0F0EF0, 0x121917FF, 0x1A2321FF, 0xFFFFFF10, 0xE9F2EEFF, 0x95A59EFF, 0x5B6A64FF, 0x1FA97CFF, 0x4ADEA8FF, 0xFFFFFFFF); break;
    case 8: set(0x1B1B1DFF, 0x3A3A3EFF, 0x1E1E20FF, 0x19191BFF, 0x262628FF, 0x303033FF, 0xFFFFFF0E, 0xE6E6E8FF, 0xA2A2A7FF, 0x6B6B71FF, 0x4C7EF3FF, 0x6F98F7FF, 0xFFFFFFFF);
        t.m[MG_METRIC_WINDOW_RADIUS] = 8; t.m[MG_METRIC_CARD_RADIUS] = 6; t.m[MG_METRIC_FIELD_RADIUS] = 4; t.m[MG_METRIC_FONT_SIZE] = 12.5f; t.m[MG_METRIC_ROW_HEIGHT] = 25; t.m[MG_METRIC_PADDING] = 10; t.m[MG_METRIC_GAP] = 8; t.m[MG_METRIC_GLOW] = 0; break;
    case 9: set(0xDDE3ECFF, 0xB4C3DDFF, 0xF7F8FAFA, 0xEFF1F5FF, 0xFFFFFFFF, 0xEEF0F4FF, 0x10182818, 0x1B2230FF, 0x5B6577FF, 0x8C95A5FF, 0x2F6FEBFF, 0x5B91F5FF, 0xFFFFFFFF); t.c[MG_COL_SHADOW] = hex(0x1A254040); t.m[MG_METRIC_GLOW] = .15f; break;
    case 10: set(0x070A1EFF, 0x4A35C9FF, 0x1B1D2866, 0x1B1D2866, 0xFFFFFF14, 0x9A9AAE3C, 0xFFFFFF24, 0xFFFFFFFF, 0xE4E6F2C8, 0xE4E6F28C, 0x0A84FFFF, 0x409CFFFF, 0xFFFFFFFF); liquid(); t.c[MG_COL_SUCCESS] = hex(0x30D158FF); t.c[MG_COL_DANGER] = hex(0xFF453AFF); t.c[MG_COL_WARNING] = hex(0xFF9F0AFF); break;
    case 11: set(0xE6EEFCFF, 0xF4B9D6FF, 0xFFFFFF8C, 0xFFFFFF8C, 0xFFFFFF66, 0x78788029, 0x10203018, 0x101014FF, 0x33343CC8, 0x33343C96, 0x007AFFFF, 0x3395FFFF, 0xFFFFFFFF); t.c[MG_COL_SHADOW] = hex(0x1A254038); liquid(); t.c[MG_COL_SUCCESS] = hex(0x34C759FF); t.c[MG_COL_DANGER] = hex(0xFF3B30FF); t.c[MG_COL_WARNING] = hex(0xFF9500FF); break;
    }
    return t;
}

} // namespace mg

using namespace mg;
static void settle() { if (g->frame == 0) g->th = g->thTo; }
static float metric_ok(int slot, float v) {
    if (!std::isfinite(v)) v = 0;
    if (slot == MG_METRIC_FONT_SIZE) return clampf(v, 6, 72);
    if (slot == MG_METRIC_MOTION_SPEED) return clampf(v, .05f, 20);
    if (slot == MG_METRIC_GLASS_LIGHT || (slot >= MG_METRIC_POPUP_RADIUS && slot <= MG_METRIC_KNOB_RADIUS)) return std::max(-1.f, v);
    return std::max(0.f, v);
}
extern "C" {
int mg_theme_count(void) { return theme_count() + (g ? (int)g->themes.size() : 0); }
const char* mg_theme_name(int i) { return i < 0 || i >= mg_theme_count() ? "" : i < theme_count() ? THEME_NAMES[i] : g->themes[(size_t)(i - theme_count())].first.c_str(); }
int mg_theme(const char* name) {
    if (!g || !name) return 0;
    for (int i = 0; i < mg_theme_count(); i++)
        if (!strcmp(name, mg_theme_name(i))) {
            g->thTo = i < theme_count() ? theme_make(i) : g->themes[(size_t)(i - theme_count())].second;
            g->themeIndex = i;
            settle();
            return 1;
        }
    return 0;
}
int mg_theme_add(const char* name) {
    if (!g || !name || !*name) return 0;
    for (int i = 0; i < theme_count(); i++) if (!strcmp(name, THEME_NAMES[i])) return 0; // the built-in ones stay as they are
    for (auto& t : g->themes) if (t.first == name) { t.second = g->thTo; return 1; }
    g->themes.push_back({name, g->thTo});
    return 1;
}
void mg_accent(mg_color_t a, mg_color_t b) {
    if (!g) return;
    g->thTo.c[MG_COL_ACCENT] = hex(a);
    g->thTo.c[MG_COL_ACCENT2] = hex(b);
    Col c = hex(a);
    bool bright = .299f * c.r + .587f * c.g + .114f * c.b > .68f;
    g->thTo.c[MG_COL_ON_ACCENT] = bright ? hex(0x14161AFF) : hex(0xFFFFFFFF);
    settle();
}
void mg_theme_color(int slot, mg_color_t c) {
    if (!g || slot < 0 || slot >= MG_COL_COUNT) return;
    g->thTo.c[slot] = hex(c);
    settle();
}
// What applies right now: a style that is set, or else the theme (not a step on the way to it).
static const Theme& in_use(int slot, bool metric) { for (auto& s : g->styles) if (s.slot == slot && s.metric == metric) return g->th; return g->thTo; }
mg_color_t mg_theme_color_get(int slot) { return g && slot >= 0 && slot < MG_COL_COUNT ? unhex(in_use(slot, false).c[slot]) : 0; }
void mg_theme_metric(int slot, float v) {
    if (!g || slot < 0 || slot >= MG_METRIC_COUNT) return;
    g->thTo.m[slot] = metric_ok(slot, v);
    settle();
}
float mg_theme_metric_get(int slot) { return g && slot >= 0 && slot < MG_METRIC_COUNT ? in_use(slot, true).m[slot] : 0; }

int mg_theme_save(const char* path) {
    if (!g) return 0;
    FILE* f = open_file(path, "wb");
    if (!f) return 0;
    fputs("megui-theme 1\n", f);
    for (int i = 0; i < MG_COL_COUNT; i++) fprintf(f, "color %s #%08X\n", COLOR_NAMES[i], (unsigned)unhex(g->thTo.c[i]));
    for (int i = 0; i < MG_METRIC_COUNT; i++) fprintf(f, "metric %s %g\n", METRIC_NAMES[i], (double)g->thTo.m[i]);
    bool ok = !ferror(f);
    return fclose(f) == 0 && ok;
}
int mg_theme_load(const char* path) {
    if (!g) return 0;
    FILE* f = open_file(path, "rb");
    if (!f) return 0;
    char line[256], kind[16], name[64], value[64];
    bool ok = fgets(line, sizeof line, f) && !strncmp(line, "megui-theme 1", 13);
    while (ok && fgets(line, sizeof line, f)) {
        if (sscanf(line, "%15s %63s %63s", kind, name, value) != 3) continue;
        if (!strcmp(kind, "color")) {
            const char* h = value + (*value == '#');
            size_t n = strlen(h);
            char* e;
            unsigned long c = strtoul(h, &e, 16);
            if (*e || (n != 6 && n != 8)) continue;
            for (int i = 0; i < MG_COL_COUNT; i++) if (!strcmp(name, COLOR_NAMES[i])) g->thTo.c[i] = hex(n == 6 ? (u32)(c << 8 | 255) : (u32)c);
        } else if (!strcmp(kind, "metric")) {
            char* e;
            float v = strtof(value, &e);
            if (e != value) for (int i = 0; i < MG_METRIC_COUNT; i++) if (!strcmp(name, METRIC_NAMES[i])) g->thTo.m[i] = metric_ok(i, v);
        }
    }
    fclose(f);
    settle();
    return ok;
}

void mg_style_color(int slot, mg_color_t c) {
    if (!g || slot < 0 || slot >= MG_COL_COUNT) return;
    g->styles.push_back({slot, false, g->th.c[slot], 0});
    g->th.c[slot] = hex(c);
}
void mg_style_metric(int slot, float v) {
    if (!g || slot < 0 || slot >= MG_METRIC_COUNT) return;
    g->styles.push_back({slot, true, {}, g->th.m[slot]});
    g->th.m[slot] = metric_ok(slot, v);
}
void mg_style_pop(int n) {
    if (!g) return;
    for (; n > 0 && !g->styles.empty(); n--) {
        const Style& s = g->styles.back();
        if (s.metric) g->th.m[s.slot] = s.m; else g->th.c[s.slot] = s.c;
        g->styles.pop_back();
    }
}
void mg_corners(float a, float b, float c, float d) {
    if (!g) return;
    g->corners.on = true;
    const float v[4] = {a, b, c, d};
    for (int i = 0; i < 4; i++) g->corners.v[i] = std::isfinite(v[i]) ? std::max(0.f, v[i]) : 0;
}
}
