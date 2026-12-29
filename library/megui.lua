---@meta megui
-- Autocomplete and types for editors that use the Lua language server. Your program never loads this file.

---@alias megui.Level "info"|"success"|"warning"|"error"
---@alias megui.TextOptions { password: boolean?, read_only: boolean?, line_numbers: boolean?, code: boolean? }
---@class megui.Item
---@field x number
---@field y number
---@field w number
---@field h number
---@field hovered boolean
---@field held boolean
---@field clicked boolean
---@field right_clicked boolean

---@class megui
---@field version string
---@field test table Headless mode for tests: start, stop, frame, mouse, button, key, char, gamepad.
local ui = {}

---Opens a window and calls `frame` until it is closed. The options can be left out.
---@param title string
---@param width integer
---@param height integer
---@param options { system_frame: boolean?, fixed_size: boolean?, no_vsync: boolean?, hidden: boolean?, power_save: boolean?, single_window: boolean?, no_gamepad: boolean?, square: boolean? }
---@param frame fun()
---@overload fun(title: string, width: integer, height: integer, frame: fun())
function ui.run(title, width, height, options, frame) end
---Closes the app after this frame.
function ui.quit() end

---A window. Without a size it fills the app.
---@param title string
---@param width number
---@param height number
---@param options { no_move: boolean?, no_resize: boolean?, no_shadow: boolean?, glass: boolean? }
---@param build fun()
---@overload fun(title: string, build: fun())
---@overload fun(title: string, width: number, height: number, build: fun())
function ui.window(title, width, height, options, build) end
---Where the next floating window first appears.
function ui.window_position(x, y) end
---Minimize and close buttons.
---@return boolean closed
function ui.window_controls() end
---@param style "full"|"stacked"|"icons"
---@param width number
---@param build fun()
---@overload fun(build: fun())
---@overload fun(style: string, build: fun())
function ui.sidebar(style, width, build) end
---Pins what follows to the bottom of the sidebar.
function ui.sidebar_bottom() end
---@param title string
---@param subtitle? string
---@param icon? string
function ui.brand(title, subtitle, icon) end
function ui.nav_group(label) end
---@generic T
---@param label string
---@param icon string
---@param current T
---@param value T
---@return T current
---@return boolean clicked
function ui.nav(label, icon, current, value) end
---@return boolean clicked
function ui.profile(name, detail) end
---@param build fun()
function ui.header(build) end
---Aligns what follows in the header to the right.
function ui.header_right() end
---@param title string
---@param subtitle? string
function ui.title(title, subtitle) end
---@param id string
---@param current integer Starts at 1.
---@param items string[]
---@return integer current
---@return boolean changed
function ui.tabs(id, current, items) end
---@return boolean clicked
function ui.icon_button(id, icon, tooltip) end
function ui.footer(left, right) end
---The scrolling page area.
---@param build fun()
function ui.content(build) end
---@param count integer
---@param build fun() Call `ui.next_column()` between columns.
function ui.columns(count, build) end
function ui.next_column() end
---The next items share one line equally.
---@param count integer
---@param build fun()
function ui.row(count, build) end
---@param title string
---@param icon string
---@param build fun()
---@overload fun(title: string, build: fun())
function ui.card(title, icon, build) end
---A card with a switch in its header. Its controls dim while it is off.
---@param title string
---@param icon string
---@param enabled boolean
---@param build fun()
---@return boolean enabled
function ui.card_toggle(title, icon, enabled, build) end
---A card with a fixed height that scrolls. Height 0 fills the space left.
---@overload fun(title: string, icon: string, build: fun())
---@param title string
---@param icon string
---@param height number
---@param build fun()
function ui.panel(title, icon, height, build) end
---@overload fun(id: string, build: fun())
---@param id string
---@param height number
---@param build fun()
function ui.scroll(id, height, build) end
---Two panes with a divider the user can drag.
---@param id string
---@param direction "side"|"stacked"
---@param ratio number
---@param first fun()
---@param second fun()
---@param height? number
---@return number ratio
function ui.split(id, direction, ratio, first, second, height) end

---@param label string
---@param style? "default"|"accent"|"ghost"|"danger"|"glass"
---@param icon? string
---@return boolean clicked
function ui.button(label, style, icon) end
---@param label string
---@param value boolean
---@return boolean value
---@return boolean changed
function ui.toggle(label, value) end
---@param label string
---@param value boolean
---@return boolean value
---@return boolean changed
function ui.checkbox(label, value) end
---@generic T
---@param label string
---@param current T
---@param value T
---@return T current
---@return boolean clicked
function ui.radio(label, current, value) end
---@param label string
---@param value number
---@param min number
---@param max number
---@param format? string Such as `"%.0f%%"`.
---@return number value
---@return boolean changed
function ui.slider(label, value, min, max, format) end
---@param label string
---@param value integer
---@param min integer
---@param max integer
---@param format? string
---@return integer value
---@return boolean changed
function ui.slider_int(label, value, min, max, format) end
---@param label string
---@param low number
---@param high number
---@param min number
---@param max number
---@param format? string
---@return number low
---@return number high
---@return boolean changed
function ui.range(label, low, high, min, max, format) end
---@param label string
---@param value number
---@param step? number
---@param min? number
---@param max? number
---@param format? string
---@return number value
---@return boolean changed
function ui.number(label, value, step, min, max, format) end
---@param label string
---@param current integer Starts at 1.
---@param items string[]
---@return integer current
---@return boolean changed
function ui.combo(label, current, items) end
---Keeps `set[item] = true` for every item that is picked. Up to 32 items.
---@param label string
---@param set table<string, boolean>
---@param items string[]
---@return boolean changed
function ui.multi_combo(label, set, items) end
---Small switches that wrap, up to 32. Keeps `set[item] = true` for every one that is on.
---@param label string
---@param set table<string, boolean>
---@param items string[]
---@return boolean changed
function ui.chips(label, set, items) end
---A large switch with an icon, for a row of them.
---@param label string
---@param value boolean
---@param icon string
---@param detail? string
---@return boolean value
---@return boolean changed
function ui.tile(label, value, icon, detail) end
---Stars. `most` is 5 if left out.
---@param label string
---@param value integer
---@param most? integer
---@return integer value
---@return boolean changed
function ui.rating(label, value, most) end
---A field that opens all icons, with a search.
---@param label string
---@param icon string
---@return string icon
---@return boolean changed
function ui.icon_picker(label, icon) end
---Floats over the bottom of the window, on glass. Call it after the content.
---@param id string
---@param current integer
---@param items string[]
---@param icons string[]
---@return integer current
---@return boolean changed
function ui.tab_bar(id, current, items, icons) end
---Rings like those of a fitness watch, up to 6. 1 is a full round, more than 1 goes around again.
---@param id string
---@param parts { [1]: string, [2]: number }[]
---@param height? number
function ui.rings(id, parts, height) end
---@param label string
---@param key integer A key code, or -(button + 1) for a mouse button. 0 is none.
---@return integer key
---@return boolean changed
function ui.keybind(label, key) end
---Updates the table in place.
---@param label string
---@param rgba number[] Red, green, blue and alpha from 0 to 1.
---@return boolean changed
function ui.color(label, rgba) end
---@param label string
---@param selected boolean
---@param icon? string
---@return boolean clicked
function ui.selectable(label, selected, icon) end
---@param id string
---@param text string
---@param hint? string
---@return string text
---@return boolean changed
function ui.search(id, text, hint) end
---@param label string
---@param text string
---@param hint? string
---@param options? megui.TextOptions
---@return string text
---@return boolean changed
function ui.input(label, text, hint, options) end
---@param id string
---@param text string
---@param height? number 0 fills the space left.
---@param options? megui.TextOptions
---@return string text
---@return boolean changed
function ui.text_area(id, text, height, options) end

