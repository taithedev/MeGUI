// Text, icons, primitives and decorative effects. Everything ends up as an Inst.
#include "internal.h"
#include "backgrounds.h"

#if defined(_MSC_VER)
#pragma warning(push, 0)
#endif
#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#endif
#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#include "../third_party/stb/stb_truetype.h"
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif
#if defined(_MSC_VER)
#pragma warning(pop)
#endif

namespace mg {

extern const unsigned long long FONT_MEDIUM[];
extern const unsigned FONT_MEDIUM_SIZE;
extern const unsigned long long FONT_SEMIBOLD[];
extern const unsigned FONT_SEMIBOLD_SIZE;

// ---- fonts -------------------------------------------------------------------

struct Font {
    std::vector<u8> own;
    const u8* data = nullptr;
    stbtt_fontinfo info{};
};
struct CharInfo { int font; int glyph; float adv; };

struct FontSys {
    std::unique_ptr<Font> face[3]; // regular, bold, code
    std::vector<std::unique_ptr<Font>> fallback;
    std::unordered_map<u32, CharInfo> chars[3];
    CharInfo ascii[3][128];
    std::unordered_map<u64, Glyph> glyphs;
};
static FontSys* fs = nullptr;

static bool face_init(Font& f) {
    int off = stbtt_GetFontOffsetForIndex(f.data, 0);
    return off >= 0 && stbtt_InitFont(&f.info, f.data, off) != 0;
}
static std::unique_ptr<Font> face_file(const char* path) {
    FILE* fp = open_file(path, "rb");
    if (!fp) return nullptr;
    auto f = std::make_unique<Font>();
    fseek(fp, 0, SEEK_END);
    long n = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    bool ok = n > 12;
    if (ok) {
        f->own.resize((size_t)n);
        ok = fread(f->own.data(), 1, (size_t)n, fp) == (size_t)n;
    }
    fclose(fp);
    if (!ok) return nullptr;
    f->data = f->own.data();
    return face_init(*f) ? std::move(f) : nullptr;
}
static Font* font_at(int i) { return i < 3 ? fs->face[i].get() : fs->fallback[(size_t)i - 3].get(); }

static CharInfo resolve(int bold, u32 cp) {
    if (bold == 2 && !fs->face[2]) bold = 0;
    int idx = bold, gl = stbtt_FindGlyphIndex(&fs->face[bold]->info, (int)cp);
    for (size_t i = 0; !gl && i < fs->fallback.size(); i++) {
        gl = stbtt_FindGlyphIndex(&fs->fallback[i]->info, (int)cp);
        if (gl) idx = (int)i + 3;
    }
    int adv, lsb;
    auto& f = font_at(idx)->info;
    stbtt_GetGlyphHMetrics(&f, gl, &adv, &lsb);
    return {idx, gl, adv * stbtt_ScaleForMappingEmToPixels(&f, 1.f)};
}
static void fonts_reset() {
    fs->glyphs.clear();
    for (int b = 0; b < 3; b++) {
        fs->chars[b].clear();
        for (u32 c = 0; c < 128; c++) fs->ascii[b][c] = resolve(b, c < 32 ? ' ' : c);
    }
}
static const CharInfo& char_info(int bold, u32 cp) {
    if (cp < 128) return fs->ascii[bold][cp];
    auto& m = fs->chars[bold];
    auto it = m.find(cp);
    if (it == m.end()) it = m.emplace(cp, resolve(bold, cp)).first;
    return it->second;
}
bool fonts_init() {
    fs = new FontSys;
    const u8* d[2] = {(const u8*)FONT_MEDIUM, (const u8*)FONT_SEMIBOLD};
    for (int i = 0; i < 2; i++) {
        fs->face[i] = std::make_unique<Font>();
        fs->face[i]->data = d[i];
        if (!face_init(*fs->face[i])) return false;
    }
    // Code editors want a monospaced face. Use the one the system ships with.
    for (const char* p : {"C:/Windows/Fonts/CascadiaMono.ttf", "C:/Windows/Fonts/consola.ttf", "/System/Library/Fonts/Menlo.ttc",
                          "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf", "/usr/share/fonts/TTF/DejaVuSansMono.ttf"})
        if ((fs->face[2] = face_file(p))) break;
    fonts_reset();
    g->atlas.px.assign((size_t)Atlas::SIZE * Atlas::SIZE, 0);
    return true;
}
void fonts_shutdown() { delete fs; fs = nullptr; }

static void atlas_clear() {
    Atlas& a = g->atlas;
    std::fill(a.px.begin(), a.px.end(), (u8)0);
    a.penX = a.penY = 1; a.rowH = 0; a.dirty0 = 0; a.dirty1 = Atlas::SIZE; a.full = false;
    fs->glyphs.clear();
}
void atlas_frame() { if (g->atlas.full) atlas_clear(); }

bool font_replace(const char* regular, const char* bold) {
    auto r = face_file(regular);
    if (!r) return false;
    auto b = face_file(bold && *bold ? bold : regular);
    if (!b) return false;
    fs->face[0] = std::move(r);
    fs->face[1] = std::move(b);
    fonts_reset();
    g->atlas.full = true;
    return true;
}
bool font_code(const char* path) {
    auto f = face_file(path);
    if (!f) return false;
    fs->face[2] = std::move(f);
    fonts_reset();
    g->atlas.full = true;
    return true;
}
bool font_add_fallback(const char* path) {
    auto f = face_file(path);
    if (!f) return false;
    fs->fallback.push_back(std::move(f));
    fonts_reset();
    g->atlas.full = true;
    return true;
}

static bool atlas_alloc(int w, int h, int& x, int& y) {
    Atlas& a = g->atlas;
    if (a.penX + w + 1 > Atlas::SIZE) { a.penX = 1; a.penY += a.rowH + 1; a.rowH = 0; }
    if (w + 2 > Atlas::SIZE || a.penY + h + 1 > Atlas::SIZE) { a.full = true; return false; }
    x = a.penX; y = a.penY;
    a.penX += w + 1;
    a.rowH = std::max(a.rowH, h);
    a.dirty0 = std::min(a.dirty0, y);
    a.dirty1 = std::max(a.dirty1, y + h);
    return true;
}

static const Glyph* glyph(const CharInfo& ci, float px, int sub) {
    u32 qs = (u32)(px * 4.f + .5f);
    u64 key = ((u64)ci.font << 56) | ((u64)(ci.glyph & 0xFFFFFF) << 32) | ((u64)qs << 4) | (u64)sub;
    auto it = fs->glyphs.find(key);
    if (it != fs->glyphs.end()) return &it->second;
    auto& f = font_at(ci.font)->info;
    float s = stbtt_ScaleForMappingEmToPixels(&f, qs / 4.f), shift = sub / 4.f;
    int x0, y0, x1, y1;
    stbtt_GetGlyphBitmapBoxSubpixel(&f, ci.glyph, s, s, shift, 0, &x0, &y0, &x1, &y1);
    Glyph gl;
    int w = x1 - x0, h = y1 - y0;
    if (w > 0 && h > 0) {
        int ax, ay;
        if (!atlas_alloc(w, h, ax, ay)) return nullptr;
        stbtt_MakeGlyphBitmapSubpixel(&f, &g->atlas.px[(size_t)ay * Atlas::SIZE + ax], w, h, Atlas::SIZE, s, s, shift, 0, ci.glyph);
        gl = {(float)x0, (float)y0, (float)w, (float)h, (float)ax, (float)ay};
    }
    return &fs->glyphs.emplace(key, gl).first->second;
}

// Decodes one code point. Malformed bytes become U+FFFD and advance by one.
int utf8(const char*& p, const char* e) {
    u8 c = (u8)*p++;
    if (c < 0x80) return c;
    int n = c >= 0xF0 && c < 0xF5 ? 3 : c >= 0xE0 && c < 0xF0 ? 2 : c >= 0xC2 && c < 0xE0 ? 1 : 0;
    if (!n) return 0xFFFD;
    int cp = c & (0x3F >> n);
    const char* q = p;
    for (int i = 0; i < n; i++) {
        if ((e && q >= e) || ((u8)*q & 0xC0) != 0x80) return 0xFFFD;
        cp = (cp << 6) | ((u8)*q++ & 0x3F);
    }
    p = q;
    return cp;
}

float text_w(const char* s, const char* e, float size, int bold) {
    if (!s || !(size > 0)) return 0;
    size = std::min(size, 400.f);
    if (!e) e = s + strlen(s);
    float w = 0;
    while (s < e) {
        int cp = utf8(s, e);
        if (cp != '\n' && cp != '\r') w += cp == '\t' ? char_info(bold, ' ').adv * 4 : char_info(bold, (u32)cp).adv;
    }
    return w * size;
}

float text(float x, float cy, float size, int bold, Col c, const char* s, const char* e) {
    if (!s || !(size > 0) || !std::isfinite(x + cy)) return 0;
    size = std::min(size, 400.f);
    if (!e) e = s + strlen(s);
    float sc = g->scale, px = size * sc, pen = x * sc, start = pen;
    float base = floorf(cy * sc + px * .364f + .5f); // centers Inter's cap height
    const Rect& cl = g->clips.back();
    bool vis = c.a * g->alpha > .003f && cy + size > cl.y && cy - size < cl.b();
    float left = cl.x * sc, right = cl.r() * sc;
    while (s < e) {
        int cp = utf8(s, e);
        if (cp == '\t') { pen += char_info(bold, ' ').adv * 4 * px; continue; }
        if (cp < 32) continue;
        const CharInfo& ci = char_info(bold, (u32)cp);
        if (vis && cp != ' ' && pen < right && pen + px * 2 > left) {
            float ip = floorf(pen);
            int sub = std::min(3, (int)((pen - ip) * 4.f));
            if (const Glyph* gl = glyph(ci, px, sub))
                if (gl->w > 0) {
                    if (Inst* i = push(K_GLYPH, {ip / sc - size, cy - size, size * 3, size * 2}, c)) {
                        i->rect[0] = ip + gl->ox; i->rect[1] = base + gl->oy; i->rect[2] = gl->w; i->rect[3] = gl->h;
                        i->uv[0] = gl->u; i->uv[1] = gl->v; i->uv[2] = gl->u + gl->w; i->uv[3] = gl->v + gl->h;
                    }
                }
        }
        pen += ci.adv * px;
    }
    return (pen - start) / sc;
}

float text_fit(float x, float cy, float maxw, float size, int bold, Col c, const char* s, const char* e) {
    if (!s) return 0;
    if (!e) e = s + strlen(s);
    if (text_w(s, e, size, bold) <= maxw + .5f) return text(x, cy, size, bold, c, s, e);
    float dots = text_w("...", nullptr, size, bold), w = 0;
    if (maxw < dots) return 0;
    const char* p = s;
    while (p < e) {
        const char* q = p;
        int cp = utf8(q, e);
        float a = char_info(bold, (u32)cp).adv * size;
        if (w + a + dots > maxw) break;
        w += a;
        p = q;
    }
    text(x, cy, size, bold, c, s, p);
    text(x + w, cy, size, bold, c, "...");
    return w + dots;
}
void text_center(const Rect& r, float size, int bold, Col c, const char* s, const char* e) {
    float w = std::min(text_w(s, e, size, bold), r.w);
    text_fit(r.cx() - w * .5f, r.cy(), r.w, size, bold, c, s, e);
}

std::vector<std::pair<const char*, const char*>> wrap(const char* s, float width, float size, int bold) {
    std::vector<std::pair<const char*, const char*>> out;
    if (!s) return out;
    const char *e = s + strlen(s), *ln = s, *brk = nullptr, *p = s;
    float w = 0;
    while (p < e) {
        const char* q = p;
        int cp = utf8(q, e);
        if (cp == '\n') { out.push_back({ln, p}); ln = p = q; brk = nullptr; w = 0; continue; }
        float a = cp == '\t' ? char_info(bold, ' ').adv * 4 * size : char_info(bold, (u32)cp).adv * size;
        if (w + a > width && p > ln && cp != ' ') {
            const char* cut = brk ? brk : p;
            out.push_back({ln, cut});
            ln = cut;
            while (ln < e && *ln == ' ') ln++;
            p = ln; brk = nullptr; w = 0;
            continue;
        }
        if (cp == ' ') brk = p;
        w += a;
        p = q;
    }
    if (ln < e || out.empty()) out.push_back({ln, e});
    return out;
}

// ---- icons: SVG path data stroked into the atlas ---------------------------------

struct IconDef { std::string name, path; std::vector<std::vector<float>> polys; bool parsed = false; int rev = 0; };

struct IconSys {
    std::vector<IconDef> defs;
    std::unordered_map<std::string, int> byName;
    int rev = 0;
};
static IconSys& icons() {
    static IconSys s = [] {
        IconSys r;
        static const char* const builtin[][2] = {
            {"home", "M3 11L12 3L21 11M5 9.5V20H10V14H14V20H19V9.5"},
            {"user", "M12 11A4 4 0 1 0 12 3A4 4 0 1 0 12 11M4 21C4 16.5 7.5 14.5 12 14.5S20 16.5 20 21"},
            {"users", "M9 11A3.7 3.7 0 1 0 9 3.6A3.7 3.7 0 1 0 9 11M2 20.5C2 16.5 5 14.5 9 14.5S16 16.5 16 20.5M15.5 3.9A3.7 3.7 0 0 1 15.5 10.7M18 14.9C20.6 15.7 22 17.6 22 20.5"},
            {"settings", "M12 15.2A3.2 3.2 0 1 0 12 8.8A3.2 3.2 0 1 0 12 15.2M10.2 2.8H13.8L14.4 5.6L16.6 6.9L19.4 6L21.2 9.1L19.1 11V13L21.2 14.9L19.4 18L16.6 17.1L14.4 18.4L13.8 21.2H10.2L9.6 18.4L7.4 17.1L4.6 18L2.8 14.9L4.9 13V11L2.8 9.1L4.6 6L7.4 6.9L9.6 5.6Z"},
            {"search", "M10.8 18A7.2 7.2 0 1 0 10.8 3.6A7.2 7.2 0 1 0 10.8 18M16 16L21 21"},
            {"folder", "M3 6.5C3 5.4 3.9 4.5 5 4.5H9L11.5 7H19C20.1 7 21 7.9 21 9V17.5C21 18.6 20.1 19.5 19 19.5H5C3.9 19.5 3 18.6 3 17.5Z"},
            {"file", "M14 3H7C5.9 3 5 3.9 5 5V19C5 20.1 5.9 21 7 21H17C18.1 21 19 20.1 19 19V8ZM14 3V8H19"},
            {"eye", "M2 12C4.5 7 8 5 12 5S19.5 7 22 12C19.5 17 16 19 12 19S4.5 17 2 12ZM12 15.2A3.2 3.2 0 1 0 12 8.8A3.2 3.2 0 1 0 12 15.2"},
            {"eye-off", "M3 3L21 21M9.5 5.3C15 4 19.3 6.6 22 12C21.2 13.6 20.3 14.9 19.2 16M6.3 6.8C4.6 8 3.2 9.7 2 12C4.5 17 8 19 12 19C13.7 19 15.2 18.7 16.6 18M9.7 9.9A3.2 3.2 0 0 0 14.2 14.3"},
            {"target", "M12 20A8 8 0 1 0 12 4A8 8 0 1 0 12 20M12 1.8V6.5M12 17.5V22.2M1.8 12H6.5M17.5 12H22.2"},
            {"shield", "M12 2.8L20 5.8V11.5C20 16.3 16.7 19.7 12 21.3C7.3 19.7 4 16.3 4 11.5V5.8ZM8.5 11.8L11 14.3L15.5 9.5"},
            {"bell", "M6 9.5C6 6 8.5 3.5 12 3.5S18 6 18 9.5C18 15 20.5 16.5 20.5 16.5H3.5C3.5 16.5 6 15 6 9.5M10 20C10.8 21.2 13.2 21.2 14 20"},
            {"play", "M7 4.5L19 12L7 19.5Z"},
            {"pause", "M8 5V19M16 5V19"},
            {"stop", "M6 6H18V18H6Z"},
            {"save", "M5 3.5H16L20.5 8V19C20.5 19.8 19.8 20.5 19 20.5H5C4.2 20.5 3.5 19.8 3.5 19V5C3.5 4.2 4.2 3.5 5 3.5ZM8 3.5V8.5H15V3.5M7 20.5V13.5H17V20.5"},
            {"trash", "M4 6.5H20M9 6.5V4H15V6.5M6 6.5L7 20.5H17L18 6.5M10 10.5V16.5M14 10.5V16.5"},
            {"edit", "M4 20L5 15.5L16.5 4L20 7.5L8.5 19ZM14 6.5L17.5 10"},
            {"plus", "M12 5V19M5 12H19"},
            {"minus", "M5 12H19"},
            {"x", "M6 6L18 18M18 6L6 18"},
            {"check", "M5 12.5L10 17.5L19 7"},
            {"chevron-down", "M6 9.5L12 15.5L18 9.5"},
            {"chevron-up", "M6 14.5L12 8.5L18 14.5"},
            {"chevron-left", "M14.5 6L8.5 12L14.5 18"},
            {"chevron-right", "M9.5 6L15.5 12L9.5 18"},
            {"chevrons", "M8 9.5L12 5.5L16 9.5M8 14.5L12 18.5L16 14.5"},
            {"arrow-left", "M20 12H4M10 6L4 12L10 18"},
            {"arrow-right", "M4 12H20M14 6L20 12L14 18"},
            {"arrow-up", "M12 20V4M6 10L12 4L18 10"},
            {"arrow-down", "M12 4V20M6 14L12 20L18 14"},
            {"download", "M12 3.5V15M7 10.5L12 15.5L17 10.5M4 16V19.5H20V16"},
            {"upload", "M12 15.5V4M7 8.5L12 3.5L17 8.5M4 16V19.5H20V16"},
            {"keyboard", "M4 6H20C20.6 6 21 6.4 21 7V17C21 17.6 20.6 18 20 18H4C3.4 18 3 17.6 3 17V7C3 6.4 3.4 6 4 6ZM7 10H7.1M12 10H12.1M17 10H17.1M8 14H16"},
            {"code", "M8 7L3 12L8 17M16 7L21 12L16 17M13.5 5L10.5 19"},
            {"terminal", "M5 7L10 12L5 17M12.5 17H19"},
            {"moon", "M20 14.5A8.5 8.5 0 1 1 9.5 4A6.8 6.8 0 0 0 20 14.5Z"},
            {"sun", "M12 16.2A4.2 4.2 0 1 0 12 7.8A4.2 4.2 0 1 0 12 16.2M12 2V4M12 20V22M2 12H4M20 12H22M5 5L6.4 6.4M17.6 17.6L19 19M5 19L6.4 17.6M17.6 6.4L19 5"},
            {"star", "M12 3L14.8 8.8L21 9.7L16.5 14.1L17.6 20.3L12 17.3L6.4 20.3L7.5 14.1L3 9.7L9.2 8.8Z"},
            {"heart", "M12 20C5 15.5 3 12.3 3 9C3 6.2 5 4.5 7.3 4.5C9.3 4.5 11 5.6 12 7.3C13 5.6 14.7 4.5 16.7 4.5C19 4.5 21 6.2 21 9C21 12.3 19 15.5 12 20Z"},
            {"lock", "M6 10.5H18V20.5H6ZM8.5 10.5V7.5A3.5 3.5 0 0 1 15.5 7.5V10.5"},
            {"unlock", "M6 10.5H18V20.5H6ZM8.5 10.5V7.5A3.5 3.5 0 0 1 15.2 6.2"},
            {"globe", "M12 21A9 9 0 1 0 12 3A9 9 0 1 0 12 21M3 12H21M12 3C16.5 8 16.5 16 12 21M12 3C7.5 8 7.5 16 12 21"},
            {"chart", "M4 4V20H20M8 15L12 10L15 13L20 6.5"},
            {"bars", "M5 20V12M12 20V5M19 20V9"},
            {"grid", "M4 4H10V10H4ZM14 4H20V10H14ZM4 14H10V20H4ZM14 14H20V20H14Z"},
            {"list", "M8.5 6H20M8.5 12H20M8.5 18H20M4 6H4.1M4 12H4.1M4 18H4.1"},
            {"layers", "M12 3L21 8L12 13L3 8ZM3 12.5L12 17.5L21 12.5M3 16.8L12 21.8L21 16.8"},
            {"cube", "M12 2.8L20 7.3V16.7L12 21.2L4 16.7V7.3ZM4 7.3L12 11.8L20 7.3M12 11.8V21.2"},
            {"palette", "M12 3A9 9 0 1 0 12 21C13.5 21 14 20 13.5 18.8C12.8 17 14 15.5 16 15.5H18C20 15.5 21 14 21 12C21 7 17 3 12 3ZM7.5 12H7.6M9.5 7.8H9.6M14.5 7.8H14.6"},
            {"sliders", "M4 7H12M17 7H20M14.5 9.5A2.5 2.5 0 1 0 14.5 4.5A2.5 2.5 0 1 0 14.5 9.5M4 17H7M12 17H20M9.5 19.5A2.5 2.5 0 1 0 9.5 14.5A2.5 2.5 0 1 0 9.5 19.5"},
            {"info", "M12 21A9 9 0 1 0 12 3A9 9 0 1 0 12 21M12 11V16.5M12 7.5H12.1"},
            {"warning", "M12 4L21.5 20H2.5ZM12 10V14.5M12 17.2H12.1"},
            {"error", "M12 21A9 9 0 1 0 12 3A9 9 0 1 0 12 21M9 9L15 15M15 9L9 15"},
            {"success", "M12 21A9 9 0 1 0 12 3A9 9 0 1 0 12 21M8 12.3L11 15.3L16 9.3"},
            {"refresh", "M20 12A8 8 0 1 1 17.6 6.3L20 8.5M20 3.5V8.5H15"},
            {"copy", "M9 9H20V20H9ZM5.5 15H4V4H15V5.5"},
            {"link", "M10 14L14 10M8 11L5.5 13.5A3.5 3.5 0 0 0 10.5 18.5L13 16M16 13L18.5 10.5A3.5 3.5 0 0 0 13.5 5.5L11 8"},
            {"mail", "M3 5.5H21V18.5H3ZM3 6.5L12 13L21 6.5"},
            {"clock", "M12 21A9 9 0 1 0 12 3A9 9 0 1 0 12 21M12 7V12L15.5 14"},
            {"calendar", "M4 5.5H20V20.5H4ZM4 10H20M8 3V7M16 3V7"},
            {"gamepad", "M7 7H17C20 7 22 10 22 14C22 17 20.5 18.5 19 18.5C17 18.5 16.5 15.5 15 15.5H9C7.5 15.5 7 18.5 5 18.5C3.5 18.5 2 17 2 14C2 10 4 7 7 7ZM8 9.5V13M6.2 11.2H9.8M15.5 10H15.6M17.5 12.5H17.6"},
            {"car", "M3 16V12.5L5.5 11L7.5 6.5H16.5L18.5 11L21 12.5V16ZM5.5 11H18.5M7 19A2 2 0 1 0 7 15A2 2 0 1 0 7 19M17 19A2 2 0 1 0 17 15A2 2 0 1 0 17 19"},
            {"zap", "M13 2.5L4.5 13.5H11L10 21.5L19 10H12.5Z"},
            {"wifi", "M2.5 9C8 4 16 4 21.5 9M5.8 12.7C9.5 9.5 14.5 9.5 18.2 12.7M9 16.2C10.8 14.8 13.2 14.8 15 16.2M12 19.5H12.1"},
            {"cpu", "M6 6H18V18H6ZM10 10H14V14H10ZM9 6V3M15 6V3M9 21V18M15 21V18M6 9H3M6 15H3M21 9H18M21 15H18"},
            {"menu", "M4 7H20M4 12H20M4 17H20"},
            {"more", "M5 12.7A.7 .7 0 1 0 5 11.3A.7 .7 0 1 0 5 12.7M12 12.7A.7 .7 0 1 0 12 11.3A.7 .7 0 1 0 12 12.7M19 12.7A.7 .7 0 1 0 19 11.3A.7 .7 0 1 0 19 12.7"},
            {"monitor", "M3 4.5H21V16.5H3ZM8.5 20.5H15.5M12 16.5V20.5"},
            {"image", "M3.5 4.5H20.5V19.5H3.5ZM3.5 16L9 11L13 15L15.5 12.8L20.5 17M15.5 8.8H15.6"},
            {"camera", "M4 7.5H7.5L9 4.5H15L16.5 7.5H20C20.6 7.5 21 7.9 21 8.5V18.5C21 19.1 20.6 19.5 20 19.5H4C3.4 19.5 3 19.1 3 18.5V8.5C3 7.9 3.4 7.5 4 7.5ZM12 16.5A3.5 3.5 0 1 0 12 9.5A3.5 3.5 0 1 0 12 16.5"},
            {"volume", "M4 9.5H8L13 5V19L8 14.5H4ZM16 9C17.5 10.7 17.5 13.3 16 15M18.7 6.5C21.5 9.7 21.5 14.3 18.7 17.5"},
            {"key", "M8 20A4.5 4.5 0 1 0 8 11A4.5 4.5 0 1 0 8 20M11.2 12.3L20 3.5M16 7.5L19 10.5"},
            {"rocket", "M9 15C9 9 12.5 4 20.5 3.5C20 11.5 15 15 9 15ZM9 15L6 12L8.5 8.5L11 9M9 15L12 18L15.5 15.5L15 13M5.5 16.5C4 17.5 3.5 20.5 3.5 20.5S6.5 20 7.5 18.5M15 9H15.1"},
            {"diamond", "M12 3L21 12L12 21L3 12Z"},
            {"planet", "M12 17.5A5.5 5.5 0 1 0 12 6.5A5.5 5.5 0 1 0 12 17.5M7 9.5C3.5 12 1.8 14.7 2.6 16C3.8 18 9 16.5 14 13.3S22.5 6.3 21.4 4.4C20.7 3.2 18 3.5 14.8 5"},
            {"snowflake", "M12 2.5V21.5M3.8 7.2L20.2 16.8M3.8 16.8L20.2 7.2M9.5 4L12 6.5L14.5 4M9.5 20L12 17.5L14.5 20"},
            {"gift", "M4 11H20V20.5H4ZM3 7H21V11H3ZM12 7V20.5M12 7C9 7 7 6 7 4.5S10.5 2.5 12 7C13.5 2.5 17 3 17 4.5S15 7 12 7"},
    {"activity", "M3 12H7L10 4L14 20L17 12H21"},
    {"waves", "M3 8C6 5 9 5 12 8S18 11 21 8M3 16C6 13 9 13 12 16S18 19 21 16"},
            {"alarm", "M12 6a7 7 0 1 0 0 14a7 7 0 0 0 0-14M12 9.5V13l2.5 1.5M4 6l3-3M20 6l-3-3M7 19l-2 2M17 19l2 2"},
            {"align-center", "M4 6h16M7 12h10M5 18h14"},
            {"align-left", "M4 6h16M4 12h10M4 18h14"},
            {"align-right", "M4 6h16M10 12h10M6 18h14"},
            {"anchor", "M12 8a2.5 2.5 0 1 0 0-5a2.5 2.5 0 0 0 0 5M12 8v13M5 13H3a9 9 0 0 0 18 0h-2M8.5 11.5h7"},
            {"aperture", "M12 3a9 9 0 1 0 0 18a9 9 0 0 0 0-18M14.5 8l5 6.5M9.5 8h8.5M7 12l4.5-8.5M9.5 16L4.5 9.5M14.5 16H6M17 12l-4.5 8.5"},
            {"archive", "M3 4h18v5H3zM5 9v11h14V9M10 13h4"},
            {"arrow-down-left", "M17 7L7 17M7 9v8h8"},
            {"arrow-down-right", "M7 7l10 10M17 9v8H9"},
            {"arrow-up-left", "M17 17L7 7M7 15V7h8"},
            {"arrow-up-right", "M7 17L17 7M9 7h8v8"},
            {"at-sign", "M12 8a4 4 0 1 0 0 8a4 4 0 0 0 0-8M16 8v5a2.5 2.5 0 0 0 5 0v-1a9 9 0 1 0-4 7.5"},
            {"award", "M12 3a6 6 0 1 0 0 12a6 6 0 0 0 0-12M8.5 14L7 21l5-3l5 3l-1.5-7"},
            {"bag", "M5 8h14l1 13H4zM8.5 11V7a3.5 3.5 0 0 1 7 0v4"},
            {"battery", "M3 8h15v8H3zM21 11v2M6 11v2M9 11v2"},
            {"battery-full", "M3 8h15v8H3zM21 11v2M6 11v2M9 11v2M12 11v2M15 11v2"},
            {"battery-low", "M3 8h15v8H3zM21 11v2M6 11v2"},
            {"bed", "M3 5v14M3 16h18v3M21 16v-3a3 3 0 0 0-3-3h-7v6M7 10a1.5 1.5 0 1 0 0 3a1.5 1.5 0 0 0 0-3"},
            {"bluetooth", "M7 7.5l10 9L12 21V3l5 4.5l-10 9"},
            {"bold", "M7 4h6.5a4 4 0 0 1 0 8H7zM7 12h7.5a4 4 0 0 1 0 8H7z"},
            {"book", "M5 4.5A2 2 0 0 1 7 3h12v18H7a2 2 0 0 1-2-2zM5 18.5A2 2 0 0 1 7 17h12"},
            {"book-open", "M12 6v14M12 6c-2-1.6-5-2-9-2v14c4 0 7 .4 9 2c2-1.6 5-2 9-2V4c-4 0-7 .4-9 2"},
            {"bookmark", "M6 3h12v18l-6-5l-6 5z"},
            {"box", "M12 3l8 4.5v9L12 21l-8-4.5v-9zM4 7.5l8 4.5l8-4.5M12 12v9"},
            {"brain", "M12 5a3 3 0 0 0-5.5 1A3 3 0 0 0 4 10.5A3.5 3.5 0 0 0 5 16a3.5 3.5 0 0 0 7 2zM12 5a3 3 0 0 1 5.5 1a3 3 0 0 1 2.5 4.5A3.5 3.5 0 0 1 19 16a3.5 3.5 0 0 1-7 2M8 10c1.5 0 2 1 2 2M16 10c-1.5 0-2 1-2 2"},
            {"briefcase", "M3 8h18v12H3zM9 8V4h6v4M3 13h18"},
            {"brush", "M20 3L10 13M8.5 13a3.5 3.5 0 0 1 2.8 4c-.5 3-4 4-8.3 3.5c2-1 1.5-2.5 2-4.5a3.5 3.5 0 0 1 3.5-3M20 3l1 1l-9.5 10.5"},
            {"bug", "M8 9a4 4 0 0 1 8 0v7a4 4 0 0 1-8 0zM9 6L7 3.5M15 6l2-2.5M8 12H4M20 12h-4M8 16l-3.5 2M16 16l3.5 2M8 9L5 7.5M16 9l3-1.5M12 10v9"},
            {"building", "M5 21V3h14v18M3 21h18M9 7h2M13 7h2M9 11h2M13 11h2M10 21v-5h4v5"},
            {"bulb", "M9 17a6.5 6.5 0 1 1 6 0v1.5H9zM10 21.5h4M12 17v-4"},
            {"calculator", "M5 3h14v18H5zM8 6.5h8v3H8zM8.5 13h.1M12 13h.1M15.5 13h.1M8.5 17h.1M12 17h.1M15.5 17h.1"},
            {"cast", "M3 7V5h18v14h-7M3 11a8 8 0 0 1 8 8M3 15a4 4 0 0 1 4 4M3 19h.1"},
            {"chat", "M4 4h16v12H10l-5 4v-4H4z"},
            {"check-circle", "M12 3a9 9 0 1 0 0 18a9 9 0 0 0 0-18M8 12.5l3 3l5.5-6"},
            {"check-square", "M4 4h16v16H4zM8 12.5l3 3l5.5-6"},
            {"chevrons-left", "M12 6l-6 6l6 6M19 6l-6 6l6 6"},
            {"chevrons-right", "M5 6l6 6l-6 6M12 6l6 6l-6 6"},
            {"circle", "M12 3a9 9 0 1 0 0 18a9 9 0 0 0 0-18"},
            {"clipboard", "M8 5H5v16h14V5h-3M9 3h6v4H9z"},
            {"cloud", "M7 19a4.5 4.5 0 0 1-.5-9a6 6 0 0 1 11.5 1.5A3.8 3.8 0 0 1 17 19z"},
            {"cloud-download", "M7 17a4.5 4.5 0 0 1-.5-9a6 6 0 0 1 11.5 1.5a3.8 3.8 0 0 1 0 7.5M12 12v9M8.5 17.5L12 21l3.5-3.5"},
            {"cloud-rain", "M7 15a4.5 4.5 0 0 1-.5-9a6 6 0 0 1 11.5 1.5A3.8 3.8 0 0 1 17 15zM8 18l-1 3M12 18l-1 3M16 18l-1 3"},
            {"cloud-upload", "M7 17a4.5 4.5 0 0 1-.5-9a6 6 0 0 1 11.5 1.5a3.8 3.8 0 0 1 0 7.5M12 21v-9M8.5 15.5L12 12l3.5 3.5"},
            {"coffee", "M4 9h13v6a5 5 0 0 1-5 5H9a5 5 0 0 1-5-5zM17 10.5h1.5a2.5 2.5 0 0 1 0 5H17M8 3v3M12.5 3v3"},
            {"columns", "M4 4h16v16H4zM12 4v16"},
            {"command", "M9 9V6a3 3 0 1 0-3 3h12a3 3 0 1 0-3-3v12a3 3 0 1 0 3-3H6a3 3 0 1 0 3 3z"},
            {"compass", "M12 3a9 9 0 1 0 0 18a9 9 0 0 0 0-18M15.5 8.5L13.5 13.5L8.5 15.5L10.5 10.5z"},
            {"contrast", "M12 3a9 9 0 1 0 0 18a9 9 0 0 0 0-18M12 3v18M12 7.5h6.5M12 12h8.5M12 16.5h6.5"},
            {"credit-card", "M3 5h18v14H3zM3 10h18M6.5 15h4"},
            {"crop", "M6 2v16h16M2 6h16v16"},
            {"crosshair", "M12 4a8 8 0 1 0 0 16a8 8 0 0 0 0-16M12 2v5M12 17v5M2 12h5M17 12h5"},
            {"crown", "M4 18L3 7l5 4l4-7l4 7l5-4l-1 11zM5 21h14"},
            {"cursor", "M5 3l14 8l-6 2l-3 6z"},
            {"database", "M12 3c4.4 0 8 1.3 8 3s-3.6 3-8 3s-8-1.3-8-3s3.6-3 8-3M4 6v12c0 1.7 3.6 3 8 3s8-1.3 8-3V6M4 12c0 1.7 3.6 3 8 3s8-1.3 8-3"},
            {"disc", "M12 3a9 9 0 1 0 0 18a9 9 0 0 0 0-18M12 9.5a2.5 2.5 0 1 0 0 5a2.5 2.5 0 0 0 0-5M6 12a6 6 0 0 1 6-6"},
            {"dollar", "M12 2v20M17 6.5C16 5 14.5 4.5 12 4.5c-3 0-5 1.4-5 3.6c0 5 10.5 2.5 10.5 7.6c0 2.3-2.2 3.8-5.5 3.8c-2.8 0-4.7-.8-5.5-2.5"},
            {"door", "M6 21V3h12v18M3 21h18M14.5 12h.1"},
            {"droplet", "M12 3c4 4.5 6.5 7.5 6.5 11a6.5 6.5 0 0 1-13 0C5.5 10.5 8 7.5 12 3"},
            {"eraser", "M9 20l-5.5-5.5a1.5 1.5 0 0 1 0-2L13 3l7.5 7.5L11 20zM8 8l7.5 7.5M9 20h12"},
            {"expand", "M4 9V4h5M15 4h5v5M20 15v5h-5M9 20H4v-5M4 4l6 6M20 4l-6 6M20 20l-6-6M4 20l6-6"},
            {"external-link", "M18 13v7H4V6h7M14 3h7v7M21 3l-10 10"},
            {"fast-forward", "M4 5l8 7l-8 7zM12 5l8 7l-8 7z"},
            {"feather", "M20 4c-5-1-10 1-12.5 5C6 11.5 6 14 6 18c4 0 6.5 0 9-1.5C19 14 21 9 20 4M4 20L15 9M9 14h6"},
            {"file-text", "M6 3h8l5 5v13H6zM14 3v5h5M9 12h7M9 16h5"},
            {"film", "M4 4h16v16H4zM8 4v16M16 4v16M4 8h4M4 12h16M4 16h4M16 8h4M16 16h4"},
            {"filter", "M3 5h18l-7 8.5V20l-4-2v-4.5z"},
            {"fingerprint", "M6 19c1-2 1.5-4 1.5-7a4.5 4.5 0 0 1 9 0c0 3-.3 5.5-1 8M12 12c0 3.5-.6 6-2 9M4 15c.6-5 0-6 1.5-8.5a8 8 0 0 1 14 5.5c0 2 0 3.5-.4 5.5"},
            {"fire", "M12 3c1 4 5.5 5.5 5.5 11a5.5 5.5 0 0 1-11 0c0-2.5 1.5-4 2-5.5c1 .6 1.7 1.5 2 2.5C12 9 12.5 6 12 3"},
            {"flag", "M5 21V4M5 4h13l-3 4.5l3 4.5H5"},
            {"flask", "M9 3h6M10 3v6L4.5 18.5A1.8 1.8 0 0 0 6 21h12a1.8 1.8 0 0 0 1.5-2.5L14 9V3M7.5 14.5h9"},
            {"folder-open", "M3 19V5h6l2 3h8v3M3 19l3-8h16l-3 8z"},
            {"folder-plus", "M3 5h6l2 3h10v12H3zM12 11v6M9 14h6"},
            {"frown", "M12 3a9 9 0 1 0 0 18a9 9 0 0 0 0-18M8.5 16.5a4.5 4.5 0 0 1 7 0M9 9.5h.1M15 9.5h.1"},
            {"function", "M17 4c-3-1-4.5.3-5 3l-2 10c-.5 2.7-2 4-5 3M7 11h9"},
            {"git-branch", "M6 3v12M6 15a3 3 0 1 0 0 6a3 3 0 0 0 0-6M18 3a3 3 0 1 0 0 6a3 3 0 0 0 0-6M18 9c0 5-4 6-9.5 7"},
            {"git-commit", "M12 8a4 4 0 1 0 0 8a4 4 0 0 0 0-8M2 12h6M16 12h6"},
            {"git-merge", "M6 3a3 3 0 1 0 0 6a3 3 0 0 0 0-6M6 9v12M18 15a3 3 0 1 0 0 6a3 3 0 0 0 0-6M6 9c1 5 4 8 9 8.5"},
            {"hand", "M7 12V6a1.5 1.5 0 0 1 3 0v5V4.5a1.5 1.5 0 0 1 3 0V11V5.5a1.5 1.5 0 0 1 3 0V12V8.5a1.5 1.5 0 0 1 3 0V15a6.5 6.5 0 0 1-12 3.5L3.5 14a1.5 1.5 0 0 1 2.3-1.8z"},
            {"hard-drive", "M5.5 5h13L22 13v6H2v-6zM2 13h20M6 16h.1M9.5 16h.1"},
            {"hash", "M5 9h15M4 15h15M10 3L8 21M16 3l-2 18"},
            {"headphones", "M4 18v-5a8 8 0 0 1 16 0v5M4 14h3v6H5a1 1 0 0 1-1-1zM20 14h-3v6h2a1 1 0 0 0 1-1z"},
            {"help", "M12 3a9 9 0 1 0 0 18a9 9 0 0 0 0-18M9.3 9.3a2.8 2.8 0 1 1 4 2.7c-.9.4-1.3 1-1.3 2M12 17h.1"},
            {"history", "M4 5v5h5M4.5 10A8.5 8.5 0 1 1 3.5 13M12 8v4.5l3 2"},
            {"hourglass", "M6 3h12M6 21h12M7 3c0 5 5 6 5 9s-5 4-5 9M17 3c0 5-5 6-5 9s5 4 5 9"},
            {"inbox", "M3 13l3-8h12l3 8v6H3zM3 13h5l1.5 3h5l1.5-3h5"},
            {"indent", "M4 5h16M11 10h9M11 14h9M4 19h16M4 9l3.5 3L4 15"},
            {"infinity", "M12 12c-2-3-3.5-4.5-5.5-4.5a4.5 4.5 0 0 0 0 9c2 0 3.5-1.5 5.5-4.5s3.5-4.5 5.5-4.5a4.5 4.5 0 0 1 0 9c-2 0-3.5-1.5-5.5-4.5"},
            {"italic", "M10 4h8M6 20h8M14.5 4l-5 16"},
            {"laptop", "M5 5h14v11H5zM2 19h20"},
            {"leaf", "M20 4C10 4 5 8 5 14a5.5 5.5 0 0 0 6 5.5C17 19.5 20 14 20 4M4 21c2-5 5-8 10-10"},
            {"lifebuoy", "M12 3a9 9 0 1 0 0 18a9 9 0 0 0 0-18M12 8.5a3.5 3.5 0 1 0 0 7a3.5 3.5 0 0 0 0-7M5.6 5.6l4 4M14.4 14.4l4 4M18.4 5.6l-4 4M9.6 14.4l-4 4"},
            {"list-check", "M10 6h11M10 12h11M10 18h11M3 6l1.5 1.5L7 5M3 12l1.5 1.5L7 11M3 18l1.5 1.5L7 17"},
            {"list-number", "M10 6h11M10 12h11M10 18h11M4 4l1.5-1V9M3.5 14.5a1.5 1.5 0 0 1 3 .3c0 1.2-3 2.7-3 4.2h3.2"},
            {"log-in", "M14 3h6v18h-6M3 12h12M11 8l4 4l-4 4"},
            {"log-out", "M10 3H4v18h6M9 12h12M17 8l4 4l-4 4"},
            {"map", "M3 6l6-3l6 3l6-3v15l-6 3l-6-3l-6 3zM9 3v15M15 6v15"},
            {"map-pin", "M12 21c4.5-5 7-8 7-11a7 7 0 0 0-14 0c0 3 2.5 6 7 11M12 7.5a2.5 2.5 0 1 0 0 5a2.5 2.5 0 0 0 0-5"},
            {"maximize", "M4 9V4h5M15 4h5v5M20 15v5h-5M9 20H4v-5"},
            {"megaphone", "M4 10v4h3l10 5V5L7 10zM7 14l1.5 6H11l-1.5-5M20 10v4"},
            {"mic", "M12 3a3 3 0 0 0-3 3v5a3 3 0 0 0 6 0V6a3 3 0 0 0-3-3M5.5 11a6.5 6.5 0 0 0 13 0M12 17.5V21M9 21h6"},
            {"mic-off", "M9 9v2a3 3 0 0 0 5 2.2M15 11V6a3 3 0 0 0-6-.7M5.5 11a6.5 6.5 0 0 0 10.5 5M18.5 11a6.5 6.5 0 0 1-.5 2.5M12 17.5V21M9 21h6M4 4l16 16"},
            {"minimize", "M9 4v5H4M20 9h-5V4M15 20v-5h5M4 15h5v5"},
            {"mouse", "M12 3a6 6 0 0 0-6 6v6a6 6 0 0 0 12 0V9a6 6 0 0 0-6-6M12 7v4"},
            {"music", "M9 18V5l11-2v13M9 18a3 3 0 1 1-6 0a3 3 0 0 1 6 0M20 16a3 3 0 1 1-6 0a3 3 0 0 1 6 0"},
            {"navigation", "M12 3l7.5 18L12 17l-7.5 4z"},
            {"network", "M9 3h6v5H9zM3 16h6v5H3zM15 16h6v5h-6zM12 8v4M6 16v-4h12v4"},
            {"note", "M4 4h16v10l-6 6H4zM14 20v-6h6"},
            {"octagon", "M8 3h8l5 5v8l-5 5H8l-5-5V8z"},
            {"paperclip", "M20 11l-8.5 8.5a5 5 0 0 1-7-7L13 4a3.3 3.3 0 0 1 4.7 4.7L9.5 17a1.7 1.7 0 0 1-2.4-2.4L14.5 7"},
            {"pen", "M4 20l1-5L16 4l4 4L9 19zM13.5 6.5l4 4"},
            {"percent", "M19 5L5 19M7 4.5a2.5 2.5 0 1 0 0 5a2.5 2.5 0 0 0 0-5M17 14.5a2.5 2.5 0 1 0 0 5a2.5 2.5 0 0 0 0-5"},
            {"phone", "M5 3h4l2 5l-2.5 2a12 12 0 0 0 5.5 5.5L16 13l5 2v4a2 2 0 0 1-2 2C10 21 3 14 3 5a2 2 0 0 1 2-2"},
            {"pie-chart", "M11 4a8.5 8.5 0 1 0 9 9h-9zM15 3a7 7 0 0 1 6 6h-6z"},
            {"pin", "M9 3h6l-1 6l4 4v2H6v-2l4-4zM12 15v6"},
            {"plug", "M9 3v5M15 3v5M6 8h12v3a6 6 0 0 1-12 0zM12 17v4"},
            {"power", "M12 3v9M7 6.5a8 8 0 1 0 10 0"},
            {"printer", "M7 8V3h10v5M7 17H3V8h18v9h-4M7 14h10v7H7z"},
            {"puzzle", "M4 8h4.5a2.2 2.2 0 1 1 4 0H17v4.5a2.2 2.2 0 1 1 0 4V21h-4.5a2.2 2.2 0 1 0-4 0H4z"},
            {"qr-code", "M4 4h6v6H4zM14 4h6v6h-6zM4 14h6v6H4zM14 14h2v2M20 14v2M14 20v-1M17 17h3v3h-2"},
            {"quote", "M10 7c-4 1-6 4-6 9h5v-5H5M21 7c-4 1-6 4-6 9h5v-5h-4"},
            {"radio", "M12 10a2 2 0 1 0 0 4a2 2 0 0 0 0-4M8 8a5.7 5.7 0 0 0 0 8M16 8a5.7 5.7 0 0 1 0 8M5 5a10 10 0 0 0 0 14M19 5a10 10 0 0 1 0 14"},
            {"receipt", "M5 3l2.3 1.5L9.7 3L12 4.5L14.3 3l2.4 1.5L19 3v18l-2.3-1.5L14.3 21L12 19.5L9.7 21l-2.4-1.5L5 21zM8.5 9h7M8.5 13h7"},
            {"redo", "M20 5v6h-6M20 11a8.5 8.5 0 1 0-1 6"},
            {"repeat", "M17 2l4 4l-4 4M3 11V6h18M7 22l-4-4l4-4M21 13v5H3"},
            {"rewind", "M20 5l-8 7l8 7zM12 5l-8 7l8 7z"},
            {"robot", "M5 8h14v11H5zM12 8V4M12 3.5h.1M9 12.5v1.5M15 12.5v1.5M2 12v4M22 12v4"},
            {"route", "M6 15a3 3 0 1 0 0 6a3 3 0 0 0 0-6M18 3a3 3 0 1 0 0 6a3 3 0 0 0 0-6M9 18h7a3 3 0 0 0 0-6H8a3 3 0 0 1 0-6h7"},
            {"rows", "M4 4h16v16H4zM4 12h16"},
            {"ruler", "M3 15L15 3l6 6L9 21zM7 11l2 2M10 8l3 3M13 5l2 2"},
            {"scale", "M12 3v18M7 21h10M5 6h14M5 6L2 14a3.2 3.2 0 0 0 6 0zM19 6l-3 8a3.2 3.2 0 0 0 6 0z"},
            {"scan", "M4 8V4h4M16 4h4v4M20 16v4h-4M8 20H4v-4M4 12h16"},
            {"scissors", "M6 3a3 3 0 1 0 0 6a3 3 0 0 0 0-6M6 15a3 3 0 1 0 0 6a3 3 0 0 0 0-6M8.5 7.5L20 18M8.5 16.5L20 6"},
            {"send", "M21 3L3 10l7 4l4 7zM21 3L10 14"},
            {"server", "M4 4h16v7H4zM4 13h16v7H4zM7.5 7.5h.1M7.5 16.5h.1M11 7.5h5M11 16.5h5"},
            {"share", "M18 3a3 3 0 1 0 0 6a3 3 0 0 0 0-6M6 9a3 3 0 1 0 0 6a3 3 0 0 0 0-6M18 15a3 3 0 1 0 0 6a3 3 0 0 0 0-6M8.6 10.7l6.8-3.4M8.6 13.3l6.8 3.4"},
            {"shopping-cart", "M2 4h3l2.5 11h11L21 7H6M9 18.5a1.2 1.2 0 1 0 0 2.4a1.2 1.2 0 0 0 0-2.4M17 18.5a1.2 1.2 0 1 0 0 2.4a1.2 1.2 0 0 0 0-2.4"},
            {"shuffle", "M3 6h4l10 12h4M3 18h4l3-3.5M14 9.5L17 6h4M18 3l3 3l-3 3M18 15l3 3l-3 3"},
            {"sidebar", "M4 4h16v16H4zM9.5 4v16"},
            {"skip-back", "M19 5l-10 7l10 7zM5 5v14"},
            {"skip-forward", "M5 5l10 7l-10 7zM19 5v14"},
            {"smartphone", "M7 2h10v20H7zM11 18.5h2"},
            {"smile", "M12 3a9 9 0 1 0 0 18a9 9 0 0 0 0-18M8 14a4.5 4.5 0 0 0 8 0M9 9.5h.1M15 9.5h.1"},
            {"sort", "M7 4v16M3.5 16.5L7 20l3.5-3.5M17 20V4M13.5 7.5L17 4l3.5 3.5"},
            {"sparkles", "M10 5l1.7 4.8L16.5 11.5l-4.8 1.7L10 18l-1.7-4.8L3.5 11.5l4.8-1.7zM18 3v4M16 5h4M18 16v4M16 18h4"},
            {"speaker", "M6 3h12v18H6zM12 10.5a3.5 3.5 0 1 0 0 7a3.5 3.5 0 0 0 0-7M12 6.5h.1"},
            {"square", "M4 4h16v16H4z"},
            {"stopwatch", "M12 6a7.5 7.5 0 1 0 0 15a7.5 7.5 0 0 0 0-15M12 13.5L15 10.5M10 2.5h4M12 2.5V6M18.5 6l1.5 1.5"},
            {"strikethrough", "M4 12h16M17 7c-.8-2-2.5-3-5-3c-3 0-5 1.5-5 4c0 2 1.5 3 4 4M7 17c.8 2 2.5 3 5 3c3 0 5-1.5 5-4c0-1.7-1-3-2.5-4"},
            {"sunrise", "M12 3v6M8.5 6L12 2.5L15.5 6M2 18h20M6 18a6 6 0 0 1 12 0M4.5 10.5l1.5 1.5M19.5 10.5l-1.5 1.5M8 21.5h8"},
            {"swap", "M4 8h16M16 4l4 4l-4 4M20 16H4M8 12l-4 4l4 4"},
            {"switch", "M8 6a6 6 0 0 0 0 12h8a6 6 0 0 0 0-12zM16 9a3 3 0 1 0 0 6a3 3 0 0 0 0-6"},
            {"table", "M4 4h16v16H4zM4 9.5h16M4 14.5h16M10 9.5V20"},
            {"tablet", "M5 2h14v20H5zM11 18.5h2"},
            {"tag", "M3 3h8l10 10l-8 8L3 11zM7.5 7.5h.1"},
            {"text", "M5 6V4h14v2M12 4v16M9 20h6"},
            {"thermometer", "M10 13V5a2 2 0 0 1 4 0v8a4.5 4.5 0 1 1-4 0M12 9v8"},
            {"thumbs-down", "M7 14V4H3v10zM7 5h9.5a2 2 0 0 1 2 1.6l1.3 6A2 2 0 0 1 17.8 15H14l.6 4a1.9 1.9 0 0 1-3.5 1.2L7 14"},
            {"thumbs-up", "M7 10v10H3V10zM7 19h9.5a2 2 0 0 0 2-1.6l1.3-6A2 2 0 0 0 17.8 9H14l.6-4a1.9 1.9 0 0 0-3.5-1.2L7 10"},
            {"ticket", "M3 6h18v4a2 2 0 0 0 0 4v4H3v-4a2 2 0 0 0 0-4zM14 6v2.5M14 11v2M14 15.5V18"},
            {"timeline", "M3 6h9M8 12h11M5 18h7M3 3v18"},
            {"trending-down", "M3 7l6 6l4-4l8 8M15 17h6v-6"},
            {"trending-up", "M3 17l6-6l4 4l8-8M15 7h6v6"},
            {"triangle", "M12 4l9.5 16h-19z"},
            {"trophy", "M7 3h10v7a5 5 0 0 1-10 0zM7 5H3v2a4 4 0 0 0 4 4M17 5h4v2a4 4 0 0 1-4 4M12 15v4M8 21h8l-1-2H9z"},
            {"truck", "M2 5h12v12H2zM14 9h4.5L22 13v4h-8M6.5 15.5a2 2 0 1 0 0 4a2 2 0 0 0 0-4M17.5 15.5a2 2 0 1 0 0 4a2 2 0 0 0 0-4"},
            {"umbrella", "M12 3a9.5 9.5 0 0 1 9.5 9.5h-19A9.5 9.5 0 0 1 12 3M12 12.5V19a2 2 0 0 1-4 0M12 2v1"},
            {"underline", "M7 4v7a5 5 0 0 0 10 0V4M5 20h14"},
            {"undo", "M4 5v6h6M4 11a8.5 8.5 0 1 1 1 6"},
            {"user-check", "M9 4a4 4 0 1 0 0 8a4 4 0 0 0 0-8M2 20c.5-4 3-6 7-6s6.5 2 7 6M15.5 10.5l2 2l4-4.5"},
            {"user-plus", "M9 4a4 4 0 1 0 0 8a4 4 0 0 0 0-8M2 20c.5-4 3-6 7-6s6.5 2 7 6M19 7v6M16 10h6"},
            {"video", "M3 6h12v12H3zM15 10.5l6-4v11l-6-4z"},
            {"video-off", "M8 6h7v7M15 10.5l6-4v11l-3.5-2.3M15 16v2H3V6h1M3 3l18 18"},
            {"voicemail", "M6.5 8a4 4 0 1 0 0 8a4 4 0 0 0 0-8M17.5 8a4 4 0 1 0 0 8a4 4 0 0 0 0-8M6.5 16h11"},
            {"volume-low", "M4 9.5v5h3.5L12 19V5L7.5 9.5zM16 9.5a4 4 0 0 1 0 5"},
            {"volume-off", "M4 9.5v5h3.5L12 19V5L7.5 9.5zM16 9.5l5 5M21 9.5l-5 5"},
            {"wallet", "M3 6h15v3M3 6v13h18V9H3M17 14h.1"},
            {"wand", "M4 20L15 9M17.5 3v4M15.5 5h4M19 12v3M17.5 13.5h3M9 3v3M7.5 4.5h3M13 11l-2-2"},
            {"watch", "M12 6.5a5.5 5.5 0 1 0 0 11a5.5 5.5 0 0 0 0-11M12 9.5V12l1.7 1M9 7l.7-4h4.6l.7 4M9 17l.7 4h4.6l.7-4"},
            {"wind", "M3 9h11a3 3 0 1 0-3-3M3 13h16a2.5 2.5 0 1 1-2.5 2.5M3 17h8a2 2 0 1 1-2 2"},
            {"window", "M3 4h18v16H3zM3 8.5h18M6 6.3h.1M8.5 6.3h.1"},
            {"wrench", "M20.5 6.5a5 5 0 0 1-6.7 6L7 20.5a2.1 2.1 0 0 1-3-3L11.5 10a5 5 0 0 1 6-6.7L14.5 6.3l.5 2.7l2.7.5z"},
            {"x-circle", "M12 3a9 9 0 1 0 0 18a9 9 0 0 0 0-18M9 9l6 6M15 9l-6 6"},
            {"zoom-in", "M10.5 4a6.5 6.5 0 1 0 0 13a6.5 6.5 0 0 0 0-13M15.5 15.5L21 21M10.5 7.5v6M7.5 10.5h6"},
            {"zoom-out", "M10.5 4a6.5 6.5 0 1 0 0 13a6.5 6.5 0 0 0 0-13M15.5 15.5L21 21M7.5 10.5h6"},
#include "icons.inc"
#ifdef MEGUI_PRO
#include "../pro/icons.inc"
#endif
        };
        for (auto& b : builtin) { r.byName[b[0]] = (int)r.defs.size(); r.defs.push_back({b[0], b[1], {}, false, 0}); }
        return r;
    }();
    return s;
}

static void path_arc(std::vector<float>& P, float x0, float y0, float rx, float ry, float rot, bool large, bool sweep, float x, float y) {
    if (rx == 0 || ry == 0 || (x0 == x && y0 == y)) { P.push_back(x); P.push_back(y); return; }
    rx = fabsf(rx); ry = fabsf(ry);
    float ph = rot * PI / 180, cp = cosf(ph), sp = sinf(ph);
    float dx = (x0 - x) / 2, dy = (y0 - y) / 2, x1 = cp * dx + sp * dy, y1 = -sp * dx + cp * dy;
    float l = x1 * x1 / (rx * rx) + y1 * y1 / (ry * ry);
    if (l > 1) { rx *= sqrtf(l); ry *= sqrtf(l); }
    float num = rx * rx * ry * ry - rx * rx * y1 * y1 - ry * ry * x1 * x1, den = rx * rx * y1 * y1 + ry * ry * x1 * x1;
    float k = den > 0 ? sqrtf(std::max(0.f, num / den)) : 0;
    if (large == sweep) k = -k;
    float cx1 = k * rx * y1 / ry, cy1 = -k * ry * x1 / rx;
    float cx = cp * cx1 - sp * cy1 + (x0 + x) / 2, cy = sp * cx1 + cp * cy1 + (y0 + y) / 2;
    float a0 = atan2f((y1 - cy1) / ry, (x1 - cx1) / rx), a1 = atan2f((-y1 - cy1) / ry, (-x1 - cx1) / rx), d = a1 - a0;
    if (sweep && d < 0) d += 2 * PI;
    if (!sweep && d > 0) d -= 2 * PI;
    int n = std::max(4, (int)(fabsf(d) / (PI / 16)));
    for (int i = 1; i <= n; i++) {
        float a = a0 + d * i / n, ex = rx * cosf(a), ey = ry * sinf(a);
        P.push_back(cp * ex - sp * ey + cx);
        P.push_back(sp * ex + cp * ey + cy);
    }
}

static void icon_parse(IconDef& d) {
    d.parsed = true;
    d.polys.clear();
    const char* p = d.path.c_str();
    float x = 0, y = 0, sx = 0, sy = 0, lcx = 0, lcy = 0;
    char cmd = 0, prev = 0;
    std::vector<float>* P = nullptr;
    auto skip = [&] { while (*p == ' ' || *p == ',' || *p == '\n' || *p == '\t' || *p == '\r') p++; };
    bool ok = true;
    auto num = [&]() -> float {
        skip();
        char* e;
        // Two numbers may touch ("1.5.5"), which strtof handles by stopping at the second dot.
        float v = strtof(p, &e);
        if (e == p) { ok = false; return 0; }
        p = e;
        return v;
    };
    auto flag = [&]() -> bool { skip(); if (*p == '0' || *p == '1') return *p++ == '1'; ok = false; return false; };
    auto start = [&] { d.polys.emplace_back(); P = &d.polys.back(); P->push_back(x); P->push_back(y); };
    auto to = [&](float a, float b) { if (!P) start(); x = a; y = b; P->push_back(x); P->push_back(y); };
    while (ok) {
        skip();
        if (!*p) break;
        if (isalpha((u8)*p)) cmd = *p++;
        else if (!cmd || cmd == 'Z' || cmd == 'z') break;
        bool rel = cmd >= 'a';
        float ox = rel ? x : 0, oy = rel ? y : 0;
        switch (cmd & ~32) {
        case 'M': { float a = num(), b = num(); if (!ok) break; x = ox + a; y = oy + b; sx = x; sy = y; start(); cmd = rel ? 'l' : 'L'; break; }
        case 'L': { float a = num(), b = num(); if (ok) to(ox + a, oy + b); break; }
        case 'H': { float a = num(); if (ok) to(ox + a, y); break; }
        case 'V': { float a = num(); if (ok) to(x, oy + a); break; }
        case 'Z': if (P) { to(sx, sy); P = nullptr; } break;
        case 'C': case 'S': {
            float x1, y1;
            if ((cmd & ~32) == 'C') { x1 = ox + num(); y1 = oy + num(); }
            else { bool c = prev == 'C' || prev == 'S'; x1 = c ? 2 * x - lcx : x; y1 = c ? 2 * y - lcy : y; }
            float x2 = ox + num(), y2 = oy + num(), x3 = ox + num(), y3 = oy + num(), bx = x, by = y;
            if (!ok) break;
            for (int i = 1; i <= 16; i++) { float t = i / 16.f, u = 1 - t; to(u * u * u * bx + 3 * u * u * t * x1 + 3 * u * t * t * x2 + t * t * t * x3, u * u * u * by + 3 * u * u * t * y1 + 3 * u * t * t * y2 + t * t * t * y3); }
            lcx = x2; lcy = y2;
            break;
        }
        case 'Q': case 'T': {
            float x1, y1;
            if ((cmd & ~32) == 'Q') { x1 = ox + num(); y1 = oy + num(); }
            else { bool c = prev == 'Q' || prev == 'T'; x1 = c ? 2 * x - lcx : x; y1 = c ? 2 * y - lcy : y; }
            float x2 = ox + num(), y2 = oy + num(), bx = x, by = y;
            if (!ok) break;
            for (int i = 1; i <= 12; i++) { float t = i / 12.f, u = 1 - t; to(u * u * bx + 2 * u * t * x1 + t * t * x2, u * u * by + 2 * u * t * y1 + t * t * y2); }
            lcx = x1; lcy = y1;
            break;
        }
        case 'A': {
            float rx = num(), ry = num(), rot = num(); bool lg = flag(), sw = flag(); float ex = ox + num(), ey = oy + num();
            if (!ok) break;
            if (!P) start();
            path_arc(*P, x, y, rx, ry, rot, lg, sw, ex, ey);
            x = ex; y = ey;
            break;
        }
        default: ok = false;
        }
        prev = (char)(cmd & ~32);
    }
}

// A small sign for the lower right corner, or a line through the whole icon.
static const char* const SIGNS[][2] = {{"plus", "M18 14.2V21.8M14.2 18H21.8"}, {"minus", "M14.2 18H21.8"}, {"x", "M15.3 15.3L20.7 20.7M20.7 15.3L15.3 20.7"}, {"check", "M14 18.4L16.8 21.2L22 15.4"},
    {"alert", "M18 13.8V18.6M18 21.5H18.1"}, {"up", "M18 22V14.4M14.8 17.4L18 14.2L21.2 17.4"}, {"down", "M18 14V21.6M14.8 18.6L18 21.8L21.2 18.6"}, {"clock", "M18 22.6A4.4 4.4 0 1 0 18 13.8A4.4 4.4 0 1 0 18 22.6M18 15.8V18.3L19.7 19.4"}, {"off", "M3 3L21 21"}};
// "folder+plus" is made the first time it is asked for, from any icon and any sign.
static int icon_find(const char* name) {
    if (!name || !*name) return -1;
    auto& S = icons();
    auto it = S.byName.find(name);
    if (it != S.byName.end()) return it->second;
    const char* p = strrchr(name, '+');
    if (!p || S.defs.size() >= 0xFFFFFF || !S.byName.count(std::string(name, p))) return -1;
    for (auto& s : SIGNS) if (!strcmp(p + 1, s[0])) {
        S.defs.push_back({name, std::string("@") + name, {}, false, ++S.rev});
        return S.byName[name] = (int)S.defs.size() - 1;
    }
    return -1;
}
// The base without the part around the sign, then the sign.
static void icon_join(IconDef& d) {
    const size_t plus = d.path.rfind('+');
    const int at = plus == std::string::npos ? -1 : icon_find(d.path.substr(1, plus - 1).c_str());
    d.parsed = true;
    if (at < 0 || &icons().defs[(size_t)at] == &d) return;
    IconDef& base = icons().defs[(size_t)at];
    if (!base.parsed) { if (base.path[0] == '@') icon_join(base); else icon_parse(base); }
    const std::string sign = d.path.substr(plus + 1);
    const bool off = sign == "off";
    auto hidden = [&](float x, float y) { return off ? fabsf(x - y) < 3.4f && x + y > 3 && x + y < 45 : (x - 18) * (x - 18) + (y - 18) * (y - 18) < 39; };
    std::vector<std::vector<float>> made;
    for (auto& p : base.polys) {
        bool open = false;
        auto add = [&](float x, float y) { if (hidden(x, y)) { open = false; return; } if (!open) { made.emplace_back(); open = true; } auto& q = made.back(); q.push_back(x); q.push_back(y); };
        add(p[0], p[1]);
        for (size_t i = 2; i + 1 < p.size(); i += 2) {
            const float x = p[i - 2], y = p[i - 1], dx = p[i] - x, dy = p[i + 1] - y;
            const int n = std::max(1, (int)ceilf(sqrtf(dx * dx + dy * dy) * 4));
            for (int k = 1; k <= n; k++) add(x + dx * k / n, y + dy * k / n);
        }
    }
    IconDef s;
    for (auto& q : SIGNS) if (sign == q[0]) s.path = q[1];
    icon_parse(s);
    for (auto& p : s.polys) made.push_back(p);
    d.polys = made;
}

bool has_icon(const char* name) { return icon_find(name) >= 0; }

void icon(const char* name, float cx, float cy, float size, Col c) {
    if (!name || !*name || c.a * g->alpha < .003f) return;
    auto& S = icons();
    const int at = icon_find(name);
    if (at < 0) return;
    IconDef& d = S.defs[(size_t)at];
    float px = floorf(size * g->scale + .5f);
    if (!(px >= 1 && px <= 512)) return;
    const int stroke = (int)(clampf(M(MG_METRIC_ICON_STROKE), .2f, 6) * 10 + .5f);
    u64 key = (0xFFull << 56) | ((u64)(d.rev & 0x3FF) << 46) | ((u64)stroke << 40) | ((u64)at << 16) | (u64)px;
    auto gi = fs->glyphs.find(key);
    if (gi == fs->glyphs.end()) {
        if (!d.parsed) { if (d.path[0] == '@') icon_join(d); else icon_parse(d); }
        int n = (int)px + 2, ax, ay;
        if (!atlas_alloc(n, n, ax, ay)) return;
        float s = px / 24.f, half = std::max(.55f, stroke / 10.f * s * .5f);
        for (int yy = 0; yy < n; yy++)
            for (int xx = 0; xx < n; xx++) {
                float X = xx - .5f, Y = yy - .5f, best = 1e9f;
                for (auto& P : d.polys)
                    for (size_t i = 0; i + 3 < P.size(); i += 2) {
                        float x0 = P[i] * s, y0 = P[i + 1] * s, dx = P[i + 2] * s - x0, dy = P[i + 3] * s - y0;
                        float l = dx * dx + dy * dy, t = l > 0 ? clampf(((X - x0) * dx + (Y - y0) * dy) / l, 0, 1) : 0;
                        float ex = X - x0 - dx * t, ey = Y - y0 - dy * t;
                        best = std::min(best, ex * ex + ey * ey);
                    }
                g->atlas.px[(size_t)(ay + yy) * Atlas::SIZE + ax + xx] = (u8)(clampf(half - sqrtf(best) + .5f, 0, 1) * 255.f + .5f);
            }
        gi = fs->glyphs.emplace(key, Glyph{-1, -1, (float)n, (float)n, (float)ax, (float)ay}).first;
    }
    const Glyph& gl = gi->second;
    if (Inst* i = push(K_GLYPH, {cx - size, cy - size, size * 2, size * 2}, c)) {
        i->rect[0] = floorf(cx * g->scale - px * .5f + .5f) + gl.ox;
        i->rect[1] = floorf(cy * g->scale - px * .5f + .5f) + gl.oy;
        i->rect[2] = gl.w; i->rect[3] = gl.h;
        i->uv[0] = gl.u; i->uv[1] = gl.v; i->uv[2] = gl.u + gl.w; i->uv[3] = gl.v + gl.h;
    }
}

// ---- primitives -----------------------------------------------------------------

static u32 pack(Col c) {
    auto q = [](float v) { return (u32)(clampf(v, 0, 1) * 255.f + .5f); };
    return q(c.r) | (q(c.g) << 8) | (q(c.b) << 16) | (q(c.a * g->alpha) << 24);
}

u32 pack_color(Col c) { return pack(c); }
static u32 pack_raw(Col c) { float a = g->alpha; g->alpha = 1; u32 v = pack(c); g->alpha = a; return v; } // ignores the global fade

// Anything drawn in the accent color glows by itself, so controls need no extra code for bloom.
static u32 glow_of(Kind k, Col c) {
    if (g->bloom <= 0 || c.a <= 0) return 0;
    float e = 0;
    if (g->emit >= 0) e = k == K_BLUR || k == K_SHADOW || k == K_GLASS || k == K_RIM || k == K_MASK ? 0.f : g->emit;
    else if (k >= K_AURORA && k <= K_CUSTOM) e = 1;
    else if (k == K_RECT || k == K_LINE || k == K_ARC || k == K_GLYPH) {
        auto far = [](Col a, Col b) { return fabsf(a.r - b.r) + fabsf(a.g - b.g) + fabsf(a.b - b.b); };
        Col a = T(MG_COL_ACCENT), b = T(MG_COL_ACCENT2);
        e = clampf(1 - std::min(far(c, a), far(c, b)) * 3, 0, 1);
        if (k == K_GLYPH) e = far(T(MG_COL_TEXT), b) < .5f ? 0.f : e * .6f;
    }
    if (e > 0) g->emitted = true;
    return (u32)(e * 255 + .5f) << 8;
}

// The returned pointer is only valid until the next push.
static Inst* push_tex(Kind k, const Rect& r, Col c0, unsigned tex, float grow, int fx = 0) {
    if (!std::isfinite(r.x + r.y + r.w + r.h)) return nullptr;
    DrawList& d = *g->dl;
    const Rect& cl = g->clips.back();
    if (r.x - grow > cl.r() || r.r() + grow < cl.x || r.y - grow > cl.b() || r.b() + grow < cl.y || cl.w <= 0 || cl.h <= 0) return nullptr;
    if (d.cmds.empty()) d.cmds.push_back({(int)d.v.size(), 0, false});
    Cmd& b = d.cmds.back();
    if ((tex && b.tex && b.tex != tex) || (!same_fx(b.fx, fx) && (b.fx || b.start < (int)d.v.size()))) d.cmds.push_back({(int)d.v.size(), tex, false, fx});
    else { if (tex) b.tex = tex; if (fx) b.fx = fx; }
    d.v.emplace_back();
    Inst& i = d.v.back();
    memset(&i, 0, sizeof i);
    float s = g->scale;
    i.rect[0] = r.x * s; i.rect[1] = r.y * s; i.rect[2] = r.w * s; i.rect[3] = r.h * s;
    i.clip[0] = cl.x * s; i.clip[1] = cl.y * s; i.clip[2] = cl.r() * s; i.clip[3] = cl.b() * s;
    i.c0 = i.c1 = pack(c0);
    i.corners = C_ALL | glow_of(k, c0) | (k == K_GLYPH || k == K_LINE || std::min(r.w, r.h) < 24 ? 1u << 16 : 0u);
    i.kind = (float)k;
    return &i;
}
Inst* push(Kind k, const Rect& r, Col c0) { return push_tex(k, r, c0, 0, 1); }

Radii take_corners() { Radii r = g->corners; g->corners.on = false; return r; }

// Radius, four different radii and the continuous curve of a shape.
static void shape(Inst* i, const Rect& r, float radius, int corners = C_ALL) {
    const float half = std::max(0.f, std::min(r.w, r.h) * .5f);
    if (g->shape) {
        const float most = std::min(half, g->shape->most());
        u32 part = 0;
        for (int k = 0; k < 4; k++) part |= (u32)(most > 0 ? std::min(g->shape->v[k], half) / most * 63 + .5f : 0) << k * 6;
        i->soft = (float)part;
        radius = most;
    }
    radius = std::max(0.f, std::min(radius, half));
    i->radius = radius * g->scale;
    // A half circle has to stay one.
    const u32 smooth = radius < half - .75f ? (u32)(clampf(M(MG_METRIC_SMOOTHING), 0, 1) * 127 + .5f) : 0;
    i->corners = (i->corners & ~(15u | 127u << 17)) | (u32)corners | smooth << 17;
}

void rect(const Rect& r, float radius, Col c, int corners) {
    if (c.a <= 0 || r.w <= 0 || r.h <= 0) return;
    if (Inst* i = push(K_RECT, r, c)) shape(i, r, radius, corners);
}
void gradient(const Rect& r, float radius, Col a, Col b, bool vertical, int corners) {
    if (r.w <= 0 || r.h <= 0) return;
    if (Inst* i = push(K_RECT, r, a)) {
        i->c1 = pack(b); shape(i, r, radius, corners);
        i->uv[vertical ? 1 : 0] = 1;
    }
}
void panel(const Rect& r, float radius, Col fill, Col edge, int corners) {
    if (r.w <= 0 || r.h <= 0) return;
    if (Inst* i = push(K_RECT, r, fill)) {
        shape(i, r, radius, corners); i->c2 = pack(edge);
        const float bw = M(MG_METRIC_BORDER_WIDTH);
        i->border = bw <= 0 ? 0.f : std::max(1.f, floorf(bw * g->scale));
    }
}
void border(const Rect& r, float radius, float t, Col c, int corners) {
    if (c.a <= 0 || r.w <= 0 || r.h <= 0) return;
    if (Inst* i = push(K_RECT, r, c)) {
        i->c0 = i->c1 = 0;
        shape(i, r, radius, corners); i->c2 = pack(c); i->border = t * g->scale;
    }
}
void shadow(const Rect& r, float radius, float blur, Col c, bool hollow) {
    if (c.a <= 0 || blur <= 0) return;
    if (Inst* i = push_tex(K_SHADOW, r, c, 0, blur * 2)) { shape(i, r, radius); i->uv[1] = i->soft; i->soft = blur * g->scale; i->uv[0] = hollow ? 1.f : 0.f; }
}
void line(float x1, float y1, float x2, float y2, float t, Col c) {
    float h = t * .5f;
    if (Inst* i = push(K_LINE, {std::min(x1, x2) - h, std::min(y1, y2) - h, fabsf(x2 - x1) + t, fabsf(y2 - y1) + t}, c)) {
        i->uv[0] = x1 * g->scale; i->uv[1] = y1 * g->scale; i->uv[2] = x2 * g->scale; i->uv[3] = y2 * g->scale;
        i->radius = h * g->scale;
    }
}
void circle(float x, float y, float r, Col c) { rect({x - r, y - r, r * 2, r * 2}, r, c); }
void figure(const Rect& r, int points, float inner, Col a, Col b, float angle, float round, float t, Col edge, float soft) {
    if (r.w <= 0 || r.h <= 0) return;
    Rect q = r;
    if (points > 2) { // a triangle does not fill the circle around it: the circle gets larger, so the box is full
        points = std::min(points, 24);
        float x = 0, up = 1, down = 0;
        const float in = inner >= 1 ? cosf(PI / (float)points) : clampf(inner, .05f, 1);
        for (int k = 0; k < points * 2; k++) { const float w = PI * (float)k / (float)points, l = k % 2 ? in : 1.f; x = std::max(x, fabsf(sinf(w)) * l); down = std::max(down, -cosf(w) * l); }
        const float w = r.w / x, h = 2 * r.h / (up + down);
        q = {r.cx() - w * .5f, r.y, w, h};
        inner = in;
    }
    if (Inst* i = push_tex(K_FIGURE, q, a, 0, 1 + soft * 2)) {
        i->c1 = pack(b); i->c2 = pack(edge);
        i->uv[0] = (float)points; i->uv[1] = points == FIG_ELLIPSE && inner >= 1 ? 1 : clampf(inner, .02f, 1); i->uv[2] = angle / 360 - floorf(angle / 360);
        i->radius = std::max(0.f, round) * g->scale; i->border = std::max(0.f, t) * g->scale; i->soft = std::max(0.f, soft) * g->scale;
    }
}
void arc(float x, float y, float r, float t, float a0, float a1, Col c0, Col c1) {
    float o = r + t;
    if (Inst* i = push(K_ARC, {x - o, y - o, o * 2, o * 2}, c0)) {
        i->c1 = pack(c1); i->uv[0] = a0; i->uv[1] = a1; i->radius = r * g->scale; i->border = t * .5f * g->scale;
    }
}
void blur_behind() { g->dl->cmds.push_back({(int)g->dl->v.size(), 0, true}); }
void blur_rect(const Rect& r, float radius, Col tint, int corners) {
    if (Inst* i = push(K_BLUR, r, tint)) { i->c0 = pack_raw(tint); i->c1 = pack({0, 0, 0, 1}); shape(i, r, radius, corners); }
}

// ---- liquid glass -----------------------------------------------------------------

static float light_angle(const Rect& r) {
    float a = M(MG_METRIC_GLASS_LIGHT) / 360;
    if (a < 0) a = g->mx > -FAR_AWAY * .5f ? atan2f(g->my - r.cy(), g->mx - r.cx()) / (2 * PI) + 1 : .65f;
    return a - floorf(a);
}
static void glass_set(Inst* i, const Rect& r, float radius, Col tint, const Pane& how) {
    i->c0 = pack_raw(tint);
    i->c1 = pack({clampf(M(MG_METRIC_GLASS_REFRACTION), 0, 1), clampf(M(MG_METRIC_GLASS_DISPERSION), 0, 1), clampf(M(MG_METRIC_GLASS_HIGHLIGHT), 0, 1), how.amount});
    i->c2 = pack({clampf(M(MG_METRIC_GLASS_BLUR) * how.blur, 0, 1), clampf(M(MG_METRIC_GLASS_DEPTH) * g->scale / 128, .01f, 1), light_angle(r), clampf(how.press, 0, 1)});
    shape(i, r, radius);
    if (how.press > 0) { i->uv[0] = g->mx * g->scale; i->uv[1] = g->my * g->scale; }
}
Inst glass_inst(const Rect& r, float radius, Col tint, Pane how) {
    size_t n = g->dl->v.size();
    Inst q;
    memset(&q, 0, sizeof q);
    if (Inst* i = push(K_GLASS, r, tint)) { glass_set(i, r, radius, tint, how); q = *i; g->dl->v.resize(n); }
    return q;
}
// The picture behind is taken again only when something was drawn there since the last time.
void backdrop(const Rect& r) {
    DrawList& d = *g->dl;
    size_t c = d.cmds.size();
    while (c > 0 && !d.cmds[c - 1].blur) c--;
    bool fresh = c > 0;
    const float s = g->scale;
    for (size_t i = fresh ? (size_t)d.cmds[c - 1].start : 0; fresh && i < d.v.size(); i++) {
        const Inst& q = d.v[i];
        const float grow = (int)q.kind == K_SHADOW ? 0.f : 1.f;
        if (q.rect[0] - grow < r.r() * s && q.rect[0] + q.rect[2] + grow > r.x * s && q.rect[1] - grow < r.b() * s && q.rect[1] + q.rect[3] + grow > r.y * s) fresh = false;
    }
    if (!fresh) blur_behind();
}
void glass(const Rect& r, float radius, Col tint, Pane how, const Rect* with, float blend) {
    if (r.w <= 0 || r.h <= 0 || how.amount <= 0) return;
    Rect all = r;
    if (with) { all.x = std::min(r.x, with->x); all.y = std::min(r.y, with->y); all.w = std::max(r.r(), with->r()) - all.x; all.h = std::max(r.b(), with->b()) - all.y; }
    backdrop(all);
    if (Inst* i = push(K_GLASS, all, tint)) {
        glass_set(i, r, radius, tint, how);
        const float s = g->scale;
        i->rect[0] = r.x * s; i->rect[1] = r.y * s; i->rect[2] = r.w * s; i->rect[3] = r.h * s;
        if (with) { i->uv[0] = with->x * s; i->uv[1] = with->y * s; i->uv[2] = with->w * s; i->uv[3] = with->h * s; i->border = std::max(1.f, blend * s); }
    }
}
void rim(const Rect& r, float radius, float strength) {
    if (strength <= 0 || r.w <= 0 || r.h <= 0) return;
    if (Inst* i = push(K_RIM, r, {1, 1, 1, clampf(strength, 0, 1)})) {
        i->c2 = pack({0, clampf(M(MG_METRIC_GLASS_DEPTH) * g->scale / 128, .01f, 1), light_angle(r), 1});
        shape(i, r, radius);
    }
}
void mask(const Rect& r, float radius) { if (Inst* i = push(K_MASK, r, {1, 1, 1, 1})) shape(i, r, radius); }

void clip_push(const Rect& r) { g->clips.push_back(intersect(r, g->clips.back())); }
void clip_pop() { if (g->clips.size() > 1) g->clips.pop_back(); }

// ---- effects ---------------------------------------------------------------------
// Positions are pure functions of time, so there is no particle state to keep.

static float rnd(int i, int k) {
    u32 h = (u32)i * 374761393u + (u32)k * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return ((h ^ (h >> 16)) & 0xFFFFFF) / 16777216.f;
}
static float wrapf(float v) { return v - floorf(v); }

void effect(const char* name, const Rect& r, float radius, float op) {
    if (!name || !*name || !strcmp(name, "none") || op <= 0 || r.w <= 0 || r.h <= 0) return;
    g->effects = true;
    float t = g->animOn ? g->time : 0;
    Col acc = T(MG_COL_ACCENT2), txt = T(MG_COL_TEXT);
    int kind = !strcmp(name, "aurora") ? K_AURORA : !strcmp(name, "silk") ? K_SILK : !strcmp(name, "eclipse") ? K_ECLIPSE
             : !strcmp(name, "waves") ? K_WAVES : !strcmp(name, "grid") ? K_GRID : !strcmp(name, "nebula") ? K_NEBULA : !strcmp(name, "flow") ? K_FLOW : 0;
    int fx = 0, part = 0;
    if (!kind) for (size_t i = 0; i < g->customFx.size(); i++) if (g->customFx[i] == name) { kind = K_CUSTOM; fx = (int)i + 1; }
    if (const int b = kind ? -1 : mg_background_find(name); b >= 0 && MG_BACKGROUNDS[b].pack >= 0) { // after those of the program, which may have one with the same name
        static_assert(MG_PACK_COUNT <= sizeof g->packs, "more packs than places for them");
        const int pack = MG_BACKGROUNDS[b].pack;
        if (!g->packs[pack]) g->packs[pack] = !g->rd || g->rd->effect(FX_PACK - 1 + pack, mg_pack_source(pack).c_str(), g_error) ? 1 : -1;
        kind = g->packs[pack] > 0 ? K_CUSTOM : K_AURORA;
        if (kind == K_CUSTOM) { fx = FX_PACK + pack; part = mg_background_part(b); }
    }
    if (kind) {
        if (Inst* i = push_tex((Kind)kind, r, fade(T(MG_COL_BACKGROUND), op), 0, 1, fx)) {
            i->c1 = pack(fade(T(MG_COL_BACKGROUND2), op)); i->c2 = pack(fade(acc, op));
            shape(i, r, radius); i->soft = 0; i->uv[0] = t; i->uv[1] = (g->mx - r.x) / r.h; i->uv[2] = (g->my - r.y) / r.h; i->uv[3] = (float)part;
            if (kind == K_CUSTOM) { // what it can react to
                auto part8 = [](u32& c, float v) { c = (c & 0xFFFFFF) | (u32)(clampf(v, 0, 1) * 255 + .5f) << 24; };
                part8(i->c1, g->feel.music); part8(i->c2, g->feel.hit); i->border = g->feel.pushX; i->soft = g->feel.pushY;
            }
        }
        return;
    }
    clip_push(r);
    float area = r.w * r.h;
    if (!strcmp(name, "stars")) {
        int n = std::min(160, (int)(area / 7000));
        for (int i = 0; i < n; i++) {
            float x = r.x + rnd(i, 1) * r.w, y = r.y + wrapf(rnd(i, 2) - t * .004f * (1 + rnd(i, 3))) * r.h;
            float a = .25f + .75f * (.5f + .5f * sinf(t * (.5f + rnd(i, 4) * 1.6f) + rnd(i, 5) * 6.28f));
            circle(x, y, .6f + rnd(i, 6) * .9f, fade(mix(txt, acc, rnd(i, 7)), a * op * .7f));
        }
    } else if (!strcmp(name, "particles")) {
        int n = std::min(64, std::max(10, (int)(area / 11000)));
        std::vector<std::pair<float, float>> p((size_t)n);
        for (int i = 0; i < n; i++) {
            float vx = (rnd(i, 1) - .5f) * .05f, vy = (rnd(i, 2) - .5f) * .05f;
            p[(size_t)i] = {r.x - 20 + wrapf(rnd(i, 3) + vx * t) * (r.w + 40), r.y - 20 + wrapf(rnd(i, 4) + vy * t) * (r.h + 40)};
        }
        float reach = 105;
        for (size_t i = 0; i < p.size(); i++)
            for (size_t j = i + 1; j < p.size(); j++) {
                float dx = p[i].first - p[j].first, dy = p[i].second - p[j].second, d = dx * dx + dy * dy;
                if (d < reach * reach) line(p[i].first, p[i].second, p[j].first, p[j].second, 1, fade(acc, op * .3f * (1 - sqrtf(d) / reach)));
            }
        for (auto& q : p) circle(q.first, q.second, 1.5f, fade(acc, op * .75f));
    } else if (!strcmp(name, "snow")) {
        int n = std::min(180, (int)(area / 5000));
        for (int i = 0; i < n; i++) {
            float z = .35f + rnd(i, 1) * .65f;
            float x = r.x + wrapf(rnd(i, 2) + sinf(t * .4f + rnd(i, 3) * 6.28f) * .012f + t * .006f * z) * r.w;
            float y = r.y - 6 + wrapf(rnd(i, 4) + t * .045f * z) * (r.h + 12);
            circle(x, y, .7f + z * 1.5f, fade(mix(txt, hex(0xFFFFFFFF), .6f), op * z * .6f));
        }
    } else if (!strcmp(name, "rain")) {
        int n = std::min(220, (int)(area / 4200));
        for (int i = 0; i < n; i++) {
            float z = .3f + rnd(i, 1) * .7f, len = 10 + 22 * z, p = wrapf(rnd(i, 2) + t * (.55f + .75f * z));
            float x = r.x + rnd(i, 3) * (r.w + 60) - p * 50, y = r.y - len + p * (r.h + len * 2);
            line(x, y - len, x - len * .09f, y, .6f + .7f * z, fade(mix(txt, acc, .55f), op * z * .3f));
        }
    } else if (!strcmp(name, "fireflies")) {
        int n = std::min(46, std::max(8, (int)(area / 16000)));
        for (int i = 0; i < n; i++) {
            float a = t * (.12f + .2f * rnd(i, 1)) + rnd(i, 2) * 6.28f, x = r.x + (rnd(i, 3) + .05f * cosf(a * 1.7f)) * r.w, y = r.y + (rnd(i, 4) + .07f * sinf(a * 2.3f)) * r.h;
            float v = .5f + .5f * sinf(t * (.7f + rnd(i, 5)) + rnd(i, 6) * 6.28f);
            v *= v;
            shadow({x - 1.5f, y - 1.5f, 3, 3}, 1.5f, 9, fade(acc, op * v * .55f));
            circle(x, y, 1.2f + rnd(i, 7), fade(mix(acc, hex(0xFFFFFFFF), .3f * v), op * (.15f + .85f * v)));
        }
    } else if (!strcmp(name, "confetti")) {
        const Col cs[4] = {T(MG_COL_ACCENT), acc, T(MG_COL_SUCCESS), T(MG_COL_WARNING)};
        int n = std::min(120, (int)(area / 7000));
        for (int i = 0; i < n; i++) {
            float z = .5f + .5f * rnd(i, 1), x = r.x + wrapf(rnd(i, 2) + sinf(t * .7f + i) * .015f) * r.w, y = r.y - 10 + wrapf(rnd(i, 3) + t * .09f * z) * (r.h + 20);
            float s = t * (1.5f + 3 * rnd(i, 4)) + i, len = 3.2f * z, dx = cosf(s) * len, dy = sinf(s * .8f) * len;
            line(x - dx, y - dy, x + dx, y + dy, 3 * z, fade(cs[i % 4], op * .8f));
        }
    } else if (!strcmp(name, "lights")) {
        float seg = 190, y0 = r.y + 3;
        int spans = std::max(1, (int)(r.w / seg + .5f));
        seg = r.w / spans;
        auto wire = [&](float u) { float k = wrapf(u) * 2 - 1; return y0 + 16 * (1 - k * k); };
        int steps = spans * 14;
        for (int i = 0; i < steps; i++) {
            float a = (float)i / steps * spans, b = (float)(i + 1) / steps * spans;
            line(r.x + a * seg, wire(a), r.x + b * seg, wire(std::min(b, floorf(a) + .9999f)), 1, fade(txt, op * .35f));
        }
        for (int i = 0; i < spans * 4; i++) {
            float u = (i + .5f) / 4, x = r.x + u * seg, y = wire(u) + 5;
            float a = .45f + .55f * (.5f + .5f * sinf(t * 1.7f + i * 1.9f));
            Col c = i % 3 == 0 ? acc : i % 3 == 1 ? T(MG_COL_ACCENT) : hex(0xFFE2B0FF);
            shadow({x - 3, y - 3, 6, 8}, 3, 9, fade(c, a * op * .9f));
            float em = g->emit;
            g->emit = a;
            rect({x - 2, y - 3.5f, 4, 7}, 2, fade(mix(c, hex(0xFFFFFFFF), .35f), op * (.4f + .6f * a)));
            g->emit = em;
        }
    }
    clip_pop();
}

} // namespace mg

