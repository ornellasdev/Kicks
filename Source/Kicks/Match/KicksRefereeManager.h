#pragma once

#include "CoreMinimal.h"
#include "Core/KicksTypes.h"
#include "GameFramework/Actor.h"
#include "KicksRefereeManager.generated.h"

class AKicksAthleteCharacter;
class AKicksBall;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnKicksRefereeWhistle, const FKicksRefereeCall&, Call);

/**
 * Gerenciador de Arbitragem Autoritativo do KICKS:
 * - Saídas de bola (Lateral, Escanteio, Tiro de Meta).
 * - Faltas, Pênaltis e Cartões (Amarelo / 2º Amarelo / Vermelho).
 * - Impedimento (snapshot no momento do passe + apito ao tocar na bola).
 * - Execução ágil de bolas paradas com distância regulamentar de barreira (9,15m).
 */
UCLASS()
class KICKS_API AKicksRefereeManager : public AActor
{
	GENERATED_BODY()

public:
	AKicksRefereeManager();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void Tick(float DeltaTime) override;

	UFUNCTION(BlueprintCallable, Category = "Kicks|Referee")
	void RegisterFoul(
		AKicksAthleteCharacter* Defender,
		AKicksAthleteCharacter* Victim,
		EKicksTackleType TackleType,
		const FVector& ContactLocation
	);

	UFUNCTION(BlueprintCallable, Category = "Kicks|Referee")
	void SnapshotOffsideStateOnPass(AKicksAthleteCharacter* Passer);

	UFUNCTION(BlueprintCallable, Category = "Kicks|Referee")
	void ClearOffsideSnapshot();

	UFUNCTION(BlueprintCallable, Category = "Kicks|Referee")
	void TriggerSetPiece(const FKicksRefereeCall& Call);

	UFUNCTION(BlueprintPure, Category = "Kicks|Referee")
	const FKicksRefereeCall& GetActiveSetPieceCall() const { return ActiveSetPieceCall; }

	UPROPERTY(BlueprintAssignable, Category = "Kicks|Referee")
	FOnKicksRefereeWhistle OnRefereeWhistle;

protected:
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Kicks|Referee")
	FKicksRefereeCall ActiveSetPieceCall;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Referee|Config")
	float SetPieceAutoResumeSeconds = 8.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Referee|Config")
	float MinWallDistanceCm = 915.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Referee|Config")
	float OutOfBoundsToleranceCm = 14.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Referee|Stoppage")
	float SetPieceStoppageSeconds = 2.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Referee|Stoppage")
	float FoulStoppageSeconds = 4.0f;

private:
	TArray<TWeakObjectPtr<AKicksAthleteCharacter>> FlaggedOffsideAthletes;
	TWeakObjectPtr<AKicksAthleteCharacter> LastOffsidePasser;
	EKicksTeamSide OffsidePassTeam = EKicksTeamSide::None;
	float SetPieceTimerRemaining = 0.0f;

	void CheckOutOfBounds(class AKicksGameState* KicksGS, AKicksBall* MatchBall);
	void CheckOffsideViolation(AKicksBall* MatchBall);
	void UpdateActiveSetPiece(class AKicksGameState* KicksGS, AKicksBall* MatchBall, float DeltaTime);
	bool IsInsidePenaltyArea(const FVector& Location, EKicksTeamSide DefendingSide) const;
	void ArrangePlayersForSetPiece(const FKicksRefereeCall& Call);
};
