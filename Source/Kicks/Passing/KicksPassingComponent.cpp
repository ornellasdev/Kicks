#include "Passing/KicksPassingComponent.h"
#include "Ball/KicksBall.h"
#include "Ball/KicksBallControlComponent.h"
#include "Characters/KicksAthleteCharacter.h"
#include "Characters/KicksAttributeComponent.h"
#include "Core/KicksGameState.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Match/KicksRefereeManager.h"

UKicksPassingComponent::UKicksPassingComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	SetIsReplicatedByDefault(true);
}

void UKicksPassingComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!bIsCharging)
	{
		return;
	}

	CurrentPower01 = FMath::Clamp(CurrentPower01 + (ChargeRatePerSecond * DeltaTime), 0.0f, 1.0f);
	OnPassChargeChanged.Broadcast(CurrentPower01, true);

	if (CurrentPower01 >= 1.0f)
	{
		ReleasePassCharge();
	}
}

void UKicksPassingComponent::BeginPassCharge(EKicksPassType PassType)
{
	if (bIsCharging)
	{
		return;
	}

	PendingPassType = PassType;
	CurrentPower01 = 0.0f;
	bIsCharging = true;
	OnPassChargeChanged.Broadcast(CurrentPower01, true);
}

void UKicksPassingComponent::ReleasePassCharge()
{
	if (!bIsCharging)
	{
		return;
	}

	const float FinalPower01 = FMath::Clamp(CurrentPower01, 0.12f, 1.0f);
	bIsCharging = false;
	CurrentPower01 = 0.0f;
	OnPassChargeChanged.Broadcast(0.0f, false);

	const AKicksAthleteCharacter* Athlete = Cast<AKicksAthleteCharacter>(GetOwner());
	if (!Athlete)
	{
		return;
	}

	FVector AimDir = Athlete->GetLastMoveIntentWorld().GetSafeNormal2D();
	if (AimDir.IsNearlyZero())
	{
		AimDir = Athlete->GetActorForwardVector().GetSafeNormal2D();
	}

	FKicksPassRequest Request;
	Request.AimDirection = AimDir;
	Request.Power01 = FinalPower01;
	Request.PassType = PendingPassType;

	ExecutePass(Request);
}

void UKicksPassingComponent::CancelPassCharge()
{
	if (!bIsCharging)
	{
		return;
	}

	bIsCharging = false;
	CurrentPower01 = 0.0f;
	OnPassChargeChanged.Broadcast(0.0f, false);
}

