--!nonstrict
-- A list of controls. Cards, pages, popovers and dialogs are all groups.
local UserInputService = game:GetService("UserInputService")

local Highlight = require(script.Parent.Highlight)
local Path = require(script.Parent.Path)
local Themes = require(script.Parent.Themes)
local Util = require(script.Parent.Util)
local new = Util.new

local HALF = Vector2.new(0.5, 0.5)
local LEVELS = { info = "accent2", success = "success", warning = "warning", error = "danger" }

-- ---- Control: what every method below returns --------------------------------------------------

local Control = {}
Control.__index = Control

-- Changes the value. Runs the changed handlers unless silent is true.
function Control:set(value: any, silent: boolean?)
	value = self:_normalize(value)
	local same = self.value == value and type(value) ~= "table"
	self.value = value
	self:_render(false)
	if not same and not silent then
		self.changed:fire(value)
	end
	return self
end
function Control:setVisible(visible: boolean)
	self._hidden = not visible
	self.frame.Visible = visible and not self._filtered
	return self
end
-- A control that is not enabled is dimmed and ignores input.
function Control:setEnabled(enabled: boolean)
	self._disabled = not enabled
	self.window:_cover(self.frame, not enabled)
	return self
end
-- Shows text when the pointer rests on the control.
function Control:tooltip(text: string)
	self.window:_tooltip(self.frame, text)
	return self
end
-- Adds a gear that opens more options. The function gets a group to fill.
function Control:settings(build: (any) -> ())
	local window = self.window
	assert(self._label, `MeGUI: "{self.label}" has no room for a settings gear`)
	local gear = new("TextButton", {
		Name = "Settings",
		Text = "",
		AutoButtonColor = false,
		AnchorPoint = Vector2.new(1, 0.5),
		Position = UDim2.new(1, -(self._right or 0) - 6, 0, self._line / 2),
		Size = UDim2.fromOffset(24, 24),
		Parent = self.frame,
	})
	local _, paint = window:_icon(gear, "settings", 15, "faint")
	window:_hover(gear, function(over)
		paint(if over then "text" else "faint")
	end)
	gear.Activated:Connect(function()
		if self:_active() then
			window:_popup(gear, 260, function(panel, close)
				local group = window:_group(panel, `{self._path}/settings`)
				group._close = close
				build(group)
			end)
		end
	end)
	return self
end
function Control:_active(): boolean
	return not self._disabled and self._group:_active()
end
function Control:_normalize(value)
	return value
end
function Control:_render(_instant: boolean) end
function Control:_encode()
	return self.value
end
function Control:_decode(value)
	return value
end

-- ---- Group ---------------------------------------------------------------------------------------

local Group = {}
Group.__index = Group

function Group.new(window, list: GuiObject, path: string, parent)
	return setmetatable({ window = window, list = list, controls = {}, rows = {}, _path = path, _parent = parent, _order = 0 }, Group)
end

function Group:_active(): boolean
	return not self._off and (self._parent == nil or self._parent:_active())
