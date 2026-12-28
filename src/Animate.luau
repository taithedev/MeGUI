--!nonstrict
-- Plays the animations that were made in the Creator. They move, turn, resize, fade, count and write.
local GuiService = game:GetService("GuiService")
local RunService = game:GetService("RunService")
local Util = require(script.Parent.Util)

local EASES = {
	linear = function(t)
		return t
	end,
	["in"] = function(t)
		return t ^ 3
	end,
	out = function(t)
		return 1 - (1 - t) ^ 3
	end,
	inout = function(t)
		return if t < 0.5 then 4 * t ^ 3 else 1 - 4 * (1 - t) ^ 3
	end,
	back = function(t)
		local u = 1 - t
		return 1 - 2.70158 * u ^ 3 + 1.70158 * u ^ 2
	end,
	elastic = function(t)
		return if t <= 0 then 0 elseif t >= 1 then 1 else 2 ^ (-10 * t) * math.sin((t * 10 - 0.75) * 2 * math.pi / 3) + 1
	end,
	bounce = function(t)
		local n, d = 7.5625, 2.75
		if t < 1 / d then
			return n * t * t
		elseif t < 2 / d then
			return n * (t - 1.5 / d) ^ 2 + 0.75
		elseif t < 2.5 / d then
			return n * (t - 2.25 / d) ^ 2 + 0.9375
		end
		return n * (t - 2.625 / d) ^ 2 + 0.984375
	end,
	hold = function(t)
		return if t >= 1 then 1 else 0
	end,
}
-- From 0, 0 to 1, 1 with two handles, as in CSS.
local function curve(b, t: number): number
	local function at(p1, p2, q)
		local r = 1 - q
		return 3 * r * r * q * p1 + 3 * r * q * q * p2 + q * q * q
	end
	local low, high, u = 0, 1, t
	for _ = 1, 20 do
		local x = at(b[1], b[3], u)
		if math.abs(x - t) < 1e-4 then
			break
		elseif x < t then
			low = u
		else
			high = u
		end
		u = (low + high) / 2
	end
	return at(b[2], b[4], u)
end
local function valueAt(keys, t: number): number
	local first, last = keys[1], keys[#keys]
	if t <= first.t then
		return first.v
	elseif t >= last.t then
		return last.v
	end
	for i = 2, #keys do
		if t < keys[i].t then
			local p, q = keys[i - 1], keys[i]
			local u = if q.t > p.t then (t - p.t) / (q.t - p.t) else 1
			u = if p.curve then curve(p.curve, u) else (EASES[p.ease] or EASES.inout)(u)
			return p.v + (q.v - p.v) * u
		end
	end
	return last.v
end

local Animate = { valueAt = valueAt }

-- Adds play, stop, seek and playing to a form, and starts what begins when it opens.
function Animate.attach(form)
	local clips, runs = {}, {}
	for _, clip in form.file.clips do
		clips[clip.name] = clip
	end
	form._clips, form._runs = clips, runs
	if next(clips) == nil then
		return
	end
	local parts = {}
	for name, entry in form._entries do
		if next(entry.item.anim) then
			local frame = entry.frame
			local scale = nil
			for _, tracks in entry.item.anim do
				if (tracks.scale or tracks.sx or tracks.sy) and not scale then
					scale = Util.new("UIScale", { Parent = frame })
				end
			end
			parts[name] = { entry = entry, frame = frame, scale = scale, position = frame.Position, size = frame.Size, seen = if frame:IsA("CanvasGroup") then 1 - (entry.item.look.opacity or 100) / 100 else 0 }
		end
	end

	local function show()
		for _, part in parts do
			local pose = {}
			for _, run in runs do
				local clip = clips[run.name]
				local tracks = part.entry.item.anim[run.name]
				local t = if clip.again == "swing" and run.t > clip.length then 2 * clip.length - run.t else run.t
				for prop, keys in tracks or {} do
					pose[prop] = valueAt(keys, t)
				end
			end
			local frame, w, h = part.frame, pose.w or 0, pose.h or 0
			frame.Position = part.position + UDim2.fromOffset(pose.x or 0, pose.y or 0)
			frame.Size = part.size + UDim2.fromOffset(w, h)
			frame.Rotation = pose.turn or 0
			if part.scale then
				part.scale.Scale = math.max(0, (pose.scale or 100) / 100 * math.sqrt(math.max(0, (pose.sx or 100) * (pose.sy or 100))) / 100)
			end
			if frame:IsA("CanvasGroup") then
				frame.GroupTransparency = 1 - (1 - part.seen) * math.clamp((pose.fade or 100) / 100, 0, 1)
			end
			if pose.value then
				form:set(part.entry.item.name, pose.value)
			end
			if part.entry.item.kind == "label" then
				local text = part.entry.control.frame
				if pose.reveal then
					text.MaxVisibleGraphemes = math.floor((utf8.len(text.Text) or #text.Text) * math.clamp(pose.reveal, 0, 100) / 100 + 0.5)
				elseif part.written then
					text.MaxVisibleGraphemes = -1
				end
				part.written = pose.reveal ~= nil
			end
		end
	end
	local function find(name: string): number?
		for i, run in runs do
			if run.name == name then
				return i
			end
		end
		return nil
	end
	form._show = show
	form._start = function(name: string, way: number, from: number?)
		local clip = clips[name]
		if not clip then
			return false
		end
		local at = find(name)
		local t = from or (if at then runs[at].t else 0)
		if at then
			table.remove(runs, at)
		end
		table.insert(runs, { name = name, t = math.clamp(t, 0, clip.length), way = way, done = false }) -- the last one that was started counts
		return true
	end
	form._find = find

	local connection = RunService.RenderStepped:Connect(function(dt)
		local moved, ended = false, {}
		for i = #runs, 1, -1 do
			local run = runs[i]
			local clip = clips[run.name]
			if run.done or run.paused then
				continue
			end
			moved = true
			if GuiService.ReducedMotionEnabled then -- shows how it ends
				run.t, run.done = if run.way > 0 and clip.again == "once" then clip.length else 0, true
				if clip.again == "once" and run.way > 0 then
					table.insert(ended, run.name)
				end
				continue
			end
			run.t += dt * run.way
			if run.way < 0 then
				if run.t <= 0 then
					table.remove(runs, i)
				end
			elseif clip.again == "loop" then
				run.t %= clip.length
			elseif clip.again == "swing" then
				run.t %= 2 * clip.length
			elseif run.t >= clip.length then
				run.t, run.done = clip.length, true
				table.insert(ended, run.name)
			end
		end
		if moved then
			show()
		end
		for _, name in ended do
			for _, clip in form.file.clips do
				if clip.after == name and clip.name ~= name then
					form._start(clip.name, 1, 0)
				end
			end
			form.played:fire(name)
		end
	end)
	form.frame.Destroying:Once(function()
		connection:Disconnect()
	end)
	for _, clip in form.file.clips do
		if clip.open then
			form._start(clip.name, 1, 0)
		end
	end
	if #runs > 0 then
		show()
	end
end

return Animate
