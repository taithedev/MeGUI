--!nonstrict
-- What a control of a form can do to be noticed: a frame of light, sparks, a shock when it is clicked.
-- Everything is laid over the control with plain frames that let clicks through.
local GuiService = game:GetService("GuiService")
local RunService = game:GetService("RunService")
local UserInputService = game:GetService("UserInputService")
local Util = require(script.Parent.Util)
local new = Util.new

local ItemEffects = {}
local builders = {} -- each gets fx and returns what to do in every frame: function(t, width, height)
local WHITE = Color3.new(1, 1, 1)

local function light(theme)
	return theme.accent2:Lerp(WHITE, 0.4)
end
-- Pixels out over the control on every side, with a border.
local function outline(fx, out, thickness, color)
	local stroke = new("UIStroke", { Thickness = thickness })
	fx.painter:bind(stroke, { Color = color })
	local frame = new("Frame", { AnchorPoint = Vector2.new(0.5, 0.5), Position = UDim2.fromScale(0.5, 0.5), Size = UDim2.new(1, out * 2, 1, out * 2), Parent = fx.layer }, { Util.corner(fx.radius + out), stroke })
	return stroke, frame
end
local function halo(fx, blur)
	local shadow = new("UIShadow", { BlurRadius = UDim.new(0, blur), ShowBehindParent = false })
	fx.painter:bind(shadow, { Color = "accent" })
	new("Frame", { Size = UDim2.fromScale(1, 1), Parent = fx.layer }, { Util.corner(fx.radius), shadow })
	return shadow
end
local function piece(fx, color, round)
	local frame = new("Frame", { AnchorPoint = Vector2.new(0.5, 0.5), BackgroundTransparency = 0, Parent = fx.layer }, if round then { Util.corner(-1) } else nil)
	return fx.painter:bind(frame, { BackgroundColor3 = color })
end
-- The point a part of the way around the border, from the top left.
local function along(p, w, h)
	local d = p % 1 * 2 * (w + h)
	if d < w then
		return d, 0
	elseif d < w + h then
		return w, d - w
	elseif d < 2 * w + h then
		return 2 * w + h - d, h
	end
	return 0, 2 * (w + h) - d
end
local function put(frame, x, y, w, h)
	frame.Position = UDim2.fromScale(x / w, y / h) -- a part of the control, so a scaled window is right too
end
-- Lights that run along the border.
local function runner(fx, thickness, color, speed, width)
	local stroke = outline(fx, 0, thickness, color)
	local gradient = new("UIGradient", {
		Transparency = NumberSequence.new({
			NumberSequenceKeypoint.new(0, 1),
			NumberSequenceKeypoint.new(0.5 - width, 1),
			NumberSequenceKeypoint.new(0.5, 0),
			NumberSequenceKeypoint.new(0.5 + width, 1),
			NumberSequenceKeypoint.new(1, 1),
		}),
		Parent = stroke,
	})
	return function(t)
		gradient.Rotation = t * speed % 360
	end
end
-- Calls back with the place of a click or of the mouse on the control.
local function onPointer(fx, signal, wanted, callback)
	table.insert(fx.connections, UserInputService[signal]:Connect(function(input)
		if wanted[input.UserInputType] and fx.layer.Visible then
			local at, size = fx.layer.AbsolutePosition, fx.layer.AbsoluteSize
			local x, y = input.Position.X - at.X, input.Position.Y - at.Y
			callback(x, y, x >= 0 and y >= 0 and x <= size.X and y <= size.Y)
		end
	end))
end
local CLICK = { [Enum.UserInputType.MouseButton1] = true, [Enum.UserInputType.Touch] = true }
local MOVE = { [Enum.UserInputType.MouseMovement] = true, [Enum.UserInputType.Touch] = true }

function builders.edge(fx)
	return runner(fx, 1.6, "accent2", 120, 0.16)
end
function builders.chase(fx)
	local a, b = runner(fx, 2, "accent", 170, 0.1), runner(fx, 2, light, 170, 0.05)
	return function(t)
		a(t)
		b(t + 0.7)
	end
