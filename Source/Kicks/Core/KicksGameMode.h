#pragma once

#include "CoreMinimal.h"
#include "Core/KicksTypes.h"
#include "GameFramework/GameModeBase.h"
#include "KicksGameMode.generated.h"

class AKicksAthleteCharacter;
class AKicksBall;
class AKicksGameState;
class AKicksGoalVolume;
class AKicksPlayerState;
class AKicksRefereeManager;
class AKicksTeamManager;
class AKicksTeamPlayerController;

UCLASS()
class KICKS_API AKicksGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AKicksGameMode();

	virtual void PostLogin(APlayerController* NewPlayer) override;
	virtual void Logout(AController* Exiting) override;
	virtual void Tick(float DeltaTime) override;

	UFUNCTION(BlueprintCallable, Category = "Kicks|Match")
	virtual void RegisterGoalScored(EKicksTeamSide ScoringTeam, AKicksAthleteCharacter* Scorer);

	UFUNCTION(BlueprintCallable, Category = "Kicks|Match")
	void PositionTeamsForKickoff();

	UFUNCTION(BlueprintCallable, Category = "Kicks|Match|Pause")
	bool RequestMatchPause(AKicksTeamPlayerController* RequestingPC);

	UFUNCTION(BlueprintCallable, Category = "Kicks|Match|Pause")
	void ResumeFromMatchPause(AKicksTeamPlayerController* RequestingPC);

	UFUNCTION(BlueprintCallable, Category = "Kicks|Match|Substitution")
	bool RequestQueueSubstitution(AKicksTeamPlayerController* RequestingPC, int32 OutSlotIndex, int32 BenchIndex);

protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Match")
	TSubclassOf<AKicksBall> BallClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Match")
	TSubclassOf<AKicksGoalVolume> GoalVolumeClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Match")
	TSubclassOf<AKicksTeamManager> TeamManagerClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Match")
	TSubclassOf<AKicksRefereeManager> RefereeManagerClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Match")
	TSubclassOf<AKicksAthleteCharacter> AthleteClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Match")
	bool bAutoSpawnGoalVolumes = true;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Match")
	bool bAutoSpawnFull11v11Teams = true;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Match", meta = (ClampMin = "1", ClampMax = "11"))
	int32 PlayersPerTeam = 11;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Match")
	float GoalResetDelaySeconds = 2.5f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Match")
	float HalfTimePauseSeconds = 4.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Kicks|Match|Arena")
	bool bEnableGoldenGoalTiebreaker = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Match|Arena")
	float GoldenGoalPauseSeconds = 3.5f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Match|Pause")
	float PauseMaxDurationSeconds = 35.0f;

	void ResetBallToCenter(AKicksGameState* KicksGS);

private:
	void PrepareKickoff(AKicksGameState* State, EKicksTeamSide Side);
	EKicksTeamSide KickoffSide = EKicksTeamSide::Home;
	float KickoffRemaining = 0.f;

	FTimerHandle GoalResetTimerHandle;
	FTimerHandle HalfTimeTimerHandle;
	FTimerHandle GoldenGoalTimerHandle;
	bool bMatchActorsInitialized = false;
	bool bMatchResultReported = false;
	EKicksMatchPhase PhaseBeforePause = EKicksMatchPhase::Playing;
	float PauseSyncAccumulator = 0.0f;

	void EnsureMatchActorsInitialized();
	void SpawnGoalVolumesIfNeeded();
	void SetupRefereeManager(AKicksGameState* KicksGS);
	void SetupTeamManagersAndRoster(AKicksGameState* KicksGS);
	void FillTeamRosterToLimit(AKicksTeamManager* Manager, EKicksTeamSide Side);
	AKicksAthleteCharacter* FindStartingAthleteForTeam(const AKicksTeamManager* Manager) const;
	AKicksPlayerState* FindPlayerStateForTeam(const AKicksGameState* KicksGS, EKicksTeamSide TeamSide) const;
	void ActivateMatchPause(AKicksGameState* KicksGS, EKicksTeamSide RequestingTeam, AKicksPlayerState* RequestingPS);
	void ApplyPendingSubstitutionsForBothTeams(AKicksGameState* KicksGS);
	void ResetBallAfterGoal();
	void StartSecondHalf();
	void StartGoldenGoal();
	void ReportFinalMatchResultToPlayFab(const AKicksGameState* KicksGS);
};
