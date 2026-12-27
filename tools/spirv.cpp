// Compiles the Vulkan shaders of src/shader.h and writes src/spirv.inc. Run it again after a change to shader.h; the tests notice when it was forgotten.
//   c++ -std=c++17 tools/spirv.cpp -o spirv -ldl && ./spirv <path of the shaderc_shared library> src/spirv.inc
#include "../src/shader.h"
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>
#if defined(_WIN32)
#include <windows.h>
static void* open_library(const char* p) { return (void*)LoadLibraryExA(p, nullptr, LOAD_WITH_ALTERED_SEARCH_PATH); }
static void* find(void* l, const char* n) { return (void*)GetProcAddress((HMODULE)l, n); }
#else
#include <dlfcn.h>
static void* open_library(const char* p) { return dlopen(p, RTLD_NOW); }
static void* find(void* l, const char* n) { return dlsym(l, n); }
#endif

int main(int argc, char** argv) {
    void* lib = argc > 2 ? open_library(argv[1]) : nullptr;
    if (!lib) { std::fprintf(stderr, "usage: spirv <shaderc_shared library> <output>\n"); return 1; }
    auto compiler = ((void* (*)())find(lib, "shaderc_compiler_initialize"))();
    auto options = ((void* (*)())find(lib, "shaderc_compile_options_initialize"))();
    ((void (*)(void*, int))find(lib, "shaderc_compile_options_set_optimization_level"))(options, 2);
    auto compile = (void* (*)(void*, const char*, size_t, int, const char*, const char*, void*))find(lib, "shaderc_compile_into_spv");
    auto length = (size_t (*)(void*))find(lib, "shaderc_result_get_length");
    auto bytes = (const char* (*)(void*))find(lib, "shaderc_result_get_bytes");
    auto status = (int (*)(void*))find(lib, "shaderc_result_get_compilation_status");
    auto message = (const char* (*)(void*))find(lib, "shaderc_result_get_error_message");
    struct Part { std::string name; int stage; std::string code; };
    std::vector<Part> all = {
        {"SPV_VERTEX", 0, MG_VK_VERTEX}, {"SPV_FRAGMENT", 1, mg_join({MG_VK_PRELUDE, MG_SHADER_HELPERS, MG_SHADER_NO_EFFECT, MG_SHADER_EFFECTS, MG_SHADER_SHADE, MG_GLSL_MAIN})},
        {"SPV_POST_VERTEX", 0, MG_VK_POST_VERTEX}, {"SPV_POST_FRAGMENT", 1, mg_join({MG_VK_POST_PRELUDE, MG_SHADER_POST, MG_GLSL_POST_MAIN})}};
    for (int k = 0; k < MG_PACK_COUNT; k++) all.push_back({"SPV_PACK" + std::to_string(k), 1, mg_join({MG_VK_PRELUDE, MG_SHADER_HELPERS, mg_pack_source(k).c_str(), MG_SHADER_EFFECTS, MG_SHADER_SHADE, MG_GLSL_MAIN})});
    std::string out = "// Made from shader.h by tools/spirv.cpp. Do not edit.\n";
    uint32_t hash = 2166136261u;
    for (auto& s : all) {
        for (char c : s.code) if (c != '\r') hash = (hash ^ (unsigned char)c) * 16777619u;
        void* r = compile(compiler, s.code.data(), s.code.size(), s.stage, s.name.c_str(), "main", options);
        if (status(r)) { std::fprintf(stderr, "%s\n", message(r)); return 1; }
        const uint32_t* w = (const uint32_t*)bytes(r);
        const size_t n = length(r) / 4;
        out += std::string("static const uint32_t ") + s.name + "[] = {";
        char b[16];
        for (size_t i = 0; i < n; i++) { std::snprintf(b, sizeof b, "%s%u,", i % 24 ? "" : "\n", w[i]); out += b; }
        out += "\n};\n";
        std::printf("%s: %zu words\n", s.name.c_str(), n);
    }
    out += "static const struct { const uint32_t* code; size_t bytes; } SPV_PACKS[] = {";
    for (int k = 0; k < MG_PACK_COUNT; k++) { const std::string p = "SPV_PACK" + std::to_string(k); out += "{" + p + ", sizeof " + p + "}, "; }
    out += "};\n";
    out += "static const uint32_t SPV_HASH = " + std::to_string(hash) + "u;\n";
    FILE* f = std::fopen(argv[2], "wb");
    if (!f) return 1;
    std::fwrite(out.data(), 1, out.size(), f);
    std::fclose(f);
}
