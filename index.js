// MeGUI for Node.js. Controls return the new value, and changed() tells whether the last one was changed.
import { dlopen } from "node:process";
import { existsSync } from "node:fs";
import { library, target } from "./library.js";

if (!existsSync(library)) throw new Error(`MeGUI has no native library for ${target}. Install CMake and a C++ compiler, then run "npm run build" in the megui folder.`);
const loaded = { exports: {} };
dlopen(loaded, library);
/** The C API, one to one. See native/include/megui.h. */
export const native = loaded.exports;
export const version = native.mg_version();

const LEVELS = { info: 0, success: 1, warning: 2, error: 3 };
const STYLES = { default: 0, accent: 1, ghost: 2, danger: 3 };
const SIDEBARS = { full: 0, stacked: 1, icons: 2 };
const SIDES = { center: 0, left: 1, right: 2, top: 3, bottom: 4, below: 5, float: 6, outside: 7 };
const EASES = { linear: 0, in: 1, out: 2, inOut: 3, back: 4, elastic: 5, bounce: 6 };
const MOTIONS = { fade: 0, up: 1, down: 2, left: 3, right: 4, zoom: 5, pop: 6 };
const pick = (options, name) => {
  if (!Object.hasOwn(options, name)) throw new TypeError(`"${name}" is not one of ${Object.keys(options).join(", ")}`);
  return options[name];
};

// Reused for every call. Nothing may keep them while a callback runs.
const i32 = new Int32Array(1), second = new Int32Array(1), f32 = new Float32Array(4), f32b = new Float32Array(1);
const encoder = new TextEncoder(), decoder = new TextDecoder();
let running = false, wasChanged = false;
const did = (result) => (wasChanged = result !== 0);

function body(build, name) {
  if (typeof build !== "function") throw new TypeError(`${name} needs a function that draws its contents`);
  return build;
}
/** Runs the function, then closes the part, also when the function throws. */
function run(fn, end) {
  try { fn(); } finally { end(); }
}
/** Lets people leave out the arguments before the function. */
function late(args) {
  const i = args.findIndex((a) => typeof a === "function");
  if (i < 0 || i === args.length - 1) return args;
  return [...args.slice(0, i), ...Array(args.length - 1 - i).fill(undefined), args[i]];
}
function choose(current, value, call) {
  const before = current === value ? 1 : 0;
  i32[0] = before;
  did(call(i32));
  return !before && i32[0] ? value : current;
}
function float(value, call) {
  f32[0] = value;
  const before = f32[0];
  did(call(f32));
  return f32[0] === before ? value : f32[0]; // keep the exact number
}
function edit(text, room, call) {
  const data = encoder.encode(String(text ?? "").split("\0")[0]);
  const buffer = new Uint8Array(data.length + room);
  buffer.set(data);
  return did(call(buffer)) ? decoder.decode(buffer.subarray(0, buffer.indexOf(0))) : text;
}
const textFlags = ({ password, readOnly, lineNumbers, code } = {}) => (password ? 1 : 0) | (readOnly ? 2 : 0) | (lineNumbers ? 4 : 0) | (code ? 8 : 0);

function start(ok) {
  if (!ok) throw new Error(`MeGUI: ${native.mg_error()}`);
  running = true;
}
function claim() {
  if (running) throw new Error("MeGUI is already running");
}

// ---- app ----------------------------------------------------------------------

/** Opens a window and calls the function for every frame. The promise ends when the window closes. Timers, fetch and other events keep working. */
export async function open(title, width, height, options, frame) {
  [options, frame] = late([options, frame]);
  const { systemFrame = false, fixedSize = false, vsync = true, hidden = false, powerSave = false, singleWindow = false } = options ?? {};
  body(frame, "open");
  claim();
  start(native.mg_app_open(title, width, height, (systemFrame ? 0 : 3) | (fixedSize ? 4 : 0) | (vsync ? 0 : 8) | (hidden ? 16 : 0) | (powerSave ? 32 : 0) | (singleWindow ? 64 : 0)));
  try {
    while (native.mg_app_begin()) {
      frame();
      native.mg_app_end();
      await new Promise(setImmediate);
    }
  } finally {
    running = false;
    native.mg_app_close();
  }
}
/** Closes the app after this frame. */
export function quit() { native.mg_app_quit(); }
/** Whether the last control was changed or clicked. */
export function changed() { return wasChanged; }

