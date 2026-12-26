-- Running the script again replaces the window.
if not game:IsLoaded() then
	game.Loaded:Wait()
end
local playerGui = game:GetService("Players").LocalPlayer:WaitForChild("PlayerGui")
for _, name in { "MeGUI", "MeGUILoading" } do
	local old = playerGui:FindFirstChild(name)
	if old then
		old:Destroy()
	end
end

local loading = MeGUI.loading({ title = "MeGUI", status = "Loading", icon = "planet" })
for i, status in { "Themes", "Icons", "Ready" } do
	loading:set(i / 3, status)
	task.wait(0.3)
end

local window = MeGUI.window({
	title = "MeGUI",
	subtitle = "All elements",
	icon = "planet",
	theme = "ocean",
	effect = "aurora",
	toggleKey = Enum.KeyCode.M,
	openButton = true,
	profile = { name = "Avery", detail = "Example profile" },
	footer = "Press M to hide or show",
})
loading:finish()

-- Controls
window:group("Elements")
local controls = window:page("Controls", "sliders")
local switches = controls:card("Switches", "check")
switches:toggle("Toggle", { value = true, tooltip = "This is a tooltip" })
switches:toggle("Toggle with options", { value = true, description = "Click the gear" }):settings(function(group)
	group:slider("Strength", { max = 1, value = 0.4 })
	group:color("Tint", { value = Color3.fromRGB(255, 214, 150) })
end)
switches:checkbox("Checkbox", { value = true })
switches:toggle("Not enabled", { enabled = false })
switches:radio("Radio", { items = { "First", "Second", "Third" }, value = "Second" })

local numbers = controls:card("Numbers", "sliders")
numbers:slider("Slider", { max = 100, step = 1, value = 60, format = "%d%%" })
numbers:slider("Decimals", { max = 1, value = 0.35 })
numbers:range("Range", { max = 50, step = 1, value = { 12, 36 } })
numbers:number("Number", { min = 0, max = 10, value = 3 })

local choices = controls:card("Choices", "list")
choices:dropdown("Dropdown", { items = { "One", "Two", "Three" } })
choices:multiDropdown("Pick many", { items = { "Red", "Green", "Blue" }, value = { "Red", "Blue" } })
choices:color("Color", { value = Color3.fromRGB(92, 170, 255) })

local typing = controls:card("Text and keys", "keyboard")
typing:input("Text", { placeholder = "Type here" })
typing:keybind("Key", {
	value = Enum.KeyCode.N,
	pressed = function()
		window:notify({ title = "Key pressed" })
	end,
})

local group = controls:card("A card with a switch", "lock", { toggle = true })
group:slider("Inside", { max = 10, step = 1, value = 4 })

-- Tabs, buttons and messages
local feedback = window:page("Feedback", "bell"):badge("New")
local buttons = feedback:tab("Buttons"):card("Buttons", "play", { full = true })
for _, style in { "accent", "default", "ghost", "danger" } do
	buttons:button(style, { style = style, icon = "star" })
end
local messages = feedback:tab("Messages"):card("Messages", "bell", { full = true })
for _, level in { "info", "success", "warning", "error" } do
	messages:button("Show " .. level, function()
		window:notify({ title = "Title", text = "This is a message.", level = level })
	end)
end
messages:button("Dialog", {
	style = "accent",
	activated = function()
		window:modal({ title = "A dialog", text = "Every button closes it.", buttons = { { "Cancel" }, { "OK", style = "accent" } } })
	end,
})
local status = feedback:tab("Status"):card("Status", "info", { full = true })
status:heading("Heading")
status:text("Plain text that wraps when it is longer than the card.")
status:separator()
status:badge("Badge", { value = "Ready", level = "success" })
local progress = status:progress("Progress", { value = 0.2 })

-- Data
local data = window:page("Data", "chart")
local tiles = data:row()
tiles:stat("Players", { value = "128", change = "+12%", history = { 40, 52, 48, 66, 90, 128 } })
tiles:stat("Ping", { value = "48 ms", change = "Good", history = { 60, 52, 55, 49, 48 } })
local line = data:card("Line chart", "chart"):lineChart("Line", { value = { 22, 30, 28, 41, 52, 47, 60, 72 } })
data:card("Bar chart", "layers"):barChart("Bars", { labels = { "A", "B", "C", "D" }, value = { 42, 18, 27, 33 } })
local gauges = data:card("Gauges", "cpu", { full = true }):row()
gauges:gauge("Memory", { value = 0.62 })
gauges:gauge("Network", { value = 0.34 })
data:card("Table", "list", { full = true }):table("Table", {
	columns = { "Name", "Level", "Status" },
	rows = {
		{ "Avery", 24, { text = "Online", level = "success" } },
		{ "Rowan", 31, { text = "Away", level = "warning" } },
		{ "Sage", 12, { text = "Offline", level = "info" } },
	},
})

-- Code
local code = window:page("Code", "code")
code:card("Editor", "terminal", { full = true }):code("Editor", {
	height = 190,
	value = "-- Colors only, nothing here runs\nlocal name = \"MeGUI\"\n\nfor i = 1, 3 do\n    print(name, i)\nend",
})
local log = code:card("Log", "list", { full = true }):log("Log", { height = 120 })
log:add("info", "Window created")
log:add("success", "Every element loaded")
log:add("warning", "An example warning")

-- Look
window:group("Window")
local look = window:page("Look", "palette"):card("Look", "palette", { full = true })
look:dropdown("Theme", {
	items = MeGUI.themes,
	value = "ocean",
	changed = function(name)
		window:setTheme(name)
	end,
})
look:color("Accent", {
	value = window.theme.accent,
	changed = function(color)
		window:setAccent(color)
	end,
})
look:dropdown("Window effect", {
	items = MeGUI.effects,
	value = "aurora",
	changed = function(name)
		window:setEffect(name)
	end,
})
look:dropdown("Background", {
	items = MeGUI.effects,
	value = "none",
	changed = function(name)
		window:setBackground(name)
	end,
})

window:notify({ title = "MeGUI is ready", text = "Press M to hide or show it.", level = "success" })
while window.gui.Parent do
	task.wait(1)
	line:push(math.random(30, 95), 20)
	progress:set((progress.value + 0.1) % 1.05)
end
