--!nonstrict
-- 200 ready forms: whole windows, and blocks to put into your own.
--
--   local Presets = require(game.ReplicatedStorage.MeGUIPresets)
--   local form = MeGUI.form(Presets.text("Create an account"))          -- a window
--   local part = card:form(Presets.text("Save and cancel"))   -- a block in a card
--   for _, preset in Presets.list() do print(preset.group, preset.name, preset.hint) end
local Presets = {}

local all, byName = nil, {}
-- All of them, in order: { name, group, icon, hint, form, text }. form is false for a block.
function Presets.list(group: string?)
	if not all then
		all = {}
		for _, name in Presets.groups() do
			for _, preset in require(script:FindFirstChild(name)) do
				preset.group = name
				table.insert(all, preset)
				byName[string.lower(preset.name)] = preset
			end
		end
	end
	if not group then
		return all
	end
	local result = {}
	for _, preset in all do
		if preset.group == group then
			table.insert(result, preset)
		end
	end
	return result
end
function Presets.groups(): { string }
	return require(script.groups)
end
-- One by its name. Big and small letters are the same.
function Presets.get(name: string)
	Presets.list()
	return byName[string.lower(name)] or error(`MeGUIPresets: there is no preset named "{name}"`, 2)
end
-- The text of a form, for MeGUI.form and card:form.
function Presets.text(name: string): string
	return Presets.get(name).text
end

return Presets
