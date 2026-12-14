#include "Camera/KicksCameraRig.h"
#include "Camera/CameraComponent.h"
#include "Core/KicksTrainingGameMode.h"
#include "Engine/World.h"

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
	FVector FocusPoint = ComputeFocusPoint();
	const bool bTraining = CameraMode == EKicksCameraMode::CompetitiveWide && GetWorld()
		&& GetWorld()->GetAuthGameMode<AKicksTrainingGameMode>();
	if (bTraining && PrimaryTarget.IsValid() && SecondaryTarget.IsValid())
	{
		// Enquadra a finalização e reduz o avanço da câmera quando a bola se afasta.
		const FVector Ball = PrimaryTarget->GetActorLocation();
		const FVector Attacker = SecondaryTarget->GetActorLocation();
		const float Lead = FMath::GetMappedRangeValueClamped(FVector2D(150, 2800), FVector2D(1, 0), FVector::Dist2D(Ball, Attacker));
		FocusPoint = (Ball + Attacker) * 0.5;
		FocusPoint.X += Lead * FMath::Clamp((KicksPitchConstants::HalfLengthCm - FocusPoint.X) * 0.55, 0.0, 1250.0);
		FocusPoint.Y *= 1.0 - 0.35 * Lead;
	}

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
			BroadcastSidelineOffsetCm,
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
		// Câmera competitiva posicionada na lateral (+Y) olhando para o campo (-Y)
		OutLocation = FVector(
			ClampedFocus.X,
			ClampedFocus.Y + SidelineOffsetCm,
			HeightCm
		);
		OutLookAt = ClampedFocus;
		OutFOV = bTraining ? FMath::Max(DefaultWideFOV, 63.0f) : DefaultWideFOV;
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
