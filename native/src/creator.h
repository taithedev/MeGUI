// The part of the designer that animates: ready-made moves, a timeline with keys, curves, recording by hand, drawings and particles.
// Only designer.cpp includes it, inside of its namespace.

const int ANIMATE = 4; // the mode, after Design, Write, Preview and Code
struct Move { const char *name, *icon, *group, *keys; };
const Move MOVES[] = {
    {"Fade in", "eye", "Come in", "fade 0=0 0.5=100"},
    {"From the left", "arrow-right", "Come in", "x 0=-160,out 0.6=0\nfade 0=0 0.3=100"},
    {"From the right", "arrow-left", "Come in", "x 0=160,out 0.6=0\nfade 0=0 0.3=100"},
    {"From above", "arrow-down", "Come in", "y 0=-120,out 0.6=0\nfade 0=0 0.3=100"},
    {"From below", "arrow-up", "Come in", "y 0=120,out 0.6=0\nfade 0=0 0.3=100"},
    {"Pop", "maximize", "Come in", "scale 0=0,back 0.5=100\nfade 0=0,linear 0.15=100"},
    {"Drop and bounce", "download", "Come in", "y 0=-260,bounce 0.9=0\nfade 0=0,linear 0.15=100"},
    {"Spin in", "refresh", "Come in", "turn 0=-180,out 0.7=0\nscale 0=0,out 0.7=100\nfade 0=0,linear 0.2=100"},
    {"Unfold", "chevrons", "Come in", "sy 0=0,back 0.5=100\nfade 0=0,linear 0.1=100"},
    {"Elastic", "activity", "Come in", "sx 0=0,elastic 1=100\nsy 0=0,elastic 1.15=100"},
    {"Write or draw", "edit", "Come in", "reveal 0=0,linear 1.2=100"},
    {"Swoop", "send", "Come in", "x 0=-220,out 0.7=0\ny 0=90,out 0.7=0\nturn 0=-14,out 0.7=0\nfade 0=0,linear 0.2=100"},
    {"Roll in", "refresh", "Come in", "x 0=-240,out 0.8=0\nturn 0=-360,out 0.8=0\nfade 0=0,linear 0.2=100"},
    {"Zoom from far", "maximize", "Come in", "scale 0=240,out 0.55=100\nfade 0=0,linear 0.35=100"},
    {"Slam", "download", "Come in", "scale 0=320,in 0.28=94,out 0.4=104 0.52=100\nfade 0=0,linear 0.12=100"},
    {"Stretch in", "chevrons-right", "Come in", "sx 0=0,back 0.5=100\nfade 0=0,linear 0.1=100"},
    {"Hinge", "repeat", "Come in", "turn 0=-70,back 0.7=0\nfade 0=0,linear 0.2=100"},
    {"Rise slowly", "arrow-up", "Come in", "y 0=28,out 1.1=0\nfade 0=0,out 0.9=100"},
    {"Flicker on", "zap", "Come in", "fade 0=0,hold 0.06=80,hold 0.1=10,hold 0.2=90,hold 0.24=30,hold 0.34=100"},
    {"Card flip in", "repeat", "Come in", "sx 0=0,out 0.45=100\nsy 0=92,out 0.45=100\nfade 0=0,linear 0.08=100"},
    {"Spring from below", "arrow-up", "Come in", "y 0=180,elastic 1.1=0\nfade 0=0,linear 0.15=100"},
    {"Pulse", "zap", "Get noticed", "scale 0=100 0.2=112 0.45=100"},
    {"Shake", "chevrons-right", "Get noticed", "x 0=0 0.06=-10 0.14=10 0.22=-8 0.3=8 0.38=-4 0.46=0"},
    {"Wiggle", "refresh", "Get noticed", "turn 0=0 0.1=-8 0.25=8 0.4=-5 0.55=4 0.7=0"},
    {"Jump", "arrow-up", "Get noticed", "y 0=0,hold 0.1=0,out 0.35=-46,in 0.6=0\nsx 0=100 0.1=114 0.35=94 0.6=100 0.68=116 0.82=100\nsy 0=100 0.1=82 0.35=110 0.6=100 0.68=80 0.82=100"},
    {"Jelly", "activity", "Get noticed", "sx 0=100 0.1=125 0.25=80 0.4=112 0.55=95 0.7=100\nsy 0=100 0.1=80 0.25=120 0.4=90 0.55=104 0.7=100"},
    {"Heartbeat", "heart", "Get noticed", "scale 0=100 0.12=118 0.24=100 0.36=118 0.6=100"},
    {"Flash", "sun", "Get noticed", "glow 0=0 0.15=100 0.5=0"},
    {"Flip", "repeat", "Get noticed", "sx 0=100,in 0.2=0,out 0.4=100"},
    {"Nod", "check", "Get noticed", "y 0=0 0.12=8 0.26=0 0.38=6 0.52=0"},
    {"Rubber band", "activity", "Get noticed", "sx 0=100 0.18=128 0.32=82 0.46=114 0.6=96 0.75=100\nsy 0=100 0.18=78 0.32=122 0.46=88 0.6=104 0.75=100"},
    {"Press", "download", "Get noticed", "scale 0=100,out 0.08=92,back 0.32=100"},
    {"Ta-da", "star", "Get noticed", "scale 0=100 0.1=92 0.25=112 0.8=112 0.95=100\nturn 0=0 0.1=-3 0.25=3 0.38=-3 0.51=3 0.64=-3 0.95=0"},
    {"Hop twice", "arrow-up", "Get noticed", "y 0=0,out 0.18=-30,in 0.36=0,out 0.48=-14,in 0.6=0"},
    {"Ring like a bell", "bell", "Get noticed", "turn 0=0 0.08=16 0.22=-14 0.36=11 0.5=-8 0.64=5 0.78=-2 0.9=0"},
    {"Blink", "eye", "Get noticed", "fade 0=100,hold 0.15=20,hold 0.3=100,hold 0.45=20,hold 0.6=100"},
    {"No, no", "x", "Get noticed", "x 0=0 0.09=-16 0.25=16 0.41=-10 0.57=0\naccent 0=#E5484DFF,hold 0.57=#E5484DFF"},
    {"Shockwave", "sun", "Get noticed", "scale 0=100,out 0.09=122,out 0.45=100\nglow 0=0 0.09=100 0.45=0"},
    {"Float", "arrow-up", "All the time", "y 0=0 1=-10 2=0"},
    {"Spin", "refresh", "All the time", "turn 0=0,linear 2=360"},
    {"Swing", "repeat", "All the time", "turn 0=-8 1=8 2=-8"},
    {"Breathe", "maximize", "All the time", "scale 0=100 1=106 2=100"},
    {"Glow", "sun", "All the time", "glow 0=0 1=80 2=0"},
    {"Circle", "circle", "All the time", "x 0=0,out 0.5=30,in 1=0,out 1.5=-30,in 2=0\ny 0=-30 1=30 2=-30"},
    {"Rainbow", "palette", "All the time", "accent 0=#FF5A5AFF,linear 0.5=#FFC83DFF,linear 1=#3DDC84FF,linear 1.5=#4D8DFFFF,linear 2=#FF5A5AFF"},
    {"Pendulum", "repeat", "All the time", "turn 0=-24 0.9=24 1.8=-24"},
    {"Drift", "send", "All the time", "x 0=0 1.7=14 3.4=0 5.1=-14 6.8=0\ny 0=0 1.3=-8 3.1=5 5=-5 6.8=0"},
    {"Hover like a drone", "arrow-up", "All the time", "y 0=0 0.7=-7 1.5=2 2.2=0\nturn 0=-1.5 1.1=1.5 2.2=-1.5"},
    {"Heart at rest", "heart", "All the time", "scale 0=100 0.14=107 0.28=100 0.42=105 0.6=100,linear 1.5=100"},
    {"Neon tube", "zap", "All the time", "glow 0=80,hold 1.6=80,hold 1.65=10,hold 1.72=80,hold 1.8=30,hold 1.88=80,linear 3=80"},
    {"Slow turn", "refresh", "All the time", "turn 0=0,linear 12=360"},
    {"Tick", "clock", "All the time", "turn 0=0,back 0.2=30,hold 1=30,back 1.2=60,hold 2=60,back 2.2=90,hold 3=90,back 3.2=120,hold 4=120"},
    {"Wave from side to side", "activity", "All the time", "x 0=-20 0.8=20 1.6=-20"},
    {"Squash and stretch", "maximize", "All the time", "sx 0=100 0.5=108 1=100\nsy 0=100 0.5=92 1=100"},
    {"Figure eight", "circle", "All the time", "x 0=0 0.6=28 1.2=0 1.8=-28 2.4=0\ny 0=0 0.3=-14 0.6=0 0.9=14 1.2=0 1.5=-14 1.8=0 2.1=14 2.4=0"},
    {"Ice and fire", "palette", "All the time", "accent 0=#38BDF8FF 1.4=#F9563AFF 2.8=#38BDF8FF"},
    {"Fade out", "eye-off", "Go away", "fade 0=100 0.5=0"},
    {"To the left", "arrow-left", "Go away", "x 0=0,in 0.5=-160\nfade 0.2=100 0.5=0"},
    {"To the right", "arrow-right", "Go away", "x 0=0,in 0.5=160\nfade 0.2=100 0.5=0"},
    {"Shrink", "minimize", "Go away", "scale 0=100,in 0.4=0\nfade 0.25=100,linear 0.4=0"},
    {"Fall", "arrow-down", "Go away", "y 0=0,in 0.8=320\nturn 0=0,in 0.8=40\nfade 0.5=100,linear 0.8=0"},
    {"Fly up", "send", "Go away", "y 0=0 0.15=12,in 0.6=-320\nfade 0.4=100,linear 0.6=0"},
    {"Pop out", "maximize", "Go away", "scale 0=100,out 0.12=116,in 0.34=0\nfade 0.2=100,linear 0.34=0"},
    {"Spin away", "refresh", "Go away", "turn 0=0,in 0.6=270\nscale 0=100,in 0.6=0\nfade 0.4=100,linear 0.6=0"},
    {"Fold up", "chevrons", "Go away", "sy 0=100,in 0.35=0\nfade 0.25=100,linear 0.35=0"},
    {"Flicker off", "zap", "Go away", "fade 0=100,hold 0.08=30,hold 0.14=90,hold 0.24=15,hold 0.3=60,hold 0.38=0"},
    {"Sink", "arrow-down", "Go away", "y 0=0,in 0.8=36\nfade 0=100,in 0.8=0"},
    {"Fly at you", "maximize", "Go away", "scale 0=100,in 0.45=260\nfade 0.1=100,linear 0.45=0"},
    {"Tip over", "repeat", "Go away", "turn 0=0,in 0.5=80\ny 0=0,in 0.6=60\nfade 0.35=100,linear 0.6=0"},
    {"Erase", "edit", "Go away", "reveal 0=100,linear 0.8=0"},
};
struct ParticlePreset { const char *name, *text; };
const ParticlePreset PARTICLE_PRESETS[] = {
    {"Fire", "color=#FFC247FF color2=#FF3B1FFF shape=0 amount=90 life=1.1 speed=70 way=270 spread=40 size=16 end=2 area=45 fall=-60 glow=80"},
    {"Smoke", "color=#9AA4B2AA color2=#5B647200 shape=0 amount=40 life=2.6 speed=40 way=270 spread=40 size=10 end=34 area=20 sway=8 glow=0"},
    {"Snow", "color=#FFFFFFFF color2=#D6ECFFFF shape=0 amount=70 life=4 speed=40 way=90 spread=30 size=6 end=5 area=100 sway=14 glow=20"},
    {"Rain", "color=#8CC8FFCC color2=#5AA0FFCC shape=1 amount=90 life=0.7 speed=420 way=95 spread=2 size=3 end=3 area=100 glow=10"},
    {"Confetti", "color=#FF5A8AFF color2=#4D8DFFFF shape=2 amount=80 life=2.2 speed=260 way=270 spread=80 fall=260 drag=1.2 size=9 end=9 spin=360 glow=0"},
    {"Sparks", "color=#FFF2B0FF color2=#FF8A1FFF shape=1 amount=70 life=0.8 speed=260 way=270 spread=360 fall=220 drag=1.5 size=4 end=1 glow=100"},
    {"Magic", "color=#C7A6FFFF color2=#5AE0FFFF shape=3 amount=45 life=1.8 speed=40 way=270 spread=360 size=13 end=0 area=80 spin=120 sway=6 glow=90"},
    {"Bubbles", "color=#A8E6FFCC color2=#FFFFFF66 shape=4 amount=30 life=3 speed=45 way=270 spread=30 size=10 end=20 area=90 sway=12 glow=20"},
    {"Hearts", "color=#FF5A8AFF color2=#FF9EC0FF shape=5 amount=22 life=2.4 speed=60 way=270 spread=40 size=14 end=20 area=60 sway=14 glow=30"},
    {"Fountain", "color=#7CD4FFFF color2=#2F7BFFFF shape=0 amount=160 life=1.4 speed=260 way=270 spread=26 fall=380 size=7 end=3 glow=40"},
    {"Stars", "color=#FFE27AFF color2=#FFFFFFFF shape=3 amount=40 life=1.6 speed=0 spread=0 size=12 end=0 area=100 spin=60 glow=90"},
    {"Embers", "color=#FFB347FF color2=#FF3B1F00 shape=0 amount=26 life=3 speed=34 way=270 spread=50 size=5 end=1 area=100 sway=18 glow=90"},
    {"Leaves", "color=#D9822BFF color2=#8C5A2BFF shape=2 amount=16 life=5 speed=46 way=100 spread=30 size=12 end=12 area=100 spin=140 sway=34 glow=0"},
    {"Petals", "color=#FFC2D6FF color2=#FF8FB3CC shape=5 amount=16 life=5 speed=40 way=105 spread=30 size=9 end=8 area=100 spin=90 sway=30 glow=0"},
    {"Coins", "color=#FFD55AFF color2=#E89B1BFF shape=4 amount=40 life=1.6 speed=320 way=270 spread=46 fall=620 size=12 end=12 spin=300 glow=30"},
    {"Fireworks", "color=#FFFFFFFF color2=#4D8DFFFF shape=1 amount=140 life=1.2 speed=300 way=270 spread=360 fall=110 drag=2.4 size=4 end=1 glow=100"},
    {"Warp", "color=#FFFFFFFF color2=#8FB8FFFF shape=1 amount=90 life=1 speed=520 way=0 spread=360 size=2 end=5 glow=60"},
    {"Dust in the light", "color=#FFF3D6AA color2=#FFF3D600 shape=0 amount=30 life=5 speed=8 way=270 spread=360 size=3 end=3 area=100 sway=16 glow=30"},
    {"Steam", "color=#FFFFFF66 color2=#FFFFFF00 shape=0 amount=24 life=2.4 speed=50 way=270 spread=20 size=12 end=40 area=30 sway=12 glow=0"},
    {"Portal", "color=#A78BFAFF color2=#22D3EEFF shape=4 amount=30 life=1.5 speed=0 spread=0 size=10 end=90 glow=80"},
    {"Slime", "color=#A3E635FF color2=#4D7C0FFF shape=0 amount=26 life=1.8 speed=60 way=90 spread=20 fall=160 size=12 end=5 area=70 glow=20"},
    {"Sleet", "color=#E0F2FEDD color2=#BAE6FDDD shape=1 amount=70 life=1.1 speed=280 way=105 spread=8 size=3 end=2 area=100 glow=10"},
    {"Electric", "color=#E0F7FFFF color2=#38BDF8FF shape=1 amount=60 life=0.35 speed=420 way=270 spread=360 drag=4 size=3 end=1 sway=40 glow=100"},
    {"Bubbles of joy", "color=#FFD166FF color2=#06D6A0FF shape=4 amount=24 life=2.6 speed=90 way=270 spread=60 size=8 end=18 area=60 sway=10 glow=20"},
    {"Trophy glitter", "color=#FFF1B8FF color2=#FFD24AFF shape=3 amount=60 life=1 speed=70 way=270 spread=360 size=8 end=0 area=70 spin=200 glow=90"},
};

