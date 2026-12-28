--!nonstrict
-- Keeps the settings of each player in a data store. For the server only:
--
--   require(game.ReplicatedStorage.MeGUIKit.Server).start()          -- a Script in ServerScriptService
--   require(game.ReplicatedStorage.MeGUIKit.Client).sync(window)     -- a LocalScript, after you made the controls
--
-- A player can send anything, so only small, plain values are kept, and they are never used for something else on the server.
-- In Studio, turn on "Enable Studio Access to API Services" in the game settings to try it.
local Server = {}

local MOST_KEYS, LONGEST, DEEPEST = 300, 2000, 3

-- Returns a clean copy of what a player sent, or nil when it is not settings.
function Server.clean(data)
	if type(data) ~= "table" then
		return nil
	end
	local count = 0
	local function copy(value, depth: number)
		local kind = type(value)
		if kind == "boolean" then
			return value
		elseif kind == "number" then
			return if value == value and math.abs(value) < 1e15 then value else nil
		elseif kind == "string" then
			return if #value <= LONGEST and utf8.len(value) then value else nil
		elseif kind == "table" and depth < DEEPEST then
			local result = {}
			for key, item in value do
				count += 1
				if count > MOST_KEYS * 4 then
					return nil
				end
				if (type(key) == "string" and #key <= 200 and utf8.len(key)) or (type(key) == "number" and key % 1 == 0 and key > 0 and key <= 200) then
					result[key] = copy(item, depth + 1)
				end
			end
			return result
		end
		return nil
	end
	local result, keys = {}, 0
	for key, value in data do
		if type(key) == "string" and #key <= 200 and utf8.len(key) then
			keys += 1
			if keys > MOST_KEYS then
				return nil
			end
			result[key] = copy(value, 1)
		end
	end
	return result
end

-- Options: store (the name of the data store) and every (seconds between two saves of one player, at least 6).
function Server.start(options)
	options = options or {}
	local Players = game:GetService("Players")
	local found, store: any = pcall(function()
		return game:GetService("DataStoreService"):GetDataStore(options.store or "MeGUISettings")
	end)
	if not found then -- the place was never published: everything works, but only until the server closes
		warn(`MeGUIKit: settings are not kept after this session. {store}`)
		store = { GetAsync = function() return nil end, SetAsync = function() end }
	end
	local every = math.max(6, options.every or 30)
	local remote = Instance.new("RemoteFunction")
	remote.Name = "MeGUISettings"
	local loaded, waiting = {}, {} -- by player: what is stored, and what still has to be

	-- a fixed pattern, so that Roblox can delete the data of a player who asks for it: register User_{UserId} in the Creator Hub
	local function key(player): string
		return "User_" .. player.UserId
	end
	local function save(player)
		local data = waiting[player]
		if data then
			waiting[player] = nil
			local ok, problem = pcall(store.SetAsync, store, key(player), data, { player.UserId })
			if not ok then
				warn(`MeGUIKit: settings of {player.UserId} were not saved. {problem}`)
				waiting[player] = waiting[player] or data
			end
		end
	end
	remote.OnServerInvoke = function(player, data)
		if data == nil then
			if loaded[player] == nil then
				local ok, stored = pcall(store.GetAsync, store, key(player))
				if not ok then
					return nil, false -- the client must not save over what it could not read
				end
				loaded[player] = stored or {}
			end
			return loaded[player], true
		end
		local clean = Server.clean(data)
		if not clean or loaded[player] == nil then
			return nil, false
		end
		loaded[player], waiting[player] = clean, clean
		return nil, true
	end
	Players.PlayerRemoving:Connect(function(player)
		save(player)
		loaded[player], waiting[player] = nil, nil
	end)
	game:BindToClose(function()
		for player in table.clone(waiting) do
			task.spawn(save, player)
		end
		task.wait(2)
	end)
	task.spawn(function()
		while true do
			task.wait(every)
			for player in table.clone(waiting) do
				save(player)
			end
		end
	end)
	remote.Parent = game:GetService("ReplicatedStorage")
	return remote
end

return Server
