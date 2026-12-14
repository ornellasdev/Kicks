#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "AI/KicksTacticalAIComponent.h"
#include "Animation/AnimInstance.h"
#include "Ball/KicksBall.h"
#include "Ball/KicksBallControlComponent.h"
#include "Camera/CameraActor.h"
#include "Characters/KicksAthleteCharacter.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SphereComponent.h"
#include "Controllers/KicksTeamPlayerController.h"
#include "Core/KicksGameState.h"
#include "Core/KicksTrainingGameMode.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Goalkeeper/KicksGoalkeeperComponent.h"
#include "Movement/KicksStaminaComponent.h"
#include "Tests/AutomationCommon.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKicksMechanicsTest, "Kicks.Gameplay.Mechanics",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FKicksMechanicsTest::RunTest(const FString& Parameters)
{
	UWorld* World = GEngine->GetCurrentPlayWorld();
	auto* GM = World ? World->GetAuthGameMode<AKicksTrainingGameMode>() : nullptr;
	auto* GS = World ? World->GetGameState<AKicksGameState>() : nullptr;
	auto* PC = World ? Cast<AKicksTeamPlayerController>(World->GetFirstPlayerController()) : nullptr;
	if (!GM || !GS || !GS->GetMatchBall() || !PC || !GM->GetTrainingAttacker() || !GM->GetTrainingGoalkeeper()) return false;
	auto* Player = GM->GetTrainingAttacker();
	auto* Ball = GS->GetMatchBall();
	auto* Keeper = GM->GetTrainingGoalkeeper();
	auto* Stamina = Player->GetStaminaComponent();
	Stamina->ResetFullStamina();
	Stamina->SetSprinting(true);
	for (int i=0; i<600; ++i) Stamina->TickComponent(1.f/60.f, LEVELTICK_All, nullptr);
	TestTrue(TEXT("Ten seconds of sprint"), Stamina->GetCurrentSprintStamina() > 35 && Stamina->GetCurrentSprintStamina() < 70);
	TestTrue(TEXT("Limited fatigue"), Stamina->GetMaxEnergyCap() > 97);
	Stamina->SetSprinting(false);
	GM->SetGoalkeeperEnabled(false);
	auto* Mate = World->SpawnActor<AKicksAthleteCharacter>(FVector(3920, 500, 92), FRotator::ZeroRotator);
	if (!TestNotNull(TEXT("Test receiver"), Mate)) return false;
	Mate->SetTeamSide(EKicksTeamSide::Home);
	Mate->GetTacticalAIComponent()->SetComponentTickEnabled(false);
	Player->GetTacticalAIComponent()->SetComponentTickEnabled(false);
	auto Key = [PC](FKey K, bool bDown)
	{
		PC->InputKey(FInputKeyEventArgs::CreateSimulated(K, bDown ? IE_Pressed : IE_Released, bDown ? 1.f : 0.f));
	};
	auto Slow = MakeShared<float>(0.f);
	for (auto Button : {EKeys::Gamepad_FaceButton_Bottom, EKeys::Gamepad_FaceButton_Top, EKeys::Gamepad_FaceButton_Left})
	{
		for (bool bStrong : {false, true})
		{
			ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([=]()
			{
				PC->SetActiveAthlete(Player);
				GM->ResetTrainingDrill();
				return true;
			}));
			ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.35f));
			ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([=]()
			{
				Key(Button, true);
				return true;
			}));
			ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(bStrong ? 0.68f : 0.13f));
			ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([=]()
			{
				Key(Button, false);
				return true;
			}));
			ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.09f));
			ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([=, this]()
			{
				TestTrue(TEXT("Select off-axis teammate"), PC->GetActiveAthlete() == Mate);
				const FVector V = Ball->GetBallVelocity();
				TestTrue(TEXT("Assisted direction"), V.X > 400 && V.Y > 0.18 * V.X);
				if (bStrong) TestTrue(TEXT("Charge increases actual speed"), V.Size2D() > *Slow * 1.35f);
				else *Slow = V.Size2D();
				if (Button == EKeys::Gamepad_FaceButton_Left) TestTrue(TEXT("Cross lifts"), V.Z > 160);
				return true;
			}));
			if (Button != EKeys::Gamepad_FaceButton_Top)
			{
				ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(bStrong ? 0.95f : 2.2f));
				ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([=, this]()
				{
					TestTrue(FString::Printf(TEXT("%s %s received (%.0f cm remaining)"), *Button.ToString(),
						bStrong ? TEXT("strong") : TEXT("weak"), FVector::Dist2D(Mate->GetActorLocation(), Ball->GetActorLocation())), Mate->HasBallControl());
					return true;
				}));
			}
		}
	}
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([=]()
	{
		PC->SetActiveAthlete(Player);
		GM->ResetTrainingDrill();
		Mate->SetTeamSide(EKicksTeamSide::Away);
		Mate->SetActorLocationAndRotation(FVector(3050, 0, 92), FRotator(0, 180, 0), false, nullptr, ETeleportType::TeleportPhysics);
		Ball->SetActorLocation(FVector(2990, 0, 12), false, nullptr, ETeleportType::TeleportPhysics);
		return true;
	}));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.3f));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([=, this]()
	{
		TestTrue(TEXT("Opponent initially owns ball"), Mate->HasBallControl());
		Key(EKeys::Gamepad_LeftTrigger, true);
		Key(EKeys::Gamepad_FaceButton_Right, true);
		return true;
	}));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.3f));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([=, this]()
	{
		Key(EKeys::Gamepad_FaceButton_Right, false);
		Key(EKeys::Gamepad_LeftTrigger, false);
		TestTrue(TEXT("LT+B wins possession"), Player->HasBallControl() && !Mate->HasBallControl() && Ball->GetCurrentControllerAthlete() == Player);
		Player->GetTacticalAIComponent()->SetComponentTickEnabled(true);
		Mate->Destroy();
		GM->SetGoalkeeperEnabled(true);
		return true;
	}));

	auto* Mesh = Keeper->GetMesh();
	auto* Camera = World->SpawnActor<ACameraActor>();
	const auto Tick = Mesh->VisibilityBasedAnimTickOption;
	Mesh->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	for (int Side : {1, -1, 0})
	{
		ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.85f));
		ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([=]()
		{
			GM->ResetTrainingDrill();
			Ball->SetActorLocation(FVector(Side ? 4170 : 4570, Side*145, Side ? 56 : 115), false, nullptr, ETeleportType::TeleportPhysics);
			Ball->ApplyKickImpulse(FVector(Side ? 2300 : 1330, 0, 200), FVector::ZeroVector, Player, 0.25f, true);
			if (FApp::CanEverRender())
			{
				Camera->SetActorLocationAndRotation(FVector(4690, Side*130, 140), FRotator(-9,0,0));
				PC->SetViewTarget(Camera);
			}
			return true;
		}));
		ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.39f));
		ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([=, this]()
		{
			TestTrue(TEXT("Keeper animates"), Mesh->GetAnimInstance() && Mesh->GetAnimInstance()->IsAnyMontagePlaying());
			const FVector Hands = (Mesh->GetSocketLocation(TEXT("hand_l")) + Mesh->GetSocketLocation(TEXT("hand_r"))) * 0.5;
			if (Side) TestTrue(TEXT("Hands reach toward shot"), Side * (Hands.Y - Keeper->GetActorLocation().Y) > 55);
			else TestTrue(TEXT("Central catch"), Keeper->GetActorLocation().X - Hands.X > 30);
			if (FApp::CanEverRender()) PC->ConsoleCommand(TEXT("Shot"));
			return true;
		}));
		ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.18f));
		ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([=, this]()
		{
			if (Side) TestTrue(TEXT("Keeper parries"), Ball->GetBallVelocity().X < 0);
			else TestTrue(TEXT("Keeper holds catch"), Ball->GetCurrentControllerAthlete() == Keeper && Ball->GetActorLocation().Z > 75);
			return true;
		}));
	}
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([=]()
	{
		Mesh->VisibilityBasedAnimTickOption = Tick;
		GM->ResetTrainingDrill();
		Camera->Destroy();
		return true;
	}));
	return true;
}
#endif
