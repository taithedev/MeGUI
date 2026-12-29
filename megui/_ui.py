from __future__ import annotations

import builtins
import datetime
import os
from ctypes import byref, c_char_p, c_float, c_int, c_ubyte, c_uint, create_string_buffer
from typing import Any, Callable, Iterable, Iterator, Literal, Mapping, NamedTuple, Optional, Sequence, TypeVar, Union

from . import _library
from . import _native as n

_lib = n.load(_library.find())
T = TypeVar("T")
Path = Union[str, "os.PathLike[str]"]
Level = Literal["info", "success", "warning", "error"]
Presence = Literal["nothing", "online", "away", "busy"]
Sharing = Literal["off", "connecting", "hosting", "joined"]
Style = Literal["default", "accent", "ghost", "danger", "glass"]
Side = Literal["center", "left", "right", "top", "bottom", "below", "float", "outside"]
Ease = Literal["linear", "in", "out", "in_out", "back", "elastic", "bounce"]
Series = Literal["line", "area", "bars", "scatter"]
Motion = Literal["fade", "up", "down", "left", "right", "zoom", "pop", "drop", "bounce", "elastic", "shrink", "rise", "glide"]
Effect = Literal["glow", "edge", "shine", "pulse", "ripple", "breathe", "neon", "rainbow", "chase", "rings", "sparkle", "orbit",
                 "dash", "corners", "scan", "embers", "bubbles", "electric", "spotlight", "burst"]

_LEVELS = {"info": 0, "success": 1, "warning": 2, "error": 3}
_PRESENCE = {"nothing": 0, "online": 1, "away": 2, "busy": 3}
_SKELETONS = {"text": 0, "block": 1, "person": 2}
_SHARING = ("off", "connecting", "hosting", "joined")
_STYLES = {"default": 0, "accent": 1, "ghost": 2, "danger": 3, "glass": 4}
_SIDEBARS = {"full": 0, "stacked": 1, "icons": 2}
_SIDES = {"center": 0, "left": 1, "right": 2, "top": 3, "bottom": 4, "below": 5, "float": 6, "outside": 7}
_EASES = {"linear": 0, "in": 1, "out": 2, "in_out": 3, "back": 4, "elastic": 5, "bounce": 6}
_MOTIONS = {"fade": 0, "up": 1, "down": 2, "left": 3, "right": 4, "zoom": 5, "pop": 6, "drop": 7, "bounce": 8, "elastic": 9, "shrink": 10, "rise": 11, "glide": 12}

_SERIES = {"line": 0, "area": 1, "bars": 2, "scatter": 3}

_METRICS = {"window_radius": 0, "card_radius": 1, "field_radius": 2, "font_size": 3, "row_height": 4, "padding": 5, "gap": 6, "glass": 7, "glow": 8, "solid": 9, "smoothing": 10, "border_width": 11, "shadow": 12, "popup_radius": 13, "button_radius": 14, "switch_radius": 15, "check_radius": 16, "knob_radius": 17, "knob_size": 18, "track_height": 19, "scrollbar": 20, "header_height": 21, "icon_stroke": 22, "motion_speed": 23, "bounce": 24, "liquid": 25, "glass_blur": 26, "glass_refraction": 27, "glass_dispersion": 28, "glass_highlight": 29, "glass_depth": 30, "glass_light": 31}
_COLORS = {"background": 0, "background2": 1, "window": 2, "sidebar": 3, "card": 4, "field": 5, "border": 6, "text": 7, "text_dim": 8, "text_faint": 9, "accent": 10, "accent2": 11, "on_accent": 12, "danger": 13, "success": 14, "warning": 15, "shadow": 16}
_EVENTS = {"hover": 0, "type": 1, "slide": 2, "click": 3, "tab": 4, "on": 5, "off": 6, "open": 7, "close": 8, "info": 9, "success": 10, "warning": 11, "error": 12}
_WAVES = {"sine": 0, "triangle": 1, "square": 2, "saw": 3, "noise": 4}

_HEALTH = {"auto": 0, "accent": 1, "accent2": 2, "parts": 3}
_BARS = {"bars": 0, "mirror": 1, "line": 2, "dots": 3}

_running = False
_changed = False


def _pick(options: dict[str, int], name: str) -> int:
    try:
        return options[name]
    except KeyError:
        raise ValueError(f"{name!r} is not one of {', '.join(options)}") from None


def _c(text: Any) -> bytes:
    return str(text).encode("utf-8", "replace")


def _s(value: Optional[bytes]) -> str:
    return (value or b"").decode("utf-8", "replace")


def _strings(items: Sequence[Any]):
    return (c_char_p * max(1, len(items)))(*[_c(i) for i in items])


def _floats(values: Iterable[float]):
    values = tuple(values)
    return (c_float * max(1, len(values)))(*values), len(values)


def _did(result: int) -> bool:
    global _changed
    _changed = result != 0
    return _changed


class _Part:
    """A part of the page, for ``with``. It closes that part at the end of the block."""

    __slots__ = ("_end", "_value")

    def __init__(self, end: Optional[Callable[[], None]], value: Any = None):
        self._end, self._value = end, value

    def __enter__(self) -> Any:
        return self._value

    def __exit__(self, *_: Any) -> None:
        if self._end:
            self._end()


def _maybe(is_open: int, end: Callable[[], None]) -> _Part:
    return _Part(end if is_open else None, is_open != 0)


# ---- app ------------------------------------------------------------------------


def run(title: str, width: int, height: int, *, system_frame: bool = False, fixed_size: bool = False, vsync: bool = True, hidden: bool = False, power_save: bool = False, single_window: bool = False, gamepad: bool = True, square: bool = False) -> Iterator[int]:
    """Opens a window. Loop over it and draw one frame each time: ``for frame in ui.run("App", 800, 600):``

    ``system_frame`` uses the title bar of the system. ``hidden`` renders off-screen.
    ``power_save`` sleeps while nothing on screen changes. ``single_window`` keeps panels inside the app window.
    ``gamepad`` lets gamepads move the focus. ``square`` turns off the round corners.
    """
    flags = 0 if system_frame else n.MG_APP_BORDERLESS | n.MG_APP_TRANSPARENT
    flags |= (n.MG_APP_FIXED_SIZE if fixed_size else 0) | (0 if vsync else n.MG_APP_NO_VSYNC) | (n.MG_APP_HIDDEN if hidden else 0) | (n.MG_APP_POWER_SAVE if power_save else 0) | (n.MG_APP_SINGLE_WINDOW if single_window else 0) | (0 if gamepad else n.MG_APP_NO_GAMEPAD) | (n.MG_APP_SQUARE if square else 0)
    _start(lambda: _lib.mg_app_open(_c(title), width, height, flags))
    try:
        frame = 0
        while _lib.mg_app_begin():
            yield frame
            _lib.mg_app_end()
            frame += 1
    finally:
        _stop(_lib.mg_app_close)


def _start(opener: Callable[[], int]) -> None:
    global _running
    if _running:
        raise RuntimeError("MeGUI is already running")
    if not opener():
        raise RuntimeError("MeGUI: " + _s(_lib.mg_error()))
    _running = True


def _stop(closer: Callable[[], None]) -> None:
    global _running
    if _running:
        _running = False
        closer()


class headless:
    """Runs the UI without a window, for tests: ``with ui.headless() as screen, screen.frame(): ...``"""

    def __init__(self, width: float = 800, height: float = 600):
        self.width, self.height = width, height
        _start(lambda: _lib.mg_embed_init(None))
        _lib.mg_sound_external(1)  # tests stay silent

    def __enter__(self) -> headless:
        return self

    def __exit__(self, *_: Any) -> None:
        self.close()

    def close(self) -> None:
        _stop(_lib.mg_embed_shutdown)

    def frame(self, seconds: float = 1 / 60) -> _Part:
        _lib.mg_frame_begin(self.width, self.height, 1, seconds)
        return _Part(_lib.mg_frame_end)

    def mouse(self, x: float, y: float) -> None:
        _lib.mg_input_mouse(x, y)

    def mouse_button(self, button: int, down: bool) -> None:
        """0 is left, 1 is right, 2 is middle."""
        _lib.mg_input_button(button, down)

    def scroll(self, x: float, y: float) -> None:
        _lib.mg_input_scroll(x, y)

    def key(self, key: int, down: bool, mods: int = 0) -> None:
        """GLFW key codes. ``mods``: 1 Shift, 2 Ctrl, 4 Alt, 8 Super."""
        _lib.mg_input_key(key, down, mods)

    def type(self, text: str) -> None:
        for ch in text:
            _lib.mg_input_char(ord(ch))

    def gamepad(self, buttons: int, x: float = 0, y: float = 0) -> None:
        """The buttons that are down: 1 accept, 2 back, 4 up, 8 down, 16 left, 32 right, 64 next, 128 previous."""
        _lib.mg_input_gamepad(buttons, x, y)


def quit() -> None:
    """Closes the app after this frame."""
    _lib.mg_app_quit()


def version() -> str:
    return _s(_lib.mg_version())


def changed() -> bool:
    """Whether the last control was changed or clicked."""
    return _changed


# ---- structure --------------------------------------------------------------------


def window(title: str, width: float = 0, height: float = 0, *, move: bool = True, resize: bool = True, shadow: bool = True, glass: bool = False) -> _Part:
    """Fills the app, or floats inside it when you give a size."""
    flags = (0 if width > 0 else n.MG_WINDOW_FILL) | (0 if move else n.MG_WINDOW_NO_MOVE) | (0 if resize else n.MG_WINDOW_NO_RESIZE) | (0 if shadow else n.MG_WINDOW_NO_SHADOW) | (n.MG_WINDOW_GLASS if glass else 0)
    return _Part(_lib.mg_window_end, _lib.mg_window_begin(_c(title), width, height, flags) != 0)


def window_position(x: float, y: float) -> None:
    """Where the next floating window first appears."""
    _lib.mg_window_position(x, y)


def window_controls() -> bool:
    """Minimize and close buttons. True when close was clicked."""
    return _did(_lib.mg_window_controls())


def sidebar(style: Literal["full", "stacked", "icons"] = "full", width: float = 0) -> _Part:
    _lib.mg_sidebar_begin(_pick(_SIDEBARS, style), width)
    return _Part(_lib.mg_sidebar_end)


def sidebar_bottom() -> None:
    """Pins what follows to the bottom of the sidebar."""
    _lib.mg_sidebar_bottom()


def brand(title: str, subtitle: str = "", icon: str = "") -> None:
    _lib.mg_brand(_c(title), _c(subtitle), _c(icon))


def nav_group(label: str) -> None:
    _lib.mg_nav_group(_c(label))


def _choose(current: T, value: T, call: Callable[[Any], int]) -> T:
    v = c_int(current == value)
    before = v.value
    _did(call(byref(v)))
    return value if v.value and not before else current