void UKicksPassingComponent::ExecutePass(const FKicksPassRequest& Request)
{
	AKicksAthleteCharacter* Athlete = Cast<AKicksAthleteCharacter>(GetOwner());
	if (!Athlete || !Athlete->HasAuthority())
	{
		return;
	}

	AKicksBall* MatchBall = ResolveMatchBall();
	if (!MatchBall)
	{
		return;
	}

	const FVector AthleteLoc = Athlete->GetActorLocation();
	const FVector BallLoc = MatchBall->GetActorLocation();
	const float Dist2D = FVector::Dist2D(AthleteLoc, BallLoc);
	const float HeightDelta = FMath::Abs(BallLoc.Z - AthleteLoc.Z);

	const bool bHasControl = Athlete->HasBallControl();
	const bool bCanFirstTimePass = (Dist2D <= FirstTimePassRadiusCm) && (HeightDelta <= 120.0f) && MatchBall->CanBeControlledBy(Athlete);
	if (!bHasControl && !bCanFirstTimePass)
	{
		return;
	}

	FVector ManualDir = Request.AimDirection.GetSafeNormal2D();
	if (ManualDir.IsNearlyZero())
	{
		ManualDir = Athlete->GetActorForwardVector().GetSafeNormal2D();
	}

	const FVector AssistedDir = FindSemiAssistedDirection(Athlete, ManualDir, Request.PassType, Request.Power01);

	const UKicksAttributeComponent* AttrComp = Athlete->GetAttributeComponent();
	const float ShortPassNorm = AttrComp ? AttrComp->GetNormalizedShortPassing() : 0.5f;
	const float LongPassNorm = AttrComp ? AttrComp->GetNormalizedLongPassing() : 0.5f;
	const float VisionCurveNorm = AttrComp ? AttrComp->GetNormalizedVisionCurve() : 0.5f;
	const float WeakFootMult = AttrComp ? AttrComp->GetWeakFootMultiplier() : 0.85f;
	const bool bFirstTimePlayStyle = AttrComp && AttrComp->HasPlayStyle(EKicksPlayStyle::FirstTimePass);
	const bool bIncisivePlayStyle = AttrComp && AttrComp->HasPlayStyle(EKicksPlayStyle::IncisiveThrough);

	// Postura corporal: passes muito fora do eixo frontal do atleta sofrem dispersão
	const FVector BodyForward = Athlete->GetActorForwardVector().GetSafeNormal2D();
	const float PostureAlignment = FMath::Clamp((FVector::DotProduct(BodyForward, AssistedDir) + 1.0f) * 0.5f, 0.0f, 1.0f);

	const float RelevantPassSkill = (Request.PassType == EKicksPassType::Short) ? ShortPassNorm : LongPassNorm;
	float MaxErrorDeg = FMath::Lerp(6.5f, 1.2f, RelevantPassSkill) * FMath::Lerp(1.65f, 0.75f, PostureAlignment);
	if (!bHasControl && bFirstTimePlayStyle)
	{
		MaxErrorDeg *= 0.65f;
	}
	MaxErrorDeg *= FMath::Lerp(1.25f, 0.9f, WeakFootMult);

	const float YawErrorDeg = FMath::FRandRange(-MaxErrorDeg, MaxErrorDeg);
	const FVector FinalDir = AssistedDir.RotateAngleAxis(YawErrorDeg, FVector::UpVector).GetSafeNormal2D();

	// Velocidade, elevação e spin conforme o tipo de passe
	const float Power01 = FMath::Clamp(Request.Power01, 0.12f, 1.0f);
	float HorizontalSpeed = 0.0f;
	float LoftSpeedZ = 0.0f;
	FVector SpinRad = FVector::ZeroVector;

	switch (Request.PassType)
	{
	case EKicksPassType::Short:
		HorizontalSpeed = FMath::Lerp(ShortPassMinSpeed, ShortPassMaxSpeed, Power01) * FMath::Lerp(0.92f, 1.06f, ShortPassNorm);
		LoftSpeedZ = 25.0f;
		break;

	case EKicksPassType::Through:
	{
		HorizontalSpeed = FMath::Lerp(ThroughPassMinSpeed, ThroughPassMaxSpeed, Power01) * FMath::Lerp(0.93f, 1.08f, LongPassNorm);
		LoftSpeedZ = 45.0f;
		const float SideSign = (FVector::CrossProduct(BodyForward, FinalDir).Z >= 0.0f) ? 1.0f : -1.0f;
		float SpinZ = SideSign * FMath::Lerp(8.0f, 20.0f, VisionCurveNorm) * Power01;
		if (bIncisivePlayStyle)
		{
			SpinZ *= 1.25f;
		}
		SpinRad = FVector(0.0f, 0.0f, SpinZ);
		break;
	}

	case EKicksPassType::Cross:
	{
		HorizontalSpeed = FMath::Lerp(CrossMinSpeed, CrossMaxSpeed, Power01) * FMath::Lerp(0.92f, 1.08f, LongPassNorm);
		LoftSpeedZ = FMath::Lerp(CrossMinLoftZ, CrossMaxLoftZ, Power01);
		const float SideSign = (FVector::CrossProduct(BodyForward, FinalDir).Z >= 0.0f) ? 1.0f : -1.0f;
		SpinRad = FVector(0.0f, 0.0f, SideSign * FMath::Lerp(12.0f, 26.0f, VisionCurveNorm));
		break;
	}
	}

	if (UKicksBallControlComponent* BallControl = Athlete->GetBallControlComponent())
	{
		BallControl->ReleaseBallControl();
	}

	const FVector LaunchVelocity = (FinalDir * HorizontalSpeed) + FVector(0.0f, 0.0f, LoftSpeedZ);
	MatchBall->ApplyKickImpulse(LaunchVelocity, SpinRad, Athlete, 0.22f, true);
	Multicast_OnPassExecuted(Request.PassType, Request.Power01);

	if (const UWorld* World = GetWorld())
	{
		if (AKicksGameState* KicksGS = World->GetGameState<AKicksGameState>())
		{
			KicksGS->RecordTeamPass(Athlete->GetTeamSide());

			if (AKicksRefereeManager* Referee = KicksGS->GetRefereeManager())
			{
				Referee->SnapshotOffsideStateOnPass(Athlete);
			}
		}
	}
}

