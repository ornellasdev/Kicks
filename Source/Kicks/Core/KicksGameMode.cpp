#include "Core/KicksGameMode.h"
#include "Characters/KicksAthleteCharacter.h"
#include "Controllers/KicksTeamPlayerController.h"
#include "Core/KicksGameState.h"

AKicksGameMode::AKicksGameMode()
{
	DefaultPawnClass = AKicksAthleteCharacter::StaticClass();
	PlayerControllerClass = AKicksTeamPlayerController::StaticClass();
	GameStateClass = AKicksGameState::StaticClass();
}

void AKicksGameMode::BeginPlay()
{
	Super::BeginPlay();

	if (AKicksGameState* KicksGS = GetGameState<AKicksGameState>())
	{
		KicksGS->SetMatchPhase(EKicksMatchPhase::Playing);
	}
}
