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

	UPROPERTY(Transient)
	TWeakObjectPtr<AActor> PrimaryTarget;

	UPROPERTY(Transient)
	TWeakObjectPtr<AActor> SecondaryTarget;

private:
	FVector ComputeFocusPoint() const;
};
