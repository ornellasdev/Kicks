# 02 — Componentes de Gameplay e Física da Bola (`v0.1–v0.5`)

## 1. Composição de `AKicksAthleteCharacter`

Em vez de uma classe monolítica de milhares de linhas, o atleta herda de `ACharacter` e compõe responsabilidades em `UActorComponent` dedicados:

```text
AKicksAthleteCharacter (ACharacter)
├── UKicksMovementComponent       (subclasse de UCharacterMovementComponent)
├── UKicksAttributeComponent      (6 pilares + 18 subatributos + GK + PlayStyles)
├── UKicksStaminaComponent        (Stamina instantânea + fadiga acumulada)
├── UKicksBallControlComponent    (Primeiro toque estável, condução LS, proteção L2)
├── UKicksPassingComponent        (Semi-assistido: curto, profundidade, cruzamento)
├── UKicksShootingComponent       (Força, postura, colocado, cavadinha, Timing 3 zonas)
├── UKicksDribblingComponent      (12 skill moves RS, anti-spam e cancelamento)
├── UKicksDefendingComponent      (Contenção L2, desarme em pé, carrinho manual)
└── UKicksGoalkeeperComponent     (Ativo apenas em GK: IA forte, R3+RS, saída △/Y)
```

---

## 2. Especificação dos Componentes Core

### `UKicksMovementComponent` (`Source/Kicks/Movement/`)
- Customiza `UCharacterMovementComponent` para entregar o *game feel* híbrido (responsivo + inércia legível):
  - Curvas separadas de aceleração, desaceleração e velocidade de rotação (com bola vs. sem bola).
  - Multiplicadores vindos de `UKicksAttributeComponent` (Aceleração, Velocidade Final, Agilidade) e `UKicksStaminaComponent`.
  - Suporte nativo a **Contenção (`Jockey`)** com orientação corporal voltada à bola/atacante.

### `UKicksAttributeComponent` (`Source/Kicks/Characters/`)
- Armazena `FKicksAthleteStats` (18 subatributos de linha + 6 de goleiro na escala `40–99`, altura, peso, pé dominante, pé fraco `1–5` e até 2 `EKicksPlayStyle`).
- Expõe getters normalizados (`0.0f – 1.0f`) usados por todos os demais componentes, garantindo que o balanceamento fique centralizado em `DataAssets` (`UKicksBalanceConfig`).

### `UKicksStaminaComponent` (`Source/Kicks/Movement/`)
- Mantém dois valores float (`0.0f – 100.0f`):
  - `CurrentSprintStamina` (barra instantânea que regenera ao caminhar/trotar).
  - `MaxEnergyCap` (teto máximo que decai progressivamente com o desgaste acumulado).
- `CurrentSprintStamina` é sempre limitado a `MaxEnergyCap`.
- Ações custosas (`Sprint`, `SkillMove`, `Pressão Pós-Perda`, `SlideTackle`) chamam `ConsumeStamina(InstantCost, FatigueCost)`.

### `UKicksBallControlComponent` (`Source/Kicks/Ball/`)
- Gerencia o **domínio estável mesmo em Sprint** (decisão do GDD):
  - Ao interceptar/receber a bola em velocidade, calcula o vetor de amortecimento alinhado ao `LS` do jogador, mantendo a bola em distância curta e jogável.
  - Em condução, aplica micro-impulsos periódicos à `AKicksBall` sincronizados à passada do atleta (a bola continua sendo um corpo físico independente, nunca *attached* ao osso do pé).
  - Em proteção (`L2/LT`), interpõe o tronco entre a bola e o marcador mais próximo usando o atributo **Força Corporal**.

### `UKicksPassingComponent` (`Source/Kicks/Passing/`)
- Implementa o passe **semi-assistido**:
  1. Lê a direção do `LS` e a barra de força (`0.0 – 1.0`).
  2. Busca companheiros dentro de um cone estreito de assistência (ex.: ±12° configurável via `UKicksBalanceConfig`).
  3. Calcula velocidade inicial, elevação e erro angular baseados em **postura corporal**, **pé fraco** e atributos de **Passe**.
  4. Aplica impulso + *spin* na `AKicksBall`.

