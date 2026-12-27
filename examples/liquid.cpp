// Liquid glass, sounds, icons and styles of your own.
#include <megui.hpp>

#include <cmath>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
namespace ui = megui;

static int page = 0, voice = 0, stars = 4;
static unsigned moods = 1 | 4;
static bool sounds = true, light = false, spatial = true, mono = false, wifi = true, blue = true, focus = false, night = false;
static float volume = .7f, bass = .4f;
static std::string find, chosen = "sparkles";

static void home_page() {
    ui::row(4, [] {
        ui::tile("Wi-Fi", "wifi", wifi, wifi ? "Home" : "Off");
        ui::tile("Bluetooth", "bluetooth", blue, blue ? "2 devices" : "Off");
        ui::tile("Focus", "moon", focus, focus ? "Until 7:00" : "Off");
        ui::tile("Night light", "sun", night, night ? "On" : "Off");
    });
    ui::columns(2, [] {
        ui::card("Activity", "activity", [] { ui::rings("rings", {"Move", "Exercise", "Stand"}, {1.18f, .72f, .5f}, 140); });
        ui::card("Sound", "volume", [] {
            if (ui::slider("Volume", volume, 0, 1)) mg_sound_volume(volume);
            ui::toggle("Spatial audio", spatial);
        });
        ui::next_column();
        ui::card("Playlist", "music", [] {
            ui::chips("moods", moods, {"Calm", "Focus", "Drive", "Party", "Sleep", "Workout"});
            ui::rating("Your rating", stars);
            ui::icon_picker("Cover", chosen);
            static int view = 0;
            ui::tabs("view", view, {"Songs", "Artists", "Albums"});
            ui::row(2, [] { ui::button("Play", ui::Button::Accent, "play"); ui::button("Shuffle", ui::Button::Default, "shuffle"); });
        });
    });
}

static void glass_page() {
    ui::columns(2, [] {
        ui::card("The glass", "droplet", [] {
            // Each slider changes one size of the theme.
            auto size = [](const char* label, mg_theme_metric_slot slot, float most = 1) { float v = mg_theme_metric_get(slot); if (ui::slider(label, v, 0, most)) ui::theme({{slot, v}}); };
            size("Blur", MG_METRIC_GLASS_BLUR);
            size("Refraction", MG_METRIC_GLASS_REFRACTION);
            size("Color fringes", MG_METRIC_GLASS_DISPERSION);
            size("Edge", MG_METRIC_GLASS_DEPTH, 48);
        });
        ui::next_column();
        ui::card("Output", "headphones", [] {
            ui::slider("Volume", volume, 0, 1);
            ui::slider("Bass", bass, 0, 1);
            ui::toggle("Spatial audio", spatial);
            ui::toggle("Mono", mono);
        });
    });
    // Drops that flow together. The second one follows the mouse.
    float r[4], mx, my;
    mg_item("drops", 0, 170, r);
    mg_mouse(&mx, &my);
    const float size = 92, cx = r[0] + r[2] / 2, cy = r[1] + r[3] / 2;
    const bool inside = mx > r[0] && mx < r[0] + r[2] && my > r[1] && my < r[1] + r[3];
    const float x = ui::spring("drop-x", inside ? mx : cx + 52 + 34 * std::sin(mg_time() * 1.4f + 3), 90, 12), y = ui::spring("drop-y", inside ? my : cy, 90, 12);
    for (int i = 0; i < 7; i++) mg_draw_icon(r[0] + r[2] * (i + .5f) / 7 - 17, cy - 17, 34, mg_theme_color_get(MG_COL_TEXT_DIM), mg_icon_name(20 + i * 9));
    const float a[4] = {cx - 45 - size / 2, cy - size / 2, size, size}, b[4] = {x - size / 2, y - size / 2, size, size};
    mg_draw_glass_pair(a, b, size / 2, 48, 0xFFFFFF10);
    ui::glass("player", 56, [] {
        if (ui::icon_button("back", "skip-back", "Back")) ui::play("whoosh", .5f, 1.1f, -.6f);
        if (ui::icon_button("play", voice ? "pause" : "play", "Play")) {
            if (voice) { ui::stop(voice, .3f); voice = 0; }
            else voice = ui::play_loop("hum", .5f);
        }
        if (ui::icon_button("next", "skip-forward", "Next")) ui::play("whoosh", .5f, 1.3f, .6f);
        ui::text("Night drive");
        ui::muted("Lena Marsh");
    });
}

