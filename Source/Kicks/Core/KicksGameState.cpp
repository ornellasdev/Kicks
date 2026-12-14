#include "Core/KicksGameState.h"
#include "Kicks.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWave.h"
#include "Ball/KicksBall.h"
#include "Characters/KicksAthleteCharacter.h"
#include "Match/KicksRefereeManager.h"
#include "Net/UnrealNetwork.h"
#include "Tactics/KicksTeamManager.h"

AKicksGameState::AKicksGameState()
{
	PrimaryActorTick.bCanEverTick = false;
}

void AKicksGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AKicksGameState, MatchPhase);
	DOREPLIFETIME(AKicksGameState, MatchBall);
	DOREPLIFETIME(AKicksGameState, HomeTeamManager);
	DOREPLIFETIME(AKicksGameState, AwayTeamManager);
	DOREPLIFETIME(AKicksGameState, RefereeManager);
	DOREPLIFETIME(AKicksGameState, HomeScore);
	DOREPLIFETIME(AKicksGameState, AwayScore);
	DOREPLIFETIME(AKicksGameState, MatchTimeSeconds);
	DOREPLIFETIME(AKicksGameState, CurrentHalf);
	DOREPLIFETIME(AKicksGameState, HalfDurationSeconds);
	DOREPLIFETIME(AKicksGameState, AddedStoppageSeconds);
	DOREPLIFETIME(AKicksGameState, LiveStats);
	DOREPLIFETIME(AKicksGameState, PauseState);
}

void AKicksGameState::Multicast_KickoffWhistle_Implementation()
{
	if (GetNetMode() == NM_DedicatedServer) return;
	if (auto* Sound = LoadObject<USoundWave>(nullptr, TEXT("/Game/Audio/S_KicksKickoff.S_KicksKickoff")))
	{
		UGameplayStatics::PlaySound2D(this, Sound, 0.48f);
		UE_LOG(LogKicks, Log, TEXT("Apito de saída (%.2f s)"), Sound->GetDuration());
	}
}

void AKicksGameState::SetMatchPhase(EKicksMatchPhase NewPhase)
{
	if (HasAuthority() && MatchPhase != NewPhase)
	{
		MatchPhase = NewPhase;
		OnMatchPhaseChanged.Broadcast(MatchPhase);
	}
}

void AKicksGameState::SetMatchBall(AKicksBall* NewBall)
{
	if (HasAuthority())
	{
		MatchBall = NewBall;
		OnMatchBallChanged.Broadcast(MatchBall);
	}
}

AKicksTeamManager* AKicksGameState::GetTeamManager(EKicksTeamSide TeamSide) const
{
	if (TeamSide == EKicksTeamSide::Home)
	{
		return HomeTeamManager;
	}
	if (TeamSide == EKicksTeamSide::Away)
	{
		return AwayTeamManager;
	}
	return nullptr;
}

void AKicksGameState::SetTeamManager(EKicksTeamSide TeamSide, AKicksTeamManager* Manager)
{
	if (!HasAuthority())
	{
		return;
	}

	if (TeamSide == EKicksTeamSide::Home)
	{
		HomeTeamManager = Manager;
	}
	else if (TeamSide == EKicksTeamSide::Away)
	{
		AwayTeamManager = Manager;
	}
}

void AKicksGameState::SetRefereeManager(AKicksRefereeManager* NewRefereeManager)
{
	if (HasAuthority())
	{
		RefereeManager = NewRefereeManager;
	}
}

void AKicksGameState::AdvanceMatchClock(float DeltaTime)
{
	if (!HasAuthority() || DeltaTime <= 0.0f)
	{
		return;
	}

	MatchTimeSeconds += DeltaTime;
	OnMatchClockUpdated.Broadcast(MatchTimeSeconds, CurrentHalf, AddedStoppageSeconds);
}

void AKicksGameState::SetMatchClockState(float NewTimeSeconds, EKicksMatchHalf NewHalf)
{
	if (!HasAuthority())
	{
		return;
	}

	MatchTimeSeconds = FMath::Max(0.0f, NewTimeSeconds);
	CurrentHalf = NewHalf;
	OnMatchClockUpdated.Broadcast(MatchTimeSeconds, CurrentHalf, AddedStoppageSeconds);
}

void AKicksGameState::AddStoppageSeconds(float Seconds)
{
	if (HasAuthority() && Seconds > 0.0f)
	{
		AddedStoppageSeconds += Seconds;
		OnMatchClockUpdated.Broadcast(MatchTimeSeconds, CurrentHalf, AddedStoppageSeconds);
	}
}

void AKicksGameState::ResetStoppageSeconds()
{
	if (HasAuthority())
	{
		AddedStoppageSeconds = 0.0f;
		OnMatchClockUpdated.Broadcast(MatchTimeSeconds, CurrentHalf, AddedStoppageSeconds);
	}
}

