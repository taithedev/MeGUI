// Docking, a shader background, springs, drag and drop and a list with a million rows.
// Run it:            cargo run --release --example workspace
// Render to a file:  cargo run --release --example workspace -- --shot out.png
use megui::{App, ButtonStyle, Dock, Ease, Level, Ui};

const EMBER: &str = r"
vec3 effect(vec2 uv, float aspect, float time) {
    float n = fbm(uv * 3. + vec2(0., time * .25));
    return mix(BACK, ACCENT, n * n * uv.y * .9);
}";

struct State { slots: [Option<usize>; 4], picked: usize, big: bool, console: bool, speed: f32, lines: Vec<String> }
const ITEMS: [(&str, &str); 4] = [("Lantern", "sun"), ("Shield", "shield"), ("Map", "globe"), ("Key", "lock")];

fn stage(ui: &Ui, s: &mut State) {
    // A spring makes the dial overshoot a little and settle.
    let size = ui.spring("size", if s.big { 92.0 } else { 58.0 }, 220.0, 13.0);
    let area = ui.item("stage", 0.0, 230.0);
    if area.clicked {
        s.big = !s.big;
        let (x, y) = ui.mouse();
        ui.burst("ring", x, y);
        s.lines.push(format!("Dial set to {}", if s.big { "large" } else { "small" }));
    }
    let (x, y) = (area.x + area.width / 2.0, area.y + area.height / 2.0);
    ui.emission(Some(1.0));
    for i in 0..48 {
        let turn = i as f32 / 48.0;
        let lit = (turn - ui.repeat(6.0 / s.speed.max(0.1))).rem_euclid(1.0);
        let (sin, cos) = (turn * std::f32::consts::TAU).sin_cos();
        let alpha = (40.0 + 215.0 * lit * lit) as u32;
        ui.draw_line((x + cos * size, y + sin * size), (x + cos * (size + 12.0), y + sin * (size + 12.0)), 3.0, 0xFF9A5C00 | alpha);
    }
    ui.emission(None);
    ui.draw_text(x - ui.text_width("Click", 15.0, true) / 2.0, y - 8.0, 15.0, true, 0xF4F4F6FF, "Click");
    ui.slider("Speed", &mut s.speed, 0.2..=4.0);
}

fn inventory(ui: &Ui, s: &mut State) {
    ui.muted("Drag an item to a slot");
    for (i, (name, icon)) in ITEMS.iter().enumerate() {
        if ui.selectable(name, icon, s.picked == i) { s.picked = i; }
        ui.drag_source("item", i as i32, name);
    }
    ui.separator();
    for i in 0..s.slots.len() {
        let name = s.slots[i].map_or("Empty", |n| ITEMS[n].0);
        ui.button(&format!("Slot {}: {name}", i + 1));
        if let Some(n) = ui.drop_target("item") {
            s.slots[i] = Some(n as usize);
            s.lines.push(format!("{} moved to slot {}", ITEMS[n as usize].0, i + 1));
        }
    }
}

fn main() -> Result<(), megui::Error> {
    let shot = std::env::args().skip_while(|a| a != "--shot").nth(1);
    let mut s = State { slots: [Some(0), None, None, None], picked: 1, big: true, console: true, speed: 1.0, lines: vec!["Workspace ready".into()] };
    let mut frame = 0;
    let mut app = App::new("Workspace", 1100, 760).system_frame();
    if shot.is_some() { app = app.hidden(); }
    app.run(|ui| {
        if frame == 0 {
            ui.theme("rose");
            ui.accent_gradient(0xF2703DFF, 0xFFB067FF);
            ui.bloom(0.8, 0.6);
            if let Err(e) = ui.register_effect("ember", EMBER) { eprintln!("{e}"); }
        }
        if let Some(file) = &shot {
            if frame == 80 { ui.screenshot(file); }
            if frame == 81 { ui.quit(); }
        }
        frame += 1;

        ui.background("ember");
        ui.window("Workspace", || {
            ui.header(|| {
                ui.brand("Workspace", "", "layers");
                ui.menu("View", || {
                    if ui.menu_item("Reset layout", "grid", "") { ui.dock_reset("main"); }
                    if ui.menu_item(if s.console { "Hide console" } else { "Show console" }, "terminal", "") { s.console = !s.console; }
                });
                ui.header_right();
                if ui.button_styled("Publish", ButtonStyle::Accent, "upload") {
                    let (x, y) = ui.mouse();
                    ui.burst("confetti", x, y);
                    ui.notify(Level::Success, "Published", "Everyone can see it now.");
                }
                ui.effect("shine", 1.0);
            });
            let mut console = s.console;
            ui.dock("main", 0.0, || {
                ui.dock_panel("Stage", "zap", Dock::Center, 0.0, || {
                    ui.text_effect("Everything here moves", "shimmer", 22.0);
                    stage(ui, &mut s);
                });
                ui.dock_panel("Inventory", "cube", Dock::Left, 0.24, || inventory(ui, &mut s));
                ui.dock_panel("Records", "list", Dock::Right, 0.26, || {
                    ui.muted("1,000,000 rows, only the visible ones are drawn");
                    ui.list("rows", 0.0, 1_000_000, 26.0, |i| {
                        let row = ui.item(&i.to_string(), 0.0, 26.0);
                        let glow = ui.animate(&format!("hover{i}"), if row.hovered { 1.0 } else { 0.0 }, 0.15, Ease::Out);
                        ui.draw_rect(row.x, row.y, row.width, row.height, 6.0, 0xFFFFFF00 | (glow * 24.0) as u32);
                        ui.draw_text(row.x + 8.0, row.y + 6.0, 13.0, false, 0xC9C9D2FF, &format!("Record {}", i + 1));
                    });
                });
                ui.dock_panel_closable("Console", "terminal", &mut console, Dock::Bottom, 0.24, || {
                    ui.log("log", 0.0, || for line in &s.lines { ui.log_line(Level::Info, "now", line) });
                });
            });
            s.console = console;
        });
    })
}
