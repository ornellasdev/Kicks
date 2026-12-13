#pragma once

#include "CoreMinimal.h"
#include "Core/KicksTypes.h"
#include "GameFramework/Actor.h"
#include "KicksGoalVolume.generated.h"

class UBoxComponent;

/**
 * Volume de detecção oficial de gol (tecnologia da linha do gol).
 * Valida que o centro da bola ultrapassou completamente a linha + raio oficial (11 cm)
 * dentro da largura e altura da baliza antes de registrar o gol no GameMode.
 */
UCLASS()
class KICKS_API AKicksGoalVolume : public AActor
{
	GENERATED_BODY()

public:
	AKicksGoalVolume();

	virtual void Tick(float DeltaTime) override;

	UFUNCTION(BlueprintCallable, Category = "Kicks|Match|Goal")
	void ConfigureForTeamSide(EKicksTeamSide NewDefendingTeamSide);

	UFUNCTION(BlueprintPure, Category = "Kicks|Match|Goal")
	EKicksTeamSide GetDefendingTeamSide() const { return DefendingTeamSide; }

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Kicks|Match|Goal")
	TObjectPtr<UBoxComponent> GoalTrigger;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Match|Goal")
	EKicksTeamSide DefendingTeamSide = EKicksTeamSide::Away;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Match|Goal")
	float GoalLineX = KicksPitchConstants::HalfLengthCm;
};
