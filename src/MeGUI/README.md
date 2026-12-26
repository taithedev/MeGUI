# MeGUI for .NET

A modern immediate-mode GUI. You write plain code each frame, and it looks finished without styling work.

![Liquid glass](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/liquid.png)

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

`using` closes each part for you. There is nothing else to install: the native library for your platform comes with the package.

- .NET 8 or newer, also with Native AOT
- Windows (x64, x86, ARM64), Linux (x64, ARM64) and macOS (Apple silicon, Intel)
- Finished themes and liquid glass, 913 icons, charts, node editor, timeline, docking, separate windows, sound

Guide and examples: https://github.com/taithedev/MeGUI/tree/csharp
