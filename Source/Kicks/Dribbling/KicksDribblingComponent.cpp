#include "Dribbling/KicksDribblingComponent.h"
#include "Ball/KicksBall.h"
#include "Ball/KicksBallControlComponent.h"
#include "Characters/KicksAthleteCharacter.h"
#include "Characters/KicksAttributeComponent.h"
#include "Core/KicksGameState.h"
#include "Engine/World.h"
#include "Movement/KicksStaminaComponent.h"

UKicksDribblingComponent::UKicksDribblingComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	SetIsReplicatedByDefault(true);
}

void UKicksDribblingComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (SkillCooldownRemaining > 0.0f)
	{
		SkillCooldownRemaining = FMath::Max(0.0f, SkillCooldownRemaining - DeltaTime);
		if (SkillCooldownRemaining <= 0.0f)
		{
			ActiveSkillMove = EKicksSkillMoveType::None;
		}
	}

	if (SkillCancelableRemaining > 0.0f)
	{
		SkillCancelableRemaining = FMath::Max(0.0f, SkillCancelableRemaining - DeltaTime);
	}

	if (ComboTimerRemaining > 0.0f)
	{
		ComboTimerRemaining = FMath::Max(0.0f, ComboTimerRemaining - DeltaTime);
		if (ComboTimerRemaining <= 0.0f)
		{
			PreviousStickDir = ELocalStickDir::None;
		}
	}
}

void UKicksDribblingComponent::ResetStickNeutral()
{
	bStickWasActive = false;
}

