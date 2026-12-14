#include "Core/KicksTrainingGameMode.h"
#include "Kicks.h"
#include "Ball/KicksBall.h"
#include "Ball/KicksBallControlComponent.h"
#include "Characters/KicksAthleteCharacter.h"
#include "Components/SphereComponent.h"
#include "Controllers/KicksTeamPlayerController.h"
#include "Core/KicksGameInstance.h"
#include "Core/KicksGameState.h"
#include "Core/KicksPlayerState.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Goalkeeper/KicksGoalkeeperComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Match/KicksGoalVolume.h"
#include "Match/KicksTrainingChallengeComponent.h"
#include "Movement/KicksStaminaComponent.h"
#include "TimerManager.h"

AKicksTrainingGameMode::AKicksTrainingGameMode()
{
	PrimaryActorTick.bCanEverTick = true;

	bAutoSpawnGoalVolumes = false;
	bAutoSpawnFull11v11Teams = false;
	PlayersPerTeam = 1;
	bEnableGoldenGoalTiebreaker = false;

	ChallengeComponent = CreateDefaultSubobject<UKicksTrainingChallengeComponent>(TEXT("TrainingChallengeComponent"));
}

void AKicksTrainingGameMode::BeginPlay()
{
	AGameModeBase::BeginPlay();

	if (UKicksGameInstance* KicksGI = GetGameInstance<UKicksGameInstance>())
	{
		KicksGI->SetActiveMatchType(EKicksMatchType::KicksTraining);
		KicksGI->EnsureLocalPlayerCount(1);
	}

	EnsureTrainingActorsInitialized();
	SetTrainingMode(InitialTrainingMode);
}

void AKicksTrainingGameMode::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(DrillResetTimerHandle);
	}

	if (TrainingGoalkeeper)
	{
		if (UKicksGoalkeeperComponent* GKComp = TrainingGoalkeeper->GetGoalkeeperComponent())
		{
			GKComp->OnGoalkeeperSave.RemoveDynamic(this, &AKicksTrainingGameMode::HandleGoalkeeperSave);
		}
	}

	Super::EndPlay(EndPlayReason);
}

void AKicksTrainingGameMode::PostLogin(APlayerController* NewPlayer)
{
	AGameModeBase::PostLogin(NewPlayer);

	EnsureTrainingActorsInitialized();

	AKicksTeamPlayerController* KicksPC = Cast<AKicksTeamPlayerController>(NewPlayer);
	AKicksPlayerState* KicksPS = NewPlayer ? NewPlayer->GetPlayerState<AKicksPlayerState>() : nullptr;
	if (!KicksPC || !KicksPS)
	{
		return;
	}

	KicksPS->SetAssignedTeamSide(EKicksTeamSide::Home);
	if (TrainingAttacker)
	{
		KicksPC->SetActiveAthlete(TrainingAttacker);
	}
}

void AKicksTrainingGameMode::Tick(float DeltaTime)
{
	AGameModeBase::Tick(DeltaTime);

	if (!HasAuthority())
	{
		return;
	}

	if (ChallengeComponent)
	{
		ChallengeComponent->TickChallenge(DeltaTime);
	}

	AKicksGameState* KicksGS = GetGameState<AKicksGameState>();
	if (!KicksGS || KicksGS->GetMatchPhase() != EKicksMatchPhase::Playing)
	{
		return;
	}

	const AKicksBall* MatchBall = KicksGS->GetMatchBall();
	if (!MatchBall)
	{
		return;
	}

	const FVector BallLoc = MatchBall->GetActorLocation();
	const bool bOutOfPitch = FMath::Abs(BallLoc.X) > (KicksPitchConstants::HalfLengthCm + 150.0f)
		|| FMath::Abs(BallLoc.Y) > (KicksPitchConstants::HalfWidthCm + 150.0f);

	if (bOutOfPitch || BallLoc.Z < -50.0f)
	{
		UE_LOG(LogKicks, Log, TEXT("Treino: bola para fora em (%.0f, %.0f)"), BallLoc.X, BallLoc.Y);
		if (ChallengeComponent)
		{
			ChallengeComponent->NotifyAttemptMissed(TEXT("Bola para fora!"));
		}

		KicksGS->SetMatchPhase(EKicksMatchPhase::SetPiece);
		ScheduleQuickDrillReset(AutoResetDelaySeconds);
	}
}

