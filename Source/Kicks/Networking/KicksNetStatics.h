#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "KicksNetStatics.generated.h"

class APlayerController;

/**
 * Utilitários de rede competitiva para servidores dedicados (60 Hz) e compensação de latência do Timing.
 */
UCLASS()
class KICKS_API UKicksNetStatics : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "Kicks|Networking", meta = (WorldContext = "WorldContextObject"))
	static bool IsDedicatedServerWorld(const UObject* WorldContextObject);

	UFUNCTION(BlueprintPure, Category = "Kicks|Networking")
	static float GetPlayerPingMs(const APlayerController* PC);

	/**
	 * Compensa latência de ida (Half-RTT) na janela de Timing de finalização,
	 * limitada a MaxCompensationSec (padrão 80 ms) para evitar abuso de lag.
	 */
	UFUNCTION(BlueprintPure, Category = "Kicks|Networking")
	static float ComputeCompensatedTimingDeltaSec(float RawDeltaToImpactSec, float HalfRttSec, float MaxCompensationSec = 0.08f);
};
