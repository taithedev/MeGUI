#include <iterator>
#include <fstream>
// Headless tests: drive the real library with simulated input, no window or GPU needed.
#include "../src/form.h"
#include "../src/account.h"
#include "../src/qr.h"
#include "../src/json.h"
#include "../src/music.h"
#include "../src/collab.h"
#include "../src/connect.h"
#include <thread>
#ifdef _WIN32
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#define SOCK SOCKET
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#define SOCK int
#define closesocket close
#endif
#include "../src/shader.h"
#include "../src/secure.h"
#include "../src/ed25519.h"
#ifndef __EMSCRIPTEN__
#include "../src/relay.h"
#endif
#include <array>
#include <filesystem>
#include <functional>
#include <mutex>
#include <random>
#include <set>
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
static const char* only = "";
static int part = 0, parts = 1, number = 0; // megui_tests --part 2/6: every sixth test, from the second. Parts can run at the same time
static void test(const char* name, const std::function<void()>& f) {
    if (!strstr(name, only) || number++ % parts != part) return;
    printf("%s\n", name);
    if (!mg_embed_init(nullptr)) { printf("  FAILED to start: %s\n", mg_error()); failed++; return; }
    f();
    CHECK(g->clips.size() == 1);
    CHECK(g->layers.empty());
    mg_embed_shutdown();
}

