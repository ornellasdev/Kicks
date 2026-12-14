# ☁️ KICKS Backend — Azure PlayFab + Azure Functions + Supabase

Esta pasta contém a infraestrutura server-side do **KICKS** descrita em [`Docs/TDD/05-arquitetura-backend-playfab-supabase.md`](../Docs/TDD/05-arquitetura-backend-playfab-supabase.md).

## Estrutura

### Banco de Dados (`Supabase/migrations/`)
- `001_kicks_global_registry.sql` — Schema do **Cartório Global de Atletas Únicos** (`public.athletes` com `UNIQUE (dna_hash)`), `public.market_listings`, `public.transfer_history`, RLS habilitado e funções SQL atômicas de compra/venda.
- `002_kicks_arena_weekly.sql` — Schema do evento semanal **Kicks Arena** (`public.kicks_arena_player_profile`, `public.kicks_arena_weekly_runs` com `UNIQUE (event_week_id, playfab_id)`, `public.kicks_arena_matches`, índice parcial Top 500 da **PRO ARENA** e função atômica `record_kicks_arena_match_result`).
- `003_backend_permissions.sql` restringe as operações de mercado e Arena à função `service_role`. Aplique as três migrações em ordem no Supabase.

### Azure Functions v4 (`AzureFunctions/`)
- `package.json`, `tsconfig.json`, `host.json`, `local.settings.example.json` — Projeto TypeScript/Azure Functions v4 (`npm run typecheck`, `npm run build`, `npm test`).
- `src/index.ts` — Entrypoint único registrando todos os 8 endpoints HTTP:
  - `src/recruitUniqueAthlete.ts` — Geração procedural com `UNIQUE (dna_hash)` e concessão no inventário PlayFab.
  - `src/respecAthleteBuild.ts` — Rebalanceamento com validação estrita do Cap `1260` + cobrança `KP`/`KC`.
  - `src/createMarketListing.ts` — Listagem de atleta no mercado (`idx_market_one_active_per_athlete`).
  - `src/purchaseMarketListing.ts` — Reserva atômica + liquidação de `KP` (taxa 5%) + transferência de posse.
  - `src/getKicksArenaStatus.ts` — Consulta/inicialização da *run* semanal do jogador no **Kicks Arena**.
  - `src/getProArenaTop500Leaderboard.ts` — Ranking global Top 500 da **PRO ARENA**.
  - `src/reportArenaMatchResult.ts` — Atualiza vencedor/perdedor da semana no Kicks Arena e premia `KP`.
  - `src/reportMatchResult.ts` — Atualiza MMR/Elo (`KicksMMR`, MD5) e recompensa `KP` no PlayFab após partidas 1v1.
- `src/lib/kicksDomain.ts` & `src/lib/playfabClient.ts` — Regras compartilhadas (Cap `1260`, Elo, Kicks Arena, Taxa 5%) e cliente PlayFab Server/Inventory.
- `test/kicksDomain.test.ts` — Suíte de testes executáveis via `node --test`.

## Comandos Locais

Use Node.js 22.18 ou superior. Os testes de banco carregam as migrações em PostgreSQL local via PGlite e verificam permissões, transferências e a troca de semana.

O servidor dedicado lê `KICKS_AZURE_FUNCTION_KEY` do ambiente para os dois relatórios de partida. Mantenha essa chave fora do cliente e do repositório. Configure `PlayFabTitleId` e `AzureFunctionBaseUrl` no ambiente da instalação. As chamadas por CloudScript identificam o jogador a partir do perfil do chamador. O endpoint de redistribuição exige os atributos completos em `stats`.


```bash
cd Backend/AzureFunctions
npm ci
npm run typecheck
npm run build
npm test
```

## Variáveis de Ambiente Necessárias (Azure Functions)

```env
PLAYFAB_TITLE_ID=
PLAYFAB_SECRET_KEY=
PLAYFAB_KP_CURRENCY_ID=KP
PLAYFAB_KC_CURRENCY_ID=KC
PLAYFAB_ATHLETE_CATALOG_ITEM_ID=kicks_procedural_athlete
SUPABASE_URL=
SUPABASE_SERVICE_ROLE_KEY=
```
