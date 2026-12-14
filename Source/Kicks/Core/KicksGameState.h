#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "Core/KicksTypes.h"
#include "KicksGameState.generated.h"

class AKicksAthleteCharacter;
class AKicksBall;
class AKicksRefereeManager;
class AKicksTeamManager;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnKicksScoreChanged, int32, HomeScore, int32, AwayScore);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnKicksGoalScored, EKicksTeamSide, ScoringTeam, AKicksAthleteCharacter*, Scorer);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnKicksMatchClockUpdated, float, ElapsedSeconds, EKicksMatchHalf, CurrentHalf, float, AddedStoppageSeconds);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnKicksMatchPhaseChanged, EKicksMatchPhase, NewPhase);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnKicksMatchBallChanged, AKicksBall*, NewBall);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnKicksLiveStatsUpdated, const FKicksMatchLiveStats&, LiveStats);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnKicksMatchPauseStateChanged, const FKicksMatchPauseState&, NewPauseState);

UCLASS()
class KICKS_API AKicksGameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	AKicksGameState();

	UFUNCTION(NetMulticast, Reliable)
	void Multicast_KickoffWhistle();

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

	UFUNCTION(BlueprintPure, Category = "Kicks|Match")
	AKicksRefereeManager* GetRefereeManager() const { return RefereeManager; }

	UFUNCTION(BlueprintCallable, Category = "Kicks|Match")
	void SetRefereeManager(AKicksRefereeManager* NewRefereeManager);

	UFUNCTION(BlueprintCallable, Category = "Kicks|Match")
	void AdvanceMatchClock(float DeltaTime);

	UFUNCTION(BlueprintCallable, Category = "Kicks|Match")
	void SetMatchClockState(float NewTimeSeconds, EKicksMatchHalf NewHalf);

	UFUNCTION(BlueprintPure, Category = "Kicks|Match")
	EKicksMatchHalf GetCurrentHalf() const { return CurrentHalf; }

	UFUNCTION(BlueprintPure, Category = "Kicks|Match")
	float GetHalfDurationSeconds() const { return HalfDurationSeconds; }

	UFUNCTION(BlueprintPure, Category = "Kicks|Match")
	float GetAddedStoppageSeconds() const { return AddedStoppageSeconds; }

	UFUNCTION(BlueprintCallable, Category = "Kicks|Match")
	void AddStoppageSeconds(float Seconds);

	UFUNCTION(BlueprintCallable, Category = "Kicks|Match")
	void ResetStoppageSeconds();

	UFUNCTION(BlueprintPure, Category = "Kicks|Match")
	FString GetFormattedMatchClock() const;

	UFUNCTION(BlueprintCallable, Category = "Kicks|Match")
	void AddScore(EKicksTeamSide ScoringTeam, AKicksAthleteCharacter* Scorer);

	UFUNCTION(BlueprintPure, Category = "Kicks|Match")
	int32 GetHomeScore() const { return HomeScore; }

	UFUNCTION(BlueprintPure, Category = "Kicks|Match")
	int32 GetAwayScore() const { return AwayScore; }

	UFUNCTION(BlueprintPure, Category = "Kicks|Match")
	float GetMatchTimeSeconds() const { return MatchTimeSeconds; }

	UFUNCTION(BlueprintPure, Category = "Kicks|Match")
	bool IsGoldenGoalActive() const { return CurrentHalf == EKicksMatchHalf::GoldenGoal; }

	UFUNCTION(BlueprintPure, Category = "Kicks|Match|Stats")
	const FKicksMatchLiveStats& GetLiveStats() const { return LiveStats; }

	UFUNCTION(BlueprintCallable, Category = "Kicks|Match|Stats")
	void RecordTeamShot(EKicksTeamSide TeamSide);

	UFUNCTION(BlueprintCallable, Category = "Kicks|Match|Stats")
	void RecordTeamPass(EKicksTeamSide TeamSide);

	UFUNCTION(BlueprintCallable, Category = "Kicks|Match|Stats")
	void RecordTeamSave(EKicksTeamSide TeamSide);

	void AccumulatePossessionSample(EKicksTeamSide ControllingTeam, float DeltaTime);

	UFUNCTION(BlueprintCallable, Category = "Kicks|Match|Pause")
	void SetPauseState(const FKicksMatchPauseState& NewPauseState);

	UFUNCTION(BlueprintPure, Category = "Kicks|Match|Pause")
	const FKicksMatchPauseState& GetPauseState() const { return PauseState; }

	UPROPERTY(BlueprintAssignable, Category = "Kicks|Match")
	FOnKicksScoreChanged OnScoreChanged;

	UPROPERTY(BlueprintAssignable, Category = "Kicks|Match")
	FOnKicksGoalScored OnGoalScored;

	UPROPERTY(BlueprintAssignable, Category = "Kicks|Match")
	FOnKicksMatchClockUpdated OnMatchClockUpdated;

	UPROPERTY(BlueprintAssignable, Category = "Kicks|Match")
	FOnKicksMatchPhaseChanged OnMatchPhaseChanged;

	UPROPERTY(BlueprintAssignable, Category = "Kicks|Match")
	FOnKicksMatchBallChanged OnMatchBallChanged;

	UPROPERTY(BlueprintAssignable, Category = "Kicks|Match|Stats")
	FOnKicksLiveStatsUpdated OnLiveStatsUpdated;

	UPROPERTY(BlueprintAssignable, Category = "Kicks|Match|Pause")
	FOnKicksMatchPauseStateChanged OnMatchPauseStateChanged;

