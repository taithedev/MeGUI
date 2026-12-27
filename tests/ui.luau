--!nonstrict
-- Drives every control. In Studio, run in the command bar:
--   require(game.ReplicatedStorage.MeGUITests)()
return function(modulePath: ModuleScript?)
	local MeGUI = require(modulePath or script.Parent:FindFirstChild("MeGUI"))
	local checks, failures = 0, {}
	local function check(ok, message)
		checks += 1
		if not ok then
			table.insert(failures, message)
		end
	end

	local gui = Instance.new("ScreenGui")
	gui.Name = "MeGUITests"
	gui.Parent = game:GetService("CoreGui"):FindFirstChild("MeGUITests") or game:GetService("StarterGui")
	local screen = Instance.new("Frame")
	screen.Size = UDim2.fromOffset(1200, 800)
	screen.Parent = gui

	local function build()
		return MeGUI.window({ title = "Test", parent = screen, subtitle = "Sub", footer = "Foot", profile = { name = "A" } })
	end
	local ok, message = xpcall(function()
		local window = build()
		check(window.isOpen, "opens")
		local page = window:page("One", "home")
		local fired = 0
		local function count()
			fired += 1
		end
		local card = page:card("Card", "star", { toggle = true })

		local toggle = card:toggle("Toggle", { changed = count })
		check(toggle.value == false, "toggle starts off")
		toggle:set(true)
		toggle:set(true)
		check(fired == 1, "changed runs once per change")
		toggle:set(false, true)
		check(fired == 1, "silent")
		card:toggle("Late", { value = true, description = "More" }):settings(function() end):tooltip("Tip")

		local slider = card:slider("Slider", { min = 0, max = 1, step = 0.1, value = 0.3 })
		check(slider.value == 0.3, "slider value")
		check(slider:set(9).value == 1 and slider:set(-9).value == 0, "slider clamps")
		check(slider:set(0.34).value == 0.3, "slider snaps")
		check(slider:set(0 / 0).value == 0, "slider takes no NaN")
		local range = card:range("Range", { max = 10, step = 1, value = { 8, 2 } })
		check(range.value[1] == 2 and range.value[2] == 8, "range sorts")
		check(card:number("Number", { max = 5, value = 20 }).value == 5, "number clamps")

		local dropdown = card:dropdown("Dropdown", { items = { "A", "B" }, value = "Z" })
		check(dropdown.value == "A", "dropdown falls back")
		dropdown:set("B"):setItems({ "B", "C" })
		check(dropdown.value == "B", "dropdown keeps its value")
		dropdown:setItems({ "C" })
		check(dropdown.value == "C", "dropdown leaves a removed value")
		local multi = card:multiDropdown("Multi", { items = { "A", "B" }, value = { "B", "Q" } })
		check(multi.value.B and not multi.value.A and not multi.value.Q, "multi value")
		check(card:radio("Radio", { items = { "X", "Y" }, value = "Y" }).value == "Y", "radio")
		check(card:checkbox("Checkbox", { value = true }).value, "checkbox")
		check(card:input("Input", { maxLength = 3, value = "héllo" }).value == "hél", "input limit counts characters")
		card:keybind("Key", { value = Enum.KeyCode.G })
		card:color("Color", { value = Color3.fromRGB(10, 20, 30) })

		local other = page:card("Other", nil, { full = true })
		local row = other:row()
		row:button("Go", { style = "accent", icon = "play" })
		row:button("Stop", { style = "danger" }):setEnabled(false)
		other:text("Some <text>")
		other:heading("Heading")
		other:separator()
		other:badge("Badge", { value = "New", level = "success" }):set("Old", "error")
		check(other:progress("Progress", { value = 4 }).value == 1, "progress clamps")
		other:stat("Stat", { value = "1", change = "+1", history = { 1, 2, 3 } }):set({ value = "2" })
		local line = other:lineChart("Line", { value = {} })
		for i = 1, 90 do
			line:push(i, 70)
		end
		check(#line.value == 70 and line.value[70] == 90, "line keeps the newest")
		line:set({ 5, 5, 5 })
		other:barChart("Bars", { labels = { "a", "b" }, value = { 1, 2 } }):set({ 3 })
		other:gauge("Gauge", { value = 0.5 }):set(0)
		other:table("Table", { columns = { "A", "B" }, rows = { { "x", 1 }, { { text = "y", level = "error" }, 2 } } }):set({})
		local log = other:log("Log", { limit = 5 })
		for i = 1, 12 do
			log:add("info", `line {i}`)
		end
		log:clear():add("error", "bad")
		other:code("Code", { value = "local a = 1\nprint(a)" })
		other:image("")
		check(other:custom(20):IsA("Frame"), "custom")

		-- more controls
		local more = page:card("More")
		check(more:tile("Tile", { icon = "bell", description = "Hint", value = true }).value, "tile")
		local chips = more:chips("Chips", { items = { "A", "B" }, value = { "B", "Q" } })
		check(chips.value.B and not chips.value.Q, "chips value")
		chips:set({ A = true })
		check(chips.value.A and not chips.value.B, "chips set")
		check(more:rating("Rating", { max = 5, value = 9 }).value == 5, "rating clamps")
		local knob = more:knob("Knob", { min = 0, max = 10, step = 0.5, value = 3.3 })
		check(knob.value == 3.5 and knob:set(99).value == 10, "knob snaps and clamps")
		local date = more:date("Date", { value = "2024-02-31" })
		check(date.value == "2024-02-29", "a date stays in its month")
		check(date:set("junk").value == "2024-02-29", "a bad date changes nothing")
		check(more:textArea("Area", { value = "a\nb", maxLength = 2 }).value == "a\n", "text area limit")
		local list = more:listBox("List", { items = { "A", "B" }, value = "B", icon = "file" })
		check(list.value == "B" and list:setItems({ "C" }).value == nil, "list")
		check(more:iconPicker("Icon", { value = "nothing" }).value == "", "icon picker takes only icons")
		check(more:iconPicker("Icon 2", { value = "home" }).value == "home", "icon picker")
		check(#more:donut("Donut", { items = { { "A", 1 }, { "B", 3 }, { "C", 0 } } }).value == 3, "donut")
		more:spinner("Working")
		more:markdown("# Title\n**bold** and *italic* and `code <b>`\n- item"):setText("*x*")
		more:input("Password", { password = true, value = "abc" })
		more:input("", { readOnly = true, value = "abc" })
		check(more:dropdown("None", { items = { "A" }, optional = true }).value == nil, "an optional dropdown can be empty")

		-- parts of pages
		local parts = page:card("Parts")
		local hidden = nil
		local alert = parts:alert("Careful", { text = "Text", level = "warning", closable = true, changed = function(value)
			hidden = value
		end })
		alert:setText("Other")
		check(alert.frame.Visible and hidden == nil, "alert")
		parts:person("Ada Lovelace", { detail = "Engineer", presence = "online" })
		parts:person("Zoë")
		check(#parts:avatars("Team", { names = { "Ada", "Grace", "Alan" }, most = 2 }).frame:GetChildren() == 3, "avatars show how many are left")
		local steps = parts:steps("Steps", { items = { "One", "Two", "Three" }, value = 9 })
		check(steps.value == 4 and steps:set(2).value == 2, "steps")
		local went = nil
		parts:breadcrumbs("Path", { items = { "Home", "Here" }, activated = function(item)
			went = item
		end }).activated:fire("Home")
		check(went == "Home", "breadcrumbs")
		local pages = parts:pages("Pages", { count = 20, value = 50 })
		check(pages.value == 20 and pages:set(7).value == 7, "pages")
		check(#parts:keyCaps("Ctrl+K", { text = "Find" }).frame:GetDescendants() > 4, "key caps")
		for _, kind in { "text", "block", "person" } do
			parts:skeleton({ kind = kind })
		end
		parts:empty("Nothing", { text = "Later", icon = "inbox" })
		local fold = parts:fold("More", { icon = "layers" })
		local inFold = fold:toggle("In a fold")
		check(not fold.list.Visible and fold.open:set(true).value and fold.list.Visible and inFold:_active(), "fold")
		check(parts:opacity("Opacity", { value = 0.5 }).value == 0.5, "opacity slider")
		check(parts:backgroundPicker("Background", { value = "galaxy" }).value == "galaxy" and #MeGUI.effects == 121, "backgrounds")
		window:setOpacity(0.5)
		check(window._main.Parent.GroupTransparency == 0.5 and window.frame.BackgroundTransparency >= 0.5, "a window one can see through")
		window:setOpacity(1)
		check(window._main.Parent == window.frame and math.abs(window.frame.BackgroundTransparency - window.theme.windowT) < 1e-6, "and back")

		-- forms
		local text = [[
megui form 1
form title="My form" size=400,300 theme=violet
tabs pages at=0,0 size=400,240 items="One\nTwo" anchor=left,top,right,bottom
  card box at=0,0 size=300,180 text=Box icon=user
    input name at=0,0 size=272,0 text=Name value=Ann anchor=left,right,top
    combo color at=0,70 size=272,0 text=Color items="Red\nBlue" value=1
  slider volume at=0,4 size=400,0 page=1 text=Volume value=70 anchor=left,top,right
progress done at=0,250 size=200,0 text=Done min=0 max=50 value=25
button save at=300,260 size=100,34 text=Save style=accent anchor=right,bottom
]]
		local form = MeGUI.form(text, { parent = screen })
		local pressed, volume = 0, nil
		form:on("save", function()
			pressed += 1
		end)
		form:on("volume", function(value)
			volume = value
		end)
		form:control("save").activated:fire()
		form:control("volume"):set(30)
		check(pressed == 1 and volume == 30, "form events")
		form:set("volume", 40)
		check(volume == 30 and form:get("volume") == 40, "form:set runs no events")
		check(form:get("name") == "Ann" and form:get("color") == "Blue" and form:get("pages") == "One", "form values")
		form:set("pages", "Two"):set("done", 50):setText("save", "OK"):setVisible("name", false):setEnabled("box", false)
		check(form:get("pages") == "Two" and form:get("done") == 50 and form:control("done").value == 1, "form set")
		check(not form:control("name"):_active(), "a disabled card turns its controls off")
		check(form:values().color == "Blue" and form:values().save == nil, "form:values")
		check(not pcall(form.get, form, "nothing"), "an unknown name is an error")
		local bad, problem = pcall(MeGUI.form, "megui form 1\nbottun a")
		check(not bad and string.find(problem, "Line 2") ~= nil, "a bad form says where")
		form:close():open()
		form.window:destroy()
		local styled = MeGUI.form([[
megui form 1
form title=Look size=400,560 background=galaxy opacity=60 accent=#FF8800 fill=#102030 edge=#FFFFFF80 radius=20 line=2 color=#EEEEEE font=15
button a at=0,0 size=100,34 text=A opacity=40 fill=#204060 radius=4 line=3 shadow=50 glow=30 motion=up delay=0.1
slider s at=0,40 size=200,0 text=S color=#FF0000 accent=#00FF00 fill=#222222 edge=#FFFFFF font=18 motion=zoom effect=pulse locked=true
card c at=0,100 size=200,120 text=C fill=#333333 color=#ABCDEF
  label l at=0,0 size=100,0 text=L
tabs t at=210,100 size=180,120 items="A\nB" accent=#123456 value=1
alert al at=0,230 size=300,0 text=Hi hint=There style=Warning
avatar av at=0,290 size=220,0 text="Ada Lovelace" hint=Engineer style=Online
steps st at=0,330 size=320,0 items="A\nB\nC" value=1
crumbs cr at=0,390 size=280,0 items="Home\nHere"
pages pg at=0,420 size=280,0 max=9 value=4
keys ke at=0,455 size=180,0 text=Find hint=Ctrl+K
skeleton sk at=200,455 size=100,40 style=Round
empty em at=0,490 size=200,60 text=None icon=inbox
effect ef at=210,490 size=100,60 value=ocean
]], { parent = screen })
		task.wait(1)
		check(styled:get("st") == 2 and styled:get("pg") == 4 and styled:get("ef") == "ocean", "the new kinds of a form")
		check(styled.window._seen == 0.6 and styled.window.theme.accent:ToHex() == "ff8800", "the look of a form")
		check(math.abs(styled._entries.a.frame.GroupTransparency - 0.6) < 0.01, "the opacity of a control, after it came in")
		check(styled:control("s").window.theme.accent:ToHex() == "00ff00" and styled:control("l").window.theme.text:ToHex() == "abcdef", "colors of one control")
		check(styled:control("l").window.theme.card ~= styled._entries.c.group.window.theme.text and styled._entries.c.frame.BackgroundColor3:ToHex() == "333333", "the surface of a card")
		styled:setOpacity("s", 0.5):setOpacity("pg", 0.3):set("ef", "fire"):set("st", 3)
		check(styled:get("ef") == "fire" and styled:control("pg"):_active(), "changes")
		styled.window:setTheme("nord")
		local names, source = string.split("glow edge shine pulse ripple breathe neon rainbow chase rings sparkle orbit dash corners scan embers bubbles electric spotlight burst", " "), "megui form 1\nform title=Effects size=500,900\n"
		local motions = { "drop", "bounce", "elastic", "shrink", "rise", "glide" }
		for i, name in names do
			source ..= `button {name} at={i % 2 * 200},{i * 40} size=150,34 text={name} effect={name} {if motions[i] then "motion=" .. motions[i] else ""}\n`
		end
		local noticed = MeGUI.form(source, { parent = screen })
		task.wait(1)
		for i, name in names do
			local frame = noticed._entries[name].frame
			check(name == "glow" or #frame.ItemEffect:GetChildren() > 0, `the effect {name}`)
			check(not motions[i] or (frame.GroupTransparency < 0.01 and frame.Position.X.Offset == i % 2 * 200 and frame.Position.Y.Offset == i * 40), `{name} came to its place`)
		end
		noticed.window:destroy()
		styled.window:destroy()
		check(page:card("Form"):form(text):get("volume") == 70, "a form in a card")

		local tabs = window:page("Two", "settings")
		local first = tabs:tab("First")
		first:card("In tab"):toggle("Toggle")
		tabs:tab("Second"):text("Hi")
		check(not pcall(function()
			tabs:card("No")
		end), "a page with tabs takes no cards")
		window:showPage("Two")
		tabs:showTab("Second")
		tabs:badge("3", "warning")
		check(window.currentPage == tabs and tabs.current.name == "Second", "pages and tabs")
		window:showPage("One")

		-- filter
		window._query = "slider"
		window:_refresh()
		check(slider.frame.Visible and not toggle.frame.Visible and not other.frame.Visible, "search hides the rest")
		window._query = ""
		window:_refresh()
		check(toggle.frame.Visible and other.frame.Visible, "search clears")
		toggle:setVisible(false)
		check(not toggle.frame.Visible, "setVisible")

		-- saving
		card.enabled:set(false)
		check(not slider:_active(), "a card that is off turns its controls off")
		toggle:set(true)
		slider:set(0.7)
		local data = window:save()
		check(pcall(function()
			return game:GetService("HttpService"):JSONEncode(data)
		end), "saved data is plain")
		check(data["One/Card/Slider"] == 0.7 and data["One/Card/Color"] == "#0a141e" and data["One/Card/Key"] == "KeyCode.G", "saved values")
		local copy = game:GetService("HttpService"):JSONDecode(game:GetService("HttpService"):JSONEncode(data))
		window:load({ ["One/Card/Slider"] = "junk", ["One/Card/Key"] = 5, ["One/Card/Color"] = "junk", ["One/Card/Range"] = false })
		check(slider.value == 0 and range.value[1] == 0, "bad saved data is safe")

		local second = build()
		second:load(copy)
		local later = second:page("One"):card("Card")
		check(later:slider("Slider", { max = 1, step = 0.1 }).value == 0.7, "load works before the control exists")
		check(later:color("Color").value == Color3.fromRGB(10, 20, 30), "color loads")
		check(later:keybind("Key").value == Enum.KeyCode.G, "key loads")
		check(second:save()["One/Card/Toggle"] == true, "values without a control are kept")
		second:destroy()

		for _, name in MeGUI.themes do
			window:setTheme(name)
		end
		window:setAccent(Color3.new(1, 1, 0))
		for _, name in MeGUI.effects do
			window:setEffect(name)
			window:setBackground(name)
		end
		check(not pcall(window.setTheme, window, "nope"), "an unknown theme is an error")

		window:setTheme("ocean")
		page:card("Look", "palette"):look()
		check(next(window:look()) == nil and window:save()["MeGUI.look"] == nil, "no look at first")
		window:setLook({ theme = "nord", accent = "FF8800", window = "zz", card = 5 })
		check(window:look().theme == "nord" and window:look().accent == "FF8800" and window:look().window == nil, "a look keeps what makes sense")
		window:setTheme("violet")
		check(window.theme.accent:ToHex():upper() == "FF8800", "the choice of the player stays on top")
		local saved = window:save()
		window:setLook(nil)
		check(next(window:look()) == nil, "the look is back")
		window:load(saved)
		check(window:look().theme == "nord", "a look is saved")
		window:setLook({ card = "FFFFFF" })
		check(window.theme.text.R < 0.5, "text stays readable")
		window:setLook(nil)

		local close = window:modal({ title = "Sure?", text = "Text", build = function(group)
			group:input("Name")
		end })
		check(#window._popups == 1, "modal opens")
		close()
		close()
		check(#window._popups == 0, "modal closes once")
		window:notify({ title = "Hi", text = "There", level = "success", duration = 0.1 })()
		check(#window:_icon(screen, "star+check", 16, "text"):GetChildren() > 1, "an icon with a sign")
		for _, name in MeGUI.icons() do
			window:_icon(screen, name, 16, "text")
		end

		for _, size in { Vector2.new(1200, 800), Vector2.new(360, 640), Vector2.new(640, 340) } do
			screen.Size = UDim2.fromOffset(size.X, size.Y)
			task.wait()
			window:_layout()
			local frame = window.frame
			check(frame.AbsoluteSize.X <= size.X and frame.AbsoluteSize.Y <= size.Y, `fits in {size}`)
		end
		window:setOpen(false)
		check(not window.frame.Visible, "closes")
		window:setOpen(true)
		window:destroy()
		check(#screen:GetChildren() == 0 or screen:FindFirstChild("MeGUI") == nil, "destroy removes everything")
	end, debug.traceback)
	gui:Destroy()
	if not ok then
		table.insert(failures, message)
	end
	local result = `{checks} checks, {#failures} failed`
	print(result)
	for _, failure in failures do
		warn(failure)
	end
	return #failures == 0, result, failures
end
