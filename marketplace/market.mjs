// The marketplace for forms: what it answers. server.mjs runs it anywhere with a file as its database, neon.mjs on Neon with Postgres.
import { createHash, randomBytes, timingSafeEqual } from "node:crypto";
import { accounts, OPEN, ROW, TABLES as MORE } from "./accounts.mjs";

export const GROUPS = ["Apps", "Sign in", "Settings", "Shop", "Games", "Data", "Messages", "Tools", "Media", "Other"];
export const TABLES = [
  "CREATE TABLE IF NOT EXISTS forms (id TEXT PRIMARY KEY, name TEXT NOT NULL, about TEXT NOT NULL, grp TEXT NOT NULL, author TEXT NOT NULL, body TEXT NOT NULL, keyhash TEXT NOT NULL, bodyhash TEXT NOT NULL UNIQUE, downloads INTEGER NOT NULL DEFAULT 0, likes INTEGER NOT NULL DEFAULT 0, reports INTEGER NOT NULL DEFAULT 0, hidden INTEGER NOT NULL DEFAULT 0, at BIGINT NOT NULL)",
  "CREATE TABLE IF NOT EXISTS marks (form TEXT NOT NULL, who TEXT NOT NULL, kind TEXT NOT NULL, at BIGINT NOT NULL, PRIMARY KEY (form, who, kind))",
  "CREATE INDEX IF NOT EXISTS forms_at ON forms (at)", "CREATE INDEX IF NOT EXISTS marks_who ON marks (who, kind, at)", ...MORE,
];
const PAGE = 12, MOST = 65536, UPLOADS = 10, TRUSTED = 30, REPORTS = 3, DAY = 86400000;
const hash = (s) => createHash("sha256").update(s).digest("hex");
const same = (a, b) => a.length === b.length && timingSafeEqual(Buffer.from(a), Buffer.from(b));
const line = (v, most) => (typeof v === "string" ? v.replace(/[\u0000-\u001f\u007f-\u009f\u200b-\u200f\u2028-\u202e\u2060-\u206f\ufeff]/g, " ").replace(/\s+/g, " ").trim().slice(0, most) : "");
const json = (o, status = 200) => new Response(JSON.stringify(o), { status, headers: { "content-type": "application/json; charset=utf-8", "cache-control": "no-store", "x-content-type-options": "nosniff" } });
const no = (status, error) => json({ error }, status);

