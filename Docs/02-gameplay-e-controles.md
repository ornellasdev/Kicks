# 02 — Gameplay Core e Controles

## 1. Pilares da Gameplay

| Mecânica | Proposta de Design |
| :--- | :--- |
| **Movimentação** | Responsiva, fluida e com leitura clara de aceleração, desaceleração e mudança de direção |
| **Física da Bola** | Totalmente independente do jogador; trajetória influenciada por velocidade, spin, gramado e contato |
| **Domínio de Bola** | Primeiro toque varia conforme velocidade da bola, postura corporal, direção do analógico e atributo de controle |
| **Passes** | Semi-assistido no competitivo: direção manual com leve correção de alvo; força e postura 100% manuais |
| **Finalização** | Direção + barra de força + postura corporal + bônus opcional de **Timing** (chute perfeito) |
| **Dribles** | Drible fluido no `LS` (micro-toques e corpo) + *skill moves* objetivos e funcionais no `RS` |
| **Defesa** | 100% manual — contenção, leitura de linha de passe e timing de bote/desarme |
| **Goleiros** | IA consistente e forte (defende boa parte das bolas defensáveis) + controle manual de movimentação (`R3 + RS`) e saída (`△ / Y`) |
| **Cancelamento** | Possibilidade de cancelar animações selecionadas (ex.: finta de chute/passe, cancelamento de corrida/bote) para elevar o teto mecânico |

---

## 2. Padrão de Assistência no Competitivo

Para equilibrar acessibilidade inicial com alto teto de habilidade no Ranked e na Pro League:

- **Passes curtos, enfiadas e cruzamentos:** **Semi-assistido** — o jogo respeita a direção escolhida pelo jogador com uma janela curta de correção para o companheiro alinhado, enquanto a **força** e o **alinhamento corporal** definem velocidade, precisão e risco de interceptação.
- **Finalizações:** **Semi-assistido** com dependência direta de direção do analógico, barra de força, pé dominante e equilíbrio corporal.
- **Defesa e troca de cursor:** **Manual** — o jogo não faz desarmes automáticos nem correções magnéticas que tirem o mérito do defensor.

---

## 3. Mecânica de Finalização (com Timing Opcional)

A qualidade de um chute é calculada por quatro fatores:
1. **Direção (`LS`):** Define o alvo no gol dentro da margem de erro do atleta.
2. **Barra de Força:** Define potência e elevação da bola.
3. **Postura Corporal & Pé Dominante:** Chutar desequilibrado, de costas ou com a perna fraca aumenta a dispersão.
4. **Bônus de Timing (Opcional — Alto Risco / Alta Recompensa):**
   - Pressionar novamente o botão de chute no instante exato do contato com a bola dispara um **Chute Perfeito** (mais precisão, velocidade e curva).
   - Errar o timing (muito cedo ou muito tarde) penaliza a precisão do chute.
   - Jogadores podem optar por não usar o segundo toque para chutes seguros e consistentes.

Tipos de finalização:
- **Chute padrão:** `○` / `B`
- **Chute colocado (curva/precisão):** `R1 + ○` / `RB + B`
- **Cavadinha:** `L1 + ○` / `LB + B`

---

## 4. Sistema de Dribles

O drible é dividido em duas camadas complementares:
- **Camada 1 — Drible Físico / Micro-toques (`LS` + modificadores):** Mudanças rápidas de direção, condução curta com proteção de bola (`L2` / `LT`) e explosão com corrida (`R2` / `RT`). É o núcleo do 1v1.
- **Camada 2 — Skill Moves Funcionais (`RS`):** Catálogo enxuto e objetivo de fintas (pedaladas, corte seco, elástico, giro, puxada lateral), cada uma com propósito tático claro, tempo de execução legível e contra-jogo defensivo justo.

---

## 5. Defesa Manual e Goleiros

### Defesa 100% Manual
- **Contenção (`L2` / `LT`):** Posiciona o defensor em base baixa para acompanhar o atacante e fechar linhas de passe/chute, sem travamento magnético.
- **Desarme em pé (`○` / `B`):** Exige timing preciso; errar o bote gera janela de recuperação punível pelo atacante.
- **Carrinho (`□` / `X`):** Alto alcance e alto risco; excelente para bloqueios de emergência, mas sujeito a falta e cartões se mal cronometrado.
- **Troca de jogador:** `L1` / `LB` (mais próximo da bola) e `RS` direcional (troca precisa para qualquer companheiro).

### Goleiros (Forte + Controle Tático Manual)
- **IA Consistente:** Goleiros são competentes e defendem a maioria das finalizações defensáveis (chutes de ângulo ruim, sem força ou previsíveis), valorizando a criação de chances claras e o domínio do Timing.
- **Movimentação Manual (`R3 + RS`):** O jogador pode deslocar o goleiro lateralmente ou ajustar o fechamento de ângulo em tempo real (criando jogos mentais em 1v1 e bolas paradas).
- **Saída do Goleiro (`△` / `Y`):** Segurar o botão faz o goleiro avançar em direção à bola/atacante para abafar o chute; soltar interrompe a saída.

---

## 6. Cancelamento de Animações (*Animation Canceling*)

Para garantir sensação competitiva de baixa latência:
- **Finta de chute/passe:** Cancelar uma barra de chute ou cruzamento em andamento para enganar o defensor.
- **Cancelamento de ação (`L2 + R2` / `LT + RT`):** Permite abortar corridas travadas na bola ou ações engatilhadas para reposicionar o atleta manualmente.

---

## 7. Mapeamento Padrão de Controles

### Com Posse de Bola (Ataque)

| Ação | PlayStation | Xbox |
| :--- | :---: | :---: |
| Movimentação / Drible livre | `LS` | `LS` |
| Skill moves (dribles) | `RS` | `RS` |
| Passe curto | `✕` | `A` |
| Passe em profundidade | `△` | `Y` |
| Cruzamento / Lançamento | `□` | `X` |
| Finalização (+ 2º toque para Timing) | `○` | `B` |
| Finalização colocada | `R1 + ○` | `RB + B` |
| Cavadinha | `L1 + ○` | `LB + B` |
| Corrida (Sprint) | `R2` | `RT` |
| Proteção de bola | `L2` | `LT` |
| Chamar corrida de companheiro | `L1` | `LB` |
| Chamar aproximação de companheiro | `R1` | `RB` |
| Cancelamento de ação | `L2 + R2` | `LT + RT` |

### Sem Posse de Bola (Defesa)

| Ação | PlayStation | Xbox |
| :--- | :---: | :---: |
| Movimentação | `LS` | `LS` |
| Troca de jogador (mais próximo) | `L1` | `LB` |
| Troca de jogador (direcional) | `RS` | `RS` |
| Contenção (Jockey) | `L2` | `LT` |
| Corrida (Sprint) | `R2` | `RT` |
| Desarme em pé | `○` | `B` |
| Carrinho | `□` | `X` |
| Saída do goleiro | `△` | `Y` |
| Movimentação manual do goleiro | `R3 + RS` | `R3 + RS` |
| Atalhos táticos em tempo real | `D-Pad` | `D-Pad` |
