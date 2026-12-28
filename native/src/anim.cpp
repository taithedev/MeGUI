// Animations of forms: keys in time for the properties of controls, how they are written down, and playing them.
#include "form.h"

namespace mg {

const AnimPropInfo ANIM_PROPS[A_COUNT] = {
    {"x", "Move across", "arrow-right", "px", 0, -10000, 10000, false}, {"y", "Move down", "arrow-down", "px", 0, -10000, 10000, false},
    {"w", "Wider by", "maximize", "px", 0, -10000, 10000, false}, {"h", "Higher by", "maximize", "px", 0, -10000, 10000, false},
    {"turn", "Turn", "refresh", "\xC2\xB0", 0, -36000, 36000, false}, {"scale", "Size", "zoom-in", "%", 100, 0, 2000, false},
    {"sx", "Stretch across", "chevrons-right", "%", 100, 0, 2000, false}, {"sy", "Stretch down", "chevrons", "%", 100, 0, 2000, false},
    {"fade", "Opacity", "eye", "%", 100, 0, 100, false},
    {"color", "Text color", "text-size", "", 0, 0, 0, true}, {"accent", "Accent color", "palette", "", 0, 0, 0, true}, {"fill", "Surface color", "square", "", 0, 0, 0, true}, {"edge", "Border color", "square", "", 0, 0, 0, true},
    {"radius", "Corners", "square", "px", 0, 0, 200, false}, {"shadow", "Shadow", "moon", "%", 0, 0, 100, false}, {"glow", "Glow", "sun", "%", 0, 0, 100, false}, {"font", "Text size", "text-size", "px", 14, 6, 72, false},
    {"value", "Value", "sliders", "", 0, -1e6f, 1e6f, false}, {"reveal", "Write or draw", "edit", "%", 100, 0, 100, false},
};
const char* const ANIM_EASES[EASE_COUNT] = {"linear", "in", "out", "inout", "back", "elastic", "bounce", "hold", "curve"};
const char* const ANIM_EVENTS[EV_COUNT] = {"click", "hover", "change"};
const char* const ANIM_REPEATS[3] = {"once", "loop", "swing"};

namespace {
const size_t MOST_KEYS = 4000, MOST_CLIPS = 200;
std::vector<std::string> words(const std::string& s, char by = ' ') {
    std::vector<std::string> o;
    for (size_t p = 0; p < s.size();) { const size_t e = std::min(s.find(by, p), s.size()); if (e > p) o.push_back(s.substr(p, e - p)); p = e + 1; }
    return o;
}
template <class T, size_t N> int index_of(T* const (&list)[N], const std::string& s) { for (size_t k = 0; k < N; k++) if (s == list[k]) return (int)k; return -1; }
bool one_word(const std::string& s) { if (s.empty() || s.size() > 60) return false; for (char c : s) if (!isalnum((u8)c) && c != '_') return false; return true; }
bool earlier(const AnimKey& a, const AnimKey& b) { return a.t < b.t; }
}

int anim_prop(const std::string& id) { for (int k = 0; k < A_COUNT; k++) if (id == ANIM_PROPS[k].id) return k; return -1; }

// The curve of a key: from 0, 0 to 1, 1 with two handles, as in CSS and in every animation program.
static float own_curve(const float* b, float t) {
    float lo = 0, hi = 1, u = t;
    auto at = [](float p1, float p2, float q) { const float r = 1 - q; return 3 * r * r * q * p1 + 3 * r * q * q * p2 + q * q * q; };
    for (int k = 0; k < 20; k++) { const float x = at(b[0], b[2], u); if (fabsf(x - t) < 1e-4f) break; (x < t ? lo : hi) = u; u = (lo + hi) * .5f; }
    return at(b[1], b[3], u);
}
float anim_ease(const AnimKey& k, float t) {
    t = clampf(t, 0, 1);
    if (k.ease == EASE_HOLD) return t >= 1 ? 1.f : 0.f;
    if (k.ease == EASE_OWN) return t <= 0 ? 0.f : t >= 1 ? 1.f : own_curve(k.b, t);
    return ease(k.ease, t);
}
AnimKey anim_at(const AnimTrack& a, float t) { // what the track says at a time
    AnimKey o;
    if (a.keys.empty()) return o;
    if (t <= a.keys.front().t) o = a.keys.front();
    else if (t >= a.keys.back().t) o = a.keys.back();
    else for (size_t k = 1; k < a.keys.size(); k++) if (t < a.keys[k].t) {
        const AnimKey &p = a.keys[k - 1], &q = a.keys[k];
        const float u = anim_ease(p, q.t > p.t ? (t - p.t) / (q.t - p.t) : 1);
        o = p; o.v = p.v + (q.v - p.v) * u;
        auto part = [](float v) { return clampf(v, 0, 1); };
        const Col m = mix(hex(p.c), hex(q.c), u);
        o.c = unhex({part(m.r), part(m.g), part(m.b), part(m.a)});
        break;
    }
    o.t = t;
    return o;
}

AnimTrack* anim_track(FormItem& i, const std::string& clip, int prop, bool make) {
    AnimPart* p = nullptr;
    for (auto& q : i.anim) if (q.clip == clip) p = &q;
    if (!p) { if (!make) return nullptr; i.anim.push_back({clip, {}}); p = &i.anim.back(); }
    for (auto& t : p->tracks) if (t.prop == prop) return &t;
    if (!make) return nullptr;
    size_t at = 0;
    while (at < p->tracks.size() && p->tracks[at].prop < prop) at++;
    return &*p->tracks.insert(p->tracks.begin() + (long)at, AnimTrack{prop, {}});
}
AnimKey& anim_key(AnimTrack& a, float t) { // the key at a time. A new one goes on as the one before it
    for (auto& k : a.keys) if (fabsf(k.t - t) < .005f) return k;
    AnimKey n = a.keys.empty() ? AnimKey() : anim_at(a, t);
    if (!a.keys.empty() && t < a.keys.front().t) n.ease = a.keys.front().ease;
    n.t = t;
    auto it = std::upper_bound(a.keys.begin(), a.keys.end(), n, earlier);
    return *a.keys.insert(it, n);
}
void anim_tidy(FormItem& i) { // no empty tracks, keys in order
    for (auto& p : i.anim) {
        for (auto& t : p.tracks) std::stable_sort(t.keys.begin(), t.keys.end(), earlier);
        p.tracks.erase(std::remove_if(p.tracks.begin(), p.tracks.end(), [](const AnimTrack& t) { return t.keys.empty(); }), p.tracks.end());
    }
    i.anim.erase(std::remove_if(i.anim.begin(), i.anim.end(), [](const AnimPart& p) { return p.tracks.empty(); }), i.anim.end());
}

// ---- as text ------------------------------------------------------------------------------
// A line for each track:   intro x 0=-200,out 0.6=0,back
// Lines of the form:       intro 2 once open        idle 4 loop after=intro

std::string anim_text(const FormItem& i) {
    std::string o;
    for (auto& p : i.anim) for (auto& t : p.tracks) {
        if (t.keys.empty()) continue;
        o += (o.empty() ? "" : "\n") + p.clip + " " + ANIM_PROPS[t.prop].id;
        for (auto& k : t.keys) {
            char c[16]; snprintf(c, sizeof c, "#%08X", k.c);
            o += " " + form_num(k.t) + "=" + (ANIM_PROPS[t.prop].color ? std::string(c) : form_num(k.v));
            if (k.ease == EASE_OWN) o += ",curve/" + form_num(k.b[0]) + "/" + form_num(k.b[1]) + "/" + form_num(k.b[2]) + "/" + form_num(k.b[3]);
            else if (k.ease != MG_EASE_IN_OUT) o += std::string(",") + ANIM_EASES[k.ease];
        }
    }
    return o;
}
void anim_read(FormItem& i, const std::string& s) { // what makes no sense is left out
    i.anim.clear();
    size_t all = 0;
    for (auto& l : form_lines(s)) {
        const auto w = words(l);
        const int prop = w.size() > 2 ? anim_prop(w[1]) : -1;
        if (prop < 0 || !one_word(w[0]) || i.anim.size() > MOST_CLIPS) continue;
        AnimTrack& t = *anim_track(i, w[0], prop, true);
        for (size_t k = 2; k < w.size() && all < MOST_KEYS; k++) {
            const size_t e = w[k].find('='), c = w[k].find(',');
            AnimKey q;
            if (e == w[k].npos || !form_read_num(w[k].substr(0, e), q.t)) continue;
            const std::string v = w[k].substr(e + 1, c == w[k].npos ? c : c - e - 1);
            if (ANIM_PROPS[prop].color ? !form_read_color(v, q.c) : !form_read_num(v, q.v)) continue;
            q.t = clampf(q.t, 0, 600);
            if (!ANIM_PROPS[prop].color) q.v = clampf(q.v, ANIM_PROPS[prop].lo, ANIM_PROPS[prop].hi);
            if (c != w[k].npos) {
                const auto how = words(w[k].substr(c + 1), '/');
                const int n = how.empty() ? -1 : index_of(ANIM_EASES, how[0]);
                if (n >= 0) q.ease = n;
                if (n == EASE_OWN) { for (size_t b = 0; b < 4 && b + 1 < how.size(); b++) form_read_num(how[b + 1], q.b[b]); q.b[0] = clampf(q.b[0], 0, 1); q.b[2] = clampf(q.b[2], 0, 1); q.b[1] = clampf(q.b[1], -3, 4); q.b[3] = clampf(q.b[3], -3, 4); }
            }
            t.keys.push_back(q); all++;
        }
    }
    anim_tidy(i);
}
std::string plays_text(const FormItem& i) { std::string o; for (auto& p : i.plays) o += (o.empty() ? "" : "\n") + std::string(ANIM_EVENTS[p.first]) + " " + p.second; return o; }
void plays_read(FormItem& i, const std::string& s) {
    i.plays.clear();
    for (auto& l : form_lines(s)) { const auto w = words(l); const int e = w.size() == 2 ? index_of(ANIM_EVENTS, w[0]) : -1; if (e >= 0 && one_word(w[1]) && i.plays.size() < 20) i.plays.push_back({e, w[1]}); }
}
std::string clips_text(const Form& f) {
    std::string o;
    for (auto& c : f.clips) o += (o.empty() ? "" : "\n") + c.name + " " + form_num(c.length) + " " + ANIM_REPEATS[c.repeat] + (c.open ? " open" : "") + (c.after.empty() ? "" : " after=" + c.after);
    return o;
}
void clips_read(Form& f, const std::string& s) {
    f.clips.clear();
    for (auto& l : form_lines(s)) {
        const auto w = words(l);
        FormClip c;
        if (w.empty() || !one_word(w[0]) || f.clip(w[0]) || f.clips.size() >= MOST_CLIPS) continue;
        c.name = w[0];
        for (size_t k = 1; k < w.size(); k++) {
            const int r = index_of(ANIM_REPEATS, w[k]);
            float n = 0;
            if (r >= 0) c.repeat = r;
            else if (w[k] == "open") c.open = true;
            else if (w[k].compare(0, 6, "after=") == 0 && one_word(w[k].substr(6))) c.after = w[k].substr(6);
            else if (form_read_num(w[k], n)) c.length = clampf(n, .05f, 600);
        }
        f.clips.push_back(c);
    }
}

// ---- playing ------------------------------------------------------------------------------

bool form_play(Form& f, const std::string& clip, int way, float from) {
    FormClip* c = f.clip(clip);
    if (!c) return false;
    ClipRun r;
    r.clip = clip; r.way = way < 0 ? -1 : 1;
    for (size_t k = 0; k < f.runs.size(); k++) if (f.runs[k].clip == clip) { if (from < 0) r.t = f.runs[k].t; f.runs.erase(f.runs.begin() + (long)k); break; }
    if (from >= 0) r.t = clampf(from, 0, c->length); // below 0: go on from where it is
    f.runs.push_back(r); // the one that was started last counts
    if (g) g->animating = true;
    return true;
}
bool form_stop(Form& f, const std::string& clip) {
    const size_t n = f.runs.size();
    f.runs.erase(std::remove_if(f.runs.begin(), f.runs.end(), [&](const ClipRun& r) { return clip.empty() || r.clip == clip; }), f.runs.end());
    return n != f.runs.size();
}
void form_advance(Form& f) { // once a frame
    if (f.drawn == g->frame) return;
    const bool again = f.drawn < g->frame - 1 || f.drawn > g->frame;
    f.drawn = g->frame;
    if (again) { f.runs.clear(); for (auto& c : f.clips) if (c.open) form_play(f, c.name); } // shown for the first time, or again after it was hidden
    std::vector<std::string> next;
    for (size_t k = 0; k < f.runs.size();) {
        ClipRun& r = f.runs[k];
        const FormClip* c = f.clip(r.clip);
        if (!c) { f.runs.erase(f.runs.begin() + (long)k); continue; }
        k++;
        if (r.done || r.paused) continue;
        if (!g->animOn) { r.t = r.way > 0 && !c->repeat ? c->length : 0; r.done = true; if (!c->repeat && r.way > 0) next.push_back(r.clip); continue; } // people who want no motion see how it ends
        r.t += g->dt * (float)r.way;
        g->animating = true;
        if (r.way < 0) { if (r.t <= 0) { r.t = 0; r.done = true; } continue; }
        if (c->repeat == 1) r.t = fmodf(r.t, c->length);
        else if (c->repeat == 2) r.t = fmodf(r.t, 2 * c->length);
        else if (r.t >= c->length) { r.t = c->length; r.done = true; next.push_back(r.clip); }
    }
    f.runs.erase(std::remove_if(f.runs.begin(), f.runs.end(), [](const ClipRun& r) { return r.done && r.way < 0; }), f.runs.end());
    for (auto& n : next) for (auto& c : f.clips) if (c.after == n && c.name != n) form_play(f, c.name);
}

static void add_part(Pose& p, const FormItem& i, const std::string& clip, float t) {
    for (auto& q : i.anim) if (q.clip == clip) for (auto& a : q.tracks) {
        if (a.keys.empty()) continue;
        const AnimKey k = anim_at(a, t);
        p.any = true;
        p.has |= 1u << a.prop;
        const unsigned c = k.c ? k.c : 0x01010100u;
        switch (a.prop) {
        case A_X: p.x = k.v; break; case A_Y: p.y = k.v; break; case A_W: p.w = k.v; break; case A_H: p.h = k.v; break;
        case A_TURN: p.turn = k.v; break; case A_SCALE: p.scale = std::max(0.f, k.v) / 100; break; case A_SX: p.sx = std::max(0.f, k.v) / 100; break; case A_SY: p.sy = std::max(0.f, k.v) / 100; break;
        case A_FADE: p.fade = clampf(k.v, 0, 100) / 100; break;
        case A_COLOR: p.look.color = c; break; case A_ACCENT: p.look.accent = c; break; case A_FILL: p.look.fill = c; break; case A_EDGE: p.look.edge = c; break;
        case A_RADIUS: p.look.radius = std::max(0.f, k.v); break; case A_SHADOW: p.look.shadow = clampf(k.v, 0, 100); break; case A_GLOW: p.look.glow = clampf(k.v, 0, 100); break; case A_FONT: p.look.font = clampf(k.v, 6, 72); break;
        case A_VALUE: p.value = k.v; break; case A_REVEAL: p.reveal = clampf(k.v, 0, 100) / 100; break;
        default: break;
        }
    }
}
Pose form_pose(const Form& f, const FormItem& i, const FormView& view) {
    Pose p;
    p.look = i.look;
    p.value = i.num[0];
    if (i.anim.empty()) return p;
    if (view.design) { if (view.clip) add_part(p, i, *view.clip, view.time); return p; }
    for (auto& r : f.runs) if (const FormClip* c = f.clip(r.clip)) add_part(p, i, r.clip, c->repeat == 2 && r.t > c->length ? 2 * c->length - r.t : r.t);
    return p;
}

// ---- drawings and particles -----------------------------------------------------------------

std::vector<Stroke> strokes_read(const std::string& s) { // a line for each:   #3B82F6FF 4 120,300 140,310 ...   from 0 to 1000 across and down
    std::vector<Stroke> o;
    size_t n = 0;
    for (auto& l : form_lines(s)) {
        const auto w = words(l);
        Stroke q;
        if (w.size() < 3 || !form_read_color(w[0], q.color) || !form_read_num(w[1], q.width)) continue;
        q.width = clampf(q.width, .5f, 100);
        for (size_t k = 2; k < w.size() && n < 20000; k++, n++) { const size_t c = w[k].find(','); float x = 0, y = 0; if (c != w[k].npos && form_read_num(w[k].substr(0, c), x) && form_read_num(w[k].substr(c + 1), y)) q.at.push_back({clampf(x, -4000, 5000), clampf(y, -4000, 5000)}); }
        if (!q.at.empty()) o.push_back(q);
    }
    return o;
}
std::string strokes_text(const std::vector<Stroke>& v) {
    std::string o;
    for (auto& s : v) { char c[16]; snprintf(c, sizeof c, "#%08X", s.color); o += (o.empty() ? "" : "\n") + std::string(c) + " " + form_num(s.width); for (auto& p : s.at) o += " " + std::to_string((int)lroundf(p.first)) + "," + std::to_string((int)lroundf(p.second)); }
    return o;
}
void strokes_draw(const std::vector<Stroke>& v, const Rect& r, float reveal) { // reveal: how much of it is drawn already, in the order it was made
    std::vector<std::pair<float, float>> p;
    float all = 0, done = 0;
    auto smooth = [&](const Stroke& s) { // a soft curve through the points
        p.clear();
        auto at = [&](size_t k) { return std::pair<float, float>{r.x + s.at[k].first * r.w / 1000, r.y + s.at[k].second * r.h / 1000}; };
        const size_t n = s.at.size();
        for (size_t k = 0; k + 1 < n; k++) {
            const auto a = at(k ? k - 1 : 0), b = at(k), c = at(k + 1), d = at(std::min(k + 2, n - 1));
            const int steps = std::max(1, std::min(8, (int)(hypotf(c.first - b.first, c.second - b.second) / 6)));
            for (int q = 0; q < steps; q++) {
                const float t = (float)q / (float)steps, t2 = t * t, t3 = t2 * t;
                auto mid = [&](float w, float x, float y, float z) { return .5f * (2 * x + (y - w) * t + (2 * w - 5 * x + 4 * y - z) * t2 + (3 * x - w - 3 * y + z) * t3); };
                p.push_back({mid(a.first, b.first, c.first, d.first), mid(a.second, b.second, c.second, d.second)});
            }
        }
        p.push_back(at(n - 1));
    };
    auto length = [&] { float l = 1; for (size_t k = 1; k < p.size(); k++) l += hypotf(p[k].first - p[k - 1].first, p[k].second - p[k - 1].second); return l; }; // a dot counts too
    if (reveal < 1) for (auto& s : v) { smooth(s); all += length(); }
    const float stop = all * reveal;
    for (auto& s : v) {
        if (reveal < 1 && done >= stop) return;
        smooth(s);
        const Col c = hex(s.color);
        if (p.size() == 1) circle(p[0].first, p[0].second, s.width * .5f, c);
        done += 1;
        for (size_t k = 1; k < p.size(); k++) {
            const float l = hypotf(p[k].first - p[k - 1].first, p[k].second - p[k - 1].second);
            float u = 1;
            if (reveal < 1) { if (done >= stop) return; u = l > 0 ? std::min(1.f, (stop - done) / l) : 1; }
            line(p[k - 1].first, p[k - 1].second, lerpf(p[k - 1].first, p[k].first, u), lerpf(p[k - 1].second, p[k].second, u), s.width, c);
            done += l;
        }
    }
}

const ParticleSetting PARTICLE_SETTINGS[] = {
    {"amount", "How many", 1, 400, 60, "%.0f", &Particles::amount}, {"life", "Live for", .1f, 10, 1.6f, "%.1f s", &Particles::life}, {"speed", "Speed", 0, 800, 120, "%.0f", &Particles::speed},
    {"way", "Direction", 0, 360, 270, "%.0f\xC2\xB0", &Particles::way}, {"spread", "Spread", 0, 360, 60, "%.0f\xC2\xB0", &Particles::spread}, {"fall", "Fall", -600, 600, 0, "%.0f", &Particles::fall}, {"drag", "Slow down", 0, 8, 0, "%.1f", &Particles::drag},
    {"size", "Size at first", 0, 60, 7, "%.0f", &Particles::size}, {"end", "Size at the end", 0, 60, 0, "%.0f", &Particles::end}, {"vary", "Different sizes", 0, 100, 40, "%.0f%%", &Particles::vary},
    {"area", "From an area", 0, 100, 0, "%.0f%%", &Particles::area}, {"sway", "Sway", 0, 60, 0, "%.0f", &Particles::sway}, {"spin", "Turning", 0, 720, 0, "%.0f", &Particles::spin}, {"glow", "Glow", 0, 100, 60, "%.0f%%", &Particles::glow},
};
const int PARTICLE_SETTING_COUNT = (int)(sizeof PARTICLE_SETTINGS / sizeof *PARTICLE_SETTINGS);
const char* const PARTICLE_SHAPES = "dot|streak|square|star|ring|heart";
Particles particles_read(const std::string& s) { // amount=60 life=1.6 color=#FFAA00FF color2=#FF000000 shape=1
    Particles p;
    for (auto& w : words(s)) {
        const size_t e = w.find('=');
        if (e == w.npos) continue;
        const std::string k = w.substr(0, e), v = w.substr(e + 1);
        float n = 0;
        if (k == "color") form_read_color(v, p.color); else if (k == "color2") form_read_color(v, p.color2);
        else if (form_read_num(v, n)) { if (k == "shape") p.shape = (int)clampf(n, 0, 5); for (auto& q : PARTICLE_SETTINGS) if (k == q.id) p.*q.at = clampf(n, q.lo, q.hi); }
    }
    return p;
}
std::string particles_text(const Particles& p) {
    char c[64];
    snprintf(c, sizeof c, "color=#%08X color2=#%08X shape=%d", p.color, p.color2, p.shape);
    std::string o = c;
    for (auto& q : PARTICLE_SETTINGS) if (p.*q.at != q.usual) o += std::string(" ") + q.id + "=" + form_num(p.*q.at);
    return o;
}
// Where each one is depends on the time alone, so it can be played, stopped and moved through like everything else.
void particles_draw(const Particles& p, const Rect& r, float strength, float t, int seed) {
    auto rnd = [&](int i, int k) { u32 h = (u32)(i + seed * 131) * 374761393u + (u32)k * 668265263u; h = (h ^ (h >> 13)) * 1274126177u; return ((h ^ (h >> 16)) & 0xFFFFFF) / 16777216.f; };
    const int n = (int)(p.amount * clampf(strength, 0, 100) / 100 + .5f);
    const float em = g->emit;
    const Col a = hex(p.color), b = hex(p.color2);
    g->emit = p.glow / 100;
    for (int i = 0; i < n; i++) {
        const float s = t / p.life + rnd(i, 1), u = s - floorf(s), age = u * p.life;
        const int again = (int)floorf(s) * 7 + 3; // another way every time
        const float way = (p.way + (rnd(i, again) - .5f) * p.spread) * PI / 180, v = p.speed * (.6f + .8f * rnd(i, again + 1));
        const float d = p.drag > .01f ? (1 - expf(-p.drag * age)) / p.drag : age;
        const float x = r.cx() + (rnd(i, again + 2) - .5f) * r.w * p.area / 100 + cosf(way) * v * d + sinf(age * 4 + (float)i) * p.sway, y = r.cy() + (rnd(i, again + 3) - .5f) * r.h * p.area / 100 + sinf(way) * v * d + .5f * p.fall * age * age;
        const float q = std::max(0.f, lerpf(p.size, p.end, u)) * (1 - p.vary / 100 * rnd(i, 4)) * .5f, turn = p.spin * age * (rnd(i, 5) > .5f ? 1.f : -1.f) + 360 * rnd(i, 6);
        const Col c = fade(mix(a, b, u), std::min({1.f, u * 12, (1 - u) * 5}));
        if (q < .1f) continue;
        const size_t from = g->dl->v.size();
        switch (p.shape) {
        case 1: { const float vx = cosf(way) * v * expf(-p.drag * age), vy = sinf(way) * v * expf(-p.drag * age) + p.fall * age, l = std::max(1.f, hypotf(vx, vy)), w = q * 2 + l * .05f; line(x - vx / l * w, y - vy / l * w, x, y, std::max(.6f, q * .7f), c); break; }
        case 2: rect({x - q, y - q, q * 2, q * 2}, q * .2f, c); break;
        case 3: figure({x - q, y - q, q * 2, q * 2}, 5, .45f, c, c, 0, 0, 0, c); break;
        case 4: border({x - q, y - q, q * 2, q * 2}, q, std::max(1.f, q * .2f), c); break;
        case 5: figure({x - q, y - q, q * 2, q * 2}, FIG_HEART, 1, c, c, 0, 0, 0, c); break;
        default: circle(x, y, q, c); break;
        }
        if (p.spin > 0 && p.shape > 1 && p.shape != 4) { Turn w; w.angle = turn; transform(*g->dl, from, x, y, w, g->clips.back()); }
    }
    g->emit = em;
    if (g->animOn) g->effects = true;
}

} // namespace mg

