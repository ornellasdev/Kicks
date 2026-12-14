#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Core/KicksTypes.h"
#include "KicksGoalkeeperComponent.generated.h"

class AKicksAthleteCharacter;
class AKicksBall;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnKicksGoalkeeperSave, EKicksSaveResult, SaveResult, float, IncomingBallSpeed);

/**
 * Sistema de Goleiro do KICKS:
 * - IA consistente e forte (posicionamento de bissetriz, predição balística de chute e espalmada segura).
 * - Movimentação manual tática via R3 + RS dentro da grande área.
 * - Saída manual agressiva via Triângulo / Y.
 */
UCLASS(ClassGroup = (Kicks), meta = (BlueprintSpawnableComponent))
class KICKS_API UKicksGoalkeeperComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UKicksGoalkeeperComponent();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION(BlueprintCallable, Category = "Kicks|Goalkeeper")
	void SetIsGoalkeeperActive(bool bActive);

	UFUNCTION(BlueprintPure, Category = "Kicks|Goalkeeper")
	bool IsGoalkeeperActive() const { return bIsGoalkeeperActive; }

	UFUNCTION(BlueprintCallable, Category = "Kicks|Goalkeeper")
	void SetDefendedGoalLocation(const FVector& NewGoalCenter);

	UFUNCTION(BlueprintCallable, Category = "Kicks|Goalkeeper")
	void SetManualControl(bool bEnabled);

	UFUNCTION(BlueprintCallable, Category = "Kicks|Goalkeeper")
	void SetManualMoveInput(const FVector2D& WorldMoveAxis);

	UFUNCTION(BlueprintCallable, Category = "Kicks|Goalkeeper")
	void SetRushingOut(bool bNewRushing);

	UFUNCTION(BlueprintPure, Category = "Kicks|Goalkeeper")
	EKicksGoalkeeperState GetGoalkeeperState() const { return GKState; }

	UPROPERTY(BlueprintAssignable, Category = "Kicks|Goalkeeper")
	FOnKicksGoalkeeperSave OnGoalkeeperSave;

protected:
	UPROPERTY(EditAnywhere, Replicated, BlueprintReadOnly, Category = "Kicks|Goalkeeper")
	bool bIsGoalkeeperActive = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Kicks|Goalkeeper")
	EKicksGoalkeeperState GKState = EKicksGoalkeeperState::Idle;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Goalkeeper|Positioning")
	float GoalLineDepthMinCm = 95.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Goalkeeper|Positioning")
	float GoalLineDepthMaxCm = 185.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Goalkeeper|Positioning")
	float GoalWidthClampFactor = 0.22f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Goalkeeper|Saving")
	float ShotDetectMinSpeedCmPerSec = 850.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Goalkeeper|Saving")
	float MaxPredictionHorizonSec = 1.25f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Goalkeeper|Saving")
	float MinDiveReachCm = 157.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Goalkeeper|Saving")
	float MaxDiveReachCm = 208.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Goalkeeper|Saving")
	float SaveContactRadiusCm = 65.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Goalkeeper|Saving")
	float RushSmotherRadiusCm = 87.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Goalkeeper|Saving")
	float MinReactionDelaySec = 0.11f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Goalkeeper|Saving")
	float MaxReactionDelaySec = 0.22f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Goalkeeper|Timing")
	float DiveDurationSec = 0.48f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Goalkeeper|Timing")
	float DiveRecoverySec = 0.35f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Goalkeeper|Timing")
	float HoldingBallDurationSec = 1.2f;

	/** Ao fim da posse, o goleiro repõe a bola rolando (em vez de deixá-la parada nos pés). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Goalkeeper|Distribution")
	bool bDistributeAfterHolding = true;

	/** Velocidade horizontal da reposição com a mão (cm/s). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Goalkeeper|Distribution")
	float DistributionSpeedCmPerSec = 1500.0f;

	/** Componente vertical da reposição (cm/s): baixo = rolada, alto = arremesso. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Goalkeeper|Distribution")
	float DistributionLoftZ = 90.0f;

	/** Distância máxima para mirar num companheiro; acima disso, repõe para o meio-campo. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Goalkeeper|Distribution")
	float DistributionMaxTargetDistanceCm = 3500.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Goalkeeper|Movement")
	float ManualMoveSpeedMin = 380.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Goalkeeper|Movement")
	float ManualMoveSpeedMax = 560.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Goalkeeper|Movement")
	float RushSpeedMin = 620.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Goalkeeper|Movement")
	float RushSpeedMax = 840.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Goalkeeper|Movement")
	float ManualBoxLimitXCm = 1650.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Goalkeeper|Movement")
	float ManualBoxLimitYCm = 2016.0f;

private:
	bool bHasCustomGoalCenter = false;
	FVector CustomGoalCenter = FVector::ZeroVector;
	FVector2D ManualMoveAxis = FVector2D::ZeroVector;
	bool bWantsRushOut = false;
	bool bManualControl = false;

	float StateTimerRemaining = 0.0f;
	float PendingReactionTimer = 0.0f;
	bool bHasPendingDive = false;
	bool bStanceEnabled = false;
	static constexpr float MinLineClearance = 65.f;
	FVector DiveTargetLocation = FVector::ZeroVector;
	float SaveCooldownRemaining = 0.0f;

	AKicksBall* ResolveMatchBall() const;
	FVector ResolveDefendedGoalCenter(const AKicksAthleteCharacter* GK) const;
	float GetInfieldSign(const FVector& GoalCenter) const;
	void MoveTowardsPoint(AKicksAthleteCharacter* GK, const FVector& TargetPoint, float MaxSpeedCmPerSec, float DeltaTime, bool bClampToBox) const;
	void FaceBall(AKicksAthleteCharacter* GK, const AKicksBall* Ball, float DeltaTime) const;
	void UpdateAIPositioning(AKicksAthleteCharacter* GK, const AKicksBall* Ball, const FVector& GoalCenter, float DeltaTime);
	void EvaluateIncomingShot(AKicksAthleteCharacter* GK, const AKicksBall* Ball, const FVector& GoalCenter, float DeltaTime);
	bool TryExecuteSave(AKicksAthleteCharacter* GK, AKicksBall* Ball, const FVector& GoalCenter, float EffectiveRadius);
	void DistributeBall(AKicksAthleteCharacter* GK, AKicksBall* Ball, const FVector& GoalCenter);

	UFUNCTION(NetMulticast, Reliable)
	void Multicast_OnGoalkeeperSave(EKicksSaveResult SaveResult, float IncomingBallSpeed);
};
