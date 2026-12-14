#include "Ball/KicksBallControlComponent.h"
#include "Kicks.h"
#include "Ball/KicksBall.h"
#include "Characters/KicksAthleteCharacter.h"
#include "Characters/KicksAttributeComponent.h"
#include "Core/KicksGameState.h"
#include "Match/KicksRefereeManager.h"
#include "Controllers/KicksTeamPlayerController.h"
#include "Shooting/KicksShootingComponent.h"
#include "Passing/KicksPassingComponent.h"
#include "Defending/KicksDefendingComponent.h"
#include "Core/KicksTypes.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "Movement/KicksMovementComponent.h"
#include "Net/UnrealNetwork.h"

UKicksBallControlComponent::UKicksBallControlComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	SetIsReplicatedByDefault(true);
}

void UKicksBallControlComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(UKicksBallControlComponent, bHasBallControl);
	DOREPLIFETIME(UKicksBallControlComponent, bIsShielding);
}

void UKicksBallControlComponent::SetShielding(bool bNewShielding)
{
	bIsShielding = bNewShielding;
}

void UKicksBallControlComponent::ReleaseBallControl()
{
	AKicksAthleteCharacter* Athlete = Cast<AKicksAthleteCharacter>(GetOwner());
	if (bHasBallControl)
	{
		if (Athlete && Athlete->GetShootingComponent())
		{
			Athlete->GetShootingComponent()->AbortShot();
			Athlete->GetPassingComponent()->CancelPassCharge();
		}
		UE_LOG(LogKicks, Verbose, TEXT("Posse: %s perdeu/soltou a bola"), Athlete ? *Athlete->GetAthleteDisplayName() : TEXT("?"));
	}
	if (ControlledBall.IsValid())
	{
		ControlledBall->ReleaseControl(Athlete);
	}

	bHasBallControl = false;
	ControlledBall.Reset();
}

bool UKicksBallControlComponent::ClaimTackledBall(AKicksBall* Ball)
{
	auto* Athlete = Cast<AKicksAthleteCharacter>(GetOwner());
	if (!Athlete || !Athlete->HasAuthority() || !Ball || !Ball->CanBeControlledBy(Athlete)
		|| FVector::Dist2D(Athlete->GetActorLocation(), Ball->GetActorLocation()) >= ControlLoseRadiusCm)
	{
		return false;
	}
	if (Athlete->GetDefendingComponent()->IsJockeying())
	{
		Athlete->SetJockeyIntent(false);
		Athlete->SetShieldIntent(true);
	}
	HandleFirstTouchAcquire(Athlete, Ball);
	return true;
}

void UKicksBallControlComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	AKicksAthleteCharacter* Athlete = Cast<AKicksAthleteCharacter>(GetOwner());
	if (!Athlete || !Athlete->HasAuthority() || Athlete->IsSentOff() || Athlete->IsHidden() || Athlete->IsGoalkeeper())
	{
		return;
	}

	if (DribbleTouchRemaining > 0.0f)
	{
		DribbleTouchRemaining = FMath::Max(0.0f, DribbleTouchRemaining - DeltaTime);
	}

	const auto* State = GetWorld()->GetGameState<AKicksGameState>();
	if (State && State->GetMatchPhase() == EKicksMatchPhase::Kickoff) return;
	// Na bola parada só o time que vai cobrar pode dominar a bola.
	if (State && State->GetMatchPhase() == EKicksMatchPhase::SetPiece && State->GetRefereeManager())
	{
		const AKicksAthleteCharacter* Owner = Cast<AKicksAthleteCharacter>(GetOwner());
		const EKicksTeamSide Awarded = State->GetRefereeManager()->GetActiveSetPieceCall().AwardedTeam;
		if (Owner && Awarded != EKicksTeamSide::None && Owner->GetTeamSide() != Awarded)
		{
			return;
		}
	}
	AKicksBall* MatchBall = ResolveMatchBall();
	if (!MatchBall)
	{
		if (bHasBallControl)
		{
			ReleaseBallControl();
		}
		return;
	}

	const FVector AthleteLoc = Athlete->GetActorLocation();
	const FVector BallLoc = MatchBall->GetActorLocation();
	const float Dist2D = FVector::Dist2D(AthleteLoc, BallLoc);
	const float HeightDelta = FMath::Abs(BallLoc.Z - AthleteLoc.Z);

	if (!bHasBallControl)
	{
		// Quem tropeçou/caiu no contato não domina a bola até se recompor.
		if (!Athlete->IsStaggered() && Dist2D <= ControlAcquireRadiusCm && HeightDelta <= MaxControlHeightCm && MatchBall->CanBeControlledBy(Athlete))
		{
			HandleFirstTouchAcquire(Athlete, MatchBall);
		}
		return;
	}

	if (ControlledBall.Get() != MatchBall || Dist2D > ControlLoseRadiusCm || HeightDelta > (MaxControlHeightCm * 1.25f)
		|| MatchBall->GetCurrentControllerAthlete() != Athlete)
	{
		ReleaseBallControl();
		return;
	}

	UpdateDribbleFollow(Athlete, MatchBall);
}

