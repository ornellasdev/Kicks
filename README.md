# ⚽ KICKS

> **Your Skills. Your Game.**

**KICKS** é um jogo de futebol competitivo em desenvolvimento na **Unreal Engine 5.9.0 Preview 2 (C++ + Blueprints)**, projetado com foco em responsividade, física independente da bola, defesa 100% manual, alto teto mecânico e integridade competitiva (**Zero Pay-to-Win**).

---

## Visão Rápida

- **Estilo Visual:** Semi-realista estilizado (`#7C3AED` Roxo Elétrico, `#BFFF00` Verde Neon, `#101014` Preto Carbono, `#FFFFFF` Branco)
- **Gameplay:** Híbrido entre arcade competitivo e fundamentos de simulação
- **Fase 1 (v0.1 → v1.0):** 11v11 competitivo (1v1 humano, controle completo da equipe)
- **Fase 2 (v2.0):** **Kicks Clubs** (11v11 com até 22 jogadores humanos, controle individual)
- **Plataforma Inicial:** PC (Steam) — expansão futura para PlayStation e Xbox
- **Modelo:** Free-to-Play com cosméticos e Passe de Temporada bimestral

---

## Jogar no Linux

O jogo abre no **menu principal** (`L_KicksMenu`): Treino 1v1 contra o goleiro, Partida contra a CPU, Partida com 2 jogadores no mesmo PC (jogador 1 na casa, jogador 2 no visitante, mesma câmera) e Sair. Escolha com W/S ou o direcional e confirme com Enter/Espaço ou A. No fim da partida, a tela de resultado oferece jogar de novo (Enter / A) ou voltar ao menu (Backspace / B / Start). Com a Unreal 5.9.0 Preview 2 instalada, use `Tools/launch_editor_linux.sh -game` após compilar o editor. Para gerar o pacote, execute `Tools/package_linux.sh`. Para jogar sem o editor, abra `Saved/StagedBuilds/Linux/Kicks.sh` mantendo as pastas ao lado dele.

| Ação offline | Teclado | Controle |
| --- | --- | --- |
| Voltar ao menu principal | Backspace | Start (Menu) |
| Alternar entre treino e estádio | M | — |
| Próximo desafio de treino | T | View |
| Repor bola e recuperar stamina | R | — |
| Ativar ou desativar goleiro no treino | G | — |
| Controlar o próprio goleiro no estádio, sem a bola | Segurar F e mover com WASD ou setas | Segurar R3 e mover com qualquer analógico |
| Mandar o goleiro sair, longe da bola | Segurar K | Segurar Y |
| Mover e correr | WASD e Shift | Analógico esquerdo e RT |
| Carregar e chutar | Segurar e soltar Espaço | Segurar e soltar B |
| Chute colocado com bola | E + Espaço | RB + B |
| Desarme em pé sem bola | Espaço | B |
| Bote sem bola | Ctrl + Espaço | LT + B |
| Carrinho sem bola | U | X |
| Passe curto, enfiada ou cruzamento | J, K ou U | A, Y ou X |

No estádio, aguarde dois segundos pelo apito. A bola fica na marca central e o relógio começa com o apito. Depois de um gol, a equipe que sofreu o gol dá a saída.

Para manter o goleiro parado, segure F ou R3 e solte o direcional. Solte F ou R3 para voltar ao jogador de linha. Com a bola nos pés do jogador de linha, F ou R3 levanta a bola. No treino individual, só há goleiro adversário.

Nos passes, aponte para o companheiro e segure o botão para dosar a força. Toques breves favorecem opções próximas. Segurar por 0,8 segundo dá força máxima. A enfiada busca o espaço à frente e o cruzamento ajusta o arco à distância. Sem companheiro no cone, vale a direção manual.

O controle acompanha o jogador do seu time que domina a bola. Nos chutes normal e colocado, use a direção lateral para escolher o canto. Sem direção lateral, a mira favorece o canto oposto. A cavadinha continua manual.

