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

	/** Na recepção, abaixo desta distância o receptor vai de encontro à bola em vez de esperar no ponto. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|AI|Reception")
	float ReceptionMeetBallDistanceCm = 420.0f;

	/** Distância ao portador adversário em que a CPU tenta o bote. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|AI|Defending")
	float AITackleReachCm = 150.0f;

	/** Chance de tentar o bote a cada decisão (o resto do tempo ela só acompanha). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|AI|Defending", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float AITackleChance = 0.55f;

	/** Entre as tentativas, quantas viram carrinho (só de frente ou de lado). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|AI|Defending", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float AISlideChance = 0.12f;

private:
	EKicksAIRunCommand ActiveRunCommand = EKicksAIRunCommand::None;
	float RunCommandTimerRemaining = 0.0f;
	float TackleDecisionCooldown = 0.0f;
	float AIShotPowerTarget = 0.55f;
	float AIShotAimY = 0.0f;

	void TryAITackle(AKicksAthleteCharacter* Athlete, const AKicksAthleteCharacter* Carrier, const FVector& BallLoc, float DeltaTime);

	AKicksBall* ResolveMatchBall() const;
	/** Move o receptor para o passe; retorna false quando a assistência não se aplica mais. */
	bool RunToIncomingPass(AKicksAthleteCharacter* Athlete);
	AKicksTeamManager* ResolveTeamManager(const AKicksAthleteCharacter* Athlete) const;
	FVector ComputeRunCommandTarget(
		const AKicksAthleteCharacter* Athlete,
		const AKicksTeamManager* TeamManager,
		const AKicksBall* MatchBall
	) const;
};
