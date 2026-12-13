# 05 — Arquitetura de Backend (Azure PlayFab + Azure Functions + Supabase PostgreSQL)

## 1. Visão Geral da Arquitetura Híbrida

Para garantir **integridade de economia**, **servidores dedicados gerenciados** e **unicidade global matemática de cada atleta procedural** sem condições de corrida, o KICKS adota uma arquitetura em duas camadas complementares:

- **Azure PlayFab ("Carteira, Identidade & Multiplayer"):** Login multiplataforma, Cross-Play, Economy v2 (`KP` / `KC`, loja e inventário), Passe de Temporada bimestral, MMR/Elo, Matchmaking e **PlayFab Multiplayer Servers (MPS)**.
- **Supabase PostgreSQL via Azure Functions ("Cartório Global de Atletas & Mercado"):** Registro Único Global dos atletas procedurais com restrição `UNIQUE` no PostgreSQL, além de listagens e histórico do Mercado/Transferências entre jogadores.

```text
┌───────────────────────────┐         ┌──────────────────────────────────────┐
│    UE5 Client (Steam /    │◄───────►│      Azure PlayFab (Carteira/ID)     │
│      PS / Xbox)           │         │ • Login & Cross-Play (PlayFabId)     │
└─────────────▲─────────────┘         │ • Economy v2 (KP / KC / Loja)        │
              │                       │ • Passe Bimestral & Inventário       │
              │ Gameplay 60 Hz        │ • MMR/Ranked & Matchmaking           │
              │ (RPCs Autoritativos)  │ • PlayFab Multiplayer Servers (MPS)  │
┌─────────────▼─────────────┐         └──────────────────▲───────────────────┘
│  UE5 Dedicated Server     │                            │ CloudScript /
│  (KicksServer no MPS)     │◄───────────────────────────┘ Trigger HTTP
└───────────────────────────┘                            │
                                              ┌──────────▼──────────┐
                                              │   Azure Functions   │
                                              │  (Lógica Autorit.)  │
                                              └──────────▲──────────┘
                                                         │ Service Role (TLS)
                                              ┌──────────▼──────────┐
                                              │ Supabase PostgreSQL │
                                              │ (Cartório Global)   │
                                              │ • athletes (UNIQUE) │
                                              │ • market_listings   │
                                              │ • transfer_history  │
                                              └─────────────────────┘
```

---

## 2. Divisão Oficial de Responsabilidades

| Camada | Responsabilidades |
| :--- | :--- |
| **UE5 Client & Dedicated Server (`KicksServer`)** | Simulação autoritativa da partida 60 Hz no **PlayFab Multiplayer Servers (MPS)**, física da bola, regras, anti-cheat de posse e envio de resultado da partida |
| **Azure PlayFab** | Autenticação multiplataforma (`PlayFabId`), Cross-Play, carteiras de `KP` e `KC`, catálogo da loja, inventário do jogador, Passe Bimestral, tabelas de classificação/MMR, Matchmaking e Lobbies/Custom Matches |
| **Azure Functions** | Orquestração segura server-side: geração procedural de atletas, compra/venda no Mercado, validação de Cap Competitivo, respec de builds e aplicação de recompensas pós-partida |
| **Supabase (PostgreSQL)** | Fonte única de verdade para unicidade global de atletas (`UNIQUE dna_hash`), atributos/XP/PlayStyles detalhados, listagens abertas no Mercado e auditoria de transferências |

---

## 3. Fluxo Atômico — Geração e Registro Único Global ("Cartório")

Quando um jogador abre um pack, completa um objetivo ou recruta um novo atleta:

1. **Requisição:** O cliente UE5 solicita a ação ao **PlayFab** (via CloudScript / ExecuteFunction).
2. **Orquestração na Azure Function:** O PlayFab aciona a Azure Function correspondente com o `PlayFabId` autenticado.
3. **Geração + Inserção Única no PostgreSQL:**
   - A Azure Function gera a combinação de aparência, nome e perfil base do atleta e calcula um `dna_hash` determinístico (SHA-256).
   - Executa `INSERT INTO public.athletes (..., dna_hash, owner_playfab_id)` no **Supabase PostgreSQL**.
   - A coluna `dna_hash` possui restrição **`UNIQUE`** no banco: se dois jogadores tentarem gerar a mesma combinação no mesmo milissegundo, o PostgreSQL bloqueia o segundo (`23505 unique_violation`) e a Azure Function gera outra combinação instantaneamente em loop (com limite seguro de tentativas).
