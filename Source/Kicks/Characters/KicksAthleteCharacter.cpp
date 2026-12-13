#include "Characters/KicksAthleteCharacter.h"
#include "AI/KicksAIController.h"
#include "AI/KicksTacticalAIComponent.h"
#include "Ball/KicksBall.h"
#include "Ball/KicksBallControlComponent.h"
#include "Characters/KicksAttributeComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "Core/KicksGameState.h"
#include "Defending/KicksDefendingComponent.h"
#include "Dribbling/KicksDribblingComponent.h"
#include "Engine/World.h"
#include "Goalkeeper/KicksGoalkeeperComponent.h"
#include "Movement/KicksMovementComponent.h"
#include "Movement/KicksStaminaComponent.h"
#include "Net/UnrealNetwork.h"
#include "Passing/KicksPassingComponent.h"
#include "Shooting/KicksShootingComponent.h"

AKicksAthleteCharacter::AKicksAthleteCharacter(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer.SetDefaultSubobjectClass<UKicksMovementComponent>(ACharacter::CharacterMovementComponentName))
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	bAlwaysRelevant = true;
	SetNetUpdateFrequency(60.0f);
	SetMinNetUpdateFrequency(20.0f);
	AIControllerClass = AKicksAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	// Rotação controlada pela movimentação, não pelo yaw da câmera
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	GetCapsuleComponent()->InitCapsuleSize(34.0f, 90.0f);

	AttributeComponent = CreateDefaultSubobject<UKicksAttributeComponent>(TEXT("AttributeComponent"));
	StaminaComponent = CreateDefaultSubobject<UKicksStaminaComponent>(TEXT("StaminaComponent"));
	BallControlComponent = CreateDefaultSubobject<UKicksBallControlComponent>(TEXT("BallControlComponent"));
	PassingComponent = CreateDefaultSubobject<UKicksPassingComponent>(TEXT("PassingComponent"));
	ShootingComponent = CreateDefaultSubobject<UKicksShootingComponent>(TEXT("ShootingComponent"));
	DribblingComponent = CreateDefaultSubobject<UKicksDribblingComponent>(TEXT("DribblingComponent"));
	DefendingComponent = CreateDefaultSubobject<UKicksDefendingComponent>(TEXT("DefendingComponent"));
	GoalkeeperComponent = CreateDefaultSubobject<UKicksGoalkeeperComponent>(TEXT("GoalkeeperComponent"));
	TacticalAIComponent = CreateDefaultSubobject<UKicksTacticalAIComponent>(TEXT("TacticalAIComponent"));

	HomeKitMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/Materials/M_KicksKitHome.M_KicksKitHome")));
	AwayKitMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/Materials/M_KicksKitAway.M_KicksKitAway")));
}

void AKicksAthleteCharacter::BeginPlay()
{
	Super::BeginPlay();
	ApplyTeamKitVisuals();
}

void AKicksAthleteCharacter::OnRep_TeamSide()
{
	ApplyTeamKitVisuals();
}

void AKicksAthleteCharacter::ApplyTeamKitVisuals()
{
	UMaterialInterface* HomeMat = HomeKitMaterial.LoadSynchronous();
	UMaterialInterface* AwayMat = AwayKitMaterial.LoadSynchronous();
	if (!HomeMat || !AwayMat)
	{
		return;
	}

	UMaterialInterface* DesiredMat = (TeamSide == EKicksTeamSide::Away) ? AwayMat : HomeMat;

	TArray<UStaticMeshComponent*> MeshComponents;
	GetComponents<UStaticMeshComponent>(MeshComponents);
	for (UStaticMeshComponent* MeshComp : MeshComponents)
	{
		const UMaterialInterface* CurrentMat = MeshComp ? MeshComp->GetMaterial(0) : nullptr;
		if (CurrentMat && (CurrentMat == HomeMat || CurrentMat == AwayMat) && CurrentMat != DesiredMat)
		{
			MeshComp->SetMaterial(0, DesiredMat);
		}
	}
}

void AKicksAthleteCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AKicksAthleteCharacter, TeamSide);
	DOREPLIFETIME(AKicksAthleteCharacter, bIsHumanControlled);
	DOREPLIFETIME(AKicksAthleteCharacter, FormationSlotIndex);
	DOREPLIFETIME(AKicksAthleteCharacter, YellowCardCount);
	DOREPLIFETIME(AKicksAthleteCharacter, bIsSentOff);
	DOREPLIFETIME(AKicksAthleteCharacter, AthleteDisplayName);
	DOREPLIFETIME(AKicksAthleteCharacter, PrimaryRole);
}

void AKicksAthleteCharacter::SetTeamSide(EKicksTeamSide NewTeamSide)
{
	if (HasAuthority())
	{
		TeamSide = NewTeamSide;
		ApplyTeamKitVisuals();
	}
}

void AKicksAthleteCharacter::SetHumanControlled(bool bNewHumanControlled)
{
	bIsHumanControlled = bNewHumanControlled;
	if (!bIsHumanControlled)
	{
		SetSprintIntent(false);
		SetShieldIntent(false);
		SetJockeyIntent(false);
		CancelActionIntent();
	}
	else if (TacticalAIComponent)
	{
		TacticalAIComponent->ClearRunCommand();
		SetJockeyIntent(false);
	}
}

void AKicksAthleteCharacter::SetFormationSlotIndex(int32 NewSlotIndex)
{
	if (HasAuthority())
	{
		FormationSlotIndex = NewSlotIndex;
	}
}

void AKicksAthleteCharacter::ApplyProceduralProfile(const FKicksProceduralAthleteRecord& Profile)
{
	if (!HasAuthority())
	{
		return;
	}

	if (!Profile.FullName.IsEmpty())
	{
		AthleteDisplayName = Profile.FullName;
	}
	PrimaryRole = Profile.PrimaryRole;

	if (AttributeComponent)
	{
		AttributeComponent->SetStats(Profile.Stats);
	}
	if (StaminaComponent)
	{
		StaminaComponent->ResetFullStamina();
	}
}

void AKicksAthleteCharacter::AddCard(EKicksCardType CardType)
{
	if (!HasAuthority() || bIsSentOff || CardType == EKicksCardType::None)
	{
		return;
	}

	if (CardType == EKicksCardType::Yellow)
	{
		++YellowCardCount;
		if (YellowCardCount >= 2)
		{
			bIsSentOff = true;
		}
	}
	else if (CardType == EKicksCardType::Red)
	{
		bIsSentOff = true;
	}

	if (bIsSentOff)
	{
		SetHumanControlled(false);
		if (BallControlComponent)
		{
			BallControlComponent->ReleaseBallControl();
		}
		if (GoalkeeperComponent)
		{
			GoalkeeperComponent->SetIsGoalkeeperActive(false);
		}
		GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		SetActorHiddenInGame(true);
		SetActorTickEnabled(false);
	}
}

void AKicksAthleteCharacter::ApplyMoveIntent(const FVector2D& WorldMoveDirection)
{
	if (WorldMoveDirection.IsNearlyZero())
	{
		LastMoveIntentWorld = FVector::ZeroVector;
		return;
	}

	const FVector MoveDir(WorldMoveDirection.X, WorldMoveDirection.Y, 0.0f);
	LastMoveIntentWorld = MoveDir.GetSafeNormal();
	AddMovementInput(LastMoveIntentWorld, FMath::Clamp(WorldMoveDirection.Size(), 0.0f, 1.0f));
}

void AKicksAthleteCharacter::SetSprintIntent(bool bWantsSprint)
{
	if (UKicksMovementComponent* MoveComp = GetKicksMovement())
	{
		MoveComp->SetWantsToSprint(bWantsSprint);
	}
}

void AKicksAthleteCharacter::SetShieldIntent(bool bWantsShield)
{
	if (UKicksMovementComponent* MoveComp = GetKicksMovement())
	{
		MoveComp->SetWantsToShield(bWantsShield);
	}
	if (BallControlComponent)
	{
		BallControlComponent->SetShielding(bWantsShield);
	}
}