static void sounds_page() {
    static const char* const names[] = {"hover", "type", "tick", "click", "tab", "on", "off", "open", "close", "info", "success", "warning", "error", "pop", "drop", "whoosh", "chime", "glass", "camera", "alarm"};
    static const char* const icons[] = {"cursor", "keyboard", "clock", "check", "folder", "sun", "moon", "maximize", "minimize", "info", "star", "warning", "x", "circle", "droplet", "wind", "bell", "sparkles", "camera", "alarm"};
    ui::card("Now playing", "music", [] { ui::visualizer("spectrum", 48, 110); });
    ui::card("Built-in sounds", "volume", [] {
        for (int i = 0; i < 20; i += 5) ui::row(5, [&] { for (int k = i; k < i + 5; k++) if (ui::button(names[k], ui::Button::Glass, icons[k])) ui::play(names[k]); });
    });
    ui::card("Sounds of the controls", "sliders", sounds, [] {
        if (ui::slider("Volume", volume, 0, 1)) mg_sound_volume(volume);
        ui::muted("Clicks, switches, tabs, menus and notifications all have one. Replace any of them with a WAV file or a tone.");
    });
}

static void icons_page() {
    ui::search("find", find, "Search the icons");
    std::vector<const char*> shown;
    for (int i = 0; i < mg_icon_count(); i++) if (std::strstr(mg_icon_name(i), find.c_str())) shown.push_back(mg_icon_name(i));
    float r[4];
    mg_item("width", 0, 1, r);
    const int columns = (std::max)(1, (int)(r[2] / 74)), rows = ((int)shown.size() + columns - 1) / columns;
    const float cell = r[2] / columns;
    ui::list("icons", 540, rows, 70, [&](int row) {
        const int state = mg_item(("row" + std::to_string(row)).c_str(), 0, 66, r);
        float mx, my;
        mg_mouse(&mx, &my);
        for (int c = 0; c < columns && row * columns + c < (int)shown.size(); c++) {
            const char* name = shown[(size_t)(row * columns + c)];
            const float x = r[0] + c * cell;
            const bool over = (state & MG_ITEM_HOVERED) && mx >= x && mx < x + cell && my >= r[1] && my < r[1] + 66;
            const float k = ui::animate(name, over || chosen == name, .15f);
            if (k > .01f) mg_draw_rect(x + 3, r[1], cell - 6, 64, 14, mg_theme_color_get(MG_COL_ACCENT) & 0xFFFFFF00u | (unsigned)(k * 90));
            mg_draw_icon(x + cell / 2 - 13, r[1] + 9, 26, mg_theme_color_get(MG_COL_TEXT), name);
            mg_draw_text(x + (cell - (std::min)(cell - 8, mg_text_width(name, 10, 0))) / 2, r[1] + 44, 10, 0, mg_theme_color_get(MG_COL_TEXT_DIM), name);
            if (over && (state & MG_ITEM_CLICKED)) { chosen = name; ui::play("tick"); }
        }
    });
    ui::muted((std::to_string(shown.size()) + " icons. Use one by its name: \"" + chosen + "\"").c_str());
}

