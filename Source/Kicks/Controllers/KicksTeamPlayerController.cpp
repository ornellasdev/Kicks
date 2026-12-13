#include "Controllers/KicksTeamPlayerController.h"
#include "AI/KicksTacticalAIComponent.h"
#include "Ball/KicksBall.h"
#include "Camera/KicksCameraRig.h"
#include "Characters/KicksAthleteCharacter.h"
#include "Core/KicksGameMode.h"
#include "Core/KicksGameState.h"
#include "Core/KicksPlayerState.h"
#include "Core/KicksTypes.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Goalkeeper/KicksGoalkeeperComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "Networking/KicksNetStatics.h"
#include "Shooting/KicksShootingComponent.h"
#include "Tactics/KicksTeamManager.h"

AKicksTeamPlayerController::AKicksTeamPlayerController()
{
	bAutoManageActiveCameraTarget = false;
	CameraRigClass = AKicksCameraRig::StaticClass();
}

void AKicksTeamPlayerController::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AKicksTeamPlayerController, ActiveAthlete);
}

void AKicksTeamPlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (IsLocalController())
	{
		if (UEnhancedInputLocalPlayerSubsystem* InputSubsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
		{
			if (GlobalMappingContext)
			{
				InputSubsystem->AddMappingContext(GlobalMappingContext, 0);
			}
		}

		if (const UWorld* World = GetWorld())
		{
			if (AKicksGameState* KicksGS = World->GetGameState<AKicksGameState>())
			{
				KicksGS->OnMatchBallChanged.AddDynamic(this, &AKicksTeamPlayerController::HandleMatchBallChanged);
			}
		}

		InitializeCameraRig();
	}
}

void AKicksTeamPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (const UWorld* World = GetWorld())
	{
		if (AKicksGameState* KicksGS = World->GetGameState<AKicksGameState>())
		{
			KicksGS->OnMatchBallChanged.RemoveDynamic(this, &AKicksTeamPlayerController::HandleMatchBallChanged);
		}
	}

	Super::EndPlay(EndPlayReason);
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
		if (PassShortAction)
		{
			EnhancedInput->BindAction(PassShortAction, ETriggerEvent::Started, this, &AKicksTeamPlayerController::HandlePassShortStarted);
			EnhancedInput->BindAction(PassShortAction, ETriggerEvent::Completed, this, &AKicksTeamPlayerController::HandlePassReleased);
			EnhancedInput->BindAction(PassShortAction, ETriggerEvent::Canceled, this, &AKicksTeamPlayerController::HandlePassReleased);
		}
		if (PassThroughAction)
		{
			EnhancedInput->BindAction(PassThroughAction, ETriggerEvent::Started, this, &AKicksTeamPlayerController::HandlePassThroughStarted);
			EnhancedInput->BindAction(PassThroughAction, ETriggerEvent::Completed, this, &AKicksTeamPlayerController::HandlePassThroughReleased);
			EnhancedInput->BindAction(PassThroughAction, ETriggerEvent::Canceled, this, &AKicksTeamPlayerController::HandlePassThroughReleased);
		}
		if (CrossAction)
		{
			EnhancedInput->BindAction(CrossAction, ETriggerEvent::Started, this, &AKicksTeamPlayerController::HandleCrossStarted);
			EnhancedInput->BindAction(CrossAction, ETriggerEvent::Completed, this, &AKicksTeamPlayerController::HandlePassReleased);
			EnhancedInput->BindAction(CrossAction, ETriggerEvent::Canceled, this, &AKicksTeamPlayerController::HandlePassReleased);
		}
		if (ShootAction)
		{
			EnhancedInput->BindAction(ShootAction, ETriggerEvent::Started, this, &AKicksTeamPlayerController::HandleShootStarted);
			EnhancedInput->BindAction(ShootAction, ETriggerEvent::Completed, this, &AKicksTeamPlayerController::HandleShootReleased);
			EnhancedInput->BindAction(ShootAction, ETriggerEvent::Canceled, this, &AKicksTeamPlayerController::HandleShootReleased);
		}
		if (FinesseModAction)
		{
			EnhancedInput->BindAction(FinesseModAction, ETriggerEvent::Started, this, &AKicksTeamPlayerController::HandleFinesseModStarted);
			EnhancedInput->BindAction(FinesseModAction, ETriggerEvent::Completed, this, &AKicksTeamPlayerController::HandleFinesseModCompleted);
			EnhancedInput->BindAction(FinesseModAction, ETriggerEvent::Canceled, this, &AKicksTeamPlayerController::HandleFinesseModCompleted);
		}
		if (ChipModAction)
		{
			EnhancedInput->BindAction(ChipModAction, ETriggerEvent::Started, this, &AKicksTeamPlayerController::HandleChipModStarted);
			EnhancedInput->BindAction(ChipModAction, ETriggerEvent::Completed, this, &AKicksTeamPlayerController::HandleChipModCompleted);
			EnhancedInput->BindAction(ChipModAction, ETriggerEvent::Canceled, this, &AKicksTeamPlayerController::HandleChipModCompleted);
		}
		if (CancelAction)
		{
			EnhancedInput->BindAction(CancelAction, ETriggerEvent::Started, this, &AKicksTeamPlayerController::HandleCancelAction);
		}
		if (SkillStickAction)
		{
			EnhancedInput->BindAction(SkillStickAction, ETriggerEvent::Triggered, this, &AKicksTeamPlayerController::HandleSkillStickTriggered);
			EnhancedInput->BindAction(SkillStickAction, ETriggerEvent::Completed, this, &AKicksTeamPlayerController::HandleSkillStickCompleted);
			EnhancedInput->BindAction(SkillStickAction, ETriggerEvent::Canceled, this, &AKicksTeamPlayerController::HandleSkillStickCompleted);
		}
		if (FlickUpAction)
		{
			EnhancedInput->BindAction(FlickUpAction, ETriggerEvent::Started, this, &AKicksTeamPlayerController::HandleFlickUpStarted);
			EnhancedInput->BindAction(FlickUpAction, ETriggerEvent::Completed, this, &AKicksTeamPlayerController::HandleFlickUpCompleted);
			EnhancedInput->BindAction(FlickUpAction, ETriggerEvent::Canceled, this, &AKicksTeamPlayerController::HandleFlickUpCompleted);
		}
		if (TacticCycleLeftAction)
		{
			EnhancedInput->BindAction(TacticCycleLeftAction, ETriggerEvent::Started, this, &AKicksTeamPlayerController::HandleTacticCycleLeft);
		}
		if (TacticCycleRightAction)
		{
			EnhancedInput->BindAction(TacticCycleRightAction, ETriggerEvent::Started, this, &AKicksTeamPlayerController::HandleTacticCycleRight);
		}
		if (TacticOffenseQuickAction)
		{
			EnhancedInput->BindAction(TacticOffenseQuickAction, ETriggerEvent::Started, this, &AKicksTeamPlayerController::HandleTacticOffenseQuick);
		}
		if (TacticDefenseQuickAction)
		{
			EnhancedInput->BindAction(TacticDefenseQuickAction, ETriggerEvent::Started, this, &AKicksTeamPlayerController::HandleTacticDefenseQuick);
		}
	}
}

void AKicksTeamPlayerController::SetActiveAthlete(AKicksAthleteCharacter* NewAthlete)
{
	if (!HasAuthority())
	{
		return;
	}

	if (ActiveAthlete && ActiveAthlete != NewAthlete)
	{
		ActiveAthlete->SetHumanControlled(false);
	}

	ActiveAthlete = NewAthlete;

	if (ActiveAthlete)
	{
		ActiveAthlete->SetHumanControlled(true);
		if (AKicksTeamManager* TeamManager = ResolveTeamManager())
		{
			TeamManager->RegisterAthlete(ActiveAthlete);
		}
	}

	RefreshCameraTargets();
}

void AKicksTeamPlayerController::OnRep_ActiveAthlete()
{
	RefreshCameraTargets();
}

void AKicksTeamPlayerController::HandleMatchBallChanged(AKicksBall* NewBall)
{
	RefreshCameraTargets();
}

