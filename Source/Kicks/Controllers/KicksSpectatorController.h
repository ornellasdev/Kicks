#pragma once

#include "CoreMinimal.h"
#include "Core/KicksTypes.h"
#include "GameFramework/PlayerController.h"
#include "KicksSpectatorController.generated.h"

class AKicksAthleteCharacter;
class AKicksBall;
class AKicksCameraRig;
class AKicksGameState;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnKicksSpectatorCameraModeChanged, EKicksCameraMode, NewMode);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnKicksSpectatorFollowedAthleteChanged, AKicksAthleteCharacter*, Athlete);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnKicksSpectatorBroadcastHUDToggled, bool, bVisible);

/**
 * Controlador de Espectador Esports do KICKS (v1.0):
 * - Spawna câmera local padrão em modo Broadcast.
 * - Permite alternar entre Broadcast, CompetitiveWide e ProThirdPerson.
 * - Permite acompanhar atletas específicos ou focar apenas na bola, além de alternar o HUD de transmissão.
 */
UCLASS()
class KICKS_API AKicksSpectatorController : public APlayerController
{
	GENERATED_BODY()

public:
	AKicksSpectatorController();

	UFUNCTION(BlueprintCallable, Category = "Kicks|Spectator")
	void CycleCameraMode();

	UFUNCTION(BlueprintCallable, Category = "Kicks|Spectator")
	void SetSpectatorCameraMode(EKicksCameraMode NewMode);

	UFUNCTION(BlueprintCallable, Category = "Kicks|Spectator")
	void CycleFollowedAthlete(int32 Step = 1);

	UFUNCTION(BlueprintCallable, Category = "Kicks|Spectator")
	void FocusBallOnly();

	UFUNCTION(BlueprintCallable, Category = "Kicks|Spectator")
	void ToggleBroadcastHUD();

	UFUNCTION(BlueprintPure, Category = "Kicks|Spectator")
	AKicksCameraRig* GetCameraRig() const { return CameraRig; }

	UFUNCTION(BlueprintPure, Category = "Kicks|Spectator")
	AKicksAthleteCharacter* GetFollowedAthlete() const { return FollowedAthlete.Get(); }

	UFUNCTION(BlueprintPure, Category = "Kicks|Spectator")
	bool IsBroadcastHUDVisible() const { return bBroadcastHUDVisible; }

	UPROPERTY(BlueprintAssignable, Category = "Kicks|Spectator")
	FOnKicksSpectatorCameraModeChanged OnSpectatorCameraModeChanged;

	UPROPERTY(BlueprintAssignable, Category = "Kicks|Spectator")
	FOnKicksSpectatorFollowedAthleteChanged OnFollowedAthleteChanged;

	UPROPERTY(BlueprintAssignable, Category = "Kicks|Spectator")
	FOnKicksSpectatorBroadcastHUDToggled OnBroadcastHUDToggled;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Spectator")
	TSubclassOf<AKicksCameraRig> CameraRigClass;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Kicks|Spectator")
	TObjectPtr<AKicksCameraRig> CameraRig;

	UPROPERTY(Transient)
	TWeakObjectPtr<AKicksAthleteCharacter> FollowedAthlete;

	UPROPERTY(Transient)
	TWeakObjectPtr<AKicksGameState> CachedGameState;

	UPROPERTY(BlueprintReadOnly, Category = "Kicks|Spectator")
	bool bBroadcastHUDVisible = true;

private:
	int32 FollowedAthleteIndex = INDEX_NONE;

	UFUNCTION()
	void HandleMatchBallChanged(AKicksBall* NewBall);

	void CollectActiveAthletes(TArray<AKicksAthleteCharacter*>& OutAthletes) const;
};
