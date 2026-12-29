//! Headless tests for the Rust layer. The core has its own suite on the cpp branch.
use megui::{ButtonStyle, Direction, Dock, Ease, Embedded, Level, Metric, Motion, OutsideKind, Play, Presence, Series, Sharing, Skeleton, SoundEvent, Style, TextOptions, ThemeColor, Ui, Wave, WindowOptions};
use std::sync::{Mutex, MutexGuard};

/// The core is a singleton, so tests take turns.
static TURN: Mutex<()> = Mutex::new(());
fn start() -> (MutexGuard<'static, ()>, Embedded) {
    let turn = TURN.lock().unwrap_or_else(|e| e.into_inner());
    (turn, Embedded::headless().unwrap())
}
fn frame(e: &mut Embedded, build: &mut dyn FnMut(&Ui)) {
    e.frame(800.0, 600.0, 1.0, 1.0 / 60.0, |ui| {
        ui.floating_window("W", 500.0, 560.0, WindowOptions::default(), || ui.content(|| build(ui)));
    });
}
fn click(e: &mut Embedded, x: f32, y: f32, build: &mut dyn FnMut(&Ui)) {
    e.mouse(x, y);
    frame(e, build);
    e.mouse_button(0, true);
    frame(e, build);
    e.mouse_button(0, false);
    frame(e, build);
}

#[derive(Debug, PartialEq, Clone, Copy)]
enum Page { Home, Other }

#[test]
fn controls_write_back() {
    let (_turn, mut e) = start();
    let (mut on, mut text, mut page) = (false, String::from("h\u{e9}llo \u{20ac}"), Page::Home);
    let (mut a, mut b) = ((0.0, 0.0), (0.0, 0.0));
    let mut c = (0.0, 0.0);
    let mut build = |ui: &Ui| {
        let i = ui.item("a", 0.0, 10.0);
        a = (i.x + 20.0, i.y + i.height + 20.0);
        ui.toggle("Toggle", &mut on);
        let i = ui.item("b", 0.0, 10.0);
        b = (i.x + i.width - 20.0, i.y + i.height + 42.0);
        ui.input("Text", &mut text, "");
        let i = ui.item("c", 0.0, 10.0);
        c = (i.x + 20.0, i.y + i.height + 20.0);
        ui.radio("Other", &mut page, Page::Other);
        // Positions are only known while building, so hand them out here.
        POSITIONS.with(|p| p.set([a, b, c]));
    };
    for _ in 0..30 { frame(&mut e, &mut build); }
    let [a, b, c] = POSITIONS.with(|p| p.get());
    click(&mut e, a.0, a.1, &mut build);
    click(&mut e, b.0, b.1, &mut build);
    for ch in "\u{fc}!".chars() { e.char(ch); }
    frame(&mut e, &mut build);
    click(&mut e, c.0, c.1, &mut build);
    assert!(on);
    assert_eq!(text, "h\u{e9}llo \u{20ac}\u{fc}!");
    assert_eq!(page, Page::Other);
}
thread_local!(static POSITIONS: std::cell::Cell<[(f32, f32); 3]> = const { std::cell::Cell::new([(0.0, 0.0); 3]) });

