#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "KicksAthleteCharacter.generated.h"

class UKicksAttributeComponent;
class UKicksBallControlComponent;
class UKicksMovementComponent;
class UKicksStaminaComponent;

/**
 * Atleta jogável do KICKS.
 * Desacoplado de quem o controla: aceita intenções tanto de AKicksTeamPlayerController (1v1),
 * quanto de AKicksProPlayerController (Kicks Clubs) ou AKicksAIController.
 */
UCLASS()
class KICKS_API AKicksAthleteCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	explicit AKicksAthleteCharacter(const FObjectInitializer& ObjectInitializer);

	UFUNCTION(BlueprintCallable, Category = "Kicks|Athlete|Input")
	void ApplyMoveIntent(const FVector2D& WorldMoveDirection);

	UFUNCTION(BlueprintCallable, Category = "Kicks|Athlete|Input")
	void SetSprintIntent(bool bWantsSprint);

	UFUNCTION(BlueprintCallable, Category = "Kicks|Athlete|Input")
	void SetShieldIntent(bool bWantsShield);

	UFUNCTION(BlueprintPure, Category = "Kicks|Athlete")
	UKicksMovementComponent* GetKicksMovement() const;

	UFUNCTION(BlueprintPure, Category = "Kicks|Athlete")
	UKicksAttributeComponent* GetAttributeComponent() const { return AttributeComponent; }

	UFUNCTION(BlueprintPure, Category = "Kicks|Athlete")
	UKicksStaminaComponent* GetStaminaComponent() const { return StaminaComponent; }

	UFUNCTION(BlueprintPure, Category = "Kicks|Athlete")
	UKicksBallControlComponent* GetBallControlComponent() const { return BallControlComponent; }

	UFUNCTION(BlueprintPure, Category = "Kicks|Athlete")
	FVector GetLastMoveIntentWorld() const { return LastMoveIntentWorld; }

	UFUNCTION(BlueprintPure, Category = "Kicks|Athlete")
	bool HasBallControl() const;

	UFUNCTION(BlueprintPure, Category = "Kicks|Athlete")
	bool IsShielding() const;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Kicks|Components")
	TObjectPtr<UKicksAttributeComponent> AttributeComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Kicks|Components")
	TObjectPtr<UKicksStaminaComponent> StaminaComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Kicks|Components")
	TObjectPtr<UKicksBallControlComponent> BallControlComponent;

private:
	FVector LastMoveIntentWorld = FVector::ZeroVector;
};
