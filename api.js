// All functions of MeGUI for JavaScript. index.js connects them to Node.js and web.js to a web page.
// Controls return the new value, and changed() tells whether the last one was changed.

/** The C API, one to one. See native/include/megui.h. */
export let native = { connect(functions, wait) { functions.connect = native.connect; native = functions; pause = wait; version = native.mg_version(); } }; // until it is connected
export let version;
let pause; // lets everything else of the program run between two frames

const LEVELS = { info: 0, success: 1, warning: 2, error: 3 };
const PRESENCE = { nothing: 0, online: 1, away: 2, busy: 3 };
const SKELETONS = { text: 0, block: 1, person: 2 };
const SHARING = ["off", "connecting", "hosting", "joined"];
const STYLES = { default: 0, accent: 1, ghost: 2, danger: 3, glass: 4 };
const SIDEBARS = { full: 0, stacked: 1, icons: 2 };
const SIDES = { center: 0, left: 1, right: 2, top: 3, bottom: 4, below: 5, float: 6, outside: 7 };
const EASES = { linear: 0, in: 1, out: 2, inOut: 3, back: 4, elastic: 5, bounce: 6 };
const MOTIONS = { fade: 0, up: 1, down: 2, left: 3, right: 4, zoom: 5, pop: 6, drop: 7, bounce: 8, elastic: 9, shrink: 10, rise: 11, glide: 12 };
const SERIES = { line: 0, area: 1, bars: 2, scatter: 3 };
const METRICS = { windowRadius: 0, cardRadius: 1, fieldRadius: 2, fontSize: 3, rowHeight: 4, padding: 5, gap: 6, glass: 7, glow: 8, solid: 9, smoothing: 10, borderWidth: 11, shadow: 12, popupRadius: 13, buttonRadius: 14, switchRadius: 15, checkRadius: 16, knobRadius: 17, knobSize: 18, trackHeight: 19, scrollbar: 20, headerHeight: 21, iconStroke: 22, motionSpeed: 23, bounce: 24, liquid: 25, glassBlur: 26, glassRefraction: 27, glassDispersion: 28, glassHighlight: 29, glassDepth: 30, glassLight: 31 };
const COLORS = { background: 0, background2: 1, window: 2, sidebar: 3, card: 4, field: 5, border: 6, text: 7, textDim: 8, textFaint: 9, accent: 10, accent2: 11, onAccent: 12, danger: 13, success: 14, warning: 15, shadow: 16 };
const EVENTS = { hover: 0, type: 1, slide: 2, click: 3, tab: 4, on: 5, off: 6, open: 7, close: 8, info: 9, success: 10, warning: 11, error: 12 };
const HEALTH = { auto: 0, accent: 1, accent2: 2, parts: 3 };
const PLAYER = ["", "play", "back", "next", "seek"];
const MODELS = { sphere: 0, cube: 1, gem: 2, pyramid: 3, torus: 4, cylinder: 5, knot: 6, wave: 7 };
const MODEL_STYLES = { wire: 0, dots: 1, both: 2, bold: 3 };
const MASKS = { none: 0, round: 1, ellipse: 2, diamond: 3, hexagon: 4, star: 5, heart: 6, slant: 7, arch: 8, ticket: 9 };
const FADES = { left: 1, top: 2, right: 4, bottom: 8 };
const MICROPHONE = ["off", "starts", "on", "refused", "missing"];
const VOICES = { ring: 0, orb: 1, bars: 2, line: 3 };
const BARS = { bars: 0, mirror: 1, line: 2, dots: 3 };
const WAVES = { sine: 0, triangle: 1, square: 2, saw: 3, noise: 4 };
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
  const { systemFrame = false, fixedSize = false, vsync = true, hidden = false, powerSave = false, singleWindow = false, gamepad = true, square = false } = options ?? {};
  body(frame, "open");
  claim();
  start(native.mg_app_open(title, width, height, (systemFrame ? 0 : 3) | (fixedSize ? 4 : 0) | (vsync ? 0 : 8) | (hidden ? 16 : 0) | (powerSave ? 32 : 0) | (singleWindow ? 64 : 0) | (gamepad ? 0 : 128) | (square ? 256 : 0)));
  try {
    while (native.mg_app_begin()) {
      frame();
      native.mg_app_end();
      await pause();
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
    gamepad(buttons, x = 0, y = 0) { native.mg_input_gamepad(buttons, x, y); },
    close() { if (running) { running = false; native.mg_embed_shutdown(); } },
  };
}

// ---- structure -------------------------------------------------------------