#[test]
fn drawing_changes_nothing() {
    let (_turn, mut e) = start();
    let (mut combo, mut mask, mut color, mut key, mut ratio, mut int, mut far) = (1usize, 5u32, [0.1, 0.2, 0.3, 0.4], 70, 0.4, 7, 9999usize);
    let mut selected = Some("x");
    let mut primitives = 0;
    for _ in 0..10 {
        frame(&mut e, &mut |ui| {
            ui.combo("Combo", &mut combo, &["a", "b"]);
            ui.combo("Out of range", &mut far, &["a", "b"]);
            ui.combo("Empty", &mut far, &[]);
            ui.multi_combo("Mask", &mut mask, &["a", "b", "c"]);
            ui.color("Color", &mut color);
            ui.keybind("Key", &mut key);
            ui.slider("Int", &mut int, 0..=10);
            ui.slider_format("Odd format", &mut int, 0..=10, "%s%n%s");
            ui.plot_line("p", &[], None, 100.0);
            ui.plot_bars("b", &[1.0, f32::NAN, 3.0], None, 100.0);
            ui.stat("s", "1", "", Level::Info, &[]);
            ui.split("sp", Direction::SideBySide, &mut ratio, 80.0, || ui.text("left"), || ui.text("right"));
            ui.tree("Tree", "", &mut selected, Some("t"), |s| { ui.leaf("Leaf", "", s, None); });
            ui.table("t", &["A"], 0.0, |sort| { assert_eq!(sort, None); ui.table_row(false); ui.cell("1"); });
            ui.text("cut\0here");
            ui.popup("closed", 100.0, || panic!("a closed popup must not build"));
            ui.text_area("area", &mut String::from("a\nb"), 60.0, TextOptions::CODE);
            primitives = ui.primitives();
        });
    }
    assert_eq!((combo, mask, color, key, ratio, int, far, selected), (1, 5, [0.1, 0.2, 0.3, 0.4], 70, 0.4, 7, 9999, Some("x")));
    assert!(primitives > 100);
}

#[test]
fn state_round_trip() {
    let (_turn, mut e) = start();
    let file = std::env::temp_dir().join(format!("megui-{}.state", std::process::id()));
    let (mut on, mut name, mut value) = (true, String::from("line \u{1f642}"), 0.25f32);
    frame(&mut e, &mut |ui| { ui.toggle("On", &mut on); ui.input("Name", &mut name, ""); ui.slider("Value", &mut value, 0.0..=1.0); });
    frame(&mut e, &mut |ui| assert!(ui.save_state(&file)));
    (on, name, value) = (false, String::new(), 0.0);
    frame(&mut e, &mut |ui| assert!(ui.load_state(&file)));
    frame(&mut e, &mut |ui| { ui.toggle("On", &mut on); ui.input("Name", &mut name, ""); ui.slider("Value", &mut value, 0.0..=1.0); });
    std::fs::remove_file(&file).unwrap();
    assert_eq!((on, name.as_str(), value), (true, "line \u{1f642}", 0.25));
}

#[test]
fn one_app_at_a_time_and_panics_clean_up() {
    let (_turn, mut e) = start();
    assert!(Embedded::headless().is_err());
    let result = std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| frame(&mut e, &mut |ui| ui.card("C", "", || panic!("on purpose")))));
    assert!(result.is_err());
    frame(&mut e, &mut |ui| ui.text("still fine"));
    drop(e);
    assert!(Embedded::headless().is_ok());
}

#[test]
fn docking_lists_and_motion() {
    let (_turn, mut e) = start();
    let (mut open, mut shown, mut rows, mut value) = (true, 0, 0, 0.0);
    for target in [1.0, 2.0] {
        for _ in 0..60 {
            shown = 0;
            rows = 0;
            frame(&mut e, &mut |ui| {
                ui.bloom(1.0, 0.5);
                ui.page_motion(Motion::Up, 0.3, 0.05);
                ui.dock("d", 200.0, || {
                    ui.dock_panel("A", "cube", Dock::Center, 0.0, || shown += 1);
                    ui.dock_panel("Behind", "", Dock::Center, 0.0, || panic!("a hidden tab must not build"));
                    ui.dock_panel_closable("B", "", &mut open, Dock::Left, 0.3, || shown += 1);
                });
                ui.list("l", 100.0, 1_000_000, 20.0, |i| { assert_eq!(i, rows); rows += 1; ui.item(&i.to_string(), 0.0, 20.0); });
                value = ui.animate("v", target, 0.2, Ease::InOut);
                ui.motion("m", Motion::Zoom, 0.2, 0.0, || ui.group(4.0, 0.0, 0.9, 0.5, || ui.text("x")));
                ui.button("Go");
                ui.effect("shine", 1.0);
                ui.drag_source("t", 1, "x");
                assert_eq!(ui.drop_target("t"), None);
                ui.text_effect("Hello", "wave", 0.0);
                ui.menu("File", || panic!("a closed menu must not build"));
                assert_eq!(ui.keyframes(&[[0.0, 1.0], [1.0, 3.0]], 0.5, Ease::Linear), 2.0);
            });
        }
        assert_eq!(value, target);
    }
    assert!(open);
    assert_eq!(shown, 2);
    assert!((5..12).contains(&rows), "{rows}");
    let d = *e.draw_data();
    assert!(d.instance_count > 20 && d.instance_size == 100 && d.command_count > 0 && d.bloom == 1.0);
    assert!(megui::shader_source(megui::sys::MG_SHADER_HLSL).contains("shade"));
}

