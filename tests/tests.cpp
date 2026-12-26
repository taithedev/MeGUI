// Headless tests: drive the real library with simulated input, no window or GPU needed.
#include "../src/internal.h"
#include <filesystem>
#include <functional>
#include <random>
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
    setvbuf(stdout, nullptr, _IONBF, 0);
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
        CHECK(!mg_state_load(nullptr) && !mg_state_load(""));
        // Paths are UTF-8, also on Windows.
        CHECK(mg_state_save("megui_\xC3\xBC.state") && mg_state_load("megui_\xC3\xBC.state"));
        CHECK(std::filesystem::remove(std::filesystem::path(L"megui_\u00fc.state")));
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
    test("animation values", [] {
        for (int e = 0; e < 7; e++) { CHECK(fabsf(mg_ease(e, 0)) < 1e-4f); CHECK(fabsf(mg_ease(e, 1) - 1) < 1e-4f); CHECK(std::isfinite(mg_ease(e, .3f)) && std::isfinite(mg_ease(e, NAN))); }
        float v = 0, s = 0, goal = 10; mg_color_t c = 0, want = 0x000000FF;
        Ui ui = page([&] { v = mg_animate("v", goal, .5f, MG_EASE_IN_OUT); s = mg_spring("s", goal, 200, 18); c = mg_animate_color("c", want, .5f, MG_EASE_LINEAR); });
        frame(ui); CHECK(v == 10 && s == 10 && c == 0x000000FF); // the first value is shown at once
        goal = 20; want = 0xFFFFFFFF; settle(ui, 15); CHECK(v > 12 && v < 18 && s > 12); CHECK((c >> 24) > 90 && (c >> 24) < 170);
        settle(ui, 200); CHECK(v == 20 && s == 20 && c == 0xFFFFFFFF);
        goal = 0; frame(ui, 5); settle(ui, 3); CHECK(std::isfinite(s)); // a long stall must not blow the spring up
        goal = 5; mg_animations(0); frame(ui); CHECK(v == 5 && s == 5 && mg_loop(1) == 0); mg_animations(1);
        const float keys[] = {0, 1, 1, 3, 2, 3};
        CHECK(mg_keyframes(keys, 3, -1, 0) == 1 && fabsf(mg_keyframes(keys, 3, .5f, 0) - 2) < 1e-4f && mg_keyframes(keys, 3, 9, 0) == 3 && mg_keyframes(nullptr, 0, 0, 0) == 0);
    });
    test("transitions move what is drawn, not where it is clicked", [] {
        int a = 0; Rect r; float y = 0; bool on = true;
        Ui ui = page([&] { if (!on) return; mg_motion_begin("m", MG_MOTION_UP, .5f, 0); size_t n = g->dl->v.size(); mg_toggle("A", &a); r = g->last.r; mg_motion_end(); y = g->dl->v[n].rect[1]; });
        frame(ui); float early = y; settle(ui, 60); CHECK(early > y + 5);
        on = false; settle(ui, 3); on = true; frame(ui); CHECK(y < early + 1 && y > early - 12); // plays again after it was hidden
        press(ui, r.cx(), r.cy()); CHECK(a == 1);
        size_t before = 0, after = 0;
        frame(page([&] { mg_group_begin(0, 0, 1, 0); before = g->dl->v.size(); mg_draw_rect(300, 300, 5, 5, 0, 0xFFFFFFFF); mg_group_end(); after = g->dl->v.size(); CHECK(after == before + 1 && (g->dl->v.back().c0 >> 24) == 0); }));
        mg_page_motion(MG_MOTION_ZOOM, .4f, .1f); settle(page([&] { mg_card_begin("One", ""); mg_toggle("A", &a); mg_card_end(); mg_card_begin("Two", ""); mg_card_end(); }), 40);
    });
    test("glow marks accent colors only", [] {
        int t = 1;
        Ui ui = page([&] { mg_toggle("T", &t); mg_draw_rect(0, 0, 500, 500, 0, 0x808080FF); });
        auto lit = [&] { settle(ui, 40); int n = 0; for (auto& q : g->out.v) n += (q.corners >> 8 & 255) > 0; return n; };
        CHECK(lit() == 0); mg_bloom(1, .5f); int on = lit(); CHECK(on > 0 && on < 12 && g->emitted);
        t = 0; CHECK(lit() < on);
        settle(page([] { mg_emission(1); mg_draw_circle(300, 300, 5, 0x112233FF); CHECK((g->dl->v.back().corners >> 8 & 255) == 255); mg_emission(-1); mg_draw_circle(300, 300, 5, 0x112233FF); CHECK((g->dl->v.back().corners >> 8 & 255) == 0); }), 2);
    });
    test("every effect draws", [] {
        const char* all[] = {"aurora", "silk", "eclipse", "waves", "grid", "nebula", "stars", "particles", "fireflies", "snow", "rain", "confetti", "lights"};
        for (const char* n : all) { frame([&] { mg_background(n); }); size_t c = 0; for (auto& q : g->out.v) c += q.rect[2] > 0; CHECK(c > 0); }
        CHECK(mg_effect_register("mine", "vec3 effect(vec2 uv, float a, float t) { return BACK; }") && mg_effect_register("mine", "x") && mg_effect_register("other", "y"));
        frame([] { mg_background("mine"); mg_background("other"); }); CHECK(g->out.cmds.size() == 2 && g->out.cmds[1].fx == 2);
        for (const char* n : {"glow", "edge", "shine", "pulse", "ripple", "nope"}) settle(page([&] { mg_button("B"); mg_item_effect(n, 1); }), 3);
        for (const char* n : {"shimmer", "wave", "rainbow", "type", "gradient", "nope"}) settle(page([&] { mg_text_effect("Text \xC3\xB6 \xFF", n, 0); mg_text_effect("", n, 0); }), 5);
        for (const char* n : {"confetti", "sparks", "ring", "nope"}) for (int i = 0; i < 9; i++) mg_burst(n, 100, 100);
        frame([] {}); CHECK(g->bursts.size() == 12); settle([] {}, 200); CHECK(g->bursts.empty());
    });
    test("docking: tabs, splits, floats and closing", [] {
        int open = 1, clicks[4] = {}; Rect at[4], dock; const char* names[] = {"Alpha", "Beta", "Gamma", "Delta"}; int visible = 0;
        Ui ui = [&] {
            mg_window_begin("Host", 800, 640, MG_WINDOW_FILL);
            visible = 0;
            mg_dock_begin("d", 0); dock = g->docks.back().dock->r;
            const int side[] = {MG_DOCK_CENTER, MG_DOCK_LEFT, MG_DOCK_RIGHT, MG_DOCK_CENTER};
            for (int i = 0; i < 4; i++) if (mg_dock_panel_begin(names[i], "cube", i == 2 ? &open : nullptr, side[i], 0)) { visible |= 1 << i; mg_toggle("On", &clicks[i]); at[i] = g->last.r; mg_dock_panel_end(); }
            mg_dock_end(); mg_window_end();
        };
        settle(ui);
        CHECK(visible == 7); CHECK(at[1].x < at[0].x && at[0].x < at[2].x);
        Dock& d = *g->dockspaces.begin()->second;
        auto tab = [&](const char* t) { Rect r; std::function<void(DockNode&)> f = [&](DockNode& n) { if (n.a) { f(*n.a); f(*n.b); return; } size_t k = 0; for (auto& q : n.tabs) { if (k >= n.slots.size()) break; if (q == t) r = n.slots[k]; k++; } }; f(*d.root); for (auto& q : d.floats) f(*q->node); return r; };
        auto drag = [&](const char* t, float x, float y) { Rect r = tab(t); mg_input_mouse(r.x + 14, r.cy()); frame(ui); mg_input_button(0, 1); frame(ui); mg_input_mouse(x, y); settle(ui, 4); mg_input_button(0, 0); settle(ui, 4); };
        for (int i = 0; i < 3; i++) { press(ui, at[i].cx(), at[i].cy()); CHECK(clicks[i] == 1); }
        Rect r = tab("Delta"); press(ui, r.cx(), r.cy()); settle(ui, 3); CHECK(visible == 14); // switched tab
        press(ui, at[3].cx(), at[3].cy()); CHECK(clicks[3] == 1);
        Rect c = d.root->a->a ? d.root->a->b->r : d.root->a->r; (void)c;
        drag("Beta", at[2].cx(), tab("Gamma").cy()); CHECK(tab("Beta").y == tab("Gamma").y && tab("Beta").x > tab("Gamma").x); // joined as a tab
        drag("Beta", 300, 600); CHECK(d.floats.size() == 1 && visible & 2); // dropped on nothing: floats
        press(ui, at[1].cx(), at[1].cy()); CHECK(clicks[1] == 0);
        CHECK(g->windows.back()->id == d.floats[0]->id);
        press(ui, dock.x + 60, dock.y + 200); settle(ui, 2); CHECK(g->windows.back()->owner != 0); // stays above its host
        mg_dock_show("d", "Alpha"); settle(ui, 3); CHECK(visible & 1);
        std::string save = d.saved; CHECK(save.find('{') != std::string::npos);
        CHECK(mg_state_save("megui_dock.state")); mg_dock_reset("d"); settle(ui, 4); CHECK(d.floats.empty() && visible == 7);
        CHECK(mg_state_load("megui_dock.state")); settle(ui, 4); CHECK(d.saved == save && d.floats.size() == 1); remove("megui_dock.state");
        r = tab("Gamma"); press(ui, r.r() - 12, r.cy()); settle(ui, 3); CHECK(open == 0 && !(visible & 4)); open = 1; settle(ui, 3); CHECK(visible & 4);
        mg_input_mouse(tab("Alpha").x + 14, tab("Alpha").cy()); frame(ui); mg_input_button(0, 1); frame(ui); mg_input_mouse(400, 400); settle(ui, 3); CHECK(!d.drag.empty()); key(ui, 256); CHECK(d.drag.empty()); mg_input_button(0, 0); frame(ui); // Esc cancels
    });
    // Plays the part of the desktop: two monitors, the app at (500, 300), and the top window under the mouse gets it.
    static float appX, appY; static bool desk;
    auto desktop = [](const Ui& ui, int n = 1) {
        for (int i = 0; i < n; i++) {
            const float mon[8] = {0, 0, 1920, 1040, 1920, 0, 1920, 1040};
            mg_outside_frame(appX, appY, mon, desk ? 2 : 0);
            unsigned in = 0; mg_outside o;
            for (int k = 0; k < mg_outside_count(); k++) if (mg_outside_get(k, &o) && o.kind != MG_OUTSIDE_LABEL && Rect{o.x - appX, o.y - appY, o.width, o.height}.has(g->mx * g->zoom, g->my * g->zoom)) in = o.id;
            mg_outside_mouse(in);
            frame(ui);
        }
    };
    auto at_desk = [=](const Ui& ui, float x, float y) { mg_input_mouse(x, y); desktop(ui, 2); };
    auto drag_desk = [=](const Ui& ui, float x, float y, float tx, float ty) { at_desk(ui, x, y); mg_input_button(0, 1); desktop(ui); for (int i = 1; i <= 4; i++) at_desk(ui, x + (tx - x) * i / 4, y + (ty - y) * i / 4); mg_input_button(0, 0); desktop(ui, 4); };
    auto click_desk = [=](const Ui& ui, float x, float y) { at_desk(ui, x, y); mg_input_button(0, 1); desktop(ui); mg_input_button(0, 0); desktop(ui, 2); };
    test("separate windows: a panel leaves the app, works there and comes back", [=] {
        appX = 500; appY = 300; desk = true;
        int open = 1, on[2] = {}, pick = 0; Rect at[2], combo; const char* items[] = {"One", "Two", "Three", "Four", "Five", "Six", "Seven", "Eight"};
        Ui ui = [&] {
            mg_window_begin("Host", 0, 0, MG_WINDOW_FILL); mg_dock_begin("d", 0);
            if (mg_dock_panel_begin("Main", "", nullptr, MG_DOCK_CENTER, 0)) { mg_toggle("On", &on[0]); at[0] = g->last.r; mg_dock_panel_end(); }
            if (mg_dock_panel_begin("Tools##x", "cube", &open, MG_DOCK_LEFT, 0)) { mg_toggle("On", &on[1]); at[1] = g->last.r; mg_tooltip("A long explanation of this switch"); mg_combo("Pick", &pick, items, 8); combo = g->last.r; if (mg_button("Ask")) mg_modal_open("m"); if (mg_modal_begin("m", "Sure?", 300)) { mg_text("Text"); mg_modal_end(); } mg_dock_panel_end(); }
            mg_dock_end(); mg_window_end();
        };
        desktop(ui, 30); CHECK(mg_outside_count() == 0);
        Dock& d = *g->dockspaces.begin()->second;
        Rect tab = d.root->a->slots[0];
        at_desk(ui, tab.x + 14, tab.cy()); mg_input_button(0, 1); desktop(ui); at_desk(ui, 1000, 200);
        mg_outside o; CHECK(mg_outside_count() == 1 && mg_outside_get(0, &o) && o.kind == MG_OUTSIDE_LABEL); // the drag label
        size_t before = g->out.v.size();
        mg_input_button(0, 0); desktop(ui, 4);
        CHECK(d.floats.size() == 1 && d.floats[0]->outside); CHECK(mg_outside_count() == 1 && mg_outside_get(0, &o) && o.kind == MG_OUTSIDE_WINDOW && !strcmp(o.title, "Tools"));
        CHECK(o.x == 500 + 940 && o.y == 300 + 184 && o.width == d.floats[0]->r.w && o.pixel_width == (int)o.width); CHECK(g->out.v.size() < before);
        const mg_draw_list* l = mg_outside_draw_data(0); CHECK(l && l->instance_count > 10 && l->width == o.pixel_width);
        for (int i = 0; l && i < l->instance_count; i++) { const Inst& q = ((const Inst*)l->instances)[i]; if (q.rect[0] < -40 || q.rect[1] < -40 || q.rect[0] > o.width + 40 || q.rect[1] > o.height + 40) { CHECK(!"drawn outside its window"); break; } }
        click_desk(ui, at[1].cx(), at[1].cy()); CHECK(on[1] == 1 && on[0] == 0);
        // The mouse is over the app, but in a window that covers it, and the other way round.
        { const float mon[4] = {0, 0, 1920, 1040}; mg_input_mouse(at[0].cx(), at[0].cy()); for (int k = 1; k >= 0; k--) { mg_outside_frame(500, 300, mon, 1); mg_outside_mouse(o.id); mg_input_button(0, k); frame(ui); } } CHECK(on[0] == 0); desktop(ui, 2);
        CHECK(d.floats[0]->outside);
        // Tooltips, lists and dialogs get windows too, and may be larger than the panel.
        at_desk(ui, at[1].cx(), at[1].cy()); desktop(ui, 60); bool tip = false; for (int i = 0; i < mg_outside_count(); i++) { mg_outside_get(i, &o); tip = tip || o.kind == MG_OUTSIDE_LABEL; } CHECK(tip);
        click_desk(ui, combo.cx(), combo.b() - 8); desktop(ui, 20); CHECK(mg_outside_count() == 2 && mg_outside_get(1, &o) && o.kind == MG_OUTSIDE_POPUP);
        Rect pop = g->popups[0]->r; click_desk(ui, pop.x + 30, pop.y + 6 + (pop.h - 12) / 8 * 2.5f); desktop(ui, 3); CHECK(pick == 2 && g->popups.empty() && mg_outside_count() == 1);
        click_desk(ui, combo.cx(), combo.b() + 26); desktop(ui, 20); CHECK(mg_outside_count() == 2 && g->popups.size() == 1); Rect f = d.floats[0]->r; if (g->popups.size()) CHECK(fabsf(g->popups[0]->r.cx() - f.cx()) < 90); key(ui, 256); desktop(ui, 3); CHECK(mg_outside_count() == 1);
        // It stays in its place on the desktop when the app moves or zooms.
        mg_outside_get(0, &o); float dx = o.x, dy = o.y; appX = 300; appY = 100; desktop(ui, 2); mg_outside_get(0, &o); CHECK(fabsf(o.x - dx) < .1f && fabsf(o.y - dy) < .1f); appX = 500; appY = 300; desktop(ui, 2);
        mg_zoom(1.25f); desktop(ui, 2); mg_outside_get(0, &o); CHECK(fabsf(o.x - dx) < .1f && fabsf(o.y - dy) < .1f && fabsf(o.width - f.w * 1.25f) < .1f); mg_zoom(1); desktop(ui, 2);
        mg_outside_get(0, &o); surface_moved(o.id, {-300, -200, 280, 220}); desktop(ui, 2); mg_outside_get(0, &o); CHECK(o.x == 200 && o.y == 100 && o.width == 280); // the system moved it
        // The layout remembers it. On a monitor that is gone, it moves to one that exists.
        std::string save = d.saved; CHECK(save.find("{!") != std::string::npos); CHECK(mg_state_save("megui_out.state")); mg_dock_reset("d"); desktop(ui, 4); CHECK(mg_outside_count() == 0);
        CHECK(mg_state_load("megui_out.state")); desktop(ui, 4); CHECK(mg_outside_count() == 1 && d.saved == save); remove("megui_out.state");
        mg_outside_get(0, &o); surface_moved(o.id, {9000, 5000, 280, 220}); desktop(ui, 2); mg_outside_get(0, &o); CHECK(o.x + o.width <= 3840 && o.y + o.height <= 1040);
        // Back: dropped inside the app, docked by its tab, or closed.
        f = d.floats[0]->r; drag_desk(ui, f.r() - 40, f.y + 12, 500, 200); CHECK(d.floats.size() == 1 && !d.floats[0]->outside && mg_outside_count() == 0);
        f = d.floats[0]->r; drag_desk(ui, f.r() - 40, f.y + 12, 1300, 200); CHECK(mg_outside_count() == 1 && d.floats[0]->outside);
        tab = d.floats[0]->node->slots[0]; drag_desk(ui, tab.x + 14, tab.cy(), 24, d.r.cy()); CHECK(d.floats.empty() && mg_outside_count() == 0 && at[1].x < at[0].x);
        tab = d.root->a->slots[0]; drag_desk(ui, tab.x + 14, tab.cy(), 1000, 200); CHECK(mg_outside_count() == 1); mg_outside_get(0, &o); mg_outside_close(o.id); desktop(ui, 3); CHECK(!open && mg_outside_count() == 0); open = 1; desktop(ui, 3); CHECK(mg_outside_count() == 1);
        desk = false; desktop(ui, 3); CHECK(mg_outside_count() == 0 && d.floats.size() == 1 && inside_app(d.floats[0]->r)); // switched off: everything is in the app
    });
    test("separate windows: splits, along a side, closing and layouts", [=] {
        appX = 500; appY = 300; desk = true;
        int open[4] = {1, 1, 1, 1}, on[4] = {}, seen = 0; Rect at[4]; const char* names[] = {"Main", "One", "Two", "Three"}; const int side[] = {MG_DOCK_CENTER, MG_DOCK_OUTSIDE, MG_DOCK_LEFT, MG_DOCK_RIGHT};
        Ui ui = [&] {
            mg_window_begin("Host", 0, 0, MG_WINDOW_FILL); mg_dock_begin("d", 0); seen = 0;
            for (int i = 0; i < 4; i++) if (mg_dock_panel_begin(names[i], "", i ? &open[i] : nullptr, side[i], 0)) { seen |= 1 << i; mg_toggle("On", &on[i]); at[i] = g->last.r; mg_dock_panel_end(); }
            mg_dock_end(); mg_window_end();
        };
        desktop(ui, 30); Dock& d = *g->dockspaces.begin()->second; mg_outside o;
        auto leaf = [&](const char* t) { DockNode* r = nullptr; std::function<void(DockNode&)> f = [&](DockNode& n) { if (n.a) { f(*n.a); f(*n.b); } else if (std::find(n.tabs.begin(), n.tabs.end(), t) != n.tabs.end()) r = &n; }; f(*d.root); for (auto& q : d.floats) f(*q->node); return r; };
        auto take = [&](const char* t, float x, float y) { Rect s = leaf(t)->slots[0]; drag_desk(ui, s.x + 14, s.cy(), x, y); };
        CHECK(d.floats.size() == 1 && d.floats[0]->outside && mg_outside_count() == 1);
        // Dropped on the right button of the window: side by side, and both work.
        Rect f = d.floats[0]->r; take("Two", f.cx() + 40, f.cy() + 13.6f);
        CHECK(d.floats.size() == 1 && d.floats[0]->node->a && !d.floats[0]->node->vertical && seen == 15); CHECK(mg_outside_count() == 1 && mg_outside_get(0, &o) && !strcmp(o.title, "One, Two"));
        CHECK(leaf("One")->r.r() < leaf("Two")->r.x && fabsf(leaf("One")->r.w - leaf("Two")->r.w) < 2);
        for (int i = 1; i < 3; i++) { click_desk(ui, at[i].cx(), at[i].cy()); CHECK(on[i] == 1); }
        // Along the whole bottom of it.
        f = d.floats[0]->r; take("Three", f.cx(), f.b() - 24);
        CHECK(d.floats[0]->node->vertical && d.floats[0]->node->a->a && leaf("Three")->r.w > f.w - 12 && mg_outside_count() == 1); click_desk(ui, at[3].cx(), at[3].cy()); CHECK(on[3] == 1 && on[1] == 1 && on[2] == 1);
        const mg_draw_list* l = mg_outside_draw_data(0); for (int i = 0; l && i < l->instance_count; i++) { const Inst& q = ((const Inst*)l->instances)[i]; if (q.rect[0] < -40 || q.rect[1] < -40 || q.rect[0] > f.w + 40 || q.rect[1] > f.h + 40) { CHECK(!"drawn outside its window"); break; } }
        // The bar between two groups, the corner and the strip of any group.
        Rect a = leaf("One")->r; drag_desk(ui, a.r() + 3, a.cy(), a.r() - 27, a.cy()); CHECK(fabsf(leaf("One")->r.w - a.w + 30) < 2);
        f = d.floats[0]->r; drag_desk(ui, f.r() - 4, f.b() - 4, f.r() + 96, f.b() + 56); CHECK(fabsf(d.floats[0]->r.w - f.w - 100) < 1 && fabsf(d.floats[0]->r.h - f.h - 60) < 1);
        f = d.floats[0]->r; drag_desk(ui, f.r() - 4, f.b() - 4, f.x, f.y); CHECK(d.floats[0]->r.w >= 200 && leaf("One")->r.w > 80 && leaf("Two")->r.w > 80 && leaf("Three")->r.h > 80); f = d.floats[0]->r; drag_desk(ui, f.r() - 4, f.b() - 4, f.x + 400, f.y + 420);
        for (const char* t : {"Two", "Three"}) { f = d.floats[0]->r; Rect s = leaf(t)->r; drag_desk(ui, s.r() - 20, s.y + 10, s.r() + 20, s.y + 40); CHECK(fabsf(d.floats[0]->r.x - f.x - 40) < 1 && fabsf(d.floats[0]->r.y - f.y - 30) < 1); }
        // The layout remembers it.
        std::string save = d.saved; CHECK(save.find("{!") != std::string::npos && save.find('(', save.find("{!")) != std::string::npos); CHECK(mg_state_save("megui_split.state")); mg_dock_reset("d"); desktop(ui, 4); CHECK(d.saved != save);
        CHECK(mg_state_load("megui_split.state")); desktop(ui, 4); CHECK(d.saved == save && seen == 15 && mg_outside_count() == 1); remove("megui_split.state");
        // The x of a panel closes that one. The rest takes its room, and it comes back where it was.
        Rect s = leaf("Two")->slots[0]; click_desk(ui, s.r() - 12, s.cy()); desktop(ui, 2); CHECK(!open[2] && open[1] && open[3] && seen == 11 && fabsf(leaf("One")->r.w - leaf("Three")->r.w) < 1);
        open[2] = 1; desktop(ui, 4); CHECK(seen == 15 && leaf("Two")->r.x > leaf("One")->r.r());
        // Moved into the app and out again as a whole, and a panel pulled out of it.
        f = d.floats[0]->r; s = leaf("Two")->r; drag_desk(ui, s.r() - 20, s.y + 10, s.r() - 20 - f.x + 300, s.y + 10 - f.y + 80); CHECK(d.floats.size() == 1 && !d.floats[0]->outside && mg_outside_count() == 0 && seen == 15); click_desk(ui, at[2].cx(), at[2].cy()); CHECK(on[2] == 0);
        s = leaf("Two")->r; drag_desk(ui, s.r() - 20, s.y + 10, 1400, 100); CHECK(mg_outside_count() == 1 && d.floats[0]->outside);
        take("Three", 300, 1000); CHECK(d.floats.size() == 2 && mg_outside_count() == 2 && !d.floats[0]->node->vertical && seen == 15);
        // Closed by the desktop: everything it shows closes. Alone again, one panel is the window.
        for (int i = 0; i < 2; i++) if (mg_outside_get(i, &o) && !strcmp(o.title, "One, Two")) { mg_outside_close(o.id); break; } desktop(ui, 3); CHECK(!open[1] && !open[2] && open[3] && mg_outside_count() == 1);
        open[1] = open[2] = 1; desktop(ui, 3); take("Two", 30, d.r.cy()); CHECK(!leaf("Two")->r.has(1000, 0) && leaf("Two")->r.x < 40); bool alone = false; for (auto& q : d.floats) alone = alone || (!q->node->a && q->node->tabs[0] == "One" && q->node->r.w == q->r.w); CHECK(alone);
        // A window with a panel that cannot close goes back into the app.
        take("Main", 1500, 600); f = d.floats.back()->r; take("Two", f.cx() + 40, f.cy() + 13.6f); int n = mg_outside_count(); for (int i = 0; i < n; i++) if (mg_outside_get(i, &o) && strstr(o.title, "Main")) { CHECK(strstr(o.title, "Two")); mg_outside_close(o.id); break; } desktop(ui, 3); CHECK(!open[2] && mg_outside_count() == n - 1 && (seen & 1));
    });
    test("separate windows: a split made by the program, and floats inside the app", [=] {
        appX = 500; appY = 300; desk = true; int shut = 1, on = 0; Rect r1, r2; int kind = MG_DOCK_OUTSIDE;
        Ui ui = [&] {
            mg_window_begin("Host", 0, 0, MG_WINDOW_FILL); mg_dock_begin(kind == MG_DOCK_FLOAT ? "in" : "out", 0);
            if (mg_dock_panel_begin("Main", "", nullptr, MG_DOCK_CENTER, 0)) mg_dock_panel_end();
            if (mg_dock_panel_begin("Tools", "", nullptr, kind, 0)) { r1 = g->docks.back().dock->floats[0]->node->a->r; mg_dock_panel_end(); }
            if (mg_dock_panel_begin("Color", "", &shut, MG_DOCK_BELOW, .4f)) { mg_toggle("On", &on); r2 = g->last.r; mg_dock_panel_end(); }
            mg_dock_end(); mg_window_end();
        };
        desktop(ui, 30); mg_outside o; CHECK(mg_outside_count() == 1 && mg_outside_get(0, &o) && !strcmp(o.title, "Tools, Color") && o.height > 500 && r1.h > 340 && r2.y > r1.b()); click_desk(ui, r2.cx(), r2.cy()); CHECK(on == 1);
        kind = MG_DOCK_FLOAT; settle(ui, 5); Dock* d = nullptr; for (auto& q : g->dockspaces) if (q.second->label == "in") d = q.second.get(); desktop(ui, 5);
        CHECK(d->floats.size() == 1 && d->floats[0]->node->a && !d->floats[0]->outside && inside_app(d->floats[0]->r)); click_desk(ui, r2.cx(), r2.cy()); CHECK(on == 0);
        Rect s = d->floats[0]->node->b->slots[0]; click_desk(ui, s.r() - 12, s.cy()); desktop(ui, 2); CHECK(shut == 0 && d->floats.size() == 1); s = d->floats[0]->node->a->slots[0]; CHECK(s.x == d->floats[0]->r.x + 5); // one group again: it is the window
    });
    test("separate windows: ordinary windows and starting outside", [=] {
        appX = 500; appY = 300; desk = true; int on = 0, v = 0; Rect r, ro;
        Ui ui = [&] {
            mg_window_begin("Host", 0, 0, MG_WINDOW_FILL); mg_dock_begin("d", 0);
            if (mg_dock_panel_begin("Main", "", nullptr, MG_DOCK_CENTER, 0)) mg_dock_panel_end();
            if (mg_dock_panel_begin("Side", "", nullptr, MG_DOCK_OUTSIDE, 0)) { mg_toggle("S", &v); ro = g->last.r; mg_dock_panel_end(); }
            mg_dock_end(); mg_window_end();
            mg_window_begin("Free", 360, 240, 0); mg_content_begin(); mg_toggle("On", &on); r = g->last.r; mg_content_end(); mg_window_end();
        };
        desktop(ui, 30); mg_outside o; CHECK(mg_outside_count() == 1 && mg_outside_get(0, &o) && o.x == 500 + 900 + 16 && !strcmp(o.title, "Side"));
        click_desk(ui, ro.cx(), ro.cy()); CHECK(v == 1);
        Window* w = nullptr; for (auto& q : g->windows) if (q->title == "Free") w = q.get();
        drag_desk(ui, w->r.x + 100, w->r.b() - 12, 100, -60); CHECK(w->outside && mg_outside_count() == 2 && w->r.y < 0);
        click_desk(ui, r.cx(), r.cy()); CHECK(on == 1);
        Rect b = w->r; drag_desk(ui, b.r() - 3, b.b() - 3, b.r() + 97, b.b() - 53); CHECK(fabsf(w->r.w - b.w - 100) < 1 && fabsf(w->r.h - b.h + 50) < 1 && w->outside);
        unsigned id = 0; for (int i = 0; i < 2; i++) if (mg_outside_get(i, &o) && !strcmp(o.title, "Free")) id = o.id;
        mg_outside_close(id); desktop(ui, 2); CHECK(!w->outside && mg_outside_count() == 1); // no close button of its own: back into the app
        drag_desk(ui, w->r.x + 100, w->r.b() - 12, 1300, 500); CHECK(w->outside); drag_desk(ui, w->r.x + 100, w->r.b() - 12, 300, 500); CHECK(!w->outside);
        Ui two = [&] { ui(); mg_window_position(1000, 100); mg_window_begin("Second", 300, 200, 0); mg_window_end(); }; desktop(two, 3); CHECK(mg_outside_count() == 2);
        mg_outside_close(12345); mg_outside_mouse(999); desktop(ui, 2); CHECK(g->mouseSurface == 0); CHECK(!mg_outside_get(-1, &o) && !mg_outside_get(9, &o) && !mg_outside_get(0, nullptr) && !mg_outside_draw_data(9)); mg_outside_render(0);
    });
    for (unsigned seed : {1u, 5u, 8u}) test("separate windows survive random dragging", [=] {
        appX = 500; appY = 300; desk = true; int open[7] = {1, 1, 1, 1, 1, 1, 1}, v = 0, c = 0; const char* names[] = {"A", "B", "C", "D", "E", "F", "G"}; const int side[] = {0, 1, 2, 3, 7, 5, 6}; size_t most = 0; int split = 0, triple = 0;
        Ui ui = [&] { mg_window_begin("Host", 0, 0, MG_WINDOW_FILL); mg_dock_begin("d", 0); for (int i = 0; i < 7; i++) if (mg_dock_panel_begin(names[i], "", &open[i], side[i], 0)) { mg_toggle("t", &v); mg_combo("c", &c, names, 5); mg_dock_panel_end(); } mg_dock_end(); mg_window_end(); mg_window_begin("Free", 300, 200, 0); mg_combo("c", &c, names, 5); mg_window_end(); };
        desktop(ui, 3); std::mt19937 dice(seed); auto rnd = [&](int n) { return (int)(dice() % (unsigned)std::max(1, n)); };
        for (int i = 0; i < 6000; i++) {
            if (rnd(2)) mg_input_mouse((float)rnd(2400) - 600, (float)rnd(1500) - 400); else { Rect r = g->windows[(size_t)rnd((int)g->windows.size())]->r; mg_input_mouse(r.x + rnd((int)r.w), r.y + (rnd(3) ? rnd(30) : rnd((int)r.h))); }
            if (rnd(4) == 0) mg_input_button(0, rnd(3) != 0);
            if (rnd(12) == 0) { // a tab, to anywhere
                std::vector<Rect> tabs; std::function<void(DockNode&)> f = [&](DockNode& n) { if (n.a) { f(*n.a); f(*n.b); } else for (auto& q : n.slots) tabs.push_back(q); };
                Dock& d = *g->dockspaces.begin()->second; f(*d.root); for (auto& q : d.floats) f(*q->node);
                if (tabs.size()) {
                    Rect r = tabs[(size_t)rnd((int)tabs.size())]; float x = (float)rnd(2400) - 600, y = (float)rnd(1500) - 400;
                    if (int k0 = rnd(6); d.floats.size() && rnd(3)) { std::vector<Rect> groups; std::function<void(DockNode&)> h = [&](DockNode& n) { if (n.a) { h(*n.a); h(*n.b); } else if (n.shown) groups.push_back(n.r); }; DockFloat& q = *d.floats[rnd(3) ? 0 : (size_t)rnd((int)d.floats.size())]; h(*q.node); Rect w = k0 == 5 || groups.empty() ? q.r : groups[(size_t)rnd((int)groups.size())]; const int k = k0, sx[] = {-40, 40, 0, 0, 0, 0}, sy[] = {0, 0, -40, 40, 0, 0}; x = w.cx() + sx[k]; y = k < 5 ? w.cy() + 13.6f + sy[k] : w.b() - 24; } // onto a button of a window
                    drag_desk(ui, r.x + 12, r.cy(), x, y);
                }
            }
            if (rnd(60) == 0) { Rect r = g->windows[(size_t)rnd((int)g->windows.size())]->r; drag_desk(ui, r.x + rnd((int)r.w), r.y + 4 + rnd(24), (float)rnd(2400) - 600, (float)rnd(1500) - 400); }
            if (rnd(200) == 0) { appX = (float)rnd(1500); appY = (float)rnd(700); }
            if (rnd(400) == 0) desk = !desk;
            if (rnd(300) == 0) mg_zoom(.6f + rnd(10) * .1f);
            if (rnd(400) == 0) { mg_outside o; if (mg_outside_get(rnd(4), &o)) mg_outside_close(o.id); }
            if (rnd(40) == 0) for (int& q : open) q = 1;
            if (rnd(500) == 0) mg_dock_reset("d");
            desktop(ui); most = std::max(most, g->surfaces.size());
            { // the trees stay whole: every panel once, one center, and all groups inside their window
                Dock& d = *g->dockspaces.begin()->second; std::vector<std::string> all; int centers = 0; bool good = true; Rect in; bool top = true;
                std::function<int(DockNode&)> f = [&](DockNode& n) { if (n.a) { good = good && n.b; return f(*n.a) + f(*n.b); } centers += n.center; good = good && (top || (!n.center && !n.tabs.empty())); for (auto& t : n.tabs) all.push_back(t); if (!top && n.shown && !(n.r.w > 40 && n.r.h > 40)) good = false; return (int)n.shown; };
                f(*d.root); top = false; for (auto& q : d.floats) { int k = f(*q->node); split += q->outside && k == 2; triple += q->outside && k > 2; }
                std::sort(all.begin(), all.end()); if (!good || centers != 1 || std::unique(all.begin(), all.end()) != all.end() || all.size() > 7) { CHECK(!"damaged tree"); return; }
            }
            for (auto& s : g->surfaces) if (!(s.pw > 0 && s.ph > 0 && s.pw < 20000 && s.ph < 20000) || !std::isfinite(s.r.x)) { CHECK(!"bad window"); return; }
            for (size_t a = 0; a < g->surfaces.size(); a++) for (size_t b = 0; b < a; b++) if (g->surfaces[a].id == g->surfaces[b].id) { CHECK(!"two windows with one id"); return; }
        }
        CHECK(most >= 3); CHECK(split > 300 && triple > 100);
    });
    test("docking survives damaged layouts and random dragging", [] {
        const char* names[] = {"A", "B", "C|[(", "D", "E"}; int open[5] = {1, 1, 1, 1, 1}, v = 0;
        Ui ui = [&] { mg_window_begin("Host", 700, 600, 0); mg_dock_begin("d", 0); for (int i = 0; i < 5; i++) if (mg_dock_panel_begin(names[i], "", &open[i], i, 0)) { mg_toggle("t", &v); mg_dock_panel_end(); } mg_dock_end(); mg_window_end(); };
        settle(ui, 5); Dock& d = *g->dockspaces.begin()->second; const std::string plain = d.saved, split = "(h0.2500,[n1|A|A][c0|B|B]){10.0,20.0,400.0,300.0,(v0.5000,[n0|C%7C%5B%28|C%7C%5B%28](h0.4000,[n0|D|D][c0|E|E]))}";
        unsigned seed = 7; auto rnd = [&](int n) { seed = seed * 1664525u + 1013904223u; return (int)((seed >> 8) % (unsigned)n); };
        for (int i = 0; i < 1500; i++) {
            std::string s = i % 2 ? split : plain; for (int k = rnd(4); k >= 0; k--) { size_t p = (size_t)rnd((int)s.size()); if (rnd(2)) s[p] = "()[]{}|,%hvcn0123456789.-e"[rnd(26)]; else s.erase(p, 1 + (size_t)rnd(6)); if (s.empty()) s = "x"; }
            FILE* f = fopen("megui_bad.state", "wb"); fprintf(f, "megui-state 1\nHost/d\ts\t%s\n", s.c_str()); fclose(f); mg_state_load("megui_bad.state"); settle(ui, 2);
            int centers = 0, tabs = 0; std::function<void(DockNode&)> count = [&](DockNode& n) { if (n.a) { count(*n.a); count(*n.b); } else { centers += n.center; tabs += (int)n.tabs.size(); } }; count(*d.root); for (auto& q : d.floats) count(*q->node); if (centers != 1) { CHECK(!"one center"); break; }
        }
        remove("megui_bad.state");
        for (int i = 0; i < 12000; i++) {
            if (rnd(3)) mg_input_mouse((float)rnd(900), (float)rnd(700));
            if (rnd(6) == 0) { std::vector<Rect> all; std::function<void(DockNode&)> f = [&](DockNode& n) { if (n.a) { f(*n.a); f(*n.b); } else for (auto& s : n.slots) all.push_back(s); }; f(*d.root); for (auto& q : d.floats) f(*q->node); if (!all.empty()) { Rect r = all[(size_t)rnd((int)all.size())]; mg_input_mouse(r.x + 8, r.cy()); frame(ui); mg_input_button(0, 1); } }
            if (rnd(5) == 0) mg_input_button(0, 0);
            if (rnd(200) == 0) mg_input_key(256, 1, 0);
            if (rnd(40) == 0) open[rnd(5)] = 1;
            frame(ui);
            for (auto& q : g->out.v) if (!std::isfinite(q.rect[0]) || !std::isfinite(q.rect[2])) { CHECK(!"non-finite geometry"); return; }
        }
        std::vector<std::string> all; std::function<void(DockNode&)> f = [&](DockNode& n) { if (n.a) { CHECK(n.b != nullptr); f(*n.a); f(*n.b); } else for (auto& t : n.tabs) all.push_back(t); }; f(*d.root); for (auto& q : d.floats) f(*q->node);
        std::sort(all.begin(), all.end()); CHECK(std::unique(all.begin(), all.end()) == all.end()); for (auto& n : names) CHECK(std::count(all.begin(), all.end(), n) == 1); // nothing lost, nothing doubled
    });
    test("menus, drag and drop, long lists", [] {
        int picked = 0, got = -1, drops = 0, first = 0, last = 0; Rect file, view, src, dst;
        Ui ui = page([&] {
            mg_row_begin(2); if (mg_menu_begin("File")) { if (mg_menu_item("Open", "folder", "Ctrl+O")) picked = 1; mg_menu_end(); } file = g->last.r;
            if (mg_menu_begin("View")) { if (mg_menu_item("Grid", "", nullptr)) picked = 2; mg_menu_end(); } view = g->last.r; mg_row_end();
            mg_button("Source"); src = g->last.r; mg_drag_source("thing", 42, "Thing"); mg_button("Target"); dst = g->last.r; drops += mg_drop_target("thing", &got); mg_drop_target("other", &got);
            mg_list_begin("l", 100, 1000000, 20, &first, &last); for (int i = first; i < last; i++) { char b[16]; snprintf(b, 16, "%d", i); mg_item(b, 0, 20, nullptr); } mg_list_end();
        });
        settle(ui); CHECK(first == 0 && last >= 5 && last < 12);
        mg_input_mouse(300, 330); for (int i = 0; i < 5; i++) { mg_input_scroll(0, -100); frame(ui); } settle(ui, 90); CHECK(first > 1000 && last - first < 12);
        press(ui, 200, g->windows[0]->r.y + 28); settle(ui, 12); CHECK(g->popups.size() == 1 && g->popups[0]->menu);
        Rect p = g->popups[0]->r; press(ui, p.cx(), p.y + 6 + 15); settle(ui, 3); CHECK(picked == 1 && g->popups.empty());
        mg_input_mouse(src.cx(), src.cy()); frame(ui); mg_input_button(0, 1); frame(ui); mg_input_mouse(dst.cx(), dst.cy()); settle(ui, 3); CHECK(g->dragOn && !drops); mg_input_button(0, 0); frame(ui); CHECK(drops == 1 && got == 42); frame(ui); CHECK(!g->dragOn && drops == 1);
    });
    test("draw data for custom renderers", [] {
        mg_bloom(1, .5f);
        settle(page([] { mg_text("Hello"); mg_progress("P", .5f); }), 3);
        const mg_draw_list* d = mg_draw_data(); int n = 0;
        for (int i = 0; i < d->command_count; i++) { CHECK(d->commands[i].first == n); n += d->commands[i].count; }
        CHECK(n == d->instance_count && n > 10 && d->instance_size == 80 && d->atlas_rows > 0 && d->width == 900 && d->bloom == 1);
        CHECK(mg_draw_data()->atlas_rows == 0); // reported once
        for (int i = 0; i < 6; i++) CHECK(strlen(mg_shader_source(i)) > 100);
        CHECK(!*mg_shader_source(99));
    });
    test("new calls survive misuse", [] {
        frame([] { mg_dock_panel_end(); mg_dock_end(); mg_dock_panel_begin("x", nullptr, nullptr, 9, 9); mg_group_end(); mg_motion_end(); mg_list_end(); mg_menu_end(); mg_item_effect(nullptr, 1); mg_text_effect(nullptr, nullptr, 0); mg_drop_target("x", nullptr); mg_burst(nullptr, 0, 0); mg_effect_register("", nullptr); });
        settle([] { mg_window_begin("W", 400, 400, 0); mg_dock_begin(nullptr, 0); if (mg_dock_panel_begin("P", nullptr, nullptr, 99, -5)) mg_card_begin("C", ""); mg_group_begin(1, 1, -1, 5); mg_list_begin("l", 0, -5, 0, nullptr, nullptr); mg_window_end(); }, 5);
        settle([] { mg_window_begin("W", 400, 400, 0); mg_dock_begin("f", 0); mg_dock_panel_begin("F", nullptr, nullptr, MG_DOCK_FLOAT, 0); mg_dock_panel_begin("F", nullptr, nullptr, 0, 0); mg_window_end(); }, 5);
        int o = 0; CHECK(!mg_embed_init_d3d11(nullptr, nullptr) && g); (void)o;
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
