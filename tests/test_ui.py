"""Headless tests for the Python layer: python tests/test_ui.py. The core has its own suite on the cpp branch."""
import inspect
import os
import sys
import tempfile
import unittest
from ctypes import byref, c_float
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))
import megui as ui  # noqa: E402


class Tests(unittest.TestCase):
    def setUp(self):
        self.screen = ui.headless()
        self.addCleanup(self.screen.close)

    def draw(self, build, frames=1):
        for _ in range(frames):
            with self.screen.frame(), ui.window("W", 500, 560), ui.content():
                build()

    def click(self, x, y, build):
        self.screen.mouse(x, y)
        self.draw(build)
        self.screen.mouse_button(0, True)
        self.draw(build)
        self.screen.mouse_button(0, False)
        self.draw(build)

    def test_controls_write_back(self):
        s = {"on": False, "text": "h\u00e9llo \u20ac", "page": "home", "changes": 0}

        def build():
            s["a"] = ui.item("a", 0, 10)
            s["on"] = ui.toggle("Toggle", s["on"])
            s["changes"] += ui.changed()
            s["b"] = ui.item("b", 0, 10)
            s["text"] = ui.input("Text", s["text"])
            s["c"] = ui.item("c", 0, 10)
            s["page"] = ui.radio("Other", s["page"], ("a", "tuple"))

        self.draw(build, 30)
        a, b, c = s["a"], s["b"], s["c"]
        self.click(a.x + 20, a.y + 30, build)
        self.click(b.x + b.width - 20, b.y + 52, build)
        self.screen.type("\u00fc!")
        self.draw(build)
        self.click(c.x + 20, c.y + 30, build)
        self.assertEqual((s["on"], s["changes"], s["text"], s["page"]), (True, 1, "h\u00e9llo \u20ac\u00fc!", ("a", "tuple")))

    def test_drawing_changes_nothing(self):
        def build():
            self.assertEqual(ui.slider("S", 0.1, 0, 1), 0.1)
            self.assertEqual(ui.slider_int("I", 7, 0, 10, "%s%n"), 7)
            self.assertEqual(ui.number("N", 0.7, format="%.1f"), 0.7)
            self.assertEqual(ui.range("R", 1, 5, 0, 9), (1, 5))
            self.assertEqual(ui.combo("C", 1, ["a", "b"]), 1)
            self.assertEqual(ui.combo("Empty", 9, []), 9)
            self.assertEqual(ui.multi_combo("M", {"a", "c"}, ["a", "b", "c"]), {"a", "c"})
            self.assertEqual(ui.color("Color", (0.1, 0.2, 0.3, 0.4)), (0.1, 0.2, 0.3, 0.4))
            self.assertEqual(ui.keybind("K", 70), 70)
            self.assertEqual(ui.text_area("area", "a\nb", 60, code=True), "a\nb")
            ui.plot_line("p", [])
            ui.plot_bars("b", (i for i in range(5)))
            ui.stat("Stat", 12, history=[1, 2, 3])
            with ui.split("sp", 0.3, height=80) as ratio:
                self.assertEqual(ratio, 0.3)
                ui.next_pane()
            with ui.tree("Tree", "", None, 1) as (is_open, selected):
                self.assertEqual(selected, None)
            with ui.table("t", ["A", "B"]) as sort:
                self.assertEqual(sort, (None, False))
                ui.table_row()
                ui.cell(1)
                ui.cell("ok", "success")
            for part in (ui.popup("never"), ui.modal("m", "M"), ui.menu("File"), ui.settings(), ui.context_menu("c")):
                with part as is_open:
                    self.assertFalse(is_open)

        self.draw(build, 10)
        self.assertGreater(ui.stats()[1], 50)

    def test_docking_rows_and_motion(self):
        for target in (1, 2):
            for _ in range(60):
                shown = []

                def build():
                    nonlocal value, console
                    ui.bloom(1)
                    with ui.dock("d", 200):
                        for name in ("A", "Behind"):
                            with ui.dock_panel(name) as visible:
                                if visible:
                                    shown.append(name)
                        with ui.dock_panel_closable("B", "", console, "left", 0.3) as (visible, console):
                            if visible:
                                shown.append("B")
                    seen.clear()
                    for i in ui.rows("l", 100, 1_000_000, 20):
                        seen.append(i)
                        ui.item(str(i), 0, 20)
                    value = ui.animate("v", target, 0.2, "in_out")
                    with ui.motion("m", "zoom"), ui.group(4, 0, 0.9, 0.5):
                        ui.text("x")
                    ui.button("Go")
                    ui.effect("shine")
                    ui.drag_source("t", 1, "x")
                    self.assertIsNone(ui.drop_target("t"))
                    ui.text_effect("Hello", "wave")

                value, console, seen = 0, True, []
                self.draw(build)
            self.assertEqual((value, console, shown), (target, True, ["A", "B"]))
        self.assertTrue(seen[0] == 0 and 5 <= len(seen) < 12, seen)
        self.assertEqual(ui.keyframes([(0, 1), (1, 3)], 0.5, "linear"), 2)

    def test_separate_windows(self):
        lib, n = ui._ui._lib, ui._native
        desk = (c_float * 4)(0, 0, 1920, 1080)
        for _ in range(5):
            lib.mg_outside_frame(100, 50, desk, 1)
            with self.screen.frame(), ui.window("W", 500, 560), ui.dock("d", 200):
                with ui.dock_panel("Side", side="outside") as visible:
                    if visible:
                        ui.text("x")
                with ui.dock_panel("More", side="below", size=0.4) as visible:
                    if visible:
                        ui.text("y")
        out = n.mg_outside()
        self.assertEqual((lib.mg_outside_count(), lib.mg_outside_get(0, byref(out))), (1, 1))
        self.assertEqual((out.title, out.kind, out.pixel_width), (b"Side, More", n.MG_OUTSIDE_WINDOW, int(out.width)))

    def test_state(self):
        s = {"on": True, "name": "line \U0001f642"}

        def build():
            s["on"] = ui.toggle("On", s["on"])
            s["name"] = ui.input("Name", s["name"])

        self.draw(build)
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "\u00fc.state"
            self.assertTrue(ui.save_state(path))
            s.update(on=False, name="")
            self.assertTrue(ui.load_state(path))
        self.draw(build)
        self.assertEqual(s, {"on": True, "name": "line \U0001f642"})

    def test_mistakes_are_exceptions(self):
        with self.assertRaises(RuntimeError):
            ui.headless()
        with self.assertRaisesRegex(ValueError, "accent"):
            self.draw(lambda: ui.button("B", "loud"))
        with self.assertRaises(ValueError):
            ui.create_texture(b"123", 2, 2)
        with self.assertRaises(ZeroDivisionError):
            self.draw(lambda: [1 / 0 for _ in ui.rows("l", 50, 5, 10)])
        self.draw(lambda: ui.text("still fine"), 3)
        self.assertGreater(ui.stats()[1], 5)

    def test_names(self):
        self.assertEqual(len(ui.themes()), 10)
        self.assertIn("home", ui.icons())
        self.assertTrue(ui.theme("violet") and not ui.theme("nope"))
        self.assertEqual(ui.key_name(70), "F")
        self.assertEqual(ui.__version__, "1.3.0")
        for name in ui.__all__:
            self.assertTrue(inspect.isclass(getattr(ui, name)) or inspect.signature(getattr(ui, name)), name)


if __name__ == "__main__":
    os.environ.setdefault("PYTHONIOENCODING", "utf-8")
    unittest.main()
