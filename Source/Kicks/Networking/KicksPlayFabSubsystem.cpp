#include "Networking/KicksPlayFabSubsystem.h"
#include "Characters/KicksAthleteGenerator.h"
#include "Core/KicksGameInstance.h"
#include "Dom/JsonObject.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "HttpModule.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"
#include "Kicks.h"
#include "Match/KicksArenaSystem.h"
#include "Misc/DateTime.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

void UKicksPlayFabSubsystem::LoginWithCustomId(const FString& CustomId)
{
	if (PlayFabTitleId.IsEmpty())
	{
		UE_LOG(LogKicks, Warning, TEXT("PlayFabTitleId nao configurado em DefaultGame.ini — iniciando sessao local de desenvolvimento."));
		bIsLoggedIn = true;
		CachedProfile = FKicksPlayerProfile();
		CachedProfile.PlayFabId = FString::Printf(TEXT("DEV_%s"), CustomId.IsEmpty() ? TEXT("LOCAL") : *CustomId);
		CachedProfile.DisplayName = CustomId.IsEmpty() ? TEXT("KicksDevPlayer") : CustomId;
		CachedProfile.BalanceKP = 1500;
		CachedProfile.BalanceKC = 0;
		CachedProfile.MMR = 1200;

		if (UKicksGameInstance* KicksGI = Cast<UKicksGameInstance>(GetGameInstance()))
		{
			KicksGI->SetCachedProfile(CachedProfile);
		}

		OnLoginCompleted.Broadcast(true, CachedProfile, FString());
		OnProfileUpdated.Broadcast(CachedProfile);
		return;
	}

	const TSharedPtr<FJsonObject> Body = MakeShared<FJsonObject>();
	Body->SetStringField(TEXT("TitleId"), PlayFabTitleId);
	Body->SetStringField(TEXT("CustomId"), CustomId);
	Body->SetBoolField(TEXT("CreateAccount"), true);

	const FString Url = FString::Printf(TEXT("https://%s.playfabapi.com/Client/LoginWithCustomID"), *PlayFabTitleId);
	TWeakObjectPtr<UKicksPlayFabSubsystem> WeakThis(this);

	SendJsonPost(Url, Body, FString(), FString(), [WeakThis, CustomId](bool bOk, const TSharedPtr<FJsonObject>& Json, const FString& ErrorMsg)
	{
		UKicksPlayFabSubsystem* Self = WeakThis.Get();
		if (!Self)
		{
			return;
		}

		if (!bOk || !Json.IsValid())
		{
			Self->bIsLoggedIn = false;
			Self->OnLoginCompleted.Broadcast(false, FKicksPlayerProfile(), ErrorMsg);
			return;
		}

		const TSharedPtr<FJsonObject>* DataObj = nullptr;
		if (Json->TryGetObjectField(TEXT("data"), DataObj) && DataObj && (*DataObj).IsValid())
		{
			(*DataObj)->TryGetStringField(TEXT("SessionTicket"), Self->ClientSessionTicket);
			(*DataObj)->TryGetStringField(TEXT("PlayFabId"), Self->CachedProfile.PlayFabId);

			const TSharedPtr<FJsonObject>* EntityTokenObj = nullptr;
			if ((*DataObj)->TryGetObjectField(TEXT("EntityToken"), EntityTokenObj) && EntityTokenObj && (*EntityTokenObj).IsValid())
			{
				(*EntityTokenObj)->TryGetStringField(TEXT("EntityToken"), Self->EntityToken);
			}
		}

		Self->bIsLoggedIn = !Self->CachedProfile.PlayFabId.IsEmpty();
		if (Self->CachedProfile.DisplayName.IsEmpty())
		{
			Self->CachedProfile.DisplayName = CustomId;
		}

		if (UKicksGameInstance* KicksGI = Cast<UKicksGameInstance>(Self->GetGameInstance()))
		{
			KicksGI->SetCachedProfile(Self->CachedProfile);
		}

		Self->OnLoginCompleted.Broadcast(Self->bIsLoggedIn, Self->CachedProfile, Self->bIsLoggedIn ? FString() : TEXT("PlayFabId ausente na resposta."));
		if (Self->bIsLoggedIn)
		{
			Self->OnProfileUpdated.Broadcast(Self->CachedProfile);
		}
	});
}

