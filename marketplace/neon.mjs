// The marketplace as a Neon Function: the database and the server in one free Neon project, with no packages. README.md says how to put it online.
// Neon gives DATABASE_URL itself. MARKET_ADMIN is a long secret of yours with which you can hide and delete every form; it can be left out.
import { createHash } from "node:crypto";
import { market, TABLES } from "./market.mjs";

// Postgres over HTTPS, the way Neon's own driver does it.
export function database(link, send = fetch) {
  const address = `https://${new URL(link).hostname.replace(/^[^.]+/, "api")}/sql`;
  return { q: async (text, params = []) => {
    let n = 0;
    const r = await send(address, { method: "POST", headers: { "content-type": "application/json", "neon-connection-string": link }, body: JSON.stringify({ query: text.replace(/\?/g, () => "$" + ++n), params }), signal: AbortSignal.timeout(15000) });
    if (!r.ok) throw new Error(`The database answered ${r.status}: ${(await r.text()).slice(0, 300)}`);
    return (await r.json()).rows;
  } };
}

let ready;
async function start() {
  const { DATABASE_URL: link, MARKET_ADMIN: admin = "" } = process.env, db = database(link);
  for (const t of TABLES) await db.q(t);
  return market({ db, salt: createHash("sha256").update("megui market|" + link).digest("hex"), admin }); // so the salt is not in the database
}
export default { async fetch(request) {
  // Neon writes x-forwarded-for itself and drops what a caller put there
  try { ready ??= start(); return await (await ready)(request, (request.headers.get("x-forwarded-for") ?? "?").split(",").pop().trim()); }
  catch (e) { ready = undefined; console.error(e); return Response.json({ error: "Something went wrong in the marketplace" }, { status: 500 }); }
} };
