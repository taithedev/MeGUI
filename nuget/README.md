# MeGUI for C++

A modern immediate-mode GUI. You write plain code each frame, and it looks finished without styling work.

![Liquid glass](https://raw.githubusercontent.com/taithedev/MeGUI/cpp/docs/previews/liquid.png)

```cpp
#include <megui.hpp>
namespace ui = megui;

int main() {
    bool enabled = true;
    float volume = 0.6f;

    return ui::run("Hello MeGUI", 460, 380, [&] {
        ui::window("Hello", [&] {
            ui::content([&] {
                ui::card("Sound", "volume", enabled, [&] {
                    ui::slider("Volume", volume, 0, 1);
                });
            });
        });
    });
}
```

Install the package and build. There is nothing else to set: it adds the include folder, links the library that fits your project (Debug or Release, `/MD` or `/MT`, x64, x86 or ARM64) and uses C++17 if your project has not chosen a standard.

- Visual Studio 2022 or newer, C++ or plain C (`megui.h`)
- OpenGL 3.3, Direct3D 11, Direct3D 12 or Vulkan
- Finished themes and liquid glass, 913 icons, charts, node editor, timeline, docking, separate windows, sound
- Save your source files as UTF-8 and add `/utf-8` to the compiler options if you use text outside English

Guide and examples: https://github.com/taithedev/MeGUI/tree/cpp
