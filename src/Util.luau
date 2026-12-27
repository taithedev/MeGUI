--!nonstrict
local GuiService = game:GetService("GuiService")
local TweenService = game:GetService("TweenService")

local Util = {}

function Util.new(class: string, props: { [string]: any }?, children: { Instance }?): any
	local inst = Instance.new(class) :: any
	local parent = nil
	if inst:IsA("GuiObject") then
		inst.BorderSizePixel = 0
		inst.BackgroundTransparency = 1
	end
	for key, value in props or {} do
		if key == "Parent" then
			parent = value
		else
			inst[key] = value
		end
	end
	for _, child in children or {} do
		child.Parent = inst
	end
	inst.Parent = parent
	return inst
end

function Util.corner(radius: number): UICorner
	return Util.new("UICorner", { CornerRadius = if radius < 0 then UDim.new(1, 0) else UDim.new(0, radius) })
end

function Util.pad(top: number, right: number, bottom: number, left: number): UIPadding
	return Util.new("UIPadding", {
		PaddingTop = UDim.new(0, top),
		PaddingRight = UDim.new(0, right),
		PaddingBottom = UDim.new(0, bottom),
		PaddingLeft = UDim.new(0, left),
	})
end

function Util.list(gap: number, props: { [string]: any }?): UIListLayout
	local layout = Util.new("UIListLayout", { Padding = UDim.new(0, gap), SortOrder = Enum.SortOrder.LayoutOrder })
	for key, value in props or {} do
		layout[key] = value
	end
	return layout
end

-- A small event: connect returns a function that disconnects.
local Signal = {}
Signal.__index = Signal
function Util.signal()
	return setmetatable({ _handlers = {} }, Signal)
end
function Signal:connect(handler: (...any) -> ()): () -> ()
	local entry = { handler }
	table.insert(self._handlers, entry)
	return function()
		local i = table.find(self._handlers, entry)
		if i then
			table.remove(self._handlers, i)
		end
	end
end
function Signal:fire(...)
	for _, entry in table.clone(self._handlers) do
		task.spawn(entry[1], ...) -- an error in one handler does not stop the others
	end
end

local TWEENABLE = { number = true, Color3 = true, UDim2 = true, UDim = true, Vector2 = true }

function Util.tween(inst: Instance, seconds: number, goals: { [string]: any }, style: Enum.EasingStyle?)
	local animated = {}
	for key, value in goals do
		if seconds > 0 and TWEENABLE[typeof(value)] and not GuiService.ReducedMotionEnabled then
			animated[key] = value
		else
			(inst :: any)[key] = value
		end
	end
	if next(animated) then
		local tween = TweenService:Create(inst, TweenInfo.new(seconds, style or Enum.EasingStyle.Quint, Enum.EasingDirection.Out), animated)
		tween:Play()
		return tween
	end
	return nil
end

-- Remembers which theme color every property uses, and repaints when the theme or a state changes.
local Painter = {}
Painter.__index = Painter
function Util.painter(theme)
	return setmetatable({ theme = theme, _bound = {} }, Painter)
end
function Painter:_goals(props)
	local goals = {}
	for key, source in props do
		if type(source) == "function" then
			goals[key] = source(self.theme)
		else
			goals[key] = self.theme[source]
		end
	end
	return goals
end
-- Values are names of theme colors, or functions from the theme to a value.
function Painter:bind(inst: Instance, props: { [string]: any })
	if not self._bound[inst] then
		self._bound[inst] = {}
		inst.Destroying:Once(function()
			self._bound[inst] = nil
		end)
	end
	for key, source in props do
		self._bound[inst][key] = source
	end
	Util.tween(inst, 0, self:_goals(props))
	return inst
end
function Painter:update(inst: Instance, seconds: number?)
	local props = self._bound[inst]
	if props then
		Util.tween(inst, seconds or 0.18, self:_goals(props))
	end
end
function Painter:setTheme(theme, seconds: number?)
	self.theme = theme
	for inst in self._bound do
		self:update(inst, seconds or 0.4)
	end
end

local function bright(color: Color3): number
	return color.R * 0.299 + color.G * 0.587 + color.B * 0.114
end
Util.bright = bright
-- Puts another accent color into a theme, with text on it that one can read.
function Util.accent(theme, color: Color3, second: Color3?)
	theme.accent, theme.accent2 = color, second or color:Lerp(Color3.new(1, 1, 1), 0.2)
	theme.onAccent = if bright(color) > 0.68 then Color3.fromRGB(20, 22, 26) else Color3.new(1, 1, 1)
end

-- Fades a frame with everything in it. Only a CanvasGroup can, so one goes between the frame and what it holds.
function Util.see(frame: GuiObject, opacity: number): GuiObject
	opacity = math.clamp(opacity, 0, 1)
	if frame:IsA("CanvasGroup") then
		(frame :: any).GroupTransparency = 1 - opacity
		return frame
	end
	local group = frame:FindFirstChild("Faded") :: any
	if not group then
		if opacity >= 1 then
			return frame
		end
		group = Util.new("CanvasGroup", { Name = "Faded", Size = if frame.AutomaticSize == Enum.AutomaticSize.Y then UDim2.fromScale(1, 0) else UDim2.fromScale(1, 1), AutomaticSize = frame.AutomaticSize })
		for _, child in frame:GetChildren() do
			if child:IsA("UICorner") then
				Util.new("UICorner", { CornerRadius = (child :: any).CornerRadius, Parent = group })
			else
				child.Parent = group
			end
		end
		group.Parent = frame
	end
	group.GroupTransparency = 1 - opacity
	return frame
end

return Util
