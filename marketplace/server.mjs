// node server.mjs [port]: the marketplace on a computer of yours. Needs only Node 22.13 or newer. Everything is in one file, market.db.
//   MARKET_DB      where that file is           MARKET_ADMIN   a long secret with which you can hide and delete every form
//   MARKET_PROXY=1 when it is behind a proxy of yours that sets X-Forwarded-For
// It speaks HTTP. For the internet, put a proxy with HTTPS before it, such as Caddy.
import { createServer } from "node:http";
import { randomBytes } from "node:crypto";
import { DatabaseSync } from "node:sqlite";
import { pathToFileURL } from "node:url";
import { market, TABLES } from "./market.mjs";

export function open(file) {
  const d = new DatabaseSync(file);
  d.exec("PRAGMA journal_mode = WAL; PRAGMA busy_timeout = 3000");
  for (const t of TABLES) d.exec(t);
  d.exec("CREATE TABLE IF NOT EXISTS settings (name TEXT PRIMARY KEY, value TEXT NOT NULL)");
  d.prepare("INSERT OR IGNORE INTO settings VALUES ('salt', ?)").run(randomBytes(24).toString("hex"));
  return { q: async (sql, v = []) => d.prepare(sql).all(...v), salt: d.prepare("SELECT value FROM settings WHERE name = 'salt'").get().value, close: () => d.close() };
}
export function serve({ port, host, file, admin = "", proxy = false, now }) {
  const db = open(file), answer = market({ db, salt: db.salt, admin, now });
  const s = createServer(async (q, r) => {
    try {
      const from = (proxy && String(q.headers["x-forwarded-for"] ?? "").split(",").pop().trim()) || q.socket.remoteAddress;
      const body = q.method === "GET" || q.method === "HEAD" ? undefined : q;
      const a = await answer(new Request(new URL(q.url, "http://market"), { method: q.method, headers: Object.entries(q.headers).filter(([, v]) => typeof v === "string"), body, duplex: body && "half" }), from);
      r.writeHead(a.status, Object.fromEntries(a.headers)).end(Buffer.from(await a.arrayBuffer()));
    } catch (e) { console.error(e); if (!r.headersSent) r.writeHead(500, { "content-type": "application/json" }); r.end('{"error":"Something went wrong in the marketplace"}'); }
  });
  s.requestTimeout = 20000;
  return new Promise((ok, bad) => { s.on("error", bad); s.listen(port, host, () => ok({ port: s.address().port, close: () => new Promise((k) => { s.closeAllConnections(); s.close(() => { db.close(); k(); }); }) })); });
}
if (import.meta.url === pathToFileURL(process.argv[1] ?? "").href) {
  const e = process.env, s = await serve({ port: Number(process.argv[2] ?? e.PORT ?? 8787), host: e.HOST ?? "127.0.0.1", file: e.MARKET_DB ?? "market.db", admin: e.MARKET_ADMIN ?? "", proxy: e.MARKET_PROXY === "1" });
  console.log(`The marketplace is at http://${e.HOST ?? "127.0.0.1"}:${s.port}`);
}
