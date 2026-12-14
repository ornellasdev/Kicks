export type FieldRole = "GK" | "CB" | "LB" | "RB" | "CDM" | "CM" | "CAM" | "LW" | "RW" | "ST";
export type ArenaLeague = "bronze" | "silver" | "gold" | "elite" | "pro_arena";
export type ArenaRunStatus = "active" | "completed_promoted" | "eliminated";

export interface AthleteOutfieldStats {
  acceleration: number;
  sprintSpeed: number;
  runningAgility: number;
  ballControl: number;
  closeDribbling: number;
  balance: number;
  shortPassing: number;
  longPassing: number;
  visionCurve: number;
  finishing: number;
  shotPower: number;
  composureLongShots: number;
  standingTackle: number;
  slidingTackle: number;
  interceptions: number;
  stamina: number;
  strength: number;
  jumpingAerial: number;
  gkReflexes?: number;
  gkPositioning?: number;
  gkDivingReach?: number;
  gkHandling?: number;
  gkRushSpeed?: number;
  gkKicking?: number;
}

export interface ArenaLeagueRule {
  league: ArenaLeague;
  maxAttempts: number;
  maxLossesToEliminate: number;
  subdivisionWinsRequired: number[];
  usesMMRMatchmaking: boolean;
  nextLeague: ArenaLeague;
}

export interface ArenaRunSnapshot {
  eventWeekId: string;
  league: ArenaLeague;
  nextWeekLeague: ArenaLeague;
  subdivisionIndex: number;
  winsInSubdivision: number;
  attemptsUsed: number;
  maxAttempts: number;
  totalWins: number;
  totalLosses: number;
  status: ArenaRunStatus;
}

export const COMPETITIVE_OUTFIELD_CAP = 1260;
export const STANDARD_MAX_SUBSTAT = 95;
export const SIGNATURE_MAX_SUBSTAT = 99;
export const MARKET_FEE_RATE = 0.05;

export function calculateOutfieldCapPointsUsed(stats: AthleteOutfieldStats): number {
  return (
    stats.acceleration +
    stats.sprintSpeed +
    stats.runningAgility +
    stats.ballControl +
    stats.closeDribbling +
    stats.balance +
    stats.shortPassing +
    stats.longPassing +
    stats.visionCurve +
    stats.finishing +
    stats.shotPower +
    stats.composureLongShots +
    stats.standingTackle +
    stats.slidingTackle +
    stats.interceptions +
    stats.stamina +
    stats.strength +
    stats.jumpingAerial
  );
}

