#if defined(_MSC_VER) && !defined(_CRT_SECURE_NO_WARNINGS)
#define _CRT_SECURE_NO_WARNINGS // sscanf
#endif
#include "internal.h"
#include "form.h"
#include "themes.h"

namespace mg {

static const char* const THEME_NAMES[] = {"ocean", "violet", "rose", "frost", "crimson", "eclipse", "lunar", "emerald", "graphite", "light", "liquid", "liquid light",
    "nord", "dracula", "gruvbox", "solarized", "solarized light", "catppuccin", "tokyo", "midnight", "sunset", "forest", "coffee", "sakura", "mint", "paper", "lavender", "cyber", "terminal", "contrast", "contrast light", "liquid rose",
    "arctic", "aurora", "neon", "vapor", "ember", "cherry", "honey", "olive", "teal", "denim", "peach", "sky", "sand", "grape", "pine", "atom", "retro", "ink", "gold", "candy", "liquid mint", "liquid gold"};
const char* const COLOR_NAMES[] = {"background", "background2", "window", "sidebar", "card", "field", "border", "text", "text_dim", "text_faint", "accent", "accent2", "on_accent", "danger", "success", "warning", "shadow"};
const char* const METRIC_NAMES[] = {"window_radius", "card_radius", "field_radius", "font_size", "row_height", "padding", "gap", "glass", "glow", "solid", "smoothing", "border_width", "shadow", "popup_radius", "button_radius",
    "switch_radius", "check_radius", "knob_radius", "knob_size", "track_height", "scrollbar", "header_height", "icon_stroke", "motion_speed", "bounce", "liquid", "glass_blur", "glass_refraction", "glass_dispersion", "glass_highlight", "glass_depth", "glass_light"};
static_assert(sizeof COLOR_NAMES / sizeof *COLOR_NAMES == MG_COL_COUNT && sizeof METRIC_NAMES / sizeof *METRIC_NAMES == MG_METRIC_COUNT, "one name for each");
static const int OLD_THEMES = (int)(sizeof(THEME_NAMES) / sizeof(*THEME_NAMES)), NEW_THEMES = (int)(sizeof(MORE_THEMES) / sizeof(*MORE_THEMES));
int theme_count() { return OLD_THEMES + NEW_THEMES; }
const char* theme_name(int i) { return i < 0 || i >= theme_count() ? "" : i < OLD_THEMES ? THEME_NAMES[i] : MORE_THEMES[i - OLD_THEMES].name; }
static const char* theme_group(int i) { return i < 0 || i >= theme_count() ? "" : i < OLD_THEMES ? "Classic" : MORE_THEMES[i - OLD_THEMES].group; }

// A line of themes.h becomes a theme. Colors are moved until everything on them can be read.
static Theme theme_grown(const ThemeRow& q) {
    Theme t = theme_make(0);
    const Col white{1, 1, 1, 1}, black{0, 0, 0, 1};
    Col win = hex(q.window << 8 | 255), acc = hex(q.accent << 8 | 255), acc2 = hex(q.accent2 << 8 | 255);
    const bool light = readable(win, black) > readable(win, white);
    const Col far = light ? black : white, near = light ? white : black;
    auto solid = [](Col c) { c.a = 1; return c; };
    auto move = [&](Col c, Col to, float k) { return solid(mix(c, to, k)); };
    const Col card = light ? move(win, white, .65f) : move(win, white, .045f), field = light ? move(win, move(acc, black, .4f), .065f) : move(win, white, .10f);
    Col tx = move(far, win, light ? .13f : .07f), dim = move(far, win, .36f);
    auto least = [&](Col c) { return std::min({readable(c, win), readable(c, card), readable(c, field)}); };
    for (int k = 0; k < 40 && least(tx) < 8.5f; k++) tx = move(tx, far, .12f);
    for (int k = 0; k < 40 && least(dim) < 4.8f; k++) dim = move(dim, far, .1f);
    for (int k = 0; k < 40 && readable(acc, win) < 3; k++) acc = move(acc, far, .06f);
    const Col ink = move(black, win, light ? .08f : .5f), on = readable(white, acc) >= 3.2f || readable(white, acc) > readable(ink, acc) ? white : ink;
    for (int k = 0; k < 40 && readable(on, acc) < 3.2f; k++) acc = move(acc, on.r > .5f ? black : white, .04f);
    Col edge = far; edge.a = light ? .11f : .085f;
    const Col bg = light ? move(win, black, .07f) : move(win, black, .30f), bg2 = light ? move(win, acc2, .38f) : move(win, acc, .34f);
    const std::pair<int, Col> all[] = {{MG_COL_BACKGROUND, bg}, {MG_COL_BACKGROUND2, bg2}, {MG_COL_WINDOW, win}, {MG_COL_SIDEBAR, light ? move(win, black, .028f) : move(win, black, .18f)}, {MG_COL_CARD, card}, {MG_COL_FIELD, field}, {MG_COL_BORDER, edge},
        {MG_COL_TEXT, tx}, {MG_COL_TEXT_DIM, dim}, {MG_COL_TEXT_FAINT, move(dim, win, .38f)}, {MG_COL_ACCENT, acc}, {MG_COL_ACCENT2, acc2}, {MG_COL_ON_ACCENT, on}};
    for (auto& c : all) t.c[c.first] = c.second;
    if (light) { t.c[MG_COL_SHADOW] = hex(0x1A254040); t.c[MG_COL_DANGER] = hex(0xC6303AFF); t.c[MG_COL_SUCCESS] = hex(0x1E7D4AFF); t.c[MG_COL_WARNING] = hex(0x9A6400FF); }
    float* m = t.m;
    auto round = [&](float w, float c, float f) { m[MG_METRIC_WINDOW_RADIUS] = w; m[MG_METRIC_CARD_RADIUS] = c; m[MG_METRIC_FIELD_RADIUS] = f; };
    m[MG_METRIC_GLOW] = 0;
    switch (q.shape) {
    case 'r': round(20, 16, 11); m[MG_METRIC_SMOOTHING] = .6f; m[MG_METRIC_BUTTON_RADIUS] = 99; break;
    case 's': round(2, 0, 0); m[MG_METRIC_SOLID] = 1; m[MG_METRIC_SHADOW] = .5f; t.square = 1; break;
    case 'c': round(8, 6, 4); m[MG_METRIC_FONT_SIZE] = 12.5f; m[MG_METRIC_ROW_HEIGHT] = 25; m[MG_METRIC_PADDING] = 10; m[MG_METRIC_GAP] = 8; break;
    case 'o': round(6, 4, 4); m[MG_METRIC_SOLID] = 1; m[MG_METRIC_SHADOW] = 0; m[MG_METRIC_BORDER_WIDTH] = 1.5f; t.c[MG_COL_CARD] = win; edge.a = .55f; t.c[MG_COL_BORDER] = edge; break;
    case 'f': round(10, 8, 6); m[MG_METRIC_SHADOW] = .35f; m[MG_METRIC_SOLID] = 1; break;
    case 'n': round(6, 5, 4); m[MG_METRIC_GLOW] = .95f; edge = acc2; edge.a = .2f; t.c[MG_COL_BORDER] = edge; break;
    case 'g': {
        m[MG_METRIC_LIQUID] = m[MG_METRIC_GLASS] = 1; round(26, 22, 11); m[MG_METRIC_SMOOTHING] = .7f; m[MG_METRIC_POPUP_RADIUS] = 18; m[MG_METRIC_BUTTON_RADIUS] = 99; m[MG_METRIC_BOUNCE] = .5f; m[MG_METRIC_KNOB_SIZE] = 18; m[MG_METRIC_TRACK_HEIGHT] = 6; m[MG_METRIC_PADDING] = 16;
        t.c[MG_COL_BACKGROUND2] = light ? move(win, acc2, .6f) : move(win, acc, .55f);
        auto thin = [&](int slot, Col c, float a) { c.a = a; t.c[slot] = c; };
        thin(MG_COL_WINDOW, win, light ? .55f : .42f); thin(MG_COL_SIDEBAR, win, light ? .55f : .42f); thin(MG_COL_CARD, white, light ? .42f : .07f); thin(MG_COL_FIELD, light ? move(win, black, .45f) : white, light ? .16f : .11f); thin(MG_COL_BORDER, far, light ? .1f : .15f);
        t.c[MG_COL_TEXT] = light ? move(black, win, .06f) : white; t.c[MG_COL_TEXT_DIM] = move(far, win, light ? .24f : .18f);
        break;
    }
    default: break;
    }
    return t;
}


Theme theme_make(int i) {
    if (i >= OLD_THEMES && i < theme_count()) {
        static const std::vector<Theme> grown = [] { std::vector<Theme> v; for (auto& q : MORE_THEMES) v.push_back(theme_grown(q)); return v; }();
        return grown[(size_t)(i - OLD_THEMES)];
    }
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
    auto state = [&](u32 bad, u32 good, u32 warn) { t.c[MG_COL_DANGER] = hex(bad); t.c[MG_COL_SUCCESS] = hex(good); t.c[MG_COL_WARNING] = hex(warn); };
    auto day = [&] { t.c[MG_COL_SHADOW] = hex(0x1A254040); t.m[MG_METRIC_GLOW] = .15f; };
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
    case 12: set(0x242933FF, 0x4C6A85FF, 0x2E3440FF, 0x292E39FF, 0x353C4AFF, 0x3F4757FF, 0xECEFF412, 0xECEFF4FF, 0xB4BDCEFF, 0x7B8699FF, 0x5E81ACFF, 0x88C0D0FF, 0xFFFFFFFF); state(0xD5727DFF, 0xA3BE8CFF, 0xEBCB8BFF); t.m[MG_METRIC_GLOW] = .2f; break;
    case 13: set(0x1E1F29FF, 0x5B4B8AFF, 0x282A36FF, 0x232530FF, 0x303341FF, 0x3B3E50FF, 0xF8F8F212, 0xF8F8F2FF, 0xB6BBD0FF, 0x7C84A8FF, 0xBD93F9FF, 0xFF79C6FF, 0x1E1F29FF); state(0xFF5555FF, 0x50FA7BFF, 0xFFB86CFF); break;
    case 14: set(0x1D2021FF, 0x6B4A21FF, 0x282828FF, 0x232424FF, 0x32302FFF, 0x3E3A37FF, 0xEBDBB214, 0xEBDBB2FF, 0xBDAE93FF, 0x8A7F70FF, 0xD79921FF, 0xFABD2FFF, 0x1D2021FF); state(0xFB4934FF, 0xB8BB26FF, 0xFE8019FF); t.m[MG_METRIC_GLOW] = .2f; t.m[MG_METRIC_WINDOW_RADIUS] = 10; t.m[MG_METRIC_CARD_RADIUS] = 7; t.m[MG_METRIC_FIELD_RADIUS] = 5; break;
    case 15: set(0x00212BFF, 0x14607AFF, 0x002B36FF, 0x002630FF, 0x073642FF, 0x0F4350FF, 0x93A1A11A, 0xDCE4E2FF, 0x9DAFB2FF, 0x68808AFF, 0x268BD2FF, 0x2AA198FF, 0xFFFFFFFF); state(0xE4504CFF, 0x9BAF1BFF, 0xD0A215FF); t.m[MG_METRIC_GLOW] = .2f; break;
    case 16: set(0xE6DFC8FF, 0xBFD0C4FF, 0xFDF6E3FF, 0xF5EEDAFF, 0xFFFBEFFF, 0xEEE8D5FF, 0x073B4C1E, 0x17414DFF, 0x4F676EFF, 0x82918FFF, 0x2179B8FF, 0x2AA198FF, 0xFFFFFFFF); state(0xCB2F2CFF, 0x6B7D00FF, 0xA87900FF); day(); break;
    case 17: set(0x11111BFF, 0x6A4C93FF, 0x1E1E2EFF, 0x181825FF, 0x262637FF, 0x313244FF, 0xCDD6F412, 0xCDD6F4FF, 0xA6ADC8FF, 0x737994FF, 0xCBA6F7FF, 0xF5C2E7FF, 0x1E1E2EFF); state(0xF38BA8FF, 0xA6E3A1FF, 0xF9E2AFFF); t.m[MG_METRIC_GLOW] = .35f; break;
    case 18: set(0x13141DFF, 0x3A4A8CFF, 0x1A1B26FF, 0x16161EFF, 0x20222FFF, 0x2A2D3EFF, 0xC0CAF512, 0xD2DAFAFF, 0x9AA5CEFF, 0x646C92FF, 0x7AA2F7FF, 0xBB9AF7FF, 0x15161EFF); state(0xF7768EFF, 0x9ECE6AFF, 0xE0AF68FF); break;
    case 19: set(0x000000FF, 0x141A2CFF, 0x000000FF, 0x000000FF, 0x0C0D10FF, 0x17191EFF, 0xFFFFFF1C, 0xF2F4F8FF, 0xA0A6B2FF, 0x676D79FF, 0x4F8CFFFF, 0x86B1FFFF, 0xFFFFFFFF); t.m[MG_METRIC_GLOW] = .3f; break;
    case 20: set(0x2A1026FF, 0xE8743BFF, 0x1D111FF5, 0x180E1AF0, 0x281A2BFF, 0x352338FF, 0xFFE6D614, 0xFCEFE8FF, 0xC5AAB4FF, 0x8A6E7CFF, 0xF0653AFF, 0xFFA24DFF, 0xFFFFFFFF); break;
    case 21: set(0x0C140DFF, 0x4C6B2FFF, 0x121A13FA, 0x0E150FF5, 0x19231AFF, 0x233024FF, 0xE8F0DC12, 0xEDF2E4FF, 0xA7B49DFF, 0x6D7C66FF, 0x5C9A3CFF, 0x9CCB62FF, 0xFFFFFFFF); t.m[MG_METRIC_GLOW] = .35f; break;
    case 22: set(0x1C1410FF, 0x7A5334FF, 0x231A15FF, 0x1D1511FF, 0x2D221CFF, 0x3A2D25FF, 0xF5E6D314, 0xF5EADDFF, 0xBFA994FF, 0x85715FFF, 0xB87B47FF, 0xE0A96DFF, 0xFFFFFFFF); t.m[MG_METRIC_GLOW] = .25f; break;
    case 23: set(0xF9DDE6FF, 0xE9A9C0FF, 0xFFF7FAFA, 0xFDEDF3FF, 0xFFFFFFFF, 0xFAE6EDFF, 0x5A1A361A, 0x43202EFF, 0x7E5767FF, 0xAB8896FF, 0xD9487DFF, 0xF07FA6FF, 0xFFFFFFFF); day(); t.m[MG_METRIC_WINDOW_RADIUS] = 18; t.m[MG_METRIC_CARD_RADIUS] = 14; t.m[MG_METRIC_FIELD_RADIUS] = 10; break;
    case 24: set(0xD5EFE4FF, 0x8FCDB6FF, 0xF6FCF9FA, 0xE9F6F0FF, 0xFFFFFFFF, 0xE4F2ECFF, 0x0E3A2B1A, 0x16322AFF, 0x4C6B60FF, 0x7F9A90FF, 0x12875FFF, 0x3BB98BFF, 0xFFFFFFFF); day(); break;
    case 25: set(0xE8E1D5FF, 0xCDBFA8FF, 0xFAF7F1FF, 0xF2EDE3FF, 0xFFFFFCFF, 0xEFE9DDFF, 0x2A20101C, 0x2B2620FF, 0x655D51FF, 0x958B7CFF, 0xA8502FFF, 0xCB7C57FF, 0xFFFFFFFF); day(); t.m[MG_METRIC_WINDOW_RADIUS] = 8; t.m[MG_METRIC_CARD_RADIUS] = 5; t.m[MG_METRIC_FIELD_RADIUS] = 4; t.m[MG_METRIC_GLOW] = 0; break;
    case 26: set(0xE5E0F7FF, 0xB9A8ECFF, 0xFAF9FEFA, 0xF1EEFBFF, 0xFFFFFFFF, 0xEDE9F9FF, 0x2C1B5A1A, 0x2A2344FF, 0x625A80FF, 0x928BABFF, 0x7450D8FF, 0x9E82EEFF, 0xFFFFFFFF); day(); break;
    case 27: set(0x05060FFF, 0xB0127BFF, 0x090B18F2, 0x070814F0, 0x0F1226FF, 0x171B36FF, 0x00F0FF26, 0xEAFBFFFF, 0x93B4CCFF, 0x5A7390FF, 0xFF2A9DFF, 0x00E5FFFF, 0xFFFFFFFF); state(0xFF4060FF, 0x2BFFA0FF, 0xFFE14AFF);
        t.m[MG_METRIC_GLOW] = 1; t.m[MG_METRIC_WINDOW_RADIUS] = 4; t.m[MG_METRIC_CARD_RADIUS] = 3; t.m[MG_METRIC_FIELD_RADIUS] = 2; t.square = 1; break;
    case 28: set(0x030604FF, 0x0F3A1CFF, 0x060B07FF, 0x040805FF, 0x0A120CFF, 0x111D14FF, 0x3DFF7A2E, 0xB8FFCBFF, 0x6FCB88FF, 0x43875AFF, 0x2EDB63FF, 0x7CFFA0FF, 0x031006FF); state(0xFF6B5EFF, 0x3DFF7AFF, 0xF5D94AFF);
        for (int k : {MG_METRIC_WINDOW_RADIUS, MG_METRIC_CARD_RADIUS, MG_METRIC_FIELD_RADIUS}) t.m[k] = 0;
        t.m[MG_METRIC_SOLID] = 1; t.square = 1; break;
    case 29: set(0x000000FF, 0x000000FF, 0x000000FF, 0x000000FF, 0x000000FF, 0x141414FF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xD0D0D0FF, 0xFFE100FF, 0xFFF27AFF, 0x000000FF); state(0xFF7B7BFF, 0x5CFF8FFF, 0xFFC23DFF); t.m[MG_METRIC_GLOW] = 0; t.m[MG_METRIC_SOLID] = 1; t.m[MG_METRIC_BORDER_WIDTH] = 1.5f; break;
    case 30: set(0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xF1F1F1FF, 0x000000FF, 0x000000FF, 0x000000FF, 0x3A3A3AFF, 0x0036C2FF, 0x0036C2FF, 0xFFFFFFFF); state(0xB00012FF, 0x006B2DFF, 0x8A4B00FF); day(); t.m[MG_METRIC_GLOW] = 0; t.m[MG_METRIC_SOLID] = 1; t.m[MG_METRIC_BORDER_WIDTH] = 1.5f; break;
    case 31: set(0x2A0A24FF, 0xFF7A8AFF, 0x3A1A2E66, 0x3A1A2E66, 0xFFFFFF16, 0xFFD9E43C, 0xFFFFFF26, 0xFFFFFFFF, 0xFBE6EDD0, 0xFBE6ED94, 0xFF4F81FF, 0xFF8FAFFF, 0xFFFFFFFF); liquid(); state(0xFF5A4FFF, 0x3FD98AFF, 0xFFB340FF); break;
    case 32: set(0xDCEBF3FF, 0x9CC6DCFF, 0xF8FCFEFA, 0xEAF4F9FF, 0xFFFFFFFF, 0xE4F0F6FF, 0x0F3A521A, 0x12303FFF, 0x4A6878FF, 0x7D98A6FF, 0x0F7FA8FF, 0x35A9D1FF, 0xFFFFFFFF); day(); t.m[MG_METRIC_CARD_RADIUS] = 14; break;
    case 33: set(0x061018FF, 0x1F8A70FF, 0x0B1720F5, 0x08121AF0, 0x10202BFF, 0x172C39FF, 0xCFFFF014, 0xE8F8F4FF, 0x9AB8B8FF, 0x5F7D80FF, 0x22B58AFF, 0x7BE0FFFF, 0x04140FFF); t.m[MG_METRIC_GLOW] = .7f; break;
    case 34: set(0x07060DFF, 0x3D0F8FFF, 0x0C0A16F5, 0x090711F0, 0x13101FFF, 0x1C182DFF, 0xB9FF3D22, 0xF4FBE8FF, 0xAEB6A0FF, 0x6F7566FF, 0xB6FF2EFF, 0x4DFFC3FF, 0x101502FF); state(0xFF4D6DFF, 0x4DFFC3FF, 0xFFD84DFF); t.m[MG_METRIC_GLOW] = 1; t.square = 1; break;
    case 35: set(0x1C1038FF, 0xF266B3FF, 0x21143FF0, 0x1A1034F0, 0x2B1B50FF, 0x382465FF, 0xFFD6F81C, 0xFFF0FBFF, 0xC9AEDDFF, 0x8E76A8FF, 0xFF71CEFF, 0x01CDFEFF, 0x2A0B2CFF); state(0xFF5C7AFF, 0x05FFA1FF, 0xFFFB96FF); t.m[MG_METRIC_GLOW] = .9f; break;
    case 36: set(0x140A08FF, 0xA8330FFF, 0x1A100DF7, 0x140B09F2, 0x241713FF, 0x32201AFF, 0xFFDCC814, 0xFBEDE6FF, 0xC2A497FF, 0x87695DFF, 0xE8501EFF, 0xFFA048FF, 0xFFFFFFFF); state(0xFF5A5AFF, 0x7CC66AFF, 0xFFC04DFF); t.m[MG_METRIC_GLOW] = .7f; break;
    case 37: set(0x17070CFF, 0x8E1735FF, 0x1C0C12F7, 0x16080DF2, 0x27131AFF, 0x351C25FF, 0xFFD9E214, 0xFCEBEFFF, 0xC4A0AAFF, 0x88646FFF, 0xD42B52FF, 0xFF7D9BFF, 0xFFFFFFFF); break;
    case 38: set(0xF4E3B8FF, 0xE8B54AFF, 0xFFFBF0FA, 0xFBF2DAFF, 0xFFFFFFFF, 0xF6EBCDFF, 0x4A33001C, 0x3A2A08FF, 0x6E5A2CFF, 0x9A8557FF, 0xA86400FF, 0xE09A1FFF, 0xFFFFFFFF); day(); state(0xC6362FFF, 0x4B7A1AFF, 0xA86400FF); break;
    case 39: set(0x14150CFF, 0x5F6327FF, 0x1B1C12FA, 0x15160DF5, 0x25271AFF, 0x323524FF, 0xF2F2D814, 0xF1F1E2FF, 0xB3B498FF, 0x7A7B61FF, 0x8F9A2FFF, 0xD0DB6AFF, 0x14150AFF); t.m[MG_METRIC_GLOW] = .3f; break;
    case 40: set(0x05161AFF, 0x0F6B75FF, 0x0A1C20F7, 0x071619F2, 0x10272CFF, 0x18353BFF, 0xD5FBFF14, 0xE6F6F7FF, 0x95B5B8FF, 0x5C7C80FF, 0x12A5A8FF, 0x5CE0D8FF, 0xFFFFFFFF); t.c[MG_COL_ACCENT] = hex(0x0E8C92FF); break;
    case 41: set(0x101A2EFF, 0x4E6E9EFF, 0x15203AFA, 0x111A30F5, 0x1C2947FF, 0x263657FF, 0xE4EDFF16, 0xEAF0FAFF, 0xA6B4CFFF, 0x6C7B99FF, 0x4B78C2FF, 0xE0A458FF, 0xFFFFFFFF); t.m[MG_METRIC_GLOW] = .25f; t.m[MG_METRIC_WINDOW_RADIUS] = 9; t.m[MG_METRIC_CARD_RADIUS] = 7; break;
    case 42: set(0xFFE3D3FF, 0xFFB59CFF, 0xFFF9F5FA, 0xFFF0E8FF, 0xFFFFFFFF, 0xFCE9DFFF, 0x5A24101A, 0x46251AFF, 0x7E584AFF, 0xAB8879FF, 0xCB4B2AFF, 0xFF8E6BFF, 0xFFFFFFFF); day(); t.m[MG_METRIC_WINDOW_RADIUS] = 20; t.m[MG_METRIC_CARD_RADIUS] = 15; t.m[MG_METRIC_FIELD_RADIUS] = 11; break;
    case 43: set(0xCFE6FBFF, 0x8FC0F2FF, 0xF7FBFFFA, 0xE9F3FDFF, 0xFFFFFFFF, 0xE3EFFBFF, 0x0E2F551A, 0x142A44FF, 0x4B647FFF, 0x7E95AEFF, 0x1A6FD0FF, 0x54A2F0FF, 0xFFFFFFFF); day(); t.m[MG_METRIC_WINDOW_RADIUS] = 18; break;
    case 44: set(0xE9DCC3FF, 0xD0B07EFF, 0xFCF8F0FF, 0xF4ECDDFF, 0xFFFDF8FF, 0xF1E7D5FF, 0x3A2A101C, 0x33291AFF, 0x6A5B43FF, 0x978769FF, 0x8A5F1BFF, 0xC08C3AFF, 0xFFFFFFFF); day(); state(0xB93A2AFF, 0x5B7A2CFF, 0x9A6A00FF); break;
    case 45: set(0x12081CFF, 0x5E2390FF, 0x180E25F7, 0x120A1DF2, 0x221533FF, 0x2F1E45FF, 0xF0DCFF14, 0xF4EBFBFF, 0xB6A2C9FF, 0x7B6790FF, 0x8E3FD1FF, 0xD48CFFFF, 0xFFFFFFFF); break;
    case 46: set(0x191724FF, 0x524F67FF, 0x1F1D2EFF, 0x191724FF, 0x26233AFF, 0x312E49FF, 0xE0DEF416, 0xE9E7F8FF, 0xAAA6C5FF, 0x74708FFF, 0xC4A7E7FF, 0xEBBCBAFF, 0x191724FF); state(0xEB6F92FF, 0x9CCFD8FF, 0xF6C177FF); t.m[MG_METRIC_GLOW] = .3f; break;
    case 47: set(0x1B1E24FF, 0x3D5A80FF, 0x23272EFF, 0x1E2127FF, 0x2C313AFF, 0x393F4AFF, 0xD7DAE014, 0xDFE3EAFF, 0xA4ABB8FF, 0x707887FF, 0x4078C0FF, 0x61AFEFFF, 0xFFFFFFFF); state(0xE06C75FF, 0x98C379FF, 0xE5C07BFF); t.m[MG_METRIC_GLOW] = .2f; break;
    case 48: set(0x008080FF, 0x005F5FFF, 0xD4D0C8FF, 0xC8C4BCFF, 0xE0DDD6FF, 0xFFFFFFFF, 0x40404080, 0x000000FF, 0x3C3C3CFF, 0x5E5E5EFF, 0x00007AFF, 0x1550B0FF, 0xFFFFFFFF); day(); state(0xA00000FF, 0x006400FF, 0x7A5200FF); t.m[MG_METRIC_GLOW] = 0;
        for (int k : {MG_METRIC_WINDOW_RADIUS, MG_METRIC_CARD_RADIUS, MG_METRIC_FIELD_RADIUS}) t.m[k] = 0;
        t.m[MG_METRIC_SOLID] = 1; t.square = 1; break;
    case 49: set(0xEDEDEBFF, 0xCFCFCBFF, 0xFCFCFAFF, 0xF3F3F0FF, 0xFFFFFFFF, 0xEDEDE9FF, 0x11111122, 0x161616FF, 0x565654FF, 0x878783FF, 0x1C1C1CFF, 0x4A4A48FF, 0xFFFFFFFF); day(); t.m[MG_METRIC_GLOW] = 0; t.m[MG_METRIC_WINDOW_RADIUS] = 6; t.m[MG_METRIC_CARD_RADIUS] = 4; t.m[MG_METRIC_FIELD_RADIUS] = 3; break;
    case 50: set(0x0C0A07FF, 0x5E4818FF, 0x12100CFF, 0x0D0B08FF, 0x1B1813FF, 0x28231BFF, 0xF3DFA61C, 0xF7F0DFFF, 0xB9AD92FF, 0x7E745CFF, 0xC9A03FFF, 0xF0D07AFF, 0x171104FF); t.m[MG_METRIC_GLOW] = .45f; t.m[MG_METRIC_WINDOW_RADIUS] = 8; t.m[MG_METRIC_CARD_RADIUS] = 6; break;
    case 51: set(0xFFD9F0FF, 0xA7D8FFFF, 0xFFF9FDFA, 0xFDEEF8FF, 0xFFFFFFFF, 0xF9E6F4FF, 0x4A10401A, 0x42173AFF, 0x7C4F73FF, 0xAA82A2FF, 0xC22C9AFF, 0x3FA9F5FF, 0xFFFFFFFF); day(); t.m[MG_METRIC_WINDOW_RADIUS] = 24; t.m[MG_METRIC_CARD_RADIUS] = 18; t.m[MG_METRIC_FIELD_RADIUS] = 14; t.m[MG_METRIC_BOUNCE] = .6f; break;
    case 52: set(0x06231CFF, 0x4FE0B0FF, 0x0F332A66, 0x0F332A66, 0xFFFFFF16, 0xC8FFEC3A, 0xFFFFFF26, 0xFFFFFFFF, 0xE6FBF4D0, 0xE6FBF494, 0x12A87CFF, 0x6FF0C8FF, 0xFFFFFFFF); liquid(); state(0xFF5F57FF, 0x4FE08AFF, 0xFFC24DFF); break;
    case 53: set(0x201505FF, 0xE8B44CFF, 0x33260F66, 0x33260F66, 0xFFFFFF16, 0xFFEFC83A, 0xFFFFFF26, 0xFFFFFFFF, 0xFBF3E2D0, 0xFBF3E294, 0xC98A1BFF, 0xFFD27AFF, 0xFFFFFFFF); liquid(); state(0xFF6A5AFF, 0x6FD98AFF, 0xFFD24DFF); break;
    }
    return t;
}

