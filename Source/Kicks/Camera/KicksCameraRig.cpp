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

	// Câmera competitiva posicionada na lateral (-Y) olhando para o campo (+Y)
	const FVector DesiredLocation(
		ClampedFocus.X,
		ClampedFocus.Y - SidelineOffsetCm,
		HeightCm
	);

	const FVector NewLocation = FMath::VInterpTo(GetActorLocation(), DesiredLocation, DeltaTime, FollowInterpSpeed);
	SetActorLocation(NewLocation);

	const FRotator DesiredRotation = (ClampedFocus - NewLocation).Rotation();
	SetActorRotation(FMath::RInterpTo(GetActorRotation(), DesiredRotation, DeltaTime, FollowInterpSpeed));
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
