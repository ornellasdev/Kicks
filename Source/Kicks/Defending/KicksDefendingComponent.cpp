#include "Defending/KicksDefendingComponent.h"
#include "Ball/KicksBall.h"
#include "Ball/KicksBallControlComponent.h"
#include "Dribbling/KicksDribblingComponent.h"
#include "Characters/KicksAthleteCharacter.h"
#include "Characters/KicksAttributeComponent.h"
#include "Core/KicksGameState.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Match/KicksRefereeManager.h"
#include "Movement/KicksMovementComponent.h"
#include "Movement/KicksStaminaComponent.h"
#include "Net/UnrealNetwork.h"

UKicksDefendingComponent::UKicksDefendingComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	SetIsReplicatedByDefault(true);
}

void UKicksDefendingComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(UKicksDefendingComponent, bIsJockeying);
	DOREPLIFETIME(UKicksDefendingComponent, DefendState);
}

void UKicksDefendingComponent::SetJockeying(bool bNewJockeying)
{
	bIsJockeying = bNewJockeying;

	if (const AKicksAthleteCharacter* Athlete = Cast<AKicksAthleteCharacter>(GetOwner()))
	{
		if (UKicksMovementComponent* MoveComp = Athlete->GetKicksMovement())
		{
			MoveComp->SetWantsToJockey(bNewJockeying);
		}
	}
}

void UKicksDefendingComponent::PerformStandingTackle(bool bLunge)
{
	AKicksAthleteCharacter* Athlete = Cast<AKicksAthleteCharacter>(GetOwner());
	if (!Athlete || !Athlete->HasAuthority() || DefendState != EKicksDefendState::Idle || Athlete->HasBallControl())
	{
		return;
	}

	if (UKicksStaminaComponent* StaminaComp = Athlete->GetStaminaComponent())
	{
		StaminaComp->ConsumeBurstStamina(StandTackleStaminaCost, StandTackleFatigueCost);
	}

	FVector TackleDir = ResolveManualTackleDirection(Athlete);
	if (bLunge)
	{
		if (auto* Ball = ResolveMatchBall())
		{
			const FVector ToBall = (Ball->GetActorLocation() - Athlete->GetActorLocation()).GetSafeNormal2D();
			if (!ToBall.IsNearlyZero() && (bIsJockeying || FVector::DotProduct(ToBall, TackleDir) > 0.f))
			{
				TackleDir = ToBall;
			}
		}
	}
	Athlete->SetActorRotation(TackleDir.Rotation());

	const UKicksAttributeComponent* AttrComp = Athlete->GetAttributeComponent();
	const float TackleNorm = AttrComp ? AttrComp->GetNormalizedStandingTackle() : 0.5f;
	const bool bAnticipation = AttrComp && AttrComp->HasPlayStyle(EKicksPlayStyle::Anticipation);

	const float EffectiveReach = bLunge ? FMath::Lerp(150.f, 175.f, TackleNorm) : StandTackleReachCm * FMath::Lerp(0.90f, 1.12f, TackleNorm);
	const bool bWonBall = TryDispossessBall(Athlete, TackleDir, EffectiveReach, 680.0f, bLunge);
	bool bFoul = false;
	if (!bWonBall)
	{
		bFoul = TryDetectFoulOnMissedTackle(Athlete, TackleDir, EKicksTackleType::Standing);
	}
	ResolveTackleContact(Athlete, TackleDir, EKicksTackleType::Standing, bWonBall, bFoul);

	const float Duration = bLunge ? 0.5f : StandTackleRecoverySec;
	float RecoveryTime = Duration;
	if (bWonBall)
	{
		RecoveryTime *= bAnticipation ? 0.32f : 0.45f;
	}

	DefendState = EKicksDefendState::Recovering;
	StateTimerRemaining = RecoveryTime;

	if (UKicksMovementComponent* MoveComp = Athlete->GetKicksMovement())
	{
		MoveComp->SetMovementLocked(true);
	}

	Athlete->Multicast_StartTackle(EKicksTackleType::Standing, Duration, bLunge);
	Multicast_OnTackleExecuted(EKicksTackleType::Standing, bWonBall);
}

