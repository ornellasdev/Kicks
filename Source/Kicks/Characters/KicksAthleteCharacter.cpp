#include "Characters/KicksAthleteCharacter.h"
#include "Ball/KicksBallControlComponent.h"
#include "Characters/KicksAttributeComponent.h"
#include "Components/CapsuleComponent.h"
#include "Movement/KicksMovementComponent.h"
#include "Movement/KicksStaminaComponent.h"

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
