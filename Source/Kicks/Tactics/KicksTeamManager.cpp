#include "Tactics/KicksTeamManager.h"
#include "Ball/KicksBall.h"
#include "Characters/KicksAthleteCharacter.h"
#include "Characters/KicksAthleteGenerator.h"
#include "Core/KicksPlayerState.h"
#include "Net/UnrealNetwork.h"

AKicksTeamManager::AKicksTeamManager()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;

	DefensivePlanConfig.Formation = EKicksFormationType::F_532;
	DefensivePlanConfig.LineHeight = EKicksDefensiveLineHeight::Low;
	DefensivePlanConfig.Pressing = EKicksPressingIntensity::Contain;
	DefensivePlanConfig.AttackingStyle = EKicksAttackingStyle::DirectTransition;

	BalancedPlanConfig.Formation = EKicksFormationType::F_433;
	BalancedPlanConfig.LineHeight = EKicksDefensiveLineHeight::Medium;
	BalancedPlanConfig.Pressing = EKicksPressingIntensity::Balanced;
	BalancedPlanConfig.AttackingStyle = EKicksAttackingStyle::Balanced;

	AttackingPlanConfig.Formation = EKicksFormationType::F_343;
	AttackingPlanConfig.LineHeight = EKicksDefensiveLineHeight::High;
	AttackingPlanConfig.Pressing = EKicksPressingIntensity::CounterPress;
	AttackingPlanConfig.AttackingStyle = EKicksAttackingStyle::Possession;
}

void AKicksTeamManager::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AKicksTeamManager, TeamSide);
	DOREPLIFETIME(AKicksTeamManager, ActivePlan);
	DOREPLIFETIME(AKicksTeamManager, ActiveQuickTactics);
	DOREPLIFETIME(AKicksTeamManager, BenchRoster);
	DOREPLIFETIME(AKicksTeamManager, PendingSubstitutions);
}

void AKicksTeamManager::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!HasAuthority())
	{
		return;
	}

	if (OffsideTrapTimerRemaining > 0.0f)
	{
		OffsideTrapTimerRemaining = FMath::Max(0.0f, OffsideTrapTimerRemaining - DeltaTime);
		if (OffsideTrapTimerRemaining <= 0.0f && IsQuickTacticActive(EKicksQuickTacticToggle::OffsideTrap))
		{
			ActiveQuickTactics.Remove(EKicksQuickTacticToggle::OffsideTrap);
			OnQuickTacticChanged.Broadcast(TeamSide, EKicksQuickTacticToggle::OffsideTrap, false);
		}
	}
}

void AKicksTeamManager::SetTeamSide(EKicksTeamSide NewTeamSide)
{
	if (HasAuthority())
	{
		TeamSide = NewTeamSide;
	}
}

void AKicksTeamManager::RegisterAthlete(AKicksAthleteCharacter* Athlete)
{
	if (!Athlete || Roster.Contains(Athlete))
	{
		return;
	}

	Roster.Add(Athlete);

	if (!HasAuthority())
	{
		return;
	}

	if (Athlete->IsGoalkeeper())
	{
		Athlete->SetFormationSlotIndex(0);
		return;
	}

	if (Athlete->GetFormationSlotIndex() >= 1 && Athlete->GetFormationSlotIndex() <= 10)
	{
		return;
	}

	// Atribui o primeiro slot de linha livre (1..10)
	TSet<int32> UsedSlots;
	for (const AKicksAthleteCharacter* Member : Roster)
	{
		if (Member && Member != Athlete && Member->GetFormationSlotIndex() >= 1)
		{
			UsedSlots.Add(Member->GetFormationSlotIndex());
		}
	}

	for (int32 SlotIdx = 1; SlotIdx <= 10; ++SlotIdx)
	{
		if (!UsedSlots.Contains(SlotIdx))
		{
			Athlete->SetFormationSlotIndex(SlotIdx);
			return;
		}
	}
}

void AKicksTeamManager::CycleTacticPlan(int32 Direction)
{
	const int32 CurrentIdx = static_cast<int32>(ActivePlan);
	const int32 ClampedNext = FMath::Clamp(CurrentIdx + (Direction >= 0 ? 1 : -1), 0, 2);
	SetActiveTacticPlan(static_cast<EKicksTacticPlan>(ClampedNext));
}