def nav(label: str, icon: str, current: T, value: T) -> T:
    """A navigation entry: ``page = ui.nav("Home", "home", page, "home")``. Values can be anything you can compare."""
    return _choose(current, value, lambda p: _lib.mg_nav_item(_c(label), _c(icon), p, 1))


def profile(name: str, detail: str = "") -> bool:
    return _did(_lib.mg_profile(_c(name), _c(detail)))


def header() -> _Part:
    _lib.mg_header_begin()
    return _Part(_lib.mg_header_end)


def header_right() -> None:
    """Aligns what follows in the header to the right."""
    _lib.mg_header_right()


def title(title: str, subtitle: str = "") -> None:
    _lib.mg_title(_c(title), _c(subtitle))


def tabs(id: str, current: int, items: Sequence[str]) -> int:
    v = c_int(current)
    _did(_lib.mg_tabs(_c(id), _strings(items), len(items), byref(v)))
    return v.value


def tab_bar(id: str, current: int, items: Mapping[str, str]) -> int:
    """Floats over the bottom of the window, on glass. ``items`` has an icon for each name. Call it after the content."""
    v = c_int(current)
    _did(_lib.mg_tab_bar(_c(id), _strings(tuple(items)), _strings(tuple(items.values())), len(items), byref(v)))
    return v.value


def icon_button(id: str, icon: str, tooltip: str = "") -> bool:
    return _did(_lib.mg_icon_button(_c(id), _c(icon), _c(tooltip)))


def footer(left: str, right: str = "") -> None:
    _lib.mg_footer(_c(left), _c(right))


def content() -> _Part:
    """The scrolling page area."""
    _lib.mg_content_begin()
    return _Part(_lib.mg_content_end)


def columns(count: int) -> _Part:
    """Call ``next_column`` between columns."""
    _lib.mg_columns_begin(count)
    return _Part(_lib.mg_columns_end)


def next_column() -> None:
    _lib.mg_column_next()


def row(count: int) -> _Part:
    """The next items share one line equally."""
    _lib.mg_row_begin(count)
    return _Part(_lib.mg_row_end)


def card(title: str, icon: str = "") -> _Part:
    _lib.mg_card_begin(_c(title), _c(icon))
    return _Part(_lib.mg_card_end)


def card_toggle(title: str, icon: str, enabled: bool) -> _Part:
    """A card with a switch in its header: ``with ui.card_toggle("Sound", "volume", on) as on:``"""
    v = c_int(bool(enabled))
    _lib.mg_card_toggle_begin(_c(title), _c(icon), byref(v))
    return _Part(_lib.mg_card_end, v.value != 0)


def panel(title: str, icon: str = "", height: float = 0) -> _Part:
    """A card with a fixed height that scrolls. Height 0 fills the space left."""
    _lib.mg_panel_begin(_c(title), _c(icon), height)
    return _Part(_lib.mg_panel_end)


def scroll(id: str, height: float = 0) -> _Part:
    _lib.mg_scroll_begin(_c(id), height)
    return _Part(_lib.mg_scroll_end)


def split(id: str, ratio: float, *, stacked: bool = False, height: float = 0) -> _Part:
    """Two panes with a divider: ``with ui.split("s", ratio) as ratio:``. Call ``next_pane`` between them."""
    v = c_float(ratio)
    _lib.mg_split_begin(_c(id), stacked, byref(v), height)
    return _Part(_lib.mg_split_end, v.value if v.value != c_float(ratio).value else ratio)


def next_pane() -> None:
    _lib.mg_split_next()


# ---- docking, menus, drag and drop, long lists ---------------------------------------


def dock(id: str, height: float = 0) -> _Part:
    """An area with panels that people drag to rearrange. Height 0 fills the space left."""
    _lib.mg_dock_begin(_c(id), height)
    return _Part(_lib.mg_dock_end)


def dock_panel(title: str, icon: str = "", side: Side = "center", size: float = 0) -> _Part:
    """``with ui.dock_panel("Scene") as visible:``. Side and size only matter the first time."""
    return _maybe(_lib.mg_dock_panel_begin(_c(title), _c(icon), None, _pick(_SIDES, side), size), _lib.mg_dock_panel_end)


def dock_panel_closable(title: str, icon: str, open: bool, side: Side = "center", size: float = 0) -> _Part:
    """A panel with a close button: ``with ui.dock_panel_closable("Log", "", log) as (visible, log):``"""
    v = c_int(bool(open))
    visible = _lib.mg_dock_panel_begin(_c(title), _c(icon), byref(v), _pick(_SIDES, side), size)
    return _Part(_lib.mg_dock_panel_end if visible else None, (visible != 0, v.value != 0))


def dock_show(dock: str, panel: str) -> None:
    """Brings a panel's tab to the front."""
    _lib.mg_dock_show(_c(dock), _c(panel))


def dock_reset(dock: str) -> None:
    """Goes back to the starting layout."""
    _lib.mg_dock_reset(_c(dock))


def menu(label: str) -> _Part:
    """A button that opens a menu: ``with ui.menu("File") as is_open:``"""
    return _maybe(_lib.mg_menu_begin(_c(label)), _lib.mg_menu_end)


def menu_item(label: str, icon: str = "", shortcut: str = "") -> bool:
    """``shortcut`` is only shown. Use the ``shortcut`` function to react to it."""
    return _did(_lib.mg_menu_item(_c(label), _c(icon), _c(shortcut)))


def drag_source(type: str, payload: int, label: str = "") -> bool:
    """Lets people drag the previous item. True while they do."""
    return _lib.mg_drag_source(_c(type), payload, _c(label)) != 0


def drop_target(type: str) -> Optional[int]:
    """Lets the previous item accept a drag of this type. Returns the payload when something was dropped."""
    v = c_int()
    return v.value if _lib.mg_drop_target(_c(type), byref(v)) else None


def rows(id: str, height: float, count: int, row_height: float) -> Iterator[int]:
    """Only the rows on screen, so a million cost the same as twenty: ``for i in ui.rows("log", 300, len(log), 24):``"""
    first, last = c_int(), c_int()
    _lib.mg_list_begin(_c(id), height, count, row_height, byref(first), byref(last))
    try:
        yield from builtins.range(first.value, last.value)
    finally:
        _lib.mg_list_end()


# ---- controls ----------------------------------------------------------------------------


def button(label: str, style: Style = "default", icon: str = "") -> bool:
    return _did(_lib.mg_button_ex(_c(label), _c(icon), _pick(_STYLES, style)))


def toggle(label: str, value: bool) -> bool:
    v = c_int(bool(value))
    _did(_lib.mg_toggle(_c(label), byref(v)))
    return v.value != 0


def tile(label: str, value: bool, icon: str, detail: str = "") -> bool:
    """A large switch with an icon, for a row of them."""
    v = c_int(bool(value))
    _did(_lib.mg_tile(_c(label), _c(detail), _c(icon), byref(v)))
    return v.value != 0


def rating(label: str, value: int, most: int = 5) -> int:
    """Stars."""
    v = c_int(value)
    _did(_lib.mg_rating(_c(label), byref(v), most))
    return v.value


def icon_picker(label: str, icon: str) -> str:
    """A field that opens all icons, with a search."""
    return _edit(icon, 64, lambda b, size: _lib.mg_icon_picker(_c(label), b, size))


def checkbox(label: str, value: bool) -> bool:
    v = c_int(bool(value))
    _did(_lib.mg_checkbox(_c(label), byref(v)))
    return v.value != 0


def radio(label: str, current: T, value: T) -> T:
    return _choose(current, value, lambda p: _lib.mg_radio(_c(label), p, 1))


def _float(value: float, call: Callable[[Any], int]) -> float:
    v = c_float(value)
    before = v.value
    _did(call(byref(v)))
    return value if v.value == before else v.value  # keep the exact number


def slider(label: str, value: float, min: float, max: float, format: str = "%.2f") -> float:
    """``format`` is a C format with one number, such as ``"%.0f%%"``."""
    return _float(value, lambda p: _lib.mg_slider_float(_c(label), p, min, max, _c(format)))


def slider_int(label: str, value: int, min: int, max: int, format: str = "%d") -> int:
    v = c_int(value)
    _did(_lib.mg_slider_int(_c(label), byref(v), min, max, _c(format)))
    return v.value


def range(label: str, low: float, high: float, min: float, max: float, format: str = "%.0f") -> tuple[float, float]:
    """``near, far = ui.range("Distance", near, far, 0, 100)``"""
    a, b = c_float(low), c_float(high)
    _did(_lib.mg_range(_c(label), byref(a), byref(b), min, max, _c(format)))
    return a.value, b.value


def number(label: str, value: float, step: float = 1, min: float = -1e9, max: float = 1e9, format: str = "%.0f") -> float:
    return _float(value, lambda p: _lib.mg_number(_c(label), p, step, min, max, _c(format)))


def combo(label: str, current: int, items: Sequence[str]) -> int:
    v = c_int(current)
    _did(_lib.mg_combo(_c(label), byref(v), _strings(items), len(items)))
    return v.value


def multi_combo(label: str, chosen: Iterable[str], items: Sequence[str]) -> set[str]:
    """Any of up to 32 items, as a set of their names."""
    if len(items) > 32:
        raise ValueError("at most 32 items")
    chosen = set(chosen)
    v = c_uint(sum(1 << i for i, item in enumerate(items) if item in chosen))
    _did(_lib.mg_multi_combo(_c(label), byref(v), _strings(items), len(items)))
    return {item for i, item in enumerate(items) if v.value >> i & 1}


def chips(label: str, chosen: Iterable[str], items: Sequence[str]) -> set[str]:
    """Small switches that wrap, up to 32, as a set of the names that are on."""
    if len(items) > 32:
        raise ValueError("at most 32 items")
    chosen = set(chosen)
    v = c_uint(sum(1 << i for i, item in enumerate(items) if item in chosen))
    _did(_lib.mg_chips(_c(label), _strings(items), len(items), byref(v)))
    return {item for i, item in enumerate(items) if v.value >> i & 1}


def keybind(label: str, key: int) -> int:
    """A key code, or -(button + 1) for a mouse button. 0 is none."""
    v = c_int(key)
    _did(_lib.mg_keybind(_c(label), byref(v)))
    return v.value


def color(label: str, rgba: Sequence[float]) -> tuple[float, float, float, float]:
    """Red, green, blue and alpha from 0 to 1."""
    v = (c_float * 4)(*rgba)
    before = tuple(v)
    _did(_lib.mg_color(_c(label), v))
    return tuple(rgba) if tuple(v) == before else tuple(v)  # type: ignore[return-value]


def selectable(label: str, selected: bool, icon: str = "") -> bool:
    return _did(_lib.mg_selectable(_c(label), _c(icon), bool(selected)))


def _edit(text: str, room: int, call: Callable[[Any, int], int]) -> str:
    data = _c(text).split(b"\0")[0]
    buffer = create_string_buffer(data, len(data) + room)
    return _s(buffer.value) if _did(call(buffer, len(buffer))) else text


