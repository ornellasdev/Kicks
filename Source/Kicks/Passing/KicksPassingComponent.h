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
 * Sistema de passes assistidos do KICKS:
 * direção e força selecionam um companheiro dentro do cone de assistência,
 * enquanto força, postura corporal e efeito (spin) dependem do jogador e dos atributos.
 */
UCLASS(ClassGroup = (Kicks), meta = (BlueprintSpawnableComponent))
class KICKS_API UKicksPassingComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UKicksPassingComponent();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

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
	float ChargeRatePerSecond = 1.25f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Passing|Config")
	float FirstTimePassRadiusCm = 140.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Passing|Config")
	float MinPassDistanceCm = 150.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Passing|Config")
	float MaxPassDistanceCm = 4500.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Passing|Config", meta = (ClampMin = "1.0", ClampMax = "90.0"))
	float AssistHalfAngleDeg = 55.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Passing|Config", meta = (ClampMin = "1.0", ClampMax = "90.0"))
	float CrossAssistHalfAngleDeg = 75.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Passing|Speed")
	float ShortPassMinSpeed = 650.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Passing|Speed")
	float ShortPassMaxSpeed = 2750.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Passing|Speed")
	float ThroughPassMinSpeed = 850.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Passing|Speed")
	float ThroughPassMaxSpeed = 3100.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Passing|Speed")
	float CrossMinSpeed = 900.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Passing|Speed")
	float CrossMaxSpeed = 2850.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Passing|Speed")
	float CrossMinLoftZ = 480.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Passing|Speed")
	float CrossMaxLoftZ = 820.0f;

	/** Distância do espaço à frente do receptor na enfiada (carga mínima/máxima). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Passing|Through")
	float ThroughLeadMinCm = 350.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Passing|Through")
	float ThroughLeadMaxCm = 1000.0f;

private:
	UPROPERTY(Replicated)
	bool bIsCharging = false;
	UPROPERTY(Replicated)
	float CurrentPower01 = 0.0f;
	EKicksPassType PendingPassType = EKicksPassType::Short;

	void ExecutePass(const FKicksPassRequest& Request);

	UFUNCTION(NetMulticast, Unreliable)
	void Multicast_OnPassExecuted(EKicksPassType PassType, float Power01);
	AKicksBall* ResolveMatchBall() const;
	FVector FindPassTarget(
		const AKicksAthleteCharacter* Passer,
		const FVector& BallLocation,
		const FVector& ManualAimDir,
		EKicksPassType PassType,
		float Power01,
		AKicksAthleteCharacter*& Receiver
	) const;
};
