#include "Goalkeeper/KicksGoalkeeperComponent.h"
#include "Ball/KicksBall.h"
#include "Ball/KicksBallControlComponent.h"
#include "Characters/KicksAthleteCharacter.h"
#include "Characters/KicksAttributeComponent.h"
#include "Core/KicksGameState.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kicks.h"
#include "Net/UnrealNetwork.h"

UKicksGoalkeeperComponent::UKicksGoalkeeperComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	SetIsReplicatedByDefault(true);
}

void UKicksGoalkeeperComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(UKicksGoalkeeperComponent, bIsGoalkeeperActive);
	DOREPLIFETIME(UKicksGoalkeeperComponent, GKState);
}

void UKicksGoalkeeperComponent::SetIsGoalkeeperActive(bool bActive)
{
	bIsGoalkeeperActive = bActive;
	if (!bIsGoalkeeperActive)
	{
		GKState = EKicksGoalkeeperState::Idle;
		bHasPendingDive = false;
		bWantsRushOut = false;
		ManualMoveAxis = FVector2D::ZeroVector;
	}
	else if (GKState == EKicksGoalkeeperState::Idle)
	{
		GKState = EKicksGoalkeeperState::Positioning;
	}
}

void UKicksGoalkeeperComponent::SetDefendedGoalLocation(const FVector& NewGoalCenter)
{
	bHasCustomGoalCenter = true;
	CustomGoalCenter = NewGoalCenter;
}

void UKicksGoalkeeperComponent::SetManualMoveInput(const FVector2D& WorldMoveAxis)
{
	ManualMoveAxis = WorldMoveAxis;
}

void UKicksGoalkeeperComponent::SetRushingOut(bool bNewRushing)
{
	bWantsRushOut = bNewRushing;
}

void UKicksGoalkeeperComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!bIsGoalkeeperActive)
	{
		return;
	}

	AKicksAthleteCharacter* GK = Cast<AKicksAthleteCharacter>(GetOwner());
	if (!GK || !GK->HasAuthority())
	{
		return;
	}

	if (SaveCooldownRemaining > 0.0f)
	{
		SaveCooldownRemaining = FMath::Max(0.0f, SaveCooldownRemaining - DeltaTime);
	}

	AKicksBall* MatchBall = ResolveMatchBall();
	if (!MatchBall)
	{
		return;
	}

	const FVector GoalCenter = ResolveDefendedGoalCenter(GK);

	if (GKState == EKicksGoalkeeperState::HoldingBall)
	{
		const FVector HoldLoc = GK->GetActorLocation() + (GK->GetActorForwardVector().GetSafeNormal2D() * 55.0f);
		MatchBall->SetActorLocation(FVector(HoldLoc.X, HoldLoc.Y, KicksPitchConstants::BallRadiusCm + 2.0f));
		MatchBall->SetControlledVelocity(FVector::ZeroVector, GK);

		StateTimerRemaining -= DeltaTime;
		if (StateTimerRemaining <= 0.0f)
		{
			GKState = EKicksGoalkeeperState::Positioning;
			StateTimerRemaining = 0.0f;
			if (bDistributeAfterHolding)
			{
				DistributeBall(GK, MatchBall, GoalCenter);
			}
		}
		return;
	}

	if (GKState == EKicksGoalkeeperState::Recovering)
	{
		StateTimerRemaining -= DeltaTime;
		if (StateTimerRemaining <= 0.0f)
		{
			GKState = EKicksGoalkeeperState::Positioning;
			StateTimerRemaining = 0.0f;
		}
		return;
	}

	if (GKState == EKicksGoalkeeperState::Diving)
	{
		MoveTowardsPoint(GK, DiveTargetLocation, 920.0f, DeltaTime, false);
		if (TryExecuteSave(GK, MatchBall, GoalCenter, SaveContactRadiusCm))
		{
			return;
		}

		StateTimerRemaining -= DeltaTime;
		if (StateTimerRemaining <= 0.0f)
		{
			GKState = EKicksGoalkeeperState::Recovering;
			StateTimerRemaining = DiveRecoverySec;
		}
		return;
	}

	// Contato direto de defesa (mesmo em posicionamento, controle manual R3+RS ou saída △/Y)
	const float ActiveContactRadius = (GKState == EKicksGoalkeeperState::RushingOut) ? RushSmotherRadiusCm : SaveContactRadiusCm;
	if (TryExecuteSave(GK, MatchBall, GoalCenter, ActiveContactRadius))
	{
		return;
	}

	// Predição de chute perigoso: aciona mergulho mesmo durante ajuste manual
	EvaluateIncomingShot(GK, MatchBall, GoalCenter, DeltaTime);
	if (GKState == EKicksGoalkeeperState::Diving)
	{
		return;
	}

	const UKicksAttributeComponent* AttrComp = GK->GetAttributeComponent();
	const float RushNorm = AttrComp ? AttrComp->GetNormalizedGKRushSpeed() : 0.5f;
	const bool bOneOnOneWall = AttrComp && AttrComp->HasPlayStyle(EKicksPlayStyle::OneOnOneWall);

	if (bWantsRushOut)
	{
		GKState = EKicksGoalkeeperState::RushingOut;
		const float RushSpeed = FMath::Lerp(RushSpeedMin, RushSpeedMax, RushNorm) * (bOneOnOneWall ? 1.08f : 1.0f);
		MoveTowardsPoint(GK, MatchBall->GetActorLocation(), RushSpeed, DeltaTime, false);
		FaceBall(GK, MatchBall, DeltaTime);
		return;
	}

	if (!ManualMoveAxis.IsNearlyZero(0.12f))
	{
		GKState = EKicksGoalkeeperState::ManualMove;
		const float ManualSpeed = FMath::Lerp(ManualMoveSpeedMin, ManualMoveSpeedMax, RushNorm);
		const FVector MoveDir(ManualMoveAxis.X, ManualMoveAxis.Y, 0.0f);
		const FVector TargetLoc = GK->GetActorLocation() + (MoveDir.GetSafeNormal() * ManualSpeed * DeltaTime);
		MoveTowardsPoint(GK, TargetLoc, ManualSpeed, DeltaTime, true);
		FaceBall(GK, MatchBall, DeltaTime);
		return;
	}

	GKState = EKicksGoalkeeperState::Positioning;
	UpdateAIPositioning(GK, MatchBall, GoalCenter, DeltaTime);
}

