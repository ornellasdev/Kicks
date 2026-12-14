import { type PlayerRequest, resolvePlayerId, COMPETITIVE_OUTFIELD_CAP } from "./lib/kicksDomain";
import crypto from "node:crypto";
import { app, HttpRequest, HttpResponseInit, InvocationContext } from "@azure/functions";
import { createClient } from "@supabase/supabase-js";

const FIRST_NAMES = ["Lucas", "Mateus", "Gabriel", "Rafael", "Bruno", "Thiago", "Diego", "Enzo", "Caua", "Leo", "Nico", "Yuri"];
const LAST_NAMES = ["Silva", "Santos", "Costa", "Oliveira", "Mendes", "Rocha", "Ribeiro", "Almeida", "Cardoso", "Ferreira", "Nunes", "Gomes"];
const NATIONALITIES = ["BR", "AR", "PT", "ES", "FR", "DE", "JP", "GB"];
const ROLES = ["GK", "CB", "LB", "RB", "CDM", "CM", "CAM", "LW", "RW", "ST"] as const;

interface RecruitRequest extends PlayerRequest {
  playFabId?: string;
  packOrSourceId?: string;
  FunctionArgument?: { playFabId?: string; packOrSourceId?: string };
}

function generateCandidateAthlete() {
  const firstName = FIRST_NAMES[crypto.randomInt(FIRST_NAMES.length)];
  const lastName = LAST_NAMES[crypto.randomInt(LAST_NAMES.length)];
  const fullName = `${firstName} ${lastName}`;
  const nationalityCode = NATIONALITIES[crypto.randomInt(NATIONALITIES.length)];
  const primaryRole = ROLES[crypto.randomInt(ROLES.length)];

  const appearanceDna = {
    face: crypto.randomInt(1, 33),
    hair: crypto.randomInt(1, 25),
    skin: crypto.randomInt(1, 9),
    heightCm: primaryRole === "GK" ? crypto.randomInt(185, 199) : crypto.randomInt(168, 193),
    weakFootStars: crypto.randomInt(2, 6),
    salt: crypto.randomBytes(4).toString("hex")
  };

  const baseStat = () => crypto.randomInt(58, 76);
  const stats = {
    acceleration: baseStat(),
    sprintSpeed: baseStat(),
    runningAgility: baseStat(),
    ballControl: baseStat(),
    closeDribbling: baseStat(),
    balance: baseStat(),
    shortPassing: baseStat(),
    longPassing: baseStat(),
    visionCurve: baseStat(),
    finishing: baseStat(),
    shotPower: baseStat(),
    composureLongShots: baseStat(),
    standingTackle: baseStat(),
    slidingTackle: baseStat(),
    interceptions: baseStat(),
    stamina: baseStat(),
    strength: baseStat(),
    jumpingAerial: baseStat()
  };

  const capPointsUsed = Object.values(stats).reduce((acc, v) => acc + v, 0);
  const dnaPayload = JSON.stringify({ fullName, nationalityCode, appearanceDna });
  const dnaHash = crypto.createHash("sha256").update(dnaPayload).digest("hex");

  return { fullName, nationalityCode, primaryRole, appearanceDna, stats, capPointsUsed, dnaHash };
}

async function grantAthleteToPlayFabInventory(playFabId: string, athleteUuid: string, dnaHash: string, fullName: string) {
  const titleId = process.env.PLAYFAB_TITLE_ID;
  const secretKey = process.env.PLAYFAB_SECRET_KEY;
  if (!titleId || !secretKey) {
    throw new Error("PLAYFAB_TITLE_ID ou PLAYFAB_SECRET_KEY ausentes no ambiente.");
  }

  // Troca SecretKey por EntityToken do titulo e concede item no Economy v2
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

  const invRes = await fetch(`https://${titleId}.playfabapi.com/Inventory/AddInventoryItems`, {
    method: "POST",
    headers: { "Content-Type": "application/json", "X-EntityToken": entityToken },
    body: JSON.stringify({
      Entity: { Id: playFabId, Type: "master_player_account" },
      Item: {
        Id: process.env.PLAYFAB_ATHLETE_CATALOG_ITEM_ID || "kicks_procedural_athlete",
        StackId: athleteUuid
      },
      Amount: 1,
      NewStackValues: {
        DisplayProperties: {
          athleteUuid,
          dnaHash,
          fullName
        }
      }
    })
  });

  if (!invRes.ok) {
    const errText = await invRes.text();
    throw new Error(`PlayFab Economy v2 AddInventoryItems falhou: ${invRes.status} ${errText}`);
  }
}

export async function recruitUniqueAthlete(req: HttpRequest, context: InvocationContext): Promise<HttpResponseInit> {
  try {
    const body = (await req.json()) as RecruitRequest;
    const playFabId = resolvePlayerId(body, body.playFabId);
    if (!playFabId) {
      return { status: 400, jsonBody: { error: "playFabId obrigatorio." } };
    }

    const supabaseUrl = process.env.SUPABASE_URL;
    const supabaseServiceKey = process.env.SUPABASE_SERVICE_ROLE_KEY;
    if (!supabaseUrl || !supabaseServiceKey) {
      return { status: 500, jsonBody: { error: "Configuracao Supabase ausente." } };
    }

    const supabase = createClient(supabaseUrl, supabaseServiceKey);

    // Loop com retry automatico se o PostgreSQL bloquear colisao simultanea (23505 unique_violation)
    const maxAttempts = 8;
    let insertedAthlete: { id: string; dna_hash: string; full_name: string; nationality_code: string; cap_points_used: number } | null = null;

    for (let attempt = 1; attempt <= maxAttempts; attempt++) {
      const candidate = generateCandidateAthlete();
      if (candidate.capPointsUsed > COMPETITIVE_OUTFIELD_CAP) continue;
      const { data, error } = await supabase
        .from("athletes")
        .insert({
          dna_hash: candidate.dnaHash,
          owner_playfab_id: playFabId,
          full_name: candidate.fullName,
          nationality_code: candidate.nationalityCode,
          primary_role: candidate.primaryRole,
          appearance_dna: candidate.appearanceDna,
          stats: candidate.stats,
          cap_points_used: candidate.capPointsUsed
        })
        .select("id, dna_hash, full_name, nationality_code, cap_points_used")
        .single();

      if (!error && data) {
        insertedAthlete = data;
        break;
      }

      if (error?.code === "23505") {
        context.warn(`Colisao UNIQUE de dna_hash na tentativa ${attempt}; regenerando atleta.`);
        continue;
      }

      throw new Error(`Erro ao inserir atleta no Cartorio Supabase: ${error?.message}`);
    }

    if (!insertedAthlete) {
      return { status: 409, jsonBody: { error: "Nao foi possivel gerar atleta unico apos multiplas tentativas." } };
    }

    await grantAthleteToPlayFabInventory(playFabId, insertedAthlete.id, insertedAthlete.dna_hash, insertedAthlete.full_name);

    return {
      status: 200,
      jsonBody: {
        athleteUuid: insertedAthlete.id,
        dnaHash: insertedAthlete.dna_hash,
        ownerPlayFabId: playFabId,
        playFabItemId: insertedAthlete.id,
        fullName: insertedAthlete.full_name,
        nationalityCode: insertedAthlete.nationality_code,
        capPointsUsed: insertedAthlete.cap_points_used
      }
    };
  } catch (err) {
    context.error(err);
    return { status: 500, jsonBody: { error: (err as Error).message } };
  }
}

app.http("RecruitUniqueAthlete", {
  methods: ["POST"],
  authLevel: "function",
  handler: recruitUniqueAthlete
});
