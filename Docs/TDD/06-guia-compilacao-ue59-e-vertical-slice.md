# 06 — Guia de Primeira Compilação (UE 5.9.0 Preview 2) e Montagem do Vertical Slice

> **Objetivo:** Compilar toda a base C++ do **KICKS** (`v0.1` → `v1.4`) no **Unreal Engine 5.9.0 Preview 2**, validar os Automation Tests unitários e montar o primeiro protótipo jogável em `Content/` (`Kicks Training` 1v1 e `11v11`).

---

## 1. Pré-requisitos no Host (Linux)

### 1.1 Instalar Git LFS antes de salvar qualquer `.uasset` / `.umap`
```bash
sudo apt update && sudo apt install -y git-lfs
git lfs install
```
*(O repositório já possui `.gitattributes` configurado para rastrear `.uasset`, `.umap`, `.fbx`, `.png` e `.wav` via LFS.)*

### 1.2 Compilar e testar na Unreal Engine 5.9.0 Preview 2

Na raiz do projeto, execute os comandos abaixo. Os scripts usam Python 3 para validar a versão da instalação no arquivo `Engine/Build/Build.version` antes de abrir o editor ou iniciar a compilação.

```bash
# Ajuste apenas se a instalação estiver em outra pasta
export UE_ENGINE="/mnt/games_nvme/Linux_Unreal_Engine_5.9.0_preview-2/Engine"

Tools/test_linux.sh
Tools/launch_editor_linux.sh
```

`Tools/test_linux.sh` compila o alvo `KicksEditor`, executa quatro testes no editor e inicia cada mapa em modo de jogo para os testes `Kicks.Gameplay.Training` e `Kicks.Gameplay.Stadium`. Os relatórios ficam em `Saved/Logs/Tests-*.log`.

### 1.3 Gerar e executar o pacote Linux

```bash
Tools/package_linux.sh
Saved/StagedBuilds/Linux/Kicks.sh
```

Os mapas e Blueprints já estão no projeto. As próximas seções descrevem a montagem dos assets para quem precisar recriá-los. Não é necessário regenerá-los para jogar.

---

## 2. Configuração do Enhanced Input (`Content/Input/`)

Crie a pasta `Content/Input/` e os seguintes **Input Actions (`UInputAction`)**:

| Asset em `Content/Input/` | Value Type | Mapeamento sugerido (Gamepad / Teclado) | Propriedade em `AKicksTeamPlayerController` |
| :--- | :--- | :--- | :--- |
| `IA_Move` | `Axis2D (Vector2D)` | Left Stick / `W A S D` | `MoveAction` |
| `IA_Sprint` | `Digital (bool)` | `R2` / `RT` / `Left Shift` | `SprintAction` |
| `IA_Shield` | `Digital (bool)` | `L2` / `LT` / `Left Ctrl` | `ShieldAction` |
| `IA_PassShort` | `Digital (bool)` | `Cross` / `A` / `J` | `PassShortAction` |
| `IA_PassThrough` | `Digital (bool)` | `Triangle` / `Y` / `K` | `PassThroughAction` |
| `IA_Cross` | `Digital (bool)` | `Square` / `X` / `U` | `CrossAction` |
| `IA_Shoot` | `Digital (bool)` | `Circle` / `B` / `Space` | `ShootAction` |
| `IA_FinesseMod` | `Digital (bool)` | `R1` / `RB` / `E` | `FinesseModAction` |
| `IA_ChipMod` | `Digital (bool)` | `L1` / `LB` / `Q` | `ChipModAction` |
| `IA_CancelAction` | `Digital (bool)` | `R2 + L2` ou `Right Mouse` | `CancelAction` |
| `IA_SkillStick` | `Axis2D (Vector2D)` | Right Stick / Mouse Delta / Setas | `SkillStickAction` |
| `IA_FlickUp` | `Digital (bool)` | `R3` (Click RS) / `F` | `FlickUpAction` |
| `IA_TacticCycleLeft` | `Digital (bool)` | `D-Pad Left` / `1` | `TacticCycleLeftAction` |
| `IA_TacticCycleRight` | `Digital (bool)` | `D-Pad Right` / `2` | `TacticCycleRightAction` |
| `IA_TacticOffenseQuick` | `Digital (bool)` | `D-Pad Up` / `3` | `TacticOffenseQuickAction` |
| `IA_TacticDefenseQuick` | `Digital (bool)` | `D-Pad Down` / `4` | `TacticDefenseQuickAction` |

1. Crie `IMC_KicksGlobal` (`Input Mapping Context`) e vincule todos os 16 `IA_*`.
2. Crie `BP_KicksTeamPlayerController` herdando de `AKicksTeamPlayerController` (`Content/Blueprints/Core/`).
3. No `Details` do `BP_KicksTeamPlayerController`, atribua `GlobalMappingContext = IMC_KicksGlobal` e cada `IA_*` ao seu respectivo campo.

