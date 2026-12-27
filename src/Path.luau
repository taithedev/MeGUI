--!nonstrict
-- Turns SVG path data into Path2D strokes, so icons need no image uploads.
local Path = {}

local MAX_POINTS = 50 -- limit of Path2D:SetControlPoints

type Node = { x: number, y: number, lx: number, ly: number, rx: number, ry: number }

-- Adds a circular or elliptical arc as cubic curves. Angles are in radians.
local function arcTo(curve, cx, cy, rx, ry, rotation, from, sweep)
	local steps = math.max(1, math.ceil(math.abs(sweep) / (math.pi / 2) - 1e-6))
	local step = sweep / steps
	local k = 4 / 3 * math.tan(step / 4)
	local cosR, sinR = math.cos(rotation), math.sin(rotation)
	local function at(px, py)
		return cx + px * cosR - py * sinR, cy + px * sinR + py * cosR
	end
	for i = 0, steps - 1 do
		local a = from + step * i
		local b = a + step
		local ca, sa, cb, sb = math.cos(a), math.sin(a), math.cos(b), math.sin(b)
		local x1, y1 = at(rx * (ca - k * sa), ry * (sa + k * ca))
		local x2, y2 = at(rx * (cb + k * sb), ry * (sb - k * cb))
		local x3, y3 = at(rx * cb, ry * sb)
		curve(x1, y1, x2, y2, x3, y3)
	end
end

-- The end point form of SVG arcs, from the SVG specification.
local function svgArc(curve, x0, y0, rx, ry, degrees, large, sweepFlag, x, y)
	if (x0 == x and y0 == y) or rx == 0 or ry == 0 then
		curve(x0, y0, x, y, x, y)
		return
	end
	rx, ry = math.abs(rx), math.abs(ry)
	local phi = math.rad(degrees)
	local c, s = math.cos(phi), math.sin(phi)
	local dx, dy = (x0 - x) / 2, (y0 - y) / 2
	local px, py = c * dx + s * dy, -s * dx + c * dy
	local fit = (px / rx) ^ 2 + (py / ry) ^ 2
	if fit > 1 then
		rx, ry = rx * math.sqrt(fit), ry * math.sqrt(fit)
	end
	local under = rx ^ 2 * py ^ 2 + ry ^ 2 * px ^ 2
	local root = math.sqrt(math.max(0, (rx ^ 2 * ry ^ 2 - under) / under))
	if large == sweepFlag then
		root = -root
	end
	local qx, qy = root * rx * py / ry, -root * ry * px / rx
	local a = math.atan2((py - qy) / ry, (px - qx) / rx)
	local sweep = math.atan2((-py - qy) / ry, (-px - qx) / rx) - a
	if sweepFlag and sweep < 0 then
		sweep += 2 * math.pi
	elseif not sweepFlag and sweep > 0 then
		sweep -= 2 * math.pi
	end
	arcTo(curve, c * qx - s * qy + (x0 + x) / 2, s * qx + c * qy + (y0 + y) / 2, rx, ry, phi, a, sweep)
end

local ARGUMENTS = { M = 2, L = 2, H = 1, V = 1, C = 6, S = 4, Q = 4, T = 2, A = 7, Z = 0 }

