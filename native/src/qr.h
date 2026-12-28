// QR codes: text of up to 666 bytes, sizes 1 to 20, error correction M (15 percent may be dirty). ISO 18004.
#pragma once
#include "internal.h"

namespace mg {

struct Qr {
    int n = 0, version = 0, mask = 0; // n: how many squares it is wide, 0 = the text is too long or empty
    std::vector<u8> dark;
    bool at(int x, int y) const { return dark[(size_t)(y * n + x)] != 0; }
};
Qr qr_make(const std::string& text);
std::vector<u8> qr_checks(const std::vector<u8>& data, int n);
int qr_format(int mask); // the 15 bits beside the corners

} // namespace mg
