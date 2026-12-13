# ☁️ KICKS Backend — Azure PlayFab + Azure Functions + Supabase

Esta pasta contém a infraestrutura server-side do **KICKS** descrita em [`Docs/TDD/05-arquitetura-backend-playfab-supabase.md`](../Docs/TDD/05-arquitetura-backend-playfab-supabase.md).

## Estrutura

- `Supabase/migrations/001_kicks_global_registry.sql` — Schema do **Cartório Global de Atletas Únicos** (`public.athletes` com `UNIQUE (dna_hash)`), `public.market_listings`, `public.transfer_history`, RLS habilitado e funções SQL atômicas de compra/venda.
- `AzureFunctions/src/recruitUniqueAthlete.ts` — Azure Function que gera atletas únicos no PostgreSQL (tratando colisões `23505` automaticamente) e entrega no inventário PlayFab Economy v2.
- `AzureFunctions/src/purchaseMarketListing.ts` — Azure Function que reserva a listagem no Postgres, liquida `KP` no PlayFab Economy v2 e transfere a posse no Cartório Global.

## Variáveis de Ambiente Necessárias (Azure Functions)

```env
PLAYFAB_TITLE_ID=
PLAYFAB_SECRET_KEY=
PLAYFAB_KP_CURRENCY_ID=KP
PLAYFAB_ATHLETE_CATALOG_ITEM_ID=kicks_procedural_athlete
SUPABASE_URL=
SUPABASE_SERVICE_ROLE_KEY=
```