Para testar, execute `Tools/test_linux.sh`. O script compila o editor e roda os testes de regras, treino, animações e estádio sem interface gráfica. Os scripts usam a Preview 2 (CL 60738873). Se a instalação estiver em outro local, defina `UE_ENGINE` com o caminho da pasta `Engine`. Os testes do banco usam uma instância descartável e estão descritos em [Backend](./Backend/README.md).

## Documentação Oficial

- **Game Design Document (GDD v1.1):** [`Docs/README.md`](./Docs/README.md)
- **Brand Guide v2.0 (Identidade Visual & Mockups HTML):** [`Docs/Brand/kicks-brand-guide.html`](./Docs/Brand/kicks-brand-guide.html)
- **Technical Design Document (TDD UE5 C++):** [`Docs/TDD/README.md`](./Docs/TDD/README.md)
- **Guia de Compilação (UE 5.9.0 Preview 2) & Vertical Slice:** [`Docs/TDD/06-guia-compilacao-ue59-e-vertical-slice.md`](./Docs/TDD/06-guia-compilacao-ue59-e-vertical-slice.md)
- **Prioridades do Protótipo Jogável (Arena 1v1):** [`Docs/14-prioridades-prototipo-jogavel.md`](./Docs/14-prioridades-prototipo-jogavel.md)
- **Plano de Implementação da v0.1:** [`Docs/TDD/04-plano-implementacao-v01.md`](./Docs/TDD/04-plano-implementacao-v01.md)

---

## Stack Tecnológica

| Tecnologia | Uso |
| :--- | :--- |
| **Unreal Engine 5.9.0 Preview 2** | Engine principal (`BuildSettingsVersion.V8`) |
| **C++20** | Sistemas core (movimentação, física da bola, stamina, ações, rede, IA) |
| **Blueprints / UMG** | Prototipagem, câmeras, animações e HUD |
| **Blender** | Modelagem 3D |
| **Azure PlayFab** | Login multiplataforma, Cross-Play, Economy v2 (`KP`/`KC`), Passe Bimestral, MMR, Matchmaking e Servidores Dedicados (MPS) |
| **Azure Functions + Supabase (PostgreSQL)** | Cartório Global de Atletas Únicos (`UNIQUE dna_hash`) e Mercado/Transferências entre jogadores |
| **GitHub + Git LFS** | Versionamento de código e assets |

---

## Status Atual

