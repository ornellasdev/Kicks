#include "UI/KicksArenaHubWidget.h"
#include "Engine/GameInstance.h"
#include "Match/KicksArenaSystem.h"
#include "Misc/DateTime.h"
#include "Networking/KicksPlayFabSubsystem.h"

void UKicksArenaHubWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UKicksPlayFabSubsystem* PlayFabSub = GI->GetSubsystem<UKicksPlayFabSubsystem>())
		{
			CachedPlayFab = PlayFabSub;
			PlayFabSub->OnArenaRunUpdated.AddDynamic(this, &UKicksArenaHubWidget::HandleArenaRunUpdated);
			PlayFabSub->OnArenaLeaderboardReceived.AddDynamic(this, &UKicksArenaHubWidget::HandleLeaderboardReceived);

			RefreshArenaHub();
		}
	}
}

void UKicksArenaHubWidget::NativeDestruct()
{
	if (UKicksPlayFabSubsystem* PlayFabSub = CachedPlayFab.Get())
	{
		PlayFabSub->OnArenaRunUpdated.RemoveDynamic(this, &UKicksArenaHubWidget::HandleArenaRunUpdated);
		PlayFabSub->OnArenaLeaderboardReceived.RemoveDynamic(this, &UKicksArenaHubWidget::HandleLeaderboardReceived);
	}
	CachedPlayFab.Reset();

	Super::NativeDestruct();
}

void UKicksArenaHubWidget::RefreshArenaHub()
{
	if (UKicksPlayFabSubsystem* PlayFabSub = CachedPlayFab.Get())
	{
		PlayFabSub->RequestArenaWeeklyStatus();
	}
}

void UKicksArenaHubWidget::QueueArenaMatch(const FString& Region)
{
	if (UKicksPlayFabSubsystem* PlayFabSub = CachedPlayFab.Get())
	{
		PlayFabSub->StartArenaMatchmaking(Region);
	}
}

void UKicksArenaHubWidget::RefreshProArenaTop500()
{
	if (UKicksPlayFabSubsystem* PlayFabSub = CachedPlayFab.Get())
	{
		PlayFabSub->RequestProArenaTop500Leaderboard(PlayFabSub->GetCachedArenaRun().EventWeekId);
	}
}

FKicksArenaRewardSummary UKicksArenaHubWidget::GetCurrentRewardPreview(int32 ProArenaRank) const
{
	if (const UKicksPlayFabSubsystem* PlayFabSub = CachedPlayFab.Get())
	{
		return UKicksArenaSystem::CalculateRewardSummary(PlayFabSub->GetCachedArenaRun(), ProArenaRank);
	}
	return FKicksArenaRewardSummary();
}

int32 UKicksArenaHubWidget::GetRemainingWinsToPromote() const
{
	if (const UKicksPlayFabSubsystem* PlayFabSub = CachedPlayFab.Get())
	{
		return UKicksArenaSystem::GetRemainingWinsNeededToPromote(PlayFabSub->GetCachedArenaRun());
	}
	return 0;
}

bool UKicksArenaHubWidget::IsEventCurrentlyOpen() const
{
	return UKicksArenaSystem::IsArenaWeekendOpenUtc(FDateTime::UtcNow());
}

void UKicksArenaHubWidget::HandleArenaRunUpdated(bool bSuccess, const FKicksArenaWeeklyRun& Run, const FString& ErrorMessage)
{
	const FKicksArenaLeagueRule Rule = UKicksArenaSystem::GetLeagueRule(Run.CurrentLeague);
	const FKicksArenaRewardSummary Preview = UKicksArenaSystem::CalculateRewardSummary(Run, 0);
	BP_OnArenaRunDisplayed(Run, Rule, Preview);
}

void UKicksArenaHubWidget::HandleLeaderboardReceived(bool bSuccess, const TArray<FKicksArenaLeaderboardEntry>& Entries, const FString& ErrorMessage)
{
	if (bSuccess)
	{
		BP_OnTop500LeaderboardUpdated(Entries);
	}
}
