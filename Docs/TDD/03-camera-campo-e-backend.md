# 03 — Câmeras, Campo Oficial, HUD, Rede e Backend

## 1. Sistema de Câmeras (`Source/Kicks/Camera/`)

### `AKicksCameraRig`
Ator de câmera independente gerenciado pelo `PlayerController`, permitindo transição suave entre perfis sem depender de `SpringArm` preso a um único atleta:

1. **`EKicksCameraMode::CompetitiveWide` (Padrão Fase 1 — 11v11):**
   - Acompanha um ponto ponderado entre a `AKicksBall` (peso ~70%) e o `ActiveAthlete` (peso ~30%), com suavização (*Spring Interp*) e limites nas linhas laterais/fundo para nunca mostrar área vazia excessiva.
   - Parâmetros ajustáveis pelo jogador: **Altura**, **Zoom**, **Ângulo** e **Velocidade de Acompanhamento**.
2. **`EKicksCameraMode::ProThirdPerson` (Preparada para Fase 2 — Kicks Clubs):**
   - Posicionada atrás do atleta individual, com opção de alternar foco entre o eixo do gol adversário e a posição da `AKicksBall`.
3. **`EKicksCameraMode::Broadcast` (Modo Espectador / Replays):**
   - Câmera lateral de transmissão com zoom dinâmico na grande área.

---

## 2. Campo Oficial e Detecção de Regras (`Source/Kicks/Match/`)

Dimensões oficiais configuradas em centímetros (escala padrão UE5: `1 UU = 1 cm`):
- **Comprimento:** `10.500 cm` (105 m)
- **Largura:** `6.800 cm` (68 m)
- **Gol:** `732 cm` de largura × `244 cm` de altura (7,32 m × 2,44 m)
- **Grande Área:** `4.032 cm` × `1.650 cm`
- **Círculo Central:** raio `915 cm`

### Detecção de Gol e Linhas
- **`AKicksGoalVolume` (Home / Away):** Volume de detecção atrás da linha de gol que valida quando o **centro da `AKicksBall` ultrapassa completamente a linha + raio da bola** (`11 cm`), garantindo precisão de tecnologia da linha do gol.
- **`AKicksPitchBounds`:** Determina saídas de bola (lateral, escanteio, tiro de meta) usando `LastTouchAthlete` armazenado em `AKicksBall`.

---

## 3. Arquitetura de HUD (`Source/Kicks/UI/`)

Construída com **UMG** vinculada via **Delegates/Events** (zero lógica pesada em `Tick` de widgets):

- **`UKicksMatchHUDWidget`:** Contêiner principal que agrupa:
  - `UKicksScoreboardWidget` (placar compacto, cronômetro, acréscimos).
  - `UKicksRadarWidget` (projeção 2D normalizada das posições dos 22 atletas e da bola).
  - `UKicksTacticOverlayWidget` (feedback temporário ao usar `D-Pad`).
- **`UKicksAthleteIndicatorComponent` (World-Space / Screen-Projected):**
  - Cursor do atleta controlado + indicador sutil do próximo defensor na troca (`L1/LB`).
  - Barra compacta de força + flash de **Timing** (`#BFFF00` Verde Neon / Amarelo / Vermelho).
  - Barra dupla de **Stamina** (instantânea + marca do teto máximo atual).
- **Configuração Competitiva:** Cada módulo do HUD lê `UKicksHUDSettings` para permitir ligar/desligar indicadores individualmente.

---

## 4. Rede e Servidores Dedicados (Planejado para `v0.8+`)

- **Topologia:** Servidor Dedicado Autoritativo (Linux headless build da UE5) com tick rate competitivo alvo de **60 Hz**.
- **Replicação Otimizada:**
  - `AKicksBall` com alta prioridade de replicação e interpolação/predição via *Network Physics* do Chaos.
  - `AKicksAthleteCharacter` replicando posição, velocidade, rotação, estado de ação e stamina com `NetUpdateFrequency` otimizado (e *Replication Graph* quando escalar para 22 clientes humanos no `Kicks Clubs`).
- **Compensação de Timing:** O `ClientTimestamp` enviado em `FKicksShotRequest` permite ao servidor validar a janela de Timing (~80–120 ms) com justiça dentro de um limite razoável de latência.

---

## 5. Integração de Backend (Azure PlayFab + Azure Functions + Supabase)

| Serviço | Responsabilidade Técnica |
| :--- | :--- |
| **Azure PlayFab (Carteira, Identidade & Multiplayer)** | Login multiplataforma (`PlayFabId`), Cross-Play, Economy v2 (saldos `KP`/`KC`, loja e inventário), Passe Bimestral, MMR/Matchmaking, Lobbies Privados e hospedagem de servidores dedicados no **PlayFab Multiplayer Servers (MPS)** |
| **Azure Functions** | Camada server-side acionada pelo PlayFab para geração única de atletas, Mercado entre jogadores, respec e processamento de recompensas |
| **Supabase (PostgreSQL — Cartório Global)** | Registro Único Global dos atletas (`dna_hash` com restrição `UNIQUE` bloqueando duplicatas no mesmo milissegundo), atributos/XP detalhados, listagens e histórico do Mercado/Transferências |
| **Segurança de Economia** | Toda alteração de `KP`, `KC`, posse de atletas, respec e MMR ocorre exclusivamente via **Azure Functions / PlayFab / Servidor Dedicado (MPS)** — nunca diretamente pelo cliente UE5 |

> Especificação completa de tabelas, fluxos atômicos e contrato UE5 C++ em [05-arquitetura-backend-playfab-supabase.md](./05-arquitetura-backend-playfab-supabase.md).
