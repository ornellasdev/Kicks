#pragma once

#include "CoreMinimal.h"
#include "Core/KicksTypes.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Misc/DateTime.h"
#include "KicksArenaSystem.generated.h"

/**
 * Motor determinístico de regras do modo semanal Kicks Arena (estilo Knockouts):
 * - Bronze (20 tent.: 2/2/2) -> Prata (18 tent.: 3/2/2) -> Ouro (16 tent.: 4/3/2)
 *   -> Elite (14 tent.: 5/3/2) -> PRO ARENA (sem teto de vitórias, eliminado com 2 derrotas, Top 500).
 * - Janela: Sexta 09:00 UTC até Segunda 09:00 UTC, tentativa única sem reentrada.
 */
UCLASS()
class KICKS_API UKicksArenaSystem : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "Kicks|Arena")
	static FKicksArenaLeagueRule GetLeagueRule(EKicksArenaLeague League);

	UFUNCTION(BlueprintPure, Category = "Kicks|Arena")
	static int32 GetWinsRequiredForSubdivision(EKicksArenaLeague League, int32 SubdivisionIndex);

	UFUNCTION(BlueprintPure, Category = "Kicks|Arena")
	static int32 GetRemainingWinsNeededToPromote(const FKicksArenaWeeklyRun& Run);

	UFUNCTION(BlueprintPure, Category = "Kicks|Arena")
	static FKicksArenaWeeklyRun CreateInitialWeeklyRun(const FString& EventWeekId, EKicksArenaLeague StartingLeague);

	UFUNCTION(BlueprintPure, Category = "Kicks|Arena")
	static bool CanPlayAnotherArenaMatch(const FKicksArenaWeeklyRun& Run);

	UFUNCTION(BlueprintPure, Category = "Kicks|Arena")
	static FKicksArenaWeeklyRun ApplyMatchResult(const FKicksArenaWeeklyRun& CurrentRun, bool bWon);

	UFUNCTION(BlueprintPure, Category = "Kicks|Arena")
	static FKicksArenaRewardSummary CalculateRewardSummary(const FKicksArenaWeeklyRun& Run, int32 ProArenaLeaderboardRank = 0);

	UFUNCTION(BlueprintPure, Category = "Kicks|Arena")
	static bool IsArenaWeekendOpenUtc(const FDateTime& UtcNow);

	UFUNCTION(BlueprintPure, Category = "Kicks|Arena")
	static FString GetCurrentEventWeekIdUtc(const FDateTime& UtcNow);
};