void AKicksAthleteCharacter::BeginPassIntent(EKicksPassType PassType)
{
	if (ShootingComponent && ShootingComponent->IsChargingOrWindingUp())
	{
		ShootingComponent->CancelShot();
		if (PassType == EKicksPassType::Short && HasBallControl() && DribblingComponent
			&& DribblingComponent->CanPerformSkillMove(EKicksSkillMoveType::FakeShotStop))
		{
			DribblingComponent->TriggerFakeShotStop();
			return;
		}
	}
	if (PassingComponent)
	{
		PassingComponent->BeginPassCharge(PassType);
	}
}

void AKicksAthleteCharacter::ReleasePassIntent()
{
	if (PassingComponent)
	{
		PassingComponent->ReleasePassCharge();
	}
}

void AKicksAthleteCharacter::BeginShotIntent(EKicksShotType ShotType, float HalfRttCompensationSec)
{
	if (PassingComponent && PassingComponent->IsChargingPass())
	{
		PassingComponent->CancelPassCharge();
	}
	if (ShootingComponent)
	{
		ShootingComponent->BeginShotCharge(ShotType, HalfRttCompensationSec);
	}
}

void AKicksAthleteCharacter::ReleaseShotIntent()
{
	if (ShootingComponent)
	{
		ShootingComponent->ReleaseShotCharge();
	}
}

void AKicksAthleteCharacter::CancelActionIntent()
{
	if (PassingComponent)
	{
		PassingComponent->CancelPassCharge();
	}
	if (ShootingComponent)
	{
		ShootingComponent->CancelShot();
	}
	if (DribblingComponent)
	{
		DribblingComponent->CancelSkillMove();
	}
}

void AKicksAthleteCharacter::ApplySkillStickIntent(const FVector2D& WorldStickAxis, bool bL1Held, bool bSprintHeld)
{
	if (DribblingComponent)
	{
		DribblingComponent->ProcessSkillStickInput(WorldStickAxis, bL1Held, bSprintHeld);
	}
}

void AKicksAthleteCharacter::ResetSkillStickIntent()
{
	if (DribblingComponent)
	{
		DribblingComponent->ResetStickNeutral();
	}
}

void AKicksAthleteCharacter::TriggerFlickUpIntent()
{
	if (DribblingComponent)
	{
		DribblingComponent->TriggerFlickUp();
	}
}

void AKicksAthleteCharacter::SetJockeyIntent(bool bWantsJockey)
{
	if (DefendingComponent)
	{
		DefendingComponent->SetJockeying(bWantsJockey);
	}
}

void AKicksAthleteCharacter::PerformStandingTackleIntent()
{
	if (DefendingComponent)
	{
		DefendingComponent->PerformStandingTackle();
	}
}

void AKicksAthleteCharacter::PerformSlidingTackleIntent()
{
	if (DefendingComponent)
	{
		DefendingComponent->PerformSlidingTackle();
	}
}

UKicksMovementComponent* AKicksAthleteCharacter::GetKicksMovement() const
{
	return Cast<UKicksMovementComponent>(GetCharacterMovement());
}

bool AKicksAthleteCharacter::HasBallControl() const
{
	return BallControlComponent ? BallControlComponent->HasBallControl() : false;
}

bool AKicksAthleteCharacter::IsShielding() const
{
	return BallControlComponent ? BallControlComponent->IsShielding() : false;
}

bool AKicksAthleteCharacter::IsGoalkeeper() const
{
	return GoalkeeperComponent ? GoalkeeperComponent->IsGoalkeeperActive() : false;
}

bool AKicksAthleteCharacter::IsInOffensiveActionRange() const
{
	if (HasBallControl())
	{
		return true;
	}

	if (const UWorld* World = GetWorld())
	{
		if (const AKicksGameState* KicksGS = World->GetGameState<AKicksGameState>())
		{
			if (const AKicksBall* MatchBall = KicksGS->GetMatchBall())
			{
				const FVector AthleteLoc = GetActorLocation();
				const FVector BallLoc = MatchBall->GetActorLocation();
				const float Dist2D = FVector::Dist2D(AthleteLoc, BallLoc);
				const float HeightDelta = FMath::Abs(BallLoc.Z - AthleteLoc.Z);
				return Dist2D <= 150.0f && HeightDelta <= 125.0f && MatchBall->CanBeControlledBy(this);
			}
		}
	}

	return false;
}
