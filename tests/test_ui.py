"""Headless tests for the Python layer: python tests/test_ui.py. The core has its own suite on the cpp branch."""
import datetime
import inspect
import os
import time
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

    def test_new_in_1_14(self):
        def build():
            self.assertEqual((ui.stepper("Count", 3, 0, 9), ui.like("Like", True, 4), ui.swatches("Color", [0xFF0000FF, 0x00FF00FF], 1), ui.compass("Way", 0.1)), (3, True, 1, 0.1))
            self.assertEqual(ui.player("song", "Title", "Artist", 5.1, 60, True), (5.1, True, ""))
            self.assertEqual((ui.carousel("Cards", ["star | A | B", "heart | C | D"], 1), ui.wheel("Wheel", ["a", "b", "c"], 2), ui.model("Body", "gem", 20.1, "both")), (1, 2, 20.1))
            self.assertEqual((ui.code_box("Code", "x = 1"), ui.microphone_button("Mic", False), ui.voice("Ada", level=0, style="orb")), (False, False, False))
            ui.battery("Power", 40, True), ui.quote("Well said", "Ada"), ui.quote("Alone"), ui.trend("Sales", "12", "-3%", [1, 3, 2])
            with ui.mask("star", 20, ["left", "bottom"]):
                ui.button("Cut")

        self.draw(build, 5)
        self.assertEqual((ui.microphone_state(), ui.microphone_level(), ui.microphone_speaking(), ui.microphone_read(64), len(ui.microphone_spectrum(8))), ("off", 0, False, [], 8))
        self.assertTrue("neon" in ui.bloom_presets() and ui.bloom_preset("none") and not ui.bloom_preset("nope") and "ice" in ui.glass_presets() and ui.theme_group("violet"))
        form = ui.Form.from_code("code", 'form = ui.Form.parse("form", """megui form 1\nform title=A size=300,200\nbutton go at=0,0 size=90,34 text=Go\n""")\n')
        self.assertIn("go", form.controls())
        self.assertRaises(ValueError, ui.Form.from_code, "none", "print(1)")
        self.assertRaises(ValueError, lambda: ui.model("Body", "banana"))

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

    def test_tools(self):
        points, view, day = [(0, 0), (1, 1)], ui.View(), datetime.date(2026, 12, 31)
        s = {"on": False, "x": 5, "y": 6, "chosen": {1}, "ran": 0, "city": "Rome", "v": (1, 2, 3), "time": 1, "clip": (1, 3), "key": 2, "look": False}

        def build():
            ui.undo_keys()
            s["on"] = ui.toggle("On", s["on"])
            s["under"] = ui.item("under", 0, 1)
            with ui.chart("c", 120):
                ui.axis_x("Day")
                ui.series("area", "A", [1, 4, 2])
                ui.series("scatter", "B", [3, 1], [0, 2], 0xFF0000FF)
            ui.donut("d", {"X": 1, "Y": 2}, 100)
            ui.rings("r", {"A": 1.2, "B": .5}, 100)
            self.assertEqual(ui.chips("Chips", {"A", "C"}, ["A", "B", "C"]), {"A", "C"})
            self.assertEqual((ui.tile("Wi-Fi", True, "wifi", "Home"), ui.rating("Stars", 3), ui.icon_picker("Icon", "home")), (True, 3, "home"))
            self.assertEqual(ui.tab_bar("bar", 1, {"Home": "home", "You": "user"}), 1)
            ui.heatmap("h", [[0, 1], [2, 3]], 40)
            with ui.table("t", ["A", "B"]):
                for i in range(3):
                    s["chosen"] = ui.multi_select("t", ui.table_row(i in s["chosen"]), i, s["chosen"], 3)
                    ui.cell("x")
                    with ui.cell_control() as visible:
                        if visible:
                            self.assertEqual(ui.knob("##k", 0.5, 0, 1), 0.5)
            with ui.nodes("n", 200) as graph:
                with ui.node(1, "One", "cube", s["x"], s["y"], 150) as box:
                    ui.node_output(10, "Out")
                s["x"], s["y"] = box.x, box.y
                self.assertFalse(box.deleted or ui.node_link(1, 10, 20) or ui.node_selected(1))
            self.assertIsNone(graph.connected)
            with ui.canvas("v", view, 100):
                ui.canvas_item(10, 10, 80)
                ui.text("x")
                ui.canvas_point(1, 1), ui.canvas_mouse()
            self.assertIs(ui.curve("Curve", points, 80), points)
            with ui.timeline("tl", s["time"], 10, 100) as s["time"]:
                ui.track("T")
                s["clip"] = ui.clip("C", *s["clip"])
                s["key"] = ui.track_key("k", s["key"])
            s["v"] = ui.vector("V", s["v"])
            ui.slider_vertical("S", 0.5, 0, 1, 100)
            self.assertEqual(ui.date("D", day), day)
            s["city"] = ui.input_suggest("City", s["city"], ["Rome", "Oslo"])
            self.assertIsNone(ui.markdown("# Hi\n[a](b)"))
            ui.theme_editor(); ui.look(); ui.look_button("theme", "colors")
            assert ui.look_apply("megui-look 1\ntheme nord") and "theme nord" in ui.look_text()
            ui.look_reset(); assert ui.look_text() == ""

        self.draw(build, 5)
        r = s["under"]
        self.screen.mouse(r.x + r.width - 15, r.y - 24)
        self.draw(build)
        self.screen.mouse_button(0, True)
        self.draw(build)
        self.screen.mouse_button(0, False)
        self.draw(build)
        self.assertTrue(s["on"] and ui.can_undo() and ui.undo())
        self.draw(build)
        self.assertTrue(not s["on"] and ui.can_redo())
        self.assertEqual((s["x"], s["chosen"], s["v"], s["time"], s["clip"], s["key"], s["city"], view.zoom), (5, {1}, (1, 2, 3), 1, (1, 3), 2, "Rome", 1))
        self.assertAlmostEqual(ui.curve_at(points, 0.5), 0.5, 2)

        def commands():
            with ui.palette() as is_open:
                if is_open:
                    s["ran"] += ui.command("Alpha") + 10 * ui.command("Beta")
            s["look"] = ui.inspector(True)

        ui.open_palette()
        self.draw(commands, 3)
        self.screen.type("bet")
        self.draw(commands)
        self.screen.key(257, True)
        self.draw(commands, 3)
        self.assertEqual((s["ran"], s["look"]), (10, True))
        with self.assertRaisesRegex(ValueError, "scatter"):
            self.draw(lambda: ui.series("pie", "x", []))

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

    def test_styles_and_glass(self):
        file = Path(tempfile.gettempdir()) / "megui-py-theme.txt"
        self.addCleanup(lambda: file.unlink(missing_ok=True))

        def build():
            ui.customize(accent=0x112233FF, glass_light=45)
            before = ui.styles()
            with ui.styled(accent=0xFF8800FF, button_radius=3):
                self.assertEqual((ui.styles()["accent"], ui.styles()["button_radius"]), (0xFF8800FF, 3))
                ui.button("Styled", "glass")
            self.assertEqual(ui.styles(), before)
            with self.assertRaises(ValueError):
                ui.styled(accent=1, nonsense=2)
            self.assertEqual(ui.styles(), before)
            self.assertTrue(ui.add_theme("mine") and ui.save_theme(file) and ui.theme("liquid"))
            self.assertEqual(ui.styles()["liquid"], 1)
            self.assertTrue(ui.load_theme(file))
            self.assertEqual(ui.styles()["accent"], 0x112233FF)
            ui.corners(12, 0, 12, 0)
            with ui.glass("bar", 48):
                ui.button("In glass")
            ui.draw_glass(10, 10, 80, 40, 20, 0xFFFFFF20)
            ui.draw_glass_pair((10, 10, 40, 40), (55, 10, 40, 40), 20, 16, 0)
            ui.draw_rim(10, 10, 80, 40, 20)

        self.draw(build)

    def test_sounds(self):
        heard, state = [], {"on": False}

        def sounds():
            ui.ui_sounds(1)
            self.assertEqual(ui.play("no such sound"), 0)
            self.assertTrue(ui.create_sound("mine", [0.5] * 4800) and ui.create_tone("beep", "triangle", 440, 880, 0.1))
            self.assertFalse(ui.load_sound("bad", b"not a sound") or ui.load_sound("bad", "no such file"))
            voice = ui.play("mine", pan=-1, repeat=True)
            self.assertTrue(ui.is_playing(voice))
            ui.set_sound(voice, 0.5)
            ui.stop_sound()
            ui.ui_sound("click", "beep")
            ui.ui_sound("click", None)
            self.assertEqual((len(ui.sound_spectrum(16)), len(ui.sound_level())), (16, 2))
            ui.visualizer("v")

        def build():
            heard.append(ui.ui_event())
            item = ui.item("a", 0, 10)
            state["at"] = (item.x + 20, item.y + item.height + 20)
            state["on"] = ui.toggle("Toggle", state["on"])

        self.draw(sounds)
        self.draw(build, 30)
        self.click(*state["at"], build)
        self.draw(build)
        self.assertTrue(state["on"] and "on" in heard, heard)

    def test_forms(self):
        form = ui.Form.parse("t", "megui form 1\nform title=T size=300,200\ntoggle on at=0,0 size=300,0 text=On\ninput name at=0,40 size=300,0 value=Ada\ncombo pick at=0,110 size=300,0 items=\"x\\ny\" value=1\nrange span at=0,150 size=300,0 value=20,80\n")
        events = []

        def build():
            form.show()
            events.extend(form.events())

        self.draw(build, 30)
        x, y, w, h = form.rect("on")
        self.click(x + w - 12, y + h / 2, build)
        self.assertEqual(events, ["on"])
        self.assertTrue(form.on("on") and form.event("on"))
        self.assertEqual((form.text("name"), form.text("pick"), form.number("pick"), form.number("span", 1)), ("Ada", "y", 1, 80))
        self.assertTrue(form.set("pick", "x") and form.set("on", False) and form.set("name", "Eve") and not form.set("no", 1))
        self.assertEqual((form.on("on"), form.number("pick"), form.text("name"), form.rect("no")), (False, 0, "Eve", None))
        self.assertTrue(form.enable("on", False) and form.set_property("on", "text", "Off") and not form.set_property("on", "nothing", 1))
        self.assertEqual((form.property("on", "enabled"), form.title, form.size[0] >= 300, "text=Off" in form.source), ("false", "T", True, True))
        with self.screen.frame():
            form.designer()
        with self.assertRaisesRegex(ValueError, "Line 1"):
            ui.Form.parse("bad", "nothing")

    def test_parts_of_pages(self):
        state = {"open": True, "fold": False, "step": 1, "page": 3, "opacity": 0.5, "back": "galaxy", "inside": 0}

        def build():
            state["open"] = ui.alert("Careful", "Text", "warning", state["open"])
            ui.alert("Saved")
            at = ui.item("at", 0, 1)
            state["at"] = (at[0] + 60, at[1] + 26)
            with ui.fold("More", state["fold"], "layers") as state["fold"]:
                if state["fold"]:
                    state["inside"] += 1
                    ui.text("inside")
            self.assertFalse(ui.avatar("Ada Lovelace", presence="online"))
            self.assertIsNone(ui.avatars("team", ["Ada", "Grace", "Alan"], 30, 2))
            ui.person("Ada", "Host", "away")
            state["step"] = ui.steps("s", state["step"], ["One", "Two", "Three"])
            self.assertIsNone(ui.breadcrumbs("b", ["Home", "Here"]))
            state["page"] = ui.pages("p", state["page"], 20)
            ui.key_caps("Ctrl+K", "Find")
            ui.skeleton("person")
            ui.empty("inbox", "Nothing", "Later")
            state["opacity"] = ui.opacity("Opacity", state["opacity"])
            state["back"] = ui.background_picker("Background", state["back"])

        self.draw(build, 30)
        self.click(*state["at"], build)
        self.draw(build, 30)
        self.assertTrue(state["fold"] and state["inside"])
        self.assertEqual([state[k] for k in ("open", "step", "page", "opacity", "back")], [True, 1, 3, 0.5, "galaxy"])
        self.assertEqual((len(ui.backgrounds()), ui.background_group("ocean"), ui.background_group("nope")), (182, "Nature", ""))

    def test_working_together(self):
        a, b = ui.Form.parse("a", "megui form 1\nform title=T size=300,200\nbutton a at=0,0 size=100,30 text=A\n"), ui.Form.parse("b", "megui form 1\nform title=Mine\n")
        self.assertTrue(a.set_opacity(0.6) and a.set_property("a", "opacity", 40))
        self.assertEqual((a.property("", "opacity"), a.property("a", "opacity")), ("60", "40"))
        self.assertFalse(b.join("nonsense", "Grace"))
        self.assertEqual((a.sharing, a.members), ("off", []))

        def until(ok):
            for _ in range(4000):
                with self.screen.frame():
                    pass
                if ok():
                    return True
                time.sleep(0.001)
            return False

        self.assertTrue(b.join(a.host("Ada", this_computer=True), "Grace"))
        self.assertTrue(until(lambda: b.sharing == "joined" and len(a.members) == 2 and b.title == "T"), b.sharing_message)
        self.assertEqual((a.sharing, b.members[0][0], a.members[1][0]), ("hosting", "Ada", "Grace"))
        self.assertTrue(b.set_property("a", "text", "Changed") and until(lambda: a.property("a", "text") == "Changed"))
        a.leave()
        self.assertTrue(until(lambda: b.sharing == "off") and b.title == "T")

    def test_new_controls(self):
        state = {"seg": 1, "pin": "12", "pass": "abc", "time": datetime.time(9, 30), "day": datetime.date(2026, 12, 24), "stick": (0.0, 0.0), "faq": None, "slot": 1, "eq": {"60": 3.0, "1k": 0.0}}

        def controls():
            state["seg"] = ui.segmented("Size", state["seg"], ["S", "M", "L"])
            state["pin"] = ui.pin("Code", state["pin"], 4)
            state["pass"] = ui.password("Password", state["pass"])
            state["time"] = ui.clock("Time", state["time"])
            state["day"] = ui.calendar("Day", state["day"])
            state["stick"] = ui.joystick("Move", state["stick"])
            state["faq"] = ui.faq("Help", {"How?": "Like this", "Why?": "Because"}, state["faq"])
            state["slot"] = ui.slots("Bag", ["sword", "", "heart"], state["slot"], counts=[1, 0, 5])
            state["eq"] = ui.equalizer("Sound", state["eq"])
            self.assertFalse(ui.hold("Delete", "trash") or ui.price("Plus", "$4", ["All themes", "-Support"], "a month", badge="Popular"))
            ui.bubble("Hello", True, "Nova", "10:02"), ui.countdown("Starts", 3700), ui.ticker("news", "Hello"), ui.activity("log", ["Built | all | now"], 0)
            ui.qr("Link", "https://example.com"), ui.health("Life", 20), ui.radar("Skills", {"Speed": 3, "Power": 5, "Luck": 2}), ui.levels("Level", [0.2, 0.9], style="dots"), ui.levels("Now")

        self.draw(controls, 30)
        self.assertEqual((state["seg"], state["pin"], state["pass"], state["time"], state["day"], state["faq"], state["slot"], state["eq"]),
                         (1, "12", "abc", datetime.time(9, 30), datetime.date(2026, 12, 24), None, 1, {"60": 3.0, "1k": 0.0}))
        self.assertEqual((ui.password_strength(""), ui.password_strength("abc") < ui.password_strength("Correct-horse-7-battery")), (0, True))
        with self.assertRaises(ValueError):
            ui.slots("Bag", ["sword", "heart"], counts=[1])

    def test_presets_and_sounds(self):
        self.assertIn("arcade", ui.sound_packs())
        self.assertTrue(ui.sound_pack("arcade") and ui.sound_pack("usual") and not ui.sound_pack("nope"))
        self.assertEqual((len(ui.soundtracks()), "success" in ui.sounds()), (43, True))
        self.assertTrue(ui.soundtrack(ui.soundtracks()[0].name, 0.2) and ui.soundtrack(""))
        self.assertFalse(ui.open_link("file:///nope"))
        presets = ui.presets()
        self.assertEqual((len(presets), sum(p.whole for p in presets)), (200, 119))
        whole, block = next(p for p in presets if p.whole), next(p for p in presets if not p.whole)
        form = ui.Form.parse("preset", whole.text)
        before = len(form.controls())
        added = form.insert(block.text, x=10, y=10)
        self.assertTrue(added > 0 and len(form.controls()) == before + added)
        self.assertEqual((form.animations, form.playing(), form.play("nope")), ([], False, False))
        self.assertTrue(ui.parse_theme("mine", ui.theme_text()) and "mine" in ui.themes())
        lines = ui.Form.parse("lines", "megui form 1\nform title=T\nlist l at=0,0 size=100,90 items=a\n")
        self.assertTrue(lines.items("l", ["one", ui.Form.line("a|b\nc##d")]))
        self.assertEqual(lines.property("l", "items"), "one\na/b c# #d")

    def test_projects(self):
        text = "megui project 1\nproject title=Shop start=home\n==== home\nmegui form 1\nform title=Home size=300,200\nbutton go at=0,0 size=100,30 text=Go goes=cart\n==== cart\nmegui form 1\nform title=Cart size=300,200\nbutton pay at=0,0 size=100,30 text=Pay\n"
        shop = ui.Form.parse("shop", text)
        self.assertEqual(shop.pages, ["home", "cart"])
        self.assertTrue(shop.go("cart") and shop.page == "cart" and shop.back() and shop.page == "home" and not shop.go("nope"))

    def test_names(self):
        self.assertEqual(len(ui.themes()), 316)
        self.assertIn("home", ui.icons())
        self.assertGreaterEqual(len(ui.icons()), 200)
        self.assertTrue(ui.theme("violet") and not ui.theme("nope"))
        self.assertEqual(ui.key_name(70), "F")
        self.assertEqual(ui.__version__, "1.14.0")
        for name in ui.__all__:
            self.assertTrue(inspect.isclass(getattr(ui, name)) or inspect.signature(getattr(ui, name)), name)


if __name__ == "__main__":
    os.environ.setdefault("PYTHONIOENCODING", "utf-8")
    unittest.main()
