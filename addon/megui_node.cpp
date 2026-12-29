// The C API for Node.js. Node-API is a stable binary interface, so one build works with every Node version,
// and the few declarations below replace the Node headers.
#include "megui.h"
#include <cstddef>
#include <cstdint>
#include <string>
#include <tuple>
#include <utility>
#include <vector>
#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#define EXPORT extern "C" __declspec(dllexport)
#else
#define EXPORT extern "C" __attribute__((visibility("default")))
#endif

using napi_env = struct napi_env_s*;
using napi_value = struct napi_value_s*;
using napi_callback_info = struct napi_callback_info_s*;
using napi_callback = napi_value (*)(napi_env, napi_callback_info);
enum { TYPE_STRING = 4 };                                                // napi_valuetype
enum { ARRAY_UINT8 = 1, ARRAY_INT32 = 5, ARRAY_UINT32 = 6, ARRAY_FLOAT32 = 7 }; // napi_typedarray_type

#define NODE_API(X) \
    X(napi_create_function, (napi_env, const char*, size_t, napi_callback, void*, napi_value*)) \
    X(napi_set_named_property, (napi_env, napi_value, const char*, napi_value)) \
    X(napi_get_cb_info, (napi_env, napi_callback_info, size_t*, napi_value*, napi_value*, void**)) \
    X(napi_typeof, (napi_env, napi_value, int*)) \
    X(napi_is_typedarray, (napi_env, napi_value, bool*)) \
    X(napi_is_array, (napi_env, napi_value, bool*)) \
    X(napi_get_typedarray_info, (napi_env, napi_value, int*, size_t*, void**, napi_value*, size_t*)) \
    X(napi_get_value_string_utf8, (napi_env, napi_value, char*, size_t, size_t*)) \
    X(napi_coerce_to_number, (napi_env, napi_value, napi_value*)) \
    X(napi_coerce_to_string, (napi_env, napi_value, napi_value*)) \
    X(napi_get_value_double, (napi_env, napi_value, double*)) \
    X(napi_get_array_length, (napi_env, napi_value, uint32_t*)) \
    X(napi_get_element, (napi_env, napi_value, uint32_t, napi_value*)) \
    X(napi_create_double, (napi_env, double, napi_value*)) \
    X(napi_create_string_utf8, (napi_env, const char*, size_t, napi_value*)) \
    X(napi_get_undefined, (napi_env, napi_value*)) \
    X(napi_throw_type_error, (napi_env, const char*, const char*))
#if defined(_WIN32)
// The functions live in the program that loads this file, whatever its name is.
#define X(name, args) static int (*name) args;
NODE_API(X)
#undef X
#else
#define X(name, args) extern "C" int name args;
NODE_API(X)
#undef X
#endif

