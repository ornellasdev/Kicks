#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Core/KicksTypes.h"
#include "KicksMainMenuWidget.generated.h"

class UKicksPlayFabSubsystem;

/**
 * Widget base do Menu Principal do KICKS (alinhado ao Brand Guide v2.0):
 * - Exibe saldo KP/KC, divisão Ranked atual, status do Kicks Arena e fila de matchmaking.
 * - Aciona Ranked 1v1, Kicks Arena, Kicks Training e Partidas Privadas (Custom Matches).
 */
UCLASS()
class KICKS_API UKicksMainMenuWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Kicks|UI|Menu")
	void RefreshMenuData();

	UFUNCTION(BlueprintCallable, Category = "Kicks|UI|Menu")
	void StartRanked1v1(const FString& Region = TEXT("SouthAmerica"));

	UFUNCTION(BlueprintCallable, Category = "Kicks|UI|Menu")
	void StartKicksArena(const FString& Region = TEXT("SouthAmerica"));

	UFUNCTION(BlueprintCallable, Category = "Kicks|UI|Menu")
	void CancelMatchmaking();

	UFUNCTION(BlueprintCallable, Category = "Kicks|UI|Menu")
	void CreatePrivateLobby(const FKicksCustomMatchSettings& Settings);

	UFUNCTION(BlueprintCallable, Category = "Kicks|UI|Menu")
	void JoinPrivateLobby(const FString& LobbyCode);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UFUNCTION(BlueprintImplementableEvent, Category = "Kicks|UI|Menu|Events")
	void BP_OnProfileRefreshed(const FKicksPlayerProfile& Profile, EKicksRankedDivision Division);

	UFUNCTION(BlueprintImplementableEvent, Category = "Kicks|UI|Menu|Events")
	void BP_OnMatchmakingChanged(bool bIsSearching, const FString& StatusMessage, const FString& ServerAddress);

	UFUNCTION(BlueprintImplementableEvent, Category = "Kicks|UI|Menu|Events")
	void BP_OnArenaStatusRefreshed(const FKicksArenaWeeklyRun& Run, bool bEventOpen);

private:
	TWeakObjectPtr<UKicksPlayFabSubsystem> CachedPlayFab;

	UFUNCTION()
	void HandleProfileUpdated(const FKicksPlayerProfile& Profile);

	UFUNCTION()
	void HandleMatchmakingChanged(bool bIsSearching, const FString& StatusMessage, const FString& ServerAddress);

	UFUNCTION()
	void HandleArenaRunUpdated(bool bSuccess, const FKicksArenaWeeklyRun& Run, const FString& ErrorMessage);
};
