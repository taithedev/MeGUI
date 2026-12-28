-- The scripts that the plugin makes for the screens of MeGUIKit.
local function source(text: string): string
	return 'local Kit = require(game:GetService("ReplicatedStorage"):WaitForChild("MeGUIKit"))\n\n' .. text
end
return {
	{ name = "Main menu", icon = "gamepad", text = "The first screen, with a button for each thing to do.", source = source([[
Kit.menu({
	title = "My game",
	text = "Welcome back",
	items = {
		{ "Play", icon = "play" },
		{ "Settings", icon = "settings", keep = true, activated = function()
			Kit.settings()
		end },
	},
})
]]) },
	{ name = "Shop", icon = "shopping-cart", text = "Things to buy, in groups, with the coins of the player.", source = source([[
Kit.shop({
	coins = 120,
	items = {
		{ id = "crown", name = "Crown", price = 100, icon = "crown", text = "For the best players", group = "Hats" },
		{ id = "potion", name = "Potion", price = 20, icon = "heart", text = "Gives health", group = "Items", again = true },
	},
	-- Ask your server here, for example with a RemoteFunction. It decides, not this script.
	buy = function(item)
		return false, "Connect this to your server first."
	end,
})
]]) },
	{ name = "Inventory", icon = "box", text = "What a player carries, to use or to drop.", source = source([[
local bag = Kit.inventory({
	items = { { id = "apple", name = "Apple", icon = "heart", count = 3, text = "Gives 10 health" } },
	use = function(item)
		print("Used", item.name)
	end,
	drop = function(item)
		print("Dropped", item.name)
	end,
})
bag.add({ id = "key", name = "Key", icon = "key", text = "Opens a door" })
]]) },
	{ name = "Settings", icon = "settings", text = "Sound, camera, keys and the look.", source = source([[
local settings = Kit.settings({ keys = { Sprint = Enum.KeyCode.LeftShift, Map = Enum.KeyCode.M } })

-- To keep them, run this in a Script in ServerScriptService:
--   require(game.ReplicatedStorage.MeGUIKit.Server).start()
-- and this here:
--   require(game.ReplicatedStorage.MeGUIKit.Client).sync(settings.window)
]]) },
	{ name = "Dialogue", icon = "chat", text = "Somebody talks, and the player answers.", source = source([[
Kit.dialogue({
	name = "Old miner",
	lines = {
		"The mine has been closed for years.",
		{ "Will you look for my lamp?", answers = { "Yes", "No" } },
		"Good luck down there.",
		"Maybe another day, then.",
	},
	answered = function(line, answer)
		if line == 2 then
			return if answer == "Yes" then 3 else 4
		elseif line >= 3 then
			return 100 -- there is no such line, so it ends
		end
		return nil
	end,
})
]]) },
	{ name = "Quests", icon = "flag", text = "What there is to do, and the rewards.", source = source([[
Kit.quests({
	quests = {
		{ id = "gems", name = "Find 5 gems", text = "They are in the cave.", done = 5, of = 5, reward = "50 coins" },
		{ id = "tower", name = "Climb the tower", done = 0, of = 1, reward = "A hat" },
	},
	claim = function(quest)
		return false, "Connect this to your server first."
	end,
})
]]) },
	{ name = "Leaderboard", icon = "crown", text = "The best players and their points.", source = source([[
Kit.leaderboard({ rows = { { "Avery", 1200 }, { "Rowan", 3400 }, { "Sage", 800 } } })
]]) },
	{ name = "Health bars", icon = "heart", text = "Health and coins in a corner, over the game.", source = source([[
local hud = Kit.hud({
	follow = true, -- the bar named Health follows the character
	coins = 0,
	bars = { { "Health", style = "health", icon = "heart" }, { "Energy", style = "energy", icon = "zap" } },
})
hud.setCoins(25)
]]) },
	{ name = "Daily reward", icon = "calendar", text = "Something for each day.", source = source([[
Kit.daily({
	days = { "50 coins", "100 coins", "A hat" },
	claimed = 1,
	claim = function(day)
		return false, "Connect this to your server first."
	end,
})
]]) },
	{ name = "Codes", icon = "gift", text = "A box for gift codes.", source = source([[
Kit.codes({
	redeem = function(code)
		return false, "Connect this to your server first."
	end,
})
]]) },
	{ name = "Question", icon = "help", text = "Asks something and waits for the answer.", source = source([[
if Kit.confirm({ title = "Leave the game?", yes = "Leave", danger = true }) then
	print("Goodbye")
end
]]) },
}
