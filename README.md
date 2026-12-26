# MeGUI

A modern GUI library for tools, games and dashboards. It looks finished from the first line: themes, animation, bloom, docking, icons and glass are built in.

![Animation, bloom and effects](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/motion.png)

## Pick your language

**We recommend [Rust](https://github.com/taithedev/MeGUI/tree/rust) or [C++](https://github.com/taithedev/MeGUI/tree/cpp).** They have the least overhead, build into a single program, and draw inside your own engine. New to both? Rust catches more mistakes while compiling. C++ is the core itself, so it gets everything first.

| | Branch | Use it for | Start |
|---|---|---|---|
| ⭐ | [`rust`](https://github.com/taithedev/MeGUI/tree/rust) | Rust | Cargo git dependency |
| ⭐ | [`cpp`](https://github.com/taithedev/MeGUI/tree/cpp) | C++17 and plain C | CMake `FetchContent` |
| | [`csharp`](https://github.com/taithedev/MeGUI/tree/csharp) | .NET 8 and newer | Add the project to your solution |
| | [`python`](https://github.com/taithedev/MeGUI/tree/python) | Python 3.10 and newer | `pip install "git+https://github.com/taithedev/MeGUI@python"` |
| | [`javascript`](https://github.com/taithedev/MeGUI/tree/javascript) | Node.js 18 and newer, with TypeScript types | `npm install github:taithedev/MeGUI#javascript` |
| | [`java`](https://github.com/taithedev/MeGUI/tree/java) | Java 22 and newer | Maven |
| | [`lua`](https://github.com/taithedev/MeGUI/tree/lua) | Desktop Lua 5.1 to 5.4 and LuaJIT | `bin/megui.exe your.lua` |

Each branch has a guide, examples and tests. All of them share one core, so they look the same and have the same controls and effects. A Roblox (Luau) version is in progress and not published yet.

Using another language? Any language that can call C can use the functions in [`megui.h`](https://github.com/taithedev/MeGUI/blob/cpp/include/megui.h).

## The same slider in every language

```rust
ui.slider("Volume", &mut volume, 0.0..=1.0);                           // Rust
```
```cpp
ui::slider("Volume", volume, 0, 1);                                    // C++
```
```csharp
Ui.Slider("Volume", ref volume, 0, 1);                                 // C#
```
```python
volume = ui.slider("Volume", volume, 0, 1)                             # Python
```
```js
volume = ui.slider("Volume", volume, 0, 1);                            // JavaScript
```
```java
volume = slider("Volume", volume, 0, 1);                               // Java
```
```lua
volume = ui.slider("Volume", volume, 0, 1)                             -- Lua
```

## Previews

The examples rendered every picture.

| | |
|---|---|
| ![Docking](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/docking.png) Docking: drag a tab to move, split or float a panel | ![Ocean](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/ocean.png) `ocean` |
| ![Violet](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/violet.png) `violet` with snow and lights | ![Frost](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/frost.png) `frost` glass |
| ![Crimson](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/crimson.png) `crimson` with a code editor | ![Eclipse](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/eclipse.png) `eclipse` |
| ![Burst](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/burst.png) Button effects and confetti | ![Emerald](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/emerald.png) `emerald` dashboard |
| ![Python](https://raw.githubusercontent.com/taithedev/MeGUI/python/docs/previews/training.png) Made with Python | ![JavaScript](https://raw.githubusercontent.com/taithedev/MeGUI/javascript/docs/previews/monitor.png) Made with JavaScript |
| ![Java](https://raw.githubusercontent.com/taithedev/MeGUI/java/docs/previews/warehouse.png) Made with Java | ![Light](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/light.png) `light` |

## MeGUI or Dear ImGui?

| Built in | MeGUI | [Dear ImGui](https://github.com/ocornut/imgui) |
|---|---|---|
| Themes, icons, shadows and glass | Yes | You style it yourself |
| Animation, springs and transitions | Yes | No |
| Bloom, animated backgrounds, your own shader effects | Yes | No |
| Page layout, settings search, saved values | Yes | You write these |
| Docking | Yes | Yes, in the docking branch |
| Direct3D 11 and OpenGL | Yes | Yes |
| Vulkan, Metal and Direct3D 12 | Connect them yourself | Yes |
| Panels in separate OS windows | **No** | Yes, in the docking branch |
| Track record | New | Over ten years in production |

Choose MeGUI for a polished look with little code. Choose Dear ImGui if you need one of its last three rows today. The [C++ guide](https://github.com/taithedev/MeGUI/tree/cpp#how-it-differs-from-dear-imgui) has the full comparison.

## License

MIT. Bundled third-party files are listed in each branch's `LICENSE`.
