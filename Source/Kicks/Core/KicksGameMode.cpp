#include "Core/KicksGameMode.h"
#include "Kicks.h"
#include "Ball/KicksBall.h"
#include "Ball/KicksBallControlComponent.h"
#include "Characters/KicksAthleteCharacter.h"
#include "Characters/KicksAthleteGenerator.h"
#include "Components/SphereComponent.h"
#include "Controllers/KicksTeamPlayerController.h"
#include "Core/KicksGameInstance.h"
#include "Core/KicksGameState.h"
#include "Core/KicksPlayerState.h"
#include "Core/KicksTypes.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Goalkeeper/KicksGoalkeeperComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Match/KicksArenaSystem.h"
#include "Match/KicksGoalVolume.h"
#include "Match/KicksRefereeManager.h"
#include "Misc/DateTime.h"
#include "Networking/KicksPlayFabSubsystem.h"
#include "Tactics/KicksTeamManager.h"
#include "TimerManager.h"
#include "UI/KicksHUD.h"

AKicksGameMode::AKicksGameMode()
{
	PrimaryActorTick.bCanEverTick = true;

	DefaultPawnClass = nullptr;
	PlayerControllerClass = AKicksTeamPlayerController::StaticClass();
	HUDClass = AKicksHUD::StaticClass();
	PlayerStateClass = AKicksPlayerState::StaticClass();
	GameStateClass = AKicksGameState::StaticClass();
	BallClass = AKicksBall::StaticClass();
	GoalVolumeClass = AKicksGoalVolume::StaticClass();
	TeamManagerClass = AKicksTeamManager::StaticClass();
	RefereeManagerClass = AKicksRefereeManager::StaticClass();
	AthleteClass = AKicksAthleteCharacter::StaticClass();
}

void AKicksGameMode::BeginPlay()
{
	Super::BeginPlay();

	EnsureMatchActorsInitialized();

	if (const UKicksGameInstance* KicksGI = GetGameInstance<UKicksGameInstance>())
	{
		if (KicksGI->GetActiveMatchType() == EKicksMatchType::KicksArena)
		{
			bEnableGoldenGoalTiebreaker = true;
		}
	}

	if (AKicksGameState* KicksGS = GetGameState<AKicksGameState>())
	{
		if (HasAuthority())
		{
			KicksGS->SetMatchClockState(0.0f, EKicksMatchHalf::FirstHalf);
		}
		PrepareKickoff(KicksGS, EKicksTeamSide::Home);
	}

	// #15: partida local com 2 controles — o 2º jogador entra pelo PostLogin e fica com o lado Away.
	if (UKicksGameInstance* KicksGI = GetGameInstance<UKicksGameInstance>())
	{
		KicksGI->EnsureLocalPlayerCount(KicksGI->WantsLocalTwoPlayers() ? 2 : 1);
	}
}

void AKicksGameMode::PostLogin(APlayerController* NewPlayer)
{
	Super::PostLogin(NewPlayer);

	EnsureMatchActorsInitialized();

	AKicksTeamPlayerController* KicksPC = Cast<AKicksTeamPlayerController>(NewPlayer);
	AKicksPlayerState* KicksPS = NewPlayer ? NewPlayer->GetPlayerState<AKicksPlayerState>() : nullptr;
	const AKicksGameState* KicksGS = GetGameState<AKicksGameState>();
	if (!KicksPC || !KicksPS || !KicksGS)
	{
		return;
	}

	bool bHomeTaken = false;
	bool bAwayTaken = false;
	for (APlayerState* PS : KicksGS->PlayerArray)
	{
		if (const AKicksPlayerState* ExistingPS = Cast<AKicksPlayerState>(PS))
		{
			if (ExistingPS == KicksPS)
			{
				continue;
			}
			if (ExistingPS->GetAssignedTeamSide() == EKicksTeamSide::Home)
			{
				bHomeTaken = true;
			}
			else if (ExistingPS->GetAssignedTeamSide() == EKicksTeamSide::Away)
			{
				bAwayTaken = true;
			}
		}
	}

	EKicksTeamSide AssignedSide = EKicksTeamSide::None;
	if (!bHomeTaken)
	{
		AssignedSide = EKicksTeamSide::Home;
	}
	else if (!bAwayTaken)
	{
		AssignedSide = EKicksTeamSide::Away;
	}

	KicksPS->SetAssignedTeamSide(AssignedSide);

	if (AssignedSide != EKicksTeamSide::None)
	{
		if (const AKicksTeamManager* TeamManager = KicksGS->GetTeamManager(AssignedSide))
		{
			if (AKicksAthleteCharacter* StartingAthlete = FindStartingAthleteForTeam(TeamManager))
			{
				KicksPC->SetActiveAthlete(StartingAthlete);
			}
		}
	}
}