// from designer.cpp, further down
bool edit_text(const char* label, std::string& s, const char* hint = "");
void choice(const char* label, int& v, const char* words);
bool pose_on(const Designer& d, const Form& f) { return d.mode == ANIMATE && f.clip(d.a.clip); }
FormView view_of(const Designer& d, const Form& f) { FormView v; v.design = true; if (pose_on(d, f)) { v.clip = &d.a.clip; v.time = d.a.t; } return v; }
Pose pose_of(const Designer& d, const Form& f, const FormItem& i) { return form_pose(f, i, view_of(d, f)); }
Rect live_box(const Designer& d, const Form& f, const FormItem& i) { // where it is at the time that is shown
    Rect r = box_of(i);
    if (pose_on(d, f)) { const Pose p = pose_of(d, f, i); r.x += p.x; r.y += p.y; r.w = std::max(8.f, r.w + p.w); if (i.h > 0) r.h = std::max(8.f, i.h + p.h); }
    return r;
}
bool turned(const FormItem& i) { return i.turned.angle != 0 || i.turned.sx != 1 || i.turned.sy != 1; }
void to_local(const FormItem& i, float& x, float& y) { if (turned(i)) turn_point(i.turned, i.shown.cx(), i.shown.cy(), x, y); }

// ---- animations and their keys -----------------------------------------------------------------------------

