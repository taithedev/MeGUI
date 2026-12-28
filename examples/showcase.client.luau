--!nonstrict
-- Every control, on four pages. Press M to hide and show the window.
local MeGUI = require(game:GetService("ReplicatedStorage"):WaitForChild("MeGUI"))

local loading = MeGUI.loading({ title = "MeGUI", status = "Loading the world", theme = "ocean" })
for i, status in { "Loading the world", "Placing trees", "Almost ready" } do
	loading:set(i / 3, status)
	task.wait(0.4)
end

local window = MeGUI.window({
	title = "Skyhaven",
	subtitle = "Game settings",
	icon = "planet",
	theme = "ocean",
	toggleKey = Enum.KeyCode.M,
	effect = "aurora",
	background = "stars",
	profile = { name = "Avery", detail = "Level 24" },
	footer = "MeGUI " .. MeGUI.version .. "   |   M to close",
})
loading:finish()

-- Game
window:group("Play")
local game_ = window:page("Game", "gamepad")
local graphics = game_:tab("Graphics")
local view = graphics:card("View", "eye")
view:slider("Field of view", { min = 40, max = 110, step = 1, value = 78 })
view:slider("Render distance", { min = 1, max = 32, step = 1, value = 18, format = "%d chunks" })
view:toggle("Motion blur", { value = false })
view:toggle("Bloom", { value = true, tooltip = "Soft light around bright things" }):settings(function(group)
	group:slider("Strength", { max = 1, value = 0.4 })
	group:color("Tint", { value = Color3.fromRGB(255, 214, 150) })
end)
local weather = graphics:card("Weather", "snowflake", { toggle = true })
weather:dropdown("Season", { items = { "Spring", "Summer", "Autumn", "Winter" }, value = "Winter" })
weather:range("Temperature", { min = -20, max = 40, step = 1, value = { -6, 8 } })
weather:color("Sky", { value = Color3.fromRGB(92, 170, 255) })
local interface = graphics:card("Interface", "layers")
interface:multiDropdown("Show", { items = { "Map", "Compass", "Quests", "Chat" }, value = { "Map", "Quests" } })
interface:checkbox("Show tips", { value = true })
interface:number("Text size", { min = 10, max = 24, value = 14 })
local mood = graphics:card("Mood", "palette")
mood:tile("Night mode", { icon = "moon", description = "Until morning", value = true })
mood:chips("Filters", { items = { "Glow", "Fog", "Rain" }, value = { "Glow" } })
mood:rating("Your rating", { value = 4 })
mood:date("Next event", { value = "2026-12-31" })

local controls = game_:tab("Controls")
local keys = controls:card("Keys", "keyboard")
keys:keybind("Open map", {
	value = Enum.KeyCode.N,
	pressed = function()
		window:notify({ title = "Map", text = "You pressed the map key." })
	end,
})
keys:keybind("Sprint", { value = Enum.KeyCode.LeftShift })
controls:card("Camera", "camera"):radio("Mode", { items = { "Follow", "Free", "Fixed" }, value = "Follow" })

-- World
local world = window:page("World", "globe")
local tiles = world:row()
tiles:stat("Players", { value = "128", change = "+12%", history = { 40, 52, 48, 66, 71, 90, 104, 128 } })
tiles:stat("Quests done", { value = "3,482", change = "+4%", history = { 12, 15, 14, 18, 22, 21, 25 } })
tiles:stat("Server", { value = "58 fps", change = "Steady", level = "info", history = { 60, 59, 60, 58, 57, 59, 58 } })
local traffic = world:card("Visitors", "chart", { full = true }):lineChart("Visitors", { value = { 22, 30, 28, 41, 52, 47, 60, 72, 68, 80 } })
world:card("Biomes", "sun"):barChart("Biomes", { labels = { "Forest", "Desert", "Snow", "Ocean" }, value = { 42, 18, 27, 33 } })
local health = world:card("Load", "cpu"):row()
health:gauge("Memory", { value = 0.62 })
health:gauge("Network", { value = 0.34 })
world:card("Players", "users", { full = true }):table("Players", {
	columns = { "Name", "Level", "Place", "Status" },
	rows = {
		{ "Avery", 24, "Harbor", { text = "Online", level = "success" } },
		{ "Rowan", 31, "Old forest", { text = "Away", level = "warning" } },
		{ "Sage", 12, "Harbor", { text = "Offline", level = "info" } },
	},
})

-- Scripts
window:group("Create")
local studio = window:page("Scripts", "code"):badge("New")
studio:card("Welcome.luau", "terminal", { full = true }):code("Editor", {
	height = 220,
	value = [[
-- Greets every player who joins
local Players = game:GetService("Players")

Players.PlayerAdded:Connect(function(player)
    local visits = 1
    print("Welcome", player.Name, visits)
end)
]],
})
local output = studio:card("Output", "list", { full = true }):log("Output", { height = 120 })
output:add("info", "Loaded 14 modules")
output:add("success", "World ready")
output:add("warning", "Two parts have no collision")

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
local look = window:page("Look", "palette")
local theme = look:card("Theme", "palette")
theme:look() -- one line, and players can make it theirs
theme:dropdown("Background", {
	items = MeGUI.effects,
	value = "stars",
	changed = function(name)
		window:setBackground(name)
	end,
})
local actions = look:card("Actions", "bell")
actions:input("Your name", { placeholder = "Type a name", maxLength = 20 })
actions:progress("Download", { value = 0.7 })
actions:badge("Build", { value = "Ready", level = "success" })
actions:separator()
local buttons = actions:row()
buttons:button("Notify", {
	style = "accent",
	icon = "bell",
	activated = function()
		window:notify({ title = "Saved", text = "Your changes are stored.", level = "success" })
	end,
})
buttons:button("Delete", {
	style = "danger",
	icon = "trash",
	activated = function()
		window:modal({
			title = "Delete this world?",
			text = "You can't undo this.",
			buttons = { { "Cancel" }, { "Delete", style = "danger" } },
		})
	end,
})

while window.gui.Parent do
	task.wait(1)
	traffic:push(math.random(50, 95), 24)
end