#[test]
fn separate_windows() {
    let (_turn, mut e) = start();
    let mut open = true;
    let mut run = |e: &mut Embedded, monitors: &[[f32; 4]]| for _ in 0..5 {
        e.outside_frame(100.0, 50.0, monitors);
        frame(e, &mut |ui| ui.dock("d", 200.0, || { ui.dock_panel_closable("Side", "", &mut open, Dock::Outside, 0.0, || ui.text("x")); ui.dock_panel("More", "", Dock::Below, 0.4, || ui.text("y")); }));
    };
    let desk = [[0.0, 0.0, 1920.0, 1080.0]];
    run(&mut e, &desk);
    let out = e.outside();
    assert_eq!(out.len(), 1);
    assert_eq!((out[0].title.as_str(), out[0].kind, out[0].x), ("Side, More", OutsideKind::Window, 100.0 + 800.0 + 16.0));
    assert_eq!(out[0].pixels, (out[0].width as i32, out[0].height as i32));
    e.outside_mouse(out[0].id);
    e.outside_render(0); // nothing to draw with here, and that is fine
    run(&mut e, &[]);
    assert!(e.outside().is_empty());
    e.outside_close(1);
}

#[test]
fn names() {
    let (_turn, mut e) = start();
    frame(&mut e, &mut |ui| {
        assert_eq!(ui.themes().len(), 316);
        assert!(ui.icons().len() >= 200 && ui.icons().iter().any(|i| i == "home"));
        assert!(ui.theme("violet") && !ui.theme("nope"));
        assert_eq!(ui.key_name(70), "F");
    });
}

