**New in 1.9.0: web pages, more .NET versions, 32 themes, and a look your users can change.**

- **Web.** C++ programs and the JavaScript package run in a browser with WebGL 2, with touch, sound and liquid glass.
- **Your users choose the look.** `ui::look()` shows controls for theme, colors, size, corners, glass, motion and sounds. Their choice is saved and stays on top of your theme.
- **20 new themes**, among them nord, dracula, gruvbox, solarized, catppuccin, tokyo, sakura, cyber, terminal and two with high contrast. That makes 32.
- **.NET.** MeGUI.Net now runs on .NET Framework 4.7.2 and 4.8, .NET Core 3 and .NET 5 to 10.
- **Fixes.** Very quick taps work on every control. A forgotten `end` call, or one too many, no longer breaks the window or crashes: MeGUI closes what is open. Broken sizes, positions and styles are corrected instead of hanging the program. Tables can stand inside tables. On macOS, Command works as Ctrl does elsewhere.

| File | For |
|---|---|
| `megui_designer.exe` | The designer as an app, Windows x64 |
| `MeGUI.Designer.vsix` | The designer inside Visual Studio 2022 and 2026: close Visual Studio, double-click the file |
| `com.taithedev.megui-1.9.0.tgz` | Unity: Package Manager > Install package from tarball |
| `MeGUI.Cpp.1.9.0.nupkg`, `MeGUI.Net.1.9.0.nupkg` | Visual Studio, C++ and C# |

Every language has its own [branch](https://github.com/taithedev/MeGUI) with a guide and examples.
