#include "Core/KicksGameInstance.h"
#include "Kicks.h"
#include "Containers/Ticker.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"

const TCHAR* UKicksGameInstance::MainMenuMapPath = TEXT("/Game/Maps/L_KicksMenu");
const TCHAR* UKicksGameInstance::TrainingMapPath = TEXT("/Game/Maps/L_KicksTraining");
const TCHAR* UKicksGameInstance::StadiumMapPath = TEXT("/Game/Maps/L_KicksStadium");

void UKicksGameInstance::Init()
{
	Super::Init();

	InputDeviceConnectionHandle = IPlatformInputDeviceMapper::Get().GetOnInputDeviceConnectionChange().AddUObject(
		this, &UKicksGameInstance::HandleInputDeviceConnectionChange);

	RouteGamepadsToLocalPlayers();
}

void UKicksGameInstance::Shutdown()
{
	IPlatformInputDeviceMapper::Get().GetOnInputDeviceConnectionChange().Remove(InputDeviceConnectionHandle);
	InputDeviceConnectionHandle.Reset();

	Super::Shutdown();
}

void UKicksGameInstance::StartOfflineSession(EKicksOfflineMode Mode)
{
	OfflineMode = Mode;

	const TCHAR* MapPath = StadiumMapPath;
	switch (Mode)
	{
	case EKicksOfflineMode::Training:
		SetActiveMatchType(EKicksMatchType::KicksTraining);
		MapPath = TrainingMapPath;
		break;
	case EKicksOfflineMode::VersusCPU:
	case EKicksOfflineMode::LocalTwoPlayers:
	default:
		SetActiveMatchType(EKicksMatchType::CustomMatch);
		MapPath = StadiumMapPath;
		break;
	}

	UE_LOG(LogKicks, Log, TEXT("Sessão offline: %s -> %s"), *UEnum::GetValueAsString(Mode), MapPath);
	UGameplayStatics::OpenLevel(this, FName(MapPath));
}

void UKicksGameInstance::RestartOfflineSession()
{
	StartOfflineSession(OfflineMode);
}

void UKicksGameInstance::ReturnToMainMenu()
{
	EnsureLocalPlayerCount(1);
	UE_LOG(LogKicks, Log, TEXT("Sessão offline: voltando ao menu principal"));
	UGameplayStatics::OpenLevel(this, FName(MainMenuMapPath));
}

void UKicksGameInstance::EnsureLocalPlayerCount(int32 DesiredCount)
{
	DesiredCount = FMath::Clamp(DesiredCount, 1, 2);

	while (GetNumLocalPlayers() > DesiredCount)
	{
		ULocalPlayer* Extra = GetLocalPlayerByIndex(GetNumLocalPlayers() - 1);
		if (!Extra || !RemoveLocalPlayer(Extra))
		{
			break;
		}
	}

	if (GetNumLocalPlayers() < DesiredCount)
	{
		if (UWorld* World = GetWorld())
		{
			for (int32 Index = GetNumLocalPlayers(); Index < DesiredCount; ++Index)
			{
				// Cria também o PlayerController; o GameMode atribui o lado Away no PostLogin.
				if (!UGameplayStatics::CreatePlayer(World, Index, true))
				{
					UE_LOG(LogKicks, Warning, TEXT("Não foi possível criar o jogador local %d"), Index);
					break;
				}
			}
		}
	}

	RouteGamepadsToLocalPlayers();
}

TArray<int32> UKicksGameInstance::ComputeDevicePlayerAssignment(const TArray<int32>& DeviceIds, int32 DefaultDeviceId, int32 NumLocalPlayers)
{
	TArray<int32> Result;
	Result.Init(0, DeviceIds.Num());
	if (NumLocalPlayers <= 1)
	{
		return Result;
	}

	TArray<int32> Order;
	for (int32 i = 0; i < DeviceIds.Num(); ++i)
	{
		if (DeviceIds[i] != DefaultDeviceId)
		{
			Order.Add(i);
		}
	}
	Order.Sort([&DeviceIds](int32 A, int32 B) { return DeviceIds[A] < DeviceIds[B]; });

	// Jogador 0 já tem o dispositivo padrão; os demais recebem 1 controle cada, em ordem.
	// Sobrando controles, eles ficam com o jogador 0.
	for (int32 Rank = 0; Rank < Order.Num(); ++Rank)
	{
		const int32 Player = Rank + 1;
		Result[Order[Rank]] = (Player < NumLocalPlayers) ? Player : 0;
	}
	return Result;
}

void UKicksGameInstance::RouteGamepadsToLocalPlayers()
{
	if (!bRouteAllGamepadsToFirstPlayer)
	{
		return;
	}

	IPlatformInputDeviceMapper& Mapper = IPlatformInputDeviceMapper::Get();
	const int32 NumPlayers = FMath::Max(1, GetNumLocalPlayers());

	TArray<FPlatformUserId> PlayerUsers;
	for (int32 Index = 0; Index < NumPlayers; ++Index)
	{
		const ULocalPlayer* LP = GetLocalPlayerByIndex(Index);
		FPlatformUserId User = LP ? LP->GetPlatformUserId() : FPlatformUserId();
		if (!User.IsValid() && Index == 0)
		{
			User = Mapper.GetPrimaryPlatformUser();
		}
		PlayerUsers.Add(User);
	}
	if (!PlayerUsers[0].IsValid())
	{
		return;
	}

	TArray<FInputDeviceId> Devices;
	Mapper.GetAllConnectedInputDevices(Devices);
	TArray<int32> DeviceIds;
	for (const FInputDeviceId Device : Devices)
	{
		DeviceIds.Add(Device.GetId());
	}

	const TArray<int32> Assignment = ComputeDevicePlayerAssignment(DeviceIds, Mapper.GetDefaultInputDevice().GetId(), NumPlayers);
	for (int32 i = 0; i < Devices.Num(); ++i)
	{
		const FPlatformUserId Target = PlayerUsers.IsValidIndex(Assignment[i]) && PlayerUsers[Assignment[i]].IsValid()
			? PlayerUsers[Assignment[i]]
			: PlayerUsers[0];
		const FPlatformUserId Owner = Mapper.GetUserForInputDevice(Devices[i]);
		if (Owner != Target)
		{
			UE_LOG(LogKicks, Log, TEXT("Input: dispositivo %d (usuário %d) roteado para o jogador local %d"),
				Devices[i].GetId(), Owner.GetInternalId(), Target.GetInternalId());
			Mapper.Internal_ChangeInputDeviceUserMapping(Devices[i], Target, Owner);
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
		RouteGamepadsToLocalPlayers();
		return false;
	}));
}
