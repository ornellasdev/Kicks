#include "AI/KicksTacticalAIComponent.h"
#include "Ball/KicksBall.h"
#include "Characters/KicksAthleteCharacter.h"
#include "Core/KicksGameState.h"
#include "Engine/World.h"
#include "Movement/KicksStaminaComponent.h"
#include "Tactics/KicksTeamManager.h"

UKicksTacticalAIComponent::UKicksTacticalAIComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	SetIsReplicatedByDefault(true);
}

void UKicksTacticalAIComponent::IssueRunCommand(EKicksAIRunCommand NewCommand, float DurationSec)
{
	ActiveRunCommand = NewCommand;
	RunCommandTimerRemaining = (NewCommand == EKicksAIRunCommand::None)
		? 0.0f
		: (DurationSec > 0.0f ? DurationSec : ManualRunDurationSec);
}

void UKicksTacticalAIComponent::ClearRunCommand()
{
	ActiveRunCommand = EKicksAIRunCommand::None;
	RunCommandTimerRemaining = 0.0f;
}

void UKicksTacticalAIComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	AKicksAthleteCharacter* Athlete = Cast<AKicksAthleteCharacter>(GetOwner());
	if (!Athlete || !Athlete->HasAuthority())
	{
		return;
	}

	if (Athlete->IsHumanControlled() || Athlete->IsGoalkeeper())
	{
		if (ActiveRunCommand != EKicksAIRunCommand::None)
		{
			ClearRunCommand();
		}
		return;
	}

	if (RunCommandTimerRemaining > 0.0f)
	{
		RunCommandTimerRemaining = FMath::Max(0.0f, RunCommandTimerRemaining - DeltaTime);
		if (RunCommandTimerRemaining <= 0.0f)
		{
			ActiveRunCommand = EKicksAIRunCommand::None;
		}
	}

	AKicksBall* MatchBall = ResolveMatchBall();
	AKicksTeamManager* TeamManager = ResolveTeamManager(Athlete);
	if (!MatchBall || !TeamManager)
	{
		return;
	}

	const FVector BallLoc = MatchBall->GetActorLocation();
	const bool bTeamHasPossession = TeamManager->DoesTeamHavePossession(MatchBall);

	FVector TargetLocation = FVector::ZeroVector;
	bool bIsManualSprintCommand = false;

	if (ActiveRunCommand != EKicksAIRunCommand::None)
	{
		TargetLocation = ComputeRunCommandTarget(Athlete, TeamManager, MatchBall);
		bIsManualSprintCommand = (ActiveRunCommand == EKicksAIRunCommand::TriggerRunInBehind);
	}
	else
	{
		const int32 SlotIndex = FMath::Max(1, Athlete->GetFormationSlotIndex());
		TargetLocation = TeamManager->ComputeTacticalWorldPosition(SlotIndex, BallLoc, bTeamHasPossession);

		// Cobertura defensiva automática quando o jogador humano sai da linha para dar o bote
		if (!bTeamHasPossession)
		{
			if (const AKicksAthleteCharacter* HumanAthlete = TeamManager->GetHumanControlledAthlete())
			{
				if (HumanAthlete != Athlete && FVector::Dist2D(HumanAthlete->GetActorLocation(), BallLoc) < 550.0f)
				{
					TargetLocation = FMath::Lerp(TargetLocation, FVector(BallLoc.X, BallLoc.Y, 0.0f), 0.16f);
				}
			}
		}
		else if (FVector::Dist2D(TargetLocation, BallLoc) < 420.0f)
		{
			// Abre leve ângulo de triângulo de passe para não embolar no portador
			const float LateralPush = (Athlete->GetActorLocation().Y >= BallLoc.Y) ? 380.0f : -380.0f;
			TargetLocation.Y = FMath::Clamp(TargetLocation.Y + LateralPush, -KicksPitchConstants::HalfWidthCm + 250.0f, KicksPitchConstants::HalfWidthCm - 250.0f);
		}
	}

	const FVector AthleteLoc = Athlete->GetActorLocation();
	const FVector ToTargetXY(TargetLocation.X - AthleteLoc.X, TargetLocation.Y - AthleteLoc.Y, 0.0f);
	const float DistToTarget = ToTargetXY.Size();

	// Contenção espacial sem desarme automático quando próximo ao portador adversário
	const AKicksAthleteCharacter* BallOwner = MatchBall->GetCurrentControllerAthlete();
	const bool bShadowOpponentCarrier = !bTeamHasPossession
		&& BallOwner
		&& BallOwner->GetTeamSide() != Athlete->GetTeamSide()
		&& FVector::Dist2D(AthleteLoc, BallLoc) <= JockeyShadowDistanceCm;

	Athlete->SetJockeyIntent(bShadowOpponentCarrier);

	if (DistToTarget <= AnchorArrivalToleranceCm)
	{
		Athlete->ApplyMoveIntent(FVector2D::ZeroVector);
		Athlete->SetSprintIntent(false);
		return;
	}

	const FVector MoveDir = ToTargetXY / DistToTarget;
	Athlete->ApplyMoveIntent(FVector2D(MoveDir.X, MoveDir.Y));

	// Consciência de Stamina dupla: evita quebrar o teto de energia dos colegas sem bola
	const UKicksStaminaComponent* StaminaComp = Athlete->GetStaminaComponent();
	const bool bHasHealthyStamina = !StaminaComp
		|| (StaminaComp->GetMaxCapNormalized() >= 0.45f && StaminaComp->GetCurrentSprintNormalized() >= 0.25f);

	const bool bWantsSprint = !bShadowOpponentCarrier
		&& (bIsManualSprintCommand || (DistToTarget > SprintDistanceThresholdCm && bHasHealthyStamina));

	Athlete->SetSprintIntent(bWantsSprint);
}

