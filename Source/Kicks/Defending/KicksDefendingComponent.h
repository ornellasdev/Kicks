#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Core/KicksTypes.h"
#include "KicksDefendingComponent.generated.h"

class AKicksAthleteCharacter;
class AKicksBall;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnKicksTackleExecuted, EKicksTackleType, TackleType, bool, bWonBall);

/**
 * Sistema defensivo 100% manual do KICKS:
 * - Contenção / Jockey (L2/LT): postura baixa orientada para a bola sem roubo automático.
 * - Desarme em pé (O/B): bote direcional com janela real de recuperação se errar.
 * - Carrinho (Quadrado/X): deslize direcional de longo alcance e alto risco.
 */
UCLASS(ClassGroup = (Kicks), meta = (BlueprintSpawnableComponent))
class KICKS_API UKicksDefendingComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UKicksDefendingComponent();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION(BlueprintCallable, Category = "Kicks|Defending")
	void SetJockeying(bool bNewJockeying);

	UFUNCTION(BlueprintCallable, Category = "Kicks|Defending")
	void PerformStandingTackle(bool bLunge = false);

	UFUNCTION(BlueprintCallable, Category = "Kicks|Defending")
	void PerformSlidingTackle();

	UFUNCTION(BlueprintPure, Category = "Kicks|Defending")
	bool IsJockeying() const { return bIsJockeying; }

	UFUNCTION(BlueprintPure, Category = "Kicks|Defending")
	EKicksDefendState GetDefendState() const { return DefendState; }

	UFUNCTION(BlueprintPure, Category = "Kicks|Defending")
	bool IsDefendingActionBusy() const { return DefendState != EKicksDefendState::Idle; }

	UPROPERTY(BlueprintAssignable, Category = "Kicks|Defending")
	FOnKicksTackleExecuted OnTackleExecuted;

protected:
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Kicks|Defending")
	bool bIsJockeying = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Kicks|Defending")
	EKicksDefendState DefendState = EKicksDefendState::Idle;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Defending|Standing")
	float StandTackleReachCm = 130.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Defending|Standing")
	float StandTackleRecoverySec = 0.42f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Defending|Standing")
	float StandTackleStaminaCost = 7.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Defending|Standing")
	float StandTackleFatigueCost = 0.6f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Defending|Sliding")
	float SlideTackleReachCm = 175.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Defending|Sliding")
	float SlideDurationSec = 0.32f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Defending|Sliding")
	float SlideSpeedCmPerSec = 980.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Defending|Sliding")
	float SlideRecoverySec = 0.65f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Defending|Sliding")
	float SlideStaminaCost = 14.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Defending|Sliding")
	float SlideFatigueCost = 1.6f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Defending|Config")
	float TackleConeMinDot = 0.35f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Defending|Config")
	float JockeyRotationSpeed = 12.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Defending|Config")
	float FoulContactRadiusCm = 92.0f;

	// --- Contato físico (bote, desarme e carrinho) ---
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Defending|Contact")
	float StandContactRadiusCm = 105.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Defending|Contact")
	float SlideContactRadiusCm = 120.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Defending|Contact")
	float StandContactPushSpeed = 320.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Defending|Contact")
	float SlideContactPushSpeed = 480.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Defending|Contact")
	float ContactStumbleSeconds = 0.45f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Defending|Contact")
	float ContactFallSeconds = 1.1f;

	/** Velocidade da bola que espirra quando o bote pega o corpo e não a bola. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Defending|Contact")
	float LooseBallPopSpeed = 520.0f;

	/** Tempo em que o atleta desarmado não pode dominar a bola de volta. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Defending|Contact")
	float DispossessedLockoutSec = 0.45f;

	/** Durante uma finta, o desarme só acerta a bola a esta distância (e de frente). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Defending|Contact")
	float EvadedTackleMaxDistCm = 70.0f;

private:
	float StateTimerRemaining = 0.0f;
	FVector SlideDirection = FVector::ForwardVector;
	bool bSlideWonBall = false;
	bool bSlideCommittedFoul = false;
	bool bSlideContactResolved = false;

	AKicksBall* ResolveMatchBall() const;
	FVector ResolveManualTackleDirection(const AKicksAthleteCharacter* Athlete) const;
	bool TryDispossessBall(AKicksAthleteCharacter* Defender, const FVector& TackleDir, float MaxReachCm, float KickImpulseSpeed, bool bClaim = false);
	bool TryDetectFoulOnMissedTackle(AKicksAthleteCharacter* Defender, const FVector& TackleDir, EKicksTackleType TackleType);
	/** Aplica o contato físico no adversário atingido; retorna se houve contato. */
	bool ResolveTackleContact(AKicksAthleteCharacter* Defender, const FVector& TackleDir, EKicksTackleType TackleType, bool bWonBall, bool bFoul);
	void UpdateJockeyFacing(AKicksAthleteCharacter* Athlete, float DeltaTime) const;

	UFUNCTION(NetMulticast, Unreliable)
	void Multicast_OnTackleExecuted(EKicksTackleType TackleType, bool bWonBall);
};
