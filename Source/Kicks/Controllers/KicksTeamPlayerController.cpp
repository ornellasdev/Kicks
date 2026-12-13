#include "Controllers/KicksTeamPlayerController.h"
#include "AI/KicksTacticalAIComponent.h"
#include "Ball/KicksBall.h"
#include "Camera/KicksCameraRig.h"
#include "Characters/KicksAthleteCharacter.h"
#include "Core/KicksGameState.h"
#include "Core/KicksTypes.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Goalkeeper/KicksGoalkeeperComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Shooting/KicksShootingComponent.h"
#include "Tactics/KicksTeamManager.h"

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

void AKicksTeamPlayerController::TriggerQuickTactic(EKicksQuickTacticToggle Toggle)
{
	if (AKicksTeamManager* TeamManager = ResolveTeamManager())
	{
		TeamManager->ToggleQuickTactic(Toggle);
	}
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
	bSprintHeld = true;
	if (ActiveAthlete)
	{
		ActiveAthlete->SetSprintIntent(true);
	}
}

void AKicksTeamPlayerController::HandleSprintCompleted(const FInputActionValue& Value)
{
	bSprintHeld = false;
	if (ActiveAthlete)
	{
		ActiveAthlete->SetSprintIntent(false);
	}
}

void AKicksTeamPlayerController::HandleShieldStarted(const FInputActionValue& Value)
{
	if (!ActiveAthlete)
	{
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

void AKicksTeamPlayerController::HandleShieldCompleted(const FInputActionValue& Value)
{
	if (ActiveAthlete)
	{
		ActiveAthlete->SetShieldIntent(false);
		ActiveAthlete->SetJockeyIntent(false);
	}
}

void AKicksTeamPlayerController::HandlePassShortStarted(const FInputActionValue& Value)
{
	if (ActiveAthlete)
	{
		ActiveAthlete->BeginPassIntent(EKicksPassType::Short);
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
		ActiveAthlete->BeginPassIntent(EKicksPassType::Through);
	}
	else if (UKicksGoalkeeperComponent* TeamGK = ResolveTeamGoalkeeper())
	{
		TeamGK->SetRushingOut(true);
	}
}

void AKicksTeamPlayerController::HandlePassThroughReleased(const FInputActionValue& Value)
{
	if (ActiveAthlete)
	{
		ActiveAthlete->ReleasePassIntent();
	}
	if (UKicksGoalkeeperComponent* TeamGK = ResolveTeamGoalkeeper())
	{
		TeamGK->SetRushingOut(false);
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
		ActiveAthlete->BeginPassIntent(EKicksPassType::Cross);
	}
	else
	{
		ActiveAthlete->PerformSlidingTackleIntent();
	}
}

void AKicksTeamPlayerController::HandlePassReleased(const FInputActionValue& Value)
{
	if (ActiveAthlete)
	{
		ActiveAthlete->ReleasePassIntent();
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

		ActiveAthlete->BeginShotIntent(ShotType);
	}
	else
	{
		ActiveAthlete->PerformStandingTackleIntent();
	}
}

void AKicksTeamPlayerController::HandleShootReleased(const FInputActionValue& Value)
{
	if (ActiveAthlete)
	{
		ActiveAthlete->ReleaseShotIntent();
	}
}

void AKicksTeamPlayerController::HandleFinesseModStarted(const FInputActionValue& Value)
{
	bFinesseModifierHeld = true;

	if (!ActiveAthlete || !ActiveAthlete->HasBallControl())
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
				TargetAI->IssueRunCommand(EKicksAIRunCommand::CallShortSupport);
			}
		}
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

	AKicksTeamManager* TeamManager = ResolveTeamManager();
	if (!TeamManager)
	{
		return;
	}

	if (ActiveAthlete->HasBallControl())
	{
		const FVector LookDir = ActiveAthlete->GetLastMoveIntentWorld().IsNearlyZero()
			? ActiveAthlete->GetActorForwardVector()
			: ActiveAthlete->GetLastMoveIntentWorld();

		if (AKicksAthleteCharacter* Target = TeamManager->FindTeammateInLookCone(ActiveAthlete, LookDir))
		{
			if (UKicksTacticalAIComponent* TargetAI = Target->GetTacticalAIComponent())
			{
				TargetAI->IssueRunCommand(EKicksAIRunCommand::TriggerRunInBehind);
			}
		}
		return;
	}

	if (!ActiveAthlete->IsInOffensiveActionRange())
	{
		const AKicksBall* MatchBall = ResolveMatchBall();
		if (MatchBall && !TeamManager->DoesTeamHavePossession(MatchBall))
		{
			if (AKicksAthleteCharacter* ClosestDef = TeamManager->FindClosestOutfieldAthleteToPoint(MatchBall->GetActorLocation(), ActiveAthlete))
			{
				SetActiveAthlete(ClosestDef);
			}
		}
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
		ActiveAthlete->CancelActionIntent();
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
		if (UKicksGoalkeeperComponent* TeamGK = ResolveTeamGoalkeeper())
		{
			TeamGK->SetManualMoveInput(StickAxis);
		}
		return;
	}

	if (ActiveAthlete->HasBallControl())
	{
		ActiveAthlete->ApplySkillStickIntent(StickAxis, bChipModifierHeld, bSprintHeld);
		return;
	}

	if (!bDirectionalSwitchConsumed && StickAxis.Size() >= 0.65f)
	{
		if (const AKicksTeamManager* TeamManager = ResolveTeamManager())
		{
			if (AKicksAthleteCharacter* NextCandidate = TeamManager->FindDirectionalSwitchCandidate(ActiveAthlete, StickAxis))
			{
				bDirectionalSwitchConsumed = true;
				SetActiveAthlete(NextCandidate);
			}
		}
	}
}

void AKicksTeamPlayerController::HandleSkillStickCompleted(const FInputActionValue& Value)
{
	bDirectionalSwitchConsumed = false;
	if (ActiveAthlete)
	{
		ActiveAthlete->ResetSkillStickIntent();
	}
	if (UKicksGoalkeeperComponent* TeamGK = ResolveTeamGoalkeeper())
	{
		TeamGK->SetManualMoveInput(FVector2D::ZeroVector);
	}
}

void AKicksTeamPlayerController::HandleFlickUpStarted(const FInputActionValue& Value)
{
	bRightStickClickHeld = true;
	if (ActiveAthlete && ActiveAthlete->HasBallControl())
	{
		ActiveAthlete->TriggerFlickUpIntent();
	}
}

void AKicksTeamPlayerController::HandleFlickUpCompleted(const FInputActionValue& Value)
{
	bRightStickClickHeld = false;
	if (UKicksGoalkeeperComponent* TeamGK = ResolveTeamGoalkeeper())
	{
		TeamGK->SetManualMoveInput(FVector2D::ZeroVector);
	}
}

void AKicksTeamPlayerController::HandleTacticCycleLeft(const FInputActionValue& Value)
{
	if (AKicksTeamManager* TeamManager = ResolveTeamManager())
	{
		TeamManager->CycleTacticPlan(-1);
	}
}

void AKicksTeamPlayerController::HandleTacticCycleRight(const FInputActionValue& Value)
{
	if (AKicksTeamManager* TeamManager = ResolveTeamManager())
	{
		TeamManager->CycleTacticPlan(1);
	}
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
