// A game-editor layout. Drag any tab to rearrange, split or float it; the layout is saved with the state.
#include <megui.hpp>
#include <cmath>
#include <cstdlib>
namespace ui = megui;

static ui::Dock inspector_side = ui::Dock::Right, console_side = ui::Dock::Bottom;

static int selected = 3;
static float pos[3] = {0, 4.5f, -12}, rough = .35f, metal = .8f, tint[4] = {.36f, .56f, .97f, 1};
static bool visible = true, cast = true, playing = false;
static int body = 1;
static bool console_open = true;

static void viewport() {
    float r[4];
    int hit = mg_item("viewport", 0, 0, r);
    float x = r[0], y = r[1], w = r[2], h = r[3], cx = x + w / 2, hz = y + h * .46f, t = mg_time();
    mg_draw_gradient(x, y, w, h, 8, 0x1B2436FF, 0x0C0F17FF, 1);
    for (int i = -14; i <= 14; i++) mg_draw_line(cx + i * 14.f, hz, std::min(std::max(cx + i * w * .16f, x), x + w), i * w * .16f > w / 2 || i * w * .16f < -w / 2 ? hz + (y + h - hz) * (w / 2 - std::abs(i) * 14.f) / (std::abs(i) * (w * .16f - 14)) : y + h, 1, 0x7F9CCB2E);
    for (int i = 1; i < 11; i++) { float k = std::pow(i / 11.f, 2.2f), ly = hz + (y + h - hz) * k; mg_draw_line(x, ly, x + w, ly, 1, 0x7F9CCB2E); }
    // A rotating wireframe cube, drawn with the same primitives the widgets use.
    float a = playing ? t * .8f : .6f, s = std::min(w, h) * .2f, px[8], py[8];
    for (int i = 0; i < 8; i++) {
        float vx = i & 1 ? 1.f : -1.f, vy = i & 2 ? 1.f : -1.f, vz = i & 4 ? 1.f : -1.f;
        float rx = vx * std::cos(a) - vz * std::sin(a), z0 = vx * std::sin(a) + vz * std::cos(a);
        float ry = vy * .88f - z0 * .47f, rz = vy * .47f + z0 * .88f, p = 5 / (6 + rz); // tilt, then project
        px[i] = cx + rx * s * p; py[i] = y + h * .52f + ry * s * p;
    }
    auto q = [](float v) { return (mg_color_t)(v * 255 + .5f); };
    mg_color_t c = q(tint[0]) << 24 | q(tint[1]) << 16 | q(tint[2]) << 8 | 255;
    mg_draw_shadow(cx - s, y + h * .52f - s, s * 2, s * 2, s, 46, (c & 0xFFFFFF00) | 0x55);
    for (int i = 0; i < 8; i++) for (int b = 1; b < 8; b <<= 1) if (!(i & b)) mg_draw_line(px[i], py[i], px[i | b], py[i | b], 2, c);
    for (int i = 0; i < 8; i++) mg_draw_circle(px[i], py[i], 3.5f, 0xFFFFFFFF);
    mg_draw_text(x + 12, y + 10, 11.5f, 0, 0xFFFFFF99, playing ? "Perspective  |  Playing" : "Perspective  |  Paused");
    if (hit & MG_ITEM_CLICKED) selected = 3;
}

