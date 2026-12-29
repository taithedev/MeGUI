// Headless tests for the JavaScript layer: npm test. The core has its own suite on the cpp branch.
import assert from "node:assert/strict";
import { readFileSync, rmSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { afterEach, beforeEach, test } from "node:test";
import * as ui from "../index.js";

let screen;
beforeEach(() => { screen = ui.headless(); });
afterEach(() => screen.close());
const draw = (build, frames = 1) => { for (let i = 0; i < frames; i++) screen.frame(() => ui.window("W", 500, 560, () => ui.content(build))); };
const click = (x, y, build) => { screen.mouse(x, y); draw(build); screen.mouseButton(0, true); draw(build); screen.mouseButton(0, false); draw(build); };

test("controls write back", () => {
  const other = { any: "value" };
  let on = false, text = "h\u00e9llo \u20ac", page = "home", changes = 0, a, b, c;
  const build = () => {
    a = ui.item("a", 0, 10);
    on = ui.toggle("Toggle", on);
    if (ui.changed()) changes++;
    b = ui.item("b", 0, 10);
    text = ui.input("Text", text);
    c = ui.item("c", 0, 10);
    page = ui.radio("Other", page, other);
  };
  draw(build, 30);
  const at = [a, b, c];
  click(at[0].x + 20, at[0].y + 30, build);
  click(at[1].x + at[1].width - 20, at[1].y + 52, build);
  screen.type("\u00fc!");
  draw(build);
  click(at[2].x + 20, at[2].y + 30, build);
  assert.deepEqual([on, changes, text], [true, 1, "h\u00e9llo \u20ac\u00fc!"]);
  assert.equal(page, other);
});

test("tools", () => {
  const points = [[0, 0], [1, 1]], v3 = [1, 2, 3];
  let on = false, under, ran = 0, view = { x: 0, y: 0, zoom: 1 }, chosen = new Set([1]), box = { x: 5, y: 6, deleted: false };
  const build = () => {
    ui.undoKeys();
    on = ui.toggle("On", on);
    under = ui.item("under", 0, 1);
    ui.chart("c", { height: 120 }, () => { ui.axisX("Day"); ui.series("area", "A", [1, 4, 2]); ui.series("scatter", "B", [3, 1], { x: [0, 2], rgba: 0xff0000ff }); });
    ui.donut("d", { X: 1, Y: 2 }, 100); ui.rings("r", { A: 1.2, B: 0.5 }, 100);
    assert.deepEqual(ui.chips("Chips", ["A", "C"], ["A", "B", "C"]), ["A", "C"]);
    assert.deepEqual([ui.tile("Wi-Fi", true, "wifi", "Home"), ui.rating("Stars", 3), ui.iconPicker("Icon", "home"), ui.tabBar("bar", 1, ["Home", "You"], ["home", "user"])], [true, 3, "home", 1]);
    ui.heatmap("h", [[0, 1], [2, 3]], { height: 40 });
    ui.table("t", ["A", "B"], () => { for (let i = 0; i < 3; i++) { chosen = ui.multiSelect("t", ui.tableRow(chosen.has(i)), i, chosen, 3); ui.cell("x"); ui.cellControl(() => assert.equal(ui.knob("##k", 0.1, 0, 1), 0.1)); } });
    assert.equal(ui.nodes("n", 200, () => {
      box = ui.node(1, "One", "cube", box.x, box.y, 150, () => ui.nodeOutput(10, "Out"));
      assert(!ui.nodeLink(1, 10, 20) && !ui.nodeSelected(1));
    }), undefined);
    view = ui.canvas("v", 100, view, () => { ui.canvasItem(10, 10, 80); ui.text("x"); ui.canvasPoint(1, 1); ui.canvasMouse(); });
    assert.equal(ui.curve("Curve", points, 80), points);
    assert.equal(ui.timeline("tl", 1.1, 10, 100, () => { ui.track("T"); assert.deepEqual(ui.clip("C", 1.1, 3), [1.1, 3]); assert.equal(ui.trackKey("k", 2), 2); }), 1.1);
    assert.equal(ui.vector("V", v3), v3);
    ui.sliderVertical("S", 0.5, 0, 1, 100);
    assert.equal(ui.date("D", "2026-12-31"), "2026-12-31");
    assert.equal(ui.inputSuggest("City", "Rome", ["Rome", "Oslo"]), "Rome");
    assert.equal(ui.markdown("# Hi\n[a](b)"), undefined);
    ui.themeEditor(); ui.look(); ui.lookButton("theme", "colors");
    assert(ui.lookApply("megui-look 1\ntheme nord") && ui.lookText().includes("theme nord")); ui.lookReset(); assert.equal(ui.lookText(), "");
  };
  draw(build, 5);
  click(under.x + under.width - 15, under.y - 24, build);
  assert(on && ui.canUndo() && ui.undo());
  draw(build);
  assert(!on && ui.canRedo());
  assert.deepEqual([box, view, [...chosen]], [{ x: 5, y: 6, deleted: false }, { x: 0, y: 0, zoom: 1 }, [1]]);
  assert(Math.abs(ui.curveAt(points, 0.5) - 0.5) < 0.01);
  let look;
  const commands = () => screen.frame(() => { ui.palette(() => { if (ui.command("Alpha")) ran++; if (ui.command("Beta")) ran += 10; }); look = ui.inspector(); });
  ui.openPalette();
  for (let i = 0; i < 3; i++) commands();
  screen.type("bet");
  commands();
  screen.key(257, true);
  for (let i = 0; i < 3; i++) commands();
  assert.deepEqual([ran, look], [10, true]);
  assert.throws(() => draw(() => ui.date("D", "31.12.2026")), TypeError);
});

test("drawing changes nothing", () => {
  const tint = [0.1, 0.2, 0.3, 0.4], chosen = ["a", "c"];
  draw(() => {
    assert.equal(ui.slider("S", 0.1, 0, 1), 0.1);
    assert.equal(ui.sliderInt("I", 7, 0, 10, "%s%n"), 7);
    assert.equal(ui.number("N", 0.7), 0.7);
    assert.deepEqual(ui.range("R", 0.1, 5, 0, 9), [0.1, 5]);
    assert.equal(ui.combo("C", 1, ["a", "b"]), 1);
    assert.equal(ui.combo("Empty", 9, []), 9);
    assert.equal(ui.multiCombo("M", chosen, ["a", "b", "c"]), chosen);
    assert.equal(ui.color("Color", tint), tint);
    assert.equal(ui.keybind("K", 70), 70);
    assert.equal(ui.textArea("area", "a\nb", 60, { code: true }), "a\nb");
    ui.plotLine("p", []);
    ui.plotBars("b", new Uint8Array([1, 2, 3]));
    ui.stat("Stat", 12, "", "info", [1, 2, 3]);
    assert.equal(ui.split("sp", 0.3, () => ui.text("l"), () => ui.text("r"), { height: 80 }), 0.3);
    assert.equal(ui.tree("Tree", "", undefined, 1, (x) => x), undefined);
    ui.table("t", ["A", "B"], (column, descending) => { assert.deepEqual([column, descending], [undefined, false]); ui.tableRow(); ui.cell(1); ui.cell("ok", "success"); });
    const never = () => assert.fail("a closed part must not build");
    ui.popup("never", 100, never); ui.modal("m", "M", never); ui.menu("File", never); ui.settings(never); ui.contextMenu("c", never);
  }, 10);
  assert.ok(ui.stats().primitives > 50);
});

test("docking, long lists and motion", () => {
  let value = 0, open = true, shown = [], rows = [];
  for (const target of [1, 2]) {
    draw(() => {
      shown = []; rows = [];
      ui.bloom(1);
      ui.dock("d", 200, () => {
        for (const name of ["A", "Behind"]) assert.equal(ui.dockPanel(name, "", () => shown.push(name)), true);
        open = ui.dockPanel("B", "", { side: "left", size: 0.3, open }, () => shown.push("B"));
      });
      ui.list("l", 100, 1_000_000, 20, (i) => { rows.push(i); ui.item(String(i), 0, 20); });
      value = ui.animate("v", target, 0.2, "inOut");
      ui.motion("m", "zoom", () => ui.group(4, 0, 0.9, 0.5, () => ui.text("x")));
      ui.button("Go");
      ui.effect("shine");
      ui.dragSource("t", 1, "x");
      assert.equal(ui.dropTarget("t"), undefined);
      ui.textEffect("Hello", "wave");
    }, 60);
    assert.equal(value, target);
  }
  assert.deepEqual([shown, open, rows[0]], [["A", "B"], true, 0]);
  assert.ok(rows.length >= 5 && rows.length < 12, `${rows.length} rows`);
  assert.equal(ui.keyframes([[0, 1], [1, 3]], 0.5, "linear"), 2);
});

test("a separate window falls back to the app without a desktop", () => {
  let shown = false;
  draw(() => ui.dock("d", 200, () => { ui.dockPanel("Side", "", { side: "outside" }, () => { shown = true; }); }), 5);
  assert.ok(shown);
  assert.equal(ui.native.mg_outside_count(), 0);
});

test("state comes back", () => {
  const file = join(tmpdir(), `megui-\u00fc-${process.pid}.state`);
  let on = true, name = "line \u{1f642}";
  const build = () => { on = ui.toggle("On", on); name = ui.input("Name", name); };
  draw(build);
  assert.ok(ui.saveState(file));
  [on, name] = [false, ""];
  assert.ok(ui.loadState(file));
  rmSync(file);
  draw(build);
  assert.deepEqual([on, name], [true, "line \u{1f642}"]);
});

test("mistakes are errors, and the UI keeps working", () => {
  assert.throws(() => ui.headless(), /already running/);
  assert.throws(() => draw(() => ui.button("B", "loud")), /accent/);
  assert.throws(() => draw(() => ui.card("C", "icon")), /function/);
  assert.throws(() => draw(() => ui.text(Symbol("x"))), TypeError);
  assert.throws(() => draw(() => ui.tabs("t", 0, "abc")), /wrong type/);
  assert.throws(() => ui.createTexture(new Uint8Array(3), 2, 2), RangeError);
  assert.throws(() => draw(() => ui.card("C", () => ui.list("l", 50, 5, 10, () => { throw new Error("on purpose"); }))), /on purpose/);
  assert.throws(() => ui.native.mg_toggle("x", new Float32Array(1)), /wrong type/);
  draw(() => ui.sliderInt("Huge", 1e300, 0, 5), 3);
  assert.ok(ui.stats().primitives > 5);
});

test("styles and glass", () => {
  const file = join(tmpdir(), "megui-js-theme.txt");
  draw(() => {
    ui.customize({ accent: 0x112233FF, glassLight: 45 });
    const before = ui.styles();
    ui.styled({ accent: 0xFF8800FF, buttonRadius: 3 }, () => {
      assert.deepEqual([ui.styles().accent, ui.styles().buttonRadius], [0xFF8800FF, 3]);
      ui.button("Styled", "glass");
    });
    assert.deepEqual(ui.styles(), before);
    assert.throws(() => ui.styled({ accent: 1, nonsense: 2 }, () => {}), /nonsense/);
    assert.throws(() => ui.styled({ accent: 1 }, () => { throw new Error("on purpose"); }), /on purpose/);
    assert.deepEqual(ui.styles(), before);
    assert.ok(ui.addTheme("mine") && ui.saveTheme(file) && ui.theme("liquid") && ui.styles().liquid === 1);
    assert.ok(ui.loadTheme(file) && ui.styles().accent === 0x112233FF);
    ui.corners(12, 0, 12, 0);
    ui.glass("bar", 48, () => ui.button("In glass"));
    ui.glass("sheet", () => ui.text("Text"));
    ui.drawGlass(10, 10, 80, 40, 20, 0xFFFFFF20);
    ui.drawGlassPair([10, 10, 40, 40], [55, 10, 40, 40], 20, 16, 0);
    ui.drawRim(10, 10, 80, 40, 20);
  });
  rmSync(file, { force: true });
});

test("sounds", () => {
  const mix = new Float32Array(9600), heard = [];
  let on = false, a;
  draw(() => {
    ui.native.mg_sound_external(1);
    ui.uiSounds(1);
    assert.equal(ui.play("no such sound"), 0);
    assert.ok(ui.createSound("mine", new Array(4800).fill(0.5)) && ui.createTone("beep", "triangle", 440, 880, 0.1));
    assert.ok(!ui.loadSound("bad", new Uint8Array(20)) && !ui.loadSound("bad", "no such file"));
    const voice = ui.play("mine", { pan: -1, repeat: true });
    ui.native.mg_sound_mix(mix, 4800, 48000);
    assert.ok(ui.isPlaying(voice) && mix[2000] > 0.1 && Math.abs(mix[2001]) < 0.01);
    const level = ui.soundLevel();
    assert.ok(level.left > level.right);
    assert.equal(ui.soundSpectrum(16).length, 16);
    ui.setSound(voice, { volume: 0.5 });
    ui.stopSound();
    ui.uiSound("click", "beep");
    ui.visualizer("v");
  });
  const build = () => { heard.push(ui.uiEvent()); a = ui.item("a", 0, 10); on = ui.toggle("Toggle", on); };
  draw(build, 30);
  click(a.x + 20, a.y + 30, build);
  draw(build);
  assert.ok(on && heard.includes("on"), String(heard));
});

test("forms", () => {
  const form = ui.Form.parse("t", "megui form 1\nform title=T size=300,200\ntoggle on at=0,0 size=300,0 text=On\ninput name at=0,40 size=300,0 value=Ada\ncombo pick at=0,110 size=300,0 items=\"x\\ny\" value=1\nrange span at=0,150 size=300,0 value=20,80\n"), events = [];
  assert.ok(form.controls()[0] === "on" && form.gives("on") === "switch" && form.gives("nobody") === "");
  const build = () => { form.show(); events.push(...form.events()); };
  draw(build, 30);
  const r = form.rect("on");
  click(r.x + r.width - 12, r.y + r.height / 2, build);
  assert.deepEqual(events, ["on"]);
  assert.ok(form.on("on") && form.event("on"));
  assert.deepEqual([form.text("name"), form.text("pick"), form.number("pick"), form.number("span", 1)], ["Ada", "y", 1, 80]);
  assert.ok(form.set("pick", "x") && form.set("on", false) && form.set("name", "Eve") && !form.set("no", 1));
  assert.deepEqual([form.on("on"), form.number("pick"), form.text("name"), form.rect("no")], [false, 0, "Eve", null]);
  assert.ok(form.enable("on", false) && form.setProperty("on", "text", "Off") && !form.setProperty("on", "nothing", 1));
  assert.ok(form.property("on", "enabled") === "false" && form.title === "T" && form.size.width >= 300 && form.source.includes("text=Off"));
  screen.frame(() => form.designer());
  assert.throws(() => ui.Form.parse("bad", "nothing"), /Line 1/);
});

test("parts of pages", () => {
  let shown = true, more = false, step = 1, page = 3, see = 0.5, back = "galaxy", inside = 0, at;
  const build = () => {
    shown = ui.alert("Careful", "Text", "warning", shown);
    ui.alert("Saved");
    at = ui.item("at", 0, 1);
    more = ui.fold("More", more, () => { inside++; ui.text("inside"); }, "layers");
    assert.ok(!ui.avatar("Ada Lovelace", 0, "online") && ui.avatars("team", ["Ada", "Grace", "Alan"], 30, 2) === -1);
    ui.person("Ada", "Host", "away");
    step = ui.steps("s", step, ["One", "Two", "Three"]);
    assert.equal(ui.breadcrumbs("b", ["Home", "Here"]), -1);
    page = ui.pages("p", page, 20);
    ui.keyCaps("Ctrl+K", "Find");
    ui.skeleton("person");
    ui.empty("inbox", "Nothing", "Later");
    see = ui.opacity("Opacity", see);
    back = ui.backgroundPicker("Background", back);
  };
  draw(build, 30);
  click(at.x + 60, at.y + 26, build);
  draw(build, 30);
  assert.ok(more && inside > 0);
  assert.deepEqual([shown, step, page, see, back], [true, 1, 3, 0.5, "galaxy"]);
  assert.ok(ui.backgrounds().length === 182 && ui.backgrounds().includes("plasma") && ui.backgroundGroup("ocean") === "Nature" && ui.backgroundGroup("nope") === "");
});

test("working together", async () => {
  const a = ui.Form.parse("a", "megui form 1\nform title=T size=300,200\nbutton a at=0,0 size=100,30 text=A\n"), b = ui.Form.parse("b", "megui form 1\nform title=Mine\n");
  assert.ok(a.setOpacity(0.6) && a.property("", "opacity") === "60" && a.setProperty("a", "opacity", 40) && a.property("a", "opacity") === "40");
  assert.ok(!b.join("nonsense", "Grace") && a.sharing === "off" && a.members.length === 0);
  const until = async (ok) => {
    for (let i = 0; i < 4000; i++) { screen.frame(() => {}); if (ok()) return true; await new Promise((done) => setTimeout(done, 1)); }
    return false;
  };
  assert.ok(b.join(a.host("Ada", { thisComputer: true }), "Grace"));
  assert.ok(await until(() => b.sharing === "joined" && a.members.length === 2 && b.title === "T"), b.sharingMessage);
  assert.deepEqual([a.sharing, b.members[0].name, a.members[1].name], ["hosting", "Ada", "Grace"]);
  assert.ok(b.setProperty("a", "text", "Changed") && await until(() => a.property("a", "text") === "Changed"));
  a.leave();
  assert.ok(await until(() => b.sharing === "off") && b.title === "T");
});

test("the controls of 1.13", () => {
  const start = { seg: 1, pin: "12", pass: "abc", time: "09:30", day: "2026-12-24", stick: { x: 0, y: 0 }, faq: -1, slot: 1, bands: { 60: 3, "1k": 0.1 } }, s = { ...start };
  draw(() => {
    s.seg = ui.segmented("Size", s.seg, ["S", "M", "L"]);
    s.pin = ui.pin("Code", s.pin, 4);
    s.pass = ui.password("Password", s.pass);
    s.time = ui.clock("Time", s.time);
    s.day = ui.calendar("Day", s.day);
    s.stick = ui.joystick("Move", s.stick);
    s.faq = ui.faq("Help", { "How?": "Like this", "Why?": "Because" }, s.faq);
    s.slot = ui.slots("Bag", ["sword", "", "heart"], s.slot, { counts: [1, 0, 5] });
    s.bands = ui.equalizer("Sound", s.bands);
    assert.ok(!ui.hold("Delete", "trash") && !ui.price("Plus", "$4", ["All themes", "-Support"], { per: "a month", badge: "Popular" }));
    ui.bubble("Hello", true, { name: "Nova", time: "10:02" }); ui.countdown("Starts", 3700); ui.ticker("news", "Hello"); ui.activity("log", ["Built | all | now"], 0);
    assert.deepEqual([ui.stepper("Count", 3), ui.like("Like", true, { count: 4 }), ui.swatches("Color", [0xff0000ff, 0x00ff00ff], 1), ui.compass("Way", 0.1)], [3, true, 1, 0.1]);
    assert.deepEqual(ui.player("song", "Title", "Artist", { position: 5.1, length: 60, playing: true }), { position: 5.1, length: 60, playing: true, action: "" });
    assert.deepEqual([ui.carousel("Cards", 1, ["star | A | B", "heart | C | D"]), ui.wheel("Wheel", 2, ["a", "b", "c"]), ui.model("Body", "gem", 20.1, { style: "both" })], [1, 2, 20.1]);
    assert.ok(!ui.codeBox("Code", "let x;") && !ui.microphoneButton("Mic", false) && !ui.voice("Ada", { level: 0, style: "orb" }));
    ui.battery("Power", 40, true); ui.quote("Well said", "Ada"); ui.quote("Alone"); ui.trend("Sales", "12", "-3%", [1, 3, 2]);
    ui.mask("heart", () => ui.button("Cut")); ui.mask("star", { round: 20, fade: ["left", "bottom"] }, () => ui.button("Cut too"));
    ui.qr("Link", "https://example.com"); ui.health("Life", 20); ui.radar("Skills", { Speed: 3, Power: 5, Luck: 2 }); ui.levels("Level", [0.2, 0.9], { style: "dots" }); ui.levels("Now");
  }, 30);
  assert.deepEqual(s, start);
  assert.ok(ui.passwordStrength("") === 0 && ui.passwordStrength("abc") < ui.passwordStrength("Correct-horse-7-battery"));
  assert.throws(() => ui.clock("Time", "nine"), TypeError);
  assert.throws(() => ui.slots("Bag", ["a", "b"], 0, { counts: [1] }), RangeError);
});

test("presets, soundtracks and pages", () => {
  assert.ok(ui.soundPacks().includes("arcade") && ui.soundPack("arcade") && ui.soundPack("usual") && !ui.soundPack("nope"));
  assert.deepEqual([ui.microphoneState(), ui.microphoneLevel(), ui.microphoneSpeaking(), ui.microphoneRead(64).length, ui.microphoneSpectrum(8).length], ["off", 0, false, 0, 8]);
  assert.ok(ui.bloomPresets().includes("neon") && ui.bloomPreset("none") && !ui.bloomPreset("nope") && ui.glassPresets().includes("ice") && ui.themeGroup("violet"));
  assert.ok(ui.Form.fromCode("code", 'const form = ui.Form.parse("form", `megui form 1\nform title=A size=300,200\nbutton go at=0,0 size=90,34 text=Go\n`);\n').controls().includes("go"));
  assert.ok(ui.soundtracks().length === 43 && ui.sounds().some((s) => s.name === "success") && ui.soundtrack(ui.soundtracks()[0].name, 0.2) && ui.soundtrack(""));
  assert.ok(!ui.openLink("file:///nope") && ui.parseTheme("mine", ui.themeText()) && ui.themes().includes("mine"));
  const all = ui.presets();
  assert.deepEqual([all.length, all.filter((p) => p.whole).length], [200, 119]);
  const form = ui.Form.parse("preset", all.find((p) => p.whole).text), before = form.controls().length, added = form.insert(all.find((p) => !p.whole).text, { x: 10, y: 10 });
  assert.ok(added > 0 && form.controls().length === before + added && !form.animations.length && !form.playing() && !form.play("nope"));
  const shop = ui.Form.parse("shop", "megui project 1\nproject title=Shop start=home\n==== home\nmegui form 1\nform title=Home size=300,200\nlist l at=0,0 size=100,90 items=a\n==== cart\nmegui form 1\nform title=Cart size=300,200\n");
  assert.deepEqual(shop.pages, ["home", "cart"]);
  assert.ok(shop.items("home/l", ["one", ui.Form.line("a|b\nc##d")]) && shop.property("home/l", "items") === "one\na/b c# #d");
  assert.ok(shop.go("cart") && shop.page === "cart" && shop.back() && shop.page === "home" && !shop.go("nope"));
});

test("names and types", () => {
  assert.equal(ui.themes().length, 316);
  assert.ok(ui.icons().length >= 200 && ui.icons().includes("home"));
  assert.ok(ui.theme("violet") && !ui.theme("nope"));
  assert.equal(ui.keyName(70), "F");
  assert.equal(ui.version, JSON.parse(readFileSync(new URL("../package.json", import.meta.url), "utf8")).version);
  const types = new Set([...readFileSync(new URL("../index.d.ts", import.meta.url), "utf8").matchAll(/export (?:function|const|class) (\w+)/g)].map((m) => m[1]));
  assert.deepEqual([...types].sort(), Object.keys(ui).sort());
});
