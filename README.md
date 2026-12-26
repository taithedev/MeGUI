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
- **With Rojo:** clone this branch and point your project at `src`:

```json
"ReplicatedStorage": { "MeGUI": { "$path": "MeGUI/src" } }
```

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
	theme = "violet",        -- ocean violet rose frost crimson eclipse lunar emerald graphite light
	sidebar = "full",        -- full, stacked or icons
	effect = "aurora",       -- inside the window
	background = "stars",    -- covers the game: none aurora silk eclipse stars particles snow lights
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
| `setEffect(name)`, `setBackground(name)` | Animated effects |
| `notify({ title, text, level, duration })` | `level` is info, success, warning or error |
| `modal({ title, text, build, buttons })` | A dialog |
| `save()`, `load(data)` | Every value as a plain table |
| `showPage(name)`, `setFooter(text)`, `destroy()` | |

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
card:row():button("Left")                    -- a row shares one line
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
- To run the tests in Studio, open the showcase place and run `require(game.ReplicatedStorage.MeGUITests)()` in the command bar.

For desktop Lua, use the [`lua` branch](https://github.com/taithedev/MeGUI/tree/lua).

## License

MIT
