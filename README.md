# MeGUI for PowerShell

A real window for your script, in a few lines. No XAML, no Windows Forms, and nothing to install besides this folder.

![Home](docs/previews/home.png)

```powershell
Import-Module ./MeGUI

$enabled = $true
$volume = 0.6

ui.run 'Hello MeGUI' 460 380 {
    ui.window 'Hello' {
        ui.content {
            $enabled = ui.card 'Sound' 'volume' $enabled {
                $volume = ui.slider 'Volume' $volume 0 1
            }
            if (ui.button 'Say hello' Accent) { ui.notify Success 'Hello!' }
        }
    }
}
```

The block of `ui.run` runs for every picture, about 60 times a second:

- **A part of the page has a block.** What belongs into a window, a card or a row stands in it. A closed popup or fold skips its block.
- **A control takes the value it shows and returns the new one.** With two values it returns both: `$low, $high = ui.range 'Price' $low $high 0 100`.

## Try it

It runs on Windows x64 with PowerShell 7.4 or newer and with the Windows PowerShell 5.1 that is already there. You need OpenGL 3.3.

```powershell
git clone -b powershell https://github.com/taithedev/MeGUI megui-powershell
cd megui-powershell
./examples/hello.ps1
./examples/showcase.ps1
./examples/services.ps1     # the services and programs of your computer
```

If Windows does not let you start scripts, start one with `powershell -ExecutionPolicy Bypass -File examples/hello.ps1`.

For your own script, copy the folder `MeGUI` beside it and write `Import-Module "$PSScriptRoot/MeGUI"`. In a folder of `$env:PSModulePath`, `Import-Module MeGUI` is enough.

## What you can use

| | |
|---|---|
| ![Controls](docs/previews/controls.png) | ![Games](docs/previews/games.png) |

There are 258 functions: every control, charts, docking, tables, nodes, sounds, 54 themes, 150 backgrounds, 913 icons and 200 presets. `Get-Command -Module MeGUI` lists them, and `Get-Help ui.slider` shows what one takes.

```powershell
$season = ui.combo 'Season' $season 'Spring', 'Summer', 'Autumn', 'Winter'   # a text gives the text, a number the place
$view = ui.segmented 'View' $view 'Day', 'Week', 'Month'
$count = ui.slider.int 'Count' $count 0 10                                   # whole numbers
$code = ui.pin 'Code' $code 6
$day = ui.date 'Day' $day                                                    # a DateTime
$tint = ui.color 'Tint' $tint                                                # '#22C55EFF'
$more = ui.fold 'More options' $more { $beta = ui.toggle 'Beta' $beta }
if (ui.hold 'Hold to delete' 'trash') { Remove-Item $file }

ui.list 'files' 0 $files.Count 26 { ui.badge $files[$args[0]].Name "$($files[$args[0]].Length)" }
ui.donut 'Disk' 160 ([ordered]@{ Used = 320; Free = 180 })
ui.style Accent '#FF7A3D' { ui.button 'Orange' Accent }

$null = ui.theme 'violet'            # once, in the first frame
ui.background 'aurora'               # every frame
```

The class `[MeGUI.Ui]` has the same functions as C# sees them.

## Good to know

- **Variables.** Blocks change the variables of your script. In a `function` of your own it is the other way, as always in PowerShell: write `$script:volume = ui.slider 'Volume' $script:volume 0 1` there.
- **Slow commands.** The window stands still while a command runs. Do not call `Get-Service` in every frame: call it once and keep the result, or start it with `Start-ThreadJob` and look for the result in the block.
- **Speed.** The showcase takes 2 ms for a frame on the computer it was made on, so there is room up to 60 pictures a second.
- **Without a console.** `powershell -WindowStyle Hidden -File app.ps1` in a shortcut starts only the window.

## Draw the window in the MeGUI Creator

The Creator has PowerShell on its Code tab. It writes the script around your form:

```powershell
Import-Module MeGUI

$form = [MeGUI.Form]::Load("$PSScriptRoot/sign_in.megui")

ui.run.form $form {
    if ($form.Event('ok')) {
        # Button "Sign in" was clicked
    }
}
```

It is part of the [desktop version](https://github.com/taithedev/MeGUI/tree/feature/megui-pro). A preset works without it:

```powershell
$form = [MeGUI.Form]::Parse('account', (ui.presets | Where-Object Name -EQ 'Create an account').Text)
```

## How it is made

`tools/generate.ps1` writes `MeGUI/MeGUI.psm1` from the [C# library](https://github.com/taithedev/MeGUI/tree/csharp) and `tools/by-hand.ps1`. The tests need no window:

```powershell
pwsh tests/tests.ps1
powershell -File tests/tests.ps1
```

## License

MIT
