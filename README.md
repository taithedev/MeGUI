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

C++ and [Rust](https://github.com/taithedev/MeGUI/tree/rust) are the recommended languages for MeGUI. This branch is the core that [every other language](https://github.com/taithedev/MeGUI#pick-your-language) uses.

**Plain C** works too: include `megui.h` and call the `mg_` functions, as in [`examples/hello.c`](examples/hello.c).

## Add it to your project

```cmake
include(FetchContent)
FetchContent_Declare(megui GIT_REPOSITORY https://github.com/taithedev/MeGUI GIT_TAG cpp)
FetchContent_MakeAvailable(megui)
target_link_libraries(your_app PRIVATE megui)
```

You need CMake 3.16, a C++17 compiler and OpenGL 3.3, Direct3D 11 or Direct3D 12. GLFW is downloaded by the build. On Linux, install `xorg-dev libwayland-dev libxkbcommon-dev` first.

To try the examples:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

This builds `megui_hello`, `megui_hello_c`, `megui_showcase` (every control, theme and effect), `megui_editor` (a game editor with docking), `megui_studio` (nodes, timeline, charts, tables, command palette) and, on Windows, `megui_direct3d11` and `megui_direct3d12`.

## What you get

| | |
|---|---|
| ![Nodes](docs/previews/nodes.png) Node editor with controls inside the nodes | ![Timeline](docs/previews/timeline.png) Timeline, curves, knobs and vectors |
| ![Charts](docs/previews/charts.png) Charts you pan and zoom, donut, heatmap | ![Table](docs/previews/table.png) Tables with controls. Columns resize, reorder and hide |
| ![Command palette](docs/previews/palette.png) Command palette on Ctrl+K | ![Notes](docs/previews/notes.png) Markdown, dates, suggestions, vertical sliders |
| ![Violet](docs/previews/violet.png) `violet`, stacked sidebar, `snow` and `lights` | ![Frost](docs/previews/frost.png) `frost`, glass that blurs what is behind it |
| ![Crimson](docs/previews/crimson.png) `crimson`, code editor and log | ![Eclipse](docs/previews/eclipse.png) `eclipse` window effect |
| ![Rose](docs/previews/rose.png) `rose`, every input control | ![Emerald](docs/previews/emerald.png) `emerald`, dashboard |
| ![Editor](docs/previews/editor.png) `graphite`, a game editor | ![Light](docs/previews/light.png) `light` |
| ![Separate windows](docs/previews/windows.png) Panels dragged out of the app share a desktop window of their own | ![Docking](docs/previews/docking.png) Docking: drag a tab to move, split or float a panel |
| ![Motion](docs/previews/motion.png) `violet`, animation, bloom and the `waves` background | ![Grid](docs/previews/grid.png) `ocean` with the `grid` background |
| ![Burst](docs/previews/burst.png) Button effects and a confetti burst | ![Color picker](docs/previews/color.png) Color picker |
| ![Loader](docs/previews/loader.png) Loading screen, theme `lunar` | ![Ocean](docs/previews/ocean.png) `ocean` |

- **Structure:** windows, docking, panels as separate desktop windows, three sidebar styles, header, menus and submenus, tabs, search, footer, scrolling content, columns, cards, panels, split panes
- **Controls:** toggle, checkbox, radio, slider, range, number, vectors, knob, vertical slider, combo, multi-select, date, text input, suggestions, password, code editor, key binding, color picker, buttons, drag and drop
- **Tools:** node editor, zoomable canvas, curve editor, timeline, command palette, undo and redo for every control, Markdown, inspector, theme editor
- **Data:** line, area, bar and scatter charts with zoom and a legend, donut, heatmap, gauges, stat tiles, tables with resizable, movable and hideable columns and controls in cells, selecting many rows, trees, logs, lists with a million rows
- **Feedback:** notifications, modals, context menus, tooltips, progress, loading screens
- **Motion:** 7 easing curves, springs, keyframes, entrance transitions, staggered page changes
- **Effects:** bloom, 13 animated backgrounds, your own shader backgrounds, button and text effects, confetti
- **Look:** 10 themes that cross-fade, one-line accent colors, 70+ vector icons, plus any 24x24 SVG path you register

## How it differs from Dear ImGui

| | MeGUI | Dear ImGui |
|---|---|---|
| Default look | Themes, icons, shadows, glass and animation built in | A plain debug look that you style yourself |
| Charts, node editor, timeline, curve editor | Built in | Separate projects, such as ImPlot and imnodes |
| Undo and redo | `undo_keys()` covers every control | Inside text fields only |
| Command palette, date picker, Markdown | Built in | Separate projects |
| Table columns | Resize, reorder, hide, sort, remembered | The same, plus frozen rows and more sizing rules |
| Gamepad | Yes | Yes |
| Tools for developers | Inspector and theme editor | Metrics and debugger, style editor. More detailed |
| Animation | Easing, springs, keyframes, transitions | Not included |
| Bloom and backgrounds | Built in, plus your own shaders | Not included |
| Page layout | Sidebar, header, cards and columns built in | You position these yourself |
| Rounded shapes and shadows | Drawn per pixel in the shader, sharp at any zoom | Triangles, no built-in soft shadows |
| Two controls with one label | Just works | Needs `##id` |
| Saving values | `save_state` and `load_state` cover every control and the dock layout | Window layout only, values are up to you |
| Settings search | `filter("text")` hides what does not match | Helper type, applied by hand |
| Docking | Tabs, splits, floating windows | Yes, in the docking branch |
| Panels as separate desktop windows | Yes, with tabs and splits | Yes, in the docking branch |
| Renderers included | OpenGL 3.3, Direct3D 11 and Direct3D 12. Others through `mg_draw_data` and the supplied shaders | Many, including Vulkan, Metal and DirectX 12 |
| Track record | New | Used in production for over ten years |

Choose Dear ImGui if you need a ready-made Vulkan or Metal renderer.

## Common tasks

**Look**

```cpp
ui::theme("violet");          // ocean violet rose frost crimson eclipse lunar emerald graphite light
ui::accent(0x22C55EFF);       // 0xRRGGBBAA
ui::background("aurora");     // aurora silk eclipse waves grid nebula stars particles fireflies snow rain confetti lights
ui::window_effect("snow");    // inside the current window
mg_zoom(1.25f);
```

**Bloom and effects**

```cpp
ui::bloom(0.7f);                               // accent colors glow, text stays sharp
if (ui::button("Buy", ui::Button::Accent)) ui::burst("confetti");  // confetti sparks ring
ui::effect("shine");                           // on the previous item: glow edge shine pulse ripple
ui::text_effect("New season", "shimmer", 22);  // shimmer wave rainbow type gradient
```

**Animation**

```cpp
float w = ui::animate("width", open ? 240 : 60, 0.3f, ui::Ease::InOut);  // follows its target
float s = ui::spring("scale", hovered ? 1.1f : 1.0f);
ui::motion("intro", ui::Motion::Up, [&] { welcome(); });                 // enters when it first appears
ui::page_motion(ui::Motion::Up);                                         // cards enter one by one on page changes
mg_animations(0);                                                        // reduced motion: jump to the end
```

**Your own shader background**

```cpp
ui::register_effect("ember", R"(
vec3 effect(vec2 uv, float aspect, float time) {
    float n = fbm(uv * 3. + vec2(0., time * .3));
    return mix(BACK, ACCENT, n * uv.y);
}
)");
ui::background("ember");   // the same code runs on OpenGL and Direct3D
```

**Docking**

```cpp
ui::dock("workspace", [&] {
    ui::dock_panel("Viewport", "camera", ui::Dock::Center, 0, viewport);
    ui::dock_panel("Scene", "layers", ui::Dock::Left, 0.2f, scene);
    ui::dock_panel("Console", "terminal", console_open, ui::Dock::Bottom, 0.25f, console);  // with a close button
});
```

Drag a tab onto a button to dock it, onto a tab strip to join it, or anywhere else to float it.

**Separate windows**

Drag a panel or a floating window over the edge of the app and it becomes a desktop window of its own, on any monitor. It holds tabs and splits like the app does: drop another panel on one of its sides. Its menus and tooltips can be larger than it is. Drop it inside the app or on a docking target to bring it back. `save_state` remembers where it was.

```cpp
ui::dock_panel("Inspector", "sliders", ui::Dock::Outside, 0, inspector);  // starts as a separate window
ui::dock_panel("Console", "terminal", ui::Dock::Below, 0.3f, console);     // under it, in the same window
mg_app_open("My app", 1200, 760, MG_APP_SINGLE_WINDOW);                    // or keep everything inside
```

Wayland does not let programs place their windows, so everything stays inside there. This has been tested on Windows. On Linux (X11) and macOS it is new.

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

**Charts**

```cpp
ui::chart("sales", 220, [&] {
    ui::axis_x("Day");
    ui::series(ui::Series::Area, "Visits", visits);     // std::vector<float>. Also Line, Bars, Scatter
    ui::series(ui::Series::Line, "Orders", orders);
});
ui::donut("traffic", {"Search", "Direct", "Mail"}, {46, 28, 9});
```

Drag to pan, use the wheel to zoom, double-click to fit. On a page that scrolls, hold Ctrl to zoom.

**Tables with controls, and selecting many rows**

```cpp
static std::vector<unsigned char> chosen(items.size());
ui::table("items", {"Name", "Price", "Active"}, 0, [&](ui::Sort) {
    for (int i = 0; i < (int)items.size(); i++) {
        bool clicked = ui::table_row(chosen[i]);
        ui::multi_select("items", clicked, i, chosen);   // Ctrl+click, Shift+click, Ctrl+A
        ui::cell(items[i].name);
        ui::cell_control([&] { ui::number("##price", items[i].price); });
        ui::cell_control([&] { ui::toggle("##active", items[i].active); });
    }
});
```

People drag a header to move a column, drag its edge to resize it, and right-click it to hide columns.

**Node editor**

```cpp
ui::nodes("graph", 0, [&] {
    for (Node& n : list) {
        n.deleted = ui::node(n.id, n.name, "layers", n.x, n.y, 190, [&] {
            ui::pin_in(n.id * 10, "In");
            ui::slider("Amount", n.amount, 0, 1);                // any control
            ui::pin_out(n.id * 10 + 1, "Out");
        });
    }
    for (Link& l : links) ui::link(l.id, l.from, l.to);
}, [&](int from, int to) { links.push_back({next++, from, to}); });   // the user connected two pins
```

`ui::canvas` gives you the same zoomable area without the nodes, `ui::curve` edits a curve, and `ui::timeline` holds tracks with clips and keys. [`examples/studio.cpp`](examples/studio.cpp) uses all of them.

**Commands and undo**

```cpp
ui::undo_keys();                                 // Ctrl+Z and Ctrl+Y for every control
ui::palette("Type a command", [&] {              // opens with Ctrl+K
    if (ui::command("Save", "save", "Ctrl+S")) save();
});
ui::inspector(show_inspector);                   // speed, shapes and a picker for controls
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

**Direct3D 11 and 12, or a renderer of your own**

```cpp
mg_embed_init_d3d11(device, context);   // then use mg_frame_begin and mg_frame_end as above
```

Direct3D 12 also needs your command list and the resource to draw to, which must be in the render target state:

```cpp
mg_embed_init_d3d12(device, command_queue);

// every frame
mg_d3d12_target(command_list, back_buffer, 0);   // 0 = the format of the resource
mg_frame_begin(width, height, scale, seconds);
/* your UI */
mg_frame_end();                                  // records into command_list
```

Submit the list before the next `mg_frame_begin`. MeGUI brings its own descriptor heaps and keeps what the GPU still uses alive, for any number of frames in flight.

[`examples/direct3d11.cpp`](examples/direct3d11.cpp) and [`examples/direct3d12.cpp`](examples/direct3d12.cpp) are complete Win32 programs. For Vulkan, Metal or an engine, call `mg_embed_init(NULL)`, draw what `mg_draw_data()` returns, and start from the GLSL or HLSL in `mg_shader_source()`. `include/megui.h` describes the format.

Panels can leave your program too. You create the desktop windows, MeGUI says where they go and draws them:

```cpp
mg_outside_frame(app_x, app_y, monitors, monitor_count);  // before mg_frame_begin
/* mg_frame_begin, your UI, mg_frame_end */
mg_outside w;
for (int i = 0; mg_outside_get(i, &w); i++) {
    bind_target(window_for(w.id, w.x, w.y, w.width, w.height));
    mg_outside_render(i);   // Direct3D 12: call mg_d3d12_target for this window first
}
```

Both Direct3D examples do this in about 90 lines of Win32.

## Good to know

- Keyboard: Tab and Shift+Tab move, arrow keys move to the nearest control, Space and Enter activate, Left and Right adjust sliders, Esc closes popups, Ctrl+F focuses the search field, Ctrl+K opens the command palette.
- Gamepad: the D-pad or left stick moves, A activates, B goes back. `MG_APP_NO_GAMEPAD` turns it off. In your own program, call `mg_input_gamepad`.
- Double-click a slider's number to type a value.
- Call MeGUI from one thread.
- The built-in font covers Latin, Greek and Cyrillic. For other scripts call `mg_font_fallback("path/to/font.ttf")`. Right-to-left and complex text shaping are not supported.
- The full API is in [`include/megui.h`](include/megui.h) and [`include/megui.hpp`](include/megui.hpp).

## License

MIT. The Inter font is under the SIL Open Font License, and stb_truetype is public domain.