void AKicksGameMode::Logout(AController* Exiting)
{
	if (AKicksTeamPlayerController* KicksPC = Cast<AKicksTeamPlayerController>(Exiting))
	{
		if (AKicksAthleteCharacter* Controlled = KicksPC->GetActiveAthlete())
		{
			Controlled->SetHumanControlled(false);
		}
	}

	Super::Logout(Exiting);
}

void AKicksGameMode::EnsureMatchActorsInitialized()
{
	if (!HasAuthority() || bMatchActorsInitialized)
	{
		return;
	}

	AKicksGameState* KicksGS = GetGameState<AKicksGameState>();
	if (!KicksGS)
	{
		return;
	}

	bMatchActorsInitialized = true;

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

	SetupRefereeManager(KicksGS);
	SetupTeamManagersAndRoster(KicksGS);
	PositionTeamsForKickoff();
}

void AKicksGameMode::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!HasAuthority())
	{
		return;
	}

	AKicksGameState* KicksGS = GetGameState<AKicksGameState>();
	if (!KicksGS)
	{
		return;
	}

	FKicksMatchPauseState PauseState = KicksGS->GetPauseState();
	if (PauseState.bIsPaused)
	{
		PauseState.RemainingSeconds = FMath::Max(0.0f, PauseState.RemainingSeconds - DeltaTime);
		PauseSyncAccumulator += DeltaTime;

		if (PauseState.RemainingSeconds <= 0.0f)
		{
			ResumeFromMatchPause(nullptr);
			return;
		}

		if (PauseSyncAccumulator >= 0.5f)
		{
			PauseSyncAccumulator = 0.0f;
			KicksGS->SetPauseState(PauseState);
		}
		return;
	}

	const EKicksMatchPhase CurrentPhase = KicksGS->GetMatchPhase();
	if (CurrentPhase == EKicksMatchPhase::Kickoff)
	{
		KickoffRemaining -= DeltaTime;
		if (KickoffRemaining <= 0.f)
		{
			KicksGS->Multicast_KickoffWhistle();
			KicksGS->SetMatchPhase(EKicksMatchPhase::Playing);
		}
		return;
	}
	const bool bIsStoppagePhase = (CurrentPhase == EKicksMatchPhase::SetPiece
		|| CurrentPhase == EKicksMatchPhase::GoalScored
		|| CurrentPhase == EKicksMatchPhase::HalfTime);

	if (bIsStoppagePhase)
	{
		ApplyPendingSubstitutionsForBothTeams(KicksGS);

		if (PauseState.bPauseQueuedForNextStoppage)
		{
			if (AKicksPlayerState* QueuePS = FindPlayerStateForTeam(KicksGS, PauseState.RequestedByTeam))
			{
				if (QueuePS->ConsumePause())
				{
					ActivateMatchPause(KicksGS, PauseState.RequestedByTeam, QueuePS);
					return;
				}
			}

			PauseState.bPauseQueuedForNextStoppage = false;
			PauseState.RequestedByTeam = EKicksTeamSide::None;
			KicksGS->SetPauseState(PauseState);
		}
	}

	if (CurrentPhase != EKicksMatchPhase::Playing)
	{
		return;
	}

	KicksGS->AdvanceMatchClock(DeltaTime);

	if (const AKicksBall* MatchBall = KicksGS->GetMatchBall())
	{
		if (const AKicksAthleteCharacter* ControllingAthlete = MatchBall->GetCurrentControllerAthlete())
		{
			KicksGS->AccumulatePossessionSample(ControllingAthlete->GetTeamSide(), DeltaTime);
		}
	}

	const float HalfLen = KicksGS->GetHalfDurationSeconds();
	const float Stoppage = KicksGS->GetAddedStoppageSeconds();
	const float Elapsed = KicksGS->GetMatchTimeSeconds();

	if (KicksGS->GetCurrentHalf() == EKicksMatchHalf::FirstHalf && Elapsed >= (HalfLen + Stoppage))
	{
		KicksGS->SetMatchPhase(EKicksMatchPhase::HalfTime);
		KicksGS->ResetStoppageSeconds();
		ResetBallToCenter(KicksGS);

		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().ClearTimer(HalfTimeTimerHandle);
			World->GetTimerManager().SetTimer(
				HalfTimeTimerHandle,
				this,
				&AKicksGameMode::StartSecondHalf,
				HalfTimePauseSeconds,
				false
			);
		}
	}
	else if (KicksGS->GetCurrentHalf() == EKicksMatchHalf::SecondHalf && Elapsed >= ((HalfLen * 2.0f) + Stoppage))
	{
		if (bEnableGoldenGoalTiebreaker && KicksGS->GetHomeScore() == KicksGS->GetAwayScore())
		{
			KicksGS->SetMatchPhase(EKicksMatchPhase::GoldenGoalPause);
			KicksGS->ResetStoppageSeconds();
			ResetBallToCenter(KicksGS);
			PositionTeamsForKickoff();

			if (UWorld* World = GetWorld())
			{
				World->GetTimerManager().ClearTimer(GoldenGoalTimerHandle);
				World->GetTimerManager().SetTimer(
					GoldenGoalTimerHandle,
					this,
					&AKicksGameMode::StartGoldenGoal,
					GoldenGoalPauseSeconds,
					false
				);
			}
		}
		else
		{
			KicksGS->SetMatchPhase(EKicksMatchPhase::FullTime);
			ReportFinalMatchResultToPlayFab(KicksGS);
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

	if (AKicksRefereeManager* Referee = KicksGS->GetRefereeManager())
	{
		Referee->ClearOffsideSnapshot();
	}

	KicksGS->AddScore(ScoringTeam, Scorer);
	UE_LOG(LogKicks, Log, TEXT("Partida: GOL %s de %s (%d x %d)"),
		*UEnum::GetValueAsString(ScoringTeam),
		Scorer ? *Scorer->GetAthleteDisplayName() : TEXT("(desconhecido)"),
		KicksGS->GetHomeScore(), KicksGS->GetAwayScore());

	if (KicksGS->IsGoldenGoalActive())
	{
		KicksGS->SetMatchPhase(EKicksMatchPhase::FullTime);
		ReportFinalMatchResultToPlayFab(KicksGS);
		return;
	}

	KickoffSide = ScoringTeam == EKicksTeamSide::Home ? EKicksTeamSide::Away : EKicksTeamSide::Home;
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

void AKicksGameMode::PrepareKickoff(AKicksGameState* State, EKicksTeamSide Side)
{
	KickoffSide = Side;
	KickoffRemaining = 2.f;
	State->SetMatchPhase(EKicksMatchPhase::Kickoff);
	ResetBallToCenter(State);
	PositionTeamsForKickoff();
	for (auto It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		auto* PC = Cast<AKicksTeamPlayerController>(It->Get());
		if (!PC || !PC->GetActiveAthlete()) continue;
		const auto* Team = State->GetTeamManager(PC->GetActiveAthlete()->GetTeamSide());
		if (auto* Forward = FindStartingAthleteForTeam(Team)) PC->SetActiveAthlete(Forward);
		PC->SnapCameraToTargets();
	}
}

void AKicksGameMode::PositionTeamsForKickoff()
{
	if (!HasAuthority())
	{
		return;
	}

	const AKicksGameState* KicksGS = GetGameState<AKicksGameState>();
	if (!KicksGS)
	{
		return;
	}

	auto PositionTeam = [this](const AKicksTeamManager* Manager, EKicksTeamSide Side)
	{
		if (!Manager)
		{
			return;
		}

		const float AttackSign = (Side == EKicksTeamSide::Away) ? -1.0f : 1.0f;
		const float OwnGoalX = -AttackSign * KicksPitchConstants::HalfLengthCm;
		const TArray<FKicksFormationSlot> Slots = AKicksTeamManager::GetFormationSlots(Manager->GetActivePlanConfig().Formation);

		const auto* Forward = FindStartingAthleteForTeam(Manager);
		for (AKicksAthleteCharacter* Athlete : Manager->GetRoster())
		{
			if (!Athlete || Athlete->IsSentOff())
			{
				continue;
			}

			const int32 SlotIdx = FMath::Clamp(Athlete->GetFormationSlotIndex(), 0, Slots.Num() - 1);
			// No kickoff cada equipe permanece exclusivamente no próprio campo (NormX <= 0.46)
			const float KickoffNormX = FMath::Min(Slots[SlotIdx].NormalizedAnchor.X * 0.62f, 0.46f);
			float WorldX = OwnGoalX + (AttackSign * KickoffNormX * KicksPitchConstants::PitchLengthCm);
			float WorldY = Slots[SlotIdx].NormalizedAnchor.Y * KicksPitchConstants::HalfWidthCm;
			if (Athlete == Forward)
			{
				WorldX = -AttackSign * (Side == KickoffSide ? 65.f : 1000.f);
				WorldY = 0.f;
			}
			if (Side != KickoffSide && FVector2D(WorldX, WorldY).Size() < KicksPitchConstants::CenterCircleRadiusCm + 40.f)
			{
				WorldX = -AttackSign * 1100.f;
			}
			Athlete->GetCharacterMovement()->StopMovementImmediately();
			Athlete->ConsumeMovementInputVector();
			Athlete->ApplyMoveIntent(FVector2D::ZeroVector);

			Athlete->SetSprintIntent(false);
			Athlete->SetShieldIntent(false);
			Athlete->SetJockeyIntent(false);
			Athlete->CancelActionIntent();
			Athlete->SetActorLocation(FVector(WorldX, WorldY, Athlete->GetActorLocation().Z), false, nullptr, ETeleportType::TeleportPhysics);
			Athlete->SetActorRotation(FRotator(0.0f, AttackSign > 0.0f ? 0.0f : 180.0f, 0.0f));
		}
	};

	PositionTeam(KicksGS->GetTeamManager(EKicksTeamSide::Home), EKicksTeamSide::Home);
	PositionTeam(KicksGS->GetTeamManager(EKicksTeamSide::Away), EKicksTeamSide::Away);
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

void AKicksGameMode::SetupRefereeManager(AKicksGameState* KicksGS)
{
	UWorld* World = GetWorld();
	if (!World || !KicksGS || !RefereeManagerClass)
	{
		return;
	}

	AKicksRefereeManager* Referee = Cast<AKicksRefereeManager>(UGameplayStatics::GetActorOfClass(World, AKicksRefereeManager::StaticClass()));
	if (!Referee)
	{
		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Referee = World->SpawnActor<AKicksRefereeManager>(RefereeManagerClass, FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams);
	}

	if (Referee)
	{
		KicksGS->SetRefereeManager(Referee);
	}
}

void AKicksGameMode::SetupTeamManagersAndRoster(AKicksGameState* KicksGS)
{
	UWorld* World = GetWorld();
	if (!World || !KicksGS || !TeamManagerClass)
	{
		return;
	}

	auto GetOrCreateManager = [World, KicksGS, this](EKicksTeamSide Side) -> AKicksTeamManager*
	{
		if (AKicksTeamManager* Existing = KicksGS->GetTeamManager(Side))
		{
			return Existing;
		}

		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		if (AKicksTeamManager* NewManager = World->SpawnActor<AKicksTeamManager>(TeamManagerClass, FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams))
		{
			NewManager->SetTeamSide(Side);
			KicksGS->SetTeamManager(Side, NewManager);
			return NewManager;
		}
		return nullptr;
	};

	AKicksTeamManager* HomeManager = GetOrCreateManager(EKicksTeamSide::Home);
	AKicksTeamManager* AwayManager = GetOrCreateManager(EKicksTeamSide::Away);

	TArray<AActor*> FoundAthletes;
	UGameplayStatics::GetAllActorsOfClass(World, AKicksAthleteCharacter::StaticClass(), FoundAthletes);

	for (AActor* Actor : FoundAthletes)
	{
		if (AKicksAthleteCharacter* Athlete = Cast<AKicksAthleteCharacter>(Actor))
		{
			if (Athlete->GetTeamSide() == EKicksTeamSide::Home && HomeManager)
			{
				HomeManager->RegisterAthlete(Athlete);
			}
			else if (Athlete->GetTeamSide() == EKicksTeamSide::Away && AwayManager)
			{
				AwayManager->RegisterAthlete(Athlete);
			}
		}
	}

	if (bAutoSpawnFull11v11Teams)
	{
		FillTeamRosterToLimit(HomeManager, EKicksTeamSide::Home);
		FillTeamRosterToLimit(AwayManager, EKicksTeamSide::Away);
	}

	auto SetupProfilesAndBench = [](AKicksTeamManager* Manager, int32 SeedOffset)
	{
		if (!Manager)
		{
			return;
		}

		Manager->InitializeDefaultBench(SeedOffset);
		const TArray<FKicksFormationSlot> Slots = AKicksTeamManager::GetFormationSlots(Manager->GetActivePlanConfig().Formation);

		for (AKicksAthleteCharacter* Athlete : Manager->GetRoster())
		{
			if (!Athlete)
			{
				continue;
			}

			if (Athlete->GetAthleteDisplayName() == TEXT("Kicks Athlete"))
			{
				const int32 SlotIdx = Athlete->GetFormationSlotIndex();
				const EKicksFieldRole Role = Athlete->IsGoalkeeper()
					? EKicksFieldRole::GK
					: (Slots.IsValidIndex(FMath::Clamp(SlotIdx - 1, 0, Slots.Num() - 1))
						? Slots[FMath::Clamp(SlotIdx - 1, 0, Slots.Num() - 1)].Role
						: EKicksFieldRole::CM);

				const FKicksProceduralAthleteRecord Profile = UKicksAthleteGenerator::GenerateLocalPreviewAthlete(Role, SeedOffset + 50 + SlotIdx);
				Athlete->ApplyProceduralProfile(Profile);
			}
		}
	};

	SetupProfilesAndBench(HomeManager, 100);
	SetupProfilesAndBench(AwayManager, 200);
}

void AKicksGameMode::FillTeamRosterToLimit(AKicksTeamManager* Manager, EKicksTeamSide Side)
{
	UWorld* World = GetWorld();
	if (!World || !Manager || !AthleteClass)
	{
		return;
	}

	bool bHasGoalkeeper = false;
	for (const AKicksAthleteCharacter* Existing : Manager->GetRoster())
	{
		if (Existing && Existing->IsGoalkeeper())
		{
			bHasGoalkeeper = true;
			break;
		}
	}

	const int32 TargetCount = FMath::Clamp(PlayersPerTeam, 1, 11);
	while (Manager->GetRoster().Num() < TargetCount)
	{
		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

		const FVector TempSpawn(0.0f, 0.0f, 92.0f);
		AKicksAthleteCharacter* Spawned = World->SpawnActor<AKicksAthleteCharacter>(AthleteClass, TempSpawn, FRotator::ZeroRotator, SpawnParams);
		if (!Spawned)
		{
			break;
		}

		Spawned->SetTeamSide(Side);
		if (!bHasGoalkeeper)
		{
			if (UKicksGoalkeeperComponent* GKComp = Spawned->GetGoalkeeperComponent())
			{
				GKComp->SetIsGoalkeeperActive(true);
			}
			bHasGoalkeeper = true;
		}

		Manager->RegisterAthlete(Spawned);
	}
}

AKicksAthleteCharacter* AKicksGameMode::FindStartingAthleteForTeam(const AKicksTeamManager* Manager) const
{
	if (!Manager)
	{
		return nullptr;
	}

	AKicksAthleteCharacter* Fallback = nullptr;
	for (AKicksAthleteCharacter* Candidate : Manager->GetRoster())
	{
		if (!Candidate || Candidate->IsSentOff() || Candidate->IsGoalkeeper())
		{
			continue;
		}

		if (!Fallback)
		{
			Fallback = Candidate;
		}

		// Prioriza atacante/meia ofensivo (slot 9) para iniciar o kickoff
		if (Candidate->GetFormationSlotIndex() == 9)
		{
			return Candidate;
		}
	}

	return Fallback;
}

void AKicksGameMode::ResetBallToCenter(AKicksGameState* KicksGS)
{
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

		MatchBall->ReleaseControl(nullptr);
		MatchBall->SetActorLocation(FVector(0.0f, 0.0f, KicksPitchConstants::BallRadiusCm + 2.0f), false, nullptr, ETeleportType::TeleportPhysics);
		if (USphereComponent* Sphere = MatchBall->GetCollisionSphere())
		{
			Sphere->SetPhysicsLinearVelocity(FVector::ZeroVector, false);
			Sphere->SetPhysicsAngularVelocityInRadians(FVector::ZeroVector, false);
		}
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

	PrepareKickoff(KicksGS, KickoffSide);
}

void AKicksGameMode::StartSecondHalf()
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

	KicksGS->SetMatchClockState(KicksGS->GetHalfDurationSeconds(), EKicksMatchHalf::SecondHalf);
	PrepareKickoff(KicksGS, EKicksTeamSide::Away);
}

void AKicksGameMode::StartGoldenGoal()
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

	KicksGS->SetMatchClockState(KicksGS->GetHalfDurationSeconds() * 2.0f, EKicksMatchHalf::GoldenGoal);
	PrepareKickoff(KicksGS, EKicksTeamSide::Home);
}

void AKicksGameMode::ReportFinalMatchResultToPlayFab(const AKicksGameState* KicksGS)
{
	if (!HasAuthority() || bMatchResultReported || !KicksGS)
	{
		return;
	}

	bMatchResultReported = true;

	FString HomePlayFabId;
	FString AwayPlayFabId;

	for (APlayerState* PS : KicksGS->PlayerArray)
	{
		if (const AKicksPlayerState* KicksPS = Cast<AKicksPlayerState>(PS))
		{
			if (KicksPS->GetAssignedTeamSide() == EKicksTeamSide::Home && HomePlayFabId.IsEmpty())
			{
				HomePlayFabId = KicksPS->GetKicksAccountId();
			}
			else if (KicksPS->GetAssignedTeamSide() == EKicksTeamSide::Away && AwayPlayFabId.IsEmpty())
			{
				AwayPlayFabId = KicksPS->GetKicksAccountId();
			}
		}
	}

	if (HomePlayFabId.IsEmpty() || AwayPlayFabId.IsEmpty())
	{
		return;
	}

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UKicksPlayFabSubsystem* PlayFabSub = GI->GetSubsystem<UKicksPlayFabSubsystem>())
		{
			const int32 HomeScore = KicksGS->GetHomeScore();
			const int32 AwayScore = KicksGS->GetAwayScore();

			PlayFabSub->ReportMatchResultFromServer(
				HomePlayFabId,
				AwayPlayFabId,
				HomeScore,
				AwayScore,
				false
			);

			if (const UKicksGameInstance* KicksGI = Cast<UKicksGameInstance>(GI))
			{
				if (KicksGI->GetActiveMatchType() == EKicksMatchType::KicksArena && HomeScore != AwayScore)
				{
					const FString WinnerId = (HomeScore > AwayScore) ? HomePlayFabId : AwayPlayFabId;
					const FString LoserId = (HomeScore > AwayScore) ? AwayPlayFabId : HomePlayFabId;
					const FString EventWeekId = UKicksArenaSystem::GetCurrentEventWeekIdUtc(FDateTime::UtcNow());

					PlayFabSub->ReportArenaMatchResultFromServer(
						WinnerId,
						LoserId,
						EventWeekId,
						KicksGS->IsGoldenGoalActive()
					);
				}
			}
		}
	}
}

