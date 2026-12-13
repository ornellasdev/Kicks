#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Core/KicksTypes.h"
#include "KicksArenaHubWidget.generated.h"

class UKicksPlayFabSubsystem;

/**
 * Widget base do Hub do Kicks Arena (Modo Semanal Estilo Knockouts):
 * exibe liga atual (Bronze -> PRO ARENA), subdivisões, tentativas restantes, prévia de recompensa e Top 500.
 */
UCLASS()
class KICKS_API UKicksArenaHubWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Kicks|UI|Arena")
	void RefreshArenaHub();

	UFUNCTION(BlueprintCallable, Category = "Kicks|UI|Arena")
	void QueueArenaMatch(const FString& Region = TEXT("SouthAmerica"));

	UFUNCTION(BlueprintCallable, Category = "Kicks|UI|Arena")
	void RefreshProArenaTop500();

	UFUNCTION(BlueprintPure, Category = "Kicks|UI|Arena")
	FKicksArenaRewardSummary GetCurrentRewardPreview(int32 ProArenaRank = 0) const;

	UFUNCTION(BlueprintPure, Category = "Kicks|UI|Arena")
	int32 GetRemainingWinsToPromote() const;

	UFUNCTION(BlueprintPure, Category = "Kicks|UI|Arena")
	bool IsEventCurrentlyOpen() const;

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UFUNCTION(BlueprintImplementableEvent, Category = "Kicks|UI|Arena|Events")
	void BP_OnArenaRunDisplayed(
		const FKicksArenaWeeklyRun& Run,
		const FKicksArenaLeagueRule& Rule,
		const FKicksArenaRewardSummary& RewardPreview
	);

	UFUNCTION(BlueprintImplementableEvent, Category = "Kicks|UI|Arena|Events")
	void BP_OnTop500LeaderboardUpdated(const TArray<FKicksArenaLeaderboardEntry>& Entries);

private:
	TWeakObjectPtr<UKicksPlayFabSubsystem> CachedPlayFab;

	UFUNCTION()
	void HandleArenaRunUpdated(bool bSuccess, const FKicksArenaWeeklyRun& Run, const FString& ErrorMessage);

	UFUNCTION()
	void HandleLeaderboardReceived(bool bSuccess, const TArray<FKicksArenaLeaderboardEntry>& Entries, const FString& ErrorMessage);
};