#[test]
fn tools() {
    let (_turn, mut e) = start();
    let (mut at, mut other, mut on, mut time) = ((0.0, 0.0), (300.0, 40.0), false, 1.0);
    let (mut start_, mut end, mut key) = (1.0, 3.0, 2.0);
    let (mut v, mut knob, mut date, mut city) = ([1.0, 2.0, 3.0], 0.5, megui::Date { year: 2026, month: 12, day: 31 }, String::from("Rome"));
    let (mut points, mut view, mut selected) = (vec![[0.0, 0.0], [1.0, 1.0]], megui::View::default(), [false; 3]);
    let toggle = std::cell::Cell::new((0.0, 0.0));
    let mut build = |ui: &Ui| {
        ui.undo_keys();
        ui.toggle("On", &mut on);
        let r = ui.item("under", 0.0, 1.0);
        toggle.set((r.x + r.width - 15.0, r.y - 24.0));
        ui.chart("c", 120.0, || { ui.axis_x("Day", None, ""); ui.axis_y("", Some((0.0, 5.0)), "%.1f"); ui.series(Series::Area, "A", &[1.0, 4.0, 2.0]); ui.series_color(0xFF0000FF); ui.series_xy(Series::Scatter, "B", &[0.0, 2.0], &[3.0, 1.0]); });
        ui.donut("d", &[("X", 1.0), ("Y", 2.0)], 100.0); ui.rings("r", &[("A", 1.2), ("B", 0.5)], 100.0);
        let (mut bar, mut mask, mut tile, mut stars, mut icon) = (1usize, 5u32, true, 3, String::from("home"));
        assert!(!ui.chips("Chips", &mut mask, &["A", "B", "C"]) && !ui.tile("Wi-Fi", "Home", "wifi", &mut tile) && !ui.rating("Stars", &mut stars, 5) && !ui.icon_picker("Icon", &mut icon) && !ui.tab_bar("bar", &mut bar, &[("Home", "home"), ("You", "user")]));
        assert_eq!((bar, mask, tile, stars, icon.as_str()), (1, 5, true, 3, "home"));
        ui.heatmap("h", &[0.0, 1.0, 2.0, 3.0], 2, None, 40.0);
        ui.table("t", &["A", "B"], 0.0, |_| for i in 0..3 { ui.table_row_height(34.0); let hit = ui.table_row(selected[i]); ui.multi_select("t", hit, i, &mut selected); ui.cell("x"); ui.cell_control(|| { ui.knob("##k", &mut knob, 0.0..=1.0, "%.2f"); }); });
        assert_eq!(ui.nodes("n", 200.0, || {
            assert!(!ui.node(1, "One", "cube", &mut at.0, &mut at.1, 150.0, || ui.node_output(10, "Out", 0)));
            assert!(!ui.node(2, "Two", "", &mut other.0, &mut other.1, 150.0, || ui.node_input(20, "In", 0xFFFFFFFF)));
            assert!(!ui.node_link(1, 10, 20));
        }), None);
        ui.canvas("v", 100.0, &mut view, || { ui.canvas_item(10.0, 10.0, 80.0); ui.text("x"); ui.canvas_point(1.0, 1.0); ui.canvas_mouse(); });
        ui.curve("Curve", &mut points, 80.0);
        ui.timeline("tl", &mut time, 10.0, 100.0, || { ui.track("T", ""); ui.clip("C", &mut start_, &mut end, 0); ui.track_key("k", &mut key); });
        ui.vector("V", &mut v, 0.1, "%.1f"); ui.slider_vertical("S", &mut knob, 0.0..=1.0, 100.0, "%.1f"); ui.date("D", &mut date); ui.input_suggest("City", &mut city, "", &["Rome", "Oslo"]);
        assert_eq!(ui.markdown("# Hi\n[a](b)"), None);
        ui.theme_editor(); ui.look(&[]); ui.look_button(&[megui::Look::Theme, megui::Look::Colors]);
        assert!(ui.look_apply("megui-look 1\ntheme nord") && ui.look_text().contains("theme nord")); ui.look_reset(); assert_eq!(ui.look_text(), "");
    };
    for _ in 0..5 { frame(&mut e, &mut build); }
    let (x, y) = toggle.get();
    e.mouse(x, y); frame(&mut e, &mut build);
    e.mouse_button(0, true); frame(&mut e, &mut build);
    e.mouse_button(0, false); frame(&mut e, &mut build);
    frame(&mut e, &mut |ui| { assert!(ui.can_undo() && !ui.can_redo()); assert!(ui.undo()); });
    e.gamepad(megui::sys::MG_PAD_DOWN, 0.0, 0.0);
    frame(&mut e, &mut build);
    assert!(!on);
    assert_eq!((at, points.len(), date.day, time, start_, end), ((0.0, 0.0), 2, 31, 1.0, 1.0, 3.0));
    let (mut ran, mut inspect) = (0, true);
    let mut commands = |ui: &Ui, ran: &mut i32| { ui.palette("", || { if ui.command("Alpha", "", "") { *ran += 1; }
        if ui.command("Beta", "", "") { *ran += 10; } }); ui.inspector(&mut inspect); };
    frame(&mut e, &mut |ui| ui.open_palette());
    for _ in 0..3 { frame(&mut e, &mut |ui| commands(ui, &mut ran)); }
    for ch in "bet".chars() { e.char(ch); }
    frame(&mut e, &mut |ui| commands(ui, &mut ran));
    e.key(257, true, 0);
    for _ in 0..3 { frame(&mut e, &mut |ui| commands(ui, &mut ran)); }
    assert_eq!(ran, 10);
}

