--!nonstrict
-- Shows a form made with the MeGUI designer. MeGUI.form opens it as a window, group:form puts it in a page.
local Animate = require(script.Parent.Animate)
local Effects = require(script.Parent.Effects)
local FormFile = require(script.Parent.FormFile)
local Group = require(script.Parent.Group)
local ItemEffects = require(script.Parent.ItemEffects)
local Util = require(script.Parent.Util)
local new = Util.new

local Form = {}
Form.__index = Form

local LEVELS = { info = "info", success = "success", warning = "warning", error = "error" }
local CARD_TOP, CARD_SIDE, TABS_TOP = 46, 14, 44

local function trim(text: string): string
	return (string.match(text, "^%s*(.-)%s*$"))
end
local function cells(line: string): { string }
	local list = {}
	for cell in string.gmatch(line .. "|", "([^|]*)|") do
		table.insert(list, trim(cell))
	end
	return list
end
-- The files store keys as the numbers of GLFW.
local NAMED = { [32] = "Space", [256] = "Escape", [257] = "Return", [258] = "Tab", [259] = "Backspace", [260] = "Insert", [261] = "Delete", [262] = "Right", [263] = "Left", [264] = "Down", [265] = "Up", [266] = "PageUp", [267] = "PageDown", [268] = "Home", [269] = "End", [340] = "LeftShift", [341] = "LeftControl", [342] = "LeftAlt", [344] = "RightShift", [345] = "RightControl", [346] = "RightAlt" }
local DIGITS = { "Zero", "One", "Two", "Three", "Four", "Five", "Six", "Seven", "Eight", "Nine" }
local function keyOf(code: number)
	local name = NAMED[code]
	if code >= 65 and code <= 90 then
		name = string.char(code)
	elseif code >= 48 and code <= 57 then
		name = DIGITS[code - 47]
	elseif code >= 290 and code <= 301 then
		name = "F" .. (code - 289)
	end
	return if name then (Enum.KeyCode :: any)[name] else nil
end
local function pick(items, index)
	return items[index + 1]
end
local function picks(items, list)
	local result = {}
	for _, index in list do
		table.insert(result, items[index + 1])
	end
	return result
end

-- Every function builds one kind and returns its control. A second result changes what form:set gets.
local BUILD = {}
local function aligned(control, item)
	if item.look.align then
		control.frame.TextXAlignment = if item.look.align == "center" then Enum.TextXAlignment.Center elseif item.look.align == "right" then Enum.TextXAlignment.Right else Enum.TextXAlignment.Left
	end
	return control
end
local label = function(group, item, options)
	if item.style == "title" then
		return group:heading(item.text)
	elseif item.style == "shimmer" or item.style == "wave" or item.style == "rainbow" or item.style == "gradient" then
		return group:textEffect(item.text, { effect = item.style, size = item.look.font })
	end
	options.color = if item.style == "dim" then "dim" elseif item.style == "accent" then "accent2" else "text"
	return group:text(item.text, options)
end
function BUILD.label(group, item, options)
	return aligned(label(group, item, options), item)
end
function BUILD.markdown(group, item, options)
	return group:markdown(item.text, options)
end
function BUILD.icon(group, item, options)
	local frame = group:_row("Icon", if item.h > 0 then item.h else item.w)
	if item.icon ~= "" then
		group.window:_icon(frame, item.icon, math.min(item.w, if item.h > 0 then item.h else item.w), if item.style == "dim" then "dim" elseif item.style == "accent" then "accent2" else "text")
	end
	return group:_control(item.name, frame, options)
end
function BUILD.badge(group, item, options)
	options.value, options.level = item.hint, LEVELS[item.style]
	return group:badge(item.text, options)
end
function BUILD.separator(group, item, options)
	local frame = group:_row("Separator", 9)
	group.window.painter:bind(new("Frame", { Position = UDim2.fromOffset(0, 4), Size = UDim2.new(1, 0, 0, 1), Parent = frame }), { BackgroundColor3 = "edge", BackgroundTransparency = "edgeT" })
	return group:_control(item.name, frame, options)
end
function BUILD.button(group, item, options)
	options.icon = if item.icon ~= "" then item.icon else nil
	options.style = if item.style == "normal" or item.style == "glass" then "default" else item.style
	return group:button(item.text, options)
end
function BUILD.toggle(group, item, options)
	return group:toggle(item.text, options)