void AKicksTrainingGameMode::RegisterGoalScored(EKicksTeamSide ScoringTeam, AKicksAthleteCharacter* Scorer)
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

	const AKicksBall* MatchBall = KicksGS->GetMatchBall();
	const FVector ImpactLoc = MatchBall ? MatchBall->GetActorLocation() : FVector(KicksPitchConstants::HalfLengthCm, 0.0f, 100.0f);
	UE_LOG(LogKicks, Log, TEXT("Treino: GOL de %s (Y=%.0f Z=%.0f cm)"),
		Scorer ? *Scorer->GetAthleteDisplayName() : TEXT("(desconhecido)"), ImpactLoc.Y, ImpactLoc.Z);

	if (ChallengeComponent)
	{
		ChallengeComponent->NotifyGoalScored(ImpactLoc);
	}

	KicksGS->AddScore(ScoringTeam, Scorer);
	KicksGS->SetMatchPhase(EKicksMatchPhase::GoalScored);
	ScheduleQuickDrillReset(GoalResetDelaySecondsTraining);
}

void AKicksTrainingGameMode::SetTrainingMode(EKicksTrainingMode NewMode)
{
	if (!HasAuthority())
	{
		return;
	}

	EnsureTrainingActorsInitialized();

	if (ChallengeComponent)
	{
		ChallengeComponent->StartTrainingMode(NewMode);
	}

	ResetTrainingDrill(true);
}