using namespace mg;

extern "C" {
int mg_form_play(const char* form, const char* animation) { Form* f = form_get(form); return f && animation && form_play(*f, animation); }
int mg_form_play_back(const char* form, const char* animation) { Form* f = form_get(form); const FormClip* c = f && animation ? f->clip(animation) : nullptr; if (!c) return 0; bool runs = false; for (auto& r : f->runs) runs = runs || r.clip == animation; return form_play(*f, animation, -1, runs ? -1 : c->length); }
int mg_form_stop(const char* form, const char* animation) { Form* f = form_get(form); return f && form_stop(*f, animation ? animation : ""); }
int mg_form_seek(const char* form, const char* animation, float seconds) {
    Form* f = form_get(form);
    if (!f || !animation || !std::isfinite(seconds) || !form_play(*f, animation, 1, std::max(0.f, seconds))) return 0;
    f->runs.back().paused = true;
    return 1;
}
int mg_form_playing(const char* form, const char* animation) { Form* f = form_get(form); if (f) for (auto& r : f->runs) if (!r.done && !r.paused && (!animation || !*animation || r.clip == animation)) return 1; return 0; }
const char* mg_form_animation(const char* form, int index) { static std::string o; Form* f = form_get(form); o = f && index >= 0 && index < (int)f->clips.size() ? f->clips[(size_t)index].name : ""; return o.c_str(); }
}