using namespace mg;
extern "C" {
int mg_font(const char* r, const char* b) { return g && font_replace(r, b); }
int mg_font_code(const char* p) { return g && font_code(p); }
int mg_font_fallback(const char* p) { return g && font_add_fallback(p); }
void mg_icon_register(const char* name, const char* path) {
    if (!name || !*name || !path) return;
    auto& S = icons();
    auto it = S.byName.find(name);
    if (it == S.byName.end()) {
        if (S.defs.size() >= 0xFFFFFF) return;
        S.byName[name] = (int)S.defs.size();
        S.defs.push_back({name, path, {}, false, ++S.rev});
    } else if (S.defs[(size_t)it->second].path != path) {
        S.defs[(size_t)it->second] = {name, path, {}, false, ++S.rev};
    }
}
int mg_icon_count(void) { return (int)icons().defs.size(); }
const char* mg_icon_name(int i) { return i >= 0 && i < mg_icon_count() ? icons().defs[(size_t)i].name.c_str() : ""; }
void mg_image(unsigned tex, float w, float h) {
    if (!g || g->lay.empty()) return;
    Rect r = alloc(w, h);
    if (Inst* i = push_tex(K_IMAGE, r, hex(0xFFFFFFFF), tex, 1)) { Radii q = take_corners(); Shape use(q); shape(i, r, M(MG_METRIC_FIELD_RADIUS)); }
}
void mg_draw_rect(float x, float y, float w, float h, float r, mg_color_t c) { if (g && g->dl) { Radii q = take_corners(); Shape use(q); rect({x, y, w, h}, r, hex(c)); } }
void mg_draw_gradient(float x, float y, float w, float h, float r, mg_color_t a, mg_color_t b, int v) { if (g && g->dl) { Radii q = take_corners(); Shape use(q); gradient({x, y, w, h}, r, hex(a), hex(b), v != 0); } }
void mg_draw_border(float x, float y, float w, float h, float r, float t, mg_color_t c) { if (g && g->dl) { Radii q = take_corners(); Shape use(q); border({x, y, w, h}, r, t, hex(c)); } }
void mg_draw_shadow(float x, float y, float w, float h, float r, float b, mg_color_t c) { if (g && g->dl) { Radii q = take_corners(); Shape use(q); shadow({x, y, w, h}, r, b, hex(c)); } }
void mg_draw_line(float a, float b, float c, float d, float t, mg_color_t col) { if (g && g->dl) line(a, b, c, d, t, hex(col)); }
void mg_draw_figure(float x, float y, float w, float h, int points, float inner, float round, mg_color_t c, mg_color_t c2, float degrees, float t, mg_color_t e) { if (g && g->dl && std::isfinite(x + y + w + h + inner + round + degrees + t)) figure({x, y, w, h}, std::max(0, points), inner, hex(c), hex(c2), degrees, round, t, hex(e)); }
void mg_draw_circle(float x, float y, float r, mg_color_t c) { if (g && g->dl) circle(x, y, r, hex(c)); }
void mg_draw_text(float x, float y, float s, int b, mg_color_t c, const char* t) { if (g && g->dl) text(x, y + s * .6f, s, b != 0, hex(c), t); }
void mg_draw_glass(float x, float y, float w, float h, float r, mg_color_t c) { if (g && g->dl) { Radii q = take_corners(); Shape use(q); glass({x, y, w, h}, r, hex(c), {1, .15f, 0}); } }
void mg_draw_glass_pair(const float* a, const float* b, float r, float blend, mg_color_t c) {
    if (!g || !g->dl || !a || !b) return;
    Rect other{b[0], b[1], b[2], b[3]};
    glass({a[0], a[1], a[2], a[3]}, r, hex(c), {1, .15f, 0}, &other, blend);
}
void mg_draw_rim(float x, float y, float w, float h, float r, float strength) { if (g && g->dl) { Radii q = take_corners(); Shape use(q); rim({x, y, w, h}, r, strength); } }
float mg_text_width(const char* t, float s, int b) { return g ? text_w(t, nullptr, s, b != 0) : 0; }
void mg_draw_icon(float x, float y, float s, mg_color_t c, const char* n) { if (g && g->dl) icon(n, x + s * .5f, y + s * .5f, s, hex(c)); }
}
