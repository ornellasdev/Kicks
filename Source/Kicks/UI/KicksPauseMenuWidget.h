#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Core/KicksTypes.h"
#include "KicksPauseMenuWidget.generated.h"

class AKicksAthleteCharacter;
class AKicksGameState;
class AKicksTeamManager;

/**
 * Widget base do Menu de Pausa e Substituições da partida (3 pausas / 5 substituições por equipe).
 */
UCLASS()
class KICKS_API UKicksPauseMenuWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Kicks|UI|Pause")
	void RequestSubstitution(int32 OutSlotIndex, int32 BenchIndex);

	UFUNCTION(BlueprintCallable, Category = "Kicks|UI|Pause")
	void RequestResumeMatch();

	UFUNCTION(BlueprintPure, Category = "Kicks|UI|Pause")
	int32 GetRemainingPauses() const;

	UFUNCTION(BlueprintPure, Category = "Kicks|UI|Pause")
	int32 GetRemainingSubstitutions() const;

	UFUNCTION(BlueprintPure, Category = "Kicks|UI|Pause")
	TArray<FKicksProceduralAthleteRecord> GetTeamBenchRoster() const;

	UFUNCTION(BlueprintPure, Category = "Kicks|UI|Pause")
	TArray<AKicksAthleteCharacter*> GetTeamPitchRoster() const;

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UFUNCTION(BlueprintImplementableEvent, Category = "Kicks|UI|Pause|Events")
	void BP_OnPauseStateUpdated(const FKicksMatchPauseState& PauseState);

private:
	TWeakObjectPtr<AKicksGameState> CachedGameState;

	AKicksTeamManager* ResolvePlayerTeamManager() const;

	UFUNCTION()
	void HandlePauseStateChanged(const FKicksMatchPauseState& PauseState);
};