end
function BUILD.checkbox(group, item, options)
	return group:checkbox(item.text, options)
end
function BUILD.tile(group, item, options)
	options.icon, options.description = item.icon, item.hint
	return group:tile(item.text, options)
end
function BUILD.radio(group, item, options, items)
	options.items, options.value = items, pick(items, item.value)
	return group:radio("", options)
end
function BUILD.combo(group, item, options, items)
	options.items, options.value, options.optional = items, pick(items, item.value), true
	return group:dropdown(item.text, options)
end
function BUILD.multi(group, item, options, items)
	options.items, options.value = items, picks(items, item.value)
	return group:multiDropdown(item.text, options)
end
function BUILD.chips(group, item, options, items)
	options.items, options.value = items, picks(items, item.value)
	return group:chips(item.text, options)
end
function BUILD.rating(group, item, options)
	options.max = item.hi
	return group:rating(item.text, options)
end
function BUILD.input(group, item, options)
	options.placeholder = if item.style == "search" and item.hint == "" then "Search" else item.hint
	options.password, options.readOnly, options.live = item.style == "password", item.style == "read only", item.style == "search"
	return group:input(item.text, options)
end
function BUILD.textarea(group, item, options)
	options.height, options.readOnly, options.placeholder = item.h, item.style == "read only", item.hint
	if item.style == "code" then
		return group:code(item.text, options)
	end
	return group:textArea(item.text, options)
end
function BUILD.number(group, item, options)
	options.step = if item.step > 0 then item.step else 1
	return group:number(item.text, options)
end
function BUILD.slider(group, item, options)
	return group:slider(item.text, options)
end
function BUILD.range(group, item, options)
	return group:range(item.text, options)
end
function BUILD.knob(group, item, options)
	return group:knob(item.text, options)
end
function BUILD.date(group, item, options)
	options.value = string.format("%04d-%02d-%02d", item.value[1], item.value[2], item.value[3])
	return group:date(item.text, options)
end
function BUILD.color(group, item, options)
	options.value = Color3.new(item.value[1], item.value[2], item.value[3])
	return group:color(item.text, options)
end
function BUILD.key(group, item, options)
	options.value = keyOf(item.value)
	return group:keybind(item.text, options)
end
function BUILD.iconpicker(group, item, options)
	return group:iconPicker(item.text, options)
end
function BUILD.alert(group, item, options)
	options.text, options.level = item.hint, LEVELS[item.style]
	return group:alert(item.text, options)
end
function BUILD.avatar(group, item, options)
	options.detail, options.presence = item.hint, item.style
	return group:person(item.text, options)
end
function BUILD.steps(group, item, options, items)
	options.items, options.value = items, item.value + 1
	return group:steps("", options)
end
function BUILD.crumbs(group, item, options, items)
	options.items = items
	return group:breadcrumbs("", options)
end
function BUILD.pages(group, item, options)
	options.count = item.hi
	return group:pages("", options)
end
function BUILD.keys(group, item, options)
	options.text = item.text
	return group:keyCaps(item.hint, options)
end
function BUILD.skeleton(group, item, options)
	options.kind, options.height = if item.style == "round" then "person" else item.style, if item.h > 0 then item.h else 60
	return group:skeleton(options)
end
function BUILD.empty(group, item, options)
	options.text, options.icon, options.height = item.hint, item.icon, if item.h > 0 then item.h else 150
	return group:empty(item.text, options)
end
function BUILD.effect(group, item, options)
	local window = group.window
	local frame = group:_row("Effect", if item.h > 0 then item.h else 140)
	local layer = new("Frame", { Name = "Effect", Size = UDim2.fromScale(1, 1), ClipsDescendants = true, Parent = frame }, { Util.corner(math.max(4, window.theme.radius - 3)) })
	window.painter:bind(layer, { BackgroundColor3 = "base", BackgroundTransparency = function()
		return 0
	end })
	local control, stop
	control = group:_control(item.name, frame, options, {
		_normalize = function(_, value)
			return if table.find(Effects.names, value) then value else "none"
		end,
		_render = function(c)
			if stop then
				stop()
			end
			stop = Effects.start(c.value, layer, window.painter)
		end,
	})
	frame.Destroying:Once(function()
		stop()
	end)
	return group:_finish(control, item.value, options)
end
local function part(item, options)
	return function(value)
		return ((tonumber(value) or 0) - item.lo) / (options.max - item.lo)
	end