bool AKicksGameMode::RequestMatchPause(AKicksTeamPlayerController* RequestingPC)
{
	if (!HasAuthority() || !RequestingPC)
	{
		return false;
	}

	AKicksGameState* KicksGS = GetGameState<AKicksGameState>();
	AKicksPlayerState* KicksPS = RequestingPC->GetPlayerState<AKicksPlayerState>();
	if (!KicksGS || !KicksPS)
	{
		return false;
	}

	const EKicksTeamSide TeamSide = KicksPS->GetAssignedTeamSide();
	if (TeamSide == EKicksTeamSide::None || KicksPS->GetPausesRemaining() <= 0)
	{
		return false;
	}

	FKicksMatchPauseState PauseState = KicksGS->GetPauseState();
	if (PauseState.bIsPaused || PauseState.bPauseQueuedForNextStoppage)
	{
		return false;
	}

	const EKicksMatchPhase Phase = KicksGS->GetMatchPhase();
	const bool bIsImmediateStoppage = (Phase == EKicksMatchPhase::SetPiece
		|| Phase == EKicksMatchPhase::GoalScored
		|| Phase == EKicksMatchPhase::HalfTime
		|| Phase == EKicksMatchPhase::GoldenGoalPause);

	if (bIsImmediateStoppage)
	{
		if (!KicksPS->ConsumePause())
		{
			return false;
		}
		ActivateMatchPause(KicksGS, TeamSide, KicksPS);
		return true;
	}

	PauseState.RequestedByTeam = TeamSide;
	PauseState.bPauseQueuedForNextStoppage = true;
	KicksGS->SetPauseState(PauseState);
	return true;
}

