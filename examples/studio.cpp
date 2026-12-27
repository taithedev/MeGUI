// The larger tools: node editor, timeline, curves, charts, tables with controls, command palette, undo.
#include <megui.hpp>
#include <cmath>
#include <cstdlib>
namespace ui = megui;

static int page = 0;
static bool inspector = false, snap = true, loop_ = true;

// ---- nodes ----

struct Node { int id, kind; float x, y; };
struct Link { int id, from, to; };
static std::vector<Node> nodes = {{1, 0, 0, 40}, {2, 1, 0, 230}, {3, 2, 300, 60}, {4, 3, 570, -60}, {5, 4, 860, 90}};
static std::vector<Link> links = {{1, 11, 30}, {2, 21, 31}, {3, 32, 40}, {4, 41, 50}, {5, 21, 51}};
static int next_id = 100;
static float amount = .62f, scale = 4.5f, tint[4] = {.55f, .42f, .98f, 1};
static std::vector<float> ramp = {0, .05f, .3f, .2f, .62f, .85f, 1, 1};

static void nodes_page() {
    ui::nodes("graph", 0, [] {
        const mg_color_t COLOR = 0xF0C24BFF, NUMBER = 0x7FB2FFFF;
        for (size_t i = 0; i < nodes.size(); i++) {
            Node& n = nodes[i];
            int p = n.id * 10;
            bool gone = false;
            if (n.kind == 0) gone = ui::node(n.id, "Noise", "waves", n.x, n.y, 200, [&] { ui::slider("Scale", scale, 1, 12, "%.1f"); ui::pin_out(p + 1, "Value", NUMBER); });
            if (n.kind == 1) gone = ui::node(n.id, "Color", "palette", n.x, n.y, 230, [&] { ui::color("Tint", tint); ui::pin_out(p + 1, "Color", COLOR); });
            if (n.kind == 2) gone = ui::node(n.id, "Mix", "layers", n.x, n.y, 200, [&] { ui::pin_in(p, "Factor", NUMBER); ui::pin_in(p + 1, "Color", COLOR); ui::slider("Amount", amount, 0, 1); ui::pin_out(p + 2, "Result", COLOR); });
            if (n.kind == 3) gone = ui::node(n.id, "Curve", "activity", n.x, n.y, 220, [&] { ui::pin_in(p, "In", COLOR); ui::curve("##ramp", ramp, 110); ui::pin_out(p + 1, "Out", COLOR); });
            if (n.kind == 4) gone = ui::node(n.id, "Output", "monitor", n.x, n.y, 190, [&] {
                ui::pin_in(p, "Surface", COLOR); ui::pin_in(p + 1, "Glow", COLOR);
                float r[4];
                mg_item("preview", 0, 92, r);
                mg_color_t c = (mg_color_t)(tint[0] * 255) << 24 | (mg_color_t)(tint[1] * 255) << 16 | (mg_color_t)(tint[2] * 255) << 8 | 255;
                mg_draw_gradient(r[0], r[1], r[2], r[3], 8, c, 0x10131CFF, 1);
                for (int k = 0; k < 24; k++) { float t = k / 23.f, v = ui::curve_at(ramp, .5f + .5f * std::sin(t * scale + mg_time())) * amount; mg_draw_rect(r[0] + 8 + t * (r[2] - 20), r[1] + r[3] - 8 - v * 70, 4, v * 70, 2, 0xFFFFFFB0); }
            });
            if (gone) { nodes.erase(nodes.begin() + (long)i); i--; }
        }
        for (size_t i = 0; i < links.size(); i++) if (ui::link(links[i].id, links[i].from, links[i].to)) { links.erase(links.begin() + (long)i); i--; }
    }, [](int from, int to) {
        for (size_t i = 0; i < links.size(); i++) if (links[i].to == to) { links.erase(links.begin() + (long)i); i--; } // one wire for each input
        links.push_back({next_id++, from, to});
    });
    static bool fitted = false;
    if (!fitted) { ui::nodes_fit(); fitted = true; }
    ui::context_menu("add node", [] {
        const char* const kinds[] = {"Noise", "Color", "Mix", "Curve", "Output"};
        for (int k = 0; k < 5; k++) if (ui::menu_item(kinds[k], "plus")) nodes.push_back({next_id++, k, 200.f + 30 * (float)(next_id % 9), 260.f + 24 * (float)(next_id % 7)});
    });
}

