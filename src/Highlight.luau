--!strict
-- Colors Luau code with rich text.
local KEYWORDS = {}
for word in string.gmatch("and break continue do else elseif end export false for function if in local nil not or repeat return self then true type until while", "%a+") do
	KEYWORDS[word] = true
end

local function escape(text: string): string
	return (string.gsub(string.gsub(string.gsub(text, "&", "&amp;"), "<", "&lt;"), ">", "&gt;"))
end

return function(source: string, theme: { [string]: any }): string
	local function paint(color: Color3, text: string): string
		return `<font color="#{color:ToHex()}">{escape(text)}</font>`
	end
	local out = {}
	local pos = 1
	while pos <= #source do
		local token = string.match(source, "^%-%-%[%[.-%]%]", pos) or string.match(source, "^%-%-[^\n]*", pos)
		if token then
			table.insert(out, paint(theme.faint, token))
		else
			token = string.match(source, '^"[^"\n]*"?', pos) or string.match(source, "^'[^'\n]*'?", pos) or string.match(source, "^`[^`\n]*`?", pos) or string.match(source, "^%[%[.-%]%]", pos)
			if token then
				table.insert(out, paint(theme.success, token))
			else
				token = string.match(source, "^[%a_][%w_]*", pos)
				if token then
					if KEYWORDS[token] then
						table.insert(out, paint(theme.accent2, token))
					else
						table.insert(out, token)
					end
				else
					token = string.match(source, "^%d[%w_%.]*", pos)
					if token then
						table.insert(out, paint(theme.warning, token))
					else
						token = string.match(source, "^[^%w_%-\"'`%[]+", pos) or string.sub(source, pos, pos)
						table.insert(out, escape(token :: string))
					end
				end
			end
		end
		pos += #(token :: string)
	end
	return table.concat(out)
end
