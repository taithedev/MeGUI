--!nonstrict
-- Loads the settings of the player into a window and sends them back when they change. See Server.
local Client = {}

-- Waits for the stored values. Returns false when they could not be read; then nothing is sent either.
function Client.sync(window): boolean
	local remote = game:GetService("ReplicatedStorage"):WaitForChild("MeGUISettings", 15)
	if not remote then
		warn("MeGUIKit: the server has not started MeGUIKit.Server")
		return false
	end
	local ok, data, read = pcall(remote.InvokeServer, remote)
	if not ok or not read then
		return false
	end
	window:load(data)
	local HttpService = game:GetService("HttpService")
	local before = HttpService:JSONEncode(window:save())
	task.spawn(function()
		while window.gui.Parent do
			task.wait(5)
			local now = window:save()
			local text = HttpService:JSONEncode(now)
			if text ~= before and pcall(remote.InvokeServer, remote, now) then
				before = text
			end
		end
	end)
	return true
end

return Client
