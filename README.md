# MeGUI

A modern GUI library for tools, games and dashboards. It looks finished from the first line: 316 themes, 182 backgrounds, liquid glass, 913 icons, 200 finished forms and blocks, sound, music, animation, bloom, docking, charts, a node editor, a timeline, undo and a command palette are built in. Write the interface in code, or draw it in MeGUI Hub.

![Liquid glass](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/liquid.png)

## Pick your language

**We recommend [Rust](https://github.com/taithedev/MeGUI/tree/rust) or [C++](https://github.com/taithedev/MeGUI/tree/cpp).** They have the least overhead, build into a single program, and draw inside your own engine. New to both? Rust catches more mistakes while compiling. C++ is the core itself, so it gets everything first.

| Language | Branch | Start |
|---|---|---|
| ⭐ **Rust** | [`rust`](https://github.com/taithedev/MeGUI/tree/rust) | Cargo git dependency |
| ⭐ **C++17** and C | [`cpp`](https://github.com/taithedev/MeGUI/tree/cpp) | CMake `FetchContent`, or NuGet for Visual Studio. Also runs in web pages |
| C#: .NET Core 3 to .NET 10, .NET Framework 4.7.2+ | [`csharp`](https://github.com/taithedev/MeGUI/tree/csharp) | NuGet, or add the project to your solution |
| F#: .NET 8+ | [`fsharp`](https://github.com/taithedev/MeGUI/tree/fsharp) | Clone it and add the project |
| Visual Basic: .NET Core 3+, .NET Framework 4.7.2+ | [`visual-basic`](https://github.com/taithedev/MeGUI/tree/visual-basic) | NuGet package in the branch |
| PowerShell 7.4+ and Windows PowerShell 5.1 | [`powershell`](https://github.com/taithedev/MeGUI/tree/powershell) | Copy one folder beside your script |
| Python 3.10+ | [`python`](https://github.com/taithedev/MeGUI/tree/python) | `pip install` from GitHub |
| JavaScript and TypeScript, Node.js 18+ and web pages | [`javascript`](https://github.com/taithedev/MeGUI/tree/javascript) | `npm install` from GitHub |
| Java 22+ | [`java`](https://github.com/taithedev/MeGUI/tree/java) | Maven |
| Lua 5.1 to 5.4, LuaJIT | [`lua`](https://github.com/taithedev/MeGUI/tree/lua) | `bin/megui.exe your.lua` |
| **Unity** 2022.3+ | [`unity`](https://github.com/taithedev/MeGUI/tree/unity) | Package Manager: tarball or git URL. With prefabs, themes, interfaces in the 3D world and a sample game |
| **Roblox** (Luau) | [`luau`](https://github.com/taithedev/MeGUI/tree/luau) | Insert `MeGUI.rbxm` in Studio, or Rojo. With a game kit, 200 presets and a Studio plugin |

Each branch has a guide, examples and tests. All but Roblox share one core, so they look the same and have the same controls and effects. Roblox runs no outside code, so that version is written in Luau: it has the same themes except the glass ones, the same icons and form files, but fewer controls and no bending glass.

**Visual Studio:** the [releases](https://github.com/taithedev/MeGUI/releases) have a NuGet package for C++ (`MeGUI.Cpp`) and one for C# (`MeGUI.Net`). The guides of both branches say how to add them.

Using another language? Any language that can call C can use the functions in [`megui.h`](https://github.com/taithedev/MeGUI/blob/cpp/include/megui.h).

## Draw it in MeGUI Hub

Download `megui_hub.exe` from the [releases](https://github.com/taithedev/MeGUI/releases). Drag controls onto a form, set how they look, animate them on a timeline, and join several pages into one project. Start from 119 finished forms and 81 blocks. Up to 3 people can work on one form at the same time.

![MeGUI Hub](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/creator.png)

- **Marketplace:** use forms other people shared, and share your own.
- **AI:** `megui_mcp` lets Claude, ChatGPT, Gemini and GitHub Copilot work on your forms.
- **Your own look:** make themes and backgrounds with sliders or code.

[The guide](https://github.com/taithedev/MeGUI/tree/cpp#megui-hub-1) explains all of it. MeGUI and the Hub are free. MeGUI Pro has 62 more icons, 32 more sounds, 5 people in one form and 500 forms online.

**Or write it.** In the Write tab you type or paste code and the form appears beside it, laid out for you. It reads MeGUI code in all its languages, Dear ImGui calls, and short lines such as `button("Save", "check", accent)`. Calls it does not know are skipped and named.

![The Write tab](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/designer-write.png)

**Inside Visual Studio 2022 and 2026.** Close Visual Studio, download `MeGUI.Designer.vsix` from the [releases](https://github.com/taithedev/MeGUI/releases) and double-click it. After that, `.megui` files open in the designer as a tab, and Visual Studio's own Save, Save All and close question work with them. To start a form, choose **Add > New Item > MeGUI Form**: you get the form, and a script beside it for your functions. F7 opens the function of the selected control. From 1.14 on, Visual Studio finds new versions by itself. The designer opens the same files as MeGUI Hub.

The Code tab writes the finished program in C++, C, C#, Rust, Lua, Python, JavaScript, TypeScript, Java, F#, Visual Basic, PowerShell, Unity or Roblox Luau. The form itself is a small text file that every version of MeGUI opens. For C# there is also a [Visual Studio template](https://github.com/taithedev/MeGUI/tree/visual-studio-template) with ten finished programs.

![The Code tab](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/designer-code.png)

## In a web page

C++ programs and the JavaScript version also run in a browser, drawn with WebGL 2, with touch, sound and liquid glass. The [C++ guide](https://github.com/taithedev/MeGUI/tree/cpp#add-it-to-your-project) and the [JavaScript guide](https://github.com/taithedev/MeGUI/tree/javascript#in-a-web-page) show how.

## Let people make it theirs

One call, `ui::look()`, gives the people who use your program controls for theme, colors, size, corners, glass, motion and sounds. Their choice is saved, stays on top of your theme, and text stays readable on any color they pick. It works in every language.

![The look controls](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/look.png)

## The same slider in every language

| | |
|---|---|
| Rust | `ui.slider("Volume", &mut volume, 0.0..=1.0);` |
| C++ | `ui::slider("Volume", volume, 0, 1);` |
| C# | `Ui.Slider("Volume", ref volume, 0, 1);` |
| F# | `volume <- ui.slider("Volume", volume, 0f, 1f)` |
| Visual Basic | `Ui.Slider("Volume", volume, 0F, 1F)` |
| PowerShell | `$volume = ui.slider 'Volume' $volume 0 1` |
| Python | `volume = ui.slider("Volume", volume, 0, 1)` |
| JavaScript | `volume = ui.slider("Volume", volume, 0, 1);` |
| Java | `volume = slider("Volume", volume, 0, 1);` |
| Lua | `volume = ui.slider("Volume", volume, 0, 1)` |
| Unity | `Ui.Slider("Volume", ref volume, 0, 1);` |
| Roblox | `card:slider("Volume", { max = 1, value = 0.6 })` |

## A game in Unity

![The sample game](https://raw.githubusercontent.com/taithedev/MeGUI/unity/docs~/game.png)

Menu, HUD, bag, conversations, console and loading screen are finished prefabs in the [Unity version](https://github.com/taithedev/MeGUI/tree/unity).

![Interfaces in the 3D world](https://raw.githubusercontent.com/taithedev/MeGUI/unity/docs~/world.png)

Interfaces can be in the 3D world too, any number at once: flat or bent panels, windows in the air, names over heads, or your own models.

## Previews

The examples rendered every picture.

| | |
|---|---|
| ![Glass](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/glass.png) Glass you can tune | ![Light glass](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/liquid-light.png) `liquid light` with tiles, chips, rings and a tab bar |
| ![Styles](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/styles.png) `liquid light`, corners and styles of your own | ![Motion](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/motion.png) Animation, bloom and effects |
| ![Icons](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/icons.png) 913 icons | ![Sounds](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/sounds.png) Built-in sounds and a visualizer |
| ![Nodes](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/nodes.png) Node editor with controls inside the nodes | ![Timeline](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/timeline.png) Timeline, curves, knobs and vectors |
| ![Charts](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/charts.png) Charts you pan and zoom | ![Table](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/table.png) Tables with controls and movable columns |
| ![Command palette](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/palette.png) Command palette on Ctrl+K | ![Frost](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/frost.png) `frost` glass |
| ![Separate windows](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/windows.png) Drag panels out of the app into desktop windows of their own | ![Docking](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/docking.png) Docking: drag a tab to move, split or float a panel |
| ![Nord](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/nord.png) `nord` | ![Cyber](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/cyber.png) `cyber` |
| ![Ocean](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/ocean.png) `ocean` | ![Violet](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/violet.png) `violet` with snow and lights |
| ![Crimson](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/crimson.png) `crimson` with a code editor | ![Eclipse](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/eclipse.png) `eclipse` |
| ![Burst](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/burst.png) Button effects and confetti | ![Emerald](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/emerald.png) `emerald` dashboard |
| ![Python](https://raw.githubusercontent.com/taithedev/MeGUI/python/docs/previews/training.png) Made with Python | ![JavaScript](https://raw.githubusercontent.com/taithedev/MeGUI/javascript/docs/previews/monitor.png) Made with JavaScript |
| ![Unity](https://raw.githubusercontent.com/taithedev/MeGUI/unity/docs~/glass.png) Glass over a Unity game | ![Unity form](https://raw.githubusercontent.com/taithedev/MeGUI/unity/docs~/form.png) A designer form in Unity |
| ![Java](https://raw.githubusercontent.com/taithedev/MeGUI/java/docs/previews/warehouse.png) Made with Java | ![Light](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/light.png) `light` |

## MeGUI or Dear ImGui?

| Built in | MeGUI | [Dear ImGui](https://github.com/ocornut/imgui) |
|---|---|---|
| Visual designer that writes the code | Yes | Separate projects |
| Themes, icons, shadows and glass | Yes | You style it yourself |
| A page where users change the look themselves | Yes | You write it |
| Liquid glass that bends what is behind it | Yes | No |
| Sound, also for the controls | Yes | No |
| Animation, springs and transitions | Yes | No |
| Bloom, animated backgrounds, your own shader effects | Yes | No |
| Charts, node editor, timeline, curve editor | Yes | Separate projects, such as ImPlot and imnodes |
| Undo and redo for every control | Yes | Inside text fields only |
| Command palette, date picker, Markdown | Yes | Separate projects |
| Resizable, movable and hideable table columns | Yes | Yes |
| Gamepad | Yes | Yes |
| Page layout, settings search, saved values | Yes | You write these |
| Docking | Yes | Yes, in the docking branch |
| Vulkan, Direct3D 11, Direct3D 12 and OpenGL | Yes | Yes |
| Runs in a web page | Yes | Yes |
| Panels as separate desktop windows, with tabs and splits | Yes | Yes, in the docking branch |
| Metal | Connect it yourself | Yes |
| Track record | New | Over ten years in production |

Choose MeGUI for a polished look with little code. Choose Dear ImGui if you need a ready-made Metal renderer or its long track record. The [C++ guide](https://github.com/taithedev/MeGUI/tree/cpp#how-it-differs-from-dear-imgui) has the full comparison.

## License

MIT. Bundled third-party files are listed in each branch's `LICENSE`.