end
function builders.rainbow(fx)
	local keys = {}
	for i = 0, 6 do
		keys[i + 1] = ColorSequenceKeypoint.new(i / 6, Color3.fromHSV(i / 6 % 1, 0.75, 1))
	end
	local stroke = new("UIStroke", { Thickness = 2, Color = WHITE })
	local gradient = new("UIGradient", { Color = ColorSequence.new(keys), Parent = stroke })
	new("Frame", { Size = UDim2.fromScale(1, 1), Parent = fx.layer }, { Util.corner(fx.radius), stroke })
	return function(t)
		gradient.Rotation = t * 60 % 360
	end
end
function builders.shine(fx)
	fx.layer.ClipsDescendants = true
	local gradient = new("UIGradient", {
		Rotation = 20,
		Transparency = NumberSequence.new({ NumberSequenceKeypoint.new(0, 1), NumberSequenceKeypoint.new(0.4, 1), NumberSequenceKeypoint.new(0.5, 0.7), NumberSequenceKeypoint.new(0.6, 1), NumberSequenceKeypoint.new(1, 1) }),
	})
	new("Frame", { Size = UDim2.fromScale(1, 1), BackgroundTransparency = 0, BackgroundColor3 = WHITE, Parent = fx.layer }, { Util.corner(fx.radius), gradient })
	return function(t)
		gradient.Offset = Vector2.new(math.min(t % 3, 1.2) / 1.2 * 2 - 1, 0) -- then it waits
	end
end
function builders.breathe(fx)
	local shadow, stroke = halo(fx, 20), outline(fx, 0, 1.2, "accent2")
	return function(t)
		local v = 0.5 - 0.5 * math.cos(t * 1.9)
		shadow.Transparency, stroke.Transparency = 0.85 - 0.5 * v, 0.75 - 0.5 * v
	end
end
function builders.neon(fx)
	local shadow, stroke, inside = halo(fx, 20), outline(fx, 0, 2.2, "accent2"), outline(fx, -4, 1, "accent2")
	return function(t)
		-- a tube that is not quite well
		local off = if t * 0.19 % 1 < 0.3 and math.noise(math.floor(t * 14) * 0.37, 5.5) > 0.3 then 0.6 else 0
		shadow.Transparency, stroke.Transparency, inside.Transparency = 0.4 + off * 0.6, 0.05 + off, 0.6 + off * 0.5
	end
end
local function waves(fx, count, reach, speed)
	local list = {}
	for i = 1, count do
		local stroke, frame = outline(fx, 0, 1.4, if i % 2 == 0 then "accent" else "accent2")
		list[i] = { stroke = stroke, frame = frame }
	end
	return function(t)
		for i, wave in list do
			local p = (t * speed + i / count) % 1
			wave.frame.Size = UDim2.new(1, p * reach * 2, 1, p * reach * 2)
			wave.stroke.Transparency = 1 - (1 - p) ^ 2 * 0.8
		end
	end
end
function builders.pulse(fx)
	return waves(fx, 1, 12, 0.7)
end
function builders.rings(fx)
	return waves(fx, 3, 16, 0.45)
end
function builders.corners(fx)
	local list = {}
	for i = 0, 3 do
		local x, y = i % 2, i // 2
		for _, flat in { true, false } do
			local bar = piece(fx, "accent2")
			bar.AnchorPoint, bar.Size = Vector2.new(x, y), if flat then UDim2.fromOffset(12, 2) else UDim2.fromOffset(2, 12)
			table.insert(list, { bar, x, y })
		end
	end
	return function(t)
		local out = 4 + 2 * math.sin(t * 3)
		for _, bar in list do
			bar[1].Position = UDim2.new(bar[2], (bar[2] * 2 - 1) * out, bar[3], (bar[3] * 2 - 1) * out)
		end
	end
end
function builders.dash(fx)
	local list = {}
	for i = 1, 32 do
		list[i] = piece(fx, "accent2")
	end
	return function(t, w, h)
		local length = (w + h) / 32
		for i, dash in list do
			local x, y = along((i + t * 1.4 % 1) / 32, w, h)
			local flat = y == 0 or y == h
			dash.Size = if flat then UDim2.fromOffset(length, 1.6) else UDim2.fromOffset(1.6, length)
			put(dash, x, y, w, h)
		end
	end