std::string clip_unique(const Form& f, std::string n) {
    std::string o;
    for (char c : n) if (isalnum((u8)c) || c == '_') o += (char)tolower((u8)c); else if (c == ' ' || c == '-') o += '_';
    if (o.empty()) o = "animation";
    o.resize(std::min<size_t>(o.size(), 40));
    if (!f.clip(o)) return o;
    while (o.size() > 1 && isdigit((u8)o.back())) o.pop_back();
    for (int k = 2;; k++) if (!f.clip(o + std::to_string(k))) return o + std::to_string(k);
}
FormClip& clip_need(Designer& d, Form& f) { // the one that is worked on, or a first one
    if (FormClip* c = f.clip(d.a.clip)) return *c;
    if (f.clips.empty()) { FormClip c; c.name = "intro"; c.open = true; f.clips.push_back(c); d.a.t = 0; }
    d.a.clip = f.clips[0].name;
    return f.clips[0];
}
void clip_rename(Designer& d, Form& f, const std::string& from, const std::string& to) {
    for (auto& c : f.clips) { if (c.name == from) c.name = to; if (c.after == from) c.after = to; }
    for (auto& i : f.items) { for (auto& p : i.anim) if (p.clip == from) p.clip = to; for (auto& p : i.plays) if (p.second == from) p.second = to; }
    if (d.a.clip == from) d.a.clip = to;
}
void clip_remove(Designer& d, Form& f, const std::string& n) {
    f.clips.erase(std::remove_if(f.clips.begin(), f.clips.end(), [&](const FormClip& c) { return c.name == n; }), f.clips.end());
    for (auto& c : f.clips) if (c.after == n) c.after.clear();
    for (auto& i : f.items) {
        i.anim.erase(std::remove_if(i.anim.begin(), i.anim.end(), [&](const AnimPart& p) { return p.clip == n; }), i.anim.end());
        i.plays.erase(std::remove_if(i.plays.begin(), i.plays.end(), [&](const std::pair<int, std::string>& p) { return p.second == n; }), i.plays.end());
    }
    d.a.keys.clear(); d.a.t = 0; d.a.playing = false;
    if (d.a.clip == n) d.a.clip = f.clips.empty() ? "" : f.clips[0].name;
}
void clip_copy(Designer& d, Form& f, bool backwards) {
    const FormClip* was = f.clip(d.a.clip);
    if (!was) return;
    FormClip c = *was;
    const std::string from = c.name;
    c.name = clip_unique(f, backwards ? from + "_back" : from); c.open = false; c.after.clear();
    for (auto& i : f.items) for (size_t k = 0; k < i.anim.size(); k++) if (i.anim[k].clip == from) {
        AnimPart p = i.anim[k];
        p.clip = c.name;
        if (backwards) for (auto& t : p.tracks) {
            std::vector<AnimKey> v(t.keys.rbegin(), t.keys.rend());
            for (size_t q = 0; q < v.size(); q++) {
                v[q].t = c.length - v[q].t;
                const AnimKey way = q + 1 < v.size() ? v[q + 1] : v[q]; // how it goes on belongs to the other end now
                v[q].ease = way.ease == MG_EASE_IN ? (int)MG_EASE_OUT : way.ease == MG_EASE_OUT ? (int)MG_EASE_IN : way.ease;
                v[q].b[0] = 1 - way.b[2]; v[q].b[1] = 1 - way.b[3]; v[q].b[2] = 1 - way.b[0]; v[q].b[3] = 1 - way.b[1];
            }
            t.keys = v;
        }
        i.anim.push_back(p);
        break;
    }
    f.clips.push_back(c);
    d.a.clip = c.name; d.a.keys.clear(); d.a.t = 0;
}
bool prop_fits(const FormItem& i, int prop) {
    const char v = FORM_KINDS[i.kind].value;
    if (prop == A_VALUE) return v == 'n' || v == 'b' || v == 'i';
    if (prop == A_REVEAL) return i.kind == F_DRAW || !i.text.empty();
    if (prop == A_H) return FORM_KINDS[i.kind].tall;
    return true;
}
AnimKey usual_of(const Form& f, const FormItem& i, int prop) { // what it is without an animation
    AnimKey k;
    k.v = ANIM_PROPS[prop].usual;
    const FormStyle& s = i.look;
    Form q; q.theme = f.theme; q.look = f.look;
    Themed use(q);
    auto own = [&](unsigned c, int slot) { k.c = c ? c : unhex(T(slot)); };
    switch (prop) {
    case A_COLOR: own(s.color, MG_COL_TEXT); break; case A_ACCENT: own(s.accent, MG_COL_ACCENT); break;
    case A_FILL: own(s.fill, i.kind == F_SHAPE ? MG_COL_ACCENT : MG_COL_CARD); break; case A_EDGE: own(s.edge, MG_COL_BORDER); break;
    case A_RADIUS: k.v = s.radius >= 0 ? s.radius : i.kind == F_SHAPE ? 0 : M(i.kind == F_CARD ? MG_METRIC_CARD_RADIUS : MG_METRIC_FIELD_RADIUS); break;
    case A_SHADOW: k.v = s.shadow; break; case A_GLOW: k.v = s.glow; break; case A_FONT: k.v = s.font > 0 ? s.font : fsz(); break;
    case A_VALUE: k.v = i.num[0]; break; default: break;
    }
    return k;
}
AnimKey now_of(const Designer& d, const Form& f, FormItem& i, int prop) {
    const AnimTrack* t = anim_track(i, d.a.clip, prop, false);
    return t && !t->keys.empty() ? anim_at(*t, d.a.t) : usual_of(f, i, prop);
}
void set_key(Designer& d, Form& f, FormItem& i, int prop, float v, unsigned c = 0) { // at the time that is shown
    FormClip& clip = clip_need(d, f);
    const AnimPropInfo& p = ANIM_PROPS[prop];
    const AnimKey usual = usual_of(f, i, prop);
    AnimTrack& t = *anim_track(i, clip.name, prop, true);
    if (t.keys.empty() && d.a.t > .01f && d.a.rec != 2) { AnimKey k = usual; k.t = 0; t.keys.push_back(k); } // it starts as it is, so there is something to see at once
    AnimKey& k = anim_key(t, d.a.t);
    k.v = clampf(roundf(v * 100) / 100, p.lo, p.hi);
    if (p.color) k.c = c;
}
AnimKey* key_find(Form& f, const std::string& clip, const KeyAt& q) {
    FormItem* i = f.find(q.item);
    AnimTrack* t = i ? anim_track(*i, clip, q.prop, false) : nullptr;
    if (t) for (auto& k : t->keys) if (fabsf(k.t - q.t) < .005f) return &k;
    return nullptr;
}
bool key_picked(const Designer& d, int item, int prop, float t) { for (auto& k : d.a.keys) if (k.item == item && (prop < 0 || k.prop == prop) && fabsf(k.t - t) < .005f) return true; return false; }
void keys_clean(Designer& d, Form& f) { d.a.keys.erase(std::remove_if(d.a.keys.begin(), d.a.keys.end(), [&](const KeyAt& k) { return !key_find(f, d.a.clip, k); }), d.a.keys.end()); }
void keys_remove(Designer& d, Form& f) {
    for (auto& q : d.a.keys) if (FormItem* i = f.find(q.item)) if (AnimTrack* t = anim_track(*i, d.a.clip, q.prop, false)) t->keys.erase(std::remove_if(t->keys.begin(), t->keys.end(), [&](const AnimKey& k) { return fabsf(k.t - q.t) < .005f; }), t->keys.end());
    for (auto& i : f.items) anim_tidy(i);
    d.a.keys.clear();
}
void keys_move(Designer& d, Form& f, float by) { // from where they were when the drag began
    float first = 1e9f;
    for (auto& k : d.a.from) first = std::min(first, k.t);
    by = std::max(by, -first);
    std::vector<std::pair<KeyAt, AnimKey>> v;
    for (auto& s : d.a.was) if (FormItem* i = f.find(s.first)) i->anim = s.second;
    for (auto& k : d.a.from) if (AnimKey* a = key_find(f, d.a.clip, k)) v.push_back({k, *a});
    d.a.keys = d.a.from;
    keys_remove(d, f);
    float last = 0;
    for (auto& q : v) if (FormItem* i = f.find(q.first.item)) {
        const float t = clampf(roundf((q.first.t + by) * 100) / 100, 0, 600);
        AnimKey& k = anim_key(*anim_track(*i, d.a.clip, q.first.prop, true), t);
        const float at = k.t;
        k = q.second; k.t = at;
        d.a.keys.push_back({q.first.item, q.first.prop, at});
        last = std::max(last, at);
    }
    if (FormClip* c = f.clip(d.a.clip)) c->length = std::max(d.a.length, last);
}
void keys_copy(Designer& d, Form& f) {
    d.a.copied.clear();
    float first = 1e9f;
    for (auto& k : d.a.keys) first = std::min(first, k.t);
    for (auto& k : d.a.keys) if (AnimKey* a = key_find(f, d.a.clip, k)) { AnimKey c = *a; c.t -= first; const FormItem* i = f.find(k.item); d.a.copied.push_back({i->name, k.prop, c}); }
}
void keys_paste(Designer& d, Form& f) { // on the selected control, or where they came from
    FormClip& c = clip_need(d, f);
    d.a.keys.clear();
    bool one = true;
    for (auto& k : d.a.copied) one = one && k.item == d.a.copied[0].item;
    for (auto& k : d.a.copied) {
        std::vector<FormItem*> to;
        if (one && !d.sel.empty()) { for (int id : d.sel) if (FormItem* i = f.find(id)) to.push_back(i); } else if (FormItem* i = f.find(k.item.c_str())) to.push_back(i);
        for (FormItem* i : to) if (prop_fits(*i, k.prop)) {
            AnimKey& n = anim_key(*anim_track(*i, c.name, k.prop, true), std::min(600.f, d.a.t + k.key.t));
            const float at = n.t;
            n = k.key; n.t = at;
            c.length = std::max(c.length, at);
            d.a.keys.push_back({i->id, k.prop, at});
        }
    }
}
void move_apply(Designer& d, Form& f, const Move& m) { // onto everything that is selected, from the time that is shown
    std::vector<FormItem*> to;
    for (int id : d.sel) if (FormItem* i = f.find(id)) to.push_back(i);
    if (to.empty()) { mg_notify(MG_INFO, "Select a control first", "Click it on the canvas. Several at once work too.", 3); return; }
    std::stable_sort(to.begin(), to.end(), [](FormItem* a, FormItem* b) { return fabsf(a->shown.y - b->shown.y) > 8 ? a->shown.y < b->shown.y : a->shown.x < b->shown.x; });
    FormClip& c = clip_need(d, f);
    bool empty = true;
    for (auto& i : f.items) for (auto& p : i.anim) empty = empty && p.clip != c.name;
    std::string text;
    for (auto& l : form_lines(m.keys)) text += "m " + l + "\n";
    FormItem temp;
    anim_read(temp, text);
    float end = 0, at = d.a.t;
    int done = 0;
    d.a.keys.clear();
    for (FormItem* i : to) {
        for (auto& p : temp.anim) for (auto& t : p.tracks) if (prop_fits(*i, t.prop)) for (auto& k : t.keys) {
            AnimKey& n = anim_key(*anim_track(*i, c.name, t.prop, true), roundf(std::min(600.f, at + k.t / d.a.pace) * 100) / 100);
            const float when = n.t;
            n = k; n.t = when;
            end = std::max(end, when); done++;
            d.a.keys.push_back({i->id, t.prop, when});
        }
        at += d.a.stagger;
    }
    if (!done) { mg_notify(MG_INFO, "That does not fit this control", "It needs a text or a drawing.", 3); return; }
    if (empty && !strcmp(m.group, "All the time")) c.repeat = 1;
    c.length = empty ? std::max(.1f, end) : std::max(c.length, end);
    d.a.from0 = d.a.t; d.a.playing = true; d.a.once = true; // shows what it does
}
void simplify(std::vector<AnimKey>& k, float far) { // leaves out what a straight line between the others says as well
    std::vector<char> keep(k.size(), 0);
    if (k.size() < 3) return;
    keep.front() = keep.back() = 1;
    std::vector<std::pair<size_t, size_t>> todo{{0, k.size() - 1}};
    while (!todo.empty()) {
        const auto [a, b] = todo.back(); todo.pop_back();
        float worst = far; size_t at = 0;
        for (size_t q = a + 1; q < b; q++) { const float u = (k[q].t - k[a].t) / std::max(.001f, k[b].t - k[a].t), e = fabsf(k[q].v - lerpf(k[a].v, k[b].v, u)); if (e > worst) { worst = e; at = q; } }
        if (at) { keep[at] = 1; todo.push_back({a, at}); todo.push_back({at, b}); }
    }
    size_t n = 0;
    for (size_t q = 0; q < k.size(); q++) if (keep[q]) k[n++] = k[q];
    k.resize(n);
}

// ---- on the canvas -----------------------------------------------------------------------------------------------