---@param text string
---@param rgba? integer 0xRRGGBBAA
function ui.text(text, rgba) end
function ui.muted(text) end
function ui.heading(text) end
---@param label string
---@param value string
---@param level? megui.Level
function ui.badge(label, value, level) end
function ui.separator() end
function ui.space(height) end
---Small text under the next toggle, checkbox or slider.
function ui.describe(text) end
---Tooltip for the previous item.
function ui.tooltip(text) end
function ui.progress(label, fraction) end
---@param size? number
function ui.spinner(size) end
---@param level megui.Level
---@param title string
---@param text? string
---@param seconds? number
function ui.notify(level, title, text, seconds) end
---A loading screen over the whole window. Leave the fraction out when it is unknown.
---@param title string
---@param status? string
---@param fraction? number
function ui.loading(title, status, fraction) end
---A tree branch. `build` runs while it is open, gets the selection and returns the new one.
---@generic T
---@param label string
---@param icon string
---@param selected T
---@param value T
---@param build fun(selected: T): T?
---@return T selected
function ui.tree(label, icon, selected, value, build) end
---@generic T
---@param label string
---@param icon string
---@param selected T
---@param value T
---@return T selected
---@return boolean clicked
function ui.leaf(label, icon, selected, value) end
---`build` gets the column the user sorted by, or nil. Sort your data, then add rows.
---@param id string
---@param headers string[]
---@param height number
---@param build fun(column: integer?, descending: boolean)
---@overload fun(id: string, headers: string[], build: fun(column: integer?, descending: boolean))
function ui.table(id, headers, height, build) end
---@param selected? boolean
---@return boolean clicked
function ui.table_row(selected) end
---@param text string
---@param level? megui.Level Draws a badge.
function ui.cell(text, level) end
---@overload fun(id: string, build: fun())
---@param id string
---@param height number
---@param build fun()
function ui.log(id, height, build) end
---@param level megui.Level
---@param time string
---@param text string
function ui.log_line(level, time, text) end
---@param label string
---@param value string
---@param change? string
---@param level? megui.Level
---@param history? number[]
function ui.stat(label, value, change, level, history) end
---Leave min and max out to fit the data.
---@param id string
---@param values number[]
---@param height? number
---@param min? number
---@param max? number
function ui.plot_line(id, values, height, min, max) end
---@param id string
---@param values number[]
---@param height? number
---@param min? number
---@param max? number
function ui.plot_bars(id, values, height, min, max) end
function ui.gauge(label, value, fraction) end

---A gear on the previous toggle, checkbox or card that opens more options.
---@param build fun()
function ui.settings(build) end
function ui.open_popup(id) end
---@overload fun(id: string, build: fun())
---@param id string
---@param width number
---@param build fun()
function ui.popup(id, width, build) end
function ui.open_modal(id) end
---@overload fun(id: string, title: string, build: fun())
---@param id string
---@param title string
---@param width number
---@param build fun()
function ui.modal(id, title, width, build) end
---Closes the popup or modal this is called in.
function ui.close_popup() end
---A right-click menu for the previous item.
---@param id string
---@param build fun()
function ui.context_menu(id, build) end

---@param name "ocean"|"violet"|"rose"|"frost"|"crimson"|"eclipse"|"lunar"|"emerald"|"graphite"|"light"
---@return boolean found
function ui.theme(name) end
---@return string[]
function ui.themes() end
---@return string[]
function ui.icons() end
---@param rgba integer 0xRRGGBBAA
---@param gradient_end? integer
function ui.accent(rgba, gradient_end) end
function ui.zoom(factor) end
---"none", one of ui.backgrounds(), or a registered name.
---@param effect string
function ui.background(effect) end
---The names of all backgrounds that are built in.
---@return string[]
function ui.backgrounds() end
---Classic, Space, Nature, Pattern, Tech, Soft, World, Energy or Abstract. Empty when it is not built in.
---@param name string
---@return string
function ui.background_group(name) end
---A field that opens a gallery with moving pictures of all of them.
---@param label string
---@param name string
---@return string name
---@return boolean changed
function ui.background_picker(label, name) end
---How much one sees of the next window and everything in it, from 0 to 1.
---@param opacity number
function ui.window_opacity(opacity) end

