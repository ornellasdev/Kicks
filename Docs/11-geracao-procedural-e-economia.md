# 11 — Geração Procedural de Atletas, Economia e Cosméticos

## 1. Geração Procedural de Atletas

Cada atleta gerado no KICKS possui identidade única garantida no **Cartório Global (Supabase PostgreSQL)** via **Azure Functions** e vinculada ao inventário do jogador no **Azure PlayFab**:

- **Identidade Visual & Biográfica:** Nome, nacionalidade, aparência estilizada (rosto, cabelo, biótipo), altura, peso e pé preferido.
- **Unicidade Global Atômica:** Ao contratar/gerar um atleta, a Azure Function calcula o hash único de DNA/aparência/nome (`dna_hash`) e tenta inserir no PostgreSQL (coluna com restrição `UNIQUE`). Se dois jogadores gerarem a mesma combinação no mesmo milissegundo, o Postgres bloqueia o segundo e gera outra combinação instantaneamente; após gravado com o `PlayFabId` do dono, a função entrega a instância ao inventário no PlayFab.
- **Perfil Técnico Base:** Posição primária, posições secundárias compatíveis, Pé Fraco (1★–5★), atributos iniciais na escala 40–99 e afinidade de arquétipo/PlayStyles.
- **Progressão até o Cap:** Todo atleta evolui jogando até o **Cap Competitivo** definido em [07-atributos-arquetipos-e-playstyles.md](./07-atributos-arquetipos-e-playstyles.md).

---

## 2. Fontes de Aquisição de Atletas e Itens

A economia do KICKS evolui conforme novos modos são lançados, combinando múltiplos canais de progressão:

1. **Objetivos e Marcos de Ranked:** Recompensas diretas por vitórias, metas semanais, subida de divisão e participação em modos (Arena, Ranked, Torneios).
2. **Passe de Temporada:** Packs de atletas/cosméticos distribuídos ao longo das trilhas gratuita e premium.
3. **Mercado entre Jogadores:** Sistema de negociação de atletas procedurais únicos (orquestrado por **Azure Functions** entre o **Supabase PostgreSQL** e a liquidação em `KP` / inventário no **PlayFab Economy v2**), com taxa simbólica de transação para controle inflacionário.
4. **Loja de Packs e Cosméticos:** Oferta rotativa de cosméticos e packs adquiríveis com moeda in-game (`KP`) ou `KC` (*Kicks Coins*).

### Salvaguarda de Integridade Competitiva (Anti-Pay-to-Win)
- Independentemente da origem do atleta (objetivo, mercado ou pack), **nenhum atleta pode ultrapassar o Cap Competitivo de pontos** no *endgame* do Ranked.
- A vantagem de ter mais atletas no elenco é **variedade tática, profundidade de banco e estética/coleção**, nunca superioridade numérica inalcançável por quem joga gratuitamente.

---

## 3. Economia Dupla de Moedas

| Moeda | Sigla | Como Obter | Onde Usar |
| :--- | :---: | :--- | :--- |
| **Kicks Points** | `KP` | 100% jogando (partidas, objetivos, marcos de Ranked, Passe gratuito, vendas no Mercado) | Mercado entre jogadores, packs padrão, respec de build, cosméticos base |
| **Kicks Coins** | `KC` | Compra direta + retorno parcial/total no Passe de Temporada Premium | Passe de Temporada Premium, cosméticos exclusivos, packs temáticos da loja, respec opcional |

---

## 4. Passe de Temporada (Bimestral — 50 Níveis)

- **Duração:** **2 meses (bimestral)** — 6 temporadas por ano, mantendo cadência constante de conteúdo e novidades.
- **Progressão:** 50 níveis avançados por XP de partida e desafios semanais/sazonais.
- **Trilha Gratuita:** `KP`, packs de objetivos, bandeiras, títulos, emblemas e cosméticos base.
- **Trilha Premium (`KC`):** Uniformes sazonais exclusivos, chuteiras, luvas, comemorações, temas de estádio/bola, packs sazonais e **retorno de `KC`** ao completar os níveis finais.
