/** Colors are 0xRRGGBBAA. Icons are names, listed by `icons()`. */
export type Level = "info" | "success" | "warning" | "error";
export type Presence = "nothing" | "online" | "away" | "busy";
export type Sharing = "off" | "connecting" | "hosting" | "joined";
export type ButtonStyle = "default" | "accent" | "ghost" | "danger" | "glass";
export type Side = "center" | "left" | "right" | "top" | "bottom" | "below" | "float" | "outside";
export type Ease = "linear" | "in" | "out" | "inOut" | "back" | "elastic" | "bounce";
export type Motion = "fade" | "up" | "down" | "left" | "right" | "zoom" | "pop" | "drop" | "bounce" | "elastic" | "shrink" | "rise" | "glide";
export type Rgba = readonly [red: number, green: number, blue: number, alpha: number];
export interface WindowOptions { move?: boolean; resize?: boolean; shadow?: boolean; /** Liquid glass with any theme. */ glass?: boolean }
export interface DockOptions { side?: Side; size?: number; open?: boolean }
export interface AppOptions {
  /** Uses the title bar of the system. */
  systemFrame?: boolean;
  fixedSize?: boolean;
  vsync?: boolean;
  /** Renders off-screen. */
  hidden?: boolean;
  /** Sleeps while nothing on screen changes. */
  powerSave?: boolean;
  /** Panels and floating windows cannot leave the app window. */
  singleWindow?: boolean;
  /** Gamepads move the focus. On unless you turn it off. */
  gamepad?: boolean;
  /** A borderless window with square corners. */
  square?: boolean;
}
export interface Item { x: number; y: number; width: number; height: number; hovered: boolean; held: boolean; clicked: boolean; rightClicked: boolean }
export interface Screen {
  frame(build: () => void, seconds?: number): void;
  mouse(x: number, y: number): void;
  /** 0 is left, 1 is right, 2 is middle. */
  mouseButton(button: number, down: boolean): void;
  scroll(x: number, y: number): void;
  /** GLFW key codes. Mods: 1 Shift, 2 Ctrl, 4 Alt, 8 Super. */
  key(key: number, down: boolean, mods?: number): void;
  type(text: string): void;
  /** The buttons that are down: 1 accept, 2 back, 4 up, 8 down, 16 left, 32 right, 64 next, 128 previous. */
  gamepad(buttons: number, x?: number, y?: number): void;
  close(): void;
}
/** The C API, one to one. See native/include/megui.h. */
export const native: Record<string, (...args: any[]) => any>;
export const version: string;

/** Opens a window and calls the function for every frame. The promise ends when the window closes. Timers, fetch and other events keep working. */
export function open(title: string, width: number, height: number, frame: () => void): Promise<void>;
export function open(title: string, width: number, height: number, options: AppOptions, frame: () => void): Promise<void>;
/** Closes the app after this frame. */
export function quit(): void;
/** Whether the last control was changed or clicked. */
export function changed(): boolean;
/** Runs the UI without a window, for tests. */
export function headless(width?: number, height?: number): Screen;

/** Fills the app, or floats inside it when you give a size. */
export function window(title: string, build: () => void): void;
export function window(title: string, width: number, height: number, build: () => void): void;
export function window(title: string, width: number, height: number, options: WindowOptions, build: () => void): void;
/** Where the next floating window first appears. */
export function windowPosition(x: number, y: number): void;
/** Minimize and close buttons. True when close was clicked. */
export function windowControls(): boolean;
export function sidebar(build: () => void): void;
export function sidebar(style: "full" | "stacked" | "icons", build: () => void): void;
export function sidebar(style: "full" | "stacked" | "icons", width: number, build: () => void): void;
/** Pins what follows to the bottom of the sidebar. */
export function sidebarBottom(): void;
export function brand(title: string, subtitle?: string, icon?: string): void;
export function navGroup(label: string): void;
/** A navigation entry: `page = ui.nav("Home", "home", page, "home")`. Values can be anything you can compare with ===. */
export function nav<T>(label: string, icon: string, current: T, value: T): T;
export function profile(name: string, detail?: string): boolean;
export function header(build: () => void): void;
/** Aligns what follows in the header to the right. */
export function headerRight(): void;
export function title(title: string, subtitle?: string): void;
/** Floats over the bottom of the window, on glass. Call it after `content`. */
export function tabBar(id: string, current: number, items: readonly string[], icons: readonly string[]): number;
export function tabs(id: string, current: number, items: readonly string[]): number;
export function iconButton(id: string, icon: string, tooltip?: string): boolean;
export function footer(left: string, right?: string): void;
/** The scrolling page area. */
export function content(build: () => void): void;
/** Call `nextColumn` between columns. */
export function columns(count: number, build: () => void): void;
export function nextColumn(): void;
/** The next items share one line equally. */
export function row(count: number, build: () => void): void;
export function card(title: string, build: () => void): void;
export function card(title: string, icon: string, build: () => void): void;
/** A card with a switch in its header. Its controls dim while it is off. */
export function cardToggle(title: string, icon: string, enabled: boolean, build: () => void): boolean;
/** A card with a fixed height that scrolls. Height 0 fills the space left. */
export function panel(title: string, icon: string, height: number, build: () => void): void;
export function scroll(id: string, height: number, build: () => void): void;
/** Two panes with a divider. Returns the new ratio. */
export function split(id: string, ratio: number, first: () => void, second: () => void, options?: { stacked?: boolean; height?: number }): number;

