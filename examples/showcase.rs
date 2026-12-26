// Run it:            cargo run --release --example showcase
// Render to a file:  cargo run --release --example showcase -- --shot out.png --theme rose --page 1
use megui::{App, ButtonStyle, Level, Motion, TextOptions, Ui, WindowOptions};

#[derive(PartialEq, Clone, Copy)]
enum Page { World, Editor, Build }

struct State {
    page: Page, tab: usize, find: String, theme: usize,
    fog: bool, weather: bool, grid: bool, snap: bool, shadows: bool,
    density: f32, wind: f32, time: f32, near: f32, far: f32, copies: f32, seed: i32,
    sky: usize, layers: u32, tint: [f32; 4], key: i32, script: String,
}

fn world(ui: &Ui, s: &mut State) {
    ui.columns(2, || {
        ui.card_toggle("Fog", "layers", &mut s.fog, || {
            ui.slider_format("Density", &mut s.density, 0.0..=100.0, "%.0f%%");
            ui.range("Distance", &mut s.near, &mut s.far, 0.0..=500.0, "%.0fm");
            ui.color("Tint", &mut s.tint);
        });
        ui.card_toggle("Weather", "sun", &mut s.weather, || {
            ui.slider_format("Wind", &mut s.wind, 0.0..=40.0, "%.0f m/s");
            ui.slider_format("Time of day", &mut s.time, 0.0..=24.0, "%.1f h");
            ui.combo("Sky", &mut s.sky, &["Clear", "Overcast", "Sunset", "Night"]);
        });
        ui.next_column();
        ui.card("Viewport", "eye", || {
            ui.toggle("Grid", &mut s.grid);
            ui.settings(|| { ui.number("Copies", &mut s.copies, 1.0, 1.0..=64.0, "%.0f"); });
            ui.toggle("Snap to grid", &mut s.snap);
            ui.describe("Costs around 1 ms per frame.");
            ui.toggle("Soft shadows", &mut s.shadows);
            ui.multi_combo("Layers", &mut s.layers, &["Terrain", "Props", "Lights", "Water"]);
            ui.keybind("Quick look", &mut s.key);
        });
        ui.card("Generate", "zap", || {
            ui.slider("Seed", &mut s.seed, 0..=9999);
            ui.row(2, || {
                if ui.button_styled("Build", ButtonStyle::Accent, "play") { ui.notify(Level::Success, "World ready", "Built in 0.4 s."); }
                ui.effect("shine", 1.0);
                if ui.button("Shuffle") { s.seed = (s.seed * 7919 + 104_729) % 10_000; }
            });
        });
    });
}

fn build(ui: &Ui, times: &[f32]) {
    ui.row(3, || {
        ui.stat("Build time", "8.4 s", "-1.2 s", Level::Success, times);
        ui.stat("Tests", "1,284", "+16", Level::Success, &times[8..]);
        ui.stat("Warnings", "3", "+1", Level::Warning, &times[16..]);
    });
    ui.columns(2, || {
        ui.card("Build time", "chart", || ui.plot_line("time", times, None, 150.0));
        ui.next_column();
        ui.card("Crates", "cube", || {
            let mut rows = [("engine", 4.1f32), ("physics", 2.6), ("audio", 0.9), ("tools", 0.8)];
            ui.table("crates", &["Name", "Time", "Status"], 0.0, |sort| {
                match sort {
                    Some((0, _)) => rows.sort_by(|a, b| a.0.cmp(b.0)),
                    Some(_) => rows.sort_by(|a, b| a.1.total_cmp(&b.1)),
                    None => {}
                }
                if matches!(sort, Some((_, true))) { rows.reverse(); }
                for (name, time) in rows {
                    ui.table_row(false);
                    ui.cell(name);
                    ui.cell(&format!("{time:.1} s"));
                    if time > 4.0 { ui.cell_badge("Slow", Level::Warning) } else { ui.cell_badge("Passed", Level::Success) }
                }
            });
        });
    });
    ui.panel("Output", "terminal", 0.0, || {
        ui.log("log", 0.0, || {
            ui.log_line(Level::Info, "09:14:02", "Compiling engine v0.4.0");
            ui.log_line(Level::Warning, "09:14:05", "unused variable: `delta`");
            ui.log_line(Level::Success, "09:14:10", "Finished `release` profile in 8.4 s");
        });
    });
}

