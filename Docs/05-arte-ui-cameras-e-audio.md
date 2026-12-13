# 05 — Direção de Arte, Câmeras, HUD e Áudio

## 1. Identidade Visual e Paleta de Cores

> **Brand Guide Interativo Oficial (v2.0):** [`Docs/Brand/kicks-brand-guide.html`](./Brand/kicks-brand-guide.html)  
> **Implementação C++ (`UMG` / `Slate`):** `UKicksBrandTheme` (`Source/Kicks/UI/KicksBrandTheme.h`)

Estilo **semi-realista estilizado** (inspiração em GOALS), equilibrando personalidade esportiva moderna com máxima clareza competitiva e performance estável em PC e consoles.

### Paleta Oficial da Marca e UI (Brand Guide v2.0)

| Cor | Hexadecimal | Uso Principal |
| :--- | :---: | :--- |
| **Roxo Elétrico** | `#7C3AED` | Cor primária de marca, formas grandes, destaques de menus e Kicks Pro |
| **Verde Neon** | `#BFFF00` | O corte: ações principais (CTA), feedback de Timing perfeito, cronômetro e atleta ativo |
| **Preto Carbono** | `#101014` | Fundos de interface (`#1C1C23` / `#2A2A33` em cartões), painéis de HUD e contraste elevado |
| **Branco** | `#FFFFFF` | Tipografia principal, fundo editorial/redes, ícones e equipe da casa no radar |
| **Lilás / Rosa (Apoio & Radar)** | `#C4B5FD` / `#FF5C8A` | Cartão do marcador adversário (`#C4B5FD`) e pontos do visitante no radar (`#FF5C8A`) |

- **Tipografia Oficial (OFL):** **Figtree** (marca, menus e redes) e **Barlow Condensed** (HUD em partida com dígitos tabulares).
- **Logo:** Tipografia inclinada (`12°`) com chanfros a `45°` e a perna do **K** cortada em destaque (o gesto do drible).
- **Equilíbrio UI vs. Campo:** A identidade neon/elétrica domina menus, marca, placares e feedbacks de UI, enquanto **gramados, iluminação e estádios** mantêm visual limpo, natural e de alto contraste para que bola, linhas e jogadores sejam lidos instantaneamente a 60+ FPS.

---

## 2. Sistema de Câmeras

### Câmera Padrão (Fase 1 — 11v11)
- **Competitiva Ampla (Co-op / Tática):** Visão ampla do gramado que permite ler linhas de passe, cobertura defensiva e corridas sem bola.
- **Personalização:** Controles independentes de **altura**, **zoom**, **ângulo** e **velocidade de acompanhamento**.

### Câmeras Adicionais
- **Dinâmica / Transmissão:** Opções alternativas para preferência pessoal e para o Modo Espectador (*Broadcast*).
- **Câmera Pro / Terceira Pessoa (Preparada para Fase 2 — Kicks Clubs):** Posicionada atrás do atleta controlado, com foco em imersão individual e leitura de espaço em primeira linha (com opção de alternar foco entre bola e posição).

---

## 3. HUD em Partida (Minimalista e Configurável)

Princípio: **informação essencial sem poluição visual**.

- **Placar Compacto (Canto Superior):** Escudos/siglas, placar, cronômetro e indicação discreta de acréscimos/cartões.
- **Radar Tático (Inferior Central):** Mapa de alto contraste com cores bem separadas entre equipes e destaque para a bola.
- **Indicadores sobre o Atleta (Diegéticos/Leves):**
  - Cursor do jogador controlado + indicador sutil do próximo defensor na troca (`L1`/`LB`).
  - Barra de força de passe/chute e **feedback visual instantâneo do Timing** (verde neon `#BFFF00` para chute perfeito).
  - Indicador compacto de **Stamina** (barra de sprint + marcação do teto máximo atual).
- **Configurabilidade:** Jogadores podem ativar/desativar nomes, barra de timing, radar e tamanho dos elementos nas configurações competitivas.

---

## 4. Direção de Áudio

O áudio no KICKS tem duas funções: **feedback mecânico imediato** e **atmosfera competitiva**.

1. **Feedback de Gameplay (Prioridade Máxima):**
   - Impacto nítido e diferenciado para passe curto, lançamento, chute forte, **chute com Timing perfeito**, defesa do goleiro, choque na trave e apito da arbitragem.
   - Som de contato físico/desarme claro para validar leitura de jogo.
2. **Atmosfera de Estádio:**
   - Torcida reativa dinâmica que responde a lances de perigo, defesas difíceis, gols, cartões e minutos finais.
3. **Menus e Identidade Sonora:**
   - Trilha moderna esportiva/eletrônica de energia competitiva nos menus e pré-jogo.
4. **Narração:**
   - **Fora do escopo do protótipo e MVP** (prioridade total em som de campo e feedback mecânico); prevista como camada opcional futura em fases avançadas.