void UKicksPlayFabSubsystem::RequestRecruitProceduralAthlete(const FString& PackOrSourceId)
{
	if (PlayFabTitleId.IsEmpty())
	{
		const int32 Seed = FMath::Rand();
		const EKicksFieldRole PreviewRole = static_cast<EKicksFieldRole>(FMath::RandRange(1, 9));
		FKicksProceduralAthleteRecord Preview = UKicksAthleteGenerator::GenerateLocalPreviewAthlete(PreviewRole, Seed);
		Preview.OwnerPlayFabId = CachedProfile.PlayFabId;
		OnAthleteRecruited.Broadcast(true, Preview, FString());
		return;
	}

	const TSharedPtr<FJsonObject> Params = MakeShared<FJsonObject>();
	Params->SetStringField(TEXT("packOrSourceId"), PackOrSourceId);
	Params->SetStringField(TEXT("playFabId"), CachedProfile.PlayFabId);

	TWeakObjectPtr<UKicksPlayFabSubsystem> WeakThis(this);
	ExecutePlayFabCloudFunction(TEXT("RecruitUniqueAthlete"), Params, [WeakThis](bool bOk, const TSharedPtr<FJsonObject>& ResultJson, const FString& ErrorMsg)
	{
		UKicksPlayFabSubsystem* Self = WeakThis.Get();
		if (!Self)
		{
			return;
		}

		if (!bOk || !ResultJson.IsValid())
		{
			Self->OnAthleteRecruited.Broadcast(false, FKicksProceduralAthleteRecord(), ErrorMsg);
			return;
		}

		FKicksProceduralAthleteRecord Record;
		ResultJson->TryGetStringField(TEXT("athleteUuid"), Record.AthleteUuid);
		ResultJson->TryGetStringField(TEXT("dnaHash"), Record.DnaHash);
		ResultJson->TryGetStringField(TEXT("ownerPlayFabId"), Record.OwnerPlayFabId);
		ResultJson->TryGetStringField(TEXT("playFabItemId"), Record.PlayFabItemId);
		ResultJson->TryGetStringField(TEXT("fullName"), Record.FullName);
		ResultJson->TryGetStringField(TEXT("nationalityCode"), Record.NationalityCode);
		ResultJson->TryGetNumberField(TEXT("capPointsUsed"), Record.CapPointsUsed);

		Self->OnAthleteRecruited.Broadcast(true, Record, FString());
	});
}

