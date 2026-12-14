#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Ball/KicksBall.h"
#include "Ball/KicksBallControlComponent.h"
#include "Camera/CameraActor.h"
#include "Characters/KicksAthleteCharacter.h"
#include "Components/SkeletalMeshComponent.h"
#include "Controllers/KicksTeamPlayerController.h"
#include "Core/KicksGameState.h"
#include "Core/KicksTrainingGameMode.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Goalkeeper/KicksGoalkeeperComponent.h"
#include "Tests/AutomationCommon.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKicksKeeperTest, "Kicks.Gameplay.Keeper",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FKicksKeeperTest::RunTest(const FString& Parameters)
{
	auto* World = GEngine->GetCurrentPlayWorld();
	auto* GM = World ? World->GetAuthGameMode<AKicksTrainingGameMode>() : nullptr;
	auto* GS = World ? World->GetGameState<AKicksGameState>() : nullptr;
	auto* PC = World ? Cast<AKicksTeamPlayerController>(World->GetFirstPlayerController()) : nullptr;
	if (!GM || !GS || !GS->GetMatchBall() || !PC || !GM->GetTrainingAttacker() || !GM->GetTrainingGoalkeeper()) return false;
	GM->SetGoalkeeperEnabled(true);
	auto* Player = GM->GetTrainingAttacker();
	auto* Ball = GS->GetMatchBall();
	auto* Keeper = GM->GetTrainingGoalkeeper();
	auto* Mesh = Keeper->GetMesh();
	auto* Camera = World->SpawnActor<ACameraActor>();
	const auto Tick = Mesh->VisibilityBasedAnimTickOption;
	Mesh->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	const int32 Initial = GS->GetHomeScore();
	constexpr float Line = KicksPitchConstants::HalfLengthCm;
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(1.5f));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([=, this]()
	{
		TestTrue(TEXT("Keeper set with knees bent"), Mesh->GetSocketLocation(TEXT("pelvis")).Z < 83);
		TestTrue(TEXT("Both feet planted wide"), FVector::Dist2D(Mesh->GetSocketLocation(TEXT("foot_l")), Mesh->GetSocketLocation(TEXT("foot_r"))) > 45);
		if (FApp::CanEverRender())
		{
			Camera->SetActorLocationAndRotation(FVector(4780, 80, 123), FRotator(-5, -14, 0));
			PC->SetViewTarget(Camera);
			PC->ConsoleCommand(TEXT("Shot"));
		}
		return true;
	}));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.2f));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([=, this]()
	{
		TestTrue(TEXT("Attacker dribbling"), Player->HasBallControl());
		Player->SetActorLocation(FVector(Line-260, 0, 92), false, nullptr, ETeleportType::TeleportPhysics);
		Ball->SetActorLocation(FVector(Line-200, 0, 12), false, nullptr, ETeleportType::TeleportPhysics);
		PC->ConsoleCommand(TEXT("Input.+key D"));
		return true;
	}));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.47f));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([=, this]()
	{
		TestTrue(TEXT("Contact transfers possession once"), !Player->HasBallControl() && Ball->GetCurrentControllerAthlete() == Keeper);
		TestTrue(TEXT("Keeper stays inside field"), Keeper->GetActorLocation().X <= Line-60);
		// Emula uma correção de colisão que empurre a cápsula para a linha.
		Keeper->SetActorLocationAndRotation(FVector(Line-5, 0, 92), FRotator::ZeroRotator, false, nullptr, ETeleportType::TeleportPhysics);
		return true;
	}));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.4f));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([=, this]()
	{
		PC->ConsoleCommand(TEXT("Input.-key D"));
		TestTrue(TEXT("No own goal after contact"), Ball->GetCurrentControllerAthlete() == Keeper && Ball->GetActorLocation().X < Line-20 && Keeper->GetActorLocation().X <= Line-60);
		TestEqual(TEXT("Score unchanged"), GS->GetHomeScore(), Initial);
		GM->ResetTrainingDrill();
		return true;
	}));
	for (int Side : {-1, 1})
	{
		ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(1.3f));
		ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([=]()
		{
			Player->GetBallControlComponent()->ReleaseBallControl();
			Ball->SetActorLocation(FVector(4170, Side*215, 56), false, nullptr, ETeleportType::TeleportPhysics);
			Ball->ApplyKickImpulse(FVector(2300, 0, 200), FVector::ZeroVector, Player, 0.25f, true);
			return true;
		}));
		ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.7f));
		ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([=, this]()
		{
			TestEqual(TEXT("Placed shot beyond reach scores"), GS->GetHomeScore(), Initial + (Side < 0 ? 1 : 2));
			TestTrue(TEXT("Keeper does not chase a shot"), FMath::Abs(Keeper->GetActorLocation().Y) < 25);
			GM->ResetTrainingDrill();
			return true;
		}));
	}
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([=]()
	{
		Mesh->VisibilityBasedAnimTickOption = Tick;
		Camera->Destroy();
		return true;
	}));
	return true;
}
#endif
