#include "Core/KicksGameState.h"
#include "Ball/KicksBall.h"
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
