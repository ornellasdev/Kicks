#include "Menu/KicksMenuGameMode.h"
#include "Core/KicksGameInstance.h"
#include "Menu/KicksMenuHUD.h"
#include "Menu/KicksMenuPlayerController.h"

AKicksMenuGameMode::AKicksMenuGameMode()
{
	DefaultPawnClass = nullptr;
	PlayerControllerClass = AKicksMenuPlayerController::StaticClass();
	HUDClass = AKicksMenuHUD::StaticClass();
}

void AKicksMenuGameMode::BeginPlay()
{
	Super::BeginPlay();

	// Voltando de uma partida a 2: o menu é controlado só pelo jogador 1.
	if (UKicksGameInstance* KicksGI = GetGameInstance<UKicksGameInstance>())
	{
		KicksGI->EnsureLocalPlayerCount(1);
	}
}