#[test]
fn styles_and_glass() {
    let (_turn, mut e) = start();
    let file = std::env::temp_dir().join("megui-rust-theme.txt");
    frame(&mut e, &mut |ui| {
        ui.customize(&[Style::Color(ThemeColor::Accent, 0x112233FF), Style::Metric(Metric::GlassLight, 45.0)]);
        assert_eq!((ui.color_of(ThemeColor::Accent), ui.metric(Metric::GlassLight)), (0x112233FF, 45.0));
        let before = ui.metric(Metric::ButtonRadius);
        ui.styled(&[Style::Color(ThemeColor::Accent, 0xFF8800FF), Style::Metric(Metric::ButtonRadius, 3.0)], || {
            assert_eq!((ui.color_of(ThemeColor::Accent), ui.metric(Metric::ButtonRadius)), (0xFF8800FF, 3.0));
            ui.button("Styled");
        });
        assert_eq!((ui.color_of(ThemeColor::Accent), ui.metric(Metric::ButtonRadius)), (0x112233FF, before));
        assert!(ui.add_theme("mine") && ui.save_theme(&file) && ui.theme("liquid") && ui.metric(Metric::Liquid) == 1.0);
        assert!(ui.load_theme(&file) && ui.color_of(ThemeColor::Accent) == 0x112233FF);
        ui.corners(12.0, 0.0, 12.0, 0.0);
        ui.glass("bar", 48.0, || { ui.button_styled("Glass", ButtonStyle::Glass, "star"); });
        ui.draw_glass(10.0, 10.0, 80.0, 40.0, 20.0, 0xFFFFFF20);
        ui.draw_glass_pair([10.0, 10.0, 40.0, 40.0], [55.0, 10.0, 40.0, 40.0], 20.0, 16.0, 0);
        ui.draw_rim(10.0, 10.0, 80.0, 40.0, 20.0, 1.0);
    });
    let _ = std::fs::remove_file(file);
}

#[test]
fn sounds() {
    let (_turn, mut e) = start();
    let mut mix = vec![0.0f32; 2 * 4800];
    let mut on = false;
    let mut at = (0.0, 0.0);
    let mut heard = Vec::new();
    frame(&mut e, &mut |ui| {
        ui.external_sound(true);
        ui.ui_sounds(1.0);
        assert!(ui.play("no such sound").is_none());
        assert!(ui.create_sound("mine", &[0.5; 4800], 1, 48000) && ui.create_tone("beep", Wave::Triangle, 440.0, 880.0, 0.1, 0.5));
        assert!(!ui.load_sound_bytes("bad", b"not a sound") && !ui.create_sound("bad", &[0.0; 4], 0, 48000));
        let voice = ui.play_with("mine", Play { pan: -1.0, repeat: true, ..Play::default() }).unwrap();
        assert!(ui.is_playing(voice));
        megui::sound_mix(&mut mix, 48000);
        assert!(mix[2000] > 0.1 && mix[2001].abs() < 0.01);
        assert!(ui.sound_level().0 > ui.sound_level().1);
        assert_eq!(ui.sound_spectrum(16).len(), 16);
        ui.set_sound(voice, 0.5, 1.0, 0.0);
        ui.stop_all_sounds(0.0);
        megui::sound_mix(&mut mix, 48000);
        assert!(!ui.is_playing(voice));
        ui.visualizer("v", 24, 60.0);
    });
    let mut build = |ui: &Ui| {
        heard.extend(ui.ui_event());
        let i = ui.item("a", 0.0, 10.0);
        at = (i.x + 20.0, i.y + i.height + 20.0);
        ui.toggle("Toggle", &mut on);
    };
    for _ in 0..30 { frame(&mut e, &mut build); }
    let _ = &mut build;
    let to = at;
    let mut build = |ui: &Ui| { heard.extend(ui.ui_event()); ui.item("a", 0.0, 10.0); ui.toggle("Toggle", &mut on); };
    click(&mut e, to.0, to.1, &mut build);
    frame(&mut e, &mut build);
    assert!(heard.contains(&SoundEvent::On), "{heard:?}");
}

