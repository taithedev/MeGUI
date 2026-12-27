// Forms that are ready to use, and parts of forms. They are described in presets/*.mjs; tools/presets.mjs makes presets.inc from that.
#include "form.h"

namespace mg {

static const Preset PRESETS[] = {
#include "presets.inc"
};
const int PRESET_COUNT = (int)(sizeof PRESETS / sizeof *PRESETS);
const Preset* preset(int index) { return index >= 0 && index < PRESET_COUNT ? &PRESETS[index] : nullptr; }
const Preset* preset(const char* name) { if (name) for (auto& p : PRESETS) if (!strcmp(p.name, name)) return &p; return nullptr; }

std::vector<int> form_insert(Form& f, const Form& from, int parent, int page, float x, float y) {
    std::vector<int> tops;
    std::map<int, int> ids;
    std::map<std::string, std::string> names; // Enter presses the button that came with it
    const size_t first = f.items.size();
    for (auto i : from.items) {
        const int old = i.id;
        i.id = ids[old] = f.next++;
        if (i.parent) i.parent = ids[i.parent];
        else { i.parent = parent; i.page = page; i.x += x; i.y += y; tops.push_back(i.id); }
        const std::string was = i.name;
        i.name = names[was] = form_unique(f, i.name);
        f.items.push_back(i);
    }
    for (size_t k = first; k < f.items.size(); k++) if (auto n = names.find(f.items[k].enter); n != names.end()) f.items[k].enter = n->second;
    return tops;
}

// The real form, only smaller: nothing in it reacts.
void form_mini(Form& f, const Rect& r, bool frame) {
    const Theme before = g->th;
    form_own(f);
    if (!f.theme.empty()) for (int k = 0; k < mg_theme_count(); k++) if (f.theme == mg_theme_name(k)) g->th = theme_at(k);
    { FormStyle s = f.look; style_theme(s, true); }
    const float p = frame ? 16.f : 6.f, head = frame && f.titlebar ? 34.f : 0.f, w = f.w + 2 * p, h = f.h + 2 * p + head, s = std::min({r.w / w, r.h / h, 1.f});
    const Rect outer = g->clips.back(), win{r.x, r.y, w, h};
    const float mx = g->mx, my = g->my, wheel = g->wheel;
    const bool block = g->block, plain = g->plain;
    const size_t focus = g->focusOrder.size(), from = g->dl->v.size();
    g->mx = g->my = -1e6f; g->wheel = 0; g->block = g->plain = true;
    g->clips.push_back({-1e5f, -1e5f, 2e5f, 2e5f});
    if (frame) {
        Col bg = T(MG_COL_WINDOW);
        const Col back = T(MG_COL_BACKGROUND);
        bg = mix(back, bg, bg.a); bg.a = 1;
        panel(win, M(MG_METRIC_WINDOW_RADIUS), bg, T(MG_COL_BORDER));
        if (!f.background.empty()) effect(f.background.c_str(), win.inset(1), M(MG_METRIC_WINDOW_RADIUS), clampf(f.backdrop, 0, 100) / 100);
        if (head > 0) {
            text_fit(win.x + p, win.y + head * .55f, w - 60, fsz() + 1.5f, 1, T(MG_COL_TEXT), f.title.c_str());
            icon("x", win.r() - 20, win.y + head * .55f, 14, T(MG_COL_TEXT_DIM));
        }
    }
    const Rect in{win.x + p, win.y + p + head, f.w, f.h};
    lay_push(Flow::V, in, M(MG_METRIC_GAP));
    FormView view;
    view.design = true;
    form_draw(f, in, view);
    lay_pop();
    g->clips.pop_back();
    g->mx = mx; g->my = my; g->wheel = wheel; g->block = block; g->plain = plain;
    g->focusOrder.resize(std::min(focus, g->focusOrder.size()));
    Turn t;
    t.sx = t.sy = s;
    t.dx = (r.w - w * s) * .5f; t.dy = (r.h - h * s) * .5f;
    transform(*g->dl, from, r.x, r.y, t, outer);
    g->th = before;
}

static std::string small(std::string s) { for (char& c : s) c = (char)tolower((unsigned char)c); return s; }

// Groups on the left, pictures on the right. Returns what was chosen.
const Preset* preset_gallery(const char* key, bool whole, float height) {
    static std::map<std::string, Form> forms; // read once, when they are seen for the first time
    static std::map<std::string, std::pair<std::string, std::array<char, 64>>> states;
    auto& [group, find] = states[key];
    std::vector<std::pair<std::string, int>> groups{{"Everything", 0}};
    for (auto& p : PRESETS) if (p.whole == whole) { groups[0].second++; if (groups.back().first != p.group) groups.push_back({p.group, 0}); groups.back().second++; }
    const Rect all = alloc(0, height);
    const float side = 150, gap = 12;
    id_push(key);
    lay_push(Flow::V, {all.x, all.y, side, all.h}, 2);
    for (auto& [name, count] : groups) {
        const Rect r = alloc(0, 30);
        const u64 id = widget_id(name.c_str());
        const Hit h = hit(id, r);
        const bool on = group.empty() ? &name == &groups[0].first : group == name;
        const float v = anim(id, 0, on ? 1.f : h.hover ? .4f : 0.f, 20);
        rect(r, M(MG_METRIC_FIELD_RADIUS), fade(T(MG_COL_ACCENT), .2f * v));
        const std::string n = std::to_string(count);
        text_fit(r.x + 10, r.cy(), r.w - 46, fsz(), on, on ? T(MG_COL_TEXT) : T(MG_COL_TEXT_DIM), name.c_str());
        text(r.r() - 10 - text_w(n.c_str(), nullptr, fsz() - 2, 0), r.cy(), fsz() - 2, 0, T(MG_COL_TEXT_FAINT), n.c_str());
        focus_ring(h, r, M(MG_METRIC_FIELD_RADIUS));
        if (h.click) group = &name == &groups[0].first ? "" : name;
    }
    lay_pop();
    const Preset* chosen = nullptr;
    lay_push(Flow::V, {all.x + side + gap, all.y, all.w - side - gap, all.h}, 10);
    mg_search("##find", find.data(), (int)find.size(), whole ? "Search, for example shop or music" : "Search, for example card or buttons");
    const std::string want = small(find.data());
    std::vector<const Preset*> show;
    for (auto& p : PRESETS) if (p.whole == whole && (group.empty() || group == p.group) && small(std::string(p.name) + " " + p.group + " " + p.about).find(want) != std::string::npos) show.push_back(&p);
    mg_scroll_begin("##all", all.h - 46);
    top().gap = 12;
    const int cols = std::max(1, (int)((top().w + 12) / 200));
    const float w = (top().w - 12 * (float)(cols - 1)) / (float)cols, high = floorf(w * .72f);
    for (size_t k = 0; k < show.size();) {
        const Rect line = alloc(0, high + 40);
        const bool seen = intersect(line, g->clips.back()).h > 0;
        for (int x = 0; x < cols && k < show.size(); x++, k++) {
            if (!seen) continue;
            const Preset& p = *show[k];
            const Rect c{line.x + (w + 12) * (float)x, line.y, w, high};
            const u64 id = hash(hash_id("card"), p.name);
            const Hit h = hit(id, {c.x, c.y, c.w, line.h});
            const float v = anim(id, 0, h.hover ? 1.f : 0.f, 20);
            panel(c, M(MG_METRIC_CARD_RADIUS), mix(T(MG_COL_FIELD), fade(T(MG_COL_ACCENT), .22f), v), mix(T(MG_COL_BORDER), T(MG_COL_ACCENT), v));
            Form& f = forms[p.name];
            if (f.items.empty()) { std::string err; f.name = std::string("preset:") + p.name; form_parse(f, p.text, err); }
            clip_push(c.inset(1));
            form_mini(f, c.inset(10 - 3 * v), p.whole);
            clip_pop();
            text_fit(c.x + 2, c.b() + 13, w - 4, fsz(), 1, T(MG_COL_TEXT), p.name);
            text_fit(c.x + 2, c.b() + 29, w - 4, fsz() - 1.5f, 0, T(MG_COL_TEXT_DIM), p.about);
            focus_ring(h, c, M(MG_METRIC_CARD_RADIUS));
            if (h.click) chosen = &p;
        }
    }
    if (show.empty()) { const Rect line = alloc(0, 60); text_center(line, fsz(), 0, T(MG_COL_TEXT_FAINT), "Nothing has that name"); }
    mg_scroll_end();
    lay_pop();
    id_pop();
    return chosen;
}

} // namespace mg

