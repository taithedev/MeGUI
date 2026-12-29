# MeGUI for JavaScript and TypeScript

A modern immediate-mode GUI for Node.js, in a native window without Electron, and for web pages. You write plain code each frame, and it looks finished without styling work.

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

## In a web page

The same code runs in a browser, on a canvas with WebGL 2. Load it first, then use it as in Node.js:

```html
<canvas id="app" tabindex="0" style="width: 100%; height: 100vh"></canvas>
<script type="module">
  import * as ui from "megui"; // with a bundler such as Vite. Without one: the path of web.js

  await ui.load({ canvas: document.getElementById("app") });
  let volume = 0.6;
  await ui.open("Hello", 460, 380, () => {
    ui.window("Hello", () => ui.content(() => { volume = ui.slider("Volume", volume, 0, 1); }));
  });
</script>
```

Without a canvas, the UI fills the page. If your bundler does not find `megui.wasm`, pass its address: `ui.load({ url: "/megui.wasm" })`. [`examples/web`](examples/web/index.html) needs no bundler: serve this folder with any web server and open it. `web/megui.wasm` is ready to use, and `npm run build-web` makes it again with Emscripten.

`lookFile` keeps its data in the browser. Other files do not outlive the page, and separate windows do not exist there.

## What it looks like

| | |
|---|---|
| ![Monitor with docking](docs/previews/monitor.png) | ![Code editor](docs/previews/editor.png) |

## Draw the window in MeGUI Hub