void AKicksTeamPlayerController::TriggerQuickTactic(EKicksQuickTacticToggle Toggle)
{
	Server_ToggleQuickTactic(Toggle);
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
		CameraRig->SnapToTargets();
		bCameraSnappedOnce = true;
		SetViewTarget(CameraRig);
	}
}

void AKicksTeamPlayerController::RefreshCameraTargets()
{
	if (!CameraRig)
	{
		return;
	}

	AKicksBall* MatchBall = ResolveMatchBall();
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

	if (IsLocalController())
	{
		if (GetViewTarget() != CameraRig)
		{
			SetViewTarget(CameraRig);
		}

		if (!bCameraSnappedOnce && (MatchBall || ActiveAthlete))
		{
			CameraRig->SnapToTargets();
			bCameraSnappedOnce = true;
		}
	}
}

void AKicksTeamPlayerController::SnapCameraToTargets()
{
	if (!IsLocalController())
	{
		return;
	}

	if (!CameraRig)
	{
		InitializeCameraRig();
	}

	if (CameraRig)
	{
		RefreshCameraTargets();
		CameraRig->SnapToTargets();
		bCameraSnappedOnce = true;

		if (GetViewTarget() != CameraRig)
		{
			SetViewTarget(CameraRig);
		}
	}
}

bool AKicksTeamPlayerController::CanControlAthleteOnServer(const AKicksAthleteCharacter* Athlete) const
{
	if (!HasAuthority() || !Athlete || Athlete->IsSentOff())
	{
		return false;
	}

	if (const AKicksPlayerState* KicksPS = GetPlayerState<AKicksPlayerState>())
	{
		if (KicksPS->GetAssignedTeamSide() != EKicksTeamSide::None)
		{
			return Athlete->GetTeamSide() == KicksPS->GetAssignedTeamSide();
		}
	}

	return true;
}

// ============================================================================
// Server-Authoritative RPC Implementations
// ============================================================================

void AKicksTeamPlayerController::Server_SetMoveIntent_Implementation(const FVector2D& WorldMoveAxis)
{
	if (CanControlAthleteOnServer(ActiveAthlete))
	{
		ActiveAthlete->ApplyMoveIntent(WorldMoveAxis);
	}
}

void AKicksTeamPlayerController::Server_SetSprintIntent_Implementation(bool bWantsSprint)
{
	if (CanControlAthleteOnServer(ActiveAthlete))
	{
		ActiveAthlete->SetSprintIntent(bWantsSprint);
	}
}

void AKicksTeamPlayerController::Server_SetShieldOrJockeyIntent_Implementation(bool bPressed)
{
	if (!CanControlAthleteOnServer(ActiveAthlete))
	{
		return;
	}

	if (!bPressed)
	{
		ActiveAthlete->SetShieldIntent(false);
		ActiveAthlete->SetJockeyIntent(false);
		return;
	}

	if (ActiveAthlete->IsInOffensiveActionRange())
	{
		ActiveAthlete->SetShieldIntent(true);
	}
	else
	{
		ActiveAthlete->SetJockeyIntent(true);
	}
}

void AKicksTeamPlayerController::Server_BeginPass_Implementation(EKicksPassType PassType)
{
	if (CanControlAthleteOnServer(ActiveAthlete))
	{
		ActiveAthlete->BeginPassIntent(PassType);
	}
}

void AKicksTeamPlayerController::Server_ReleasePass_Implementation()
{
	if (CanControlAthleteOnServer(ActiveAthlete))
	{
		ActiveAthlete->ReleasePassIntent();
	}
}

void AKicksTeamPlayerController::Server_BeginShot_Implementation(EKicksShotType ShotType)
{
	if (!CanControlAthleteOnServer(ActiveAthlete))
	{
		return;
	}

	const float HalfRttSec = UKicksNetStatics::GetPlayerPingMs(this) * 0.0005f;
	ActiveAthlete->BeginShotIntent(ShotType, HalfRttSec);
}

void AKicksTeamPlayerController::Server_ReleaseShot_Implementation()
{
	if (CanControlAthleteOnServer(ActiveAthlete))
	{
		ActiveAthlete->ReleaseShotIntent();
	}
}