void AKicksGameMode::ResumeFromMatchPause(AKicksTeamPlayerController* RequestingPC)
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

	FKicksMatchPauseState PauseState = KicksGS->GetPauseState();
	if (!PauseState.bIsPaused)
	{
		return;
	}

	if (RequestingPC)
	{
		const AKicksPlayerState* KicksPS = RequestingPC->GetPlayerState<AKicksPlayerState>();
		if (!KicksPS || KicksPS->GetAssignedTeamSide() != PauseState.RequestedByTeam)
		{
			return;
		}
	}

	ApplyPendingSubstitutionsForBothTeams(KicksGS);

	PauseState.bIsPaused = false;
	PauseState.RequestedByTeam = EKicksTeamSide::None;
	PauseState.RemainingSeconds = 0.0f;
	PauseState.bPauseQueuedForNextStoppage = false;
	PauseSyncAccumulator = 0.0f;
	KicksGS->SetPauseState(PauseState);

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().UnPauseTimer(HalfTimeTimerHandle);
		World->GetTimerManager().UnPauseTimer(GoalResetTimerHandle);
		World->GetTimerManager().UnPauseTimer(GoldenGoalTimerHandle);
	}

	KicksGS->SetMatchPhase(PhaseBeforePause);
}

bool AKicksGameMode::RequestQueueSubstitution(AKicksTeamPlayerController* RequestingPC, int32 OutSlotIndex, int32 BenchIndex)
{
	if (!HasAuthority() || !RequestingPC)
	{
		return false;
	}

	AKicksGameState* KicksGS = GetGameState<AKicksGameState>();
	AKicksPlayerState* KicksPS = RequestingPC->GetPlayerState<AKicksPlayerState>();
	if (!KicksGS || !KicksPS || KicksPS->GetSubstitutionsRemaining() <= 0)
	{
		return false;
	}

	AKicksTeamManager* TeamManager = KicksGS->GetTeamManager(KicksPS->GetAssignedTeamSide());
	if (!TeamManager || !TeamManager->QueueSubstitution(OutSlotIndex, BenchIndex))
	{
		return false;
	}

	if (KicksGS->GetPauseState().bIsPaused || KicksGS->GetMatchPhase() == EKicksMatchPhase::HalfTime)
	{
		TeamManager->ApplyQueuedSubstitutions(KicksPS);
	}

	return true;
}

