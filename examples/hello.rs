use megui::{ButtonStyle, Level};

fn main() -> Result<(), megui::Error> {
    let (mut enabled, mut volume, mut name) = (true, 0.6, String::new());

    megui::run("Hello MeGUI", 460, 380, |ui| {
        ui.window("Hello", || {
            ui.header(|| {
                ui.title("Hello MeGUI", "Your first window");
                ui.header_right();
                ui.window_controls();
            });
            ui.content(|| {
                ui.card_toggle("Sound", "volume", &mut enabled, || {
                    ui.slider("Volume", &mut volume, 0.0..=1.0);
                });
                ui.card("Profile", "user", || {
                    ui.input("Name", &mut name, "Type your name");
                    if ui.button_styled("Say hello", ButtonStyle::Accent, "") {
                        ui.notify(Level::Success, "Hello!", if name.is_empty() { "Nice to meet you." } else { &name });
                    }
                });
            });
        });
    })
}
