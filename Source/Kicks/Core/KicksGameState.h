#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "Core/KicksTypes.h"
#include "KicksGameState.generated.h"

class AKicksBall;

UCLASS()
class KICKS_API AKicksGameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	AKicksGameState();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(BlueprintPure, Category = "Kicks|Match")
	EKicksMatchPhase GetMatchPhase() const { return MatchPhase; }

	UFUNCTION(BlueprintCallable, Category = "Kicks|Match")
	void SetMatchPhase(EKicksMatchPhase NewPhase);

	UFUNCTION(BlueprintPure, Category = "Kicks|Match")
	AKicksBall* GetMatchBall() const { return MatchBall; }

	UFUNCTION(BlueprintCallable, Category = "Kicks|Match")
	void SetMatchBall(AKicksBall* NewBall);

protected:
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Kicks|Match")
	TObjectPtr<AKicksBall> MatchBall;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Kicks|Match")
	EKicksMatchPhase MatchPhase = EKicksMatchPhase::PreMatch;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Kicks|Match")
	int32 HomeScore = 0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Kicks|Match")
	int32 AwayScore = 0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Kicks|Match")
	float MatchTimeSeconds = 0.0f;
};
