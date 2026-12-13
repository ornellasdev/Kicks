# 03 — Regras de Partida, Stamina, Táticas e IA

## 1. Formato e Duração das Partidas (11v11)

| Parâmetro | Definição Oficial (Ranked / Competitivo) |
| :--- | :--- |
| **Tempo regulamentar** | 2 tempos de **5 minutos** (10 min de bola rolando + acréscimos; ~12–14 min reais) |
| **Desempate (Torneios / Mata-mata)** | Prorrogação (2 tempos de 1m30s) + Disputa de Pênaltis |
| **Desempate (Ranked padrão)** | Empate válido na tabela/MMR (ajustado pela diferença de Elo) |
| **Substituições** | Até 5 substituições em 3 janelas de parada (mais intervalo), com opção de substituição rápida sem pausar |
| **Pausas** | Limite de 3 pausas curtas por jogador (30s cada), efetivadas apenas com a bola fora de jogo |

---

## 2. Sistema Duplo de Stamina (Gestão de Energia)

Para evitar pressão constante irreal e premiar ritmo tático e substituições, cada atleta possui duas camadas de energia:

1. **Stamina Instantânea (Barra de Sprint):**
   - Consumida ao correr (`R2`/`RT`), pressionar continuamente ou executar múltiplas arrancadas seguidas.
   - Regenera rapidamente quando o atleta trota ou caminha.
   - Quando zera, o atleta perde velocidade máxima e precisão nos comandos até recuperar fôlego.
2. **Fadiga Acumulada (Teto Máximo de Energia):**
   - Ao longo da partida, o teto máximo da barra de sprint cai proporcionalmente ao desgaste do atleta.
   - Nos minutos finais, atletas desgastados perdem explosão e consistência técnica, tornando **gestão de ritmo** e **substituições estratégicas** decisivas no competitivo.

---

## 3. Sistema Tático e Controle da IA dos Companheiros

### Pré-Jogo e Plano Tático
- Seleção de **formação** (ex.: 4-3-3, 4-4-2, 4-2-3-1, 3-5-2, 4-1-4-1).
- Ajuste de parâmetros essenciais do plano de jogo:
  - **Altura da linha defensiva** (Baixa / Média / Alta).
  - **Intensidade de pressão** (Equilibrada / Pressão pós-perda / Bloco compacto).
  - **Estilo ofensivo** (Posse / Transição rápida / Equilibrado).
- Possibilidade de salvar **3 planos táticos** (Defensivo, Equilibrado, Ofensivo) para alternância instantânea durante a partida.

### Controle em Tempo Real (`D-Pad` e Gatilhos)
- **D-Pad:** Alterna rapidamente o plano tático ativo e ativa gatilhos situacionais (ex.: linha de impedimento, pressionar saída de bola, avançar laterais).
- **Chamadas Manuais de IA:**
  - `L1` / `LB` (olhando para um companheiro): ordena **desmarque em profundidade**.
  - `R1` / `RB` (olhando para um companheiro): chama o companheiro para **aproximação e apoio curto**.

---

## 4. Comportamento da Inteligência Artificial (IA)

A IA dos companheiros (na Fase 1 e para vagas vazias no Kicks Clubs) segue três diretrizes:
1. **Previsibilidade Posicional:** Atletas mantêm estrutura tática coerente com a formação, oferecendo linhas de passe lógicas e cobertura defensiva sem "quebrar" o posicionamento aleatoriamente.
2. **Não-Interferência no Mérito Defensivo:** A IA fecha espaços e acompanha marcações, mas **não realiza desarmes automáticos opressivos** no portador da bola — a responsabilidade de roubar a bola é do jogador humano.
3. **Leitura de Transição:** Ao recuperar ou perder a posse, a equipe muda de estado (ataque ↔ defesa) respeitando o plano tático e o nível de stamina dos atletas.

---

## 5. Arbitragem e Bolas Paradas

- **Regras Oficiais Completas:** Impedimento, faltas (com lei da vantagem), cartões amarelos e vermelhos, escanteios, tiros de meta, laterais, faltas diretas/indiretas e pênaltis.
- **Foco em Ritmo Competitivo:**
  - Transições rápidas em laterais, tiros de meta e faltas no meio-campo (sem cutscenes longas obrigatórias).
  - Cobranças de falta direta, escanteio e pênalti com interface limpa e cronômetro de cobrança para impedir antijogo.
  - Consistência rigorosa nos critérios de colisão para que faltas e impedimentos sejam justos e transparentes.