/** Runs the UI without a window, for tests. */
export function headless(width = 800, height = 600) {
  claim();
  start(native.mg_headless());
  return {
    frame(build, seconds = 1 / 60) { native.mg_frame_begin(width, height, 1, seconds); run(body(build, "frame"), native.mg_frame_end); },
    mouse(x, y) { native.mg_input_mouse(x, y); },
    mouseButton(button, down) { native.mg_input_button(button, down ? 1 : 0); },
    scroll(x, y) { native.mg_input_scroll(x, y); },
    key(key, down, mods = 0) { native.mg_input_key(key, down ? 1 : 0, mods); },
    type(text) { for (const ch of text) native.mg_input_char(ch.codePointAt(0)); },
    close() { if (running) { running = false; native.mg_embed_shutdown(); } },
  };
}

// ---- structure -------------------------------------------------------------

/** Fills the app, or floats inside it when you give a size. */
export function window(title, width, height, options, build) {
  [width, height, options, build] = late([width, height, options, build]);
  const { move = true, resize = true, shadow = true } = options ?? {};
  const fn = body(build, "window");
  const open = native.mg_window_begin(title, width ?? 0, height ?? 0, (width > 0 ? 0 : 1) | (move ? 0 : 2) | (resize ? 0 : 4) | (shadow ? 0 : 8));
  run(open ? fn : () => {}, native.mg_window_end);
}
/** Where the next floating window first appears. */
export function windowPosition(x, y) { native.mg_window_position(x, y); }
/** Minimize and close buttons. True when close was clicked. */
export function windowControls() { return did(native.mg_window_controls()); }
export function sidebar(style, width, build) {
  [style, width, build] = late([style, width, build]);
  const fn = body(build, "sidebar");
  native.mg_sidebar_begin(pick(SIDEBARS, style ?? "full"), width ?? 0);
  run(fn, native.mg_sidebar_end);
}
/** Pins what follows to the bottom of the sidebar. */
export function sidebarBottom() { native.mg_sidebar_bottom(); }
export function brand(title, subtitle = "", icon = "") { native.mg_brand(title, subtitle, icon); }
export function navGroup(label) { native.mg_nav_group(label); }
/** A navigation entry: `page = ui.nav("Home", "home", page, "home")`. Values can be anything you can compare with ===. */
export function nav(label, icon, current, value) { return choose(current, value, (v) => native.mg_nav_item(label, icon, v, 1)); }
export function profile(name, detail = "") { return did(native.mg_profile(name, detail)); }
export function header(build) { const fn = body(build, "header"); native.mg_header_begin(); run(fn, native.mg_header_end); }
/** Aligns what follows in the header to the right. */
export function headerRight() { native.mg_header_right(); }
export function title(title, subtitle = "") { native.mg_title(title, subtitle); }
export function tabs(id, current, items) { i32[0] = current; did(native.mg_tabs(id, items, items.length, i32)); return i32[0]; }
export function iconButton(id, icon, tooltip = "") { return did(native.mg_icon_button(id, icon, tooltip)); }
export function footer(left, right = "") { native.mg_footer(left, right); }
/** The scrolling page area. */
export function content(build) { const fn = body(build, "content"); native.mg_content_begin(); run(fn, native.mg_content_end); }
/** Call `nextColumn` between columns. */
export function columns(count, build) { const fn = body(build, "columns"); native.mg_columns_begin(count); run(fn, native.mg_columns_end); }
export function nextColumn() { native.mg_column_next(); }
/** The next items share one line equally. */
export function row(count, build) { const fn = body(build, "row"); native.mg_row_begin(count); run(fn, native.mg_row_end); }
export function card(title, icon, build) {
  [icon, build] = late([icon, build]); const fn = body(build, "card"); native.mg_card_begin(title, icon ?? ""); run(fn, native.mg_card_end);
}
/** A card with a switch in its header. Its controls dim while it is off. */
export function cardToggle(title, icon, enabled, build) {
  const fn = body(build, "cardToggle");
  i32[0] = enabled ? 1 : 0;
  native.mg_card_toggle_begin(title, icon, i32);
  const value = i32[0] !== 0;
  run(fn, native.mg_card_end);
  return value;
}
/** A card with a fixed height that scrolls. Height 0 fills the space left. */
export function panel(title, icon, height, build) { const fn = body(build, "panel"); native.mg_panel_begin(title, icon, height); run(fn, native.mg_panel_end); }
export function scroll(id, height, build) { const fn = body(build, "scroll"); native.mg_scroll_begin(id, height); run(fn, native.mg_scroll_end); }
/** Two panes with a divider. Returns the new ratio. */
export function split(id, ratio, first, second, { stacked = false, height = 0 } = {}) {
  body(first, "split"); body(second, "split");
  f32[0] = ratio;
  const before = f32[0];
  native.mg_split_begin(id, stacked ? 1 : 0, f32, height);
  const value = f32[0] === before ? ratio : f32[0];
  run(() => { first(); native.mg_split_next(); second(); }, native.mg_split_end);
  return value;
}

