import test from "node:test";
import assert from "node:assert/strict";
import { readFile, readdir } from "node:fs/promises";
import { PGlite } from "@electric-sql/pglite";
import { pgcrypto } from "@electric-sql/pglite/contrib/pgcrypto";

test("Supabase migrations on an empty PostgreSQL database", async (t) => {
  const db = new PGlite({ extensions: { pgcrypto } });
  t.after(() => db.close());
  await db.exec("CREATE ROLE anon; CREATE ROLE authenticated; CREATE ROLE service_role;");
  const dir = new URL("../../Supabase/migrations/", import.meta.url);
  for (const name of (await readdir(dir)).filter(n => n.endsWith(".sql")).sort()) {
    await db.exec(await readFile(new URL(name, dir), "utf8"));
  }

  await t.test("Tables use RLS and only the backend can execute business RPCs", async () => {
    assert.deepEqual((await db.query("SELECT tablename FROM pg_tables WHERE schemaname='public' AND NOT rowsecurity")).rows, []);
    const { rows } = await db.query(`
      SELECT has_function_privilege('anon', oid, 'EXECUTE') AS anon,
             has_function_privilege('authenticated', oid, 'EXECUTE') AS player,
             has_function_privilege('service_role', oid, 'EXECUTE') AS backend
      FROM pg_proc WHERE proname IN ('reserve_market_listing', 'release_market_listing_reservation',
        'finalize_market_transfer', 'record_kicks_arena_match_result')`);
    assert.deepEqual(rows, Array(4).fill({anon: false, player: false, backend: true}));
  });

  await t.test("Market reservation is exclusive and transfer is recorded exactly once", async () => {
    await db.exec(`
      INSERT INTO athletes (dna_hash, owner_playfab_id, full_name, nationality_code, primary_role,
        appearance_dna, stats, cap_points_used) VALUES ('dna', 'seller', 'Test Player', 'BR', 'ST', '{}', '{}', 1000);
      INSERT INTO market_listings (athlete_id, seller_playfab_id, price_kp, status, expires_at)
        SELECT id, owner_playfab_id, 1000, 'open', now() + interval '1 day' FROM athletes;
    `);
    const reserve = "SELECT * FROM reserve_market_listing((SELECT id FROM market_listings), $1)";
    assert.equal((await db.query(reserve, ["seller"])).rows.length, 0);
    assert.equal((await db.query(reserve, ["buyer"])).rows.length, 1);
    assert.equal((await db.query(reserve, ["other"])).rows.length, 0);
    const finalize = "SELECT * FROM finalize_market_transfer((SELECT id FROM market_listings), 'buyer', 50)";
    await db.query(finalize);
    await assert.rejects(db.query(finalize), /nao reservada/);
    assert.deepEqual((await db.query("SELECT owner_playfab_id FROM athletes")).rows, [{owner_playfab_id: "buyer"}]);
    assert.deepEqual((await db.query("SELECT fee_kp FROM transfer_history")).rows, [{fee_kp: 50}]);
  });

  await t.test("Arena promotion is locked until next week", async () => {
    const play = (week: string) => db.query(
      "SELECT league, status, attempts_used FROM record_kicks_arena_match_result($1, 'player', true)", [week]);
    for (let i = 0; i < 6; i++) await play("week1");
    assert.deepEqual((await play("week1")).rows, [{league: "bronze", status: "completed_promoted", attempts_used: 6}]);
    assert.deepEqual((await play("week2")).rows, [{league: "silver", status: "active", attempts_used: 1}]);
  });
});
