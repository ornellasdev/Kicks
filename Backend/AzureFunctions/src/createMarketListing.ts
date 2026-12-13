import { app, HttpRequest, HttpResponseInit, InvocationContext } from "@azure/functions";
import { createClient } from "@supabase/supabase-js";

interface CreateListingRequest {
  playFabId?: string;
  athleteUuid?: string;
  priceKP?: number;
  durationHours?: number;
  CallerEntityProfile?: { LineEntity?: { Id?: string } };
  FunctionArgument?: {
    playFabId?: string;
    athleteUuid?: string;
    priceKP?: number;
    durationHours?: number;
  };
}

export async function createMarketListing(req: HttpRequest, context: InvocationContext): Promise<HttpResponseInit> {
  try {
    const body = (await req.json()) as CreateListingRequest;
    const args = body.FunctionArgument || {};
    const playFabId = args.playFabId || body.playFabId || body.CallerEntityProfile?.LineEntity?.Id;
    const athleteUuid = args.athleteUuid || body.athleteUuid;
    const priceKP = Number(args.priceKP ?? body.priceKP ?? 0);
    const durationHours = Math.min(168, Math.max(1, Number(args.durationHours ?? body.durationHours ?? 24)));

    if (!playFabId || !athleteUuid || !Number.isInteger(priceKP) || priceKP <= 0) {
      return { status: 400, jsonBody: { error: "playFabId, athleteUuid e priceKP inteiro positivo sao obrigatorios." } };
    }

    const supabaseUrl = process.env.SUPABASE_URL;
    const supabaseServiceKey = process.env.SUPABASE_SERVICE_ROLE_KEY;
    if (!supabaseUrl || !supabaseServiceKey) {
      return { status: 500, jsonBody: { error: "Configuracao Supabase ausente." } };
    }

    const supabase = createClient(supabaseUrl, supabaseServiceKey);

    const { data: athlete, error: athleteErr } = await supabase
      .from("athletes")
      .select("id, owner_playfab_id, full_name, primary_role")
      .eq("id", athleteUuid)
      .single();

    if (athleteErr || !athlete) {
      return { status: 404, jsonBody: { error: "Atleta nao encontrado no Cartorio Global." } };
    }

    if (athlete.owner_playfab_id !== playFabId) {
      return { status: 403, jsonBody: { error: "Apenas o proprietario atual pode listar este atleta." } };
    }

    const expiresAt = new Date(Date.now() + durationHours * 3600 * 1000).toISOString();
    const { data: listing, error: insertErr } = await supabase
      .from("market_listings")
      .insert({
        athlete_id: athleteUuid,
        seller_playfab_id: playFabId,
        price_kp: priceKP,
        status: "open",
        expires_at: expiresAt
      })
      .select("id, athlete_id, seller_playfab_id, price_kp, status, expires_at")
      .single();

    if (insertErr) {
      if (insertErr.code === "23505") {
        return { status: 409, jsonBody: { error: "Este atleta ja possui uma listagem ativa no Mercado." } };
      }
      throw new Error(`Erro ao criar listagem no Mercado: ${insertErr.message}`);
    }

    return {
      status: 200,
      jsonBody: {
        listingId: listing.id,
        athleteUuid: listing.athlete_id,
        sellerPlayFabId: listing.seller_playfab_id,
        priceKP: listing.price_kp,
        status: listing.status,
        expiresAt: listing.expires_at,
        fullName: athlete.full_name,
        primaryRole: athlete.primary_role
      }
    };
  } catch (err) {
    context.error(err);
    return { status: 500, jsonBody: { error: (err as Error).message } };
  }
}

app.http("CreateMarketListing", {
  methods: ["POST"],
  authLevel: "function",
  handler: createMarketListing
});
