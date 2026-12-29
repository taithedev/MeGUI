// Accounts, the forms people keep in them, and the licenses of MeGUI Pro. market.mjs asks this for everything below /api/account, /api/mine, /api/pro and /api/owner.
// Passwords are kept as scrypt hashes; sessions, recovery codes and Pro codes as SHA-256 of long random texts. So nobody who reads the database can sign in.
// The key that signs licenses is made at the first start and stays in the database (table secrets). Only its public half ever leaves the server.
import { createHash, createPrivateKey, createPublicKey, generateKeyPairSync, randomBytes, randomInt, scrypt, sign, timingSafeEqual } from "node:crypto";

export const TABLES = [
  "CREATE TABLE IF NOT EXISTS accounts (id TEXT PRIMARY KEY, name TEXT NOT NULL, low TEXT NOT NULL UNIQUE, pass TEXT NOT NULL, recovery TEXT NOT NULL, owner INTEGER NOT NULL DEFAULT 0, pro INTEGER NOT NULL DEFAULT 0, at BIGINT NOT NULL)",
  "CREATE TABLE IF NOT EXISTS sessions (hash TEXT PRIMARY KEY, account TEXT NOT NULL, used BIGINT NOT NULL)",
  "CREATE TABLE IF NOT EXISTS mine (id TEXT PRIMARY KEY, account TEXT NOT NULL, name TEXT NOT NULL, body TEXT NOT NULL, size INTEGER NOT NULL, at BIGINT NOT NULL, UNIQUE (account, name))",
  "CREATE TABLE IF NOT EXISTS shared (form TEXT PRIMARY KEY, account TEXT NOT NULL)",
  "CREATE TABLE IF NOT EXISTS codes (hash TEXT PRIMARY KEY, months INTEGER NOT NULL, account TEXT, at BIGINT NOT NULL)",
  "CREATE TABLE IF NOT EXISTS secrets (name TEXT PRIMARY KEY, value TEXT NOT NULL)",
  "CREATE TABLE IF NOT EXISTS badges (account TEXT NOT NULL, kind TEXT NOT NULL, at BIGINT NOT NULL, PRIMARY KEY (account, kind))", // kind: verified, or blocked
  "CREATE TABLE IF NOT EXISTS picks (form TEXT PRIMARY KEY, at BIGINT NOT NULL)", "CREATE TABLE IF NOT EXISTS settings (name TEXT PRIMARY KEY, value TEXT NOT NULL)",
  "CREATE TABLE IF NOT EXISTS versions (id TEXT PRIMARY KEY, form TEXT NOT NULL, account TEXT NOT NULL, body TEXT NOT NULL, size INTEGER NOT NULL, at BIGINT NOT NULL)", // what a kept form was before
  "CREATE TABLE IF NOT EXISTS invites (id TEXT PRIMARY KEY, sender TEXT NOT NULL, receiver TEXT NOT NULL, title TEXT NOT NULL, code TEXT NOT NULL, at BIGINT NOT NULL, UNIQUE (sender, receiver))", // to work on a form together
  "CREATE INDEX IF NOT EXISTS versions_account ON versions (account, at)", "CREATE INDEX IF NOT EXISTS invites_receiver ON invites (receiver)",
  "CREATE INDEX IF NOT EXISTS sessions_account ON sessions (account)", "CREATE INDEX IF NOT EXISTS shared_account ON shared (account)",
];
// Pieces of SQL. The badge comes from the account that shared a form, never from the name that is written on it.
const has = (kind) => `EXISTS (SELECT 1 FROM badges WHERE badges.account = accounts.id AND badges.kind = '${kind}')`;
const BADGE = `CASE WHEN accounts.owner = 1 THEN 'owner' WHEN ${has("verified")} THEN 'verified' ELSE '' END`;
export const ROW = `forms.*, COALESCE((SELECT ${BADGE} FROM shared JOIN accounts ON accounts.id = shared.account WHERE shared.form = forms.id), '') AS badge, (SELECT COUNT(*) FROM picks WHERE picks.form = forms.id) AS pick`;
export const OPEN = "hidden = 0 AND NOT EXISTS (SELECT 1 FROM shared JOIN badges ON badges.account = shared.account WHERE shared.form = forms.id AND badges.kind = 'blocked')";
const MINUTE = 60000, DAY = 86400000, NEVER = 99991231, LETTERS = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789"; // without the ones that look alike
const FREE = { forms: 30, bytes: 2 << 20 }, PRO = { forms: 500, bytes: 40 << 20 }, OWNER = { forms: 2000, bytes: 100 << 20 }, FORM = 262144, VERSIONS = 10, INVITES = 30, WAITING = 20, HOURS12 = DAY / 2;
const hash = (s) => createHash("sha256").update(s).digest("hex");
const code = (parts) => Array.from({ length: parts }, () => Array.from({ length: 5 }, () => LETTERS[randomInt(LETTERS.length)]).join("")).join("-");
const bare = (s) => (typeof s === "string" ? s.toUpperCase().replace(/[^A-Z0-9]/g, "") : "");
const number = (t) => Number(new Date(t).toISOString().slice(0, 10).replaceAll("-", ""));
const time = (n) => Date.UTC(Math.floor(n / 10000), (Math.floor(n / 100) % 100) - 1, n % 100);
export function later(day, months) { // the 31st of a month becomes the last day of a shorter one
  const d = new Date(time(day)), want = d.getUTCDate();
  d.setUTCDate(1); d.setUTCMonth(d.getUTCMonth() + months);
  d.setUTCDate(Math.min(want, new Date(Date.UTC(d.getUTCFullYear(), d.getUTCMonth() + 1, 0)).getUTCDate()));
  return number(d);
}
const stretch = (password, salt) => new Promise((ok, no) => scrypt(password.normalize("NFKC"), salt, 32, { N: 32768, r: 8, p: 3, maxmem: 80 << 20 }, (e, k) => (e ? no(e) : ok(k))));
async function seal(password) { const salt = randomBytes(16); return salt.toString("hex") + ":" + (await stretch(password, salt)).toString("hex"); }
async function opens(password, sealed) { const [salt, key] = sealed.split(":"); return timingSafeEqual(await stretch(password, Buffer.from(salt, "hex")), Buffer.from(key, "hex")); }
const NOBODY = "00".repeat(16) + ":" + "00".repeat(32); // so an unknown name takes as long as a wrong password

