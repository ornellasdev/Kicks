#include "Controllers/KicksTeamPlayerController.h"
#include "Ball/KicksBall.h"
#include "Camera/KicksCameraRig.h"
#include "Characters/KicksAthleteCharacter.h"
#include "Core/KicksGameState.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"

AKicksTeamPlayerController::AKicksTeamPlayerController()
{
	bAutoManageActiveCameraTarget = false;
	CameraRigClass = AKicksCameraRig::StaticClass();
}

void AKicksTeamPlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (UEnhancedInputLocalPlayerSubsystem* InputSubsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		if (GlobalMappingContext)
		{
			InputSubsystem->AddMappingContext(GlobalMappingContext, 0);
		}
	}

	InitializeCameraRig();
}

void AKicksTeamPlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	if (AKicksAthleteCharacter* Athlete = Cast<AKicksAthleteCharacter>(InPawn))
	{
		SetActiveAthlete(Athlete);
	}
}

void AKicksTeamPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	if (UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(InputComponent))
	{
		if (MoveAction)
		{
			EnhancedInput->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AKicksTeamPlayerController::HandleMove);
			EnhancedInput->BindAction(MoveAction, ETriggerEvent::Completed, this, &AKicksTeamPlayerController::HandleMoveCompleted);
			EnhancedInput->BindAction(MoveAction, ETriggerEvent::Canceled, this, &AKicksTeamPlayerController::HandleMoveCompleted);
		}
		if (SprintAction)
		{
			EnhancedInput->BindAction(SprintAction, ETriggerEvent::Started, this, &AKicksTeamPlayerController::HandleSprintStarted);
			EnhancedInput->BindAction(SprintAction, ETriggerEvent::Completed, this, &AKicksTeamPlayerController::HandleSprintCompleted);
			EnhancedInput->BindAction(SprintAction, ETriggerEvent::Canceled, this, &AKicksTeamPlayerController::HandleSprintCompleted);
		}
		if (ShieldAction)
		{
			EnhancedInput->BindAction(ShieldAction, ETriggerEvent::Started, this, &AKicksTeamPlayerController::HandleShieldStarted);
			EnhancedInput->BindAction(ShieldAction, ETriggerEvent::Completed, this, &AKicksTeamPlayerController::HandleShieldCompleted);
			EnhancedInput->BindAction(ShieldAction, ETriggerEvent::Canceled, this, &AKicksTeamPlayerController::HandleShieldCompleted);
		}
	}
}

void AKicksTeamPlayerController::SetActiveAthlete(AKicksAthleteCharacter* NewAthlete)
{
	if (ActiveAthlete && ActiveAthlete != NewAthlete)
	{
		ActiveAthlete->SetSprintIntent(false);
		ActiveAthlete->SetShieldIntent(false);
	}

	ActiveAthlete = NewAthlete;
	RefreshCameraTargets();
}

void AKicksTeamPlayerController::InitializeCameraRig()
{
	if (!IsLocalController() || CameraRig)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World || !CameraRigClass)
	{
		return;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	CameraRig = World->SpawnActor<AKicksCameraRig>(CameraRigClass, FVector(0.0f, -2400.0f, 1850.0f), FRotator::ZeroRotator, SpawnParams);

	if (CameraRig)
	{
		RefreshCameraTargets();
		SetViewTarget(CameraRig);
	}
}

void AKicksTeamPlayerController::RefreshCameraTargets()
{
	if (!CameraRig)
	{
		return;
	}

	AKicksBall* MatchBall = nullptr;
	if (const UWorld* World = GetWorld())
	{
		if (const AKicksGameState* KicksGS = World->GetGameState<AKicksGameState>())
		{
			MatchBall = KicksGS->GetMatchBall();
		}
	}

	if (MatchBall)
	{
		CameraRig->SetPrimaryTarget(MatchBall);
		CameraRig->SetSecondaryTarget(ActiveAthlete);
	}
	else
	{
		CameraRig->SetPrimaryTarget(ActiveAthlete);
		CameraRig->SetSecondaryTarget(nullptr);
	}
}

void AKicksTeamPlayerController::HandleMove(const FInputActionValue& Value)
{
	if (!ActiveAthlete)
	{
		return;
	}

	const FVector2D MoveAxis = Value.Get<FVector2D>();
	// Mapeamento relativo à câmera competitiva lateral (+X = direita do campo, +Y = fundo/cima da tela)
	ActiveAthlete->ApplyMoveIntent(MoveAxis);
}

void AKicksTeamPlayerController::HandleMoveCompleted(const FInputActionValue& Value)
{
	if (ActiveAthlete)
	{
		ActiveAthlete->ApplyMoveIntent(FVector2D::ZeroVector);
	}
}

void AKicksTeamPlayerController::HandleSprintStarted(const FInputActionValue& Value)
{
	if (ActiveAthlete)
	{
		ActiveAthlete->SetSprintIntent(true);
	}
}

void AKicksTeamPlayerController::HandleSprintCompleted(const FInputActionValue& Value)
{
	if (ActiveAthlete)
	{
		ActiveAthlete->SetSprintIntent(false);
	}
}

void AKicksTeamPlayerController::HandleShieldStarted(const FInputActionValue& Value)
{
	if (ActiveAthlete)
	{
		ActiveAthlete->SetShieldIntent(true);
	}
}

void AKicksTeamPlayerController::HandleShieldCompleted(const FInputActionValue& Value)
{
	if (ActiveAthlete)
	{
		ActiveAthlete->SetShieldIntent(false);
	}
}
