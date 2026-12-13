-- =============================================================================
-- KICKS — Migration 002: Modo Semanal Kicks Arena (Estilo Knockouts)
-- Padroes: Supabase Postgres Best Practices (RLS, text+CHECK, timestamptz,
--          search_path='', partial index Top 500 e locks atomicos FOR UPDATE)
-- =============================================================================

-- 1. Perfil persistente do jogador no Kicks Arena (qual liga inicia no proximo fim de semana)
CREATE TABLE public.kicks_arena_player_profile (
    playfab_id           text PRIMARY KEY CHECK (char_length(playfab_id) > 0),
    assigned_league      text NOT NULL DEFAULT 'bronze' CHECK (assigned_league IN ('bronze', 'silver', 'gold', 'elite', 'pro_arena')),
    best_pro_arena_wins  integer NOT NULL DEFAULT 0 CHECK (best_pro_arena_wins >= 0),
    updated_at           timestamptz NOT NULL DEFAULT now()
);

CREATE TRIGGER trg_kicks_arena_profile_updated_at
    BEFORE UPDATE ON public.kicks_arena_player_profile
    FOR EACH ROW
    EXECUTE FUNCTION public.kicks_set_updated_at();

-- 2. Participacao semanal unica (1 liga por fim de semana, sem reentrada)
CREATE TABLE public.kicks_arena_weekly_runs (
    id                    uuid PRIMARY KEY DEFAULT gen_random_uuid(),
    event_week_id         text NOT NULL CHECK (char_length(event_week_id) > 0),
    playfab_id            text NOT NULL CHECK (char_length(playfab_id) > 0),
    display_name          text NOT NULL DEFAULT '',
    league                text NOT NULL CHECK (league IN ('bronze', 'silver', 'gold', 'elite', 'pro_arena')),
    next_week_league      text NOT NULL CHECK (next_week_league IN ('bronze', 'silver', 'gold', 'elite', 'pro_arena')),
    subdivision_index     smallint NOT NULL DEFAULT 0 CHECK (subdivision_index BETWEEN 0 AND 2),
    wins_in_subdivision   smallint NOT NULL DEFAULT 0 CHECK (wins_in_subdivision >= 0),
    attempts_used         smallint NOT NULL DEFAULT 0 CHECK (attempts_used >= 0),
    max_attempts          smallint NOT NULL CHECK (max_attempts >= 0),
    total_wins            integer NOT NULL DEFAULT 0 CHECK (total_wins >= 0),
    total_losses          integer NOT NULL DEFAULT 0 CHECK (total_losses >= 0),
    status                text NOT NULL DEFAULT 'active' CHECK (status IN ('active', 'completed_promoted', 'eliminated')),
    rewards_claimed       boolean NOT NULL DEFAULT false,
    created_at            timestamptz NOT NULL DEFAULT now(),
    updated_at            timestamptz NOT NULL DEFAULT now(),
    UNIQUE (event_week_id, playfab_id)
);

CREATE INDEX idx_arena_runs_playfab
    ON public.kicks_arena_weekly_runs (playfab_id, event_week_id DESC);

CREATE INDEX idx_arena_pro_leaderboard
    ON public.kicks_arena_weekly_runs (event_week_id, total_wins DESC, total_losses ASC, updated_at ASC)
    WHERE league = 'pro_arena';

CREATE TRIGGER trg_kicks_arena_weekly_runs_updated_at
    BEFORE UPDATE ON public.kicks_arena_weekly_runs
    FOR EACH ROW
    EXECUTE FUNCTION public.kicks_set_updated_at();

-- 3. Historico auditavel de partidas do Kicks Arena
CREATE TABLE public.kicks_arena_matches (
    id                      uuid PRIMARY KEY DEFAULT gen_random_uuid(),
    event_week_id           text NOT NULL CHECK (char_length(event_week_id) > 0),
    winner_playfab_id       text NOT NULL CHECK (char_length(winner_playfab_id) > 0),
    loser_playfab_id        text NOT NULL CHECK (char_length(loser_playfab_id) > 0),
    decided_by_golden_goal  boolean NOT NULL DEFAULT false,
    played_at               timestamptz NOT NULL DEFAULT now()
);

CREATE INDEX idx_arena_matches_week
    ON public.kicks_arena_matches (event_week_id, played_at DESC);

-- =============================================================================
-- Seguranca: RLS ativado em todas as tabelas (sem escrita direta pelo cliente)
-- =============================================================================
ALTER TABLE public.kicks_arena_player_profile ENABLE ROW LEVEL SECURITY;
ALTER TABLE public.kicks_arena_weekly_runs ENABLE ROW LEVEL SECURITY;
ALTER TABLE public.kicks_arena_matches ENABLE ROW LEVEL SECURITY;

-- =============================================================================
-- Funcao Atomica de Progressao do Kicks Arena (chamada pela Azure Function)
-- Regras:
--   Bronze: 20 tentativas | 2 / 2 / 2 -> Silver
--   Prata:  18 tentativas | 3 / 2 / 2 -> Gold
--   Ouro:   16 tentativas | 4 / 3 / 2 -> Elite
--   Elite:  14 tentativas | 5 / 3 / 2 -> PRO ARENA
--   PRO ARENA: ilimitado | 2 derrotas eliminam (Top 500 por total_wins)
-- =============================================================================
CREATE OR REPLACE FUNCTION public.record_kicks_arena_match_result(
    p_event_week_id text,
    p_playfab_id text,
    p_won boolean
)
RETURNS public.kicks_arena_weekly_runs
LANGUAGE plpgsql
SECURITY DEFINER
SET search_path = ''
AS $$
DECLARE
    v_profile       public.kicks_arena_player_profile%ROWTYPE;
    v_run           public.kicks_arena_weekly_runs%ROWTYPE;
    v_max_attempts  smallint;
    v_next_league   text;
    v_win_targets   smallint[];
    v_target_wins   smallint;
