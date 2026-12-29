# MeGUI for Lua

A modern immediate-mode GUI. You write plain code each frame, and it looks finished without styling work.

![Game settings page](docs/previews/game.png)

```lua
local ui = require "megui"

local enabled, volume = true, 0.6

ui.run("Hello MeGUI", 460, 380, function()
  ui.window("Hello", function()
    ui.content(function()
      enabled = ui.card_toggle("Sound", "volume", enabled, function()
        volume = ui.slider("Volume", volume, 0, 1)
      end)
    end)
  end)
end)
```

Controls hand back the new value, so you assign it to your variable.

This branch is for desktop Lua. It does not run in Roblox.

## Start

**Windows x64:** nothing to install. `bin/megui.exe` has Lua 5.4 and MeGUI built in:

```sh
git clone -b lua https://github.com/taithedev/MeGUI
cd MeGUI
bin/megui.exe examples/hello.lua
```

**Linux and macOS:** build the same program with CMake 3.16 and a C++17 compiler. On Linux, install `xorg-dev libwayland-dev libxkbcommon-dev` first.

```sh
cmake -S . -B build
cmake --build build --parallel
build/megui examples/hello.lua
```

**In your own Lua** (5.1 to 5.4 or LuaJIT), build the module and put it on your `package.cpath`:

```sh
cmake -S . -B build -DMEGUI_LUA_RUNNER=OFF -DMEGUI_LUA_MODULE=ON
cmake --build build --config Release
# result: build/module/megui.so or megui.dll
```

On Windows, add `-DLUA_INCLUDE_DIR=...` and `-DLUA_LIBRARIES=...` for your Lua.

You need OpenGL 3.3.

## What it looks like

| | |
|---|---|
| ![Mods page](docs/previews/mods.png) | ![Script editor](docs/previews/scripts.png) |

## Draw the window in MeGUI Hub

