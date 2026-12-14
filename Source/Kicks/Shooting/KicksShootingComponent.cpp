#include "Shooting/KicksShootingComponent.h"
#include "Kicks.h"
#include "Ball/KicksBall.h"
#include "Ball/KicksBallControlComponent.h"
#include "Characters/KicksAthleteCharacter.h"
#include "Characters/KicksAttributeComponent.h"
#include "Core/KicksGameState.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"
#include "Networking/KicksNetStatics.h"

UKicksShootingComponent::UKicksShootingComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	SetIsReplicatedByDefault(true);
}

void UKicksShootingComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(UKicksShootingComponent, ShotState);
}

void UKicksShootingComponent::OnRep_ShotState()
{
	CurrentPower01 = 0.f;
	WindUpRemaining = ShotState == EKicksShotState::WindUp ? ShotWindUpDurationSec : 0.f;
}

void UKicksShootingComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// O HUD também avança no cliente. Só o servidor muda a fase e aplica o chute.
	const bool bAuthority = GetOwner() && GetOwner()->HasAuthority();

	if (bAuthority && IsChargingOrWindingUp() && !CanStrike())
	{
		AbortShot();
		return;
	}

	if (ShotState == EKicksShotState::Charging)
	{
		CurrentPower01 = FMath::Clamp(CurrentPower01 + (ChargeRatePerSecond * DeltaTime), 0.0f, 1.0f);
		OnShotChargeChanged.Broadcast(CurrentPower01, true);

		if (bAuthority && CurrentPower01 >= 1.0f)
		{
			ReleaseShotCharge();
		}
		return;
	}

	if (ShotState == EKicksShotState::WindUp)
	{
		WindUpRemaining = FMath::Max(0.f, WindUpRemaining - DeltaTime);
		if (bAuthority && WindUpRemaining <= 0.0f)
		{
			FKicksShotRequest Request;
			Request.AimDirection = LockedAimDirection;
			Request.Power01 = LockedPower01;
			Request.ShotType = PendingShotType;
			Request.TimingResult = PendingTimingResult;

			ShotState = EKicksShotState::Idle;
			CurrentPower01 = 0.0f;
			WindUpRemaining = 0.0f;
			bTimingAttempted = false;

			ExecuteShot(Request);
		}
	}
}

bool UKicksShootingComponent::CanStrike() const
{
	const auto* Athlete = Cast<AKicksAthleteCharacter>(GetOwner());
	const auto* Ball = ResolveMatchBall();
	if (!Athlete || !Athlete->HasAuthority() || !Athlete->HasBallControl() || !Ball || Ball->GetCurrentControllerAthlete() != Athlete)
	{
		return false;
	}
	const FVector Offset = Ball->GetActorLocation() - Athlete->GetActorLocation();
	return Offset.Size2D() <= StrikeRadiusCm && FMath::Abs(Offset.Z) <= 125.f;
}

void UKicksShootingComponent::BeginShotCharge(EKicksShotType ShotType, float HalfRttCompensationSec)
{
	if (!CanStrike()) return;

	if (ShotState == EKicksShotState::WindUp)
	{
		if (!bTimingAttempted)
		{
			EvaluateSecondTapTiming(HalfRttCompensationSec);
		}
		return;
	}

	if (ShotState != EKicksShotState::Idle)
	{
		return;
	}

	PendingShotType = ShotType;
	PendingTimingResult = EKicksTimingResult::None;
	CurrentPower01 = 0.0f;
	bTimingAttempted = false;
	ShotState = EKicksShotState::Charging;
	OnShotChargeChanged.Broadcast(CurrentPower01, true);
}

void UKicksShootingComponent::ReleaseShotCharge()
{
	if (ShotState != EKicksShotState::Charging)
	{
		return;
	}

	if (!CanStrike())
	{
		AbortShot();
		return;
	}
	LockedPower01 = FMath::Clamp(CurrentPower01, 0.12f, 1.0f);
	CurrentPower01 = 0.0f;
	OnShotChargeChanged.Broadcast(LockedPower01, false);

	AKicksAthleteCharacter* Athlete = Cast<AKicksAthleteCharacter>(GetOwner());
	FVector AimDir = Athlete ? Athlete->GetLastMoveIntentWorld().GetSafeNormal2D() : FVector::ForwardVector;
	if (AimDir.IsNearlyZero() && Athlete)
	{
		AimDir = Athlete->GetActorForwardVector().GetSafeNormal2D();
	}
	if (AimDir.IsNearlyZero())
	{
		AimDir = FVector::ForwardVector;
	}

	// Sem direção no analógico, use o canto oposto, não a última rotação do corpo.
	LockedAimDirection = Athlete && Athlete->IsHumanControlled() && PendingShotType != EKicksShotType::Chip
		? Athlete->GetLastMoveIntentWorld().GetSafeNormal2D() : AimDir;
	WindUpRemaining = ShotWindUpDurationSec;
	bTimingAttempted = false;
	PendingTimingResult = EKicksTimingResult::None;
	ShotState = EKicksShotState::WindUp;
	if (Athlete && Athlete->HasAuthority())
	{
		Athlete->Multicast_SetShotWindUp(true, ShotWindUpDurationSec);
	}
}