def _flags(password: bool, read_only: bool, line_numbers: bool, code: bool) -> int:
    return password | read_only << 1 | line_numbers << 2 | code << 3


def search(id: str, text: str, hint: str = "Search") -> str:
    return _edit(text, 512, lambda b, size: _lib.mg_search(_c(id), b, size, _c(hint)))


def input(label: str, text: str, hint: str = "", *, password: bool = False, read_only: bool = False) -> str:
    return _edit(text, 4096, lambda b, size: _lib.mg_input_text(_c(label), b, size, _c(hint), _flags(password, read_only, False, False)))


def text_area(id: str, text: str, height: float = 0, *, read_only: bool = False, line_numbers: bool = False, code: bool = False) -> str:
    """Several lines of text. Height 0 fills the space left."""
    return _edit(text, 65536, lambda b, size: _lib.mg_text_area(_c(id), b, size, height, _flags(False, read_only, line_numbers, code)))


# ---- text and feedback -----------------------------------------------------------------------


def text(text: Any, rgba: Optional[int] = None) -> None:
    if rgba is None:
        _lib.mg_text(_c(text))
    else:
        _lib.mg_text_colored(_c(text), rgba)


def muted(text: Any) -> None:
    _lib.mg_text_muted(_c(text))


def heading(text: Any) -> None:
    _lib.mg_heading(_c(text))


def badge(label: str, value: Any, level: Level = "info") -> None:
    _lib.mg_badge(_c(label), _c(value), _pick(_LEVELS, level))


def separator() -> None:
    _lib.mg_separator()


def space(height: float) -> None:
    _lib.mg_space(height)


def describe(text: str) -> None:
    """Small text under the next toggle, checkbox or slider."""
    _lib.mg_describe(_c(text))


def tooltip(text: str) -> None:
    """Tooltip for the previous item."""
    _lib.mg_tooltip(_c(text))


def progress(label: str, fraction: float) -> None:
    _lib.mg_progress(_c(label), fraction)


def spinner(size: float = 22) -> None:
    _lib.mg_spinner(size)


def notify(level: Level, title: str, text: str = "", seconds: float = 4) -> None:
    _lib.mg_notify(_pick(_LEVELS, level), _c(title), _c(text), seconds)


def loading(title: str, status: str = "", fraction: Optional[float] = None) -> None:
    """A loading screen over the whole window. No fraction means the progress is unknown."""
    _lib.mg_loading(_c(title), _c(status), -1 if fraction is None else fraction)


# ---- data ------------------------------------------------------------------------------------------


def tree(label: str, icon: str, selected: T, value: T) -> _Part:
    """A tree branch: ``with ui.tree("World", "globe", selected, "world") as (is_open, selected):``"""
    is_open = False

    def call(p: Any) -> int:
        nonlocal is_open
        is_open = _lib.mg_tree_begin(_c(label), _c(icon), p, 1) != 0
        return is_open

    selected = _choose(selected, value, call)
    return _Part(_lib.mg_tree_end if is_open else None, (is_open, selected))


def leaf(label: str, icon: str, selected: T, value: T) -> T:
    return _choose(selected, value, lambda p: _lib.mg_tree_leaf(_c(label), _c(icon), p, 1))


class Sort(NamedTuple):
    column: Optional[int]
    descending: bool


def table(id: str, headers: Sequence[str], height: float = 0) -> _Part:
    """``with ui.table("t", ["Name", "Size"]) as sort:``. Sort your data by ``sort.column``, then add rows."""
    _lib.mg_table_begin(_c(id), _strings(headers), len(headers), height)
    column, descending = c_int(-1), c_int()
    _lib.mg_table_sort(byref(column), byref(descending))
    return _Part(_lib.mg_table_end, Sort(column.value if column.value >= 0 else None, descending.value != 0))


def table_row(selected: bool = False) -> bool:
    """Starts a row. True when it was clicked."""
    return _did(_lib.mg_table_row(bool(selected)))


def cell(text: Any, level: Optional[Level] = None) -> None:
    """With a level it is a badge."""
    if level is None:
        _lib.mg_table_cell(_c(text))
    else:
        _lib.mg_table_cell_badge(_c(text), _pick(_LEVELS, level))


def log(id: str, height: float = 0) -> _Part:
    """Add lines with ``log_line``."""
    _lib.mg_log_begin(_c(id), height)
    return _Part(_lib.mg_log_end)


def log_line(level: Level, time: str, text: Any) -> None:
    _lib.mg_log_line(_pick(_LEVELS, level), _c(time), _c(text))


def stat(label: str, value: Any, change: str = "", level: Level = "success", history: Iterable[float] = ()) -> None:
    data, count = _floats(history)
    _lib.mg_stat(_c(label), _c(value), _c(change), _pick(_LEVELS, level), data, count)


def plot_line(id: str, values: Iterable[float], height: float = 130, min: float = 0, max: float = 0) -> None:
    """Equal min and max fit the data."""
    data, count = _floats(values)
    _lib.mg_plot_line(_c(id), data, count, min, max, height)


def plot_bars(id: str, values: Iterable[float], height: float = 130, min: float = 0, max: float = 0) -> None:
    data, count = _floats(values)
    _lib.mg_plot_bars(_c(id), data, count, min, max, height)


def gauge(label: str, value: Any, fraction: float) -> None:
    _lib.mg_gauge(_c(label), _c(value), fraction)


# ---- popups --------------------------------------------------------------------------------------------


def settings() -> _Part:
    """A gear on the previous toggle, checkbox or card: ``with ui.settings() as is_open:``"""
    return _maybe(_lib.mg_settings_begin(), _lib.mg_settings_end)


def open_popup(id: str) -> None:
    _lib.mg_popup_open(_c(id))


def popup(id: str, width: float = 200) -> _Part:
    return _maybe(_lib.mg_popup_begin(_c(id), width), _lib.mg_popup_end)


def open_modal(id: str) -> None:
    _lib.mg_modal_open(_c(id))


def modal(id: str, title: str, width: float = 380) -> _Part:
    return _maybe(_lib.mg_modal_begin(_c(id), _c(title), width), _lib.mg_modal_end)


def close_popup() -> None:
    """Closes the popup or modal this is called in."""
    _lib.mg_popup_close()


def context_menu(id: str, width: float = 190) -> _Part:
    """A right-click menu for the previous item."""
    if _lib.mg_item_right_clicked():
        open_popup(id)
    return popup(id, width)


# ---- animation and effects ---------------------------------------------------------------------------------


def animate(id: str, target: float, seconds: float = 0.25, ease: Ease = "out") -> float:
    """Follows the target smoothly. Call it every frame with the same id."""
    return _lib.mg_animate(_c(id), target, seconds, _pick(_EASES, ease))


def animate_color(id: str, target: int, seconds: float = 0.25, ease: Ease = "out") -> int:
    return _lib.mg_animate_color(_c(id), target, seconds, _pick(_EASES, ease))


def spring(id: str, target: float, stiffness: float = 200, damping: float = 18) -> float:
    return _lib.mg_spring(_c(id), target, stiffness, damping)


def ease(ease: Ease, t: float) -> float:
    return _lib.mg_ease(_pick(_EASES, ease), t)


def loop(seconds: float) -> float:
    """0 to 1, again and again."""
    return _lib.mg_loop(seconds)


def pulse(seconds: float) -> float:
    """0 to 1 and back."""
    return _lib.mg_pulse(seconds)