/** An area with panels that people drag to rearrange. Height 0 fills the space left. */
export function dock(id: string, build: () => void): void;
export function dock(id: string, height: number, build: () => void): void;
/** Side and size only matter the first time. Give `open` to show a close button. Returns whether it is still open. */
export function dockPanel(title: string, icon: string, build: () => void): boolean;
export function dockPanel(title: string, icon: string, options: DockOptions, build: () => void): boolean;
/** Brings a panel's tab to the front. */
export function dockShow(dock: string, panel: string): void;
/** Goes back to the starting layout. */
export function dockReset(dock: string): void;
/** A button that opens a menu. Fits in a header. */
export function menu(label: string, build: () => void): void;
/** The shortcut is only shown. Use `shortcut` to react to it. */
export function menuItem(label: string, icon?: string, shortcut?: string): boolean;
/** Lets people drag the previous item. True while they do. */
export function dragSource(type: string, payload: number, label?: string): boolean;
/** Lets the previous item accept a drag of this type. Returns the payload when something was dropped. */
export function dropTarget(type: string): number | undefined;
/** Calls the function only for the rows on screen, so a million cost the same as twenty. */
export function list(id: string, height: number, count: number, rowHeight: number, build: (index: number) => void): void;

export function button(label: string, style?: ButtonStyle, icon?: string): boolean;
/** A large switch with an icon, for a row of them. */
export function tile(label: string, value: boolean, icon: string, detail?: string): boolean;
/** Stars. `most` is 5 if left out. */
export function rating(label: string, value: number, most?: number): number;
/** Small switches that wrap, up to 32. */
export function chips(label: string, chosen: readonly string[], items: readonly string[]): string[];
/** A field that opens all icons, with a search. */
export function iconPicker(label: string, icon: string): string;
export function toggle(label: string, value: boolean): boolean;
export function checkbox(label: string, value: boolean): boolean;
export function radio<T>(label: string, current: T, value: T): T;
/** `format` is a C format with one number, such as `"%.0f%%"`. */
export function slider(label: string, value: number, min: number, max: number, format?: string): number;
export function sliderInt(label: string, value: number, min: number, max: number, format?: string): number;
/** `[near, far] = ui.range("Distance", near, far, 0, 100)` */
export function range(label: string, low: number, high: number, min: number, max: number, format?: string): [low: number, high: number];
export function number(label: string, value: number, step?: number, min?: number, max?: number, format?: string): number;
export function combo(label: string, current: number, items: readonly string[]): number;
/** Any of up to 32 items, as a list of their names. */
export function multiCombo(label: string, chosen: readonly string[], items: readonly string[]): string[];
/** A key code, or -(button + 1) for a mouse button. 0 is none. */
export function keybind(label: string, key: number): number;
/** Red, green, blue and alpha from 0 to 1. */
export function color(label: string, rgba: Rgba): Rgba;
export function selectable(label: string, selected: boolean, icon?: string): boolean;
export function search(id: string, text: string, hint?: string): string;
export function input(label: string, text: string, hint?: string, options?: { password?: boolean; readOnly?: boolean }): string;
/** Several lines of text. Height 0 fills the space left. */
export function textArea(id: string, text: string, height?: number, options?: { readOnly?: boolean; lineNumbers?: boolean; code?: boolean }): string;

export function text(text: string | number, rgba?: number): void;
export function muted(text: string | number): void;
export function heading(text: string | number): void;
export function badge(label: string, value: string | number, level?: Level): void;
export function separator(): void;
export function space(height: number): void;
/** Small text under the next toggle, checkbox or slider. */
export function describe(text: string): void;
/** Tooltip for the previous item. */
export function tooltip(text: string): void;
export function progress(label: string, fraction: number): void;
export function spinner(size?: number): void;
export function notify(level: Level, title: string, text?: string, seconds?: number): void;
/** A loading screen over the whole window. No fraction means the progress is unknown. */
export function loading(title: string, status?: string, fraction?: number): void;

/** A tree branch. The function gets the selected value and returns it. */
export function tree<T>(label: string, icon: string, selected: T, value: T, build: (selected: T) => T): T;
export function leaf<T>(label: string, icon: string, selected: T, value: T): T;
/** The function gets the column the user sorted by. Sort your data, then add rows. */
export function table(id: string, headers: readonly string[], build: (column: number | undefined, descending: boolean) => void): void;
export function table(id: string, headers: readonly string[], height: number, build: (column: number | undefined, descending: boolean) => void): void;
/** Starts a row. True when it was clicked. */
export function tableRow(selected?: boolean): boolean;
/** With a level it is a badge. */
export function cell(text: string | number, level?: Level): void;
/** Add lines with `logLine`. */
export function log(id: string, height: number, build: () => void): void;
export function logLine(level: Level, time: string, text: string | number): void;
export function stat(label: string, value: string | number, change?: string, level?: Level, history?: ArrayLike<number>): void;
/** Equal min and max fit the data. */
export function plotLine(id: string, values: ArrayLike<number>, height?: number, min?: number, max?: number): void;
export function plotBars(id: string, values: ArrayLike<number>, height?: number, min?: number, max?: number): void;
export function gauge(label: string, value: string | number, fraction: number): void;