---

## 3. Montagem dos Blueprints Base e Níveis (`Content/`)

### 3.1 `BP_KicksBall` (herda de `AKicksBall`)
- Adicione um `StaticMeshComponent` com esfera escalada para diâmetro de `22 cm` (escala `0.22` se a esfera padrão tiver `100 cm`).
- Garanta que `CollisionSphere` permaneça como raiz simulando física (`Radius = 11.0f cm`).

### 3.2 `BP_KicksAthlete` (herda de `AKicksAthleteCharacter`)
- Configure o `Mesh` (Skeletal Mesh Mannequin/estilizado com altura ~180 cm, pés no chão em `Z = -90`).
- Em `AKicksAthleteCharacter`, o raio/meia-altura da cápsula já é `34 × 90 cm`.

### 3.3 Nível 1 — `L_KicksTraining` (Primeiro Teste Jogável 1v1!)
1. Crie um nível vazio/básico em `Content/Maps/L_KicksTraining`.
2. Adicione um piso plano cobrindo `12000 × 8500 cm` centrado em `(0, 0, 0)` com material verde (`#2F7D3A` referência do Brand Guide).
3. Marque visualmente o campo oficial (`10500 × 6800 cm`, gols em `X = ±5250 cm`, largura `732 cm`, altura `244 cm`).
4. Crie `BP_KicksTrainingGameMode` herdando de `AKicksTrainingGameMode` e preencha:
   - `PlayerControllerClass = BP_KicksTeamPlayerController`
   - `BallClass = BP_KicksBall`
   - `AthleteClass = BP_KicksAthlete`
5. Em **World Settings** de `L_KicksTraining`, defina **GameMode Override = `BP_KicksTrainingGameMode`**.
6. Dê **Play (PIE)** para jogar instantaneamente `1v1` contra o goleiro IA com Timing de 3 zonas e skill moves!

### 3.4 Nível 2 — `L_KicksStadium` (Partida Completa 11v11)
- Mesmo gramado e balizas oficiais, usando `BP_KicksGameMode` (herda de `AKicksGameMode`) com `bAutoSpawnFull11v11Teams = true` e `bAutoSpawnGoalVolumes = true`.

---

## 4. Montagem do HUD e Menus com o Brand Guide v2.0

Consulte o manual visual interativo em [`Docs/Brand/kicks-brand-guide.html`](../Brand/kicks-brand-guide.html).

1. **Fontes (`Content/UI/Fonts/`):** importe **Figtree** (pesos `400`, `600`, `700`, `800`, `900`) para menus e **Barlow Condensed** (`600`, `700`, `800`) para o HUD em partida.
2. **Blueprint Function Library de Cores:** use os nós de `UKicksBrandTheme` diretamente nos Widgets (`GetCarbonColor`, `GetElectricPurpleColor`, `GetNeonGreenColor`, `GetLilacColor`, `GetRankedDivisionColor`, `GetArenaLeagueColor`).
3. **Widgets Blueprint a criar em `Content/UI/`:**
   - `WBP_MatchHUD` (pai: `UKicksMatchHUDWidget`) — placar superior esquerdo + cronômetro neon + escuta `BP_OnScoreUpdated`, `BP_OnClockUpdated`, `BP_OnLiveStatsUpdated`.
   - `WBP_PlayerCard_Self` e `WBP_PlayerCard_Opponent` (pai: `UKicksPlayerCardWidget`, com `bTrackClosestOpponent = false` e `true`) — escutam `BP_OnPlayerCardUpdated` e pintam o acento usando `GetCardAccentColor()`.
   - `WBP_Radar` (pai: `UKicksRadarWidget`) — mini campo `#2F7D3A` translúcido, casa em branco, visitante em `#FF5C8A`, ativo/bola em `#BFFF00`.
   - `WBP_TrainingHUD` (pai: `UKicksTrainingHUDWidget`) — seletor dos 5 drills, placar/streak e botão Reset.
   - `WBP_MainMenu`, `WBP_ArenaHub`, `WBP_PauseMenu` (pais: `UKicksMainMenuWidget`, `UKicksArenaHubWidget`, `UKicksPauseMenuWidget`).

---

## 5. Versão e alvos

- A Unreal identifica a instalação em `Kicks.uproject` por `EngineAssociation = "5.9"`. Os scripts Linux verificam a versão 5.9.0 e a changelist 60738873 da Preview 2.
- Os alvos `Kicks`, `KicksEditor` e `KicksServer` usam `BuildSettingsVersion.V8` e `EngineIncludeOrderVersion.Unreal5_9`.
- A distribuição binária Linux instalada permite compilar o jogo e o editor. O executável dedicado `KicksServer` exige uma distribuição com suporte ao alvo Server.
