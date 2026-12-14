#include "AI/KicksTacticalAIComponent.h"
#include "Ball/KicksBall.h"
#include "Characters/KicksAthleteCharacter.h"
#include "Core/KicksGameState.h"
#include "Engine/World.h"
#include "Movement/KicksStaminaComponent.h"
#include "Passing/KicksPassingComponent.h"
#include "Shooting/KicksShootingComponent.h"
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

	// Assistência de recepção: vale para a IA e para o humano que não está mexendo o analógico.
	if (Athlete->HasIncomingPass() && !Athlete->IsGoalkeeper() && !Athlete->IsSentOff()
		&& (!Athlete->IsHumanControlled() || !Athlete->IsHumanMoveInputActive()))
	{
		if (RunToIncomingPass(Athlete))
		{
			return;
		}
	}

	if (Athlete->IsHumanControlled() || Athlete->IsGoalkeeper() || Athlete->IsSentOff())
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

	const auto* State = GetWorld()->GetGameState<AKicksGameState>();
	if (!State || State->GetMatchPhase() != EKicksMatchPhase::Playing)
	{
		Athlete->SetSprintIntent(false);
		return;
	}

	const FVector BallLoc = MatchBall->GetActorLocation();
	const bool bTeamHasPossession = TeamManager->DoesTeamHavePossession(MatchBall);

	FVector TargetLocation = FVector::ZeroVector;
	bool bIsManualSprintCommand = false;

	const auto* Carrier = MatchBall->GetCurrentControllerAthlete();
	const bool bKeeperHolding = Carrier && Carrier->IsGoalkeeper();
	const bool bContestBall = !bKeeperHolding && (!Carrier || !bTeamHasPossession)
		&& TeamManager->FindClosestOutfieldAthleteToPoint(BallLoc, nullptr) == Athlete;
	if (Carrier == Athlete)
	{
		const float Sign = Athlete->GetTeamSide() == EKicksTeamSide::Home ? 1.f : -1.f;
		TargetLocation = FVector(Sign * KicksPitchConstants::HalfLengthCm, 0, 0);
		const FVector ToGoal = TargetLocation - Athlete->GetActorLocation();
		const bool bCanShoot = ToGoal.Size2D() < 1850.f && FMath::Abs(ToGoal.Y) < 1050.f;
		auto* Shot = Athlete->GetShootingComponent();
		auto* Pass = Athlete->GetPassingComponent();
		if (bCanShoot || Shot->IsChargingOrWindingUp())
		{
			Pass->CancelPassCharge();
			if (!Shot->IsChargingOrWindingUp())
			{
				Athlete->BeginShotIntent(EKicksShotType::Standard);
			}
			else if (Shot->GetCurrentShotPower() >= 0.55f)
			{
				Athlete->ReleaseShotIntent();
			}
		}
		else
		{
			// Procura um companheiro à frente com espaço para receber.
			const auto* Opponents = State->GetTeamManager(Sign > 0 ? EKicksTeamSide::Away : EKicksTeamSide::Home);
			float BestGain = 600.f;
			for (const auto* Mate : TeamManager->GetRoster())
			{
				if (!Mate || Mate->IsGoalkeeper() || Mate->IsSentOff()) continue;
				const FVector Offset = Mate->GetActorLocation() - Athlete->GetActorLocation();
				const float Gain = Offset.X * Sign;
				if (Gain <= BestGain || Offset.Size2D() > 2100.f) continue;
				const auto* Marker = Opponents ? Opponents->FindClosestOutfieldAthleteToPoint(Mate->GetActorLocation(), nullptr) : nullptr;
				if (Marker && FVector::Dist2D(Marker->GetActorLocation(), Mate->GetActorLocation()) < 350.f) continue;
				TargetLocation = Mate->GetActorLocation();
				BestGain = Gain;
			}
			if (BestGain > 600.f)
			{
				if (!Pass->IsChargingPass()) Athlete->BeginPassIntent(EKicksPassType::Short);
				else if (Pass->GetCurrentPassPower() >= 0.6f) Athlete->ReleasePassIntent();
			}
			else if (Pass->IsChargingPass()) Pass->CancelPassCharge();
		}
	}
	else if (bContestBall)
	{
		TargetLocation = BallLoc;
		bIsManualSprintCommand = true;
	}
	else if (ActiveRunCommand != EKicksAIRunCommand::None)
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
	// Abre o corredor de reposição enquanto a bola está nas mãos do goleiro.
	if (bKeeperHolding)
	{
		const FVector KeeperLoc = Carrier->GetActorLocation();
		const float Sign = Carrier->GetTeamSide() == EKicksTeamSide::Home ? 1.f : -1.f;
		if (FVector::Dist2D(AthleteLoc, KeeperLoc) < 500.f || FVector::Dist2D(TargetLocation, KeeperLoc) < 500.f)
		{
			const float Side = AthleteLoc.Y >= KeeperLoc.Y ? 1.f : -1.f;
			TargetLocation = KeeperLoc + FVector(Sign * 370.f, Side * 520.f, 0.f);
		}
	}
	const FVector ToTargetXY(TargetLocation.X - AthleteLoc.X, TargetLocation.Y - AthleteLoc.Y, 0.0f);
	const float DistToTarget = ToTargetXY.Size();

	// Contenção espacial sem desarme automático quando próximo ao portador adversário
	const AKicksAthleteCharacter* BallOwner = MatchBall->GetCurrentControllerAthlete();
	const bool bShadowOpponentCarrier = !bKeeperHolding && !bTeamHasPossession
		&& BallOwner
		&& BallOwner->GetTeamSide() != Athlete->GetTeamSide()
		&& FVector::Dist2D(AthleteLoc, BallLoc) <= JockeyShadowDistanceCm;

	Athlete->SetJockeyIntent(bShadowOpponentCarrier);

	if (DistToTarget <= (bContestBall ? 65.f : AnchorArrivalToleranceCm))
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