static float metric_ok(int slot, float v) {
    if (!std::isfinite(v)) v = 0;
    if (slot == MG_METRIC_FONT_SIZE) return clampf(v, 6, 72);
    if (slot == MG_METRIC_MOTION_SPEED) return clampf(v, .05f, 20);
    if (slot == MG_METRIC_GLASS_LIGHT || (slot >= MG_METRIC_POPUP_RADIUS && slot <= MG_METRIC_KNOB_RADIUS)) return clampf(v, -1, 1000);
    return clampf(v, 0, 1000);
}
std::string theme_text(const Theme& t) {
    std::string o = "megui-theme 1\n";
    char b[96];
    for (int i = 0; i < MG_COL_COUNT; i++) { snprintf(b, sizeof b, "color %s #%08X\n", COLOR_NAMES[i], (unsigned)unhex(t.c[i])); o += b; }
    for (int i = 0; i < MG_METRIC_COUNT; i++) { snprintf(b, sizeof b, "metric %s %g\n", METRIC_NAMES[i], (double)t.m[i]); o += b; }
    return o;
}
bool theme_read(Theme& t, const std::string& s) {
    if (s.compare(0, 13, "megui-theme 1") != 0) return false;
    for (auto& line : form_lines(s)) {
        char kind[16], name[64], value[64], *e;
        if (line.size() > 250 || sscanf(line.c_str(), "%15s %63s %63s", kind, name, value) != 3) continue;
        if (!strcmp(kind, "color")) {
            const char* h = value + (*value == '#');
            const size_t n = strlen(h);
            const unsigned long c = strtoul(h, &e, 16);
            if (*e || (n != 6 && n != 8)) continue;
            for (int i = 0; i < MG_COL_COUNT; i++) if (!strcmp(name, COLOR_NAMES[i])) t.c[i] = hex(n == 6 ? (u32)(c << 8 | 255) : (u32)c);
        } else if (!strcmp(kind, "metric")) {
            const float v = strtof(value, &e);
            if (e != value && std::isfinite(v)) for (int i = 0; i < MG_METRIC_COUNT; i++) if (!strcmp(name, METRIC_NAMES[i])) t.m[i] = metric_ok(i, v);
        }
    }
    return true;
}
float readable(const Col& a, const Col& b) {
    auto lin = [](float v) { return v <= .04045f ? v / 12.92f : powf((v + .055f) / 1.055f, 2.4f); };
    auto lum = [&](const Col& c) { return .2126f * lin(c.r) + .7152f * lin(c.g) + .0722f * lin(c.b); };
    const float x = lum(a) + .05f, y = lum(b) + .05f;
    return x > y ? x / y : y / x;
}
Theme theme_at(int i) { return i < theme_count() ? theme_make(i) : g->themes[(size_t)(i - theme_count())].second; }
void on_accent(Theme& t) {
    const Col c = t.c[MG_COL_ACCENT];
    t.c[MG_COL_ON_ACCENT] = .299f * c.r + .587f * c.g + .114f * c.b > .68f ? hex(0x14161AFF) : hex(0xFFFFFFFF);
}

} // namespace mg

