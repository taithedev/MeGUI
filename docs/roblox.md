# Roblox: forms with functions

1. Take the plugin from the branch [luau](https://github.com/taithedev/MeGUI/tree/luau), put it into Studio, and save it as a local plugin.
2. Draw a form in MeGUI Hub, copy its text from the **Write** tab, and paste it into the plugin under **Forms**. It puts MeGUI into `ReplicatedStorage` and writes a LocalScript.
3. In the Hub, select a control and choose **In your game**. The Code tab, **Roblox (Luau)**, writes these:

| In your game | What the LocalScript does | What you need in the place |
|---|---|---|
| Call a function of yours | Fires a RemoteEvent with this name, with the value of the control | A RemoteEvent in `ReplicatedStorage` |
| Load a scene | Fires the RemoteEvent `Teleport` with the name you typed | A RemoteEvent `Teleport`, and a Script that teleports |
| Show or hide something | Turns a ScreenGui in `PlayerGui` on or off | A ScreenGui with this name |
| Play a sound | Plays a Sound in `SoundService` | A Sound with this name |
| Set the volume | Sets the volume of the SoundGroup `Master` | A SoundGroup `Master` in `SoundService`, and your sounds in it |
| Remember it | Fires the RemoteEvent `Save` with the name and the value | A RemoteEvent `Save`, and a Script that saves |

The other choices have no counterpart in Roblox. The code says so in a comment.

## The other half is on the server

A player can change every LocalScript. So a LocalScript only asks, and a Script in `ServerScriptService` decides:

```lua
local ReplicatedStorage = game:GetService("ReplicatedStorage")
local PRICES = { Sword = 60, Potion = 15 }

local buy = Instance.new("RemoteEvent")
buy.Name = "Buy"
buy.Parent = ReplicatedStorage

buy.OnServerEvent:Connect(function(player, item)
	local price = type(item) == "string" and PRICES[item]
	local stats = player:FindFirstChild("leaderstats")
	local coins = stats and stats:FindFirstChild("Coins")
	if not price or not coins or coins.Value < price then
		return
	end
	coins.Value -= price
	-- give the item here
end)
```

Never take a price, a number of coins or a player from what the LocalScript sent.