void record_start(Designer& d, Form& f) { // the control is held: time begins to run
    clip_need(d, f);
    d.a.rec = 2; d.a.playing = false;
    for (auto& s : d.start) if (FormItem* i = f.find(s.id)) for (int p : {(int)A_X, (int)A_Y}) if (AnimTrack* t = anim_track(*i, d.a.clip, p, false)) t->keys.erase(std::remove_if(t->keys.begin(), t->keys.end(), [&](const AnimKey& k) { return k.t >= d.a.t; }), t->keys.end());
}
void record_end(Designer& d, Form& f) {
    d.a.rec = 0;
    for (auto& s : d.start) if (FormItem* i = f.find(s.id)) {
        for (int p : {(int)A_X, (int)A_Y}) if (AnimTrack* t = anim_track(*i, d.a.clip, p, false)) { simplify(t->keys, 2); for (auto& k : t->keys) k.t = roundf(k.t * 100) / 100; }
        anim_tidy(*i);
    }
    d.a.t = 0;
}
void drag_to_keys(Designer& d, Form& f, const std::vector<Start>& base) { // what the drag did to the control becomes keys, and the control stays what it is
    for (auto& b : base) if (FormItem* i = f.find(b.id)) {
        const float x = i->x - b.r.x, y = i->y - b.r.y, w = i->w - b.r.w, h = i->h - b.r.h;
        i->x = b.r.x; i->y = b.r.y; i->w = b.r.w; i->h = b.r.h;
        const Pose p = pose_of(d, f, *i);
        if (d.drag == D_MOVE || p.x != x) set_key(d, f, *i, A_X, x);
        if (d.drag == D_MOVE || p.y != y) set_key(d, f, *i, A_Y, y);
        if (d.drag == D_SIZE && p.w != w) set_key(d, f, *i, A_W, w);
        if (d.drag == D_SIZE && i->h > 0 && p.h != h) set_key(d, f, *i, A_H, h);
    }
}
bool path_of(const Designer& d, FormItem& i, float t, float& x, float& y) { // where its middle is at a time
    const AnimTrack *a = anim_track(i, d.a.clip, A_X, false), *b = anim_track(i, d.a.clip, A_Y, false);
    if (!a && !b) return false;
    x = (a ? anim_at(*a, t).v - anim_at(*a, d.a.t).v : 0) + i.shown.cx(); y = (b ? anim_at(*b, t).v - anim_at(*b, d.a.t).v : 0) + i.shown.cy();
    return true;
}
std::vector<float> path_keys(const Designer& d, FormItem& i) {
    std::vector<float> v;
    for (int p : {(int)A_X, (int)A_Y}) if (AnimTrack* t = anim_track(i, d.a.clip, p, false)) for (auto& k : t->keys) if (std::none_of(v.begin(), v.end(), [&](float q) { return fabsf(q - k.t) < .005f; })) v.push_back(k.t);
    return v;
}
void path_draw(Designer& d, Form& f, float s) { // the way it goes, with a dot for each key
    const FormClip* c = f.clip(d.a.clip);
    if (!c || d.a.rec == 2) return;
    for (int id : d.sel) if (FormItem* i = f.find(id)) if (i->shown.w > 0) {
        float x, y, x2 = 0, y2 = 0;
        if (!path_of(d, *i, 0, x, y)) continue;
        const Col a = fade(T(MG_COL_WARNING), .85f);
        const int n = 90;
        for (int k = 1; k <= n; k++, x = x2, y = y2) { path_of(d, *i, c->length * (float)k / (float)n, x2, y2); if (k % 2) line(x, y, x2, y2, 1.6f * s, a); }
        for (float t : path_keys(d, *i)) { path_of(d, *i, t, x, y); circle(x, y, 5 * s, T(MG_COL_WINDOW)); circle(x, y, 3.6f * s, a); }
    }
}
bool path_hit(Designer& d, Form& f, float s) { // a click on such a dot goes to its time
    if (!pose_on(d, f)) return false;
    for (int id : d.sel) if (FormItem* i = f.find(id)) for (float t : path_keys(d, *i)) {
        float x, y;
        if (fabsf(t - d.a.t) < .005f || !path_of(d, *i, t, x, y) || hypotf(g->mx - x, g->my - y) > 7 * s) continue;
        d.a.t = t; d.a.playing = false;
        return true;
    }
    return false;
}

// ---- drawing by hand -----------------------------------------------------------------------------------------------

FormItem* pen_target(Designer& d, Form& f) { FormItem* i = d.sel.size() == 1 ? f.find(d.sel[0]) : nullptr; return i && i->kind == F_DRAW && !i->locked ? i : nullptr; }
void pen_store(FormItem& i, std::vector<Stroke>& v, const Rect& r) { // v: relative to what it is in. The box fits around everything that was drawn
    float x1 = 1e9f, y1 = 1e9f, x2 = -1e9f, y2 = -1e9f;
    for (auto& s : v) for (auto& p : s.at) { const float w = s.width * .5f; x1 = std::min(x1, p.first - w); y1 = std::min(y1, p.second - w); x2 = std::max(x2, p.first + w); y2 = std::max(y2, p.second + w); }
    if (v.empty()) { x1 = r.x; y1 = r.y; x2 = r.r(); y2 = r.b(); }
    i.x = floorf(x1); i.y = floorf(y1); i.w = std::max(8.f, ceilf(x2 - i.x)); i.h = std::max(8.f, ceilf(y2 - i.y));
    std::vector<Stroke> o = v;
    for (auto& s : o) for (auto& p : s.at) p = {(p.first - i.x) / i.w * 1000, (p.second - i.y) / i.h * 1000};
    i.items = strokes_text(o);
}
std::vector<Stroke> pen_load(const FormItem& i) { std::vector<Stroke> v = strokes_read(i.items); for (auto& s : v) for (auto& p : s.at) p = {i.x + p.first / 1000 * i.w, i.y + p.second / 1000 * i.h}; return v; }
bool pen(Designer& d, Form& f, float ox, float oy, float s, const Hit& h, bool fresh) { // true: the mouse belongs to it
    if (!d.pen || d.mode != 0) return false;
    if (h.hover) g->cursor = 0;
    FormItem* i = pen_target(d, f);
    const FormItem* b = i ? f.find(i->parent) : nullptr;
    const float x = g->mx - (b ? b->inner.x : ox), y = g->my - (b ? b->inner.y : oy);
    if (fresh && g->pressed[0]) {
        if (!i && d.pen == 1) { FormItem& n = form_add(f, F_DRAW, 0, 0, 0); n.w = n.h = 8; d.sel = {n.id}; i = pen_target(d, f); d.stroke.clear(); d.inked = true; d.stroke.push_back({x, y}); return true; }
        d.inked = d.pen == 2 || i != nullptr; d.stroke = {{x, y}};
    }
    if (d.inked && g->down[0] && h.held) {
        if (d.pen == 2 && i) { // rubs out whole lines
            auto v = pen_load(*i);
            const size_t n = v.size();
            v.erase(std::remove_if(v.begin(), v.end(), [&](const Stroke& q) { for (auto& p : q.at) if (hypotf(p.first - x, p.second - y) < q.width * .5f + 6 * s) return true; return false; }), v.end());
            if (v.size() != n) pen_store(*i, v, box_of(*i));
        } else if (d.stroke.empty() || hypotf(d.stroke.back().first - x, d.stroke.back().second - y) > 2.5f * s) d.stroke.push_back({x, y});
        g->animating = true;
    }
    if (d.pen == 1 && d.inked && !d.stroke.empty()) {
        const Col c = hex(d.ink);
        const float bx = g->mx - x, by = g->my - y;
        if (d.stroke.size() == 1) circle(bx + d.stroke[0].first, by + d.stroke[0].second, d.inkWidth * .5f, c);
        for (size_t k = 1; k < d.stroke.size(); k++) line(bx + d.stroke[k - 1].first, by + d.stroke[k - 1].second, bx + d.stroke[k].first, by + d.stroke[k].second, d.inkWidth, c);
    }
    if (d.inked && !g->down[0]) {
        if (d.pen == 1 && i && !d.stroke.empty()) {
            auto v = pen_load(*i);
            Stroke n; n.color = d.ink; n.width = d.inkWidth;
            for (size_t k = 0; k < d.stroke.size(); k++) { // a shaking hand is smoothed a little
                const auto a = d.stroke[k ? k - 1 : 0], c = d.stroke[std::min(k + 1, d.stroke.size() - 1)], m = d.stroke[k];
                n.at.push_back({(a.first + 2 * m.first + c.first) / 4, (a.second + 2 * m.second + c.second) / 4});
            }
            v.push_back(n);
            pen_store(*i, v, box_of(*i));
        }
        d.inked = false; d.stroke.clear();
    }
    if (h.hover && d.pen == 1) circle(g->mx, g->my, std::max(1.5f * s, d.inkWidth * .5f), hex(d.ink));
    if (h.hover && d.pen == 2) border({g->mx - 7 * s, g->my - 7 * s, 14 * s, 14 * s}, 7 * s, 1.4f * s, T(MG_COL_DANGER));
    return true;
}

// ---- the timeline ----------------------------------------------------------------------------------------------------