AKicksBall* UKicksBallControlComponent::ResolveMatchBall() const
{
	if (const UWorld* World = GetWorld())
	{
		if (const AKicksGameState* KicksGS = World->GetGameState<AKicksGameState>())
		{
			return KicksGS->GetMatchBall();
		}
	}
	return nullptr;
}

FVector UKicksBallControlComponent::GetDesiredControlDirection(const AKicksAthleteCharacter* Athlete) const
{
	const FVector MoveIntent = Athlete->GetLastMoveIntentWorld();
	if (!MoveIntent.IsNearlyZero())
	{
		return MoveIntent.GetSafeNormal2D();
	}
	return Athlete->GetActorForwardVector().GetSafeNormal2D();
}

void UKicksBallControlComponent::HandleFirstTouchAcquire(AKicksAthleteCharacter* Athlete, AKicksBall* Ball)
{
	bHasBallControl = true;
	ControlledBall = Ball;
	// A recepção real prevalece sobre a previsão do passe ou a seleção defensiva.
	if (!Athlete->IsHumanControlled() && Athlete->GetTeamSide() != EKicksTeamSide::None)
	{
		for (auto It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
		{
			auto* PC = Cast<AKicksTeamPlayerController>(It->Get());
			auto* Previous = PC ? PC->GetActiveAthlete() : nullptr;
			if (Previous && Previous->GetTeamSide() == Athlete->GetTeamSide())
			{
				Athlete->ApplyMoveIntent(FVector2D::ZeroVector);
				PC->SetActiveAthlete(Athlete);
				break;
			}
		}
	}
	UE_LOG(LogKicks, Verbose, TEXT("Posse: %s dominou a bola"), *Athlete->GetAthleteDisplayName());

	const UKicksAttributeComponent* AttrComp = Athlete->GetAttributeComponent();
	const UKicksMovementComponent* MoveComp = Athlete->GetKicksMovement();

	const float BallControlNorm = AttrComp ? AttrComp->GetNormalizedBallControl() : 0.5f;
	const bool bHasSilkTouch = AttrComp && AttrComp->HasPlayStyle(EKicksPlayStyle::SilkFirstTouch);
	const bool bSprinting = MoveComp && MoveComp->IsSprinting();

	const FVector DesiredDir = GetDesiredControlDirection(Athlete);
	const float BaseLead = bIsShielding ? ShieldDribbleLeadCm : (bSprinting ? SprintDribbleLeadCm : WalkDribbleLeadCm);
	// Melhor controle de bola e SilkFirstTouch amortecem o primeiro toque mais perto do corpo, mantendo fluidez no Sprint
	float TouchLead = BaseLead * FMath::Lerp(1.12f, 0.92f, BallControlNorm);
	if (bHasSilkTouch)
	{
		TouchLead *= 0.85f;
	}

	const FVector AthleteVel = Athlete->GetVelocity();
	const FVector TargetPointXY = FVector(Athlete->GetActorLocation().X, Athlete->GetActorLocation().Y, 0.0f) + (DesiredDir * TouchLead);
	const FVector BallLoc = Ball->GetActorLocation();
	const FVector BallLocXY(BallLoc.X, BallLoc.Y, 0.0f);

	FVector TargetVelXY = FVector(AthleteVel.X, AthleteVel.Y, 0.0f) + ((TargetPointXY - BallLocXY) * DribbleFollowGain);
	TargetVelXY = TargetVelXY.GetClampedToMaxSize(MaxControlledBallSpeed);

	// Bola alta: amortece no peito/coxa e puxa para o pé; rasteira: só abafa o quique.
	const float CurrentVelZ = Ball->GetBallVelocity().Z;
	const float TrapVelZ = ComputeControlledVelZ(Athlete, Ball);
	const float DampedVelZ = TrapVelZ < CurrentVelZ ? TrapVelZ : FMath::Clamp(CurrentVelZ * 0.25f, -150.0f, 150.0f);

	Ball->SetControlledVelocity(FVector(TargetVelXY.X, TargetVelXY.Y, DampedVelZ), Athlete);
}

void UKicksBallControlComponent::UpdateDribbleFollow(AKicksAthleteCharacter* Athlete, AKicksBall* Ball)
{
	const UKicksAttributeComponent* AttrComp = Athlete->GetAttributeComponent();
	const UKicksMovementComponent* MoveComp = Athlete->GetKicksMovement();

	const float CloseDribbleNorm = AttrComp ? AttrComp->GetNormalizedCloseDribbling() : 0.5f;
	const bool bSprinting = MoveComp && MoveComp->IsSprinting();

	const bool bTouching = DribbleTouchRemaining > 0.0f && !DribbleTouchDir.IsNearlyZero();
	const FVector DesiredDir = bTouching ? DribbleTouchDir : GetDesiredControlDirection(Athlete);
	float LeadDistance = WalkDribbleLeadCm;

	if (bIsShielding)
	{
		LeadDistance = ShieldDribbleLeadCm;
	}
	else if (bSprinting)
	{
		LeadDistance = SprintDribbleLeadCm;
	}
	else
	{
		LeadDistance = WalkDribbleLeadCm * FMath::Lerp(1.08f, 0.88f, CloseDribbleNorm);
	}
	if (bTouching)
	{
		LeadDistance *= DribbleTouchLeadScale;
	}

	const FVector AthleteLoc = Athlete->GetActorLocation();
	const FVector AthleteVel = Athlete->GetVelocity();
	const FVector TargetPointXY = FVector(AthleteLoc.X, AthleteLoc.Y, 0.0f) + (DesiredDir * LeadDistance);

	const FVector BallLoc = Ball->GetActorLocation();
	const FVector BallLocXY(BallLoc.X, BallLoc.Y, 0.0f);

	FVector TargetVelXY = FVector(AthleteVel.X, AthleteVel.Y, 0.0f) + ((TargetPointXY - BallLocXY) * DribbleFollowGain);
	TargetVelXY = TargetVelXY.GetClampedToMaxSize(MaxControlledBallSpeed);

	Ball->SetControlledVelocity(FVector(TargetVelXY.X, TargetVelXY.Y, ComputeControlledVelZ(Athlete, Ball)), Athlete);
}

void UKicksBallControlComponent::ApplyDribbleTouch(const FVector& TouchDir, float Duration, float LeadScale)
{
	const FVector Dir2D = FVector(TouchDir.X, TouchDir.Y, 0.0f).GetSafeNormal();
	if (Dir2D.IsNearlyZero() || Duration <= 0.0f)
	{
		DribbleTouchRemaining = 0.0f;
		return;
	}
	DribbleTouchDir = Dir2D;
	DribbleTouchRemaining = Duration;
	// O toque leva a bola um pouco mais longe do pé, mas nunca além do raio em que a posse se perde.
	DribbleTouchLeadScale = FMath::Clamp(LeadScale, 0.5f, 1.8f);
}

float UKicksBallControlComponent::ComputeControlledVelZ(const AKicksAthleteCharacter* Athlete, const AKicksBall* Ball) const
{
	const float CurrentVelZ = Ball->GetBallVelocity().Z;
	const UCapsuleComponent* Capsule = Athlete->GetCapsuleComponent();
	const float GroundZ = Athlete->GetActorLocation().Z - (Capsule ? Capsule->GetScaledCapsuleHalfHeight() : 92.0f);
	const float BallRestZ = GroundZ + KicksPitchConstants::BallRadiusCm;
	const float HeightAboveFoot = Ball->GetActorLocation().Z - BallRestZ;
	if (HeightAboveFoot <= GetAerialTrapHeightCm())
	{
		return CurrentVelZ;
	}
	// Acima do pé a bola dominada desce firme (sem ficar presa no peito), sem pancada que a faça quicar alto.
	return FMath::Clamp(CurrentVelZ, -AerialTrapDropSpeed * 1.6f, -AerialTrapDropSpeed);
}
