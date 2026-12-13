#include "Match/KicksGoalVolume.h"
#include "Ball/KicksBall.h"
#include "Components/BoxComponent.h"
#include "Core/KicksGameMode.h"
#include "Core/KicksGameState.h"
#include "Engine/World.h"

AKicksGoalVolume::AKicksGoalVolume()
{
	PrimaryActorTick.bCanEverTick = true;

	GoalTrigger = CreateDefaultSubobject<UBoxComponent>(TEXT("GoalTrigger"));
	GoalTrigger->InitBoxExtent(FVector(120.0f, KicksPitchConstants::GoalWidthCm * 0.5f, KicksPitchConstants::GoalHeightCm * 0.5f));
	GoalTrigger->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	GoalTrigger->SetGenerateOverlapEvents(true);
	SetRootComponent(GoalTrigger);
}

void AKicksGoalVolume::ConfigureForTeamSide(EKicksTeamSide NewDefendingTeamSide)
{
	DefendingTeamSide = NewDefendingTeamSide;

	const float BoxHalfDepth = GoalTrigger ? GoalTrigger->GetUnscaledBoxExtent().X : 120.0f;
	const float BoxHalfHeight = GoalTrigger ? GoalTrigger->GetUnscaledBoxExtent().Z : (KicksPitchConstants::GoalHeightCm * 0.5f);

	if (DefendingTeamSide == EKicksTeamSide::Home)
	{
		GoalLineX = -KicksPitchConstants::HalfLengthCm;
		SetActorLocation(FVector(GoalLineX - BoxHalfDepth, 0.0f, BoxHalfHeight));
	}
	else
	{
		GoalLineX = KicksPitchConstants::HalfLengthCm;
		SetActorLocation(FVector(GoalLineX + BoxHalfDepth, 0.0f, BoxHalfHeight));
	}
}

void AKicksGoalVolume::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!HasAuthority())
	{
		return;
	}

	const UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const AKicksGameState* KicksGS = World->GetGameState<AKicksGameState>();
	if (!KicksGS || KicksGS->GetMatchPhase() != EKicksMatchPhase::Playing)
	{
		return;
	}

	AKicksBall* MatchBall = KicksGS->GetMatchBall();
	if (!MatchBall)
	{
		return;
	}

	const FVector BallLoc = MatchBall->GetActorLocation();
	const bool bWithinPosts = FMath::Abs(BallLoc.Y) <= (KicksPitchConstants::GoalWidthCm * 0.5f);
	const bool bUnderCrossbar = BallLoc.Z >= -10.0f && BallLoc.Z <= KicksPitchConstants::GoalHeightCm;
	if (!bWithinPosts || !bUnderCrossbar)
	{
		return;
	}

	// Regra oficial da linha do gol: a circunferência inteira da bola ultrapassou a linha
	const bool bCrossedGoalLine = (DefendingTeamSide == EKicksTeamSide::Home)
		? (BallLoc.X <= (GoalLineX - KicksPitchConstants::BallRadiusCm))
		: (BallLoc.X >= (GoalLineX + KicksPitchConstants::BallRadiusCm));

	if (!bCrossedGoalLine)
	{
		return;
	}

	if (AKicksGameMode* KicksGM = World->GetAuthGameMode<AKicksGameMode>())
	{
		const EKicksTeamSide ScoringTeam = (DefendingTeamSide == EKicksTeamSide::Home)
			? EKicksTeamSide::Away
			: EKicksTeamSide::Home;

		KicksGM->RegisterGoalScored(ScoringTeam, MatchBall->GetLastTouchAthlete());
	}
}
