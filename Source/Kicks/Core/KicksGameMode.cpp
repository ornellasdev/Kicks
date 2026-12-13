#include "Core/KicksGameMode.h"
#include "Ball/KicksBall.h"
#include "Ball/KicksBallControlComponent.h"
#include "Characters/KicksAthleteCharacter.h"
#include "Components/SphereComponent.h"
#include "Controllers/KicksTeamPlayerController.h"
#include "Core/KicksGameState.h"
#include "Core/KicksTypes.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Match/KicksGoalVolume.h"
#include "TimerManager.h"

AKicksGameMode::AKicksGameMode()
{
	DefaultPawnClass = AKicksAthleteCharacter::StaticClass();
	PlayerControllerClass = AKicksTeamPlayerController::StaticClass();
	GameStateClass = AKicksGameState::StaticClass();
	BallClass = AKicksBall::StaticClass();
	GoalVolumeClass = AKicksGoalVolume::StaticClass();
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

			if (bAutoSpawnGoalVolumes)
			{
				SpawnGoalVolumesIfNeeded();
			}
		}
	}
}

void AKicksGameMode::RegisterGoalScored(EKicksTeamSide ScoringTeam, AKicksAthleteCharacter* Scorer)
{
	if (!HasAuthority())
	{
		return;
	}

	AKicksGameState* KicksGS = GetGameState<AKicksGameState>();
	if (!KicksGS || KicksGS->GetMatchPhase() != EKicksMatchPhase::Playing)
	{
		return;
	}

	KicksGS->AddScore(ScoringTeam, Scorer);
	KicksGS->SetMatchPhase(EKicksMatchPhase::GoalScored);

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(GoalResetTimerHandle);
		World->GetTimerManager().SetTimer(
			GoalResetTimerHandle,
			this,
			&AKicksGameMode::ResetBallAfterGoal,
			GoalResetDelaySeconds,
			false
		);
	}
}

void AKicksGameMode::SpawnGoalVolumesIfNeeded()
{
	UWorld* World = GetWorld();
	if (!World || !GoalVolumeClass)
	{
		return;
	}

	TArray<AActor*> ExistingVolumes;
	UGameplayStatics::GetAllActorsOfClass(this, AKicksGoalVolume::StaticClass(), ExistingVolumes);
	if (!ExistingVolumes.IsEmpty())
	{
		return;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	if (AKicksGoalVolume* HomeGoal = World->SpawnActor<AKicksGoalVolume>(GoalVolumeClass, FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams))
	{
		HomeGoal->ConfigureForTeamSide(EKicksTeamSide::Home);
	}
	if (AKicksGoalVolume* AwayGoal = World->SpawnActor<AKicksGoalVolume>(GoalVolumeClass, FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams))
	{
		AwayGoal->ConfigureForTeamSide(EKicksTeamSide::Away);
	}
}

void AKicksGameMode::ResetBallAfterGoal()
{
	if (!HasAuthority())
	{
		return;
	}

	AKicksGameState* KicksGS = GetGameState<AKicksGameState>();
	if (!KicksGS)
	{
		return;
	}

	if (AKicksBall* MatchBall = KicksGS->GetMatchBall())
	{
		if (AKicksAthleteCharacter* CurrentController = MatchBall->GetCurrentControllerAthlete())
		{
			if (UKicksBallControlComponent* BallControl = CurrentController->GetBallControlComponent())
			{
				BallControl->ReleaseBallControl();
			}
		}

		MatchBall->SetActorLocation(FVector(0.0f, 0.0f, KicksPitchConstants::BallRadiusCm + 2.0f), false, nullptr, ETeleportType::TeleportPhysics);
		if (USphereComponent* Sphere = MatchBall->GetCollisionSphere())
		{
			Sphere->SetPhysicsLinearVelocity(FVector::ZeroVector, false);
			Sphere->SetPhysicsAngularVelocityInRadians(FVector::ZeroVector, false);
		}
	}

	KicksGS->SetMatchPhase(EKicksMatchPhase::Playing);
}
