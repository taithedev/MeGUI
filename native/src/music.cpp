// Soundtracks: short pieces that repeat without a gap, and the sound of places. Nothing is recorded: everything is worked out here when it is first needed.
#include "internal.h"
#include "music.h"

namespace mg {
namespace {

constexpr int RATE = 32000;
enum { PAD = 1, PLUCK = 2, BELL = 4, KEYS = 8, SAWS = 16, CHIP = 32, ORGAN = 64, STRINGS = 128, GUITAR = 256, FLUTE = 512, MARIMBA = 1024 }; // what plays the chords and the melody
struct Song {
    const char *name, *group, *about;
    float bpm, swing;          // swing: how late every second eighth is, 0 to .4
    int key;                   // the lowest note, as in MIDI
    const char* chords;        // one for each bar: steps above the key, m = minor, 7 = seventh, 9 = open
    int chord, lead, seed;     // what plays them; the seed chooses the melody
    float busy;                // how many notes the melody has, 0 to 1
    const char *kick, *snare, *hat, *bass; // 16 steps: x loud, o soft
    float echo, warm;          // warm: how much of the high sounds is taken away, 0 to 1
};
const Song SONGS[] = {
    {"calm", "Quiet", "Slow chords and a few bells", 64, 0, 48, "0 9m 5 7", PAD, BELL, 3, .25f, "", "", "", "x...............", .5f, .6f},
    {"focus", "Quiet", "For work: nothing in it asks for attention", 78, 0, 45, "0m9 8 3 10", PAD, PLUCK, 8, .35f, "x.......x.......", "", "", "x.......x.......", .35f, .6f},
    {"piano", "Quiet", "A piano alone in a room", 70, .04f, 48, "0 7 9m 5 0 4m 5 7", KEYS, KEYS, 12, .45f, "", "", "", "", .4f, .35f},
    {"dream", "Quiet", "Strings and bells, half asleep", 58, 0, 50, "0 4m 5 5m", STRINGS, BELL, 21, .3f, "", "", "", "x...............", .6f, .5f},
    {"lofi", "Beats", "A lazy beat with warm keys", 78, .28f, 46, "0m7 5m7 10 3", KEYS, PLUCK, 5, .4f, "x.....x..x......", "....x.......x..o", "o.o.o.o.o.o.o.o.", "x.....x...x.....", .25f, .75f},
    {"cafe", "Beats", "Swinging keys and a walking bass", 104, .33f, 43, "0m7 5 10 3 8 2m 7 7", KEYS, KEYS, 17, .5f, "x.......x.......", "", "x...x.x.x...x.x.", "x...x...x...x...", .15f, .5f},
    {"house", "Beats", "Four on the floor", 122, 0, 45, "0m 8 3 10", ORGAN, PLUCK, 9, .5f, "x...x...x...x...", "....x.......x...", "..x...x...x...x.", "..x...x...x...x.", .3f, .3f},
    {"synthwave", "Beats", "Night, neon and a long road", 96, 0, 45, "0m 0m 8 8 3 3 10 10", SAWS | PAD, SAWS, 14, .4f, "x...x...x...x...", "....x.......x...", "x.x.x.x.x.x.x.x.", "x.x.x.x.x.x.x.x.", .4f, .4f},
    {"trap", "Beats", "Slow and heavy with fast hats", 72, 0, 41, "0m 0m 8 7", BELL, BELL, 31, .3f, "x......x..x.....", "........x.......", "x.xxx.x.x.x.xxxx", "x......x..x.....", .3f, .35f},
    {"menu", "Games", "For a title screen", 88, 0, 48, "0 5 9m 7", PAD | PLUCK, BELL, 2, .5f, "", "", "", "x.......x.......", .45f, .4f},
    {"arcade", "Games", "Square waves, as they used to be", 138, 0, 48, "0 0 5 7", CHIP, CHIP, 4, .8f, "x...x...x...x...", "....x.......x...", "..x...x...x...x.", "x.x.x.x.x.x.x.x.", .1f, .1f},
    {"adventure", "Games", "Strings that go somewhere", 110, 0, 50, "0 7 9m 5 0 7 5 7", STRINGS, STRINGS | PLUCK, 7, .55f, "x.....x.x.......", "", "", "x...x...x...x...", .3f, .3f},
    {"battle", "Games", "Fast, low and in a hurry", 148, 0, 40, "0m 0m 1 0m 0m 0m 8 7", STRINGS, SAWS, 11, .6f, "x..x..x.x..x..x.", "....x.......x...", "x.x.x.x.x.x.x.x.", "x.xxx.xxx.xxx.xx", .15f, .25f},
    {"mystery", "Games", "Something is behind the door", 66, 0, 44, "0m 1 0m 6", PAD, BELL, 26, .3f, "", "", "", "x.......o.......", .6f, .55f},
    {"victory", "Games", "Short, bright and proud", 120, 0, 48, "0 5 7 0", STRINGS | PLUCK, CHIP | BELL, 19, .7f, "x...x...x...x...", "....x.......x.xx", "x.x.x.x.x.x.x.x.", "x...x...x...x...", .2f, .15f},
    {"space", "Games", "Wide and empty", 50, 0, 38, "0 0 2 2 9m 9m 5 5", PAD | STRINGS, BELL, 33, .2f, "", "", "", "x...............", .7f, .5f},
    {"evening", "Quiet", "A nylon guitar on a porch", 72, .06f, 45, "0m9 5m 10 3", GUITAR, GUITAR, 41, .45f, "", "", "", "x.......o.......", .3f, .35f},
    {"morning", "Quiet", "Guitar and a flute, windows open", 84, 0, 48, "0 5 9m 7 0 5 7 0", GUITAR, FLUTE, 52, .4f, "", "", "", "x.......x.......", .35f, .3f},
    {"garden", "Quiet", "Wooden bars and soft strings", 76, 0, 50, "0 9 5 7", STRINGS, MARIMBA, 27, .5f, "", "", "", "x...............", .45f, .45f},
    {"library", "Quiet", "Hardly there", 60, 0, 43, "0m9 8 3 5m", PAD | KEYS, KEYS, 61, .22f, "", "", "", "", .5f, .7f},
    {"snowfall", "Quiet", "Flute over a slow pad", 56, 0, 47, "0m 8 3 10", PAD, FLUTE, 38, .3f, "", "", "", "x...............", .65f, .45f},
    {"rooftop", "Beats", "Guitar over a relaxed beat", 86, .2f, 45, "0m9 5m7 8 10", GUITAR, FLUTE, 71, .35f, "x.....o.x.......", "....x.......x...", "o.o.o.oxo.o.o.o.", "x.....x.x.....o.", .25f, .5f},
    {"night bus", "Beats", "Keys, a low bass and brushed hats", 92, .24f, 41, "0m7 0m7 8 7 0m7 5m7 10 3", KEYS, BELL, 64, .3f, "x..o....x.......", "....x..o....x...", "x.oox.oox.oox.oo", "x..x....x..x....", .3f, .6f},
    {"bossa", "Beats", "A guitar by the sea", 118, 0, 45, "0m9 5m7 7 0m9 3 8 7 0m", GUITAR, FLUTE, 45, .45f, "x..xx..xx..xx..x", "", "o.o.o.o.o.o.o.o.", "x.....x.x.....x.", .2f, .4f},
    {"garage", "Beats", "Skips where you expect a step", 130, .18f, 43, "0m7 8 3 10", ORGAN, PLUCK, 83, .45f, "x.........x..x..", "....x.......x...", "..x..xx...x..xx.", "x..x..x...x..x..", .25f, .35f},
    {"drive", "Beats", "Steady, for long work", 112, 0, 40, "0m 3 10 5", SAWS | PAD, PLUCK, 90, .4f, "x...x...x...x...", "....x.......x...", "..xo..xo..xo..xo", "x.xxx.xxx.xxx.xx", .35f, .45f},
    {"village", "Games", "A market in the morning", 96, 0, 48, "0 5 0 7 9m 5 7 0", GUITAR, FLUTE, 34, .65f, "x.......x.......", "", "..x...x...x...x.", "x...x...x...x...", .2f, .2f},
    {"workshop", "Games", "Building things, one at a time", 104, 0, 46, "0 3 5 0 0 3 10 5", MARIMBA, MARIMBA, 55, .6f, "x.......x..x....", "....o.......o...", "x.o.x.o.x.o.x.o.", "x.....x...x.....", .2f, .25f},
    {"jungle", "Games", "Wood, skins and leaves", 120, 0, 43, "0m 0m 10 0m 8 10 0m 0m", MARIMBA, FLUTE, 77, .5f, "x..x..x...x.x...", "......x.......x.", "xoxoxoxoxoxoxoxo", "x..x..x...x.....", .3f, .25f},
    {"castle", "Games", "Stone halls and long strings", 72, 0, 45, "0m 10 8 7 0m 3 8 7", STRINGS, FLUTE, 88, .35f, "x...............", "", "", "x.......x.......", .55f, .35f},
    {"boss", "Games", "The one before the last door", 160, 0, 38, "0m 0m 8 10 0m 1 0m 7", STRINGS | SAWS, SAWS, 97, .7f, "x.x...x.x.x...x.", "....x.......x..x", "x.x.x.x.x.x.x.x.", "x.xxx.xxx.xxx.xx", .15f, .2f},
    {"credits", "Games", "It is over, and it went well", 80, 0, 48, "0 4m 5 7 9m 4m 5 7", STRINGS | KEYS, KEYS, 73, .45f, "x.......x.......", "....o.......o...", "", "x.......x.......", .45f, .3f},
    {"holiday", "Games", "Small bells and snow", 112, 0, 53, "0 5 7 0 9m 2m 7 0", PLUCK, BELL, 6, .7f, "", "", "x.x.x.x.x.x.x.x.", "x.......x.......", .3f, .1f},
};
struct Place { const char *name, *about; };
const Place PLACES[] = {{"rain", "Rain on a window"}, {"ocean", "Waves that come and go"}, {"wind", "Wind between trees"}, {"fire", "A fire that crackles"}, {"stream", "Water over stones"}, {"night", "Crickets in the dark"}, {"thunder", "Rain with thunder far away"}, {"waterfall", "Close to falling water"}, {"engine room", "Something large, far below"}, {"train ride", "Wheels on rails"}};

struct Random { u32 s; float operator()() { s = s * 1664525u + 1013904223u; return (float)(s >> 8) / 16777216.f; } }; // 0 to 1
struct Tape { // both ends are glued together: what is written past the end continues at the start
    std::vector<float> l, r;
    explicit Tape(size_t n) : l(n), r(n) {}
    void add(size_t at, float v, float pan) { const size_t k = at % l.size(); l[k] += v * (1 - pan) * .5f; r[k] += v * (1 + pan) * .5f; }
};
const int WALK[] = {0, 4, 7, 9};
float hz_of(float note) { return 440 * powf(2, (note - 69) / 12); }

void note(Tape& t, int how, float start, float seconds, float midi, float volume, float pan) {
    const float hz = hz_of(midi), stay = how == PAD || how == STRINGS || how == ORGAN || how == SAWS || how == FLUTE ? seconds : seconds * 1.2f + .5f;
    const float in = how == PAD ? .5f : how == STRINGS ? .14f : how == SAWS ? .02f : how == FLUTE ? .07f : .004f, tail = how == PAD ? .9f : how == STRINGS ? .3f : how == FLUTE ? .16f : .08f;
    const size_t from = (size_t)(start * RATE), n = (size_t)((stay + tail) * RATE);
    if (how == GUITAR) { // a string: noise that goes around and loses its high part each time
        const float period = RATE / hz;
        const size_t len = std::max<size_t>(2, (size_t)period);
        const float part = period - (float)len; // between two samples, or high notes would be out of tune
        std::vector<float> line(len + 1);
        Random hand{(u32)(start * 977) * 31u + (u32)(midi * 13) + 7u};
        float soft = 0;
        for (float& v : line) { soft += (hand() * 2 - 1 - soft) * .45f; v = soft; }
        float mean = 0; for (float v : line) mean += v / (float)line.size();
        for (float& v : line) v -= mean;
        const float keep = powf(.001f, period / RATE / (2.6f - std::min(1.6f, (midi - 40) * .025f)));
        size_t at = 0; float last = 0, body = 0;
        for (size_t k = 0; k < n; k++) {
            const float s = (float)k / RATE, a = line[at % line.size()], b = line[(at + line.size() - 1) % line.size()], x = a * (1 - part) + b * part;
            line[at % line.size()] = (x * .6f + last * .4f) * keep; last = x; at++;
            body += (x - body) * .12f;
            t.add(from + k, (x * .8f + body * .9f) * std::min(1.f, s / .002f) * std::min(1.f, (stay + tail - s) / tail) * volume * 1.5f, pan);
        }
        return;
    }
    Random breath{(u32)(start * 3001) + (u32)midi};
    double p = 0, q = 0, o = 0;
    float low = 0;
    const float open = std::min(.9f, 1 - expf(-2 * PI * std::min(hz * (how == SAWS ? 5.f : 3.f), 9000.f) / RATE));
    for (size_t k = 0; k < n; k++) {
        const float s = (float)k / RATE, env = std::min(1.f, s / in) * std::min(1.f, (stay + tail - s) / tail);
        p += hz / RATE; q += hz * 1.0045 / RATE; o += hz * .9958 / RATE;
        p -= floor(p); q -= floor(q); o -= floor(o);
        const float a = (float)p, b = (float)q, c = (float)o;
        float v = 0;
        switch (how) {
        case PAD: v = (2 * a - 1 + 2 * b - 1 + 2 * c - 1) * .3f; low += (v - low) * open * .5f; v = low; break;
        case STRINGS: v = (2 * b - 1 + 2 * c - 1) * .4f * (1 + .12f * sinf(2 * PI * 5.2f * s)); low += (v - low) * open; v = low * .8f; break;
        case SAWS: v = (2 * a - 1 + 2 * b - 1) * .4f * expf(-1.2f * s); low += (v - low) * open; v = low; break;
        case CHIP: v = (a < .25f ? .5f : -.17f) * expf(-3 * s); break;
        case ORGAN: v = (sinf(2 * PI * a) + .5f * sinf(4 * PI * a) + .25f * sinf(6 * PI * a)) * .4f * (s < .22f ? 1.f : std::max(0.f, 1 - (s - .22f) * 8)); break;
        case BELL: v = sinf(2 * PI * a + 1.8f * expf(-4 * s) * sinf(2 * PI * fmodf(a * 3.01f + s * .1f, 1))) * expf(-2.6f * s) * .7f; break;
        case KEYS: v = (sinf(2 * PI * a + .9f * expf(-6 * s) * sinf(2 * PI * a)) + .25f * sinf(4 * PI * b) * expf(-3 * s)) * expf(-1.9f * s) * .7f; break;
        case FLUTE: { const float shake = .0035f * std::min(1.f, s * 2) * sinf(2 * PI * 5 * s); low += (breath() * 2 - 1 - low) * .25f; const float w = 2 * PI * (a + shake * 8); v = (sinf(w) + .22f * sinf(2 * w) + .07f * sinf(3 * w) + low * .10f) * .42f * (.9f + .1f * sinf(2 * PI * 5 * s)); break; }
        case MARIMBA: v = (sinf(2 * PI * a) * expf(-5.5f * s) + .3f * sinf(2 * PI * fmodf(a * 4, 1)) * expf(-16 * s) + .1f * sinf(2 * PI * fmodf(a * 10, 1)) * expf(-40 * s)) * .85f; break;
        default: v = (sinf(2 * PI * a) + .4f * sinf(4 * PI * a) * expf(-9 * s) + .2f * sinf(6 * PI * a) * expf(-14 * s)) * expf(-5 * s) * .7f; break; // plucked
        }
        t.add(from + k, v * env * volume, pan);
    }
}
void voices(Tape& t, int which, float start, float seconds, float midi, float volume, float pan) { for (int k = 1; k <= MARIMBA; k <<= 1) if (which & k) note(t, k, start, seconds, midi, volume, pan); }
void drum(Tape& t, char what, float start, float volume, Random& rnd) {
    const size_t from = (size_t)(start * RATE);
    if (what == 'k') { double p = 0; for (size_t k = 0; k < (size_t)(.32f * RATE); k++) { const float s = (float)k / RATE; p += (48 + 130 * expf(-32 * s)) / RATE; t.add(from + k, sinf(2 * PI * (float)(p - floor(p))) * expf(-9 * s) * std::min(1.f, (.32f - s) * 20) * volume, 0); } return; }
    const float len = what == 's' ? .20f : .05f, down = what == 's' ? 18.f : 80.f;
    float last = 0;
    for (size_t k = 0; k < (size_t)(len * RATE); k++) {
        const float s = (float)k / RATE, white = rnd() * 2 - 1, high = white - last;
        last = white;
        t.add(from + k, ((what == 's' ? white * .5f + sinf(2 * PI * 190 * s) * .5f * expf(-20 * s) : high * .35f)) * expf(-down * s) * std::min(1.f, s * 2000) * volume, what == 's' ? 0.f : .25f);
    }
}
void finish(Tape& t, float echo, float seconds, float warm, float loud, float room = 0) {
    const size_t n = t.l.size(), d = std::max<size_t>(1, (size_t)(seconds * RATE)) % n;
    if (echo > 0) for (int round = 0; round < 2; round++) { // the second time around, the echo of the end is already in the start
        const std::vector<float> l = t.l, r = t.r;
        const float by = round ? echo * echo * .5f : echo * .55f;
        for (size_t k = 0; k < n; k++) { const size_t a = (k + n - d) % n; t.l[k] += r[a] * by; t.r[k] += l[a] * by; }
    }
    if (room > 0) { // the walls around it: echoes too close to be heard one by one. Twice around, so the end sounds on in the start
        const int LATE[] = {1187, 1361, 1523, 1759}, SPREAD[] = {241, 83};
        std::vector<float> in(n), wet[2];
        for (size_t k = 0; k < n; k++) in[k] = (t.l[k] + t.r[k]) * .5f;
        for (int side = 0; side < 2; side++) {
            wet[side].assign(n, 0);
            for (int c = 0; c < 4; c++) {
                std::vector<float> line((size_t)(LATE[c] + side * 29)); size_t at = 0; float soft = 0;
                for (int round = 0; round < 2; round++) for (size_t k = round ? 0 : n - std::min<size_t>(n, 3 * RATE); k < n; k++) { const float v = line[at]; soft += (v - soft) * .55f; line[at] = in[k] + soft * .83f; at = (at + 1) % line.size(); if (round) wet[side][k] += v * .25f; }
            }
            for (int len : SPREAD) {
                std::vector<float> line((size_t)(len + side * 13)), was = wet[side]; size_t at = 0;
                for (int round = 0; round < 2; round++) for (size_t k = round ? 0 : n - std::min<size_t>(n, RATE); k < n; k++) { const float v = line[at], x = was[k] + v * .5f; line[at] = x; at = (at + 1) % line.size(); if (round) wet[side][k] = v - x * .5f; }
            }
        }
        for (size_t k = 0; k < n; k++) { t.l[k] += wet[0][k] * room; t.r[k] += wet[1][k] * room; }
    }
    const float open = 1 - expf(-2 * PI * (14000 * powf(.12f, warm)) / RATE);
    for (auto* s : {&t.l, &t.r}) { float low = 0; for (int round = 0; round < 2; round++) for (size_t k = round ? 0 : n - std::min<size_t>(n, 4000); k < n; k++) { low += ((*s)[k] - low) * open; if (round) (*s)[k] = low; } }
    double sum = 0; // as loud as the others, and never too loud
    for (size_t k = 0; k < n; k++) sum += t.l[k] * t.l[k] + t.r[k] * t.r[k];
    const float by = loud / std::max(1e-4f, (float)sqrt(sum / (double)(2 * n)));
    for (auto* s : {&t.l, &t.r}) for (float& v : *s) { v *= by; if (fabsf(v) > .5f) v = (v < 0 ? -1.f : 1.f) * (.5f + .45f * tanhf((fabsf(v) - .5f) / .45f)); }
}

void play_song(const Song& s, std::vector<float>& out) {
    struct Chord { int root; bool minor; char more; };
    std::vector<Chord> chords;
    for (const char* p = s.chords; *p;) { Chord c{atoi(p), false, 0}; while (*p && *p != ' ') { if (*p == 'm') { c.minor = true; if (p[1] == '7' || p[1] == '9') c.more = p[1]; } p++; } while (*p == ' ') p++; chords.push_back(c); }
    int bars = (int)chords.size();
    while ((float)bars * 240 / s.bpm < 20) bars *= 2; // long enough not to be tiring
    const float beat = 60 / s.bpm, step = beat / 4;
    Tape t((size_t)((float)bars * 4 * beat * RATE));
    Random rnd{(u32)s.seed * 7919u + 17u}, noise{99};
    auto when = [&](int bar, int k) { return ((float)bar * 16 + (float)k + (k % 4 == 2 ? s.swing * 2 : 0.f)) * step; };
    // a phrase of two bars: it comes back, and ends in another way each second time
    const int major[] = {0, 2, 4, 7, 9}, minor[] = {0, 3, 5, 7, 10};
    const bool dark = chords[0].minor;
    std::vector<int> phrase[2];
    for (auto& p : phrase) { int at = 5 + (int)(rnd() * 3); for (int k = 0; k < 32; k++) { const bool on = k % 2 == 0 && rnd() < s.busy * (k % 8 == 0 ? 1.5f : k % 4 == 0 ? 1.1f : .7f); if (on) at = std::max(2, std::min(11, at + (int)floorf(rnd() * 5) - 2)); p.push_back(on ? at : -1); } }
    for (int b = 0; b < bars; b++) {
        const Chord& c = chords[(size_t)b % chords.size()];
        const float len = 4 * beat, root = (float)(s.key + c.root), low = root > (float)s.key + 7 ? root - 12 : root;
        std::vector<float> tones = {root, root + (c.minor ? 3 : 4), root + 7};
        if (c.more == '7') tones.push_back(root + 10);
        if (c.more == '9') tones.push_back(root + 14);
        const bool walks = s.chord == PLUCK || s.chord == CHIP || s.chord == BELL || s.chord == MARIMBA || s.chord == GUITAR;
        for (size_t k = 0; k < tones.size(); k++) {
            const float pan = ((float)k / (float)(tones.size() - 1) - .5f) * .7f;
            if (walks) for (int q = (int)k * 2; q < 16; q += (int)tones.size() * 2) voices(t, s.chord, when(b, q), step * 2, tones[k] + 12, .20f, pan);
            else if (s.chord == ORGAN) for (int q : {2, 6, 11, 14}) voices(t, s.chord, when(b, q), step, tones[k] + 12, .16f, pan);
            else if (s.chord == KEYS) { voices(t, s.chord, when(b, 0) + (float)k * .012f, len * .6f, tones[k] + 12, .22f, pan); if (rnd() < .6f) voices(t, s.chord, when(b, 10), len * .3f, tones[k] + 12, .13f, pan); }
            else { voices(t, s.chord & ~(PLUCK | CHIP | GUITAR), (float)b * len, len, tones[k] + 12, .17f, pan); if (s.chord & PLUCK) for (int q = (int)k * 2; q < 16; q += 6) voices(t, PLUCK, when(b, q), step * 2, tones[k] + 24, .11f, pan); }
        }
        const auto& p = phrase[b / 2 % 4 == 3 ? 1 : 0];
        for (int k = 0; k < 16; k++) {
            const int v = p[(size_t)(b % 2 * 16 + k)];
            if (v < 0 || (b / 2 % 4 == 2 && k < 8)) continue; // a breath
            float n = (float)(s.key + 24 + (dark ? minor : major)[v % 5] + (v / 5 - 1) * 12);
            if (k % 8 == 0) { float best = 99; for (float q : tones) for (int o = 0; o < 4; o++) if (fabsf(q + 12.f * (float)o - n) < fabsf(best)) best = q + 12.f * (float)o - n; if (fabsf(best) < 3) n += best; } // on the beat it belongs to the chord
            voices(t, s.lead, when(b, k), step * 3, n, .22f, rnd() * .5f - .25f);
        }
        auto each = [&](const char* line, char what, float loud) { for (int k = 0; line[k]; k++) if (line[k] != '.') drum(t, what, when(b, k), line[k] == 'o' ? loud * .4f : loud, noise); };
        each(s.kick, 'k', .75f); each(s.snare, 's', .5f); each(s.hat, 'h', .45f);
        for (int k = 0; s.bass[k]; k++) if (s.bass[k] != '.') {
            int until = k + 1;
            while (s.bass[until] == '.') until++;
            const float n = s.bpm > 100 && s.swing > .3f ? low + (float)(WALK[k / 4 % 4] - (c.minor && k / 4 == 1)) : low;
            note(t, s.lead == CHIP ? CHIP : until - k > 6 ? KEYS : PLUCK, when(b, k), step * (float)(until - k), n - (n > 46 ? 12.f : 0.f), s.bass[k] == 'o' ? .25f : .45f, 0);
        }
    }
    finish(t, s.echo, beat * .75f, s.warm, .13f, .08f + s.echo * .45f);
    out.resize(t.l.size() * 2);
    for (size_t k = 0; k < t.l.size(); k++) { out[2 * k] = t.l[k]; out[2 * k + 1] = t.r[k]; }
}

void be_there(int place, std::vector<float>& out) {
    const float seconds = 24;
    const size_t n = (size_t)(seconds * RATE), over = RATE * 2;
    const std::string name = PLACES[place].name;
    Tape t(n);
    Random rnd{(u32)place * 1237u + 5u};
    for (int side = 0; side < 2; side++) { // noise that changes; its end is blended into its start
        std::vector<float> s(n + over);
        float a = 0, b = 0, c = 0;
        for (size_t k = 0; k < s.size(); k++) {
            const float w = rnd() * 2 - 1, at = (float)k / RATE;
            auto wave = [&](float times, float phase) { return .5f + .5f * sinf(2 * PI * (times * at / seconds + phase)); }; // whole times, so it fits together
            float v = 0;
            if (name == "rain" || name == "thunder") { a += (w - a) * .55f; b += (a - b) * .05f; v = (a - b) * (.8f + .2f * wave(3, 0)); }
            else if (name == "ocean") { const float swell = powf(wave(3, (float)side * .06f), 2.2f), small = powf(wave(5, .3f), 3); a += (w - a) * (.03f + .22f * swell); b += (w - b) * .012f; v = a * (.25f + 1.5f * swell + .4f * small) + b * 1.4f; }
            else if (name == "wind") { const float f = .012f + .05f * wave(2, 0) * wave(5, .4f + (float)side * .1f); a += (w - a) * f; b += (a - b) * f; c += (b - c) * .002f; v = (b - c) * (4 + 5 * wave(3, .7f)); }
            else if (name == "fire") { a += (w - a) * .02f; b += (a - b) * .02f; v = b * 3.5f * (.8f + .2f * wave(7, 0)); }
            else if (name == "stream") { a += (w - a) * (.18f + .10f * wave(11, (float)side * .3f)); b += (a - b) * .06f; v = (a - b) * (.8f + .2f * wave(5, .2f)); }
            else if (name == "waterfall") { a += (w - a) * .42f; b += (w - b) * .03f; v = a * (.7f + .1f * wave(4, (float)side * .4f)) + b * 1.6f; }
            else if (name == "engine room") { a += (w - a) * .015f; b += (a - b) * .03f; v = b * 5 + .035f * sinf(2 * PI * 48 * at) * (.7f + .3f * wave(6, 0)) + .018f * sinf(2 * PI * 96 * at) * wave(9, .2f); }
            else if (name == "night") { a += (w - a) * .01f; v = a * .6f; }
            else { a += (w - a) * .03f; b += (a - b) * .03f; v = b * 4; } // the train
            s[k] = v;
        }
        for (size_t k = 0; k < n; k++) { const float f = std::min(1.f, (float)k / (float)over); (side ? t.r : t.l)[k] = s[k] * sqrtf(f) + (k < over ? s[n + k] * sqrtf(1 - f) : 0); }
    }
    double power = 0;
    for (size_t k = 0; k < n; k += 7) power += t.l[k] * t.l[k];
    const float bed = (float)sqrt(power / ((double)n / 7)); // the small sounds are as loud as the noise makes sense
    auto tick = [&](float at, float hz, float down, float loud, float pan, float len) { for (size_t k = 0; k < (size_t)(len * RATE); k++) { const float s = (float)k / RATE; t.add((size_t)(at * RATE) + k, sinf(2 * PI * hz * s) * expf(-down * s) * std::min(1.f, s * 900) * loud * bed, pan); } };
    if (name == "rain" || name == "thunder") for (int k = 0; k < 420; k++) tick(rnd() * seconds, 900 + 2600 * rnd(), 120, 1 + 3 * rnd() * rnd(), rnd() * 1.6f - .8f, .05f);
    if (name == "stream") for (int k = 0; k < 700; k++) { const float at = rnd() * seconds, hz = 350 + 900 * rnd(), pan = rnd() * 1.4f - .7f, loud = .5f + 1.6f * rnd() * rnd(); for (size_t q = 0; q < (size_t)(.07f * RATE); q++) { const float s = (float)q / RATE; t.add((size_t)(at * RATE) + q, sinf(2 * PI * hz * s * (1 + 4 * s)) * expf(-40 * s) * std::min(1.f, s * 300) * loud * bed, pan); } }
    if (name == "fire") for (int k = 0; k < 300; k++) { const float at = rnd() * seconds, loud = 2 + 12 * powf(rnd(), 4), pan = rnd() - .5f; float last = 0; for (size_t q = 0; q < (size_t)(.012f * RATE); q++) { const float w = rnd() * 2 - 1; t.add((size_t)(at * RATE) + q, (w - last * .5f) * expf(-(float)q / RATE * 500) * loud * bed, pan); last = w; } }
    if (name == "night") for (int c = 0; c < 5; c++) { const float hz = 3600 + 420 * (float)c, pan = (float)c * .4f - .8f, every = seconds / (float)(14 + 3 * c); for (float at = every * .3f * (float)c; at < seconds; at += every) for (int p = 0; p < 4; p++) tick(at + (float)p * .055f, hz, 45, 3.5f - .4f * (float)c, pan, .05f); }
    if (name == "thunder") for (float at : {3.f, 13.5f}) { float a = 0, b = 0; for (size_t k = 0; k < (size_t)(6 * RATE); k++) { const float s = (float)k / RATE; a += (rnd() * 2 - 1 - a) * .012f; b += (a - b) * .02f; t.add((size_t)(at * RATE) + k, b * 60 * bed * std::min(1.f, s * 3) * expf(-.8f * s) * std::min(1.f, 6 - s) * (.7f + .3f * sinf(s * 9)), at > 5 ? .3f : -.3f); } }
    if (name == "train ride") for (float at = 0; at < seconds - .01f; at += .8f) for (float two : {0.f, .16f}) { float a = 0; for (size_t k = 0; k < (size_t)(.12f * RATE); k++) { const float s = (float)k / RATE; a += (rnd() * 2 - 1 - a) * .08f; t.add((size_t)((at + two) * RATE) + k, (a * 9 + sinf(2 * PI * 85 * s)) * expf(-35 * s) * std::min(1.f, s * 400) * 2.2f * bed, 0); } }
    finish(t, 0, .1f, 0, .09f);
    out.resize(n * 2);
    for (size_t k = 0; k < n; k++) { out[2 * k] = t.l[k]; out[2 * k + 1] = t.r[k]; }
}
constexpr int SONG_COUNT = (int)(sizeof SONGS / sizeof *SONGS), PLACE_COUNT = (int)(sizeof PLACES / sizeof *PLACES);
} // namespace

int music_count() { return SONG_COUNT + PLACE_COUNT; }
const char* music_name(int i) { return i < 0 || i >= music_count() ? "" : i < SONG_COUNT ? SONGS[i].name : PLACES[i - SONG_COUNT].name; }
const char* music_group(int i) { return i < 0 || i >= music_count() ? "" : i < SONG_COUNT ? SONGS[i].group : "Places"; }
const char* music_about(int i) { return i < 0 || i >= music_count() ? "" : i < SONG_COUNT ? SONGS[i].about : PLACES[i - SONG_COUNT].about; }
bool music_make(const std::string& name, std::vector<float>& stereo, int& rate) {
    rate = RATE;
    for (auto& s : SONGS) if (name == s.name) { play_song(s, stereo); return true; }
    for (int k = 0; k < PLACE_COUNT; k++) if (name == PLACES[k].name) { be_there(k, stereo); return true; }
    return false;
}

} // namespace mg
