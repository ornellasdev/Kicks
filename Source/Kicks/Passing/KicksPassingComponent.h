#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Core/KicksTypes.h"
#include "KicksPassingComponent.generated.h"

class AKicksAthleteCharacter;
class AKicksBall;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnKicksPassChargeChanged, float, Power01, bool, bIsCharging);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnKicksPassExecuted, EKicksPassType, PassType, float, Power01);

/**
 * Sistema de passes semi-assistidos do KICKS:
 * direção manual com leve correção de alvo dentro de um cone estreito,
 * enquanto força, postura corporal e efeito (spin) dependem do jogador e dos atributos.
 */
UCLASS(ClassGroup = (Kicks), meta = (BlueprintSpawnableComponent))
class KICKS_API UKicksPassingComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UKicksPassingComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION(BlueprintCallable, Category = "Kicks|Passing")
	void BeginPassCharge(EKicksPassType PassType);

	UFUNCTION(BlueprintCallable, Category = "Kicks|Passing")
	void ReleasePassCharge();

	UFUNCTION(BlueprintCallable, Category = "Kicks|Passing")
	void CancelPassCharge();

	UFUNCTION(BlueprintPure, Category = "Kicks|Passing")
	bool IsChargingPass() const { return bIsCharging; }

	UFUNCTION(BlueprintPure, Category = "Kicks|Passing")
	float GetCurrentPassPower() const { return CurrentPower01; }

	UPROPERTY(BlueprintAssignable, Category = "Kicks|Passing")
	FOnKicksPassChargeChanged OnPassChargeChanged;

	/** Disparado em todas as máquinas quando a bola sai do pé (animação e som). */
	UPROPERTY(BlueprintAssignable, Category = "Kicks|Passing")
	FOnKicksPassExecuted OnPassExecuted;

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Passing|Config")
	float ChargeRatePerSecond = 1.6f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Passing|Config")
	float FirstTimePassRadiusCm = 140.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Passing|Config")
	float MinPassDistanceCm = 250.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Passing|Config")
	float MaxPassDistanceCm = 4500.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Passing|Config", meta = (ClampMin = "1.0", ClampMax = "45.0"))
	float SemiAssistHalfAngleDeg = 12.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Passing|Config", meta = (ClampMin = "1.0", ClampMax = "45.0"))
	float CrossAssistHalfAngleDeg = 18.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Passing|Config", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float SemiAssistBlendWeight = 0.65f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Passing|Speed")
	float ShortPassMinSpeed = 950.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Passing|Speed")
	float ShortPassMaxSpeed = 2100.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Passing|Speed")
	float ThroughPassMinSpeed = 1100.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Passing|Speed")
	float ThroughPassMaxSpeed = 2350.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Passing|Speed")
	float CrossMinSpeed = 1350.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Passing|Speed")
	float CrossMaxSpeed = 2400.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Passing|Speed")
	float CrossMinLoftZ = 480.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Passing|Speed")
	float CrossMaxLoftZ = 820.0f;

private:
	bool bIsCharging = false;
	float CurrentPower01 = 0.0f;
	EKicksPassType PendingPassType = EKicksPassType::Short;

	void ExecutePass(const FKicksPassRequest& Request);

	UFUNCTION(NetMulticast, Unreliable)
	void Multicast_OnPassExecuted(EKicksPassType PassType, float Power01);
	AKicksBall* ResolveMatchBall() const;
	FVector FindSemiAssistedDirection(
		const AKicksAthleteCharacter* Passer,
		const FVector& ManualAimDir,
		EKicksPassType PassType,
		float Power01
	) const;
};
