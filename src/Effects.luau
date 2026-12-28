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
	painter:bind(new("Frame", { Size = UDim2.fromScale(1, 1), BackgroundTransparency = 0, Parent = layer }, { gradient, Util.corner(if layer.Parent.Name == "Effect" then painter.theme.radius else 0) }), { BackgroundColor3 = color })
	return gradient
end

local function dots(layer, painter, count, color, size, seed)
	local random = Random.new(seed or 7)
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

-- The other backgrounds are recipes: a few layers of the parts below. The desktop versions of MeGUI draw them
-- with shaders. Roblox has none for a GUI, so these are simpler pictures with the same name and mood.
local parts = {}

-- Bands of soft light: color, width, rotation, transparency, speed.
function parts.band(layer, painter, color, width, rotation, transparency, speed)
	local gradient = band(layer, painter, color, width, rotation, transparency)
	speed = speed or 0.1
	return function(t)
		gradient.Offset = Vector2.new(math.sin(t * speed + rotation) * 0.4, math.cos(t * speed * 0.8 + rotation) * 0.25)
	end
end

local MOVES = {
	still = function(dot)
		return dot.x, dot.y
	end,
	fall = function(dot, t)
		return dot.x + math.sin(t * 0.6 + dot.phase) * 0.02, (dot.y + t * 0.07 * dot.speed) % 1.06 - 0.03
	end,
	rise = function(dot, t)
		return dot.x + math.sin(t * 0.8 + dot.phase) * 0.02, 1.03 - (dot.y + t * 0.06 * dot.speed) % 1.06
	end,
	rain = function(dot, t)
		return dot.x, (dot.y + t * 0.9 * (0.6 + dot.speed)) % 1.2 - 0.1
	end,
	drift = function(dot, t)
		return dot.x + math.sin(t * 0.21 * dot.speed + dot.phase) * 0.07, dot.y + math.cos(t * 0.17 * dot.speed + dot.phase * 2) * 0.07
	end,
	fly = function(dot, t)
		return (dot.x + t * 0.12 * dot.speed) % 1.2 - 0.1, dot.y
	end,
	meteor = function(dot, t)
		local at = (dot.x + t * 0.16 * dot.speed) % 1.4 - 0.2
		return at, (dot.y - 0.5) + at * 0.6
	end,
	orbit = function(dot, t)
		local r, a = 0.06 + dot.x * 0.5, dot.phase + t * 0.12 / (0.3 + dot.x)
		return 0.5 + math.cos(a) * r, 0.5 + math.sin(a) * r * 0.7
	end,
	zoom = function(dot, t)
		local r = ((dot.x + t * 0.14 * dot.speed) % 1) ^ 2 * 0.8
		return 0.5 + math.cos(dot.phase) * r, 0.5 + math.sin(dot.phase) * r
	end,
	sink = function(dot, t)
		local k = 1 - (dot.x + t * 0.08 * dot.speed) % 1
		local a = dot.phase + 5 / (0.3 + k)
		return 0.5 + math.cos(a) * k * 0.6, 0.5 + math.sin(a) * k * 0.45
	end,
}
-- Small dots: count, color, size, how they move, height in relation to the width.
function parts.dots(layer, painter, count, color, size, move, tall)
	local list = dots(layer, painter, count, color, size, #layer:GetChildren() + 7)
	local at = MOVES[move]
	for _, dot in list do
		dot.frame.Size = UDim2.new(0, dot.frame.Size.X.Offset, 0, dot.frame.Size.X.Offset * (tall or 1))
		if move == "meteor" then
			dot.frame.Rotation = -55
		end
	end
	return function(t)
		for _, dot in list do
			dot.frame.Position = UDim2.fromScale(at(dot, t))
			dot.frame.BackgroundTransparency = 0.55 + 0.3 * math.sin(t * dot.speed * 1.3 + dot.phase)
		end
	end
end

-- Circles: count, color, speed (above 0 they grow, below 0 they shrink, 0 they stay), center.
function parts.rings(layer, painter, count, color, speed, x, y)
	local list = {}
	for i = 1, count do
		local line = new("UIStroke", { Thickness = 1.5 })
		painter:bind(line, { Color = color })
		list[i] = { line = line, frame = new("Frame", { AnchorPoint = Vector2.new(0.5, 0.5), Position = UDim2.fromScale(x or 0.5, y or 0.5), SizeConstraint = Enum.SizeConstraint.RelativeYY, Parent = layer }, { Util.corner(-1), line }) }
	end
	return function(t)
		for i, ring in list do
			local at = (i / count + t * speed) % 1
			ring.frame.Size = UDim2.fromScale(at * 1.6, at * 1.6)
			ring.line.Transparency = 0.45 + (if speed == 0 then 0.1 * math.sin(t + i) else at * 0.55)
		end
	end
end

-- Lines through one point: count, color, turns, center.
function parts.rays(layer, painter, count, color, speed, x, y, thickness)
	local list = {}
	for i = 1, count do
		list[i] = new("Frame", { AnchorPoint = Vector2.new(0.5, 0.5), Position = UDim2.fromScale(x or 0.5, y or 0.5), Size = UDim2.new(0, thickness or 2, 3, 0), BackgroundTransparency = 0.8, Parent = layer })
		painter:bind(list[i], { BackgroundColor3 = color })
	end
	return function(t)
		for i, ray in list do
			ray.Rotation = i * 180 / count + t * speed
			ray.BackgroundTransparency = 0.82 + 0.1 * math.sin(t * 0.9 + i * 2.1)
		end
	end
end

-- Straight lines that move: count, color, upright, speed, thickness.
function parts.lines(layer, painter, count, color, upright, speed, thickness)
	local list = {}
	for i = 1, count do
		list[i] = new("Frame", { Size = if upright then UDim2.new(0, thickness or 1, 1, 0) else UDim2.new(1, 0, 0, thickness or 1), BackgroundTransparency = 0.86, Parent = layer })
		painter:bind(list[i], { BackgroundColor3 = color })
	end
	return function(t)
		for i, line in list do
			local at = ((i - 1) / count + t * speed) % 1
			line.Position = if upright then UDim2.fromScale(at, 0) else UDim2.fromScale(0, at)
		end
	end
end

local PATTERNS = {
	wave = function(x, y, t)
		return 0.5 + 0.5 * math.sin(x * 0.7 + y * 0.9 - t * 1.1)
	end,
	blink = function(x, y, t)
		return (0.5 + 0.5 * math.sin(x * 12.9 + y * 78.2 + t * (0.5 + (x * 7 + y * 3) % 5 * 0.2))) ^ 3
	end,
	ring = function(x, y, t)
		return 0.5 + 0.5 * math.sin(math.sqrt((x - 6.5) ^ 2 + ((y - 4) * 1.4) ^ 2) * 1.3 - t * 1.4)
	end,
	check = function(x, y, t)
		return if (x + y) % 2 == 0 then 0.55 + 0.2 * math.sin(t * 0.6 + x * 0.4) else 0
	end,
	drop = function(x, y, t)
		return math.max(0, 1 - ((t * (2 + x * 3 % 4) + x * 5.3 - y) % 14) / 6)
	end,
}
-- A net of tiles: columns, rows, color, pattern, roundness from 0 to 1, rotation, part of the cell.
function parts.tiles(layer, painter, columns, rows, color, pattern, round, rotation, fill)
	local light, list = PATTERNS[pattern], {}
	fill = fill or 0.9
	for y = 1, rows do
		for x = 1, columns do
			local shift = if rotation and y % 2 == 0 then 0.5 else 0
			local tile = new("Frame", { AnchorPoint = Vector2.new(0.5, 0.5), Position = UDim2.fromScale((x - 0.5 + shift) / columns, (y - 0.5) / rows), Size = UDim2.fromScale(fill / columns, fill / rows), Rotation = rotation or 0, Parent = layer }, { new("UICorner", { CornerRadius = UDim.new((round or 0) / 2, 0) }) })
			painter:bind(tile, { BackgroundColor3 = color })
			table.insert(list, { tile, x, y })
		end
	end
	return function(t)
		for _, tile in list do
			tile[1].BackgroundTransparency = 1 - light(tile[2], tile[3], t) * 0.28
		end
	end
end

-- Columns that stand on the lower edge: count, color, height, how fast they change, transparency.
function parts.bars(layer, painter, count, color, height, speed, transparency)
	local list = {}
	for i = 1, count do
		list[i] = new("Frame", { AnchorPoint = Vector2.new(0, 1), Position = UDim2.fromScale((i - 1) / count, 1), BackgroundTransparency = transparency or 0.75, Parent = layer })
		painter:bind(list[i], { BackgroundColor3 = color })
	end
	return function(t)
		for i, bar in list do
			-- few columns jump on their own, many make one soft line
			local a, b = if count < 30 then 0.55 else 0.2, if count < 30 then 1.7 else 0.43
			local wave = 0.6 + 0.25 * math.sin(i * a + t * speed + count) + 0.12 * math.sin(i * b - t * speed * 1.6)
			bar.Size = UDim2.new(1 / count, if count < 30 then -3 else 0, height * wave, 0)
		end
	end
end

-- A disc with light around it: x, y, size, color, transparency, how far it moves.
function parts.disc(layer, painter, x, y, size, color, transparency, move)
	local shadow = new("UIShadow", { BlurRadius = UDim.new(0, 50), Spread = UDim2.fromOffset(8, 8) })
	painter:bind(shadow, { Color = color })
	local disc = new("Frame", { AnchorPoint = Vector2.new(0.5, 0.5), Size = UDim2.fromScale(size, size), SizeConstraint = Enum.SizeConstraint.RelativeYY, BackgroundTransparency = transparency, Parent = layer }, { Util.corner(-1), shadow })
	painter:bind(disc, { BackgroundColor3 = color })
	move = move or 0
	return function(t)
		disc.Position = UDim2.fromScale(x + math.sin(t * 0.3 + x * 9) * move, y + math.cos(t * 0.23 + y * 9) * move)
		shadow.Transparency = 0.6 + 0.12 * math.sin(t * 0.8 + x * 5)
	end
end

-- One circle that turns: x, y, size, thickness, color, transparency, turns, how much of it is missing.
function parts.hoop(layer, painter, x, y, size, thickness, color, transparency, turns)
	local line = new("UIStroke", { Thickness = thickness, Transparency = transparency })
	painter:bind(line, { Color = color })
	new("Frame", { AnchorPoint = Vector2.new(0.5, 0.5), Position = UDim2.fromScale(x, y), Size = UDim2.fromScale(size, size), SizeConstraint = Enum.SizeConstraint.RelativeYY, Parent = layer }, { Util.corner(-1), line })
	if not turns then
		return function() end
	end
	local gradient = new("UIGradient", { Transparency = NumberSequence.new({ NumberSequenceKeypoint.new(0, 0), NumberSequenceKeypoint.new(0.6, 0.6), NumberSequenceKeypoint.new(1, 1) }), Parent = line })
	return function(t)
		gradient.Rotation = t * turns % 360
	end
end

-- Dots on a wave: count, color, size, height, how many waves, speed, where it starts, height of its middle.
function parts.strand(layer, painter, count, color, size, height, turns, speed, start, middle)
	local list = {}
	for i = 1, count do
		list[i] = painter:bind(new("Frame", { AnchorPoint = Vector2.new(0.5, 0.5), Size = UDim2.fromOffset(size, size), Parent = layer }, { Util.corner(-1) }), { BackgroundColor3 = color })
	end
	return function(t)
		for i, dot in list do
			local at = (i - 0.5) / count
			local a = at * turns * 6.28 + t * speed + (start or 0)
			dot.Position = UDim2.fromScale(at, (middle or 0.5) + math.sin(a) * height)
			dot.BackgroundTransparency = 0.4 + 0.3 * math.cos(a)
		end
	end
end

-- Sparks that fly apart, again and again in other places: color, count, when, how high it goes.
function parts.firework(layer, painter, color, count, start, reach)
	local list = {}
	for i = 1, count do
		list[i] = painter:bind(new("Frame", { AnchorPoint = Vector2.new(0.5, 0.5), Size = UDim2.fromOffset(4, 4), Parent = layer }, { Util.corner(-1) }), { BackgroundColor3 = color })
	end
	return function(t)
		local s = t * 0.45 + start
		local random, p = Random.new(math.floor(s) * 7 + count), s % 1
		local x, y, far = random:NextNumber(0.15, 0.85), random:NextNumber(0.15, 0.5), (1 - (1 - p) ^ 3) * reach
		for i, dot in list do
			local a = i / count * 6.28
			dot.Position = UDim2.fromScale(x + math.cos(a) * far * 0.6, y + math.sin(a) * far + p * p * 0.08)
			dot.BackgroundTransparency = 0.15 + 0.85 * p
		end
	end
end

-- Flat rings over each other, wide at the top: count, color.
function parts.funnel(layer, painter, count, color)
	local list = {}
	for i = 1, count do
		local line = new("UIStroke", { Thickness = 2, Transparency = 0.5 })
		painter:bind(line, { Color = color })
		list[i] = new("Frame", { AnchorPoint = Vector2.new(0.5, 0.5), Parent = layer }, { Util.corner(-1), line })
	end
	return function(t)
		for i, ring in list do
			local at = i / count
			ring.Position = UDim2.fromScale(0.5 + math.sin(t * 1.6 + at * 4) * 0.05 * (1.2 - at), 1 - at * 0.95)
			ring.Size = UDim2.fromScale(0.03 + at * at * 0.5 + 0.01 * math.sin(t * 5 + i), 0.05)
		end
	end
end

-- Boxes that go to and fro: x, y, width, height, color, transparency, how far across and down, speed, roundness.
function parts.box(layer, painter, x, y, w, h, color, transparency, dx, dy, speed, round)
	local box = new("Frame", { AnchorPoint = Vector2.new(0.5, 0.5), Position = UDim2.fromScale(x, y), Size = UDim2.fromScale(w, h), BackgroundTransparency = transparency, Parent = layer }, { new("UICorner", { CornerRadius = UDim.new((round or 0) / 2, 0) }) })
	painter:bind(box, { BackgroundColor3 = color })
	local function sway(at)
		return math.abs(at % 2 - 1) * 2 - 1
	end
	return function(t)
		if speed then
			box.Position = UDim2.fromScale(x + sway(t * speed) * dx, y + sway(t * speed * 1.37 + 0.3) * dy)
		end
	end
end

-- Signs such as hearts: count, the signs, color, size, how they move.
function parts.signs(layer, painter, count, signs, color, size, move)
	local list = dots(layer, painter, count, color, size, 11)
	local at, all = MOVES[move], {}
	for _, code in utf8.codes(signs) do
		table.insert(all, utf8.char(code))
	end
	for i, dot in list do
		dot.frame:Destroy()
		dot.text = painter:bind(new("TextLabel", { AnchorPoint = Vector2.new(0.5, 0.5), Size = UDim2.fromOffset(size * 2, size * 2), Text = all[(i - 1) % #all + 1], TextSize = size * (0.6 + 0.7 * dot.speed), FontFace = Font.fromEnum(Enum.Font.BuilderSansBold), Parent = layer }), { TextColor3 = color })
	end
	return function(t)
		for _, dot in list do
			dot.text.Position = UDim2.fromScale(at(dot, t))
			dot.text.Rotation = math.sin(t * dot.speed + dot.phase) * 24
			dot.text.TextTransparency = 0.45 + 0.25 * math.sin(t * dot.speed + dot.phase)
		end
	end
end

-- Things that fall and turn over: count, width, height, color, roundness, what is written on them.
function parts.flips(layer, painter, count, w, h, color, round, signs, move)
	local list = dots(layer, painter, count, color, w, 5)
	local at = MOVES[move or "fall"]
	for i, dot in list do
		dot.frame.UICorner.CornerRadius = UDim.new(round / 2, 0)
		dot.frame.Rotation = math.deg(dot.phase)
		dot.frame.BackgroundTransparency = 0.35
		if signs then
			local sign = string.split(signs, " ")
			sign = sign[(i - 1) % #sign + 1]
			painter:bind(new("TextLabel", { Size = UDim2.fromScale(1, 1), Text = sign, TextSize = math.floor(w * 0.6), FontFace = Font.fromEnum(Enum.Font.BuilderSansBold), Parent = dot.frame }), { TextColor3 = "base" })
		end
	end
	return function(t)
		for _, dot in list do
			dot.frame.Position = UDim2.fromScale(at(dot, t))
			dot.frame.Size = UDim2.fromOffset(w * math.max(0.12, math.abs(math.cos(t * dot.speed * 1.4 + dot.phase))), h)
			dot.frame.Rotation = math.deg(dot.phase) + t * 14 * dot.speed
		end
	end
end

-- Pictures of small squares: rows of them that march to and fro. Every line is a row, # is a square.
local ALIEN = { "..#.....#..", "...#...#...", "..#######..", ".##.###.##.", "###########", "#.#######.#", "#.#.....#.#", "...##.##..." }
function parts.army(layer, painter, columns, rows, color)
	local army = new("Frame", { Size = UDim2.fromScale(0.7, 0.5), Parent = layer })
	for y = 1, rows do
		for x = 1, columns do
			local one = new("Frame", { Position = UDim2.fromScale((x - 0.85) / columns, (y - 0.85) / rows), Size = UDim2.fromScale(0.6 / columns, 0.6 / rows), Parent = army })
			for line, text in ALIEN do
				local from = 1
				while true do
					local a, b = string.find(text, "#+", from)
					if not a then
						break
					end
					painter:bind(new("Frame", { Position = UDim2.fromScale((a - 1) / 11, (line - 1) / 8), Size = UDim2.new((b - a + 1) / 11, 0, 1 / 8, 1), BackgroundTransparency = 0.6, Parent = one }), { BackgroundColor3 = color })
					from = b + 1
				end
			end
		end
	end
	return function(t)
		local step = math.floor(t * 1.6)
		army.Position = UDim2.fromScale(0.03 + math.abs(step % 20 - 10) * 0.024, 0.08 + step // 10 % 4 * 0.05)
	end
end

-- Pieces of four squares that fall step by step.
local PIECES = { { 0, 0, 1, 0, 2, 0, 3, 0 }, { 0, 0, 1, 0, 0, 1, 1, 1 }, { 0, 0, 1, 0, 2, 0, 1, 1 }, { 0, 0, 0, 1, 1, 1, 2, 1 }, { 1, 0, 2, 0, 0, 1, 1, 1 } }
function parts.pieces(layer, painter, count, columns)
	local list, random = {}, Random.new(3)
	local tokens = { "accent", "accent2", "warning", "success", "danger" }
	for i = 1, count do
		local frame = new("Frame", { Size = UDim2.fromScale(1 / columns, 1.6 / columns), Parent = layer })
		local piece = PIECES[(i - 1) % #PIECES + 1]
		for k = 1, 7, 2 do
			painter:bind(new("Frame", { Position = UDim2.fromScale(piece[k], piece[k + 1]), Size = UDim2.new(1, -2, 1, -2), BackgroundTransparency = 0.55, Parent = frame }, { Util.corner(3) }), { BackgroundColor3 = tokens[(i - 1) % #tokens + 1] })
		end
		list[i] = { frame, math.floor(random:NextNumber(0, columns - 3)), random:NextNumber(0, 24), random:NextNumber(1.2, 3) }
	end
	return function(t)
		for _, piece in list do
			local rows = columns / 1.6
			piece[1].Position = UDim2.fromScale(piece[2] / columns, (math.floor(piece[3] + t * piece[4]) % (rows + 4) - 3) / rows)
		end
	end
end

local function hue(h)
	return function()
		return Color3.fromHSV(h, 0.7, 0.95)
	end
end

local R = {
	flow = { { "band", "accent", 0.3, 20, 0.7, 0.16 }, { "band", "glow", 0.2, 65, 0.6, 0.12 }, { "band", "accent2", 0.12, -35, 0.8, 0.2 } },
	waves = { { "bars", 48, "accent", 0.45, 0.8, 0.85 }, { "bars", 40, "accent2", 0.3, 1.1, 0.85 } },
	grid = { { "lines", 14, "accent2", true, 0.01 }, { "lines", 9, "accent2", false, 0.02 }, { "band", "glow", 0.4, 90, 0.7 } },
	nebula = { { "disc", 0.3, 0.4, 0.5, "glow", 0.8, 0.05 }, { "disc", 0.7, 0.6, 0.4, "accent", 0.88, 0.05 }, { "dots", 40, "text", 2, "still" } },
	fireflies = { { "dots", 26, "warning", 5, "drift" } },
	rain = { { "dots", 50, "accent2", 1.6, "rain", 14 } },
	confetti = { { "dots", 18, "accent", 6, "fall", 1.6 }, { "dots", 18, "warning", 6, "fall", 0.7 }, { "dots", 18, "success", 6, "fall", 1.2 } },
	-- space
	galaxy = { { "band", "glow", 0.35, 25, 0.6 }, { "dots", 56, "text", 2.6, "orbit" }, { "disc", 0.5, 0.5, 0.06, "accent2", 0.2 } },
	blackhole = { { "dots", 50, "accent2", 2.6, "sink" }, { "rings", 3, "accent2", 0, 0.5, 0.5 }, { "disc", 0.5, 0.5, 0.2, "accent", 0.2 } },
	warp = { { "dots", 60, "text", 3, "zoom" } },
	meteors = { { "dots", 30, "text", 2, "still" }, { "dots", 9, "accent2", 2.4, "meteor", 26 } },
	comet = { { "dots", 40, "text", 2, "still" }, { "dots", 1, "accent2", 7, "meteor", 22 } },
	planet = { { "dots", 40, "text", 2, "still" }, { "disc", 0.7, 0.6, 0.42, "accent", 0.35 }, { "disc", 0.24, 0.26, 0.07, "accent2", 0.4, 0.02 } },
	constellation = { { "dots", 34, "text", 3, "drift" }, { "rays", 5, "accent2", 0.6, 0.4, 0.45, 1 } },
	supernova = { { "rings", 5, "accent2", 0.12 }, { "rays", 9, "accent", 2 }, { "disc", 0.5, 0.5, 0.1, "text", 0.3 } },
	wormhole = { { "rings", 9, "accent2", -0.08 }, { "dots", 30, "text", 2, "sink" } },
	moon = { { "dots", 40, "text", 2, "still" }, { "disc", 0.72, 0.3, 0.24, "text", 0.15 } },
	sunburst = { { "rays", 14, "warning", 3, 0.5, 1, 14 }, { "disc", 0.5, 1, 0.4, "warning", 0.4 } },
	orbits = { { "rings", 5, "edge", 0 }, { "dots", 12, "accent2", 7, "orbit" }, { "disc", 0.5, 0.5, 0.08, "accent", 0.2 } },
	stardust = { { "band", "glow", 0.18, 35, 0.6, 0.05 }, { "dots", 60, "accent2", 2.2, "fly" } },
	curtains = { { "band", "success", 0.2, 6, 0.75, 0.14 }, { "band", "accent2", 0.16, -8, 0.7, 0.19 }, { "band", "glow", 0.12, 12, 0.6, 0.23 } },
	-- nature
	ocean = { { "band", "glow", 0.4, 90, 0.6 }, { "bars", 52, "accent", 0.5, 0.7, 0.8 }, { "bars", 44, "accent2", 0.36, 1, 0.8 }, { "bars", 60, "accent", 0.22, 1.3, 0.75 } },
	clouds = { { "disc", 0.2, 0.3, 0.4, "text", 0.94, 0.06 }, { "disc", 0.45, 0.24, 0.5, "text", 0.94, 0.08 }, { "disc", 0.75, 0.35, 0.44, "text", 0.94, 0.06 }, { "disc", 0.9, 0.2, 0.3, "text", 0.94, 0.05 } },
	fog = { { "band", "text", 0.3, 80, 0.92, 0.1 }, { "band", "text", 0.25, 100, 0.92, 0.13 }, { "band", "glow", 0.4, 90, 0.75, 0.07 } },
	lightning = { { "dots", 44, "accent2", 1.4, "rain", 14 }, { "band", "text", 0.02, 78, 0.5, 1.7 } },
	fire = { { "bars", 40, "danger", 0.4, 3, 0.75 }, { "bars", 32, "warning", 0.25, 4, 0.7 }, { "dots", 24, "warning", 3.5, "rise" } },
	smoke = { { "disc", 0.4, 0.7, 0.4, "faint", 0.93, 0.08 }, { "disc", 0.55, 0.45, 0.5, "faint", 0.94, 0.1 }, { "disc", 0.5, 0.2, 0.6, "faint", 0.95, 0.1 } },
	bubbles = { { "band", "glow", 0.4, 90, 0.7 }, { "dots", 26, "accent2", 14, "rise" } },
	leaves = { { "dots", 14, "warning", 9, "fall", 0.6 }, { "dots", 14, "danger", 8, "fall", 0.6 }, { "dots", 10, "success", 8, "fall", 0.6 } },
	sunset = { { "band", "danger", 0.3, 90, 0.75, 0.03 }, { "disc", 0.5, 0.66, 0.34, "warning", 0.2 }, { "lines", 7, "base", false, 0.02, 4 } },
	mountains = { { "disc", 0.75, 0.25, 0.14, "text", 0.4 }, { "bars", 60, "accent", 0.6, 0.04, 0.8 }, { "bars", 60, "accent2", 0.4, 0.07, 0.8 } },
	dunes = { { "band", "warning", 0.3, 80, 0.85, 0.05 }, { "bars", 60, "warning", 0.4, 0.1, 0.85 }, { "bars", 60, "danger", 0.25, 0.16, 0.85 } },
	underwater = { { "rays", 7, "accent2", 0.5, 0.5, -0.4, 20 }, { "band", "glow", 0.4, 90, 0.6 }, { "dots", 22, "text", 5, "rise" } },
	ripples = { { "rings", 4, "accent2", 0.1, 0.3, 0.4 }, { "rings", 4, "accent", 0.08, 0.72, 0.64 } },
	petals = { { "dots", 34, "accent2", 8, "fall", 0.6 }, { "band", "glow", 0.4, 40, 0.7 } },
	-- patterns
	hexagons = { { "tiles", 12, 7, "accent2", "ring", 0.6, 30, 0.8 } },
	triangles = { { "tiles", 12, 7, "accent", "wave", 0, 45, 0.7 } },
	voronoi = { { "tiles", 9, 6, "accent2", "blink", 0.5, 18, 1.1 } },
	cubes = { { "tiles", 10, 6, "accent", "check", 0, 45, 0.75 }, { "tiles", 10, 6, "accent2", "wave", 0, 45, 0.4 } },
	circles = { { "tiles", 12, 7, "accent2", "wave", 1, nil, 0.8 } },
	stripes = { { "rays", 1, "accent", 0, 0.1, 0.5, 60 }, { "band", "accent2", 0.08, 45, 0.8, 0.2 }, { "band", "accent", 0.08, 45, 0.8, 0.27 }, { "band", "glow", 0.08, 45, 0.6, 0.35 } },
	checkers = { { "tiles", 12, 7, "accent", "check", 0, nil, 1 } },
	mosaic = { { "tiles", 13, 7, "accent2", "blink", 0.15 } },
	kaleidoscope = { { "rays", 12, "accent2", 6 }, { "rays", 8, "accent", -4 }, { "rings", 5, "accent2", 0.05 } },
	maze = { { "tiles", 13, 7, "accent2", "check", 0, nil, 0.55 }, { "lines", 13, "accent", true, 0 } },
	weave = { { "lines", 12, "accent", true, 0.01, 8 }, { "lines", 8, "accent2", false, 0.01, 8 } },
	halftone = { { "tiles", 13, 7, "accent2", "ring", 1, nil, 0.55 } },
	contours = { { "rings", 8, "accent2", 0.02, 0.35, 0.4 }, { "rings", 6, "accent", 0.02, 0.8, 0.8 } },
	spiral = { { "dots", 60, "accent2", 4, "sink" }, { "rays", 5, "accent", 14 } },
	-- technology
	matrix = { { "tiles", 13, 8, "success", "drop", 0.2, nil, 0.6 } },
	circuit = { { "lines", 9, "accent2", true, 0 }, { "lines", 6, "accent2", false, 0 }, { "dots", 18, "accent2", 5, "fly" } },
	scanlines = { { "lines", 40, "text", false, 0.01 }, { "lines", 1, "accent2", false, 0.12, 24 } },
	radar = { { "rings", 5, "success", 0 }, { "rays", 1, "success", 50, 0.5, 0.5, 3 }, { "dots", 8, "success", 6, "still" } },
	hologram = { { "lines", 26, "accent2", false, 0.02 }, { "band", "accent2", 0.2, 90, 0.8, 0.4 } },
	synthwave = { { "disc", 0.5, 0.45, 0.4, "danger", 0.35 }, { "lines", 9, "accent2", false, 0.04 }, { "rays", 14, "accent2", 0, 0.5, 0.5, 1 } },
	tunnel = { { "rings", 10, "accent2", 0.12 }, { "rays", 8, "accent", 3 } },
	glitch = { { "lines", 5, "danger", false, 0.31, 6 }, { "lines", 4, "accent2", false, -0.43, 9 }, { "lines", 30, "text", false, 0 } },
	heartbeat = { { "lines", 10, "edge", true, 0 }, { "bars", 60, "danger", 0.4, 2.4, 0.7 } },
	network = { { "rays", 6, "accent", 1, 0.3, 0.4, 1 }, { "rays", 6, "accent", -1, 0.7, 0.6, 1 }, { "dots", 30, "accent2", 5, "drift" } },
	streams = { { "dots", 44, "accent2", 2, "rain", 20 }, { "lines", 12, "accent", true, 0 } },
	blueprint = { { "lines", 24, "text", true, 0 }, { "lines", 14, "text", false, 0 }, { "rings", 3, "accent2", 0, 0.6, 0.5 } },
	equalizer = { { "bars", 26, "accent2", 0.6, 3.2, 0.6 } },
	lasers = { { "rays", 5, "danger", 9, 0, 1, 2 }, { "rays", 5, "accent2", -8, 1, 1, 2 } },
	-- soft
	plasma = { { "band", "accent", 0.4, 30, 0.5, 0.3 }, { "band", "accent2", 0.4, 120, 0.55, 0.24 }, { "band", "danger", 0.3, 75, 0.8, 0.36 } },
	lava = { { "disc", 0.3, 0.7, 0.3, "danger", 0.5, 0.12 }, { "disc", 0.6, 0.4, 0.24, "warning", 0.5, 0.15 }, { "disc", 0.75, 0.75, 0.34, "danger", 0.5, 0.1 } },
	mesh = { { "disc", 0.2, 0.2, 0.7, "accent", 0.85, 0.08 }, { "disc", 0.8, 0.3, 0.6, "accent2", 0.85, 0.08 }, { "disc", 0.5, 0.9, 0.7, "glow", 0.8, 0.08 } },
	chrome = { { "band", "text", 0.08, 50, 0.8, 0.2 }, { "band", "text", 0.05, 62, 0.85, 0.28 }, { "band", "faint", 0.3, 45, 0.7, 0.12 } },
	marble = { { "band", "text", 0.03, 35, 0.75, 0.05 }, { "band", "faint", 0.05, 52, 0.7, 0.06 }, { "band", "accent2", 0.02, 24, 0.7, 0.04 } },
	ink = { { "disc", 0.35, 0.45, 0.5, "accent", 0.75, 0.1 }, { "disc", 0.65, 0.55, 0.4, "glow", 0.7, 0.12 } },
	dusk = { { "band", "accent", 0.4, 90, 0.6, 0.05 }, { "band", "danger", 0.3, 95, 0.85, 0.06 }, { "dots", 20, "text", 1.8, "still" } },
	bokeh = { { "dots", 14, "accent2", 46, "drift" }, { "dots", 10, "warning", 30, "drift" } },
	spotlight = { { "rays", 2, "text", 0, 0.5, -0.2, 90 }, { "disc", 0.5, 0.9, 0.5, "text", 0.9, 0.04 } },
	prism = { { "band", "danger", 0.06, 50, 0.7, 0.1 }, { "band", "warning", 0.06, 54, 0.7, 0.11 }, { "band", "success", 0.06, 58, 0.7, 0.12 }, { "band", "accent2", 0.06, 62, 0.7, 0.13 } },
	ribbons = { { "band", "accent", 0.07, 30, 0.55, 0.3 }, { "band", "accent2", 0.07, 45, 0.55, 0.25 }, { "band", "glow", 0.09, 60, 0.4, 0.2 } },
	oil = { { "band", "success", 0.25, 20, 0.85, 0.12 }, { "band", "danger", 0.25, 80, 0.85, 0.15 }, { "band", "accent2", 0.25, 140, 0.8, 0.1 } },
	velvet = { { "bars", 24, "accent", 2, 0.15, 0.9 }, { "band", "glow", 0.4, 10, 0.6 } },
	neon = { { "tiles", 4, 3, "accent2", "blink", 0.4, nil, 0.8 }, { "rings", 3, "danger", 0 }, { "band", "glow", 0.3, 45, 0.7 } },
	-- the world
	skyline = { { "dots", 34, "text", 2, "still" }, { "bars", 17, "faint", 0.62, 0, 0.75 }, { "bars", 26, "field", 0.42, 0, 0.1 }, { "dots", 40, "warning", 3, "still" } },
	highway = { { "band", "danger", 0.12, 90, 0.75, 0.02 }, { "rays", 5, "text", 0, 0.5, 0, 2 }, { "dots", 24, "danger", 4, "zoom" }, { "dots", 24, "text", 4, "zoom" } },
	forest = { { "disc", 0.72, 0.24, 0.14, "text", 0.3 }, { "bars", 28, "success", 0.55, 0.03, 0.8 }, { "band", "text", 0.25, 90, 0.9, 0.08 }, { "bars", 22, "success", 0.36, 0.05, 0.7 } },
	volcano = { { "disc", 0.5, 1, 0.55, "danger", 0.5 }, { "bars", 60, "base", 0.3, 0.02, 0.3 }, { "dots", 30, "warning", 4, "rise" }, { "dots", 18, "danger", 5, "rise" } },
	waterfall = { { "band", "accent2", 0.25, 0, 0.6, 0.04 }, { "dots", 60, "text", 1.8, "rain", 22 }, { "disc", 0.5, 1.05, 0.5, "text", 0.85, 0.02 } },
	blizzard = { { "dots", 55, "text", 3, "fly" }, { "dots", 40, "text", 4, "fall" }, { "band", "text", 0.35, 70, 0.9, 0.3 } },
	fireworks = { { "dots", 28, "text", 1.8, "still" }, { "firework", "danger", 22, 0, 0.26 }, { "firework", "accent2", 26, 0.36, 0.3 }, { "firework", "warning", 20, 0.7, 0.22 } },
	lanterns = { { "dots", 30, "text", 1.8, "still" }, { "dots", 18, "warning", 13, "rise", 1.3 }, { "dots", 9, "danger", 9, "rise", 1.3 } },
	rainbow = { { "hoop", 0.5, 1, 1.5, 9, hue(0), 0.45 }, { "hoop", 0.5, 1, 1.44, 9, hue(0.09), 0.45 }, { "hoop", 0.5, 1, 1.38, 9, hue(0.16), 0.45 }, { "hoop", 0.5, 1, 1.32, 9, hue(0.36), 0.45 }, { "hoop", 0.5, 1, 1.26, 9, hue(0.6), 0.45 }, { "hoop", 0.5, 1, 1.2, 9, hue(0.76), 0.45 }, { "disc", 0.2, 0.3, 0.3, "text", 0.94, 0.05 } },
	island = { { "band", "warning", 0.3, 90, 0.75, 0.02 }, { "disc", 0.7, 0.42, 0.2, "warning", 0.1 }, { "disc", 0.3, 0.8, 0.4, "success", 0.35 }, { "bars", 60, "accent", 0.4, 0.8, 0.45 }, { "bars", 60, "accent2", 0.3, 1.1, 0.75 } },
	tornado = { { "band", "faint", 0.4, 90, 0.8, 0.06 }, { "funnel", 18, "accent2" }, { "dots", 24, "faint", 3, "fly" } },
	jellyfish = { { "band", "glow", 0.4, 90, 0.6 }, { "dots", 8, "accent2", 30, "rise", 0.7 }, { "dots", 6, "accent", 20, "rise", 0.7 }, { "dots", 20, "text", 2, "drift" } },
	-- energy
	portal = { { "disc", 0.5, 0.5, 0.42, "glow", 0.4 }, { "hoop", 0.5, 0.5, 0.66, 6, "accent2", 0.1, 120 }, { "hoop", 0.5, 0.5, 0.58, 3, "accent", 0.1, -170 }, { "dots", 44, "accent2", 3, "sink" } },
	shield = { { "tiles", 12, 7, "accent2", "ring", 0.6, 30, 0.85 }, { "hoop", 0.5, 0.5, 0.9, 3, "accent2", 0.3, 50 }, { "rings", 2, "accent", 0.1 } },
	crystals = { { "tiles", 7, 5, "accent2", "blink", 0, 45, 0.7 }, { "tiles", 7, 5, "accent", "wave", 0, 45, 0.4 }, { "dots", 20, "text", 3, "still" } },
	runes = { { "hoop", 0.5, 0.5, 0.9, 2, "accent2", 0.3, 24 }, { "hoop", 0.5, 0.5, 0.7, 2, "accent", 0.3, -34 }, { "rays", 6, "accent2", 5, 0.5, 0.5, 1 }, { "tiles", 9, 5, "accent2", "blink", 0.2, 45, 0.18 }, { "disc", 0.5, 0.5, 0.1, "accent2", 0.4 } },
	dna = { { "strand", 30, "accent2", 8, 0.26, 2, 1.1, 0 }, { "strand", 30, "accent", 8, 0.26, 2, 1.1, 3.14 }, { "lines", 30, "edge", true, 0 } },
	atom = { { "disc", 0.5, 0.5, 0.12, "accent2", 0.1, 0.004 }, { "rings", 4, "accent", 0 }, { "dots", 14, "accent2", 8, "orbit" } },
	reactor = { { "disc", 0.5, 0.5, 0.24, "accent2", 0.25 }, { "hoop", 0.5, 0.5, 0.5, 8, "accent", 0.2, 90 }, { "hoop", 0.5, 0.5, 0.72, 4, "accent2", 0.2, -60 }, { "rays", 6, "accent2", 12 }, { "rings", 3, "accent2", 0.2 } },
	pixels = { { "tiles", 16, 9, "accent2", "blink", 0, nil, 0.92 }, { "tiles", 8, 5, "accent", "blink", 0, nil, 0.45 } },
	vortex = { { "hoop", 0.5, 0.5, 1.1, 14, "accent", 0.6, 60 }, { "hoop", 0.5, 0.5, 0.8, 12, "accent2", 0.6, 90 }, { "hoop", 0.5, 0.5, 0.5, 10, "accent", 0.6, 140 }, { "dots", 56, "accent2", 3, "sink" } },
	sparks = { { "firework", "warning", 26, 0, 0.36 }, { "firework", "danger", 18, 0.5, 0.3 }, { "dots", 26, "warning", 2.4, "fall", 3 } },
	magma = { { "tiles", 9, 6, "danger", "blink", 0.5, 18, 1.1 }, { "disc", 0.3, 0.75, 0.4, "danger", 0.6, 0.08 }, { "disc", 0.72, 0.6, 0.3, "warning", 0.6, 0.1 }, { "dots", 16, "warning", 3, "rise" } },
	frost = { { "rays", 12, "accent2", 0, 0, 0, 1 }, { "rays", 12, "accent2", 0, 1, 1, 1 }, { "band", "text", 0.3, 45, 0.85, 0.05 }, { "dots", 44, "text", 2.6, "still" } },
	-- abstract
	caustics = { { "band", "accent2", 0.06, 20, 0.7, 0.3 }, { "band", "accent2", 0.05, 65, 0.7, 0.24 }, { "band", "text", 0.04, 110, 0.8, 0.28 }, { "band", "accent2", 0.06, 155, 0.7, 0.2 }, { "band", "glow", 0.4, 90, 0.6 } },
	liquid = { { "disc", 0.25, 0.35, 0.5, "accent", 0.65, 0.14 }, { "disc", 0.7, 0.6, 0.6, "accent2", 0.7, 0.12 }, { "band", "text", 0.03, 40, 0.75, 0.3 } },
	origami = { { "tiles", 9, 6, "accent", "wave", 0, 45, 0.98 }, { "tiles", 9, 6, "accent2", "check", 0, 45, 0.98 } },
	paper = { { "bars", 60, "faint", 1, 0.12, 0.8 }, { "bars", 60, "accent", 0.78, 0.16, 0.75 }, { "bars", 60, "accent2", 0.56, 0.2, 0.75 }, { "bars", 60, "accent", 0.34, 0.24, 0.65 } },
	moire = { { "rings", 14, "accent2", 0.01, 0.47, 0.5 }, { "rings", 14, "accent", 0.01, 0.53, 0.5 } },
	zebra = { { "band", "text", 0.05, 30, 0.6, 0.2 }, { "band", "text", 0.05, 38, 0.6, 0.27 }, { "band", "text", 0.05, 46, 0.6, 0.34 }, { "band", "text", 0.05, 54, 0.6, 0.41 }, { "band", "text", 0.05, 62, 0.6, 0.48 } },
	waveform = { { "strand", 56, "accent2", 4, 0.22, 1.5, 1.6, 0 }, { "strand", 56, "accent", 4, 0.16, 2, -1.2, 1 }, { "strand", 56, "text", 3, 0.1, 2.5, 2, 2 } },
	orbs = { { "disc", 0.18, 0.7, 0.24, "accent", 0.15, 0.04 }, { "disc", 0.36, 0.3, 0.32, "accent2", 0.15, 0.05 }, { "disc", 0.6, 0.62, 0.18, "danger", 0.2, 0.04 }, { "disc", 0.8, 0.36, 0.28, "accent", 0.15, 0.05 }, { "disc", 0.9, 0.8, 0.14, "accent2", 0.15, 0.03 } },
	beams = { { "band", "accent2", 0.05, 12, 0.6, 0.12 }, { "band", "accent", 0.08, 15, 0.65, 0.17 }, { "band", "accent2", 0.04, 18, 0.6, 0.23 }, { "band", "accent", 0.06, 21, 0.65, 0.29 } },
	scales = { { "tiles", 13, 9, "accent2", "wave", 1, 0, 1.25 }, { "tiles", 13, 9, "accent", "ring", 1, 0, 0.8 } },
	terrazzo = { { "dots", 30, "accent", 13, "still", 0.7 }, { "dots", 30, "danger", 9, "still", 1.3 }, { "dots", 34, "faint", 11, "still", 0.8 }, { "dots", 26, "accent2", 7, "still" } },
	satin = { { "band", "accent", 0.35, 35, 0.6, 0.1 }, { "band", "text", 0.1, 50, 0.85, 0.14 }, { "band", "accent2", 0.25, 65, 0.65, 0.12 } },
	-- places
	raindrops = { { "band", "glow", 0.4, 60, 0.65, 0.05 }, { "dots", 40, "text", 7, "still", 1.2 }, { "dots", 12, "accent2", 9, "fall", 1.6 } },
	candles = { { "box", 0.3, 0.88, 0.05, 0.3, "text", 0.6 }, { "box", 0.5, 0.82, 0.05, 0.42, "text", 0.55 }, { "box", 0.7, 0.9, 0.05, 0.26, "text", 0.6 }, { "disc", 0.3, 0.69, 0.045, "warning", 0.1, 0.004 }, { "disc", 0.5, 0.57, 0.05, "warning", 0.1, 0.004 }, { "disc", 0.7, 0.73, 0.045, "warning", 0.1, 0.004 }, { "disc", 0.5, 0.6, 0.7, "warning", 0.93, 0.01 } },
	sunrays = { { "rays", 9, "warning", 0.8, 0.05, -0.1, 34 }, { "disc", 0.05, 0, 0.3, "warning", 0.5 }, { "dots", 24, "text", 2.4, "drift" } },
	dandelion = { { "band", "glow", 0.4, 20, 0.7, 0.04 }, { "rays", 12, "text", 0, 0.16, 0.7, 1 }, { "disc", 0.16, 0.7, 0.07, "text", 0.4 }, { "dots", 32, "text", 4, "fly" } },
	meadow = { { "disc", 0.8, 0.2, 0.16, "warning", 0.3 }, { "bars", 60, "success", 0.42, 0.5, 0.75 }, { "bars", 90, "success", 0.28, 0.8, 0.65 }, { "dots", 16, "danger", 5, "drift" }, { "dots", 12, "warning", 5, "drift" } },
	pond = { { "band", "glow", 0.4, 90, 0.6 }, { "rings", 4, "accent2", 0.07, 0.36, 0.5 }, { "disc", 0.2, 0.7, 0.2, "success", 0.55, 0.008 }, { "disc", 0.74, 0.34, 0.26, "success", 0.55, 0.008 }, { "disc", 0.6, 0.8, 0.14, "success", 0.55, 0.01 }, { "signs", 5, "✿", "danger", 20, "still" } },
	moonlake = { { "dots", 34, "text", 1.8, "still" }, { "disc", 0.6, 0.24, 0.18, "text", 0.12 }, { "bars", 60, "base", 0.6, 0.02, 0.2 }, { "lines", 16, "text", false, 0.01, 2 }, { "band", "text", 0.05, 0, 0.8, 0.02 } },
	dawn = { { "band", "danger", 0.35, 90, 0.8, 0.02 }, { "band", "warning", 0.2, 90, 0.7, 0.03 }, { "disc", 0.5, 0.86, 0.3, "warning", 0.35 }, { "bars", 60, "base", 0.28, 0.02, 0.15 } },
	beach = { { "disc", 0.78, 0.2, 0.16, "warning", 0.15 }, { "bars", 60, "accent2", 0.6, 0.6, 0.75 }, { "bars", 60, "text", 0.34, 0.5, 0.75 }, { "bars", 60, "warning", 0.3, 0.5, 0.45 } },
	candyfloss = { { "disc", 0.2, 0.3, 0.6, hue(0.92), 0.8, 0.07 }, { "disc", 0.7, 0.3, 0.7, hue(0.55), 0.82, 0.07 }, { "disc", 0.45, 0.8, 0.8, hue(0.86), 0.8, 0.07 } },
	embers = { { "band", "danger", 0.3, 90, 0.75, 0.05 }, { "dots", 36, "warning", 3, "rise" }, { "dots", 24, "danger", 4, "rise" }, { "disc", 0.5, 1.1, 0.7, "danger", 0.7, 0.02 } },
	hills = { { "disc", 0.24, 0.24, 0.14, "warning", 0.3 }, { "bars", 90, "success", 0.44, 0.04, 0.7 }, { "bars", 90, "accent", 0.26, 0.06, 0.65 } },
	balloons = { { "dots", 9, "danger", 34, "rise", 1.2 }, { "dots", 9, "accent2", 30, "rise", 1.2 }, { "dots", 9, "warning", 32, "rise", 1.2 } },
	bamboo = { { "band", "success", 0.4, 0, 0.8, 0.04 }, { "lines", 9, "success", true, 0, 16 }, { "lines", 7, "base", false, 0, 3 }, { "dots", 14, "success", 8, "fall", 0.4 } },
	zen = { { "lines", 22, "warning", false, 0, 2 }, { "rings", 6, "warning", 0, 0.34, 0.5 }, { "disc", 0.34, 0.5, 0.18, "faint", 0.1 }, { "disc", 0.76, 0.68, 0.12, "faint", 0.2 } },
	bricks = { { "tiles", 9, 9, "danger", "blink", 0.08, 0, 0.94 }, { "tiles", 9, 9, "danger", "wave", 0.08, 0, 0.94 } },
	dungeon = { { "tiles", 9, 8, "faint", "wave", 0.1, 0, 0.94 }, { "disc", 0.18, 0.42, 0.09, "warning", 0.1, 0.004 }, { "disc", 0.82, 0.42, 0.09, "warning", 0.1, 0.004 }, { "disc", 0.18, 0.42, 0.7, "danger", 0.9, 0.01 }, { "disc", 0.82, 0.42, 0.7, "danger", 0.9, 0.01 } },
	-- games
	invaders = { { "dots", 34, "text", 1.8, "still" }, { "army", 6, 3, "success" }, { "box", 0.5, 0.92, 0.08, 0.04, "accent2", 0.3, 0.3, 0, 0.16 }, { "dots", 7, "accent2", 2.4, "rise", 6 } },
	blocks = { { "lines", 16, "edge", true, 0 }, { "pieces", 11, 16 } },
	pong = { { "box", 0.05, 0.5, 0.015, 0.24, "text", 0.3, 0, 0.3, 0.42 }, { "box", 0.95, 0.5, 0.015, 0.24, "text", 0.3, 0, 0.3, 0.38 }, { "box", 0.5, 0.5, 0.02, 0.035, "accent2", 0.1, 0.42, 0.42, 0.5 }, { "box", 0.5, 0.5, 0.005, 1, "text", 0.75 } },
	hearts = { { "signs", 26, "♥", "danger", 26, "rise" }, { "band", "danger", 0.35, 60, 0.85, 0.08 } },
	coins = { { "flips", 26, 24, 24, "warning", 1, "$" } },
	cards = { { "flips", 18, 34, 48, "text", 0.25, "♥ ♠ ♦ ♣" } },
	target = { { "disc", 0.5, 0.5, 0.9, "danger", 0.8 }, { "disc", 0.5, 0.5, 0.68, "text", 0.8 }, { "disc", 0.5, 0.5, 0.46, "danger", 0.7 }, { "disc", 0.5, 0.5, 0.24, "text", 0.7 }, { "disc", 0.5, 0.5, 0.08, "danger", 0.2 }, { "box", 0.5, 0.5, 0.05, 0.004, "text", 0.2, 0.25, 0.25, 0.3 }, { "box", 0.5, 0.5, 0.002, 0.08, "text", 0.2, 0.25, 0.25, 0.3 } },
	comic = { { "rays", 12, "warning", 2, 0.5, 0.5, 22 }, { "tiles", 16, 10, "danger", "ring", 1, 0, 0.5 } },
	ledwall = { { "tiles", 20, 12, "accent2", "ring", 1, nil, 0.7 }, { "tiles", 20, 12, "danger", "wave", 1, nil, 0.4 } },
	vinyl = { { "disc", 0.5, 0.5, 0.96, "base", 0.1 }, { "rings", 9, "text", 0 }, { "hoop", 0.5, 0.5, 0.74, 26, "text", 0.88, 90 }, { "disc", 0.5, 0.5, 0.28, "danger", 0.1 }, { "disc", 0.5, 0.5, 0.03, "text", 0 } },
	finish = { { "tiles", 14, 8, "text", "check", 0, nil, 1 }, { "band", "base", 0.2, 20, 0.3, 0.5 } },
	dice = { { "flips", 9, 40, 40, "text", 0.4, "• •• ••• :: ⁙ :::", "drift" } },
	platforms = { { "disc", 0.8, 0.2, 0.14, "warning", 0.3 }, { "box", 0.2, 0.72, 0.24, 0.05, "success", 0.35, 0.05, 0, 0.12, 0.4 }, { "box", 0.55, 0.54, 0.2, 0.05, "success", 0.35, 0.1, 0, 0.16, 0.4 }, { "box", 0.84, 0.4, 0.2, 0.05, "success", 0.35, 0, 0.08, 0.14, 0.4 }, { "bars", 14, "accent", 0.16, 0, 0.6 }, { "flips", 9, 16, 16, "warning", 1, nil, "drift" } },
}
for name, layers in R do
	builders[name] = function(layer, painter)
		local steps = {}
		for i, spec in layers do
			steps[i] = parts[spec[1]](layer, painter, table.unpack(spec, 2, 12))
		end
		return function(t)
			for _, step in steps do
				step(t)
			end
		end
	end
end

-- The same names, in the same order, as in the other languages.
Effects.names = { "none" }
for name in string.gmatch(
	"aurora silk flow eclipse waves grid nebula stars particles fireflies snow rain confetti lights "
		.. "galaxy blackhole warp meteors comet planet constellation supernova wormhole moon sunburst orbits stardust curtains "
		.. "ocean clouds fog lightning fire smoke bubbles leaves sunset mountains dunes underwater ripples petals "
		.. "hexagons triangles voronoi cubes circles stripes checkers mosaic kaleidoscope maze weave halftone contours spiral "
		.. "matrix circuit scanlines radar hologram synthwave tunnel glitch heartbeat network streams blueprint equalizer lasers "
		.. "plasma lava mesh chrome marble ink dusk bokeh spotlight prism ribbons oil velvet neon "
		.. "skyline highway forest volcano waterfall blizzard fireworks lanterns rainbow island tornado jellyfish "
		.. "portal shield crystals runes dna atom reactor pixels vortex sparks magma frost "
		.. "caustics liquid origami paper moire zebra waveform orbs beams scales terrazzo satin "
		.. "raindrops candles sunrays dandelion meadow pond moonlake dawn beach candyfloss embers hills balloons bamboo zen "
		.. "bricks dungeon invaders blocks pong hearts coins cards target comic ledwall vinyl finish dice platforms",
	"%a+"
) do
	table.insert(Effects.names, name)
end

-- Fills the layer and returns a function that removes the effect.
function Effects.start(name: string, layer: GuiObject, painter): () -> ()
	if name == "none" then
		return function() end
	end
	local build = builders[name]
	if not build then
		error(`MeGUI: there is no effect named "{name}". MeGUI.effects has every name.`, 3)
	end
	-- a CanvasGroup also cuts off what is turned, a Frame does not
	local holder = new(if R[name] then "CanvasGroup" else "Frame", { Name = name, Size = UDim2.fromScale(1, 1), Parent = layer })
	if layer.Name == "Effect" then
		Util.corner(painter.theme.radius).Parent = holder
	end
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
