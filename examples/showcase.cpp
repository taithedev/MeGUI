// Every control, page layout and theme in one app.
//   megui_showcase                                   run it
//   megui_showcase --shot out.png --theme violet     render one frame to a file
#if defined(_MSC_VER)
#define _CRT_SECURE_NO_WARNINGS
#endif
#include <megui.hpp>
#include <cmath>
#include <cstdlib>
namespace ui = megui;

struct Settings {
    bool camera = true, viewmodel = true, tint = true, motion = false, shadows = true, reflections = true, vsync = true, hdr = false, subtitles = true, crosshair = true, dot = true, mute = false, voice = true, spatial = true;
    bool checks[4] = {true, true, false, true};
    int preset = 1, style = 0, quality = 2, device = 0, radio = 1, key = 'V', talk = -4, fps = 144;
    unsigned overlays = 0b1011;
    float angle = 105, weapon = 78, bright = 65, night = 24, size = 6, master = 82, music = 45, effects = 70, sens = 1.4f, distance[2] = {20, 160}, count = 3;
    float ambient[4] = {.408f, .404f, .773f, 1}, reticle[4] = {.25f, .82f, .62f, .9f};
    std::string name = "taithedev", token, notes = "Remember to calibrate the display.";
};

static Settings cfg;
static std::string find, script =
    "-- Moves a platform back and forth\n"
    "local TweenService = game:GetService(\"TweenService\")\n\n"
    "local platform = workspace:WaitForChild(\"Platform\")\n"
    "local info = TweenInfo.new(2.5, Enum.EasingStyle.Sine)\n\n"
    "local function move(offset)\n"
    "    local goal = { Position = platform.Position + offset }\n"
    "    TweenService:Create(platform, info, goal):Play()\n"
    "end\n\n"
    "while true do\n"
    "    move(Vector3.new(0, 12, 0))\n"
    "    task.wait(2.5)\n"
    "    move(Vector3.new(0, -12, 0))\n"
    "    task.wait(2.5)\n"
    "end\n";
static std::vector<std::string> output = {"MeGUI showcase ready"};
static int page = 0, tab = 0, layout = 0, theme_index = 0, back = 0;
static float load_time = -1;
static const std::vector<const char*> backs = {"aurora", "silk", "eclipse", "waves", "grid", "nebula", "flow", "stars", "particles", "fireflies", "snow", "rain", "confetti", "lights", "ember", "none"};
static const char* fx = "none";
static float bloom = .7f, bloom_radius = .6f;

// A background of your own takes a few lines of shader code.
static const char* const ember = R"(
vec3 effect(vec2 uv, float aspect, float time) {
    float n = fbm(vec2(uv.x * 3., uv.y * 3. + time * .35)), heat = clamp(uv.y * 1.35 - .45 + (n - .5) * 1.1, 0., 1.);
    return mix(BACK, ACCENT, heat * heat * .55) + ACCENT * exp(-14. * distance(uv, MOUSE)) * .35;
}
)";