void UKicksDribblingComponent::ProcessSkillStickInput(const FVector2D& WorldStickAxis, bool bL1Held, bool bSprintHeld)
{
	const AKicksAthleteCharacter* Athlete = Cast<AKicksAthleteCharacter>(GetOwner());
	if (!Athlete || !Athlete->HasBallControl())
	{
		return;
	}

	if (WorldStickAxis.Size() < StickFlickDeadzone)
	{
		bStickWasActive = false;
		return;
	}

	// Evita disparos repetidos enquanto o jogador apenas segura o analógico na mesma direção
	if (bStickWasActive)
	{
		return;
	}
	bStickWasActive = true;

	float SideSign = 1.0f;
	const ELocalStickDir CurrentDir = ClassifyLocalStickDir(Athlete, WorldStickAxis, SideSign);
	if (CurrentDir == ELocalStickDir::None)
	{
		return;
	}

	EKicksSkillMoveType ChosenMove = EKicksSkillMoveType::None;

	// 1. Combinações com modificadores (L1/LB e Sprint R2/RT)
	if (bL1Held)
	{
		if (CurrentDir == ELocalStickDir::Back)
		{
			ChosenMove = EKicksSkillMoveType::DragBack;
		}
		else if (CurrentDir == ELocalStickDir::Left || CurrentDir == ELocalStickDir::Right)
		{
			ChosenMove = CanPerformSkillMove(EKicksSkillMoveType::LaCroqueta)
				? EKicksSkillMoveType::LaCroqueta
				: EKicksSkillMoveType::BallRoll;
		}
	}
	else if (bSprintHeld && CurrentDir == ELocalStickDir::Front)
	{
		ChosenMove = EKicksSkillMoveType::KnockOn;
	}

	// 2. Sequências de dois toques no RS (dentro da janela ComboStepWindowSeconds)
	if (ChosenMove == EKicksSkillMoveType::None && ComboTimerRemaining > 0.0f && PreviousStickDir != ELocalStickDir::None)
	{
		if (PreviousStickDir == ELocalStickDir::Front && CurrentDir == ELocalStickDir::Back)
		{
			ChosenMove = CanPerformSkillMove(EKicksSkillMoveType::HeelToHeel)
				? EKicksSkillMoveType::HeelToHeel
				: EKicksSkillMoveType::DragBack;
		}
		else if (PreviousStickDir == ELocalStickDir::Front
			&& (CurrentDir == ELocalStickDir::Left || CurrentDir == ELocalStickDir::Right))
		{
			ChosenMove = CanPerformSkillMove(EKicksSkillMoveType::McGeadySpin)
				? EKicksSkillMoveType::McGeadySpin
				: (CanPerformSkillMove(EKicksSkillMoveType::Stepover) ? EKicksSkillMoveType::Stepover : EKicksSkillMoveType::BodyFeint);
		}
		else if (PreviousStickDir == ELocalStickDir::Back
			&& (CurrentDir == ELocalStickDir::Left || CurrentDir == ELocalStickDir::Right))
		{
			ChosenMove = CanPerformSkillMove(EKicksSkillMoveType::Roulette)
				? EKicksSkillMoveType::Roulette
				: EKicksSkillMoveType::BallRoll;
		}
		else if ((PreviousStickDir == ELocalStickDir::Left || PreviousStickDir == ELocalStickDir::Right)
			&& CurrentDir == ELocalStickDir::Back)
		{
			ChosenMove = CanPerformSkillMove(EKicksSkillMoveType::Elastico)
				? EKicksSkillMoveType::Elastico
				: EKicksSkillMoveType::BodyFeint;
		}
		else if ((PreviousStickDir == ELocalStickDir::Left || PreviousStickDir == ELocalStickDir::Right)
			&& CurrentDir == ELocalStickDir::Front)
		{
			ChosenMove = CanPerformSkillMove(EKicksSkillMoveType::Stepover)
				? EKicksSkillMoveType::Stepover
				: EKicksSkillMoveType::BodyFeint;
		}
		else if (PreviousStickDir == ELocalStickDir::Front && CurrentDir == ELocalStickDir::Front)
		{
			ChosenMove = CanPerformSkillMove(EKicksSkillMoveType::FlickUp)
				? EKicksSkillMoveType::FlickUp
				: EKicksSkillMoveType::KnockOn;
		}

		if (ChosenMove != EKicksSkillMoveType::None)
		{
			PreviousStickDir = ELocalStickDir::None;
			ComboTimerRemaining = 0.0f;
			ExecuteSkillMove(ChosenMove, SideSign);
			return;
		}
	}

	// 3. Toque simples imediato ou abertura de sequência
	PreviousStickDir = CurrentDir;
	PreviousStickSideSign = SideSign;
	ComboTimerRemaining = ComboStepWindowSeconds;

	if (CurrentDir == ELocalStickDir::FrontDiagonal)
	{
		ChosenMove = EKicksSkillMoveType::BodyFeint;
	}
	else if (CurrentDir == ELocalStickDir::Left || CurrentDir == ELocalStickDir::Right)
	{
		ChosenMove = EKicksSkillMoveType::BallRoll;
	}
	else if (CurrentDir == ELocalStickDir::Back)
	{
		ChosenMove = EKicksSkillMoveType::DragBack;
	}

	if (ChosenMove != EKicksSkillMoveType::None)
	{
		ExecuteSkillMove(ChosenMove, SideSign);
	}
}

void UKicksDribblingComponent::TriggerFlickUp()
{
	if (CanPerformSkillMove(EKicksSkillMoveType::FlickUp))
	{
		ExecuteSkillMove(EKicksSkillMoveType::FlickUp, 1.0f);
	}
}

void UKicksDribblingComponent::TriggerFakeShotStop()
{
	if (CanPerformSkillMove(EKicksSkillMoveType::FakeShotStop))
	{
		ExecuteSkillMove(EKicksSkillMoveType::FakeShotStop, 1.0f);
	}
}

void UKicksDribblingComponent::CancelSkillMove()
{
	if (ActiveSkillMove == EKicksSkillMoveType::None || SkillCancelableRemaining <= 0.0f)
	{
		return;
	}

	ActiveSkillMove = EKicksSkillMoveType::None;
	SkillCooldownRemaining = 0.05f;
	SkillCancelableRemaining = 0.0f;
}