void diamond(float x, float y, float r, const Col& c) { figure({x - r, y - r, 2 * r, 2 * r}, 4, 1, c, c, 0, 1.5f, 0, c); }
void run_time(Designer& d, Form& f) {
    keys_clean(d, f);
    const FormClip* c = f.clip(d.a.clip);
    if (!c && !f.clips.empty()) { d.a.clip = f.clips[0].name; c = &f.clips[0]; d.a.t = 0; }
    if (!c) { d.a.t = 0; d.a.playing = false; return; }
    if (d.a.rec == 2) {
        d.a.t = std::min(600.f, d.a.t + g->dt);
        if (FormClip* q = f.clip(d.a.clip)) q->length = std::max(q->length, roundf(d.a.t * 100) / 100);
        g->animating = true;
    } else if (d.a.playing) {
        d.a.t += g->dt * d.a.speed;
        g->animating = true;
        if (d.a.t >= c->length) {
            if (d.a.once && !c->repeat) { d.a.playing = d.a.once = false; d.a.t = c->length; }
            else d.a.t = fmodf(d.a.t, c->length);
        }
    }
    d.a.t = clampf(d.a.t, 0, std::max(c->length, d.a.rec == 2 ? 600.f : 0.f));
}
void play_or_stop(Designer& d, Form& f) {
    const FormClip* c = f.clip(d.a.clip);
    if (!c) return;
    d.a.playing = !d.a.playing; d.a.once = false;
    if (d.a.playing && d.a.t >= c->length - .001f) d.a.t = 0;
}
void step_key(Designer& d, Form& f, int way) { // to the next key of what is selected, or of everything
    float best = way > 0 ? 1e9f : -1;
    for (auto& i : f.items) if (d.sel.empty() || picked(d, i.id)) for (auto& p : i.anim) if (p.clip == d.a.clip) for (auto& t : p.tracks) for (auto& k : t.keys) if (way > 0 ? k.t > d.a.t + .006f && k.t < best : k.t < d.a.t - .006f && k.t > best) best = k.t;
    if (best >= 0 && best < 1e8f) { d.a.t = best; d.a.playing = false; }
}
void time_keys(Designer& d, Form& f) { // before those of the canvas
    if (typing() || !g->popups.empty() || d.drag) return;
    if (take_key(32)) play_or_stop(d, f);
    if (take_key(268)) { d.a.t = 0; d.a.playing = false; }
    if (take_key(269)) if (const FormClip* c = f.clip(d.a.clip)) { d.a.t = c->length; d.a.playing = false; }
    if (take_key(',')) step_key(d, f, -1);
    if (take_key('.')) step_key(d, f, 1);
    if (take_key('K')) for (int id : d.sel) if (FormItem* i = f.find(id)) { // everything that moves gets a key here
        bool any = false;
        for (int p = 0; p < A_COUNT; p++) if (anim_track(*i, d.a.clip, p, false)) { const AnimKey n = now_of(d, f, *i, p); set_key(d, f, *i, p, n.v, n.c); any = true; }
        if (!any) for (int p : {(int)A_X, (int)A_Y}) set_key(d, f, *i, p, 0);
    }
    if (d.a.keys.empty()) { if (!d.a.copied.empty() && d.a.fresh && take_key('V', 2)) keys_paste(d, f); return; }
    if (take_key(261) || take_key(259)) keys_remove(d, f);
    if (take_key('C', 2)) { keys_copy(d, f); d.a.fresh = true; }
    if (take_key('X', 2)) { keys_copy(d, f); d.a.fresh = true; keys_remove(d, f); }
    if (take_key('V', 2)) keys_paste(d, f);
    if (take_key(256)) d.a.keys.clear();
}
std::string seconds(float t) { char b[32]; snprintf(b, sizeof b, "%.2f", t); return b; }
void timeline(Designer& d, Form& f, const Rect& area) {
    Animate& a = d.a;
    panel(area, M(MG_METRIC_CARD_RADIUS), T(MG_COL_CARD), T(MG_COL_BORDER));
    FormClip* c = f.clip(a.clip);
    const float bar = 40, names = 188, ruler = 22, row = 23;
    // what is above it: play, time, keys
    float x = area.x + 10;
    auto button = [&](const char* key, const char* ic, const std::string& t, const char* tip, bool on = false, bool can = true, const Col* tint = nullptr) {
        const float w = t.empty() ? 30.f : text_w(t.c_str(), nullptr, fsz() - 1, 0) + (*ic ? 38.f : 18.f);
        const Rect r{x, area.y + 6, w, 28};
        const u64 id = hash(hash_id("time"), key);
        const Hit h = can ? hit(id, r, false) : Hit();
        const Col k = !can ? fade(T(MG_COL_TEXT_DIM), .4f) : on ? T(MG_COL_ON_ACCENT) : h.hover ? T(MG_COL_TEXT) : T(MG_COL_TEXT_DIM);
        if (on) rect(r, 7, tint ? *tint : T(MG_COL_ACCENT)); else if (h.hover) rect(r, 7, fade(T(MG_COL_TEXT), .08f));
        if (*ic) icon(ic, r.x + 15, r.cy(), 15, k);
        if (!t.empty()) text(r.x + (*ic ? 29.f : 9.f), r.cy(), fsz() - 1, 0, k, t.c_str());
        set_last(id, r, h.hover);
        mg_tooltip(tip);
        x += w + 3;
        return h.click;
    };
    if (button("start", "skip-back", "", "To the start (Home)", false, c != nullptr)) { a.t = 0; a.playing = false; }
    if (button("play", a.playing ? "pause" : "play", "", a.playing ? "Stop (Space)" : "Play (Space)", a.playing, c != nullptr)) play_or_stop(d, f);
    if (button("before", "chevron-left", "", "To the key before (,)", false, c != nullptr)) step_key(d, f, -1);
    if (button("after", "chevron-right", "", "To the next key (.)", false, c != nullptr)) step_key(d, f, 1);
    const char* const PACES[] = {"1x", "1/2x", "1/4x"}; const float PACE[] = {1, .5f, .25f};
    int pace = a.speed > .9f ? 0 : a.speed > .4f ? 1 : 2;
    if (button("pace", "", PACES[pace], "How fast it plays here. In your program it is always 1x")) a.speed = PACE[(pace + 1) % 3];
    text(x + 8, area.y + 20, fsz(), 1, T(MG_COL_TEXT), c ? seconds(a.t).c_str() : "");
    if (c) text(x + 10 + text_w(seconds(a.t).c_str(), nullptr, fsz(), 1), area.y + 20, fsz() - 1, 0, T(MG_COL_TEXT_DIM), ("/ " + seconds(c->length) + " s").c_str());
    x += 108;
    const Col red = T(MG_COL_DANGER);
    if (button("auto", "key", "Set keys", "On: whatever you move, turn or color gets a key at this time.\nOff: you change the control itself", a.autokey)) a.autokey = !a.autokey;
    if (button("record", "circle-dot", a.rec == 2 ? "Recording" : a.rec ? "Now drag a control" : "Record a movement", "Then drag a control on the canvas: it will move the way your hand did", a.rec > 0, true, &red)) a.rec = a.rec ? 0 : 1;
    if (!a.keys.empty()) {
        if (button("delete", "trash", a.keys.size() == 1 ? "Delete key" : "Delete " + std::to_string(a.keys.size()) + " keys", "Del")) keys_remove(d, f);
        if (button("copy", "copy", "", "Copy the keys (Ctrl+C). Ctrl+V puts them at the time shown, on the selected control")) { keys_copy(d, f); a.fresh = true; }
    }
    const Rect lanes{area.x + names, area.y + bar, area.w - names - 12, area.h - bar - 8}, inner{lanes.x, lanes.y + ruler, lanes.w, lanes.h - ruler};
    if (!c) {
        const Rect r{area.x, area.y + bar, area.w, area.h - bar};
        text_center({r.x, r.cy() - 34, r.w, 22}, fsz() + 3, 1, T(MG_COL_TEXT), "Bring it to life");
        text_center({r.x, r.cy() - 10, r.w, 20}, fsz(), 0, T(MG_COL_TEXT_DIM), "Select a control and choose a move on the left. Or make an animation, go to another time, and drag the control there.");
        lay_push(Flow::V, {r.cx() - 90, r.cy() + 20, 180, 34}, 0);
        if (mg_button_ex("New animation", "plus", MG_BUTTON_ACCENT)) clip_need(d, f);
        lay_pop();
        return;
    }
    // time runs from left to right
    const float whole = a.zoom > 0 ? a.zoom : (lanes.w - 30) / std::max(.1f, a.drag == 1 || a.drag == 4 || a.rec == 2 ? a.length : c->length); // pixels for a second
    if (a.zoom <= 0) a.left = 0;
    auto X = [&](float t) { return lanes.x + 8 + (t - a.left) * whole; };
    auto Tm = [&](float px) { return (px - lanes.x - 8) / whole + a.left; };
    if (!a.drag) a.length = c->length;
    struct Row { int item, prop; };
    std::vector<Row> rows;
    for (auto& i : f.items) {
        bool has = false;
        for (auto& p : i.anim) has = has || p.clip == a.clip;
        if (!has && !picked(d, i.id)) continue;
        rows.push_back({i.id, -1});
        const auto shut = a.open.find(i.id);
        if (shut == a.open.end() ? picked(d, i.id) : shut->second) for (auto& p : i.anim) if (p.clip == a.clip) for (auto& t : p.tracks) rows.push_back({i.id, t.prop});
    }
    const float tall = row * (float)rows.size();
    const u64 id = hash_id("lanes");
    const Rect all{area.x + 4, area.y + bar, area.w - 8, area.h - bar - 6};
    if (all.has(g->mx, g->my) && !g->block && g->layer == g->hoverLayer && g->wheel != 0) {
        if (g->mods & 2) { const float at = Tm(g->mx), z = clampf(whole * powf(1.2f, g->wheel), 8, 2000); a.zoom = z; a.left = std::max(0.f, at - (g->mx - lanes.x - 8) / z); if (z * c->length < lanes.w * .4f) a.zoom = 0; }
        else if (g->mods & 1) a.left = std::max(0.f, a.left - g->wheel * 60 / whole);
        else a.scroll -= g->wheel * 46;
        g->wheel = 0;
    }
    a.scroll = clampf(a.scroll, 0, std::max(0.f, tall - inner.h));
    // ruler
    rect({lanes.x, lanes.y, lanes.w, ruler}, 6, fade(T(MG_COL_FIELD), .8f));
    clip_push(lanes);
    float big = .1f;
    for (float k : {.1f, .2f, .5f, 1.f, 2.f, 5.f, 10.f, 30.f, 60.f}) { big = k; if (k * whole > 56) break; }
    rect({X(0), inner.y, std::max(0.f, X(c->length) - X(0)), inner.h}, 0, fade(T(MG_COL_TEXT), .025f));
    for (int k = (int)floorf(a.left / big); (float)k * big <= Tm(lanes.r()) && k < 100000; k++) {
        const float at = X((float)k * big);
        char b[16]; snprintf(b, sizeof b, big < 1 ? "%.1f" : "%.0f", (float)k * big);
        text(at + 4, lanes.y + ruler * .5f, fsz() - 2.5f, 0, T(MG_COL_TEXT_DIM), b);
        rect({at, lanes.y + 4, 1, lanes.h - 4}, 0, fade(T(MG_COL_TEXT), .09f));
        for (int q = 1; q < 5; q++) rect({at + big * whole * (float)q / 5, lanes.y + ruler - 5, 1, 5}, 0, fade(T(MG_COL_TEXT), .14f));
    }
    clip_pop();
    // rows
    const Hit h = hit(id, all, false);
    const bool inLanes = inner.has(g->mx, g->my), press = (h.held || h.click) && g->pressed[0];
    KeyAt over{0, -1, 0};
    Row overRow{0, -2};
    clip_push({area.x + 1, inner.y, area.w - 2, inner.h});
    for (size_t k = 0; k < rows.size(); k++) {
        const Row r = rows[k];
        const float y = inner.y + row * (float)k - a.scroll;
        if (y + row < inner.y || y > inner.b()) continue;
        FormItem& i = *f.find(r.item);
        const bool sel = picked(d, i.id), here = h.hover && g->my >= y && g->my < y + row && g->my >= inner.y;
        if (here) overRow = r;
        rect({area.x + 6, y, area.w - 14, row - 1}, 5, r.prop < 0 ? fade(T(MG_COL_TEXT), here ? .08f : .045f) : fade(T(MG_COL_TEXT), here ? .035f : 0));
        if (r.prop < 0) {
            const bool shown = k + 1 < rows.size() && rows[k + 1].prop >= 0;
            icon(shown ? "chevron-down" : "chevron-right", area.x + 17, y + row * .5f, 12, T(MG_COL_TEXT_DIM));
            icon(FORM_KINDS[i.kind].icon, area.x + 35, y + row * .5f, 13, sel ? T(MG_COL_ACCENT2) : T(MG_COL_TEXT_DIM));
            text_fit(area.x + 48, y + row * .5f, names - 54, fsz() - 1, sel, T(MG_COL_TEXT), i.name.c_str());
        } else text_fit(area.x + 48, y + row * .5f, names - 54, fsz() - 1.5f, 0, T(MG_COL_TEXT_DIM), ANIM_PROPS[r.prop].title);
        clip_push({lanes.x, inner.y, lanes.w, inner.h});
        std::vector<float> drawn; // one for all that are at the same time
        for (auto& p : i.anim) if (p.clip == a.clip) for (auto& t : p.tracks) if (r.prop < 0 || r.prop == t.prop) {
            const float cy = y + row * .5f;
            if (r.prop >= 0) {
                for (size_t q = 1; q < t.keys.size(); q++) { // the way between two keys, as it goes
                    const AnimKey &u = t.keys[q - 1], &v = t.keys[q];
                    const float x1 = X(u.t), x2 = X(v.t);
                    if (x2 < lanes.x || x1 > lanes.r()) continue;
                    if (ANIM_PROPS[t.prop].color) { gradient({x1, cy - 3, x2 - x1, 6}, 0, hex(u.c), hex(v.c), false); continue; }
                    float w = 0;
                    const int n = u.v == v.v ? 1 : std::max(2, std::min(24, (int)((x2 - x1) / 5)));
                    for (int z = 1; z <= n; z++) { const float e = u.v == v.v ? 0 : clampf(anim_ease(u, (float)z / (float)n), -.4f, 1.4f); const float s1 = v.v > u.v ? 1.f : -1.f, m = u.v == v.v ? 0.f : 6.f; line(lerpf(x1, x2, (float)(z - 1) / (float)n), cy + m * s1 * (.5f - w), lerpf(x1, x2, (float)z / (float)n), cy + m * s1 * (.5f - e), 1.3f, fade(T(MG_COL_ACCENT), .7f)); w = e; }
                }
            }
            for (auto& key : t.keys) {
                const float kx = X(key.t);
                if (kx < lanes.x - 8 || kx > lanes.r() + 8 || (r.prop < 0 && std::find(drawn.begin(), drawn.end(), key.t) != drawn.end())) continue;
                drawn.push_back(key.t);
                const bool on = key_picked(d, i.id, r.prop < 0 ? -1 : t.prop, key.t), near_ = here && inLanes && fabsf(g->mx - kx) < 7;
                if (near_) over = {i.id, r.prop, key.t};
                diamond(kx, cy, on || near_ ? 6.5f : 5.5f, on ? T(MG_COL_WARNING) : r.prop < 0 ? fade(T(MG_COL_TEXT), .55f) : T(MG_COL_ACCENT));
            }
        }
        clip_pop();
    }
    clip_pop();
    if (rows.empty()) text_center({inner.x, inner.y, inner.w, std::min(inner.h, 60.f)}, fsz(), 0, T(MG_COL_TEXT_DIM), "Nothing moves in this animation yet. Select a control and choose a move, or drag it at another time.");
    // the end, and the time that is shown
    clip_push({lanes.x, lanes.y, lanes.w + 8, lanes.h});
    const float ex = X(c->length), px = X(a.t);
    rect({ex, lanes.y, 2, lanes.h}, 0, fade(T(MG_COL_TEXT), .35f));
    const bool overEnd = h.hover && !a.drag && fabsf(g->mx - ex) < 6 && lanes.has(g->mx, g->my) && !over.item && fabsf(g->mx - px) > 5;
    if (overEnd || a.drag == 4) g->cursor = 3;
    rect({px - .75f, lanes.y + 10, 1.5f, lanes.h - 10}, 0, a.rec == 2 ? red : T(MG_COL_ACCENT));
    { const size_t from = g->dl->v.size(); const Col q = a.rec == 2 ? red : T(MG_COL_ACCENT); figure({px - 6, lanes.y + 3, 12, 12}, 3, 1, q, q, 0, 1, 0, {}); Turn t; t.angle = 180; transform(*g->dl, from, px, lanes.y + 9, t, g->clips.back()); }
    clip_pop();
    // the mouse
    if (press) {
        a.grab = g->mx; a.moved = false; a.drag = 0;
        if (g->my < inner.y && lanes.has(g->mx, g->my) && !overEnd) { a.drag = 3; a.playing = false; }
        else if (overEnd) a.drag = 4;
        else if (over.item) {
            std::vector<KeyAt> v;
            if (FormItem* i = f.find(over.item)) for (auto& p : i->anim) if (p.clip == a.clip) for (auto& t : p.tracks) if (over.prop < 0 || over.prop == t.prop) for (auto& k : t.keys) if (fabsf(k.t - over.t) < .005f) v.push_back({i->id, t.prop, k.t});
            const bool had = key_picked(d, over.item, over.prop, over.t);
            if (g->mods & 3) { if (had) a.keys.erase(std::remove_if(a.keys.begin(), a.keys.end(), [&](const KeyAt& k) { return k.item == over.item && (over.prop < 0 || over.prop == k.prop) && fabsf(k.t - over.t) < .005f; }), a.keys.end()); else a.keys.insert(a.keys.end(), v.begin(), v.end()); }
            else if (!had) a.keys = v;
            if (!picked(d, over.item)) d.sel = {over.item};
            a.drag = 1; a.playing = false; a.from = a.keys; a.was.clear(); a.length = c->length;
            for (auto& k : a.keys) if (FormItem* i = f.find(k.item)) a.was[k.item] = i->anim;
            if (g->dbl) { a.t = over.t; a.drag = 0; }
        } else if (inLanes) {
            if (g->dbl && overRow.item && overRow.prop >= 0) { // a key where nothing was
                FormItem& i = *f.find(overRow.item);
                a.t = clampf(roundf(Tm(g->mx) * 20) / 20, 0, c->length);
                const AnimKey n = now_of(d, f, i, overRow.prop);
                set_key(d, f, i, overRow.prop, n.v, n.c);
                a.keys = {{i.id, overRow.prop, a.t}};
            } else { if (!(g->mods & 3)) a.keys.clear(); a.drag = 2; a.boxX = g->mx; a.boxY = g->my + a.scroll; }
        } else if (overRow.item) {
            if (overRow.prop < 0 && g->mx < area.x + 28) { bool is = false; for (auto& r : rows) is = is || (r.item == overRow.item && r.prop >= 0); a.open[overRow.item] = !is; }
            else {
                if (g->mods & 3) { if (picked(d, overRow.item)) d.sel.erase(std::find(d.sel.begin(), d.sel.end(), overRow.item)); else d.sel.push_back(overRow.item); } else d.sel = {overRow.item};
                if (overRow.prop >= 0) { a.keys.clear(); if (FormItem* i = f.find(overRow.item)) if (AnimTrack* t = anim_track(*i, a.clip, overRow.prop, false)) for (auto& k : t->keys) a.keys.push_back({i->id, overRow.prop, k.t}); }
            }
        }
    }
    if (h.hover && g->pressed[1] && over.item) {
        if (!key_picked(d, over.item, over.prop, over.t)) { a.keys.clear(); if (FormItem* i = f.find(over.item)) for (auto& p : i->anim) if (p.clip == a.clip) for (auto& t : p.tracks) if (over.prop < 0 || over.prop == t.prop) for (auto& k : t.keys) if (fabsf(k.t - over.t) < .005f) a.keys.push_back({i->id, t.prop, k.t}); }
        mg_popup_open("creator key");
    }
    if (a.drag) {
        g->animating = true;
        if (fabsf(g->mx - a.grab) > 3) a.moved = true;
        const bool free = (g->mods & 4) != 0; // Alt: no steps
        auto snap = [&](float t) { if (free) return t; for (float m : {0.f, a.drag == 3 ? c->length : a.t}) if (fabsf(X(t) - X(m)) < 5) return m; return roundf(t * 20) / 20; };
        if (a.drag == 3) a.t = clampf(snap(Tm(g->mx)), 0, c->length);
        if (a.drag == 4) c->length = clampf(snap(Tm(g->mx)), .05f, 600);
        if (a.drag == 1 && a.moved && !a.from.empty()) { const float t = a.from[0].t; keys_move(d, f, snap(t + (g->mx - a.grab) / whole) - t); }
        if (a.drag == 2 && a.moved) {
            const float y0 = a.boxY - a.scroll;
            const Rect b{std::min(a.boxX, g->mx), std::min(y0, g->my), fabsf(g->mx - a.boxX), fabsf(g->my - y0)};
            clip_push(inner); rect(b, 2, fade(T(MG_COL_ACCENT), .14f)); border(b, 2, 1, T(MG_COL_ACCENT)); clip_pop();
            a.keys.clear();
            for (size_t k = 0; k < rows.size(); k++) { const float cy = inner.y + row * ((float)k + .5f) - a.scroll; if (cy < b.y || cy > b.b()) continue; if (FormItem* i = f.find(rows[k].item)) for (auto& p : i->anim) if (p.clip == a.clip) for (auto& t : p.tracks) if (rows[k].prop < 0 || rows[k].prop == t.prop) for (auto& q : t.keys) if (X(q.t) >= b.x && X(q.t) <= b.r() && !key_picked(d, i->id, t.prop, q.t)) a.keys.push_back({i->id, t.prop, q.t}); }
        }
        if (!g->down[0]) { a.drag = 0; a.length = c->length; a.t = std::min(a.t, c->length); }
    }
    if (tall > inner.h) { const float k = inner.h / tall; rect({area.r() - 8, inner.y + a.scroll * k, 4, inner.h * k}, 2, fade(T(MG_COL_TEXT), .22f)); }
}

