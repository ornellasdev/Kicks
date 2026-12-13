#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Core/KicksTypes.h"
#include "KicksAttributeComponent.generated.h"

UCLASS(ClassGroup = (Kicks), meta = (BlueprintSpawnableComponent))
class KICKS_API UKicksAttributeComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UKicksAttributeComponent();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(BlueprintPure, Category = "Kicks|Attributes")
	const FKicksAthleteStats& GetStats() const { return Stats; }

	UFUNCTION(BlueprintCallable, Category = "Kicks|Attributes")
	void SetStats(const FKicksAthleteStats& NewStats);

	UFUNCTION(BlueprintPure, Category = "Kicks|Attributes")
	float GetNormalizedAcceleration() const { return FKicksAthleteStats::NormalizeStat(Stats.Acceleration); }

	UFUNCTION(BlueprintPure, Category = "Kicks|Attributes")
	float GetNormalizedSprintSpeed() const { return FKicksAthleteStats::NormalizeStat(Stats.SprintSpeed); }

	UFUNCTION(BlueprintPure, Category = "Kicks|Attributes")
	float GetNormalizedRunningAgility() const { return FKicksAthleteStats::NormalizeStat(Stats.RunningAgility); }

	UFUNCTION(BlueprintPure, Category = "Kicks|Attributes")
	float GetNormalizedStamina() const { return FKicksAthleteStats::NormalizeStat(Stats.Stamina); }

	UFUNCTION(BlueprintPure, Category = "Kicks|Attributes")
	float GetNormalizedBallControl() const { return FKicksAthleteStats::NormalizeStat(Stats.BallControl); }

	UFUNCTION(BlueprintPure, Category = "Kicks|Attributes")
	float GetNormalizedCloseDribbling() const { return FKicksAthleteStats::NormalizeStat(Stats.CloseDribbling); }

	UFUNCTION(BlueprintPure, Category = "Kicks|Attributes")
	float GetNormalizedStrength() const { return FKicksAthleteStats::NormalizeStat(Stats.Strength); }

	UFUNCTION(BlueprintPure, Category = "Kicks|Attributes")
	float GetNormalizedShortPassing() const { return FKicksAthleteStats::NormalizeStat(Stats.ShortPassing); }

	UFUNCTION(BlueprintPure, Category = "Kicks|Attributes")
	float GetNormalizedLongPassing() const { return FKicksAthleteStats::NormalizeStat(Stats.LongPassing); }

	UFUNCTION(BlueprintPure, Category = "Kicks|Attributes")
	float GetNormalizedVisionCurve() const { return FKicksAthleteStats::NormalizeStat(Stats.VisionCurve); }

	UFUNCTION(BlueprintPure, Category = "Kicks|Attributes")
	float GetNormalizedFinishing() const { return FKicksAthleteStats::NormalizeStat(Stats.Finishing); }

	UFUNCTION(BlueprintPure, Category = "Kicks|Attributes")
	float GetNormalizedShotPower() const { return FKicksAthleteStats::NormalizeStat(Stats.ShotPower); }

	UFUNCTION(BlueprintPure, Category = "Kicks|Attributes")
	float GetNormalizedComposureLongShots() const { return FKicksAthleteStats::NormalizeStat(Stats.ComposureLongShots); }

	UFUNCTION(BlueprintPure, Category = "Kicks|Attributes")
	float GetNormalizedStandingTackle() const { return FKicksAthleteStats::NormalizeStat(Stats.StandingTackle); }

	UFUNCTION(BlueprintPure, Category = "Kicks|Attributes")
	float GetNormalizedSlidingTackle() const { return FKicksAthleteStats::NormalizeStat(Stats.SlidingTackle); }

	UFUNCTION(BlueprintPure, Category = "Kicks|Attributes")
	float GetNormalizedInterceptions() const { return FKicksAthleteStats::NormalizeStat(Stats.Interceptions); }

	UFUNCTION(BlueprintPure, Category = "Kicks|Attributes|Goalkeeper")
	float GetNormalizedGKReflexes() const { return FKicksAthleteStats::NormalizeStat(Stats.GKReflexes); }

	UFUNCTION(BlueprintPure, Category = "Kicks|Attributes|Goalkeeper")
	float GetNormalizedGKPositioning() const { return FKicksAthleteStats::NormalizeStat(Stats.GKPositioning); }

	UFUNCTION(BlueprintPure, Category = "Kicks|Attributes|Goalkeeper")
	float GetNormalizedGKDivingReach() const { return FKicksAthleteStats::NormalizeStat(Stats.GKDivingReach); }

	UFUNCTION(BlueprintPure, Category = "Kicks|Attributes|Goalkeeper")
	float GetNormalizedGKHandling() const { return FKicksAthleteStats::NormalizeStat(Stats.GKHandling); }

	UFUNCTION(BlueprintPure, Category = "Kicks|Attributes|Goalkeeper")
	float GetNormalizedGKRushSpeed() const { return FKicksAthleteStats::NormalizeStat(Stats.GKRushSpeed); }

	UFUNCTION(BlueprintPure, Category = "Kicks|Attributes|Goalkeeper")
	float GetNormalizedGKKicking() const { return FKicksAthleteStats::NormalizeStat(Stats.GKKicking); }

	UFUNCTION(BlueprintPure, Category = "Kicks|Attributes")
	int32 GetDribblingOverall() const
	{
		return (Stats.BallControl + Stats.CloseDribbling + Stats.Balance) / 3;
	}

	UFUNCTION(BlueprintPure, Category = "Kicks|Attributes|Pillars")
	int32 GetPaceOverall() const
	{
		return (Stats.Acceleration + Stats.SprintSpeed + Stats.RunningAgility) / 3;
	}

	UFUNCTION(BlueprintPure, Category = "Kicks|Attributes|Pillars")
	int32 GetShootingOverall() const
	{
		return (Stats.Finishing + Stats.ShotPower + Stats.ComposureLongShots) / 3;
	}

	UFUNCTION(BlueprintPure, Category = "Kicks|Attributes|Pillars")
	int32 GetPassingOverall() const
	{
		return (Stats.ShortPassing + Stats.LongPassing + Stats.VisionCurve) / 3;
	}

	UFUNCTION(BlueprintPure, Category = "Kicks|Attributes|Pillars")
	int32 GetDefendingOverall() const
	{
		return (Stats.StandingTackle + Stats.SlidingTackle + Stats.Interceptions) / 3;
	}

	UFUNCTION(BlueprintPure, Category = "Kicks|Attributes|Pillars")
	int32 GetPhysicalOverall() const
	{
		return (Stats.Stamina + Stats.Strength + Stats.JumpingAerial) / 3;
	}

	UFUNCTION(BlueprintPure, Category = "Kicks|Attributes|Pillars")
	int32 GetOverallRating(bool bIsGoalkeeper = false) const
	{
		if (bIsGoalkeeper)
		{
			return (Stats.GKReflexes + Stats.GKPositioning + Stats.GKDivingReach + Stats.GKHandling + Stats.GKRushSpeed + Stats.GKKicking) / 6;
		}
		return (GetPaceOverall() + GetShootingOverall() + GetPassingOverall() + GetDribblingOverall() + GetDefendingOverall() + GetPhysicalOverall()) / 6;
	}

	UFUNCTION(BlueprintPure, Category = "Kicks|Attributes")
	float GetWeakFootMultiplier() const
	{
		return FMath::Lerp(0.65f, 1.0f, FMath::Clamp(static_cast<float>(Stats.WeakFootStars - 1) / 4.0f, 0.0f, 1.0f));
	}

	UFUNCTION(BlueprintPure, Category = "Kicks|Attributes")
	bool HasPlayStyle(EKicksPlayStyle PlayStyle) const;

protected:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Replicated, Category = "Kicks|Attributes")
	FKicksAthleteStats Stats;
};
