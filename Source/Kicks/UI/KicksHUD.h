#pragma once

#include "CoreMinimal.h"
#include "Core/KicksTypes.h"
#include "GameFramework/HUD.h"
#include "KicksHUD.generated.h"

class AKicksAthleteCharacter;
class AKicksBall;
class AKicksGameState;
class AKicksTrainingGameMode;
class UKicksShootingComponent;
class UFont;
class USoundBase;

/**
 * HUD do protótipo jogável (Milestone "Arena 1v1", P0), desenhado em Canvas para funcionar sem nenhum asset:
 * - Placar, relógio e fase da partida (#1).
 * - Painel do Kicks Training: modo, pontos, recorde, streak, tempo e mensagens do desafio (#1).
 * - Barra de força de chute/passe e trilha das 3 zonas de Timing sobre o atleta ativo (#2).
 * - Cursor do atleta ativo, marcador de posse da bola e alvo do desafio no gol (#4).
 * - Overlay de debug com o CVar `kicks.Debug 1` (#3).
 *
 * Os widgets UMG (`UKicksMatchHUDWidget`, `UKicksTrainingHUDWidget`) continuam sendo o destino final da UI;
 * este HUD é a camada mínima para o jogo ser legível enquanto eles não existem como Widget Blueprints.
 */
UCLASS()
class KICKS_API AKicksHUD : public AHUD
{
	GENERATED_BODY()

public:
	AKicksHUD();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void DrawHUD() override;

protected:
	/** Mostra a legenda de controles no canto inferior esquerdo. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Kicks|HUD")
	bool bShowControlsHint = true;

	/** Escala geral de textos e barras (1.0 = 1080p). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Kicks|HUD", meta = (ClampMin = "0.5", ClampMax = "3.0"))
	float HUDScale = 1.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Kicks|HUD")
	float FeedbackDisplaySeconds = 2.2f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Kicks|HUD")
	float TimingResultDisplaySeconds = 1.4f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Kicks|HUD")
	float ActiveCursorRadiusCm = 35.0f;

	/** Apito/celebração tocado quando o placar muda (#7). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Kicks|HUD|Audio")
	TSoftObjectPtr<USoundBase> GoalSound;

private:
	// --- Estado de feedback temporário ---
	FString FeedbackMessage;
	int32 FeedbackPoints = 0;
	float FeedbackExpireTime = -1.0f;

	EKicksTimingResult LastTimingResult = EKicksTimingResult::None;
	float LastShotPower01 = 0.0f;
	float TimingResultExpireTime = -1.0f;

	int32 LastKnownTotalGoals = -1;

	TWeakObjectPtr<UKicksShootingComponent> BoundShootingComponent;
	TWeakObjectPtr<AKicksTrainingGameMode> BoundTrainingGameMode;

	// --- Resolução de contexto ---
	AKicksAthleteCharacter* ResolveActiveAthlete() const;
	AKicksGameState* ResolveGameState() const;
	AKicksTrainingGameMode* ResolveTrainingGameMode() const;
	void RefreshDelegateBindings(AKicksAthleteCharacter* ActiveAthlete);

	UFUNCTION()
	void HandleTrainingFeedback(const FString& Message, int32 PointsDelta);

	UFUNCTION()
	void HandleShotExecuted(EKicksShotType ShotType, EKicksTimingResult TimingResult, float FinalPower01);

	// --- Blocos de desenho ---
	void DrawScoreboard(const AKicksGameState* KicksGS, bool bIsTraining);
	void DrawTrainingPanel(const AKicksTrainingGameMode* TrainingGM);
	void DrawCenterMessages(const AKicksGameState* KicksGS, bool bIsTraining);
	void DrawActiveAthleteCursor(const AKicksAthleteCharacter* Athlete);
	void DrawActionBars(const AKicksAthleteCharacter* Athlete);
	void DrawBallMarker(const AKicksBall* Ball, const AKicksAthleteCharacter* ActiveAthlete);
	void DrawTrainingTarget(const AKicksTrainingGameMode* TrainingGM);
	void DrawControlsHint();
	/** Tela de resultado no fim de jogo (#16). */
	void DrawResultScreen(const AKicksGameState* KicksGS);
	void DrawDebugOverlay(const AKicksGameState* KicksGS, const AKicksAthleteCharacter* ActiveAthlete, const AKicksTrainingGameMode* TrainingGM);

	// --- Utilitários ---
	bool ProjectToScreen(const FVector& WorldLocation, FVector2D& OutScreen) const;
	void DrawWorldCircle(const FVector& Center, float RadiusCm, const FVector& AxisA, const FVector& AxisB, const FLinearColor& Color, float Thickness, int32 Segments = 24);
	void DrawPanel(float X, float Y, float W, float H, const FLinearColor& Color);
	void DrawBar(float X, float Y, float W, float H, float Fill01, const FLinearColor& FillColor, const FLinearColor& BackColor);
	float DrawTextLine(const FString& Text, const FLinearColor& Color, float X, float Y, UFont* Font, float Scale = 1.0f, bool bCenterX = false);
	float S(float Value) const;
	float NowSeconds() const;

	static FString GetTrainingModeLabel(EKicksTrainingMode Mode);
	static FString GetMatchPhaseLabel(EKicksMatchPhase Phase);
};
