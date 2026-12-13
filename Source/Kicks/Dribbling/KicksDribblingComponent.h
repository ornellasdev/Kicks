#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Core/KicksTypes.h"
#include "KicksDribblingComponent.generated.h"

class AKicksAthleteCharacter;
class AKicksBall;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnKicksSkillMoveExecuted, EKicksSkillMoveType, SkillMove, bool, bSpamPenalized);

/**
 * Sistema de dribles no RS do KICKS (12 skill moves oficiais da v1.0):
 * - Desbloqueio por limiar de atributo Drible (DRI) sem estrelas artificiais.
 * - Anti-spam natural: drena stamina e reduz o controle na bola a partir do 3º drible em 3s.
 * - Janela de cancelamento para jogadas avançadas.
 */
UCLASS(ClassGroup = (Kicks), meta = (BlueprintSpawnableComponent))
class KICKS_API UKicksDribblingComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UKicksDribblingComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION(BlueprintCallable, Category = "Kicks|Dribbling")
	void ProcessSkillStickInput(const FVector2D& WorldStickAxis, bool bL1Held, bool bSprintHeld);

	UFUNCTION(BlueprintCallable, Category = "Kicks|Dribbling")
	void ResetStickNeutral();

	UFUNCTION(BlueprintCallable, Category = "Kicks|Dribbling")
	void TriggerFlickUp();

	UFUNCTION(BlueprintCallable, Category = "Kicks|Dribbling")
	void TriggerFakeShotStop();

	UFUNCTION(BlueprintCallable, Category = "Kicks|Dribbling")
	void CancelSkillMove();

	UFUNCTION(BlueprintPure, Category = "Kicks|Dribbling")
	bool CanPerformSkillMove(EKicksSkillMoveType SkillType) const;

	UFUNCTION(BlueprintPure, Category = "Kicks|Dribbling")
	bool IsPerformingSkillMove() const { return ActiveSkillMove != EKicksSkillMoveType::None; }

	UFUNCTION(BlueprintPure, Category = "Kicks|Dribbling")
	EKicksSkillMoveType GetActiveSkillMove() const { return ActiveSkillMove; }

	UPROPERTY(BlueprintAssignable, Category = "Kicks|Dribbling")
	FOnKicksSkillMoveExecuted OnSkillMoveExecuted;

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Dribbling|Thresholds")
	int32 IntermediateDribblingThreshold = 75;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Dribbling|Thresholds")
	int32 AdvancedDribblingThreshold = 85;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Dribbling|AntiSpam")
	float SkillStaminaInstantCost = 9.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Dribbling|AntiSpam")
	float SkillStaminaFatigueCost = 0.8f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Dribbling|AntiSpam")
	float AntiSpamWindowSeconds = 3.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Dribbling|AntiSpam")
	int32 AntiSpamThresholdCount = 3;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Dribbling|AntiSpam")
	float AntiSpamControlPenaltyPerStack = 0.25f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Dribbling|Timing")
	float SkillCooldownSeconds = 0.28f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Dribbling|Timing")
	float SkillCancelableWindowSeconds = 0.16f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Dribbling|Input")
	float StickFlickDeadzone = 0.65f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Dribbling|Input")
	float ComboStepWindowSeconds = 0.35f;

private:
	enum class ELocalStickDir : uint8
	{
		None,
		Front,
		Back,
		Left,
		Right,
		FrontDiagonal
	};

	EKicksSkillMoveType ActiveSkillMove = EKicksSkillMoveType::None;
	float SkillCooldownRemaining = 0.0f;
	float SkillCancelableRemaining = 0.0f;

	ELocalStickDir PreviousStickDir = ELocalStickDir::None;
	float PreviousStickSideSign = 1.0f;
	float ComboTimerRemaining = 0.0f;
	bool bStickWasActive = false;

	TArray<double> RecentSkillTimestamps;

	void ExecuteSkillMove(EKicksSkillMoveType SkillType, float SideSign);
	AKicksBall* ResolveMatchBall() const;
	ELocalStickDir ClassifyLocalStickDir(const AKicksAthleteCharacter* Athlete, const FVector2D& WorldStickAxis, float& OutSideSign) const;

	UFUNCTION(NetMulticast, Unreliable)
	void Multicast_OnSkillMoveExecuted(EKicksSkillMoveType SkillMove, bool bSpamPenalized);
};
