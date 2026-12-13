# ☁️ KICKS Backend — Azure PlayFab + Azure Functions + Supabase

Esta pasta contém a infraestrutura server-side do **KICKS** descrita em [`Docs/TDD/05-arquitetura-backend-playfab-supabase.md`](../Docs/TDD/05-arquitetura-backend-playfab-supabase.md).

## Estrutura

- `Supabase/migrations/001_kicks_global_registry.sql` — Schema do **Cartório Global de Atletas Únicos** (`public.athletes` com `UNIQUE (dna_hash)`), `public.market_listings`, `public.transfer_history`, RLS habilitado e funções SQL atômicas de compra/venda.
- `Supabase/migrations/002_kicks_arena_weekly.sql` — Schema do evento semanal **Kicks Arena** (`public.kicks_arena_player_profile`, `public.kicks_arena_weekly_runs` com `UNIQUE (event_week_id, playfab_id)`, `public.kicks_arena_matches`, índice parcial Top 500 da **PRO ARENA** e função atômica `record_kicks_arena_match_result`).
- `AzureFunctions/src/recruitUniqueAthlete.ts` — Azure Function que gera atletas únicos no PostgreSQL (tratando colisões `23505` automaticamente) e entrega no inventário PlayFab Economy v2.
- `AzureFunctions/src/purchaseMarketListing.ts` — Azure Function que reserva a listagem no Postgres, liquida `KP` no PlayFab Economy v2 e transfere a posse no Cartório Global.
- `AzureFunctions/src/reportArenaMatchResult.ts` — Azure Function que processa o resultado da partida do **Kicks Arena**, atualiza a *run* no Postgres e concede recompensas em `KP` ao término da semana do jogador.

## Variáveis de Ambiente Necessárias (Azure Functions)

```env
PLAYFAB_TITLE_ID=
PLAYFAB_SECRET_KEY=
PLAYFAB_KP_CURRENCY_ID=KP
PLAYFAB_ATHLETE_CATALOG_ITEM_ID=kicks_procedural_athlete
SUPABASE_URL=
SUPABASE_SERVICE_ROLE_KEY=
```
