#include "Characters/KicksAthleteCharacter.h"
#include "Ball/KicksBallControlComponent.h"
#include "Characters/KicksAttributeComponent.h"
#include "Components/CapsuleComponent.h"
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
}

void AKicksAthleteCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AKicksAthleteCharacter, TeamSide);
}

void AKicksAthleteCharacter::SetTeamSide(EKicksTeamSide NewTeamSide)
{
	if (HasAuthority())
	{
		TeamSide = NewTeamSide;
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

void AKicksAthleteCharacter::BeginShotIntent(EKicksShotType ShotType)
{
	if (PassingComponent && PassingComponent->IsChargingPass())
	{
		PassingComponent->CancelPassCharge();
	}
	if (ShootingComponent)
	{
		ShootingComponent->BeginShotCharge(ShotType);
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
