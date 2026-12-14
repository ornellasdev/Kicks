-- Somente o backend pode alterar o mercado e a classificação por RPC.
REVOKE EXECUTE ON FUNCTION
    public.reserve_market_listing(uuid, text),
    public.release_market_listing_reservation(uuid, text),
    public.finalize_market_transfer(uuid, text, integer),
    public.record_kicks_arena_match_result(text, text, boolean)
FROM PUBLIC, anon, authenticated;

GRANT EXECUTE ON FUNCTION
    public.reserve_market_listing(uuid, text),
    public.release_market_listing_reservation(uuid, text),
    public.finalize_market_transfer(uuid, text, integer),
    public.record_kicks_arena_match_result(text, text, boolean)
TO service_role;