static void page_visuals() {
    ui::columns(2, [] {
        ui::card("Camera override", "camera", cfg.camera, [] {
            ui::slider("Camera angle", cfg.angle, 60, 140, "%.0f\xC2\xB0");
            ui::toggle("Custom viewmodel", cfg.viewmodel);
            ui::settings([] { ui::slider("Offset", cfg.sens, 0, 4); ui::toggle("Follow camera", cfg.motion); });
            ui::combo("Lens preset", cfg.preset, {"Narrow", "Wide", "Ultra wide", "Cinematic"});
            ui::slider("Weapon angle", cfg.weapon, 40, 120, "%.0f\xC2\xB0");
        });
        ui::card("World tint", "palette", cfg.tint, [] {
            ui::color("Ambient light", cfg.ambient);
            ui::slider("World brightness", cfg.bright, 0, 100, "%.0f%%");
            ui::slider("Night intensity", cfg.night, 0, 100, "%.0f%%");
        });
        ui::next_column();
        ui::card("Crosshair overlay", "target", cfg.crosshair, [] {
            ui::combo("Reticle style", cfg.style, {"Cross", "Circle", "Dot", "Chevron"});
            ui::color("Reticle tint", cfg.reticle);
            ui::slider("Reticle size", cfg.size, 1, 20, "%.0fpx");
            ui::checkbox("Center dot", cfg.dot);
        });
        ui::card("Rendering", "monitor", [] {
            ui::toggle("Soft shadows", cfg.shadows);
            ui::toggle("Reflections", cfg.reflections);
            ui::describe("Costs around 1.5 ms per frame at 1440p.");
            ui::toggle("High dynamic range", cfg.hdr);
            ui::multi_combo("Overlays", cfg.overlays, {"FPS", "Ping", "Clock", "Memory"});
            ui::slider("Frame limit", cfg.fps, 30, 240, "%d fps");
        });
    });
}
static void page_controls() {
    ui::columns(2, [] {
        ui::card("Switches", "sliders", [] {
            ui::toggle("Vertical sync", cfg.vsync);
            ui::checkbox("Subtitles", cfg.checks[0]);
            ui::checkbox("Hints", cfg.checks[2]);
            ui::separator();
            ui::radio("Windowed", cfg.radio, 0); ui::radio("Borderless", cfg.radio, 1); ui::radio("Fullscreen", cfg.radio, 2);
        });
        ui::card("Numbers", "bars", [] {
            ui::slider("Sensitivity", cfg.sens, .1f, 4);
            ui::range("Draw distance", cfg.distance[0], cfg.distance[1], 0, 200, "%.0fm");
            ui::number("Save slots", cfg.count, 1, 1, 9);
            ui::progress("Disk usage", .63f);
        });
        ui::next_column();
        ui::card("Text", "edit", [] {
            ui::input("Display name", cfg.name, "Your name");
            ui::input("Access token", cfg.token, "Paste your token", MG_TEXT_PASSWORD);
            ui::keybind("Toggle menu", cfg.key);
            ui::keybind("Push to talk", cfg.talk);
        });
        ui::card("Buttons", "zap", [] {
            ui::row(2, [] { ui::button("Default"); if (ui::button("Accent", ui::Button::Accent, "check")) ui::notify(ui::Level::Success, "Saved", "Your changes are live."); });
            ui::row(2, [] { ui::button("Ghost", ui::Button::Ghost); if (ui::button("Delete", ui::Button::Danger, "trash")) ui::open_modal("delete"); });
        });
        ui::card("Status", "info", [] {
            ui::badge("Service", "Online", ui::Level::Success);
            ui::badge("Update", "Available", ui::Level::Warning);
        });
    });
    ui::modal("delete", "Delete this profile?", 360, [] {
        ui::muted("The profile and its key bindings will be removed. You can't undo this.");
        ui::row(2, [] {
            if (ui::button("Cancel")) ui::close_popup();
            if (ui::button("Delete profile", ui::Button::Danger)) { ui::close_popup(); ui::notify(ui::Level::Error, "Profile deleted"); }
        });
    });
}
static void page_dashboard() {
    static std::vector<float> a, b, c, bars = {42, 58, 51, 73, 66, 88, 79, 94, 71, 84, 97, 90};
    if (a.empty()) for (int i = 0; i < 90; i++) {
        a.push_back(48 + 14 * std::sin(i * .13f) + 6 * std::sin(i * .41f) + i * .22f);
        b.push_back(30 + 8 * std::cos(i * .2f) + 3 * std::sin(i * .7f));
        c.push_back(80 - i * .2f + 6 * std::sin(i * .33f));
    }
    ui::row(3, [] {
        ui::stat("Active sessions", "12,480", "+8.2%", ui::Level::Success, a);
        ui::stat("Median latency", "31 ms", "-4 ms", ui::Level::Success, c);
        ui::stat("Error rate", "0.42%", "+0.1%", ui::Level::Warning, b);
    });
    ui::columns(2, [] {
        ui::card("Requests per second", "chart", [] { ui::plot_line("rps", a, 0, 0, 150); });
        ui::next_column();
        ui::card("Builds this week", "bars", [] { ui::plot_bars("builds", bars, 0, 0, 150); });
    });
    ui::columns(2, [] {
        ui::card("Servers", "cpu", [] {
            struct Row { const char *name, *region; int load; };
            std::vector<Row> rows = {{"atlas-01", "Frankfurt", 62}, {"atlas-02", "Virginia", 88}, {"nova-01", "Tokyo", 34}, {"nova-02", "Sydney", 47}};
            ui::table("servers", {"Name", "Region", "Load", "Status"}, 0, [&](ui::Sort o) {
                std::sort(rows.begin(), rows.end(), [&](const Row& x, const Row& y) {
                    if (o.column < 0) return false;
                    int d = o.column == 1 ? std::strcmp(x.region, y.region) : o.column >= 2 ? x.load - y.load : std::strcmp(x.name, y.name);
                    return o.descending ? d > 0 : d < 0;
                });
                for (auto& r : rows) {
                    ui::table_row(); ui::cell(r.name); ui::cell(r.region); ui::cell(std::to_string(r.load) + "%");
                    ui::cell_badge(r.load > 80 ? "Busy" : "Healthy", r.load > 80 ? ui::Level::Warning : ui::Level::Success);
                }
            });
        });
        ui::next_column();
        ui::card("Capacity", "layers", [] { ui::row(3, [] { ui::gauge("CPU", "62%", .62f); ui::gauge("Memory", "48%", .48f); ui::gauge("Disk", "81%", .81f); }); });
    });
}
static void page_scripts() {
    static float ratio = .72f;
    ui::split("scripts", true, ratio, 0,
        [] { ui::text_area("code", script, 0, MG_TEXT_CODE | MG_TEXT_LINE_NUMBERS); },
        [] { ui::log("output", 0, [] { for (auto& l : output) ui::log_line(ui::Level::Info, "12:04:31", l.c_str()); }); });
}
static void page_motion() {
    ui::columns(2, [] {
        ui::card("Bloom", "sun", [] {
            ui::slider("Strength", bloom, 0, 2);
            ui::slider("Spread", bloom_radius, 0, 1);
            ui::muted("Only accent colors and effects glow. Text stays sharp.");
        });
        ui::card("Button effects", "zap", [] {
            ui::row(2, [] { ui::button("Glow"); ui::effect("glow"); ui::button("Edge"); ui::effect("edge"); });
            ui::row(2, [] { ui::button("Shine", ui::Button::Accent); ui::effect("shine"); ui::button("Pulse"); ui::effect("pulse"); });
            ui::row(3, [] {
                if (ui::button("Confetti")) ui::burst("confetti");
                ui::effect("ripple");
                if (ui::button("Sparks")) ui::burst("sparks");
                ui::effect("ripple");
                if (ui::button("Ring")) ui::burst("ring");
                ui::effect("ripple");
            });
        });
        ui::next_column();
        ui::card("Easing", "activity", [] {
            static bool right = false;
            if (mg_time() - std::floor(mg_time() / 3.2f) * 3.2f > 1.6f != right) right = !right;
            const char* names[] = {"Linear", "In", "Out", "In-out", "Back", "Elastic", "Bounce", "Spring"};
            for (int i = 0; i < 8; i++) {
                float r[4], to = right ? 1.f : 0.f;
                mg_item(names[i], 0, 19, r);
                float k = i < 7 ? ui::animate(names[i], to, 1.1f, (ui::Ease)i) : ui::spring(names[i], to, 90, 9), x0 = r[0] + 74, w = r[2] - 96;
                mg_draw_text(r[0], r[1] + 2, 12.5f, 0, mg_theme_color_get(MG_COL_TEXT_DIM), names[i]);
                mg_draw_rect(x0, r[1] + 8, w, 3, 1.5f, mg_theme_color_get(MG_COL_FIELD));
                mg_draw_circle(x0 + w * k, r[1] + 9.5f, 5.5f, mg_theme_color_get(MG_COL_ACCENT2));
            }
        });
        ui::card("Text effects", "edit", [] {
            ui::text_effect("Shimmering headline", "shimmer", 19);
            ui::text_effect("Riding the wave", "wave", 16);
            ui::text_effect("Every color at once", "rainbow", 16);
            ui::text_effect("Typed one letter at a time", "type", 16);
        });
    });
}
static void page_theme() {
    ui::columns(2, [] {
        ui::card("Theme", "palette", [] {
            for (int i = 0; i < mg_theme_count(); i++)
                if (ui::selectable(mg_theme_name(i), i == theme_index, i == theme_index ? "check" : "diamond")) { theme_index = i; ui::theme(mg_theme_name(i)); }
        });
        ui::next_column();
        ui::card("Layout", "grid", [] {
            ui::combo("Sidebar", layout, {"Full", "Stacked", "Icons"});
            ui::combo("Background", back, backs);
            static float accent[4] = {.23f, .51f, .96f, 1};
            if (ui::color("Accent", accent)) {
                auto q = [](float v) { return (mg_color_t)(v * 255 + .5f); };
                ui::accent(q(accent[0]) << 24 | q(accent[1]) << 16 | q(accent[2]) << 8 | 255);
            }
            static float zoom = 1;
            if (ui::slider("Zoom", zoom, .75f, 1.75f, "%.2fx")) mg_zoom(zoom);
        });
        ui::card("Saved state", "save", [] {
            ui::muted("Stores the value of every control you have seen.");
            ui::row(2, [] {
                if (ui::button("Save", ui::Button::Accent)) ui::notify(ui::save_state("showcase.state") ? ui::Level::Success : ui::Level::Error, "Save settings");
                if (ui::button("Load")) ui::notify(ui::load_state("showcase.state") ? ui::Level::Success : ui::Level::Error, "Load settings");
            });
            if (ui::button("Play the loading screen", ui::Button::Default, "play")) load_time = 0;
        });
    });
}

