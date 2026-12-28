#include "qr.h"

namespace mg {
namespace {

const int MOST = 20;
const int CHECKS[MOST + 1] = {0, 10, 16, 26, 18, 24, 16, 18, 22, 22, 26, 30, 22, 22, 24, 24, 28, 28, 26, 26, 26}; // check bytes in each block
const int BLOCKS[MOST + 1] = {0, 1, 1, 1, 2, 2, 4, 4, 4, 5, 5, 5, 8, 9, 9, 10, 10, 11, 13, 14, 16};

int room(int v) { // for data and checks, in bytes
    int all = (16 * v + 128) * v + 64;
    if (v > 1) { const int k = v / 7 + 2; all -= (25 * k - 10) * k - 55; if (v > 6) all -= 36; }
    return all / 8;
}
u8 times(u8 a, u8 b) { int z = 0; for (int i = 7; i >= 0; i--) { z = (z << 1) ^ ((z >> 7) * 0x11D); z ^= (b >> i & 1) * a; } return (u8)z; }
} // namespace
std::vector<u8> qr_checks(const std::vector<u8>& data, int n) { // Reed-Solomon
    std::vector<u8> gen((size_t)n), rest((size_t)n);
    gen.back() = 1;
    u8 root = 1;
    for (int i = 0; i < n; i++) {
        for (int k = 0; k < n; k++) { gen[(size_t)k] = times(gen[(size_t)k], root); if (k + 1 < n) gen[(size_t)k] ^= gen[(size_t)k + 1]; }
        root = times(root, 2);
    }
    for (u8 b : data) {
        const u8 f = b ^ rest[0];
        rest.erase(rest.begin()); rest.push_back(0);
        for (int k = 0; k < n; k++) rest[(size_t)k] ^= times(gen[(size_t)k], f);
    }
    return rest;
}
int qr_format(int mask) { // M is 0
    int rest = mask;
    for (int i = 0; i < 10; i++) rest = (rest << 1) ^ ((rest >> 9) * 0x537);
    return (mask << 10 | rest) ^ 0x5412;
}
namespace {
bool flips(int m, int x, int y) {
    switch (m) {
    case 0: return (x + y) % 2 == 0; case 1: return y % 2 == 0; case 2: return x % 3 == 0; case 3: return (x + y) % 3 == 0;
    case 4: return (x / 3 + y / 2) % 2 == 0; case 5: return x * y % 2 + x * y % 3 == 0; case 6: return (x * y % 2 + x * y % 3) % 2 == 0;
    default: return ((x + y) % 2 + x * y % 3) % 2 == 0;
    }
}

struct Maker {
    Qr q;
    std::vector<u8> fixed; // not for data
    void set(int x, int y, bool on) { if (x < 0 || y < 0 || x >= q.n || y >= q.n) return; q.dark[(size_t)(y * q.n + x)] = on; fixed[(size_t)(y * q.n + x)] = 1; }
    void corner(int cx, int cy) { for (int y = -4; y <= 4; y++) for (int x = -4; x <= 4; x++) { const int d = std::max(abs(x), abs(y)); set(cx + x, cy + y, d != 2 && d != 4); } }
    void format(int mask) {
        const int bits = qr_format(mask);
        auto bit = [&](int i) { return (bits >> i & 1) != 0; };
        for (int i = 0; i < 6; i++) set(8, i, bit(i));
        set(8, 7, bit(6)); set(8, 8, bit(7)); set(7, 8, bit(8));
        for (int i = 9; i < 15; i++) set(14 - i, 8, bit(i));
        for (int i = 0; i < 8; i++) set(q.n - 1 - i, 8, bit(i));
        for (int i = 8; i < 15; i++) set(8, q.n - 15 + i, bit(i));
        set(8, q.n - 8, true);
    }
    void frame() {
        const int n = q.n, v = q.version;
        for (int i = 0; i < n; i++) { set(6, i, i % 2 == 0); set(i, 6, i % 2 == 0); }
        corner(3, 3); corner(n - 4, 3); corner(3, n - 4);
        if (v > 1) {
            const int k = v / 7 + 2, step = (v * 8 + k * 3 + 5) / (k * 4 - 4) * 2;
            std::vector<int> at{6};
            for (int p = n - 7; (int)at.size() < k; p -= step) at.insert(at.begin() + 1, p);
            for (int a = 0; a < k; a++) for (int b = 0; b < k; b++) {
                if ((!a && !b) || (!a && b == k - 1) || (a == k - 1 && !b)) continue;
                for (int y = -2; y <= 2; y++) for (int x = -2; x <= 2; x++) set(at[(size_t)a] + x, at[(size_t)b] + y, std::max(abs(x), abs(y)) != 1);
            }
        }
        format(0);
        if (v > 6) {
            int rest = v;
            for (int i = 0; i < 12; i++) rest = (rest << 1) ^ ((rest >> 11) * 0x1F25);
            const int bits = v << 12 | rest;
            for (int i = 0; i < 18; i++) { const bool on = bits >> i & 1; const int a = n - 11 + i % 3, b = i / 3; set(a, b, on); set(b, a, on); }
        }
    }
    void fill(const std::vector<u8>& all) {
        size_t i = 0;
        for (int right = q.n - 1; right >= 1; right -= 2) {
            if (right == 6) right = 5;
            for (int k = 0; k < q.n; k++) for (int j = 0; j < 2; j++) {
                const int x = right - j, y = (right + 1) & 2 ? k : q.n - 1 - k;
                if (fixed[(size_t)(y * q.n + x)] || i >= all.size() * 8) continue;
                q.dark[(size_t)(y * q.n + x)] = all[i >> 3] >> (7 - (i & 7)) & 1;
                i++;
            }
        }
    }
    void flip(int m) { for (int y = 0; y < q.n; y++) for (int x = 0; x < q.n; x++) if (!fixed[(size_t)(y * q.n + x)] && flips(m, x, y)) q.dark[(size_t)(y * q.n + x)] ^= 1; }
    int bad() const { // how hard it is to read
        const int n = q.n;
        int o = 0, dark = 0;
        for (int way = 0; way < 2; way++) for (int a = 0; a < n; a++) {
            auto at = [&](int b) { return b >= 0 && b < n && (way ? q.at(a, b) : q.at(b, a)); };
            int run = 0;
            for (int b = 0; b < n; b++) { if (b && at(b) == at(b - 1)) run++; else run = 1; if (run == 5) o += 3; else if (run > 5) o++; }
            for (int b = -4; b + 7 <= n + 4; b++) if (at(b) && !at(b + 1) && at(b + 2) && at(b + 3) && at(b + 4) && !at(b + 5) && at(b + 6)) { // looks like a corner
                const bool before = !at(b - 1) && !at(b - 2) && !at(b - 3) && !at(b - 4), after = !at(b + 7) && !at(b + 8) && !at(b + 9) && !at(b + 10);
                o += 40 * (before + after);
            }
        }
        for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) { dark += q.at(x, y); if (x && y && q.at(x, y) == q.at(x - 1, y) && q.at(x, y) == q.at(x, y - 1) && q.at(x, y) == q.at(x - 1, y - 1)) o += 3; }
        return o + abs(dark * 20 - n * n * 10) / (n * n) * 10;
    }
};

} // namespace

