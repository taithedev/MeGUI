/*
 * MeGUI - a modern immediate-mode GUI.
 *
 * This is the C API. Every language binding sits on top of it.
 * C++ users normally include <megui.hpp> instead.
 *
 * Conventions
 *   - Strings are UTF-8 and only need to live for the duration of the call.
 *   - Booleans are int (0 or 1). Widgets return 1 when their value changed or they were clicked.
 *   - Colors are 0xRRGGBBAA.
 *   - Sizes are logical pixels. MeGUI applies DPI scale and zoom.
 *   - "Label##id" shows "Label" but uses the full text as identity.
 *   - Call everything from one thread.
 */
#ifndef MEGUI_H
#define MEGUI_H

#if defined(MEGUI_SHARED)
#  if defined(_WIN32)
#    if defined(MEGUI_BUILD)
#      define MG_API __declspec(dllexport)
#    else
#      define MG_API __declspec(dllimport)
#    endif
#  else
#    define MG_API __attribute__((visibility("default")))
#  endif
#else
#  define MG_API
#endif

/* Set by the NuGet package: picks the library that matches the C runtime of the project. */
#if defined(MEGUI_AUTOLINK) && defined(_MSC_VER)
#  if defined(_DLL) && defined(_DEBUG)
#    pragma comment(lib, "megui-mdd.lib")
#  elif defined(_DLL)
#    pragma comment(lib, "megui-md.lib")
#  elif defined(_DEBUG)
#    pragma comment(lib, "megui-mtd.lib")
#  else
#    pragma comment(lib, "megui-mt.lib")
#  endif
#  pragma comment(lib, "user32.lib")
#  pragma comment(lib, "gdi32.lib")
#  pragma comment(lib, "shell32.lib")
#  pragma comment(lib, "ole32.lib")
#  pragma comment(lib, "ws2_32.lib")
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef unsigned int mg_color_t; /* 0xRRGGBBAA */

/* ---- enums ------------------------------------------------------------ */

enum mg_app_flags {
    MG_APP_BORDERLESS  = 1, /* no OS title bar; drag the UI header to move. Its corners are cut to MG_METRIC_WINDOW_RADIUS */
    MG_APP_TRANSPARENT = 2, /* the desktop shows through wherever nothing is drawn. Borderless windows have it already */
    MG_APP_FIXED_SIZE  = 4,
    MG_APP_NO_VSYNC    = 8,
    MG_APP_HIDDEN      = 16, /* off-screen rendering */
    MG_APP_POWER_SAVE  = 32, /* sleep while nothing moves */
    MG_APP_SINGLE_WINDOW = 64, /* panels and floating windows cannot leave the app window */
    MG_APP_NO_GAMEPAD  = 128, /* gamepads do not move the focus */
    MG_APP_SQUARE      = 256, /* a borderless window with square corners */
    MG_APP_LATER       = 512 /* opens without showing the window, for programs that put it inside another one */
};

enum mg_window_flags {
    MG_WINDOW_FILL      = 1, /* cover the whole app surface */
    MG_WINDOW_NO_MOVE   = 2,
    MG_WINDOW_NO_RESIZE = 4,
    MG_WINDOW_NO_SHADOW = 8,
    MG_WINDOW_GLASS     = 16, /* liquid glass with any theme */
    MG_WINDOW_NO_CONTROLS = 32, /* no buttons to minimize and close, as on a panel in a game */
    MG_DESIGNER_INSIDE  = 32 /* mg_designer only: the program around it opens and saves the form. 1 = the user wants to save */,
    MG_DESIGNER_SCRIPTS = 64 /* mg_designer only: the program around it writes scripts, see mg_designer_wish */,
    MG_DESIGNER_HUB = 128, /* mg_designer only: MeGUI Hub, the designer with a timeline for animations and drawing with the mouse */
    MG_DESIGNER_CREATOR = 128 /* the same, its name before 1.14 */
};

enum mg_sidebar_style {
    MG_SIDEBAR_FULL    = 0, /* icon and label side by side */
    MG_SIDEBAR_STACKED = 1, /* icon above label */
    MG_SIDEBAR_ICONS   = 2  /* icons only, label as tooltip */
};

enum mg_button_style { MG_BUTTON_DEFAULT = 0, MG_BUTTON_ACCENT = 1, MG_BUTTON_GHOST = 2, MG_BUTTON_DANGER = 3, MG_BUTTON_GLASS = 4 };
enum mg_level { MG_INFO = 0, MG_SUCCESS = 1, MG_WARNING = 2, MG_ERROR = 3 };

enum mg_text_flags {
    MG_TEXT_PASSWORD     = 1,
    MG_TEXT_READ_ONLY    = 2,
    MG_TEXT_LINE_NUMBERS = 4, /* text area only */
    MG_TEXT_CODE         = 8  /* text area only: highlight keywords, strings, numbers, comments */
};

enum mg_dock_side {
    MG_DOCK_CENTER = 0, MG_DOCK_LEFT = 1, MG_DOCK_RIGHT = 2, MG_DOCK_TOP = 3, MG_DOCK_BOTTOM = 4,
    MG_DOCK_BELOW = 5, /* under the panel before it */
    MG_DOCK_FLOAT = 6,
    MG_DOCK_OUTSIDE = 7 /* a separate window next to the app. MG_DOCK_BELOW after it adds to that window */
};
enum mg_chart_kind { MG_CHART_LINE = 0, MG_CHART_AREA = 1, MG_CHART_BARS = 2, MG_CHART_SCATTER = 3 };
enum mg_chart_flags {
    MG_CHART_FIXED     = 1, /* no panning or zooming */
    MG_CHART_NO_LEGEND = 2
};
enum mg_pad_button { MG_PAD_ACCEPT = 1, MG_PAD_BACK = 2, MG_PAD_UP = 4, MG_PAD_DOWN = 8, MG_PAD_LEFT = 16, MG_PAD_RIGHT = 32, MG_PAD_NEXT = 64, MG_PAD_PREVIOUS = 128 };
enum mg_easing { MG_EASE_LINEAR = 0, MG_EASE_IN = 1, MG_EASE_OUT = 2, MG_EASE_IN_OUT = 3, MG_EASE_BACK = 4, MG_EASE_ELASTIC = 5, MG_EASE_BOUNCE = 6 };
enum mg_motion_kind { MG_MOTION_FADE = 0, MG_MOTION_UP = 1, MG_MOTION_DOWN = 2, MG_MOTION_LEFT = 3, MG_MOTION_RIGHT = 4, MG_MOTION_ZOOM = 5, MG_MOTION_POP = 6,
    MG_MOTION_DROP = 7, MG_MOTION_BOUNCE = 8, MG_MOTION_ELASTIC = 9, MG_MOTION_SHRINK = 10, MG_MOTION_RISE = 11, MG_MOTION_GLIDE = 12 };

enum mg_item_state { MG_ITEM_HOVERED = 1, MG_ITEM_HELD = 2, MG_ITEM_CLICKED = 4, MG_ITEM_RIGHT_CLICKED = 8 };

/* Things people do in the UI, see mg_ui_sound. */
enum mg_sound_event {
    MG_SOUND_HOVER = 0, MG_SOUND_TYPE, MG_SOUND_SLIDE, MG_SOUND_CLICK, MG_SOUND_TAB, MG_SOUND_ON, MG_SOUND_OFF, MG_SOUND_OPEN, MG_SOUND_CLOSE,
    MG_SOUND_INFO, MG_SOUND_SUCCESS, MG_SOUND_WARNING, MG_SOUND_ERROR, MG_SOUND_EVENT_COUNT
};

enum mg_theme_color_slot {
    MG_COL_BACKGROUND = 0, MG_COL_BACKGROUND2, MG_COL_WINDOW, MG_COL_SIDEBAR, MG_COL_CARD, MG_COL_FIELD,
    MG_COL_BORDER, MG_COL_TEXT, MG_COL_TEXT_DIM, MG_COL_TEXT_FAINT, MG_COL_ACCENT, MG_COL_ACCENT2,
    MG_COL_ON_ACCENT, MG_COL_DANGER, MG_COL_SUCCESS, MG_COL_WARNING, MG_COL_SHADOW, MG_COL_COUNT
};

