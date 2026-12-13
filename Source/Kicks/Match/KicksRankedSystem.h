#pragma once

#include "CoreMinimal.h"
#include "Core/KicksTypes.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "KicksRankedSystem.generated.h"

/**
 * Regras matemáticas do Kicks Ranked (MMR/Elo, divisões, MD5 e soft reset bimestral).
 */
UCLASS()
class KICKS_API UKicksRankedSystem : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "Kicks|Ranked")
	static EKicksRankedDivision GetDivisionForMMR(int32 MMR, bool bIsTop500 = false);

	UFUNCTION(BlueprintPure, Category = "Kicks|Ranked")
	static int32 ComputeEloDelta(int32 PlayerMMR, int32 OpponentMMR, float ActualScore01, bool bIsPlacementMatch);

	UFUNCTION(BlueprintPure, Category = "Kicks|Ranked")
	static int32 ComputeSeasonSoftResetMMR(int32 PreviousSeasonMMR);
};
