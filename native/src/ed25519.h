// Whether a text was signed with the private half of a key (Ed25519, RFC 8032). Only checks: signing happens in tools/license.mjs.
// The arithmetic follows TweetNaCl, which is in the public domain. Everything here is public, so nothing needs constant time.
#pragma once
#include <cstdint>
#include <cstring>
#include <string>

namespace mg {
namespace ed25519 {
typedef int64_t gf[16];
typedef unsigned char byte;
typedef uint64_t u64_;

inline std::string sha512(std::string s) {
    static const u64_ K[80] = {
        0x428a2f98d728ae22, 0x7137449123ef65cd, 0xb5c0fbcfec4d3b2f, 0xe9b5dba58189dbbc, 0x3956c25bf348b538, 0x59f111f1b605d019, 0x923f82a4af194f9b, 0xab1c5ed5da6d8118, 0xd807aa98a3030242, 0x12835b0145706fbe,
        0x243185be4ee4b28c, 0x550c7dc3d5ffb4e2, 0x72be5d74f27b896f, 0x80deb1fe3b1696b1, 0x9bdc06a725c71235, 0xc19bf174cf692694, 0xe49b69c19ef14ad2, 0xefbe4786384f25e3, 0x0fc19dc68b8cd5b5, 0x240ca1cc77ac9c65,
        0x2de92c6f592b0275, 0x4a7484aa6ea6e483, 0x5cb0a9dcbd41fbd4, 0x76f988da831153b5, 0x983e5152ee66dfab, 0xa831c66d2db43210, 0xb00327c898fb213f, 0xbf597fc7beef0ee4, 0xc6e00bf33da88fc2, 0xd5a79147930aa725,
        0x06ca6351e003826f, 0x142929670a0e6e70, 0x27b70a8546d22ffc, 0x2e1b21385c26c926, 0x4d2c6dfc5ac42aed, 0x53380d139d95b3df, 0x650a73548baf63de, 0x766a0abb3c77b2a8, 0x81c2c92e47edaee6, 0x92722c851482353b,
        0xa2bfe8a14cf10364, 0xa81a664bbc423001, 0xc24b8b70d0f89791, 0xc76c51a30654be30, 0xd192e819d6ef5218, 0xd69906245565a910, 0xf40e35855771202a, 0x106aa07032bbd1b8, 0x19a4c116b8d2d0c8, 0x1e376c085141ab53,
        0x2748774cdf8eeb99, 0x34b0bcb5e19b48a8, 0x391c0cb3c5c95a63, 0x4ed8aa4ae3418acb, 0x5b9cca4f7763e373, 0x682e6ff3d6b2b8a3, 0x748f82ee5defb2fc, 0x78a5636f43172f60, 0x84c87814a1f0ab72, 0x8cc702081a6439ec,
        0x90befffa23631e28, 0xa4506cebde82bde9, 0xbef9a3f7b2c67915, 0xc67178f2e372532b, 0xca273eceea26619c, 0xd186b8c721c0c207, 0xeada7dd6cde0eb1e, 0xf57d4f7fee6ed178, 0x06f067aa72176fba, 0x0a637dc5a2c898a6,
        0x113f9804bef90dae, 0x1b710b35131c471b, 0x28db77f523047d84, 0x32caab7b40c72493, 0x3c9ebe0a15c9bebc, 0x431d67c49c100d4c, 0x4cc5d4becb3e42b6, 0x597f299cfc657e2a, 0x5fcb6fab3ad6faec, 0x6c44198c4a475817};
    u64_ h[8] = {0x6a09e667f3bcc908, 0xbb67ae8584caa73b, 0x3c6ef372fe94f82b, 0xa54ff53a5f1d36f1, 0x510e527fade682d1, 0x9b05688c2b3e6c1f, 0x1f83d9abfb41bd6b, 0x5be0cd19137e2179};
    const u64_ bits = (u64_)s.size() * 8;
    s += '\x80';
    while (s.size() % 128 != 112) s += (char)0;
    s.append(8, (char)0); // the length has 16 bytes
    for (int k = 7; k >= 0; k--) s += (char)(bits >> (8 * k));
    auto ror = [](u64_ x, int n) { return x >> n | x << (64 - n); };
    for (size_t at = 0; at < s.size(); at += 128) {
        u64_ w[80], v[8];
        for (int k = 0; k < 16; k++) { w[k] = 0; for (int b = 0; b < 8; b++) w[k] = w[k] << 8 | (byte)s[at + (size_t)(k * 8 + b)]; }
        for (int k = 16; k < 80; k++) w[k] = w[k - 16] + (ror(w[k - 15], 1) ^ ror(w[k - 15], 8) ^ w[k - 15] >> 7) + w[k - 7] + (ror(w[k - 2], 19) ^ ror(w[k - 2], 61) ^ w[k - 2] >> 6);
        memcpy(v, h, sizeof v);
        for (int k = 0; k < 80; k++) {
            const u64_ a = v[7] + (ror(v[4], 14) ^ ror(v[4], 18) ^ ror(v[4], 41)) + ((v[4] & v[5]) ^ (~v[4] & v[6])) + K[k] + w[k];
            const u64_ b = (ror(v[0], 28) ^ ror(v[0], 34) ^ ror(v[0], 39)) + ((v[0] & v[1]) ^ (v[0] & v[2]) ^ (v[1] & v[2]));
            for (int q = 7; q > 0; q--) v[q] = v[q - 1];
            v[4] += a; v[0] = a + b;
        }
        for (int k = 0; k < 8; k++) h[k] += v[k];
    }
    std::string o;
    for (u64_ x : h) for (int k = 7; k >= 0; k--) o += (char)(x >> (8 * k));
    return o;
}

inline const gf& zero() { static const gf v = {0}; return v; }
inline const gf& one() { static const gf v = {1}; return v; }
inline const gf& D() { static const gf v = {0x78a3, 0x1359, 0x4dca, 0x75eb, 0xd8ab, 0x4141, 0x0a4d, 0x0070, 0xe898, 0x7779, 0x4079, 0x8cc7, 0xfe73, 0x2b6f, 0x6cee, 0x5203}; return v; }
inline const gf& D2() { static const gf v = {0xf159, 0x26b2, 0x9b94, 0xebd6, 0xb156, 0x8283, 0x149a, 0x00e0, 0xd130, 0xeef3, 0x80f2, 0x198e, 0xfce7, 0x56df, 0xd9dc, 0x2406}; return v; }
inline const gf& X() { static const gf v = {0xd51a, 0x8f25, 0x2d60, 0xc956, 0xa7b2, 0x9525, 0xc760, 0x692c, 0xdc5c, 0xfdd6, 0xe231, 0xc0a4, 0x53fe, 0xcd6e, 0x36d3, 0x2169}; return v; }
inline const gf& Y() { static const gf v = {0x6658, 0x6666, 0x6666, 0x6666, 0x6666, 0x6666, 0x6666, 0x6666, 0x6666, 0x6666, 0x6666, 0x6666, 0x6666, 0x6666, 0x6666, 0x6666}; return v; }
inline const gf& I() { static const gf v = {0xa0b0, 0x4a0e, 0x1b27, 0xc4ee, 0xe478, 0xad2f, 0x1806, 0x2f43, 0xd7a7, 0x3dfb, 0x0099, 0x2b4d, 0xdf0b, 0x4fc1, 0x2480, 0x2b83}; return v; }

inline void copy(gf r, const gf a) { for (int k = 0; k < 16; k++) r[k] = a[k]; }
inline void carry(gf o) { for (int k = 0; k < 16; k++) { o[k] += (int64_t)1 << 16; const int64_t c = o[k] >> 16; o[(k + 1) * (k < 15)] += c - 1 + 37 * (c - 1) * (k == 15); o[k] -= c * 65536; } }
inline void swap(gf p, gf q, int b) { const int64_t c = ~((int64_t)b - 1); for (int k = 0; k < 16; k++) { const int64_t t = c & (p[k] ^ q[k]); p[k] ^= t; q[k] ^= t; } }
inline void pack(byte* o, const gf n) {
    gf m, t;
    copy(t, n); carry(t); carry(t); carry(t);
    for (int j = 0; j < 2; j++) {
        m[0] = t[0] - 0xffed;
        for (int k = 1; k < 15; k++) { m[k] = t[k] - 0xffff - ((m[k - 1] >> 16) & 1); m[k - 1] &= 0xffff; }
        m[15] = t[15] - 0x7fff - ((m[14] >> 16) & 1);
        const int b = (int)((m[15] >> 16) & 1);
        m[14] &= 0xffff;
        swap(t, m, 1 - b);
    }
    for (int k = 0; k < 16; k++) { o[2 * k] = (byte)(t[k] & 0xff); o[2 * k + 1] = (byte)(t[k] >> 8); }
}
inline void unpack(gf o, const byte* n) { for (int k = 0; k < 16; k++) o[k] = n[2 * k] + ((int64_t)n[2 * k + 1] << 8); o[15] &= 0x7fff; }
inline bool differ(const gf a, const gf b) { byte c[32], d[32]; pack(c, a); pack(d, b); return memcmp(c, d, 32) != 0; }
inline int odd(const gf a) { byte d[32]; pack(d, a); return d[0] & 1; }
inline void add(gf o, const gf a, const gf b) { for (int k = 0; k < 16; k++) o[k] = a[k] + b[k]; }
inline void take(gf o, const gf a, const gf b) { for (int k = 0; k < 16; k++) o[k] = a[k] - b[k]; }
inline void mul(gf o, const gf a, const gf b) {
    int64_t t[31] = {0};
    for (int i = 0; i < 16; i++) for (int j = 0; j < 16; j++) t[i + j] += a[i] * b[j];
    for (int k = 0; k < 15; k++) t[k] += 38 * t[k + 16];
    for (int k = 0; k < 16; k++) o[k] = t[k];
    carry(o); carry(o);
}
inline void invert(gf o, const gf i) { gf c; copy(c, i); for (int a = 253; a >= 0; a--) { mul(c, c, c); if (a != 2 && a != 4) mul(c, c, i); } copy(o, c); }
inline void pow2523(gf o, const gf i) { gf c; copy(c, i); for (int a = 250; a >= 0; a--) { mul(c, c, c); if (a != 1) mul(c, c, i); } copy(o, c); }

inline void plus(gf p[4], gf q[4]) {
    gf a, b, c, d, t, e, f, m, h;
    take(a, p[1], p[0]); take(t, q[1], q[0]); mul(a, a, t);
    add(b, p[0], p[1]); add(t, q[0], q[1]); mul(b, b, t);
    mul(c, p[3], q[3]); mul(c, c, D2()); mul(d, p[2], q[2]); add(d, d, d);
    take(e, b, a); take(f, d, c); add(m, d, c); add(h, b, a);
    mul(p[0], e, f); mul(p[1], h, m); mul(p[2], m, f); mul(p[3], e, h);
}
inline void times(gf p[4], gf q[4], const byte* s) {
    copy(p[0], zero()); copy(p[1], one()); copy(p[2], one()); copy(p[3], zero());
    for (int k = 255; k >= 0; k--) {
        const int b = (s[k / 8] >> (k & 7)) & 1;
        for (int j = 0; j < 4; j++) swap(p[j], q[j], b);
        plus(q, p); plus(p, p);
        for (int j = 0; j < 4; j++) swap(p[j], q[j], b);
    }
}
inline void modulo(byte* r, int64_t x[64]) { // by the order of the group
    static const int64_t L[32] = {0xed, 0xd3, 0xf5, 0x5c, 0x1a, 0x63, 0x12, 0x58, 0xd6, 0x9c, 0xf7, 0xa2, 0xde, 0xf9, 0xde, 0x14, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x10};
    for (int i = 63; i >= 32; i--) {
        int64_t c = 0;
        int j = i - 32;
        for (; j < i - 12; j++) { x[j] += c - 16 * x[i] * L[j - (i - 32)]; c = (x[j] + 128) >> 8; x[j] -= c * 256; }
        x[j] += c; x[i] = 0;
    }
    int64_t c = 0;
    for (int j = 0; j < 32; j++) { x[j] += c - (x[31] >> 4) * L[j]; c = x[j] >> 8; x[j] &= 255; }
    for (int j = 0; j < 32; j++) x[j] -= c * L[j];
    for (int i = 0; i < 32; i++) { x[i + 1] += x[i] >> 8; r[i] = (byte)(x[i] & 255); }
}
inline bool negative(gf r[4], const byte* p) {
    gf t, chk, num, den, den2, den4, den6;
    copy(r[2], one()); unpack(r[1], p);
    mul(num, r[1], r[1]); mul(den, num, D()); take(num, num, r[2]); add(den, r[2], den);
    mul(den2, den, den); mul(den4, den2, den2); mul(den6, den4, den2); mul(t, den6, num); mul(t, t, den);
    pow2523(t, t); mul(t, t, num); mul(t, t, den); mul(t, t, den); mul(r[0], t, den);
    mul(chk, r[0], r[0]); mul(chk, chk, den);
    if (differ(chk, num)) mul(r[0], r[0], I());
    mul(chk, r[0], r[0]); mul(chk, chk, den);
    if (differ(chk, num)) return false;
    if (odd(r[0]) == p[31] >> 7) take(r[0], zero(), r[0]);
    mul(r[3], r[0], r[1]);
    return true;
}
inline bool below_order(const byte* s) { // otherwise the same signature could be written in several ways
    static const byte L[32] = {0xed, 0xd3, 0xf5, 0x5c, 0x1a, 0x63, 0x12, 0x58, 0xd6, 0x9c, 0xf7, 0xa2, 0xde, 0xf9, 0xde, 0x14, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x10};
    for (int k = 31; k >= 0; k--) if (s[k] != L[k]) return s[k] < L[k];
    return false;
}
} // namespace ed25519

inline bool signature_ok(const std::string& text, const std::string& signature, const std::string& key) {
    using namespace ed25519;
    if (signature.size() != 64 || key.size() != 32) return false;
    const byte *s = (const byte*)signature.data(), *k = (const byte*)key.data();
    gf p[4], q[4];
    if (!below_order(s + 32) || !negative(q, k)) return false;
    const std::string h = sha512(signature.substr(0, 32) + key + text);
    int64_t x[64];
    for (int n = 0; n < 64; n++) x[n] = (byte)h[(size_t)n];
    byte r[32], t[32];
    modulo(r, x);
    times(p, q, r);
    copy(q[0], X()); copy(q[1], Y()); copy(q[2], one()); mul(q[3], X(), Y());
    gf b[4];
    times(b, q, s + 32);
    plus(p, b);
    gf zi, tx, ty;
    invert(zi, p[2]); mul(tx, p[0], zi); mul(ty, p[1], zi);
    pack(t, ty);
    t[31] ^= (byte)(odd(tx) << 7);
    return memcmp(t, s, 32) == 0;
}

} // namespace mg