// ---- timeline ----

struct Clip { const char* name; float a, b; mg_color_t color; };
static Clip clips[] = {{"Intro", 0, 3.4f, 0x7C6CF0FF}, {"City", 3.8f, 9.5f, 0x4C9BE8FF}, {"Outro", 10.2f, 14, 0x3FBF8FFF}, {"Theme", 0, 11.6f, 0xE0679BFF}, {"Title", 1, 4.6f, 0xF0A33EFF}};
static float now = 5.2f, keys[] = {.8f, 2.6f, 5.2f, 8.1f, 12.4f}, position[3] = {0, 1.5f, -4}, turn[3] = {0, 45, 0};
static bool playing = false;

static void timeline_page() {
    ui::columns(2, [] {
        ui::card("Movement", "activity", [] { static std::vector<float> ease = {0, 0, .25f, .08f, .7f, .92f, 1, 1}; ui::curve("Speed over time", ease, 170); });
        ui::next_column();
        ui::card("Transform", "cube", [] {
            ui::vec("Position", position, .1f);
            ui::vec("Rotation", turn, 1, "%.0f");
            static float speed = 1, volume = .7f, blend = .35f;
            ui::row(3, [] { ui::knob("Speed", speed, 0, 2, "%.2fx"); ui::knob("Volume", volume, 0, 1); ui::knob("Blend", blend, 0, 1); });
        });
    });
    if (playing) { now += 1 / std::max(20.f, mg_fps()); if (now > 15) now = 0; }
    ui::timeline("shots", now, 15, 0, [] {
        ui::track("Video", "image"); for (int i = 0; i < 3; i++) ui::clip(clips[i].name, clips[i].a, clips[i].b, clips[i].color);
        ui::track("Music", "volume"); ui::clip(clips[3].name, clips[3].a, clips[3].b, clips[3].color);
        ui::track("Titles", "edit"); ui::clip(clips[4].name, clips[4].a, clips[4].b, clips[4].color);
        ui::track("Camera", "camera"); for (int i = 0; i < 5; i++) ui::key(("key" + std::to_string(i)).c_str(), keys[i]);
    });
}

// ---- charts ----

static void charts_page() {
    static std::vector<float> days, visits, orders, week = {42, 58, 51, 77, 69, 88, 63}, last = {38, 44, 55, 60, 66, 71, 58}, heat, px, py;
    if (days.empty()) {
        for (int i = 0; i < 90; i++) { days.push_back((float)i); visits.push_back(420 + 3.1f * i + 60 * std::sin(i * .45f) + 25 * std::sin(i * 1.9f)); orders.push_back(130 + 1.6f * i + 34 * std::sin(i * .3f + 1)); }
        for (int i = 0; i < 7 * 24; i++) heat.push_back(std::exp(-std::pow((i % 24 - 14.f) / 5, 2.f)) * (i / 24 < 5 ? 1 : .45f) + .1f * std::fabs(std::sin(i * 2.3f)));
        for (int i = 0; i < 60; i++) { px.push_back(10 + i * .8f + 6 * std::sin(i * 1.3f)); py.push_back(20 + i * .7f + 9 * std::sin(i * 2.1f)); }
    }
    ui::card("Visits and orders", "chart", [] {
        ui::chart("traffic", 230, [] {
            ui::axis_x("Day"); ui::axis_y("Per day");
            ui::series(ui::Series::Area, "Visits", days, visits);
            ui::series(ui::Series::Line, "Orders", days, orders);
        });
    });
    ui::columns(3, [] {
        ui::card("This week", "bars", [] { ui::chart("week", 170, [] { ui::series(ui::Series::Bars, "This week", week); ui::series(ui::Series::Bars, "Last week", last); }); });
        ui::next_column();
        ui::card("Traffic source", "globe", [] { ui::donut("source", {"Search", "Direct", "Social", "Mail"}, {46, 28, 17, 9}, 170); });
        ui::next_column();
        ui::card("Price and rating", "star", [] { ui::chart("scatter", 170, ui::ChartNoLegend, [] { ui::axis_x("Price"); ui::series(ui::Series::Scatter, "Items", px, py); }); });
    });
    ui::card("Busy hours", "clock", [] { ui::heatmap("hours", heat, 7, 24, 130); });
}

