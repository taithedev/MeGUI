# MeGUI for Python

A modern immediate-mode GUI. You write plain code each frame, and it looks finished without styling work.

![Training page](docs/previews/training.png)

```python
import megui as ui

enabled, volume = True, 0.6

for _ in ui.run("Hello MeGUI", 460, 380):
    with ui.window("Hello"), ui.content():
        with ui.card_toggle("Sound", "volume", enabled) as enabled:
            volume = ui.slider("Volume", volume, 0, 1)
```

`with` closes each part for you. Controls return the new value, so you assign it to your variable.

## Install

```sh
pip install "git+https://github.com/taithedev/MeGUI@python"
```

You need Python 3.10 or newer and OpenGL 3.3. There are no Python dependencies. **Windows x64** needs nothing else. On **Linux and macOS**, the installation compiles the native library, so install CMake and a C++ compiler first. On Linux, also install `xorg-dev libwayland-dev libxkbcommon-dev`.

Try the examples from a clone:

```sh
git clone -b python https://github.com/taithedev/MeGUI
cd MeGUI
pip install .
python examples/hello.py
python examples/showcase.py
```

## What it looks like

| | |
|---|---|
| ![Workspace with docking](docs/previews/workspace.png) | ![Notebook](docs/previews/notebook.png) |

## Draw the window in MeGUI Hub

