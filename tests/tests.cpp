// Headless tests: drive the real library with simulated input, no window or GPU needed.
#include "../src/internal.h"
#include <functional>
using namespace mg;

static int failed = 0, checks = 0;
#define CHECK(x) do { checks++; if (!(x)) { failed++; printf("  FAILED %s:%d  %s\n", __FILE__, __LINE__, #x); } } while (0)

using Ui = std::function<void()>;
static void frame(const Ui& ui, float dt = 1.f / 60) { mg_frame_begin(900, 700, 1, dt); ui(); mg_frame_end(); }
static void settle(const Ui& ui, int n = 30) { for (int i = 0; i < n; i++) frame(ui); }
static void press(const Ui& ui, float x, float y, int b = 0) {
    mg_input_mouse(x, y); frame(ui);
    mg_input_button(b, 1); frame(ui);
    mg_input_button(b, 0); frame(ui);
}
static void key(const Ui& ui, int k, int mods = 0) { mg_input_key(k, 1, mods); frame(ui); mg_input_key(k, 0, 0); }
static void type(const Ui& ui, const char* s) { while (*s) mg_input_char((unsigned)utf8(s, nullptr)); frame(ui); }
static Ui page(Ui body) {
    return [body] { mg_window_begin("Test", 600, 500, 0); mg_content_begin(); body(); mg_content_end(); mg_window_end(); };
}
static void test(const char* name, const std::function<void()>& f) {
    printf("%s\n", name);
    if (!mg_embed_init(nullptr)) { printf("  FAILED to start: %s\n", mg_error()); failed++; return; }
    f();
    CHECK(g->clips.size() == 1);
    CHECK(g->layers.empty());
    mg_embed_shutdown();
}