/** A gear on the previous toggle, checkbox or card that opens more options. */
export function settings(build: () => void): void;
export function openPopup(id: string): void;
export function popup(id: string, width: number, build: () => void): void;
export function openModal(id: string): void;
export function modal(id: string, title: string, build: () => void): void;
export function modal(id: string, title: string, width: number, build: () => void): void;
/** Closes the popup or modal this is called in. */
export function closePopup(): void;
/** A right-click menu for the previous item. */
export function contextMenu(id: string, build: () => void): void;

/** 1 to 4 numbers, such as a position. Drag sideways, or click to type. */
export function vector(label: string, values: readonly number[], step?: number, format?: string): readonly number[];
export function knob(label: string, value: number, min: number, max: number, format?: string): number;
export function sliderVertical(label: string, value: number, min: number, max: number, height?: number, format?: string): number;
/** A date such as `"2026-12-31"`. */
export function date(label: string, value: string): string;
/** A text field that offers matching items while people type. */
export function inputSuggest(label: string, text: string, items: readonly string[], hint?: string): string;

/** Axes, a legend and a tooltip around the `series` the function adds. Drag to pan, wheel to zoom (with Ctrl on pages that scroll), double-click to fit. */
export function chart(id: string, build: () => void): void;
export function chart(id: string, options: { height?: number; fixed?: boolean; legend?: boolean }, build: () => void): void;
/** Equal min and max fit the data. */
export function axisX(label?: string, options?: { min?: number; max?: number; format?: string }): void;
export function axisY(label?: string, options?: { min?: number; max?: number; format?: string }): void;
/** Without `x` the values are at 0, 1, 2 and so on. The color is picked for you. */
export function series(kind: "line" | "area" | "bars" | "scatter", name: string, y: ArrayLike<number>, options?: { x?: ArrayLike<number>; rgba?: number }): void;
/** Rings like those of a fitness watch, up to 6. 1 is a full round. */
export function rings(id: string, parts: Record<string, number>, height?: number): void;
/** `ui.donut("traffic", { Search: 46, Direct: 28 })` */
export function donut(id: string, parts: Record<string, number>, height?: number): void;
/** Rows with the same length. Equal min and max fit the data. */
export function heatmap(id: string, rows: readonly (readonly number[])[], options?: { height?: number; min?: number; max?: number }): void;
/** A table cell with a control in it. */
export function cellControl(build: () => void): void;
/** For the rows that follow. */
export function tableRowHeight(height: number): void;
/** Ctrl+click, Shift+click and Ctrl+A for any list or table. Call it for each item: `chosen = ui.multiSelect("files", ui.tableRow(chosen.has(i)), i, chosen, files.length)` */
export function multiSelect(id: string, clicked: boolean, index: number, selected: ReadonlySet<number>, count: number): ReadonlySet<number>;

/** What part of a canvas is visible: the point in its top left corner, and the zoom. */
export interface View { x: number; y: number; zoom: number }
/** An endless area people pan and zoom. Any control works inside, see `canvasItem`. Returns the new view. Height 0 fills the space left. */
export function canvas(id: string, height: number, view: View, build: () => void): View;
/** Places what follows on the canvas. */
export function canvasItem(x: number, y: number, width: number): void;
/** Turns a canvas position into one for the draw functions. */
export function canvasPoint(x: number, y: number): { x: number; y: number };
export function canvasMouse(): { x: number; y: number };
/** A node editor: add each `node`, then each `nodeLink`. Returns the pins the user connected. */
export function nodes(id: string, height: number, build: () => void): { from: number; to: number } | undefined;
/** Pins and any controls. Returns the new place, and whether the user deleted it. */
export function node(node: number, title: string, icon: string, x: number, y: number, width: number, build: () => void): { x: number; y: number; deleted: boolean };
/** Color 0 is the accent. */
export function nodeInput(pin: number, label: string, rgba?: number): void;
export function nodeOutput(pin: number, label: string, rgba?: number): void;
/** True when the user removed it: remove it from your list. */
export function nodeLink(link: number, from: number, to: number): boolean;
export function nodeSelected(node: number): boolean;
/** Right after `nodes`: shows every node. */
export function nodesFit(): void;
export type Points = readonly (readonly [x: number, y: number])[];
/** Pairs of x and y from 0 to 1, sorted by x. Double-click adds one, right-click removes one. */
export function curve(label: string, points: Points, height?: number): Points;
export function curveAt(points: Points, x: number): number;
/** Times are seconds. Add `track`, `clip` and `trackKey`. Returns the new time. */
export function timeline(id: string, time: number, length: number, height: number, build: () => void): number;
export function track(label: string, icon?: string): void;
/** `[start, end] = ui.clip("Intro", start, end)` */
export function clip(label: string, start: number, end: number, rgba?: number): [start: number, end: number];
export function trackKey(id: string, time: number): number;

