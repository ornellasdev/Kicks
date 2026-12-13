# 10 — Táticas, Formações e Comportamento da IA

## 1. Catálogo de Formações da v1.0 (8 Formações Balanceadas)

Para preservar a integridade tática e impedir distorções artificiais (como posicionar 5 zagueiros colados na pequena área), a v1.0 oferece **8 formações clássicas bem definidas**, cada uma com funções claras por setor:

| Formação | Perfil Tático Principal |
| :--- | :--- |
| **4-3-3** | Equilíbrio entre amplitude ofensiva, pressão alta e triangulações no meio |
| **4-4-2** | Duas linhas defensivas sólidas e dupla de ataque para transições rápidas |
| **4-2-3-1** | Proteção com dois volantes e meia armador central (CAM) criativo |
| **4-1-2-1-2 (Losango)** | Domínio pelo centro do campo e tabelas curtas em velocidade |
| **3-5-2** | Superioridade numérica no meio-campo com alas cobrindo os corredores |
| **3-4-3** | Pressão ofensiva agressiva e amplitude constante |
| **5-3-2** | Bloco defensivo compacto com contra-ataque vertical |
| **4-1-4-1** | Controle de posse e proteção sólida à frente da zaga |

---

## 2. Planos Táticos Pré-Jogo

Cada equipe pode configurar **3 planos táticos** acessíveis instantaneamente na partida:
- **Defensivo**
- **Equilibrado** *(padrão inicial)*
- **Ofensivo**

Cada plano define:
1. **Formação ativa** (permite trocar de formação sem pausar o jogo).
2. **Altura da Linha Defensiva:** Baixa / Média / Alta.
3. **Intensidade de Pressão:** Contenção / Equilibrada / Pressão Pós-Perda (drena mais stamina).
4. **Estilo Ofensivo:** Posse / Equilibrado / Transição Rápida.

---

## 3. Atalhos Táticos em Tempo Real (`D-Pad`)

| Input (`D-Pad`) | Função em Campo |
| :---: | :--- |
| `←` / `→` | Alterna instantaneamente entre os 3 Planos Táticos (**Defensivo ↔ Equilibrado ↔ Ofensivo**) |
| `↑` *(Menu Ofensivo)* | Abre 4 gatilhos rápidos: **Avançar Laterais**, **Infiltração na Área**, **Abrir Pontas**, **Encher a Área** |
| `↓` *(Menu Defensivo)* | Abre 4 gatilhos rápidos: **Linha de Impedimento**, **Pressão Pós-Perda**, **Bloco Compacto**, **Recuar Linha** |

---

## 4. Diretrizes de IA dos Companheiros (IA Disciplinada)

A IA dos 10 atletas sem cursor (Fase 1) e das vagas não humanas (Fase 2 — Kicks Clubs) segue uma máquina de estados previsível e cooperativa:

1. **Triângulos de Passe no Ataque:** Companheiros próximos ao portador ajustam o posicionamento para abrir pelo menos duas linhas de passe limpas (uma de apoio curto e uma de progressão).
2. **Obediência Rigorosa aos Comandos Manuais:**
   - `L1` / `LB`: o companheiro mirado inicia imediatamente corrida de ruptura nas costas da defesa.
   - `R1` / `RB`: o companheiro mirado encurta distância para receber passe no pé.
3. **Cobertura Defensiva Automática:** Quando o jogador humano puxa manualmente um zagueiro ou volante para dar o bote, os defensores adjacentes fecham o corredor deixado aberto para manter a compactação do bloco.
4. **Defesa sem Roubo Automático:** A IA acompanha corridas e fecha ângulos de passe, mas **não dá botes automáticos opressivos** — a interceptação ativa e o desarme continuam dependendo do mérito do jogador humano.
5. **Consciência de Stamina:** Atletas com fadiga acumulada alta reduzem corridas espontâneas sem bola para preservar fôlego, reforçando o valor das substituições.
