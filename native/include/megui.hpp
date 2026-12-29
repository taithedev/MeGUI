// MeGUI for C++17. A thin, header-only layer over the C API in megui.h.
//
//   #include <megui.hpp>
//   namespace ui = megui;
//
//   int main() {
//       bool enabled = true;
//       float volume = 0.6f;
//       return ui::run("Hello", 520, 360, [&] {
//           ui::window("Hello", [&] {
//               ui::content([&] {
//                   ui::card("Sound", "volume", [&] {
//                       ui::toggle("Enabled", enabled);
//                       ui::slider("Volume", volume, 0, 1);
//                   });
//               });
//           });
//       });
//   }
#pragma once
#include "megui.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <string>
#include <vector>

namespace megui {

enum class Button { Default, Accent, Ghost, Danger, Glass };
enum class Level { Info, Success, Warning, Error };
enum class Sidebar { Full, Stacked, Icons };
enum class Ease { Linear, In, Out, InOut, Back, Elastic, Bounce };
enum class Motion { Fade, Up, Down, Left, Right, Zoom, Pop, Drop, Bounce, Elastic, Shrink, Rise, Glide };

// Accepts {"a", "b"}, std::vector<std::string> and std::vector<const char*>.
class Items {
public:
    Items(std::initializer_list<const char*> l) : p_(l) {}
    Items(const std::vector<const char*>& v) : p_(v) {}
    Items(const std::vector<std::string>& v) { p_.reserve(v.size()); for (auto& s : v) p_.push_back(s.c_str()); }
    const char* const* data() const { return p_.data(); }
    int size() const { return (int)p_.size(); }
private:
    std::vector<const char*> p_;
};

// ---- app -------------------------------------------------------------------

inline constexpr unsigned Borderless = MG_APP_BORDERLESS | MG_APP_TRANSPARENT;

// Opens a window and calls frame() until it is closed. Returns 0, or 1 when it could not open.
template <class F> int run(const char* title, int w, int h, unsigned flags, F&& frame) {
    if (!mg_app_open(title, w, h, flags)) { std::fprintf(stderr, "MeGUI: %s\n", mg_error()); return 1; }
#if defined(__EMSCRIPTEN__) // the browser calls the frames
    using Frame = typename std::decay<F>::type;
    static Frame* keep = new Frame(std::forward<F>(frame));
    mg_app_run([](void* f) { (*(Frame*)f)(); }, keep);
#else
    while (mg_app_begin()) { frame(); mg_app_end(); }
#endif
    mg_app_close();
    return 0;
}
template <class F> int run(const char* title, int w, int h, F&& frame) { return run(title, w, h, Borderless, frame); }
inline void quit() { mg_app_quit(); }

// ---- structure ----------------------------------------------------------------

template <class F> void window(const char* title, float w, float h, unsigned flags, F&& f) { if (mg_window_begin(title, w, h, flags)) f(); mg_window_end(); }
template <class F> void window(const char* title, float w, float h, F&& f) { window(title, w, h, 0u, f); }
template <class F> void window(const char* title, F&& f) { window(title, 0, 0, MG_WINDOW_FILL, f); } // fills the app
inline bool window_controls() { return mg_window_controls() != 0; }
template <class F> void sidebar(Sidebar style, F&& f, float width = 0) { mg_sidebar_begin((int)style, width); f(); mg_sidebar_end(); }
template <class F> void sidebar(F&& f) { sidebar(Sidebar::Full, f); }
inline void sidebar_bottom() { mg_sidebar_bottom(); }
inline void brand(const char* title, const char* subtitle = "", const char* icon = "") { mg_brand(title, subtitle, icon); }
inline void nav_group(const char* label) { mg_nav_group(label); }
inline bool nav(const char* label, const char* icon, int& current, int value) { return mg_nav_item(label, icon, &current, value) != 0; }
inline bool profile(const char* name, const char* detail = "") { return mg_profile(name, detail) != 0; }
template <class F> void header(F&& f) { mg_header_begin(); f(); mg_header_end(); }
inline void header_right() { mg_header_right(); }
inline void title(const char* t, const char* sub = "") { mg_title(t, sub); }
inline bool tabs(const char* id, int& current, const Items& items) { return mg_tabs(id, items.data(), items.size(), &current) != 0; }
inline bool tab_bar(const char* id, int& current, const Items& items, const Items& icons = std::vector<std::string>()) { return mg_tab_bar(id, items.data(), icons.size() >= items.size() ? icons.data() : nullptr, items.size(), &current) != 0; }
inline bool icon_button(const char* id, const char* icon, const char* tip = "") { return mg_icon_button(id, icon, tip) != 0; }
inline void footer(const char* left, const char* right = "") { mg_footer(left, right); }
template <class F> void content(F&& f) { mg_content_begin(); f(); mg_content_end(); }
template <class F> void columns(int n, F&& f) { mg_columns_begin(n); f(); mg_columns_end(); }
inline void next_column() { mg_column_next(); }
template <class F> void row(int n, F&& f) { mg_row_begin(n); f(); mg_row_end(); }
template <class F> void card(const char* title, const char* icon, F&& f) { mg_card_begin(title, icon); f(); mg_card_end(); }
template <class F> void card(const char* title, F&& f) { card(title, "", f); }
// A card with a switch in its header. The controls dim while it is off.
template <class F> bool card(const char* title, const char* icon, bool& on, F&& f) {
    int v = on; mg_card_toggle_begin(title, icon, &v); f(); mg_card_end();
    bool changed = on != (v != 0); on = v != 0; return changed;
}
template <class F> void panel(const char* title, const char* icon, float height, F&& f) { mg_panel_begin(title, icon, height); f(); mg_panel_end(); }
template <class F> void scroll(const char* id, float height, F&& f) { mg_scroll_begin(id, height); f(); mg_scroll_end(); }
template <class A, class B> void split(const char* id, bool vertical, float& ratio, float height, A&& a, B&& b) {
    mg_split_begin(id, vertical, &ratio, height); a(); mg_split_next(); b(); mg_split_end();
}

// ---- docking ------------------------------------------------------------------------

// ---- parts of pages ------------------------------------------------------------------

enum class Person { Nothing, Online, Away, Busy };
enum class Skeleton { Text, Block, Person };
inline void alert(const char* title, const char* text = "", Level level = Level::Info) { mg_alert(title, text, (int)level, nullptr); }
inline bool alert(const char* title, const char* text, Level level, bool& open) { int i = open; bool c = mg_alert(title, text, (int)level, &i) != 0; open = i != 0; return c; } // with a button that closes it
inline bool avatar(const char* name, float size = 0, Person state = Person::Nothing) { return mg_avatar(name, size, (int)state) != 0; }
inline int avatars(const char* id, const Items& names, float size = 0, int most = 0) { return mg_avatars(id, names.data(), names.size(), size, most); }
inline void person(const char* name, const char* detail = "", Person state = Person::Nothing) { mg_person(name, detail, (int)state); }
inline bool steps(const char* id, int& current, const Items& items) { return mg_steps(id, items.data(), items.size(), &current) != 0; }
inline int breadcrumbs(const char* id, const Items& items) { return mg_breadcrumbs(id, items.data(), items.size()); }
inline bool pages(const char* id, int& page, int count) { return mg_pages(id, &page, count) != 0; }
inline void key_caps(const char* keys, const char* label = "") { mg_key_caps(keys, label); }
inline void skeleton(Skeleton kind = Skeleton::Text, float width = 0, float height = 0) { mg_skeleton((int)kind, width, height); }
inline void empty(const char* icon, const char* title, const char* text = "", float height = 0) { mg_empty(icon, title, text, height); }
template <class F> bool fold(const char* label, bool& open, F&& f, const char* icon = "") { int i = open; const bool on = mg_fold_begin(label, icon, &i) != 0; if (on) { f(); mg_fold_end(); } open = i != 0; return on; }
inline bool opacity(const char* label, float& v) { return mg_opacity(label, &v) != 0; }

enum class Dock { Center, Left, Right, Top, Bottom, Below, Float, Outside };
template <class F> void dock(const char* id, float height, F&& f) { mg_dock_begin(id, height); f(); mg_dock_end(); }
template <class F> void dock(const char* id, F&& f) { dock(id, 0, f); }
// A panel people can drag to another place. side and size only matter the first time.
template <class F> void dock_panel(const char* title, const char* icon, Dock side, float size, F&& f) { if (mg_dock_panel_begin(title, icon, nullptr, (int)side, size)) { f(); mg_dock_panel_end(); } }
template <class F> void dock_panel(const char* title, const char* icon, bool& open, Dock side, float size, F&& f) {
    int o = open; bool draw = mg_dock_panel_begin(title, icon, &o, (int)side, size) != 0; open = o != 0;
    if (draw) { f(); mg_dock_panel_end(); }
}
inline void dock_show(const char* id, const char* title) { mg_dock_show(id, title); }
inline void dock_reset(const char* id) { mg_dock_reset(id); }

// ---- controls --------------------------------------------------------------------

inline bool button(const char* label, Button style = Button::Default, const char* icon = "") { return mg_button_ex(label, icon, (int)style) != 0; }
inline bool toggle(const char* label, bool& v) { int i = v; bool c = mg_toggle(label, &i) != 0; v = i != 0; return c; }
inline bool checkbox(const char* label, bool& v) { int i = v; bool c = mg_checkbox(label, &i) != 0; v = i != 0; return c; }
inline bool tile(const char* label, const char* icon, bool& v, const char* detail = "") { int i = v; bool c = mg_tile(label, detail, icon, &i) != 0; v = i != 0; return c; }
inline bool chips(const char* label, unsigned& mask, const Items& items) { return mg_chips(label, items.data(), items.size(), &mask) != 0; }
inline bool segmented(const char* label, int& index, const Items& items) { return mg_segmented(label, items.data(), items.size(), &index) != 0; }
template <size_t N> bool pin(const char* label, char (&buffer)[N], int digits = 0, unsigned flags = 0) { return mg_pin(label, buffer, (int)N, digits, flags) != 0; }
template <size_t N> bool password(const char* label, char (&buffer)[N], const char* hint = "") { return mg_password(label, buffer, (int)N, hint) != 0; }
inline bool clock(const char* label, int& hour, int& minute) { return mg_clock(label, &hour, &minute) != 0; }
inline bool calendar(const char* label, int& year, int& month, int& day) { return mg_calendar(label, &year, &month, &day) != 0; }
inline bool joystick(const char* label, float& x, float& y, float size = 0) { return mg_joystick(label, &x, &y, size) != 0; }
inline bool hold(const char* label, const char* icon = "", float seconds = 1, int style = 0) { return mg_hold(label, icon, seconds, style) != 0; }
inline void bubble(const char* text, bool mine, const char* name = "", const char* time = "") { mg_bubble(text, name, time, mine); }
inline void countdown(const char* label, float seconds) { mg_countdown(label, seconds); }
inline void ticker(const char* id, const char* text, float speed = 50) { mg_ticker(id, text, speed); }
inline void activity(const char* id, const Items& items, int current = -1) { mg_activity(id, items.data(), items.size(), current); }
inline bool price(const char* label, const char* price, const char* per, const Items& items, const char* button, const char* badge = "") { return mg_price(label, price, per, badge, items.data(), items.size(), button) != 0; }
inline void qr(const char* label, const char* text, float size = 0) { mg_qr(label, text, size); }
inline bool faq(const char* label, const Items& questions, const Items& answers, int& open) { return mg_faq(label, questions.data(), answers.data(), questions.size() < answers.size() ? questions.size() : answers.size(), &open) != 0; }
inline void health(const char* label, float value, float most = 100, const char* icon = "heart", int style = MG_HEALTH_AUTO) { mg_health(label, icon, value, most, style); }
inline bool slots(const char* label, const Items& icons, int& selected, int columns = 0, const int* counts = nullptr) { return mg_slots(label, icons.data(), counts, icons.size(), columns, &selected) != 0; }
inline void levels(const char* label, float height = 0, int style = MG_LEVELS_BARS) { mg_levels(label, nullptr, 0, height, style); }
inline bool rating(const char* label, int& stars, int most = 5) { return mg_rating(label, &stars, most) != 0; }
inline bool radio(const char* label, int& current, int value) { return mg_radio(label, &current, value) != 0; }
inline bool slider(const char* label, float& v, float lo, float hi, const char* format = "%.2f") { return mg_slider_float(label, &v, lo, hi, format) != 0; }
inline bool slider(const char* label, int& v, int lo, int hi, const char* format = "%d") { return mg_slider_int(label, &v, lo, hi, format) != 0; }
inline bool range(const char* label, float& a, float& b, float lo, float hi, const char* format = "%.0f") { return mg_range(label, &a, &b, lo, hi, format) != 0; }
inline bool number(const char* label, float& v, float step = 1, float lo = -1e9f, float hi = 1e9f, const char* format = "%.0f") { return mg_number(label, &v, step, lo, hi, format) != 0; }
inline bool vec(const char* label, float* v, int n, float step = .1f, const char* format = "%.2f") { return mg_vector(label, v, n, step, format) != 0; }
template <int N> bool vec(const char* label, float (&v)[N], float step = .1f, const char* format = "%.2f") { static_assert(N <= 4, "1 to 4 numbers"); return mg_vector(label, v, N, step, format) != 0; }
inline bool knob(const char* label, float& v, float lo, float hi, const char* format = "%.2f") { return mg_knob(label, &v, lo, hi, format) != 0; }
inline bool slider_vertical(const char* label, float& v, float lo, float hi, float height = 160, const char* format = "%.2f") { return mg_slider_vertical(label, &v, lo, hi, height, format) != 0; }
inline bool date(const char* label, int& year, int& month, int& day) { return mg_date(label, &year, &month, &day) != 0; }
inline bool combo(const char* label, int& current, const Items& items) { return mg_combo(label, &current, items.data(), items.size()) != 0; }
inline bool multi_combo(const char* label, unsigned& mask, const Items& items) { return mg_multi_combo(label, &mask, items.data(), items.size()) != 0; }
inline bool keybind(const char* label, int& key) { return mg_keybind(label, &key) != 0; }
inline bool color(const char* label, float (&rgba)[4]) { return mg_color(label, rgba) != 0; }
inline bool selectable(const char* label, bool selected, const char* icon = "") { return mg_selectable(label, icon, selected) != 0; }

namespace detail {
template <class F> bool edit(std::string& s, size_t room, F&& f) {
    static std::vector<char> b; // reused, so typing does not allocate
    b.resize(s.size() + room);
    std::memcpy(b.data(), s.c_str(), s.size() + 1);
    bool c = f(b.data(), (int)b.size()) != 0;
    if (c) s = b.data();
    return c;
}
}
inline bool search(const char* id, std::string& s, const char* hint = "Search") { return detail::edit(s, 512, [&](char* b, int n) { return mg_search(id, b, n, hint); }); }
inline bool input(const char* label, std::string& s, const char* hint = "", unsigned flags = 0) { return detail::edit(s, 4096, [&](char* b, int n) { return mg_input_text(label, b, n, hint, flags); }); }
inline bool icon_picker(const char* label, std::string& icon) { return detail::edit(icon, 64, [&](char* b, int n) { return mg_icon_picker(label, b, n); }); }
inline bool input_suggest(const char* label, std::string& s, const Items& items, const char* hint = "") { return detail::edit(s, 4096, [&](char* b, int n) { return mg_input_suggest(label, b, n, hint, items.data(), items.size()); }); }
inline bool text_area(const char* id, std::string& s, float height = 0, unsigned flags = 0) { return detail::edit(s, 65536, [&](char* b, int n) { return mg_text_area(id, b, n, height, flags); }); }

// ---- text and feedback ---------------------------------------------------------------

inline void text(const char* s) { mg_text(s); }
inline void text(const std::string& s) { mg_text(s.c_str()); }
inline void muted(const char* s) { mg_text_muted(s); }
inline void colored(const char* s, mg_color_t c) { mg_text_colored(s, c); }
inline void heading(const char* s) { mg_heading(s); }
inline const char* markdown(const char* s) { return mg_markdown(s); } // the address of the clicked link, or nullptr
inline const char* markdown(const std::string& s) { return mg_markdown(s.c_str()); }
inline void badge(const char* label, const char* value, Level l = Level::Info) { mg_badge(label, value, (int)l); }
inline void separator() { mg_separator(); }
inline void space(float h) { mg_space(h); }
inline void describe(const char* s) { mg_describe(s); }
inline void tooltip(const char* s) { mg_tooltip(s); }
inline void progress(const char* label, float k) { mg_progress(label, k); }
inline void spinner(float size = 22) { mg_spinner(size); }
// Elements a person made in MeGUI Hub, kept on this computer. Form::insert puts the text of one into a form.
inline std::vector<std::string> elements() { std::vector<std::string> o; for (int i = 0; i < mg_element_count(); i++) o.push_back(mg_element_name(i)); return o; }
inline std::string element(const char* name) { return mg_element_text(name); }
inline bool save_element(const char* name, const char* text) { return mg_element_save(name, text) != 0; }
inline void remove_element(const char* name) { mg_element_remove(name); }
inline void notify(Level l, const char* title, const char* s = "", float seconds = 4) { mg_notify((int)l, title, s, seconds); }
inline void loading(const char* title, const char* status, float k = -1) { mg_loading(title, status, k); }

// ---- data -------------------------------------------------------------------------------

template <class F> void tree(const char* label, const char* icon, int& selected, int value, F&& f) { if (mg_tree_begin(label, icon, &selected, value)) { f(); mg_tree_end(); } }
inline bool leaf(const char* label, const char* icon, int& selected, int value) { return mg_tree_leaf(label, icon, &selected, value) != 0; }
struct Sort { int column = -1; bool descending = false; };
// The callback gets the sort the user picked: sort your data, then emit rows.
template <class F> void table(const char* id, const Items& headers, float height, F&& f) {
    mg_table_begin(id, headers.data(), headers.size(), height);
    Sort s; int d = 0; mg_table_sort(&s.column, &d); s.descending = d != 0;
    f(s); mg_table_end();
}
inline bool table_row(bool selected = false) { return mg_table_row(selected) != 0; }
inline void cell(const char* s) { mg_table_cell(s); }
inline void cell(const std::string& s) { mg_table_cell(s.c_str()); }
inline void cell_badge(const char* s, Level l) { mg_table_cell_badge(s, (int)l); }
template <class F> void cell_control(F&& f) { if (mg_table_cell_begin()) { f(); mg_table_cell_end(); } } // any control inside a cell
inline void table_row_height(float h) { mg_table_row_height(h); }
// Ctrl+click, Shift+click and Ctrl+A. selected holds one byte for each item.
inline bool multi_select(const char* id, bool clicked, int index, std::vector<unsigned char>& selected) { return mg_multi_select(id, clicked, index, selected.data(), (int)selected.size()) != 0; }
template <class F> void log(const char* id, float height, F&& f) { mg_log_begin(id, height); f(); mg_log_end(); }
inline void log_line(Level l, const char* time, const char* s) { mg_log_line((int)l, time, s); }
inline void stat(const char* label, const char* value, const char* change = "", Level l = Level::Success, const std::vector<float>& history = {}) { mg_stat(label, value, change, (int)l, history.data(), (int)history.size()); }
inline void plot_line(const char* id, const std::vector<float>& v, float lo = 0, float hi = 0, float height = 130) { mg_plot_line(id, v.data(), (int)v.size(), lo, hi, height); }
inline void plot_bars(const char* id, const std::vector<float>& v, float lo = 0, float hi = 0, float height = 130) { mg_plot_bars(id, v.data(), (int)v.size(), lo, hi, height); }
inline void gauge(const char* label, const char* value, float k) { mg_gauge(label, value, k); }

enum class Series { Line, Area, Bars, Scatter };
inline constexpr unsigned ChartFixed = MG_CHART_FIXED, ChartNoLegend = MG_CHART_NO_LEGEND;
template <class F> void chart(const char* id, float height, unsigned flags, F&& f) { mg_chart_begin(id, height, flags); f(); mg_chart_end(); }
template <class F> void chart(const char* id, float height, F&& f) { chart(id, height, 0u, f); }
inline void axis_x(const char* label, float lo = 0, float hi = 0, const char* format = "") { mg_chart_axis(0, label, lo, hi, format); }
inline void axis_y(const char* label, float lo = 0, float hi = 0, const char* format = "") { mg_chart_axis(1, label, lo, hi, format); }
inline void series(Series kind, const char* name, const std::vector<float>& y) { mg_chart_series((int)kind, name, nullptr, y.data(), (int)y.size()); }
inline void series(Series kind, const char* name, const std::vector<float>& x, const std::vector<float>& y) { mg_chart_series((int)kind, name, x.data(), y.data(), (int)(std::min)(x.size(), y.size())); }
inline void series_color(mg_color_t c) { mg_chart_color(c); } // for the next series
inline void donut(const char* id, const Items& names, const std::vector<float>& v, float height = 170) { mg_donut(id, names.data(), v.data(), (std::min)(names.size(), (int)v.size()), height); }
inline void rings(const char* id, const Items& names, const std::vector<float>& v, float height = 130) { mg_rings(id, names.data(), v.data(), (std::min)(names.size(), (int)v.size()), height); }
inline void heatmap(const char* id, const std::vector<float>& v, int rows, int columns, float height = 0, float lo = 0, float hi = 0) { if ((int)v.size() >= rows * columns) mg_heatmap(id, v.data(), rows, columns, lo, hi, height); }

// ---- canvas, nodes, curves, timeline --------------------------------------------------------

struct View { float x = 0, y = 0, zoom = 1; };
template <class F> void canvas(const char* id, float height, View& v, F&& f) { mg_canvas_begin(id, height, &v.x, &v.y, &v.zoom); f(); mg_canvas_end(); }
template <class F> void canvas_item(float x, float y, float width, F&& f) { mg_canvas_item(x, y, width); f(); }
// Node editor: call node() for each node, then link() for each link, inside nodes().
// connected(from, to) runs when the user joins two pins.
template <class F, class C> void nodes(const char* id, float height, F&& f, C&& connected) { mg_nodes_begin(id, height); f(); int a = 0, b = 0; if (mg_nodes_end(&a, &b)) connected(a, b); }
template <class F> bool node(int id, const char* title, const char* icon, float& x, float& y, float width, F&& f) { mg_node_begin(id, title, icon, &x, &y, width); f(); return mg_node_end() != 0; } // true: the user deleted it
inline void pin_in(int pin, const char* label, mg_color_t c = 0) { mg_node_input(pin, label, c); }
inline void pin_out(int pin, const char* label, mg_color_t c = 0) { mg_node_output(pin, label, c); }
inline bool link(int id, int from, int to) { return mg_node_link(id, from, to) != 0; } // true: the user removed it
inline bool node_selected(int id) { return mg_node_selected(id) != 0; }
inline void nodes_fit() { mg_nodes_fit(); }
// points holds x, y pairs from 0 to 1.
inline bool curve(const char* label, std::vector<float>& points, float height = 150) {
    int n = (int)points.size() / 2, room = (std::max)(32, n + 1); // room for points that are added or restored
    points.resize((size_t)room * 2);
    bool c = mg_curve(label, points.data(), &n, room, height) != 0;
    points.resize((size_t)n * 2);
    return c;
}
inline float curve_at(const std::vector<float>& points, float x) { return mg_curve_at(points.data(), (int)points.size() / 2, x); }
template <class F> bool timeline(const char* id, float& time, float length, float height, F&& f) { bool c = mg_timeline_begin(id, &time, length, height) != 0; f(); mg_timeline_end(); return c; }
inline void track(const char* label, const char* icon = "") { mg_timeline_track(label, icon); }
inline bool clip(const char* label, float& start, float& end, mg_color_t c = 0) { return mg_timeline_clip(label, &start, &end, c) != 0; }
inline bool key(const char* id, float& time) { return mg_timeline_key(id, &time) != 0; }

// ---- popups --------------------------------------------------------------------------------

template <class F> void settings(F&& f) { if (mg_settings_begin()) { f(); mg_settings_end(); } } // gear on the previous control
template <class F> void popup(const char* id, float width, F&& f) { if (mg_popup_begin(id, width)) { f(); mg_popup_end(); } }
inline void open_popup(const char* id) { mg_popup_open(id); }
inline void close_popup() { mg_popup_close(); }
template <class F> void modal(const char* id, const char* title, float width, F&& f) { if (mg_modal_begin(id, title, width)) { f(); mg_modal_end(); } }
inline void open_modal(const char* id) { mg_modal_open(id); }
template <class F> void context_menu(const char* id, F&& f) { if (mg_item_right_clicked()) mg_popup_open(id); popup(id, 190, f); } // for the previous item

template <class F> void menu(const char* label, F&& f) { if (mg_menu_begin(label)) { f(); mg_menu_end(); } }
inline bool menu_item(const char* label, const char* icon = "", const char* shortcut = "") { return mg_menu_item(label, icon, shortcut) != 0; }
inline bool menu_check(const char* label, bool& v, const char* shortcut = "") { int i = v; bool c = mg_menu_check(label, &i, shortcut) != 0; v = i != 0; return c; }
template <class F> void submenu(const char* label, const char* icon, F&& f) { if (mg_submenu_begin(label, icon)) { f(); mg_submenu_end(); } }
template <class F> void submenu(const char* label, F&& f) { submenu(label, "", f); }
// Everything your app can do, searchable. Ctrl+K opens it. Call it every frame, outside windows.
template <class F> void palette(const char* hint, F&& f) { if (mg_palette_begin(hint)) { f(); mg_palette_end(); } }
inline bool command(const char* label, const char* icon = "", const char* shortcut = "") { return mg_palette_item(label, icon, shortcut) != 0; }
inline void open_palette() { mg_palette_open(); }
inline bool drag_source(const char* type, int payload, const char* label) { return mg_drag_source(type, payload, label) != 0; }
inline bool drop_target(const char* type, int& payload) { return mg_drop_target(type, &payload) != 0; }
// Only the visible items are drawn, so a million rows cost the same as twenty. f(index)
template <class F> void list(const char* id, float height, int count, float item_height, F&& f) {
    int a, b; mg_list_begin(id, height, count, item_height, &a, &b);
    for (int i = a; i < b; i++) f(i);
    mg_list_end();
}

// ---- animation and effects -----------------------------------------------------------------------

// Follows the target smoothly. Call it every frame with the same id.
inline float animate(const char* id, float target, float seconds = .25f, Ease e = Ease::Out) { return mg_animate(id, target, seconds, (int)e); }
inline mg_color_t animate_color(const char* id, mg_color_t target, float seconds = .25f, Ease e = Ease::Out) { return mg_animate_color(id, target, seconds, (int)e); }
inline float spring(const char* id, float target, float stiffness = 200, float damping = 18) { return mg_spring(id, target, stiffness, damping); }
inline float ease(Ease e, float t) { return mg_ease((int)e, t); }
inline float loop(float seconds) { return mg_loop(seconds); }
inline float pulse(float seconds) { return mg_pulse(seconds); }
struct Key { float time, value; };
inline float keyframes(std::initializer_list<Key> keys, float time, Ease e = Ease::InOut) { return mg_keyframes(&keys.begin()->time, (int)keys.size(), time, (int)e); }
// Everything drawn by f() enters like this when it first appears, or when it appears again.
// A sheet of liquid glass. With a height, its controls stand in one line, like a toolbar.
template <class F> void glass(const char* id, float height, F&& f) { mg_glass_begin(id, height); f(); mg_glass_end(); }
template <class F> void glass(const char* id, F&& f) { glass(id, 0, f); }
template <class F> void motion(const char* id, Motion m, float seconds, float delay, F&& f) { mg_motion_begin(id, (int)m, seconds, delay); f(); mg_motion_end(); }
template <class F> void motion(const char* id, Motion m, F&& f) { motion(id, m, .35f, 0, f); }
inline void replay(const char* id) { mg_motion_replay(id); }
inline void page_motion(Motion m, float seconds = .4f, float stagger = .05f) { mg_page_motion((int)m, seconds, stagger); }
template <class F> void group(float x, float y, float scale, float opacity, F&& f) { mg_group_begin(x, y, scale, opacity); f(); mg_group_end(); }
inline void bloom(float strength, float radius = .6f) { mg_bloom(strength, radius); }
inline void effect(const char* name, float strength = 1) { mg_item_effect(name, strength); } // on the previous item or card
inline void burst(const char* kind, float x, float y) { mg_burst(kind, x, y); }
inline void burst(const char* kind) { float x, y; mg_mouse(&x, &y); mg_burst(kind, x, y); }
inline void text_effect(const char* s, const char* effect, float size = 0) { mg_text_effect(s, effect, size); }
inline bool register_effect(const char* name, const char* shader) { return mg_effect_register(name, shader) != 0; }

// ---- look and utilities ------------------------------------------------------------------------

inline bool theme(const char* name) { return mg_theme(name) != 0; }
inline bool save_theme(const char* path) { return mg_theme_save(path) != 0; }
inline bool load_theme(const char* path) { return mg_theme_load(path) != 0; }
// Controls with which the people who use your program change its look. parts: MG_LOOK_THEME | MG_LOOK_ACCENT ..., 0 = all
inline bool look(unsigned parts = 0) { return mg_look(parts) != 0; }
inline bool look_button(unsigned parts = 0) { return mg_look_button(parts) != 0; }
// Once at the start: restores what they chose and saves each change. look_file(user_file("My app", "look.txt"))
inline bool look_file(const std::string& path) { return mg_look_file(path.c_str()) != 0; }
inline void look_themes(std::initializer_list<const char*> names) { mg_look_themes(names.begin(), (int)names.size()); }
inline std::string look_text() { return mg_look_text(); }
inline bool look_apply(const std::string& text) { return mg_look_apply(text.c_str()) != 0; }
inline void look_reset() { mg_look_reset(); }
inline std::string user_file(const char* app, const char* name) { return mg_user_file(app, name); }
// One change of the look, for styled() and theme(): {MG_COL_ACCENT, 0xFF8800FFu} or {MG_METRIC_BUTTON_RADIUS, 12.f}.
struct Style {
    int slot; bool metric; mg_color_t color; float value;
    Style(mg_theme_color_slot s, mg_color_t c) : slot(s), metric(false), color(c), value(0) {}
    Style(mg_theme_metric_slot s, float v) : slot(s), metric(true), color(0), value(v) {}
};
// Changes the theme until the next change.
inline void theme(std::initializer_list<Style> s) { for (auto& x : s) if (x.metric) mg_theme_metric(x.slot, x.value); else mg_theme_color(x.slot, x.color); }
// Changes the look of only what f() draws.
template <class F> void styled(std::initializer_list<Style> s, F&& f) {
    for (auto& x : s) if (x.metric) mg_style_metric(x.slot, x.value); else mg_style_color(x.slot, x.color);
    f();
    mg_style_pop((int)s.size());
}
// The radii of the next window, card, button or shape: top left, top right, bottom right, bottom left.
inline void corners(float tl, float tr, float br, float bl) { mg_corners(tl, tr, br, bl); }
inline void accent(mg_color_t c) { mg_accent(c, c); }
inline void accent(mg_color_t c, mg_color_t gradient_end) { mg_accent(c, gradient_end); }
inline void background(const char* effect) { mg_background(effect); }
inline void window_effect(const char* effect, float opacity = 1) { mg_window_effect(effect, opacity); }
inline void window_opacity(float opacity) { mg_window_opacity(opacity); } // of the next window, with all that is in it
inline std::vector<std::string> background_names() { std::vector<std::string> v; for (int i = 0; i < mg_background_count(); i++) v.push_back(mg_background_name(i)); return v; }
inline bool background_picker(const char* label, std::string& name) { // a gallery with moving pictures
    char b[128]; std::snprintf(b, sizeof b, "%s", name.c_str());
    if (!mg_background_picker(label, b, sizeof b)) return false;
    name = b; return true;
}
template <class F> void disabled(bool off, F&& f) { mg_disabled_begin(off); f(); mg_disabled_end(); }
template <class F> void scope(const char* id, F&& f) { mg_push_id(id); f(); mg_pop_id(); }
inline void filter(const std::string& s) { mg_filter(s.c_str()); }
inline bool save_state(const char* path) { return mg_state_save(path) != 0; }
inline bool load_state(const char* path) { return mg_state_load(path) != 0; }

// ---- sound -------------------------------------------------------------------------------------

inline void ui_sounds(float volume) { mg_ui_sounds(volume); } // clicks, switches, menus ...; 0 = off
inline void ui_sound(mg_sound_event e, const char* sound) { mg_ui_sound(e, sound); }
inline int play(const char* sound, float volume = 1, float pitch = 1, float pan = 0) { return mg_sound_play(sound, volume, pitch, pan); }
inline int play_loop(const char* sound, float volume = 1, float pitch = 1, float pan = 0) { return mg_sound_loop(sound, volume, pitch, pan); }
inline void stop(int number, float fade = 0) { mg_sound_stop(number, fade); }
inline bool load_sound(const char* name, const char* path) { return mg_sound_load(name, path) != 0; }
inline void visualizer(const char* id, int bands = 32, float height = 64) { mg_visualizer(id, bands, height); }
inline bool stepper(const char* label, float& v, float lo, float hi, float step = 1, const char* format = "%.0f") { return mg_stepper(label, &v, lo, hi, step, format) != 0; }
inline bool like(const char* label, bool& on, int count = -1, const char* icon = "heart") { int v = on; const int ch = mg_like(label, icon, &v, count); on = v != 0; return ch != 0; }
inline bool swatches(const char* label, const std::vector<unsigned>& colors, int& index) { return mg_swatches(label, colors.data(), (int)colors.size(), &index) != 0; }
inline bool compass(const char* label, float& degrees, float size = 0) { return mg_compass(label, &degrees, size) != 0; }
inline void battery(const char* label, float percent, bool charging = false) { mg_battery(label, percent, charging); }
inline int player(const char* id, const char* title, const char* artist, float& position, float length, bool& playing) { int p = playing; const int did = mg_player(id, title, artist, &position, length, &p); playing = p != 0; return did; }
inline void quote(const char* text, const char* who = nullptr) { mg_quote(text, who); }
inline bool code_box(const char* label, const char* code) { return mg_code_box(label, code) != 0; }
inline bool carousel(const char* label, const Items& items, int& index, float height = 0) { return mg_carousel(label, items.data(), items.size(), &index, height) != 0; }
inline bool wheel(const char* label, const Items& items, int& index, float height = 0) { return mg_wheel(label, items.data(), items.size(), &index, height) != 0; }
inline void trend(const char* label, const char* value, const char* change, const std::vector<float>& history) { mg_trend(label, value, change, history.data(), (int)history.size()); }
inline bool model(const char* label, int shape, float& turn, int style = MG_MODEL_WIRE, float height = 0) { return mg_model(label, shape, style, &turn, height) != 0; }
inline bool microphone_button(const char* label, bool& on, int style = MG_MIC_ROW) { int v = on; const int ch = mg_microphone_button(label, &v, style); on = v != 0; return ch != 0; }
inline bool voice(const char* label, float level = -1, const char* detail = nullptr, int style = MG_VOICE_RING, float height = 0) { return mg_voice(label, detail, level, style, height) != 0; }
template <class F> void masked(int shape, float round, F&& body, int fade_sides = 0, float fade_percent = 0) { mg_mask_begin(shape, round, fade_sides, fade_percent); body(); mg_mask_end(); }

inline bool undo() { return mg_undo() != 0; }
inline bool redo() { return mg_redo() != 0; }
inline void undo_keys() { mg_undo_keys(); } // Ctrl+Z and Ctrl+Y for every control
inline void inspector(bool& open) { int o = open; mg_inspector(&o); open = o != 0; }
inline bool theme_editor() { return mg_theme_editor() != 0; }

// ---- forms -------------------------------------------------------------------------------

// A user interface from a file. Draw it in MeGUI Hub, then ask for its controls by name:
//   ui::Form form("login.megui");
//   return form.run([&] { if (form.event("ok")) sign_in(form.text("user")); });
class Form {
public:
    explicit Form(const std::string& name) : name_(name) { if (name.size() > 6 && name.compare(name.size() - 6, 6, ".megui") == 0) load(name); }
    bool load(const std::string& path) { return ok_ = mg_form_load(id(), path.c_str()) != 0; } // false when the file is wrong, see mg_error
    bool parse(const char* text) { return ok_ = mg_form_parse(id(), text) != 0; }
    bool live() { return mg_form_live(id()) != 0; } // every frame: takes over changes of the file at once
    bool save(const std::string& path) const { return mg_form_save(id(), path.c_str()) != 0; }
    explicit operator bool() const { return ok_; }

