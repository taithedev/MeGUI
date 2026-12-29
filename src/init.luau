--!nonstrict
-- MeGUI for Roblox. https://github.com/taithedev/MeGUI/tree/luau
--
--   local MeGUI = require(game.ReplicatedStorage.MeGUI)
--   local window = MeGUI.window({ title = "Settings", theme = "ocean" })
--   local card = window:page("Audio", "volume"):card("Sound", "volume")
--   card:slider("Volume", { max = 100, value = 60, changed = print })
--
-- Create a window once, from a LocalScript or a plugin. Every control returns an object with
-- value, changed:connect(fn), :set(value), :setVisible(on), :setEnabled(on), :tooltip(text) and :settings(fn).
local GuiService = game:GetService("GuiService")
local Players = game:GetService("Players")
local RunService = game:GetService("RunService")
local UserInputService = game:GetService("UserInputService")

local Effects = require(script.Effects)
local Form = require(script.Form)
local FormFile = require(script.FormFile)
local Group = require(script.Group)
local Icons = require(script.Icons)
local Path = require(script.Path)
local Project = require(script.Project)
local Themes = require(script.Themes)
local Util = require(script.Util)
local new = Util.new

local MeGUI = { version = "1.14.0", themes = table.freeze(table.clone(Themes.order)), effects = table.freeze(table.clone(Effects.names)) }

export type Level = "info" | "success" | "warning" | "error"
export type WindowOptions = {
	title: string,
	subtitle: string?,
	icon: string?,
	theme: string?,
	size: Vector2?,
	sidebar: ("full" | "stacked" | "icons")?,
	toggleKey: Enum.KeyCode?, -- shows and hides the window
	openButton: boolean?, -- a button that opens a hidden window; on touch screens by default
	search: boolean?, -- false hides the search field
	footer: string?,
	profile: { name: string, detail: string?, image: string? }?,
	background: string?, -- an effect behind the window that covers the game
	effect: string?, -- an effect inside the window
	scale: number?,
	opacity: number?, -- how much one sees of the window, from 0 to 1
	open: boolean?, -- false starts hidden
	parent: Instance?, -- defaults to PlayerGui
	font: Font?,
	boldFont: Font?,
	bare: boolean?, -- no sidebar and no pages, only a title bar: fill window.content yourself
	titlebar: boolean?, -- false removes the title bar of a bare window
	resize: boolean?, -- false keeps the size
}

-- ---- shared drawing ------------------------------------------------------------------------------

local parsed = {}
local function strokes(name: string): any
	if parsed[name] == nil then
		local base, sign = string.match(Icons[name] or `@{name}`, "^@(.+)%+(%a+)$") -- "star+check" works for every icon
		if base and Icons[base] then
			parsed[name] = Path.join(strokes(base) or {}, sign) or {}
		else
			parsed[name] = if Icons[name] then Path.parse(Icons[name]) or {} else false
		end
	end
	return parsed[name]
end

-- Adds an icon from 24x24 SVG path data. It is drawn as a stroke.
function MeGUI.registerIcon(name: string, svgPath: string)
	assert(Path.parse(svgPath), `MeGUI: the path of icon "{name}" is not valid`)
	Icons[name] = svgPath
	parsed[name] = nil
end
function MeGUI.icons(): { string }
	local list = {}
	for name in Icons do
		table.insert(list, name)
	end
	table.sort(list)
	return list
end
local iconNames = MeGUI.icons

local function getTheme(name: string)
	local theme = Themes.themes[name]
	if not theme then
		error(`MeGUI: there is no theme named "{name}". Use one of: {table.concat(Themes.order, ", ")}`, 3)
	end
	theme = table.clone(theme)
	-- glass themes have clear fields, so switches and tracks need a color of their own
	theme.track = if theme.fieldT > 0.5 then theme.window:Lerp(theme.text, 0.25) else theme.field
	return theme
end

-- ---- Section: the scrolling content of a page or a tab ----------------------------------------------

local Card = setmetatable({}, { __index = Group })
Card.__index = Card
local Section = setmetatable({}, { __index = Group })
Section.__index = Section

function Section.new(window, path: string)
	local scroll = new("ScrollingFrame", {
		Name = path,
		Size = UDim2.fromScale(1, 1),
		CanvasSize = UDim2.new(),
		AutomaticCanvasSize = Enum.AutomaticSize.Y,
		ScrollingDirection = Enum.ScrollingDirection.Y,
		ScrollBarThickness = 3,
		Visible = false,
		Parent = window._body,
	}, { Util.list(12), Util.pad(14, 14, 14, 14) })
	window.painter:bind(scroll, { ScrollBarImageColor3 = "faint" })
	local self = setmetatable(Group.new(window, scroll, path, nil), Section)
	self.scroll = scroll
	self.cards = {}
	self._blocks = {}
	return self
end

function Section:_next(): number
	self._block = nil -- something full width ends the columns above it
	return Group._next(self)
end

function Section:_arrange()
	local narrow = self.window._narrow
	for _, block in self._blocks do
		block.layout.FillDirection = if narrow then Enum.FillDirection.Vertical else Enum.FillDirection.Horizontal
		for _, column in block.columns do
			column.Size = if narrow then UDim2.fromScale(1, 0) else UDim2.new(0.5, -6, 0, 0)
		end
	end
end

-- Cards fill two columns in turn. Options: column = 1 or 2, full = true for the whole width,
-- and toggle = true or false to put a switch in the header.
function Section:card(title: string, icon: string?, options)
	options = options or {}
	local window = self.window
	local parent, order
	if options.full then
		parent, order = self.list, self:_next()
	else
		local block = self._block
		if not block then
			local layout = Util.list(12, { FillDirection = Enum.FillDirection.Horizontal })
			local frame = new("Frame", { Name = "Columns", Size = UDim2.fromScale(1, 0), AutomaticSize = Enum.AutomaticSize.Y, LayoutOrder = self:_next(), Parent = self.list }, { layout })
			block = { layout = layout, columns = {}, counts = { 0, 0 } }
			for i = 1, 2 do
				block.columns[i] = new("Frame", { Name = `Column{i}`, AutomaticSize = Enum.AutomaticSize.Y, LayoutOrder = i, Parent = frame }, { Util.list(12) })
			end
			table.insert(self._blocks, block)
			self._block = block
			self:_arrange()
		end
		local column = options.column or (if block.counts[1] <= block.counts[2] then 1 else 2)
		block.counts[column] += 1
		parent, order = block.columns[column], block.counts[column]
	end

	local frame = new("Frame", { Name = title, Size = UDim2.fromScale(1, 0), AutomaticSize = Enum.AutomaticSize.Y, LayoutOrder = order, Parent = parent })
	window:_panel(frame)
	local inner = new("Frame", { Name = "Inner", Size = UDim2.fromScale(1, 0), AutomaticSize = Enum.AutomaticSize.Y, Parent = frame }, { Util.list(6), Util.pad(12, 14, 12, 14) })
	local header = new("Frame", { Name = "Header", Size = UDim2.new(1, 0, 0, 24), LayoutOrder = -1, Parent = inner })
	local left = 0
	if icon and icon ~= "" then
		local mark = window:_icon(header, icon, 16, "accent2")
		mark.AnchorPoint, mark.Position = Vector2.new(0, 0.5), UDim2.fromScale(0, 0.5)
		left = 24
	end
	window:_text(header, title, { Position = UDim2.fromOffset(left, 0), Size = UDim2.new(1, -left - 44, 1, 0), TextSize = 15, FontFace = window.bold, TextTruncate = Enum.TextTruncate.AtEnd }, "text")
	local content = new("Frame", { Name = "Content", Size = UDim2.fromScale(1, 0), AutomaticSize = Enum.AutomaticSize.Y, Parent = inner })
	local list = new("Frame", { Name = "List", Size = UDim2.fromScale(1, 0), AutomaticSize = Enum.AutomaticSize.Y, Parent = content }, { Util.list(6) })

	local card = setmetatable(Group.new(window, list, `{self._path}/{title}`, self), Card)
	card.title, card.frame, card._content = title, frame, content
	table.insert(self.cards, card)
	if options.toggle ~= nil then
		local show = Group.switch(window, header, UDim2.fromScale(1, 0.5))
		local control
		control = self:_control(title, header, { id = options.id or `{self._path}/{title}/enabled`, changed = options.changed }, {
			_normalize = function(_, value)
				return value == true
			end,
			_render = function(c, instant)
				show(c.value, instant)
				card._off = not c.value
				window:_cover(content, not c.value)
			end,
		})
		table.remove(self.controls) -- the filter handles it as part of the card
		local button = new("TextButton", { Name = "Hit", Text = "", Size = UDim2.fromScale(1, 1), Parent = header })
		button.Activated:Connect(function()
			if control:_active() then
				control:set(not control.value)
			end
		end)
		card.enabled = self:_finish(control, options.toggle)
	end
	return card
