#include "UI/KicksPlayerCardWidget.h"
#include "Characters/KicksAthleteCharacter.h"
#include "Characters/KicksAttributeComponent.h"
#include "Controllers/KicksTeamPlayerController.h"
#include "Core/KicksGameState.h"
#include "Engine/World.h"
#include "Movement/KicksStaminaComponent.h"
#include "Tactics/KicksTeamManager.h"
#include "UI/KicksBrandTheme.h"

FLinearColor UKicksPlayerCardWidget::GetCardAccentColor() const
{
	return bTrackClosestOpponent
		? UKicksBrandTheme::GetLilacColor()
		: UKicksBrandTheme::GetNeonGreenColor();
}

void UKicksPlayerCardWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	RefreshAccumulator += InDeltaTime;
	if (RefreshAccumulator < RefreshIntervalSeconds)
	{
		return;
	}
	RefreshAccumulator = 0.0f;

	const AKicksAthleteCharacter* Target = ResolveTargetAthlete();
	if (!Target)
	{
		return;
	}

	FKicksPlayerCardViewData Data;
	Data.DisplayName = Target->GetAthleteDisplayName();
	Data.PrimaryRole = Target->GetPrimaryRole();
	Data.bIsOpponent = bTrackClosestOpponent;

	if (const UKicksAttributeComponent* AttrComp = Target->GetAttributeComponent())
	{
		Data.OverallRating = AttrComp->GetOverallRating(Target->IsGoalkeeper());
		Data.Pace = AttrComp->GetPaceOverall();
		Data.Shooting = AttrComp->GetShootingOverall();
		Data.Passing = AttrComp->GetPassingOverall();
		Data.Dribbling = AttrComp->GetDribblingOverall();
		Data.Defending = AttrComp->GetDefendingOverall();
		Data.Physical = AttrComp->GetPhysicalOverall();
	}

	if (const UKicksStaminaComponent* StaminaComp = Target->GetStaminaComponent())
	{
		Data.SprintStamina01 = StaminaComp->GetCurrentSprintNormalized();
		Data.MaxCapStamina01 = StaminaComp->GetMaxCapNormalized();
	}

	CachedCardData = Data;
	BP_OnPlayerCardUpdated(CachedCardData);
}

AKicksAthleteCharacter* UKicksPlayerCardWidget::ResolveTargetAthlete() const
{
	const AKicksTeamPlayerController* PC = Cast<AKicksTeamPlayerController>(GetOwningPlayer());
	AKicksAthleteCharacter* ActiveAthlete = PC ? PC->GetActiveAthlete() : nullptr;
	if (!ActiveAthlete)
	{
		return nullptr;
	}

	if (!bTrackClosestOpponent)
	{
		return ActiveAthlete;
	}

	const UWorld* World = GetWorld();
	const AKicksGameState* KicksGS = World ? World->GetGameState<AKicksGameState>() : nullptr;
	if (!KicksGS)
	{
		return nullptr;
	}

	const EKicksTeamSide OpponentSide = (ActiveAthlete->GetTeamSide() == EKicksTeamSide::Home)
		? EKicksTeamSide::Away
		: EKicksTeamSide::Home;

	const AKicksTeamManager* OpponentManager = KicksGS->GetTeamManager(OpponentSide);
	if (!OpponentManager)
	{
		return nullptr;
	}

	return OpponentManager->FindClosestOutfieldAthleteToPoint(ActiveAthlete->GetActorLocation(), nullptr);
}