void AKicksTeamPlayerController::Server_CancelAction_Implementation()
{
	if (CanControlAthleteOnServer(ActiveAthlete))
	{
		ActiveAthlete->CancelActionIntent();
	}
}

void AKicksTeamPlayerController::Server_SkillStick_Implementation(const FVector2D& WorldStickAxis, bool bL1Held, bool bSprintHeldParam)
{
	if (CanControlAthleteOnServer(ActiveAthlete) && ActiveAthlete->HasBallControl())
	{
		ActiveAthlete->ApplySkillStickIntent(WorldStickAxis, bL1Held, bSprintHeldParam);
	}
}

void AKicksTeamPlayerController::Server_ResetSkillStick_Implementation()
{
	if (CanControlAthleteOnServer(ActiveAthlete))
	{
		ActiveAthlete->ResetSkillStickIntent();
	}
}

void AKicksTeamPlayerController::Server_TriggerFlickUp_Implementation()
{
	if (CanControlAthleteOnServer(ActiveAthlete) && ActiveAthlete->HasBallControl())
	{
		ActiveAthlete->TriggerFlickUpIntent();
	}
}

void AKicksTeamPlayerController::Server_PerformTackle_Implementation(EKicksTackleType TackleType)
{
	if (!CanControlAthleteOnServer(ActiveAthlete))
	{
		return;
	}

	if (TackleType == EKicksTackleType::Standing)
	{
		ActiveAthlete->PerformStandingTackleIntent();
	}
	else
	{
		ActiveAthlete->PerformSlidingTackleIntent();
	}
}

void AKicksTeamPlayerController::Server_SetGoalkeeperRush_Implementation(bool bRushing)
{
	if (!CanControlAthleteOnServer(ActiveAthlete))
	{
		return;
	}

	if (UKicksGoalkeeperComponent* TeamGK = ResolveTeamGoalkeeper())
	{
		TeamGK->SetRushingOut(bRushing);
	}
}

void AKicksTeamPlayerController::Server_SetGoalkeeperManualMove_Implementation(const FVector2D& WorldStickAxis)
{
	if (!CanControlAthleteOnServer(ActiveAthlete))
	{
		return;
	}

	if (UKicksGoalkeeperComponent* TeamGK = ResolveTeamGoalkeeper())
	{
		TeamGK->SetManualMoveInput(WorldStickAxis);
	}
}

void AKicksTeamPlayerController::Server_SwitchAthleteClosest_Implementation()
{
	if (!CanControlAthleteOnServer(ActiveAthlete))
	{
		return;
	}

	const AKicksTeamManager* TeamManager = ResolveTeamManager();
	const AKicksBall* MatchBall = ResolveMatchBall();
	if (TeamManager && MatchBall && !TeamManager->DoesTeamHavePossession(MatchBall))
	{
		if (AKicksAthleteCharacter* ClosestDef = TeamManager->FindClosestOutfieldAthleteToPoint(MatchBall->GetActorLocation(), ActiveAthlete))
		{
			SetActiveAthlete(ClosestDef);
		}
	}
}

void AKicksTeamPlayerController::Server_SwitchAthleteDirectional_Implementation(const FVector2D& WorldStickAxis)
{
	if (!CanControlAthleteOnServer(ActiveAthlete))
	{
		return;
	}

	if (const AKicksTeamManager* TeamManager = ResolveTeamManager())
	{
		if (AKicksAthleteCharacter* NextCandidate = TeamManager->FindDirectionalSwitchCandidate(ActiveAthlete, WorldStickAxis))
		{
			SetActiveAthlete(NextCandidate);
		}
	}
}

