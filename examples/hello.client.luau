local MeGUI = require(game:GetService("ReplicatedStorage"):WaitForChild("MeGUI"))

local window = MeGUI.window({ title = "Hello", theme = "ocean", toggleKey = Enum.KeyCode.M })
local card = window:page("Settings", "settings"):card("Camera", "camera")

local fov = card:slider("Field of view", { min = 40, max = 100, step = 1, value = 70 })
fov.changed:connect(function(value)
	workspace.CurrentCamera.FieldOfView = value
end)
card:button("Reset", function()
	fov:set(70)
end)
