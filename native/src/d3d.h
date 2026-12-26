// What the two Direct3D backends share: the shader compiler and small helpers.
#pragma once
#include "internal.h"
#include "shader.h"
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <d3dcompiler.h>
#include <cstddef>

namespace mg {

template <class T> void drop(T*& p) { if (p) p->Release(); p = nullptr; }

struct FrameData { float view[2], time, emit; };
struct PostData { float px[2], dir[2], mode, gain, pad[2]; };
constexpr int BLOOM = 6;

// Shaders that were compiled before, found by a hash of their source.
struct Ready { unsigned long long hash; const uint32_t* code; size_t size; };
inline unsigned long long source_hash(const std::string& src, const char* target) {
    unsigned long long h = 1469598103934665603ull;
    for (unsigned char c : src) h = (h ^ c) * 1099511628211ull;
    for (; *target; target++) h = (h ^ (unsigned char)*target) * 1099511628211ull;
    return h;
}
#ifndef MEGUI_NO_DXBC
#include "dxbc.inc"
inline const Ready* find_ready(const std::string& src, const char* target) {
    const auto h = source_hash(src, target);
    for (const Ready& r : DXBC) if (r.hash == h) return &r;
    return nullptr;
}
#else
inline const Ready* find_ready(const std::string&, const char*) { return nullptr; }
#endif

// Loaded by name, so programs that never use Direct3D do not depend on it.
struct Compiler {
    HMODULE dll = nullptr;
    pD3DCompile compile = nullptr;
    HRESULT(WINAPI* blob)(SIZE_T, ID3DBlob**) = nullptr;
    bool open(std::string& err) {
        dll = LoadLibraryA("d3dcompiler_47.dll");
        if (dll) compile = (pD3DCompile)(void*)GetProcAddress(dll, "D3DCompile"), blob = (HRESULT(WINAPI*)(SIZE_T, ID3DBlob**))(void*)GetProcAddress(dll, "D3DCreateBlob");
        if (!compile) err = "d3dcompiler_47.dll was not found";
        return compile != nullptr;
    }
    void close() { if (dll) FreeLibrary(dll); dll = nullptr; compile = nullptr; }
    ID3DBlob* build(const std::string& src, const char* entry, const char* target, std::string& err) const {
        ID3DBlob *out = nullptr, *log = nullptr;
        if (const Ready* r = find_ready(src, target); r && blob && SUCCEEDED(blob(r->size, &out))) { memcpy(out->GetBufferPointer(), r->code, r->size); return out; }
        HRESULT hr = compile(src.data(), src.size(), "megui", nullptr, nullptr, entry, target, D3DCOMPILE_OPTIMIZATION_LEVEL2, 0, &out, &log);
        if (FAILED(hr)) { err = "Shader error: " + (log ? std::string((const char*)log->GetBufferPointer(), log->GetBufferSize()) : std::string("unknown")); drop(out); }
        drop(log);
        return out;
    }
};
inline std::string main_source(const char* effect) { return mg_join({MG_HLSL_TYPES, MG_HLSL_PRELUDE, MG_SHADER_HELPERS, effect, MG_SHADER_EFFECTS, MG_SHADER_SHADE, MG_HLSL_MAIN}); }
inline std::string post_source() { return mg_join({MG_HLSL_TYPES, MG_HLSL_POST_PRELUDE, MG_SHADER_POST, MG_HLSL_POST_MAIN}); }

} // namespace mg
