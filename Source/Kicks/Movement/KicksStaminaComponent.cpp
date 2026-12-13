#include "Movement/KicksStaminaComponent.h"
#include "Characters/KicksAttributeComponent.h"
#include "Net/UnrealNetwork.h"

UKicksStaminaComponent::UKicksStaminaComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	SetIsReplicatedByDefault(true);
}

void UKicksStaminaComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(UKicksStaminaComponent, CurrentSprintStamina);
	DOREPLIFETIME(UKicksStaminaComponent, MaxEnergyCap);
}

void UKicksStaminaComponent::SetSprinting(bool bNewSprinting)
{
	bIsSprinting = bNewSprinting;
}

void UKicksStaminaComponent::ConsumeBurstStamina(float InstantCost, float FatigueCost)
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return;
	}

	const float Resistance = GetStaminaResistanceMultiplier();
	MaxEnergyCap = FMath::Max(MinEnergyCapFloor, MaxEnergyCap - (FatigueCost * Resistance));
	CurrentSprintStamina = FMath::Clamp(CurrentSprintStamina - (InstantCost * Resistance), 0.0f, MaxEnergyCap);

	OnStaminaChanged.Broadcast(GetCurrentSprintNormalized(), GetMaxCapNormalized());
}

void UKicksStaminaComponent::ResetFullStamina()
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return;
	}

	CurrentSprintStamina = 100.0f;
	MaxEnergyCap = 100.0f;
	OnStaminaChanged.Broadcast(1.0f, 1.0f);
}

void UKicksStaminaComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return;
	}

	const float PrevSprint = CurrentSprintStamina;
	const float PrevCap = MaxEnergyCap;
	const float Resistance = GetStaminaResistanceMultiplier();

	if (bIsSprinting && CanSprint())
	{
		CurrentSprintStamina = FMath::Max(0.0f, CurrentSprintStamina - (BaseSprintDrainPerSecond * Resistance * DeltaTime));
		MaxEnergyCap = FMath::Max(MinEnergyCapFloor, MaxEnergyCap - (BaseFatigueDecayPerSecond * Resistance * DeltaTime));
		CurrentSprintStamina = FMath::Min(CurrentSprintStamina, MaxEnergyCap);
	}
	else
	{
		CurrentSprintStamina = FMath::Min(MaxEnergyCap, CurrentSprintStamina + (BaseSprintRegenPerSecond * DeltaTime));
	}

	if (!FMath::IsNearlyEqual(PrevSprint, CurrentSprintStamina, 0.05f) || !FMath::IsNearlyEqual(PrevCap, MaxEnergyCap, 0.05f))
	{
		OnStaminaChanged.Broadcast(GetCurrentSprintNormalized(), GetMaxCapNormalized());
	}
}

float UKicksStaminaComponent::GetStaminaResistanceMultiplier() const
{
	if (const AActor* Owner = GetOwner())
	{
		if (const UKicksAttributeComponent* AttrComp = Owner->FindComponentByClass<UKicksAttributeComponent>())
		{
			// Atributo Stamina 40 -> 1.25x consumo; Stamina 99 -> 0.70x consumo
			return FMath::Lerp(1.25f, 0.70f, AttrComp->GetNormalizedStamina());
		}
	}
	return 1.0f;
}
