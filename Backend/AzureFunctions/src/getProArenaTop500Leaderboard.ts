import { app, HttpRequest, HttpResponseInit, InvocationContext } from "@azure/functions";
import { createClient } from "@supabase/supabase-js";

interface Top500Request {
  eventWeekId?: string;
  limit?: number;
  FunctionArgument?: { eventWeekId?: string; limit?: number };
}

export async function getProArenaTop500Leaderboard(
  req: HttpRequest,
  context: InvocationContext
): Promise<HttpResponseInit> {
  try {
    const body = (await req.json()) as Top500Request;
    const args = body.FunctionArgument || {};
    const eventWeekId = args.eventWeekId || body.eventWeekId;
    const limit = Math.min(500, Math.max(1, Number(args.limit ?? body.limit ?? 500)));

    if (!eventWeekId) {
      return { status: 400, jsonBody: { error: "eventWeekId obrigatorio." } };
    }

    const supabaseUrl = process.env.SUPABASE_URL;
    const supabaseServiceKey = process.env.SUPABASE_SERVICE_ROLE_KEY;
    if (!supabaseUrl || !supabaseServiceKey) {
      return { status: 500, jsonBody: { error: "Configuracao Supabase ausente." } };
    }

    const supabase = createClient(supabaseUrl, supabaseServiceKey);
    const { data: rows, error } = await supabase
      .from("kicks_arena_weekly_runs")
      .select("playfab_id, display_name, total_wins, total_losses")
      .eq("event_week_id", eventWeekId)
      .eq("league", "pro_arena")
      .order("total_wins", { ascending: false })
      .order("total_losses", { ascending: true })
      .order("updated_at", { ascending: true })
      .limit(limit);

    if (error) {
      throw new Error(`Falha ao consultar Top 500 PRO ARENA: ${error.message}`);
    }

    const entries = (rows || []).map((row, idx) => ({
      rank: idx + 1,
      playFabId: row.playfab_id,
      displayName: row.display_name || row.playfab_id,
      wins: row.total_wins,
      losses: row.total_losses
    }));

    return {
      status: 200,
      jsonBody: {
        eventWeekId,
        entries
      }
    };
  } catch (err) {
    context.error(err);
    return { status: 500, jsonBody: { error: (err as Error).message } };
  }
}

app.http("GetProArenaTop500Leaderboard", {
  methods: ["POST"],
  authLevel: "function",
  handler: getProArenaTop500Leaderboard
});