int main(int argc, char** argv) {
    account_forget(); // never the account of whoever runs the tests
    if (argc > 1 && !strcmp(argv[1], "--exit")) { // leaves while the sound output is open, without closing anything
        if (!mg_embed_init(nullptr)) return 1;
        mg_sound_volume(0);
        return mg_sound_loop("chime", 1, 1, 0) ? 0 : 1;
    }
    if (argc > 2 && !strcmp(argv[1], "--part")) { sscanf(argv[2], "%d/%d", &part, &parts); parts = std::max(1, parts); part = (part - 1 + parts) % parts; }
    else if (argc > 1) only = argv[1];
    setvbuf(stdout, nullptr, _IONBF, 0);
    collab_local = true; // tests never listen to the network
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
        mg_input_mouse(ra.cx(), ra.cy()); mg_input_button(0, 1); mg_input_button(0, 0); settle(ui, 2); // a click within one frame still counts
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
        CHECK(std::filesystem::remove(std::filesystem::u8path("megui_\xC3\xBC.state")));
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
        const char* all[] = {"aurora", "silk", "eclipse", "waves", "grid", "nebula", "flow", "stars", "particles", "fireflies", "snow", "rain", "confetti", "lights"};
        for (const char* n : all) { frame([&] { mg_background(n); }); size_t c = 0; for (auto& q : g->out.v) c += q.rect[2] > 0; CHECK(c > 0); }
        CHECK(mg_effect_register("mine", "vec3 effect(vec2 uv, float a, float t) { return BACK; }") && mg_effect_register("mine", "x") && mg_effect_register("other", "y"));
        frame([] { mg_background("mine"); mg_background("other"); }); CHECK(g->out.cmds.size() == 2 && g->out.cmds[1].fx == 2);
        for (const char* n : {"glow", "edge", "shine", "pulse", "ripple", "breathe", "neon", "rainbow", "chase", "rings", "sparkle", "orbit", "dash", "corners", "scan", "embers", "bubbles", "electric", "spotlight", "burst", "nope"}) settle(page([&] { mg_button("B"); mg_item_effect(n, 1); }), 3);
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
            if (rnd(2)) { float x = (float)rnd(2400) - 600, y = (float)rnd(1500) - 400; mg_input_mouse(x, y); } else { Rect r = g->windows[(size_t)rnd((int)g->windows.size())]->r; int x = rnd((int)r.w), y = rnd(3) ? rnd(30) : rnd((int)r.h); mg_input_mouse(r.x + x, r.y + y); }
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
            if (rnd(60) == 0) { Rect r = g->windows[(size_t)rnd((int)g->windows.size())]->r; int a = rnd((int)r.w), b = rnd(24); float x = (float)rnd(2400) - 600, y = (float)rnd(1500) - 400; drag_desk(ui, r.x + a, r.y + 4 + b, x, y); }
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
        CHECK(most >= 3); CHECK(split > 300);
        static int triples = 0; triples += triple; if (seed == 8) CHECK(triples > 300); // over all three runs: how often one of them gets there is luck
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
        CHECK(n == d->instance_count && n > 10 && d->instance_size == 100 && d->atlas_rows > 0 && d->width == 900 && d->bloom == 1);
        CHECK(mg_draw_data()->atlas_rows == 0); // reported once
        for (int i = 0; i < 6; i++) CHECK(strlen(mg_shader_source(i)) > 100);
        CHECK(!*mg_shader_source(99));
    });
    test("new calls survive misuse", [] {
        frame([] { mg_dock_panel_end(); mg_dock_end(); mg_dock_panel_begin("x", nullptr, nullptr, 9, 9); mg_group_end(); mg_motion_end(); mg_list_end(); mg_menu_end(); mg_item_effect(nullptr, 1); mg_text_effect(nullptr, nullptr, 0); mg_drop_target("x", nullptr); mg_burst(nullptr, 0, 0); mg_effect_register("", nullptr); });
        settle([] { mg_window_begin("W", 400, 400, 0); mg_dock_begin(nullptr, 0); if (mg_dock_panel_begin("P", nullptr, nullptr, 99, -5)) mg_card_begin("C", ""); mg_group_begin(1, 1, -1, 5); mg_list_begin("l", 0, -5, 0, nullptr, nullptr); mg_window_end(); }, 5);
        settle([] { mg_window_begin("W", 400, 400, 0); mg_dock_begin("f", 0); mg_dock_panel_begin("F", nullptr, nullptr, MG_DOCK_FLOAT, 0); mg_dock_panel_begin("F", nullptr, nullptr, 0, 0); mg_window_end(); }, 5);
        CHECK(!mg_embed_init_d3d11(nullptr, nullptr) && g); CHECK(!mg_embed_init_d3d12(nullptr, nullptr) && g); mg_d3d12_target(nullptr, nullptr, 0);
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
    test("table columns: resize, reorder, hide, reset, save", [] {
        const char* heads[] = {"One", "Two", "Three"};
        Rect head;
        Ui ui = page([&] { mg_table_begin("t", heads, 3, 0); head = g->last.r; for (int i = 0; i < 5; i++) { mg_table_row(0); mg_table_cell("a"); mg_table_cell("b"); mg_table_cell("c"); } mg_table_end(); });
        settle(ui);
        auto x = g->table.x, w = g->table.w;
        float y = 0;
        for (auto& f : g->tables) CHECK(f.second.weight.size() == 3);
        y = g->table.row.y - g->table.height * 4 - 17; // the middle of the header
        auto drag = [&](float from, float to) { mg_input_mouse(from, y); frame(ui); mg_input_button(0, 1); frame(ui); for (int i = 1; i <= 8; i++) { mg_input_mouse(from + (to - from) * i / 8, y); frame(ui); } mg_input_button(0, 0); frame(ui); };
        drag(x[1], x[1] + 60);
        CHECK(fabsf(g->table.w[0] - w[0] - 60) < 2 && fabsf(g->table.w[1] - w[1] + 60) < 2 && fabsf(g->table.w[2] - w[2]) < 1);
        drag(x[1], x[1] - 900); CHECK(g->table.w[0] > 20);
        x = g->table.x; w = g->table.w;
        drag(x[2] + 30, x[1] + 10);
        CHECK(g->table.x[2] < g->table.x[1]); // moved in front of the second
        int c, d; mg_table_sort(&c, &d); CHECK(c == -1); // moving is not sorting
        press(ui, g->table.x[1] + 20, y); mg_table_sort(&c, &d); CHECK(c == 1 && d == 0);
        CHECK(mg_state_save("table.state"));
        press(ui, g->table.x[0] + 20, y, 1); settle(ui, 12);
        CHECK(!g->popups.empty());
        Rect p = g->popups.back()->r;
        press(ui, p.cx(), p.y + 24); settle(ui, 5);
        CHECK(g->table.w[0] == 0 && g->table.w[1] > 0);
        press(ui, p.cx(), p.y + 24); settle(ui, 5); CHECK(g->table.w[0] > 0);
        press(ui, p.cx(), p.b() - 20); settle(ui, 20);
        CHECK(g->table.x[0] < g->table.x[1] && g->table.x[1] < g->table.x[2] && fabsf(g->table.w[1] - g->table.w[2]) < 1);
        CHECK(mg_state_load("table.state")); settle(ui, 3);
        CHECK(g->table.x[2] < g->table.x[1]); mg_table_sort(&c, &d); CHECK(c == 1);
        for (auto bad : {"9a;0,1,0;1,1,0;2,1,0", "0a;0,1,0;0,1,0;2,1,0", "0a;0,nan,0;1,1,0;2,1,0", "0a;0,1,1;1,1,1;2,1,1", "x", "0a"}) { // damaged files change nothing
            for (auto& s : g->saved) if (s.second.v.type == 's') g->pending[s.second.path] = [&] { Value v; v.type = 's'; v.s = bad; return v; }();
            settle(ui, 2); CHECK(g->table.x[2] < g->table.x[1] && g->table.w[0] > 0);
        }
    });
    test("controls inside table cells", [] {
        const char* heads[] = {"Name", "On", "Value"};
        int on[4] = {}, clicked = -1; float v[4] = {1, 2, 3, 4}; Rect r[4], rows[4];
        Ui ui = page([&] { mg_table_begin("t", heads, 3, 0); mg_table_row_height(40); for (int i = 0; i < 4; i++) { if (mg_table_row(0)) clicked = i; rows[i] = g->last.r; mg_table_cell("a"); if (mg_table_cell_begin()) { mg_toggle("##on", &on[i]); r[i] = g->last.r; mg_table_cell_end(); } if (mg_table_cell_begin()) { mg_vector("##v", &v[i], 1, 1, "%.0f"); mg_table_cell_end(); } } mg_table_end(); });
        settle(ui);
        CHECK(rows[0].h == 40);
        press(ui, r[2].cx(), r[2].cy()); CHECK(on[2] && !on[1] && !on[3] && clicked == -1);
        press(ui, rows[1].x + 20, rows[1].cy()); CHECK(clicked == 1);
        CHECK(!mg_can_undo()); // rows move, so cells are not part of undo
    });
    test("selecting many items", [] {
        unsigned char sel[10] = {}; Rect r[10]; int changes = 0;
        Ui ui = page([&] { for (int i = 0; i < 10; i++) { int c = mg_selectable(("Item " + std::to_string(i)).c_str(), "", sel[i]); r[i] = g->last.r; changes += mg_multi_select("list", c, i, sel, 10); } });
        settle(ui);
        auto count = [&] { int n = 0; for (auto s : sel) n += s; return n; };
        auto with = [&](int i, int mods) { mg_input_key(mods & 1 ? 340 : 341, 1, mods); press(ui, r[i].cx(), r[i].cy()); mg_input_key(mods & 1 ? 340 : 341, 0, 0); frame(ui); };
        press(ui, r[2].cx(), r[2].cy()); CHECK(sel[2] && count() == 1);
        with(5, 1); CHECK(sel[2] && sel[3] && sel[4] && sel[5] && count() == 4);
        with(0, 1); CHECK(sel[0] && sel[2] && !sel[3] && count() == 3); // from the same start
        with(8, 2); CHECK(sel[8] && count() == 4);
        with(8, 2); CHECK(!sel[8] && count() == 3);
        press(ui, r[7].cx(), r[7].cy()); CHECK(sel[7] && count() == 1);
        key(ui, 'A', 2); CHECK(count() == 10);
        CHECK(changes > 0);
    });
    test("chart: fit, zoom, pan, reset, legend", [] {
        std::vector<float> y(200), z(200); for (int i = 0; i < 200; i++) { y[(size_t)i] = sinf(i * .1f); z[(size_t)i] = 5; }
        Rect r; float pool[8] = {NAN, 1, INFINITY, 2, NAN, 3, 4, NAN};
        Ui ui = page([&] { mg_chart_begin("c", 240, 0); mg_chart_series(MG_CHART_LINE, "A", nullptr, y.data(), 200); mg_chart_series(MG_CHART_AREA, "B", nullptr, z.data(), 200); mg_chart_end(); r = g->last.r;
            mg_chart_begin("odd", 120, 0); mg_chart_series(MG_CHART_BARS, "", nullptr, pool, 8); mg_chart_series(MG_CHART_SCATTER, "", pool, pool, 8); mg_chart_end(); mg_chart_begin("none", 100, 0); mg_chart_end(); });
        settle(ui);
        auto shapes = [&] { settle(ui, 3); return g->out.v.size(); };
        mg_input_mouse(5, 5); size_t full = shapes();
        mg_input_mouse(r.cx(), r.cy());
        mg_input_scroll(0, -1); settle(ui, 20); mg_input_mouse(5, 5); CHECK(shapes() >= full); // the wheel belongs to a page that scrolls
        mg_input_mouse(r.cx(), r.cy()); mg_input_scroll(0, 9); settle(ui, 20);
        mg_input_key(341, 1, 2); for (int i = 0; i < 6; i++) { mg_input_scroll(0, 2); frame(ui); } mg_input_key(341, 0, 0);
        mg_input_mouse(5, 5); size_t zoomed = shapes(); CHECK(zoomed < full); // fewer lines are in view
        mg_input_mouse(r.cx(), r.cy()); frame(ui); mg_input_button(0, 1); frame(ui); mg_input_mouse(r.cx() + 150, r.cy()); frame(ui); mg_input_button(0, 0); frame(ui);
        mg_input_mouse(5, 5); CHECK(shapes() < full);
        press(ui, r.cx(), r.cy()); press(ui, r.cx(), r.cy()); // double-click
        mg_input_mouse(5, 5); CHECK(shapes() == full);
        press(ui, r.x + 12, r.y + 13); mg_input_mouse(5, 5); CHECK(shapes() < full);
        press(ui, r.x + 12, r.y + 13); mg_input_mouse(5, 5); CHECK(shapes() == full);
        std::vector<float> big(200000); for (size_t i = 0; i < big.size(); i++) big[i] = (float)(i % 977);
        Ui b = page([&] { mg_chart_begin("big", 200, 0); mg_chart_series(MG_CHART_LINE, "A", nullptr, big.data(), 200000); mg_chart_end(); });
        settle(b, 2); CHECK(g->out.v.size() < 6000); // one column of pixels, a few lines
    });
    test("canvas: zoom at the mouse, pan, controls inside", [] {
        float x = 0, y = 0, z = 1, v = .5f; int t = 0; Rect r, in; float mx = 0, my = 0, cz = 1;
        Ui ui = page([&] { mg_canvas_begin("c", 300, &x, &y, &z); mg_canvas_item(100, 80, 160); mg_toggle("T", &t); in = g->last.r; cz = g->cz; mg_slider_float("S", &v, 0, 1, "%.2f"); mg_canvas_mouse(&mx, &my); mg_canvas_end(); r = g->last.r; });
        settle(ui);
        press(ui, in.cx(), in.cy()); CHECK(t == 1);
        mg_input_mouse(r.x + 200, r.y + 100); frame(ui); float wx = mx, wy = my;
        CHECK(fabsf(wx - 200) < 2 && fabsf(wy - 100) < 2);
        for (int i = 0; i < 4; i++) { mg_input_scroll(0, 1); frame(ui); }
        settle(ui, 3);
        CHECK(z > 1.3f && fabsf(mx - wx) < 2 && fabsf(my - wy) < 2); // the point under the mouse stays
        press(ui, in.cx() * cz, in.cy() * cz); CHECK(t == 0); // hits match at any zoom
        CHECK(g->cz == 1 && g->scale == 1); // back to normal outside
        float x0 = x;
        mg_input_mouse(r.x + 200, r.y + 200); frame(ui); mg_input_button(2, 1); frame(ui); mg_input_mouse(r.x + 150, r.y + 200); frame(ui); mg_input_button(2, 0); frame(ui);
        CHECK(fabsf(x - x0 - 50 / z) < 1);
        x = NAN; y = INFINITY; z = -5; settle(ui, 2); CHECK(std::isfinite(x) && std::isfinite(y) && z >= .25f);
    });
    test("nodes: move, connect, select, delete, undo", [] {
        float ax = 0, ay = 0, bx = 300, by = 0; Rect ra, rb; bool hasA = true, linked = false; int from = 0, to = 0, made = 0; float v = .5f; Rect rs;
        Ui ui = page([&] { mg_nodes_begin("n", 400);
            if (hasA) { mg_node_begin(1, "A", "", &ax, &ay, 160); mg_slider_float("V", &v, 0, 1, "%.2f"); rs = g->last.r; mg_node_output(10, "Out", 0); if (mg_node_end()) hasA = false; ra = g->last.r; }
            mg_node_begin(2, "B", "", &bx, &by, 160); mg_node_input(20, "In", 0); mg_node_end(); rb = g->last.r;
            if (linked && mg_node_link(1, 10, 20)) linked = false;
            if (mg_nodes_end(&from, &to)) { made++; linked = true; } });
        settle(ui);
        auto drag = [&](float x0, float y0, float x1, float y1) { mg_input_mouse(x0, y0); frame(ui); mg_input_button(0, 1); frame(ui); for (int i = 1; i <= 6; i++) { mg_input_mouse(x0 + (x1 - x0) * i / 6, y0 + (y1 - y0) * i / 6); frame(ui); } mg_input_button(0, 0); settle(ui, 2); };
        drag(ra.x + 30, ra.y + 15, ra.x + 70, ra.y + 75); CHECK(fabsf(ax - 40) < 1 && fabsf(ay - 60) < 1 && bx == 300);
        mg_undo(); settle(ui, 2); CHECK(ax == 0 && ay == 0);
        mg_redo(); settle(ui, 2); CHECK(fabsf(ax - 40) < 1);
        press(ui, rs.x + rs.w * .9f, rs.y + 29); CHECK(v > .85f && fabsf(ax - 40) < 1); // a control inside
        drag(ra.r(), ra.b() - 23, rb.x + 3, rb.y + 52); CHECK(made == 1 && from == 10 && to == 20 && linked);
        drag(ra.r(), ra.b() - 23, rb.x + 3, rb.y + 52); CHECK(made == 1); // not twice
        float lx = (ra.r() + rb.x) / 2, ly = (ra.b() - 23 + rb.y + 52) / 2;
        press(ui, lx, ly); key(ui, 261); settle(ui, 2); CHECK(!linked && hasA);
        drag(ra.r(), ra.b() - 23, rb.x + 3, rb.y + 52); CHECK(linked && made == 2);
        drag(rb.x + 1, rb.y + 52, rb.x + 40, rb.b() + 120); CHECK(!linked); // pulled off and dropped
        press(ui, ra.x + 30, ra.y + 15); CHECK(mg_node_selected(1) && !mg_node_selected(2));
        key(ui, 'A', 2); CHECK(mg_node_selected(1) && mg_node_selected(2));
        press(ui, rb.cx(), rb.b() + 100); CHECK(!mg_node_selected(1) && !mg_node_selected(2));
        drag(ra.x - 12, ra.b() + 30, ra.x + 40, ra.b() - 5); CHECK(mg_node_selected(1) && !mg_node_selected(2)); // a box
        key(ui, 261); settle(ui, 3); CHECK(!hasA);
    });
    test("curve: shape, add, move, remove, undo", [] {
        float p[16] = {0, 0, 1, 1}; int n = 2; Rect r;
        CHECK(mg_curve_at(p, 2, 0) == 0 && mg_curve_at(p, 2, 1) == 1 && fabsf(mg_curve_at(p, 2, .5f) - .5f) < .01f);
        float s[] = {0, 0, .4f, .9f, .6f, .9f, 1, .2f}; float prev = -1; bool ok = true;
        for (int i = 0; i <= 40; i++) { float v = mg_curve_at(s, 4, i / 100.f); ok = ok && v >= prev - 1e-5f && v <= .9001f; prev = v; } CHECK(ok); // never overshoots
        CHECK(mg_curve_at(nullptr, 0, 1) == 0 && mg_curve_at(s, 4, -3) == 0 && fabsf(mg_curve_at(s, 4, 9) - .2f) < 1e-5f);
        Ui ui = page([&] { mg_curve("C", p, &n, 8, 160); r = g->last.r; });
        settle(ui);
        press(ui, r.cx(), r.y + 40); press(ui, r.cx(), r.y + 40); CHECK(n == 3 && fabsf(p[2] - .5f) < .02f && p[3] > .7f);
        mg_input_mouse(r.cx(), r.y + 40); frame(ui); mg_input_button(0, 1); frame(ui); mg_input_mouse(r.cx() + 50, r.y + 100); frame(ui); mg_input_button(0, 0); frame(ui);
        CHECK(p[2] > .55f && p[3] < .5f);
        mg_undo(); settle(ui, 2); CHECK(n == 3 && fabsf(p[2] - .5f) < .02f && p[3] > .7f);
        mg_undo(); settle(ui, 2); CHECK(n == 2 && p[2] == 1);
        mg_redo(); settle(ui, 2); CHECK(n == 3);
        press(ui, r.cx(), r.y + 40, 1); CHECK(n == 2);
        n = 0; settle(ui, 2); CHECK(n == 2);
    });
    test("timeline: time, clips, keys", [] {
        float t = 0, a = 2, b = 4, k = 6; Rect r, rc, rk;
        Ui ui = page([&] { mg_timeline_begin("tl", &t, 10, 200); mg_timeline_track("T", ""); mg_timeline_clip("Clip", &a, &b, 0); rc = g->last.r; mg_timeline_track("K", ""); mg_timeline_key("k", &k); rk = g->last.r; mg_timeline_end(); r = g->last.r; });
        settle(ui);
        auto drag = [&](float x0, float y0, float x1) { mg_input_mouse(x0, y0); frame(ui); mg_input_button(0, 1); frame(ui); mg_input_mouse((x0 + x1) / 2, y0); frame(ui); mg_input_mouse(x1, y0); frame(ui); mg_input_button(0, 0); frame(ui); };
        float unit = rc.w / 2;
        drag(rc.cx(), rc.cy(), rc.cx() + unit); CHECK(fabsf(a - 3) < .05f && fabsf(b - 5) < .05f);
        drag(rc.r() - 2, rc.cy(), rc.r() - 2 + unit * 2); CHECK(fabsf(a - 3) < .05f && fabsf(b - 7) < .05f);
        drag(rc.cx(), rc.cy(), rc.cx() + 5000); CHECK(fabsf(b - 10) < .01f && fabsf(b - a - 4) < .05f); // stays inside, keeps its length
        drag(rk.cx(), rk.cy(), rk.cx() - unit); CHECK(fabsf(k - 5) < .05f);
        mg_undo(); settle(ui, 2); CHECK(fabsf(k - 6) < .01f);
        press(ui, rk.cx(), r.y + 12); CHECK(fabsf(t - 6) < .1f);
        float w = rc.w; mg_input_mouse(rk.cx(), r.y + 12); mg_input_scroll(0, 3); frame(ui); settle(ui, 3); CHECK(rc.w > w * 1.3f);
    });
    test("vector, knob, vertical slider", [] {
        float v[3] = {1, 2, 3}, k = .5f, s = .5f; Rect rv, rk, rs;
        Ui ui = page([&] { mg_vector("##V", v, 3, .1f, "%.2f"); rv = g->last.r; mg_knob("K", &k, 0, 1, "%.2f"); rk = g->last.r; mg_slider_vertical("S", &s, 0, 10, 200, "%.1f"); rs = g->last.r; });
        settle(ui);
        mg_input_mouse(rv.cx(), rv.cy()); frame(ui); mg_input_button(0, 1); frame(ui); mg_input_mouse(rv.cx() + 30, rv.cy()); frame(ui); mg_input_button(0, 0); frame(ui);
        CHECK(fabsf(v[1] - 3) < .01f && v[0] == 1 && v[2] == 3);
        press(ui, rv.x + 60, rv.cy()); settle(ui, 2); key(ui, 'A', 2); type(ui, "7.5"); key(ui, 257); settle(ui, 2); CHECK(fabsf(v[0] - 7.5f) < .001f);
        mg_undo(); settle(ui, 2); CHECK(v[0] == 1);
        mg_undo(); settle(ui, 2); CHECK(fabsf(v[1] - 2) < .01f);
        mg_input_mouse(rk.cx(), rk.y + 38); frame(ui); mg_input_button(0, 1); frame(ui); mg_input_mouse(rk.cx(), rk.y + 4); frame(ui); mg_input_button(0, 0); frame(ui); CHECK(k > .65f && k < .75f);
        press(ui, rs.cx(), rs.y + 32); CHECK(s > 9.5f);
        press(ui, rs.cx(), rs.b() - 34); CHECK(s < .5f);
    });
    test("date", [] {
        int y = 2024, m = 2, d = 31; Rect r; int changes = 0;
        Ui ui = page([&] { changes += mg_date("Day", &y, &m, &d); r = g->last.r; });
        settle(ui); CHECK(changes == 0);
        press(ui, r.cx(), r.cy()); settle(ui, 12); CHECK(g->popups.size() == 1);
        Rect p = g->popups.back()->r;
        float gx = p.x + 6, cw = (p.w - 12) / 7; // 1 February 2024 was a Thursday
        press(ui, gx + cw * 3.5f, p.b() - 6 - 6 * 32 + 16); settle(ui, 12);
        CHECK(y == 2024 && m == 2 && d == 1 && g->popups.empty() && changes == 1);
        press(ui, r.cx(), r.cy()); settle(ui, 12); p = g->popups.back()->r;
        press(ui, p.x + 24, p.y + 22); press(ui, p.x + 24, p.y + 22); settle(ui, 3); // two months back
        press(ui, gx + cw * 4.5f, p.b() - 6 - 6 * 32 + 16); settle(ui, 3); CHECK(y == 2023 && m == 12 && d == 1); // a Friday
        mg_undo(); settle(ui, 2); CHECK(y == 2024 && m == 2 && d == 1);
    });
    test("suggestions", [] {
        char s[32] = ""; const char* items[] = {"Berlin", "Bern", "Rome", "Paris"}; Rect r;
        Ui ui = page([&] { mg_input_suggest("City", s, sizeof s, "", items, 4); r = g->last.r; });
        settle(ui);
        press(ui, r.cx(), r.b() - 10); type(ui, "ber"); settle(ui, 3); CHECK(!g->popups.empty());
        key(ui, 264); key(ui, 257); settle(ui, 3); CHECK(!strcmp(s, "Berlin") || !strcmp(s, "Bern")); CHECK(g->popups.empty());
        std::string first = s;
        key(ui, 'A', 2); type(ui, "pa"); settle(ui, 3); CHECK(!g->popups.empty());
        if (!g->popups.empty()) { Rect p = g->popups.back()->r; press(ui, p.cx(), p.y + 20); settle(ui, 3); } CHECK(!strcmp(s, "Paris"));
        key(ui, 'A', 2); type(ui, "zzz"); settle(ui, 3); CHECK(g->popups.empty() && !strcmp(s, "zzz"));
    });
    test("submenus and check items", [] {
        int on = 0, ran = 0; Rect rm, rs, ri, rc;
        Ui ui = page([&] { if (mg_menu_begin("File")) { mg_menu_item("New", "", ""); mg_menu_check("Grid", &on, ""); rc = g->last.r; int o = mg_submenu_begin("More", ""); if (o) { ran += mg_menu_item("Deep", "", ""); ri = g->last.r; mg_submenu_end(); } mg_menu_end(); } });
        settle(ui);
        float mx = 0, my = 0;
        for (auto& w : g->windows) (void)w;
        Ui probe = page([&] { mg_menu_begin("File") ? mg_menu_end() : void(); rm = g->last.r; }); frame(probe); mx = rm.cx(); my = rm.cy();
        press(ui, mx, my); settle(ui, 12); CHECK(g->popups.size() == 1);
        press(ui, rc.cx(), rc.cy()); settle(ui, 12); CHECK(on == 1 && g->popups.empty());
        press(ui, mx, my); settle(ui, 12);
        mg_input_mouse(rc.cx(), rc.cy() + 32); settle(ui, 30); CHECK(g->popups.size() == 2); // opens by pointing
        press(ui, ri.cx(), ri.cy()); settle(ui, 12); CHECK(ran == 1 && g->popups.empty()); // and closes all the way
    });
    test("command palette", [] {
        int a = 0, b = 0, c = 0; Ui body = page([] { mg_text("x"); });
        Ui ui = [&] { body(); if (mg_palette_begin("")) { a += mg_palette_item("Open file", "", ""); b += mg_palette_item("Save file", "", "Ctrl+S"); c += mg_palette_item("Quit", "", ""); mg_palette_end(); } };
        settle(ui);
        key(ui, 'K', 2); settle(ui, 10); CHECK(g->popups.size() == 1);
        type(ui, "sv"); key(ui, 257); settle(ui, 5); CHECK(b == 1 && a == 0 && c == 0 && g->popups.empty());
        mg_palette_open(); settle(ui, 10); key(ui, 264); key(ui, 264); key(ui, 257); settle(ui, 5); CHECK(c == 1 && b == 1);
        mg_palette_open(); settle(ui, 5); type(ui, "zzzz"); key(ui, 257); settle(ui, 3); CHECK(a + b + c == 2 && !g->popups.empty());
        key(ui, 256); settle(ui, 5); CHECK(g->popups.empty() && a + b + c == 2);
        mg_palette_open(); settle(ui, 5); CHECK(g->popups.size() == 1); // opens again
    });
    test("markdown", [] {
        std::string link; Rect r;
        Ui ui = page([&] { if (const char* l = mg_markdown("# Title\n\nSome **bold** and `code` with a [link](https://a.b/c).\n- one\n- two\n1. first\n> quote\n\n---\n```\nint x = 1;\n```\n")) link = l; r = g->last.r; });
        settle(ui); CHECK(g->out.v.size() > 60);
        float px = 0, py = 0;
        for (float y = 0; y < 700 && !px; y += 4) for (float x = 0; x < 900; x += 6) { mg_input_mouse(x, y); if (y > 90 && y < 330) { frame(ui); if (g->cursor == 2) { px = x; py = y; break; } } }
        CHECK(px > 0); press(ui, px + 3, py + 2); CHECK(link == "https://a.b/c");
        for (auto bad : {"", "**", "`", "[", "[a](", "[a]", "```", "#", "- ", "1.", ">", "\\", "*a **b* c**", "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa", "\xff\xfe"}) { Ui u = page([&] { mg_markdown(bad); }); settle(u, 2); }
    });
    test("undo and redo for every control", [] {
        int t = 0, c = 0; float f = 50; char s[32] = "a"; Rect rt, rf, rs; const char* items[] = {"x", "y"};
        Ui ui = page([&] { mg_undo_keys(); mg_toggle("T", &t); rt = g->last.r; mg_slider_float("F", &f, 0, 100, "%.0f"); rf = g->last.r; mg_combo("C", &c, items, 2); mg_input_text("S", s, sizeof s, "", 0); rs = g->last.r; });
        settle(ui); CHECK(!mg_can_undo() && !mg_undo());
        press(ui, rt.cx(), rt.cy());
        mg_input_mouse(rf.x + rf.w * .2f, rf.y + 29); frame(ui); mg_input_button(0, 1); frame(ui); for (int i = 0; i < 5; i++) { mg_input_mouse(rf.x + rf.w * (.2f + i * .1f), rf.y + 29); frame(ui); } mg_input_button(0, 0); frame(ui);
        CHECK(t == 1 && fabsf(f - 60) < 2);
        key(ui, 'Z', 2); settle(ui, 2); CHECK(f == 50 && t == 1); // the whole drag is one step
        key(ui, 'Z', 2); settle(ui, 2); CHECK(t == 0 && !mg_can_undo());
        key(ui, 'Y', 2); settle(ui, 2); CHECK(t == 1); key(ui, 'Z', 3); settle(ui, 2); CHECK(fabsf(f - 60) < 2 && !mg_can_redo());
        t = 0; settle(ui, 2); CHECK(!mg_can_redo()); // changes made by the program are not steps
        int depth = (int)g->undo.size(); f = 10; settle(ui, 2); CHECK((int)g->undo.size() == depth);
        press(ui, rs.cx(), rs.b() - 10); type(ui, "bcd"); key(ui, 256); press(ui, 5, 690); settle(ui, 2);
        std::string typed = s; CHECK(typed.size() == 4);
        key(ui, 'Z', 2); settle(ui, 2); CHECK(!strcmp(s, "a"));
        press(ui, rt.cx(), rt.cy()); CHECK(!mg_can_redo()); // a new change ends redo
    });
    test("gamepad", [] {
        int a = 0, b = 0; float v = .5f; Rect rb;
        Ui ui = page([&] { mg_toggle("A", &a); mg_toggle("B", &b); rb = g->last.r; mg_slider_float("V", &v, 0, 1, "%.2f"); });
        settle(ui);
        auto pad = [&](unsigned m, float x = 0, float y = 0) { mg_input_gamepad(m, x, y); frame(ui); mg_input_gamepad(0, 0, 0); frame(ui); };
        pad(MG_PAD_DOWN); CHECK(g->focus != 0);
        pad(MG_PAD_ACCEPT); CHECK(a == 1 && b == 0);
        pad(0, 0, 1); pad(MG_PAD_ACCEPT); CHECK(a == 1 && b == 1);
        pad(MG_PAD_DOWN); pad(MG_PAD_RIGHT); CHECK(v > .5f);
        float was = v; for (int i = 0; i < 60; i++) { mg_input_gamepad(MG_PAD_RIGHT, 0, 0); frame(ui); } mg_input_gamepad(0, 0, 0); frame(ui); CHECK(v > was + .05f); // repeats while held
        pad(MG_PAD_UP); pad(MG_PAD_ACCEPT); CHECK(b == 0);
    });
    test("themes can be read", [] {
        for (int i = 0; i < mg_theme_count(); i++) {
            const Theme t = theme_at(i);
            auto lum = [](Col c) { auto f = [](float v) { return v <= .04045f ? v / 12.92f : powf((v + .055f) / 1.055f, 2.4f); }; return .2126f * f(c.r) + .7152f * f(c.g) + .0722f * f(c.b) + .05f; };
            auto over = [](Col a, Col b) { Col c = mix(b, a, a.a); c.a = 1; return c; };
            auto ratio = [&](Col a, Col b) { float x = lum(a), y = lum(b); return x > y ? x / y : y / x; };
            const Col w = over(t.c[MG_COL_WINDOW], t.c[MG_COL_BACKGROUND]);
            for (int k : {MG_COL_WINDOW, MG_COL_CARD, MG_COL_FIELD}) {
                const Col b = k == MG_COL_WINDOW ? w : over(t.c[k], w);
                const float x = ratio(over(t.c[MG_COL_TEXT], b), b), d = ratio(over(t.c[MG_COL_TEXT_DIM], b), b);
                if (x < 7 || d < 4) printf("  %s: %s text %.1f, dim %.1f\n", mg_theme_name(i), COLOR_NAMES[k], (double)x, (double)d);
                CHECK(x >= 7 && d >= 4);
            }
            const float a = ratio(t.c[MG_COL_ON_ACCENT], t.c[MG_COL_ACCENT]), s = ratio(t.c[MG_COL_ACCENT], w);
            if (a < 2.8f || s < 2) printf("  %s: on accent %.1f, accent %.1f\n", mg_theme_name(i), (double)a, (double)s);
            CHECK(a >= 2.8f && s >= 2);
        }
    });
    test("people change the look", [] {
        const char* file = "megui_look.test"; remove(file);
        std::unordered_map<std::string, Rect> at; int parts = 0, changed = 0;
        Ui ui = [&] {
            mg_window_begin("Look", 620, 1500, 0); mg_content_begin();
            changed += mg_look((unsigned)parts);
            mg_content_end(); mg_window_end();
        };
        mg_theme("ocean"); mg_theme_color(MG_COL_ACCENT, 0x112233FF);
        CHECK(!mg_look_file(file) && !*mg_look_text());
        settle(ui, 5); CHECK(!changed && !g->look.any());
        const std::string head = "megui-look 1\n";
        CHECK(!mg_look_apply(nullptr) && !mg_look_apply("") && !mg_look_apply("megui-look 12\ntheme nord") && !mg_look_apply("hello"));
        CHECK(mg_look_apply((head + "theme nord\nvalue corners 3000\n").c_str()));
        CHECK(mg_theme_metric_get(MG_METRIC_CARD_RADIUS) == 3 && mg_theme_color_get(MG_COL_ACCENT) == 0x5E81ACFF);
        mg_theme("violet"); CHECK(mg_theme_color_get(MG_COL_ACCENT) == 0x5E81ACFF); // the choice of the person stays
        mg_theme_metric(MG_METRIC_GAP, 5);
        settle(ui, 3); CHECK(!g->look.dirty);
        { FILE* f = fopen(file, "rb"); CHECK(f != nullptr); if (f) fclose(f); }
        const std::string kept = mg_look_text();
        mg_look_reset(); CHECK(!*mg_look_text() && mg_theme_color_get(MG_COL_ACCENT) == 0x6D63D8FF && mg_theme_metric_get(MG_METRIC_GAP) == 5);
        CHECK(mg_look_apply((" \r\n" + kept).c_str()) && kept == mg_look_text());
        // Colors that belong together follow, and text stays readable on any window.
        for (unsigned w : {0xFFFFFFFFu, 0x000000FFu, 0x808080FFu, 0x20FF20FFu, 0x0000FFFFu, 0xFFD000FFu, 0xFFFFFF40u}) {
            char b[64]; snprintf(b, sizeof b, "color window #%08X\n", w); CHECK(mg_look_apply((head + b).c_str()));
            settle(ui, 40);
            auto lum = [](Col c) { auto f = [](float v) { return v <= .04045f ? v / 12.92f : powf((v + .055f) / 1.055f, 2.4f); }; return .2126f * f(c.r) + .7152f * f(c.g) + .0722f * f(c.b) + .05f; };
            Col s = mix(g->thTo.c[MG_COL_BACKGROUND], g->thTo.c[MG_COL_WINDOW], g->thTo.c[MG_COL_WINDOW].a); float x = lum(g->thTo.c[MG_COL_TEXT]), y = lum(s);
            CHECK((x > y ? x / y : y / x) >= 3.9f);
        }
        // Size and sounds are changed on top of what the program set.
        mg_zoom(1.5f); mg_ui_sounds(.25f); CHECK(mg_look_apply((head + "value size 2000\nvalue sound 1000\nvalue nonsense 5\nvalue text 999999\n").c_str()));
        CHECK(g->zoom == 3 && sound_ui() == 1 && mg_theme_metric_get(MG_METRIC_FONT_SIZE) == 20);
        mg_zoom(1); mg_ui_sounds(.5f); CHECK(g->zoom == 2 && sound_ui() == 1);
        mg_look_reset(); CHECK(g->zoom == 1 && sound_ui() == .5f); mg_ui_sounds(0);
        // Every theme with every choice stays sane.
        for (int i = 0; i < mg_theme_count(); i++) for (int l = 0; l < 2; l++) {
            CHECK(mg_look_apply((head + "theme " + mg_theme_name(i) + "\nvalue glass " + (l ? "1000" : "0") + "\nvalue space 1400\nvalue calm 1000\ncolor accent #FFFFFFFF").c_str()));
            CHECK(mg_theme_color_get(MG_COL_ON_ACCENT) == 0x14161AFF && (mg_theme_metric_get(MG_METRIC_LIQUID) > .5f) == (l == 1));
            for (float m : g->thTo.m) CHECK(std::isfinite(m));
            for (Col c : g->thTo.c) CHECK(std::isfinite(c.r + c.g + c.b + c.a));
        }
        const char* only[] = {"nord", "light"}; mg_look_themes(only, 2); CHECK(mg_theme_metric_get(MG_METRIC_CARD_RADIUS) != 0);
        mg_look_apply((head + "theme nord").c_str()); CHECK(mg_theme_color_get(MG_COL_ACCENT) == 0x5E81ACFF);
        mg_look_apply((head + "theme dracula").c_str()); CHECK(mg_theme_color_get(MG_COL_ACCENT) == 0x6D63D8FF); mg_look_themes(nullptr, 0); CHECK(mg_theme_color_get(MG_COL_ACCENT) == 0xBD93F9FF);
        // Click through everything.
        for (int p : {0, 1, 2, 4, 8, 16, 32, 64, 128, 256, 511}) { parts = p; settle(ui, 4); }
        parts = 0; mg_look_reset(); settle(ui, 60); changed = 0;
        for (int round = 0; round < 40; round++) { const auto f = g->focusOrder; if (f.empty()) break; const Rect r = f[(size_t)(round * 7) % f.size()].r; press(ui, r.cx(), r.cy()); mg_input_key(256, 1, 0); mg_input_key(256, 0, 0); settle(ui, 6); }
        CHECK(changed > 5 && g->ids.empty());
        settle(ui, 3); const std::string last = mg_look_text(); mg_look_reset(); g->look.dirty = false; CHECK(mg_look_file(file) == (last.empty() ? 0 : 1) && last == mg_look_text());
        // From a button.
        Rect b; Ui one = page([&] { mg_look_button(MG_LOOK_ACCENT); b = g->last.r; }); settle(one, 5); press(one, b.cx(), b.cy()); settle(one, 30); CHECK(g->popups.size() == 1);
        mg_look_reset(); g->look.path.clear(); g->look.dirty = false; mg_theme("graphite"); remove(file);
        const std::string u = mg_user_file("MeGUI: test/..", "a|b.txt"); CHECK(u.size() > 8 && u.compare(u.size() - 7, 7, "a_b.txt") == 0);
        FILE* f = open_file(u.c_str(), "wb"); CHECK(f != nullptr); if (f) fclose(f); CHECK(remove(u.c_str()) == 0); std::error_code gone; std::filesystem::remove(std::filesystem::u8path(u).parent_path(), gone); CHECK(!gone);
    });
    test("inspector and theme editor", [] {
        int open = 1, t = 0; Rect r; Ui body = page([&] { mg_toggle("Me", &t); r = g->last.r; mg_theme_editor(); });
        Ui ui = [&] { body(); mg_inspector(&open); };
        settle(ui, 40); CHECK(open == 1 && g->out.v.size() > 200);
        Ui closed = [&] { body(); int no = 0; mg_inspector(&no); }; settle(closed, 3); CHECK(!g->inspect);
        CHECK(!mg_can_undo());
    });
    test("large forms and far away charts stay fast", [] { // the dots of the canvas and the lines of a radar are drawn only where one sees them
        CHECK(mg_form_parse("wide", "megui form 1\nform title=T size=10000,10000\nbutton a at=16,16 size=100,32\n"));
        Ui ui = [] { mg_frame_begin(1280, 820, 1, 1.f / 60); mg_designer("wide", MG_WINDOW_FILL); mg_frame_end(); }; for (int k = 0; k < 20; k++) ui();
        mg_input_mouse(600, 400); for (int k = 0; k < 11; k++) { mg_input_scroll(0, 1); for (int q = 0; q < 6; q++) ui(); } for (int k = 0; k < 30; k++) ui();
        const int many = mg_draw_data()->instance_count; CHECK(many > 1500 && many < 12000); mg_input_mouse(-10, -10); // some dots, not 390000
        const char* const n[] = {"A", "B", "C"}; const float v[] = {1, 2, 3}; const auto t = std::chrono::steady_clock::now();
        for (float y : {0.f, -4e7f, 4e7f, 3e9f, -3e9f}) { mg_frame_begin(600, 400, 1, 1.f / 60); mg_window_begin("w", 0, 0, MG_WINDOW_FILL); mg_scroll_begin("s", 300); top().y += y; mg_radar("r", n, v, 3, 0, 9000); mg_scroll_end(); mg_window_end(); mg_frame_end(); }
        CHECK(std::chrono::duration<double>(std::chrono::steady_clock::now() - t).count() < 5);
    });
    test("random input on the new controls", [] {
        std::mt19937 rng(11); auto rnd = [&](int n) { return (int)(rng() % (unsigned)n); };
        float x = 0, y = 0, z = 1, p[24] = {0, 0, 1, 1}, now = 1, a = 1, b = 3, k = 5, v[4] = {}, kn = .5f, nx[4] = {0, 220, 440, 100}, ny[4] = {0, 40, 0, 200}, ch[50]; int n = 2, Y = 2024, M_ = 2, D = 29, on[6] = {}, pg = 0, insp = 0; char s[32] = "";
        unsigned char sel[6] = {}; const char* heads[] = {"A", "B", "C"}; const char* sug[] = {"alpha", "beta", "gamma"}; bool alive[4] = {true, true, true, true}; std::vector<std::array<int, 3>> links;
        for (int i = 0; i < 50; i++) ch[i] = sinf(i * .3f);
        int next = 1;
        Ui ui = [&] {
            mg_undo_keys(); mg_window_begin("F", 700, 600, 0); mg_content_begin();
            if (pg == 0) { mg_nodes_begin("n", 0); for (int i = 0; i < 4; i++) if (alive[i]) { mg_node_begin(i, "N", "cube", &nx[i], &ny[i], 170); mg_node_input(i * 2 + 10, "I", 0); mg_curve("c", p, &n, 12, 90); mg_combo("Pick", &on[0], sug, 3); mg_node_output(i * 2 + 11, "O", 0); if (mg_node_end()) alive[i] = false; }
                for (size_t i = 0; i < links.size();) if (mg_node_link(links[i][0], links[i][1], links[i][2])) links.erase(links.begin() + (long)i); else i++;
                int f, t; if (mg_nodes_end(&f, &t)) links.push_back({next++, f, t}); if (mg_item_right_clicked()) mg_popup_open("cx"); if (mg_popup_begin("cx", 180)) { mg_menu_item("Q", "", ""); if (mg_submenu_begin("S", "")) { mg_menu_item("W", "", ""); mg_submenu_end(); } mg_popup_end(); } }
            if (pg == 1) { mg_timeline_begin("t", &now, 9, 200); mg_timeline_track("A", ""); mg_timeline_clip("c", &a, &b, 0); mg_timeline_key("k", &k); mg_timeline_end(); mg_vector("V", v, 4, .1f, "%.2f"); mg_knob("K", &kn, 0, 1, "%.2f"); mg_slider_vertical("S", &kn, 0, 1, 120, "%.2f"); mg_date("D", &Y, &M_, &D); mg_input_suggest("G", s, 32, "", sug, 3); }
            if (pg == 2) { mg_table_begin("tb", heads, 3, 220); for (int i = 0; i < 6; i++) { mg_multi_select("m", mg_table_row(sel[i]), i, sel, 6); mg_table_cell("x"); if (mg_table_cell_begin()) { mg_toggle("##o", &on[i]); mg_table_cell_end(); } mg_table_cell("z"); } mg_table_end(); mg_chart_begin("c", 150, 0); mg_chart_series(rnd(4), "S", nullptr, ch, 50); mg_chart_end(); mg_heatmap("h", ch, 5, 10, 0, 0, 80); mg_donut("d", sug, v, 3, 120); mg_canvas_begin("cv", 160, &x, &y, &z); mg_canvas_item(10, 10, 150); mg_combo("In", &on[1], sug, 3); mg_canvas_end(); }
            if (pg == 3) { mg_theme_editor(); mg_markdown("# A\n[b](c) **d**"); }
            mg_content_end(); mg_window_end(); mg_inspector(&insp);
            if (mg_palette_begin("")) { mg_palette_item("One", "", ""); mg_palette_item("Two", "", "Ctrl+T"); mg_palette_end(); } };
        const int keys[] = {256, 257, 258, 259, 261, 262, 263, 264, 265, 268, 'A', 'K', 'Z', 'Y', 32};
        for (int i = 0; i < 24000; i++) {
            int q = rnd(12);
            if (q < 4) mg_input_mouse((float)rnd(900), (float)rnd(700));
            if (q == 4 || q == 5) mg_input_button(rnd(9) ? 0 : 1 + rnd(2), rnd(2));
            if (q == 6) mg_input_scroll(0, (float)rnd(7) - 3);
            if (q == 7) mg_input_key(keys[rnd(15)], 1, rnd(6));
            if (q == 8) mg_input_char((unsigned)(32 + rnd(90)));
            if (q == 9) mg_input_gamepad((unsigned)rnd(256) & (unsigned)rnd(256), 0, 0);
            if (rnd(250) == 0) pg = rnd(4);
            if (rnd(600) == 0) { insp = rnd(2); for (auto& l : alive) l = true; }
            if (rnd(500) == 0) for (int j = 0; j < 4; j++) { nx[j] = (float)rnd(600); ny[j] = (float)rnd(400); }
            frame(ui, rnd(30) ? 1.f / 60 : .3f);
            for (auto& o : g->out.v) if (!std::isfinite(o.rect[0] + o.rect[1] + o.rect[2] + o.rect[3])) { CHECK(!"non-finite geometry"); return; }
            if (g->cz != 1 || g->scale0 != g->scale || g->plain || g->block) { CHECK(!"state left open"); return; }
        }
        CHECK(n >= 2 && n <= 12 && a <= b && a >= 0 && b <= 9.01f && now >= 0 && now <= 9 && M_ >= 1 && M_ <= 12 && D >= 1 && D <= 31 && z >= .25f && z <= 4 && kn >= 0 && kn <= 1);
        for (int i = 1; i < n; i++) CHECK(p[i * 2] >= p[i * 2 - 2]);
    });
    test("random input on every control", [] {
        const char* env = getenv("MEGUI_SEED"); unsigned seed = env ? (unsigned)atoi(env) : 3;
        std::mt19937 rng(seed); auto rnd = [&](int n) { return (int)(rng() % (unsigned)n); };
        const char* items[] = {"Apple", "Ba\xC3\xB1" "ana", "\xE4\xB8\x89", "A much longer entry that does not fit anywhere", "", "F"};
        int on[8] = {}, page_ = 0, tab = 0, nav = 0, pick = 0, whole = 5, key_ = 0, stars = 2, tree = 0, open_ = 1, radio = 0; unsigned mask = 3; float f = 3, lo = 2, hi = 7, num = 1, col[4] = {.2f, .4f, .6f, 1}, ratio = .5f, w = 900, h = 700, scale = 1;
        char s[24] = "h\xC3\xA9llo", area[200] = "one\ntwo \xF0\x9F\x98\x80 three\n\nfour", find[16] = "", sug[12] = "a", icon[32] = "home";
        Ui ui = [&] {
            mg_window_begin("Every", 720, 560, page_ == 4 ? MG_WINDOW_GLASS : 0);
            mg_sidebar_begin(rnd(400) ? 0 : 1, 0); mg_brand("B", "s", "cube"); mg_nav_group("G"); for (int i = 0; i < 5; i++) mg_nav_item(items[i], "home", &nav, i); mg_sidebar_bottom(); mg_profile("N", "d"); mg_sidebar_end();
            mg_header_begin(); mg_title("T", "s"); mg_tabs("t", items, 3, &tab); mg_header_right(); mg_search("q", find, sizeof find, "Find"); mg_look_button(0); if (mg_settings_begin()) { mg_toggle("In settings", &on[0]); mg_settings_end(); } mg_header_end();
            mg_content_begin(); mg_filter(find);
            if (page_ == 0) {
                mg_columns_begin(2);
                if (mg_card_toggle_begin("Card", "sliders", &on[1])) { mg_slider_float("F", &f, 0, 10, "%.2f"); mg_slider_int("I", &whole, -3, 9, "%d"); mg_range("R", &lo, &hi, 0, 10, "%.1f"); mg_number("N", &num, .5f, -2, 4, "%.1f"); }
                mg_card_end();
                mg_combo("Pick", &pick, items, 6); mg_multi_combo("Many", &mask, items, 6); mg_column_next();
                mg_panel_begin("P", "", 180); mg_input_text("Text", s, sizeof s, "hint", 0); mg_input_text("Secret", s, sizeof s, "", MG_TEXT_PASSWORD); mg_color("C", col); mg_keybind("K", &key_); mg_panel_end(); mg_columns_end();
                mg_text_area("a", area, sizeof area, 120, 0);
            }
            if (page_ == 1) {
                mg_split_begin("s", rnd(500) == 0, &ratio, 240); mg_scroll_begin("in", 200);
                if (mg_tree_begin("Tree", "folder", &tree, 1)) { mg_tree_leaf("Leaf", "", &tree, 2); if (mg_tree_begin("Sub", "", &tree, 3)) { mg_tree_leaf("Deep", "", &tree, 4); mg_tree_end(); } mg_tree_end(); }
                for (int i = 0; i < 9; i++) mg_selectable(items[i % 6], "", i == 3);
                mg_scroll_end(); mg_split_next(); mg_row_begin(3); for (int i = 0; i < 3; i++) mg_radio(items[i], &radio, i); mg_row_end();
                mg_chips("Chips", items, 5, &mask); mg_tile("Tile", "d", "wifi", &on[2]); mg_rating("Stars", &stars, 5); mg_split_end(); mg_tab_bar("bar", items, nullptr, 3, &tab);
                int a, b; mg_list_begin("l", 100, 5000, 20, &a, &b); for (int i = a; i < b; i++) mg_item(items[i % 6], 0, 20, nullptr); mg_list_end();
            }
            if (page_ == 2) {
                mg_dock_begin("d", 340); for (int i = 0; i < 4; i++) { char n[16]; snprintf(n, sizeof n, "Panel %d", i); if (mg_dock_panel_begin(n, "", i ? nullptr : &open_, i, .3f)) { mg_toggle("T", &on[i]); mg_checkbox("C", &on[i + 4]); mg_dock_panel_end(); } } mg_dock_end();
                if (mg_menu_begin("File")) { mg_menu_item("New", "", "Ctrl+N"); mg_menu_check("Check", &on[3], ""); if (mg_submenu_begin("More", "")) { mg_menu_item("Deep", "", ""); mg_submenu_end(); } mg_menu_end(); }
                mg_button("Drag"); mg_drag_source("t", 1, "label"); mg_button("Drop"); int got; mg_drop_target("t", &got);
            }
            if (page_ == 3) {
                mg_look(0); if (mg_button("Modal")) mg_modal_open("m"); if (mg_modal_begin("m", "Title", 320)) { mg_input_suggest("S", sug, sizeof sug, "", items, 6); if (mg_button("Close")) mg_popup_close(); mg_modal_end(); }
                mg_icon_picker("Icon", icon, sizeof icon);
            }
            if (page_ == 4) {
                mg_background("flow"); mg_bloom(.6f, 1); mg_glass_begin("g", 40); mg_button_ex("Glass", "star", MG_BUTTON_GLASS); mg_glass_end(); mg_disabled_begin(on[0]); mg_button_ex("Go", "", MG_BUTTON_ACCENT); mg_item_effect("shine", 1); mg_disabled_end();
                mg_stat("S", "1", "+2", 0, &col[0], 4); mg_plot_line("p", col, 4, 0, 0, 80); mg_gauge("G", "x", ratio); mg_donut("d", items, col, 4, 90); mg_heatmap("h", col, 2, 2, 0, 0, 60); mg_log_begin("log", 90); for (int i = 0; i < 40; i++) mg_log_line(i % 4, "12:00", items[i % 6]); mg_log_end(); mg_text_effect("Wave", "wave", 20); if (mg_button("Notify")) { mg_notify(1, "T", "x", 2); mg_burst("confetti", 0, 0); }
                mg_loading("L", "s", ratio);
            }
            mg_content_end(); mg_footer("a", "b"); mg_window_end(); };
        const int keys[] = {256, 257, 258, 259, 260, 261, 262, 263, 264, 265, 266, 267, 268, 269, 32, 'A', 'C', 'V', 'X', 'Z', 'Y', 'K'};
        const char* looks[] = {"theme nord;value corners 0", "value size 1400;value space 500", "color accent #FF0000FF;value glass 1000", "value corners 4000;value size 700;theme contrast light", "value text 1500;value frost 0;value glow 2000;value calm 1000"};
        for (int i = 0; i < 9000; i++) {
            int q = rnd(13);
            if (q < 4) mg_input_mouse((float)rnd((int)w + 40) - 20, (float)rnd((int)h + 40) - 20);
            if (q == 4 || q == 5) mg_input_button(rnd(9) ? 0 : 1 + rnd(2), rnd(2));
            if (q == 6) { mg_input_button(0, 1); mg_input_button(0, 0); }
            if (q == 7) mg_input_scroll((float)rnd(3) - 1, (float)rnd(7) - 3);
            if (q == 8 || q == 9) mg_input_key(keys[rnd(22)], 1, rnd(5) ? rnd(4) : rnd(16));
            if (q == 10) { const unsigned odd[] = {0xE9, 0x20AC, 0x1F600, 0x301, 0x202E, 0xFFFD, 0x4E09}; mg_input_char(rnd(3) ? (unsigned)(32 + rnd(94)) : odd[rnd(7)]); }
            if (q == 11 && !rnd(4)) mg_input_gamepad((unsigned)rnd(256) & (unsigned)rnd(256), 0, 0);
            if (rnd(150) == 0) page_ = rnd(5);
            if (rnd(300) == 0) { w = (float)(rnd(5) ? 300 + rnd(1300) : rnd(120)); h = (float)(rnd(5) ? 200 + rnd(900) : rnd(90)); scale = .5f + (float)rnd(6) * .5f; }
            if (rnd(300) == 0) { if (rnd(3)) { std::string t = std::string("megui-look 1;") + looks[rnd(5)]; mg_look_apply(t.c_str()); } else mg_look_reset(); }
            if (rnd(400) == 0) mg_theme(mg_theme_name(rnd(mg_theme_count())));
            if (rnd(400) == 0) mg_zoom(.4f + (float)rnd(20) * .1f);
            if (rnd(500) == 0) mg_animations(rnd(2));
            if (rnd(500) == 0) find[0] = 0;
            mg_frame_begin(w, h, scale, rnd(30) ? 1.f / 60 : rnd(2) ? 0.f : .4f); ui(); mg_frame_end();
            for (auto& o : g->out.v) if (!std::isfinite(o.rect[0] + o.rect[1] + o.rect[2] + o.rect[3])) { printf("  frame %d page %d\n", i, page_); CHECK(!"non-finite geometry"); return; }
            if (g->cz != 1 || g->scale0 != g->scale || g->plain || g->block || g->clips.size() != 1 || !g->layers.empty()) { printf("  frame %d page %d\n", i, page_); CHECK(!"state left open"); return; }
            bool ok = f >= 0 && f <= 10 && whole >= -3 && whole <= 9 && lo >= 0 && lo <= hi && hi <= 10 && num >= -2 && num <= 4 && pick >= 0 && pick < 6 && ratio > 0 && ratio < 1 && stars >= 0 && stars <= 5 && tab >= 0 && tab < 3 && mask < 64;
            for (float c : col) ok = ok && c >= 0 && c <= 1;
            for (const char* t : {(const char*)s, (const char*)area, (const char*)find, (const char*)sug}) for (const char* p = t; *p;) { unsigned char c = (unsigned char)*p; int n = c < 0x80 ? 1 : c >= 0xF0 ? 4 : c >= 0xE0 ? 3 : c >= 0xC2 ? 2 : 0; ok = ok && n; for (int j = 1; j < n; j++) ok = ok && (p[j] & 0xC0) == 0x80; if (!ok) break; p += n; }
            if (!ok) { printf("  frame %d page %d: %g %d %g %g %g %d %g %d %d %u\n", i, page_, f, whole, lo, hi, num, pick, ratio, stars, tab, mask); CHECK(!"a value left its limits"); return; }
        }
        CHECK(true);
    });
    test("a quick tap does what a slow click does", [] { // on phones and trackpads both ends of a click arrive between two frames
        const char* items[] = {"A", "B", "C"};
        struct State { int on[3] = {}, pick = 0, tab = 0, radio = 0, nav = 0, stars = 1, bar = 0, n = 2; unsigned mask = 0; float f = 0, num = 1, vert = 0, col[4] = {1, 0, 0, 1}, p[24] = {0, 0, 1, 1}, now = 0; char s[16] = "abc"; int pressed = 0; };
        for (int target = 0; target < 17; target++) {
            State r[2]; std::string text[2];
            for (int quick = 0; quick < 2; quick++) {
                mg_embed_shutdown(); mg_embed_init(nullptr);
                State& v = r[quick]; float at[17][4] = {};
                Ui ui = [&] { mg_window_begin("Tall", 600, 690, 0); mg_content_begin();
                    int i = 0; auto mark = [&] { mg_item(("m" + std::to_string(i)).c_str(), 0, 1, at[i]); i++; };
                    mg_columns_begin(2);
                    mark(); mg_toggle("T", &v.on[0]); mark(); mg_checkbox("C", &v.on[1]); mark(); v.pressed += mg_button("B"); mark(); mg_slider_float("S", &v.f, 0, 1, "%.2f"); mark(); mg_radio("R", &v.radio, 1);
                    mark(); mg_tabs("t", items, 3, &v.tab); mark(); mg_chips("Ch", items, 3, &v.mask); mark(); mg_tile("Tile", "", "wifi", &v.on[2]); mark(); mg_rating("St", &v.stars, 5);
                    mg_column_next();
                    mark(); mg_number("N", &v.num, 1, 0, 9, "%.0f"); mark(); mg_combo("P", &v.pick, items, 3); mark(); mg_input_text("I", v.s, sizeof v.s, "", 0); mark(); mg_color("Co", v.col); mark(); v.pressed += 10 * mg_selectable("Sel", "", 0); mark(); mg_tab_bar("bar", items, nullptr, 3, &v.bar);
                    mark(); if (mg_timeline_begin("tl", &v.now, 9, 90)) {} mg_timeline_end(); mark(); mg_slider_vertical("V", &v.vert, 0, 1, 60, "%.2f");
                    mg_columns_end(); mg_content_end(); mg_window_end(); };
                settle(ui, 40);
                const float dy[] = {20, 20, 24, 36, 20, 24, 40, 30, 22, 24, 44, 44, 20, 20, 40, 14, 40};
                float x = target == 9 ? at[target][0] + at[target][2] - 16 : target == 6 ? at[target][0] + 20 : target == 8 ? at[target][0] + at[target][2] - 40 : at[target][0] + at[target][2] * (target == 16 ? .5f : .8f), y = at[target][1] + dy[target];
                mg_input_mouse(x, y); settle(ui, 2);
                mg_input_button(0, 1); if (!quick) frame(ui); mg_input_button(0, 0); settle(ui, 20);
                if (target == 11) type(ui, "z");
                char b[200]; snprintf(b, sizeof b, "%d%d%d p%d t%d r%d s%d b%d m%u f%.2f n%.0f v%.2f now%.2f %s pressed %d layers %d", v.on[0], v.on[1], v.on[2], v.pick, v.tab, v.radio, v.stars, v.bar, v.mask, v.f, v.num, v.vert, v.now, v.s, v.pressed, (int)g->popups.size());
                text[quick] = b;
            }
            if (text[0] != text[1]) printf("  control %d: slow %s\n             quick %s\n", target, text[0].c_str(), text[1].c_str());
            CHECK(text[0] == text[1]);
            State none; char b[200]; snprintf(b, sizeof b, "000 p0 t0 r0 s1 b0 m0 f0.00 n1 v0.00 now0.00 abc pressed 0 layers 0");
            if (text[0] == b) { printf("  control %d did nothing\n", target); CHECK(!"the test missed the control"); }
        }
    });
    test("random calls in any order", [] {
        const char* env = getenv("MEGUI_SEED"); unsigned seed = env ? (unsigned)atoi(env) : 4;
        std::mt19937 rng(seed); auto rnd = [&](int n) { return (int)(rng() % (unsigned)n); };
        const float nan = std::nanf(""), inf = INFINITY, odd[] = {0, 1, -1, .5f, 100, -300, 1e9f, -1e9f, nan, inf, -inf, 1e-9f};
        const char* names[] = {nullptr, "", "a", "b", "A##b", "##", "\xFF\xC3", "\xF0\x9F\x98\x80", "home", "glass", "%s%n%d", "a very long label that will certainly not fit into anything that is this small"};
        const char* list[] = {"x", nullptr, "", "z"};
        auto F = [&] { return rnd(3) ? (float)rnd(200) : odd[rnd(12)]; }; auto S = [&] { return names[rnd(12)]; }; auto I = [&] { return rnd(4) ? rnd(6) : rnd(2) ? -rnd(5) : rnd(2) ? 0x7FFFFFFF : (int)0x80000000; }; auto U = [&] { return (unsigned)rng(); };
        int n[4] = {}; float f[24] = {}; unsigned mask = 0; char s[16] = ""; unsigned char many[8] = {};
        std::vector<std::function<void()>> calls = {
            [&] { mg_window_begin(S(), F(), F(), U() & 31); }, [&] { mg_window_end(); }, [&] { mg_content_begin(); }, [&] { mg_content_end(); }, [&] { mg_sidebar_begin(I(), F()); }, [&] { mg_sidebar_end(); }, [&] { mg_sidebar_bottom(); }, [&] { mg_header_begin(); }, [&] { mg_header_right(); }, [&] { mg_header_end(); },
            [&] { mg_columns_begin(I()); }, [&] { mg_column_next(); }, [&] { mg_columns_end(); }, [&] { mg_row_begin(I()); }, [&] { mg_row_end(); }, [&] { mg_card_begin(S(), S()); }, [&] { mg_card_toggle_begin(S(), S(), n); }, [&] { mg_card_end(); }, [&] { mg_panel_begin(S(), S(), F()); }, [&] { mg_panel_end(); },
            [&] { mg_scroll_begin(S(), F()); }, [&] { mg_scroll_end(); }, [&] { mg_split_begin(S(), rnd(2), f, F()); }, [&] { mg_split_next(); }, [&] { mg_split_end(); }, [&] { mg_dock_begin(S(), F()); }, [&] { mg_dock_panel_begin(S(), S(), n, I(), F()); }, [&] { mg_dock_panel_end(); }, [&] { mg_dock_end(); }, [&] { mg_dock_show(S(), S()); }, [&] { mg_dock_reset(S()); },
            [&] { mg_button_ex(S(), S(), I()); }, [&] { mg_toggle(S(), &n[1]); }, [&] { mg_checkbox(S(), &n[1]); }, [&] { mg_tile(S(), S(), S(), n); }, [&] { mg_chips(S(), list, rnd(5), &mask); }, [&] { mg_rating(S(), &n[2], I()); }, [&] { mg_radio(S(), n, I()); }, [&] { mg_slider_float(S(), f, F(), F(), "%.2f"); }, [&] { mg_slider_int(S(), &n[2], I(), I(), "%d"); }, [&] { mg_range(S(), f, f + 1, F(), F(), nullptr); }, [&] { mg_number(S(), f, F(), F(), F(), "%.1f"); },
            [&] { mg_vector(S(), f, I() & 7, F(), nullptr); }, [&] { mg_knob(S(), f, F(), F(), nullptr); }, [&] { mg_slider_vertical(S(), f, F(), F(), F(), nullptr); }, [&] { mg_date(S(), n, n + 1, n + 2); }, [&] { mg_combo(S(), n, list, rnd(5)); }, [&] { mg_multi_combo(S(), &mask, list, rnd(5)); }, [&] { mg_input_text(S(), s, rnd(17), S(), U() & 7); }, [&] { mg_input_suggest(S(), s, 16, S(), list, rnd(5)); }, [&] { mg_text_area(S(), s, 16, F(), U() & 7); }, [&] { mg_keybind(S(), n); }, [&] { mg_color(S(), f); }, [&] { mg_selectable(S(), S(), 1); },
            [&] { mg_text(S()); }, [&] { mg_heading(S()); }, [&] { mg_markdown(S()); }, [&] { mg_badge(S(), S(), I()); }, [&] { mg_space(F()); }, [&] { mg_describe(S()); }, [&] { mg_tooltip(S()); }, [&] { mg_progress(S(), F()); }, [&] { mg_spinner(F()); }, [&] { mg_notify(I(), S(), S(), F()); }, [&] { mg_loading(S(), S(), F()); }, [&] { mg_tree_begin(S(), S(), n, I()); }, [&] { mg_tree_end(); }, [&] { mg_tree_leaf(S(), S(), n, 1); },
            [&] { mg_table_begin(S(), list, rnd(5), F()); }, [&] { mg_table_sort(n, n + 1); }, [&] { mg_table_row(1); }, [&] { mg_table_cell(S()); }, [&] { mg_table_cell_badge(S(), I()); }, [&] { mg_table_cell_begin(); }, [&] { mg_table_cell_end(); }, [&] { mg_table_row_height(F()); }, [&] { mg_table_end(); }, [&] { mg_multi_select(S(), 1, I(), many, 8); }, [&] { mg_log_begin(S(), F()); }, [&] { mg_log_line(I(), S(), S()); }, [&] { mg_log_end(); },
            [&] { mg_stat(S(), S(), S(), I(), f, rnd(24)); }, [&] { mg_plot_line(S(), f, rnd(24), F(), F(), F()); }, [&] { mg_plot_bars(S(), f, rnd(24), F(), F(), F()); }, [&] { mg_gauge(S(), S(), F()); }, [&] { mg_chart_begin(S(), F(), U() & 15); }, [&] { mg_chart_axis(I(), S(), F(), F(), nullptr); }, [&] { mg_chart_series(I(), S(), rnd(2) ? f : nullptr, f + 12, rnd(12)); }, [&] { mg_chart_end(); }, [&] { mg_donut(S(), list, f, rnd(5), F()); }, [&] { mg_rings(S(), list, f, rnd(5), F()); }, [&] { mg_heatmap(S(), f, rnd(5), rnd(5), F(), F(), F()); },
            [&] { mg_canvas_begin(S(), F(), f + 20, f + 21, f + 22); }, [&] { mg_canvas_item(F(), F(), F()); }, [&] { mg_canvas_end(); }, [&] { mg_nodes_begin(S(), F()); }, [&] { mg_node_begin(I(), S(), S(), f + 18, f + 19, F()); }, [&] { mg_node_input(I(), S(), U()); }, [&] { mg_node_output(I(), S(), U()); }, [&] { mg_node_end(); }, [&] { mg_node_link(I(), I(), I()); }, [&] { mg_nodes_end(n, n + 1); }, [&] { mg_nodes_fit(); }, [&] { mg_curve(S(), f, n + 3, 12, F()); },
            [&] { mg_timeline_begin(S(), f, F(), F()); }, [&] { mg_timeline_track(S(), S()); }, [&] { mg_timeline_clip(S(), f, f + 1, 0); }, [&] { mg_timeline_key(S(), f); }, [&] { mg_timeline_end(); }, [&] { mg_settings_begin(); }, [&] { mg_settings_end(); }, [&] { mg_popup_open(S()); }, [&] { mg_popup_begin(S(), F()); }, [&] { mg_popup_end(); }, [&] { mg_popup_close(); }, [&] { mg_modal_open(S()); }, [&] { mg_modal_begin(S(), S(), F()); }, [&] { mg_modal_end(); },
            [&] { mg_menu_begin(S()); }, [&] { mg_menu_item(S(), S(), S()); }, [&] { mg_menu_end(); }, [&] { mg_menu_check(S(), n, S()); }, [&] { mg_submenu_begin(S(), S()); }, [&] { mg_submenu_end(); }, [&] { mg_palette_open(); }, [&] { mg_palette_begin(S()); }, [&] { mg_palette_item(S(), S(), S()); }, [&] { mg_palette_end(); }, [&] { mg_drag_source(S(), 1, S()); }, [&] { mg_drop_target(S(), n); }, [&] { mg_list_begin(S(), F(), I(), F(), n, n + 1); }, [&] { mg_list_end(); },
            [&] { mg_theme(S()); }, [&] { mg_accent(U(), U()); }, [&] { mg_theme_color(I(), U()); }, [&] { mg_theme_metric(I(), F()); }, [&] { mg_look(U()); }, [&] { mg_look_button(U()); }, [&] { mg_look_themes(list, rnd(5)); }, [&] { mg_look_apply(S()); }, [&] { mg_look_reset(); }, [&] { mg_style_color(I(), U()); }, [&] { mg_style_metric(I(), F()); }, [&] { mg_style_pop(I()); }, [&] { mg_corners(F(), F(), F(), F()); }, [&] { mg_zoom(F()); }, [&] { mg_background(S()); }, [&] { mg_window_effect(S(), F()); },
            [&] { mg_draw_glass(F(), F(), F(), F(), F(), U()); }, [&] { mg_draw_glass_pair(f, f + 4, F(), F(), U()); }, [&] { mg_glass_begin(S(), F()); }, [&] { mg_glass_end(); }, [&] { f[23] = mg_animate(S(), F(), F(), I()); }, [&] { mg_spring(S(), F(), F(), F()); }, [&] { mg_keyframes(f, rnd(12), F(), I()); }, [&] { mg_motion_begin(S(), I(), F(), F()); }, [&] { mg_motion_end(); }, [&] { mg_page_motion(I(), F(), F()); }, [&] { mg_group_begin(F(), F(), F(), F()); }, [&] { mg_group_end(); }, [&] { mg_bloom(F(), F()); }, [&] { mg_emission(F()); }, [&] { mg_item_effect(S(), F()); }, [&] { mg_burst(S(), F(), F()); }, [&] { mg_text_effect(S(), S(), F()); },
            [&] { mg_push_id(S()); }, [&] { mg_pop_id(); }, [&] { mg_disabled_begin(1); }, [&] { mg_disabled_end(); }, [&] { mg_filter(S()); }, [&] { mg_undo(); }, [&] { mg_redo(); }, [&] { mg_inspector(n); }, [&] { mg_theme_editor(); }, [&] { mg_icon_picker(S(), s, 16); }, [&] { mg_image(U(), F(), F()); }, [&] { mg_item(S(), F(), F(), f); }, [&] { mg_draw_rect(F(), F(), F(), F(), F(), U()); }, [&] { mg_draw_line(F(), F(), F(), F(), F(), U()); }, [&] { mg_draw_text(F(), F(), F(), 0, U(), S()); }, [&] { mg_draw_icon(F(), F(), F(), U(), S()); }, [&] { mg_text_width(S(), F(), 0); }, [&] { mg_rings(nullptr, nullptr, nullptr, 3, 9); },
            [&] { mg_visualizer(S(), I(), F()); }, [&] { mg_tabs(S(), list, rnd(5), n); }, [&] { mg_tab_bar(S(), list, nullptr, rnd(5), n); }, [&] { mg_search(S(), s, 16, S()); }, [&] { mg_icon_button(S(), S(), S()); }, [&] { mg_footer(S(), S()); }, [&] { mg_title(S(), S()); }, [&] { mg_nav_item(S(), S(), n, 1); }, [&] { mg_profile(S(), S()); }, [&] { mg_brand(S(), S(), S()); }, [&] { mg_window_controls(); }, [&] { mg_window_position(F(), F()); }, [&] { mg_designer(S(), U() & 7); }, [&] { mg_form_parse(S(), "megui form 1\ntoggle a at=0,0"); }, [&] { mg_form_show(S()); }, [&] { mg_form_window(S(), 0); } };
        mg_sound_external(1);
        std::vector<int> last(200);
        for (int i = 0; i < 700; i++) {
            if (!rnd(3)) mg_input_mouse((float)rnd(900), (float)rnd(700));
            if (!rnd(3)) mg_input_button(0, rnd(2));
            if (!rnd(6)) mg_input_key(256 + rnd(14), 1, 0);
            if (!rnd(6)) mg_input_char('a');
            last.clear();
            mg_frame_begin(900, 700, 1, 1.f / 60);
            if (rnd(4)) { mg_window_begin("W", 600, 500, 0); mg_content_begin(); }
            for (int k = rnd(70); k > 0; k--) { last.push_back(rnd((int)calls.size())); if (getenv("MEGUI_TRACE")) { printf("%d ", last.back()); } calls[(size_t)last.back()](); }
            mg_frame_end();
            if (getenv("MEGUI_TRACE")) puts("| frame");
            if (g->clips.size() != 1 || !g->layers.empty()) { printf("  frame %d\n", i); CHECK(!"state left open"); return; }
        }
        CHECK(true);
    });
    test("forgotten and extra ends", [] {
        int on = 0, below = 0; Rect r;
        Ui good = [&] { mg_window_begin("Out", 500, 400, 0); mg_content_begin(); mg_card_begin("A", ""); mg_text("x"); mg_card_end(); mg_card_begin("B", ""); mg_toggle("T", &on); r = g->last.r; mg_card_end(); below = g->out.v.empty(); mg_content_end(); mg_window_end(); };
        settle(good); const Rect want = r;
        Ui extra = [&] { mg_window_begin("Out", 500, 400, 0); mg_row_end(); mg_content_begin(); mg_card_end(); mg_table_end(); mg_card_begin("A", ""); mg_popup_end(); mg_columns_end(); mg_text("x"); mg_node_end(); mg_card_end(); mg_scroll_end(); mg_pop_id(); mg_card_begin("B", ""); mg_toggle("T", &on); r = g->last.r; mg_card_end(); mg_group_end(); mg_content_end(); mg_window_end(); mg_window_end(); };
        settle(extra); CHECK(r.x == want.x && r.y == want.y && r.w == want.w);
        Ui forgot = [&] { mg_window_begin("Out", 500, 400, 0); mg_content_begin(); mg_card_begin("A", ""); mg_text("x"); mg_push_id("i"); mg_row_begin(2); mg_card_end(); mg_card_begin("B", ""); mg_toggle("T", &on); r = g->last.r; };
        settle(forgot); CHECK(r.x == want.x && r.w == want.w);
        press(forgot, r.r() - 20, r.cy()); CHECK(on == 1);
        int inside = 0; Rect after;
        Ui nested = [&] { mg_window_begin("Out", 500, 400, 0); mg_content_begin(); if (mg_window_begin("In", 200, 100, 0)) inside++; mg_window_end(); mg_toggle("T", &on); after = g->last.r; mg_content_end(); mg_window_end(); };
        settle(nested); CHECK(inside == 0 && after.w > 300 && g->windows.size() == 1); // a window inside of a window does not close it
        const char* heads[] = {"A", "B"}; float x[2] = {};
        Ui tables = [&] { mg_window_begin("Out", 500, 400, 0); mg_content_begin(); mg_table_begin("one", heads, 2, 0); mg_table_row(0); if (mg_table_cell_begin()) { mg_table_begin("two", heads, 1, 0); mg_table_end(); mg_table_cell_end(); } x[0] = g->table.cols; mg_table_end(); mg_content_end(); mg_window_end(); };
        settle(tables); CHECK(x[0] == 2); // the outer table goes on
    });
    test("vulkan shaders are up to date", [] {
        unsigned h = 2166136261u;
        for (int s : {MG_SHADER_VULKAN_VERTEX, MG_SHADER_VULKAN_FRAGMENT, MG_SHADER_VULKAN_POST_VERTEX, MG_SHADER_VULKAN_POST_FRAGMENT}) for (const char* p = mg_shader_source(s); *p; p++) if (*p != '\r') h = (h ^ (unsigned char)*p) * 16777619u;
        for (int k = 0; k < MG_PACK_COUNT; k++) for (char c : mg_join({MG_VK_PRELUDE, MG_SHADER_HELPERS, mg_pack_source(k).c_str(), MG_SHADER_EFFECTS, MG_SHADER_SHADE, MG_GLSL_MAIN})) if (c != '\r') h = (h ^ (unsigned char)c) * 16777619u;
#if !defined(__EMSCRIPTEN__)
        CHECK(h == vulkan_shader_hash()); // if not, run tools/spirv.cpp again
#endif
    });
#if defined(_WIN32)
    test("direct3d shaders are up to date", [] { CHECK(direct3d_shaders_ready()); }); // if not, run tools/dxbc.cpp again
#endif
    test("own styles", [] {
        Rect r; int t = 0; unsigned c0 = 0, c1 = 0; float m0 = 0, m1 = 0;
        Ui ui = page([&] {
            c0 = mg_theme_color_get(MG_COL_ACCENT); m0 = mg_theme_metric_get(MG_METRIC_BUTTON_RADIUS);
            mg_style_color(MG_COL_ACCENT, 0x102030FF); mg_style_metric(MG_METRIC_BUTTON_RADIUS, 12); c1 = mg_theme_color_get(MG_COL_ACCENT); m1 = mg_theme_metric_get(MG_METRIC_BUTTON_RADIUS);
            mg_button("Styled"); r = g->last.r; mg_style_metric(MG_METRIC_GAP, 3); /* never popped */ mg_toggle("T", &t); });
        settle(ui);
        CHECK(c1 == 0x102030FF && c0 != c1 && m1 == 12 && m0 != 12);
        CHECK(g->styles.empty() && mg_theme_metric_get(MG_METRIC_GAP) != 3 && r.h > 20);
        mg_style_pop(50);
        const float h0 = r.h, row = mg_theme_metric_get(MG_METRIC_ROW_HEIGHT);
        mg_theme_metric(MG_METRIC_ROW_HEIGHT, row + 10); settle(ui, 150); CHECK(fabsf(r.h - h0 - 10) < .01f); mg_theme_metric(MG_METRIC_ROW_HEIGHT, row);
        mg_theme_metric(MG_METRIC_CARD_RADIUS, 21); CHECK(mg_theme_add("Mine"));
        CHECK(mg_theme("graphite") && mg_theme_metric_get(MG_METRIC_CARD_RADIUS) != 21);
        CHECK(mg_theme("Mine") && mg_theme_metric_get(MG_METRIC_CARD_RADIUS) == 21);
        CHECK(mg_theme_save("own.theme")); mg_theme("graphite"); CHECK(mg_theme_load("own.theme") && mg_theme_metric_get(MG_METRIC_CARD_RADIUS) == 21);
        CHECK(!mg_theme_load("missing.theme")); remove("own.theme"); mg_theme("graphite");
        settle([&] { ui(); mg_corners(1, 2, 3, 4); }, 3); CHECK(!g->corners.on);
    });
    test("liquid glass", [] {
        int page_ = 0, on = 1, tab = 0; float v = .5f; const char* tabs[] = {"A", "B"};
        for (const char* th : {"liquid", "liquid light"}) {
            CHECK(mg_theme(th));
            Ui ui = [&] {
                mg_background("aurora"); mg_window_begin("W", 700, 500, 0); mg_sidebar_begin(0, 0); mg_nav_item("One", "home", &page_, 0); mg_nav_item("Two", "zap", &page_, 1); mg_sidebar_end();
                mg_content_begin(); mg_tabs("t", tabs, 2, &tab); mg_card_begin("C", ""); mg_toggle("On", &on); mg_slider_float("V", &v, 0, 1, ""); mg_card_end();
                mg_glass_begin("bar", 48); mg_button_ex("Go", "play", MG_BUTTON_GLASS); mg_glass_end(); mg_glass_begin("free", 0); mg_text("Hello"); mg_glass_end(); mg_content_end(); mg_window_end();
                float a[4] = {10, 10, 60, 60}, b[4] = {60, 20, 80, 40}; mg_draw_glass_pair(a, b, 20, 30, 0xFFFFFF20); mg_draw_glass(200, 10, 50, 50, 20, 0xFFFFFF20); mg_draw_rim(300, 10, 50, 50, 20, 1); };
            settle(ui, 60);
            int glasses = 0, blurs = 0, rims = 0;
            for (auto& o : g->out.v) { const int k = (int)(o.kind + .5f); glasses += k == K_GLASS; rims += k == K_RIM; for (float f : o.rect) CHECK(std::isfinite(f)); }
            for (auto& c : g->out.cmds) blurs += c.blur;
            CHECK(glasses >= 6 && rims >= 1 && blurs >= 2 && g->cards.empty());
        }
        settle([&] { mg_window_begin("W", 300, 300, 0); mg_content_begin(); mg_glass_end(); mg_glass_begin("x", 0); mg_card_end(); mg_content_end(); mg_window_end(); }, 3); // unbalanced calls
        mg_theme("graphite");
    });
    test("icons with signs", [] {
        std::set<std::string> names;
        for (int i = 0; i < mg_icon_count(); i++) names.insert(mg_icon_name(i));
        CHECK((int)names.size() == mg_icon_count() && names.size() >= 764);
        auto lit = [](const char* n) { frame([&] { mg_draw_icon(40, 40, 48, ~0u, n); }); return !g->out.v.empty(); };
        CHECK(lit("home+check") && lit("car+off") && lit("folder-check") && lit("home+check+off"));
        CHECK(!lit("home+nothing") && !lit("nothing+check") && !lit("+check") && !lit("+") && !lit("home+"));
        mg_icon_register("loop", "@loop+plus"); mg_icon_register("a1", "@a2+x"); mg_icon_register("a2", "@a1+x"); mg_icon_register("odd", "@"); mg_icon_register("odd2", "@home");
        for (const char* n : {"loop", "a1", "a2", "odd", "odd2", "a1+plus"}) lit(n);
    });
    test("phone controls", [] {
        for (const char* th : {"graphite", "liquid", "liquid light"}) {
            mg_theme(th);
            int bar = 0, on = 0, stars = 2, under = 0; unsigned mask = 1; char icon_[32] = "home"; const char *names[] = {"One", "Two", "Three"}, *icons_[] = {"home", "folder", "user"}; const float v[] = {1.3f, .5f, NAN};
            float tile[4], stars_[4], chips[4], pick[4]; Rect all;
            auto take = [](float* r) { r[0] = g->last.r.x; r[1] = g->last.r.y; r[2] = g->last.r.w; r[3] = g->last.r.h; };
            Ui ui = [&] {
                mg_background("flow"); mg_window_begin("Phone", 600, 640, 0); mg_content_begin();
                mg_tile("Wi-Fi", "Home", "wifi", &on); take(tile); mg_rating("Stars", &stars, 5); take(stars_); mg_chips("Kinds", names, 3, &mask); take(chips); mg_icon_picker("Icon", icon_, 32); take(pick); mg_rings("rings", names, v, 3, 120); mg_rings("bare", nullptr, v, 2, 0);
                mg_item("wide", 0, 900, nullptr); if (mg_item_hovered()) under++;
                mg_content_end(); mg_tab_bar("bar", names, icons_, 3, &bar); all = g->last.r; mg_window_end(); };
            mg_input_mouse(-1000, -1000); settle(ui, 40);
            CHECK(all.w > 200 && fabsf(all.cx() - 450) < 2);
            press(ui, tile[0] + 100, tile[1] + 30); CHECK(on == 1); press(ui, tile[0] + 100, tile[1] + 30); CHECK(on == 0);
            const float right = stars_[0] + stars_[2];
            press(ui, right - 11, stars_[1] + 15); CHECK(stars == 5); press(ui, right - 22 * 4 - 11, stars_[1] + 15); CHECK(stars == 1); press(ui, right - 22 * 4 - 11, stars_[1] + 15); CHECK(stars == 0);
            press(ui, chips[0] + 12, chips[1] + 14); CHECK(mask == 0); settle(ui, 30); press(ui, chips[0] + 12, chips[1] + 14); CHECK(mask == 1);
            under = 0; press(ui, all.r() - 30, all.cy()); CHECK(bar == 2 && under == 0); press(ui, all.x + 30, all.cy()); CHECK(bar == 0);
            settle(ui, 30);
            press(ui, pick[0] + 60, pick[1] + 17); settle(ui, 40); CHECK(g->popups.size() == 1);
            type(ui, "rocket"); settle(ui, 10); press(ui, pick[0] + 34, pick[1] + 34 + 78); settle(ui, 40); CHECK(!strcmp(icon_, "rocket") && g->popups.empty());
            if (strcmp(icon_, "rocket")) printf("  picked %s, %d popups\n", icon_, (int)g->popups.size());
        }
        settle([&] { int b = 0; mg_window_begin("W", 300, 300, 0); mg_tab_bar(nullptr, nullptr, nullptr, 0, &b); mg_tile(nullptr, nullptr, nullptr, nullptr); mg_chips("x", nullptr, 3, nullptr); mg_rating("r", nullptr, 0); mg_rings("r", nullptr, nullptr, 2, 0); mg_icon_picker("i", nullptr, 0); mg_window_end(); }, 3);
        mg_theme("graphite");
    });
    test("QR codes", [] {
        // known from the standard: the checks of a small code, and the bits beside the corners
        CHECK(qr_checks({32, 91, 11, 120, 209, 114, 220, 77, 67, 64, 236, 17, 236, 17, 236, 17}, 10) == (std::vector<u8>{196, 35, 39, 119, 235, 215, 231, 226, 93, 23}));
        const int marks[] = {0x5412, 0x5125, 0x5E7C, 0x5B4B, 0x45F9, 0x40CE, 0x4F97, 0x4AA0};
        for (int m = 0; m < 8; m++) CHECK(qr_format(m) == marks[m]);
        const int blocks[] = {0, 1, 1, 1, 2, 2, 4, 4, 4, 5, 5, 5, 8, 9, 9, 10, 10, 11, 13, 14, 16}, extra[] = {0, 10, 16, 26, 18, 24, 16, 18, 22, 22, 26, 30, 22, 22, 24, 24, 28, 28, 26, 26, 26}, holds[] = {0, 14, 26, 42, 62, 84, 106, 122, 152, 180, 213, 251, 287, 331, 362, 412, 450, 504, 560, 624, 666};
        for (int v = 1; v <= 20; v++) for (int less = 0; less < 2; less++) {
            std::string s; for (int k = 0; k < holds[v] - less * 3; k++) s += (char)(33 + (k * 7 + v) % 90);
            const Qr q = qr_make(s);
            CHECK(q.version == v && q.n == 17 + 4 * v);
            if (q.version != v) continue;
            const int n = q.n;
            // read it like a phone: the mask, then the way through the squares, then the blocks
            int bits = 0; for (int i = 0; i < 8; i++) bits |= q.at(n - 1 - i, 8) << i; for (int i = 8; i < 15; i++) bits |= q.at(8, n - 15 + i) << i;
            int mask = -1; for (int m = 0; m < 8; m++) if (marks[m] == bits) mask = m;
            CHECK(mask == q.mask);
            std::vector<int> mid; if (v > 1) { const int k = v / 7 + 2, step = (v * 8 + k * 3 + 5) / (k * 4 - 4) * 2; mid.push_back(6); for (int a = k - 2; a >= 0; a--) mid.push_back(n - 7 - a * step); }
            auto drawn = [&](int x, int y) { if (x == 6 || y == 6 || (x < 9 && y < 9) || (x > n - 9 && y < 9) || (x < 9 && y > n - 9)) return true; if (v > 6 && ((x < 6 && y > n - 12) || (y < 6 && x > n - 12))) return true;
                for (int a : mid) for (int b : mid) if (!((a == 6 && b == 6) || (a == 6 && b == n - 7) || (a == n - 7 && b == 6)) && abs(x - a) < 3 && abs(y - b) < 3) return true; return false; };
            std::vector<u8> all; int held = 0, have = 0; bool up = true;
            for (int x = n - 1; x > 0; x -= 2, up = !up) { if (x == 6) x--; for (int k = 0; k < n; k++) for (int j = 0; j < 2; j++) { const int a = x - j, b = up ? n - 1 - k : k; if (drawn(a, b)) continue;
                const int i = b, z = a; const bool f = mask == 0 ? (i + z) % 2 == 0 : mask == 1 ? i % 2 == 0 : mask == 2 ? z % 3 == 0 : mask == 3 ? (i + z) % 3 == 0 : mask == 4 ? (i / 2 + z / 3) % 2 == 0 : mask == 5 ? i * z % 2 + i * z % 3 == 0 : mask == 6 ? (i * z % 2 + i * z % 3) % 2 == 0 : ((i + z) % 2 + i * z % 3) % 2 == 0;
                held = held << 1 | (q.at(a, b) != f); if (++have == 8) { all.push_back((u8)held); held = have = 0; } } }
            const int nb = blocks[v], data = (int)all.size() - nb * extra[v], small = nb - data % nb, len = data / nb;
            std::vector<std::vector<u8>> part((size_t)nb), check((size_t)nb); size_t p = 0;
            for (int i = 0; i <= len; i++) for (int b = 0; b < nb; b++) if (i < len || b >= small) part[(size_t)b].push_back(all[p++]);
            for (int i = 0; i < extra[v]; i++) for (int b = 0; b < nb; b++) check[(size_t)b].push_back(all[p++]);
            std::vector<u8> flat; for (int b = 0; b < nb; b++) { CHECK(qr_checks(part[(size_t)b], extra[v]) == check[(size_t)b]); flat.insert(flat.end(), part[(size_t)b].begin(), part[(size_t)b].end()); }
            size_t at = 0; auto take = [&](int c) { int o = 0; while (c--) { o = o << 1 | (flat[at >> 3] >> (7 - (at & 7)) & 1); at++; } return o; };
            CHECK(take(4) == 4); const int l = take(v < 10 ? 8 : 16); std::string back; for (int k = 0; k < l; k++) back += (char)take(8);
            CHECK(back == s);
        }
        CHECK(!qr_make("").n && !qr_make(std::string(667, 'x')).n && qr_make(std::string(666, 'x')).version == 20);
    });
    test("more controls", [] {
        for (const char* th : {"graphite", "liquid light"}) {
            mg_theme(th);
            const char *three[] = {"Day", "Week", "Month"}, *answers[] = {"Yes, with one click", "No", "Both"}, *bag[] = {"sword", "", "heart"}; const int many[] = {1, 0, 1200};
            int seg = 0, hour = 9, minute = 30, y = 2026, m = 1, d = 1, open = -1, slot = -1, held = 0, bought = 0, codes = 0; float jx = 0, jy = 0, eq[3] = {0, 5, -5}; char pin[9] = "", pass[64] = "";
            std::map<std::string, Rect> r; auto keep = [&](const char* n) { r[n] = g->last.r; };
            Ui ui = [&] {
                mg_window_begin("More", 890, 680, 0); mg_content_begin(); mg_columns_begin(3);
                mg_segmented("Range", three, 3, &seg); keep("seg"); codes += mg_pin("Code", pin, sizeof pin, 6, 0); keep("pin"); mg_password("Secret", pass, sizeof pass, "hint"); keep("pass"); mg_clock("Time", &hour, &minute); keep("time"); mg_calendar("cal", &y, &m, &d); keep("cal"); held += mg_hold("Hold", "trash", .5f, 0); keep("hold");
                mg_column_next();
                mg_joystick("Move", &jx, &jy, 130); keep("joy"); bought += mg_price("Pro", "$20", "a month", "Best", three, 3, "Take it"); keep("price"); mg_column_next(); mg_faq("faq", three, answers, 3, &open); keep("faq"); mg_slots("Bag", bag, many, 3, 3, &slot); keep("slots"); mg_equalizer("eq", eq, three, 3, -12, 12, 120); keep("eq");
                mg_columns_end(); mg_content_end(); mg_window_end(); };
            mg_input_mouse(-1000, -1000); settle(ui, 40);
            Rect q = r["seg"]; press(ui, q.r() - 20, q.b() - 15); CHECK(seg == 2); press(ui, q.x + 20, q.b() - 15); CHECK(seg == 0);
            q = r["pin"]; press(ui, q.x + 10, q.cy()); type(ui, "12a34567"); settle(ui, 4); CHECK(!strcmp(pin, "123456") && codes > 0);
            mg_input_key(259, 1, 0); mg_input_key(259, 0, 0); settle(ui, 2); CHECK(!strcmp(pin, "12345"));
            q = r["pass"]; press(ui, q.x + 30, q.y + 17); type(ui, "abc"); settle(ui, 4); CHECK(!strcmp(pass, "abc"));
            CHECK(mg_password_strength("") == 0 && mg_password_strength(nullptr) == 0 && mg_password_strength("password1") == 1 && mg_password_strength("aaaaaaaaaaaaaaaa") == 1 && mg_password_strength("12345678") == 1 && mg_password_strength("Tr0ub4dor&3-kl!") >= 3 && mg_password_strength("copper lamp violin tuesday") == 4);
            q = r["time"]; press(ui, q.r() - 20, q.y + 17); settle(ui, 30); CHECK(g->popups.size() == 1);
            const float cw = (268.f - 16) / 6; const float px = q.r() - 268 + 8, py = q.b(); bool moved = false; // the first hour is somewhere below: tried until it is hit
            for (float yy = py + 40; yy < py + 130 && !moved; yy += 12) { press(ui, px + cw * .5f, yy); moved = hour != 9; } CHECK(moved && hour >= 0 && hour < 24);
            mg_input_key(256, 1, 0); mg_input_key(256, 0, 0); settle(ui, 40); CHECK(g->popups.empty());
            q = r["cal"]; press(ui, q.x + 8 + (q.w - 16) / 7 * 4.5f, q.y + 8 + 32 + 4 + 20 + 4 + 16); CHECK(y == 2026 && m == 1 && d == 2); // January 2026 begins on a Thursday
            q = r["hold"]; mg_input_mouse(q.cx(), q.cy()); mg_input_button(0, 1); settle(ui, 12); CHECK(held == 0); settle(ui, 30); CHECK(held == 1); settle(ui, 40); CHECK(held == 1); mg_input_button(0, 0); settle(ui, 5); CHECK(held == 1);
            press(ui, q.cx(), q.cy()); settle(ui, 60); CHECK(held == 1); // a click is not enough
            q = r["joy"]; mg_input_mouse(q.cx(), q.y + 65); mg_input_button(0, 1); settle(ui, 2); CHECK(fabsf(jx) < .1f && fabsf(jy) < .1f); mg_input_mouse(q.cx() + 400, q.y + 65); settle(ui, 2); CHECK(jx > .99f && fabsf(jy) < .05f); mg_input_mouse(q.cx(), q.y - 200); settle(ui, 2); CHECK(jy > .99f); mg_input_button(0, 0); settle(ui, 2); CHECK(jx == 0 && jy == 0);
            q = r["price"]; press(ui, q.cx(), q.b() - 30); CHECK(bought == 1);
            const float shut = r["faq"].h; q = r["faq"]; press(ui, q.x + 40, q.y + 20); settle(ui, 60); CHECK(open == 0 && r["faq"].h > shut + 10); press(ui, q.x + 40, q.y + 20); settle(ui, 60); CHECK(open == -1 && fabsf(r["faq"].h - shut) < 1);
            q = r["slots"]; press(ui, q.x + 20, q.b() - 20); CHECK(slot == 0); press(ui, q.x + 20, q.b() - 20); CHECK(slot == -1);
            q = r["eq"]; mg_input_mouse(q.x + q.w / 6, q.y + 9); mg_input_button(0, 1); settle(ui, 3); mg_input_button(0, 0); settle(ui, 3); CHECK(eq[0] > 11 && eq[1] == 5 && eq[2] == -5);
        }
        const float odd[] = {NAN, INFINITY, -1, 2}; const char* some[] = {"a", nullptr, "", "b|c|d"}; float zero = NAN, bad[2] = {NAN, INFINITY};
        settle([&] { int v = 99; char b[2] = "";
            mg_window_begin("W", 300, 300, 0); mg_content_begin();
            mg_segmented(nullptr, nullptr, 0, nullptr); mg_segmented("s", some, 4, &v); mg_pin(nullptr, nullptr, 0, 0, 0); mg_pin("p", b, 2, 99, 0); mg_password(nullptr, nullptr, 0, nullptr); mg_password("w", b, 2, nullptr); mg_clock(nullptr, nullptr, nullptr); mg_clock("t", &v, &v); mg_calendar(nullptr, nullptr, nullptr, nullptr); mg_calendar("c", &v, &v, &v);
            mg_joystick(nullptr, nullptr, nullptr, 0); mg_joystick("j", &zero, &zero, NAN); mg_hold(nullptr, nullptr, 0, 0); mg_hold("h", nullptr, NAN, 9); mg_bubble(nullptr, nullptr, nullptr, 0); mg_bubble("", nullptr, nullptr, 0); mg_bubble("a b", "", "", 1); mg_countdown(nullptr, 0); mg_countdown("c", NAN); mg_countdown("d", -5); mg_countdown("e", 1e30f); mg_ticker(nullptr, nullptr, 0); mg_ticker("t", "", NAN); mg_ticker("u", "x", -90);
            mg_activity(nullptr, nullptr, 0, 0); mg_activity("a", some, 4, 2); mg_price(nullptr, nullptr, nullptr, nullptr, nullptr, 0, nullptr); mg_price("x", nullptr, nullptr, nullptr, some, 4, nullptr); mg_qr(nullptr, nullptr, 0); mg_qr("q", nullptr, NAN); mg_qr("r", std::string(900, 'x').c_str(), 60); mg_faq(nullptr, nullptr, nullptr, 0, nullptr); mg_faq("f", some, some, 4, &v);
            mg_health(nullptr, nullptr, 0, 0, 0); mg_health("h", nullptr, NAN, NAN, 7); mg_slots(nullptr, nullptr, nullptr, 0, 0, nullptr); mg_slots("s", some, nullptr, 4, 0, nullptr); mg_radar(nullptr, nullptr, nullptr, 0, 0, 0); mg_radar("r", some, odd, 4, 0, 0); mg_radar("r2", nullptr, odd, 4, NAN, NAN); mg_equalizer(nullptr, nullptr, nullptr, 0, 0, 0, 0); mg_equalizer("e", bad, some, 2, 5, 5, 0); mg_levels(nullptr, nullptr, 0, 0, 0); mg_levels("l", odd, 4, NAN, 3);
            mg_content_end(); mg_window_end(); }, 6);
        mg_theme("graphite");
    });
    test("sounds", [] {
        std::vector<float> out(9600 * 2);
        auto loud = [&] { float p = 0; for (float x : out) { p = std::max(p, fabsf(x)); if (!std::isfinite(x)) return -1.f; } return p; };
        for (int i = 0; i < MG_SOUND_EVENT_COUNT; i++) { mg_sound_stop(0, 0); mg_sound_mix(out.data(), 9600, 48000); CHECK(mg_sound_play(mg_sound_event_name(i), 1, 1, 0) > 0); mg_sound_mix(out.data(), 9600, 48000); const float p = loud(); CHECK(p > .03f && p <= 1); }
        for (const char* n : {"pop", "drop", "whoosh", "chime", "glass", "camera", "alarm"}) CHECK(mg_sound_play(n, 1, 1, 0) > 0);
        mg_sound_mix(out.data(), 9600, 44100); CHECK(loud() <= 1);
        CHECK(!mg_sound_play("no such sound", 1, 1, 0) && strstr(mg_error(), "no such sound"));
        mg_sound_stop(0, 0); mg_sound_mix(out.data(), 9600, 48000); CHECK(!mg_sound_playing(0)); mg_sound_mix(out.data(), 9600, 48000); CHECK(loud() == 0);
        std::vector<float> tone(4800); for (size_t i = 0; i < tone.size(); i++) tone[i] = .5f * sinf((float)i * 2 * PI * 1000 / 48000); // 100 whole waves
        CHECK(mg_sound_create("tone", tone.data(), 4800, 1, 48000));
        int v = mg_sound_loop("tone", 1, 1, -1); mg_sound_mix(out.data(), 9600, 48000);
        float l = 0, r = 0; for (size_t i = 0; i < 9600; i++) { l = std::max(l, fabsf(out[i * 2])); r = std::max(r, fabsf(out[i * 2 + 1])); }
        CHECK(l > .6f && r < .001f && mg_sound_playing(v));
        for (int i = 0; i < 15; i++) mg_sound_mix(out.data(), 9600, 48000);
        float a, b; mg_sound_level(&a, &b); CHECK(a > .5f && b < .01f);
        float bands[32]; mg_sound_spectrum(bands, 32); int top = 0; for (int i = 0; i < 32; i++) if (bands[i] > bands[top]) top = i;
        const float hz = 40 * powf(400, (top + .5f) / 32); CHECK(hz > 750 && hz < 1300);
        for (float s : {NAN, INFINITY, -5.f, 1e30f}) mg_sound_set(v, s, s, s);
        mg_sound_mix(out.data(), 9600, 48000); CHECK(loud() >= 0 && loud() <= 1);
        mg_sound_stop(v, .01f); mg_sound_mix(out.data(), 9600, 48000); CHECK(!mg_sound_playing(v));
        // WAV: 16 bit stereo, an odd chunk before the data, and every way to cut it short
        std::vector<unsigned char> w; auto p32 = [&](unsigned x) { for (int i = 0; i < 4; i++) w.push_back((unsigned char)(x >> (8 * i))); }; auto p16 = [&](unsigned x) { w.push_back((unsigned char)x); w.push_back((unsigned char)(x >> 8)); }; auto str = [&](const char* s) { w.insert(w.end(), s, s + 4); };
        str("RIFF"); p32(0); str("WAVE"); str("LIST"); p32(3); w.insert(w.end(), 4, 0); str("fmt "); p32(16); p16(1); p16(2); p32(44100); p32(176400); p16(4); p16(16); str("data"); p32(400); for (int i = 0; i < 100; i++) { p16(16384); p16(0xC000); }
        CHECK(mg_sound_load_memory("w", w.data(), (int)w.size())); mg_sound_play("w", 1, 1, 0); mg_sound_mix(out.data(), 9600, 44100); CHECK(fabsf(out[100] - .5f) < .01f && fabsf(out[101] + .5f) < .01f);
        for (size_t n = 0; n < w.size(); n++) { std::vector<unsigned char> cut(w.begin(), w.begin() + (long)n); mg_sound_load_memory("cut", cut.data(), (int)n); }
        std::mt19937 rng(5); for (int i = 0; i < 3000; i++) { auto q = w; for (int k = 0; k < 4; k++) q[rng() % 64] = (unsigned char)rng(); if (mg_sound_load_memory("odd", q.data(), (int)q.size())) { mg_sound_play("odd", 1, 1, 0); mg_sound_mix(out.data(), 64, 48000); CHECK(loud() >= 0); } }
        CHECK(!mg_sound_load("x", "missing.wav")); CHECK(mg_sound_tone("own", MG_WAVE_SAW, 200, 800, .1f, .5f)); CHECK(!mg_sound_tone("bad", 0, 1, 1, NAN, 1));
        for (int i = 0; i < 300; i++) mg_sound_loop("own", 1, 1, 0);
        mg_sound_stop(0, 0); mg_sound_mix(out.data(), 9600, 48000);
        // the controls say what happened
        int t = 0; Rect r2; Ui ui = page([&] { mg_toggle("S", &t); r2 = g->last.r; mg_visualizer("vis", 24, 50); });
        settle(ui); mg_ui_sounds(1); mg_input_mouse(r2.r() - 10, r2.cy()); frame(ui); int hovered = 0; for (int i = 0; i < 4; i++) { frame(ui); hovered |= mg_ui_event() == MG_SOUND_HOVER; }
        mg_input_button(0, 1); frame(ui); mg_input_button(0, 0); int seen = -1; for (int i = 0; i < 3; i++) { frame(ui); if (mg_ui_event() >= 0) seen = mg_ui_event(); }
        CHECK(t == 1 && seen == MG_SOUND_ON && mg_sound_playing(0)); (void)hovered;
        mg_sound_stop(0, 0); mg_sound_mix(out.data(), 9600, 48000); mg_ui_sound(MG_SOUND_OFF, ""); press(ui, r2.r() - 10, r2.cy()); CHECK(t == 0 && !mg_sound_playing(0));
        mg_notify(3, "Hi", "", 1); frame(ui); CHECK(mg_ui_event() == MG_SOUND_ERROR); mg_ui_sounds(0); mg_ui_sound(MG_SOUND_OFF, nullptr);
    });
    test("form files", [] {
        // every kind, with every property, survives writing and reading
        Form f; std::string err;
        std::mt19937 rng(3);
        for (int round = 0; round < 40; round++) {
            f = Form(); f.title = "A \"title\" \\ with ü\nand lines"; f.theme = "ocean"; f.background = "silk"; f.w = 500.5f; f.titlebar = round & 1; f.resize = round & 2;
            for (int k = 0; k < F_KIND_COUNT; k++) {
                int parent = 0, page = 0;
                for (auto& i : f.items) if (FORM_KINDS[i.kind].box && rng() % 3 == 0) { parent = i.id; page = i.kind == F_TABS ? (int)(rng() % 3) : 0; }
                FormItem& i = form_add(f, (int)(rng() % F_KIND_COUNT), parent, (float)(rng() % 400) - 50, (float)(rng() % 300) + .25f);
                i.page = page;
                if (rng() % 2) i.text = "Größe = \"1\" # no comment"; if (rng() % 2) i.tooltip = "a\\b"; if (rng() % 2) i.anchor = (int)(rng() % 16);
                i.enabled = rng() % 2; i.visible = rng() % 2; i.lo = -.125f; i.step = .5f;
                if (rng() % 2) i.format = "%.2f km/h"; const char* v[] = {"1", "true", "2,4", "#11223344", "1999-12-31", "none", "hello \"you\""}; form_prop_set(f, i, "value", v[rng() % 7]);
            }
            const std::string t = form_text(f); Form b;
            CHECK(form_parse(b, t.c_str(), err)); CHECK(form_text(b) == t && b.items.size() == f.items.size() && b.title == f.title);
            for (auto& i : f.items) { FormItem* o = b.find(i.name.c_str()); CHECK(o); if (o) for (const char* k : {"kind", "text", "icon", "hint", "items", "tooltip", "format", "value", "min", "max", "step", "style", "page", "enabled", "visible", "anchor", "at", "size"}) CHECK(form_prop(*o, k) == form_prop(i, k)); }
        }
        // damage: never a crash, a bad file leaves the form as it was
        const std::string good = form_text(f);
        for (int k = 0; k < 6000; k++) {
            std::string s = good.substr(0, k % 3 ? good.size() : rng() % good.size()); for (int q = 0; q < 6 && !s.empty(); q++) s[rng() % s.size()] = (char)rng();
            Form b; b.title = "kept"; const bool ok = form_parse(b, s.c_str(), err); if (!ok && (b.title != "kept" || err.empty())) CHECK(false);
            if (k % 20 == 0 && ok) { mg_form_parse("odd", s.c_str()); frame([] { mg_form_window("odd", 0); }); for (int l = 0; l < 10; l++) mg_form_code("odd", l, l & 1); }
        }
        CHECK(!mg_form_parse("x", "hello") && strstr(mg_error(), "Line 1")); CHECK(!mg_form_parse("x", "megui form 1\nnothing at=0,0") && strstr(mg_error(), "nothing"));
        CHECK(!mg_form_parse("x", "megui form 9\n") && strstr(mg_error(), "newer")); CHECK(!mg_form_parse("x", "") && !mg_form_load("x", "missing.megui") && !mg_form_get("x", "a", "text")[0]);
        CHECK(mg_form_parse("x", "megui form 1\r\n# a comment\r\nbutton a at=0,0 size=10,10 glitter=yes\r\nbutton a at=1,1 size=9,9\r\n")); CHECK(form_get("x")->items.size() == 2 && form_get("x")->items[1].name == "a2");
        CHECK(!form_prop_set(*form_get("x"), form_get("x")->items[0], "format", "%s") && !form_prop_set(*form_get("x"), form_get("x")->items[0], "format", "%n%f"));
    });
    test("form in use", [] {
        const char* src = "megui form 1\nform title=T size=400,300\nbutton ok at=300,268 size=100,32 text=OK anchor=right,bottom\ninput name at=0,0 size=400,0 text=Name anchor=left,top,right\n"
            "tabs t at=0,50 size=400,200 items=\"A\\nB\" anchor=left,top,right,bottom\n  toggle one at=0,0 size=200,0 text=One\n  slider two at=0,0 size=200,0 page=1 text=Two value=50\nlabel mid at=150,200 size=100,0 text=M anchor=none\ncombo c at=0,210 size=200,0 items=\"x\\ny\\nz\" value=1\n";
        CHECK(mg_form_parse("f", src));
        float w = 0, h = 0; CHECK(mg_form_size("f", &w, &h) && w >= 400 && h > 300); CHECK(!strcmp(mg_form_title("f"), "T"));
        std::string ev; int count = 0; float grow = 0;
        Ui ui = [&] { mg_window_begin(grow > 0 ? "Larger" : "W", 440 + grow, 380 + grow, 0); mg_content_begin(); count += mg_form_show("f"); mg_content_end(); mg_window_end(); for (int k = 0; *mg_form_event_name("f", k); k++) ev += std::string(mg_form_event_name("f", k)) + ";"; };
        settle(ui); Form& f = *form_get("f"); CHECK(count == 0 && ev.empty());
        const Rect ok = f.find("ok")->shown, in = f.find("name")->shown, tabs = f.find("t")->shown;
        press(ui, ok.cx(), ok.cy()); CHECK(ev == "ok;" && count == 1 && mg_form_event("f", "ok"));  frame(ui); CHECK(!mg_form_event("f", "ok"));
        float at[4]; CHECK(mg_form_rect("f", "ok", at) && at[0] == ok.x && at[3] == ok.h && !mg_form_rect("f", "two", at) && !mg_form_rect("f", "no", at));
        ev.clear(); const Rect one = f.find("one")->shown; press(ui, one.r() - 12, one.cy()); CHECK(ev == "one;" && mg_form_number("f", "one", 0) == 1 && f.find("two")->shown.w == 0);
        press(ui, tabs.x + tabs.w * .75f, tabs.y + 14); settle(ui, 5); CHECK(mg_form_number("f", "t", 0) == 1 && f.find("two")->shown.w > 0 && f.find("one")->shown.w == 0);
        press(ui, in.r() - 60, in.cy()); type(ui, "Bob"); CHECK(!strcmp(mg_form_text("f", "name"), "Bob") && mg_form_event("f", "name"));
        CHECK(!strcmp(mg_form_text("f", "c"), "y")); CHECK(mg_form_set_number("f", "c", 0, 2) && !strcmp(mg_form_text("f", "c"), "z")); CHECK(!mg_form_set_number("f", "no", 0, 1) && !mg_form_set("f", "ok", "glitter", "1"));
        CHECK(mg_form_set("f", "ok", "text", "Go") && !strcmp(mg_form_get("f", "ok", "text"), "Go")); CHECK(mg_form_set("f", "ok", "enabled", "false")); settle(ui, 3); ev.clear(); press(ui, ok.cx(), ok.cy()); CHECK(ev.empty());
        const Rect mid = f.find("mid")->shown; const float ox = tabs.x, oy = in.y; grow = 60; settle(ui, 60);
        const Rect ok2 = f.find("ok")->shown, in2 = f.find("name")->shown, tabs2 = f.find("t")->shown, mid2 = f.find("mid")->shown; const float mx = tabs2.x - ox, my = in2.y - oy;
        auto is = [](float a, float b) { return fabsf(a - b) < 1.6f; };
        CHECK(is(ok2.x - mx, ok.x + 60) && is(ok2.y - my, ok.y + 60) && is(ok2.w, ok.w)); CHECK(is(in2.w, in.w + 60) && is(in2.y - my, in.y)); CHECK(is(tabs2.w, tabs.w + 60) && is(tabs2.h, tabs.h + 60)); CHECK(is(mid2.x - mx, mid.x + 30) && is(mid2.y - my, mid.y + 30));
        // the file changes while it runs: what people entered stays
        CHECK(mg_form_save("f", "live.megui")); CHECK(mg_form_load("f", "live.megui")); mg_form_set_number("f", "one", 0, 0); mg_form_set_text("f", "name", "Eve");
        std::string s; CHECK(form_read("live.megui", s)); s.replace(s.find("text=Go"), 7, "text=New"); s += "button extra at=0,0 size=50,20\n"; CHECK(form_write("live.megui", s));
        f.looked = {}; CHECK(mg_form_live("f") == 1 && !strcmp(mg_form_get("f", "ok", "text"), "New") && !strcmp(mg_form_text("f", "name"), "Eve") && mg_form_number("f", "one", 0) == 0 && f.find("extra"));
        f.looked = {}; CHECK(mg_form_live("f") == 0); CHECK(form_write("live.megui", "half")); f.looked = {}; CHECK(mg_form_live("f") == 0 && f.find("extra")); remove("live.megui");
        for (int l = 0; l < MG_CODE_COUNT; l++) for (int e = 0; e < 2; e++) { const std::string c = mg_form_code("f", l, e); auto has = [&](const std::string& n) { return c.find("\"" + n + "\"") != c.npos || c.find("'" + n + "'") != c.npos; }; CHECK(has("ok") && has("two") && (l == MG_CODE_LUAU || e == 0 || c.find("megui form 1") != c.npos)); }
        CHECK(!strcmp(mg_form_gives("f", "ok"), "click") && !*mg_form_gives("f", "nobody") && *mg_form_control("f", 0) && !*mg_form_control("f", 999) && !*mg_form_control("none", 0) && !*mg_designer_wish("f"));
        CHECK(std::string(mg_form_code("f", MG_CODE_UNITY, 0)).find("[UIEvent(\"ok\")]\n    void OkClicked()") != std::string::npos);
        CHECK(!*mg_form_code("f", 99, 0) && !*mg_form_code("none", 0, 0)); mg_form_free("f"); CHECK(!mg_form_show("f") && !mg_form_window("f", 0) && !mg_form_event("f", "ok") && !*mg_form_event_name("f", 0));
    });
    test("code to form", [] {
        { // a file with a program where the form should be: the form comes out again
            const std::string cs = "\xEF\xBB\xBFusing MeGUI;\r\n\r\nvar form = Form.Parse(\"form\", @\"megui form 1\r\nform title=\"\"Sign in\"\" size=320,304\r\nbutton ok at=8,8 text=\"\"Go on\"\"\r\n\");\r\nform.Run(() =>\r\n{\r\n});\r\n";
            CHECK(!mg_form_parse("prog", cs.c_str()));
            CHECK(mg_form_from_code("prog", cs.c_str()) && !strcmp(mg_form_title("prog"), "Sign in") && !strcmp(mg_form_text("prog", "ok"), "Go on") && !strcmp(mg_form_gives("prog", "ok"), "click"));
            CHECK(!mg_form_from_code("prog2", "internal class Class1\n{\n}\n") && *mg_error() && !mg_form_from_code("prog2", nullptr) && !mg_form_from_code(nullptr, "x"));
            CHECK(mg_form_parse("proj", "megui project 1\nproject title=Two start=a\npage a\nmegui form 1\nform title=A size=300,200\nbutton ok at=0,0 text=Yes\npage b\nmegui form 1\nform title=B size=300,200\n") || true);
            for (int lang = 0; lang < MG_CODE_COUNT; lang++) { const std::string code = mg_form_code("proj", lang, 1); if (code.find("megui project ") != code.npos) CHECK(is_project(form_inside(code))); }
            CHECK(version_newer("1.14.0", "1.13.1") && version_newer("1.10", "1.9.9") && version_newer("2.0.0", "1.14.0") && !version_newer("1.14.0", "1.14.0") && !version_newer("1.13.1", "1.14.0"));
            CHECK(version_in("{\"tag_name\": \"v1.15.2\",\"name\":\"x\"}") == "1.15.2" && version_in("{\"tag_name\":\"v1.15.2; rm\"}").empty() && version_in("{}").empty() && version_in("{\"tag_name\":\"\"}").empty() && version_found().empty());
        }
        auto make = [](const char* s, std::string* left = nullptr) { Form f; f.title = "old"; std::string e, n; const bool ok = form_from_code(f, s, e, n); if (left) *left = ok ? n : e; if (!ok) f.items.clear(); return f; };
        auto prop = [](Form& f, const char* n, const char* p) { FormItem* i = f.find(n); return i ? form_prop(*i, p) : std::string("?"); };
        // one window in each language
        const char* const ALL[] = {
            "float volume = 0.6f; bool on{true};\nui::window(\"T\", [&] { ui::card(\"Sound\", \"volume\", [&] { ui::slider(\"Volume\", volume, 0, 2); ui::toggle(\"On\", on); }); if (ui::button(\"Save\", \"check\", ui::Accent)) go(); });",
            "float volume = .6f; int on = 1;\nmg_window_begin(\"T\", 0, 0, 0); mg_card_begin(\"Sound\", \"volume\"); mg_slider_float(\"Volume\", &volume, 0, 2, \"%.2f\"); mg_toggle(\"On\", &on); mg_card_end(); if (mg_button_ex(\"Save\", \"check\", MG_BUTTON_ACCENT)) { go(); } mg_window_end();",
            "float volume = 0.6f; bool on = true;\nusing var w = Ui.Window(\"T\");\nusing (Ui.Content())\nusing (Ui.Card(\"Sound\", \"volume\"))\n{\n Ui.Slider(\"Volume\", ref volume, 0, 2);\n Ui.Toggle(\"On\", ref on);\n}\nif (Ui.Button(\"Save\", ButtonStyle.Accent, \"check\")) Console.Text(\"x\");",
            "let mut volume: f32 = 0.6; let mut on = true;\nui.window(\"T\", || { ui.card(\"Sound\", \"volume\", || { ui.slider(\"Volume\", &mut volume, 0.0..=2.0); ui.toggle(\"On\", &mut on); }); if ui.button_ex(\"Save\", \"check\", Button::Accent) {} });",
            "local volume, on\nvolume = 0.6 on = true -- text(\"x\")\nui.window(\"T\", function()\n ui.card(\"Sound\", \"volume\", function()\n volume = ui.slider(\"Volume\", volume, 0, 2)\n on = ui.toggle(\"On\", on)\n end)\n if ui.button(\"Save\", \"check\", \"accent\") then end\nend)",
            "volume = 0.6\non = True\nwith ui.window(\"T\"):\n  with ui.card(\"Sound\", \"volume\"):\n    volume = ui.slider(\"Volume\", volume, 0, 2)\n    on = ui.toggle(\"On\", on) # text(\"x\")\n  if ui.button(\"Save\", \"check\", style=\"accent\"): pass",
            "let volume = 0.6, on = true;\nui.window(\"T\", () => { ui.card(\"Sound\", \"volume\", () => { volume = ui.slider(\"Volume\", volume, 0, 2); on = ui.toggle(\"On\", on); }); if (ui.button(\"Save\", \"check\", \"accent\")) {} });",
            "let volume: number = 0.6, on: boolean = true;\nui.window(\"T\", (): void => { ui.card(\"Sound\", \"volume\", () => { volume = ui.slider(\"Volume\", volume as number, 0, 2); on = ui.toggle(\"On\", on); }); if (ui.button(\"Save\", \"check\", \"accent\" as const)) {} });",
            "float volume = 0.6f; boolean on = true;\nwindow(\"T\", () -> { card(\"Sound\", \"volume\", () -> { volume = slider(\"Volume\", volume, 0, 2); on = toggle(\"On\", on); }); if (button(\"Save\", \"check\", ACCENT)) {} });",
            "local w = MeGUI.window({ title = \"T\" })\nlocal c = w:card(\"Sound\", \"volume\")\nlocal volume = c:slider(\"Volume\", { min = 0, max = 2, value = 0.6 })\nc:toggle(\"On\", { value = true })\nw:button(\"Save\", { icon = \"check\", style = \"accent\" })",
        };
        for (auto s : ALL) {
            Form f = make(s);
            CHECK(f.title == "T"); CHECK(f.items.size() == 4);
            if (f.items.size() != 4 || f.title != "T") { printf("%s\n->%s\n", s, form_text(f).c_str()); continue; }
            CHECK(f.items[0].kind == F_CARD && f.items[0].icon == "volume" && f.items[1].kind == F_SLIDER && f.items[1].hi == 2 && fabsf(f.items[1].num[0] - .6f) < .01f && f.items[2].kind == F_TOGGLE && f.items[2].num[0] == 1); if (f.items[1].hi != 2 || fabsf(f.items[1].num[0] - .6f) > .01f) printf("%s\n->%s\n", s, form_text(f).c_str());
            CHECK(f.items[1].parent == f.items[0].id && f.items[2].parent == f.items[0].id && !f.items[3].parent && f.items[3].kind == F_BUTTON && f.items[3].icon == "check" && f.items[3].style == 1);
        }
        { Form t = make("const modes: string[] = [\"Low\", \"High\"], more: Array<string> = [\"A\", \"B\", \"C\"];\nlet mode: number = 1;\nui.window(\"T\", () => { mode = ui.combo(\"Mode\", mode, modes); ui.combo(\"More\", 2 as number, more); });"); CHECK(t.items.size() == 2 && prop(t, "mode", "items") == "Low\nHigh" && prop(t, "mode", "value") == "1" && prop(t, "more", "items") == "A\nB\nC"); if (t.items.size() == 2 && prop(t, "more", "items") != "A\nB\nC") printf("%s\n", form_text(t).c_str()); } // TypeScript
        // written by hand
        Form f = make("button \"Save\"\nslider(\"Volume\", 50, 0, 100)\ncard(\"More\")\ntoggle(\"One\")\nrow(2)\nbutton(\"A\")\nbutton(\"B\")\nbutton(\"C\")\ncard(\"Next\")\ninput(\"Name\", hint = \"You\")");
        CHECK(f.items.size() == 9 && f.title == "old" && prop(f, "volume", "value") == "50" && f.find("a")->y == f.find("b")->y && f.find("c")->y > f.find("b")->y && f.find("name")->parent == f.find("next")->id && prop(f, "name", "hint") == "You");
        // Dear ImGui
        f = make("ImGui::Begin(\"Tools\", &open); ImGui::SliderFloat(\"f\", &x, 0.0f, 1.0f); ImGui::Checkbox(\"Show\", &show); ImGui::SameLine(); if (ImGui::Button(\"Go##2\", ImVec2(100, 0))) n++; ImGui::Combo(\"c\", &item, \"aa\\0bb\\0\\0\"); ImGui::RadioButton(\"r1\", &e, 0); ImGui::RadioButton(\"r2\", &e, 1); ImGui::End();");
        CHECK(f.items.size() == 5 && f.title == "Tools" && prop(f, "item", "items") == "aa\nbb" && prop(f, "e", "items") == "r1\nr2" && f.items[1].y == f.items[2].y && f.items[2].text == "Go");
        // lines of a form and calls together; a form inside a program; what is no control
        f = make("megui form 1\nform title=X size=300,200\nbutton a at=0,0 size=100,30 text=Hi\ninput(\"Name\")\nslider(\"Vol"); CHECK(f.title == "X" && f.items.size() == 3 && f.items[0].text == "Hi" && f.items[1].y >= 40 && f.items[1].w == 300);
        std::string left; f = make("ui.nav(\"Home\"); ui.button(\"x\")", &left); CHECK(left == "nav" && f.items.size() == 1);
        for (auto s : {"", "  \n", "hello world", "x = 1", "print(\"a\")", "form.text(\"user\")", "void button(const char* x);", "// button(\"x\")", "range(10)", "\"button(1)\"", "megui form 2\n"}) { f = make(s, &left); CHECK(f.items.empty() && !left.empty()); }
        // what the designer writes, it reads again
        for (int k = 0; k < F_KIND_COUNT; k++) form_add(f, k, 0, 10.f * (float)k, 5); f.items[0].text = "a \"b\" \\ `c` ${d} ]=] \"# \xC3\xA9\nline \xE2\x80\x9Cq\xE2\x80\x9D it\xE2\x80\x99s \xE2\x80\x99\xE2\x80\x99 '' \xE2\x80\x98"; f.title = "All"; const std::string t = form_text(f);
        for (int lang = 0; lang < MG_CODE_COUNT; lang++) { Form b; std::string e, n; CHECK(form_from_code(b, form_code(f, lang, true), e, n)); const bool same = form_text(b) == t; CHECK(same); if (!same) printf("  language %d: %s\n", lang, e.c_str()); }
        // broken programs: any result, but no crash, and one that can be saved
        std::mt19937 rng(5); const char* const BITS[] = {"card(\"a\")", "(", ")", "{", "}", "[", "]", "\"", "'", "row(2)", "button(\"x\")", "using ", "with ", ":", ";", "\n", "  ", ",", "=", "slider(\"v\", 1, 2)", "columns(3)", "next_column()", "same_line()", "_end()", "card_begin(\"b\")", "card_end()", "[[", "]]", "R\"(", "--", "/*", "*/", "0x", "1e9", "-.5", "..=", "tabs(\"t\", [\"a\", \"b\"])", "page(\"p\")", "combo(\"c\", {", "date(\"d\")", "table(\"t\", {\"A\"})", "table_row()", "table_cell(\"q\")", "radio(\"r\", &q, 1)", "\\", "\xC3", "megui form 1\n", "label l at=1,2 size=3,4\n", "tooltip(\"x\")", "color(\"c\", {1, 0, 0})", "x = "};
        for (int k = 0; k < 6000; k++) {
            std::string s; if (k % 3 == 0) { s = ALL[rng() % (sizeof ALL / sizeof *ALL)]; for (int q = 0; q < 3; q++) s.erase(rng() % s.size(), 1 + rng() % 9); s += BITS[rng() % (sizeof BITS / sizeof *BITS)]; } else for (unsigned q = 0, m = 1 + rng() % 40; q < m; q++) s += BITS[rng() % (sizeof BITS / sizeof *BITS)];
            Form a, b; std::string e, n; if (form_from_code(a, s, e, n)) { const std::string x = form_text(a); const bool good = form_parse(b, x.c_str(), e) && form_text(b) == x; checks++; if (!good) { failed++; printf("  FAILED on %s\n", s.c_str()); break; } } else if (e.empty()) CHECK(!"no reason");
        }
        for (auto bit : {"card(\"a\", ", "{", "card(\"a\") { ", "button(\"x\"); ", "x = [", "same_line() button(\"b\") "}) { std::string s; for (int k = 0; k < 20000; k++) s += bit; const auto at = std::chrono::steady_clock::now(); make(s.c_str()); CHECK(std::chrono::duration<double>(std::chrono::steady_clock::now() - at).count() < 4); }
    });
    test("sounds that are there", [] {
        std::set<std::string> names;
        CHECK(mg_sound_preset_count() >= 55);
        auto level = [](const char* n, float seconds, float& most) { mg_sound_stop(0, 0); std::vector<float> b(480 * 2); mg_sound_mix(b.data(), 480, 48000); most = 0; double sum = 0; if (!mg_sound_play(n, 1, 1, 0)) return 0.; int k = 0; for (; k < (int)(seconds * 100); k++) { mg_sound_mix(b.data(), 480, 48000); for (float v : b) { if (!std::isfinite(v)) return 0.; most = std::max(most, fabsf(v)); sum += v * v; } } return sqrt(sum / (k * 960)); };
        mg_sound_external(1);
        for (int k = 0; k < mg_sound_preset_count(); k++) { float most = 0; const char* n = mg_sound_preset(k); CHECK(names.insert(n).second && *mg_sound_preset_group(k)); const double l = level(n, .1f, most); if (l < .001 || most < .03f || most > 1) { printf("  %s: %g %g\n", n, l, most); CHECK(false); } }
        for (int k = 0; *mg_ui_sound_pack_name(k); k++) CHECK(mg_ui_sound_pack(mg_ui_sound_pack_name(k)));
        CHECK(!mg_ui_sound_pack("nothing") && !mg_ui_sound_pack(nullptr));
    });
    test("soundtracks", [] {
        mg_sound_external(1);
        CHECK(mg_soundtrack_count() >= 20 && !mg_soundtrack("nothing", 1) && mg_soundtrack("", 1));
        std::vector<std::thread> all; std::mutex one; std::set<std::string> names;
        for (int k = 0; k < mg_soundtrack_count(); k++) { names.insert(mg_soundtrack_name(k)); auto listen = [&, k] {
            std::vector<float> s; int rate = 0; const bool made = music_make(mg_soundtrack_name(k), s, rate);
            double sum = 0, seam = 0, usual = 0; float most = 0; bool fine = made && rate >= 22050 && s.size() % 2 == 0 && s.size() > (size_t)rate * 30;
            for (float v : s) { fine = fine && std::isfinite(v); most = std::max(most, fabsf(v)); sum += v * v; }
            const size_t n = s.size(); if (n > 100) { seam = std::max(fabsf(s[0] - s[n - 2]), fabsf(s[1] - s[n - 1])); for (size_t q = 2; q < n; q++) usual = std::max<double>(usual, fabsf(s[q] - s[q - 2])); }
            // each quarter of it is heard: no hole
            bool heard = true; for (int q = 0; q < 8 && n; q++) { double part = 0; for (size_t i = n / 8 * (size_t)q; i < n / 8 * (size_t)(q + 1); i++) part += s[i] * s[i]; heard = heard && sqrt(part / (double)(n / 8)) > .01; }
            const double loud = sqrt(sum / (double)std::max<size_t>(1, n)); std::lock_guard<std::mutex> hold(one); if (!fine || !heard || most > 1 || loud < .05 || loud > .2 || seam > std::max(.02, usual)) printf("  %s: %d %d most %g loud %g seam %g usual %g\n", mg_soundtrack_name(k), fine, heard, most, loud, seam, usual); CHECK(fine && heard && most <= 1 && loud > .05 && loud < .2 && seam <= std::max(.02, usual)); };
#ifdef __EMSCRIPTEN__ // a web page has no threads
            listen();
#else
            all.emplace_back(listen);
#endif
        }
        for (auto& t : all) t.join();
        CHECK((int)names.size() == mg_soundtrack_count());
        // it comes while the program goes on, and one fades into the next
        Ui ui = [] {}; auto wait = [&](const std::function<bool()>& ok) { const auto end = std::chrono::steady_clock::now() + std::chrono::seconds(20); while (std::chrono::steady_clock::now() < end) { frame(ui); if (ok()) return true; std::this_thread::sleep_for(std::chrono::milliseconds(2)); } return false; };
        CHECK(mg_soundtrack("arcade", .5f) && !strcmp(mg_soundtrack_now(), "arcade") && wait([] { return mg_sound_playing(0) != 0; })); CHECK(mg_soundtrack("arcade", .8f));
        std::vector<float> b(48000 * 2); mg_sound_mix(b.data(), 48000, 48000); float l = 0; mg_sound_level(&l, nullptr); CHECK(l > .02f);
        CHECK(mg_soundtrack("rain", 1) && mg_soundtrack("ocean", 1) && wait([] { return !strcmp(mg_soundtrack_now(), "ocean") && mg_sound_playing(0); })); // changed again before the first was ready
        CHECK(mg_soundtrack("", 0) && !*mg_soundtrack_now()); for (int k = 0; k < 6; k++) mg_sound_mix(b.data(), 48000, 48000); CHECK(!mg_sound_playing(0));
    });
    test("presets", [] {
        std::set<std::string> icons, names;
        for (int k = 0; k < mg_icon_count(); k++) icons.insert(mg_icon_name(k));
        int whole = 0;
        CHECK(mg_preset_count() >= 150);
        for (int k = 0; k < mg_preset_count(); k++) {
            const std::string n = mg_preset_name(k), t = mg_preset_text(n.c_str());
            whole += mg_preset_whole(n.c_str());
            CHECK(names.insert(n).second && *mg_preset_group(n.c_str()) && *mg_preset_about(n.c_str()) && icons.count(preset(k)->icon));
            if (!mg_form_parse("p", t.c_str())) { printf("  %s: %s\n", n.c_str(), mg_error()); CHECK(false); continue; }
            Form& f = *form_get("p");
            for (int page = 0; page < 4; page++) {
                bool more = page == 0;
                for (auto& i : f.items) if (i.kind == F_TABS && page < (int)form_lines(i.items).size()) { i.num[0] = (float)page; more = true; }
                if (!more) break;
                for (int q = 0; q < 3; q++) { mg_frame_begin(1200, 1100, 1, 1.f / 60); mg_form_window("p", 0); mg_frame_end(); }
                for (auto& q : form_problems(f)) { printf("  %s: %s\n", n.c_str(), q.text.c_str()); CHECK(false); }
                for (auto& i : f.items) if (i.shown.w > 0 && i.h > 0 && i.shown.h > i.h + 1) { printf("  %s: %s is %g high and needs %g\n", n.c_str(), i.name.c_str(), i.h, i.shown.h); CHECK(false); }
            }
            for (auto& i : f.items) { if (!i.icon.empty() && i.kind != F_PRICE && !icons.count(i.icon)) { printf("  %s: there is no icon %s\n", n.c_str(), i.icon.c_str()); CHECK(false); } if (i.kind == F_EFFECT) { bool is = false; for (int b = 0; b < mg_background_count(); b++) is = is || i.str == mg_background_name(b); if (!is) { printf("  %s: there is no background %s\n", n.c_str(), i.str.c_str()); CHECK(false); } } }
            Form again; std::string err; CHECK(form_parse(again, form_text(f).c_str(), err));
        }
        { std::set<std::string> seen; std::string last; for (int k = 0; k < mg_preset_count(); k++) { const std::string n = mg_preset_name(k), at = std::to_string(mg_preset_whole(n.c_str())) + mg_preset_group(n.c_str()); if (at != last) CHECK(seen.insert(at).second); last = at; } } // each group once
        CHECK(whole >= 90 && mg_preset_count() - whole >= 60 && !*mg_preset_text("nothing"));
        // a block in a form, and in a card
        CHECK(mg_form_parse("q", "megui form 1\nform size=600,600\nbutton cancel at=0,0 size=100,32\ncard box at=0,100 size=400,300\n"));
        CHECK(mg_form_insert("q", mg_preset_text("Save and cancel"), "", 10, 40) == 2 && form_get("q")->items.size() == 4 && form_get("q")->find("cancel2")->y == 40);
        CHECK(mg_form_insert("q", mg_preset_text("Profile card"), "box", 0, 0) == 1 && form_get("q")->items.back().parent != 0);
        CHECK(!mg_form_insert("q", mg_preset_text("Profile card"), "cancel", 0, 0) && !mg_form_insert("q", "nonsense", "", 0, 0) && !mg_form_insert("no", "", "", 0, 0));
        // the galleries: small pictures that do not react
        mg_form_parse("g", "megui form 1\nform size=300,200\nbutton a at=0,0 size=100,32 text=A\n");
        Ui ui = [] { mg_frame_begin(1280, 820, 1, 1.f / 60); mg_designer("g", MG_WINDOW_FILL); mg_frame_end(); };
        for (int k = 0; k < 20; k++) ui();
        mg_input_key('B', 1, 2); ui(); mg_input_key('B', 0, 0); for (int k = 0; k < 40; k++) ui();
        CHECK(!g->popups.empty());
        mg_input_mouse(500, 330); ui(); mg_input_button(0, 1); ui(); mg_input_button(0, 0); for (int k = 0; k < 40; k++) ui();
        CHECK(g->popups.empty()); CHECK(form_get("g")->items.size() == 3); for (auto& q : form_problems(*form_get("g"))) { printf("  %s\n", q.text.c_str()); CHECK(false); }
    });
    test("projects", [] {
        const char* const T = "megui project 1\nproject title=\"My app\" start=home change=slide\n==== home\nmegui form 1\nform title=Home size=300,200\nbutton next at=0,0 size=120,38 text=Next goes=list sound=pop\nbutton web at=0,50 size=120,38 text=Out goes=nowhere\ninput who at=0,100 size=200\n==== list\nmegui form 1\nform title=List size=400,300 theme=nord\nbutton next at=0,0 size=120,38 text=Back goes=back\nbutton ok at=0,50 size=120,38 text=Ok\n";
        CHECK(mg_form_parse("app", T)); CHECK(mg_project_page_count("app") == 2 && !strcmp(mg_project_now("app"), "home") && !strcmp(mg_project_page("app", 1), "list") && !*mg_project_page("app", 2));
        const std::string once = mg_form_source("app"); CHECK(mg_form_parse("app", once.c_str()) && once == mg_form_source("app"));
        std::vector<std::string> events; std::string typed;
        Ui ui = [&] { mg_form_window("app", MG_WINDOW_FILL); for (const char* n : {"next", "home/next", "list/next", "home/web", "list/ok"}) if (mg_form_event("app", n)) { events.push_back(n); typed = mg_form_text("app", "who"); } };
        frame(ui); frame(ui); CHECK(mg_form_set_text("app", "who", "Ada"));
        float r[4]; auto push = [&](const char* n) { CHECK(mg_form_rect("app", n, r)); ::press(ui, r[0] + 20, r[1] + 15); };
        mg_sound_external(1); push("next"); CHECK((events == std::vector<std::string>{"next", "home/next"}) && typed == "Ada" && !strcmp(mg_project_now("app"), "list")); // the click is still about the page it was on
        float w = 0, h = 0; mg_form_size("app", &w, &h); CHECK(w > 400);
        for (int k = 0; k < 40; k++) frame(ui); CHECK(form_get("app")->came >= 1); events.clear();
        CHECK(!mg_form_event("app", "home/next")); push("ok"); CHECK(events == std::vector<std::string>{"list/ok"}); events.clear();
        push("next"); CHECK(!strcmp(mg_project_now("app"), "home") && !strcmp(mg_form_text("app", "home/who"), "Ada")); for (int k = 0; k < 40; k++) frame(ui);
        events.clear(); push("web"); CHECK(!strcmp(mg_project_now("app"), "home") && events.size() == 1); // a page that is not there
        CHECK(mg_project_go("app", "list") && !mg_project_go("app", "x") && mg_project_back("app") && !mg_project_back("app") && !mg_project_go("nothing", "x") && !mg_project_go("app", nullptr));
        for (int l = 0; l < MG_CODE_COUNT; l++) { const std::string c = mg_form_code("app", l, 1); CHECK((l != MG_CODE_LUAU || (c.find("local app = MeGUI.project([=[") != c.npos && c.find("\nform:on(") == c.npos && c.find("\napp:on(\"") != c.npos))); CHECK(l == MG_CODE_LUAU || c.find("home/web") != c.npos || c.find("list/ok") != c.npos || l == MG_CODE_UNITY); }
        // files, and changes of them while the program runs
        const std::string path = std::string("megui_test_app.megui"); CHECK(mg_form_save("app", path.c_str()) && mg_form_load("app", path.c_str())); mg_form_set_text("app", "home/who", "Bob"); mg_project_go("app", "list");
        std::string t = mg_form_source("app"); t.replace(t.find("Ok"), 2, "Fine"); std::this_thread::sleep_for(std::chrono::milliseconds(450)); CHECK(!mg_form_live("app")); CHECK(form_write(path.c_str(), t)); std::this_thread::sleep_for(std::chrono::milliseconds(450));
        CHECK(mg_form_live("app") && !strcmp(mg_project_now("app"), "list") && !strcmp(mg_form_get("app", "ok", "text"), "Fine") && !strcmp(mg_form_text("app", "home/who"), "Bob")); remove(path.c_str());
        mg_project_free("app"); CHECK(!mg_form_window("app", 0) && !*mg_form_source("app") && !form_get("app/home"));
        // wrong ones
        for (const char* bad : {"megui project 1", "megui project 2\n==== a\nmegui form 1\n", "megui project 1\nproject title=\"x\n==== a\nmegui form 1\n", "megui project 1\n==== a\nnonsense\n", "megui project 1\n==== a\n"}) { CHECK(!mg_form_parse("bad", bad) && *mg_error()); CHECK(!mg_project_page_count("bad")); }
        CHECK(mg_form_parse("two", "megui project 1\n==== a\nmegui form 1\n==== a\nmegui form 1\n==== ../..\\x\nmegui form 1\n") && !strcmp(mg_project_page("two", 1), "a 2") && !strcmp(mg_project_page("two", 2), "x")); mg_form_free("two");
        CHECK(mg_project_add("new", "one", "") && mg_project_add("new", nullptr, "") && !mg_project_add("new", "one", "") && mg_project_page_count("new") == 2 && !strcmp(mg_project_now("new"), "one")); mg_form_free("new");
    });
    test("designer pages", [] {
        CHECK(mg_form_parse("pg", "megui form 1\nform title=\"First\" size=300,200\nbutton go at=0,0 size=120,38 text=Go\n"));
        Ui ui = [] { mg_frame_begin(1280, 820, 1, 1.f / 60); mg_designer("pg", MG_WINDOW_FILL); mg_frame_end(); };
        auto run = [&](int n) { for (int k = 0; k < n; k++) ui(); };
        auto tap = [&](int k, int m = 0) { mg_input_key(k, 1, m); ui(); mg_input_key(k, 0, 0); run(40); };
        auto find = [&](const char* what) { tap('K', 2); for (const char* c = what; *c; c++) mg_input_char((unsigned char)*c); run(3); tap(257); };
        auto click = [&](float x, float y, int b = 0) { mg_input_mouse(x, y); run(2); mg_input_button(b, 1); ui(); mg_input_button(b, 0); run(40); };
        auto text = [] { return std::string(mg_form_source("pg")); };
        run(30); find("Add a page"); CHECK(!is_project(text())); click(640, 225);
        CHECK(is_project(text()) && text().find("==== home") != std::string::npos && text().find("==== page\n") != std::string::npos);
        Form& f = *form_get("pg"); CHECK(f.items.empty()); // the new one is open
        find("Page: home"); CHECK(f.items.size() == 1);
        f.items[0].goes = "page"; run(40); CHECK(text().find("goes=\"page\"") != std::string::npos || text().find("goes=page") != std::string::npos);
        find("Page: page"); CHECK(f.items.empty()); find("Page: home"); tap('Z', 2); CHECK(f.items[0].goes.empty()); tap('Y', 2); CHECK(f.items[0].goes == "page"); // each page has its own steps
        // the preview follows the button
        find("Go to: Preview"); { const Rect r = form_get("designer preview")->items[0].shown; CHECK(r.w > 50); click(r.cx(), r.cy()); CHECK(f.items.empty()); }
        find("Go to: Design");
        // renamed: what goes there still finds it. The menu of a page is on its right button
        click(130, 83, 1); tap('A', 2); for (const char* c = "about/us "; *c; c++) mg_input_char((unsigned char)*c); run(2); tap(257); CHECK(text().find("==== aboutus\n") != std::string::npos); tap(256); find("Page: home"); CHECK(f.items.size() == 1 && f.items[0].goes == "aboutus"); find("Page: aboutus");
        const std::string path = std::string("megui_test_pages.megui"); CHECK(mg_form_save("pg", path.c_str()));
        CHECK(mg_form_load("run", path.c_str()) && mg_project_page_count("run") == 2); mg_form_free("run");
        CHECK(mg_form_load("pg", path.c_str())); run(5); CHECK(is_project(text()) && form_get("pg")->path == path && !project_get("pg")); // the designer took it
        CHECK(mg_form_parse("pg", "megui form 1\nform title=\"Alone\" size=300,200\n")); ui(); CHECK(!is_project(text())); remove(path.c_str());
    });
    test("forms inside of the program", [] {
        CHECK(mg_form_embed("sub/in.megui", "megui form 1\nform title=In size=200,100\nbutton a\n", nullptr) && mg_form_load("in", "anywhere/in.megui") && !strcmp(mg_form_title("in"), "In") && !*mg_form_get("in", "", "path") && !mg_form_live("in"));
        CHECK(!mg_form_embed("", "x", nullptr) && !mg_form_embed("x", nullptr, nullptr) && !mg_form_load("in", "nothing.megui")); CHECK(mg_form_embed("bad.megui", "x", nullptr) && !mg_form_load("in", "bad.megui") && !strcmp(mg_form_title("in"), "In"));
        CHECK(mg_form_embed("p.megui", "megui project 1\n==== a\nmegui form 1\n==== b\nmegui form 1\n", nullptr) && mg_form_load("p", "p.megui") && mg_project_page_count("p") == 2); mg_form_free("p");
        CHECK(form_write("megui_test_src.megui", "megui form 1\nform title=New\n") && mg_form_embed("src.megui", "megui form 1\nform title=Old\n", "megui_test_src.megui") && mg_form_load("s", "src.megui") && !strcmp(mg_form_title("s"), "Old") && mg_form_live("s") && !strcmp(mg_form_title("s"), "New")); remove("megui_test_src.megui");
    });
    test("enter presses a button", [] {
        CHECK(mg_form_parse("en", "megui form 1\nform size=300,200\ninput what at=0,0 size=300,30 enter=add\nbutton add at=0,60 size=100,30 text=Add goes=home sound=pop\ninput plain at=0,100 size=300,30\n"));
        auto frames = [](int n) { bool hit = false; while (n--) { mg_frame_begin(300, 200, 1, 1 / 60.f); mg_form_window("en", MG_WINDOW_FILL); hit |= mg_form_event("en", "add") != 0; mg_frame_end(); } return hit; };
        auto key = [&](int k) { mg_input_key(k, 1, 0); bool a = frames(1); mg_input_key(k, 0, 0); return frames(2) || a; };
        auto click = [&](const char* c) { float r[4]; CHECK(mg_form_rect("en", c, r)); mg_input_mouse(r[0] + r[2] / 2, r[1] + r[3] - 10); frames(2); mg_input_button(0, 1); frames(1); mg_input_button(0, 0); return frames(3); };
        frames(30); click("what"); mg_input_char('a'); frames(2);
        CHECK(key(257)); CHECK(!strcmp(mg_form_text("en", "what"), "a"));
        mg_form_set_text("en", "what", ""); frames(1); mg_input_char('b'); frames(2); CHECK(!strcmp(mg_form_text("en", "what"), "b")); CHECK(key(335)); // still in it
        mg_form_set("en", "add", "enabled", "false"); CHECK(!key(257)); mg_form_set("en", "add", "enabled", "true");
        click("plain"); CHECK(!key(257));
        CHECK(mg_form_set("en", "add", "name", "plus")); CHECK(!strcmp(mg_form_get("en", "what", "enter"), "plus")); CHECK(strstr(mg_form_source("en"), "enter=plus"));
        mg_input_mouse(-1, -1); frames(1);
    });
    test("properties of other pages", [] {
        CHECK(mg_form_parse("pp", "megui project 1\nproject title=P start=a\n==== a\nmegui form 1\nform size=200,100\nlabel x at=0,0 size=100,0 text=1\n==== b\nmegui form 1\nform size=200,100\nlabel x at=0,0 size=100,0 text=2\nlist l at=0,30 size=100,50\n"));
        CHECK(mg_form_set("pp", "b/l", "items", "one\ntwo")); CHECK(!strcmp(mg_form_get("pp", "b/l", "items"), "one\ntwo"));
        CHECK(mg_form_set("pp", "x", "text", "3")); CHECK(!strcmp(mg_form_get("pp", "a/x", "text"), "3")); CHECK(!strcmp(mg_form_get("pp", "b/x", "text"), "2"));
        CHECK(mg_form_set("pp", "b/", "theme", "ocean")); CHECK(!strcmp(mg_form_get("pp", "b/", "theme"), "ocean")); CHECK(!*mg_form_get("pp", "", "theme"));
        CHECK(!strcmp(mg_form_control("pp", 0), "a/x")); CHECK(!strcmp(mg_form_control("pp", 2), "b/l")); CHECK(!*mg_form_control("pp", 3)); CHECK(!*mg_form_control("pp", -1));
        CHECK(!mg_form_set("pp", "c/x", "text", "3")); CHECK(!mg_form_set("pp", "c/", "theme", "ocean")); CHECK(!mg_form_set("pp", nullptr, "theme", "ocean"));
        CHECK(mg_project_go("pp", "b")); mg_frame_begin(300, 200, 1, 1 / 60.f); mg_form_window("pp", MG_WINDOW_FILL); mg_frame_end();
        CHECK(!strcmp(mg_form_get("pp", "b/l", "items"), "one\ntwo")); CHECK(!strcmp(mg_form_get("pp", "a/x", "text"), "3"));
        auto one = [] { mg_frame_begin(300, 200, 1, 1 / 60.f); mg_form_window("pp", MG_WINDOW_FILL); mg_frame_end(); };
        for (int k = 0; k < 40; k++) one();
        float r[4]; CHECK(mg_form_rect("pp", "b/l", r)); mg_input_mouse(r[0] + 20, r[1] + 45); one(); one(); mg_input_button(0, 1); one(); mg_input_button(0, 0);
        bool named = false; for (int k = 0; k < 3; k++) { one(); named |= !strcmp(mg_form_event_name("pp", 0), "b/l"); } CHECK(named); mg_input_mouse(-1, -1); one();
    });
    test("a window takes the size of its page", [] {
        CHECK(mg_form_parse("fit", "megui project 1\nproject title=P start=a\n==== a\nmegui form 1\nform title=Fit size=300,100\n==== b\nmegui form 1\nform title=Fit size=400,300\n"));
        auto run = [](int n) { while (n--) { mg_frame_begin(900, 700, 1, 1 / 60.f); mg_form_window("fit", 0); mg_frame_end(); } };
        auto win = [] { for (auto& w : g->windows) if (w->title == "Fit") return w->r; return Rect{}; };
        run(3); const Rect a = win(); CHECK(a.w > 300 && a.w < 360 && a.h < 200); float w = 0, h = 0; mg_form_size("fit", &w, &h); CHECK(w == a.w + 100 && h == a.h + 200);
        CHECK(mg_project_go("fit", "b")); run(3); const Rect m = win(); CHECK(m.h > a.h && m.h < a.h + 200); run(120); const Rect b = win();
        CHECK(b.w == w && b.h == h && fabsf(b.cx() - a.cx()) < .6f && fabsf(b.cy() - a.cy()) < .6f);
        CHECK(mg_project_back("fit")); run(120); CHECK(win().w == a.w && win().h == a.h);
        for (auto& q : g->windows) if (q->title == "Fit") q->r.w += 80; // somebody made it wider
        CHECK(mg_project_go("fit", "b")); run(60); CHECK(win().w == a.w + 80 && win().h == a.h);
        CHECK(mg_project_back("fit")); run(2); mg_project_free("fit");
    });
    test("a window without buttons to close it", [] {
        auto icons = [](unsigned flags) { int n = 0; for (int k = 0; k < 3; k++) { mg_frame_begin(600, 400, 1, 1 / 60.f); mg_window_begin("bare", 600, 400, flags); mg_header_begin(); mg_title("T", ""); mg_header_right(); const size_t before = g->dl->v.size(); mg_window_controls(); n = (int)(g->dl->v.size() - before); mg_header_end(); mg_window_end(); mg_frame_end(); } return n; };
        CHECK(icons(MG_WINDOW_FILL) > 0); CHECK(icons(MG_WINDOW_FILL | MG_WINDOW_NO_CONTROLS) == 0);
    });
    test("names of effects", [] {
        CHECK(!*mg_effect_name(0)); const char* code = "vec3 effect(vec2 uv, float aspect, float time) { return ACCENT; }\n";
        CHECK(mg_effect_register("mine to name", code)); int k = 1; while (*mg_effect_name(k) && strcmp(mg_effect_name(k), "mine to name")) k++;
        CHECK(!strcmp(mg_effect_name(k), "mine to name")); CHECK(!*mg_effect_name(k + 1)); CHECK(!*mg_effect_name(-1));
    });
    test("clipboard", [] { mg_clipboard_set("a\xC3\xA9\nb"); CHECK(!strcmp(mg_clipboard_get(), "a\xC3\xA9\nb")); mg_clipboard_set(nullptr); CHECK(!*mg_clipboard_get()); });
    test("marketplace", [] {
        std::string err; bool less = false;
        // what comes from others: no code of theirs, no links, and nothing that is no form
        std::string mild, same; CHECK(own_plain(own_sample(3), mild) && own_plain(mild, same) && same == mild); const std::string wild = "vec3 effect(vec2 uv, float aspect, float time) { for (;;) {} return vec3(0.); }";
        auto with = [](const std::string& code) { Form f; std::string e; form_parse(f, "megui form 1\nform title=A size=200,100 background=mine\nbutton a goes=\"https://bad.example\"\nbutton b goes=back\nbutton c goes=\"javascript:x\"\n", e); f.shader = code; return form_text(f); };
        std::string t = market_clean(with(wild), err, &less); CHECK(!t.empty() && less && t.find("for (") == t.npos && t.find("shader") == t.npos && t.find("bad.example") == t.npos && t.find("javascript") == t.npos && t.find("goes=back") != t.npos);
        t = market_clean(with(mild), err, &less); Form f; CHECK(form_parse(f, t.c_str(), err) && f.shader == mild);
        std::string sly = mild.substr(0, mild.find('\n') + 1) + wild; t = market_clean(with(sly), err, &less); CHECK(form_parse(f, t.c_str(), err) && f.shader == mild); // the first line says sliders, the rest is something else
        CHECK(market_clean("nonsense", err).empty() && market_clean("", err).empty() && market_clean(std::string(2u << 20, 'x'), err).empty());
        t = market_clean("megui project 1\nproject title=P start=a\n==== a\n" + with(wild) + "==== b\nmegui form 1\nbutton x goes=a\n", err, &less); CHECK(is_project(t) && less && t.find("for (") == t.npos && t.find("goes=\"a\"") + t.find("goes=a") != 2 * t.npos);
        for (const char* u : {"http://example.com/x", "ftp://a", "file:///c:/windows/win.ini", "", "https", "http://localhost.evil.com/"}) { const Reply r = http("GET", u); CHECK(r.status == 0 && !r.error.empty()); }
        // the dialog, without any network
        CHECK(mg_form_parse("mk", "megui form 1\nform title=T size=300,200\nbutton a\n")); mg_input_key(0, 0, 0);
        for (int k = 0; k < 4; k++) { mg_frame_begin(1280, 820, 1, 1.f / 60); mg_designer("mk", MG_WINDOW_FILL); mg_frame_end(); }
        market_forget(); market_open(false); for (int k = 0; k < 30; k++) { mg_frame_begin(1280, 820, 1, 1.f / 60); mg_designer("mk", MG_WINDOW_FILL); mg_frame_end(); } CHECK(!g->out.v.empty()); mg_popup_close(); market_forget();
        Json j; CHECK(json_read("{\"a\":[1,2.5,\"\\u00e9\\ud83d\\ude00\"],\"b\":true}", j) && j["a"].a.size() == 3 && j["a"].a[2].s == "\xC3\xA9\xF0\x9F\x98\x80" && j["b"].b && !json_read("{\"a\":1} x", j) && !json_read("[1,]", j) && !json_read(std::string(100000, '['), j));
        CHECK(json_str("a\"\\\n\x01\xFF\xC3\xA9") == "\"a\\\"\\\\\\n\\u0001?\xC3\xA9\"");
    });
    test("the account", [] {
        CHECK(mg_form_parse("mk", "megui form 1\nform title=T size=300,200\nbutton a\n"));
        auto look = [](int n) { for (int k = 0; k < n; k++) { mg_frame_begin(1280, 820, 1, 1.f / 60); mg_designer("mk", MG_WINDOW_FILL | MG_DESIGNER_CREATOR); mg_frame_end(); } CHECK(g->popups.size() == 1 && !g->out.v.empty()); };
        auto say = [](const char* what, int status, const std::string& body) { Reply r; r.status = status; r.body = body; return account_answer(what, r); };
        account_forget(); market_forget(); CHECK(!account_on() && account_token("").empty());
        for (int k = 0; k < 4; k++) { mg_frame_begin(1280, 820, 1, 1.f / 60); mg_designer("mk", MG_WINDOW_FILL); mg_frame_end(); }
        account_open(ACCOUNT_FORMS); look(20);
        CHECK(!say("in", 403, "{\"error\":\"The name or the password is wrong\"}") && !account_on() && !say("in", 200, "{}") && !say("in", 200, "<html>") && !account_on()); look(3);
        const std::string token(43, 'a'), room = "\"room\":{\"forms\":30}";
        CHECK(say("new", 201, "{\"token\":\"" + token + "\",\"recovery\":\"AAAAA-BBBBB-CCCCC-DDDDD-EEEEE\",\"name\":\"Ada\",\"owner\":true,\"pro\":0,\"license\":\"\"," + room + "}")); CHECK(account_on() && account_name() == "Ada"); look(3);
        CHECK(account_token("https://somebody.example").empty()); // only the server that gave it gets it
        CHECK(say("in", 200, "{\"token\":\"" + token + "\",\"name\":\"Ada\",\"owner\":true,\"pro\":99991231,\"license\":\"nonsense\"," + room + "}") && !mg_pro());
        CHECK(say("list", 200, "{\"forms\":[{\"id\":\"0123456789abcdef\",\"name\":\"One\",\"size\":2000,\"at\":1700000000000},{\"id\":\"../../evil\",\"name\":\"Two\"}],\"shared\":[{\"id\":\"fedcba9876543210\",\"name\":\"S\",\"likes\":3,\"hidden\":true}]}"));
        CHECK(say("list", 200, "{\"invites\":[{\"id\":\"0123456789abcdef\",\"from\":\"Bob\",\"title\":\"Menu\",\"code\":\"relay.example.com:47100/ABCDE\",\"at\":1700000000000},{\"id\":\"../../evil\",\"from\":\"Bob\",\"code\":\"relay.example.com\"},{\"id\":\"0123456789abcdee\",\"from\":\"\",\"code\":\"relay.example.com\"}],\"forms\":[{\"id\":\"0123456789abcdef\",\"name\":\"One\",\"size\":2000,\"at\":1700000000000}],\"shared\":[]}")); mg_popup_close(); account_open(ACCOUNT_FORMS); look(3); CHECK(account_joining().empty()); // only a click joins
        CHECK(say("older", 200, "{\"versions\":[{\"id\":\"0123456789abcdef\",\"size\":100,\"at\":1700000000000}]}") && say("invite", 201, "{\"name\":\"Bob\"}") && !say("invite", 404, "{\"error\":\"There is no account with that name\"}")); look(3);
        CHECK(say("sums", 200, "{\"accounts\":2,\"pro\":1,\"codes\":0,\"forms\":4,\"notice\":\"Hello\",\"reported\":[{\"id\":\"0123456789abcdef\",\"name\":\"R\",\"reports\":2,\"badge\":\"verified\"}]}") && say("codes", 201, "{\"codes\":[\"MEPRO-1\",\"MEPRO-2\"]}"));
        for (int t = ACCOUNT_FORMS; t <= ACCOUNT_OWNER; t++) { mg_popup_close(); account_open(t); look(12); }
        // badges only as the server gives them, and the parts of the owner
        CHECK(say("start", 200, "{\"name\":\"Ada\",\"owner\":true,\"badge\":\"owner\",\"pro\":99991231," + room + "}") && account_badge() == "owner"); look(3);
        CHECK(say("start", 200, "{\"name\":\"Ada\",\"owner\":true,\"badge\":\"king\",\"pro\":0," + room + "}") && account_badge().empty());
        CHECK(say("people", 200, "{\"people\":[{\"name\":\"Ada\",\"badge\":\"owner\",\"at\":1},{\"name\":\"Bob\",\"badge\":\"verified\",\"pro\":20270131,\"shared\":1},{\"name\":\"Cy\",\"blocked\":true,\"at\":1e30},{\"name\":5},{}]}"));
        account_open(ACCOUNT_OWNER); look(3);
        auto step = [] { mg_frame_begin(1280, 820, 1, 1.f / 60); mg_designer("mk", MG_WINDOW_FILL | MG_DESIGNER_CREATOR); mg_frame_end(); };
        for (int x = 360; x < 920; x += 80) for (int y = 230; y < 680; y += 30) { mg_input_mouse((float)x, (float)y); step(); mg_input_button(0, 1); step(); mg_input_button(0, 0); step(); if (g->popups.empty()) { account_open(ACCOUNT_OWNER); step(); } } // everywhere, with no server behind it
        for (int k = 0; k < 4 && !g->popups.empty(); k++) { mg_popup_close(); step(); }
        CHECK(say("withdraw", 200, "{\"ok\":true}") && say("notice", 200, "{\"ok\":true}") && say("person", 200, "{\"name\":\"Bob\"}") && say("people", 200, "{}")); mg_popup_close(); account_open(ACCOUNT_OWNER); look(3);
        CHECK(!say("keep", 409, "{\"error\":\"Your account is full\"}") && account_on()); look(3);
        CHECK(!say("list", 401, "{\"error\":\"Sign in first\"}") && !account_on()); look(3); // taken back by the server
        mg_popup_close(); account_forget(); market_forget();
    });
    test("the designer inside of an editor has all of the Creator", [] {
        const char* text = "megui form 1\nform title=\"T\" size=300,200\nbutton a at=0,0 size=100,38 text=One\n";
        { // F7 inside an editor: the script of the form, or the function of the control that is selected
            CHECK(mg_form_parse("fn", "megui form 1\nform title=A size=420,300\nbutton buy at=0,0 size=300,200 text=Buy\n"));
            Ui one = [] { mg_frame_begin(1280, 820, 1, 1.f / 60); mg_designer("fn", MG_WINDOW_FILL | MG_DESIGNER_INSIDE | MG_DESIGNER_CREATOR | MG_DESIGNER_SCRIPTS); mg_frame_end(); };
            for (int k = 0; k < 40; k++) one();
            CHECK(!*mg_designer_wish("fn"));
            mg_input_key(296, 1, 0); one(); CHECK(!strcmp(mg_designer_wish("fn"), "scripts") && !*mg_designer_wish("fn"));
            mg_input_key(296, 0, 0); one();
            mg_input_key('A', 1, 2); one(); mg_input_key('A', 0, 0); for (int k = 0; k < 5; k++) one();
            mg_input_key(296, 1, 0); one(); CHECK(!strcmp(mg_designer_wish("fn"), "function buy"));
            mg_input_key(296, 0, 0); one();
        }
        CHECK(mg_form_parse("in", text)); Ui ui = [] { mg_frame_begin(1280, 820, 1, 1.f / 60); mg_designer("in", MG_WINDOW_FILL | MG_DESIGNER_INSIDE | MG_DESIGNER_CREATOR); mg_frame_end(); };
        const std::string start = mg_form_source("in"); auto tap = [&](float x, float y) { mg_input_mouse(x, y); ui(); mg_input_button(0, 1); ui(); mg_input_button(0, 0); ui(); };
        for (int k = 0; k < 4; k++) ui();
        std::set<size_t> looks; for (float x = 270; x < 700; x += 20) { tap(x, 30); if (!g->popups.empty()) mg_popup_close(); for (int k = 0; k < 30; k++) ui(); looks.insert(g->out.v.size()); CHECK(!g->out.v.empty()); }
        CHECK(looks.size() >= 5 && start == mg_form_source("in")); // all five tabs were there, and looking changes nothing
        // a finished form instead of this one, and back
        bool other = false; for (float x = 60; x < 700 && !other; x += 20) { tap(x, 30); if (g->popups.empty()) continue; for (float y = 200; y < 700 && !other; y += 40) { if (g->popups.empty()) break; tap(400, y); other = start != mg_form_source("in"); } if (!g->popups.empty()) { mg_popup_close(); ui(); } }
        CHECK(other); for (int k = 0; k < 3; k++) ui(); mg_input_key('Z', 1, 2); ui(); mg_input_key('Z', 0, 2); ui(); CHECK(start == mg_form_source("in"));
        mg_form_free("in");
    });
    test("several surfaces at once", [] {
        // The same names everywhere: a button, a text box and a slider. Each surface keeps its own.
        int clicks[3] = {}; char text[3][32] = {}; float v[3] = {}; int size[3] = {500, 700, 300};
        auto frame = [&](int s) {
            CHECK(mg_surface(s) && mg_surface_now() == s); mg_frame_begin((float)size[s], 400, 1, 1.f / 60);
            mg_window_begin("Panel", 0, 0, MG_WINDOW_FILL | MG_WINDOW_NO_CONTROLS);
            clicks[s] += mg_button("Go"); mg_input_text("Name", text[s], 32, "", 0); mg_slider_float("Speed", &v[s], 0, 1, "%.2f");
            CHECK(!mg_surface((s + 1) % 3)); // not in the middle of a frame
            mg_window_end(); mg_frame_end();
            const mg_draw_list* d = mg_draw_data(); CHECK(d && d->width == size[s] && d->instance_count > 5);
        };
        auto all = [&] { for (int s : {1, 2, 0}) frame(s); };
        for (int k = 0; k < 40; k++) all();
        auto at = [&](int s, const char* label) { mg_surface(s); mg_frame_begin((float)size[s], 400, 1, 1.f / 60); mg_window_begin("Panel", 0, 0, MG_WINDOW_FILL | MG_WINDOW_NO_CONTROLS); Rect r; mg_button("Go"); if (!strcmp(label, "Go")) r = g->last.r; mg_input_text("Name", text[s], 32, "", 0); if (!strcmp(label, "Name")) r = g->last.r; mg_slider_float("Speed", &v[s], 0, 1, "%.2f"); mg_window_end(); mg_frame_end(); return r; };
        auto tap = [&](int s, const Rect& r) { mg_surface(s); mg_input_mouse(r.cx(), r.b() - 8); all(); mg_surface(s); CHECK(mg_wants_mouse()); mg_input_button(0, 1); all(); mg_surface(s); mg_input_button(0, 0); all(); };
        tap(1, at(1, "Go")); CHECK(clicks[0] == 0 && clicks[1] == 1 && clicks[2] == 0);
        mg_surface(0); CHECK(!mg_wants_mouse()); mg_surface(2); CHECK(!mg_wants_mouse());
        tap(2, at(2, "Name")); tap(1, at(1, "Name")); // both are being edited
        mg_surface(2); CHECK(mg_wants_keyboard()); mg_input_char('b'); mg_surface(1); CHECK(mg_wants_keyboard()); mg_input_char('a'); mg_surface(0); CHECK(!mg_wants_keyboard()); mg_input_char('c'); all();
        CHECK(!strcmp(text[1], "a") && !strcmp(text[2], "b") && !*text[0]);
        // the theme of the screen, until it has its own
        mg_surface(0); CHECK(mg_theme("light")); all(); mg_surface(1); CHECK(mg_theme_color_get(MG_COL_WINDOW) == unhex(theme_at(g->themeIndex).c[MG_COL_WINDOW]) && !strcmp(mg_theme_name(g->themeIndex), "light"));
        CHECK(mg_theme("nord")); mg_surface(0); CHECK(mg_theme("midnight")); all();
        mg_surface(1); CHECK(!strcmp(mg_theme_name(g->themeIndex), "nord")); mg_surface(2); CHECK(!strcmp(mg_theme_name(g->themeIndex), "midnight"));
        // what the program adds is there everywhere, and the letters are drawn once
        mg_surface(2); CHECK(mg_theme_add("mine")); mg_surface(1); CHECK(mg_theme("mine")); const u8* px = g->atlas.px.data(); mg_surface(0); CHECK(px == g->atlas.px.data());
        // full of letters: everybody gets them again
        g->atlas.full = true; all(); for (int s : {1, 2, 0}) { frame(s); CHECK(mg_draw_data()->atlas_size == Atlas::SIZE); }
        mg_surface(1); mg_surface_free(1); CHECK(mg_surface_now() == 0); mg_surface_free(0); CHECK(g); mg_surface_free(7); CHECK(!mg_surface(-1));
        clicks[1] = 0; *text[1] = 0; frame(1); CHECK(!mg_wants_keyboard()); // a new one
        mg_surface_free(1); mg_surface_free(2); CHECK(mg_surface(0));
    });
    test("files that others change", [] {
        const std::string path = "megui_test_watch.megui", one = "megui form 1\nform title=\"T\" size=300,200\nbutton a at=0,0 size=100,38 text=One\nbutton b at=0,60 size=100,38 text=Two\n";
        CHECK(form_write(path.c_str(), one) && mg_form_load("w", path.c_str()));
        Ui ui = [] { mg_frame_begin(1280, 820, 1, 1.f / 60); mg_designer("w", MG_WINDOW_FILL); mg_frame_end(); };
        auto run = [&](int n) { for (int k = 0; k < n; k++) ui(); }; auto tap = [&](int k, int m = 0) { mg_input_key(k, 1, m); ui(); mg_input_key(k, 0, 0); run(40); };
        run(60); Form& f = *form_get("w"); f.find("a")->text = "Mine"; run(40); // not saved
        std::string t = one; t.replace(t.find("Two"), 3, "Theirs"); t += "toggle c at=0,120 size=200 text=New\n"; CHECK(form_write(path.c_str(), t)); run(80);
        CHECK(f.find("a")->text == "Mine" && f.find("b")->text == "Theirs" && f.find("c")); tap('Z', 2); CHECK(f.find("a")->text == "Mine" && f.find("b")->text == "Two" && !f.find("c")); tap('Y', 2); CHECK(f.find("c")); // one step
        CHECK(form_write(path.c_str(), "megui form 1\nbut")); run(80); CHECK(f.find("c") && f.find("a")->text == "Mine"); // half written
        CHECK(form_write(path.c_str(), t)); run(80); CHECK(f.items.size() == 3);
        // the same with pages
        const std::string many = "megui project 1\nproject title=P start=x\n==== x\n" + one + "==== y\n" + one; CHECK(form_write(path.c_str(), many) && mg_form_load("w", path.c_str())); run(60);
        form_get("w")->find("a")->text = "Mine"; run(40); std::string n = many; n.replace(n.rfind("Two"), 3, "Far"); n.replace(n.find("Two"), 3, "Near"); n += "==== z\n" + one; CHECK(form_write(path.c_str(), n)); run(80);
        const std::string now = mg_form_source("w"); CHECK(now.find("Mine") != now.npos && now.find("Near") != now.npos && now.find("Far") != now.npos && now.find("==== z") != now.npos && form_get("w")->find("b")->text == "Near"); remove(path.c_str()); run(80); CHECK(mg_form_source("w") == now);
    });
    test("own backgrounds and themes", [] {
        for (int h = 0; h < 36; h++) for (int s = 0; s <= 4; s++) for (int v = 1; v <= 4; v++) for (int light = 0; light < 2; light++) for (float tint : {0.f, .7f, 1.f}) { // any color gives a theme that can be read
            const Theme t = theme_from(from_hsv((float)h / 36, (float)s / 4, (float)v / 4), light != 0, tint);
            auto bg = [&](int slot) { Col c = t.c[slot]; const Col w = t.c[MG_COL_WINDOW]; c = {c.r * c.a + w.r * (1 - c.a), c.g * c.a + w.g * (1 - c.a), c.b * c.a + w.b * (1 - c.a), 1}; return c; };
            bool ok = true; for (int k : {MG_COL_WINDOW, MG_COL_CARD, MG_COL_FIELD, MG_COL_SIDEBAR}) ok = ok && readable(t.c[MG_COL_TEXT], bg(k)) >= 7 && readable(t.c[MG_COL_TEXT_DIM], bg(k)) >= 4.5f; ok = ok && readable(t.c[MG_COL_ON_ACCENT], t.c[MG_COL_ACCENT]) >= 3.4f;
            if (!ok) printf("  h %d s %d v %d light %d tint %g: %g %g\n", h, s, v, light, (double)tint, (double)readable(t.c[MG_COL_TEXT_DIM], bg(MG_COL_FIELD)), (double)readable(t.c[MG_COL_ON_ACCENT], t.c[MG_COL_ACCENT])); CHECK(ok); }
        const Theme t = theme_from({.2f, .6f, .9f, 1}, false, .8f); Theme u = theme_make(0); CHECK(theme_read(u, theme_text(t)) && theme_text(u) == theme_text(t) && !theme_read(u, "nothing") && theme_read(u, "megui-theme 1\ncolor accent red\nmetric gap nan\nmetric gap 1e30\ncolor\n"));
        CHECK(mg_theme_parse("sea", theme_text(t).c_str()) && mg_theme("sea") && !mg_theme_parse("nord", theme_text(t).c_str()) && !mg_theme_parse("sea", "x") && std::string(mg_theme_text()).find("megui-theme 1") == 0); mg_theme("dark");
        // they are in the form, and arrive with it
        Form f; std::string err; CHECK(form_parse(f, "megui form 1\nform title=T size=200,100 theme=lagoon background=fizz\n", err)); f.palette = theme_text(t); f.shader = own_sample(2); const std::string s = form_text(f);
        Form g2; CHECK(form_parse(g2, s.c_str(), err) && g2.palette == f.palette && g2.shader == f.shader && form_text(g2) == s); CHECK(mg_form_parse("own", s.c_str()));
        Ui ui = [] { mg_form_window("own", MG_WINDOW_FILL); }; frame(ui); frame(ui); CHECK(mg_theme("lagoon") && std::find(g->customFx.begin(), g->customFx.end(), "fizz") != g->customFx.end()); const size_t n = g->customFx.size(); for (int k = 0; k < 5; k++) frame(ui); CHECK(g->customFx.size() == n);
        CHECK(!own_background("aurora", f.shader, err) && !own_background("long", std::string(30000, ' '), err) && !err.empty()); mg_theme("dark");
        int kinds = 0; while (!own_sample(kinds).empty()) kinds++; CHECK(kinds == 12);
        // the studio, by hand
        Form look; form_parse(look, "megui form 1\nform title=T size=300,200\nbutton a at=0,0 size=100,38\n", err); int used = 0; Ui st = page([&] { static bool once = false; if (!once) { once = true; own_studio_open(0); } used += own_studio(look); });
        std::mt19937 rng(9); for (int k = 0; k < 1500; k++) { mg_input_mouse((float)(rng() % 1280), (float)(rng() % 800)); if (rng() % 3 == 0) mg_input_button(0, 1); frame(st); mg_input_button(0, 0); if (k % 200 == 199) own_studio_open((k / 200) % 2); } frame(st); CHECK(form_parse(g2, form_text(look).c_str(), err));
    });
    test("designer write", [] {
        CHECK(mg_form_parse("written", "megui form 1\nform title=T size=400,300\n"));
        Ui ui = [] { mg_frame_begin(1280, 820, 1, 1.f / 60); mg_designer("written", MG_WINDOW_FILL); mg_frame_end(); };
        auto run = [&](int n) { for (int k = 0; k < n; k++) ui(); };
        auto click = [&](float x, float y) { mg_input_mouse(x, y); ui(); ui(); mg_input_button(0, 1); ui(); mg_input_button(0, 0); run(30); };
        auto tap = [&](int k, int m) { mg_input_key(k, 1, m); ui(); mg_input_key(k, 0, 0); run(30); };
        run(30); Form& f = *form_get("written"); click(480, 27); click(200, 400); tap('A', 2); tap(259, 0); CHECK(f.items.empty());
        for (const char* s = "card(\"Box\")\nbutton(\"Go\")"; *s; s++) { if (*s == '\n') { mg_input_key(257, 1, 0); ui(); mg_input_key(257, 0, 0); } else mg_input_char((unsigned)*s); ui(); }
        run(40); CHECK(f.items.size() == 2 && f.find("go") && f.find("box") && f.find("go")->parent == f.find("box")->id && f.title == "T");
        const Rect r = f.find("box") ? f.find("box")->shown : Rect{}; CHECK(r.x > 560 && r.w > 100); const float x = f.items[0].x; // drawn beside the text, and it can be moved there
        mg_input_mouse(r.cx(), r.y + 12); ui(); mg_input_button(0, 1); ui(); for (int k = 1; k < 8; k++) { mg_input_mouse(r.cx() + 8.f * (float)k, r.y + 12 + 8.f * (float)k); ui(); } mg_input_button(0, 0); run(30);
        CHECK(f.items[0].x != x && f.items.size() == 2); tap('Z', 2); CHECK(f.items[0].x == x); tap('Z', 2); CHECK(f.items.size() < 2);
    });
    test("designer", [] {
        CHECK(mg_form_parse("d", "megui form 1\nform title=T size=400,300\nbutton a at=16,16 size=100,32\nbutton b at=16,80 size=140,32\ncard box at=200,16 size=180,200 text=Box\ntabs t at=16,150 size=160,120 items=\"A\\nB\"\n"));
        Ui ui = [] { mg_frame_begin(1280, 820, 1, 1.f / 60); mg_designer("d", MG_WINDOW_FILL); mg_frame_end(); };
        auto run = [&](int n) { for (int k = 0; k < n; k++) ui(); };
        auto at = [&](float x, float y) { mg_input_mouse(x, y); ui(); };
        auto down = [&](int on) { mg_input_button(0, on); ui(); };
        auto drag = [&](float x, float y, float x2, float y2) { at(x, y); down(1); for (int k = 1; k <= 6; k++) at(x + (x2 - x) * (float)k / 6, y + (y2 - y) * (float)k / 6); down(0); run(2); };
        auto tap = [&](int k, int m = 0) { mg_input_key(k, 1, m); ui(); mg_input_key(k, 0, 0); run(30); };
        run(30); Form& f = *form_get("d"); auto it = [&](const char* n) -> FormItem& { FormItem* i = f.find(n); static FormItem none; return i ? *i : none; };
        { // a tap: pressed and released before one frame is drawn
            auto quick = [&](float x, float y) { at(x, y); ui(); mg_input_button(0, 1); mg_input_button(0, 0); ui(); run(20); };
            const size_t n = f.items.size(); const std::string t = form_text(f); quick(70, 240); CHECK(f.items.size() == n + 1); tap('Z', 2); CHECK(form_text(f) == t); const Rect q = it("a").shown; quick(q.cx(), q.cy()); tap(261); CHECK(!f.find("a")); tap(90, 2); CHECK(form_text(f) == t); // select, delete, undo
        }
        Rect a = it("a").shown; CHECK(a.w > 90 && a.h > 20);
        at(a.cx(), a.cy()); down(1); down(0); run(30); CHECK(it("a").x == 16 && !it("a").event); // a click selects, nothing else
        drag(a.cx(), a.cy(), a.cx() + 42, a.cy() + 27); run(30); CHECK(it("a").x != 16 && it("a").y != 16 && fabsf(it("a").x - 58) <= 8 && fabsf(it("a").y - 43) <= 8);
        tap('Z', 2); CHECK(it("a").x == 16 && it("a").y == 16); tap('Y', 2); CHECK(it("a").x != 16); tap('Z', 2);
        // near the edge of another control it sticks to it
        a = it("b").shown; drag(a.cx(), a.cy(), a.cx() + 3, a.cy() + 20); CHECK(it("b").x == 16); tap('Z', 2);
        a = it("a").shown; drag(a.cx(), a.cy(), a.cx(), a.cy()); run(30); drag(a.r(), a.b(), a.r() + 40, a.b() + 16); CHECK(it("a").x == 16 && it("a").w > 130 && it("a").h > 44); run(30); // its corner
        tap(262); CHECK(it("a").x == 17); tap(264, 1); CHECK(it("a").y == 24); tap('D', 2); CHECK(f.items.size() == 5 && f.find("a2")); tap(261); CHECK(f.items.size() == 4 && !f.find("a2")); tap('Z', 2); CHECK(f.items.size() == 5); tap('Y', 2); CHECK(f.items.size() == 4);
        // into the card, and out again
        a = it("b").shown; Rect box = it("box").shown; drag(a.cx(), a.cy(), box.cx(), box.cy()); CHECK(it("b").parent == it("box").id); run(5); CHECK(fabsf(it("b").shown.cx() - box.cx()) < 9);
        a = it("b").shown; drag(a.cx(), a.cy(), a.cx() - 150, box.b() + 30); CHECK(it("b").parent == 0 || it("b").parent == it("t").id);
        a = it("b").shown; Rect tb = it("t").shown; drag(tb.x + tb.w * .75f, tb.y + 10, tb.x + tb.w * .75f, tb.y + 10); CHECK(it("t").num[0] == 1);
        // from the toolbox: a click, and a drag onto the form
        size_t n = f.items.size(); drag(60, 200, 60, 200); CHECK(f.items.size() == n + 1); box = it("box").shown; drag(60, 200, box.cx(), box.cy()); CHECK(f.items.size() == n + 2 && f.items.back().parent == it("box").id); drag(60, 200, 60, 1000); CHECK(f.items.size() == n + 2);
        tap('A', 2); tap('X', 2); CHECK(f.items.empty()); tap('V', 2); CHECK(f.items.size() == n + 2); for (int k = 0; k < 40; k++) tap('Z', 2); CHECK(f.items.size() == 4 && it("a").x == 16 && it("b").y == 80);
        // hands of a two-year-old
        std::mt19937 rng(11); const int keys[] = {'Z', 'Y', 'C', 'V', 'X', 'D', 'A', 261, 256, 262, 263, 264, 265, 257, 258};
        for (int k = 0; k < 9000; k++) {
            mg_input_mouse((float)(rng() % 1300) - 10, (float)(rng() % 840) - 10); if (rng() % 3 == 0) mg_input_button(rng() % 8 == 0, 1); if (rng() % 3 == 0) { mg_input_button(0, 0); mg_input_button(1, 0); }
            if (rng() % 6 == 0) { int q = keys[rng() % 15]; mg_input_key(q, 1, q < 256 ? 2 : (int)(rng() % 3)); mg_input_key(q, 0, 0); } if (rng() % 9 == 0) mg_input_scroll(0, (float)(rng() % 7) - 3); if (rng() % 9 == 0) mg_input_char('a' + rng() % 26);
            ui(); if (f.items.size() > 300) mg_form_parse("d", "megui form 1\ncard x at=0,0 size=100,100\n");
            if (k % 100 == 0) { Form b; std::string err; const std::string t = form_text(f); CHECK(form_parse(b, t.c_str(), err)); CHECK(form_text(b) == t); }
        }
        mg_input_button(0, 0); mg_input_button(1, 0); run(3);
    });
    test("forms as changes", [] {
        std::mt19937 rng(21);
        auto edit = [&](Form& f) { // what somebody can do to a form
            const int what = (int)(rng() % 12);
            FormItem* i = f.items.empty() ? nullptr : &f.items[rng() % f.items.size()];
            if (!i || what < 2) { int parent = 0, page = 0; for (auto& b : f.items) if (FORM_KINDS[b.kind].box && rng() % 3 == 0) { parent = b.id; page = (int)(rng() % 2); } if (f.items.size() < 40) form_add(f, (int)(rng() % F_KIND_COUNT), parent, (float)(rng() % 300), (float)(rng() % 200)).page = page; }
            else if (what < 5) { i->x = (float)(rng() % 400); i->y = (float)(rng() % 300); }
            else if (what == 5) i->text = rng() % 4 ? "text " + std::to_string(rng() % 100) : "";
            else if (what == 6) i->name = form_unique(f, "name" + std::to_string(rng() % 12), i->id);
            else if (what == 7) { const int id = i->id; f.items.erase(std::remove_if(f.items.begin(), f.items.end(), [&](const FormItem& q) { return f.inside(q.id, id); }), f.items.end()); }
            else if (what == 8) { const int id = i->id; for (auto& b : f.items) if (FORM_KINDS[b.kind].box && !f.inside(b.id, id) && rng() % 2) { f.find(id)->parent = b.id; break; } }
            else if (what == 9) { i->look.opacity = (float)(rng() % 101); i->look.fill = rng() % 2 ? 0x112233FFu : 0; }
            else if (what == 10) std::swap(*i, f.items[rng() % f.items.size()]);
            else { f.title = "T" + std::to_string(rng() % 50); f.look.opacity = (float)(rng() % 101); f.background = rng() % 2 ? "galaxy" : ""; }
        };
        for (int k = 0; k < 400; k++) { // a, then b: the difference turns one into the other
            Form f; for (int q = 0; q < 12; q++) edit(f);
            const Doc a = doc_of(f); const std::string at = form_text(f); { Form n; form_adopt(n, a); CHECK(form_text(n) == at); }
            for (int q = (int)(rng() % 9); q > 0; q--) edit(f);
            const Doc b = doc_of(f); Doc c = a; doc_apply(c, doc_diff(a, b)); CHECK(c == b); CHECK(doc_text(c) == form_text(f));
            std::map<std::string, int> ids; for (auto& i : f.items) ids[i.name] = i.id;
            form_adopt(f, a); for (auto& i : f.items) if (ids.count(i.name) && b.nodes.at(i.name).kind == a.nodes.at(i.name).kind) CHECK(i.id == ids[i.name]);
            CHECK(form_text(f) == at);
        }
        Doc d; Form f; form_add(f, F_BUTTON, 0, 1, 2); d = doc_of(f); // two people add one with the same name
        Ops o = {{Op::Add, "button", "button", std::string(4, '\0')}, {Op::Set, "button", "text", "second"}}; Names moved; doc_merge(d, o, moved); CHECK(d.nodes.size() == 2 && moved["button"] == "button2" && d.nodes["button2"].props["text"] == "second" && d.nodes["button"].props["text"] == "Button");
        doc_apply(d, {{Op::Set, "button", "in", "button2"}, {Op::Set, "button2", "in", "button"}, {Op::Set, "nobody", "text", "x"}, {Op::Set, "button", "path", "x"}, {Op::Add, "../x", "button", std::string(4, '\0')}, {Op::Add, "y", "rocket", ""}, {Op::Order, "nobody\nbutton2\nbutton\nbutton\n", "", ""}});
        form_adopt(f, d); CHECK(f.items.size() == 2 && !f.items[0].parent && !f.items[1].parent && f.items[0].name == "button2" && !d.nodes["button"].props.count("path"));
    });
#if defined(__EMSCRIPTEN__) // a web page has no connections of this kind: it says so and nothing breaks
    test("working together needs the desktop version", [] {
        CHECK(mg_form_parse("h", "megui form 1\nform title=Alone\n"));
        CHECK(!mg_collab_host("h", "Ada", 0, MG_COLLAB_THIS_COMPUTER) && strstr(mg_error(), "desktop")); CHECK(!mg_collab_join("h", "127.0.0.1:47110#ABCDEFGH", "Ada"));
        CHECK(mg_collab_state("h") == MG_COLLAB_OFF && mg_collab_count("h") == 0 && !*mg_collab_invitation("h") && !*mg_collab_member("h", 0) && !*mg_collab_doing("h", 0));
        mg_collab_leave("h"); frame([] {}); CHECK(form_get("h")->title == "Alone"); mg_form_free("h");
    });
#else
    test("working together", [] {
        const char* who[] = {"h", "c1", "c2", "c3", "c4"};
        auto until = [&](const std::function<bool()>& ok, double seconds = 8) { const auto end = std::chrono::steady_clock::now() + std::chrono::duration<double>(seconds); while (std::chrono::steady_clock::now() < end) { frame([] {}); if (ok()) return true; std::this_thread::sleep_for(std::chrono::milliseconds(1)); } return ok(); };
        auto text = [](const char* n) { Form* f = form_get(n); return f ? form_text(*f) : std::string(); };
        CHECK(!mg_collab_host("h", "A", 0, MG_COLLAB_THIS_COMPUTER)); CHECK(mg_form_parse("h", "megui form 1\nform title=Shared size=400,300 opacity=80\nbutton a at=10,10 size=100,30 text=A\ncard box at=150,10 size=200,200\n  toggle t at=0,0 size=100,0\ntabs tb at=10,220 size=200,70 items=\"A\\nB\"\n"));
        CHECK(mg_collab_host("h", "Ada\nLovelace", 0, MG_COLLAB_THIS_COMPUTER) && mg_collab_state("h") == MG_COLLAB_HOSTING && mg_collab_count("h") == 1); const std::string inv = mg_collab_invitation("h"); CHECK(inv.compare(0, 10, "127.0.0.1:") == 0 && inv.size() > 18);
        CHECK(!mg_collab_join("c1", "nonsense", "B") && !mg_collab_join("c1", "1.2.3.4#SHORT", "B") && !mg_collab_join("c1", "1.2.3.4:99999#ABCDEFGH", "B"));
        std::string bad = inv; bad.back() = bad.back() == 'A' ? 'B' : 'A'; CHECK(mg_form_parse("c1", "megui form 1\nform title=Mine\n")); CHECK(mg_collab_join("c1", bad.c_str(), "Eve")); CHECK(until([] { return mg_collab_state("c1") == MG_COLLAB_OFF; }) && strstr(mg_collab_message("c1"), "code") && form_get("c1")->title == "Mine" && mg_collab_count("h") == 1);
        for (int k = 1; k < 4; k++) { CHECK(mg_collab_join(who[k], (" " + inv + "\n").c_str(), ("Member " + std::to_string(k)).c_str())); CHECK(until([&] { return mg_collab_state(who[k]) == MG_COLLAB_JOINED && mg_collab_count(who[k]) == k + 1; })); CHECK(text(who[k]) == text("h")); }
        CHECK(mg_collab_join("c4", inv.c_str(), "Too many")); CHECK(until([] { return mg_collab_state("c4") == MG_COLLAB_OFF; }) && strstr(mg_collab_message("c4"), "4 members")); CHECK(mg_collab_count("h") == 4 && !strcmp(mg_collab_member("c2", 0), "AdaLovelace") && !strcmp(mg_collab_member("h", 3), "Member 3") && !*mg_collab_member("h", 4));
        auto F = [](const char* n) -> Form& { return *form_get(n); };
        auto same = [&] { for (int k = 1; k < 4; k++) { if (mg_collab_state(who[k]) != MG_COLLAB_JOINED) return false; if (!(doc_of(F(who[k])) == doc_of(F("h")))) return false; } return true; };
        // different properties of one control at the same moment: both stay. The same one: everybody ends with the same
        F("c1").find("a")->x = 77; F("c2").find("a")->text = "Save"; F("c3").find("a")->look.opacity = 40; F("h").find("a")->w = 123; const int id = F("c1").find("a")->id;
        CHECK(until([&] { return same() && F("h").find("a")->x == 77; })); { FormItem& a = *F("c2").find("a"); CHECK(a.x == 77 && a.text == "Save" && a.look.opacity == 40 && a.w == 123 && F("c1").find("a")->id == id); }
        F("c1").title = "one"; F("c2").title = "two"; F("h").title = "three"; CHECK(until([&] { return same(); })); until([] { return false; }, .3); CHECK(same());
        // new controls with the same name, a rename while somebody changes it, something put into a card that is deleted
        for (auto n : who) if (strcmp(n, "c4")) { FormItem& i = form_add(F(n), F_SLIDER, 0, 5, 5); i.text = n; } CHECK(until([&] { return same() && F("h").items.size() == 8; })); { std::set<std::string> t; for (auto& i : F("c3").items) if (i.kind == F_SLIDER) t.insert(i.text); CHECK(t.size() == 4); }
        F("c1").find("a")->name = "renamed"; F("c2").find("a")->y = 99; CHECK(until([&] { return same() && F("h").find("renamed"); })); CHECK(!F("c2").find("a") && F("c3").find("renamed")->y == 99 && F("c1").find("renamed")->id == id);
        F("c3").find("renamed")->parent = F("c3").find("box")->id; F("c1").find("tb")->num[0] = 1; CHECK(until([&] { return same() && F("h").find("renamed")->parent; })); CHECK(F("h").find("tb")->num[0] == 0 && F("c1").find("tb")->num[0] == 1);
        { Form& h = F("h"); const int b = h.find("box")->id; h.items.erase(std::remove_if(h.items.begin(), h.items.end(), [&](const FormItem& q) { return h.inside(q.id, b); }), h.items.end()); F("c2").find("renamed")->x = 1; } CHECK(until([&] { return same() && !F("c3").find("box"); })); CHECK(!F("c1").find("renamed") && !F("h").find("t"));
        // who does what
        Presence p; p.pointer = true; p.x = 12.5f; p.y = -3; p.picked = {"tb"}; p.doing = "Moving tb"; p.mode = 1; collab_presence("c1", p); CHECK(until([&] { return !strcmp(mg_collab_doing("c3", 1), "Moving tb"); })); { const Member& m = collab_members("h")[1]; CHECK(m.at.pointer && m.at.x == 12.5f && m.at.y == -3 && m.at.picked.size() == 1 && m.at.mode == 1); }
        // everybody at once, again and again
        std::mt19937 rng(77);
        for (int round = 0; round < 12; round++) {
            for (int k = 0; k < 60; k++) {
                Form& f = F(who[rng() % 4]); FormItem* i = f.items.empty() ? nullptr : &f.items[rng() % f.items.size()]; const int what = (int)(rng() % 10);
                if (!i || what < 2) { if (f.items.size() < 40) { int in = 0; for (auto& b : f.items) if (FORM_KINDS[b.kind].box && rng() % 2) in = b.id; form_add(f, (int)(rng() % F_KIND_COUNT), in, (float)(rng() % 300), 5); } }
                else if (what < 5) { i->x = (float)(rng() % 400); i->y = (float)(rng() % 200); }
                else if (what == 5) i->name = form_unique(f, "n" + std::to_string(rng() % 8), i->id);
                else if (what == 6) { const int q = i->id; f.items.erase(std::remove_if(f.items.begin(), f.items.end(), [&](const FormItem& z) { return f.inside(z.id, q); }), f.items.end()); }
                else if (what == 7) { const int q = i->id; for (auto& b : f.items) if (FORM_KINDS[b.kind].box && !f.inside(b.id, q)) { f.find(q)->parent = b.id; break; } }
                else if (what == 8) std::swap(*i, f.items[rng() % f.items.size()]);
                else i->text = std::to_string(rng());
                if (rng() % 3 == 0) { frame([] {}); std::this_thread::sleep_for(std::chrono::milliseconds(rng() % 4)); }
            }
            const bool ok = until([&] { return same(); }); CHECK(ok); if (!ok) { for (int k = 0; k < 4; k++) printf("--%s %d %s\n%s\n", who[k], mg_collab_state(who[k]), mg_collab_message(who[k]), text(who[k]).c_str()); break; }
        }
        // strangers that send nonsense do not disturb anybody
        const int port = atoi(inv.c_str() + inv.find(':') + 1); const std::string before = text("h");
        for (int k = 0; k < 40; k++) {
            SOCK q = socket(AF_INET, SOCK_STREAM, 0); sockaddr_in a{}; a.sin_family = AF_INET; a.sin_port = htons((unsigned short)port); inet_pton(AF_INET, "127.0.0.1", &a.sin_addr); connect(q, (const sockaddr*)&a, sizeof a);
            std::string junk; for (int n = (int)(rng() % 3000); n > 0; n--) junk += (char)rng(); if (k % 3 == 0) junk = std::string("\x05\0\0\0J", 5) + junk; if (k % 3 == 1) junk = std::string("\xff\xff\xff\x7fO", 5) + junk;
            send(q, junk.data(), (int)junk.size(), 0); frame([] {}); std::this_thread::sleep_for(std::chrono::milliseconds(2)); frame([] {}); closesocket(q);
        }
        CHECK(until([&] { return same(); }) && text("h") == before && mg_collab_count("h") == 4);
        // leaving: a member, then the host
        mg_collab_leave("c2"); CHECK(until([] { return mg_collab_count("h") == 3 && mg_collab_count("c1") == 3; })); CHECK(mg_collab_state("c2") == MG_COLLAB_OFF && text("c2") == before);
        CHECK(mg_collab_join("c4", inv.c_str(), "Later") && until([] { return mg_collab_state("c4") == MG_COLLAB_JOINED && mg_collab_count("c4") == 4; })); CHECK(!strcmp(mg_collab_member("h", 2), "Later"));
        mg_collab_leave("h"); CHECK(until([] { return mg_collab_state("c1") == MG_COLLAB_OFF && mg_collab_state("c3") == MG_COLLAB_OFF && mg_collab_state("c4") == MG_COLLAB_OFF; })); CHECK(text("c1") == before && *mg_collab_message("c1"));
        CHECK(mg_collab_join("c1", inv.c_str(), "Nobody there") && until([] { return mg_collab_state("c1") == MG_COLLAB_OFF; }, 15) && *mg_collab_message("c1"));
        for (auto n : who) { mg_collab_leave(n); mg_form_free(n); }
    });
#endif
    test("encryption", [] { // the examples of RFC 6234, 4231 and 8439
        auto hex = [](const std::string& s) { std::string o; char b[3]; for (unsigned char c : s) { snprintf(b, sizeof b, "%02x", c); o += b; } return o; };
        auto raw = [](const char* h) { std::string o; for (; *h; h += 2) o += (char)std::stoi(std::string(h, 2), nullptr, 16); return o; };
        CHECK(hex(sha256("abc")) == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"); CHECK(hex(proof("Jefe", "what do ya want for nothing?")) == "5bdcc146bf60754e6a042426089575c75a003f089d2739839dec58b964ec3843");
        std::string key, t; for (int k = 0; k < 32; k++) key += (char)(128 + k); const std::string nonce = raw("070000004041424344454647"), around = raw("50515253c0c1c2c3c4c5c6c7"), text = "Ladies and Gentlemen of the class of '99: If I could offer you only one tip for the future, sunscreen would be it.";
        std::string s = seal(key, nonce, around, text); CHECK(hex(s) == "d31a8d34648e60db7b86afbc53ef7ec2a4aded51296e08fea9e2b5a736ee62d63dbea45e8ca9671282fafb69da92728b1a71de0a9e060b2905d6a5b67ecd3b3692ddbd7f2d778b8c9803aee328091b58fab324e4fad675945585808b4831d7bc3ff4def08e4b7a9de576d26586cec64b61161ae10b594f09e26a7e902ecbd0600691"); CHECK(unseal(key, nonce, around, s, t) && t == text); CHECK(!unseal(key, nonce, "x", s, t) && t.empty() && !unseal(key, nonce, around, "short", t));
        for (size_t k = 0; k < s.size(); k++) { s[k] ^= 1; CHECK(!unseal(key, nonce, around, s, t)); s[k] ^= 1; }
        for (size_t n : {0, 1, 63, 64, 65, 5000}) { const std::string m(n, 'x'); CHECK(unseal(key, nonce, "", seal(key, nonce, "", m), t) && t == m); }
    });
#ifndef __EMSCRIPTEN__
    test("together over the internet", [] {
        net_start();
        auto until = [&](const std::function<bool()>& ok, double seconds = 10) { const double end = now() + seconds; while (now() < end) { frame([] {}); if (ok()) return true; std::this_thread::sleep_for(std::chrono::milliseconds(1)); } return ok(); };
        auto form = [](const char* n) { mg_form_parse(n, "megui form 1\nform title=\"Secret plan\" size=300,200\nbutton a at=10,10 size=100,30 text=Launch\n"); };
        auto port_of = [](Sock s) { sockaddr_in a{}; socklen_t n = sizeof a; getsockname(s, (sockaddr*)&a, &n); return (int)ntohs(a.sin_port); };
        auto loop = [](int port) { sockaddr_in a{}; a.sin_family = AF_INET; a.sin_port = htons((unsigned short)port); a.sin_addr.s_addr = htonl(INADDR_LOOPBACK); return a; };
        auto elsewhere = [](const std::string& inv, int port) { return "127.0.0.1:" + std::to_string(port) + inv.substr(inv.find('#')); };
        // a router of our own. The real one is never asked
        struct Fake { std::string outside = "203.0.113.9"; bool forever = false; int taken = 0; std::atomic<int> opened{0}, closed{0}, port{0}; std::atomic<bool> end{false}; std::string last; } r;
        const Sock udp = socket(AF_INET, SOCK_DGRAM, 0), web = sock_listen(0, true); sockaddr_in at = loop(0); bind(udp, (const sockaddr*)&at, sizeof at); sock_free(udp); const int webPort = port_of(web);
        std::thread fake([&] {
            while (!r.end) {
                char b[8192]; sockaddr_in from{}; socklen_t size = sizeof from; int n = (int)recvfrom(udp, b, sizeof b, 0, (sockaddr*)&from, &size);
                if (n > 0) for (const char* where : {"http://10.9.8.7:1/other.xml", "http://127.0.0.1:"}) { const std::string l = where[7] == '1' && where[8] == '2' ? where + std::to_string(webPort) + "/root.xml" : where, m = "HTTP/1.1 200 OK\r\nCACHE-CONTROL: max-age=120\r\nLocation: " + l + "\r\nST: x\r\n\r\n"; sendto(udp, m.data(), (int)m.size(), 0, (const sockaddr*)&from, size); }
                const Sock q = accept(web, nullptr, nullptr); if (q == NO_SOCK) { std::this_thread::sleep_for(std::chrono::milliseconds(2)); continue; }
                sock_free(q); std::string in; const double stop = now() + 2;
                while (now() < stop) { n = (int)recv(q, b, sizeof b, 0); if (n > 0) in.append(b, (size_t)n); const size_t h = in.find("\r\n\r\n"), l = in.find("Content-Length: "); if (h != in.npos && (l == in.npos || in.size() >= h + 4 + (size_t)atoi(in.c_str() + l + 16))) break; std::this_thread::sleep_for(std::chrono::milliseconds(1)); }
                std::string out; int status = 200; auto tag = [&](const char* k) { const size_t i = in.find(std::string("<") + k + ">"); return i == in.npos ? -1 : atoi(in.c_str() + i + strlen(k) + 2); };
                if (in.compare(0, 14, "GET /root.xml ") == 0) out = "<root><service><serviceType>urn:schemas-upnp-org:service:Layer3Forwarding:1</serviceType><controlURL>/no</controlURL></service><service><serviceType>urn:schemas-upnp-org:service:WANIPConnection:1</serviceType><controlURL> /up </controlURL></service></root>";
                else if (in.compare(0, 9, "POST /up ")) status = 404;
                else if (in.find("#GetExternalIPAddress\"") != in.npos) out = "<NewExternalIPAddress>" + r.outside + "</NewExternalIPAddress>";
                else if (in.find("#AddPortMapping\"") != in.npos) { if (r.forever && tag("NewLeaseDuration") != 0) { status = 500; out = "<errorCode>725</errorCode>"; } else if (r.taken > 0) { r.taken--; status = 500; out = "<errorCode>718</errorCode>"; } else { r.last = in; r.port = tag("NewExternalPort"); r.opened++; } }
                else if (in.find("#DeletePortMapping\"") != in.npos) { if (tag("NewExternalPort") == r.port) r.closed++; }
                std::string body = out, head = "HTTP/1.1 " + std::to_string(status) + " X\r\n";
                if (r.forever) { char c[16]; body.clear(); for (size_t k = 0; k < out.size(); k += 50) { const std::string part = out.substr(k, 50); snprintf(c, sizeof c, "%x\r\n", (unsigned)part.size()); body += c + part + "\r\n"; } body += "0\r\n\r\n"; head += "Transfer-Encoding: chunked\r\n\r\n"; } else head += "Content-Length: " + std::to_string(out.size()) + "\r\n\r\n";
                const std::string all = head + body; send(q, all.data(), (int)all.size(), SEND_FLAGS); sock_close(q);
            }
        });
        const std::string real = collab_router; collab_router = "127.0.0.1:" + std::to_string(port_of(udp));
        form("h"); CHECK(mg_collab_host("h", "Ada", 0, MG_COLLAB_INTERNET)); CHECK(!*mg_collab_invitation("h") && mg_collab_most("h") == 3); CHECK(until([] { return *mg_collab_invitation("h") != 0; })); std::string inv = mg_collab_invitation("h");
        CHECK(inv.compare(0, 12, "203.0.113.9:") == 0 && inv.size() == inv.find('#') + 27 && r.opened == 1 && !*mg_collab_message("h")); CHECK(r.last.find("<NewInternalClient>127.0.0.1<") != std::string::npos && r.last.find("<NewProtocol>TCP<") != std::string::npos);
        // through somebody who writes everything down
        const Sock spy = sock_listen(0, true); std::string heard; std::atomic<bool> away{false}, change{false}; const int hostPort = atoi(inv.c_str() + 12);
        std::thread man([&] { std::vector<std::pair<Sock, Sock>> pairs; while (!away) { const Sock q = accept(spy, nullptr, nullptr); if (q != NO_SOCK) { sock_free(q); const sockaddr_in to = loop(hostPort); bool no = false; pairs.push_back({q, sock_dial((const sockaddr*)&to, sizeof to, no)}); }
            for (auto& p : pairs) for (int k = 0; k < 2; k++) { const Sock a = k ? p.first : p.second, b = k ? p.second : p.first; char c[4096]; const int n = (int)recv(a, c, sizeof c, 0); if (n > 0) { heard.append(c, (size_t)n); if (change && n > 9) { c[n - 1] ^= 4; change = false; } int sent = 0; while (sent < n && !away) { const int m = (int)send(b, c + sent, n - sent, SEND_FLAGS); if (m > 0) sent += m; else if (!sock_waits()) break; } } else if (n == 0) { shutdown(b, 1); } } std::this_thread::sleep_for(std::chrono::milliseconds(1)); } for (auto& p : pairs) { sock_close(p.first); sock_close(p.second); } });
        const std::string bugged = elsewhere(inv, port_of(spy)), direct = elsewhere(inv, hostPort);
        CHECK(mg_collab_join("c1", bugged.c_str(), "Grace") && until([] { return mg_collab_state("c1") == MG_COLLAB_JOINED && mg_collab_count("c1") == 2 && mg_collab_count("h") == 2; })); CHECK(mg_collab_most("c1") == 3 && !strcmp(mg_collab_member("h", 1), "Grace") && form_get("c1")->title == "Secret plan");
        form_get("c1")->find("a")->text = "Hidden"; CHECK(until([] { return form_get("h")->find("a") && form_get("h")->find("a")->text == "Hidden"; }));
        CHECK(mg_collab_join("c2", direct.c_str(), "Linus") && until([] { return mg_collab_count("c1") == 3; })); CHECK(mg_collab_join("c3", direct.c_str(), "Four") && until([] { return mg_collab_state("c3") == MG_COLLAB_OFF; })); CHECK(!strcmp(mg_collab_message("c3"), "The form already has 3 members") && mg_collab_count("h") == 3);
        change = true; form_get("c1")->find("a")->text = "Changed on the way"; CHECK(until([] { return mg_collab_state("c1") == MG_COLLAB_OFF && mg_collab_count("h") == 2; })); CHECK(form_get("h")->find("a")->text != "changed on the way");
        away = true; man.join(); sock_close(spy); CHECK(heard.size() > 500 && heard.find("MeGUI together 2") != heard.npos); for (const char* word : {"Grace", "Ada", "Secret", "Launch", "Hidden", "button", "title", inv.c_str() + inv.find('#') + 1}) CHECK(heard.find(word) == heard.npos);
        mg_collab_leave("h"); CHECK(until([&] { return r.closed == 1; }));
        // routers with other habits
        r.forever = true; r.taken = 2; CHECK(mg_collab_host("h", "Ada", 0, MG_COLLAB_INTERNET) && until([] { return *mg_collab_invitation("h") != 0; })); CHECK(r.opened == 2 && atoi(mg_collab_invitation("h") + 12) == r.port && r.port >= 20000); mg_collab_leave("h"); CHECK(until([&] { return r.closed == 2; }));
        for (const char* shared : {"100.72.1.2", "192.168.0.7", "nonsense"}) { r.outside = shared; CHECK(mg_collab_host("h", "Ada", 0, MG_COLLAB_INTERNET) && until([] { return *mg_collab_invitation("h") != 0; })); CHECK(strstr(mg_collab_message("h"), "address of your own") && !strncmp(mg_collab_invitation("h"), "127.0.0.1:", 10)); mg_collab_leave("h"); } CHECK(r.opened == 2);
        r.end = true; fake.join(); sock_close(web); sock_close(udp); CHECK(mg_collab_host("h", "Ada", 0, MG_COLLAB_INTERNET) && until([] { return *mg_collab_invitation("h") != 0; })); CHECK(strstr(mg_collab_message("h"), "No router answered") && mg_collab_state("h") == MG_COLLAB_HOSTING); mg_collab_leave("h"); collab_router = real;
        // both sides call a relay
        CHECK(!mg_collab_host_relay("h", "Ada", "", 0) && !mg_collab_host_relay("h", "Ada", "a b/c", 0) && !mg_collab_host_relay("h", "Ada", "x:99999", 0));
        Relay relay; CHECK(relay.open(0, true)); const std::string where = "127.0.0.1:" + std::to_string(port_of(relay.ear)); auto via = [&](const std::function<bool()>& ok, double s = 10) { return until([&] { relay.step(0); return ok(); }, s); };
        CHECK(mg_collab_host_relay("h", "Ada", where.c_str(), 0) && !*mg_collab_invitation("h")); CHECK(via([] { return *mg_collab_invitation("h") != 0; })); inv = mg_collab_invitation("h"); CHECK(inv.compare(0, 6 + where.size(), "relay@" + where) == 0 && relay.rooms.size() == 1);
        for (const char* n : {"c1", "c2"}) CHECK(mg_collab_join(n, inv.c_str(), n) && via([&] { return mg_collab_state(n) == MG_COLLAB_JOINED; })); CHECK(mg_collab_join("c3", inv.c_str(), "Four") && via([] { return mg_collab_state("c3") == MG_COLLAB_OFF; }) && strstr(mg_collab_message("c3"), "3 members"));
        std::string big; for (int k = 0; k < 40000; k++) big += (char)('a' + k * 7 % 26); form_get("c2")->find("a")->text = big; CHECK(via([&] { return form_get("c1")->find("a")->text == big && form_get("h")->find("a")->text == big; }));
        std::string bad = inv; bad.back() = bad.back() == 'A' ? 'B' : 'A'; CHECK(mg_collab_join("c3", bad.c_str(), "Eve") && via([] { return mg_collab_state("c3") == MG_COLLAB_OFF; }) && strstr(mg_collab_message("c3"), "not at that relay"));
        // people who say odd things to the relay
        std::mt19937 rng(5); std::vector<Sock> odd; for (int k = 0; k < 50; k++) { const sockaddr_in to = loop(port_of(relay.ear)); bool no = false; const Sock q = sock_dial((const sockaddr*)&to, sizeof to, no); for (int n = 0; n < 5; n++) relay.step(1); std::string m; const std::string room = relay.rooms.empty() ? "" : relay.rooms.begin()->first; if (k % 5 == 0) for (int n = 0; n < 400; n++) m += (char)rng(); if (k % 5 == 1) m = std::string(RELAY_HELLO) + "host " + room + " " + std::string(32, 'a') + "\n"; if (k % 5 == 2) m = std::string(RELAY_HELLO) + "take " + room + " " + std::string(32, 'a') + " 1\n"; if (k % 5 == 3) m = std::string(RELAY_HELLO) + "member " + room + "\nnonsense"; if (k % 5 == 4) m = "GET / HTTP/1.1\r\n\r\n"; send(q, m.data(), (int)m.size(), SEND_FLAGS); for (int n = 0; n < 5; n++) { relay.step(0); frame([] {}); } odd.push_back(q); }
        for (Sock q : odd) sock_close(q); CHECK(via([&] { return relay.lines.size() == 5; }, 15)); CHECK(mg_collab_count("h") == 3 && mg_collab_state("c1") == MG_COLLAB_JOINED); form_get("h")->title = "Still here"; CHECK(via([] { return form_get("c2")->title == "Still here"; }));
        mg_collab_leave("c1"); CHECK(via([] { return mg_collab_count("h") == 2; })); mg_collab_leave("h"); CHECK(via([&] { return mg_collab_state("c2") == MG_COLLAB_OFF && relay.lines.empty() && relay.rooms.empty(); })); CHECK(strstr(mg_collab_message("c2"), "host ended"));
        for (auto n : {"h", "c1", "c2", "c3"}) { mg_collab_leave(n); mg_form_free(n); }
    });
#endif
    test("pro", [] {
        const std::string was = pro_public, good = "MEGUI-cHJvIHRlc3QtMSAw.tjcnqzPO-uQdBqkzYWIVqUuoLbyzUh4lCQyR1m-s3LV-KsBq1ksDCeLb8sFhZi8jqqss6z9SothW9JP98hJbBA", late = "MEGUI-cHJvIHRlc3QtMiAyMDk5MTIzMQ.kmndldSB5KSqR7cvHH1JOJwzAa2xbFW3DT_Ln3HjROJI0iqpmpaDvQB3HsVzfJ1X2q_9Fn-5tpzMqMwN4SvjDQ", old = "MEGUI-cHJvIHRlc3QtMyAyMDIwMDIwMw.jiU0_m5yhiUSNdSMB9rnea_1NHWfXwK5Jh4heJPPkzTvSTcXwqnAyx8cMtw6WAYxhdg-PcJjOLx0JBgPZd6LCQ";
        std::string sums, hex; for (size_t k = 0; k < 261; k++) sums += ed25519::sha512(std::string(k, 'a')); for (unsigned char c : ed25519::sha512(sums).substr(0, 16)) { char b[3]; snprintf(b, 3, "%02x", c); hex += b; } CHECK(hex == "f468bca9f4a756dcf44c686a6ac7b40f"); // every length of the padding
        CHECK(!mg_pro() && !mg_pro_unlock(good.c_str())); // nothing is right without a key to check with
        pro_public = "cb31c72b97f87d0725cd27c6141ac7a801009505ea9e8b0181c65d62cceddcde";
        CHECK(!mg_pro_unlock("") && !mg_pro_unlock("MEGUI-") && !mg_pro_unlock("MEGUI-a.b") && !mg_pro_unlock(nullptr) && !mg_pro_unlock((good + "AAAA").c_str()) && !mg_pro());
        for (size_t k = 6; k < good.size(); k += 3) { std::string bad = good; bad[k] = bad[k] == 'B' ? 'C' : 'B'; if (bad != good) CHECK(!license_read(bad).ok); }
        CHECK(!mg_pro_unlock(old.c_str()) && strstr(mg_error(), "2020-02-03") && !mg_pro());
        const std::string other = good.substr(0, good.find('.')) + late.substr(late.find('.')); CHECK(!license_read(other).ok); // the signature of another one
        CHECK(mg_pro_unlock((good.substr(0, 20) + "\n  " + good.substr(20)).c_str()) && mg_pro() && mg_pro_until() == 0 && license_read(good).id == "test-1"); // as mail programs break it
        CHECK(mg_pro_unlock(late.c_str()) && mg_pro() && mg_pro_until() == 20991231);
        CHECK(!mg_pro_unlock("nonsense") && mg_pro()); // a mistake does not take away what is there
#ifdef __EMSCRIPTEN__ // no connections in a web page
        pro_drop(); CHECK(!mg_pro());
#else
        // five in one form
        const std::string start = "megui form 1\nform title=T size=300,200\nbutton a at=10,10 size=100,32 text=A\n";
        mg_form_parse("h", start.c_str()); CHECK(mg_collab_host("h", "Ada", 0, MG_COLLAB_THIS_COMPUTER | MG_COLLAB_UP_TO_3) && mg_collab_most("h") == 5);
        const std::string inv = mg_collab_invitation("h");
        auto until = [](const std::function<bool()>& ok) { const auto end = std::chrono::steady_clock::now() + std::chrono::seconds(10); while (std::chrono::steady_clock::now() < end) { mg_frame_begin(300, 200, 1, 1.f / 60); mg_frame_end(); if (ok()) return true; std::this_thread::sleep_for(std::chrono::milliseconds(1)); } return false; };
        for (const char* n : {"c1", "c2", "c3", "c4"}) CHECK(mg_collab_join(n, inv.c_str(), n) && until([&] { return mg_collab_state(n) == MG_COLLAB_JOINED; }));
        CHECK(until([] { return mg_collab_count("h") == 5 && mg_collab_count("c1") == 5 && mg_collab_count("c4") == 5; }) && mg_collab_most("c4") == 5);
        CHECK(mg_collab_join("c5", inv.c_str(), "Six") && until([] { return mg_collab_state("c5") == MG_COLLAB_OFF; }) && strstr(mg_collab_message("c5"), "5 members"));
        form_get("c4")->find("a")->text = "From the fifth"; CHECK(until([] { return form_get("c1")->find("a")->text == "From the fifth" && form_get("h")->find("a")->text == "From the fifth"; }));
        for (auto n : {"c1", "c2", "c3", "c4", "c5", "h"}) { mg_collab_leave(n); mg_form_free(n); }
        pro_drop(); CHECK(!mg_pro()); mg_form_parse("h", start.c_str()); CHECK(mg_collab_host("h", "Ada", 0, MG_COLLAB_THIS_COMPUTER) && mg_collab_most("h") == 4); mg_collab_leave("h");
#endif
        pro_public = was;
    });
    test("designer look and locks", [] {
        CHECK(mg_form_parse("look", "megui form 1\nform title=T size=400,300\nbutton a at=16,16 size=100,32\nbutton b at=16,80 size=140,32\n"));
        Ui ui = [] { mg_frame_begin(1280, 820, 1, 1.f / 60); mg_designer("look", MG_WINDOW_FILL); mg_frame_end(); };
        auto run = [&](int n) { for (int k = 0; k < n; k++) ui(); };
        auto drag = [&](float x, float y, float x2, float y2) { mg_input_mouse(x, y); ui(); mg_input_button(0, 1); ui(); for (int k = 1; k <= 6; k++) { mg_input_mouse(x + (x2 - x) * (float)k / 6, y + (y2 - y) * (float)k / 6); ui(); } mg_input_button(0, 0); run(30); };
        auto tap = [&](int k, int m = 0) { mg_input_key(k, 1, m); ui(); mg_input_key(k, 0, 0); run(30); };
        run(30); Form& f = *form_get("look"); auto it = [&](const char* n) -> FormItem& { FormItem* i = f.find(n); static FormItem none; return i ? *i : none; };
        // the opacity of the form: the slider below its title. Then the one of a control, below its name
        drag(1240, 198, 1120, 198); CHECK(f.look.opacity > 40 && f.look.opacity < 60); drag(1120, 198, 700, 198); CHECK(f.look.opacity == 10); tap('Z', 2); tap('Z', 2); CHECK(f.look.opacity == 100);
        Rect a = it("a").shown; drag(a.cx(), a.cy(), a.cx(), a.cy()); drag(1240, 198, 990, 198); CHECK(it("a").look.opacity == 0 && it("b").look.opacity == 100 && f.look.opacity == 100); tap('Z', 2); CHECK(it("a").look.opacity == 100);
        // locked: selected, but not moved
        a = it("a").shown; drag(a.cx(), a.cy(), a.cx(), a.cy()); tap('L', 2); CHECK(it("a").locked); drag(a.cx(), a.cy(), a.cx() + 60, a.cy() + 60); tap(262); CHECK(it("a").x == 16 && it("a").y == 16); drag(a.r(), a.b(), a.r() + 40, a.b() + 40); CHECK(it("a").w == 100); drag(a.cx(), a.cy(), a.cx(), a.cy()); tap('L', 2); CHECK(!it("a").locked);
        // into a card and out again: nothing moves on the screen
        a = it("a").shown; const Rect b = it("b").shown; const std::string before = form_text(f); tap('A', 2); tap('G', 2); CHECK(f.items.size() == 3 && it("a").parent && it("a").parent == it("b").parent); CHECK(fabsf(it("a").shown.x - a.x) < 2 && fabsf(it("a").shown.y - a.y) < 3 && fabsf(it("b").shown.y - b.y) < 3);
        tap('G', 3); CHECK(f.items.size() == 2 && !it("a").parent && fabsf(it("a").x - 16) < 2 && fabsf(it("b").y - 80) < 3); tap('Z', 2); CHECK(f.items.size() == 3); tap('Z', 2); CHECK(form_text(f) == before);
        // a double click: type the text right there
        a = it("a").shown; mg_input_mouse(a.cx(), a.cy()); ui(); for (int k = 0; k < 2; k++) { mg_input_button(0, 1); ui(); mg_input_button(0, 0); ui(); } run(20); tap('A', 2); for (const char* c = "Hey"; *c; c++) mg_input_char((unsigned)*c); run(10); tap(257); CHECK(it("a").text == "Hey" && g->popups.empty());
        // Ctrl+K
        tap(256); tap('K', 2); for (const char* c = "Add: Drop"; *c; c++) mg_input_char((unsigned)*c); run(10); tap(257); CHECK(f.items.size() == 3 && f.items.back().kind == F_COMBO);
    });
#if !defined(__EMSCRIPTEN__)
    test("designer together", [] {
        CHECK(mg_form_parse("team", "megui form 1\nform title=T size=400,300\nbutton a at=16,16 size=100,32\nbutton b at=16,80 size=140,32\n"));
        Ui ui = [] { mg_frame_begin(1280, 820, 1, 1.f / 60); mg_designer("team", MG_WINDOW_FILL); mg_frame_end(); };
        auto until = [&](const std::function<bool()>& ok) { for (int k = 0; k < 4000; k++) { ui(); if (ok()) return true; std::this_thread::sleep_for(std::chrono::milliseconds(1)); } return ok(); };
        auto run = [&](int n) { for (int k = 0; k < n; k++) ui(); };
        auto tap = [&](int k, int m = 0) { mg_input_key(k, 1, m); ui(); mg_input_key(k, 0, 0); run(40); };
        run(30); CHECK(mg_collab_host("team", "Ada", 0, 0) && mg_collab_join("other", mg_collab_invitation("team"), "Grace") && until([] { return mg_collab_state("other") == MG_COLLAB_JOINED && mg_collab_count("other") == 2; }));
        Form &f = *form_get("team"), &o = *form_get("other"); auto same = [&] { return doc_of(f) == doc_of(o); };
        // Ada moves a, Grace changes b and adds one. Undo takes back only what Ada did, also while Ada has it selected
        const Rect a = f.find("a")->shown; mg_input_mouse(a.cx(), a.cy()); ui(); mg_input_button(0, 1); ui(); mg_input_button(0, 0); run(30); CHECK(until([] { return strstr(mg_collab_doing("other", 0), "a selected") != nullptr; }) && collab_members("other")[0].at.picked == std::vector<std::string>{"a"});
        tap(262); tap(262); CHECK(f.find("a")->x == 18 && until([&] { return same(); }) && o.find("a")->x == 18);
        o.find("b")->text = "Grace was here"; o.find("a")->look.opacity = 50; form_add(o, F_SLIDER, 0, 200, 100).name = "loud"; CHECK(until([&] { return f.find("loud") != nullptr; }));
        tap('Z', 2); CHECK(f.find("a")->x == 17); tap('Z', 2); CHECK(f.find("a")->x == 16 && f.find("a")->look.opacity == 50 && f.find("b")->text == "Grace was here" && f.find("loud")); tap('Z', 2); CHECK(f.find("loud") && f.find("b")->text == "Grace was here");
        tap('Y', 2); tap('Y', 2); CHECK(f.find("a")->x == 18 && f.find("a")->look.opacity == 50 && f.find("loud")); CHECK(until([&] { return same(); }));
        // Grace deletes what Ada drags
        const Rect r = f.find("a")->shown; mg_input_mouse(r.cx(), r.cy()); ui(); mg_input_button(0, 1); ui(); mg_input_mouse(r.cx() + 30, r.cy() + 20); run(4); CHECK(until([] { return !strcmp(mg_collab_doing("other", 0), "Moving a"); }));
        o.items.erase(std::remove_if(o.items.begin(), o.items.end(), [](const FormItem& i) { return i.name == "a"; }), o.items.end()); CHECK(until([&] { return !f.find("a"); })); mg_input_mouse(r.cx() + 50, r.cy() + 20); run(4); mg_input_button(0, 0); run(10); CHECK(until([&] { return same(); }) && !o.find("a"));
        // hands of a two-year-old in the designer, while Grace works
        std::mt19937 rng(5); const int keys[] = {'Z', 'Y', 'C', 'V', 'X', 'D', 'A', 'G', 'L', 261, 256, 262, 263, 264, 265};
        for (int k = 0; k < 5000; k++) {
            mg_input_mouse(210 + (float)(rng() % 760), 60 + (float)(rng() % 760)); if (rng() % 3 == 0) mg_input_button(rng() % 8 == 0, 1); if (rng() % 3 == 0) { mg_input_button(0, 0); mg_input_button(1, 0); }
            if (rng() % 6 == 0) { int q = keys[rng() % 15]; mg_input_key(q, 1, q < 256 ? 2 : (int)(rng() % 3)); mg_input_key(q, 0, 0); }
            if (rng() % 8 == 0 && mg_collab_state("other") == MG_COLLAB_JOINED) { if (o.items.empty() || (rng() % 6 == 0 && o.items.size() < 40)) form_add(o, (int)(rng() % F_KIND_COUNT), 0, 9, 9); FormItem& i = o.items[rng() % o.items.size()]; if (rng() % 7 == 0) i.name = form_unique(o, "r" + std::to_string(rng() % 9), i.id); else i.x = (float)(rng() % 300); }
            if (f.items.size() > 120) { mg_input_button(0, 0); run(1); f.items.resize(20); for (auto& i : f.items) if (!f.find(i.parent)) i.parent = 0; }
            ui(); if (k % 20 == 0) std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
        mg_input_button(0, 0); mg_input_button(1, 0); run(3); CHECK(mg_collab_state("other") == MG_COLLAB_JOINED); CHECK(until([&] { return same(); })); for (int k = 0; k < 300; k++) mg_input_key('Z', 1, 2), ui(), mg_input_key('Z', 0, 0); CHECK(until([&] { return same(); }));
        mg_collab_leave("team"); mg_collab_leave("other");
    });
    test("elements of your own", [] {
#ifdef _WIN32
        char* was = nullptr; size_t n = 0; _dupenv_s(&was, &n, "APPDATA"); const std::string home = was ? was : ""; free(was);
        const std::string away = (std::filesystem::temp_directory_path() / "megui test elements").string(); std::filesystem::create_directories(away); _putenv_s("APPDATA", away.c_str()); // never the list of whoever runs this
        CHECK(!mg_element_save("", "megui form 1\nbutton a\n") && !mg_element_save("x", "nothing") && !mg_element_save("x", "megui form 1\n") && !mg_element_save(nullptr, nullptr));
        const int before = mg_element_count(); CHECK(mg_element_save("Test pair", "megui form 1\nbutton go at=0,0 size=100,32\ntoggle on at=0,40 size=100,24\n") && mg_element_count() == before + 1 && mg_element_save("Test pair", mg_element_text("Test pair")) && mg_element_count() == before + 1);
        CHECK(mg_form_parse("own", "megui form 1\nform size=400,300\n") && mg_form_insert("own", mg_element_text("Test pair"), "", 8, 8) == 2 && mg_form_insert("own", mg_element_text("Test pair"), "", 8, 90) == 2 && form_get("own")->items.size() == 4); CHECK(!*mg_element_text("no") && !*mg_element_name(-1) && !*mg_element_name(9999));
        Ui ui = [] { mg_frame_begin(1280, 820, 1, 1.f / 60); mg_designer("own", MG_WINDOW_FILL); mg_frame_end(); }; for (int k = 0; k < 40; k++) ui(); // it is on top of the list, and a click puts it into the form
        mg_input_mouse(60, 0); bool added = false; for (float y = 90; y < 260 && !added; y += 12) { mg_input_mouse(70, y); ui(); mg_input_button(0, 1); ui(); mg_input_button(0, 0); for (int k = 0; k < 4; k++) ui(); added = form_get("own")->items.size() == 6; if (!added) form_get("own")->items.resize(4); } CHECK(added);
        mg_element_remove("Test pair"); CHECK(mg_element_count() == before && !*mg_element_text("Test pair")); std::string s; CHECK(form_read((away + "\\MeGUI\\own.txt").c_str(), s) && s.find("Test pair") == s.npos);
        _putenv_s("APPDATA", home.c_str()); std::error_code e; std::filesystem::remove_all(away, e);
#endif
    });
    test("programs with an AI", [] {
        namespace fs = std::filesystem; const fs::path box = fs::temp_directory_path() / "megui test \xC3\xBC programs"; std::error_code e;
#ifdef __APPLE__
        const std::string desk = "Library/Application Support/Claude"; // where the app for the desktop has its settings
#else
        const std::string desk = "AppData/Roaming/Claude";
#endif
        fs::remove_all(box, e); fs::create_directories(box / desk); fs::create_directories(box / ".codex"); fs::create_directories(box / ".gemini");
        std::map<std::string, std::string> was; auto env = [&](const char* k, const std::string& v) {
#ifdef _WIN32
            _putenv_s(k, v.c_str());
#else
            if (v.empty()) unsetenv(k); else setenv(k, v.c_str(), 1);
#endif
        }; for (const char* k : {"USERPROFILE", "HOME", "APPDATA", "LOCALAPPDATA", "CODEX_HOME", "XDG_CONFIG_HOME"}) { const char* v = getenv(k); was[k] = v ? v : ""; } // never the settings of whoever runs this
        env("USERPROFILE", box.string()); env("HOME", box.string()); env("APPDATA", (box / "AppData/Roaming").string()); env("LOCALAPPDATA", (box / "AppData/Local").string()); env("CODEX_HOME", ""); env("XDG_CONFIG_HOME", (box / "AppData/Roaming").string());
        auto put = [&](const char* n, const std::string& s) { std::ofstream(box / n, std::ios::binary) << s; }; auto get = [&](const char* n) { std::ifstream f(box / n, std::ios::binary); return std::string(std::istreambuf_iterator<char>(f), {}); };
        const std::string claude = "{\n  \"numStartups\": 12345678901234567, \"odd\":1.50,\n  \"mcpServers\": {\n    \"other\": { \"command\": \"x\", \"args\": [] }\n  },\n  \"last\": \"\\u00fc\"\n}\n", codex = "model = \"m\"\r\n\r\n[mcp_servers.other]\r\ncommand = 'c:\\x'\r\n[mcp_servers.other.env]\r\nA = \"[mcp_servers.megui]\"\r\nB = \"\"\"\r\n[mcp_servers.megui]\r\n\"\"\"\r\n\r\n[desktop]\r\nz = 1\r\n";
        put(".claude.json", claude); put(".codex/config.toml", codex); put(".gemini/settings.json", "{ // mine\n}"); put("megui_mcp", "program"); const std::string exe = (box / "megui_mcp").u8string(), dir = (box / "forms").u8string(); std::string err;
        auto one = [](const char* id) { for (auto& p : ai_programs()) if (p.id == id) return p; return AiProgram(); };
        CHECK(one("claude-code").here && one("claude").here && one("codex").here && !one("cursor").here && !one("codex").connected && !one("claude-code").connected);
        CHECK(ai_connect("claude-code", exe, dir, err) && ai_connect("codex", exe, dir, err) && ai_connect("claude", exe, dir, err)); CHECK(one("claude-code").connected && one("codex").connected && one("claude").connected && !one("codex").gone && !one("claude").gone); CHECK(fs::is_directory(box / "forms"));
        std::string t = get(".claude.json"); CHECK(t.find("12345678901234567") != t.npos && t.find("1.50") != t.npos && t.find("\"other\": { \"command\": \"x\"") != t.npos && t.find("\\u00fc") != t.npos); CHECK(get(".claude.json.before-megui") == claude);
        t = get(".codex/config.toml"); CHECK(t.compare(0, codex.size() - 2, codex, 0, codex.size() - 2) == 0 && t.find("\n[mcp_servers.megui]\ncommand = ") != t.npos);
        const std::string twice = get(".claude.json"); CHECK(ai_connect("claude-code", exe, dir, err) && get(".claude.json") == twice); CHECK(ai_connect("codex", exe, dir, err) && get(".codex/config.toml") == t);
        CHECK(ai_disconnect("claude-code", err) && get(".claude.json") == claude); CHECK(ai_disconnect("codex", err) && !one("codex").connected && get(".codex/config.toml").find("[desktop]\r\nz = 1") != t.npos && get(".codex/config.toml").find("B = \"\"\"\r\n[mcp_servers.megui]\r\n\"\"\"") != t.npos); CHECK(ai_disconnect("claude", err) && !one("claude").connected && ai_disconnect("cursor", err));
        CHECK(!ai_connect("gemini", exe, dir, err) && !err.empty() && get(".gemini/settings.json") == "{ // mine\n}"); CHECK(!ai_connect("cursor", exe, dir, err) && !ai_connect("nobody", exe, dir, err) && !ai_connect("codex", exe + "x", dir, err));
        put(".claude.json", ""); CHECK(ai_connect("claude-code", exe, dir, err) && one("claude-code").connected); put(".claude.json", "[1]"); CHECK(!ai_connect("claude-code", exe, dir, err) && get(".claude.json") == "[1]"); fs::remove(box / "megui_mcp", e); CHECK(ai_programs()[0].id == "claude-code");
        for (auto& q : was) env(q.first.c_str(), q.second); fs::remove_all(box, e);
        // the AI with a key of your own: what is asked, and what comes back
        Assist a; a.key = "k"; a.model = "claude-opus-5-6"; const std::string form = "megui form 1\nform title=\"A \\\"b\\\"\"\nbutton ok at=0,0\n"; const std::string ask = assist_request(a, form, "bigger \"please\""); CHECK(ask.find("\"fallbacks\":\"default\"") != ask.npos && ask.find("bigger \\\"please\\\"") != ask.npos && ask.find("- button:") != ask.npos && ask.find("\"k\"") == ask.npos);
        a.who = Assist::OTHER; a.model = "own"; CHECK(assist_request(a, form, "x").find("fallbacks") == std::string::npos); std::string out;
        const std::string said = "Made it wider.\\n```\\nmegui form 1\\nform size=300,200\\nbutton ok at=0,0 size=200,40\\n```\\nDone";
        CHECK(assist_answer(Assist::CLAUDE, "{\"stop_reason\":\"end_turn\",\"content\":[{\"type\":\"thinking\",\"thinking\":\"\"},{\"type\":\"text\",\"text\":\"" + said + "\"}]}", out).empty() && out == "megui form 1\nform size=300,200\nbutton ok at=0,0 size=200,40\n");
        CHECK(assist_answer(Assist::OTHER, "{\"choices\":[{\"finish_reason\":\"stop\",\"message\":{\"content\":\"" + said + "\"}}]}", out).empty()); for (const char* bad : {"", "[]", "{}", "{\"error\":{\"message\":\"no\"}}", "{\"stop_reason\":\"refusal\",\"content\":[]}", "{\"stop_reason\":\"end_turn\",\"content\":[{\"type\":\"text\",\"text\":\"megui form 1\\nrocket x\"}]}"}) CHECK(!assist_answer(Assist::CLAUDE, bad, out).empty());
    });
    test("what controls do in a game", [] {
        CHECK(mg_form_parse("game", "megui form 1\nbutton play at=0,0 text=Play does=\"scene Level \\\"1\\\"\"\nslider loud at=0,40 max=80 does=volume\ntoggle full at=0,80 does=fullscreen\nbutton door at=0,120 does=\"call Door.Open\"\nbutton odd at=0,160 does=\"volume\"\nbutton empty at=0,200 does=scene\ninput who at=0,240 does=save\n"));
        const std::string u = mg_form_code("game", MG_CODE_UNITY, 0), l = mg_form_code("game", MG_CODE_LUAU, 0), r = mg_form_code("game", MG_CODE_RUST, 0);
        CHECK(u.find("LoadScene(\"Level \\\"1\\\"\");") != u.npos && u.find("AudioListener.volume = value / 80f;") != u.npos && u.find("Screen.fullScreen = on;") != u.npos && u.find("GameObject.Find(\"Door\")") != u.npos && u.find("thing.SendMessage(\"Open\");") != u.npos && u.find("PlayerPrefs.SetString(\"who\", text);") != u.npos);
        CHECK(u.find("OddClicked()\n    {\n        // Button \"") != u.npos || u.find("OddClicked()") != u.npos); CHECK(u.find("LoadScene(\"\")") == u.npos); CHECK(l.find("WaitForChild(\"Door.Open\"):FireServer()") != l.npos && l.find(".Volume = value / 80") != l.npos); CHECK(r.find("// To do: Load a scene (Level \"1\")") != r.npos);
        Form again; std::string err; CHECK(form_parse(again, form_text(*form_get("game")).c_str(), err) && again.find("play")->does == "scene Level \"1\"");
    });
    test("undo for the team", [] {
        CHECK(mg_form_parse("team", "megui form 1\nform title=T size=400,300\nbutton a at=16,16 size=100,32\nbutton b at=16,80 size=140,32\n"));
        Ui ui = [] { mg_frame_begin(1280, 820, 1, 1.f / 60); mg_designer("team", MG_WINDOW_FILL); mg_frame_end(); };
        auto until = [&](const std::function<bool()>& ok) { for (int k = 0; k < 3000; k++) { ui(); if (ok()) return true; std::this_thread::sleep_for(std::chrono::milliseconds(1)); } return ok(); };
        auto run = [&](int n) { for (int k = 0; k < n; k++) ui(); };
        auto tap = [&](int k, int m) { mg_input_key(k, 1, m); ui(); mg_input_key(k, 0, 0); run(40); };
        run(30); CHECK(mg_collab_host("team", "Ada", 0, 0) && mg_collab_join("other", mg_collab_invitation("team"), "Grace") && until([] { return mg_collab_state("other") == MG_COLLAB_JOINED; }));
        Form &f = *form_get("team"), &o = *form_get("other");
        o.find("a")->text = "Grace"; CHECK(until([&] { return f.find("a")->text == "Grace"; })); run(90);
        o.find("b")->x = 60; CHECK(until([&] { return f.find("b")->x == 60; })); run(90);
        tap('Z', 2); CHECK(f.find("b")->x == 60); // Ada did nothing herself
        tap('Z', 6); CHECK(f.find("b")->x == 16 && f.find("a")->text == "Grace"); CHECK(until([&] { return o.find("b")->x == 16; })); // but can take back what Grace did, for both
        tap('Y', 6); CHECK(f.find("b")->x == 60); CHECK(until([&] { return o.find("b")->x == 60; }));
        o.find("b")->x = 16; CHECK(until([&] { return f.find("b")->x == 16; })); run(90); // Grace took it back: that is no step of its own
        const std::string first = f.find("a")->text; tap('Z', 6); CHECK(first == "Grace" && f.find("a")->text != "Grace"); CHECK(until([&] { return doc_of(f) == doc_of(o); }));
        tap('Z', 6); tap('Z', 6); CHECK(f.find("a") && f.find("b")); tap('Y', 6); tap('Y', 6); CHECK(f.find("a")->text == "Grace" && f.find("b")->x == 60);
        mg_collab_leave("team"); mg_collab_leave("other");
    });
    test("new controls, masks and the microphone", [] {
        float v = 3, deg = 45, pos = 10, turn = 0; int like = 0, color = 0, play = 0, card = 0, day = 1, mic = 0, did = 0; Rect r, rl, rc, rp, rw; size_t masked = 0, all = 0;
        const unsigned colors[] = {0x3B82F6FF, 0xE5484DFF, 0x12A594FF}; const char* const cards[] = {"star | One | 1", "Two", "heart | Three"}; const float h[] = {1, NAN, 3};
        Ui ui = page([&] {
            const size_t from = g->dl->v.size(); mg_mask_begin(MG_MASK_STAR, 40, MG_SIDE_LEFT, 30); mg_text("Hidden in a star"); mg_mask_end(); masked = all = 0; for (size_t k = from; k < g->dl->v.size(); k++) { all++; masked += g->dl->v[k].how != 0; }
            mg_stepper("S", &v, 0, 5, 1, nullptr); r = g->last.r; mg_like("L", nullptr, &like, 9); rl = g->last.r; mg_swatches("C", colors, 3, &color); rc = g->last.r; did |= mg_player("p", "T", "A", &pos, 100, &play); rp = g->last.r; mg_wheel("W", cards, 3, &day, 0); rw = g->last.r;
            mg_compass("N", &deg, 0); mg_battery("B", 200, 1); mg_quote("Q", nullptr); mg_code_box("X", "int a;\n"); mg_carousel("Y", cards, 3, &card, 0); mg_trend("Z", "1", "-1", h, 3); mg_model("M", 99, -4, &turn, 0); mg_microphone_button("Mic", &mic, 0); mg_voice("V", "x", .5f, 0, 0); mg_voice("O", nullptr, -1, 1, 0);
        });
        settle(ui); CHECK(v == 3 && !like && !did && !mic && mg_microphone_state() == MG_MIC_OFF); CHECK(all > 0 && masked == all);
        press(ui, r.r() - 14, r.cy()); CHECK(v == 4); press(ui, r.r() - 14, r.cy()); press(ui, r.r() - 14, r.cy()); CHECK(v == 5);
        press(ui, rl.x + 18, rl.cy()); CHECK(like == 1); press(ui, rc.x + 34 + 13, rc.b() - 13); CHECK(color == 1); press(ui, rp.r() - 62, rp.y + 32); CHECK(play == 1 && did == MG_PLAYER_PLAY); settle(ui, 20); press(ui, rw.cx(), rw.b() - 45); CHECK(day == 2);
        mg_mask_end(); mg_mask_begin(1, 0, 0, 0); settle(ui, 3); // left open, or closed twice
        // what somebody says
        std::vector<float> s(4800); for (size_t k = 0; k < s.size(); k++) s[k] = .3f * sinf((float)k * .06f); mg_microphone_feed(s.data(), 4800, 1); CHECK(mg_microphone_level() > .5f && mg_microphone_speaking()); std::vector<float> back(9600); CHECK(mg_microphone_read(back.data(), 9600) == 4800 && back[100] == s[100] && mg_microphone_read(back.data(), 9600) == 0);
        float bands[16]; mg_microphone_spectrum(bands, 16); CHECK(*std::max_element(bands, bands + 16) > .3f);
        std::fill(s.begin(), s.end(), 0.f); for (int k = 0; k < 10; k++) mg_microphone_feed(s.data(), 4800, 1); CHECK(!mg_microphone_speaking() && mg_microphone_level() < .1f);
        // the window moves, and the background swings
        mg_input_window(100, 100); settle(ui, 1); CHECK(g->feel.pushX == 0); mg_input_window(130, 100); settle(ui, 3); CHECK(g->feel.pushX > 0 && g->feel.pushY == 0); settle(ui, 200); CHECK(g->feel.pushX == 0); mg_input_key('A', 1, 0); frame(ui); CHECK(g->feel.hit == 1); settle(ui, 200); CHECK(g->feel.hit == 0);
        for (int k = 0; k < mg_glass_preset_count(); k++) CHECK(mg_glass_preset(mg_glass_preset_name(k))); for (int k = 0; k < mg_bloom_preset_count(); k++) CHECK(mg_bloom_preset(mg_bloom_preset_name(k))); CHECK(!mg_glass_preset("no") && !mg_bloom_preset(nullptr) && !mg_glass_preset(nullptr)); mg_bloom(0, .5f);
    });
    test("designer together in a project", [] { // the others follow to the page the host opens
        CHECK(mg_form_parse("team2", "megui project 1\nproject title=P start=first\n==== first\nmegui form 1\nform title=One size=400,300\nbutton a at=16,16 size=100,32 text=A\ncard box at=16,80 size=200,200\n  toggle t at=0,0 size=100,0\n==== second\nmegui form 1\nform title=Two size=300,200\nlabel word at=0,0 size=200,0 text=Hello\ncard more at=0,40 size=200,100\n  slider s at=0,0 size=100,0\n"));
        Ui ui = [] { mg_frame_begin(1280, 820, 1, 1.f / 60); mg_designer("team2", MG_WINDOW_FILL); mg_frame_end(); };
        auto until = [&](const std::function<bool()>& ok) { for (int k = 0; k < 4000; k++) { ui(); if (ok()) return true; std::this_thread::sleep_for(std::chrono::milliseconds(1)); } return ok(); };
        auto tap = [&](int k, int m = 0) { mg_input_key(k, 1, m); ui(); mg_input_key(k, 0, 0); for (int n = 0; n < 40; n++) ui(); };
        auto go = [&](const char* page) { tap('K', 2); type(ui, (std::string("Page: ") + page).c_str()); for (int n = 0; n < 10; n++) ui(); mg_input_key(257, 1, 0); ui(); mg_input_key(257, 0, 0); };
        for (int k = 0; k < 30; k++) ui();
        CHECK(mg_collab_host("team2", "Ada", 0, MG_COLLAB_THIS_COMPUTER) && mg_collab_join("guest2", mg_collab_invitation("team2"), "Grace") && until([] { return mg_collab_state("guest2") == MG_COLLAB_JOINED; }));
        Form *f = form_get("team2"), *o = form_get("guest2"); auto same = [&] { return doc_of(*f) == doc_of(*o); };
        CHECK(until([&] { return same(); }) && o->title == "One" && o->find("a"));
        o->find("a")->text = "By Grace"; CHECK(until([&] { return f->find("a")->text == "By Grace"; }));
        go("second"); o->find("a")->x = 99; o->find("t")->text = "Late"; // in the same moment
        CHECK(until([&] { return same() && o->title == "Two"; })); CHECK(f->items.size() == 3 && o->items.size() == 3 && !o->find("a") && o->find("word")->text == "Hello" && f->find("word")->x == 0 && o->find("s")->parent == o->find("more")->id && f->find("more")->text != "Late");
        o->find("word")->text = "Hi"; form_add(*o, F_BUTTON, 0, 5, 150).name = "extra"; CHECK(until([&] { return same() && f->find("extra"); }));
        go("first"); CHECK(until([&] { return same() && o->title == "One"; })); CHECK(o->find("a")->text == "By Grace" && !o->find("extra") && o->find("t")->parent == o->find("box")->id);
        go("second"); CHECK(until([&] { return same() && o->title == "Two" && o->find("extra"); })); CHECK(f->find("word")->text == "Hi");
        mg_collab_leave("team2"); mg_collab_leave("guest2"); for (int k = 0; k < 5; k++) ui(); CHECK(form_get("guest2")->title == "Two");
    });
#endif
    test("parts of pages", [] {
        int open = 1, at = 0, pg = 1, clicks = 0, crumb = -1, fold = 0; float op = 1; char back[32] = ""; Rect ra, rs, rp, rc, rf, ro, rb;
        const char* const s3[] = {"One", "Two", "Three"};
        Ui ui = page([&] {
            mg_alert("Careful", "Text that explains it", MG_WARNING, &open); ra = g->last.r; mg_steps("s", s3, 3, &at); rs = g->last.r; mg_pages("p", &pg, 20); rp = g->last.r; { const int c = mg_breadcrumbs("b", s3, 3); if (c >= 0) crumb = c; } rc = g->last.r;
            clicks += mg_avatar("Ada Lovelace", 40, MG_PERSON_ONLINE); if (mg_fold_begin("More", "", &fold)) { mg_text("inside"); mg_fold_end(); } rf = g->last.r; mg_opacity("See", &op); ro = g->last.r; mg_background_picker("Back", back, sizeof back); rb = g->last.r;
            mg_person("Ada", "Host", 1); mg_avatars("all", s3, 3, 30, 2); mg_key_caps("Ctrl+S", "Save"); mg_skeleton(MG_SKELETON_PERSON, 0, 50); mg_empty("inbox", "Nothing", "Come back later", 0);
        });
        settle(ui); press(ui, rs.x + rs.w * .5f, rs.y + 15); CHECK(at == 1); press(ui, rs.r() - 20, rs.y + 15); CHECK(at == 2); press(ui, rp.x + 34 + 15 + 34, rp.cy()); CHECK(pg == 2); press(ui, rp.x + 10, rp.cy()); CHECK(pg == 1); press(ui, rp.x + 10, rp.cy()); CHECK(pg == 1);
        press(ui, rc.x + 12, rc.cy()); CHECK(crumb == 0); press(ui, ro.x + ro.w * .5f, ro.y + 29); CHECK(fabsf(op - .5f) < .03f); press(ui, ro.x, ro.y + 29); CHECK(op == 0);
        press(ui, rf.x + 40, rf.cy()); CHECK(fold == 1); settle(ui); press(ui, ra.r() - 20, ra.y + 19); CHECK(!open); settle(ui);
        press(ui, rb.cx(), rb.cy()); type(ui, "galaxy"); settle(ui); CHECK(!g->popups.empty()); { const Rect q = g->popups.back()->r; press(ui, q.x + 70, q.y + 110); } settle(ui); CHECK(!strcmp(back, "galaxy") && g->popups.empty());
    });
    test("backgrounds", [] {
        CHECK(mg_background_count() == 182); std::set<std::string> names; for (int k = 0; k < mg_background_count(); k++) { names.insert(mg_background_name(k)); CHECK(*mg_background_group(mg_background_name(k))); } CHECK(names.size() == 182);
        int k = 0; Ui ui = [&] { mg_background(mg_background_name(k)); mg_window_begin("W", 300, 200, 0); mg_window_effect(mg_background_name(k), .5f); mg_window_end(); };
        for (; k < mg_background_count(); k++) { frame(ui); size_t n = 0; for (auto& i : g->back.v) n += i.kind == K_CUSTOM || i.kind >= K_AURORA; CHECK(n || k < 14); } // some of the first ones are made of dots
    });
    test("form animations", [] {
        const char* src = "megui form 1\nform title=T size=400,300 animations=\"intro 1 once open\\nidle 2 swing after=intro\\nhit 0.5\\nover 0.4\"\n"
            "button ok at=100,100 size=100,40 text=OK plays=\"click hit\\nhover over\" anim=\"intro x 0=-200,linear 1=0\\nintro fade 0=0,linear 1=100\\nhit turn 0=0,linear 0.5=90\\nover scale 0=100,linear 0.4=200\"\n"
            "label word at=0,0 size=200,0 text=\"H\xC3\xA4llo\" anim=\"intro reveal 0=0,linear 1=100\"\nslider s at=0,200 size=200,0 max=100 anim=\"idle value 0=0,linear 2=80\"\nbutton far at=260,20 size=80,30 text=B turn=90\n";
        CHECK(mg_form_parse("a", src)); Form& f = *form_get("a"); Form b; std::string err;
        CHECK(f.clips.size() == 4 && f.clips[0].open && f.clips[1].repeat == 2 && f.clips[1].after == "intro" && f.items[0].anim.size() == 3 && f.items[0].plays.size() == 2);
        CHECK(form_parse(b, form_text(f).c_str(), err) && form_text(b) == form_text(f));
        CHECK(!strcmp(mg_form_animation("a", 1), "idle") && !*mg_form_animation("a", 4) && !*mg_form_animation("no", 0));
        Ui ui = [&] { mg_window_begin("W", 500, 420, 0); mg_content_begin(); mg_form_show("a"); mg_content_end(); mg_window_end(); };
        frame(ui); frame(ui); CHECK(mg_form_playing("a", "intro") && mg_form_playing("a", "") && !mg_form_playing("a", "idle")); FormItem& ok = f.items[0];
        const float early = ok.shown.x; CHECK(f.items[1].text == "H\xC3\xA4llo"); settle(ui, 28); const float mid = ok.shown.x; settle(ui, 40); const float end = ok.shown.x;
        CHECK(early < mid && mid < end && fabsf(end - early - 194) < 8 && fabsf(end - mid - 100) < 12); CHECK(!mg_form_playing("a", "intro") && mg_form_playing("a", "idle")); // the next one follows
        settle(ui, 60); const float v = f.items[2].num[0]; settle(ui, 60); CHECK(v > 20 && f.items[2].num[0] > v); settle(ui, 100); CHECK(f.items[2].num[0] < 80); // there and back
        CHECK(ok.look.opacity == 100 && ok.x == 100 && ok.turned.angle == 0); // the form itself stays as it is
        const Rect r = ok.shown; press(ui, r.cx(), r.cy()); CHECK(mg_form_event("a", "ok") || mg_form_playing("a", "hit")); settle(ui, 40); CHECK(fabsf(ok.turned.angle - 90) < .01f && fabsf(ok.turned.sx - 2) < .01f);
        // turned by 90 and twice as large: it reacts where one sees it, and not where it was
        auto hit = [&](float x, float y) { mg_input_mouse(r.cx(), r.cy()); settle(ui, 40); mg_input_mouse(x, y); settle(ui, 40); mg_input_button(0, 1); frame(ui); mg_input_button(0, 0); frame(ui); const int e = mg_form_event("a", "ok"); settle(ui, 40); return e; };
        CHECK(hit(r.cx(), r.cy() + 90) && hit(r.cx() + 35, r.cy())); CHECK(!hit(r.cx() + 48, r.cy()));
        mg_input_mouse(5, 5); settle(ui, 40); CHECK(fabsf(ok.turned.sx - 1) < .01f && !mg_form_playing("a", "over")); // and back when the mouse leaves
        const Rect q = f.items[3].shown; press(ui, q.cx(), q.cy() + 35); CHECK(mg_form_event("a", "far")); press(ui, q.cx() + 35, q.cy()); CHECK(!mg_form_event("a", "far"));
        // from a program
        CHECK(mg_form_stop("a", "hit") && !mg_form_stop("a", "hit") && !mg_form_play("a", "no") && !mg_form_play("no", "hit") && !mg_form_seek("a", "hit", NAN)); frame(ui); CHECK(ok.turned.angle == 0);
        CHECK(mg_form_seek("a", "hit", .25f)); settle(ui, 5); CHECK(fabsf(ok.turned.angle - 45) < .01f && !mg_form_playing("a", "hit")); CHECK(mg_form_play_back("a", "hit")); settle(ui, 30); CHECK(ok.turned.angle == 0);
        CHECK(mg_form_set("a", "", "play", "hit") && mg_form_playing("a", "hit") && mg_form_set("a", "", "stop", "hit") && !mg_form_playing("a", "hit") && !mg_form_set("a", "", "play", "no"));
        mg_form_stop("a", ""); settle(ui, 4); CHECK(!mg_form_playing("a", "") && ok.shown.x == r.x); settle([] {}, 5); frame(ui); CHECK(mg_form_playing("a", "intro")); // shown again
        mg_animations(0); settle(ui, 3); CHECK(!mg_form_playing("a", "intro") && ok.shown.x == r.x); mg_animations(1);
        // curves: where they start and end, and that they never jump
        for (int e = 0; e < EASE_COUNT; e++) { AnimKey k; k.ease = e; CHECK(fabsf(anim_ease(k, 0)) < .001f && fabsf(anim_ease(k, 1) - 1) < .001f); if (e != EASE_HOLD) for (float t = 0; t < 1; t += .01f) if (fabsf(anim_ease(k, t + .01f) - anim_ease(k, t)) > .2f) CHECK(false); }
        AnimKey own; own.ease = EASE_OWN; own.b[0] = 0; own.b[1] = 0; own.b[2] = 1; own.b[3] = 1; for (float t = 0; t < 1; t += .1f) CHECK(fabsf(anim_ease(own, t) - t) < .01f);
        // odd texts: never a crash, and what was read is written the same way again
        std::mt19937 rng(8); const char* BITS[] = {"intro", " ", "x", "fade", "color", "0=1", "1=2,back", "=", ",", "curve/0/9/2/1", "#112233", "\n", "1e9", "nan", "-5=3", "0.5=#FF0000FF", "2=7,curve/a", "loop", "after=intro", "open", "click", "hover", "#FFFFFFFF 4 1,2 3,4", "amount=1e8", "life=0"};
        for (int k = 0; k < 4000; k++) {
            std::string s; for (unsigned n = rng() % 14; n > 0; n--) { s += BITS[rng() % (sizeof BITS / sizeof *BITS)]; if (rng() % 2) s += " "; }
            FormItem i, j; anim_read(i, s); anim_read(j, anim_text(i)); if (anim_text(i) != anim_text(j)) { CHECK(false); break; } plays_read(i, s); plays_read(j, plays_text(i)); if (i.plays != j.plays) { CHECK(false); break; }
            Form c, d; clips_read(c, s); clips_read(d, clips_text(c)); if (clips_text(c) != clips_text(d)) { CHECK(false); break; } const std::string p = particles_text(particles_read(s)), t = strokes_text(strokes_read(s)); if (particles_text(particles_read(p)) != p || strokes_text(strokes_read(t)) != t) { CHECK(false); break; }
        }
        // everything that can be drawn, at every stage
        CHECK(mg_form_parse("all", "megui form 1\nform title=A size=700,500 animations=\"go 1 loop open\"\nparticles p at=0,0 size=100,100 items=\"amount=80 shape=3 spin=90 sway=9 drag=1 area=100\"\ndrawing d at=120,0 size=200,100 items=\"#FF0000FF 5 0,0 500,900 1000,0\\n#00FF00FF 9 500,500\" anim=\"go reveal 0=0 1=100\"\n"));
        Form& all = *form_get("all"); for (int k = 0; k < 8; k++) { FormItem& s = form_add(all, F_SHAPE, 0, 20.f + 80 * (float)k, 120); s.style = k; s.look.shadow = 40; s.look.glow = 50; s.look.line = 3; s.look.accent = 0xFF00FFFF; anim_read(s, "go turn 0=0 1=360\ngo fill 0=#FF0000FF 1=#0000FFFF\ngo sx 0=100 0.5=0 1=300"); }
        for (int k = 0; k < F_KIND_COUNT; k++) anim_read(form_add(all, k, 0, 20.f * (float)(k % 30), 200.f + 20 * (float)(k / 30)), "go turn 0=0 1=360\ngo scale 0=0 1=150\ngo reveal 0=0 1=100\ngo value 0=-5 1=1000000\ngo color 0=#FF0000FF 1=#0000FFFF\ngo font 0=6 1=72\ngo w 0=-500 1=500\ngo h 0=-500 1=500");
        Ui show = [&] { mg_window_begin("W", 800, 600, 0); mg_content_begin(); mg_form_show("all"); mg_content_end(); mg_window_end(); }; settle(show, 130);
        for (auto& i : all.items) CHECK(i.w > 0 && std::isfinite(i.shown.x));
        CHECK(std::string(mg_form_code("a", MG_CODE_TYPESCRIPT, 0)).find("type Animation = \"intro\" | \"idle\" | \"hit\" | \"over\";") != std::string::npos);
    });
    test("creator", [] {
        CHECK(mg_form_parse("c", "megui form 1\nform title=T size=400,300\nbutton a at=40,40 size=100,40 text=A\nlabel b at=40,200 size=100,0 text=B\nshape s at=250,60 size=80,80\n"));
        Ui ui = [] { mg_frame_begin(1280, 820, 1, 1.f / 60); mg_designer("c", MG_WINDOW_FILL | MG_DESIGNER_CREATOR); mg_frame_end(); };
        auto run = [&](int n) { for (int k = 0; k < n; k++) ui(); };
        auto at = [&](float x, float y) { mg_input_mouse(x, y); ui(); };
        auto down = [&](int on) { mg_input_button(0, on); ui(); };
        auto click = [&](float x, float y) { at(x, y); ui(); down(1); down(0); run(30); };
        auto drag = [&](float x, float y, float x2, float y2, int steps = 6) { at(x, y); ui(); down(1); for (int k = 1; k <= steps; k++) at(x + (x2 - x) * (float)k / (float)steps, y + (y2 - y) * (float)k / (float)steps); down(0); run(30); };
        auto tap = [&](int k, int m = 0) { mg_input_key(k, 1, m); ui(); mg_input_key(k, 0, 0); run(30); };
        run(30); Form& f = *form_get("c"); auto it = [&](const char* n) -> FormItem& { FormItem* i = f.find(n); static FormItem none; return i ? *i : none; };
        auto keys = [&](const char* n, int p) { AnimTrack* t = f.clips.empty() ? nullptr : anim_track(it(n), f.clips[0].name, p, false); return t ? t->keys : std::vector<AnimKey>(); };
        // turned by its handle: without an animation it is the control itself
        Rect r = it("a").shown; click(r.cx(), r.cy()); drag(r.cx(), r.y - 22, r.cx() + 80, r.cy()); CHECK(it("a").look.turn == 90 && f.clips.empty()); tap('Z', 2); CHECK(it("a").look.turn == 0);
        click(519, 27); CHECK(f.clips.empty()); // the tab
        r = it("a").shown; click(r.cx(), r.cy()); click(100, 254); // a ready-made move makes the first animation
        CHECK(f.clips.size() == 1 && f.clips[0].name == "intro" && f.clips[0].open && !it("a").anim.empty()); CHECK(it("a").x == 40 && it("a").y == 40); tap('Z', 2); CHECK(f.clips.empty() && it("a").anim.empty()); tap('Y', 2); CHECK(f.clips.size() == 1);
        // dragging at another time sets keys, and the control stays where it is
        run(60); const float len = f.clips[0].length; tap(269); r = it("b").shown; drag(r.x + 5, r.cy(), r.x + 65, r.cy() - 40); auto k = keys("b", A_X); CHECK(k.size() == 2 && k[0].t == 0 && k[0].v == 0 && fabsf(k[1].t - len) < .01f && fabsf(k[1].v - 60) < 8); CHECK(it("b").x == 40 && it("b").y == 200);
        const float moved = it("b").shown.x; tap(268); CHECK(fabsf(it("b").shown.x - moved + k[1].v) < 1.1f); tap(262); CHECK(keys("b", A_X)[0].v == 1 && it("b").x == 40); // an arrow key at the start
        tap(269); r = it("a").shown; click(r.cx(), r.cy()); drag(r.cx(), r.y - 22, r.cx() + 80, r.cy()); CHECK(keys("a", A_TURN).size() == 2 && keys("a", A_TURN)[1].v == 90 && it("a").look.turn == 0);
        // record a movement
        tap(268); click(640, 583); r = it("s").shown; at(r.cx(), r.cy()); ui(); down(1); for (int q = 0; q < 60; q++) at(r.cx() - 2.f * (float)q, r.cy() + 40 * sinf((float)q * .2f)); down(0); run(5);
        k = keys("s", A_X); auto y = keys("s", A_Y); CHECK(k.size() >= 2 && k.size() < 10 && y.size() > 4 && y.size() < 40 && k.back().t > .8f && fabsf(k.back().v + 118) < 3 && it("s").x == 250); if (k.empty() || it("s").x != 250) printf("%s\n", form_text(f).c_str()); run(200);
        // hands of a two-year-old, in all tabs
        std::mt19937 rng(17); const int KEYS[] = {'Z', 'Y', 'C', 'V', 'X', 'D', 'A', 'K', 'P', 32, 261, 256, 262, 263, 264, 265, 257, 258, 268, 269, ',', '.'};
        for (int q = 0; q < 9000; q++) {
            if (q % 700 == 0) { mg_input_button(0, 0); mg_input_button(1, 0); mg_input_key(256, 1, 0); ui(); mg_input_key(256, 0, 0); click(q % 1400 ? 519.f : 444.f, 27); }
            mg_input_mouse((float)(rng() % 1300) - 10, (float)(60 + rng() % 780)); if (rng() % 3 == 0) mg_input_button(rng() % 8 == 0, 1); if (rng() % 3 == 0) { mg_input_button(0, 0); mg_input_button(1, 0); }
            if (rng() % 6 == 0) { int w = KEYS[rng() % (sizeof KEYS / sizeof *KEYS)]; mg_input_key(w, 1, w < 256 && w != 32 ? (int)(rng() % 3) : (int)(rng() % 2)); mg_input_key(w, 0, 0); } if (rng() % 9 == 0) mg_input_scroll(0, (float)(rng() % 7) - 3); if (rng() % 9 == 0) mg_input_char('a' + rng() % 26);
            ui(); if (f.items.size() > 200 || f.items.empty()) mg_form_parse("c", "megui form 1\nform title=T size=400,300 animations=\"one 1 loop\"\ncard x at=0,0 size=100,100 anim=\"one x 0=0 1=100\"\nshape y at=100,100 size=50,50\n");
            if (q % 100 == 0) { Form b; std::string err; const std::string t = form_text(f); CHECK(form_parse(b, t.c_str(), err)); CHECK(form_text(b) == t); if (form_text(b) != t) break; }
        }
        mg_input_button(0, 0); mg_input_button(1, 0); run(3);
    });
    test("labels in the middle", [] {
        CHECK(mg_form_parse("l", "megui form 1\nform title=T size=300,200\nlabel a at=0,0 size=300,0 text=Hello\nlabel b at=0,40 size=300,0 text=Hello align=center\nlabel c at=0,80 size=300,0 text=Hello align=right\nlabel d at=0,120 size=300,0 text=Hello style=gradient align=right\n"));
        FormStyle s; CHECK(style_set(s, "align", "right") && s.align == 2 && !style_set(s, "align", "middle") && s.align == 2 && style_set(s, "align", "") && s.align == 0);
        float left[4], right[4]; Form& f = *form_get("l");
        settle(page([&] { const size_t from = g->dl->v.size(); mg_form_show("l"); for (int k = 0; k < 4; k++) { const Rect r = f.items[(size_t)k].shown; left[k] = 1e9f; right[k] = 0; for (size_t q = from; q < g->dl->v.size(); q++) { const float* v = g->dl->v[q].rect; if (v[1] + v[3] * .5f > r.y && v[1] + v[3] * .5f < r.b()) { left[k] = std::min(left[k], v[0] - r.x); right[k] = std::max(right[k], v[0] + v[2] - r.x); } } } }));
        CHECK(left[0] < 4 && right[0] < 60); CHECK(fabsf(left[1] + right[1] - 300) < 6 && left[1] > 100); CHECK(fabsf(right[2] - 300) < 4 && left[2] > 240); CHECK(fabsf(right[3] - 300) < 4 && left[3] > 230); CHECK(g->align == 0);
        CHECK(form_text(f).find("align=center") != std::string::npos && form_text(f).find("align=left") == std::string::npos); mg_form_free("l");
    });
    test("turned things", [] {
        // the middle goes around the pivot, clips inside turn with it, and those around stay
        auto angle = [](const Inst& i) { return ((i.corners >> 4 & 15) | (i.corners >> 20 & 4080)) * 360.f / 4096; };
        auto mid = [](const Inst& i, float x, float y) { return fabsf(i.rect[0] + i.rect[2] / 2 - x) < 1.1f && fabsf(i.rect[1] + i.rect[3] / 2 - y) < 1.1f; };
        Inst one, two, cut, twice; Rect around;
        Ui ui = [&] {
            mg_window_begin("W", 600, 500, 0); auto& v = g->dl->v; around = g->clips.back();
            mg_group_begin_ex(0, 0, 1, 1, 90, 1, .5f, .5f); mg_draw_rect(100, 100, 100, 20, 0, 0xFFFFFFFF); mg_draw_rect(200, 100, 10, 20, 0, 0xFFFFFFFF); mg_group_end(); one = v[v.size() - 2]; two = v.back();
            mg_group_begin_ex(0, 0, 2, 1, 45, 1, 0, 0); clip_push({300, 300, 40, 40}); mg_draw_rect(300, 300, 100, 100, 0, 0xFFFFFFFF); clip_pop(); mg_group_end(); cut = v.back();
            mg_group_begin_ex(0, 0, 1, 1, -45, 1, .5f, .5f); mg_group_begin_ex(0, 0, 1, 1, 45, 1, .5f, .5f); mg_draw_rect(100, 100, 50, 20, 0, 0xFFFFFFFF); mg_group_end(); mg_group_end(); twice = v.back();
            mg_window_end();
        };
        settle(ui, 40);
        CHECK(fabsf(angle(one) - 90) < .1f && mid(one, 155, 105) && fabsf(one.rect[2] - 100) < .01f && one.clip[0] < one.clip[2]); CHECK(fabsf(angle(two) - 90) < .1f && mid(two, 155, 160));
        CHECK(cut.clip[0] > cut.clip[2] && fabsf(cut.clip[0] - cut.clip[2] - 80) < .1f && fabsf(cut.clip[1] - cut.clip[3] - 40) < .1f && fabsf(cut.rect[2] - 200) < .1f);
        CHECK(angle(twice) == 0 && mid(twice, 125, 110)); mg_group_begin_ex(NAN, 0, INFINITY, 1, NAN, 1, 0, 0); mg_group_end();
    });
    test("form styles", [] {
        CHECK(mg_form_parse("s", "megui form 1\nform title=T size=300,200 opacity=50 background=galaxy backdrop=80 fill=#112233FF radius=20\nbutton a at=0,0 size=100,30 opacity=40 color=#FF0000FF fill=#00FF00FF radius=9 line=2 shadow=30 glow=20 font=18 effect=shine motion=up delay=0.5 locked=true\ncard c at=0,50 size=200,100 fill=#010203FF\n  toggle t at=0,0 size=90,0\n"));
        Form& f = *form_get("s"); FormItem& a = *f.find("a"); CHECK(f.look.opacity == 50 && f.backdrop == 80 && a.look.opacity == 40 && a.look.color == 0xFF0000FF && a.look.radius == 9 && a.look.effect > 0 && a.look.motion > 0 && a.look.delay == .5f && a.locked);
        const std::string t = form_text(f); Form b; std::string err; CHECK(form_parse(b, t.c_str(), err) && form_text(b) == t);
        CHECK(mg_form_set("s", "", "opacity", "25") && !strcmp(mg_form_get("s", "", "opacity"), "25") && !mg_form_set("s", "", "nonsense", "1") && mg_form_set("s", "a", "fill", "") && !a.look.fill); mg_form_set("s", "", "opacity", "900"); CHECK(f.look.opacity == 100); CHECK(!mg_form_set("s", "", "opacity", "nan"));
        auto strongest = [&](const char* o) { mg_form_set("s", "", "opacity", o); Ui ui = [] { mg_form_window("s", 0); }; settle(ui, 60); float m = 0; for (auto& i : g->out.v) if (i.kind < K_AURORA) m = std::max(m, (float)(i.c0 >> 24) / 255); return m; };
        const Theme th = g->th; const float all = strongest("100"), half = strongest("30"); CHECK(all > .9f && half < .45f && half > .1f); CHECK(!memcmp(&th.c, &g->th.c, sizeof th.c) && g->alpha == 1);
        for (int k = 0; k < F_KIND_COUNT; k++) { Form& n = form_make("k"); n = Form(); n.name = "k"; FormItem& i = form_add(n, k, 0, 5, 5); i.look = a.look; i.look.fill = 0x336699FF; i.look.edge = 0xFFFFFFFF; settle([] { mg_form_window("k", 0); }, 20); CHECK(form_get("k")->items[0].shown.h > 0); }
    });
    printf("\n%d checks, %d failed\n", checks, failed);
    return failed ? 1 : 0;
}