---@alias megui.Presence "nothing"|"online"|"away"|"busy"
---A message on the page. With open it has a button that closes it.
---@param title string
---@param text? string
---@param level? "info"|"success"|"warning"|"error"
---@param open? boolean
---@return boolean open
function ui.alert(title, text, level, open) end
---A round picture with the first letters.
---@param name string
---@param size? number
---@param presence? megui.Presence
---@return boolean clicked
function ui.avatar(name, size, presence) end
---Several that overlap, the rest as +3. most 0 shows all.
---@param id string
---@param names string[]
---@param size? number
---@param most? integer
---@return integer? clicked
function ui.avatars(id, names, size, most) end
---A picture with two lines.
---@param name string
---@param detail? string
---@param presence? megui.Presence
function ui.person(name, detail, presence) end
---Where somebody is in a process. One more than the number of items means all done.
---@param id string
---@param current integer Starts at 1.
---@param items string[]
---@return integer current
---@return boolean changed
function ui.steps(id, current, items) end
---The way to this page.
---@param id string
---@param items string[]
---@return integer? clicked
function ui.breadcrumbs(id, items) end
---Page numbers from 1 to count.
---@param id string
---@param page integer
---@param count integer
---@return integer page
---@return boolean changed
function ui.pages(id, page, count) end
---"Ctrl+K" drawn as keys, with a label.
---@param keys string
---@param label? string
function ui.key_caps(keys, label) end
---Holds the place of something that is still loading. Width 0 fills.
---@param kind? "text"|"block"|"person"
---@param width? number
---@param height? number
function ui.skeleton(kind, width, height) end
---For a page or list with nothing in it.
---@param icon string
---@param title string
---@param text? string
---@param height? number
function ui.empty(icon, title, text, height) end
---A line that opens and closes what the function adds.
---@param label string
---@param icon string
---@param open boolean
---@param build fun()
---@return boolean open
---@overload fun(label: string, open: boolean, build: fun()): boolean
function ui.fold(label, icon, open, build) end
---A slider from 0 to 1 that shows how much one can see through.
---@param label string
---@param value number
---@return number value
---@return boolean changed
function ui.opacity(label, value) end
---@param effect string
---@param opacity? number
function ui.window_effect(effect, opacity) end
function ui.animations(enabled) end
---@param disabled boolean
---@param build fun()
function ui.disabled(disabled, build) end
---Keeps the state of equal labels apart, for example in a list.
---@param id string
---@param build fun()
function ui.id(id, build) end
---Hides controls whose label does not contain the text. Call without text to turn it off.
---@param text? string
function ui.filter(text) end
---@return boolean
function ui.item_hovered() end
---@param key string|integer A letter, or a key code.
---@param mods? { ctrl: boolean?, shift: boolean?, alt: boolean?, super: boolean? }
---@return boolean pressed
function ui.shortcut(key, mods) end
---@return string
function ui.key_name(key) end
---@return number seconds
function ui.time() end
---@return number
function ui.fps() end
---@return integer draw_calls
---@return integer primitives
function ui.stats() end
---Saves the value of every control except passwords.
---@return boolean ok
function ui.save_state(path) end
---Each control takes its value the next time it is shown.
---@return boolean ok
function ui.load_state(path) end
---Writes this frame to a PNG file.
---@return boolean ok
function ui.screenshot(path) end
---@return boolean ok
function ui.font(regular_path, bold_path) end
---Used for characters the main font lacks.
---@return boolean ok
function ui.font_fallback(path) end
---24x24 SVG path data, drawn as a stroke.
function ui.register_icon(name, svg_path) end
---Reserves space for a widget you draw yourself. Width 0 fills the space.
---@param id string
---@param width number
---@param height number
---@return megui.Item
function ui.item(id, width, height) end
---@return number x
---@return number y
function ui.mouse() end
function ui.draw_rect(x, y, w, h, radius, rgba) end
function ui.draw_line(x1, y1, x2, y2, thickness, rgba) end
function ui.draw_circle(x, y, radius, rgba) end
---@param x number
---@param y number
---@param size number
---@param rgba integer
---@param text string
---@param bold? boolean
function ui.draw_text(x, y, size, rgba, text, bold) end
function ui.draw_icon(x, y, size, rgba, icon) end
---@param text string
---@param size number
---@param bold? boolean
---@return number
function ui.text_width(text, size, bold) end

---An area with panels that people drag to rearrange.
---@param id string
---@param height? number 0 or nothing fills the space left
---@param build fun()
---@overload fun(id: string, build: fun())
function ui.dock(id, height, build) end
---@class megui.DockOptions
---@field side? "center"|"left"|"right"|"top"|"bottom"|"below"|"float"|"outside" where it goes the first time; "outside" is a separate window
---@field size? number its share of the space
---@field open? boolean give this to show a close button
---@param title string
---@param icon string
---@param options megui.DockOptions
---@param build fun()
---@return boolean open
---@overload fun(title: string, icon: string, build: fun()): boolean
function ui.dock_panel(title, icon, options, build) end
---Brings a panel's tab to the front.
function ui.dock_show(dock, panel) end
---Goes back to the starting layout.
function ui.dock_reset(dock) end
---A button that opens a menu. Fits in a header.
---@param label string
---@param build fun()
function ui.menu(label, build) end
---@param label string
---@param icon? string
---@param shortcut? string only shown, see ui.shortcut
---@return boolean clicked
function ui.menu_item(label, icon, shortcut) end
---Lets people drag the previous item.
---@param type string
---@param payload integer
---@param label? string
---@return boolean dragging
function ui.drag_source(type, payload, label) end
---Lets the previous item accept a drag of this type.
---@param type string
---@return integer? payload when something was dropped
function ui.drop_target(type) end
---Calls the function only for the rows on screen, so a million cost the same as twenty.
---@param id string
---@param height number
---@param count integer
---@param row_height number
---@param row fun(index: integer)
function ui.list(id, height, count, row_height, row) end

---@alias megui.Ease "linear"|"in"|"out"|"in_out"|"back"|"elastic"|"bounce"
---@alias megui.Motion "fade"|"up"|"down"|"left"|"right"|"zoom"|"pop"|"drop"|"bounce"|"elastic"|"shrink"|"rise"|"glide"

