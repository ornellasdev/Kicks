#include "Characters/KicksAthleteCharacter.h"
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
}

void AKicksAthleteCharacter::ApplyMoveIntent(const FVector2D& WorldMoveDirection)
{
	if (WorldMoveDirection.IsNearlyZero())
	{
		return;
	}

	const FVector MoveDir(WorldMoveDirection.X, WorldMoveDirection.Y, 0.0f);
	AddMovementInput(MoveDir.GetSafeNormal(), FMath::Clamp(WorldMoveDirection.Size(), 0.0f, 1.0f));
}

void AKicksAthleteCharacter::SetSprintIntent(bool bWantsSprint)
{
	if (UKicksMovementComponent* MoveComp = GetKicksMovement())
	{
		MoveComp->SetWantsToSprint(bWantsSprint);
	}
}

UKicksMovementComponent* AKicksAthleteCharacter::GetKicksMovement() const
{
	return Cast<UKicksMovementComponent>(GetCharacterMovement());
}
