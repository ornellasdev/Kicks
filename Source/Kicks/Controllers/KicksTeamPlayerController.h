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
 * Controller principal da Fase 1 (11v11 — 1v1 offline e online em servidor dedicado).
 * Captura Enhanced Input no cliente e roteia ações por RPCs autoritativos no servidor.
 */
UCLASS()
class KICKS_API AKicksTeamPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AKicksTeamPlayerController();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(BlueprintCallable, Category = "Kicks|Controller")
	void SetActiveAthlete(AKicksAthleteCharacter* NewAthlete);

	UFUNCTION(BlueprintPure, Category = "Kicks|Controller")
	AKicksAthleteCharacter* GetActiveAthlete() const { return ActiveAthlete; }
	AKicksAthleteCharacter* GetFocusedAthlete() const;

	UFUNCTION(BlueprintCallable, Category = "Kicks|Tactics")
	void TriggerQuickTactic(EKicksQuickTacticToggle Toggle);

	UFUNCTION(BlueprintCallable, Category = "Kicks|Match|Pause")
	void RequestPauseMatch();

	UFUNCTION(BlueprintCallable, Category = "Kicks|Match|Pause")
	void RequestResumeMatch();

	UFUNCTION(BlueprintCallable, Category = "Kicks|Match|Substitution")
	void RequestSubstitution(int32 OutSlotIndex, int32 BenchIndex);

	UFUNCTION(BlueprintCallable, Category = "Kicks|Camera")
	void SnapCameraToTargets();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void OnPossess(APawn* InPawn) override;
	virtual void SetupInputComponent() override;
	virtual void ReceivedPlayer() override;
	virtual void PlayerTick(float DeltaTime) override;

	/** Garante que o GlobalMappingContext está aplicado no subsystem do jogador local (idempotente). */
	void EnsureGlobalMappingContext();
	FVector2D ToWorldAxis(const FInputActionValue& Value) const;

	/** Dá foco de teclado/controle ao viewport do jogo sem travar o mouse. */
	void FocusGameViewport();
	void SwitchOfflineMap();
	void ReturnToMainMenu();
	bool IsPrimaryLocalPlayer() const;
	/** Fim de jogo (#16): Enter/A jogam de novo, Backspace/B voltam ao menu. */
	void UpdateResultScreenInput();
	bool bResultChoiceMade = false;
	void NextTrainingMode();
	void ResetDrill();
	void ToggleKeeper();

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

	UPROPERTY(Transient, ReplicatedUsing = OnRep_ActiveAthlete, BlueprintReadOnly, Category = "Kicks|Controller")
	TObjectPtr<AKicksAthleteCharacter> ActiveAthlete;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Kicks|Camera")
	TObjectPtr<AKicksCameraRig> CameraRig;

	UFUNCTION()
	void OnRep_ActiveAthlete();

	UFUNCTION()
	void HandleMatchBallChanged(AKicksBall* NewBall);

	// Server-Authoritative RPCs
	UFUNCTION(Server, Unreliable)
	void Server_SetMoveIntent(const FVector2D& WorldMoveAxis);

	UFUNCTION(Server, Reliable)
	void Server_SetSprintIntent(bool bWantsSprint);

	UFUNCTION(Server, Reliable)
	void Server_SetShieldOrJockeyIntent(bool bPressed);

	UFUNCTION(Server, Reliable)
	void Server_BeginPass(EKicksPassType PassType);

	UFUNCTION(Server, Reliable)
	void Server_ReleasePass();

	UFUNCTION(Server, Reliable)
	void Server_ShootOrTackle(EKicksShotType ShotType, bool bLunge);

	UFUNCTION(Server, Reliable)
	void Server_ReleaseShot();

	UFUNCTION(Server, Reliable)
	void Server_CancelAction();

	UFUNCTION(Server, Reliable)
	void Server_SkillStick(const FVector2D& WorldStickAxis, bool bL1Held, bool bSprintHeldParam);

	UFUNCTION(Server, Reliable)
	void Server_ResetSkillStick();

	UFUNCTION(Server, Reliable)
	void Server_TriggerFlickUp();

	UFUNCTION(Server, Reliable)
	void Server_PerformTackle(EKicksTackleType TackleType);

	UFUNCTION(Server, Reliable)
	void Server_SetGoalkeeperRush(bool bRushing);

	UFUNCTION(Server, Reliable)
	void Server_SetManualKeeper(bool bEnabled);

	UFUNCTION(Server, Unreliable)
	void Server_SetGoalkeeperManualMove(const FVector2D& WorldStickAxis);

	UFUNCTION(Server, Reliable)
	void Server_StopGoalkeeperManualMove();

	UFUNCTION(Server, Reliable)
	void Server_SwitchAthleteClosest();

	UFUNCTION(Server, Reliable)
	void Server_SwitchAthleteDirectional(const FVector2D& WorldStickAxis);

	UFUNCTION(Server, Reliable)
	void Server_IssueTeammateRun(EKicksAIRunCommand Command);

	UFUNCTION(Server, Reliable)
	void Server_CycleTacticPlan(int32 Direction);

	UFUNCTION(Server, Reliable)
	void Server_ToggleQuickTactic(EKicksQuickTacticToggle Toggle);

	UFUNCTION(Server, Reliable)
	void Server_RequestPauseMatch();

	UFUNCTION(Server, Reliable)
	void Server_RequestResumeMatch();

	UFUNCTION(Server, Reliable)
	void Server_RequestSubstitution(int32 OutSlotIndex, int32 BenchIndex);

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
	bool CanControlAthleteOnServer(const AKicksAthleteCharacter* Athlete) const;
	AKicksBall* ResolveMatchBall() const;
	AKicksTeamManager* ResolveTeamManager() const;
	UKicksGoalkeeperComponent* ResolveTeamGoalkeeper() const;

	bool bSprintHeld = false;
	bool bShieldHeld = false;
	bool bFinesseModifierHeld = false;
	bool bChipModifierHeld = false;
	TWeakObjectPtr<AKicksAthleteCharacter> ManualKeeper;
	FVector2D LeftKeeperAxis = FVector2D::ZeroVector;
	FVector2D RightKeeperAxis = FVector2D::ZeroVector;
	bool bKeeperMoving = false;
	void SendKeeperAxis();
	bool bDirectionalSwitchConsumed = false;
	bool bCameraSnappedOnce = false;
	int32 OffenseQuickIndex = 0;
};