// ---- table ----

struct Item { std::string name; int kind; float price; bool active; int stock; };
static void items_page() {
    static std::vector<Item> items;
    static std::vector<unsigned char> chosen;
    if (items.empty()) {
        const char* const names[] = {"Desk lamp", "Oak shelf", "Wool rug", "Wall clock", "Floor vase", "Side table", "Arm chair", "Mirror", "Curtain", "Bookend", "Cushion", "Basket"};
        for (int i = 0; i < 12; i++) items.push_back({names[i], i % 3, 19.f + 13 * (float)((i * 7) % 11), i % 4 != 1, 4 + (i * 17) % 60});
        chosen.assign(items.size(), 0); chosen[2] = chosen[3] = chosen[4] = 1;
    }
    ui::panel("Items", "layers", 0, [] {
        ui::table("items", {"Name", "Kind", "Price", "Stock", "Active", "State"}, 0, [](ui::Sort s) {
            std::vector<int> order;
            for (int i = 0; i < (int)items.size(); i++) order.push_back(i);
            std::stable_sort(order.begin(), order.end(), [&](int a, int b) {
                const Item &x = items[(size_t)(s.descending ? b : a)], &y = items[(size_t)(s.descending ? a : b)];
                return s.column == 0 ? x.name < y.name : s.column == 1 ? x.kind < y.kind : s.column == 2 ? x.price < y.price : s.column == 3 ? x.stock < y.stock : s.column == 4 ? x.active < y.active : false;
            });
            ui::table_row_height(40);
            for (int i : order) {
                Item& t = items[(size_t)i];
                ui::multi_select("items", ui::table_row(chosen[(size_t)i] != 0), i, chosen);
                ui::cell(t.name);
                ui::cell_control([&] { ui::combo("##kind", t.kind, {"Light", "Wood", "Textile"}); });
                ui::cell_control([&] { ui::vec("##price", &t.price, 1, 1, "$%.0f"); });
                ui::cell(std::to_string(t.stock));
                ui::cell_control([&] { ui::toggle("##on", t.active); });
                ui::cell_badge(!t.active ? "Hidden" : t.stock < 15 ? "Low" : "In stock", !t.active ? ui::Level::Info : t.stock < 15 ? ui::Level::Warning : ui::Level::Success);
            }
        });
    });
}

// ---- notes ----

static void notes_page() {
    ui::columns(2, [] {
        ui::card("Release notes", "file", [] {
            const char* link = ui::markdown(
                "## Version 1.4\n"
                "This page is **Markdown**, drawn with `ui::markdown`. Read the [guide](https://github.com/taithedev/MeGUI) for more.\n\n"
                "- Tables you can **resize, reorder and hide**\n- Charts with *zoom* and a legend\n  - Lines, areas, bars and points\n\n"
                "1. Press `Ctrl+K`\n2. Type what you want\n3. Press Enter\n\n"
                "> Undo works for every control. Press `Ctrl+Z`.\n\n"
                "```\nui::curve(\"Speed\", points);\nfloat v = ui::curve_at(points, 0.5f);\n```\n");
            if (link) ui::notify(ui::Level::Info, "Link", link);
        });
        ui::next_column();
        ui::card("Schedule", "calendar", [] {
            static int y = 2026, m = 12, d = 31;
            static std::string city;
            static float mix[5] = {.8f, .55f, .7f, .35f, .6f};
            ui::date("Release", y, m, d);
            ui::input_suggest("City", city, {"Amsterdam", "Athens", "Berlin", "Brussels", "Lisbon", "London", "Madrid", "Oslo", "Paris", "Prague", "Rome", "Vienna"}, "Start typing");
            ui::toggle("Snap to grid", snap);
            const char* const band[] = {"60", "250", "1k", "4k", "12k"};
            ui::row(5, [&] { for (int i = 0; i < 5; i++) ui::slider_vertical(band[i], mix[i], 0, 1, 170, "%.2f"); });
        });
    });
}