/** A menu inside a menu or popup. */
export function submenu(label: string, build: () => void): void;
export function submenu(label: string, icon: string, build: () => void): void;
export function menuCheck(label: string, value: boolean, shortcut?: string): boolean;
/** A searchable list of everything your app can do. Ctrl+K opens it. Call it every frame, outside windows, and add a `command` for each entry. */
export function palette(build: () => void): void;
export function palette(hint: string, build: () => void): void;
/** True when it was chosen: run it. */
export function command(label: string, icon?: string, shortcut?: string): boolean;
export function openPalette(): void;
/** Takes back the last drag, click or stretch of typing. The control then reports a change. False if there was nothing to undo. */
export function undo(): boolean;
export function redo(): boolean;
export function canUndo(): boolean;
export function canRedo(): boolean;
/** Ctrl+Z, Ctrl+Y and Ctrl+Shift+Z for every control. Call it every frame. */
export function undoKeys(): void;
/** Returns the address of a link that was clicked. */
export function markdown(text: string): string | undefined;
/** A window with speed, shapes and a picker for controls. Call it outside other windows. Returns whether it is still open. */
export function inspector(open?: boolean): boolean;
/** Controls for every color and size of the theme, and a button that copies them as code. */
export function themeEditor(): boolean;

/** Follows the target smoothly. Call it every frame with the same id. */
export function animate(id: string, target: number, seconds?: number, easing?: Ease): number;
export function animateColor(id: string, target: number, seconds?: number, easing?: Ease): number;
export function spring(id: string, target: number, stiffness?: number, damping?: number): number;
export function ease(easing: Ease, t: number): number;
/** 0 to 1, again and again. */
export function loop(seconds: number): number;
/** 0 to 1 and back. */
export function pulse(seconds: number): number;
/** Pairs of time and value, sorted by time. */
export function keyframes(keys: readonly (readonly [time: number, value: number])[], time: number, easing?: Ease): number;
/** What the function draws enters like this when it first appears, or appears again. */
export function motion(id: string, kind: Motion, build: () => void): void;
export function motion(id: string, kind: Motion, seconds: number, build: () => void): void;
export function motion(id: string, kind: Motion, seconds: number, delay: number, build: () => void): void;
export function replay(id: string): void;
/** Cards enter one after another on every page change. Seconds 0 turns it off. */
export function pageMotion(kind: Motion, seconds?: number, stagger?: number): void;
/** Moves, scales and fades what the function draws. Clicks still use the unmoved place. */
export function group(x: number, y: number, scale: number, opacity: number, build: () => void): void;
export function animations(enabled: boolean): void;
/** Makes accent colors and effects glow. 0 is off and 1 is strong. */
export function bloom(strength: number, radius?: number): void;
/** How much the next draw calls glow, from 0 to 1. Nothing is automatic. */
export function emission(amount?: number): void;
/** On the previous item or card. */
export function effect(name: "glow" | "edge" | "shine" | "pulse" | "ripple", strength?: number): void;
/** Plays once, at the mouse if you give no place. */
export function burst(kind: "confetti" | "sparks" | "ring", x?: number, y?: number): void;
export function textEffect(text: string, effect: "shimmer" | "wave" | "rainbow" | "type" | "gradient", size?: number): void;
/** Adds a background of your own: `vec3 effect(vec2 uv, float aspect, float time)`. See mg_effect_register in megui.h. */
export function registerEffect(name: string, shader: string): void;

/** False if there is no theme with this name. */
export function theme(name: string): boolean;
export function themes(): string[];
export function icons(): string[];
export function accent(rgba: number, gradientEnd?: number): void;
export function zoom(factor: number): void;
/** none, aurora, silk, eclipse, waves, grid, nebula, stars, particles, fireflies, snow, rain, confetti, lights, or a registered name. */
export function background(effect: string): void;
export function windowEffect(effect: string, opacity?: number): void;
/** How much one sees of the next window and everything in it, from 0 to 1. */
export function windowOpacity(opacity: number): void;
/** The names of all backgrounds that are built in. */
export function backgrounds(): string[];
/** Classic, Space, Nature, Pattern, Tech, Soft, World, Energy or Abstract. Empty when it is not built in. */
export function backgroundGroup(name: string): string;
/** A field that opens a gallery with moving pictures of all of them. */
export function backgroundPicker(label: string, name: string): string;