AKicksBall* UKicksTacticalAIComponent::ResolveMatchBall() const
{
	if (const UWorld* World = GetWorld())
	{
		if (const AKicksGameState* KicksGS = World->GetGameState<AKicksGameState>())
		{
			return KicksGS->GetMatchBall();
		}
	}
	return nullptr;
}

AKicksTeamManager* UKicksTacticalAIComponent::ResolveTeamManager(const AKicksAthleteCharacter* Athlete) const
{
	if (!Athlete)
	{
		return nullptr;
	}

	if (const UWorld* World = GetWorld())
	{
		if (const AKicksGameState* KicksGS = World->GetGameState<AKicksGameState>())
		{
			return KicksGS->GetTeamManager(Athlete->GetTeamSide());
		}
	}
	return nullptr;
}

FVector UKicksTacticalAIComponent::ComputeRunCommandTarget(
	const AKicksAthleteCharacter* Athlete,
	const AKicksTeamManager* TeamManager,
	const AKicksBall* MatchBall) const
{
	const float AttackSign = (Athlete->GetTeamSide() == EKicksTeamSide::Away) ? -1.0f : 1.0f;
	const FVector AthleteLoc = Athlete->GetActorLocation();
	const FVector BallLoc = MatchBall->GetActorLocation();

	if (ActiveRunCommand == EKicksAIRunCommand::TriggerRunInBehind)
	{
		const float TargetX = FMath::Clamp(
			AthleteLoc.X + (AttackSign * 1800.0f),
			-KicksPitchConstants::HalfLengthCm * 0.90f,
			KicksPitchConstants::HalfLengthCm * 0.90f
		);
		return FVector(TargetX, AthleteLoc.Y, 0.0f);
	}

	if (ActiveRunCommand == EKicksAIRunCommand::CallShortSupport)
	{
		const FVector FromBallToAthlete(AthleteLoc.X - BallLoc.X, AthleteLoc.Y - BallLoc.Y, 0.0f);
		const FVector ApproachDir = FromBallToAthlete.IsNearlyZero()
			? FVector(-AttackSign, 0.0f, 0.0f)
			: FromBallToAthlete.GetSafeNormal();
		return FVector(BallLoc.X, BallLoc.Y, 0.0f) + (ApproachDir * SupportTargetDistanceCm);
	}

	return TeamManager->ComputeTacticalWorldPosition(FMath::Max(1, Athlete->GetFormationSlotIndex()), BallLoc, true);
}
