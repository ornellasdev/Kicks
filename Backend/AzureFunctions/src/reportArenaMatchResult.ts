import { app, HttpRequest, HttpResponseInit, InvocationContext } from "@azure/functions";
import { createClient } from "@supabase/supabase-js";

interface ArenaMatchResultRequest {
  winnerPlayFabId?: string;
  loserPlayFabId?: string;
  eventWeekId?: string;
  decidedByGoldenGoal?: boolean;
}

interface ArenaRunRow {
  id: string;
  event_week_id: string;
  playfab_id: string;
  league: "bronze" | "silver" | "gold" | "elite" | "pro_arena";
  next_week_league: string;
  subdivision_index: number;
  wins_in_subdivision: number;
  attempts_used: number;
  max_attempts: number;
  total_wins: number;
  total_losses: number;
  status: "active" | "completed_promoted" | "eliminated";
  rewards_claimed: boolean;
}

function computeArenaRewardKP(run: ArenaRunRow): number {
  const baseByLeague: Record<ArenaRunRow["league"], number> = {
    bronze: 450,
    silver: 900,
    gold: 1600,
    elite: 2600,
    pro_arena: 4000
  };
  const baseKP = baseByLeague[run.league] ?? 450;
  const promoBonus = run.status === "completed_promoted" ? Math.floor(baseKP / 2) : 0;
  const progressBonus = run.total_wins * 120 + run.subdivision_index * 180;
  return baseKP + promoBonus + progressBonus;
}

async function grantArenaKPReward(playFabId: string, amountKP: number): Promise<void> {
  const titleId = process.env.PLAYFAB_TITLE_ID;
  const secretKey = process.env.PLAYFAB_SECRET_KEY;
  const kpCurrencyId = process.env.PLAYFAB_KP_CURRENCY_ID || "KP";

  if (!titleId || !secretKey || amountKP <= 0) {
    throw new Error("Configuracao de recompensa PlayFab invalida.");
  }

  const tokenRes = await fetch(`https://${titleId}.playfabapi.com/Authentication/GetEntityToken`, {
    method: "POST",
    headers: { "Content-Type": "application/json", "X-SecretKey": secretKey },
    body: JSON.stringify({})
  });
  const tokenJson = (await tokenRes.json()) as { data?: { EntityToken?: string } };
  const entityToken = tokenJson.data?.EntityToken;
  if (!entityToken) {
    throw new Error("Falha ao obter EntityToken do PlayFab.");
  }

  const grantRes = await fetch(`https://${titleId}.playfabapi.com/Inventory/AddInventoryItems`, {
    method: "POST",
    headers: { "Content-Type": "application/json", "X-EntityToken": entityToken },
    body: JSON.stringify({
      Entity: { Id: playFabId, Type: "master_player_account" },
      Item: { Id: kpCurrencyId },
      Amount: amountKP
    })
  });

  if (!grantRes.ok) {
    const errText = await grantRes.text();
    throw new Error(`Falha ao conceder recompensa KP do Kicks Arena: ${grantRes.status} ${errText}`);
  }
}

export async function reportArenaMatchResult(req: HttpRequest, context: InvocationContext): Promise<HttpResponseInit> {
  try {
    const body = (await req.json()) as ArenaMatchResultRequest;
    const { winnerPlayFabId, loserPlayFabId, eventWeekId, decidedByGoldenGoal } = body;

    if (!winnerPlayFabId || !loserPlayFabId || !eventWeekId || winnerPlayFabId === loserPlayFabId) {
      return { status: 400, jsonBody: { error: "Parametros invalidos para partida Kicks Arena." } };
    }

    const supabaseUrl = process.env.SUPABASE_URL;
    const supabaseServiceKey = process.env.SUPABASE_SERVICE_ROLE_KEY;
    if (!supabaseUrl || !supabaseServiceKey) {
      return { status: 500, jsonBody: { error: "Configuracao Supabase ausente." } };
    }

    const supabase = createClient(supabaseUrl, supabaseServiceKey);

    const [{ data: winnerRun, error: winErr }, { data: loserRun, error: loseErr }] = await Promise.all([
      supabase.rpc("record_kicks_arena_match_result", {
        p_event_week_id: eventWeekId,
        p_playfab_id: winnerPlayFabId,
        p_won: true
      }),
      supabase.rpc("record_kicks_arena_match_result", {
        p_event_week_id: eventWeekId,
        p_playfab_id: loserPlayFabId,
        p_won: false
      })
    ]);

    if (winErr || loseErr) {
      throw new Error(`Erro ao atualizar Kicks Arena no Supabase: ${winErr?.message || loseErr?.message}`);
    }

    const { error: matchError } = await supabase.from("kicks_arena_matches").insert({
      event_week_id: eventWeekId,
      winner_playfab_id: winnerPlayFabId,
      loser_playfab_id: loserPlayFabId,
      decided_by_golden_goal: Boolean(decidedByGoldenGoal)
    });

    if (matchError) throw matchError;

    for (const run of [winnerRun as ArenaRunRow | null, loserRun as ArenaRunRow | null]) {
      if (run && run.status !== "active" && !run.rewards_claimed) {
        const rewardKP = computeArenaRewardKP(run);
        await grantArenaKPReward(run.playfab_id, rewardKP);
        const { error: claimError } = await supabase
          .from("kicks_arena_weekly_runs")
          .update({ rewards_claimed: true })
          .eq("id", run.id);
        if (claimError) throw claimError;
        run.rewards_claimed = true;
      }
    }

    return {
      status: 200,
      jsonBody: {
        eventWeekId,
        winnerRun,
        loserRun
      }
    };
  } catch (err) {
    context.error(err);
    return { status: 500, jsonBody: { error: (err as Error).message } };
  }
}

app.http("ReportArenaMatchResult", {
  methods: ["POST"],
  authLevel: "function",
  handler: reportArenaMatchResult
});