export function validateCompetitiveCap(
  stats: AthleteOutfieldStats,
  primaryRole: FieldRole
): { valid: boolean; capPointsUsed: number; reason?: string } {
  const capPointsUsed = calculateOutfieldCapPointsUsed(stats);
  if (capPointsUsed > COMPETITIVE_OUTFIELD_CAP) {
    return {
      valid: false,
      capPointsUsed,
      reason: `Total de pontos (${capPointsUsed}) excede o Cap Competitivo (${COMPETITIVE_OUTFIELD_CAP}).`
    };
  }

  const isPaceRole = primaryRole === "LW" || primaryRole === "RW" || primaryRole === "LB" || primaryRole === "RB";
  const isForwardRole = primaryRole === "ST" || primaryRole === "LW" || primaryRole === "RW";
  const isPlaymakerRole = primaryRole === "CAM" || primaryRole === "CM" || primaryRole === "CDM";
  const isDefenderRole =
    primaryRole === "CB" || primaryRole === "LB" || primaryRole === "RB" || primaryRole === "CDM";
  const isGK = primaryRole === "GK";

  const checks: Array<[string, number, boolean]> = [
    ["acceleration", stats.acceleration, isPaceRole || primaryRole === "ST"],
    ["sprintSpeed", stats.sprintSpeed, isPaceRole],
    ["runningAgility", stats.runningAgility, isPaceRole || isPlaymakerRole],
    ["ballControl", stats.ballControl, isPlaymakerRole || isForwardRole],
    ["closeDribbling", stats.closeDribbling, isForwardRole || primaryRole === "CAM"],
    ["balance", stats.balance, isPlaymakerRole || isForwardRole],
    ["shortPassing", stats.shortPassing, isPlaymakerRole],
    ["longPassing", stats.longPassing, isPlaymakerRole || primaryRole === "LB" || primaryRole === "RB"],
    ["visionCurve", stats.visionCurve, isPlaymakerRole],
    ["finishing", stats.finishing, isForwardRole],
    ["shotPower", stats.shotPower, isForwardRole],
    ["composureLongShots", stats.composureLongShots, isForwardRole || primaryRole === "CAM"],
    ["standingTackle", stats.standingTackle, isDefenderRole],
    ["slidingTackle", stats.slidingTackle, isDefenderRole],
    ["interceptions", stats.interceptions, isDefenderRole],
    ["stamina", stats.stamina, primaryRole === "CM" || primaryRole === "LB" || primaryRole === "RB"],
    ["strength", stats.strength, primaryRole === "CB" || primaryRole === "ST" || primaryRole === "CDM"],
    ["jumpingAerial", stats.jumpingAerial, primaryRole === "CB" || primaryRole === "ST"]
  ];

  const gkStats: Array<[string, number | undefined]> = [
    ["gkReflexes", stats.gkReflexes],
    ["gkPositioning", stats.gkPositioning],
    ["gkDivingReach", stats.gkDivingReach],
    ["gkHandling", stats.gkHandling],
    ["gkRushSpeed", stats.gkRushSpeed],
    ["gkKicking", stats.gkKicking]
  ];
  for (const [name, value] of gkStats) {
    if (typeof value === "number") {
      checks.push([name, value, isGK]);
    }
  }

  for (const [name, value, isSignature] of checks) {
    const allowedMax = isSignature ? SIGNATURE_MAX_SUBSTAT : STANDARD_MAX_SUBSTAT;
    if (!Number.isInteger(value) || value < 40 || value > allowedMax) {
      return {
        valid: false,
        capPointsUsed,
        reason: `Atributo ${name} (${value}) fora da faixa permitida [40..${allowedMax}].`
      };
    }
  }

  return { valid: true, capPointsUsed };
}

export function computeEloDelta(
  playerMMR: number,
  opponentMMR: number,
  actualScore01: number,
  isPlacementMatch: boolean
): number {
  const clampedScore = Math.min(1, Math.max(0, actualScore01));
  const expectedScore = 1 / (1 + Math.pow(10, (opponentMMR - playerMMR) / 400));
  const kFactor = isPlacementMatch ? 48 : playerMMR >= 2200 ? 16 : 24;
  return Math.round(kFactor * (clampedScore - expectedScore));
}

export function getRankedDivisionForMMR(mmr: number, isTop500 = false): string {
  if (mmr >= 2500 && isTop500) return "KicksProTop500";
  if (mmr < 800) return "BronzeIII";
  if (mmr < 900) return "BronzeII";
  if (mmr < 1000) return "BronzeI";
  if (mmr < 1100) return "SilverIII";
  if (mmr < 1200) return "SilverII";
  if (mmr < 1300) return "SilverI";
  if (mmr < 1400) return "GoldIII";
  if (mmr < 1500) return "GoldII";
  if (mmr < 1600) return "GoldI";
  if (mmr < 1700) return "PlatinumIII";
  if (mmr < 1800) return "PlatinumII";
  if (mmr < 1900) return "PlatinumI";
  if (mmr < 2000) return "DiamondIII";
  if (mmr < 2100) return "DiamondII";
  if (mmr < 2200) return "DiamondI";
  if (mmr < 2300) return "MasterIII";
  if (mmr < 2400) return "MasterII";
  return "MasterI";
}

export function computeMarketFee(grossPriceKP: number): { grossPriceKP: number; feeKP: number; netSellerKP: number } {
  const feeKP = Math.floor(grossPriceKP * MARKET_FEE_RATE);
  return {
    grossPriceKP,
    feeKP,
    netSellerKP: grossPriceKP - feeKP
  };
}