void UKicksPlayFabSubsystem::RequestRespecAthlete(
	const FString& AthleteUuid,
	bool bPayWithKC,
	EKicksFieldRole PrimaryRole,
	const FKicksAthleteStats& NewStats)
{
	FString CapFailureReason;
	if (!UKicksAthleteGenerator::ValidateCompetitiveCap(NewStats, PrimaryRole, CapFailureReason))
	{
		OnMarketActionCompleted.Broadcast(false, TEXT("Respec"), CapFailureReason);
		return;
	}

	if (PlayFabTitleId.IsEmpty())
	{
		OnMarketActionCompleted.Broadcast(true, TEXT("Respec"), TEXT("Build atualizada localmente (Cap validado)."));
		return;
	}

	const TSharedPtr<FJsonObject> Params = MakeShared<FJsonObject>();
	Params->SetStringField(TEXT("athleteUuid"), AthleteUuid);
	Params->SetBoolField(TEXT("payWithKC"), bPayWithKC);
	Params->SetStringField(TEXT("primaryRole"), StaticEnum<EKicksFieldRole>()->GetNameStringByValue(static_cast<int64>(PrimaryRole)));
	const auto Stats = MakeShared<FJsonObject>();
	Stats->SetNumberField(TEXT("acceleration"), NewStats.Acceleration);
	Stats->SetNumberField(TEXT("sprintSpeed"), NewStats.SprintSpeed);
	Stats->SetNumberField(TEXT("runningAgility"), NewStats.RunningAgility);
	Stats->SetNumberField(TEXT("ballControl"), NewStats.BallControl);
	Stats->SetNumberField(TEXT("closeDribbling"), NewStats.CloseDribbling);
	Stats->SetNumberField(TEXT("balance"), NewStats.Balance);
	Stats->SetNumberField(TEXT("shortPassing"), NewStats.ShortPassing);
	Stats->SetNumberField(TEXT("longPassing"), NewStats.LongPassing);
	Stats->SetNumberField(TEXT("visionCurve"), NewStats.VisionCurve);
	Stats->SetNumberField(TEXT("finishing"), NewStats.Finishing);
	Stats->SetNumberField(TEXT("shotPower"), NewStats.ShotPower);
	Stats->SetNumberField(TEXT("composureLongShots"), NewStats.ComposureLongShots);
	Stats->SetNumberField(TEXT("standingTackle"), NewStats.StandingTackle);
	Stats->SetNumberField(TEXT("slidingTackle"), NewStats.SlidingTackle);
	Stats->SetNumberField(TEXT("interceptions"), NewStats.Interceptions);
	Stats->SetNumberField(TEXT("stamina"), NewStats.Stamina);
	Stats->SetNumberField(TEXT("strength"), NewStats.Strength);
	Stats->SetNumberField(TEXT("jumpingAerial"), NewStats.JumpingAerial);
	Stats->SetNumberField(TEXT("gkReflexes"), NewStats.GKReflexes);
	Stats->SetNumberField(TEXT("gkPositioning"), NewStats.GKPositioning);
	Stats->SetNumberField(TEXT("gkDivingReach"), NewStats.GKDivingReach);
	Stats->SetNumberField(TEXT("gkHandling"), NewStats.GKHandling);
	Stats->SetNumberField(TEXT("gkRushSpeed"), NewStats.GKRushSpeed);
	Stats->SetNumberField(TEXT("gkKicking"), NewStats.GKKicking);
	Params->SetObjectField(TEXT("stats"), Stats);

	TWeakObjectPtr<UKicksPlayFabSubsystem> WeakThis(this);
	ExecutePlayFabCloudFunction(TEXT("RespecAthleteBuild"), Params, [WeakThis](bool bOk, const TSharedPtr<FJsonObject>& ResultJson, const FString& ErrorMsg)
	{
		if (UKicksPlayFabSubsystem* Self = WeakThis.Get())
		{
			Self->OnMarketActionCompleted.Broadcast(bOk, TEXT("Respec"), bOk ? TEXT("Respec concluido com sucesso.") : ErrorMsg);
		}
	});
}

void UKicksPlayFabSubsystem::RequestCreateMarketListing(const FString& AthleteUuid, int32 PriceKP)
{
	if (PriceKP <= 0 || AthleteUuid.IsEmpty())
	{
		OnMarketActionCompleted.Broadcast(false, TEXT("CreateListing"), TEXT("Parametros invalidos para listagem."));
		return;
	}

	const TSharedPtr<FJsonObject> Params = MakeShared<FJsonObject>();
	Params->SetStringField(TEXT("athleteUuid"), AthleteUuid);
	Params->SetNumberField(TEXT("priceKP"), PriceKP);

	TWeakObjectPtr<UKicksPlayFabSubsystem> WeakThis(this);
	ExecutePlayFabCloudFunction(TEXT("CreateMarketListing"), Params, [WeakThis](bool bOk, const TSharedPtr<FJsonObject>& ResultJson, const FString& ErrorMsg)
	{
		if (UKicksPlayFabSubsystem* Self = WeakThis.Get())
		{
			Self->OnMarketActionCompleted.Broadcast(bOk, TEXT("CreateListing"), bOk ? TEXT("Atleta listado no Mercado.") : ErrorMsg);
		}
	});
}

void UKicksPlayFabSubsystem::RequestPurchaseMarketListing(const FString& ListingId)
{
	if (ListingId.IsEmpty())
	{
		OnMarketActionCompleted.Broadcast(false, TEXT("PurchaseListing"), TEXT("ListingId invalido."));
		return;
	}

	const TSharedPtr<FJsonObject> Params = MakeShared<FJsonObject>();
	Params->SetStringField(TEXT("listingId"), ListingId);
	Params->SetStringField(TEXT("buyerPlayFabId"), CachedProfile.PlayFabId);

	TWeakObjectPtr<UKicksPlayFabSubsystem> WeakThis(this);
	ExecutePlayFabCloudFunction(TEXT("PurchaseMarketListing"), Params, [WeakThis](bool bOk, const TSharedPtr<FJsonObject>& ResultJson, const FString& ErrorMsg)
	{
		if (UKicksPlayFabSubsystem* Self = WeakThis.Get())
		{
			Self->OnMarketActionCompleted.Broadcast(bOk, TEXT("PurchaseListing"), bOk ? TEXT("Transferencia concluida no Cartorio e PlayFab.") : ErrorMsg);
		}
	});
}

