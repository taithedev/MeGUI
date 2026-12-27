// The visual designer for forms: toolbox, canvas, properties, outline, preview and code, all made with MeGUI itself.
#include "form.h"
#include <array>

using namespace mg;

namespace {

const char* const PREVIEW = "designer preview";
struct Template { const char *name, *icon, *about, *text; };
const Template TEMPLATES[] = {
    {"Empty", "square", "Start from nothing", "megui form 1\nform title=\"My form\" size=480,340\n"},
    {"Sign in", "user", "Name, password and a button", R"(megui form 1
form title="Sign in" size=320,306
icon logo at=142,0 size=36,36 icon=user style=accent
label welcome at=0,48 size=320,0 text="Welcome back" style=title anchor=left,top,right
label sub at=0,76 size=320,0 text="Sign in to continue." style=dim anchor=left,top,right
input user at=0,112 size=320,0 text=Name hint="Your name" anchor=left,top,right
input password at=0,172 size=320,0 text=Password style=password anchor=left,top,right
checkbox remember at=0,234 size=320,0 text="Keep me signed in" value=true anchor=left,top,right
button ok at=0,272 size=320,34 text="Sign in" icon=arrow-right style=accent anchor=left,right,bottom
)"},
    {"Settings", "settings", "Tabs with cards", R"(megui form 1
form title=Settings size=520,396
tabs pages at=0,0 size=520,346 items="General\nSound\nLook" anchor=left,top,right,bottom
  card start at=0,0 size=254,186 text=Start icon=power
    toggle autostart at=0,0 size=226,0 text="Start with the computer" anchor=left,top,right
    toggle updates at=0,38 size=226,0 text="Install updates" value=true anchor=left,top,right
    combo language at=0,78 size=226,0 text=Language items="English\nDeutsch\nFrançais\nEspañol" anchor=left,top,right
  card you at=266,0 size=254,186 text=You icon=user anchor=left,top,right
    input name at=0,0 size=226,0 text=Name hint="Your name" anchor=left,top,right
    date birthday at=0,70 size=226,0 text=Birthday value=2000-05-17 anchor=left,top,right
  slider volume at=0,4 size=520,0 page=1 text=Volume value=70 format="%.0f%%" anchor=left,top,right
  toggle mute at=0,58 size=520,0 page=1 text="Silent at night" value=true anchor=left,top,right
  color accent at=0,4 size=520,0 page=2 text="Accent color" anchor=left,top,right
  chips extras at=0,48 size=520,0 page=2 items="Glow\nGlass\nAnimations" value=0,2 anchor=left,top,right
button cancel at=300,362 size=104,34 text=Cancel anchor=right,bottom
button save at=416,362 size=104,34 text=Save icon=check style=accent anchor=right,bottom
)"},
    {"Dashboard", "chart", "Numbers, a chart and a table", R"(megui form 1
form title=Dashboard size=640,440
stat visitors at=0,0 size=204,0 text=Visitors hint="+12%" value="24,310" style=success
stat sales at=218,0 size=204,0 text=Sales hint="+4%" value="$8,120" style=success
stat errors at=436,0 size=204,0 text=Errors hint="+3" value=17 style=error
card traffic at=0,112 size=422,196 text="This week" icon=chart anchor=left,top,right
  chart week at=0,0 size=394,144 text=Visitors items="12\n19\n15\n27\n24\n33\n29" style=area anchor=left,top,right
card share at=436,112 size=204,196 text=Goal icon=target anchor=top,right
  gauge goal at=0,4 size=176,0 text="of 30k" value=81 format="%.0f%%"
table orders at=0,322 size=640,118 items="Order | Customer | Total\n1042 | Ada | $120\n1043 | Linus | $75\n1044 | Grace | $310" anchor=left,top,right,bottom
)"},
    {"Player", "music", "Music controls", R"(megui form 1
form title=Player size=340,330 background=aurora
icon cover at=100,0 size=140,120 icon=music style=accent anchor=top
label song at=0,132 size=340,0 text="Northern Lights" style=title anchor=left,top,right
label artist at=0,160 size=340,0 text="The Demo Band" style=dim anchor=left,top,right
slider position at=0,188 size=340,0 text=Position value=35 format="%.0f%%" anchor=left,top,right
button previous at=50,248 size=72,36 icon=skip-back style=glass anchor=bottom
button play at=134,248 size=72,36 icon=play style=accent anchor=bottom
button next at=218,248 size=72,36 icon=skip-forward style=glass anchor=bottom
rating stars at=0,300 size=340,0 text="Your rating" value=4 anchor=left,right,bottom
)"},
};
const char* const LANGUAGES[] = {"C++", "C", "C#", "Rust", "Lua", "Python", "JavaScript", "Java", "Unity (C#)", "Roblox (Luau)"};
const char* const ENDINGS[] = {"cpp", "c", "cs", "rs", "lua", "py", "mjs", "java", "cs", "luau"};

enum Drag { D_NONE, D_MOVE, D_SIZE, D_BOX, D_FORM };
struct Start { int id; Rect r; };
struct Designer {
    std::string form;
    std::vector<int> sel; // the last one leads
    float x = -60, y = -80, zoom = 1;
    bool placed = false; float view[5] = {}; // where the form was put in the middle, and in how much room
    int mode = 0, lang = 0, embed = 0, snap = 1;
    int drag = D_NONE, edges = 0;
    float px = 0, py = 0; bool moved = false;
    std::vector<Start> start;
    int tool = -1; bool toolOut = false; float toolX = 0, toolY = 0;
    std::vector<std::string> undo, redo;
    std::string last, seen, saved;
    float seenAt = 0;
    char find[64] = {};
    int over = 0; // the box things would drop into
    struct Guide { bool vertical; float at, a, b; };
    std::vector<Guide> guides;
    std::string wish;    // what to do after unsaved changes are dealt with
    std::vector<char> code; std::string wrote, trouble, left; bool own = true, moved2 = false; int shown = 0; // the Write tab: its text, the form it stands for, and what went wrong
    std::string preview, event; float pw = 0, ph = 0; float grabW = 0, grabH = 0; bool sizing = false;
    std::vector<char> path = std::vector<char>(1024);
    bool saveAs = false;
};
std::map<std::string, Designer>& all() { static std::map<std::string, Designer> d; return d; }

bool picked(const Designer& d, int id) { return std::find(d.sel.begin(), d.sel.end(), id) != d.sel.end(); }
bool typing() { return g->focus && g->edit.id == g->focus; }
void clean(Designer& d, Form& f) { d.sel.erase(std::remove_if(d.sel.begin(), d.sel.end(), [&](int id) { return !f.find(id); }), d.sel.end()); }
std::string short_name(const Form& f) { size_t p = f.path.find_last_of("/\\"); return f.path.empty() ? "Not saved yet" : p == f.path.npos ? f.path : f.path.substr(p + 1); }

// ---- history --------------------------------------------------------------------------------

void commit(Designer& d, Form& f, bool now) {
    std::string t = form_text(f);
    if (t != d.seen) { d.seen = t; d.seenAt = g->time; g->animating = true; }
    if (t == d.last || (!now && (g->time - d.seenAt < .35f || g->down[0]))) return;
    if (!d.last.empty()) { d.undo.push_back(d.last); if (d.undo.size() > 200) d.undo.erase(d.undo.begin()); }
    d.redo.clear();
    d.last = t;
}
void restore(Designer& d, Form& f, const std::string& t) {
    std::vector<std::string> names;
    for (int id : d.sel) if (FormItem* i = f.find(id)) names.push_back(i->name);
    std::string err;
    form_parse(f, t.c_str(), err);
    d.sel.clear();
    for (auto& n : names) if (FormItem* i = f.find(n.c_str())) d.sel.push_back(i->id);
    d.last = d.seen = t;
}
void step(Designer& d, Form& f, std::vector<std::string>& from, std::vector<std::string>& to) {
    commit(d, f, true);
    if (from.empty()) return;
    std::string t = from.back();
    from.pop_back();
    to.push_back(d.last);
    restore(d, f, t);
}
void undo_step(Designer& d, Form& f) { step(d, f, d.undo, d.redo); }
void redo_step(Designer& d, Form& f) { std::string t = form_text(f); if (t == d.last) step(d, f, d.redo, d.undo); }

void begin(Designer& d, Form& f, const std::string& text, const std::string& path) {
    std::string err;
    if (!form_parse(f, text.c_str(), err)) { mg_notify(MG_ERROR, "This form cannot be opened", err.c_str(), 6); return; }
    f.path = path;
    d.sel.clear(); d.undo.clear(); d.redo.clear();
    d.last = d.seen = d.saved = form_text(f);
    d.placed = false; d.pw = 0;
}
bool open_path(Designer& d, Form& f, const std::string& path) {
    std::string t;
    if (!form_read(path.c_str(), t)) { mg_notify(MG_ERROR, "Cannot open the file", path.c_str(), 6); return false; }
    begin(d, f, t, path);
    return true;
}
bool save_to(Designer& d, Form& f, std::string path) {
    if (path.empty()) return false;
    if (path.find_last_of('.') == path.npos || path.find_last_of('.') < path.find_last_of("/\\") + 1) path += ".megui";
    if (!mg_form_save(f.name.c_str(), path.c_str())) { mg_notify(MG_ERROR, "Cannot save", mg_error(), 6); return false; }
    f.file = d.saved = form_text(f);
    mg_notify(MG_SUCCESS, "Saved", short_name(f).c_str(), 2);
    return true;
}
void ask_path(Designer& d, const Form& f, bool save) { // for systems without a file dialog of their own
    d.saveAs = save;
    snprintf(d.path.data(), d.path.size(), "%s", f.path.empty() ? "form.megui" : f.path.c_str());
    mg_modal_open("designer path");
}
bool save(Designer& d, Form& f, bool as) {
    if (!f.path.empty() && !as) return save_to(d, f, f.path);
    if (has_file_dialog()) return save_to(d, f, file_dialog(true, "MeGUI form", "megui"));
    ask_path(d, f, true);
    return false;
}
void act(Designer& d, Form& f, const std::string& wish) {
    if (wish == "new") mg_modal_open("designer new");
    else if (wish == "close") g->wantClose = true;
    else if (wish == "open") {
        if (!has_file_dialog()) { ask_path(d, f, false); return; }
        std::string p = file_dialog(false, "MeGUI form", "megui");
        if (!p.empty()) open_path(d, f, p);
    }
}
void ask(Designer& d, Form& f, const std::string& wish) { // looks after unsaved changes first
    if (form_text(f) == d.saved) { act(d, f, wish); return; }
    d.wish = wish;
    mg_modal_open("designer unsaved");
}

// ---- editing --------------------------------------------------------------------------------------

void remove(Form& f, int id) {
    for (size_t k = 0; k < f.items.size();) { if (f.items[k].parent == id) { int c = f.items[k].id; remove(f, c); k = 0; } else k++; }
    f.items.erase(std::remove_if(f.items.begin(), f.items.end(), [&](const FormItem& i) { return i.id == id; }), f.items.end());
}
void remove_selected(Designer& d, Form& f) { for (int id : d.sel) if (f.find(id)) remove(f, id); d.sel.clear(); }
std::vector<int> outermost(Designer& d, Form& f) { // without what is inside another selected one
    std::vector<int> o;
    for (int id : d.sel) { FormItem* i = f.find(id); bool in = !i; for (int k : d.sel) in = in || (k != id && f.inside(i->parent, k)); if (!in) o.push_back(id); }
    return o;
}
std::string copy_text(Designer& d, Form& f) {
    Form c;
    std::vector<int> tops = outermost(d, f);
    for (auto& i : f.items) for (int t : tops) if (f.inside(i.id, t)) { c.items.push_back(i); if (i.id == t) { c.items.back().parent = 0; c.items.back().page = 0; } }
    return tops.empty() ? "" : form_text(c);
}
void paste(Designer& d, Form& f, const std::string& text) {
    Form c;
    std::string err;
    std::string left;
    if (text.empty() || (!form_parse(c, text.c_str(), err) && !form_from_code(c, text, err, left))) return; // a form, or code that makes one
    int parent = 0, page = 0;
    if (!d.sel.empty()) if (FormItem* i = f.find(d.sel.back())) { FormItem* b = FORM_KINDS[i->kind].box ? i : f.find(i->parent); if (b) { parent = b->id; page = (int)b->num[0]; } }
    d.sel.clear();
    std::map<int, int> ids;
    for (auto i : c.items) {
        const int old = i.id;
        i.id = ids[old] = f.next++;
        if (i.parent) i.parent = ids[i.parent];
        else { i.parent = parent; i.page = page; i.x += 16; i.y += 16; d.sel.push_back(i.id); }
        i.name = form_unique(f, i.name);
        f.items.push_back(i);
    }
}
Rect box_of(const FormItem& i) { return {i.x, i.y, i.w, std::max(i.h, i.shown.h)}; }
void align(Designer& d, Form& f, int how) {
    if (d.sel.empty()) return;
    FormItem* lead = f.find(d.sel.back());
    if (!lead) return;
    Rect to = box_of(*lead);
    if (d.sel.size() == 1) { // alone it moves in what it is in
        FormItem* p = f.find(lead->parent);
        to = {0, 0, p ? p->inner.w : f.w, p ? p->shown.b() - p->inner.y - (p->kind == F_CARD ? M(MG_METRIC_PADDING) : 0) : f.h};
        if (how >= 6) return;
    }
    if (how >= 8) { // the same space between
        std::vector<FormItem*> v;
        for (int id : d.sel) if (FormItem* i = f.find(id)) if (i->parent == lead->parent) v.push_back(i);
        if (v.size() < 3) return;
        const bool across = how == 8;
        std::sort(v.begin(), v.end(), [&](FormItem* a, FormItem* b) { return across ? a->x < b->x : a->y < b->y; });
        float used = 0;
        for (auto* i : v) used += across ? i->w : box_of(*i).h;
        const Rect a = box_of(*v.front()), b = box_of(*v.back());
        const float gap = ((across ? b.r() - a.x : b.b() - a.y) - used) / (float)(v.size() - 1);
        float at = across ? a.x : a.y;
        for (auto* i : v) { (across ? i->x : i->y) = roundf(at); at += (across ? i->w : box_of(*i).h) + gap; }
        return;
    }
    for (int id : d.sel) if (FormItem* i = f.find(id)) {
        if (d.sel.size() > 1 && (i == lead || i->parent != lead->parent)) continue;
        const float h = box_of(*i).h;
        if (how == 0) i->x = to.x;
        if (how == 1) i->x = roundf(to.cx() - i->w * .5f);
        if (how == 2) i->x = to.r() - i->w;
        if (how == 3) i->y = to.y;
        if (how == 4) i->y = roundf(to.cy() - h * .5f);
        if (how == 5) i->y = roundf(to.b() - h);
        if (how == 6) i->w = to.w;
        if (how == 7 && FORM_KINDS[i->kind].tall) i->h = to.h;
    }
}
void reorder(Designer& d, Form& f, bool front) {
    std::vector<FormItem> a, b;
    for (auto& i : f.items) (picked(d, i.id) ? a : b).push_back(i);
    auto &first = front ? b : a, &second = front ? a : b;
    first.insert(first.end(), second.begin(), second.end());
    f.items = first;
}

// ---- canvas -------------------------------------------------------------------------------------------

struct Themed { // draws with the theme of the form, whatever the designer looks like
    Theme old;
    explicit Themed(const Form& f) : old(g->th) { for (int k = 0; !f.theme.empty() && k < mg_theme_count(); k++) if (f.theme == mg_theme_name(k)) { g->th = k < theme_count() ? theme_make(k) : old; } }
    ~Themed() { g->th = old; }
};
float head_h(const Form& f) { return f.titlebar ? M(MG_METRIC_HEADER_HEIGHT) : 0; }
void frame_of(const Form& f, const Rect& r) { // the window around a form; r is the whole window
    const float rd = M(MG_METRIC_WINDOW_RADIUS);
    shadow({r.x, r.y + 6, r.w, r.h}, rd, 26, fade(T(MG_COL_SHADOW), .7f));
    Col bg = T(MG_COL_WINDOW), back = T(MG_COL_BACKGROUND);
    bg = mix(back, bg, bg.a); bg.a = 1;
    panel(r, rd, bg, T(MG_COL_BORDER));
    if (!f.titlebar) return;
    const float h = head_h(f), p = M(MG_METRIC_PADDING);
    text_fit(r.x + p, r.y + h * .5f, r.w - 90, fsz() + 1.5f, 1, T(MG_COL_TEXT), f.title.c_str());
    icon("minus", r.r() - 52, r.y + h * .5f, 15, T(MG_COL_TEXT_DIM));
    icon("x", r.r() - 22, r.y + h * .5f, 15, T(MG_COL_TEXT_DIM));
    rect({r.x + 1, r.y + h - 1, r.w - 2, 1}, 0, T(MG_COL_BORDER));
}
int pick(Form& f, int parent, float x, float y, const Designer* skip = nullptr, bool boxes = false) {
    for (size_t k = f.items.size(); k-- > 0;) {
        FormItem& i = f.items[k];
        if (i.parent != parent || i.shown.w <= 0 || !i.shown.has(x, y) || (skip && picked(*skip, i.id))) continue;
        if (FORM_KINDS[i.kind].box) { int c = pick(f, i.id, x, y, skip, boxes); return c ? c : i.id; }
        if (!boxes) return i.id;
    }
    return 0;
}
void snap_line(Designer& d, bool vertical, const std::vector<float>& mine, const std::vector<std::array<float, 3>>& theirs, float a, float b, float& move) {
    if (g->mods & 4) return; // Alt: free
    const float reach = 5 / g->cz;
    float best = reach, at = 0; bool found = false; std::array<float, 3> hit{};
    for (float m : mine) for (auto& t : theirs) { float k = t[0] - (m + move); if (fabsf(k) < fabsf(best) - .01f || (!found && fabsf(k) <= reach)) { best = k; at = t[0]; hit = t; found = true; } }
    if (found) { move += best; d.guides.push_back({vertical, at, std::min(a, hit[1]), std::max(b, hit[2])}); }
    else if (d.snap && !mine.empty()) move = roundf((mine[0] + move) / 8) * 8 - mine[0];
}
void lines_of(Designer& d, Form& f, int parent, bool vertical, std::vector<std::array<float, 3>>& out) { // what edges and centers can stick to, relative to the parent
    FormItem* p = f.find(parent);
    const float ox = p ? p->inner.x : 0, oy = p ? p->inner.y : 0;
    const float w = p ? p->inner.w : f.w, h = p ? p->shown.b() - p->inner.y - 14 : f.h;
    if (vertical) for (float k : {0.f, w * .5f, w}) out.push_back({k, 0, h}); else for (float k : {0.f, h * .5f, h}) out.push_back({k, 0, w});
    (void)ox; (void)oy;
    for (auto& i : f.items) if (i.parent == parent && !picked(d, i.id) && i.shown.w > 0) {
        const Rect r = box_of(i);
        if (vertical) for (float k : {r.x, r.cx(), r.r()}) out.push_back({k, r.y, r.b()}); else for (float k : {r.y, r.cy(), r.b()}) out.push_back({k, r.x, r.r()});
    }
}
void drop(Designer& d, Form& f, float ox, float oy) { // into the card or tab under the mouse
    for (int id : outermost(d, f)) {
        const int to = pick(f, 0, g->mx, g->my, &d, true);
        FormItem *i = f.find(id), *b = f.find(to);
        if (!i || i->parent == to || (b && f.inside(b->id, id))) continue;
        FormItem* p = f.find(i->parent);
        const float ax = i->x + (p ? p->inner.x : ox), ay = i->y + (p ? p->inner.y : oy);
        i->parent = to; i->page = b && b->kind == F_TABS ? (int)b->num[0] : 0;
        i->x = roundf(ax - (b ? b->inner.x : ox)); i->y = roundf(ay - (b ? b->inner.y : oy));
    }
}
void add_at(Designer& d, Form& f, int kind, float ox, float oy, bool centered) { // at the mouse, or in the middle of the form
    const FormKindInfo& k = FORM_KINDS[kind];
    const int to = centered ? 0 : pick(f, 0, g->mx, g->my, nullptr, true);
    FormItem* b = f.find(to);
    float x = centered ? 16 : g->mx - (b ? b->inner.x : ox) - k.w * .5f, y = centered ? 16 : g->my - (b ? b->inner.y : oy) - 14;
    const int page = b && b->kind == F_TABS ? (int)b->num[0] : 0;
    if (centered) for (bool hit = true; hit && y < f.h - 20;) { // the first free place
        hit = false;
        for (auto& i : f.items) if (!i.parent) { Rect r = box_of(i); if (x < r.r() && r.x < x + k.w && y < r.b() && r.y < y + std::max(k.h, 30.f)) { y = r.b() + 10; hit = true; } }
    }
    if (d.snap) { x = roundf(x / 8) * 8; y = roundf(y / 8) * 8; }
    FormItem& i = form_add(f, kind, to, roundf(x), roundf(y));
    i.page = page;
    d.sel = {i.id};
}
Rect handle_at(const Rect& r, int e, float s) {
    const float x = e & ANCHOR_LEFT ? r.x : e & ANCHOR_RIGHT ? r.r() : r.cx(), y = e & ANCHOR_TOP ? r.y : e & ANCHOR_BOTTOM ? r.b() : r.cy();
    return {x - s, y - s, 2 * s, 2 * s};
}

void canvas(Designer& d, Form& f, const Rect& area) {
    const float p = M(MG_METRIC_PADDING);
    if (d.placed && (d.view[3] != area.w || d.view[4] != area.h)) { // the window got another size: stay in the middle, unless somebody moved the view
        if (d.view[0] == d.x && d.view[1] == d.y && d.view[2] == d.zoom) d.placed = false;
        d.view[3] = area.w; d.view[4] = area.h;
    }
    if (!d.placed) { // the whole form in the middle
        d.placed = true;
        const float w = f.w + 2 * p + 40, h = f.h + 2 * p + head_h(f) + 40;
        d.zoom = 1;
        while (d.zoom > .3f && (w * d.zoom > area.w || h * d.zoom > area.h)) d.zoom *= powf(2, -.125f);
        d.x = f.w * .5f - area.w / d.zoom * .5f;
        d.y = (f.h - head_h(f)) * .5f - area.h / d.zoom * .5f;
        const float v[5] = {d.x, d.y, d.zoom, area.w, area.h};
        memcpy(d.view, v, sizeof v);
    }
    lay_push(Flow::V, area, 0);
    mg_canvas_begin("canvas", area.h, &d.x, &d.y, &d.zoom);
    float ox, oy;
    mg_canvas_point(0, 0, &ox, &oy);
    const Rect win{ox - p, oy - p - head_h(f), f.w + 2 * p, f.h + 2 * p + head_h(f)};
    {
        Themed use(f);
        frame_of(f, win);
        if (d.snap && g->cz > .7f) for (float x = 0; x <= f.w; x += 16) for (float y = 0; y <= f.h; y += 16) rect({ox + x - .5f, oy + y - .5f, 1, 1}, 0, fade(T(MG_COL_TEXT), .13f));
        const bool block = g->block, plain = g->plain;
        const size_t foc = g->focusOrder.size();
        const float wheel = g->wheel;
        g->block = g->plain = true; g->wheel = 0;
        lay_push(Flow::V, {ox, oy, f.w, f.h}, M(MG_METRIC_GAP));
        form_draw(f, {ox, oy, f.w, f.h}, {true});
        lay_pop();
        g->block = block; g->plain = plain; g->wheel = wheel;
        g->focusOrder.resize(std::min(foc, g->focusOrder.size()));
    }
    const float s = 1 / g->cz; // one pixel of the screen
    const Col ac = T(MG_COL_ACCENT);
    const Rect view = g->clips.back();
    const u64 id = hash_id("surface");
    d.guides.clear();

    // the form's own edges
    const Rect grip{win.r() - 6 * s, win.b() - 6 * s, 14 * s, 14 * s};
    const bool overGrip = !d.drag && grip.has(g->mx, g->my);
    int edges = 0;
    FormItem* lead = d.sel.size() == 1 ? f.find(d.sel[0]) : nullptr;
    const int HANDLES[] = {ANCHOR_LEFT | ANCHOR_TOP, ANCHOR_RIGHT | ANCHOR_TOP, ANCHOR_LEFT | ANCHOR_BOTTOM, ANCHOR_RIGHT | ANCHOR_BOTTOM, ANCHOR_LEFT, ANCHOR_RIGHT, ANCHOR_TOP, ANCHOR_BOTTOM};
    auto usable = [&](const FormItem& i, int e) { return FORM_KINDS[i.kind].tall || !(e & (ANCHOR_TOP | ANCHOR_BOTTOM)); };
    if (lead && lead->shown.w > 0 && !d.drag) for (int e : HANDLES) if (!edges && usable(*lead, e) && handle_at(lead->shown, e, 6 * s).has(g->mx, g->my)) edges = e;
    const int under = pick(f, 0, g->mx, g->my);

    const bool free = g->active == 0;
    Hit h = hit(id, view, false);
    if ((h.held || h.click) && free && g->pressed[0]) {
        d.px = g->mx; d.py = g->my; d.moved = false; d.start.clear();
        if (edges) { d.drag = D_SIZE; d.edges = edges; d.start.push_back({lead->id, {lead->x, lead->y, lead->w, std::max(lead->h, lead->shown.h)}}); }
        else if (overGrip) { d.drag = D_FORM; d.start.push_back({0, {0, 0, f.w, f.h}}); }
        else if (under) {
            FormItem* u = f.find(under);
            if (g->mods & 3) { if (picked(d, under)) d.sel.erase(std::find(d.sel.begin(), d.sel.end(), under)); else d.sel.push_back(under); }
            else if (!picked(d, under)) d.sel = {under};
            else { d.sel.erase(std::find(d.sel.begin(), d.sel.end(), under)); d.sel.push_back(under); }
            if (u->kind == F_TABS && g->my < u->shown.y + 32) { const int n = (int)form_lines(u->items).size(); if (n) u->num[0] = clampf(floorf((g->mx - u->shown.x) / u->shown.w * n), 0, (float)n - 1); }
            if (picked(d, under)) { d.drag = D_MOVE; for (int k : outermost(d, f)) d.start.push_back({k, box_of(*f.find(k))}); }
        } else { if (!(g->mods & 3)) d.sel.clear(); d.drag = D_BOX; }
    }
    if (h.hover && g->pressed[1] && under) { if (!picked(d, under)) d.sel = {under}; }
    if (h.hover && g->pressed[1]) mg_popup_open("designer menu");
    const float mx = g->mx - d.px, my = g->my - d.py;
    if (d.drag && (fabsf(mx) + fabsf(my)) * g->cz > 3) d.moved = true;
    d.over = 0;
    if (d.drag == D_MOVE && d.moved && !d.start.empty()) {
        FormItem* a = f.find(d.start[0].id);
        Rect u = d.start[0].r;
        for (auto& q : d.start) { const float x1 = std::max(u.r(), q.r.r()), y1 = std::max(u.b(), q.r.b()); u.x = std::min(u.x, q.r.x); u.y = std::min(u.y, q.r.y); u.w = x1 - u.x; u.h = y1 - u.y; }
        float dx = mx, dy = my;
        if (g->mods & 1) { if (fabsf(dx) > fabsf(dy)) dy = 0; else dx = 0; } // Shift: along one axis
        if (a) {
            std::vector<std::array<float, 3>> v, w;
            lines_of(d, f, a->parent, true, v); lines_of(d, f, a->parent, false, w);
            snap_line(d, true, {u.x, u.cx(), u.r()}, v, u.y + dy, u.b() + dy, dx);
            snap_line(d, false, {u.y, u.cy(), u.b()}, w, u.x + dx, u.r() + dx, dy);
            if (g->mods & 1) { if (fabsf(mx) > fabsf(my)) dy = 0; else dx = 0; }
            for (auto& q : d.start) if (FormItem* i = f.find(q.id)) { i->x = roundf(q.r.x + dx); i->y = roundf(q.r.y + dy); }
        }
        d.over = pick(f, 0, g->mx, g->my, &d, true);
        g->cursor = 2;
    }
    if (d.drag == D_SIZE && d.moved) if (FormItem* i = f.find(d.start[0].id)) {
        Rect r = d.start[0].r;
        std::vector<std::array<float, 3>> v, w;
        lines_of(d, f, i->parent, true, v); lines_of(d, f, i->parent, false, w);
        float dx = mx, dy = my;
        if (d.edges & (ANCHOR_LEFT | ANCHOR_RIGHT)) snap_line(d, true, {d.edges & ANCHOR_LEFT ? r.x : r.r()}, v, r.y, r.b(), dx);
        if (d.edges & (ANCHOR_TOP | ANCHOR_BOTTOM)) snap_line(d, false, {d.edges & ANCHOR_TOP ? r.y : r.b()}, w, r.x, r.r(), dy);
        if (d.edges & ANCHOR_LEFT) { dx = std::min(dx, r.w - 16); i->x = roundf(r.x + dx); i->w = roundf(r.r()) - i->x; }
        if (d.edges & ANCHOR_RIGHT) i->w = std::max(16.f, roundf(r.w + dx));
        if (d.edges & ANCHOR_TOP) { dy = std::min(dy, r.h - 16); i->y = roundf(r.y + dy); i->h = roundf(r.b()) - i->y; }
        if (d.edges & ANCHOR_BOTTOM) i->h = std::max(16.f, roundf(r.h + dy));
    }
    if (d.drag == D_FORM) { const Rect r = d.start[0].r; const float q = d.snap && !(g->mods & 4) ? 8.f : 1.f; f.w = clampf(roundf((r.w + mx) / q) * q, 80, 10000); f.h = clampf(roundf((r.h + my) / q) * q, 60, 10000); }
    if (d.drag && !g->down[0]) {
        if (d.drag == D_MOVE && d.moved) drop(d, f, ox, oy);
        if (d.drag == D_BOX && d.moved) {
            const Rect b{std::min(d.px, g->mx), std::min(d.py, g->my), fabsf(mx), fabsf(my)};
            for (auto& i : f.items) { const Rect c = intersect(b, i.shown); if (!i.parent && i.shown.w > 0 && c.w > 0 && c.h > 0 && !picked(d, i.id)) d.sel.push_back(i.id); }
        }
        d.drag = D_NONE;
    }
    if (edges || d.drag == D_SIZE) { const int e = edges ? edges : d.edges; const bool x = e & (ANCHOR_LEFT | ANCHOR_RIGHT), y = e & (ANCHOR_TOP | ANCHOR_BOTTOM); g->cursor = x && y ? 5 : x ? 3 : 4; }
    else if (overGrip || d.drag == D_FORM) g->cursor = 5;
    else if (h.hover && !under) g->cursor = 0;

    // a control from the toolbox
    const bool here = d.tool >= 0 && d.toolOut && view.has(g->mx, g->my);
    if (here) {
        const FormKindInfo& k = FORM_KINDS[d.tool];
        const Rect r{g->mx - k.w * .5f, g->my - 14, k.w, std::max(k.h, 28.f)};
        d.over = pick(f, 0, g->mx, g->my, nullptr, true);
        rect(r, 8, fade(ac, .18f)); border(r, 8, 1.5f * s, ac);
        text_center(r, fsz(), 1, T(MG_COL_TEXT), k.title);
    }
    if (d.tool >= 0 && !g->down[0]) {
        if (here) add_at(d, f, d.tool, ox, oy, false);
        else if (!d.toolOut) add_at(d, f, d.tool, ox, oy, true);
        d.tool = -1; d.toolOut = false;
        lead = nullptr;
    }

    if (FormItem* b = f.find(d.over)) border(b->shown, M(MG_METRIC_CARD_RADIUS), 2 * s, fade(T(MG_COL_SUCCESS), .9f));
    if (!d.drag && h.hover && under && !picked(d, under)) border(f.find(under)->shown, 4, 1 * s, fade(ac, .6f));
    for (int k : d.sel) if (FormItem* i = f.find(k)) if (i->shown.w > 0) {
        border({i->shown.x - 1 * s, i->shown.y - 1 * s, i->shown.w + 2 * s, i->shown.h + 2 * s}, 4, 1.5f * s, k == d.sel.back() ? ac : fade(ac, .6f));
    }
    if (lead && f.find(lead->id) && d.sel.size() == 1 && lead->shown.w > 0) {
        for (int e : HANDLES) if (usable(*lead, e)) { const Rect q = handle_at(lead->shown, e, 4 * s); circle(q.cx(), q.cy(), 4.5f * s, ac); circle(q.cx(), q.cy(), 3 * s, {1, 1, 1, 1}); }
        if (d.drag == D_SIZE || (d.drag == D_MOVE && d.moved)) {
            const std::string t = d.drag == D_SIZE ? form_num(lead->w) + " x " + form_num(std::max(lead->h, lead->shown.h)) : form_num(lead->x) + ", " + form_num(lead->y);
            const float fs = 12 * s, w = text_w(t.c_str(), nullptr, fs, 1) + 14 * s;
            const Rect q{lead->shown.cx() - w * .5f, lead->shown.b() + 10 * s, w, 20 * s};
            rect(q, 6 * s, ac); text_center(q, fs, 1, T(MG_COL_ON_ACCENT), t.c_str());
        }
    }
    if (d.drag == D_MOVE || d.drag == D_SIZE) for (auto& q : d.guides) {
        FormItem *i = f.find(d.start.empty() ? 0 : d.start[0].id), *b = i ? f.find(i->parent) : nullptr;
        const float x = b ? b->inner.x : ox, y = b ? b->inner.y : oy;
        const Col c = T(MG_COL_DANGER);
        if (q.vertical) line(x + q.at, y + q.a - 6 * s, x + q.at, y + q.b + 6 * s, 1.2f * s, c); else line(x + q.a - 6 * s, y + q.at, x + q.b + 6 * s, y + q.at, 1.2f * s, c);
    }
    if (d.drag == D_BOX && d.moved) { const Rect b{std::min(d.px, g->mx), std::min(d.py, g->my), fabsf(mx), fabsf(my)}; rect(b, 2, fade(ac, .12f)); border(b, 2, 1 * s, ac); }
    for (int k = 0; k < 3; k++) line(grip.x + (3 + 3.f * k) * s, win.b() - 2 * s, win.r() - 2 * s, grip.y + (3 + 3.f * k) * s, 1.2f * s, overGrip || d.drag == D_FORM ? ac : fade(T(MG_COL_TEXT_DIM), .6f));
    mg_canvas_end();
    lay_pop();
    if (d.drag) g->animating = true;
}

void keys(Designer& d, Form& f) {
    if (typing() || !g->popups.empty() || d.drag) return;
    const int C = 2;
    if (take_key(261) || take_key(259)) remove_selected(d, f);
    if (take_key('A', C)) { d.sel.clear(); for (auto& i : f.items) if (!i.parent) d.sel.push_back(i.id); }
    if (take_key('C', C) && !d.sel.empty()) clipboard_set(copy_text(d, f));
    if (take_key('X', C) && !d.sel.empty()) { clipboard_set(copy_text(d, f)); remove_selected(d, f); }
    if (take_key('V', C)) paste(d, f, clipboard_get());
    if (take_key('D', C)) paste(d, f, copy_text(d, f));
    if (take_key(256) && !d.sel.empty()) { FormItem* i = f.find(d.sel.back()); const int up = i ? i->parent : 0; d.sel.clear(); if (up) d.sel.push_back(up); }
    const int arrows[4] = {262, 263, 264, 265}; const float ax[4] = {1, -1, 0, 0}, ay[4] = {0, 0, 1, -1};
    for (int k = 0; k < 4; k++) for (int m : {0, 1, 2}) if (!d.sel.empty()) while (take_key(arrows[k], m)) for (int id : outermost(d, f)) if (FormItem* i = f.find(id)) {
        if (m == 2) { i->w = std::max(16.f, i->w + ax[k]); if (FORM_KINDS[i->kind].tall) i->h = std::max(16.f, i->h + ay[k]); } // Ctrl: the size
        else { i->x += ax[k] * (m ? 8 : 1); i->y += ay[k] * (m ? 8 : 1); }
    }
}

// ---- panels around it -------------------------------------------------------------------------------------

void toolbox(Designer& d, const Rect& area) {
    lay_push(Flow::V, area, M(MG_METRIC_GAP));
    mg_panel_begin("Controls##toolbox", "grid", area.h);
    mg_search("find", d.find, sizeof d.find, "Find");
    const char* group = "";
    for (int k = 0; k < F_KIND_COUNT; k++) {
        const FormKindInfo& i = FORM_KINDS[k];
        std::string a = i.title, b = d.find;
        for (char& c : a) c = (char)tolower((u8)c);
        for (char& c : b) c = (char)tolower((u8)c);
        if (a.find(b) == a.npos) continue;
        if (strcmp(group, i.group)) { group = i.group; Rect r = alloc(0, 20); text(r.x + 2, r.cy() + 2, fsz() - 1.5f, 1, T(MG_COL_TEXT_FAINT), group); top().y -= 4; }
        const Rect r = alloc(0, 30);
        top().y -= top().gap - 2;
        const u64 id = hash(hash_id("tool"), i.id);
        const Hit h = hit(id, r, false);
        const float v = anim(id, 0, h.hover || h.held ? 1.f : 0.f, 24);
        rect(r, M(MG_METRIC_FIELD_RADIUS), fade(T(MG_COL_TEXT), .07f * v));
        icon(i.icon, r.x + 16, r.cy(), 15, mix(T(MG_COL_TEXT_DIM), T(MG_COL_ACCENT2), v));
        text_fit(r.x + 34, r.cy(), r.w - 38, fsz(), 0, mix(T(MG_COL_TEXT_DIM), T(MG_COL_TEXT), .4f + .6f * v), i.title);
        if ((h.held || h.click) && g->pressed[0]) { d.tool = k; d.toolOut = false; d.toolX = g->mx0; d.toolY = g->my0; }
    }
    if (d.tool >= 0 && fabsf(g->mx0 - d.toolX) + fabsf(g->my0 - d.toolY) > 6) d.toolOut = true;
    mg_panel_end();
    lay_pop();
}

bool edit_text(const char* label, std::string& s, const char* hint = "") {
    std::vector<char> b(s.size() + 1024);
    memcpy(b.data(), s.c_str(), s.size() + 1);
    if (!mg_input_text(label, b.data(), (int)b.size(), hint, 0)) return false;
    s = b.data();
    return true;
}
bool edit_area_of(const char* label, std::string& s, float height) {
    mg_text_muted(label);
    top().y -= 5;
    std::vector<char> b(s.size() + 4096);
    memcpy(b.data(), s.c_str(), s.size() + 1);
    if (!mg_text_area(label, b.data(), (int)b.size(), height, 0)) return false;
    s = b.data();
    return true;
}
void pair(const char* a, float* x, const char* b, float* y, float lo, float hi, const char* fmt = "%.0f", float step = 1) {
    const Rect r = alloc(0, 32);
    const float half = (r.w - 10) * .5f, name = std::max(16.f, std::max(text_w(a, nullptr, fsz(), 0), text_w(b, nullptr, fsz(), 0)) + 6);
    for (int k = 0; k < 2; k++) {
        const float at = r.x + (half + 10) * (float)k;
        text(at, r.cy(), fsz(), 0, T(MG_COL_TEXT_DIM), k ? b : a);
        lay_push(Flow::V, {at + name, r.y, half - name, r.h}, 0);
        mg_number((std::string("##") + (k ? b : a)).c_str(), k ? y : x, step, lo, hi, fmt);
        lay_pop();
    }
}
void anchors(FormItem& i) { // which sides of the surroundings it stays with
    const Rect o = alloc(0, 84);
    text_fit(o.x, o.y + 14, o.w - 130, fsz(), 0, T(MG_COL_TEXT), "Sticks to");
    for (int k = 0; k < 2; k++) text_fit(o.x, o.y + 34 + 15.f * k, o.w - 130, fsz() - 2, 0, T(MG_COL_TEXT_DIM), k ? "size changes" : "When the window");
    const Rect r{o.r() - 116, o.y + 2, 116, 80}, in{r.cx() - 24, r.cy() - 13, 48, 26};
    panel(r, 8, fade(T(MG_COL_FIELD), .6f), T(MG_COL_BORDER));
    rect(in, 5, fade(T(MG_COL_ACCENT), .3f)); border(in, 5, 1, fade(T(MG_COL_ACCENT), .7f));
    const struct { int side; Rect hot; float x1, y1, x2, y2; } bars[] = {
        {ANCHOR_LEFT, {r.x, in.y - 4, in.x - r.x, in.h + 8}, r.x + 5, r.cy(), in.x - 5, r.cy()}, {ANCHOR_RIGHT, {in.r(), in.y - 4, r.r() - in.r(), in.h + 8}, in.r() + 5, r.cy(), r.r() - 5, r.cy()},
        {ANCHOR_TOP, {in.x, r.y, in.w, in.y - r.y}, r.cx(), r.y + 5, r.cx(), in.y - 5}, {ANCHOR_BOTTOM, {in.x, in.b(), in.w, r.b() - in.b()}, r.cx(), in.b() + 5, r.cx(), r.b() - 5}};
    for (auto& b : bars) {
        const Hit h = hit(hash(hash_id("anchor"), std::to_string(b.side).c_str()), b.hot, false);
        if (h.click) i.anchor ^= b.side;
        line(b.x1, b.y1, b.x2, b.y2, i.anchor & b.side ? 4.f : 2.f, i.anchor & b.side ? T(MG_COL_ACCENT) : fade(T(MG_COL_TEXT), h.hover ? .5f : .2f));
    }
}
void value_editor(FormItem& i) {
    std::vector<std::string> l = form_lines(i.items);
    if (i.kind == F_TABLE && !l.empty()) l.erase(l.begin());
    std::vector<const char*> it;
    for (auto& s : l) it.push_back(s.c_str());
    int v = (int)i.num[0];
    switch (FORM_KINDS[i.kind].value) {
    case 'b': mg_toggle("On at the start", &v); i.num[0] = (float)v; break;
    case 'n': mg_number("Value", &i.num[0], i.kind == F_RATING ? 1 : i.step > 0 ? i.step : 1, i.kind == F_RATING ? 0 : i.lo, std::max(i.lo, i.hi), i.hi - i.lo <= 2 ? "%.2f" : "%.0f"); break;
    case 'r': pair("From", &i.num[0], "To", &i.num[1], i.lo, std::max(i.lo, i.hi)); break;
    case 'i': if (!it.empty()) { it.insert(it.begin(), "Nothing"); v = std::max(0, std::min((int)it.size() - 1, v + 1)); if (mg_combo("Chosen", &v, it.data(), (int)it.size())) i.num[0] = (float)v - 1; } break;
    case 'm': if (!it.empty()) { unsigned m = (unsigned)v; if (mg_multi_combo("Chosen", &m, it.data(), std::min(24, (int)it.size()))) i.num[0] = (float)m; } break;
    case 's':
        if (i.kind == F_ICONPICKER) { char b[64]; snprintf(b, sizeof b, "%s", i.str.c_str()); if (mg_icon_picker("Value", b, sizeof b)) i.str = b; }
        else if (i.kind == F_TEXTAREA) edit_area_of("Value", i.str, 76);
        else edit_text("Value", i.str);
        break;
    case 'c': mg_color("Value", i.num); break;
    case 'd': { int m = (int)i.num[1], q = (int)i.num[2]; if (mg_date("Value", &v, &m, &q)) { i.num[0] = (float)v; i.num[1] = (float)m; i.num[2] = (float)q; } break; }
    case 'k': if (mg_keybind("Value", &v)) i.num[0] = (float)v; break;
    default: break;
    }
}
void align_buttons(Designer& d, Form& f) {
    const char* const TIPS[] = {"Left edges", "Centers, side by side", "Right edges", "Top edges", "Centers, one above the other", "Bottom edges", "Same width", "Same height", "Same space across", "Same space down"};
    const Rect r = alloc(0, 62);
    const float c = r.w / 5;
    for (int k = 0; k < 10; k++) {
        const Rect b{r.x + c * (float)(k % 5) + 2, r.y + 31.f * (float)(k / 5) + 1, c - 4, 29};
        const u64 id = hash(hash_id("align"), std::to_string(k).c_str());
        const bool off = (k >= 6 && d.sel.size() < 2) || (k >= 8 && d.sel.size() < 3);
        Hit h;
        if (!off) h = hit(id, b, false);
        rect(b, 6, fade(T(MG_COL_TEXT), h.held ? .16f : h.hover ? .1f : .045f));
        const Col q = fade(h.hover ? T(MG_COL_ACCENT2) : T(MG_COL_TEXT), off ? .25f : .85f);
        const float x = b.cx(), y = b.cy();
        if (k < 3) { const float e = x + (float)(k - 1) * 9; rect({e - .75f, y - 9, 1.5f, 18}, 0, q); const float w1 = 14, w2 = 8; for (int j = 0; j < 2; j++) { const float w = j ? w2 : w1; rect({k == 0 ? e + 2 : k == 1 ? e - w * .5f : e - 2 - w, y - 6 + 7.f * (float)j, w, 5}, 1.5f, q); } }
        else if (k < 6) { const float e = y + (float)(k - 4) * 9; rect({x - 9, e - .75f, 18, 1.5f}, 0, q); for (int j = 0; j < 2; j++) { const float w = j ? 8.f : 14.f; rect({x - 6 + 7.f * (float)j, k == 3 ? e + 2 : k == 4 ? e - w * .5f : e - 2 - w, 5, w}, 1.5f, q); } }
        else if (k == 6 || k == 7) { const Rect a = k == 6 ? Rect{x - 8, y - 6, 16, 5} : Rect{x - 6, y - 8, 5, 16}, z = k == 6 ? Rect{x - 8, y + 1, 16, 5} : Rect{x + 1, y - 8, 5, 16}; rect(a, 1.5f, q); rect(z, 1.5f, q); }
        else for (int j = -1; j < 2; j++) rect(k == 8 ? Rect{x - 2 + 7.f * (float)j, y - 7, 4, 14} : Rect{x - 7, y - 2 + 7.f * (float)j, 14, 4}, 1.2f, q);
        if (h.click) align(d, f, k);
        set_last(id, b, h.hover);
        mg_tooltip(TIPS[k]);
    }
}
void properties(Designer& d, Form& f, const Rect& area) {
    lay_push(Flow::V, area, M(MG_METRIC_GAP));
    const bool one = d.sel.size() == 1;
    FormItem* i = one ? f.find(d.sel[0]) : nullptr;
    const std::string title = i ? FORM_KINDS[i->kind].title : d.sel.empty() ? "Form" : std::to_string(d.sel.size()) + " controls";
    mg_panel_begin((title + "##properties").c_str(), i ? FORM_KINDS[i->kind].icon : "sliders", area.h);
    id_push(i ? std::to_string(i->id).c_str() : d.sel.empty() ? "form" : "many");
    if (i) {
        const char* p = FORM_KINDS[i->kind].props;
        auto has = [&](const char* w) { std::string s = std::string(" ") + p + " "; return s.find(std::string(" ") + w + " ") != s.npos; };
        std::string name = i->name;
        if (edit_text("Name", name) && !name.empty()) i->name = form_unique(f, name, i->id);
        if (has("text")) { if (i->kind == F_MARKDOWN || i->kind == F_LABEL) edit_area_of("Text", i->text, 62); else edit_text("Text", i->text); }
        if (has("hint")) edit_text(i->kind == F_STAT ? "Change" : i->kind == F_BADGE ? "Label" : i->kind == F_TILE ? "Second line" : "Hint", i->hint);
        if (has("icon")) { char b[64]; snprintf(b, sizeof b, "%s", i->icon.c_str()); if (mg_icon_picker("Icon", b, sizeof b)) i->icon = b; }
        if (*FORM_KINDS[i->kind].styles) {
            std::vector<std::string> s;
            for (const char* q = FORM_KINDS[i->kind].styles;; q++) { if (s.empty() || *q == '|') { s.emplace_back(); if (*q == '|') continue; } if (!*q) break; s.back() += *q; }
            std::vector<const char*> it;
            for (auto& q : s) it.push_back(q.c_str());
            mg_combo("Style", &i->style, it.data(), (int)it.size());
        }
        if (has("items")) edit_area_of(i->kind == F_TABLE ? "Rows, cells between |, first the header" : i->kind == F_CHART ? "Numbers, one per line" : i->kind == F_DONUT ? "Name = number, one per line" : i->kind == F_TABS ? "Tabs, one per line" : "Choices, one per line", i->items, 92);
        if (has("min")) pair("Min", &i->lo, "Max", &i->hi, -1e6f, 1e6f, i->hi - i->lo <= 2 ? "%.2f" : "%.0f"); else if (has("max")) mg_number("Most", &i->hi, 1, 1, 10, "%.0f");
        if (has("step")) mg_number("Step", &i->step, .1f, 0, 1e6f, "%.2f");
        if (has("format")) {
            const char* const F[] = {"", "%.1f", "%.2f", "%.0f%%", "%.0f px", "%.0f ms"}; const char* const S[] = {"12", "12.3", "12.34", "12%", "12 px", "12 ms"};
            int k = 0;
            for (int q = 0; q < 6; q++) if (i->format == F[q]) k = q;
            if (mg_combo("Shown as", &k, S, 6)) i->format = F[k];
        }
        if (has("value")) value_editor(*i);
        mg_separator();
        pair("X", &i->x, "Y", &i->y, -10000, 10000);
        if (FORM_KINDS[i->kind].tall) pair("W", &i->w, "H", &i->h, 8, 10000); else mg_number("Width", &i->w, 1, 8, 10000, "%.0f");
        anchors(*i);
        if (FormItem* b = f.find(i->parent)) if (b->kind == F_TABS) {
            std::vector<std::string> l = form_lines(b->items);
            std::vector<const char*> it;
            for (auto& s : l) it.push_back(s.c_str());
            if (!it.empty() && mg_combo("On tab", &i->page, it.data(), (int)it.size())) b->num[0] = (float)i->page;
        }
        mg_separator();
        int on = i->enabled, seen = i->visible;
        if (mg_toggle("Can be used", &on)) i->enabled = on != 0;
        if (mg_toggle("Visible", &seen)) i->visible = seen != 0;
        if (!FORM_KINDS[i->kind].box) edit_text("Tooltip", i->tooltip);
    } else if (d.sel.empty()) {
        edit_text("Title", f.title);
        pair("W", &f.w, "H", &f.h, 60, 10000, "%.0f", 8);
        std::vector<std::string> names{"The app's"};
        for (int k = 0; k < mg_theme_count(); k++) names.push_back(mg_theme_name(k));
        std::vector<const char*> it;
        int at = 0;
        for (size_t k = 0; k < names.size(); k++) { it.push_back(names[k].c_str()); if (names[k] == f.theme) at = (int)k; }
        if (mg_combo("Theme", &at, it.data(), (int)it.size())) f.theme = at ? names[(size_t)at] : "";
        const char* const B[] = {"none", "aurora", "silk", "flow", "eclipse", "waves", "grid", "nebula", "stars", "particles", "fireflies", "snow", "rain", "confetti", "lights"};
        int b = 0;
        for (int k = 0; k < 15; k++) if (f.background == B[k]) b = k;
        if (mg_combo("Background", &b, B, 15)) f.background = b ? B[b] : "";
        int bar = f.titlebar, size = f.resize;
        if (mg_toggle("Title bar", &bar)) f.titlebar = bar != 0;
        if (mg_toggle("Can be resized", &size)) f.resize = size != 0;
        mg_text_muted("Drag a control from the left onto the form, or click it. Click a control to change it.");
    } else {
        FormItem* first = f.find(d.sel.back());
        float w = first ? first->w : 0;
        if (first && mg_number("Width", &w, 1, 8, 10000, "%.0f")) for (int id : d.sel) if (FormItem* q = f.find(id)) q->w = w;
        int on = first && first->enabled, seen = first && first->visible;
        if (mg_toggle("Can be used", &on)) for (int id : d.sel) if (FormItem* q = f.find(id)) q->enabled = on != 0;
        if (mg_toggle("Visible", &seen)) for (int id : d.sel) if (FormItem* q = f.find(id)) q->visible = seen != 0;
    }
    if (!d.sel.empty()) {
        mg_text_muted(one ? "Line up inside the form" : "Line up with the last one");
        align_buttons(d, f);
        mg_row_begin(2);
        if (mg_button_ex("To the front", "arrow-up", 0)) reorder(d, f, true);
        if (mg_button_ex("To the back", "arrow-down", 0)) reorder(d, f, false);
        if (mg_button_ex("Duplicate", "copy", 0)) paste(d, f, copy_text(d, f));
        if (mg_button_ex("Delete", "trash", MG_BUTTON_DANGER)) remove_selected(d, f);
        mg_row_end();
    }
    id_pop();
    mg_panel_end();
    lay_pop();
}
void outline(Designer& d, Form& f, int parent, int depth) {
    if (depth > 32) return;
    for (size_t k = 0; k < f.items.size(); k++) {
        const FormItem i = f.items[k];
        if (i.parent != parent) continue;
        const Rect o = alloc(0, 26);
        top().y -= top().gap - 1;
        const Rect r = o;
        const u64 id = hash(hash_id("outline"), std::to_string(i.id).c_str());
        const Hit h = hit(id, r, false);
        const bool on = picked(d, i.id);
        rect(r, 6, on ? fade(T(MG_COL_ACCENT), .24f) : fade(T(MG_COL_TEXT), h.hover ? .06f : 0.f));
        const float x = r.x + 8 + 14.f * (float)depth;
        icon(FORM_KINDS[i.kind].icon, x + 6, r.cy(), 13, on ? T(MG_COL_ACCENT2) : T(MG_COL_TEXT_DIM));
        text_fit(x + 20, r.cy(), r.r() - x - 24, fsz() - .5f, 0, i.visible ? T(MG_COL_TEXT) : T(MG_COL_TEXT_FAINT), i.name.c_str());
        if (h.click) {
            if (g->mods & 3) { if (on) d.sel.erase(std::find(d.sel.begin(), d.sel.end(), i.id)); else d.sel.push_back(i.id); } else d.sel = {i.id};
            for (int q = i.id; q;) { FormItem *c = f.find(q), *b = c ? f.find(c->parent) : nullptr; if (b && b->kind == F_TABS) b->num[0] = (float)c->page; q = b ? b->id : 0; } // open the tabs around it
        }
        outline(d, f, i.id, depth + 1);
    }
}

void preview(Designer& d, Form& f, const Rect& area) {
    const std::string t = form_text(f);
    Form& v = form_make(PREVIEW);
    if (d.preview != t || d.pw <= 0) { std::string err; form_parse(v, t.c_str(), err); d.preview = t; d.pw = f.w; d.ph = f.h; d.event = "Try it. Drag the corner to see what sticks to which side."; }
    const float p = M(MG_METRIC_PADDING), hh = head_h(v);
    panel(area, M(MG_METRIC_CARD_RADIUS), fade(T(MG_COL_FIELD), .4f), T(MG_COL_BORDER));
    clip_push(area.inset(1));
    const float w = std::min(d.pw + 2 * p, area.w - 24), h = std::min(d.ph + 2 * p + hh, area.h - 60);
    const Rect win{floorf(area.cx() - w * .5f), floorf(area.y + 16), w, h};
    {
        Themed use(v);
        frame_of(v, win);
        const Rect in{win.x, win.y + hh, win.w, win.h - hh};
        scroll_begin(hash_id("preview"), in, p, M(MG_METRIC_GAP), false);
        const Rect c{top().x, top().y, in.w - 2 * p, in.h - 2 * p};
        form_draw(v, c, {});
        scroll_end();
    }
    for (auto& i : v.items) if (i.event) d.event = i.name + (i.kind == F_BUTTON ? " was clicked" : " is now " + std::string(FORM_KINDS[i.kind].value == 's' ? "\"" + i.str.substr(0, 60) + "\"" : FORM_KINDS[i.kind].value == 'i' ? "\"" + std::string(mg_form_text(PREVIEW, i.name.c_str())) + "\"" : form_prop(i, "value")));
    const Rect grip{win.r() - 12, win.b() - 12, 18, 18};
    const Hit q = hit(hash_id("preview size"), grip, false);
    if (q.held && g->pressed[0]) { d.grabW = d.pw - 2 * g->mx; d.grabH = d.ph - g->my; }
    if (q.held) { d.pw = clampf(2 * g->mx + d.grabW, 80, area.w - 24 - 2 * p); d.ph = clampf(g->my + d.grabH, 60, area.h - 60 - 2 * p - hh); g->animating = true; } // it stays in the middle, so both sides move
    if (q.hover || q.held) g->cursor = 5;
    for (int k = 0; k < 3; k++) line(win.r() - 11 + 3.f * (float)k, win.b() - 3, win.r() - 3, win.b() - 11 + 3.f * (float)k, 1.2f, q.hover || q.held ? T(MG_COL_ACCENT) : T(MG_COL_TEXT_DIM));
    text_center({area.x, area.b() - 32, area.w, 24}, fsz(), 0, T(MG_COL_TEXT_DIM), d.event.c_str());
    clip_pop();
}
// ---- writing ------------------------------------------------------------------------------------------

const size_t CODE_MOST = 1 << 18;
void write_set(Designer& d, const std::string& s) { d.code.assign(CODE_MOST, 0); memcpy(d.code.data(), s.data(), std::min(s.size(), CODE_MOST - 1)); }
void write_read(Designer& d, Form& f) { // the text became something else: draw what it says
    const std::string t = d.code.data();
    d.own = t.compare(0, 11, "megui form ") == 0;
    d.moved2 = false;
    Form n; n.name = f.name; n.path = f.path; n.title = f.title; n.theme = f.theme; n.background = f.background; n.titlebar = f.titlebar; n.resize = f.resize;
    if (!form_from_code(n, t, d.trouble, d.left)) return;
    d.trouble.clear();
    const bool size = n.w != f.w || n.h != f.h;
    std::vector<std::string> names;
    for (int id : d.sel) if (FormItem* i = f.find(id)) names.push_back(i->name);
    n.themed = f.themed; n.file = f.file; n.looked = f.looked;
    f = std::move(n);
    d.sel.clear();
    for (auto& s : names) if (FormItem* i = f.find(s.c_str())) d.sel.push_back(i->id);
    if (size) d.placed = false;
    d.wrote = form_text(f);
}
void write_code(Designer& d, Form& f, const Rect& area) {
    const std::string now = form_text(f);
    if (d.code.empty()) { write_set(d, now); d.wrote = now; }
    if (d.wrote != now) { // changed on the canvas, by undo, or another file was opened
        d.wrote = now;
        if (d.own) { write_set(d, now); d.trouble.clear(); d.left.clear(); } else d.moved2 = true;
    }
    lay_push(Flow::V, area, M(MG_METRIC_GAP));
    mg_row_begin(3);
    if (mg_button_ex("Paste code", "clipboard", MG_BUTTON_ACCENT)) { const std::string s = clipboard_get(); if (!s.empty()) { write_set(d, s); write_read(d, f); } }
    mg_tooltip("Replaces the text below with what you copied");
    if (mg_button_ex("Clear", "eraser", 0)) { write_set(d, ""); d.own = false; d.left.clear(); d.trouble = "Write something, for example  button(\"Save\")"; f.items.clear(); d.wrote = form_text(f); }
    if (mg_button_ex("Example", "sparkles", 0)) { write_set(d, "window(\"Settings\", 420, 300)\n\ncard(\"Sound\", \"volume\")\n  slider(\"Volume\", 60, 0, 100)\n  toggle(\"Music\", true)\n\ncard(\"You\", \"user\")\n  input(\"Name\", hint = \"Your name\")\n  combo(\"Language\", 0, [\"English\", \"Deutsch\"])\n  row(2)\n    button(\"Cancel\")\n    button(\"Save\", \"check\", accent)\n"); write_read(d, f); }
    mg_row_end();
    const float foot = 40;
    if (mg_text_area("write", d.code.data(), (int)d.code.size(), std::max(60.f, top().bottom - top().y - foot), MG_TEXT_LINE_NUMBERS | MG_TEXT_CODE)) write_read(d, f);
    if (d.moved2) {
        mg_row_begin(2);
        mg_text_muted("You moved things by hand.");
        if (mg_button_ex("Show it as text", "edit", 0)) { write_set(d, now); d.own = true; d.moved2 = false; d.left.clear(); }
        mg_row_end();
    } else {
        const std::string s = !d.trouble.empty() ? d.trouble : std::to_string(f.items.size()) + (f.items.size() == 1 ? " control" : " controls") + (d.left.empty() ? "" : ". Not for forms, left out: " + d.left);
        text_fit(top().x + 4, top().y + 14, area.w - 8, fsz(), 0, d.trouble.empty() ? T(MG_COL_TEXT_DIM) : T(MG_COL_WARNING), s.c_str());
    }
    lay_pop();
}

void code(Designer& d, Form& f, const Rect& area) {
    lay_push(Flow::V, area, M(MG_METRIC_GAP));
    mg_row_begin(4);
    mg_combo("##language", &d.lang, LANGUAGES, 10);
    mg_toggle("Form inside the code", &d.embed);
    std::string s = form_code(f, d.lang, d.embed != 0);
    if (mg_button_ex("Copy", "copy", MG_BUTTON_ACCENT)) { clipboard_set(s); mg_notify(MG_SUCCESS, "Copied", "Paste it into your program.", 2); }
    if (has_file_dialog() && mg_button_ex("Save the code", "save", 0)) { std::string p = file_dialog(true, LANGUAGES[d.lang], ENDINGS[d.lang]); if (!p.empty()) mg_notify(form_write(p.c_str(), s) ? MG_SUCCESS : MG_ERROR, "Save the code", p.c_str(), 3); }
    mg_row_end();
    std::vector<char> b(s.begin(), s.end());
    b.push_back(0); b.push_back(0);
    mg_text_area("code", b.data(), (int)b.size(), top().bottom - top().y, MG_TEXT_READ_ONLY | MG_TEXT_LINE_NUMBERS | MG_TEXT_CODE);
    lay_pop();
}

void dialogs(Designer& d, Form& f) {
    if (mg_modal_begin("designer new", "New form", 440)) {
        for (auto& t : TEMPLATES) {
            const Rect r = alloc(0, 50);
            const u64 id = widget_id(t.name);
            const Hit h = hit(id, r);
            panel(r, M(MG_METRIC_FIELD_RADIUS), mix(T(MG_COL_FIELD), fade(T(MG_COL_ACCENT), .25f), h.hover ? 1.f : 0.f), h.hover ? T(MG_COL_ACCENT) : T(MG_COL_BORDER));
            icon(t.icon, r.x + 26, r.cy(), 20, T(MG_COL_ACCENT2));
            text(r.x + 52, r.y + 17, fsz(), 1, T(MG_COL_TEXT), t.name);
            text(r.x + 52, r.y + 34, fsz() - 1.5f, 0, T(MG_COL_TEXT_DIM), t.about);
            focus_ring(h, r, M(MG_METRIC_FIELD_RADIUS));
            if (h.click) { begin(d, f, t.text, ""); d.saved = ""; mg_popup_close(); }
        }
        mg_modal_end();
    }
    if (mg_modal_begin("designer unsaved", "Save your changes?", 380)) {
        mg_text_muted("The form has changes that are not saved yet.");
        mg_row_begin(3);
        if (mg_button_ex("Save", "save", MG_BUTTON_ACCENT)) { mg_popup_close(); if (save(d, f, false)) act(d, f, d.wish); }
        if (mg_button_ex("Do not save", "", MG_BUTTON_DANGER)) { mg_popup_close(); act(d, f, d.wish); }
        if (mg_button("Cancel")) mg_popup_close();
        mg_row_end();
        mg_modal_end();
    }
    if (mg_modal_begin("designer path", d.saveAs ? "Save the form" : "Open a form", 460)) {
        mg_input_text("File", d.path.data(), (int)d.path.size(), "form.megui", 0);
        mg_row_begin(2);
        if (mg_button_ex(d.saveAs ? "Save" : "Open", "check", MG_BUTTON_ACCENT)) { mg_popup_close(); if (d.saveAs) save_to(d, f, d.path.data()); else open_path(d, f, d.path.data()); }
        if (mg_button("Cancel")) mg_popup_close();
        mg_row_end();
        mg_modal_end();
    }
    if (mg_popup_begin("designer menu", 210)) {
        const bool any = !d.sel.empty();
        if (any && mg_menu_item("Cut", "x", "Ctrl+X")) { clipboard_set(copy_text(d, f)); remove_selected(d, f); }
        if (any && mg_menu_item("Copy", "copy", "Ctrl+C")) clipboard_set(copy_text(d, f));
        if (mg_menu_item("Paste", "clipboard", "Ctrl+V")) paste(d, f, clipboard_get());
        if (any && mg_menu_item("Duplicate", "copy", "Ctrl+D")) paste(d, f, copy_text(d, f));
        if (any) mg_separator();
        if (any && mg_menu_item("To the front", "arrow-up", "")) reorder(d, f, true);
        if (any && mg_menu_item("To the back", "arrow-down", "")) reorder(d, f, false);
        if (any && mg_menu_item("Delete", "trash", "Del")) remove_selected(d, f);
        mg_popup_end();
    }
}

} // namespace