using namespace mg;

extern "C" {
int mg_preset_count(void) { return PRESET_COUNT; }
const char* mg_preset_name(int index) { const Preset* p = preset(index); return p ? p->name : ""; }
const char* mg_preset_group(const char* name) { const Preset* p = preset(name); return p ? p->group : ""; }
const char* mg_preset_about(const char* name) { const Preset* p = preset(name); return p ? p->about : ""; }
int mg_preset_whole(const char* name) { const Preset* p = preset(name); return p && p->whole; }
const char* mg_preset_text(const char* name) { const Preset* p = preset(name); return p ? p->text : ""; }
int mg_form_insert(const char* form, const char* text, const char* into, float x, float y) {
    Form* f = form_get(form);
    if (!f || !text) { g_error = "There is no form with that name"; return 0; }
    Form from;
    std::string err;
    if (!form_parse(from, text, err)) { g_error = "Form: " + err; return 0; }
    int parent = 0, page = 0;
    if (into && *into) {
        const FormItem* box = f->find(into);
        if (!box || !FORM_KINDS[box->kind].box) { g_error = std::string("Nothing can be put into ") + into; return 0; }
        parent = box->id; page = box->kind == F_TABS ? (int)box->num[0] : 0;
    }
    return (int)form_insert(*f, from, parent, page, x, y).size();
}
}
