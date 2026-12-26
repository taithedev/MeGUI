// Screenshots as PNG, without a dependency.
#include "internal.h"

namespace mg {

// Fixed-Huffman deflate with run-length matches: small, dependency-free and good enough for UI captures.
static bool write_png(const char* path, const std::vector<u8>& px, int w, int h) {
    std::vector<u8> raw;
    raw.reserve((size_t)h * (w * 3 + 1));
    for (int y = 0; y < h; y++) {
        raw.push_back(2); // "up" filter
        for (int x = 0; x < w; x++)
            for (int c = 0; c < 3; c++) {
                size_t i = ((size_t)y * w + x) * 4 + c;
                raw.push_back((u8)(px[i] - (y ? px[i - (size_t)w * 4] : 0)));
            }
    }
    std::vector<u8> z = {0x78, 0x01};
    u32 bits = 0; int nb = 0;
    auto put = [&](u32 v, int n) { bits |= v << nb; nb += n; while (nb >= 8) { z.push_back((u8)bits); bits >>= 8; nb -= 8; } };
    auto rev = [&](u32 v, int n) { u32 r = 0; for (int i = 0; i < n; i++) r |= ((v >> i) & 1) << (n - 1 - i); put(r, n); };
    auto sym = [&](int s) { if (s < 144) rev(0x30u + s, 8); else if (s < 256) rev(0x190u + s - 144, 9); else if (s < 280) rev((u32)s - 256, 7); else rev(0xC0u + s - 280, 8); };
    static const int lb[] = {3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258};
    static const int le[] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};
    put(1, 1); put(1, 2);
    for (size_t i = 0; i < raw.size();) {
        size_t n = 0;
        if (i >= 3) while (n < 258 && i + n < raw.size() && raw[i + n] == raw[i + n - 3]) n++;
        if (n >= 3) {
            int k = 28;
            while (lb[k] > (int)n) k--;
            sym(257 + k); put((u32)((int)n - lb[k]), le[k]); rev(2, 5); // distance 3 = one pixel back
            i += n;
        } else sym(raw[i++]);
    }
    sym(256);
    if (nb) put(0, 8 - nb);
    u32 a = 1, b = 0;
    for (u8 c : raw) { a = (a + c) % 65521; b = (b + a) % 65521; }
    for (int s = 24; s >= 0; s -= 8) z.push_back((u8)(((b << 16) | a) >> s));
    u32 table[256];
    for (u32 n = 0; n < 256; n++) { u32 c = n; for (int k = 0; k < 8; k++) c = c & 1 ? 0xEDB88320u ^ (c >> 1) : c >> 1; table[n] = c; }
#if defined(_WIN32)
    FILE* f = nullptr;
    if (fopen_s(&f, path, "wb")) return false;
#else
    FILE* f = fopen(path, "wb");
#endif
    if (!f) return false;
    auto chunk = [&](const char* t, const u8* d, size_t n) {
        std::vector<u8> o;
        auto be = [&](u32 v) { for (int s = 24; s >= 0; s -= 8) o.push_back((u8)(v >> s)); };
        be((u32)n);
        o.insert(o.end(), t, t + 4);
        o.insert(o.end(), d, d + n);
        u32 c = ~0u;
        for (size_t i = 4; i < o.size(); i++) c = table[(c ^ o[i]) & 255] ^ (c >> 8);
        be(~c);
        fwrite(o.data(), 1, o.size(), f);
    };
    fwrite("\x89PNG\r\n\x1a\n", 1, 8, f);
    u8 hd[13] = {(u8)(w >> 24), (u8)(w >> 16), (u8)(w >> 8), (u8)w, (u8)(h >> 24), (u8)(h >> 16), (u8)(h >> 8), (u8)h, 8, 2, 0, 0, 0};
    chunk("IHDR", hd, 13);
    chunk("IDAT", z.data(), z.size());
    chunk("IEND", hd, 0);
    bool ok = !ferror(f);
    return fclose(f) == 0 && ok;
}
bool save_shot() {
    std::vector<u8> px;
    std::string p;
    p.swap(g->shot);
    return g->rd->read(px, g->fbw, g->fbh) && write_png(p.c_str(), px, g->fbw, g->fbh);
}

} // namespace mg

extern "C" int mg_screenshot(const char* path) {
    if (!mg::g || !mg::g->rd || !path || !*path) return 0;
    mg::g->shot = path;
    return 1;
}
