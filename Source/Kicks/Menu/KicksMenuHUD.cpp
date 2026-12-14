#include "Menu/KicksMenuHUD.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Menu/KicksMenuPlayerController.h"
#include "UI/KicksBrandTheme.h"

void AKicksMenuHUD::DrawHUD()
{
	Super::DrawHUD();

	const AKicksMenuPlayerController* MenuPC = Cast<AKicksMenuPlayerController>(GetOwningPlayerController());
	if (!Canvas || !MenuPC)
	{
		return;
	}

	const float UIScale = MenuScale * FMath::Max(0.6f, Canvas->ClipY / 1080.0f);
	const float CenterX = Canvas->ClipX * 0.5f;

	// Véu escuro para dar contraste sobre o campo.
	DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.45f), 0.0f, 0.0f, Canvas->ClipX, Canvas->ClipY);

	float Y = Canvas->ClipY * 0.16f;
	Y += DrawLine(TEXT("KICKS"), UKicksBrandTheme::GetNeonGreenColor(), CenterX, Y, 4.0f * UIScale, true);
	Y += DrawLine(TEXT("Protótipo offline"), UKicksBrandTheme::GetWhiteColor(), CenterX, Y, 1.2f * UIScale, true) + 40.0f * UIScale;

	const TArray<FKicksMenuEntry>& Entries = MenuPC->GetEntries();
	const float RowW = 620.0f * UIScale;
	const float RowH = 64.0f * UIScale;
	for (int32 i = 0; i < Entries.Num(); ++i)
	{
		const bool bSelected = (i == MenuPC->GetSelectedIndex());
		const float RowX = CenterX - RowW * 0.5f;
		DrawRect(bSelected ? FLinearColor(0.45f, 0.2f, 0.95f, 0.85f) : FLinearColor(0.05f, 0.05f, 0.08f, 0.70f), RowX, Y, RowW, RowH);
		if (bSelected)
		{
			DrawRect(UKicksBrandTheme::GetNeonGreenColor(), RowX, Y, 8.0f * UIScale, RowH);
		}
		DrawLine(Entries[i].Label, UKicksBrandTheme::GetWhiteColor(), CenterX, Y + RowH * 0.22f, 1.6f * UIScale, true);
		Y += RowH + 14.0f * UIScale;
	}

	if (Entries.IsValidIndex(MenuPC->GetSelectedIndex()))
	{
		Y += 18.0f * UIScale;
		DrawLine(Entries[MenuPC->GetSelectedIndex()].Description, FLinearColor(0.85f, 0.85f, 0.9f, 1.0f), CenterX, Y, 1.1f * UIScale, true);
	}

	DrawLine(TEXT("W/S ou direcional para escolher   ·   Enter/Espaço ou A para confirmar"),
		FLinearColor(0.75f, 0.75f, 0.8f, 1.0f), CenterX, Canvas->ClipY - 70.0f * UIScale, 1.0f * UIScale, true);
}

float AKicksMenuHUD::DrawLine(const FString& Text, const FLinearColor& Color, float X, float Y, float Scale, bool bCenterX)
{
	UFont* Font = GEngine ? GEngine->GetLargeFont() : nullptr;
	float W = 0.0f;
	float H = 0.0f;
	GetTextSize(Text, W, H, Font, Scale);
	DrawText(Text, Color, bCenterX ? X - W * 0.5f : X, Y, Font, Scale);
	return H;
}