void AKicksTeamManager::SetActiveTacticPlan(EKicksTacticPlan NewPlan)
{
	if (!HasAuthority() || ActivePlan == NewPlan)
	{
		return;
	}

	ActivePlan = NewPlan;
	OnTacticPlanChanged.Broadcast(TeamSide, ActivePlan);
}

void AKicksTeamManager::ToggleQuickTactic(EKicksQuickTacticToggle Toggle)
{
	if (!HasAuthority())
	{
		return;
	}

	if (Toggle == EKicksQuickTacticToggle::OffsideTrap)
	{
		if (!ActiveQuickTactics.Contains(Toggle))
		{
			ActiveQuickTactics.Add(Toggle);
		}
		OffsideTrapTimerRemaining = OffsideTrapDurationSec;
		OnQuickTacticChanged.Broadcast(TeamSide, Toggle, true);
		return;
	}

	if (ActiveQuickTactics.Contains(Toggle))
	{
		ActiveQuickTactics.Remove(Toggle);
		OnQuickTacticChanged.Broadcast(TeamSide, Toggle, false);
	}
	else
	{
		ActiveQuickTactics.Add(Toggle);
		OnQuickTacticChanged.Broadcast(TeamSide, Toggle, true);
	}
}

bool AKicksTeamManager::IsQuickTacticActive(EKicksQuickTacticToggle Toggle) const
{
	return ActiveQuickTactics.Contains(Toggle);
}

const FKicksTacticalPlanConfig& AKicksTeamManager::GetActivePlanConfig() const
{
	switch (ActivePlan)
	{
	case EKicksTacticPlan::Defensive:
		return DefensivePlanConfig;
	case EKicksTacticPlan::Attacking:
		return AttackingPlanConfig;
	case EKicksTacticPlan::Balanced:
	default:
		return BalancedPlanConfig;
	}
}

bool AKicksTeamManager::DoesTeamHavePossession(const AKicksBall* MatchBall) const
{
	if (!MatchBall)
	{
		return false;
	}

	const AKicksAthleteCharacter* OwnerAthlete = MatchBall->GetCurrentControllerAthlete();
	if (!OwnerAthlete)
	{
		OwnerAthlete = MatchBall->GetLastTouchAthlete();
	}

	return OwnerAthlete && OwnerAthlete->GetTeamSide() == TeamSide;
}

