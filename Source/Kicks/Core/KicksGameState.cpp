#include "Core/KicksGameState.h"
#include "Ball/KicksBall.h"
#include "Characters/KicksAthleteCharacter.h"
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