AKicksBall* UKicksGoalkeeperComponent::ResolveMatchBall() const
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

FVector UKicksGoalkeeperComponent::ResolveDefendedGoalCenter(const AKicksAthleteCharacter* GK) const
{
	if (bHasCustomGoalCenter)
	{
		return CustomGoalCenter;
	}

	const float GoalX = (GK && GK->GetTeamSide() == EKicksTeamSide::Away)
		? KicksPitchConstants::HalfLengthCm
		: -KicksPitchConstants::HalfLengthCm;

	return FVector(GoalX, 0.0f, 0.0f);
}

float UKicksGoalkeeperComponent::GetInfieldSign(const FVector& GoalCenter) const
{
	return (GoalCenter.X < 0.0f) ? 1.0f : -1.0f;
}

void UKicksGoalkeeperComponent::MoveTowardsPoint(
	AKicksAthleteCharacter* GK,
	const FVector& TargetPoint,
	float MaxSpeedCmPerSec,
	float DeltaTime,
	bool bClampToBox) const
{
	const FVector CurrentLoc = GK->GetActorLocation();
	FVector DesiredXY(TargetPoint.X, TargetPoint.Y, CurrentLoc.Z);

	if (bClampToBox)
	{
		const FVector GoalCenter = ResolveDefendedGoalCenter(GK);
		const float InfieldSign = GetInfieldSign(GoalCenter);
		const float MinX = (InfieldSign > 0.0f) ? GoalCenter.X : (GoalCenter.X - ManualBoxLimitXCm);
		const float MaxX = (InfieldSign > 0.0f) ? (GoalCenter.X + ManualBoxLimitXCm) : GoalCenter.X;
		DesiredXY.X = FMath::Clamp(DesiredXY.X, MinX, MaxX);
		DesiredXY.Y = FMath::Clamp(DesiredXY.Y, -ManualBoxLimitYCm, ManualBoxLimitYCm);
	}

	const FVector NextLoc = FMath::VInterpConstantTo(CurrentLoc, DesiredXY, DeltaTime, MaxSpeedCmPerSec);
	GK->SetActorLocation(NextLoc, true);
}

