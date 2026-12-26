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

// Loaded by name, so programs that never use Direct3D do not depend on it.
struct Compiler {
    HMODULE dll = nullptr;
    pD3DCompile compile = nullptr;
    bool open(std::string& err) {
        dll = LoadLibraryA("d3dcompiler_47.dll");
        if (dll) compile = (pD3DCompile)(void*)GetProcAddress(dll, "D3DCompile");
        if (!compile) err = "d3dcompiler_47.dll was not found";
        return compile != nullptr;
    }
    void close() { if (dll) FreeLibrary(dll); dll = nullptr; compile = nullptr; }
    ID3DBlob* build(const std::string& src, const char* entry, const char* target, std::string& err) const {
        ID3DBlob *out = nullptr, *log = nullptr;
        HRESULT hr = compile(src.data(), src.size(), "megui", nullptr, nullptr, entry, target, D3DCOMPILE_OPTIMIZATION_LEVEL2, 0, &out, &log);
        if (FAILED(hr)) { err = "Shader error: " + (log ? std::string((const char*)log->GetBufferPointer(), log->GetBufferSize()) : std::string("unknown")); drop(out); }
        drop(log);
        return out;
    }
};
inline std::string main_source(const char* effect) { return std::string(MG_HLSL_PRELUDE MG_SHADER_HELPERS) + effect + MG_SHADER_EFFECTS + MG_SHADER_SHADE MG_HLSL_MAIN; }
inline std::string post_source() { return MG_HLSL_POST_PRELUDE MG_SHADER_POST MG_HLSL_POST_MAIN; }

} // namespace mg
