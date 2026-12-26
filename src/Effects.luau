--!nonstrict
-- Animated backgrounds. Each one is a few plain frames, moved once per frame while visible.
local GuiService = game:GetService("GuiService")
local RunService = game:GetService("RunService")
local Util = require(script.Parent.Util)
local new = Util.new

local Effects = {}

local function band(layer, painter, color, width, rotation, transparency)
	local gradient = new("UIGradient", {
		Rotation = rotation,
		Transparency = NumberSequence.new({
			NumberSequenceKeypoint.new(0, 1),
			NumberSequenceKeypoint.new(math.max(0.01, 0.5 - width), 1),
			NumberSequenceKeypoint.new(0.5, transparency or 0.7),
			NumberSequenceKeypoint.new(math.min(0.99, 0.5 + width), 1),
			NumberSequenceKeypoint.new(1, 1),
		}),
	})
	painter:bind(new("Frame", { Size = UDim2.fromScale(1, 1), BackgroundTransparency = 0, Parent = layer }, { gradient, Util.corner(painter.theme.radius) }), { BackgroundColor3 = color })
	return gradient
end

local function dots(layer, painter, count, color, size)
	local random = Random.new(7)
	local list = {}
	for i = 1, count do
		local s = size * random:NextNumber(0.5, 1.3)
		local dot = new("Frame", {
			AnchorPoint = Vector2.new(0.5, 0.5),
			Size = UDim2.fromOffset(s, s),
			BackgroundTransparency = 0.5,
			Parent = layer,
		}, { Util.corner(-1) })
		painter:bind(dot, { BackgroundColor3 = color })
		list[i] = { frame = dot, x = random:NextNumber(), y = random:NextNumber(), speed = random:NextNumber(0.4, 1), phase = random:NextNumber(0, 6.28) }
	end
	return list
end

local builders = {}

function builders.aurora(layer, painter)
	local a = band(layer, painter, "glow", 0.42, 35, 0.5)
	local b = band(layer, painter, "accent", 0.3, -28, 0.86)
	return function(t)
		a.Offset = Vector2.new(math.sin(t * 0.11) * 0.35, math.cos(t * 0.09) * 0.25)
		b.Offset = Vector2.new(math.cos(t * 0.13) * 0.45, math.sin(t * 0.1) * 0.3)
	end
end

function builders.silk(layer, painter)
	local bands = {}
	for i = 1, 4 do
		bands[i] = band(layer, painter, if i % 2 == 0 then "accent2" else "glow", 0.1 + i * 0.03, 40 + i * 9)
	end
	return function(t)
		for i, gradient in bands do
			gradient.Offset = Vector2.new(math.sin(t * 0.08 + i * 1.7) * 0.6, math.cos(t * 0.06 + i) * 0.2)
			gradient.Rotation = 40 + i * 9 + math.sin(t * 0.05 + i) * 12
		end
	end
end

function builders.eclipse(layer, painter)
	local shadow = new("UIShadow", { BlurRadius = UDim.new(0, 60), Spread = UDim2.fromOffset(14, 14) })
	painter:bind(shadow, { Color = "accent2" })
	local rim = new("UIStroke", { Thickness = 1.5, Transparency = 0.25 })
	painter:bind(rim, { Color = "accent2" })
	new("Frame", {
		AnchorPoint = Vector2.new(0.5, 0.5),
		Position = UDim2.fromScale(0.5, 0.58),
		Size = UDim2.fromScale(0.42, 0.42),
		SizeConstraint = Enum.SizeConstraint.RelativeYY,
		BackgroundTransparency = 0,
		BackgroundColor3 = Color3.new(),
		Parent = layer,
	}, { Util.corner(-1), shadow, rim })
	return function(t)
		shadow.Transparency = 0.45 + math.sin(t * 0.7) * 0.08
	end
end

function builders.stars(layer, painter)
	local list = dots(layer, painter, 60, "text", 2.4)
	for _, dot in list do
		dot.frame.Position = UDim2.fromScale(dot.x, dot.y)
	end
	return function(t)
		for _, dot in list do
			dot.frame.BackgroundTransparency = 0.6 + 0.35 * math.sin(t * dot.speed * 1.6 + dot.phase)
		end
	end
end

function builders.particles(layer, painter)
	local list = dots(layer, painter, 36, "accent2", 3.4)
	return function(t)
		for _, dot in list do
			dot.frame.Position = UDim2.fromScale((dot.x + math.sin(t * 0.12 * dot.speed + dot.phase) * 0.06) % 1, (dot.y - t * 0.018 * dot.speed) % 1.04 - 0.02)
		end
	end
end

function builders.snow(layer, painter)
	local list = dots(layer, painter, 48, "text", 3.6)
	return function(t)
		for _, dot in list do
			dot.frame.Position = UDim2.fromScale(dot.x + math.sin(t * 0.5 * dot.speed + dot.phase) * 0.02, (dot.y + t * 0.05 * dot.speed) % 1.06 - 0.03)
		end
	end
end

local BULBS = { Color3.fromRGB(255, 92, 92), Color3.fromRGB(255, 200, 87), Color3.fromRGB(94, 226, 148), Color3.fromRGB(94, 166, 255), Color3.fromRGB(208, 126, 255) }
function builders.lights(layer)
	local list = {}
	for i = 1, 18 do
		local x = (i - 0.5) / 18
		local color = BULBS[(i - 1) % #BULBS + 1]
		local glow = new("UIShadow", { Color = color, BlurRadius = UDim.new(0, 14), Spread = UDim2.fromOffset(4, 4) })
		local bulb = new("Frame", {
			AnchorPoint = Vector2.new(0.5, 0),
			Position = UDim2.new(x, 0, 0, 10 + math.abs(math.sin(x * math.pi * 4)) * 14),
			Size = UDim2.fromOffset(7, 10),
			BackgroundTransparency = 0,
			BackgroundColor3 = color,
			Parent = layer,
		}, { Util.corner(-1), glow })
		list[i] = { bulb = bulb, glow = glow }
	end
	return function(t)
		for i, light in list do
			local on = 0.5 + 0.5 * math.sin(t * 2.4 + i * 1.9)
			light.bulb.BackgroundTransparency = 0.55 - on * 0.55
			light.glow.Transparency = 1 - on * 0.7
		end
	end
end

Effects.names = { "none", "aurora", "silk", "eclipse", "stars", "particles", "snow", "lights" }

-- Fills the layer and returns a function that removes the effect.
function Effects.start(name: string, layer: GuiObject, painter): () -> ()
	if name == "none" then
		return function() end
	end
	local build = builders[name]
	if not build then
		error(`MeGUI: there is no effect named "{name}". Use one of: {table.concat(Effects.names, ", ")}`, 3)
	end
	local holder = new("Frame", { Name = name, Size = UDim2.fromScale(1, 1), Parent = layer })
	local step = build(holder, painter)
	local t = 10
	step(t)
	local connection = RunService.RenderStepped:Connect(function(dt)
		if layer.Visible and not GuiService.ReducedMotionEnabled then
			t += dt
			step(t)
		end
	end)
	return function()
		connection:Disconnect()
		holder:Destroy()
	end
end

return Effects