AKicksPlayerState* AKicksGameMode::FindPlayerStateForTeam(const AKicksGameState* KicksGS, EKicksTeamSide TeamSide) const
{
	if (!KicksGS || TeamSide == EKicksTeamSide::None)
	{
		return nullptr;
	}

	for (APlayerState* PS : KicksGS->PlayerArray)
	{
		if (AKicksPlayerState* KicksPS = Cast<AKicksPlayerState>(PS))
		{
			if (KicksPS->GetAssignedTeamSide() == TeamSide)
			{
				return KicksPS;
			}
		}
	}
	return nullptr;
}

void AKicksGameMode::ActivateMatchPause(AKicksGameState* KicksGS, EKicksTeamSide RequestingTeam, AKicksPlayerState* RequestingPS)
{
	if (!KicksGS)
	{
		return;
	}

	PhaseBeforePause = KicksGS->GetMatchPhase();
	PauseSyncAccumulator = 0.0f;

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().PauseTimer(HalfTimeTimerHandle);
		World->GetTimerManager().PauseTimer(GoalResetTimerHandle);
		World->GetTimerManager().PauseTimer(GoldenGoalTimerHandle);
	}

	FKicksMatchPauseState PauseState;
	PauseState.bIsPaused = true;
	PauseState.RequestedByTeam = RequestingTeam;
	PauseState.RemainingSeconds = PauseMaxDurationSeconds;
	PauseState.bPauseQueuedForNextStoppage = false;
	KicksGS->SetPauseState(PauseState);
}

void AKicksGameMode::ApplyPendingSubstitutionsForBothTeams(AKicksGameState* KicksGS)
{
	if (!KicksGS)
	{
		return;
	}

	if (AKicksTeamManager* HomeManager = KicksGS->GetTeamManager(EKicksTeamSide::Home))
	{
		HomeManager->ApplyQueuedSubstitutions(FindPlayerStateForTeam(KicksGS, EKicksTeamSide::Home));
	}
	if (AKicksTeamManager* AwayManager = KicksGS->GetTeamManager(EKicksTeamSide::Away))
	{
		AwayManager->ApplyQueuedSubstitutions(FindPlayerStateForTeam(KicksGS, EKicksTeamSide::Away));
	}
}
