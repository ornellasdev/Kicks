#pragma once

#include "CoreMinimal.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "KicksMovementComponent.generated.h"

/**
 * Movimentação híbrida do KICKS: responsiva para gameplay competitivo
 * com aceleração, desaceleração e curva calibradas pelos atributos do atleta.
 */
UCLASS()
class KICKS_API UKicksMovementComponent : public UCharacterMovementComponent
{
	GENERATED_BODY()

public:
	UKicksMovementComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION(BlueprintCallable, Category = "Kicks|Movement")
	void SetWantsToSprint(bool bNewWantsToSprint);

	UFUNCTION(BlueprintPure, Category = "Kicks|Movement")
	bool IsSprinting() const { return bIsActivelySprinting; }

	UFUNCTION(BlueprintCallable, Category = "Kicks|Movement")
	void SetWantsToShield(bool bNewWantsToShield);

	UFUNCTION(BlueprintPure, Category = "Kicks|Movement")
	bool IsShielding() const { return bWantsToShield; }

	UFUNCTION(BlueprintCallable, Category = "Kicks|Movement")
	void SetWantsToJockey(bool bNewWantsToJockey);

	UFUNCTION(BlueprintPure, Category = "Kicks|Movement")
	bool IsJockeying() const { return bWantsToJockey; }

	UFUNCTION(BlueprintCallable, Category = "Kicks|Movement")
	void SetMovementLocked(bool bNewLocked);

	UFUNCTION(BlueprintPure, Category = "Kicks|Movement")
	bool IsMovementLocked() const { return bMovementLocked; }

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Movement|Speed")
	float BaseJogSpeed = 540.0f; // ~5.4 m/s

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Movement|Speed")
	float ShieldSpeed = 320.0f; // ~3.2 m/s em proteção (L2/LT)

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Movement|Speed")
	float JockeySpeed = 420.0f; // ~4.2 m/s em contenção defensiva (L2/LT)

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Movement|Speed")
	float LockedRecoverySpeed = 120.0f; // Velocidade reduzida durante janela de recuperação de bote

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Movement|Speed")
	float MinSprintSpeed = 760.0f; // Atributo SprintSpeed = 40

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Movement|Speed")
	float MaxSprintSpeed = 950.0f; // Atributo SprintSpeed = 99

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Movement|Acceleration")
	float MinAcceleration = 1500.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Movement|Acceleration")
	float MaxAccelerationValue = 2600.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Movement|Turning")
	float MinTurnRateYaw = 480.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Movement|Turning")
	float MaxTurnRateYaw = 780.0f;

private:
	bool bWantsToSprint = false;
	bool bIsActivelySprinting = false;
	bool bWantsToShield = false;
	bool bWantsToJockey = false;
	bool bMovementLocked = false;

	void RefreshMovementParameters();
};