void AKicksTeamPlayerController::Server_IssueTeammateRun_Implementation(EKicksAIRunCommand Command)
{
	if (!CanControlAthleteOnServer(ActiveAthlete) || !ActiveAthlete->HasBallControl())
	{
		return;
	}

	if (const AKicksTeamManager* TeamManager = ResolveTeamManager())
	{
		const FVector LookDir = ActiveAthlete->GetLastMoveIntentWorld().IsNearlyZero()
			? ActiveAthlete->GetActorForwardVector()
			: ActiveAthlete->GetLastMoveIntentWorld();

		if (AKicksAthleteCharacter* Target = TeamManager->FindTeammateInLookCone(ActiveAthlete, LookDir))
		{
			if (UKicksTacticalAIComponent* TargetAI = Target->GetTacticalAIComponent())
			{
				TargetAI->IssueRunCommand(Command);
			}
		}
	}
}

void AKicksTeamPlayerController::Server_CycleTacticPlan_Implementation(int32 Direction)
{
	if (AKicksTeamManager* TeamManager = ResolveTeamManager())
	{
		TeamManager->CycleTacticPlan(Direction);
	}
}

void AKicksTeamPlayerController::Server_ToggleQuickTactic_Implementation(EKicksQuickTacticToggle Toggle)
{
	if (AKicksTeamManager* TeamManager = ResolveTeamManager())
	{
		TeamManager->ToggleQuickTactic(Toggle);
	}
}

// ============================================================================
// Enhanced Input Handlers (Local Client -> Server RPC)
// ============================================================================

void AKicksTeamPlayerController::HandleMove(const FInputActionValue& Value)
{
	if (!ActiveAthlete)
	{
		return;
	}

	const FVector2D MoveAxis = Value.Get<FVector2D>();
	Server_SetMoveIntent(MoveAxis);
}

void AKicksTeamPlayerController::HandleMoveCompleted(const FInputActionValue& Value)
{
	if (ActiveAthlete)
	{
		Server_SetMoveIntent(FVector2D::ZeroVector);
	}
}

void AKicksTeamPlayerController::HandleSprintStarted(const FInputActionValue& Value)
{
	bSprintHeld = true;
	if (ActiveAthlete)
	{
		Server_SetSprintIntent(true);
	}
}

void AKicksTeamPlayerController::HandleSprintCompleted(const FInputActionValue& Value)
{
	bSprintHeld = false;
	if (ActiveAthlete)
	{
		Server_SetSprintIntent(false);
	}
}

void AKicksTeamPlayerController::HandleShieldStarted(const FInputActionValue& Value)
{
	if (ActiveAthlete)
	{
		Server_SetShieldOrJockeyIntent(true);
	}
}

void AKicksTeamPlayerController::HandleShieldCompleted(const FInputActionValue& Value)
{
	if (ActiveAthlete)
	{
		Server_SetShieldOrJockeyIntent(false);
	}
}

void AKicksTeamPlayerController::HandlePassShortStarted(const FInputActionValue& Value)
{
	if (ActiveAthlete)
	{
		Server_BeginPass(EKicksPassType::Short);
	}
}

void AKicksTeamPlayerController::HandlePassThroughStarted(const FInputActionValue& Value)
{
	if (!ActiveAthlete)
	{
		return;
	}

	if (ActiveAthlete->IsInOffensiveActionRange())
	{
		Server_BeginPass(EKicksPassType::Through);
	}
	else
	{
		Server_SetGoalkeeperRush(true);
	}
}

void AKicksTeamPlayerController::HandlePassThroughReleased(const FInputActionValue& Value)
{
	if (ActiveAthlete)
	{
		Server_ReleasePass();
		Server_SetGoalkeeperRush(false);
	}
}

void AKicksTeamPlayerController::HandleCrossStarted(const FInputActionValue& Value)
{
	if (!ActiveAthlete)
	{
		return;
	}

	if (ActiveAthlete->IsInOffensiveActionRange())
	{
		Server_BeginPass(EKicksPassType::Cross);
	}
	else
	{
		Server_PerformTackle(EKicksTackleType::Sliding);
	}
}

void AKicksTeamPlayerController::HandlePassReleased(const FInputActionValue& Value)
{
	if (ActiveAthlete)
	{
		Server_ReleasePass();
	}
}

