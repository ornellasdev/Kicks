#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Core/KicksTypes.h"
#include "KicksTrainingHUDWidget.generated.h"

class AKicksTrainingGameMode;
class UKicksTrainingChallengeComponent;

/**
 * Widget base do HUD do modo Kicks Training (v1.2):
 * exibe pontuação, recorde pessoal, streak, cronômetro de desafio, alvos no gol e controles rápidos de drill.
 */
UCLASS()
class KICKS_API UKicksTrainingHUDWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Kicks|Training|UI")
	void SelectTrainingMode(EKicksTrainingMode NewMode);

	UFUNCTION(BlueprintCallable, Category = "Kicks|Training|UI")
	void RequestInstantReset();

	UFUNCTION(BlueprintCallable, Category = "Kicks|Training|UI")
	void SetGoalkeeperEnabled(bool bEnabled);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UFUNCTION(BlueprintImplementableEvent, Category = "Kicks|Training|UI|Events")
	void BP_OnTrainingStatsUpdated(const FKicksTrainingSessionStats& Stats);

	UFUNCTION(BlueprintImplementableEvent, Category = "Kicks|Training|UI|Events")
	void BP_OnTrainingTargetChanged(const FKicksTrainingTargetZone& TargetZone);

	UFUNCTION(BlueprintImplementableEvent, Category = "Kicks|Training|UI|Events")
	void BP_OnTrainingFeedback(const FString& FeedbackMessage, int32 PointsDelta);

private:
	TWeakObjectPtr<AKicksTrainingGameMode> CachedTrainingGameMode;
	TWeakObjectPtr<UKicksTrainingChallengeComponent> CachedChallengeComponent;

	UFUNCTION()
	void HandleStatsUpdated(const FKicksTrainingSessionStats& Stats);

	UFUNCTION()
	void HandleTargetChanged(const FKicksTrainingTargetZone& TargetZone);

	UFUNCTION()
	void HandleFeedback(const FString& FeedbackMessage, int32 PointsDelta);
};
