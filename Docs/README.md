# ⚽ KICKS — Game Design Document (GDD)

> **Your Skills. Your Game.**

Documentação oficial de design do **KICKS**, um jogo de futebol competitivo desenvolvido em **Unreal Engine 5** com foco em responsividade, alto teto mecânico, integridade competitiva (**Zero Pay-to-Win**) e ecossistema pronto para **esports**.

---

## Ficha Técnica

| Atributo | Definição |
| :--- | :--- |
| **Título** | KICKS |
| **Tagline** | *Your Skills. Your Game.* |
| **Gênero** | Futebol Competitivo (Híbrido: Arcade Competitivo + Fundamentos de Simulação) |
| **Estilo Visual** | Semi-realista estilizado |
| **Engine** | Unreal Engine 5 (C++ para sistemas core + Blueprints para prototipagem e UI) |
| **Plataforma Inicial** | PC (Steam) |
| **Expansão Prevista** | PlayStation e Xbox |
| **Modelo de Negócio** | Free-to-Play (Cosméticos + Passe de Temporada — Zero Pay-to-Win) |
| **Modo Principal (Fase 1)** | 11v11 (1v1 humano, controle completo da equipe) |
| **Expansão Principal (Fase 2)** | Kicks Clubs (11v11, até 22 jogadores humanos, controle individual) |
| **Versão do GDD** | v1.0 (Baseline de Design Oficial) |

---

## Índice da Documentação

1. [01 — Visão, Identidade e Modelo de Negócio](./01-visao-e-identidade.md)
   - Pilares inegociáveis, referências de DNA, sistema de atletas procedurais com evolução justa e monetização.
2. [02 — Gameplay Core e Controles](./02-gameplay-e-controles.md)
   - Física independente da bola, movimentação, assistências, finalização com timing, dribles, defesa manual, goleiros (`R3 + RS` e `△/Y`), cancelamento de animações e mapeamento de controle.
3. [03 — Regras de Partida, Stamina, Táticas e IA](./03-regras-taticas-e-ia.md)
   - Duração (2×5 min), sistema duplo de stamina, plano tático e atalhos no D-Pad, comportamento de IA e arbitragem/bolas paradas ágeis.
4. [04 — Modos de Jogo, Progressão e Ecossistema Esports](./04-modos-progressao-e-esports.md)
   - Prioridade de modos, teto competitivo justo (Cap), Kicks Ranked (MMR/Elo + divisões), Kicks Clubs e ferramentas oficiais de esports.
5. [05 — Direção de Arte, Câmeras, HUD e Áudio](./05-arte-ui-cameras-e-audio.md)
   - Paleta de cores, direção visual de UI vs. campo, câmeras competitivas e Pro, HUD minimalista configurável e feedback sonoro.
6. [06 — Arquitetura Técnica e Roadmap (v0.1 → v2.0)](./06-arquitetura-e-roadmap.md)
   - Stack tecnológica, arquitetura preparada para Kicks Clubs desde o dia 1, estrutura de pastas, roadmap oficial e escopo detalhado da `v0.1`.

### Aprofundamentos de Sistemas (v1.1)

7. [07 — Sistema de Atributos, Arquétipos e PlayStyles](./07-atributos-arquetipos-e-playstyles.md)
   - 6 pilares + 18 subatributos (40–99), bloco de Goleiro, Cap competitivo, respec (`KP`/`KC`) e PlayStyles balanceados.
8. [08 — Catálogo de Skill Moves (`RS`)](./08-catalogo-skill-moves.md)
   - 12 movimentos funcionais da v1.0, desbloqueio por atributo de Drible e contra-jogo anti-spam.
9. [09 — Física da Bola, Primeiro Toque e Timing de Finalização](./09-fisica-dominio-e-timing.md)
   - Parâmetros físicos competitivos, domínio fluido em Sprint e janela de Timing de 3 zonas.
10. [10 — Táticas, Formações e Comportamento da IA](./10-taticas-formacoes-e-ia.md)
    - 8 formações competitivas, 3 planos táticos, comandos do `D-Pad` e diretrizes de IA disciplinada.
11. [11 — Geração Procedural de Atletas, Economia e Cosméticos](./11-geracao-procedural-e-economia.md)
    - Aquisição via objetivos/Ranked/Passe/Mercado/Loja, economia dupla (`KP` + `KC`) e Passe bimestral de 50 níveis.
12. [12 — Kicks Ranked (MMR) e Ecossistema Esports](./12-ranked-mmr-e-esports.md)
    - Temporadas bimestrais, divisões/MMR, MD5 de colocação, proteção competitiva e ativação sustentável da Kicks Pro League.
13. [13 — Kicks Arena (Modo Semanal Estilo Knockouts — v1.1)](./13-kicks-arena-knockouts.md)
    - Renomeação do treino para Kicks Training, evento semanal Sex→Seg com tentativa única, ligas `Bronze → PRO ARENA`, Top 500 com 2 derrotas e desempate por Gol de Ouro.

### Planejamento de Produção

14. [14 — Prioridades do Protótipo Jogável (Arena 1v1)](./14-prioridades-prototipo-jogavel.md)
    - Diagnóstico do estado atual, backlog P0/P1/P2, roteiro de playtest e ordem de execução até o protótipo jogável.
15. [15 — Guia de Ajuste de Game Feel](./15-guia-de-ajuste-game-feel.md)
    - Onde mudar velocidade, chute, Timing, goleiro, bola, HUD, sons e animações direto nos Blueprints.

---

## Documentação Técnica (TDD)

- [TDD — Índice e Arquitetura Técnica UE5 C++ (v0.1)](./TDD/README.md)
  - [01 — Arquitetura Core, Controllers e Enhanced Input](./TDD/01-arquitetura-core-e-controllers.md)
  - [02 — Componentes de Gameplay e Física da Bola (`v0.1–v0.5`)](./TDD/02-componentes-e-sistemas-v01-v05.md)
  - [03 — Câmeras, Campo Oficial, HUD, Rede e Backend](./TDD/03-camera-campo-e-backend.md)
  - [04 — Plano de Implementação da v0.1](./TDD/04-plano-implementacao-v01.md)
  - [05 — Arquitetura de Backend (Azure PlayFab + Azure Functions + Supabase)](./TDD/05-arquitetura-backend-playfab-supabase.md)