FVector AKicksTeamManager::ComputeTacticalWorldPosition(int32 SlotIndex, const FVector& BallLocation, bool bTeamHasPossession) const
{
	const FKicksTacticalPlanConfig& Plan = GetActivePlanConfig();
	const TArray<FKicksFormationSlot> Slots = GetFormationSlots(Plan.Formation);

	const int32 ValidSlot = FMath::Clamp(SlotIndex, 0, Slots.Num() - 1);
	const FKicksFormationSlot& Slot = Slots[ValidSlot];

	const float AttackSign = GetAttackSign();
	const float OwnGoalX = -AttackSign * KicksPitchConstants::HalfLengthCm;

	float NormX = Slot.NormalizedAnchor.X;
	float NormY = Slot.NormalizedAnchor.Y;

	// Deslocamento dinâmico do bloco acompanhando a bola no campo
	const float BallNormX = FMath::Clamp((BallLocation.X - OwnGoalX) * AttackSign / KicksPitchConstants::PitchLengthCm, 0.0f, 1.0f);
	const float BallNormY = FMath::Clamp(BallLocation.Y / KicksPitchConstants::HalfWidthCm, -1.0f, 1.0f);

	const float LineOffsetX = (Plan.LineHeight == EKicksDefensiveLineHeight::High)
		? 0.07f
		: (Plan.LineHeight == EKicksDefensiveLineHeight::Low ? -0.07f : 0.0f);

	const float PossessionShiftX = bTeamHasPossession ? 0.11f : -0.08f;
	const float BallInfluenceX = (BallNormX - 0.5f) * 0.28f;

	NormX += LineOffsetX + PossessionShiftX + BallInfluenceX;
	NormY = FMath::Lerp(NormY, NormY + (BallNormY * 0.22f), 0.7f);

	// Modificadores por estilo ofensivo
	if (bTeamHasPossession)
	{
		if (Plan.AttackingStyle == EKicksAttackingStyle::DirectTransition && Slot.Role >= EKicksFieldRole::CAM)
		{
			NormX += 0.08f;
		}
		else if (Plan.AttackingStyle == EKicksAttackingStyle::Possession && Slot.Role <= EKicksFieldRole::CM)
		{
			NormX -= 0.03f;
		}
	}

	// Modificadores dos atalhos rápidos do D-Pad
	if (bTeamHasPossession)
	{
		if (IsQuickTacticActive(EKicksQuickTacticToggle::AttackingFullbacks)
			&& (Slot.Role == EKicksFieldRole::LB || Slot.Role == EKicksFieldRole::RB))
		{
			NormX += 0.16f;
		}
		if (IsQuickTacticActive(EKicksQuickTacticToggle::HugSideline)
			&& (Slot.Role == EKicksFieldRole::LW || Slot.Role == EKicksFieldRole::RW || Slot.Role == EKicksFieldRole::LB || Slot.Role == EKicksFieldRole::RB))
		{
			NormY = FMath::Sign(NormY) * FMath::Min(0.95f, FMath::Abs(NormY) + 0.14f);
		}
		if (IsQuickTacticActive(EKicksQuickTacticToggle::BoxInfiltration)
			&& (Slot.Role == EKicksFieldRole::CM || Slot.Role == EKicksFieldRole::CAM))
		{
			NormX += 0.14f;
		}
		if (IsQuickTacticActive(EKicksQuickTacticToggle::ExtraStriker)
			&& Slot.Role == EKicksFieldRole::CB && ValidSlot == 1)
		{
			NormX = FMath::Max(NormX, 0.76f);
			NormY = 0.08f;
		}
	}
	else
	{
		if (IsQuickTacticActive(EKicksQuickTacticToggle::OffsideTrap)
			&& (Slot.Role == EKicksFieldRole::CB || Slot.Role == EKicksFieldRole::LB || Slot.Role == EKicksFieldRole::RB))
		{
			NormX += 0.14f;
		}
		if (IsQuickTacticActive(EKicksQuickTacticToggle::DropBack))
		{
			NormX -= 0.12f;
		}
		if (IsQuickTacticActive(EKicksQuickTacticToggle::CompactBlock))
		{
			NormY *= 0.78f;
		}
	}

	NormX = FMath::Clamp(NormX, 0.04f, 0.94f);
	NormY = FMath::Clamp(NormY, -0.94f, 0.94f);

	const float WorldX = OwnGoalX + (AttackSign * NormX * KicksPitchConstants::PitchLengthCm);
	const float WorldY = NormY * KicksPitchConstants::HalfWidthCm;
	return FVector(WorldX, WorldY, 0.0f);
}

AKicksAthleteCharacter* AKicksTeamManager::FindClosestOutfieldAthleteToPoint(const FVector& WorldPoint, const AKicksAthleteCharacter* ExcludeAthlete) const
{
	AKicksAthleteCharacter* BestAthlete = nullptr;
	float BestDistSq = TNumericLimits<float>::Max();

	for (AKicksAthleteCharacter* Candidate : Roster)
	{
		if (!Candidate || Candidate == ExcludeAthlete || Candidate->IsGoalkeeper() || Candidate->IsSentOff())
		{
			continue;
		}

		const float DistSq = FVector::DistSquared2D(Candidate->GetActorLocation(), WorldPoint);
		if (DistSq < BestDistSq)
		{
			BestDistSq = DistSq;
			BestAthlete = Candidate;
		}
	}

	return BestAthlete;
}

