-- Run it:            megui examples/showcase.lua
-- Render to a file:  megui examples/showcase.lua --shot out.png --theme emerald --page Mods
local ui = require "megui"

local args = {}
for i = 1, #arg - 1, 2 do args[arg[i]] = arg[i + 1] end

local page, tab, find, frame = args["--page"] or "Game", 1, "", 0
local s = {
  music = true, subtitles = true, hints = false, rumble = true, day = 0.62, speed = 1.0, difficulty = 2,
  autosave = 5, near = 10, far = 70, key = 69, slots = { Rations = true, Lantern = true }, trail = { 0.35, 0.85, 0.65, 1 },
  script = [[
local ui = require "megui"

-- Controls hand back the new value
local speed = 40
ui.run("Demo", 640, 480, function()
  ui.window("Demo", function()
    ui.content(function()
      speed = ui.slider("Speed", speed, 0, 100)
    end)
  end)
end)
]],
}
local mods = {
  { "Weather pack", "1.4.0", "Active" }, { "Better maps", "2.0.1", "Active" },
  { "Photo mode", "0.9.3", "Update" }, { "Soundtrack+", "1.1.0", "Active" },
}
local players = {}
for i = 1, 60 do players[i] = 30 + i * 0.35 + 9 * math.sin(i * 0.22) + 3 * math.sin(i * 0.7) end

local pages = {}
function pages.Game()
  ui.columns(2, function()
    ui.card("Gameplay", "gamepad", function()
      s.difficulty = ui.combo("Difficulty", s.difficulty, { "Story", "Normal", "Hard", "Expert" })
      s.speed = ui.slider("Game speed", s.speed, 0.5, 2, "%.1fx")
      s.autosave = ui.number("Autosave minutes", s.autosave, 1, 1, 30)
      s.key = ui.keybind("Interact", s.key)
      s.rumble = ui.toggle("Controller rumble", s.rumble)
    end)
    s.music = ui.card_toggle("Day cycle", "sun", s.music, function()
      s.day = ui.slider("Time of day", s.day, 0, 1, "%.2f")
      s.near, s.far = ui.range("Daylight", s.near, s.far, 0, 100, "%.0f%%")
    end)
    ui.next_column()
    ui.card("Assists", "heart", function()
      ui.describe("Shown at the bottom of the screen.")
      s.subtitles = ui.toggle("Subtitles", s.subtitles)
      s.hints = ui.checkbox("Tutorial hints", s.hints)
      ui.color("Trail color", s.trail)
      ui.multi_combo("Backpack", s.slots, { "Rations", "Lantern", "Rope", "Map" })
    end)
    ui.card("Session", "save", function()
      ui.row(2, function()
        if ui.button("Save", "accent", "save") then ui.notify("success", "Saved", "Slot 1 was updated.") end
        if ui.button("Load", "default", "folder") then ui.open_modal("load") end
      end)
      ui.progress("Story progress", 0.64)
      ui.badge("Cloud sync", "Up to date", "success")
    end)
  end)
  ui.modal("load", "Load slot 1?", function()
    ui.muted("Progress since the last save is lost.")
    ui.row(2, function()
      if ui.button("Cancel") then ui.close_popup() end
      if ui.button("Load", "accent") then ui.close_popup() end
    end)
  end)
end
function pages.Mods()
  ui.row(3, function()
    ui.stat("Players online", "1,042", "+12%", "success", players)
    ui.stat("Installed mods", "4", "+1", "success")
    ui.stat("Crashes today", "2", "+2", "warning")
  end)
  ui.card("Players online", "chart", function() ui.plot_line("players", players, 150) end)
  ui.card("Mods", "layers", function()
    ui.table("mods", { "Name", "Version", "Status" }, function(column, descending)
      local rows = { (table.unpack or unpack)(mods) }
      if column then
        table.sort(rows, function(a, b)
          if descending then a, b = b, a end
          return a[column] < b[column]
        end)
      end
      for _, m in ipairs(rows) do
        ui.table_row()
        ui.cell(m[1])
        ui.cell(m[2])
        ui.cell(m[3], m[3] == "Active" and "success" or "warning")
      end
    end)
  end)
end
function pages.Scripts() s.script = ui.text_area("code", s.script, 0, { code = true, line_numbers = true }) end

ui.run("MeGUI for Lua", 1100, 760, { system_frame = true, hidden = args["--shot"] ~= nil }, function()
  if frame == 0 then ui.theme(args["--theme"] or "emerald"); ui.bloom(0.6); ui.page_motion("up") end
  if args["--shot"] and frame == 60 then ui.screenshot(args["--shot"]) end
  if args["--shot"] and frame == 61 then ui.quit() end
  frame = frame + 1

  ui.background(args["--back"] or "aurora")
  ui.window("Showcase", 940, 640, function()
    ui.sidebar(function()
      ui.brand("NOVA", "MeGUI for Lua", "planet")
      ui.nav_group("Settings")
      page = ui.nav("Game", "gamepad", page, "Game")
      ui.nav_group("Community")
      page = ui.nav("Mods", "layers", page, "Mods")
      page = ui.nav("Scripts", "code", page, "Scripts")
      ui.sidebar_bottom()
      ui.profile("taithedev", "Pro plan")
    end)
    ui.header(function()
      if page == "Game" then tab = ui.tabs("tab", tab, { "General", "Audio", "Video" }) else ui.title(page) end
      ui.header_right()
      find = ui.search("search", find, "Search settings")
      if ui.window_controls() then ui.quit() end
    end)
    ui.filter(find)
    ui.content(pages[page])
    ui.filter()
    local calls, primitives = ui.stats()
    ui.footer("Nova Studio", ("Draw calls: %d  |  Primitives: %d"):format(calls, primitives))
  end)
end)