/** A message on the page. With `open` it has a button that closes it: `shown = ui.alert("Careful", "...", "warning", shown)` */
export function alert(title: string, text?: string, level?: Level, open?: boolean): boolean;
/** A round picture with the first letters. True when clicked. */
export function avatar(name: string, size?: number, presence?: Presence): boolean;
/** Several that overlap, the rest as +3. `most` 0 shows all. Returns the one that was clicked, or -1. */
export function avatars(id: string, names: readonly string[], size?: number, most?: number): number;
/** A picture with two lines. */
export function person(name: string, detail?: string, presence?: Presence): void;
/** Where somebody is in a process. The number of items means all done. */
export function steps(id: string, current: number, items: readonly string[]): number;
/** The way to this page. Returns the one that was clicked, or -1. */
export function breadcrumbs(id: string, items: readonly string[]): number;
/** Page numbers from 1 to `count`. */
export function pages(id: string, page: number, count: number): number;
/** `Ctrl+K` drawn as keys, with a label. */
export function keyCaps(keys: string, label?: string): void;
/** Holds the place of something that is still loading. Width 0 fills. */
export function skeleton(kind?: "text" | "block" | "person", width?: number, height?: number): void;
/** For a page or list with nothing in it. */
export function empty(icon: string, title: string, text?: string, height?: number): void;
/** A line that opens and closes what the function adds: `more = ui.fold("More", more, () => { ... })` */
export function fold(label: string, open: boolean, build: () => void, icon?: string): boolean;
/** A slider from 0 to 1 that shows how much one can see through. */
export function opacity(label: string, value: number): number;
export function disabled(disabled: boolean, build: () => void): void;
/** Keeps the state of equal labels apart, for example in a loop. */
export function id(id: string | number, build: () => void): void;
/** Hides controls whose label does not contain the text. Empty turns it off. */
export function filter(text?: string): void;
export function itemHovered(): boolean;
/** True on the frame it is pressed: `ui.shortcut("S", { ctrl: true })` */
export function shortcut(key: number | string, mods?: { shift?: boolean; ctrl?: boolean; alt?: boolean; meta?: boolean }): boolean;
export function keyName(key: number): string;
export function time(): number;
export function fps(): number;
export function stats(): { drawCalls: number; primitives: number };
/** Saves the value of every control except passwords. */
export function saveState(path: string): boolean;
/** Each control takes its value the next time it is shown. */
export function loadState(path: string): boolean;
/** Writes this frame to a PNG file. */
export function screenshot(path: string): boolean;
export function font(regular: string, bold?: string): boolean;
/** Used for characters the main font lacks. */
export function fontFallback(path: string): boolean;
/** 24x24 SVG path data, drawn as a stroke. */
export function registerIcon(name: string, svgPath: string): void;
/** Needs 4 bytes for each pixel. */
export function createTexture(rgba: Uint8Array, width: number, height: number): number;
export function destroyTexture(texture: number): void;
/** Width 0 fills the space. */
export function image(texture: number, width?: number, height?: number): void;
/** Reserves space for a widget you draw yourself. Width 0 fills the space. */
export function item(id: string, width?: number, height?: number): Item;
export function mouse(): { x: number; y: number };
export function drawRect(x: number, y: number, width: number, height: number, radius: number, rgba: number): void;
export function drawLine(x1: number, y1: number, x2: number, y2: number, thickness: number, rgba: number): void;
export function drawCircle(x: number, y: number, radius: number, rgba: number): void;
export function drawText(x: number, y: number, size: number, rgba: number, text: string | number, bold?: boolean): void;
export function drawIcon(x: number, y: number, size: number, rgba: number, icon: string): void;
export function textWidth(text: string | number, size: number, bold?: boolean): number;