enum mg_theme_metric_slot {
    MG_METRIC_WINDOW_RADIUS = 0, MG_METRIC_CARD_RADIUS, MG_METRIC_FIELD_RADIUS, MG_METRIC_FONT_SIZE,
    MG_METRIC_ROW_HEIGHT, MG_METRIC_PADDING, MG_METRIC_GAP,
    MG_METRIC_GLASS, /* 0 = solid, 1 = blur what is behind windows */
    MG_METRIC_GLOW,  /* 0 = flat, 1 = accent glow around active controls */
    MG_METRIC_SOLID,          /* 1 = the selected tab and page are filled with the accent color */
    MG_METRIC_SMOOTHING,      /* corners: 0 = part of a circle, 1 = the continuous curve of macOS */
    MG_METRIC_BORDER_WIDTH,
    MG_METRIC_SHADOW,         /* size and strength of window shadows; 0 = none */
    MG_METRIC_POPUP_RADIUS,   /* radii below 0 follow the other sizes */
    MG_METRIC_BUTTON_RADIUS,
    MG_METRIC_SWITCH_RADIUS,
    MG_METRIC_CHECK_RADIUS,
    MG_METRIC_KNOB_RADIUS,
    MG_METRIC_KNOB_SIZE,
    MG_METRIC_TRACK_HEIGHT,   /* sliders and progress bars */
    MG_METRIC_SCROLLBAR,      /* width; 0 = hidden */
    MG_METRIC_HEADER_HEIGHT,
    MG_METRIC_ICON_STROKE,    /* line width of icons drawn at 24 pixels */
    MG_METRIC_MOTION_SPEED,   /* 2 = twice as fast */
    MG_METRIC_BOUNCE,         /* 0 = moving parts stop dead, 1 = they swing */
    MG_METRIC_LIQUID,         /* 1 = windows, menus and moving parts are liquid glass */
    MG_METRIC_GLASS_BLUR,       /* of liquid glass, 0 = clear, 1 = frosted */
    MG_METRIC_GLASS_REFRACTION, /* how much its edge bends what is behind */
    MG_METRIC_GLASS_DISPERSION, /* color fringes at the edge */
    MG_METRIC_GLASS_HIGHLIGHT,  /* light on the rim */
    MG_METRIC_GLASS_DEPTH,      /* width of the bent edge */
    MG_METRIC_GLASS_LIGHT,      /* where the light comes from, in degrees: 0 = right, 90 = below. Below 0 it follows the mouse */
    MG_METRIC_COUNT
};

/* What people may change with mg_look. 0 = all of it */
enum mg_look_part {
    MG_LOOK_THEME   = 1,
    MG_LOOK_ACCENT  = 2,
    MG_LOOK_COLORS  = 4,   /* background, windows, cards, fields and text */
    MG_LOOK_SIZE    = 8,   /* everything larger or smaller, and the text alone */
    MG_LOOK_SHAPE   = 16,  /* corners and spacing */
    MG_LOOK_GLASS   = 32,  /* liquid glass and glow */
    MG_LOOK_MOTION  = 64,  /* less movement */
    MG_LOOK_SOUND   = 128, /* sounds of controls */
    MG_LOOK_SHARE   = 256  /* copy and paste the look as text */
};

/* ---- app: a window with a renderer, ready to use ------------------------ */

MG_API int   mg_app_open(const char* title, int width, int height, unsigned flags); /* 0 on failure, see mg_error */
MG_API int   mg_app_begin(void); /* start a frame; returns 0 when the app should quit */
MG_API void  mg_app_end(void);   /* draw the frame */
MG_API void  mg_app_quit(void);
typedef void (*mg_frame_fn)(void* user);
MG_API void  mg_app_run(mg_frame_fn frame, void* user); /* calls frame between begin and end until the app quits, then closes it. Use this for programs that also run in a browser, where it does not return */
MG_API void  mg_app_close(void); /* destroy the window and free everything */
MG_API void* mg_app_handle(void); /* GLFWwindow* */
MG_API const char* mg_error(void);
MG_API const char* mg_version(void);

/* ---- embed: use MeGUI inside your own OpenGL 3.3+, Direct3D 11 or Direct3D 12 program ---- */

typedef void* (*mg_gl_loader)(const char* name);
MG_API int  mg_embed_init(mg_gl_loader loader); /* NULL = headless: for tests, or to draw it yourself with mg_draw_data */
MG_API int  mg_embed_init_d3d11(void* device, void* context); /* ID3D11Device and ID3D11DeviceContext; draws to the bound render target */
/* ID3D12Device and the direct ID3D12CommandQueue you submit to. Every frame, before mg_frame_end and before each mg_outside_render, call
 * mg_d3d12_target with an open ID3D12GraphicsCommandList and the ID3D12Resource to draw to, in the RENDER_TARGET state. It stays in that state.
 * Submit the list to the queue before the next mg_frame_begin and before mg_embed_shutdown, which waits for the GPU.
 * Afterwards set your own descriptor heaps, root signature, pipeline, targets and viewport again. */
MG_API int  mg_embed_init_d3d12(void* device, void* queue);
MG_API void mg_d3d12_target(void* list, void* resource, int format); /* DXGI_FORMAT of the view, such as an _SRGB one. 0 = the format of the resource */
/* Vulkan 1.0 or newer. frames = how many frames your program lets the GPU work on at once; before you record a frame, the one that many frames
 * ago must have finished. get_instance_proc_addr is vkGetInstanceProcAddr, or NULL to find the loader by itself.
 * Before each mg_frame_end and each mg_outside_render, call mg_vulkan_target with a VkCommandBuffer that is recording, outside a render pass,
 * and the VkImage and VkImageView to draw to. The image needs the usages COLOR_ATTACHMENT and TRANSFER_SRC and is in the layout
 * COLOR_ATTACHMENT_OPTIMAL, before and after. Submit the commands before mg_embed_shutdown, which waits for the GPU.
 * Afterwards bind your own pipeline, descriptor sets, vertex buffers and dynamic state again. Custom effects need the shaderc library. */
MG_API int  mg_embed_init_vulkan(void* instance, void* physical_device, void* device, void* queue, void* get_instance_proc_addr, int frames);
MG_API void mg_vulkan_target(void* command_buffer, unsigned long long image, unsigned long long view, int format, int width, int height, int samples); /* format = the VkFormat of the view */
MG_API void mg_embed_shutdown(void);
/* Several interfaces at once, such as the screen of a game and panels on objects in its world. Each surface has its own size, windows, mouse,
 * keyboard, focus and undo; the text, icons, effects, sounds and forms are shared, and it has the theme of surface 0 until it gets one of its own.
 * mg_surface makes surface id if it is new, and everything after it belongs to that one: input, mg_frame_begin to mg_frame_end, mg_wants_mouse.
 * 0 is the one that is always there. Not in the middle of a frame. If you draw with mg_draw_data, draw one before the next one begins. */
MG_API int  mg_surface(int id); /* 0 = not possible, see mg_error */
MG_API int  mg_surface_now(void);
MG_API void mg_surface_free(int id); /* not 0 */
MG_API void mg_frame_begin(float width, float height, float scale, float dt);
MG_API void mg_frame_end(void);
MG_API void mg_input_mouse(float x, float y);
MG_API void mg_input_button(int button, int down); /* 0 left, 1 right, 2 middle, 3-4 side */
MG_API void mg_input_scroll(float dx, float dy);
MG_API void mg_input_key(int key, int down, int mods); /* GLFW key codes; mods: 1 shift, 2 ctrl, 4 alt, 8 super */
MG_API void mg_input_char(unsigned codepoint);
MG_API void mg_input_window(float x, float y); /* where your window is on the desktop: some backgrounds sway when it moves. The app loop of MeGUI does this by itself */
MG_API void mg_input_gamepad(unsigned buttons, float x, float y); /* every frame: mg_pad_button bits that are down, and the left stick. mg_app_open does this for you */
MG_API int  mg_wants_mouse(void);
MG_API int  mg_wants_keyboard(void);
MG_API int  mg_cursor(void); /* the mouse pointer it would like: 0 arrow, 1 text, 2 hand, 3 left and right, 4 up and down, 5 diagonal */
typedef const char* (*mg_clipboard_get_fn)(void);
typedef void (*mg_clipboard_set_fn)(const char* text);
MG_API void mg_clipboard_set(const char* text);
MG_API const char* mg_clipboard_get(void); /* "" when there is no text in it */
MG_API void mg_clipboard_hooks(mg_clipboard_get_fn get, mg_clipboard_set_fn set);

/* Write your own renderer (Vulkan, Metal, an engine): start headless, call this after mg_frame_end and draw it.
 * Each instance is a quad: draw 4 vertices as a triangle strip per instance with the shaders from mg_shader_source. */
typedef struct mg_draw_command { int first, count; unsigned texture; int blur; /* 1 = copy and blur the target first */ int effect; /* 0, the nth registered effect, or 1000 and up: see mg_background_shader */ } mg_draw_command;
typedef struct mg_draw_list {
    const void* instances;     /* 100 bytes each: rect, uv, clip (float4), three RGBA8 colors, uint corners and glow, float4 radius, border, softness, kind, float4 mask, uint what kind of mask */
    int instance_count, instance_size;
    const mg_draw_command* commands;
    int command_count;
    const unsigned char* atlas; /* one byte per pixel, atlas_size squared */
    int atlas_size, atlas_first_row, atlas_rows; /* rows that changed since the last call */
    int width, height;          /* target size in pixels */
    float time, bloom, bloom_radius;
} mg_draw_list;
enum mg_shader { MG_SHADER_GLSL_VERTEX = 0, MG_SHADER_GLSL_FRAGMENT = 1, MG_SHADER_GLSL_POST_VERTEX = 2, MG_SHADER_GLSL_POST_FRAGMENT = 3, MG_SHADER_HLSL = 4, MG_SHADER_HLSL_POST = 5,
    MG_SHADER_VULKAN_VERTEX = 6, MG_SHADER_VULKAN_FRAGMENT = 7, MG_SHADER_VULKAN_POST_VERTEX = 8, MG_SHADER_VULKAN_POST_FRAGMENT = 9 }; /* the last four are GLSL 4.50 */
