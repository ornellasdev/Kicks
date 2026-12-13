#include "Controllers/KicksSpectatorController.h"
#include "Ball/KicksBall.h"
#include "Camera/KicksCameraRig.h"
#include "Characters/KicksAthleteCharacter.h"
#include "Core/KicksGameState.h"
#include "Engine/World.h"
#include "Tactics/KicksTeamManager.h"

AKicksSpectatorController::AKicksSpectatorController()
{
	bAutoManageActiveCameraTarget = false;
	CameraRigClass = AKicksCameraRig::StaticClass();
}

void AKicksSpectatorController::BeginPlay()
{
	Super::BeginPlay();

	if (!IsLocalController())
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (CameraRigClass)
	{
		FActorSpawnParameters SpawnParams;
		SpawnParams.Owner = this;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

		CameraRig = World->SpawnActor<AKicksCameraRig>(CameraRigClass, FVector(0.0f, -3200.0f, 2250.0f), FRotator::ZeroRotator, SpawnParams);
		if (CameraRig)
		{
			CameraRig->SetCameraMode(EKicksCameraMode::Broadcast);
			SetViewTarget(CameraRig);
		}
	}

	if (AKicksGameState* KicksGS = World->GetGameState<AKicksGameState>())
	{
		CachedGameState = KicksGS;
		KicksGS->OnMatchBallChanged.AddDynamic(this, &AKicksSpectatorController::HandleMatchBallChanged);
		HandleMatchBallChanged(KicksGS->GetMatchBall());
	}
}

void AKicksSpectatorController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (AKicksGameState* KicksGS = CachedGameState.Get())
	{
		KicksGS->OnMatchBallChanged.RemoveDynamic(this, &AKicksSpectatorController::HandleMatchBallChanged);
	}
	CachedGameState.Reset();

	if (CameraRig)
	{
		CameraRig->Destroy();
		CameraRig = nullptr;
	}

	Super::EndPlay(EndPlayReason);
}

void AKicksSpectatorController::CycleCameraMode()
{
	if (!CameraRig)
	{
		return;
	}

	EKicksCameraMode NextMode = EKicksCameraMode::Broadcast;
	switch (CameraRig->GetCameraMode())
	{
	case EKicksCameraMode::Broadcast:
		NextMode = EKicksCameraMode::CompetitiveWide;
		break;
	case EKicksCameraMode::CompetitiveWide:
		NextMode = EKicksCameraMode::ProThirdPerson;
		break;
	case EKicksCameraMode::ProThirdPerson:
	default:
		NextMode = EKicksCameraMode::Broadcast;
		break;
	}

	SetSpectatorCameraMode(NextMode);
}

void AKicksSpectatorController::SetSpectatorCameraMode(EKicksCameraMode NewMode)
{
	if (!CameraRig)
	{
		return;
	}

	CameraRig->SetCameraMode(NewMode);
	OnSpectatorCameraModeChanged.Broadcast(NewMode);
}

void AKicksSpectatorController::CycleFollowedAthlete(int32 Step)
{
	TArray<AKicksAthleteCharacter*> ActiveAthletes;
	CollectActiveAthletes(ActiveAthletes);

	if (ActiveAthletes.IsEmpty())
	{
		FocusBallOnly();
		return;
	}

	if (FollowedAthlete.IsValid())
	{
		const int32 CurrentFoundIndex = ActiveAthletes.IndexOfByKey(FollowedAthlete.Get());
		if (CurrentFoundIndex != INDEX_NONE)
		{
			FollowedAthleteIndex = CurrentFoundIndex;
		}
	}

	const int32 Count = ActiveAthletes.Num();
	if (FollowedAthleteIndex == INDEX_NONE)
	{
		FollowedAthleteIndex = (Step >= 0) ? 0 : (Count - 1);
	}
	else
	{
		FollowedAthleteIndex = ((FollowedAthleteIndex + Step) % Count + Count) % Count;
	}

	AKicksAthleteCharacter* Chosen = ActiveAthletes[FollowedAthleteIndex];
	FollowedAthlete = Chosen;

	if (CameraRig)
	{
		CameraRig->SetSecondaryTarget(Chosen);
	}

	OnFollowedAthleteChanged.Broadcast(Chosen);
}

void AKicksSpectatorController::FocusBallOnly()
{
	FollowedAthlete.Reset();
	FollowedAthleteIndex = INDEX_NONE;

	if (CameraRig)
	{
		CameraRig->SetSecondaryTarget(nullptr);
	}

	OnFollowedAthleteChanged.Broadcast(nullptr);
}

void AKicksSpectatorController::ToggleBroadcastHUD()
{
	bBroadcastHUDVisible = !bBroadcastHUDVisible;
	OnBroadcastHUDToggled.Broadcast(bBroadcastHUDVisible);
}

void AKicksSpectatorController::HandleMatchBallChanged(AKicksBall* NewBall)
{
	if (CameraRig)
	{
		CameraRig->SetPrimaryTarget(NewBall);
	}
}

void AKicksSpectatorController::CollectActiveAthletes(TArray<AKicksAthleteCharacter*>& OutAthletes) const
{
	OutAthletes.Reset();

	const AKicksGameState* KicksGS = CachedGameState.IsValid()
		? CachedGameState.Get()
		: (GetWorld() ? GetWorld()->GetGameState<AKicksGameState>() : nullptr);

	if (!KicksGS)
	{
		return;
	}

	auto AppendFromTeam = [&OutAthletes](const AKicksTeamManager* TeamManager)
	{
		if (!TeamManager)
		{
			return;
		}

		for (AKicksAthleteCharacter* Athlete : TeamManager->GetRoster())
		{
			if (Athlete && !Athlete->IsSentOff())
			{
				OutAthletes.Add(Athlete);
			}
		}
	};

	AppendFromTeam(KicksGS->GetTeamManager(EKicksTeamSide::Home));
	AppendFromTeam(KicksGS->GetTeamManager(EKicksTeamSide::Away));
}