export type Metric = "windowRadius" | "cardRadius" | "fieldRadius" | "fontSize" | "rowHeight" | "padding" | "gap" | "glass" | "glow" | "solid" | "smoothing" | "borderWidth" | "shadow" | "popupRadius" | "buttonRadius" | "switchRadius" | "checkRadius" | "knobRadius" | "knobSize" | "trackHeight" | "scrollbar" | "headerHeight" | "iconStroke" | "motionSpeed" | "bounce" | "liquid" | "glassBlur" | "glassRefraction" | "glassDispersion" | "glassHighlight" | "glassDepth" | "glassLight";
export type ThemeColor = "background" | "background2" | "window" | "sidebar" | "card" | "field" | "border" | "text" | "textDim" | "textFaint" | "accent" | "accent2" | "onAccent" | "danger" | "success" | "warning" | "shadow";
export type SoundEvent = "hover" | "type" | "slide" | "click" | "tab" | "on" | "off" | "open" | "close" | "info" | "success" | "warning" | "error";
export type Wave = "sine" | "triangle" | "square" | "saw" | "noise";
/** Colors as 0xRRGGBBAA, and sizes. */
export type Styles = { [K in Metric | ThemeColor]?: number };
export interface Playback { volume?: number; pitch?: number; /** -1 is left, 1 is right. */ pan?: number }
/** Changes the theme until the next change. */
export function customize(changes: Styles): void;
/** Changes the look of only what the function draws. */
export function styled(changes: Styles, build: () => void): void;
/** Every color and size of the theme now. */
export function styles(): Required<Styles>;
/** Keeps the current look as a theme with this name. */
export function addTheme(name: string): boolean;
export type LookPart = "theme" | "accent" | "colors" | "size" | "shape" | "glass" | "motion" | "sound" | "share";
/** Controls with which the people who use your program change its look. What they choose stays on top of your own theme. No parts = all. Returns true when something changed. */
export function look(...parts: LookPart[]): boolean;
/** A small palette button that shows these controls in a popup. */
export function lookButton(...parts: LookPart[]): boolean;
/** Call it once before `open`: restores what the user chose, and saves each change. In a web page the path is only a name. */
export function lookFile(path: string): void;
/** Offers only these themes. */
export function lookThemes(...names: string[]): void;
/** What the user chose as text, to store it yourself. Empty when nothing was changed. */
export function lookText(): string;
export function lookApply(text: string): boolean;
/** Back to the look of the program. */
export function lookReset(): void;
/** A path in the settings folder of the current user. The folder is made if needed. */
export function userFile(app: string, name: string): string;
/** Writes the look to a small text file. */
export function saveTheme(path: string): boolean;
export function loadTheme(path: string): boolean;
/** The radii of the next window, card, button or shape. */
export function corners(topLeft: number, topRight: number, bottomRight: number, bottomLeft: number): void;
/** A sheet of liquid glass. With a height, its controls stand in one line, like a toolbar. */
export function glass(id: string, build: () => void): void;
export function glass(id: string, height: number, build: () => void): void;
export function drawGlass(x: number, y: number, width: number, height: number, radius: number, tint: number): void;
/** Two shapes (x, y, width, height) that flow together like drops when they are closer than blend. */
export function drawGlassPair(a: ArrayLike<number>, b: ArrayLike<number>, radius: number, blend: number, tint: number): void;
/** Only the light on the edge of glass. */
export function drawRim(x: number, y: number, width: number, height: number, radius: number, strength?: number): void;
/** The controls play sounds. 0 is off, which is how it starts. */
export function uiSounds(volume: number): void;
/** Another sound for something people do. An empty name is silence. */
export function uiSound(event: SoundEvent, sound: string): void;
/** What happened in the last frame, for your own audio engine. */
export function uiEvent(): SoundEvent | null;
/** Plays a built-in sound or one of your own. Returns its number, or 0 if there is no such sound. */
export function play(sound: string, options?: Playback & { repeat?: boolean }): number;
export function setSound(number: number, options: Playback): void;
/** Number 0 stops everything. */
export function stopSound(number?: number, fadeSeconds?: number): void;
export function isPlaying(number?: number): boolean;
export function soundVolume(volume: number): void;
/** A WAV file: its path or its bytes. */
export function loadSound(name: string, wav: string | Uint8Array): boolean;
/** Samples from -1 to 1. With 2 channels: left, right, left, right. */
export function createSound(name: string, samples: ArrayLike<number>, channels?: number, rate?: number): boolean;
/** A tone that slides from one pitch to another and fades away. */
export function createTone(name: string, wave: Wave, fromHz: number, toHz: number, seconds: number, volume?: number): boolean;
export function soundLevel(): { left: number; right: number };
/** From low to high, each 0 to 1. */
export function soundSpectrum(bands?: number): Float32Array;
/** Bars that move with the sound. */
export function visualizer(id: string, bands?: number, height?: number): void;

/** One of a few choices, side by side, up to 12. */
export function segmented(label: string, index: number, items: readonly string[]): number;
/** A code of digits, one box for each. It is never saved. */
export function pin(label: string, code: string, digits?: number, options?: { password?: boolean; readOnly?: boolean }): string;
/** A password with a button that shows it, and how good it is. It is never saved. */
export function password(label: string, text: string, hint?: string): string;
/** 0 is empty, 1 is easy to guess, 4 is very good. */
export function passwordStrength(password: string): number;
/** A time such as `"09:30"`. */
export function clock(label: string, value: string): string;
/** Like `date`, but the month is always open. */
export function calendar(label: string, value: string): string;
/** From -1 to 1, up is 1. It goes back to 0 when it is let go: `at = ui.joystick("Move", at)` */
export function joystick(label: string, at?: { x: number; y: number }, size?: number): { x: number; y: number };
/** A button that has to be held, for what cannot be undone. True when it was held long enough. */
export function hold(label: string, icon?: string, seconds?: number, accent?: boolean): boolean;
/** A message in a chat. */
export function bubble(text: string, mine?: boolean, options?: { name?: string; time?: string }): void;
/** Days, hours, minutes and seconds that are left. */
export function countdown(label: string, seconds: number): void;
/** A line that runs through, in pixels a second. It waits while the mouse is on it. */
export function ticker(id: string, text: string, speed?: number): void;
/** What happened, one below the other: `"Title | detail | time"`. current is the one that is going on, -1 for none. */
export function activity(id: string, items: readonly string[], current?: number): void;
/** A plan to choose. With a badge it stands out, and an item that begins with - is not in it. True when its button was clicked. */
export function price(label: string, price: string, items: readonly string[], options?: { per?: string; badge?: string; button?: string }): boolean;
/** A QR code for up to 666 bytes. */
export function qr(label: string, text: string, size?: number): void;
/** Questions that open: `open = ui.faq("Help", { "How?": "Like this" }, open)`. -1 for none. */
export function faq(label: string, questions: Record<string, string>, open?: number): number;
/** A bar that shows what was lost, and beats when little is left. */
export function health(label: string, value: number, most?: number, options?: { icon?: string; style?: "auto" | "accent" | "accent2" | "parts" }): void;
/** An inventory. An empty icon is an empty place. Returns which one is selected, -1 for none. */
export function slots(label: string, icons: readonly string[], selected?: number, options?: { counts?: readonly number[]; columns?: number }): number;
/** Several qualities of one thing. most 0 is the largest one. */
export function radar(label: string, parts: Record<string, number>, options?: { most?: number; height?: number }): void;

