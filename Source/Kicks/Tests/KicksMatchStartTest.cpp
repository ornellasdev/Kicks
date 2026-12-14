#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Ball/KicksBall.h"
#include "Ball/KicksBallControlComponent.h"
#include "Characters/KicksAthleteCharacter.h"
#include "Controllers/KicksTeamPlayerController.h"
#include "Core/KicksGameMode.h"
#include "Core/KicksGameState.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Goalkeeper/KicksGoalkeeperComponent.h"
#include "Sound/SoundWave.h"
#include "Tactics/KicksTeamManager.h"
#include "Tests/AutomationCommon.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKicksMatchStart, "Kicks.Gameplay.MatchStart",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FKicksMatchStart::RunTest(const FString& Parameters)
{
	auto* World = GEngine->GetCurrentPlayWorld();
	auto* GM = World ? World->GetAuthGameMode<AKicksGameMode>() : nullptr;
	auto* GS = World ? World->GetGameState<AKicksGameState>() : nullptr;
	auto* PC = World ? Cast<AKicksTeamPlayerController>(World->GetFirstPlayerController()) : nullptr;
	if (!GM || !GS || !PC || !GS->GetMatchBall()) return false;
	auto* Home = GS->GetTeamManager(EKicksTeamSide::Home);
	auto* Away = GS->GetTeamManager(EKicksTeamSide::Away);
	if (!Home || !Away) return false;
	AKicksAthleteCharacter* Keeper = nullptr;
	for (auto* Member : Home->GetRoster())
	{
		if (Member && Member->IsGoalkeeper()) Keeper = Member;
	}
	if (!TestNotNull(TEXT("Own keeper"), Keeper)) return false;
	auto* Ball = GS->GetMatchBall();
	auto* Whistle = LoadObject<USoundWave>(nullptr, TEXT("/Game/Audio/S_KicksKickoff.S_KicksKickoff"));
	TestTrue(TEXT("Whistle contains audio"), Whistle && Whistle->GetDuration() > 0.5f);
	const float ClockAtGoal = GS->GetMatchTimeSeconds();
	GM->RegisterGoalScored(EKicksTeamSide::Home, nullptr);
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(2.95f));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([=, this]()
	{
		TestEqual(TEXT("Clock frozen until whistle"), GS->GetMatchTimeSeconds(), ClockAtGoal);
		TestTrue(TEXT("Wait for whistle"), GS->GetMatchPhase() == EKicksMatchPhase::Kickoff);
		TestTrue(TEXT("Ball centered"), Ball->GetActorLocation().Size2D() < 2 && !Ball->GetCurrentControllerAthlete());
		for (auto* Player : Home->GetRoster())
		{
			TestTrue(TEXT("Defenders outside circle"), Player->GetActorLocation().X < 0 && Player->GetActorLocation().Size2D() >= 915);
		}
		TestTrue(TEXT("Away takes restart"), Away->FindClosestOutfieldAthleteToPoint(FVector::ZeroVector, nullptr)->GetActorLocation().Size2D() < 100);
		if (FApp::CanEverRender()) PC->ConsoleCommand(TEXT("Shot"));
		return true;
	}));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(1.8f));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([=, this]()
	{
		TestTrue(TEXT("Clock running after whistle"), GS->GetMatchTimeSeconds() > ClockAtGoal);
		TestTrue(TEXT("Whistle releases play"), GS->GetMatchPhase() == EKicksMatchPhase::Playing);
		PC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::Gamepad_RightThumbstick, IE_Pressed, 1.f));
		return true;
	}));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.1f));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([=, this]()
	{
		TestTrue(TEXT("R3 selects keeper"), PC->GetFocusedAthlete() == Keeper);
		TestTrue(TEXT("AI takes over field player"), PC->GetActiveAthlete() && !PC->GetActiveAthlete()->IsHumanControlled());
		return true;
	}));
	const auto StopY = MakeShared<double>(0);
	for (const FKey& Stick : {EKeys::Gamepad_LeftY, EKeys::Gamepad_RightY})
	{
		const auto StopPosition = MakeShared<FVector>(FVector::ZeroVector);
		const auto MoveTime = MakeShared<float>(0.f);
		ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([=]()
		{
			*MoveTime += World->GetDeltaSeconds();
			if (*MoveTime >= 0.5f) return true;
			PC->InputKey(FInputKeyEventArgs::CreateSimulated(Stick, IE_Axis, 1.f, 1));
			return false;
		}));
		ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([=, this]()
		{
			PC->InputKey(FInputKeyEventArgs::CreateSimulated(Stick, IE_Axis, 0.f, 1));
			*StopPosition = Keeper->GetActorLocation();
			*StopY = StopPosition->Y;
			TestTrue(TEXT("Movement delivered to goalkeeper"), *StopY < (Stick == EKeys::Gamepad_LeftY ? -150 : -300));
			if (Stick == EKeys::Gamepad_LeftY && FApp::CanEverRender()) PC->ConsoleCommand(TEXT("Shot"));
			return true;
		}));
		ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.85f));
		ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([=, this]()
		{
			AddInfo(FString::Printf(TEXT("Keeper Y %.2f -> %.2f, stick %.2f"), *StopY, Keeper->GetActorLocation().Y, PC->GetInputAnalogKeyState(Stick)));
			TestTrue(TEXT("R3 remains selected until release"), PC->IsInputKeyDown(EKeys::Gamepad_RightThumbstick) && PC->GetFocusedAthlete() == Keeper);
			TestTrue(TEXT("Manual keeper stays put at neutral"), FVector::Dist2D(*StopPosition, Keeper->GetActorLocation()) < 1.0);
			return true;
		}));
	}
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([=]()
	{
		PC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::Gamepad_RightThumbstick, IE_Released, 0.f));
		return true;
	}));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.5f));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([=, this]()
	{
		AddInfo(FString::Printf(TEXT("After R3 Y %.2f, player %d"), Keeper->GetActorLocation().Y, PC->GetFocusedAthlete()==PC->GetActiveAthlete()));
		TestTrue(TEXT("Release restores field player"), PC->GetActiveAthlete() && PC->GetActiveAthlete()->IsHumanControlled() && PC->GetFocusedAthlete() == PC->GetActiveAthlete() && Keeper->GetActorLocation().Y > *StopY + 40);
		if (auto* Owner = Ball->GetCurrentControllerAthlete()) Owner->GetBallControlComponent()->ReleaseBallControl();
		const FVector Loc = Keeper->GetActorLocation();
		auto* Opponent = Away->FindClosestOutfieldAthleteToPoint(Loc, nullptr);
		Opponent->SetActorLocation(Loc + FVector(135, 0, 0), false, nullptr, ETeleportType::TeleportPhysics);
		Ball->SetActorLocation(Loc + FVector(54, 0, -30), false, nullptr, ETeleportType::TeleportPhysics);
		Ball->ApplyKickImpulse(FVector(-600,0,0), FVector::ZeroVector, Opponent, 0.25f, true);
		return true;
	}));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.9f));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([=, this]()
	{
		TestTrue(TEXT("Keeper secured ball"), Ball->GetCurrentControllerAthlete() == Keeper);
		auto* Nearest = Away->FindClosestOutfieldAthleteToPoint(Keeper->GetActorLocation(), nullptr);
		TestTrue(TEXT("Attackers clear keeper's path"), FVector::Dist2D(Nearest->GetActorLocation(), Keeper->GetActorLocation()) > 275);
		return true;
	}));
	return true;
}
#endif
