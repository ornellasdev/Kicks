#include "Movement/KicksMovementComponent.h"
#include "Characters/KicksAttributeComponent.h"
#include "Movement/KicksStaminaComponent.h"

UKicksMovementComponent::UKicksMovementComponent()
{
	bOrientRotationToMovement = true;
	bUseControllerDesiredRotation = false;
	RotationRate = FRotator(0.0f, 640.0f, 0.0f);
	MaxWalkSpeed = BaseJogSpeed;
	MaxAcceleration = 2000.0f;
	BrakingDecelerationWalking = 2400.0f;
	GroundFriction = 8.0f;
}

void UKicksMovementComponent::SetWantsToSprint(bool bNewWantsToSprint)
{
	bWantsToSprint = bNewWantsToSprint;
}

void UKicksMovementComponent::SetWantsToShield(bool bNewWantsToShield)
{
	bWantsToShield = bNewWantsToShield;
}

void UKicksMovementComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	RefreshMovementParameters();
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
}

void UKicksMovementComponent::RefreshMovementParameters()
{
	const AActor* Owner = GetOwner();
	if (!Owner)
	{
		return;
	}

	const UKicksAttributeComponent* AttrComp = Owner->FindComponentByClass<UKicksAttributeComponent>();
	UKicksStaminaComponent* StaminaComp = Owner->FindComponentByClass<UKicksStaminaComponent>();

	const float AccelNorm = AttrComp ? AttrComp->GetNormalizedAcceleration() : 0.5f;
	const float SprintNorm = AttrComp ? AttrComp->GetNormalizedSprintSpeed() : 0.5f;
	const float AgilityNorm = AttrComp ? AttrComp->GetNormalizedRunningAgility() : 0.5f;

	const bool bHasMovementInput = GetCurrentAcceleration().SizeSquared2D() > KINDA_SMALL_NUMBER;
	const bool bCanSprint = StaminaComp ? StaminaComp->CanSprint() : true;

	bIsActivelySprinting = bWantsToSprint && !bWantsToShield && bHasMovementInput && bCanSprint;

	if (StaminaComp)
	{
		StaminaComp->SetSprinting(bIsActivelySprinting);
	}

	// Fadiga acumulada reduz gradualmente a velocidade máxima de sprint (até -15% no piso de fadiga)
	const float FatigueFactor = StaminaComp
		? FMath::Lerp(0.85f, 1.0f, StaminaComp->GetMaxCapNormalized())
		: 1.0f;

	const float TargetSprintSpeed = FMath::Lerp(MinSprintSpeed, MaxSprintSpeed, SprintNorm) * FatigueFactor;
	MaxWalkSpeed = bWantsToShield ? ShieldSpeed : (bIsActivelySprinting ? TargetSprintSpeed : BaseJogSpeed);
	MaxAcceleration = FMath::Lerp(MinAcceleration, MaxAccelerationValue, AccelNorm);
	RotationRate = FRotator(0.0f, FMath::Lerp(MinTurnRateYaw, MaxTurnRateYaw, AgilityNorm), 0.0f);
}
