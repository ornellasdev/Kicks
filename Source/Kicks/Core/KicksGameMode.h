#pragma once

#include "CoreMinimal.h"
#include "Core/KicksTypes.h"
#include "GameFramework/GameModeBase.h"
#include "KicksGameMode.generated.h"

class AKicksAthleteCharacter;
class AKicksBall;
class AKicksGoalVolume;
class AKicksTeamManager;

UCLASS()
class KICKS_API AKicksGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AKicksGameMode();

	UFUNCTION(BlueprintCallable, Category = "Kicks|Match")
	void RegisterGoalScored(EKicksTeamSide ScoringTeam, AKicksAthleteCharacter* Scorer);

protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Match")
	TSubclassOf<AKicksBall> BallClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Match")
	TSubclassOf<AKicksGoalVolume> GoalVolumeClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Match")
	TSubclassOf<AKicksTeamManager> TeamManagerClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Match")
	bool bAutoSpawnGoalVolumes = true;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Match")
	float GoalResetDelaySeconds = 2.5f;

private:
	FTimerHandle GoalResetTimerHandle;

	void SpawnGoalVolumesIfNeeded();
	void SetupTeamManagersAndRoster(AKicksGameState* KicksGS);
	void ResetBallAfterGoal();
};
