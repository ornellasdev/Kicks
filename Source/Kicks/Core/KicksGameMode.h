#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "KicksGameMode.generated.h"

UCLASS()
class KICKS_API AKicksGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AKicksGameMode();

protected:
	virtual void BeginPlay() override;
};