### `UKicksShootingComponent` (`Source/Kicks/Shooting/`)
- Máquina de estados simples: `Idle → Charging → WindUp → TimingWindow → Executed / Canceled`.
- **Janela de Timing (3 Zonas):**
  - Ao soltar `○/B`, inicia o `WindUp` até o frame de impacto.
  - Se o jogador apertar `○/B` uma segunda vez antes do impacto, avalia o delta de tempo até o impacto:
    - `<= ±50ms` (janela total ~100ms): **`EKicksTimingResult::GreenPerfect`** (bônus de precisão, força e curva + feedback `#BFFF00`).
    - `±50ms a ±110ms`: **`EKicksTimingResult::YellowOk`** (neutro/leve ganho).
    - Fora da janela: **`EKicksTimingResult::RedMistimed`** (penalidade alta de dispersão).
  - Se não houver segundo toque: **`EKicksTimingResult::None`** (chute padrão seguro).
- Cancelável durante `Charging` / início do `WindUp` via `L2+R2` ou comando de finta de chute.

### `UKicksDribblingComponent` (`Source/Kicks/Dribbling/`)
- Interpreta padrões direcionais do `RS` em coordenadas locais do atleta (frente/trás/esquerda/direita relativas ao `ForwardVector`).
- Consulta uma tabela `UDataTable` com os **12 skill moves da v1.0** (input, requisito mínimo de `DRI`, custo de stamina, janela de cancelamento e perfil de impulso na bola).
- Controla contador de encadeamento nos últimos 3 segundos para aplicar a **penalidade anti-spam** (aumento gradual da distância da bola ao pé a partir do 3º movimento consecutivo).

### `UKicksDefendingComponent` (`Source/Kicks/Defending/`)
- **100% manual:** executa `StandTackle` (`○/B`) e `SlideTackle` (`□/X`) na direção do `LS` / orientação atual.
- Calcula colisão física entre o volume do bote, a `AKicksBall` e o portador (distinguindo toque limpo na bola de falta).
- Aplica janela de recuperação real após bote errado, premiando o timing defensivo.

### `UKicksGoalkeeperComponent` (`Source/Kicks/Goalkeeper/`)
- **Modo IA Forte (padrão):** Calcula a bissetriz entre a bola e as traves, acompanha a trajetória prevista da bola (incluindo curva Magnus) e dispara mergulhos com tempo de reação baseado em **Reflexos** e **Posicionamento**.
- **Controle Manual (`R3 + RS`):** Aplica deslocamento lateral/profundidade controlado pelo jogador humano, sobrepondo o posicionamento automático enquanto ativo.
- **Saída Manual (`△/Y`):** Comanda interceptação agressiva em linha reta até a bola/atacante; soltar o botão retorna imediatamente ao posicionamento de gol.

---

## 3. Física Independente da Bola (`AKicksBall`)

Localização: `Source/Kicks/Ball/KicksBall.h/.cpp`

- **Componentes:** `USphereComponent` (colisão física Chaos, raio `11.0f` cm) + `UStaticMeshComponent` (visual).
- **Simulação em `Tick` (Fixed / Substepped Physics):**
  - **Efeito Magnus:** Quando a bola está no ar com velocidade linear $\vec{v}$ e velocidade angular $\vec{\omega}$, aplica força lateral proporcional a $\vec{\omega} \times \vec{v}$ (curva realista e legível em chutes colocados e cruzamentos).
  - **Atrito de Rolamento Controlado:** Amortecimento linear/angular calibrado por `UKicksBallPhysicsConfig` (DataAsset) para desaceleração consistente na grama.
- **Estado de Posse (`LastTouchAthlete`, `CurrentControllerAthlete`):** Apenas referência lógica para regras (impedimento, lateral, gol, troca de contexto de input) — **nunca** trava a física da bola ao jogador.
