// The microphone, and controls that show who is speaking. Nothing listens until the program or the person asks for it, and nothing is kept or sent:
// what was heard stays in a small buffer here, for the level, the bars and mg_microphone_read.
#include "internal.h"
#include <atomic>
#include <chrono>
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
#elif defined(__EMSCRIPTEN__)
#include <emscripten.h>
#else
#include <dlfcn.h>
#endif

using namespace mg;

namespace {

constexpr int RATE = 48000;
constexpr size_t KEPT = RATE * 2; // two seconds for programs that read it
struct Ear {
    std::mutex lock;
    std::vector<float> ring = std::vector<float>(KEPT);
    unsigned long long came = 0, read = 0; // samples since it was switched on
    float level = 0, loud = 0;             // level: 0 to 1 as people hear it. loud: how long nobody has to speak until it counts as quiet
    float gate = .16f, gain = 1;
    std::atomic<int> state{MG_MIC_OFF};
    std::atomic<bool> stop{false};
    std::thread* worker = nullptr;
};
Ear& ear() { static Ear* e = new Ear; return *e; } // the thread may outlive static objects

void hear(const float* s, size_t n) {
    if (!n) return;
    Ear& e = ear();
    std::lock_guard<std::mutex> hold(e.lock);
    double sum = 0;
    for (size_t k = 0; k < n; k++) {
        const float v = std::isfinite(s[k]) ? clampf(s[k] * e.gain, -1, 1) : 0;
        e.ring[(size_t)((e.came + k) % KEPT)] = v; sum += v * v;
    }
    e.came += n;
    const float now = clampf(1 + 20 * log10f(std::max(1e-6f, (float)sqrt(sum / (double)n))) / 55, 0, 1), dt = (float)n / RATE; // -55 dB is silence
    e.level += (now - e.level) * (1 - expf(-dt * (now > e.level ? 60.f : 9.f)));
    if (now >= e.gate) e.loud = .32f; else e.loud = std::max(0.f, e.loud - dt); // a pause between two words is still speaking
}
void hear_wide(const float* s, size_t frames, int channels) { // all channels become one
    static thread_local std::vector<float> one;
    one.resize(frames);
    for (size_t k = 0; k < frames; k++) { float v = 0; for (int c = 0; c < channels; c++) v += s[k * (size_t)channels + (size_t)c]; one[k] = v / (float)channels; }
    hear(one.data(), frames);
}

#if defined(_WIN32)
const GUID ID_DEVICES = {0xBCDE0395, 0xE52F, 0x467C, {0x8E, 0x3D, 0xC4, 0x57, 0x92, 0x91, 0x69, 0x2E}}, IID_DEVICES = {0xA95664D2, 0x9614, 0x4F35, {0xA7, 0x46, 0xDE, 0x8D, 0xB6, 0x36, 0x17, 0xE6}},
           IID_CLIENT = {0x1CB9AD4C, 0xDBFA, 0x4C32, {0xB1, 0x78, 0xC2, 0xF5, 0x68, 0xA7, 0x03, 0xB2}}, IID_CAPTURE = {0xC8ADBD64, 0xE71E, 0x48A0, {0xA4, 0xDE, 0x18, 0x5C, 0x39, 0x5C, 0xD3, 0x17}};
int listen() { // the state it ends in
    static HMODULE ole = LoadLibraryA("ole32.dll");
    if (!ole) return MG_MIC_MISSING;
    auto init = (HRESULT(WINAPI*)(LPVOID, DWORD))(void*)GetProcAddress(ole, "CoInitializeEx");
    auto done = (void(WINAPI*)())(void*)GetProcAddress(ole, "CoUninitialize");
    auto make = (HRESULT(WINAPI*)(REFCLSID, LPUNKNOWN, DWORD, REFIID, LPVOID*))(void*)GetProcAddress(ole, "CoCreateInstance");
    if (!init || !done || !make || FAILED(init(nullptr, 0))) return MG_MIC_MISSING;
    IMMDeviceEnumerator* devices = nullptr; IMMDevice* device = nullptr; IAudioClient* client = nullptr; IAudioCaptureClient* capture = nullptr;
    HANDLE event = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    WAVEFORMATEX f{};
    f.wFormatTag = 3; f.nChannels = 1; f.nSamplesPerSec = RATE; f.wBitsPerSample = 32; f.nBlockAlign = 4; f.nAvgBytesPerSec = RATE * 4;
    int end = MG_MIC_MISSING;
    HRESULT r = event ? make(ID_DEVICES, nullptr, CLSCTX_ALL, IID_DEVICES, (void**)&devices) : E_FAIL;
    if (SUCCEEDED(r)) r = devices->GetDefaultAudioEndpoint(eCapture, eCommunications, &device);
    if (SUCCEEDED(r)) r = device->Activate(IID_CLIENT, CLSCTX_ALL, nullptr, (void**)&client);
    if (SUCCEEDED(r)) r = client->Initialize(AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_EVENTCALLBACK | 0x80000000 | 0x08000000, 400000, 0, &f, nullptr); // the system turns every format into this one
    if (SUCCEEDED(r)) r = client->SetEventHandle(event);
    if (SUCCEEDED(r)) r = client->GetService(IID_CAPTURE, (void**)&capture);
    if (SUCCEEDED(r)) r = client->Start();
    if (r == E_ACCESSDENIED) end = MG_MIC_REFUSED; // the privacy settings of Windows
    else if (SUCCEEDED(r)) {
        ear().state = MG_MIC_ON; end = MG_MIC_OFF;
        while (!ear().stop) {
            WaitForSingleObject(event, 100);
            for (;;) {
                UINT32 n = 0; BYTE* data = nullptr; DWORD flags = 0;
                r = capture->GetNextPacketSize(&n);
                if (FAILED(r) || !n) break;
                r = capture->GetBuffer(&data, &n, &flags, nullptr, nullptr);
                if (FAILED(r)) break;
                if (flags & AUDCLNT_BUFFERFLAGS_SILENT) { const std::vector<float> none(n); hear(none.data(), n); } else hear((const float*)data, n);
                capture->ReleaseBuffer(n);
            }
            if (FAILED(r)) { end = MG_MIC_MISSING; break; } // it was unplugged
        }
        client->Stop();
    }
    if (capture) capture->Release();
    if (client) client->Release();
    if (device) device->Release();
    if (devices) devices->Release();
    if (event) CloseHandle(event);
    done();
    return end;
}
#elif defined(__APPLE__)
struct Format { double rate; uint32_t id, flags, packet, frames, frame, channels, bits, reserved; };
struct Buffer { const uint32_t capacity; void* const data; uint32_t size; void* user; const uint32_t a; void* const b; uint32_t c; };
using Queue = void*;
int32_t (*again)(Queue, Buffer*, uint32_t, const void*) = nullptr;
void came(void*, Queue q, Buffer* b, const void*, uint32_t, const void*) { hear((const float*)b->data, b->size / 4); if (!ear().stop) again(q, b, 0, nullptr); }
int listen() {
    static void* lib = dlopen("/System/Library/Frameworks/AudioToolbox.framework/AudioToolbox", RTLD_LAZY);
    if (!lib) return MG_MIC_MISSING;
    auto open = (int32_t(*)(const Format*, void (*)(void*, Queue, Buffer*, const void*, uint32_t, const void*), void*, void*, const void*, uint32_t, Queue*))dlsym(lib, "AudioQueueNewInput");
    auto alloc = (int32_t(*)(Queue, uint32_t, Buffer**))dlsym(lib, "AudioQueueAllocateBuffer");
    auto start = (int32_t(*)(Queue, const void*))dlsym(lib, "AudioQueueStart");
    auto stop = (int32_t(*)(Queue, unsigned char))dlsym(lib, "AudioQueueStop");
    auto close = (int32_t(*)(Queue, unsigned char))dlsym(lib, "AudioQueueDispose");
    again = (int32_t(*)(Queue, Buffer*, uint32_t, const void*))dlsym(lib, "AudioQueueEnqueueBuffer");
    if (!open || !alloc || !start || !stop || !close || !again) return MG_MIC_MISSING;
    const Format f{RATE, 0x6C70636D /* lpcm */, 1 | 8, 4, 1, 4, 1, 32, 0};
    Queue q = nullptr;
    if (open(&f, came, nullptr, nullptr, nullptr, 0, &q) != 0) return MG_MIC_MISSING;
    bool ok = true;
    for (int i = 0; i < 3 && ok; i++) { Buffer* b = nullptr; ok = alloc(q, 960 * 4, &b) == 0 && again(q, b, 0, nullptr) == 0; }
    ok = ok && start(q, nullptr) == 0; // the system asks the person the first time. An app needs NSMicrophoneUsageDescription in its Info.plist
    if (ok) ear().state = MG_MIC_ON;
    while (ok && !ear().stop) std::this_thread::sleep_for(std::chrono::milliseconds(20));
    stop(q, 1);
    close(q, 1);
    return ok ? MG_MIC_OFF : MG_MIC_REFUSED;
}
#elif defined(__EMSCRIPTEN__)
EM_JS(void, web_mic_start, (), {
    const m = Module.megui || (Module.megui = {}), Audio = window.AudioContext || window.webkitAudioContext;
    m.mic = {state: 1};
    if (!navigator.mediaDevices || !Audio) { m.mic.state = 4; return; }
    const mine = m.mic;
    navigator.mediaDevices.getUserMedia({audio: true}).then(s => {
        if (m.mic !== mine) { s.getTracks().forEach(t => t.stop()); return; }
        mine.stream = s; mine.audio = new Audio({sampleRate: 48000}); mine.look = mine.audio.createAnalyser(); mine.look.fftSize = 2048;
        mine.audio.createMediaStreamSource(s).connect(mine.look); mine.state = 2;
    }).catch(e => { mine.state = e && e.name === "NotFoundError" ? 4 : 3; });
});
EM_JS(void, web_mic_stop, (), { const m = Module.megui && Module.megui.mic; if (m) { if (m.stream) m.stream.getTracks().forEach(t => t.stop()); if (m.audio) m.audio.close(); Module.megui.mic = null; } });
EM_JS(int, web_mic_state, (), { const m = Module.megui && Module.megui.mic; return m ? m.state : 0; });
EM_JS(void, web_mic_read, (float* to, int n), { const m = Module.megui.mic; if (!m || !m.look) return; const b = new Float32Array(2048); m.look.getFloatTimeDomainData(b); HEAPF32.set(b.subarray(2048 - n), to >> 2); });
#else
void silent(const char*, int, const char*, int, const char*, ...) {}
int listen() {
    static void* lib = dlopen("libasound.so.2", RTLD_LAZY);
    if (!lib) return MG_MIC_MISSING;
    auto open = (int (*)(void**, const char*, int, int))dlsym(lib, "snd_pcm_open");
    auto set = (int (*)(void*, int, int, unsigned, unsigned, int, unsigned))dlsym(lib, "snd_pcm_set_params");
    auto read = (long (*)(void*, void*, unsigned long))dlsym(lib, "snd_pcm_readi");
    auto recover = (int (*)(void*, int, int))dlsym(lib, "snd_pcm_recover");
    auto close = (int (*)(void*))dlsym(lib, "snd_pcm_close");
    auto errors = (int (*)(void (*)(const char*, int, const char*, int, const char*, ...)))dlsym(lib, "snd_lib_error_set_handler");
    if (!open || !set || !read || !recover || !close) return MG_MIC_MISSING;
    if (errors) errors(silent);
    void* pcm = nullptr;
    if (open(&pcm, "default", 1 /* capture */, 0) < 0) return MG_MIC_MISSING;
    if (set(pcm, 14, 3, 1, RATE, 1, 60000) < 0) { close(pcm); return MG_MIC_MISSING; }
    ear().state = MG_MIC_ON;
    float buf[480];
    int end = MG_MIC_OFF;
    while (!ear().stop) {
        const long n = read(pcm, buf, 480);
        if (n < 0) { if (recover(pcm, (int)n, 1) < 0) { end = MG_MIC_MISSING; break; } continue; }
        hear(buf, (size_t)n);
    }
    close(pcm);
    return end;
}
#endif

bool ready() { return g && !g->lay.empty(); }
float sane(float v, float lo, float hi, float other) { return std::isfinite(v) ? clampf(v, lo, hi) : other; }
Col quiet_surface(float k = 0) { return fade(T(MG_COL_TEXT), (light_theme() ? .07f : .1f) + k); }
const char* reason(int state) { return state == MG_MIC_REFUSED ? "The microphone is not allowed. Look in the privacy settings of the system." : "No microphone was found."; }

} // namespace