end
function builders.orbit(fx)
	local list = {}
	for i = 0, 14 do
		local tail = i % 5
		list[i + 1] = piece(fx, if i < 5 then "accent" else "accent2", true)
		list[i + 1].Size, list[i + 1].BackgroundTransparency = UDim2.fromOffset(6 - tail, 6 - tail), tail / 5
	end
	return function(t, w, h)
		for i, dot in list do
			local x, y = along(t * 0.16 + (i - 1) // 5 / 3 - (i - 1) % 5 * 0.009, w, h)
			put(dot, x, y, w, h)
		end
	end
end
function builders.sparkle(fx)
	local list = {}
	for i = 1, 9 do
		list[i] = { piece(fx, light), piece(fx, light) }
	end
	return function(t, w, h)
		for i, star in list do
			local s = t * 0.7 + i * 0.37
			local random = Random.new(i * 1000 + math.floor(s))
			local x, y = along(random:NextNumber(), w, h)
			local v = math.sin(s % 1 * math.pi)
			local size = random:NextNumber(5, 13) * v
			x += random:NextNumber(-5, 5)
			y += random:NextNumber(-5, 5)
			for n, bar in star do
				bar.Size = if n == 1 then UDim2.fromOffset(size, 1.3) else UDim2.fromOffset(1.3, size)
				bar.BackgroundTransparency = 1 - v
				put(bar, x, y, w, h)
			end
		end
	end
end
function builders.electric(fx)
	local list, count = {}, 28
	for i = 1, count do
		list[i] = piece(fx, light)
	end
	return function(t, w, h)
		local random = Random.new(math.floor(t * 16))
		local points = {}
		for i = 1, count do
			local x, y = along((i - 1) / count, w, h)
			points[i] = { x + random:NextNumber(-3.5, 3.5), y + random:NextNumber(-3.5, 3.5) }
		end
		for i, line in list do
			local a, b = points[i], points[i % count + 1]
			local dx, dy = b[1] - a[1], b[2] - a[2]
			line.Size = UDim2.fromOffset(math.sqrt(dx * dx + dy * dy) + 1, 1.4)
			line.Rotation = math.deg(math.atan2(dy, dx))
			line.BackgroundTransparency = random:NextNumber(0, 0.5)
			put(line, (a[1] + b[1]) / 2, (a[2] + b[2]) / 2, w, h)
		end
	end
end
function builders.scan(fx)
	fx.layer.ClipsDescendants = true
	local list = {}
	for i = 1, 4 do
		list[i] = piece(fx, "accent2")
		list[i].Size, list[i].BackgroundTransparency = UDim2.new(1, 0, 0, i * 6 - 4), if i == 1 then 0.2 else 0.92
	end
	return function(t)
		for _, line in list do
			line.Position = UDim2.fromScale(0.5, 0.5 - 0.5 * math.cos(t * 1.7))
		end
	end
end
local function rising(fx, hot)
	fx.layer.ClipsDescendants = true
	local random, list = Random.new(3), {}
	for i = 1, 16 do
		local size = if hot then random:NextNumber(2, 4) else random:NextNumber(4, 10)
		local dot = piece(fx, if hot then (if i % 2 == 0 then "warning" else "danger") else "accent2", true)
		local stroke = nil
		if not hot then
			stroke = fx.painter:bind(new("UIStroke", { Thickness = 1, Parent = dot }), { Color = "accent2" })
			dot.BackgroundTransparency = 1
		end
		dot.Size = UDim2.fromOffset(size, size)
		list[i] = { dot = dot, stroke = stroke, x = random:NextNumber(), at = random:NextNumber(), speed = random:NextNumber(0.25, 0.65) }
	end
	return function(t)
		for i, one in list do
			local p = (one.at + t * one.speed) % 1
			one.dot.Position = UDim2.new(one.x, math.sin(t * 2 + i) * 4, 1 - p, 4 - p * 8)
			if one.stroke then
				one.stroke.Transparency = 0.3 + 0.7 * p * p
			else
				one.dot.BackgroundTransparency = p
			end
		end
	end
end
function builders.embers(fx)
	return rising(fx, true)
end
function builders.bubbles(fx)
	return rising(fx, false)
end
function builders.spotlight(fx)
	fx.layer.ClipsDescendants = true
	local stroke, discs, seen, goal = outline(fx, 0, 1.2, "accent2"), {}, 0, 0
	for i = 1, 5 do
		discs[i] = piece(fx, "accent2", true)
		discs[i].Size = UDim2.fromOffset(i * 26, i * 26)
	end
	onPointer(fx, "InputChanged", MOVE, function(x, y, inside)
		goal = if inside then 1 else 0
		if inside then
			for _, disc in discs do
				disc.Position = UDim2.fromOffset(x, y)
			end
		end
	end)
	return function(_, _, _, dt)
		seen += (goal - seen) * math.min(1, dt * 12)
		stroke.Transparency = 1 - 0.5 * seen
		for _, disc in discs do
			disc.BackgroundTransparency = 1 - 0.06 * seen
		end
	end
end
function builders.ripple(fx)
	fx.layer.ClipsDescendants = true
	local disc, at = piece(fx, "text", true), 1
	disc.BackgroundTransparency = 1
	onPointer(fx, "InputBegan", CLICK, function(x, y, inside)
		if inside then
			at, disc.Position = 0, UDim2.fromOffset(x, y)
		end
	end)
	return function(_, w, h, dt)
		at = math.min(1, at + dt * 1.8)
		local size = math.max(w, h) * 2 * (1 - (1 - at) ^ 2)
		disc.Size, disc.BackgroundTransparency = UDim2.fromOffset(size, size), 0.78 + 0.22 * at
	end
end
function builders.burst(fx)
	local random, list, at, x0, y0 = Random.new(), {}, 1, 0, 0
	for i = 1, 18 do
		list[i] = { dot = piece(fx, if i % 3 == 0 then "warning" elseif i % 2 == 0 then "accent" else light, true) }
		list[i].dot.BackgroundTransparency = 1
	end
	onPointer(fx, "InputBegan", CLICK, function(x, y, inside)
		if inside then
			at, x0, y0 = 0, x, y
			for _, spark in list do
				spark.angle, spark.speed = random:NextNumber(0, 6.28), random:NextNumber(30, 90)
			end
		end
	end)
	return function(_, _, _, dt)
		if at >= 1 then
			return
		end
		at = math.min(1, at + dt * 1.5)
		local far = 1 - (1 - at) ^ 3
		for _, spark in list do
			spark.dot.Position = UDim2.fromOffset(x0 + math.cos(spark.angle) * spark.speed * far, y0 + math.sin(spark.angle) * spark.speed * far + 50 * at * at)
			spark.dot.Size, spark.dot.BackgroundTransparency = UDim2.fromOffset(5 - 3 * at, 5 - 3 * at), at
		end
	end
end

-- "glow" has nothing to do here: it is part of the surface of a control, see Form.
function ItemEffects.start(name: string, holder: GuiObject, painter, radius: number)
	local build = builders[name]
	if not build then
		return
	end
	local fx = { painter = painter, radius = radius, connections = {}, layer = new("Frame", { Name = "ItemEffect", Size = UDim2.fromScale(1, 1), ZIndex = 1000, Parent = holder }) }
	local step, t = build(fx), math.random() * 10
	local function draw(dt)
		local size = fx.layer.AbsoluteSize
		if size.X > 0 and size.Y > 0 then
			step(t, size.X, size.Y, dt)
		end
	end
	draw(0)
	table.insert(fx.connections, RunService.RenderStepped:Connect(function(dt)
		if holder.Visible and not GuiService.ReducedMotionEnabled then
			t += dt
			draw(dt)
		end
	end))
	fx.layer.Destroying:Once(function()
		for _, connection in fx.connections do
			connection:Disconnect()
		end
	end)
end

return ItemEffects
