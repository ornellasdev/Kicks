#include "Match/KicksRefereeManager.h"
#include "Ball/KicksBall.h"
#include "Ball/KicksBallControlComponent.h"
#include "Characters/KicksAthleteCharacter.h"
#include "Components/SphereComponent.h"
#include "Core/KicksGameState.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "Tactics/KicksTeamManager.h"

AKicksRefereeManager::AKicksRefereeManager()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;
}

void AKicksRefereeManager::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AKicksRefereeManager, ActiveSetPieceCall);
}

void AKicksRefereeManager::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!HasAuthority())
	{
		return;
	}

	const UWorld* World = GetWorld();
	AKicksGameState* KicksGS = World ? World->GetGameState<AKicksGameState>() : nullptr;
	AKicksBall* MatchBall = KicksGS ? KicksGS->GetMatchBall() : nullptr;
	if (!KicksGS || !MatchBall)
	{
		return;
	}

	if (KicksGS->GetMatchPhase() == EKicksMatchPhase::SetPiece)
	{
		UpdateActiveSetPiece(KicksGS, MatchBall, DeltaTime);
		return;
	}

	if (KicksGS->GetMatchPhase() == EKicksMatchPhase::Playing)
	{
		CheckOffsideViolation(MatchBall);
		if (KicksGS->GetMatchPhase() == EKicksMatchPhase::Playing)
		{
			CheckOutOfBounds(KicksGS, MatchBall);
		}
	}
}

void AKicksRefereeManager::RegisterFoul(
	AKicksAthleteCharacter* Defender,
	AKicksAthleteCharacter* Victim,
	EKicksTackleType TackleType,
	const FVector& ContactLocation)
{
	if (!HasAuthority() || !Defender || !Victim || Defender->GetTeamSide() == Victim->GetTeamSide())
	{
		return;
	}

	const UWorld* World = GetWorld();
	AKicksGameState* KicksGS = World ? World->GetGameState<AKicksGameState>() : nullptr;
	if (!KicksGS || KicksGS->GetMatchPhase() != EKicksMatchPhase::Playing)
	{
		return;
	}

	const FVector TackleDir = FVector(
		Victim->GetActorLocation().X - Defender->GetActorLocation().X,
		Victim->GetActorLocation().Y - Defender->GetActorLocation().Y,
		0.0f
	).GetSafeNormal();
	const FVector VictimForward = Victim->GetActorForwardVector().GetSafeNormal2D();
	const bool bFromBehind = !TackleDir.IsNearlyZero() && FVector::DotProduct(TackleDir, VictimForward) > 0.55f;

	EKicksCardType IssuedCard = EKicksCardType::None;
	if (TackleType == EKicksTackleType::Sliding)
	{
		IssuedCard = bFromBehind ? EKicksCardType::Red : EKicksCardType::Yellow;
	}
	else if (bFromBehind)
	{
		IssuedCard = EKicksCardType::Yellow;
	}

	if (IssuedCard != EKicksCardType::None)
	{
		Defender->AddCard(IssuedCard);
	}

	const EKicksTeamSide DefendingSide = Defender->GetTeamSide();
	const EKicksTeamSide AwardedTeam = Victim->GetTeamSide();

	FKicksRefereeCall Call;
	Call.AwardedTeam = AwardedTeam;
	Call.CardIssued = IssuedCard;

	if (IsInsidePenaltyArea(ContactLocation, DefendingSide))
	{
		Call.SetPieceType = EKicksSetPieceType::Penalty;
		const float DefendingGoalX = (DefendingSide == EKicksTeamSide::Home)
			? -KicksPitchConstants::HalfLengthCm
			: KicksPitchConstants::HalfLengthCm;
		const float InfieldSign = (DefendingSide == EKicksTeamSide::Home) ? 1.0f : -1.0f;
		Call.SpotLocation = FVector(DefendingGoalX + (InfieldSign * KicksPitchConstants::PenaltySpotFromGoalCm), 0.0f, KicksPitchConstants::BallRadiusCm + 2.0f);
	}
	else
	{
		Call.SetPieceType = EKicksSetPieceType::FreeKick;
		Call.SpotLocation = FVector(
			FMath::Clamp(ContactLocation.X, -KicksPitchConstants::HalfLengthCm + 80.0f, KicksPitchConstants::HalfLengthCm - 80.0f),
			FMath::Clamp(ContactLocation.Y, -KicksPitchConstants::HalfWidthCm + 80.0f, KicksPitchConstants::HalfWidthCm - 80.0f),
			KicksPitchConstants::BallRadiusCm + 2.0f
		);
	}

	KicksGS->AddStoppageSeconds(FoulStoppageSeconds);
	TriggerSetPiece(Call);
}

