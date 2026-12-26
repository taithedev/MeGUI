# MeGUI for C++

A modern immediate-mode GUI. You write plain code each frame, and it looks finished without styling work.

![Ocean theme](docs/previews/ocean.png)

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

## Add it to your project

```cmake
include(FetchContent)
FetchContent_Declare(megui GIT_REPOSITORY https://github.com/taithedev/MeGUI GIT_TAG cpp)
FetchContent_MakeAvailable(megui)
target_link_libraries(your_app PRIVATE megui)
```

You need CMake 3.16, a C++17 compiler and OpenGL 3.3. GLFW is downloaded by the build. On Linux, install `xorg-dev libwayland-dev libxkbcommon-dev` first.

To try the examples:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

This builds `megui_hello`, `megui_showcase` (every control and theme) and `megui_editor` (a game-editor layout).

## What you get

| | |
|---|---|
| ![Violet](docs/previews/violet.png) `violet`, stacked sidebar, `snow` and `lights` | ![Frost](docs/previews/frost.png) `frost`, glass that blurs what is behind it |
| ![Crimson](docs/previews/crimson.png) `crimson`, code editor and log | ![Eclipse](docs/previews/eclipse.png) `eclipse` window effect |
| ![Rose](docs/previews/rose.png) `rose`, every input control | ![Emerald](docs/previews/emerald.png) `emerald`, dashboard |
| ![Editor](docs/previews/editor.png) `graphite`, resizable panes | ![Light](docs/previews/light.png) `light` |
| ![Color picker](docs/previews/color.png) Color picker | ![Loader](docs/previews/loader.png) Loading screen, theme `lunar` |

- **Structure:** windows, three sidebar styles, header, tabs, search, footer, scrolling content, columns, cards, panels, split panes
- **Controls:** toggle, checkbox, radio, slider, range, number, combo, multi-select, text input, password, code editor, key binding, color picker, buttons
- **Data:** line and bar charts, gauges, stat tiles, sortable tables, trees, logs
- **Feedback:** notifications, modals, context menus, tooltips, progress, loading screens
- **Look:** 10 themes that cross-fade, one-line accent colors, 7 animated effects, 70+ vector icons, plus any 24x24 SVG path you register

## How it differs from Dear ImGui

| | MeGUI | Dear ImGui |
|---|---|---|
| Default look | Themes, icons, shadows, glass and animation built in | A plain debug look that you style yourself |
| Page layout | Sidebar, header, cards and columns built in | You position these yourself |
| Rounded shapes and shadows | Drawn per pixel in the shader, sharp at any zoom | Triangles, no built-in soft shadows |
| Two controls with one label | Just works | Needs `##id` |
| Saving values | `save_state` and `load_state` cover every control | Window layout only, values are up to you |
| Settings search | `filter("text")` hides what does not match | Helper type, applied by hand |
| Languages | C++, C#, Rust, Lua and Luau from this project | C++, with community bindings |
| Docking and separate OS windows | **Not available.** Split panes only | Yes, in the docking branch |
| Rendering backends | OpenGL 3.3 only | Many, including DirectX, Vulkan and Metal |
| Track record | New | Used in production for over ten years |

If you need docking, DirectX or Vulkan, choose Dear ImGui.

## Common tasks

**Look**

```cpp
ui::theme("violet");          // ocean violet rose frost crimson eclipse lunar emerald graphite light
ui::accent(0x22C55EFF);       // 0xRRGGBBAA
ui::background("aurora");     // aurora silk eclipse stars particles snow lights
ui::window_effect("snow");    // inside the current window
mg_zoom(1.25f);
```

**A page with navigation**

```cpp
static int page = 0;
ui::window("App", 900, 600, [&] {
    ui::sidebar([&] {
        ui::brand("NOVA", "v1.0", "planet");
        ui::nav("Home", "home", page, 0);
        ui::nav("Settings", "settings", page, 1);
        ui::sidebar_bottom();
        ui::profile("taithedev", "Pro plan");
    });
    ui::content([&] { page == 0 ? home() : settings(); });
});
```

**Extra options behind a gear, and a context menu**

```cpp
ui::toggle("Custom view", on);
ui::settings([&] { ui::slider("Offset", offset, 0, 4); });
ui::context_menu("view", [&] { if (ui::button("Reset")) offset = 0; });
```

**Save and restore**

```cpp
ui::save_state("settings.state");
ui::load_state("settings.state");
```

Each control takes its saved value the next time it is shown, so a page you have not opened yet still has its old values in your variables. Passwords are never saved.

**Your own icon or widget**

```cpp
mg_icon_register("bolt", "M13 2L4 14H11L10 22L20 9H13Z");

float r[4];
int state = mg_item("knob", 60, 60, r);
mg_draw_circle(r[0] + 30, r[1] + 30, 28, state & MG_ITEM_HOVERED ? 0x7C6CF0FF : 0x3A3A44FF);
```

**Inside your own OpenGL program**

```cpp
mg_embed_init(my_get_proc_address);
// each frame
mg_input_mouse(x, y);
mg_frame_begin(width, height, dpi_scale, dt);
/* your UI */
mg_frame_end();               // draws, then restores your OpenGL state
```

Build with `-DMEGUI_APP=OFF` to leave GLFW out.

## Good to know

- Keyboard: Tab and Shift+Tab move, Space and Enter activate, arrows adjust sliders, Esc closes popups, Ctrl+F focuses the search field.
- Double-click a slider's number to type a value.
- Call MeGUI from one thread.
- The built-in font covers Latin, Greek and Cyrillic. For other scripts call `mg_font_fallback("path/to/font.ttf")`. Right-to-left and complex text shaping are not supported.
- The full API is in [`include/megui.h`](include/megui.h) and [`include/megui.hpp`](include/megui.hpp).

## License

MIT. The Inter font is under the SIL Open Font License, and stb_truetype is public domain.
