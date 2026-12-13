#include "UI/KicksMatchHUDWidget.h"
#include "Characters/KicksAthleteCharacter.h"
#include "Controllers/KicksTeamPlayerController.h"
#include "Core/KicksGameState.h"
#include "Engine/World.h"
#include "Match/KicksRefereeManager.h"
#include "Movement/KicksStaminaComponent.h"

void UKicksMatchHUDWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (const UWorld* World = GetWorld())
	{
		if (AKicksGameState* KicksGS = World->GetGameState<AKicksGameState>())
		{
			CachedGameState = KicksGS;
			KicksGS->OnScoreChanged.AddDynamic(this, &UKicksMatchHUDWidget::HandleScoreChanged);
			KicksGS->OnGoalScored.AddDynamic(this, &UKicksMatchHUDWidget::HandleGoalScored);
			KicksGS->OnMatchClockUpdated.AddDynamic(this, &UKicksMatchHUDWidget::HandleClockUpdated);
			KicksGS->OnMatchPhaseChanged.AddDynamic(this, &UKicksMatchHUDWidget::HandleMatchPhaseChanged);
			KicksGS->OnLiveStatsUpdated.AddDynamic(this, &UKicksMatchHUDWidget::HandleLiveStatsUpdated);

			if (AKicksRefereeManager* Referee = KicksGS->GetRefereeManager())
			{
				CachedRefereeManager = Referee;
				Referee->OnRefereeWhistle.AddDynamic(this, &UKicksMatchHUDWidget::HandleRefereeWhistle);
			}

			BP_OnScoreUpdated(KicksGS->GetHomeScore(), KicksGS->GetAwayScore());
			BP_OnClockUpdated(KicksGS->GetFormattedMatchClock(), KicksGS->GetCurrentHalf(), KicksGS->GetAddedStoppageSeconds());
			BP_OnMatchPhaseChanged(KicksGS->GetMatchPhase());
			BP_OnLiveStatsUpdated(KicksGS->GetLiveStats());
		}
	}
}

void UKicksMatchHUDWidget::NativeDestruct()
{
	if (AKicksGameState* KicksGS = CachedGameState.Get())
	{
		KicksGS->OnScoreChanged.RemoveDynamic(this, &UKicksMatchHUDWidget::HandleScoreChanged);
		KicksGS->OnGoalScored.RemoveDynamic(this, &UKicksMatchHUDWidget::HandleGoalScored);
		KicksGS->OnMatchClockUpdated.RemoveDynamic(this, &UKicksMatchHUDWidget::HandleClockUpdated);
		KicksGS->OnMatchPhaseChanged.RemoveDynamic(this, &UKicksMatchHUDWidget::HandleMatchPhaseChanged);
		KicksGS->OnLiveStatsUpdated.RemoveDynamic(this, &UKicksMatchHUDWidget::HandleLiveStatsUpdated);
	}

	if (AKicksRefereeManager* Referee = CachedRefereeManager.Get())
	{
		Referee->OnRefereeWhistle.RemoveDynamic(this, &UKicksMatchHUDWidget::HandleRefereeWhistle);
	}

	CachedGameState.Reset();
	CachedRefereeManager.Reset();

	Super::NativeDestruct();
}

void UKicksMatchHUDWidget::GetActiveAthleteStamina(float& OutSprint01, float& OutMaxCap01) const
{
	OutSprint01 = 1.0f;
	OutMaxCap01 = 1.0f;

	if (const AKicksTeamPlayerController* PC = Cast<AKicksTeamPlayerController>(GetOwningPlayer()))
	{
		if (const AKicksAthleteCharacter* Athlete = PC->GetActiveAthlete())
		{
			if (const UKicksStaminaComponent* StaminaComp = Athlete->GetStaminaComponent())
			{
				OutSprint01 = StaminaComp->GetCurrentSprintNormalized();
				OutMaxCap01 = StaminaComp->GetMaxCapNormalized();
			}
		}
	}
}

void UKicksMatchHUDWidget::HandleScoreChanged(int32 HomeScore, int32 AwayScore)
{
	BP_OnScoreUpdated(HomeScore, AwayScore);
}

void UKicksMatchHUDWidget::HandleGoalScored(EKicksTeamSide ScoringTeam, AKicksAthleteCharacter* Scorer)
{
	BP_OnGoalScored(ScoringTeam);
}

void UKicksMatchHUDWidget::HandleClockUpdated(float ElapsedSeconds, EKicksMatchHalf CurrentHalf, float AddedStoppageSeconds)
{
	if (const AKicksGameState* KicksGS = CachedGameState.Get())
	{
		BP_OnClockUpdated(KicksGS->GetFormattedMatchClock(), CurrentHalf, AddedStoppageSeconds);
	}
}

void UKicksMatchHUDWidget::HandleMatchPhaseChanged(EKicksMatchPhase NewPhase)
{
	BP_OnMatchPhaseChanged(NewPhase);
}

void UKicksMatchHUDWidget::HandleRefereeWhistle(const FKicksRefereeCall& Call)
{
	BP_OnRefereeCall(Call);
}

void UKicksMatchHUDWidget::HandleLiveStatsUpdated(const FKicksMatchLiveStats& LiveStats)
{
	BP_OnLiveStatsUpdated(LiveStats);
}