void AKicksRefereeManager::SnapshotOffsideStateOnPass(AKicksAthleteCharacter* Passer)
{
	ClearOffsideSnapshot();

	if (!HasAuthority() || !Passer || Passer->GetTeamSide() == EKicksTeamSide::None)
	{
		return;
	}

	const UWorld* World = GetWorld();
	const AKicksGameState* KicksGS = World ? World->GetGameState<AKicksGameState>() : nullptr;
	const AKicksBall* MatchBall = KicksGS ? KicksGS->GetMatchBall() : nullptr;
	if (!World || !MatchBall)
	{
		return;
	}

	const EKicksTeamSide AttackingTeam = Passer->GetTeamSide();
	const float AttackSign = (AttackingTeam == EKicksTeamSide::Away) ? -1.0f : 1.0f;

	TArray<AActor*> FoundAthletes;
	UGameplayStatics::GetAllActorsOfClass(World, AKicksAthleteCharacter::StaticClass(), FoundAthletes);

	TArray<float> OpponentProgressList;
	TArray<AKicksAthleteCharacter*> Teammates;

	for (AActor* Actor : FoundAthletes)
	{
		AKicksAthleteCharacter* Athlete = Cast<AKicksAthleteCharacter>(Actor);
		if (!Athlete || Athlete->IsSentOff())
		{
			continue;
		}

		if (Athlete->GetTeamSide() == AttackingTeam)
		{
			if (Athlete != Passer && !Athlete->IsGoalkeeper())
			{
				Teammates.Add(Athlete);
			}
		}
		else if (Athlete->GetTeamSide() != EKicksTeamSide::None)
		{
			OpponentProgressList.Add(Athlete->GetActorLocation().X * AttackSign);
		}
	}

	// Ordena do mais avançado no ataque (mais recuado para o defensor) para achar o penúltimo defensor
	OpponentProgressList.Sort([](float A, float B) { return A > B; });
	const float SecondLastDefenderProgress = (OpponentProgressList.Num() >= 2)
		? OpponentProgressList[1]
		: (OpponentProgressList.Num() == 1 ? OpponentProgressList[0] : KicksPitchConstants::HalfLengthCm);

	const float BallProgress = MatchBall->GetActorLocation().X * AttackSign;
	const float OffsideLineProgress = FMath::Max3(0.0f, BallProgress, SecondLastDefenderProgress);

	for (AKicksAthleteCharacter* Teammate : Teammates)
	{
		const float TeammateProgress = Teammate->GetActorLocation().X * AttackSign;
		if (TeammateProgress > (OffsideLineProgress + 25.0f))
		{
			FlaggedOffsideAthletes.Add(Teammate);
		}
	}

	if (!FlaggedOffsideAthletes.IsEmpty())
	{
		LastOffsidePasser = Passer;
		OffsidePassTeam = AttackingTeam;
	}
}

void AKicksRefereeManager::ClearOffsideSnapshot()
{
	FlaggedOffsideAthletes.Reset();
	LastOffsidePasser.Reset();
	OffsidePassTeam = EKicksTeamSide::None;
}