void AKicksTrainingGameMode::ResetTrainingDrill(bool bRestoreFullStamina)
{
	if (!HasAuthority())
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(DrillResetTimerHandle);
	}

	AKicksGameState* KicksGS = GetGameState<AKicksGameState>();
	if (!KicksGS)
	{
		return;
	}

	const EKicksTrainingMode Mode = ChallengeComponent
		? ChallengeComponent->GetSessionStats().ActiveMode
		: InitialTrainingMode;

	UE_LOG(LogKicks, Log, TEXT("Treino: reset do drill (modo=%s)"), *UEnum::GetValueAsString(Mode));

	FVector AttackerLoc(KicksPitchConstants::HalfLengthCm - 2400.0f, 0.0f, 92.0f);
	FVector BallLoc(KicksPitchConstants::HalfLengthCm - 2305.0f, 0.0f, KicksPitchConstants::BallRadiusCm + 2.0f);
	FVector GKLoc(KicksPitchConstants::HalfLengthCm - 350.0f, 0.0f, 92.0f);

	switch (Mode)
	{
	case EKicksTrainingMode::TimingFinishing:
	{
		const float RandY = FMath::FRandRange(-950.0f, 950.0f);
		AttackerLoc = FVector(KicksPitchConstants::HalfLengthCm - 2100.0f, RandY, 92.0f);
		BallLoc = FVector(AttackerLoc.X + 90.0f, RandY, KicksPitchConstants::BallRadiusCm + 2.0f);
		break;
	}

	case EKicksTrainingMode::SetPieceFreeKick:
	{
		const float RandY = FMath::FRandRange(-750.0f, 750.0f);
		BallLoc = FVector(KicksPitchConstants::HalfLengthCm - 2350.0f, RandY, KicksPitchConstants::BallRadiusCm + 2.0f);
		AttackerLoc = FVector(BallLoc.X - 80.0f, RandY - 25.0f, 92.0f);
		break;
	}

	case EKicksTrainingMode::SetPiecePenalty:
	{
		const float SpotX = KicksPitchConstants::HalfLengthCm - KicksPitchConstants::PenaltySpotFromGoalCm;
		BallLoc = FVector(SpotX, 0.0f, KicksPitchConstants::BallRadiusCm + 2.0f);
		AttackerLoc = FVector(SpotX - 80.0f, 0.0f, 92.0f);
		GKLoc = FVector(KicksPitchConstants::HalfLengthCm - 30.0f, 0.0f, 92.0f);
		break;
	}

	case EKicksTrainingMode::DribbleCircuit:
	{
		const float RandY = FMath::FRandRange(-600.0f, 600.0f);
		AttackerLoc = FVector(KicksPitchConstants::HalfLengthCm - 3800.0f, RandY, 92.0f);
		BallLoc = FVector(AttackerLoc.X + 75.0f, RandY, KicksPitchConstants::BallRadiusCm + 2.0f);
		break;
	}

	case EKicksTrainingMode::FreePlay1v1:
	default:
		break;
	}

	// Desvincula a base antes de mover a bola para não somar seu deslocamento ao do atleta.
	for (AKicksAthleteCharacter* Athlete : {TrainingAttacker.Get(), TrainingGoalkeeper.Get()})
	{
		if (Athlete)
		{
			Athlete->SetBase(static_cast<FMovementBaseInterfaceData*>(nullptr));
			Athlete->GetCharacterMovement()->StopMovementImmediately();
			Athlete->ConsumeMovementInputVector();
			Athlete->ApplyMoveIntent(FVector2D::ZeroVector);
		}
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

		MatchBall->ReleaseControl(nullptr);
		MatchBall->SetActorLocation(BallLoc, false, nullptr, ETeleportType::TeleportPhysics);
		if (USphereComponent* Sphere = MatchBall->GetCollisionSphere())
		{
			Sphere->SetPhysicsLinearVelocity(FVector::ZeroVector, false);
			Sphere->SetPhysicsAngularVelocityInRadians(FVector::ZeroVector, false);
		}
	}

	if (TrainingAttacker)
	{
		TrainingAttacker->SetSprintIntent(false);
		TrainingAttacker->SetShieldIntent(false);
		TrainingAttacker->SetJockeyIntent(false);
		TrainingAttacker->CancelActionIntent();

		const FVector ToGoal(KicksPitchConstants::HalfLengthCm - AttackerLoc.X, -AttackerLoc.Y, 0.0f);
		TrainingAttacker->SetActorLocation(AttackerLoc, false, nullptr, ETeleportType::TeleportPhysics);
		TrainingAttacker->SetActorRotation(ToGoal.GetSafeNormal2D().Rotation());

		if (bRestoreFullStamina)
		{
			if (UKicksStaminaComponent* StaminaComp = TrainingAttacker->GetStaminaComponent())
			{
				StaminaComp->ResetFullStamina();
			}
		}
	}

	if (TrainingGoalkeeper)
	{
		if (auto* GK = TrainingGoalkeeper->GetGoalkeeperComponent())
		{
			GK->SetIsGoalkeeperActive(false);
			GK->SetIsGoalkeeperActive(bGoalkeeperEnabled);
		}
		TrainingGoalkeeper->SetActorHiddenInGame(!bGoalkeeperEnabled);
		const FVector TargetGKLoc = bGoalkeeperEnabled
			? GKLoc
			: FVector(0.0f, KicksPitchConstants::HalfWidthCm + 500.0f, 92.0f);

		TrainingGoalkeeper->SetActorLocation(TargetGKLoc, false, nullptr, ETeleportType::TeleportPhysics);
		TrainingGoalkeeper->SetActorRotation(FRotator(0.0f, 180.0f, 0.0f));
	}

	KicksGS->SetMatchPhase(EKicksMatchPhase::Playing);

	if (UWorld* World = GetWorld())
	{
		for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
		{
			if (AKicksTeamPlayerController* KicksPC = Cast<AKicksTeamPlayerController>(It->Get()))
			{
				KicksPC->SnapCameraToTargets();
			}
		}
	}
}

void AKicksTrainingGameMode::SetGoalkeeperEnabled(bool bEnabled)
{
	bGoalkeeperEnabled = bEnabled;

	if (TrainingGoalkeeper)
	{
		if (UKicksGoalkeeperComponent* GKComp = TrainingGoalkeeper->GetGoalkeeperComponent())
		{
			GKComp->SetIsGoalkeeperActive(bGoalkeeperEnabled);
		}
	}

	ResetTrainingDrill(false);
}