MG_API const mg_draw_list* mg_draw_data(void);
MG_API const char* mg_background_shader(int effect); /* for a draw command whose effect is 1000 or more: the code that goes where a registered effect does, before the part that uses it */
MG_API const char* mg_shader_source(int shader); /* HLSL entry points are vs and ps. The post shader does blur and bloom */

/* Separate windows. mg_app_open does all of this for you. In your own program, call mg_outside_frame before every
 * mg_frame_begin. After mg_frame_end, give each entry a borderless desktop window with its id, and draw it there.
 * Send the input of those windows as usual, with the mouse position measured from the app window. */
enum mg_outside_kind {
    MG_OUTSIDE_WINDOW = 0,
    MG_OUTSIDE_POPUP = 1, /* a menu or list: keep it above the others */
    MG_OUTSIDE_LABEL = 2  /* a tooltip or drag label: also let clicks through */
};
typedef struct mg_outside {
    unsigned id;
    int kind;
    float x, y, width, height;     /* on the desktop, in the units of mg_outside_frame */
    int pixel_width, pixel_height; /* what mg_outside_render draws */
    const char* title;
} mg_outside;
MG_API void mg_outside_frame(float app_x, float app_y, const float* monitors, int count); /* monitors: x, y, width, height each. count 0 = keep everything inside */
MG_API int  mg_outside_count(void);
MG_API int  mg_outside_get(int index, mg_outside* window);
MG_API void mg_outside_render(int index); /* into the bound framebuffer or render target */
MG_API const mg_draw_list* mg_outside_draw_data(int index); /* or draw it yourself */
MG_API void mg_outside_mouse(unsigned id); /* the separate window the mouse is in, 0 = the app window */
MG_API void mg_outside_close(unsigned id); /* its close button: closes the panels it shows, or brings it back into the app */

/* ---- windows and page structure ------------------------------------------ */

MG_API void mg_window_position(float x, float y); /* next window, first use only. Beyond the app window it starts as a separate window */
MG_API void mg_window_opacity(float opacity); /* 0 to 1, for the next window and everything in it. In an app that is borderless the desktop shows through */
MG_API int  mg_window_begin(const char* title, float width, float height, unsigned flags);
MG_API void mg_window_end(void); /* always call, even when begin returned 0 */
MG_API int  mg_window_controls(void); /* minimize and close buttons; 1 when close was clicked */

MG_API void mg_sidebar_begin(int style, float width); /* width 0 = automatic */
MG_API void mg_sidebar_bottom(void); /* pin what follows to the bottom */
MG_API void mg_sidebar_end(void);
MG_API void mg_brand(const char* title, const char* subtitle, const char* icon);
MG_API void mg_nav_group(const char* label);
MG_API int  mg_nav_item(const char* label, const char* icon, int* current, int value);
MG_API int  mg_profile(const char* name, const char* detail);

MG_API void mg_header_begin(void);
MG_API void mg_header_right(void); /* align what follows to the right */
MG_API void mg_header_end(void);
MG_API void mg_title(const char* title, const char* subtitle);
MG_API int  mg_tabs(const char* id, const char* const* items, int count, int* current);
/* Floats over the bottom of the window, on glass. icons may be NULL. Call it after mg_content_end */
MG_API int  mg_tab_bar(const char* id, const char* const* items, const char* const* icons, int count, int* current);
MG_API int  mg_search(const char* id, char* buffer, int capacity, const char* hint);
MG_API int  mg_icon_button(const char* id, const char* icon, const char* tooltip);
MG_API void mg_footer(const char* left, const char* right);

MG_API void mg_content_begin(void); /* the scrolling page area */
MG_API void mg_content_end(void);
MG_API void mg_columns_begin(int count); /* stacks by itself when space is tight */
MG_API void mg_column_next(void);
MG_API void mg_columns_end(void);
MG_API void mg_row_begin(int count); /* next items share one line equally */
MG_API void mg_row_end(void);
MG_API void mg_card_begin(const char* title, const char* icon);
MG_API int  mg_card_toggle_begin(const char* title, const char* icon, int* enabled); /* returns *enabled */
MG_API void mg_card_end(void);
MG_API void mg_panel_begin(const char* title, const char* icon, float height); /* a card with a fixed height that scrolls; 0 = fill */
MG_API void mg_panel_end(void);
MG_API void mg_scroll_begin(const char* id, float height);
MG_API void mg_scroll_end(void);
MG_API void mg_split_begin(const char* id, int vertical, float* ratio, float height); /* height 0 = fill */
MG_API void mg_split_next(void);
MG_API void mg_split_end(void);

/* ---- docking -----------------------------------------------------------------
 * Panels are tabs that people drag to rearrange, split or float, also out of the app window. mg_state_save keeps the layout. */

MG_API void mg_dock_begin(const char* id, float height); /* height 0 = fill */
/* open: NULL = no close button. side: where it goes the first time. size: its share of the space, 0 = automatic.
 * 1 = visible: draw the panel, then call mg_dock_panel_end */
MG_API int  mg_dock_panel_begin(const char* title, const char* icon, int* open, int side, float size);
MG_API void mg_dock_panel_end(void);
MG_API void mg_dock_end(void);
MG_API void mg_dock_show(const char* id, const char* title); /* bring a panel's tab to the front. Works from anywhere, by the dock's id */
MG_API void mg_dock_reset(const char* id); /* back to the starting layout */

/* ---- controls ------------------------------------------------------------ */

MG_API int  mg_button(const char* label);
MG_API int  mg_button_ex(const char* label, const char* icon, int style);
MG_API int  mg_toggle(const char* label, int* value);
MG_API int  mg_checkbox(const char* label, int* value);
MG_API int  mg_tile(const char* label, const char* detail, const char* icon, int* value); /* a large switch with an icon, for a row of them */
MG_API int  mg_chips(const char* label, const char* const* items, int count, unsigned* mask); /* small switches that wrap, up to 32 */
MG_API int  mg_rating(const char* label, int* value, int most); /* stars. most 0 = 5 */
MG_API int  mg_radio(const char* label, int* current, int value);
MG_API int  mg_slider_float(const char* label, float* value, float min, float max, const char* format);
MG_API int  mg_slider_int(const char* label, int* value, int min, int max, const char* format);
MG_API int  mg_range(const char* label, float* low, float* high, float min, float max, const char* format);
MG_API int  mg_number(const char* label, float* value, float step, float min, float max, const char* format);
MG_API int  mg_vector(const char* label, float* values, int count, float step, const char* format); /* 1 to 4 numbers: drag sideways, or click to type */
MG_API int  mg_knob(const char* label, float* value, float min, float max, const char* format);
MG_API int  mg_slider_vertical(const char* label, float* value, float min, float max, float height, const char* format);
MG_API int  mg_date(const char* label, int* year, int* month, int* day);
MG_API int  mg_combo(const char* label, int* current, const char* const* items, int count);
MG_API int  mg_multi_combo(const char* label, unsigned* mask, const char* const* items, int count); /* up to 32 */
MG_API int  mg_input_text(const char* label, char* buffer, int capacity, const char* hint, unsigned flags);
MG_API int  mg_input_suggest(const char* label, char* buffer, int capacity, const char* hint, const char* const* items, int count); /* offers matching items while typing */
MG_API int  mg_text_area(const char* id, char* buffer, int capacity, float height, unsigned flags);
MG_API int  mg_keybind(const char* label, int* key); /* key code, or -(button + 1) for mouse buttons; 0 = none */
MG_API int  mg_color(const char* label, float* rgba);
MG_API int  mg_selectable(const char* label, const char* icon, int selected);

/* ---- text and feedback ----------------------------------------------------- */

MG_API void mg_text(const char* text); /* wraps */
MG_API void mg_text_muted(const char* text);
MG_API void mg_text_colored(const char* text, mg_color_t color);
MG_API void mg_heading(const char* text);
MG_API const char* mg_markdown(const char* text); /* headings, lists, code, quotes, **bold**, [links](address). Returns the address that was clicked, or NULL */
MG_API void mg_badge(const char* label, const char* value, int level);
MG_API void mg_separator(void);
MG_API void mg_space(float height);
MG_API void mg_describe(const char* text); /* small text under the next toggle, checkbox or slider */
MG_API void mg_tooltip(const char* text);  /* for the previous item */
MG_API void mg_progress(const char* label, float fraction);
MG_API void mg_spinner(float size);
MG_API void mg_notify(int level, const char* title, const char* text, float seconds);
MG_API void mg_loading(const char* title, const char* status, float fraction); /* full window; fraction < 0 = unknown */

/* ---- parts of pages ---------------------------------------------------------- */

