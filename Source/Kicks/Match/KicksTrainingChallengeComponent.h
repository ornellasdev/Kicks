#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Core/KicksTypes.h"
#include "KicksTrainingChallengeComponent.generated.h"

class AKicksAthleteCharacter;
class UKicksDribblingComponent;
class UKicksShootingComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnKicksTrainingStatsUpdated, const FKicksTrainingSessionStats&, Stats);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnKicksTrainingTargetChanged, const FKicksTrainingTargetZone&, TargetZone);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnKicksTrainingFeedback, const FString&, FeedbackMessage, int32, PointsDelta);

/**
 * Gerencia pontuação, sequência (streak), metas de tempo, alvos nos ângulos do gol
 * e recordes pessoais para os 5 modos do Kicks Training.
 */
UCLASS(ClassGroup = (Kicks), meta = (BlueprintSpawnableComponent))
class KICKS_API UKicksTrainingChallengeComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UKicksTrainingChallengeComponent();

	UFUNCTION(BlueprintCallable, Category = "Kicks|Training")
	void BindToTrainingAttacker(AKicksAthleteCharacter* Attacker);

	UFUNCTION(BlueprintCallable, Category = "Kicks|Training")
	void StartTrainingMode(EKicksTrainingMode NewMode);

	UFUNCTION(BlueprintCallable, Category = "Kicks|Training")
	void TickChallenge(float DeltaTime);

	UFUNCTION(BlueprintCallable, Category = "Kicks|Training")
	void NotifyGoalScored(const FVector& BallImpactLocation);

	UFUNCTION(BlueprintCallable, Category = "Kicks|Training")
	void NotifyAttemptMissed(const FString& Reason);

	UFUNCTION(BlueprintCallable, Category = "Kicks|Training")
	void RollNextGoalTarget();

	UFUNCTION(BlueprintPure, Category = "Kicks|Training")
	const FKicksTrainingSessionStats& GetSessionStats() const { return SessionStats; }

	UFUNCTION(BlueprintPure, Category = "Kicks|Training")
	const FKicksTrainingTargetZone& GetActiveTargetZone() const { return ActiveTargetZone; }

	UFUNCTION(BlueprintPure, Category = "Kicks|Training")
	bool IsChallengeTimeExpired() const { return bChallengeTimeExpired; }

	UPROPERTY(BlueprintAssignable, Category = "Kicks|Training")
	FOnKicksTrainingStatsUpdated OnTrainingStatsUpdated;

	UPROPERTY(BlueprintAssignable, Category = "Kicks|Training")
	FOnKicksTrainingTargetChanged OnTrainingTargetChanged;

	UPROPERTY(BlueprintAssignable, Category = "Kicks|Training")
	FOnKicksTrainingFeedback OnTrainingFeedback;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	FKicksTrainingSessionStats SessionStats;
	FKicksTrainingTargetZone ActiveTargetZone;
	TMap<EKicksTrainingMode, int32> PersonalBestByMode;

	EKicksTimingResult LastShotTimingResult = EKicksTimingResult::None;
	bool bIsTimedChallenge = false;
	bool bChallengeTimeExpired = false;

	TWeakObjectPtr<UKicksShootingComponent> BoundShootingComp;
	TWeakObjectPtr<UKicksDribblingComponent> BoundDribblingComp;

	void UnbindCurrentAttacker();
	void AddScore(int32 PointsDelta, const FString& FeedbackMessage);

	UFUNCTION()
	void HandleShotExecuted(EKicksShotType ShotType, EKicksTimingResult TimingResult, float FinalPower01);

	UFUNCTION()
	void HandleSkillMoveExecuted(EKicksSkillMoveType SkillMove, bool bSpamPenalized);
};
