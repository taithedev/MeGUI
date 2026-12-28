# MeGUI for Visual Basic

A modern immediate-mode GUI for Visual Basic. You write plain code for each frame, and it looks finished without styling work.

![Home](docs/previews/home.png)

```vb
Imports MeGUI

Module Program
    Dim enabled As Boolean = True
    Dim volume As Single = 0.6F

    Sub Main()
        Ui.Run("Hello MeGUI", 460, 380, AddressOf Frame)
    End Sub

    Sub Frame()
        Using Ui.Window("Hello")
            Using Ui.Content()
                Using Ui.Card("Sound", "volume", enabled)
                    Ui.Slider("Volume", volume, 0F, 1F)
                End Using
            End Using
        End Using
    End Sub
End Module
```

`Using` closes each part of the page. A control changes the variable you give it, and returns `True` when it did. Keep the variables outside of `Frame`, because it runs for every picture.

## Add it to your project

```sh
git clone -b visual-basic https://github.com/taithedev/MeGUI megui-vb
dotnet run --project megui-vb/examples/Hello
dotnet run --project megui-vb/examples/Showcase
```

It is the same package as for [C#](https://github.com/taithedev/MeGUI/tree/csharp), `MeGUI.Net`, and nothing else is needed. It is in the folder `nuget`:

- **In Visual Studio:** add that folder under **Tools > Options > NuGet Package Manager > Package Sources**, choose it in **Manage NuGet Packages** and install `MeGUI.Net`.
- **Without it:** copy the folder `nuget` and the file `nuget.config` beside your solution, then `dotnet add package MeGUI.Net`.

The package here has the native library for Windows x64. For other systems, build the C# package as its README says. You need .NET Framework 4.7.2 or newer, or any .NET since .NET Core 3, and OpenGL 3.3.

## What you can use

| | |
|---|---|
| ![Controls](docs/previews/controls.png) | ![Games](docs/previews/games.png) |

Everything in the [README of C#](https://github.com/taithedev/MeGUI/tree/csharp#common-tasks) works the same: controls, charts, docking, tables, nodes, sounds, 54 themes, 150 backgrounds, 913 icons and 200 presets.

```vb
Ui.Combo("Season", season)                              ' the names of an Enum
Ui.Segmented("View", view, "Day", "Week", "Month")
Ui.Pin("Code", code, 6)
If Ui.Hold("Hold to delete", "trash") Then DeleteIt()
Ui.Slots("Bag", {"sword", "", "heart"}, slot, 0, {1, 0, 5})
Ui.Radar("Skills", {"Speed", "Power", "Luck"}, New Single() {8, 5, 3})
Using part = Ui.Fold("More options", more)
    If part.Open Then Ui.Toggle("Beta", beta)           ' a part that can be closed says so
End Using

Ui.Theme("violet")                                      ' once, in the first frame
Ui.Background("aurora")                                 ' every frame
Ui.Soundtrack("lofi", 0.4F)
```

- Write `0F` and `1F` for a slider with decimals. With `0` and `1`, Visual Basic takes the slider for whole numbers.
- Visual Basic does not tell big from small letters. Do not name a variable like a function you call without `Ui.`, or like its own type.
- In a Windows Forms project, write `MeGUI.Form` in full, because `Form` is also the window of Windows Forms.

## Draw the window in the MeGUI Creator

The Creator has Visual Basic on its Code tab. It writes the program around your form:

```vb
Imports MeGUI

Module Program
    Sub Main()
        Dim form = MeGUI.Form.Load("sign_in.megui")
        form.Run(Sub()
            If form.Event("ok") Then
                ' Button "Sign in" was clicked
            End If
        End Sub)
    End Sub
End Module
```

It is part of the [desktop version](https://github.com/taithedev/MeGUI/tree/feature/megui-pro).

`dotnet run --project tests` runs the tests without a window. They were run on Windows with .NET 8.

## License

MIT