// ---- docking, menus, drag and drop, long lists -----------------------------

/** An area with panels that people drag to rearrange. Height 0 fills the space left. */
export function dock(id, height, build) {
  [height, build] = late([height, build]); const fn = body(build, "dock"); native.mg_dock_begin(id, height ?? 0); run(fn, native.mg_dock_end);
}
/** Side and size only matter the first time. Give `open` to show a close button. Returns whether it is still open. */
export function dockPanel(title, icon, options, build) {
  [options, build] = late([options, build]);
  const fn = body(build, "dockPanel"), { side = "center", size = 0, open } = options ?? {};
  i32[0] = open ? 1 : 0;
  const visible = native.mg_dock_panel_begin(title, icon, open === undefined ? null : i32, pick(SIDES, side), size);
  const still = open === undefined || i32[0] !== 0;
  if (visible) run(fn, native.mg_dock_panel_end);
  return still;
}
/** Brings a panel's tab to the front. */
export function dockShow(dock, panel) { native.mg_dock_show(dock, panel); }
/** Goes back to the starting layout. */
export function dockReset(dock) { native.mg_dock_reset(dock); }
/** A button that opens a menu. Fits in a header. */
export function menu(label, build) { const fn = body(build, "menu"); if (native.mg_menu_begin(label)) run(fn, native.mg_menu_end); }
/** The shortcut is only shown. Use `shortcut` to react to it. */
export function menuItem(label, icon = "", shortcut = "") { return did(native.mg_menu_item(label, icon, shortcut)); }
/** Lets people drag the previous item. True while they do. */
export function dragSource(type, payload, label = "") { return native.mg_drag_source(type, payload, label) !== 0; }
/** Lets the previous item accept a drag of this type. Returns the payload when something was dropped. */
export function dropTarget(type) { i32[0] = 0; return native.mg_drop_target(type, i32) ? i32[0] : undefined; }
/** Calls the function only for the rows on screen, so a million cost the same as twenty. */
export function list(id, height, count, rowHeight, build) {
  const fn = body(build, "list");
  native.mg_list_begin(id, height, count, rowHeight, i32, second);
  const from = i32[0], to = second[0];
  run(() => { for (let i = from; i < to; i++) fn(i); }, native.mg_list_end);
}

// ---- controls --------------------------------------------------------------

export function button(label, style = "default", icon = "") { return did(native.mg_button_ex(label, icon, pick(STYLES, style))); }
export function toggle(label, value) { i32[0] = value ? 1 : 0; did(native.mg_toggle(label, i32)); return i32[0] !== 0; }
export function checkbox(label, value) { i32[0] = value ? 1 : 0; did(native.mg_checkbox(label, i32)); return i32[0] !== 0; }
export function radio(label, current, value) { return choose(current, value, (v) => native.mg_radio(label, v, 1)); }
/** `format` is a C format with one number, such as `"%.0f%%"`. */
export function slider(label, value, min, max, format = "%.2f") { return float(value, (v) => native.mg_slider_float(label, v, min, max, format)); }
export function sliderInt(label, value, min, max, format = "%d") { i32[0] = value; did(native.mg_slider_int(label, i32, min, max, format)); return i32[0]; }
/** `[near, far] = ui.range("Distance", near, far, 0, 100)` */
export function range(label, low, high, min, max, format = "%.0f") {
  const a = new Float32Array([low]), b = new Float32Array([high]);
  did(native.mg_range(label, a, b, min, max, format));
  return [a[0] === Math.fround(low) ? low : a[0], b[0] === Math.fround(high) ? high : b[0]];
}
export function number(label, value, step = 1, min = -1e9, max = 1e9, format = "%.0f") { return float(value, (v) => native.mg_number(label, v, step, min, max, format)); }
export function combo(label, current, items) { i32[0] = current; did(native.mg_combo(label, i32, items, items.length)); return i32[0]; }
/** Any of up to 32 items, as a list of their names. */
export function multiCombo(label, chosen, items) {
  if (items.length > 32) throw new RangeError("at most 32 items");
  const mask = new Uint32Array(1);
  items.forEach((item, i) => { if (chosen.includes(item)) mask[0] |= 1 << i; });
  const before = mask[0];
  did(native.mg_multi_combo(label, mask, items, items.length));
  return mask[0] === before ? chosen : items.filter((_, i) => (mask[0] >>> i) & 1);
}
/** A key code, or -(button + 1) for a mouse button. 0 is none. */
export function keybind(label, key) { i32[0] = key; did(native.mg_keybind(label, i32)); return i32[0]; }
/** Red, green, blue and alpha from 0 to 1. */
export function color(label, rgba) {
  const v = new Float32Array(4);
  for (let i = 0; i < 4; i++) v[i] = rgba[i] ?? 1;
  const before = v.slice();
  did(native.mg_color(label, v));
  return v.every((x, i) => x === before[i]) ? rgba : [...v];
}
export function selectable(label, selected, icon = "") { return did(native.mg_selectable(label, icon, selected ? 1 : 0)); }
export function search(id, text, hint = "Search") { return edit(text, 512, (b) => native.mg_search(id, b, b.length, hint)); }
export function input(label, text, hint = "", options) { return edit(text, 4096, (b) => native.mg_input_text(label, b, b.length, hint, textFlags(options))); }
/** Several lines of text. Height 0 fills the space left. */
export function textArea(id, text, height = 0, options) { return edit(text, 65536, (b) => native.mg_text_area(id, b, b.length, height, textFlags(options))); }

