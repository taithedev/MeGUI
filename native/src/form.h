// Forms: user interfaces that come from a file. form.cpp reads and shows them, designer.cpp edits them, codegen.cpp writes the code around them.
#pragma once
#include "internal.h"
#include <chrono>
#include <functional>
#include <map>

namespace mg {

enum FormKind {
    F_LABEL, F_MARKDOWN, F_ICON, F_BADGE, F_SEPARATOR,
    F_BUTTON, F_TOGGLE, F_CHECKBOX, F_TILE, F_RADIO, F_COMBO, F_MULTI, F_CHIPS, F_RATING,
    F_INPUT, F_TEXTAREA, F_NUMBER, F_SLIDER, F_RANGE, F_KNOB, F_DATE, F_COLOR, F_KEY, F_ICONPICKER,
    F_PROGRESS, F_GAUGE, F_SPINNER, F_STAT, F_LIST, F_TABLE, F_CHART, F_DONUT,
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

enum { ANCHOR_LEFT = 1, ANCHOR_TOP = 2, ANCHOR_RIGHT = 4, ANCHOR_BOTTOM = 8 };

struct FormItem {
    int id = 0, parent = 0, page = 0; // parent 0 = the form itself; page: of a parent with tabs
    int kind = 0;
    std::string name, text, icon, hint, items, tooltip, format;
    float x = 0, y = 0, w = 0, h = 0, lo = 0, hi = 100, step = 1;
    int style = 0, anchor = ANCHOR_LEFT | ANCHOR_TOP;
    bool enabled = true, visible = true;
    // the value, whatever the kind makes of it
    float num[4] = {0, 0, 0, 0};
    std::string str;
    // while it is shown
    bool event = false;
    Rect shown, inner; // in the units it was drawn in; inner: where the coordinates of its children start
};
struct Form {
    std::string name, title = "Form", theme, background, path;
    float w = 480, h = 360;
    bool titlebar = true, resize = true;
    std::vector<FormItem> items; // in drawing order
    int next = 1;
    const void* themed = nullptr; // the start of MeGUI its theme was used in
    std::string file; // what the file said when it was read
    std::chrono::steady_clock::time_point looked;
    FormItem* find(int id) { for (auto& i : items) if (i.id == id) return &i; return nullptr; }
    FormItem* find(const char* n) { if (n) for (auto& i : items) if (i.name == n) return &i; return nullptr; }
    bool inside(int id, int box) { for (int k = 0; id && k < 64; k++) { if (id == box) return true; FormItem* i = find(id); id = i ? i->parent : 0; } return false; }
};
struct FormView { bool design = false; }; // design: nothing reacts, hidden controls are shown faintly

Form* form_get(const char* name);
Form& form_make(const char* name);
bool form_parse(Form& f, const char* text, std::string& err); // f keeps what it had when it fails
std::string form_text(const Form& f);
std::string form_prop(const FormItem& i, const std::string& key);
bool form_prop_set(Form& f, FormItem& i, const std::string& key, const std::string& value);
std::string form_unique(Form& f, const std::string& base, int except = 0);
FormItem& form_add(Form& f, int kind, int parent, float x, float y);
void form_draw(Form& f, const Rect& area, const FormView& view);
std::vector<std::string> form_lines(const std::string& s); // the items of a list
std::string form_num(float v);                             // the same text in every language of the system
bool form_read(const char* path, std::string& out);
bool form_write(const char* path, const std::string& s);
std::string form_code(Form& f, int language, bool embed);
bool form_from_code(Form& f, const std::string& text, std::string& err, std::string& note); // the other way: draws what the code asks for
bool has_file_dialog(); // Windows, while the app has a window
std::string file_dialog(bool save, const char* filter_name, const char* extension); // "" = cancelled, or the system has none

} // namespace mg
