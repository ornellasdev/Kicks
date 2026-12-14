#pragma once

#include "CoreMinimal.h"
#include "Core/KicksTypes.h"
#include "GameFramework/Character.h"
#include "KicksAthleteCharacter.generated.h"

class UKicksAttributeComponent;
class UKicksBallControlComponent;
class UKicksDefendingComponent;
class UKicksDribblingComponent;
class UKicksGoalkeeperComponent;
class UKicksMovementComponent;
class UKicksPassingComponent;
class UKicksShootingComponent;
class UKicksStaminaComponent;
class UKicksTacticalAIComponent;
class UMaterialInterface;
class UAnimInstance;
class UAnimMontage;
class UAnimSequence;
class USkeletalMesh;
class USoundBase;

/**
 * Atleta jogável do KICKS.
 * Desacoplado de quem o controla: aceita intenções tanto de AKicksTeamPlayerController (1v1),
 * quanto de AKicksProPlayerController (Kicks Clubs) ou AKicksAIController.
 */
UCLASS()
class KICKS_API AKicksAthleteCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	explicit AKicksAthleteCharacter(const FObjectInitializer& ObjectInitializer);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(BlueprintCallable, Category = "Kicks|Athlete|Input")
	void ApplyMoveIntent(const FVector2D& WorldMoveDirection);

	UFUNCTION(BlueprintCallable, Category = "Kicks|Athlete|Input")
	void SetSprintIntent(bool bWantsSprint);

	UFUNCTION(BlueprintCallable, Category = "Kicks|Athlete|Input")
	void SetShieldIntent(bool bWantsShield);

	UFUNCTION(BlueprintCallable, Category = "Kicks|Athlete|Input")
	void BeginPassIntent(EKicksPassType PassType);

	UFUNCTION(BlueprintCallable, Category = "Kicks|Athlete|Input")
	void ReleasePassIntent();

	UFUNCTION(BlueprintCallable, Category = "Kicks|Athlete|Input")
	void BeginShotIntent(EKicksShotType ShotType, float HalfRttCompensationSec = 0.0f);

	UFUNCTION(BlueprintCallable, Category = "Kicks|Athlete|Input")
	void ReleaseShotIntent();

	UFUNCTION(BlueprintCallable, Category = "Kicks|Athlete|Input")
	void CancelActionIntent();

	UFUNCTION(BlueprintCallable, Category = "Kicks|Athlete|Input")
	void ApplySkillStickIntent(const FVector2D& WorldStickAxis, bool bL1Held, bool bSprintHeld);

	UFUNCTION(BlueprintCallable, Category = "Kicks|Athlete|Input")
	void ResetSkillStickIntent();

	UFUNCTION(BlueprintCallable, Category = "Kicks|Athlete|Input")
	void TriggerFlickUpIntent();

	UFUNCTION(BlueprintCallable, Category = "Kicks|Athlete|Input")
	void SetJockeyIntent(bool bWantsJockey);

	UFUNCTION(BlueprintCallable, Category = "Kicks|Athlete|Input")
	void PerformStandingTackleIntent(bool bLunge = false);

	UFUNCTION(BlueprintCallable, Category = "Kicks|Athlete|Input")
	void PerformSlidingTackleIntent();

	UFUNCTION(BlueprintPure, Category = "Kicks|Athlete")
	UKicksMovementComponent* GetKicksMovement() const;

	UFUNCTION(BlueprintPure, Category = "Kicks|Athlete")
	UKicksAttributeComponent* GetAttributeComponent() const { return AttributeComponent; }

	UFUNCTION(BlueprintPure, Category = "Kicks|Athlete")
	UKicksStaminaComponent* GetStaminaComponent() const { return StaminaComponent; }

	UFUNCTION(BlueprintPure, Category = "Kicks|Athlete")
	UKicksBallControlComponent* GetBallControlComponent() const { return BallControlComponent; }

	UFUNCTION(BlueprintPure, Category = "Kicks|Athlete")
	UKicksPassingComponent* GetPassingComponent() const { return PassingComponent; }

	UFUNCTION(BlueprintPure, Category = "Kicks|Athlete")
	UKicksShootingComponent* GetShootingComponent() const { return ShootingComponent; }

	UFUNCTION(BlueprintPure, Category = "Kicks|Athlete")
	UKicksDribblingComponent* GetDribblingComponent() const { return DribblingComponent; }

	UFUNCTION(BlueprintPure, Category = "Kicks|Athlete")
	UKicksDefendingComponent* GetDefendingComponent() const { return DefendingComponent; }

	UFUNCTION(BlueprintPure, Category = "Kicks|Athlete")
	UKicksGoalkeeperComponent* GetGoalkeeperComponent() const { return GoalkeeperComponent; }

	UFUNCTION(BlueprintPure, Category = "Kicks|Athlete")
	UKicksTacticalAIComponent* GetTacticalAIComponent() const { return TacticalAIComponent; }

	UFUNCTION(BlueprintPure, Category = "Kicks|Athlete")
	bool IsGoalkeeper() const;

	UFUNCTION(BlueprintPure, Category = "Kicks|Athlete")
	bool IsHumanControlled() const { return bIsHumanControlled; }

	UFUNCTION(BlueprintCallable, Category = "Kicks|Athlete")
	void SetHumanControlled(bool bNewHumanControlled);

	UFUNCTION(BlueprintPure, Category = "Kicks|Athlete")
	int32 GetFormationSlotIndex() const { return FormationSlotIndex; }

	UFUNCTION(BlueprintCallable, Category = "Kicks|Athlete")
	void SetFormationSlotIndex(int32 NewSlotIndex);

	UFUNCTION(BlueprintPure, Category = "Kicks|Athlete")
	EKicksTeamSide GetTeamSide() const { return TeamSide; }

	UFUNCTION(BlueprintCallable, Category = "Kicks|Athlete")
	void SetTeamSide(EKicksTeamSide NewTeamSide);

	UFUNCTION(BlueprintPure, Category = "Kicks|Athlete")
	FVector GetLastMoveIntentWorld() const { return LastMoveIntentWorld; }

	UFUNCTION(BlueprintPure, Category = "Kicks|Athlete")
	bool HasBallControl() const;

	UFUNCTION(BlueprintPure, Category = "Kicks|Athlete")
	bool IsShielding() const;

	UFUNCTION(BlueprintPure, Category = "Kicks|Athlete")
	bool IsInOffensiveActionRange() const;

	UFUNCTION(BlueprintCallable, Category = "Kicks|Athlete|Discipline")
	void AddCard(EKicksCardType CardType);

	UFUNCTION(BlueprintPure, Category = "Kicks|Athlete|Discipline")
	int32 GetYellowCardCount() const { return YellowCardCount; }

	UFUNCTION(BlueprintPure, Category = "Kicks|Athlete|Discipline")
	bool IsSentOff() const { return bIsSentOff; }

	UFUNCTION(BlueprintPure, Category = "Kicks|Athlete")
	const FString& GetAthleteDisplayName() const { return AthleteDisplayName; }

	UFUNCTION(BlueprintPure, Category = "Kicks|Athlete")
	EKicksFieldRole GetPrimaryRole() const { return PrimaryRole; }

	UFUNCTION(BlueprintCallable, Category = "Kicks|Athlete")
	void ApplyProceduralProfile(const FKicksProceduralAthleteRecord& Profile);

	/** Pinta as malhas de uniforme (as que usam o material Home ou Away) com a cor do time atual. */
	UFUNCTION(BlueprintCallable, Category = "Kicks|Athlete|Visual")
	void ApplyTeamKitVisuals();

	// O início do gesto é independente do resultado da jogada.
	UFUNCTION(NetMulticast, Reliable)
	void Multicast_SetShotWindUp(bool bStarting, float WindUpSeconds);

	UFUNCTION(NetMulticast, Reliable)
	void Multicast_StartTackle(EKicksTackleType Type, float DurationSeconds, bool bLunge = false);

	UFUNCTION(NetMulticast, Reliable)
	void Multicast_StartSave(int32 Side);

	/**
	 * Contato físico de um desarme/bote/carrinho: empurra o atleta, trava o movimento por um instante
	 * e toca a animação de desequilíbrio (bFall = queda, ex.: carrinho que pega o corpo). Só no servidor.
	 */
	void ApplyContactStagger(const FVector& PushDir, float PushSpeed, float LockSeconds, bool bFall);

	UFUNCTION(NetMulticast, Unreliable)
	void Multicast_PlayStagger(bool bFall, float DurationSeconds);

	UFUNCTION(BlueprintPure, Category = "Kicks|Athlete")
	bool IsStaggered() const { return StaggerRemainingSec > 0.0f; }

	/** O jogador humano está segurando o analógico de movimento (usado pela assistência de recepção). */
	void SetHumanMoveInputActive(bool bActive) { bHumanMoveInputActive = bActive; }
	bool IsHumanMoveInputActive() const { return bHumanMoveInputActive; }

	/** Passe a caminho deste atleta: alvo de recepção e se é em profundidade (corre para o espaço). */
	void SetIncomingPass(const FVector& TargetPoint, float ExpireTimeSeconds, bool bThroughBall);
	void ClearIncomingPass() { IncomingPassExpireTime = -1.0f; }
	bool HasIncomingPass() const;
	FVector GetIncomingPassTarget() const { return IncomingPassTarget; }
	bool IsIncomingThroughBall() const { return bIncomingThroughBall; }

	void UpdateKeeperStance(bool bReady);

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void OnRep_TeamSide();

	UPROPERTY(EditAnywhere, ReplicatedUsing = OnRep_TeamSide, BlueprintReadOnly, Category = "Kicks|Athlete")
	EKicksTeamSide TeamSide = EKicksTeamSide::Home;

	/** Material de uniforme do time da casa (padrão: M_KicksKitHome do Brand Guide). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Athlete|Visual")
	TSoftObjectPtr<UMaterialInterface> HomeKitMaterial;

	/** Material de uniforme do time visitante (padrão: M_KicksKitAway do Brand Guide). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Athlete|Visual")
	TSoftObjectPtr<UMaterialInterface> AwayKitMaterial;

	// --- Corpo animado (#6): manequim do template Third Person, aplicado em runtime se existir no projeto ---

	/** Malha usada quando o Blueprint do atleta não define uma Skeletal Mesh própria. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Athlete|Animation")
	TSoftObjectPtr<USkeletalMesh> FallbackBodyMesh;

	/** Anim Blueprint de locomoção (idle/corrida) para a malha acima. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Athlete|Animation")
	TSoftClassPtr<UAnimInstance> FallbackBodyAnimClass;

	/** Esconde as formas greybox (cilindro/esfera) quando o corpo animado foi aplicado. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Athlete|Animation")
	bool bHideGreyboxWhenAnimated = true;

	UPROPERTY(EditDefaultsOnly, Category = "Kicks|Athlete|Animation")
	TObjectPtr<UAnimSequence> ShotSequence;

	UPROPERTY()
	TObjectPtr<UAnimSequence> CatchSequence;

	UPROPERTY()
	TObjectPtr<UAnimSequence> ReadySequence;

	UPROPERTY(Transient)
	TObjectPtr<UAnimMontage> ReadyMontage;

	UPROPERTY()
	TObjectPtr<UAnimSequence> DiveLeftSequence;

	UPROPERTY()
	TObjectPtr<UAnimSequence> DiveRightSequence;

	UPROPERTY(EditDefaultsOnly, Category = "Kicks|Athlete|Animation")
	TObjectPtr<UAnimSequence> StandingSequence;

	UPROPERTY(EditDefaultsOnly, Category = "Kicks|Athlete|Animation")
	TObjectPtr<UAnimSequence> SprintTackleSequence;

	UPROPERTY(EditDefaultsOnly, Category = "Kicks|Athlete|Animation")
	TObjectPtr<UAnimSequence> SlidingSequence;

	UPROPERTY(Transient)
	TObjectPtr<UAnimMontage> ActiveShotAnimation;

	UAnimMontage* PlayFootballAnimation(UAnimMontage* Override, UAnimSequence* Sequence, float Rate);

	// Montagens opcionais para substituir as sequências do manequim.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Athlete|Animation")
	TObjectPtr<UAnimMontage> ShotMontage;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Athlete|Animation")
	TObjectPtr<UAnimMontage> PassMontage;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Athlete|Animation")
	TObjectPtr<UAnimMontage> TackleMontage;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Athlete|Animation")
	TObjectPtr<UAnimMontage> SlidingTackleMontage;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Athlete|Animation")
	TObjectPtr<UAnimMontage> SkillMoveMontage;

	// Clipes de drible e desequilíbrio gerados por Tools/build_football_animations.py (carregados sob demanda).
	UPROPERTY(EditDefaultsOnly, Category = "Kicks|Athlete|Animation")
	TSoftObjectPtr<UAnimSequence> DribbleSideSequence;

	UPROPERTY(EditDefaultsOnly, Category = "Kicks|Athlete|Animation")
	TSoftObjectPtr<UAnimSequence> DribbleDragBackSequence;

	UPROPERTY(EditDefaultsOnly, Category = "Kicks|Athlete|Animation")
	TSoftObjectPtr<UAnimSequence> DribbleStepoverSequence;

	UPROPERTY(EditDefaultsOnly, Category = "Kicks|Athlete|Animation")
	TSoftObjectPtr<UAnimSequence> DribbleSpinSequence;

	UPROPERTY(EditDefaultsOnly, Category = "Kicks|Athlete|Animation")
	TSoftObjectPtr<UAnimSequence> StumbleSequence;

	UPROPERTY(EditDefaultsOnly, Category = "Kicks|Athlete|Animation")
	TSoftObjectPtr<UAnimSequence> FallSequence;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Athlete|Animation")
	TObjectPtr<UAnimMontage> GoalkeeperSaveMontage;

	// --- Sons de feedback (#7) ---
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Athlete|Audio")
	TSoftObjectPtr<USoundBase> ShotSound;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Athlete|Audio")
	TSoftObjectPtr<USoundBase> PerfectTimingShotSound;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Athlete|Audio")
	TSoftObjectPtr<USoundBase> PassSound;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Athlete|Audio")
	TSoftObjectPtr<USoundBase> GoalkeeperSaveSound;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Athlete|Audio")
	TSoftObjectPtr<USoundBase> TackleSound;

	void ApplyFallbackAnimatedBody();
	void BindActionFeedback();
	void PlayActionFeedback(UAnimMontage* Montage, const TSoftObjectPtr<USoundBase>& Sound, float VolumeMultiplier = 1.0f);
	void PreloadFeedbackAssets();

	UPROPERTY(Transient)
	TArray<TObjectPtr<UObject>> PreloadedFeedbackAssets;

	UFUNCTION()
	void HandleShotExecutedFeedback(EKicksShotType ShotType, EKicksTimingResult TimingResult, float FinalPower01);

	UFUNCTION()
	void HandlePassExecutedFeedback(EKicksPassType PassType, float Power01);

	UFUNCTION()
	void HandleSkillMoveExecutedFeedback(EKicksSkillMoveType SkillMove, bool bSpamPenalized);

	UFUNCTION()
	void HandleGoalkeeperSaveFeedback(EKicksSaveResult SaveResult, float IncomingBallSpeed);

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Kicks|Athlete")
	bool bIsHumanControlled = false;

	float StaggerRemainingSec = 0.0f;
	FTimerHandle StaggerTimerHandle;
	void EndStagger();

	bool bHumanMoveInputActive = false;
	FVector IncomingPassTarget = FVector::ZeroVector;
	float IncomingPassExpireTime = -1.0f;
	bool bIncomingThroughBall = false;

	UPROPERTY(EditAnywhere, Replicated, BlueprintReadOnly, Category = "Kicks|Athlete")
	int32 FormationSlotIndex = -1;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Kicks|Athlete|Discipline")
	int32 YellowCardCount = 0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Kicks|Athlete|Discipline")
	bool bIsSentOff = false;

	UPROPERTY(EditAnywhere, Replicated, BlueprintReadOnly, Category = "Kicks|Athlete")
	FString AthleteDisplayName = TEXT("Kicks Athlete");

	UPROPERTY(EditAnywhere, Replicated, BlueprintReadOnly, Category = "Kicks|Athlete")
	EKicksFieldRole PrimaryRole = EKicksFieldRole::CM;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Kicks|Components")
	TObjectPtr<UKicksAttributeComponent> AttributeComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Kicks|Components")
	TObjectPtr<UKicksStaminaComponent> StaminaComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Kicks|Components")
	TObjectPtr<UKicksBallControlComponent> BallControlComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Kicks|Components")
	TObjectPtr<UKicksPassingComponent> PassingComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Kicks|Components")
	TObjectPtr<UKicksShootingComponent> ShootingComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Kicks|Components")
	TObjectPtr<UKicksDribblingComponent> DribblingComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Kicks|Components")
	TObjectPtr<UKicksDefendingComponent> DefendingComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Kicks|Components")
	TObjectPtr<UKicksGoalkeeperComponent> GoalkeeperComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Kicks|Components")
	TObjectPtr<UKicksTacticalAIComponent> TacticalAIComponent;

private:
	FVector LastMoveIntentWorld = FVector::ZeroVector;
};
