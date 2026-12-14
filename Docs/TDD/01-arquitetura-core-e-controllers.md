# 01 — Arquitetura Core, Controllers e Enhanced Input

## 1. Desacoplamento `Controller` vs. `Athlete` (Base para Kicks Clubs)

O coração técnico do KICKS é garantir que **`AKicksAthleteCharacter` nunca dependa de saber quem o controla**. Ele apenas recebe intenções padronizadas (`FKicksMoveInput`, `FKicksActionRequest`).

```text
                         ┌──────────────────────────────┐
                         │   AKicksAthleteCharacter     │
                         │  (Corpo + Componentes Core)  │
                         └──────────────▲───────────────┘
                                        │ (Intenções via Interface / API)
           ┌────────────────────────────┼────────────────────────────┐
           │                            │                            │
┌──────────┴───────────────┐ ┌──────────┴──────────────┐ ┌───────────┴──────────────┐
│ AKicksTeamPlayerController│ │ AKicksProPlayerController│ │    AKicksAIController    │
│   (Fase 1 — 1v1 11v11)   │ │  (Fase 2 — Kicks Clubs) │ │ (Companheiros / Goleiro) │
│ Troca cursor (L1 / RS)   │ │ Travado em 1 atleta     │ │ Executa plano tático     │
│ Comanda D-Pad e GK R3+RS │ │ Câmera Pro dedicada     │ │ Responde a L1 / R1       │
└──────────────────────────┘ └─────────────────────────┘ └──────────────────────────┘
```

### Benefício Direto
- Na **Fase 1 (`v0.1–v1.0`)**, cada jogador humano usa `AKicksTeamPlayerController`, que possui um ponteiro para o `ActiveAthlete` atual e troca esse ponteiro com `L1/LB` ou `RS`, enquanto os outros 10 atletas do time são guiados por `AKicksAIController`.
- Na **Fase 2 (`Kicks Clubs v2.0`)**, cada jogador humano usa `AKicksProPlayerController` vinculado permanentemente ao seu atleta. **Nenhum componente de física, passe, chute, drible, stamina ou defesa precisa ser reescrito.**

---

## 2. Classes Core da Partida (`Source/Kicks/Core/` e `Match/`)

| Classe C++ | Classe Base UE5 | Responsabilidade Principal |
| :--- | :--- | :--- |
| `UKicksGameInstance` | `UGameInstance` | Sessão do jogador, autenticação Azure PlayFab (`PlayFabId`), configurações de câmera/HUD e cache local de elenco |
| `AKicksGameMode` | `AGameModeBase` | **Somente Servidor:** regras da partida, spawn de equipes/bola, validação de gols, faltas, cronômetro (2×5 min) e fluxo de estados |
| `AKicksGameState` | `AGameStateBase` | **Replicado a todos:** placar, tempo de jogo, `EKicksMatchPhase` (Kickoff, Playing, GoalScored, SetPiece, HalfTime, FullTime), referência à `AKicksBall` |
| `AKicksPlayerState` | `APlayerState` | **Replicado:** ID da conta, time (`Home`/`Away`), plano tático ativo, substituições restantes e estatísticas |
| `AKicksTeamManager` | `AActor` *(por equipe)* | Gerencia os 11 atletas do time, formação ativa, linha defensiva e delegação de IA/cursor |

---

## 3. Enhanced Input System (Contextos Modulares)

Utilizamos **Enhanced Input** nativo da UE 5.9.0 Preview 2 com **Input Mapping Contexts (IMC)** empilhados por prioridade conforme o estado de posse da equipe:

| IMC (Asset) | Quando Ativo | Exemplos de Input Actions (`IA_*`) |
| :--- | :--- | :--- |
| `IMC_Kicks_Global` | Sempre durante a partida | `IA_Move` (`LS`), `IA_Sprint` (`R2/RT`), `IA_CancelAction` (`L2+R2`), `IA_TacticPlan` (`D-Pad ←/→`), `IA_TacticMenuOffense` (`D-Pad ↑`), `IA_TacticMenuDefense` (`D-Pad ↓`), `IA_Pause` |
| `IMC_Kicks_Offense` | Equipe com posse de bola | `IA_PassShort` (`✕/A`), `IA_PassThrough` (`△/Y`), `IA_Cross` (`□/X`), `IA_Shoot` (`○/B`), `IA_FinesseMod` (`R1/RB`), `IA_ChipMod` (`L1/LB`), `IA_ShieldBall` (`L2/LT`), `IA_SkillStick` (`RS`), `IA_CallRun` (`L1/LB`), `IA_CallSupport` (`R1/RB`) |
| `IMC_Kicks_Defense` | Equipe sem posse de bola | `IA_SwitchClosest` (`L1/LB`), `IA_SwitchDirectional` (`RS`), `IA_Jockey` (`L2/LT`), `IA_StandTackle` (`○/B`), `IA_SlideTackle` (`□/X`), `IA_GKRush` (`△/Y`), `IA_GKManualMove` (`R3 + RS`) |

> **Observação de Input Buffering:** Ações de passe, chute e desarme gravam um `FKicksBufferedAction` com validade curta (~150 ms) para garantir responsividade imediata quando o atleta está terminando um passo ou primeiro toque.

---

## 4. Fluxo `Input → Request → Server Authority`

Para manter o código pronto para servidores dedicados sem atrapalhar testes locais na `v0.1`:

1. **Cliente (Controller):** Captura o `InputAction`, monta uma struct leve (ex.: `FKicksShotRequest { Direction, Power01, ShotType, ClientTimestamp }`).
2. **Roteamento:** Chama o método `RequestShoot(const FKicksShotRequest&)` no `AKicksAthleteCharacter` ativo.
3. **Execução Autoritativa:**
   - Em partida local/offline (`HasAuthority() == true`), executa diretamente `ExecuteShoot_Internal()`.
   - Em partida online (`HasAuthority() == false`), envia `Server_RequestShoot(Request)` (RPC confiável) e dispara feedback local leve de preparação; o servidor valida posse/stamina/timing e aplica o impulso real na `AKicksBall`.
