#pragma once

#include "CoreMinimal.h"
#include "Core/KicksTypes.h"
#include "Engine/GameInstance.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "KicksGameInstance.generated.h"

/** Modos jogáveis offline escolhidos no menu principal (#16). */
UENUM(BlueprintType)
enum class EKicksOfflineMode : uint8
{
	Training        UMETA(DisplayName = "Treino 1v1 contra o goleiro"),
	VersusCPU       UMETA(DisplayName = "Partida contra a CPU"),
	LocalTwoPlayers UMETA(DisplayName = "Partida com 2 jogadores (mesmo PC)")
};

/**
 * Instância persistente do KICKS entre menus e partidas:
 * armazena modo ativo, regras de Custom Match, configurações de HUD e cache de perfil/elenco.
 */
UCLASS()
class KICKS_API UKicksGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	virtual void Init() override;
	virtual void Shutdown() override;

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

	// --- Fluxo offline (#15, #16) ---

	/** Abre o mapa do modo escolhido e guarda a escolha para o GameMode da partida. */
	UFUNCTION(BlueprintCallable, Category = "Kicks|Session")
	void StartOfflineSession(EKicksOfflineMode Mode);

	/** Volta para o menu principal, desfazendo o segundo jogador local se houver. */
	UFUNCTION(BlueprintCallable, Category = "Kicks|Session")
	void ReturnToMainMenu();

	/** Reabre o mesmo modo offline (botão "Jogar de novo" da tela de resultado). */
	UFUNCTION(BlueprintCallable, Category = "Kicks|Session")
	void RestartOfflineSession();

	UFUNCTION(BlueprintPure, Category = "Kicks|Session")
	EKicksOfflineMode GetOfflineMode() const { return OfflineMode; }

	UFUNCTION(BlueprintPure, Category = "Kicks|Session")
	bool WantsLocalTwoPlayers() const { return OfflineMode == EKicksOfflineMode::LocalTwoPlayers; }

	/** Garante o número de jogadores locais pedido (cria/remove o 2º jogador) e redistribui os controles. */
	UFUNCTION(BlueprintCallable, Category = "Kicks|Input")
	void EnsureLocalPlayerCount(int32 DesiredCount);

	/**
	 * Distribui dispositivos entre jogadores locais. O dispositivo padrão (teclado/mouse e o primeiro controle)
	 * fica sempre com o jogador 0; os outros vão, em ordem de id, para os jogadores seguintes.
	 * Com 1 jogador, tudo vai para o jogador 0. Puro para poder ser testado.
	 */
	static TArray<int32> ComputeDevicePlayerAssignment(const TArray<int32>& DeviceIds, int32 DefaultDeviceId, int32 NumLocalPlayers);

	/** Caminhos dos mapas offline. */
	static const TCHAR* MainMenuMapPath;
	static const TCHAR* TrainingMapPath;
	static const TCHAR* StadiumMapPath;

protected:
	/**
	 * No Linux o UE liga cada gamepad a um PlatformUser próprio (gamepad N -> usuário N).
	 * Com só um jogador local, o controle que não for o "Gamepad 0" é descartado pelo viewport.
	 * Quando ativo, os controles conectados são redistribuídos pelos jogadores locais
	 * (com 1 jogador, todos vão para ele; com 2, veja ComputeDevicePlayerAssignment).
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Input")
	bool bRouteAllGamepadsToFirstPlayer = true;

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

	UPROPERTY(BlueprintReadOnly, Category = "Kicks|Session")
	EKicksOfflineMode OfflineMode = EKicksOfflineMode::Training;

private:
	void RouteGamepadsToLocalPlayers();
	void HandleInputDeviceConnectionChange(EInputDeviceConnectionState NewState, FPlatformUserId PlatformUserId, FInputDeviceId InputDeviceId);

	FDelegateHandle InputDeviceConnectionHandle;
};
