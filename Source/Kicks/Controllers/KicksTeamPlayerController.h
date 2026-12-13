#pragma once

#include "CoreMinimal.h"
#include "Core/KicksTypes.h"
#include "GameFramework/PlayerController.h"
#include "InputActionValue.h"
#include "KicksTeamPlayerController.generated.h"

class AKicksAthleteCharacter;
class AKicksBall;
class AKicksCameraRig;
class AKicksTeamManager;
class UInputAction;
class UInputMappingContext;
class UKicksGoalkeeperComponent;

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

	UFUNCTION(BlueprintCallable, Category = "Kicks|Tactics")
	void TriggerQuickTactic(EKicksQuickTacticToggle Toggle);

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

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Input")
	TObjectPtr<UInputAction> PassShortAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Input")
	TObjectPtr<UInputAction> PassThroughAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Input")
	TObjectPtr<UInputAction> CrossAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Input")
	TObjectPtr<UInputAction> ShootAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Input")
	TObjectPtr<UInputAction> FinesseModAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Input")
	TObjectPtr<UInputAction> ChipModAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Input")
	TObjectPtr<UInputAction> CancelAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Input")
	TObjectPtr<UInputAction> SkillStickAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Input")
	TObjectPtr<UInputAction> FlickUpAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Input|Tactics")
	TObjectPtr<UInputAction> TacticCycleLeftAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Input|Tactics")
	TObjectPtr<UInputAction> TacticCycleRightAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Input|Tactics")
	TObjectPtr<UInputAction> TacticOffenseQuickAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Input|Tactics")
	TObjectPtr<UInputAction> TacticDefenseQuickAction;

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
	void HandlePassShortStarted(const FInputActionValue& Value);
	void HandlePassThroughStarted(const FInputActionValue& Value);
	void HandlePassThroughReleased(const FInputActionValue& Value);
	void HandleCrossStarted(const FInputActionValue& Value);
	void HandlePassReleased(const FInputActionValue& Value);
	void HandleShootStarted(const FInputActionValue& Value);
	void HandleShootReleased(const FInputActionValue& Value);
	void HandleFinesseModStarted(const FInputActionValue& Value);
	void HandleFinesseModCompleted(const FInputActionValue& Value);
	void HandleChipModStarted(const FInputActionValue& Value);
	void HandleChipModCompleted(const FInputActionValue& Value);
	void HandleCancelAction(const FInputActionValue& Value);
	void HandleSkillStickTriggered(const FInputActionValue& Value);
	void HandleSkillStickCompleted(const FInputActionValue& Value);
	void HandleFlickUpStarted(const FInputActionValue& Value);
	void HandleFlickUpCompleted(const FInputActionValue& Value);
	void HandleTacticCycleLeft(const FInputActionValue& Value);
	void HandleTacticCycleRight(const FInputActionValue& Value);
	void HandleTacticOffenseQuick(const FInputActionValue& Value);
	void HandleTacticDefenseQuick(const FInputActionValue& Value);
	void InitializeCameraRig();
	void RefreshCameraTargets();
	AKicksBall* ResolveMatchBall() const;
	AKicksTeamManager* ResolveTeamManager() const;
	UKicksGoalkeeperComponent* ResolveTeamGoalkeeper() const;

	bool bSprintHeld = false;
	bool bFinesseModifierHeld = false;
	bool bChipModifierHeld = false;
	bool bRightStickClickHeld = false;
	bool bDirectionalSwitchConsumed = false;
	int32 OffenseQuickIndex = 0;
};