AKicksBall* UKicksPassingComponent::ResolveMatchBall() const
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

FVector UKicksPassingComponent::FindSemiAssistedDirection(
	const AKicksAthleteCharacter* Passer,
	const FVector& ManualAimDir,
	EKicksPassType PassType,
	float Power01) const
{
	const UWorld* World = GetWorld();
	if (!World || !Passer || Passer->GetTeamSide() == EKicksTeamSide::None)
	{
		return ManualAimDir;
	}

	TArray<AActor*> FoundAthletes;
	UGameplayStatics::GetAllActorsOfClass(World, AKicksAthleteCharacter::StaticClass(), FoundAthletes);

	const float HalfConeDeg = (PassType == EKicksPassType::Cross) ? CrossAssistHalfAngleDeg : SemiAssistHalfAngleDeg;
	const float CosThreshold = FMath::Cos(FMath::DegreesToRadians(HalfConeDeg));
	const FVector PasserLoc = Passer->GetActorLocation();

	const AKicksAthleteCharacter* BestCandidate = nullptr;
	float BestScore = TNumericLimits<float>::Max();
	FVector BestTargetPoint = FVector::ZeroVector;

	// Distância desejada aproximada pela barra de força (ajuda a distinguir passe curto de passe longo na mesma linha)
	const float DesiredDistCm = FMath::Lerp(600.0f, MaxPassDistanceCm * 0.85f, Power01);

	for (AActor* Actor : FoundAthletes)
	{
		const AKicksAthleteCharacter* Candidate = Cast<AKicksAthleteCharacter>(Actor);
		if (!Candidate || Candidate == Passer || Candidate->GetTeamSide() != Passer->GetTeamSide())
		{
			continue;
		}

		FVector TargetPoint = Candidate->GetActorLocation();
		if (PassType == EKicksPassType::Through)
		{
			const FVector CandidateVelXY(Candidate->GetVelocity().X, Candidate->GetVelocity().Y, 0.0f);
			TargetPoint += CandidateVelXY * FMath::Lerp(0.25f, 0.60f, Power01);
		}

		const FVector ToTargetXY(TargetPoint.X - PasserLoc.X, TargetPoint.Y - PasserLoc.Y, 0.0f);
		const float Dist = ToTargetXY.Size();
		if (Dist < MinPassDistanceCm || Dist > MaxPassDistanceCm)
		{
			continue;
		}

		const FVector DirToTarget = ToTargetXY / Dist;
		const float Alignment = FVector::DotProduct(ManualAimDir, DirToTarget);
		if (Alignment < CosThreshold)
		{
			continue;
		}

		// Pontuação combinando alinhamento angular (peso principal) e aderência à força escolhida
		const float AnglePenalty = (1.0f - Alignment) * 4000.0f;
		const float DistPenalty = FMath::Abs(Dist - DesiredDistCm) * 0.25f;
		const float Score = AnglePenalty + DistPenalty;

		if (Score < BestScore)
		{
			BestScore = Score;
			BestCandidate = Candidate;
			BestTargetPoint = TargetPoint;
		}
	}

	if (!BestCandidate)
	{
		return ManualAimDir;
	}

	const FVector TargetDir = FVector(BestTargetPoint.X - PasserLoc.X, BestTargetPoint.Y - PasserLoc.Y, 0.0f).GetSafeNormal();
	return FMath::Lerp(ManualAimDir, TargetDir, SemiAssistBlendWeight).GetSafeNormal2D();
}

void UKicksPassingComponent::Multicast_OnPassExecuted_Implementation(EKicksPassType PassType, float Power01)
{
	OnPassExecuted.Broadcast(PassType, Power01);
}