void AKicksTeamPlayerController::HandleShootStarted(const FInputActionValue& Value)
{
	if (!ActiveAthlete)
	{
		return;
	}

	const UKicksShootingComponent* ShootComp = ActiveAthlete->GetShootingComponent();
	const bool bIsChargingOrTiming = ShootComp && ShootComp->IsChargingOrWindingUp();

	if (bIsChargingOrTiming || ActiveAthlete->IsInOffensiveActionRange())
	{
		const EKicksShotType ShotType = bFinesseModifierHeld
			? EKicksShotType::Finesse
			: (bChipModifierHeld ? EKicksShotType::Chip : EKicksShotType::Standard);

		Server_BeginShot(ShotType);
	}
	else
	{
		Server_PerformTackle(EKicksTackleType::Standing);
	}
}

void AKicksTeamPlayerController::HandleShootReleased(const FInputActionValue& Value)
{
	if (ActiveAthlete)
	{
		Server_ReleaseShot();
	}
}

void AKicksTeamPlayerController::HandleFinesseModStarted(const FInputActionValue& Value)
{
	bFinesseModifierHeld = true;

	if (ActiveAthlete && ActiveAthlete->HasBallControl())
	{
		Server_IssueTeammateRun(EKicksAIRunCommand::CallShortSupport);
	}
}

void AKicksTeamPlayerController::HandleFinesseModCompleted(const FInputActionValue& Value)
{
	bFinesseModifierHeld = false;
}

void AKicksTeamPlayerController::HandleChipModStarted(const FInputActionValue& Value)
{
	bChipModifierHeld = true;

	if (!ActiveAthlete)
	{
		return;
	}

	if (ActiveAthlete->HasBallControl())
	{
		Server_IssueTeammateRun(EKicksAIRunCommand::TriggerRunInBehind);
		return;
	}

	if (!ActiveAthlete->IsInOffensiveActionRange())
	{
		Server_SwitchAthleteClosest();
	}
}

void AKicksTeamPlayerController::HandleChipModCompleted(const FInputActionValue& Value)
{
	bChipModifierHeld = false;
}

void AKicksTeamPlayerController::HandleCancelAction(const FInputActionValue& Value)
{
	if (ActiveAthlete)
	{
		Server_CancelAction();
	}
}

void AKicksTeamPlayerController::HandleSkillStickTriggered(const FInputActionValue& Value)
{
	if (!ActiveAthlete)
	{
		return;
	}

	const FVector2D StickAxis = Value.Get<FVector2D>();

	if (bRightStickClickHeld && !ActiveAthlete->HasBallControl())
	{
		Server_SetGoalkeeperManualMove(StickAxis);
		return;
	}

	if (ActiveAthlete->HasBallControl())
	{
		Server_SkillStick(StickAxis, bChipModifierHeld, bSprintHeld);
		return;
	}

	if (!bDirectionalSwitchConsumed && StickAxis.Size() >= 0.65f)
	{
		bDirectionalSwitchConsumed = true;
		Server_SwitchAthleteDirectional(StickAxis);
	}
}

void AKicksTeamPlayerController::HandleSkillStickCompleted(const FInputActionValue& Value)
{
	bDirectionalSwitchConsumed = false;
	if (ActiveAthlete)
	{
		Server_ResetSkillStick();
		Server_SetGoalkeeperManualMove(FVector2D::ZeroVector);
	}
}

void AKicksTeamPlayerController::HandleFlickUpStarted(const FInputActionValue& Value)
{
	bRightStickClickHeld = true;
	if (ActiveAthlete && ActiveAthlete->HasBallControl())
	{
		Server_TriggerFlickUp();
	}
}

void AKicksTeamPlayerController::HandleFlickUpCompleted(const FInputActionValue& Value)
{
	bRightStickClickHeld = false;
	if (ActiveAthlete)
	{
		Server_SetGoalkeeperManualMove(FVector2D::ZeroVector);
	}
}

void AKicksTeamPlayerController::HandleTacticCycleLeft(const FInputActionValue& Value)
{
	Server_CycleTacticPlan(-1);
}

void AKicksTeamPlayerController::HandleTacticCycleRight(const FInputActionValue& Value)
{
	Server_CycleTacticPlan(1);
}

