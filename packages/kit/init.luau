--!nonstrict
-- MeGUI Kit: finished screens for a game. Each one opens a window and takes functions of yours for what happens.
--
--   local Kit = require(game.ReplicatedStorage.MeGUIKit)
--   Kit.menu({ title = "Skyhaven", items = { { "Play", icon = "play", activated = start } } })
--
-- Every screen returns { window, close } and more. The look is yours: theme, effect, background and accent are options of all of them.
-- What costs or gives something must be decided on the server. The functions you pass may ask it with a RemoteFunction and wait.
local Players = game:GetService("Players")
local ReplicatedStorage = game:GetService("ReplicatedStorage")

local function find()
	for _, place in { script.Parent, ReplicatedStorage, ReplicatedStorage:FindFirstChild("Packages") or false } do
		for _, name in { "MeGUI", "megui" } do
			local module = place and place:FindFirstChild(name)
			if module and module ~= script then
				return require(module)
			end
		end
	end
	error("MeGUIKit: put the MeGUI module beside MeGUIKit, in ReplicatedStorage", 3)
end
local MeGUI = find()

-- theme: used by every screen that names none.
local Kit = { version = "1.14.0", theme = "ocean", MeGUI = MeGUI }

local LOOK = { "theme", "effect", "background", "toggleKey", "parent", "scale", "opacity", "open", "openButton", "font", "boldFont" }
local function open(options, title: string, icon: string, width: number, height: number, more)
	local all = { title = options.title or title, icon = icon, theme = Kit.theme, size = options.size or Vector2.new(width, height), bare = true, search = false, openButton = false }
	for _, key in LOOK do
		if options[key] ~= nil then
			all[key] = options[key]
		end
	end
	for key, value in more or {} do
		all[key] = value
	end
	local window = MeGUI.window(all)
	if options.accent then
		window:setAccent(options.accent)
	end
	return window
end
local function screen(window, more)
	local result = more or {}
	result.window = window
	result.close = function()
		window:destroy()
	end
	return result
end
-- Runs a function that may wait. While it does, busy(true) is set and nobody can press twice.
local function guarded(busy: (boolean) -> ())
	local running = false
	return function(fn, done: ((...any) -> ())?, ...)
		if running or not fn then
			return
		end
		running = true
		busy(true)
		local result = table.pack(pcall(fn, ...))
		running = false
		busy(false)
		if not result[1] then
			warn(`MeGUIKit: {result[2]}`)
			result = { false, false, "Something went wrong. Try again.", n = 3 }
		end
		if done then
			done(table.unpack(result, 2, result.n))
		end
	end
end
local function amount(n: number): string
	local text = tostring(math.floor(n))
	local changed
	repeat
		text, changed = string.gsub(text, "^(-?%d+)(%d%d%d)", "%1,%2")
	until changed == 0
	return text
end

