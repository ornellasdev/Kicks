#include "Core/KicksPlayerState.h"
#include "Net/UnrealNetwork.h"

AKicksPlayerState::AKicksPlayerState()
{
	PrimaryActorTick.bCanEverTick = false;
}

void AKicksPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AKicksPlayerState, AssignedTeamSide);
	DOREPLIFETIME(AKicksPlayerState, KicksAccountId);
	DOREPLIFETIME(AKicksPlayerState, SubstitutionsRemaining);
	DOREPLIFETIME(AKicksPlayerState, PausesRemaining);
	DOREPLIFETIME(AKicksPlayerState, MatchGoals);
	DOREPLIFETIME(AKicksPlayerState, MatchShots);
	DOREPLIFETIME(AKicksPlayerState, MatchPasses);
	DOREPLIFETIME(AKicksPlayerState, MatchTacklesWon);
}

void AKicksPlayerState::SetAssignedTeamSide(EKicksTeamSide NewTeamSide)
{
	if (HasAuthority())
	{
		AssignedTeamSide = NewTeamSide;
	}
}

void AKicksPlayerState::SetKicksAccountId(const FString& NewAccountId)
{
	if (HasAuthority())
	{
		KicksAccountId = NewAccountId;
	}
}

bool AKicksPlayerState::ConsumeSubstitution()
{
	if (!HasAuthority() || SubstitutionsRemaining <= 0)
	{
		return false;
	}

	--SubstitutionsRemaining;
	return true;
}

bool AKicksPlayerState::ConsumePause()
{
	if (!HasAuthority() || PausesRemaining <= 0)
	{
		return false;
	}

	--PausesRemaining;
	return true;
}

void AKicksPlayerState::IncrementStatGoals(int32 Delta)
{
	if (HasAuthority())
	{
		MatchGoals += Delta;
	}
}

void AKicksPlayerState::IncrementStatShots(int32 Delta)
{
	if (HasAuthority())
	{
		MatchShots += Delta;
	}
}

void AKicksPlayerState::IncrementStatPasses(int32 Delta)
{
	if (HasAuthority())
	{
		MatchPasses += Delta;
	}
}

void AKicksPlayerState::IncrementStatTacklesWon(int32 Delta)
{
	if (HasAuthority())
	{
		MatchTacklesWon += Delta;
	}
}
