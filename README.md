# MeGUI for JavaScript and TypeScript

A modern immediate-mode GUI for Node.js, in a native window. No browser and no Electron. You write plain code each frame, and it looks finished without styling work.

![Requests page](docs/previews/requests.png)

```js
import * as ui from "megui";

let enabled = true, volume = 0.6;

await ui.open("Hello MeGUI", 460, 380, () => {
  ui.window("Hello", () => ui.content(() => {
    enabled = ui.cardToggle("Sound", "volume", enabled, () => {
      volume = ui.slider("Volume", volume, 0, 1);
    });
  }));
});
```

Functions close each part for you, also when your code throws. Controls return the new value, so you assign it to your variable.

## Install

```sh
npm install github:taithedev/MeGUI#javascript
```

You need Node.js 18 and OpenGL 3.3. There are no npm dependencies, and TypeScript types are included. **Windows x64** needs nothing else. On **Linux and macOS**, the installation compiles the native library, so install CMake and a C++ compiler first. On Linux, also install `xorg-dev libwayland-dev libxkbcommon-dev`. If npm says it blocked the install script, run `npm install-scripts approve megui` and install again.

Try the examples from a clone:

```sh
git clone -b javascript https://github.com/taithedev/MeGUI
cd MeGUI
npm install
npm run hello
npm run showcase
```

## What it looks like

| | |
|---|---|
| ![Monitor with docking](docs/previews/monitor.png) | ![Code editor](docs/previews/editor.png) |

## Draw the window in a designer