end
function BUILD.progress(group, item, options)
	local at = part(item, options)
	options.value = at(item.value)
	return group:progress(item.text, options), function(control, value)
		control:set(at(value))
	end
end
function BUILD.gauge(group, item, options)
	local at = part(item, options)
	local format = options.format
	options.value, options.text = at(item.value), string.format(format, item.value)
	return group:gauge(item.text, options), function(control, value)
		control:set(at(value), string.format(format, tonumber(value) or 0))
	end
end
function BUILD.spinner(group, item, options)
	options.size = math.min(item.w, 64)
	return group:spinner("", options)
end
function BUILD.stat(group, item, options)
	options.value, options.change, options.level = item.value, if item.hint ~= "" then item.hint else nil, LEVELS[item.style]
	return group:stat(item.text, options), function(control, value)
		control:set(if type(value) == "table" then value else { value = value })
	end
end
function BUILD.list(group, item, options, items)
	options.items, options.value, options.icon, options.height = items, pick(items, item.value), item.icon, item.h
	return group:listBox(item.text, options)
end
function BUILD.table(group, item, options, items)
	local rows = {}
	for i = 2, #items do
		rows[i - 1] = cells(items[i])
	end
	options.columns, options.rows, options.height, options.fill = cells(items[1] or ""), rows, item.h, true
	return group:table(item.text, options)
end
function BUILD.chart(group, item, options, items)
	local values = {}
	for i, line in items do
		values[i] = FormFile.number(line) or 0
	end
	options.value, options.height, options.min, options.max = values, item.h, nil, nil
	if item.style == "bars" then
		return group:barChart(item.text, options)
	end
	return group:lineChart(item.text, options)
end
function BUILD.donut(group, item, options, items)
	local parts = {}
	for i, line in items do
		local name, value = string.match(line, "^([^=]*)=(.*)$")
		parts[i] = { trim(name or line), if value then math.max(0, FormFile.number(value) or 0) else 1 }
	end
	options.items, options.height = parts, item.h
	return group:donut(item.text, options)
end

local function rgb(color)
	return Color3.new(color[1], color[2], color[3])
end
local function colorOf(text: string)
	local hex, alpha = string.match(text, "^#?(%x%x%x%x%x%x)(%x?%x?)$")
	if not hex then
		return nil, 0
	end
	return Color3.fromHex(hex), if #alpha == 2 then 1 - tonumber(alpha, 16) / 255 else 0
end
-- "name = 5" gives name and 5.
local function counted(line: string, usual: number): (string, number)
	local name, value = string.match(line, "^([^=]*)=(.*)$")
	return trim(name or line), if value then FormFile.number(value) or 0 else usual
end
local function halves(text: string): (string, string)
	local one, other = string.match(text, "^([^|]*)|(.*)$")
	return trim(one or text), trim(other or "")
end
function BUILD.shape(group, item, options)
	local look = item.look
	return group:shape(item.style, { id = options.id, height = item.h, color = look.fill and rgb(look.fill), color2 = look.accent and rgb(look.accent), edge = look.edge and rgb(look.edge), line = look.line, radius = look.radius, points = item.hi, inner = item.lo / 100, turn = item.step })
end
function BUILD.drawing(group, item, options, items)
	local strokes = {}
	for _, line in items do
		local first, width, rest = string.match(line, "^(%S+) (%S+) (.*)$")
		local color = if first then colorOf(first) else nil
		if color then
			local points = {}
			for x, y in string.gmatch(rest, "(-?[%d%.]+),(-?[%d%.]+)") do
				table.insert(points, { (tonumber(x) or 0) / 1000, (tonumber(y) or 0) / 1000 })
			end
			if #points > 0 then
				table.insert(strokes, { color = color, width = math.clamp(FormFile.number(width) or 4, 0.5, 100), points = points })
			end
		end
	end
	return group:drawing(strokes, { id = options.id, height = item.h })
end
local SHAPES = { [0] = "dot", "streak", "square", "star", "ring", "heart" }
function BUILD.particles(group, item, options)
	local all: { [string]: any } = { id = options.id, value = item.value, height = item.h }
	for key, value in string.gmatch(item.items, "(%w+)=(%S+)") do
		if key == "color" then
			all.color, all.fade = colorOf(value)
		elseif key == "color2" then
			all.color2, all.fade2 = colorOf(value)
		elseif key == "shape" then
			all.shape = SHAPES[FormFile.number(value) or 0]
		else
			all[if key == "end" then "last" else key] = FormFile.number(value)
		end
	end
	return group:particles(all)