void UKicksPlayFabSubsystem::StartRankedMatchmaking(const FString& Region)
{
	bIsSearchingMatch = true;
	const FString Msg = FString::Printf(TEXT("Buscando partida Ranked 1v1 (%s | MMR %d)..."), *Region, CachedProfile.MMR);
	OnMatchmakingStateChanged.Broadcast(true, Msg, FString());
}

void UKicksPlayFabSubsystem::CancelMatchmaking()
{
	if (!bIsSearchingMatch)
	{
		return;
	}

	bIsSearchingMatch = false;
	OnMatchmakingStateChanged.Broadcast(false, TEXT("Busca cancelada."), FString());
}

namespace KicksArenaJsonHelpers
{
	static EKicksArenaLeague ParseLeague(const FString& LeagueStr)
	{
		if (LeagueStr.Equals(TEXT("silver"), ESearchCase::IgnoreCase))
		{
			return EKicksArenaLeague::Silver;
		}
		if (LeagueStr.Equals(TEXT("gold"), ESearchCase::IgnoreCase))
		{
			return EKicksArenaLeague::Gold;
		}
		if (LeagueStr.Equals(TEXT("elite"), ESearchCase::IgnoreCase))
		{
			return EKicksArenaLeague::Elite;
		}
		if (LeagueStr.Equals(TEXT("pro_arena"), ESearchCase::IgnoreCase))
		{
			return EKicksArenaLeague::ProArena;
		}
		return EKicksArenaLeague::Bronze;
	}

	static EKicksArenaRunStatus ParseRunStatus(const FString& StatusStr)
	{
		if (StatusStr.Equals(TEXT("completed_promoted"), ESearchCase::IgnoreCase))
		{
			return EKicksArenaRunStatus::CompletedPromoted;
		}
		if (StatusStr.Equals(TEXT("eliminated"), ESearchCase::IgnoreCase))
		{
			return EKicksArenaRunStatus::Eliminated;
		}
		if (StatusStr.Equals(TEXT("active"), ESearchCase::IgnoreCase))
		{
			return EKicksArenaRunStatus::Active;
		}
		return EKicksArenaRunStatus::NotStarted;
	}
}

void UKicksPlayFabSubsystem::RequestArenaWeeklyStatus()
{
	const FDateTime NowUtc = FDateTime::UtcNow();
	const FString WeekId = UKicksArenaSystem::GetCurrentEventWeekIdUtc(NowUtc);

	if (PlayFabTitleId.IsEmpty())
	{
		if (CachedArenaRun.EventWeekId != WeekId)
		{
			const EKicksArenaLeague StartingLeague = (CachedArenaRun.EventWeekId.IsEmpty())
				? EKicksArenaLeague::Bronze
				: CachedArenaRun.NextWeekLeague;
			CachedArenaRun = UKicksArenaSystem::CreateInitialWeeklyRun(WeekId, StartingLeague);
		}

		if (UKicksGameInstance* KicksGI = Cast<UKicksGameInstance>(GetGameInstance()))
		{
			KicksGI->SetCachedArenaRun(CachedArenaRun);
		}

		OnArenaRunUpdated.Broadcast(true, CachedArenaRun, FString());
		return;
	}

	const TSharedPtr<FJsonObject> Params = MakeShared<FJsonObject>();
	Params->SetStringField(TEXT("playFabId"), CachedProfile.PlayFabId);
	Params->SetStringField(TEXT("eventWeekId"), WeekId);

	TWeakObjectPtr<UKicksPlayFabSubsystem> WeakThis(this);
	ExecutePlayFabCloudFunction(TEXT("GetKicksArenaStatus"), Params, [WeakThis, WeekId](bool bOk, const TSharedPtr<FJsonObject>& ResultJson, const FString& ErrorMsg)
	{
		UKicksPlayFabSubsystem* Self = WeakThis.Get();
		if (!Self)
		{
			return;
		}

		if (!bOk || !ResultJson.IsValid())
		{
			Self->OnArenaRunUpdated.Broadcast(false, Self->CachedArenaRun, ErrorMsg);
			return;
		}

		FKicksArenaWeeklyRun ParsedRun;
		ParsedRun.EventWeekId = WeekId;

		FString LeagueStr;
		if (ResultJson->TryGetStringField(TEXT("league"), LeagueStr))
		{
			ParsedRun.CurrentLeague = KicksArenaJsonHelpers::ParseLeague(LeagueStr);
		}

		FString NextLeagueStr;
		if (ResultJson->TryGetStringField(TEXT("nextWeekLeague"), NextLeagueStr))
		{
			ParsedRun.NextWeekLeague = KicksArenaJsonHelpers::ParseLeague(NextLeagueStr);
		}

		FString StatusStr;
		if (ResultJson->TryGetStringField(TEXT("status"), StatusStr))
		{
			ParsedRun.Status = KicksArenaJsonHelpers::ParseRunStatus(StatusStr);
		}

		ResultJson->TryGetNumberField(TEXT("subdivisionIndex"), ParsedRun.CurrentSubdivisionIndex);
		ResultJson->TryGetNumberField(TEXT("winsInSubdivision"), ParsedRun.WinsInCurrentSubdivision);
		ResultJson->TryGetNumberField(TEXT("attemptsUsed"), ParsedRun.AttemptsUsed);
		ResultJson->TryGetNumberField(TEXT("maxAttempts"), ParsedRun.MaxAttempts);
		ResultJson->TryGetNumberField(TEXT("totalWins"), ParsedRun.TotalWins);
		ResultJson->TryGetNumberField(TEXT("totalLosses"), ParsedRun.TotalLosses);
		ResultJson->TryGetBoolField(TEXT("rewardsClaimed"), ParsedRun.bRewardsClaimed);

		Self->CachedArenaRun = ParsedRun;
		if (UKicksGameInstance* KicksGI = Cast<UKicksGameInstance>(Self->GetGameInstance()))
		{
			KicksGI->SetCachedArenaRun(ParsedRun);
		}

		Self->OnArenaRunUpdated.Broadcast(true, ParsedRun, FString());
	});
}

