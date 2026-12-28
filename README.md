# MeGUI for Rust

A modern immediate-mode GUI. You write plain code each frame, and it looks finished without styling work.

Rust and C++ are the recommended languages for MeGUI: they get every feature, with no overhead.

![World settings page](docs/previews/world.png)

```rust
fn main() -> Result<(), megui::Error> {
    let (mut enabled, mut volume) = (true, 0.6);

    megui::run("Hello MeGUI", 460, 380, |ui| {
        ui.window("Hello", || ui.content(|| {
            ui.card_toggle("Sound", "volume", &mut enabled, || {
                ui.slider("Volume", &mut volume, 0.0..=1.0);
            });
        }));
    })
}
```

## Add it to your project

```toml
[dependencies]
megui = { git = "https://github.com/taithedev/MeGUI", branch = "rust" }
```

You need Rust 1.77, CMake 3.16, a C++17 compiler and OpenGL 3.3. The crate has no Rust dependencies. The first build compiles the native core and downloads GLFW 3.4. On Linux, install `xorg-dev libwayland-dev libxkbcommon-dev` first.

- CMake is not on your `PATH`: set `CMAKE` to the program.
- No internet while building: set `MEGUI_GLFW_DIR` to a folder with the GLFW 3.4 sources.

Try the examples:

```sh
cargo run --release --example hello
cargo run --release --example showcase
cargo run --release --example workspace
```

## What it looks like

| | |
|---|---|
| ![Docking workspace](docs/previews/workspace.png) `--example workspace` | ![World page](docs/previews/world.png) `--example showcase` |
| ![Build page](docs/previews/build.png) | ![Code editor](docs/previews/editor.png) |

## Draw the window in the MeGUI Creator