static void styles_page() {
    ui::columns(2, [] {
        ui::card("Corners", "square", [] {
            ui::muted("Every radius is yours, also one for each corner.");
            ui::styled({{MG_METRIC_BUTTON_RADIUS, 0}}, [] { ui::button("Square"); });
            ui::styled({{MG_METRIC_BUTTON_RADIUS, 8}}, [] { ui::button("8 pixels"); });
            ui::styled({{MG_METRIC_BUTTON_RADIUS, 99}}, [] { ui::button("Pill"); });
            ui::corners(22, 4, 22, 4);
            ui::button("Leaf", ui::Button::Accent);
        });
        ui::next_column();
        ui::card("One style, one place", "palette", [] {
            static bool on = true;
            static float level = .7f;
            ui::styled({{MG_COL_ACCENT, 0xFF7A3DFFu}, {MG_COL_ACCENT2, 0xFFC53DFFu}, {MG_METRIC_TRACK_HEIGHT, 12}, {MG_METRIC_KNOB_SIZE, 24}}, [] {
                ui::slider("Warm", level, 0, 1);
                ui::toggle("Warm too", on);
            });
            ui::styled({{MG_COL_ACCENT, 0x34C759FFu}, {MG_COL_ACCENT2, 0x34C759FFu}, {MG_METRIC_SWITCH_RADIUS, 4}, {MG_METRIC_KNOB_RADIUS, 2}}, [] {
                ui::slider("Square knob", level, 0, 1);
                ui::toggle("Square switch", on);
            });
        });
    });
    ui::corners(40, 12, 40, 12);
    ui::card("A card with four corners of its own", "crop", [] { ui::row(2, [] { if (ui::button("Save this look", ui::Button::Accent, "save")) ui::save_theme("my-look.txt"); if (ui::button("Load it", ui::Button::Default, "folder")) ui::load_theme("my-look.txt"); }); });
}

static void frame() {
    ui::window("Liquid", [] {
        ui::sidebar([] {
            ui::brand("Liquid", "MeGUI 1.7", "droplet");
            ui::nav("Home", "home", page, 0);
            ui::nav("Glass", "droplet", page, 1);
            ui::nav("Sounds", "music", page, 2);
            ui::nav("Icons", "grid", page, 3);
            ui::nav("Styles", "palette", page, 4);
        });
        ui::header([] {
            static const char* const titles[] = {"Home", "Glass", "Sounds", "Icons", "Styles"};
            ui::title(titles[page]);
            ui::header_right();
            if (ui::icon_button("light", light ? "moon" : "sun", light ? "Dark" : "Light")) { light = !light; ui::theme(light ? "liquid light" : "liquid"); }
            ui::window_controls();
        });
        ui::content([] { page == 0 ? home_page() : page == 1 ? glass_page() : page == 2 ? sounds_page() : page == 3 ? icons_page() : styles_page(); });
        if (page < 3) ui::tab_bar("bar", page, {"Home", "Glass", "Sounds"}, {"home", "droplet", "music"});
    });
    ui::ui_sounds(sounds ? .6f : 0);
}

int main(int argc, char** argv) {
    // --shot file page theme background
    const char* shot = argc > 2 && !std::strcmp(argv[1], "--shot") ? argv[2] : nullptr;
    if (!mg_app_open("Liquid", 1080, 720, shot ? MG_APP_HIDDEN : ui::Borderless)) { std::fprintf(stderr, "MeGUI: %s\n", mg_error()); return 1; }
    if (argc > 3) page = std::atoi(argv[3]);
    ui::theme(argc > 4 ? argv[4] : "liquid");
    light = argc > 4 && std::strstr(argv[4], "light");
    static const char* const back = argc > 5 ? argv[5] : "flow";
    ui::page_motion(ui::Motion::Up);
    // A sound of your own, from numbers: two notes that beat against each other.
    std::vector<float> hum(48000 * 2);
    for (size_t i = 0; i < hum.size(); i++) { const float t = i / 48000.f; for (int k = 1; k < 9; k++) hum[i] += .16f / k * std::sin(6.2831853f * t * 110 * k) * (.6f + .4f * std::cos(6.2831853f * t * k / 2)); }
    mg_sound_create("hum", hum.data(), (int)hum.size(), 1, 48000);
    if (shot) { mg_sound_external(1); ui::play_loop("hum"); }
    if (!shot) { mg_app_run([](void*) { ui::background(back); frame(); }, nullptr); return 0; } // also runs in a browser
    for (int n = 0; mg_app_begin(); n++) {
        if (shot) { float mix[1600]; mg_sound_mix(mix, 800, 48000); }
        if (shot && n == 90) mg_screenshot(shot);
        ui::background(back);
        frame();
        mg_app_end();
        if (shot && n == 90) break;
    }
    mg_app_close();
    return 0;
}
