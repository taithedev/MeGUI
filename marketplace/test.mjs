// node test.mjs: the marketplace with a new database, over HTTP.
import { mkdtempSync, rmSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { serve } from "./server.mjs";
import { database } from "./neon.mjs";
const dir = mkdtempSync(join(tmpdir(), "market-")), admin = "admin-secret-for-the-test";
let time = 1e12, bad = 0, checks = 0;
const s = await serve({ port: 0, host: "127.0.0.1", file: join(dir, "t.db"), admin, proxy: true, now: () => ++time });
const check = (ok, what) => { checks++; if (!ok) { bad++; console.log("  FAILED", what); } };
const ask = async (method, path, body, more = {}, ip = "1.1.1.1") => { const r = await fetch(`http://127.0.0.1:${s.port}${path}`, { method, headers: { "x-forwarded-for": ip, ...(body !== undefined && { "content-type": "application/json" }), ...more }, body: body === undefined ? undefined : typeof body === "string" ? body : JSON.stringify(body) }); const t = await r.text(); let j; try { j = JSON.parse(t); } catch { /* the page */ } return { status: r.status, t, j, h: r.headers }; };
const form = (n) => `megui form 1\nform title="Form ${n}" size=300,200\nbutton ok at=0,0 text="Ünï ${n}"\n`, up = (n, more = {}, ip) => ask("POST", "/api/forms", { name: "Form " + n, about: "About " + n, group: "Games", author: "Ann", text: form(n), ...more }, {}, ip);
const list = async (q = "") => (await ask("GET", "/api/forms" + q)).j;
try {
  check((await list()).forms.length === 0 && (await ask("GET", "/")).t.includes("Nothing has been shared"), "empty");
  const a = await up(1); check(a.status === 201 && /^[0-9a-f]{16}$/.test(a.j.id) && a.j.key.length >= 30, "upload"); check((await up(1)).status === 409, "twice");
  const one = (await list()).forms[0]; check(one.text === form(1) && one.author === "Ann" && !JSON.stringify(one).includes("hash") && !("key" in one), "no secrets in the list");
  for (const [n, more] of [["no name", { name: " " }], ["no author", { author: "" }], ["no form", { text: "hello" }], ["empty", { text: "" }], ["number", { text: 5 }], ["large", { text: form(2) + "x".repeat(70000) }], ["link", { text: form(2) + "button b goes=https://bad.example\n" }], ["link 2", { text: form(2) + 'button b goes="HTTP://bad.example"\n' }], ["code", { text: 'megui form 1\nform title=a shader="vec3 effect(vec2 uv, float a, float t) { for(;;); }"\n' }], ["zero", { text: form(2) + "\u0000" }], ["half", { text: form(2) + "\ud800" }]]) check((await up("bad", more)).status === 400, n);
  check((await ask("POST", "/api/forms", "{", {})).status === 400 && (await ask("POST", "/api/forms", "null")).status === 400 && (await ask("POST", "/api/forms", "x".repeat(300000))).status === 413 && (await ask("POST", "/api/forms", "{}", { "content-type": "text/plain" })).status === 415, "broken requests");
  const evil = await up(3, { name: "<script>alert(1)</script>", about: "a\nb\u202Ec\u0007", author: "'; DROP TABLE forms; --", group: "Nothing" }); check(evil.status === 201, "odd names");
  const f3 = (await list("?q=script")).forms[0]; check(f3?.about === "a b c" && f3.group === "Other", "cleaned"); const web = await ask("GET", "/"); check(!web.t.includes("<script>") && web.h.get("content-security-policy").includes("default-src 'none'"), "the page is safe");
  check((await list("?q=%25")).forms.length === 0 && (await list("?q=_orm")).forms.length === 0 && (await list("?q=ABOUT%201")).forms.length === 1 && (await list("?q=" + encodeURIComponent("' OR 1=1 --"))).forms.length === 0 && (await list("?group=Games")).forms.length === 1, "search");
  for (let k = 0; k < 8; k++) check((await up("more " + k)).status === 201, "upload " + k); check((await up("too many")).status === 429 && (await up("other computer", {}, "2.2.2.2")).status === 201, "ten a day");
  const p0 = await list(), p1 = await list("?page=1"); check(p0.forms.length === 11 && !p0.more && p1.forms.length === 0, "pages"); await up("12", {}, "3.3.3.3"); await up("13", {}, "3.3.3.3"); const q0 = await list(), q1 = await list("?page=1"); check(q0.forms.length === 12 && q0.more && q1.forms.length === 1 && !q1.more, "pages 2"); check((await list("?page=-5")).forms.length === 12 && (await list("?page=abc")).forms.length === 12, "odd pages");
  for (const w of ["like", "like", "used", "used"]) await ask("POST", `/api/forms/${a.j.id}/${w}`); await ask("POST", `/api/forms/${a.j.id}/like`, undefined, {}, "9.9.9.9"); const l = (await list("?sort=liked")).forms[0]; check(l.id === a.j.id && l.likes === 2 && l.downloads === 1, "each computer counts once");
  check((await ask("DELETE", `/api/forms/${a.j.id}`)).status === 403 && (await ask("DELETE", `/api/forms/${a.j.id}`, undefined, { authorization: "Bearer " + evil.j.key })).status === 403 && (await ask("DELETE", `/api/forms/${a.j.id}`, undefined, { authorization: "Bearer " + a.j.key })).status === 200 && (await ask("GET", `/api/forms/${a.j.id}`)).status === 404, "only yours");
  const e = `/api/forms/${evil.j.id}`; for (let k = 0; k < 5; k++) await ask("POST", e + "/report"); check((await ask("GET", e)).status === 200, "one computer cannot hide it"); await ask("POST", e + "/report", undefined, {}, "4.4.4.4"); await ask("POST", e + "/report", undefined, {}, "5.5.5.5"); check((await ask("GET", e)).status === 404 && !(await list("?q=script")).forms.length, "three reports hide it");
  const boss = { authorization: "Bearer " + admin }; await ask("POST", e + "/report", undefined, boss); check((await ask("GET", e)).status === 200, "the owner shows it again"); check((await ask("DELETE", e, undefined, boss)).status === 200, "the owner deletes it");
  check((await ask("GET", "/api/nothing")).status === 404 && (await ask("PUT", "/api/forms")).status === 404 && (await ask("GET", "/api/forms/../../x")).status === 404, "other addresses");
  let got; const pg = database("postgresql://u:p@ep-a-b-pooler.c-1.example.tech/neondb?sslmode=require", async (url, o) => { got = { url, ...JSON.parse(o.body) }; return got.query.includes("bad") ? new Response("no such table", { status: 400 }) : Response.json({ rows: [{ n: "2" }] }); });
  check((await pg.q("SELECT ? WHERE a = ?", ["x", 1]))[0].n === "2" && got.url === "https://api.c-1.example.tech/sql" && got.query === "SELECT $1 WHERE a = $2" && got.params.length === 2, "Postgres on Neon"); check(await pg.q("bad").then(() => false, (x) => x.message.includes("no such table") && !x.message.includes("u:p")), "an error of Postgres");
} catch (x) { bad++; console.log("  FAILED", x); }
await s.close(); rmSync(dir, { recursive: true, force: true });
console.log(`${checks} checks, ${bad} failed`); process.exit(bad ? 1 : 0);
