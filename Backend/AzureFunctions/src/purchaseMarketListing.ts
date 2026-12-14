import { type PlayerRequest, resolvePlayerId } from "./lib/kicksDomain";
import { app, HttpRequest, HttpResponseInit, InvocationContext } from "@azure/functions";
import { createClient } from "@supabase/supabase-js";

interface PurchaseRequest extends PlayerRequest {
  listingId?: string;
  buyerPlayFabId?: string;
  FunctionArgument?: { listingId?: string; buyerPlayFabId?: string };
}

const MARKET_FEE_RATE = 0.05; // 5% de taxa anti-inflacionaria

async function getTitleEntityToken(titleId: string, secretKey: string): Promise<string> {
  const res = await fetch(`https://${titleId}.playfabapi.com/Authentication/GetEntityToken`, {
    method: "POST",
    headers: { "Content-Type": "application/json", "X-SecretKey": secretKey },
    body: JSON.stringify({})
  });
  const json = (await res.json()) as { data?: { EntityToken?: string } };
  if (!json.data?.EntityToken) {
    throw new Error("Falha ao obter EntityToken do PlayFab.");
  }
  return json.data.EntityToken;
}

async function executePlayFabCurrencyTransfer(
  entityToken: string,
  titleId: string,
  buyerPlayFabId: string,
  sellerPlayFabId: string,
  grossPriceKP: number,
  netSellerKP: number
) {
  const kpCurrencyId = process.env.PLAYFAB_KP_CURRENCY_ID || "KP";

  const debitRes = await fetch(`https://${titleId}.playfabapi.com/Inventory/SubtractInventoryItems`, {
    method: "POST",
    headers: { "Content-Type": "application/json", "X-EntityToken": entityToken },
    body: JSON.stringify({
      Entity: { Id: buyerPlayFabId, Type: "master_player_account" },
      Item: { Id: kpCurrencyId },
      Amount: grossPriceKP
    })
  });
  if (!debitRes.ok) {
    throw new Error("Saldo de KP insuficiente para concluir a compra.");
  }

  const creditRes = await fetch(`https://${titleId}.playfabapi.com/Inventory/AddInventoryItems`, {
    method: "POST",
    headers: { "Content-Type": "application/json", "X-EntityToken": entityToken },
    body: JSON.stringify({
      Entity: { Id: sellerPlayFabId, Type: "master_player_account" },
      Item: { Id: kpCurrencyId },
      Amount: netSellerKP
    })
  });
  if (!creditRes.ok) {
    throw new Error("Falha ao creditar KP ao vendedor no PlayFab.");
  }
}

async function executePlayFabAthleteItemTransfer(
  entityToken: string,
  titleId: string,
  sellerPlayFabId: string,
  buyerPlayFabId: string,
  athleteUuid: string
) {
  const athleteItemId = process.env.PLAYFAB_ATHLETE_CATALOG_ITEM_ID || "kicks_procedural_athlete";

  const removeRes = await fetch(`https://${titleId}.playfabapi.com/Inventory/SubtractInventoryItems`, {
    method: "POST",
    headers: { "Content-Type": "application/json", "X-EntityToken": entityToken },
    body: JSON.stringify({
      Entity: { Id: sellerPlayFabId, Type: "master_player_account" },
      Item: { Id: athleteItemId, StackId: athleteUuid },
      Amount: 1
    })
  });
  if (!removeRes.ok) {
    throw new Error("Falha ao remover instancia do atleta do inventario do vendedor no PlayFab.");
  }

  const grantRes = await fetch(`https://${titleId}.playfabapi.com/Inventory/AddInventoryItems`, {
    method: "POST",
    headers: { "Content-Type": "application/json", "X-EntityToken": entityToken },
    body: JSON.stringify({
      Entity: { Id: buyerPlayFabId, Type: "master_player_account" },
      Item: { Id: athleteItemId, StackId: athleteUuid },
      Amount: 1,
      NewStackValues: {
        DisplayProperties: { athleteUuid }
      }
    })
  });
  if (!grantRes.ok) {
    throw new Error("Falha ao conceder instancia do atleta ao comprador no PlayFab.");
  }
}

export async function purchaseMarketListing(req: HttpRequest, context: InvocationContext): Promise<HttpResponseInit> {
  const body = (await req.json()) as PurchaseRequest;
  const listingId = body.FunctionArgument?.listingId || body.listingId;
  const buyerPlayFabId = resolvePlayerId(body, body.buyerPlayFabId);

  if (!listingId || !buyerPlayFabId) {
    return { status: 400, jsonBody: { error: "listingId e buyerPlayFabId sao obrigatorios." } };
  }

  const supabaseUrl = process.env.SUPABASE_URL;
  const supabaseServiceKey = process.env.SUPABASE_SERVICE_ROLE_KEY;
  const titleId = process.env.PLAYFAB_TITLE_ID;
  const secretKey = process.env.PLAYFAB_SECRET_KEY;

  if (!supabaseUrl || !supabaseServiceKey || !titleId || !secretKey) {
    return { status: 500, jsonBody: { error: "Variaveis de ambiente do backend nao configuradas." } };
  }

  const supabase = createClient(supabaseUrl, supabaseServiceKey);

  // 1. Reserva atomica no PostgreSQL (bloqueia compra simultanea)
  const { data: reservedRows, error: reserveError } = await supabase.rpc("reserve_market_listing", {
    p_listing_id: listingId,
    p_buyer_playfab_id: buyerPlayFabId
  });

  const reserved = Array.isArray(reservedRows) ? reservedRows[0] : reservedRows;
  if (reserveError || !reserved) {
    return { status: 409, jsonBody: { error: "Listagem indisponivel, expirada ou ja reservada." } };
  }

  const grossPriceKP = Number(reserved.price_kp);
  const feeKP = Math.floor(grossPriceKP * MARKET_FEE_RATE);
  const netSellerKP = grossPriceKP - feeKP;

  try {
    // 2. Liquida KP no PlayFab Economy v2
    const entityToken = await getTitleEntityToken(titleId, secretKey);
    await executePlayFabCurrencyTransfer(
      entityToken,
      titleId,
      buyerPlayFabId,
      reserved.seller_playfab_id,
      grossPriceKP,
      netSellerKP
    );

    // 3. Transfere a instancia do atleta no inventario PlayFab e finaliza no Cartorio Supabase
    await executePlayFabAthleteItemTransfer(
      entityToken,
      titleId,
      reserved.seller_playfab_id,
      buyerPlayFabId,
      reserved.athlete_id
    );

    const { data: finalized, error: finalizeError } = await supabase.rpc("finalize_market_transfer", {
      p_listing_id: listingId,
      p_buyer_playfab_id: buyerPlayFabId,
      p_fee_kp: feeKP
    });

    if (finalizeError) {
      throw new Error(finalizeError.message);
    }

    return {
      status: 200,
      jsonBody: {
        status: "sold",
        listingId,
        athleteUuid: reserved.athlete_id,
        grossPriceKP,
        feeKP,
        netSellerKP,
        transfer: finalized
      }
    };
  } catch (err) {
    // Reverte reserva no Postgres se a liquidacao PlayFab falhar
    await supabase.rpc("release_market_listing_reservation", {
      p_listing_id: listingId,
      p_buyer_playfab_id: buyerPlayFabId
    });
    context.error(err);
    return { status: 400, jsonBody: { error: (err as Error).message } };
  }
}

app.http("PurchaseMarketListing", {
  methods: ["POST"],
  authLevel: "function",
  handler: purchaseMarketListing
});
