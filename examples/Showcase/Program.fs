// Pages, charts, the controls of 1.13 and a preset, in F#.
open MeGUI

type Page = Home = 0 | Controls = 1 | Games = 2 | Form = 3 | Look = 4
type Season = Spring = 0 | Summer = 1 | Autumn = 2 | Winter = 3

let mutable page = Page.Home
let mutable music, wifi, more = true, true, false
let mutable volume, near, far = 0.6f, 20f, 80f
let mutable name, code, secret = "Nova", "", ""
let mutable season, view, slot, question, stars = Season.Summer, 1, 0, -1, 4
let mutable life = 80f
let mutable background = "aurora"
let visitors = [| 12f; 18f; 14f; 25f; 31f; 28f; 40f |]
let form =
    let preset = ui.presets |> Seq.find (fun p -> p.Name = "Create an account")
    Form.Parse("account", preset.Text)

let home () =
    ui.row 3 {
        ui.stat("Visitors", "1,284", "+12%", history = visitors)
        ui.stat("Sales", "$3,120", "+4%")
        ui.stat("Errors", "3", "-2", Level.Warning)
    }
    ui.card("This week", "chart") {
        ui.chart("visitors", 200f) {
            ui.plot(Series.Area, "Visitors", visitors)
        }
    }

let controls () =
    ui.columns 2 {
        ui.card("Sound", "volume") {
            music <- ui.toggle("Music", music)
            volume <- ui.slider("Volume", volume, 0f, 1f)
            let low, high = ui.range("Distance", near, far, 0f, 100f)
            near <- low
            far <- high
            more <- ui.fold("More options", more) {
                stars <- ui.rating("Quality", stars)
            }
        }
        ui.nextColumn ()
        ui.card("You", "user") {
            name <- ui.input("Name", name)
            season <- ui.combo("Season", season)
            view <- ui.segmented("View", view, [ "Day"; "Week"; "Month" ])
            code <- ui.pin("Code", code, 4)
            secret <- ui.password("New password", secret)
            wifi <- ui.tile("Wi-Fi", "wifi", wifi, "Home")
        }
    }

let games () =
    ui.columns 2 {
        ui.card("Player", "gamepad") {
            ui.health("Health", life)
            slot <- ui.slots("Bag", [ "sword"; "heart"; ""; "key" ], slot, 4, [| 1; 5; 0; 2 |])
            if ui.hold("Hold to take damage", "zap") then life <- max 0f (life - 15f)
        }
        ui.nextColumn ()
        ui.card("Skills", "star") {
            ui.radar("Skills", [ "Speed"; "Power"; "Luck"; "Mind"; "Craft" ], [| 8f; 5f; 3f; 9f; 6f |])
            question <- ui.faq("Help", [ "How do I save?"; "Can I trade?" ], [ "It happens on its own."; "At the harbor." ], question)
        }
    }

let look () =
    ui.card("Look", "palette") {
        ui.look () |> ignore
        background <- ui.backgroundPicker("Background", background)
    }

let mutable started = false
ui.run("MeGUI for F#", 1000, 680) {
    if not started then
        started <- true
        ui.theme "violet" |> ignore
        ui.pageMotion Motion.Up
    ui.background background
    ui.window "Showcase" {
        ui.sidebar () {
            ui.brand("MeGUI", "for F#", "planet")
            page <- ui.nav("Home", "home", page, Page.Home)
            page <- ui.nav("Controls", "sliders", page, Page.Controls)
            page <- ui.nav("Games", "gamepad", page, Page.Games)
            page <- ui.nav("A form", "layout", page, Page.Form)
            page <- ui.nav("Look", "palette", page, Page.Look)
        }
        ui.header () {
            ui.title(string page)
            ui.headerRight ()
            ui.windowControls () |> ignore
        }
        ui.content () {
            match page with
            | Page.Controls -> controls ()
            | Page.Games -> games ()
            | Page.Form -> form.Show() |> ignore
            | Page.Look -> look ()
            | _ -> home ()
        }
    }
    for name in form.Events do
        if form.Gives name = "click" then ui.notify(Level.Success, name + " was clicked")
}