/** Fills the app, or floats inside it when you give a size. */
export function window(title, width, height, options, build) {
  [width, height, options, build] = late([width, height, options, build]);
  const { move = true, resize = true, shadow = true, glass: liquid = false } = options ?? {};
  const fn = body(build, "window");
  const open = native.mg_window_begin(title, width ?? 0, height ?? 0, (width > 0 ? 0 : 1) | (move ? 0 : 2) | (resize ? 0 : 4) | (shadow ? 0 : 8) | (liquid ? 16 : 0));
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
/** Floats over the bottom of the window, on glass. Call it after `content`. */
export function tabBar(id, current, items, icons) {
  if (items.length !== icons.length) throw new RangeError("one icon for each item");
  i32[0] = current; did(native.mg_tab_bar(id, items, icons, items.length, i32)); return i32[0];
}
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
/** A large switch with an icon, for a row of them. */
export function tile(label, value, icon, detail = "") { i32[0] = value ? 1 : 0; did(native.mg_tile(label, detail, icon, i32)); return i32[0] !== 0; }
/** Stars. */
export function rating(label, value, most = 5) { i32[0] = value; did(native.mg_rating(label, i32, most)); return i32[0]; }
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
export function multiCombo(label, chosen, items) { return some(chosen, items, (mask) => native.mg_multi_combo(label, mask, items, items.length)); }
/** Small switches that wrap, up to 32. */
export function chips(label, chosen, items) { return some(chosen, items, (mask) => native.mg_chips(label, items, items.length, mask)); }
function some(chosen, items, control) {
  if (items.length > 32) throw new RangeError("at most 32 items");
  const mask = new Uint32Array(1);
  items.forEach((item, i) => { if (chosen.includes(item)) mask[0] |= 1 << i; });
  const before = mask[0];
  did(control(mask));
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

// ---- number fields, dates, suggestions -------------------------------------

/** 1 to 4 numbers. Drag sideways, or click to type. */
export function vector(label, values, step = 0.1, format = "%.2f") {
  const v = Float32Array.from(values), before = v.slice();
  return did(native.mg_vector(label, v, Math.min(v.length, 4), step, format)) ? values.map((x, i) => (v[i] === before[i] ? x : v[i])) : values;
}
export function knob(label, value, min, max, format = "%.2f") { return float(value, (v) => native.mg_knob(label, v, min, max, format)); }
export function sliderVertical(label, value, min, max, height = 160, format = "%.2f") { return float(value, (v) => native.mg_slider_vertical(label, v, min, max, height, format)); }
/** A date such as "2026-12-31". */
export function date(label, value) { return day(value, (y, m, d) => native.mg_date(label, y, m, d)); }
function day(value, call) {
  const found = /^(\d{4})-(\d\d)-(\d\d)$/.exec(value);
  if (!found) throw new TypeError(`"${value}" is not a date like "2026-12-31"`);
  const y = Int32Array.of(found[1]), m = Int32Array.of(found[2]), d = Int32Array.of(found[3]);
  if (!did(call(y, m, d))) return value;
  return `${String(y[0]).padStart(4, "0")}-${String(m[0]).padStart(2, "0")}-${String(d[0]).padStart(2, "0")}`;
}
/** A field that opens all icons, with a search. */
export function iconPicker(label, icon) { return edit(icon, 64, (b) => native.mg_icon_picker(label, b, b.length)); }
/** A text field that offers matching items while people type. */
export function inputSuggest(label, text, items, hint = "") { return edit(text, 4096, (b) => native.mg_input_suggest(label, b, b.length, hint, items, items.length)); }

// ---- more controls ---------------------------------------------------------

/** One of a few choices, side by side, up to 12. */
export function segmented(label, index, items) { i32[0] = index; did(native.mg_segmented(label, items, items.length, i32)); return i32[0]; }
/** A code of digits, one box for each. It is never saved. */
export function pin(label, code, digits = 6, options) { return edit(code, 64, (b) => native.mg_pin(label, b, b.length, digits, textFlags(options))); }
/** A password with a button that shows it, and how good it is. It is never saved. */
export function password(label, text, hint = "") { return edit(text, 512, (b) => native.mg_password(label, b, b.length, hint)); }
export function passwordStrength(password) { return native.mg_password_strength(password); }
/** A time such as "09:30". */
export function clock(label, value) {
  const found = /^(\d\d):(\d\d)$/.exec(value);
  if (!found) throw new TypeError(`"${value}" is not a time like "09:30"`);
  const h = Int32Array.of(found[1]), m = Int32Array.of(found[2]);
  return did(native.mg_clock(label, h, m)) ? `${String(h[0]).padStart(2, "0")}:${String(m[0]).padStart(2, "0")}` : value;
}
/** Like date, but the month is always open. */
export function calendar(label, value) { return day(value, (y, m, d) => native.mg_calendar(label, y, m, d)); }
export function joystick(label, at = { x: 0, y: 0 }, size = 0) { f32[0] = at.x; f32b[0] = at.y; return did(native.mg_joystick(label, f32, f32b, size)) ? { x: f32[0], y: f32b[0] } : at; }
export function hold(label, icon = "", seconds = 1, accent = false) { return native.mg_hold(label, icon, seconds, accent ? 1 : 0) !== 0; }
export function bubble(text, mine = false, { name = "", time = "" } = {}) { native.mg_bubble(text, name, time, mine ? 1 : 0); }
export function countdown(label, seconds) { native.mg_countdown(label, seconds); }
export function ticker(id, text, speed = 50) { native.mg_ticker(id, text, speed); }
export function activity(id, items, current = -1) { native.mg_activity(id, items, items.length, current); }
export function price(label, price, items, { per = "", badge = "", button = "Choose" } = {}) { return native.mg_price(label, price, per, badge, items, items.length, button) !== 0; }
export function qr(label, text, size = 0) { native.mg_qr(label, text, size); }
export function faq(label, questions, open = -1) { const asked = Object.keys(questions); i32[0] = open; did(native.mg_faq(label, asked, Object.values(questions), asked.length, i32)); return i32[0]; }
export function health(label, value, most = 100, { icon = "heart", style = "auto" } = {}) { native.mg_health(label, icon, value, most, pick(HEALTH, style)); }
export function slots(label, icons, selected = -1, { counts, columns = 0 } = {}) {
  if (counts && counts.length < icons.length) throw new RangeError("one count for each icon");
  i32[0] = selected;
  did(native.mg_slots(label, icons, counts ? Int32Array.from(counts) : null, icons.length, columns, i32));
  return i32[0];
}
// ---- since 1.14 -----------------------------------------------------------------

const flag = (on, call) => { i32[0] = on ? 1 : 0; did(call(i32)); return i32[0] !== 0; };
const index = (at, call) => { i32[0] = at; did(call(i32)); return i32[0]; };
export function stepper(label, value, { min = 0, max = 100, step = 1, format = "%.0f" } = {}) { return float(value, (v) => native.mg_stepper(label, v, min, max, step, format)); }
export function like(label, on, { count = -1, icon = "heart" } = {}) { return flag(on, (v) => native.mg_like(label, icon, v, count)); }
export function swatches(label, colors, at) { return index(at, (v) => native.mg_swatches(label, Uint32Array.from(colors), colors.length, v)); }
export function compass(label, degrees, size = 0) { return float(degrees, (v) => native.mg_compass(label, v, size)); }
export function battery(label, percent, charging = false) { native.mg_battery(label, percent, charging ? 1 : 0); }
export function player(id, title, artist, { position, length, playing }) {
  f32[0] = position;
  i32[0] = playing ? 1 : 0;
  const before = f32[0], action = native.mg_player(id, title, artist, f32, length, i32);
  did(action);
  return { position: f32[0] === before ? position : f32[0], length, playing: i32[0] !== 0, action: PLAYER[action] };
}
export function quote(text, who = "") { native.mg_quote(text, who); }
export function codeBox(label, code) { return native.mg_code_box(label, code) !== 0; }
export function carousel(label, at, cards, height = 0) { return index(at, (v) => native.mg_carousel(label, cards, cards.length, v, height)); }
export function wheel(label, at, items, height = 0) { return index(at, (v) => native.mg_wheel(label, items, items.length, v, height)); }
export function trend(label, value, change, history) { native.mg_trend(label, value, change, Float32Array.from(history), history.length); }
export function model(label, shape, turn = 0, { style = "wire", height = 0 } = {}) { return float(turn, (v) => native.mg_model(label, pick(MODELS, shape), pick(MODEL_STYLES, style), v, height)); }
export function mask(shape, ...args) {
  const [options, build] = late(args.length < 2 ? [undefined, args[0]] : args);
  const { round = 0, fade = [], fadePercent = 20 } = options ?? {};
  body(build, "mask");
  native.mg_mask_begin(pick(MASKS, shape), round, fade.reduce((sum, side) => sum | pick(FADES, side), 0), fadePercent);
  run(build, native.mg_mask_end);
}
export function microphone(on) { return native.mg_microphone(on ? 1 : 0) !== 0; }
export function microphoneState() { return MICROPHONE[native.mg_microphone_state()]; }
export function microphoneLevel() { return native.mg_microphone_level(); }
export function microphoneSpeaking() { return native.mg_microphone_speaking() !== 0; }
export function microphoneTune(gate = 0.16, gain = 1) { native.mg_microphone_tune(gate, gain); }
export function microphoneRead(most = 4800) { const v = new Float32Array(most); return v.subarray(0, native.mg_microphone_read(v, most)); }
export function microphoneSpectrum(bands = 32) { const v = new Float32Array(bands); native.mg_microphone_spectrum(v, bands); return v; }
export function microphoneButton(label, on, { round = false } = {}) { return flag(on, (v) => native.mg_microphone_button(label, v, round ? 1 : 0)); }
export function voice(label, { detail = "", level = -1, style = "ring", height = 0 } = {}) { return native.mg_voice(label, detail, level, pick(VOICES, style), height) !== 0; }
export function themeGroup(theme) { return native.mg_theme_group(theme); }
export function backgroundMusic(level) { native.mg_background_music(level); }
export function bloomPreset(name) { return native.mg_bloom_preset(name) !== 0; }
export function bloomPresets() { return Array.from({ length: native.mg_bloom_preset_count() }, (_, i) => native.mg_bloom_preset_name(i)); }
export function glassPreset(name) { return native.mg_glass_preset(name) !== 0; }
export function glassPresets() { return Array.from({ length: native.mg_glass_preset_count() }, (_, i) => native.mg_glass_preset_name(i)); }

export function radar(label, parts, { most = 0, height = 0 } = {}) { const names = Object.keys(parts); native.mg_radar(label, names, Float32Array.from(Object.values(parts)), names.length, most, height); }
export function equalizer(label, bands, { min = -12, max = 12, height = 0 } = {}) {
  const names = Object.keys(bands), before = Float32Array.from(Object.values(bands)), v = before.slice();
  return did(native.mg_equalizer(label, v, names, names.length, min, max, height)) ? Object.fromEntries(names.map((n, i) => [n, v[i] === before[i] ? bands[n] : v[i]])) : bands;
}
export function levels(label, values, { height = 0, style = "bars" } = {}) { const v = values ? Float32Array.from(values) : null; native.mg_levels(label, v, v?.length ?? 0, height, pick(BARS, style)); }

// ---- clipboard, links, sounds and presets ----------------------------------

const all = (next) => { const found = []; for (let name; (name = next(found.length)); ) found.push(name); return found; };
export function clipboard() { return native.mg_clipboard_get(); }
export function setClipboard(text) { native.mg_clipboard_set(text); }
export function openLink(address) { return native.mg_open_link(address) !== 0; }
export function soundPack(name) { return native.mg_ui_sound_pack(name) !== 0; }
export function soundPacks() { return all((i) => native.mg_ui_sound_pack_name(i)); }
export function sounds() { return Array.from({ length: native.mg_sound_preset_count() }, (_, i) => ({ name: native.mg_sound_preset(i), group: native.mg_sound_preset_group(i) })); }
export function soundtrack(name, volume = 0.5) { return native.mg_soundtrack(name, volume) !== 0; }
export function soundtracks() { return Array.from({ length: native.mg_soundtrack_count() }, (_, i) => ({ name: native.mg_soundtrack_name(i), group: native.mg_soundtrack_group(i), about: native.mg_soundtrack_about(i) })); }
export function presets() {
  return Array.from({ length: native.mg_preset_count() }, (_, i) => {
    const name = native.mg_preset_name(i);
    return { name, group: native.mg_preset_group(name), about: native.mg_preset_about(name), whole: native.mg_preset_whole(name) !== 0, get text() { return native.mg_preset_text(name); } };
  });
}
export function themeText() { return native.mg_theme_text(); }
export function parseTheme(name, text) { return native.mg_theme_parse(name, text) !== 0; }

// ---- parts of pages --------------------------------------------------------

/** A message on the page. With open it has a button that closes it. */
export function alert(title, text = "", level = "info", open) {
  if (open === undefined) { native.mg_alert(title, text, pick(LEVELS, level), null); return true; }
  i32[0] = open ? 1 : 0;
  did(native.mg_alert(title, text, pick(LEVELS, level), i32));
  return i32[0] !== 0;
}
export function avatar(name, size = 0, presence = "nothing") { return did(native.mg_avatar(name, size, pick(PRESENCE, presence))); }
export function avatars(id, names, size = 0, most = 0) { return native.mg_avatars(id, names, names.length, size, most); }
export function person(name, detail = "", presence = "nothing") { native.mg_person(name, detail, pick(PRESENCE, presence)); }
export function steps(id, current, items) { i32[0] = current; did(native.mg_steps(id, items, items.length, i32)); return i32[0]; }
export function breadcrumbs(id, items) { return native.mg_breadcrumbs(id, items, items.length); }
export function pages(id, page, count) { i32[0] = page; did(native.mg_pages(id, i32, count)); return i32[0]; }
export function keyCaps(keys, label = "") { native.mg_key_caps(keys, label); }
export function skeleton(kind = "text", width = 0, height = 0) { native.mg_skeleton(pick(SKELETONS, kind), width, height); }
export function empty(icon, title, text = "", height = 0) { native.mg_empty(icon, title, text, height); }
/** A line that opens and closes what the function adds. Returns whether it is open. */
export function fold(label, open, build, icon = "") {
  const fn = body(build, "fold");
  i32[0] = open ? 1 : 0;
  const shown = native.mg_fold_begin(label, icon, i32), value = i32[0] !== 0;
  if (shown) run(fn, native.mg_fold_end);
  return value;
}
export function opacity(label, value) { return float(value, (v) => native.mg_opacity(label, v)); }

// ---- charts, and tables with controls --------------------------------------

/** Axes, a legend and a tooltip around the series the function adds. */
export function chart(id, options, build) {
  [options, build] = late([options, build]);
  const fn = body(build, "chart"), { height = 220, fixed = false, legend = true } = options ?? {};
  native.mg_chart_begin(id, height, (fixed ? 1 : 0) | (legend ? 0 : 2));
  run(fn, native.mg_chart_end);
}
export function axisX(label = "", { min = 0, max = 0, format = "" } = {}) { native.mg_chart_axis(0, label, min, max, format); }
export function axisY(label = "", { min = 0, max = 0, format = "" } = {}) { native.mg_chart_axis(1, label, min, max, format); }
/** Without x the values are at 0, 1, 2 and so on. */
export function series(kind, name, y, { x, rgba } = {}) {
  const type = pick(SERIES, kind);
  if (rgba !== undefined) native.mg_chart_color(rgba);
  native.mg_chart_series(type, name, x ? Float32Array.from(x) : null, Float32Array.from(y), x ? Math.min(x.length, y.length) : y.length);
}
/** `ui.donut("traffic", { Search: 46, Direct: 28 })` */
export function donut(id, parts, height = 170) { const names = Object.keys(parts); native.mg_donut(id, names, Float32Array.from(Object.values(parts)), names.length, height); }
/** Rings like those of a fitness watch, up to 6. 1 is a full round, more than 1 goes around again. */
export function rings(id, parts, height = 130) { const names = Object.keys(parts); native.mg_rings(id, names, Float32Array.from(Object.values(parts)), names.length, height); }
/** Rows with the same length. */
export function heatmap(id, rows, { height = 0, min = 0, max = 0 } = {}) {
  const across = rows[0]?.length ?? 0;
  if (rows.some((r) => r.length !== across)) throw new RangeError("every row needs the same length");
  native.mg_heatmap(id, Float32Array.from(rows.flatMap((r) => [...r])), rows.length, across, min, max, height);
}
/** A table cell with a control in it. */
export function cellControl(build) { const fn = body(build, "cellControl"); if (native.mg_table_cell_begin()) run(fn, native.mg_table_cell_end); }
/** For the rows that follow. */
export function tableRowHeight(height) { native.mg_table_row_height(height); }
const asked = new Map();
/** Ctrl+click, Shift+click and Ctrl+A for any list or table. Call it for each item. */
export function multiSelect(id, clicked, index, selected, count) {
  const now = native.mg_time();
  if (!clicked && asked.get(id) === now) return selected; // once a frame is enough for Ctrl+A
  asked.set(id, now);
  const flags = new Uint8Array(Math.max(1, count));
  for (const i of selected) if (i < count) flags[i] = 1;
  if (!did(native.mg_multi_select(id, clicked ? 1 : 0, index, flags, count))) return selected;
  const next = new Set();
  for (let i = 0; i < count; i++) if (flags[i]) next.add(i);
  return next;
}

// ---- canvas, nodes, curves, timeline ---------------------------------------

/** An endless area people pan and zoom. Any control works inside. Returns the new view. */
export function canvas(id, height, view, build) {
  const fn = body(build, "canvas");
  const x = Float32Array.of(view.x), y = Float32Array.of(view.y), zoom = Float32Array.of(view.zoom); // the core writes them at the end
  native.mg_canvas_begin(id, height, x, y, zoom);
  run(fn, native.mg_canvas_end);
  return { x: x[0], y: y[0], zoom: zoom[0] };
}
/** Places what follows on the canvas. */
export function canvasItem(x, y, width) { native.mg_canvas_item(x, y, width); }
/** Turns a canvas position into one for the draw functions. */
export function canvasPoint(x, y) { native.mg_canvas_point(x, y, f32, f32b); return { x: f32[0], y: f32b[0] }; }
export function canvasMouse() { native.mg_canvas_mouse(f32, f32b); return { x: f32[0], y: f32b[0] }; }
/** A node editor: add each `node`, then each `nodeLink`. Returns the pins the user connected. */
export function nodes(id, height, build) {
  const fn = body(build, "nodes");
  let made = 0;
  native.mg_nodes_begin(id, height);
  run(fn, () => { made = native.mg_nodes_end(i32, second); });
  return made ? { from: i32[0], to: second[0] } : undefined;
}
/** Pins and any controls. Returns the new place, and whether the user deleted it. */
export function node(node, title, icon, x, y, width, build) {
  const fn = body(build, "node");
  f32[0] = x; f32b[0] = y;
  const a = f32[0], b = f32b[0];
  native.mg_node_begin(node, title, icon, f32, f32b, width);
  const result = { x: f32[0] === a ? x : f32[0], y: f32b[0] === b ? y : f32b[0], deleted: false };
  run(fn, () => { result.deleted = native.mg_node_end() !== 0; });
  return result;
}
export function nodeInput(pin, label, rgba = 0) { native.mg_node_input(pin, label, rgba); }
export function nodeOutput(pin, label, rgba = 0) { native.mg_node_output(pin, label, rgba); }
/** True when the user removed it: remove it from your list. */
export function nodeLink(link, from, to) { return native.mg_node_link(link, from, to) !== 0; }
export function nodeSelected(node) { return native.mg_node_selected(node) !== 0; }
/** Right after `nodes`: shows every node. */
export function nodesFit() { native.mg_nodes_fit(); }
/** Pairs of x and y from 0 to 1, sorted by x. Double-click adds one, right-click removes one. */
export function curve(label, points, height = 150) {
  const room = Math.max(32, points.length + 1), v = new Float32Array(room * 2);
  points.forEach(([x, y], i) => { v[i * 2] = x; v[i * 2 + 1] = y; });
  i32[0] = points.length;
  if (!did(native.mg_curve(label, v, i32, room, height))) return points;
  return Array.from({ length: i32[0] }, (_, i) => [v[i * 2], v[i * 2 + 1]]);
}
export function curveAt(points, x) { return native.mg_curve_at(Float32Array.from(points.flat()), points.length, x); }
/** Times are seconds. Add `track`, `clip` and `trackKey`. Returns the new time. */
export function timeline(id, time, length, height, build) {
  const fn = body(build, "timeline"), value = float(time, (v) => native.mg_timeline_begin(id, v, length, height));
  run(fn, native.mg_timeline_end);
  return value;
}
export function track(label, icon = "") { native.mg_timeline_track(label, icon); }
/** `[start, end] = ui.clip("Intro", start, end)` */
export function clip(label, start, end, rgba = 0) { f32[0] = start; f32b[0] = end; return did(native.mg_timeline_clip(label, f32, f32b, rgba)) ? [f32[0], f32b[0]] : [start, end]; }
export function trackKey(id, time) { return float(time, (v) => native.mg_timeline_key(id, v)); }

// ---- commands, undo, Markdown, developer tools -----------------------------

/** A menu inside a menu or popup. */
export function submenu(label, icon, build) { [icon, build] = late([icon, build]); const fn = body(build, "submenu"); if (native.mg_submenu_begin(label, icon ?? "")) run(fn, native.mg_submenu_end); }
export function menuCheck(label, value, shortcut = "") { i32[0] = value ? 1 : 0; did(native.mg_menu_check(label, i32, shortcut)); return i32[0] !== 0; }
/** A searchable list of everything your app can do. Ctrl+K opens it. Call it every frame, outside windows. */
export function palette(hint, build) { [hint, build] = late([hint, build]); const fn = body(build, "palette"); if (native.mg_palette_begin(hint ?? "")) run(fn, native.mg_palette_end); }
/** True when it was chosen: run it. */
export function command(label, icon = "", shortcut = "") { return native.mg_palette_item(label, icon, shortcut) !== 0; }
export function openPalette() { native.mg_palette_open(); }
/** Takes back the last drag, click or stretch of typing. The control then reports a change. False if there was nothing to undo. */
export function undo() { return native.mg_undo() !== 0; }
export function redo() { return native.mg_redo() !== 0; }
export function canUndo() { return native.mg_can_undo() !== 0; }
export function canRedo() { return native.mg_can_redo() !== 0; }
/** Ctrl+Z, Ctrl+Y and Ctrl+Shift+Z for every control. Call it every frame. */
export function undoKeys() { native.mg_undo_keys(); }
/** Returns the address of a link that was clicked. */
export function markdown(text) { return native.mg_markdown(text) || undefined; }
/** A window with speed, shapes and a picker for controls. Call it outside other windows. Returns whether it is still open. */
export function inspector(open = true) { i32[0] = open ? 1 : 0; native.mg_inspector(i32); return i32[0] !== 0; }
/** Controls for every color and size of the theme, and a button that copies them as code. */
export function themeEditor() { return did(native.mg_theme_editor()); }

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
/** none, one of backgrounds(), or a registered name. */
export function background(effect) { native.mg_background(effect); }
export function windowEffect(effect, opacity = 1) { native.mg_window_effect(effect, opacity); }
export function windowOpacity(opacity) { native.mg_window_opacity(opacity); }
export function backgrounds() { return Array.from({ length: native.mg_background_count() }, (_, i) => native.mg_background_name(i)); }
export function backgroundGroup(name) { return native.mg_background_group(name); }
export function backgroundPicker(label, name) { return edit(name, 128, (b) => native.mg_background_picker(label, b, b.length)); }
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

// ---- styles, glass and sound --------------------------------------------------------------

const change = (changes, metric, color) => {
  const all = Object.entries(changes);
  for (const [name] of all) if (!Object.hasOwn(METRICS, name)) pick(COLORS, name);
  for (const [name, value] of all) Object.hasOwn(METRICS, name) ? metric(METRICS[name], value) : color(COLORS[name], value);
  return all.length;
};
/** Changes the theme until the next change: customize({ accent: 0xFF8800FF, cardRadius: 20 }) */
export function customize(changes) { change(changes, native.mg_theme_metric, native.mg_theme_color); }
/** Changes the look of only what the function draws. */
export function styled(changes, build) { body(build, "styled"); const n = change(changes, native.mg_style_metric, native.mg_style_color); run(build, () => native.mg_style_pop(n)); }
/** Every color and size of the theme now. */
export function styles() {
  const all = {};
  for (const [name, i] of Object.entries(COLORS)) all[name] = native.mg_theme_color_get(i);
  for (const [name, i] of Object.entries(METRICS)) all[name] = native.mg_theme_metric_get(i);
  return all;
}
export function addTheme(name) { return native.mg_theme_add(name) !== 0; }
const LOOK = ["theme", "accent", "colors", "size", "shape", "glass", "motion", "sound", "share"];
const lookParts = (parts) => parts.reduce((bits, p) => { const i = LOOK.indexOf(p); if (i < 0) throw new TypeError(`unknown part "${p}"`); return bits | 1 << i; }, 0);
export function look(...parts) { return did(native.mg_look(lookParts(parts))); }
export function lookButton(...parts) { return did(native.mg_look_button(lookParts(parts))); }
export function lookFile(path) { native.mg_look_file(path); }
export function lookThemes(...names) { native.mg_look_themes(names, names.length); }
export function lookText() { return native.mg_look_text(); }
export function lookApply(text) { return native.mg_look_apply(text) !== 0; }
export function lookReset() { native.mg_look_reset(); }
export function userFile(app, name) { return native.mg_user_file(app, name); }
export function saveTheme(path) { return native.mg_theme_save(path) !== 0; }
export function loadTheme(path) { return native.mg_theme_load(path) !== 0; }
export function corners(topLeft, topRight, bottomRight, bottomLeft) { native.mg_corners(topLeft, topRight, bottomRight, bottomLeft); }
export function glass(...args) {
  const [id, height, build] = args.length < 3 ? [args[0], 0, args[1]] : args;
  body(build, "glass");
  native.mg_glass_begin(id, height ?? 0);
  run(build, native.mg_glass_end);
}
export function drawGlass(x, y, width, height, radius, tint) { native.mg_draw_glass(x, y, width, height, radius, tint); }
export function drawGlassPair(a, b, radius, blend, tint) {
  if (a.length !== 4 || b.length !== 4) throw new TypeError("each shape needs x, y, width and height");
  native.mg_draw_glass_pair(Float32Array.from(a), Float32Array.from(b), radius, blend, tint);
}
export function drawRim(x, y, width, height, radius, strength = 1) { native.mg_draw_rim(x, y, width, height, radius, strength); }

export function uiSounds(volume) { native.mg_ui_sounds(volume); }
export function uiSound(event, sound) { native.mg_ui_sound(pick(EVENTS, event), sound); }
export function uiEvent() { return Object.keys(EVENTS)[native.mg_ui_event()] ?? null; }
export function play(sound, { volume = 1, pitch = 1, pan = 0, repeat = false } = {}) { return (repeat ? native.mg_sound_loop : native.mg_sound_play)(sound, volume, pitch, pan); }
export function setSound(number, { volume = 1, pitch = 1, pan = 0 } = {}) { native.mg_sound_set(number, volume, pitch, pan); }
export function stopSound(number = 0, fade = 0) { native.mg_sound_stop(number, fade); }
export function isPlaying(number = 0) { return native.mg_sound_playing(number) !== 0; }
export function soundVolume(volume) { native.mg_sound_volume(volume); }
export function loadSound(name, wav) { return (typeof wav === "string" ? native.mg_sound_load(name, wav) : native.mg_sound_load_memory(name, wav, wav.length)) !== 0; }
export function createSound(name, samples, channels = 1, rate = 48000) { const s = Float32Array.from(samples); return channels > 0 && native.mg_sound_create(name, s, Math.floor(s.length / channels), channels, rate) !== 0; }
export function createTone(name, wave, fromHz, toHz, seconds, volume = 1) { return native.mg_sound_tone(name, pick(WAVES, wave), fromHz, toHz, seconds, volume) !== 0; }
export function soundLevel() { native.mg_sound_level(f32, f32b); return { left: f32[0], right: f32b[0] }; }
export function soundSpectrum(bands = 32) { const v = new Float32Array(bands); native.mg_sound_spectrum(v, bands); return v; }
export function visualizer(id, bands = 32, height = 64) { native.mg_visualizer(id, bands, height); }

/**
 * A user interface from a file. Draw it in the designer, then ask for its controls by name.
 *   const form = ui.Form.load("login.megui");
 *   form.run(() => { if (form.event("ok")) signIn(form.text("user")); });
 */
export class Form {
  constructor(name, ok) {
    if (!ok) throw new Error(native.mg_error());
    this.name = name;
  }
  static load(path) { return new Form(path, native.mg_form_load(path, path)); }
  static fromCode(name, code) { return new Form(name, native.mg_form_from_code(name, code)); }
  static parse(name, source) { return new Form(name, native.mg_form_parse(name, source)); }
  run(options, frame) {
    [options, frame] = late([options, frame]);
    body(frame, "run");
    const { width, height } = this.size;
    return open(this.title, width, height, options, () => { this.live(); this.window(); frame(); });
  }
  window(fill = true) { return native.mg_form_window(this.name, fill ? 1 : 0); }
  show() { return native.mg_form_show(this.name); }
  live() { return native.mg_form_live(this.name) !== 0; }
  get size() { native.mg_form_size(this.name, f32, f32b); return { width: f32[0], height: f32b[0] }; }
  get title() { return native.mg_form_title(this.name); }
  controls() { const all = []; for (let name; (name = native.mg_form_control(this.name, all.length)); ) all.push(name); return all; }
  gives(control) { return native.mg_form_gives(this.name, control); }
  event(control) { return native.mg_form_event(this.name, control) !== 0; }
  events() { const all = []; for (let name; (name = native.mg_form_event_name(this.name, all.length)); ) all.push(name); return all; }
  on(control) { return this.number(control) !== 0; }
  number(control, part = 0) { return native.mg_form_number(this.name, control, part); }
  text(control) { return native.mg_form_text(this.name, control); }
  set(control, value, part = 0) { return (typeof value === "string" ? native.mg_form_set_text(this.name, control, value) : native.mg_form_set_number(this.name, control, part, Number(value))) !== 0; }
  property(control, name) { return native.mg_form_get(this.name, control, name); }
  setProperty(control, name, value) { return native.mg_form_set(this.name, control, name, String(value)) !== 0; }
  enable(control, on = true) { return this.setProperty(control, "enabled", on); }
  visible(control, on = true) { return this.setProperty(control, "visible", on); }
  rect(control) { return native.mg_form_rect(this.name, control, f32) ? { x: f32[0], y: f32[1], width: f32[2], height: f32[3] } : null; }
  items(control, lines) { return this.setProperty(control, "items", Array.from(lines, String).join("\n")); }
  static line(text) { return String(text).replace(/\r\n|[\r\n]/g, " ").replaceAll("|", "/").replaceAll("##", "# #"); }
  insert(source, { into = "", x = 0, y = 0 } = {}) { return native.mg_form_insert(this.name, source, into, x, y); }
  get animations() { return all((i) => native.mg_form_animation(this.name, i)); }
  play(animation, { back = false } = {}) { return (back ? native.mg_form_play_back : native.mg_form_play)(this.name, animation) !== 0; }
  stop(animation = "") { return native.mg_form_stop(this.name, animation) !== 0; }
  seek(animation, seconds) { return native.mg_form_seek(this.name, animation, seconds) !== 0; }
  playing(animation = "") { return native.mg_form_playing(this.name, animation) !== 0; }
  get page() { return native.mg_project_now(this.name); }
  get pages() { return Array.from({ length: native.mg_project_page_count(this.name) }, (_, i) => native.mg_project_page(this.name, i)); }
  go(page) { return native.mg_project_go(this.name, page) !== 0; }
  back() { return native.mg_project_back(this.name) !== 0; }
  save(path) { return native.mg_form_save(this.name, path) !== 0; }
  get source() { return native.mg_form_source(this.name); }
  setOpacity(opacity) { return this.setProperty("", "opacity", Math.round(opacity * 100)); }
  host(yourName, { port = 0, thisComputer = false } = {}) {
    if (!native.mg_collab_host(this.name, yourName, port, thisComputer ? 1 : 0)) throw new Error(native.mg_error());
    return native.mg_collab_invitation(this.name);
  }
  join(invitation, yourName) { return native.mg_collab_join(this.name, invitation, yourName) !== 0; }
  leave() { native.mg_collab_leave(this.name); }
  get sharing() { return SHARING[native.mg_collab_state(this.name)]; }
  get sharingMessage() { return native.mg_collab_message(this.name); }
  get members() { return Array.from({ length: native.mg_collab_count(this.name) }, (_, i) => ({ name: native.mg_collab_member(this.name, i), doing: native.mg_collab_doing(this.name, i) })); }
  designer() { return native.mg_designer(this.name, 1) !== 0; }
}
