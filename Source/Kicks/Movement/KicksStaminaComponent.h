#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "KicksStaminaComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnKicksStaminaChanged, float, CurrentSprint01, float, MaxCap01);

/**
 * Sistema Duplo de Stamina do KICKS:
 * 1. CurrentSprintStamina: regenera ao caminhar/trotar.
 * 2. MaxEnergyCap: teto máximo que cai progressivamente com a fadiga acumulada da partida.
 */
UCLASS(ClassGroup = (Kicks), meta = (BlueprintSpawnableComponent))
class KICKS_API UKicksStaminaComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UKicksStaminaComponent();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION(BlueprintCallable, Category = "Kicks|Stamina")
	void SetSprinting(bool bNewSprinting);

	UFUNCTION(BlueprintCallable, Category = "Kicks|Stamina")
	void ConsumeBurstStamina(float InstantCost, float FatigueCost);

	UFUNCTION(BlueprintCallable, Category = "Kicks|Stamina")
	void ResetFullStamina();

	UFUNCTION(BlueprintPure, Category = "Kicks|Stamina")
	bool CanSprint() const { return CurrentSprintStamina > MinSprintThreshold; }

	UFUNCTION(BlueprintPure, Category = "Kicks|Stamina")
	float GetCurrentSprintStamina() const { return CurrentSprintStamina; }

	UFUNCTION(BlueprintPure, Category = "Kicks|Stamina")
	float GetMaxEnergyCap() const { return MaxEnergyCap; }

	UFUNCTION(BlueprintPure, Category = "Kicks|Stamina")
	float GetCurrentSprintNormalized() const { return CurrentSprintStamina / 100.0f; }

	UFUNCTION(BlueprintPure, Category = "Kicks|Stamina")
	float GetMaxCapNormalized() const { return MaxEnergyCap / 100.0f; }

	UPROPERTY(BlueprintAssignable, Category = "Kicks|Stamina")
	FOnKicksStaminaChanged OnStaminaChanged;

protected:
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Kicks|Stamina")
	float CurrentSprintStamina = 100.0f;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Kicks|Stamina")
	float MaxEnergyCap = 100.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Stamina|Config")
	float BaseSprintDrainPerSecond = 16.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Stamina|Config")
	float BaseFatigueDecayPerSecond = 1.25f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Stamina|Config")
	float BaseSprintRegenPerSecond = 14.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Stamina|Config")
	float MinEnergyCapFloor = 25.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Stamina|Config")
	float MinSprintThreshold = 3.0f;

private:
	bool bIsSprinting = false;
	float GetStaminaResistanceMultiplier() const;
};