void UKicksShootingComponent::CancelShot()
{
	if (ShotState == EKicksShotState::Idle)
	{
		return;
	}

	if (ShotState == EKicksShotState::WindUp && WindUpRemaining <= MinCancelWindowRemainingSec)
	{
		return;
	}

	AbortShot();
}

void UKicksShootingComponent::AbortShot()
{
	if (!IsChargingOrWindingUp()) return;
	if (ShotState == EKicksShotState::WindUp)
	{
		if (auto* Athlete = Cast<AKicksAthleteCharacter>(GetOwner()); Athlete && Athlete->HasAuthority())
		{
			Athlete->Multicast_SetShotWindUp(false, 0.f);
		}
	}
	ShotState = EKicksShotState::Idle;
	CurrentPower01 = 0.0f;
	LockedPower01 = 0.0f;
	WindUpRemaining = 0.0f;
	bTimingAttempted = false;
	PendingTimingResult = EKicksTimingResult::None;
	OnShotChargeChanged.Broadcast(0.0f, false);
}

float UKicksShootingComponent::GetPerfectTimingHalfWindowSec() const
{
	const AKicksAthleteCharacter* Athlete = Cast<AKicksAthleteCharacter>(GetOwner());
	const UKicksAttributeComponent* AttrComp = Athlete ? Athlete->GetAttributeComponent() : nullptr;
	const bool bColdBlooded = AttrComp && AttrComp->HasPlayStyle(EKicksPlayStyle::ColdBlooded);
	return bColdBlooded ? ColdBloodedPerfectHalfWindowSec : PerfectTimingHalfWindowSec;
}

void UKicksShootingComponent::EvaluateSecondTapTiming(float HalfRttCompensationSec)
{
	bTimingAttempted = true;

	const AKicksAthleteCharacter* Athlete = Cast<AKicksAthleteCharacter>(GetOwner());
	const UKicksAttributeComponent* AttrComp = Athlete ? Athlete->GetAttributeComponent() : nullptr;
	const bool bColdBlooded = AttrComp && AttrComp->HasPlayStyle(EKicksPlayStyle::ColdBlooded);

	const float PerfectHalfWindow = bColdBlooded ? ColdBloodedPerfectHalfWindowSec : PerfectTimingHalfWindowSec;
	const float DeltaToImpact = UKicksNetStatics::ComputeCompensatedTimingDeltaSec(WindUpRemaining, HalfRttCompensationSec);

	if (DeltaToImpact <= PerfectHalfWindow)
	{
		PendingTimingResult = EKicksTimingResult::GreenPerfect;
	}
	else if (DeltaToImpact <= OkTimingHalfWindowSec)
	{
		PendingTimingResult = EKicksTimingResult::YellowOk;
	}
	else
	{
		PendingTimingResult = EKicksTimingResult::RedMistimed;
	}
}