// ---- beside it: animations, moves, values and curves --------------------------------------------------------------------

void clips_panel(Designer& d, Form& f, const Rect& area) {
    lay_push(Flow::V, area, M(MG_METRIC_GAP));
    mg_panel_begin("Animations##clips", "film", area.h);
    for (size_t k = 0; k < f.clips.size(); k++) {
        const FormClip& c = f.clips[k];
        const Rect r = alloc(0, 28);
        top().y -= top().gap - 2;
        const u64 id = hash(hash_id("clip"), c.name.c_str());
        const Hit h = hit(id, r, false);
        const bool on = c.name == d.a.clip;
        rect(r, 6, on ? fade(T(MG_COL_ACCENT), .24f) : fade(T(MG_COL_TEXT), h.hover ? .06f : 0.f));
        icon(c.repeat ? "repeat" : "play", r.x + 14, r.cy(), 13, on ? T(MG_COL_ACCENT2) : T(MG_COL_TEXT_DIM));
        text_fit(r.x + 28, r.cy(), r.w - 74, fsz(), 0, T(MG_COL_TEXT), c.name.c_str());
        const std::string t = seconds(c.length) + " s";
        text(r.r() - 6 - text_w(t.c_str(), nullptr, fsz() - 2, 0), r.cy(), fsz() - 2, 0, T(MG_COL_TEXT_DIM), t.c_str());
        if (h.click) { d.a.clip = c.name; d.a.t = 0; d.a.playing = d.a.once = true; d.a.keys.clear(); d.a.zoom = 0; }
    }
    top().y += 4;
    if (mg_button_ex("New animation##clip", "plus", f.clips.empty() ? MG_BUTTON_ACCENT : 0)) {
        FormClip c;
        c.name = clip_unique(f, f.clips.empty() ? "intro" : "animation"); c.open = f.clips.empty();
        f.clips.push_back(c);
        d.a.clip = c.name; d.a.t = 0; d.a.playing = false; d.a.keys.clear(); d.a.zoom = 0;
    }
    if (FormClip* c = f.clip(d.a.clip)) {
        mg_separator();
        std::string n = c->name;
        if (edit_text("Name##clip", n, "") && !n.empty()) { const std::string from = c->name; std::string q; for (char ch : n) if (isalnum((u8)ch) || ch == '_') q += ch; else if (ch == ' ') q += '_'; if (!q.empty() && q != from && !f.clip(q) && q.size() < 40) clip_rename(d, f, from, q); }
        c = f.clip(d.a.clip);
        mg_number("Length", &c->length, .1f, .05f, 600, "%.2f");
        choice("Plays", c->repeat, "once|over and over|there and back");
        int open = c->open;
        if (mg_toggle("Starts with the form", &open)) c->open = open != 0;
        std::vector<const char*> names{"Nothing"};
        int at = 0;
        for (auto& q : f.clips) if (&q != c) { if (q.name == c->after) at = (int)names.size(); names.push_back(q.name.c_str()); }
        if (names.size() > 1) { if (mg_combo("Starts after", &at, names.data(), (int)names.size())) c->after = at ? names[(size_t)at] : ""; mg_tooltip("It begins as soon as that one is done"); }
        mg_row_begin(3);
        const bool copy = mg_icon_button("clip copy", "copy", "Copy this animation"), back = mg_icon_button("clip back", "rotate-left", "A copy that runs backwards"), gone = mg_icon_button("clip delete", "trash", "Delete this animation");
        mg_row_end();
        if (copy || back) clip_copy(d, f, back);
        if (gone) clip_remove(d, f, std::string(d.a.clip));
    }
    mg_panel_end();
    lay_pop();
}
void moves_panel(Designer& d, Form& f, const Rect& area) {
    lay_push(Flow::V, area, M(MG_METRIC_GAP));
    mg_panel_begin("Moves##moves", "wand", area.h);
    const char* group = "";
    for (auto& m : MOVES) {
        if (strcmp(group, m.group)) { group = m.group; const Rect r = alloc(0, 20); text(r.x + 2, r.cy() + 2, fsz() - 1.5f, 1, T(MG_COL_TEXT_FAINT), group); top().y -= 4; }
        const Rect r = alloc(0, 28);
        top().y -= top().gap - 2;
        const u64 id = hash(hash(hash_id("move"), m.group), m.name);
        const Hit h = hit(id, r, false);
        const float v = anim(id, 0, h.hover ? 1.f : 0.f, 24);
        rect(r, M(MG_METRIC_FIELD_RADIUS), fade(T(MG_COL_TEXT), .07f * v));
        { // it shows what it does while the mouse is on it
            static const std::map<const char*, FormItem> all = [] { std::map<const char*, FormItem> o; for (auto& q : MOVES) { std::string t; for (auto& l : form_lines(q.keys)) t += "m " + l + "\n"; anim_read(o[q.keys], t); } return o; }();
            const FormItem& i = all.at(m.keys);
            Pose p;
            if (h.hover) {
                float end = .1f;
                for (auto& t : i.anim[0].tracks) end = std::max(end, t.keys.back().t);
                const std::string clip = "m";
                FormView w; w.design = true; w.clip = &clip; w.time = std::min(end, fmodf(g->time, end + (strcmp(m.group, "All the time") ? .5f : 0.f)));
                p = form_pose(Form(), i, w);
                g->animating = true;
            }
            Turn t; t.dx = clampf(p.x * .06f, -9, 9); t.dy = clampf(p.y * .06f, -9, 9); t.sx = p.scale * p.sx; t.sy = p.scale * p.sy; t.angle = p.turn; t.alpha = p.fade;
            const size_t from = g->dl->v.size();
            const Col c = h.hover && p.has >> A_ACCENT & 1 ? hex(p.look.accent) : mix(T(MG_COL_TEXT_DIM), T(MG_COL_ACCENT2), v);
            if (h.hover) { rect({r.x + 8, r.cy() - 8, 16 * p.reveal, 16}, 4, c); if (p.look.glow > 0) shadow({r.x + 8, r.cy() - 8, 16, 16}, 4, 3 + p.look.glow * .08f, fade(c, .8f)); } else icon(m.icon, r.x + 16, r.cy(), 14, c);
            transform(*g->dl, from, r.x + 16, r.cy(), t, g->clips.back());
        }
        text_fit(r.x + 34, r.cy(), r.w - 38, fsz(), 0, mix(T(MG_COL_TEXT_DIM), T(MG_COL_TEXT), .4f + .6f * v), m.name);
        if (h.click) move_apply(d, f, m);
    }
    top().y += 6;
    mg_slider_float("Faster", &d.a.pace, .25f, 4, "%.2fx");
    mg_tooltip("How fast the next move is that you choose");
    mg_slider_float("One by one", &d.a.stagger, 0, .5f, "%.2f s");
    mg_tooltip("Several controls start this much after each other");
    mg_panel_end();
    lay_pop();
}
void curve_editor(Designer& d, Form& f) { // how the picked keys go on to the next one
    std::vector<AnimKey*> v;
    for (auto& k : d.a.keys) if (AnimKey* a = key_find(f, d.a.clip, k)) v.push_back(a);
    if (v.empty()) { mg_text_muted("Click a key in the timeline to choose how it goes on from there."); return; }
    mg_text_muted(v.size() == 1 ? "From this key to the next" : ("From these " + std::to_string(v.size()) + " keys on").c_str());
    const char* const TIPS[] = {"Even", "Starts slowly", "Ends slowly", "Starts and ends slowly", "A little too far, then back", "Like rubber", "Like a ball", "Stays, then jumps", "Your own curve"};
    const Rect o = alloc(0, 104);
    const float w = (o.w - 4 * 6) / 5, h = 49;
    for (int k = 0; k < EASE_COUNT; k++) {
        const Rect r{o.x + (w + 6) * (float)(k % 5), o.y + (h + 6) * (float)(k / 5), w, h};
        const u64 id = hash(hash_id("ease"), ANIM_EASES[k]);
        const Hit q = hit(id, r, false);
        const bool on = v[0]->ease == k;
        panel(r, 7, on ? fade(T(MG_COL_ACCENT), .28f) : fade(T(MG_COL_FIELD), q.hover ? 1.f : .6f), on ? T(MG_COL_ACCENT) : T(MG_COL_BORDER));
        AnimKey e = k == EASE_OWN ? *v[0] : AnimKey();
        e.ease = k;
        const Rect c{r.x + 9, r.y + 13, r.w - 18, r.h - 26};
        float y = 0;
        for (int z = 1; z <= 24; z++) { const float y2 = clampf(anim_ease(e, (float)z / 24), -.35f, 1.35f); line(c.x + c.w * (float)(z - 1) / 24, c.b() - c.h * y, c.x + c.w * (float)z / 24, c.b() - c.h * y2, 1.6f, on ? T(MG_COL_TEXT) : T(MG_COL_TEXT_DIM)); y = y2; }
        if (q.click) for (auto* a : v) a->ease = k;
        set_last(id, r, q.hover);
        mg_tooltip(TIPS[k]);
    }
    const Rect all = alloc(0, 170), r{all.cx() - 65, all.y + 20, 130, 130};
    panel({all.x, all.y, all.w, all.h}, 8, fade(T(MG_COL_FIELD), .5f), T(MG_COL_BORDER));
    for (int k = 0; k <= 4; k++) { const float q = (float)k / 4; rect({r.x + r.w * q, r.y, 1, r.h}, 0, fade(T(MG_COL_TEXT), .07f)); rect({r.x, r.y + r.h * q, r.w, 1}, 0, fade(T(MG_COL_TEXT), .07f)); }
    AnimKey e = *v[0];
    float y = 0;
    clip_push(all);
    for (int z = 1; z <= 60; z++) { const float y2 = anim_ease(e, (float)z / 60); line(r.x + r.w * (float)(z - 1) / 60, r.b() - r.h * y, r.x + r.w * (float)z / 60, r.b() - r.h * y2, 2, T(MG_COL_ACCENT)); y = y2; }
    clip_pop();
    if (e.ease != EASE_OWN) { const float START[][4] = {{.3f, .3f, .7f, .7f}, {.42f, 0, 1, 1}, {0, 0, .58f, 1}, {.42f, 0, .58f, 1}, {.34f, 1.56f, .64f, 1}, {.3f, 1.8f, .5f, .8f}, {.4f, 0, .6f, 1.2f}, {.9f, 0, 1, .1f}}; memcpy(e.b, START[e.ease], sizeof e.b); }
    for (int k = 0; k < 2; k++) {
        const float hx = r.x + r.w * e.b[k * 2], hy = clampf(r.b() - r.h * e.b[k * 2 + 1], all.y + 7, all.b() - 7), ax = k ? r.r() : r.x, ay = k ? r.y : r.b();
        const u64 id = hash(hash_id("handle"), k ? "b" : "a");
        const Hit q = hit(id, {hx - 9, hy - 9, 18, 18}, false);
        line(ax, ay, hx, hy, 1.2f, fade(T(MG_COL_TEXT), .4f));
        circle(hx, hy, q.hover || q.held ? 7.f : 5.5f, e.ease == EASE_OWN ? T(MG_COL_WARNING) : T(MG_COL_TEXT_DIM));
        if (q.held) {
            e.b[k * 2] = clampf((g->mx - r.x) / r.w, 0, 1); e.b[k * 2 + 1] = clampf((r.b() - g->my) / r.h, -.15f, 1.15f);
            for (auto* a : v) { a->ease = EASE_OWN; memcpy(a->b, e.b, sizeof e.b); for (float& z : a->b) z = roundf(z * 100) / 100; }
            g->animating = true;
        }
    }
}
void starts_editor(Form& f, FormItem& i) { // what the control starts
    if (f.clips.empty()) return;
    std::vector<const char*> names{"Nothing"};
    for (auto& c : f.clips) names.push_back(c.name.c_str());
    const char* const LABELS[] = {"When clicked", "Mouse on it", "When changed"};
    for (int e = 0; e < EV_COUNT; e++) {
        if (e == EV_CHANGE && (!FORM_KINDS[i.kind].value || i.kind == F_PARTICLES)) continue;
        int at = 0;
        for (auto& p : i.plays) if (p.first == e) for (size_t k = 0; k < f.clips.size(); k++) if (f.clips[k].name == p.second) at = (int)k + 1;
        if (mg_combo(LABELS[e], &at, names.data(), (int)names.size())) {
            i.plays.erase(std::remove_if(i.plays.begin(), i.plays.end(), [&](const std::pair<int, std::string>& p) { return p.first == e; }), i.plays.end());
            if (at) i.plays.push_back({e, names[(size_t)at]});
        }
        if (e == EV_HOVER) mg_tooltip("It plays when the mouse comes, and backwards when it leaves");
    }
}
void animate_panel(Designer& d, Form& f, const Rect& area) {
    lay_push(Flow::V, area, M(MG_METRIC_GAP));
    FormItem* i = d.sel.empty() ? nullptr : f.find(d.sel.back());
    mg_panel_begin(((i ? i->name : std::string("Nothing selected")) + "##animate").c_str(), i ? FORM_KINDS[i->kind].icon : "cursor", area.h);
    if (!i) {
        mg_text_muted("Click a control on the canvas. Then go to another time below and move, turn or color it. Everything between is filled in.");
        if (!d.a.keys.empty()) curve_editor(d, f);
    } else {
        id_push(std::to_string(i->id).c_str());
        if (mg_fold_begin("Curve", "activity", &d.a.openCurve)) { curve_editor(d, f); mg_fold_end(); }
        if (mg_fold_begin("Starts", "zap", &d.a.openStarts)) { if (f.clips.empty()) mg_text_muted("There is no animation yet."); else starts_editor(f, *i); mg_fold_end(); }
        mg_text_muted(("At " + seconds(d.a.t) + " s").c_str());
        for (int p = 0; p < A_COUNT; p++) {
            if (!prop_fits(*i, p)) continue;
            const AnimPropInfo& q = ANIM_PROPS[p];
            const Rect r = alloc(0, 32);
            top().y -= top().gap - 3;
            const AnimTrack* t = anim_track(*i, d.a.clip, p, false);
            AnimKey now = now_of(d, f, *i, p);
            bool here = false;
            if (t) for (auto& k : t->keys) here = here || fabsf(k.t - d.a.t) < .005f;
            const u64 id = hash(hash_id("key"), q.id);
            const Rect m{r.x, r.cy() - 12, 22, 24};
            const Hit h = hit(id, m, false);
            diamond(m.cx(), m.cy(), here ? 6.5f : 5.5f, here ? T(MG_COL_WARNING) : t ? T(MG_COL_ACCENT) : fade(T(MG_COL_TEXT), h.hover ? .5f : .18f));
            set_last(id, m, h.hover);
            mg_tooltip(here ? "Take this key away" : "Set a key at this time");
            if (h.click) {
                d.a.playing = false;
                if (here) { d.a.keys = {{i->id, p, d.a.t}}; for (auto& k : t->keys) if (fabsf(k.t - d.a.t) < .005f) d.a.keys[0].t = k.t; keys_remove(d, f); }
                else { set_key(d, f, *i, p, now.v, now.c); d.a.keys = {{i->id, p, d.a.t}}; }
                continue;
            }
            lay_push(Flow::V, {r.x + 28, r.y, r.w - 28, r.h}, 0);
            if (q.color) {
                const Col c = hex(now.c);
                float k[4] = {c.r, c.g, c.b, c.a};
                if (mg_color(q.title, k)) { d.a.playing = false; for (int s : d.sel) if (FormItem* z = f.find(s)) set_key(d, f, *z, p, 0, std::max(1u, (unsigned)unhex({k[0], k[1], k[2], k[3]}))); }
            } else {
                const float was = now.v;
                const std::string fmt = std::string(p == A_VALUE && i->hi - i->lo <= 2 ? "%.2f" : "%.0f") + (!strcmp(q.unit, "%") ? "%%" : *q.unit == 'p' ? " px" : q.unit);
                if (mg_number(q.title, &now.v, p == A_VALUE ? std::max(.01f, i->step) : p == A_TURN || p >= A_SCALE ? 5.f : 1.f, q.lo, q.hi, fmt.c_str())) {
                    d.a.playing = false;
                    for (int s : d.sel) if (FormItem* z = f.find(s)) if (prop_fits(*z, p)) set_key(d, f, *z, p, z == i ? now.v : now_of(d, f, *z, p).v + now.v - was); // the others by as much
                }
            }
            lay_pop();
        }
        id_pop();
    }
    mg_panel_end();
    lay_pop();
}

