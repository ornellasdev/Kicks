#include "Passing/KicksPassingComponent.h"
#include "Ball/KicksBall.h"
#include "Ball/KicksBallControlComponent.h"
#include "Characters/KicksAthleteCharacter.h"
#include "Characters/KicksAttributeComponent.h"
#include "Core/KicksGameState.h"
#include "Controllers/KicksTeamPlayerController.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "Kicks.h"
#include "Match/KicksRefereeManager.h"

UKicksPassingComponent::UKicksPassingComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	SetIsReplicatedByDefault(true);
}

void UKicksPassingComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UKicksPassingComponent, bIsCharging);
	DOREPLIFETIME(UKicksPassingComponent, CurrentPower01);
}

void UKicksPassingComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!bIsCharging || !GetOwner()->HasAuthority())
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

	AKicksAthleteCharacter* Receiver = nullptr;
	const FVector Target = FindPassTarget(Athlete, BallLoc, ManualDir, Request.PassType, Request.Power01, Receiver);
	const FVector AssistedDir = Receiver ? (Target - BallLoc).GetSafeNormal2D() : ManualDir;
	const float Range = Receiver ? FVector::Dist2D(BallLoc, Target) : 0.f;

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

	if (Receiver)
	{
		// Limita o erro lateral para manter a bola ao alcance do receptor.
		MaxErrorDeg = FMath::Min(MaxErrorDeg, FMath::RadiansToDegrees(FMath::Atan2(28.f, Range)));
	}
	const float YawErrorDeg = FMath::FRandRange(-MaxErrorDeg, MaxErrorDeg);
	FVector FinalDir = AssistedDir.RotateAngleAxis(YawErrorDeg, FVector::UpVector).GetSafeNormal2D();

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
		float SpinZ = SideSign * FMath::Lerp(1.f, 3.f, VisionCurveNorm) * Power01;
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
		SpinRad = FVector(0.0f, 0.0f, SideSign * FMath::Lerp(2.f, 4.f, VisionCurveNorm));
		break;
	}
	}

	if (Receiver)
	{
		// A distância compensa as perdas por arrasto. A carga controla a velocidade de chegada.
		const bool bCross = Request.PassType == EKicksPassType::Cross;
		// No gramado, parte do impulso inicial vira rotação antes do rolamento.
		const float RequiredSpeed = bCross
			? FMath::Sqrt(2.f * 340.f * Range) + Range * 0.18f
			: FMath::Sqrt(2.f * 480.f * Range) + Range * 0.325f;
		HorizontalSpeed = FMath::Max(HorizontalSpeed, RequiredSpeed * (0.93f + 0.34f * Power01));
		if (bCross)
		{
			const float Flight = FMath::Clamp(Range / HorizontalSpeed * (1.f + 0.00014f * Range), 0.38f, 2.1f);
			LoftSpeedZ = 0.55f * FMath::Abs(GetWorld()->GetGravityZ()) * Flight + 50.f / Flight;
			const float Bend = MatchBall->GetMagnusCoefficient() * SpinRad.Z * Flight * 0.42f;
			FinalDir = FinalDir.RotateAngleAxis(-FMath::RadiansToDegrees(Bend), FVector::UpVector);
		}
	}

	if (UKicksBallControlComponent* BallControl = Athlete->GetBallControlComponent())
	{
		BallControl->ReleaseBallControl();
	}

	const FVector LaunchVelocity = (FinalDir * HorizontalSpeed) + FVector(0.0f, 0.0f, LoftSpeedZ);
	MatchBall->ApplyKickImpulse(LaunchVelocity, SpinRad, Athlete, 0.22f, true);

	// Assistência de recepção: o receptor (IA ou humano sem mexer o analógico) vai ao encontro da bola.
	if (Receiver)
	{
		const float TravelSec = Range / FMath::Max(HorizontalSpeed, 1.f) * 1.8f;
		Receiver->SetIncomingPass(Target, GetWorld()->GetTimeSeconds() + FMath::Clamp(TravelSec + 0.8f, 1.0f, 4.0f),
			Request.PassType == EKicksPassType::Through);
	}
	UE_LOG(LogKicks, Log, TEXT("Passe %s carga=%.2f velocidade=%.0f cm/s alvo=%s distância=%.0f cm"),
		*UEnum::GetValueAsString(Request.PassType), Power01, HorizontalSpeed, *GetNameSafe(Receiver), Range);
	Multicast_OnPassExecuted(Request.PassType, Request.Power01);

	if (const UWorld* World = GetWorld())
	{
		if (AKicksGameState* KicksGS = World->GetGameState<AKicksGameState>())
		{
			KicksGS->RecordTeamPass(Athlete->GetTeamSide());
			if (Receiver && Athlete->IsHumanControlled())
			{
				for (auto It = World->GetPlayerControllerIterator(); It; ++It)
				{
					auto* PC = Cast<AKicksTeamPlayerController>(It->Get());
					if (PC && PC->GetActiveAthlete() == Athlete)
					{
						PC->SetActiveAthlete(Receiver);
						break;
					}
				}
			}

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

FVector UKicksPassingComponent::FindPassTarget(
	const AKicksAthleteCharacter* Passer,
	const FVector& BallLocation,
	const FVector& ManualAimDir,
	EKicksPassType PassType,
	float Power01,
	AKicksAthleteCharacter*& Receiver) const
{
	const UWorld* World = GetWorld();
	if (!World || !Passer || Passer->GetTeamSide() == EKicksTeamSide::None)
	{
		return FVector::ZeroVector;
	}

	TArray<AActor*> FoundAthletes;
	UGameplayStatics::GetAllActorsOfClass(World, AKicksAthleteCharacter::StaticClass(), FoundAthletes);

	const float HalfConeDeg = (PassType == EKicksPassType::Cross) ? CrossAssistHalfAngleDeg : AssistHalfAngleDeg;
	const float CosThreshold = FMath::Cos(FMath::DegreesToRadians(HalfConeDeg));


	Receiver = nullptr;
	float BestScore = TNumericLimits<float>::Max();
	FVector BestTargetPoint = FVector::ZeroVector;

	// Distância desejada aproximada pela barra de força (ajuda a distinguir passe curto de passe longo na mesma linha)
	const bool bShort = PassType == EKicksPassType::Short;
	const float DesiredDistCm = FMath::Lerp(bShort ? 250.f : 500.f, bShort ? 2800.f : MaxPassDistanceCm, Power01);

	for (AActor* Actor : FoundAthletes)
	{
		AKicksAthleteCharacter* Candidate = Cast<AKicksAthleteCharacter>(Actor);
		if (!Candidate || Candidate == Passer || Candidate->IsHidden() || Candidate->IsSentOff() || Candidate->IsGoalkeeper() || Candidate->GetTeamSide() != Passer->GetTeamSide())
		{
			continue;
		}

		const FVector TargetPoint = Candidate->GetActorLocation();
		const FVector ToTargetXY(TargetPoint.X - BallLocation.X, TargetPoint.Y - BallLocation.Y, 0.0f);
		const float Dist = ToTargetXY.Size();
		// Toque curto ainda acha o companheiro a até ~22 m; a força só desempata entre candidatos.
		const float MaxCandidateDist = FMath::Min(MaxPassDistanceCm, FMath::Max(DesiredDistCm * 1.6f + 850.f, bShort ? 2200.f : 2600.f));
		if (Dist < MinPassDistanceCm || Dist > MaxCandidateDist)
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
		const float AnglePenalty = (1.0f - Alignment) * 2400.f;
		const float DistPenalty = FMath::Abs(Dist - DesiredDistCm) * 0.65f;
		const float Score = AnglePenalty + DistPenalty;

		if (Score < BestScore)
		{
			BestScore = Score;
			Receiver = Candidate;
			BestTargetPoint = TargetPoint;
		}
	}

	if (!Receiver)
	{
		return FVector::ZeroVector;
	}

	const FVector Velocity = Receiver->GetVelocity().GetClampedToMaxSize2D(650.f);
	const float Distance = FVector::Dist2D(BallLocation, BestTargetPoint);
	const float LeadTime = FMath::Clamp(Distance / 2000.f, 0.1f, 0.55f);
	if (PassType == EKicksPassType::Through)
	{
		// Enfiada: a bola vai para o espaço à frente do receptor, na direção do gol adversário,
		// e o receptor arranca para ela (ver UKicksTacticalAIComponent / SetIncomingPass).
		const FVector AttackDir(Passer->GetTeamSide() == EKicksTeamSide::Away ? -1.f : 1.f, 0.f, 0.f);
		FVector Run = AttackDir * 0.6f + ManualAimDir * 0.4f;
		if (Velocity.Size2D() > 150.f)
		{
			Run += Velocity.GetSafeNormal2D() * 0.5f;
		}
		BestTargetPoint += Run.GetSafeNormal2D() * FMath::Lerp(ThroughLeadMinCm, ThroughLeadMaxCm, Power01);
	}
	else
	{
		BestTargetPoint += Velocity * LeadTime;
	}
	BestTargetPoint.X = FMath::Clamp(BestTargetPoint.X, -KicksPitchConstants::HalfLengthCm + 60.f, KicksPitchConstants::HalfLengthCm - 60.f);
	BestTargetPoint.Y = FMath::Clamp(BestTargetPoint.Y, -KicksPitchConstants::HalfWidthCm + 60.f, KicksPitchConstants::HalfWidthCm - 60.f);
	return BestTargetPoint;
}

void UKicksPassingComponent::Multicast_OnPassExecuted_Implementation(EKicksPassType PassType, float Power01)
{
	OnPassExecuted.Broadcast(PassType, Power01);
}