export function accounts({ db, salt, now, json, no, read, shown }) {
  let key;
  const boss = (a) => Number(a.owner) === 1, until = (a) => (boss(a) ? NEVER : Number(a.pro)), space = (a) => (boss(a) ? OWNER : until(a) >= number(now()) ? PRO : FREE); // the owner has Pro without a code
  const signer = async () => {
    if (key) return key;
    const pem = generateKeyPairSync("ed25519").privateKey.export({ format: "pem", type: "pkcs8" });
    await db.q("INSERT INTO secrets (name, value) VALUES ('license', ?) ON CONFLICT DO NOTHING", [pem]); // two servers that start at once end up with the same one
    return (key = createPrivateKey((await db.q("SELECT value FROM secrets WHERE name = 'license'"))[0].value));
  };
  const license = async (a) => { // short ones that are renewed by themselves: when Pro ends, it ends on every computer
    const today = number(now()), pro = until(a);
    if (pro < today) return "";
    const text = Buffer.from(`pro ${a.id} ${Math.min(pro, number(now() + 40 * DAY))}`);
    return `MEGUI-${text.toString("base64url")}.${sign(null, text, await signer()).toString("base64url")}`;
  };
  // Counting tries. The table marks already has what is needed, and forgets old ones below.
  const many = async (who, kind, span) => Number((await db.q("SELECT COUNT(*) AS n FROM marks WHERE who = ? AND kind = ? AND at > ?", [who, kind, now() - span]))[0].n);
  const count = (who, kind) => db.q("INSERT INTO marks (form, who, kind, at) VALUES (?, ?, ?, ?)", [randomBytes(12).toString("hex"), who, kind, now()]);
  const session = async (account) => {
    const token = randomBytes(32).toString("base64url");
    await db.q("DELETE FROM sessions WHERE used < ?", [now() - 90 * DAY]);
    await db.q("DELETE FROM marks WHERE kind IN ('try', 'join', 'invite') AND at < ?", [now() - DAY]);
    await db.q("INSERT INTO sessions (hash, account, used) VALUES (?, ?, ?)", [hash(token), account, now()]);
    return token;
  };
  const about = async (a) => {
    const [m] = await db.q(`SELECT COUNT(*) AS n, COALESCE(SUM(size), 0) AS size, (SELECT ${BADGE} FROM accounts WHERE accounts.id = ?) AS badge FROM mine WHERE account = ?`, [a.id, a.id]), room = space(a);
    return { name: a.name, owner: boss(a), badge: m.badge ?? "", pro: until(a) >= number(now()) ? until(a) : 0, license: await license(a), forms: Number(m.n), bytes: Number(m.size), room };
  };
  const secret = (p, name = "") => {
    if (typeof p !== "string" || [...p].length < 10) return "The password needs 10 characters or more";
    if (p.length > 200) return "200 characters are the most";
    if (new Set(p.toLowerCase()).size < 5 || (name && p.toLowerCase().replaceAll(name.toLowerCase(), "").length < 6)) return "That password is too easy to guess";
    return "";
  };
  const who = async (request) => { // the account that asks, or nothing
    const t = (request.headers.get("authorization") ?? "").replace(/^Bearer /, "");
    if (t.length !== 43) return null;
    const [a] = await db.q(`SELECT accounts.*, ${BADGE} AS badge, CASE WHEN ${has("blocked")} THEN 1 ELSE 0 END AS blocked, sessions.used AS used FROM sessions JOIN accounts ON accounts.id = sessions.account WHERE hash = ? AND used > ?`, [hash(t), now() - 90 * DAY]);
    if (a && Number(a.used) < now() - DAY) await db.q("UPDATE sessions SET used = ? WHERE hash = ?", [now(), hash(t)]);
    return a ? { ...a, session: hash(t) } : null;
  };

  // Who invited this account to work together. They end after half a day: nobody shares longer than that
  const invited = async (a) => (await db.q(`SELECT invites.*, accounts.name AS name, ${BADGE} AS badge FROM invites JOIN accounts ON accounts.id = invites.sender WHERE receiver = ? AND invites.at > ? AND NOT ${has("blocked")} ORDER BY invites.at DESC`, [a.id, now() - HOURS12])).map((r) => ({ id: r.id, from: r.name, badge: r.badge, title: r.title, code: r.code, at: Number(r.at) }));
  const notice = async () => (await db.q("SELECT value FROM settings WHERE name = 'notice'"))[0]?.value ?? "";
  const answer = async (request, path, computer) => { // a Response, or null when this is not about accounts
    const m = path.match(/^\/api\/(account|session|recover|mine|versions|version|invites|pro|owner|key)(?:\/([\w-]+))?$/), method = request.method;
    if (!m) return null;
    const [, what, more] = m;
    if (what === "key" && method === "GET") return json({ public: createPublicKey(await signer()).export({ format: "der", type: "spki" }).subarray(-32).toString("hex") });
    let o = {};
    if (method === "POST") {
      if (!/^application\/json\b/.test(request.headers.get("content-type") ?? "")) return no(415, "This has to be JSON");
      const raw = await read(request, FORM * 3);
      if (raw === null) return no(413, "That is too large, 256 KB is the most");
      try { o = JSON.parse(raw); } catch { o = null; }
      if (!o || typeof o !== "object") return no(400, "This is no JSON");
    }
    const name = typeof o.name === "string" ? o.name.trim() : "";

    if (what === "account" && !more && method === "POST") {
      if (!/^[A-Za-z0-9][A-Za-z0-9_.-]{2,19}$/.test(name)) return no(400, "A name has 3 to 20 letters, digits, or one of . _ -");
      if (/^(megui|admin|owner|support|official|moderator|anonymous)/i.test(name)) return no(400, "That name is taken");
      const bad = secret(o.password, name);
      if (bad) return no(400, bad);
      if (await many(computer, "join", DAY) >= 5) return no(429, "There were several new accounts from here today. Try it again tomorrow");
      const recovery = code(5), id = randomBytes(8).toString("hex");
      const put = await db.q("INSERT INTO accounts (id, name, low, pass, recovery, at) VALUES (?, ?, ?, ?, ?, ?) ON CONFLICT DO NOTHING RETURNING *", [id, name, name.toLowerCase(), await seal(o.password), hash(bare(recovery)), now()]);
      if (!put.length) return no(409, "That name is taken");
      await count(computer, "join");
      return json({ token: await session(id), recovery, ...(await about(put[0])) }, 201);
    }
    if ((what === "session" || what === "recover") && !more && method === "POST") {
      const pair = hash(salt + "|" + computer + "|" + name.toLowerCase()).slice(0, 32), all = hash(salt + "||" + name.toLowerCase()).slice(0, 32);
      if (await many(pair, "try", 15 * MINUTE) >= 8 || await many(computer, "try", 15 * MINUTE) >= 30 || await many(all, "try", 60 * MINUTE) >= 100) return no(429, "Too many tries. Wait a quarter of an hour");
      const [a] = await db.q("SELECT * FROM accounts WHERE low = ?", [name.toLowerCase()]);
      const right = what === "session" ? await opens(typeof o.password === "string" ? o.password.slice(0, 1000) : "", a?.pass ?? NOBODY) && !!a : !!a && timingSafeEqual(Buffer.from(hash(bare(o.recovery))), Buffer.from(a.recovery));
      if (!right) { for (const w of [pair, computer, all]) await count(w, "try"); return no(403, what === "session" ? "The name or the password is wrong" : "The name or the recovery code is wrong"); }
      if (what === "session") return json({ token: await session(a.id), ...(await about(a)) });
      const bad = secret(o.password, a.name);
      if (bad) return no(400, bad);
      const recovery = code(5); // a recovery code works once
      const won = await db.q("UPDATE accounts SET pass = ?, recovery = ? WHERE id = ? AND recovery = ? RETURNING id", [await seal(o.password), hash(bare(recovery)), a.id, a.recovery]);
      if (!won.length) return no(403, "The name or the recovery code is wrong");
      await db.q("DELETE FROM sessions WHERE account = ?", [a.id]);
      return json({ token: await session(a.id), recovery, ...(await about(a)) });
    }

    const a = await who(request);
    if (!a) return no(401, "Sign in first");
    if (what === "session" && method === "DELETE") { await db.q("DELETE FROM sessions WHERE hash = ?", [a.session]); return json({ ok: true }); }
    if (what === "account" && !more && method === "GET") return json(await about(a));
    if (what === "account" && (more === "password" || more === "delete") && method === "POST") {
      const all = hash(salt + "|own|" + a.id).slice(0, 32);
      if (await many(all, "try", 15 * MINUTE) >= 8) return no(429, "Too many tries. Wait a quarter of an hour");
      if (!(await opens(typeof o.old === "string" ? o.old.slice(0, 1000) : "", a.pass))) { await count(all, "try"); return no(403, "The password is wrong"); }
      if (more === "password") {
        const bad = secret(o.password, a.name);
        if (bad) return no(400, bad);
        await db.q("UPDATE accounts SET pass = ? WHERE id = ?", [await seal(o.password), a.id]);
        await db.q("DELETE FROM sessions WHERE account = ? AND hash <> ?", [a.id, a.session]); // everywhere else
        return json({ ok: true });
      }
      await db.q("DELETE FROM picks WHERE form IN (SELECT form FROM shared WHERE account = ?)", [a.id]);
      await db.q("DELETE FROM forms WHERE id IN (SELECT form FROM shared WHERE account = ?)", [a.id]);
      for (const t of ["shared", "mine", "sessions", "badges", "versions"]) await db.q(`DELETE FROM ${t} WHERE account = ?`, [a.id]);
      await db.q("DELETE FROM invites WHERE sender = ? OR receiver = ?", [a.id, a.id]);
      await db.q("DELETE FROM accounts WHERE id = ?", [a.id]);
      return json({ ok: true });
    }
    if (what === "mine") {
      if (!more && method === "GET") return json({ invites: await invited(a), forms: (await db.q("SELECT id, name, size, at FROM mine WHERE account = ? ORDER BY at DESC", [a.id])).map((r) => ({ id: r.id, name: r.name, size: Number(r.size), at: Number(r.at) })), shared: (await db.q("SELECT forms.* FROM shared JOIN forms ON forms.id = shared.form WHERE account = ? ORDER BY at DESC", [a.id])).map((r) => ({ ...shown(r), text: undefined, hidden: Number(r.hidden) === 1 })) });
      if (!more && method === "POST") {
        const title = name.replace(/[\u0000-\u001f\u007f-\u009f\u200b-\u200f\u2028-\u202e]/g, " ").slice(0, 60), text = o.text, size = typeof text === "string" ? Buffer.byteLength(text) : 0;
        if (!title) return no(400, "It needs a name");
        if (!size || !/^megui (form|project) 1\r?\n/.test(text) || /[\u0000-\u0008\u000b\u000c\u000e-\u001f]/.test(text) || !text.isWellFormed()) return no(400, "This is no form of MeGUI");
        if (size > FORM) return no(413, "The form is too large, 256 KB is the most");
        const room = space(a), [m2] = await db.q("SELECT COUNT(*) AS n, COALESCE(SUM(size), 0) AS size FROM mine WHERE account = ? AND name <> ?", [a.id, title]);
        if (Number(m2.n) >= room.forms || Number(m2.size) + size > room.bytes) return no(409, `Your account is full: ${room.forms} forms and ${room.bytes >> 20} MB are the most${room === FREE ? ", and more with Pro" : ""}`);
        await db.q("INSERT INTO versions (id, form, account, body, size, at) SELECT ?, id, account, body, size, at FROM mine WHERE account = ? AND name = ? AND body <> ?", [randomBytes(8).toString("hex"), a.id, title, text]);
        const [r] = await db.q("INSERT INTO mine (id, account, name, body, size, at) VALUES (?, ?, ?, ?, ?, ?) ON CONFLICT (account, name) DO UPDATE SET body = excluded.body, size = excluded.size, at = excluded.at RETURNING id", [randomBytes(8).toString("hex"), a.id, title, text, size, now()]);
        // the last ten of each form, and all of them together no more than the account has room
        await db.q("DELETE FROM versions WHERE account = ? AND id IN (SELECT id FROM (SELECT id, ROW_NUMBER() OVER (PARTITION BY form ORDER BY at DESC, id) AS nr, SUM(size) OVER (ORDER BY at DESC, id) AS sum FROM versions WHERE account = ?) AS v WHERE nr > ? OR sum > ?)", [a.id, a.id, VERSIONS, room.bytes]);
        return json({ id: r.id }, 201);
      }
      if (more && method === "GET") { const [r] = await db.q("SELECT name, body FROM mine WHERE id = ? AND account = ?", [more, a.id]); return r ? json({ name: r.name, text: r.body }) : no(404, "This form is not in your account any more"); }
      if (more && method === "DELETE") { await db.q("DELETE FROM mine WHERE id = ? AND account = ?", [more, a.id]); await db.q("DELETE FROM versions WHERE form = ? AND account = ?", [more, a.id]); return json({ ok: true }); }
    }
    if (what === "versions" && more && method === "GET") return json({ versions: (await db.q("SELECT id, size, at FROM versions WHERE form = ? AND account = ? ORDER BY at DESC, id", [more, a.id])).map((r) => ({ id: r.id, size: Number(r.size), at: Number(r.at) })) });
    if (what === "version" && more && method === "GET") { const [r] = await db.q("SELECT versions.body AS body, mine.name AS name FROM versions JOIN mine ON mine.id = versions.form WHERE versions.id = ? AND versions.account = ?", [more, a.id]); return r ? json({ name: r.name, text: r.body }) : no(404, "This version is not kept any more"); }
    if (what === "invites") {
      if (!more && method === "GET") return json({ invites: await invited(a) });
      if (!more && method === "POST") {
        const title = (typeof o.title === "string" ? o.title : "").replace(/[\u0000-\u001f\u007f-\u009f\u200b-\u200f\u2028-\u202e\u2060-\u206f\ufeff]/g, " ").trim().slice(0, 60);
        if (typeof o.code !== "string" || !/^[\x21-\x7e]{10,200}$/.test(o.code)) return no(400, "This is no invitation");
        if (Number(a.blocked)) return no(403, "The owner of this server does not let your account invite people");
        if (await many(a.id, "invite", DAY) >= INVITES) return no(429, `You can invite ${INVITES} times a day`);
        await count(a.id, "invite"); // names that do not exist count too, so nobody can go through all of them
        const [b] = await db.q("SELECT id, name FROM accounts WHERE low = ?", [name.toLowerCase()]);
        if (!b) return no(404, "There is no account with that name");
        if (b.id === a.id) return no(400, "That is you");
        await db.q("DELETE FROM invites WHERE at < ?", [now() - HOURS12]);
        if (Number((await db.q("SELECT COUNT(*) AS n FROM invites WHERE receiver = ? AND sender <> ?", [b.id, a.id]))[0].n) >= WAITING) return no(409, "Too many invitations wait for this person");
        await db.q("INSERT INTO invites (id, sender, receiver, title, code, at) VALUES (?, ?, ?, ?, ?, ?) ON CONFLICT (sender, receiver) DO UPDATE SET title = excluded.title, code = excluded.code, at = excluded.at", [randomBytes(8).toString("hex"), a.id, b.id, title, o.code, now()]);
        return json({ ok: true, name: b.name }, 201);
      }
      if (more && method === "DELETE") { await db.q("DELETE FROM invites WHERE id = ? AND (receiver = ? OR sender = ?)", [more, a.id, a.id]); return json({ ok: true }); }
    }
    if (what === "pro" && !more && method === "POST") { // a code that was bought
      if (boss(a)) return no(400, "You are the owner: your Pro never ends. Keep the code for somebody else");
      if (await many(computer, "try", 15 * MINUTE) >= 20) return no(429, "Too many tries. Wait a quarter of an hour");
      const [c] = await db.q("UPDATE codes SET account = ?, at = ? WHERE hash = ? AND account IS NULL RETURNING months", [a.id, now(), hash(bare(o.code))]);
      if (!c) { await count(computer, "try"); return no(403, "This code is wrong, or it was used already"); }
      const today = number(now()), months = Number(c.months);
      for (let k = 0; k < 5; k++) { // two codes at the same moment: both count
        const [b] = await db.q("SELECT pro FROM accounts WHERE id = ?", [a.id]), had = Number(b.pro), pro = had === NEVER || !months ? NEVER : Math.min(NEVER, later(Math.max(today, had), months));
        if ((await db.q("UPDATE accounts SET pro = ? WHERE id = ? AND pro = ? RETURNING id", [pro, a.id, had])).length) return json(await about({ ...a, pro }));
      }
      return no(409, "Try it again");
    }
    if (what === "owner") {
      if (!boss(a)) return no(403, "Only the owner of MeGUI can do this");
      if (more === "codes" && method === "POST") { // months 0: for ever. They are shown once
        const n = Math.trunc(Number(o.count)), months = Math.trunc(Number(o.months));
        if (!(n >= 1 && n <= 50) || !(months >= 0 && months <= 60)) return no(400, "1 to 50 codes, for 0 to 60 months");
        const made = [];
        for (let k = 0; k < n; k++) { const c = "MEPRO-" + code(4); await db.q("INSERT INTO codes (hash, months, at) VALUES (?, ?, ?)", [hash(bare(c)), months, now()]); made.push(c); }
        return json({ codes: made }, 201);
      }
      if (more === "pro" && method === "POST") { // until: 2027-01-31, "ever" or "" for the end
        const until = o.until === "ever" ? NEVER : o.until === "" ? 0 : /^\d{4}-\d\d-\d\d$/.test(o.until ?? "") ? Number(o.until.replaceAll("-", "")) : -1;
        if (until < 0 || (until && until !== NEVER && number(time(until)) !== until)) return no(400, "The last day looks like 2027-01-31");
        const r = await db.q("UPDATE accounts SET pro = ? WHERE low = ? RETURNING name", [until, name.toLowerCase()]);
        return r.length ? json({ ok: true, name: r[0].name }) : no(404, "There is no account with that name");
      }
      if ((more === "badge" || more === "block") && method === "POST") { // on: true gives it, false takes it back
        if (typeof o.on !== "boolean") return no(400, "It needs on: true or false");
        const [b] = await db.q("SELECT id, name, owner FROM accounts WHERE low = ?", [name.toLowerCase()]), kind = more === "badge" ? "verified" : "blocked";
        if (!b) return no(404, "There is no account with that name");
        if (boss(b)) return no(400, more === "badge" ? "The owner always has a badge" : "The owner cannot be blocked");
        await db.q(...(o.on ? ["INSERT INTO badges (account, kind, at) VALUES (?, ?, ?) ON CONFLICT DO NOTHING", [b.id, kind, now()]] : ["DELETE FROM badges WHERE account = ? AND kind = ?", [b.id, kind]]));
        if (o.on && kind === "blocked") await db.q("DELETE FROM badges WHERE account = ? AND kind = 'verified'", [b.id]);
        return json({ ok: true, name: b.name });
      }
      if (more === "people" && method === "GET") {
        const q = (new URL(request.url).searchParams.get("q") ?? "").toLowerCase().slice(0, 20).replace(/[!%_]/g, "!$&");
        return json({ people: (await db.q(`SELECT name, owner, pro, at, ${BADGE} AS badge, CASE WHEN ${has("blocked")} THEN 1 ELSE 0 END AS blocked, (SELECT COUNT(*) FROM shared WHERE shared.account = accounts.id) AS shared FROM accounts WHERE low LIKE ? ESCAPE '!' ORDER BY at DESC LIMIT 50`, ["%" + q + "%"])).map((r) => ({ name: r.name, badge: r.badge, blocked: Number(r.blocked) === 1, pro: until(r) >= number(now()) ? until(r) : 0, shared: Number(r.shared), at: Number(r.at) })) });
      }
      if (more === "withdraw" && method === "POST") { // a code nobody used yet
        const r = await db.q("DELETE FROM codes WHERE hash = ? AND account IS NULL RETURNING months", [hash(bare(o.code))]);
        return r.length ? json({ ok: true }) : no(404, "There is no such code, or somebody used it already");
      }
      if (more === "notice" && method === "POST") { // what everybody reads above the marketplace
        const text = typeof o.text === "string" ? o.text.replace(/[\u0000-\u001f\u007f-\u009f\u200b-\u200f\u2028-\u202e\u2060-\u206f\ufeff]/g, " ").replace(/\s+/g, " ").trim().slice(0, 200) : "";
        await db.q(...(text ? ["INSERT INTO settings (name, value) VALUES ('notice', ?) ON CONFLICT (name) DO UPDATE SET value = excluded.value", [text]] : ["DELETE FROM settings WHERE name = 'notice'"]));
        return json({ ok: true, notice: text });
      }
      if (more === "all" && method === "GET") {
        const one = async (sql, v = []) => Number((await db.q(sql, v))[0].n), today = number(now());
        return json({ accounts: await one("SELECT COUNT(*) AS n FROM accounts"), pro: await one("SELECT COUNT(*) AS n FROM accounts WHERE pro >= ?", [today]), codes: await one("SELECT COUNT(*) AS n FROM codes WHERE account IS NULL"), forms: await one("SELECT COUNT(*) AS n FROM forms"),
          verified: await one("SELECT COUNT(*) AS n FROM badges WHERE kind = 'verified'"), blocked: await one("SELECT COUNT(*) AS n FROM badges WHERE kind = 'blocked'"), week: await one("SELECT COUNT(*) AS n FROM accounts WHERE at > ?", [now() - 7 * DAY]), downloads: await one("SELECT COALESCE(SUM(downloads), 0) AS n FROM forms"), likes: await one("SELECT COALESCE(SUM(likes), 0) AS n FROM forms"), kept: await one("SELECT COUNT(*) AS n FROM mine"), bytes: await one("SELECT COALESCE(SUM(size), 0) AS n FROM mine"), notice: await notice(),
          reported: (await db.q(`SELECT ${ROW} FROM forms WHERE reports > 0 OR hidden = 1 ORDER BY hidden, reports DESC, at DESC LIMIT 50`)).map((r) => ({ ...shown(r), text: undefined, reports: Number(r.reports), hidden: Number(r.hidden) === 1 })) });
      }
    }
    return no(405, "That does not work here");
  };
  return { answer, who, notice, taken: async (name) => (await db.q("SELECT id FROM accounts WHERE low = ?", [name.toLowerCase()]))[0]?.id };
}