void UKicksDefendingComponent::PerformSlidingTackle()
{
	AKicksAthleteCharacter* Athlete = Cast<AKicksAthleteCharacter>(GetOwner());
	if (!Athlete || !Athlete->HasAuthority() || DefendState != EKicksDefendState::Idle || Athlete->HasBallControl())
	{
		return;
	}

	if (UKicksStaminaComponent* StaminaComp = Athlete->GetStaminaComponent())
	{
		StaminaComp->ConsumeBurstStamina(SlideStaminaCost, SlideFatigueCost);
	}

	SlideDirection = ResolveManualTackleDirection(Athlete);
	Athlete->SetActorRotation(SlideDirection.Rotation());
	bSlideWonBall = false;
	bSlideCommittedFoul = false;
	bSlideContactResolved = false;

	DefendState = EKicksDefendState::SlidingTackle;
	StateTimerRemaining = SlideDurationSec;
	Athlete->Multicast_StartTackle(EKicksTackleType::Sliding, SlideDurationSec + SlideRecoverySec);

	if (UKicksMovementComponent* MoveComp = Athlete->GetKicksMovement())
	{
		MoveComp->SetMovementLocked(true);
		MoveComp->Velocity = FVector(SlideDirection.X * SlideSpeedCmPerSec, SlideDirection.Y * SlideSpeedCmPerSec, MoveComp->Velocity.Z);
	}
}

void UKicksDefendingComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	AKicksAthleteCharacter* Athlete = Cast<AKicksAthleteCharacter>(GetOwner());
	if (!Athlete)
	{
		return;
	}

	if (bIsJockeying && DefendState == EKicksDefendState::Idle)
	{
		UpdateJockeyFacing(Athlete, DeltaTime);
	}

	if (!Athlete->HasAuthority())
	{
		return;
	}

	if (DefendState == EKicksDefendState::SlidingTackle)
	{
		if (UKicksMovementComponent* MoveComp = Athlete->GetKicksMovement())
		{
			MoveComp->Velocity = FVector(SlideDirection.X * SlideSpeedCmPerSec, SlideDirection.Y * SlideSpeedCmPerSec, MoveComp->Velocity.Z);
		}

		if (!bSlideWonBall)
		{
			const UKicksAttributeComponent* AttrComp = Athlete->GetAttributeComponent();
			const float SlideNorm = AttrComp ? AttrComp->GetNormalizedSlidingTackle() : 0.5f;
			const float EffectiveReach = SlideTackleReachCm * FMath::Lerp(0.92f, 1.12f, SlideNorm);

			if (TryDispossessBall(Athlete, SlideDirection, EffectiveReach, 980.0f))
			{
				bSlideWonBall = true;
				Multicast_OnTackleExecuted(EKicksTackleType::Sliding, true);
			}
			else if (!bSlideCommittedFoul)
			{
				TryDetectFoulOnMissedTackle(Athlete, SlideDirection, EKicksTackleType::Sliding);
			}
		}
		if (!bSlideContactResolved)
		{
			bSlideContactResolved = ResolveTackleContact(Athlete, SlideDirection, EKicksTackleType::Sliding, bSlideWonBall, bSlideCommittedFoul);
		}

		StateTimerRemaining -= DeltaTime;
		if (StateTimerRemaining <= 0.0f)
		{
			if (!bSlideWonBall)
			{
				Multicast_OnTackleExecuted(EKicksTackleType::Sliding, false);
			}

			DefendState = EKicksDefendState::Recovering;
			StateTimerRemaining = bSlideWonBall ? (SlideRecoverySec * 0.55f) : SlideRecoverySec;
		}
		return;
	}

	if (DefendState == EKicksDefendState::Recovering)
	{
		StateTimerRemaining -= DeltaTime;
		if (StateTimerRemaining <= 0.0f)
		{
			DefendState = EKicksDefendState::Idle;
			StateTimerRemaining = 0.0f;

			if (UKicksMovementComponent* MoveComp = Athlete->GetKicksMovement())
			{
				MoveComp->SetMovementLocked(false);
			}
		}
	}
}

AKicksBall* UKicksDefendingComponent::ResolveMatchBall() const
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

FVector UKicksDefendingComponent::ResolveManualTackleDirection(const AKicksAthleteCharacter* Athlete) const
{
	const FVector MoveIntent = Athlete->GetLastMoveIntentWorld().GetSafeNormal2D();
	if (!MoveIntent.IsNearlyZero())
	{
		return MoveIntent;
	}
	return Athlete->GetActorForwardVector().GetSafeNormal2D();
}

