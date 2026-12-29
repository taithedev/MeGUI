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

**With NuGet, in Visual Studio or any other editor.** Download `MeGUI.Net.1.14.0.nupkg` from the [releases](https://github.com/taithedev/MeGUI/releases) into a folder, then make that folder a package source and add the package:

```sh
dotnet nuget add source C:/packages --name MeGUI
dotnet add package MeGUI.Net
```

In Visual Studio the source goes under **Tools > Options > NuGet Package Manager > Package Sources**. The package then shows up in **Manage NuGet Packages** when you choose that source. It has the native library for Windows (x64, x86, ARM64), Linux (x64, ARM64) and macOS (Apple silicon, Intel).

**From source:**

```sh
git clone -b csharp https://github.com/taithedev/MeGUI
dotnet add reference MeGUI/src/MeGUI/MeGUI.csproj
```

The repository has the native library for **Windows x64**. On other platforms, build it once with CMake and a C++ compiler: `tools/build-native.sh`. On Linux, install `xorg-dev libwayland-dev libxkbcommon-dev` first.

You need OpenGL 3.3 and one of these:

| .NET | |
|---|---|
| .NET 8, 9, 10 | Everything |
| .NET Core 3, .NET 5, 6, 7 | Everything |
| .NET Framework 4.7.2, 4.8 | Windows only. Where other versions take spans, it takes arrays. Dates are `DateTime` |

The project needs C# 7.3 or newer, which every one of them has. On .NET Framework the native library is copied next to your program, for "Any CPU" too.

Try the examples:

```sh
dotnet run --project examples/Hello
dotnet run --project examples/Showcase
```

## What it looks like

| | |
|---|---|
| ![Dashboard](docs/previews/dashboard.png) | ![Editor](docs/previews/editor.png) |

## Draw the window in MeGUI Hub

In MeGUI Hub you drag controls onto a form, set their text, icon, values and anchors, and save. For Windows it is `megui_hub.exe` in the [releases](https://github.com/taithedev/MeGUI/releases); elsewhere you build it from the [desktop version](https://github.com/taithedev/MeGUI/tree/cpp).

![MeGUI Hub](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/creator.png)

**Start from something finished.** 119 whole forms and 81 blocks are built in, and in the Marketplace you find forms of other people. One file can hold many **pages**, and shapes, drawings and controls can be **animated** on a timeline.

**Or write it.** In the Write tab you type or paste code and the form appears beside it, laid out for you. It reads MeGUI code in all its languages, Dear ImGui calls, and short lines such as `button("Save", "check", accent)`. Calls it does not know are skipped and named.

![The Write tab](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/designer-write.png)

**Make it look the way you want.** Each control, and the form itself, has an opacity, its own colors, corners, border, shadow and text size. Controls can glow, shine and enter with a motion. The background comes from a gallery of 182.

**Work on it together.** Press Share, and up to 2 others can join, or 4 with MeGUI Pro, with the invitation you send them. You see each other's mouse and selection and what everybody is doing. MeGUI Hub can also do it from anywhere, over your router or a relay. Everything is encrypted with the code in the invitation, so send it only to people you trust. Your own program can share a form too:

```csharp
var form = Form.Load("window.megui");
string invitation = form.Host("Ada");                // send this text to up to 2 others
// on the other computers: form.Join(invitation, "Grace");
foreach (var (name, doing) in form.Members) Ui.Person(name, doing, Presence.Online);
```

![Four people in one form](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/designer-together.png)

**Inside Visual Studio 2022 and 2026.** Close Visual Studio, download `MeGUI.Designer.vsix` from the [releases](https://github.com/taithedev/MeGUI/releases) and double-click it. After that, `.megui` files open in the designer as a tab, and Visual Studio's own Save, Save All and close question work with them. To start a form, add a new text file and name it with the ending `.megui`. The app and the extension are the same designer.

The Code tab writes the C# program around your form:

```csharp
using MeGUI;

var form = Form.Load("sign_in.megui");
form.Run(() =>
{
    if (form.Event("user"))
    {
        // Text box "Name" was changed
        string text = form.Text("user");
    }
    if (form.Event("remember"))
    {
        // Switch "Remember me" was changed
        bool on = form.On("remember");
    }
    if (form.Event("ok"))
    {
        // Button "Sign in" was clicked
    }
});
```

- The form is a small text file, `sign_in.megui`. While your program runs, it shows changes as soon as you save them in the designer. The Code tab can also put the form inside the program, so there is no file to ship.
- Anchors keep edges in place when the window is resized. Cards and tabs hold other controls.
- Change a form while it runs with `form.Set(name, value)`, `form.Enable(name, on)`, `form.SetProperty(name, "text", "…")`.
- `form.Show()` draws the form inside a window you wrote yourself, next to other controls.
- The same file opens in every language of MeGUI, in Unity and in Roblox.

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
Ui.Theme("violet");        // ocean violet rose frost crimson eclipse lunar emerald graphite light liquid "liquid light"
                           // nord dracula gruvbox solarized "solarized light" catppuccin tokyo midnight sunset forest coffee
                           // sakura mint paper lavender cyber terminal contrast "contrast light" "liquid rose"
Ui.Accent(0x22C55EFF);     // 0xRRGGBBAA
Ui.Background("aurora");   // every frame. 150 to choose from: galaxy ocean matrix plasma ... see Ui.Backgrounds
```

**Let people change the look themselves**

One call gives the people who use your program controls for its theme, colors, text size, corners, glass, motion and sounds. What they pick lies on top of your own theme and is saved for the next start. Text and fields follow the chosen colors, so everything stays readable.

![The look controls](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/look.png)

```csharp
Ui.LookFile(Ui.UserFile("My app", "look.txt"));      // once before the start: restores and saves the choice
Ui.LookThemes("ocean", "nord", "paper");             // offer only these themes

Ui.Look();                                           // the controls, for example on a settings page
Ui.LookButton(LookParts.Theme | LookParts.Accent);   // or a small button for the header that shows them
```

Name only some parts to offer less. The parts are theme, accent, colors, size, shape, glass, motion, sound and share. "Share" copies and pastes the look as text.

**Glass, sound and styles of your own**

![Liquid glass](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/liquid.png)

```csharp
Ui.Theme("liquid");                                 // windows, menus, switches and tabs are glass
Ui.Button("Glass", ButtonStyle.Glass, "sparkles");  // or a single button, with any theme
using (Ui.Glass("player", 56))                      // a bar of glass
    if (Ui.IconButton("play", "play", "Play")) Ui.Play("click");

Ui.ThemeMetric(Metric.WindowRadius, 28);            // the whole app
using (Ui.Style(ThemeColor.Accent, 0xFF7A3DFF))     // only what is inside
using (Ui.Style(Metric.ButtonRadius, 4))
    Ui.Button("Only this one");
Ui.Corners(22, 4, 22, 4);                           // of the next window, card or button
Ui.Button("Leaf");
Ui.SaveTheme("mine.txt");                           // and LoadTheme reads it back

Ui.UiSounds(0.5f);                                  // the controls make sounds
Ui.Play("success");                                 // 61 are built in
Ui.CreateTone("beep", Wave.Triangle, 440, 880, 0.1f);
int hum = Ui.PlayLoop("beep", volume: 0.8f, pan: -1);
Ui.StopSound(hum, fadeSeconds: 0.3f);
Ui.Visualizer("spectrum");
```

The glass bends whatever is behind it, so give the app a background. `ThemeEditor` shows every color and size as controls. The sound output has been tested on Windows. On macOS and Linux it is new.

**Parts of pages**

```csharp
Ui.Alert("Update ready", "Restart to use it.");
Ui.Person("Ada Lovelace", "Engineer", Presence.Online);
Ui.Steps("order", ref step, "Cart", "Address", "Done");
Ui.Pages("results", ref page, 20);                           // 1 2 3 ... 20
Ui.KeyCaps("Ctrl+K", "Search");
using (var more = Ui.Fold("More options", ref open)) if (more.Open) Ui.Toggle("Beta", ref beta);
if (loading) Ui.Skeleton(SkeletonKind.Person);               // holds the place until it is there
if (items.Count == 0) Ui.Empty("inbox", "Nothing here yet", "What you add shows up here.");
```

Also `Ui.Avatar`, `Ui.Avatars` and `Ui.Breadcrumbs`.

**Phone-style controls, and 913 icons**

```csharp
using (Ui.Row(2))
{
    Ui.Tile("Wi-Fi", "wifi", ref wifi, "Home");              // large switches
    Ui.Tile("Focus", "moon", ref focus);
}
Ui.Chips("Genres", ref genres, "Calm", "Party", "Sleep");    // one bit for each
Ui.Rating("Your rating", ref stars);
Ui.Rings("activity", 130, ("Move", 0.8f), ("Stand", 0.5f));  // 1 is a full round
Ui.IconPicker("Cover", ref cover);                           // all icons, with a search
Ui.Button("Saved", icon: "folder+check");                    // any icon with a sign on it
Ui.TabBar("bar", ref page, ("Home", "home"), ("Music", "music")); // after the content
```

The signs are `plus`, `minus`, `x`, `check`, `alert`, `up`, `down`, `clock` and `off`, which crosses the icon out.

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

**Codes, prices, chats and games**

```csharp
Ui.Segmented("View", ref view, "Day", "Week", "Month");
Ui.Pin("Code", ref code, 6);
Ui.Password("New password", ref secret);                    // with an eye, and how good it is
if (Ui.Hold("Hold to delete", "trash")) Erase();
if (Ui.Price("Pro", "$20", "a month", "Take it", "", "5 people", "More icons")) Buy();
Ui.Bubble("Are you coming?", false, "Ada", "10:24");        // true: a bubble of yours
Ui.Qr("Scan me", "https://example.com");
Ui.Health("Health", 72);
Ui.Slots("Bag", new[] { "sword", "", "heart" }, ref item, 0, new[] { 1, 0, 5 });
Ui.Radar("Skills", new[] { "Speed", "Power", "Luck" }, new float[] { 3, 5, 2 });
```

![New controls](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/more.png)

Also `Ui.Clock`, `Ui.Calendar`, `Ui.Joystick`, `Ui.Countdown`, `Ui.Ticker`, `Ui.Activity`, `Ui.Faq`, `Ui.Equalizer` and `Ui.Levels`.

**Music and sounds without files**

```csharp
Ui.Soundtrack("lofi", .4f);      // 43 of them, see Ui.Soundtracks. "" is silence
Ui.SoundPack("glass");           // other sounds for all controls
Ui.Play("coin");                 // 61 are built in, see Ui.Sounds
```

**Presets, animations and pages**

```csharp
var preset = Ui.Presets.First(p => p.Name == "Create an account");
var form = Form.Parse("account", preset.Text);

form.Play("bye");                          // an animation you made in MeGUI Hub
if (form.Event("home/start")) Begin();     // a project: the control "start" on the page "home"
```

**New in 1.14**

```cs
Ui.Stepper("Tickets", ref tickets, 1, 9);                    // also Like, Swatches, Compass, Battery, Wheel, Carousel, Trend, Quote, CodeBox
Ui.Model("Shape", ModelShape.Knot, ref turn);                // 3D, turned with the mouse
using (Ui.Mask(MaskShape.Heart)) Ui.Image(photo, 200, 200);  // cut to a shape, or faded out at its sides
Ui.MicrophoneButton("Microphone", ref listens);              // nothing listens before that. Nothing is stored or sent
if (Ui.Voice("You")) { }                                     // shows who speaks. Give it a level for other people
Ui.BloomPreset("neon"); Ui.GlassPreset("frosted");
```

There are 316 themes, 182 backgrounds and 200 presets: 119 whole forms and 81 blocks to insert into your own.

**Charts, nodes, commands and undo**

![Node editor](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/nodes.png)

```csharp
Ui.UndoKeys();                                           // Ctrl+Z and Ctrl+Y for every control
using (var p = Ui.Palette("Type a command"))             // opens with Ctrl+K
    if (p && Ui.Command("Save", "save", "Ctrl+S")) Save();

using (Ui.Chart("sales"))                                // drag to pan, wheel to zoom
{
    Ui.AxisX("Day");
    Ui.Plot(Series.Area, "Visits", visits);              // Line, Area, Bars, Scatter
}

bool made = Ui.Nodes("graph", 0, () =>
{
    foreach (var n in nodes)
        n.Deleted = Ui.Node(n.Id, n.Name, "layers", ref n.Position, 190, () =>
        {
            Ui.NodeInput(n.Id * 10, "In");
            Ui.Slider("Amount", ref n.Amount, 0, 1);     // any control
            Ui.NodeOutput(n.Id * 10 + 1, "Out");
        });
    foreach (var l in links) Ui.NodeLink(l.Id, l.From, l.To);
}, out int from, out int to);
if (made) links.Add(new Link(from, to));
```

Also new: `Canvas`, `Curve`, `Timeline`, `Donut`, `Heatmap`, `CellControl`, `MultiSelect`, `Date`, `Knob`, `Vector`, `InputSuggest`, `Submenu`, `Markdown`, `Inspector` and `ThemeEditor`.

**Save and restore every control**

```csharp
Ui.SaveState("settings.state");
Ui.LoadState("settings.state");
```

A control takes its saved value the next time it is shown. Passwords are never saved.

## Good to know

- Keyboard and gamepad: Tab, the arrow keys or the D-pad move, Space, Enter or A activate, Esc or B goes back. `AppFlags.NoGamepad` turns the gamepad off.
- Controls work on local variables and fields. C# does not allow `ref` on a property, so copy it to a local first.
- Call MeGUI from one thread.
- `Native` exposes the whole C API one to one. `tools/bindgen.mjs` generates it from `native/include/megui.h`.
- Slider formats use C style, such as `"%.0f%%"`.
- Drag a panel or floating window over the edge of the app and it becomes a desktop window of its own. It can hold tabs and splits, just like the app. Drop it inside the app to bring it back. A panel with `DockSide.Outside` starts as one, `DockSide.Below` after it puts the next panel under it in the same window, and `AppFlags.SingleWindow` turns this off. On Wayland everything stays inside.

## License

MIT. The Inter font is under the SIL Open Font License, and stb_truetype is public domain.