enum mg_skeleton_kind { MG_SKELETON_TEXT = 0, MG_SKELETON_BLOCK = 1, MG_SKELETON_PERSON = 2 };
enum mg_person_state { MG_PERSON_NOTHING = 0, MG_PERSON_ONLINE = 1, MG_PERSON_AWAY = 2, MG_PERSON_BUSY = 3 };
MG_API int  mg_alert(const char* title, const char* text, int level, int* open); /* a message on the page. open: NULL = no close button. 1 = closed now */
MG_API int  mg_avatar(const char* name, float size, int state); /* a round picture with the first letters, the same color for the same name. size 0 = 36. 1 = clicked */
MG_API int  mg_avatars(const char* id, const char* const* names, int count, float size, int most); /* several that overlap, the rest as +3. most 0 = all. Returns the one that was clicked, or -1 */
MG_API void mg_person(const char* name, const char* detail, int state); /* a picture with two lines */
MG_API int  mg_steps(const char* id, const char* const* items, int count, int* current); /* where somebody is in a process. current = count: all done. 1 = another one was clicked */
MG_API int  mg_breadcrumbs(const char* id, const char* const* items, int count); /* the way to this page. Returns the one that was clicked, or -1 */
MG_API int  mg_pages(const char* id, int* page, int count); /* page numbers from 1 to count, with ... where there is no room */
MG_API void mg_key_caps(const char* keys, const char* label); /* "Ctrl+K" drawn as keys. label may be NULL */
MG_API void mg_skeleton(int kind, float width, float height); /* holds the place of something that is still loading. width 0 = fill */
MG_API void mg_empty(const char* icon, const char* title, const char* text, float height); /* for a page or list with nothing in it. height 0 = automatic */
MG_API int  mg_fold_begin(const char* label, const char* icon, int* open); /* a line that opens and closes what follows. 1 = open: call mg_fold_end */
MG_API void mg_fold_end(void);
MG_API int  mg_opacity(const char* label, float* value); /* a slider from 0 to 1 that shows how much one can see through */

/* ---- signing in, games, shops --------------------------------------------------- */

MG_API int  mg_segmented(const char* label, const char* const* items, int count, int* index); /* one of a few choices, side by side, up to 12 */
MG_API int  mg_pin(const char* label, char* buffer, int capacity, int digits, unsigned flags); /* a code of digits, one box for each. digits 0 = 6. flags: MG_TEXT_PASSWORD, MG_TEXT_READ_ONLY. Never saved */
MG_API int  mg_password(const char* label, char* buffer, int capacity, const char* hint); /* with a button that shows it, and how good it is. Never saved */
MG_API int  mg_password_strength(const char* password); /* 0 = empty, 1 = easy to guess ... 4 = very good */
MG_API int  mg_clock(const char* label, int* hour, int* minute); /* hour 0 to 23 */
MG_API int  mg_calendar(const char* label, int* year, int* month, int* day); /* like mg_date, but the month is always open */
MG_API int  mg_joystick(const char* label, float* x, float* y, float size); /* -1 to 1, up is 1. Goes back to 0 when it is let go. size 0 = 130 */
MG_API int  mg_hold(const char* label, const char* icon, float seconds, int style); /* a button that has to be held, for what cannot be undone. 1 = it was held long enough. With the keyboard: Enter three times. style 0 = red, 1 = accent */
MG_API void mg_bubble(const char* text, const char* name, const char* time, int mine); /* a message in a chat. name and time may be NULL */
MG_API void mg_countdown(const char* label, float seconds); /* days, hours, minutes and seconds that are left */
MG_API void mg_ticker(const char* id, const char* text, float speed); /* a line that runs through. It waits while the mouse is on it. speed: pixels in a second, below 0 = to the right */
MG_API void mg_activity(const char* id, const char* const* items, int count, int current); /* what happened, one below the other: "Title | detail | time". current: the one that is going on, -1 = none */
MG_API int  mg_price(const char* label, const char* price, const char* per, const char* badge, const char* const* items, int count, const char* button); /* a plan to choose. badge: not empty = it stands out. An item that begins with - is not in it. 1 = the button was clicked */
MG_API void mg_qr(const char* label, const char* text, float size); /* a QR code for up to 666 bytes. size 0 = 150 */
MG_API int  mg_faq(const char* label, const char* const* questions, const char* const* answers, int count, int* open); /* questions that open. open: which one, -1 = none */
enum mg_health_style { MG_HEALTH_AUTO = 0, MG_HEALTH_ACCENT = 1, MG_HEALTH_ACCENT2 = 2, MG_HEALTH_PARTS = 3 };
MG_API void mg_health(const char* label, const char* icon, float value, float most, int style); /* a bar that shows what was lost, and beats when little is left */
MG_API int  mg_slots(const char* label, const char* const* icons, const int* counts, int count, int columns, int* selected); /* an inventory. icon "" = empty. counts and selected may be NULL. columns 0 = 6 */
MG_API void mg_radar(const char* label, const char* const* names, const float* values, int count, float most, float height); /* several qualities of one thing. most 0 = the largest one */
MG_API int  mg_equalizer(const char* label, float* values, const char* const* names, int count, float min, float max, float height); /* vertical sliders side by side. A double click goes to the middle */
enum mg_levels_style { MG_LEVELS_BARS = 0, MG_LEVELS_MIRROR = 1, MG_LEVELS_LINE = 2, MG_LEVELS_DOTS = 3 };
MG_API void mg_levels(const char* label, const float* levels, int count, float height, int style); /* moving bars. levels 0 to 1, NULL = what MeGUI plays right now */

/* ---- controls for whole apps ------------------------------------------------- */

MG_API int  mg_stepper(const char* label, float* value, float min, float max, float step, const char* format); /* a number between - and +. format NULL = "%.0f" */
MG_API int  mg_like(const char* label, const char* icon, int* on, int count); /* a heart that pops. icon NULL = heart. count below 0 = no number */
MG_API int  mg_swatches(const char* label, const unsigned* colors, int count, int* index); /* 0xRRGGBBAA, one of them is chosen */
MG_API int  mg_compass(const char* label, float* degrees, float size); /* a direction: 0 = north, 90 = east. Shift: steps of 15. size 0 = 130 */
MG_API void mg_battery(const char* label, float percent, int charging);
enum mg_player_action { MG_PLAYER_NONE = 0, MG_PLAYER_PLAY = 1, MG_PLAYER_BACK = 2, MG_PLAYER_NEXT = 3, MG_PLAYER_SEEK = 4 };
MG_API int  mg_player(const char* id, const char* title, const char* artist, float* position, float length, int* playing); /* seconds. Returns what was done, see mg_player_action */
MG_API void mg_quote(const char* text, const char* who); /* who may be NULL */
MG_API int  mg_code_box(const char* label, const char* code); /* colored code with a button that copies it. 1 = it was copied */
MG_API int  mg_carousel(const char* label, const char* const* items, int count, int* index, float height); /* cards to swipe through: "icon | title | text" */
MG_API int  mg_wheel(const char* label, const char* const* items, int count, int* index, float height); /* a drum to turn, as on phones */
MG_API void mg_trend(const char* label, const char* value, const char* change, const float* history, int count); /* a number with its history. A change that begins with - is red */
enum mg_model_shape { MG_MODEL_SPHERE = 0, MG_MODEL_CUBE, MG_MODEL_GEM, MG_MODEL_PYRAMID, MG_MODEL_TORUS, MG_MODEL_CYLINDER, MG_MODEL_KNOT, MG_MODEL_WAVE, MG_MODEL_COUNT };
enum mg_model_style { MG_MODEL_WIRE = 0, MG_MODEL_DOTS = 1, MG_MODEL_BOTH = 2, MG_MODEL_BOLD = 3 };
MG_API int  mg_model(const char* label, int shape, int style, float* turn, float height); /* a solid body to turn with the mouse. turn: degrees. 1 = somebody turned it */

/* Masks: what is drawn between these two is cut to a shape, fades out at its sides, or both. In one column, not across windows. */
enum mg_mask_shape { MG_MASK_NONE = 0, MG_MASK_ROUND, MG_MASK_ELLIPSE, MG_MASK_DIAMOND, MG_MASK_HEXAGON, MG_MASK_STAR, MG_MASK_HEART, MG_MASK_SLANT, MG_MASK_ARCH, MG_MASK_TICKET, MG_MASK_COUNT };
enum mg_side { MG_SIDE_LEFT = 1, MG_SIDE_TOP = 2, MG_SIDE_RIGHT = 4, MG_SIDE_BOTTOM = 8 };
MG_API void mg_mask_begin(int shape, float round, int fade_sides, float fade_percent); /* round: 0 to 100. fade_sides: mg_side added together, fade_percent: of the width or height */
MG_API void mg_mask_end(void);

/* ---- microphone and voice ------------------------------------------------------
 * Nothing listens before mg_microphone(1), or before somebody presses mg_microphone_button. Nothing is stored or sent. */
