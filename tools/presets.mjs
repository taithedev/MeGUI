// Turns the short descriptions in presets/*.mjs into form files, and those into src/presets.inc.
//   node tools/presets.mjs          writes presets/forms/<group>/<name>.megui and src/presets.inc
//   node tools/presets.mjs --check  only says whether they are up to date
// A description says what follows what. Places and sizes come from here, so the forms line up and nothing overlaps; tests/tests.cpp checks that.
import { mkdirSync, readFileSync, readdirSync, rmSync, writeFileSync, existsSync } from "node:fs";
import { dirname, join } from "node:path";
import { fileURLToPath, pathToFileURL } from "node:url";

const root = join(dirname(fileURLToPath(import.meta.url)), "..");
const GAP = 12, PAD = 14, HEAD = 44; // of the usual theme; HEAD: from the top of a card to what is inside

// How high the controls are that choose their own height, measured with the usual theme and rounded up.
const HIGH = { separator: 9, badge: 26, avatar: 44, steps: 54, crumbs: 28, pages: 30, keys: 28, toggle: 28, checkbox: 28, tile: 62, combo: 34, multi: 34, rating: 30, number: 32, slider: 38, range: 38, knob: 104, date: 34, color: 30, key: 30, iconpicker: 34, progress: 34, gauge: 124, spinner: 34, stat: 92, ticker: 30, hold: 36, time: 34, calendar: 272, health: 38, password: 74 };
const wraps = (text, w, size = 13.5) => Math.max(1, text.split("\n").reduce((n, l) => n + Math.max(1, Math.ceil(l.replace(/\*/g, "").length * size * 0.475 / w)), 0));

class Node {
    constructor(kind, props = {}, high = null) { this.kind = kind; this.props = props; this.high = high; }
    with(props) { Object.assign(this.props, props); return this; }
    as(name) { this.name = name; return this; }
    height(w) {
        const p = this.props;
        if (this.high != null) return typeof this.high === "function" ? this.high(w) : this.high;
        if (this.kind === "input") return p.style === "search" ? 34 : p.text ? 54 : 34;
        if (this.kind === "radio") return 30 * p.items.split("\n").length - 4;
        if (this.kind === "chips") { let x = 0, lines = 1; for (const s of p.items.split("\n")) { const n = Math.max(56, s.length * 7.6 + 32); if (x + n > w && x) { lines++; x = 0; } x += n; } return lines * 34 - 6; }
        if (this.kind === "segmented") return p.text ? 56 : 36;
        if (this.kind === "pin") return p.text ? 68 : 48;
        if (this.kind === "countdown") return p.text ? 86 : 66;
        if (this.kind === "activity") return 48 * p.items.split("\n").length;
        if (this.kind === "price") return 142 + 24 * p.items.split("\n").length;
        if (this.kind === "faq") return 48 * p.items.split("\n").length + 9 + 18.5 * Math.max(...p.items.split("\n").map((l) => wraps(l.split("|")[1] ?? "", w - 60)));
        if (this.kind === "bubble") return 16 + (p.hint ? 30 : 0) + 18.5 * wraps(p.text, w * 0.79 - 64);
        if (this.kind === "slots") { const n = p.items.replace(/\n$/, "").split("\n").length, c = p.max ?? 6, size = Math.min(64, (w - 6 * (c - 1)) / c); return (size + 6) * Math.ceil(n / c) - 6 + (p.text ? 20 : 0); }
        return HIGH[this.kind] ?? 30;
    }
}
class Row { constructor(parts, weights) { this.parts = parts; this.weights = weights; } }
class Box extends Node { constructor(kind, props, children) { super(kind, props); this.children = children; } }
class Tabs extends Node { constructor(pages, value = 0) { super("tabs", { items: Object.keys(pages).join("\n"), ...(value ? { value } : {}) }); this.pages = Object.values(pages); } }