bool UKicksDribblingComponent::CanPerformSkillMove(EKicksSkillMoveType SkillType) const
{
	if (SkillType == EKicksSkillMoveType::None)
	{
		return false;
	}

	const AKicksAthleteCharacter* Athlete = Cast<AKicksAthleteCharacter>(GetOwner());
	if (!Athlete)
	{
		return false;
	}

	const UKicksAttributeComponent* AttrComp = Athlete->GetAttributeComponent();
	const int32 DribblingOVR = AttrComp ? AttrComp->GetDribblingOverall() : 70;

	switch (SkillType)
	{
	// Básicos (liberados para todos os atletas)
	case EKicksSkillMoveType::BallRoll:
	case EKicksSkillMoveType::BodyFeint:
	case EKicksSkillMoveType::DragBack:
	case EKicksSkillMoveType::KnockOn:
		return true;

	// Intermediários (DRI >= 75)
	case EKicksSkillMoveType::Stepover:
	case EKicksSkillMoveType::HeelToHeel:
	case EKicksSkillMoveType::Roulette:
	case EKicksSkillMoveType::LaCroqueta:
	case EKicksSkillMoveType::FakeShotStop:
		return DribblingOVR >= IntermediateDribblingThreshold;

	// Avançados (DRI >= 85)
	case EKicksSkillMoveType::Elastico:
	case EKicksSkillMoveType::McGeadySpin:
	case EKicksSkillMoveType::FlickUp:
		return DribblingOVR >= AdvancedDribblingThreshold;

	default:
		return false;
	}
}

void UKicksDribblingComponent::ExecuteSkillMove(EKicksSkillMoveType SkillType, float SideSign)
{
	AKicksAthleteCharacter* Athlete = Cast<AKicksAthleteCharacter>(GetOwner());
	if (!Athlete || !Athlete->HasAuthority() || !Athlete->HasBallControl())
	{
		return;
	}

	if (SkillCooldownRemaining > 0.0f || !CanPerformSkillMove(SkillType))
	{
		return;
	}

	AKicksBall* MatchBall = ResolveMatchBall();
	if (!MatchBall)
	{
		return;
	}

	const UWorld* World = GetWorld();
	const double NowSec = World ? World->GetTimeSeconds() : 0.0;

	// Limpa histórico fora da janela anti-spam e avalia penalidade progressiva
	RecentSkillTimestamps.RemoveAll([NowSec, this](double Timestamp)
	{
		return (NowSec - Timestamp) > static_cast<double>(AntiSpamWindowSeconds);
	});
	RecentSkillTimestamps.Add(NowSec);

	const int32 StackCount = RecentSkillTimestamps.Num();
	const bool bSpamPenalized = StackCount >= AntiSpamThresholdCount;
	const float ExtraStacks = bSpamPenalized ? static_cast<float>(StackCount - AntiSpamThresholdCount + 1) : 0.0f;
	const float SpamLossMult = 1.0f + (ExtraStacks * AntiSpamControlPenaltyPerStack);

	// Custo de stamina por finta (anti-spam natural)
	if (UKicksStaminaComponent* StaminaComp = Athlete->GetStaminaComponent())
	{
		StaminaComp->ConsumeBurstStamina(SkillStaminaInstantCost * SpamLossMult, SkillStaminaFatigueCost * SpamLossMult);
	}

	const FVector Forward = Athlete->GetActorForwardVector().GetSafeNormal2D();
	const FVector Right = Athlete->GetActorRightVector().GetSafeNormal2D() * SideSign;

	FVector ImpulseDir = Forward;
	float HorizontalSpeed = 520.0f;
	float LiftZ = 0.0f;
	float LockoutSec = 0.16f;

	switch (SkillType)
	{
	case EKicksSkillMoveType::BallRoll:
		ImpulseDir = (Right * 0.85f + Forward * 0.35f).GetSafeNormal();
		HorizontalSpeed = 420.0f;
		LockoutSec = 0.14f;
		break;

	case EKicksSkillMoveType::BodyFeint:
		ImpulseDir = (Forward * 0.72f + Right * 0.68f).GetSafeNormal();
		HorizontalSpeed = 610.0f;
		LockoutSec = 0.16f;
		break;

	case EKicksSkillMoveType::DragBack:
		ImpulseDir = (-Forward * 0.85f + Right * 0.25f).GetSafeNormal();
		HorizontalSpeed = 480.0f;
		LockoutSec = 0.16f;
		break;

	case EKicksSkillMoveType::KnockOn:
		ImpulseDir = Forward;
		HorizontalSpeed = 1050.0f;
		LockoutSec = 0.22f;
		break;

	case EKicksSkillMoveType::Stepover:
		ImpulseDir = (Forward * 0.78f + Right * 0.62f).GetSafeNormal();
		HorizontalSpeed = 690.0f;
		LockoutSec = 0.18f;
		break;

	case EKicksSkillMoveType::HeelToHeel:
		ImpulseDir = Forward;
		HorizontalSpeed = 880.0f;
		LockoutSec = 0.18f;
		break;

	case EKicksSkillMoveType::Roulette:
		ImpulseDir = (Forward * 0.65f + Right * 0.75f).GetSafeNormal();
		HorizontalSpeed = 590.0f;
		LockoutSec = 0.20f;
		break;

	case EKicksSkillMoveType::LaCroqueta:
		ImpulseDir = (Right * 0.90f + Forward * 0.44f).GetSafeNormal();
		HorizontalSpeed = 620.0f;
		LockoutSec = 0.15f;
		break;

	case EKicksSkillMoveType::FakeShotStop:
		ImpulseDir = (Right * 0.70f + Forward * 0.20f).GetSafeNormal();
		HorizontalSpeed = 300.0f;
		LockoutSec = 0.12f;
		break;

	case EKicksSkillMoveType::Elastico:
		ImpulseDir = (Forward * 0.68f - Right * 0.73f).GetSafeNormal();
		HorizontalSpeed = 720.0f;
		LockoutSec = 0.18f;
		break;

	case EKicksSkillMoveType::McGeadySpin:
		ImpulseDir = Right;
		HorizontalSpeed = 760.0f;
		LockoutSec = 0.19f;
		break;

	case EKicksSkillMoveType::FlickUp:
		ImpulseDir = Forward;
		HorizontalSpeed = 360.0f;
		LiftZ = 520.0f;
		LockoutSec = 0.24f;
		break;

	default:
		break;
	}

	// Em caso de spam, a bola escapa mais longe do pé abrindo espaço para o defensor manual
	const FVector LaunchVelocity = (ImpulseDir * HorizontalSpeed * SpamLossMult) + FVector(0.0f, 0.0f, LiftZ);

	if (UKicksBallControlComponent* BallControl = Athlete->GetBallControlComponent())
	{
		BallControl->ReleaseBallControl();
	}

	MatchBall->ApplyKickImpulse(LaunchVelocity, FVector::ZeroVector, Athlete, LockoutSec, true);

	ActiveSkillMove = SkillType;
	SkillCooldownRemaining = SkillCooldownSeconds;
	SkillCancelableRemaining = SkillCancelableWindowSeconds;

	Multicast_OnSkillMoveExecuted(SkillType, bSpamPenalized);
}

