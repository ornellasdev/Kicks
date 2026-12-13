#pragma once

#include "CoreMinimal.h"
#include "Core/KicksGameMode.h"
#include "Core/KicksTypes.h"
#include "KicksTrainingGameMode.generated.h"

class AKicksAthleteCharacter;
class AKicksGoalVolume;
class UKicksTrainingChallengeComponent;

/**
 * Modo de Jogo Kicks Training (v1.2):
 * - Campo livre 1v1 contra goleiro (com física Magnus, Timing 3 zonas e skill moves RS).
 * - Desafios cronometrados (Finalização com Timing, Falta, Pênalti e Circuito de Dribles).
 * - Reset instantâneo sem troca de mapa nem relógio de partida 11v11.
 */
UCLASS()
class KICKS_API AKicksTrainingGameMode : public AKicksGameMode
{
	GENERATED_BODY()

public:
	AKicksTrainingGameMode();

	virtual void PostLogin(APlayerController* NewPlayer) override;
	virtual void Tick(float DeltaTime) override;
	virtual void RegisterGoalScored(EKicksTeamSide ScoringTeam, AKicksAthleteCharacter* Scorer) override;

	UFUNCTION(BlueprintCallable, Category = "Kicks|Training")
	void SetTrainingMode(EKicksTrainingMode NewMode);

	UFUNCTION(BlueprintCallable, Category = "Kicks|Training")
	void ResetTrainingDrill(bool bRestoreFullStamina = true);

	UFUNCTION(BlueprintCallable, Category = "Kicks|Training")
	void SetGoalkeeperEnabled(bool bEnabled);

	UFUNCTION(BlueprintPure, Category = "Kicks|Training")
	bool IsGoalkeeperEnabled() const { return bGoalkeeperEnabled; }

	UFUNCTION(BlueprintPure, Category = "Kicks|Training")
	AKicksAthleteCharacter* GetTrainingAttacker() const { return TrainingAttacker; }

	UFUNCTION(BlueprintPure, Category = "Kicks|Training")
	AKicksAthleteCharacter* GetTrainingGoalkeeper() const { return TrainingGoalkeeper; }

	UFUNCTION(BlueprintPure, Category = "Kicks|Training")
	UKicksTrainingChallengeComponent* GetChallengeComponent() const { return ChallengeComponent; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Kicks|Training")
	TObjectPtr<UKicksTrainingChallengeComponent> ChallengeComponent;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Training|Config")
	EKicksTrainingMode InitialTrainingMode = EKicksTrainingMode::FreePlay1v1;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Training|Config")
	float GoalResetDelaySecondsTraining = 1.5f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Training|Config")
	float AutoResetDelaySeconds = 1.35f;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Kicks|Training")
	TObjectPtr<AKicksAthleteCharacter> TrainingAttacker;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Kicks|Training")
	TObjectPtr<AKicksAthleteCharacter> TrainingGoalkeeper;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Kicks|Training")
	TObjectPtr<AKicksGoalVolume> TrainingGoalVolume;

private:
	FTimerHandle DrillResetTimerHandle;
	bool bTrainingActorsInitialized = false;
	bool bGoalkeeperEnabled = true;

	void EnsureTrainingActorsInitialized();
	void ScheduleQuickDrillReset(float DelaySeconds);
	void ExecuteScheduledDrillReset();

	UFUNCTION()
	void HandleGoalkeeperSave(EKicksSaveResult SaveResult, float IncomingBallSpeed);
};