In MeGUI Hub you drag controls onto a form, set their text, icon, values and anchors, and save. For Windows it is `megui_hub.exe` in the [releases](https://github.com/taithedev/MeGUI/releases); elsewhere you build it from the [desktop version](https://github.com/taithedev/MeGUI/tree/cpp).

![MeGUI Hub](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/creator.png)

**Start from something finished.** 119 whole forms and 81 blocks are built in, and in the Marketplace you find forms of other people. One file can hold many **pages**, and shapes, drawings and controls can be **animated** on a timeline.

**Or write it.** In the Write tab you type or paste code and the form appears beside it, laid out for you. It reads MeGUI code in all its languages, Dear ImGui calls, and short lines such as `button("Save", "check", accent)`. Calls it does not know are skipped and named.

![The Write tab](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/designer-write.png)

**Make it look the way you want.** Each control, and the form itself, has an opacity, its own colors, corners, border, shadow and text size. Controls can glow, shine and enter with a motion. The background comes from a gallery of 182.

**Work on it together.** Press Share, and up to 2 others can join, or 4 with MeGUI Pro, with the invitation you send them. You see each other's mouse and selection and what everybody is doing. MeGUI Hub can also do it from anywhere, over your router or a relay. Everything is encrypted with the code in the invitation, so send it only to people you trust. Your own program can share a form too:

```lua
local form = ui.Form.load("window.megui")
local invitation = form:host("Ada")                  -- send this text to up to 2 others
-- on the other computers: form:join(invitation, "Grace")
for _, m in ipairs(form:members()) do ui.person(m.name, m.doing, "online") end
```

![Four people in one form](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/designer-together.png)

**Inside Visual Studio 2022 and 2026.** Close Visual Studio, download `MeGUI.Designer.vsix` from the [releases](https://github.com/taithedev/MeGUI/releases) and double-click it. After that, `.megui` files open in the designer as a tab, and Visual Studio's own Save, Save All and close question work with them. To start a form, add a new text file and name it with the ending `.megui`. The app and the extension are the same designer.

The Code tab writes the Lua program around your form:

```lua
local ui = require "megui"

local form = ui.Form.load("sign_in.megui")
form:run(function()
  if form:event("user") then
    -- Text box "Name" was changed
    local text = form:text("user")
  end
  if form:event("remember") then
    -- Switch "Remember me" was changed
    local on = form:on("remember")
  end
  if form:event("ok") then
    -- Button "Sign in" was clicked
  end
end)
```

- The form is a small text file, `sign_in.megui`. While your program runs, it shows changes as soon as you save them in the designer. The Code tab can also put the form inside the program, so there is no file to ship.
- Anchors keep edges in place when the window is resized. Cards and tabs hold other controls.
- Change a form while it runs with `form:set(name, value)`, `form:enable(name, on)`, `form:set_property(name, "text", "…")`.
- `form:show()` draws the form inside a window you wrote yourself, next to other controls.
- The same file opens in every language of MeGUI, in Unity and in Roblox.

## Common tasks

**Navigation.** The value can be anything you can compare:

```lua
ui.sidebar(function()
  ui.brand("NOVA", "v1.0", "planet")
  page = ui.nav("Home", "home", page, "home")
  page = ui.nav("Settings", "settings", page, "settings")
end)
```

**Lists** start at 1:

```lua
quality = ui.combo("Quality", quality, { "Low", "Medium", "High" })
```

**Tables are updated in place** by the color picker and the multi-select:

```lua
ui.color("Tint", tint)                                -- { r, g, b, a }
ui.multi_combo("Overlays", overlays, { "FPS", "Ping" }) -- overlays.FPS == true
```

**Popups, dialogs and extra options.** The function only runs while they are open:

```lua
on = ui.toggle("Custom view", on)
ui.settings(function() offset = ui.slider("Offset", offset, 0, 4) end)

if ui.button("Delete") then ui.open_modal("delete") end
ui.modal("delete", "Delete this file?", function()
  if ui.button("Cancel") then ui.close_popup() end
end)
```

**Look**

```lua
ui.theme("violet")        -- ocean violet rose frost crimson eclipse lunar emerald graphite light liquid "liquid light"
                          -- nord dracula gruvbox solarized "solarized light" catppuccin tokyo midnight sunset forest coffee
                          -- sakura mint paper lavender cyber terminal contrast "contrast light" "liquid rose"
ui.accent(0x22C55EFF)     -- 0xRRGGBBAA
ui.background("aurora")   -- every frame. 150 to choose from: galaxy ocean matrix plasma ... see ui.backgrounds()
```

**Let people change the look themselves**

One call gives the people who use your program controls for its theme, colors, text size, corners, glass, motion and sounds. What they pick lies on top of your own theme and is saved for the next start. Text and fields follow the chosen colors, so everything stays readable.

![The look controls](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/look.png)

```lua
ui.look_file(ui.user_file("My app", "look.txt"))  -- once before the start: restores and saves the choice
ui.look_themes("ocean", "nord", "paper")          -- offer only these themes

ui.look()                                         -- the controls, for example on a settings page
ui.look_button("theme", "accent")                 -- or a small button for the header that shows them
```

Name only some parts to offer less. The parts are theme, accent, colors, size, shape, glass, motion, sound and share. "Share" copies and pastes the look as text.

**Glass, sound and styles of your own**

![Liquid glass](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/liquid.png)

```lua
ui.theme("liquid")                          -- windows, menus, switches and tabs are glass
ui.button("Glass", "glass", "sparkles")     -- or a single button, with any theme
ui.glass("player", 56, function()           -- a bar of glass
  if ui.icon_button("play", "play") then ui.play("click") end
end)

ui.theme_metric("window_radius", 28)        -- the whole app
ui.styled({ accent = 0xFF7A3DFF, button_radius = 4 }, function() ui.button("Only this one") end)
ui.corners(22, 4, 22, 4)                    -- of the next window, card or button
ui.button("Leaf")
ui.theme_save("mine.txt")                   -- and theme_load reads it back

ui.ui_sounds(0.5)                           -- the controls make sounds
ui.play("success")                          -- 61 are built in
ui.create_tone("beep", "triangle", 440, 880, 0.1)
local hum = ui.play_loop("beep", 0.8, 1, -1)   -- volume, pitch, left
ui.stop_sound(hum, 0.3)
ui.visualizer("spectrum")
```

The glass bends whatever is behind it, so give the app a background. `theme_editor` shows every color and size as controls. The sound output has been tested on Windows. On macOS and Linux it is new.

**Parts of pages**

```lua
ui.alert("Update ready", "Restart to use it.")
ui.person("Ada Lovelace", "Engineer", "online")
step = ui.steps("order", step, { "Cart", "Address", "Done" })
page = ui.pages("results", page, 20)                          -- 1 2 3 ... 20
ui.key_caps("Ctrl+K", "Search")
more = ui.fold("More options", "sliders", more, function() beta = ui.toggle("Beta", beta) end)
if loading then ui.skeleton("person") end                     -- holds the place until it is there
if #items == 0 then ui.empty("inbox", "Nothing here yet", "What you add shows up here.") end
```

Also `ui.avatar`, `ui.avatars` and `ui.breadcrumbs`.

**Phone-style controls, and 913 icons**

```lua
ui.row(2, function()
  wifi = ui.tile("Wi-Fi", wifi, "wifi", "Home")               -- large switches
  focus = ui.tile("Focus", focus, "moon")
end)
ui.chips("Genres", genres, { "Calm", "Party", "Sleep" })      -- genres.Calm == true
stars = ui.rating("Your rating", stars)
ui.rings("activity", { { "Move", 0.8 }, { "Stand", 0.5 } })   -- 1 is a full round
cover = ui.icon_picker("Cover", cover)                        -- all icons, with a search
ui.button("Saved", "default", "folder+check")                 -- any icon with a sign on it
page = ui.tab_bar("bar", page, { "Home", "Music" }, { "home", "music" }) -- after the content
```

The signs are `plus`, `minus`, `x`, `check`, `alert`, `up`, `down`, `clock` and `off`, which crosses the icon out.

**Docking.** People drag the tabs to move, split or float the panels, also out of the app window:

```lua
ui.dock("workspace", function()
  ui.dock_panel("Viewport", "camera", viewport)
  ui.dock_panel("Scene", "layers", { side = "left", size = 0.2 }, scene)
  open = ui.dock_panel("Console", "terminal", { side = "bottom", open = open }, console)
end)
```

**Bloom, effects and animation**

```lua
ui.bloom(0.7)                                  -- accent colors glow, text stays sharp
ui.page_motion("up")                           -- cards enter one by one
if ui.button("Buy") then ui.burst("confetti") end  -- confetti sparks ring
ui.effect("shine")                             -- on the previous item: glow edge shine pulse ripple breathe neon rainbow chase rings
                                               -- sparkle orbit dash corners scan embers bubbles electric spotlight burst
ui.text_effect("New season", "shimmer", 22)    -- shimmer wave rainbow type gradient

local width = ui.animate("width", open and 240 or 60, 0.3, "in_out")
local scale = ui.spring("scale", hovered and 1.1 or 1)
```

There are also menus (`ui.menu`), drag and drop (`ui.drag_source`, `ui.drop_target`), lists that only draw visible rows (`ui.list`) and shader backgrounds of your own (`ui.register_effect`).

**Codes, prices, chats and games**

```lua
view = ui.segmented("View", view, { "Day", "Week", "Month" })
code = ui.pin("Code", code, 6)
secret = ui.password("New password", secret)                -- with an eye, and how good it is
if ui.hold("Hold to delete", "trash") then erase() end
if ui.price("Pro", "$20", { "5 people", "More icons" }, "a month", "Take it") then buy() end
ui.bubble("Are you coming?", false, "Ada", "10:24")         -- true: a bubble of yours
ui.qr("Scan me", "https://example.com")
ui.health("Health", 72)
item = ui.slots("Bag", { "sword", "", "heart" }, item, { 1, 0, 5 })
ui.radar("Skills", { { "Speed", 3 }, { "Power", 5 }, { "Luck", 2 } })
```

![New controls](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/more.png)

Also `ui.clock`, `ui.calendar`, `ui.joystick`, `ui.countdown`, `ui.ticker`, `ui.activity`, `ui.faq`, `ui.equalizer` and `ui.levels`.

**Music and sounds without files**

```lua
ui.soundtrack("lofi", 0.4)       -- 43 of them, see ui.soundtracks(). "" is silence
ui.sound_pack("glass")           -- other sounds for all controls
ui.play("coin")                  -- 61 are built in, see ui.sounds()
```

**Presets, animations and pages**

```lua
local form = ui.Form.parse("account", ui.preset("Create an account"))

form:play("bye")                                    -- an animation you made in MeGUI Hub
if form:event("home/start") then begin() end        -- a project: the control "start" on the page "home"
```

**New in 1.14**

```lua
tickets = ui.stepper("Tickets", tickets, 1, 9)      -- also like, swatches, compass, battery, wheel, carousel, trend, quote, code_box
turn = ui.model("Shape", "knot", turn)              -- 3D, turned with the mouse
ui.mask("heart", function() ui.text("Hi") end)      -- cut to a shape, or faded out at its sides
listens = ui.microphone_button("Microphone", listens) -- nothing listens before that. Nothing is stored or sent
if ui.voice("You") then ui.muted("speaks") end      -- shows who speaks. Give it a level for other people
ui.bloom_preset("neon"); ui.glass_preset("frosted")
```

There are 316 themes, 182 backgrounds and 200 presets: 119 whole forms and 81 blocks to insert into your own.

**Charts, nodes, commands and undo**

![Node editor](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/nodes.png)

```lua
ui.undo_keys()                                           -- Ctrl+Z and Ctrl+Y for every control
ui.palette("Type a command", function()                  -- opens with Ctrl+K
  if ui.command("Save", "save", "Ctrl+S") then save() end
end)

ui.chart("sales", function()                             -- drag to pan, wheel to zoom
  ui.axis_x("Day")
  ui.series("area", "Visits", visits)                    -- line, area, bars, scatter
end)
ui.donut("traffic", { { "Search", 46 }, { "Direct", 28 } })

local from, to = ui.nodes("graph", function()
  for _, n in ipairs(nodes) do
    n.x, n.y, n.deleted = ui.node(n.id, n.name, "layers", n.x, n.y, function()
      ui.node_input(n.id * 10, "In")
      n.amount = ui.slider("Amount", n.amount, 0, 1)     -- any control
      ui.node_output(n.id * 10 + 1, "Out")
    end)
  end
  for i, l in ipairs(links) do ui.node_link(i, l.from, l.to) end
end)
if from then links[#links + 1] = { from = from, to = to } end
```

Also new: `canvas`, `curve`, `timeline`, `heatmap`, `cell_control`, `multi_select`, `date`, `knob`, `vector`, `input_suggest`, `submenu`, `markdown`, `inspector` and `theme_editor`.

**Save and restore every control**

```lua
ui.save_state("settings.state")
ui.load_state("settings.state")
```

A control takes its saved value the next time it is shown. Passwords are never saved.

## Good to know

- Keyboard and gamepad: Tab, the arrow keys or the D-pad move, Space, Enter or A activate, Esc or B goes back. `no_gamepad = true` in `ui.run` turns the gamepad off.
- Autocomplete: add the `library` folder to `Lua.workspace.library` in the Lua language server.
- An error in your code closes the window and shows the file and line.
- `ui.test` runs the UI without a window, for tests. See `tests/tests.lua`.
- Slider formats use C style, such as `"%.0f%%"`.
- Drag a panel or floating window over the edge of the app and it becomes a desktop window of its own. It can hold tabs and splits, just like the app. Drop it inside the app to bring it back. A panel with `side = "outside"` starts as one, `side = "below"` after it puts the next panel under it in the same window, and `single_window = true` in `ui.run` turns this off. On Wayland everything stays inside.

## License

MIT. The Inter font is under the SIL Open Font License, stb_truetype is public domain, and Lua is MIT.
