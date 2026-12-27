// The web module without a browser: every kind of argument and result has to match the Node.js version.
import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import { test } from "node:test";
import * as node from "../index.js";
import * as web from "../web.js";

// Both are the same module with other functions behind it, so they take turns.
const load = () => web.load({ wasm: readFileSync(new URL("../web/megui.wasm", import.meta.url)) });

test("the same UI gives the same results", async () => {
  const results = [];
  for (const ui of [node, web]) {
    if (ui === web) await load();
    const s = ui.headless(), out = [], state = { on: false, text: "h\u00e9llo \u20ac", size: 5, page: 1, color: [0.1, 0.2, 0.3, 1], range: [2, 8], pick: 0, big: "x".repeat(20000) };
    const at = {};
    const build = () => ui.window("W", 500, 640, () => ui.content(() => {
      at.toggle = ui.item("a", 0, 4);
      state.on = ui.toggle("Toggle", state.on);
      at.text = ui.item("b", 0, 4);
      state.text = ui.input("Text", state.text);
      at.slider = ui.item("c", 0, 4);
      state.size = ui.slider("Size", state.size, 0, 10);
      state.color = ui.color("Color", state.color);
      state.pick = ui.combo("Pick", state.pick, ["One", "Zw\u00f6lf", "\u4e09"]);
      state.big = ui.input("Big", state.big);
      ui.text("Text");
    }));
    const draw = (n = 1) => { while (n--) s.frame(build); };
    const click = (x, y) => { s.mouse(x, y); draw(); s.mouseButton(0, true); draw(); s.mouseButton(0, false); draw(); };
    draw(30);
    click(at.toggle.x + 20, at.toggle.y + 24);
    click(at.text.x + at.text.width - 20, at.text.y + 48);
    s.type("\u{1F600}z\u00e9");
    draw(3);
    click(at.slider.x + at.slider.width / 4, at.slider.y + 44);
    out.push(state, at, ui.version, ui.icons().length, ui.native.mg_theme_name(3), ui.native.mg_look_apply("megui-look 1\ntheme nord"), ui.native.mg_look_text(), ui.native.mg_theme_color_get(10));
    s.close();
    results.push(out);
  }
  assert.equal(results[0][0].on, true);
  assert.notEqual(results[0][0].size, 5);
  assert.deepEqual(results[1], results[0]);
});
test("wrong arguments are refused", async () => {
  await load();
  assert.throws(() => web.native.mg_toggle("x", "no array"), TypeError);
  assert.throws(() => web.native.mg_toggle("x", new Float32Array(1)), TypeError);
  assert.throws(() => web.native.mg_combo("x", new Int32Array(1), "no list", 1), TypeError);
  assert.equal(web.native.mg_toggle("x", null), 0);
});
