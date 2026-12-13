# 04 — Modos de Jogo, Progressão e Ecossistema Esports

## 1. Fases Estratégicas do Produto

| Característica | Fase 1 — Kicks (11v11 1v1) | Fase 2 — Kicks Clubs (v2.0) |
| :--- | :--- | :--- |
| **Formato** | 11v11 | 11v11 |
| **Jogadores humanos** | 1v1 | Até 22 (11 humanos vs 11 humanos) |
| **Controle** | Equipe inteira | Atleta individual |
| **Troca de jogador** | Sim (`L1`/`LB` e `RS`) | Não (foco total no próprio atleta) |
| **IA dos companheiros** | Sim (10 atletas sem cursor) | Apenas para vagas não preenchidas |
| **Competitivo** | Individual (1v1) | Por clubes / equipes |
| **Personalização** | Elenco e identidade do clube | Atleta próprio (build, arquétipo e visual) |
| **Esports** | Circuito Individual (1v1) | Circuito de Equipes (Clubs Pro League) |

---

## 2. Prioridade e Catálogo de Modos de Jogo

### Lançamento Inicial / Early Access (v1.0 → v1.1)
1. **Kicks Training (Treino e Desafios):**
   - Campo livre 1v1 contra goleiro, treino de finalização com Timing, cobranças de falta/pênalti, controle de bola e desafios mecânicos com placar pessoal.
2. **Kicks Arena (Evento Semanal Knockouts — v1.1):**
   - Torneio competitivo de fim de semana (**Sexta 09:00 UTC → Segunda 09:00 UTC**), com tentativa única por semana, progressão anual/semanal por ligas (`Bronze → Prata → Ouro → Elite → PRO ARENA`) e desempate por **Gol de Ouro** ([especificação completa](./13-kicks-arena-knockouts.md)).
3. **Kicks Ranked (1v1 Competitivo):**
   - Modo principal com servidores dedicados, matchmaking por MMR/Elo e classificação global.
4. **Custom Matches (Partidas Privadas):**
   - Lobbies configuráveis para amistosos, treinos fechados e campeonatos comunitários.
5. **Kicks Ultimate (Gestão de Elenco Procedural):**
   - Construção, evolução e especialização do elenco procedural jogando partidas e completando objetivos — 100% livre de Pay-to-Win.

### Expansões Pós-Lançamento
5. **Kicks Clubs (v2.0 — Prioridade Máxima pós-v1.0):**
   - Modo 11v11 onde cada jogador cria, evolui e controla seu próprio atleta em um clube com divisões, ligas e competições entre equipes.
6. **Kicks Street (Expansão Futura):**
   - Partidas rápidas 3v3 e 5v5 em quadras/arenas estilizadas com foco em habilidade individual e ritmo intenso.

---

## 3. Progressão de Atletas e Teto Competitivo Justo (*Cap*)

Para unir a motivação de evoluir um elenco próprio com a justiça absoluta de um jogo de esports:

- **Origem dos Atletas:** Gerados proceduralmente com atributos base, pé preferido e afinidade posicional.
- **Evolução Exclusiva por Gameplay:** Jogar partidas e cumprir metas concede XP de atleta.
- **Arquétipos e Builds:** O jogador distribui pontos de evolução dentro de categorias (Velocidade, Condução/Drible, Passe, Finalização, Defesa, Físico/Stamina, Goleiro), moldando o perfil tático de cada atleta.
- **Teto Competitivo (*Cap*):** Todos os atletas alcançam o mesmo teto máximo de pontos de atributo no *endgame*. Assim, no alto nível do Ranked, a diferença está em **composição tática, sinergia de builds e execução em campo** — nunca em vantagens numéricas desiguais.

---

## 4. Kicks Ranked (Sistema de Classificação)

- **Algoritmo:** MMR/Elo transparente, ajustado pela força relativa dos oponentes.
- **Temporadas:** Ciclos **bimestrais** (2 meses, sincronizados com o Passe de Temporada) com recompensas por maior divisão alcançada e ajuste suave (*soft reset*) no início da temporada seguinte.
- **Escada de Divisões:**
  1. **Bronze** (III → I)
  2. **Prata** (III → I)
  3. **Ouro** (III → I)
  4. **Platina** (III → I)
  5. **Diamante** (III → I)
  6. **Mestre** (III → I)
  7. **Kicks Pro / Top 500** (Ranking global em tempo real com pontuação Elo visível)

---

## 5. Ecossistema Esports (Kicks Pro League & Comunidade)

O KICKS é projetado desde a fundação para suportar transmissões profissionais e competições comunitárias:

- **Lobbies Privados de Torneio:** Configuração de tempo, prorrogação/pênaltis, servidor regional e trava de regras competitivas.
- **Modo Espectador Completo:**
  - Câmera de transmissão (*Broadcast*) dedicada e câmera livre.
  - Placar customizável para overlays de torneio.
  - Estatísticas ao vivo (posse, xG, precisão de passe, desarmes, defesas do goleiro, mapa de calor).
- **Sistema de Replays:** Gravação leve baseada em dados de partida (reprodução de qualquer ângulo e ferramenta de revisão tática para jogadores e treinadores).
- **Torneios In-Game:** Copas diárias e semanais automatizadas com chaveamento integrado e premiação cosmética/títulos.
- **Kicks Pro League:** Circuito oficial ativado **somente após o jogo atingir retorno financeiro sustentável**, apoiado na base pronta de Lobbies, Modo Espectador, Replays e Top Ranked — evoluindo do 1v1 para o formato de equipes com o **Kicks Clubs**.