In the MeGUI Creator you drag controls onto a form, set their text, icon, values and anchors, and save. It is `megui_creator` in the [desktop version](https://github.com/taithedev/MeGUI/tree/feature/megui-pro). The [releases](https://github.com/taithedev/MeGUI/releases) have the designer, which is the same without pages, drawing and the timeline.

![The Creator](https://raw.githubusercontent.com/taithedev/MeGUI/feature/megui-pro/docs/previews/creator.png)

**Start from something finished.** 119 whole forms and 81 blocks are built in, and in the Marketplace you find forms of other people. One file can hold many **pages**, and shapes, drawings and controls can be **animated** on a timeline.

**Or write it.** In the Write tab you type or paste code and the form appears beside it, laid out for you. It reads MeGUI code in all its languages, Dear ImGui calls, and short lines such as `button("Save", "check", accent)`. Calls it does not know are skipped and named.

![The Write tab](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/designer-write.png)

**Make it look the way you want.** Each control, and the form itself, has an opacity, its own colors, corners, border, shadow and text size. Controls can glow, shine and enter with a motion. The background comes from a gallery of 150.

**Work on it together.** Press Share, and up to 2 others can join, or 4 with MeGUI Pro, with the invitation you send them. You see each other's mouse and selection and what everybody is doing. The Creator can also do it from anywhere, over your router or a relay. Everything is encrypted with the code in the invitation, so send it only to people you trust. Your own program can share a form too:

```rust
let form = Form::load("window.megui")?;
let invitation = form.host("Ada", 0, false)?;        // send this text to up to 2 others
// on the other computers: form.join(&invitation, "Grace")?;
for (name, doing) in form.members() { ui.person(&name, &doing, Presence::Online); }
```

![Four people in one form](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/designer-together.png)

**Inside Visual Studio 2022 and 2026.** Close Visual Studio, download `MeGUI.Designer.vsix` from the [releases](https://github.com/taithedev/MeGUI/releases) and double-click it. After that, `.megui` files open in the designer as a tab, and Visual Studio's own Save, Save All and close question work with them. To start a form, add a new text file and name it with the ending `.megui`. The app and the extension are the same designer.

The Code tab writes the Rust program around your form:

```rust
use megui::Form;

fn main() -> Result<(), megui::Error> {
    let form = Form::load("sign_in.megui")?;
    form.run(|_ui| {
        if form.event("user") {
            // Text box "Name" was changed
            let text = form.text("user");
        }
        if form.event("remember") {
            // Switch "Remember me" was changed
            let on = form.on("remember");
        }
        if form.event("ok") {
            // Button "Sign in" was clicked
        }
    })
}
```

- The form is a small text file, `sign_in.megui`. While your program runs, it shows changes as soon as you save them in the designer. The Code tab can also put the form inside the program, so there is no file to ship.
- Anchors keep edges in place when the window is resized. Cards and tabs hold other controls.
- Change a form while it runs with `form.set(name, value)`, `form.enable(name, on)`, `form.set_property(name, "text", "…")`.
- `form.show(&ui)` draws the form inside a window you wrote yourself, next to other controls.
- The same file opens in every language of MeGUI, in Unity and in Roblox.

## Common tasks

**Navigation with your own enum.** It only needs `PartialEq`:

```rust
ui.sidebar(|| {
    ui.brand("NOVA", "v1.0", "planet");
    ui.nav("Home", "home", &mut page, Page::Home);
    ui.nav("Settings", "settings", &mut page, Page::Settings);
});
```

**Popups, dialogs and extra options.** The closure only runs while they are open:

```rust
ui.toggle("Custom view", &mut on);
ui.settings(|| { ui.slider("Offset", &mut offset, 0.0..=4.0); });

if ui.button("Delete") { ui.open_modal("delete"); }
ui.modal("delete", "Delete this file?", 380.0, || {
    if ui.button("Cancel") { ui.close_popup(); }
});
```

**Look**

```rust
ui.theme("violet");        // ocean violet rose frost crimson eclipse lunar emerald graphite light liquid "liquid light"
                           // nord dracula gruvbox solarized "solarized light" catppuccin tokyo midnight sunset forest coffee
                           // sakura mint paper lavender cyber terminal contrast "contrast light" "liquid rose"
ui.accent(0x22C55EFF);     // 0xRRGGBBAA
ui.background("aurora");   // every frame. 150 to choose from: galaxy ocean matrix plasma ... see ui.backgrounds()
```

**Let people change the look themselves**

One call gives the people who use your program controls for its theme, colors, text size, corners, glass, motion and sounds. What they pick lies on top of your own theme and is saved for the next start. Text and fields follow the chosen colors, so everything stays readable.

![The look controls](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/look.png)

```rust
megui::look_file(megui::user_file("My app", "look.txt"));  // once before the start: restores and saves the choice
megui::look_themes(&["ocean", "nord", "paper"]);           // offer only these themes

ui.look(&[]);                                              // the controls, for example on a settings page
ui.look_button(&[Look::Theme, Look::Accent]);              // or a small button for the header that shows them
```

Name only some parts to offer less. The parts are theme, accent, colors, size, shape, glass, motion, sound and share. "Share" copies and pastes the look as text.

**Glass, sound and styles of your own**

![Liquid glass](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/liquid.png)

```rust
ui.theme("liquid");                                      // windows, menus, switches and tabs are glass
ui.button_styled("Glass", ButtonStyle::Glass, "sparkles"); // or a single button, with any theme
ui.glass("player", 56.0, || {                            // a bar of glass
    if ui.icon_button("play", "play", "Play") { ui.play("click"); }
});

ui.customize(&[Style::Metric(Metric::WindowRadius, 28.0)]);   // the whole app
ui.styled(&[Style::Color(ThemeColor::Accent, 0xFF7A3DFF), Style::Metric(Metric::ButtonRadius, 4.0)], || {
    ui.button("Only this one");
});
ui.corners(22.0, 4.0, 22.0, 4.0);                        // of the next window, card or button
ui.button("Leaf");
ui.save_theme("mine.txt");                               // and load_theme reads it back

ui.ui_sounds(0.5);                                       // the controls make sounds
ui.play("success");                                      // 61 are built in
ui.create_tone("beep", Wave::Triangle, 440.0, 880.0, 0.1, 0.5);
let hum = ui.play_with("beep", Play { pan: -1.0, repeat: true, ..Play::default() });
if let Some(hum) = hum { ui.stop_sound(hum, 0.3); }
ui.visualizer("spectrum", 32, 64.0);
```

The glass bends whatever is behind it, so give the app a background. `theme_editor` shows every color and size as controls. The sound output has been tested on Windows. On macOS and Linux it is new.

**Parts of pages**

```rust
ui.alert("Update ready", "Restart to use it.", Level::Info);
ui.person("Ada Lovelace", "Engineer", Presence::Online);
ui.steps("order", &mut step, &["Cart", "Address", "Done"]);
ui.pages("results", &mut page, 20);                          // 1 2 3 ... 20
ui.key_caps("Ctrl+K", "Search");
ui.fold("More options", "sliders", &mut open, || { ui.toggle("Beta", &mut beta); });
if loading { ui.skeleton(Skeleton::Person, 0.0, 0.0); }      // holds the place until it is there
if items.is_empty() { ui.empty("inbox", "Nothing here yet", "What you add shows up here.", 0.0); }
```

Also `avatar`, `avatars` and `breadcrumbs`.

**Phone-style controls, and 913 icons**

```rust
ui.row(2, || {
    ui.tile("Wi-Fi", "Home", "wifi", &mut wifi);          // large switches
    ui.tile("Focus", "", "moon", &mut focus);
});
ui.chips("Genres", &mut genres, &["Calm", "Party", "Sleep"]); // one bit for each
ui.rating("Your rating", &mut stars, 5);
ui.rings("activity", &[("Move", 0.8), ("Stand", 0.5)], 130.0); // 1 is a full round
ui.icon_picker("Cover", &mut cover);                      // all icons, with a search
ui.button_styled("Saved", ButtonStyle::Default, "folder+check"); // any icon with a sign on it
ui.tab_bar("bar", &mut page, &[("Home", "home"), ("Music", "music")]); // after the content
```

The signs are `plus`, `minus`, `x`, `check`, `alert`, `up`, `down`, `clock` and `off`, which crosses the icon out.

**Docking.** People drag the tabs to move, split or float the panels, also out of the app window:

```rust
ui.dock("workspace", 0.0, || {
    ui.dock_panel("Viewport", "camera", Dock::Center, 0.0, || viewport(ui));
    ui.dock_panel("Scene", "layers", Dock::Left, 0.2, || scene(ui));
    ui.dock_panel_closable("Console", "terminal", &mut open, Dock::Bottom, 0.25, || console(ui));
});
```

**Bloom, effects and animation**

```rust
ui.bloom(0.7, 0.6);                               // accent colors glow, text stays sharp
ui.page_motion(Motion::Up, 0.4, 0.05);            // cards enter one by one
if ui.button("Buy") { ui.burst("confetti", x, y); }
ui.effect("shine", 1.0);                          // on the previous item: glow edge shine pulse ripple breathe neon rainbow chase rings
                                                  // sparkle orbit dash corners scan embers bubbles electric spotlight burst
ui.text_effect("New season", "shimmer", 22.0);    // shimmer wave rainbow type gradient

let width = ui.animate("width", if open { 240.0 } else { 60.0 }, 0.3, Ease::InOut);
let scale = ui.spring("scale", if hovered { 1.1 } else { 1.0 }, 200.0, 18.0);
```

`ui.register_effect` turns your own shader into a background. [`examples/workspace.rs`](examples/workspace.rs) shows that together with docking, drag and drop and a list with a million rows.

**Codes, prices, chats and games**

```rust
ui.segmented("View", &mut view, &["Day", "Week", "Month"]);
ui.pin("Code", &mut code, 6);
ui.password("New password", &mut secret, "");               // with an eye, and how good it is
let plan = megui::Plan { price: "$20", per: "a month", badge: "", items: &["5 people", "More icons"], button: "Take it" };
if ui.price("Pro", plan) {
    buy();
}
ui.qr("Scan me", "https://example.com", 0.0);
ui.slots("Bag", &[("sword", 1), ("", 0), ("heart", 5)], 0, &mut item);
ui.radar("Skills", &[("Speed", 3.0), ("Power", 5.0), ("Luck", 2.0)], 0.0, 0.0);
```

![New controls](https://raw.githubusercontent.com/taithedev/MeGUI/feature/megui-pro/docs/previews/more.png)

Also `hold`, `bubble`, `clock`, `calendar`, `joystick`, `countdown`, `ticker`, `activity`, `faq`, `health`, `equalizer` and `levels`.

**Music and sounds without files**

```rust
ui.soundtrack("lofi", 0.4);      // 25 of them, see ui.soundtracks(). "" is silence
ui.sound_pack("glass");          // other sounds for all controls
ui.play("coin");                 // 61 are built in, see ui.sounds()
```

**Presets, animations and pages**

```rust
let preset = megui::presets().into_iter().find(|p| p.name == "Create an account").unwrap();
let form = megui::Form::parse("account", &preset.source())?;

form.play("bye");                       // an animation you made in the Creator
if form.event("home/start") {           // a project: the control "start" on the page "home"
    begin();
}
```

There are 54 themes, 150 backgrounds and 200 presets: 119 whole forms and 81 blocks to insert into your own.

**Charts, nodes, commands and undo**

![Node editor](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/nodes.png)

```rust
ui.undo_keys();                                          // Ctrl+Z and Ctrl+Y for every control
ui.palette("Type a command", || {                        // opens with Ctrl+K
    if ui.command("Save", "save", "Ctrl+S") { save(); }
});

ui.chart("sales", 220.0, || {                            // drag to pan, wheel to zoom
    ui.axis_x("Day", None, "");
    ui.series(Series::Area, "Visits", &visits);          // Line, Area, Bars, Scatter
});

let connected = ui.nodes("graph", 0.0, || {
    for n in &mut nodes {
        let deleted = ui.node(n.id, &n.name, "layers", &mut n.x, &mut n.y, 190.0, || {
            ui.node_input(n.id * 10, "In", 0);
            ui.slider("Amount", &mut n.amount, 0.0..=1.0);   // any control
            ui.node_output(n.id * 10 + 1, "Out", 0);
        });
    }
    for l in &links { ui.node_link(l.id, l.from, l.to); }
});
if let Some((from, to)) = connected { links.push(Link::new(from, to)); }
```

Also new: `canvas`, `curve`, `timeline`, `donut`, `heatmap`, `cell_control`, `multi_select`, `date`, `knob`, `vector`, `input_suggest`, `submenu`, `markdown`, `inspector` and `theme_editor`.

**Save and restore every control**

```rust
ui.save_state("settings.state");
ui.load_state("settings.state");
```

A control takes its saved value the next time it is shown. Passwords are never saved.

**Window options**

```rust
App::new("My app", 1100, 760).system_frame().power_save().run(|ui| { /* ... */ })
```

**Inside your own program**, use `Embedded::new(loader)` for OpenGL 3.3, `Embedded::new_d3d11(device, context)` for Direct3D 11, `Embedded::new_d3d12(device, queue)` for Direct3D 12 or `Embedded::new_vulkan(...)` for Vulkan (call `d3d12_target` or `vulkan_target` before every frame), and turn off the default features. `Embedded::headless()` runs without a GPU, for tests or for a renderer of your own: draw what `draw_data()` returns with the shaders from `megui::shader_source`.

## Good to know

- Keyboard and gamepad: Tab, the arrow keys or the D-pad move, Space, Enter or A activate, Esc or B goes back. `App::no_gamepad()` turns the gamepad off.
- `Ui` cannot leave its thread, and only one app can run at a time. The compiler and `run` enforce this.
- Slider formats use C style, such as `"%.0f%%"`.
- `megui::sys` is the whole C API, generated by `tools/bindgen.mjs` from `native/include/megui.h`.
- Drag a panel or floating window over the edge of the app and it becomes a desktop window of its own. It can hold tabs and splits, just like the app. Drop it inside the app to bring it back. A panel with `Dock::Outside` starts as one, `Dock::Below` after it puts the next panel under it in the same window, and `App::single_window()` turns this off. On Wayland everything stays inside.

## License

MIT. The Inter font is under the SIL Open Font License, and stb_truetype is public domain.
