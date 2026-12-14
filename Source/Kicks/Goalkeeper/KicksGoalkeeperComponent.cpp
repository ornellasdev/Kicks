#include "Goalkeeper/KicksGoalkeeperComponent.h"
#include "Ball/KicksBall.h"
#include "Ball/KicksBallControlComponent.h"
#include "Characters/KicksAthleteCharacter.h"
#include "Characters/KicksAttributeComponent.h"
#include "Core/KicksGameState.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimInstance.h"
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
		StateTimerRemaining = 0.0f;
		SaveCooldownRemaining = 0.0f;
		PendingReactionTimer = 0.0f;
		bHasPendingDive = false;
		bWantsRushOut = false;
		SetManualControl(false);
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

void UKicksGoalkeeperComponent::SetManualControl(bool bEnabled)
{
	bManualControl = bEnabled;
	ManualMoveAxis = FVector2D::ZeroVector;
	bWantsRushOut = false;
}

void UKicksGoalkeeperComponent::SetManualMoveInput(const FVector2D& WorldMoveAxis)
{
	if (bManualControl) ManualMoveAxis = WorldMoveAxis.SizeSquared() > 1.0 ? WorldMoveAxis.GetSafeNormal() : WorldMoveAxis;
}

void UKicksGoalkeeperComponent::SetRushingOut(bool bNewRushing)
{
	bWantsRushOut = bNewRushing;
}

void UKicksGoalkeeperComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!bIsGoalkeeperActive && !bStanceEnabled) return;
	auto* GK = Cast<AKicksAthleteCharacter>(GetOwner());
	if (!GK) return;
	const bool bReady = bIsGoalkeeperActive && (GKState == EKicksGoalkeeperState::Positioning
		|| GKState == EKicksGoalkeeperState::ManualMove);
	if (bReady || bStanceEnabled) GK->UpdateKeeperStance(bReady);
	bStanceEnabled = bReady;
	if (!bIsGoalkeeperActive || !GK->HasAuthority()) return;

	const auto* State = GetWorld()->GetGameState<AKicksGameState>();
	// Fora do jogo corrido (bola parada, gol, intervalo) o goleiro solta a bola:
	// se continuasse segurando, a bola voltava às mãos e o árbitro reiniciava a cobrança a cada tick.
	if (State && State->GetMatchPhase() != EKicksMatchPhase::Playing && GKState == EKicksGoalkeeperState::HoldingBall)
	{
		if (AKicksBall* HeldBall = ResolveMatchBall())
		{
			if (HeldBall->GetCurrentControllerAthlete() == GK)
			{
				HeldBall->ReleaseControl(GK);
			}
		}
		GKState = EKicksGoalkeeperState::Positioning;
		StateTimerRemaining = 0.0f;
	}
	if (State && State->GetMatchPhase() == EKicksMatchPhase::Kickoff)
	{
		GKState = EKicksGoalkeeperState::Positioning;
		bHasPendingDive = false;
		SaveCooldownRemaining = 0.f;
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
	const float Infield = GetInfieldSign(GoalCenter);
	// Uma colisão com o atacante também pode deslocar a cápsula entre atualizações.
	FVector Position = GK->GetActorLocation();
	if ((Position.X - GoalCenter.X) * Infield < MinLineClearance)
	{
		Position.X = GoalCenter.X + Infield * MinLineClearance;
		GK->SetActorLocation(Position, false, nullptr, ETeleportType::TeleportPhysics);
	}

	if (GKState == EKicksGoalkeeperState::HoldingBall)
	{
		if (MatchBall->GetCurrentControllerAthlete() != GK)
		{
			GKState = EKicksGoalkeeperState::Positioning;
			return;
		}
		FVector HoldLoc = Position + FVector(Infield * 46.f, 0, 23);
		const auto* Mesh = GK->GetMesh();
		if (Mesh && GK->GetNetMode() != NM_DedicatedServer && Mesh->GetAnimInstance() && Mesh->GetAnimInstance()->IsAnyMontagePlaying())
		{
			const FVector Hands = (Mesh->GetSocketLocation(TEXT("hand_l")) + Mesh->GetSocketLocation(TEXT("hand_r"))) * 0.5;
			HoldLoc = FMath::Lerp(HoldLoc, Hands, FMath::Clamp((StateTimerRemaining - 0.55f) / 0.22f, 0.f, 1.f));
		}
		// Mesmo na queda, as mãos não podem arrastar a bola para dentro da rede.
		HoldLoc.X = GoalCenter.X + Infield * FMath::Max(45.0, (HoldLoc.X - GoalCenter.X) * Infield);
		// Altura medida do gramado, não da cápsula: a bola encostada na cápsula empurrava o goleiro
		// para cima, a bola subia junto e os dois iam para o céu.
		const double FeetZ = Position.Z - GK->GetSimpleCollisionHalfHeight();
		HoldLoc.Z = FMath::Clamp(HoldLoc.Z, double(KicksPitchConstants::BallRadiusCm + 2.f), FMath::Max(FeetZ, 0.0) + 125.0);
		HoldLoc.Z = FMath::Min(HoldLoc.Z, 140.0);
		MatchBall->SetActorLocation(HoldLoc, false, nullptr, ETeleportType::TeleportPhysics);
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
		MoveTowardsPoint(GK, DiveTargetLocation, 485.f, DeltaTime, false);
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

	if (bWantsRushOut && !bManualControl)
	{
		GKState = EKicksGoalkeeperState::RushingOut;
		const float RushSpeed = FMath::Lerp(RushSpeedMin, RushSpeedMax, RushNorm) * (bOneOnOneWall ? 1.08f : 1.0f);
		MoveTowardsPoint(GK, MatchBall->GetActorLocation(), RushSpeed, DeltaTime, false);
		FaceBall(GK, MatchBall, DeltaTime);
		return;
	}

	if (bManualControl)
	{
		GKState = EKicksGoalkeeperState::ManualMove;
		const float ManualSpeed = FMath::Lerp(ManualMoveSpeedMin, ManualMoveSpeedMax, RushNorm);
		const FVector MoveDir(ManualMoveAxis.X, ManualMoveAxis.Y, 0.0f);
		const FVector TargetLoc = GK->GetActorLocation() + (MoveDir * ManualSpeed * DeltaTime);
		MoveTowardsPoint(GK, TargetLoc, ManualSpeed, DeltaTime, true);
		FaceBall(GK, MatchBall, DeltaTime);
		return;
	}

	GKState = EKicksGoalkeeperState::Positioning;
	// O goleiro planta os pés no chute. Somente o mergulho pode corrigir a posição.
	if (!MatchBall->GetCurrentControllerAthlete() && MatchBall->GetBallVelocity().X * Infield < -350.f)
	{
		GK->SetActorRotation(FVector(Infield, 0, 0).Rotation());
		return;
	}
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

	const FVector GoalCenter = ResolveDefendedGoalCenter(GK);
	const float InfieldSign = GetInfieldSign(GoalCenter);
	if (bClampToBox)
	{
		const float MinX = (InfieldSign > 0.0f) ? GoalCenter.X : (GoalCenter.X - ManualBoxLimitXCm);
		const float MaxX = (InfieldSign > 0.0f) ? (GoalCenter.X + ManualBoxLimitXCm) : GoalCenter.X;
		DesiredXY.X = FMath::Clamp(DesiredXY.X, MinX, MaxX);
		DesiredXY.Y = FMath::Clamp(DesiredXY.Y, -ManualBoxLimitYCm, ManualBoxLimitYCm);
	}

	DesiredXY.X = GoalCenter.X + InfieldSign * FMath::Max(double(MinLineClearance), (DesiredXY.X - GoalCenter.X) * InfieldSign);
	const FVector NextLoc = FMath::VInterpConstantTo(CurrentLoc, DesiredXY, DeltaTime, MaxSpeedCmPerSec);
	GK->SetActorLocation(NextLoc, true);
}

void UKicksGoalkeeperComponent::FaceBall(AKicksAthleteCharacter* GK, const AKicksBall* Ball, float DeltaTime) const
{
	const float Infield = GetInfieldSign(ResolveDefendedGoalCenter(GK));
	const FVector ToBallXY(
		Infield * FMath::Max(100.0, Infield * (Ball->GetActorLocation().X - GK->GetActorLocation().X)),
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
	const float Infield = GetInfieldSign(GoalCenter);
	const float Depth = FMath::Max(0.f, float((BallLoc.X - GoalCenter.X) * Infield));
	const float DepthFactor = FMath::Clamp(Depth / 3600.f, 0.f, 1.f);
	const float OptimalDepth = FMath::Lerp(GoalLineDepthMinCm, GoalLineDepthMaxCm, DepthFactor);
	const float Width = KicksPitchConstants::GoalWidthCm * GoalWidthClampFactor;
	const float Offset = (BallLoc.Y - GoalCenter.Y) * OptimalDepth / FMath::Max(Depth, 480.f);
	const float TargetY = FMath::Clamp(Offset * FMath::Lerp(0.70f, 1.f, PosNorm), -Width, Width);
	const FVector IdealPos = GoalCenter + FVector(Infield * OptimalDepth, TargetY, 0);
	if (FVector::Dist2D(IdealPos, GK->GetActorLocation()) > 22.f)
	{
		MoveTowardsPoint(GK, IdealPos, FMath::Lerp(165.f, 255.f, SpeedNorm), DeltaTime, true);
	}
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
	if (Ball->GetCurrentControllerAthlete() || BallSpeed < ShotDetectMinSpeedCmPerSec)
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

	if (PendingReactionTimer <= 0.0f && TimeToPlane <= 0.36f)
	{
		bHasPendingDive = false;
		GKState = EKicksGoalkeeperState::Diving;
		StateTimerRemaining = DiveDurationSec;
		const float Offset = PredictedY - GK->GetActorLocation().Y;
		const int32 Side = FMath::Abs(Offset) < 65.f ? 0 : (Offset * InfieldSign > 0.f ? 1 : -1);
		// O tronco e as mãos cobrem a parte final da distância lateral.
		if (Side != 0) DiveTargetLocation.Y -= FMath::Sign(Offset) * FMath::Min(70.f, FMath::Abs(Offset));
		GK->SetActorRotation(FVector(InfieldSign, 0, 0).Rotation());
		GK->Multicast_StartSave(Side);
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
	const float InfieldSign = GetInfieldSign(GoalCenter);
	const float Forward = (BallLoc.X - GKLoc.X) * InfieldSign;
	const auto* Owner = Ball->GetCurrentControllerAthlete();
	if (Forward < -KicksPitchConstants::BallRadiusCm || (Owner && Owner->GetTeamSide() == GK->GetTeamSide()))
	{
		return false;
	}

	const auto* AttrComp = GK->GetAttributeComponent();
	const float DivingNorm = AttrComp ? AttrComp->GetNormalizedGKDivingReach() : 0.5f;
	const bool bDiving = GKState == EKicksGoalkeeperState::Diving;
	const float MaxHeight = bDiving ? FMath::Lerp(177.f, 222.f, DivingNorm) : 165.f;
	const float Reach = bDiving ? 84.f : EffectiveRadius;
	if (FVector::Dist2D(GKLoc, BallLoc) > Reach || BallLoc.Z > MaxHeight) return false;

	// Um drible em contato pode ser abafado mesmo com a bola quase parada.
	const float IncomingSpeed = Ball->GetBallVelocity().Size();
	if (!Owner && Ball->GetBallVelocity().X * InfieldSign >= -120.f && GKState != EKicksGoalkeeperState::RushingOut)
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

	if (GKState != EKicksGoalkeeperState::Diving)
	{
		GK->Multicast_StartSave(0);
	}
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
		GK->SetActorRotation(FVector(InfieldSign, 0, 0).Rotation());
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