BEGIN
    INSERT INTO public.kicks_arena_player_profile (playfab_id, assigned_league)
    VALUES (p_playfab_id, 'bronze')
    ON CONFLICT (playfab_id) DO NOTHING;

    SELECT *
    INTO v_profile
    FROM public.kicks_arena_player_profile
    WHERE playfab_id = p_playfab_id
    FOR UPDATE;

    CASE v_profile.assigned_league
        WHEN 'bronze' THEN
            v_max_attempts := 20;
            v_next_league := 'silver';
            v_win_targets := ARRAY[2, 2, 2]::smallint[];
        WHEN 'silver' THEN
            v_max_attempts := 18;
            v_next_league := 'gold';
            v_win_targets := ARRAY[3, 2, 2]::smallint[];
        WHEN 'gold' THEN
            v_max_attempts := 16;
            v_next_league := 'elite';
            v_win_targets := ARRAY[4, 3, 2]::smallint[];
        WHEN 'elite' THEN
            v_max_attempts := 14;
            v_next_league := 'pro_arena';
            v_win_targets := ARRAY[5, 3, 2]::smallint[];
        ELSE
            v_max_attempts := 0;
            v_next_league := 'pro_arena';
            v_win_targets := ARRAY[]::smallint[];
    END CASE;

    INSERT INTO public.kicks_arena_weekly_runs (
        event_week_id,
        playfab_id,
        league,
        next_week_league,
        max_attempts
    )
    VALUES (
        p_event_week_id,
        p_playfab_id,
        v_profile.assigned_league,
        v_profile.assigned_league,
        v_max_attempts
    )
    ON CONFLICT (event_week_id, playfab_id) DO NOTHING;

    SELECT *
    INTO v_run
    FROM public.kicks_arena_weekly_runs
    WHERE event_week_id = p_event_week_id
      AND playfab_id = p_playfab_id
    FOR UPDATE;

    -- Recalcula meta conforme a liga gravada nesta run
    CASE v_run.league
        WHEN 'bronze' THEN
            v_max_attempts := 20;
            v_next_league := 'silver';
            v_win_targets := ARRAY[2, 2, 2]::smallint[];
        WHEN 'silver' THEN
            v_max_attempts := 18;
            v_next_league := 'gold';
            v_win_targets := ARRAY[3, 2, 2]::smallint[];
        WHEN 'gold' THEN
            v_max_attempts := 16;
            v_next_league := 'elite';
            v_win_targets := ARRAY[4, 3, 2]::smallint[];
        WHEN 'elite' THEN
            v_max_attempts := 14;
            v_next_league := 'pro_arena';
            v_win_targets := ARRAY[5, 3, 2]::smallint[];
        ELSE
            v_max_attempts := 0;
            v_next_league := 'pro_arena';
            v_win_targets := ARRAY[]::smallint[];
    END CASE;

    -- Trava de tentativa unica: run ja concluida/eliminada nao sofre alteracao
    IF v_run.status <> 'active' THEN
        RETURN v_run;
    END IF;

    v_run.attempts_used := v_run.attempts_used + 1;
    IF p_won THEN
        v_run.total_wins := v_run.total_wins + 1;
    ELSE
        v_run.total_losses := v_run.total_losses + 1;
    END IF;

    IF v_run.league = 'pro_arena' THEN
        v_run.next_week_league := 'pro_arena';
        IF NOT p_won AND v_run.total_losses >= 2 THEN
            v_run.status := 'eliminated';
        END IF;

        IF v_run.total_wins > v_profile.best_pro_arena_wins THEN
            UPDATE public.kicks_arena_player_profile
            SET best_pro_arena_wins = v_run.total_wins
            WHERE playfab_id = p_playfab_id;
        END IF;
    ELSE
        IF p_won THEN
            v_run.wins_in_subdivision := v_run.wins_in_subdivision + 1;
            v_target_wins := v_win_targets[v_run.subdivision_index + 1];

            IF v_run.wins_in_subdivision >= v_target_wins THEN
                IF v_run.subdivision_index < 2 THEN
                    v_run.subdivision_index := v_run.subdivision_index + 1;
                    v_run.wins_in_subdivision := 0;
                ELSE
                    v_run.status := 'completed_promoted';
                    v_run.next_week_league := v_next_league;
                END IF;
            END IF;
        END IF;

        IF v_run.status = 'active' AND v_max_attempts > 0 AND v_run.attempts_used >= v_max_attempts THEN
            v_run.status := 'eliminated';
            v_run.next_week_league := v_run.league;
        END IF;
    END IF;

    UPDATE public.kicks_arena_weekly_runs
    SET subdivision_index = v_run.subdivision_index,
        wins_in_subdivision = v_run.wins_in_subdivision,
        attempts_used = v_run.attempts_used,
        max_attempts = v_max_attempts,
        total_wins = v_run.total_wins,
        total_losses = v_run.total_losses,
        status = v_run.status,
        next_week_league = v_run.next_week_league
    WHERE id = v_run.id
    RETURNING * INTO v_run;

    IF v_run.status <> 'active' THEN
        UPDATE public.kicks_arena_player_profile
        SET assigned_league = v_run.next_week_league
        WHERE playfab_id = p_playfab_id;
    END IF;

    RETURN v_run;
END;
$$;