static void frame() {
    ui::bloom(bloom, bloom_radius);
    ui::background(backs[(size_t)back]);
    if (load_time >= 0) {
        load_time += 1.f / 60;
        ui::window("Loader", 460, 320, [] {
            ui::window_effect("stars", .8f);
            ui::loading(load_time < 1.5f ? "Checking for updates" : "Preparing your workspace", "This may take a moment", load_time < 1.5f ? -1 : (load_time - 1.5f) / 2);
        });
        if (load_time > 3.7f) load_time = -1;
        return;
    }
    ui::window("Showcase", 940, 640, [] {
        ui::window_effect(fx, .8f);
        ui::sidebar((ui::Sidebar)layout, [] {
            ui::brand("NOVA", "v2.4  |  studio", "planet");
            ui::nav_group("Settings");
            ui::nav("Visuals", "eye", page, 0);
            ui::nav("Controls", "sliders", page, 1);
            ui::nav_group("Workspace");
            ui::nav("Dashboard", "chart", page, 2);
            ui::nav("Scripts", "code", page, 3);
            ui::nav("Themes", "palette", page, 4);
            ui::nav("Motion", "zap", page, 5);
            ui::sidebar_bottom();
            ui::profile("taithedev", "Pro plan");
        });
        ui::header([] {
            const char* names[] = {"Visuals", "Controls", "Dashboard", "Scripts", "Themes", "Motion"};
            const char* subs[] = {"Camera, world and overlays", "Every input control", "Live overview", "Edit and run", "Make it yours", "Animation, glow and effects"};
            if (page == 0) ui::tabs("section", tab, {"Player", "Vehicles", "World"});
            else ui::title(names[page], subs[page]);
            ui::header_right();
            if (page == 3) {
                if (ui::icon_button("run", "play", "Run")) { output.push_back("Script finished"); ui::notify(ui::Level::Info, "Script finished"); }
                ui::icon_button("save", "save", "Save");
            } else ui::search("search", find, "Search settings");
            ui::window_controls();
        });
        ui::filter(find);
        ui::content([] {
            switch (page) {
            case 0: page_visuals(); break;
            case 1: page_controls(); break;
            case 2: page_dashboard(); break;
            case 3: page_scripts(); break;
            case 5: page_motion(); break;
            default: page_theme();
            }
        });
        ui::filter("");
        char fps[64];
        std::snprintf(fps, sizeof fps, "Draw calls: %d  |  Primitives: %d", mg_stat_draw_calls(), mg_stat_primitives());
        ui::footer("Nova Studio", fps);
    });
}