def keyframes(keys: Sequence[tuple[float, float]], time: float, ease: Ease = "in_out") -> float:
    """``keys`` are pairs of time and value, sorted by time."""
    data, count = _floats(v for key in keys for v in key)
    return _lib.mg_keyframes(data, count // 2, time, _pick(_EASES, ease))


def motion(id: str, kind: Motion, seconds: float = 0.35, delay: float = 0) -> _Part:
    """What is drawn inside enters like this when it first appears, or appears again."""
    _lib.mg_motion_begin(_c(id), _pick(_MOTIONS, kind), seconds, delay)
    return _Part(_lib.mg_motion_end)


def replay(id: str) -> None:
    _lib.mg_motion_replay(_c(id))


def page_motion(kind: Motion, seconds: float = 0.4, stagger: float = 0.05) -> None:
    """Cards enter one after another on every page change. Seconds 0 turns it off."""
    _lib.mg_page_motion(_pick(_MOTIONS, kind), seconds, stagger)


def group(x: float = 0, y: float = 0, scale: float = 1, opacity: float = 1) -> _Part:
    """Moves, scales and fades what is drawn inside. Clicks still use the unmoved place."""
    _lib.mg_group_begin(x, y, scale, opacity)
    return _Part(_lib.mg_group_end)


def animations(enabled: bool) -> None:
    _lib.mg_animations(bool(enabled))


def bloom(strength: float, radius: float = 0.6) -> None:
    """Makes accent colors and effects glow. 0 is off and 1 is strong."""
    _lib.mg_bloom(strength, radius)


def emission(amount: Optional[float] = None) -> None:
    """How much the next ``draw_`` calls glow, from 0 to 1. None is automatic."""
    _lib.mg_emission(-1 if amount is None else amount)


def effect(name: Effect, strength: float = 1) -> None:
    """On the previous item or card."""
    _lib.mg_item_effect(_c(name), strength)


def burst(kind: Literal["confetti", "sparks", "ring"], x: Optional[float] = None, y: Optional[float] = None) -> None:
    """Plays once, at the mouse if you give no place."""
    mx, my = mouse()
    _lib.mg_burst(_c(kind), mx if x is None else x, my if y is None else y)


def text_effect(text: Any, effect: Literal["shimmer", "wave", "rainbow", "type", "gradient"], size: float = 0) -> None:
    _lib.mg_text_effect(_c(text), _c(effect), size)


def register_effect(name: str, shader: str) -> None:
    """Adds a background of your own: ``vec3 effect(vec2 uv, float aspect, float time)``. See mg_effect_register in megui.h."""
    if not _lib.mg_effect_register(_c(name), _c(shader)):
        raise ValueError(_s(_lib.mg_error()))


# ---- look and utilities -----------------------------------------------------------------------------------------


def theme(name: str) -> bool:
    """False if there is no theme with this name."""
    return _lib.mg_theme(_c(name)) != 0


def themes() -> list[str]:
    return [_s(_lib.mg_theme_name(i)) for i in builtins.range(_lib.mg_theme_count())]


def icons() -> list[str]:
    return [_s(_lib.mg_icon_name(i)) for i in builtins.range(_lib.mg_icon_count())]


def accent(rgba: int, gradient_end: Optional[int] = None) -> None:
    _lib.mg_accent(rgba, rgba if gradient_end is None else gradient_end)


def zoom(factor: float) -> None:
    _lib.mg_zoom(factor)


def background(effect: str) -> None:
    """``none``, one of ``backgrounds()``, or a registered name."""
    _lib.mg_background(_c(effect))


def window_effect(effect: str, opacity: float = 1) -> None:
    _lib.mg_window_effect(_c(effect), opacity)


def window_opacity(opacity: float) -> None:
    """How much one sees of the next window and everything in it, from 0 to 1."""
    _lib.mg_window_opacity(opacity)


def backgrounds() -> builtins.list[str]:
    """The names of all backgrounds that are built in."""
    return [_s(_lib.mg_background_name(i)) for i in builtins.range(_lib.mg_background_count())]


def background_group(name: str) -> str:
    """Classic, Space, Nature, Pattern, Tech, Soft, World, Energy or Abstract. Empty when it is not built in."""
    return _s(_lib.mg_background_group(_c(name)))


def background_picker(label: str, name: str) -> str:
    """A field that opens a gallery with moving pictures of all of them."""
    return _edit(name, 128, lambda b, size: _lib.mg_background_picker(_c(label), b, size))


def disabled(disabled: bool = True) -> _Part:
    _lib.mg_disabled_begin(bool(disabled))
    return _Part(_lib.mg_disabled_end)


def id(id: Any) -> _Part:
    """Keeps the state of equal labels apart, for example in a loop."""
    _lib.mg_push_id(_c(id))
    return _Part(_lib.mg_pop_id)


def filter(text: str = "") -> None:
    """Hides controls whose label does not contain the text. Empty turns it off."""
    _lib.mg_filter(_c(text))


def item_hovered() -> bool:
    return _lib.mg_item_hovered() != 0


def shortcut(key: Union[int, str], *, shift: bool = False, ctrl: bool = False, alt: bool = False, super: bool = False) -> bool:
    """True on the frame it is pressed: ``ui.shortcut("S", ctrl=True)``"""
    code = ord(key.upper()) if isinstance(key, str) else key
    return _lib.mg_shortcut(code, shift | ctrl << 1 | alt << 2 | super << 3) != 0


def key_name(key: int) -> str:
    return _s(_lib.mg_key_name(key))


def time() -> float:
    return _lib.mg_time()


def fps() -> float:
    return _lib.mg_fps()


def stats() -> tuple[int, int]:
    """Draw calls and primitives of the last frame."""
    return _lib.mg_stat_draw_calls(), _lib.mg_stat_primitives()


def save_state(path: Path) -> bool:
    """Saves the value of every control except passwords."""
    return _lib.mg_state_save(_c(os.fspath(path))) != 0


def load_state(path: Path) -> bool:
    """Each control takes its value the next time it is shown."""
    return _lib.mg_state_load(_c(os.fspath(path))) != 0


def screenshot(path: Path) -> bool:
    """Writes this frame to a PNG file."""
    return _lib.mg_screenshot(_c(os.fspath(path))) != 0


def font(regular: Path, bold: Path = "") -> bool:
    return _lib.mg_font(_c(os.fspath(regular)), _c(os.fspath(bold))) != 0


def font_fallback(path: Path) -> bool:
    """Used for characters the main font lacks."""
    return _lib.mg_font_fallback(_c(os.fspath(path))) != 0


def register_icon(name: str, svg_path: str) -> None:
    """24x24 SVG path data, drawn as a stroke."""
    _lib.mg_icon_register(_c(name), _c(svg_path))


def create_texture(rgba: bytes, width: int, height: int) -> int:
    """Needs 4 bytes for each pixel. Works with ``numpy_array.tobytes()`` and ``pillow_image.tobytes()``."""
    data = bytes(rgba)
    if width <= 0 or height <= 0 or len(data) < width * height * 4:
        raise ValueError("needs width * height * 4 bytes")
    return _lib.mg_texture_create(data, width, height)


def destroy_texture(texture: int) -> None:
    _lib.mg_texture_destroy(texture)


def image(texture: int, width: float = 0, height: float = 200) -> None:
    """Width 0 fills the space."""
    _lib.mg_image(texture, width, height)


class Item(NamedTuple):
    x: float
    y: float
    width: float
    height: float
    hovered: bool
    held: bool
    clicked: bool
    right_clicked: bool


def item(id: str, width: float = 0, height: float = 40) -> Item:
    """Reserves space for a widget you draw yourself. Width 0 fills the space."""
    r = (c_float * 4)()
    state = _lib.mg_item(_c(id), width, height, r)
    return Item(*r, *(state & bit != 0 for bit in (1, 2, 4, 8)))


def mouse() -> tuple[float, float]:
    x, y = c_float(), c_float()
    _lib.mg_mouse(byref(x), byref(y))
    return x.value, y.value


def draw_rect(x: float, y: float, width: float, height: float, radius: float, rgba: int) -> None:
    _lib.mg_draw_rect(x, y, width, height, radius, rgba)


def draw_line(x1: float, y1: float, x2: float, y2: float, thickness: float, rgba: int) -> None:
    _lib.mg_draw_line(x1, y1, x2, y2, thickness, rgba)


def draw_circle(x: float, y: float, radius: float, rgba: int) -> None:
    _lib.mg_draw_circle(x, y, radius, rgba)


def draw_text(x: float, y: float, size: float, rgba: int, text: Any, bold: bool = False) -> None:
    _lib.mg_draw_text(x, y, size, bold, rgba, _c(text))


def draw_icon(x: float, y: float, size: float, rgba: int, icon: str) -> None:
    _lib.mg_draw_icon(x, y, size, rgba, _c(icon))


def text_width(text: Any, size: float, bold: bool = False) -> float:
    return _lib.mg_text_width(_c(text), size, bold)



# ---- number fields, dates, suggestions ---------------------------------------------------


def vector(label: str, values: Sequence[float], step: float = 0.1, format: str = "%.2f") -> tuple[float, ...]:
    """1 to 4 numbers: ``position = ui.vector("Position", position)``. Drag sideways, or click to type."""
    values = tuple(values)
    v, count = _floats(values)
    before = tuple(v)
    _did(_lib.mg_vector(_c(label), v, builtins.min(count, 4), step, _c(format)))
    return tuple(old if new == was else new for old, new, was in zip(values, v, before))


def knob(label: str, value: float, min: float, max: float, format: str = "%.2f") -> float:
    return _float(value, lambda p: _lib.mg_knob(_c(label), p, min, max, _c(format)))


def slider_vertical(label: str, value: float, min: float, max: float, height: float = 160, format: str = "%.2f") -> float:
    return _float(value, lambda p: _lib.mg_slider_vertical(_c(label), p, min, max, height, _c(format)))


def date(label: str, value: datetime.date) -> datetime.date:
    y, m, d = c_int(value.year), c_int(value.month), c_int(value.day)
    return datetime.date(y.value, m.value, d.value) if _did(_lib.mg_date(_c(label), byref(y), byref(m), byref(d))) else value


def input_suggest(label: str, text: str, items: Sequence[str], hint: str = "") -> str:
    """A text field that offers matching items while people type."""
    return _edit(text, 4096, lambda b, size: _lib.mg_input_suggest(_c(label), b, size, _c(hint), _strings(items), len(items)))


# ---- charts, and tables with controls -------------------------------------------------------


def chart(id: str, height: float = 220, *, fixed: bool = False, legend: bool = True) -> _Part:
    """``with ui.chart("sales"): ui.series("line", "Sales", values)``

    Has axes, a legend and a tooltip. Drag to pan, wheel to zoom (with Ctrl on pages that scroll), double-click to fit.
    """
    _lib.mg_chart_begin(_c(id), height, (n.MG_CHART_FIXED if fixed else 0) | (0 if legend else n.MG_CHART_NO_LEGEND))
    return _Part(_lib.mg_chart_end)


def axis_x(label: str = "", min: float = 0, max: float = 0, format: str = "") -> None:
    """Equal min and max fit the data."""
    _lib.mg_chart_axis(0, _c(label), min, max, _c(format))


def axis_y(label: str = "", min: float = 0, max: float = 0, format: str = "") -> None:
    _lib.mg_chart_axis(1, _c(label), min, max, _c(format))


def series(kind: Series, name: str, y: Iterable[float], x: Optional[Iterable[float]] = None, rgba: Optional[int] = None) -> None:
    """Without ``x`` the values are at 0, 1, 2 and so on. ``rgba`` is picked for you."""
    ys, count = _floats(y)
    xs = None
    if x is not None:
        xs, across = _floats(x)
        count = builtins.min(count, across)
    if rgba is not None:
        _lib.mg_chart_color(rgba)
    _lib.mg_chart_series(_pick(_SERIES, kind), _c(name), xs, ys, count)


def rings(id: str, parts: Mapping[str, float], height: float = 130) -> None:
    """Rings like those of a fitness watch, up to 6. 1 is a full round, more than 1 goes around again."""
    values, count = _floats(parts.values())
    _lib.mg_rings(_c(id), _strings(tuple(parts)), values, count, height)


def donut(id: str, parts: Mapping[str, float], height: float = 170) -> None:
    values, count = _floats(parts.values())
    _lib.mg_donut(_c(id), _strings(tuple(parts)), values, count, height)


def heatmap(id: str, rows: Sequence[Sequence[float]], height: float = 0, min: float = 0, max: float = 0) -> None:
    """A list of rows with the same length. Equal min and max fit the data."""
    across = len(rows[0]) if rows else 0
    if any(len(r) != across for r in rows):
        raise ValueError("every row needs the same length")
    values, _ = _floats(v for r in rows for v in r)
    _lib.mg_heatmap(_c(id), values, len(rows), across, min, max, height)


def cell_control() -> _Part:
    """A table cell with a control in it: ``with ui.cell_control() as visible:``. Add the control when it is visible."""
    return _maybe(_lib.mg_table_cell_begin(), _lib.mg_table_cell_end)


def table_row_height(height: float) -> None:
    """For the rows that follow."""
    _lib.mg_table_row_height(height)


_asked: dict[str, float] = {}


def multi_select(id: str, clicked: bool, index: int, selected: set[int], count: int) -> set[int]:
    """Ctrl+click, Shift+click and Ctrl+A for any list or table. Call it for each item:

    ``chosen = ui.multi_select("files", ui.table_row(i in chosen), i, chosen, len(files))``
    """
    now = _lib.mg_time()
    if not clicked and _asked.get(id) == now:
        return selected  # once a frame is enough for Ctrl+A
    _asked[id] = now
    flags = (c_ubyte * builtins.max(1, count))()
    for i in selected:
        if 0 <= i < count:
            flags[i] = 1
    if not _did(_lib.mg_multi_select(_c(id), clicked, index, flags, count)):
        return selected
    return {i for i in builtins.range(count) if flags[i]}


# ---- canvas, nodes, curves, timeline -----------------------------------------------------------


class View:
    """What part of a canvas is visible: the point in its top left corner, and the zoom."""

    __slots__ = ("x", "y", "zoom")

    def __init__(self, x: float = 0, y: float = 0, zoom: float = 1):
        self.x, self.y, self.zoom = x, y, zoom


def canvas(id: str, view: View, height: float = 0) -> _Part:
    """An endless area people pan and zoom: ``with ui.canvas("board", view):``. Any control works inside, see ``canvas_item``.

    It keeps ``view`` up to date. Height 0 fills the space left.
    """
    x, y, zoom = c_float(view.x), c_float(view.y), c_float(view.zoom)  # the core writes them at the end
    _lib.mg_canvas_begin(_c(id), height, byref(x), byref(y), byref(zoom))

    def end() -> None:
        _lib.mg_canvas_end()
        view.x, view.y, view.zoom = x.value, y.value, zoom.value

    return _Part(end)


def canvas_item(x: float, y: float, width: float) -> None:
    """Places what follows on the canvas."""
    _lib.mg_canvas_item(x, y, width)


def canvas_point(x: float, y: float) -> tuple[float, float]:
    """Turns a canvas position into one for the ``draw_`` functions."""
    a, b = c_float(), c_float()
    _lib.mg_canvas_point(x, y, byref(a), byref(b))
    return a.value, b.value


def canvas_mouse() -> tuple[float, float]:
    a, b = c_float(), c_float()
    _lib.mg_canvas_mouse(byref(a), byref(b))
    return a.value, b.value


class nodes:
    """A node editor. Add each ``node``, then each ``node_link``::

        with ui.nodes("graph") as graph:
            ...
        if graph.connected:
            links.append(graph.connected)  # (from_pin, to_pin)
    """

    def __init__(self, id: str, height: float = 0):
        self.connected: Optional[tuple[int, int]] = None
        _lib.mg_nodes_begin(_c(id), height)

    def __enter__(self) -> nodes:
        return self

    def __exit__(self, *_: Any) -> None:
        a, b = c_int(), c_int()
        if _lib.mg_nodes_end(byref(a), byref(b)):
            self.connected = a.value, b.value


class node:
    """Pins and any controls::

        with ui.node(1, "Mix", "layers", x, y) as box:
            ...
        x, y = box.x, box.y
        if box.deleted:  # by the user
            ...
    """

    def __init__(self, node: int, title: str, icon: str, x: float, y: float, width: float = 190):
        a, b = c_float(x), c_float(y)
        before = a.value, b.value
        _lib.mg_node_begin(node, _c(title), _c(icon), byref(a), byref(b), width)
        self.x: float = x if a.value == before[0] else a.value
        self.y: float = y if b.value == before[1] else b.value
        self.deleted = False

    def __enter__(self) -> node:
        return self

    def __exit__(self, *_: Any) -> None:
        self.deleted = _lib.mg_node_end() != 0


def node_input(pin: int, label: str, rgba: int = 0) -> None:
    """Color 0 is the accent."""
    _lib.mg_node_input(pin, _c(label), rgba)


def node_output(pin: int, label: str, rgba: int = 0) -> None:
    _lib.mg_node_output(pin, _c(label), rgba)


def node_link(link: int, from_pin: int, to_pin: int) -> bool:
    """True when the user removed it: remove it from your list."""
    return _lib.mg_node_link(link, from_pin, to_pin) != 0


def node_selected(node: int) -> bool:
    return _lib.mg_node_selected(node) != 0


def nodes_fit() -> None:
    """Right after ``nodes``: shows every node."""
    _lib.mg_nodes_fit()


Points = Sequence[Sequence[float]]


def curve(label: str, points: Points, height: float = 150) -> Points:
    """Pairs of x and y from 0 to 1, sorted by x. Double-click adds one, right-click removes one."""
    room = builtins.max(32, len(points) + 1)
    v = (c_float * (room * 2))(*(q for p in points for q in p))
    count = c_int(len(points))
    if not _did(_lib.mg_curve(_c(label), v, byref(count), room, height)):
        return points
    return [(v[i * 2], v[i * 2 + 1]) for i in builtins.range(count.value)]


def curve_at(points: Points, x: float) -> float:
    v, _ = _floats(q for p in points for q in p)
    return _lib.mg_curve_at(v, len(points), x)


def timeline(id: str, time: float, length: float, height: float = 0) -> _Part:
    """``with ui.timeline("shots", now, 60) as now:``. Times are seconds. Add ``track``, ``clip`` and ``track_key``."""
    v = c_float(time)
    before = v.value
    _did(_lib.mg_timeline_begin(_c(id), byref(v), length, height))
    return _Part(_lib.mg_timeline_end, time if v.value == before else v.value)


def track(label: str, icon: str = "") -> None:
    _lib.mg_timeline_track(_c(label), _c(icon))


def clip(label: str, start: float, end: float, rgba: int = 0) -> tuple[float, float]:
    """``start, end = ui.clip("Intro", start, end)``"""
    a, b = c_float(start), c_float(end)
    return (a.value, b.value) if _did(_lib.mg_timeline_clip(_c(label), byref(a), byref(b), rgba)) else (start, end)


def track_key(id: str, time: float) -> float:
    return _float(time, lambda p: _lib.mg_timeline_key(_c(id), p))


# ---- commands, undo, Markdown, developer tools ---------------------------------------------------


def submenu(label: str, icon: str = "") -> _Part:
    """A menu inside a menu or popup: ``with ui.submenu("Export") as is_open:``"""
    return _maybe(_lib.mg_submenu_begin(_c(label), _c(icon)), _lib.mg_submenu_end)


def menu_check(label: str, value: bool, shortcut: str = "") -> bool:
    v = c_int(bool(value))
    _did(_lib.mg_menu_check(_c(label), byref(v), _c(shortcut)))
    return v.value != 0


def palette(hint: str = "") -> _Part:
    """A searchable list of everything your app can do. Ctrl+K opens it. Use it every frame, outside windows::

        with ui.palette() as is_open:
            if is_open:
                if ui.command("Save", "save", "Ctrl+S"):
                    save()
    """
    return _maybe(_lib.mg_palette_begin(_c(hint)), _lib.mg_palette_end)


def command(label: str, icon: str = "", shortcut: str = "") -> bool:
    """True when it was chosen: run it."""
    return _lib.mg_palette_item(_c(label), _c(icon), _c(shortcut)) != 0


def open_palette() -> None:
    _lib.mg_palette_open()


def undo() -> bool:
    """Takes back the last drag, click or stretch of typing. The control then reports a change. False if there was nothing to undo."""
    return _lib.mg_undo() != 0


def redo() -> bool:
    return _lib.mg_redo() != 0


def can_undo() -> bool:
    return _lib.mg_can_undo() != 0


def can_redo() -> bool:
    return _lib.mg_can_redo() != 0


def undo_keys() -> None:
    """Ctrl+Z, Ctrl+Y and Ctrl+Shift+Z for every control. Call it every frame."""
    _lib.mg_undo_keys()


def markdown(text: Any) -> Optional[str]:
    """Returns the address of a link that was clicked."""
    link = _lib.mg_markdown(_c(text))
    return None if link is None else _s(link)


def inspector(open: bool = True) -> bool:
    """A window with speed, shapes and a picker for controls. Call it outside other windows. Returns whether it is still open."""
    v = c_int(bool(open))
    _lib.mg_inspector(byref(v))
    return v.value != 0


def theme_editor() -> bool:
    """Controls for every color and size of the theme, and a button that copies them as code."""
    return _did(_lib.mg_theme_editor())


def customize(**changes: float) -> None:
    """Changes the theme until the next change: ``ui.customize(accent=0xFF8800FF, card_radius=20)``. See ``styles()`` for the names."""
    for name, value in changes.items():
        if name in _METRICS:
            _lib.mg_theme_metric(_METRICS[name], value)
        else:
            _lib.mg_theme_color(_pick(_COLORS, name), int(value))


def styled(**changes: float) -> _Part:
    """Changes the look of only what is inside the block: ``with ui.styled(accent=0xFF8800FF, button_radius=12): ...``"""
    for name in changes:
        if name not in _METRICS:
            _pick(_COLORS, name)
    for name, value in changes.items():
        if name in _METRICS:
            _lib.mg_style_metric(_METRICS[name], value)
        else:
            _lib.mg_style_color(_COLORS[name], int(value))
    return _Part(lambda: _lib.mg_style_pop(len(changes)))


def styles() -> dict[str, float]:
    """Every color (0xRRGGBBAA) and size of the theme now."""
    return {**{k: _lib.mg_theme_color_get(i) for k, i in _COLORS.items()}, **{k: _lib.mg_theme_metric_get(i) for k, i in _METRICS.items()}}


def add_theme(name: str) -> bool:
    """Keeps the current look as a theme with this name."""
    return _lib.mg_theme_add(_c(name)) != 0


_LOOK = ("theme", "accent", "colors", "size", "shape", "glass", "motion", "sound", "share")


def _parts(parts: tuple) -> int:
    return sum(1 << _LOOK.index(p) for p in set(parts))


def look(*parts: str) -> bool:
    """Controls with which the people who use your program change its look. What they choose stays on top of your own theme.

    parts: "theme", "accent", "colors", "size", "shape", "glass", "motion", "sound", "share". None = all. True when something changed.
    """
    return _did(_lib.mg_look(_parts(parts)))


def look_button(*parts: str) -> bool:
    """A small palette button that shows the controls of look() in a popup."""
    return _did(_lib.mg_look_button(_parts(parts)))


def look_file(path: Path) -> None:
    """Call it once before the app starts: restores what the user chose, and saves each change.

    ui.look_file(ui.user_file("My app", "look.txt"))
    """
    _lib.mg_look_file(_c(os.fspath(path)))


def look_themes(*names: str) -> None:
    """Offers only these themes in look()."""
    _lib.mg_look_themes(_strings(names), len(names))


def look_text() -> str:
    """What the user chose as text, to store it yourself. Empty when nothing was changed."""
    return _s(_lib.mg_look_text())


def look_apply(text: str) -> bool:
    return _lib.mg_look_apply(_c(text)) != 0


def look_reset() -> None:
    """Back to the look of the program."""
    _lib.mg_look_reset()


def user_file(app: str, name: str) -> str:
    """A path in the settings folder of the current user. The folder is made if needed."""
    return _s(_lib.mg_user_file(_c(app), _c(name)))


def save_theme(path: Path) -> bool:
    """Writes the look to a small text file."""
    return _lib.mg_theme_save(_c(os.fspath(path))) != 0


def load_theme(path: Path) -> bool:
    return _lib.mg_theme_load(_c(os.fspath(path))) != 0


def corners(top_left: float, top_right: float, bottom_right: float, bottom_left: float) -> None:
    """The radii of the next window, card, button or shape."""
    _lib.mg_corners(top_left, top_right, bottom_right, bottom_left)


def glass(id: str, height: float = 0) -> _Part:
    """A sheet of liquid glass. With a height, its controls stand in one line, like a toolbar."""
    _lib.mg_glass_begin(_c(id), height)
    return _Part(_lib.mg_glass_end)


def draw_glass(x: float, y: float, width: float, height: float, radius: float, tint: int) -> None:
    _lib.mg_draw_glass(x, y, width, height, radius, tint)


def draw_glass_pair(a: Sequence[float], b: Sequence[float], radius: float, blend: float, tint: int) -> None:
    """Two shapes (x, y, width, height) that flow together like drops when they are closer than ``blend``."""
    (p, n1), (q, n2) = _floats(a), _floats(b)
    if n1 != 4 or n2 != 4:
        raise ValueError("each shape needs x, y, width and height")
    _lib.mg_draw_glass_pair(p, q, radius, blend, tint)


def draw_rim(x: float, y: float, width: float, height: float, radius: float, strength: float = 1) -> None:
    """Only the light on the edge of glass."""
    _lib.mg_draw_rim(x, y, width, height, radius, strength)


# ---- sound ------------------------------------------------------------------------


def ui_sounds(volume: float) -> None:
    """The controls play sounds. 0 is off, which is how it starts."""
    _lib.mg_ui_sounds(volume)


def ui_sound(event: str, sound: Optional[str]) -> None:
    """Another sound for hover, type, slide, click, tab, on, off, open, close, info, success, warning or error. ``""`` is silence, ``None`` the usual one."""
    _lib.mg_ui_sound(_pick(_EVENTS, event), None if sound is None else _c(sound))


def ui_event() -> Optional[str]:
    """What happened in the last frame, for your own audio engine."""
    e = _lib.mg_ui_event()
    return None if e < 0 else builtins.list(_EVENTS)[e]


def play(sound: str, volume: float = 1, pitch: float = 1, pan: float = 0, repeat: bool = False) -> int:
    """Plays a built-in sound or one of your own. ``pan`` is -1 (left) to 1 (right). Returns its number, or 0 if there is no such sound."""
    return (_lib.mg_sound_loop if repeat else _lib.mg_sound_play)(_c(sound), volume, pitch, pan)


def set_sound(number: int, volume: float, pitch: float = 1, pan: float = 0) -> None:
    _lib.mg_sound_set(number, volume, pitch, pan)


def stop_sound(number: int = 0, fade: float = 0) -> None:
    """Number 0 stops everything."""
    _lib.mg_sound_stop(number, fade)


def is_playing(number: int = 0) -> bool:
    return _lib.mg_sound_playing(number) != 0


def sound_volume(volume: float) -> None:
    _lib.mg_sound_volume(volume)


def load_sound(name: str, wav: Union[Path, bytes]) -> bool:
    """A WAV file: its path or its bytes."""
    if isinstance(wav, bytes):
        return _lib.mg_sound_load_memory(_c(name), wav, len(wav)) != 0
    return _lib.mg_sound_load(_c(name), _c(os.fspath(wav))) != 0


def create_sound(name: str, samples: Iterable[float], channels: int = 1, rate: int = 48000) -> bool:
    """Samples from -1 to 1. With 2 channels: left, right, left, right."""
    data, count = _floats(samples)
    return channels > 0 and _lib.mg_sound_create(_c(name), data, count // channels, channels, rate) != 0


def create_tone(name: str, wave: str, from_hz: float, to_hz: float, seconds: float, volume: float = 1) -> bool:
    """A sine, triangle, square, saw or noise tone that slides from one pitch to another and fades away."""
    return _lib.mg_sound_tone(_c(name), _pick(_WAVES, wave), from_hz, to_hz, seconds, volume) != 0


def sound_level() -> tuple[float, float]:
    left, right = c_float(), c_float()
    _lib.mg_sound_level(byref(left), byref(right))
    return left.value, right.value


def sound_spectrum(bands: int = 32) -> builtins.list[float]:
    """From low to high, each 0 to 1."""
    data = (c_float * max(1, bands))()
    _lib.mg_sound_spectrum(data, bands)
    return builtins.list(data)[:bands]


def visualizer(id: str, bands: int = 32, height: float = 64) -> None:
    """Bars that move with the sound."""
    _lib.mg_visualizer(_c(id), bands, height)


# ---- parts of pages ------------------------------------------------------------


def alert(title: str, text: Any = "", level: Level = "info", open: Optional[bool] = None) -> bool:
    """A message on the page. With ``open`` it has a button that closes it: ``shown = ui.alert("Careful", "...", "warning", shown)``"""
    if open is None:
        _lib.mg_alert(_c(title), _c(text), _pick(_LEVELS, level), None)
        return True
    v = c_int(open)
    _did(_lib.mg_alert(_c(title), _c(text), _pick(_LEVELS, level), byref(v)))
    return v.value != 0


def avatar(name: str, size: float = 0, presence: Presence = "nothing") -> bool:
    """A round picture with the first letters. True when clicked."""
    return _did(_lib.mg_avatar(_c(name), size, _pick(_PRESENCE, presence)))


def avatars(id: str, names: Sequence[str], size: float = 0, most: int = 0) -> Optional[int]:
    """Several that overlap, the rest as +3. ``most`` 0 shows all. The one that was clicked, or None."""
    i = _lib.mg_avatars(_c(id), _strings(names), len(names), size, most)
    return i if i >= 0 else None


def person(name: str, detail: Any = "", presence: Presence = "nothing") -> None:
    """A picture with two lines."""
    _lib.mg_person(_c(name), _c(detail), _pick(_PRESENCE, presence))


def steps(id: str, current: int, items: Sequence[str]) -> int:
    """Where somebody is in a process. The number of items means all done."""
    v = c_int(current)
    _did(_lib.mg_steps(_c(id), _strings(items), len(items), byref(v)))
    return v.value


def breadcrumbs(id: str, items: Sequence[str]) -> Optional[int]:
    """The way to this page. The one that was clicked, or None."""
    i = _lib.mg_breadcrumbs(_c(id), _strings(items), len(items))
    return i if i >= 0 else None


def pages(id: str, page: int, count: int) -> int:
    """Page numbers from 1 to ``count``."""
    v = c_int(page)
    _did(_lib.mg_pages(_c(id), byref(v), count))
    return v.value


def key_caps(keys: str, label: str = "") -> None:
    """``Ctrl+K`` drawn as keys, with a label."""
    _lib.mg_key_caps(_c(keys), _c(label))


def skeleton(kind: Literal["text", "block", "person"] = "text", width: float = 0, height: float = 0) -> None:
    """Holds the place of something that is still loading. Width 0 fills."""
    _lib.mg_skeleton(_pick(_SKELETONS, kind), width, height)


def empty(icon: str, title: str, text: Any = "", height: float = 0) -> None:
    """For a page or list with nothing in it."""
    _lib.mg_empty(_c(icon), _c(title), _c(text), height)


def fold(label: str, open: bool, icon: str = "") -> _Part:
    """A line that opens and closes what follows: ``with ui.fold("More", more) as more: if more: ...``"""
    v = c_int(open)
    is_open = _lib.mg_fold_begin(_c(label), _c(icon), byref(v)) != 0
    return _Part(_lib.mg_fold_end if is_open else None, v.value != 0)


def opacity(label: str, value: float) -> float:
    """A slider from 0 to 1 that shows how much one can see through."""
    v = c_float(value)
    before = v.value
    _did(_lib.mg_opacity(_c(label), byref(v)))
    return value if v.value == before else v.value


# ---- more controls ------------------------------------------------------------------------


def segmented(label: str, index: int, items: Sequence[str]) -> int:
    """One of a few choices, side by side, up to 12."""
    v = c_int(index)
    _did(_lib.mg_segmented(_c(label), _strings(items), len(items), byref(v)))
    return v.value


def pin(label: str, code: str, digits: int = 6, *, password: bool = False, read_only: bool = False) -> str:
    """A code of digits, one box for each. It is never saved."""
    return _edit(code, 64, lambda b, size: _lib.mg_pin(_c(label), b, size, digits, _flags(password, read_only, False, False)))


def password(label: str, text: str, hint: str = "") -> str:
    """A password with a button that shows it, and how good it is. It is never saved."""
    return _edit(text, 512, lambda b, size: _lib.mg_password(_c(label), b, size, _c(hint)))


def password_strength(password: str) -> int:
    """0 is empty, 1 is easy to guess, 4 is very good."""
    return _lib.mg_password_strength(_c(password))


def clock(label: str, value: datetime.time) -> datetime.time:
    h, m = c_int(value.hour), c_int(value.minute)
    return value.replace(hour=h.value, minute=m.value) if _did(_lib.mg_clock(_c(label), byref(h), byref(m))) else value


def calendar(label: str, value: datetime.date) -> datetime.date:
    """Like ``date``, but the month is always open."""
    y, m, d = c_int(value.year), c_int(value.month), c_int(value.day)
    return datetime.date(y.value, m.value, d.value) if _did(_lib.mg_calendar(_c(label), byref(y), byref(m), byref(d))) else value


def joystick(label: str, at: tuple[float, float] = (0, 0), size: float = 0) -> tuple[float, float]:
    """From -1 to 1, up is 1. It goes back to 0 when it is let go: ``at = ui.joystick("Move", at)``"""
    x, y = c_float(at[0]), c_float(at[1])
    _did(_lib.mg_joystick(_c(label), byref(x), byref(y), size))
    return x.value, y.value


def hold(label: str, icon: str = "", seconds: float = 1, *, accent: bool = False) -> bool:
    """A button that has to be held, for what cannot be undone. True when it was held long enough."""
    return _lib.mg_hold(_c(label), _c(icon), seconds, accent) != 0


def bubble(text: str, mine: bool = False, name: str = "", time: str = "") -> None:
    """A message in a chat."""
    _lib.mg_bubble(_c(text), _c(name), _c(time), mine)


def countdown(label: str, seconds: float) -> None:
    """Days, hours, minutes and seconds that are left."""
    _lib.mg_countdown(_c(label), seconds)


def ticker(id: str, text: str, speed: float = 50) -> None:
    """A line that runs through, in pixels a second. It waits while the mouse is on it."""
    _lib.mg_ticker(_c(id), _c(text), speed)


def activity(id: str, items: Sequence[str], current: Optional[int] = None) -> None:
    """What happened, one below the other: ``"Title | detail | time"``. ``current`` is the one that is going on."""
    _lib.mg_activity(_c(id), _strings(items), len(items), -1 if current is None else current)


def price(label: str, price: str, items: Sequence[str], per: str = "", button: str = "Choose", badge: str = "") -> bool:
    """A plan to choose. With a badge it stands out, and an item that begins with - is not in it. True when its button was clicked."""
    return _lib.mg_price(_c(label), _c(price), _c(per), _c(badge), _strings(items), len(items), _c(button)) != 0


def qr(label: str, text: str, size: float = 0) -> None:
    """A QR code for up to 666 bytes."""
    _lib.mg_qr(_c(label), _c(text), size)


def faq(label: str, questions: Mapping[str, str], open: Optional[int] = None) -> Optional[int]:
    """Questions that open. Returns which one is open, or None."""
    v = c_int(-1 if open is None else open)
    _did(_lib.mg_faq(_c(label), _strings(builtins.list(questions)), _strings(builtins.list(questions.values())), len(questions), byref(v)))
    return None if v.value < 0 else v.value


def health(label: str, value: float, most: float = 100, icon: str = "heart", style: Literal["auto", "accent", "accent2", "parts"] = "auto") -> None:
    """A bar that shows what was lost, and beats when little is left."""
    _lib.mg_health(_c(label), _c(icon), value, most, _pick(_HEALTH, style))


def slots(label: str, icons: Sequence[str], selected: Optional[int] = None, *, counts: Optional[Sequence[int]] = None, columns: int = 0) -> Optional[int]:
    """An inventory. An empty icon is an empty place. Returns which one is selected, or None."""
    if counts is not None and len(counts) < len(icons):
        raise ValueError("one count for each icon")
    v = c_int(-1 if selected is None else selected)
    numbers = None if counts is None else (c_int * max(1, len(counts)))(*counts)
    _did(_lib.mg_slots(_c(label), _strings(icons), numbers, len(icons), columns, byref(v)))
    return None if v.value < 0 else v.value


# ---- since 1.14 -----------------------------------------------------------------


_PLAYER = ("", "play", "back", "next", "seek")
_MODELS = {"sphere": 0, "cube": 1, "gem": 2, "pyramid": 3, "torus": 4, "cylinder": 5, "knot": 6, "wave": 7}
_MODEL_STYLES = {"wire": 0, "dots": 1, "both": 2, "bold": 3}
_MASKS = {"none": 0, "round": 1, "ellipse": 2, "diamond": 3, "hexagon": 4, "star": 5, "heart": 6, "slant": 7, "arch": 8, "ticket": 9}
_FADES = {"left": 1, "top": 2, "right": 4, "bottom": 8}
_MICROPHONE = ("off", "starts", "on", "refused", "missing")
_VOICES = {"ring": 0, "orb": 1, "bars": 2, "line": 3}


def stepper(label: str, value: float, min: float = 0, max: float = 100, step: float = 1, format: str = "%.0f") -> float:
    """A number between - and +."""
    return _float(value, lambda p: _lib.mg_stepper(_c(label), p, min, max, step, _c(format)))


def like(label: str, on: bool, count: int = -1, icon: str = "heart") -> bool:
    """A heart that pops. A count below 0 shows no number."""
    v = c_int(on)
    _did(_lib.mg_like(_c(label), _c(icon), byref(v), count))
    return v.value != 0


def swatches(label: str, colors: Sequence[int], index: int) -> int:
    """One of several colors, each 0xRRGGBBAA. Returns which one."""
    v = c_int(index)
    _did(_lib.mg_swatches(_c(label), (c_uint * builtins.max(1, len(colors)))(*colors), len(colors), byref(v)))
    return v.value


def compass(label: str, degrees: float, size: float = 0) -> float:
    """A direction: 0 is north, 90 is east. With Shift in steps of 15."""
    return _float(degrees, lambda p: _lib.mg_compass(_c(label), p, size))


def battery(label: str, percent: float, charging: bool = False) -> None:
    _lib.mg_battery(_c(label), percent, charging)


def player(id: str, title: str, artist: str, position: float, length: float, playing: bool) -> tuple[float, bool, str]:
    """The buttons and the time of a song, in seconds. You play it.
    Returns the position, whether it plays, and what was done: "play", "back", "next", "seek" or ""."""
    at, on = c_float(position), c_int(playing)
    before = at.value
    action = _lib.mg_player(_c(id), _c(title), _c(artist), byref(at), length, byref(on))
    _did(action)
    return position if at.value == before else at.value, on.value != 0, _PLAYER[action]


def quote(text: str, who: str = "") -> None:
    _lib.mg_quote(_c(text), _c(who) if who else None)


def code_box(label: str, code: str) -> bool:
    """Colored code with a button that copies it. True when it was copied."""
    return _lib.mg_code_box(_c(label), _c(code)) != 0


def carousel(label: str, cards: Sequence[str], index: int, height: float = 0) -> int:
    """Cards to swipe through, each "icon | title | text". Returns which one is in front."""
    v = c_int(index)
    _did(_lib.mg_carousel(_c(label), _strings(cards), len(cards), byref(v), height))
    return v.value


def wheel(label: str, items: Sequence[str], index: int, height: float = 0) -> int:
    """A drum to turn, as on phones."""
    v = c_int(index)
    _did(_lib.mg_wheel(_c(label), _strings(items), len(items), byref(v), height))
    return v.value


def trend(label: str, value: str, change: str, history: Iterable[float]) -> None:
    """A number with its history. A change that begins with - is red."""
    values, count = _floats(history)
    _lib.mg_trend(_c(label), _c(value), _c(change), values, count)


def model(label: str, shape: str, turn: float = 0, style: Literal["wire", "dots", "both", "bold"] = "wire", height: float = 0) -> float:
    """A sphere, cube, gem, pyramid, torus, cylinder, knot or wave to turn with the mouse. Returns the turn in degrees."""
    return _float(turn, lambda p: _lib.mg_model(_c(label), _pick(_MODELS, shape), _pick(_MODEL_STYLES, style), p, height))


def mask(shape: str = "none", round: float = 0, fade: Sequence[str] = (), fade_percent: float = 20) -> _Part:
    """What is drawn inside is cut to a shape, fades out at some sides, or both.

    shape: round, ellipse, diamond, hexagon, star, heart, slant, arch, ticket or none. round: 0 to 100. fade: "left", "top", "right", "bottom".
    """
    _lib.mg_mask_begin(_pick(_MASKS, shape), round, sum(_pick(_FADES, side) for side in fade), fade_percent)
    return _Part(_lib.mg_mask_end)


def microphone(on: bool) -> bool:
    """Nothing listens before this or ``microphone_button``. Nothing is stored or sent."""
    return _lib.mg_microphone(on) != 0


def microphone_state() -> str:
    """off, starts, on, refused or missing."""
    return _MICROPHONE[_lib.mg_microphone_state()]


def microphone_level() -> float:
    """0 to 1, as loud as people hear it."""
    return _lib.mg_microphone_level()


def microphone_speaking() -> bool:
    """True while somebody speaks, also in the short pauses between words."""
    return _lib.mg_microphone_speaking() != 0


def microphone_tune(gate: float = 0.16, gain: float = 1) -> None:
    """From which level on it counts as speaking, and how much louder it is made."""
    _lib.mg_microphone_tune(gate, gain)


def microphone_read(most: int = 4800) -> builtins.list[float]:
    """What was heard since the last call: one channel, 48000 samples in a second, -1 to 1."""
    data = (c_float * builtins.max(1, most))()
    return builtins.list(data)[: _lib.mg_microphone_read(data, most)]


def microphone_spectrum(bands: int = 32) -> builtins.list[float]:
    data = (c_float * builtins.max(1, bands))()
    _lib.mg_microphone_spectrum(data, bands)
    return builtins.list(data)[:bands]


def microphone_button(label: str, on: bool, round: bool = False) -> bool:
    """Switches the microphone, fills with the voice, and says why when it cannot listen."""
    v = c_int(on)
    _did(_lib.mg_microphone_button(_c(label), byref(v), round))
    return v.value != 0


def voice(label: str, detail: str = "", level: float = -1, style: Literal["ring", "orb", "bars", "line"] = "ring", height: float = 0) -> bool:
    """Shows who speaks. The level goes from 0 to 1, below 0 it is the microphone of this computer. True while they speak."""
    return _lib.mg_voice(_c(label), _c(detail), level, _pick(_VOICES, style), height) != 0


def theme_group(theme: str) -> str:
    """Nature, Work and so on. Yours for themes the program added."""
    return _s(_lib.mg_theme_group(_c(theme)))


def background_music(level: float) -> None:
    """What backgrounds that react to music hear, 0 to 1. Below 0 they listen by themselves."""
    _lib.mg_background_music(level)


def bloom_preset(name: str) -> bool:
    """How bright things bleed: soft, dreamy, neon ... see ``bloom_presets``."""
    return _lib.mg_bloom_preset(_c(name)) != 0


def bloom_presets() -> builtins.list[str]:
    return [_s(_lib.mg_bloom_preset_name(i)) for i in builtins.range(_lib.mg_bloom_preset_count())]


def glass_preset(name: str) -> bool:
    """What glass looks like: clear, frosted, crystal ... see ``glass_presets``."""
    return _lib.mg_glass_preset(_c(name)) != 0


def glass_presets() -> builtins.list[str]:
    return [_s(_lib.mg_glass_preset_name(i)) for i in builtins.range(_lib.mg_glass_preset_count())]


def radar(label: str, parts: Mapping[str, float], most: float = 0, height: float = 0) -> None:
    """Several qualities of one thing. ``most`` 0 is the largest one."""
    values, count = _floats(parts.values())
    _lib.mg_radar(_c(label), _strings(builtins.list(parts)), values, count, most, height)


def equalizer(label: str, bands: Mapping[str, float], min: float = -12, max: float = 12, height: float = 0) -> dict[str, float]:
    """Vertical sliders side by side. A double click goes to the middle. Returns the new values."""
    values, count = _floats(bands.values())
    _did(_lib.mg_equalizer(_c(label), values, _strings(builtins.list(bands)), count, min, max, height))
    return dict(zip(bands, values))


def levels(label: str, values: Optional[Iterable[float]] = None, height: float = 0, style: Literal["bars", "mirror", "line", "dots"] = "bars") -> None:
    """Moving bars for levels from 0 to 1. Without values they show what MeGUI plays right now."""
    data, count = (None, 0) if values is None else _floats(values)
    _lib.mg_levels(_c(label), data, count, height, _pick(_BARS, style))


# ---- clipboard, links, sounds and presets --------------------------------------------------


def clipboard() -> str:
    """The text in the clipboard, or "" when there is none."""
    return _s(_lib.mg_clipboard_get())


def set_clipboard(text: str) -> None:
    _lib.mg_clipboard_set(_c(text))


def open_link(address: str) -> bool:
    """In the browser. Only https:// and http://"""
    return _lib.mg_open_link(_c(address)) != 0


def sound_pack(name: str) -> bool:
    """Other sounds for all controls at once, see ``sound_packs()``. False when there is none with this name."""
    return _lib.mg_ui_sound_pack(_c(name)) != 0


def sound_packs() -> builtins.list[str]:
    found: builtins.list[str] = []
    while name := _s(_lib.mg_ui_sound_pack_name(len(found))):
        found.append(name)
    return found


def sounds() -> dict[str, str]:
    """The sounds that are there without a file, and the group of each one."""
    return {_s(_lib.mg_sound_preset(i)): _s(_lib.mg_sound_preset_group(i)) for i in builtins.range(_lib.mg_sound_preset_count())}


def soundtrack(name: str, volume: float = 0.5) -> bool:
    """Music or the sound of a place, over and over. ``""`` is silence. The same name again only changes the volume."""
    return _lib.mg_soundtrack(_c(name), volume) != 0


class Soundtrack(NamedTuple):
    name: str
    group: str
    about: str


def soundtracks() -> builtins.list[Soundtrack]:
    return [Soundtrack(_s(_lib.mg_soundtrack_name(i)), _s(_lib.mg_soundtrack_group(i)), _s(_lib.mg_soundtrack_about(i))) for i in builtins.range(_lib.mg_soundtrack_count())]


class Preset(NamedTuple):
    name: str
    group: str
    about: str
    whole: bool
    """A whole form, or a block to put into one."""

    @builtins.property
    def text(self) -> str:
        """Its form, for ``Form.parse`` or ``form.insert``."""
        return _s(_lib.mg_preset_text(_c(self.name)))


def presets() -> builtins.list[Preset]:
    """The forms and blocks that are built in: ``ui.Form.parse("login", ui.presets()[0].text)``"""
    names = [_lib.mg_preset_name(i) for i in builtins.range(_lib.mg_preset_count())]
    return [Preset(_s(name), _s(_lib.mg_preset_group(name)), _s(_lib.mg_preset_about(name)), _lib.mg_preset_whole(name) != 0) for name in names]


def theme_text() -> str:
    """The theme that is used now, as the text of a theme file."""
    return _s(_lib.mg_theme_text())


def parse_theme(name: str, text: str) -> bool:
    """Adds the text of a theme file to the themes."""
    return _lib.mg_theme_parse(_c(name), _c(text)) != 0


class Form:
    """A user interface from a file. Draw it in the designer, then ask for its controls by name.

    form = ui.Form.load("login.megui")
    form.run(lambda: form.event("ok") and sign_in(form.text("user")))
    """

    def __init__(self, name: str, ok: int):
        if not ok:
            raise ValueError(_s(_lib.mg_error()))
        self.name, self._id = name, _c(name)

    @classmethod
    def load(cls, path: Path) -> Form:
        """Reads a file made with the designer."""
        name = os.fspath(path)
        return cls(name, _lib.mg_form_load(_c(name), _c(name)))

    @classmethod
    def parse(cls, name: str, source: str) -> Form:
        """Reads the text of such a file."""
        return cls(name, _lib.mg_form_parse(_c(name), _c(source)))

    @classmethod
    def from_code(cls, name: str, code: str) -> Form:
        """Takes the form out of a program in any language, or draws what that program asks for."""
        return cls(name, _lib.mg_form_from_code(_c(name), _c(code)))

    def run(self, frame: Callable[[], Any], **options: bool) -> None:
        """Opens the app window and calls ``frame`` until it is closed. The options are those of ``run()``.
        Saving the file in the designer changes the running program at once."""
        width, height = self.size
        for _ in run(self.title, int(width), int(height), **options):
            self.live()
            self.window()
            frame()

    def window(self, fill: bool = True) -> int:
        """The form as a window. Returns how many controls reported something."""
        return _lib.mg_form_window(self._id, n.MG_WINDOW_FILL if fill else 0)

    def show(self) -> int:
        """The form inside the current window."""
        return _lib.mg_form_show(self._id)

    def live(self) -> bool:
        """Takes over changes of the file. Call it every frame; ``run`` does."""
        return _lib.mg_form_live(self._id) != 0

    @builtins.property
    def size(self) -> tuple[float, float]:
        """The size of its window."""
        w, h = c_float(), c_float()
        _lib.mg_form_size(self._id, byref(w), byref(h))
        return w.value, h.value

    @builtins.property
    def title(self) -> str:
        return _s(_lib.mg_form_title(self._id))

    def controls(self) -> builtins.list[str]:
        """The names of all its controls."""
        found: builtins.list[str] = []
        while name := _s(_lib.mg_form_control(self._id, len(found))):
            found.append(name)
        return found

    def gives(self, control: str) -> str:
        """What an event of the control is about: click, switch, number, range, choice, choices, text, date, color, or "" when it has none."""
        return _s(_lib.mg_form_gives(self._id, _c(control)))

    def event(self, control: str) -> bool:
        """Whether the control was clicked, or changed by the user, in this frame."""
        return _lib.mg_form_event(self._id, _c(control)) != 0

    def events(self) -> builtins.list[str]:
        """The names of all controls with an event in this frame."""
        found: builtins.list[str] = []
        while name := _s(_lib.mg_form_event_name(self._id, len(found))):
            found.append(name)
        return found

    def on(self, control: str) -> bool:
        return self.number(control) != 0

    def number(self, control: str, part: int = 0) -> float:
        """Choices count from 0. ``part``: 0 and 1 of a range, 0 to 2 of a date, 0 to 3 of a color."""
        return _lib.mg_form_number(self._id, _c(control), part)

    def text(self, control: str) -> str:
        """What is typed or chosen, or the label of the control."""
        return _s(_lib.mg_form_text(self._id, _c(control)))

    def set(self, control: str, value: Union[str, float, bool], part: int = 0) -> bool:
        """False when there is no such control, or no such choice."""
        if isinstance(value, str):
            return _lib.mg_form_set_text(self._id, _c(control), _c(value)) != 0
        return _lib.mg_form_set_number(self._id, _c(control), part, float(value)) != 0

    def property(self, control: str, name: str) -> str:
        """A property as it is in the file: text, items, enabled, max ..."""
        return _s(_lib.mg_form_get(self._id, _c(control), _c(name)))

    def set_property(self, control: str, name: str, value: Union[str, float, bool]) -> bool:
        return _lib.mg_form_set(self._id, _c(control), _c(name), _c(str(value).lower() if isinstance(value, bool) else value)) != 0

    def enable(self, control: str, on: bool = True) -> bool:
        return self.set_property(control, "enabled", on)

    def visible(self, control: str, on: bool = True) -> bool:
        return self.set_property(control, "visible", on)

    def rect(self, control: str) -> Optional[tuple[float, float, float, float]]:
        """Where the control was drawn: x, y, width, height. None when it is not visible."""
        r = (c_float * 4)()
        return tuple(r) if _lib.mg_form_rect(self._id, _c(control), r) else None  # type: ignore[return-value]

    def items(self, control: str, lines: Iterable[Any]) -> bool:
        """The lines of a list, drop-down, table or chart. In a table the cells are separated by |, and the first line is the header."""
        return self.set_property(control, "items", "\n".join(map(str, lines)))

    @staticmethod
    def line(text: str) -> str:
        """Text from outside as one line or cell: without line breaks, | and ##, which mean something there."""
        return " ".join(text.splitlines()).replace("|", "/").replace("##", "# #")

    def insert(self, text: str, into: str = "", x: float = 0, y: float = 0) -> int:
        """Puts the controls of another form or of a preset into this one, inside of the card or tabs ``into``. Returns how many."""
        return _lib.mg_form_insert(self._id, _c(text), _c(into), x, y)

    @builtins.property
    def animations(self) -> builtins.list[str]:
        """The names of the animations made in MeGUI Hub."""
        found: builtins.list[str] = []
        while name := _s(_lib.mg_form_animation(self._id, len(found))):
            found.append(name)
        return found

    def play(self, animation: str, *, back: bool = False) -> bool:
        """Plays an animation from its start, or backwards from where it is. False when there is none with this name."""
        return (_lib.mg_form_play_back if back else _lib.mg_form_play)(self._id, _c(animation)) != 0

    def stop(self, animation: str = "") -> bool:
        """Everything goes back to how it was. ``""`` stops all."""
        return _lib.mg_form_stop(self._id, _c(animation)) != 0

    def seek(self, animation: str, seconds: float) -> bool:
        """The animation stands still at that time."""
        return _lib.mg_form_seek(self._id, _c(animation), seconds) != 0

    def playing(self, animation: str = "") -> bool:
        return _lib.mg_form_playing(self._id, _c(animation)) != 0

    @builtins.property
    def page(self) -> str:
        """The page that is shown, when the file is a project with pages. A control of a page is called "page/control"."""
        return _s(_lib.mg_project_now(self._id))

    @builtins.property
    def pages(self) -> builtins.list[str]:
        return [_s(_lib.mg_project_page(self._id, i)) for i in builtins.range(_lib.mg_project_page_count(self._id))]

    def go(self, page: str) -> bool:
        """Shows a page. Controls with the property ``goes`` do this by themselves."""
        return _lib.mg_project_go(self._id, _c(page)) != 0

    def back(self) -> bool:
        return _lib.mg_project_back(self._id) != 0

    def save(self, path: Path) -> bool:
        return _lib.mg_form_save(self._id, _c(os.fspath(path))) != 0

    @builtins.property
    def source(self) -> str:
        """The text of the file."""
        return _s(_lib.mg_form_source(self._id))

    def set_opacity(self, opacity: float) -> bool:
        """How much one sees of the whole form, from 0 to 1. Controls have the property ``opacity``, from 0 to 100."""
        return self.set_property("", "opacity", builtins.round(opacity * 100))

    def host(self, your_name: str, port: int = 0, this_computer: bool = False) -> str:
        """Lets up to 3 others (4 with MeGUI Pro) work on this form. Returns the invitation for them. With ``this_computer`` only programs on it can join.
        What is sent is not encrypted: use it in networks you trust."""
        if not _lib.mg_collab_host(self._id, _c(your_name), port, n.MG_COLLAB_THIS_COMPUTER if this_computer else 0):
            raise OSError(_s(_lib.mg_error()))
        return _s(_lib.mg_collab_invitation(self._id))

    def join(self, invitation: str, your_name: str) -> bool:
        """Replaces this form by the one of the host as soon as it is connected, see ``sharing``. False when that is no invitation."""
        return _lib.mg_collab_join(self._id, _c(invitation), _c(your_name)) != 0

    def leave(self) -> None:
        """When the host leaves it ends for everybody. All keep the form."""
        _lib.mg_collab_leave(self._id)

    @builtins.property
    def sharing(self) -> Sharing:
        return _SHARING[_lib.mg_collab_state(self._id)]  # type: ignore[return-value]

    @builtins.property
    def sharing_message(self) -> str:
        """Why sharing ended or did not work."""
        return _s(_lib.mg_collab_message(self._id))

    @builtins.property
    def members(self) -> builtins.list[tuple[str, str]]:
        """The name of everybody in the form, you too, and what they are editing."""
        return [(_s(_lib.mg_collab_member(self._id, i)), _s(_lib.mg_collab_doing(self._id, i))) for i in builtins.range(_lib.mg_collab_count(self._id))]

    def designer(self) -> bool:
        """The designer for this form, as a window that fills the app. True when the user saved."""
        return _lib.mg_designer(self._id, n.MG_WINDOW_FILL) != 0


__all__ = [
    name
    for name, value in builtins.list(globals().items())
    if not name.startswith("_") and callable(value) and getattr(value, "__module__", None) == __name__ and name not in ("T",)
]
