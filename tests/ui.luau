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

		local close = window:modal({ title = "Sure?", text = "Text", build = function(group)
			group:input("Name")
		end })
		check(#window._popups == 1, "modal opens")
		close()
		close()
		check(#window._popups == 0, "modal closes once")
		window:notify({ title = "Hi", text = "There", level = "success", duration = 0.1 })()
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