---Follows the target smoothly. Call it every frame with the same id.
---@param id string
---@param target number
---@param seconds? number
---@param ease? megui.Ease
---@return number
function ui.animate(id, target, seconds, ease) end
---@param id string
---@param target integer 0xRRGGBBAA
---@param seconds? number
---@param ease? megui.Ease
---@return integer
function ui.animate_color(id, target, seconds, ease) end
---@param id string
---@param target number
---@param stiffness? number
---@param damping? number
---@return number
function ui.spring(id, target, stiffness, damping) end
---@param ease megui.Ease
---@param t number
---@return number
function ui.ease(ease, t) end
---0 to 1, again and again.
---@return number
function ui.loop(seconds) end
---0 to 1 and back.
---@return number
function ui.pulse(seconds) end
---@param keys number[] time, value, time, value and so on
---@param time number
---@param ease? megui.Ease
---@return number
function ui.keyframes(keys, time, ease) end
---What the function draws enters like this when it first appears, or appears again.
---@param id string
---@param kind megui.Motion
---@param seconds? number
---@param delay? number
---@param build fun()
---@overload fun(id: string, kind: megui.Motion, build: fun())
function ui.motion(id, kind, seconds, delay, build) end
function ui.replay(id) end
---Cards enter one after another on every page change. Seconds 0 turns it off.
---@param kind megui.Motion
---@param seconds? number
---@param stagger? number
function ui.page_motion(kind, seconds, stagger) end
---Moves, scales and fades what the function draws. Clicks still use the unmoved place.
---@param x number
---@param y number
---@param scale number
---@param opacity number
---@param build fun()
function ui.group(x, y, scale, opacity, build) end
---Makes accent colors and effects glow. 0 is off and 1 is strong.
---@param strength number
---@param radius? number
function ui.bloom(strength, radius) end
---How much the next draw calls glow, from 0 to 1. Nothing is automatic.
---@param amount? number
function ui.emission(amount) end
---On the previous item or card.
---@param effect "glow"|"edge"|"shine"|"pulse"|"ripple"
---@param strength? number
function ui.effect(effect, strength) end
---Plays once, at the mouse if you give no place.
---@param kind "confetti"|"sparks"|"ring"
---@param x? number
---@param y? number
function ui.burst(kind, x, y) end
---@param text string
---@param effect "shimmer"|"wave"|"rainbow"|"type"|"gradient"
---@param size? number
function ui.text_effect(text, effect, size) end
---Adds a background of your own: vec3 effect(vec2 uv, float aspect, float time)
---@param name string
---@param shader string
---@return boolean ok
---@return string? error
function ui.register_effect(name, shader) end

---1 to 4 numbers, such as a position. Drag sideways, or click to type. Updates the table.
---@param label string
---@param values number[]
---@param step? number
---@param format? string
---@return boolean changed
function ui.vector(label, values, step, format) end
---@param label string
---@param value number
---@param min number
---@param max number
---@param format? string
---@return number value
---@return boolean changed
function ui.knob(label, value, min, max, format) end
---@param label string
---@param value number
---@param min number
---@param max number
---@param height? number
---@param format? string
---@return number value
---@return boolean changed
function ui.slider_vertical(label, value, min, max, height, format) end
---@param label string
---@param year integer
---@param month integer
---@param day integer
---@return integer year
---@return integer month
---@return integer day
---@return boolean changed
function ui.date(label, year, month, day) end
---A text field that offers matching items while people type.
---@param label string
---@param text string
---@param items string[]
---@param hint? string
---@return string text
---@return boolean changed
function ui.input_suggest(label, text, items, hint) end

---Axes, a legend and a tooltip around the `series` the function adds. Drag to pan, wheel to zoom (with Ctrl on pages that scroll), double-click to fit.
---@param id string
---@param height number
---@param options { fixed: boolean?, no_legend: boolean? }
---@param build fun()
---@overload fun(id: string, build: fun())
---@overload fun(id: string, height: number, build: fun())
function ui.chart(id, height, options, build) end
---Equal min and max fit the data.
---@param label? string
---@param min? number
---@param max? number
---@param format? string
function ui.axis_x(label, min, max, format) end
---@param label? string
---@param min? number
---@param max? number
---@param format? string
function ui.axis_y(label, min, max, format) end
---Without `x` the values are at 0, 1, 2 and so on. The color is picked for you.
---@param kind "line"|"area"|"bars"|"scatter"
---@param name string
---@param y number[]
---@param x? number[]
---@param color? integer
function ui.series(kind, name, y, x, color) end
---@param id string
---@param parts { [1]: string, [2]: number }[]
---@param height? number
function ui.donut(id, parts, height) end
---Rows with the same length. Equal min and max fit the data.
---@param id string
---@param rows number[][]
---@param height? number
---@param min? number
---@param max? number
function ui.heatmap(id, rows, height, min, max) end
---A table cell with a control in it.
---@param build fun()
function ui.cell_control(build) end
---For the rows that follow.
---@param height number
function ui.table_row_height(height) end
---Ctrl+click, Shift+click and Ctrl+A for any list or table. Call it for each item:
---`ui.multi_select("files", ui.table_row(chosen[i]), i, chosen, #files)`. Updates the table.
---@param id string
---@param clicked boolean
---@param index integer
---@param selected table<integer, boolean>
---@param count integer
---@return boolean changed
function ui.multi_select(id, clicked, index, selected, count) end

