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

#ifdef __cplusplus
extern "C" {
#endif

typedef unsigned int mg_color_t; /* 0xRRGGBBAA */

/* ---- enums ------------------------------------------------------------ */

enum mg_app_flags {
    MG_APP_BORDERLESS  = 1, /* no OS title bar; drag the UI header to move */
    MG_APP_TRANSPARENT = 2, /* see-through framebuffer, for rounded borderless windows */
    MG_APP_FIXED_SIZE  = 4,
    MG_APP_NO_VSYNC    = 8,
    MG_APP_HIDDEN      = 16, /* off-screen rendering */
    MG_APP_POWER_SAVE  = 32, /* sleep while nothing moves */
    MG_APP_SINGLE_WINDOW = 64 /* panels and floating windows cannot leave the app window */
};

enum mg_window_flags {
    MG_WINDOW_FILL      = 1, /* cover the whole app surface */
    MG_WINDOW_NO_MOVE   = 2,
    MG_WINDOW_NO_RESIZE = 4,
    MG_WINDOW_NO_SHADOW = 8
};

enum mg_sidebar_style {
    MG_SIDEBAR_FULL    = 0, /* icon and label side by side */
    MG_SIDEBAR_STACKED = 1, /* icon above label */
    MG_SIDEBAR_ICONS   = 2  /* icons only, label as tooltip */
};

enum mg_button_style { MG_BUTTON_DEFAULT = 0, MG_BUTTON_ACCENT = 1, MG_BUTTON_GHOST = 2, MG_BUTTON_DANGER = 3 };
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
enum mg_easing { MG_EASE_LINEAR = 0, MG_EASE_IN = 1, MG_EASE_OUT = 2, MG_EASE_IN_OUT = 3, MG_EASE_BACK = 4, MG_EASE_ELASTIC = 5, MG_EASE_BOUNCE = 6 };
enum mg_motion_kind { MG_MOTION_FADE = 0, MG_MOTION_UP = 1, MG_MOTION_DOWN = 2, MG_MOTION_LEFT = 3, MG_MOTION_RIGHT = 4, MG_MOTION_ZOOM = 5, MG_MOTION_POP = 6 };

enum mg_item_state { MG_ITEM_HOVERED = 1, MG_ITEM_HELD = 2, MG_ITEM_CLICKED = 4, MG_ITEM_RIGHT_CLICKED = 8 };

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
    MG_METRIC_COUNT
};

/* ---- app: a window with a renderer, ready to use ------------------------ */

MG_API int   mg_app_open(const char* title, int width, int height, unsigned flags); /* 0 on failure, see mg_error */
MG_API int   mg_app_begin(void); /* start a frame; returns 0 when the app should quit */
MG_API void  mg_app_end(void);   /* draw the frame */
MG_API void  mg_app_quit(void);
MG_API void  mg_app_close(void); /* destroy the window and free everything */
MG_API void* mg_app_handle(void); /* GLFWwindow* */
MG_API const char* mg_error(void);
MG_API const char* mg_version(void);

/* ---- embed: use MeGUI inside your own OpenGL 3.3+ or Direct3D 11 program ---- */

typedef void* (*mg_gl_loader)(const char* name);
MG_API int  mg_embed_init(mg_gl_loader loader); /* NULL = headless: for tests, or to draw it yourself with mg_draw_data */
MG_API int  mg_embed_init_d3d11(void* device, void* context); /* ID3D11Device and ID3D11DeviceContext; draws to the bound render target */
MG_API void mg_embed_shutdown(void);
MG_API void mg_frame_begin(float width, float height, float scale, float dt);
MG_API void mg_frame_end(void);
MG_API void mg_input_mouse(float x, float y);
MG_API void mg_input_button(int button, int down); /* 0 left, 1 right, 2 middle, 3-4 side */
MG_API void mg_input_scroll(float dx, float dy);
MG_API void mg_input_key(int key, int down, int mods); /* GLFW key codes; mods: 1 shift, 2 ctrl, 4 alt, 8 super */
MG_API void mg_input_char(unsigned codepoint);
MG_API int  mg_wants_mouse(void);
MG_API int  mg_wants_keyboard(void);
typedef const char* (*mg_clipboard_get_fn)(void);
typedef void (*mg_clipboard_set_fn)(const char* text);
MG_API void mg_clipboard_hooks(mg_clipboard_get_fn get, mg_clipboard_set_fn set);

/* Write your own renderer (Vulkan, Metal, an engine): start headless, call this after mg_frame_end and draw it.
 * Each instance is a quad: draw 4 vertices as a triangle strip per instance with the shaders from mg_shader_source. */