bool UKicksDefendingComponent::TryDispossessBall(
	AKicksAthleteCharacter* Defender,
	const FVector& TackleDir,
	float MaxReachCm,
	float KickImpulseSpeed, bool bClaim)
{
	AKicksBall* MatchBall = ResolveMatchBall();
	if (!Defender || !MatchBall)
	{
		return false;
	}

	const FVector DefenderLoc = Defender->GetActorLocation();
	const FVector BallLoc = MatchBall->GetActorLocation();
	const float Dist2D = FVector::Dist2D(DefenderLoc, BallLoc);
	const float HeightDelta = FMath::Abs(BallLoc.Z - DefenderLoc.Z);

	if (Dist2D > MaxReachCm || HeightDelta > 110.0f)
	{
		return false;
	}

	const FVector ToBallDir = FVector(BallLoc.X - DefenderLoc.X, BallLoc.Y - DefenderLoc.Y, 0.0f).GetSafeNormal();
	const float Alignment = ToBallDir.IsNearlyZero() ? 1.0f : FVector::DotProduct(TackleDir, ToBallDir);
	if (Dist2D > 55.0f && Alignment < TackleConeMinDot)
	{
		return false;
	}

	AKicksAthleteCharacter* PreviousCarrier = MatchBall->GetCurrentControllerAthlete();
	if (AKicksAthleteCharacter* CurrentOwner = PreviousCarrier)
	{
		if (CurrentOwner->IsGoalkeeper() || CurrentOwner->GetTeamSide() == Defender->GetTeamSide())
		{
			return false;
		}
		// Finta em andamento: o desarme só pega se estiver colado e bem de frente para a bola.
		if (const UKicksDribblingComponent* Dribbling = CurrentOwner->GetDribblingComponent())
		{
			if (Dribbling->IsEvadingTackles() && !(Dist2D <= EvadedTackleMaxDistCm && Alignment >= 0.9f))
			{
				return false;
			}
		}
		if (UKicksBallControlComponent* OpponentControl = CurrentOwner->GetBallControlComponent())
		{
			OpponentControl->ReleaseBallControl();
		}
		// Sem isso o portador, ainda colado na bola, a dominava de novo no mesmo quadro e anulava o desarme.
		MatchBall->LockOutDispossessed(CurrentOwner, DispossessedLockoutSec);
	}

	if (bClaim && Defender->GetBallControlComponent()->ClaimTackledBall(MatchBall))
	{
		return true;
	}

	FVector CleanKnockDir = ToBallDir.IsNearlyZero() ? TackleDir : FMath::Lerp(TackleDir, ToBallDir, 0.5f).GetSafeNormal2D();
	if (PreviousCarrier)
	{
		// De frente, o toque mandava a bola direto no corpo do portador, que a dominava de volta:
		// desvia para o lado oposto ao do portador, um pouco para trás do defensor.
		const FVector ToCarrier(PreviousCarrier->GetActorLocation().X - BallLoc.X, PreviousCarrier->GetActorLocation().Y - BallLoc.Y, 0.0f);
		const float CarrierDist = ToCarrier.Size();
		if (CarrierDist < 140.0f && (CarrierDist < 1.0f || FVector::DotProduct(CleanKnockDir, ToCarrier / CarrierDist) > 0.3f))
		{
			FVector Side = FVector::CrossProduct(FVector::UpVector, TackleDir).GetSafeNormal2D();
			const float CarrierSide = FVector::DotProduct(Side, ToCarrier);
			if (FMath::Abs(CarrierSide) > 5.0f ? CarrierSide > 0.0f : FMath::RandBool())
			{
				Side = -Side;
			}
			CleanKnockDir = (Side * 0.9f - TackleDir * 0.3f).GetSafeNormal2D();
		}
	}
	MatchBall->ApplyKickImpulse(CleanKnockDir * KickImpulseSpeed, FVector::ZeroVector, Defender, 0.16f, true);
	return true;
}

bool UKicksDefendingComponent::TryDetectFoulOnMissedTackle(
	AKicksAthleteCharacter* Defender,
	const FVector& TackleDir,
	EKicksTackleType TackleType)
{
	const UWorld* World = GetWorld();
	const AKicksGameState* KicksGS = World ? World->GetGameState<AKicksGameState>() : nullptr;
	AKicksRefereeManager* Referee = KicksGS ? KicksGS->GetRefereeManager() : nullptr;
	if (!World || !Defender || !Referee || Defender->GetTeamSide() == EKicksTeamSide::None)
	{
		return false;
	}

	TArray<AActor*> FoundAthletes;
	UGameplayStatics::GetAllActorsOfClass(World, AKicksAthleteCharacter::StaticClass(), FoundAthletes);

	const FVector DefenderLoc = Defender->GetActorLocation();
	for (AActor* Actor : FoundAthletes)
	{
		AKicksAthleteCharacter* Victim = Cast<AKicksAthleteCharacter>(Actor);
		if (!Victim || Victim == Defender || Victim->IsSentOff() || Victim->GetTeamSide() == Defender->GetTeamSide())
		{
			continue;
		}

		const FVector ToVictimXY(Victim->GetActorLocation().X - DefenderLoc.X, Victim->GetActorLocation().Y - DefenderLoc.Y, 0.0f);
		const float Dist = ToVictimXY.Size();
		if (Dist > FoulContactRadiusCm)
		{
			continue;
		}

		const float Alignment = Dist > 10.0f ? FVector::DotProduct(TackleDir, ToVictimXY / Dist) : 1.0f;
		if (Alignment >= 0.20f)
		{
			if (TackleType == EKicksTackleType::Sliding)
			{
				bSlideCommittedFoul = true;
			}
			Referee->RegisterFoul(Defender, Victim, TackleType, Victim->GetActorLocation());
			return true;
		}
	}
	return false;
}

