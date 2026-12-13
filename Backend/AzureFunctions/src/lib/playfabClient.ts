export interface PlayFabEnvConfig {
  titleId: string;
  secretKey: string;
  kpCurrencyId: string;
  kcCurrencyId: string;
  athleteCatalogItemId: string;
}

export function getPlayFabEnv(): PlayFabEnvConfig {
  const titleId = process.env.PLAYFAB_TITLE_ID;
  const secretKey = process.env.PLAYFAB_SECRET_KEY;
  if (!titleId || !secretKey) {
    throw new Error("PLAYFAB_TITLE_ID ou PLAYFAB_SECRET_KEY ausentes no ambiente.");
  }

  return {
    titleId,
    secretKey,
    kpCurrencyId: process.env.PLAYFAB_KP_CURRENCY_ID || "KP",
    kcCurrencyId: process.env.PLAYFAB_KC_CURRENCY_ID || "KC",
    athleteCatalogItemId: process.env.PLAYFAB_ATHLETE_CATALOG_ITEM_ID || "kicks_procedural_athlete"
  };
}

export async function getTitleEntityToken(titleId: string, secretKey: string): Promise<string> {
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

export async function addInventoryCurrency(
  entityToken: string,
  titleId: string,
  playFabId: string,
  currencyId: string,
  amount: number
): Promise<void> {
  if (amount <= 0) {
    return;
  }

  const res = await fetch(`https://${titleId}.playfabapi.com/Inventory/AddInventoryItems`, {
    method: "POST",
    headers: { "Content-Type": "application/json", "X-EntityToken": entityToken },
    body: JSON.stringify({
      Entity: { Id: playFabId, Type: "master_player_account" },
      Item: { Id: currencyId },
      Amount: amount
    })
  });

  if (!res.ok) {
    const errText = await res.text();
    throw new Error(`PlayFab AddInventoryItems (${currencyId}) falhou: ${res.status} ${errText}`);
  }
}

export async function subtractInventoryCurrency(
  entityToken: string,
  titleId: string,
  playFabId: string,
  currencyId: string,
  amount: number
): Promise<void> {
  if (amount <= 0) {
    return;
  }

  const res = await fetch(`https://${titleId}.playfabapi.com/Inventory/SubtractInventoryItems`, {
    method: "POST",
    headers: { "Content-Type": "application/json", "X-EntityToken": entityToken },
    body: JSON.stringify({
      Entity: { Id: playFabId, Type: "master_player_account" },
      Item: { Id: currencyId },
      Amount: amount
    })
  });

  if (!res.ok) {
    const errText = await res.text();
    throw new Error(`PlayFab SubtractInventoryItems (${currencyId}) falhou: ${res.status} ${errText}`);
  }
}

export async function getPlayerStatistics(
  titleId: string,
  secretKey: string,
  playFabId: string,
  statisticNames: string[]
): Promise<Record<string, number>> {
  const res = await fetch(`https://${titleId}.playfabapi.com/Server/GetPlayerStatistics`, {
    method: "POST",
    headers: { "Content-Type": "application/json", "X-SecretKey": secretKey },
    body: JSON.stringify({
      PlayFabId: playFabId,
      StatisticNames: statisticNames
    })
  });

  if (!res.ok) {
    const errText = await res.text();
    throw new Error(`PlayFab GetPlayerStatistics falhou: ${res.status} ${errText}`);
  }

  const json = (await res.json()) as {
    data?: { Statistics?: Array<{ StatisticName: string; Value: number }> };
  };

  const map: Record<string, number> = {};
  for (const stat of json.data?.Statistics || []) {
    map[stat.StatisticName] = stat.Value;
  }
  return map;
}

export async function updatePlayerStatistics(
  titleId: string,
  secretKey: string,
  playFabId: string,
  statistics: Array<{ StatisticName: string; Value: number }>
): Promise<void> {
  const res = await fetch(`https://${titleId}.playfabapi.com/Server/UpdatePlayerStatistics`, {
    method: "POST",
    headers: { "Content-Type": "application/json", "X-SecretKey": secretKey },
    body: JSON.stringify({
      PlayFabId: playFabId,
      Statistics: statistics
    })
  });

  if (!res.ok) {
    const errText = await res.text();
    throw new Error(`PlayFab UpdatePlayerStatistics falhou: ${res.status} ${errText}`);
  }
}
