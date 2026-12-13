#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "KicksAIController.generated.h"

/**
 * Controller de IA base do KICKS para atletas sem cursor humano (Fase 1)
 * e vagas não preenchidas no Kicks Clubs (Fase 2).
 */
UCLASS()
class KICKS_API AKicksAIController : public AAIController
{
	GENERATED_BODY()

public:
	AKicksAIController();
};
