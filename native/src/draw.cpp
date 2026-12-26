// Text, icons, primitives and decorative effects. Everything ends up as an Inst.
#include "internal.h"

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
    if (!path) return nullptr;
#if defined(_WIN32)
    FILE* fp = nullptr;
    if (fopen_s(&fp, path, "rb")) fp = nullptr;
#else
    FILE* fp = fopen(path, "rb");
#endif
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
    if (!s) return 0;
    if (!e) e = s + strlen(s);
    float w = 0;
    while (s < e) {
        int cp = utf8(s, e);
        if (cp != '\n' && cp != '\r') w += cp == '\t' ? char_info(bold, ' ').adv * 4 : char_info(bold, (u32)cp).adv;
    }
    return w * size;
}

float text(float x, float cy, float size, int bold, Col c, const char* s, const char* e) {
    if (!s) return 0;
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

bool has_icon(const char* name) { return name && *name && icons().byName.count(name); }

void icon(const char* name, float cx, float cy, float size, Col c) {
    if (!name || !*name || c.a * g->alpha < .003f) return;
    auto& S = icons();
    auto it = S.byName.find(name);
    if (it == S.byName.end()) return;
    IconDef& d = S.defs[(size_t)it->second];
    float px = floorf(size * g->scale + .5f);
    if (px < 1 || px > 512) return;
    u64 key = (0xFFull << 56) | ((u64)(d.rev & 0xFFFF) << 40) | ((u64)it->second << 16) | (u64)px;
    auto gi = fs->glyphs.find(key);
    if (gi == fs->glyphs.end()) {
        if (!d.parsed) icon_parse(d);
        int n = (int)px + 2, ax, ay;
        if (!atlas_alloc(n, n, ax, ay)) return;
        float s = px / 24.f, half = std::max(.55f, 1.8f * s * .5f);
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
    if (g->emit >= 0) e = k == K_BLUR || k == K_SHADOW ? 0.f : g->emit;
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
    DrawList& d = *g->dl;
    const Rect& cl = g->clips.back();
    if (r.x - grow > cl.r() || r.r() + grow < cl.x || r.y - grow > cl.b() || r.b() + grow < cl.y || cl.w <= 0 || cl.h <= 0) return nullptr;
    if (d.cmds.empty()) d.cmds.push_back({(int)d.v.size(), 0, false});
    Cmd& b = d.cmds.back();
    if ((tex && b.tex && b.tex != tex) || (fx && b.fx && b.fx != fx)) d.cmds.push_back({(int)d.v.size(), tex, false, fx});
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

static void round_only(Inst* i, int corners) { i->corners = (i->corners & ~15u) | (u32)corners; }
static float rad(const Rect& r, float radius) { return std::max(0.f, std::min(radius, std::min(r.w, r.h) * .5f)) * g->scale; }

void rect(const Rect& r, float radius, Col c, int corners) {
    if (c.a <= 0 || r.w <= 0 || r.h <= 0) return;
    if (Inst* i = push(K_RECT, r, c)) { i->radius = rad(r, radius); round_only(i, corners); }
}
void gradient(const Rect& r, float radius, Col a, Col b, bool vertical, int corners) {
    if (r.w <= 0 || r.h <= 0) return;
    if (Inst* i = push(K_RECT, r, a)) {
        i->c1 = pack(b); i->radius = rad(r, radius); round_only(i, corners);
        i->uv[vertical ? 1 : 0] = 1;
    }
}
void panel(const Rect& r, float radius, Col fill, Col edge, int corners) {
    if (r.w <= 0 || r.h <= 0) return;
    if (Inst* i = push(K_RECT, r, fill)) {
        i->radius = rad(r, radius); round_only(i, corners); i->c2 = pack(edge);
        i->border = std::max(1.f, floorf(g->scale));
    }
}
void border(const Rect& r, float radius, float t, Col c, int corners) {
    if (c.a <= 0 || r.w <= 0 || r.h <= 0) return;
    if (Inst* i = push(K_RECT, r, c)) {
        i->c0 = i->c1 = 0;
        i->radius = rad(r, radius); round_only(i, corners); i->c2 = pack(c); i->border = t * g->scale;
    }
}
void shadow(const Rect& r, float radius, float blur, Col c, bool hollow) {
    if (c.a <= 0 || blur <= 0) return;
    if (Inst* i = push_tex(K_SHADOW, r, c, 0, blur * 2)) { i->radius = rad(r, radius); i->soft = blur * g->scale; i->uv[0] = hollow ? 1.f : 0.f; }
}
void line(float x1, float y1, float x2, float y2, float t, Col c) {
    float h = t * .5f;
    if (Inst* i = push(K_LINE, {std::min(x1, x2) - h, std::min(y1, y2) - h, fabsf(x2 - x1) + t, fabsf(y2 - y1) + t}, c)) {
        i->uv[0] = x1 * g->scale; i->uv[1] = y1 * g->scale; i->uv[2] = x2 * g->scale; i->uv[3] = y2 * g->scale;
        i->radius = h * g->scale;
    }
}
void circle(float x, float y, float r, Col c) { rect({x - r, y - r, r * 2, r * 2}, r, c); }
void arc(float x, float y, float r, float t, float a0, float a1, Col c0, Col c1) {
    float o = r + t;
    if (Inst* i = push(K_ARC, {x - o, y - o, o * 2, o * 2}, c0)) {
        i->c1 = pack(c1); i->uv[0] = a0; i->uv[1] = a1; i->radius = r * g->scale; i->border = t * .5f * g->scale;
    }
}
void blur_behind() { g->dl->cmds.push_back({(int)g->dl->v.size(), 0, true}); }
void blur_rect(const Rect& r, float radius, Col tint, int corners) {
    if (Inst* i = push(K_BLUR, r, tint)) { i->c0 = pack_raw(tint); i->c1 = pack({0, 0, 0, 1}); i->radius = rad(r, radius); round_only(i, corners); }
}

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
             : !strcmp(name, "waves") ? K_WAVES : !strcmp(name, "grid") ? K_GRID : !strcmp(name, "nebula") ? K_NEBULA : 0;
    int fx = 0;
    if (!kind) for (size_t i = 0; i < g->customFx.size(); i++) if (g->customFx[i] == name) { kind = K_CUSTOM; fx = (int)i + 1; }
    if (kind) {
        if (Inst* i = push_tex((Kind)kind, r, fade(T(MG_COL_BACKGROUND), op), 0, 1, fx)) {
            i->c1 = pack(fade(T(MG_COL_BACKGROUND2), op)); i->c2 = pack(fade(acc, op));
            i->radius = rad(r, radius); i->uv[0] = t; i->uv[1] = (g->mx - r.x) / r.h; i->uv[2] = (g->my - r.y) / r.h;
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
    if (Inst* i = push_tex(K_IMAGE, r, hex(0xFFFFFFFF), tex, 1)) i->radius = rad(r, M(MG_METRIC_FIELD_RADIUS));
}
void mg_draw_rect(float x, float y, float w, float h, float r, mg_color_t c) { if (g && g->dl) rect({x, y, w, h}, r, hex(c)); }
void mg_draw_gradient(float x, float y, float w, float h, float r, mg_color_t a, mg_color_t b, int v) { if (g && g->dl) gradient({x, y, w, h}, r, hex(a), hex(b), v != 0); }
void mg_draw_border(float x, float y, float w, float h, float r, float t, mg_color_t c) { if (g && g->dl) border({x, y, w, h}, r, t, hex(c)); }
void mg_draw_shadow(float x, float y, float w, float h, float r, float b, mg_color_t c) { if (g && g->dl) shadow({x, y, w, h}, r, b, hex(c)); }
void mg_draw_line(float a, float b, float c, float d, float t, mg_color_t col) { if (g && g->dl) line(a, b, c, d, t, hex(col)); }
void mg_draw_circle(float x, float y, float r, mg_color_t c) { if (g && g->dl) circle(x, y, r, hex(c)); }
void mg_draw_text(float x, float y, float s, int b, mg_color_t c, const char* t) { if (g && g->dl) text(x, y + s * .6f, s, b != 0, hex(c), t); }
float mg_text_width(const char* t, float s, int b) { return g ? text_w(t, nullptr, s, b != 0) : 0; }
void mg_draw_icon(float x, float y, float s, mg_color_t c, const char* n) { if (g && g->dl) icon(n, x + s * .5f, y + s * .5f, s, hex(c)); }
}