end
function BUILD.bubble(group, item, options)
	options.name, options.time = halves(item.hint)
	options.mine = item.style == "mine"
	return group:bubble(item.text, options)
end
function BUILD.ticker(group, item, options)
	options.speed = item.step
	return group:ticker(item.text, options)
end
function BUILD.activity(group, item, options, items)
	local list = {}
	for i, line in items do
		list[i] = cells(line)
	end
	options.items, options.value = list, item.value + 1
	return group:activity("", options)
end
function BUILD.faq(group, item, options, items)
	local list = {}
	for i, line in items do
		list[i] = { halves(line) }
	end
	options.items, options.value = list, item.value + 1
	return group:faq("", options)
end
function BUILD.price(group, item, options, items)
	options.price, options.per = halves(item.hint)
	options.badge, options.items, options.button = item.icon, items, item.value
	return group:price(item.text, options)
end
function BUILD.countdown(group, item, options)
	return group:countdown(item.text, options)
end
function BUILD.qr(group, item, options)
	options.size = math.min(item.w, (if item.h > 0 then item.h else 150) - (if item.text == "" then 0 else 22))
	return group:qr(item.text, options)
end
function BUILD.segmented(group, item, options, items)
	options.items, options.value = items, pick(items, item.value)
	return group:segmented(item.text, options)
end
function BUILD.hold(group, item, options)
	options.icon, options.seconds, options.style = item.icon, item.step, item.style
	return group:hold(item.text, options)
end
function BUILD.pin(group, item, options)
	options.digits, options.hidden = item.hi, item.style == "hidden"
	return group:pin(item.text, options)
end
function BUILD.password(group, item, options)
	options.placeholder = item.hint
	return group:password(item.text, options)
end
function BUILD.time(group, item, options)
	return group:clock(item.text, options)
end
function BUILD.calendar(group, item, options)
	options.value = string.format("%04d-%02d-%02d", item.value[1], item.value[2], item.value[3])
	return group:calendar("", options)
end
function BUILD.joystick(group, item, options)
	options.size, options.value = math.min(item.w, (if item.h > 0 then item.h else 150) - (if item.text == "" then 0 else 20)), Vector2.new(item.value[1], item.value[2])
	return group:joystick(item.text, options)
