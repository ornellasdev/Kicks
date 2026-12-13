import { app, HttpRequest, HttpResponseInit, InvocationContext } from "@azure/functions";
import { createClient } from "@supabase/supabase-js";
import {
  AthleteOutfieldStats,
  COMPETITIVE_OUTFIELD_CAP,
  FieldRole,
  validateCompetitiveCap
} from "./lib/kicksDomain";
import { getPlayFabEnv, getTitleEntityToken, subtractInventoryCurrency } from "./lib/playfabClient";

interface RespecRequest {
  playFabId?: string;
  athleteUuid?: string;
  payWithKC?: boolean;
  primaryRole?: FieldRole;
  stats?: AthleteOutfieldStats;
  capPointsUsed?: number;
  CallerEntityProfile?: { LineEntity?: { Id?: string } };
  FunctionArgument?: {
    playFabId?: string;
    athleteUuid?: string;
    payWithKC?: boolean;
    primaryRole?: FieldRole;
    stats?: AthleteOutfieldStats;
    capPointsUsed?: number;
  };
}

const RESPEC_COST_KP = 500;
const RESPEC_COST_KC = 50;

export async function respecAthleteBuild(req: HttpRequest, context: InvocationContext): Promise<HttpResponseInit> {
  try {
    const body = (await req.json()) as RespecRequest;
    const args = body.FunctionArgument || {};
    const playFabId = args.playFabId || body.playFabId || body.CallerEntityProfile?.LineEntity?.Id;
    const athleteUuid = args.athleteUuid || body.athleteUuid;
    const payWithKC = Boolean(args.payWithKC ?? body.payWithKC);
    const primaryRole = args.primaryRole || body.primaryRole;
    const newStats = args.stats || body.stats;
    const submittedCapPoints = args.capPointsUsed ?? body.capPointsUsed;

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
    let validatedCapPoints = Number(athleteRow.cap_points_used);

    if (newStats) {
      const capCheck = validateCompetitiveCap(newStats, resolvedRole);
      if (!capCheck.valid) {
        return { status: 400, jsonBody: { error: capCheck.reason || "Build viola o Cap Competitivo." } };
      }
      validatedCapPoints = capCheck.capPointsUsed;
    } else if (typeof submittedCapPoints === "number") {
      if (!Number.isInteger(submittedCapPoints) || submittedCapPoints < 0 || submittedCapPoints > COMPETITIVE_OUTFIELD_CAP) {
        return { status: 400, jsonBody: { error: `capPointsUsed (${submittedCapPoints}) viola o Cap ${COMPETITIVE_OUTFIELD_CAP}.` } };
      }
      validatedCapPoints = submittedCapPoints;
    }

    const pf = getPlayFabEnv();
    const entityToken = await getTitleEntityToken(pf.titleId, pf.secretKey);
    const currencyId = payWithKC ? pf.kcCurrencyId : pf.kpCurrencyId;
    const costAmount = payWithKC ? RESPEC_COST_KC : RESPEC_COST_KP;
    await subtractInventoryCurrency(entityToken, pf.titleId, playFabId, currencyId, costAmount);

    const updatePayload: Record<string, unknown> = {
      primary_role: resolvedRole,
      cap_points_used: validatedCapPoints
    };
    if (newStats) {
      updatePayload.stats = newStats;
    }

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