---An endless area people pan and zoom. Any control works inside, see `canvas_item`. Updates the view. Height 0 fills the space left.
---@param id string
---@param height number
---@param view { x: number?, y: number?, zoom: number? }
---@param build fun()
---@overload fun(id: string, view: table, build: fun())
function ui.canvas(id, height, view, build) end
---Places what follows on the canvas.
function ui.canvas_item(x, y, width) end
---Turns a canvas position into one for the `draw_` functions.
---@return number x
---@return number y
function ui.canvas_point(x, y) end
---@return number x
---@return number y
function ui.canvas_mouse() end
---A node editor: add each `node`, then each `node_link`. Returns the pins the user connected.
---@param id string
---@param height number
---@param build fun()
---@return integer? from
---@return integer? to
---@overload fun(id: string, build: fun()): integer?, integer?
function ui.nodes(id, height, build) end
---Pins and any controls. `x, y, deleted = ui.node(1, "Mix", "layers", x, y, 180, function() ... end)`
---@param node integer
---@param title string
---@param icon string
---@param x number
---@param y number
---@param width number
---@param build fun()
---@return number x
---@return number y
---@return boolean deleted by the user
---@overload fun(node: integer, title: string, icon: string, x: number, y: number, build: fun()): number, number, boolean
function ui.node(node, title, icon, x, y, width, build) end
---@param pin integer
---@param label string
---@param color? integer
function ui.node_input(pin, label, color) end
---@param pin integer
---@param label string
---@param color? integer
function ui.node_output(pin, label, color) end
---@param link integer
---@param from integer
---@param to integer
---@return boolean removed by the user: remove it from your list
function ui.node_link(link, from, to) end
---@param node integer
---@return boolean
function ui.node_selected(node) end
---Right after `nodes`: shows every node.
function ui.nodes_fit() end
---Pairs of x and y from 0 to 1, sorted by x. Double-click adds one, right-click removes one. Updates the table.
---@param label string
---@param points number[][]
---@param height? number
---@return boolean changed
function ui.curve(label, points, height) end
---@param points number[][]
---@param x number
---@return number
function ui.curve_at(points, x) end
---Times are seconds. Add `track`, `clip` and `track_key`.
---@param id string
---@param time number
---@param length number
---@param height number
---@param build fun()
---@return number time
---@return boolean changed
---@overload fun(id: string, time: number, length: number, build: fun()): number, boolean
function ui.timeline(id, time, length, height, build) end
---@param label string
---@param icon? string
function ui.track(label, icon) end
---@param label string
---@param from number
---@param to number
---@param color? integer
---@return number from
---@return number to
---@return boolean changed
function ui.clip(label, from, to, color) end
---@param id string
---@param time number
---@return number time
---@return boolean changed
function ui.track_key(id, time) end

---A menu inside a menu or popup.
---@param label string
---@param icon string
---@param build fun()
---@overload fun(label: string, build: fun())
function ui.submenu(label, icon, build) end
---@param label string
---@param value boolean
---@param shortcut? string
---@return boolean value
---@return boolean changed
function ui.menu_check(label, value, shortcut) end
---A searchable list of everything your app can do. Ctrl+K opens it. Call it every frame, outside windows, and add a `command` for each entry.
---@param hint string
---@param build fun()
---@overload fun(build: fun())
function ui.palette(hint, build) end
---@param label string
---@param icon? string
---@param shortcut? string
---@return boolean chosen run it
function ui.command(label, icon, shortcut) end
function ui.open_palette() end
---Takes back the last drag, click or stretch of typing. The control then reports a change.
---@return boolean done
function ui.undo() end
---@return boolean done
function ui.redo() end
---@return boolean
function ui.can_undo() end
---@return boolean
function ui.can_redo() end
---Ctrl+Z, Ctrl+Y and Ctrl+Shift+Z for every control. Call it every frame.
function ui.undo_keys() end
---@param text string
---@return string? link the address of a link that was clicked
function ui.markdown(text) end
---A window with speed, shapes and a picker for controls. Call it outside other windows.
---@param open? boolean
---@return boolean open
function ui.inspector(open) end
---Controls for every color and size of the theme, and a button that copies them as code.
---@return boolean changed
function ui.theme_editor() end
---@alias megui.LookPart "theme"|"accent"|"colors"|"size"|"shape"|"glass"|"motion"|"sound"|"share"
---Controls with which the people who use your program change its look. What they choose stays on top of your own theme. No parts = all.
---@param ... megui.LookPart
---@return boolean changed
function ui.look(...) end
---A small palette button that shows the controls of `ui.look` in a popup.
---@param ... megui.LookPart
---@return boolean changed
function ui.look_button(...) end
---Call it once before the app starts: restores what the user chose, and saves each change.
---`ui.look_file(ui.user_file("My app", "look.txt"))`
---@param path string
function ui.look_file(path) end
---Offers only these themes in `ui.look`.
---@param ... string
function ui.look_themes(...) end
---What the user chose as text, to store it yourself. Empty when nothing was changed.
---@return string
function ui.look_text() end
---@param text string
---@return boolean ok
function ui.look_apply(text) end
---Back to the look of the program.
function ui.look_reset() end
---A path in the settings folder of the current user. The folder is made if needed.
---@param app string
---@param name string
---@return string
function ui.user_file(app, name) end

