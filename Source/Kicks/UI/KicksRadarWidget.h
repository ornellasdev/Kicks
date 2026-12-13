#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Core/KicksTypes.h"
#include "KicksRadarWidget.generated.h"

/**
 * Widget base do Radar Tático 2D do KICKS.
 * Projeta posições dos 22 atletas e da bola para coordenadas normalizadas [0..1, 0..1].
 */
UCLASS()
class KICKS_API UKicksRadarWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "Kicks|UI|Radar")
	TArray<FKicksRadarBlip> GatherRadarBlips() const;
};