fn main() -> Result<(), megui::Error> {
    let args: Vec<String> = std::env::args().collect();
    let arg = |name: &str| args.iter().position(|a| a == name).and_then(|i| args.get(i + 1)).map(String::as_str);
    let shot = arg("--shot");
    let back = arg("--back").unwrap_or("silk");
    let mut s = State {
        page: match arg("--page") { Some("1") => Page::Editor, Some("2") => Page::Build, _ => Page::World },
        tab: 0, find: String::new(), theme: 0,
        fog: true, weather: true, grid: true, snap: false, shadows: true,
        density: 42.0, wind: 12.0, time: 17.5, near: 60.0, far: 380.0, copies: 8.0, seed: 4821,
        sky: 2, layers: 0b0111, tint: [0.95, 0.55, 0.45, 1.0], key: 'Q' as i32,
        script: "use megui::run;\n\n// Your variables are the state\nfn main() {\n    let mut speed = 40;\n    run(\"Demo\", 640, 480, |ui| {\n        ui.window(\"Demo\", || ui.content(|| {\n            ui.slider(\"Speed\", &mut speed, 0..=100);\n        }));\n    }).unwrap();\n}\n".into(),
    };
    let times: Vec<f32> = (0..60).map(|i| { let x = i as f32; 11.0 - x * 0.04 + (x * 0.35).sin() * 1.2 + (x * 0.9).cos() * 0.5 }).collect();
    let mut frame = 0;

    let mut app = App::new("MeGUI for Rust", 1100, 760).system_frame();
    if shot.is_some() { app = app.hidden(); }
    app.run(|ui| {
        if frame == 0 {
            ui.theme(arg("--theme").unwrap_or("rose"));
            ui.bloom(0.6, 0.6);
            ui.page_motion(Motion::Up, 0.4, 0.05);
        }
        if let Some(file) = shot {
            if frame == 60 { ui.screenshot(file); }
            if frame == 61 { ui.quit(); }
        }
        frame += 1;

        ui.background(back);
        ui.floating_window("Showcase", 940.0, 640.0, WindowOptions::default(), || {
            ui.sidebar(|| {
                ui.brand("NOVA", "MeGUI for Rust", "planet");
                ui.nav_group("Scene");
                ui.nav("World", "globe", &mut s.page, Page::World);
                ui.nav("Editor", "code", &mut s.page, Page::Editor);
                ui.nav_group("Project");
                ui.nav("Build", "cube", &mut s.page, Page::Build);
                ui.sidebar_bottom();
                if ui.profile("taithedev", "Next theme") {
                    let themes = ui.themes();
                    s.theme = (s.theme + 1) % themes.len();
                    ui.theme(&themes[s.theme]);
                }
            });
            ui.header(|| {
                ui.tabs("mode", &mut s.tab, &["Design", "Preview"]);
                ui.header_right();
                ui.search("search", &mut s.find, "Search settings");
                if ui.window_controls() { ui.quit(); }
            });
            ui.filter(&s.find);
            ui.content(|| match s.page {
                Page::World => world(ui, &mut s),
                Page::Editor => { ui.text_area("code", &mut s.script, 0.0, TextOptions::CODE); }
                Page::Build => build(ui, &times),
            });
            ui.filter("");
            ui.footer("Nova Studio", &format!("Draw calls: {}  |  Primitives: {}", ui.draw_calls(), ui.primitives()));
        });
    })
}