void UKicksGoalkeeperComponent::FaceBall(AKicksAthleteCharacter* GK, const AKicksBall* Ball, float DeltaTime) const
{
	const FVector ToBallXY(
		Ball->GetActorLocation().X - GK->GetActorLocation().X,
		Ball->GetActorLocation().Y - GK->GetActorLocation().Y,
		0.0f
	);
	if (ToBallXY.SizeSquared() > 25.0f)
	{
		const FRotator DesiredRot = ToBallXY.Rotation();
		const FRotator SmoothedRot = FMath::RInterpTo(GK->GetActorRotation(), DesiredRot, DeltaTime, 12.0f);
		GK->SetActorRotation(FRotator(0.0f, SmoothedRot.Yaw, 0.0f));
	}
}

void UKicksGoalkeeperComponent::UpdateAIPositioning(
	AKicksAthleteCharacter* GK,
	const AKicksBall* Ball,
	const FVector& GoalCenter,
	float DeltaTime)
{
	const UKicksAttributeComponent* AttrComp = GK->GetAttributeComponent();
	const float PosNorm = AttrComp ? AttrComp->GetNormalizedGKPositioning() : 0.5f;
	const float SpeedNorm = AttrComp ? AttrComp->GetNormalizedGKRushSpeed() : 0.5f;

	const FVector BallLoc = Ball->GetActorLocation();
	const FVector GoalToBall = FVector(BallLoc.X - GoalCenter.X, BallLoc.Y - GoalCenter.Y, 0.0f);
	const float DistToGoal = GoalToBall.Size();
	const FVector DirToBall = GoalToBall.GetSafeNormal();

	const float DepthFactor = FMath::Clamp(DistToGoal / 4500.0f, 0.0f, 1.0f);
	const float OptimalDepth = FMath::Lerp(GoalLineDepthMinCm, GoalLineDepthMaxCm, DepthFactor * FMath::Lerp(0.85f, 1.15f, PosNorm));

	FVector IdealPos = GoalCenter + (DirToBall * OptimalDepth);
	const float MaxLateral = KicksPitchConstants::GoalWidthCm * GoalWidthClampFactor;
	IdealPos.Y = FMath::Clamp(IdealPos.Y, -MaxLateral, MaxLateral);

	const float MoveSpeed = FMath::Lerp(340.0f, 520.0f, SpeedNorm);
	MoveTowardsPoint(GK, IdealPos, MoveSpeed, DeltaTime, true);
	FaceBall(GK, Ball, DeltaTime);
}

void UKicksGoalkeeperComponent::EvaluateIncomingShot(
	AKicksAthleteCharacter* GK,
	const AKicksBall* Ball,
	const FVector& GoalCenter,
	float DeltaTime)
{
	if (SaveCooldownRemaining > 0.0f)
	{
		bHasPendingDive = false;
		return;
	}

	const FVector BallVel = Ball->GetBallVelocity();
	const float BallSpeed = BallVel.Size();
	if (BallSpeed < ShotDetectMinSpeedCmPerSec)
	{
		bHasPendingDive = false;
		return;
	}

	const float InfieldSign = GetInfieldSign(GoalCenter);
	const bool bMovingTowardsGoal = (BallVel.X * InfieldSign) < -150.0f;
	if (!bMovingTowardsGoal || FMath::IsNearlyZero(BallVel.X))
	{
		bHasPendingDive = false;
		return;
	}

	const float PlaneX = GK->GetActorLocation().X;
	const float TimeToPlane = (PlaneX - Ball->GetActorLocation().X) / BallVel.X;
	if (TimeToPlane <= 0.02f || TimeToPlane > MaxPredictionHorizonSec)
	{
		bHasPendingDive = false;
		return;
	}

	const float PredictedY = Ball->GetActorLocation().Y + (BallVel.Y * TimeToPlane);
	const float PredictedZ = Ball->GetActorLocation().Z + (BallVel.Z * TimeToPlane) - (0.5f * 980.0f * TimeToPlane * TimeToPlane);

	const float MaxGoalHalfWidth = (KicksPitchConstants::GoalWidthCm * 0.5f) + 85.0f;
	if (FMath::Abs(PredictedY) > MaxGoalHalfWidth || PredictedZ > (KicksPitchConstants::GoalHeightCm + 90.0f))
	{
		bHasPendingDive = false;
		return;
	}

	const UKicksAttributeComponent* AttrComp = GK->GetAttributeComponent();
	const float ReflexNorm = AttrComp ? AttrComp->GetNormalizedGKReflexes() : 0.5f;
	const float DivingNorm = AttrComp ? AttrComp->GetNormalizedGKDivingReach() : 0.5f;
	const float HeightCm = AttrComp ? AttrComp->GetStats().HeightCm : 188.0f;
	const bool bOneOnOneWall = AttrComp && AttrComp->HasPlayStyle(EKicksPlayStyle::OneOnOneWall);

	const float HeightBonusCm = FMath::Clamp((HeightCm - 180.0f) * 1.4f, -15.0f, 35.0f);
	const float EffectiveReach = FMath::Lerp(MinDiveReachCm, MaxDiveReachCm, DivingNorm)
		+ HeightBonusCm
		+ (bOneOnOneWall ? 22.0f : 0.0f);

	const FVector PredictedIntercept(PlaneX, PredictedY, GK->GetActorLocation().Z);
	const float LateralDist = FVector::Dist2D(GK->GetActorLocation(), PredictedIntercept);
	if (LateralDist > EffectiveReach)
	{
		bHasPendingDive = false;
		return;
	}

	if (!bHasPendingDive)
	{
		bHasPendingDive = true;
		PendingReactionTimer = FMath::Lerp(MaxReactionDelaySec, MinReactionDelaySec, ReflexNorm);
	}

	DiveTargetLocation = PredictedIntercept;
	PendingReactionTimer -= DeltaTime;

	if (PendingReactionTimer <= 0.0f)
	{
		bHasPendingDive = false;
		GKState = EKicksGoalkeeperState::Diving;
		StateTimerRemaining = DiveDurationSec;
	}
}

