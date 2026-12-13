import { app, HttpRequest, HttpResponseInit, InvocationContext } from "@azure/functions";
import { computeEloDelta } from "./lib/kicksDomain";
import {
  addInventoryCurrency,
  getPlayFabEnv,
  getPlayerStatistics,
  getTitleEntityToken,
  updatePlayerStatistics
} from "./lib/playfabClient";

interface ReportMatchRequest {
  homePlayFabId?: string;
  awayPlayFabId?: string;
  homeScore?: number;
  awayScore?: number;
  wasAbandoned?: boolean;
}

const DEFAULT_MMR = 1200;
const PLACEMENT_COUNT = 5;

export async function reportMatchResult(req: HttpRequest, context: InvocationContext): Promise<HttpResponseInit> {
  try {
    const body = (await req.json()) as ReportMatchRequest;
    const { homePlayFabId, awayPlayFabId, homeScore, awayScore, wasAbandoned } = body;

    if (
      !homePlayFabId ||
      !awayPlayFabId ||
      homePlayFabId === awayPlayFabId ||
      typeof homeScore !== "number" ||
      typeof awayScore !== "number"
    ) {
      return { status: 400, jsonBody: { error: "Parametros invalidos para ReportMatchResult." } };
    }

    const pf = getPlayFabEnv();
    const [homeStats, awayStats, entityToken] = await Promise.all([
      getPlayerStatistics(pf.titleId, pf.secretKey, homePlayFabId, ["KicksMMR", "PlacementMatchesPlayed"]),
      getPlayerStatistics(pf.titleId, pf.secretKey, awayPlayFabId, ["KicksMMR", "PlacementMatchesPlayed"]),
      getTitleEntityToken(pf.titleId, pf.secretKey)
    ]);

    const homeMMR = homeStats.KicksMMR ?? DEFAULT_MMR;
    const awayMMR = awayStats.KicksMMR ?? DEFAULT_MMR;
    const homePlacements = homeStats.PlacementMatchesPlayed ?? 0;
    const awayPlacements = awayStats.PlacementMatchesPlayed ?? 0;

    let homeActual01 = 0.5;
    if (homeScore > awayScore) homeActual01 = 1.0;
    else if (homeScore < awayScore) homeActual01 = 0.0;
    const awayActual01 = 1.0 - homeActual01;

    const homeDelta = computeEloDelta(homeMMR, awayMMR, homeActual01, homePlacements < PLACEMENT_COUNT);
    const awayDelta = computeEloDelta(awayMMR, homeMMR, awayActual01, awayPlacements < PLACEMENT_COUNT);

    const newHomeMMR = Math.max(100, homeMMR + homeDelta);
    const newAwayMMR = Math.max(100, awayMMR + awayDelta);

    const homeRewardKP = homeActual01 === 1.0 ? 250 : homeActual01 === 0.5 ? 150 : wasAbandoned ? 0 : 100;
    const awayRewardKP = awayActual01 === 1.0 ? 250 : awayActual01 === 0.5 ? 150 : wasAbandoned ? 0 : 100;

    await Promise.all([
      updatePlayerStatistics(pf.titleId, pf.secretKey, homePlayFabId, [
        { StatisticName: "KicksMMR", Value: newHomeMMR },
        { StatisticName: "PlacementMatchesPlayed", Value: homePlacements + 1 }
      ]),
      updatePlayerStatistics(pf.titleId, pf.secretKey, awayPlayFabId, [
        { StatisticName: "KicksMMR", Value: newAwayMMR },
        { StatisticName: "PlacementMatchesPlayed", Value: awayPlacements + 1 }
      ]),
      addInventoryCurrency(entityToken, pf.titleId, homePlayFabId, pf.kpCurrencyId, homeRewardKP),
      addInventoryCurrency(entityToken, pf.titleId, awayPlayFabId, pf.kpCurrencyId, awayRewardKP)
    ]);

    return {
      status: 200,
      jsonBody: {
        home: { playFabId: homePlayFabId, previousMMR: homeMMR, newMMR: newHomeMMR, delta: homeDelta, rewardKP: homeRewardKP },
        away: { playFabId: awayPlayFabId, previousMMR: awayMMR, newMMR: newAwayMMR, delta: awayDelta, rewardKP: awayRewardKP }
      }
    };
  } catch (err) {
    context.error(err);
    return { status: 500, jsonBody: { error: (err as Error).message } };
  }
}

app.http("ReportMatchResult", {
  methods: ["POST"],
  authLevel: "function",
  handler: reportMatchResult
});