MeGUI has a visual designer, like the one of WinForms. Drag controls onto a form, set their text, icon, values and anchors, and save. It is `megui_designer.exe` for Windows in the [releases](https://github.com/taithedev/MeGUI/releases).

![The designer](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/designer.png)

**Or write it.** In the Write tab you type or paste code and the form appears beside it, laid out for you. It reads MeGUI code in all its languages, Dear ImGui calls, and short lines such as `button("Save", "check", accent)`. Calls it does not know are skipped and named.

![The Write tab](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/designer-write.png)

**Inside Visual Studio 2022 and 2026.** Close Visual Studio, download `MeGUI.Designer.vsix` from the [releases](https://github.com/taithedev/MeGUI/releases) and double-click it. After that, `.megui` files open in the designer as a tab, and Visual Studio's own Save, Save All and close question work with them. To start a form, add a new text file and name it with the ending `.megui`. The app and the extension are the same designer.

The Code tab writes the JavaScript program around your form:

```js
import * as ui from "megui";

const form = ui.Form.load("sign_in.megui");
form.run(() => {
  if (form.event("user")) {
    // Text box "Name" was changed
    const text = form.text("user");
  }
  if (form.event("remember")) {
    // Switch "Remember me" was changed
    const on = form.on("remember");
  }
  if (form.event("ok")) {
    // Button "Sign in" was clicked
  }
});
```

- The form is a small text file, `sign_in.megui`. While your program runs, it shows changes as soon as you save them in the designer. The Code tab can also put the form inside the program, so there is no file to ship.
- Anchors keep edges in place when the window is resized. Cards and tabs hold other controls.
- Change a form while it runs with `form.set(name, value)`, `form.enable(name, on)`, `form.setProperty(name, "text", "…")`.
- `form.show()` draws the form inside a window you wrote yourself, next to other controls.
- The same file opens in every language of MeGUI, in Unity and in Roblox.

## Common tasks

**Navigation.** The value can be anything you can compare with `===`:

```js
ui.sidebar(() => {
  ui.brand("NOVA", "v1.0", "planet");
  page = ui.nav("Home", "home", page, "home");
  page = ui.nav("Settings", "settings", page, "settings");
});
```

**React to a change.** `changed()` is about the control before it:

```js
quality = ui.combo("Quality", quality, ["Low", "Medium", "High"]);
if (ui.changed()) apply(quality);
```

**Load data.** `fetch`, timers and promises keep working while the window is open. Don't await inside the frame function:

```js
if (ui.button("Refresh")) fetch(url).then((r) => r.json()).then((data) => (rows = data));
```

**Popups, dialogs and extra options.** The function only runs while they are open:

```js
on = ui.toggle("Custom view", on);
ui.settings(() => { offset = ui.slider("Offset", offset, 0, 4); });

if (ui.button("Delete")) ui.openModal("delete");
ui.modal("delete", "Delete this file?", () => { if (ui.button("Cancel")) ui.closePopup(); });
```

**Docking.** People drag the tabs to move, split or float the panels, also out of the app window:

```js
ui.dock("workspace", () => {
  ui.dockPanel("Viewport", "camera", viewport);
  log = ui.dockPanel("Console", "terminal", { side: "bottom", size: 0.25, open: log }, showLog);
});
```

**A million rows.** Only the visible ones are drawn:

```js
ui.list("records", 300, records.length, 30, (i) => ui.selectable(records[i].name, i === picked));
```

**Bloom, effects and animation**

```js
ui.bloom(0.7);                                // accent colors glow, text stays sharp
ui.pageMotion("up");                          // cards enter one by one
if (ui.button("Buy")) ui.burst("confetti");   // confetti sparks ring
ui.effect("shine");                           // on the previous item: glow edge shine pulse ripple
ui.textEffect("New season", "shimmer", 22);   // shimmer wave rainbow type gradient

const width = ui.animate("width", isOpen ? 240 : 60, 0.3, "inOut");
const scale = ui.spring("scale", hovered ? 1.1 : 1);
```

**Look**

```js
ui.theme("violet");       // ocean violet rose frost crimson eclipse lunar emerald graphite light liquid "liquid light"
ui.accent(0x22C55EFF);    // 0xRRGGBBAA
ui.background("aurora");  // every frame: aurora silk eclipse waves grid nebula stars particles fireflies snow rain confetti lights
```

**Glass, sound and styles of your own**

![Liquid glass](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/liquid.png)

```js
ui.theme("liquid");                        // windows, menus, switches and tabs are glass
ui.button("Glass", "glass", "sparkles");   // or a single button, with any theme
ui.glass("player", 56, () => {             // a bar of glass
  if (ui.iconButton("play", "play")) ui.play("click");
});

ui.customize({ windowRadius: 28 });        // the whole app
ui.styled({ accent: 0xFF7A3DFF, buttonRadius: 4 }, () => ui.button("Only this one"));
ui.corners(22, 4, 22, 4);                  // of the next window, card or button
ui.button("Leaf");
ui.saveTheme("mine.txt");                  // and loadTheme reads it back

ui.uiSounds(0.5);                          // the controls make sounds
ui.play("success");                        // 20 are built in
ui.createTone("beep", "triangle", 440, 880, 0.1);
const hum = ui.play("beep", { volume: 0.8, pan: -1, repeat: true });
ui.stopSound(hum, 0.3);
ui.visualizer("spectrum");
```

The glass bends whatever is behind it, so give the app a background. `themeEditor` shows every color and size as controls. The sound output has been tested on Windows. On macOS and Linux it is new.

**Phone-style controls, and 913 icons**

```js
ui.row(2, () => {
  wifi = ui.tile("Wi-Fi", wifi, "wifi", "Home");           // large switches
  focus = ui.tile("Focus", focus, "moon");
});
genres = ui.chips("Genres", genres, ["Calm", "Party", "Sleep"]);
stars = ui.rating("Your rating", stars);
ui.rings("activity", { Move: 0.8, Stand: 0.5 });           // 1 is a full round
cover = ui.iconPicker("Cover", cover);                     // all icons, with a search
ui.button("Saved", "default", "folder+check");             // any icon with a sign on it
page = ui.tabBar("bar", page, ["Home", "Music"], ["home", "music"]); // after the content
```

The signs are `plus`, `minus`, `x`, `check`, `alert`, `up`, `down`, `clock` and `off`, which crosses the icon out.

**Charts, nodes, commands and undo**

![Node editor](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/nodes.png)

```js
ui.undoKeys();                                           // Ctrl+Z and Ctrl+Y for every control
ui.palette("Type a command", () => {                     // opens with Ctrl+K
  if (ui.command("Save", "save", "Ctrl+S")) save();
});

ui.chart("sales", () => {                                // drag to pan, wheel to zoom
  ui.axisX("Day");
  ui.series("area", "Visits", visits);                   // line, area, bars, scatter
});
ui.donut("traffic", { Search: 46, Direct: 28 });

const link = ui.nodes("graph", 0, () => {
  for (const n of nodes) {
    Object.assign(n, ui.node(n.id, n.name, "layers", n.x, n.y, 190, () => {   // x, y, deleted
      ui.nodeInput(n.id * 10, "In");
      n.amount = ui.slider("Amount", n.amount, 0, 1);    // any control
      ui.nodeOutput(n.id * 10 + 1, "Out");
    }));
  }
  links.forEach((l, i) => ui.nodeLink(i, l.from, l.to));
});
if (link) links.push(link);
```

Also new: `canvas`, `curve`, `timeline`, `heatmap`, `cellControl`, `multiSelect`, `date`, `knob`, `vector`, `inputSuggest`, `submenu`, `markdown`, `inspector` and `themeEditor`.

**Save and restore every control**

```js
ui.saveState("settings.state");
ui.loadState("settings.state");
```

A control takes its saved value the next time it is shown. Passwords are never saved.

## Good to know

- Keyboard and gamepad: Tab, the arrow keys or the D-pad move, Space, Enter or A activate, Esc or B goes back. `gamepad: false` in `open` turns the gamepad off.
- This is for desktop programs in Node.js. It does not run inside a web page.
- For the lowest latency or a small program without Node.js, use [Rust](https://github.com/taithedev/MeGUI/tree/rust) or [C++](https://github.com/taithedev/MeGUI/tree/cpp), the recommended languages.
- Long work inside the frame function freezes the window. Use a worker for it.
- `ui.headless()` runs the UI without a window, for tests. See `tests/ui.test.js`.
- Drag a panel or floating window over the edge of the app and it becomes a desktop window of its own. It can hold tabs and splits, just like the app. Drop it inside the app to bring it back. A panel with `side: "outside"` starts as one, `side: "below"` after it puts the next panel under it in the same window, and `singleWindow: true` in `open` turns this off. On Wayland everything stays inside.

## License

MIT. The Inter font is under the SIL Open Font License, and stb_truetype is public domain.