using namespace mg;
// The theme of the program. What the person at the screen chose in mg_look lies on top of it and stays.
static Theme& own() { return g->look.any() ? g->look.base : g->thTo; }
static void settle() {
    g->follow &= ~FOLLOW_THEME;
    if (g->look.any()) g->thTo = look_over(g->look.base);
    if (g->frame == 0) g->th = g->thTo;
}
extern "C" {
int mg_theme_count(void) { return theme_count() + (g ? (int)g->themes.size() : 0); }
const char* mg_theme_name(int i) { return i < 0 || i >= mg_theme_count() ? "" : i < theme_count() ? theme_name(i) : g->themes[(size_t)(i - theme_count())].first.c_str(); }
const char* mg_theme_group(const char* name) { if (name) for (int i = 0; i < mg_theme_count(); i++) if (!strcmp(name, mg_theme_name(i))) return i < theme_count() ? theme_group(i) : "Yours"; return ""; }
int mg_theme(const char* name) {
    if (!g || !name) return 0;
    for (int i = 0; i < mg_theme_count(); i++)
        if (!strcmp(name, mg_theme_name(i))) {
            own() = theme_at(i);
            g->themeIndex = i;
            settle();
            return 1;
        }
    return 0;
}
int mg_theme_add(const char* name) {
    if (!g || !name || !*name) return 0;
    for (int i = 0; i < theme_count(); i++) if (!strcmp(name, theme_name(i))) return 0; // the built-in ones stay as they are
    for (auto& t : g->themes) if (t.first == name) { t.second = g->thTo; return 1; }
    g->themes.push_back({name, g->thTo});
    return 1;
}
void mg_accent(mg_color_t a, mg_color_t b) {
    if (!g) return;
    Theme& t = own();
    t.c[MG_COL_ACCENT] = hex(a);
    t.c[MG_COL_ACCENT2] = hex(b);
    on_accent(t);
    settle();
}
void mg_theme_color(int slot, mg_color_t c) {
    if (!g || slot < 0 || slot >= MG_COL_COUNT) return;
    own().c[slot] = hex(c);
    settle();
}
// What applies right now: a style that is set, or else the theme (not a step on the way to it).
static const Theme& in_use(int slot, bool metric) { for (auto& s : g->styles) if (s.slot == slot && s.metric == metric) return g->th; return g->thTo; }
mg_color_t mg_theme_color_get(int slot) { return g && slot >= 0 && slot < MG_COL_COUNT ? unhex(in_use(slot, false).c[slot]) : 0; }
void mg_theme_metric(int slot, float v) {
    if (!g || slot < 0 || slot >= MG_METRIC_COUNT) return;
    own().m[slot] = metric_ok(slot, v);
    settle();
}
float mg_theme_metric_get(int slot) { return g && slot >= 0 && slot < MG_METRIC_COUNT ? in_use(slot, true).m[slot] : 0; }

int mg_theme_save(const char* path) {
    if (!g || !form_write(path, theme_text(g->thTo))) return 0;
    keep_file(path);
    return 1;
}
int mg_theme_load(const char* path) {
    std::string s;
    if (!g || !form_read(path, s)) return 0;
    Theme t = g->thTo;
    if (!theme_read(t, s)) return 0;
    own() = t;
    settle();
    return 1;
}
const char* mg_theme_text(void) { static std::string s; s = g ? theme_text(g->thTo) : ""; return s.c_str(); }
int mg_theme_parse(const char* name, const char* text) {
    if (!g || !name || !*name || !text) return 0;
    for (int i = 0; i < theme_count(); i++) if (!strcmp(name, theme_name(i))) return 0;
    Theme t = theme_make(0);
    if (!theme_read(t, text)) { g_error = "This is not a MeGUI theme"; return 0; }
    for (auto& q : g->themes) if (q.first == name) { q.second = t; return 1; }
    g->themes.push_back({name, t});
    return 1;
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
