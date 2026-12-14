#include "Characters/KicksAthleteCharacter.h"
#include "AI/KicksAIController.h"
#include "AI/KicksTacticalAIComponent.h"
#include "Ball/KicksBall.h"
#include "Ball/KicksBallControlComponent.h"
#include "Characters/KicksAttributeComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequence.h"
#include "UObject/ConstructorHelpers.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Core/KicksGameState.h"
#include "Defending/KicksDefendingComponent.h"
#include "Dribbling/KicksDribblingComponent.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "Goalkeeper/KicksGoalkeeperComponent.h"
#include "Movement/KicksMovementComponent.h"
#include "Movement/KicksStaminaComponent.h"
#include "Net/UnrealNetwork.h"
#include "Passing/KicksPassingComponent.h"
#include "Shooting/KicksShootingComponent.h"

AKicksAthleteCharacter::AKicksAthleteCharacter(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer.SetDefaultSubobjectClass<UKicksMovementComponent>(ACharacter::CharacterMovementComponentName))
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	bAlwaysRelevant = true;
	SetNetUpdateFrequency(60.0f);
	SetMinNetUpdateFrequency(20.0f);
	AIControllerClass = AKicksAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	// Rotação controlada pela movimentação, não pelo yaw da câmera
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	GetCapsuleComponent()->InitCapsuleSize(34.0f, 90.0f);

	AttributeComponent = CreateDefaultSubobject<UKicksAttributeComponent>(TEXT("AttributeComponent"));
	StaminaComponent = CreateDefaultSubobject<UKicksStaminaComponent>(TEXT("StaminaComponent"));
	BallControlComponent = CreateDefaultSubobject<UKicksBallControlComponent>(TEXT("BallControlComponent"));
	PassingComponent = CreateDefaultSubobject<UKicksPassingComponent>(TEXT("PassingComponent"));
	ShootingComponent = CreateDefaultSubobject<UKicksShootingComponent>(TEXT("ShootingComponent"));
	DribblingComponent = CreateDefaultSubobject<UKicksDribblingComponent>(TEXT("DribblingComponent"));
	DefendingComponent = CreateDefaultSubobject<UKicksDefendingComponent>(TEXT("DefendingComponent"));
	GoalkeeperComponent = CreateDefaultSubobject<UKicksGoalkeeperComponent>(TEXT("GoalkeeperComponent"));
	TacticalAIComponent = CreateDefaultSubobject<UKicksTacticalAIComponent>(TEXT("TacticalAIComponent"));

	HomeKitMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/Materials/M_KicksKitHome.M_KicksKitHome")));
	AwayKitMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/Materials/M_KicksKitAway.M_KicksKitAway")));

	FallbackBodyMesh = TSoftObjectPtr<USkeletalMesh>(FSoftObjectPath(TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple")));
	FallbackBodyAnimClass = TSoftClassPtr<UAnimInstance>(FSoftObjectPath(TEXT("/Game/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed.ABP_Unarmed_C")));

	static ConstructorHelpers::FObjectFinder<UAnimSequence> Shot(TEXT("/Game/Characters/Mannequins/Anims/Football/AS_KicksShot"));
	static ConstructorHelpers::FObjectFinder<UAnimSequence> Standing(TEXT("/Game/Characters/Mannequins/Anims/Football/AS_KicksStandingTackle"));
	static ConstructorHelpers::FObjectFinder<UAnimSequence> Sliding(TEXT("/Game/Characters/Mannequins/Anims/Football/AS_KicksSlidingTackle"));
	ShotSequence = Shot.Object;
	static ConstructorHelpers::FObjectFinder<UAnimSequence> Catch(TEXT("/Game/Characters/Mannequins/Anims/Football/AS_KicksCatch"));
	static ConstructorHelpers::FObjectFinder<UAnimSequence> DiveLeft(TEXT("/Game/Characters/Mannequins/Anims/Football/AS_KicksDiveLeft"));
	static ConstructorHelpers::FObjectFinder<UAnimSequence> DiveRight(TEXT("/Game/Characters/Mannequins/Anims/Football/AS_KicksDiveRight"));
	CatchSequence = Catch.Object;
	static ConstructorHelpers::FObjectFinder<UAnimSequence> Ready(TEXT("/Game/Characters/Mannequins/Anims/Football/AS_KicksReady"));
	ReadySequence = Ready.Object;
	DiveLeftSequence = DiveLeft.Object;
	DiveRightSequence = DiveRight.Object;
	StandingSequence = Standing.Object;
	static ConstructorHelpers::FObjectFinder<UAnimSequence> SprintTackle(TEXT("/Game/Characters/Mannequins/Anims/Football/AS_KicksSprintTackle"));
	SprintTackleSequence = SprintTackle.Object;
	SlidingSequence = Sliding.Object;

	ShotSound = TSoftObjectPtr<USoundBase>(FSoftObjectPath(TEXT("/Game/Audio/S_KicksShot.S_KicksShot")));
	PerfectTimingShotSound = TSoftObjectPtr<USoundBase>(FSoftObjectPath(TEXT("/Game/Audio/S_KicksShotPerfect.S_KicksShotPerfect")));
	PassSound = TSoftObjectPtr<USoundBase>(FSoftObjectPath(TEXT("/Game/Audio/S_KicksPass.S_KicksPass")));
	GoalkeeperSaveSound = TSoftObjectPtr<USoundBase>(FSoftObjectPath(TEXT("/Game/Audio/S_KicksSave.S_KicksSave")));
	TackleSound = TSoftObjectPtr<USoundBase>(FSoftObjectPath(TEXT("/Game/Audio/S_KicksTackle.S_KicksTackle")));

	const auto FootballClip = [](const TCHAR* Name)
	{
		return TSoftObjectPtr<UAnimSequence>(FSoftObjectPath(FString::Printf(TEXT("/Game/Characters/Mannequins/Anims/Football/%s.%s"), Name, Name)));
	};
	DribbleSideSequence = FootballClip(TEXT("AS_KicksDribbleSide"));
	DribbleDragBackSequence = FootballClip(TEXT("AS_KicksDribbleDragBack"));
	DribbleStepoverSequence = FootballClip(TEXT("AS_KicksDribbleStepover"));
	DribbleSpinSequence = FootballClip(TEXT("AS_KicksDribbleSpin"));
	StumbleSequence = FootballClip(TEXT("AS_KicksStumble"));
	FallSequence = FootballClip(TEXT("AS_KicksFall"));
}

void AKicksAthleteCharacter::BeginPlay()
{
	Super::BeginPlay();
	ApplyFallbackAnimatedBody();
	ApplyTeamKitVisuals();
	BindActionFeedback();
	PreloadFeedbackAssets();
}

void AKicksAthleteCharacter::PreloadFeedbackAssets()
{
	// Carregar som e animação na hora do passe/chute travava o jogo por ~60 ms.
	if (GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	const TSoftObjectPtr<UAnimSequence> Clips[] = { DribbleSideSequence, DribbleDragBackSequence, DribbleStepoverSequence,
		DribbleSpinSequence, StumbleSequence, FallSequence };
	for (const TSoftObjectPtr<UAnimSequence>& Clip : Clips)
	{
		if (UAnimSequence* Loaded = Clip.LoadSynchronous())
		{
			PreloadedFeedbackAssets.Add(Loaded);
		}
	}
	const TSoftObjectPtr<USoundBase> Sounds[] = { ShotSound, PerfectTimingShotSound, PassSound, GoalkeeperSaveSound, TackleSound };
	for (const TSoftObjectPtr<USoundBase>& Sound : Sounds)
	{
		if (USoundBase* Loaded = Sound.LoadSynchronous())
		{
			PreloadedFeedbackAssets.Add(Loaded);
		}
	}
}

void AKicksAthleteCharacter::ApplyFallbackAnimatedBody()
{
	USkeletalMeshComponent* MeshComp = GetMesh();
	if (!MeshComp || MeshComp->GetSkeletalMeshAsset())
	{
		return; // o Blueprint já define um corpo próprio
	}

	USkeletalMesh* BodyMesh = FallbackBodyMesh.LoadSynchronous();
	if (!BodyMesh)
	{
		return; // manequim não importado: mantém o greybox
	}

	MeshComp->SetSkeletalMeshAsset(BodyMesh);
	MeshComp->SetRelativeLocationAndRotation(FVector(0.0f, 0.0f, -90.0f), FRotator(0.0f, -90.0f, 0.0f));
	if (UClass* AnimClass = FallbackBodyAnimClass.LoadSynchronous())
	{
		MeshComp->SetAnimInstanceClass(AnimClass);
	}

	if (bHideGreyboxWhenAnimated)
	{
		TArray<UStaticMeshComponent*> MeshComponents;
		GetComponents<UStaticMeshComponent>(MeshComponents);
		for (UStaticMeshComponent* Greybox : MeshComponents)
		{
			if (Greybox && Greybox->GetAttachParent() == GetCapsuleComponent())
			{
				Greybox->SetHiddenInGame(true);
			}
		}
	}
}

void AKicksAthleteCharacter::BindActionFeedback()
{
	if (ShootingComponent)
	{
		ShootingComponent->OnShotExecuted.AddUniqueDynamic(this, &AKicksAthleteCharacter::HandleShotExecutedFeedback);
	}
	if (PassingComponent)
	{
		PassingComponent->OnPassExecuted.AddUniqueDynamic(this, &AKicksAthleteCharacter::HandlePassExecutedFeedback);
	}
	if (DribblingComponent)
	{
		DribblingComponent->OnSkillMoveExecuted.AddUniqueDynamic(this, &AKicksAthleteCharacter::HandleSkillMoveExecutedFeedback);
	}
	if (GoalkeeperComponent)
	{
		GoalkeeperComponent->OnGoalkeeperSave.AddUniqueDynamic(this, &AKicksAthleteCharacter::HandleGoalkeeperSaveFeedback);
	}
}

void AKicksAthleteCharacter::PlayActionFeedback(UAnimMontage* Montage, const TSoftObjectPtr<USoundBase>& Sound, float VolumeMultiplier)
{
	if (Montage && GetMesh() && GetMesh()->GetAnimInstance())
	{
		PlayAnimMontage(Montage);
	}

	if (USoundBase* SoundAsset = Sound.LoadSynchronous())
	{
		UGameplayStatics::PlaySoundAtLocation(this, SoundAsset, GetActorLocation(), FMath::Clamp(VolumeMultiplier, 0.1f, 2.0f));
	}
}

void AKicksAthleteCharacter::HandleShotExecutedFeedback(EKicksShotType ShotType, EKicksTimingResult TimingResult, float FinalPower01)
{
	const bool bPerfect = (TimingResult == EKicksTimingResult::GreenPerfect) && !PerfectTimingShotSound.IsNull();
	PlayActionFeedback(nullptr, bPerfect ? PerfectTimingShotSound : ShotSound, FMath::Lerp(0.7f, 1.2f, FinalPower01));
}

void AKicksAthleteCharacter::HandlePassExecutedFeedback(EKicksPassType PassType, float Power01)
{
	PlayActionFeedback(PassMontage, PassSound, FMath::Lerp(0.6f, 1.0f, Power01));
}

UAnimMontage* AKicksAthleteCharacter::PlayFootballAnimation(UAnimMontage* Override, UAnimSequence* Sequence, float Rate)
{
	UAnimInstance* Anim = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr;
	if (!Anim || GetNetMode() == NM_DedicatedServer)
	{
		return nullptr;
	}
	if (Override)
	{
		return Anim->Montage_Play(Override) > 0.f ? Override : nullptr;
	}
	return Sequence ? Anim->PlaySlotAnimationAsDynamicMontage(Sequence, TEXT("DefaultSlot"), 0.055f, 0.12f, Rate) : nullptr;
}

void AKicksAthleteCharacter::Multicast_SetShotWindUp_Implementation(bool bStarting, float WindUpSeconds)
{
	if (bStarting)
	{
		// O contato com a bola está no quadro 13 da sequência a 60 Hz.
		const float Rate = (13.f / 60.f) / FMath::Max(WindUpSeconds, 0.01f);
		ActiveShotAnimation = PlayFootballAnimation(ShotMontage, ShotSequence, Rate);
	}
	else if (ActiveShotAnimation)
	{
		if (UAnimInstance* Anim = GetMesh()->GetAnimInstance())
		{
			Anim->Montage_Stop(0.06f, ActiveShotAnimation);
		}
		ActiveShotAnimation = nullptr;
	}
}

void AKicksAthleteCharacter::Multicast_StartTackle_Implementation(EKicksTackleType Type, float DurationSeconds, bool bLunge)
{
	const bool bSliding = Type == EKicksTackleType::Sliding;
	const float Duration = FMath::Max(DurationSeconds, 0.01f);
	if (bSliding)
	{
		PlayFootballAnimation(SlidingTackleMontage, SlidingSequence, (58.f / 60.f) / Duration);
	}
	else if (bLunge && SprintTackleSequence)
	{
		PlayFootballAnimation(nullptr, SprintTackleSequence, SprintTackleSequence->GetPlayLength() / Duration);
	}
	else
	{
		PlayFootballAnimation(TackleMontage, StandingSequence, (26.f / 60.f) / Duration);
	}
	PlayActionFeedback(nullptr, TackleSound);
}

void AKicksAthleteCharacter::HandleSkillMoveExecutedFeedback(EKicksSkillMoveType SkillMove, bool bSpamPenalized)
{
	if (SkillMoveMontage)
	{
		PlayActionFeedback(SkillMoveMontage, TSoftObjectPtr<USoundBase>());
		return;
	}

	TSoftObjectPtr<UAnimSequence> Clip;
	switch (SkillMove)
	{
	case EKicksSkillMoveType::DragBack:
	case EKicksSkillMoveType::HeelToHeel:
		Clip = DribbleDragBackSequence;
		break;
	case EKicksSkillMoveType::Stepover:
	case EKicksSkillMoveType::Elastico:
	case EKicksSkillMoveType::BodyFeint:
		Clip = DribbleStepoverSequence;
		break;
	case EKicksSkillMoveType::Roulette:
	case EKicksSkillMoveType::McGeadySpin:
		Clip = DribbleSpinSequence;
		break;
	case EKicksSkillMoveType::KnockOn:
	case EKicksSkillMoveType::FlickUp:
		Clip = TSoftObjectPtr<UAnimSequence>(); // usa o gesto de passe (toque curto)
		break;
	default:
		Clip = DribbleSideSequence;
		break;
	}

	const FKicksSkillMoveProfile Profile = UKicksDribblingComponent::GetSkillMoveProfile(SkillMove, GetActorForwardVector(), GetActorRightVector(), 1.0f);
	if (UAnimSequence* Sequence = Clip.LoadSynchronous())
	{
		PlayFootballAnimation(nullptr, Sequence, Sequence->GetPlayLength() / FMath::Max(Profile.DurationSec, 0.1f));
	}
	else
	{
		PlayActionFeedback(PassMontage, TSoftObjectPtr<USoundBase>());
	}
}

void AKicksAthleteCharacter::ApplyContactStagger(const FVector& PushDir, float PushSpeed, float LockSeconds, bool bFall)
{
	if (!HasAuthority() || IsSentOff())
	{
		return;
	}

	if (UKicksMovementComponent* MoveComp = GetKicksMovement())
	{
		const FVector Push = PushDir.GetSafeNormal2D() * PushSpeed;
		MoveComp->Velocity = FVector(Push.X, Push.Y, MoveComp->Velocity.Z);
		MoveComp->SetMovementLocked(true);
	}
	CancelActionIntent();

	StaggerRemainingSec = FMath::Max(StaggerRemainingSec, LockSeconds);
	GetWorldTimerManager().SetTimer(StaggerTimerHandle, this, &AKicksAthleteCharacter::EndStagger, StaggerRemainingSec, false);
	Multicast_PlayStagger(bFall, LockSeconds);
}

void AKicksAthleteCharacter::EndStagger()
{
	StaggerRemainingSec = 0.0f;
	// Não destrava se o próprio atleta estiver no meio de um bote/carrinho.
	if (DefendingComponent && DefendingComponent->IsDefendingActionBusy())
	{
		return;
	}
	if (UKicksMovementComponent* MoveComp = GetKicksMovement())
	{
		MoveComp->SetMovementLocked(false);
	}
}

void AKicksAthleteCharacter::Multicast_PlayStagger_Implementation(bool bFall, float DurationSeconds)
{
	UAnimSequence* Sequence = (bFall ? FallSequence : StumbleSequence).LoadSynchronous();
	if (Sequence)
	{
		PlayFootballAnimation(nullptr, Sequence, Sequence->GetPlayLength() / FMath::Max(DurationSeconds, 0.1f));
	}
	PlayActionFeedback(nullptr, TackleSound, bFall ? 1.0f : 0.6f);
}

void AKicksAthleteCharacter::SetIncomingPass(const FVector& TargetPoint, float ExpireTimeSeconds, bool bThroughBall)
{
	IncomingPassTarget = TargetPoint;
	IncomingPassExpireTime = ExpireTimeSeconds;
	bIncomingThroughBall = bThroughBall;
}

bool AKicksAthleteCharacter::HasIncomingPass() const
{
	const UWorld* World = GetWorld();
	return World && IncomingPassExpireTime > World->GetTimeSeconds() && !HasBallControl();
}

void AKicksAthleteCharacter::UpdateKeeperStance(bool bReady)
{
	auto* Anim = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr;
	if (!Anim || !ReadySequence || GetNetMode() == NM_DedicatedServer) return;
	if (!bReady)
	{
		if (ReadyMontage && Anim->Montage_IsPlaying(ReadyMontage)) Anim->Montage_Stop(0.1f, ReadyMontage);
		ReadyMontage = nullptr;
	}
	else if (!Anim->IsAnyMontagePlaying())
	{
		ReadyMontage = Anim->PlaySlotAnimationAsDynamicMontage(ReadySequence, TEXT("DefaultSlot"), 0.14f, 0.12f, 1.f, 10000);
	}
}

void AKicksAthleteCharacter::Multicast_StartSave_Implementation(int32 Side)
{
	UAnimSequence* Sequence = Side == 0 ? CatchSequence.Get() : (Side < 0 ? DiveLeftSequence.Get() : DiveRightSequence.Get());
	PlayFootballAnimation(GoalkeeperSaveMontage, Sequence, 1.f);
}

void AKicksAthleteCharacter::HandleGoalkeeperSaveFeedback(EKicksSaveResult SaveResult, float IncomingBallSpeed)
{
	PlayActionFeedback(nullptr, GoalkeeperSaveSound);
}

void AKicksAthleteCharacter::OnRep_TeamSide()
{
	ApplyTeamKitVisuals();
}

void AKicksAthleteCharacter::ApplyTeamKitVisuals()
{
	UMaterialInterface* HomeMat = HomeKitMaterial.LoadSynchronous();
	UMaterialInterface* AwayMat = AwayKitMaterial.LoadSynchronous();
	if (!HomeMat || !AwayMat)
	{
		return;
	}

	UMaterialInterface* DesiredMat = (TeamSide == EKicksTeamSide::Away) ? AwayMat : HomeMat;

	// Corpo animado: o uniforme é a cor do time aplicada à malha inteira (roxo = casa, carbono = visitante).
	if (USkeletalMeshComponent* BodyMesh = GetMesh())
	{
		if (BodyMesh->GetSkeletalMeshAsset())
		{
			for (int32 SlotIndex = 0; SlotIndex < BodyMesh->GetNumMaterials(); ++SlotIndex)
			{
				BodyMesh->SetMaterial(SlotIndex, DesiredMat);
			}
		}
	}

	TArray<UStaticMeshComponent*> MeshComponents;
	GetComponents<UStaticMeshComponent>(MeshComponents);
	for (UStaticMeshComponent* MeshComp : MeshComponents)
	{
		const UMaterialInterface* CurrentMat = MeshComp ? MeshComp->GetMaterial(0) : nullptr;
		if (CurrentMat && (CurrentMat == HomeMat || CurrentMat == AwayMat) && CurrentMat != DesiredMat)
		{
			MeshComp->SetMaterial(0, DesiredMat);
		}
	}
}

void AKicksAthleteCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AKicksAthleteCharacter, TeamSide);
	DOREPLIFETIME(AKicksAthleteCharacter, bIsHumanControlled);
	DOREPLIFETIME(AKicksAthleteCharacter, FormationSlotIndex);
	DOREPLIFETIME(AKicksAthleteCharacter, YellowCardCount);
	DOREPLIFETIME(AKicksAthleteCharacter, bIsSentOff);
	DOREPLIFETIME(AKicksAthleteCharacter, AthleteDisplayName);
	DOREPLIFETIME(AKicksAthleteCharacter, PrimaryRole);
}

