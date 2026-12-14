#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Animation/AnimInstance.h"
#include "Ball/KicksBall.h"
#include "Ball/KicksBallControlComponent.h"
#include "Shooting/KicksShootingComponent.h"
#include "Camera/CameraActor.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SphereComponent.h"
#include "Characters/KicksAthleteCharacter.h"
#include "Controllers/KicksTeamPlayerController.h"
#include "Core/KicksGameState.h"
#include "Core/KicksTrainingGameMode.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "Tests/AutomationCommon.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKicksFootballActionsTest, "Kicks.Gameplay.FootballActions",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FKicksFootballActionsTest::RunTest(const FString& Parameters)
{
	UWorld* World = GEngine->GetCurrentPlayWorld();
	auto* GM = World ? World->GetAuthGameMode<AKicksTrainingGameMode>() : nullptr;
	auto* GS = World ? World->GetGameState<AKicksGameState>() : nullptr;
	auto* PC = World ? Cast<AKicksTeamPlayerController>(World->GetFirstPlayerController()) : nullptr;
	if (!GM || !GS || !GS->GetMatchBall() || !PC || !PC->GetActiveAthlete())
	{
		AddError(TEXT("Run on L_KicksTraining in standalone mode"));
		return false;
	}
	auto* Ball = GS->GetMatchBall();
	auto* Athlete = PC->GetActiveAthlete();
	auto* Mesh = Athlete->GetMesh();
	if (!TestNotNull(TEXT("Locomotion instance"), Mesh->GetAnimInstance())) return false;
	const auto PreviousTick = Mesh->VisibilityBasedAnimTickOption;
	Mesh->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	auto* Camera = World->SpawnActor<ACameraActor>();
	auto Snapshot = [=]()
	{
		if (!FApp::CanEverRender()) return;
		const FVector Focus = Athlete->GetActorLocation() + FVector(15, 0, 0);
		const FVector Offset(87, 232, 58);
		Camera->SetActorLocationAndRotation(Focus + Offset, (-Offset).Rotation());
		PC->SetViewTarget(Camera);
		PC->ConsoleCommand(TEXT("Shot"));
	};
	auto FootReach = [=]()
	{
		return Athlete->GetActorTransform().InverseTransformPosition(Mesh->GetSocketLocation(TEXT("foot_r"))).X;
	};
	Athlete->BeginShotIntent(EKicksShotType::Standard);
	Athlete->ReleaseShotIntent();
	TestTrue(TEXT("Wind-up starts before contact"), Mesh->GetAnimInstance()->IsAnyMontagePlaying());
	Athlete->CancelActionIntent();
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.3f));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([=, this]()
	{
		TestFalse(TEXT("Cancel stops wind-up"), Mesh->GetAnimInstance()->IsAnyMontagePlaying());
		TestTrue(TEXT("Cancel keeps possession"), Athlete->HasBallControl());
		PC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::SpaceBar, IE_Pressed, 1.f));
		return true;
	}));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.3f));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([PC]()
	{
		PC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::SpaceBar, IE_Released, 0.f));
		return true;
	}));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.12f));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([Ball]()
	{
		Ball->GetCollisionSphere()->PutRigidBodyToSleep();
		return true;
	}));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.13f));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([=, this]()
	{
		TestTrue(TEXT("Stationary kick wakes ball"), Ball->GetBallVelocity().X > 800);
		TestTrue(TEXT("Right boot swings through the shot"), FootReach() > 35);
		Snapshot();
		return true;
	}));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.15f));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([=]()
	{
		Ball->SetActorLocation(FVector(4000, 800, 12), false, nullptr, ETeleportType::TeleportPhysics);
		Ball->GetCollisionSphere()->SetPhysicsLinearVelocity(FVector::ZeroVector);
		Ball->GetCollisionSphere()->SetPhysicsAngularVelocityInRadians(FVector::ZeroVector);
		return true;
	}));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.45f));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([PC]()
	{
		PC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::SpaceBar, IE_Pressed, 1.f));
		return true;
	}));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.15f));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([=, this]()
	{
		PC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::SpaceBar, IE_Released, 0.f));
		TestTrue(TEXT("Standing tackle reaches forward"), FootReach() > 55 && Mesh->GetSocketLocation(TEXT("pelvis")).Z > 45);
		Snapshot();
		return true;
	}));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.48f));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([PC]()
	{
		PC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::U, IE_Pressed, 1.f));
		return true;
	}));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.22f));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([=, this]()
	{
		PC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::U, IE_Released, 0.f));
		TestTrue(TEXT("Slide drops hips before the tackle result"), Mesh->GetSocketLocation(TEXT("pelvis")).Z < 35);
		TestTrue(TEXT("Extended sliding leg"), FootReach() > 60);
		Snapshot();
		return true;
	}));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(1.f));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([=, this]()
	{
		TestTrue(TEXT("Back on feet"), Mesh->GetSocketLocation(TEXT("pelvis")).Z > 70);
		// Bola solta dentro do antigo raio de chute, mas fora do raio de domínio.
		Ball->SetActorLocation(Athlete->GetActorLocation() + FVector(128, 0, -80), false, nullptr, ETeleportType::TeleportPhysics);
		Ball->GetCollisionSphere()->SetPhysicsLinearVelocity(FVector::ZeroVector);
		PC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::Gamepad_LeftTrigger, IE_Pressed, 1.f));
		PC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::Gamepad_FaceButton_Right, IE_Pressed, 1.f));
		return true;
	}));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.17f));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([=, this]()
	{
		PC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::Gamepad_FaceButton_Right, IE_Released, 0.f));
		PC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::Gamepad_LeftTrigger, IE_Released, 0.f));
		TestFalse(TEXT("No charge on loose ball"), Athlete->GetShootingComponent()->IsChargingOrWindingUp());
		TestTrue(TEXT("LT+B lunges low"), FootReach() > 90 && Mesh->GetSocketLocation(TEXT("pelvis")).Z < 65);
		Snapshot();
		return true;
	}));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.6f));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([=, this]()
	{
		Mesh->VisibilityBasedAnimTickOption = PreviousTick;
		GM->ResetTrainingDrill();
		Camera->Destroy();
		return true;
	}));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKicksAimTest, "Kicks.Gameplay.AssistedShots",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FKicksAimTest::RunTest(const FString& Parameters)
{
	UWorld* World = GEngine->GetCurrentPlayWorld();
	auto* GM = World ? World->GetAuthGameMode<AKicksTrainingGameMode>() : nullptr;
	auto* GS = World ? World->GetGameState<AKicksGameState>() : nullptr;
	auto* PC = World ? Cast<AKicksTeamPlayerController>(World->GetFirstPlayerController()) : nullptr;
	if (!GM || !GS || !GS->GetMatchBall() || !PC || !PC->GetActiveAthlete()) return false;
	auto* Athlete = PC->GetActiveAthlete();
	auto* Ball = GS->GetMatchBall();
	const int32 Initial = GS->GetHomeScore();
	GM->SetGoalkeeperEnabled(false);
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.3f));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([=, this]()
	{
		Athlete->BeginShotIntent(EKicksShotType::Standard);
		Athlete->ReleaseShotIntent();
		Athlete->GetBallControlComponent()->ReleaseBallControl();
		Athlete->BeginShotIntent(EKicksShotType::Standard);
		Athlete->ReleaseShotIntent();
		TestFalse(TEXT("Loss cancels wind-up and blocks another shot"), Athlete->GetShootingComponent()->IsChargingOrWindingUp());
		return true;
	}));
	for (int32 Index = 0; Index < 2; ++Index)
	{
		const bool bFinesse = Index == 1;
		ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.4f));
		ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([=, this]()
		{
			TestTrue(TEXT("Possession before B"), Athlete->HasBallControl());
			if (bFinesse) PC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::Gamepad_RightShoulder, IE_Pressed, 1.f));
			PC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::Gamepad_FaceButton_Right, IE_Pressed, 1.f));
			PC->ConsoleCommand(bFinesse ? TEXT("Input.+key W") : TEXT("Input.+key S"));
			return true;
		}));
		ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.38f));
		ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([=, this]()
		{
			TestTrue(TEXT("W and S aim toward opposite posts"), Athlete->GetLastMoveIntentWorld().Y * (bFinesse ? -1 : 1) > 0.9);
			PC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::Gamepad_FaceButton_Right, IE_Released, 0.f));
			return true;
		}));
		ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.32f));
		ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([=, this]()
		{
			PC->ConsoleCommand(bFinesse ? TEXT("Input.-key W") : TEXT("Input.-key S"));
			if (bFinesse) PC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::Gamepad_RightShoulder, IE_Released, 0.f));
			TestTrue(TEXT("Sideways run still shoots toward goal"), Ball->GetBallVelocity().X > 800);
			TestEqual(TEXT("RB selects curve"), FMath::Abs(Ball->GetCollisionSphere()->GetPhysicsAngularVelocityInRadians().Z) > 1.f, bFinesse);
			return true;
		}));
		ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(2.25f));
		ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([=, this]()
		{
			TestEqual(bFinesse ? TEXT("RB+B on target") : TEXT("B on target"), GS->GetHomeScore(), Initial + Index + 1);
			GM->ResetTrainingDrill();
			return true;
		}));
	}
	return true;
}
#endif
