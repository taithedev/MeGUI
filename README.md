# MeGUI for C#

A modern immediate-mode GUI for .NET. You write plain code each frame, and it looks finished without styling work.

![Audio settings page](docs/previews/audio.png)

```csharp
using MeGUI;

bool enabled = true;
float volume = 0.6f;

Ui.Run("Hello MeGUI", 460, 380, () =>
{
    using var window = Ui.Window("Hello");
    using (Ui.Content())
    using (Ui.Card("Sound", "volume", ref enabled))
        Ui.Slider("Volume", ref volume, 0, 1);
});
```

`using` closes each part for you.

## Add it to your project

```sh
git clone -b csharp https://github.com/taithedev/MeGUI
dotnet add reference MeGUI/src/MeGUI/MeGUI.csproj
```

You need .NET 8 or newer and OpenGL 3.3. The native library for **Windows x64** is included. On **Linux and macOS**, build it once with CMake and a C++ compiler:

```sh
tools/build-native.sh
```

On Linux, install `xorg-dev libwayland-dev libxkbcommon-dev` first. For Windows on Arm, build `native/` yourself with `-DMEGUI_SHARED=ON -DMEGUI_OUTPUT_NAME=megui_native`.

Try the examples:

```sh
dotnet run --project examples/Hello
dotnet run --project examples/Showcase
```

## What it looks like

| | |
|---|---|
| ![Dashboard](docs/previews/dashboard.png) | ![Editor](docs/previews/editor.png) |

## Common tasks

**Navigation with an enum**

```csharp
using (Ui.Sidebar())
{
    Ui.Brand("NOVA", "v1.0", "planet");
    Ui.Nav("Home", "home", ref page, Page.Home);
    Ui.Nav("Settings", "settings", ref page, Page.Settings);
}
```

**Pick an enum value**

```csharp
Ui.Combo("Quality", ref quality);   // lists every value of the enum
```

**Popups, dialogs and extra options.** These can be closed, so check them first:

```csharp
Ui.Toggle("Custom view", ref on);
using (var more = Ui.Settings())
    if (more) Ui.Slider("Offset", ref offset, 0, 4);

if (Ui.Button("Delete")) Ui.OpenModal("delete");
using (var modal = Ui.Modal("delete", "Delete this file?"))
    if (modal && Ui.Button("Delete", ButtonStyle.Danger)) Ui.ClosePopup();
```

**Look**

```csharp
Ui.Theme("violet");        // ocean violet rose frost crimson eclipse lunar emerald graphite light
Ui.Accent(0x22C55EFF);     // 0xRRGGBBAA
Ui.Background("aurora");   // aurora silk eclipse waves grid nebula stars particles fireflies snow rain confetti lights
```

**Docking.** People drag the tabs to move, split or float the panels, also out of the app window:

```csharp
using (Ui.Dock("workspace"))
{
    using (var p = Ui.DockPanel("Viewport", "camera")) if (p) Viewport();
    using (var p = Ui.DockPanel("Scene", "layers", DockSide.Left, 0.2f)) if (p) Scene();
    using (var p = Ui.DockPanel("Console", "terminal", ref open, DockSide.Bottom)) if (p) Console();
}
```

**Bloom, effects and animation**

```csharp
Ui.Bloom(0.7f);                                // accent colors glow, text stays sharp
Ui.PageMotion(Motion.Up);                      // cards enter one by one
if (Ui.Button("Buy")) Ui.Burst("confetti");    // confetti sparks ring
Ui.Effect("shine");                            // on the previous item: glow edge shine pulse ripple
Ui.TextEffect("New season", "shimmer", 22);    // shimmer wave rainbow type gradient

float width = Ui.Animate("width", open ? 240 : 60, 0.3f, Ease.InOut);
float scale = Ui.Spring("scale", hovered ? 1.1f : 1);
```

There are also menus (`Ui.Menu`), drag and drop (`Ui.DragSource`, `Ui.DropTarget`), lists that only draw visible rows (`Ui.List`) and shader backgrounds of your own (`Ui.RegisterEffect`).

**Save and restore every control**

```csharp
Ui.SaveState("settings.state");
Ui.LoadState("settings.state");
```

A control takes its saved value the next time it is shown. Passwords are never saved.

## Good to know

- Controls work on local variables and fields. C# does not allow `ref` on a property, so copy it to a local first.
- Call MeGUI from one thread.
- `Native` exposes the whole C API one to one. `tools/bindgen.mjs` generates it from `native/include/megui.h`.
- Slider formats use C style, such as `"%.0f%%"`.
- Drag a panel or floating window over the edge of the app and it becomes a desktop window of its own. It can hold tabs and splits, just like the app. Drop it inside the app to bring it back. A panel with `DockSide.Outside` starts as one, `DockSide.Below` after it puts the next panel under it in the same window, and `AppFlags.SingleWindow` turns this off. On Wayland everything stays inside.

## License

MIT. The Inter font is under the SIL Open Font License, and stb_truetype is public domain.
