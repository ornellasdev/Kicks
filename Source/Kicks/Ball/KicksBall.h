#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "KicksBall.generated.h"

class AKicksAthleteCharacter;
class USphereComponent;
class UStaticMeshComponent;
class UPrimitiveComponent;
class USoundBase;
struct FHitResult;

/**
 * Bola independente do KICKS (Chaos Physics + Efeito Magnus + atrito consistente).
 * Nunca é acoplada magneticamente ao pé do atleta: posse é apenas referência lógica
 * enquanto o deslocamento ocorre por impulsos físicos reais.
 */
UCLASS()
class KICKS_API AKicksBall : public AActor
{
	GENERATED_BODY()

public:
	AKicksBall();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void Tick(float DeltaTime) override;

	/** Aplica impulso linear + spin angular (chute, passe, cruzamento, condução). */
	UFUNCTION(BlueprintCallable, Category = "Kicks|Ball|Physics")
	void ApplyKickImpulse(
		const FVector& LinearVelocityImpulse,
		const FVector& AngularSpinRadPerSec,
		AKicksAthleteCharacter* Kicker,
		float ControlLockoutSeconds = 0.18f,
		bool bResetExistingVelocity = false
	);

	/** Define velocidade controlada para amortecimento do primeiro toque / condução curta. */
	UFUNCTION(BlueprintCallable, Category = "Kicks|Ball|Physics")
	void SetControlledVelocity(const FVector& TargetVelocity, AKicksAthleteCharacter* ControllerAthlete);

	UFUNCTION(BlueprintCallable, Category = "Kicks|Ball")
	void ReleaseControl(AKicksAthleteCharacter* PreviousController);

	UFUNCTION(BlueprintPure, Category = "Kicks|Ball")
	bool CanBeControlledBy(const AKicksAthleteCharacter* Athlete) const;

	/** Impede que Athlete (quem acabou de ser desarmado) domine a bola de volta por Seconds. */
	void LockOutDispossessed(AKicksAthleteCharacter* Athlete, float Seconds);

	UFUNCTION(BlueprintPure, Category = "Kicks|Ball")
	bool IsGrounded() const;

	UFUNCTION(BlueprintPure, Category = "Kicks|Ball")
	FVector GetBallVelocity() const;

	UFUNCTION(BlueprintPure, Category = "Kicks|Ball")
	AKicksAthleteCharacter* GetCurrentControllerAthlete() const { return CurrentControllerAthlete; }

	UFUNCTION(BlueprintPure, Category = "Kicks|Ball")
	AKicksAthleteCharacter* GetLastTouchAthlete() const { return LastTouchAthlete; }

	UFUNCTION(BlueprintPure, Category = "Kicks|Ball")
	USphereComponent* GetCollisionSphere() const { return CollisionSphere; }

	float GetMagnusCoefficient() const { return MagnusCoefficient; }

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Kicks|Ball")
	TObjectPtr<USphereComponent> CollisionSphere;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Kicks|Ball")
	TObjectPtr<UStaticMeshComponent> BallMesh;

	// Parâmetros calibráveis para realismo competitivo balanceado
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Ball|Physics")
	float BallMassKg = 0.43f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Ball|Physics")
	float MagnusCoefficient = 0.045f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Ball|Physics")
	float GrassRollingDeceleration = 260.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Ball|Physics")
	float AirDragCoefficient = 0.00018f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Ball|Physics")
	float PitchSurfaceZ = 0.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Ball|Physics")
	float GroundCheckToleranceCm = 6.0f;

	/** Som ao bater na trave/travessão (atores com a tag KicksGoalFrame). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Ball|Audio")
	TSoftObjectPtr<USoundBase> GoalFrameHitSound;

	/** Velocidade mínima (cm/s) para o choque na trave soar. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Ball|Audio")
	float GoalFrameHitMinSpeed = 300.0f;

	virtual void BeginPlay() override;

	UFUNCTION()
	void HandleBallHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit);

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Kicks|Ball")
	TObjectPtr<AKicksAthleteCharacter> CurrentControllerAthlete;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Kicks|Ball")
	TObjectPtr<AKicksAthleteCharacter> LastTouchAthlete;

private:
	TWeakObjectPtr<AKicksAthleteCharacter> LockedOutAthlete;
	float ControlLockoutRemaining = 0.0f;
	TWeakObjectPtr<AKicksAthleteCharacter> DispossessedAthlete;
	float DispossessedLockoutRemaining = 0.0f;
	float LastGoalFrameSoundTime = -10.0f;

	void ApplyAerodynamicsAndFriction(float DeltaTime);
};
