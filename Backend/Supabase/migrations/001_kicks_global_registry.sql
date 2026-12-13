-- =============================================================================
-- KICKS — Migration 001: Cartorio Global de Atletas Unicos & Mercado
-- Padroes: Supabase Postgres Best Practices (RLS, text+CHECK, timestamptz,
--          search_path='', indices em FKs e locks atomicos contra race condition)
-- =============================================================================

CREATE EXTENSION IF NOT EXISTS pgcrypto;

-- Funcao utilitaria de timestamp com search_path travado
CREATE OR REPLACE FUNCTION public.kicks_set_updated_at()
RETURNS trigger
LANGUAGE plpgsql
SECURITY DEFINER
SET search_path = ''
AS $$
BEGIN
    NEW.updated_at := now();
    RETURN NEW;
END;
$$;

-- 1. Cartorio Global de Atletas Procedurais Unicos
CREATE TABLE public.athletes (
    id                uuid PRIMARY KEY DEFAULT gen_random_uuid(),
    dna_hash          text NOT NULL UNIQUE,
    owner_playfab_id  text NOT NULL CHECK (char_length(owner_playfab_id) > 0),
    playfab_item_id   text,
    full_name         text NOT NULL CHECK (char_length(full_name) BETWEEN 2 AND 80),
    nationality_code  text NOT NULL CHECK (char_length(nationality_code) = 2),
    primary_role      text NOT NULL CHECK (primary_role IN ('GK', 'CB', 'LB', 'RB', 'CDM', 'CM', 'CAM', 'LW', 'RW', 'ST')),
    appearance_dna    jsonb NOT NULL,
    stats             jsonb NOT NULL,
    playstyles        text[] NOT NULL DEFAULT '{}',
    xp                integer NOT NULL DEFAULT 0 CHECK (xp >= 0),
    cap_points_used   integer NOT NULL CHECK (cap_points_used >= 0 AND cap_points_used <= 1260),
    created_at        timestamptz NOT NULL DEFAULT now(),
    updated_at        timestamptz NOT NULL DEFAULT now()
);

CREATE INDEX idx_athletes_owner ON public.athletes (owner_playfab_id);

CREATE TRIGGER trg_athletes_updated_at
    BEFORE UPDATE ON public.athletes
    FOR EACH ROW
    EXECUTE FUNCTION public.kicks_set_updated_at();

-- 2. Mercado / Listagens entre Jogadores
CREATE TABLE public.market_listings (
    id                 uuid PRIMARY KEY DEFAULT gen_random_uuid(),
    athlete_id         uuid NOT NULL REFERENCES public.athletes(id) ON DELETE RESTRICT,
    seller_playfab_id  text NOT NULL CHECK (char_length(seller_playfab_id) > 0),
    price_kp           integer NOT NULL CHECK (price_kp > 0),
    status             text NOT NULL CHECK (status IN ('open', 'reserved', 'sold', 'cancelled')),
    reserved_by        text,
    created_at         timestamptz NOT NULL DEFAULT now(),
    expires_at         timestamptz NOT NULL,
    updated_at         timestamptz NOT NULL DEFAULT now()
);

CREATE INDEX idx_market_listings_athlete_id ON public.market_listings (athlete_id);
CREATE INDEX idx_market_listings_open_price ON public.market_listings (price_kp, created_at) WHERE status = 'open';
CREATE UNIQUE INDEX idx_market_one_active_per_athlete ON public.market_listings (athlete_id) WHERE status IN ('open', 'reserved');

CREATE TRIGGER trg_market_listings_updated_at
    BEFORE UPDATE ON public.market_listings
    FOR EACH ROW
    EXECUTE FUNCTION public.kicks_set_updated_at();