4. **Entrega no Inventário PlayFab:**
   - Somente após o `COMMIT` confirmado no PostgreSQL, a Azure Function chama **PlayFab Economy v2** para conceder a instância do atleta ao inventário do `PlayFabId` dono, gravando o `athlete_uuid` do Supabase nos metadados (`DisplayProperties`) do item.

---

## 4. Blueprint de Schema — Supabase (PostgreSQL)

> **Segurança (RLS):** Todas as tabelas ficam com **Row Level Security (RLS)** habilitado e **sem políticas de escrita direta para o cliente**; apenas as **Azure Functions** (via `service_role`) escrevem ou transferem registros.

```sql
-- 1. Cartório Global de Atletas Únicos
CREATE TABLE public.athletes (
    id                uuid PRIMARY KEY DEFAULT gen_random_uuid(),
    dna_hash          text NOT NULL UNIQUE,
    owner_playfab_id  text NOT NULL,
    playfab_item_id   text,
    full_name         text NOT NULL,
    nationality_code  char(2) NOT NULL,
    primary_role      text NOT NULL,
    appearance_dna    jsonb NOT NULL,
    stats             jsonb NOT NULL,
    playstyles        text[] NOT NULL DEFAULT '{}',
    xp                integer NOT NULL DEFAULT 0,
    cap_points_used   integer NOT NULL DEFAULT 0,
    created_at        timestamptz NOT NULL DEFAULT now(),
    updated_at        timestamptz NOT NULL DEFAULT now()
);

CREATE INDEX idx_athletes_owner ON public.athletes (owner_playfab_id);

-- 2. Mercado de Transferências entre Jogadores
CREATE TABLE public.market_listings (
    id                  uuid PRIMARY KEY DEFAULT gen_random_uuid(),
    athlete_id          uuid NOT NULL REFERENCES public.athletes(id),
    seller_playfab_id   text NOT NULL,
    price_kp            integer NOT NULL CHECK (price_kp > 0),
    status              text NOT NULL CHECK (status IN ('open', 'reserved', 'sold', 'cancelled')),
    created_at          timestamptz NOT NULL DEFAULT now(),
    expires_at          timestamptz NOT NULL
);

CREATE INDEX idx_market_open ON public.market_listings (status, price_kp) WHERE status = 'open';
CREATE UNIQUE INDEX idx_market_one_open_per_athlete ON public.market_listings (athlete_id) WHERE status IN ('open', 'reserved');

-- 3. Histórico Auditável de Transferências
CREATE TABLE public.transfer_history (
    id                 uuid PRIMARY KEY DEFAULT gen_random_uuid(),
    athlete_id         uuid NOT NULL REFERENCES public.athletes(id),
    from_playfab_id    text NOT NULL,
    to_playfab_id      text NOT NULL,
    gross_price_kp     integer NOT NULL,
    fee_kp             integer NOT NULL,
    transferred_at     timestamptz NOT NULL DEFAULT now()
);
```

---

## 5. Fluxo Atômico — Mercado e Transferências entre Jogadores

1. **Reserva no Postgres:** O comprador solicita a compra da listagem → Azure Function executa transição atômica `UPDATE market_listings SET status = 'reserved' WHERE id = $1 AND status = 'open'` (impedindo compra dupla simultânea).
2. **Liquidação Financeira no PlayFab Economy v2:** A Azure Function debita `price_kp` do comprador e credita `price_kp - fee_kp` ao vendedor no PlayFab. Se o comprador não tiver saldo suficiente, reverte a listagem para `'open'`.
3. **Transferência de Propriedade e Inventário:**
   - Atualiza `owner_playfab_id = buyer_playfab_id` em `public.athletes`, marca a listagem como `'sold'` e grava `transfer_history`.
   - Revoga o item no inventário PlayFab do vendedor e concede ao comprador.

---

## 6. Contrato de Integração na Unreal Engine 5 (`v0.9`)

No módulo `Source/Kicks/Networking/` e `Core/`:
- **`UKicksGameInstance`:** Gerencia login PlayFab (`LoginWithSteam` / `CustomId` em dev), token de sessão e cache local do perfil/elenco.
- **`UKicksOnlineSubsystem` (ou `UKicksPlayFabClient`):** Wrapper C++ para:
  - Fila de Matchmaking Ranked (MMR) e Lobbies Privados (Custom Matches) no PlayFab.
  - Chamada de Azure Functions via PlayFab CloudScript (`ExecuteFunction`) para recrutamento único, mercado, respec (`KP`/`KC`) e consulta do elenco sincronizado.
  - Envio de telemetria de fim de partida pelo `KicksServer` (MPS) para atualizar MMR e conceder XP/KP.
