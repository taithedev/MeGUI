--!nonstrict
-- The controls of 1.13: segments, codes, clocks, joysticks, inventories, equalizers, prices, chats, QR codes, shapes and particles.
local GuiService = game:GetService("GuiService")
local RunService = game:GetService("RunService")

local Path = require(script.Parent.Path)
local Qr = require(script.Parent.Qr)
local Util = require(script.Parent.Util)
local new = Util.new

local CENTER = Vector2.new(0.5, 0.5)
local MIDDLE = Enum.TextXAlignment.Center
local CUT = Enum.TextTruncate.AtEnd

-- Runs step(dt) on every frame until the frame is gone.
local function every(frame: GuiObject, step: (number) -> ())
	local connection = RunService.RenderStepped:Connect(step)
	frame.Destroying:Once(function()
		connection:Disconnect()
	end)
end
-- A row with a small title above it, if there is one. Returns the row and how far down its content starts.
local function titled(group, name: string, label: string, height: number)
	local top = if label == "" then 0 else 22
	local frame = group:_row(name, height + top)
	if top > 0 then
		group:_label(frame, label, { Size = UDim2.new(1, 0, 0, 20), TextTruncate = CUT })
	end
	return frame, top
end
local function flow(group, name: string, gap: number, padding: UIPadding?)
	return new("Frame", { Name = name, Size = UDim2.fromScale(1, 0), AutomaticSize = Enum.AutomaticSize.Y, LayoutOrder = group:_next(), Parent = group.list }, { Util.list(gap), padding })
end
local function finite(value, other: number): number
	local n = tonumber(value)
	return if n and n == n then n else other
end