enum mg_microphone_status { MG_MIC_OFF = 0, MG_MIC_STARTS = 1, MG_MIC_ON = 2, MG_MIC_REFUSED = 3, MG_MIC_MISSING = 4 };
MG_API int   mg_microphone(int on); /* 1 = it listens, or will in a moment. Backgrounds that react to music hear it too */
MG_API int   mg_microphone_state(void); /* mg_microphone_status */
MG_API float mg_microphone_level(void); /* 0 to 1, as loud as people hear it */
MG_API int   mg_microphone_speaking(void); /* 1 while somebody speaks, also in the short pauses between words */
MG_API void  mg_microphone_tune(float gate, float gain); /* gate: from which level on it counts as speaking (0.16), gain: 1 = as it comes */
MG_API int   mg_microphone_read(float* samples, int most); /* what came since the last call: one channel, 48000 in a second, -1 to 1. For voice chat or to record */
MG_API void  mg_microphone_feed(const float* samples, int frames, int channels); /* sound from somewhere else, as if it came from the microphone */
MG_API void  mg_microphone_spectrum(float* bands, int count); /* like mg_sound_spectrum */
enum mg_microphone_look { MG_MIC_ROW = 0, MG_MIC_ROUND = 1 };
MG_API int   mg_microphone_button(const char* label, int* on, int style); /* switches the microphone. It fills with the voice, and says why when it cannot listen */
enum mg_voice_look { MG_VOICE_RING = 0, MG_VOICE_ORB = 1, MG_VOICE_BARS = 2, MG_VOICE_LINE = 3 };
MG_API int   mg_voice(const char* label, const char* detail, float level, int style, float height); /* shows who speaks. level 0 to 1, below 0 = the microphone of this computer. 1 = speaks */

/* ---- data ------------------------------------------------------------------ */

MG_API int  mg_tree_begin(const char* label, const char* icon, int* selected, int value); /* 1 = open: call mg_tree_end */
MG_API void mg_tree_end(void);
MG_API int  mg_tree_leaf(const char* label, const char* icon, int* selected, int value);
/* People can sort, resize, move and hide the columns (right-click a header). mg_state_save keeps that. */
MG_API int  mg_table_begin(const char* id, const char* const* headers, int columns, float height); /* 1 = sort changed */
MG_API void mg_table_sort(int* column, int* descending); /* column is -1 when unsorted */
MG_API int  mg_table_row(int selected); /* 1 = clicked */
MG_API void mg_table_cell(const char* text);
MG_API void mg_table_cell_badge(const char* text, int level);
MG_API int  mg_table_cell_begin(void); /* a cell with a control in it. 1 = visible: add the control, then call mg_table_cell_end */
MG_API void mg_table_cell_end(void);
MG_API void mg_table_row_height(float height); /* for the rows that follow */
MG_API void mg_table_end(void);
/* Ctrl+click, Shift+click and Ctrl+A for any list or table. Call it for each item: clicked = what the row returned. 1 = selection changed */
MG_API int  mg_multi_select(const char* id, int clicked, int index, unsigned char* selected, int count);
MG_API void mg_log_begin(const char* id, float height); /* follows new lines until scrolled up */
MG_API void mg_log_line(int level, const char* time, const char* text);
MG_API void mg_log_end(void);
MG_API void mg_stat(const char* label, const char* value, const char* change, int level, const float* history, int count);
MG_API void mg_plot_line(const char* id, const float* values, int count, float min, float max, float height);
MG_API void mg_plot_bars(const char* id, const float* values, int count, float min, float max, float height);
MG_API void mg_gauge(const char* label, const char* value, float fraction);
/* Charts with axes, a legend and a tooltip. Drag to pan, wheel to zoom (with Ctrl on pages that scroll), double-click to fit. */
MG_API void mg_chart_begin(const char* id, float height, unsigned flags);
MG_API void mg_chart_axis(int axis, const char* label, float min, float max, const char* format); /* 0 = x, 1 = y. min = max: fit the data */
MG_API void mg_chart_color(mg_color_t color); /* for the next series */
MG_API void mg_chart_series(int kind, const char* name, const float* x, const float* y, int count); /* x NULL = 0, 1, 2 ... */
MG_API void mg_chart_end(void);
MG_API void mg_donut(const char* id, const char* const* names, const float* values, int count, float height);
MG_API void mg_rings(const char* id, const char* const* names, const float* values, int count, float height); /* up to 6, 1 = a full round. names may be NULL */
MG_API void mg_heatmap(const char* id, const float* values, int rows, int columns, float min, float max, float height); /* row by row */
/* ---- canvas, nodes, curves, timeline --------------------------------------------- */
/* An endless area people pan and zoom. Any control works inside, sharp at every zoom. x, y: the canvas point in the top left corner. */
MG_API void mg_canvas_begin(const char* id, float height, float* x, float* y, float* zoom); /* height 0 = fill */
MG_API void mg_canvas_item(float x, float y, float width); /* what follows goes here */
MG_API void mg_canvas_point(float x, float y, float* draw_x, float* draw_y); /* for mg_draw_* inside a canvas */
MG_API void mg_canvas_mouse(float* x, float* y); /* in canvas units */
MG_API void mg_canvas_end(void);
/* Node editor. Your numbers identify nodes, pins and links. Wheel zooms, the middle button or Alt+drag pans, Delete removes, Home shows all. */
MG_API void mg_nodes_begin(const char* id, float height);
MG_API void mg_node_begin(int node, const char* title, const char* icon, float* x, float* y, float width); /* then pins and any controls */
MG_API void mg_node_input(int pin, const char* label, mg_color_t color); /* color 0 = accent */
MG_API void mg_node_output(int pin, const char* label, mg_color_t color);
MG_API int  mg_node_end(void); /* 1 = the user deleted this node: remove it from your list */
MG_API int  mg_node_link(int link, int from_pin, int to_pin); /* after the nodes. 1 = the user removed this link */
MG_API int  mg_nodes_end(int* from_pin, int* to_pin); /* 1 = the user connected these two: add a link */
MG_API int  mg_node_selected(int node);
MG_API void mg_nodes_fit(void); /* right after mg_nodes_end: show every node */
/* points: x, y pairs from 0 to 1, sorted by x. Double-click adds one, right-click removes one. */
MG_API int  mg_curve(const char* label, float* points, int* count, int capacity, float height);
MG_API float mg_curve_at(const float* points, int count, float x);
/* Times are seconds. Drag the ruler to move the time, wheel on it to zoom, hold Shift to snap. */
MG_API int  mg_timeline_begin(const char* id, float* time, float length, float height); /* 1 = the user moved the time. Always call mg_timeline_end */
MG_API void mg_timeline_track(const char* label, const char* icon); /* clips and keys that follow go on this track */
MG_API int  mg_timeline_clip(const char* label, float* start, float* end, mg_color_t color);
MG_API int  mg_timeline_key(const char* id, float* time);
MG_API void mg_timeline_end(void);

/* ---- popups ------------------------------------------------------------------ */

MG_API int  mg_settings_begin(void); /* gear on the previous toggle, checkbox or card; 1 = open: call mg_settings_end */
MG_API void mg_settings_end(void);
MG_API void mg_popup_open(const char* id);
MG_API int  mg_popup_begin(const char* id, float width); /* 1 = open: call mg_popup_end */
MG_API void mg_popup_end(void);
MG_API void mg_popup_close(void);
MG_API void mg_modal_open(const char* id);
MG_API int  mg_modal_begin(const char* id, const char* title, float width); /* 1 = open: call mg_modal_end */
MG_API void mg_modal_end(void);

MG_API int  mg_menu_begin(const char* label); /* a button that opens a menu, for headers; 1 = open: call mg_menu_end */
MG_API int  mg_menu_item(const char* label, const char* icon, const char* shortcut); /* shortcut is only shown, see mg_shortcut */
MG_API void mg_menu_end(void);
MG_API int  mg_menu_check(const char* label, int* value, const char* shortcut); /* an item with a check mark */
MG_API int  mg_submenu_begin(const char* label, const char* icon); /* inside a menu or popup; 1 = open: call mg_submenu_end */
MG_API void mg_submenu_end(void);
/* Command palette: a searchable list of everything your app can do. Ctrl+K opens it. */
MG_API void mg_palette_open(void);
MG_API int  mg_palette_begin(const char* hint); /* every frame, outside windows; 1 = add your items, then call mg_palette_end */
MG_API int  mg_palette_item(const char* label, const char* icon, const char* shortcut); /* 1 = run it */
MG_API void mg_palette_end(void);

/* ---- drag and drop, long lists ------------------------------------------------- */

MG_API int  mg_drag_source(const char* type, int payload, const char* label); /* the previous item can be dragged; 1 while it is */
MG_API int  mg_drop_target(const char* type, int* payload); /* the previous item accepts that type; 1 when something was dropped */
MG_API void mg_list_begin(const char* id, float height, int count, float item_height, int* first, int* last); /* draw only items first..last-1 */
MG_API void mg_list_end(void);

/* ---- look -------------------------------------------------------------------- */

MG_API int  mg_theme(const char* name); /* cross-fades; 0 if unknown */
MG_API int  mg_theme_count(void);
MG_API const char* mg_theme_name(int index);
MG_API const char* mg_theme_group(const char* name); /* "Nature", "Work" and so on; "Yours" for those the program added, "" when there is none */
MG_API void mg_accent(mg_color_t color, mg_color_t gradient_end);
MG_API void mg_theme_color(int slot, mg_color_t color);
MG_API void mg_theme_metric(int slot, float value);
MG_API mg_color_t mg_theme_color_get(int slot);
MG_API float mg_theme_metric_get(int slot);
/* Lets the people who use your program change its look. What they choose stays on top of your own theme, also when you change that later,
 * and colors that follow from others are worked out, so everything can still be read. */