void AKicksRefereeManager::TriggerSetPiece(const FKicksRefereeCall& Call)
{
	if (!HasAuthority())
	{
		return;
	}

	const UWorld* World = GetWorld();
	AKicksGameState* KicksGS = World ? World->GetGameState<AKicksGameState>() : nullptr;
	AKicksBall* MatchBall = KicksGS ? KicksGS->GetMatchBall() : nullptr;
	if (!KicksGS || !MatchBall)
	{
		return;
	}

	ClearOffsideSnapshot();

	if (AKicksAthleteCharacter* CurrentController = MatchBall->GetCurrentControllerAthlete())
	{
		if (UKicksBallControlComponent* BallControl = CurrentController->GetBallControlComponent())
		{
			BallControl->ReleaseBallControl();
		}
		// O goleiro segura a bola sem o BallControl: solta direto na bola.
		if (MatchBall->GetCurrentControllerAthlete() == CurrentController)
		{
			MatchBall->ReleaseControl(CurrentController);
		}
	}

	MatchBall->SetActorLocation(Call.SpotLocation, false, nullptr, ETeleportType::TeleportPhysics);
	if (USphereComponent* Sphere = MatchBall->GetCollisionSphere())
	{
		Sphere->SetPhysicsLinearVelocity(FVector::ZeroVector, false);
		Sphere->SetPhysicsAngularVelocityInRadians(FVector::ZeroVector, false);
	}

	ActiveSetPieceCall = Call;
	SetPieceTimerRemaining = SetPieceAutoResumeSeconds;
	KicksGS->SetMatchPhase(EKicksMatchPhase::SetPiece);

	ArrangePlayersForSetPiece(Call);
	OnRefereeWhistle.Broadcast(Call);
}

void AKicksRefereeManager::CheckOutOfBounds(AKicksGameState* KicksGS, AKicksBall* MatchBall)
{
	const FVector BallLoc = MatchBall->GetActorLocation();
	const AKicksAthleteCharacter* LastTouch = MatchBall->GetLastTouchAthlete();
	const EKicksTeamSide LastTeam = LastTouch ? LastTouch->GetTeamSide() : EKicksTeamSide::Away;
	const EKicksTeamSide OtherTeam = (LastTeam == EKicksTeamSide::Home) ? EKicksTeamSide::Away : EKicksTeamSide::Home;

	// 1. Saída pela linha lateral -> Lateral (Throw-In)
	if (FMath::Abs(BallLoc.Y) > (KicksPitchConstants::HalfWidthCm + OutOfBoundsToleranceCm))
	{
		FKicksRefereeCall Call;
		Call.SetPieceType = EKicksSetPieceType::ThrowIn;
		Call.AwardedTeam = OtherTeam;
		Call.SpotLocation = FVector(
			FMath::Clamp(BallLoc.X, -KicksPitchConstants::HalfLengthCm + 50.0f, KicksPitchConstants::HalfLengthCm - 50.0f),
			FMath::Sign(BallLoc.Y) * KicksPitchConstants::HalfWidthCm,
			KicksPitchConstants::BallRadiusCm + 2.0f
		);

		KicksGS->AddStoppageSeconds(SetPieceStoppageSeconds);
		TriggerSetPiece(Call);
		return;
	}

	// 2. Saída pela linha de fundo fora das traves -> Escanteio ou Tiro de Meta
	if (FMath::Abs(BallLoc.X) > (KicksPitchConstants::HalfLengthCm + OutOfBoundsToleranceCm))
	{
		const bool bInsideGoalFrame = FMath::Abs(BallLoc.Y) <= (KicksPitchConstants::GoalWidthCm * 0.5f)
			&& BallLoc.Z <= KicksPitchConstants::GoalHeightCm;

		if (bInsideGoalFrame)
		{
			return;
		}

		const EKicksTeamSide DefendingGoalSide = (BallLoc.X < 0.0f) ? EKicksTeamSide::Home : EKicksTeamSide::Away;
		const EKicksTeamSide AttackingGoalSide = (DefendingGoalSide == EKicksTeamSide::Home) ? EKicksTeamSide::Away : EKicksTeamSide::Home;

		FKicksRefereeCall Call;
		if (LastTeam == DefendingGoalSide)
		{
			Call.SetPieceType = EKicksSetPieceType::CornerKick;
			Call.AwardedTeam = AttackingGoalSide;
			Call.SpotLocation = FVector(
				FMath::Sign(BallLoc.X) * (KicksPitchConstants::HalfLengthCm - 35.0f),
				(BallLoc.Y >= 0.0f ? 1.0f : -1.0f) * (KicksPitchConstants::HalfWidthCm - 35.0f),
				KicksPitchConstants::BallRadiusCm + 2.0f
			);
		}
		else
		{
			Call.SetPieceType = EKicksSetPieceType::GoalKick;
			Call.AwardedTeam = DefendingGoalSide;
			const float InfieldSign = (DefendingGoalSide == EKicksTeamSide::Home) ? 1.0f : -1.0f;
			Call.SpotLocation = FVector(
				(FMath::Sign(BallLoc.X) * KicksPitchConstants::HalfLengthCm) + (InfieldSign * 550.0f),
				(BallLoc.Y >= 0.0f ? 916.0f : -916.0f),
				KicksPitchConstants::BallRadiusCm + 2.0f
			);
		}

		KicksGS->AddStoppageSeconds(SetPieceStoppageSeconds);
		TriggerSetPiece(Call);
	}
}