// ---- text and feedback -----------------------------------------------------

export function text(text, rgba) { rgba === undefined ? native.mg_text(text) : native.mg_text_colored(text, rgba); }
export function muted(text) { native.mg_text_muted(text); }
export function heading(text) { native.mg_heading(text); }
export function badge(label, value, level = "info") { native.mg_badge(label, value, pick(LEVELS, level)); }
export function separator() { native.mg_separator(); }
export function space(height) { native.mg_space(height); }
/** Small text under the next toggle, checkbox or slider. */
export function describe(text) { native.mg_describe(text); }
/** Tooltip for the previous item. */
export function tooltip(text) { native.mg_tooltip(text); }
export function progress(label, fraction) { native.mg_progress(label, fraction); }
export function spinner(size = 22) { native.mg_spinner(size); }
export function notify(level, title, text = "", seconds = 4) { native.mg_notify(pick(LEVELS, level), title, text, seconds); }
/** A loading screen over the whole window. No fraction means the progress is unknown. */
export function loading(title, status = "", fraction = -1) { native.mg_loading(title, status, fraction); }

// ---- data ------------------------------------------------------------------

/** A tree branch. The function gets the selected value and returns it. */
export function tree(label, icon, selected, value, build) {
  const fn = body(build, "tree");
  let open = 0;
  selected = choose(selected, value, (v) => (open = native.mg_tree_begin(label, icon, v, 1)));
  if (open) run(() => { selected = fn(selected); }, native.mg_tree_end);
  return selected;
}
export function leaf(label, icon, selected, value) { return choose(selected, value, (v) => native.mg_tree_leaf(label, icon, v, 1)); }
/** The function gets the column the user sorted by. Sort your data, then add rows. */
export function table(id, headers, height, build) {
  [height, build] = late([height, build]);
  const fn = body(build, "table");
  native.mg_table_begin(id, headers, headers.length, height ?? 0);
  native.mg_table_sort(i32, second);
  const column = i32[0] < 0 ? undefined : i32[0], descending = second[0] !== 0;
  run(() => fn(column, descending), native.mg_table_end);
}
/** Starts a row. True when it was clicked. */
export function tableRow(selected = false) { return did(native.mg_table_row(selected ? 1 : 0)); }
/** With a level it is a badge. */
export function cell(text, level) { level === undefined ? native.mg_table_cell(text) : native.mg_table_cell_badge(text, pick(LEVELS, level)); }
/** Add lines with `logLine`. */
export function log(id, height, build) { const fn = body(build, "log"); native.mg_log_begin(id, height); run(fn, native.mg_log_end); }
export function logLine(level, time, text) { native.mg_log_line(pick(LEVELS, level), time, text); }
export function stat(label, value, change = "", level = "success", history = []) {
  native.mg_stat(label, value, change, pick(LEVELS, level), Float32Array.from(history), history.length);
}
/** Equal min and max fit the data. */
export function plotLine(id, values, height = 130, min = 0, max = 0) { native.mg_plot_line(id, Float32Array.from(values), values.length, min, max, height); }
export function plotBars(id, values, height = 130, min = 0, max = 0) { native.mg_plot_bars(id, Float32Array.from(values), values.length, min, max, height); }
export function gauge(label, value, fraction) { native.mg_gauge(label, value, fraction); }