void UKicksPlayFabSubsystem::StartArenaMatchmaking(const FString& Region)
{
	const FDateTime NowUtc = FDateTime::UtcNow();
	if (!PlayFabTitleId.IsEmpty() && !UKicksArenaSystem::IsArenaWeekendOpenUtc(NowUtc))
	{
		OnMatchmakingStateChanged.Broadcast(false, TEXT("Kicks Arena disponivel apenas de Sexta 09:00 UTC a Segunda 09:00 UTC."), FString());
		return;
	}

	if (!UKicksArenaSystem::CanPlayAnotherArenaMatch(CachedArenaRun))
	{
		OnMatchmakingStateChanged.Broadcast(false, TEXT("Sua participacao semanal no Kicks Arena ja foi encerrada. Volte na proxima semana!"), FString());
		return;
	}

	if (UKicksGameInstance* KicksGI = Cast<UKicksGameInstance>(GetGameInstance()))
	{
		KicksGI->SetActiveMatchType(EKicksMatchType::KicksArena);
	}

	bIsSearchingMatch = true;
	const FKicksArenaLeagueRule Rule = UKicksArenaSystem::GetLeagueRule(CachedArenaRun.CurrentLeague);
	const FString QueueModeLabel = Rule.bUsesMMRMatchmaking
		? FString::Printf(TEXT("MMR %d - Bronze"), CachedProfile.MMR)
		: TEXT("Pool da Liga");

	const FString Msg = FString::Printf(TEXT("Buscando partida Kicks Arena (%s | %s)..."), *Region, *QueueModeLabel);
	OnMatchmakingStateChanged.Broadcast(true, Msg, FString());
}

