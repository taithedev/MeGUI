// The smallest useful app.
#include <megui.hpp>
namespace ui = megui;

int main() {
    bool enabled = true;
    float volume = 0.6f;
    std::string name;

    return ui::run("Hello MeGUI", 460, 380, [&] {
        ui::window("Hello", [&] {
            ui::header([&] {
                ui::title("Hello MeGUI", "Your first window");
                ui::header_right();
                ui::window_controls();
            });
            ui::content([&] {
                ui::card("Sound", "volume", enabled, [&] {
                    ui::slider("Volume", volume, 0, 1);
                });
                ui::card("Profile", "user", [&] {
                    ui::input("Name", name, "Type your name");
                    if (ui::button("Say hello", ui::Button::Accent))
                        ui::notify(ui::Level::Success, "Hello!", name.empty() ? "Nice to meet you." : name.c_str());
                });
            });
        });
    });
}