#[test]
fn forms() {
    let (_turn, mut e) = start();
    assert!(megui::Form::load("missing.megui").is_err() && megui::Form::parse("bad", "nothing").unwrap_err().to_string().contains("Line 1"));
    let form = megui::Form::parse("t", "megui form 1\nform title=T size=300,200\ntoggle on at=0,0 size=300,0 text=On\ninput name at=0,40 size=300,0 value=Ada\ncombo pick at=0,110 size=300,0 items=\"x\\ny\" value=1\nrange span at=0,150 size=300,0 value=20,80\n").unwrap();
    let mut events = vec![];
    assert!(form.controls()[0] == "on" && form.gives("on") == "switch" && form.gives("nobody").is_empty());
    let mut build = |ui: &Ui| { form.show(ui); events.extend(form.events()); };
    for _ in 0..30 { frame(&mut e, &mut build); }
    let r = form.rect("on").unwrap();
    click(&mut e, r[0] + r[2] - 12.0, r[1] + r[3] / 2.0, &mut build);
    assert!(events == ["on"] && form.on("on") && form.event("on"));
    assert!(form.text("name") == "Ada" && form.text("pick") == "y" && form.number("pick") == 1.0 && form.number_at("span", 1) == 80.0);
    assert!(form.set("pick", "x") && form.set("on", false) && form.set("name", "Eve") && !form.set("no", 1) && !form.on("on") && form.number("pick") == 0.0 && form.text("name") == "Eve");
    assert!(form.enable("on", false) && form.property("on", "enabled") == "false" && form.set_property("on", "text", "Off") && !form.set_property("on", "nothing", "1") && form.source().contains("text=Off"));
    assert!(form.title() == "T" && form.size().0 >= 300.0 && form.show_control("on", true));
    e.frame(1200.0, 800.0, 1.0, 1.0 / 60.0, |ui| { form.designer(ui); });
}

#[test]
fn parts_of_pages() {
    let (_turn, mut e) = start();
    let (mut open, mut fold, mut step, mut page, mut opacity, mut back) = (true, false, 1usize, 3, 0.5f32, String::from("galaxy"));
    let line = std::cell::Cell::new((0.0, 0.0));
    let mut inside = 0;
    let mut build = |ui: &Ui| {
        if open { ui.alert_closable("Careful", "Text", Level::Warning, &mut open); }
        let b = ui.item("b", 0.0, 1.0);
        ui.fold("More", "layers", &mut fold, || { inside += 1; ui.text("inside"); });
        line.set((b.x + 60.0, b.y + 26.0));
        ui.alert("Saved", "", Level::Success);
        assert!(!ui.avatar("Ada Lovelace", 0.0, Presence::Online) && ui.avatars("team", &["Ada", "Grace", "Alan"], 30.0, 2).is_none());
        ui.person("Ada", "Host", Presence::Away);
        assert!(!ui.steps("s", &mut step, &["One", "Two", "Three"]) && ui.breadcrumbs("b", &["Home", "Here"]).is_none() && !ui.pages("p", &mut page, 20));
        ui.key_caps("Ctrl+K", "Find");
        ui.skeleton(Skeleton::Person, 0.0, 0.0);
        ui.empty("inbox", "Nothing", "Later", 0.0);
        assert!(!ui.opacity("Opacity", &mut opacity) && !ui.background_picker("Background", &mut back));
    };
    for _ in 0..30 { frame(&mut e, &mut build); }
    let to = line.get();
    click(&mut e, to.0, to.1, &mut build);
    for _ in 0..30 { frame(&mut e, &mut build); }
    assert!(fold && inside > 0 && open && step == 1 && page == 3 && opacity == 0.5 && back == "galaxy");
    frame(&mut e, &mut |ui| {
        let all = ui.backgrounds();
        assert!(all.len() == 182 && all.iter().any(|b| b == "plasma") && ui.background_group("ocean") == "Nature" && ui.background_group("nope").is_empty());
        ui.window_opacity(0.5);
        ui.background("matrix");
    });
}