protected:
	UPROPERTY(ReplicatedUsing = OnRep_MatchBall, BlueprintReadOnly, Category = "Kicks|Match")
	TObjectPtr<AKicksBall> MatchBall;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Kicks|Match")
	TObjectPtr<AKicksTeamManager> HomeTeamManager;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Kicks|Match")
	TObjectPtr<AKicksTeamManager> AwayTeamManager;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Kicks|Match")
	TObjectPtr<AKicksRefereeManager> RefereeManager;

	UPROPERTY(ReplicatedUsing = OnRep_MatchPhase, BlueprintReadOnly, Category = "Kicks|Match")
	EKicksMatchPhase MatchPhase = EKicksMatchPhase::PreMatch;

	UPROPERTY(ReplicatedUsing = OnRep_Score, BlueprintReadOnly, Category = "Kicks|Match")
	int32 HomeScore = 0;

	UPROPERTY(ReplicatedUsing = OnRep_Score, BlueprintReadOnly, Category = "Kicks|Match")
	int32 AwayScore = 0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Kicks|Match")
	float MatchTimeSeconds = 0.0f;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Kicks|Match")
	EKicksMatchHalf CurrentHalf = EKicksMatchHalf::FirstHalf;

	UPROPERTY(EditDefaultsOnly, Replicated, BlueprintReadOnly, Category = "Kicks|Match")
	float HalfDurationSeconds = KicksPitchConstants::DefaultHalfDurationSeconds;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Kicks|Match")
	float AddedStoppageSeconds = 0.0f;

	UPROPERTY(ReplicatedUsing = OnRep_LiveStats, BlueprintReadOnly, Category = "Kicks|Match|Stats")
	FKicksMatchLiveStats LiveStats;

	UPROPERTY(ReplicatedUsing = OnRep_PauseState, BlueprintReadOnly, Category = "Kicks|Match|Pause")
	FKicksMatchPauseState PauseState;

	UFUNCTION()
	void OnRep_Score();

	UFUNCTION()
	void OnRep_MatchPhase();

	UFUNCTION()
	void OnRep_MatchBall();

	UFUNCTION()
	void OnRep_LiveStats();

	UFUNCTION()
	void OnRep_PauseState();

private:
	float HomePossessionAccumSec = 0.0f;
	float AwayPossessionAccumSec = 0.0f;
	float PossessionSyncAccumulator = 0.0f;
};
