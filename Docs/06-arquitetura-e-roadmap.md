# 06 — Arquitetura Técnica e Roadmap (v0.1 → v2.0)

## 1. Stack Tecnológica

| Tecnologia | Finalidade |
| :--- | :--- |
| **Unreal Engine 5** | Engine principal |
| **C++** | Sistemas core (física da bola, movimentação, gameplay, networking, IA) |
| **Blueprints** | Prototipagem rápida, UI/HUD, câmera e ajustes de design |
| **Blender** | Modelagem 3D de atletas, bola, estádios e acessórios |
| **Azure PlayFab** | Login multiplataforma, Cross-Play, Economy v2 (`KP`/`KC`), Passe Bimestral, MMR/Matchmaking, Lobbies e Servidores Dedicados (MPS) |
| **Azure Functions** | Orquestração server-side para geração única de atletas, Mercado, respec e recompensas pós-partida |
| **Supabase (PostgreSQL)** | Cartório Global de Atletas (`UNIQUE dna_hash` contra duplicatas concorrentes) e Mercado/Transferências entre jogadores |
| **GitHub + Git LFS** | Controle de versão de código e assets binários |
| **GitHub Actions** | Automação de builds, validações e QA |

---

## 2. Princípio Arquitetural Chave (Preparado para Kicks Clubs)

Desde a `v0.1`, a arquitetura separa rigorosamente **quem controla** de **quem joga em campo**:

- **`AKicksAthleteCharacter` (Atleta):** Contém exclusivamente movimentação, física de interação com a bola, stamina, atributos e execução de ações (passe, chute, drible, bote). Não sabe se está sendo controlado por humano ou IA.
- **`AKicksTeamPlayerController` (Controle 1v1 — Fase 1):** Possui e alterna o controle entre os 11 atletas do time (`L1`/`LB` e `RS`), delegando os 10 atletas sem cursor para a IA tática e enviando comandos globais (`D-Pad`, saída/movimentação do goleiro `△`/`R3+RS`).
- **`AKicksProPlayerController` (Controle Individual — Fase 2 / Kicks Clubs):** Vincula-se a um único `AKicksAthleteCharacter`, reaproveitando 100% da camada de gameplay, rede e física sem reescrever o core.
- **Autoridade no Servidor:** Toda validação de física da bola, gols, faltas, stamina e placar é autoritativa no servidor dedicado para impedir trapaças e garantir consistência online.

---

## 3. Estrutura de Pastas do Projeto

```text
KICKS/
├── Source/
│   └── Kicks/
│       ├── Core/
│       ├── Characters/
│       ├── Controllers/
│       ├── Ball/
│       ├── Physics/
│       ├── Movement/
│       ├── Dribbling/
│       ├── Passing/
│       ├── Shooting/
│       ├── Defending/
│       ├── Goalkeeper/
│       ├── AI/
│       ├── Tactics/
│       ├── Match/
│       ├── Networking/
│       ├── Camera/
│       └── UI/
├── Content/
│   ├── Animations/
│   ├── Characters/
│   ├── Stadiums/
│   ├── Materials/
│   ├── Audio/
│   └── Blueprints/
├── Config/
├── Docs/
└── Tests/
```

---

## 4. Roadmap Oficial de Desenvolvimento

| Versão | Marco / Entrega Principal |
| :--- | :--- |
| **v0.1** | Campo oficial, 1 atleta jogável, movimentação responsiva e câmera competitiva |
| **v0.2** | Física independente da bola e sistema de domínio/condução |
| **v0.3** | Passes semi-assistidos e finalizações (força, postura e bônus de Timing) |
| **v0.4** | Dribles (`LS` + skill moves enxutos no `RS`), cancelamento e defesa manual |
| **v0.5** | Goleiros (IA forte + `R3+RS` + `△/Y`), sistema de gols e Arena 1v1 jogável |
| **v0.6** | IA dos companheiros, stamina dupla e plano tático com atalhos no `D-Pad` |
| **v0.7** | Partida completa 11v11 offline (2×5 min, arbitragem, bolas paradas, HUD) |
| **v0.8** | Multiplayer online 1v1 em servidores dedicados |
| **v0.9** | Matchmaking, Kicks Ranked (MMR/Elo), elencos procedurais e Custom Matches |
| **v1.0** | Lançamento **Early Access** (PC/Steam) + ferramentas base de esports |
| **v2.0** | Expansão **Kicks Clubs** (11v11 até 22 humanos, câmera Pro e ligas de clubes) |

---

## 5. Checklist de Escopo — Protótipo Jogável (v0.1 → v0.5)

**Primeira Meta Validada:** Entregar uma **Arena 1v1 contra goleiro** com *game feel* viciante e responsivo antes de escalar para 11v11 e multiplayer.

- [ ] Inicializar projeto Unreal Engine 5 (C++ + Blueprints) e repositório GitHub com Git LFS.
- [ ] Criar campo com dimensões oficiais, traves, redes e colisões limpas.
- [ ] Implementar `AKicksAthleteCharacter` com movimentação responsiva, aceleração/desaceleração e sprint.
- [ ] Implementar câmera competitiva ampla configurável (altura e zoom).
- [ ] Desenvolver física independente da bola (atrito, quique, spin e colisão).
- [ ] Implementar condução, primeiro toque e proteção de bola (`L2`/`LT`).
- [ ] Implementar passes semi-assistidos e chutes com barra de força + bônus de Timing.
- [ ] Implementar drible fluido (`LS`), primeiros skill moves (`RS`) e cancelamento de ação.
- [ ] Implementar goleiro com IA consistente + movimentação (`R3+RS`) e saída (`△`/`Y`).
- [ ] Implementar detecção de gol, placar mínimo de treino e suporte completo a controles PlayStation/Xbox.