void UKicksDribblingComponent::Multicast_OnSkillMoveExecuted_Implementation(EKicksSkillMoveType SkillMove, bool bSpamPenalized)
{
	OnSkillMoveExecuted.Broadcast(SkillMove, bSpamPenalized);
}

AKicksBall* UKicksDribblingComponent::ResolveMatchBall() const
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

UKicksDribblingComponent::ELocalStickDir UKicksDribblingComponent::ClassifyLocalStickDir(
	const AKicksAthleteCharacter* Athlete,
	const FVector2D& WorldStickAxis,
	float& OutSideSign) const
{
	const FVector StickWorld = FVector(WorldStickAxis.X, WorldStickAxis.Y, 0.0f).GetSafeNormal();
	if (StickWorld.IsNearlyZero())
	{
		return ELocalStickDir::None;
	}

	const FVector Forward = Athlete->GetActorForwardVector().GetSafeNormal2D();
	const FVector Right = Athlete->GetActorRightVector().GetSafeNormal2D();

	const float ForwardDot = FVector::DotProduct(StickWorld, Forward);
	const float RightDot = FVector::DotProduct(StickWorld, Right);
	OutSideSign = (RightDot >= 0.0f) ? 1.0f : -1.0f;

	if (ForwardDot > 0.25f && FMath::Abs(RightDot) > 0.35f)
	{
		return ELocalStickDir::FrontDiagonal;
	}

	if (FMath::Abs(ForwardDot) >= FMath::Abs(RightDot))
	{
		return (ForwardDot >= 0.0f) ? ELocalStickDir::Front : ELocalStickDir::Back;
	}

	return (RightDot >= 0.0f) ? ELocalStickDir::Right : ELocalStickDir::Left;
}
