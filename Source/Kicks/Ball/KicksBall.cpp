#include "Ball/KicksBall.h"
#include "Characters/KicksAthleteCharacter.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/KicksTypes.h"
#include "Net/UnrealNetwork.h"
#include "Kicks.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

AKicksBall::AKicksBall()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	SetReplicateMovement(true);
	bAlwaysRelevant = true;
	SetNetUpdateFrequency(60.0f);
	SetMinNetUpdateFrequency(30.0f);

	CollisionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("CollisionSphere"));
	CollisionSphere->InitSphereRadius(KicksPitchConstants::BallRadiusCm);
	CollisionSphere->SetCollisionProfileName(TEXT("PhysicsActor"));
	CollisionSphere->SetSimulatePhysics(true);
	CollisionSphere->SetLinearDamping(0.12f);
	CollisionSphere->SetAngularDamping(0.45f);
	CollisionSphere->BodyInstance.bUseCCD = true;
	SetRootComponent(CollisionSphere);

	BallMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BallMesh"));
	BallMesh->SetupAttachment(CollisionSphere);
	BallMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	GoalFrameHitSound = TSoftObjectPtr<USoundBase>(FSoftObjectPath(TEXT("/Game/Audio/S_KicksPost.S_KicksPost")));
}

void AKicksBall::BeginPlay()
{
	Super::BeginPlay();

	if (CollisionSphere)
	{
		CollisionSphere->SetMassOverrideInKg(NAME_None, BallMassKg, true);
		CollisionSphere->CanCharacterStepUpOn = ECB_No;
		CollisionSphere->SetNotifyRigidBodyCollision(true);
		CollisionSphere->OnComponentHit.AddUniqueDynamic(this, &AKicksBall::HandleBallHit);
	}
}

void AKicksBall::HandleBallHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit)
{
	if (!OtherActor || !OtherActor->ActorHasTag(TEXT("KicksGoalFrame")))
	{
		return;
	}

	const UWorld* World = GetWorld();
	const float Now = World ? World->GetTimeSeconds() : 0.0f;
	const float Speed = GetVelocity().Size();
	if (Speed < GoalFrameHitMinSpeed || (Now - LastGoalFrameSoundTime) < 0.25f)
	{
		return;
	}

	LastGoalFrameSoundTime = Now;
	UE_LOG(LogKicks, Log, TEXT("Bola: na trave (%s) a %.0f cm/s"), *OtherActor->GetName(), Speed);

	if (USoundBase* Sound = GoalFrameHitSound.LoadSynchronous())
	{
		UGameplayStatics::PlaySoundAtLocation(this, Sound, Hit.ImpactPoint, FMath::GetMappedRangeValueClamped(FVector2D(300.0f, 3000.0f), FVector2D(0.5f, 1.2f), Speed));
	}
}

void AKicksBall::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AKicksBall, CurrentControllerAthlete);
	DOREPLIFETIME(AKicksBall, LastTouchAthlete);
}

void AKicksBall::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!HasAuthority())
	{
		return;
	}

	if (ControlLockoutRemaining > 0.0f)
	{
		ControlLockoutRemaining = FMath::Max(0.0f, ControlLockoutRemaining - DeltaTime);
		if (ControlLockoutRemaining <= 0.0f)
		{
			LockedOutAthlete.Reset();
		}
	}

	if (DispossessedLockoutRemaining > 0.0f)
	{
		DispossessedLockoutRemaining = FMath::Max(0.0f, DispossessedLockoutRemaining - DeltaTime);
		if (DispossessedLockoutRemaining <= 0.0f)
		{
			DispossessedAthlete.Reset();
		}
	}

	ApplyAerodynamicsAndFriction(DeltaTime);
}

void AKicksBall::ApplyKickImpulse(
	const FVector& LinearVelocityImpulse,
	const FVector& AngularSpinRadPerSec,
	AKicksAthleteCharacter* Kicker,
	float ControlLockoutSeconds,
	bool bResetExistingVelocity)
{
	if (!HasAuthority() || !CollisionSphere)
	{
		return;
	}

	// O Chaos pode adormecer a bola durante a carga de um chute parado.
	CollisionSphere->WakeRigidBody();
	if (bResetExistingVelocity)
	{
		CollisionSphere->AddImpulse(LinearVelocityImpulse - GetBallVelocity(), NAME_None, true);
	}
	else
	{
		CollisionSphere->AddVelocityChangeImpulseAtLocation(LinearVelocityImpulse, GetActorLocation());
	}

	if (bResetExistingVelocity || !AngularSpinRadPerSec.IsNearlyZero())
	{
		CollisionSphere->SetPhysicsAngularVelocityInRadians(AngularSpinRadPerSec, false);
	}

	if (Kicker)
	{
		LastTouchAthlete = Kicker;
		if (CurrentControllerAthlete == Kicker)
		{
			CurrentControllerAthlete = nullptr;
		}
		if (ControlLockoutSeconds > 0.0f)
		{
			LockedOutAthlete = Kicker;
			ControlLockoutRemaining = ControlLockoutSeconds;
		}
	}
}

