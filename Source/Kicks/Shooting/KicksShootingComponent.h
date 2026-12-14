#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Core/KicksTypes.h"
#include "KicksShootingComponent.generated.h"

class AKicksAthleteCharacter;
class AKicksBall;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnKicksShotChargeChanged, float, Power01, bool, bIsCharging);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnKicksShotExecuted, EKicksShotType, ShotType, EKicksTimingResult, TimingResult, float, FinalPower01);

/**
 * Sistema de finalização do KICKS:
 * direção + barra de força + postura corporal + tipos (Standard, Finesse R1+O, Chip L1+O)
 * + mecânica opcional de Timing de 3 zonas no segundo toque (Verde Neon / Amarelo / Vermelho).
 */
UCLASS(ClassGroup = (Kicks), meta = (BlueprintSpawnableComponent))
class KICKS_API UKicksShootingComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UKicksShootingComponent();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Inicia carga se Idle, ou avalia o 2º toque de Timing se já estiver em WindUp. */
	UFUNCTION(BlueprintCallable, Category = "Kicks|Shooting")
	void BeginShotCharge(EKicksShotType ShotType, float HalfRttCompensationSec = 0.0f);

	UFUNCTION(BlueprintCallable, Category = "Kicks|Shooting")
	void ReleaseShotCharge();

	UFUNCTION(BlueprintCallable, Category = "Kicks|Shooting")
	void CancelShot();

	void AbortShot();

	UFUNCTION(BlueprintPure, Category = "Kicks|Shooting")
	EKicksShotState GetShotState() const { return ShotState; }

	UFUNCTION(BlueprintPure, Category = "Kicks|Shooting")
	float GetCurrentShotPower() const { return CurrentPower01; }

	UFUNCTION(BlueprintPure, Category = "Kicks|Shooting")
	bool IsChargingOrWindingUp() const { return ShotState != EKicksShotState::Idle; }

	/** Segundos restantes até o impacto do chute (fase WindUp). Usado pela barra de Timing do HUD. */
	UFUNCTION(BlueprintPure, Category = "Kicks|Shooting|Timing")
	float GetWindUpRemainingSec() const { return WindUpRemaining; }

	UFUNCTION(BlueprintPure, Category = "Kicks|Shooting|Timing")
	float GetWindUpDurationSec() const { return ShotWindUpDurationSec; }

	/** Meia-janela do Timing verde para este atleta (considera o PlayStyle Cold Blooded). */
	UFUNCTION(BlueprintPure, Category = "Kicks|Shooting|Timing")
	float GetPerfectTimingHalfWindowSec() const;

	UFUNCTION(BlueprintPure, Category = "Kicks|Shooting|Timing")
	float GetOkTimingHalfWindowSec() const { return OkTimingHalfWindowSec; }

	/** true se o 2º toque de Timing já foi usado neste chute. */
	UFUNCTION(BlueprintPure, Category = "Kicks|Shooting|Timing")
	bool HasAttemptedTiming() const { return bTimingAttempted; }

	UPROPERTY(BlueprintAssignable, Category = "Kicks|Shooting")
	FOnKicksShotChargeChanged OnShotChargeChanged;

	UPROPERTY(BlueprintAssignable, Category = "Kicks|Shooting")
	FOnKicksShotExecuted OnShotExecuted;

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Shooting|Config")
	float ChargeRatePerSecond = 1.35f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Shooting|Config")
	float ShotWindUpDurationSec = 0.22f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Shooting|Config")
	float MinCancelWindowRemainingSec = 0.06f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Shooting|Config")
	float StrikeRadiusCm = 145.0f;

	// Janela de Timing (3 zonas centradas no instante do impacto: WindUpRemaining == 0)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Shooting|Timing")
	float PerfectTimingHalfWindowSec = 0.055f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Shooting|Timing")
	float ColdBloodedPerfectHalfWindowSec = 0.065f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Shooting|Timing")
	float OkTimingHalfWindowSec = 0.115f;

	// Efeito de cada zona de Timing sobre o chute (velocidade, spin e erro de mira)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Shooting|Timing")
	float GreenSpeedMult = 1.15f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Shooting|Timing")
	float GreenSpinMult = 1.25f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Shooting|Timing")
	float GreenAimErrorMult = 0.25f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Shooting|Timing")
	float YellowSpeedMult = 1.03f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Shooting|Timing")
	float YellowAimErrorMult = 0.85f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Shooting|Timing")
	float RedSpeedMult = 0.72f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Shooting|Timing")
	float RedAimErrorMult = 2.60f;

	// Erro máximo de mira (graus) para o pior e o melhor finalizador, antes de postura/pé fraco/Timing
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Shooting|Accuracy")
	float MaxAimErrorDegWorstFinisher = 8.5f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Shooting|Accuracy")
	float MaxAimErrorDegBestFinisher = 1.8f;

	// Perfis de velocidade e elevação
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Shooting|Profiles")
	float StandardMinSpeed = 1800.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Shooting|Profiles")
	float StandardMaxSpeed = 3200.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Shooting|Profiles")
	float StandardMinLoftZ = 160.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Shooting|Profiles")
	float StandardMaxLoftZ = 540.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Shooting|Profiles")
	float FinesseMinSpeed = 1550.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Shooting|Profiles")
	float FinesseMaxSpeed = 2650.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Shooting|Profiles")
	float FinesseMinLoftZ = 220.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Shooting|Profiles")
	float FinesseMaxLoftZ = 560.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Shooting|Profiles")
	float FinesseMinSpinRad = 18.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Shooting|Profiles")
	float FinesseMaxSpinRad = 32.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Shooting|Profiles")
	float ChipMinSpeed = 950.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Shooting|Profiles")
	float ChipMaxSpeed = 1650.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Shooting|Profiles")
	float ChipMinLoftZ = 620.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Shooting|Profiles")
	float ChipMaxLoftZ = 1020.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Shooting|Profiles")
	float ChipBackspinRad = 22.0f;

	UPROPERTY(ReplicatedUsing = OnRep_ShotState, BlueprintReadOnly, Category = "Kicks|Shooting")
	EKicksShotState ShotState = EKicksShotState::Idle;

private:
	UFUNCTION()
	void OnRep_ShotState();

	EKicksShotType PendingShotType = EKicksShotType::Standard;
	EKicksTimingResult PendingTimingResult = EKicksTimingResult::None;

	float CurrentPower01 = 0.0f;
	float LockedPower01 = 0.0f;
	float WindUpRemaining = 0.0f;
	bool bTimingAttempted = false;
	FVector LockedAimDirection = FVector::ForwardVector;

	bool CanStrike() const;
	void EvaluateSecondTapTiming(float HalfRttCompensationSec);
	void ExecuteShot(const FKicksShotRequest& Request);
	AKicksBall* ResolveMatchBall() const;

	UFUNCTION(NetMulticast, Reliable)
	void Multicast_OnShotExecuted(EKicksShotType ShotType, EKicksTimingResult TimingResult, float FinalPower01);
};