extern "C" int mg_designer(const char* form, unsigned flags) {
    if (!g || g->win || !form) return 0;
    Designer& d = all()[form];
    if (!form_get(form)) begin(d, form_make(form), TEMPLATES[1].text, "");
    Form& f = *form_get(form);
    if (d.form.empty()) { d.form = form; d.last = d.seen = d.saved = form_text(f); }
    const bool inside = (flags & MG_DESIGNER_INSIDE) != 0; // the program around it has the file
    flags &= ~(unsigned)MG_DESIGNER_INSIDE;
    bool wants = false;
    const std::string before = d.saved;
    const bool plain = g->plain;
    g->plain = true; // the designer has its own undo
    clean(d, f);
    if (mg_window_begin("MeGUI Designer", 1180, 760, flags)) {
        const bool dirty = !inside && form_text(f) != d.saved;
        mg_header_begin();
        mg_title("Designer", inside ? f.name.c_str() : (short_name(f) + (dirty ? "  \xE2\x80\xA2  changed" : "")).c_str());
        if (!inside && mg_button_ex("New", "file-plus", MG_BUTTON_GHOST)) ask(d, f, "new");
        if (!inside && mg_button_ex("Open", "folder", MG_BUTTON_GHOST)) ask(d, f, "open");
        if (!inside && mg_button_ex("Save", "save", dirty ? MG_BUTTON_ACCENT : MG_BUTTON_GHOST)) save(d, f, false);
        const char* const M4[] = {"Design", "Write", "Preview", "Code"};
        mg_tabs("mode", M4, 4, &d.mode);
        if (d.shown != d.mode) { d.placed = false; d.shown = d.mode; }
        mg_header_right();
        if (mg_icon_button("undo", "rotate-left", "Undo (Ctrl+Z)")) undo_step(d, f);
        if (mg_icon_button("redo", "rotate-right", "Redo (Ctrl+Y)")) redo_step(d, f);
        if (mg_icon_button("grid", d.snap ? "grid" : "grid-dots", d.snap ? "Grid: on" : "Grid: off")) d.snap = !d.snap;
        if (mg_icon_button("fit", "maximize", "Show the whole form")) d.placed = false;
        if (!inside && flags & MG_WINDOW_FILL && mg_window_controls() && form_text(f) != d.saved) { g->wantClose = false; ask(d, f, "close"); }
        mg_header_end();
        if (!typing()) {
            if (take_key('Z', 2)) undo_step(d, f);
            if (take_key('Y', 2) || take_key('Z', 3)) redo_step(d, f);
        }
        if (inside) wants = take_key('S', 2);
        else {
            if (take_key('S', 2)) save(d, f, false);
            if (take_key('S', 3)) save(d, f, true);
            if (take_key('O', 2)) ask(d, f, "open");
            if (take_key('N', 2)) ask(d, f, "new");
        }
        if (d.mode == 0 || (d.mode == 1 && !typing())) keys(d, f);
        mg_content_begin();
        const Layout l = top();
        const float gap = 10, left = d.mode == 0 ? 186.f : 0.f, right = d.mode == 0 ? 292.f : 0.f, h = std::max(120.f, l.bottom - l.y);
        const Rect mid{l.x + (left > 0 ? left + gap : 0), l.y, std::max(100.f, l.w - left - right - (left > 0 ? 2 * gap : 0)), h};
        if (d.mode == 0) {
            const float tree = floorf(h * .3f);
            toolbox(d, {l.x, l.y, left, h});
            canvas(d, f, mid);
            clean(d, f);
            properties(d, f, {l.x + l.w - right, l.y, right, h - tree - gap});
            clean(d, f);
            lay_push(Flow::V, {l.x + l.w - right, l.y + h - tree, right, tree}, M(MG_METRIC_GAP));
            mg_panel_begin("All controls##outline", "layers", tree);
            outline(d, f, 0, 0);
            if (f.items.empty()) mg_text_muted("Nothing here yet.");
            mg_panel_end();
            lay_pop();
        } else if (d.mode == 1) {
            const float w = floorf(mid.w * .44f);
            write_code(d, f, {mid.x, mid.y, w, mid.h});
            canvas(d, f, {mid.x + w + gap, mid.y, mid.w - w - gap, mid.h});
            clean(d, f);
        } else if (d.mode == 2) preview(d, f, mid);
        else code(d, f, mid);
        top().y = l.y + h + top().gap;
        mg_content_end();
        dialogs(d, f);
    }
    mg_window_end();
    g->plain = plain;
    f.w = clampf(f.w, 80, 10000); f.h = clampf(f.h, 60, 10000);
    clean(d, f);
    commit(d, f, false);
    return inside ? wants : d.saved != before && !f.path.empty();
}
