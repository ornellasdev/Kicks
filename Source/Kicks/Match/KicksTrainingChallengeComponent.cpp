#include "Match/KicksTrainingChallengeComponent.h"
#include "Characters/KicksAthleteCharacter.h"
#include "Dribbling/KicksDribblingComponent.h"
#include "Shooting/KicksShootingComponent.h"

UKicksTrainingChallengeComponent::UKicksTrainingChallengeComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UKicksTrainingChallengeComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UnbindCurrentAttacker();
	Super::EndPlay(EndPlayReason);
}

void UKicksTrainingChallengeComponent::BindToTrainingAttacker(AKicksAthleteCharacter* Attacker)
{
	UnbindCurrentAttacker();

	if (!Attacker)
	{
		return;
	}

	if (UKicksShootingComponent* ShootComp = Attacker->GetShootingComponent())
	{
		BoundShootingComp = ShootComp;
		ShootComp->OnShotExecuted.AddDynamic(this, &UKicksTrainingChallengeComponent::HandleShotExecuted);
	}

	if (UKicksDribblingComponent* DribbleComp = Attacker->GetDribblingComponent())
	{
		BoundDribblingComp = DribbleComp;
		DribbleComp->OnSkillMoveExecuted.AddDynamic(this, &UKicksTrainingChallengeComponent::HandleSkillMoveExecuted);
	}
}

void UKicksTrainingChallengeComponent::UnbindCurrentAttacker()
{
	if (UKicksShootingComponent* ShootComp = BoundShootingComp.Get())
	{
		ShootComp->OnShotExecuted.RemoveDynamic(this, &UKicksTrainingChallengeComponent::HandleShotExecuted);
	}
	if (UKicksDribblingComponent* DribbleComp = BoundDribblingComp.Get())
	{
		DribbleComp->OnSkillMoveExecuted.RemoveDynamic(this, &UKicksTrainingChallengeComponent::HandleSkillMoveExecuted);
	}

	BoundShootingComp.Reset();
	BoundDribblingComp.Reset();
}

void UKicksTrainingChallengeComponent::StartTrainingMode(EKicksTrainingMode NewMode)
{
	const int32 SavedBest = PersonalBestByMode.FindRef(NewMode);

	SessionStats = FKicksTrainingSessionStats();
	SessionStats.ActiveMode = NewMode;
	SessionStats.PersonalBestScore = SavedBest;

	LastShotTimingResult = EKicksTimingResult::None;
	bChallengeTimeExpired = false;

	switch (NewMode)
	{
	case EKicksTrainingMode::TimingFinishing:
	case EKicksTrainingMode::DribbleCircuit:
		SessionStats.RemainingChallengeSeconds = 60.0f;
		bIsTimedChallenge = true;
		break;

	case EKicksTrainingMode::SetPieceFreeKick:
	case EKicksTrainingMode::SetPiecePenalty:
		SessionStats.RemainingChallengeSeconds = 90.0f;
		bIsTimedChallenge = true;
		break;

	case EKicksTrainingMode::FreePlay1v1:
	default:
		SessionStats.RemainingChallengeSeconds = 0.0f;
		bIsTimedChallenge = false;
		break;
	}

	const bool bUseGoalTargets = (NewMode == EKicksTrainingMode::TimingFinishing
		|| NewMode == EKicksTrainingMode::SetPieceFreeKick
		|| NewMode == EKicksTrainingMode::SetPiecePenalty);

	if (bUseGoalTargets)
	{
		RollNextGoalTarget();
	}
	else
	{
		ActiveTargetZone = FKicksTrainingTargetZone();
		ActiveTargetZone.bActive = false;
		OnTrainingTargetChanged.Broadcast(ActiveTargetZone);
	}

	OnTrainingStatsUpdated.Broadcast(SessionStats);
}

void UKicksTrainingChallengeComponent::TickChallenge(float DeltaTime)
{
	if (!bIsTimedChallenge || bChallengeTimeExpired || DeltaTime <= 0.0f)
	{
		return;
	}

	SessionStats.RemainingChallengeSeconds = FMath::Max(0.0f, SessionStats.RemainingChallengeSeconds - DeltaTime);
	if (SessionStats.RemainingChallengeSeconds <= 0.0f)
	{
		bChallengeTimeExpired = true;
		if (SessionStats.CurrentScore > SessionStats.PersonalBestScore)
		{
			SessionStats.PersonalBestScore = SessionStats.CurrentScore;
			PersonalBestByMode.Add(SessionStats.ActiveMode, SessionStats.PersonalBestScore);
		}
		OnTrainingFeedback.Broadcast(TEXT("Desafio concluído!"), 0);
	}

	OnTrainingStatsUpdated.Broadcast(SessionStats);
}