AKicksAthleteCharacter* AKicksTeamManager::FindDirectionalSwitchCandidate(const AKicksAthleteCharacter* CurrentAthlete, const FVector2D& WorldStickDir) const
{
	if (!CurrentAthlete || WorldStickDir.IsNearlyZero(0.2f))
	{
		return nullptr;
	}

	const FVector StickDir = FVector(WorldStickDir.X, WorldStickDir.Y, 0.0f).GetSafeNormal();
	const FVector Origin = CurrentAthlete->GetActorLocation();

	AKicksAthleteCharacter* BestCandidate = nullptr;
	float BestScore = TNumericLimits<float>::Max();

	for (AKicksAthleteCharacter* Candidate : Roster)
	{
		if (!Candidate || Candidate == CurrentAthlete || Candidate->IsGoalkeeper() || Candidate->IsSentOff())
		{
			continue;
		}

		const FVector ToCandidate(Candidate->GetActorLocation().X - Origin.X, Candidate->GetActorLocation().Y - Origin.Y, 0.0f);
		const float Dist = ToCandidate.Size();
		if (Dist < 50.0f)
		{
			continue;
		}

		const float Alignment = FVector::DotProduct(StickDir, ToCandidate / Dist);
		if (Alignment < 0.35f)
		{
			continue;
		}

		const float Score = ((1.0f - Alignment) * 3200.0f) + Dist;
		if (Score < BestScore)
		{
			BestScore = Score;
			BestCandidate = Candidate;
		}
	}

	return BestCandidate;
}

AKicksAthleteCharacter* AKicksTeamManager::FindTeammateInLookCone(const AKicksAthleteCharacter* Carrier, const FVector& LookDir) const
{
	if (!Carrier)
	{
		return nullptr;
	}

	const FVector SafeLook = LookDir.IsNearlyZero()
		? Carrier->GetActorForwardVector().GetSafeNormal2D()
		: LookDir.GetSafeNormal2D();

	const FVector Origin = Carrier->GetActorLocation();
	const float CosHalfCone = FMath::Cos(FMath::DegreesToRadians(28.0f));

	AKicksAthleteCharacter* BestTeammate = nullptr;
	float BestScore = TNumericLimits<float>::Max();

	for (AKicksAthleteCharacter* Candidate : Roster)
	{
		if (!Candidate || Candidate == Carrier || Candidate->IsGoalkeeper() || Candidate->IsSentOff())
		{
			continue;
		}

		const FVector ToCandidate(Candidate->GetActorLocation().X - Origin.X, Candidate->GetActorLocation().Y - Origin.Y, 0.0f);
		const float Dist = ToCandidate.Size();
		if (Dist < 150.0f || Dist > 4500.0f)
		{
			continue;
		}

		const float Alignment = FVector::DotProduct(SafeLook, ToCandidate / Dist);
		if (Alignment < CosHalfCone)
		{
			continue;
		}

		const float Score = ((1.0f - Alignment) * 3500.0f) + (Dist * 0.35f);
		if (Score < BestScore)
		{
			BestScore = Score;
			BestTeammate = Candidate;
		}
	}

	return BestTeammate;
}

AKicksAthleteCharacter* AKicksTeamManager::GetHumanControlledAthlete() const
{
	for (AKicksAthleteCharacter* Member : Roster)
	{
		if (Member && Member->IsHumanControlled())
		{
			return Member;
		}
	}
	return nullptr;
}

TArray<AKicksAthleteCharacter*> AKicksTeamManager::GetRoster() const
{
	TArray<AKicksAthleteCharacter*> Result;
	Result.Reserve(Roster.Num());
	for (AKicksAthleteCharacter* Member : Roster)
	{
		if (Member)
		{
			Result.Add(Member);
		}
	}
	return Result;
}

FKicksFormationSlot AKicksTeamManager::MakeSlot(EKicksFieldRole Role, float NormX, float NormY)
{
	FKicksFormationSlot Slot;
	Slot.Role = Role;
	Slot.NormalizedAnchor = FVector2D(NormX, NormY);
	return Slot;
}

float AKicksTeamManager::GetAttackSign() const
{
	return (TeamSide == EKicksTeamSide::Away) ? -1.0f : 1.0f;
}