void AKicksAthleteCharacter::SetTeamSide(EKicksTeamSide NewTeamSide)
{
	if (HasAuthority())
	{
		TeamSide = NewTeamSide;
		ApplyTeamKitVisuals();
	}
}

void AKicksAthleteCharacter::SetHumanControlled(bool bNewHumanControlled)
{
	bIsHumanControlled = bNewHumanControlled;
	if (!bIsHumanControlled)
	{
		SetSprintIntent(false);
		SetShieldIntent(false);
		SetJockeyIntent(false);
		CancelActionIntent();
	}
	else if (TacticalAIComponent)
	{
		TacticalAIComponent->ClearRunCommand();
		SetJockeyIntent(false);
	}
}

void AKicksAthleteCharacter::SetFormationSlotIndex(int32 NewSlotIndex)
{
	if (HasAuthority())
	{
		FormationSlotIndex = NewSlotIndex;
	}
}

void AKicksAthleteCharacter::ApplyProceduralProfile(const FKicksProceduralAthleteRecord& Profile)
{
	if (!HasAuthority())
	{
		return;
	}

	if (!Profile.FullName.IsEmpty())
	{
		AthleteDisplayName = Profile.FullName;
	}
	PrimaryRole = Profile.PrimaryRole;

	if (AttributeComponent)
	{
		AttributeComponent->SetStats(Profile.Stats);
	}
	if (StaminaComponent)
	{
		StaminaComponent->ResetFullStamina();
	}
}