void AKicksBall::SetControlledVelocity(const FVector& TargetVelocity, AKicksAthleteCharacter* ControllerAthlete)
{
	if (!HasAuthority() || !CollisionSphere)
	{
		return;
	}

	if (!CollisionSphere->RigidBodyIsAwake() && TargetVelocity.SizeSquared2D() > 1.f)
	{
		CollisionSphere->WakeRigidBody();
	}
	CollisionSphere->SetPhysicsLinearVelocity(TargetVelocity, false);

	if (ControllerAthlete)
	{
		CurrentControllerAthlete = ControllerAthlete;
		LastTouchAthlete = ControllerAthlete;
	}
}

void AKicksBall::ReleaseControl(AKicksAthleteCharacter* PreviousController)
{
	if (!HasAuthority())
	{
		return;
	}

	if (!PreviousController || CurrentControllerAthlete == PreviousController)
	{
		CurrentControllerAthlete = nullptr;
	}
}

bool AKicksBall::CanBeControlledBy(const AKicksAthleteCharacter* Athlete) const
{
	if (!Athlete)
	{
		return false;
	}

	if (ControlLockoutRemaining > 0.0f && LockedOutAthlete.Get() == Athlete)
	{
		return false;
	}

	if (DispossessedLockoutRemaining > 0.0f && DispossessedAthlete.Get() == Athlete)
	{
		return false;
	}

	return CurrentControllerAthlete == nullptr || CurrentControllerAthlete == Athlete;
}

void AKicksBall::LockOutDispossessed(AKicksAthleteCharacter* Athlete, float Seconds)
{
	if (!HasAuthority() || !Athlete || Seconds <= 0.0f)
	{
		return;
	}
	DispossessedAthlete = Athlete;
	DispossessedLockoutRemaining = Seconds;
}

bool AKicksBall::IsGrounded() const
{
	if (!CollisionSphere)
	{
		return false;
	}

	const FVector Vel = CollisionSphere->GetPhysicsLinearVelocity();
	const bool bNearPitch = GetActorLocation().Z <= (PitchSurfaceZ + KicksPitchConstants::BallRadiusCm + GroundCheckToleranceCm);
	return bNearPitch && FMath::Abs(Vel.Z) < 40.0f;
}

FVector AKicksBall::GetBallVelocity() const
{
	return CollisionSphere ? CollisionSphere->GetPhysicsLinearVelocity() : FVector::ZeroVector;
}

void AKicksBall::ApplyAerodynamicsAndFriction(float DeltaTime)
{
	if (!CollisionSphere || !CollisionSphere->IsSimulatingPhysics())
	{
		return;
	}

	const FVector LinearVel = CollisionSphere->GetPhysicsLinearVelocity();
	const float Speed = LinearVel.Size();
	if (Speed < KINDA_SMALL_NUMBER)
	{
		return;
	}

	// 1. Arrasto aerodinâmico quadrático suave
	const FVector DragAccel = -LinearVel.GetSafeNormal() * (AirDragCoefficient * Speed * Speed);
	CollisionSphere->AddForce(DragAccel, NAME_None, true);

	// 2. Efeito Magnus (curva real no ar quando a bola tem spin)
	const FVector AngularVelRad = CollisionSphere->GetPhysicsAngularVelocityInRadians();
	if (!IsGrounded() && !AngularVelRad.IsNearlyZero(0.1f))
	{
		const FVector MagnusAccel = FVector::CrossProduct(AngularVelRad, LinearVel) * MagnusCoefficient;
		CollisionSphere->AddForce(MagnusAccel, NAME_None, true);
	}

	// 3. Atrito de rolamento consistente na grama (sem variação aleatória de RNG)
	if (IsGrounded())
	{
		FVector HorizontalVel(LinearVel.X, LinearVel.Y, 0.0f);
		const float HorizontalSpeed = HorizontalVel.Size();
		if (HorizontalSpeed > 1.0f)
		{
			const float NewSpeed = FMath::Max(0.0f, HorizontalSpeed - (GrassRollingDeceleration * DeltaTime));
			const FVector AdjustedVel = HorizontalVel.GetSafeNormal() * NewSpeed;
			CollisionSphere->SetPhysicsLinearVelocity(FVector(AdjustedVel.X, AdjustedVel.Y, LinearVel.Z), false);
		}
	}
}