TArray<FKicksFormationSlot> AKicksTeamManager::GetFormationSlots(EKicksFormationType Formation)
{
	TArray<FKicksFormationSlot> Slots;
	Slots.Reserve(11);
	Slots.Add(MakeSlot(EKicksFieldRole::GK, 0.04f, 0.0f));

	switch (Formation)
	{
	case EKicksFormationType::F_442:
		Slots.Add(MakeSlot(EKicksFieldRole::LB,  0.24f, -0.72f));
		Slots.Add(MakeSlot(EKicksFieldRole::CB,  0.20f, -0.24f));
		Slots.Add(MakeSlot(EKicksFieldRole::CB,  0.20f,  0.24f));
		Slots.Add(MakeSlot(EKicksFieldRole::RB,  0.24f,  0.72f));
		Slots.Add(MakeSlot(EKicksFieldRole::LW,  0.50f, -0.74f));
		Slots.Add(MakeSlot(EKicksFieldRole::CM,  0.46f, -0.24f));
		Slots.Add(MakeSlot(EKicksFieldRole::CM,  0.46f,  0.24f));
		Slots.Add(MakeSlot(EKicksFieldRole::RW,  0.50f,  0.74f));
		Slots.Add(MakeSlot(EKicksFieldRole::ST,  0.74f, -0.22f));
		Slots.Add(MakeSlot(EKicksFieldRole::ST,  0.74f,  0.22f));
		break;

	case EKicksFormationType::F_4231:
		Slots.Add(MakeSlot(EKicksFieldRole::LB,  0.24f, -0.72f));
		Slots.Add(MakeSlot(EKicksFieldRole::CB,  0.20f, -0.24f));
		Slots.Add(MakeSlot(EKicksFieldRole::CB,  0.20f,  0.24f));
		Slots.Add(MakeSlot(EKicksFieldRole::RB,  0.24f,  0.72f));
		Slots.Add(MakeSlot(EKicksFieldRole::CDM, 0.38f, -0.24f));
		Slots.Add(MakeSlot(EKicksFieldRole::CDM, 0.38f,  0.24f));
		Slots.Add(MakeSlot(EKicksFieldRole::LW,  0.58f, -0.68f));
		Slots.Add(MakeSlot(EKicksFieldRole::CAM, 0.58f,  0.00f));
		Slots.Add(MakeSlot(EKicksFieldRole::RW,  0.58f,  0.68f));
		Slots.Add(MakeSlot(EKicksFieldRole::ST,  0.76f,  0.00f));
		break;

	case EKicksFormationType::F_41212:
		Slots.Add(MakeSlot(EKicksFieldRole::LB,  0.24f, -0.72f));
		Slots.Add(MakeSlot(EKicksFieldRole::CB,  0.20f, -0.24f));
		Slots.Add(MakeSlot(EKicksFieldRole::CB,  0.20f,  0.24f));
		Slots.Add(MakeSlot(EKicksFieldRole::RB,  0.24f,  0.72f));
		Slots.Add(MakeSlot(EKicksFieldRole::CDM, 0.36f,  0.00f));
		Slots.Add(MakeSlot(EKicksFieldRole::CM,  0.48f, -0.38f));
		Slots.Add(MakeSlot(EKicksFieldRole::CM,  0.48f,  0.38f));
		Slots.Add(MakeSlot(EKicksFieldRole::CAM, 0.60f,  0.00f));
		Slots.Add(MakeSlot(EKicksFieldRole::ST,  0.75f, -0.22f));
		Slots.Add(MakeSlot(EKicksFieldRole::ST,  0.75f,  0.22f));
		break;

	case EKicksFormationType::F_352:
		Slots.Add(MakeSlot(EKicksFieldRole::CB,  0.20f, -0.45f));
		Slots.Add(MakeSlot(EKicksFieldRole::CB,  0.19f,  0.00f));
		Slots.Add(MakeSlot(EKicksFieldRole::CB,  0.20f,  0.45f));
		Slots.Add(MakeSlot(EKicksFieldRole::CDM, 0.39f, -0.20f));
		Slots.Add(MakeSlot(EKicksFieldRole::CDM, 0.39f,  0.20f));
		Slots.Add(MakeSlot(EKicksFieldRole::LW,  0.50f, -0.78f));
		Slots.Add(MakeSlot(EKicksFieldRole::CAM, 0.56f,  0.00f));
		Slots.Add(MakeSlot(EKicksFieldRole::RW,  0.50f,  0.78f));
		Slots.Add(MakeSlot(EKicksFieldRole::ST,  0.75f, -0.22f));
		Slots.Add(MakeSlot(EKicksFieldRole::ST,  0.75f,  0.22f));
		break;

	case EKicksFormationType::F_343:
		Slots.Add(MakeSlot(EKicksFieldRole::CB,  0.21f, -0.45f));
		Slots.Add(MakeSlot(EKicksFieldRole::CB,  0.20f,  0.00f));
		Slots.Add(MakeSlot(EKicksFieldRole::CB,  0.21f,  0.45f));
		Slots.Add(MakeSlot(EKicksFieldRole::LB,  0.46f, -0.74f));
		Slots.Add(MakeSlot(EKicksFieldRole::CM,  0.45f, -0.22f));
		Slots.Add(MakeSlot(EKicksFieldRole::CM,  0.45f,  0.22f));
		Slots.Add(MakeSlot(EKicksFieldRole::RB,  0.46f,  0.74f));
		Slots.Add(MakeSlot(EKicksFieldRole::LW,  0.70f, -0.64f));
		Slots.Add(MakeSlot(EKicksFieldRole::ST,  0.76f,  0.00f));
		Slots.Add(MakeSlot(EKicksFieldRole::RW,  0.70f,  0.64f));
		break;

	case EKicksFormationType::F_532:
		Slots.Add(MakeSlot(EKicksFieldRole::LB,  0.25f, -0.76f));
		Slots.Add(MakeSlot(EKicksFieldRole::CB,  0.19f, -0.38f));
		Slots.Add(MakeSlot(EKicksFieldRole::CB,  0.18f,  0.00f));
		Slots.Add(MakeSlot(EKicksFieldRole::CB,  0.19f,  0.38f));
		Slots.Add(MakeSlot(EKicksFieldRole::RB,  0.25f,  0.76f));
		Slots.Add(MakeSlot(EKicksFieldRole::CM,  0.44f, -0.34f));
		Slots.Add(MakeSlot(EKicksFieldRole::CDM, 0.40f,  0.00f));
		Slots.Add(MakeSlot(EKicksFieldRole::CM,  0.44f,  0.34f));
		Slots.Add(MakeSlot(EKicksFieldRole::ST,  0.72f, -0.22f));
		Slots.Add(MakeSlot(EKicksFieldRole::ST,  0.72f,  0.22f));
		break;

	case EKicksFormationType::F_4141:
		Slots.Add(MakeSlot(EKicksFieldRole::LB,  0.24f, -0.72f));
		Slots.Add(MakeSlot(EKicksFieldRole::CB,  0.20f, -0.24f));
		Slots.Add(MakeSlot(EKicksFieldRole::CB,  0.20f,  0.24f));
		Slots.Add(MakeSlot(EKicksFieldRole::RB,  0.24f,  0.72f));
		Slots.Add(MakeSlot(EKicksFieldRole::CDM, 0.36f,  0.00f));
		Slots.Add(MakeSlot(EKicksFieldRole::LW,  0.54f, -0.72f));
		Slots.Add(MakeSlot(EKicksFieldRole::CM,  0.52f, -0.24f));
		Slots.Add(MakeSlot(EKicksFieldRole::CM,  0.52f,  0.24f));
		Slots.Add(MakeSlot(EKicksFieldRole::RW,  0.54f,  0.72f));
		Slots.Add(MakeSlot(EKicksFieldRole::ST,  0.75f,  0.00f));
		break;

	case EKicksFormationType::F_433:
	default:
		Slots.Add(MakeSlot(EKicksFieldRole::LB,  0.25f, -0.72f));
		Slots.Add(MakeSlot(EKicksFieldRole::CB,  0.20f, -0.24f));
		Slots.Add(MakeSlot(EKicksFieldRole::CB,  0.20f,  0.24f));
		Slots.Add(MakeSlot(EKicksFieldRole::RB,  0.25f,  0.72f));
		Slots.Add(MakeSlot(EKicksFieldRole::CDM, 0.39f,  0.00f));
		Slots.Add(MakeSlot(EKicksFieldRole::CM,  0.49f, -0.36f));
		Slots.Add(MakeSlot(EKicksFieldRole::CM,  0.49f,  0.36f));
		Slots.Add(MakeSlot(EKicksFieldRole::LW,  0.70f, -0.66f));
		Slots.Add(MakeSlot(EKicksFieldRole::ST,  0.76f,  0.00f));
		Slots.Add(MakeSlot(EKicksFieldRole::RW,  0.70f,  0.66f));
		break;
	}

	return Slots;
}

