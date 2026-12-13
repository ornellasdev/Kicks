# 08 — Catálogo de Skill Moves (`RS`)

## 1. Filosofia do Sistema de Dribles

No KICKS, os *skill moves* no analógico direito (`RS`) complementam o drible físico no analógico esquerdo (`LS`). Em vez de dezenas de animações redundantes, a v1.0 adota um **catálogo enxuto de 12 movimentos funcionais**, cada um com função tática clara, tempo de execução legível e contra-jogo justo para o defensor.

### Desbloqueio por Atributo (Sem "Estrelas" Artificiais)
- **Nível Básico (Todos os atletas):** Qualquer atleta de linha executa, com velocidade e controle proporcionais ao atributo de **Drible (DRI)**.
- **Nível Intermediário (`DRI >= 75`):** Movimentos que exigem maior agilidade de pés e condução curta.
- **Nível Avançado (`DRI >= 85` ou PlayStyle de Drible):** Movimentos de alto teto técnico e corte rápido no 1v1.

---

## 2. Catálogo Oficial da v1.0 (12 Movimentos)

*Inputs descritos em relação à direção para a qual o atleta está olhando (Frente = ↑, Trás = ↓, Esquerda = ←, Direita = →).*

| # | Movimento | Input (`RS`) | Nível | Propósito Tático |
| :-: | :--- | :---: | :---: | :--- |
| **1** | **Rolada Lateral (*Ball Roll*)** | Segurar `←` ou `→` | Básico | Abrir ângulo de passe/chute e escapar de bote frontal |
| **2** | **Finta de Corpo (*Body Feint*)** | Toque rápido `←` ou `→` + saída no `LS` | Básico | Enganar o defensor na corrida e mudar de direção |
| **3** | **Puxada para Trás (*Drag Back*)** | `L1/LB` + segurar `↓` | Básico | Frear no espaço curto, proteger a bola e inverter jogada |
| **4** | **Toque de Explosão (*Knock-On*)** | Toque `↑` enquanto corre (`R2/RT`) | Básico | Adiantada longa para vencer lateral na velocidade pura |
| **5** | **Pedalada (*Stepover*)** | Arco `↑ →` ou `↑ ←` | Intermediário (`DRI 75+`) | Ganhar impulso na saída lateral contra marcação recuada |
| **6** | **Corte Seco (*Heel-to-Heel*)** | `↑` depois `↓` | Intermediário (`DRI 75+`) | Aceleração reta para romper zagueiro de lado |
| **7** | **Giro 360° (*Roulette*)** | Meia-lua `↓ → ↑` ou `↓ ← ↑` | Intermediário (`DRI 75+`) | Proteger a bola girando em torno de pressão lateral |
| **8** | **Corte em L (*La Croqueta*)** | `L1/LB` + segurar `←` ou `→` | Intermediário (`DRI 75+`) | Deslocamento lateral rápido dentro da área para finalizar |
| **9** | **Corte de Calcanhar (*Fake Shot Stop / Scoop*)** | Cancelamento de chute (`○` + `✕` / `B` + `A`) + `LS` | Intermediário (`DRI 75+`) | Parar seco ou cortar diagonalmente quebrando o timing do bote |
| **10** | **Elástico** | Arco `→ ↓ ←` (ou inverso) | Avançado (`DRI 85+`) | Mudança brusca de direção em 1v1 fechado |
| **11** | **Giro Elástico / McGeady Spin** | `↑` depois `←` ou `→` | Avançado (`DRI 85+`) | Corte de 90° em velocidade para entrar da ponta para o meio |
| **12** | **Chapéu Curto (*Flick Up*)** | Toque `R3` (ou `↑` + `↑`) | Avançado (`DRI 85+`) | Levantar a bola para escapar de carrinho ou preparar voleio |

---

## 3. Regras de Contra-Jogo e Anti-Spam

Para garantir que o competitivo premie leitura de jogo e nunca premie *spam* repetitivo de fintas:

1. **Custo de Stamina Instantânea:** Cada *skill move* consome uma parcela fixa da barra de sprint instantânea.
2. **Penalidade Progressiva de Encadeamento:** Executar **3 ou mais *skill moves* consecutivos** em menos de 3 segundos reduz progressivamente o controle de bola (a bola "escapa" ligeiramente mais longe do pé), abrindo janela clara de desarme.
3. **Vantagem da Contenção Manual (`L2`/`LT`):** Um defensor posicionado em contenção que lê corretamente a direção de saída do drible recebe estabilidade física superior para interceptar a bola sem animação de "trava" artificial.
4. **Cancelamento Tático:** Movimentos mais longos (como Giro 360° e Pedalada) podem ser cancelados no início com `L2 + R2` / `LT + RT`, permitindo fintas avançadas sem quebrar a física da bola.