const lines = (v) => Array.isArray(v) ? v.join("\n") : v;
const clean = (o) => Object.fromEntries(Object.entries(o).filter(([, v]) => v !== undefined && v !== ""));
const make = (kind, props, high) => new Node(kind, clean(props), high);
export const dsl = {
    title: (text) => make("label", { text, style: "title" }, (w) => 25 * wraps(text, w, 19)),
    dim: (text) => make("label", { text, style: "dim" }, (w) => 18 * wraps(text, w)),
    label: (text) => make("label", { text }, (w) => 19 * wraps(text, w)),
    fancy: (text, style, font) => make("label", { text, style, font, align: "center" }, Math.ceil((font ?? 19) * 1.56)),
    rich: (text, high = null) => make("markdown", { text }, high ?? ((w) => 20 * wraps(text, w))),
    icon: (icon, high = 44, style = "accent") => make("icon", { icon, style }, high),
    badge: (text, hint, style) => make("badge", { text, hint, style }),
    line: () => make("separator", {}),
    alert: (text, hint, style) => make("alert", { text, hint, style }, (w) => 42 + 18 * wraps(hint, w - 60)),
    person: (text, hint, style) => make("avatar", { text, hint, style }),
    steps: (items, value) => make("steps", { items: lines(items), value }),
    crumbs: (...items) => make("crumbs", { items: lines(items), value: items.length - 1 }),
    pages: (max, value) => make("pages", { max, value }),
    keys: (hint, text) => make("keys", { text, hint }),
    skeleton: (style, high) => make("skeleton", { style }, high),
    empty: (icon, text, hint, high = 160) => make("empty", { icon, text, hint }, high),
    picture: (value, high = 120) => make("effect", { value }, high),
    button: (text, icon, style) => make("button", { text, icon, style }, 34),
    big: (text, icon, style = "accent") => make("button", { text, icon, style }, 44),
    toggle: (text, on) => make("toggle", { text, value: on ? true : undefined }),
    check: (text, on) => make("checkbox", { text, value: on ? true : undefined }),
    tile: (text, hint, icon, on) => make("tile", { text, hint, icon, value: on ? true : undefined }),
    radio: (items, value) => make("radio", { items: lines(items), value }),
    combo: (text, items, value) => make("combo", { text, items: lines(items), value }),
    multi: (text, items, value) => make("multi", { text, items: lines(items), value }),
    chips: (items, value) => make("chips", { items: lines(items), value }),
    stars: (text, value) => make("rating", { text, value }),
    input: (text, hint, value) => make("input", { text, hint, value }),
    password: (text) => make("input", { text, style: "password" }),
    readonly: (text, value) => make("input", { text, value, style: "read only" }),
    search: (hint) => make("input", { hint, style: "search" }),
    area: (high, value, style) => make("textarea", { value, style }, high),
    number: (text, value, min, max, format, step) => make("number", { text, min, max, step, format, value }),
    slider: (text, value, min, max, format) => make("slider", { text, min, max, format, value }),
    range: (text, value, min, max, format) => make("range", { text, min, max, format, value }),
    knob: (text, value, min, max, format) => make("knob", { text, min, max, format, value }),
    date: (text, value) => make("date", { text, value }),
    color: (text, value) => make("color", { text, value }),
    key: (text, value) => make("key", { text, value }),
    progress: (text, value) => make("progress", { text, value }),
    gauge: (text, value, format = "%.0f%%") => make("gauge", { text, format, value }),
    spinner: () => make("spinner", {}),
    stat: (text, value, hint, style = "success") => make("stat", { text, hint, value, style }),
    list: (items, icon, high = 150, value = 0) => make("list", { items: lines(items), icon, value }, high),
    table: (items, high = 160) => make("table", { items: lines(items) }, high),
    chart: (values, style = "area", high = 150, text = "Value") => make("chart", { text, items: lines(values), style }, high),
    donut: (items, high = 160) => make("donut", { items: lines(items) }, high),
    bubble: (text, from, style) => make("bubble", { text, hint: from, style }),
    ticker: (text, step) => make("ticker", { text, step }),
    activity: (items, value = 0) => make("activity", { items: lines(items), value }),
    faq: (items, value = 0) => make("faq", { items: lines(items), value }),
    price: (text, cost, items, value, icon) => make("price", { text, hint: cost, icon, items: lines(items), value }),
    countdown: (value, text) => make("countdown", { text, value }),
    qr: (value, high = 150) => make("qr", { value }, high),
    segmented: (items, value = 0, text) => make("segmented", { text, items: lines(items), value }),
    hold: (text, icon, style = "danger") => make("hold", { text, icon, style }),
    pin: (text, max = 6, style) => make("pin", { text, max, style }),
    newpass: (text, hint) => make("password", { text, hint }),
    time: (text, value) => make("time", { text, value }),
    calendar: (value) => make("calendar", { value }),
    joystick: (text, high = 150) => make("joystick", { text }, high),
    slots: (items, max, text, value = 0) => make("slots", { text, items: lines(items).replace(/\n$/, "\n\n"), max, value }), // the end of a line belongs to it: an empty last one needs one more
    equalizer: (items, value, high = 160) => make("equalizer", { items: lines(items), min: -12, max: 12, value }, high),
    health: (text, value, max = 100, icon, style) => make("health", { text, icon, max, style, value }),
    radar: (items, max = 100, high = 210) => make("radar", { items: lines(items), max }, high),
    bars: (style = "bars", high = 80) => make("visualizer", { style }, high),
    shape: (style, high, props = {}) => make("shape", { style, ...props }, high),
    card: (text, icon, ...children) => new Box("card", clean({ text, icon }), children),
    tabs: (pages, value) => new Tabs(pages, value),
    row: (...parts) => new Row(parts),
    split: (weights, ...parts) => new Row(parts, weights),
    space: (high) => new Node("space", {}, high),
};

