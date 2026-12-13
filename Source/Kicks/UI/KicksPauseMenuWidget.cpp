#include "UI/KicksPauseMenuWidget.h"
#include "Controllers/KicksTeamPlayerController.h"
#include "Core/KicksGameState.h"
#include "Core/KicksPlayerState.h"
#include "Engine/World.h"
#include "Tactics/KicksTeamManager.h"

void UKicksPauseMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (const UWorld* World = GetWorld())
	{
		if (AKicksGameState* KicksGS = World->GetGameState<AKicksGameState>())
		{
			CachedGameState = KicksGS;
			KicksGS->OnMatchPauseStateChanged.AddDynamic(this, &UKicksPauseMenuWidget::HandlePauseStateChanged);
			BP_OnPauseStateUpdated(KicksGS->GetPauseState());
		}
	}
}

void UKicksPauseMenuWidget::NativeDestruct()
{
	if (AKicksGameState* KicksGS = CachedGameState.Get())
	{
		KicksGS->OnMatchPauseStateChanged.RemoveDynamic(this, &UKicksPauseMenuWidget::HandlePauseStateChanged);
	}
	CachedGameState.Reset();

	Super::NativeDestruct();
}

void UKicksPauseMenuWidget::RequestSubstitution(int32 OutSlotIndex, int32 BenchIndex)
{
	if (AKicksTeamPlayerController* PC = Cast<AKicksTeamPlayerController>(GetOwningPlayer()))
	{
		PC->RequestSubstitution(OutSlotIndex, BenchIndex);
	}
}

void UKicksPauseMenuWidget::RequestResumeMatch()
{
	if (AKicksTeamPlayerController* PC = Cast<AKicksTeamPlayerController>(GetOwningPlayer()))
	{
		PC->RequestResumeMatch();
	}
}

int32 UKicksPauseMenuWidget::GetRemainingPauses() const
{
	if (const AKicksTeamPlayerController* PC = Cast<AKicksTeamPlayerController>(GetOwningPlayer()))
	{
		if (const AKicksPlayerState* KicksPS = PC->GetPlayerState<AKicksPlayerState>())
		{
			return KicksPS->GetPausesRemaining();
		}
	}
	return 0;
}

int32 UKicksPauseMenuWidget::GetRemainingSubstitutions() const
{
	if (const AKicksTeamPlayerController* PC = Cast<AKicksTeamPlayerController>(GetOwningPlayer()))
	{
		if (const AKicksPlayerState* KicksPS = PC->GetPlayerState<AKicksPlayerState>())
		{
			return KicksPS->GetSubstitutionsRemaining();
		}
	}
	return 0;
}

TArray<FKicksProceduralAthleteRecord> UKicksPauseMenuWidget::GetTeamBenchRoster() const
{
	if (const AKicksTeamManager* TeamManager = ResolvePlayerTeamManager())
	{
		return TeamManager->GetBenchRoster();
	}
	return TArray<FKicksProceduralAthleteRecord>();
}

TArray<AKicksAthleteCharacter*> UKicksPauseMenuWidget::GetTeamPitchRoster() const
{
	if (const AKicksTeamManager* TeamManager = ResolvePlayerTeamManager())
	{
		return TeamManager->GetRoster();
	}
	return TArray<AKicksAthleteCharacter*>();
}

AKicksTeamManager* UKicksPauseMenuWidget::ResolvePlayerTeamManager() const
{
	const AKicksGameState* KicksGS = CachedGameState.IsValid()
		? CachedGameState.Get()
		: (GetWorld() ? GetWorld()->GetGameState<AKicksGameState>() : nullptr);

	const AKicksTeamPlayerController* PC = Cast<AKicksTeamPlayerController>(GetOwningPlayer());
	const AKicksPlayerState* KicksPS = PC ? PC->GetPlayerState<AKicksPlayerState>() : nullptr;

	if (KicksGS && KicksPS)
	{
		return KicksGS->GetTeamManager(KicksPS->GetAssignedTeamSide());
	}
	return nullptr;
}

void UKicksPauseMenuWidget::HandlePauseStateChanged(const FKicksMatchPauseState& PauseState)
{
	BP_OnPauseStateUpdated(PauseState);
}
