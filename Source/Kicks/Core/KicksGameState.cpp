#include "Core/KicksGameState.h"
#include "Ball/KicksBall.h"
#include "Characters/KicksAthleteCharacter.h"
#include "Net/UnrealNetwork.h"

AKicksGameState::AKicksGameState()
{
	PrimaryActorTick.bCanEverTick = false;
}

void AKicksGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AKicksGameState, MatchPhase);
	DOREPLIFETIME(AKicksGameState, MatchBall);
	DOREPLIFETIME(AKicksGameState, HomeScore);
	DOREPLIFETIME(AKicksGameState, AwayScore);
	DOREPLIFETIME(AKicksGameState, MatchTimeSeconds);
}

void AKicksGameState::SetMatchPhase(EKicksMatchPhase NewPhase)
{
	if (HasAuthority())
	{
		MatchPhase = NewPhase;
	}
}

void AKicksGameState::SetMatchBall(AKicksBall* NewBall)
{
	if (HasAuthority())
	{
		MatchBall = NewBall;
	}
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
