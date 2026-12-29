# MeGUI for Roblox (Luau)

Menus and settings screens for Roblox that look finished without styling work. Written in Luau, with no image uploads and no dependencies.

```lua
local MeGUI = require(game.ReplicatedStorage.MeGUI)

local window = MeGUI.window({ title = "Hello", theme = "ocean", toggleKey = Enum.KeyCode.M })
local card = window:page("Settings", "settings"):card("Camera", "camera")

card:slider("Field of view", {
	min = 40, max = 100, step = 1, value = 70,
	changed = function(value)
		workspace.CurrentCamera.FieldOfView = value
	end,
})
```

You create the window once, from a LocalScript. The desktop versions of MeGUI redraw every frame instead; on Roblox that would be slow and would not feel native.

## Add it to your game

- **Without tools:** download [`MeGUI.rbxm`](MeGUI.rbxm), then in Studio right-click `ReplicatedStorage`, choose **Insert from File** and pick it.
- **With Wally:** the manifest is here as `taithedev/megui`. It is not in the Wally registry yet, so use one of the other two ways until then.
- **With Rojo:** clone this branch and point your project at `src`:

```json
"ReplicatedStorage": { "MeGUI": { "$path": "MeGUI/src" } }
```

There are three more packages, and none of them is needed for the library:

