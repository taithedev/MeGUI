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
check(ui.version == "1.14.0", "version")
check(#ui.themes() == 316 and #ui.icons() >= 200, "names")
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

-- charts, nodes, curves, the timeline, commands and undo
local d = { on = false, x = 5, y = 6, chosen = { [2] = true }, view = {}, points = { { 0, 0 }, { 1, 1 } }, v = { 1, 2, 3 }, time = 1, from = 1, to = 3, key = 2, city = "Rome", ran = 0 }
local under
local function tools()
  ui.undo_keys()
  d.on = ui.toggle("On", d.on)
  under = ui.item("under", 0, 1)
  ui.chart("c", 120, { no_legend = true }, function() ui.axis_x("Day"); ui.axis_y(); ui.series("area", "A", { 1, 4, 2 }); ui.series("scatter", "B", { 3, 1 }, { 0, 2 }, 0xFF0000FF) end)
  ui.donut("d", { { "X", 1 }, { "Y", 2 } }, 100)
  ui.rings("r", { { "A", 1.2 }, { "B", 0.5 } }, 100)
  local kinds = { A = true, C = true }
  check(not ui.chips("Chips", kinds, { "A", "B", "C" }) and kinds.A and not kinds.B and kinds.C, "chips")
  check(ui.tile("Wi-Fi", true, "wifi", "Home") == true and ui.rating("Stars", 3) == 3 and ui.icon_picker("Icon", "home") == "home", "tile, rating and icon")
  check(ui.tab_bar("bar", 2, { "Home", "You" }, { "home", "user" }) == 2, "tab bar")
  ui.heatmap("h", { { 0, 1 }, { 2, 3 } }, 40)
  ui.table("t2", { "A", "B" }, function() for i = 1, 3 do ui.multi_select("t2", ui.table_row(d.chosen[i]), i, d.chosen, 3); ui.cell("x"); ui.cell_control(function() check(ui.knob("##k", 0.1, 0, 1) == 0.1, "knob") end) end end)
  local from = ui.nodes("n", 200, function()
    local gone
    d.x, d.y, gone = ui.node(1, "One", "cube", d.x, d.y, 150, function() ui.node_output(10, "Out") end)
    check(not gone and not ui.node_link(1, 10, 20) and not ui.node_selected(1), "node")
  end)
  check(from == nil, "nothing connected")
  ui.canvas("v", 100, d.view, function() ui.canvas_item(10, 10, 80); ui.text("x"); ui.canvas_point(1, 1); ui.canvas_mouse() end)
  check(not ui.curve("Curve", d.points, 80), "curve")
  d.time = ui.timeline("tl", d.time, 10, 100, function() ui.track("T"); d.from, d.to = ui.clip("C", d.from, d.to); d.key = ui.track_key("k", d.key) end)
  ui.vector("V", d.v); ui.slider_vertical("S", 0.5, 0, 1, 100)
  local y, m, day = ui.date("D", 2026, 12, 31); check(y == 2026 and m == 12 and day == 31, "date")
  d.city = ui.input_suggest("City", d.city, { "Rome", "Oslo" })
  check(ui.markdown("# Hi\n[a](b)") == nil, "no link clicked")
  ui.theme_editor() ui.look() ui.look_button("theme", "colors")
  check(ui.look_apply("megui-look 1\ntheme nord") and ui.look_text():find("theme nord", 1, true), "a look as text") ui.look_reset() check(ui.look_text() == "", "the look is back")
end
run(5, tools)
click(under.x + under.w - 15, under.y - 24, tools)
check(d.on and ui.can_undo() and ui.undo(), "undo has a step")
run(1, tools)
check(not d.on and ui.can_redo(), "undo reaches the control")
check(d.x == 5 and d.y == 6 and d.chosen[2] and not d.chosen[1] and d.view.zoom == 1 and d.time == 1 and d.from == 1 and d.to == 3 and d.key == 2 and d.v[3] == 3 and d.city == "Rome", "nothing changes on its own")
check(math.abs(ui.curve_at(d.points, 0.5) - 0.5) < 0.01, "curve_at")
local function commands() t.frame(function() ui.palette(function() if ui.command("Alpha") then d.ran = d.ran + 1 end; if ui.command("Beta") then d.ran = d.ran + 10 end end); check(ui.inspector(), "inspector") end) end
ui.open_palette()
for _ = 1, 3 do commands() end
for c in ("bet"):gmatch(".") do t.char(c:byte()) end
commands(); t.key(257, true)
for _ = 1, 3 do commands() end
t.key(257, false)
check(d.ran == 10, "command palette")

-- mistakes are Lua errors, and the UI keeps working
local ok, err = pcall(frame, function() ui.card("C", function() ui.row(2, function() error("on purpose") end) end) end)
check(not ok and tostring(err):find("on purpose"), "errors pass through")
for name, bad in pairs {
  ["missing label"] = function() ui.toggle() end,
  ["not a function"] = function() ui.card("C", "icon") end,
  ["bad level"] = function() ui.notify("loud", "x") end,
  ["bad items"] = function() ui.combo("c", 1, { {} }) end,
  ["bad rows"] = function() ui.heatmap("h", { { 1, 2 }, { 3 } }) end,
  ["bad parts"] = function() ui.donut("d", { X = 1, "Y" }) end,
  ["bad points"] = function() ui.curve("c", { 1, 2 }) end,
  ["no view"] = function() ui.canvas("c", 100, function() end) end,
  ["bad number"] = function() ui.slider("s", "x", 0, 1) end,
} do check(not pcall(frame, bad), name) end
for _, name in ipairs { "content", "header", "row", "columns", "disabled", "id" } do pcall(frame, function() ui[name]("1") end) end
run(3, build)
check(select(2, ui.stats()) > 100, "still draws after errors")
collectgarbage(); collectgarbage()
-- styles, glass and sound
local file = os.tmpname()
frame(function()
  ui.theme_color("accent", 0x112233FF); ui.theme_metric("glass_light", 45)
  local before = ui.theme_metric("button_radius")
  ui.styled({ accent = 0xFF8800FF, button_radius = 3 }, function()
    check(ui.theme_color("accent") == 0xFF8800FF and ui.theme_metric("button_radius") == 3, "own style")
    ui.button("Styled", "glass")
  end)
  check(ui.theme_color("accent") == 0x112233FF and ui.theme_metric("button_radius") == before, "style is taken back")
  check(not pcall(ui.styled, { accent = 1, nonsense = 2 }, function() end) and ui.theme_color("accent") == 0x112233FF, "unknown style")
  check(not pcall(ui.styled, { accent = 1 }, function() error("x") end) and ui.theme_color("accent") == 0x112233FF, "style after an error")
  check(ui.theme_add("mine") and ui.theme_save(file) and ui.theme("liquid") and ui.theme_metric("liquid") == 1 and ui.theme_load(file) and ui.theme_color("accent") == 0x112233FF, "theme file")
  ui.corners(12, 0, 12, 0)
  ui.glass("bar", 48, function() ui.button("In glass") end)
  ui.glass("sheet", function() ui.text("Text") end)
  ui.draw_glass(10, 10, 80, 40, 20, 0xFFFFFF20); ui.draw_glass_pair({ 10, 10, 40, 40 }, { 55, 10, 40, 40 }, 20, 16, 0); ui.draw_rim(10, 10, 80, 40, 20)
  local samples = {}
  for i = 1, 4800 do samples[i] = 0.5 end
  ui.ui_sounds(1); ui.ui_sound("click", "pop"); ui.ui_sound("click"); ui.sound_volume(1)
  check(ui.play("no such sound") == nil and ui.create_sound("mine", samples) and ui.create_tone("beep", "triangle", 440, 880, 0.1) and not ui.load_sound("bad", "no such file"), "making sounds")
  local voice = ui.play_loop("mine")
  check(voice and ui.is_playing(voice), "playing")
  ui.set_sound(voice, 0.5); ui.stop_sound()
  check(#ui.sound_spectrum(16) == 16 and select("#", ui.sound_level()) == 2, "spectrum and level")
  ui.visualizer("v")
end)
os.remove(file)

-- forms
local form, events = ui.Form.parse("t", "megui form 1\nform title=T size=300,200\ntoggle on at=0,0 size=300,0 text=On\ninput name at=0,40 size=300,0 value=Ada\ncombo pick at=0,110 size=300,0 items=\"x\\ny\" value=1\nrange span at=0,150 size=300,0 value=20,80\n"), {}
check(form:controls()[1] == "on" and form:gives("on") == "switch" and form:gives("nobody") == "", "controls of a form")
local function draw_form() form:show(); for _, e in ipairs(form:events()) do events[#events + 1] = e end end
run(30, draw_form)
local fx, fy, fw, fh = form:rect("on")
click(fx + fw - 12, fy + fh / 2, draw_form)
check(#events == 1 and events[1] == "on" and form:on("on") and form:event("on"), "form event")
check(form:text("name") == "Ada" and form:text("pick") == "y" and form:number("pick") == 1 and form:number("span", 1) == 80, "form values")
check(form:set("pick", "x") and form:set("on", false) and form:set("name", "Eve") and not form:set("no", 1), "setting form values")
check(not form:on("on") and form:number("pick") == 0 and form:text("name") == "Eve" and form:rect("no") == nil, "form values that were set")
check(form:enable("on", false) and form:set_property("on", "text", "Off") and not form:set_property("on", "nothing", 1), "form properties")
check(form:property("on", "enabled") == "false" and form:title() == "T" and form:size() >= 300 and form:source():find("text=Off", 1, true), "form file")
t.frame(function() form:designer() end)
local fine, why = pcall(ui.Form.parse, "bad", "nothing"); check(not fine and why:find("Line 1"), "a wrong form says why")
check(not pcall(form.text, "on"), "a dot in place of a colon")

local heard, at = {}, nil
local function switch()
  local e = ui.ui_event(); if e then heard[e] = true end
  local r = ui.item("a", 0, 10); at = { r.x + 20, r.y + r.h + 20 }
  heard.v = ui.toggle("Toggle sound", heard.v or false)
end
run(30, switch); click(at[1], at[2], switch); frame(switch)
check(heard.v and heard.on, "events for your own audio engine")

-- parts of pages
local p = { open = true, fold = false, step = 1, page = 3, see = 0.5, back = "galaxy", inside = 0 }
local function parts()
  p.open = ui.alert("Careful", "Text", "warning", p.open); ui.alert("Saved")
  local r = ui.item("at", 0, 1); p.at = { r.x + 60, r.y + 26 }
  p.fold = ui.fold("More", "layers", p.fold, function() p.inside = p.inside + 1; ui.text("inside") end)
  p.clicked = p.clicked or ui.avatar("Ada Lovelace", 0, "online") or ui.avatars("team", { "Ada", "Grace", "Alan" }, 30, 2) or ui.breadcrumbs("b", { "Home", "Here" })
  ui.person("Ada", "Host", "away"); p.step = ui.steps("s", p.step, { "One", "Two", "Three" }); p.page = ui.pages("p", p.page, 20)
  ui.key_caps("Ctrl+K", "Find"); ui.skeleton("person"); ui.empty("inbox", "Nothing", "Later")
  p.see = ui.opacity("Opacity", p.see); p.back = ui.background_picker("Background", p.back)
end
run(30, parts); click(p.at[1], p.at[2], parts); run(30, parts)
check(p.fold and p.inside > 0, "fold opens")
check(p.open and p.step == 1 and p.page == 3 and p.see == 0.5 and p.back == "galaxy" and not p.clicked, "parts change nothing by themselves")
check(#ui.backgrounds() == 182 and ui.background_group("ocean") == "Nature" and ui.background_group("nope") == "", "backgrounds")

-- working together
local a, b = ui.Form.parse("a", "megui form 1\nform title=T size=300,200\nbutton a at=0,0 size=100,30 text=A\n"), ui.Form.parse("b", "megui form 1\nform title=Mine\n")
local function wait_until(ok) local stop = os.clock() + 8; repeat t.frame(function() end); if ok() then return true end until os.clock() > stop return false end
check(a:set_opacity(0.6) and a:property("", "opacity") == "60" and a:set_property("a", "opacity", 40) and a:property("a", "opacity") == "40", "opacity")
check(not b:join("nonsense", "Grace") and a:sharing() == "off" and #a:members() == 0, "no invitation")
check(b:join(a:host("Ada", 0, true), "Grace") and wait_until(function() return b:sharing() == "joined" and #a:members() == 2 and b:title() == "T" end), "joining")
check(a:sharing() == "hosting" and b:members()[1].name == "Ada" and a:members()[2].name == "Grace", "members")
check(b:set_property("a", "text", "Changed") and wait_until(function() return a:property("a", "text") == "Changed" end), "a change arrives")
a:leave(); check(wait_until(function() return b:sharing() == "off" end) and b:title() == "T", "leaving")
-- the controls of 1.13
local n = { seg = 2, pin = "12", pass = "abc", h = 9, m = 30, y = 2026, mo = 12, d = 24, sx = 0, sy = 0, slot = 2, bands = { 3, 0 }, clicks = 0 }
run(30, function()
  n.seg = ui.segmented("Size", n.seg, { "S", "M", "L" }); n.pin = ui.pin("Code", n.pin, 4, { password = true }); n.pass = ui.password("Password", n.pass)
  n.h, n.m = ui.clock("Time", n.h, n.m); n.y, n.mo, n.d = ui.calendar("Day", n.y, n.mo, n.d); n.sx, n.sy = ui.joystick("Move", n.sx, n.sy)
  n.open = ui.faq("Help", { { "How?", "Like this" }, { "Why?", "Because" } }, n.open); n.slot = ui.slots("Bag", { "sword", "", "heart" }, n.slot, { 1, 0, 5 })
  if ui.equalizer("Sound", { "60", "1k" }, n.bands) or ui.hold("Delete", "trash") or ui.price("Plus", "$4", { "All themes", "-Support" }, "a month", "Choose", "Popular") then n.clicks = n.clicks + 1 end
  ui.bubble("Hello", true, "Nova", "10:02"); ui.countdown("Starts", 3700); ui.ticker("news", "Hello"); ui.activity("log", { "Built | all | now" }, 1); ui.qr("Link", "https://example.com")
  check(ui.stepper("Count", 3, 0, 9) == 3 and ui.like("Like", true, 4) and ui.swatches("Color", 2, { 0xFF0000FF, 0x00FF00FF }) == 2 and ui.compass("Way", 0.1) == 0.1, "new controls")
  local at, plays, action = ui.player("song", "Title", "Artist", 5, 60, true)
  check(at == 5 and plays and action == nil and ui.carousel("Cards", 2, { "star | A | B", "heart | C | D" }) == 2 and ui.wheel("Wheel", 3, { "a", "b", "c" }) == 3, "songs and cards")
  check(ui.model("Body", "gem", 20, "both") == 20 and not ui.code_box("Code", "x = 1") and not ui.microphone_button("Mic", false) and not ui.voice("Ada", "", 0, "orb"), "more of them")
  ui.battery("Power", 40, true); ui.quote("Well said", "Ada"); ui.quote("Alone"); ui.trend("Sales", "12", "-3%", { 1, 3, 2 })
  ui.mask("heart", function() ui.button("Cut") end); ui.mask("star", { round = 20, left = true, bottom = true }, function() ui.button("Cut too") end)
  ui.health("Life", 20); ui.health("Parts", 3, 5, "star", "parts"); ui.radar("Skills", { { "Speed", 3 }, { "Power", 5 }, { "Luck", 2 } }); ui.levels("Level", { 0.2, 0.9 }, 0, "dots"); ui.levels("Now")
end)
check(n.seg == 2 and n.pin == "12" and n.pass == "abc" and n.h == 9 and n.m == 30 and n.d == 24 and n.sx == 0 and n.open == nil and n.slot == 2 and n.bands[1] == 3 and n.clicks == 0, "the new controls change nothing by themselves")
check(ui.password_strength("") == 0 and ui.password_strength("abc") < ui.password_strength("Correct-horse-7-battery"), "password strength")
for _, bad in ipairs({ function() ui.faq("Help", { "no table" }) end, function() ui.faq("Help", { { "no answer" } }) end, function() ui.slots("Bag", { "a", "b" }, nil, { 1 }) end, function() ui.health("Life", 1, 2, "heart", "nope") end }) do check(not pcall(bad), "wrong arguments") end
local function has(all, name) for _, v in ipairs(all) do if v == name or type(v) == "table" and v.name == name then return true end end return false end
check(has(ui.sound_packs(), "arcade") and ui.sound_pack("arcade") and ui.sound_pack("usual") and not ui.sound_pack("nope"), "sound packs")
check(ui.microphone_state() == "off" and ui.microphone_level() == 0 and not ui.microphone_speaking() and #ui.microphone_read(64) == 0 and #ui.microphone_spectrum(8) == 8, "nothing listens")
check(has(ui.bloom_presets(), "neon") and ui.bloom_preset("none") and not ui.bloom_preset("nope") and has(ui.glass_presets(), "ice") and ui.theme_group("violet") ~= "", "presets of light and glass")
check(has(ui.Form.from_code("code", 'local form = ui.Form.parse("form", [[megui form 1\nform title=A size=300,200\nbutton go at=0,0 size=90,34 text=Go\n]])\n'):controls(), "go"), "a form out of its program")
check(#ui.soundtracks() == 43 and has(ui.sounds(), "success") and ui.soundtrack(ui.soundtracks()[1].name, 0.2) and ui.soundtrack(""), "soundtracks")
check(not ui.open_link("file:///nope") and ui.theme_parse("mine", ui.theme_text()) and has(ui.themes(), "mine"), "links and themes")
local whole, block, wholes = nil, nil, 0
for _, p in ipairs(ui.presets()) do if p.whole then wholes = wholes + 1; whole = whole or p.name else block = block or p.name end end
check(#ui.presets() == 200 and wholes == 119 and ui.preset("nope") == nil, "presets")
local pf = ui.Form.parse("preset", ui.preset(whole)); local count = #pf:controls(); local added = pf:insert(ui.preset(block), "", 10, 10)
check(added > 0 and #pf:controls() == count + added and #pf:animations() == 0 and not pf:playing() and not pf:play("nope"), "insert")
local shop = ui.Form.parse("shop", "megui project 1\nproject title=Shop start=home\n==== home\nmegui form 1\nform title=Home size=300,200\nlist l at=0,0 size=100,90 items=a\n==== cart\nmegui form 1\nform title=Cart size=300,200\n")
check(table.concat(shop:pages(), " ") == "home cart" and shop:items("home/l", { "one", ui.Form.line("a|b\nc##d") }) and shop:property("home/l", "items") == "one\na/b c# #d", "pages and items")
check(shop:go("cart") and shop:page() == "cart" and shop:back() and shop:page() == "home" and not shop:go("nope"), "going from page to page")
t.stop()

-- the editor annotations match the module
local lib = arg and arg[1] and io.open(arg[1])
if lib then
  local text, seen = lib:read("*a"), {}
  lib:close()
  for name in text:gmatch("\nfunction ui%.([%w_]+)%(") do seen[name] = true; check(type(ui[name]) == "function", "annotated but missing: " .. name) end
  for name in text:gmatch("\nfunction ui%.Form[%.:]([%w_]+)%(") do seen["Form." .. name] = true; check(type(ui.Form[name]) == "function", "annotated but missing: Form." .. name) end
  for name in pairs(ui.Form) do check(seen["Form." .. name] or name == "__index", "not annotated: Form." .. name) end
  for name, v in pairs(ui) do if type(v) == "function" then check(seen[name], "not annotated: " .. name) end end
end
print(("%d checks, %d failed"):format(checks, failed))
os.exit(failed == 0 and 0 or 1)
