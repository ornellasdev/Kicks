#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/KicksTypes.h"
#include "KicksCameraRig.generated.h"

class UCameraComponent;

/**
 * Câmera competitiva independente do KICKS.
 * Suporta modo Competitivo Amplo (Fase 1 - 11v11) e já prevê
 * Câmera Pro (Fase 2 - Kicks Clubs) e Broadcast (Espectador).
 */
UCLASS()
class KICKS_API AKicksCameraRig : public AActor
{
	GENERATED_BODY()

public:
	AKicksCameraRig();

	virtual void Tick(float DeltaTime) override;

	UFUNCTION(BlueprintCallable, Category = "Kicks|Camera")
	void SetPrimaryTarget(AActor* NewTarget) { PrimaryTarget = NewTarget; }

	UFUNCTION(BlueprintCallable, Category = "Kicks|Camera")
	void SetSecondaryTarget(AActor* NewTarget) { SecondaryTarget = NewTarget; }

	UFUNCTION(BlueprintCallable, Category = "Kicks|Camera")
	void SetCameraMode(EKicksCameraMode NewMode) { CameraMode = NewMode; }

	UFUNCTION(BlueprintCallable, Category = "Kicks|Camera")
	void SnapToTargets();

	UFUNCTION(BlueprintPure, Category = "Kicks|Camera")
	EKicksCameraMode GetCameraMode() const { return CameraMode; }

	UFUNCTION(BlueprintCallable, Category = "Kicks|Camera|Config")
	void SetCameraHeight(float NewHeightCm) { HeightCm = FMath::Clamp(NewHeightCm, 800.0f, 4000.0f); }

	UFUNCTION(BlueprintCallable, Category = "Kicks|Camera|Config")
	void SetSidelineOffset(float NewOffsetCm) { SidelineOffsetCm = FMath::Clamp(NewOffsetCm, 1000.0f, 5000.0f); }

	UFUNCTION(BlueprintCallable, Category = "Kicks|Camera|Config")
	void SetFollowInterpSpeed(float NewSpeed) { FollowInterpSpeed = FMath::Clamp(NewSpeed, 1.0f, 20.0f); }

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Kicks|Camera")
	TObjectPtr<USceneComponent> RootScene;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Kicks|Camera")
	TObjectPtr<UCameraComponent> CameraComponent;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Camera|Config")
	EKicksCameraMode CameraMode = EKicksCameraMode::CompetitiveWide;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Camera|Config", meta = (ClampMin = "800.0", ClampMax = "4000.0"))
	float HeightCm = 1850.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Camera|Config", meta = (ClampMin = "1000.0", ClampMax = "5000.0"))
	float SidelineOffsetCm = 2400.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Camera|Config", meta = (ClampMin = "1.0", ClampMax = "20.0"))
	float FollowInterpSpeed = 6.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Camera|Config", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float PrimaryTargetWeight = 0.7f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Camera|Config")
	float PitchBoundsPaddingCm = 800.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Camera|Config", meta = (ClampMin = "30.0", ClampMax = "90.0"))
	float DefaultWideFOV = 52.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Camera|Config", meta = (ClampMin = "1200.0", ClampMax = "4500.0"))
	float BroadcastHeightCm = 2250.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Camera|Config", meta = (ClampMin = "1500.0", ClampMax = "6000.0"))
	float BroadcastSidelineOffsetCm = 3200.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Camera|Config", meta = (ClampMin = "0.1", ClampMax = "1.0"))
	float BroadcastPanFactorX = 0.55f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Camera|Config", meta = (ClampMin = "30.0", ClampMax = "75.0"))
	float BroadcastMidfieldFOV = 48.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Camera|Config", meta = (ClampMin = "25.0", ClampMax = "65.0"))
	float BroadcastPenaltyBoxFOV = 38.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Camera|Config", meta = (ClampMin = "200.0", ClampMax = "1000.0"))
	float ProFollowDistanceCm = 460.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Camera|Config", meta = (ClampMin = "80.0", ClampMax = "500.0"))
	float ProHeightOffsetCm = 195.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Camera|Config", meta = (ClampMin = "40.0", ClampMax = "90.0"))
	float ProFOV = 62.0f;

	UPROPERTY(Transient)
	TWeakObjectPtr<AActor> PrimaryTarget;

	UPROPERTY(Transient)
	TWeakObjectPtr<AActor> SecondaryTarget;

private:
	FVector ComputeFocusPoint() const;
	void ComputeCameraPose(FVector& OutLocation, FVector& OutLookAt, float& OutFOV, float& OutInterpSpeed) const;
};