void AKicksTeamManager::InitializeDefaultBench(int32 SeedOffset)
{
	if (!HasAuthority() || !BenchRoster.IsEmpty())
	{
		return;
	}

	static const EKicksFieldRole BenchRoles[7] = {
		EKicksFieldRole::GK,
		EKicksFieldRole::CB,
		EKicksFieldRole::LB,
		EKicksFieldRole::CDM,
		EKicksFieldRole::CM,
		EKicksFieldRole::LW,
		EKicksFieldRole::ST
	};

	for (int32 Idx = 0; Idx < 7; ++Idx)
	{
		FKicksProceduralAthleteRecord Reserve = UKicksAthleteGenerator::GenerateLocalPreviewAthlete(BenchRoles[Idx], SeedOffset + Idx + 1);
		BenchRoster.Add(Reserve);
	}
}

bool AKicksTeamManager::QueueSubstitution(int32 OutFormationSlotIndex, int32 BenchIndex)
{
	if (!HasAuthority() || !BenchRoster.IsValidIndex(BenchIndex))
	{
		return false;
	}

	AKicksAthleteCharacter* OutAthlete = nullptr;
	for (AKicksAthleteCharacter* Candidate : Roster)
	{
		if (Candidate && Candidate->GetFormationSlotIndex() == OutFormationSlotIndex && !Candidate->IsSentOff())
		{
			OutAthlete = Candidate;
			break;
		}
	}

	if (!OutAthlete)
	{
		return false;
	}

	for (const FKicksPendingSubstitution& Existing : PendingSubstitutions)
	{
		if (Existing.OutFormationSlotIndex == OutFormationSlotIndex || Existing.BenchIndex == BenchIndex)
		{
			return false;
		}
	}

	FKicksPendingSubstitution NewSub;
	NewSub.OutFormationSlotIndex = OutFormationSlotIndex;
	NewSub.BenchIndex = BenchIndex;
	PendingSubstitutions.Add(NewSub);
	return true;
}

