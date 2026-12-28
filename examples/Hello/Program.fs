open MeGUI

let mutable enabled = true
let mutable volume = 0.6f
let mutable name = ""

ui.run("Hello MeGUI", 460, 380) {
    ui.window "Hello" {
        ui.header () {
            ui.title("Hello MeGUI", "Your first window")
            ui.headerRight ()
            ui.windowControls () |> ignore
        }
        ui.content () {
            enabled <- ui.card("Sound", "volume", enabled) {
                volume <- ui.slider("Volume", volume, 0f, 1f)
            }
            ui.card("Profile", "user") {
                name <- ui.input("Name", name, "Type your name")
                if ui.button("Say hello", ButtonStyle.Accent) then
                    ui.notify(Level.Success, "Hello!", (if name = "" then "Nice to meet you." else name))
            }
        }
    }
}