// ---- in the properties -----------------------------------------------------------------------------------------------------

void hex_color(const char* label, unsigned& v) { const Col c = hex(v); float k[4] = {c.r, c.g, c.b, c.a}; if (mg_color(label, k)) v = std::max(1u, (unsigned)unhex({k[0], k[1], k[2], k[3]})); }
void shape_editor(FormItem& i) {
    FormStyle& s = i.look;
    unsigned a = s.fill ? s.fill : unhex(T(MG_COL_ACCENT)), b = s.accent ? s.accent : a, e = s.edge ? s.edge : unhex(T(MG_COL_TEXT));
    const unsigned a0 = a, b0 = b, e0 = e;
    hex_color("Color", a); if (a != a0) s.fill = a;
    hex_color("Flows into", b); if (b != b0) s.accent = b;
    if (b != a) { mg_slider_float("Direction", &i.step, 0, 360, "%.0f\xC2\xB0"); i.step = roundf(i.step); }
    if (i.style == 3 || i.style == 4) { mg_slider_float(i.style == 3 ? "Points" : "Sides", &i.hi, 3, 24, "%.0f"); i.hi = roundf(i.hi); }
    if (i.style == 3 || i.style == 6 || i.style == 7) { mg_slider_float(i.style == 7 ? "Hole" : "Inside", &i.lo, 5, 95, "%.0f%%"); i.lo = roundf(i.lo); }
    float r = std::max(0.f, s.radius), l = std::max(0.f, s.line);
    if (mg_slider_float("Round corners", &r, 0, 60, "%.0f px")) s.radius = roundf(r);
    if (mg_slider_float("Outline", &l, 0, 20, "%.0f px")) s.line = roundf(l);
    if (l > 0) { hex_color("Outline color", e); if (e != e0) s.edge = e; }
}
void particle_editor(FormItem& i) {
    Particles p = particles_read(i.items);
    const std::string was = particles_text(p);
    std::vector<const char*> names{"Own"};
    int at = 0;
    for (auto& q : PARTICLE_PRESETS) { if (particles_text(particles_read(q.text)) == was) at = (int)names.size(); names.push_back(q.name); }
    if (mg_combo("Start from", &at, names.data(), (int)names.size()) && at) p = particles_read(PARTICLE_PRESETS[at - 1].text);
    choice("Shape", p.shape, PARTICLE_SHAPES);
    hex_color("Color at first", p.color); hex_color("Color at the end", p.color2);
    for (int k = 0; k < PARTICLE_SETTING_COUNT; k++) { const ParticleSetting& q = PARTICLE_SETTINGS[k]; float& v = p.*q.at; mg_slider_float(q.title, &v, q.lo, q.hi, q.format); v = roundf(v * 10) / 10; }
    const std::string now = particles_text(p);
    if (now != was) i.items = now;
}
void pen_editor(Designer& d) {
    mg_row_begin(2);
    if (mg_button_ex(d.pen == 1 ? "Stop drawing" : "Draw", "pen", d.pen == 1 ? MG_BUTTON_ACCENT : 0)) d.pen = d.pen == 1 ? 0 : 1;
    if (mg_button_ex("Rub out", "eraser", d.pen == 2 ? MG_BUTTON_ACCENT : 0)) d.pen = d.pen == 2 ? 0 : 2;
    mg_row_end();
    hex_color("Pen color", d.ink);
    mg_slider_float("Pen width", &d.inkWidth, 1, 40, "%.0f px");
    d.inkWidth = roundf(d.inkWidth);
}
