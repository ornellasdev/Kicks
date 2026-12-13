#pragma once

#include "CoreMinimal.h"
#include "Core/KicksTypes.h"
#include "GameFramework/Actor.h"
#include "KicksTeamManager.generated.h"

class AKicksAthleteCharacter;
class AKicksBall;
class AKicksPlayerState;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnKicksTacticPlanChanged, EKicksTeamSide, TeamSide, EKicksTacticPlan, NewPlan);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnKicksQuickTacticChanged, EKicksTeamSide, TeamSide, EKicksQuickTacticToggle, Toggle, bool, bIsEnabled);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnKicksSubstitutionExecuted, EKicksTeamSide, TeamSide, int32, FormationSlotIndex, const FString&, IncomingAthleteName);

/**
 * Gerenciador Tático por equipe (11v11):
 * - Mantém as 8 formações oficiais da v1.0 e os 3 planos táticos (Defensivo / Equilibrado / Ofensivo).
 * - Gerencia gatilhos rápidos do D-Pad (Linha de Impedimento, Pressão Pós-Perda, Avançar Laterais, etc.).
 * - Fornece alvos posicionais para a IA e candidatos de troca de cursor (L1/LB e RS) + chamadas L1/R1.
 */
UCLASS()
class KICKS_API AKicksTeamManager : public AActor
{
	GENERATED_BODY()

public:
	AKicksTeamManager();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void Tick(float DeltaTime) override;

	UFUNCTION(BlueprintCallable, Category = "Kicks|Tactics")
	void SetTeamSide(EKicksTeamSide NewTeamSide);

	UFUNCTION(BlueprintPure, Category = "Kicks|Tactics")
	EKicksTeamSide GetTeamSide() const { return TeamSide; }

	UFUNCTION(BlueprintCallable, Category = "Kicks|Tactics")
	void RegisterAthlete(AKicksAthleteCharacter* Athlete);

	UFUNCTION(BlueprintCallable, Category = "Kicks|Tactics")
	void CycleTacticPlan(int32 Direction);

	UFUNCTION(BlueprintCallable, Category = "Kicks|Tactics")
	void SetActiveTacticPlan(EKicksTacticPlan NewPlan);

	UFUNCTION(BlueprintPure, Category = "Kicks|Tactics")
	EKicksTacticPlan GetActiveTacticPlan() const { return ActivePlan; }

	UFUNCTION(BlueprintCallable, Category = "Kicks|Tactics")
	void ToggleQuickTactic(EKicksQuickTacticToggle Toggle);

	UFUNCTION(BlueprintPure, Category = "Kicks|Tactics")
	bool IsQuickTacticActive(EKicksQuickTacticToggle Toggle) const;

	UFUNCTION(BlueprintPure, Category = "Kicks|Tactics")
	const FKicksTacticalPlanConfig& GetActivePlanConfig() const;

	UFUNCTION(BlueprintPure, Category = "Kicks|Tactics")
	bool DoesTeamHavePossession(const AKicksBall* MatchBall) const;

	UFUNCTION(BlueprintPure, Category = "Kicks|Tactics")
	FVector ComputeTacticalWorldPosition(int32 SlotIndex, const FVector& BallLocation, bool bTeamHasPossession) const;

	UFUNCTION(BlueprintPure, Category = "Kicks|Tactics|Selection")
	AKicksAthleteCharacter* FindClosestOutfieldAthleteToPoint(const FVector& WorldPoint, const AKicksAthleteCharacter* ExcludeAthlete) const;

	UFUNCTION(BlueprintPure, Category = "Kicks|Tactics|Selection")
	AKicksAthleteCharacter* FindDirectionalSwitchCandidate(const AKicksAthleteCharacter* CurrentAthlete, const FVector2D& WorldStickDir) const;

	UFUNCTION(BlueprintPure, Category = "Kicks|Tactics|Selection")
	AKicksAthleteCharacter* FindTeammateInLookCone(const AKicksAthleteCharacter* Carrier, const FVector& LookDir) const;

	UFUNCTION(BlueprintPure, Category = "Kicks|Tactics")
	AKicksAthleteCharacter* GetHumanControlledAthlete() const;

	UFUNCTION(BlueprintPure, Category = "Kicks|Tactics")
	TArray<AKicksAthleteCharacter*> GetRoster() const;

	UFUNCTION(BlueprintPure, Category = "Kicks|Tactics")
	static TArray<FKicksFormationSlot> GetFormationSlots(EKicksFormationType Formation);

	UFUNCTION(BlueprintCallable, Category = "Kicks|Tactics|Substitution")
	void InitializeDefaultBench(int32 SeedOffset);

	UFUNCTION(BlueprintCallable, Category = "Kicks|Tactics|Substitution")
	bool QueueSubstitution(int32 OutFormationSlotIndex, int32 BenchIndex);

	UFUNCTION(BlueprintCallable, Category = "Kicks|Tactics|Substitution")
	int32 ApplyQueuedSubstitutions(AKicksPlayerState* TeamPlayerState);

	UFUNCTION(BlueprintPure, Category = "Kicks|Tactics|Substitution")
	const TArray<FKicksProceduralAthleteRecord>& GetBenchRoster() const { return BenchRoster; }

	UFUNCTION(BlueprintPure, Category = "Kicks|Tactics|Substitution")
	const TArray<FKicksPendingSubstitution>& GetPendingSubstitutions() const { return PendingSubstitutions; }

	UPROPERTY(BlueprintAssignable, Category = "Kicks|Tactics")
	FOnKicksTacticPlanChanged OnTacticPlanChanged;

	UPROPERTY(BlueprintAssignable, Category = "Kicks|Tactics")
	FOnKicksQuickTacticChanged OnQuickTacticChanged;

	UPROPERTY(BlueprintAssignable, Category = "Kicks|Tactics|Substitution")
	FOnKicksSubstitutionExecuted OnSubstitutionExecuted;

protected:
	UPROPERTY(EditAnywhere, Replicated, BlueprintReadOnly, Category = "Kicks|Tactics")
	EKicksTeamSide TeamSide = EKicksTeamSide::Home;

	UPROPERTY(EditAnywhere, Replicated, BlueprintReadOnly, Category = "Kicks|Tactics")
	EKicksTacticPlan ActivePlan = EKicksTacticPlan::Balanced;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Kicks|Tactics")
	TArray<EKicksQuickTacticToggle> ActiveQuickTactics;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Tactics|Plans")
	FKicksTacticalPlanConfig DefensivePlanConfig;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Tactics|Plans")
	FKicksTacticalPlanConfig BalancedPlanConfig;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Tactics|Plans")
	FKicksTacticalPlanConfig AttackingPlanConfig;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kicks|Tactics|Config")
	float OffsideTrapDurationSec = 2.5f;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Kicks|Tactics")
	TArray<TObjectPtr<AKicksAthleteCharacter>> Roster;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Kicks|Tactics|Substitution")
	TArray<FKicksProceduralAthleteRecord> BenchRoster;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Kicks|Tactics|Substitution")
	TArray<FKicksPendingSubstitution> PendingSubstitutions;

private:
	float OffsideTrapTimerRemaining = 0.0f;

	static FKicksFormationSlot MakeSlot(EKicksFieldRole Role, float NormX, float NormY);
	float GetAttackSign() const;
};