void UKicksShootingComponent::ExecuteShot(const FKicksShotRequest& Request)
{
	AKicksAthleteCharacter* Athlete = Cast<AKicksAthleteCharacter>(GetOwner());
	if (!Athlete || !Athlete->HasAuthority())
	{
		return;
	}

	AKicksBall* MatchBall = ResolveMatchBall();
	if (!MatchBall)
	{
		OnShotChargeChanged.Broadcast(0.0f, false);
		return;
	}

	const FVector BallLoc = MatchBall->GetActorLocation();
	const bool bAssisted = Athlete->IsHumanControlled() && Request.ShotType != EKicksShotType::Chip;
	const float AttackSign = Athlete->GetTeamSide() == EKicksTeamSide::Away ? -1.f : 1.f;
	const float GoalX = AttackSign * KicksPitchConstants::HalfLengthCm;
	FVector AimDir = Request.AimDirection.GetSafeNormal2D();
	float TargetY = 0.f;
	if (bAssisted)
	{
		// O eixo lateral escolhe o canto mesmo em uma corrida diagonal ou de costas.
		const float Side = FMath::Abs(AimDir.Y) > 0.15f ? FMath::Clamp(float(AimDir.Y) * 1.45f, -1.f, 1.f)
			: (BallLoc.Y > 0.f ? -1.f : 1.f);
		TargetY = Side * (Request.ShotType == EKicksShotType::Finesse ? 254.f : 204.f);
		AimDir = (FVector(GoalX, TargetY, 0) - BallLoc).GetSafeNormal2D();
	}
	else if (AimDir.IsNearlyZero())
	{
		AimDir = Athlete->GetActorForwardVector().GetSafeNormal2D();
	}

	const UKicksAttributeComponent* AttrComp = Athlete->GetAttributeComponent();
	const float FinishingNorm = AttrComp ? AttrComp->GetNormalizedFinishing() : 0.5f;
	const float ShotPowerNorm = AttrComp ? AttrComp->GetNormalizedShotPower() : 0.5f;
	const float ComposureNorm = AttrComp ? AttrComp->GetNormalizedComposureLongShots() : 0.5f;
	const float VisionCurveNorm = AttrComp ? AttrComp->GetNormalizedVisionCurve() : 0.5f;
	const float WeakFootMult = AttrComp ? AttrComp->GetWeakFootMultiplier() : 0.85f;
	const bool bFinessePlayStyle = AttrComp && AttrComp->HasPlayStyle(EKicksPlayStyle::FinesseShot);

	// Postura corporal + Timing (3 zonas)
	const FVector BodyForward = Athlete->GetActorForwardVector().GetSafeNormal2D();
	const float PostureAlignment = FMath::Clamp((FVector::DotProduct(BodyForward, AimDir) + 1.0f) * 0.5f, 0.0f, 1.0f);

	float TimingSpeedMult = 1.0f;
	float TimingSpinMult = 1.0f;
	float TimingErrorMult = 1.0f;

	switch (Request.TimingResult)
	{
	case EKicksTimingResult::GreenPerfect:
		TimingSpeedMult = GreenSpeedMult;
		TimingSpinMult = GreenSpinMult;
		TimingErrorMult = GreenAimErrorMult;
		break;
	case EKicksTimingResult::YellowOk:
		TimingSpeedMult = YellowSpeedMult;
		TimingErrorMult = YellowAimErrorMult;
		break;
	case EKicksTimingResult::RedMistimed:
		TimingSpeedMult = RedSpeedMult;
		TimingErrorMult = RedAimErrorMult;
		break;
	case EKicksTimingResult::None:
	default:
		break;
	}

	const float AccuracySkill = FMath::Lerp(FinishingNorm, ComposureNorm, 0.35f);
	const float MaxErrorDeg = FMath::Lerp(MaxAimErrorDegWorstFinisher, MaxAimErrorDegBestFinisher, AccuracySkill)
		* FMath::Lerp(1.70f, 0.75f, PostureAlignment)
		* FMath::Lerp(1.30f, 0.90f, WeakFootMult)
		* TimingErrorMult;

	// Limite a dispersão em centímetros na linha do gol em vez de amplificá-la com a distância.
	float YawErrorDeg;
	FVector FinalDir;
	if (bAssisted)
	{
		const float Spread = FMath::Min(70.f * TimingErrorMult, MaxErrorDeg * 10.f);
		TargetY += FMath::FRandRange(-Spread, Spread);
		FinalDir = (FVector(GoalX, TargetY, 0) - BallLoc).GetSafeNormal2D();
		YawErrorDeg = FMath::FindDeltaAngleDegrees(AimDir.Rotation().Yaw, FinalDir.Rotation().Yaw);
	}
	else
	{
		YawErrorDeg = FMath::FRandRange(-MaxErrorDeg, MaxErrorDeg);
		FinalDir = AimDir.RotateAngleAxis(YawErrorDeg, FVector::UpVector).GetSafeNormal2D();
	}

	const float Power01 = FMath::Clamp(Request.Power01, 0.12f, 1.0f);
	const float PowerAttrMult = FMath::Lerp(0.88f, 1.12f, ShotPowerNorm) * FMath::Lerp(0.85f, 1.0f, WeakFootMult);

	float HorizontalSpeed = 0.0f;
	float LoftSpeedZ = 0.0f;
	FVector SpinRad = FVector::ZeroVector;

	switch (Request.ShotType)
	{
	case EKicksShotType::Finesse:
	{
		HorizontalSpeed = FMath::Lerp(FinesseMinSpeed, FinesseMaxSpeed, Power01) * PowerAttrMult * TimingSpeedMult;
		LoftSpeedZ = FMath::Lerp(FinesseMinLoftZ, FinesseMaxLoftZ, Power01);
		const float SideSign = (FVector::CrossProduct(BodyForward, FinalDir).Z >= 0.0f) ? 1.0f : -1.0f;
		float SpinZ = SideSign * FMath::Lerp(FinesseMinSpinRad, FinesseMaxSpinRad, VisionCurveNorm) * TimingSpinMult;
		if (bFinessePlayStyle)
		{
			SpinZ *= 1.25f;
		}
		SpinRad = FVector(0.0f, 0.0f, SpinZ);
		break;
	}

	case EKicksShotType::Chip:
	{
		HorizontalSpeed = FMath::Lerp(ChipMinSpeed, ChipMaxSpeed, Power01) * TimingSpeedMult;
		LoftSpeedZ = FMath::Lerp(ChipMinLoftZ, ChipMaxLoftZ, Power01);
		const FVector LeftAxis = FVector::CrossProduct(FVector::UpVector, FinalDir).GetSafeNormal();
		SpinRad = LeftAxis * (-ChipBackspinRad * TimingSpinMult);
		break;
	}

	case EKicksShotType::Standard:
	default:
	{
		HorizontalSpeed = FMath::Lerp(StandardMinSpeed, StandardMaxSpeed, Power01) * PowerAttrMult * TimingSpeedMult;
		LoftSpeedZ = FMath::Lerp(StandardMinLoftZ, StandardMaxLoftZ, Power01);
		break;
	}
	}

	if (bAssisted)
	{
		const float Distance = FVector::Dist2D(BallLoc, FVector(GoalX, TargetY, 0));
		const float Travel = Distance / FMath::Max(HorizontalSpeed, 1.f);
		// Compensação parcial de queda e arrasto. A bola continua sujeita à física após sair do pé.
		LoftSpeedZ = FMath::Clamp(0.55f * FMath::Abs(GetWorld()->GetGravityZ()) * Travel
			+ (55.f + 74.f * Power01) / FMath::Max(Travel, 0.35f), 230.f, 585.f);
		if (Request.ShotType == EKicksShotType::Finesse)
		{
			// Limite o arco e aponte inicialmente para dentro, compensando a curva de Magnus.
			const float AirTime = FMath::Min(Travel, 1.05f);
			const float Spin = FMath::Min(float(FMath::Abs(SpinRad.Z)) * 0.22f, 7.5f);
			SpinRad.Z = FMath::Sign(AttackSign * TargetY) * Spin;
			const float Bend = MatchBall->GetMagnusCoefficient() * SpinRad.Z * AirTime * 0.49f;
			FinalDir = FinalDir.RotateAngleAxis(-FMath::RadiansToDegrees(Bend), FVector::UpVector);
		}
	}

	if (UKicksBallControlComponent* BallControl = Athlete->GetBallControlComponent())
	{
		BallControl->ReleaseBallControl();
	}

	const FVector LaunchVelocity = (FinalDir * HorizontalSpeed) + FVector(0.0f, 0.0f, LoftSpeedZ);
	MatchBall->ApplyKickImpulse(LaunchVelocity, SpinRad, Athlete, 0.25f, true);

	UE_LOG(LogKicks, Log, TEXT("Chute: %s tipo=%s timing=%s forca=%.2f velocidade=%.0f cm/s erro=%.1f graus"),
		*Athlete->GetAthleteDisplayName(),
		*UEnum::GetValueAsString(Request.ShotType),
		*UEnum::GetValueAsString(Request.TimingResult),
		Power01,
		LaunchVelocity.Size(),
		YawErrorDeg);

	if (const UWorld* World = GetWorld())
	{
		if (AKicksGameState* KicksGS = World->GetGameState<AKicksGameState>())
		{
			KicksGS->RecordTeamShot(Athlete->GetTeamSide());
		}
	}

	Multicast_OnShotExecuted(Request.ShotType, Request.TimingResult, Power01);
}

void UKicksShootingComponent::Multicast_OnShotExecuted_Implementation(EKicksShotType ShotType, EKicksTimingResult TimingResult, float FinalPower01)
{
	OnShotExecuted.Broadcast(ShotType, TimingResult, FinalPower01);
}

AKicksBall* UKicksShootingComponent::ResolveMatchBall() const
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