- [x] Game Design Document (GDD v1.1) modular concluído
- [x] Technical Design Document (TDD) para UE5 C++ concluído
- [x] Repositório base configurado com `.gitignore` (UE5) e `.gitattributes` (Git LFS)
- [x] **v0.1 (Base C++)** — Projeto UE5 C++, atleta jogável, stamina dupla, atributos e câmera competitiva
- [x] **v0.2 (Base C++)** — Física independente da bola (`AKicksBall` + efeito Magnus), domínio estável em Sprint, condução (`LS`) e proteção (`L2/LT`)
- [x] **v0.3 (Base C++)** — Passes semi-assistidos (`UKicksPassingComponent`) e finalizações com Timing de 3 zonas (`UKicksShootingComponent`: padrão, colocado `R1+○`, cavadinha `L1+○`)
- [x] **v0.4 (Base C++)** — Dribles (`UKicksDribblingComponent`: 12 *skill moves* no `RS` com anti-spam) e defesa 100% manual (`UKicksDefendingComponent`: contenção, desarme e carrinho)
- [x] **v0.5 (Base C++)** — Goleiros (`UKicksGoalkeeperComponent`: IA forte + `R3+RS` + saída `△/Y`) e sistema oficial de gols (`AKicksGoalVolume` + placar/reset)
- [x] **v0.6 (Base C++)** — Táticas e IA (`AKicksTeamManager`, 8 formações, planos no `D-Pad`, troca `L1/RS`, chamadas `L1/R1` e `UKicksTacticalAIComponent`)
- [x] **v0.7 (Base C++)** — Partida completa 11v11 offline (cronômetro `2×5 min` + acréscimos, auto-spawn 11v11, arbitragem `AKicksRefereeManager` e HUD/Radar base)
- [x] **v0.8 (Base C++)** — Multiplayer online 1v1 em servidores dedicados 60 Hz (`KicksServer.Target.cs`, `AKicksPlayerState`, `Server_*` RPCs, `NetMulticast` e compensação de Timing)
- [x] **v0.9 (Base C++ & Backend)** — `UKicksPlayFabSubsystem`, `UKicksGameInstance`, Ranked MMR/Elo (`UKicksRankedSystem`), Gerador Procedural + Cap (`UKicksAthleteGenerator`), Migration SQL Supabase (`UNIQUE dna_hash`) e Azure Functions
- [x] **v1.0 (Base C++ — Early Access & Ferramentas Esports)** — `AKicksCameraRig` (`CompetitiveWide`, `Broadcast` com zoom dinâmico, `ProThirdPerson`), `AKicksSpectatorController`, Replay data-driven `UKicksReplaySubsystem` (30 Hz ring buffer + interpolação slow-motion), estatísticas ao vivo (`FKicksMatchLiveStats`) e reporte automático `FullTime -> PlayFab`
- [x] **v1.1 (Base C++ & Backend — Kicks Arena)** — Renomeação do treino para `Kicks Training`, modo semanal **Kicks Arena** (Sex→Seg, tentativa única, ligas `Bronze [20: 2/2/2] → Prata [18: 3/2/2] → Ouro [16: 4/3/2] → Elite [14: 5/3/2] → PRO ARENA [2 derrotas / Top 500]`), desempate por **Gol de Ouro** (`AKicksGameMode`/`AKicksGameState`), `UKicksArenaSystem`, Migration `002` Supabase e Azure Function `ReportArenaMatchResult`
- [x] **v1.2 (Base C++ — Kicks Training)** — Modo livre `1v1` contra goleiro e 4 desafios (`TimingFinishing`, `SetPieceFreeKick`, `SetPiecePenalty`, `DribbleCircuit`) com `AKicksTrainingGameMode`, `UKicksTrainingChallengeComponent` (alvos nos ângulos, streak e recorde pessoal), `UKicksTrainingHUDWidget` e `ResetFullStamina()`
- [x] **v1.3 (Base C++ — Brand Guide v2.0, Pausa/Substituições, UI Base e Testes)** — `Docs/Brand/kicks-brand-guide.html`, `UKicksBrandTheme`, sistema de 3 pausas e 5 substituições com banco procedural (`AKicksTeamManager`/`AKicksGameMode`/`AKicksGameState`), widgets `UKicksPlayerCardWidget`, `UKicksMainMenuWidget`, `UKicksArenaHubWidget`, `UKicksPauseMenuWidget` e suíte de Automation Tests UE5 (`KicksCoreAutomationTests.cpp`)
- [x] **v1.4 (Backend Completo + Testes Executáveis + GitHub Actions CI)** — Projeto TypeScript/Azure Functions v4 com os 8 endpoints esperados pelo UE5 (`RecruitUniqueAthlete`, `RespecAthleteBuild`, `CreateMarketListing`, `PurchaseMarketListing`, `GetKicksArenaStatus`, `GetProArenaTop500Leaderboard`, `ReportArenaMatchResult`, `ReportMatchResult`), biblioteca compartilhada `kicksDomain.ts`, testes executáveis (`node --test`) e pipeline CI em `.github/workflows/kicks-ci.yml`
- [ ] **Protótipo Jogável (Arena 1v1)** — prioridades P0/P1/P2 em [`Docs/14-prioridades-prototipo-jogavel.md`](./Docs/14-prioridades-prototipo-jogavel.md): HUD e feedback de Timing, debug, playtest, animação/áudio e, depois, IA com bola para o 11v11 offline
- [ ] **v2.0** — **Kicks Clubs** (`AKicksProPlayerController`, partidas 11v11 com até 22 jogadores humanos e controle individual de atleta)
