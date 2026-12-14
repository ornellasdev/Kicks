#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Ball/KicksBall.h"
#include "Ball/KicksBallControlComponent.h"
#include "Components/SphereComponent.h"
#include "Match/KicksTrainingChallengeComponent.h"
#include "Characters/KicksAthleteCharacter.h"
#include "Controllers/KicksTeamPlayerController.h"
#include "Core/KicksGameState.h"
#include "Core/KicksTrainingGameMode.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Tactics/KicksTeamManager.h"
#include "Tests/AutomationCommon.h"

// Run in standalone -game on the corresponding map.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKicksTrainingLoop, "Kicks.Gameplay.Training",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FKicksTrainingLoop::RunTest(const FString& Parameters)
{
	UWorld* World = GEngine->GetCurrentPlayWorld();
	auto* GM = World ? World->GetAuthGameMode<AKicksTrainingGameMode>() : nullptr;
	auto* GS = World ? World->GetGameState<AKicksGameState>() : nullptr;
	auto* PC = World ? Cast<AKicksTeamPlayerController>(World->GetFirstPlayerController()) : nullptr;
	if (!GM || !GS || !PC || !GS->GetMatchBall() || !GM->GetTrainingAttacker() || !GM->GetTrainingGoalkeeper())
	{
		AddError(TEXT("Training actors missing"));
		return false;
	}
	auto* Athlete = GM->GetTrainingAttacker();
	auto* Ball = GS->GetMatchBall();
	TestTrue(TEXT("Player controls attacker"), PC->GetActiveAthlete() == Athlete);
	TestTrue(TEXT("Attacker starts at 24m"), FMath::IsNearlyEqual(Athlete->GetActorLocation().X, 2850.0, 5.0));
	TestTrue(TEXT("Initial possession"), Athlete->HasBallControl());
	if (FApp::CanEverRender())
	{
		PC->ConsoleCommand(TEXT("Shot ShowUI"));
	}
	PC->ConsoleCommand(TEXT("Input.+key D"));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.6f));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([=, this]()
	{
		PC->ConsoleCommand(TEXT("Input.-key D"));
		TestTrue(TEXT("D moves towards goal"), Athlete->GetActorLocation().X > 2950.0);
		TestTrue(TEXT("Dribble retains possession"), Athlete->HasBallControl());
		PC->ConsoleCommand(TEXT("Input.+key SpaceBar"));
		return true;
	}));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.35f));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([PC]()
	{
		PC->ConsoleCommand(TEXT("Input.-key SpaceBar"));
		return true;
	}));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.45f));
	const int32 InitialScore = GS->GetHomeScore();
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([=, this]()
	{
		TestTrue(TEXT("Shot leaves foot"), Ball->GetBallVelocity().X > 500.0);
		GM->SetGoalkeeperEnabled(false);
		Ball->SetActorLocation(FVector(5300, 0, 20), false, nullptr, ETeleportType::TeleportPhysics);
		return true;
	}));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(2.0f));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([=, this]()
	{
		TestEqual(TEXT("Goal counted once"), GS->GetHomeScore(), InitialScore + 1);
		TestTrue(TEXT("Drill restarted"), GS->GetMatchPhase() == EKicksMatchPhase::Playing && Athlete->HasBallControl());
		GM->SetGoalkeeperEnabled(true);
		PC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::T, IE_Pressed, 1.0f));
		return true;
	}));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.2f));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([=, this]()
	{
		PC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::T, IE_Released, 0.0f));
		TestTrue(TEXT("T selects timing"), GM->GetChallengeComponent()->GetSessionStats().ActiveMode == EKicksTrainingMode::TimingFinishing);
		GM->SetTrainingMode(EKicksTrainingMode::FreePlay1v1);
		Athlete->SetActorLocation(FVector(5645, 1000, 92), false, nullptr, ETeleportType::TeleportPhysics);
		PC->ConsoleCommand(TEXT("Input.+key D"));
		return true;
	}));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(1.2f));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([=, this]()
	{
		PC->ConsoleCommand(TEXT("Input.-key D"));
		TestTrue(TEXT("Run cannot leave the ground"), Athlete->GetActorLocation().X <= 5651 && Athlete->GetActorLocation().Z > 85);
		GM->ResetTrainingDrill();
		return true;
	}));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKicksStadiumLoop, "Kicks.Gameplay.Stadium",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FKicksStadiumLoop::RunTest(const FString& Parameters)
{
	UWorld* World = GEngine->GetCurrentPlayWorld();
	auto* GS = World ? World->GetGameState<AKicksGameState>() : nullptr;
	auto* PC = World ? Cast<AKicksTeamPlayerController>(World->GetFirstPlayerController()) : nullptr;
	if (!GS || !GS->GetMatchBall() || !PC || !PC->GetActiveAthlete())
	{
		AddError(TEXT("Missing match ball or active player"));
		return false;
	}
	for (auto Side : {EKicksTeamSide::Home, EKicksTeamSide::Away})
	{
		auto* Team = GS->GetTeamManager(Side);
		if (!TestNotNull(TEXT("Team"), Team)) return false;
		TestEqual(TEXT("Starting eleven"), Team->GetRoster().Num(), 11);
		for (auto* Player : Team->GetRoster())
		{
			TestTrue(TEXT("On pitch"), Player && Player->GetActorLocation().Z > 0);
		}
	}
	auto* Ball = GS->GetMatchBall();
	auto* Striker = GS->GetTeamManager(EKicksTeamSide::Away)->FindClosestOutfieldAthleteToPoint(Ball->GetActorLocation(), nullptr);
	if (!TestNotNull(TEXT("CPU striker"), Striker)) return false;
	if (auto* Owner = Ball->GetCurrentControllerAthlete())
	{
		Owner->GetBallControlComponent()->ReleaseBallControl();
	}
	const int32 Shots = GS->GetLiveStats().AwayShots;
	Striker->SetActorLocationAndRotation(FVector(-4000, 0, 92), FRotator(0, 180, 0), false, nullptr, ETeleportType::TeleportPhysics);
	Ball->SetActorLocation(FVector(-4070, 0, 12), false, nullptr, ETeleportType::TeleportPhysics);
	Ball->GetCollisionSphere()->SetPhysicsLinearVelocity(FVector::ZeroVector);
	Ball->GetCollisionSphere()->SetPhysicsAngularVelocityInRadians(FVector::ZeroVector);
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(1.1f));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([=, this]()
	{
		TestTrue(TEXT("CPU shoots in the area"), GS->GetLiveStats().AwayShots > Shots);
		return true;
	}));
	auto* Previous = PC->GetActiveAthlete();
	auto* Receiver = GS->GetTeamManager(EKicksTeamSide::Home)->FindClosestOutfieldAthleteToPoint(FVector::ZeroVector, Previous);
	if (!TestNotNull(TEXT("Recovering teammate"), Receiver)) return false;
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([=]()
	{
		if (auto* Owner = Ball->GetCurrentControllerAthlete()) Owner->GetBallControlComponent()->ReleaseBallControl();
		Receiver->SetActorLocation(FVector(0, 2300, 92), false, nullptr, ETeleportType::TeleportPhysics);
		Ball->SetActorLocation(FVector(65, 2300, 12), false, nullptr, ETeleportType::TeleportPhysics);
		Ball->GetCollisionSphere()->SetPhysicsLinearVelocity(FVector::ZeroVector);
		Ball->GetCollisionSphere()->SetPhysicsAngularVelocityInRadians(FVector::ZeroVector);
		return true;
	}));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.15f));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([=, this]()
	{
		TestTrue(TEXT("First touch switches human control"), PC->GetActiveAthlete() == Receiver && Receiver->IsHumanControlled() && !Previous->IsHumanControlled());
		PC->ConsoleCommand(TEXT("Input.+key D"));
		return true;
	}));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.6f));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([=, this]()
	{
		PC->ConsoleCommand(TEXT("Input.-key D"));
		TestTrue(TEXT("Carrier dribbles under player input"), Receiver->HasBallControl() && Receiver->GetActorLocation().X > 80);
		return true;
	}));
	return true;
}
#endif
