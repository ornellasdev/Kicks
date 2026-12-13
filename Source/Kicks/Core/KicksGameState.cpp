#include "Core/KicksGameState.h"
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