Qr qr_make(const std::string& text) {
    int v = 1;
    auto fits = [&](int k) { return (int)text.size() * 8 + 4 + (k < 10 ? 8 : 16) <= (room(k) - CHECKS[k] * BLOCKS[k]) * 8; };
    while (v <= MOST && !fits(v)) v++;
    if (v > MOST || text.empty()) return {};
    const int all = room(v), data = all - CHECKS[v] * BLOCKS[v];
    std::vector<u8> bytes;
    int held = 0, bits = 0;
    auto put = [&](int value, int n) { for (int i = n - 1; i >= 0; i--) { held = held << 1 | (value >> i & 1); if (++bits == 8) { bytes.push_back((u8)held); held = bits = 0; } } };
    put(4, 4); put((int)text.size(), v < 10 ? 8 : 16);
    for (char c : text) put((u8)c, 8);
    put(0, std::min(4, data * 8 - (int)bytes.size() * 8 - bits));
    while (bits) put(0, 1);
    for (int i = 0; (int)bytes.size() < data; i++) bytes.push_back(i % 2 ? 0x11 : 0xEC);
    // Cut into blocks, each with its own checks, and mixed: a spot of dirt hits a little of each.
    const int n = BLOCKS[v], small = n - all % n, len = all / n - CHECKS[v];
    std::vector<std::vector<u8>> part, check;
    for (int i = 0, k = 0; i < n; i++) { const int l = len + (i >= small); part.emplace_back(bytes.begin() + k, bytes.begin() + k + l); check.push_back(qr_checks(part.back(), CHECKS[v])); k += l; }
    std::vector<u8> mixed;
    for (int i = 0; i <= len; i++) for (auto& p : part) if (i < (int)p.size()) mixed.push_back(p[(size_t)i]);
    for (int i = 0; i < CHECKS[v]; i++) for (auto& p : check) mixed.push_back(p[(size_t)i]);
    Maker m;
    m.q.version = v; m.q.n = v * 4 + 17;
    m.q.dark.assign((size_t)(m.q.n * m.q.n), 0); m.fixed = m.q.dark;
    m.frame();
    m.fill(mixed);
    int best = 0, least = 1 << 30;
    for (int k = 0; k < 8; k++) { m.flip(k); m.format(k); const int b = m.bad(); if (b < least) { least = b; best = k; } m.flip(k); }
    m.flip(best); m.format(best);
    m.q.mask = best;
    return m.q;
}

} // namespace mg
