#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "Core/KicksTypes.h"
#include "KicksGameState.generated.h"

class AKicksAthleteCharacter;
class AKicksBall;
class AKicksTeamManager;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnKicksScoreChanged, int32, HomeScore, int32, AwayScore);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnKicksGoalScored, EKicksTeamSide, ScoringTeam, AKicksAthleteCharacter*, Scorer);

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

	UFUNCTION(BlueprintPure, Category = "Kicks|Match")
	AKicksTeamManager* GetTeamManager(EKicksTeamSide TeamSide) const;

	UFUNCTION(BlueprintCallable, Category = "Kicks|Match")
	void SetTeamManager(EKicksTeamSide TeamSide, AKicksTeamManager* Manager);

	UFUNCTION(BlueprintCallable, Category = "Kicks|Match")
	void AddScore(EKicksTeamSide ScoringTeam, AKicksAthleteCharacter* Scorer);

	UFUNCTION(BlueprintPure, Category = "Kicks|Match")
	int32 GetHomeScore() const { return HomeScore; }

	UFUNCTION(BlueprintPure, Category = "Kicks|Match")
	int32 GetAwayScore() const { return AwayScore; }

	UFUNCTION(BlueprintPure, Category = "Kicks|Match")
	float GetMatchTimeSeconds() const { return MatchTimeSeconds; }

	UPROPERTY(BlueprintAssignable, Category = "Kicks|Match")
	FOnKicksScoreChanged OnScoreChanged;

	UPROPERTY(BlueprintAssignable, Category = "Kicks|Match")
	FOnKicksGoalScored OnGoalScored;

protected:
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Kicks|Match")
	TObjectPtr<AKicksBall> MatchBall;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Kicks|Match")
	TObjectPtr<AKicksTeamManager> HomeTeamManager;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Kicks|Match")
	TObjectPtr<AKicksTeamManager> AwayTeamManager;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Kicks|Match")
	EKicksMatchPhase MatchPhase = EKicksMatchPhase::PreMatch;

	UPROPERTY(ReplicatedUsing = OnRep_Score, BlueprintReadOnly, Category = "Kicks|Match")
	int32 HomeScore = 0;

	UPROPERTY(ReplicatedUsing = OnRep_Score, BlueprintReadOnly, Category = "Kicks|Match")
	int32 AwayScore = 0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Kicks|Match")
	float MatchTimeSeconds = 0.0f;

	UFUNCTION()
	void OnRep_Score();
};
