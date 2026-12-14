# 14 — Prioridades do Protótipo Jogável (Arena 1v1)

> **Data da análise:** 13/12/2026 · **Commit analisado:** `625c710`
> **Meta:** uma **Arena 1v1 contra goleiro** com *game feel* viciante (ver [06 — Roadmap, seção 5](./06-arquitetura-e-roadmap.md)), antes de voltar a 11v11, online, Ranked e backend.

---

## 1. Diagnóstico

O C++ cobre o roadmap até a `v1.4` (~14.500 linhas), compila no UE 5.9.0 Preview 2 e o `L_KicksTraining` abre em PIE sem erros. Mesmo assim, o jogo **ainda não é jogável**: o jogador não vê o que está acontecendo, porque não há HUD, barra de força/Timing, animação nem som. Os 4 Automation Tests (`Kicks.*`) passam, mas testam só regras puras (Arena, Elo, Cap, compensação de Timing), não gameplay.

O 11v11 offline contra a CPU está mais longe: `UKicksTacticalAIComponent` só posiciona os atletas. A IA nunca passa, chuta, dribla nem pressiona, então o time adversário não ataca.

---

## 2. Níveis de prioridade

| Nível | Significado |
| :--- | :--- |
| **P0** | Bloqueia a Arena 1v1 jogável. Fazer primeiro. |
| **P1** | Necessário para a Arena 1v1 ser boa de jogar e apresentável. |
| **P2** | Necessário só para o 11v11 contra a CPU / fluxo completo de jogo. |
| **Congelado** | Já escrito, mas fora do foco até o fim do P2 (online, PlayFab, Ranked, Arena semanal, mercado, backend). |

---

## 3. Backlog priorizado

### P0 — Enxergar e validar o loop

| # | Item | Situação atual | Entrega |
| :--- | :--- | :--- | :--- |
| P0.1 | HUD de treino e partida | Nenhum `WBP_*` existe e nada chama `CreateWidget`. | `WBP_TrainingHUD` (pai `UKicksTrainingHUDWidget`) e `WBP_MatchHUD` (pai `UKicksMatchHUDWidget`), criados no `BeginPlay` do controller local via novas propriedades `TrainingHUDClass` / `MatchHUDClass`. |
| P0.2 | Feedback de força e Timing | Barra e 3 zonas de Timing existem só em dados. | Barra sobre o atleta lendo o carregamento do `UKicksShootingComponent` / `UKicksPassingComponent`, com flash `#BFFF00` no Timing perfeito. |
| P0.3 | Debug e logs de gameplay | Nenhum `LogKicks`, `DrawDebug` ou mensagem na tela. | Categoria `LogKicks` + CVar `kicks.Debug` desenhando alvo do chute, posse, estado do goleiro e fase da partida. |
| P0.4 | Leitura visual de atletas e posse | Atacante e goleiro são o mesmo cilindro com o mesmo material. | Material Away no goleiro, cursor/anel neon no atleta ativo e indicador na bola dominada. |
| P0.5 | Roteiro de playtest da Arena 1v1 | Só houve duas sessões PIE curtas sem registro. | Executar o roteiro da seção 4 e abrir uma issue por falha encontrada. |

### P1 — Game feel e apresentação

| # | Item | Situação atual | Entrega |
| :--- | :--- | :--- | :--- |
| P1.1 | Animação | Sem Skeletal Mesh, Anim Blueprint ou montagens. | Manequim UE5 + locomoção (idle/corrida/sprint) + 4 montagens (chute, passe, carrinho, defesa do goleiro) disparadas pelos eventos existentes. |
| P1.2 | Áudio de feedback | Nenhum som. | 6 sons: passe, chute, chute Timing perfeito, defesa, trave, apito/gol. |
| P1.3 | Gol físico com rede | Traves são cubos e não há rede. | Rede com colisão macia atrás do `AKicksGoalVolume`. |
| P1.4 | Reposição do goleiro | Após segurar, o goleiro volta a `Positioning` com a bola parada nos pés. | Rolar/chutar para o meio ou resetar o drill após a defesa. |
| P1.5 | Cancelamento no gamepad | `IA_CancelAction` só no botão direito do mouse. | Chorded Action `LT+RT` no `IMC_KicksGlobal` (via `Tools/setup_kicks_vertical_slice.py`). |
| P1.6 | `ProjectID` inválido | `KICKS000…001` gera erro de `LoadConfig` a cada abertura. | GUID válido em `Config/DefaultGame.ini`. |
| P1.7 | Tuning sem recompilar | Constantes de aceleração, chute, Timing e reflexo do goleiro espalhadas. | Expor como `EditDefaultsOnly` e ajustar nos Blueprints. |

### P2 — 11v11 contra a CPU

| # | Item | Situação atual | Entrega |
| :--- | :--- | :--- | :--- |
| P2.1 | IA com a bola | IA que domina a bola anda até o slot e nunca passa/chuta. | Decisão simples do portador (passar ao livre, chutar na área, conduzir) + pressão leve, sem desarme automático (GDD 03, seção 4). |
| P2.2 | Troca automática no passe | Humano continua no passador; só troca com `L1`. | Trocar para o receptor quando o passe sai. |
| P2.3 | Multiplayer local (2 controles) | Sem `CreatePlayer`; 1v1 humano só pelo caminho online. | Segundo jogador local no `GameMode`, atribuído ao lado Away. Entregue: `UKicksGameInstance::EnsureLocalPlayerCount` + redistribuição dos controles. |
| P2.4 | Fluxo de jogo | Sem menu, tela de resultado ou troca de mapa. | `WBP_MainMenu` (Treino / Partida) e tela de resultado no `FullTime`. Entregue em Canvas: `L_KicksMenu` + `AKicksMenuGameMode`/`AKicksMenuHUD`, resultado em `AKicksHUD`. |

---

## 4. Roteiro de Playtest — Arena 1v1 (`L_KicksTraining`, gamepad)

- [ ] O atleta anda na direção certa do analógico e do WASD com a câmera lateral.
- [ ] Domina a bola ao encostar e conduz em sprint sem perder.
- [ ] Chute normal, colocado (`RB`) e cavadinha (`LB`) saem com força proporcional ao tempo segurado.
- [ ] O goleiro defende chutes fracos e toma chutes bons no ângulo.
- [ ] Gol conta, aparece no HUD e o drill reseta; bola para fora também reseta.
- [ ] Os 4 desafios (Timing, falta, pênalti, circuito de drible) iniciam e pontuam.

---

## 5. Ordem de execução

1. **P0.1 → P0.4** (enxergar o jogo).
2. **P0.5** (playtest) e correção do que aparecer.
3. **P1** (corpo, som, gol, goleiro, input, tuning).
4. **P2** (abrir o 11v11).
5. Só então retomar o que está **Congelado**.

Cada item tem uma issue no GitHub, no milestone **Protótipo Jogável — Arena 1v1**, com o label `prioridade:P0`, `prioridade:P1` ou `prioridade:P2`: P0.1–P0.5 = #1–#5, P1.1–P1.7 = #6–#12, P2.1–P2.4 = #13–#16.