// ---- popups ----------------------------------------------------------------

/** A gear on the previous toggle, checkbox or card that opens more options. */
export function settings(build) { const fn = body(build, "settings"); if (native.mg_settings_begin()) run(fn, native.mg_settings_end); }
export function openPopup(id) { native.mg_popup_open(id); }
export function popup(id, width, build) { const fn = body(build, "popup"); if (native.mg_popup_begin(id, width)) run(fn, native.mg_popup_end); }
export function openModal(id) { native.mg_modal_open(id); }
export function modal(id, title, width, build) {
  [width, build] = late([width, build]);
  const fn = body(build, "modal");
  if (native.mg_modal_begin(id, title, width ?? 380)) run(fn, native.mg_modal_end);
}
/** Closes the popup or modal this is called in. */
export function closePopup() { native.mg_popup_close(); }
/** A right-click menu for the previous item. */
export function contextMenu(id, build) {
  if (native.mg_item_right_clicked()) openPopup(id);
  popup(id, 190, build);
}

// ---- animation and effects -------------------------------------------------

/** Follows the target smoothly. Call it every frame with the same id. */
export function animate(id, target, seconds = 0.25, easing = "out") { return native.mg_animate(id, target, seconds, pick(EASES, easing)); }
export function animateColor(id, target, seconds = 0.25, easing = "out") { return native.mg_animate_color(id, target, seconds, pick(EASES, easing)); }
export function spring(id, target, stiffness = 200, damping = 18) { return native.mg_spring(id, target, stiffness, damping); }
export function ease(easing, t) { return native.mg_ease(pick(EASES, easing), t); }
/** 0 to 1, again and again. */
export function loop(seconds) { return native.mg_loop(seconds); }
/** 0 to 1 and back. */
export function pulse(seconds) { return native.mg_pulse(seconds); }
/** Pairs of time and value, sorted by time. */
export function keyframes(keys, time, easing = "inOut") { return native.mg_keyframes(Float32Array.from(keys.flat()), keys.length, time, pick(EASES, easing)); }
/** What the function draws enters like this when it first appears, or appears again. */
export function motion(id, kind, seconds, delay, build) {
  [seconds, delay, build] = late([seconds, delay, build]);
  const fn = body(build, "motion");
  native.mg_motion_begin(id, pick(MOTIONS, kind), seconds ?? 0.35, delay ?? 0);
  run(fn, native.mg_motion_end);
}
export function replay(id) { native.mg_motion_replay(id); }
/** Cards enter one after another on every page change. Seconds 0 turns it off. */
export function pageMotion(kind, seconds = 0.4, stagger = 0.05) { native.mg_page_motion(pick(MOTIONS, kind), seconds, stagger); }
/** Moves, scales and fades what the function draws. Clicks still use the unmoved place. */
export function group(x, y, scale, opacity, build) { const fn = body(build, "group"); native.mg_group_begin(x, y, scale, opacity); run(fn, native.mg_group_end); }
export function animations(enabled) { native.mg_animations(enabled ? 1 : 0); }
/** Makes accent colors and effects glow. 0 is off and 1 is strong. */
export function bloom(strength, radius = 0.6) { native.mg_bloom(strength, radius); }
/** How much the next draw calls glow, from 0 to 1. Nothing is automatic. */
export function emission(amount = -1) { native.mg_emission(amount); }
/** On the previous item or card. */
export function effect(name, strength = 1) { native.mg_item_effect(name, strength); }
/** Plays once, at the mouse if you give no place. */
export function burst(kind, x, y) { const at = mouse(); native.mg_burst(kind, x ?? at.x, y ?? at.y); }
export function textEffect(text, effect, size = 0) { native.mg_text_effect(text, effect, size); }
/** Adds a background of your own: `vec3 effect(vec2 uv, float aspect, float time)`. See mg_effect_register in megui.h. */
export function registerEffect(name, shader) { if (!native.mg_effect_register(name, shader)) throw new Error(native.mg_error()); }

// ---- look and utilities ----------------------------------------------------