-- The first screen of a game. Items: { { "Play", icon = "play", activated = fn, style = "accent" }, "Text only" }.
-- keep = true leaves the menu open after a press.
function Kit.menu(options)
	local items = options.items or {}
	local window = open(options, "Menu", "gamepad", 380, 150 + #items * 44 + (if options.text then 50 else 0), { titlebar = false, resize = false, background = options.background or "stars" })
	local body = window:body()
	body:textEffect(options.title or "Menu", { effect = options.titleEffect or "gradient", size = 34 }).frame.TextXAlignment = Enum.TextXAlignment.Center
	if options.text then
		body:text(options.text).frame.TextXAlignment = Enum.TextXAlignment.Center
	end
	local result = screen(window, { buttons = {} })
	for i, item in items do
		item = if type(item) == "string" then { item } else item
		result.buttons[item[1]] = body:button(item[1], {
			icon = item.icon,
			style = item.style or (if i == 1 then "accent" else "default"),
			activated = function()
				if not (options.keep or item.keep) then
					window:setOpen(false)
				end
				if item.activated then
					item.activated(result)
				end
			end,
		})
	end
	if options.footer then
		body:text(options.footer, { size = 12, color = "faint" }).frame.TextXAlignment = Enum.TextXAlignment.Center
	end
	return result
end

-- Things to buy. Items: { { id = "hat", name = "Hat", price = 50, icon = "crown", text = "A fine hat", group = "Hats", owned = false } }.
-- buy(item) asks your server and returns true, or false and a reason. For Robux, call MarketplaceService in it.
function Kit.shop(options)
	local window = open(options, "Shop", "shopping-cart", 640, 480)
	local body = window:body()
	local coins = options.coins or 0
	local top = body:row()
	local purse = top:badge("Your " .. (options.currency or "coins"), { value = amount(coins), level = "warning" })
	local groups, seen = { "All" }, {}
	for _, item in options.items do
		if item.group and not seen[item.group] then
			seen[item.group] = true
			table.insert(groups, item.group)
		end
	end
	local entries = {}
	local result = screen(window)
	local function paint()
		for _, entry in entries do
			local item = entry.item
			entry.button:setEnabled(not item.owned and coins >= item.price)
			entry.state:set(if item.owned then "Owned" else `{amount(item.price)}`)
		end
	end
	if #groups > 1 then
		body:segmented("", {
			items = groups,
			save = false,
			changed = function(value)
				for _, entry in entries do
					entry.card.frame.Visible = value == "All" or entry.item.group == value
				end
			end,
		})
	end
	for _, item in options.items do
		local card = body:card(item.name, item.icon or "gift")
		if item.image then
			card:image(item.image, { height = 110 })
		end
		if item.text then
			card:text(item.text)
		end
		local entry = { item = item, card = card }
		entry.state = card:badge("Price", { value = "", level = if item.owned then "success" else "info" })
		local run = guarded(function(busy)
			entry.button:setEnabled(not busy)
		end)
		entry.button = card:button("Buy", {
			icon = "shopping-cart",
			style = "accent",
			activated = function()
				run(options.buy, function(ok, reason)
					if ok then
						item.owned = not item.again -- again = true: it can be bought more than once
						result.setCoins(coins - item.price)
						window:notify({ title = `You have {item.name}`, level = "success" })
					else
						window:notify({ title = "Not bought", text = reason, level = "error" })
						paint()
					end
				end, item)
			end,
		})
		table.insert(entries, entry)
	end
	-- What the player has now. The server knows best, so call it with the server's number.
	function result.setCoins(value: number)
		coins = math.max(0, value)
		purse:set(amount(coins))
		paint()
	end
	function result.setOwned(id, owned: boolean)
		for _, entry in entries do
			if entry.item.id == id then
				entry.item.owned = owned
			end
		end
		paint()
	end
	paint()
	return result
end

-- What a player carries. Items: { { id = 1, name = "Apple", icon = "heart", count = 3, text = "Gives 10 health" } }, false for an empty place.
-- use(item, place) and drop(item, place) may return false to leave everything as it is.
function Kit.inventory(options)
	local places, columns = options.places or 24, options.columns or 6
	local window = open(options, "Inventory", "box", 420, 470)
	local body = window:body()
	local items = {}
	for i = 1, places do
		items[i] = (options.items or {})[i] or false
	end
	local slots, name, text, use, drop
	local function shown()
		local list = {}
		for i, item in items do
			list[i] = if item then { icon = item.icon or "box", count = item.count or 1 } else ""
		end
		return list
	end
	local function paint()
		local item = items[slots.value]
		name:setText(if item then item.name else "Nothing chosen")
		text:setText(if item then item.text or "" else "Choose something to see more.")
		use:setEnabled(item and options.use ~= nil or false)
		drop:setEnabled(item and options.drop ~= nil or false)
	end
	slots = body:slots("", { items = shown(), columns = columns, save = false, changed = function()
		paint()
	end })
	name = body:heading("")
	text = body:text("")
	local row = body:row()
	local result = screen(window)
	local function act(fn)
		local at = slots.value
		local item = items[at]
		if item and fn and fn(item, at) ~= false then
			item.count = (item.count or 1) - 1
			if item.count <= 0 then
				items[at] = false
			end
			slots:setItems(shown())
			paint()
		end
	end
	use = row:button("Use", { icon = "check", style = "accent", activated = function()
		act(options.use)
	end })
	drop = row:button("Drop", { icon = "trash", activated = function()
		act(options.drop)
	end })
	function result.setItems(list)
		for i = 1, places do
			items[i] = list[i] or false
		end
		slots:setItems(shown())
		paint()
	end
	-- Puts something in: on others of its kind, or in the first empty place. Returns false when the bag is full.
	function result.add(item): boolean
		local free
		for i = 1, places do
			local other = items[i]
			if other and item.id ~= nil and other.id == item.id then
				other.count = (other.count or 1) + (item.count or 1)
				slots:setItems(shown())
				paint()
				return true
			elseif not other and not free then
				free = i
			end
		end
		if free then
			items[free] = table.clone(item)
			slots:setItems(shown())
			paint()
		end
		return free ~= nil
	end
	paint()
	return result
end

-- Sound, camera, keys and look. changed(name, value) runs for each change; values() and load(data) are for your data store.
-- Volumes work at once for SoundGroups named Music and Effects in SoundService. extra(page) adds your own controls.
function Kit.settings(options)
	options = options or {}
	local window = open(options, "Settings", "settings", options.width or 700, 480, { bare = false })
	local function tell(name: string)
		return function(value)
			if options.changed then
				options.changed(name, value)
			end
		end
	end
	local sound = window:page("Sound", "volume")
	local mix = sound:card("Volume", "volume", { full = true })
	for _, name in { "Music", "Effects" } do
		mix:slider(name, { id = "kit/" .. name, max = 100, step = 1, value = 70, format = "%d%%", changed = function(value)
			local group = game:GetService("SoundService"):FindFirstChild(name)
			if group and group:IsA("SoundGroup") then
				group.Volume = value / 100
			end
			tell(name)(value)
		end })
	end
	local camera = window:page("Camera", "camera"):card("Camera", "camera", { full = true })
	camera:slider("Field of view", { id = "kit/fov", min = 50, max = 110, step = 1, value = 70, changed = function(value)
		if workspace.CurrentCamera then
			workspace.CurrentCamera.FieldOfView = value
		end
		tell("Field of view")(value)
	end })
	if options.keys then
		local keys = window:page("Keys", "keyboard"):card("Keys", "keyboard", { full = true })
		for name, key in options.keys do
			keys:keybind(name, { id = "kit/key/" .. name, value = key, changed = tell(name) })
		end
	end
	window:page("Look", "palette"):card("Look", "palette", { full = true }):look()
	if options.extra then
		options.extra(window)
	end
	return screen(window, {
		values = function()
			return window:save()
		end,
		load = function(data)
			window:load(data)
		end,
	})
end

-- Somebody talks. Lines: { "Hello.", { "Will you help?", answers = { "Yes", "No" } } }. The text writes itself.
-- answered(line, answer) runs for each answer; when it returns a number, that line comes next. finished runs at the end.
function Kit.dialogue(options)
	local window = open(options, options.name or "", options.icon or "chat", 560, 190, { titlebar = false, resize = false })
	window:dock("bottom")
	local body = window:body()
	if options.name then
		body:heading(options.name)
	end
	local text = body:text("", { color = "text", size = 16 })
	local label = text.frame
	local rowHolder = nil
	local result = screen(window)
	local turn, at = 0, 0
	local function finish()
		window:destroy()
		if options.finished then
			options.finished()
		end
	end
	local show
	local function answers(line)
		if rowHolder then
			rowHolder.list:Destroy()
		end
		rowHolder = body:row()
		for _, answer in line.answers or { if at >= #options.lines then "Close" else "Next" } do
			rowHolder:button(answer, { style = if line.answers then "default" else "accent", activated = function()
				if label.MaxVisibleGraphemes >= 0 then
					turn += 1 -- the first press shows the whole line
					label.MaxVisibleGraphemes = -1
					if not line.answers then
						return
					end
				end
				local to = if options.answered then options.answered(at, answer) else nil
				show(if type(to) == "number" then to else at + 1)
			end })
		end
	end
	function show(index: number)
		local line = options.lines[index]
		if not line then
			finish()
			return
		end
		at = index
		line = if type(line) == "string" then { line } else line
		turn += 1
		local mine = turn
		text:setText(line[1])
		label.MaxVisibleGraphemes = 0
		answers(line)
		task.spawn(function()
			for i = 1, utf8.len(line[1]) or #line[1] do
				if turn ~= mine or not label.Parent then
					return
				end
				label.MaxVisibleGraphemes = i
				task.wait(1 / (options.speed or 40))
			end
			label.MaxVisibleGraphemes = -1
		end)
	end
	result.show = show
	show(1)
	return result
end

-- The best players. Rows: { { "Nova", 1200 } }, the best first or not. result.setRows(rows) shows new ones.
function Kit.leaderboard(options)
	local window = open(options, "Leaderboard", "crown", 420, 460)
	local body = window:body()
	local list = body:table("", { columns = { "#", "Player", options.points or "Points" }, rows = {} })
	local result = screen(window)
	function result.setRows(rows)
		rows = table.clone(rows)
		table.sort(rows, function(a, b)
			return a[2] > b[2]
		end)
		local shown = {}
		for i, row in rows do
			shown[i] = { i, row[1], amount(row[2]) }
		end
		list:set(shown)
	end
	result.setRows(options.rows or {})
	return result
end

-- What there is to do. Quests: { { id = "a", name = "Find 5 gems", text = "In the cave", done = 2, of = 5, reward = "50 coins" } }.
-- claim(quest) returns true when the reward was given.
function Kit.quests(options)
	local window = open(options, "Quests", "flag", 460, 480)
	local body = window:body()
	local entries = {}
	local result = screen(window)
	local function paint(entry)
		local quest = entry.quest
		entry.bar:set(math.clamp((quest.done or 0) / math.max(1, quest.of or 1), 0, 1))
		entry.button:setEnabled(not quest.claimed and (quest.done or 0) >= (quest.of or 1))
	end
	for _, quest in options.quests or {} do
		local card = body:card(quest.name, quest.icon or "target", { full = true })
		if quest.text then
			card:text(quest.text)
		end
		local entry = { quest = quest, bar = card:progress(quest.reward or "Reward", { value = 0 }) }
		local run = guarded(function(busy)
			entry.button:setEnabled(not busy)
		end)
		entry.button = card:button("Take the reward", { icon = "gift", style = "accent", activated = function()
			run(options.claim, function(ok, reason)
				if ok then
					quest.claimed = true
					window:notify({ title = quest.reward or "Done", level = "success" })
				else
					window:notify({ title = "Not yet", text = reason, level = "warning" })
				end
				paint(entry)
			end, quest)
		end })
		entries[quest.id or quest.name] = entry
		paint(entry)
	end
	function result.setDone(id, done: number)
		local entry = entries[id]
		if entry then
			entry.quest.done = done
			paint(entry)
		end
	end
	return result
end

-- Health and more in a corner of the screen, over the game. bars: { { "Health", style = "health", icon = "heart", max = 100, value = 100 } }.
-- With follow = true the bar named Health follows the character of the player.
function Kit.hud(options)
	options = options or {}
	local bars = options.bars or { { "Health", style = "health", icon = "heart" } }
	local window = open(options, "Hud", "heart", 260, 24 + #bars * 50 + (if options.coins then 34 else 0), { titlebar = false, resize = false })
	window:dock(options.where or "top left")
	local body = window:body()
	local controls = {}
	for _, bar in bars do
		controls[bar[1]] = body:health(bar[1], { style = bar.style, icon = bar.icon, max = bar.max or 100, value = bar.value })
	end
	local coins = if options.coins then body:badge(options.currency or "Coins", { value = amount(options.coins), level = "warning" }) else nil
	local result = screen(window, { bars = controls })
	function result.set(name: string, value: number)
		controls[name]:set(value)
	end
	function result.setCoins(value: number)
		if coins then
			coins:set(amount(value))
		end
	end
	local connections = {}
	if options.follow and controls.Health then
		local function watch(character)
			local humanoid = character:WaitForChild("Humanoid", 10)
			if humanoid then
				local function update()
					controls.Health:set(humanoid.Health / math.max(1, humanoid.MaxHealth) * 100)
				end
				table.insert(connections, humanoid.HealthChanged:Connect(update))
				update()
			end
		end
		local player = Players.LocalPlayer
		table.insert(connections, player.CharacterAdded:Connect(watch))
		if player.Character then
			task.spawn(watch, player.Character)
		end
	end
	result.close = function()
		for _, connection in connections do
			connection:Disconnect()
		end
		window:destroy()
	end
	return result
end

-- A reward for each day. days: { "50 coins", "Hat", ... }, claimed: how many were taken, ready: whether today's can be taken.
-- claim(day) asks your server and returns true when it was given.
function Kit.daily(options)
	local claimed, ready = options.claimed or 0, options.ready ~= false
	local window = open(options, "Daily reward", "calendar", 460, 400)
	local body = window:body()
	local list, button
	local function paint()
		if list then
			list.frame:Destroy()
		end
		local items = {}
		for i, reward in options.days do
			items[i] = { `Day {i}`, reward, if i <= claimed then "Taken" elseif i == claimed + 1 and ready then "Today" else "" }
		end
		list = body:activity("", { items = items, value = math.min(#items, claimed), save = false })
		button:setEnabled(ready and claimed < #options.days)
	end
	local run = guarded(function(busy)
		button:setEnabled(not busy)
	end)
	button = body:button("Take today's reward", { icon = "gift", style = "accent", activated = function()
		run(options.claim, function(ok, reason)
			if ok then
				claimed += 1
				ready = false
				window:notify({ title = options.days[claimed], level = "success" })
			else
				window:notify({ title = "Not yet", text = reason, level = "warning" })
			end
			paint()
		end, claimed + 1)
	end })
	paint()
	return screen(window)
end

-- Codes for gifts. redeem(code) asks your server and returns true and what it gave, or false and why not.
function Kit.codes(options)
	local window = open(options, "Codes", "gift", 380, 230)
	local body = window:body()
	body:text(options.text or "Do you have a code? Type it here.")
	local box = body:input("Code", { placeholder = "SUMMER", maxLength = 40, save = false })
	local button
	local run = guarded(function(busy)
		button:setEnabled(not busy)
	end)
	button = body:button("Use it", { icon = "check", style = "accent", activated = function()
		local code = string.upper((string.gsub(box.value, "%s", "")))
		if code == "" then
			return
		end
		run(options.redeem, function(ok, text)
			window:notify({ title = if ok then "It worked" else "That did not work", text = text, level = if ok then "success" else "error" })
			if ok then
				box:set("")
			end
		end, code)
	end })
	return screen(window)
end

-- Asks something and waits for the answer: if Kit.confirm({ title = "Sell it?" }) then ... end
function Kit.confirm(options): boolean
	local window = open(options, "Are you sure?", options.icon or "help", 360, if options.text then 190 else 140, { titlebar = false, resize = false })
	local body = window:body()
	body:heading(options.title or "Are you sure?")
	if options.text then
		body:text(options.text)
	end
	local row = body:row()
	local answer: boolean? = nil
	row:button(options.no or "Cancel", { activated = function()
		answer = false
	end })
	row:button(options.yes or "OK", { style = if options.danger then "danger" else "accent", activated = function()
		answer = true
	end })
	while answer == nil and window.gui.Parent do
		task.wait()
	end
	if window.gui.Parent then
		window:destroy()
	end
	return answer == true
end

-- Loads step by step: { { "Placing trees", fn }, ... }. Waits until everything is done.
function Kit.load(options)
	local loading = MeGUI.loading({ title = options.title or "Loading", status = "", icon = options.icon, theme = options.theme or Kit.theme, background = options.background, parent = options.parent })
	for i, step in options.steps do
		loading:set((i - 1) / #options.steps, step[1])
		local ok, problem = pcall(step[2])
		if not ok then
			warn(`MeGUIKit: {step[1]}: {problem}`)
		end
	end
	loading:set(1, options.ready or "Ready")
	task.wait(0.2)
	loading:finish()
end

return Kit
