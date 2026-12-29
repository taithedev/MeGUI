// Sound: a small mixer, WAV files, built-in effects made from tones, and the system's audio output.
// Every system library is loaded by name when the first sound plays, so programs without sound do not depend on any.
#include "internal.h"
#include "music.h"

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <future>
#include <mutex>
#include <thread>

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#else
#include <dlfcn.h>
#endif

#if defined(__EMSCRIPTEN__)
#include <emscripten.h>
#endif

namespace mg {
namespace {

struct Sound { std::vector<float> s; int channels = 1, rate = 48000; size_t frames() const { return s.size() / (size_t)channels; } };
using SoundRef = std::shared_ptr<const Sound>;
struct Voice {
    int id; SoundRef sound; double at = 0;
    float gain, pitch, pan, l = 0, r = 0; // l and r follow the wanted loudness, so changes do not click
    bool loop, fresh = true;
    float fade = 1, step = 0; // step > 0: fading out, by this much for each frame
};
constexpr size_t MAX_VOICES = 48, SCOPE = 2048;

struct Mixer {
    std::mutex lock;
    std::unordered_map<std::string, SoundRef> sounds;
    std::vector<Voice> voices;
    int next = 1;
    float master = 1, peakL = 0, peakR = 0;
    float scope[SCOPE] = {};
    size_t scopeAt = 0;
};
Mixer& mixer() { static Mixer* m = new Mixer; return *m; } // never destroyed: the audio thread may outlive static objects

// These are never destroyed either, so a program may simply exit while something plays.
std::thread& worker = *new std::thread;
std::atomic<bool> running{false};
[[maybe_unused]] std::atomic<bool> stopping{false};
std::condition_variable& wake = *new std::condition_variable;
std::mutex& wakeLock = *new std::mutex;
bool quiet = false, external = false, failed = false;
float uiVolume = 0;
std::string uiName[MG_SOUND_EVENT_COUNT];
bool uiSet[MG_SOUND_EVENT_COUNT] = {};

// ---- mixing -----------------------------------------------------------------------

float at(const Sound& s, long long i, int c, bool loop) {
    const long long n = (long long)s.frames();
    if (loop) { i %= n; if (i < 0) i += n; } else if (i < 0 || i >= n) return 0;
    return s.s[(size_t)i * (size_t)s.channels + (size_t)std::min(c, s.channels - 1)];
}
// Returns whether anything is audible.
bool mix_into(float* out, int frames, int rate) {
    Mixer& m = mixer();
    memset(out, 0, sizeof(float) * 2 * (size_t)frames);
    std::lock_guard<std::mutex> hold(m.lock);
    const float follow = 1 - expf(-1 / (.004f * (float)rate));
    for (size_t k = 0; k < m.voices.size();) {
        Voice& v = m.voices[k];
        const Sound& s = *v.sound;
        const double step = (double)s.rate / rate * v.pitch, end = (double)s.frames();
        const float a = (v.pan + 1) * PI / 4, L = v.gain * cosf(a) * 1.41421356f, R = v.gain * sinf(a) * 1.41421356f;
        if (v.fresh) { v.l = L; v.r = R; v.fresh = false; }
        bool over = false;
        for (int i = 0; i < frames; i++) {
            if (!v.loop && v.at >= end) { over = true; break; }
            const long long p = (long long)v.at;
            const float t = (float)(v.at - (double)p);
            v.l += (L - v.l) * follow; v.r += (R - v.r) * follow;
            if (v.step > 0 && (v.fade -= v.step) <= 0) { over = true; break; }
            for (int c = 0; c < 2; c++) { // cubic interpolation keeps other pitches clean
                const float y0 = at(s, p - 1, c, v.loop), y1 = at(s, p, c, v.loop), y2 = at(s, p + 1, c, v.loop), y3 = at(s, p + 2, c, v.loop);
                const float q = y1 + .5f * t * (y2 - y0 + t * (2 * y0 - 5 * y1 + 4 * y2 - y3 + t * (3 * (y1 - y2) + y3 - y0)));
                out[i * 2 + c] += q * (c ? v.r : v.l) * v.fade;
            }
            v.at += step;
            if (v.loop && v.at >= end) v.at = fmod(v.at, end);
        }
        if (over) m.voices.erase(m.voices.begin() + (long)k); else k++;
    }
    const bool heard = !m.voices.empty();
    const float fall = expf(-(float)frames / (.25f * (float)rate));
    float pl = m.peakL * fall, pr = m.peakR * fall;
    for (int i = 0; i < frames; i++) {
        for (int c = 0; c < 2; c++) {
            float& x = out[i * 2 + c];
            x *= m.master;
            const float d = fabsf(x);
            if (d > .7f) x = (x < 0 ? -1.f : 1.f) * (.7f + .3f * tanhf((d - .7f) / .3f)); // loud parts bend instead of breaking
        }
        pl = std::max(pl, fabsf(out[i * 2])); pr = std::max(pr, fabsf(out[i * 2 + 1]));
        m.scope[m.scopeAt] = (out[i * 2] + out[i * 2 + 1]) * .5f;
        m.scopeAt = (m.scopeAt + 1) % SCOPE;
    }
    m.peakL = pl < 1e-4f ? 0 : pl; m.peakR = pr < 1e-4f ? 0 : pr;
    return heard;
}

// ---- the system's output -------------------------------------------------------------
// Each version plays until it is told to stop, the device is gone, or nothing was heard for a while.

constexpr int RATE = 48000;
constexpr float IDLE_SECONDS = 8;
enum class End { Done, Lost, Missing };

#if defined(_WIN32)
const GUID CLSID_Devices = {0xBCDE0395, 0xE52F, 0x467C, {0x8E, 0x3D, 0xC4, 0x57, 0x92, 0x91, 0x69, 0x2E}};
const GUID IID_Devices = {0xA95664D2, 0x9614, 0x4F35, {0xA7, 0x46, 0xDE, 0x8D, 0xB6, 0x36, 0x17, 0xE6}};
const GUID IID_Client = {0x1CB9AD4C, 0xDBFA, 0x4C32, {0xB1, 0x78, 0xC2, 0xF5, 0x68, 0xA7, 0x03, 0xB2}};
const GUID IID_Render = {0xF294ACFC, 0x3146, 0x4483, {0xA7, 0xBF, 0xAD, 0xDC, 0xA7, 0xC2, 0x60, 0xE2}};
template <class T> void let_go(T*& p) { if (p) p->Release(); p = nullptr; }

End play_device() {
    static HMODULE ole = LoadLibraryA("ole32.dll");
    if (!ole) return End::Missing;
    auto init = (HRESULT(WINAPI*)(LPVOID, DWORD))(void*)GetProcAddress(ole, "CoInitializeEx");
    auto done = (void(WINAPI*)())(void*)GetProcAddress(ole, "CoUninitialize");
    auto make = (HRESULT(WINAPI*)(REFCLSID, LPUNKNOWN, DWORD, REFIID, LPVOID*))(void*)GetProcAddress(ole, "CoCreateInstance");
    auto give = (void(WINAPI*)(LPVOID))(void*)GetProcAddress(ole, "CoTaskMemFree");
    if (!init || !done || !make || !give || FAILED(init(nullptr, 0))) return End::Missing;
    IMMDeviceEnumerator* devices = nullptr; IMMDevice* device = nullptr; IAudioClient* client = nullptr; IAudioRenderClient* render = nullptr;
    HANDLE event = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    LPWSTR name = nullptr;
    UINT32 size = 0;
    WAVEFORMATEX f{};
    f.wFormatTag = 3; f.nChannels = 2; f.nSamplesPerSec = RATE; f.wBitsPerSample = 32; f.nBlockAlign = 8; f.nAvgBytesPerSec = RATE * 8;
    const DWORD convert = 0x80000000 | 0x08000000; // AUTOCONVERTPCM and its default quality
    End end = End::Missing;
    if (event && SUCCEEDED(make(CLSID_Devices, nullptr, CLSCTX_ALL, IID_Devices, (void**)&devices)) && SUCCEEDED(devices->GetDefaultAudioEndpoint(eRender, eConsole, &device)) && SUCCEEDED(device->GetId(&name)) &&
        SUCCEEDED(device->Activate(IID_Client, CLSCTX_ALL, nullptr, (void**)&client)) && SUCCEEDED(client->Initialize(AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_EVENTCALLBACK | convert, 200000, 0, &f, nullptr)) &&
        SUCCEEDED(client->SetEventHandle(event)) && SUCCEEDED(client->GetBufferSize(&size)) && SUCCEEDED(client->GetService(IID_Render, (void**)&render)) && SUCCEEDED(client->Start())) {
        end = End::Done;
        float idle = 0, look = 0;
        while (!stopping && idle < IDLE_SECONDS) {
            WaitForSingleObject(event, 100);
            UINT32 used = 0;
            BYTE* data = nullptr;
            if (FAILED(client->GetCurrentPadding(&used))) { end = End::Lost; break; }
            const UINT32 n = size - used;
            if (!n) continue;
            if (FAILED(render->GetBuffer(n, &data))) { end = End::Lost; break; }
            const bool heard = mix_into((float*)data, (int)n, RATE);
            render->ReleaseBuffer(n, 0);
            idle = heard ? 0 : idle + (float)n / RATE;
            if ((look += (float)n / RATE) > 1.5f) { // follow the user to another device
                look = 0;
                IMMDevice* now = nullptr; LPWSTR id = nullptr;
                const bool moved = SUCCEEDED(devices->GetDefaultAudioEndpoint(eRender, eConsole, &now)) && SUCCEEDED(now->GetId(&id)) && wcscmp(id, name) != 0;
                if (id) give(id);
                let_go(now);
                if (moved) { end = End::Lost; break; }
            }
        }
        client->Stop();
    }
    if (name) give(name);
    let_go(render); let_go(client); let_go(device); let_go(devices);
    if (event) CloseHandle(event);
    done();
    return end;
}
#elif defined(__APPLE__)
// The part of AudioToolbox that is needed, written out because it is loaded by name.
struct Format { double rate; uint32_t id, flags, packet, frames, frame, channels, bits, reserved; };
struct Buffer { const uint32_t capacity; void* const data; uint32_t size; void* user; const uint32_t a; void* const b; uint32_t c; };
using Queue = void*;
using QueueFn = void (*)(void*, Queue, Buffer*);
std::atomic<int> idleFrames{0};
int32_t (*enqueue)(Queue, Buffer*, uint32_t, const void*) = nullptr;
void refill(void*, Queue q, Buffer* b) {
    const int n = (int)(b->capacity / 8);
    if (mix_into((float*)b->data, n, RATE)) idleFrames = 0; else idleFrames += n;
    b->size = (uint32_t)n * 8;
    enqueue(q, b, 0, nullptr);
}
End play_device() {
    static void* lib = dlopen("/System/Library/Frameworks/AudioToolbox.framework/AudioToolbox", RTLD_LAZY);
    if (!lib) return End::Missing;
    auto open = (int32_t(*)(const Format*, QueueFn, void*, void*, const void*, uint32_t, Queue*))dlsym(lib, "AudioQueueNewOutput");
    auto alloc = (int32_t(*)(Queue, uint32_t, Buffer**))dlsym(lib, "AudioQueueAllocateBuffer");
    auto start = (int32_t(*)(Queue, const void*))dlsym(lib, "AudioQueueStart");
    auto stop = (int32_t(*)(Queue, unsigned char))dlsym(lib, "AudioQueueStop");
    auto close = (int32_t(*)(Queue, unsigned char))dlsym(lib, "AudioQueueDispose");
    enqueue = (int32_t(*)(Queue, Buffer*, uint32_t, const void*))dlsym(lib, "AudioQueueEnqueueBuffer");
    if (!open || !alloc || !start || !stop || !close || !enqueue) return End::Missing;
    const Format f{RATE, 0x6C70636D /* lpcm */, 1 | 8 /* float, packed */, 8, 1, 8, 2, 32, 0};
    Queue q = nullptr;
    if (open(&f, refill, nullptr, nullptr, nullptr, 0, &q) != 0) return End::Missing;
    idleFrames = 0;
    bool ok = true;
    for (int i = 0; i < 3 && ok; i++) { Buffer* b = nullptr; ok = alloc(q, 480 * 8, &b) == 0; if (ok) refill(nullptr, q, b); }
    ok = ok && start(q, nullptr) == 0;
    while (ok && !stopping && idleFrames < (int)(IDLE_SECONDS * RATE)) std::this_thread::sleep_for(std::chrono::milliseconds(20));
    stop(q, 1);
    close(q, 1);
    return ok ? End::Done : End::Missing;
}
#elif defined(__EMSCRIPTEN__)
// Browsers have no audio threads for this, so each frame of the program mixes a little ahead.
EM_JS(int, web_audio_room, (int rate), {
    const m = Module.megui;
    if (!m) return 0;
    const Audio = window.AudioContext || window.webkitAudioContext;
    if (!m.audio && Audio && m.used) { m.audio = new Audio({sampleRate: rate, latencyHint: "interactive"}); m.next = 0; } // only after the user did something
    if (!m.audio || m.audio.state !== "running") return -1;
    const now = m.audio.currentTime;
    if (m.next < now + .005) m.next = now + .012;
    return Math.max(0, Math.ceil((now + .065 - m.next) * rate));
});
EM_JS(void, web_audio_push, (const float* stereo, int frames, int rate), {
    const m = Module.megui, b = m.audio.createBuffer(2, frames, rate), l = b.getChannelData(0), r = b.getChannelData(1), at = stereo >> 2;
    for (let i = 0; i < frames; i++) { l[i] = HEAPF32[at + 2 * i]; r[i] = HEAPF32[at + 2 * i + 1]; }
    const s = m.audio.createBufferSource();
    s.buffer = b; s.connect(m.audio.destination); s.start(m.next);
    m.next += frames / rate;
});
void pump() {
    static float idle = 0;
    if (!running) { idle = 0; return; }
    int room = web_audio_room(RATE);
    const bool mute = room < 0; // time goes on, so nothing piles up
    if (mute) room = (int)(std::min(.1f, g->dt) * RATE);
    if (room < 128 && !mute) return;
    static std::vector<float> buf;
    buf.resize((size_t)room * 2);
    idle = mix_into(buf.data(), room, RATE) ? 0 : idle + (float)room / RATE;
    if (!mute) web_audio_push(buf.data(), room, RATE);
    if (idle > IDLE_SECONDS) { running = false; idle = 0; }
}
#else
void silent(const char*, int, const char*, int, const char*, ...) {}
End play_device() {
    static void* lib = dlopen("libasound.so.2", RTLD_LAZY);
    if (!lib) return End::Missing;
    auto open = (int (*)(void**, const char*, int, int))dlsym(lib, "snd_pcm_open");
    auto set = (int (*)(void*, int, int, unsigned, unsigned, int, unsigned))dlsym(lib, "snd_pcm_set_params");
    auto write = (long (*)(void*, const void*, unsigned long))dlsym(lib, "snd_pcm_writei");
    auto recover = (int (*)(void*, int, int))dlsym(lib, "snd_pcm_recover");
    auto drop = (int (*)(void*))dlsym(lib, "snd_pcm_drop");
    auto close = (int (*)(void*))dlsym(lib, "snd_pcm_close");
    auto errors = (int (*)(void (*)(const char*, int, const char*, int, const char*, ...)))dlsym(lib, "snd_lib_error_set_handler");
    if (!open || !set || !write || !recover || !drop || !close) return End::Missing;
    if (errors) errors(silent); // a computer without speakers is no reason to fill the terminal
    void* pcm = nullptr;
    if (open(&pcm, "default", 0, 0) < 0) return End::Missing;
    if (set(pcm, 14 /* float */, 3 /* interleaved */, 2, RATE, 1, 30000) < 0) { close(pcm); return End::Missing; }
    float idle = 0, buf[480 * 2];
    End end = End::Done;
    while (!stopping && idle < IDLE_SECONDS) {
        idle = mix_into(buf, 480, RATE) ? 0 : idle + .01f;
        const float* p = buf;
        for (long left = 480; left > 0;) {
            const long n = write(pcm, p, (unsigned long)left);
            if (n < 0) { if (recover(pcm, (int)n, 1) < 0) { end = End::Lost; break; } continue; }
            p += n * 2; left -= n;
        }
        if (end == End::Lost) break;
    }
    drop(pcm);
    close(pcm);
    return end;
}
#endif

#if defined(__EMSCRIPTEN__)
void start_device() { if (!quiet && !external) running = true; }
void stop_device() { running = false; }
#else
void start_device() {
    if (quiet || external || failed || running) return;
    if (worker.joinable()) worker.join();
    running = true; stopping = false;
    worker = std::thread([] {
        for (int misses = 0; !stopping;) {
            const End e = play_device();
            if (e == End::Done) break;
            if (e == End::Missing && ++misses > 3) {
                // No output at all: forget what is waiting, so it does not all sound at once later.
                std::lock_guard<std::mutex> hold(mixer().lock);
                mixer().voices.clear();
                break;
            }
            if (e == End::Lost) misses = 0;
            std::unique_lock<std::mutex> hold(wakeLock);
            wake.wait_for(hold, std::chrono::milliseconds(150), [] { return stopping.load(); });
        }
        running = false;
    });
}
void stop_device() {
    { std::lock_guard<std::mutex> hold(wakeLock); stopping = true; }
    wake.notify_all();
    if (worker.joinable()) worker.join();
    running = stopping = false;
}
#endif

// ---- built-in effects --------------------------------------------------------------

struct Part { int wave; float from, to, start, seconds, volume; };
void add(std::vector<float>& s, const Part& p) {
    const size_t a = (size_t)(p.start * RATE), n = (size_t)(p.seconds * RATE);
    if (s.size() < a + n) s.resize(a + n);
    double phase = 0;
    u32 seed = 22222;
    float low = 0;
    for (size_t i = 0; i < n; i++) {
        const float t = (float)i / (float)n, hz = p.from * powf(std::max(1e-3f, p.to / std::max(1e-3f, p.from)), t);
        phase += hz / RATE;
        const float u = (float)(phase - floor(phase));
        float v;
        switch (p.wave) {
        case MG_WAVE_TRIANGLE: v = 4 * fabsf(u - .5f) - 1; break;
        case MG_WAVE_SQUARE: v = u < .5f ? .7f : -.7f; break;
        case MG_WAVE_SAW: v = 1.4f * u - .7f; break;
        case MG_WAVE_NOISE: seed = seed * 1664525u + 1013904223u; low += ((float)(seed >> 8) / 8388608.f - 1 - low) * std::min(1.f, hz * 6.3f / RATE); v = low * 1.8f; break;
        default: v = (float)sin(phase * 2 * (double)PI); break;
        }
        const float in = std::min(1.f, (float)i / (.002f * RATE)), out = std::min(1.f, (float)(n - i) / (.004f * RATE));
        s[a + i] += v * p.volume * in * out * expf(-5 * t);
    }
}
const char* const EVENT_NAMES[] = {"hover", "type", "tick", "click", "tab", "on", "off", "open", "close", "info", "success", "warning", "error"};
struct Tone { const char *name, *group; std::vector<Part> parts; };
const std::vector<Tone>& tones() {
    enum { S = MG_WAVE_SINE, T = MG_WAVE_TRIANGLE, N = MG_WAVE_NOISE, Q = MG_WAVE_SQUARE, W = MG_WAVE_SAW };
    static const std::vector<Tone> all = {
        {"hover", "Buttons", {{S, 1500, 1700, 0, .035f, .10f}}},
        {"type", "Buttons", {{N, 3200, 1800, 0, .028f, .30f}, {S, 520, 380, 0, .03f, .10f}}},
        {"tick", "Buttons", {{S, 2300, 1900, 0, .018f, .20f}}},
        {"click", "Buttons", {{S, 1150, 620, 0, .055f, .32f}, {N, 5200, 2400, 0, .014f, .18f}}},
        {"tab", "Buttons", {{S, 740, 990, 0, .075f, .26f}, {N, 4200, 1800, 0, .012f, .10f}}},
        {"on", "Buttons", {{S, 620, 640, 0, .08f, .26f}, {S, 930, 960, .055f, .13f, .28f}}},
        {"off", "Buttons", {{S, 930, 900, 0, .08f, .24f}, {S, 620, 590, .055f, .13f, .26f}}},
        {"open", "Buttons", {{S, 380, 760, 0, .13f, .22f}, {N, 900, 3200, 0, .12f, .10f}}},
        {"close", "Buttons", {{S, 720, 340, 0, .12f, .20f}, {N, 2800, 700, 0, .11f, .09f}}},
        {"soft click", "Buttons", {{S, 620, 420, 0, .06f, .30f}}},
        {"tap", "Buttons", {{S, 900, 500, 0, .03f, .34f}, {N, 2400, 900, 0, .02f, .16f}}},
        {"wood", "Buttons", {{S, 880, 820, 0, .05f, .40f}, {S, 2210, 2100, 0, .025f, .16f}, {N, 1800, 900, 0, .012f, .24f}}},
        {"wood low", "Buttons", {{S, 520, 480, 0, .07f, .42f}, {S, 1320, 1250, 0, .03f, .14f}, {N, 1200, 700, 0, .014f, .24f}}},
        {"key", "Buttons", {{N, 4200, 1500, 0, .018f, .42f}, {S, 340, 240, .004f, .05f, .22f}, {N, 3000, 1800, .055f, .014f, .20f}}},
        {"switch", "Buttons", {{N, 6500, 3000, 0, .010f, .45f}, {S, 1700, 1300, .002f, .025f, .16f}}},
        {"latch", "Buttons", {{N, 5200, 2600, 0, .012f, .36f}, {N, 3200, 1500, .045f, .02f, .42f}, {S, 420, 300, .045f, .05f, .18f}}},
        {"bubble", "Buttons", {{S, 420, 980, 0, .075f, .36f}}},
        {"bubble low", "Buttons", {{S, 260, 620, 0, .09f, .38f}}},
        {"snap", "Buttons", {{N, 7500, 4200, 0, .016f, .55f}, {S, 2100, 1500, 0, .02f, .14f}}},
        {"thud", "Buttons", {{S, 150, 62, 0, .16f, .62f}, {N, 600, 200, 0, .04f, .30f}}},
        {"blip", "Buttons", {{Q, 880, 880, 0, .045f, .16f}}},
        {"blip up", "Buttons", {{Q, 660, 660, 0, .045f, .16f}, {Q, 990, 990, .045f, .06f, .16f}}},
        {"blip down", "Buttons", {{Q, 990, 990, 0, .045f, .16f}, {Q, 660, 660, .045f, .06f, .16f}}},
        {"zip", "Buttons", {{W, 320, 2400, 0, .10f, .16f}, {N, 2000, 6000, 0, .10f, .12f}}},
        {"info", "Messages", {{S, 880, 880, 0, .30f, .26f}, {S, 1320, 1320, .09f, .34f, .20f}}},
        {"success", "Messages", {{S, 659.3f, 659.3f, 0, .26f, .22f}, {S, 830.6f, 830.6f, .08f, .28f, .22f}, {S, 987.8f, 987.8f, .16f, .48f, .24f}, {S, 1975.5f, 1975.5f, .16f, .30f, .05f}}},
        {"warning", "Messages", {{T, 587.3f, 587.3f, 0, .22f, .30f}, {T, 587.3f, 587.3f, .16f, .32f, .30f}}},
        {"error", "Messages", {{T, 330, 311, 0, .24f, .34f}, {T, 233, 220, .13f, .42f, .36f}}},
        {"chime", "Messages", {{S, 1046.5f, 1046.5f, 0, 1.2f, .20f}, {S, 2793, 2793, 0, .7f, .07f}, {S, 1568, 1568, .10f, 1.3f, .16f}, {S, 4186, 4186, .10f, .6f, .04f}}},
        {"alarm", "Messages", {{Q, 988, 988, 0, .13f, .20f}, {Q, 784, 784, .15f, .13f, .20f}, {Q, 988, 988, .30f, .13f, .20f}, {Q, 784, 784, .45f, .16f, .20f}}},
        {"ding", "Messages", {{S, 1760, 1760, 0, .7f, .26f}, {S, 4400, 4400, 0, .3f, .07f}}},
        {"bell", "Messages", {{S, 784, 784, 0, 1.4f, .24f}, {S, 1877, 1877, 0, .9f, .11f}, {S, 3130, 3130, 0, .5f, .06f}, {S, 4240, 4240, 0, .25f, .04f}}},
        {"ping", "Messages", {{S, 1245, 1245, 0, .35f, .28f}, {S, 2490, 2490, 0, .2f, .08f}}},
        {"doorbell", "Messages", {{S, 880, 880, 0, .7f, .26f}, {S, 1760, 1760, 0, .4f, .07f}, {S, 698.5f, 698.5f, .32f, .9f, .28f}, {S, 1397, 1397, .32f, .5f, .07f}}},
        {"knock", "Messages", {{S, 210, 130, 0, .08f, .52f}, {N, 900, 300, 0, .03f, .34f}, {S, 210, 130, .16f, .08f, .52f}, {N, 900, 300, .16f, .03f, .34f}}},
        {"mail", "Messages", {{S, 1046.5f, 1046.5f, 0, .18f, .24f}, {S, 1318.5f, 1318.5f, .09f, .20f, .24f}, {S, 1568, 1568, .18f, .42f, .24f}}},
        {"question", "Messages", {{S, 587.3f, 587.3f, 0, .16f, .28f}, {S, 784, 880, .13f, .32f, .28f}}},
        {"whistle", "Messages", {{S, 1100, 2200, 0, .16f, .24f}, {S, 2200, 1500, .16f, .24f, .24f}}},
        {"gong", "Messages", {{S, 98, 96, 0, 2.6f, .46f}, {S, 233, 230, 0, 2.0f, .18f}, {S, 367, 364, 0, 1.4f, .12f}, {S, 541, 538, 0, .9f, .08f}}},
        {"done", "Messages", {{S, 784, 784, 0, .16f, .24f}, {S, 1174.7f, 1174.7f, .11f, .46f, .26f}}},
        {"coin", "Games", {{Q, 987.8f, 987.8f, 0, .08f, .18f}, {Q, 1318.5f, 1318.5f, .07f, .42f, .20f}}},
        {"jump", "Games", {{Q, 260, 760, 0, .17f, .20f}}},
        {"laser", "Games", {{W, 2400, 180, 0, .20f, .26f}}},
        {"hit", "Games", {{N, 1800, 260, 0, .14f, .62f}, {S, 190, 70, 0, .14f, .44f}}},
        {"power up", "Games", {{Q, 392, 392, 0, .08f, .16f}, {Q, 523.3f, 523.3f, .07f, .08f, .16f}, {Q, 659.3f, 659.3f, .14f, .08f, .16f}, {Q, 784, 784, .21f, .08f, .16f}, {Q, 1046.5f, 1046.5f, .28f, .34f, .18f}}},
        {"power down", "Games", {{W, 620, 90, 0, .55f, .24f}}},
        {"level up", "Games", {{T, 523.3f, 523.3f, 0, .14f, .28f}, {T, 659.3f, 659.3f, .10f, .14f, .28f}, {T, 784, 784, .20f, .14f, .28f}, {T, 1046.5f, 1046.5f, .30f, .7f, .32f}, {S, 1318.5f, 1318.5f, .30f, .7f, .14f}, {S, 1568, 1568, .30f, .7f, .12f}}},
        {"explosion", "Games", {{N, 900, 60, 0, 1.0f, .95f}, {S, 110, 32, 0, .6f, .6f}, {N, 4000, 400, 0, .12f, .4f}}},
        {"heal", "Games", {{S, 660, 880, 0, .24f, .2f}, {S, 880, 1174, .10f, .28f, .2f}, {S, 1174, 1568, .20f, .5f, .2f}}},
        {"step", "Games", {{N, 700, 240, 0, .06f, .5f}, {S, 110, 70, 0, .05f, .3f}}},
        {"magic", "Games", {{S, 1200, 1260, 0, .5f, .12f}, {S, 1600, 1680, .06f, .5f, .12f}, {S, 2100, 2200, .12f, .5f, .11f}, {S, 2800, 2900, .18f, .6f, .10f}, {S, 3600, 3700, .24f, .6f, .08f}}},
        {"win", "Games", {{T, 523.3f, 523.3f, 0, .12f, .3f}, {T, 523.3f, 523.3f, .12f, .10f, .3f}, {T, 523.3f, 523.3f, .22f, .10f, .3f}, {T, 784, 784, .34f, .9f, .34f}, {S, 1046.5f, 1046.5f, .34f, .9f, .18f}, {S, 659.3f, 659.3f, .34f, .9f, .16f}}},
        {"lose", "Games", {{T, 392, 392, 0, .24f, .32f}, {T, 370, 370, .22f, .24f, .32f}, {T, 349.2f, 349.2f, .44f, .24f, .32f}, {T, 329.6f, 300, .66f, .9f, .34f}}},
        {"countdown", "Games", {{S, 700, 700, 0, .12f, .34f}}},
        {"go", "Games", {{S, 1400, 1400, 0, .5f, .34f}}},
        {"splash", "Games", {{N, 5000, 700, 0, .5f, .55f}, {S, 300, 900, .05f, .12f, .2f}, {S, 420, 1200, .14f, .1f, .16f}}},
        {"pop", "More", {{S, 300, 1100, 0, .06f, .42f}}},
        {"drop", "More", {{S, 1500, 420, 0, .05f, .22f}, {S, 520, 1300, .045f, .16f, .30f}}},
        {"whoosh", "More", {{N, 300, 3800, 0, .20f, .32f}, {N, 3800, 260, .12f, .36f, .32f}}},
        {"glass", "More", {{S, 2093, 2093, 0, .9f, .16f}, {S, 5274, 5274, 0, .5f, .08f}, {S, 7902, 7902, 0, .25f, .05f}, {N, 7000, 5000, 0, .01f, .15f}}},
        {"camera", "More", {{N, 6000, 2500, 0, .03f, .42f}, {N, 3500, 1500, .07f, .05f, .38f}}},
#ifdef MEGUI_PRO
#include "../pro/sounds.inc"
#endif
    };
    return all;
}
SoundRef built_in(const std::string& name) {
    for (auto& a : tones()) if (name == a.name) { auto s = std::make_shared<Sound>(); for (auto& p : a.parts) add(s->s, p); return s; }
    auto s = std::make_shared<Sound>();
    s->channels = 2;
    return music_make(name, s->s, s->rate) ? s : nullptr;
}
// One sound for each mg_sound_event, in their order. "" = none.
const struct { const char* name; const char* sounds[MG_SOUND_EVENT_COUNT]; } PACKS[] = {
    {"usual", {"hover", "type", "tick", "click", "tab", "on", "off", "open", "close", "info", "success", "warning", "error"}},
    {"soft", {"", "", "tick", "soft click", "soft click", "bubble", "bubble low", "open", "close", "ping", "done", "question", "wood low"}},
    {"wood", {"", "tap", "tick", "wood", "wood", "wood", "wood low", "wood", "wood low", "knock", "done", "knock", "wood low"}},
    {"mechanical", {"", "key", "tick", "key", "latch", "switch", "switch", "latch", "latch", "ping", "ding", "question", "thud"}},
    {"glass", {"tick", "type", "tick", "ping", "ping", "glass", "ping", "whoosh", "whoosh", "ding", "chime", "glass", "error"}},
    {"bubbles", {"", "drop", "tick", "bubble", "drop", "bubble", "bubble low", "pop", "bubble low", "drop", "heal", "bubble low", "bubble low"}},
    {"arcade", {"", "blip", "tick", "blip", "blip up", "blip up", "blip down", "power up", "blip down", "coin", "level up", "blip down", "power down"}},
    {"messages only", {"", "", "", "", "", "", "", "", "", "info", "success", "warning", "error"}},
    {"none", {"", "", "", "", "", "", "", "", "", "", "", "", ""}},
};

// ---- WAV -----------------------------------------------------------------------------

SoundRef wav(const u8* d, size_t n) {
    auto u16 = [&](size_t i) { return (unsigned)d[i] | (unsigned)d[i + 1] << 8; };
    auto u32at = [&](size_t i) { return u16(i) | u16(i + 2) << 16; };
    if (n < 12 || memcmp(d, "RIFF", 4) || memcmp(d + 8, "WAVE", 4)) return nullptr;
    unsigned format = 0, channels = 0, rate = 0, bits = 0;
    for (size_t p = 12; p + 8 <= n;) {
        const size_t size = std::min((size_t)u32at(p + 4), n - p - 8), b = p + 8;
        if (!memcmp(d + p, "fmt ", 4) && size >= 16) {
            format = u16(b); channels = u16(b + 2); rate = u32at(b + 4); bits = u16(b + 14);
            if (format == 0xFFFE && size >= 26) format = u16(b + 24);
        } else if (!memcmp(d + p, "data", 4)) {
            const bool ok = (format == 1 && (bits == 8 || bits == 16 || bits == 24 || bits == 32)) || (format == 3 && bits == 32);
            if (!ok || channels < 1 || channels > 8 || rate < 1000 || rate > 768000) return nullptr;
            const size_t w = bits / 8, frames = size / (w * channels);
            if (!frames) return nullptr;
            auto s = std::make_shared<Sound>();
            s->channels = channels > 1 ? 2 : 1; s->rate = (int)rate;
            s->s.resize(frames * (size_t)s->channels);
            for (size_t i = 0; i < frames; i++)
                for (int c = 0; c < s->channels; c++) {
                    const size_t q = b + (i * channels + (size_t)c) * w;
                    float v;
                    if (format == 3) { const u32 x = u32at(q); memcpy(&v, &x, 4); if (!std::isfinite(v)) v = 0; }
                    else if (bits == 8) v = ((float)d[q] - 128) / 128;
                    else if (bits == 16) v = (float)(int16_t)u16(q) / 32768;
                    else if (bits == 24) v = (float)((int32_t)((u32)d[q] << 8 | (u32)d[q + 1] << 16 | (u32)d[q + 2] << 24) >> 8) / 8388608;
                    else v = (float)((double)(int32_t)u32at(q) / 2147483648.);
                    s->s[i * (size_t)s->channels + (size_t)c] = clampf(v, -4, 4);
                }
            return s;
        }
        p = b + size + (size & 1);
    }
    return nullptr;
}
int keep(const char* name, SoundRef s) {
    if (!name || !*name) return 0;
    if (!s) { g_error = std::string("The sound \"") + name + "\" is not a WAV file MeGUI can read"; return 0; }
    std::lock_guard<std::mutex> hold(mixer().lock);
    mixer().sounds[name] = std::move(s);
    return 1;
}
SoundRef find(const char* name) {
    if (!name || !*name) return nullptr;
    Mixer& m = mixer();
    {
        std::lock_guard<std::mutex> hold(m.lock);
        auto it = m.sounds.find(name);
        if (it != m.sounds.end()) return it->second;
    }
    SoundRef s = built_in(name);
    if (s) keep(name, s);
    return s;
}
float sane(float v, float lo, float hi, float other) { return std::isfinite(v) ? clampf(v, lo, hi) : other; }
int play(const char* name, float volume, float pitch, float pan, bool loop) {
    SoundRef s = find(name);
    if (!s) { g_error = std::string("There is no sound named \"") + (name ? name : "") + "\""; return 0; }
    if (failed) return 0;
    Mixer& m = mixer();
    int id;
    {
        std::lock_guard<std::mutex> hold(m.lock);
        if (m.voices.size() >= MAX_VOICES) { // the oldest one that does not repeat makes room
            size_t k = 0;
            while (k < m.voices.size() && m.voices[k].loop) k++;
            m.voices.erase(m.voices.begin() + (long)(k < m.voices.size() ? k : 0));
        }
        id = m.next = m.next >= 0x3FFFFFFF ? 1 : m.next + 1;
        Voice v{};
        v.id = id; v.sound = s; v.gain = sane(volume, 0, 8, 1); v.pitch = pitch > 0 ? sane(pitch, .02f, 32, 1) : 1; v.pan = sane(pan, -1, 1, 0);
        v.loop = loop; v.fresh = true; v.fade = 1;
        m.voices.push_back(std::move(v));
    }
    start_device();
    return id;
}

} // namespace

// The soundtrack: one at a time, and the old one fades while the new one comes.
struct Track {
    std::string name, next; // next is being made
    int voice = 0;
    float volume = 1;
#ifndef __EMSCRIPTEN__
    std::future<SoundRef> made;
#endif
};
static Track& track() { static Track* t = new Track; return *t; }
static void track_start() {
    Track& t = track();
    if (t.voice) mg_sound_stop(t.voice, 1.5f);
    t.voice = play(t.next.c_str(), t.volume, 1, 0, true);
    t.name = t.voice ? t.next : "";
    t.next.clear();
    std::lock_guard<std::mutex> hold(mixer().lock);
    for (auto& v : mixer().voices) if (v.id == t.voice) { v.fresh = false; v.l = v.r = 0; } // it does not begin with a jump
}
static void track_step() {
#ifndef __EMSCRIPTEN__
    Track& t = track();
    if (!t.made.valid() || t.made.wait_for(std::chrono::seconds(0)) != std::future_status::ready) return;
    const SoundRef s = t.made.get();
    if (s && !t.next.empty()) { keep(t.next.c_str(), s); track_start(); }
#endif
}
void sound_quiet(bool on) { quiet = on; }
float sound_ui() { return uiVolume; }
void sound_ui_set(float v) { uiVolume = v; }
void sound_frame() {
#if defined(__EMSCRIPTEN__)
    struct Pump { ~Pump() { pump(); } } after; // what starts in this frame is heard at once
#endif
    track_step();
    static float lastHover = -1;
    const int e = g->cue;
    if (e < 0 || uiVolume <= 0) return;
    if (e == MG_SOUND_HOVER) { if (g->time >= lastHover && g->time - lastHover < .04f) return; lastHover = g->time; }
    const char* name = uiSet[e] ? uiName[e].c_str() : EVENT_NAMES[e];
    // A little variety, so typing and ticking do not sound like a machine.
    const float vary = e == MG_SOUND_TYPE || e == MG_SOUND_SLIDE ? .94f + .012f * (float)(g->frame * 7 % 11) : 1;
    if (*name) play(name, uiVolume, vary, 0, false);
}
void sound_close() {
    stop_device();
    track() = Track(); // waits for one that is being made
    std::lock_guard<std::mutex> hold(mixer().lock);
    mixer().voices.clear(); mixer().sounds.clear();
    mixer().master = 1; mixer().peakL = mixer().peakR = 0;
    memset(mixer().scope, 0, sizeof mixer().scope);
    quiet = external = failed = false; uiVolume = 0;
    for (int i = 0; i < MG_SOUND_EVENT_COUNT; i++) { uiName[i].clear(); uiSet[i] = false; }
}

} // namespace mg