void AKicksAthleteCharacter::AddCard(EKicksCardType CardType)
{
	if (!HasAuthority() || bIsSentOff || CardType == EKicksCardType::None)
	{
		return;
	}

	if (CardType == EKicksCardType::Yellow)
	{
		++YellowCardCount;
		if (YellowCardCount >= 2)
		{
			bIsSentOff = true;
		}
	}
	else if (CardType == EKicksCardType::Red)
	{
		bIsSentOff = true;
	}

	if (bIsSentOff)
	{
		SetHumanControlled(false);
		if (BallControlComponent)
		{
			BallControlComponent->ReleaseBallControl();
		}
		if (GoalkeeperComponent)
		{
			GoalkeeperComponent->SetIsGoalkeeperActive(false);
		}
		GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		SetActorHiddenInGame(true);
		SetActorTickEnabled(false);
	}
}

void AKicksAthleteCharacter::ApplyMoveIntent(const FVector2D& WorldMoveDirection)
{
	if (WorldMoveDirection.IsNearlyZero())
	{
		LastMoveIntentWorld = FVector::ZeroVector;
		return;
	}

	const FVector MoveDir(WorldMoveDirection.X, WorldMoveDirection.Y, 0.0f);
	LastMoveIntentWorld = MoveDir.GetSafeNormal();
	AddMovementInput(LastMoveIntentWorld, FMath::Clamp(WorldMoveDirection.Size(), 0.0f, 1.0f));
}

