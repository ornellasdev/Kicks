#include "Core/KicksGameMode.h"
#include "Ball/KicksBall.h"
#include "Characters/KicksAthleteCharacter.h"
#include "Controllers/KicksTeamPlayerController.h"
#include "Core/KicksGameState.h"
#include "Core/KicksTypes.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"

AKicksGameMode::AKicksGameMode()
{
	DefaultPawnClass = AKicksAthleteCharacter::StaticClass();
	PlayerControllerClass = AKicksTeamPlayerController::StaticClass();
	GameStateClass = AKicksGameState::StaticClass();
	BallClass = AKicksBall::StaticClass();
}

void AKicksGameMode::BeginPlay()
{
	Super::BeginPlay();

	if (AKicksGameState* KicksGS = GetGameState<AKicksGameState>())
	{
		KicksGS->SetMatchPhase(EKicksMatchPhase::Playing);

		if (HasAuthority())
		{
			AKicksBall* MatchBall = Cast<AKicksBall>(UGameplayStatics::GetActorOfClass(this, AKicksBall::StaticClass()));
			if (!MatchBall && BallClass && GetWorld())
			{
				const FVector SpawnLocation(0.0f, 0.0f, KicksPitchConstants::BallRadiusCm + 2.0f);
				FActorSpawnParameters SpawnParams;
				SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
				MatchBall = GetWorld()->SpawnActor<AKicksBall>(BallClass, SpawnLocation, FRotator::ZeroRotator, SpawnParams);
			}

			if (MatchBall)
			{
				KicksGS->SetMatchBall(MatchBall);
			}
		}
	}
}