MG_API int  mg_look(unsigned parts);        /* the controls, for a settings page. parts: mg_look_part bits, 0 = all. 1 = something changed */
MG_API int  mg_look_button(unsigned parts); /* a small palette button that shows them in a popup */
MG_API int  mg_look_file(const char* path); /* once, at the start: restores what they chose, and saves each change by itself. 1 = there was something */
MG_API void mg_look_themes(const char* const* names, int count); /* offer only these; 0 = every theme */
MG_API const char* mg_look_text(void);      /* what they chose as text, to store it yourself. "" = nothing */
MG_API int  mg_look_apply(const char* text); /* 0 if it is not such a text */
MG_API void mg_look_reset(void);            /* back to your own look */
MG_API const char* mg_user_file(const char* app, const char* name); /* a path in the settings folder of the current user, which is made if needed */
MG_API int  mg_theme_add(const char* name); /* keep the current look as a theme with that name */
MG_API int  mg_theme_save(const char* path); /* a small text file that is easy to edit */
MG_API int  mg_theme_load(const char* path); /* 0 if it cannot be read. Lines left out keep their value */
MG_API const char* mg_theme_text(void); /* the text of such a file */
MG_API int  mg_theme_parse(const char* name, const char* text); /* adds it to the themes */
/* Change the look of only what follows, then take it back. What is left at the end of a frame is taken back by itself. */
MG_API void mg_style_color(int slot, mg_color_t color);
MG_API void mg_style_metric(int slot, float value);
MG_API void mg_style_pop(int count); /* the last count changes */
MG_API void mg_corners(float top_left, float top_right, float bottom_right, float bottom_left); /* radii of the next window, card, button or mg_draw_* shape */
MG_API void mg_zoom(float factor);
/* flow is a wallpaper of broad ribbons that shows off glass */
/* "none", one of the names below, or a registered name. The first 14 are the classic ones: aurora, silk, flow, eclipse, waves, grid, nebula, stars,
 * particles, fireflies, snow, rain, confetti, lights. 70 more come in the groups Space, Nature, Pattern, Tech and Soft, for example galaxy, ocean,
 * hexagons, matrix and plasma. Their shaders are made when one of the group is shown for the first time. */
MG_API void mg_background(const char* effect); /* behind everything. Call it every frame */
MG_API void mg_background_music(float level); /* what backgrounds that react to music hear, 0 to 1. Below 0 = by themselves: what MeGUI plays, and the microphone while it is on */
MG_API void mg_window_effect(const char* effect, float opacity);
MG_API int  mg_background_count(void);
MG_API const char* mg_background_name(int index);
MG_API const char* mg_background_group(const char* name); /* Classic, Space, Nature, Pattern, Tech or Soft; "" = not built in */
MG_API int  mg_background_picker(const char* label, char* name, int capacity); /* a field that opens a gallery with moving pictures of all of them. 1 = another one was chosen */

/* ---- liquid glass --------------------------------------------------------------
 * Glass bends, blurs and tints everything already drawn behind it, also in your own scene when MeGUI is embedded.
 * The themes "liquid" and "liquid light" use it everywhere. The MG_METRIC_GLASS_* sizes shape it. tint: 0xRRGGBBAA, its alpha is how strong. */

MG_API void mg_draw_glass(float x, float y, float w, float h, float radius, mg_color_t tint);
/* Two shapes that flow together like drops when they are closer than blend. x, y, w, h each. */
MG_API void mg_draw_glass_pair(const float* a, const float* b, float radius, float blend, mg_color_t tint);
MG_API void mg_draw_rim(float x, float y, float w, float h, float radius, float strength); /* only the light on the edge */
MG_API void mg_glass_begin(const char* id, float height); /* a sheet of glass. height: controls in one line, like a toolbar; 0: below each other */
MG_API void mg_glass_end(void);

/* ---- animation -----------------------------------------------------------------
 * Ids are strings, scoped like labels. A value starts at its first target, then moves whenever the target changes. */

MG_API float mg_animate(const char* id, float target, float seconds, int easing);
MG_API float mg_spring(const char* id, float target, float stiffness, float damping); /* try 200 and 18 */
MG_API mg_color_t mg_animate_color(const char* id, mg_color_t target, float seconds, int easing);
MG_API float mg_ease(int easing, float t); /* 0..1 to 0..1; back and elastic overshoot */
MG_API float mg_loop(float seconds);  /* 0 to 1, again and again */
MG_API float mg_pulse(float seconds); /* 0 to 1 and back, smoothly */
MG_API float mg_keyframes(const float* times_and_values, int count, float time, int easing); /* count pairs, sorted by time */
MG_API void mg_motion_begin(const char* id, int motion, float seconds, float delay); /* what follows enters like this when it first appears */
MG_API void mg_motion_end(void);
MG_API void mg_motion_replay(const char* id);
MG_API void mg_page_motion(int motion, float seconds, float stagger); /* cards enter one after another on every page change; seconds 0 = off */
MG_API void mg_group_begin(float x, float y, float scale, float opacity); /* move, scale and fade what follows; clicks use the unmoved place */
MG_API void mg_group_begin_ex(float x, float y, float scale_x, float scale_y, float degrees, float opacity, float pivot_x, float pivot_y); /* the same with stretching and turning, clockwise. The pivot is a place in the group: 0, 0 its top left corner, .5, .5 its middle. End it with mg_group_end */
MG_API void mg_group_end(void);
MG_API void mg_animations(int enabled); /* 0 = everything jumps to its end state, for reduced motion */

/* ---- effects and bloom ----------------------------------------------------------- */

MG_API void mg_bloom(float strength, float radius); /* accent colors and effects glow; strength 0 = off, 1 = strong; radius 0..1 */
MG_API int  mg_bloom_preset(const char* name); /* "hint", "soft", "dreamy", "neon", "laser" ... see mg_bloom_preset_name. 0 = no such one */
MG_API int  mg_bloom_preset_count(void);
MG_API const char* mg_bloom_preset_name(int index);
MG_API int  mg_glass_preset(const char* name); /* sets the MG_METRIC_GLASS_* sizes together: "clear", "frosted", "crystal", "water", "prism" ... */
MG_API int  mg_glass_preset_count(void);
MG_API const char* mg_glass_preset_name(int index);
MG_API void mg_emission(float amount); /* how much the next mg_draw_* calls glow, 0..1; -1 = automatic */
MG_API void mg_item_effect(const char* effect, float strength); /* on the previous item or card: glow, edge, shine, pulse, ripple, breathe, neon, rainbow, chase, rings,
    sparkle, orbit, dash, corners, scan, embers, bubbles, electric, spotlight (follows the mouse), burst (when clicked) */
MG_API void mg_burst(const char* kind, float x, float y); /* once: confetti, sparks, ring */
MG_API void mg_text_effect(const char* text, const char* effect, float size); /* shimmer, wave, rainbow, type, gradient; size 0 = normal */
/* Your own background: vec3 effect(vec2 uv, float aspect, float time). uv is 0..1 down and 0..aspect across.
 * Use BACK, BACK2, ACCENT, MOUSE, MUSIC (how loud it is, 0 to 1), HIT (1 at a key or a click, then it fades), PUSH (how the window moves), hash, vnoise, fbm. 0 = did not compile, see mg_error. Then use its name like a built-in one. */
MG_API int  mg_effect_register(const char* name, const char* shader_code);
MG_API const char* mg_effect_name(int effect); /* of a draw command: the name it was registered with. For a renderer of your own. Forms register their own backgrounds by themselves */

/* ---- sound -------------------------------------------------------------------------
 * Plays through the system's output, from any number of sounds at once. Built in: hover, type, tick, click, tab, on, off, open, close, info,
 * success, warning, error, pop, drop, whoosh, chime, glass, camera, alarm. A sound of your own with the same name takes its place. */