void AKicksAthleteCharacter::SetSprintIntent(bool bWantsSprint)
{
	if (UKicksMovementComponent* MoveComp = GetKicksMovement())
	{
		MoveComp->SetWantsToSprint(bWantsSprint);
	}
}

void AKicksAthleteCharacter::SetShieldIntent(bool bWantsShield)
{
	if (UKicksMovementComponent* MoveComp = GetKicksMovement())
	{
		MoveComp->SetWantsToShield(bWantsShield);
	}
	if (BallControlComponent)
	{
		BallControlComponent->SetShielding(bWantsShield);
	}
}

void AKicksAthleteCharacter::BeginPassIntent(EKicksPassType PassType)
{
	if (ShootingComponent && ShootingComponent->IsChargingOrWindingUp())
	{
		ShootingComponent->CancelShot();
		if (PassType == EKicksPassType::Short && HasBallControl() && DribblingComponent
			&& DribblingComponent->CanPerformSkillMove(EKicksSkillMoveType::FakeShotStop))
		{
			DribblingComponent->TriggerFakeShotStop();
			return;
		}
	}
	if (PassingComponent)
	{
		PassingComponent->BeginPassCharge(PassType);
	}
}

void AKicksAthleteCharacter::ReleasePassIntent()
{
	if (PassingComponent)
	{
		PassingComponent->ReleasePassCharge();
	}
}