extern "C" {

int mg_microphone(int on) {
    Ear& e = ear();
#if defined(__EMSCRIPTEN__)
    if (on && e.state != MG_MIC_ON) { e.state = MG_MIC_STARTS; web_mic_start(); } else if (!on) { web_mic_stop(); e.state = MG_MIC_OFF; e.level = e.loud = 0; }
#else
    if (on) {
        if (e.state == MG_MIC_ON || e.state == MG_MIC_STARTS) return 1;
        if (e.worker) { e.worker->join(); delete e.worker; e.worker = nullptr; }
        { std::lock_guard<std::mutex> hold(e.lock); e.came = e.read = 0; e.level = e.loud = 0; }
        e.stop = false; e.state = MG_MIC_STARTS;
        e.worker = new std::thread([] { const int end = listen(); { std::lock_guard<std::mutex> hold(ear().lock); ear().level = ear().loud = 0; } ear().state = end; });
    } else {
        e.stop = true;
        if (e.worker) { e.worker->join(); delete e.worker; e.worker = nullptr; }
        e.state = MG_MIC_OFF;
        std::lock_guard<std::mutex> hold(e.lock);
        e.level = e.loud = 0;
    }
#endif
    return e.state != MG_MIC_OFF;
}
int mg_microphone_state(void) {
#if defined(__EMSCRIPTEN__)
    if (ear().state != MG_MIC_OFF) ear().state = web_mic_state();
#endif
    return ear().state;
}
float mg_microphone_level(void) {
    Ear& e = ear();
#if defined(__EMSCRIPTEN__)
    static int last = -1;
    if (g && g->frame != last && mg_microphone_state() == MG_MIC_ON) { last = g->frame; const int n = std::max(1, std::min(2048, (int)(g->dt * RATE))); std::vector<float> b((size_t)n); web_mic_read(b.data(), n); hear(b.data(), b.size()); }
#endif
    std::lock_guard<std::mutex> hold(e.lock);
    return e.level;
}
int mg_microphone_speaking(void) { mg_microphone_level(); std::lock_guard<std::mutex> hold(ear().lock); return ear().loud > 0; }
void mg_microphone_tune(float gate, float gain) { std::lock_guard<std::mutex> hold(ear().lock); ear().gate = sane(gate, .01f, .99f, .16f); ear().gain = sane(gain, 0, 20, 1); }
int mg_microphone_read(float* samples, int most) { // what came since the last call, one channel, 48000 in a second
    Ear& e = ear();
    if (!samples || most <= 0) return 0;
    std::lock_guard<std::mutex> hold(e.lock);
    if (e.came - e.read > KEPT) e.read = e.came - KEPT; // too late for the rest
    const int n = (int)std::min<unsigned long long>(e.came - e.read, (unsigned long long)most);
    for (int k = 0; k < n; k++) samples[k] = e.ring[(size_t)((e.read + (unsigned long long)k) % KEPT)];
    e.read += (unsigned long long)n;
    return n;
}
void mg_microphone_feed(const float* samples, int frames, int channels) { if (samples && frames > 0 && channels > 0) hear_wide(samples, (size_t)frames, channels); }
void mg_microphone_spectrum(float* bands, int count) {
    if (!bands || count <= 0) return;
    float s[1024] = {};
    { Ear& e = ear(); std::lock_guard<std::mutex> hold(e.lock); if (e.came >= 1024) for (size_t k = 0; k < 1024; k++) s[k] = e.ring[(size_t)((e.came - 1024 + k) % KEPT)]; }
    spectrum_of(s, bands, count);
}

int mg_microphone_button(const char* label, int* on, int style) {
    if (!ready() || !label || !on || filtered(label)) return 0;
    const bool named = label_end(label) != label, round = style == MG_MIC_ROUND;
    const u64 id = widget_id(label);
    const float size = round ? 46.f : M(MG_METRIC_ROW_HEIGHT) + 6, wide = round ? size : (named ? text_w(label, label_end(label), fsz(), 1) + 52 : size + 10);
    const Rect o = alloc(top().flow == Flow::H ? wide : 0.f, size + (round && named ? 20.f : 0.f));
    const Rect b = round ? Rect{o.cx() - size * .5f, o.y, size, size} : Rect{o.x, o.y, o.w, size};
    int changed = 0;
    const int state = mg_microphone_state();
    if (*on && state >= MG_MIC_REFUSED) { *on = 0; changed = 1; mg_notify(MG_WARNING, "Microphone", reason(state), 6); mg_microphone(0); }
    const Hit h = hit(id, b);
    if (h.click) { *on = !*on; changed = 1; cue(*on ? MG_SOUND_ON : MG_SOUND_OFF); mg_microphone(*on); }
    const float level = *on ? mg_microphone_level() : 0, v = anim(id, 0, *on ? 1.f : 0.f), hv = anim(id, 1, h.hover ? 1.f : 0.f), loud = anim(id, 2, level, 30), rd = round ? size * .5f : std::min(M(MG_METRIC_FIELD_RADIUS), size * .5f);
    if (*on) g->animating = true;
    const Col live = T(MG_COL_SUCCESS), off = T(MG_COL_DANGER);
    if (round && *on) circle(b.cx(), b.cy(), size * .5f + 9 * loud, fade(live, .22f));
    panel(b, rd, mix(quiet_surface(.03f * hv), fade(live, .18f + .05f * hv), v), mix(T(MG_COL_BORDER), fade(live, .6f), v));
    const float ix = round || !named ? b.cx() : b.x + 22, is = round ? 20.f : 16.f;
    if (*on) { // the symbol fills with the voice
        icon("mic", ix, b.cy(), is, fade(T(MG_COL_TEXT), .55f));
        clip_push({ix - is, b.cy() + is * .5f - is * std::min(1.f, loud * 1.25f), is * 2, is});
        icon("mic", ix, b.cy(), is, live);
        clip_pop();
    } else icon("mic-off", ix, b.cy(), is, mix(T(MG_COL_TEXT_DIM), off, .55f + .3f * hv));
    if (named) {
        if (round) text_center({o.x, o.b() - 18, o.w, 18}, fsz() - .5f, 0, T(MG_COL_TEXT_DIM), label, label_end(label));
        else text_fit(b.x + 40, b.cy(), b.w - 50, fsz(), 1, T(MG_COL_TEXT), label, label_end(label));
    }
    focus_ring(h, b, rd);
    set_last(id, b, h.hover);
    return changed;
}

int mg_voice(const char* label, const char* detail, float level, int style, float height) {
    if (!ready() || !label || filtered(label)) return 0;
    const bool own = !(level >= 0); // below 0: the microphone of this computer
    level = own ? mg_microphone_level() : sane(level, 0, 1, 0);
    const bool speaks = own ? mg_microphone_speaking() != 0 : level > .16f, named = label_end(label) != label;
    const u64 id = widget_id(label);
    const float high = height > 0 ? clampf(height, 16, 1000) : style == MG_VOICE_RING ? 46.f : style == MG_VOICE_ORB ? 130.f : 40.f;
    const Rect o = alloc(top().flow == Flow::H ? (style == MG_VOICE_RING ? 200.f : high * 1.6f) : 0.f, high);
    const float v = std::max(0.f, anim(id, 0, level, level > st(id).a[0] ? 40.f : 10.f)), on = anim(id, 1, speaks ? 1.f : 0.f, 14), t = g->animOn ? g->time : 0;
    if (v > .01f || on > .01f) g->animating = true;
    const Col a = T(MG_COL_ACCENT), b = T(MG_COL_ACCENT2), live = T(MG_COL_SUCCESS);
    auto bars = [&](const Rect& r, int n) { // small columns from the middle outwards
        const float w = std::max(2.f, r.w / ((float)n * 1.8f)), step = n > 1 ? (r.w - w) / (float)(n - 1) : 0;
        for (int k = 0; k < n; k++) {
            const float mid = 1 - fabsf((float)k / std::max(1.f, (float)n - 1) - .5f) * 1.3f, wave = .55f + .45f * sinf(t * (7 + (float)(k % 3) * 2.3f) + (float)k * 1.9f), h = std::max(w, r.h * clampf(v * 1.3f * mid * wave, 0, 1));
            rect({r.x + step * (float)k, r.cy() - h * .5f, w, h}, w * .5f, mix(T(MG_COL_TEXT_FAINT), mix(a, b, (float)k / (float)n), on));
        }
    };
    if (style == MG_VOICE_RING) {
        const float size = high - 8, cx = o.x + high * .5f, cy = o.cy();
        if (on > .01f) { circle(cx, cy, size * .5f + 1.5f + 6 * v, fade(live, .22f * on)); arc(cx, cy, size * .5f + 2.5f, 2.2f, 0, 2 * PI - .001f, fade(live, on), fade(live, on)); }
        face(std::string(label, label_end(label)), cx, cy, size - 3, 0);
        const bool two = detail && *detail;
        const float x = o.x + high + 8, room = o.r() - x - 34;
        text_fit(x, two ? cy - 8 : cy, room, fsz(), 1, T(MG_COL_TEXT), label, label_end(label));
        if (two) text_fit(x, cy + 9, room, fsz() - 1.5f, 0, mix(T(MG_COL_TEXT_DIM), live, on), speaks ? "Speaking" : detail);
        bars({o.r() - 26, cy - 9, 22, 18}, 5);
    } else if (style == MG_VOICE_ORB) {
        const float big = std::min(o.w, high) * .5f, cx = o.cx(), cy = o.cy(), r = big * (.44f + .1f * v);
        for (int k = 3; k > 0; k--) circle(cx, cy, r + big * (.06f + .40f * v) * (float)k / 3 * (1 + .06f * sinf(t * 3 + (float)k)), fade(mix(a, b, (float)k / 3), .10f + .10f * on));
        gradient({cx - r, cy - r, 2 * r, 2 * r}, r, mix(b, {1, 1, 1, 1}, .15f), a, true);
        icon(own && mg_microphone_state() != MG_MIC_ON ? "mic-off" : "mic", cx, cy, r * .8f, T(MG_COL_ON_ACCENT));
    } else if (style == MG_VOICE_LINE) {
        const int n = std::max(12, std::min(120, (int)(o.w / 5)));
        float px = o.x, py = o.cy();
        for (int k = 1; k <= n; k++) {
            const float u = (float)k / (float)n, env = sinf(u * PI), y = o.cy() + (sinf(u * 21 + t * 9) * .6f + sinf(u * 47 - t * 13) * .4f) * env * high * .46f * v, x = o.x + o.w * u;
            line(px, py, x, y, 2, mix(T(MG_COL_TEXT_FAINT), mix(a, b, u), on)); px = x; py = y;
        }
    } else {
        const float tw = named ? std::min(o.w * .5f, text_w(label, label_end(label), fsz(), 0)) + 12 : 0;
        if (named) text_fit(o.x, o.cy(), tw - 8, fsz(), 0, T(MG_COL_TEXT_DIM), label, label_end(label));
        const Rect r{o.x + tw, o.y + 3, std::max(10.f, o.w - tw), high - 6};
        bars(r, std::max(5, std::min(64, (int)(r.w / 9))));
    }
    set_last(id, o, mouse_in(o));
    return speaks;
}

} // extern "C"