bool UKicksTacticalAIComponent::RunToIncomingPass(AKicksAthleteCharacter* Athlete)
{
	AKicksBall* MatchBall = ResolveMatchBall();
	if (!MatchBall)
	{
		return false;
	}

	// Alguém dominou (interceptação ou o próprio receptor): acabou a assistência.
	if (const AKicksAthleteCharacter* Holder = MatchBall->GetCurrentControllerAthlete())
	{
		if (Holder != Athlete)
		{
			Athlete->ClearIncomingPass();
		}
		return false;
	}

	const FVector AthleteLoc = Athlete->GetActorLocation();
	const FVector BallLoc = MatchBall->GetActorLocation();
	const FVector BallVel = MatchBall->GetBallVelocity();

	// Longe: corre para o ponto do passe. Perto: vai de encontro à bola, um pouco à frente da trajetória.
	FVector Target = Athlete->GetIncomingPassTarget();
	const float DistToBall = FVector::Dist2D(AthleteLoc, BallLoc);
	if (DistToBall < ReceptionMeetBallDistanceCm)
	{
		Target = BallLoc + FVector(BallVel.X, BallVel.Y, 0.0f) * 0.12f;
	}

	const FVector ToTarget(Target.X - AthleteLoc.X, Target.Y - AthleteLoc.Y, 0.0f);
	const float Dist = ToTarget.Size();
	if (Dist <= 45.0f)
	{
		Athlete->ApplyMoveIntent(FVector2D::ZeroVector);
		Athlete->SetSprintIntent(false);
		return true;
	}

	const FVector Dir = ToTarget / Dist;
	Athlete->ApplyMoveIntent(FVector2D(Dir.X, Dir.Y));
	Athlete->SetSprintIntent(Athlete->IsIncomingThroughBall() || Dist > 450.0f);
	return true;
}