// ---- since 1.14 ----

/** A number between - and +. */
export function stepper(label: string, value: number, options?: { min?: number; max?: number; step?: number; format?: string }): number;
/** A heart that pops. Without a count it shows no number. */
export function like(label: string, on: boolean, options?: { count?: number; icon?: string }): boolean;
/** One of several colors, each 0xRRGGBBAA. Returns which one. */
export function swatches(label: string, colors: readonly number[], index: number): number;
/** A direction: 0 is north, 90 is east. With Shift in steps of 15. */
export function compass(label: string, degrees: number, size?: number): number;
export function battery(label: string, percent: number, charging?: boolean): void;
export interface Song { position: number; length: number; playing: boolean }
/** The buttons and the time of a song, in seconds. You play it. */
export function player(id: string, title: string, artist: string, song: Song): Song & { action: "" | "play" | "back" | "next" | "seek" };
export function quote(text: string, who?: string): void;
/** Colored code with a button that copies it. True when it was copied. */
export function codeBox(label: string, code: string): boolean;
/** Cards to swipe through, each "icon | title | text". */
export function carousel(label: string, index: number, cards: readonly string[], height?: number): number;
/** A drum to turn, as on phones. */
export function wheel(label: string, index: number, items: readonly string[], height?: number): number;
/** A number with its history. A change that begins with - is red. */
export function trend(label: string, value: string, change: string, history: ArrayLike<number>): void;
/** A solid body to turn with the mouse. Returns its turn in degrees. */
export function model(label: string, shape: "sphere" | "cube" | "gem" | "pyramid" | "torus" | "cylinder" | "knot" | "wave", turn?: number, options?: { style?: "wire" | "dots" | "both" | "bold"; height?: number }): number;
export type MaskShape = "none" | "round" | "ellipse" | "diamond" | "hexagon" | "star" | "heart" | "slant" | "arch" | "ticket";
export interface MaskOptions { /** 0 to 100 */ round?: number; /** The sides where it fades out. */ fade?: readonly ("left" | "top" | "right" | "bottom")[]; fadePercent?: number }
/** What is drawn inside is cut to a shape, fades out at some sides, or both. */
export function mask(shape: MaskShape, build: () => void): void;
export function mask(shape: MaskShape, options: MaskOptions, build: () => void): void;
/** Nothing listens before this or `microphoneButton`. Nothing is stored or sent. On a web page it stays "missing". */
export function microphone(on: boolean): boolean;
export function microphoneState(): "off" | "starts" | "on" | "refused" | "missing";
/** 0 to 1, as loud as people hear it. */
export function microphoneLevel(): number;
/** True while somebody speaks, also in the short pauses between words. */
export function microphoneSpeaking(): boolean;
/** From which level on it counts as speaking (0.16), and how much louder it is made (1). */
export function microphoneTune(gate?: number, gain?: number): void;
/** What was heard since the last call: one channel, 48000 samples in a second, -1 to 1. */
export function microphoneRead(most?: number): Float32Array;
export function microphoneSpectrum(bands?: number): Float32Array;
/** Switches the microphone, fills with the voice, and says why when it cannot listen. */
export function microphoneButton(label: string, on: boolean, options?: { round?: boolean }): boolean;
/** Shows who speaks. The level goes from 0 to 1; without one it is the microphone of this computer. True while they speak. */
export function voice(label: string, options?: { detail?: string; level?: number; style?: "ring" | "orb" | "bars" | "line"; height?: number }): boolean;
/** "Nature", "Work" and so on. "Yours" for themes the program added. */
export function themeGroup(theme: string): string;
/** What backgrounds that react to music hear, 0 to 1. Below 0 they listen by themselves. */
export function backgroundMusic(level: number): void;
/** How bright things bleed, see `bloomPresets`. */
export function bloomPreset(name: string): boolean;
export function bloomPresets(): string[];
/** What glass looks like, see `glassPresets`. */
export function glassPreset(name: string): boolean;
export function glassPresets(): string[];
/** Vertical sliders side by side. A double click goes to the middle. Returns the new values. */
export function equalizer<T extends Record<string, number>>(label: string, bands: T, options?: { min?: number; max?: number; height?: number }): T;
/** Moving bars for levels from 0 to 1. Without values they show what MeGUI plays right now. */
export function levels(label: string, values?: Iterable<number> | null, options?: { height?: number; style?: "bars" | "mirror" | "line" | "dots" }): void;