---@alias megui.Metric "window_radius"|"card_radius"|"field_radius"|"font_size"|"row_height"|"padding"|"gap"|"glass"|"glow"|"solid"|"smoothing"|"border_width"|"shadow"|"popup_radius"|"button_radius"|"switch_radius"|"check_radius"|"knob_radius"|"knob_size"|"track_height"|"scrollbar"|"header_height"|"icon_stroke"|"motion_speed"|"bounce"|"liquid"|"glass_blur"|"glass_refraction"|"glass_dispersion"|"glass_highlight"|"glass_depth"|"glass_light"
---@alias megui.Color "background"|"background2"|"window"|"sidebar"|"card"|"field"|"border"|"text"|"text_dim"|"text_faint"|"accent"|"accent2"|"on_accent"|"danger"|"success"|"warning"|"shadow"
---@alias megui.SoundEvent "hover"|"type"|"slide"|"click"|"tab"|"on"|"off"|"open"|"close"|"info"|"success"|"warning"|"error"
---@alias megui.Wave "sine"|"triangle"|"square"|"saw"|"noise"
---Changes a size of the theme, or returns it when there is no value.
---@param metric megui.Metric
---@param value? number
---@return number?
function ui.theme_metric(metric, value) end
---Changes a color of the theme, or returns it when there is none given.
---@param slot megui.Color
---@param rgba? integer
---@return number?
function ui.theme_color(slot, rgba) end
---Keeps the current look as a theme with this name.
---@param name string
---@return boolean
function ui.theme_add(name) end
---@param path string
---@return boolean
function ui.theme_save(path) end
---@param path string
---@return boolean
function ui.theme_load(path) end
---Changes the look of only what the function draws: ui.styled({ accent = 0xFF8800FF, button_radius = 12 }, fn)
---@param changes table<megui.Color|megui.Metric, number>
---@param build fun()
function ui.styled(changes, build) end
---The radii of the next window, card, button or shape.
---@param top_left number
---@param top_right number
---@param bottom_right number
---@param bottom_left number
function ui.corners(top_left, top_right, bottom_right, bottom_left) end
---A sheet of liquid glass. With a height, its controls stand in one line, like a toolbar.
---@param id string
---@param height? number
---@param build fun()
---@overload fun(id: string, build: fun())
function ui.glass(id, height, build) end
---@param x number
---@param y number
---@param width number
---@param height number
---@param radius number
---@param tint integer
function ui.draw_glass(x, y, width, height, radius, tint) end
---Two shapes that flow together like drops when they are closer than blend.
---@param a number[] x, y, width, height
---@param b number[]
---@param radius number
---@param blend number
---@param tint integer
function ui.draw_glass_pair(a, b, radius, blend, tint) end
---Only the light on the edge of glass.
---@param x number
---@param y number
---@param width number
---@param height number
---@param radius number
---@param strength? number
function ui.draw_rim(x, y, width, height, radius, strength) end
---The controls play sounds. 0 is off, which is how it starts.
---@param volume number
function ui.ui_sounds(volume) end
---Another sound for something people do. "" is silence, nil the usual one.
---@param event megui.SoundEvent
---@param sound? string
function ui.ui_sound(event, sound) end
---What happened in the last frame, for your own audio engine.
---@return megui.SoundEvent?
function ui.ui_event() end
---Plays a built-in sound or one of your own.
---@param sound string
---@param volume? number
---@param pitch? number
---@param pan? number -1 left to 1 right
---@return integer? number nil if there is no such sound
function ui.play(sound, volume, pitch, pan) end
---Repeats it until ui.stop_sound.
---@param sound string
---@param volume? number
---@param pitch? number
---@param pan? number
---@return integer? number
function ui.play_loop(sound, volume, pitch, pan) end
---@param number integer
---@param volume number
---@param pitch? number
---@param pan? number
function ui.set_sound(number, volume, pitch, pan) end
---Without a number it stops everything.
---@param number? integer
---@param fade_seconds? number
function ui.stop_sound(number, fade_seconds) end
---@param number? integer
---@return boolean
function ui.is_playing(number) end
---@param volume number
function ui.sound_volume(volume) end
---A WAV file.
---@param name string
---@param path string
---@return boolean
function ui.load_sound(name, path) end
---Samples from -1 to 1. With 2 channels: left, right, left, right.
---@param name string
---@param samples number[]
---@param channels? integer
---@param rate? integer
---@return boolean
function ui.create_sound(name, samples, channels, rate) end
---A tone that slides from one pitch to another and fades away.
---@param name string
---@param wave megui.Wave
---@param from_hz number
---@param to_hz number
---@param seconds number
---@param volume? number
---@return boolean
function ui.create_tone(name, wave, from_hz, to_hz, seconds, volume) end
---@return number left
---@return number right
function ui.sound_level() end
---@param bands integer
---@return number[] each 0 to 1, from low to high
function ui.sound_spectrum(bands) end
---Bars that move with the sound.
---@param id string
---@param bands? integer
---@param height? number
function ui.visualizer(id, bands, height) end

