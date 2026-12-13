# 07 — Sistema de Atributos, Arquétipos e PlayStyles

## 1. Estrutura de Atributos (6 Pilares + 18 Subatributos)

Todos os atributos numéricos utilizam a escala **40–99**, garantindo leitura imediata e impacto perceptível em campo.

### Atletas de Linha

| Pilar | Subatributos (3 por pilar) | Impacto em Gameplay |
| :--- | :--- | :--- |
| **1. Ritmo (PAC)** | Aceleração, Velocidade Final, Agilidade de Corrida | Explosão nos primeiros metros, velocidade em campo aberto e perda mínima de ritmo em curvas |
| **2. Drible (DRI)** | Controle de Bola, Condução Curta, Equilíbrio/Agilidade | Qualidade do primeiro toque, distância da bola no drible `LS`, velocidade de execução e resistência a desequilíbrio |
| **3. Passe (PAS)** | Passe Curto, Passe Longo/Cruzamento, Visão/Curva | Precisão no passe semi-assistido, velocidade da bola, efeito (*spin*) e qualidade de enfiadas |
| **4. Finalização (SHO)** | Finalização, Força do Chute, Compostura/Chute de Longe | Dispersão do chute, potência, estabilidade sob pressão defensiva e eficácia fora da área |
| **5. Defesa (DEF)** | Desarme em Pé, Carrinho, Interceptação/Leitura | Alcance e limpeza do bote manual, velocidade de recuperação pós-bote e leitura de corte de passe |
| **6. Físico (PHY)** | Stamina, Força Corporal, Impulsão/Jogo Aéreo | Tamanho da barra de sprint/resistência à fadiga, proteção de bola (`L2`/`LT`) e disputas aéreas |

### Bloco Específico de Goleiro (GK)

| Subatributo | Impacto em Gameplay |
| :--- | :--- |
| **Reflexos** | Tempo de reação em finalizações de curta distância e desvios |
| **Posicionamento** | Fechamento natural de ângulo pela IA quando não há deslocamento manual (`R3+RS`) |
| **Salto / Envergadura** | Alcance lateral e vertical em chutes colocados e no ângulo |
| **Manejo / Segurança** | Capacidade de encaixar a bola em vez de dar rebote perigoso |
| **Saída / Velocidade** | Agilidade na saída manual (`△`/`Y`) e no deslocamento lateral (`R3+RS`) |
| **Reposição com os Pés** | Precisão de passes curtos e lançamentos sob pressão |

---

## 2. Cap Competitivo e Distribuição de Pontos

Para garantir **Zero Pay-to-Win** e diversidade real de builds no *endgame*:

- **Orçamento Fixo de Pontos (Cap):** Todos os atletas de linha evoluem jogando até atingir o mesmo teto total de pontos distribuíveis (ex.: **1.260 pontos** somados nos 18 subatributos — média 70 distribuída estrategicamente).
- **Limites por Subatributo:**
  - **Teto padrão:** `95` em qualquer subatributo.
  - **Teto de assinatura do Arquétipo:** até `99` exclusivamente nos **2 ou 3 subatributos-chave** do arquétipo escolhido.
- **Resultado no Balanceamento:** É matematicamente impossível criar um atleta "99 em tudo". Especializar-se em velocidade e finalização exige abrir mão de atributos defensivos ou físicos, criando papéis táticos autênticos.

---

## 3. Arquétipos Base por Setor

| Setor | Exemplos de Arquétipos | Atributos-Chave (Teto até 99) |
| :--- | :--- | :--- |
| **Ataque** | Finalizador Clínico | Finalização, Compostura, Posicionamento/Força do Chute |
| **Ataque** | Ponta Velocista | Aceleração, Velocidade Final, Condução Curta |
| **Meio-Campo** | Armador Maestro | Passe Curto, Visão/Curva, Controle de Bola |
| **Meio-Campo** | Motor Box-to-Box | Stamina, Passe Curto, Interceptação |
| **Defesa** | Zagueiro Caçador | Desarme em Pé, Força Corporal, Impulsão |
| **Defesa** | Lateral Construtor | Velocidade Final, Cruzamento, Stamina |
| **Gol** | Goleiro Paredão | Reflexos, Posicionamento, Manejo |
| **Gol** | Goleiro Líbero | Saída/Velocidade, Reposição com os Pés, Reflexos |

---

## 4. Respec (Reset de Build)

- O jogador pode resetar e redistribuir os pontos de evolução de um atleta fora de partida.
- **Custo:** Disponível mediante **moeda gratuita do jogo** (obtida jogando partidas e completando objetivos) **ou** **KC (Kicks Coins)**.
- **Regra de Integridade:** O respec nunca adiciona pontos extras nem acelera o limite competitivo; é apenas uma ferramenta de adaptação tática sempre acessível sem dinheiro real.

---

## 5. Características Físicas e PlayStyles Balanceados

### Físico e Pé Fraco
- **Altura e Peso:** Impactam diretamente centro de gravidade, agilidade em curvas, alcance de bote, envergadura e disputas físicas/aéreas (atletas mais baixos giram mais rápido; atletas mais altos vencem mais duelos aéreos e de corpo).
- **Pé Fraco (1★ a 5★):** Define a retenção de precisão e força ao passar ou finalizar com a perna não dominante.

### PlayStyles Balanceados
- Cada atleta pode equipar até **2 PlayStyles** (1 principal + 1 secundário), desbloqueados por progressão/arquétipo.
- **Princípio de Design:** PlayStyles oferecem **bônus funcionais claros e legíveis** (ex.: leve melhora na janela de Timing, animação mais limpa de passe de primeira, menor perda de velocidade ao proteger a bola), **sem efeitos "mágicos" ou garantias automáticas** que anulem a defesa manual do oponente.

| Categoria | Exemplos de PlayStyles Balanceados | Efeito Competitivo Controlado |
| :--- | :--- | :--- |
| **Passe** | *Passe de Primeira* | Menor penalidade de precisão em passes sem domínio prévio |
| **Passe** | *Enfiada Cirúrgica* | Leve ganho de curva e controle de peso em passes em profundidade |
| **Finalização** | *Chute Colocado* | Melhor controle de spin no `R1 + ○` / `RB + B` |
| **Finalização** | *Sangue Frio* | Janela de Timing perfeito ligeiramente mais estável sob marcação próxima |
| **Drible** | *Primeiro Toque Seda* | Amortecimento mais rápido em bolas fortes recebidas em movimento |
| **Defesa** | *Antecipação* | Recuperação ligeiramente mais rápida em interceptações de linha de passe |
| **Físico** | *Tanque de Pressão* | Maior estabilidade corporal na proteção de bola (`L2`/`LT`) |
| **Goleiro** | *Paredão 1v1* | Resposta mais rápida na saída manual (`△`/`Y`) e fechamento curto |
