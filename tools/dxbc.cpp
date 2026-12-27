// Compiles the Direct3D shaders of src/shader.h and writes src/dxbc.inc, so programs start without waiting for the compiler.
// Run it again after a change to shader.h; the tests notice when it was forgotten. Windows only:
//   cl /std:c++17 /EHsc /utf-8 /I include tools\dxbc.cpp && dxbc src\dxbc.inc
#define NOMINMAX
#define MEGUI_NO_DXBC
#include <windows.h>
#include <cstdint>
#include <cstdio>
#include <string>
#include "../src/shader.h"
#include "../src/d3d.h"

int main(int argc, char** argv) {
    mg::Compiler c;
    std::string err;
    if (argc < 2 || !c.open(err)) { std::fprintf(stderr, "usage: dxbc <output> %s\n", err.c_str()); return 1; }
    FILE* f = std::fopen(argv[1], "wb");
    if (!f) return 1;
    std::fprintf(f, "// Made from shader.h by tools/dxbc.cpp. Do not edit.\n");
    std::string table;
    int n = 0;
    for (const char* model : {"4_0", "5_0"}) for (int part = 0; part < 2 + MG_PACK_COUNT; part++) for (const char* entry : {"vs", "ps"}) {
        if (part > 1 && *entry == 'v') continue; // the packs share the first part of the main shader
        const std::string src = part == 1 ? mg::post_source() : mg::main_source(part ? mg_pack_source(part - 2).c_str() : MG_SHADER_NO_EFFECT), target = std::string(entry) + "_" + model;
        ID3DBlob* b = c.build(src, entry, target.c_str(), err);
        if (!b) { std::fprintf(stderr, "%s\n", err.c_str()); return 1; }
        const auto* w = (const uint32_t*)b->GetBufferPointer();
        const size_t words = b->GetBufferSize() / 4; // DXBC is always whole words
        std::fprintf(f, "inline const uint32_t DXBC_%d[] = {", n);
        for (size_t i = 0; i < words; i++) std::fprintf(f, "%s%u,", i % 16 ? "" : "\n", w[i]);
        std::fprintf(f, "};\n");
        char row[96];
        std::snprintf(row, sizeof row, "    {%lluull, DXBC_%d, sizeof DXBC_%d},\n", (unsigned long long)mg::source_hash(src, target.c_str()), n, n);
        table += row; n++;
        b->Release();
    }
    std::fprintf(f, "inline const Ready DXBC[] = {\n%s};\n", table.c_str());
    std::fclose(f);
    std::printf("%d shaders\n", n);
}
