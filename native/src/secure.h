// What keeps a shared form private: SHA-256 and HMAC (RFC 6234, 2104), ChaCha20 and Poly1305 (RFC 8439). collab.cpp uses it, the tests check it against the vectors of the standards.
#pragma once
#include <cstring>
#include <random>
#include <string>

namespace mg {

struct Sha { // SHA-256
    unsigned h[8] = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
    void block(const unsigned char* p) {
        static const unsigned k[64] = {0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5, 0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
            0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da, 0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
            0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85, 0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
            0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3, 0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2};
        auto r = [](unsigned x, int n) { return x >> n | x << (32 - n); };
        unsigned w[64], v[8];
        for (int i = 0; i < 16; i++) w[i] = (unsigned)p[i * 4] << 24 | (unsigned)p[i * 4 + 1] << 16 | (unsigned)p[i * 4 + 2] << 8 | p[i * 4 + 3];
        for (int i = 16; i < 64; i++) w[i] = w[i - 16] + (r(w[i - 15], 7) ^ r(w[i - 15], 18) ^ w[i - 15] >> 3) + w[i - 7] + (r(w[i - 2], 17) ^ r(w[i - 2], 19) ^ w[i - 2] >> 10);
        memcpy(v, h, sizeof v);
        for (int i = 0; i < 64; i++) {
            const unsigned a = v[7] + (r(v[4], 6) ^ r(v[4], 11) ^ r(v[4], 25)) + ((v[4] & v[5]) ^ (~v[4] & v[6])) + k[i] + w[i], b = (r(v[0], 2) ^ r(v[0], 13) ^ r(v[0], 22)) + ((v[0] & v[1]) ^ (v[0] & v[2]) ^ (v[1] & v[2]));
            for (int j = 7; j > 0; j--) v[j] = v[j - 1];
            v[4] += a; v[0] = a + b;
        }
        for (int i = 0; i < 8; i++) h[i] += v[i];
    }
};
inline std::string sha256(std::string s) {
    const unsigned long long bits = (unsigned long long)s.size() * 8;
    s += '\x80';
    while (s.size() % 64 != 56) s += '\0';
    for (int k = 7; k >= 0; k--) s += (char)(bits >> (8 * k) & 255);
    Sha a;
    for (size_t p = 0; p < s.size(); p += 64) a.block((const unsigned char*)s.data() + p);
    std::string o;
    for (unsigned v : a.h) for (int k = 3; k >= 0; k--) o += (char)(v >> (8 * k) & 255);
    return o;
}
inline std::string proof(const std::string& code, const std::string& s) { // HMAC: shows that somebody knows the code without telling it
    std::string k = code.size() > 64 ? sha256(code) : code;
    k.resize(64, '\0');
    std::string a = k, b = k;
    for (char& c : a) c ^= 0x36;
    for (char& c : b) c ^= 0x5c;
    return sha256(b + sha256(a + s));
}
inline bool same_secret(const std::string& a, const std::string& b) { if (a.size() != b.size()) return false; int d = 0; for (size_t k = 0; k < a.size(); k++) d |= a[k] ^ b[k]; return !d; }
inline std::string random_bytes(size_t n) { std::random_device r; std::string o; while (o.size() < n) o += (char)(r() & 255); return o; }

inline unsigned le32(const unsigned char* p) { return (unsigned)p[0] | (unsigned)p[1] << 8 | (unsigned)p[2] << 16 | (unsigned)p[3] << 24; }
inline void chacha_block(const unsigned char* key, unsigned counter, const unsigned char* nonce, unsigned char* out) {
    unsigned s[16] = {0x61707865, 0x3320646e, 0x79622d32, 0x6b206574}, w[16];
    for (int k = 0; k < 8; k++) s[4 + k] = le32(key + 4 * k);
    s[12] = counter;
    for (int k = 0; k < 3; k++) s[13 + k] = le32(nonce + 4 * k);
    memcpy(w, s, sizeof w);
    auto turn = [&](int a, int b, int c, int d) {
        auto r = [](unsigned x, int n) { return x << n | x >> (32 - n); };
        w[a] += w[b]; w[d] = r(w[d] ^ w[a], 16); w[c] += w[d]; w[b] = r(w[b] ^ w[c], 12);
        w[a] += w[b]; w[d] = r(w[d] ^ w[a], 8); w[c] += w[d]; w[b] = r(w[b] ^ w[c], 7);
    };
    for (int k = 0; k < 10; k++) { turn(0, 4, 8, 12); turn(1, 5, 9, 13); turn(2, 6, 10, 14); turn(3, 7, 11, 15); turn(0, 5, 10, 15); turn(1, 6, 11, 12); turn(2, 7, 8, 13); turn(3, 4, 9, 14); }
    for (int k = 0; k < 16; k++) { const unsigned v = w[k] + s[k]; for (int q = 0; q < 4; q++) out[4 * k + q] = (unsigned char)(v >> (8 * q)); }
}
inline void chacha(const std::string& key, const std::string& nonce, std::string& text) { // the same call locks and unlocks
    unsigned char b[64];
    for (size_t p = 0; p < text.size(); p += 64) {
        chacha_block((const unsigned char*)key.data(), (unsigned)(p / 64) + 1, (const unsigned char*)nonce.data(), b);
        for (size_t k = 0; k < 64 && p + k < text.size(); k++) text[p + k] = (char)((unsigned char)text[p + k] ^ b[k]);
    }
}
inline std::string poly1305(const unsigned char* key, const std::string& m) { // m: whole blocks of 16
    typedef unsigned long long u;
    const unsigned r0 = le32(key) & 0x3ffffff, r1 = le32(key + 3) >> 2 & 0x3ffff03, r2 = le32(key + 6) >> 4 & 0x3ffc0ff, r3 = le32(key + 9) >> 6 & 0x3f03fff, r4 = le32(key + 12) >> 8 & 0x00fffff;
    const unsigned s1 = r1 * 5, s2 = r2 * 5, s3 = r3 * 5, s4 = r4 * 5, M26 = 0x3ffffff;
    unsigned h0 = 0, h1 = 0, h2 = 0, h3 = 0, h4 = 0;
    for (size_t p = 0; p + 16 <= m.size(); p += 16) {
        const unsigned char* q = (const unsigned char*)m.data() + p;
        h0 += le32(q) & M26; h1 += le32(q + 3) >> 2 & M26; h2 += le32(q + 6) >> 4 & M26; h3 += le32(q + 9) >> 6; h4 += le32(q + 12) >> 8 | 1u << 24;
        u d0 = (u)h0 * r0 + (u)h1 * s4 + (u)h2 * s3 + (u)h3 * s2 + (u)h4 * s1, d1 = (u)h0 * r1 + (u)h1 * r0 + (u)h2 * s4 + (u)h3 * s3 + (u)h4 * s2, d2 = (u)h0 * r2 + (u)h1 * r1 + (u)h2 * r0 + (u)h3 * s4 + (u)h4 * s3,
          d3 = (u)h0 * r3 + (u)h1 * r2 + (u)h2 * r1 + (u)h3 * r0 + (u)h4 * s4, d4 = (u)h0 * r4 + (u)h1 * r3 + (u)h2 * r2 + (u)h3 * r1 + (u)h4 * r0;
        d1 += d0 >> 26; h0 = (unsigned)d0 & M26; d2 += d1 >> 26; h1 = (unsigned)d1 & M26; d3 += d2 >> 26; h2 = (unsigned)d2 & M26; d4 += d3 >> 26; h3 = (unsigned)d3 & M26;
        h0 += (unsigned)(d4 >> 26) * 5; h4 = (unsigned)d4 & M26; h1 += h0 >> 26; h0 &= M26;
    }
    h2 += h1 >> 26; h1 &= M26; h3 += h2 >> 26; h2 &= M26; h4 += h3 >> 26; h3 &= M26; h0 += (h4 >> 26) * 5; h4 &= M26; h1 += h0 >> 26; h0 &= M26;
    unsigned g0 = h0 + 5, g1 = h1 + (g0 >> 26), g2 = h2 + (g1 >> 26), g3 = h3 + (g2 >> 26), g4 = h4 + (g3 >> 26) - (1u << 26); // minus the prime, if it is not smaller
    g0 &= M26; g1 &= M26; g2 &= M26; g3 &= M26;
    const unsigned take = (g4 >> 31) - 1, keep = ~take;
    h0 = (h0 & keep) | (g0 & take); h1 = (h1 & keep) | (g1 & take); h2 = (h2 & keep) | (g2 & take); h3 = (h3 & keep) | (g3 & take); h4 = (h4 & keep) | (g4 & take);
    const unsigned w[4] = {h0 | h1 << 26, h1 >> 6 | h2 << 20, h2 >> 12 | h3 << 14, h3 >> 18 | h4 << 8};
    std::string o;
    u f = 0;
    for (int k = 0; k < 4; k++) { f = (u)w[k] + le32(key + 16 + 4 * k) + (f >> 32); for (int q = 0; q < 4; q++) o += (char)(f >> (8 * q) & 255); }
    return o;
}
inline std::string seal_tag(const std::string& key, const std::string& nonce, const std::string& around, const std::string& locked) {
    unsigned char b[64];
    chacha_block((const unsigned char*)key.data(), 0, (const unsigned char*)nonce.data(), b);
    std::string m = around;
    m.resize((m.size() + 15) / 16 * 16, '\0');
    m += locked;
    m.resize((m.size() + 15) / 16 * 16, '\0');
    for (unsigned long long n : {(unsigned long long)around.size(), (unsigned long long)locked.size()}) for (int k = 0; k < 8; k++) m += (char)(n >> (8 * k) & 255);
    return poly1305(b, m);
}
// key: 32 bytes. nonce: 12, never twice with the same key. around: is sent in the clear, but nobody can change it.
inline std::string seal(const std::string& key, const std::string& nonce, const std::string& around, std::string text) { chacha(key, nonce, text); return text + seal_tag(key, nonce, around, text); }
inline bool unseal(const std::string& key, const std::string& nonce, const std::string& around, const std::string& sealed, std::string& text) {
    if (sealed.size() < 16) return false;
    text = sealed.substr(0, sealed.size() - 16);
    if (!same_secret(seal_tag(key, nonce, around, text), sealed.substr(sealed.size() - 16))) { text.clear(); return false; }
    chacha(key, nonce, text);
    return true;
}

} // namespace mg
