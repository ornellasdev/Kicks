#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Core/KicksTypes.h"
#include "KicksTacticalAIComponent.generated.h"

class AKicksAthleteCharacter;
class AKicksBall;
class AKicksTeamManager;

/**
 * IA disciplinada dos companheiros sem bola:
 * - Respeita formação, altura da linha e gatilhos do D-Pad via AKicksTeamManager.
 * - Obedece rigorosamente aos comandos manuais L1 (infiltração) e R1 (aproximação).
 * - Faz cobertura defensiva e contenção de espaço, sem desarmes automáticos opressivos.
 * - Regula sprint pela fadiga acumulada (Stamina dupla).
 */
UCLASS(ClassGroup = (Kicks), meta = (BlueprintSpawnableComponent))
class KICKS_API UKicksTacticalAIComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UKicksTacticalAIComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION(BlueprintCallable, Category = "Kicks|AI")
	void IssueRunCommand(EKicksAIRunCommand NewCommand, float DurationSec = 3.5f);

	UFUNCTION(BlueprintCallable, Category = "Kicks|AI")
	void ClearRunCommand();

	UFUNCTION(BlueprintPure, Category = "Kicks|AI")
	EKicksAIRunCommand GetActiveRunCommand() const { return ActiveRunCommand; }

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|AI|Config")
	float AnchorArrivalToleranceCm = 110.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|AI|Config")
	float SprintDistanceThresholdCm = 900.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|AI|Config")
	float SupportTargetDistanceCm = 650.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|AI|Config")
	float ManualRunDurationSec = 3.5f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|AI|Config")
	float JockeyShadowDistanceCm = 320.0f;

private:
	EKicksAIRunCommand ActiveRunCommand = EKicksAIRunCommand::None;
	float RunCommandTimerRemaining = 0.0f;

	AKicksBall* ResolveMatchBall() const;
	AKicksTeamManager* ResolveTeamManager(const AKicksAthleteCharacter* Athlete) const;
	FVector ComputeRunCommandTarget(
		const AKicksAthleteCharacter* Athlete,
		const AKicksTeamManager* TeamManager,
		const AKicksBall* MatchBall
	) const;
};