// Why a text is no form that can be shared, or "". MeGUI itself reads it again and more strictly before it shows it.
export function wrong(text) {
  if (typeof text !== "string" || !text.trim()) return "There is no form in it";
  if (Buffer.byteLength(text) > MOST) return "The form is too large, 64 KB is the most";
  if (!/^megui (form|project) 1\r?\n/.test(text)) return "This is no form of MeGUI";
  if (/[\u0000-\u0008\u000b\u000c\u000e-\u001f]/.test(text) || !text.isWellFormed()) return "There are characters in it that do not belong into a form";
  if (/\sgoes="?https?:/i.test(text)) return "Forms with links to web pages cannot be shared. Remove the links first";
  if (/\sshader="?(?!\/\/ megui background )/.test(text)) return "Backgrounds with code of your own cannot be shared. Backgrounds made with the sliders can";
  return "";
}

// db.q(sql with ?, values) gives rows. who: something that stays the same for one computer; only a hash of it is kept.
export function market({ db, salt, admin = "", now = Date.now }) {
  const shown = (r) => ({ id: r.id, name: r.name, about: r.about, group: r.grp, author: r.author, downloads: Number(r.downloads), likes: Number(r.likes), at: Number(r.at), badge: r.badge ?? "", pick: Number(r.pick ?? 0) > 0, text: r.body });
  const mark = async (form, who, kind) => (await db.q("INSERT INTO marks (form, who, kind, at) VALUES (?, ?, ?, ?) ON CONFLICT DO NOTHING RETURNING form", [form, who, kind, now()])).length > 0;
  const people = accounts({ db, salt, now, json, no, read: limited, shown });
  return async (request, address) => {
    const url = new URL(request.url), path = url.pathname.replace(/\/+$/, ""), who = hash(salt + "|" + address).slice(0, 32), method = request.method;
    if (path === "" && method === "GET") return page(db, await people.notice());
    const mine = await people.answer(request, path, who);
    if (mine) return mine;
    if (path === "/api/groups" && method === "GET") return json({ groups: GROUPS });
    if (path === "/api/forms" && method === "GET") {
      const q = line(url.searchParams.get("q") ?? "", 60).toLowerCase(), group = url.searchParams.get("group") ?? "", nr = Math.min(1000, Math.max(0, parseInt(url.searchParams.get("page") ?? "0", 10) || 0));
      const where = [OPEN], v = [];
      if (GROUPS.includes(group)) { where.push("grp = ?"); v.push(group); }
      if (q) { where.push("LOWER(name || ' ' || about || ' ' || author) LIKE ? ESCAPE '!'"); v.push("%" + q.replace(/[!%_]/g, "!$&") + "%"); }
      const order = url.searchParams.get("sort") === "liked" ? "likes DESC, downloads DESC, at DESC" : url.searchParams.get("sort") === "used" ? "downloads DESC, at DESC" : "pick DESC, at DESC"; // what the owner picked comes first
      const rows = await db.q(`SELECT ${ROW} FROM forms WHERE ${where.join(" AND ")} ORDER BY ${order}, id LIMIT ? OFFSET ?`, [...v, PAGE + 1, nr * PAGE]);
      return json({ forms: rows.slice(0, PAGE).map(shown), more: rows.length > PAGE, notice: nr ? "" : await people.notice() });
    }
    if (path === "/api/forms" && method === "POST") {
      if (!/^application\/json\b/.test(request.headers.get("content-type") ?? "")) return no(415, "This has to be JSON"); // so a web page cannot send it without asking
      const raw = await limited(request, MOST * 3);
      if (raw === null) return no(413, "The form is too large, 64 KB is the most");
      let o;
      try { o = JSON.parse(raw); } catch { return no(400, "This is no JSON"); }
      const name = line(o?.name, 40), about = line(o?.about, 100), me = await people.who(request), author = me?.name ?? line(typeof o?.author === "string" ? o.author.replace(/[\u2600-\u27bf\u2b00-\u2bff\ufe0f\u{1f000}-\u{1faff}]/gu, " ") : "", 30), group = GROUPS.includes(o?.group) ? o.group : "Other", bad = wrong(o?.text);
      if (name.length < 2) return no(400, "It needs a name");
      if (!author) return no(400, "It needs your name, or one you make up");
      if (bad) return no(400, bad);
      if (Number(me?.blocked)) return no(403, "The owner of this marketplace does not let your account share here");
      if (!me && await people.taken(author)) return no(409, "That name belongs to an account. Sign in, or choose another name");
      const [{ n }] = await db.q("SELECT COUNT(*) AS n FROM marks WHERE who = ? AND kind = 'upload' AND at > ?", [who, now() - DAY]);
      const most = me?.badge === "verified" ? TRUSTED : UPLOADS;
      if (me?.badge !== "owner" && Number(n) >= most) return no(429, `You can share ${most} forms a day. Try it again tomorrow`);
      const id = randomBytes(8).toString("hex"), key = randomBytes(24).toString("base64url");
      const put = await db.q("INSERT INTO forms (id, name, about, grp, author, body, keyhash, bodyhash, at) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?) ON CONFLICT DO NOTHING RETURNING id", [id, name, about, group, author, o.text, hash(key), hash(o.text), now()]);
      if (!put.length) return no(409, "Exactly this form is in the marketplace already");
      await mark(id, who, "upload");
      if (me) await db.q("INSERT INTO shared (form, account) VALUES (?, ?)", [id, me.id]);
      return json({ id, key }, 201);
    }
    const m = path.match(/^\/api\/forms\/([0-9a-f]{16})(?:\/(used|like|report|pick|unpick))?$/);
    if (!m) return no(404, "There is nothing here");
    const [, id, what] = m, sent = (request.headers.get("authorization") ?? "").replace(/^Bearer /, "");
    const me = await people.who(request), boss = Number(me?.owner) === 1 || (admin.length >= 16 && same(hash(sent), hash(admin)));
    const [row] = await db.q(`SELECT ${ROW}, CASE WHEN ${OPEN} THEN 0 ELSE 1 END AS shut FROM forms WHERE id = ?`, [id]);
    if (!row || (Number(row.shut) && !boss && !(method === "DELETE"))) return no(404, "This form is not in the marketplace any more");
    if (!what && method === "GET") return json(shown(row));
    if (!what && method === "DELETE") {
      const own = me && (await db.q("SELECT form FROM shared WHERE form = ? AND account = ?", [id, me.id])).length > 0;
      if (!boss && !own && !(sent && same(hash(sent), row.keyhash))) return no(403, "Only who shared it can take it out");
      await db.q("DELETE FROM forms WHERE id = ?", [id]);
      await db.q("DELETE FROM shared WHERE form = ?", [id]);
      await db.q("DELETE FROM picks WHERE form = ?", [id]);
      return json({ ok: true });
    }
    if (what && method === "POST") {
      if (what.endsWith("pick")) { // the owner puts a form first, or no longer
        if (!boss) return no(403, "Only the owner of MeGUI can do this");
        await db.q(...(what === "pick" ? ["INSERT INTO picks (form, at) VALUES (?, ?) ON CONFLICT DO NOTHING", [id, now()]] : ["DELETE FROM picks WHERE form = ?", [id]]));
        return json({ ok: true });
      }
      if (what === "report" && boss) { await db.q("UPDATE forms SET hidden = 1 - hidden, reports = 0 WHERE id = ?", [id]); return json({ ok: true }); } // the owner of the marketplace hides or shows it
      if (await mark(id, who, what)) {
        if (what === "used") await db.q("UPDATE forms SET downloads = downloads + 1 WHERE id = ?", [id]);
        if (what === "like") await db.q("UPDATE forms SET likes = likes + 1 WHERE id = ?", [id]);
        if (what === "report") await db.q("UPDATE forms SET reports = reports + 1, hidden = CASE WHEN reports + 1 >= ? THEN 1 ELSE hidden END WHERE id = ?", [row.badge ? 1e9 : REPORTS, id]); // people with a badge: only the owner hides it
      }
      return json({ ok: true });
    }
    return no(405, "That does not work here");
  };
}

async function limited(request, most) {
  if (Number(request.headers.get("content-length") ?? 0) > most) return null;
  const parts = [];
  let size = 0;
  if (request.body) for await (const part of request.body) { size += part.length; if (size > most) return null; parts.push(part); }
  return Buffer.concat(parts).toString("utf8");
}

const html = (s) => String(s).replace(/[&<>"']/g, (c) => `&#${c.charCodeAt(0)};`);
const SEAL = (kind) => kind ? `<svg class="${kind === "owner" ? "owner" : "seal"}" viewBox="0 0 24 24" role="img" aria-label="${kind === "owner" ? "The owner" : "Verified"}"><path d="M12 2.4A3.6 3.6 0 0 1 18.2 4.6A3.6 3.6 0 0 1 21.5 10.3A3.6 3.6 0 0 1 20.3 16.8A3.6 3.6 0 0 1 15.3 21A3.6 3.6 0 0 1 8.7 21A3.6 3.6 0 0 1 3.7 16.8A3.6 3.6 0 0 1 2.5 10.3A3.6 3.6 0 0 1 5.8 4.6A3.6 3.6 0 0 1 12 2.4z"/><path d="M7.8 12.3l2.9 2.9 5.6-6"/></svg>` : "";
async function page(db, notice) {
  const rows = await db.q(`SELECT ${ROW} FROM forms WHERE ${OPEN} ORDER BY pick DESC, likes DESC, at DESC LIMIT 60`, []);
  const cards = rows.map((r) => `<li${Number(r.pick) ? ' class="pick"' : ""}><small>${Number(r.pick) ? "Picked, " : ""}${html(r.grp)}</small><h2>${html(r.name)}</h2><p>${html(r.about)}</p><footer><span>${html(r.author)}${SEAL(r.badge)}</span><span>${Number(r.likes)} ${Number(r.likes) === 1 ? "like" : "likes"}, used ${Number(r.downloads)} ${Number(r.downloads) === 1 ? "time" : "times"}</span></footer></li>`).join("");
  const text = `<!doctype html><html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>MeGUI marketplace</title><style>
:root{color-scheme:dark light;--back:#101216;--card:#191c22;--text:#eceef2;--dim:#9aa1ad;--line:#2a2e37;--accent:#7aa2ff}@media(prefers-color-scheme:light){:root{--back:#f5f6f8;--card:#fff;--text:#15171c;--dim:#5c6370;--line:#dfe2e8;--accent:#2f5fd8}}
*{box-sizing:border-box}body{margin:0;background:var(--back);color:var(--text);font:16px/1.5 Inter,system-ui,sans-serif}main{max-width:1080px;margin:auto;padding:56px 20px}h1{font-size:2.2rem;line-height:1.15;margin:0 0 8px}main>p{color:var(--dim);max-width:60ch;margin:0 0 32px}
ul{list-style:none;padding:0;margin:0;display:grid;grid-template-columns:repeat(auto-fill,minmax(min(100%,260px),1fr));gap:16px}li{background:var(--card);border:1px solid var(--line);border-radius:12px;padding:18px;display:flex;flex-direction:column;overflow-wrap:anywhere}small{color:var(--accent)}h2{font-size:1.1rem;margin:4px 0}li p{color:var(--dim);margin:0 0 16px}footer{margin-top:auto;display:flex;flex-wrap:wrap;gap:4px 12px;justify-content:space-between;color:var(--dim);font-size:.85rem}.pick{border-color:var(--accent)}svg{width:1.15em;height:1.15em;margin-left:5px;vertical-align:-.2em}svg path{fill:#2f7bf0}svg.owner path{fill:#c98a12}svg path+path,svg.owner path+path{fill:none;stroke:#fff;stroke-width:2.2}main>.notice{background:var(--card);border:1px solid var(--accent);border-radius:12px;color:var(--text);padding:14px 18px;max-width:none}
</style><main><h1>Forms people made with MeGUI</h1><p>Open MeGUI Creator and choose Market to see them as they look, use one, or share your own.</p>${notice ? `<p class="notice">${html(notice)}</p>` : ""}${cards ? `<ul>${cards}</ul>` : "<p>Nothing has been shared yet.</p>"}</main></html>`;
  return new Response(text, { headers: { "content-type": "text/html; charset=utf-8", "content-security-policy": "default-src 'none'; style-src 'unsafe-inline'; frame-ancestors 'none'; base-uri 'none'", "x-content-type-options": "nosniff", "cache-control": "public, max-age=60" } });
}