typedef struct mg_draw_command { int first, count; unsigned texture; int blur; /* 1 = copy and blur the target first */ int effect; /* 0, or the nth registered effect */ } mg_draw_command;
typedef struct mg_draw_list {
    const void* instances;     /* 80 bytes each: rect, uv, clip (float4), three RGBA8 colors, uint corners and glow, float4 radius, border, softness, kind */
    int instance_count, instance_size;
    const mg_draw_command* commands;
    int command_count;
    const unsigned char* atlas; /* one byte per pixel, atlas_size squared */
    int atlas_size, atlas_first_row, atlas_rows; /* rows that changed since the last call */
    int width, height;          /* target size in pixels */
    float time, bloom, bloom_radius;
} mg_draw_list;
enum mg_shader { MG_SHADER_GLSL_VERTEX = 0, MG_SHADER_GLSL_FRAGMENT = 1, MG_SHADER_GLSL_POST_VERTEX = 2, MG_SHADER_GLSL_POST_FRAGMENT = 3, MG_SHADER_HLSL = 4, MG_SHADER_HLSL_POST = 5 };
MG_API const mg_draw_list* mg_draw_data(void);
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
MG_API int  mg_radio(const char* label, int* current, int value);
MG_API int  mg_slider_float(const char* label, float* value, float min, float max, const char* format);
MG_API int  mg_slider_int(const char* label, int* value, int min, int max, const char* format);
MG_API int  mg_range(const char* label, float* low, float* high, float min, float max, const char* format);
MG_API int  mg_number(const char* label, float* value, float step, float min, float max, const char* format);
MG_API int  mg_combo(const char* label, int* current, const char* const* items, int count);
MG_API int  mg_multi_combo(const char* label, unsigned* mask, const char* const* items, int count); /* up to 32 */
MG_API int  mg_input_text(const char* label, char* buffer, int capacity, const char* hint, unsigned flags);
MG_API int  mg_text_area(const char* id, char* buffer, int capacity, float height, unsigned flags);
MG_API int  mg_keybind(const char* label, int* key); /* key code, or -(button + 1) for mouse buttons; 0 = none */
MG_API int  mg_color(const char* label, float* rgba);
MG_API int  mg_selectable(const char* label, const char* icon, int selected);

/* ---- text and feedback ----------------------------------------------------- */

MG_API void mg_text(const char* text); /* wraps */
MG_API void mg_text_muted(const char* text);
MG_API void mg_text_colored(const char* text, mg_color_t color);
MG_API void mg_heading(const char* text);
MG_API void mg_badge(const char* label, const char* value, int level);
MG_API void mg_separator(void);
MG_API void mg_space(float height);
MG_API void mg_describe(const char* text); /* small text under the next toggle, checkbox or slider */
MG_API void mg_tooltip(const char* text);  /* for the previous item */
MG_API void mg_progress(const char* label, float fraction);
MG_API void mg_spinner(float size);
MG_API void mg_notify(int level, const char* title, const char* text, float seconds);
MG_API void mg_loading(const char* title, const char* status, float fraction); /* full window; fraction < 0 = unknown */

/* ---- data ------------------------------------------------------------------ */

MG_API int  mg_tree_begin(const char* label, const char* icon, int* selected, int value); /* 1 = open: call mg_tree_end */
MG_API void mg_tree_end(void);
MG_API int  mg_tree_leaf(const char* label, const char* icon, int* selected, int value);
MG_API int  mg_table_begin(const char* id, const char* const* headers, int columns, float height); /* 1 = sort changed */
MG_API void mg_table_sort(int* column, int* descending); /* column is -1 when unsorted */
MG_API int  mg_table_row(int selected); /* 1 = clicked */
MG_API void mg_table_cell(const char* text);
MG_API void mg_table_cell_badge(const char* text, int level);
MG_API void mg_table_end(void);
MG_API void mg_log_begin(const char* id, float height); /* follows new lines until scrolled up */
MG_API void mg_log_line(int level, const char* time, const char* text);
MG_API void mg_log_end(void);
MG_API void mg_stat(const char* label, const char* value, const char* change, int level, const float* history, int count);
MG_API void mg_plot_line(const char* id, const float* values, int count, float min, float max, float height);
MG_API void mg_plot_bars(const char* id, const float* values, int count, float min, float max, float height);
MG_API void mg_gauge(const char* label, const char* value, float fraction);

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

/* ---- drag and drop, long lists ------------------------------------------------- */

MG_API int  mg_drag_source(const char* type, int payload, const char* label); /* the previous item can be dragged; 1 while it is */
MG_API int  mg_drop_target(const char* type, int* payload); /* the previous item accepts that type; 1 when something was dropped */
MG_API void mg_list_begin(const char* id, float height, int count, float item_height, int* first, int* last); /* draw only items first..last-1 */
MG_API void mg_list_end(void);

