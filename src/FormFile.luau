-- Reads the .megui files that the designer of MeGUI writes. Needs no engine.
local FormFile = {}

-- letters say what the value is: b = on or off, n = number, r = two numbers, i = position in the list from 0, m = several positions, s = text, c = color, d = date, k = key
local KINDS = {
	shape = { 120, 120, "", "Box|Ellipse|Triangle|Star|Polygon|Heart|Cross|Ring" },
	drawing = { 260, 180, "", "" },
	particles = { 160, 160, "n", "" },
	label = { 160, 0, "", "Normal|Dim|Accent|Title|Shimmer|Wave|Rainbow|Gradient" },
	markdown = { 240, 0, "", "" },
	icon = { 32, 32, "", "Normal|Dim|Accent" },
	badge = { 200, 0, "", "Info|Success|Warning|Error" },
	separator = { 240, 0, "", "" },
	alert = { 300, 0, "", "Info|Success|Warning|Error" },
	avatar = { 220, 0, "", "Nothing|Online|Away|Busy" },
	steps = { 320, 0, "i", "" },
	crumbs = { 280, 0, "i", "" },
	pages = { 280, 0, "n", "" },
	keys = { 180, 0, "", "" },
	skeleton = { 240, 60, "", "Text|Block|Round" },
	empty = { 280, 150, "", "" },
	effect = { 260, 140, "s", "" },
	bubble = { 300, 0, "", "Theirs|Mine" },
	ticker = { 320, 0, "", "" },
	activity = { 300, 0, "i", "" },
	faq = { 340, 0, "i", "" },
	price = { 230, 0, "s", "" },
	countdown = { 340, 0, "n", "" },
	qr = { 150, 150, "s", "" },
	button = { 130, 32, "", "Normal|Accent|Ghost|Danger|Glass" },
	toggle = { 220, 0, "b", "" },
	checkbox = { 200, 0, "b", "" },
	tile = { 210, 0, "b", "" },
	radio = { 200, 0, "i", "" },
	combo = { 240, 0, "i", "" },
	multi = { 240, 0, "m", "" },
	chips = { 280, 0, "m", "" },
	rating = { 240, 0, "n", "" },
	segmented = { 280, 0, "i", "" },
	hold = { 220, 0, "", "Danger|Accent" },
	pin = { 320, 0, "s", "Digits|Hidden" },
	password = { 280, 0, "s", "" },
	time = { 260, 0, "s", "" },
	calendar = { 270, 0, "d", "" },
	joystick = { 140, 150, "r", "" },
	slots = { 330, 0, "i", "" },
	equalizer = { 340, 160, "s", "" },
	input = { 260, 0, "s", "Normal|Password|Read only|Search" },
	textarea = { 280, 110, "s", "Normal|Code|Read only" },
	number = { 240, 0, "n", "" },
	slider = { 260, 0, "n", "" },
	range = { 260, 0, "r", "" },
	knob = { 90, 0, "n", "" },
	date = { 260, 0, "d", "" },
	color = { 260, 0, "c", "" },
	key = { 240, 0, "k", "" },
	iconpicker = { 240, 0, "s", "" },
	progress = { 260, 0, "n", "" },
	gauge = { 130, 0, "n", "" },
	spinner = { 32, 0, "", "" },
	stat = { 190, 0, "s", "Info|Success|Warning|Error" },
	list = { 220, 140, "i", "" },
	table = { 340, 170, "i", "" },
	chart = { 320, 160, "", "Line|Area|Bars|Points" },
	donut = { 300, 170, "", "" },
	health = { 260, 0, "n", "Health|Energy|Shield|Parts" },
	radar = { 280, 210, "", "" },
	visualizer = { 280, 80, "", "Bars|Mirror|Line|Dots" },
	card = { 280, 180, "", "" },
	tabs = { 320, 220, "i", "" },
}
FormFile.kinds = KINDS
-- Controls of MeGUI Hub 1.14 that Roblox does not have. The nearest one stands in, with the same name and the same kind of value:
-- the control, and its size when the form does not say one. item.wanted tells what it was.
local STANDS = {
	stepper = { "number", 260, 0 },
	like = { "toggle", 120, 0 },
	swatches = { "combo", 240, 0 },
	compass = { "knob", 140, 150 },
	carousel = { "combo", 320, 0 },
	wheel = { "combo", 180, 0 },
	player = { "slider", 360, 0 },
	microphone = { "toggle", 200, 0 },
	battery = { "progress", 200, 0 },
	quote = { "label", 320, 0 },
	codebox = { "label", 340, 0 },
	rings = { "label", 300, 0 },
	trend = { "stat", 220, 0 },
	voice = { "label", 220, 0 },
	model = { "label", 200, 0 },
}
FormFile.stands = STANDS
-- These show a value, but people can't change it.
local SHOWS = { progress = true, gauge = true, stat = true, effect = true, particles = true, health = true, qr = true, activity = true, price = true }
function FormFile.gives(item)
	return KINDS[item.kind][3] ~= "" and not SHOWS[item.kind]