int32 AKicksTeamManager::ApplyQueuedSubstitutions(AKicksPlayerState* TeamPlayerState)
{
	if (!HasAuthority() || !TeamPlayerState || PendingSubstitutions.IsEmpty())
	{
		return 0;
	}

	int32 AppliedCount = 0;
	TArray<int32> UsedBenchIndices;
	TArray<FKicksPendingSubstitution> RemainingSubs;

	for (const FKicksPendingSubstitution& Sub : PendingSubstitutions)
	{
		if (!BenchRoster.IsValidIndex(Sub.BenchIndex))
		{
			continue;
		}

		AKicksAthleteCharacter* OutAthlete = nullptr;
		for (AKicksAthleteCharacter* Candidate : Roster)
		{
			if (Candidate && Candidate->GetFormationSlotIndex() == Sub.OutFormationSlotIndex && !Candidate->IsSentOff())
			{
				OutAthlete = Candidate;
				break;
			}
		}

		if (!OutAthlete)
		{
			continue;
		}

		if (!TeamPlayerState->ConsumeSubstitution())
		{
			RemainingSubs.Add(Sub);
			continue;
		}

		const FKicksProceduralAthleteRecord& IncomingProfile = BenchRoster[Sub.BenchIndex];
		OutAthlete->ApplyProceduralProfile(IncomingProfile);
		UsedBenchIndices.Add(Sub.BenchIndex);
		++AppliedCount;

		OnSubstitutionExecuted.Broadcast(TeamSide, Sub.OutFormationSlotIndex, IncomingProfile.FullName);
	}

	PendingSubstitutions = MoveTemp(RemainingSubs);

	// Remove reservas utilizados em ordem decrescente de índice e ajusta pendentes restantes
	UsedBenchIndices.Sort([](int32 A, int32 B) { return A > B; });
	for (const int32 RemovedIdx : UsedBenchIndices)
	{
		if (BenchRoster.IsValidIndex(RemovedIdx))
		{
			BenchRoster.RemoveAt(RemovedIdx);
			for (FKicksPendingSubstitution& RemSub : PendingSubstitutions)
			{
				if (RemSub.BenchIndex > RemovedIdx)
				{
					--RemSub.BenchIndex;
				}
			}
		}
	}

	return AppliedCount;
}