/** The text in the clipboard, or "" when there is none. */
export function clipboard(): string;
export function setClipboard(text: string): void;
/** In the browser. Only https:// and http:// */
export function openLink(address: string): boolean;
/** Other sounds for all controls at once, see `soundPacks()`. False when there is none with this name. */
export function soundPack(name: string): boolean;
export function soundPacks(): string[];
/** The sounds that are there without a file. */
export function sounds(): { name: string; group: string }[];
/** Music or the sound of a place, over and over. "" is silence. The same name again only changes the volume. */
export function soundtrack(name: string, volume?: number): boolean;
export function soundtracks(): { name: string; group: string; about: string }[];
/** A form or block that is built in. whole is a whole form, everything else is a block to put into one. */
export interface Preset { readonly name: string; readonly group: string; readonly about: string; readonly whole: boolean; /** Its form, for `Form.parse` or `form.insert`. */ readonly text: string }
export function presets(): Preset[];
/** The theme that is used now, as the text of a theme file. */
export function themeText(): string;
/** Adds the text of a theme file to the themes. */
export function parseTheme(name: string, text: string): boolean;

/** A user interface from a file. Draw it in the designer, then ask for its controls by name. */
export class Form {
  private constructor();
  /** Reads a file made with the designer. Throws when the file is wrong. */
  static load(path: string): Form;
  /** Reads the text of such a file. */
  /** Takes the form out of a program in any language, or draws what that program asks for. */
  static fromCode(name: string, code: string): Form;
  static parse(name: string, source: string): Form;
  readonly name: string;
  /** Opens the app window for the form. Saving the file in the designer changes the running program at once. */
  run(frame: () => void): Promise<void>;
  run(options: AppOptions, frame: () => void): Promise<void>;
  /** The form as a window, which fills the app or floats in it. Returns how many controls reported something. */
  window(fill?: boolean): number;
  /** The form inside the current window. */
  show(): number;
  /** Takes over changes of the file. Call it every frame; run() does. */
  live(): boolean;
  /** The size of its window. */
  readonly size: { width: number; height: number };
  readonly title: string;
  /** The names of all its controls. */
  controls(): string[];
  /** What an event of the control is about. "" when it has none. */
  gives(control: string): "click" | "switch" | "number" | "range" | "choice" | "choices" | "text" | "date" | "color" | "";
  /** Whether the control was clicked, or changed by the user, in this frame. */
  event(control: string): boolean;
  /** The names of all controls with an event in this frame. */
  events(): string[];
  on(control: string): boolean;
  /** Choices count from 0. part: 0 and 1 of a range, 0 to 2 of a date, 0 to 3 of a color. */
  number(control: string, part?: number): number;
  /** What is typed or chosen, or the label of the control. */
  text(control: string): string;
  /** False when there is no such control, or no such choice. */
  set(control: string, value: string | number | boolean, part?: number): boolean;
  /** A property as it is in the file: text, items, enabled, max ... */
  property(control: string, name: string): string;
  setProperty(control: string, name: string, value: string | number | boolean): boolean;
  enable(control: string, on?: boolean): boolean;
  visible(control: string, on?: boolean): boolean;
  /** Where the control was drawn. null when it is not visible. */
  rect(control: string): { x: number; y: number; width: number; height: number } | null;
  /** The lines of a list, drop-down, table or chart. In a table the cells are separated by |, and the first line is the header. */
  items(control: string, lines: Iterable<string | number>): boolean;
  /** Text from outside as one line or cell: without line breaks, | and ##, which mean something there. */
  static line(text: string): string;
  /** Puts the controls of another form or of a preset into this one, inside of the card or tabs `into`. Returns how many. */
  insert(source: string, options?: { into?: string; x?: number; y?: number }): number;
  /** The names of the animations made in MeGUI Hub. */
  readonly animations: string[];
  /** Plays an animation from its start, or backwards from where it is. False when there is none with this name. */
  play(animation: string, options?: { back?: boolean }): boolean;
  /** Everything goes back to how it was. "" stops all. */
  stop(animation?: string): boolean;
  /** The animation stands still at that time. */
  seek(animation: string, seconds: number): boolean;
  playing(animation?: string): boolean;
  /** The page that is shown, when the file is a project with pages. A control of a page is called "page/control". */
  readonly page: string;
  readonly pages: string[];
  /** Shows a page. Controls with the property `goes` do this by themselves. */
  go(page: string): boolean;
  back(): boolean;
  save(path: string): boolean;
  /** The text of the file. */
  readonly source: string;
  /** How much one sees of the whole form, from 0 to 1. Controls have the property `opacity`, from 0 to 100. */
  setOpacity(opacity: number): boolean;
  /** Lets up to 3 others (4 with MeGUI Pro) work on this form. Returns the invitation for them, or throws. Not on web pages.
   * What is sent is not encrypted: use it in networks you trust. */
  host(yourName: string, options?: { port?: number; /** Only programs on this computer can join. */ thisComputer?: boolean }): string;
  /** Replaces this form by the one of the host as soon as it is connected, see `sharing`. False when that is no invitation. */
  join(invitation: string, yourName: string): boolean;
  /** When the host leaves it ends for everybody. All keep the form. */
  leave(): void;
  readonly sharing: Sharing;
  /** Why sharing ended or did not work. */
  readonly sharingMessage: string;
  /** Everybody in the form, you too, and what they are editing. */
  readonly members: { name: string; doing: string }[];
  /** The designer for this form, as a window that fills the app. True when the user saved. */
  designer(): boolean;
}
