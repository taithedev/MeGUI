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
---@field test table Headless mode for tests: start, stop, frame, mouse, button, key, char.
local ui = {}

---Opens a window and calls `frame` until it is closed. The options can be left out.
---@param title string
---@param width integer
---@param height integer
---@param options { system_frame: boolean?, fixed_size: boolean?, no_vsync: boolean?, hidden: boolean?, power_save: boolean?, single_window: boolean? }
---@param frame fun()
---@overload fun(title: string, width: integer, height: integer, frame: fun())
function ui.run(title, width, height, options, frame) end
---Closes the app after this frame.
function ui.quit() end

---A window. Without a size it fills the app.
---@param title string
---@param width number
---@param height number
---@param options { no_move: boolean?, no_resize: boolean?, no_shadow: boolean? }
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
---@param style? "default"|"accent"|"ghost"|"danger"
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
---@param effect "none"|"aurora"|"silk"|"eclipse"|"stars"|"particles"|"snow"|"lights"
function ui.background(effect) end
---@param effect "none"|"aurora"|"silk"|"eclipse"|"stars"|"particles"|"snow"|"lights"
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
---@alias megui.Motion "fade"|"up"|"down"|"left"|"right"|"zoom"|"pop"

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

return ui