end
-- Every control in this group and its rows.
function Group:_all()
	local list = table.clone(self.controls)
	for _, row in self.rows do
		table.move(row.controls, 1, #row.controls, #list + 1, list)
	end
	return list
end
function Group:_next(): number
	self._order += 1
	return self._order
end
function Group:_row(name: string, height: number): Frame
	local row = new("Frame", { Name = name, Size = UDim2.new(1, 0, 0, height), LayoutOrder = self:_next(), Parent = self.list })
	if self._horizontal then
		new("UIFlexItem", { FlexMode = Enum.UIFlexMode.Fill, Parent = row })
	end
	return row
end

-- Finishes a control: value, saving, events.
function Group:_control(label: string, frame: GuiObject, options, methods)
	options = options or {}
	local control = setmetatable({
		label = label,
		frame = frame,
		window = self.window,
		changed = Util.signal(),
		_group = self,
		_line = 30,
	}, Control)
	for name, method in methods or {} do
		(control :: any)[name] = method
	end
	if options.changed then
		control.changed:connect(options.changed)
	end
	control._path = self.window:_register(control, options.id or `{self._path}/{label}`, methods ~= nil and methods._normalize ~= nil and options.save ~= false)
	table.insert(self.controls, control)
	return control
end
function Group:_finish(control, value, options)
	control.value = control:_normalize(value)
	control:_render(true)
	if control._pending ~= nil then
		control:set(control:_decode(control._pending))
		control._pending = nil
	end
	if options and options.tooltip then
		control:tooltip(options.tooltip)
	end
	if options and options.enabled == false then
		control:setEnabled(false)
	end
	return control
end

function Group:_label(parent, text: string, props, token: any?)
	return self.window:_text(parent, text, props, token or "dim")
end

-- A label on the left, with an optional line of small text below it.
function Group:_labelled(name: string, label: string, options, right: number)
	local height = self.window.rowHeight
	local hint = options and options.description
	local frame = self:_row(name, height + (if hint then 16 else 0))
	local text = self:_label(frame, label, { Size = UDim2.new(1, -right - 34, 0, height), TextTruncate = Enum.TextTruncate.AtEnd })
	if hint then
		self:_label(frame, hint, { Position = UDim2.fromOffset(0, height - 6), Size = UDim2.new(1, -right, 0, 16), TextSize = 12, TextTruncate = Enum.TextTruncate.AtEnd }, "faint")
	end
	return frame, text, height
end

-- ---- On and off ------------------------------------------------------------------------------------

local function boolean(value)
	return value == true
end

-- Draws a switch. Returns a function that shows a value.
function Group.switch(window, parent: Instance, position: UDim2)
	local track = new("Frame", { AnchorPoint = Vector2.new(1, 0.5), Position = position, Size = UDim2.fromOffset(36, 20), BackgroundTransparency = 0, Parent = parent }, { Util.corner(-1) })
	local glow = new("UIShadow", { BlurRadius = UDim.new(0, 12), ShowBehindParent = false, Parent = track })
	local knob = new("Frame", { AnchorPoint = Vector2.new(0, 0.5), Size = UDim2.fromOffset(14, 14), BackgroundTransparency = 0, Parent = track }, { Util.corner(-1) })
	local on = false
	window.painter:bind(track, {
		BackgroundColor3 = function(t)
			return if on then t.accent else t.track:Lerp(t.text, 0.12)
		end,
	})
	window.painter:bind(glow, {
		Color = "accent",
		Transparency = function(t)
			return if on then 1 - t.shine else 1
		end,
	})
	window.painter:bind(knob, {
		BackgroundColor3 = function(t)
			return if on then t.onAccent else t.dim
		end,
		Position = function()
			return UDim2.new(0, if on then 19 else 3, 0.5, 0)
		end,
	})
	return function(value: boolean, instant: boolean)
		on = value
		for _, inst in { track, glow, knob } do
			window.painter:update(inst, if instant then 0 else 0.2)
		end
	end
end

function Group:_boolean(name: string, label: string, options, width: number, draw)
	options = options or {}
	local window = self.window
	local frame, text, line = self:_labelled(name, label, options, width)
	local show = draw(frame, line)
	local control
	window.painter:bind(text, {
		TextColor3 = function(t)
			return if control and control.value then t.text else t.dim
		end,
	})
	control = self:_control(label, frame, options, {
		_normalize = function(_, value)
			return boolean(value)
		end,
		_render = function(c, instant)
			show(c.value, instant)
			window.painter:update(text, if instant then 0 else 0.2)
		end,
	})
	control._label, control._right, control._line = text, width, line
	local button = new("TextButton", { Name = "Hit", Text = "", Size = UDim2.fromScale(1, 1), Parent = frame })
	button.Activated:Connect(function()
		if control:_active() then
			control:set(not control.value)
		end
	end)
	return self:_finish(control, options.value, options)
end

function Group:toggle(label: string, options)
	return self:_boolean("Toggle", label, options, 36, function(frame, line)
		return Group.switch(self.window, frame, UDim2.new(1, 0, 0, line / 2))
	end)
end

function Group:checkbox(label: string, options)
	local window = self.window
	return self:_boolean("Checkbox", label, options, 20, function(frame, line)
		local on = false
		local box = new("Frame", { AnchorPoint = Vector2.new(1, 0.5), Position = UDim2.new(1, 0, 0, line / 2), Size = UDim2.fromOffset(20, 20), BackgroundTransparency = 0, Parent = frame }, { Util.corner(6) })
		local edge = new("UIStroke", { Parent = box })
		window.painter:bind(box, {
			BackgroundColor3 = function(t)
				return if on then t.accent else t.track
			end,
		})
		window.painter:bind(edge, {
			Color = "edge",
			Transparency = function(t)
				return if on then 1 else t.edgeT - 0.06
			end,
		})
		local check = window:_icon(box, "check", 14, "onAccent")
		return function(value, instant)
			on = value
			check.Visible = value
			window.painter:update(box, if instant then 0 else 0.15)
			window.painter:update(edge, if instant then 0 else 0.15)
		end
	end)
end

-- One choice of a few, all visible. The label can be empty.
function Group:radio(label: string, options)
	local window = self.window
	local items = assert(options and options.items, "MeGUI: radio needs items")
	local line = window.rowHeight
	local top = if label == "" then 0 else 20
	local frame = self:_row("Radio", top + #items * line)
	if top > 0 then
		self:_label(frame, label, { Size = UDim2.new(1, 0, 0, 20) }, "faint")
	end
	local control
	local marks = {}
	for i, item in items do
		local button = new("TextButton", { Name = item, Text = "", Position = UDim2.fromOffset(0, top + (i - 1) * line), Size = UDim2.new(1, 0, 0, line), Parent = frame })
		local function chosen()
			return control ~= nil and control.value == item
		end
		local ring = new("Frame", { AnchorPoint = Vector2.new(0, 0.5), Position = UDim2.fromScale(0, 0.5), Size = UDim2.fromOffset(18, 18), BackgroundTransparency = 0, Parent = button }, { Util.corner(-1) })
		local edge = new("UIStroke", { Parent = ring })
		window.painter:bind(edge, {
			Color = "text",
			Transparency = function()
				return if chosen() then 1 else 0.8
			end,
		})
		local dot = new("Frame", { AnchorPoint = HALF, Position = UDim2.fromScale(0.5, 0.5), BackgroundTransparency = 0, Parent = ring }, { Util.corner(-1) })
		local text = self:_label(button, item, { Position = UDim2.fromOffset(28, 0), Size = UDim2.new(1, -28, 1, 0) })
		window.painter:bind(ring, {
			BackgroundColor3 = function(t)
				return if chosen() then t.accent else t.track
			end,
		})
		window.painter:bind(dot, {
			BackgroundColor3 = "onAccent",
			Size = function()
				return if chosen() then UDim2.fromOffset(8, 8) else UDim2.fromOffset(0, 0)
			end,
		})
		window.painter:bind(text, {
			TextColor3 = function(t)
				return if chosen() then t.text else t.dim
			end,
		})
		marks[i] = { ring, edge, dot, text }
		button.Activated:Connect(function()
			if control:_active() then
				control:set(item)
			end
		end)
	end
	control = self:_control(label, frame, options, {
		_normalize = function(_, value)
			return if table.find(items, value) then value else items[1]
		end,
		_render = function(_, instant)
			for _, parts in marks do
				for _, inst in parts do
					window.painter:update(inst, if instant then 0 else 0.18)
				end
			end
		end,
	})
	return self:_finish(control, options.value, options)
end

-- ---- Numbers --------------------------------------------------------------------------------------------

local function limits(options)
	local low, high = options.min or 0, options.max or 100
	local step = options.step or 0
	return low, math.max(low, high), step
end
local function snap(value, low, high, step)
	value = tonumber(value) or low
	if value ~= value then
		value = low
	end
	if step > 0 then
		value = low + math.round((value - low) / step) * step
		value = math.round(value * 1e6) / 1e6 -- hides 0.30000000000000004
	end
	return math.clamp(value, low, high)
end
local function formatter(options)
	local step = options.step or 0
	local format = options.format or (if step >= 1 and step % 1 == 0 then "%d" else "%.2f")
	return function(value)
		return string.format(format, value)
	end
end

-- Text that turns into a number the user can type.
function Group:_numberBox(parent, props, onNumber)
	local window = self.window
	local box = window:_text(parent, "", props, "text", "TextBox")
	box.ClearTextOnFocus = false
	box.FocusLost:Connect(function()
		onNumber(tonumber((string.match(box.Text, "[+-]?%d*%.?%d+"))))
	end)
	return box
end

function Group:_bar(frame, y: number)
	local window = self.window
	local hit = new("TextButton", { Name = "Track", Text = "", Position = UDim2.fromOffset(0, y - 11), Size = UDim2.new(1, 0, 0, 22), Parent = frame })
	local track = new("Frame", { AnchorPoint = Vector2.new(0, 0.5), Position = UDim2.fromScale(0, 0.5), Size = UDim2.new(1, 0, 0, 5), BackgroundTransparency = 0, Parent = hit }, { Util.corner(-1) })
	window.painter:bind(track, {
		BackgroundColor3 = function(t)
			return t.track:Lerp(t.text, 0.06)
		end,
	})
	local fill = new("Frame", { BackgroundTransparency = 0, BackgroundColor3 = Color3.new(1, 1, 1), Parent = track }, { Util.corner(-1) })
	window.painter:bind(new("UIGradient", { Parent = fill }), {
		Color = function(t)
			return ColorSequence.new(t.accent, t.accent2)
		end,
	})
	window.painter:bind(new("UIShadow", { BlurRadius = UDim.new(0, 10), ShowBehindParent = false, Parent = fill }), {
		Color = "accent",
		Transparency = function(t)
			return 1 - t.shine * 0.8
		end,
	})
	return hit, track, fill
end
function Group:_knob(track)
	local knob = new("Frame", { AnchorPoint = HALF, Size = UDim2.fromOffset(14, 14), BackgroundTransparency = 0, BackgroundColor3 = Color3.new(1, 1, 1), ZIndex = 2, Parent = track }, {
		Util.corner(-1),
		new("UIShadow", { BlurRadius = UDim.new(0, 6), Transparency = 0.6, Offset = UDim2.fromOffset(0, 1) }),
	})
	return knob
end

function Group:slider(label: string, options)
	options = options or {}
	local window = self.window
	local low, high, step = limits(options)
	local text = formatter(options)
	local frame = self:_row("Slider", 44)
	self:_label(frame, label, { Size = UDim2.new(1, -90, 0, 24), TextTruncate = Enum.TextTruncate.AtEnd })
	local hit, track, fill = self:_bar(frame, 34)
	local knob = self:_knob(track)
	local control
	local box = self:_numberBox(frame, { AnchorPoint = Vector2.new(1, 0), Position = UDim2.fromScale(1, 0), Size = UDim2.fromOffset(86, 24), TextXAlignment = Enum.TextXAlignment.Right }, function(value)
		if value and control:_active() then
			control:set(value)
		end
		control:_render(false)
	end)
	control = self:_control(label, frame, options, {
		_normalize = function(_, value)
			return snap(value, low, high, step)
		end,
		_render = function(c, instant)
			local at = if high > low then (c.value - low) / (high - low) else 0
			local seconds = if instant or c._dragging then 0 else 0.18
			Util.tween(fill, seconds, { Size = UDim2.fromScale(at, 1) })
			Util.tween(knob, seconds, { Position = UDim2.fromScale(at, 0.5) })
			if not box:IsFocused() then
				box.Text = text(c.value)
			end
		end,
	})
	window:_drag(hit, control, function(position)
		control._dragging = true
		control:set(low + (high - low) * math.clamp((position.X - track.AbsolutePosition.X) / math.max(1, track.AbsoluteSize.X), 0, 1))
	end, function()
		control._dragging = false
	end)
	window:_arrows(hit, control, function(direction)
		control:set(control.value + direction * (if step > 0 then step else (high - low) / 50))
	end)
	return self:_finish(control, options.value or low, options)
end

-- Two ends of a range. The value is { low, high }.
function Group:range(label: string, options)
	options = options or {}
	local window = self.window
	local low, high, step = limits(options)
	local text = formatter(options)
	local frame = self:_row("Range", 44)
	self:_label(frame, label, { Size = UDim2.new(1, -140, 0, 24), TextTruncate = Enum.TextTruncate.AtEnd })
	local readout = self:_label(frame, "", { AnchorPoint = Vector2.new(1, 0), Position = UDim2.fromScale(1, 0), Size = UDim2.fromOffset(140, 24), TextXAlignment = Enum.TextXAlignment.Right }, "text")
	local hit, track, fill = self:_bar(frame, 34)
	local knobs = { self:_knob(track), self:_knob(track) }
	local control
	control = self:_control(label, frame, options, {
		_normalize = function(_, value)
			value = if type(value) == "table" then value else {}
			local a, b = snap(value[1] or low, low, high, step), snap(value[2] or high, low, high, step)
			return { math.min(a, b), math.max(a, b) }
		end,
		_render = function(c, instant)
			local size = math.max(1e-9, high - low)
			local a, b = (c.value[1] - low) / size, (c.value[2] - low) / size
			local seconds = if instant or c._dragging then 0 else 0.18
			Util.tween(fill, seconds, { Position = UDim2.fromScale(a, 0), Size = UDim2.fromScale(b - a, 1) })
			Util.tween(knobs[1], seconds, { Position = UDim2.fromScale(a, 0.5) })
			Util.tween(knobs[2], seconds, { Position = UDim2.fromScale(b, 0.5) })
			readout.Text = `{text(c.value[1])} - {text(c.value[2])}`
		end,
	})
	local held = nil
	window:_drag(hit, control, function(position)
		local at = low + (high - low) * math.clamp((position.X - track.AbsolutePosition.X) / math.max(1, track.AbsoluteSize.X), 0, 1)
		local a, b = control.value[1], control.value[2]
		if not held then
			held = if a == b then (if at > a then 2 else 1) elseif math.abs(at - a) <= math.abs(at - b) then 1 else 2
		end
		control._dragging = true
		local nextValue = if held == 1 then { math.min(at, b), b } else { a, math.max(at, a) }
		nextValue = control:_normalize(nextValue)
		if nextValue[1] ~= a or nextValue[2] ~= b then
			control:set(nextValue)
		end
	end, function()
		held = nil
		control._dragging = false
	end)
	return self:_finish(control, options.value, options)
end

function Group:_field(parent, props)
	local window = self.window
	local field = new("Frame", props)
	field.BackgroundTransparency = 0
	field.Parent = parent
	Util.corner(math.round(window.theme.radius * 0.57)).Parent = field
	window.painter:bind(field, { BackgroundColor3 = "field", BackgroundTransparency = "fieldT" })
	local edge = new("UIStroke", { Parent = field })
	local focused = false
	window.painter:bind(edge, {
		Color = function(t)
			return if focused then t.accent else t.edge
		end,
		Transparency = function(t)
			return if focused then 0.2 else t.edgeT
		end,
	})
	return field, function(value)
		focused = value
		window.painter:update(edge)
	end
end

function Group:number(label: string, options)
	options = options or {}
	local window = self.window
	local low, high = options.min or -math.huge, options.max or math.huge
	local step = options.step or 1
	local text = formatter({ step = step, format = options.format })
	local frame, name, line = self:_labelled("Number", label, options, 116)
	local field, focus = self:_field(frame, { AnchorPoint = Vector2.new(1, 0.5), Position = UDim2.new(1, 0, 0, line / 2), Size = UDim2.fromOffset(116, 28) })
	local control
	local box = self:_numberBox(field, { Position = UDim2.fromOffset(28, 0), Size = UDim2.new(1, -56, 1, 0), TextXAlignment = Enum.TextXAlignment.Center }, function(value)
		focus(false)
		if value and control:_active() then
			control:set(value)
		end
		control:_render(false)
	end)
	box.Focused:Connect(function()
		focus(true)
	end)
	for _, side in { -1, 1 } do
		local button = new("TextButton", { Name = if side < 0 then "Less" else "More", Text = "", Position = UDim2.new(if side < 0 then 0 else 1, if side < 0 then 0 else -28, 0, 0), Size = UDim2.new(0, 28, 1, 0), Parent = field })
		window:_icon(button, if side < 0 then "minus" else "plus", 13, "dim")
		button.Activated:Connect(function()
			if control:_active() then
				control:set(control.value + side * step)
			end
		end)
	end
	control = self:_control(label, frame, options, {
		_normalize = function(_, value)
			value = tonumber(value) or 0
			if value ~= value then
				value = 0
			end
			return math.clamp(math.round(value * 1e6) / 1e6, low, high)
		end,
		_render = function(c)
			if not box:IsFocused() then
				box.Text = text(c.value)
			end
		end,
	})
	control._label, control._right, control._line = name, 116, line
	return self:_finish(control, options.value, options)
end

-- ---- Choices and text ---------------------------------------------------------------------------------------

function Group:_picker(name: string, label: string, options, methods, open)
	local window = self.window
	local frame = self:_row(name, 38)
	local field, focus = self:_field(frame, { Position = UDim2.fromOffset(0, 1), Size = UDim2.new(1, 0, 0, 36) })
	self:_label(field, label, { Position = UDim2.fromOffset(12, 0), Size = UDim2.new(0.5, -12, 1, 0), TextTruncate = Enum.TextTruncate.AtEnd })
	local readout = self:_label(field, "", { Position = UDim2.fromScale(0.4, 0), Size = UDim2.new(0.6, -32, 1, 0), TextXAlignment = Enum.TextXAlignment.Right, TextTruncate = Enum.TextTruncate.AtEnd }, "text")
	local arrows = window:_icon(field, "chevrons", 14, "faint")
	arrows.AnchorPoint, arrows.Position = Vector2.new(1, 0.5), UDim2.new(1, -11, 0.5, 0)
	local button = new("TextButton", { Name = "Open", Text = "", Size = UDim2.fromScale(1, 1), Parent = field })
	local control = self:_control(label, frame, options, methods)
	control._readout = readout
	button.Activated:Connect(function()
		if control:_active() then
			focus(true)
			window:_popup(field, nil, function(panel, close)
				open(control, panel, close)
			end, function()
				focus(false)
			end)
		end
	end)
	return control
end

function Group:_option(panel, order: number, item: string, picked: () -> boolean, onPick)
	local window = self.window
	local button = new("TextButton", { Name = item, Text = "", AutoButtonColor = false, LayoutOrder = order, Size = UDim2.new(1, 0, 0, window.rowHeight + 2), Parent = panel }, { Util.corner(7) })
	local over = false
	window.painter:bind(button, {
		BackgroundColor3 = "text",
		BackgroundTransparency = function()
			return if over then 0.93 else 1
		end,
	})
	local text = window:_text(button, item, { Position = UDim2.fromOffset(10, 0), Size = UDim2.new(1, -38, 1, 0), TextTruncate = Enum.TextTruncate.AtEnd }, function(t)
		return if picked() then t.text else t.dim
	end)
	local check = window:_icon(button, "check", 14, "accent2")
	check.AnchorPoint, check.Position = Vector2.new(1, 0.5), UDim2.new(1, -8, 0.5, 0)
	check.Visible = picked()
	window:_hover(button, function(value)
		over = value
		window.painter:update(button, 0.1)
	end)
	button.Activated:Connect(function()
		onPick()
		if button.Parent then
			check.Visible = picked()
			window.painter:update(text, 0.1)
		end
	end)
end

-- One item of a list. The value is the item. With optional = true it can be nil.
function Group:dropdown(label: string, options)
	local items = table.clone(assert(options and options.items, "MeGUI: dropdown needs items"))
	local control = self:_picker("Dropdown", label, options, {
		_normalize = function(_, value)
			return if table.find(items, value) then value elseif options.optional then nil else items[1]
		end,
		_render = function(c)
			c._readout.Text = tostring(c.value or "")
		end,
		-- Replaces the list. Keeps the value if it is still there.
		setItems = function(c, list)
			items = table.clone(list)
			return c:set(c.value)
		end,
	}, function(control, panel, close)
		for i, item in items do
			self:_option(panel, i, item, function()
				return control.value == item
			end, function()
				close()
				control:set(item)
			end)
		end
	end)
	return self:_finish(control, options.value, options)
end

-- Any items of a list. The value is a set: value["Item"] is true when it is picked.
function Group:multiDropdown(label: string, options)
	local items = table.clone(assert(options and options.items, "MeGUI: multiDropdown needs items"))
	local function names(set)
		local list = {}
		for _, item in items do
			if set[item] then
				table.insert(list, item)
			end
		end
		return list
	end
	local control = self:_picker("MultiDropdown", label, options, {
		-- Takes a set or a list.
		_normalize = function(_, value)
			local set = {}
			for key, on in if type(value) == "table" then value else {} do
				local item = if type(key) == "number" then on else key
				if on and table.find(items, item) then
					set[item] = true
				end
			end
			return set
		end,
		_render = function(c)
			local list = names(c.value)
			c._readout.Text = if #list > 0 then table.concat(list, ", ") else "None"
		end,
		_encode = function(c)
			return names(c.value)
		end,
	}, function(control, panel)
		for i, item in items do
			self:_option(panel, i, item, function()
				return control.value[item] == true
			end, function()
				local set = table.clone(control.value)
				set[item] = if set[item] then nil else true
				control:set(set)
			end)
		end
	end)
	return self:_finish(control, options.value, options)
end

-- A line of text. The value changes when the user leaves the field, or on every key with live = true.
-- password = true shows dots, readOnly = true only shows the text. The label can be empty.
function Group:input(label: string, options)
	options = options or {}
	local top = if label == "" then 0 else 22
	local frame = self:_row("Input", 36 + top)
	if top > 0 then
		self:_label(frame, label, { Size = UDim2.new(1, 0, 0, 20) })
	end
	local field, focus = self:_field(frame, { Position = UDim2.fromOffset(0, top), Size = UDim2.new(1, 0, 0, 34) })
	local box = self.window:_text(field, "", { Position = UDim2.fromOffset(12, 0), Size = UDim2.new(1, -24, 1, 0), ClipsDescendants = true, PlaceholderText = options.placeholder or "" }, "text", "TextBox")
	box.ClearTextOnFocus = false
	self.window.painter:bind(box, { PlaceholderColor3 = "faint" })
	box.TextEditable = options.readOnly ~= true
	if options.password then
		box.TextTransparency = 1
		local dots = self:_label(field, "", { Position = box.Position, Size = box.Size, ClipsDescendants = true }, "text")
		box:GetPropertyChangedSignal("Text"):Connect(function()
			dots.Text = string.rep("•", utf8.len(box.Text) or #box.Text)
		end)
		self.window.painter:bind(box, {
			TextTransparency = function()
				return 1
			end,
		})
	end
	local limit = options.maxLength or 200
	local control
	control = self:_control(label, frame, options, {
		_normalize = function(_, value)
			value = tostring(value or "")
			local cut = if utf8.len(value) and (utf8.len(value) :: number) > limit then utf8.offset(value, limit + 1) else nil
			return if cut then string.sub(value, 1, cut - 1) else value
		end,
		_render = function(c)
			if box.Text ~= c.value then
				box.Text = c.value
			end
		end,
	})
	control.submitted = Util.signal()
	if options.submitted then
		control.submitted:connect(options.submitted)
	end
	box.Focused:Connect(function()
		if control:_active() then
			focus(true)
		else
			box:ReleaseFocus()
		end
	end)
	box:GetPropertyChangedSignal("Text"):Connect(function()
		if box:IsFocused() then
			local text = control:_normalize(box.Text)
			if text ~= box.Text then
				box.Text = text
			elseif options.live then
				control:set(text)
			end
		end
	end)
	box.FocusLost:Connect(function(enter)
		focus(false)
		control:set(box.Text)
		if enter then
			control.submitted:fire(control.value)
		end
	end)
	return self:_finish(control, options.value, options)
end

-- A key or mouse button, as Enum.KeyCode or Enum.UserInputType. nil is none.
-- pressed runs when the player presses it while not typing.
function Group:keybind(label: string, options)
	options = options or {}
	local window = self.window
	local frame, name, line = self:_labelled("Keybind", label, options, 120)
	local field, focus = self:_field(frame, { AnchorPoint = Vector2.new(1, 0.5), Position = UDim2.new(1, 0, 0, line / 2), Size = UDim2.fromOffset(0, 26), AutomaticSize = Enum.AutomaticSize.X })
	new("UISizeConstraint", { MinSize = Vector2.new(44, 0), Parent = field })
	Util.pad(0, 12, 0, 12).Parent = field
	local readout = self:_label(field, "", { AnchorPoint = Vector2.new(0.5, 0), Position = UDim2.fromScale(0.5, 0), Size = UDim2.new(0, 0, 1, 0), AutomaticSize = Enum.AutomaticSize.X, TextXAlignment = Enum.TextXAlignment.Center }, "text")
	local button = new("TextButton", { Name = "Bind", Text = "", AnchorPoint = Vector2.new(1, 0), Position = UDim2.fromScale(1, 0), Size = UDim2.new(0, 120, 0, line), Parent = frame })
	local names = { MouseButton1 = "Mouse 1", MouseButton2 = "Mouse 2", MouseButton3 = "Mouse 3" }
	local control
	control = self:_control(label, frame, options, {
		_normalize = function(_, value)
			return if typeof(value) == "EnumItem" and value ~= Enum.KeyCode.Unknown then value else nil
		end,
		_render = function(c)
			readout.Text = if c._waiting then "Press a key" elseif c.value then names[c.value.Name] or c.value.Name else "None"
		end,
		_encode = function(c)
			return if c.value then `{c.value.EnumType}.{c.value.Name}` else "None"
		end,
		_decode = function(_, text)
			local kind, key = string.match(tostring(text), "^(%a+)%.(%w+)$")
			local ok, item = pcall(function()
				return (Enum :: any)[kind][key]
			end)
			return if ok then item else nil
		end,
	})
	control._label, control._right, control._line = name, 120, line
	control.pressed = Util.signal()
	if options.pressed then
		control.pressed:connect(options.pressed)
	end
	button.Activated:Connect(function()
		if control:_active() and not control._waiting then
			-- wait a moment, so the click that opened this is not taken as the key
			task.defer(function()
				control._waiting = true
				window._capturing = control
				focus(true)
				control:_render(false)
			end)
		end
	end)
	window:_connect(UserInputService.InputBegan, function(input, processed)
		local key = if input.KeyCode ~= Enum.KeyCode.Unknown then input.KeyCode elseif names[input.UserInputType.Name] then input.UserInputType else nil
		if control._waiting then
			if key == nil and input.UserInputType ~= Enum.UserInputType.Touch then
				return
			end
			control._waiting = false
			task.defer(function()
				if window._capturing == control then
					window._capturing = nil
				end
			end)
			focus(false)
			if key ~= Enum.KeyCode.Escape and input.UserInputType ~= Enum.UserInputType.Touch then
				control:set(if key == Enum.KeyCode.Backspace or key == Enum.KeyCode.Delete then nil else key)
			end
			control:_render(false)
		elseif not processed and key and key == control.value and not window._capturing and control:_active() and not UserInputService:GetFocusedTextBox() then
			control.pressed:fire()
		end
	end)
	return self:_finish(control, options.value, options)
end

function Group:color(label: string, options)
	options = options or {}
	local window = self.window
	local frame, name, line = self:_labelled("Color", label, options, 100)
	local readout = self:_label(frame, "", { AnchorPoint = Vector2.new(1, 0), Position = UDim2.new(1, -32, 0, 0), Size = UDim2.fromOffset(80, line), TextXAlignment = Enum.TextXAlignment.Right, TextSize = 13 })
	local swatch = new("Frame", { AnchorPoint = Vector2.new(1, 0.5), Position = UDim2.new(1, 0, 0, line / 2), Size = UDim2.fromOffset(22, 22), BackgroundTransparency = 0, Parent = frame }, { Util.corner(-1) })
	local button = new("TextButton", { Name = "Open", Text = "", AnchorPoint = Vector2.new(1, 0), Position = UDim2.fromScale(1, 0), Size = UDim2.new(0, 110, 0, line), Parent = frame })
	local control
	local refresh = nil
	local hue, saturation, brightness = 0, 0, 1 -- kept here, because gray has no hue
	control = self:_control(label, frame, options, {
		_normalize = function(_, value)
			return if typeof(value) == "Color3" then value else Color3.new(1, 1, 1)
		end,
		_render = function(c)
			if Color3.fromHSV(hue, saturation, brightness) ~= c.value then
				local h, s, v = c.value:ToHSV()
				hue, saturation, brightness = if s > 0 and v > 0 then h else hue, s, v
			end
			swatch.BackgroundColor3 = c.value
			readout.Text = "#" .. string.upper(c.value:ToHex())
			if refresh then
				refresh()
			end
		end,
		_encode = function(c)
			return "#" .. c.value:ToHex()
		end,
		_decode = function(_, text)
			local ok, color = pcall(Color3.fromHex, tostring(text))
			return if ok then color else nil
		end,
	})
	control._label, control._right, control._line = name, 100, line
	button.Activated:Connect(function()
		if not control:_active() then
			return
		end
		window:_popup(swatch, 232, function(panel)
			local square = new("TextButton", { Name = "Shade", Text = "", AutoButtonColor = false, LayoutOrder = 1, Size = UDim2.new(1, 0, 0, 150), BackgroundTransparency = 0, Parent = panel }, { Util.corner(8) })
			local function shade(color, rotation)
				new("Frame", { Size = UDim2.fromScale(1, 1), BackgroundTransparency = 0, BackgroundColor3 = color, Parent = square }, {
					Util.corner(8),
					new("UIGradient", { Rotation = rotation, Transparency = NumberSequence.new(0, 1) }),
				})
			end
			shade(Color3.new(1, 1, 1), 0)
			shade(Color3.new(0, 0, 0), -90)
			local function handle(parent)
				return new("Frame", { AnchorPoint = HALF, Size = UDim2.fromOffset(14, 14), BackgroundTransparency = 0, ZIndex = 3, Parent = parent }, {
					Util.corner(-1),
					new("UIStroke", { Color = Color3.new(1, 1, 1), Thickness = 2 }),
				})
			end
			local point = handle(square)
			local keys = {}
			for i = 0, 6 do
				keys[i + 1] = ColorSequenceKeypoint.new(i / 6, Color3.fromHSV(i / 6 % 1, 1, 1))
			end
			local bar = new("TextButton", { Name = "Hue", Text = "", AutoButtonColor = false, LayoutOrder = 2, Size = UDim2.new(1, 0, 0, 14), BackgroundTransparency = 0, BackgroundColor3 = Color3.new(1, 1, 1), Parent = panel }, {
				Util.corner(-1),
				new("UIGradient", { Color = ColorSequence.new(keys) }),
			})
			local slot = handle(bar)
			local holder = new("Frame", { LayoutOrder = 3, Size = UDim2.new(1, 0, 0, 32), Parent = panel })
			local field, focus = self:_field(holder, { Size = UDim2.fromScale(1, 1) })
			local box = window:_text(field, "", { Position = UDim2.fromOffset(10, 0), Size = UDim2.new(1, -20, 1, 0) }, "text", "TextBox")
			box.ClearTextOnFocus = false
			box.Focused:Connect(function()
				focus(true)
			end)
			box.FocusLost:Connect(function()
				focus(false)
				local ok, color = pcall(Color3.fromHex, box.Text)
				if ok then
					control:set(color)
				end
				control:_render(false)
			end)
			refresh = function()
				square.BackgroundColor3 = Color3.fromHSV(hue, 1, 1)
				point.Position = UDim2.fromScale(saturation, 1 - brightness)
				point.BackgroundColor3 = control.value
				slot.Position = UDim2.fromScale(hue, 0.5)
				slot.BackgroundColor3 = Color3.fromHSV(hue, 1, 1)
				box.Text = readout.Text
			end
			refresh()
			local function at(gui, position)
				local p = (Vector2.new(position.X, position.Y) - gui.AbsolutePosition) / gui.AbsoluteSize
				return math.clamp(p.X, 0, 1), math.clamp(p.Y, 0, 1)
			end
			local function apply()
				local color = Color3.fromHSV(hue, saturation, brightness)
				if color == control.value then
					refresh()
				else
					control:set(color)
				end
			end
			window:_drag(square, control, function(position)
				local x, y = at(square, position)
				saturation, brightness = x, 1 - y
				apply()
			end)
			window:_drag(bar, control, function(position)
				hue = math.min(at(bar, position), 0.999)
				apply()
			end)
		end, function()
			refresh = nil
		end)
	end)
	return self:_finish(control, options.value, options)
end

-- ---- Buttons and text -------------------------------------------------------------------------------------------

-- style is "default", "accent", "ghost" or "danger".
-- Controls with which players change the look of the window. options.parts: theme, accent, window, card, text (all by
-- default). options.themes: offer only these. window:save() keeps what they chose.
local LOOK = { theme = "Theme", accent = "Accent", window = "Window", card = "Cards", text = "Text" }
function Group:look(options)
	options = options or {}
	local window = self.window
	local controls = {}
	local function choose(part: string, value: any)
		local look = window:look()
		look[part] = value
		if part == "theme" then -- a new theme starts with its own colors
			look = { theme = value }
		end
		window:setLook(look)
	end
	for _, part in options.parts or { "theme", "accent", "window", "card", "text" } do
		local label = assert(LOOK[part], `MeGUI: there is no part "{part}" of a look`)
		local settings = {
			save = false,
			id = `{self._path}/look/{part}`,
			value = if part == "theme" then window._look.theme or window.themeName else window.theme[part],
			items = if part == "theme" then options.themes or Themes.order else nil,
			optional = true, -- the theme of the program may not be one of them
			changed = function(value)
				choose(part, value)
			end,
		}
		controls[part] = if part == "theme" then self:dropdown(label, settings) else self:color(label, settings)
	end
	local reset = self:button("Reset", {
		icon = "refresh",
		activated = function()
			window:setLook(nil)
		end,
	})
	local stop = window.themeChanged:connect(function(name)
		for part, control in controls do
			control:set(if part == "theme" then name else window.theme[part], true)
		end
	end)
	reset.frame.Destroying:Once(stop)
	return reset
end

function Group:button(label: string, options)
	if type(options) == "function" then
		options = { activated = options }
	end
	options = options or {}
	local window = self.window
	local style = options.style or "default"
	local frame = self:_row("Button", 36)
	local button = new("TextButton", { Name = label, Text = "", AutoButtonColor = false, Size = UDim2.fromScale(1, 1), Parent = frame }, { Util.corner(math.round(window.theme.radius * 0.57)) })
	local over = 0
	local accent = style == "accent"
	window.painter:bind(button, {
		BackgroundColor3 = function(t)
			return if accent then Color3.new(1, 1, 1) elseif style == "danger" then t.danger else t.field:Lerp(t.text, over * 0.08)
		end,
		BackgroundTransparency = function(t)
			return if accent then over * 0.1 elseif style == "danger" then 0.82 - over * 0.1 elseif style == "ghost" then 1 - over * 0.6 else t.fieldT
		end,
	})
	if accent then
		window.painter:bind(new("UIGradient", { Rotation = 90, Parent = button }), {
			Color = function(t)
				return ColorSequence.new(t.accent2, t.accent)
			end,
		})
		window.painter:bind(new("UIShadow", { BlurRadius = UDim.new(0, 16), ShowBehindParent = false, Parent = button }), {
			Color = "accent",
			Transparency = function(t)
				return 1 - t.shine * 0.7
			end,
		})
	elseif style ~= "ghost" then
		window.painter:bind(new("UIStroke", { ApplyStrokeMode = Enum.ApplyStrokeMode.Border, Parent = button }), {
			Color = if style == "danger" then "danger" else "edge",
			Transparency = function(t)
				return if style == "danger" then 0.55 else t.edgeT
			end,
		})
	end
	local ink = if accent then "onAccent" elseif style == "danger" then "danger" else "text"
	local center = new("Frame", { Size = UDim2.fromScale(1, 1), Parent = button }, {
		Util.list(8, { FillDirection = Enum.FillDirection.Horizontal, HorizontalAlignment = Enum.HorizontalAlignment.Center, VerticalAlignment = Enum.VerticalAlignment.Center }),
	})
	if options.icon then
		window:_icon(center, options.icon, 16, ink)
	end
	local text = window:_text(center, label, { LayoutOrder = 2, Size = UDim2.fromScale(0, 1), AutomaticSize = Enum.AutomaticSize.X }, ink)
	local control = self:_control(label, frame, options)
	control.activated = Util.signal()
	if options.activated then
		control.activated:connect(options.activated)
	end
	control.setText = function(c, value)
		text.Text = value
		return c
	end
	window:_hover(button, function(value)
		over = if value then 1 else 0
		window.painter:update(button, 0.12)
	end)
	button.Activated:Connect(function()
		if control:_active() then
			control.activated:fire()
		end
	end)
	return self:_finish(control, nil, options)
end

-- Text that wraps. color is a theme color such as "dim", or a Color3.
function Group:text(text: string, options)
	options = options or {}
	local color = options.color or "dim"
	local label = self.window:_text(self.list, text, {
		LayoutOrder = self:_next(),
		Size = UDim2.fromScale(1, 0),
		AutomaticSize = Enum.AutomaticSize.Y,
		TextWrapped = true,
		TextYAlignment = Enum.TextYAlignment.Top,
		RichText = options.rich == true,
		TextSize = options.size or 14,
	}, if typeof(color) == "Color3" then function()
		return color
	end else color)
	local control = self:_control(text, label, options)
	control.setText = function(c, value)
		label.Text = value
		return c
	end
	return control
end

function Group:heading(text: string)
	local control = self:text(text, { color = "text", size = 16 })
	control.frame.FontFace = self.window.bold
	return control
end

function Group:separator()
	local frame = self:_row("Separator", 9)
	self.window.painter:bind(new("Frame", { Position = UDim2.fromOffset(0, 4), Size = UDim2.new(1, 0, 0, 1), Parent = frame }), { BackgroundColor3 = "edge", BackgroundTransparency = "edgeT" })
	return self
end

-- A small colored label. level is "info", "success", "warning" or "error".
function Group.pill(window, parent, props)
	local level = "info"
	local function color(t)
		return t[LEVELS[level] or "accent2"]
	end
	local pill = new("Frame", props)
	pill.AutomaticSize = Enum.AutomaticSize.X
	pill.BackgroundTransparency = 0.84
	pill.Parent = parent
	Util.corner(6).Parent = pill
	Util.pad(0, 8, 0, 8).Parent = pill
	window.painter:bind(pill, { BackgroundColor3 = color })
	local text = window:_text(pill, "", { Size = UDim2.fromScale(0, 1), AutomaticSize = Enum.AutomaticSize.X, TextSize = 13, FontFace = window.bold }, color)
	return pill, function(value: string, newLevel: string?)
		text.Text = value
		level = newLevel or level
		pill.Visible = value ~= ""
		window.painter:update(pill, 0)
		window.painter:update(text, 0)
	end
end

function Group:badge(label: string, options)
	options = options or {}
	local frame, name, line = self:_labelled("Badge", label, options, 100)
	local _, show = Group.pill(self.window, frame, { AnchorPoint = Vector2.new(1, 0.5), Position = UDim2.new(1, 0, 0, line / 2), Size = UDim2.fromOffset(0, 22) })
	local control = self:_control(label, frame, options)
	control._label, control._right, control._line = name, 100, line
	control.set = function(c, value, level)
		c.value = value
		show(tostring(value), level)
		return c
	end
	return control:set(options.value or "", options.level or "info")
end

-- value goes from 0 to 1.
function Group:progress(label: string, options)
	options = options or {}
	local frame = self:_row("Progress", 38)
	self:_label(frame, label, { Size = UDim2.new(1, -60, 0, 24), TextTruncate = Enum.TextTruncate.AtEnd })
	local readout = self:_label(frame, "", { AnchorPoint = Vector2.new(1, 0), Position = UDim2.fromScale(1, 0), Size = UDim2.fromOffset(60, 24), TextXAlignment = Enum.TextXAlignment.Right }, "text")
	local hit, _, fill = self:_bar(frame, 31)
	hit.Active, hit.Selectable, hit.Interactable = false, false, false
	local control = self:_control(label, frame, options)
	control._normalize = function(_, value)
		return math.clamp(tonumber(value) or 0, 0, 1)
	end
	control._render = function(c, instant)
		Util.tween(fill, if instant then 0 else 0.3, { Size = UDim2.fromScale(c.value, 1) })
		readout.Text = `{math.round(c.value * 100)}%`
	end
	return self:_finish(control, options.value, options)
end

function Group:image(image: string, options)
	options = options or {}
	local frame = self:_row("Image", options.height or 140)
	new("ImageLabel", { Size = UDim2.fromScale(1, 1), Image = image, ScaleType = options.scaleType or Enum.ScaleType.Crop, Parent = frame }, { Util.corner(8) })
	return self:_control(image, frame, options)
end

-- An empty frame to fill with your own UI.
function Group:custom(height: number): Frame
	return self:_row("Custom", height)
end

-- Children of the returned group share one line equally.
function Group:row()
	local frame = new("Frame", { Name = "Row", Size = UDim2.fromScale(1, 0), AutomaticSize = Enum.AutomaticSize.Y, LayoutOrder = self:_next(), Parent = self.list }, {
		Util.list(10, { FillDirection = Enum.FillDirection.Horizontal, HorizontalFlex = Enum.UIFlexAlignment.Fill }),
	})
	local group = Group.new(self.window, frame, self._path, self)
	group._horizontal = true
	table.insert(self.rows, group)
	return group
end

-- ---- Data ------------------------------------------------------------------------------------------------------------

local function plot(window, parent, token, thickness)
	local line = new("Path2D", { Thickness = thickness, Parent = parent })
	window.painter:bind(line, { Color3 = token })
	return function(values, low, high)
		local count = math.min(#values, 48)
		local points = {}
		for i = 1, count do
			local value = values[if count > 1 then math.round(1 + (i - 1) * (#values - 1) / (count - 1)) else 1]
			points[i] = math.clamp((value - low) / math.max(1e-9, high - low), 0, 1)
		end
		line.Visible = count > 1
		if count > 1 then
			line:SetControlPoints(Path.points(Path.line(points), 1))
		end
	end
end
local function bounds(values, low, high, fromZero)
	if low and high then
		return low, high
	end
	local a, b = math.huge, -math.huge
	for _, value in values do
		a, b = math.min(a, value), math.max(b, value)
	end
	if a > b then
		a, b = 0, 1
	end
	if fromZero then
		a = math.min(a, 0)
	end
	local room = if b > a then (b - a) * 0.08 else 1
	return low or (if fromZero and a == 0 then 0 else a - room), high or b + room
end
local function short(value: number): string
	local size = math.abs(value)
	if size >= 1e9 then
		return string.format("%.1fB", value / 1e9)
	elseif size >= 1e6 then
		return string.format("%.1fM", value / 1e6)
	elseif size >= 1e4 then
		return string.format("%.1fk", value / 1e3)
	end
	return string.format(if size >= 20 then "%.0f" else "%.1f", value)
end

-- A tile with a big value. history draws a small line.
function Group:stat(label: string, options)
	options = options or {}
	local window = self.window
	local frame = self:_row("Stat", 86)
	window:_panel(frame)
	self:_label(frame, label, { Position = UDim2.fromOffset(14, 10), Size = UDim2.new(1, -90, 0, 20), TextTruncate = Enum.TextTruncate.AtEnd })
	local value = self:_label(frame, "", { Position = UDim2.fromOffset(14, 38), Size = UDim2.new(0.6, -14, 0, 34), TextSize = 24, FontFace = window.bold }, "text")
	local _, show = Group.pill(window, frame, { AnchorPoint = Vector2.new(1, 0), Position = UDim2.new(1, -12, 0, 10), Size = UDim2.fromOffset(0, 20) })
	local draw = plot(window, new("Frame", { AnchorPoint = Vector2.new(1, 0), Position = UDim2.new(1, -14, 0, 42), Size = UDim2.new(0.38, 0, 0, 28), Parent = frame }), "accent2", 2)
	local control = self:_control(label, frame, options)
	-- Only changes what you pass.
	control.set = function(c, new_)
		if new_.value ~= nil then
			c.value = new_.value
			value.Text = tostring(new_.value)
		end
		if new_.change then
			show(new_.change, new_.level or "success")
		end
		if new_.history then
			draw(new_.history, bounds(new_.history))
		end
		return c
	end
	show("")
	return control:set(options)
end

function Group:lineChart(label: string, options)
	options = options or {}
	local window = self.window
	local frame = self:_row("LineChart", options.height or 160)
	local area = new("Frame", { Position = UDim2.fromOffset(40, 8), Size = UDim2.new(1, -44, 1, -16), Parent = frame })
	local marks = {}
	for i = 0, 3 do
		window.painter:bind(new("Frame", { Position = UDim2.fromScale(0, i / 3), Size = UDim2.new(1, 0, 0, 1), Parent = area }), { BackgroundColor3 = "edge", BackgroundTransparency = "edgeT" })
		marks[i] = self:_label(area, "", { AnchorPoint = Vector2.new(1, 0.5), Position = UDim2.new(0, -8, i / 3, 0), Size = UDim2.fromOffset(40, 14), TextSize = 12, TextXAlignment = Enum.TextXAlignment.Right }, "faint")
	end
	local draw = plot(window, area, "accent2", 2)
	local control = self:_control(label, frame, options)
	control.set = function(c, values)
		c.value = table.clone(values)
		local low, high = bounds(values, options.min, options.max)
		for i = 0, 3 do
			marks[i].Text = short(high - (high - low) * i / 3)
		end
		draw(values, low, high)
		return c
	end
	-- Adds a value and drops the oldest one when there are more than limit.
	control.push = function(c, value, limit)
		local values = table.clone(c.value)
		table.insert(values, value)
		while #values > (limit or 60) do
			table.remove(values, 1)
		end
		return c:set(values)
	end
	return control:set(options.value or {})
end

function Group:barChart(label: string, options)
	options = options or {}
	local window = self.window
	local frame = self:_row("BarChart", options.height or 160)
	local area = new("Frame", { Position = UDim2.fromOffset(0, 8), Size = UDim2.new(1, 0, 1, if options.labels then -30 else -12), Parent = frame })
	local bars = {}
	local control = self:_control(label, frame, options)
	control.set = function(c, values)
		c.value = table.clone(values)
		local low, high = bounds(values, options.min, options.max, true)
		for i = 1, math.max(#values, #bars) do
			local bar = bars[i]
			if not bar then
				bar = new("Frame", { AnchorPoint = Vector2.new(0.5, 1), BackgroundTransparency = 0, BackgroundColor3 = Color3.new(1, 1, 1), Size = UDim2.fromScale(0, 0), Parent = area }, { Util.corner(4) })
				window.painter:bind(new("UIGradient", { Rotation = 90, Parent = bar }), {
					Color = function(t)
						return ColorSequence.new(t.accent2, t.accent:Lerp(t.window, 0.35))
					end,
				})
				if options.labels then
					self:_label(bar, options.labels[i] or "", { AnchorPoint = Vector2.new(0.5, 0), Position = UDim2.new(0.5, 0, 1, 4), Size = UDim2.fromOffset(60, 16), TextSize = 12, TextXAlignment = Enum.TextXAlignment.Center }, "faint")
				end
				bars[i] = bar
			end
			bar.Visible = values[i] ~= nil
			if values[i] then
				bar.Position = UDim2.fromScale((i - 0.5) / #values, 1)
				Util.tween(bar, 0.35, { Size = UDim2.fromScale(0.62 / #values, math.clamp((values[i] - low) / math.max(1e-9, high - low), 0, 1)) })
			end
		end
		return c
	end
	return control:set(options.value or {})
end

-- value goes from 0 to 1. text replaces the percentage.
function Group:gauge(label: string, options)
	options = options or {}
	local window = self.window
	local frame = self:_row("Gauge", 116)
	local ring = new("Frame", { AnchorPoint = Vector2.new(0.5, 0), Position = UDim2.fromScale(0.5, 0), Size = UDim2.fromOffset(94, 94), Parent = frame })
	local back = new("Path2D", { Thickness = 8, Parent = ring })
	window.painter:bind(back, {
		Color3 = function(t)
			return t.track:Lerp(t.text, 0.06)
		end,
	})
	back:SetControlPoints(Path.points(Path.arc(0.45, 135, 405), 1))
	local front = new("Path2D", { Thickness = 8, ZIndex = 2, Parent = ring })
	window.painter:bind(front, { Color3 = "accent2" })
	local middle = self:_label(ring, "", { Size = UDim2.fromScale(1, 1), TextSize = 18, FontFace = window.bold, TextXAlignment = Enum.TextXAlignment.Center }, "text")
	self:_label(frame, label, { Position = UDim2.fromOffset(0, 94), Size = UDim2.new(1, 0, 0, 20), TextXAlignment = Enum.TextXAlignment.Center })
	local control = self:_control(label, frame, options)
	control.set = function(c, value, text)
		c.value = math.clamp(tonumber(value) or 0, 0, 1)
		front.Visible = c.value > 0
		if c.value > 0 then
			front:SetControlPoints(Path.points(Path.arc(0.45, 135, 135 + 270 * c.value), 1))
		end
		middle.Text = text or `{math.round(c.value * 100)}%`
		return c
	end
	return control:set(options.value, options.text)
end

-- columns is a list of titles. A row is a list of cells: text, numbers or { text = "", level = "success" }.
-- Click a title to sort. activated gets the row that was clicked.
function Group:table(label: string, options)
	local window = self.window
	local columns = assert(options and options.columns, "MeGUI: table needs columns")
	local frame = new("Frame", { Name = "Table", Size = UDim2.fromScale(1, 0), AutomaticSize = Enum.AutomaticSize.Y, LayoutOrder = self:_next(), Parent = self.list }, { Util.list(0) })
	local head = new("Frame", { Size = UDim2.new(1, 0, 0, 32), BackgroundTransparency = 0, LayoutOrder = 0, Parent = frame }, { Util.corner(7) })
	window.painter:bind(head, { BackgroundColor3 = "field", BackgroundTransparency = "fieldT" })
	local body = frame
	if options.height then
		body = new("ScrollingFrame", { Size = if options.fill then UDim2.new(1, 0, 1, -32) else UDim2.new(1, 0, 0, options.height - 32), LayoutOrder = 1, CanvasSize = UDim2.new(), AutomaticCanvasSize = Enum.AutomaticSize.Y, ScrollBarThickness = 3, Parent = frame }, { Util.list(0) })
		window.painter:bind(body, { ScrollBarImageColor3 = "faint" })
	end
	local control = self:_control(label, frame, options)
	control.value = {}
	local lines, sortBy, descending = {}, nil, false
	local titles = {}
	local function plain(cell)
		return if type(cell) == "table" then cell.text else cell
	end
	local function refresh()
		for _, line in lines do
			line:Destroy()
		end
		table.clear(lines)
		local rows = table.clone(control.value)
		if sortBy then
			table.sort(rows, function(a, b)
				local x, y = plain(a[sortBy]), plain(b[sortBy])
				if type(x) ~= "number" or type(y) ~= "number" then
					x, y = string.lower(tostring(x)), string.lower(tostring(y))
				end
				if descending then
					return x > y
				end
				return x < y
			end)
		end
		for i, title in titles do
			title.Text = columns[i] .. (if sortBy == i then (if descending then "  v" else "  ^") else "")
		end
		for i, row in rows do
			local line = new("TextButton", { Name = "Row", Text = "", AutoButtonColor = false, LayoutOrder = i, Size = UDim2.new(1, 0, 0, 34), Parent = body })
			local over = false
			window.painter:bind(line, {
				BackgroundColor3 = "text",
				BackgroundTransparency = function()
					return if over then 0.96 else 1
				end,
			})
			window.painter:bind(new("Frame", { Position = UDim2.new(0, 0, 1, -1), Size = UDim2.new(1, 0, 0, 1), Parent = line }), { BackgroundColor3 = "edge", BackgroundTransparency = "edgeT" })
			window:_hover(line, function(value)
				over = value
				window.painter:update(line, 0.1)
			end)
			line.Activated:Connect(function()
				if options.activated and control:_active() then
					task.spawn(options.activated, row)
				end
			end)
			for column = 1, #columns do
				local cell = row[column]
				local x = (column - 1) / #columns
				if type(cell) == "table" then
					local _, show = Group.pill(window, line, { AnchorPoint = Vector2.new(0, 0.5), Position = UDim2.new(x, 10, 0.5, 0), Size = UDim2.fromOffset(0, 22) })
					show(cell.text, cell.level)
				else
					self:_label(line, tostring(if cell == nil then "" else cell), { Position = UDim2.new(x, 10, 0, 0), Size = UDim2.new(1 / #columns, -14, 1, 0), TextTruncate = Enum.TextTruncate.AtEnd }, if column == 1 then "text" else "dim")
				end
			end
			lines[i] = line
		end
	end
	for i, title in columns do
		local button = new("TextButton", { Name = title, Text = "", Position = UDim2.fromScale((i - 1) / #columns, 0), Size = UDim2.fromScale(1 / #columns, 1), Parent = head })
		titles[i] = self:_label(button, title, { Position = UDim2.fromOffset(10, 0), Size = UDim2.new(1, -14, 1, 0), TextSize = 13 }, "faint")
		button.Activated:Connect(function()
			if sortBy ~= i then
				sortBy, descending = i, false
			elseif not descending then
				descending = true
			else
				sortBy, descending = nil, false
			end
			refresh()
		end)
	end
	control.set = function(c, rows)
		c.value = table.clone(rows)
		refresh()
		return c
	end
	return control:set(options.rows or {})
end

-- Lines with a time and a colored dot. Follows new lines until the player scrolls up.
function Group:log(label: string, options)
	options = options or {}
	local window = self.window
	local frame = self:_row("Log", options.height or 160)
	local field = self:_field(frame, { Size = UDim2.fromScale(1, 1) })
	local scroll = new("ScrollingFrame", { Size = UDim2.fromScale(1, 1), CanvasSize = UDim2.new(), AutomaticCanvasSize = Enum.AutomaticSize.Y, ScrollBarThickness = 3, Parent = field }, { Util.list(2), Util.pad(8, 10, 8, 10) })
	window.painter:bind(scroll, { ScrollBarImageColor3 = "faint" })
	local control = self:_control(label, frame, options)
	local lines, count = {}, 0
	control.add = function(c, level: string, text: string, time: string?)
		local follow = scroll.CanvasPosition.Y >= scroll.AbsoluteCanvasSize.Y - scroll.AbsoluteWindowSize.Y - 24
		count += 1
		local line = new("Frame", { Name = "Line", LayoutOrder = count, Size = UDim2.fromScale(1, 0), AutomaticSize = Enum.AutomaticSize.Y, Parent = scroll })
		self:_label(line, time or os.date("%H:%M:%S"), { Size = UDim2.fromOffset(70, 18), FontFace = window.mono, TextSize = 13 }, "faint")
		window.painter:bind(new("Frame", { Position = UDim2.fromOffset(74, 6), Size = UDim2.fromOffset(6, 6), BackgroundTransparency = 0, Parent = line }, { Util.corner(-1) }), { BackgroundColor3 = LEVELS[level] or "accent2" })
		self:_label(line, text, { Position = UDim2.fromOffset(88, 0), Size = UDim2.new(1, -88, 0, 18), AutomaticSize = Enum.AutomaticSize.Y, TextWrapped = true, FontFace = window.mono, TextSize = 13 }, if level == "warning" or level == "error" then LEVELS[level] else "dim")
		table.insert(lines, line)
		if #lines > (options.limit or 200) then
			(table.remove(lines, 1) :: any):Destroy()
		end
		if follow then
			task.defer(function()
				scroll.CanvasPosition = Vector2.new(0, math.max(0, scroll.AbsoluteCanvasSize.Y - scroll.AbsoluteWindowSize.Y))
			end)
		end
		return c
	end
	control.clear = function(c)
		for _, line in lines do
			line:Destroy()
		end
		table.clear(lines)
		return c
	end
	return control
end

-- A text editor with line numbers and Luau colors.
function Group:code(label: string, options)
	options = options or {}
	local window = self.window
	local frame = self:_row("Code", options.height or 260)
	local field = self:_field(frame, { Size = UDim2.fromScale(1, 1) })
	local scroll = new("ScrollingFrame", { Size = UDim2.fromScale(1, 1), CanvasSize = UDim2.new(), AutomaticCanvasSize = Enum.AutomaticSize.XY, ScrollBarThickness = 4, Parent = field })
	window.painter:bind(scroll, { ScrollBarImageColor3 = "faint" })
	local common = { FontFace = window.mono, TextSize = 14, LineHeight = 1.25, TextYAlignment = Enum.TextYAlignment.Top }
	local function part(props, token, class)
		for key, value in common do
			props[key] = value
		end
		return window:_text(scroll, "", props, token, class)
	end
	local numbers = part({ Position = UDim2.fromOffset(0, 10), Size = UDim2.fromOffset(38, 0), AutomaticSize = Enum.AutomaticSize.Y, TextXAlignment = Enum.TextXAlignment.Right }, "faint")
	local colored = part({ Position = UDim2.fromOffset(54, 10), AutomaticSize = Enum.AutomaticSize.XY, RichText = true }, "text")
	local box = part({ Position = UDim2.fromOffset(54, 10), Size = UDim2.fromOffset(400, 200), AutomaticSize = Enum.AutomaticSize.XY, MultiLine = true, TextTransparency = 1, TextEditable = options.readOnly ~= true }, "text", "TextBox")
	box.ClearTextOnFocus = false
	local control
	local function draw()
		local _, breaks = string.gsub(box.Text, "\n", "")
		local list = table.create(breaks + 1)
		for i = 1, breaks + 1 do
			list[i] = tostring(i)
		end
		numbers.Text = table.concat(list, "\n")
		colored.Text = Highlight(box.Text, window.theme)
	end
	control = self:_control(label, frame, options, {
		_normalize = function(_, value)
			return (string.gsub(tostring(value or ""), "\t", "    "))
		end,
		_render = function(c)
			if box.Text ~= c.value then
				box.Text = c.value
			end
			draw()
		end,
	})
	box:GetPropertyChangedSignal("Text"):Connect(draw)
	box.FocusLost:Connect(function()
		control:set(box.Text)
	end)
	window.themeChanged:connect(draw)
	return self:_finish(control, options.value, options)
end

require(script.Parent.Extras)(Group)
require(script.Parent.More)(Group)

return Group