void UKicksPlayFabSubsystem::RequestProArenaTop500Leaderboard(const FString& EventWeekId)
{
	const FString TargetWeek = EventWeekId.IsEmpty()
		? UKicksArenaSystem::GetCurrentEventWeekIdUtc(FDateTime::UtcNow())
		: EventWeekId;

	if (PlayFabTitleId.IsEmpty())
	{
		TArray<FKicksArenaLeaderboardEntry> DevEntries;
		if (CachedArenaRun.CurrentLeague == EKicksArenaLeague::ProArena && CachedArenaRun.TotalWins > 0)
		{
			FKicksArenaLeaderboardEntry SelfEntry;
			SelfEntry.Rank = 1;
			SelfEntry.PlayFabId = CachedProfile.PlayFabId;
			SelfEntry.DisplayName = CachedProfile.DisplayName;
			SelfEntry.ProArenaWins = CachedArenaRun.TotalWins;
			SelfEntry.ProArenaLosses = CachedArenaRun.TotalLosses;
			DevEntries.Add(SelfEntry);
		}
		OnArenaLeaderboardReceived.Broadcast(true, DevEntries, FString());
		return;
	}

	const TSharedPtr<FJsonObject> Params = MakeShared<FJsonObject>();
	Params->SetStringField(TEXT("eventWeekId"), TargetWeek);
	Params->SetNumberField(TEXT("limit"), 500);

	TWeakObjectPtr<UKicksPlayFabSubsystem> WeakThis(this);
	ExecutePlayFabCloudFunction(TEXT("GetProArenaTop500Leaderboard"), Params, [WeakThis](bool bOk, const TSharedPtr<FJsonObject>& ResultJson, const FString& ErrorMsg)
	{
		UKicksPlayFabSubsystem* Self = WeakThis.Get();
		if (!Self)
		{
			return;
		}

		if (!bOk || !ResultJson.IsValid())
		{
			Self->OnArenaLeaderboardReceived.Broadcast(false, TArray<FKicksArenaLeaderboardEntry>(), ErrorMsg);
			return;
		}

		TArray<FKicksArenaLeaderboardEntry> Entries;
		const TArray<TSharedPtr<FJsonValue>>* RowsArray = nullptr;
		if (ResultJson->TryGetArrayField(TEXT("entries"), RowsArray) && RowsArray)
		{
			for (const TSharedPtr<FJsonValue>& Val : *RowsArray)
			{
				const TSharedPtr<FJsonObject> RowObj = Val.IsValid() ? Val->AsObject() : nullptr;
				if (!RowObj.IsValid())
				{
					continue;
				}

				FKicksArenaLeaderboardEntry Entry;
				RowObj->TryGetNumberField(TEXT("rank"), Entry.Rank);
				RowObj->TryGetStringField(TEXT("playFabId"), Entry.PlayFabId);
				RowObj->TryGetStringField(TEXT("displayName"), Entry.DisplayName);
				RowObj->TryGetNumberField(TEXT("wins"), Entry.ProArenaWins);
				RowObj->TryGetNumberField(TEXT("losses"), Entry.ProArenaLosses);
				Entries.Add(Entry);
			}
		}

		Self->OnArenaLeaderboardReceived.Broadcast(true, Entries, FString());
	});
}

void UKicksPlayFabSubsystem::ReportArenaMatchResultFromServer(
	const FString& WinnerPlayFabId,
	const FString& LoserPlayFabId,
	const FString& EventWeekId,
	bool bDecidedByGoldenGoal)
{
	const UWorld* World = GetWorld();
	if (!World || World->GetNetMode() == NM_Client)
	{
		return;
	}

	if (PlayFabTitleId.IsEmpty() || AzureFunctionBaseUrl.IsEmpty())
	{
		UE_LOG(LogKicks, Log, TEXT("ReportArenaMatchResultFromServer (local): Week=%s Winner=%s Loser=%s GoldenGoal=%d"),
			*EventWeekId, *WinnerPlayFabId, *LoserPlayFabId, bDecidedByGoldenGoal ? 1 : 0);

		if (CachedProfile.PlayFabId == WinnerPlayFabId || CachedProfile.PlayFabId == LoserPlayFabId)
		{
			const bool bLocalPlayerWon = (CachedProfile.PlayFabId == WinnerPlayFabId);
			if (CachedArenaRun.EventWeekId != EventWeekId)
			{
				CachedArenaRun = UKicksArenaSystem::CreateInitialWeeklyRun(EventWeekId, EKicksArenaLeague::Bronze);
			}
			CachedArenaRun = UKicksArenaSystem::ApplyMatchResult(CachedArenaRun, bLocalPlayerWon);
			if (UKicksGameInstance* KicksGI = Cast<UKicksGameInstance>(GetGameInstance()))
			{
				KicksGI->SetCachedArenaRun(CachedArenaRun);
			}
			OnArenaRunUpdated.Broadcast(true, CachedArenaRun, FString());
		}
		return;
	}

	const TSharedPtr<FJsonObject> Body = MakeShared<FJsonObject>();
	Body->SetStringField(TEXT("winnerPlayFabId"), WinnerPlayFabId);
	Body->SetStringField(TEXT("loserPlayFabId"), LoserPlayFabId);
	Body->SetStringField(TEXT("eventWeekId"), EventWeekId);
	Body->SetBoolField(TEXT("decidedByGoldenGoal"), bDecidedByGoldenGoal);

	const FString Url = FString::Printf(TEXT("%s/api/ReportArenaMatchResult"), *AzureFunctionBaseUrl);
	const FString FunctionKey = World->GetNetMode() == NM_DedicatedServer
		? FPlatformMisc::GetEnvironmentVariable(TEXT("KICKS_AZURE_FUNCTION_KEY")) : FString();
	SendJsonPost(Url, Body, TEXT("x-functions-key"), FunctionKey, [](bool bOk, const TSharedPtr<FJsonObject>&, const FString& ErrorMsg)
	{
		if (!bOk)
		{
			UE_LOG(LogKicks, Warning, TEXT("Falha ao reportar partida Kicks Arena ao backend: %s"), *ErrorMsg);
		}
	});
}

