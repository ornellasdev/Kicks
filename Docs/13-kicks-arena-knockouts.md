# 13 — Kicks Arena (Modo Semanal Estilo Knockouts — v1.1)

> **Resumo:** O **Kicks Arena** é o evento competitivo semanal de fim de semana do KICKS (inspirado no formato *Knockouts* do GOALS). O antigo modo de treino livre passa a se chamar **Kicks Training**, deixando **Kicks Arena** 100% dedicado a esta competição.

---

## 1. Calendário, Janela e Regra de Participação

- **Frequência:** Semanal (1 edição por fim de semana).
- **Janela Oficial:** **Sexta-feira 09:00 UTC → Segunda-feira 09:00 UTC**.
- **Ciclo Semanal (1 Liga por Fim de Semana):** Cada jogador disputa apenas a sua liga atual no fim de semana com **tentativa única (sem reentrada paga ou gratuita)**.
- **Ao Concluir Todas as Subdivisões da Liga (`CompletedPromoted`):**
  - A *run* da semana termina com glória máxima naquela liga.
  - O jogador recebe a recompensa máxima da liga e garante vaga na **liga imediatamente superior no próximo fim de semana**.
- **Ao Ser Eliminado (`Eliminated`):**
  - A *run* da semana termina imediatamente.
  - O jogador recebe recompensas proporcionais à subdivisão/colocação alcançada e retorna apenas no fim de semana seguinte (permanecendo na mesma liga na próxima edição caso não tenha subido).

---

## 2. Escada de Ligas, Tentativas e Metas de Vitória

| Liga | Matchmaking | Tentativas Semanais | Subdivisões (III → II → I) | Total de Vitórias p/ Subir | Regra de Eliminação |
| :--- | :--- | :---: | :---: | :---: | :--- |
| **Bronze** | Por MMR | `20` | `2` / `2` / `2` | `6` | Esgotar as `20` tentativas |
| **Prata** | Por Liga / Rodada | `18` | `3` / `2` / `2` | `7` | Esgotar as `18` tentativas |
| **Ouro** | Por Liga / Rodada | `16` | `4` / `3` / `2` | `9` | Esgotar as `16` tentativas |
| **Elite** | Por Liga / Rodada | `14` | `5` / `3` / `2` | `10` | Esgotar as `14` tentativas |
| **PRO ARENA** | Pool PRO ARENA (Top 500) | Ilimitadas (até 2 derrotas) | — | Infinito (Ranking Top 500) | **2 derrotas** eliminam |

### Detalhes do Matchmaking
- **Bronze:** Pareamento por **MMR** para manter a porta de entrada justa e acessível.
- **Prata, Ouro, Elite e PRO ARENA:** Pareamento aberto dentro do pool da respectiva liga/rodada, priorizando qualidade de conexão e latência baixa nos servidores dedicados.

### PRO ARENA e Top 500
- Ao alcançar a **PRO ARENA**, não há teto de partidas nem subdivisões fixas: o objetivo é **acumular o máximo possível de vitórias antes de sofrer 2 derrotas**.
- O total de vitórias na PRO ARENA define a posição no **Ranking Global Top 500 Semanal**, com desempate por menor número de derrotas e quem atingiu a marca primeiro.

---

## 3. Regra de Partida e Desempate: Gol de Ouro

Todas as partidas do **Kicks Arena** precisam obrigatoriamente de um vencedor:
1. Tempo regulamentar oficial de `2×5 min` (+ acréscimos).
2. Em caso de empate ao término do 2º tempo, entra em vigor uma pausa breve (`GoldenGoalPause`, ~3,5s) com reposicionamento no círculo central.
3. Inicia-se o **Gol de Ouro (Morte Súbita)** (`EKicksMatchHalf::GoldenGoal`): sem limite fixo de tempo — **quem marcar o próximo gol vence instantaneamente** (`FullTime` imediato).

---

## 4. Recompensas (Zero Pay-to-Win)

- Toda premiação é concedida em **Kicks Points (`KP`)**, **XP do Passe de Temporada** e **pacotes cosméticos / títulos de temporada** — jamais atributos ou vantagens competitivas.
- Quanto maior a liga, subdivisão alcançada ou posição no Top 500 da PRO ARENA, maior o tier de recompensa ao encerrar a *run*.

---

## 5. Arquitetura Técnica (UE5 + PlayFab + Supabase)

- **Regras Determinísticas C++:** `UKicksArenaSystem` (`Source/Kicks/Match/KicksArenaSystem.h/.cpp`) espelha todas as tabelas de tentativas, subdivisões, Gol de Ouro e recompensas.
- **Autoridade de Partida (UE5 Dedicated Server):** `AKicksGameMode` habilita automaticamente o Gol de Ouro quando `ActiveMatchType == EKicksMatchType::KicksArena` e reporta o vencedor oficial ao término da partida.
- **Integridade Semanal no Banco (`Supabase PostgreSQL`):** Tabela `public.kicks_arena_weekly_runs` impõe restrição `UNIQUE (event_week_id, playfab_id)` e lock transacional (`record_kicks_arena_match_result`) chamada via Azure Function (`/api/ReportArenaMatchResult`), garantindo impossibilidade absoluta de reentradas ou manipulação de vitórias no cliente.
- **Economia e Top 500:** Azure Function credita `KP` via PlayFab Economy v2 ao fim da *run*, e o índice parcial `idx_arena_pro_leaderboard` entrega consultas instantâneas do Top 500 da **PRO ARENA**.