using namespace mg;
void mg::spectrum_of(const float* s, float* bands, int count) {
    constexpr int N = 1024;
    float re[N], im[N] = {};
    for (int i = 0; i < N; i++) re[i] = s[i] * (.5f - .5f * cosf(2 * PI * (float)i / N));
    for (int i = 1, j = 0; i < N; i++) { int b = N >> 1; for (; j & b; b >>= 1) j ^= b; j |= b; if (i < j) std::swap(re[i], re[j]); }
    for (int len = 2; len <= N; len <<= 1)
        for (int k = 0; k < len / 2; k++) {
            const float a = -2 * PI * (float)k / (float)len, wr = cosf(a), wi = sinf(a);
            for (int i = k; i < N; i += len) {
                const int j = i + len / 2;
                const float x = re[j] * wr - im[j] * wi, y = re[j] * wi + im[j] * wr;
                re[j] = re[i] - x; im[j] = im[i] - y; re[i] += x; im[i] += y;
            }
        }
    for (int b = 0; b < count; b++) { // each band is as wide as it sounds
        const float lo = 40 * powf(400, (float)b / (float)count), hi = 40 * powf(400, (float)(b + 1) / (float)count), bin = (float)RATE / N;
        auto at = [&](int i) { i = std::max(1, std::min(i, N / 2 - 1)); return sqrtf(re[i] * re[i] + im[i] * im[i]) * 4 / N; };
        const float mid = sqrtf(lo * hi) / bin, t = mid - floorf(mid);
        float v = at((int)mid) * (1 - t) + at((int)mid + 1) * t; // low bands are narrower than what was measured, so they blend
        for (int i = (int)(lo / bin) + 1; i <= (int)(hi / bin); i++) v = std::max(v, at(i));
        bands[b] = clampf(1 + 20 * log10f(std::max(v, 1e-6f)) / 60, 0, 1);
    }
}

