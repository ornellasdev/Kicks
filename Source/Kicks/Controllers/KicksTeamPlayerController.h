#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "InputActionValue.h"
#include "KicksTeamPlayerController.generated.h"

class AKicksAthleteCharacter;
class AKicksCameraRig;
class UInputAction;
class UInputMappingContext;

/**
 * Controller principal da Fase 1 (11v11 — 1v1 humano).
 * Roteia inputs via Enhanced Input para o ActiveAthlete atual e gerencia a câmera competitiva.
 */
UCLASS()
class KICKS_API AKicksTeamPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AKicksTeamPlayerController();

	UFUNCTION(BlueprintCallable, Category = "Kicks|Controller")
	void SetActiveAthlete(AKicksAthleteCharacter* NewAthlete);

	UFUNCTION(BlueprintPure, Category = "Kicks|Controller")
	AKicksAthleteCharacter* GetActiveAthlete() const { return ActiveAthlete; }

protected:
	virtual void BeginPlay() override;
	virtual void OnPossess(APawn* InPawn) override;
	virtual void SetupInputComponent() override;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Input")
	TObjectPtr<UInputMappingContext> GlobalMappingContext;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Input")
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Input")
	TObjectPtr<UInputAction> SprintAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Input")
	TObjectPtr<UInputAction> ShieldAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Camera")
	TSubclassOf<AKicksCameraRig> CameraRigClass;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Kicks|Controller")
	TObjectPtr<AKicksAthleteCharacter> ActiveAthlete;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Kicks|Camera")
	TObjectPtr<AKicksCameraRig> CameraRig;

private:
	void HandleMove(const FInputActionValue& Value);
	void HandleMoveCompleted(const FInputActionValue& Value);
	void HandleSprintStarted(const FInputActionValue& Value);
	void HandleSprintCompleted(const FInputActionValue& Value);
	void HandleShieldStarted(const FInputActionValue& Value);
	void HandleShieldCompleted(const FInputActionValue& Value);
	void InitializeCameraRig();
	void RefreshCameraTargets();
};