end

function Section:_filter(text: string)
	local function apply(control, show: boolean)
		control._filtered = not show
		control.frame.Visible = show and not control._hidden
	end
	local function matches(name: string): boolean
		return text == "" or string.find(string.lower(name), text, 1, true) ~= nil
	end
	for _, control in self:_all() do
		apply(control, matches(control.label))
	end
	for _, card in self.cards do
		local whole = matches(card.title)
		local any = whole
		for _, control in card:_all() do
			local show = whole or matches(control.label)
			any = any or show
			apply(control, show)
		end
		card.frame.Visible = any
	end
end

-- ---- Page -----------------------------------------------------------------------------------------------

local Page = {}
-- A page has the methods of a section, plus tab.
Page.__index = function(self, key)
	if Page[key] ~= nil then
		return Page[key]
	end
	local method = Section[key]
	if type(method) == "function" then
		return function(_, ...)
			local section = rawget(self, "_main")
			if not section then
				assert(#rawget(self, "tabs") == 0, `MeGUI: page "{rawget(self, "name")}" has tabs, so add content to a tab`)
				section = Section.new(rawget(self, "window"), rawget(self, "name"))
				rawset(self, "_main", section)
				self.window:_refresh()
			end
			return section[key](section, ...)
		end
	end
	return nil
end

-- Adds a tab to the header. Fill it like a page.
function Page.tab(self, name: string)
	assert(rawget(self, "_main") == nil, `MeGUI: page "{self.name}" already has content, so it can't have tabs`)
	local window = self.window
	local section = Section.new(window, `{self.name}/{name}`)
	section.name = name
	table.insert(self.tabs, section)
	local button = new("TextButton", { Name = name, Text = "", AutoButtonColor = false, LayoutOrder = #self.tabs, Size = UDim2.new(0, 0, 1, 0), AutomaticSize = Enum.AutomaticSize.X, Parent = self._bar }, { Util.corner(7), Util.pad(0, 14, 0, 14) })
	local over = false
	window.painter:bind(button, {
		BackgroundColor3 = "accent",
		BackgroundTransparency = function()
			return if self.current == section then 0 else 1
		end,
	})
	local text = window:_text(button, name, { Size = UDim2.fromScale(0, 1), AutomaticSize = Enum.AutomaticSize.X }, function(t)
		return if self.current == section then t.onAccent elseif over then t.text else t.dim
	end)
	section._paint = function()
		window.painter:update(button)
		window.painter:update(text)
	end
	window:_hover(button, function(value)
		over = value
		window.painter:update(text)
	end)
	button.Activated:Connect(function()
		self:showTab(name)
	end)
	if not self.current then
		self.current = section
	end
	section._paint()
	window:_refresh()
	return section
end
function Page.showTab(self, name: string)
	for _, section in self.tabs do
		if section.name == name then
			self.current = section
		end
	end
	for _, section in self.tabs do
		section._paint()
	end
	self.window:_refresh()
end
function Page.show(self)
	self.window:showPage(self.name)
end
-- A small count beside the name. Empty text removes it.
function Page.badge(self, text: string, level: Level?)
	self._showBadge(text, level)
	return self
end

-- ---- Window ------------------------------------------------------------------------------------------------

local Window = {}
Window.__index = Window

function MeGUI.window(options: WindowOptions)
	assert(RunService:IsClient() or options.parent, "MeGUI: create windows from a LocalScript or a plugin")
	local theme = getTheme(options.theme or "ocean")
	local touch = UserInputService.PreferredInput == Enum.PreferredInput.Touch
	local self = setmetatable({
		options = options,
		theme = theme,
		themeName = options.theme or "ocean",
		painter = Util.painter(theme),
		themeChanged = Util.signal(),
		openChanged = Util.signal(),
		pageChanged = Util.signal(),
		isOpen = false,
		pages = {},
		medium = options.font or Font.fromEnum(Enum.Font.BuilderSansMedium),
		bold = options.boldFont or Font.fromEnum(Enum.Font.BuilderSansBold),
		mono = Font.fromEnum(Enum.Font.RobotoMono),
		rowHeight = if touch then 38 else 30,
		_controls = {},
		_pending = {},
		_connections = {},
		_popups = {},
		_look = {},
		_offset = Vector2.zero,
		_seen = 1,
		_size = options.size or Vector2.new(820, 560),
		_order = 0,
		_query = "",
		_iconNames = iconNames,
	}, Window)

	-- The root holds everything, so one UIScale resizes all of it.
	local parent = options.parent or Players.LocalPlayer:WaitForChild("PlayerGui")
	local scale = math.clamp(options.scale or 1, 0.5, 3)
	self._scale = scale
	self.root = new("Frame", { Name = "MeGUI", Size = UDim2.fromScale(1 / scale, 1 / scale) }, { new("UIScale", { Scale = scale }) })
	if parent:IsA("GuiBase2d") then
		self.root.Parent = parent
		self.gui = self.root
	else
		self.gui = new("ScreenGui", { Name = "MeGUI", ResetOnSpawn = false, IgnoreGuiInset = true, DisplayOrder = 50, ZIndexBehavior = Enum.ZIndexBehavior.Sibling })
		self.root.Parent = self.gui
		self.gui.Parent = parent
	end
	self._backdrop = new("Frame", { Name = "Background", Size = UDim2.fromScale(1, 1), ClipsDescendants = true, Visible = false, Parent = self.root })
	self:_buildWindow()
	self._toasts = new("Frame", { Name = "Notifications", AnchorPoint = Vector2.new(1, 1), Position = UDim2.new(1, -16, 1, -16), Size = UDim2.new(0, 300, 1, -32), ZIndex = 90, Parent = self.root }, {
		Util.list(10, { VerticalAlignment = Enum.VerticalAlignment.Bottom }),
	})
	self:_buildOpenButton()

	self:_connect(self.root:GetPropertyChangedSignal("AbsoluteSize"), function()
		self:_layout()
	end)
	self:_connect(UserInputService.InputBegan, function(input, processed)
		if options.toggleKey and input.KeyCode == options.toggleKey and not processed and not self._capturing and not UserInputService:GetFocusedTextBox() then
			self:setOpen(not self.isOpen)
		end
	end)
	self:_layout()
	if options.background then
		self:setBackground(options.background)
	end
	if options.effect then
		self:setEffect(options.effect)
	end
	if options.opacity then
		self:setOpacity(options.opacity)
	end
	if options.open ~= false then
		self:setOpen(true)
	end
	return self
end

function Window:_buildWindow()
	local options, painter = self.options, self.painter
	local radius = self.theme.radius
	local shadow = new("UIShadow", { BlurRadius = UDim.new(0, 44), Offset = UDim2.fromOffset(0, 14), ShowBehindParent = false })
	local function seen(key)
		return function(t)
			return 1 - (1 - t[key]) * self._seen
		end
	end
	painter:bind(shadow, { Color = "shadow", Transparency = seen("shadowT") })
	local edge = new("UIStroke", {})
	painter:bind(edge, { Color = "edge", Transparency = seen("edgeT") })
	self._edges = { shadow, edge }
	-- Active keeps clicks from reaching the game.
	self.frame = new("Frame", { Name = "Window", AnchorPoint = Vector2.new(0.5, 0.5), Active = true, Visible = false, ZIndex = 2, Parent = self.root }, { Util.corner(radius), shadow, edge })
	painter:bind(self.frame, { BackgroundColor3 = "window", BackgroundTransparency = seen("windowT") })
	self._effectLayer = new("Frame", { Name = "Effect", Size = UDim2.fromScale(1, 1), ClipsDescendants = true, ZIndex = 0, Parent = self.frame })

	-- Sidebar
	self._side = new("Frame", { Name = "Sidebar", Size = UDim2.new(0, 180, 1, 0), Parent = self.frame }, { Util.corner(radius) })
	local function sideTransparency(t)
		return if t.sidebarT > 0.2 then 1 else 0
	end
	painter:bind(self._side, { BackgroundColor3 = "sidebar", BackgroundTransparency = sideTransparency })
	-- squares off the corners that touch the page
	painter:bind(new("Frame", { AnchorPoint = Vector2.new(1, 0), Position = UDim2.fromScale(1, 0), Size = UDim2.new(0, radius, 1, 0), Parent = self._side }), { BackgroundColor3 = "sidebar", BackgroundTransparency = sideTransparency })
	painter:bind(new("Frame", { AnchorPoint = Vector2.new(1, 0), Position = UDim2.fromScale(1, 0), Size = UDim2.new(0, 1, 1, 0), ZIndex = 2, Parent = self._side }), { BackgroundColor3 = "edge", BackgroundTransparency = "edgeT" })
	local brand = new("Frame", { Name = "Brand", Position = UDim2.fromOffset(0, 12), Size = UDim2.new(1, 0, 0, 36), Active = true, Parent = self._side })
	self._logo = new("Frame", { Position = UDim2.fromOffset(12, 2), Size = UDim2.fromOffset(32, 32), BackgroundTransparency = 0, BackgroundColor3 = Color3.new(1, 1, 1), Parent = brand }, { Util.corner(9) })
	painter:bind(new("UIGradient", { Rotation = 90, Parent = self._logo }), {
		Color = function(t)
			return ColorSequence.new(t.accent2, t.accent)
		end,
	})
	self:_icon(self._logo, options.icon or "diamond", 18, "onAccent")
	self._brandText = new("Frame", { Position = UDim2.fromOffset(54, 0), Size = UDim2.new(1, -60, 1, 0), Parent = brand })
	local both = options.subtitle ~= nil and options.subtitle ~= ""
	self:_text(self._brandText, options.title, { Size = UDim2.new(1, 0, if both then 0.55 else 1, 0), TextSize = 16, FontFace = self.bold, TextTruncate = Enum.TextTruncate.AtEnd }, "text")
	if both then
		self:_text(self._brandText, options.subtitle, { Position = UDim2.fromScale(0, 0.52), Size = UDim2.fromScale(1, 0.45), TextSize = 12, TextTruncate = Enum.TextTruncate.AtEnd }, "faint")
	end
	local profile = options.profile
	self._nav = new("ScrollingFrame", {
		Name = "Navigation",
		Position = UDim2.fromOffset(0, 60),
		Size = UDim2.new(1, 0, 1, if profile then -122 else -72),
		CanvasSize = UDim2.new(),
		AutomaticCanvasSize = Enum.AutomaticSize.Y,
		ScrollBarThickness = 0,
		Parent = self._side,
	}, { Util.list(4), Util.pad(0, 10, 0, 10) })
	if profile then
		local box = new("Frame", { Name = "Profile", AnchorPoint = Vector2.new(0, 1), Position = UDim2.new(0, 10, 1, -10), Size = UDim2.new(1, -20, 0, 44), Parent = self._side })
		self:_panel(box)
		local face = new("ImageLabel", { Position = UDim2.fromOffset(8, 8), Size = UDim2.fromOffset(28, 28), BackgroundTransparency = 0, Image = profile.image or "", Parent = box }, { Util.corner(-1) })
		painter:bind(face, { BackgroundColor3 = "accent" })
		if not profile.image then
			self:_text(face, string.upper(string.sub(profile.name, 1, 1)), { Size = UDim2.fromScale(1, 1), TextXAlignment = Enum.TextXAlignment.Center, FontFace = self.bold }, "onAccent")
		end
		self._profileText = new("Frame", { Position = UDim2.fromOffset(44, 5), Size = UDim2.new(1, -50, 1, -10), Parent = box })
		self:_text(self._profileText, profile.name, { Size = UDim2.fromScale(1, 0.55), FontFace = self.bold, TextTruncate = Enum.TextTruncate.AtEnd }, "text")
		self:_text(self._profileText, profile.detail or "", { Position = UDim2.fromScale(0, 0.52), Size = UDim2.fromScale(1, 0.45), TextSize = 12, TextTruncate = Enum.TextTruncate.AtEnd }, "faint")
	end

	-- Header, page area and footer
	self._main = new("Frame", { Name = "Main", Parent = self.frame })
	self._header = new("Frame", { Name = "Header", Size = UDim2.new(1, 0, 0, 54), Active = true, Parent = self._main })
	painter:bind(new("Frame", { AnchorPoint = Vector2.new(0, 1), Position = UDim2.fromScale(0, 1), Size = UDim2.new(1, 0, 0, 1), Parent = self._header }), { BackgroundColor3 = "edge", BackgroundTransparency = "edgeT" })
	self._title = self:_text(self._header, "", { Position = UDim2.fromOffset(16, 0), Size = UDim2.new(0.5, -16, 1, 0), TextSize = 17, FontFace = self.bold, TextTruncate = Enum.TextTruncate.AtEnd }, "text")
	local close = new("TextButton", { Name = "Close", Text = "", AnchorPoint = Vector2.new(1, 0.5), Position = UDim2.new(1, -10, 0.5, 0), Size = UDim2.fromOffset(34, 34), ZIndex = 3, Parent = self._header })
	local _, paintClose = self:_icon(close, "x", 16, "dim")
	self:_hover(close, function(over)
		paintClose(if over then "text" else "dim")
	end)
	close.Activated:Connect(function()
		self:setOpen(false)
	end)
	if options.search ~= false then
		local field, focus = Group._field({ window = self }, self._header, { Name = "Search", AnchorPoint = Vector2.new(1, 0.5), Position = UDim2.new(1, -50, 0.5, 0), Size = UDim2.fromOffset(170, 32), ZIndex = 3 })
		self._search = field
		local lens = self:_icon(field, "search", 14, "faint")
		lens.AnchorPoint, lens.Position = Vector2.new(0, 0.5), UDim2.new(0, 10, 0.5, 0)
		local box = self:_text(field, "", { Position = UDim2.fromOffset(32, 0), Size = UDim2.new(1, -40, 1, 0), PlaceholderText = "Search", ClipsDescendants = true }, "text", "TextBox")
		box.ClearTextOnFocus = false
		painter:bind(box, { PlaceholderColor3 = "faint" })
		box.Focused:Connect(function()
			focus(true)
		end)
		box.FocusLost:Connect(function()
			focus(false)
		end)
		box:GetPropertyChangedSignal("Text"):Connect(function()
			self._query = string.lower(string.match(box.Text, "^%s*(.-)%s*$") or "")
			self:_refresh()
		end)
	end
	self._body = new("Frame", { Name = "Body", Position = UDim2.fromOffset(0, 54), Size = UDim2.new(1, 0, 1, if options.footer then -84 else -58), ClipsDescendants = true, Parent = self._main })
	if options.footer then
		self._footer = self:_text(self._main, options.footer, { AnchorPoint = Vector2.new(0, 1), Position = UDim2.new(0, 16, 1, 0), Size = UDim2.new(1, -40, 0, 30), TextSize = 12, TextTruncate = Enum.TextTruncate.AtEnd }, "faint")
	end

	-- Move and resize
	self:_moves(self._header)
	self:_moves(brand)
	if options.bare then
		self._title.Text = options.title
		self._title.Size = UDim2.new(1, -70, 1, 0)
		self._header.Visible = options.titlebar ~= false
		self.content = self._body
		if options.titlebar == false then
			self:_moves(self.frame)
		end
	end
	local grip = new("TextButton", { Name = "Resize", Text = "", Visible = options.resize ~= false, Selectable = false, AnchorPoint = Vector2.new(1, 1), Position = UDim2.fromScale(1, 1), Size = UDim2.fromOffset(20, 20), ZIndex = 5, Parent = self.frame })
	local start, size, offset
	self:_drag(grip, nil, function(position, first)
		if first then
			start, size, offset = position, self._shown, self._offset
		end
		local wanted = size + Vector2.new(position.X - start.X, position.Y - start.Y) / self._scale
		local least = if options.bare then Vector2.new(160, 100) else Vector2.new(360, 280)
		self._size = Vector2.new(math.max(least.X, wanted.X), math.max(least.Y, wanted.Y))
		self:_layout()
		self._offset = offset + (self._shown - size) / 2 -- the top left corner stays in place
		self:_layout()
	end)
end

-- Puts the window at an edge or a corner of the screen: "top left", "bottom", "right" ... or "center".
-- It stays there on every screen until the player drags it.
function Window:dock(where: string)
	local function side(low, high)
		return if string.find(where, low) then -1 elseif string.find(where, high) then 1 else 0
	end
	self._dock = Vector2.new(side("left", "right"), side("top", "bottom"))
	self:_layout()
	return self
end

-- For a window with bare = true: a group that fills it and scrolls. It takes cards and every control.
function Window:body()
	assert(self.options.bare, "MeGUI: body is for a window with bare = true. Others have pages")
	if not self._section then
		self._narrow = self._size.X < 520
		self._section = Section.new(self, "body")
		self._section.scroll.Visible = true
	end
	return self._section
end

-- Dragging this part moves the window.
function Window:_moves(handle)
	local start, from
	self:_drag(handle, nil, function(position, first)
		if first then
			start, from = position, self._offset
			self._dock = nil
		end
		self._offset = from + Vector2.new(position.X - start.X, position.Y - start.Y) / self._scale
		self:_layout()
	end)
end

function Window:_buildOpenButton()
	local button = new("TextButton", { Name = "Open", Text = "", AutoButtonColor = false, AnchorPoint = Vector2.new(0.5, 0), Position = UDim2.new(0.5, 0, 0, 12), Size = UDim2.fromOffset(44, 44), BackgroundTransparency = 0, Visible = false, ZIndex = 3, Parent = self.root }, { Util.corner(-1) })
	self.painter:bind(button, { BackgroundColor3 = "window" })
	self.painter:bind(new("UIStroke", { ApplyStrokeMode = Enum.ApplyStrokeMode.Border, Parent = button }), { Color = "edge", Transparency = "edgeT" })
	self:_icon(button, self.options.icon or "diamond", 20, "accent2")
	button.Activated:Connect(function()
		self:setOpen(true)
	end)
	self._openButton = button
end

function Window:_layout()
	local room = self.root.AbsoluteSize / self._scale
	if room.X < 1 or room.Y < 1 then
		return
	end
	local size = Vector2.new(math.min(self._size.X, math.max(200, room.X - 16)), math.min(self._size.Y, math.max(160, room.Y - 16)))
	self._shown = size
	if self._dock then
		local space = (room - size) / 2 - Vector2.new(16, 16)
		self._offset = Vector2.new(space.X * self._dock.X, space.Y * self._dock.Y)
	end
	-- keep enough of the header on screen to grab it
	local limit = (room + size) / 2 - Vector2.new(90, 0)
	self._offset = Vector2.new(math.clamp(self._offset.X, -limit.X, limit.X), math.clamp(self._offset.Y, math.min(0, size.Y / 2 - room.Y / 2), room.Y / 2 + size.Y / 2 - 54))
	self.frame.Size = UDim2.fromOffset(size.X, size.Y)
	self.frame.Position = UDim2.new(0.5, self._offset.X, 0.5, self._offset.Y)

	if self.options.bare then
		local top = if self.options.titlebar == false then 0 else 54
		self._side.Visible = false
		self._main.Size = UDim2.fromScale(1, 1)
		self._body.Position, self._body.Size = UDim2.fromOffset(0, top), UDim2.new(1, 0, 1, -top)
		return
	end

	local mode = self.options.sidebar or "full"
	if size.X < 640 then
		mode = "icons"
	end
	local width = if mode == "full" then 184 elseif mode == "stacked" then 96 else 56
	self._side.Size = UDim2.new(0, width, 1, 0)
	self._main.Position = UDim2.fromOffset(width, 0)
	self._main.Size = UDim2.new(1, -width, 1, 0)
	self._brandText.Visible = mode == "full"
	self._logo.Position = UDim2.fromOffset(if mode == "full" then 12 else (width - 32) / 2, 2)
	if self._profileText then
		self._profileText.Visible = mode == "full"
	end
	if self._mode ~= mode then
		self._mode = mode
		for _, child in self._nav:GetChildren() do
			if child:GetAttribute("Group") then
				child.Visible = mode == "full"
			end
		end
		for _, page in self.pages do
			page._navMode(mode)
		end
	end
	if self._search then
		self._search.Visible = size.X - width > 430
	end
	local narrow = size.X - width < 520
	if self._narrow ~= narrow then
		self._narrow = narrow
		for _, page in self.pages do
			for _, section in page:_sections() do
				section:_arrange()
			end
		end
	end
end

-- ---- pieces the controls use

function Window:_connect(signal, handler)
	local connection = signal:Connect(handler)
	table.insert(self._connections, connection)
	return connection
end

function Window:_text(parent, text: string, props, token, class: string?)
	local label = new(class or "TextLabel", { Text = text, FontFace = self.medium, TextSize = 14, TextXAlignment = Enum.TextXAlignment.Left })
	for key, value in props do
		label[key] = value
	end
	self.painter:bind(label, { TextColor3 = token })
	label.Parent = parent
	return label
end

-- Returns the icon, centered in its parent, and a function that changes its color.
function Window:_icon(parent, name: string, size: number, token)
	local holder = new("Frame", { Name = "Icon", AnchorPoint = Vector2.new(0.5, 0.5), Position = UDim2.fromScale(0.5, 0.5), Size = UDim2.fromOffset(size, size), LayoutOrder = 1 })
	local lines = {}
	local list = strokes(name)
	if not list then
		warn(`MeGUI: there is no icon named "{name}"`)
		list = {}
	end
	for i, stroke in list do
		local line = new("Path2D", { Thickness = math.max(1.4, size / 11) * self._scale, Parent = holder })
		line:SetControlPoints(Path.points(stroke, 24))
		self.painter:bind(line, { Color3 = token })
		lines[i] = line
	end
	holder.Parent = parent
	return holder, function(newToken, seconds: number?)
		for _, line in lines do
			if self.painter._bound[line] then
				self.painter._bound[line].Color3 = newToken
				self.painter:update(line, seconds or 0.12)
			end
		end
	end
end

function Window:_panel(frame)
	Util.corner(math.max(4, self.theme.radius - 3)).Parent = frame
	self.painter:bind(frame, { BackgroundColor3 = "card", BackgroundTransparency = "cardT" })
	self.painter:bind(new("UIStroke", { Parent = frame }), { Color = "edge", Transparency = "edgeT" })
end

function Window:_hover(gui: GuiObject, handler: (boolean) -> ())
	gui.MouseEnter:Connect(function()
		handler(true)
	end)
	gui.MouseLeave:Connect(function()
		handler(false)
	end)
	gui.SelectionGained:Connect(function()
		handler(true)
	end)
	gui.SelectionLost:Connect(function()
		handler(false)
	end)
end

-- Dims a part and blocks clicks on it.
function Window:_cover(frame: GuiObject, on: boolean)
	local cover = frame:FindFirstChild("Cover")
	if on and not cover then
		cover = new("TextButton", { Name = "Cover", Text = "", AutoButtonColor = false, Selectable = false, Active = true, Size = UDim2.new(1, 4, 1, 0), Position = UDim2.fromOffset(-2, 0), ZIndex = 20, BackgroundTransparency = 1, Parent = frame })
		self.painter:bind(cover, {
			BackgroundColor3 = function(t)
				return if t.cardT > 0.5 then t.window else t.card
			end,
			BackgroundTransparency = function(t)
				return if t.cardT > 0.5 then 0.75 else 0.45
			end,
		})
		Util.corner(8).Parent = cover
	elseif not on and cover then
		cover:Destroy()
	end
end

-- Calls move(position, first) while the pointer is held. Works with mouse and touch.
function Window:_drag(gui: GuiObject, control, move, stop)
	gui.InputBegan:Connect(function(input)
		local mouse = input.UserInputType == Enum.UserInputType.MouseButton1
		if (not mouse and input.UserInputType ~= Enum.UserInputType.Touch) or input.UserInputState ~= Enum.UserInputState.Begin then
			return
		end
		if control and not control:_active() then
			return
		end
		-- a page must not scroll under a finger that moves a slider
		local scroll = gui:FindFirstAncestorWhichIsA("ScrollingFrame")
		if scroll and not mouse then
			scroll.ScrollingEnabled = false
		end
		move(input.Position, true)
		local moved, ended
		local function finish()
			moved:Disconnect()
			ended:Disconnect()
			if scroll then
				scroll.ScrollingEnabled = true
			end
			if stop then
				stop()
			end
		end
		moved = UserInputService.InputChanged:Connect(function(change)
			if change == input or (mouse and change.UserInputType == Enum.UserInputType.MouseMovement) then
				if not gui:IsDescendantOf(game) then
					finish()
				else
					move(change.Position, false)
				end
			end
		end)
		ended = UserInputService.InputEnded:Connect(function(change)
			if change == input or (mouse and change.UserInputType == Enum.UserInputType.MouseButton1) then
				finish()
			end
		end)
	end)
end

-- Left and right on a gamepad or keyboard change a selected slider.
function Window:_arrows(gui: GuiObject, control, change: (number) -> ())
	gui.NextSelectionLeft, gui.NextSelectionRight = gui, gui
	self:_connect(UserInputService.InputBegan, function(input)
		if GuiService.SelectedObject == gui and control:_active() then
			if input.KeyCode == Enum.KeyCode.DPadLeft or input.KeyCode == Enum.KeyCode.Left then
				change(-1)
			elseif input.KeyCode == Enum.KeyCode.DPadRight or input.KeyCode == Enum.KeyCode.Right then
				change(1)
			end
		end
	end)
end

function Window:_register(control, id: string, saves: boolean): string
	if not saves then
		return id
	end
	local key, n = id, 1
	while self._controls[key] do
		n += 1
		key = `{id}#{n}`
	end
	self._controls[key] = control
	if self._pending[key] ~= nil then
		control._pending = self._pending[key]
		self._pending[key] = nil
	end
	control.frame.Destroying:Once(function()
		if self._controls[key] == control then
			self._controls[key] = nil
			self._pending[key] = control:_encode() -- a popover opens with its last values
		end
	end)
	return key
end

function Window:_group(list, path: string)
	return Group.new(self, list, path, nil)
end

-- Opens a panel beside the anchor, or in the middle of the screen without one.
function Window:_popup(anchor: GuiObject?, width: number?, build, onClose)
	local layer = new("TextButton", { Name = "Popup", Text = "", AutoButtonColor = false, Selectable = false, Size = UDim2.fromScale(1, 1), ZIndex = 60 + #self._popups, BackgroundColor3 = Color3.new(), Parent = self.root })
	local shadow = new("UIShadow", { BlurRadius = UDim.new(0, 26), Offset = UDim2.fromOffset(0, 8) })
	self.painter:bind(shadow, { Color = "shadow", Transparency = "shadowT" })
	local edge = new("UIStroke", { ApplyStrokeMode = Enum.ApplyStrokeMode.Border })
	self.painter:bind(edge, { Color = "edge", Transparency = function(t)
		return t.edgeT - 0.04
	end })
	width = width or (anchor :: GuiObject).AbsoluteSize.X / self._scale
	local panel = new("TextButton", { Name = "Panel", Text = "", AutoButtonColor = false, Selectable = false, BackgroundTransparency = 0, Size = UDim2.fromOffset(width, 0), Parent = layer }, { Util.corner(10), shadow, edge })
	self.painter:bind(panel, {
		BackgroundColor3 = function(t)
			return if t.cardT > 0.5 then t.window else t.card:Lerp(t.text, 0.02)
		end,
	})
	local gap = if anchor and width == (anchor :: GuiObject).AbsoluteSize.X / self._scale then 2 else 8
	local edgeSpace = if gap == 2 then 6 else 12
	local layout = Util.list(gap)
	local scroll = new("ScrollingFrame", { Size = UDim2.fromScale(1, 1), CanvasSize = UDim2.new(), AutomaticCanvasSize = Enum.AutomaticSize.Y, ScrollBarThickness = 3, Parent = panel }, { layout, Util.pad(edgeSpace, edgeSpace, edgeSpace, edgeSpace) })
	self.painter:bind(scroll, { ScrollBarImageColor3 = "faint" })

	local popup = { layer = layer }
	local function close()
		local i = table.find(self._popups, popup)
		if i then
			table.remove(self._popups, i)
			layer:Destroy()
			if onClose then
				onClose()
			end
		end
	end
	popup.close = close
	table.insert(self._popups, popup)

	local first = true
	local function place()
		local room = self.root.AbsoluteSize / self._scale
		local height = math.min(layout.AbsoluteContentSize.Y / self._scale + edgeSpace * 2, math.min(420, room.Y - 24))
		panel.Size = UDim2.fromOffset(width, height)
		local x, y
		if anchor then
			local at = (anchor.AbsolutePosition - self.root.AbsolutePosition) / self._scale
			local size = anchor.AbsoluteSize / self._scale
			x = math.clamp(at.X + size.X - width, 8, math.max(8, room.X - width - 8))
			y = at.Y + size.Y + 6
			if y + height > room.Y - 8 then
				y = if at.Y - height - 6 >= 8 then at.Y - height - 6 else math.max(8, room.Y - height - 8)
			end
		else
			x, y = (room.X - width) / 2, (room.Y - height) / 2
		end
		if first then
			first = false
			panel.Position = UDim2.fromOffset(x, y - 8)
			Util.tween(panel, 0.18, { Position = UDim2.fromOffset(x, y) })
		else
			Util.tween(panel, 0, { Position = UDim2.fromOffset(x, y) })
		end
	end
	build(scroll, close, layer)
	place()
	layout:GetPropertyChangedSignal("AbsoluteContentSize"):Connect(place)
	layer.Activated:Connect(function()
		if not popup.sticky then
			close()
		end
	end)
	return popup
end

function Window:_tooltip(frame: GuiObject, text: string)
	local tip, token = nil, 0
	local function hide()
		token += 1
		if tip then
			tip:Destroy()
			tip = nil
		end
	end
	frame.MouseEnter:Connect(function()
		hide()
		local mine = token
		task.delay(0.45, function()
			if token ~= mine or not frame:IsDescendantOf(game) or #self._popups > 0 then
				return
			end
			local at = (frame.AbsolutePosition - self.root.AbsolutePosition) / self._scale
			tip = new("Frame", { Name = "Tooltip", Position = UDim2.fromOffset(at.X, at.Y + frame.AbsoluteSize.Y / self._scale + 6), AutomaticSize = Enum.AutomaticSize.XY, BackgroundTransparency = 0, ZIndex = 80, Parent = self.root }, { Util.corner(7), Util.pad(6, 10, 6, 10), new("UISizeConstraint", { MaxSize = Vector2.new(260, math.huge) }) })
			self.painter:bind(tip, {
				BackgroundColor3 = function(t)
					return t.window:Lerp(t.text, 0.08)
				end,
			})
			self:_text(tip, text, { AutomaticSize = Enum.AutomaticSize.XY, TextWrapped = true, TextSize = 13 }, "text")
		end)
	end)
	frame.MouseLeave:Connect(hide)
	frame.Destroying:Once(hide)
end

-- ---- pages

function Window:_refresh()
	for _, page in self.pages do
		local shown = page == self.currentPage
		page._bar.Visible = shown and #page.tabs > 0
		local current = page._main or page.current
		for _, section in page:_sections() do
			local visible = shown and section == current
			section.list.Visible = visible
			if visible and section._applied ~= self._query then
				section._applied = self._query
				section:_filter(self._query)
			end
		end
	end
	local page = self.currentPage
	self._title.Text = if page and #page.tabs == 0 then page.name else ""
end

-- A small heading above the pages that follow.
function Window:group(name: string)
	self._order += 1
	local label = self:_text(self._nav, name, { Name = name, LayoutOrder = self._order, Size = UDim2.new(1, 0, 0, 26), TextSize = 12, TextYAlignment = Enum.TextYAlignment.Bottom, Visible = self._mode == "full" }, "faint")
	label:SetAttribute("Group", true)
	Util.pad(0, 0, 4, 4).Parent = label
	return self
end

function Window:page(name: string, icon: string?)
	for _, page in self.pages do
		assert(page.name ~= name, `MeGUI: there is already a page named "{name}"`)
	end
	self._order += 1
	local painter = self.painter
	local bar = new("Frame", { Name = name, AnchorPoint = Vector2.new(0, 0.5), Position = UDim2.new(0, 14, 0.5, 0), Size = UDim2.fromOffset(0, 34), AutomaticSize = Enum.AutomaticSize.X, Visible = false, ZIndex = 2, Parent = self._header }, { Util.corner(9), Util.list(2, { FillDirection = Enum.FillDirection.Horizontal }), Util.pad(3, 3, 3, 3) })
	painter:bind(bar, { BackgroundColor3 = "field", BackgroundTransparency = "fieldT" })
	local page = setmetatable({ window = self, name = name, tabs = {}, _bar = bar }, Page)

	local button = new("TextButton", { Name = name, Text = "", AutoButtonColor = false, LayoutOrder = self._order, Parent = self._nav }, { Util.corner(8) })
	local over = false
	local function active()
		return self.currentPage == page
	end
	painter:bind(button, {
		BackgroundColor3 = function(t)
			return if active() and t.solid then t.accent else t.text
		end,
		BackgroundTransparency = function(t)
			return if active() then (if t.solid then 0 else 0.92) elseif over then 0.96 else 1
		end,
	})
	local function ink(t)
		return if active() then (if t.solid then t.onAccent else t.text) elseif over then t.text else t.dim
	end
	local mark, paintMark = self:_icon(button, icon or "diamond", 17, ink)
	local text = self:_text(button, name, { TextTruncate = Enum.TextTruncate.AtEnd }, ink)
	local strip = new("Frame", { AnchorPoint = Vector2.new(0, 0.5), Position = UDim2.fromScale(0, 0.5), BackgroundTransparency = 0, Parent = button }, { Util.corner(-1) })
	painter:bind(strip, {
		BackgroundColor3 = "accent2",
		Size = function(t)
			return UDim2.new(0, 3, if active() and not t.solid then 0.5 else 0, 0)
		end,
	})
	local _, showBadge = Group.pill(self, button, { AnchorPoint = Vector2.new(1, 0.5), Position = UDim2.new(1, -8, 0.5, 0), Size = UDim2.fromOffset(0, 20) })
	local badge = ""
	rawset(page, "_showBadge", function(value, level)
		badge = value
		showBadge(if self._mode == "full" then value else "", level)
	end)
	showBadge("")
	rawset(page, "_navMode", function(mode)
		local stacked = mode == "stacked"
		button.Size = UDim2.new(1, 0, 0, if stacked then 54 else self.rowHeight + 5)
		mark.AnchorPoint = Vector2.new(0.5, 0.5)
		mark.Position = if mode == "full" then UDim2.new(0, 21, 0.5, 0) elseif stacked then UDim2.new(0.5, 0, 0, 18) else UDim2.fromScale(0.5, 0.5)
		text.Visible = mode ~= "icons"
		text.Position = if stacked then UDim2.fromOffset(2, 30) else UDim2.fromOffset(40, 0)
		text.Size = if stacked then UDim2.new(1, -4, 0, 18) else UDim2.new(1, -46, 1, 0)
		text.TextXAlignment = if stacked then Enum.TextXAlignment.Center else Enum.TextXAlignment.Left
		text.TextSize = if stacked then 12 else 14
		showBadge(if mode == "full" then badge else "")
	end)
	rawset(page, "_paint", function()
		painter:update(button)
		painter:update(text)
		painter:update(strip)
		paintMark(ink, 0.18)
	end)
	page._navMode(self._mode or "full")
	self:_hover(button, function(value)
		over = value
		page._paint()
	end)
	button.Activated:Connect(function()
		self:showPage(name)
	end)
	table.insert(self.pages, page)
	if not self.currentPage then
		self:showPage(name)
	end
	return page
end
function Page._sections(self)
	local list = table.clone(rawget(self, "tabs"))
	table.insert(list, rawget(self, "_main"))
	return list
end

function Window:showPage(name: string)
	for _, page in self.pages do
		if page.name == name and page ~= self.currentPage then
			local before = self.currentPage
			self.currentPage = page
			if before then
				before._paint()
			end
			page._paint()
			self:_refresh()
			self.pageChanged:fire(name)
		end
	end
end

-- ---- everything else

function Window:setOpen(open: boolean)
	if self.isOpen == open then
		return
	end
	self.isOpen = open
	local frame = self.frame
	if open then
		self:_layout()
		frame.Visible = true
		if self._shown then
			local target = frame.Position
			frame.Position = target + UDim2.fromOffset(0, 14)
			Util.tween(frame, 0.3, { Position = target })
		end
	else
		for _, popup in table.clone(self._popups) do
			popup.close()
		end
		if UserInputService:GetFocusedTextBox() and (UserInputService:GetFocusedTextBox() :: TextBox):IsDescendantOf(self.root) then
			(UserInputService:GetFocusedTextBox() :: TextBox):ReleaseFocus()
		end
		frame.Visible = false
	end
	self._effectLayer.Visible = open
	self._backdrop.Visible = open and self._backgroundName ~= nil and self._backgroundName ~= "none"
	local want = self.options.openButton
	if want == nil then
		want = self.options.toggleKey == nil or UserInputService.PreferredInput == Enum.PreferredInput.Touch
	end
	self._openButton.Visible = want and not open
	self.openChanged:fire(open)
end

local bright, setAccent = Util.bright, Util.accent
local LOOK_COLORS = { "accent", "window", "card", "text" }

-- The theme of the program, and what the player chose on top of it.
function Window:_paint()
	local look = self._look
	local theme = getTheme(look.theme or self.themeName)
	if self._accent and not look.theme then
		setAccent(theme, self._accent[1], self._accent[2])
	end
	if look.accent then
		setAccent(theme, look.accent)
	end
	if look.window then
		theme.window, theme.sidebar = look.window, look.window:Lerp(Color3.new(), 0.15)
	end
	if look.card or look.window then
		local text = if bright(look.card or look.window) > 0.5 then Color3.new() else Color3.new(1, 1, 1)
		theme.card = look.card or look.window:Lerp(text, 0.05)
		theme.field = theme.card:Lerp(text, 0.07)
		theme.cardT, theme.fieldT, theme.edge = 0, 0, text
		theme.track = theme.field
	end
	-- a text that would vanish on the new colors gives way to black or white
	local text = look.text or theme.text
	if math.abs(bright(text) - bright(theme.card)) < 0.35 and (look.text or look.card or look.window) then
		text = if bright(theme.card) > 0.5 then Color3.fromRGB(20, 22, 26) else Color3.new(1, 1, 1)
	end
	if text ~= theme.text then
		theme.text, theme.dim, theme.faint = text, text:Lerp(theme.card, 0.3), text:Lerp(theme.card, 0.55)
	end
	self.theme = theme
	self.painter:setTheme(theme)
	self.themeChanged:fire(look.theme or self.themeName)
end

function Window:setTheme(name: string)
	getTheme(name) -- an unknown name is an error
	self.themeName = name
	self._accent = nil
	self:_paint()
end

-- What the player chose with Group:look, as a plain table for a data store. Empty when nothing was changed.
function Window:look(): { [string]: string }
	local data = {}
	for key, value in self._look do
		data[key] = if typeof(value) == "Color3" then string.upper(value:ToHex()) else value
	end
	return data
end
-- Takes such a table back. nil removes every choice. Parts that make no sense are left out.
function Window:setLook(data: { [string]: any }?)
	local look = {}
	if type(data) == "table" then
		if type(data.theme) == "string" and Themes.themes[data.theme] then
			look.theme = data.theme
		end
		for _, key in LOOK_COLORS do
			local value = data[key]
			if typeof(value) == "Color3" then
				look[key] = value
			elseif type(value) == "string" and string.match(value, "^%x%x%x%x%x%x$") then
				look[key] = Color3.fromHex(value)
			end
		end
	end
	self._look = look
	self:_paint()
end
-- Changes the accent color until the next setTheme.
function Window:setAccent(color: Color3, second: Color3?)
	self._accent = { color, second }
	self:_paint()
end

-- An effect inside the window.
function Window:setEffect(name: string)
	local stop = Effects.start(name, self._effectLayer, self.painter)
	if self._stopEffect then
		self._stopEffect()
	end
	self._stopEffect = stop
end
-- A full screen behind the window. "none" removes it.
function Window:setBackground(name: string)
	local stop = Effects.start(name, self._backdrop, self.painter)
	if self._stopBackground then
		self._stopBackground()
	else
		self.painter:bind(self._backdrop, { BackgroundColor3 = "base" })
	end
	self._stopBackground = stop
	self._backgroundName = name
	self._backdrop.BackgroundTransparency = 0
	self._backdrop.Visible = self.isOpen and name ~= "none"
end

-- How much one sees of the window and everything in it, from 0 to 1. Its popups stay as they are.
function Window:setOpacity(opacity: number)
	self._seen = math.clamp(opacity, 0, 1)
	local group = self.frame:FindFirstChild("Faded")
	if not group and self._seen < 1 then
		group = new("CanvasGroup", { Name = "Faded", Size = UDim2.fromScale(1, 1), ZIndex = 1 }, { Util.corner(self.theme.radius) })
		for _, part in { self._effectLayer, self._side, self._main } do
			part.Parent = group
		end
		group.Parent = self.frame
	elseif group and self._seen >= 1 then
		for _, part in { self._effectLayer, self._side, self._main } do
			part.Parent = self.frame -- text is sharper without a CanvasGroup
		end
		group:Destroy()
		group = nil
	end
	if group then
		(group :: any).GroupTransparency = 1 - self._seen
	end
	self.painter:update(self.frame, 0)
	for _, part in self._edges do
		self.painter:update(part, 0)
	end
end

function Window:setFooter(text: string)
	assert(self._footer, "MeGUI: set the footer option first")
	self._footer.Text = text
end

local LEVEL_ICONS = { info = "info", success = "success", warning = "warning", error = "error" }
local LEVEL_COLORS = { info = "accent2", success = "success", warning = "warning", error = "danger" }

-- Options: title, text, level and duration in seconds.
function Window:notify(options)
	local level = options.level or "info"
	local slot = new("Frame", { Name = "Notification", Size = UDim2.fromScale(1, 0), AutomaticSize = Enum.AutomaticSize.Y, Parent = self._toasts })
	self._order += 1
	slot.LayoutOrder = self._order
	local toast = new("TextButton", { Text = "", AutoButtonColor = false, Position = UDim2.fromOffset(340, 0), Size = UDim2.fromScale(1, 0), AutomaticSize = Enum.AutomaticSize.Y, BackgroundTransparency = 0, Parent = slot }, { Util.corner(11), Util.pad(12, 14, 12, 14), new("UIShadow", { BlurRadius = UDim.new(0, 20), Transparency = 0.6, Offset = UDim2.fromOffset(0, 6) }) })
	self.painter:bind(toast, { BackgroundColor3 = function(t)
		return if t.cardT > 0.5 then t.window else t.card
	end })
	self.painter:bind(new("UIStroke", { ApplyStrokeMode = Enum.ApplyStrokeMode.Border, Parent = toast }), { Color = "edge", Transparency = "edgeT" })
	local mark = self:_icon(toast, LEVEL_ICONS[level] or "info", 18, LEVEL_COLORS[level] or "accent2")
	mark.AnchorPoint, mark.Position = Vector2.zero, UDim2.fromOffset(0, 1)
	local texts = new("Frame", { Position = UDim2.fromOffset(30, 0), Size = UDim2.new(1, -30, 0, 0), AutomaticSize = Enum.AutomaticSize.Y, Parent = toast }, { Util.list(2) })
	self:_text(texts, options.title or "", { Size = UDim2.new(1, 0, 0, 20), FontFace = self.bold, TextTruncate = Enum.TextTruncate.AtEnd }, "text")
	if options.text and options.text ~= "" then
		self:_text(texts, options.text, { LayoutOrder = 1, Size = UDim2.fromScale(1, 0), AutomaticSize = Enum.AutomaticSize.Y, TextWrapped = true, TextSize = 13 }, "dim")
	end
	Util.tween(toast, 0.35, { Position = UDim2.new() })
	local gone = false
	local function dismiss()
		if gone then
			return
		end
		gone = true
		Util.tween(toast, 0.25, { Position = UDim2.fromOffset(340, 0) }, Enum.EasingStyle.Quad)
		task.delay(0.26, function()
			slot:Destroy()
		end)
	end
	toast.Activated:Connect(dismiss)
	task.delay(options.duration or 4, dismiss)
	return dismiss
end

-- A dialog. Options: title, text, width, build = function(group, close), and
-- buttons = { { "Delete", style = "danger", activated = fn }, ... }. Every button closes the dialog.
function Window:modal(options)
	local popup
	popup = self:_popup(nil, options.width or 380, function(list, close, layer)
		Util.tween(layer, 0.2, { BackgroundTransparency = 0.45 })
		local group = self:_group(list, `modal/{options.title}`)
		group:heading(options.title)
		if options.text then
			group:text(options.text)
		end
		if options.build then
			options.build(group, close)
		end
		local row = group:row()
		for _, entry in options.buttons or { { "OK", style = "accent" } } do
			row:button(entry[1], {
				style = entry.style,
				icon = entry.icon,
				activated = function()
					close()
					if entry.activated then
						entry.activated()
					end
				end,
			})
		end
	end)
	popup.sticky = true
	return popup.close
end

-- Every value as a plain table, ready for a RemoteEvent and a data store.
function Window:save(): { [string]: any }
	local data = table.clone(self._pending)
	for key, control in self._controls do
		data[key] = control:_encode()
	end
	if next(self._look) then
		data["MeGUI.look"] = self:look()
	end
	return data
end
-- Sets every control from a saved table. Controls you add later take their value then.
function Window:load(data: { [string]: any })
	for key, value in data do
		local control = self._controls[key]
		if key == "MeGUI.look" then
			self:setLook(value)
		elseif control then
			control:set(control:_decode(value))
		else
			self._pending[key] = value
		end
	end
end

function Window:destroy()
	for _, connection in self._connections do
		connection:Disconnect()
	end
	table.clear(self._connections)
	for _, stop in { self._stopEffect or false, self._stopBackground or false } do
		if stop then
			stop()
		end
	end
	self.gui:Destroy()
end

-- ---- forms -----------------------------------------------------------------------------------------------------

-- Opens a form made with the MeGUI designer as a window. text is what the .megui file holds. Options are
-- those of a window, and win over what the file says.
--
--   local form = MeGUI.form(text)
--   form:on("save", function() print(form:get("name")) end)
local PAD = 14
local function sizeOf(file, titlebar: boolean): Vector2
	return Vector2.new(file.w + PAD * 2, file.h + PAD * 2 + (if titlebar then 54 else 0))
end
-- A window that looks as the form says.
local function windowFor(file, options)
	local all: { [string]: any } = {
		title = file.title,
		theme = if Themes.themes[file.theme] then file.theme else nil,
		effect = if table.find(Effects.names, file.background) then file.background else nil,
		size = sizeOf(file, file.titlebar),
		titlebar = file.titlebar,
		resize = file.resize,
		opacity = if file.look.opacity then file.look.opacity / 100 else nil,
		search = false,
	}
	for key, value in options or {} do
		all[key] = value
	end
	all.bare = true
	local window = MeGUI.window(all :: any)
	local look = file.look
	if look.accent then
		window:setAccent(Color3.new(look.accent[1], look.accent[2], look.accent[3]))
	end
	if look.fill then
		window.painter:bind(window.frame, { BackgroundColor3 = function()
			return Color3.new(look.fill[1], look.fill[2], look.fill[3])
		end })
	end
	if look.edge then
		window.painter:bind(window._edges[2], { Color = function()
			return Color3.new(look.edge[1], look.edge[2], look.edge[3])
		end })
	end
	if look.line then
		window._edges[2].Thickness, window._edges[2].Enabled = look.line, look.line > 0
	end
	if look.radius then
		window.frame:FindFirstChild("UICorner").CornerRadius = UDim.new(0, look.radius)
	end
	return window
end
local function fill(window, file, path: string)
	local frame = new("Frame", { Name = "Form", Position = UDim2.fromOffset(PAD, PAD), Size = UDim2.new(1, -PAD * 2, 1, -PAD * 2), Parent = window._body })
	return Form.build(Group.new(Form._styled(window, { color = file.look.color, font = file.look.font }), frame, path, nil), file, frame, path)
end
function MeGUI.form(text: string, options: { [string]: any }?)
	if Project.is(text) then
		error("MeGUI: this is a project with several pages. Open it with MeGUI.project", 2)
	end
	local file, problem = FormFile.parse(text)
	if not file then
		error(`MeGUI: the form can't be read. {problem}`, 2)
	end
	local window = windowFor(file, options)
	local form = fill(window, file, file.title)
	form.goes:connect(function(where)
		if where == "close" then
			window:setOpen(false)
		end
	end)
	return form
end

-- ---- projects ---------------------------------------------------------------------------------------------------

-- What is in the text of a form or a project, without opening it: { project, title, pages = { { name, items } } }.
-- An item is { name, kind, text, goes, value }: value tells if people can change something there. Without pages, problem says why.
function MeGUI.read(text: string)
	local result: { [string]: any } = { project = Project.is(text) }
	local pages
	if result.project then
		local project, problem = Project.parse(text)
		if not project then
			result.problem = problem
			return result
		end
		result.title, pages = project.title, project.pages
	else
		local file, problem = FormFile.parse(text)
		if not file then
			result.problem = problem
			return result
		end
		result.title, pages = file.title, { { name = file.title, file = file } }
	end
	result.pages = {}
	for i, page in pages do
		local items = {}
		for k, item in page.file.items do
			items[k] = { name = item.name, kind = item.kind, text = item.text, goes = item.goes, value = FormFile.gives(item) }
		end
		result.pages[i] = { name = page.name, items = items }
	end
	return result
end

local Pages = {}
Pages.__index = Pages

-- Opens a project of MeGUI Hub: several forms in one window. A control that goes to a page does it on its own.
--
--   local app = MeGUI.project(text)
--   app:on("home/start", function() print(app:get("settings/volume")) end)
function MeGUI.project(text: string, options: { [string]: any }?)
	local project, problem = Project.parse(text)
	if not project then
		error(`MeGUI: the project can't be read. {problem}`, 2)
	end
	local start = 1
	for i, page in project.pages do
		if page.name == project.start then
			start = i
		end
	end
	local all = table.clone(options or {})
	all.title = all.title or (if project.title ~= "" then project.title else nil)
	local window = windowFor(project.pages[start].file, all)
	local self = setmetatable({ window = window, title = project.title, forms = {}, pages = {}, current = project.start, pageChanged = Util.signal(), sound = Util.signal(), _files = {}, _change = project.change, _was = {} }, Pages)
	for i, page in project.pages do
		local form = fill(window, page.file, `{project.title}/{page.name}`)
		form.frame.Visible = i == start
		self.forms[page.name], self.pages[i], self._files[page.name] = form, page.name, page.file
		form.goes:connect(function(where)
			if where == "back" then
				self:back()
			elseif where == "close" then
				window:setOpen(false)
			elseif self.forms[where] then
				self:go(where)
			else
				warn(`MeGUI: there is no page named "{where}"`)
			end
		end)
		form.sound:connect(function(name)
			self.sound:fire(name)
		end)
	end
	return self
end

function Pages:_show(name: string, back: boolean)
	local before, form, file = self.forms[self.current], self.forms[name], self._files[name]
	local window = self.window
	self.current = name
	before.frame.Visible = false
	form.frame.Visible = true
	if file.theme ~= "" and file.theme ~= window.themeName and Themes.themes[file.theme] then
		window:setTheme(file.theme)
	end
	window:setEffect(if table.find(Effects.names, file.background) then file.background else "none")
	local size = sizeOf(file, window.options.titlebar ~= false)
	if size ~= window._size then
		window._size = size
		window:_layout()
	end
	local home = UDim2.fromOffset(PAD, PAD)
	local from = if self._change == "slide" then UDim2.fromOffset(if back then -40 else 40, 0) elseif self._change == "rise" then UDim2.fromOffset(0, 40) else nil
	if from then
		form.frame.Position = home + from
		Util.tween(form.frame, 0.35, { Position = home })
	end
	if self._change ~= "none" then
		-- a cover in the color of the window fades away, so the page itself stays sharp
		local cover = new("Frame", { Name = "Change", Size = UDim2.fromScale(1, 1), ZIndex = 50, BackgroundTransparency = 0, BackgroundColor3 = window.theme.window, Parent = window._body })
		Util.tween(cover, 0.3, { BackgroundTransparency = 1 })
		task.delay(0.32, function()
			cover:Destroy()
		end)
	end
	for _, clip in file.clips do
		if clip.open then
			form:play(clip.name)
		end
	end
	self.pageChanged:fire(name)
end
-- Shows another page.
function Pages:go(name: string)
	assert(self.forms[name], `MeGUI: there is no page named "{name}"`)
	if name ~= self.current then
		table.insert(self._was, self.current)
		if #self._was > 100 then
			table.remove(self._was, 1)
		end
		self:_show(name, false)
	end
	return self
end
-- The page before this one. Returns false when there is none.
function Pages:back(): boolean
	local name = table.remove(self._was)
	if not name then
		return false
	end
	self:_show(name, true)
	return true
end
-- The form of a page, or of the current one.
function Pages:form(name: string?)
	return self.forms[name or self.current] or error(`MeGUI: there is no page named "{name}"`, 2)
end
local function partOf(self, path: string)
	local page, control = string.match(path, "^(.*)/([^/]*)$")
	return self:form(page), control or path
end
-- A control of a page is "page/control". Without a page it is one of the current page.
function Pages:on(path: string, handler: (any) -> ()): () -> ()
	local form, name = partOf(self, path)
	return form:on(name, handler)
end
function Pages:get(path: string): any
	local form, name = partOf(self, path)
	return form:get(name)
end
function Pages:set(path: string, value: any)
	local form, name = partOf(self, path)
	form:set(name, value)
	return self
end
-- Every value, with names such as "settings/volume".
function Pages:values(): { [string]: any }
	local data = {}
	for page, form in self.forms do
		for name, value in form:values() do
			data[`{page}/{name}`] = value
		end
	end
	return data
end
function Pages:open()
	self.window:setOpen(true)
	return self
end
function Pages:close()
	self.window:setOpen(false)
	return self
end

-- ---- in the world ------------------------------------------------------------------------------------------------

-- A side of a part as a screen. Use what it returns as the parent of a window or a form:
--   MeGUI.form(text, { parent = MeGUI.surface(workspace.Shop.Sign, { face = Enum.NormalId.Front }) })
-- It is in PlayerGui, so that people can press what is on it. Destroy it when you do not need it any more.
function MeGUI.surface(part: BasePart, options: { face: Enum.NormalId?, pixelsPerStud: number?, alwaysOnTop: boolean?, maxDistance: number?, parent: Instance? }?): SurfaceGui
	local how: any = options or {}
	return new("SurfaceGui", {
		Name = "MeGUISurface",
		Adornee = part,
		Face = how.face or Enum.NormalId.Front,
		SizingMode = Enum.SurfaceGuiSizingMode.PixelsPerStud,
		PixelsPerStud = math.clamp(how.pixelsPerStud or 50, 5, 200),
		AlwaysOnTop = how.alwaysOnTop == true,
		MaxDistance = how.maxDistance or 100,
		LightInfluence = 0,
		ResetOnSpawn = false,
		ZIndexBehavior = Enum.ZIndexBehavior.Sibling,
		Parent = how.parent or Players.LocalPlayer:WaitForChild("PlayerGui"),
	}) :: any
end
-- Floats over a part or an attachment and always looks at the player, such as a name or a health bar. size is in pixels, offset in studs.
function MeGUI.billboard(over: BasePart | Attachment, options: { size: Vector2?, offset: Vector3?, alwaysOnTop: boolean?, maxDistance: number?, parent: Instance? }?): BillboardGui
	local how: any = options or {}
	local size = how.size or Vector2.new(240, 80)
	return new("BillboardGui", {
		Name = "MeGUIBillboard",
		Adornee = over,
		Size = UDim2.fromOffset(size.X, size.Y),
		StudsOffsetWorldSpace = how.offset or Vector3.new(0, 3, 0),
		AlwaysOnTop = how.alwaysOnTop == true,
		MaxDistance = how.maxDistance or 60,
		LightInfluence = 0,
		Active = true,
		ResetOnSpawn = false,
		ZIndexBehavior = Enum.ZIndexBehavior.Sibling,
		Parent = how.parent or Players.LocalPlayer:WaitForChild("PlayerGui"),
	}) :: any
end

-- ---- loading screen --------------------------------------------------------------------------------------------

-- A full screen while your game loads. Call set(fraction, status) as you go, and finish() at the end.
function MeGUI.loading(options: { title: string, status: string?, icon: string?, theme: string?, background: string?, parent: Instance? })
	local window = MeGUI.window({ title = options.title, theme = options.theme, parent = options.parent, open = false, openButton = false, search = false })
	window.gui.Name = "MeGUILoading"
	if window.gui:IsA("ScreenGui") then
		window.gui.DisplayOrder = 100
	end
	window:setBackground(options.background or "aurora")
	window._backdrop.Visible = true
	local center = new("Frame", { AnchorPoint = Vector2.new(0.5, 0.5), Position = UDim2.fromScale(0.5, 0.5), Size = UDim2.fromOffset(300, 190), ZIndex = 5, Parent = window.root })
	local logo = new("Frame", { AnchorPoint = Vector2.new(0.5, 0), Position = UDim2.fromScale(0.5, 0), Size = UDim2.fromOffset(64, 64), BackgroundTransparency = 0, BackgroundColor3 = Color3.new(1, 1, 1), Parent = center }, { Util.corner(18) })
	window.painter:bind(new("UIGradient", { Rotation = 90, Parent = logo }), {
		Color = function(t)
			return ColorSequence.new(t.accent2, t.accent)
		end,
	})
	local glow = new("UIShadow", { BlurRadius = UDim.new(0, 40), Parent = logo })
	window.painter:bind(glow, { Color = "accent" })
	window:_icon(logo, options.icon or "diamond", 34, "onAccent")
	window:_text(center, options.title, { Position = UDim2.fromOffset(0, 82), Size = UDim2.new(1, 0, 0, 28), TextSize = 24, FontFace = window.bold, TextXAlignment = Enum.TextXAlignment.Center }, "text")
	local status = window:_text(center, options.status or "Loading", { Position = UDim2.fromOffset(0, 112), Size = UDim2.new(1, 0, 0, 22), TextXAlignment = Enum.TextXAlignment.Center }, "dim")
	local track = new("Frame", { Position = UDim2.fromOffset(20, 152), Size = UDim2.new(1, -40, 0, 5), BackgroundTransparency = 0.85, ClipsDescendants = true, Parent = center }, { Util.corner(-1) })
	window.painter:bind(track, { BackgroundColor3 = "text" })
	local fill = new("Frame", { Size = UDim2.fromScale(0, 1), BackgroundTransparency = 0, Parent = track }, { Util.corner(-1) })
	window.painter:bind(fill, { BackgroundColor3 = "accent2" })
	local known = false
	window:_connect(RunService.RenderStepped, function()
		local t = os.clock()
		glow.Transparency = 0.5 + 0.2 * math.sin(t * 3)
		if not known then
			fill.Size = UDim2.fromScale(0.35, 1)
			fill.Position = UDim2.fromScale((t * 0.8) % 1.35 - 0.35, 0)
		end
	end)
	return {
		set = function(_, fraction: number?, text: string?)
			if fraction then
				if not known then
					known = true
					fill.Position, fill.Size = UDim2.new(), UDim2.fromScale(0, 1)
				end
				Util.tween(fill, 0.3, { Size = UDim2.fromScale(math.clamp(fraction, 0, 1), 1) })
			end
			if text then
				status.Text = text
			end
		end,
		finish = function(self)
			self:set(1)
			task.wait(0.35)
			Util.tween(window.root, 0.45, { Position = UDim2.fromScale(0, -1.05) }, Enum.EasingStyle.Quad)
			task.wait(0.5)
			window:destroy()
		end,
	}
end

return MeGUI
