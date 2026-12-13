#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Core/KicksTypes.h"
#include "KicksMatchHUDWidget.generated.h"

class AKicksAthleteCharacter;
class AKicksGameState;
class AKicksRefereeManager;

/**
 * Widget base do HUD competitivo da partida (Placar, Cronômetro, Stamina e Arbitragem).
 * Conecta-se via Delegates (sem polling pesado em Tick) e respeita FKicksHUDVisibilitySettings.
 */
UCLASS()
class KICKS_API UKicksMatchHUDWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|UI")
	FKicksHUDVisibilitySettings VisibilitySettings;

	UFUNCTION(BlueprintPure, Category = "Kicks|UI")
	void GetActiveAthleteStamina(float& OutSprint01, float& OutMaxCap01) const;

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UFUNCTION(BlueprintImplementableEvent, Category = "Kicks|UI|Events")
	void BP_OnScoreUpdated(int32 HomeScore, int32 AwayScore);

	UFUNCTION(BlueprintImplementableEvent, Category = "Kicks|UI|Events")
	void BP_OnClockUpdated(const FString& FormattedClock, EKicksMatchHalf Half, float AddedSeconds);

	UFUNCTION(BlueprintImplementableEvent, Category = "Kicks|UI|Events")
	void BP_OnGoalScored(EKicksTeamSide ScoringTeam);

	UFUNCTION(BlueprintImplementableEvent, Category = "Kicks|UI|Events")
	void BP_OnRefereeCall(const FKicksRefereeCall& Call);

	UFUNCTION(BlueprintImplementableEvent, Category = "Kicks|UI|Events")
	void BP_OnMatchPhaseChanged(EKicksMatchPhase NewPhase);

	UFUNCTION(BlueprintImplementableEvent, Category = "Kicks|UI|Events")
	void BP_OnLiveStatsUpdated(const FKicksMatchLiveStats& LiveStats);

private:
	TWeakObjectPtr<AKicksGameState> CachedGameState;
	TWeakObjectPtr<AKicksRefereeManager> CachedRefereeManager;

	UFUNCTION()
	void HandleScoreChanged(int32 HomeScore, int32 AwayScore);

	UFUNCTION()
	void HandleGoalScored(EKicksTeamSide ScoringTeam, AKicksAthleteCharacter* Scorer);

	UFUNCTION()
	void HandleClockUpdated(float ElapsedSeconds, EKicksMatchHalf CurrentHalf, float AddedStoppageSeconds);

	UFUNCTION()
	void HandleMatchPhaseChanged(EKicksMatchPhase NewPhase);

	UFUNCTION()
	void HandleRefereeWhistle(const FKicksRefereeCall& Call);

	UFUNCTION()
	void HandleLiveStatsUpdated(const FKicksMatchLiveStats& LiveStats);
};
