#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "KicksBallControlComponent.generated.h"

class AKicksAthleteCharacter;
class AKicksBall;

/**
 * Gerencia domínio estável (inclusive em Sprint), condução física pelo LS
 * e postura de proteção de bola (L2/LT) mantendo a bola como corpo físico livre.
 */
UCLASS(ClassGroup = (Kicks), meta = (BlueprintSpawnableComponent))
class KICKS_API UKicksBallControlComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UKicksBallControlComponent();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION(BlueprintCallable, Category = "Kicks|BallControl")
	void SetShielding(bool bNewShielding);

	UFUNCTION(BlueprintPure, Category = "Kicks|BallControl")
	bool IsShielding() const { return bIsShielding; }

	UFUNCTION(BlueprintPure, Category = "Kicks|BallControl")
	bool HasBallControl() const { return bHasBallControl; }

	UFUNCTION(BlueprintPure, Category = "Kicks|BallControl")
	AKicksBall* GetControlledBall() const { return bHasBallControl ? ControlledBall.Get() : nullptr; }

	UFUNCTION(BlueprintCallable, Category = "Kicks|BallControl")
	void ReleaseBallControl();
	bool ClaimTackledBall(AKicksBall* Ball);

	/**
	 * Toque de drible: durante Duration a bola é conduzida na direção TouchDir (e mais longe do pé, LeadScale),
	 * sem perder a posse. Usado pelas fintas do analógico direito.
	 */
	void ApplyDribbleTouch(const FVector& TouchDir, float Duration, float LeadScale);

	/** Altura acima da qual a bola dominada é amortecida para o chão (peito/coxa). */
	static float GetAerialTrapHeightCm() { return 38.0f; }

protected:
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Kicks|BallControl")
	bool bHasBallControl = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Kicks|BallControl")
	bool bIsShielding = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|BallControl|Config")
	float ControlAcquireRadiusCm = 115.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|BallControl|Config")
	float ControlLoseRadiusCm = 180.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|BallControl|Config")
	float MaxControlHeightCm = 120.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|BallControl|Config")
	float WalkDribbleLeadCm = 62.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|BallControl|Config")
	float SprintDribbleLeadCm = 92.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|BallControl|Config")
	float ShieldDribbleLeadCm = 46.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|BallControl|Config")
	float DribbleFollowGain = 9.5f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|BallControl|Config")
	float MaxControlledBallSpeed = 1150.0f;

	/** Velocidade vertical mínima (para baixo) ao amortecer no peito/coxa uma bola dominada no alto. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|BallControl|Config")
	float AerialTrapDropSpeed = 420.0f;

private:
	TWeakObjectPtr<AKicksBall> ControlledBall;

	FVector DribbleTouchDir = FVector::ZeroVector;
	float DribbleTouchRemaining = 0.0f;
	float DribbleTouchLeadScale = 1.0f;

	/** Velocidade vertical da bola dominada: puxa para o chão quando ela está acima do pé. */
	float ComputeControlledVelZ(const AKicksAthleteCharacter* Athlete, const AKicksBall* Ball) const;

	AKicksBall* ResolveMatchBall() const;
	FVector GetDesiredControlDirection(const AKicksAthleteCharacter* Athlete) const;
	void HandleFirstTouchAcquire(AKicksAthleteCharacter* Athlete, AKicksBall* Ball);
	void UpdateDribbleFollow(AKicksAthleteCharacter* Athlete, AKicksBall* Ball);
};