FString AKicksGameState::GetFormattedMatchClock() const
{
	const float SafeHalfDuration = FMath::Max(1.0f, HalfDurationSeconds);

	if (CurrentHalf == EKicksMatchHalf::GoldenGoal)
	{
		const float GoldenElapsed = FMath::Max(0.0f, MatchTimeSeconds - (SafeHalfDuration * 2.0f));
		const int32 TotalSeconds = FMath::Max(0, FMath::FloorToInt(GoldenElapsed));
		const int32 Minutes = TotalSeconds / 60;
		const int32 Seconds = TotalSeconds % 60;
		return FString::Printf(TEXT("GG %02d:%02d"), Minutes, Seconds);
	}

	const float VirtualSeconds = (MatchTimeSeconds / SafeHalfDuration) * (45.0f * 60.0f);
	const int32 TotalSeconds = FMath::Max(0, FMath::FloorToInt(VirtualSeconds));
	const int32 Minutes = TotalSeconds / 60;
	const int32 Seconds = TotalSeconds % 60;
	return FString::Printf(TEXT("%02d:%02d"), Minutes, Seconds);
}

void AKicksGameState::AddScore(EKicksTeamSide ScoringTeam, AKicksAthleteCharacter* Scorer)
{
	if (!HasAuthority())
	{
		return;
	}

	if (ScoringTeam == EKicksTeamSide::Home)
	{
		++HomeScore;
	}
	else if (ScoringTeam == EKicksTeamSide::Away)
	{
		++AwayScore;
	}
	else
	{
		return;
	}

	OnScoreChanged.Broadcast(HomeScore, AwayScore);
	OnGoalScored.Broadcast(ScoringTeam, Scorer);
}

void AKicksGameState::OnRep_Score()
{
	OnScoreChanged.Broadcast(HomeScore, AwayScore);
}

void AKicksGameState::OnRep_MatchPhase()
{
	OnMatchPhaseChanged.Broadcast(MatchPhase);
}

void AKicksGameState::OnRep_MatchBall()
{
	OnMatchBallChanged.Broadcast(MatchBall);
}

void AKicksGameState::RecordTeamShot(EKicksTeamSide TeamSide)
{
	if (!HasAuthority())
	{
		return;
	}

	if (TeamSide == EKicksTeamSide::Home)
	{
		++LiveStats.HomeShots;
	}
	else if (TeamSide == EKicksTeamSide::Away)
	{
		++LiveStats.AwayShots;
	}
	else
	{
		return;
	}

	OnLiveStatsUpdated.Broadcast(LiveStats);
}

void AKicksGameState::RecordTeamPass(EKicksTeamSide TeamSide)
{
	if (!HasAuthority())
	{
		return;
	}

	if (TeamSide == EKicksTeamSide::Home)
	{
		++LiveStats.HomePasses;
	}
	else if (TeamSide == EKicksTeamSide::Away)
	{
		++LiveStats.AwayPasses;
	}
	else
	{
		return;
	}

	OnLiveStatsUpdated.Broadcast(LiveStats);
}

void AKicksGameState::RecordTeamSave(EKicksTeamSide TeamSide)
{
	if (!HasAuthority())
	{
		return;
	}

	if (TeamSide == EKicksTeamSide::Home)
	{
		++LiveStats.HomeSaves;
	}
	else if (TeamSide == EKicksTeamSide::Away)
	{
		++LiveStats.AwaySaves;
	}
	else
	{
		return;
	}

	OnLiveStatsUpdated.Broadcast(LiveStats);
}

void AKicksGameState::AccumulatePossessionSample(EKicksTeamSide ControllingTeam, float DeltaTime)
{
	if (!HasAuthority() || DeltaTime <= 0.0f)
	{
		return;
	}

	if (ControllingTeam == EKicksTeamSide::Home)
	{
		HomePossessionAccumSec += DeltaTime;
	}
	else if (ControllingTeam == EKicksTeamSide::Away)
	{
		AwayPossessionAccumSec += DeltaTime;
	}
	else
	{
		return;
	}

	PossessionSyncAccumulator += DeltaTime;
	if (PossessionSyncAccumulator < 0.5f)
	{
		return;
	}
	PossessionSyncAccumulator = 0.0f;

	const float TotalPossession = HomePossessionAccumSec + AwayPossessionAccumSec;
	if (TotalPossession <= KINDA_SMALL_NUMBER)
	{
		return;
	}

	const float NewHomePct = FMath::RoundToFloat((HomePossessionAccumSec / TotalPossession) * 1000.0f) * 0.1f;
	const float NewAwayPct = FMath::Max(0.0f, 100.0f - NewHomePct);

	if (FMath::Abs(NewHomePct - LiveStats.HomePossessionPercent) >= 0.5f)
	{
		LiveStats.HomePossessionPercent = NewHomePct;
		LiveStats.AwayPossessionPercent = NewAwayPct;
		OnLiveStatsUpdated.Broadcast(LiveStats);
	}
}

void AKicksGameState::OnRep_LiveStats()
{
	OnLiveStatsUpdated.Broadcast(LiveStats);
}

void AKicksGameState::SetPauseState(const FKicksMatchPauseState& NewPauseState)
{
	if (!HasAuthority())
	{
		return;
	}

	PauseState = NewPauseState;
	OnMatchPauseStateChanged.Broadcast(PauseState);
}

void AKicksGameState::OnRep_PauseState()
{
	OnMatchPauseStateChanged.Broadcast(PauseState);
}
