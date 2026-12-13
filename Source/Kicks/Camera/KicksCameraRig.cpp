#include "Camera/KicksCameraRig.h"
#include "Camera/CameraComponent.h"

AKicksCameraRig::AKicksCameraRig()
{
	PrimaryActorTick.bCanEverTick = true;

	RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	SetRootComponent(RootScene);

	CameraComponent = CreateDefaultSubobject<UCameraComponent>(TEXT("CameraComponent"));
	CameraComponent->SetupAttachment(RootScene);
	CameraComponent->FieldOfView = 52.0f;
}

void AKicksCameraRig::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	FVector DesiredLocation;
	FVector LookAtTarget;
	float DesiredFOV;
	float InterpSpeed;
	ComputeCameraPose(DesiredLocation, LookAtTarget, DesiredFOV, InterpSpeed);

	const FVector NewLocation = FMath::VInterpTo(GetActorLocation(), DesiredLocation, DeltaTime, InterpSpeed);
	SetActorLocation(NewLocation);

	const FRotator DesiredRotation = (LookAtTarget - NewLocation).Rotation();
	SetActorRotation(FMath::RInterpTo(GetActorRotation(), DesiredRotation, DeltaTime, InterpSpeed));

	if (CameraComponent)
	{
		CameraComponent->SetFieldOfView(FMath::FInterpTo(CameraComponent->FieldOfView, DesiredFOV, DeltaTime, InterpSpeed));
	}
}

void AKicksCameraRig::SnapToTargets()
{
	FVector DesiredLocation;
	FVector LookAtTarget;
	float DesiredFOV;
	float InterpSpeed;
	ComputeCameraPose(DesiredLocation, LookAtTarget, DesiredFOV, InterpSpeed);

	SetActorLocation(DesiredLocation);
	SetActorRotation((LookAtTarget - DesiredLocation).Rotation());

	if (CameraComponent)
	{
		CameraComponent->SetFieldOfView(DesiredFOV);
	}
}

void AKicksCameraRig::ComputeCameraPose(FVector& OutLocation, FVector& OutLookAt, float& OutFOV, float& OutInterpSpeed) const
{
	const FVector FocusPoint = ComputeFocusPoint();

	// Limita o foco dentro dos limites do campo oficial para manter leitura limpa
	const float MaxX = FMath::Max(0.0f, KicksPitchConstants::HalfLengthCm - PitchBoundsPaddingCm);
	const float MaxY = FMath::Max(0.0f, KicksPitchConstants::HalfWidthCm - PitchBoundsPaddingCm);

	const FVector ClampedFocus(
		FMath::Clamp(FocusPoint.X, -MaxX, MaxX),
		FMath::Clamp(FocusPoint.Y, -MaxY, MaxY),
		0.0f
	);

	OutLocation = GetActorLocation();
	OutLookAt = ClampedFocus;
	OutFOV = DefaultWideFOV;
	OutInterpSpeed = FollowInterpSpeed;

	switch (CameraMode)
	{
	case EKicksCameraMode::Broadcast:
	{
		// Câmera de transmissão esports/TV em cabine elevada com leve pan e zoom dinâmico nas áreas
		OutLocation = FVector(
			ClampedFocus.X * BroadcastPanFactorX,
			-BroadcastSidelineOffsetCm,
			BroadcastHeightCm
		);
		OutLookAt = FVector(ClampedFocus.X, ClampedFocus.Y, 60.0f);

		const float BoxThresholdX = FMath::Max(1.0f, KicksPitchConstants::HalfLengthCm - KicksPitchConstants::PenaltyAreaLengthCm);
		const float PenaltyAlpha = FMath::Clamp(FMath::Abs(FocusPoint.X) / BoxThresholdX, 0.0f, 1.0f);
		OutFOV = FMath::Lerp(BroadcastMidfieldFOV, BroadcastPenaltyBoxFOV, PenaltyAlpha);
		OutInterpSpeed = FMath::Max(2.5f, FollowInterpSpeed * 0.75f);
		break;
	}

	case EKicksCameraMode::ProThirdPerson:
	{
		// Câmera Pro em 3ª pessoa (Espectador focado no atleta e base para o Kicks Clubs v2.0)
		AActor* FollowedActor = SecondaryTarget.IsValid() ? SecondaryTarget.Get() : PrimaryTarget.Get();
		const FVector AthleteLoc = FollowedActor ? FollowedActor->GetActorLocation() : FVector::ZeroVector;

		FVector ViewAxis = FVector::ForwardVector;
		if (FollowedActor && PrimaryTarget.IsValid() && PrimaryTarget.Get() != FollowedActor)
		{
			const FVector ToBall = (PrimaryTarget->GetActorLocation() - AthleteLoc).GetSafeNormal2D();
			if (!ToBall.IsNearlyZero())
			{
				ViewAxis = ToBall;
			}
			else
			{
				ViewAxis = FollowedActor->GetActorForwardVector().GetSafeNormal2D();
			}
		}
		else if (FollowedActor)
		{
			const FVector ActorForward = FollowedActor->GetActorForwardVector().GetSafeNormal2D();
			if (!ActorForward.IsNearlyZero())
			{
				ViewAxis = ActorForward;
			}
		}

		OutLocation = AthleteLoc - (ViewAxis * ProFollowDistanceCm) + FVector(0.0f, 0.0f, ProHeightOffsetCm);
		OutLookAt = AthleteLoc + (ViewAxis * 400.0f) + FVector(0.0f, 0.0f, 90.0f);
		OutFOV = ProFOV;
		OutInterpSpeed = FMath::Max(FollowInterpSpeed, 8.5f);
		break;
	}

	case EKicksCameraMode::CompetitiveWide:
	default:
	{
		// Câmera competitiva posicionada na lateral (-Y) olhando para o campo (+Y)
		OutLocation = FVector(
			ClampedFocus.X,
			ClampedFocus.Y - SidelineOffsetCm,
			HeightCm
		);
		OutLookAt = ClampedFocus;
		OutFOV = DefaultWideFOV;
		break;
	}
	}
}

FVector AKicksCameraRig::ComputeFocusPoint() const
{
	const bool bHasPrimary = PrimaryTarget.IsValid();
	const bool bHasSecondary = SecondaryTarget.IsValid();

	if (bHasPrimary && bHasSecondary)
	{
		return FMath::Lerp(SecondaryTarget->GetActorLocation(), PrimaryTarget->GetActorLocation(), PrimaryTargetWeight);
	}
	if (bHasPrimary)
	{
		return PrimaryTarget->GetActorLocation();
	}
	if (bHasSecondary)
	{
		return SecondaryTarget->GetActorLocation();
	}

	return FVector::ZeroVector;
}
