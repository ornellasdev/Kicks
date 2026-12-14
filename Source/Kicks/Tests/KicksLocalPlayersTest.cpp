#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Characters/KicksAthleteCharacter.h"
#include "Controllers/KicksTeamPlayerController.h"
#include "Core/KicksGameInstance.h"
#include "Core/KicksGameMode.h"
#include "Core/KicksGameState.h"
#include "Core/KicksPlayerState.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Menu/KicksMenuGameMode.h"
#include "Menu/KicksMenuPlayerController.h"
#include "Tests/AutomationCommon.h"

// Rodar em /Game/Maps/L_KicksStadium -game (Tools/test_linux.sh).
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKicksLocalTwoPlayersTest, "Kicks.Gameplay.LocalTwoPlayers",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FKicksLocalTwoPlayersTest::RunTest(const FString& Parameters)
{
	UWorld* World = GEngine->GetCurrentPlayWorld();
	auto* GM = World ? World->GetAuthGameMode<AKicksGameMode>() : nullptr;
	auto* GI = World ? World->GetGameInstance<UKicksGameInstance>() : nullptr;
	if (!GM || !GI)
	{
		AddError(TEXT("Rode no L_KicksStadium em modo -game"));
		return false;
	}

	GI->EnsureLocalPlayerCount(2);
	TestEqual(TEXT("Dois jogadores locais"), GI->GetNumLocalPlayers(), 2);

	TArray<AKicksTeamPlayerController*> PCs;
	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		if (auto* PC = Cast<AKicksTeamPlayerController>(It->Get()))
		{
			PCs.Add(PC);
		}
	}
	TestEqual(TEXT("Dois controllers de time"), PCs.Num(), 2);

	bool bHome = false;
	bool bAway = false;
	for (auto* PC : PCs)
	{
		const auto* PS = PC->GetPlayerState<AKicksPlayerState>();
		const auto* Athlete = PC->GetActiveAthlete();
		if (!PS || !Athlete)
		{
			continue;
		}
		const EKicksTeamSide Side = PS->GetAssignedTeamSide();
		TestTrue(TEXT("Atleta ativo é do lado do jogador"), Athlete->GetTeamSide() == Side);
		bHome |= (Side == EKicksTeamSide::Home);
		bAway |= (Side == EKicksTeamSide::Away);
	}
	TestTrue(TEXT("Jogador 1 na casa"), bHome);
	TestTrue(TEXT("Jogador 2 no visitante"), bAway);

	GI->EnsureLocalPlayerCount(1);
	TestEqual(TEXT("Volta a um jogador"), GI->GetNumLocalPlayers(), 1);
	return true;
}

// Rodar em /Game/Maps/L_KicksMenu -game (Tools/test_linux.sh).
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKicksMainMenuTest, "Kicks.Gameplay.MainMenu",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FKicksMainMenuTest::RunTest(const FString& Parameters)
{
	UWorld* World = GEngine->GetCurrentPlayWorld();
	auto* GM = World ? World->GetAuthGameMode<AKicksMenuGameMode>() : nullptr;
	auto* PC = World ? Cast<AKicksMenuPlayerController>(World->GetFirstPlayerController()) : nullptr;
	if (!GM || !PC)
	{
		AddError(TEXT("Rode no L_KicksMenu em modo -game"));
		return false;
	}

	TestEqual(TEXT("Quatro opções"), PC->GetEntries().Num(), 4);
	TestEqual(TEXT("Começa no Treino"), PC->GetSelectedIndex(), AKicksMenuPlayerController::EntryTraining);
	PC->MoveSelection(-1);
	TestEqual(TEXT("Sobe para Sair"), PC->GetSelectedIndex(), AKicksMenuPlayerController::EntryQuit);
	PC->MoveSelection(2);
	TestEqual(TEXT("Desce para Partida contra a CPU"), PC->GetSelectedIndex(), AKicksMenuPlayerController::EntryVersusCPU);
	TestNull(TEXT("Menu sem atletas"), Cast<AKicksAthleteCharacter>(PC->GetPawn()));
	return true;
}
#endif