void AKicksTrainingGameMode::EnsureTrainingActorsInitialized()
{
	if (!HasAuthority() || bTrainingActorsInitialized)
	{
		return;
	}

	UWorld* World = GetWorld();
	AKicksGameState* KicksGS = GetGameState<AKicksGameState>();
	if (!World || !KicksGS)
	{
		return;
	}

	bTrainingActorsInitialized = true;

	// 1. Bola da sessão
	AKicksBall* MatchBall = Cast<AKicksBall>(UGameplayStatics::GetActorOfClass(this, AKicksBall::StaticClass()));
	if (!MatchBall && BallClass)
	{
		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
		MatchBall = World->SpawnActor<AKicksBall>(BallClass, FVector(0.0f, 0.0f, KicksPitchConstants::BallRadiusCm + 2.0f), FRotator::ZeroRotator, SpawnParams);
	}
	if (MatchBall)
	{
		KicksGS->SetMatchBall(MatchBall);
	}

	// 2. Gol único Away para o treino 1v1
	if (!TrainingGoalVolume && GoalVolumeClass)
	{
		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		TrainingGoalVolume = World->SpawnActor<AKicksGoalVolume>(GoalVolumeClass, FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams);
		if (TrainingGoalVolume)
		{
			TrainingGoalVolume->ConfigureForTeamSide(EKicksTeamSide::Away);
		}
	}

	// 3. Atacante humano (Home)
	if (!TrainingAttacker && AthleteClass)
	{
		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
		TrainingAttacker = World->SpawnActor<AKicksAthleteCharacter>(AthleteClass, FVector(KicksPitchConstants::HalfLengthCm - 2400.0f, 0.0f, 92.0f), FRotator::ZeroRotator, SpawnParams);
		if (TrainingAttacker)
		{
			TrainingAttacker->SetTeamSide(EKicksTeamSide::Home);
			TrainingAttacker->SetFormationSlotIndex(9);
			if (ChallengeComponent)
			{
				ChallengeComponent->BindToTrainingAttacker(TrainingAttacker);
			}
		}
	}

	// 4. Goleiro IA (Away)
	if (!TrainingGoalkeeper && AthleteClass)
	{
		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
		TrainingGoalkeeper = World->SpawnActor<AKicksAthleteCharacter>(
			AthleteClass,
			FVector(KicksPitchConstants::HalfLengthCm - 350.0f, 0.0f, 92.0f),
			FRotator(0.0f, 180.0f, 0.0f),
			SpawnParams
		);

		if (TrainingGoalkeeper)
		{
			TrainingGoalkeeper->SetTeamSide(EKicksTeamSide::Away);
			TrainingGoalkeeper->SetFormationSlotIndex(0);
			if (UKicksGoalkeeperComponent* GKComp = TrainingGoalkeeper->GetGoalkeeperComponent())
			{
				GKComp->SetDefendedGoalLocation(FVector(KicksPitchConstants::HalfLengthCm, 0.0f, 0.0f));
				GKComp->SetIsGoalkeeperActive(bGoalkeeperEnabled);
				GKComp->OnGoalkeeperSave.AddDynamic(this, &AKicksTrainingGameMode::HandleGoalkeeperSave);
			}
		}
	}
}

void AKicksTrainingGameMode::ScheduleQuickDrillReset(float DelaySeconds)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(DrillResetTimerHandle);
		World->GetTimerManager().SetTimer(
			DrillResetTimerHandle,
			this,
			&AKicksTrainingGameMode::ExecuteScheduledDrillReset,
			FMath::Max(0.1f, DelaySeconds),
			false
		);
	}
}

void AKicksTrainingGameMode::ExecuteScheduledDrillReset()
{
	ResetTrainingDrill(true);
}

void AKicksTrainingGameMode::HandleGoalkeeperSave(EKicksSaveResult SaveResult, float IncomingBallSpeed)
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

	UE_LOG(LogKicks, Log, TEXT("Treino: defesa do goleiro (%s) com a bola a %.0f cm/s"), *UEnum::GetValueAsString(SaveResult), IncomingBallSpeed);

	const FString SaveLabel = (SaveResult == EKicksSaveResult::Caught)
		? TEXT("Defesa firme do goleiro!")
		: TEXT("Espalmada do goleiro!");

	if (ChallengeComponent)
	{
		ChallengeComponent->NotifyAttemptMissed(SaveLabel);
	}

	const EKicksTrainingMode ActiveMode = ChallengeComponent
		? ChallengeComponent->GetSessionStats().ActiveMode
		: InitialTrainingMode;

	const bool bIsDrillMode = (ActiveMode == EKicksTrainingMode::TimingFinishing
		|| ActiveMode == EKicksTrainingMode::SetPieceFreeKick
		|| ActiveMode == EKicksTrainingMode::SetPiecePenalty);

	if (bIsDrillMode || SaveResult == EKicksSaveResult::Caught)
	{
		KicksGS->SetMatchPhase(EKicksMatchPhase::SetPiece);
		ScheduleQuickDrillReset(AutoResetDelaySeconds);
	}
}
