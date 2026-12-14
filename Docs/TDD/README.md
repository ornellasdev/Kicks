# ⚙️ KICKS — Technical Design Document (TDD)

Documentação técnica oficial do **KICKS** para **Unreal Engine 5.9.0 Preview 2 (C++20 + Blueprints)**, derivada diretamente do [GDD v1.1](../README.md).

---

## Decisões Arquiteturais de Fundação

| Decisão | Padrão Adotado | Motivação |
| :--- | :--- | :--- |
| **Engine Alvo** | Unreal Engine 5.9.0 Preview 2 (`BuildSettingsVersion.V8`) | Enhanced Input nativo, Chaos Physics maduro e C++20 estável |
| **Paradigma de Gameplay** | `ActorComponents` modulares em C++ | Alta velocidade de iteração na `v0.1–v0.5`, código enxuto e fácil depuração |
| **Camada de UI & Ajuste** | Blueprints (UMG / DataAssets) | Designers/iteradores ajustam curvas, câmeras e HUD sem recompilar C++ |
| **Desacoplamento de Controle** | `Controller` ≠ `Athlete` | Permite reutilizar 100% do gameplay da Fase 1 (1v1) no **Kicks Clubs (v2.0)** |
| **Preparação de Rede** | *Server-Authoritative* desde a `v0.1` | Separação estrita `Input → Request (RPC) → Simulação` evita refatoração traumática na `v0.8` |
| **Backend & Online** | Azure PlayFab + Azure Functions + Supabase (PostgreSQL) | PlayFab cuida de identidade, Cross-Play, Economy v2 (`KP`/`KC`), Passe, MMR, Matchmaking e MPS; Supabase garante unicidade global de atletas (`UNIQUE`) e Mercado via Azure Functions |

---

## Convenções de Código (UE5 C++)

- **Prefixos oficiais:**
  - `AKicks*` → `AActor` / `APawn` / `ACharacter` / `AController` / `AGameModeBase`
  - `UKicks*` → `UActorComponent` / `UObject` / `UDataAsset` / `UUserWidget`
  - `FKicks*` → `USTRUCT` (dados de atributos, comandos, resultados de chute/timing)
  - `EKicks*` → `UENUM` (estados do atleta, zonas de timing, planos táticos, fases da partida)
  - `IKicks*` → `UINTERFACE` (contratos de controle e interação com a bola)
- **Regra de ouro C++ vs. Blueprints:** Toda lógica determinística, física, validação e estado vive em **C++**; Blueprints herdam das classes C++ apenas para configurar meshes, animações, efeitos, áudio, câmeras e widgets de UI.

---

## Índice do TDD

1. [01 — Arquitetura Core, Controllers e Enhanced Input](./01-arquitetura-core-e-controllers.md)
   - Separação `TeamController` vs. `ProController` vs. `AIController`, GameMode/GameState, contextos de Enhanced Input e fluxo de comandos pronto para rede.
2. [02 — Componentes de Gameplay e Física da Bola (`v0.1–v0.5`)](./02-componentes-e-sistemas-v01-v05.md)
   - Especificação das classes C++ de `AKicksAthleteCharacter`, `AKicksBall` e todos os `UKicks*Component` (Movimentação, Stamina Dupla, Atributos, Domínio, Passe, Finalização com Timing, Drible, Defesa e Goleiro).
3. [03 — Câmeras, Campo Oficial, HUD, Rede e Backend](./03-camera-campo-e-backend.md)
   - `AKicksCameraRig`, dimensões oficiais e detecção de gol, arquitetura de HUD configurável, modelo de replicação (`v0.8`) e resumo do backend híbrido.
4. [04 — Plano de Implementação da v0.1](./04-plano-implementacao-v01.md)
   - Lista exata de classes, DataAssets, mapas e critérios objetivos de conclusão para entregar a `v0.1` jogável.
5. [05 — Arquitetura de Backend (Azure PlayFab + Azure Functions + Supabase)](./05-arquitetura-backend-playfab-supabase.md)
   - Fluxos atômicos de geração única de atletas ("Cartório Global"), Mercado/Transferências, schema PostgreSQL e contrato C++ UE5.
6. [06 — Guia de Primeira Compilação (UE 5.9.0 Preview 2) e Montagem do Vertical Slice](./06-guia-compilacao-ue59-e-vertical-slice.md)
   - Comandos Linux de geração/compilação UE 5.9, `Enhanced Input`, níveis `L_KicksTraining` / `L_KicksStadium` e montagem de UI com o Brand Guide v2.0.