#[test]
fn shared_forms() {
    let (_turn, mut e) = start();
    let (a, b) = (megui::Form::parse("a", "megui form 1\nform title=T size=300,200\nbutton a at=0,0 size=100,30 text=A\n").unwrap(), megui::Form::parse("b", "megui form 1\nform title=Mine\n").unwrap());
    assert!(a.set_opacity(0.6) && a.property("", "opacity") == "60" && a.set_property("a", "opacity", "40") && a.property("a", "opacity") == "40");
    assert!(b.join("nonsense", "Grace").is_err() && a.sharing() == Sharing::Off && a.members().is_empty());
    let invitation = a.host("Ada", 0, true).unwrap();
    b.join(&invitation, "Grace").unwrap();
    let mut until = |ok: &dyn Fn() -> bool| (0..4000).any(|_| { frame(&mut e, &mut |_| {}); std::thread::sleep(std::time::Duration::from_millis(1)); ok() });
    assert!(until(&|| b.sharing() == Sharing::Joined && a.members().len() == 2 && b.title() == "T"), "{}", b.sharing_message());
    assert!(a.sharing() == Sharing::Hosting && b.members()[0].0 == "Ada" && a.members()[1].0 == "Grace");
    assert!(b.set_property("a", "text", "Changed") && until(&|| a.property("a", "text") == "Changed"));
    a.leave();
    assert!(until(&|| b.sharing() == Sharing::Off) && b.title() == "T");
}

#[test]
fn new_controls() {
    let (_turn, mut e) = start();
    let (mut seg, mut pin, mut pass, mut hour, mut minute) = (1, String::from("12"), String::from("abc"), 9, 30);
    let (mut day, mut stick, mut open, mut slot, mut bands) = (megui::Date { year: 2026, month: 12, day: 24 }, [0.0; 2], None, Some(1), [3.0, 0.0]);
    let mut changes = 0;
    let mut build = |ui: &Ui| {
        for changed in [
            ui.segmented("Size", &mut seg, &["S", "M", "L"]), ui.pin("Code", &mut pin, 4), ui.password("Password", &mut pass, ""), ui.clock("Time", &mut hour, &mut minute),
            ui.calendar("Day", &mut day), ui.joystick("Move", &mut stick, 0.0), ui.hold("Delete", "trash", 1.0), ui.hold_accent("Send", "", 1.0),
            ui.price("Plus", megui::Plan { price: "$4", per: "a month", badge: "Popular", items: &["All themes", "-Support"], button: "Choose" }),
            ui.faq("Help", &[("How?", "Like this"), ("Why?", "Because")], &mut open), ui.slots("Bag", &[("sword", 1), ("", 0), ("heart", 5)], 0, &mut slot),
            ui.equalizer("Sound", &["60", "1k"], &mut bands, -12.0..=12.0, 0.0),
        ] { changes += changed as i32; }
        ui.bubble("Hello", "Nova", "10:02", true);
        ui.countdown("Starts", 3700.0);
        ui.ticker("news", "Hello", 50.0);
        ui.activity("log", &["Built | all | now"], Some(0));
        ui.qr("Link", "https://example.com", 0.0);
        ui.health("Life", "heart", 20.0, 100.0, megui::Health::Parts);
        ui.radar("Skills", &[("Speed", 3.0), ("Power", 5.0), ("Luck", 2.0)], 0.0, 0.0);
        ui.levels("Level", Some(&[0.2, 0.9]), 0.0, megui::Levels::Dots);
        ui.levels("Now", None, 0.0, megui::Levels::Bars);
    };
    for _ in 0..30 { frame(&mut e, &mut build); }
    assert!(changes == 0 && seg == 1 && pin == "12" && pass == "abc" && (hour, minute) == (9, 30) && day.day == 24 && open.is_none() && slot == Some(1) && bands == [3.0, 0.0]);
    assert!(megui::password_strength("") == 0 && megui::password_strength("abc") < megui::password_strength("Correct-horse-7-battery"));
}