void AKicksTeamPlayerController::HandleTacticOffenseQuick(const FInputActionValue& Value)
{
	static constexpr EKicksQuickTacticToggle OffenseOptions[] = {
		EKicksQuickTacticToggle::BoxInfiltration,
		EKicksQuickTacticToggle::AttackingFullbacks,
		EKicksQuickTacticToggle::HugSideline,
		EKicksQuickTacticToggle::ExtraStriker
	};

	const EKicksQuickTacticToggle Chosen = OffenseOptions[OffenseQuickIndex % 4];
	++OffenseQuickIndex;
	TriggerQuickTactic(Chosen);
}

void AKicksTeamPlayerController::HandleTacticDefenseQuick(const FInputActionValue& Value)
{
	TriggerQuickTactic(EKicksQuickTacticToggle::OffsideTrap);
}

AKicksBall* AKicksTeamPlayerController::ResolveMatchBall() const
{
	if (const UWorld* World = GetWorld())
	{
		if (const AKicksGameState* KicksGS = World->GetGameState<AKicksGameState>())
		{
			return KicksGS->GetMatchBall();
		}
	}
	return nullptr;
}

AKicksTeamManager* AKicksTeamPlayerController::ResolveTeamManager() const
{
	if (const UWorld* World = GetWorld())
	{
		if (const AKicksGameState* KicksGS = World->GetGameState<AKicksGameState>())
		{
			if (ActiveAthlete)
			{
				return KicksGS->GetTeamManager(ActiveAthlete->GetTeamSide());
			}
			if (const AKicksPlayerState* KicksPS = GetPlayerState<AKicksPlayerState>())
			{
				return KicksGS->GetTeamManager(KicksPS->GetAssignedTeamSide());
			}
		}
	}
	return nullptr;
}

UKicksGoalkeeperComponent* AKicksTeamPlayerController::ResolveTeamGoalkeeper() const
{
	const UWorld* World = GetWorld();
	if (!World || !ActiveAthlete || ActiveAthlete->GetTeamSide() == EKicksTeamSide::None)
	{
		return nullptr;
	}

	TArray<AActor*> FoundAthletes;
	UGameplayStatics::GetAllActorsOfClass(World, AKicksAthleteCharacter::StaticClass(), FoundAthletes);

	for (AActor* Actor : FoundAthletes)
	{
		const AKicksAthleteCharacter* Candidate = Cast<AKicksAthleteCharacter>(Actor);
		if (Candidate && Candidate->GetTeamSide() == ActiveAthlete->GetTeamSide() && Candidate->IsGoalkeeper())
		{
			return Candidate->GetGoalkeeperComponent();
		}
	}

	return nullptr;
}

void AKicksTeamPlayerController::RequestPauseMatch()
{
	Server_RequestPauseMatch();
}

void AKicksTeamPlayerController::RequestResumeMatch()
{
	Server_RequestResumeMatch();
}

void AKicksTeamPlayerController::RequestSubstitution(int32 OutSlotIndex, int32 BenchIndex)
{
	Server_RequestSubstitution(OutSlotIndex, BenchIndex);
}

void AKicksTeamPlayerController::Server_RequestPauseMatch_Implementation()
{
	if (const UWorld* World = GetWorld())
	{
		if (AKicksGameMode* KicksGM = World->GetAuthGameMode<AKicksGameMode>())
		{
			KicksGM->RequestMatchPause(this);
		}
	}
}

void AKicksTeamPlayerController::Server_RequestResumeMatch_Implementation()
{
	if (const UWorld* World = GetWorld())
	{
		if (AKicksGameMode* KicksGM = World->GetAuthGameMode<AKicksGameMode>())
		{
			KicksGM->ResumeFromMatchPause(this);
		}
	}
}

void AKicksTeamPlayerController::Server_RequestSubstitution_Implementation(int32 OutSlotIndex, int32 BenchIndex)
{
	if (const UWorld* World = GetWorld())
	{
		if (AKicksGameMode* KicksGM = World->GetAuthGameMode<AKicksGameMode>())
		{
			KicksGM->RequestQueueSubstitution(this, OutSlotIndex, BenchIndex);
		}
	}
}
