--!nonstrict
-- QR codes for up to 666 bytes. Needs no engine. Returns the number of modules on a side and a list of rows of booleans.
local MOST = 20
local CHECKS = { 10, 16, 26, 18, 24, 16, 18, 22, 22, 26, 30, 22, 22, 24, 24, 28, 28, 26, 26, 26 } -- check bytes in each block
local BLOCKS = { 1, 1, 1, 2, 2, 4, 4, 4, 5, 5, 5, 8, 9, 9, 10, 10, 11, 13, 14, 16 }

-- For data and checks, in bytes.
local function room(v: number): number
	local all = (16 * v + 128) * v + 64
	if v > 1 then
		local k = v // 7 + 2
		all -= (25 * k - 10) * k - 55
		if v > 6 then
			all -= 36
		end
	end
	return all // 8
end
local function bit(value: number, i: number): number
	return bit32.band(bit32.rshift(value, i), 1)
end
local function times(a: number, b: number): number
	local z = 0
	for i = 7, 0, -1 do
		z = bit32.bxor(z * 2, bit32.rshift(z, 7) * 0x11D)
		z = bit32.bxor(z, bit(b, i) * a)
	end
	return z
end
-- Reed-Solomon.
local function checksOf(data: { number }, n: number): { number }
	local gen, rest = {}, {}
	for k = 1, n do
		gen[k], rest[k] = if k == n then 1 else 0, 0
	end
	local root = 1
	for _ = 1, n do
		for k = 1, n do
			gen[k] = times(gen[k], root)
			if k < n then
				gen[k] = bit32.bxor(gen[k], gen[k + 1])
			end
		end
		root = times(root, 2)
	end
	for _, b in data do
		local f = bit32.bxor(b, rest[1])
		table.remove(rest, 1)
		table.insert(rest, 0)
		for k = 1, n do
			rest[k] = bit32.bxor(rest[k], times(gen[k], f))
		end
	end
	return rest