#[test]
fn presets_sounds_and_pages() {
    let (_turn, mut e) = start();
    frame(&mut e, &mut |ui| {
        assert!(ui.sound_packs().iter().any(|s| s == "arcade") && ui.sound_pack("arcade") && ui.sound_pack("usual") && !ui.sound_pack("nope"));
        assert!(ui.soundtracks().len() == 43 && ui.sounds().iter().any(|s| s.0 == "success") && ui.soundtrack(&ui.soundtracks()[0].name, 0.2) && ui.soundtrack("", 0.0));
        assert!(!ui.open_link("file:///nope") && ui.parse_theme("mine", &ui.theme_text()) && ui.themes().iter().any(|t| t == "mine"));
    });
    let all = megui::presets();
    assert_eq!((all.len(), all.iter().filter(|p| p.whole).count()), (200, 119));
    let form = megui::Form::parse("preset", &all.iter().find(|p| p.whole).unwrap().source()).unwrap();
    let before = form.controls().len();
    let added = form.insert(&all.iter().find(|p| !p.whole).unwrap().source(), "", 10.0, 10.0);
    assert!(added > 0 && form.controls().len() == before + added as usize && form.animations().is_empty() && !form.is_playing("") && !form.play("nope"));
    let shop = megui::Form::parse("shop", "megui project 1\nproject title=Shop start=home\n==== home\nmegui form 1\nform title=Home size=300,200\nlist l at=0,0 size=100,90 items=a\n==== cart\nmegui form 1\nform title=Cart size=300,200\n").unwrap();
    assert!(shop.pages() == ["home", "cart"] && shop.items("home/l", &["one", &megui::Form::line("a|b\nc##d")]) && shop.property("home/l", "items") == "one\na/b c# #d");
    assert!(shop.go("cart") && shop.page() == "cart" && shop.back() && shop.page() == "home" && !shop.go("nope"));
}

#[test]
fn controls_of_1_14() {
    use megui::{Mask, Microphone, Model, ModelStyle, Side, VoiceLook};
    let (_turn, mut e) = start();
    let (mut number, mut like, mut color, mut north, mut at, mut on, mut card, mut row, mut turn, mut mic, mut changes) = (2.0, false, 1, 90.0, 5.0, true, 0, 1, 20.0, false, 0);
    let mut build = |ui: &Ui| {
        for changed in [
            ui.stepper("Guests", &mut number, 0.0..=8.0, 1.0),
            ui.like("Like", "", &mut like, Some(12)),
            ui.swatches("Color", &[0xff0000ff, 0x00ff00ff], &mut color),
            ui.compass("Wind", &mut north, 0.0),
            ui.player("song", "Song", "Somebody", &mut at, 60.0, &mut on).is_some(),
            ui.code_box("Code", "let a = 1;"),
            ui.carousel("Cards", &["star | One | Text", "heart | Two | Text"], &mut card, 120.0),
            ui.wheel("Hour", &["1", "2", "3"], &mut row, 0.0),
            ui.model("Gem", Model::Gem, ModelStyle::Both, &mut turn, 120.0),
            ui.microphone_button("Microphone", &mut mic, false),
        ] { changes += changed as i32; }
        ui.battery("Battery", 80.0, true);
        ui.quote("Words", "Somebody");
        ui.trend("Sales", "120", "-3%", &[1.0, 2.0, 1.5]);
        ui.voice("Ada", "", Some(0.8), VoiceLook::Orb, 60.0);
        ui.mask(Mask::Star, 0.0, &[Side::Left, Side::Bottom], 20.0, || ui.text("Inside"));
    };
    for _ in 0..20 { frame(&mut e, &mut build); }
    assert!(changes == 0 && number == 2.0 && !like && color == 1 && north == 90.0 && on && card == 0 && row == 1 && !mic);
    frame(&mut e, &mut |ui| {
        assert!(ui.themes().len() >= 316 && ui.backgrounds().len() == 182 && !ui.theme_group("nord").is_empty() && ui.theme_group("nope").is_empty());
        assert!(ui.bloom_presets().len() == 14 && ui.glass_presets().len() == 16 && !ui.bloom_preset("nope") && !ui.glass_preset("nope"));
        assert!(ui.bloom_presets().iter().all(|p| ui.bloom_preset(p)) && ui.glass_presets().iter().all(|p| ui.glass_preset(p)));
        assert!(ui.microphone_state() == Microphone::Off && !ui.speaking());
        ui.background_music(Some(0.5));
        ui.background_music(None);
    });
}
