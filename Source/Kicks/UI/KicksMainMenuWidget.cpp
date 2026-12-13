#include "UI/KicksMainMenuWidget.h"
#include "Engine/GameInstance.h"
#include "Match/KicksArenaSystem.h"
#include "Match/KicksRankedSystem.h"
#include "Misc/DateTime.h"
#include "Networking/KicksPlayFabSubsystem.h"

void UKicksMainMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UKicksPlayFabSubsystem* PlayFabSub = GI->GetSubsystem<UKicksPlayFabSubsystem>())
		{
			CachedPlayFab = PlayFabSub;
			PlayFabSub->OnProfileUpdated.AddDynamic(this, &UKicksMainMenuWidget::HandleProfileUpdated);
			PlayFabSub->OnMatchmakingStateChanged.AddDynamic(this, &UKicksMainMenuWidget::HandleMatchmakingChanged);
			PlayFabSub->OnArenaRunUpdated.AddDynamic(this, &UKicksMainMenuWidget::HandleArenaRunUpdated);

			RefreshMenuData();
		}
	}
}

void UKicksMainMenuWidget::NativeDestruct()
{
	if (UKicksPlayFabSubsystem* PlayFabSub = CachedPlayFab.Get())
	{
		PlayFabSub->OnProfileUpdated.RemoveDynamic(this, &UKicksMainMenuWidget::HandleProfileUpdated);
		PlayFabSub->OnMatchmakingStateChanged.RemoveDynamic(this, &UKicksMainMenuWidget::HandleMatchmakingChanged);
		PlayFabSub->OnArenaRunUpdated.RemoveDynamic(this, &UKicksMainMenuWidget::HandleArenaRunUpdated);
	}
	CachedPlayFab.Reset();

	Super::NativeDestruct();
}

void UKicksMainMenuWidget::RefreshMenuData()
{
	if (UKicksPlayFabSubsystem* PlayFabSub = CachedPlayFab.Get())
	{
		HandleProfileUpdated(PlayFabSub->GetCachedProfile());
		PlayFabSub->RequestArenaWeeklyStatus();
	}
}

void UKicksMainMenuWidget::StartRanked1v1(const FString& Region)
{
	if (UKicksPlayFabSubsystem* PlayFabSub = CachedPlayFab.Get())
	{
		PlayFabSub->StartRankedMatchmaking(Region);
	}
}

void UKicksMainMenuWidget::StartKicksArena(const FString& Region)
{
	if (UKicksPlayFabSubsystem* PlayFabSub = CachedPlayFab.Get())
	{
		PlayFabSub->StartArenaMatchmaking(Region);
	}
}

void UKicksMainMenuWidget::CancelMatchmaking()
{
	if (UKicksPlayFabSubsystem* PlayFabSub = CachedPlayFab.Get())
	{
		PlayFabSub->CancelMatchmaking();
	}
}

void UKicksMainMenuWidget::CreatePrivateLobby(const FKicksCustomMatchSettings& Settings)
{
	if (UKicksPlayFabSubsystem* PlayFabSub = CachedPlayFab.Get())
	{
		PlayFabSub->CreateCustomMatchLobby(Settings);
	}
}

void UKicksMainMenuWidget::JoinPrivateLobby(const FString& LobbyCode)
{
	if (UKicksPlayFabSubsystem* PlayFabSub = CachedPlayFab.Get())
	{
		PlayFabSub->JoinCustomMatchByCode(LobbyCode);
	}
}

void UKicksMainMenuWidget::HandleProfileUpdated(const FKicksPlayerProfile& Profile)
{
	const EKicksRankedDivision Div = UKicksRankedSystem::GetDivisionForMMR(Profile.MMR);
	BP_OnProfileRefreshed(Profile, Div);
}

void UKicksMainMenuWidget::HandleMatchmakingChanged(bool bIsSearching, const FString& StatusMessage, const FString& ServerAddress)
{
	BP_OnMatchmakingChanged(bIsSearching, StatusMessage, ServerAddress);
}

void UKicksMainMenuWidget::HandleArenaRunUpdated(bool bSuccess, const FKicksArenaWeeklyRun& Run, const FString& ErrorMessage)
{
	const bool bOpen = UKicksArenaSystem::IsArenaWeekendOpenUtc(FDateTime::UtcNow());
	BP_OnArenaStatusRefreshed(Run, bOpen);
}
