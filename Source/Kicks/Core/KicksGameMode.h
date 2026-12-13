#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "KicksGameMode.generated.h"

class AKicksBall;

UCLASS()
class KICKS_API AKicksGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AKicksGameMode();

protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Match")
	TSubclassOf<AKicksBall> BallClass;
};