bool UKicksGoalkeeperComponent::TryExecuteSave(
	AKicksAthleteCharacter* GK,
	AKicksBall* Ball,
	const FVector& GoalCenter,
	float EffectiveRadius)
{
	if (SaveCooldownRemaining > 0.0f)
	{
		return false;
	}

	const FVector GKLoc = GK->GetActorLocation();
	const FVector BallLoc = Ball->GetActorLocation();
	const float Dist2D = FVector::Dist2D(GKLoc, BallLoc);
	const float HeightDelta = FMath::Abs(BallLoc.Z - GKLoc.Z);

	const UKicksAttributeComponent* AttrComp = GK->GetAttributeComponent();
	const float DivingNorm = AttrComp ? AttrComp->GetNormalizedGKDivingReach() : 0.5f;
	const float MaxSaveHeight = KicksPitchConstants::GoalHeightCm * FMath::Lerp(0.88f, 1.05f, DivingNorm);

	if (Dist2D > EffectiveRadius || HeightDelta > MaxSaveHeight)
	{
		return false;
	}

	// Evita interferir quando o próprio goleiro já está em posse
	if (Ball->GetCurrentControllerAthlete() == GK)
	{
		return false;
	}

	const float IncomingSpeed = Ball->GetBallVelocity().Size();
	const float InfieldSign = GetInfieldSign(GoalCenter);
	const bool bThreateningGoal = (Ball->GetBallVelocity().X * InfieldSign) < -120.0f
		|| GKState == EKicksGoalkeeperState::RushingOut
		|| GKState == EKicksGoalkeeperState::Diving;

	if (!bThreateningGoal)
	{
		return false;
	}

	// Libera posse do atacante antes de executar a defesa
	if (AKicksAthleteCharacter* CurrentOwner = Ball->GetCurrentControllerAthlete())
	{
		if (UKicksBallControlComponent* OwnerControl = CurrentOwner->GetBallControlComponent())
		{
			OwnerControl->ReleaseBallControl();
		}
	}

	const float HandlingNorm = AttrComp ? AttrComp->GetNormalizedGKHandling() : 0.5f;
	const float CatchSpeedLimit = FMath::Lerp(1350.0f, 2050.0f, HandlingNorm);

	SaveCooldownRemaining = 0.45f;
	bHasPendingDive = false;

	if (const UWorld* World = GetWorld())
	{
		if (AKicksGameState* KicksGS = World->GetGameState<AKicksGameState>())
		{
			KicksGS->RecordTeamSave(GK->GetTeamSide());
		}
	}

	if (IncomingSpeed <= CatchSpeedLimit)
	{
		Ball->SetControlledVelocity(FVector::ZeroVector, GK);
		GKState = EKicksGoalkeeperState::HoldingBall;
		StateTimerRemaining = HoldingBallDurationSec;
		Multicast_OnGoalkeeperSave(EKicksSaveResult::Caught, IncomingSpeed);
		return true;
	}

	// Espalmada segura: desvia para a diagonal lateral externa (nunca rebote fraco no centro da área)
	const float LateralSign = (BallLoc.Y >= GoalCenter.Y) ? 1.0f : -1.0f;
	const FVector ParryDir = FVector(InfieldSign * 0.55f, LateralSign * 0.83f, 0.22f).GetSafeNormal();
	const float ParrySpeed = FMath::Clamp(IncomingSpeed * 0.48f, 750.0f, 1450.0f);

	Ball->ApplyKickImpulse(ParryDir * ParrySpeed, FVector::ZeroVector, GK, 0.30f, true);
	GKState = EKicksGoalkeeperState::Recovering;
	StateTimerRemaining = DiveRecoverySec;
	Multicast_OnGoalkeeperSave(EKicksSaveResult::Parried, IncomingSpeed);
	return true;
}

