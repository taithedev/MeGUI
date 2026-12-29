# MeGUI Hub

This branch is MeGUI for C++ with **MeGUI Hub**: draw a window, animate it, and work on it with others anywhere in the world. [Skip to the Hub](#megui-hub-1).

A modern immediate-mode GUI. You write plain code each frame, and it looks finished without styling work.

![Ocean theme](docs/previews/ocean.png)

```cpp
#include <megui.hpp>
namespace ui = megui;

int main() {
    bool enabled = true;
    float volume = 0.6f;

    return ui::run("Hello MeGUI", 460, 380, [&] {
        ui::window("Hello", [&] {
            ui::content([&] {
                ui::card("Sound", "volume", enabled, [&] {
                    ui::slider("Volume", volume, 0, 1);
                });
            });
        });
    });
}
```

C++ and [Rust](https://github.com/taithedev/MeGUI/tree/rust) are the recommended languages for MeGUI. This branch is the core that [every other language](https://github.com/taithedev/MeGUI#pick-your-language) uses.

**Plain C** works too: include `megui.h` and call the `mg_` functions, as in [`examples/hello.c`](examples/hello.c).

## Add it to your project

**Visual Studio, with NuGet.** Download `MeGUI.Cpp.1.14.0.nupkg` from the [releases](https://github.com/taithedev/MeGUI/releases) into a folder. Add that folder under **Tools > Options > NuGet Package Manager > Package Sources**, choose it in **Manage NuGet Packages** and install `MeGUI.Cpp`. Then `#include <megui.hpp>` and build. Include folder, C++17 and the library that fits (x64, x86 or ARM64, Debug or Release, `/MD` or `/MT`) are set for you. It needs Visual Studio 2022 or newer.

**CMake:**

```cmake
include(FetchContent)
FetchContent_Declare(megui GIT_REPOSITORY https://github.com/taithedev/MeGUI GIT_TAG cpp)
FetchContent_MakeAvailable(megui)
target_link_libraries(your_app PRIVATE megui)
```

With CMake you need version 3.16, a C++17 compiler and OpenGL 3.3, Vulkan 1.0, Direct3D 11 or Direct3D 12. GLFW is downloaded by the build. On Linux, install `xorg-dev libwayland-dev libxkbcommon-dev` first.

**In a web page.** The same program runs in a browser, drawn with WebGL 2. Install [Emscripten](https://emscripten.org), then:

```sh
emcmake cmake -S . -B web -DCMAKE_BUILD_TYPE=Release
cmake --build web
python -m http.server -d web
```

Open `http://localhost:8000/megui_showcase.html`. For your own program, link `megui` as above and copy [`web/page.html`](web/page.html), which loads your `.js` file into a canvas. Three things to know:

- Start with `ui::run` (in C, `mg_app_run`). A browser stops a program that keeps looping on its own, as `while (mg_app_begin())` does.
- `ui::look_file`, `mg_state_save` and saved themes stay in the browser. Other files do not outlive the page.
- Touch, the keyboard of a phone, copy and paste, sound and the liquid glass work. Separate windows, the Hub and the Direct3D and Vulkan renderers do not exist there.

To try the examples on your computer:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

This builds `megui_hello`, `megui_hello_c`, `megui_showcase` (every control, theme and effect), `megui_editor` (a game editor with docking), `megui_studio` (nodes, timeline, charts, tables, command palette), `megui_liquid` (glass, sounds, every icon, styles of your own), `megui_hub` (draw forms, see below), `megui_designer` (the same for Visual Studio), `megui_relay` (a meeting point for people who work together), `megui_vulkan` and, on Windows, `megui_direct3d11` and `megui_direct3d12`.

## What you get

| | |
|---|---|
| ![Liquid glass](docs/previews/liquid.png) `liquid`, glass that bends what is behind it. Drops flow together | ![Styles](docs/previews/styles.png) `liquid light`, corners and styles of your own |
| ![Icons](docs/previews/icons.png) 913 icons | ![Sounds](docs/previews/sounds.png) Built-in sounds and a visualizer |
| ![Nodes](docs/previews/nodes.png) Node editor with controls inside the nodes | ![Timeline](docs/previews/timeline.png) Timeline, curves, knobs and vectors |
| ![Charts](docs/previews/charts.png) Charts you pan and zoom, donut, heatmap | ![Table](docs/previews/table.png) Tables with controls. Columns resize, reorder and hide |
| ![Command palette](docs/previews/palette.png) Command palette on Ctrl+K | ![Notes](docs/previews/notes.png) Markdown, dates, suggestions, vertical sliders |
| ![Violet](docs/previews/violet.png) `violet`, stacked sidebar, `snow` and `lights` | ![Frost](docs/previews/frost.png) `frost`, glass that blurs what is behind it |
| ![Crimson](docs/previews/crimson.png) `crimson`, code editor and log | ![Eclipse](docs/previews/eclipse.png) `eclipse` window effect |
| ![Rose](docs/previews/rose.png) `rose`, every input control | ![Emerald](docs/previews/emerald.png) `emerald`, dashboard |
| ![Editor](docs/previews/editor.png) `graphite`, a game editor | ![Light](docs/previews/light.png) `light` |
| ![Separate windows](docs/previews/windows.png) Panels dragged out of the app share a desktop window of their own | ![Docking](docs/previews/docking.png) Docking: drag a tab to move, split or float a panel |
| ![Motion](docs/previews/motion.png) `violet`, animation, bloom and the `waves` background | ![Grid](docs/previews/grid.png) `ocean` with the `grid` background |
| ![Burst](docs/previews/burst.png) Button effects and a confetti burst | ![Color picker](docs/previews/color.png) Color picker |
| ![Nord](docs/previews/nord.png) `nord` | ![Cyber](docs/previews/cyber.png) `cyber` |
| ![Loader](docs/previews/loader.png) Loading screen, theme `lunar` | ![Ocean](docs/previews/ocean.png) `ocean` |

- **Structure:** windows, docking, panels as separate desktop windows, three sidebar styles, header, menus and submenus, tabs, search, footer, scrolling content, columns, cards, panels, split panes
- **Controls:** toggle, checkbox, radio, slider, range, number, vectors, knob, vertical slider, combo, multi-select, date, text input, suggestions, password, code editor, key binding, color picker, buttons, drag and drop
- **Phone-style controls:** floating tab bar, tiles, chips, stars, activity rings, icon picker with search, segments, code boxes, time picker, calendar, a password field that says how good it is, a button that has to be held
- **Voice:** the microphone, and a mark that shows who is talking
- **More:** stepper, like button, swatches, compass, battery, music player, quote, code box, carousel, wheel, trend, 3D model
- **For games:** joystick, inventory slots, health and energy bars, radar charts, countdowns
- **Parts of pages:** chat bubbles, prices, questions and answers, what happened when, running text, QR codes, messages, people, steps, breadcrumbs, page numbers, key caps, placeholders while loading, empty pages, folds
- **Tools:** node editor, zoomable canvas, curve editor, timeline, command palette, undo and redo for every control, Markdown, inspector, theme editor
- **Data:** line, area, bar and scatter charts with zoom and a legend, donut, heatmap, gauges, stat tiles, tables with resizable, movable and hideable columns and controls in cells, selecting many rows, trees, logs, lists with a million rows
- **Feedback:** notifications, modals, context menus, tooltips, progress, loading screens
- **Motion:** 7 easing curves, springs, keyframes, entrance transitions, staggered page changes
- **Effects:** bloom, 182 backgrounds with a gallery to choose from, 18 of them follow the mouse, the keys, the music or the window, backgrounds of your own from sliders or code, masks and faded edges, 14 presets for bloom, button and text effects, confetti
- **Liquid glass:** refraction, blur, color fringes, light on the rim, drops that merge. For the whole app or a single button, with 16 presets
- **Sound:** 61 built-in sounds, 9 sets of sounds for the controls, 43 soundtracks made in code, WAV files, your own samples and tones, pitch, pan, loops, a spectrum, an equalizer, moving bars
- **Look:** 316 themes that cross-fade, controls with which your users change the look, 17 colors and 32 sizes you can change anywhere, a radius for each corner, theme files, 913 vector icons, a sign such as a check mark on any of them, plus any 24x24 SVG path you register

## How it differs from Dear ImGui

| | MeGUI | Dear ImGui |
|---|---|---|
| Default look | Themes, icons, shadows, glass and animation built in | A plain debug look that you style yourself |
| Charts, node editor, timeline, curve editor | Built in | Separate projects, such as ImPlot and imnodes |
| Undo and redo | `undo_keys()` covers every control | Inside text fields only |
| Command palette, date picker, Markdown | Built in | Separate projects |
| Table columns | Resize, reorder, hide, sort, remembered | The same, plus frozen rows and more sizing rules |
| Gamepad | Yes | Yes |
| Tools for developers | Inspector and theme editor | Metrics and debugger, style editor. More detailed |
| Animation | Easing, springs, keyframes, transitions | Not included |
| Liquid glass | Built in | Not included |
| Sound | Built in, with sounds for the controls | Not included |
| Icons | 913, drawn as vectors | Through an icon font you add |
| Style changes for a few controls | `styled({...}, [&] { ... })` | `PushStyleColor`, `PushStyleVar`. The same idea |
| Bloom and backgrounds | Built in, plus your own shaders | Not included |
| Page layout | Sidebar, header, cards and columns built in | You position these yourself |
| Rounded shapes and shadows | Drawn per pixel in the shader, sharp at any zoom | Triangles, no built-in soft shadows |
| Two controls with one label | Just works | Needs `##id` |
| Saving values | `save_state` and `load_state` cover every control and the dock layout | Window layout only, values are up to you |
| Settings search | `filter("text")` hides what does not match | Helper type, applied by hand |
| Docking | Tabs, splits, floating windows | Yes, in the docking branch |
| Panels as separate desktop windows | Yes, with tabs and splits | Yes, in the docking branch |
| Renderers included | OpenGL 3.3, Vulkan, Direct3D 11 and Direct3D 12. Others through `mg_draw_data` and the supplied shaders | Many, including Vulkan, Metal and DirectX 12 |
| Track record | New | Used in production for over ten years |

Choose Dear ImGui if you need a ready-made Metal renderer or its long track record.

## MeGUI Hub

Draw a window, bring it to life, and use it in every language of MeGUI. Start `megui_hub` from the build folder, or `megui_hub.exe` for Windows from the [releases](https://github.com/taithedev/MeGUI/releases). Drag controls onto a form, set their text, icon, values and anchors, and save.

![MeGUI Hub](docs/previews/creator-draw.png)

**Or write it.** In the Write tab you type or paste code and the form appears beside it, laid out for you. It reads MeGUI code in all its languages, Dear ImGui calls, and short lines such as `button("Save", "check", accent)`. Calls it does not know are skipped and named.

![The Write tab](docs/previews/designer-write.png)

**Make it look the way you want.** Each control, and the form itself, has an opacity, its own colors, corners, border, shadow and text size. Controls can glow, shine and enter with a motion. The background comes from a gallery of 150. A label can be on the left, in the middle or on the right.

**Start from something finished.** Press New, then Gallery: 119 forms, from sign-in to dashboards, shops and games. **Blocks**, at the bottom, has 81 parts that you drop into a form you already have.

![The gallery](docs/previews/designer-gallery.png)

**Several pages.** Press **Pages**, add as many as you like, and save all of them as one project. A button, or anything that can be clicked, gets the page it opens under "When it is clicked", without any code. The window glides to the size of the page. In your program a control of a page is called `page/control`:

```cpp
ui::Form app("app");
app.load("app.megui");
app.run([&] {
    if (app.event("sign_in/ok")) app.go("home");
    if (app.event("settings/volume")) mg_sound_volume(app.number("settings/volume") / 100);
});
```

**A background and a theme of your own.** Click the form itself. **My background** has 12 kinds with sliders, or you write the shader:

```glsl
vec3 effect(vec2 uv, float aspect, float time) {
    return mix(BACK, ACCENT, .5 + .5 * sin(uv.x * 12. + time));
}
```

**My theme** has every color and size. Both are kept in the form, so they look the same everywhere.

**Enter presses a button.** Click a text box and choose the button under "Enter presses".

### Animate it

1. Press **New** and pick a moving start, such as Opening, Game menu, Loading or Celebration, or draw your own form.
2. Open **Animate**, select a control and click a move on the left. There are 32: Pop, Drop and bounce, Shake, Float, Fly up and more.
3. Go to another time and drag, turn or resize the control. That sets keys. **Record a movement** follows your mouse instead.
4. Press Space to play. Drag keys to another time, and choose the curve between them, or bend your own.

| What | How |
|---|---|
| Animate | Place, size, turn, stretch, opacity, colors, corners, shadow, glow, text size, value, and text that writes itself |
| Start | With the form, after another animation, or when a control is clicked, changed or under the mouse |
| Shapes | Boxes, circles, triangles, stars, polygons, hearts, crosses and rings, with two colors, outline and glow |
| Draw | Press P and draw on the form with the mouse. A drawing can draw itself |
| Particles | Fire, smoke, snow, rain, confetti, sparks, magic, bubbles, hearts, fountain and stars, all adjustable |
| Keys | Space plays, Home and End jump, `,` and `.` go one step, K sets a key, Ctrl+C and Ctrl+V copy keys |

![A game menu in the preview](docs/previews/creator-preview.png)

**Start an animation from your program:**

```cpp
if (form.event("ok")) form.play("bye");       // form.play_back("bye") plays it backwards
if (!form.playing("bye")) { /* it is over */ }
```

### Give it a function

Select a control and choose **In your game**: load a scene, pause, set the volume, open a door. The Code tab writes that function for Unity and Roblox. The guides start at zero: [Unity](docs/unity.md), [Roblox](docs/roblox.md).

### Elements of your own

Right-click what you selected and choose **Keep as my element**. It is in the toolbox under **Yours** from then on, in every form.

### Your account

Press the round button at the top right. With an account

- your **forms are online**, and you open them on any computer. Only you can see them. There is room for 30, and with Pro for 500. **Earlier** shows the last ten versions of each,
- what you share in the Marketplace **carries your name**, and nobody else can use it there,
- **MeGUI Pro** turns itself on wherever you sign in,
- you can get the **verified badge**: a blue mark after your name that nobody can copy. The owner of the marketplace gives it.

It needs a name and a password, no email address. You get a recovery code once: keep it, it is the only way back when you forget the password. Everything works without an account too, and you can delete it with all that belongs to it at any time.

### The Marketplace

Press **Market** to look through forms other people shared, open a copy, and share your own. Code and web links of others never come with a form. A blue mark means that the person is verified, a gold one that it is the owner, and picked forms come first. You can also [look at it in the browser](https://br-bitter-poetry-bn6mi2c8-market.compute.c-10.us-east-2.aws.neon.tech/). To run one of your own, for a team or a class, see [marketplace](marketplace/README.md) and type its address into the tab Address.

![The marketplace](docs/previews/marketplace.png)

### Work on it together, from anywhere

Press **Share**, choose who can join, and send the invitation to up to 2 others, or with [MeGUI Pro](#megui-pro) to 4. You see each other's mouse, selection and what everybody is doing. Ctrl+Z only takes back your own changes. **Undo for the team** (Ctrl+Alt+Z) takes back the last one of anybody, and under **Steps of the team** you go back to any step.

When you both have an account, type the name of the other person under **Invite by name**: the invitation waits in their account. The server of the accounts can read an invitation sent this way.

![Four people in one form](docs/previews/designer-together.png)

- **My network**: people in the same network or VPN.
- **Everywhere**: your router is asked to open a port while you share, and to close it afterwards (UPnP). If your router or internet provider does not allow that, the Hub says so.
- **Everywhere, at a relay**: works behind every router. Somebody runs `megui_relay` on a server that everybody can reach, and the host types its address. It needs port 47100.

Everything is encrypted with the code in the invitation (ChaCha20-Poly1305). A relay cannot read it. Whoever has the invitation can change the form, so send it only to people you trust.

### Your program around it

The Code tab writes the program around your form, in C++, C, Rust, C#, F#, Visual Basic, PowerShell, Python, JavaScript, TypeScript, Java, Lua, Luau for Roblox, or for Unity. In C++:

```cpp
#include <megui.hpp>
namespace ui = megui;

int main() {
    ui::Form form("sign_in");
    if (!form.load("sign_in.megui")) { std::fprintf(stderr, "%s\n", mg_error()); return 1; }
    return form.run([&] {
        if (form.event("user")) {
            // Text box "Name" was changed
            std::string text = form.text("user");
        }
        if (form.event("remember")) {
            // Switch "Remember me" was changed
            bool on = form.on("remember");
        }
        if (form.event("ok")) {
            // Button "Sign in" was clicked
        }
    });
}
```

- The form is a small text file, `sign_in.megui`. While your program runs, it shows changes as soon as you save them. The Code tab can also put the form inside the program, so there is no file to ship.
- Anchors keep edges in place when the window is resized. Cards and tabs hold other controls.
- Change a form while it runs with `form.set(name, value)`, `form.enable(name, on)`, `form.set(name, "text", "…")` for a property.
- `form.show()` draws the form inside a window you wrote yourself, next to other controls.
- The same file opens in every language of MeGUI, in Unity and in Roblox.

### TypeScript

The Code tab writes TypeScript that knows the names in your form, so a wrong one is an error while you type:

```ts
import * as ui from "megui";

type Control = "logo" | "go";
type Animation = "intro" | "start";
// ... the types of the form, written for you
form.run(() => {
  if (form.event("go")) play("start");
});
```

It uses the [JavaScript package](https://github.com/taithedev/MeGUI/tree/javascript). Shapes, drawings, particles and animations need a package with MeGUI 1.12.0, which is not there yet. Other forms work with the one of today. The Write tab reads TypeScript as well.

### In Visual Studio

**The designer** is the Hub inside Visual Studio 2022 and 2026, like the one of WinForms. Close Visual Studio, download `MeGUI.Designer.vsix` from the [releases](https://github.com/taithedev/MeGUI/releases) and double-click it. After that, `.megui` files open as a tab, and Visual Studio's own Save, Save All and close question work with them. To start a form, choose **Add > New Item > MeGUI Form**. It works in projects for C#, Visual Basic and C++. You get two files: the form, which opens in the designer, and beside it a script for your functions. The project gets the MeGUI package too.

**Functions stay out of the form.** Select a control and press F7: the script opens at the function of this control, and it is written for you if it is not there yet.

**"This is not a form":** a `.megui` file holds the form, never code. If it has the code from the Code tab in it, the designer offers **Make it a form again** and moves the code into a script.

![The designer](docs/previews/designer.png)

It has everything the Hub has, also the timeline and drawing with the mouse, and forms are the same in both. `megui_designer` is a program of its own without these two.

**To update it,** if you have 1.13.1 or older, do the same again once with the new `MeGUI.Designer.vsix`: it replaces the old one. From 1.14 on, Visual Studio finds new versions by itself, under **Extensions > Manage Extensions > Updates**. The title of the designer says which version you have, and the Hub tells you when there is a newer one. For C#, the branch [visual-studio-template](https://github.com/taithedev/MeGUI/tree/visual-studio-template) has a project with all of it inside.

## Let an AI work on your forms

`megui_mcp` is a small program that gives Claude, ChatGPT (in Codex), Gemini and GitHub Copilot tools for your forms: read and change them step by step, make pages, find icons and presets, and look at a picture of the result. While the Hub or Visual Studio has the form open, you see each change at once.

In the Hub, press the AI button: it finds Claude, Codex, Gemini CLI, Cursor, VS Code and Windsurf on your computer, and connects them with one click. It only changes its own entry, and keeps a copy of the file as it was. Without any of them, use a key of your own under **Your own key**.

The same without the Hub:

```sh
megui_mcp --programs      # what is on this computer
megui_mcp --connect all   # or the name of one
megui_mcp --setup         # prints what to paste, to do it by hand
```

It speaks the Model Context Protocol over standard input and output, opens no port, and can only reach `.megui` files in the folder after `--folder`.

## Nothing of MeGUI beside your program

The library is linked into your program. With one line in CMake your forms are inside of it too, so you ship one file:

```cmake
megui_embed_forms(my_program sign_in.megui app.megui)
```

`form.load("sign_in.megui")` finds them there. A debug build still follows the file, so what you save in the Hub appears at once. With the NuGet package it is enough to add the form to the project. For C#, the branch [visual-studio-template](https://github.com/taithedev/MeGUI/tree/visual-studio-template) does the same, and has ten finished programs to start from.

## MeGUI Pro

MeGUI is free and stays under the MIT license, with everything on this page. **MeGUI Pro** is $20 a month and adds:

- up to **5 people** in one form at the same time, everywhere,
- **62 more icons** for games, tools, food and weather,
- **32 more sounds**,
- room for **500 forms online** instead of 30.

You get a code for the time you paid for, and type it into the Hub under **Account > Pro**. From then on Pro is on wherever you sign in, also up to 40 days without the internet. Programs you make never need a license, and the people who use them do not either.

Pro is not on sale yet. This page will say where to get it.

## Common tasks

**Look**

```cpp
ui::theme("violet");          // ocean violet rose frost crimson eclipse lunar emerald graphite light liquid "liquid light"
                              // nord dracula gruvbox solarized "solarized light" catppuccin tokyo midnight sunset forest coffee
                              // sakura mint paper lavender cyber terminal contrast "contrast light" "liquid rose"
ui::accent(0x22C55EFF);       // 0xRRGGBBAA
ui::background("aurora");     // every frame. 182 to choose from: galaxy ocean matrix plasma ... see ui::background_names()
ui::window_effect("snow");    // inside the current window
mg_zoom(1.25f);
```

![New backgrounds](docs/previews/backgrounds.png)

**Music and sounds without files**

```cpp
mg_soundtrack("lofi", .4f);      // 25 of them, see mg_soundtrack_name. "" is silence
mg_sound_play("coin", 1, 1, 0);
mg_ui_sound_pack("glass");       // other sounds for all controls
```

**Let people change the look themselves**

One call gives the people who use your program controls for its theme, colors, text size, corners, glass, motion and sounds. What they pick lies on top of your own theme and is saved for the next start. Text and fields follow the chosen colors, so everything stays readable.

![The look controls](docs/previews/look.png)

```cpp
ui::look_file(ui::user_file("My app", "look.txt")); // once at the start: restores and saves the choice
ui::look();                                         // the controls, for example on a settings page
ui::look_button(MG_LOOK_THEME | MG_LOOK_ACCENT);    // or a small button for the header that shows them
ui::look_themes({"ocean", "nord", "paper"});        // offer only these themes
```

Name only some parts to offer less. The parts are theme, accent, colors, size, shape, glass, motion, sound and share. "Share" copies and pastes the look as text.

**Corners and styles of your own**

```cpp
ui::theme({{MG_METRIC_WINDOW_RADIUS, 28}, {MG_METRIC_BUTTON_RADIUS, 6}});     // for the whole app
ui::styled({{MG_COL_ACCENT, 0xFF7A3DFFu}, {MG_METRIC_KNOB_SIZE, 24}}, [&] {   // only what is inside
    ui::slider("Warm", level, 0, 1);
});
ui::corners(22, 4, 22, 4);                                                    // of the next window, card or button
ui::button("Leaf", ui::Button::Accent);
mg_theme_add("mine");                                                         // now ui::theme("mine") works
ui::save_theme("mine.txt");                                                   // and load_theme reads it back
```

`MG_COL_*` and `MG_METRIC_*` in [`megui.h`](include/megui.h) list every color and size, from the scrollbar to how much moving parts bounce. `ui::theme_editor()` shows them all as controls. A borderless window has real rounded corners that follow `MG_METRIC_WINDOW_RADIUS`; 0 makes them square.

**Liquid glass**

```cpp
ui::theme("liquid");                                       // windows, menus, switches and tabs are glass
ui::theme({{MG_METRIC_GLASS_BLUR, 0.2f}, {MG_METRIC_GLASS_REFRACTION, 0.9f}});

ui::button("Glass", ui::Button::Glass, "sparkles");        // or a single piece, with any theme
ui::glass("player", 56, [&] {                              // a bar of glass
    if (ui::icon_button("play", "play")) ui::play("click");
});
mg_draw_glass_pair(first, second, 40, 48, 0xFFFFFF10);     // two shapes that flow together
```

The glass bends whatever is behind it, also your own scene when MeGUI is embedded. It needs something to bend, so give the app a background. `flow` is a wallpaper made for this.

**Phone-style controls and icons**

```cpp
ui::row(2, [&] {
    ui::tile("Wi-Fi", "wifi", wifi, "Home");                      // large switches
    ui::tile("Focus", "moon", focus);
});
ui::chips("Genres", genres, {"Calm", "Party", "Sleep"});          // one bit for each
ui::rating("Your rating", stars);
ui::rings("activity", {"Move", "Stand"}, {0.8f, 0.5f});           // 1 is a full round
ui::icon_picker("Cover", cover);                                  // all icons, with a search
ui::button("Saved", ui::Button::Default, "folder+check");         // any icon with a sign on it
ui::tab_bar("bar", page, {"Home", "Music"}, {"home", "music"});   // floats over the window. After the content
```

The signs are `plus`, `minus`, `x`, `check`, `alert`, `up`, `down`, `clock` and `off`, which crosses the icon out.

**Codes, prices, chats and games**

```cpp
ui::segmented("View", view, {"Day", "Week", "Month"});             // 0, 1 or 2
if (ui::pin("Code", code, 6)) { /* a digit was typed */ }
ui::password("New password", password);                            // with an eye, and how good it is
ui::clock("Wake me at", hour, minute);
if (ui::hold("Hold to delete", "trash")) erase();
if (ui::price("Pro", "$20", "a month", {"5 people", "More icons"}, "Take it")) buy();
ui::bubble("Are you coming?", false, "Ada", "10:24");              // true: a bubble of yours
ui::qr("Scan me", "https://example.com");
ui::joystick("Move", x, y);                                        // -1 to 1
ui::health("Health", 72);
```

![New controls](docs/previews/more.png)

**Sound**

```cpp
ui::ui_sounds(0.5f);                                  // the controls make sounds. Off until you call this
ui::play("success");                                  // hover type tick click tab on off open close info success warning
                                                      // error pop drop whoosh chime glass camera alarm
ui::load_sound("engine", "engine.wav");               // once
int engine = ui::play_loop("engine", 0.8f, 1.2f, -1); // volume, pitch, left
ui::stop(engine, 0.3f);                               // fades out
mg_sound_tone("beep", MG_WAVE_TRIANGLE, 440, 880, 0.1f, 0.5f);
ui::ui_sound(MG_SOUND_CLICK, "beep");                 // clicks use your sound now
ui::visualizer("spectrum");
```

Do you have an audio engine already? `mg_ui_event()` tells you what people did, and `mg_sound_external(1)` with `mg_sound_mix` hands you the mixed sound. The sound output has been tested on Windows. On macOS and Linux (ALSA) it is new.

**Bloom and effects**

```cpp
ui::bloom(0.7f);                               // accent colors glow, text stays sharp
if (ui::button("Buy", ui::Button::Accent)) ui::burst("confetti");  // confetti sparks ring
ui::effect("shine");                           // on the previous item: glow edge shine pulse ripple breathe neon rainbow chase rings
                                               // sparkle orbit dash corners scan embers bubbles electric spotlight burst
ui::text_effect("New season", "shimmer", 22);  // shimmer wave rainbow type gradient
```

**Animation**

```cpp
float w = ui::animate("width", open ? 240 : 60, 0.3f, ui::Ease::InOut);  // follows its target
float s = ui::spring("scale", hovered ? 1.1f : 1.0f);
ui::motion("intro", ui::Motion::Up, [&] { welcome(); });                 // enters when it first appears
ui::page_motion(ui::Motion::Up);                                         // cards enter one by one on page changes
mg_animations(0);                                                        // reduced motion: jump to the end
```

**Your own shader background**

```cpp
ui::register_effect("ember", R"(
vec3 effect(vec2 uv, float aspect, float time) {
    float n = fbm(uv * 3. + vec2(0., time * .3));
    return mix(BACK, ACCENT, n * uv.y);
}
)");
ui::background("ember");   // the same code runs on OpenGL, Vulkan and Direct3D
```

**Docking**

```cpp
ui::dock("workspace", [&] {
    ui::dock_panel("Viewport", "camera", ui::Dock::Center, 0, viewport);
    ui::dock_panel("Scene", "layers", ui::Dock::Left, 0.2f, scene);
    ui::dock_panel("Console", "terminal", console_open, ui::Dock::Bottom, 0.25f, console);  // with a close button
});
```

Drag a tab onto a button to dock it, onto a tab strip to join it, or anywhere else to float it.

**Separate windows**

Drag a panel or a floating window over the edge of the app and it becomes a desktop window of its own, on any monitor. It holds tabs and splits like the app does: drop another panel on one of its sides. Its menus and tooltips can be larger than it is. Drop it inside the app or on a docking target to bring it back. `save_state` remembers where it was.

```cpp
ui::dock_panel("Inspector", "sliders", ui::Dock::Outside, 0, inspector);  // starts as a separate window
ui::dock_panel("Console", "terminal", ui::Dock::Below, 0.3f, console);     // under it, in the same window
mg_app_open("My app", 1200, 760, MG_APP_SINGLE_WINDOW);                    // or keep everything inside
```

Wayland does not let programs place their windows, so everything stays inside there. This has been tested on Windows. On Linux (X11) and macOS it is new.

**A page with navigation**

```cpp
static int page = 0;
ui::window("App", 900, 600, [&] {
    ui::sidebar([&] {
        ui::brand("NOVA", "v1.0", "planet");
        ui::nav("Home", "home", page, 0);
        ui::nav("Settings", "settings", page, 1);
        ui::sidebar_bottom();
        ui::profile("taithedev", "Pro plan");
    });
    ui::content([&] { page == 0 ? home() : settings(); });
});
```

**Extra options behind a gear, and a context menu**

```cpp
ui::toggle("Custom view", on);
ui::settings([&] { ui::slider("Offset", offset, 0, 4); });
ui::context_menu("view", [&] { if (ui::button("Reset")) offset = 0; });
```

**Charts**

```cpp
ui::chart("sales", 220, [&] {
    ui::axis_x("Day");
    ui::series(ui::Series::Area, "Visits", visits);     // std::vector<float>. Also Line, Bars, Scatter
    ui::series(ui::Series::Line, "Orders", orders);
});
ui::donut("traffic", {"Search", "Direct", "Mail"}, {46, 28, 9});
```

Drag to pan, use the wheel to zoom, double-click to fit. On a page that scrolls, hold Ctrl to zoom.

**Tables with controls, and selecting many rows**

```cpp
static std::vector<unsigned char> chosen(items.size());
ui::table("items", {"Name", "Price", "Active"}, 0, [&](ui::Sort) {
    for (int i = 0; i < (int)items.size(); i++) {
        bool clicked = ui::table_row(chosen[i]);
        ui::multi_select("items", clicked, i, chosen);   // Ctrl+click, Shift+click, Ctrl+A
        ui::cell(items[i].name);
        ui::cell_control([&] { ui::number("##price", items[i].price); });
        ui::cell_control([&] { ui::toggle("##active", items[i].active); });
    }
});
```

People drag a header to move a column, drag its edge to resize it, and right-click it to hide columns.

**Node editor**

```cpp
ui::nodes("graph", 0, [&] {
    for (Node& n : list) {
        n.deleted = ui::node(n.id, n.name, "layers", n.x, n.y, 190, [&] {
            ui::pin_in(n.id * 10, "In");
            ui::slider("Amount", n.amount, 0, 1);                // any control
            ui::pin_out(n.id * 10 + 1, "Out");
        });
    }
    for (Link& l : links) ui::link(l.id, l.from, l.to);
}, [&](int from, int to) { links.push_back({next++, from, to}); });   // the user connected two pins
```

`ui::canvas` gives you the same zoomable area without the nodes, `ui::curve` edits a curve, and `ui::timeline` holds tracks with clips and keys. [`examples/studio.cpp`](examples/studio.cpp) uses all of them.

**Commands and undo**

```cpp
ui::undo_keys();                                 // Ctrl+Z and Ctrl+Y for every control
ui::palette("Type a command", [&] {              // opens with Ctrl+K
    if (ui::command("Save", "save", "Ctrl+S")) save();
});
ui::inspector(show_inspector);                   // speed, shapes and a picker for controls
```

**Save and restore**

```cpp
ui::save_state("settings.state");
ui::load_state("settings.state");
```

Each control takes its saved value the next time it is shown, so a page you have not opened yet still has its old values in your variables. Passwords are never saved.

**Your own icon or widget**

```cpp
mg_icon_register("bolt", "M13 2L4 14H11L10 22L20 9H13Z");

float r[4];
int state = mg_item("knob", 60, 60, r);
mg_draw_circle(r[0] + 30, r[1] + 30, 28, state & MG_ITEM_HOVERED ? 0x7C6CF0FF : 0x3A3A44FF);
```

**Inside your own OpenGL program**

```cpp
mg_embed_init(my_get_proc_address);
// each frame
mg_input_mouse(x, y);
mg_frame_begin(width, height, dpi_scale, dt);
/* your UI */
mg_frame_end();               // draws, then restores your OpenGL state
```

Build with `-DMEGUI_APP=OFF` to leave GLFW out.

**Vulkan, Direct3D 11 and 12, or a renderer of your own**

```cpp
mg_embed_init_d3d11(device, context);   // then use mg_frame_begin and mg_frame_end as above
```

Direct3D 12 also needs your command list and the resource to draw to, which must be in the render target state:

```cpp
mg_embed_init_d3d12(device, command_queue);

// every frame
mg_d3d12_target(command_list, back_buffer, 0);   // 0 = the format of the resource
mg_frame_begin(width, height, scale, seconds);
/* your UI */
mg_frame_end();                                  // records into command_list
```

Submit the list before the next `mg_frame_begin`. MeGUI brings its own descriptor heaps and keeps what the GPU still uses alive, for any number of frames in flight.

Vulkan works the same way. Give it a command buffer that is recording, outside a render pass:

```cpp
mg_embed_init_vulkan(instance, physical_device, device, queue, (void*)vkGetInstanceProcAddr, frames_in_flight);

// every frame
mg_vulkan_target(command_buffer, (unsigned long long)image, (unsigned long long)view, format, width, height, 1);
mg_frame_begin(width, height, scale, seconds);
/* your UI */
mg_frame_end();                                  // records into command_buffer
```

The image needs the usages `COLOR_ATTACHMENT` and `TRANSFER_SRC`, and stays in the layout `COLOR_ATTACHMENT_OPTIMAL`. MeGUI needs no Vulkan SDK. Only effects of your own need the shaderc library, which is part of the SDK.

**Several interfaces at once**, such as the screen of a game and panels in its world. Each surface has its own size, windows, mouse and keyboard, and the theme of surface 0 until it gets one of its own:

```c
mg_surface(1);                              /* everything after it belongs to surface 1 */
mg_input_mouse(x, y);
mg_frame_begin(640, 400, 1, dt);
/* the controls of the panel */
mg_frame_end();                             /* draws into the bound target, such as a texture */
mg_surface(0);                              /* back to the one that is always there */
```

[`examples/vulkan.cpp`](examples/vulkan.cpp) uses GLFW. [`examples/direct3d11.cpp`](examples/direct3d11.cpp) and [`examples/direct3d12.cpp`](examples/direct3d12.cpp) are complete Win32 programs. For Metal or an engine, call `mg_embed_init(NULL)`, draw what `mg_draw_data()` returns, and start from the GLSL or HLSL in `mg_shader_source()`. `include/megui.h` describes the format.

Panels can leave your program too. You create the desktop windows, MeGUI says where they go and draws them:

```cpp
mg_outside_frame(app_x, app_y, monitors, monitor_count);  // before mg_frame_begin
/* mg_frame_begin, your UI, mg_frame_end */
mg_outside w;
for (int i = 0; mg_outside_get(i, &w); i++) {
    bind_target(window_for(w.id, w.x, w.y, w.width, w.height));
    mg_outside_render(i);   // Direct3D 12 and Vulkan: set the target of this window first
}
```

Both Direct3D examples do this in about 90 lines of Win32.

## Good to know

- Keyboard: Tab and Shift+Tab move, arrow keys move to the nearest control, Space and Enter activate, Left and Right adjust sliders, Esc closes popups, Ctrl+F focuses the search field, Ctrl+K opens the command palette.
- Gamepad: the D-pad or left stick moves, A activates, B goes back. `MG_APP_NO_GAMEPAD` turns it off. In your own program, call `mg_input_gamepad`.
- Double-click a slider's number to type a value.
- Call MeGUI from one thread.
- Animations in a form need MeGUI 1.12.0. Older versions show the form without them, and do not open one with shapes, drawings or particles. To work together, everybody needs 1.12.0.
- Web pages were tested in one Chromium browser on Windows, with mouse and simulated touch. Real phones, Firefox and Safari are not tested yet.
- The built-in font covers Latin, Greek and Cyrillic. For other scripts call `mg_font_fallback("path/to/font.ttf")`. Right-to-left and complex text shaping are not supported.
- The full API is in [`include/megui.h`](include/megui.h) and [`include/megui.hpp`](include/megui.hpp).

## License

MIT. The Inter font is under the SIL Open Font License, and stb_truetype is public domain.