enum mg_wave { MG_WAVE_SINE = 0, MG_WAVE_TRIANGLE = 1, MG_WAVE_SQUARE = 2, MG_WAVE_SAW = 3, MG_WAVE_NOISE = 4 };
MG_API void mg_ui_sounds(float volume); /* controls play sounds; 0 = off, which is how it starts */
MG_API void mg_ui_sound(int event, const char* sound); /* another sound for one mg_sound_event; "" = none, NULL = the usual one */
MG_API int  mg_ui_event(void); /* what happened in the last frame as an mg_sound_event, or -1: for your own audio engine */
MG_API const char* mg_sound_event_name(int event);
MG_API int  mg_ui_sound_pack(const char* name); /* other sounds for all of them at once: usual, soft, wood, mechanical, glass, bubbles, arcade, messages only, none */
MG_API const char* mg_ui_sound_pack_name(int index); /* "" after the last */
MG_API int  mg_sound_preset_count(void); /* the sounds that are there without a file */
MG_API const char* mg_sound_preset(int index);
MG_API const char* mg_sound_preset_group(int index);
/* Music that repeats without a gap, and places such as rain or ocean. The one that plays fades away for the next. It is composed by MeGUI, so it is yours to use. */
MG_API int  mg_soundtrack(const char* name, float volume); /* one of the names below, or a sound of your own. "" = silence. The same name again only changes the volume */
MG_API const char* mg_soundtrack_now(void);
MG_API int  mg_soundtrack_count(void);
MG_API const char* mg_soundtrack_name(int index);
MG_API const char* mg_soundtrack_group(int index);
MG_API const char* mg_soundtrack_about(int index);
MG_API int  mg_sound_load(const char* name, const char* path); /* a WAV file: 8, 16, 24 or 32 bit, or float */
MG_API int  mg_sound_load_memory(const char* name, const void* data, int size); /* the bytes of a WAV file */
MG_API int  mg_sound_create(const char* name, const float* samples, int frames, int channels, int rate); /* 1 or 2 channels, -1 to 1 */
MG_API int  mg_sound_tone(const char* name, int wave, float from_hz, float to_hz, float seconds, float volume); /* a tone that slides and fades away */
MG_API int  mg_sound_play(const char* name, float volume, float pitch, float pan); /* pitch 1 = as it is, pan -1 left to 1 right. Returns its number, 0 = no such sound */
MG_API int  mg_sound_loop(const char* name, float volume, float pitch, float pan); /* until mg_sound_stop */
MG_API void mg_sound_set(int number, float volume, float pitch, float pan); /* while it plays */
MG_API void mg_sound_stop(int number, float fade_seconds); /* number 0 = everything */
MG_API int  mg_sound_playing(int number); /* 0 = anything */
MG_API void mg_sound_volume(float volume); /* of everything */
MG_API void mg_sound_level(float* left, float* right); /* how loud it is now, 0 to 1 */
MG_API void mg_sound_spectrum(float* bands, int count); /* 0 to 1 for each, from low to high */
MG_API void mg_visualizer(const char* id, int bands, float height); /* bars that move with the sound */
/* Instead of opening the system's output, hand the sound to your own engine: call mg_sound_mix from its audio thread. */
MG_API void mg_sound_external(int enabled);
MG_API void mg_sound_mix(float* stereo, int frames, int rate); /* left, right, left, right ... */

/* ---- forms: user interfaces from a file ------------------------------------------------
 * Draw them in MeGUI Hub (or in the designer for Visual Studio, or with mg_designer in your own program) and give them life here. Controls are asked for by name.
 * Loading a form works before mg_app_open. */
MG_API int  mg_form_load(const char* form, const char* path);  /* form = the name you give it. 0 when the file is wrong, see mg_error; what was there before stays */
/* A form inside of the program, so there is no file beside it: from then on mg_form_load finds it by the name of its file. source = the file to follow with mg_form_live, or NULL.
 * megui_embed_forms(program form.megui) in CMake does this by itself, and so does the NuGet package. On Windows, mg_form_load also finds resources of the type MEGUI. */
MG_API int  mg_form_embed(const char* name, const char* text, const char* source);
MG_API int  mg_form_parse(const char* form, const char* text); /* the text of such a file */
MG_API int  mg_form_live(const char* form);                    /* every frame: takes over changes of the file while the program runs. 1 = it did */
MG_API int  mg_form_save(const char* form, const char* path);
MG_API const char* mg_form_source(const char* form);           /* texts these functions return are valid until the next call */
MG_API void mg_form_free(const char* form);
MG_API int  mg_form_open(const char* form);                    /* mg_app_open with the size and title of the form */
MG_API int  mg_form_window(const char* form, unsigned flags);  /* the form in a window of its own. How many controls reported something */
MG_API int  mg_form_show(const char* form);                    /* the form inside the current window */
MG_API int  mg_form_size(const char* form, float* width, float* height); /* of its window. A project: of the largest page */
MG_API const char* mg_form_title(const char* form);
MG_API const char* mg_form_control(const char* form, int index); /* the names of all controls, "" after the last. In a project "page/control", as in mg_form_event_name */
MG_API const char* mg_form_gives(const char* form, const char* control); /* what an event of it is about: click, switch, number, range, choice, choices, text, date, color, or "" when it has none */
MG_API int  mg_form_event(const char* form, const char* control); /* 1 = clicked, or changed by the user, in this frame */
MG_API const char* mg_form_event_name(const char* form, int index); /* the names of all of them, "" after the last */
MG_API float mg_form_number(const char* form, const char* control, int part); /* switches 0 or 1, choices from 0, several choices as bits. part: 0, or 0-1 for a range, 0-2 for a date, 0-3 for a color */
MG_API int  mg_form_set_number(const char* form, const char* control, int part, float value);
MG_API const char* mg_form_text(const char* form, const char* control); /* what is typed or chosen, or the label */
MG_API int  mg_form_set_text(const char* form, const char* control, const char* text);
MG_API int  mg_form_rect(const char* form, const char* control, float* xywh); /* where it was drawn. 0 = it is not visible now */
MG_API const char* mg_form_get(const char* form, const char* control, const char* property); /* text, icon, hint, items, value, min, max, step, style, enter, format, tooltip, page, anchor, enabled, visible, x, y, width, height,
 * and the look: opacity, color, accent, fill, edge, radius, line, shadow, glow, font, effect, motion, delay, turn, align. control "" = the form itself: title, width, height, theme, background, backdrop, opacity ... */
MG_API int  mg_form_set(const char* form, const char* control, const char* property, const char* value);
/* Animations are made in MeGUI Hub and belong to the form. Those that start with it, or by a click, need no code. mg_form_set(form, "", "play", name) does the same as mg_form_play. */
MG_API int  mg_form_play(const char* form, const char* animation); /* from its start. 0 = there is none with this name */
MG_API int  mg_form_play_back(const char* form, const char* animation); /* backwards, from where it is */
MG_API int  mg_form_stop(const char* form, const char* animation); /* everything goes back to how it was. "" = all */
MG_API int  mg_form_seek(const char* form, const char* animation, float seconds); /* stands still at that time */
MG_API int  mg_form_playing(const char* form, const char* animation); /* "" = any */
MG_API const char* mg_form_animation(const char* form, int index); /* the names of all, "" after the last */
MG_API const char* mg_form_goes(const char* form); /* where the last click wants to go, when a control has the property "goes" and the form is not part of a project. "" = nowhere */
/* Projects: several pages in one file, made in MeGUI Hub (Pages). A control goes to another page with its property "goes": the name of a page, "back", "close" or a web address.
 * All mg_form_* functions work with a project as if it were a form: mg_form_load loads one, mg_form_window shows the page that is open now, and a control of a page is "page/control":
 *   mg_form_load("app", "app.megui"); mg_form_open("app");
 *   while (mg_app_begin()) { mg_form_window("app", MG_WINDOW_FILL); if (mg_form_event("app", "home/save")) save(mg_form_text("app", "home/name")); mg_app_end(); }
 * Without the page, a name is looked up in the one that is shown. These functions are only for projects: */
MG_API int  mg_project_load(const char* project, const char* path);
MG_API int  mg_project_parse(const char* project, const char* text);
MG_API int  mg_project_save(const char* project, const char* path);
MG_API const char* mg_project_source(const char* project);
MG_API void mg_project_free(const char* project);
MG_API int  mg_project_go(const char* project, const char* page);        /* 0 = there is none with this name */
MG_API int  mg_project_back(const char* project);                        /* the page before. 0 = there is none */
MG_API const char* mg_project_now(const char* project);
MG_API int  mg_project_page_count(const char* project);
MG_API const char* mg_project_page(const char* project, int index);
MG_API const char* mg_project_form(const char* project, const char* page); /* the name of its form. page "" = the one that is shown */
MG_API int  mg_project_add(const char* project, const char* page, const char* form); /* form = its text. Makes the project if there is none */
/* Forms that are ready to use, and blocks to put into your own. In MeGUI Hub: New, and Blocks. mg_form_parse(form, mg_preset_text("Sign in with a picture")) makes one yours. */
MG_API int  mg_preset_count(void);
MG_API const char* mg_preset_name(int index);
MG_API const char* mg_preset_group(const char* preset);
MG_API const char* mg_preset_about(const char* preset);
MG_API int  mg_preset_whole(const char* preset);               /* 1 = a whole form, 0 = a block */
MG_API const char* mg_preset_text(const char* preset);         /* "" when there is none with this name */
MG_API int  mg_form_insert(const char* form, const char* text, const char* into, float x, float y); /* puts the controls of another form into this one, inside of the card or tabs "into" ("" = the form itself). How many, 0 = failed */
/* Elements of your own: controls that belong together, kept for this person under one name. MeGUI Hub lists them next to the
   built-in controls. mg_form_insert puts the text of one into a form. */
