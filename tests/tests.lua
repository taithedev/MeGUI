-- Headless tests for the Lua layer. The core has its own suite on the cpp branch.
local ui = require "megui"
local failed, checks = 0, 0
local function check(ok, what)
  checks = checks + 1
  if not ok then failed = failed + 1; print("  FAILED " .. what) end
end
local t = ui.test
local function frame(build) t.frame(function() ui.window("W", 500, 560, function() ui.content(build) end) end) end
local function run(n, build) for _ = 1, n do frame(build) end end
local function click(x, y, build)
  t.mouse(x, y); frame(build)
  t.button(0, true); frame(build)
  t.button(0, false); frame(build)
end

t.start()
check(ui.version == "1.3.0", "version")
check(#ui.themes() == 10 and #ui.icons() >= 70, "names")
check(ui.theme("violet") and not ui.theme("nope"), "theme")
check(not pcall(t.start), "only one app at a time")

-- values come back
local s = { on = false, text = "h\195\169llo", page = "home", v = 0.1, i = 3, combo = 2, set = { b = true }, color = { 1, 0, 0, 1 }, ratio = 0.4, tree = "x", lo = 2, hi = 5, num = 4, key = 70 }
local a, b, c
local function build()
  local r = ui.item("a", 0, 10); a = { r.x + 20, r.y + r.h + 20 }
  s.on = ui.toggle("Toggle", s.on)
  r = ui.item("b", 0, 10); b = { r.x + r.w - 20, r.y + r.h + 42 }
  s.text = ui.input("Text", s.text)
  r = ui.item("c", 0, 10); c = { r.x + 20, r.y + r.h + 20 }
  s.page = ui.radio("Other", s.page, "other")
  s.v = ui.slider("V", s.v, 0, 1)
  s.i = ui.slider_int("I", s.i, 0, 9)
  s.combo = ui.combo("Combo", s.combo, { "a", "b" })
  ui.multi_combo("Set", s.set, { "a", "b" })
  ui.color("Color", s.color)
  s.lo, s.hi = ui.range("Range", s.lo, s.hi, 0, 10)
  s.num = ui.number("Number", s.num)
  s.key = ui.keybind("Key", s.key)
  s.ratio = ui.split("split", "side", s.ratio, function() ui.text("l") end, function() ui.text("r") end, 60)
  s.tree = ui.tree("Tree", "", s.tree, "root", function(sel) return (ui.leaf("Leaf", "", sel, "leaf")) end)
  ui.table("t", { "A", "B" }, function(column, descending) check(column == nil and descending == false, "unsorted"); ui.table_row(); ui.cell("1"); ui.cell("ok", "success") end)
  ui.plot_line("p", {}); ui.plot_bars("q", { 1, 2, 3 }); ui.stat("s", "1")
  ui.popup("closed", function() error("a closed popup must not build") end)
end
run(30, build)
check(not s.on and s.text == "h\195\169llo" and s.page == "home" and s.v == 0.1 and s.i == 3 and s.combo == 2, "drawing changes nothing")
check(s.set.b and s.set.a == nil and s.color[2] == 0 and s.ratio > 0.39 and s.ratio < 0.41 and s.tree == "x" and s.lo == 2 and s.hi == 5 and s.num == 4 and s.key == 70, "drawing changes nothing (2)")
check(select(2, ui.stats()) > 100, "something was drawn")
click(a[1], a[2], build); check(s.on == true, "toggle")
click(b[1], b[2], build); t.char(0xFC); t.char(33); run(1, build); check(s.text == "h\195\169llo\195\188!", "typing, got " .. s.text)
click(c[1], c[2], build); check(s.page == "other", "radio")

-- state
local file = os.tmpname()
check(ui.save_state(file), "save")
s.on, s.v, s.text = false, 0.9, ""
check(ui.load_state(file), "load")
run(2, build)
os.remove(file)
check(s.on and math.abs(s.v - 0.1) < 1e-6 and s.text == "h\195\169llo\195\188!", "state comes back")

-- docking, lists and motion
local shown, rows, open, value, target = 0, {}, true, 0, 1
local function docked()
  shown, rows = 0, {}
  ui.bloom(1)
  ui.dock("d", 200, function()
    ui.dock_panel("A", "cube", function() shown = shown + 1 end)
    ui.dock_panel("Behind", "", function() shown = shown + 100 end)
    open = ui.dock_panel("B", "", { side = "left", size = 0.3, open = open }, function() shown = shown + 1 end)
  end)
  ui.list("l", 100, 1000000, 20, function(i) rows[#rows + 1] = i; ui.item(tostring(i), 0, 20) end)
  value = ui.animate("v", target, 0.2, "in_out")
  ui.motion("m", "zoom", function() ui.group(4, 0, 0.9, 0.5, function() ui.text("x") end) end)
  ui.button("Go"); ui.effect("shine"); ui.drag_source("t", 1, "x")
  check(ui.drop_target("t") == nil, "nothing dropped")
  ui.text_effect("Hello", "wave")
  ui.menu("File", function() check(false, "a closed menu must not build") end)
end
run(60, docked)
check(shown == 2 and open, "dock panels, got " .. shown)
check(rows[1] == 1 and #rows > 4 and #rows < 12, "long list, got " .. #rows)
target = 2; run(60, docked); check(value == 2, "animate")
check(ui.keyframes({ 0, 1, 1, 3 }, 0.5, "linear") == 2, "keyframes")
local outside = false
run(5, function() ui.dock("o", 200, function() ui.dock_panel("Side", "", { side = "outside" }, function() outside = true end) end) end)
check(outside, "a separate window falls back to the app without a desktop")
check(ui.register_effect("mine", "x") == true, "register effect")
check(not pcall(frame, function() ui.list("l", 100, 5, 20, function() error("stop") end) end), "errors leave a list")
check(not pcall(frame, function() ui.motion("m", "sideways", function() end) end), "bad motion")

-- mistakes are Lua errors, and the UI keeps working
local ok, err = pcall(frame, function() ui.card("C", function() ui.row(2, function() error("on purpose") end) end) end)
check(not ok and tostring(err):find("on purpose"), "errors pass through")
for name, bad in pairs {
  ["missing label"] = function() ui.toggle() end,
  ["not a function"] = function() ui.card("C", "icon") end,
  ["bad level"] = function() ui.notify("loud", "x") end,
  ["bad items"] = function() ui.combo("c", 1, { {} }) end,
  ["bad number"] = function() ui.slider("s", "x", 0, 1) end,
} do check(not pcall(frame, bad), name) end
for _, name in ipairs { "content", "header", "row", "columns", "disabled", "id" } do pcall(frame, function() ui[name]("1") end) end
run(3, build)
check(select(2, ui.stats()) > 100, "still draws after errors")
collectgarbage(); collectgarbage()
t.stop()

-- the editor annotations match the module
local lib = arg and arg[1] and io.open(arg[1])
if lib then
  local text, seen = lib:read("*a"), {}
  lib:close()
  for name in text:gmatch("\nfunction ui%.([%w_]+)%(") do seen[name] = true; check(type(ui[name]) == "function", "annotated but missing: " .. name) end
  for name, v in pairs(ui) do if type(v) == "function" then check(seen[name], "not annotated: " .. name) end end
end
print(("%d checks, %d failed"):format(checks, failed))
os.exit(failed == 0 and 0 or 1)