int main(int argc, char** argv) {
    const char *shot = nullptr, *theme = "ocean";
    int w = 1100, h = 760, frames = 60;
    bool toast = false;
    float mx = -1, my = -1;
    for (int i = 1; i + 1 < argc; i += 2) {
        std::string k = argv[i];
        const char* v = argv[i + 1];
        if (k == "--shot") shot = v;
        else if (k == "--theme") theme = v;
        else if (k == "--page") page = std::atoi(v);
        else if (k == "--layout") layout = std::atoi(v);
        else if (k == "--effect") fx = v;
        else if (k == "--frames") frames = std::atoi(v);
        else if (k == "--click") std::sscanf(v, "%f,%f", &mx, &my);
        else if (k == "--toast") toast = std::atoi(v) != 0;
        else if (k == "--loader") load_time = (float)std::atof(v);
        else if (k == "--find") find = v;
        else if (k == "--bloom") bloom = (float)std::atof(v);
        else if (k == "--size") std::sscanf(v, "%dx%d", &w, &h);
        else if (k == "--back") { for (size_t j = 0; j < backs.size(); j++) if (!std::strcmp(backs[j], v)) back = (int)j; }
    }
    if (!mg_app_open("MeGUI showcase", w, h, shot ? MG_APP_HIDDEN : 0)) { std::fprintf(stderr, "MeGUI: %s\n", mg_error()); return 1; }
    ui::theme(theme);
    ui::page_motion(ui::Motion::Up);
    if (!ui::register_effect("ember", ember)) std::fprintf(stderr, "%s\n", mg_error());
    for (int i = 0; i < mg_theme_count(); i++) if (!std::strcmp(mg_theme_name(i), theme)) theme_index = i;
    float hold = load_time;
    for (int n = 0; mg_app_begin(); n++) {
        if (shot) {
            if (mx >= 0 && n >= 20) mg_input_mouse(mx, my);
            if (mx >= 0 && (n == 24 || n == 25)) mg_input_button(0, n == 24);
            if (toast && n == 15) { ui::notify(ui::Level::Success, "Profile saved", "Your settings were written to disk."); ui::notify(ui::Level::Warning, "Update available", "Version 2.5 is ready to install."); }
            if (hold >= 0) load_time = hold;
            if (n == frames) mg_screenshot(shot);
        }
        frame();
        mg_app_end();
        if (shot && n == frames) break;
    }
    mg_app_close();
    return 0;
}