/* ---- look -------------------------------------------------------------------- */

MG_API int  mg_theme(const char* name); /* cross-fades; 0 if unknown */
MG_API int  mg_theme_count(void);
MG_API const char* mg_theme_name(int index);
MG_API void mg_accent(mg_color_t color, mg_color_t gradient_end);
MG_API void mg_theme_color(int slot, mg_color_t color);
MG_API void mg_theme_metric(int slot, float value);
MG_API mg_color_t mg_theme_color_get(int slot);
MG_API void mg_zoom(float factor);
/* none, aurora, silk, eclipse, waves, grid, nebula, stars, particles, fireflies, snow, rain, confetti, lights, or a registered name */
MG_API void mg_background(const char* effect);
MG_API void mg_window_effect(const char* effect, float opacity);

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
MG_API void mg_group_end(void);
MG_API void mg_animations(int enabled); /* 0 = everything jumps to its end state, for reduced motion */

/* ---- effects and bloom ----------------------------------------------------------- */

MG_API void mg_bloom(float strength, float radius); /* accent colors and effects glow; strength 0 = off, 1 = strong; radius 0..1 */
MG_API void mg_emission(float amount); /* how much the next mg_draw_* calls glow, 0..1; -1 = automatic */
MG_API void mg_item_effect(const char* effect, float strength); /* on the previous item or card: glow, edge, shine, pulse, ripple */
MG_API void mg_burst(const char* kind, float x, float y); /* once: confetti, sparks, ring */
MG_API void mg_text_effect(const char* text, const char* effect, float size); /* shimmer, wave, rainbow, type, gradient; size 0 = normal */
/* Your own background: vec3 effect(vec2 uv, float aspect, float time). uv is 0..1 down and 0..aspect across.
 * Use BACK, BACK2, ACCENT, MOUSE, hash, vnoise, fbm. 0 = did not compile, see mg_error. Then use its name like a built-in one. */
MG_API int  mg_effect_register(const char* name, const char* shader_code);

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
/* All file paths are UTF-8. */
MG_API int  mg_state_save(const char* path); /* every control's value, keyed by its place in the UI */
MG_API int  mg_state_load(const char* path); /* a control takes its value the next time it is shown */
MG_API int  mg_screenshot(const char* path); /* PNG of the frame that ends next. Separate windows of the app become name-1.png, name-2.png ... */

/* ---- fonts, icons, images --------------------------------------------------------- */

MG_API int  mg_font(const char* regular_path, const char* bold_path); /* replace the built-in font */
MG_API int  mg_font_code(const char* path); /* text areas with MG_TEXT_CODE; default is the system monospace font */
MG_API int  mg_font_fallback(const char* path); /* used for characters the main font lacks */
MG_API void mg_icon_register(const char* name, const char* svg_path); /* 24x24 stroke path data */
MG_API int  mg_icon_count(void);
MG_API const char* mg_icon_name(int index);
MG_API unsigned mg_texture_create(const unsigned char* rgba, int width, int height);
MG_API void mg_texture_destroy(unsigned texture);
MG_API unsigned mg_texture_wrap(void* native); /* your own GL texture name, or ID3D11ShaderResourceView* */
MG_API void mg_image(unsigned texture, float width, float height); /* width 0 = fill */

/* ---- custom widgets ------------------------------------------------------------------ */

MG_API int  mg_item(const char* id, float width, float height, float* rect); /* width 0 = fill; rect = x,y,w,h; returns mg_item_state */
MG_API void mg_draw_rect(float x, float y, float w, float h, float radius, mg_color_t color);
MG_API void mg_draw_gradient(float x, float y, float w, float h, float radius, mg_color_t from, mg_color_t to, int vertical);
MG_API void mg_draw_border(float x, float y, float w, float h, float radius, float thickness, mg_color_t color);
MG_API void mg_draw_shadow(float x, float y, float w, float h, float radius, float blur, mg_color_t color);
MG_API void mg_draw_line(float x1, float y1, float x2, float y2, float thickness, mg_color_t color);
MG_API void mg_draw_circle(float x, float y, float radius, mg_color_t color);
MG_API void mg_draw_text(float x, float y, float size, int bold, mg_color_t color, const char* text);
MG_API float mg_text_width(const char* text, float size, int bold);
MG_API void mg_draw_icon(float x, float y, float size, mg_color_t color, const char* icon);
MG_API void mg_mouse(float* x, float* y);

#ifdef __cplusplus
}
#endif
#endif