static void frame() {
    ui::undo_keys();
    ui::window("Studio", [] {
        ui::sidebar([] {
            ui::brand("Atelier", "Studio", "layers");
            ui::nav("Nodes", "grid", page, 0);
            ui::nav("Timeline", "clock", page, 1);
            ui::nav("Charts", "chart", page, 2);
            ui::nav("Items", "list", page, 3);
            ui::nav("Notes", "file", page, 4);
        });
        ui::header([] {
            ui::menu("File", [] {
                ui::menu_item("New", "plus", "Ctrl+N");
                ui::submenu("Export", "upload", [] { ui::menu_item("Image", "image"); ui::menu_item("Video", "camera"); ui::submenu("Data", "file", [] { ui::menu_item("CSV"); ui::menu_item("JSON"); }); });
                ui::separator();
                if (ui::menu_item("Exit", "x")) ui::quit();
            });
            ui::menu("View", [] { ui::menu_check("Loop playback", loop_); ui::menu_check("Snap to grid", snap); ui::menu_check("Inspector", inspector, "F12"); });
            ui::header_right();
            if (ui::button("Commands", ui::Button::Ghost, "search")) ui::open_palette();
            mg_disabled_begin(!mg_can_undo()); if (ui::icon_button("undo", "arrow-left", "Undo")) ui::undo(); mg_disabled_end();
            mg_disabled_begin(!mg_can_redo()); if (ui::icon_button("redo", "arrow-right", "Redo")) ui::redo(); mg_disabled_end();
            if (ui::icon_button("play", playing ? "pause" : "play", "Play")) playing = !playing;
        });
        ui::content([] { page == 0 ? nodes_page() : page == 1 ? timeline_page() : page == 2 ? charts_page() : page == 3 ? items_page() : notes_page(); });
        ui::footer("Ctrl+K shows every command", "MeGUI");
    });
    ui::palette("Type a command", [] {
        const char* const pages[] = {"Go to nodes", "Go to timeline", "Go to charts", "Go to items", "Go to notes"};
        const char* const icons[] = {"grid", "clock", "chart", "list", "file"};
        for (int i = 0; i < 5; i++) if (ui::command(pages[i], icons[i])) page = i;
        if (ui::command("Play or pause", "play", "Space")) playing = !playing;
        if (ui::command("Undo", "arrow-left", "Ctrl+Z")) ui::undo();
        if (ui::command("Redo", "arrow-right", "Ctrl+Y")) ui::redo();
        if (ui::command("Show the inspector", "search", "F12")) inspector = true;
        for (int i = 0; i < mg_theme_count(); i++) if (ui::command(("Theme: " + std::string(mg_theme_name(i))).c_str(), "palette")) ui::theme(mg_theme_name(i));
    });
    if (mg_shortcut(301, 0)) inspector = !inspector;
    ui::inspector(inspector);
}

int main(int argc, char** argv) {
    // --shot file page theme [mouse-x mouse-y clicks] [palette]
    const char* shot = argc > 2 && !std::strcmp(argv[1], "--shot") ? argv[2] : nullptr;
    if (!mg_app_open("Atelier Studio", 1240, 780, shot ? MG_APP_HIDDEN : ui::Borderless)) { std::fprintf(stderr, "MeGUI: %s\n", mg_error()); return 1; }
    ui::theme(argc > 4 ? argv[4] : "graphite");
    ui::bloom(.45f);
    if (argc > 3) page = std::atoi(argv[3]);
    if (!shot) { mg_app_run([](void*) { frame(); }, nullptr); return 0; } // also runs in a browser
    for (int n = 0; mg_app_begin(); n++) {
        if (shot && n == 70) mg_screenshot(shot);
        if (argc > 7 && n == 30) mg_input_mouse((float)std::atof(argv[5]), (float)std::atof(argv[6]));
        for (int k = 0; argc > 7 && k < std::atoi(argv[7]); k++) { if (n == 32 + k * 4) mg_input_button(0, 1); if (n == 34 + k * 4) mg_input_button(0, 0); }
        if (argc > 8 && n == 20) ui::open_palette();
        if (argc > 8 && n == 30) for (const char* p = argv[8]; *p; p++) mg_input_char((unsigned)*p);
        frame();
        mg_app_end();
        if (shot && n == 70) break;
    }
    mg_app_close();
    return 0;
}