-- Returns lists of points, one per stroke, or nil if the data is not valid.
function Path.parse(data: string): { { Node } }?
	local strokes = {}
	local stroke: { Node }? = nil
	local pos = 1
	local x, y, startX, startY = 0, 0, 0, 0
	local lastX, lastY = 0, 0 -- the last control point, for S and T
	local command, previous = nil, nil

	local function moveTo(nx, ny)
		stroke = { { x = nx, y = ny, lx = 0, ly = 0, rx = 0, ry = 0 } }
		table.insert(strokes, stroke)
		x, y, startX, startY = nx, ny, nx, ny
	end
	local function curve(x1, y1, x2, y2, x3, y3)
		if not stroke then
			moveTo(x, y)
		end
		local list = stroke :: { Node }
		local from = list[#list]
		from.rx, from.ry = x1 - from.x, y1 - from.y
		table.insert(list, { x = x3, y = y3, lx = x2 - x3, ly = y2 - y3, rx = 0, ry = 0 })
		x, y, lastX, lastY = x3, y3, x2, y2
	end
	local function lineTo(nx, ny)
		curve(x + (nx - x) / 3, y + (ny - y) / 3, x + (nx - x) * 2 / 3, y + (ny - y) * 2 / 3, nx, ny)
	end
	local function number(isFlag)
		pos = string.find(data, "[^%s,]", pos) or #data + 1
		local text = string.match(data, if isFlag then "^[01]" else "^[+-]?%d*%.?%d*", pos)
		if not text or text == "" then
			return nil
		end
		pos += #text
		return tonumber(text)
	end

	while true do
		pos = string.find(data, "[^%s,]", pos) or #data + 1
		if pos > #data then
			break
		end
		local letter = string.match(data, "^%a", pos)
		if letter then
			command = letter
			pos += 1
		elseif command == "M" then
			command = "L"
		elseif command == "m" then
			command = "l"
		elseif command == nil or command == "Z" or command == "z" then
			return nil
		end
		local upper = string.upper(command)
		local count = ARGUMENTS[upper]
		if not count then
			return nil
		end
		local v = {}
		for i = 1, count do
			local n = number(upper == "A" and (i == 4 or i == 5))
			if not n then
				return nil
			end
			v[i] = n
		end
		local ox, oy = 0, 0
		if command ~= upper then
			ox, oy = x, y
		end
		if upper == "M" then
			moveTo(v[1] + ox, v[2] + oy)
		elseif upper == "L" then
			lineTo(v[1] + ox, v[2] + oy)
		elseif upper == "H" then
			lineTo(v[1] + ox, y)
		elseif upper == "V" then
			lineTo(x, v[1] + oy)
		elseif upper == "C" then
			curve(v[1] + ox, v[2] + oy, v[3] + ox, v[4] + oy, v[5] + ox, v[6] + oy)
		elseif upper == "S" then
			local cx, cy = x, y
			if previous == "C" or previous == "S" then
				cx, cy = 2 * x - lastX, 2 * y - lastY
			end
			curve(cx, cy, v[1] + ox, v[2] + oy, v[3] + ox, v[4] + oy)
		elseif upper == "Q" or upper == "T" then
			local qx, qy, ex, ey
			if upper == "Q" then
				qx, qy, ex, ey = v[1] + ox, v[2] + oy, v[3] + ox, v[4] + oy
			else
				qx, qy, ex, ey = x, y, v[1] + ox, v[2] + oy
				if previous == "Q" or previous == "T" then
					qx, qy = 2 * x - lastX, 2 * y - lastY
				end
			end
			curve(x + (qx - x) * 2 / 3, y + (qy - y) * 2 / 3, ex + (qx - ex) * 2 / 3, ey + (qy - ey) * 2 / 3, ex, ey)
			lastX, lastY = qx, qy
		elseif upper == "A" then
			svgArc(curve, x, y, v[1], v[2], v[3], v[4] == 1, v[5] == 1, v[6] + ox, v[7] + oy)
		elseif upper == "Z" then
			if stroke and (x ~= startX or y ~= startY) then
				lineTo(startX, startY)
			end
			stroke = nil
			x, y = startX, startY
		end
		previous = upper
	end
	return strokes
end

local SIGNS = {
	plus = "M18 14.2V21.8M14.2 18H21.8",
	minus = "M14.2 18H21.8",
	x = "M15.3 15.3L20.7 20.7M20.7 15.3L15.3 20.7",
	check = "M14 18.4L16.8 21.2L22 15.4",
	alert = "M18 13.8V18.6M18 21.5H18.1",
	up = "M18 22V14.4M14.8 17.4L18 14.2L21.2 17.4",
	down = "M18 14V21.6M14.8 18.6L18 21.8L21.2 18.6",
	clock = "M18 22.6A4.4 4.4 0 1 0 18 13.8A4.4 4.4 0 1 0 18 22.6M18 15.8V18.3L19.7 19.4",
	off = "M3 3L21 21",
}

-- An icon with a small sign in its corner, or a line across it for "off". What is under the sign is cut away.
function Path.join(base: { { Node } }, sign: string): { { Node } }?
	local mark = SIGNS[sign] and Path.parse(SIGNS[sign])
	if not mark then
		return nil
	end
	local function hidden(x, y)
		if sign == "off" then
			return math.abs(x - y) < 3.4 and x + y > 3 and x + y < 45
		end
		return (x - 18) ^ 2 + (y - 18) ^ 2 < 39
	end
	local made = {}
	for _, stroke in base do
		local current = nil
		for i = 2, #stroke do
			local a, b = stroke[i - 1], stroke[i]
			local px = { a.x, a.x + a.rx, b.x + b.lx, b.x }
			local py = { a.y, a.y + a.ry, b.y + b.ly, b.y }
			local function at(p, t)
				local s = 1 - t
				return s * s * s * p[1] + 3 * s * s * t * p[2] + 3 * s * t * t * p[3] + t * t * t * p[4]
			end
			local function slope(p, t)
				local s = 1 - t
				return 3 * s * s * (p[2] - p[1]) + 6 * s * t * (p[3] - p[2]) + 3 * t * t * (p[4] - p[3])
			end
			local steps = 32
			local from = nil
			for k = 0, steps do
				local t = k / steps
				local shown = not hidden(at(px, t), at(py, t))
				if shown and not from then
					from = t
				end
				if from and (not shown or k == steps) then
					local to = if shown then t else (k - 1) / steps
					if to > from then
						local third = (to - from) / 3
						if not current or from > 0 then
							current = { { x = at(px, from), y = at(py, from), lx = 0, ly = 0, rx = 0, ry = 0 } }
							table.insert(made, current)
						end
						local last = current[#current]
						last.rx, last.ry = slope(px, from) * third, slope(py, from) * third
						table.insert(current, { x = at(px, to), y = at(py, to), lx = -slope(px, to) * third, ly = -slope(py, to) * third, rx = 0, ry = 0 })
					end
					from = nil
				end
				if not shown then
					current = nil
				end
			end
		end
	end
	table.move(mark, 1, #mark, #made + 1, made)
	return made
end

-- Points for an arc inside a unit square. Angles are in degrees, clockwise from the right.
function Path.arc(radius: number, from: number, to: number): { Node }
	local start = math.rad(from)
	local list = { { x = 0.5 + radius * math.cos(start), y = 0.5 + radius * math.sin(start), lx = 0, ly = 0, rx = 0, ry = 0 } }
	arcTo(function(x1, y1, x2, y2, x3, y3)
		local last = list[#list]
		last.rx, last.ry = x1 - last.x, y1 - last.y
		table.insert(list, { x = x3, y = y3, lx = x2 - x3, ly = y2 - y3, rx = 0, ry = 0 })
	end, 0.5, 0.5, radius, radius, 0, start, math.rad(to - from))
	return list
end

-- A smooth line through values from 0 to 1, left to right.
function Path.line(values: { number }): { Node }
	local list = {}
	local n = #values
	for i, value in values do
		local before, after = values[math.max(1, i - 1)], values[math.min(n, i + 1)]
		local dx, dy = 1 / math.max(1, n - 1) / 3, -(after - before) / 6
		if (value - before) * (after - value) <= 0 then
			dy = 0 -- no overshoot at peaks
		end
		table.insert(list, { x = (i - 1) / math.max(1, n - 1), y = 1 - value, lx = -dx, ly = -dy, rx = dx, ry = dy })
	end
	return list
end

function Path.points(list: { Node }, size: number): { Path2DControlPoint }
	local points = {}
	for i, node in list do
		if i > MAX_POINTS then
			break
		end
		points[i] = Path2DControlPoint.new(
			UDim2.fromScale(node.x / size, node.y / size),
			UDim2.fromScale(node.lx / size, node.ly / size),
			UDim2.fromScale(node.rx / size, node.ry / size)
		)
	end
	return points
end

return Path
