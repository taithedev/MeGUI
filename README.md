# MeGUI

A modern GUI library for tools, games and dashboards. It looks finished from the first line: themes, icons, shadows, glass and animation are built in.

![Ocean theme](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/ocean.png)

## Pick your language

Each language has its own branch with a guide, examples and tests.

| Branch | Use it for | Start |
|---|---|---|
| [`cpp`](https://github.com/taithedev/MeGUI/tree/cpp) | C++17 and C, the core library | CMake `FetchContent` |
| [`csharp`](https://github.com/taithedev/MeGUI/tree/csharp) | .NET 8 and newer | Add the project to your solution |
| [`rust`](https://github.com/taithedev/MeGUI/tree/rust) | Rust | Cargo git dependency |
| [`lua`](https://github.com/taithedev/MeGUI/tree/lua) | Desktop Lua 5.1 to 5.4 and LuaJIT | `bin/megui.exe your.lua` |
| [`luau`](https://github.com/taithedev/MeGUI/tree/luau) | Roblox | Insert `MeGUI.rbxm` |

C++, C#, Rust and Lua share one OpenGL core, so they look the same. The Luau version is written for Roblox with its own UI objects, and uses the same themes and icons.

## Previews

| | |
|---|---|
| ![Violet](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/violet.png) `violet` with snow and lights | ![Frost](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/frost.png) `frost` glass |
| ![Crimson](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/crimson.png) `crimson` with a code editor | ![Eclipse](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/eclipse.png) `eclipse` |
| ![Rose](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/rose.png) `rose`, the input controls | ![Emerald](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/emerald.png) `emerald` dashboard |
| ![Editor](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/editor.png) `graphite`, split panes | ![Light](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/light.png) `light` |
| ![Color picker](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/color.png) Color picker | ![Loading screen](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/loader.png) Loading screen |

## The same slider in every language

```cpp
ui::slider("Volume", volume, 0, 1);                                    // C++
```
```csharp
Ui.Slider("Volume", ref volume, 0, 1);                                 // C#
```
```rust
ui.slider("Volume", &mut volume, 0.0..=1.0);                           // Rust
```
```lua
volume = ui.slider("Volume", volume, 0, 1)                             -- Lua
card:slider("Volume", { max = 1, value = volume, changed = onVolume }) -- Luau, Roblox
```

## MeGUI or Dear ImGui?

Choose MeGUI for a polished look, page layouts, search and saved settings without extra work. Choose [Dear ImGui](https://github.com/ocornut/imgui) if you need docking, separate OS windows, DirectX, Vulkan or Metal, or a library with ten years of production use. MeGUI is new, and its desktop versions draw with OpenGL 3.3 only. The [`cpp` guide](https://github.com/taithedev/MeGUI/tree/cpp#how-it-differs-from-dear-imgui) has the full comparison.

## License

MIT. Bundled third-party files are listed in each branch's `LICENSE`.
