import test from "node:test";
import assert from "node:assert/strict";
import type { AthleteOutfieldStats } from "../src/lib/kicksDomain.ts";
import {
  resolvePlayerId,
  applyArenaMatchResult,
  calculateOutfieldCapPointsUsed,
  COMPETITIVE_OUTFIELD_CAP,
  computeArenaRewardKP,
  computeEloDelta,
  computeMarketFee,
  getArenaLeagueRule,
  getRankedDivisionForMMR,
  isArenaWeekendOpenUtc,
  validateCompetitiveCap
} from "../src/lib/kicksDomain.ts";

function makeBalancedOutfieldStats(value = 70): AthleteOutfieldStats {
  return {
    acceleration: value,
    sprintSpeed: value,
    runningAgility: value,
    ballControl: value,
    closeDribbling: value,
    balance: value,
    shortPassing: value,
    longPassing: value,
    visionCurve: value,
    finishing: value,
    shotPower: value,
    composureLongShots: value,
    standingTackle: value,
    slidingTackle: value,
    interceptions: value,
    stamina: value,
    strength: value,
    jumpingAerial: value
  };
}

test("Kicks Arena league rules match official table (20 / 18 / 16 / 14 / PRO ARENA)", () => {
  const bronze = getArenaLeagueRule("bronze");
  assert.equal(bronze.maxAttempts, 20);
  assert.deepEqual(bronze.subdivisionWinsRequired, [2, 2, 2]);
  assert.equal(bronze.usesMMRMatchmaking, true);

  const silver = getArenaLeagueRule("silver");
  assert.equal(silver.maxAttempts, 18);
  assert.deepEqual(silver.subdivisionWinsRequired, [3, 2, 2]);
  assert.equal(silver.usesMMRMatchmaking, false);

  const gold = getArenaLeagueRule("gold");
  assert.equal(gold.maxAttempts, 16);
  assert.deepEqual(gold.subdivisionWinsRequired, [4, 3, 2]);

  const elite = getArenaLeagueRule("elite");
  assert.equal(elite.maxAttempts, 14);
  assert.deepEqual(elite.subdivisionWinsRequired, [5, 3, 2]);

  const pro = getArenaLeagueRule("pro_arena");
  assert.equal(pro.maxAttempts, 0);
  assert.equal(pro.maxLossesToEliminate, 2);
});

test("Kicks Arena progression promotes Gold (4/3/2 = 9 wins) and enforces single-entry lock", () => {
  let run = {
    eventWeekId: "2026-12-11",
    league: "gold" as const,
    nextWeekLeague: "gold" as const,
    subdivisionIndex: 0,
    winsInSubdivision: 0,
    attemptsUsed: 0,
    maxAttempts: 16,
    totalWins: 0,
    totalLosses: 0,
    status: "active" as const
  };

  for (let i = 0; i < 8; i++) {
    run = applyArenaMatchResult(run, true);
    assert.equal(run.status, "active");
  }
  assert.equal(run.subdivisionIndex, 2);
  assert.equal(run.winsInSubdivision, 1);

  run = applyArenaMatchResult(run, true);
  assert.equal(run.status, "completed_promoted");
  assert.equal(run.nextWeekLeague, "elite");
  assert.equal(run.totalWins, 9);

  // Single-entry lock: extra games do not mutate completed run
  const locked = applyArenaMatchResult(run, true);
  assert.equal(locked.totalWins, 9);
  assert.ok(computeArenaRewardKP(locked) > 2000);
});

test("PRO ARENA eliminates only on 2nd loss", () => {
  let run = {
    eventWeekId: "2026-12-11",
    league: "pro_arena" as const,
    nextWeekLeague: "pro_arena" as const,
    subdivisionIndex: 0,
    winsInSubdivision: 0,
    attemptsUsed: 0,
    maxAttempts: 0,
    totalWins: 0,
    totalLosses: 0,
    status: "active" as const
  };

  for (let i = 0; i < 15; i++) {
    run = applyArenaMatchResult(run, true);
  }
  run = applyArenaMatchResult(run, false);
  assert.equal(run.status, "active");
  assert.equal(run.totalLosses, 1);

  run = applyArenaMatchResult(run, false);
  assert.equal(run.status, "eliminated");
  assert.equal(run.totalLosses, 2);
});

test("Kicks Arena UTC weekend window is strictly Fri 09:00 -> Mon 09:00", () => {
  assert.equal(isArenaWeekendOpenUtc(new Date("2026-12-11T08:59:59Z")), false);
  assert.equal(isArenaWeekendOpenUtc(new Date("2026-12-11T09:00:00Z")), true);
  assert.equal(isArenaWeekendOpenUtc(new Date("2026-12-13T20:00:00Z")), true);
  assert.equal(isArenaWeekendOpenUtc(new Date("2026-12-14T08:59:59Z")), true);
  assert.equal(isArenaWeekendOpenUtc(new Date("2026-12-14T09:00:00Z")), false);
});

test("Competitive Cap 1260 and role signature caps are strictly enforced", () => {
  const validAtCap = makeBalancedOutfieldStats(70);
  assert.equal(calculateOutfieldCapPointsUsed(validAtCap), COMPETITIVE_OUTFIELD_CAP);
  assert.equal(validateCompetitiveCap(validAtCap, "ST").valid, true);

  const overCap = makeBalancedOutfieldStats(71);
  assert.equal(validateCompetitiveCap(overCap, "ST").valid, false);

  // ST can reach 99 Finishing if total <= 1260
  const signatureStriker = makeBalancedOutfieldStats(68);
  signatureStriker.finishing = 99;
  assert.equal(validateCompetitiveCap(signatureStriker, "ST").valid, true);

  // ST cannot exceed 95 in ShortPassing
  const invalidNonSignature = makeBalancedOutfieldStats(68);
  invalidNonSignature.shortPassing = 98;
  assert.equal(validateCompetitiveCap(invalidNonSignature, "ST").valid, false);
});

test("Ranked Elo deltas and divisions match C++ UKicksRankedSystem", () => {
  assert.equal(computeEloDelta(1200, 1200, 1.0, true), 24);
  assert.equal(computeEloDelta(1200, 1200, 0.0, false), -12);
  assert.equal(computeEloDelta(2300, 2300, 1.0, false), 8);

  assert.equal(getRankedDivisionForMMR(2047, false), "DiamondII");
  assert.equal(getRankedDivisionForMMR(2550, true), "KicksProTop500");
  assert.equal(getRankedDivisionForMMR(2550, false), "MasterI");
});

test("Market anti-inflation 5% fee preserves integer KP conservation", () => {
  const result = computeMarketFee(1000);
  assert.equal(result.feeKP, 50);
  assert.equal(result.netSellerKP, 950);
  assert.equal(result.feeKP + result.netSellerKP, result.grossPriceKP);
});

test("CloudScript uses the caller profile even when a different ID is submitted", () => {
  const request = { FunctionArgument: { playFabId: "other" } };
  assert.equal(resolvePlayerId(request, "other"), undefined);
  assert.equal(resolvePlayerId({ ...request, CallerEntityProfile: {
    Lineage: { MasterPlayerAccountId: "owner" }
  } }, "other"), "owner");
  assert.equal(resolvePlayerId({}, "direct"), "direct");
});