MG_API int  mg_element_count(void);
MG_API const char* mg_element_name(int index);
MG_API const char* mg_element_text(const char* name);              /* the text of a form, "" = there is none */
MG_API int  mg_element_save(const char* name, const char* text);   /* 0 = it cannot be read or written, see mg_error */
MG_API void mg_element_remove(const char* name);
/* MeGUI Pro. MeGUI Hub uses this; programs that you make with MeGUI never need a license. A license is a signed text that is checked on this computer, without the internet. */
MG_API int  mg_open_link(const char* address);                 /* in the browser. Only https:// and http:// */
MG_API int  mg_pro(void);                                      /* 1 = a license is in use */
MG_API int  mg_pro_unlock(const char* license);                /* 0 = it is not right or it ended, see mg_error */
MG_API int  mg_pro_keep(void);                                 /* remembers the license on this computer */
MG_API int  mg_pro_find(void);                                 /* uses the one that was kept. 1 = there is one */
MG_API void mg_pro_forget(void);
MG_API int  mg_pro_until(void);                                /* its last day, such as 20271231, 0 = it never ends */
MG_API int  mg_pro_pack(void);                                 /* 1 = this library was built with the icons and sounds of Pro */
enum mg_code_language { MG_CODE_CPP = 0, MG_CODE_C, MG_CODE_CSHARP, MG_CODE_RUST, MG_CODE_LUA, MG_CODE_PYTHON, MG_CODE_JAVASCRIPT, MG_CODE_JAVA, MG_CODE_UNITY, MG_CODE_LUAU, MG_CODE_TYPESCRIPT, MG_CODE_FSHARP, MG_CODE_VISUAL_BASIC, MG_CODE_POWERSHELL, MG_CODE_COUNT };
MG_API const char* mg_form_code(const char* form, int language, int embed); /* a program for the form. embed: with the form inside instead of a file */
MG_API int  mg_designer(const char* form, unsigned flags);     /* the designer, a window like mg_window_begin makes. 1 = the user saved */
MG_API int  mg_form_from_code(const char* form, const char* code); /* takes the form out of a program in any language, or draws what the program asks for. 0 = there is none in it, see mg_error */
MG_API const char* mg_update(void);                            /* asks GitHub once, in the background, for a newer MeGUI. "" = none, or not known yet, otherwise its version. Only the programs of MeGUI call it */
MG_API const char* mg_designer_wish(const char* form);         /* with MG_DESIGNER_SCRIPTS, after mg_designer: "scripts", or "function <control>" when the user wants to see its code. "" = nothing */

/* Several people in one form, up to 4 with the host. The designer has a button for this; here it is for your own programs.
 * It works directly between computers that reach each other: in one network, over a VPN, or with the port forwarded. There is no server in between.
 * The code in the invitation keeps others out, but what is sent is NOT encrypted: use it in networks you trust. */
enum mg_collab_flags { MG_COLLAB_THIS_COMPUTER = 1 /* only programs on this computer can join */, MG_COLLAB_INTERNET = 2 /* asks your router (UPnP) to let people from everywhere in, up to 3 together. The invitation is "" until it has answered. If it does not work mg_collab_message says why, and only your network can join */, MG_COLLAB_UP_TO_3 = 4 /* instead of 4 */ };
enum mg_collab_status { MG_COLLAB_OFF = 0, MG_COLLAB_CONNECTING = 1, MG_COLLAB_HOSTING = 2, MG_COLLAB_JOINED = 3 };
MG_API int  mg_collab_host(const char* form, const char* your_name, int port, unsigned flags); /* port 0 = automatic. 0 = failed, see mg_error */
MG_API const char* mg_collab_invitation(const char* form);     /* of a host: what the others need, such as 192.168.1.20:47110#ABCDEFGH... Everything is encrypted with the code in it */
MG_API int  mg_collab_host_relay(const char* form, const char* your_name, const char* relay, unsigned flags); /* the same for routers that let nobody in: both sides meet at a megui_relay on a server, such as relay.example.com or 203.0.113.5:47100. It cannot read anything */
MG_API int  mg_collab_join(const char* form, const char* invitation, const char* your_name); /* replaces the form by the one of the host as soon as it is connected. 0 = that is no invitation */
MG_API void mg_collab_leave(const char* form);                 /* when the host leaves it ends for everybody. All keep the form */
MG_API int  mg_collab_state(const char* form);                 /* mg_collab_status */
MG_API const char* mg_collab_message(const char* form);        /* why it ended or did not work */
MG_API int  mg_collab_count(const char* form);                 /* members, you too */
MG_API int  mg_collab_most(const char* form);                  /* how many can be there at the same time: 3 or 4, and 5 when the host has MeGUI Pro */
MG_API const char* mg_collab_member(const char* form, int index); /* a name */
MG_API const char* mg_collab_doing(const char* form, int index);  /* what this member edits, for example "Moving save" */

/* ---- utilities ----------------------------------------------------------------- */

MG_API void mg_push_id(const char* id);
MG_API void mg_pop_id(void);
MG_API void mg_disabled_begin(int disabled);
MG_API void mg_disabled_end(void);
MG_API void mg_filter(const char* text); /* hide controls whose label does not match; "" = off */
MG_API int  mg_item_hovered(void);
MG_API int  mg_item_right_clicked(void);
MG_API int  mg_shortcut(int key, int mods); /* 1 on the frame it is pressed */
MG_API const char* mg_key_name(int key);
MG_API float mg_time(void);
MG_API float mg_fps(void);
MG_API int  mg_stat_draw_calls(void);
MG_API int  mg_stat_primitives(void);
/* Undo for every control. It goes back one drag, click or stretch of typing at a time, and the control reports a change. */
MG_API int  mg_undo(void); /* 1 = there was something to undo */
MG_API int  mg_redo(void);
MG_API int  mg_can_undo(void);
MG_API int  mg_can_redo(void);
MG_API void mg_undo_keys(void); /* every frame: Ctrl+Z, Ctrl+Y and Ctrl+Shift+Z */
/* For developers */
MG_API void mg_inspector(int* open); /* a window with speed, shapes and a picker for controls. Outside other windows; open may be NULL */
MG_API int  mg_theme_editor(void); /* controls for every color and size of the theme, and a button that copies them as code */
/* All file paths are UTF-8. */
MG_API int  mg_state_save(const char* path); /* every control's value, keyed by its place in the UI */
MG_API int  mg_state_load(const char* path); /* a control takes its value the next time it is shown */
MG_API int  mg_screenshot(const char* path); /* PNG of the frame that ends next. Separate windows of the app become name-1.png, name-2.png ... */

/* ---- fonts, icons, images --------------------------------------------------------- */

MG_API int  mg_font(const char* regular_path, const char* bold_path); /* replace the built-in font */
MG_API int  mg_font_code(const char* path); /* text areas with MG_TEXT_CODE; default is the system monospace font */
MG_API int  mg_font_fallback(const char* path); /* used for characters the main font lacks */
MG_API void mg_icon_register(const char* name, const char* svg_path); /* 24x24 stroke path data */
/* Any icon can carry a small sign: "folder+check". Signs: plus minus x check alert up down clock, and off, which crosses it out. */
MG_API int  mg_icon_picker(const char* label, char* icon, int capacity); /* a field that opens all icons, with a search */
MG_API int  mg_icon_count(void);
MG_API const char* mg_icon_name(int index);
MG_API unsigned mg_texture_create(const unsigned char* rgba, int width, int height);
MG_API void mg_texture_destroy(unsigned texture);
MG_API unsigned mg_texture_wrap(void* native); /* your own GL texture name, ID3D11ShaderResourceView*, or ID3D12Resource* in the PIXEL_SHADER_RESOURCE state */
MG_API void mg_image(unsigned texture, float width, float height); /* width 0 = fill */

/* ---- custom widgets ------------------------------------------------------------------ */

MG_API int  mg_item(const char* id, float width, float height, float* rect); /* width 0 = fill; rect = x,y,w,h; returns mg_item_state */
MG_API void mg_draw_rect(float x, float y, float w, float h, float radius, mg_color_t color);
MG_API void mg_draw_gradient(float x, float y, float w, float h, float radius, mg_color_t from, mg_color_t to, int vertical);
MG_API void mg_draw_border(float x, float y, float w, float h, float radius, float thickness, mg_color_t color);
MG_API void mg_draw_shadow(float x, float y, float w, float h, float radius, float blur, mg_color_t color);
MG_API void mg_draw_line(float x1, float y1, float x2, float y2, float thickness, mg_color_t color);
MG_API void mg_draw_figure(float x, float y, float w, float h, int points, float inner, float round, mg_color_t color, mg_color_t color2, float degrees, float line, mg_color_t line_color); /* points: 0 ellipse, 1 heart, 2 cross, 3 and more a polygon. inner below 1: a ring, a star. color to color2 is a gradient in the direction of degrees */
MG_API void mg_draw_circle(float x, float y, float radius, mg_color_t color);
MG_API void mg_draw_text(float x, float y, float size, int bold, mg_color_t color, const char* text);
MG_API float mg_text_width(const char* text, float size, int bold);
MG_API void mg_draw_icon(float x, float y, float size, mg_color_t color, const char* icon);
MG_API void mg_mouse(float* x, float* y);

#ifdef __cplusplus
}
#endif
#endif
