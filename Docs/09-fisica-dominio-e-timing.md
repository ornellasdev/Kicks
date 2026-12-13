# 09 — Física da Bola, Primeiro Toque e Timing de Finalização

## 1. Física Independente da Bola (Realismo Competitivo Balanceado)

A bola é um ator físico independente no servidor dedicado, sem vínculo magnético ao pé do atleta.

### Parâmetros Físicos Base (Referência para UE5)
- **Massa e Dimensão:** Bola padrão FIFA (diâmetro ~22 cm, massa ~0,43 kg), com escala de gravidade e impulso calibrados para leitura clara na câmera competitiva.
- **Atrito e Rolamento:** Desaceleração consistente e previsível na grama (sem variação aleatória de clima que introduza RNG no Ranked).
- **Quique (*Restitution*):** Coeficiente estável para permitir leitura confiável de tempo de bola em lançamentos e voleios.
- **Efeito Magnus (Curva / *Spin*):**
  - Chutes colocados (`R1 + ○` / `RB + B`), cruzamentos e faltas aplicam velocidade angular real à bola, gerando curva aerodinâmica legível no ar.
  - O atributo **Visão/Curva** e o PlayStyle *Chute Colocado* ampliam a intensidade controlada do *spin*.
- **Colisões:** Detecção precisa contra corpo/pernas dos atletas, luvas do goleiro, traves (com som metálico distinto) e redes físicas reativas.

---

## 2. Primeiro Toque (Domínio Estável e Fluido)

Prioridade de design: **velocidade, responsividade e previsibilidade**, evitando frustração por "bola espirrando" aleatoriamente.

- **Domínio em Sprint (`R2`/`RT`):** O primeiro toque permanece **estável e controlável mesmo com o botão de corrida pressionado**, permitindo que jogadas em velocidade fluam naturalmente.
- **Domínio Direcional (`LS`):** Inclinar o `LS` no momento da recepção projeta o primeiro toque suavemente na direção desejada para já sair girando ou acelerando no espaço.
- **Papel do Atributo *Controle de Bola*:** Influencia quão rápido o atleta consegue encadear a próxima ação (passe de primeira, corte ou chute) após receber passes muito fortes ou bolas aéreas.
- **Amortecimento Tático (`L2`/`LT`):** Opcional para matar a bola junto ao corpo e já entrar em postura de proteção contra marcador colado nas costas.

---

## 3. Sistema de Timing na Finalização (3 Zonas)

O **Timing** é uma mecânica opcional de segundo toque no botão de chute (`○` / `B`) no momento exato do impacto do pé com a bola, recompensando domínio mecânico sem ser obrigatório para iniciantes.

| Zona | Janela de Execução | Feedback Visual / Sonoro | Efeito na Finalização |
| :--- | :---: | :--- | :--- |
| **Verde Neon (Perfeito)** | **~80–120 ms** centrados no impacto | Flash `#BFFF00` + som seco de impacto potente | Redução de dispersão, bônus de velocidade da bola e curva extra |
| **Amarelo (Regular)** | Margem adjacente (~60 ms antes/depois) | Flash amarelo discreto | Chute neutro ou leve ganho de consistência |
| **Vermelho (Erro)** | Muito cedo ou muito tarde fora da janela | Flash vermelho + som abafado | Penalidade alta de precisão/potência (chute mascado ou para fora) |
| **Sem 2º Toque (Padrão)** | Jogador não aperta novamente | Sem flash de timing | Chute normal guiado por direção, força, postura e atributos |

### Regras Competitivas do Timing
- **Compensação de Latência:** A leitura da janela de Timing é validada com compensação determinística de *input timestamp* para manter a sensação consistente no online.
- **Interação com Goleiros:** Como os goleiros no KICKS são fortes e defendem boa parte das finalizações comuns, dominar o **Timing Verde Neon** (aliado a boa postura e leitura da movimentação `R3+RS` do goleiro adversário) é o principal diferencial para marcar gols consistentes no alto nível.
