#pragma once

#include "CoreMinimal.h"
#include "Core/KicksTypes.h"
#include "Engine/GameInstance.h"
#include "KicksGameInstance.generated.h"

/**
 * Instância persistente do KICKS entre menus e partidas:
 * armazena modo ativo, regras de Custom Match, configurações de HUD e cache de perfil/elenco.
 */
UCLASS()
class KICKS_API UKicksGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Kicks|Session")
	void SetActiveMatchType(EKicksMatchType NewMatchType) { ActiveMatchType = NewMatchType; }

	UFUNCTION(BlueprintPure, Category = "Kicks|Session")
	EKicksMatchType GetActiveMatchType() const { return ActiveMatchType; }

	UFUNCTION(BlueprintCallable, Category = "Kicks|Session")
	void SetActiveCustomMatchSettings(const FKicksCustomMatchSettings& NewSettings) { ActiveCustomMatchSettings = NewSettings; }

	UFUNCTION(BlueprintPure, Category = "Kicks|Session")
	const FKicksCustomMatchSettings& GetActiveCustomMatchSettings() const { return ActiveCustomMatchSettings; }

	UFUNCTION(BlueprintCallable, Category = "Kicks|Session")
	void SetCachedProfile(const FKicksPlayerProfile& NewProfile) { CachedProfile = NewProfile; }

	UFUNCTION(BlueprintPure, Category = "Kicks|Session")
	const FKicksPlayerProfile& GetCachedProfile() const { return CachedProfile; }

	UFUNCTION(BlueprintCallable, Category = "Kicks|Settings")
	void SetHUDSettings(const FKicksHUDVisibilitySettings& NewSettings) { HUDSettings = NewSettings; }

	UFUNCTION(BlueprintPure, Category = "Kicks|Settings")
	const FKicksHUDVisibilitySettings& GetHUDSettings() const { return HUDSettings; }

	UFUNCTION(BlueprintCallable, Category = "Kicks|Roster")
	void SetLocalRosterCache(const TArray<FKicksProceduralAthleteRecord>& NewRoster) { LocalRosterCache = NewRoster; }

	UFUNCTION(BlueprintPure, Category = "Kicks|Roster")
	TArray<FKicksProceduralAthleteRecord> GetLocalRosterCache() const { return LocalRosterCache; }

	UFUNCTION(BlueprintCallable, Category = "Kicks|Arena")
	void SetCachedArenaRun(const FKicksArenaWeeklyRun& NewRun) { CachedArenaRun = NewRun; }

	UFUNCTION(BlueprintPure, Category = "Kicks|Arena")
	const FKicksArenaWeeklyRun& GetCachedArenaRun() const { return CachedArenaRun; }

protected:
	UPROPERTY(BlueprintReadOnly, Category = "Kicks|Session")
	EKicksMatchType ActiveMatchType = EKicksMatchType::Ranked1v1;

	UPROPERTY(BlueprintReadOnly, Category = "Kicks|Session")
	FKicksCustomMatchSettings ActiveCustomMatchSettings;

	UPROPERTY(BlueprintReadOnly, Category = "Kicks|Session")
	FKicksPlayerProfile CachedProfile;

	UPROPERTY(BlueprintReadOnly, Category = "Kicks|Settings")
	FKicksHUDVisibilitySettings HUDSettings;

	UPROPERTY(BlueprintReadOnly, Category = "Kicks|Roster")
	TArray<FKicksProceduralAthleteRecord> LocalRosterCache;

	UPROPERTY(BlueprintReadOnly, Category = "Kicks|Arena")
	FKicksArenaWeeklyRun CachedArenaRun;
};