In MeGUI Hub you drag controls onto a form, set their text, icon, values and anchors, and save. For Windows it is `megui_hub.exe` in the [releases](https://github.com/taithedev/MeGUI/releases); elsewhere you build it from the [desktop version](https://github.com/taithedev/MeGUI/tree/cpp).

![MeGUI Hub](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/creator.png)

**Start from something finished.** 119 whole forms and 81 blocks are built in, and in the Marketplace you find forms of other people. One file can hold many **pages**, and shapes, drawings and controls can be **animated** on a timeline.

**Or write it.** In the Write tab you type or paste code and the form appears beside it, laid out for you. It reads MeGUI code in all its languages, Dear ImGui calls, and short lines such as `button("Save", "check", accent)`. Calls it does not know are skipped and named.

![The Write tab](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/designer-write.png)

**Make it look the way you want.** Each control, and the form itself, has an opacity, its own colors, corners, border, shadow and text size. Controls can glow, shine and enter with a motion. The background comes from a gallery of 182.

**Work on it together.** Press Share, and up to 2 others can join, or 4 with MeGUI Pro, with the invitation you send them. You see each other's mouse and selection and what everybody is doing. MeGUI Hub can also do it from anywhere, over your router or a relay. Everything is encrypted with the code in the invitation, so send it only to people you trust. Your own program can share a form too:

```python
form = ui.Form.load("window.megui")
invitation = form.host("Ada")                        # send this text to up to 2 others
# on the other computers: form.join(invitation, "Grace")
for name, doing in form.members:
    ui.person(name, doing, "online")
```

![Four people in one form](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/designer-together.png)

**Inside Visual Studio 2022 and 2026.** Close Visual Studio, download `MeGUI.Designer.vsix` from the [releases](https://github.com/taithedev/MeGUI/releases) and double-click it. After that, `.megui` files open in the designer as a tab, and Visual Studio's own Save, Save All and close question work with them. To start a form, add a new text file and name it with the ending `.megui`. The app and the extension are the same designer.

The Code tab writes the Python program around your form:

```python
import megui as ui

form = ui.Form.load("sign_in.megui")

def frame():
    if form.event("user"):
        # Text box "Name" was changed
        text = form.text("user")
    if form.event("remember"):
        # Switch "Remember me" was changed
        on = form.on("remember")
    if form.event("ok"):
        # Button "Sign in" was clicked
        pass

form.run(frame)
```

- The form is a small text file, `sign_in.megui`. While your program runs, it shows changes as soon as you save them in the designer. The Code tab can also put the form inside the program, so there is no file to ship.
- Anchors keep edges in place when the window is resized. Cards and tabs hold other controls.
- Change a form while it runs with `form.set(name, value)`, `form.enable(name, on)`, `form.set_property(name, "text", "…")`.
- `form.show()` draws the form inside a window you wrote yourself, next to other controls.
- The same file opens in every language of MeGUI, in Unity and in Roblox.

## Common tasks

**Navigation.** The value can be anything you can compare:

```python
with ui.sidebar():
    ui.brand("NOVA", "v1.0", "planet")
    page = ui.nav("Home", "home", page, "home")
    page = ui.nav("Settings", "settings", page, "settings")
```

**React to a change.** `changed()` is about the control before it:

```python
quality = ui.combo("Quality", quality, ["Low", "Medium", "High"])
if ui.changed():
    apply(quality)
```

**Popups, dialogs and extra options.** These can be closed, so check them first:

```python
on = ui.toggle("Custom view", on)
with ui.settings() as is_open:
    if is_open:
        offset = ui.slider("Offset", offset, 0, 4)

if ui.button("Delete"):
    ui.open_modal("delete")
with ui.modal("delete", "Delete this file?") as is_open:
    if is_open and ui.button("Cancel"):
        ui.close_popup()
```

**Docking.** People drag the tabs to move, split or float the panels, also out of the app window:

```python
with ui.dock("workspace"):
    with ui.dock_panel("Viewport", "camera") as visible:
        if visible:
            viewport()
    with ui.dock_panel_closable("Console", "terminal", console, "bottom", 0.25) as (visible, console):
        if visible:
            show_log()
```

**A million rows.** Only the visible ones are drawn:

```python
for i in ui.rows("records", 300, len(records), 30):
    ui.selectable(records[i].name, i == picked)
```

**Bloom, effects and animation**

```python
ui.bloom(0.7)                                # accent colors glow, text stays sharp
ui.page_motion("up")                         # cards enter one by one
if ui.button("Buy"):
    ui.burst("confetti")                     # confetti sparks ring
ui.effect("shine")                           # on the previous item: glow edge shine pulse ripple breathe neon rainbow chase rings
                                             # sparkle orbit dash corners scan embers bubbles electric spotlight burst
ui.text_effect("New season", "shimmer", 22)  # shimmer wave rainbow type gradient

width = ui.animate("width", 240 if is_open else 60, 0.3, "in_out")
scale = ui.spring("scale", 1.1 if hovered else 1)
```

**Look**

```python
ui.theme("violet")        # ocean violet rose frost crimson eclipse lunar emerald graphite light liquid "liquid light"
                          # nord dracula gruvbox solarized "solarized light" catppuccin tokyo midnight sunset forest coffee
                          # sakura mint paper lavender cyber terminal contrast "contrast light" "liquid rose"
ui.accent(0x22C55EFF)     # 0xRRGGBBAA
ui.background("aurora")   # every frame. 150 to choose from: galaxy ocean matrix plasma ... see ui.backgrounds()
```

**Let people change the look themselves**

One call gives the people who use your program controls for its theme, colors, text size, corners, glass, motion and sounds. What they pick lies on top of your own theme and is saved for the next start. Text and fields follow the chosen colors, so everything stays readable.

![The look controls](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/look.png)

```python
ui.look_file(ui.user_file("My app", "look.txt"))  # once before the start: restores and saves the choice
ui.look_themes("ocean", "nord", "paper")          # offer only these themes

ui.look()                                         # the controls, for example on a settings page
ui.look_button("theme", "accent")                 # or a small button for the header that shows them
```

Name only some parts to offer less. The parts are theme, accent, colors, size, shape, glass, motion, sound and share. "Share" copies and pastes the look as text.

**Glass, sound and styles of your own**

![Liquid glass](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/liquid.png)

```python
ui.theme("liquid")                         # windows, menus, switches and tabs are glass
ui.button("Glass", "glass", "sparkles")    # or a single button, with any theme
with ui.glass("player", 56):               # a bar of glass
    if ui.icon_button("play", "play"):
        ui.play("click")

ui.customize(window_radius=28)             # the whole app
with ui.styled(accent=0xFF7A3DFF, button_radius=4):
    ui.button("Only this one")
ui.corners(22, 4, 22, 4)                   # of the next window, card or button
ui.button("Leaf")
ui.save_theme("mine.txt")                  # and load_theme reads it back

ui.ui_sounds(0.5)                          # the controls make sounds
ui.play("success")                         # 61 are built in
ui.create_tone("beep", "triangle", 440, 880, 0.1)
hum = ui.play("beep", volume=0.8, pan=-1, repeat=True)
ui.stop_sound(hum, fade=0.3)
ui.visualizer("spectrum")
```

The glass bends whatever is behind it, so give the app a background. `theme_editor` shows every color and size as controls. The sound output has been tested on Windows. On macOS and Linux it is new.

**Parts of pages**

```python
ui.alert("Update ready", "Restart to use it.")
ui.person("Ada Lovelace", "Engineer", "online")
step = ui.steps("order", step, ["Cart", "Address", "Done"])
page = ui.pages("results", page, 20)                       # 1 2 3 ... 20
ui.key_caps("Ctrl+K", "Search")
with ui.fold("More options", more) as more:
    if more:
        beta = ui.toggle("Beta", beta)
if loading:
    ui.skeleton("person")                                  # holds the place until it is there
if not items:
    ui.empty("inbox", "Nothing here yet", "What you add shows up here.")
```

Also `ui.avatar`, `ui.avatars` and `ui.breadcrumbs`.

**Phone-style controls, and 913 icons**

```python
with ui.row(2):
    wifi = ui.tile("Wi-Fi", wifi, "wifi", "Home")          # large switches
    focus = ui.tile("Focus", focus, "moon")
genres = ui.chips("Genres", genres, ["Calm", "Party", "Sleep"])   # a set of names
stars = ui.rating("Your rating", stars)
ui.rings("activity", {"Move": 0.8, "Stand": 0.5})          # 1 is a full round
cover = ui.icon_picker("Cover", cover)                     # all icons, with a search
ui.button("Saved", icon="folder+check")                    # any icon with a sign on it
page = ui.tab_bar("bar", page, {"Home": "home", "Music": "music"})   # after the content
```

The signs are `plus`, `minus`, `x`, `check`, `alert`, `up`, `down`, `clock` and `off`, which crosses the icon out.

**Codes, prices, chats and games**

```python
view = ui.segmented("View", view, ["Day", "Week", "Month"])
code = ui.pin("Code", code, 6)
secret = ui.password("New password", secret)               # with an eye, and how good it is
if ui.hold("Hold to delete", "trash"):
    erase()
if ui.price("Pro", "$20", ["5 people", "More icons"], "a month"):
    buy()
ui.bubble("Are you coming?", name="Ada", time="10:24")     # mine=True: a bubble of yours
ui.qr("Scan me", "https://example.com")
ui.health("Health", 72)
item = ui.slots("Bag", ["sword", "", "heart"], item, counts=[1, 0, 5])
ui.radar("Skills", {"Speed": 3, "Power": 5, "Luck": 2})
```

![New controls](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/more.png)

Also `ui.clock`, `ui.calendar`, `ui.joystick`, `ui.countdown`, `ui.ticker`, `ui.activity`, `ui.faq`, `ui.equalizer` and `ui.levels`.

**Music and sounds without files**

```python
ui.soundtrack("lofi", 0.4)       # 43 of them, see ui.soundtracks(). "" is silence
ui.sound_pack("glass")           # other sounds for all controls
ui.play("coin")                  # 61 are built in, see ui.sounds()
```

**Presets, animations and pages**

```python
presets = {p.name: p for p in ui.presets()}
form = ui.Form.parse("account", presets["Create an account"].text)

form.play("bye")                 # an animation you made in MeGUI Hub
if form.event("home/start"):     # a project: the control "start" on the page "home"
    begin()
```

**New in 1.14**

```python
tickets = ui.stepper("Tickets", tickets, 1, 9)   # also like, swatches, compass, battery, wheel, carousel, trend, quote, code_box
turn = ui.model("Shape", "knot", turn)           # 3D, turned with the mouse
with ui.mask("heart"):                           # cut to a shape, or faded out at its sides
    ui.image(photo, 200, 200)
listens = ui.microphone_button("Microphone", listens)  # nothing listens before that. Nothing is stored or sent
speaks = ui.voice("You")                         # shows who speaks. Give it a level for other people
ui.bloom_preset("neon"); ui.glass_preset("frosted")
```

There are 316 themes, 182 backgrounds and 200 presets: 119 whole forms and 81 blocks to insert into your own.

**Images** from Pillow or NumPy, as RGBA bytes:

```python
texture = ui.create_texture(picture.convert("RGBA").tobytes(), *picture.size)   # once
ui.image(texture, 0, 200)                                                       # every frame
```

**Charts, nodes, commands and undo**

![Node editor](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/nodes.png)

```python
ui.undo_keys()                                           # Ctrl+Z and Ctrl+Y for every control
with ui.palette("Type a command") as is_open:            # opens with Ctrl+K
    if is_open and ui.command("Save", "save", "Ctrl+S"):
        save()

with ui.chart("sales"):                                  # drag to pan, wheel to zoom
    ui.axis_x("Day")
    ui.series("area", "Visits", visits)                  # line, area, bars, scatter
ui.donut("traffic", {"Search": 46, "Direct": 28})

with ui.nodes("graph") as graph:
    for n in nodes:
        with ui.node(n.id, n.name, "layers", n.x, n.y) as box:
            ui.node_input(n.id * 10, "In")
            n.amount = ui.slider("Amount", n.amount, 0, 1)   # any control
            ui.node_output(n.id * 10 + 1, "Out")
        n.x, n.y, n.deleted = box.x, box.y, box.deleted
    for i, (start, end) in enumerate(links):
        ui.node_link(i, start, end)
if graph.connected:
    links.append(graph.connected)
```

Also new: `canvas`, `curve`, `timeline`, `heatmap`, `cell_control`, `multi_select`, `date`, `knob`, `vector`, `input_suggest`, `submenu`, `markdown`, `inspector` and `theme_editor`.

**Save and restore every control**

```python
ui.save_state("settings.state")
ui.load_state("settings.state")
```

A control takes its saved value the next time it is shown. Passwords are never saved.

## Good to know

- Keyboard and gamepad: Tab, the arrow keys or the D-pad move, Space, Enter or A activate, Esc or B goes back. `gamepad=False` in `ui.run` turns the gamepad off.
- Python runs your drawing code every frame. For very large pages or the lowest latency, use [Rust](https://github.com/taithedev/MeGUI/tree/rust) or [C++](https://github.com/taithedev/MeGUI/tree/cpp), the recommended languages.
- Call MeGUI from one thread.
- `ui.headless()` runs the UI without a window, for tests. See `tests/test_ui.py`.
- Slider formats use C style, such as `"%.0f%%"`.
- Drag a panel or floating window over the edge of the app and it becomes a desktop window of its own. It can hold tabs and splits, just like the app. Drop it inside the app to bring it back. A panel with `side="outside"` starts as one, `side="below"` after it puts the next panel under it in the same window, and `ui.run(..., single_window=True)` turns this off. On Wayland everything stays inside.

## License

MIT. The Inter font is under the SIL Open Font License, and stb_truetype is public domain.
