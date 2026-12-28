# MeGUI for F#

A modern immediate-mode GUI for F#. You write plain code for each frame, and it looks finished without styling work.

![Controls](docs/previews/controls.png)

```fsharp
open MeGUI

let mutable enabled = true
let mutable volume = 0.6f

ui.run("Hello MeGUI", 460, 380) {
    ui.window "Hello" {
        ui.content () {
            enabled <- ui.card("Sound", "volume", enabled) {
                volume <- ui.slider("Volume", volume, 0f, 1f)
            }
        }
    }
}
```

Two rules are all there is to learn:

- **A part of the page is a block.** What belongs into a window, a card or a row stands in its braces. A closed popup or fold skips what is in it.
- **A control takes the value it shows and returns the new one.** With two values it returns both: `let low, high = ui.range("Price", low, high, 0f, 100f)`.

Keep the values in `let mutable` at the top of a file or in an object. F# does not let a block change a `let mutable` inside a function; use `ref` there.

## Add it to your project

```sh
git clone -b fsharp https://github.com/taithedev/MeGUI megui-fsharp
dotnet run --project megui-fsharp/examples/Hello
dotnet run --project megui-fsharp/examples/Showcase
dotnet add reference megui-fsharp/src/MeGUI.FSharp/MeGUI.FSharp.fsproj
```

It is a thin layer over `MeGUI.Net`, the [C# package](https://github.com/taithedev/MeGUI/tree/csharp), which is in the folder `nuget`. Copy `nuget.config` beside your solution so that `dotnet` finds it there. It has the native library for Windows x64. For other systems, build the C# package as its README says and put it into the same folder.

You need .NET 8 or newer, or .NET Core 3 to .NET 7, and OpenGL 3.3.

## What you can use

| | |
|---|---|
| ![Games](docs/previews/games.png) | ![A form](docs/previews/form.png) |

`ui` has 275 functions: every control, charts, docking, tables, nodes, sounds, 54 themes, 150 backgrounds, 913 icons and 200 presets. The type `Ui` has the same as C# sees it, with `&` for the values, and tells you with `true` that something changed.

```fsharp
type Season = Spring = 0 | Summer = 1 | Autumn = 2 | Winter = 3

season <- ui.combo("Season", season)                                    // the names of an enum
view <- ui.segmented("View", view, [ "Day"; "Week"; "Month" ])
code <- ui.pin("Code", code, 6)
if ui.hold("Hold to delete", "trash") then erase ()
ui.health("Health", life)
ui.radar("Skills", [ "Speed"; "Power"; "Luck" ], [| 8f; 5f; 3f |])
more <- ui.fold("More options", more) {
    beta <- ui.toggle("Beta", beta)
}
if ui.button("Save", icon = "save") then ui.notify(Level.Success, "Saved")

ui.theme "violet" |> ignore          // once, in the first frame
ui.background "aurora"               // every frame
ui.soundtrack("lofi", 0.4f) |> ignore
```

## Draw the window in the MeGUI Creator

The Creator has F# on its Code tab. It writes the program around your form:

```fsharp
open MeGUI

let form = Form.Load("sign_in.megui")

form.Run(fun () ->
    if form.Event("ok") then
        // Button "Sign in" was clicked
        ()
)
```

It is part of the [desktop version](https://github.com/taithedev/MeGUI/tree/feature/megui-pro). A preset works without it: `Form.Parse("account", (ui.presets |> Seq.find (fun p -> p.Name = "Create an account")).Text)`.

## Good to know

- `src/MeGUI.FSharp/Ui.g.fs` is made by `tools/generate.ps1` from the C# library.
- `dotnet run --project tests` runs the tests without a window.
- Tested on Windows with .NET 8 on the .NET 10 SDK. On Linux and macOS it is new.

## License

MIT
