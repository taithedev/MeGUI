--!nonstrict
-- More controls for a group: tiles, chips, ratings, knobs, dates, lists, donuts, icon pickers and Markdown.
local RunService = game:GetService("RunService")

local Path = require(script.Parent.Path)
local Util = require(script.Parent.Util)
local new = Util.new

local CENTER = Vector2.new(0.5, 0.5)
local MONTHS = { "January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December" }

-- 0 is Sunday.
local function weekday(year: number, month: number, day: number): number
	local shift = { 0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4 }
	local y = if month < 3 then year - 1 else year
	return (y + y // 4 - y // 100 + y // 400 + shift[month] + day) % 7
end
local function daysIn(year: number, month: number): number
	if month == 2 then
		return if (year % 4 == 0 and year % 100 ~= 0) or year % 400 == 0 then 29 else 28
	end
	return if month == 4 or month == 6 or month == 9 or month == 11 then 30 else 31
end
local function readDate(text)
	local y, m, d = string.match(tostring(text), "^(%d+)%-(%d+)%-(%d+)$")
	local year, month, day = tonumber(y), tonumber(m), tonumber(d)
	if not year or not month or not day or year < 1 or year > 9999 or month < 1 or month > 12 or day < 1 then
		return nil
	end
	return year, month, math.min(day, daysIn(year, month))
end

-- Turns a little Markdown into the rich text of Roblox: # titles, **bold**, *italic*, `code`, ~~strike~~ and - lists.
local function rich(text: string): string
	local lines = {}
	for line in string.gmatch(text .. "\n", "([^\n]*)\n") do
		line = string.gsub(string.gsub(string.gsub(line, "&", "&amp;"), "<", "&lt;"), ">", "&gt;")
		local marks, title = string.match(line, "^(#+)%s+(.*)$")
		if marks then
			line = title
		else
			line = string.gsub(line, "^(%s*)[%-%*]%s+", "%1•  ")
		end
		line = string.gsub(line, "`([^`]+)`", '<font face="RobotoMono">%1</font>')
		line = string.gsub(line, "%*%*(.-)%*%*", "<b>%1</b>")
		line = string.gsub(line, "%*(.-)%*", "<i>%1</i>")
		line = string.gsub(line, "~~(.-)~~", "<s>%1</s>")
		line = string.gsub(line, "%[([^%]]+)%]%([^%)]*%)", "<u>%1</u>")
		if marks then
			line = `<font size="{math.max(15, 24 - #marks * 3)}"><b>{line}</b></font>`
		end
		table.insert(lines, line)
	end
	return table.concat(lines, "\n")
end

return function(Group)
	function Group:markdown(text: string, options)
		options = options and table.clone(options) or {}
		options.rich, options.color = true, options.color or "text"
		local control = self:text(rich(text), options)
		local setText = control.setText
		control.setText = function(c, value)
			return setText(c, rich(value))
		end
		return control
	end

	-- A large switch with an icon. description is a second line.
	function Group:tile(label: string, options)
		options = options or {}
		local window = self.window
		local frame = self:_row("Tile", 62)
		local button = new("TextButton", { Name = "Hit", Text = "", AutoButtonColor = false, Size = UDim2.fromScale(1, 1), Parent = frame }, { Util.corner(math.max(4, window.theme.radius - 3)) })
		local on, over = false, false
		window.painter:bind(button, {
			BackgroundColor3 = function(t)
				return if on then t.accent else t.field:Lerp(t.text, if over then 0.06 else 0)
			end,
			BackgroundTransparency = function(t)
				return if on then 0 else t.fieldT
			end,
		})
		window.painter:bind(new("UIStroke", { ApplyStrokeMode = Enum.ApplyStrokeMode.Border, Parent = button }), { Color = "edge", Transparency = "edgeT" })
		local function ink(t)
			return if on then t.onAccent else t.text
		end
		local left = 14
		local paint = nil
		if options.icon and options.icon ~= "" then
			local mark
			mark, paint = window:_icon(button, options.icon, 20, ink)
			mark.Position = UDim2.new(0, 26, 0.5, 0)
			left = 48
		end
		local hint = options.description
		if hint == "" then
			hint = nil
		end
		local title = window:_text(button, label, { Position = UDim2.fromOffset(left, if hint then 11 else 0), Size = UDim2.new(1, -left - 10, if hint then 0 else 1, if hint then 20 else 0), FontFace = window.bold, TextTruncate = Enum.TextTruncate.AtEnd }, ink)
		local detail = window:_text(button, hint or "", { Position = UDim2.fromOffset(left, 31), Size = UDim2.new(1, -left - 10, 0, 18), TextSize = 12, TextTruncate = Enum.TextTruncate.AtEnd }, function(t)
			return if on then t.onAccent else t.dim
		end)
		local control = self:_control(label, frame, options, {
			_normalize = function(_, value)
				return value == true
			end,
			_render = function(c, instant)
				on = c.value
				local seconds = if instant then 0 else 0.18
				for _, inst in { button, title, detail } do
					window.painter:update(inst, seconds)
				end
				if paint then
					paint(ink, seconds)
				end
			end,
		})
		window:_hover(button, function(value)
			over = value
			window.painter:update(button, 0.12)
		end)
		button.Activated:Connect(function()
			if control:_active() then
				control:set(not control.value)
			end
		end)
		return self:_finish(control, options.value, options)
	end

	-- Small buttons that can each be on. The value is a set: value["Item"] is true when it is picked.
	function Group:chips(label: string, options)
		local window = self.window
		local items = table.clone(assert(options and options.items, "MeGUI: chips needs items"))
		local frame = new("Frame", { Name = "Chips", Size = UDim2.fromScale(1, 0), AutomaticSize = Enum.AutomaticSize.Y, LayoutOrder = self:_next(), Parent = self.list }, {
			Util.list(8, { FillDirection = Enum.FillDirection.Horizontal, Wraps = true }),
		})
		local control
		local buttons = {}
		control = self:_control(label, frame, options, {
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
			_render = function(_, instant)
				for _, parts in buttons do
					for _, inst in parts do
						window.painter:update(inst, if instant then 0 else 0.15)
					end
				end
			end,
			_encode = function(c)
				local list = {}
				for _, item in items do
					if c.value[item] then
						table.insert(list, item)
					end
				end
				return list
			end,
		})
		control.value = {}
		for i, item in items do
			local button = new("TextButton", { Name = item, Text = "", AutoButtonColor = false, LayoutOrder = i, Size = UDim2.fromOffset(0, 28), AutomaticSize = Enum.AutomaticSize.X, Parent = frame }, { Util.corner(-1), Util.pad(0, 13, 0, 13) })
			window.painter:bind(button, {
				BackgroundColor3 = function(t)
					return if control.value[item] then t.accent else t.field
				end,
				BackgroundTransparency = function(t)
					return if control.value[item] then 0 else t.fieldT
				end,
			})
			local edge = window.painter:bind(new("UIStroke", { ApplyStrokeMode = Enum.ApplyStrokeMode.Border, Parent = button }), {
				Color = "edge",
				Transparency = function(t)
					return if control.value[item] then 1 else t.edgeT
				end,
			})
			local text = window:_text(button, item, { Size = UDim2.fromScale(0, 1), AutomaticSize = Enum.AutomaticSize.X, TextSize = 13 }, function(t)
				return if control.value[item] then t.onAccent else t.dim
			end)
			buttons[i] = { button, edge, text }
			button.Activated:Connect(function()
				if control:_active() then
					local set = table.clone(control.value)
					set[item] = if set[item] then nil else true
					control:set(set)
				end
			end)
		end
		return self:_finish(control, options.value, options)
	end

	-- Stars from 0 to max. Pressing the last lit star again clears it.
	function Group:rating(label: string, options)
		options = options or {}
		local window = self.window
		local count = math.clamp(math.round(options.max or 5), 1, 10)
		local frame, name, line = self:_labelled("Rating", label, options, count * 24)
		local paints = {}
		local control
		control = self:_control(label, frame, options, {
			_normalize = function(_, value)
				return math.clamp(math.round(tonumber(value) or 0), 0, count)
			end,
			_render = function(c, instant)
				for i, paint in paints do
					paint(if i <= c.value then "warning" else "faint", if instant then 0 else 0.12)
				end
			end,
		})
		control._label, control._right, control._line = name, count * 24, line
		for i = 1, count do
			local star = new("TextButton", { Name = `Star{i}`, Text = "", AnchorPoint = Vector2.new(1, 0), Position = UDim2.new(1, -(count - i) * 24, 0, 0), Size = UDim2.fromOffset(24, line), Parent = frame })
			local _, paint = window:_icon(star, "star", 17, "faint")
			paints[i] = paint
			star.Activated:Connect(function()
				if control:_active() then
					control:set(if control.value == i then i - 1 else i)
				end
			end)
		end
		return self:_finish(control, options.value, options)
	end

	-- A dial. Drag up or right for more.
	function Group:knob(label: string, options)
		options = options or {}
		local window = self.window
		local low, high = options.min or 0, options.max or 100
		high = if high > low then high else low + 1
		local step = options.step or 0
		local format = options.format or (if step >= 1 and step % 1 == 0 then "%d" else "%.0f")
		local frame = self:_row("Knob", 88)
		local dial = new("TextButton", { Name = "Dial", Text = "", AutoButtonColor = false, AnchorPoint = Vector2.new(0.5, 0), Position = UDim2.fromScale(0.5, 0), Size = UDim2.fromOffset(64, 64), Parent = frame })
		local back = new("Path2D", { Thickness = 5 * window._scale, Parent = dial })
		window.painter:bind(back, {
			Color3 = function(t)
				return t.track:Lerp(t.text, 0.06)
			end,
		})
		back:SetControlPoints(Path.points(Path.arc(0.45, 135, 405), 1))
		local front = new("Path2D", { Thickness = 5 * window._scale, ZIndex = 2, Parent = dial })
		window.painter:bind(front, { Color3 = "accent2" })
		local middle = self:_label(dial, "", { Size = UDim2.fromScale(1, 1), TextSize = 14, FontFace = window.bold, TextXAlignment = Enum.TextXAlignment.Center }, "text")
		self:_label(frame, label, { Position = UDim2.fromOffset(0, 66), Size = UDim2.new(1, 0, 0, 20), TextXAlignment = Enum.TextXAlignment.Center, TextTruncate = Enum.TextTruncate.AtEnd })
		local control
		control = self:_control(label, frame, options, {
			_normalize = function(_, value)
				value = tonumber(value) or low
				if value ~= value then
					value = low
				end
				if step > 0 then
					value = math.round((low + math.round((value - low) / step) * step) * 1e6) / 1e6
				end
				return math.clamp(value, low, high)
			end,
			_render = function(c)
				local at = (c.value - low) / (high - low)
				front.Visible = at > 0
				if at > 0 then
					front:SetControlPoints(Path.points(Path.arc(0.45, 135, 135 + 270 * at), 1))
				end
				middle.Text = string.format(format, c.value)
			end,
		})
		local start, from
		window:_drag(dial, control, function(position, first)
			if first then
				start, from = position, control.value
			end
			control:set(from + ((position.X - start.X) - (position.Y - start.Y)) / (160 * window._scale) * (high - low))
		end)
		window:_arrows(dial, control, function(direction)
			control:set(control.value + direction * (if step > 0 then step else (high - low) / 50))
		end)
		return self:_finish(control, options.value or low, options)
	end

	-- A day of the calendar. The value is text such as "2026-12-31".
	function Group:date(label: string, options)
		options = options or {}
		local window = self.window
		local control
		control = self:_picker("Date", label, options, {
			_normalize = function(c, value)
				local year, month, day = readDate(value)
				if not year then
					return c.value or os.date("%Y-%m-%d")
				end
				return string.format("%04d-%02d-%02d", year, month, day)
			end,
			_render = function(c)
				local year, month, day = readDate(c.value)
				c._readout.Text = `{day} {string.sub(MONTHS[month], 1, 3)} {year}`
			end,
		}, function(c, panel, close)
			local year, month = readDate(c.value)
			local head = new("Frame", { LayoutOrder = 1, Size = UDim2.new(1, 0, 0, 30), Parent = panel })
			local title = window:_text(head, "", { Position = UDim2.fromOffset(30, 0), Size = UDim2.new(1, -60, 1, 0), TextXAlignment = Enum.TextXAlignment.Center, FontFace = window.bold }, "text")
			local grid = new("Frame", { LayoutOrder = 2, Size = UDim2.new(1, 0, 0, 7 * 28), Parent = panel })
			local function show()
				grid:ClearAllChildren()
				title.Text = `{MONTHS[month]} {year}`
				for i, name in { "M", "T", "W", "T", "F", "S", "S" } do
					window:_text(grid, name, { Position = UDim2.fromScale((i - 1) / 7, 0), Size = UDim2.new(1 / 7, 0, 0, 28), TextSize = 12, TextXAlignment = Enum.TextXAlignment.Center }, "faint")
				end
				local first = (weekday(year, month, 1) + 6) % 7
				local today = os.date("%Y-%m-%d")
				for day = 1, daysIn(year, month) do
					local cell = first + day - 1
					local value = string.format("%04d-%02d-%02d", year, month, day)
					local picked = value == c.value
					local button = new("TextButton", { Name = value, Text = "", AutoButtonColor = false, Position = UDim2.new((cell % 7) / 7, 1, 0, 28 + (cell // 7) * 28), Size = UDim2.new(1 / 7, -2, 0, 26), Parent = grid }, { Util.corner(7) })
					local over = false
					window.painter:bind(button, {
						BackgroundColor3 = if picked then "accent" else "text",
						BackgroundTransparency = function()
							return if picked then 0 elseif over then 0.92 else 1
						end,
					})
					window:_text(button, tostring(day), { Size = UDim2.fromScale(1, 1), TextSize = 13, TextXAlignment = Enum.TextXAlignment.Center }, if picked then "onAccent" elseif value == today then "accent2" else "text")
					window:_hover(button, function(inside)
						over = inside
						window.painter:update(button, 0.1)
					end)
					button.Activated:Connect(function()
						close()
						c:set(value)
					end)
				end
			end
			for _, side in { -1, 1 } do
				local button = new("TextButton", { Name = if side < 0 then "Before" else "After", Text = "", AnchorPoint = Vector2.new(if side < 0 then 0 else 1, 0), Position = UDim2.fromScale(if side < 0 then 0 else 1, 0), Size = UDim2.fromOffset(30, 30), Parent = head })
				window:_icon(button, if side < 0 then "chevron-left" else "chevron-right", 15, "dim")
				button.Activated:Connect(function()
					month += side
					if month < 1 then
						year, month = math.max(1, year - 1), 12
					elseif month > 12 then
						year, month = math.min(9999, year + 1), 1
					end
					show()
				end)
			end
			show()
		end)
		return self:_finish(control, options.value, options)
	end

	-- Several lines of text. Options: height, placeholder, readOnly, maxLength.
	function Group:textArea(label: string, options)
		options = options or {}
		local window = self.window
		local top = if label == "" then 0 else 22
		local frame = self:_row("TextArea", options.height or 120)
		if top > 0 then
			self:_label(frame, label, { Size = UDim2.new(1, 0, 0, 20) })
		end
		local field, focus = self:_field(frame, { Position = UDim2.fromOffset(0, top), Size = UDim2.new(1, 0, 1, -top) })
		local scroll = new("ScrollingFrame", { Size = UDim2.fromScale(1, 1), CanvasSize = UDim2.new(), AutomaticCanvasSize = Enum.AutomaticSize.Y, ScrollBarThickness = 3, Parent = field }, { Util.pad(8, 12, 8, 12) })
		window.painter:bind(scroll, { ScrollBarImageColor3 = "faint" })
		local box = window:_text(scroll, "", { Size = UDim2.fromScale(1, 0), AutomaticSize = Enum.AutomaticSize.Y, MultiLine = true, TextWrapped = true, TextYAlignment = Enum.TextYAlignment.Top, PlaceholderText = options.placeholder or "", TextEditable = options.readOnly ~= true }, "text", "TextBox")
		box.ClearTextOnFocus = false
		window.painter:bind(box, { PlaceholderColor3 = "faint" })
		local limit = options.maxLength or 10000
		local control
		control = self:_control(label, frame, options, {
			_normalize = function(_, value)
				value = tostring(value or "")
				local length = utf8.len(value)
				return if length and length > limit then string.sub(value, 1, utf8.offset(value, limit + 1) - 1) else value
			end,
			_render = function(c)
				if box.Text ~= c.value then
					box.Text = c.value
				end
			end,
		})
		box.Focused:Connect(function()
			if control:_active() then
				focus(true)
			else
				box:ReleaseFocus()
			end
		end)
		box.FocusLost:Connect(function()
			focus(false)
			control:set(box.Text)
		end)
		return self:_finish(control, options.value, options)
	end

	-- Lines to pick one from. The value is the item, or nil. Options: items, icon, height.
	function Group:listBox(label: string, options)
		local items = table.clone(assert(options and options.items, "MeGUI: listBox needs items"))
		local window = self.window
		local frame = self:_row("List", options.height or 140)
		local field = self:_field(frame, { Size = UDim2.fromScale(1, 1) })
		local scroll = new("ScrollingFrame", { Size = UDim2.fromScale(1, 1), CanvasSize = UDim2.new(), AutomaticCanvasSize = Enum.AutomaticSize.Y, ScrollBarThickness = 3, Parent = field }, { Util.list(2), Util.pad(6, 6, 6, 6) })
		window.painter:bind(scroll, { ScrollBarImageColor3 = "faint" })
		local buttons = {}
		local control
		local function fill()
			for _, button in buttons do
				button:Destroy()
			end
			table.clear(buttons)
			for i, item in items do
				local button = new("TextButton", { Name = item, Text = "", AutoButtonColor = false, LayoutOrder = i, Size = UDim2.new(1, 0, 0, window.rowHeight), Parent = scroll }, { Util.corner(7) })
				local over = false
				window.painter:bind(button, {
					BackgroundColor3 = function(t)
						return if control.value == item then t.accent else t.text
					end,
					BackgroundTransparency = function()
						return if control.value == item then 0.78 elseif over then 0.94 else 1
					end,
				})
				local left = 10
				if options.icon and options.icon ~= "" then
					window:_icon(button, options.icon, 15, "dim").Position = UDim2.new(0, 18, 0.5, 0)
					left = 34
				end
				window:_text(button, item, { Position = UDim2.fromOffset(left, 0), Size = UDim2.new(1, -left - 8, 1, 0), TextTruncate = Enum.TextTruncate.AtEnd }, "text")
				window:_hover(button, function(value)
					over = value
					window.painter:update(button, 0.1)
				end)
				button.Activated:Connect(function()
					if control:_active() then
						control:set(item)
					end
				end)
				buttons[i] = button
			end
		end
		control = self:_control(label, frame, options, {
			_normalize = function(_, value)
				return if table.find(items, value) then value else nil
			end,
			_render = function(_, instant)
				for _, button in buttons do
					window.painter:update(button, if instant then 0 else 0.12)
				end
			end,
			setItems = function(c, list)
				items = table.clone(list)
				fill()
				return c:set(c.value)
			end,
		})
		fill()
		return self:_finish(control, options.value, options)
	end

	-- The name of an icon, picked from a grid with a search field.
	function Group:iconPicker(label: string, options)
		options = options or {}
		local window = self.window
		local names = window._iconNames()
		local mark = nil
		local control
		control = self:_picker("IconPicker", label, options, {
			_normalize = function(_, value)
				return if table.find(names, value) then value else ""
			end,
			_render = function(c)
				c._readout.Text = if c.value == "" then "None" else c.value
				if mark then
					mark:Destroy()
					mark = nil
				end
				if c.value ~= "" then
					mark = window:_icon(c._readout.Parent, c.value, 16, "accent2")
					mark.Position = UDim2.new(0.4, 0, 0.5, 0)
				end
			end,
		}, function(c, panel, close)
			local holder = new("Frame", { LayoutOrder = 1, Size = UDim2.new(1, 0, 0, 32), Parent = panel })
			local field = self:_field(holder, { Size = UDim2.fromScale(1, 1) })
			local box = window:_text(field, "", { Position = UDim2.fromOffset(10, 0), Size = UDim2.new(1, -20, 1, 0), PlaceholderText = "Search", ClearTextOnFocus = false }, "text", "TextBox")
			window.painter:bind(box, { PlaceholderColor3 = "faint" })
			local grid = new("Frame", { LayoutOrder = 2, Size = UDim2.fromScale(1, 0), AutomaticSize = Enum.AutomaticSize.Y, Parent = panel }, {
				new("UIGridLayout", { CellSize = UDim2.fromOffset(34, 34), CellPadding = UDim2.fromOffset(4, 4), SortOrder = Enum.SortOrder.LayoutOrder }),
			})
			local function show()
				for _, child in grid:GetChildren() do
					if child:IsA("TextButton") then
						child:Destroy()
					end
				end
				local query, shown = string.lower(box.Text), 0
				for _, name in names do
					if shown < 120 and string.find(name, query, 1, true) then -- every icon is several paths, so only what fits
						shown += 1
						local button = new("TextButton", { Name = name, Text = "", AutoButtonColor = false, LayoutOrder = shown, Parent = grid }, { Util.corner(7) })
						local over = false
						window.painter:bind(button, {
							BackgroundColor3 = if name == c.value then "accent" else "text",
							BackgroundTransparency = function()
								return if name == c.value then 0.7 elseif over then 0.92 else 1
							end,
						})
						window:_icon(button, name, 18, "text")
						window:_hover(button, function(value)
							over = value
							window.painter:update(button, 0.1)
						end)
						button.Activated:Connect(function()
							close()
							c:set(name)
						end)
					end
				end
			end
			box:GetPropertyChangedSignal("Text"):Connect(show)
			show()
		end)
		return self:_finish(control, options.value, options)
	end

	-- A turning ring that says something is going on.
	function Group:spinner(label: string, options)
		options = options or {}
		local window = self.window
		local size = options.size or 28
		local frame = self:_row("Spinner", size)
		local ring = new("Frame", { Size = UDim2.fromOffset(size, size), Parent = frame })
		local line = new("Path2D", { Thickness = math.max(2, size / 11) * window._scale, Parent = ring })
		window.painter:bind(line, { Color3 = "accent2" })
		if label ~= "" then
			self:_label(frame, label, { Position = UDim2.fromOffset(size + 10, 0), Size = UDim2.new(1, -size - 10, 1, 0) })
		end
		local connection = window:_connect(RunService.RenderStepped, function()
			local from = os.clock() * 320 % 360
			line:SetControlPoints(Path.points(Path.arc(0.44, from, from + 250), 1))
		end)
		frame.Destroying:Once(function()
			connection:Disconnect()
		end)
		return self:_control(label, frame, options)
	end

	-- Parts of a whole. items is a list of { "Name", number }.
	function Group:donut(label: string, options)
		options = options or {}
		local window = self.window
		local frame = self:_row("Donut", options.height or 170)
		local ring = new("Frame", { AnchorPoint = Vector2.new(0, 0.5), Position = UDim2.fromScale(0, 0.5), Size = UDim2.new(0.5, -10, 1, -10), Parent = frame }, { new("UIAspectRatioConstraint", { AspectRatio = 1 }) })
		local legend = new("Frame", { Position = UDim2.fromScale(0.52, 0), Size = UDim2.fromScale(0.48, 1), Parent = frame }, { Util.list(4, { VerticalAlignment = Enum.VerticalAlignment.Center }) })
		local parts = {}
		local control = self:_control(label, frame, options)
		control.set = function(c, items)
			c.value = table.clone(items)
			for _, part in parts do
				part:Destroy()
			end
			table.clear(parts)
			local total = 0
			for _, item in items do
				total += math.max(0, item[2])
			end
			local at = -90
			for i, item in items do
				local function color(t)
					local h, s, v = t.accent2:ToHSV()
					return Color3.fromHSV((h + (i - 1) * 0.13) % 1, math.max(0.35, s), math.max(0.6, v))
				end
				local turn = if total > 0 then math.max(0, item[2]) / total * 360 else 0
				if turn > 0 then
					local arc = new("Path2D", { Thickness = 16 * window._scale, Parent = ring })
					arc:SetControlPoints(Path.points(Path.arc(0.42, at, at + math.max(0.5, turn - (if #items > 1 then 2 else 0))), 1))
					window.painter:bind(arc, { Color3 = color })
					table.insert(parts, arc)
					at += turn
				end
				local row = new("Frame", { LayoutOrder = i, Size = UDim2.new(1, 0, 0, 20), Parent = legend })
				window.painter:bind(new("Frame", { AnchorPoint = CENTER, Position = UDim2.new(0, 5, 0.5, 0), Size = UDim2.fromOffset(8, 8), BackgroundTransparency = 0, Parent = row }, { Util.corner(-1) }), { BackgroundColor3 = color })
				self:_label(row, item[1], { Position = UDim2.fromOffset(18, 0), Size = UDim2.new(1, -62, 1, 0), TextSize = 13, TextTruncate = Enum.TextTruncate.AtEnd })
				self:_label(row, `{math.round(turn / 3.6)}%`, { AnchorPoint = Vector2.new(1, 0), Position = UDim2.fromScale(1, 0), Size = UDim2.fromOffset(42, 20), TextSize = 13, TextXAlignment = Enum.TextXAlignment.Right }, "text")
				table.insert(parts, row)
			end
			return c
		end
		return control:set(options.items or {})
	end
end