const quote = (v) => { const s = String(v); return s === "" || /[^A-Za-z0-9_.,#+-]/.test(s) ? '"' + s.replace(/\\/g, "\\\\").replace(/"/g, '\\"').replace(/\n/g, "\\n") + '"' : s; };
const slug = (s) => String(s).toLowerCase().normalize("NFD").replace(/[^a-z0-9]+/g, "_").replace(/^_+|_+$/g, "").replace(/^(\d)/, "n$1").slice(0, 22).replace(/_+$/, "");

function build(preset) {
    const used = new Set(), out = [];
    const nameOf = (n) => {
        const p = n.props, base = n.name ?? (slug((n.kind === "label" || n.kind === "markdown" ? "" : p.text) || (n.kind === "button" || n.kind === "icon" ? p.icon : "") || "") || n.kind);
        let name = base, k = 2;
        while (used.has(name)) name = base + k++;
        used.add(name);
        return name;
    };
    const natural = (n, w) => n instanceof Box ? HEAD + PAD + flow(n.children, w - 2 * PAD, null) : n instanceof Tabs ? 44 + Math.max(...n.pages.map((p) => flow(p, w, null))) : n.height(w);
    const widths = (r, w) => { const k = r.weights ?? r.parts.map(() => 1), all = k.reduce((a, b) => a + b, 0), room = w - GAP * (r.parts.length - 1); return k.map((v) => Math.floor(room * v / all)); };
    // Writes what is in the list, one below the other, and returns how high that is. emit null: only measures.
    function flow(list, w, emit) {
        let y = 0;
        for (const n of list) {
            const parts = n instanceof Row ? n.parts : [n], ws = n instanceof Row ? widths(n, w) : [w];
            const high = Math.ceil(Math.max(...parts.map((p, k) => natural(p, ws[k]))));
            let x = 0;
            parts.forEach((p, k) => {
                const last = k === parts.length - 1, own = last ? w - x : ws[k];
                if (emit && p.kind !== "space") emit(p, x, y, own, high, parts.length === 1 ? "left,top,right" : last ? "left,top,right" : "left,top");
                x += ws[k] + GAP;
            });
            y += high + GAP;
        }
        return Math.max(0, y - GAP);
    }
    const TALL = new Set(["button", "card", "tabs", "textarea", "list", "table", "chart", "donut", "effect", "shape", "icon", "empty", "skeleton", "qr", "joystick", "equalizer", "radar", "visualizer"]);
    const emitter = (depth, page) => (n, x, y, w, high, anchor) => {
        const own = n instanceof Box || n instanceof Tabs || ["textarea", "list", "table", "chart", "donut", "equalizer", "radar", "visualizer"].includes(n.kind) ? high : Math.ceil(natural(n, w));
        const props = { at: `${x},${y}`, size: `${w},${TALL.has(n.kind) ? own : 0}`, ...(page ? { page } : {}), ...n.props, anchor };
        if (anchor === "left,top") delete props.anchor;
        const value = props.value; delete props.value;
        if (value !== undefined) props.value = value;
        out.push("  ".repeat(depth) + n.kind + " " + nameOf(n) + Object.entries(props).map(([k, v]) => ` ${k}=${quote(v)}`).join(""));
        if (n instanceof Box) flow(n.children, w - 2 * PAD, emitter(depth + 1, 0));
        if (n instanceof Tabs) n.pages.forEach((p, k) => flow(p, w, emitter(depth + 1, k)));
    };
    const high = flow(preset.parts, preset.w, emitter(0, 0));
    const { title = preset.name, ...head } = preset.head;
    return `megui form 1\nform title=${quote(title)} size=${preset.w},${Math.max(60, high)}${Object.entries(head).map(([k, v]) => ` ${k}=${quote(v)}`).join("")}\n${out.join("\n")}\n`;
}

const presets = [];
/** form: a whole window. block: a part to put into one. */
const add = (whole) => (group, name, icon, about, w, head, ...parts) => presets.push({ whole, group, name, icon, about, w, head, parts });
for (const file of readdirSync(join(root, "presets")).filter((f) => f.endsWith(".mjs")).sort()) (await import(pathToFileURL(join(root, "presets", file)))).default({ ...dsl, form: add(true), block: add(false) });

const order = [...new Set(presets.map((p) => p.whole + p.group))];
presets.sort((a, b) => order.indexOf(a.whole + a.group) - order.indexOf(b.whole + b.group)); // the gallery shows a group once
const names = new Set();
for (const p of presets) { if (names.has(p.name)) throw new Error(`Two presets are called "${p.name}"`); names.add(p.name); p.text = build(p); p.file = `presets/forms/${slug(p.group)}/${slug(p.name)}.megui`; }

const raw = (s) => { const parts = []; for (let k = 0; k < s.length; k += 8000) parts.push(`R"megui(${s.slice(k, k + 8000)})megui"`); return parts.join("\n"); }; // compilers limit the length of one
const inc = `// Made by tools/presets.mjs from presets/*.mjs: ${presets.filter((p) => p.whole).length} forms and ${presets.filter((p) => !p.whole).length} blocks\n` +
    presets.map((p) => `{${JSON.stringify(p.name)}, ${JSON.stringify(p.group)}, ${JSON.stringify(p.icon)}, ${JSON.stringify(p.about)}, ${p.whole}, ${raw(p.text)}},\n`).join("");
const files = [["src/presets.inc", inc], ...presets.map((p) => [p.file, p.text])];
if (process.argv.includes("--check")) {
    const old = files.filter(([f, t]) => !existsSync(join(root, f)) || readFileSync(join(root, f), "utf8").replace(/\r\n/g, "\n") !== t);
    if (old.length) { console.error(`Out of date, run node tools/presets.mjs: ${old.slice(0, 5).map(([f]) => f).join(", ")}`); process.exit(1); }
} else {
    rmSync(join(root, "presets/forms"), { recursive: true, force: true });
    for (const [f, t] of files) { mkdirSync(dirname(join(root, f)), { recursive: true }); writeFileSync(join(root, f), t); }
}
console.log(`${presets.filter((p) => p.whole).length} forms and ${presets.filter((p) => !p.whole).length} blocks`);
