#include "UI/KicksRadarWidget.h"
#include "Ball/KicksBall.h"
#include "Characters/KicksAthleteCharacter.h"
#include "Core/KicksGameState.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"

TArray<FKicksRadarBlip> UKicksRadarWidget::GatherRadarBlips() const
{
	TArray<FKicksRadarBlip> Blips;

	const UWorld* World = GetWorld();
	if (!World)
	{
		return Blips;
	}

	auto NormalizePitchLocation = [](const FVector& WorldLoc) -> FVector2D
	{
		const float NormX = FMath::Clamp((WorldLoc.X + KicksPitchConstants::HalfLengthCm) / KicksPitchConstants::PitchLengthCm, 0.0f, 1.0f);
		const float NormY = FMath::Clamp((WorldLoc.Y + KicksPitchConstants::HalfWidthCm) / KicksPitchConstants::PitchWidthCm, 0.0f, 1.0f);
		return FVector2D(NormX, NormY);
	};

	TArray<AActor*> FoundAthletes;
	UGameplayStatics::GetAllActorsOfClass(World, AKicksAthleteCharacter::StaticClass(), FoundAthletes);
	Blips.Reserve(FoundAthletes.Num() + 1);

	for (AActor* Actor : FoundAthletes)
	{
		const AKicksAthleteCharacter* Athlete = Cast<AKicksAthleteCharacter>(Actor);
		if (!Athlete || Athlete->IsSentOff())
		{
			continue;
		}

		FKicksRadarBlip Blip;
		Blip.NormalizedPitchPos = NormalizePitchLocation(Athlete->GetActorLocation());
		Blip.TeamSide = Athlete->GetTeamSide();
		Blip.bIsBall = false;
		Blip.bIsActiveHuman = Athlete->IsHumanControlled();
		Blips.Add(Blip);
	}

	if (const AKicksGameState* KicksGS = World->GetGameState<AKicksGameState>())
	{
		if (const AKicksBall* MatchBall = KicksGS->GetMatchBall())
		{
			FKicksRadarBlip BallBlip;
			BallBlip.NormalizedPitchPos = NormalizePitchLocation(MatchBall->GetActorLocation());
			BallBlip.TeamSide = EKicksTeamSide::None;
			BallBlip.bIsBall = true;
			BallBlip.bIsActiveHuman = false;
			Blips.Add(BallBlip);
		}
	}

	return Blips;
}
