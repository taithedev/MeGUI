// node tests/mcp.mjs <megui_mcp>: talks to the server as an AI would.
import { spawn } from "node:child_process";
import { existsSync, mkdtempSync, readFileSync, rmSync, writeFileSync, mkdirSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";
const exe = process.argv[2], dir = mkdtempSync(join(tmpdir(), "megui-mcp-ü-")), out = mkdtempSync(join(tmpdir(), "megui-out-"));
const p = spawn(exe, ["--folder", dir], { stdio: ["pipe", "pipe", "inherit"] });
let bad = 0, checks = 0, buffer = "", id = 0;
const waiting = new Map();
p.stdout.setEncoding("utf8");
p.stdout.on("data", (d) => { buffer += d; for (let n; (n = buffer.indexOf("\n")) >= 0;) { const m = JSON.parse(buffer.slice(0, n)); buffer = buffer.slice(n + 1); waiting.get(m.id)?.(m); waiting.delete(m.id); } });
const send = (o) => p.stdin.write(JSON.stringify(o) + "\n");
const ask = (method, params) => new Promise((ok, no) => { const k = ++id; const t = setTimeout(() => no(new Error("no answer: " + method + " " + JSON.stringify(params))), 40000); waiting.set(k, (m) => { clearTimeout(t); ok(m); }); send({ jsonrpc: "2.0", id: k, method, params }); });
const check = (ok, what) => { checks++; if (!ok) { bad++; console.log("  FAILED", what); } };
const call = async (name, args = {}) => { const m = await ask("tools/call", { name, arguments: args }); const r = m.result ?? { isError: true, content: [{ text: m.error.message }] }; return { error: !!r.isError, text: r.content.at(-1).text, image: r.content[0].type === "image" ? Buffer.from(r.content[0].data, "base64") : null }; };
try {
  const hello = await ask("initialize", { protocolVersion: "2025-03-26", capabilities: {}, clientInfo: { name: "test", version: "1" } });
  check(hello.result.protocolVersion === "2025-03-26" && hello.result.capabilities.tools, "initialize");
  check((await ask("initialize", { protocolVersion: "1999-01-01" })).result.protocolVersion === "2025-06-18", "an unknown version");
  send({ jsonrpc: "2.0", method: "notifications/initialized" });
  const list = (await ask("tools/list", {})).result.tools;
  check(list.length >= 11 && list.every((t) => t.name && t.description && t.inputSchema.type === "object"), "tools/list");
  check((await ask("nothing", {})).error?.code === -32601 && (await ask("tools/call", { name: "nothing" })).error, "unknown names");
  check((await call("megui_guide")).text.includes("- button:") && (await call("list_forms")).text.includes("No forms"), "guide and list");
  check((await call("list_presets", { what: "forms", search: "sign in" })).text.includes("Sign in with a picture (form"), "presets");
  for (const what of ["themes", "backgrounds", "icons", "sounds", "soundtracks", "control sounds"]) { const t = (await call("list_looks", { what })).text; check(t.split(", ").length >= 8, what); }
  let r = await call("create_form", { path: "sub/login", preset: "Sign in with a picture", props: { theme: "nord", title: "Grüße \"quoted\"" } });
  check(!r.error && existsSync(join(dir, "sub/login.megui")), "create: " + r.text);
  const file = () => readFileSync(join(dir, "sub/login.megui"), "utf8");
  check(file().includes("Grüße"), "utf-8"); check((await call("create_form", { path: "sub/login" })).error, "never overwrites");
  r = await call("edit_form", { path: "sub/login.megui", changes: [{ do: "add", kind: "card", name: "extra", props: { at: "0,500", size: "300,120", text: "More" } }, { do: "add", kind: "combo", name: "lang", into: "extra", props: { at: "0,0", size: "200,38", items: ["English", "Deutsch"], value: "1", text: "Language" } }, { do: "set", props: { size: "380,640", background: "aurora" } }] });
  check(!r.error && r.text.includes("added lang") && /^ {2}combo lang .*English\\nDeutsch/m.test(file()), "edit: " + r.text);
  const before = file();
  for (const c of [[{ do: "set", name: "lang", props: { text: "X" } }, { do: "remove", name: "nobody" }], [{ do: "add", kind: "rocket" }], [{ do: "set", name: "lang", props: { colour: "red" } }], [{ do: "set", props: { theme: "nope" } }], [{ do: "move", name: "extra", into: "extra" }], [{ do: "add", kind: "button", into: "lang" }], [{ do: "add", kind: "button", props: { icon: "no-such-icon" } }], [{ do: "add", kind: "button", props: { style: "huge" } }], []]) { r = await call("edit_form", { path: "sub/login", changes: c }); check(r.error && file() === before, "all or nothing: " + JSON.stringify(c) + " " + r.text); }
  r = await call("edit_form", { path: "sub/login", changes: [{ do: "add", kind: "button", name: "over", props: { at: "0,500", size: "300,60", text: "On top" } }] }); check(/over|extra/.test(r.text) && r.text.includes("problem"), "it says what overlaps: " + r.text);
  await call("edit_form", { path: "sub/login", changes: [{ do: "rename", name: "over", to: "under" }, { do: "back", name: "under" }, { do: "remove", name: "under" }] }); check(!file().includes("under"), "rename, back, remove");
  r = await call("look_at_form", { path: "sub/login" });
  if (r.image) check(r.image.subarray(1, 4).toString() === "PNG" && r.image.readUInt32BE(16) >= 380 && r.image.length > 20000, "picture"); else console.log("  no picture on this computer: " + r.text);
  if (process.argv[3] && r.image) writeFileSync(process.argv[3], r.image);
  r = await call("pages", { path: "sub/login", do: "add", page: "welcome", preset: "Sales overview" }); check(!r.error && file().startsWith("megui project 1") && file().includes("==== welcome"), "pages add: " + r.text);
  r = await call("edit_form", { path: "sub/login", page: "welcome", changes: [{ do: "add", kind: "button", name: "out", props: { at: "0,0", text: "Out", goes: "home", sound: "pop" } }] }); check(!r.error && file().includes("goes=home"), "edit a page: " + r.text);
  r = await call("pages", { path: "sub/login", do: "rename", page: "home", to: "start" }); check(!r.error && file().includes("goes=start") && file().includes("==== start"), "rename a page: " + r.text);
  check((await call("read_form", { path: "sub/login", page: "nope" })).error && (await call("read_form", { path: "sub/login" })).text.includes("start, welcome"), "read a page");
  r = await call("form_code", { path: "sub/login", language: "C#" }); check(r.text.includes("start/"), "code");
  r = await call("pages", { path: "sub/login", do: "remove", page: "start" }); check(!r.error && !file().includes("==== start"), "remove a page: " + r.text); check((await call("pages", { path: "sub/login", do: "remove", page: "welcome" })).error, "the last one stays");
  r = await call("write_form", { path: "sub/login", text: "nonsense" }); check(r.error, "write nonsense"); r = await call("write_form", { path: "sub/login", text: "megui form 1\nform title=A size=200,100\n" }); check(!r.error && file().includes("title=\"A\"") || file().includes("title=A"), "write");
  // nothing outside of the folder, and nothing but forms
  writeFileSync(join(out, "secret.megui"), "megui form 1\n"); mkdirSync(join(dir, "x"));
  for (const path of [join(out, "secret.megui"), "../" + out.split(/[\\/]/).pop() + "/secret.megui", "x/../../x.megui", "a.txt", "", "C:\\Windows\\win.ini", "/etc/passwd", "\\\\server\\share\\a.megui"]) for (const t of ["read_form", "create_form", "write_form", "look_at_form"]) { r = await call(t, { path, text: "megui form 1\n" }); check(r.error, t + " " + path); }
  // broken lines do not stop it
  for (const l of ["{", "[1,2", "\"x", "{\"id\":1,\"method\":\"\\ud800\"}", "[".repeat(5000), "null", "{}", "{\"a\":tru}", "\u0000"]) p.stdin.write(l + "\n");
  check((await ask("ping", {})).result, "still there");
} catch (e) { bad++; console.log("  FAILED", e.message); }
p.stdin.end();
const code = await new Promise((ok) => p.on("exit", ok));
check(code === 0, "exit " + code);
rmSync(dir, { recursive: true, force: true }); rmSync(out, { recursive: true, force: true });
console.log(`${checks} checks, ${bad} failed`);
process.exit(bad ? 1 : 0);
