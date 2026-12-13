#include "Characters/KicksAttributeComponent.h"
#include "Net/UnrealNetwork.h"

UKicksAttributeComponent::UKicksAttributeComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UKicksAttributeComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(UKicksAttributeComponent, Stats);
}

void UKicksAttributeComponent::SetStats(const FKicksAthleteStats& NewStats)
{
	if (GetOwner() && GetOwner()->HasAuthority())
	{
		Stats = NewStats;
	}
}

bool UKicksAttributeComponent::HasPlayStyle(EKicksPlayStyle PlayStyle) const
{
	return PlayStyle != EKicksPlayStyle::None
		&& (Stats.PrimaryPlayStyle == PlayStyle || Stats.SecondaryPlayStyle == PlayStyle);
}