return function(Group)
	-- One of a few choices, side by side. The value is the item.
	function Group:segmented(label: string, options)
		local window = self.window
		local items = assert(options and options.items, "MeGUI: segmented needs items")
		local frame, top = titled(self, "Segmented", label, 34)
		local bar = new("Frame", { Name = "Bar", Position = UDim2.fromOffset(0, top), Size = UDim2.new(1, 0, 0, 34), BackgroundTransparency = 0, Parent = frame }, { Util.corner(9) })
		window.painter:bind(bar, { BackgroundColor3 = "field", BackgroundTransparency = "fieldT" })
		local inside = new("Frame", { Position = UDim2.fromOffset(3, 3), Size = UDim2.new(1, -6, 1, -6), Parent = bar })
		local mark = new("Frame", { Name = "Mark", Size = UDim2.fromScale(1 / math.max(1, #items), 1), BackgroundTransparency = 0, Parent = inside }, { Util.corner(7) })
		window.painter:bind(mark, { BackgroundColor3 = "accent" })
		local texts = {}
		local control
		control = self:_control(label, frame, options, {
			_normalize = function(_, value)
				return if table.find(items, value) then value else items[1]
			end,
			_render = function(c, instant)
				local seconds = if instant then 0 else 0.2
				Util.tween(mark, seconds, { Position = UDim2.fromScale(((table.find(items, c.value) or 1) - 1) / math.max(1, #items), 0) })
				for _, text in texts do
					window.painter:update(text, seconds)
				end
			end,
		})
		for i, item in items do
			local button = new("TextButton", { Name = item, Text = "", AutoButtonColor = false, Position = UDim2.fromScale((i - 1) / #items, 0), Size = UDim2.fromScale(1 / #items, 1), ZIndex = 2, Parent = inside })
			texts[i] = window:_text(button, item, { Size = UDim2.fromScale(1, 1), TextSize = 13, TextXAlignment = MIDDLE, TextTruncate = CUT }, function(t)
				return if control.value == item then t.onAccent else t.dim
			end)
			button.Activated:Connect(function()
				if control:_active() then
					control:set(item)
				end
			end)
		end
		return self:_finish(control, options.value, options)
	end

	-- A button that has to be held, for what can't be undone. activated runs when it was held for options.seconds.
	-- With a keyboard or a gamepad: press it three times.
	function Group:hold(label: string, options)
		options = options or {}
		local window = self.window
		local seconds = math.max(0.1, finite(options.seconds, 1))
		local color = if options.style == "accent" then "accent" else "danger"
		local frame = self:_row("Hold", 36)
		local button = new("TextButton", { Name = "Hit", Text = "", AutoButtonColor = false, Size = UDim2.fromScale(1, 1), Parent = frame }, { Util.corner(math.round(window.theme.radius * 0.57)) })
		window.painter:bind(button, { BackgroundColor3 = color, BackgroundTransparency = function()
			return 0.82
		end })
		window.painter:bind(new("UIStroke", { ApplyStrokeMode = Enum.ApplyStrokeMode.Border, Transparency = 0.55, Parent = button }), { Color = color })
		local fill = new("Frame", { Name = "Fill", Size = UDim2.fromScale(0, 1), BackgroundTransparency = 0.45, Parent = button }, { Util.corner(math.round(window.theme.radius * 0.57)) })
		window.painter:bind(fill, { BackgroundColor3 = color })
		local center = new("Frame", { Size = UDim2.fromScale(1, 1), ZIndex = 2, Parent = button }, {
			Util.list(8, { FillDirection = Enum.FillDirection.Horizontal, HorizontalAlignment = Enum.HorizontalAlignment.Center, VerticalAlignment = Enum.VerticalAlignment.Center }),
		})
		if options.icon and options.icon ~= "" then
			window:_icon(center, options.icon, 16, "text")
		end
		window:_text(center, label, { LayoutOrder = 2, Size = UDim2.fromScale(0, 1), AutomaticSize = Enum.AutomaticSize.X }, "text")
		local control = self:_control(label, frame, options)
		control.activated = Util.signal()
		if options.activated then
			control.activated:connect(options.activated)
		end
		local held, at, presses = false, 0, 0
		window:_drag(button, control, function(_, first)
			if first then
				held = true
			end
		end, function()
			held = false
		end)
		button.Activated:Connect(function(input)
			local kind = input and input.UserInputType
			if control:_active() and (kind == Enum.UserInputType.Keyboard or kind == Enum.UserInputType.Gamepad1) then
				presses += 1
				at = presses / 3
				if presses >= 3 then
					presses, at = 0, 0
					control.activated:fire()
				end
			end
		end)
		every(frame, function(dt)
			if held then
				at += dt / seconds
				if at >= 1 then
					held, at = false, 0
					control.activated:fire()
				end
			elseif at > 0 then
				at = math.max(0, at - dt * (if presses > 0 then 0.4 else 3))
				if at == 0 then
					presses = 0
				end
			end
			local size = UDim2.fromScale(math.clamp(at, 0, 1), 1)
			if fill.Size ~= size then
				fill.Size = size
			end
		end)
		return self:_finish(control, nil, options)
	end

	-- A code of digits, one box for each. finished runs with the code when the last one is there. Never saved.
	function Group:pin(label: string, options)
		options = if options then table.clone(options) else {}
		options.save = false
		local window = self.window
		local count = math.clamp(math.floor(finite(options.digits, 6)), 1, 12)
		local frame, top = titled(self, "Pin", label, 46)
		local line = new("Frame", { Position = UDim2.fromOffset(0, top), Size = UDim2.new(1, 0, 0, 44), Parent = frame })
		local control
		local box
		local cells = {}
		for i = 1, count do
			local cell = new("Frame", { Name = `Digit{i}`, Position = UDim2.new((i - 1) / count, if i > 1 then 4 else 0, 0, 0), Size = UDim2.new(1 / count, if i > 1 then -4 else 0, 1, 0), BackgroundTransparency = 0, Parent = line }, { Util.corner(math.round(window.theme.radius * 0.57)) })
			window.painter:bind(cell, { BackgroundColor3 = "field", BackgroundTransparency = "fieldT" })
			local function here()
				return box ~= nil and box:IsFocused() and i == math.min(count, #control.value + 1)
			end
			local edge = new("UIStroke", { Parent = cell })
			window.painter:bind(edge, {
				Color = function(t)
					return if here() then t.accent else t.edge
				end,
				Transparency = function(t)
					return if here() then 0.1 else t.edgeT
				end,
			})
			cells[i] = { edge, window:_text(cell, "", { Size = UDim2.fromScale(1, 1), TextSize = 20, FontFace = window.bold, TextXAlignment = MIDDLE }, "text") }
		end
		control = self:_control(label, frame, options, {
			_normalize = function(_, value)
				return string.sub((string.gsub(tostring(value or ""), "%D", "")), 1, count)
			end,
			_render = function(c)
				for i, cell in cells do
					local digit = string.sub(c.value, i, i)
					cell[2].Text = if digit ~= "" and options.hidden then "•" else digit
					window.painter:update(cell[1], 0.1)
				end
				if box and box.Text ~= c.value then
					box.Text = c.value
				end
			end,
		})
		control.value = ""
		control.finished = Util.signal()
		if options.finished then
			control.finished:connect(options.finished)
		end
		box = new("TextBox", { Name = "Box", Text = "", TextTransparency = 1, ClearTextOnFocus = false, Size = UDim2.fromScale(1, 1), ZIndex = 3, Parent = line })
		box.Focused:Connect(function()
			if control:_active() then
				control:_render(false)
			else
				box:ReleaseFocus()
			end
		end)
		box:GetPropertyChangedSignal("Text"):Connect(function()
			if not box:IsFocused() then
				return
			end
			local before = #control.value
			control:set(box.Text)
			if before < count and #control.value == count then
				box:ReleaseFocus()
				control.finished:fire(control.value)
			end
		end)
		box.FocusLost:Connect(function()
			control:_render(false)
		end)
		return self:_finish(control, options.value, options)
	end

	-- How good a password is, from 0 to 4.
	local WORDS = { "Too short", "Weak", "Fair", "Good", "Strong" }
	local function strength(text: string): number
		local length = utf8.len(text) or #text
		local kinds = 0
		for _, pattern in { "%l", "%u", "%d", "[^%w]" } do
			kinds += if string.find(text, pattern) then 1 else 0
		end
		if length < 6 then
			return 0
		end
		return math.clamp((if length >= 14 then 3 elseif length >= 10 then 2 else 1) + (if kinds >= 3 then 1 elseif kinds <= 1 then -1 else 0), 1, 4)
	end
	-- A hidden text box that says how good the password is. Never saved. Don't ask players for their Roblox password.
	function Group:password(label: string, options)
		options = if options then table.clone(options) else {}
		options.password, options.live, options.save = true, true, false
		local window = self.window
		local control = self:input(label, options)
		local frame = control.frame
		local top = frame.Size.Y.Offset
		frame.Size = UDim2.new(1, 0, 0, top + 24)
		local level = 0
		local LEVEL = { "danger", "warning", "accent2", "success" }
		local bars = {}
		for i = 1, 4 do
			bars[i] = new("Frame", { Position = UDim2.new((i - 1) * 0.17, 0, 0, top + 9), Size = UDim2.new(0.17, -4, 0, 4), BackgroundTransparency = 0, Parent = frame }, { Util.corner(-1) })
			window.painter:bind(bars[i], { BackgroundColor3 = function(t)
				return if i <= level then t[LEVEL[level]] else t.track
			end })
		end
		local word = self:_label(frame, "", { Position = UDim2.new(0.68, 4, 0, top), Size = UDim2.new(0.32, -4, 0, 22), TextSize = 12, TextXAlignment = Enum.TextXAlignment.Right }, "faint")
		local render = control._render
		control._render = function(c, instant)
			render(c, instant)
			level = strength(c.value)
			word.Text = if c.value == "" then "" else WORDS[level + 1]
			for _, bar in bars do
				window.painter:update(bar, 0.15)
			end
		end
		control.strength = function()
			return level
		end
		control:_render(true)
		return control
	end

	local function readTime(text): (number?, number?)
		local h, m = string.match(tostring(text), "^(%d+):(%d+)")
		local hour, minute = tonumber(h), tonumber(m)
		if hour and minute then
			return math.clamp(hour, 0, 23), math.clamp(minute, 0, 59)
		end
		return nil, nil
	end
	-- A time of day. The value is text such as "18:30".
	function Group:clock(label: string, options)
		options = options or {}
		local control = self:_picker("Clock", label, options, {
			_normalize = function(c, value)
				local hour, minute = readTime(value)
				return if hour then string.format("%02d:%02d", hour, minute) else c.value or "12:00"
			end,
			_render = function(c)
				c._readout.Text = c.value
			end,
		}, function(c, panel, _)
			local group = self.window:_group(panel, `{c._path}/clock`)
			local hour, minute = readTime(c.value)
			local function send()
				c:set(string.format("%02d:%02d", hour or 0, minute or 0))
			end
			group:slider("Hour", { min = 0, max = 23, step = 1, value = hour, save = false, changed = function(value)
				hour = value
				send()
			end })
			group:slider("Minute", { min = 0, max = 59, step = 1, value = minute, save = false, changed = function(value)
				minute = value
				send()
			end })
		end)
		return self:_finish(control, options.value, options)
	end

	-- A stick for two directions. The value is a Vector2 from -1 to 1, up is 1. It goes back to the middle when it is let go.
	function Group:joystick(label: string, options)
		options = if options then table.clone(options) else {}
		options.save = false
		local window = self.window
		local size = math.clamp(finite(options.size, 130), 60, 400)
		local frame = self:_row("Joystick", size + (if label == "" then 0 else 20))
		local base = new("TextButton", { Name = "Base", Text = "", AutoButtonColor = false, AnchorPoint = Vector2.new(0.5, 0), Position = UDim2.fromScale(0.5, 0), Size = UDim2.fromOffset(size, size), BackgroundTransparency = 0, Parent = frame }, { Util.corner(-1) })
		window.painter:bind(base, { BackgroundColor3 = "field", BackgroundTransparency = "fieldT" })
		window.painter:bind(new("UIStroke", { ApplyStrokeMode = Enum.ApplyStrokeMode.Border, Parent = base }), { Color = "edge", Transparency = "edgeT" })
		for i, name in { "chevron-up", "chevron-right", "chevron-down", "chevron-left" } do
			local a = math.rad(i * 90 - 180)
			window:_icon(base, name, 13, "faint").Position = UDim2.fromScale(0.5 + math.cos(a) * 0.42, 0.5 + math.sin(a) * 0.42)
		end
		local stick = new("Frame", { Name = "Stick", AnchorPoint = CENTER, Position = UDim2.fromScale(0.5, 0.5), Size = UDim2.fromScale(0.4, 0.4), BackgroundTransparency = 0, ZIndex = 2, Parent = base }, { Util.corner(-1), new("UIShadow", { BlurRadius = UDim.new(0, 12), Transparency = 0.6, Offset = UDim2.fromOffset(0, 3) }) })
		window.painter:bind(stick, { BackgroundColor3 = "accent" })
		if label ~= "" then
			self:_label(frame, label, { Position = UDim2.new(0, 0, 1, -20), Size = UDim2.new(1, 0, 0, 20), TextXAlignment = MIDDLE, TextTruncate = CUT })
		end
		local control = self:_control(label, frame, options, {
			_normalize = function(_, value)
				if typeof(value) ~= "Vector2" then
					return Vector2.new(0, 0)
				end
				local x, y = finite(value.X, 0), finite(value.Y, 0)
				local length = math.sqrt(x * x + y * y)
				return if length > 1 then Vector2.new(x / length, y / length) else Vector2.new(x, y)
			end,
			_render = function(c, instant)
				Util.tween(stick, if instant or c._dragging then 0 else 0.15, { Position = UDim2.fromScale(0.5 + c.value.X * 0.3, 0.5 - c.value.Y * 0.3) })
			end,
		})
		window:_drag(base, control, function(position)
			control._dragging = true
			local half = math.max(1, base.AbsoluteSize.X / 2)
			control:set(Vector2.new((position.X - base.AbsolutePosition.X - half) / half / 0.6, -(position.Y - base.AbsolutePosition.Y - half) / half / 0.6))
		end, function()
			control._dragging = false
			control:set(Vector2.new(0, 0))
		end)
		return self:_finish(control, options.value, options)
	end

	-- An inventory. An item is the name of an icon, { icon = "heart", count = 5 }, or "" for an empty place.
	-- The value is the place that is chosen, 0 for none. control:setItems(list) shows other things.
	function Group:slots(label: string, options)
		local window = self.window
		local columns = math.clamp(math.floor(finite(options and options.columns, 6)), 1, 40)
		assert(options and options.items, "MeGUI: slots needs items")
		local holder = flow(self, "Slots", 4)
		if label ~= "" then
			self:_label(holder, label, { Size = UDim2.new(1, 0, 0, 20), TextTruncate = CUT })
		end
		local grid = new("Frame", { Name = "Grid", LayoutOrder = 1, Size = UDim2.fromScale(1, 0), Parent = holder })
		local control
		local cells, items = {}, {}
		control = self:_control(label, holder, options, {
			_normalize = function(_, value)
				return math.clamp(math.floor(finite(value, 0)), 0, #items)
			end,
			_render = function(_, instant)
				for _, cell in cells do
					window.painter:update(cell[1], if instant then 0 else 0.12)
					window.painter:update(cell[2], if instant then 0 else 0.12)
				end
			end,
		})
		control.value = 0
		local function measure()
			local width = grid.AbsoluteSize.X / window._scale
			local side = math.min(64, width / columns)
			grid.Size = UDim2.new(1, 0, 0, side * math.ceil(#items / columns))
			for i, cell in cells do
				cell[1].Position = UDim2.fromOffset((i - 1) % columns * side, (i - 1) // columns * side)
				cell[1].Size = UDim2.fromOffset(side - 5, side - 5)
			end
		end
		control.setItems = function(c, list)
			items, cells = table.clone(list), {}
			grid:ClearAllChildren()
			for i, item in items do
				local icon = if type(item) == "table" then item.icon else item
				local count = if type(item) == "table" then item.count or 1 else 1
				local cell = new("TextButton", { Name = `Slot{i}`, Text = "", AutoButtonColor = false, BackgroundTransparency = 0, Parent = grid }, { Util.corner(8) })
				local over = false
				local function chosen()
					return c.value == i
				end
				window.painter:bind(cell, {
					BackgroundColor3 = function(t)
						return if chosen() then t.field:Lerp(t.accent, 0.28) else t.field:Lerp(t.text, if over then 0.08 else 0)
					end,
					BackgroundTransparency = "fieldT",
				})
				local edge = new("UIStroke", { ApplyStrokeMode = Enum.ApplyStrokeMode.Border, Parent = cell })
				window.painter:bind(edge, {
					Color = function(t)
						return if chosen() then t.accent else t.edge
					end,
					Transparency = function(t)
						return if chosen() then 0 else t.edgeT
					end,
				})
				if icon and icon ~= "" then
					window:_icon(cell, icon, 22, "text")
					if count ~= 1 then
						self:_label(cell, tostring(count), { AnchorPoint = Vector2.new(1, 1), Position = UDim2.new(1, -5, 1, -2), Size = UDim2.fromOffset(40, 16), TextSize = 12, FontFace = window.bold, TextXAlignment = Enum.TextXAlignment.Right }, "dim")
					end
				end
				window:_hover(cell, function(value)
					over = value
					window.painter:update(cell, 0.1)
				end)
				cell.Activated:Connect(function()
					if c:_active() then
						c:set(i)
					end
				end)
				cells[i] = { cell, edge }
			end
			c.value = math.min(c.value, #items)
			measure()
			return c
		end
		control:setItems(options.items)
		grid:GetPropertyChangedSignal("AbsoluteSize"):Connect(measure)
		return self:_finish(control, options.value, options)
	end

	-- Vertical sliders side by side. The value is a list of numbers, one for each item.
	function Group:equalizer(label: string, options)
		local window = self.window
		local items = assert(options and options.items, "MeGUI: equalizer needs items")
		local low, high = finite(options.min, -12), finite(options.max, 12)
		high = if high > low then high else low + 1
		local frame, top = titled(self, "Equalizer", label, (options.height or 160) - (if label == "" then 0 else 22))
		local area = new("Frame", { Position = UDim2.fromOffset(0, top + 8), Size = UDim2.new(1, 0, 1, -top - 34), Parent = frame })
		local control
		local parts = {}
		control = self:_control(label, frame, options, {
			_normalize = function(_, value)
				local list = {}
				for i = 1, #items do
					list[i] = math.clamp(math.round(finite(type(value) == "table" and value[i], math.clamp(0, low, high)) * 100) / 100, low, high)
				end
				return list
			end,
			_render = function(c, instant)
				local zero = 1 - (math.clamp(0, low, high) - low) / (high - low)
				for i, part in parts do
					local at = 1 - (c.value[i] - low) / (high - low)
					local seconds = if instant or c._dragging then 0 else 0.15
					Util.tween(part[1], seconds, { Position = UDim2.fromScale(0.5, at) })
					Util.tween(part[2], seconds, { Position = UDim2.fromScale(0, math.min(at, zero)), Size = UDim2.fromScale(1, math.abs(at - zero)) })
				end
			end,
		})
		for i, item in items do
			local hit = new("TextButton", { Name = item, Text = "", AutoButtonColor = false, Position = UDim2.fromScale((i - 1) / #items, 0), Size = UDim2.fromScale(1 / #items, 1), Parent = area })
			local track = new("Frame", { AnchorPoint = Vector2.new(0.5, 0), Position = UDim2.fromScale(0.5, 0), Size = UDim2.new(0, 5, 1, 0), BackgroundTransparency = 0, Parent = hit }, { Util.corner(-1) })
			window.painter:bind(track, { BackgroundColor3 = "track" })
			local fill = new("Frame", { BackgroundTransparency = 0, Parent = track }, { Util.corner(-1) })
			window.painter:bind(fill, { BackgroundColor3 = "accent" })
			parts[i] = { self:_knob(track), fill }
			self:_label(hit, item, { Position = UDim2.new(0, 0, 1, 10), Size = UDim2.new(1, 0, 0, 16), TextSize = 12, TextXAlignment = MIDDLE, TextTruncate = CUT }, "faint")
			local function put(value: number)
				local list = table.clone(control.value)
				list[i] = value
				control:set(list)
			end
			window:_drag(hit, control, function(position)
				control._dragging = true
				put(high - (high - low) * math.clamp((position.Y - track.AbsolutePosition.Y) / math.max(1, track.AbsoluteSize.Y), 0, 1))
			end, function()
				control._dragging = false
			end)
			window:_arrows(hit, control, function(direction)
				put(control.value[i] + direction * (high - low) / 24)
			end)
		end
		return self:_finish(control, options.value, options)
	end

	local HEALTH = { health = "success", energy = "warning", shield = "accent2", parts = "accent" }
	-- A bar that shows what was lost, and beats when little is left. Styles: health, energy, shield and parts.
	function Group:health(label: string, options)
		options = options or {}
		local window = self.window
		local most = math.max(1e-6, finite(options.max, 100))
		local style = if HEALTH[options.style] then options.style else "health"
		local frame, top = titled(self, "Health", label, 22)
		local left = 0
		local mark
		if options.icon and options.icon ~= "" then
			mark = window:_icon(frame, options.icon, 18, if style == "health" then "danger" else HEALTH[style])
			mark.Position = UDim2.fromOffset(10, top + 10)
			left = 28
		end
		local track = new("Frame", { Name = "Track", Position = UDim2.fromOffset(left, top + 4), Size = UDim2.new(1, -left, 0, 12), BackgroundTransparency = 0, ClipsDescendants = true, Parent = frame }, { Util.corner(-1) })
		window.painter:bind(track, { BackgroundColor3 = "track" })
		local lost = new("Frame", { Name = "Lost", BackgroundTransparency = 0.35, Parent = track }, { Util.corner(-1) })
		window.painter:bind(lost, { BackgroundColor3 = "danger" })
		local fill = new("Frame", { Name = "Fill", BackgroundTransparency = 0, ZIndex = 2, Parent = track }, { Util.corner(-1) })
		local part = 1
		window.painter:bind(fill, { BackgroundColor3 = function(t)
			return if style == "health" and part <= 0.25 then t.danger elseif style == "health" and part <= 0.5 then t.warning else t[HEALTH[style]]
		end })
		if style == "parts" then
			for i = 1, 9 do
				window.painter:bind(new("Frame", { Position = UDim2.new(i / 10, -1, 0, 0), Size = UDim2.new(0, 2, 1, 0), BackgroundTransparency = 0, ZIndex = 3, Parent = track }), { BackgroundColor3 = "card" })
			end
		end
		local readout = if top > 0 then self:_label(frame, "", { AnchorPoint = Vector2.new(1, 0), Position = UDim2.fromScale(1, 0), Size = UDim2.fromOffset(110, 20), TextSize = 13, TextXAlignment = Enum.TextXAlignment.Right }, "text") else nil
		local control = self:_control(label, frame, options)
		control.set = function(c, value)
			c.value = math.clamp(finite(value, 0), 0, most)
			part = c.value / most
			local size = UDim2.fromScale(part, 1)
			Util.tween(fill, if c._shown then 0.15 else 0, { Size = size })
			window.painter:update(fill, 0.15)
			if c._shown then
				task.delay(0.35, function()
					if lost.Parent and c.value / most == part then
						Util.tween(lost, 0.5, { Size = size })
					end
				end)
			else
				lost.Size = size
			end
			c._shown = true
			if readout then
				readout.Text = `{math.round(c.value)} / {math.round(most)}`
			end
			return c
		end
		if mark then
			local t = 0
			every(frame, function(dt)
				if part <= 0.25 and part > 0 and not GuiService.ReducedMotionEnabled then
					t += dt
					local size = math.round(18 + 3 * math.max(0, math.sin(t * 9)))
					mark.Size = UDim2.fromOffset(size, size)
				end
			end)
		end
		return control:set(finite(options.value, most))
	end

	-- Several qualities of one thing. Items: { { "Speed", 80 }, { "Power", 55 } }. The value is that list.
	function Group:radar(label: string, options)
		local window = self.window
		assert(options and options.items, "MeGUI: radar needs items")
		local frame, top = titled(self, "Radar", label, (options.height or 210) - (if label == "" then 0 else 22))
		local area = new("Frame", { AnchorPoint = Vector2.new(0.5, 0), Position = UDim2.new(0.5, 0, 0, top + 18), Size = UDim2.new(1, -36, 1, -top - 36), SizeConstraint = Enum.SizeConstraint.RelativeYY, Parent = frame })
		local control = self:_control(label, frame, options)
		control.set = function(c, list)
			c.value = list
			area:ClearAllChildren()
			local count = #list
			if count < 3 then
				return c
			end
			local most = finite(options.max, 0)
			if most <= 0 then
				for _, item in list do
					most = math.max(most, finite(item[2], 0))
				end
			end
			local function outline(size: (number) -> number, token, thickness: number)
				local points = {}
				for i = 1, count + 1 do
					local k = (i - 1) % count + 1
					local a = math.rad(-90 + (k - 1) * 360 / count)
					points[i] = Path2DControlPoint.new(UDim2.fromScale(0.5 + math.cos(a) * 0.5 * size(k), 0.5 + math.sin(a) * 0.5 * size(k)), UDim2.new(), UDim2.new())
				end
				local line = new("Path2D", { Thickness = thickness, Parent = area })
				window.painter:bind(line, { Color3 = token })
				line:SetControlPoints(points)
			end
			for ring = 1, 4 do
				outline(function()
					return ring / 4
				end, function(t)
					return t.card:Lerp(t.text, 0.13)
				end, 1)
			end
			outline(function(k)
				return math.clamp(finite(list[k][2], 0) / math.max(1e-6, most), 0.02, 1)
			end, "accent2", 2.5)
			for k, item in list do
				local a = math.rad(-90 + (k - 1) * 360 / count)
				local far = math.clamp(finite(item[2], 0) / math.max(1e-6, most), 0.02, 1) * 0.5
				window.painter:bind(new("Frame", { AnchorPoint = CENTER, Position = UDim2.fromScale(0.5 + math.cos(a) * far, 0.5 + math.sin(a) * far), Size = UDim2.fromOffset(7, 7), BackgroundTransparency = 0, ZIndex = 2, Parent = area }, { Util.corner(-1) }), { BackgroundColor3 = "accent2" })
				local side = math.cos(a)
				self:_label(area, tostring(item[1]), {
					AnchorPoint = Vector2.new(if side > 0.2 then 0 elseif side < -0.2 then 1 else 0.5, 0.5),
					Position = UDim2.new(0.5 + side * 0.5, if side > 0.2 then 7 elseif side < -0.2 then -7 else 0, 0.5 + math.sin(a) * 0.5, math.sin(a) * 10),
					Size = UDim2.fromOffset(90, 14),
					TextSize = 12,
					TextXAlignment = if side > 0.2 then Enum.TextXAlignment.Left elseif side < -0.2 then Enum.TextXAlignment.Right else MIDDLE,
				}, "dim")
			end
			return c
		end
		return control:set(options.items)
	end

	-- Moving bars. Give it a Sound to follow, or call control:set with a list of values from 0 to 1.
	-- Styles: bars, mirror, line and dots.
	function Group:levels(label: string, options)
		options = options or {}
		local window = self.window
		local count = math.clamp(math.floor(finite(options.count, 28)), 2, 64)
		local style = options.style or "bars"
		local frame, top = titled(self, "Levels", label, (options.height or 80) - (if label == "" then 0 else 22))
		local area = new("Frame", { Position = UDim2.fromOffset(0, top), Size = UDim2.new(1, 0, 1, -top), Parent = frame })
		local middle = style == "mirror" or style == "line"
		local bars, now = {}, {}
		for i = 1, count do
			local bar = new("Frame", { AnchorPoint = Vector2.new(0.5, if middle then 0.5 else 1), Position = UDim2.fromScale((i - 0.5) / count, if middle then 0.5 else 1), BackgroundTransparency = 0, Parent = area }, { Util.corner(-1) })
			window.painter:bind(bar, { BackgroundColor3 = function(t)
				return t.accent:Lerp(t.accent2, i / count)
			end })
			bars[i], now[i] = bar, 0
		end
		local control = self:_control(label, frame, options)
		control.sound = options.sound
		control.value = {}
		local function draw()
			for i, bar in bars do
				local at = now[i]
				if style == "dots" or style == "line" then
					bar.Size = UDim2.new(0, if style == "line" then 5 else 7, 0, if style == "line" then 5 else 7)
					bar.Position = UDim2.fromScale((i - 0.5) / count, if style == "line" then 0.5 - (at - 0.5 * math.min(1, at * 4)) * 0.8 else 1 - at * 0.92)
				else
					bar.Size = UDim2.new(0.62 / count, 0, math.max(0.04, at), 0)
				end
			end
		end
		control.set = function(c, values)
			c.value = values
			for i = 1, count do
				now[i] = if #values > 0 then math.clamp(finite(values[math.ceil(i / count * #values)], 0), 0, 1) else 0
			end
			draw()
			return c
		end
		local t = 0
		every(frame, function(dt)
			if not control.sound then
				return
			end
			t += dt
			-- Roblox tells how loud a Sound is, not which tones are in it, so the bars share that one number
			local loud = math.clamp(finite(control.sound.PlaybackLoudness, 0) / 500, 0, 1)
			for i = 1, count do
				local shape = 0.55 + 0.45 * math.noise(i * 0.7, t * 3)
				now[i] += (math.clamp(loud * shape, 0, 1) - now[i]) * math.min(1, dt * 14)
			end
			draw()
		end)
		return control:set(options.value or {})
	end

	-- A message in a chat. Options: name, time and mine = true for the right side.
	-- Filter what other players wrote with TextService before you show it.
	function Group:bubble(text: string, options)
		options = options or {}
		local window = self.window
		local mine = options.mine == true
		local side = if mine then Enum.HorizontalAlignment.Right else Enum.HorizontalAlignment.Left
		local frame = flow(self, "Bubble", 3)
		frame.UIListLayout.HorizontalAlignment = side
		local head = (options.name or "") .. (if options.name and options.name ~= "" and options.time and options.time ~= "" then "  " else "") .. (options.time or "")
		if head ~= "" then
			self:_label(frame, head, { Size = UDim2.new(1, 0, 0, 16), TextSize = 12, TextXAlignment = if mine then Enum.TextXAlignment.Right else Enum.TextXAlignment.Left }, "faint")
		end
		local bubble = new("Frame", { Name = "Text", LayoutOrder = 1, AutomaticSize = Enum.AutomaticSize.XY, BackgroundTransparency = 0, Parent = frame }, { Util.corner(13), Util.pad(8, 13, 8, 13), new("UISizeConstraint", { MaxSize = Vector2.new(420, math.huge) }) })
		window.painter:bind(bubble, { BackgroundColor3 = if mine then "accent" else "field" })
		local label = window:_text(bubble, text, { AutomaticSize = Enum.AutomaticSize.XY, TextWrapped = true }, if mine then "onAccent" else "text")
		new("UISizeConstraint", { MaxSize = Vector2.new(394, math.huge), Parent = label })
		local control = self:_control(options.name or "bubble", frame, options)
		control.value = text
		control.setText = function(c, value)
			c.value, label.Text = value, value
			return c
		end
		return control
	end

	-- Text with moving colors. effect is shimmer, wave, rainbow or gradient.
	function Group:textEffect(text: string, options)
		options = options or {}
		local window = self.window
		local control = self:text(text, { color = Color3.new(1, 1, 1), size = options.size or 20 })
		local label = control.frame
		label.FontFace = window.bold
		local kind = options.effect or "gradient"
		local gradient = new("UIGradient", { Parent = label })
		window.painter:bind(gradient, { Color = function(t)
			if kind == "rainbow" then
				local keys = {}
				for i = 0, 6 do
					keys[i + 1] = ColorSequenceKeypoint.new(i / 6, Color3.fromHSV(i / 6 % 1, 0.65, 1))
				end
				return ColorSequence.new(keys)
			elseif kind == "gradient" then
				return ColorSequence.new(t.accent, t.accent2)
			end
			return ColorSequence.new({ ColorSequenceKeypoint.new(0, t.text), ColorSequenceKeypoint.new(0.4, t.text), ColorSequenceKeypoint.new(0.5, t.accent2), ColorSequenceKeypoint.new(0.6, t.text), ColorSequenceKeypoint.new(1, t.text) })
		end })
		if kind ~= "gradient" then
			local t = 0
			every(label, function(dt)
				if not GuiService.ReducedMotionEnabled then
					t += dt
					gradient.Offset = if kind == "rainbow" then Vector2.new(math.sin(t * 0.8) * 0.3, 0) else Vector2.new(t * 0.6 % 2 - 1, 0)
				end
			end)
		end
		return control
	end

	-- A line of text that runs through. speed: pixels in a second, below 0 to the right. It waits while the mouse is on it.
	function Group:ticker(text: string, options)
		options = options or {}
		local window = self.window
		local speed = finite(options.speed, 50)
		local frame = self:_row("Ticker", 26)
		frame.ClipsDescendants = true
		local labels = {}
		for i = 1, 2 do
			labels[i] = window:_text(frame, text, { Size = UDim2.fromScale(0, 1), AutomaticSize = Enum.AutomaticSize.X }, "text")
		end
		local over, at = false, 0
		window:_hover(frame, function(value)
			over = value
		end)
		every(frame, function(dt)
			if over or GuiService.ReducedMotionEnabled then
				return
			end
			local width = math.max(labels[1].AbsoluteSize.X, frame.AbsoluteSize.X) / window._scale + 48
			at = (at + speed * dt) % width
			labels[1].Position = UDim2.fromOffset(-at, 0)
			labels[2].Position = UDim2.fromOffset(width - at, 0)
		end)
		local control = self:_control("ticker", frame, options)
		control.value = text
		control.setText = function(c, value)
			c.value, labels[1].Text, labels[2].Text = value, value, value
			return c
		end
		return control
	end

	-- What happened, one below the other. Items: { { "Ordered", "Paid by card", "9:02" }, { "Packed" } }.
	-- The value is the one that is going on, 0 for none.
	function Group:activity(label: string, options)
		local window = self.window
		local items = assert(options and options.items, "MeGUI: activity needs items")
		local frame = flow(self, "Activity", 0)
		if label ~= "" then
			self:_label(frame, label, { Size = UDim2.new(1, 0, 0, 24), TextTruncate = CUT })
		end
		local control
		local paints = {}
		control = self:_control(label, frame, options, {
			_normalize = function(_, value)
				return math.clamp(math.floor(finite(value, 0)), 0, #items)
			end,
			_render = function(_, instant)
				for _, part in paints do
					window.painter:update(part, if instant then 0 else 0.2)
				end
			end,
		})
		control.value = 0
		for i, item in items do
			local detail = item[2] and item[2] ~= ""
			local row = new("Frame", { Name = `Item{i}`, LayoutOrder = i, Size = UDim2.new(1, 0, 0, if detail then 46 else 32), Parent = frame })
			if i < #items then
				local line = new("Frame", { Position = UDim2.fromOffset(7, 18), Size = UDim2.new(0, 2, 1, -12), BackgroundTransparency = 0, Parent = row })
				window.painter:bind(line, { BackgroundColor3 = function(t)
					return if i < control.value then t.accent else t.track
				end })
				table.insert(paints, line)
			end
			local dot = new("Frame", { Position = UDim2.fromOffset(2, 5), Size = UDim2.fromOffset(12, 12), BackgroundTransparency = 0, ZIndex = 2, Parent = row }, { Util.corner(-1) })
			window.painter:bind(dot, { BackgroundColor3 = function(t)
				return if i <= control.value then t.accent else t.track
			end })
			local name = self:_label(row, tostring(item[1]), { Position = UDim2.fromOffset(28, 0), Size = UDim2.new(1, -98, 0, 22), TextTruncate = CUT, FontFace = window.bold }, function(t)
				return if control.value == 0 or i <= control.value then t.text else t.dim
			end)
			table.insert(paints, dot)
			table.insert(paints, name)
			if detail then
				self:_label(row, item[2], { Position = UDim2.fromOffset(28, 20), Size = UDim2.new(1, -28, 0, 18), TextSize = 13, TextTruncate = CUT })
			end
			if item[3] then
				self:_label(row, item[3], { AnchorPoint = Vector2.new(1, 0), Position = UDim2.fromScale(1, 0), Size = UDim2.fromOffset(66, 22), TextSize = 12, TextXAlignment = Enum.TextXAlignment.Right }, "faint")
			end
		end
		return self:_finish(control, options.value, options)
	end

	-- Questions that open. Items: { { "Question", "Answer" } }. The value is the one that is open, 0 for none.
	function Group:faq(label: string, options)
		local window = self.window
		local items = assert(options and options.items, "MeGUI: faq needs items")
		local frame = flow(self, "Faq", 6)
		if label ~= "" then
			self:_label(frame, label, { Size = UDim2.new(1, 0, 0, 22), TextTruncate = CUT })
		end
		local parts = {}
		local control
		control = self:_control(label, frame, options, {
			_normalize = function(_, value)
				return math.clamp(math.floor(finite(value, 0)), 0, #items)
			end,
			_render = function(c, instant)
				for i, part in parts do
					part[1].Visible = c.value == i
					Util.tween(part[2], if instant then 0 else 0.18, { Rotation = if c.value == i then 180 else 0 })
				end
			end,
		})
		for i, item in items do
			local box = new("Frame", { Name = `Question{i}`, LayoutOrder = i, Size = UDim2.fromScale(1, 0), AutomaticSize = Enum.AutomaticSize.Y, BackgroundTransparency = 0, Parent = frame }, { Util.corner(9), Util.list(0) })
			window.painter:bind(box, { BackgroundColor3 = "field", BackgroundTransparency = "fieldT" })
			local head = new("TextButton", { Name = "Hit", Text = "", AutoButtonColor = false, Size = UDim2.new(1, 0, 0, 38), Parent = box })
			self:_label(head, tostring(item[1]), { Position = UDim2.fromOffset(13, 0), Size = UDim2.new(1, -48, 1, 0), TextTruncate = CUT }, "text")
			local arrow = window:_icon(head, "chevron-down", 15, "dim")
			arrow.Position = UDim2.new(1, -20, 0.5, 0)
			local answer = new("Frame", { Name = "Answer", LayoutOrder = 1, Visible = false, Size = UDim2.fromScale(1, 0), AutomaticSize = Enum.AutomaticSize.Y, Parent = box }, { Util.pad(0, 13, 12, 13) })
			self:_label(answer, tostring(item[2] or ""), { Size = UDim2.fromScale(1, 0), AutomaticSize = Enum.AutomaticSize.Y, TextWrapped = true })
			parts[i] = { answer, arrow }
			head.Activated:Connect(function()
				if control:_active() then
					control:set(if control.value == i then 0 else i)
				end
			end)
		end
		return self:_finish(control, options.value, options)
	end

	-- A plan to choose. Options: price, per, badge (then it stands out), items, button and activated.
	-- An item that begins with - is not in it. For Robux, start the purchase in activated with MarketplaceService.
	function Group:price(name: string, options)
		options = options or {}
		local window = self.window
		local badge = options.badge and options.badge ~= ""
		local frame = flow(self, "Price", 8, Util.pad(16, 16, 16, 16))
		frame.BackgroundTransparency = 0
		Util.corner(math.max(4, window.theme.radius - 3)).Parent = frame
		window.painter:bind(frame, { BackgroundColor3 = "card", BackgroundTransparency = "cardT" })
		window.painter:bind(new("UIStroke", { Thickness = if badge then 2 else 1, Parent = frame }), {
			Color = if badge then "accent" else "edge",
			Transparency = function(t)
				return if badge then 0.1 else t.edgeT
			end,
		})
		local head = new("Frame", { LayoutOrder = 1, Size = UDim2.new(1, 0, 0, 22), Parent = frame })
		self:_label(head, name, { Size = UDim2.new(1, -100, 1, 0), TextSize = 15, FontFace = window.bold, TextTruncate = CUT }, "text")
		if badge then
			local _, show = Group.pill(window, head, { AnchorPoint = Vector2.new(1, 0), Position = UDim2.fromScale(1, 0), Size = UDim2.fromOffset(0, 20) })
			show(options.badge)
		end
		local line = new("Frame", { LayoutOrder = 2, Size = UDim2.new(1, 0, 0, 36), Parent = frame }, { Util.list(6, { FillDirection = Enum.FillDirection.Horizontal, VerticalAlignment = Enum.VerticalAlignment.Bottom }) })
		self:_label(line, tostring(options.price or ""), { Size = UDim2.fromScale(0, 1), AutomaticSize = Enum.AutomaticSize.X, TextSize = 28, FontFace = window.bold }, "text")
		self:_label(line, options.per or "", { LayoutOrder = 1, Size = UDim2.fromOffset(0, 24), AutomaticSize = Enum.AutomaticSize.X, TextSize = 13 })
		for i, item in options.items or {} do
			local out = string.sub(item, 1, 1) == "-"
			local row = new("Frame", { LayoutOrder = 2 + i, Size = UDim2.new(1, 0, 0, 22), Parent = frame })
			window:_icon(row, if out then "x" else "check", 14, if out then "faint" else "success").Position = UDim2.new(0, 8, 0.5, 0)
			self:_label(row, if out then (string.gsub(item, "^%-%s*", "")) else item, { Position = UDim2.fromOffset(24, 0), Size = UDim2.new(1, -24, 1, 0), TextTruncate = CUT }, if out then "faint" else "text")
		end
		local control = self:_control(name, frame, options)
		control.activated = Util.signal()
		if options.activated then
			control.activated:connect(options.activated)
		end
		if options.button ~= "" then
			local inner = new("Frame", { LayoutOrder = 200, Size = UDim2.new(1, 0, 0, 40), Parent = frame }, { Util.pad(4, 0, 0, 0) })
			local group = Group.new(window, inner, `{self._path}/{name}`, self)
			table.insert(self.rows, group)
			group:button(options.button or "Choose", { style = if badge then "accent" else "default", activated = function()
				if control:_active() then
					control.activated:fire()
				end
			end })
		end
		return self:_finish(control, nil, options)
	end

	-- Days, hours, minutes and seconds that are left. The value is in seconds. finished runs once, at the end.
	function Group:countdown(label: string, options)
		options = if options then table.clone(options) else {}
		options.save = false
		local window = self.window
		local frame, top = titled(self, "Countdown", label, 62)
		local texts = {}
		for i, name in { "Days", "Hours", "Minutes", "Seconds" } do
			local box = new("Frame", { Position = UDim2.new((i - 1) / 4, if i > 1 then 4 else 0, 0, top), Size = UDim2.new(0.25, if i > 1 then -4 else 0, 0, 58), BackgroundTransparency = 0, Parent = frame }, { Util.corner(9) })
			window.painter:bind(box, { BackgroundColor3 = "field", BackgroundTransparency = "fieldT" })
			texts[i] = window:_text(box, "", { Position = UDim2.fromOffset(0, 6), Size = UDim2.new(1, 0, 0, 30), TextSize = 22, FontFace = window.bold, TextXAlignment = MIDDLE }, "text")
			self:_label(box, name, { Position = UDim2.fromOffset(0, 36), Size = UDim2.new(1, 0, 0, 16), TextSize = 11, TextXAlignment = MIDDLE }, "faint")
		end
		local ends = 0
		local control = self:_control(label, frame, options, {
			_normalize = function(_, value)
				return math.clamp(finite(value, 0), 0, 8640000)
			end,
			_render = function(c)
				local left = math.ceil(c.value)
				for i, part in { left // 86400, left // 3600 % 24, left // 60 % 60, left % 60 } do
					local text = string.format("%02d", part)
					if texts[i].Text ~= text then
						texts[i].Text = text
					end
				end
			end,
		})
		control.finished = Util.signal()
		if options.finished then
			control.finished:connect(options.finished)
		end
		local set = control.set
		control.set = function(c, value, silent)
			ends = os.clock() + math.clamp(finite(value, 0), 0, 8640000)
			return set(c, value, silent)
		end
		self:_finish(control, options.value, options)
		ends = os.clock() + control.value
		every(frame, function()
			if control.value > 0 then
				control.value = math.max(0, ends - os.clock())
				control:_render(false)
				if control.value == 0 then
					control.changed:fire(0)
					control.finished:fire()
				end
			end
		end)
		return control
	end

	-- A QR code for up to 666 bytes. Roblox doesn't allow links to every site: use it for codes and Roblox links.
	function Group:qr(label: string, options)
		options = options or {}
		local size = math.clamp(finite(options.size, 150), 60, 600)
		local frame = self:_row("Qr", size + (if label == "" then 0 else 22))
		local paper = new("Frame", { AnchorPoint = Vector2.new(0.5, 0), Position = UDim2.fromScale(0.5, 0), Size = UDim2.fromOffset(size, size), BackgroundTransparency = 0, BackgroundColor3 = Color3.new(1, 1, 1), Parent = frame }, { Util.corner(8) })
		if label ~= "" then
			self:_label(frame, label, { Position = UDim2.new(0, 0, 1, -20), Size = UDim2.new(1, 0, 0, 20), TextXAlignment = MIDDLE, TextTruncate = CUT })
		end
		local control = self:_control(label, frame, options)
		control.set = function(c, value)
			c.value = tostring(value or "")
			for _, child in paper:GetChildren() do
				if child.Name == "Dark" then
					child:Destroy()
				end
			end
			local n, rows = Qr(c.value)
			if not rows then
				return c
			end
			local cell = 1 / (n + 6)
			for y, row in rows do
				local x = 1
				while x <= n do
					local last = x
					while row[last + 1] and row[x] do
						last += 1
					end
					if row[x] then -- one frame for a whole run of dark modules
						new("Frame", { Name = "Dark", Position = UDim2.fromScale((x + 2) * cell, (y + 2) * cell), Size = UDim2.new((last - x + 1) * cell, 0, cell, 1), BackgroundTransparency = 0, BackgroundColor3 = Color3.new(), Parent = paper })
					end
					x = last + 1
				end
			end
			return c
		end
		return control:set(options.value)
	end

	-- ---- Shapes, drawings and particles --------------------------------------------------------------------------

	local function straight(points)
		local list = {}
		for i, p in points do
			list[i] = Path2DControlPoint.new(UDim2.fromScale(p[1], p[2]), UDim2.new(), UDim2.new())
		end
		return list
	end
	local HEART = "M12 21C6 16 2 12.5 2 8A5 5 0 0 1 12 6.5A5 5 0 0 1 22 8C22 12.5 18 16 12 21Z"
	-- Kinds: box, ellipse, triangle, star, polygon, heart, cross and ring. Options: height, color, color2, edge, line, radius,
	-- points, inner (0 to 1) and turn. Roblox can only fill boxes and ellipses: the others are drawn as thick lines.
	function Group:shape(kind: string, options)
		options = options or {}
		local window = self.window
		local frame = self:_row("Shape", options.height or 120)
		local control = self:_control(kind, frame, options)
		if kind == "box" or kind == "ellipse" or kind == "ring" then
			local ring = kind == "ring"
			local body = new("Frame", { Name = "Body", Size = UDim2.fromScale(1, 1), BackgroundTransparency = if ring then 1 else 0, Parent = frame }, { Util.corner(if kind == "box" then options.radius or 0 else -1) })
			local surface = body
			if ring then
				local thick = 10
				body.Position, body.Size = UDim2.fromOffset(thick / 2, thick / 2), UDim2.new(1, -thick, 1, -thick)
				surface = new("UIStroke", { Thickness = thick, Parent = body })
				window.painter:bind(surface, { Color = options.color or "accent" })
			else
				window.painter:bind(body, { BackgroundColor3 = if options.color2 then function()
					return Color3.new(1, 1, 1)
				end else options.color or "accent" })
			end
			if options.color2 and not ring then
				new("UIGradient", { Color = ColorSequence.new(options.color or window.theme.accent, options.color2), Rotation = options.turn or 90, Parent = body })
			end
			if (options.line or 0) > 0 and not ring then
				window.painter:bind(new("UIStroke", { Thickness = options.line, Parent = body }), { Color = options.edge or "text" })
			end
			return control
		end
		local square = new("Frame", { Name = "Body", AnchorPoint = CENTER, Position = UDim2.fromScale(0.5, 0.5), Size = UDim2.new(1, -8, 1, -8), Parent = frame })
		local line = new("Path2D", { Thickness = math.max(3, options.line or 0) * window._scale, Parent = square })
		window.painter:bind(line, { Color3 = options.color or "accent" })
		if kind == "heart" then
			line:SetControlPoints(Path.points((Path.parse(HEART) :: any)[1], 24))
			return control
		end
		local points = {}
		if kind == "cross" then
			local a, b = 0.33, 0.67
			points = { { a, 0 }, { b, 0 }, { b, a }, { 1, a }, { 1, b }, { b, b }, { b, 1 }, { a, 1 }, { a, b }, { 0, b }, { 0, a }, { a, a }, { a, 0 } }
		else
			local star = kind == "star"
			local corners = if kind == "triangle" then 3 else math.clamp(math.floor(finite(options.points, 5)), 3, 24)
			local count = if star then corners * 2 else corners
			local inner = math.clamp(finite(options.inner, 0.45), 0.02, 0.98)
			for i = 0, count do
				local a = math.rad(-90 + i * 360 / count)
				local far = if star and i % 2 == 1 then 0.5 * inner else 0.5
				points[i + 1] = { 0.5 + math.cos(a) * far, 0.5 + math.sin(a) * far }
			end
		end
		line:SetControlPoints(straight(points))
		return control
	end

	-- Lines of a drawing: { { color = Color3, width = 4, points = { { 0.1, 0.2 }, { 0.5, 0.6 } } } }, from 0 to 1 across and down.
	function Group:drawing(strokes, options)
		options = options or {}
		local window = self.window
		local frame = self:_row("Drawing", options.height or 180)
		for order, stroke in strokes do
			local points = stroke.points
			local count = math.min(#points, 200)
			if count == 1 then
				new("Frame", { AnchorPoint = CENTER, Position = UDim2.fromScale(points[1][1], points[1][2]), Size = UDim2.fromOffset(stroke.width, stroke.width), BackgroundTransparency = 0, BackgroundColor3 = stroke.color, ZIndex = order, Parent = frame }, { Util.corner(-1) })
			end
			-- a Path2D takes a limited number of points, so a long line gets several
			local from = 1
			while from < count do
				local last = math.min(count, from + 39)
				local part = {}
				for i = from, last do
					local at = points[i]
					local before, after = points[math.max(1, i - 1)], points[math.min(count, i + 1)]
					local dx, dy = (after[1] - before[1]) / 6, (after[2] - before[2]) / 6
					table.insert(part, Path2DControlPoint.new(UDim2.fromScale(at[1], at[2]), UDim2.fromScale(-dx, -dy), UDim2.fromScale(dx, dy)))
				end
				local line = new("Path2D", { Color3 = stroke.color, Thickness = stroke.width * window._scale, ZIndex = order, Parent = frame })
				line:SetControlPoints(part)
				from = last
			end
		end
		return self:_control("drawing", frame, options)
	end

	-- Small things that fly. Options: amount, life, speed, way (degrees), spread, fall, drag, size, last (size at the end), vary,
	-- area, sway, spin, color, color2, shape ("dot", "square", "streak" ...) and height. The value is how strong it is, 0 to 100.
	function Group:particles(options)
		options = options or {}
		local function get(name: string, usual: number): number
			return finite(options[name], usual)
		end
		local most = math.clamp(math.floor(get("amount", 60)), 1, 150) -- frames cost more than on the desktop
		local life, speed, way, spread = math.max(0.1, get("life", 1.6)), get("speed", 120), get("way", 270), get("spread", 60)
		local fall, drag, first, last = get("fall", 0), get("drag", 0), get("size", 7), get("last", 0)
		local vary, area, sway, spin = get("vary", 40) / 100, get("area", 0) / 100, get("sway", 0), get("spin", 0)
		local a, b = options.color or Color3.fromRGB(255, 194, 71), options.color2 or Color3.fromRGB(255, 77, 77)
		local fadeA, fadeB = get("fade", 0), get("fade2", 0)
		local shape = options.shape or "dot"
		local frame = self:_row("Particles", options.height or 160)
		local random = Random.new(get("seed", 7))
		local list = {}
		for i = 1, most do
			local dot = new("Frame", { AnchorPoint = CENTER, Visible = false, Parent = frame }, { Util.corner(if shape == "square" then 2 else -1) })
			local ring = if shape == "ring" then new("UIStroke", { Thickness = 1.5, Parent = dot }) else nil
			list[i] = { frame = dot, ring = ring, u = random:NextNumber(), small = 1 - vary * random:NextNumber(), turn = random:NextNumber(0, 360), side = if random:NextNumber() > 0.5 then 1 else -1 }
		end
		local function start(p)
			p.way = math.rad(way + (random:NextNumber() - 0.5) * spread)
			p.speed = speed * (0.6 + 0.8 * random:NextNumber())
			p.x, p.y = (random:NextNumber() - 0.5) * area, (random:NextNumber() - 0.5) * area
		end
		for _, p in list do
			start(p)
		end
		local control = self:_control("particles", frame, options, {
			_normalize = function(_, value)
				return math.clamp(finite(value, 100), 0, 100)
			end,
		})
		local function step(dt: number)
			local count = math.floor(most * control.value / 100 + 0.5)
			for i, p in list do
				local dot = p.frame
				p.u += dt / life
				if p.u >= 1 then
					p.u %= 1
					start(p)
				end
				local age = p.u * life
				local size = math.max(0, first + (last - first) * p.u) * p.small
				dot.Visible = i <= count and size > 0.3
				if dot.Visible then
					local d = if drag > 0.01 then (1 - math.exp(-drag * age)) / drag else age
					local x = math.cos(p.way) * p.speed * d + math.sin(age * 4 + i) * sway
					local y = math.sin(p.way) * p.speed * d + 0.5 * fall * age * age
					local color = a:Lerp(b, p.u)
					local seen = 1 - (1 - (fadeA + (fadeB - fadeA) * p.u)) * math.min(1, p.u * 12, (1 - p.u) * 5)
					dot.Position = UDim2.new(0.5 + p.x, x, 0.5 + p.y, y)
					dot.Size = if shape == "streak" then UDim2.fromOffset(size * 2 + p.speed * 0.05, math.max(1, size * 0.7)) else UDim2.fromOffset(size, size)
					dot.Rotation = if shape == "streak" then math.deg(math.atan2(math.sin(p.way) * p.speed + fall * age, math.cos(p.way) * p.speed)) else p.turn + spin * age * p.side
					if p.ring then
						p.ring.Color, p.ring.Transparency = color, seen
					else
						dot.BackgroundColor3, dot.BackgroundTransparency = color, seen
					end
				end
			end
		end
		self:_finish(control, options.value, options)
		step(0)
		every(frame, function(dt)
			if not GuiService.ReducedMotionEnabled then
				step(math.min(dt, 0.1))
			end
		end)
		return control
	end
end
