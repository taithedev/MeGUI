local ui = require "megui"

local enabled, volume, name = true, 0.6, ""

ui.run("Hello MeGUI", 460, 380, function()
  ui.window("Hello", function()
    ui.header(function()
      ui.title("Hello MeGUI", "Your first window")
      ui.header_right()
      ui.window_controls()
    end)
    ui.content(function()
      enabled = ui.card_toggle("Sound", "volume", enabled, function()
        volume = ui.slider("Volume", volume, 0, 1)
      end)
      ui.card("Profile", "user", function()
        name = ui.input("Name", name, "Type your name")
        if ui.button("Say hello", "accent") then
          ui.notify("success", "Hello!", name == "" and "Nice to meet you." or name)
        end
      end)
    end)
  end)
end)