In MeGUI Hub you drag controls onto a form, set their text, icon, values and anchors, and save. For Windows it is `megui_hub.exe` in the [releases](https://github.com/taithedev/MeGUI/releases); elsewhere you build it from the [desktop version](https://github.com/taithedev/MeGUI/tree/cpp).

![MeGUI Hub](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/creator.png)

**Start from something finished.** 119 whole forms and 81 blocks are built in, and in the Marketplace you find forms of other people. One file can hold many **pages**, and shapes, drawings and controls can be **animated** on a timeline.

**Or write it.** In the Write tab you type or paste code and the form appears beside it, laid out for you. It reads MeGUI code in all its languages, Dear ImGui calls, and short lines such as `button("Save", "check", accent)`. Calls it does not know are skipped and named.

![The Write tab](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/designer-write.png)

**Make it look the way you want.** Each control, and the form itself, has an opacity, its own colors, corners, border, shadow and text size. Controls can glow, shine and enter with a motion. The background comes from a gallery of 182.

**Work on it together.** Press Share, and up to 2 others can join, or 4 with MeGUI Pro, with the invitation you send them. You see each other's mouse and selection and what everybody is doing. MeGUI Hub can also do it from anywhere, over your router or a relay. Everything is encrypted with the code in the invitation, so send it only to people you trust. Your own program can share a form too:

```js
const form = ui.Form.load("window.megui");
const invitation = form.host("Ada");                 // send this text to up to 2 others
// on the other computers: form.join(invitation, "Grace");
for (const { name, doing } of form.members) ui.person(name, doing, "online");
```

This needs the desktop version. A web page cannot host or join.

![Four people in one form](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/designer-together.png)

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
ui.effect("shine");                           // on the previous item: glow edge shine pulse ripple breathe neon rainbow chase rings
                                              // sparkle orbit dash corners scan embers bubbles electric spotlight burst
ui.textEffect("New season", "shimmer", 22);   // shimmer wave rainbow type gradient

const width = ui.animate("width", isOpen ? 240 : 60, 0.3, "inOut");
const scale = ui.spring("scale", hovered ? 1.1 : 1);
```

**Look**

```js
ui.theme("violet");       // ocean violet rose frost crimson eclipse lunar emerald graphite light liquid "liquid light"
                          // nord dracula gruvbox solarized "solarized light" catppuccin tokyo midnight sunset forest coffee
                          // sakura mint paper lavender cyber terminal contrast "contrast light" "liquid rose"
ui.accent(0x22C55EFF);    // 0xRRGGBBAA
ui.background("aurora");  // every frame. 150 to choose from: galaxy ocean matrix plasma ... see ui.backgrounds()
```

**Let people change the look themselves**

One call gives the people who use your program controls for its theme, colors, text size, corners, glass, motion and sounds. What they pick lies on top of your own theme and is saved for the next start. Text and fields follow the chosen colors, so everything stays readable.

![The look controls](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/look.png)

```js
ui.lookFile(ui.userFile("My app", "look.txt"));  // once before the start: restores and saves the choice
ui.lookThemes("ocean", "nord", "paper");         // offer only these themes

ui.look();                                       // the controls, for example on a settings page
ui.lookButton("theme", "accent");                // or a small button for the header that shows them
```

Name only some parts to offer less. The parts are theme, accent, colors, size, shape, glass, motion, sound and share. "Share" copies and pastes the look as text.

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
ui.play("success");                        // 61 are built in
ui.createTone("beep", "triangle", 440, 880, 0.1);
const hum = ui.play("beep", { volume: 0.8, pan: -1, repeat: true });
ui.stopSound(hum, 0.3);
ui.visualizer("spectrum");
```

The glass bends whatever is behind it, so give the app a background. `themeEditor` shows every color and size as controls. The sound output has been tested on Windows. On macOS and Linux it is new.

**Parts of pages**

```js
ui.alert("Update ready", "Restart to use it.");
ui.person("Ada Lovelace", "Engineer", "online");
step = ui.steps("order", step, ["Cart", "Address", "Done"]);
page = ui.pages("results", page, 20);                      // 1 2 3 ... 20
ui.keyCaps("Ctrl+K", "Search");
more = ui.fold("More options", more, () => { beta = ui.toggle("Beta", beta); });
if (loading) ui.skeleton("person");                        // holds the place until it is there
if (!items.length) ui.empty("inbox", "Nothing here yet", "What you add shows up here.");
```

Also `ui.avatar`, `ui.avatars` and `ui.breadcrumbs`.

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

**Codes, prices, chats and games**

```js
view = ui.segmented("View", view, ["Day", "Week", "Month"]);
code = ui.pin("Code", code, 6);
secret = ui.password("New password", secret);               // with an eye, and how good it is
if (ui.hold("Hold to delete", "trash")) erase();
if (ui.price("Pro", "$20", ["5 people", "More icons"], { per: "a month", button: "Take it" })) buy();
ui.qr("Scan me", "https://example.com");
ui.health("Health", 72);
item = ui.slots("Bag", ["sword", "", "heart"], item, { counts: [1, 0, 5] });
ui.radar("Skills", { Speed: 3, Power: 5, Luck: 2 });
```

![New controls](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/more.png)

Also `ui.bubble`, `ui.clock`, `ui.calendar`, `ui.joystick`, `ui.countdown`, `ui.ticker`, `ui.activity`, `ui.faq`, `ui.equalizer` and `ui.levels`.

**Music and sounds without files**

```js
ui.soundtrack("lofi", 0.4);      // 43 of them, see ui.soundtracks(). "" is silence
ui.soundPack("glass");           // other sounds for all controls
ui.play("coin");                 // 61 are built in, see ui.sounds()
```

**Presets, animations and pages**

```js
const preset = ui.presets().find((p) => p.name === "Create an account");
const form = ui.Form.parse("account", preset.text);

form.play("bye");                          // an animation you made in MeGUI Hub
if (form.event("home/start")) begin();     // a project: the control "start" on the page "home"
```

**New in 1.14**

```js
tickets = ui.stepper("Tickets", tickets, { min: 1, max: 9 }); // also like, swatches, compass, battery, wheel, carousel, trend, quote, codeBox
turn = ui.model("Shape", "knot", turn);                       // 3D, turned with the mouse
ui.mask("heart", () => ui.image(photo, 200, 200));            // cut to a shape, or faded out at its sides
listens = ui.microphoneButton("Microphone", listens);         // nothing listens before that. Nothing is stored or sent. Not on web pages
const speaks = ui.voice("You");                               // shows who speaks. Give it a level for other people
ui.bloomPreset("neon"); ui.glassPreset("frosted");
```

There are 316 themes, 182 backgrounds and 200 presets: 119 whole forms and 81 blocks to insert into your own.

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
- Web pages were tested in one Chromium browser on Windows, with mouse and simulated touch. Real phones, Firefox and Safari are not tested yet.
- For the lowest latency or a small program without Node.js, use [Rust](https://github.com/taithedev/MeGUI/tree/rust) or [C++](https://github.com/taithedev/MeGUI/tree/cpp), the recommended languages.
- Long work inside the frame function freezes the window. Use a worker for it.
- `ui.headless()` runs the UI without a window, for tests. See `tests/ui.test.js`.
- Drag a panel or floating window over the edge of the app and it becomes a desktop window of its own. It can hold tabs and splits, just like the app. Drop it inside the app to bring it back. A panel with `side: "outside"` starts as one, `side: "below"` after it puts the next panel under it in the same window, and `singleWindow: true` in `open` turns this off. On Wayland everything stays inside.

## License

MIT. The Inter font is under the SIL Open Font License, and stb_truetype is public domain.