void UKicksPlayFabSubsystem::CreateCustomMatchLobby(const FKicksCustomMatchSettings& Settings)
{
	FKicksCustomMatchSettings CreatedSettings = Settings;
	if (CreatedSettings.LobbyCode.IsEmpty())
	{
		CreatedSettings.LobbyCode = FString::Printf(TEXT("KICKS-%04d"), FMath::RandRange(1000, 9999));
	}

	if (UKicksGameInstance* KicksGI = Cast<UKicksGameInstance>(GetGameInstance()))
	{
		KicksGI->SetActiveMatchType(EKicksMatchType::CustomMatch);
		KicksGI->SetActiveCustomMatchSettings(CreatedSettings);
	}

	OnCustomMatchReady.Broadcast(true, CreatedSettings, TEXT("127.0.0.1:7777"));
}

void UKicksPlayFabSubsystem::JoinCustomMatchByCode(const FString& LobbyCode)
{
	if (LobbyCode.IsEmpty())
	{
		OnCustomMatchReady.Broadcast(false, FKicksCustomMatchSettings(), FString());
		return;
	}

	FKicksCustomMatchSettings JoinedSettings;
	JoinedSettings.LobbyCode = LobbyCode;

	if (UKicksGameInstance* KicksGI = Cast<UKicksGameInstance>(GetGameInstance()))
	{
		KicksGI->SetActiveMatchType(EKicksMatchType::CustomMatch);
		KicksGI->SetActiveCustomMatchSettings(JoinedSettings);
	}

	OnCustomMatchReady.Broadcast(true, JoinedSettings, TEXT("127.0.0.1:7777"));
}

void UKicksPlayFabSubsystem::ReportMatchResultFromServer(
	const FString& HomePlayFabId,
	const FString& AwayPlayFabId,
	int32 HomeScore,
	int32 AwayScore,
	bool bWasAbandoned)
{
	const UWorld* World = GetWorld();
	if (!World || World->GetNetMode() == NM_Client)
	{
		return;
	}

	if (PlayFabTitleId.IsEmpty() || AzureFunctionBaseUrl.IsEmpty())
	{
		UE_LOG(LogKicks, Log, TEXT("ReportMatchResultFromServer (local): %s (%d) vs %s (%d), Abandoned=%d"),
			*HomePlayFabId, HomeScore, *AwayPlayFabId, AwayScore, bWasAbandoned ? 1 : 0);
		return;
	}

	const TSharedPtr<FJsonObject> Body = MakeShared<FJsonObject>();
	Body->SetStringField(TEXT("homePlayFabId"), HomePlayFabId);
	Body->SetStringField(TEXT("awayPlayFabId"), AwayPlayFabId);
	Body->SetNumberField(TEXT("homeScore"), HomeScore);
	Body->SetNumberField(TEXT("awayScore"), AwayScore);
	Body->SetBoolField(TEXT("wasAbandoned"), bWasAbandoned);

	const FString Url = FString::Printf(TEXT("%s/api/ReportMatchResult"), *AzureFunctionBaseUrl);
	const FString FunctionKey = World->GetNetMode() == NM_DedicatedServer
		? FPlatformMisc::GetEnvironmentVariable(TEXT("KICKS_AZURE_FUNCTION_KEY")) : FString();
	SendJsonPost(Url, Body, TEXT("x-functions-key"), FunctionKey, [](bool bOk, const TSharedPtr<FJsonObject>&, const FString& ErrorMsg)
	{
		if (!bOk)
		{
			UE_LOG(LogKicks, Warning, TEXT("Falha ao reportar resultado ao backend: %s"), *ErrorMsg);
		}
	});
}

