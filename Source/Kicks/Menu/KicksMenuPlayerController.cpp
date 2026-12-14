#include "Menu/KicksMenuPlayerController.h"
#include "Kicks.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Core/KicksGameInstance.h"
#include "Engine/World.h"
#include "InputCoreTypes.h"
#include "Kismet/KismetSystemLibrary.h"

namespace KicksMenuKeys
{
	static const TArray<FKey>& Up()
	{
		static const TArray<FKey> Keys = { EKeys::W, EKeys::Up, EKeys::Gamepad_DPad_Up, EKeys::Gamepad_LeftStick_Up };
		return Keys;
	}
	static const TArray<FKey>& Down()
	{
		static const TArray<FKey> Keys = { EKeys::S, EKeys::Down, EKeys::Gamepad_DPad_Down, EKeys::Gamepad_LeftStick_Down };
		return Keys;
	}
	static const TArray<FKey>& Confirm()
	{
		static const TArray<FKey> Keys = { EKeys::Enter, EKeys::SpaceBar, EKeys::J, EKeys::Gamepad_FaceButton_Bottom, EKeys::Gamepad_Special_Right };
		return Keys;
	}
}

AKicksMenuPlayerController::AKicksMenuPlayerController()
{
	bShowMouseCursor = false;
	bAutoManageActiveCameraTarget = false;

	auto AddEntry = [this](const TCHAR* Label, const TCHAR* Description)
	{
		FKicksMenuEntry& Entry = Entries.AddDefaulted_GetRef();
		Entry.Label = Label;
		Entry.Description = Description;
	};
	AddEntry(TEXT("Treino"), TEXT("1v1 contra o goleiro, com desafios de finalização, falta, pênalti e drible."));
	AddEntry(TEXT("Partida contra a CPU"), TEXT("Você no time da casa contra o time da CPU, dois tempos."));
	AddEntry(TEXT("Partida com 2 jogadores"), TEXT("Dois controles no mesmo PC: jogador 1 é a casa, jogador 2 o visitante."));
	AddEntry(TEXT("Sair"), TEXT("Fecha o jogo."));
}

int32 AKicksMenuPlayerController::WrapIndex(int32 Current, int32 Delta, int32 Count)
{
	if (Count <= 0)
	{
		return 0;
	}
	return ((Current + Delta) % Count + Count) % Count;
}

void AKicksMenuPlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (!IsLocalController())
	{
		return;
	}

	FInputModeGameOnly InputMode;
	SetInputMode(InputMode);

	if (UWorld* World = GetWorld())
	{
		FActorSpawnParameters Params;
		Params.Owner = this;
		MenuCamera = World->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, Params);
		if (MenuCamera)
		{
			if (UCameraComponent* Cam = MenuCamera->GetCameraComponent())
			{
				Cam->SetFieldOfView(62.0f);
				Cam->bConstrainAspectRatio = false;
			}
			UpdateCamera(0.0f);
			SetViewTarget(MenuCamera);
		}
	}

	UE_LOG(LogKicks, Log, TEXT("Menu principal ativo (%d opções)"), Entries.Num());
}

void AKicksMenuPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);

	UpdateCamera(DeltaTime);

	if (bConfirmed)
	{
		return;
	}

	RepeatCooldown = FMath::Max(0.0f, RepeatCooldown - DeltaTime);

	const bool bUpPressed = AnyJustPressed(KicksMenuKeys::Up());
	const bool bDownPressed = AnyJustPressed(KicksMenuKeys::Down());
	if (bUpPressed || bDownPressed)
	{
		MoveSelection(bUpPressed ? -1 : 1);
		RepeatCooldown = RepeatDelaySec * 1.6f;
	}
	else if (RepeatCooldown <= 0.0f)
	{
		if (AnyDown(KicksMenuKeys::Up()))
		{
			MoveSelection(-1);
			RepeatCooldown = RepeatDelaySec;
		}
		else if (AnyDown(KicksMenuKeys::Down()))
		{
			MoveSelection(1);
			RepeatCooldown = RepeatDelaySec;
		}
	}

	if (AnyJustPressed(KicksMenuKeys::Confirm()))
	{
		ConfirmSelection();
	}
}

void AKicksMenuPlayerController::MoveSelection(int32 Delta)
{
	SelectedIndex = WrapIndex(SelectedIndex, Delta, Entries.Num());
}

void AKicksMenuPlayerController::ConfirmSelection()
{
	UKicksGameInstance* KicksGI = GetGameInstance<UKicksGameInstance>();
	if (!KicksGI || bConfirmed)
	{
		return;
	}

	bConfirmed = true;
	switch (SelectedIndex)
	{
	case EntryTraining:
		KicksGI->StartOfflineSession(EKicksOfflineMode::Training);
		break;
	case EntryVersusCPU:
		KicksGI->StartOfflineSession(EKicksOfflineMode::VersusCPU);
		break;
	case EntryLocalTwoPlayers:
		KicksGI->StartOfflineSession(EKicksOfflineMode::LocalTwoPlayers);
		break;
	case EntryQuit:
	default:
		UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
		break;
	}
}

bool AKicksMenuPlayerController::AnyJustPressed(const TArray<FKey>& Keys) const
{
	for (const FKey& Key : Keys)
	{
		if (WasInputKeyJustPressed(Key))
		{
			return true;
		}
	}
	return false;
}

bool AKicksMenuPlayerController::AnyDown(const TArray<FKey>& Keys) const
{
	for (const FKey& Key : Keys)
	{
		if (IsInputKeyDown(Key))
		{
			return true;
		}
	}
	return false;
}

void AKicksMenuPlayerController::UpdateCamera(float DeltaTime)
{
	if (!MenuCamera)
	{
		return;
	}

	OrbitYawDeg += CameraOrbitDegPerSec * DeltaTime;
	if (OrbitYawDeg > 360.0f)
	{
		OrbitYawDeg -= 360.0f;
	}

	const FVector LookAt(0.0f, 0.0f, 0.0f);
	const FVector Offset = FRotator(0.0f, OrbitYawDeg, 0.0f).RotateVector(FVector(-5200.0f, 0.0f, 0.0f)) + FVector(0.0f, 0.0f, 2600.0f);
	const FVector CamLoc = LookAt + Offset;
	MenuCamera->SetActorLocationAndRotation(CamLoc, (LookAt - CamLoc).Rotation());
}