static void frame() {
    ui::window("Editor", [] {
        ui::header([] {
            ui::brand("Forge", "", "cube");
            ui::menu("File", [] {
                ui::menu_item("New scene", "plus", "Ctrl+N");
                ui::menu_item("Open", "folder", "Ctrl+O");
                ui::menu_item("Save", "save", "Ctrl+S");
                ui::separator();
                if (ui::menu_item("Exit", "x")) ui::quit();
            });
            ui::menu("View", [] {
                if (ui::menu_item("Reset layout", "grid")) { ui::dock_reset("workspace"); console_open = true; }
                if (ui::menu_item(console_open ? "Hide console" : "Show console", "terminal")) console_open = !console_open;
            });
            ui::space(8);
            static int mode = 0;
            ui::tabs("mode", mode, {"Move", "Rotate", "Scale"});
            ui::header_right();
            if (ui::icon_button("play", playing ? "pause" : "play", playing ? "Pause" : "Play")) playing = !playing;
            if (ui::icon_button("layout", "grid", "Reset the layout")) { ui::dock_reset("workspace"); console_open = true; }
            ui::icon_button("save", "save", "Save scene");
            ui::icon_button("settings", "settings", "Project settings");
        });
        ui::content([] {
            ui::dock("workspace", [] {
                ui::dock_panel("Viewport", "camera", ui::Dock::Center, 0, viewport);
                ui::dock_panel("Shader", "code", ui::Dock::Center, 0, [] {
                    static std::string code = "// Runs once per pixel\nfloat4 main(float2 uv) {\n    float glow = 1 - length(uv - 0.5);\n    return float4(glow, glow * 0.6, 1, 1);\n}\n";
                    ui::text_area("code", code, 0, MG_TEXT_CODE | MG_TEXT_LINE_NUMBERS);
                });
                ui::dock_panel("Scene", "layers", ui::Dock::Left, .2f, [] {
                    ui::tree("World", "globe", selected, 0, [] {
                        ui::leaf("Sun", "sun", selected, 1);
                        ui::leaf("Main camera", "camera", selected, 2);
                        ui::tree("Props", "folder", selected, 10, [] {
                            ui::leaf("Crate", "cube", selected, 3);
                            ui::leaf("Barrel", "cube", selected, 4);
                            ui::leaf("Lamp post", "zap", selected, 5);
                        });
                        ui::tree("Characters", "users", selected, 11, [] { ui::leaf("Player", "user", selected, 6); ui::leaf("Guide", "user", selected, 7); });
                    });
                });
                ui::dock_panel("Stats", "activity", ui::Dock::Below, .34f, [] {
                    static std::vector<float> ms;
                    if (ms.empty()) for (int i = 0; i < 60; i++) ms.push_back(6.2f + std::sin(i * .4f) + .6f * std::sin(i * 1.7f));
                    ui::badge("Frame time", "6.4 ms", ui::Level::Success);
                    ui::plot_line("ms", ms, 0, 0, 90);
                });
                ui::dock_panel("Inspector", "sliders", inspector_side, .25f, [] {
                    static std::string name = "Crate";
                    ui::input("Name", name);
                    ui::toggle("Visible", visible);
                    ui::separator();
                    ui::number("Position X", pos[0], .5f, -999, 999, "%.1f");
                    ui::number("Position Y", pos[1], .5f, -999, 999, "%.1f");
                    ui::number("Position Z", pos[2], .5f, -999, 999, "%.1f");
                    ui::separator();
                    ui::color("Tint", tint);
                    ui::slider("Roughness", rough, 0, 1);
                    ui::slider("Metallic", metal, 0, 1);
                    ui::combo("Body", body, {"Static", "Dynamic", "Kinematic"});
                    ui::checkbox("Cast shadows", cast);
                });
                ui::dock_panel("Console", "terminal", console_open, console_side, .24f, [] {
                    ui::log("console", 0, [] {
                        ui::log_line(ui::Level::Info, "09:14:02", "Scene loaded in 182 ms");
                        ui::log_line(ui::Level::Success, "09:14:02", "Compiled 24 shaders");
                        ui::log_line(ui::Level::Warning, "09:14:05", "Texture 'crate_normal' has no mipmaps");
                        ui::log_line(ui::Level::Info, "09:14:09", "Autosave complete");
                        ui::log_line(ui::Level::Error, "09:14:11", "Missing script on 'Lamp post'");
                    });
                });
            });
        });
        ui::footer("Scene: courtyard.scene", "MeGUI");
    });
}

int main(int argc, char** argv) {
    const char* shot = argc > 2 && !std::strcmp(argv[1], "--shot") ? argv[2] : nullptr;
    bool drag = argc > 3 && !std::strcmp(argv[3], "--drag"); // show a panel being moved
    if (argc > 3 && !std::strcmp(argv[3], "--windows")) { inspector_side = ui::Dock::Outside; console_side = ui::Dock::Below; } // start with a separate window that holds both
    if (!mg_app_open("Forge editor", 1200, 760, shot ? MG_APP_HIDDEN : 0)) { std::fprintf(stderr, "MeGUI: %s\n", mg_error()); return 1; }
    ui::theme("graphite");
    ui::bloom(.5f);
    if (!shot) { mg_app_run([](void*) { frame(); }, nullptr); return 0; } // also runs in a browser
    for (int n = 0; mg_app_begin(); n++) {
        if (shot && n == 60) mg_screenshot(shot);
        if (drag && n == 20) mg_input_mouse(960, 82);
        if (drag && n == 22) mg_input_button(0, 1);
        if (drag && n > 24) mg_input_mouse(581.f, 326.f);
        frame();
        mg_app_end();
        if (shot && n == 60) break;
    }
    mg_app_close();
    return 0;
}
