local window = MeGUI.window({
	title = "MeGUI",
	subtitle = "Test",
	icon = "planet",
	theme = "ocean",
	effect = "aurora",
	toggleKey = Enum.KeyCode.M,
	openButton = true,
	footer = "Press M to hide or show",
})

-- Page 1: basic controls
local home = window:page("Home", "home")

local main = home:card("Basics", "star")
main:toggle("Toggle", {
	value = true,
	changed = function(on)
		print("Toggle:", on)
	end,
})
main:checkbox("Checkbox")
main:slider("Walk speed", {
	min = 8,
	max = 50,
	step = 1,
	value = 16,
	changed = function(speed)
		local character = game:GetService("Players").LocalPlayer.Character
		local humanoid = character and character:FindFirstChildOfClass("Humanoid")
		if humanoid then
			humanoid.WalkSpeed = speed
		end
	end,
})
main:slider("Field of view", {
	min = 40,
	max = 110,
	step = 1,
	value = 70,
	changed = function(fov)
		workspace.CurrentCamera.FieldOfView = fov
	end,
})
main:dropdown("Dropdown", { items = { "One", "Two", "Three" } })

local more = home:card("More", "sliders")
more:input("Text", { placeholder = "Type here" })
more:number("Number", { min = 0, max = 10, value = 3 })
more:color("Color", { value = Color3.fromRGB(92, 170, 255) })
more:keybind("Key", {
	value = Enum.KeyCode.N,
	pressed = function()
		window:notify({ title = "Key pressed" })
	end,
})
local buttons = more:row()
buttons:button("Notify", {
	style = "accent",
	icon = "bell",
	activated = function()
		window:notify({ title = "It works", text = "This is a notification.", level = "success" })
	end,
})
buttons:button("Dialog", function()
	window:modal({ title = "A dialog", text = "Every button closes it.", buttons = { { "Cancel" }, { "OK", style = "accent" } } })
end)

-- Page 2: data
local data = window:page("Data", "chart")
local tiles = data:row()
tiles:stat("Players", { value = "12", change = "+2", history = { 4, 6, 5, 8, 9, 12 } })
tiles:stat("Ping", { value = "48 ms", change = "Good", history = { 60, 52, 55, 49, 48 } })
data:card("Line", "chart"):lineChart("Line", { value = { 3, 5, 4, 8, 7, 10 } })
data:card("Bars", "layers"):barChart("Bars", { labels = { "A", "B", "C" }, value = { 4, 9, 6 } })

-- Page 3: look
local look = window:page("Look", "palette"):card("Look", "palette")
look:dropdown("Theme", {
	items = MeGUI.themes,
	value = "ocean",
	changed = function(name)
		window:setTheme(name)
	end,
})
look:dropdown("Effect", {
	items = MeGUI.effects,
	value = "aurora",
	changed = function(name)
		window:setEffect(name)
	end,
})

print("MeGUI test is running")
