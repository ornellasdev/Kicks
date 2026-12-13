#pragma once

#include "CoreMinimal.h"
#include "Core/KicksTypes.h"
#include "GameFramework/PlayerState.h"
#include "KicksPlayerState.generated.h"

/**
 * Estado replicado por jogador humano na partida (Home vs Away, conta, substituições, pausas e stats).
 */
UCLASS()
class KICKS_API AKicksPlayerState : public APlayerState
{
	GENERATED_BODY()

public:
	AKicksPlayerState();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(BlueprintCallable, Category = "Kicks|PlayerState")
	void SetAssignedTeamSide(EKicksTeamSide NewTeamSide);

	UFUNCTION(BlueprintPure, Category = "Kicks|PlayerState")
	EKicksTeamSide GetAssignedTeamSide() const { return AssignedTeamSide; }

	UFUNCTION(BlueprintCallable, Category = "Kicks|PlayerState")
	void SetKicksAccountId(const FString& NewAccountId);

	UFUNCTION(BlueprintPure, Category = "Kicks|PlayerState")
	const FString& GetKicksAccountId() const { return KicksAccountId; }

	UFUNCTION(BlueprintCallable, Category = "Kicks|PlayerState")
	bool ConsumeSubstitution();

	UFUNCTION(BlueprintCallable, Category = "Kicks|PlayerState")
	bool ConsumePause();

	UFUNCTION(BlueprintPure, Category = "Kicks|PlayerState")
	int32 GetSubstitutionsRemaining() const { return SubstitutionsRemaining; }

	UFUNCTION(BlueprintPure, Category = "Kicks|PlayerState")
	int32 GetPausesRemaining() const { return PausesRemaining; }

	UFUNCTION(BlueprintCallable, Category = "Kicks|PlayerState|Stats")
	void IncrementStatGoals(int32 Delta = 1);

	UFUNCTION(BlueprintCallable, Category = "Kicks|PlayerState|Stats")
	void IncrementStatShots(int32 Delta = 1);

	UFUNCTION(BlueprintCallable, Category = "Kicks|PlayerState|Stats")
	void IncrementStatPasses(int32 Delta = 1);

	UFUNCTION(BlueprintCallable, Category = "Kicks|PlayerState|Stats")
	void IncrementStatTacklesWon(int32 Delta = 1);

protected:
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Kicks|PlayerState")
	EKicksTeamSide AssignedTeamSide = EKicksTeamSide::None;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Kicks|PlayerState")
	FString KicksAccountId;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Kicks|PlayerState")
	int32 SubstitutionsRemaining = 5;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Kicks|PlayerState")
	int32 PausesRemaining = 3;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Kicks|PlayerState|Stats")
	int32 MatchGoals = 0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Kicks|PlayerState|Stats")
	int32 MatchShots = 0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Kicks|PlayerState|Stats")
	int32 MatchPasses = 0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Kicks|PlayerState|Stats")
	int32 MatchTacklesWon = 0;
};