void UKicksPlayFabSubsystem::ExecutePlayFabCloudFunction(
	const FString& FunctionName,
	const TSharedPtr<FJsonObject>& FunctionParameter,
	TFunction<void(bool, const TSharedPtr<FJsonObject>&, const FString&)> Callback)
{
	if (PlayFabTitleId.IsEmpty() || EntityToken.IsEmpty())
	{
		Callback(false, nullptr, TEXT("Sessao PlayFab nao inicializada."));
		return;
	}

	const TSharedPtr<FJsonObject> Body = MakeShared<FJsonObject>();
	Body->SetStringField(TEXT("FunctionName"), FunctionName);
	if (FunctionParameter.IsValid())
	{
		Body->SetObjectField(TEXT("FunctionParameter"), FunctionParameter);
	}
	Body->SetBoolField(TEXT("GeneratePlayStreamEvent"), true);

	const FString Url = FString::Printf(TEXT("https://%s.playfabapi.com/CloudScript/ExecuteFunction"), *PlayFabTitleId);
	SendJsonPost(Url, Body, TEXT("X-EntityToken"), EntityToken, [Callback](bool bOk, const TSharedPtr<FJsonObject>& Json, const FString& ErrorMsg)
	{
		if (!bOk || !Json.IsValid())
		{
			Callback(false, nullptr, ErrorMsg);
			return;
		}

		const TSharedPtr<FJsonObject>* DataObj = nullptr;
		const TSharedPtr<FJsonObject>* FnResultObj = nullptr;
		if (Json->TryGetObjectField(TEXT("data"), DataObj) && DataObj && (*DataObj).IsValid()
			&& (*DataObj)->TryGetObjectField(TEXT("FunctionResult"), FnResultObj) && FnResultObj && (*FnResultObj).IsValid())
		{
			Callback(true, *FnResultObj, FString());
			return;
		}

		Callback(false, nullptr, TEXT("PlayFab não retornou FunctionResult."));
	});
}

void UKicksPlayFabSubsystem::SendJsonPost(
	const FString& Url,
	const TSharedPtr<FJsonObject>& BodyObj,
	const FString& AuthHeaderName,
	const FString& AuthHeaderValue,
	TFunction<void(bool, const TSharedPtr<FJsonObject>&, const FString&)> Callback)
{
	FString BodyString;
	const TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&BodyString);
	FJsonSerializer::Serialize(BodyObj.ToSharedRef(), Writer);

	TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request = FHttpModule::Get().CreateRequest();
	Request->SetURL(Url);
	Request->SetVerb(TEXT("POST"));
	Request->SetHeader(TEXT("Content-Type"), TEXT("application/json"));
	if (!AuthHeaderName.IsEmpty() && !AuthHeaderValue.IsEmpty())
	{
		Request->SetHeader(AuthHeaderName, AuthHeaderValue);
	}
	Request->SetContentAsString(BodyString);

	Request->OnProcessRequestComplete().BindLambda([Callback](FHttpRequestPtr, FHttpResponsePtr Response, bool bConnectedSuccessfully)
	{
		if (!bConnectedSuccessfully || !Response.IsValid())
		{
			Callback(false, nullptr, TEXT("Falha de conexao HTTP."));
			return;
		}

		const int32 StatusCode = Response->GetResponseCode();
		TSharedPtr<FJsonObject> ParsedJson;
		const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Response->GetContentAsString());
		FJsonSerializer::Deserialize(Reader, ParsedJson);

		if (StatusCode < 200 || StatusCode >= 300)
		{
			FString ErrorMsg = FString::Printf(TEXT("HTTP %d"), StatusCode);
			if (ParsedJson.IsValid())
			{
				ParsedJson->TryGetStringField(TEXT("errorMessage"), ErrorMsg);
			}
			Callback(false, ParsedJson, ErrorMsg);
			return;
		}

		Callback(true, ParsedJson, FString());
	});

	Request->ProcessRequest();
}
