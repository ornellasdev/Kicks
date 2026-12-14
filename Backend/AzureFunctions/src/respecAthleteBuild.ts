import { type PlayerRequest, resolvePlayerId } from "./lib/kicksDomain";
import { app, HttpRequest, HttpResponseInit, InvocationContext } from "@azure/functions";
import { createClient } from "@supabase/supabase-js";
import {
  AthleteOutfieldStats,
  FieldRole,
  validateCompetitiveCap
} from "./lib/kicksDomain";
import { getPlayFabEnv, getTitleEntityToken, subtractInventoryCurrency } from "./lib/playfabClient";

interface RespecRequest extends PlayerRequest {
  playFabId?: string;
  athleteUuid?: string;
  payWithKC?: boolean;
  primaryRole?: FieldRole;
  stats?: AthleteOutfieldStats;
  FunctionArgument?: {
    playFabId?: string;
    athleteUuid?: string;
    payWithKC?: boolean;
    primaryRole?: FieldRole;
    stats?: AthleteOutfieldStats;
  };
}

const RESPEC_COST_KP = 500;
const RESPEC_COST_KC = 50;

export async function respecAthleteBuild(req: HttpRequest, context: InvocationContext): Promise<HttpResponseInit> {
  try {
    const body = (await req.json()) as RespecRequest;
    const args = body.FunctionArgument || {};
    const playFabId = resolvePlayerId(body, body.playFabId);
    const athleteUuid = args.athleteUuid || body.athleteUuid;
    const payWithKC = Boolean(args.payWithKC ?? body.payWithKC);
    const primaryRole = args.primaryRole || body.primaryRole;
    const newStats = args.stats || body.stats;


    if (!playFabId || !athleteUuid) {
      return { status: 400, jsonBody: { error: "playFabId e athleteUuid sao obrigatorios." } };
    }

    const supabaseUrl = process.env.SUPABASE_URL;
    const supabaseServiceKey = process.env.SUPABASE_SERVICE_ROLE_KEY;
    if (!supabaseUrl || !supabaseServiceKey) {
      return { status: 500, jsonBody: { error: "Configuracao Supabase ausente." } };
    }

    const supabase = createClient(supabaseUrl, supabaseServiceKey);
    const { data: athleteRow, error: fetchErr } = await supabase
      .from("athletes")
      .select("id, owner_playfab_id, primary_role, stats, cap_points_used")
      .eq("id", athleteUuid)
      .single();

    if (fetchErr || !athleteRow) {
      return { status: 404, jsonBody: { error: "Atleta nao encontrado no Cartorio Global." } };
    }

    if (athleteRow.owner_playfab_id !== playFabId) {
      return { status: 403, jsonBody: { error: "Apenas o dono do atleta pode alterar sua build." } };
    }

    const resolvedRole = (primaryRole || athleteRow.primary_role) as FieldRole;
    if (!newStats || !["GK", "CB", "LB", "RB", "CDM", "CM", "CAM", "LW", "RW", "ST"].includes(resolvedRole)) {
      return { status: 400, jsonBody: { error: "Informe a posicao e os atributos completos da nova build." } };
    }
    const capCheck = validateCompetitiveCap(newStats, resolvedRole);
    if (!capCheck.valid) {
      return { status: 400, jsonBody: { error: capCheck.reason || "Build viola o Cap Competitivo." } };
    }

    const pf = getPlayFabEnv();
    const entityToken = await getTitleEntityToken(pf.titleId, pf.secretKey);
    const currencyId = payWithKC ? pf.kcCurrencyId : pf.kpCurrencyId;
    const costAmount = payWithKC ? RESPEC_COST_KC : RESPEC_COST_KP;
    await subtractInventoryCurrency(entityToken, pf.titleId, playFabId, currencyId, costAmount);

    const updatePayload: Record<string, unknown> = {
      primary_role: resolvedRole,
      cap_points_used: capCheck.capPointsUsed,
      stats: newStats
    };

    const { data: updated, error: updateErr } = await supabase
      .from("athletes")
      .update(updatePayload)
      .eq("id", athleteUuid)
      .eq("owner_playfab_id", playFabId)
      .select("id, primary_role, cap_points_used, stats")
      .single();

    if (updateErr) {
      throw new Error(`Falha ao salvar build no Supabase: ${updateErr.message}`);
    }

    return {
      status: 200,
      jsonBody: {
        athleteUuid: updated.id,
        primaryRole: updated.primary_role,
        capPointsUsed: updated.cap_points_used,
        chargedCurrency: currencyId,
        chargedAmount: costAmount
      }
    };
  } catch (err) {
    context.error(err);
    return { status: 400, jsonBody: { error: (err as Error).message } };
  }
}

app.http("RespecAthleteBuild", {
  methods: ["POST"],
  authLevel: "function",
  handler: respecAthleteBuild
});
