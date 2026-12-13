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
	void PerformStandingTackleIntent();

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

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Kicks|Athlete")
	bool bIsHumanControlled = false;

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