    // Opens the app window for the form and calls frame() until it is closed.
    bool from_code(const std::string& code) { return ok_ = mg_form_from_code(id(), code.c_str()) != 0; } // the form in a program, in any language
    template <class F> int run(F&& frame) {
        if (!ok_ || !mg_form_open(id())) { std::fprintf(stderr, "MeGUI: %s\n", mg_error()); return 1; }
#if defined(__EMSCRIPTEN__)
        using Frame = typename std::decay<F>::type;
        struct Run { Form* form; Frame frame; };
        mg_app_run([](void* r) { auto& a = *(Run*)r; a.form->live(); a.form->window(); a.frame(); }, new Run{this, std::forward<F>(frame)});
#else
        while (mg_app_begin()) { live(); window(); frame(); mg_app_end(); }
#endif
        mg_app_close();
        return 0;
    }
    int window(unsigned flags = MG_WINDOW_FILL) { return mg_form_window(id(), flags); }
    int show() { return mg_form_show(id()); } // inside the current window

    // A project with several pages. A control of a page is "page/control"
    bool go(const char* page) { return mg_project_go(id(), page) != 0; }
    bool back() { return mg_project_back(id()) != 0; }
    std::string page() const { return mg_project_now(id()); }

    // Animations made in MeGUI Hub
    bool play(const char* animation) { return mg_form_play(id(), animation) != 0; }
    bool play_back(const char* animation) { return mg_form_play_back(id(), animation) != 0; }
    bool stop(const char* animation = "") { return mg_form_stop(id(), animation) != 0; }
    bool seek(const char* animation, float seconds) { return mg_form_seek(id(), animation, seconds) != 0; }
    bool playing(const char* animation = "") const { return mg_form_playing(id(), animation) != 0; }

