#include "Core/KicksGameInstance.h"
#include "Kicks.h"
#include "Engine/LocalPlayer.h"
#include "Containers/Ticker.h"

void UKicksGameInstance::Init()
{
	Super::Init();

	InputDeviceConnectionHandle = IPlatformInputDeviceMapper::Get().GetOnInputDeviceConnectionChange().AddUObject(
		this, &UKicksGameInstance::HandleInputDeviceConnectionChange);

	RouteGamepadsToFirstPlayer();
}

void UKicksGameInstance::Shutdown()
{
	IPlatformInputDeviceMapper::Get().GetOnInputDeviceConnectionChange().Remove(InputDeviceConnectionHandle);
	InputDeviceConnectionHandle.Reset();

	Super::Shutdown();
}

void UKicksGameInstance::RouteGamepadsToFirstPlayer()
{
	if (!bRouteAllGamepadsToFirstPlayer || GetNumLocalPlayers() > 1)
	{
		return; // split-screen local: cada controle continua com seu jogador
	}

	IPlatformInputDeviceMapper& Mapper = IPlatformInputDeviceMapper::Get();
	const ULocalPlayer* FirstPlayer = GetFirstGamePlayer();
	const FPlatformUserId TargetUser = FirstPlayer ? FirstPlayer->GetPlatformUserId() : Mapper.GetPrimaryPlatformUser();
	if (!TargetUser.IsValid())
	{
		return;
	}

	TArray<FInputDeviceId> Devices;
	Mapper.GetAllConnectedInputDevices(Devices);
	for (const FInputDeviceId Device : Devices)
	{
		const FPlatformUserId Owner = Mapper.GetUserForInputDevice(Device);
		if (Owner != TargetUser)
		{
			UE_LOG(LogKicks, Log, TEXT("Input: dispositivo %d (usuário %d) roteado para o jogador local %d"),
				Device.GetId(), Owner.GetInternalId(), TargetUser.GetInternalId());
			Mapper.Internal_ChangeInputDeviceUserMapping(Device, TargetUser, Owner);
		}
	}
}

void UKicksGameInstance::HandleInputDeviceConnectionChange(EInputDeviceConnectionState NewState, FPlatformUserId PlatformUserId, FInputDeviceId InputDeviceId)
{
	if (NewState != EInputDeviceConnectionState::Connected)
	{
		return;
	}

	// Estamos dentro do broadcast do próprio mapper: remapeia no próximo tick.
	FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateWeakLambda(this, [this](float)
	{
		RouteGamepadsToFirstPlayer();
		return false;
	}));
}
