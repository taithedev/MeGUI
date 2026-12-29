// Tests without a window: dotnet run --project tests
open System
open System.Numerics
open MeGUI

let mutable checks, failed = 0, 0
let check ok what =
    checks <- checks + 1
    if not ok then
        failed <- failed + 1
        printfn "  FAILED %s" what

let frame (body: unit -> unit) =
    Native.mg_frame_begin(800f, 900f, 1f, 1f / 60f)
    body ()
    Native.mg_frame_end()
let page body = frame (fun () -> ui.window("W", 600f, 880f) { ui.content () { body () } })
let click (rect: Vector4) x y body =
    Native.mg_input_mouse(rect.X + x, rect.Y + y)
    page body
    Native.mg_input_button(0, 1)
    page body
    Native.mg_input_button(0, 0)
    page body

type Fruit = Apple = 0 | Banana = 1 | Cherry = 2

check (Native.mg_embed_init(Unchecked.defaultof<_>) = 1) "starts without a window"
check (ui.version = "1.14.0" && ui.themes.Count = 316 && ui.backgrounds.Count = 182 && Seq.length ui.icons = 913) "names"

// values come back as they are, and change when somebody clicks
let mutable on, volume, text, fruit, pick, mask = false, 5f, "héllo €", Fruit.Banana, 1, 3u
let mutable low, high = 2f, 8f
let mutable rect, order = Vector4.Zero, []
let controls () =
    ui.card("Card ä", "home") {
        let struct (_, r) = ui.item("mark", 0f, 10f)
        rect <- r
        on <- ui.toggle("Toggle", on)
        volume <- ui.slider("Slider", volume, 0f, 10f)
        text <- ui.input("Text", text)
        fruit <- ui.combo("Fruit", fruit)
        pick <- ui.combo("Items", pick, [ "a"; "b"; "c" ])
        mask <- ui.multiCombo("Many", mask, [ "a"; "b"; "c" ])
        let a, b = ui.range("Range", low, high, 0f, 10f)
        low <- a
        high <- b
    }
for _ in 1..20 do page controls
check (not on && volume = 5f && text = "héllo €" && fruit = Fruit.Banana && pick = 1 && mask = 3u && low = 2f && high = 8f) "drawing changes nothing"
check (ui.primitives > 50) "something was drawn"
click rect 20f 29f controls
check on "a click on the switch comes back"

// blocks: in order, closed ones are skipped, and a mistake inside still closes the part
page (fun () ->
    order <- []
    ui.card "A" {
        order <- 1 :: order
        ui.row 2 {
            order <- 2 :: order
            if true then order <- 3 :: order
            for i in 4..5 do order <- i :: order
        }
        order <- 6 :: order
    }
    ui.popup "never" { order <- 99 :: order })
check (List.rev order = [ 1..6 ]) $"what is in the braces runs in order: {order}"
let mutable opened = false
let mutable inside = 0
page (fun () -> opened <- ui.fold("More", opened) { inside <- inside + 1 })
check (not opened && inside = 0) "a closed fold skips what is in it"
opened <- true
for _ in 1..30 do page (fun () -> opened <- ui.fold("More", opened) { inside <- inside + 1 })
check (opened && inside > 0) "an open one shows it"
let mutable caught = false
page (fun () -> try ui.card "Broken" { failwith "stop" } with _ -> caught <- true)
page controls
check (caught && ui.primitives > 50) "a mistake inside closes the part"

// the controls of 1.13
let mutable part, asked, slot, hour, minute, code, secret, stick = 1, -1, 1, 9, 30, "12", "abc", Vector2.Zero
let mutable year, month, day = 2026, 12, 24
let mutable clicked = false
for _ in 1..20 do
    page (fun () ->
        part <- ui.segmented("Size", part, [ "S"; "M"; "L" ])
        code <- ui.pin("Code", code, 4)
        secret <- ui.password("Password", secret)
        let h, m = ui.clock("Time", hour, minute)
        hour <- h
        minute <- m
        let y, mo, d = ui.calendar("Day", year, month, day)
        year <- y
        month <- mo
        day <- d
        stick <- ui.joystick("Move", stick)
        asked <- ui.faq("Help", [ "How?"; "Why?" ], [ "Like this"; "Because" ], asked)
        slot <- ui.slots("Bag", [ "sword"; ""; "heart" ], slot, 0, [| 1; 0; 5 |])
        clicked <- clicked || ui.hold("Delete", "trash") || ui.price("Plus", "$4", "a month", "Choose", "Popular", [ "All themes"; "-Support" ])
        ui.bubble("Hello", true, "Nova", "10:02")
        ui.countdown("Starts", 3700f)
        ui.ticker("news", "Hello")
        ui.activity("log", 0, [ "Built | all | now" ])
        ui.qr("Link", "https://example.com")
        ui.health("Life", 20f)
        check (ui.stepper("Count", 3f, 0f, 9f) = 3f && ui.like("Like", true, 4) && ui.wheel("Wheel", [ "a"; "b"; "c" ], 2) = 2 && ui.model("Body", ModelShape.Gem, 20f) = 20f) "new controls"
        check (not (ui.microphoneButton("Mic", false)) && not (ui.voice("Ada", "", 0f, VoiceStyle.Orb))) "nobody speaks"
        ui.mask (MaskShape.Star, 20f, Sides.Left) { ui.muted "Cut" }
        ui.radar("Skills", [ "Speed"; "Power"; "Luck" ], [| 3f; 5f; 2f |])
        ui.levels("Level", [| 0.2f; 0.9f |], 0f, LevelsStyle.Dots)
        ui.levels "Now"
        ui.donut("Parts", 120f, [ "A", 2f; "B", 1f ])
        ui.plotLine("line", [| 1f; 2f; 3f |])
        ui.stat("Players", "128", "+12%", history = [| 1f; 2f |]))
check (part = 1 && code = "12" && secret = "abc" && hour = 9 && minute = 30 && day = 24 && month = 12 && year = 2026 && stick = Vector2.Zero && asked = -1 && slot = 1 && not clicked) "the new controls change nothing on their own"

// forms, presets, sounds and themes
check (ui.presets.Count = 200 && (ui.presets |> Seq.filter _.Whole |> Seq.length) = 119) "presets"
let form = Form.Parse("f", "megui form 1\nform title=T size=300,200\nbutton go at=0,0 size=100,30 text=Go\ninput who at=0,40 size=200,0 text=Name value=Nova\n")
page (fun () -> form.Show() |> ignore)
check (form.Text "who" = "Nova" && not (form.Event "go") && form.Set("who", "Ada") && form.Text "who" = "Ada") "a form"
check (ui.soundtracks.Count = 43 && ui.soundPack "arcade" && ui.soundPack "usual" && not (ui.soundPack "nope")) "sounds"
check (ui.parseTheme("mine", ui.themeText) && Seq.contains "mine" ui.themes && ui.theme "mine") "themes"
check (ui.themeColor ThemeColor.Accent <> 0u) "colors"

printfn "%d checks, %d failed" checks failed
exit (if failed = 0 then 0 else 1)
