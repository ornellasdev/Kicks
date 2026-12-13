#pragma once

#include "CoreMinimal.h"
#include "Core/KicksTypes.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "KicksBrandTheme.generated.h"

/**
 * Paleta oficial e tokens visuais do KICKS Brand Guide v2.0 para UMG e Slate:
 * - Preto Carbono (#101014), Carbono 800 (#1C1C23), Carbono 700 (#2A2A33), Branco (#FFFFFF)
 * - Roxo Elétrico (#7C3AED), Roxo Profundo (#5B21B6), Lilás (#C4B5FD), Verde Neon (#BFFF00)
 * - Cores funcionais e divisões do Kicks Ranked / Kicks Arena.
 */
UCLASS()
class KICKS_API UKicksBrandTheme : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "Kicks|Brand|Palette")
	static FLinearColor GetCarbonColor();

	UFUNCTION(BlueprintPure, Category = "Kicks|Brand|Palette")
	static FLinearColor GetCarbon800Color();

	UFUNCTION(BlueprintPure, Category = "Kicks|Brand|Palette")
	static FLinearColor GetCarbon700Color();

	UFUNCTION(BlueprintPure, Category = "Kicks|Brand|Palette")
	static FLinearColor GetWhiteColor();

	UFUNCTION(BlueprintPure, Category = "Kicks|Brand|Palette")
	static FLinearColor GetElectricPurpleColor();

	UFUNCTION(BlueprintPure, Category = "Kicks|Brand|Palette")
	static FLinearColor GetDeepPurpleColor();

	UFUNCTION(BlueprintPure, Category = "Kicks|Brand|Palette")
	static FLinearColor GetLilacColor();

	UFUNCTION(BlueprintPure, Category = "Kicks|Brand|Palette")
	static FLinearColor GetNeonGreenColor();

	UFUNCTION(BlueprintPure, Category = "Kicks|Brand|Functional")
	static FLinearColor GetErrorColor();

	UFUNCTION(BlueprintPure, Category = "Kicks|Brand|Functional")
	static FLinearColor GetAlertColor();

	UFUNCTION(BlueprintPure, Category = "Kicks|Brand|Functional")
	static FLinearColor GetAwayRadarPinkColor();

	UFUNCTION(BlueprintPure, Category = "Kicks|Brand|Functional")
	static FLinearColor GetPitchGreenRefColor();

	UFUNCTION(BlueprintPure, Category = "Kicks|Brand|Ranked")
	static FLinearColor GetRankedDivisionColor(EKicksRankedDivision Division);

	UFUNCTION(BlueprintPure, Category = "Kicks|Brand|Arena")
	static FLinearColor GetArenaLeagueColor(EKicksArenaLeague League);
};
