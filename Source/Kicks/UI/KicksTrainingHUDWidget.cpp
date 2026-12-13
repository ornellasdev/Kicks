#include "UI/KicksTrainingHUDWidget.h"
#include "Core/KicksTrainingGameMode.h"
#include "Engine/World.h"
#include "Match/KicksTrainingChallengeComponent.h"

void UKicksTrainingHUDWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (const UWorld* World = GetWorld())
	{
		if (AKicksTrainingGameMode* TrainingGM = World->GetAuthGameMode<AKicksTrainingGameMode>())
		{
			CachedTrainingGameMode = TrainingGM;
			if (UKicksTrainingChallengeComponent* ChallengeComp = TrainingGM->GetChallengeComponent())
			{
				CachedChallengeComponent = ChallengeComp;
				ChallengeComp->OnTrainingStatsUpdated.AddDynamic(this, &UKicksTrainingHUDWidget::HandleStatsUpdated);
				ChallengeComp->OnTrainingTargetChanged.AddDynamic(this, &UKicksTrainingHUDWidget::HandleTargetChanged);
				ChallengeComp->OnTrainingFeedback.AddDynamic(this, &UKicksTrainingHUDWidget::HandleFeedback);

				BP_OnTrainingStatsUpdated(ChallengeComp->GetSessionStats());
				BP_OnTrainingTargetChanged(ChallengeComp->GetActiveTargetZone());
			}
		}
	}
}

void UKicksTrainingHUDWidget::NativeDestruct()
{
	if (UKicksTrainingChallengeComponent* ChallengeComp = CachedChallengeComponent.Get())
	{
		ChallengeComp->OnTrainingStatsUpdated.RemoveDynamic(this, &UKicksTrainingHUDWidget::HandleStatsUpdated);
		ChallengeComp->OnTrainingTargetChanged.RemoveDynamic(this, &UKicksTrainingHUDWidget::HandleTargetChanged);
		ChallengeComp->OnTrainingFeedback.RemoveDynamic(this, &UKicksTrainingHUDWidget::HandleFeedback);
	}

	CachedChallengeComponent.Reset();
	CachedTrainingGameMode.Reset();

	Super::NativeDestruct();
}

void UKicksTrainingHUDWidget::SelectTrainingMode(EKicksTrainingMode NewMode)
{
	if (AKicksTrainingGameMode* TrainingGM = CachedTrainingGameMode.Get())
	{
		TrainingGM->SetTrainingMode(NewMode);
	}
}

void UKicksTrainingHUDWidget::RequestInstantReset()
{
	if (AKicksTrainingGameMode* TrainingGM = CachedTrainingGameMode.Get())
	{
		TrainingGM->ResetTrainingDrill(true);
	}
}

void UKicksTrainingHUDWidget::SetGoalkeeperEnabled(bool bEnabled)
{
	if (AKicksTrainingGameMode* TrainingGM = CachedTrainingGameMode.Get())
	{
		TrainingGM->SetGoalkeeperEnabled(bEnabled);
	}
}

void UKicksTrainingHUDWidget::HandleStatsUpdated(const FKicksTrainingSessionStats& Stats)
{
	BP_OnTrainingStatsUpdated(Stats);
}

void UKicksTrainingHUDWidget::HandleTargetChanged(const FKicksTrainingTargetZone& TargetZone)
{
	BP_OnTrainingTargetChanged(TargetZone);
}

void UKicksTrainingHUDWidget::HandleFeedback(const FString& FeedbackMessage, int32 PointsDelta)
{
	BP_OnTrainingFeedback(FeedbackMessage, PointsDelta);
}