int main() {
    test("toggle and checkbox", [] {
        int a = 0, b = 1, changes = 0; Rect ra, rb;
        Ui ui = page([&] { changes += mg_toggle("A", &a); ra = g->last.r; changes += mg_checkbox("B", &b); rb = g->last.r; });
        settle(ui);
        CHECK(changes == 0);
        press(ui, ra.cx(), ra.cy()); CHECK(a == 1 && b == 1);
        press(ui, rb.cx(), rb.cy()); CHECK(a == 1 && b == 0);
        CHECK(changes == 2);
        mg_input_mouse(ra.cx(), ra.cy()); frame(ui); mg_input_button(0, 1); frame(ui); // press, slide off, release
        mg_input_mouse(ra.cx(), ra.b() + 200); frame(ui); mg_input_button(0, 0); frame(ui);
        CHECK(a == 1);
        mg_input_mouse(ra.cx(), ra.cy()); mg_input_button(0, 1); mg_input_button(0, 0); frame(ui); // a click within one frame still counts
        CHECK(a == 0);
    });
    test("same label twice", [] {
        int a = 0, b = 0; Rect rb;
        Ui ui = page([&] { mg_toggle("Same", &a); mg_toggle("Same", &b); rb = g->last.r; });
        settle(ui);
        press(ui, rb.cx(), rb.cy());
        CHECK(a == 0 && b == 1);
    });
    test("disabled controls ignore input", [] {
        int a = 0, on = 0; Rect r;
        Ui ui = page([&] { mg_card_toggle_begin("Card", "", &on); mg_toggle("A", &a); r = g->last.r; mg_card_end(); });
        settle(ui);
        press(ui, r.cx(), r.cy()); CHECK(a == 0);
        on = 1; settle(ui, 3);
        press(ui, r.cx(), r.cy()); CHECK(a == 1);
    });
    test("slider drag, limits, keyboard and typed values", [] {
        float v = 50; int n = 3; Rect r, rn;
        Ui ui = page([&] { mg_slider_float("V", &v, 0, 100, "%.0f"); r = g->last.r; mg_slider_int("N", &n, 0, 10, "%d"); rn = g->last.r; });
        settle(ui);
        mg_input_mouse(r.x + r.w * .25f, r.y + 29); frame(ui); mg_input_button(0, 1); frame(ui);
        CHECK(fabsf(v - 25) < 1);
        mg_input_mouse(r.r() + 500, r.y + 29); frame(ui); CHECK(v == 100);
        mg_input_mouse(r.x - 500, r.y + 29); frame(ui); CHECK(v == 0);
        mg_input_button(0, 0); frame(ui);
        press(ui, rn.x + rn.w * .71f, rn.y + 29); CHECK(n == 7);
        key(ui, 258); key(ui, 262); CHECK(fabsf(v - 1) < .01f || n == 8);
        press(ui, r.r() - 3, r.y + 10); press(ui, r.r() - 3, r.y + 10); // double-click the number
        settle(ui, 3);
        type(ui, "42"); key(ui, 257); settle(ui, 2);
        CHECK(v == 42);
        float bad = 500; // out-of-range values are shown, not silently rewritten
        Ui u2 = page([&] { mg_slider_float("Bad", &bad, 0, 1, "%s%n"); });
        settle(u2); CHECK(bad == 500);
    });
    test("range keeps its ends in order", [] {
        float a = 20, b = 80; Rect r;
        Ui ui = page([&] { mg_range("R", &a, &b, 0, 100, "%.0f"); r = g->last.r; });
        settle(ui);
        mg_input_mouse(r.x + r.w * .2f, r.y + 29); frame(ui); mg_input_button(0, 1); frame(ui);
        mg_input_mouse(r.x + r.w * .95f, r.y + 29); frame(ui); mg_input_button(0, 0); frame(ui);
        CHECK(a <= b && fabsf(a - 80) < 1 && b == 80);
    });
    test("number stepper", [] {
        float v = 5; Rect r;
        Ui ui = page([&] { mg_number("N", &v, 1, 0, 6, "%.0f"); r = g->last.r; });
        settle(ui);
        press(ui, r.r() - 10, r.cy()); CHECK(v == 6);
        press(ui, r.r() - 10, r.cy()); CHECK(v == 6);
        press(ui, r.r() - 106, r.cy()); CHECK(v == 5);
        press(ui, r.r() - 58, r.cy()); settle(ui, 2); type(ui, "2"); key(ui, 257); settle(ui, 2); CHECK(v == 2);
    });
    test("combo opens, picks, and swallows the closing click", [] {
        const char* items[] = {"One", "Two", "Three"};
        int cur = 0, under = 0; unsigned mask = 1; Rect r, rm, rt;
        Ui ui = page([&] { mg_combo("C", &cur, items, 3); r = g->last.r; mg_multi_combo("M", &mask, items, 3); rm = g->last.r; mg_space(150); mg_toggle("Under", &under); rt = g->last.r; });
        settle(ui);
        press(ui, r.cx(), r.cy()); settle(ui); CHECK(g->popups.size() == 1);
        Rect p = g->popups[0]->r;
        press(ui, p.cx(), p.y + 6 + 31 + 14); settle(ui, 3); CHECK(cur == 1 && g->popups.empty());
        press(ui, r.cx(), r.cy()); settle(ui);
        press(ui, rt.cx(), rt.cy()); settle(ui, 3); CHECK(g->popups.empty() && under == 0);
        press(ui, rm.cx(), rm.cy()); settle(ui); p = g->popups[0]->r;
        press(ui, p.cx(), p.y + 6 + 62 + 14); press(ui, p.cx(), p.y + 6 + 14); CHECK(mask == 4 && g->popups.size() == 1);
        key(ui, 256); settle(ui, 2); CHECK(g->popups.empty());
    });
    test("text input", [] {
        char b[16] = "", pw[32] = ""; Rect r, rp;
        std::string clip;
        Ui ui = page([&] { mg_input_text("Name", b, sizeof b, "hint", 0); r = g->last.r; mg_input_text("Pass", pw, sizeof pw, "", MG_TEXT_PASSWORD); rp = g->last.r; });
        settle(ui);
        press(ui, r.cx(), r.cy());
        type(ui, "hello w\xC3\xB6rld"); CHECK(!strcmp(b, "hello w\xC3\xB6rld"));
        key(ui, 259); key(ui, 259); key(ui, 259); CHECK(!strcmp(b, "hello w\xC3\xB6"));
        key(ui, 259); CHECK(!strcmp(b, "hello w")); // a two-byte character goes in one step
        key(ui, 'Z', 2); CHECK(!strcmp(b, "hello w\xC3\xB6rld"));
        key(ui, 'A', 2); key(ui, 'X', 2); CHECK(!*b && *mg::clipboard_get());
        type(ui, "aaaaaaaaaaaaaaaaaaaaaaaaaa"); CHECK(strlen(b) == 15);
        key(ui, 'A', 2); type(ui, "12345678901234\xC3\xB6"); CHECK(strlen(b) == 14); // never half a character
        key(ui, 268); type(ui, "x"); CHECK(b[0] == 'x');
        press(ui, rp.cx(), rp.cy()); type(ui, "secret"); CHECK(!strcmp(pw, "secret"));
        mg::clipboard_set("before"); key(ui, 'A', 2); key(ui, 'C', 2); CHECK(!strcmp(mg::clipboard_get(), "before")); // passwords can't be copied
        key(ui, 257); CHECK(!mg_wants_keyboard());
    });
    test("text area", [] {
        static char b[4096] = "one\ntwo"; Rect r;
        Ui ui = page([&] { mg_text_area("code", b, sizeof b, 200, MG_TEXT_CODE | MG_TEXT_LINE_NUMBERS); r = g->last.r; });
        settle(ui);
        press(ui, r.r() - 40, r.y + 14);
        key(ui, 257); type(ui, "new"); CHECK(!strcmp(b, "one\nnew\ntwo"));
        key(ui, 258); CHECK(!strcmp(b, "one\nnew    \ntwo"));
        key(ui, 265); key(ui, 268); type(ui, "#"); CHECK(b[0] == '#');
        key(ui, 257, 0); key(ui, 'Z', 2); key(ui, 'Z', 2); CHECK(strlen(b) > 0);
        for (int i = 0; i < 60; i++) key(ui, 264);
        type(ui, "\xE2\x82\xAC"); CHECK(strstr(b, "\xE2\x82\xAC") != nullptr);
    });
    test("keybind", [] {
        int k = 0; Rect r;
        Ui ui = page([&] { mg_keybind("K", &k); r = g->last.r; });
        settle(ui);
        press(ui, r.r() - 10, r.cy()); CHECK(mg_wants_keyboard());
        key(ui, 'F'); CHECK(k == 'F' && !strcmp(mg_key_name(k), "F"));
        press(ui, r.r() - 10, r.cy()); press(ui, r.r() - 10, r.cy(), 3); CHECK(k == -4);
        press(ui, r.r() - 10, r.cy()); key(ui, 256); CHECK(k == 0);
    });
    test("color picker keeps hue on grey", [] {
        float c[4] = {1, 0, 0, 1}; Rect r;
        Ui ui = page([&] { mg_color("C", c); r = g->last.r; });
        settle(ui);
        press(ui, r.r() - 10, r.cy()); settle(ui); CHECK(g->popups.size() == 1);
        Rect p = g->popups[0]->r;
        press(ui, p.x + 7, p.y + 80); CHECK(fabsf(c[0] - c[1]) < .02f && c[0] > .3f && c[0] < .7f);
        press(ui, p.r() - 8, p.y + 8); CHECK(c[0] > .95f && c[1] < .05f && c[2] < .05f);
    });
    test("keyboard navigation", [] {
        int a = 0, b = 0;
        Ui ui = page([&] { mg_toggle("A", &a); mg_toggle("B", &b); });
        settle(ui);
        key(ui, 258); key(ui, 32); CHECK(a == 1 && b == 0);
        key(ui, 258); key(ui, 257); CHECK(a == 1 && b == 1);
        key(ui, 258, 1); key(ui, 32); CHECK(a == 0);
    });
    test("scrolling clips and reaches the end", [] {
        int v[60] = {}; Rect last;
        Ui ui = page([&] { for (int i = 0; i < 60; i++) { char n[8]; snprintf(n, 8, "%d", i); mg_toggle(n, &v[i]); last = g->last.r; } });
        settle(ui);
        CHECK(last.y > 600);
        press(ui, last.cx(), last.cy()); CHECK(v[59] == 0);
        mg_input_mouse(400, 350);
        for (int i = 0; i < 40; i++) { mg_input_scroll(0, -3); frame(ui); }
        settle(ui, 60);
        CHECK(last.b() < 600);
        press(ui, last.cx(), last.cy()); CHECK(v[59] == 1);
    });
    test("modal blocks everything behind it", [] {
        int a = 0; Rect r; int ok = 0;
        Ui ui = page([&] { mg_toggle("A", &a); r = g->last.r; if (mg_modal_begin("m", "Title", 200)) { if (mg_button("OK")) { ok = 1; mg_popup_close(); } mg_modal_end(); } });
        settle(ui);
        mg_modal_open("m"); settle(ui); CHECK(g->popups.size() == 1);
        press(ui, r.r() - 5, r.cy()); CHECK(a == 0 && g->popups.size() == 1);
        Rect p = g->popups[0]->r;
        press(ui, p.cx(), p.b() - 34); settle(ui, 3); CHECK(ok && g->popups.empty());
        press(ui, r.r() - 5, r.cy()); CHECK(a == 1);
    });
    test("windows stack, move and stay reachable", [] {
        int a = 0; Rect r;
        Ui ui = [&] {
            mg_window_position(50, 50); mg_window_begin("One", 300, 300, 0); mg_content_begin(); mg_toggle("A", &a); r = g->last.r; mg_content_end(); mg_window_end();
            mg_window_position(60, 60); mg_window_begin("Two", 300, 300, 0); mg_window_end();
        };
        settle(ui);
        press(ui, r.cx() + 40, r.cy()); CHECK(a == 0); // covered by Two
        press(ui, 52, 200); press(ui, r.cx() + 40, r.cy()); CHECK(a == 1); // raised by a click
        mg_input_mouse(200, 250); frame(ui); mg_input_button(0, 1); frame(ui); mg_input_mouse(5000, 5000); frame(ui); mg_input_button(0, 0); frame(ui);
        CHECK(g->windows.back()->r.x < 900 && g->windows.back()->r.y < 700);
    });
    test("filter hides controls and empty cards", [] {
        int a = 0, b = 0; size_t all, some;
        Ui ui = page([&] { mg_card_begin("Audio", ""); mg_toggle("Volume", &a); mg_card_end(); mg_card_begin("Video", ""); mg_toggle("Bright", &b); mg_card_end(); });
        settle(ui); all = g->out.v.size();
        mg_filter("BRI"); settle(ui); some = g->out.v.size(); CHECK(some < all);
        mg_filter("audio"); settle(ui); CHECK(g->out.v.size() > 10); // a matching card shows all it has
        mg_filter(""); settle(ui); CHECK(g->out.v.size() == all);
    });
    test("state survives a restart", [] {
        const char* path = "megui_test.state";
        int a = 1, sel = 2, k = -3; float v = .37f, c[4] = {.1f, .2f, .3f, .4f}; char t[64] = "tab\there\nline \\ end", p[16] = "hunter2"; unsigned m = 0xF0000001u;
        const char* items[] = {"x", "y", "z"};
        auto body = [&] { mg_card_begin("Card", ""); mg_toggle("A", &a); mg_combo("S", &sel, items, 3); mg_slider_float("V", &v, 0, 1, "%.2f"); mg_color("C", c); mg_input_text("T", t, 64, "", 0); mg_input_text("P", p, 16, "", MG_TEXT_PASSWORD); mg_keybind("K", &k); mg_multi_combo("M", &m, items, 3); mg_card_end(); };
        settle(page(body)); CHECK(mg_state_save(path));
        mg_embed_shutdown(); mg_embed_init(nullptr);
        a = 0; sel = 0; v = 0; c[1] = 0; t[0] = 0; k = 0; m = 0;
        CHECK(mg_state_load(path));
        CHECK(mg_state_save(path)); // values not shown yet are kept
        CHECK(mg_state_load(path));
        settle(page(body));
        CHECK(a == 1 && sel == 2 && v == .37f && c[1] == .2f && k == -3 && m == 0xF0000001u && !strcmp(t, "tab\there\nline \\ end"));
        FILE* f = fopen(path, "rb"); char all[4096]; size_t n = fread(all, 1, sizeof all - 1, f); all[n] = 0; fclose(f);
        CHECK(!strstr(all, "hunter2"));
        remove(path);
        CHECK(!mg_state_load("does/not/exist"));
    });
    test("nothing keeps the caller's pointers", [] {
        float left = 0, right = 0;
        settle(page([&] {
            { float r = .5f; mg_split_begin("s", 0, &r, 200); r = -1e9f; }
            mg_button("L"); left = g->last.r.r(); mg_split_next(); mg_button("R"); right = g->last.r.x; mg_split_end();
        }));
        CHECK(right > left && right < 600);
    });
    test("tables and logs skip hidden rows", [] {
        const char* heads[] = {"A", "B"}; int col = -1, desc = 0; Rect r;
        Ui ui = page([&] { mg_table_begin("t", heads, 2, 200); mg_table_sort(&col, &desc); for (int i = 0; i < 20000; i++) { mg_table_row(0); mg_table_cell("cell"); mg_table_cell("x"); } mg_table_end(); mg_log_begin("l", 100); for (int i = 0; i < 20000; i++) mg_log_line(0, "", "line"); mg_log_end(); });
        settle(ui, 5); CHECK(g->out.v.size() < 1500);
        press(ui, g->windows[0]->r.x + 40, g->windows[0]->r.y + 28); CHECK(col == 0 && !desc);
        press(ui, g->windows[0]->r.x + 40, g->windows[0]->r.y + 28); CHECK(col == 0 && desc);
    });
    test("every icon and theme draws", [] {
        for (int i = 0; i < mg_icon_count(); i++) {
            std::fill(g->atlas.px.begin(), g->atlas.px.end(), (u8)0);
            frame([&] { mg_draw_icon(10, 10, 32, 0xFFFFFFFF, mg_icon_name(i)); });
            size_t lit = 0; for (u8 b : g->atlas.px) lit += b > 100;
            if (lit < 20) printf("  icon %s is empty\n", mg_icon_name(i));
            CHECK(lit >= 20);
        }
        for (int i = 0; i < mg_theme_count(); i++) CHECK(mg_theme(mg_theme_name(i)));
        CHECK(!mg_theme("nope"));
        mg_icon_register("bad", "M 1 2 L nonsense 4"); mg_icon_register("compact", "M4.5.5l1-1a2 2 0 01.5.5z");
        frame([&] { mg_draw_icon(0, 0, 20, ~0u, "bad"); mg_draw_icon(0, 0, 20, ~0u, "compact"); mg_draw_icon(0, 0, 20, ~0u, "missing"); });
    });
    test("bad calls do not crash", [] {
        frame([] { mg_window_begin("W", 300, 300, 0); mg_sidebar_begin(0, 0); mg_header_begin(); mg_content_begin(); mg_card_begin("C", nullptr); mg_columns_begin(3); mg_row_begin(2); mg_window_end(); });
        frame([] { mg_card_end(); mg_content_end(); mg_popup_end(); mg_window_end(); mg_columns_end(); mg_split_next(); mg_tree_end(); mg_table_end(); mg_sidebar_end(); mg_header_end(); mg_scroll_end(); });
        frame([] { mg_toggle(nullptr, nullptr); mg_combo("x", nullptr, nullptr, 0); mg_text(nullptr); mg_text("\xFF\xC3 bad utf8 \xE2\x82"); mg_stat("a", nullptr, nullptr, 9, nullptr, 0); mg_window_begin(nullptr, 100, 100, 0); mg_window_end(); });
        float nan[3] = {NAN, INFINITY, 1};
        settle(page([&] { mg_plot_line("p", nan, 3, 0, 0, 0); mg_plot_bars("b", nan, 3, 0, 0, 0); mg_plot_line("one", nan + 2, 1, 0, 0, 0); }), 3);
    });
    for (unsigned pinned : {0u, (unsigned)(MG_WINDOW_NO_MOVE | MG_WINDOW_NO_RESIZE)}) test(pinned ? "random input, fixed window" : "random input, free window", [pinned] {
        unsigned seed = 12345;
        auto rnd = [&](int n) { seed = seed * 1664525u + 1013904223u; return (int)((seed >> 8) % (unsigned)n); };
        const char* items[] = {"One", "Two", "Three", "Four"};
        int nav = 0, tab = 0, t = 1, c = 0, cb = 1, n = 5, key_ = 0, sel = 0; unsigned m = 3; float f = .5f, lo = .2f, hi = .7f, col[4] = {.2f, .4f, .6f, 1}, ratio = .4f, num = 3; static char s[64] = "text", area[2048] = "local x = 1\nprint(x)\n", find[32] = "";
        Ui ui = [&] {
            mg_background(items[0]); mg_window_begin("Fuzz", 700, 600, pinned);
            mg_sidebar_begin(nav % 3, 0); mg_brand("B", "s", "moon"); for (int i = 0; i < 4; i++) mg_nav_item(items[i], "home", &nav, i); mg_sidebar_bottom(); mg_profile("P", "d"); mg_sidebar_end();
            mg_header_begin(); mg_tabs("tabs", items, 4, &tab); mg_header_right(); mg_search("s", find, 32, "Find"); mg_window_controls(); mg_header_end();
            mg_filter(find); mg_content_begin(); mg_columns_begin(2);
            mg_card_toggle_begin("Card", "eye", &t); mg_settings_begin() ? mg_slider_float("In", &f, 0, 1, "%.2f"), mg_combo("Nest", &c, items, 4), mg_settings_end() : void();
            mg_checkbox("Cb", &cb); mg_combo("Combo", &c, items, 4); mg_multi_combo("Multi", &m, items, 4); mg_color("Col", col); mg_range("Rng", &lo, &hi, 0, 1, "%.2f"); mg_card_end();
            mg_column_next(); mg_card_begin("Two", ""); mg_slider_int("Int", &n, 0, 9, "%d"); mg_number("Num", &num, 1, -5, 5, "%.0f"); mg_keybind("Key", &key_); mg_input_text("Txt", s, 64, "", 0); if (mg_button("Modal")) mg_modal_open("m"); mg_card_end(); mg_columns_end();
            mg_text_area("area", area, 2048, 120, 12); mg_split_begin("sp", 0, &ratio, 120); if (mg_tree_begin("Tree", "", &sel, 0)) { mg_tree_leaf("Leaf", "", &sel, 1); mg_tree_end(); } mg_split_next(); mg_text("Right side"); mg_split_end();
            if (mg_modal_begin("m", "Modal", 300)) { mg_combo("Inner", &c, items, 4); if (mg_button("Close")) mg_popup_close(); mg_modal_end(); }
            mg_content_end(); mg_footer("l", "r"); mg_window_end(); mg_filter("");
        };
        const int keys[] = {256, 257, 258, 259, 261, 262, 263, 264, 265, 266, 267, 268, 269, 'A', 'C', 'V', 'X', 'Z', 'Y', 32};
        size_t most = 0;
        for (int i = 0; i < 40000; i++) {
            int k = rnd(10);
            if (k < 4) mg_input_mouse((float)rnd(900), (float)rnd(700));
            if (k == 4 || k == 5) mg_input_button(rnd(12) ? 0 : 1, rnd(2));
            if (k == 6) mg_input_scroll(0, (float)rnd(7) - 3);
            if (k == 7) mg_input_key(keys[rnd(20)], 1, rnd(4));
            if (k == 8) mg_input_char((unsigned)(rnd(5) ? 32 + rnd(90) : 0x20AC));
            if (i % 997 == 0) most = std::max(most, g->out.v.size());
            if (rnd(700) == 0) find[0] = 0;
            if (rnd(500) == 0) mg_theme(mg_theme_name(rnd(10)));
            if (!pinned && rnd(900) == 0) mg_zoom(.5f + rnd(20) * .1f);
            frame(ui, rnd(30) ? 1.f / 60 : .3f);
            for (auto& q : g->out.v) if (!std::isfinite(q.rect[0]) || !std::isfinite(q.rect[1]) || !std::isfinite(q.rect[2]) || !std::isfinite(q.rect[3])) { CHECK(!"non-finite geometry"); return; }
        }
        CHECK(!pinned || most > 150); // the UI was really on screen
        CHECK(f >= 0 && f <= 1 && lo <= hi && n >= 0 && n <= 9 && num >= -5 && num <= 5 && c >= 0 && c < 4 && ratio > 0 && ratio < 1 && strlen(s) < 64 && strlen(area) < 2048);
    });
    printf("\n%d checks, %d failed\n", checks, failed);
    return failed ? 1 : 0;
}
