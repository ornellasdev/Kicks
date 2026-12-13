# 15 — Guia de Ajuste de Game Feel (sem recompilar)

> Issue #12 do milestone **Protótipo Jogável — Arena 1v1**. Todos os valores abaixo são `EditDefaultsOnly`: ajuste no Blueprint, salve e dê Play. Não é preciso recompilar o C++.

## Onde ajustar

| O que você quer mudar | Blueprint | Componente / seção nos Details | Propriedades |
| :--- | :--- | :--- | :--- |
| Velocidade de corrida e sprint | `BP_KicksAthlete` | `CharMoveComp` → *Kicks / Movement / Speed* | `BaseJogSpeed`, `MinSprintSpeed`, `MaxSprintSpeed`, `ShieldSpeed`, `JockeySpeed` |
| Aceleração e giro | `BP_KicksAthlete` | `CharMoveComp` → *Kicks / Movement / Acceleration, Turning* | `MinAcceleration`, `MaxAccelerationValue`, `MinTurnRateYaw`, `MaxTurnRateYaw` |
| Velocidade de carga do chute | `BP_KicksAthlete` | `ShootingComponent` → *Kicks / Shooting / Config* | `ChargeRatePerSecond`, `ShotWindUpDurationSec` |
| Força e altura dos chutes | `BP_KicksAthlete` | `ShootingComponent` → *Kicks / Shooting / Profiles* | `Standard*`, `Finesse*`, `Chip*` (velocidade mín./máx., loft, spin) |
| Janela de Timing | `BP_KicksAthlete` | `ShootingComponent` → *Kicks / Shooting / Timing* | `PerfectTimingHalfWindowSec`, `OkTimingHalfWindowSec`, `ColdBloodedPerfectHalfWindowSec` |
| Recompensa/punição do Timing | `BP_KicksAthlete` | `ShootingComponent` → *Kicks / Shooting / Timing* | `Green*Mult`, `Yellow*Mult`, `Red*Mult` |
| Precisão da finalização | `BP_KicksAthlete` | `ShootingComponent` → *Kicks / Shooting / Accuracy* | `MaxAimErrorDegWorstFinisher`, `MaxAimErrorDegBestFinisher` |
| Passe | `BP_KicksAthlete` | `PassingComponent` → *Kicks / Passing* | `ChargeRatePerSecond`, perfis de passe curto, enfiada e cruzamento |
| Reflexo e alcance do goleiro | `BP_KicksAthlete` | `GoalkeeperComponent` → *Kicks / Goalkeeper* | `MinReactionDelaySec`, `MaxReactionDelaySec`, `MinDiveReachCm`, `MaxDiveReachCm`, `SaveContactRadiusCm` |
| Reposição do goleiro | `BP_KicksAthlete` | `GoalkeeperComponent` → *Kicks / Goalkeeper / Distribution* | `bDistributeAfterHolding`, `DistributionSpeedCmPerSec`, `DistributionLoftZ` |
| Física da bola | `BP_KicksBall` | *Kicks / Ball / Physics* | `MagnusCoefficient`, `GrassRollingDeceleration`, `AirDragCoefficient` |
| HUD | `BP_KicksTrainingGameMode` → `HUD Class` (ou um BP filho de `AKicksHUD`) | *Kicks / HUD* | `HUDScale`, `bShowControlsHint`, tempos de exibição |
| Sons | `BP_KicksAthlete` / `BP_KicksBall` / HUD | *Kicks / … / Audio* | trocar qualquer `S_Kicks*` por um som próprio |
| Animações de ação | `BP_KicksAthlete` | *Kicks / Athlete / Animation* | `ShotMontage`, `PassMontage`, `TackleMontage`, `SkillMoveMontage`, `GoalkeeperSaveMontage` |

## Rotina sugerida de ajuste

1. Ligue `kicks.Debug 1` no console para ver velocidade da bola, estado do chute e do goleiro.
2. Mude **um** valor por vez e jogue de 2 a 3 minutos no `L_KicksTraining`.
3. Anote no PR ou na issue o valor antigo, o novo e o que mudou na sensação.
4. Os logs `LogKicks` (chute, gol, defesa, trave, reposição) ficam em `Saved/Logs/Kicks.log` para comparar sessões.
