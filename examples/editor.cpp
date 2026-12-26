// A game-editor layout: scene tree, viewport, inspector and console in resizable panes.
#include <megui.hpp>
#include <cmath>
#include <cstdlib>
namespace ui = megui;

static int selected = 3;
static float left = .22f, right = .72f, low = .68f, pos[3] = {0, 4.5f, -12}, rough = .35f, metal = .8f, tint[4] = {.36f, .56f, .97f, 1};
static bool visible = true, cast = true, playing = false;
static int body = 1;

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
            ui::space(8);
            static int mode = 0;
            ui::tabs("mode", mode, {"Move", "Rotate", "Scale"});
            ui::header_right();
            if (ui::icon_button("play", playing ? "pause" : "play", playing ? "Pause" : "Play")) playing = !playing;
            ui::icon_button("save", "save", "Save scene");
            ui::icon_button("settings", "settings", "Project settings");
        });
        ui::content([] {
            ui::split("left", false, left, 0, [] {
                ui::panel("Scene", "layers", 0, [] {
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
            }, [] {
                ui::split("right", false, right, 0, [] {
                    ui::split("low", true, low, 0, viewport, [] {
                        ui::log("console", 0, [] {
                            ui::log_line(ui::Level::Info, "09:14:02", "Scene loaded in 182 ms");
                            ui::log_line(ui::Level::Success, "09:14:02", "Compiled 24 shaders");
                            ui::log_line(ui::Level::Warning, "09:14:05", "Texture 'crate_normal' has no mipmaps");
                            ui::log_line(ui::Level::Info, "09:14:09", "Autosave complete");
                            ui::log_line(ui::Level::Error, "09:14:11", "Missing script on 'Lamp post'");
                        });
                    });
                }, [] {
                    ui::panel("Inspector", "sliders", 0, [] {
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
                });
            });
        });
        ui::footer("Scene: courtyard.scene", "MeGUI");
    });
}

int main(int argc, char** argv) {
    const char* shot = argc > 2 && !std::strcmp(argv[1], "--shot") ? argv[2] : nullptr;
    if (!mg_app_open("Forge editor", 1200, 760, shot ? MG_APP_HIDDEN : 0)) { std::fprintf(stderr, "MeGUI: %s\n", mg_error()); return 1; }
    ui::theme("graphite");
    for (int n = 0; mg_app_begin(); n++) {
        if (shot && n == 40) mg_screenshot(shot);
        frame();
        mg_app_end();
        if (shot && n == 40) break;
    }
    mg_app_close();
    return 0;
}