namespace {

bool to_double(napi_env e, napi_value v, double& d) {
    napi_value n;
    return !napi_coerce_to_number(e, v, &n) && !napi_get_value_double(e, n, &d);
}
// Numbers outside the range, and NaN, would be undefined behavior in a plain cast.
int64_t whole(double d) { return d >= -9e15 && d <= 9e15 ? (int64_t)d : 0; }
bool to_text(napi_env e, napi_value v, std::string& s) {
    napi_value t;
    size_t n = 0;
    if (napi_coerce_to_string(e, v, &t) || napi_get_value_string_utf8(e, t, nullptr, 0, &n)) return false;
    s.resize(n + 1);
    if (napi_get_value_string_utf8(e, t, &s[0], n + 1, &n)) return false;
    s.resize(n);
    return true;
}
bool to_data(napi_env e, napi_value v, int type, void*& p) {
    bool is = false;
    int t = -1;
    size_t n = 0;
    return !napi_is_typedarray(e, v, &is) && is && !napi_get_typedarray_info(e, v, &t, &n, &p, nullptr, nullptr) && t == type;
}

template <class T> struct Arg; // reads one JavaScript value and keeps it alive for the call
template <> struct Arg<float> { float v = 0; bool read(napi_env e, napi_value j) { double d; if (!to_double(e, j, d)) return false; v = (float)d; return true; } float get() { return v; } };
template <> struct Arg<int> { int v = 0; bool read(napi_env e, napi_value j) { double d; if (!to_double(e, j, d)) return false; v = (int)whole(d); return true; } int get() { return v; } };
template <> struct Arg<unsigned> { unsigned v = 0; bool read(napi_env e, napi_value j) { double d; if (!to_double(e, j, d)) return false; v = (unsigned)whole(d); return true; } unsigned get() { return v; } };
template <> struct Arg<const char*> { std::string v; bool read(napi_env e, napi_value j) { return to_text(e, j, v); } const char* get() { return v.c_str(); } };
template <class T, int TYPE> struct Data {
    void* v = nullptr;
    bool read(napi_env e, napi_value j) {
        int t = 0;
        if (!napi_typeof(e, j, &t) && t <= 1) return true; // undefined and null are NULL
        return to_data(e, j, TYPE, v);
    }
    T* get() { return (T*)v; }
};
template <> struct Arg<int*> : Data<int, ARRAY_INT32> {};
template <> struct Arg<const int*> : Data<const int, ARRAY_INT32> {};
template <> struct Arg<unsigned*> : Data<unsigned, ARRAY_UINT32> {};
template <> struct Arg<const unsigned*> : Data<const unsigned, ARRAY_UINT32> {};
template <> struct Arg<float*> : Data<float, ARRAY_FLOAT32> {};
template <> struct Arg<const float*> : Data<const float, ARRAY_FLOAT32> {};
template <> struct Arg<char*> : Data<char, ARRAY_UINT8> {};
template <> struct Arg<unsigned char*> : Data<unsigned char, ARRAY_UINT8> {};
template <> struct Arg<const unsigned char*> : Data<const unsigned char, ARRAY_UINT8> {};
template <> struct Arg<const void*> : Data<const void, ARRAY_UINT8> {};
template <> struct Arg<const char* const*> {
    std::vector<std::string> text;
    std::vector<const char*> v;
    bool read(napi_env e, napi_value j) {
        bool is = false;
        uint32_t n = 0;
        if (napi_is_array(e, j, &is) || !is || napi_get_array_length(e, j, &n)) return false;
        text.resize(n);
        for (uint32_t i = 0; i < n; i++) { napi_value item; if (napi_get_element(e, j, i, &item) || !to_text(e, item, text[i])) return false; }
        for (auto& s : text) v.push_back(s.c_str());
        v.push_back("");
        return true;
    }
    const char* const* get() { return v.data(); }
};

napi_value give(napi_env e, double d) { napi_value v = nullptr; napi_create_double(e, d, &v); return v; }
napi_value give(napi_env e, const char* s) { napi_value v = nullptr; napi_create_string_utf8(e, s ? s : "", (size_t)-1, &v); return v; }
napi_value nothing(napi_env e) { napi_value v = nullptr; napi_get_undefined(e, &v); return v; }

template <auto F> struct Call;
template <class R, class... A, R (*F)(A...)> struct Call<F> {
    template <size_t... I> static napi_value run(napi_env e, napi_callback_info info, std::index_sequence<I...>) {
        size_t n = sizeof...(A);
        napi_value in[sizeof...(A) + 1] = {};
        std::tuple<Arg<A>...> args;
        // Node fills missing arguments with undefined.
        if (napi_get_cb_info(e, info, &n, in, nullptr, nullptr) || !(std::get<I>(args).read(e, in[I]) && ...)) {
            napi_throw_type_error(e, nullptr, "MeGUI: an argument has the wrong type"); // ignored if an error is already on its way
            return nullptr;
        }
        if constexpr (std::is_void_v<R>) { F(std::get<I>(args).get()...); return nothing(e); }
        else if constexpr (std::is_pointer_v<R>) return give(e, F(std::get<I>(args).get()...));
        else return give(e, (double)F(std::get<I>(args).get()...));
    }
    static napi_value call(napi_env e, napi_callback_info info) { return run(e, info, std::index_sequence_for<A...>()); }
};
int mg_headless() { const int ok = mg_embed_init(nullptr); if (ok) mg_sound_external(1); return ok; } // tests stay silent

struct Entry { const char* name; napi_callback call; };
const Entry FUNCTIONS[] = {
#define F(name) {#name, Call<name>::call},
#include "functions.inc"
    F(mg_headless)
#undef F
};

} // namespace

EXPORT int32_t node_api_module_get_api_version_v1() { return 8; }
EXPORT napi_value napi_register_module_v1(napi_env e, napi_value exports) {
#if defined(_WIN32)
    HMODULE host = GetModuleHandleW(nullptr), node = GetModuleHandleW(L"node.dll");
#define X(name, args) if (!((name = (int (*) args)(void*)GetProcAddress(host, #name)) || (node && (name = (int (*) args)(void*)GetProcAddress(node, #name))))) return nullptr;
    NODE_API(X)
#undef X
#endif
    for (auto& f : FUNCTIONS) {
        napi_value v;
        if (napi_create_function(e, f.name, (size_t)-1, f.call, nullptr, &v) || napi_set_named_property(e, exports, f.name, v)) return nullptr;
    }
    return exports;
}