void AKicksAthleteCharacter::BeginShotIntent(EKicksShotType ShotType, float HalfRttCompensationSec)
{
	if (PassingComponent && PassingComponent->IsChargingPass())
	{
		PassingComponent->CancelPassCharge();
	}
	if (ShootingComponent)
	{
		ShootingComponent->BeginShotCharge(ShotType, HalfRttCompensationSec);
	}
}

void AKicksAthleteCharacter::ReleaseShotIntent()
{
	if (ShootingComponent)
	{
		ShootingComponent->ReleaseShotCharge();
	}
}

void AKicksAthleteCharacter::CancelActionIntent()
{
	if (PassingComponent)
	{
		PassingComponent->CancelPassCharge();
	}
	if (ShootingComponent)
	{
		ShootingComponent->CancelShot();
	}
	if (DribblingComponent)
	{
		DribblingComponent->CancelSkillMove();
	}
}

void AKicksAthleteCharacter::ApplySkillStickIntent(const FVector2D& WorldStickAxis, bool bL1Held, bool bSprintHeld)
{
	if (DribblingComponent)
	{
		DribblingComponent->ProcessSkillStickInput(WorldStickAxis, bL1Held, bSprintHeld);
	}
}

void AKicksAthleteCharacter::ResetSkillStickIntent()
{
	if (DribblingComponent)
	{
		DribblingComponent->ResetStickNeutral();
	}
}

