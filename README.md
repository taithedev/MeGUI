# MeGUI

A modern GUI library for tools, games and dashboards. It looks finished from the first line: themes, liquid glass, 913 icons, sound, animation, bloom, docking, charts, a node editor, a timeline, undo and a command palette are built in.

![Liquid glass](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/liquid.png)

## Pick your language

**We recommend [Rust](https://github.com/taithedev/MeGUI/tree/rust) or [C++](https://github.com/taithedev/MeGUI/tree/cpp).** They have the least overhead, build into a single program, and draw inside your own engine. New to both? Rust catches more mistakes while compiling. C++ is the core itself, so it gets everything first.

| Language | Branch | Start |
|---|---|---|
| ⭐ **Rust** | [`rust`](https://github.com/taithedev/MeGUI/tree/rust) | Cargo git dependency |
| ⭐ **C++17** and C | [`cpp`](https://github.com/taithedev/MeGUI/tree/cpp) | CMake `FetchContent`, or NuGet for Visual Studio |
| C#, .NET 8+ | [`csharp`](https://github.com/taithedev/MeGUI/tree/csharp) | NuGet, or add the project to your solution |
| Python 3.10+ | [`python`](https://github.com/taithedev/MeGUI/tree/python) | `pip install` from GitHub |
| JavaScript and TypeScript, Node.js 18+ | [`javascript`](https://github.com/taithedev/MeGUI/tree/javascript) | `npm install` from GitHub |
| Java 22+ | [`java`](https://github.com/taithedev/MeGUI/tree/java) | Maven |
| Lua 5.1 to 5.4, LuaJIT | [`lua`](https://github.com/taithedev/MeGUI/tree/lua) | `bin/megui.exe your.lua` |

Each branch has a guide, examples and tests. All of them share one core, so they look the same and have the same controls and effects. A Roblox (Luau) version is in progress and not published yet.

**Visual Studio:** the [releases](https://github.com/taithedev/MeGUI/releases) have a NuGet package for C++ (`MeGUI.Cpp`) and one for C# (`MeGUI.Net`). The guides of both branches say how to add them.

Using another language? Any language that can call C can use the functions in [`megui.h`](https://github.com/taithedev/MeGUI/blob/cpp/include/megui.h).

## The same slider in every language

| | |
|---|---|
| Rust | `ui.slider("Volume", &mut volume, 0.0..=1.0);` |
| C++ | `ui::slider("Volume", volume, 0, 1);` |
| C# | `Ui.Slider("Volume", ref volume, 0, 1);` |
| Python | `volume = ui.slider("Volume", volume, 0, 1)` |
| JavaScript | `volume = ui.slider("Volume", volume, 0, 1);` |
| Java | `volume = slider("Volume", volume, 0, 1);` |
| Lua | `volume = ui.slider("Volume", volume, 0, 1)` |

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
| ![Ocean](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/ocean.png) `ocean` | ![Violet](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/violet.png) `violet` with snow and lights |
| ![Crimson](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/crimson.png) `crimson` with a code editor | ![Eclipse](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/eclipse.png) `eclipse` |
| ![Burst](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/burst.png) Button effects and confetti | ![Emerald](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/emerald.png) `emerald` dashboard |
| ![Python](https://raw.githubusercontent.com/taithedev/MeGUI/python/docs/previews/training.png) Made with Python | ![JavaScript](https://raw.githubusercontent.com/taithedev/MeGUI/javascript/docs/previews/monitor.png) Made with JavaScript |
| ![Java](https://raw.githubusercontent.com/taithedev/MeGUI/java/docs/previews/warehouse.png) Made with Java | ![Light](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/light.png) `light` |

## MeGUI or Dear ImGui?

| Built in | MeGUI | [Dear ImGui](https://github.com/ocornut/imgui) |
|---|---|---|
| Themes, icons, shadows and glass | Yes | You style it yourself |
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
| Panels as separate desktop windows, with tabs and splits | Yes | Yes, in the docking branch |
| Metal | Connect it yourself | Yes |
| Track record | New | Over ten years in production |

Choose MeGUI for a polished look with little code. Choose Dear ImGui if you need a ready-made Metal renderer or its long track record. The [C++ guide](https://github.com/taithedev/MeGUI/tree/cpp#how-it-differs-from-dear-imgui) has the full comparison.

## License

MIT. Bundled third-party files are listed in each branch's `LICENSE`.
