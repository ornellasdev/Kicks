#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "KicksMenuHUD.generated.h"

/** Desenha o menu principal offline em Canvas (#16), sem depender de Widget Blueprints. */
UCLASS()
class KICKS_API AKicksMenuHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

protected:
	UPROPERTY(EditDefaultsOnly, Category = "Kicks|Menu", meta = (ClampMin = "0.5", ClampMax = "3.0"))
	float MenuScale = 1.0f;

private:
	float DrawLine(const FString& Text, const FLinearColor& Color, float X, float Y, float Scale, bool bCenterX);
};
