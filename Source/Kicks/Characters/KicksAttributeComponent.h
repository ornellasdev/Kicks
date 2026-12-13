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
	bool HasPlayStyle(EKicksPlayStyle PlayStyle) const;

protected:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Replicated, Category = "Kicks|Attributes")
	FKicksAthleteStats Stats;
};
