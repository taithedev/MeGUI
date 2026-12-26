"""A modern immediate-mode GUI that looks finished by default.

    import megui as ui

    volume = 0.6
    for _ in ui.run("Hello", 460, 380):
        with ui.window("Hello"), ui.content():
            volume = ui.slider("Volume", volume, 0, 1)

Controls return the new value. ``changed()`` tells whether the last one was changed.
Colors are 0xRRGGBBAA. Icons are names, listed by ``icons()``.
"""
from ._ui import *  # noqa: F401,F403
from ._ui import __all__, version

__version__ = version()
