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

	const FVector FocusPoint = ComputeFocusPoint();

	// Limita o foco dentro dos limites do campo oficial para manter leitura limpa
	const float MaxX = FMath::Max(0.0f, KicksPitchConstants::HalfLengthCm - PitchBoundsPaddingCm);
	const float MaxY = FMath::Max(0.0f, KicksPitchConstants::HalfWidthCm - PitchBoundsPaddingCm);

	const FVector ClampedFocus(
		FMath::Clamp(FocusPoint.X, -MaxX, MaxX),
		FMath::Clamp(FocusPoint.Y, -MaxY, MaxY),
		0.0f
	);

	FVector DesiredLocation = GetActorLocation();
	FVector LookAtTarget = ClampedFocus;
	float DesiredFOV = DefaultWideFOV;
	float InterpSpeed = FollowInterpSpeed;

	switch (CameraMode)
	{
	case EKicksCameraMode::Broadcast:
	{
		// Câmera de transmissão esports/TV em cabine elevada com leve pan e zoom dinâmico nas áreas
		DesiredLocation = FVector(
			ClampedFocus.X * BroadcastPanFactorX,
			-BroadcastSidelineOffsetCm,
			BroadcastHeightCm
		);
		LookAtTarget = FVector(ClampedFocus.X, ClampedFocus.Y, 60.0f);

		const float BoxThresholdX = FMath::Max(1.0f, KicksPitchConstants::HalfLengthCm - KicksPitchConstants::PenaltyAreaLengthCm);
		const float PenaltyAlpha = FMath::Clamp(FMath::Abs(FocusPoint.X) / BoxThresholdX, 0.0f, 1.0f);
		DesiredFOV = FMath::Lerp(BroadcastMidfieldFOV, BroadcastPenaltyBoxFOV, PenaltyAlpha);
		InterpSpeed = FMath::Max(2.5f, FollowInterpSpeed * 0.75f);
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

		DesiredLocation = AthleteLoc - (ViewAxis * ProFollowDistanceCm) + FVector(0.0f, 0.0f, ProHeightOffsetCm);
		LookAtTarget = AthleteLoc + (ViewAxis * 400.0f) + FVector(0.0f, 0.0f, 90.0f);
		DesiredFOV = ProFOV;
		InterpSpeed = FMath::Max(FollowInterpSpeed, 8.5f);
		break;
	}

	case EKicksCameraMode::CompetitiveWide:
	default:
	{
		// Câmera competitiva posicionada na lateral (-Y) olhando para o campo (+Y)
		DesiredLocation = FVector(
			ClampedFocus.X,
			ClampedFocus.Y - SidelineOffsetCm,
			HeightCm
		);
		LookAtTarget = ClampedFocus;
		DesiredFOV = DefaultWideFOV;
		break;
	}
	}

	const FVector NewLocation = FMath::VInterpTo(GetActorLocation(), DesiredLocation, DeltaTime, InterpSpeed);
	SetActorLocation(NewLocation);

	const FRotator DesiredRotation = (LookAtTarget - NewLocation).Rotation();
	SetActorRotation(FMath::RInterpTo(GetActorRotation(), DesiredRotation, DeltaTime, InterpSpeed));

	if (CameraComponent)
	{
		CameraComponent->SetFieldOfView(FMath::FInterpTo(CameraComponent->FieldOfView, DesiredFOV, DeltaTime, InterpSpeed));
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
