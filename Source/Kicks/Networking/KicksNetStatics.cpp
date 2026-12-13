#include "Networking/KicksNetStatics.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"

bool UKicksNetStatics::IsDedicatedServerWorld(const UObject* WorldContextObject)
{
	if (!GEngine || !WorldContextObject)
	{
		return false;
	}

	if (const UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull))
	{
		return World->GetNetMode() == NM_DedicatedServer;
	}

	return false;
}

float UKicksNetStatics::GetPlayerPingMs(const APlayerController* PC)
{
	if (PC)
	{
		if (const APlayerState* PS = PC->GetPlayerState<APlayerState>())
		{
			return FMath::Max(0.0f, PS->GetPingInMilliseconds());
		}
	}
	return 0.0f;
}

float UKicksNetStatics::ComputeCompensatedTimingDeltaSec(float RawDeltaToImpactSec, float HalfRttSec, float MaxCompensationSec)
{
	const float ClampedComp = FMath::Clamp(HalfRttSec, 0.0f, FMath::Max(0.0f, MaxCompensationSec));
	// Compensa apenas o atraso de chegada do pacote do cliente ao servidor
	return FMath::Max(0.0f, FMath::Abs(RawDeltaToImpactSec) - ClampedComp);
}