void AKicksRefereeManager::CheckOffsideViolation(AKicksBall* MatchBall)
{
	if (FlaggedOffsideAthletes.IsEmpty())
	{
		return;
	}

	AKicksAthleteCharacter* BallActor = MatchBall->GetCurrentControllerAthlete();
	if (!BallActor)
	{
		BallActor = MatchBall->GetLastTouchAthlete();
	}

	if (!BallActor || BallActor == LastOffsidePasser.Get())
	{
		return;
	}

	// Adversário interceptou ou recuperou -> limpa impedimento
	if (BallActor->GetTeamSide() != OffsidePassTeam)
	{
		ClearOffsideSnapshot();
		return;
	}

	for (const TWeakObjectPtr<AKicksAthleteCharacter>& FlaggedPtr : FlaggedOffsideAthletes)
	{
		if (FlaggedPtr.Get() == BallActor)
		{
			FKicksRefereeCall Call;
			Call.SetPieceType = EKicksSetPieceType::OffsideFreeKick;
			Call.AwardedTeam = (OffsidePassTeam == EKicksTeamSide::Home) ? EKicksTeamSide::Away : EKicksTeamSide::Home;
			Call.SpotLocation = FVector(
				FMath::Clamp(BallActor->GetActorLocation().X, -KicksPitchConstants::HalfLengthCm + 80.0f, KicksPitchConstants::HalfLengthCm - 80.0f),
				FMath::Clamp(BallActor->GetActorLocation().Y, -KicksPitchConstants::HalfWidthCm + 80.0f, KicksPitchConstants::HalfWidthCm - 80.0f),
				KicksPitchConstants::BallRadiusCm + 2.0f
			);

			if (const UWorld* World = GetWorld())
			{
				if (AKicksGameState* KicksGS = World->GetGameState<AKicksGameState>())
				{
					KicksGS->AddStoppageSeconds(SetPieceStoppageSeconds);
				}
			}

			TriggerSetPiece(Call);
			return;
		}
	}
}