end
local FLIPS = {
	function(x, y)
		return (x + y) % 2 == 0
	end,
	function(_, y)
		return y % 2 == 0
	end,
	function(x)
		return x % 3 == 0
	end,
	function(x, y)
		return (x + y) % 3 == 0
	end,
	function(x, y)
		return (x // 3 + y // 2) % 2 == 0
	end,
	function(x, y)
		return x * y % 2 + x * y % 3 == 0
	end,
	function(x, y)
		return (x * y % 2 + x * y % 3) % 2 == 0
	end,
	function(x, y)
		return ((x + y) % 2 + x * y % 3) % 2 == 0
	end,
}

return function(text: string): (number, { { boolean } }?)
	local size = #text
	local v = 1
	while v <= MOST and size * 8 + 4 + (if v < 10 then 8 else 16) > (room(v) - CHECKS[v] * BLOCKS[v]) * 8 do
		v += 1
	end
	if v > MOST or size == 0 then
		return 0, nil
	end
	local all = room(v)
	local data = all - CHECKS[v] * BLOCKS[v]
	local bytes, held, bits = {}, 0, 0
	local function put(value: number, count: number)
		for i = count - 1, 0, -1 do
			held, bits = held * 2 + bit(value, i), bits + 1
			if bits == 8 then
				table.insert(bytes, held)
				held, bits = 0, 0
			end
		end
	end
	put(4, 4)
	put(size, if v < 10 then 8 else 16)
	for i = 1, size do
		put(string.byte(text, i), 8)
	end
	put(0, math.min(4, data * 8 - #bytes * 8 - bits))
	while bits > 0 do
		put(0, 1)
	end
	local odd = false
	while #bytes < data do
		table.insert(bytes, if odd then 0x11 else 0xEC)
		odd = not odd
	end
	-- Cut into blocks, each with its own checks, and mixed: a spot of dirt hits a little of each.
	local blocks = BLOCKS[v]
	local small, length = blocks - all % blocks, all // blocks - CHECKS[v]
	local parts, checks, at = {}, {}, 0
	for i = 1, blocks do
		local part = {}
		for _ = 1, length + (if i > small then 1 else 0) do
			at += 1
			table.insert(part, bytes[at])
		end
		parts[i], checks[i] = part, checksOf(part, CHECKS[v])
	end
	local mixed = {}
	for i = 1, length + 1 do
		for _, part in parts do
			if part[i] then
				table.insert(mixed, part[i])
			end
		end
	end
	for i = 1, CHECKS[v] do
		for _, check in checks do
			table.insert(mixed, check[i])
		end
	end

	local n = v * 4 + 17
	local dark, fixed = {}, {} -- fixed: not for data
	for y = 0, n - 1 do
		dark[y], fixed[y] = {}, {}
		for x = 0, n - 1 do
			dark[y][x] = false
		end
	end
	local function set(x: number, y: number, on: boolean)
		if x >= 0 and y >= 0 and x < n and y < n then
			dark[y][x], fixed[y][x] = on, true
		end
	end
	local function format(mask: number)
		local rest = mask
		for _ = 1, 10 do
			rest = bit32.bxor(rest * 2, bit32.rshift(rest, 9) * 0x537)
		end
		local word = bit32.bxor(mask * 1024 + rest, 0x5412)
		local function on(i)
			return bit(word, i) == 1
		end
		for i = 0, 5 do
			set(8, i, on(i))
		end
		set(8, 7, on(6))
		set(8, 8, on(7))
		set(7, 8, on(8))
		for i = 9, 14 do
			set(14 - i, 8, on(i))
		end
		for i = 0, 7 do
			set(n - 1 - i, 8, on(i))
		end
		for i = 8, 14 do
			set(8, n - 15 + i, on(i))
		end
		set(8, n - 8, true)
	end
	for i = 0, n - 1 do
		set(6, i, i % 2 == 0)
		set(i, 6, i % 2 == 0)
	end
	for _, corner in { { 3, 3 }, { n - 4, 3 }, { 3, n - 4 } } do
		for y = -4, 4 do
			for x = -4, 4 do
				local d = math.max(math.abs(x), math.abs(y))
				set(corner[1] + x, corner[2] + y, d ~= 2 and d ~= 4)
			end
		end
	end
	if v > 1 then
		local k = v // 7 + 2
		local step = (v * 8 + k * 3 + 5) // (k * 4 - 4) * 2
		local places, p = { 6 }, n - 7
		while #places < k do
			table.insert(places, 2, p)
			p -= step
		end
		for a = 1, k do
			for b = 1, k do
				if not ((a == 1 and b == 1) or (a == 1 and b == k) or (a == k and b == 1)) then
					for y = -2, 2 do
						for x = -2, 2 do
							set(places[a] + x, places[b] + y, math.max(math.abs(x), math.abs(y)) ~= 1)
						end
					end
				end
			end
		end
	end
	format(0)
	if v > 6 then
		local rest = v
		for _ = 1, 12 do
			rest = bit32.bxor(rest * 2, bit32.rshift(rest, 11) * 0x1F25)
		end
		local word = v * 4096 + rest
		for i = 0, 17 do
			local a, b = n - 11 + i % 3, i // 3
			set(a, b, bit(word, i) == 1)
			set(b, a, bit(word, i) == 1)
		end
	end
	local i, right = 0, n - 1
	while right >= 1 do
		if right == 6 then
			right = 5
		end
		for k = 0, n - 1 do
			for j = 0, 1 do
				local x, y = right - j, if (right + 1) // 2 % 2 == 1 then k else n - 1 - k
				if not fixed[y][x] and i < #mixed * 8 then
					dark[y][x] = bit(mixed[i // 8 + 1], 7 - i % 8) == 1
					i += 1
				end
			end
		end
		right -= 2
	end
	local function flip(mask: number)
		local flips = FLIPS[mask + 1]
		for y = 0, n - 1 do
			for x = 0, n - 1 do
				if not fixed[y][x] and flips(x, y) then
					dark[y][x] = not dark[y][x]
				end
			end
		end
	end
	-- How hard it is to read.
	local function bad(): number
		local score, count = 0, 0
		for way = 0, 1 do
			for a = 0, n - 1 do
				local function get(b)
					return b >= 0 and b < n and (if way == 1 then dark[b][a] else dark[a][b])
				end
				local run = 0
				for b = 0, n - 1 do
					run = if b > 0 and get(b) == get(b - 1) then run + 1 else 1
					score += if run == 5 then 3 elseif run > 5 then 1 else 0
				end
				for b = -4, n - 3 do
					if get(b) and not get(b + 1) and get(b + 2) and get(b + 3) and get(b + 4) and not get(b + 5) and get(b + 6) then
						if not (get(b - 1) or get(b - 2) or get(b - 3) or get(b - 4)) then
							score += 40
						end
						if not (get(b + 7) or get(b + 8) or get(b + 9) or get(b + 10)) then
							score += 40
						end
					end
				end
			end
		end
		for y = 0, n - 1 do
			for x = 0, n - 1 do
				local on = dark[y][x]
				count += if on then 1 else 0
				if x > 0 and y > 0 and on == dark[y][x - 1] and on == dark[y - 1][x] and on == dark[y - 1][x - 1] then
					score += 3
				end
			end
		end
		return score + math.abs(count * 20 - n * n * 10) // (n * n) * 10
	end
	local best, least = 0, math.huge
	for mask = 0, 7 do
		flip(mask)
		format(mask)
		local score = bad()
		if score < least then
			best, least = mask, score
		end
		flip(mask)
	end
	flip(best)
	format(best)
	local rows = {}
	for y = 0, n - 1 do
		rows[y + 1] = {}
		for x = 0, n - 1 do
			rows[y + 1][x + 1] = dark[y][x]
		end
	end
	return n, rows
end
