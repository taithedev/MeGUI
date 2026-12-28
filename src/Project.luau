--!nonstrict
-- Reads the project files of the MeGUI Creator: several pages in one file. Needs no engine.
local FormFile = require(script.Parent.FormFile)

local Project = {}

function Project.is(text: string): boolean
	return string.find(text, "^\239?\187?\191?%s*megui project ") ~= nil
end
-- Returns { title, start, change, pages = { { name, text } } }, or nil and what is wrong.
function Project.parse(text: string)
	text = string.gsub(text, "^\239\187\191", "")
	if not Project.is(text) then
		return nil, "This is not a MeGUI project"
	end
	local project = { title = "", start = "", change = "fade", pages = {} }
	local names, lines = {}, nil
	for _, raw in FormFile.lines(text) do
		local line = string.gsub(raw, "\r$", "")
		local name = string.match(line, "^==== (.*)$")
		if name then
			if #project.pages >= 100 then
				return nil, "Too many pages"
			end
			local base, n = name, 2
			while names[name] do
				name = `{base} {n}`
				n += 1
			end
			names[name] = true
			lines = {}
			table.insert(project.pages, { name = name, lines = lines })
		elseif lines then
			table.insert(lines, line)
		elseif string.find(line, "^megui project ") then
			local version = FormFile.number(string.sub(line, 15))
			if not version or version > 1 then
				return nil, "This project was made by a newer version of MeGUI"
			end
		else
			local list = FormFile.words(line)
			if not list then
				return nil, "A quote is missing at the end"
			end
			if list[1] and list[1].key == "project" then
				for _, pair in list do
					if pair.key == "title" or pair.key == "start" or pair.key == "change" then
						project[pair.key] = pair.value
					end
				end
			end
		end
	end
	if #project.pages == 0 then
		return nil, "The project has no pages"
	end
	for _, page in project.pages do
		page.text = table.concat(page.lines, "\n")
		page.lines = nil
		local file, problem = FormFile.parse(page.text)
		if not file then
			return nil, `Page {page.name}, {problem}`
		end
		page.file = file
	end
	if not names[project.start] then
		project.start = project.pages[1].name
	end
	return project
end

return Project