    bool event(const char* control) const { return mg_form_event(id(), control) != 0; } // clicked, or changed by the user, in this frame
    bool on(const char* control) const { return mg_form_number(id(), control, 0) != 0; }
    float number(const char* control, int part = 0) const { return mg_form_number(id(), control, part); }
    std::string text(const char* control) const { return mg_form_text(id(), control); }
    bool set(const char* control, bool v) { return mg_form_set_number(id(), control, 0, v ? 1.f : 0.f) != 0; }
    bool set(const char* control, int v) { return mg_form_set_number(id(), control, 0, (float)v) != 0; }
    bool set(const char* control, double v, int part = 0) { return mg_form_set_number(id(), control, part, (float)v) != 0; }
    bool set(const char* control, const char* v) { return mg_form_set_text(id(), control, v) != 0; }
    bool set(const char* control, const std::string& v) { return set(control, v.c_str()); }
    std::string get(const char* control, const char* property) const { return mg_form_get(id(), control, property); } // "text", "enabled", "items" ...
    bool set(const char* control, const char* property, const std::string& v) { return mg_form_set(id(), control, property, v.c_str()) != 0; }
    bool rect(const char* control, float (&xywh)[4]) const { return mg_form_rect(id(), control, xywh) != 0; } // where it was drawn; false = not visible
    void enable(const char* control, bool on = true) { set(control, "enabled", on ? "true" : "false"); }
    void visible(const char* control, bool on = true) { set(control, "visible", on ? "true" : "false"); }
    std::string get(const char* property) const { return mg_form_get(id(), "", property); } // of the form itself: "opacity", "background", "title" ...
    bool look(const char* property, const std::string& v) { return mg_form_set(id(), "", property, v.c_str()) != 0; }
    bool opacity(float v) { return look("opacity", std::to_string((int)(v * 100 + .5f))); } // 0 to 1

    // Several people in one form, see mg_collab_host. host returns the invitation for the others, "" when it failed.
    std::string host(const std::string& your_name, bool this_computer_only = false, int port = 0) { return mg_collab_host(id(), your_name.c_str(), port, this_computer_only ? MG_COLLAB_THIS_COMPUTER : 0) ? mg_collab_invitation(id()) : ""; }
    bool join(const std::string& invitation, const std::string& your_name) { return mg_collab_join(id(), invitation.c_str(), your_name.c_str()) != 0; }
    void leave() { mg_collab_leave(id()); }
    int members() const { return mg_collab_count(id()); }

    const char* id() const { return name_.c_str(); }
private:
    std::string name_;
    bool ok_ = false;
};

} // namespace megui