extern "C" {
int mg_sound_load(const char* name, const char* path) {
    FILE* f = open_file(path, "rb");
    if (!f) { g_error = std::string("The sound file \"") + (path ? path : "") + "\" cannot be opened"; return 0; }
    std::vector<u8> all;
    u8 buf[4096]; // small: the whole stack of a web page is 64 KB
    size_t n;
    while ((n = fread(buf, 1, sizeof buf, f)) > 0) all.insert(all.end(), buf, buf + n);
    fclose(f);
    return keep(name, wav(all.data(), all.size()));
}
int mg_sound_load_memory(const char* name, const void* data, int size) { return data && size > 0 ? keep(name, wav((const u8*)data, (size_t)size)) : 0; }
int mg_sound_create(const char* name, const float* samples, int frames, int channels, int rate) {
    if (!samples || frames <= 0 || channels < 1 || channels > 2 || rate < 1000 || rate > 768000) return 0;
    auto s = std::make_shared<Sound>();
    s->channels = channels; s->rate = rate;
    s->s.assign(samples, samples + (size_t)frames * (size_t)channels);
    for (float& v : s->s) v = sane(v, -4, 4, 0);
    return keep(name, s);
}
int mg_sound_tone(const char* name, int wave, float from, float to, float seconds, float volume) {
    if (!(seconds > 0) || seconds > 60) return 0;
    auto s = std::make_shared<Sound>();
    add(s->s, {wave, sane(from, 1, 22000, 440), sane(to, 1, 22000, 440), 0, std::max(.005f, seconds), sane(volume, 0, 4, 1)});
    return keep(name, s);
}
int mg_sound_play(const char* name, float volume, float pitch, float pan) { return play(name, volume, pitch, pan, false); }
int mg_sound_loop(const char* name, float volume, float pitch, float pan) { return play(name, volume, pitch, pan, true); }
int mg_sound_playing(int voice) {
    std::lock_guard<std::mutex> hold(mixer().lock);
    for (auto& v : mixer().voices) if (v.id == voice || voice == 0) return 1;
    return 0;
}
void mg_sound_set(int voice, float volume, float pitch, float pan) {
    std::lock_guard<std::mutex> hold(mixer().lock);
    for (auto& v : mixer().voices) if (v.id == voice) { v.gain = sane(volume, 0, 8, 1); v.pitch = pitch > 0 ? sane(pitch, .02f, 32, 1) : 1; v.pan = sane(pan, -1, 1, 0); }
}
void mg_sound_stop(int voice, float fade) {
    std::lock_guard<std::mutex> hold(mixer().lock);
    for (auto& v : mixer().voices) if (v.id == voice || voice == 0) v.step = 1 / (sane(fade, .005f, 60, .005f) * RATE);
}
int mg_sound_preset_count(void) { return (int)tones().size(); }
const char* mg_sound_preset(int index) { return index >= 0 && index < (int)tones().size() ? tones()[(size_t)index].name : ""; }
const char* mg_sound_preset_group(int index) { return index >= 0 && index < (int)tones().size() ? tones()[(size_t)index].group : ""; }
int mg_ui_sound_pack(const char* name) {
    for (auto& p : PACKS) if (name && !strcmp(p.name, name)) { for (int k = 0; k < MG_SOUND_EVENT_COUNT; k++) mg_ui_sound(k, p.sounds[k]); return 1; }
    g_error = std::string("There are no sounds named \"") + (name ? name : "") + "\"";
    return 0;
}
const char* mg_ui_sound_pack_name(int index) { return index >= 0 && index < (int)(sizeof PACKS / sizeof *PACKS) ? PACKS[index].name : ""; }
int mg_soundtrack_count(void) { return music_count(); }
const char* mg_soundtrack_name(int index) { return music_name(index); }
const char* mg_soundtrack_group(int index) { return music_group(index); }
const char* mg_soundtrack_about(int index) { return music_about(index); }
const char* mg_soundtrack_now(void) { return track().next.empty() ? track().name.c_str() : track().next.c_str(); }
int mg_soundtrack(const char* name, float volume) {
    Track& t = track();
    const std::string n = name ? name : "";
    t.volume = sane(volume, 0, 8, 1);
    if (n.empty()) { if (t.voice) mg_sound_stop(t.voice, 1.5f); t.voice = 0; t.name.clear(); t.next.clear(); return 1; }
    if (n == t.next) return 1;
    if (n == t.name && t.next.empty()) { mg_sound_set(t.voice, t.volume, 1, 0); return 1; }
    bool there = false, known = false;
    { std::lock_guard<std::mutex> hold(mixer().lock); there = mixer().sounds.count(n) > 0; }
    for (int k = 0; k < music_count(); k++) known = known || n == music_name(k);
    if (!there && !known) { g_error = "There is no soundtrack named \"" + n + "\""; return 0; }
    t.next = n;
#ifndef __EMSCRIPTEN__
    if (!there) { t.made = std::async(std::launch::async, [n] { return built_in(n); }); return 1; } // the program goes on meanwhile
#endif
    track_start();
    return t.voice != 0;
}
void mg_sound_volume(float volume) { std::lock_guard<std::mutex> hold(mixer().lock); mixer().master = sane(volume, 0, 4, 1); }
void mg_sound_external(int on) { external = on != 0; if (external) stop_device(); else if (mg_sound_playing(0)) start_device(); }
void mg_sound_mix(float* stereo, int frames, int rate) { if (stereo && frames > 0 && rate >= 1000) mix_into(stereo, frames, rate); }
void mg_sound_level(float* left, float* right) {
    std::lock_guard<std::mutex> hold(mixer().lock);
    if (left) *left = mixer().peakL;
    if (right) *right = mixer().peakR;
}
void mg_sound_spectrum(float* bands, int count) {
    if (!bands || count <= 0) return;
    float s[1024] = {};
    {
        Mixer& m = mixer();
        std::lock_guard<std::mutex> hold(m.lock);
        if (!m.voices.empty()) for (size_t i = 0; i < 1024; i++) s[i] = m.scope[(m.scopeAt + SCOPE - 1024 + i) % SCOPE];
    }
    spectrum_of(s, bands, count);
}
const char* mg_sound_event_name(int event) { return event >= 0 && event < MG_SOUND_EVENT_COUNT ? EVENT_NAMES[event] : ""; }
void mg_ui_sounds(float volume) {
    volume = sane(volume, 0, 4, 0);
    if (g) g->look.sound0 = volume;
    if (!g || std::isnan(g->look.v[Look::SOUND])) uiVolume = volume; // or else the person at the screen chose one
}
void mg_ui_sound(int event, const char* sound) { if (event >= 0 && event < MG_SOUND_EVENT_COUNT) { uiName[event] = sound ? sound : ""; uiSet[event] = sound != nullptr; } }
int mg_ui_event(void) { return g ? g->lastCue : -1; }

void mg_visualizer(const char* id, int bands, float height) {
    if (!g || g->lay.empty()) return;
    bands = std::max(2, std::min(bands <= 0 ? 32 : bands, 128));
    if (height <= 0) height = 64;
    const u64 key = widget_id(id ? id : "sound");
    const Rect r = alloc(0, height);
    std::vector<float> now((size_t)bands);
    mg_sound_spectrum(now.data(), bands);
    const float gap = std::min(3.f, r.w / (float)bands * .3f), w = (r.w - gap * (float)(bands - 1)) / (float)bands, em = g->emit;
    for (int i = 0; i < bands; i++) {
        const u64 k = key * 31 + (u64)i + 1;
        const float v = std::max(0.f, anim(k, 0, now[(size_t)i], now[(size_t)i] > st(k).a[0] ? 45.f : 9.f)), h = std::max(w * .5f, v * height);
        const Col c = mix(T(MG_COL_ACCENT), T(MG_COL_ACCENT2), (float)i / (float)(bands - 1));
        g->emit = v;
        gradient({r.x + (float)i * (w + gap), r.b() - h, w, h}, w * .5f, mix(c, {1, 1, 1, 1}, .25f * v), fade(c, .35f + .65f * v), true);
    }
    g->emit = em;
    set_last(key, r, mouse_in(r));
}
}