bool UKicksDefendingComponent::ResolveTackleContact(
	AKicksAthleteCharacter* Defender,
	const FVector& TackleDir,
	EKicksTackleType TackleType,
	bool bWonBall,
	bool bFoul)
{
	const UWorld* World = GetWorld();
	if (!World || !Defender)
	{
		return false;
	}

	const bool bSliding = TackleType == EKicksTackleType::Sliding;
	const float ContactRadius = bSliding ? SlideContactRadiusCm : StandContactRadiusCm;
	const FVector DefenderLoc = Defender->GetActorLocation();

	TArray<AActor*> FoundAthletes;
	UGameplayStatics::GetAllActorsOfClass(World, AKicksAthleteCharacter::StaticClass(), FoundAthletes);
	for (AActor* Actor : FoundAthletes)
	{
		AKicksAthleteCharacter* Victim = Cast<AKicksAthleteCharacter>(Actor);
		if (!Victim || Victim == Defender || Victim->IsSentOff() || Victim->IsHidden()
			|| Victim->GetTeamSide() == Defender->GetTeamSide() || Victim->IsGoalkeeper())
		{
			continue;
		}

		const FVector ToVictim(Victim->GetActorLocation().X - DefenderLoc.X, Victim->GetActorLocation().Y - DefenderLoc.Y, 0.0f);
		const float Dist = ToVictim.Size();
		if (Dist > ContactRadius || (Dist > 20.0f && FVector::DotProduct(TackleDir, ToVictim / Dist) < 0.15f))
		{
			continue;
		}

		const FVector PushDir = (TackleDir + (Dist > 1.0f ? ToVictim / Dist : TackleDir)).GetSafeNormal2D();

		// Bote/carrinho que pega o corpo e não a bola: a bola espirra do pé do portador.
		if (!bWonBall && Victim->HasBallControl())
		{
			if (AKicksBall* Ball = ResolveMatchBall())
			{
				Victim->GetBallControlComponent()->ReleaseBallControl();
				const FVector Side = FVector::CrossProduct(FVector::UpVector, PushDir) * (FMath::RandBool() ? 1.0f : -1.0f);
				Ball->ApplyKickImpulse((PushDir * 0.6f + Side * 0.8f).GetSafeNormal2D() * LooseBallPopSpeed, FVector::ZeroVector, Victim, 0.25f, true);
			}
		}

		const bool bFall = bFoul || (bSliding && !bWonBall);
		const float PushSpeed = bSliding ? SlideContactPushSpeed : StandContactPushSpeed;
		const float LockSeconds = bFall ? ContactFallSeconds : ContactStumbleSeconds;
		Victim->ApplyContactStagger(PushDir, PushSpeed, LockSeconds, bFall);
		UE_LOG(LogTemp, Verbose, TEXT("Contato de %s em %s (queda=%d, ganhou bola=%d)"),
			*Defender->GetName(), *Victim->GetName(), bFall ? 1 : 0, bWonBall ? 1 : 0);
		return true;
	}
	return false;
}

void UKicksDefendingComponent::UpdateJockeyFacing(AKicksAthleteCharacter* Athlete, float DeltaTime) const
{
	const AKicksBall* MatchBall = ResolveMatchBall();
	if (!MatchBall)
	{
		return;
	}

	const FVector ToBallXY = FVector(
		MatchBall->GetActorLocation().X - Athlete->GetActorLocation().X,
		MatchBall->GetActorLocation().Y - Athlete->GetActorLocation().Y,
		0.0f
	);
	if (ToBallXY.SizeSquared() < 100.0f)
	{
		return;
	}

	const FRotator DesiredRot = ToBallXY.Rotation();
	const FRotator SmoothedRot = FMath::RInterpTo(Athlete->GetActorRotation(), DesiredRot, DeltaTime, JockeyRotationSpeed);
	Athlete->SetActorRotation(FRotator(0.0f, SmoothedRot.Yaw, 0.0f));
}

void UKicksDefendingComponent::Multicast_OnTackleExecuted_Implementation(EKicksTackleType TackleType, bool bWonBall)
{
	OnTackleExecuted.Broadcast(TackleType, bWonBall);
}