-- 3. Historico Auditavel de Transferencias
CREATE TABLE public.transfer_history (
    id                 uuid PRIMARY KEY DEFAULT gen_random_uuid(),
    athlete_id         uuid NOT NULL REFERENCES public.athletes(id) ON DELETE RESTRICT,
    from_playfab_id    text NOT NULL,
    to_playfab_id      text NOT NULL,
    gross_price_kp     integer NOT NULL CHECK (gross_price_kp > 0),
    fee_kp             integer NOT NULL CHECK (fee_kp >= 0),
    transferred_at     timestamptz NOT NULL DEFAULT now()
);

CREATE INDEX idx_transfer_history_athlete ON public.transfer_history (athlete_id, transferred_at DESC);

-- =============================================================================
-- Seguranca: RLS ativado em todas as tabelas (sem escrita direta pelo cliente)
-- =============================================================================
ALTER TABLE public.athletes ENABLE ROW LEVEL SECURITY;
ALTER TABLE public.market_listings ENABLE ROW LEVEL SECURITY;
ALTER TABLE public.transfer_history ENABLE ROW LEVEL SECURITY;

-- =============================================================================
-- Funcoes Atomicas de Reserva e Liquidacao de Mercado (chamadas por Azure Functions)
-- =============================================================================
CREATE OR REPLACE FUNCTION public.reserve_market_listing(
    p_listing_id uuid,
    p_buyer_playfab_id text
)
RETURNS TABLE (
    listing_id uuid,
    athlete_id uuid,
    seller_playfab_id text,
    price_kp integer
)
LANGUAGE plpgsql
SECURITY DEFINER
SET search_path = ''
AS $$
BEGIN
    RETURN QUERY
    UPDATE public.market_listings AS ml
    SET status = 'reserved',
        reserved_by = p_buyer_playfab_id
    WHERE ml.id = p_listing_id
      AND ml.status = 'open'
      AND ml.expires_at > now()
      AND ml.seller_playfab_id <> p_buyer_playfab_id
    RETURNING ml.id, ml.athlete_id, ml.seller_playfab_id, ml.price_kp;
END;
$$;

CREATE OR REPLACE FUNCTION public.release_market_listing_reservation(
    p_listing_id uuid,
    p_buyer_playfab_id text
)
RETURNS void
LANGUAGE plpgsql
SECURITY DEFINER
SET search_path = ''
AS $$
BEGIN
    UPDATE public.market_listings
    SET status = 'open',
        reserved_by = NULL
    WHERE id = p_listing_id
      AND status = 'reserved'
      AND reserved_by = p_buyer_playfab_id;
END;
$$;

CREATE OR REPLACE FUNCTION public.finalize_market_transfer(
    p_listing_id uuid,
    p_buyer_playfab_id text,
    p_fee_kp integer
)
RETURNS TABLE (
    athlete_id uuid,
    from_playfab_id text,
    to_playfab_id text,
    gross_price_kp integer
)
LANGUAGE plpgsql
SECURITY DEFINER
SET search_path = ''
AS $$
DECLARE
    v_listing public.market_listings%ROWTYPE;
BEGIN
    SELECT *
    INTO v_listing
    FROM public.market_listings
    WHERE id = p_listing_id
      AND status = 'reserved'
      AND reserved_by = p_buyer_playfab_id
    FOR UPDATE;

    IF NOT FOUND THEN
        RAISE EXCEPTION 'Listing % nao reservada para comprador %', p_listing_id, p_buyer_playfab_id;
    END IF;

    UPDATE public.athletes
    SET owner_playfab_id = p_buyer_playfab_id
    WHERE id = v_listing.athlete_id;

    UPDATE public.market_listings
    SET status = 'sold'
    WHERE id = v_listing.id;

    INSERT INTO public.transfer_history (athlete_id, from_playfab_id, to_playfab_id, gross_price_kp, fee_kp)
    VALUES (v_listing.athlete_id, v_listing.seller_playfab_id, p_buyer_playfab_id, v_listing.price_kp, p_fee_kp);

    RETURN QUERY
    SELECT v_listing.athlete_id, v_listing.seller_playfab_id, p_buyer_playfab_id, v_listing.price_kp;
END;
$$;
