-- The parts that need no engine. Run with: luau tests/pure.luau
local Path = require("../src/Path")
local Icons = require("../src/Icons")
local Highlight = require("../src/Highlight")
local FormFile = require("../src/FormFile")

local checks = 0
local function check(ok, message)
	checks += 1
	if not ok then
		error(message, 2)
	end
end
local function near(a, b)
	return math.abs(a - b) < 1e-3
end

for name, data in Icons do
	local base, sign = string.match(data, "^@(.+)%+(%a+)$")
	local strokes = if base then Path.join(Path.parse(Icons[base]) or {}, sign) else Path.parse(data)
	check(strokes and #strokes > 0, `icon {name} has no strokes`)
	for _, stroke in strokes do
		check(#stroke <= 50, `icon {name} has too many points for Path2D`)
		for _, node in stroke do
			for _, value in { node.x, node.y } do
				check(value > -1 and value < 25, `icon {name} leaves its box: {value}`)
			end
			for _, value in { node.lx, node.ly, node.rx, node.ry } do
				check(value == value and math.abs(value) < 40, `icon {name} has a bad curve`)
			end
		end
	end
end

local strokes = Path.parse("m1 2h3v-1l-.5.5zM5 5a2 2 0 1110 0")
check(strokes and #strokes == 2, "two strokes")
check(near(strokes[1][2].x, 4) and near(strokes[1][2].y, 2), "relative h")
check(near(strokes[1][4].x, 3.5) and near(strokes[1][4].y, 1.5), "numbers without spaces")
check(near(strokes[1][5].x, 1) and near(strokes[1][5].y, 2), "z returns to the start")
check(near(strokes[2][#strokes[2]].x, 15), "arc flags without spaces")
for _, bad in { "M", "M 1", "1 2", "M1 1 X", "M1 1 L 2", "M0 0Z5" } do
	check(Path.parse(bad) == nil, `"{bad}" should not parse`)
end
local arc = Path.arc(0.5, 0, 90)
check(near(arc[1].x, 1) and near(arc[#arc].y, 1), "arc ends")
check(#Path.line({ 0, 1, 0 }) == 3, "line points")

local function plain(rich)
	return (string.gsub(string.gsub(string.gsub(string.gsub(rich, "<[^>]*>", ""), "&lt;", "<"), "&gt;", ">"), "&amp;", "&"))
end
local fake = setmetatable({}, { __index = function()
	return { ToHex = function()
		return "ffffff"
	end }
end })
for _, source in { "", "local a = 1 < 2 -- x & y", 'print("<b>")', "a = [[x\ny]] .. `q`", "--[[ open\nclosed ]] b[1] = -2", '"open', "\n\n  é" } do
	check(plain(Highlight(source, fake :: any)) == source, `highlighting changed: {source}`)
end
local file = assert(FormFile.parse('megui form 1\nform size=300,200 mask=star\nstepper guests max=8 value=3\ncarousel cards items="star | One | Text\\nheart | Two | Text" value=1\nbutton go does="call Buy" cut=round\nwheel\n'))
check(#file.items == 4 and file.items[1].kind == "number" and file.items[1].wanted == "stepper" and file.items[1].name == "guests" and file.items[1].value == 3, "a stepper is a number field")
check(file.items[2].kind == "combo" and file.items[2].items == "One\nTwo" and file.items[2].value == 1, "cards are a list")
check(file.items[3].does == "call Buy" and file.items[3].wanted == nil and file.items[4].name == "wheel", "others stay")
check(FormFile.parse("megui form 1\nnonsense a") == nil, "nonsense is refused")
print(`{checks} checks, 0 failed`)
