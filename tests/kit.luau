--!nonstrict
-- Opens every preset and every screen of the kit. In Studio: require(game.ReplicatedStorage.MeGUIKitTests)()
return function(MeGUI, Kit, Presets, Code, Server, only)
	MeGUI = MeGUI or require(script.Parent:FindFirstChild("MeGUI"))
	Kit = Kit or require(script.Parent:FindFirstChild("MeGUIKit"))
	Presets = Presets or require(script.Parent:FindFirstChild("MeGUIPresets"))
	Server = Server or require(script.Parent:FindFirstChild("MeGUIKit").Server)
	local checks, failures = 0, {}
	local function check(ok, message)
		checks += 1
		if not ok then
			table.insert(failures, message)
		end
	end
	local function try(name: string, fn: () -> ())
		local ok, problem = xpcall(fn, function(text)
			return debug.traceback(tostring(text))
		end)
		check(ok, `{name}: {problem}`)
	end
	local gui = Instance.new("ScreenGui")
	gui.Parent = game:GetService("StarterGui")
	local screen = Instance.new("Frame")
	screen.Size = UDim2.fromOffset(1200, 800)
	screen.Parent = gui
	local function press(window, name: string)
		for _, control in window:body().controls do
			if control.label == name and control.activated then
				control.activated:fire()
				return
			end
		end
		error("no button " .. name)
	end

	if only ~= "screens" then
		check(#Presets.list() == 200 and #Presets.groups() == 18, "200 presets")
		for i, preset in Presets.list() do
			try(preset.name, function()
				local form = MeGUI.form(preset.text, { parent = screen })
				for name, value in form:values() do
					form:set(name, value)
				end
				form.window:destroy()
				if Code then
					local source, problem = Code(MeGUI, preset.text)
					check(source and string.find(source, "MeGUI.form([=", 1, true), problem or "code")
				end
			end)
			if i % 20 == 0 then
				task.wait()
			end
		end
		check(Presets.get("create an account").name == "Create an account", "small letters")
		check(not pcall(Presets.get, "nothing"), "no such preset")
		if Code then
			check(Code(MeGUI, "nonsense") == nil, "code of nonsense")
			local source = Code(MeGUI, 'megui project 1\nproject title=A\n==== one\nmegui form 1\nform title=A size=200,100\nbutton go at=0,0 size=90,30 text="Go ]=]" goes=two\nslider v at=0,40 size=90,30\n==== two\nmegui form 1\nform title=B size=200,100\nbutton b at=0,0 size=90,30 text=Hi\n')
			check(string.find(source, "local app = MeGUI.project([==[", 1, true) ~= nil, "long brackets")
			check(string.find(source, 'app:on("one/v", function(value)', 1, true) and string.find(source, 'app:on("two/b", function()', 1, true) and not string.find(source, 'on("one/go"', 1, true), "handlers")
		end
	end

	if only ~= "presets" then
		local function with(options)
			options.parent = screen
			return options
		end
		try("menu", function()
			local played = 0
			local menu = Kit.menu(with({ title = "Game", text = "Hello", footer = "1.0", items = { { "Play", icon = "play", activated = function()
				played += 1
			end }, "Quit", { "Options", keep = true } } }))
			menu.buttons.Options.activated:fire()
			check(menu.window.isOpen, "keep leaves the menu open")
			menu.buttons.Play.activated:fire()
			check(played == 1 and not menu.window.isOpen, "menu")
			menu.close()
		end)
		try("shop", function()
			local answer, asked = true, 0
			local shop = Kit.shop(with({ coins = 1000, buy = function(item)
				asked += 1
				task.wait(0.1)
				return answer, "No"
			end, items = { { id = "a", name = "Hat", price = 100, group = "Hats" }, { id = "b", name = "Cake", price = 950, group = "Food", again = true }, { id = "c", name = "Old", price = 1, owned = true } } }))
			local function buy(n)
				return shop.window:body().cards[n].controls
			end
			local function button(n)
				for _, control in buy(n) do
					if control.label == "Buy" then
						return control
					end
				end
				return nil
			end
			button(1).activated:fire()
			button(1).activated:fire()
			task.wait(0.3)
			check(asked == 1, "one press at a time")
			check(not button(1):_active() and not button(2):_active(), "owned and too dear can't be bought")
			shop.setCoins(5000)
			answer = false
			button(2).activated:fire()
			task.wait(0.3)
			check(asked == 2 and button(2):_active(), "a no from the server changes nothing")
			shop.setOwned("c", false)
			check(button(3):_active(), "setOwned")
			shop.close()
		end)
		try("inventory", function()
			local used = 0
			local bag = Kit.inventory(with({ places = 3, items = { { id = 1, name = "Apple", icon = "heart", count = 2 } }, use = function()
				used += 1
			end }))
			check(bag.add({ id = 1, name = "Apple" }) and bag.add({ id = 2, name = "Key", icon = "key" }) and bag.add({ id = 3, name = "Gem" }) and not bag.add({ id = 4, name = "Too much" }), "the bag gets full")
			local slots, use
			for _, control in bag.window:body().controls do
				if control.setItems then
					slots = control
				end
			end
			for _, row in bag.window:body().rows do
				for _, control in row.controls do
					use = if control.label == "Use" then control else use
				end
			end
			slots:set(1)
			for _ = 1, 5 do
				use.activated:fire()
			end
			check(used == 3, `three apples, used {used}`)
			bag.setItems({})
			bag.close()
		end)
		try("settings", function()
			local got = {}
			local settings = Kit.settings(with({ keys = { Map = Enum.KeyCode.M }, changed = function(name, value)
				got[name] = value
			end }))
			settings.load({ ["kit/Music"] = 20 })
			check(got.Music == 20 and settings.values()["kit/Music"] == 20, "settings load")
			settings.close()
		end)
		try("dialogue", function()
			local ended, said = 0, nil
			local talk = Kit.dialogue(with({ name = "Miner", speed = 1000, lines = { "Hi.", { "Help?", answers = { "Yes", "No" } }, "Bye." }, answered = function(line, answer)
				said = answer
				return if line == 2 then 9 else nil
			end, finished = function()
				ended += 1
			end }))
			task.wait(0.3)
			local function answer(name)
				for _, row in talk.window:body().rows do
					for _, control in row.controls do
						if control.label == name and control.frame.Parent then
							control.activated:fire()
							return
						end
					end
				end
				error("no answer " .. name)
			end
			answer("Next")
			task.wait(0.4)
			answer("No")
			check(said == "No" and ended == 1, "dialogue")
		end)
		try("the others", function()
			local board = Kit.leaderboard(with({ rows = { { "A", 5 }, { "B", 1234567 } } }))
			check(board.window ~= nil, "leaderboard")
			board.close()
			local quests = Kit.quests(with({ quests = { { id = "x", name = "Gems", done = 1, of = 5, reward = "Coins" } }, claim = function()
				return true
			end }))
			quests.setDone("x", 5)
			quests.close()
			local hud = Kit.hud(with({ coins = 5 }))
			hud.set("Health", 20)
			hud.setCoins(1000)
			check(hud.window._offset.X < 0 and hud.window._offset.Y < 0, "the bars are in the corner")
			hud.close()
			local daily = Kit.daily(with({ days = { "A", "B" }, claimed = 1, claim = function()
				return true
			end }))
			local function button()
				for _, control in daily.window:body().controls do
					if control.activated then
						return control
					end
				end
				return nil
			end
			check(button():_active(), "a reward is ready")
			press(daily.window, "Take today's reward")
			task.wait(0.1)
			check(not button():_active(), "one a day")
			daily.close()
			local code
			local codes = Kit.codes(with({ redeem = function(value)
				code = value
				return true, "You got a hat"
			end }))
			for _, control in codes.window:body().controls do
				if control.label == "Code" then
					control:set(" summer 26")
				end
			end
			press(codes.window, "Use it")
			task.wait(0.1)
			check(code == "SUMMER26", "codes")
			codes.close()
			local answer
			task.spawn(function()
				answer = Kit.confirm(with({ title = "Sure?", text = "Really", danger = true }))
			end)
			task.wait(0.1)
			check(answer == nil, "confirm waits")
			local done = 0
			Kit.load(with({ steps = { { "One", function()
				done += 1
			end }, { "Two", function()
				error("a step that fails")
			end } } }))
			check(done == 1, "load")
		end)
		try("server", function()
			local clean = Server.clean({ a = 1, b = "x", c = { 1, 2, { 3, { 4 } } }, d = 0 / 0, e = string.rep("x", 5000), [5] = 1, f = true, g = "\255" })
			check(clean.a == 1 and clean.b == "x" and clean.f == true and clean.d == nil and clean.e == nil and clean[5] == nil and clean.g == nil, "clean")
			check(clean.c[2] == 2 and clean.c[3][2] == nil, "not too deep")
			check(Server.clean("text") == nil, "only tables")
			local many = {}
			for i = 1, 400 do
				many["k" .. i] = 1
			end
			check(Server.clean(many) == nil, "not too many")
		end)
	end
	gui:Destroy()
	local result = `{checks} checks, {#failures} failed`
	print(result)
	for i, failure in failures do
		if i <= 12 then
			warn(failure)
		end
	end
	return #failures == 0, result, failures
end
