#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "KicksMenuGameMode.generated.h"

/**
 * GameMode do menu principal offline (#16): sem atletas nem bola, só o controller e o HUD do menu.
 * Usado pelo mapa /Game/Maps/L_KicksMenu (World Settings > GameMode Override).
 */
UCLASS()
class KICKS_API AKicksMenuGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AKicksMenuGameMode();

protected:
	virtual void BeginPlay() override;
};
