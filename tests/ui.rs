//! Headless tests for the Rust layer. The core has its own suite on the cpp branch.
use megui::{Direction, Embedded, Level, TextOptions, Ui, WindowOptions};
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
fn names() {
    let (_turn, mut e) = start();
    frame(&mut e, &mut |ui| {
        assert_eq!(ui.themes().len(), 10);
        assert!(ui.icons().iter().any(|i| i == "home"));
        assert!(ui.theme("violet") && !ui.theme("nope"));
        assert_eq!(ui.key_name(70), "F");
    });
}
