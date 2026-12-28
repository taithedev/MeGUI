--!nonstrict
-- MeGUI for Roblox Studio: puts the library into a game, and turns forms of the MeGUI Creator, presets and ready screens into scripts.
-- It only changes the game when you press a button, and every change can be undone with Ctrl+Z.
local ChangeHistoryService = game:GetService("ChangeHistoryService")
local ReplicatedStorage = game:GetService("ReplicatedStorage")
local Selection = game:GetService("Selection")
local StarterPlayer = game:GetService("StarterPlayer")

local MeGUI = require(script.MeGUI)
local Presets = require(script.MeGUIPresets)
local Code = require(script.Code)
local Screens = require(script.Screens)

local toolbar = plugin:CreateToolbar("MeGUI")
local button = toolbar:CreateButton("MeGUI", "Forms, presets and ready screens", "")
button.ClickableWhenViewportHidden = true
local widget = plugin:CreateDockWidgetPluginGui("MeGUI", DockWidgetPluginGuiInfo.new(Enum.InitialDockState.Right, false, false, 480, 560, 420, 320))
widget.Title = "MeGUI"
widget.Name = "MeGUI"
button.Click:Connect(function()
	widget.Enabled = not widget.Enabled
end)
widget:GetPropertyChangedSignal("Enabled"):Connect(function()
	button:SetActive(widget.Enabled)
end)

local frame = Instance.new("Frame")
frame.Size = UDim2.fromScale(1, 1)
frame.BackgroundTransparency = 1
frame.Parent = widget

local window, preview
local function say(title: string, text: string?, level: string?)
	window:notify({ title = title, text = text, level = level or "success" })
end
-- Runs a change so that one Ctrl+Z takes all of it back.
local function change(name: string, fn: () -> ()): boolean
	local recording = ChangeHistoryService:TryBeginRecording("MeGUI " .. name)
	if not recording then
		say("Studio is busy", "Stop the game or finish the other change first.", "warning")
		return false
	end
	local ok, problem = pcall(fn)
	ChangeHistoryService:FinishRecording(recording, if ok then Enum.FinishRecordingOperation.Commit else Enum.FinishRecordingOperation.Cancel)
	if not ok then
		say("That did not work", tostring(problem), "error")
	end
	return ok
end
-- Puts a module in ReplicatedStorage unless it is there. What is there stays as it is.
local function need(name: string): boolean
	if ReplicatedStorage:FindFirstChild(name) then
		return false
	end
	script:FindFirstChild(name):Clone().Parent = ReplicatedStorage
	return true
end
local function addScript(name: string, source: string)
	local place = StarterPlayer:FindFirstChildOfClass("StarterPlayerScripts") or StarterPlayer
	local made = Instance.new("LocalScript")
	made.Name = name
	made.Source = source
	made.Parent = place
	Selection:Set({ made })
	return made
end
local function insert(name: string, text: string)
	local source, problem = Code(MeGUI, text)
	if not source then
		say("This is not a form", problem, "error")
		return
	end
	if change("form", function()
		need("MeGUI")
		addScript(name, source)
	end) then
		say("Made a LocalScript", "It is in StarterPlayerScripts. Press Play to see it.")
	end
end
local function show(text: string)
	if preview then
		preview:destroy()
		preview = nil
	end
	local read = MeGUI.read(text)
	if not read.pages then
		say("This is not a form", read.problem, "error")
		return
	end
	local ok, result = pcall(if read.project then MeGUI.project else MeGUI.form, text, { parent = frame, openButton = false })
	if ok then
		preview = result.window
		preview.openChanged:connect(function(open)
			if not open and preview then
				local old = preview
				preview = nil
				old:destroy()
			end
		end)
	else
		say("It can't be shown", tostring(result), "error")
	end
end

window = MeGUI.window({
	title = "MeGUI",
	subtitle = "Version " .. MeGUI.version,
	icon = "planet",
	theme = "graphite",
	parent = frame,
	size = Vector2.new(4000, 4000), -- as big as the panel
	resize = false,
	openButton = false,
})
window.openChanged:connect(function(open)
	if not open then -- the X closes the panel, and it opens again as it was
		widget.Enabled = false
		task.defer(function()
			window:setOpen(true)
		end)
	end
end)

-- Forms
local forms = window:page("Forms", "layout")
local paste = forms:card("From the Creator", "clipboard", { full = true })
paste:text("Draw a form or a whole project in the MeGUI Creator, copy the text of its .megui file and put it here.")
local box = paste:textArea("Text of the file", { height = 160 })
local row = paste:row()
row:button("Show it", { icon = "eye", activated = function()
	show(box.value)
end })
row:button("Make a script", { icon = "plus", style = "accent", activated = function()
	insert("MeGUIForm", box.value)
end })

-- Presets
local presets = window:page("Presets", "grid")
local pick = presets:card("200 presets", "grid", { full = true })
local groups = Presets.groups()
local list, hint, chosen
local function fill(group: string)
	local names = {}
	for i, preset in Presets.list(group) do
		names[i] = preset.name
	end
	list:setItems(names)
	list:set(names[1])
end
pick:dropdown("Group", { items = groups, value = groups[1], changed = fill })
list = pick:listBox("Preset", { items = { "" }, height = 200, changed = function(name)
	chosen = if name and name ~= "" then Presets.get(name) else nil
	if hint then
		hint:setText(if chosen then chosen.hint .. (if chosen.form then "" else ". A block, to put into a form or a card") else "")
	end
end })
hint = pick:text("")
fill(groups[1])
local presetRow = pick:row()
presetRow:button("Show it", { icon = "eye", activated = function()
	if chosen then
		show(chosen.text)
	end
end })
presetRow:button("Make a script", { icon = "plus", style = "accent", activated = function()
	if chosen then
		insert((string.gsub(chosen.name, "[^%w]", "")), chosen.text)
	end
end })

-- Screens
local screens = window:page("Screens", "gamepad")
for _, screen in Screens do
	local card = screens:card(screen.name, screen.icon)
	card:text(screen.text)
	card:button("Make a script", { icon = "plus", activated = function()
		if change("screen", function()
			need("MeGUI")
			need("MeGUIKit")
			addScript(string.gsub(screen.name, "%s", "") .. "Screen", screen.source)
		end) then
			say("Made a LocalScript", "It is in StarterPlayerScripts. What costs or gives something belongs on your server.")
		end
	end })
end

-- Library
local library = window:page("Library", "box"):card("Put into the game", "box", { full = true })
library:text("The modules go into ReplicatedStorage. One that is already there is not touched: delete it first to get a newer version.")
for _, entry in { { "MeGUI", "The library" }, { "MeGUIKit", "Ready screens for games" }, { "MeGUIPresets", "200 forms and blocks" } } do
	library:button(`{entry[1]}: {entry[2]}`, { icon = "plus", activated = function()
		local added
		if change("library", function()
			added = need(entry[1])
		end) then
			say(if added then `{entry[1]} is in ReplicatedStorage` else `{entry[1]} is already there`, nil, if added then "success" else "info")
		end
	end })
end

plugin.Unloading:Connect(function()
	window:destroy()
end)
