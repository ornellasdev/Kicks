#include "Dribbling/KicksDribblingComponent.h"
#include "Ball/KicksBall.h"
#include "Ball/KicksBallControlComponent.h"
#include "Characters/KicksAthleteCharacter.h"
#include "Characters/KicksAttributeComponent.h"
#include "Core/KicksGameState.h"
#include "Engine/World.h"
#include "Movement/KicksMovementComponent.h"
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

	if (EvasionRemaining > 0.0f)
	{
		EvasionRemaining = FMath::Max(0.0f, EvasionRemaining - DeltaTime);
	}

	if (BurstRemaining > 0.0f)
	{
		BurstRemaining = FMath::Max(0.0f, BurstRemaining - DeltaTime);
		AKicksAthleteCharacter* Athlete = Cast<AKicksAthleteCharacter>(GetOwner());
		UKicksMovementComponent* MoveComp = Athlete ? Athlete->GetKicksMovement() : nullptr;
		if (!MoveComp || !Athlete->HasAuthority() || Athlete->IsStaggered())
		{
			BurstRemaining = 0.0f;
		}
		else
		{
			// Mantém a velocidade da finta na direção do passo, desacelerando no fim, sem anular o resto do movimento.
			const float Alpha = BurstDuration > 0.0f ? BurstRemaining / BurstDuration : 0.0f;
			const FVector Dir = BurstVelocity.GetSafeNormal2D();
			const float WantedSpeed = BurstVelocity.Size2D() * FMath::Lerp(0.55f, 1.0f, Alpha);
			const float AlongSpeed = FVector::DotProduct(FVector(MoveComp->Velocity.X, MoveComp->Velocity.Y, 0.0f), Dir);
			if (AlongSpeed < WantedSpeed)
			{
				MoveComp->Velocity += Dir * (WantedSpeed - AlongSpeed);
			}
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
	BurstRemaining = 0.0f;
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
	// O spam custa stamina e tira a "finta" (sem janela de evasão), mas nunca isola a bola do pé.
	const float SpamCostMult = 1.0f + (ExtraStacks * AntiSpamControlPenaltyPerStack);

	// Custo de stamina por finta (anti-spam natural)
	if (UKicksStaminaComponent* StaminaComp = Athlete->GetStaminaComponent())
	{
		StaminaComp->ConsumeBurstStamina(SkillStaminaInstantCost * SpamCostMult, SkillStaminaFatigueCost * SpamCostMult);
	}

	const FKicksSkillMoveProfile Profile = GetSkillMoveProfile(SkillType, Athlete->GetActorForwardVector(), Athlete->GetActorRightVector(), SideSign);
	const UKicksAttributeComponent* AttrComp = Athlete->GetAttributeComponent();
	const float AgilityNorm = AttrComp ? AttrComp->GetNormalizedRunningAgility() : 0.5f;

	if (Profile.bReleasesBall)
	{
		// Arrancada (KnockOn) e chapéu (FlickUp): a bola sai do pé de propósito e o atleta corre atrás.
		const FVector LaunchVelocity = Profile.BallDir * Profile.BallSpeed + FVector(0.0f, 0.0f, Profile.LiftZ);
		if (UKicksBallControlComponent* BallControl = Athlete->GetBallControlComponent())
		{
			BallControl->ReleaseBallControl();
		}
		MatchBall->ApplyKickImpulse(LaunchVelocity, FVector::ZeroVector, Athlete, Profile.BallLockoutSec, true);
	}
	else if (UKicksBallControlComponent* BallControl = Athlete->GetBallControlComponent())
	{
		// Finta com a bola colada: o corpo dá o passo e a bola acompanha, sem perder a posse.
		const float LeadScale = bSpamPenalized ? Profile.LeadScale * 1.15f : Profile.LeadScale;
		BallControl->ApplyDribbleTouch(Profile.BallDir, Profile.DurationSec, LeadScale);
	}

	if (!Profile.BodyDir.IsNearlyZero() && Profile.BodyBurstSpeed > 0.0f)
	{
		const float Burst = Profile.BodyBurstSpeed * FMath::Lerp(0.9f, 1.12f, AgilityNorm) * (bSpamPenalized ? 0.7f : 1.0f);
		if (UKicksMovementComponent* MoveComp = Athlete->GetKicksMovement())
		{
			// Passo explosivo no chão (sem LaunchCharacter, que tiraria o atleta do modo Walking).
			const FVector Step = Profile.BodyDir.GetSafeNormal2D() * Burst;
			MoveComp->Velocity = FVector(Step.X, Step.Y, MoveComp->Velocity.Z);
			BurstVelocity = Step;
			BurstDuration = Profile.DurationSec * 0.6f;
			BurstRemaining = BurstDuration;
		}
	}

	// Janela em que o desarme do adversário erra a bola (a finta "deixou o marcador no chão").
	EvasionRemaining = bSpamPenalized ? 0.0f : Profile.DurationSec + EvasionGraceSeconds;
	ActiveSkillMove = SkillType;
	SkillCooldownRemaining = FMath::Max(SkillCooldownSeconds, Profile.DurationSec) * (bSpamPenalized ? 1.6f : 1.0f);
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

FKicksSkillMoveProfile UKicksDribblingComponent::GetSkillMoveProfile(EKicksSkillMoveType SkillType, const FVector& ActorForward, const FVector& ActorRight, float SideSign)
{
	const FVector Forward = ActorForward.GetSafeNormal2D();
	const FVector Right = ActorRight.GetSafeNormal2D() * (SideSign >= 0.0f ? 1.0f : -1.0f);

	FKicksSkillMoveProfile P;
	P.BallDir = Forward;
	P.BodyDir = Forward;
	switch (SkillType)
	{
	case EKicksSkillMoveType::BallRoll:
		// Puxa a bola de lado com a sola.
		P.BallDir = (Right * 0.9f + Forward * 0.25f).GetSafeNormal();
		P.BodyDir = Right;
		P.BodyBurstSpeed = 420.0f;
		P.DurationSec = 0.32f;
		P.LeadScale = 0.9f;
		break;
	case EKicksSkillMoveType::BodyFeint:
		// Ameaça um lado e sai em diagonal.
		P.BallDir = (Forward * 0.7f + Right * 0.7f).GetSafeNormal();
		P.BodyDir = P.BallDir;
		P.BodyBurstSpeed = 520.0f;
		P.DurationSec = 0.30f;
		P.LeadScale = 1.1f;
		break;
	case EKicksSkillMoveType::DragBack:
		P.BallDir = (-Forward * 0.9f + Right * 0.2f).GetSafeNormal();
		P.BodyDir = -Forward;
		P.BodyBurstSpeed = 300.0f;
		P.DurationSec = 0.34f;
		P.LeadScale = 0.85f;
		break;
	case EKicksSkillMoveType::Stepover:
		P.BallDir = (Forward * 0.75f + Right * 0.65f).GetSafeNormal();
		P.BodyDir = P.BallDir;
		P.BodyBurstSpeed = 560.0f;
		P.DurationSec = 0.38f;
		P.LeadScale = 1.15f;
		break;
	case EKicksSkillMoveType::HeelToHeel:
		P.BallDir = Forward;
		P.BodyDir = Forward;
		P.BodyBurstSpeed = 600.0f;
		P.DurationSec = 0.34f;
		P.LeadScale = 1.3f;
		break;
	case EKicksSkillMoveType::Roulette:
		P.BallDir = (Forward * 0.55f + Right * 0.85f).GetSafeNormal();
		P.BodyDir = P.BallDir;
		P.BodyBurstSpeed = 480.0f;
		P.DurationSec = 0.45f;
		P.LeadScale = 0.95f;
		break;
	case EKicksSkillMoveType::LaCroqueta:
		P.BallDir = (Right * 0.95f + Forward * 0.3f).GetSafeNormal();
		P.BodyDir = P.BallDir;
		P.BodyBurstSpeed = 560.0f;
		P.DurationSec = 0.28f;
		P.LeadScale = 1.0f;
		break;
	case EKicksSkillMoveType::FakeShotStop:
		P.BallDir = (Right * 0.7f + Forward * 0.2f).GetSafeNormal();
		P.BodyDir = Right;
		P.BodyBurstSpeed = 260.0f;
		P.DurationSec = 0.30f;
		P.LeadScale = 0.8f;
		break;
	case EKicksSkillMoveType::Elastico:
		P.BallDir = (Forward * 0.65f - Right * 0.75f).GetSafeNormal();
		P.BodyDir = P.BallDir;
		P.BodyBurstSpeed = 620.0f;
		P.DurationSec = 0.36f;
		P.LeadScale = 1.2f;
		break;
	case EKicksSkillMoveType::McGeadySpin:
		P.BallDir = Right;
		P.BodyDir = Right;
		P.BodyBurstSpeed = 600.0f;
		P.DurationSec = 0.36f;
		P.LeadScale = 1.2f;
		break;
	case EKicksSkillMoveType::KnockOn:
		P.bReleasesBall = true;
		P.BallDir = Forward;
		P.BallSpeed = 980.0f;
		P.BallLockoutSec = 0.12f;
		P.BodyDir = Forward;
		P.BodyBurstSpeed = 650.0f;
		P.DurationSec = 0.30f;
		break;
	case EKicksSkillMoveType::FlickUp:
		P.bReleasesBall = true;
		P.BallDir = Forward;
		P.BallSpeed = 330.0f;
		P.LiftZ = 520.0f;
		P.BallLockoutSec = 0.18f;
		P.BodyDir = Forward;
		P.BodyBurstSpeed = 200.0f;
		P.DurationSec = 0.40f;
		break;
	default:
		P.BodyBurstSpeed = 0.0f;
		break;
	}
	return P;
}