/** False if there is no theme with this name. */
export function theme(name) { return native.mg_theme(name) !== 0; }
export function themes() { return Array.from({ length: native.mg_theme_count() }, (_, i) => native.mg_theme_name(i)); }
export function icons() { return Array.from({ length: native.mg_icon_count() }, (_, i) => native.mg_icon_name(i)); }
export function accent(rgba, gradientEnd = rgba) { native.mg_accent(rgba, gradientEnd); }
export function zoom(factor) { native.mg_zoom(factor); }
/** none, aurora, silk, eclipse, waves, grid, nebula, stars, particles, fireflies, snow, rain, confetti, lights, or a registered name. */
export function background(effect) { native.mg_background(effect); }
export function windowEffect(effect, opacity = 1) { native.mg_window_effect(effect, opacity); }
export function disabled(disabled, build) { const fn = body(build, "disabled"); native.mg_disabled_begin(disabled ? 1 : 0); run(fn, native.mg_disabled_end); }
/** Keeps the state of equal labels apart, for example in a loop. */
export function id(id, build) { const fn = body(build, "id"); native.mg_push_id(id); run(fn, native.mg_pop_id); }
/** Hides controls whose label does not contain the text. Empty turns it off. */
export function filter(text = "") { native.mg_filter(text); }
export function itemHovered() { return native.mg_item_hovered() !== 0; }
/** True on the frame it is pressed: `ui.shortcut("S", { ctrl: true })` */
export function shortcut(key, { shift, ctrl, alt, meta } = {}) {
  const code = typeof key === "string" ? key.toUpperCase().charCodeAt(0) : key;
  return native.mg_shortcut(code, (shift ? 1 : 0) | (ctrl ? 2 : 0) | (alt ? 4 : 0) | (meta ? 8 : 0)) !== 0;
}
export function keyName(key) { return native.mg_key_name(key); }
export function time() { return native.mg_time(); }
export function fps() { return native.mg_fps(); }
export function stats() { return { drawCalls: native.mg_stat_draw_calls(), primitives: native.mg_stat_primitives() }; }
/** Saves the value of every control except passwords. */
export function saveState(path) { return native.mg_state_save(path) !== 0; }
/** Each control takes its value the next time it is shown. */
export function loadState(path) { return native.mg_state_load(path) !== 0; }
/** Writes this frame to a PNG file. */
export function screenshot(path) { return native.mg_screenshot(path) !== 0; }
export function font(regular, bold = "") { return native.mg_font(regular, bold) !== 0; }
/** Used for characters the main font lacks. */
export function fontFallback(path) { return native.mg_font_fallback(path) !== 0; }
/** 24x24 SVG path data, drawn as a stroke. */
export function registerIcon(name, svgPath) { native.mg_icon_register(name, svgPath); }
/** Needs 4 bytes for each pixel. */
export function createTexture(rgba, width, height) {
  if (!(width > 0 && height > 0 && rgba.length >= width * height * 4)) throw new RangeError("needs width * height * 4 bytes");
  return native.mg_texture_create(rgba, width, height);
}
export function destroyTexture(texture) { native.mg_texture_destroy(texture); }
/** Width 0 fills the space. */
export function image(texture, width = 0, height = 200) { native.mg_image(texture, width, height); }
/** Reserves space for a widget you draw yourself. Width 0 fills the space. */
export function item(id, width = 0, height = 40) {
  const state = native.mg_item(id, width, height, f32);
  return { x: f32[0], y: f32[1], width: f32[2], height: f32[3], hovered: (state & 1) !== 0, held: (state & 2) !== 0, clicked: (state & 4) !== 0, rightClicked: (state & 8) !== 0 };
}
export function mouse() { native.mg_mouse(f32, f32b); return { x: f32[0], y: f32b[0] }; }
export function drawRect(x, y, width, height, radius, rgba) { native.mg_draw_rect(x, y, width, height, radius, rgba); }
export function drawLine(x1, y1, x2, y2, thickness, rgba) { native.mg_draw_line(x1, y1, x2, y2, thickness, rgba); }
export function drawCircle(x, y, radius, rgba) { native.mg_draw_circle(x, y, radius, rgba); }
export function drawText(x, y, size, rgba, text, bold = false) { native.mg_draw_text(x, y, size, bold ? 1 : 0, rgba, text); }
export function drawIcon(x, y, size, rgba, icon) { native.mg_draw_icon(x, y, size, rgba, icon); }
export function textWidth(text, size, bold = false) { return native.mg_text_width(text, size, bold ? 1 : 0); }