end

local function clamp(value, low, high)
	return math.max(low, math.min(high, value))
end
-- The number a text starts with, or nil.
function FormFile.number(text)
	local digits = string.match(text, "^ *([+-]?%d+%.?%d*)") or string.match(text, "^ *([+-]?%.%d+)")
	local value = digits and tonumber(digits)
	if not value then
		return nil
	end
	return math.min(value, 1e9)
end
local number = FormFile.number
local function two(text)
	local a, b = string.match(text, "^([^,]*),(.*)$")
	a, b = a and number(a), b and number(b)
	if a and b then
		return a, b
	end
	return nil
end
local function truth(text)
	return text == "true" or text == "1" or text == "yes" or text == "on"
end
function FormFile.lines(text)
	local list = {}
	for line in string.gmatch(text .. "\n", "([^\n]*)\n") do
		table.insert(list, line)
	end
	if list[#list] == "" then
		table.remove(list)
	end
	return list
end

-- Words, and key=value with an optional quote. nil when a quote never ends.
local function pairsOf(line)
	local list, i, size = {}, 1, #line
	while true do
		while i <= size and string.find(string.sub(line, i, i), "[ \t]") do
			i = i + 1
		end
		if i > size or (string.sub(line, i, i) == "#" and (#list == 0 or string.sub(line, i - 1, i - 1) == " ")) then
			return list
		end
		local _, last = string.find(line, "^[^= \t]*", i)
		local pair = { key = string.sub(line, i, last), value = "true", word = true }
		i = last + 1
		if string.sub(line, i, i) == "=" then
			i = i + 1
			pair.word = false
			if string.sub(line, i, i) == '"' then
				local parts = {}
				i = i + 1
				while string.sub(line, i, i) ~= '"' do
					if i > size then
						return nil
					end
					local c = string.sub(line, i, i)
					if c == "\\" and i < size then
						i = i + 1
						c = string.sub(line, i, i)
						if c == "n" then
							c = "\n"
						end
					end
					table.insert(parts, c)
					i = i + 1
				end
				i = i + 1
				pair.value = table.concat(parts)
			else
				local _, stop = string.find(line, "^[^ \t]*", i)
				pair.value = string.sub(line, i, stop)
				i = stop + 1
			end
		end
		table.insert(list, pair)
	end
end

FormFile.words = pairsOf

local function split(text, mark)
	local list = {}
	for part in string.gmatch(text, "[^" .. mark .. "]+") do
		table.insert(list, part)
	end
	return list
end
-- Animations. In the form: "intro 2 once open". In a control: "intro x 0=-200,out 0.6=0,back".
local PROPS = { x = true, y = true, w = true, h = true, turn = true, scale = true, sx = true, sy = true, fade = true, value = true, reveal = true }
local function clipsOf(text)
	local clips, taken = {}, {}
	for _, line in ipairs(FormFile.lines(text)) do
		local words = split(line, " ")
		if words[1] and string.find(words[1], "^[%w_]+$") and not taken[words[1]] and #clips < 200 then
			local clip = { name = words[1], length = 1, again = "once", open = false, after = "" }
			taken[clip.name] = true
			for i = 2, #words do
				local word = words[i]
				if word == "once" or word == "loop" or word == "swing" then
					clip.again = word
				elseif word == "open" then
					clip.open = true
				elseif string.sub(word, 1, 6) == "after=" then
					clip.after = string.sub(word, 7)
				elseif number(word) then
					clip.length = clamp(number(word), 0.05, 600)
				end
			end
			table.insert(clips, clip)
		end
	end
	return clips
end
local function animOf(text)
	local anim, count = {}, 0
	for _, line in ipairs(FormFile.lines(text)) do
		local words = split(line, " ")
		if #words > 2 and PROPS[words[2]] then
			local keys = {}
			for i = 3, #words do
				local time, rest = string.match(words[i], "^([^=]*)=(.*)$")
				local value, how = string.match(rest or "", "^([^,]*),?(.*)$")
				local t, v = time and number(time), value and number(value)
				if t and v and count < 4000 then
					local ease = split(how, "/")
					local key = { t = clamp(t, 0, 600), v = v, ease = ease[1] or "inout" }
					if key.ease == "curve" then
						key.curve = { clamp(number(ease[2] or "") or 0, 0, 1), number(ease[3] or "") or 0, clamp(number(ease[4] or "") or 1, 0, 1), number(ease[5] or "") or 1 }
					end
					table.insert(keys, key)
					count = count + 1
				end
			end
			if #keys > 0 then
				table.sort(keys, function(a, b)
					return a.t < b.t
				end)
				anim[words[1]] = anim[words[1]] or {}
				anim[words[1]][words[2]] = keys
			end
		end
	end
	return anim
end
local function playsOf(text)
	local list = {}
	for _, line in ipairs(FormFile.lines(text)) do
		local event, clip = string.match(line, "^(%a+) ([%w_]+)$")
		if (event == "click" or event == "hover" or event == "change") and #list < 20 then
			table.insert(list, { event = event, clip = clip })
		end
	end
	return list
end

local function cleanName(text)
	local name = string.gsub(string.gsub(text, "[ %-]", "_"), "[^%w_]", "")
	if name == "" or string.find(name, "^%d") then
		name = "c" .. name
	end
	return string.sub(name, 1, 60)
end
local function unique(taken, text)
	local name = cleanName(text)
	local result, i = name, 2
	if taken[name] then
		name = string.gsub(name, "%d+$", "")
		if name == "" then
			name = "c"
		end
	end
	while taken[result] do
		result = name .. i
		i = i + 1
	end
	taken[result] = true
	return result
end

local function valueOf(kind, text, old)
	if kind == "b" then
		return truth(text)
	elseif kind == "n" then
		return number(text) or 0
	elseif kind == "r" then
		local low, high = string.match(text, "^([^,]*),?(.*)$")
		return { number(low) or 0, string.find(text, ",") and (number(high) or 0) or old[2] }
	elseif kind == "i" then
		return math.floor(clamp(number(text) or 0, -1, 1e6))
	elseif kind == "k" then
		return math.floor(clamp(number(text) or 0, 0, 400))
	elseif kind == "m" then
		local set, list = {}, {}
		for part in string.gmatch(text, "[^,]+") do
			local n = number(part)
			if n and n >= 0 and n < 24 then
				set[math.floor(n)] = true
			end
		end
		for i = 0, 23 do
			if set[i] then
				table.insert(list, i)
			end
		end
		return list
	elseif kind == "s" then
		return text
	elseif kind == "c" then
		local hex = string.gsub(text, "^#", "")
		if #hex == 6 then
			hex = hex .. "FF"
		end
		if #hex ~= 8 or string.find(hex, "%X") then
			return old
		end
		local color = {}
		for i = 1, 4 do
			color[i] = tonumber(string.sub(hex, i * 2 - 1, i * 2), 16) / 255
		end
		return color
	elseif kind == "d" then
		local y, m, d = string.match(text, "^([^-]+)-([^-]+)-(.+)$")
		y, m, d = y and number(y), m and number(m), d and number(d)
		if y and m and d and y >= 1 and y < 10000 and m >= 1 and m < 13 and d >= 1 and d < 32 then
			return { math.floor(y), math.floor(m), math.floor(d) }
		end
		return old
	end
	return nil
end
local function styleOf(list, text)
	for word in string.gmatch(list, "[^|]+") do
		if string.lower(word) == string.lower(text) then
			return string.lower(word)
		end
	end
	return nil
end

-- How a control, or the form itself, differs from its theme. nil = as the theme has it.
local WORDS = { effect = "none|glow|edge|shine|pulse|ripple|breathe|neon|rainbow|chase|rings|sparkle|orbit|dash|corners|scan|embers|bubbles|electric|spotlight|burst", motion = "none|fade|up|down|left|right|zoom|pop|drop|bounce|elastic|shrink|rise|glide" }
local LIMITS = { opacity = { 0, 100 }, radius = { 0, 200 }, line = { 0, 20 }, shadow = { 0, 100 }, glow = { 0, 100 }, font = { 0, 72 }, delay = { 0, 10 } }
local function setLook(look, key, value)
	if key == "color" or key == "accent" or key == "fill" or key == "edge" then
		look[key] = valueOf("c", value, nil)
	elseif WORDS[key] then
		local word = styleOf(WORDS[key], value)
		look[key] = if word ~= "none" then word else nil
	elseif LIMITS[key] then
		local n = number(value)
		look[key] = if n then clamp(n, LIMITS[key][1], LIMITS[key][2]) else nil
		if key == "font" and look.font then
			look.font = if look.font > 0 then math.max(6, look.font) else nil
		end
	end
end

-- Returns the form as plain tables, or nil and what is wrong.
function FormFile.parse(text)
	local form = { title = "Form", w = 480, h = 360, theme = "", background = "", titlebar = true, resize = true, backdrop = 70, look = {}, items = {}, clips = {} }
	local open, taken, head = {}, {}, false
	text = string.gsub(text, "^\239\187\191", "")
	for index, raw in ipairs(FormFile.lines(text)) do
		local line = string.gsub(raw, "\r$", "")
		local function fail(why)
			return nil, "Line " .. index .. ": " .. why
		end
		local list = pairsOf(line)
		if not list then
			return fail("a quote is missing at the end")
		end
		local first = list[1]
		if not first then
			-- an empty line or a comment
		elseif not head then
			if first.key ~= "megui" or #list < 3 or list[2].key ~= "form" then
				return fail("this is not a MeGUI form")
			end
			local version = number(list[3].key)
			if not version or version > 1 then
				return fail("this form was made by a newer version of MeGUI")
			end
			head = true
		elseif first.key == "form" then
			for i = 2, #list do
				local key, value = list[i].key, list[i].value
				if key == "title" or key == "theme" or key == "background" then
					form[key] = value
				elseif key == "titlebar" or key == "resize" then
					form[key] = truth(value)
				elseif key == "backdrop" then
					form.backdrop = clamp(number(value) or 70, 0, 100)
				elseif key == "animations" then
					form.clips = clipsOf(value)
				elseif key == "size" then
					local w, h = two(value)
					if not w then
						return fail("size needs two numbers")
					end
					form.w, form.h = clamp(w, 80, 10000), clamp(h, 60, 10000)
				else
					setLook(form.look, key, value)
				end
			end
		else
			local wanted, stand = first.key, STANDS[first.key]
			if stand and not KINDS[wanted] then
				first.key = stand[1]
			else
				stand = nil
			end
			local kind = KINDS[first.key]
			if not kind then
				return fail('there is no control called "' .. first.key .. '"')
			end
			if #form.items >= 5000 then
				return fail("too many controls")
			end
			local dent = #string.match(line, "^[ \t]*")
			while #open > 0 and open[#open].dent >= dent do
				table.remove(open)
			end
			if #open > 30 then
				return fail("too many controls inside each other")
			end
			local item = { kind = first.key, x = 0, y = 0, w = kind[1], h = kind[2], text = "", icon = "", hint = "", items = "", tooltip = "", format = "", lo = 0, hi = 100, step = 1, page = 0, enabled = true, visible = true, left = true, top = true, right = false, bottom = false, look = {}, anim = {}, plays = {}, goes = "", sound = "" }
			item.style = string.lower(string.match(kind[4], "^[^|]*"))
			item.parent = open[#open] and open[#open].item
			local letter = kind[3]
			if letter == "b" then
				item.value = false
			elseif letter == "n" then
				item.value = 0
			elseif letter == "i" or letter == "k" then
				item.value = (first.key == "list" or first.key == "table") and -1 or 0
			elseif letter == "s" then
				item.value = ""
			elseif letter == "m" then
				item.value = {}
			elseif letter == "r" then
				item.value = { 0, 100 }
			elseif letter == "c" then
				item.value = { 0.24, 0.48, 0.95, 1 }
			elseif letter == "d" then
				item.value = { 2026, 1, 1 }
			end
			if first.key == "rating" then
				item.hi = 5
			elseif first.key == "pages" then
				item.value = 1
			elseif first.key == "joystick" then
				item.value = { 0, 0 }
			elseif first.key == "pin" or first.key == "slots" then
				item.hi = 6
			elseif first.key == "equalizer" then
				item.lo, item.hi = -12, 12
			elseif first.key == "time" then
				item.value = "12:00"
			elseif first.key == "ticker" then
				item.step = 50
			elseif first.key == "faq" then
				item.value = -1
			elseif first.key == "particles" then
				item.value = 100
			elseif first.key == "shape" then
				item.lo, item.hi, item.step = 45, 5, 90
			end
			local from = 2
			if stand then
				item.wanted, item.w, item.h = wanted, stand[2], stand[3]
			end
			local name = wanted
			if list[2] and list[2].word then
				name, from = list[2].key, 3
			end
			item.name = unique(taken, name)
			for i = from, #list do
				local key, value = list[i].key, list[i].value
				if key == "text" or key == "icon" or key == "hint" or key == "items" or key == "tooltip" then
					item[key] = value
				elseif key == "format" then
					local marks = select(2, string.gsub(string.gsub(value, "%%%%", ""), "%%", ""))
					if value == "" or (#value < 24 and marks == 1 and string.find(string.gsub(value, "%%%%", ""), "%%%.?%d?f") and not string.find(string.gsub(value, "%%%%", ""), "%%%df")) then
						item.format = value
					end
				elseif key == "anim" then
					item.anim = animOf(value)
				elseif key == "plays" then
					item.plays = playsOf(value)
				elseif key == "goes" or key == "sound" or key == "does" then
					item[key] = value
				elseif key == "align" then
					item.look.align = styleOf("left|center|right", value)
				elseif key == "min" then
					item.lo = number(value) or item.lo
				elseif key == "max" then
					item.hi = number(value) or item.hi
				elseif key == "step" then
					item.step = math.max(0, number(value) or item.step)
				elseif key == "style" then
					item.style = styleOf(kind[4], value) or item.style
				elseif key == "page" then
					item.page = math.floor(clamp(number(value) or 0, 0, 99))
				elseif key == "enabled" or key == "visible" then
					item[key] = truth(value)
				elseif key == "at" then
					local x, y = two(value)
					if x then
						item.x, item.y = clamp(x, -10000, 10000), clamp(y, -10000, 10000)
					end
				elseif key == "size" then
					local w, h = two(value)
					if w then
						item.w, item.h = clamp(w, 8, 10000), clamp(h, 0, 10000)
					end
				elseif key == "anchor" then
					local sides = "," .. value .. ","
					for _, side in ipairs({ "left", "top", "right", "bottom" }) do
						item[side] = string.find(sides, "," .. side .. ",", 1, true) ~= nil
					end
				elseif key == "value" then
					item.raw = value
				else
					setLook(item.look, key, value)
				end
			end
			if wanted == "carousel" then -- "icon | title | text"
				local titles = {}
				for _, card in ipairs(FormFile.lines(item.items)) do
					local parts = split(card, "|")
					table.insert(titles, (string.gsub(parts[2] or parts[1] or "", "^%s*(.-)%s*$", "%1")))
				end
				item.items = table.concat(titles, "\n")
			elseif wanted == "compass" then
				item.lo, item.hi = 0, 360
			end
			if item.raw then
				item.value = valueOf(letter, item.raw, item.value)
			end
			table.insert(form.items, item)
			if first.key == "card" or first.key == "tabs" then
				table.insert(open, { dent = dent, item = item })
			end
		end
	end
	if not head then
		return nil, "The form is empty"
	end
	return form
end

return FormFile
