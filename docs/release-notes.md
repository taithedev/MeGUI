**New in 1.11.0: Unity opens the real designer and writes your scripts, 36 more backgrounds, 15 more effects.**

- **Unity: the designer is a program now**, not a window of Unity. It stays open while scripts compile and while the game runs, and what you save shows up in Unity at once.
- **Unity: a form comes with its scripts.** One shows the form, and any number of others have the functions for its controls: `[UIEvent("ok")] void OkClicked()`. Several scripts can handle the same control. "Its function" in the designer opens the right line in your code editor.
- **120 backgrounds.** The new ones are places, energy and abstract patterns: skyline, volcano, fireworks, jellyfish, portal, runes, vortex, caustics, origami, satin and more.
- **20 effects for controls.** New: breathe, neon, rainbow, chase, rings, sparkle, orbit, dash, corners, scan, embers, bubbles, electric, spotlight and burst.
- **13 entrances.** New: drop, bounce, elastic, shrink, rise and glide.
- **For programs that host the designer:** `MG_DESIGNER_SCRIPTS`, `mg_designer_wish`, `mg_form_control` and `mg_form_gives`.

Rust, Python, Java, JavaScript, Lua and Roblox are still at 1.10.0. Forms that use the new backgrounds and effects need 1.11.0 to show them.

| File | For |
|---|---|
| `megui_designer.exe` | The designer as an app, Windows x64 |
| `MeGUI.Designer.vsix` | The designer inside Visual Studio 2022 and 2026: close Visual Studio, double-click the file |
| `com.taithedev.megui-1.11.0.tgz` | Unity: Package Manager > Install package from tarball |
| `MeGUI.Cpp.1.11.0.nupkg`, `MeGUI.Net.1.11.0.nupkg` | Visual Studio, C++ and C# |

Every language has its own [branch](https://github.com/taithedev/MeGUI) with a guide and examples.
