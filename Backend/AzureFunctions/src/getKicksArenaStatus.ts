import { app, HttpRequest, HttpResponseInit, InvocationContext } from "@azure/functions";
import { createClient } from "@supabase/supabase-js";
import { ArenaLeague, getArenaLeagueRule } from "./lib/kicksDomain";

interface ArenaStatusRequest {
  playFabId?: string;
  eventWeekId?: string;
  CallerEntityProfile?: { LineEntity?: { Id?: string } };
  FunctionArgument?: { playFabId?: string; eventWeekId?: string };
}

export async function getKicksArenaStatus(req: HttpRequest, context: InvocationContext): Promise<HttpResponseInit> {
  try {
    const body = (await req.json()) as ArenaStatusRequest;
    const args = body.FunctionArgument || {};
    const playFabId = args.playFabId || body.playFabId || body.CallerEntityProfile?.LineEntity?.Id;
    const eventWeekId = args.eventWeekId || body.eventWeekId;

    if (!playFabId || !eventWeekId) {
      return { status: 400, jsonBody: { error: "playFabId e eventWeekId sao obrigatorios." } };
    }

    const supabaseUrl = process.env.SUPABASE_URL;
    const supabaseServiceKey = process.env.SUPABASE_SERVICE_ROLE_KEY;
    if (!supabaseUrl || !supabaseServiceKey) {
      return { status: 500, jsonBody: { error: "Configuracao Supabase ausente." } };
    }

    const supabase = createClient(supabaseUrl, supabaseServiceKey);

    await supabase
      .from("kicks_arena_player_profile")
      .upsert({ playfab_id: playFabId }, { onConflict: "playfab_id", ignoreDuplicates: true });

    const { data: profile, error: profileErr } = await supabase
      .from("kicks_arena_player_profile")
      .select("assigned_league")
      .eq("playfab_id", playFabId)
      .single();

    if (profileErr || !profile) {
      throw new Error(`Falha ao consultar perfil do Kicks Arena: ${profileErr?.message}`);
    }

    const assignedLeague = profile.assigned_league as ArenaLeague;
    const rule = getArenaLeagueRule(assignedLeague);

    await supabase
      .from("kicks_arena_weekly_runs")
      .upsert(
        {
          event_week_id: eventWeekId,
          playfab_id: playFabId,
          league: assignedLeague,
          next_week_league: assignedLeague,
          max_attempts: rule.maxAttempts
        },
        { onConflict: "event_week_id,playfab_id", ignoreDuplicates: true }
      );

    const { data: run, error: runErr } = await supabase
      .from("kicks_arena_weekly_runs")
      .select("*")
      .eq("event_week_id", eventWeekId)
      .eq("playfab_id", playFabId)
      .single();

    if (runErr || !run) {
      throw new Error(`Falha ao consultar run semanal do Kicks Arena: ${runErr?.message}`);
    }

    return {
      status: 200,
      jsonBody: {
        eventWeekId: run.event_week_id,
        league: run.league,
        nextWeekLeague: run.next_week_league,
        status: run.status,
        subdivisionIndex: run.subdivision_index,
        winsInSubdivision: run.wins_in_subdivision,
        attemptsUsed: run.attempts_used,
        maxAttempts: run.max_attempts,
        totalWins: run.total_wins,
        totalLosses: run.total_losses,
        rewardsClaimed: run.rewards_claimed
      }
    };
  } catch (err) {
    context.error(err);
    return { status: 500, jsonBody: { error: (err as Error).message } };
  }
}

app.http("GetKicksArenaStatus", {
  methods: ["POST"],
  authLevel: "function",
  handler: getKicksArenaStatus
});
