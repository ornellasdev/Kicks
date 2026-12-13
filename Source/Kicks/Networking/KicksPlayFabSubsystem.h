#pragma once

#include "CoreMinimal.h"
#include "Core/KicksTypes.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "KicksPlayFabSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnKicksPlayFabLoginCompleted, bool, bSuccess, const FKicksPlayerProfile&, Profile, const FString&, ErrorMessage);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnKicksPlayerProfileUpdated, const FKicksPlayerProfile&, Profile);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnKicksAthleteRecruited, bool, bSuccess, const FKicksProceduralAthleteRecord&, Athlete, const FString&, ErrorMessage);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnKicksMarketActionCompleted, bool, bSuccess, const FString&, ActionName, const FString&, Message);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnKicksMatchmakingStateChanged, bool, bIsSearching, const FString&, StatusMessage, const FString&, ServerAddress);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnKicksCustomMatchReady, bool, bSuccess, const FKicksCustomMatchSettings&, Settings, const FString&, ServerAddress);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnKicksArenaRunUpdated, bool, bSuccess, const FKicksArenaWeeklyRun&, Run, const FString&, ErrorMessage);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnKicksArenaLeaderboardReceived, bool, bSuccess, const TArray<FKicksArenaLeaderboardEntry>&, Entries, const FString&, ErrorMessage);

/**
 * Subsistema de integração com Azure PlayFab (Login, Economy v2 KP/KC, MMR, Matchmaking,
 * Custom Matches) e disparo de Azure Functions ligadas ao Cartório Global Supabase.
 */
UCLASS(Config = Game)
class KICKS_API UKicksPlayFabSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Kicks|PlayFab|Auth")
	void LoginWithCustomId(const FString& CustomId);

	UFUNCTION(BlueprintCallable, Category = "Kicks|PlayFab|Athletes")
	void RequestRecruitProceduralAthlete(const FString& PackOrSourceId);

	UFUNCTION(BlueprintCallable, Category = "Kicks|PlayFab|Athletes")
	void RequestRespecAthlete(const FString& AthleteUuid, bool bPayWithKC, EKicksFieldRole PrimaryRole, const FKicksAthleteStats& NewStats);

	UFUNCTION(BlueprintCallable, Category = "Kicks|PlayFab|Market")
	void RequestCreateMarketListing(const FString& AthleteUuid, int32 PriceKP);

	UFUNCTION(BlueprintCallable, Category = "Kicks|PlayFab|Market")
	void RequestPurchaseMarketListing(const FString& ListingId);

	UFUNCTION(BlueprintCallable, Category = "Kicks|PlayFab|Matchmaking")
	void StartRankedMatchmaking(const FString& Region);

	UFUNCTION(BlueprintCallable, Category = "Kicks|PlayFab|Matchmaking")
	void CancelMatchmaking();

	UFUNCTION(BlueprintCallable, Category = "Kicks|Arena")
	void RequestArenaWeeklyStatus();

	UFUNCTION(BlueprintCallable, Category = "Kicks|Arena")
	void StartArenaMatchmaking(const FString& Region);

	UFUNCTION(BlueprintCallable, Category = "Kicks|Arena")
	void RequestProArenaTop500Leaderboard(const FString& EventWeekId);

	UFUNCTION(BlueprintCallable, Category = "Kicks|Arena|Server")
	void ReportArenaMatchResultFromServer(
		const FString& WinnerPlayFabId,
		const FString& LoserPlayFabId,
		const FString& EventWeekId,
		bool bDecidedByGoldenGoal
	);

	UFUNCTION(BlueprintPure, Category = "Kicks|Arena")
	const FKicksArenaWeeklyRun& GetCachedArenaRun() const { return CachedArenaRun; }

	UFUNCTION(BlueprintCallable, Category = "Kicks|PlayFab|CustomMatch")
	void CreateCustomMatchLobby(const FKicksCustomMatchSettings& Settings);

	UFUNCTION(BlueprintCallable, Category = "Kicks|PlayFab|CustomMatch")
	void JoinCustomMatchByCode(const FString& LobbyCode);

	UFUNCTION(BlueprintCallable, Category = "Kicks|PlayFab|Server")
	void ReportMatchResultFromServer(
		const FString& HomePlayFabId,
		const FString& AwayPlayFabId,
		int32 HomeScore,
		int32 AwayScore,
		bool bWasAbandoned
	);

	UFUNCTION(BlueprintPure, Category = "Kicks|PlayFab")
	bool IsLoggedIn() const { return bIsLoggedIn; }

	UFUNCTION(BlueprintPure, Category = "Kicks|PlayFab")
	const FKicksPlayerProfile& GetCachedProfile() const { return CachedProfile; }

	UPROPERTY(BlueprintAssignable, Category = "Kicks|PlayFab")
	FOnKicksPlayFabLoginCompleted OnLoginCompleted;

	UPROPERTY(BlueprintAssignable, Category = "Kicks|PlayFab")
	FOnKicksPlayerProfileUpdated OnProfileUpdated;

	UPROPERTY(BlueprintAssignable, Category = "Kicks|PlayFab")
	FOnKicksAthleteRecruited OnAthleteRecruited;

	UPROPERTY(BlueprintAssignable, Category = "Kicks|PlayFab")
	FOnKicksMarketActionCompleted OnMarketActionCompleted;

	UPROPERTY(BlueprintAssignable, Category = "Kicks|PlayFab")
	FOnKicksMatchmakingStateChanged OnMatchmakingStateChanged;

	UPROPERTY(BlueprintAssignable, Category = "Kicks|PlayFab")
	FOnKicksCustomMatchReady OnCustomMatchReady;

	UPROPERTY(BlueprintAssignable, Category = "Kicks|Arena")
	FOnKicksArenaRunUpdated OnArenaRunUpdated;

	UPROPERTY(BlueprintAssignable, Category = "Kicks|Arena")
	FOnKicksArenaLeaderboardReceived OnArenaLeaderboardReceived;

protected:
	UPROPERTY(Config, EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|PlayFab|Config")
	FString PlayFabTitleId;

	UPROPERTY(Config, EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|PlayFab|Config")
	FString AzureFunctionBaseUrl;

private:
	bool bIsLoggedIn = false;
	bool bIsSearchingMatch = false;
	FString ClientSessionTicket;
	FString EntityToken;
	FKicksPlayerProfile CachedProfile;
	FKicksArenaWeeklyRun CachedArenaRun;

	void ExecutePlayFabCloudFunction(
		const FString& FunctionName,
		const TSharedPtr<class FJsonObject>& FunctionParameter,
		TFunction<void(bool, const TSharedPtr<class FJsonObject>&, const FString&)> Callback
	);

	void SendJsonPost(
		const FString& Url,
		const TSharedPtr<class FJsonObject>& BodyObj,
		const FString& AuthHeaderName,
		const FString& AuthHeaderValue,
		TFunction<void(bool, const TSharedPtr<class FJsonObject>&, const FString&)> Callback
	);
};