| File | What it is |
|---|---|
| [`MeGUI-Kit.rbxm`](packages/MeGUI-Kit.rbxm) | [Ready screens for games](#ready-screens): menu, shop, inventory, settings, dialogue, quests and more |
| [`MeGUI-Presets.rbxm`](packages/MeGUI-Presets.rbxm) | [200 forms and blocks](#presets) |
| [`MeGUI-Plugin.rbxm`](packages/MeGUI-Plugin.rbxm) | [A plugin for Studio](#the-studio-plugin) that puts all of this into a game with a click |

To try every control, build the showcase place and press Play:

```sh
rojo build showcase.project.json -o showcase.rbxlx
```

## Window

```lua
local window = MeGUI.window({
	title = "Skyhaven",
	subtitle = "Game settings",
	icon = "planet",
	theme = "violet",        -- ocean violet rose frost crimson eclipse lunar emerald graphite light nord dracula ... see MeGUI.themes
	sidebar = "full",        -- full, stacked or icons
	effect = "aurora",       -- inside the window
	background = "stars",    -- covers the game: 150 to choose from, see MeGUI.effects
	toggleKey = Enum.KeyCode.M,
	profile = { name = "Avery", detail = "Level 24" },
	footer = "Version 1.0",
})

window:group("Play")                         -- a heading in the sidebar
local page = window:page("Game", "gamepad")
local tab = page:tab("Graphics")             -- optional, a page can also hold cards directly
local card = tab:card("View", "eye", { toggle = true })
```

Players can drag the window, resize it from the corner and search all controls on a page. On small screens the sidebar shrinks to icons and the columns stack.

| Window method | |
|---|---|
| `setOpen(on)`, `isOpen`, `openChanged` | Show and hide |
| `setTheme(name)`, `setAccent(color)` | Cross-fades every color |
| `look()`, `setLook(data)` | What the player chose, see below |
| `setEffect(name)`, `setBackground(name)` | Animated effects |
| `setOpacity(opacity)` | How much one sees of the window, from 0 to 1. Also an option |
| `notify({ title, text, level, duration })` | `level` is info, success, warning or error |
| `modal({ title, text, build, buttons })` | A dialog |
| `save()`, `load(data)` | Every value as a plain table |
| `dock(place)` | Puts it at an edge or in a corner of the screen: `"bottom"`, `"top left"`, `"center"` ... |
| `body()` | For a window made with `bare = true`: one place for controls, without a sidebar |
| `showPage(name)`, `setFooter(text)`, `destroy()` | |

## Let players change the look

`card:look()` adds controls for the theme and the colors to any card. What a player picks lies on top of your theme and stays there, also when you call `setTheme` later. Text and fields follow the chosen colors, so everything can still be read.

```lua
page:card("Look", "palette"):look()                              -- everything
page:card("Look", "palette"):look({ parts = { "accent" } })      -- only some: theme, accent, window, card, text
page:card("Look", "palette"):look({ themes = { "ocean", "nord" } })
```

`window:save()` and `window:load(data)` carry it along with the other values. `window:setLook(nil)` goes back to your own look.

There are 54 themes, such as ocean, violet, rose, nord, dracula, gruvbox, catppuccin, tokyo, midnight, sakura, paper, cyber and contrast. `MeGUI.themes` lists them all.

## In the 3D world

```lua
local sign = MeGUI.surface(workspace.Shop.Sign, { face = Enum.NormalId.Front, pixelsPerStud = 50 })
MeGUI.form(text, { parent = sign })

local over = MeGUI.billboard(character.Head, { size = Vector2.new(240, 80) })
MeGUI.form(nameTag, { parent = over })
```

`surface` is a side of a part, `billboard` floats over it and looks at the player. Use them from a LocalScript.

## Forms and MeGUI Hub

You can draw a window instead of writing it. In MeGUI Hub you drag controls onto a form, set their properties and save. It is part of the [desktop version](https://github.com/taithedev/MeGUI/tree/cpp). Draw your form, and choose **Luau** on its Code tab. It gives you a finished LocalScript:

```lua
local MeGUI = require(game:GetService("ReplicatedStorage"):WaitForChild("MeGUI"))

local form = MeGUI.form([=[
megui form 1
form title="Sign in" size=320,170
input user at=0,0 size=320,0 text=Name anchor=left,top,right
toggle remember at=0,72 size=320,0 text="Remember me" value=true anchor=left,top,right
button ok at=0,120 size=320,34 text="Sign in" style=accent anchor=left,right,bottom
]=])

form:on("ok", function()
	print(form:get("user"), form:get("remember"))
end)
```

The same file also opens in the C++, Rust, C#, Python, JavaScript, Java, Lua and Unity versions of MeGUI. Edges stay attached the way you anchored them when a player resizes the window.

| Form method | |
|---|---|
| `on(name, fn)` | Runs `fn(value)` when the player changes or presses that control |
| `get(name)`, `set(name, value)`, `values()` | The value, or all of them by name |
| `setText(name, text)`, `setVisible(name, on)`, `setEnabled(name, on)` | |
| `setOpacity(name, opacity)` | From 0 to 1 |
| `control(name)`, `window` | The control and the window, with everything they can do |
| `play(name)`, `stop(name)`, `seek(name, seconds)`, `playing(name)`, `animations()` | The animations you made in MeGUI Hub |
| `open()`, `close()` | |

The colors, corners, borders, shadows, opacity and motions you choose in MeGUI Hub work here too, and so do its 20 effects, such as `neon`, `rainbow` or `burst`. They are made of plain frames, so they look a little simpler than on the desktop. A control that fades or comes in with a motion cuts off what an effect draws outside of it.

`card:form(text)` puts a form inside a page you wrote. The second argument of `MeGUI.form` takes the options of a window, such as `toggleKey` or `parent`.

### Projects with several pages

A project of MeGUI Hub holds many pages in one file. `MeGUI.project` opens it in one window. Controls that lead to a page do it on their own, and a control of a page is `"page/control"`:

```lua
local app = MeGUI.project(text)
app:on("home/start", function()
	print(app:get("settings/volume"))
end)
app:go("settings")
app:back()
app.pageChanged:connect(print)
```

`MeGUI.read(text)` tells what is in a form or a project without opening it.

## Ready screens

MeGUIKit has the screens that most games need. Put it beside MeGUI in `ReplicatedStorage`:

```lua
local Kit = require(game.ReplicatedStorage.MeGUIKit)
Kit.theme = "violet"          -- for all of them. Each one also takes theme, accent, effect and background

Kit.shop({
	coins = 120,
	items = { { id = "hat", name = "Hat", price = 50, icon = "crown", text = "A fine hat", group = "Hats" } },
	buy = function(item)
		return remote:InvokeServer(item.id)     -- true, or false and a reason
	end,
})
```

| Screen | |
|---|---|
| `Kit.menu` | The first screen of the game |
| `Kit.shop` | Things to buy, with groups and the coins of the player |
| `Kit.inventory` | Places with items to use, drop and move |
| `Kit.settings` | Sound, camera, keys and look. The volumes work with SoundGroups named `Music` and `Effects` |
| `Kit.dialogue` | Somebody talks, and the player answers |
| `Kit.leaderboard`, `Kit.quests`, `Kit.daily`, `Kit.codes` | The best players, things to do, a reward for each day, and gift codes |
| `Kit.hud` | Health and more in a corner of the screen |
| `Kit.confirm` | Asks something and waits for the answer |
| `Kit.load` | A loading screen with the steps you give it |

The comment above each function in [`init.luau`](packages/kit/init.luau) lists its options. What costs or gives something has to be decided on your server: the functions you pass can ask it and wait.

To keep the settings of the players, start the store in a Script and sync a window in a LocalScript:

```lua
require(game.ReplicatedStorage.MeGUIKit.Server).start()                    -- Script
require(game.ReplicatedStorage.MeGUIKit.Client).sync(settings.window)      -- LocalScript
```

The server checks what it gets and saves at most every 30 seconds. The keys are `User_` and the number of the player. In a place that was never published, settings last until the server closes.

## Presets

```lua
local Presets = require(game.ReplicatedStorage.MeGUIPresets)
local form = MeGUI.form(Presets.text("Create an account"))      -- a whole window
card:form(Presets.text("Save and cancel"))                       -- a block inside a card
for _, preset in Presets.list() do print(preset.group, preset.name, preset.hint) end
```

## The Studio plugin

Insert [`MeGUI-Plugin.rbxm`](packages/MeGUI-Plugin.rbxm) into any place, right-click it and choose **Save as Local Plugin**. It turns the text of MeGUI Hub, a preset or a ready screen into a LocalScript, and puts the modules into the game. It changes nothing until you press a button, and one Ctrl+Z takes a change back.

## Controls

Cards, tabs, pages and dialogs all take the same controls:

```lua
card:toggle("Bloom", { value = true })
card:checkbox("Show tips")
card:radio("Mode", { items = { "Follow", "Free" } })
card:slider("Volume", { min = 0, max = 100, step = 1, value = 60, format = "%d%%" })
card:range("Temperature", { min = -20, max = 40, value = { -6, 8 } })
card:number("Text size", { min = 10, max = 24, value = 14 })
card:dropdown("Season", { items = { "Spring", "Winter" } })
card:multiDropdown("Show", { items = { "Map", "Chat" }, value = { "Map" } })   -- value.Map == true
card:input("Name", { placeholder = "Type a name", maxLength = 20 })
card:keybind("Open map", { value = Enum.KeyCode.N, pressed = openMap })
card:color("Sky", { value = Color3.fromRGB(92, 170, 255) })
card:button("Save", { style = "accent", icon = "save", activated = save })     -- default accent ghost danger
card:text("Some text")  card:heading("Title")  card:separator()  card:badge("Build", { value = "Ready" })
card:progress("Download", { value = 0.7 })  card:gauge("Memory", { value = 0.6 })
card:stat("Players", { value = "128", change = "+12%", history = { 40, 90, 128 } })
card:lineChart("Visitors", { value = {} }):push(12)
card:barChart("Biomes", { labels = { "Forest", "Snow" }, value = { 42, 27 } })
card:table("Players", { columns = { "Name", "Level" }, rows = { { "Avery", 24 } } })
card:log("Output"):add("success", "World ready")
card:code("Script", { value = "print('hi')" })
card:tile("Night mode", { icon = "moon", description = "Until morning" })
card:chips("Filters", { items = { "New", "Friends" }, value = { "New" } })   -- value.New == true
card:rating("Your rating", { max = 5, value = 4 })
card:knob("Gain", { min = 0, max = 10, value = 3 })
card:date("Birthday", { value = "2010-05-17" })
card:listBox("Servers", { items = { "Harbor", "Old forest" }, icon = "globe" })
card:iconPicker("Icon", { value = "star" })
card:textArea("About", { height = 100 })  card:input("Password", { password = true })
card:donut("Time", { items = { { "Building", 6 }, { "Trading", 2 } } })
card:markdown("# Title\n**bold**, *italic*, `code` and\n- lists")  card:spinner("Loading")
card:alert("Update ready", { text = "Join a new server.", level = "info", closable = true })
card:person("Avery", { detail = "Level 24", presence = "online" })  card:avatars("Team", { names = { "Avery", "Kai" }, most = 5 })
card:steps("Quest", { items = { "Find", "Build", "Trade" }, value = 2 })
card:pages("Results", { count = 20 })  card:breadcrumbs("Path", { items = { "Shop", "Hats" }, activated = print })
card:keyCaps("Ctrl+K", { text = "Search" })  card:skeleton({ kind = "person" })
card:empty("Nothing here yet", { text = "What you find shows up here.", icon = "inbox" })
card:fold("More options", { icon = "sliders" }):toggle("Beta")   -- returns a group, .open is its control
card:opacity("Window", { value = 1 })  card:backgroundPicker("Background", { value = "galaxy" })
card:row():button("Left")                    -- a row shares one line
card:segmented("View", { items = { "Day", "Week" }, value = "Day" })
card:hold("Delete everything", { seconds = 1, activated = delete })          -- has to be held
card:pin("Code", { digits = 6 })  card:password("New password")  card:clock("Alarm", { value = "07:30" })
card:calendar("Day", { value = "2026-05-17" })  card:joystick("Move")
card:slots("Backpack", { columns = 5, items = { "heart", { icon = "gem", count = 12 }, "" } })
card:health("Health", { value = 80, max = 100, icon = "heart" })             -- also style = "energy", "shield", "parts"
card:radar("Skills", { max = 100, items = { { "Speed", 80 }, { "Power", 55 }, { "Luck", 35 } } })
card:equalizer("Tone", { items = { "Low", "Mid", "High" } })  card:levels("Music", { sound = workspace.Sound })
card:bubble("Hello!", { name = "Rowan", mine = false })  card:ticker("News that runs along")
card:countdown("Ends in", { value = 90 })  card:textEffect("New", { effect = "rainbow" })
card:activity("Quest", { items = { { "Find the key", "In the tower" }, { "Open the gate" } }, value = 2 })
card:faq("Help", { items = { { "How do I save?", "It happens on its own." } } })
card:price("Season pass", { price = "450", per = "coins", items = { "40 rewards", "- A pet" }, button = "Take it" })
card:qr("", { value = "https://www.roblox.com" })  card:particles({ amount = 60 })
card:image("rbxassetid://...")  card:custom(80)   -- custom returns an empty Frame
```

Every control has:

```lua
control.value
control.changed:connect(function(value) end)   -- returns a function that disconnects
control:set(value)
control:setVisible(false)
control:setEnabled(false)
control:tooltip("Help text")
control:settings(function(group) group:slider("Strength") end)   -- toggles, numbers, keybinds and colors
```

## Save settings

`window:save()` returns strings, numbers, booleans and lists, so it can go through a RemoteEvent into a data store. Check it on the server, because a player can send anything.

```lua
remote:FireServer(window:save())
window:load(savedData)        -- before or after you create the controls
```

A value is stored under its page, card and label. Set `id = "fov"` to keep the value when you rename or move a control, or `save = false` to leave it out.

## Loading screen and icons

MeGUI comes with 913 icons, and `"star+check"` puts a small sign on any of them: plus, minus, x, check, alert, up, down, clock or off. Any of them can also be a path of your own:

```lua
local loading = MeGUI.loading({ title = "Skyhaven", status = "Loading the world" })
loading:set(0.5, "Placing trees")
loading:finish()

MeGUI.registerIcon("bolt", "M13 2L4 14H11L10 22L20 9H13Z")   -- any 24x24 SVG path
print(MeGUI.icons())
```

## Good to know

- If players see text that another player typed, filter it with `TextService` first. MeGUI does not filter.
- Animations stop when the player turned on reduced motion.
- `parent` puts the window in any GuiObject, for example a plugin's `DockWidgetPluginGui` frame.
- `code` is an editor with colors. It does not run anything.
- The backgrounds are built from plain frames, because Roblox has no shaders for a GUI. They have the names and the mood of the ones in the other versions, and look simpler.
- Controls that are new in MeGUI Hub 1.14 have the nearest Roblox control in their place, with the same name: a stepper is a number field, a wheel is a list to choose from. Masks and faded edges are left out.
- Working on a form together, the marketplace and the sounds of MeGUI Hub are features of the desktop version. A form tells you which sound it wants: `form.sound:connect(function(name) end)`.
- 1.14 was tested in Roblox Studio on Windows with the tests of the library, the kit and the presets. All backgrounds and themes, and the plugin inside of Studio, were last looked at with 1.13. The window of Studio was covered during that, so motions and the final look were only checked outside Roblox. The plugin ran with a stand-in for the plugin object. If something looks wrong, please open an issue.
- To run the tests in Studio, open the showcase place and press Play and run `require(game.ReplicatedStorage.MeGUITests)()` and `require(game.ReplicatedStorage.MeGUIKitTests)()` in the command bar.

For desktop Lua, use the [`lua` branch](https://github.com/taithedev/MeGUI/tree/lua).

## License

MIT
