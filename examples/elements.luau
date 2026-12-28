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

-- More
local more = window:page("More", "sparkles")
local picks = more:card("Choices", "star")
picks:tile("Night mode", { icon = "moon", description = "Until morning", value = true })
picks:chips("Filters", { items = { "Glow", "Fog", "Rain", "Snow" }, value = { "Glow", "Rain" } })
picks:rating("Rating", { value = 4 })
picks:date("Date", { value = "2026-12-31" })
picks:iconPicker("Icon", { value = "star" })
local dials = more:card("Dials", "gauge"):row()
dials:knob("Gain", { max = 10, value = 6 })
dials:knob("Pan", { min = -50, max = 50, value = -10 })
more:card("List", "list"):listBox("Servers", { items = { "Harbor", "Old forest", "Snow peak" }, value = "Harbor", icon = "globe", height = 110 })
more:card("Donut", "chart"):donut("Time", { items = { { "Building", 6 }, { "Trading", 3 }, { "Quests", 2 } }, height = 130 })
local words = more:card("Text", "edit", { full = true })
words:markdown("# Markdown\n**Bold**, *italic*, `code` and\n- lists")
words:textArea("Notes", { height = 100, placeholder = "Several lines" })
words:input("Password", { password = true, placeholder = "Shown as dots" })
words:button("Open a window made with the designer", {
	style = "accent",
	icon = "layout",
	activated = function()
		local form
		form = MeGUI.form([=[
megui form 1
form title="Sign in" size=320,170
input user at=0,0 size=320,0 text=Name hint="Your name" anchor=left,top,right
toggle remember at=0,72 size=320,0 text="Remember me" value=true anchor=left,top,right
button ok at=0,120 size=320,34 text="Sign in" icon=check style=accent anchor=left,right,bottom
]=])
		form:on("ok", function()
			window:notify({ title = "Hello", text = form:get("user"), level = "success" })
			form.window:destroy()
		end)
	end,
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

-- New
local fresh = window:page("New", "sparkles"):badge("1.13")
local play = fresh:card("For games", "gamepad")
local life = play:health("Health", { icon = "heart", value = 80 })
play:slots("Backpack", { columns = 5, value = 1, items = { "heart", { icon = "gem", count = 12 }, "key", "", "crown", "zap", "", "", "", "" } })
play:hold("Hold to take damage", {
	seconds = 0.6,
	icon = "zap",
	activated = function()
		life:set(life.value - 15)
	end,
})
play:joystick("Move", { size = 110 })
fresh:card("Skills", "chart"):radar("Skills", { max = 100, items = { { "Speed", 80 }, { "Power", 55 }, { "Luck", 35 }, { "Mind", 90 }, { "Craft", 65 } } })
local pick = fresh:card("Choose", "check")
pick:segmented("View", { items = { "Day", "Week", "Month" }, value = "Week" })
pick:clock("Alarm", { value = "07:30" })
pick:pin("Code", { digits = 4 })
pick:equalizer("Tone", { items = { "Low", "Mid", "High", "Air" }, value = { 4, 0, -3, 6 } })
local story = fresh:card("Tell", "chat")
story:textEffect("New in 1.13", { effect = "rainbow" })
story:bubble("Is the harbor open?", { name = "Rowan", time = "9:41" })
story:bubble("It is, come over!", { mine = true })
story:activity("Quest", { items = { { "Find the key", "In the old tower" }, { "Open the gate" }, { "Talk to Sage" } }, value = 2 })
story:faq("Help", { items = { { "How do I save?", "It happens on its own." }, { "Can I trade?", "At the harbor, from level 5." } } })
local offer = fresh:card("Offer", "gift")
offer:countdown("Ends in", { value = 90000 })
offer:price("Season pass", { price = "450", per = "coins", badge = "Popular", items = { "40 rewards", "A new hat each week", "- A pet" }, button = "Take it" })
fresh:card("Scan", "grid"):qr("", { value = "https://www.roblox.com", size = 130 })
fresh:card("Sparks", "sparkles"):particles({ amount = 60, height = 130, fall = 160, way = 270, spread = 70, color = Color3.fromRGB(255, 214, 90), color2 = Color3.fromRGB(255, 90, 60) })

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
