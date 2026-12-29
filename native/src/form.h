// Forms: user interfaces that come from a file. form.cpp reads and shows them, designer.cpp edits them, codegen.cpp writes the code around them.
#pragma once
#include "internal.h"
#include <array>
#include <chrono>
#include <functional>
#include <map>

namespace mg {

enum FormKind {
    F_SHAPE, F_DRAW, F_PARTICLES,
    F_LABEL, F_MARKDOWN, F_ICON, F_BADGE, F_SEPARATOR, F_ALERT, F_AVATAR, F_STEPS, F_CRUMBS, F_PAGES, F_KEYS, F_SKELETON, F_EMPTY, F_EFFECT, F_BUBBLE, F_TICKER, F_ACTIVITY, F_FAQ, F_PRICE, F_COUNTDOWN, F_QR, F_QUOTE, F_CODEBOX, F_VOICE, F_MODEL,
    F_BUTTON, F_TOGGLE, F_CHECKBOX, F_TILE, F_RADIO, F_COMBO, F_MULTI, F_CHIPS, F_RATING, F_SEGMENTED, F_HOLD,
    F_INPUT, F_TEXTAREA, F_NUMBER, F_SLIDER, F_RANGE, F_KNOB, F_DATE, F_COLOR, F_KEY, F_ICONPICKER, F_PIN, F_PASSWORD, F_TIME, F_CALENDAR, F_JOYSTICK, F_SLOTS, F_EQUALIZER, F_STEPPER, F_LIKE, F_SWATCHES, F_COMPASS, F_CAROUSEL, F_WHEEL, F_PLAYER, F_MIC,
    F_PROGRESS, F_GAUGE, F_SPINNER, F_STAT, F_LIST, F_TABLE, F_CHART, F_DONUT, F_HEALTH, F_RADAR, F_VISUALIZER, F_BATTERY, F_RINGS, F_TREND,
    F_CARD, F_TABS, F_KIND_COUNT
};
struct FormKindInfo {
    const char *id, *title, *icon, *group;
    float w, h;        // size when it is added; h = 0: as high as the control likes
    bool tall, box;    // its height can be chosen; it holds other controls
    char value;        // b bool, n number, r range, i index, m several of the items, s text, c color, d date, k key, 0 none
    const char* props; // what the property grid shows besides name, place and size
    const char* styles;
};
extern const FormKindInfo FORM_KINDS[F_KIND_COUNT];
inline bool form_acts(int kind) { return kind == F_BUTTON || kind == F_HOLD || kind == F_PRICE; } // something happens, nothing is chosen

// How a control, or the form itself, differs from its theme. Colors are 0xRRGGBBAA, 0 = the one of the theme.
struct FormStyle {
    float opacity = 100;                 // percent
    unsigned color = 0, accent = 0, fill = 0, edge = 0; // text, accent, surface, border
    float radius = -1, line = -1;        // corners and width of the border; -1 = as the theme has it
    float shadow = 0, glow = 0, font = 0; // percent, percent, size of the text (0 = of the theme)
    int effect = 0, motion = 0;          // see FORM_EFFECTS and FORM_MOTIONS
    float delay = 0;                     // seconds before it enters
    float turn = 0;                      // degrees, clockwise
    int align = 0;                       // the text of a label, see FORM_ALIGNS
    int mask = 0, fade = 0;              // see FORM_MASKS and FORM_FADES
    float cut = 30, fading = 30;         // percent: how round the mask is, how far the sides fade
    bool plain() const { return !color && !accent && !fill && !edge && radius < 0 && line < 0 && shadow <= 0 && glow <= 0 && font <= 0 && !effect; }
};
extern const char* const FORM_EFFECTS;   // separated by |, the first is none
extern const char* const FORM_MOTIONS;
extern const char* const FORM_ALIGNS;
extern const char* const FORM_MASKS;
extern const char* const FORM_FADES;
int fade_sides(int fade); // mg_side
const int FORM_STYLE_COUNT = 19;
extern const char* const FORM_STYLE_KEYS[FORM_STYLE_COUNT];
std::string style_get(const FormStyle& s, const std::string& key);
bool style_set(FormStyle& s, const std::string& key, const std::string& value); // false: no such key, or the value makes no sense
void style_theme(const FormStyle& s, bool window); // changes g->th; the caller keeps the old one. window: for the frame around a form

// Animations. A form has a list of them; each control has the keys of its own properties, so they stay with it when it is copied or renamed.
enum AnimProp { A_X, A_Y, A_W, A_H, A_TURN, A_SCALE, A_SX, A_SY, A_FADE, A_COLOR, A_ACCENT, A_FILL, A_EDGE, A_RADIUS, A_SHADOW, A_GLOW, A_FONT, A_VALUE, A_REVEAL, A_COUNT };
struct AnimPropInfo { const char *id, *title, *icon, *unit; float usual, lo, hi; bool color; };
extern const AnimPropInfo ANIM_PROPS[A_COUNT]; // places and sizes are relative to those of the control
enum { EASE_HOLD = 7, EASE_OWN = 8, EASE_COUNT = 9 }; // after those of mg_easing
extern const char* const ANIM_EASES[EASE_COUNT];
struct AnimKey { float t = 0, v = 0; unsigned c = 0; int ease = MG_EASE_IN_OUT; float b[4] = {.42f, 0, .58f, 1}; }; // ease: how it goes on from here to the next one
struct AnimTrack { int prop = 0; std::vector<AnimKey> keys; };
struct AnimPart { std::string clip; std::vector<AnimTrack> tracks; };
struct FormClip { std::string name; float length = 1; int repeat = 0; bool open = false; std::string after; }; // repeat: once, loop, swing. open: starts with the form
struct ClipRun { std::string clip; float t = 0; int way = 1; bool done = false, paused = false; };
enum { EV_CLICK, EV_HOVER, EV_CHANGE, EV_COUNT };
extern const char* const ANIM_EVENTS[EV_COUNT];
extern const char* const ANIM_REPEATS[3];

enum { ANCHOR_LEFT = 1, ANCHOR_TOP = 2, ANCHOR_RIGHT = 4, ANCHOR_BOTTOM = 8 };

struct FormItem {
    int id = 0, parent = 0, page = 0; // parent 0 = the form itself; page: of a parent with tabs
    int kind = 0;
    std::string name, text, icon, hint, items, tooltip, format;
    float x = 0, y = 0, w = 0, h = 0, lo = 0, hi = 100, step = 1;
    int style = 0, anchor = ANCHOR_LEFT | ANCHOR_TOP;
    bool enabled = true, visible = true, locked = false; // locked: the designer does not move it
    FormStyle look;
    std::vector<AnimPart> anim;
    std::vector<std::pair<int, std::string>> plays; // which animation starts when something happens to it
    std::string enter; // a text box: the button that Enter presses
    std::string goes, sound; // after a click: the page to show, "back", "close" or an address, and what is heard
    std::string does; // what it is for in a game: the id of a FormAction, a space, and on what. The Code tab writes the function for it
    // the value, whatever the kind makes of it
    float num[4] = {0, 0, 0, 0};
    std::string str;
    // while it is shown
    bool event = false, over = false;
    Turn turned; // as it was drawn
    float high = 0; // as it was drawn the last time
    Rect shown, inner; // in the units it was drawn in; inner: where the coordinates of its children start
};
struct Form {
    std::string name, title = "Form", theme, background, path, sounds, music, shader, palette, glass, bloom; // shader and palette: the code of its own background and its own theme
    std::string enters; // the button that Enter pressed in this frame
    std::string went, window; // where the last click wants to go; window: one for all pages of a project
    float came = 1; int comes = 0; // how far a page is here, and from where: 0 it fades in, 1 from the right, -1 from the left, 2 from below
    float w = 480, h = 360;
    bool titlebar = true, resize = true;
    FormStyle look;
    float backdrop = 70; // how strong the background is, in percent
    std::vector<FormItem> items; // in drawing order
    int next = 1;
    std::vector<FormClip> clips;
    std::vector<ClipRun> runs; int drawn = -10; // what plays now, and the last frame it was shown in
    FormClip* clip(const std::string& n) { for (auto& c : clips) if (c.name == n) return &c; return nullptr; }
    const FormClip* clip(const std::string& n) const { for (auto& c : clips) if (c.name == n) return &c; return nullptr; }
    const void* themed = nullptr; // the start of MeGUI its theme was used in
    std::string file; // what the file said when it was read
    std::chrono::steady_clock::time_point looked;
    FormItem* find(int id) { for (auto& i : items) if (i.id == id) return &i; return nullptr; }
    FormItem* find(const char* n) { if (n) for (auto& i : items) if (i.name == n) return &i; return nullptr; }
    bool inside(int id, int box) { for (int k = 0; id && k < 64; k++) { if (id == box) return true; FormItem* i = find(id); id = i ? i->parent : 0; } return false; }
};
struct FormView { bool design = false; const std::string* clip = nullptr; float time = 0; }; // design: nothing reacts, hidden controls are shown faintly. clip: as it is at that time of an animation
struct Pose { bool any = false; unsigned has = 0; float x = 0, y = 0, w = 0, h = 0, turn = 0, scale = 1, sx = 1, sy = 1, fade = 1, value = 0, reveal = 1; FormStyle look; }; // a control right now

int anim_prop(const std::string& id);
float anim_ease(const AnimKey& k, float t);
AnimKey anim_at(const AnimTrack& a, float t);
AnimTrack* anim_track(FormItem& i, const std::string& clip, int prop, bool make);
AnimKey& anim_key(AnimTrack& a, float t); // the one there, or a new one
void anim_tidy(FormItem& i);
std::string anim_text(const FormItem& i);
void anim_read(FormItem& i, const std::string& s);
std::string plays_text(const FormItem& i);
void plays_read(FormItem& i, const std::string& s);
std::string clips_text(const Form& f);
void clips_read(Form& f, const std::string& s);
bool form_play(Form& f, const std::string& clip, int way = 1, float from = 0); // from below 0: from where it is
bool form_stop(Form& f, const std::string& clip); // "" = all
void form_advance(Form& f);
Pose form_pose(const Form& f, const FormItem& i, const FormView& view);

struct Stroke { unsigned color = 0; float width = 4; std::vector<std::pair<float, float>> at; };
std::vector<Stroke> strokes_read(const std::string& s);
std::string strokes_text(const std::vector<Stroke>& v);
void strokes_draw(const std::vector<Stroke>& v, const Rect& r, float reveal);
struct Particles { float amount = 60, life = 1.6f, speed = 120, way = 270, spread = 60, fall = 0, drag = 0, size = 7, end = 0, vary = 40, area = 0, sway = 0, spin = 0, glow = 60; unsigned color = 0xFFC247FF, color2 = 0xFF4D4DFF; int shape = 0; };
struct ParticleSetting { const char *id, *title; float lo, hi, usual; const char* format; float Particles::*at; };
extern const ParticleSetting PARTICLE_SETTINGS[];
extern const int PARTICLE_SETTING_COUNT;
extern const char* const PARTICLE_SHAPES;
Particles particles_read(const std::string& s);
std::string particles_text(const Particles& p);
void particles_draw(const Particles& p, const Rect& r, float strength, float time, int seed);
bool form_read_num(const std::string& s, float& out);
bool form_read_color(const std::string& s, unsigned& out);

Form* form_get(const char* name);
Form& form_make(const char* name);
bool form_parse(Form& f, const char* text, std::string& err); // f keeps what it had when it fails
std::string form_text(const Form& f);
std::string form_prop(const FormItem& i, const std::string& key);
const char* form_gives(const FormItem& i); // see mg_form_gives
bool form_prop_set(Form& f, FormItem& i, const std::string& key, const std::string& value);
std::string form_head(const Form& f, const std::string& key); // the same for the form itself
bool form_head_set(Form& f, const std::string& key, const std::string& value);
extern const std::vector<const char*> FORM_KEYS, FORM_HEAD_KEYS; // what is written to a file, in this order
std::string form_unique(Form& f, const std::string& base, int except = 0);
void form_rename(Form& f, FormItem& i, const std::string& name);
void form_fresh(FormItem& i, int kind); // what a new control of this kind has
FormItem& form_add(Form& f, int kind, int parent, float x, float y);
void form_draw(Form& f, const Rect& area, const FormView& view);
void turn_point(const Turn& t, float px, float py, float& x, float& y);
std::vector<std::string> form_lines(const std::string& s); // the items of a list
std::string form_num(float v);                             // the same text in every language of the system
struct FormProblem { int id; std::string text; };
std::vector<FormProblem> form_problems(Form& f); // what people would trip over. It has to have been shown once
inline Rect form_box(const FormItem& i) { return {i.x, i.y, i.w, std::max(i.h, i.shown.h)}; }
std::vector<int> form_insert(Form& f, const Form& from, int parent, int page, float x, float y); // the ids of the outermost ones
struct License { bool ok = false; int until = 0; std::string id, key, why; }; // until: 20271231, or 0 = it never ends
License license_read(const std::string& typed);
void pro_drop(); // forgets it until the next start
extern std::string pro_public; // 64 hexadecimal digits, see pro.h
struct Preset { const char *name, *group, *icon, *about; bool whole; const char* text; };
extern const int PRESET_COUNT;
const Preset* preset(int index);
const Preset* preset(const char* name);
const Preset* preset_gallery(const char* key, bool whole, float height);
void form_mini(Form& f, const Rect& r, bool frame); // a small picture of it
struct Page { std::string name, text; };
struct Project { std::string name, title, path, change = "fade"; std::vector<Page> pages; std::vector<std::string> was; int start = 0, now = -1, drawn = -1, asked = -1; std::string file; std::chrono::steady_clock::time_point looked; int find(const std::string& page) const; };
Project* project_get(const char* name); // these also make every mg_form_* function work with the name of a project
Form* project_form(Project& p, int page);
void project_follow(Project& p); // goes where the last click wants to go
void form_takeover(Form& now, Form& next, const std::string& was); // next becomes now, with what people entered
bool designer_whole(const char* form, std::string& text); // the designer has a project in this form
void designer_forget(const char* form);
void form_own(const Form& f);
bool own_background(const std::string& name, const std::string& code, std::string& err);
Theme theme_from(Col accent, bool light, float tint);
void own_studio_open(int tab); // 0 background, 1 theme
bool own_studio(Form& f);
std::string own_sample(int kind); // "" after the last
bool is_project(const std::string& text);
bool project_parse(Project& p, const std::string& text, std::string& err);
std::string project_text(const Project& p);
std::string page_name(const Project& p, const std::string& wanted, int except);
std::string form_quote(const std::string& s);
bool form_words(const std::string& line, std::vector<std::pair<std::string, std::string>>& out); // key=value
bool form_read(const char* path, std::string& out);
bool form_write(const char* path, const std::string& s);
bool form_embedded(const char* path, std::string& out, std::string& source); // a form inside of the program. source: the file to follow, or ""
bool open_link(const std::string& address);
std::string program_beside(const char* name); // the path of a program in the folder of this one, or only its name when it is not there
bool resource_read(const char* name, std::string& out); // Windows: a resource of the type MEGUI in the program
bool version_newer(const std::string& a, const std::string& b); // "1.14.0" comes after "1.13.1"
std::string version_found(); // what mg_update found, without asking
std::string version_in(const std::string& reply); // of the newest release, from GitHub's answer
struct Reply { int status = 0; std::string body, error; }; // status 0: there was no answer, see error
Reply http(const char* method, const std::string& url, const std::string& body = "", const std::string& secret = "", const std::vector<std::string>& heads = {}, int seconds = 15); // heads: more lines like "x-key: 1". // waits for the answer, so call it in a thread. body: JSON
std::string market_clean(const std::string& text, std::string& err, bool* less = nullptr); // a form of somebody else without code and web links, "" when it is none. less: something was taken out
void market_open(bool share);
bool market_dialog(const std::string& mine, std::string& chosen); // true: use the form chosen
void market_forget(); // tests
bool own_plain(const std::string& code, std::string& clean); // code made with the sliders, written again from their values. false: it is other code
struct FormAction { const char *id, *title, *on, *hint, *gives; }; // on: what to ask for, "" = nothing. gives: the kinds of controls it fits, see form_gives, "" = all
extern const std::vector<FormAction> FORM_ACTIONS; // codegen.cpp
const FormAction* form_action(const FormItem& i, std::string& on);
struct OwnElement { std::string name, text; };
std::vector<OwnElement> own_elements(); // what somebody made of controls and kept, own.cpp
bool own_element_keep(const std::string& name, const std::string& text);
void own_element_drop(const std::string& name);
std::string user_file(const char* app, const char* name); // where a program keeps things of its user
std::string form_code(Form& f, int language, bool embed);
std::string project_code(const Project& p, int language, bool embed);
std::string form_inside(const std::string& code); // the text of the form or project that a program has inside, "" = none
bool form_from_code(Form& f, const std::string& text, std::string& err, std::string& note); // the other way: draws what the code asks for
bool has_file_dialog(); // Windows, while the app has a window
std::string file_dialog(bool save, const char* filter_name, const char* extension); // "" = cancelled, or the system has none

} // namespace mg