---One of a few choices, side by side, up to 12.
---@param label string
---@param current integer Starts at 1.
---@param items string[]
---@return integer current
---@return boolean changed
function ui.segmented(label, current, items) end
---A code of digits, one box for each. It is never saved.
---@param label string
---@param code string
---@param digits? integer
---@param options? { password: boolean, read_only: boolean }
---@return string code
---@return boolean changed
function ui.pin(label, code, digits, options) end
---A password with a button that shows it, and how good it is. It is never saved.
---@param label string
---@param text string
---@param hint? string
---@return string text
---@return boolean changed
function ui.password(label, text, hint) end
---@param password string
---@return integer strength 0 is empty, 1 is easy to guess, 4 is very good.
function ui.password_strength(password) end
---@param label string
---@param hour integer 0 to 23
---@param minute integer
---@return integer hour
---@return integer minute
---@return boolean changed
function ui.clock(label, hour, minute) end
---Like ui.date, but the month is always open.
---@param label string
---@param year integer
---@param month integer
---@param day integer
---@return integer year
---@return integer month
---@return integer day
---@return boolean changed
function ui.calendar(label, year, month, day) end
---From -1 to 1, up is 1. It goes back to 0 when it is let go: x, y = ui.joystick("Move", x, y)
---@param label string
---@param x? number
---@param y? number
---@param size? number
---@return number x
---@return number y
---@return boolean changed
function ui.joystick(label, x, y, size) end
---A button that has to be held, for what cannot be undone. True when it was held long enough.
---@param label string
---@param icon? string
---@param seconds? number
---@param accent? boolean
---@return boolean
function ui.hold(label, icon, seconds, accent) end
---A message in a chat.
---@param text string
---@param mine? boolean
---@param name? string
---@param time? string
function ui.bubble(text, mine, name, time) end
---Days, hours, minutes and seconds that are left.
---@param label string
---@param seconds number
function ui.countdown(label, seconds) end
---A line that runs through, in pixels a second. It waits while the mouse is on it.
---@param id string
---@param text string
---@param speed? number
function ui.ticker(id, text, speed) end
---What happened, one below the other: "Title | detail | time". current is the one that is going on.
---@param id string
---@param items string[]
---@param current? integer
function ui.activity(id, items, current) end
---A plan to choose. With a badge it stands out, and an item that begins with - is not in it. True when its button was clicked.
---@param label string
---@param price string
---@param items string[]
---@param per? string
---@param button? string
---@param badge? string
---@return boolean
function ui.price(label, price, items, per, button, badge) end
---A QR code for up to 666 bytes.
---@param label string
---@param text string
---@param size? number
function ui.qr(label, text, size) end
---Questions that open: open = ui.faq("Help", { { "How?", "Like this" } }, open)
---@param label string
---@param questions string[][]
---@param open? integer
---@return integer? open
---@return boolean changed
function ui.faq(label, questions, open) end
---A bar that shows what was lost, and beats when little is left.
---@param label string
---@param value number
---@param most? number
---@param icon? string
---@param style? "auto"|"accent"|"accent2"|"parts"
function ui.health(label, value, most, icon, style) end
---An inventory. "" is an empty place.
---@param label string
---@param icons string[]
---@param selected? integer
---@param counts? integer[]
---@param columns? integer
---@return integer? selected
---@return boolean changed
function ui.slots(label, icons, selected, counts, columns) end
---A number between - and +.
---@param label string
---@param value number
---@param min? number
---@param max? number
---@param step? number
---@param format? string
---@return number
---@return boolean changed
function ui.stepper(label, value, min, max, step, format) end
---A heart that pops. Without a count it shows no number.
---@param label string
---@param on boolean
---@param count? integer
---@param icon? string
---@return boolean
---@return boolean changed
function ui.like(label, on, count, icon) end
---One of several colors, each 0xRRGGBBAA.
---@param label string
---@param index integer
---@param colors integer[]
---@return integer
---@return boolean changed
function ui.swatches(label, index, colors) end
---A direction: 0 is north, 90 is east. With Shift in steps of 15.
---@param label string
---@param degrees number
---@param size? number
---@return number
---@return boolean changed
function ui.compass(label, degrees, size) end
---How full a battery is.
---@param label string
---@param percent number
---@param charging? boolean
function ui.battery(label, percent, charging) end
---The buttons and the time of a song, in seconds. You play it.
---@param id string
---@param title string
---@param artist string
---@param position number
---@param length number
---@param playing boolean
---@return number position
---@return boolean playing
---@return "play"|"back"|"next"|"seek"|nil action
function ui.player(id, title, artist, position, length, playing) end
---Words of somebody.
---@param text string
---@param who? string
function ui.quote(text, who) end
---Colored code with a button that copies it. True when it was copied.
---@param label string
---@param code string
---@return boolean
function ui.code_box(label, code) end
---Cards to swipe through, each "icon | title | text".
---@param label string
---@param index integer
---@param cards string[]
---@param height? number
---@return integer
---@return boolean changed
function ui.carousel(label, index, cards, height) end
---A drum to turn, as on phones.
---@param label string
---@param index integer
---@param items string[]
---@param height? number
---@return integer
---@return boolean changed
function ui.wheel(label, index, items, height) end
---A number with its history. A change that begins with - is red.
---@param label string
---@param value string
---@param change string
---@param history number[]
function ui.trend(label, value, change, history) end
---A solid body to turn with the mouse.
---@param label string
---@param shape "sphere"|"cube"|"gem"|"pyramid"|"torus"|"cylinder"|"knot"|"wave"
---@param turn? number
---@param style? "wire"|"dots"|"both"|"bold"
---@param height? number
---@return number degrees
---@return boolean changed
function ui.model(label, shape, turn, style, height) end
---What is drawn inside is cut to a shape. Options: round (0 to 100), left, top, right and bottom (it fades out there), percent.
---@param shape "none"|"round"|"ellipse"|"diamond"|"hexagon"|"star"|"heart"|"slant"|"arch"|"ticket"
---@param options? table
---@param build fun()
---@overload fun(shape: string, build: fun())
function ui.mask(shape, options, build) end
---Nothing listens before this or ui.microphone_button. Nothing is stored or sent.
---@param on boolean
---@return boolean
function ui.microphone(on) end
---Whether it listens.
---@return "off"|"starts"|"on"|"refused"|"missing"
function ui.microphone_state() end
---0 to 1, as loud as people hear it.
---@return number
function ui.microphone_level() end
---True while somebody speaks, also in the short pauses between words.
---@return boolean
function ui.microphone_speaking() end
---From which level on it counts as speaking (0.16), and how much louder it is made (1).
---@param gate? number
---@param gain? number
function ui.microphone_tune(gate, gain) end
---What was heard since the last call: one channel, 48000 samples in a second, -1 to 1.
---@param most? integer
---@return number[]
function ui.microphone_read(most) end
---Each 0 to 1, from low to high.
---@param bands? integer
---@return number[]
function ui.microphone_spectrum(bands) end
---Switches the microphone, fills with the voice, and says why when it cannot listen.
---@param label string
---@param on boolean
---@param round? boolean
---@return boolean
---@return boolean changed
function ui.microphone_button(label, on, round) end
---Shows who speaks. The level goes from 0 to 1; without one it is the microphone of this computer. True while they speak.
---@param label string
---@param detail? string
---@param level? number
---@param style? "ring"|"orb"|"bars"|"line"
---@param height? number
---@return boolean
function ui.voice(label, detail, level, style, height) end
---Nature, Work and so on. Yours for themes the program added.
---@param theme string
---@return string
function ui.theme_group(theme) end
---What backgrounds that react to music hear, 0 to 1. Below 0 they listen by themselves.
---@param level number
function ui.background_music(level) end
---How bright things bleed, see ui.bloom_presets.
---@param name string
---@return boolean
function ui.bloom_preset(name) end
---All of them.
---@return string[]
function ui.bloom_presets() end
---What glass looks like, see ui.glass_presets.
---@param name string
---@return boolean
function ui.glass_preset(name) end
---All of them.
---@return string[]
function ui.glass_presets() end
---Several qualities of one thing: ui.radar("Skills", { { "Speed", 3 }, { "Power", 5 }, { "Luck", 2 } })
---@param label string
---@param parts table[]
---@param height? number
---@param most? number 0 is the largest one.
function ui.radar(label, parts, height, most) end
---Vertical sliders side by side, which change values. A double click goes to the middle.
---@param label string
---@param names string[]
---@param values number[]
---@param min? number
---@param max? number
---@param height? number
---@return boolean changed
function ui.equalizer(label, names, values, min, max, height) end
---Moving bars for levels from 0 to 1. Without them it shows what MeGUI plays right now.
---@param label string
---@param levels? number[]
---@param height? number
---@param style? "bars"|"mirror"|"line"|"dots"
function ui.levels(label, levels, height, style) end
---@return string text "" when there is none.
function ui.clipboard() end
---@param text string
function ui.set_clipboard(text) end
---In the browser. Only https:// and http://
---@param address string
---@return boolean
function ui.open_link(address) end
---Other sounds for all controls at once, see ui.sound_packs.
---@param name string
---@return boolean
function ui.sound_pack(name) end
---@return string[]
function ui.sound_packs() end
---The sounds that are there without a file.
---@return { name: string, group: string }[]
function ui.sounds() end
---Music or the sound of a place, over and over. "" is silence. The same name again only changes the volume.
---@param name string
---@param volume? number
---@return boolean
function ui.soundtrack(name, volume) end
---@return { name: string, group: string, about: string }[]
function ui.soundtracks() end
---The forms and blocks that are built in. whole is a whole form, everything else is a block to put into one.
---@return { name: string, group: string, about: string, whole: boolean }[]
function ui.presets() end
---The text of a preset, for ui.Form.parse or form:insert.
---@param name string
---@return string?
function ui.preset(name) end
---The theme that is used now, as the text of a theme file.
---@return string
function ui.theme_text() end
---Adds the text of a theme file to the themes.
---@param name string
---@param text string
---@return boolean
function ui.theme_parse(name, text) end