void UKicksGoalkeeperComponent::Multicast_OnGoalkeeperSave_Implementation(EKicksSaveResult SaveResult, float IncomingBallSpeed)
{
	OnGoalkeeperSave.Broadcast(SaveResult, IncomingBallSpeed);
}

void UKicksGoalkeeperComponent::DistributeBall(AKicksAthleteCharacter* GK, AKicksBall* Ball, const FVector& GoalCenter)
{
	if (!GK || !Ball || !GK->HasAuthority())
	{
		return;
	}

	const FVector GKLoc = GK->GetActorLocation();
	const float InfieldSign = GetInfieldSign(GoalCenter);

	// Companheiro livre mais próximo à frente do goleiro; senão, repõe na direção do meio-campo.
	const AKicksAthleteCharacter* BestTarget = nullptr;
	float BestDist = DistributionMaxTargetDistanceCm;
	for (TActorIterator<AKicksAthleteCharacter> It(GetWorld()); It; ++It)
	{
		const AKicksAthleteCharacter* Candidate = *It;
		if (!Candidate || Candidate == GK || Candidate->IsSentOff() || Candidate->GetTeamSide() != GK->GetTeamSide())
		{
			continue;
		}

		const FVector ToCandidate = Candidate->GetActorLocation() - GKLoc;
		if ((ToCandidate.X * InfieldSign) < 300.0f)
		{
			continue; // só para frente
		}

		const float Dist = ToCandidate.Size2D();
		if (Dist < BestDist)
		{
			BestDist = Dist;
			BestTarget = Candidate;
		}
	}

	FVector Dir;
	if (BestTarget)
	{
		Dir = (BestTarget->GetActorLocation() - GKLoc).GetSafeNormal2D();
	}
	else
	{
		const float LateralY = FMath::Clamp(GKLoc.Y, -1200.0f, 1200.0f) + FMath::FRandRange(-600.0f, 600.0f);
		Dir = FVector(InfieldSign * 2000.0f, LateralY - GKLoc.Y, 0.0f).GetSafeNormal2D();
	}

	// Leva a bola um pouco à frente para não colidir com a cápsula do goleiro.
	const FVector ReleaseLoc = GKLoc + Dir * 70.0f;
	Ball->ReleaseControl(GK);
	Ball->SetActorLocation(FVector(ReleaseLoc.X, ReleaseLoc.Y, KicksPitchConstants::BallRadiusCm + 2.0f), false, nullptr, ETeleportType::TeleportPhysics);
	Ball->ApplyKickImpulse((Dir * DistributionSpeedCmPerSec) + FVector(0.0f, 0.0f, DistributionLoftZ), FVector::ZeroVector, GK, 0.35f, true);
	GK->SetActorRotation(FRotator(0.0f, Dir.Rotation().Yaw, 0.0f));

	UE_LOG(LogKicks, Log, TEXT("Goleiro: reposição %s"), BestTarget ? *FString::Printf(TEXT("para %s"), *BestTarget->GetAthleteDisplayName()) : TEXT("para o meio-campo"));
}
