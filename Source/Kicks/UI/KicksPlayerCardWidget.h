#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Core/KicksTypes.h"
#include "KicksPlayerCardWidget.generated.h"

class AKicksAthleteCharacter;

/**
 * Widget base do Cartão de Atleta do Brand Guide v2.0 (HUD inferior esquerdo/direito):
 * exibe retrato/nome, posição, Overall, stamina dupla e os 6 pilares (PAC/SHO/PAS/DRI/DEF/PHY).
 * - bTrackClosestOpponent = false -> atleta controlado (destaque Verde Neon #BFFF00).
 * - bTrackClosestOpponent = true  -> marcador mais próximo (destaque Lilás #C4B5FD).
 */
UCLASS()
class KICKS_API UKicksPlayerCardWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|UI|Card")
	bool bTrackClosestOpponent = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|UI|Card", meta = (ClampMin = "0.02", ClampMax = "0.5"))
	float RefreshIntervalSeconds = 0.1f;

	UFUNCTION(BlueprintPure, Category = "Kicks|UI|Card")
	const FKicksPlayerCardViewData& GetCachedCardData() const { return CachedCardData; }

	UFUNCTION(BlueprintPure, Category = "Kicks|UI|Card")
	FLinearColor GetCardAccentColor() const;

protected:
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UFUNCTION(BlueprintImplementableEvent, Category = "Kicks|UI|Card|Events")
	void BP_OnPlayerCardUpdated(const FKicksPlayerCardViewData& CardData);

private:
	float RefreshAccumulator = 0.0f;
	FKicksPlayerCardViewData CachedCardData;

	AKicksAthleteCharacter* ResolveTargetAthlete() const;
};