end
function BUILD.slots(group, item, options)
	local list = {}
	for i, line in string.split(item.items, "\n") do -- an empty line is an empty place, also at the end
		local icon, count = counted(line, 1)
		list[i] = if icon == "" then "" else { icon = icon, count = count }
	end
	if list[#list] == "" and string.sub(item.items, -1) == "\n" then
		table.remove(list)
	end
	options.items, options.columns, options.value = list, item.hi, item.value + 1
	return group:slots(item.text, options)
end
function BUILD.equalizer(group, item, options, items)
	local values = {}
	for part in string.gmatch(item.value .. ",", "([^,]*),") do
		table.insert(values, FormFile.number(part) or 0)
	end
	options.items, options.value, options.height = items, values, if item.h > 0 then item.h else 160
	return group:equalizer("", options)
end
function BUILD.health(group, item, options)
	options.icon, options.style = item.icon, item.style
	return group:health(item.text, options)
end
function BUILD.radar(group, item, options, items)
	local list = {}
	for i, line in items do
		list[i] = { counted(line, 0) }
	end
	options.items, options.height = list, if item.h > 0 then item.h else 210
	return group:radar("", options)
end
function BUILD.visualizer(group, item, options)
	options.style, options.height, options.value = item.style, if item.h > 0 then item.h else 80, nil
	return group:levels("", options)
end

local FILLS = { shape = true, drawing = true, particles = true, equalizer = true, radar = true, visualizer = true, effect = true, skeleton = true, empty = true, button = true, textarea = true, list = true, table = true, chart = true, donut = true, card = true, tabs = true }

-- ---- how a control differs from the theme ------------------------------------------------------------------

-- These have a surface of their own that takes the colors and corners. The others get one laid behind them.
local SURFACE = { button = true, tile = true, combo = true, multi = true, input = true, textarea = true, number = true, list = true, table = true, stat = true, card = true, iconpicker = true, alert = true, effect = true, price = true }

local function restyle(theme, look)
	theme = table.clone(theme)
	if look.color then
		local color = rgb(look.color)
		theme.text, theme.dim, theme.faint = color, color:Lerp(theme.card, 0.26), color:Lerp(theme.card, 0.5)
	end
	if look.accent then
		Util.accent(theme, rgb(look.accent))
	end
	if look.fill then
		theme.card, theme.field = rgb(look.fill), rgb(look.fill)
		theme.cardT, theme.fieldT = 1 - look.fill[4], 1 - look.fill[4]
	end
	if look.edge then
		theme.edge, theme.edgeT = rgb(look.edge), 1 - look.edge[4]
	end
	if look.radius then
		theme.radius = look.radius
	end
	return theme
end
-- The same window with other colors, for one control.
local function styled(window, look)
	if not (look.color or look.accent or look.fill or look.edge or look.radius or look.font) then
		return window
	end
	local own = setmetatable({ theme = restyle(window.theme, look) }, { __index = window })
	own.painter = Util.painter(own.theme)
	own.themeChanged = Util.signal()
	window.themeChanged:connect(function(name)
		own.theme = restyle(window.theme, look)
		own.painter:setTheme(own.theme)
		own.themeChanged:fire(name)
	end)
	if look.font then
		own._text = function(self, parent, text, props, token, class)
			local label = window._text(self, parent, text, props, token, class)
			label.TextSize = look.font
			return label
		end
	end
	return own
end
local function inner(look)
	return { color = look.color, accent = look.accent, font = look.font } -- what the controls in a card take over
end
Form._styled = styled

local function surface(window, item, holder)
	local look = item.look
	if item.kind == "shape" then
		return -- its colors are its own
	end
	local plain = SURFACE[item.kind]
	local shadow, glow = look.shadow or 0, look.glow or 0
	if look.effect == "glow" then
		glow = math.max(glow, 60)
	end
	if shadow <= 0 and glow <= 0 and (plain or not (look.fill or look.edge or (look.line or 0) > 0)) then
		return
	end
	local frame = new("Frame", { Name = "Surface", Size = UDim2.fromScale(1, 1), ZIndex = 0, Parent = holder }, { Util.corner(math.max(4, window.theme.radius - 3)) })
	if look.fill and not plain then
		frame.BackgroundColor3, frame.BackgroundTransparency = rgb(look.fill), 1 - look.fill[4]
	end
	if not plain and look.line ~= 0 and (look.edge or look.line) then
		window.painter:bind(new("UIStroke", { Thickness = look.line or 1, Parent = frame }), { Color = "edge", Transparency = "edgeT" })
	end
	if shadow > 0 then
		new("UIShadow", { Color = Color3.new(), BlurRadius = UDim.new(0, 6 + shadow * 0.3), Offset = UDim2.fromOffset(0, shadow * 0.06), Transparency = 0.75 - shadow * 0.005, ShowBehindParent = false, Parent = frame })
	end
	if glow > 0 then
		window.painter:bind(new("UIShadow", { BlurRadius = UDim.new(0, 6 + glow * 0.3), Transparency = 0.7 - glow * 0.007, ShowBehindParent = false, Parent = frame }), { Color = "accent" })
	end
end
local FROM = { up = { 0, 24 }, down = { 0, -24 }, left = { 24, 0 }, right = { -24, 0 }, drop = { 0, -68 }, bounce = { 0, 56 }, rise = { 0, 95 }, glide = { -140, 0 } }
local SCALE = { zoom = 0.85, pop = 0.85, elastic = 0.7, shrink = 1.3 }
local STYLE = { pop = Enum.EasingStyle.Back, drop = Enum.EasingStyle.Bounce, bounce = Enum.EasingStyle.Bounce, elastic = Enum.EasingStyle.Elastic }
local function enter(holder, look)
	local seen = (look.opacity or 100) / 100
	if not look.motion then
		return
	end
	local position, from = holder.Position, FROM[look.motion]
	local scale = if SCALE[look.motion] then new("UIScale", { Scale = SCALE[look.motion], Parent = holder }) else nil
	holder.GroupTransparency = 1
	if from then
		holder.Position = position + UDim2.fromOffset(from[1], from[2])
	end
	task.delay(look.delay or 0, function()
		if not holder.Parent then
			return
		end
		Util.tween(holder, 0.5, { GroupTransparency = 1 - seen })
		Util.tween(holder, 0.5, { Position = position }, STYLE[look.motion])
		if scale then
			Util.tween(scale, 0.5, { Scale = 1 }, STYLE[look.motion])
		end
	end)
end

-- What a control starts when it is used: another page, a sound and animations.
local function links(form, entry)
	local item = entry.item
	if item.goes == "" and item.sound == "" and #item.plays == 0 then
		return
	end
	local function run(event: string, way: number, from: number?)
		for _, play in item.plays do
			if play.event == event and form._start then
				form._start(play.clip, way, from)
			end
		end
	end
	local function used()
		run("click", 1, 0)
		if item.sound ~= "" then
			form.sound:fire(item.sound)
		end
		if item.goes ~= "" then
			form.goes:fire(item.goes)
		end
	end
	if FormFile.gives(item) or item.kind == "button" or item.kind == "hold" or item.kind == "price" then
		entry.changed:connect(function()
			run("change", 1, 0)
			used()
		end)
	else
		entry.frame.InputBegan:Connect(function(input)
			if entry.group:_active() and (input.UserInputType == Enum.UserInputType.MouseButton1 or input.UserInputType == Enum.UserInputType.Touch) then
				used()
			end
		end)
	end
	entry.window:_hover(entry.frame, function(over)
		run("hover", if over then 1 else -1, nil)
	end)
end
local function fades(item): boolean
	for _, tracks in item.anim do
		if tracks.fade then
			return true
		end
	end
	return false
end

-- Puts the children of a card, of one page of tabs, or of the form (parent nil) into a frame that was
-- width by height when the form was drawn.
local function place(form, group, parent, page, frame, width, height)
	local window = group.window
	for order, item in form.file.items do
		if item.parent ~= parent or (page and item.page ~= page) then
			continue
		end
		local x = if item.left then UDim.new(0, item.x) elseif item.right then UDim.new(1, item.x - width) else UDim.new(0.5, item.x - width / 2)
		local y = if item.top then UDim.new(0, item.y) elseif item.bottom then UDim.new(1, item.y - height) else UDim.new(0.5, item.y - height / 2)
		local fills = FILLS[item.kind] == true
		local w = if item.left and item.right then UDim.new(1, item.w - width) else UDim.new(0, item.w)
		local h = if item.top and item.bottom and fills and item.kind ~= "button" and item.h > 0 then UDim.new(1, item.h - height) else UDim.new(0, item.h)
		-- only a CanvasGroup can fade with everything in it
		local look = item.look
		local holder = new(if look.motion or (look.opacity or 100) < 100 or fades(item) then "CanvasGroup" else "Frame", { Name = item.name, Position = UDim2.new(x.Scale, x.Offset, y.Scale, y.Offset), Size = UDim2.new(w.Scale, w.Offset, h.Scale, h.Offset), ZIndex = order, Parent = frame })
		if item.h <= 0 then
			holder.AutomaticSize = Enum.AutomaticSize.Y
		end
		holder.Visible = item.visible
		if look.opacity and look.opacity < 100 then
			holder.GroupTransparency = 1 - look.opacity / 100
		end
		local window = styled(group.window, look)
		surface(window, item, holder)
		local own = Group.new(window, holder, `{group._path}/{item.name}`, group)
		table.insert(group.rows, own) -- so a search and a disabled card reach it
		local entry = { item = item, group = own, frame = holder, window = window, changed = Util.signal() }
		form._entries[item.name] = entry

		local items = FormFile.lines(item.items)
		if item.kind == "card" then
			window:_panel(holder)
			local left = CARD_SIDE
			if item.icon ~= "" then
				window:_icon(holder, item.icon, 16, "accent2").Position = UDim2.fromOffset(left + 8, 24)
				left += 24
			end
			window:_text(holder, item.text, { Position = UDim2.fromOffset(left, 12), Size = UDim2.new(1, -left - CARD_SIDE, 0, 24), TextSize = 15, FontFace = window.bold, TextTruncate = Enum.TextTruncate.AtEnd }, "text")
			local inside = new("Frame", { Name = "Inner", Position = UDim2.fromOffset(CARD_SIDE, CARD_TOP), Size = UDim2.new(1, -CARD_SIDE * 2, 1, -CARD_TOP - CARD_SIDE), Parent = holder })
			own.window = styled(group.window, inner(look))
			place(form, own, item, nil, inside, item.w - CARD_SIDE * 2, item.h - CARD_TOP - CARD_SIDE)
		elseif item.kind == "tabs" then
			local pages, texts = {}, {}
			local bar = new("Frame", { Name = "Bar", Size = UDim2.fromOffset(0, 34), AutomaticSize = Enum.AutomaticSize.X, Parent = holder }, { Util.corner(9), Util.list(2, { FillDirection = Enum.FillDirection.Horizontal }), Util.pad(3, 3, 3, 3) })
			window.painter:bind(bar, { BackgroundColor3 = "field", BackgroundTransparency = "fieldT" })
			entry.value = math.clamp(item.value, 0, math.max(0, #items - 1))
			local function show(index: number)
				entry.value = index
				for i, one in pages do
					one.Visible = i - 1 == index
				end
				for _, parts in texts do
					window.painter:update(parts[1])
					window.painter:update(parts[2])
				end
			end
			own.window = styled(group.window, inner(look))
			for i, name in items do
				local button = new("TextButton", { Name = name, Text = "", AutoButtonColor = false, LayoutOrder = i, Size = UDim2.fromScale(0, 1), AutomaticSize = Enum.AutomaticSize.X, Parent = bar }, { Util.corner(7), Util.pad(0, 14, 0, 14) })
				window.painter:bind(button, {
					BackgroundColor3 = "accent",
					BackgroundTransparency = function()
						return if entry.value == i - 1 then 0 else 1
					end,
				})
				local text = window:_text(button, name, { Size = UDim2.fromScale(0, 1), AutomaticSize = Enum.AutomaticSize.X }, function(t)
					return if entry.value == i - 1 then t.onAccent else t.dim
				end)
				texts[i] = { button, text }
				button.Activated:Connect(function()
					if own:_active() and entry.value ~= i - 1 then
						show(i - 1)
						entry.changed:fire(name)
					end
				end)
				pages[i] = new("Frame", { Name = name, Position = UDim2.fromOffset(0, TABS_TOP), Size = UDim2.new(1, 0, 1, -TABS_TOP), Parent = holder })
				place(form, own, item, i - 1, pages[i], item.w, item.h - TABS_TOP)
			end
			entry.get = function()
				return items[entry.value + 1]
			end
			entry.set = function(_, name)
				local at = table.find(items, name)
				if at then
					show(at - 1)
				end
			end
			show(entry.value)
		else
			local options = {
				id = `{form._path}/{item.name}`,
				value = item.value,
				min = item.lo,
				max = if item.hi > item.lo then item.hi else item.lo + 1,
				format = if item.format ~= "" then item.format else "%.0f",
				tooltip = if item.tooltip ~= "" then item.tooltip else nil,
			}
			local control, set = BUILD[item.kind](own, item, options, items)
			entry.control = control
			if set then
				entry.set = set
				entry.value = item.value
			end
			if fills and item.h > 0 then
				control.frame.AutomaticSize = Enum.AutomaticSize.None
				control.frame.Size = UDim2.fromScale(1, 1)
			end
			if options.tooltip and item.value == nil then
				control:tooltip(options.tooltip) -- the others did this themselves
			end
			control.changed:connect(function(value)
				entry.changed:fire(value)
			end)
			if control.activated then
				control.activated:connect(function()
					entry.changed:fire()
				end)
			end
			if item.kind == "table" then
				options.activated = function(row)
					entry.value = row
					entry.changed:fire(row)
				end
				entry.get = function()
					return entry.value
				end
				entry.value = control.value[item.value + 1]
			end
		end
		links(form, entry)
		if look.line and SURFACE[item.kind] then
			for _, part in holder:GetDescendants() do
				if part:IsA("UIStroke") then
					part.Thickness, part.Enabled = look.line, look.line > 0
					break
				end
			end
		end
		if look.effect then
			ItemEffects.start(look.effect, holder, window.painter, look.radius or math.max(4, window.theme.radius - 3))
		end
		enter(holder, look)
		if not item.enabled then
			own._off = true
			window:_cover(holder, true)
		end
	end
end

-- Fills a frame of a window with the form.
function Form.build(group, file, frame, path: string)
	local form = setmetatable({ file = file, window = group.window, title = file.title, frame = frame, _entries = {}, _path = path, goes = Util.signal(), sound = Util.signal(), played = Util.signal() }, Form)
	place(form, group, nil, nil, frame, file.w, file.h)
	Animate.attach(form)
	return form
end

local function entryOf(form, name: string)
	return form._entries[name] or error(`MeGUI: the form "{form.title}" has no control named "{name}"`, 3)
end

-- Runs a function when the user changes or presses a control. It gets the new value. Returns a function that stops it.
function Form:on(name: string, handler: (any) -> ()): () -> ()
	return entryOf(self, name).changed:connect(handler)
end
-- The value of a control: a boolean, a number, text, a Color3, an Enum.KeyCode, the item, or a set of items.
function Form:get(name: string): any
	local entry = entryOf(self, name)
	if entry.get then
		return entry.get()
	elseif entry.set then
		return entry.value
	end
	return if entry.control then entry.control.value else nil
end
-- Changes a value without running the functions of on.
function Form:set(name: string, value: any)
	local entry = entryOf(self, name)
	if entry.set then
		if entry.control then
			entry.value = if type(value) == "table" then value.value else value
		end
		entry.set(entry.control, value)
	elseif entry.control then
		if entry.control._normalize and entry.item.kind ~= "table" and entry.item.kind ~= "badge" and entry.item.kind ~= "chart" and entry.item.kind ~= "donut" then
			entry.control:set(value, true)
		else
			entry.control:set(value)
		end
	end
	return self
end
-- Changes the text of a label or a button.
function Form:setText(name: string, text: string)
	local control = entryOf(self, name).control
	assert(control and control.setText, `MeGUI: "{name}" has no text to change`)
	control:setText(text)
	return self
end
function Form:setVisible(name: string, visible: boolean)
	entryOf(self, name).frame.Visible = visible
	return self
end
-- How much one sees of a control, from 0 to 1. For the whole form: form.window:setOpacity(0.8).
function Form:setOpacity(name: string, opacity: number)
	local entry = entryOf(self, name)
	Util.see(entry.frame, opacity)
	if entry.item.kind == "card" and not entry.frame:IsA("CanvasGroup") then
		entry.window.painter:bind(entry.frame, { BackgroundTransparency = function(t)
			return 1 - (1 - t.cardT) * math.clamp(opacity, 0, 1)
		end })
	end
	return self
end
function Form:setEnabled(name: string, enabled: boolean)
	local entry = entryOf(self, name)
	entry.group._off = not enabled
	self.window:_cover(entry.frame, not enabled)
	return self
end
-- The control itself, with everything it can do. Cards and tabs have none.
function Form:control(name: string)
	return entryOf(self, name).control
end
-- Every value by the name of its control, for example to send it with a RemoteEvent.
function Form:values(): { [string]: any }
	local data = {}
	for name, entry in self._entries do
		local letter = FormFile.kinds[entry.item.kind][3]
		if letter ~= "" then
			data[name] = self:get(name)
		end
	end
	return data
end
-- Plays an animation from the start. The names are in form:animations(). form.played:connect(fn) tells when one has ended.
function Form:play(name: string): boolean
	return self._start ~= nil and self._start(name, 1, 0)
end
-- Stops one animation, or all of them. Everything goes back to its place.
function Form:stop(name: string?)
	for i = #self._runs, 1, -1 do
		if name == nil or self._runs[i].name == name then
			table.remove(self._runs, i)
		end
	end
	if self._show then
		self._show()
	end
	return self
end
-- Shows an animation at a time in seconds, without playing it.
function Form:seek(name: string, seconds: number)
	if self._start and self._start(name, 1, seconds) then
		self._runs[#self._runs].paused = true
		self._show()
	end
	return self
end
function Form:playing(name: string): boolean
	local at = if self._find then self._find(name) else nil
	return at ~= nil and not self._runs[at].done and not self._runs[at].paused
end
function Form:animations(): { string }
	local list = {}
	for i, clip in self.file.clips do
		list[i] = clip.name
	end
	return list
end
function Form:open()
	self.window:setOpen(true)
	return self
end
function Form:close()
	self.window:setOpen(false)
	return self
end

-- Puts a form into a card or a page.
function Group:form(text: string)
	local file, problem = FormFile.parse(text)
	if not file then
		error(`MeGUI: the form can't be read. {problem}`, 2)
	end
	local frame = self:_row("Form", file.h)
	local group = Group.new(self.window, frame, `{self._path}/{file.title}`, self)
	table.insert(self.rows, group)
	return Form.build(group, file, frame, group._path)
end

return Form