void AKicksRefereeManager::UpdateActiveSetPiece(AKicksGameState* KicksGS, AKicksBall* MatchBall, float DeltaTime)
{
	SetPieceTimerRemaining = FMath::Max(0.0f, SetPieceTimerRemaining - DeltaTime);
	const float DistMoved2D = FVector::Dist2D(MatchBall->GetActorLocation(), ActiveSetPieceCall.SpotLocation);

	if (DistMoved2D > 60.0f || SetPieceTimerRemaining <= 0.0f)
	{
		ActiveSetPieceCall = FKicksRefereeCall();
		KicksGS->SetMatchPhase(EKicksMatchPhase::Playing);
	}
}

bool AKicksRefereeManager::IsInsidePenaltyArea(const FVector& Location, EKicksTeamSide DefendingSide) const
{
	if (FMath::Abs(Location.Y) > KicksPitchConstants::PenaltyAreaHalfWidthCm)
	{
		return false;
	}

	if (DefendingSide == EKicksTeamSide::Home)
	{
		return Location.X <= (-KicksPitchConstants::HalfLengthCm + KicksPitchConstants::PenaltyAreaLengthCm);
	}

	if (DefendingSide == EKicksTeamSide::Away)
	{
		return Location.X >= (KicksPitchConstants::HalfLengthCm - KicksPitchConstants::PenaltyAreaLengthCm);
	}

	return false;
}

void AKicksRefereeManager::ArrangePlayersForSetPiece(const FKicksRefereeCall& Call)
{
	const UWorld* World = GetWorld();
	const AKicksGameState* KicksGS = World ? World->GetGameState<AKicksGameState>() : nullptr;
	if (!KicksGS)
	{
		return;
	}

	// Posiciona o cobrador mais próximo do time beneficiado junto à bola
	if (const AKicksTeamManager* AwardedManager = KicksGS->GetTeamManager(Call.AwardedTeam))
	{
		if (AKicksAthleteCharacter* Taker = AwardedManager->FindClosestOutfieldAthleteToPoint(Call.SpotLocation, nullptr))
		{
			const float AttackSign = (Call.AwardedTeam == EKicksTeamSide::Away) ? -1.0f : 1.0f;
			const FVector TakerLoc(Call.SpotLocation.X - (AttackSign * 75.0f), Call.SpotLocation.Y, Taker->GetActorLocation().Z);
			Taker->SetActorLocation(TakerLoc, true);
			Taker->SetActorRotation(FRotator(0.0f, AttackSign > 0.0f ? 0.0f : 180.0f, 0.0f));
		}
	}

	// Recua adversários que estejam dentro da distância regulamentar da barreira (9,15 m)
	const EKicksTeamSide OpponentSide = (Call.AwardedTeam == EKicksTeamSide::Home) ? EKicksTeamSide::Away : EKicksTeamSide::Home;
	if (const AKicksTeamManager* OpponentManager = KicksGS->GetTeamManager(OpponentSide))
	{
		for (AKicksAthleteCharacter* Opponent : OpponentManager->GetRoster())
		{
			if (!Opponent || Opponent->IsSentOff() || (Call.SetPieceType == EKicksSetPieceType::Penalty && Opponent->IsGoalkeeper()))
			{
				continue;
			}

			const FVector OppLoc = Opponent->GetActorLocation();
			const float Dist2D = FVector::Dist2D(OppLoc, Call.SpotLocation);
			if (Dist2D < MinWallDistanceCm)
			{
				FVector PushDir(OppLoc.X - Call.SpotLocation.X, OppLoc.Y - Call.SpotLocation.Y, 0.0f);
				if (PushDir.IsNearlyZero())
				{
					const float OppGoalSign = (OpponentSide == EKicksTeamSide::Home) ? -1.0f : 1.0f;
					PushDir = FVector(OppGoalSign, 0.0f, 0.0f);
				}
				PushDir.Normalize();
				const FVector SafeLoc = FVector(Call.SpotLocation.X, Call.SpotLocation.Y, OppLoc.Z) + (PushDir * (MinWallDistanceCm + 40.0f));
				Opponent->SetActorLocation(SafeLoc, true);
			}
		}
	}
}
