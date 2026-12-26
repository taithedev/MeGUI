// Every kind of control, with docking and effects.
// Run it:            node examples/showcase.js
// Render to a file:  node examples/showcase.js --shot out.png --theme violet --page 1
import { parseArgs } from "node:util";
import * as ui from "../index.js";

const { values: args } = parseArgs({ options: { shot: { type: "string" }, theme: { type: "string", default: "emerald" }, back: { type: "string", default: "waves" }, page: { type: "string", default: "0" } } });
const PAGES = [["Requests", "globe"], ["Editor", "code"], ["Monitor", "chart"]];
const METHODS = ["GET", "POST", "PUT", "DELETE"], RETRY = ["Never", "On errors", "Always"];
const services = [
  { name: "accounts", time: 18, state: "Healthy" }, { name: "billing", time: 41, state: "Healthy" },
  { name: "search", time: 212, state: "Slow" }, { name: "uploads", time: 77, state: "Healthy" },
];
const latency = Array.from({ length: 90 }, (_, i) => 60 + 22 * Math.sin(i * 0.16) + 9 * Math.sin(i * 0.53) + i * 0.2);
const traffic = [31, 44, 40, 58, 63, 71, 66, 82, 90, 77, 95, 88];

const s = {
  page: PAGES[Number(args.page)][0], tab: 0, find: "", method: 1, url: "https://api.example.com/v1/orders", token: "", cache: true, follow: true, compress: false,
  timeout: 12, retry: 1, backoff: 1.5, near: 200, far: 299, log: ["Headers", "Body"], limit: true, rate: 240, console: true, tint: [0.25, 0.82, 0.62, 1],
  script: 'import * as ui from "megui";\n\n// Your variables are the state\nlet speed = 40;\n\nawait ui.open("Demo", 640, 480, () => {\n  ui.window("Demo", () => ui.content(() => {\n    speed = ui.slider("Speed", speed, 0, 100);\n    if (ui.button("Reset")) speed = 40;\n  }));\n});\n',
  lines: [["info", "09:14:02", "GET /v1/orders 200 in 18 ms"], ["warning", "09:14:05", "GET /v1/search 200 in 212 ms"], ["success", "09:14:09", "Deploy finished"]],
};

function requests() {
  ui.columns(2, () => {
    ui.card("Request", "globe", () => {
      s.method = ui.combo("Method", s.method, METHODS);
      s.url = ui.input("Address", s.url, "https://");
      s.token = ui.input("Access token", s.token, "Paste your token", { password: true });
      ui.row(2, () => {
        if (ui.button("Send", "accent", "play")) {
          ui.notify("success", "201 Created", "Finished in 41 ms.");
          ui.burst("ring");
        }
        ui.effect("shine");
        if (ui.button("Save", "default", "save")) ui.notify("info", "Request saved");
      });
    });
    ui.card("Report", "list", () => {
      s.log = ui.multiCombo("Log", s.log, ["Headers", "Body", "Timing"]);
      [s.near, s.far] = ui.range("Accept status", s.near, s.far, 100, 599);
      s.tint = ui.color("Highlight", s.tint);
    });
    ui.nextColumn();
    ui.card("Behavior", "sliders", () => {
      s.cache = ui.toggle("Cache responses", s.cache);
      s.follow = ui.toggle("Follow redirects", s.follow);
      ui.describe("Smaller uploads, a little more work.");
      s.compress = ui.toggle("Compress body", s.compress);
      s.timeout = ui.slider("Timeout", s.timeout, 1, 60, "%.0f s");
      for (const [i, name] of RETRY.entries()) s.retry = ui.radio(name, s.retry, i);
      s.backoff = ui.number("Backoff", s.backoff, 0.5, 0, 10, "%.1f");
    });
    s.limit = ui.cardToggle("Rate limit", "clock", s.limit, () => {
      s.rate = ui.sliderInt("Requests per minute", s.rate, 1, 600);
    });
  });
}

function monitor() {
  ui.dock("main", () => {
    ui.dockPanel("Latency", "chart", { size: 0.5 }, () => {
      ui.row(2, () => {
        ui.stat("Median", "31 ms", "-4 ms", "success", latency.slice(20));
        ui.stat("Errors", "0.42%", "+0.1%", "warning", traffic);
      });
      ui.plotLine("latency", latency, 190);
    });
    ui.dockPanel("Services", "layers", { side: "right", size: 0.4 }, () => {
      ui.table("services", ["Name", "Time", "Status"], (column, descending) => {
        const key = ["name", "time", "state"][column];
        const rows = key ? services.toSorted((a, b) => (a[key] < b[key] ? -1 : a[key] > b[key] ? 1 : 0)) : services;
        for (const { name, time, state } of descending ? rows.toReversed() : rows) {
          ui.tableRow();
          ui.cell(name);
          ui.cell(`${time} ms`);
          ui.cell(state, state === "Slow" ? "warning" : "success");
        }
      });
      ui.row(2, () => { ui.gauge("CPU", "62%", 0.62); ui.gauge("Memory", "48%", 0.48); });
    });
    s.console = ui.dockPanel("Console", "terminal", { side: "bottom", size: 0.3, open: s.console }, () => {
      ui.log("log", 0, () => { for (const line of s.lines) ui.logLine(...line); });
    });
  });
}

const pages = { Requests: requests, Editor: () => { s.script = ui.textArea("code", s.script, 0, { lineNumbers: true, code: true }); }, Monitor: monitor };
let frame = 0;
await ui.open("MeGUI for JavaScript", 1100, 760, { systemFrame: true, hidden: args.shot !== undefined }, () => {
  if (frame === 0) { ui.theme(args.theme); ui.bloom(0.6); ui.pageMotion("up"); }
  if (args.shot && frame === 60) ui.screenshot(args.shot);
  if (args.shot && frame === 61) ui.quit();
  frame++;

  ui.background(args.back);
  ui.window("Showcase", 960, 660, () => {
    ui.sidebar(() => {
      ui.brand("NOVA", "MeGUI for Node.js", "planet");
      ui.navGroup("Tools");
      for (const [name, icon] of PAGES) s.page = ui.nav(name, icon, s.page, name);
      ui.sidebarBottom();
      ui.profile("taithedev", "Pro plan");
    });
    ui.header(() => {
      if (s.page === "Requests") s.tab = ui.tabs("tab", s.tab, ["Build", "History"]);
      else ui.title(s.page);
      ui.headerRight();
      s.find = ui.search("search", s.find, "Search settings");
      if (ui.windowControls()) ui.quit();
    });
    ui.filter(s.find);
    ui.content(pages[s.page]);
    ui.filter();
    const { drawCalls, primitives } = ui.stats();
    ui.footer("Nova Studio", `Draw calls: ${drawCalls}  |  Primitives: ${primitives}`);
  });
});