void UKicksTrainingChallengeComponent::NotifyGoalScored(const FVector& BallImpactLocation)
{
	if (bIsTimedChallenge && bChallengeTimeExpired)
	{
		return;
	}

	++SessionStats.GoalsScored;
	++SessionStats.CurrentStreak;
	SessionStats.BestStreak = FMath::Max(SessionStats.BestStreak, SessionStats.CurrentStreak);

	int32 TotalPoints = 200 + ((SessionStats.CurrentStreak - 1) * 50);
	FString Label = TEXT("GOL!");

	if (LastShotTimingResult == EKicksTimingResult::GreenPerfect)
	{
		TotalPoints += 250;
		Label = TEXT("GOL VERDE NEON!");
	}

	if (ActiveTargetZone.bActive)
	{
		const FVector PlaneImpact(ActiveTargetZone.WorldCenter.X, BallImpactLocation.Y, BallImpactLocation.Z);
		if (FVector::Dist(PlaneImpact, ActiveTargetZone.WorldCenter) <= ActiveTargetZone.RadiusCm)
		{
			++SessionStats.TargetsHit;
			TotalPoints += ActiveTargetZone.BonusPoints;
			Label = TEXT("NA GAVETA! ALVO ATINGIDO!");
			RollNextGoalTarget();
		}
	}

	LastShotTimingResult = EKicksTimingResult::None;
	AddScore(TotalPoints, Label);
}

void UKicksTrainingChallengeComponent::NotifyAttemptMissed(const FString& Reason)
{
	if (bIsTimedChallenge && bChallengeTimeExpired)
	{
		return;
	}

	SessionStats.CurrentStreak = 0;
	LastShotTimingResult = EKicksTimingResult::None;
	OnTrainingStatsUpdated.Broadcast(SessionStats);
	OnTrainingFeedback.Broadcast(Reason, 0);
}

void UKicksTrainingChallengeComponent::RollNextGoalTarget()
{
	const float HalfGoalWidth = KicksPitchConstants::GoalWidthCm * 0.5f;
	const float CornerY = FMath::RandBool() ? (HalfGoalWidth - 85.0f) : -(HalfGoalWidth - 85.0f);
	const float CornerZ = FMath::RandBool() ? (KicksPitchConstants::GoalHeightCm - 65.0f) : 65.0f;

	ActiveTargetZone.WorldCenter = FVector(KicksPitchConstants::HalfLengthCm, CornerY, CornerZ);
	ActiveTargetZone.RadiusCm = 85.0f;
	ActiveTargetZone.BonusPoints = 250;
	ActiveTargetZone.bActive = true;

	OnTrainingTargetChanged.Broadcast(ActiveTargetZone);
}

void UKicksTrainingChallengeComponent::AddScore(int32 PointsDelta, const FString& FeedbackMessage)
{
	SessionStats.CurrentScore = FMath::Max(0, SessionStats.CurrentScore + PointsDelta);
	if (SessionStats.CurrentScore > SessionStats.PersonalBestScore)
	{
		SessionStats.PersonalBestScore = SessionStats.CurrentScore;
		PersonalBestByMode.Add(SessionStats.ActiveMode, SessionStats.PersonalBestScore);
	}

	OnTrainingStatsUpdated.Broadcast(SessionStats);
	if (!FeedbackMessage.IsEmpty() || PointsDelta != 0)
	{
		OnTrainingFeedback.Broadcast(FeedbackMessage, PointsDelta);
	}
}

void UKicksTrainingChallengeComponent::HandleShotExecuted(EKicksShotType ShotType, EKicksTimingResult TimingResult, float FinalPower01)
{
	if (bIsTimedChallenge && bChallengeTimeExpired)
	{
		return;
	}

	++SessionStats.AttemptsTotal;
	LastShotTimingResult = TimingResult;

	if (TimingResult == EKicksTimingResult::GreenPerfect)
	{
		++SessionStats.GreenTimingShots;
		AddScore(100, TEXT("Timing Verde Neon!"));
		return;
	}

	OnTrainingStatsUpdated.Broadcast(SessionStats);
}

void UKicksTrainingChallengeComponent::HandleSkillMoveExecuted(EKicksSkillMoveType SkillMove, bool bSpamPenalized)
{
	if (bIsTimedChallenge && bChallengeTimeExpired)
	{
		return;
	}

	if (bSpamPenalized)
	{
		SessionStats.CurrentStreak = 0;
		OnTrainingStatsUpdated.Broadcast(SessionStats);
		OnTrainingFeedback.Broadcast(TEXT("Anti-spam ativo"), 0);
		return;
	}

	++SessionStats.CleanSkillMoves;
	const int32 Points = (SessionStats.ActiveMode == EKicksTrainingMode::DribbleCircuit) ? 150 : 75;
	AddScore(Points, TEXT("Drible limpo!"));
}
