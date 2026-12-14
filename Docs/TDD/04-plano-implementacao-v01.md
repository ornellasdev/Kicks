# 04 — Plano de Implementação da `v0.1`

## 1. Objetivo da `v0.1`

Entregar o **primeiro executável jogável em Unreal Engine 5.9.0 Preview 2** focado em uma única coisa feita com excelência: **sensação de movimentação responsiva de um atleta em um campo oficial, observado pela câmera competitiva ampla**, com a arquitetura C++ já limpa e pronta para a `v0.2` (física da bola).

---

## 2. Escopo Fechado da `v0.1`

### Inclui na `v0.1`
1. Projeto UE5 C++ (`Kicks.uproject`) com módulo principal `Source/Kicks/` organizado conforme o GDD.
2. Mapa de teste `L_Kicks_Arena_v01` com campo nas dimensões oficiais (`105m × 68m`), marcações limpas, traves e colisões básicas.
3. Classes C++ base criadas e compilando sem warnings:
   - `AKicksGameMode` e `AKicksGameState`
   - `AKicksTeamPlayerController` (já preparado para trocar de atleta)
   - `AKicksAthleteCharacter`
   - `UKicksMovementComponent` (andar, trotar, corrida `R2/RT`, aceleração, desaceleração e giro responsivo)
   - `UKicksStaminaComponent` (barra dupla funcional: sprint instantâneo + decaimento de teto)
   - `UKicksAttributeComponent` (struct `FKicksAthleteStats` e `UKicksBalanceConfig` DataAsset)
   - `AKicksCameraRig` (câmera competitiva ampla com altura/zoom configuráveis via DataAsset)
4. **Enhanced Input** configurado para controle PlayStation/Xbox e Teclado/Mouse de debug (`IMC_Kicks_Global` com `IA_Move` e `IA_Sprint`).
5. **HUD de Debug Mínimo (UMG):** exibe velocidade atual (m/s), barra de stamina dupla e ângulo/zoom da câmera para calibragem de *game feel*.

### Fica para a `v0.2` (Não entra na `v0.1`)
- Física da bola (`AKicksBall`), condução e primeiro toque.
- Passes, finalizações, Timing, dribles `RS`, defesa e goleiro.
- IA de companheiros e multiplayer online.

---

## 3. Ordem Recomendada de Execução na `v0.1`

| Passo | Tarefa | Saída Esperada |
| :---: | :--- | :--- |
| **1** | Inicializar repositório Git + `.gitignore` UE5 + Git LFS (`.gitattributes`) | Repositório limpo pronto para assets binários |
| **2** | Criar projeto UE5 C++ vazio (`Kicks`) e estrutura de subpastas em `Source/Kicks/` | Projeto abrindo e compilando no IDE + Unreal Editor |
| **3** | Implementar `UKicksAttributeComponent` e `UKicksStaminaComponent` | Dados de atributos e stamina dupla testáveis |
| **4** | Implementar `AKicksAthleteCharacter` + `UKicksMovementComponent` | Atleta se movendo com aceleração/curva fluida no controle |
| **5** | Configurar `AKicksTeamPlayerController` + Enhanced Input (`IA_Move`, `IA_Sprint`) | Suporte imediato a controle Xbox/PS5 |
| **6** | Implementar `AKicksCameraRig` + mapa `L_Kicks_Arena_v01` (campo oficial) | Visão competitiva limpa com altura/zoom ajustáveis |
| **7** | Criar HUD mínimo de calibragem + validar critérios de conclusão | Build `v0.1` testada e tagueada no Git |

---

## 4. Critérios Objetivos de Conclusão (*Definition of Done* — `v0.1`)

- [ ] Projeto compila em modo `Development Editor` sem erros nem warnings críticos.
- [ ] Atleta responde instantaneamente ao `LS` e ao `R2/RT` no controle, com diferença perceptível entre trote, sprint e mudança brusca de direção.
- [ ] Barra de stamina instantânea drena ao correr e regenera ao desacelerar; teto máximo cai gradualmente com uso contínuo.
- [ ] Câmera competitiva acompanha o atleta suavemente dentro dos limites do campo sem cortes bruscos.
- [ ] Tudo está estruturado em C++ limpo com separação `Controller` vs. `Athlete`, pronto para receber `AKicksBall` na `v0.2`.
