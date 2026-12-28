--!nonstrict
-- Turns a form or a project of the MeGUI Creator into a LocalScript.
return function(MeGUI, text: string): (string?, string?)
	text = string.gsub(string.gsub(text, "\r\n", "\n"), "^\239\187\191", "")
	local read = MeGUI.read(text)
	if not read.pages then
		return nil, read.problem
	end
	local level = "="
	while string.find(text, "]" .. level .. "]", 1, true) do
		level ..= "="
	end
	if string.sub(text, -1) ~= "\n" then
		text ..= "\n"
	end
	local call, name = if read.project then "MeGUI.project" else "MeGUI.form", if read.project then "app" else "form"
	local lines = {
		`local MeGUI = require(game:GetService("ReplicatedStorage"):WaitForChild("MeGUI"))`,
		"",
		`local {name} = {call}([{level}[`,
	}
	local out = { table.concat(lines, "\n"), "\n", text, `]{level}])\n` }
	for _, page in read.pages do
		for _, item in page.items do
			local path = if read.project then `{page.name}/{item.name}` else item.name
			if item.kind == "button" or item.kind == "hold" or item.kind == "price" then
				if item.goes == "" then
					table.insert(out, `\n{name}:on({string.format("%q", path)}, function()\n\tprint({string.format("%q", (if item.text == "" then item.name else item.text) .. " was pressed")})\nend)\n`)
				end
			elseif item.value then
				table.insert(out, `\n{name}:on({string.format("%q", path)}, function(value)\n\tprint({string.format("%q", item.name)}, value)\nend)\n`)
			end
		end
	end
	return table.concat(out), nil
end