void AKicksAthleteCharacter::TriggerFlickUpIntent()
{
	if (DribblingComponent)
	{
		DribblingComponent->TriggerFlickUp();
	}
}

void AKicksAthleteCharacter::SetJockeyIntent(bool bWantsJockey)
{
	if (DefendingComponent)
	{
		DefendingComponent->SetJockeying(bWantsJockey);
	}
}

void AKicksAthleteCharacter::PerformStandingTackleIntent(bool bLunge)
{
	if (DefendingComponent)
	{
		DefendingComponent->PerformStandingTackle(bLunge);
	}
}

void AKicksAthleteCharacter::PerformSlidingTackleIntent()
{
	if (DefendingComponent)
	{
		DefendingComponent->PerformSlidingTackle();
	}
}

UKicksMovementComponent* AKicksAthleteCharacter::GetKicksMovement() const
{
	return Cast<UKicksMovementComponent>(GetCharacterMovement());
}

bool AKicksAthleteCharacter::HasBallControl() const
{
	return BallControlComponent ? BallControlComponent->HasBallControl() : false;
}

bool AKicksAthleteCharacter::IsShielding() const
{
	return BallControlComponent ? BallControlComponent->IsShielding() : false;
}

bool AKicksAthleteCharacter::IsGoalkeeper() const
{
	return GoalkeeperComponent ? GoalkeeperComponent->IsGoalkeeperActive() : false;
}

bool AKicksAthleteCharacter::IsInOffensiveActionRange() const
{
	if (HasBallControl())
	{
		return true;
	}

	if (const UWorld* World = GetWorld())
	{
		if (const AKicksGameState* KicksGS = World->GetGameState<AKicksGameState>())
		{
			if (const AKicksBall* MatchBall = KicksGS->GetMatchBall())
			{
				const FVector AthleteLoc = GetActorLocation();
				const FVector BallLoc = MatchBall->GetActorLocation();
				const float Dist2D = FVector::Dist2D(AthleteLoc, BallLoc);
				const float HeightDelta = FMath::Abs(BallLoc.Z - AthleteLoc.Z);
				return Dist2D <= 150.0f && HeightDelta <= 125.0f && MatchBall->CanBeControlledBy(this);
			}
		}
	}

	return false;
}