export function getArenaLeagueRule(league: ArenaLeague): ArenaLeagueRule {
  switch (league) {
    case "bronze":
      return {
        league,
        maxAttempts: 20,
        maxLossesToEliminate: 0,
        subdivisionWinsRequired: [2, 2, 2],
        usesMMRMatchmaking: true,
        nextLeague: "silver"
      };
    case "silver":
      return {
        league,
        maxAttempts: 18,
        maxLossesToEliminate: 0,
        subdivisionWinsRequired: [3, 2, 2],
        usesMMRMatchmaking: false,
        nextLeague: "gold"
      };
    case "gold":
      return {
        league,
        maxAttempts: 16,
        maxLossesToEliminate: 0,
        subdivisionWinsRequired: [4, 3, 2],
        usesMMRMatchmaking: false,
        nextLeague: "elite"
      };
    case "elite":
      return {
        league,
        maxAttempts: 14,
        maxLossesToEliminate: 0,
        subdivisionWinsRequired: [5, 3, 2],
        usesMMRMatchmaking: false,
        nextLeague: "pro_arena"
      };
    case "pro_arena":
    default:
      return {
        league: "pro_arena",
        maxAttempts: 0,
        maxLossesToEliminate: 2,
        subdivisionWinsRequired: [],
        usesMMRMatchmaking: false,
        nextLeague: "pro_arena"
      };
  }
}

export function applyArenaMatchResult(current: ArenaRunSnapshot, won: boolean): ArenaRunSnapshot {
  if (current.status !== "active") {
    return current;
  }

  const rule = getArenaLeagueRule(current.league);
  const next: ArenaRunSnapshot = {
    ...current,
    maxAttempts: rule.maxAttempts,
    attemptsUsed: current.attemptsUsed + 1,
    totalWins: won ? current.totalWins + 1 : current.totalWins,
    totalLosses: won ? current.totalLosses : current.totalLosses + 1
  };

  if (next.league === "pro_arena") {
    next.nextWeekLeague = "pro_arena";
    if (!won && next.totalLosses >= rule.maxLossesToEliminate) {
      next.status = "eliminated";
    }
    return next;
  }

  if (won) {
    next.winsInSubdivision += 1;
    const targetWins = rule.subdivisionWinsRequired[next.subdivisionIndex];
    if (next.winsInSubdivision >= targetWins) {
      if (next.subdivisionIndex < rule.subdivisionWinsRequired.length - 1) {
        next.subdivisionIndex += 1;
        next.winsInSubdivision = 0;
      } else {
        next.status = "completed_promoted";
        next.nextWeekLeague = rule.nextLeague;
        return next;
      }
    }
  }

  if (rule.maxAttempts > 0 && next.attemptsUsed >= rule.maxAttempts) {
    next.status = "eliminated";
    next.nextWeekLeague = next.league;
  }

  return next;
}

export function computeArenaRewardKP(run: Pick<ArenaRunSnapshot, "league" | "status" | "totalWins" | "subdivisionIndex">): number {
  const baseByLeague: Record<ArenaLeague, number> = {
    bronze: 450,
    silver: 900,
    gold: 1600,
    elite: 2600,
    pro_arena: 4000
  };
  const baseKP = baseByLeague[run.league] ?? 450;
  const promoBonus = run.status === "completed_promoted" ? Math.floor(baseKP / 2) : 0;
  const progressBonus = run.totalWins * 120 + run.subdivisionIndex * 180;
  return baseKP + promoBonus + progressBonus;
}

export function isArenaWeekendOpenUtc(utcDate: Date): boolean {
  const day = utcDate.getUTCDay(); // 0 = Sunday ... 5 = Friday, 6 = Saturday, 1 = Monday
  const hour = utcDate.getUTCHours();

  if (day === 5) return hour >= 9;
  if (day === 6 || day === 0) return true;
  if (day === 1) return hour < 9;
  return false;
}

// Direct calls require an Azure function key. In CloudScript, only the caller
// profile identifies the player. FunctionArgument comes from the game client.
export interface PlayerRequest {
  CallerEntityProfile?: {
    Lineage?: { MasterPlayerAccountId?: string };
    Entity?: { Type?: string; Id?: string };
  };
  FunctionArgument?: unknown;
}

export function resolvePlayerId(body: PlayerRequest, directId?: string): string | undefined {
  const profile = body.CallerEntityProfile;
  if (!profile && body.FunctionArgument === undefined) return directId;
  return profile?.Lineage?.MasterPlayerAccountId ||
    (profile?.Entity?.Type === "master_player_account" ? profile.Entity.Id : undefined);
}
