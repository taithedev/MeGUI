// The marketplace on Vercel, with a Postgres database such as Neon. It needs DATABASE_URL, MARKET_SALT and MARKET_ADMIN, two long secrets.
import { neon } from "@neondatabase/serverless";
import { market, TABLES } from "../market.mjs";

let ready;
async function start() {
  const e = process.env;
  if (!e.DATABASE_URL || !e.MARKET_SALT) throw new Error("DATABASE_URL and MARKET_SALT are needed");
  const sql = neon(e.DATABASE_URL);
  for (const t of TABLES) await sql.query(t);
  return market({ db: { q: (text, v = []) => { let n = 0; return sql.query(text.replace(/\?/g, () => "$" + ++n), v); } }, salt: e.MARKET_SALT, admin: e.MARKET_ADMIN ?? "" });
}
async function answer(request) {
  try { ready ??= start(); return await (await ready)(request, request.headers.get("x-real-ip") ?? "?"); }
  catch (e) { ready = undefined; console.error(e); return Response.json({ error: "Something went wrong in the marketplace" }, { status: 500 }); }
}
export { answer as GET, answer as POST, answer as DELETE };