---A user interface from a file. Draw it in the designer, then ask for its controls by name.
---@class megui.Form
---@field name string
ui.Form = {}
---Reads a file made with the designer. An error says what is wrong with it.
---@param path string
---@return megui.Form
function ui.Form.load(path) end
---Takes the form out of a program in any language, or draws what that program asks for.
---@param name string
---@param code string
---@return megui.Form
function ui.Form.from_code(name, code) end
---Reads the text of such a file.
---@param name string
---@param source string
---@return megui.Form
function ui.Form.parse(name, source) end
---Opens the app window for the form. The options are those of ui.run. Saving the file in the designer changes the running program at once.
---@param options table
---@param frame fun()
---@overload fun(self: megui.Form, frame: fun())
function ui.Form:run(options, frame) end
---The form as a window, which fills the app or floats in it. Returns how many controls reported something.
---@param fill? boolean
---@return integer
function ui.Form:window(fill) end
---The form inside the current window.
---@return integer
function ui.Form:show() end
---Takes over changes of the file. Call it every frame; run does.
---@return boolean
function ui.Form:live() end
---The size of its window.
---@return number width
---@return number height
function ui.Form:size() end
---@return string
function ui.Form:title() end
---The names of all its controls.
---@return string[]
function ui.Form:controls() end
---What an event of the control is about: click, switch, number, range, choice, choices, text, date, color, or "" when it has none.
---@param control string
---@return string
function ui.Form:gives(control) end
---Whether the control was clicked, or changed by the user, in this frame.
---@param control string
---@return boolean
function ui.Form:event(control) end
---The names of all controls with an event in this frame.
---@return string[]
function ui.Form:events() end
---@param control string
---@return boolean
function ui.Form:on(control) end
---Choices count from 0. part: 0 and 1 of a range, 0 to 2 of a date, 0 to 3 of a color.
---@param control string
---@param part? integer
---@return number
function ui.Form:number(control, part) end
---What is typed or chosen, or the label of the control.
---@param control string
---@return string
function ui.Form:text(control) end
---False when there is no such control, or no such choice.
---@param control string
---@param value string|number|boolean
---@param part? integer
---@return boolean
function ui.Form:set(control, value, part) end
---A property as it is in the file: text, items, enabled, max ...
---@param control string
---@param property string
---@return string
function ui.Form:property(control, property) end
---@param control string
---@param property string
---@param value string|number|boolean
---@return boolean
function ui.Form:set_property(control, property, value) end
---@param control string
---@param on? boolean
---@return boolean
function ui.Form:enable(control, on) end
---@param control string
---@param on? boolean
---@return boolean
function ui.Form:visible(control, on) end
---Where the control was drawn: x, y, width, height. Nothing when it is not visible.
---@param control string
---@return number? x
---@return number? y
---@return number? width
---@return number? height
function ui.Form:rect(control) end
---@param path string
---@return boolean
function ui.Form:save(path) end
---The text of the file.
---@return string
function ui.Form:source() end
---The designer for this form, as a window that fills the app. True when the user saved.
---@return boolean
function ui.Form:designer() end
---How much one sees of the whole form, from 0 to 1. Controls have the property "opacity", from 0 to 100.
---@param opacity number
---@return boolean
function ui.Form:set_opacity(opacity) end
---Lets up to 3 others work on this form. What is sent is not encrypted: use it in networks you trust.
---@param your_name string
---@param port? integer 0 is automatic.
---@param this_computer? boolean Only programs on this computer can join.
---@return string invitation
function ui.Form:host(your_name, port, this_computer) end
---Replaces this form by the one of the host as soon as it is connected, see sharing. False when that is no invitation.
---@param invitation string
---@param your_name string
---@return boolean
function ui.Form:join(invitation, your_name) end
---When the host leaves it ends for everybody. All keep the form.
function ui.Form:leave() end
---@return "off"|"connecting"|"hosting"|"joined" state
---@return string message Why it ended or did not work.
function ui.Form:sharing() end
---Everybody in the form, you too, and what they are editing.
---@return { name: string, doing: string }[]
function ui.Form:members() end
---The lines of a list, drop-down, table or chart. In a table the cells are separated by |, and the first line is the header.
---@param control string
---@param lines string[]
---@return boolean
function ui.Form:items(control, lines) end
---Text from outside as one line or cell: without line breaks, | and ##, which mean something there.
---@param text string
---@return string
function ui.Form.line(text) end
---Puts the controls of another form or of a preset into this one, inside of the card or tabs into. Returns how many.
---@param text string
---@param into? string
---@param x? number
---@param y? number
---@return integer
function ui.Form:insert(text, into, x, y) end
---The names of the animations made in MeGUI Hub.
---@return string[]
function ui.Form:animations() end
---Plays an animation from its start, or backwards from where it is. False when there is none with this name.
---@param animation string
---@param back? boolean
---@return boolean
function ui.Form:play(animation, back) end
---Everything goes back to how it was. Without a name it stops all.
---@param animation? string
---@return boolean
function ui.Form:stop(animation) end
---The animation stands still at that time.
---@param animation string
---@param seconds number
---@return boolean
function ui.Form:seek(animation, seconds) end
---@param animation? string
---@return boolean
function ui.Form:playing(animation) end
---The page that is shown, when the file is a project with pages. A control of a page is called "page/control".
---@return string
function ui.Form:page() end
---@return string[]
function ui.Form:pages() end
---Shows a page. Controls with the property goes do this by themselves.
---@param page string
---@return boolean
function ui.Form:go(page) end
---@return boolean
function ui.Form:back() end

return ui
