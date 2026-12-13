#pragma once

#include "CoreMinimal.h"
#include "Core/KicksTypes.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "KicksAthleteGenerator.generated.h"

/**
 * Gerador procedural local (preview/Arena) e validador oficial de Cap Competitivo (Zero Pay-to-Win).
 * Nota: O registro único global definitivo (SHA-256 + PostgreSQL UNIQUE) roda nas Azure Functions.
 */
UCLASS()
class KICKS_API UKicksAthleteGenerator : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	static constexpr int32 CompetitiveOutfieldCapPoints = 1260;
	static constexpr int32 StandardMaxSubStat = 95;
	static constexpr int32 ArchetypeSignatureMaxSubStat = 99;

	UFUNCTION(BlueprintPure, Category = "Kicks|Generator")
	static FString ComputePreviewDnaHash(const FString& FullName, const FString& NationalityCode, const FString& AppearanceDnaJson);

	UFUNCTION(BlueprintPure, Category = "Kicks|Generator")
	static FKicksProceduralAthleteRecord GenerateLocalPreviewAthlete(EKicksFieldRole PrimaryRole, int32 Seed);

	UFUNCTION(BlueprintPure, Category = "Kicks|Generator")
	static int32 CalculateOutfieldCapPointsUsed(const FKicksAthleteStats& Stats);

	UFUNCTION(BlueprintPure, Category = "Kicks|Generator")
	static bool ValidateCompetitiveCap(const FKicksAthleteStats& Stats, EKicksFieldRole PrimaryRole, FString& OutFailureReason);
};
