#include "UI/KicksHUD.h"
#include "Ball/KicksBall.h"
#include "Characters/KicksAthleteCharacter.h"
#include "Components/CapsuleComponent.h"
#include "Controllers/KicksTeamPlayerController.h"
#include "Core/KicksGameState.h"
#include "Core/KicksTrainingGameMode.h"
#include "DrawDebugHelpers.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/World.h"
#include "Goalkeeper/KicksGoalkeeperComponent.h"
#include "HAL/IConsoleManager.h"
#include "Kicks.h"
#include "Match/KicksTrainingChallengeComponent.h"
#include "Movement/KicksMovementComponent.h"
#include "Movement/KicksStaminaComponent.h"
#include "Passing/KicksPassingComponent.h"
#include "Shooting/KicksShootingComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "UI/KicksBrandTheme.h"

static TAutoConsoleVariable<int32> CVarKicksDebug(
	TEXT("kicks.Debug"),
	0,
	TEXT("Overlay de debug do KICKS: 0 = desligado, 1 = painel de estado + vetores da bola, posse e goleiro."),
	ECVF_Default
);

namespace KicksHUDColors
{
	static const FLinearColor PanelBack(0.039f, 0.039f, 0.055f, 0.78f);
	static const FLinearColor BarBack(0.0f, 0.0f, 0.0f, 0.55f);
	static const FLinearColor Yellow(1.0f, 0.82f, 0.10f, 1.0f);
	static const FLinearColor Red(1.0f, 0.24f, 0.30f, 1.0f);
	static const FLinearColor Dim(1.0f, 1.0f, 1.0f, 0.65f);
}

AKicksHUD::AKicksHUD()
{
	GoalSound = TSoftObjectPtr<USoundBase>(FSoftObjectPath(TEXT("/Game/Audio/S_KicksGoal.S_KicksGoal")));
}

void AKicksHUD::BeginPlay()
{
	Super::BeginPlay();
	UE_LOG(LogKicks, Log, TEXT("KicksHUD ativo (use 'kicks.Debug 1' no console para o overlay de debug)."));
}

void AKicksHUD::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UKicksShootingComponent* ShootingComp = BoundShootingComponent.Get())
	{
		ShootingComp->OnShotExecuted.RemoveDynamic(this, &AKicksHUD::HandleShotExecuted);
	}
	if (AKicksTrainingGameMode* TrainingGM = BoundTrainingGameMode.Get())
	{
		if (UKicksTrainingChallengeComponent* Challenge = TrainingGM->GetChallengeComponent())
		{
			Challenge->OnTrainingFeedback.RemoveDynamic(this, &AKicksHUD::HandleTrainingFeedback);
		}
	}

	Super::EndPlay(EndPlayReason);
}

// ============================================================================
// Frame
// ============================================================================

void AKicksHUD::DrawHUD()
{
	Super::DrawHUD();

	if (!Canvas)
	{
		return;
	}

	AKicksAthleteCharacter* ActiveAthlete = ResolveActiveAthlete();
	AKicksGameState* KicksGS = ResolveGameState();
	AKicksTrainingGameMode* TrainingGM = ResolveTrainingGameMode();
	const bool bIsTraining = (TrainingGM != nullptr);

	RefreshDelegateBindings(ActiveAthlete);

	if (KicksGS)
	{
		const int32 TotalGoals = KicksGS->GetHomeScore() + KicksGS->GetAwayScore();
		if (LastKnownTotalGoals >= 0 && TotalGoals > LastKnownTotalGoals)
		{
			if (USoundBase* Sound = GoalSound.LoadSynchronous())
			{
				UGameplayStatics::PlaySound2D(this, Sound);
			}
		}
		LastKnownTotalGoals = TotalGoals;
	}

	if (KicksGS)
	{
		DrawBallMarker(KicksGS->GetMatchBall(), ActiveAthlete);
	}
	if (TrainingGM)
	{
		DrawTrainingTarget(TrainingGM);
	}
	if (ActiveAthlete)
	{
		DrawActiveAthleteCursor(ActiveAthlete);
		if (ActiveAthlete->IsGoalkeeper())
		{
			DrawTextLine(TEXT("GOLEIRO MANUAL"), UKicksBrandTheme::GetNeonGreenColor(), Canvas->ClipX * 0.5f, S(82.f), GEngine->GetMediumFont(), 1.f, true);
		}
		else DrawActionBars(ActiveAthlete);
	}

	if (KicksGS)
	{
		DrawScoreboard(KicksGS, bIsTraining);
	}
	if (TrainingGM)
	{
		DrawTrainingPanel(TrainingGM);
	}
	DrawCenterMessages(KicksGS, bIsTraining);

	if (KicksGS && !bIsTraining && KicksGS->GetMatchPhase() == EKicksMatchPhase::FullTime)
	{
		DrawResultScreen(KicksGS);
		return;
	}

	if (bShowControlsHint)
	{
		DrawControlsHint();
	}

	if (CVarKicksDebug.GetValueOnGameThread() > 0)
	{
		DrawDebugOverlay(KicksGS, ActiveAthlete, TrainingGM);
	}
}

// ============================================================================
// Contexto e delegates
// ============================================================================

AKicksAthleteCharacter* AKicksHUD::ResolveActiveAthlete() const
{
	if (const AKicksTeamPlayerController* KicksPC = Cast<AKicksTeamPlayerController>(PlayerOwner))
	{
		return KicksPC->GetFocusedAthlete();
	}
	return nullptr;
}

AKicksGameState* AKicksHUD::ResolveGameState() const
{
	const UWorld* World = GetWorld();
	return World ? World->GetGameState<AKicksGameState>() : nullptr;
}

AKicksTrainingGameMode* AKicksHUD::ResolveTrainingGameMode() const
{
	// O GameMode só existe no servidor: em standalone/PIE (alvo do protótipo) ele está disponível.
	const UWorld* World = GetWorld();
	return World ? World->GetAuthGameMode<AKicksTrainingGameMode>() : nullptr;
}

void AKicksHUD::RefreshDelegateBindings(AKicksAthleteCharacter* ActiveAthlete)
{
	UKicksShootingComponent* DesiredShooting = ActiveAthlete ? ActiveAthlete->GetShootingComponent() : nullptr;
	if (BoundShootingComponent.Get() != DesiredShooting)
	{
		if (UKicksShootingComponent* OldComp = BoundShootingComponent.Get())
		{
			OldComp->OnShotExecuted.RemoveDynamic(this, &AKicksHUD::HandleShotExecuted);
		}
		BoundShootingComponent = DesiredShooting;
		if (DesiredShooting)
		{
			DesiredShooting->OnShotExecuted.AddUniqueDynamic(this, &AKicksHUD::HandleShotExecuted);
		}
	}

	AKicksTrainingGameMode* TrainingGM = ResolveTrainingGameMode();
	if (TrainingGM && !BoundTrainingGameMode.IsValid())
	{
		if (UKicksTrainingChallengeComponent* Challenge = TrainingGM->GetChallengeComponent())
		{
			Challenge->OnTrainingFeedback.AddUniqueDynamic(this, &AKicksHUD::HandleTrainingFeedback);
			BoundTrainingGameMode = TrainingGM;
		}
	}
}

void AKicksHUD::HandleTrainingFeedback(const FString& Message, int32 PointsDelta)
{
	FeedbackMessage = Message;
	FeedbackPoints = PointsDelta;
	FeedbackExpireTime = NowSeconds() + FeedbackDisplaySeconds;
}

void AKicksHUD::HandleShotExecuted(EKicksShotType ShotType, EKicksTimingResult TimingResult, float FinalPower01)
{
	LastTimingResult = TimingResult;
	LastShotPower01 = FinalPower01;
	TimingResultExpireTime = NowSeconds() + TimingResultDisplaySeconds;
}

// ============================================================================
// Placar e painéis
// ============================================================================

void AKicksHUD::DrawScoreboard(const AKicksGameState* KicksGS, bool bIsTraining)
{
	const float X = S(32.0f);
	const float Y = S(28.0f);
	const float W = S(bIsTraining ? 260.0f : 330.0f);
	const float H = S(46.0f);

	DrawPanel(X, Y, W, H, KicksHUDColors::PanelBack);
	DrawRect(UKicksBrandTheme::GetElectricPurpleColor(), X, Y, S(5.0f), H);

	UFont* Font = GEngine->GetLargeFont();
	const FString ScoreText = FString::Printf(TEXT("CASA  %d  x  %d  VISIT."), KicksGS->GetHomeScore(), KicksGS->GetAwayScore());
	DrawTextLine(ScoreText, UKicksBrandTheme::GetWhiteColor(), X + S(16.0f), Y + S(10.0f), Font, 1.0f);

	if (!bIsTraining)
	{
		const FString Clock = KicksGS->GetFormattedMatchClock();
		DrawTextLine(Clock, UKicksBrandTheme::GetNeonGreenColor(), X + W - S(80.0f), Y + S(10.0f), Font, 1.0f);
	}
}

void AKicksHUD::DrawTrainingPanel(const AKicksTrainingGameMode* TrainingGM)
{
	const UKicksTrainingChallengeComponent* Challenge = TrainingGM->GetChallengeComponent();
	if (!Challenge)
	{
		return;
	}

	const FKicksTrainingSessionStats& Stats = Challenge->GetSessionStats();

	const float X = S(32.0f);
	float Y = S(84.0f);
	const float W = S(260.0f);
	const float H = S(150.0f);

	DrawPanel(X, Y, W, H, KicksHUDColors::PanelBack);
	DrawRect(UKicksBrandTheme::GetNeonGreenColor(), X, Y, S(5.0f), H);

	UFont* Medium = GEngine->GetMediumFont();
	UFont* Small = GEngine->GetSmallFont();
	const float TX = X + S(16.0f);
	Y += S(8.0f);

	Y += DrawTextLine(TEXT("KICKS TRAINING"), UKicksBrandTheme::GetNeonGreenColor(), TX, Y, Small, 1.0f);
	Y += DrawTextLine(GetTrainingModeLabel(Stats.ActiveMode), UKicksBrandTheme::GetWhiteColor(), TX, Y, Medium, 1.0f) + S(4.0f);
	Y += DrawTextLine(FString::Printf(TEXT("Pontos: %d   (recorde %d)"), Stats.CurrentScore, Stats.PersonalBestScore), UKicksBrandTheme::GetWhiteColor(), TX, Y, Small, 1.0f);
	Y += DrawTextLine(FString::Printf(TEXT("Sequência: %d   (melhor %d)"), Stats.CurrentStreak, Stats.BestStreak), UKicksBrandTheme::GetWhiteColor(), TX, Y, Small, 1.0f);
	Y += DrawTextLine(FString::Printf(TEXT("Gols: %d / %d tentativas"), Stats.GoalsScored, Stats.AttemptsTotal), UKicksBrandTheme::GetWhiteColor(), TX, Y, Small, 1.0f);
	Y += DrawTextLine(FString::Printf(TEXT("Timing verde: %d   Alvos: %d"), Stats.GreenTimingShots, Stats.TargetsHit), UKicksBrandTheme::GetWhiteColor(), TX, Y, Small, 1.0f);

	if (Stats.RemainingChallengeSeconds > 0.0f)
	{
		const FLinearColor TimeColor = (Stats.RemainingChallengeSeconds <= 10.0f) ? KicksHUDColors::Red : UKicksBrandTheme::GetLilacColor();
		DrawTextLine(FString::Printf(TEXT("Tempo: %.0f s"), Stats.RemainingChallengeSeconds), TimeColor, TX, Y, Small, 1.0f);
	}
}

void AKicksHUD::DrawCenterMessages(const AKicksGameState* KicksGS, bool bIsTraining)
{
	const float CenterX = Canvas->ClipX * 0.5f;
	float Y = Canvas->ClipY * 0.22f;
	UFont* Large = GEngine->GetLargeFont();

	if (KicksGS)
	{
		const EKicksMatchPhase Phase = KicksGS->GetMatchPhase();
		if (Phase == EKicksMatchPhase::GoalScored)
		{
			Y += DrawTextLine(TEXT("GOOOL!"), UKicksBrandTheme::GetNeonGreenColor(), CenterX, Y, Large, 2.4f, true) + S(6.0f);
		}
		else if (!bIsTraining && Phase != EKicksMatchPhase::Playing)
		{
			Y += DrawTextLine(GetMatchPhaseLabel(Phase), UKicksBrandTheme::GetWhiteColor(), CenterX, Y, Large, 1.6f, true) + S(6.0f);
		}
	}

	const float Now = NowSeconds();
	if (Now < TimingResultExpireTime && LastTimingResult != EKicksTimingResult::None)
	{
		FString Label;
		FLinearColor Color;
		switch (LastTimingResult)
		{
		case EKicksTimingResult::GreenPerfect:
			Label = TEXT("TIMING PERFEITO");
			Color = UKicksBrandTheme::GetNeonGreenColor();
			break;
		case EKicksTimingResult::YellowOk:
			Label = TEXT("TIMING BOM");
			Color = KicksHUDColors::Yellow;
			break;
		default:
			Label = TEXT("ERROU O TIMING");
			Color = KicksHUDColors::Red;
			break;
		}
		Y += DrawTextLine(Label, Color, CenterX, Y, Large, 1.5f, true) + S(4.0f);
	}

	if (Now < FeedbackExpireTime && !FeedbackMessage.IsEmpty())
	{
		const FString Text = (FeedbackPoints != 0)
			? FString::Printf(TEXT("%s  %s%d"), *FeedbackMessage, (FeedbackPoints > 0) ? TEXT("+") : TEXT(""), FeedbackPoints)
			: FeedbackMessage;
		DrawTextLine(Text, UKicksBrandTheme::GetWhiteColor(), CenterX, Y, Large, 1.2f, true);
	}
}

// ============================================================================
// Elementos no mundo (projetados)
// ============================================================================

void AKicksHUD::DrawActiveAthleteCursor(const AKicksAthleteCharacter* Athlete)
{
	const float HalfHeight = Athlete->GetCapsuleComponent() ? Athlete->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : 90.0f;
	const FVector Feet = Athlete->GetActorLocation() - FVector(0.0f, 0.0f, HalfHeight - 3.0f);

	DrawWorldCircle(Feet, ActiveCursorRadiusCm, FVector::ForwardVector, FVector::RightVector, UKicksBrandTheme::GetNeonGreenColor(), 2.0f);

	// Seta de direção (para onde o atleta está virado)
	FVector2D FeetScreen, TipScreen;
	const FVector Facing = Athlete->GetActorForwardVector().GetSafeNormal2D();
	if (!Athlete->HasBallControl() && ProjectToScreen(Feet + Facing * ActiveCursorRadiusCm, FeetScreen) && ProjectToScreen(Feet + Facing * (ActiveCursorRadiusCm + 45.0f), TipScreen))
	{
		DrawLine(FeetScreen.X, FeetScreen.Y, TipScreen.X, TipScreen.Y, UKicksBrandTheme::GetNeonGreenColor(), 3.0f);
	}
}

void AKicksHUD::DrawActionBars(const AKicksAthleteCharacter* Athlete)
{
	FVector2D Anchor;
	if (!ProjectToScreen(Athlete->GetActorLocation() + FVector(0.0f, 0.0f, 135.0f), Anchor))
	{
		return;
	}

	const float W = S(150.0f);
	const float H = S(12.0f);
	const float X = Anchor.X - (W * 0.5f);
	float Y = Anchor.Y - S(40.0f);
	UFont* Small = GEngine->GetSmallFont();

	// --- Chute: força + Timing ---
	if (const UKicksShootingComponent* Shooting = Athlete->GetShootingComponent())
	{
		const EKicksShotState ShotState = Shooting->GetShotState();
		if (ShotState == EKicksShotState::Charging)
		{
			DrawTextLine(TEXT("CHUTE"), UKicksBrandTheme::GetWhiteColor(), X, Y - S(16.0f), Small, 1.0f);
			DrawBar(X, Y, W, H, Shooting->GetCurrentShotPower(), UKicksBrandTheme::GetElectricPurpleColor(), KicksHUDColors::BarBack);
		}
		else if (ShotState == EKicksShotState::WindUp)
		{
			DrawTextLine(TEXT("TOQUE DE NOVO NO IMPACTO"), UKicksBrandTheme::GetWhiteColor(), X, Y - S(16.0f), Small, 1.0f);

			// Trilha do Timing: o marcador anda da esquerda (soltou) até a direita (impacto).
			const float Duration = FMath::Max(0.01f, Shooting->GetWindUpDurationSec());
			const float OkFrac = FMath::Clamp(Shooting->GetOkTimingHalfWindowSec() / Duration, 0.0f, 1.0f);
			const float PerfectFrac = FMath::Clamp(Shooting->GetPerfectTimingHalfWindowSec() / Duration, 0.0f, 1.0f);

			DrawRect(KicksHUDColors::Red * FLinearColor(1.0f, 1.0f, 1.0f, 0.7f), X, Y, W, H);
			DrawRect(KicksHUDColors::Yellow, X + W * (1.0f - OkFrac), Y, W * OkFrac, H);
			DrawRect(UKicksBrandTheme::GetNeonGreenColor(), X + W * (1.0f - PerfectFrac), Y, W * PerfectFrac, H);

			const float Progress = FMath::Clamp(1.0f - (Shooting->GetWindUpRemainingSec() / Duration), 0.0f, 1.0f);
			const float MarkerX = X + W * Progress;
			DrawRect(UKicksBrandTheme::GetWhiteColor(), MarkerX - S(2.0f), Y - S(4.0f), S(4.0f), H + S(8.0f));

			// Força travada logo abaixo
			DrawBar(X, Y + H + S(4.0f), W, S(5.0f), Shooting->GetCurrentShotPower(), UKicksBrandTheme::GetElectricPurpleColor(), KicksHUDColors::BarBack);
		}
	}

	// --- Passe ---
	if (const UKicksPassingComponent* Passing = Athlete->GetPassingComponent())
	{
		if (Passing->IsChargingPass())
		{
			DrawTextLine(TEXT("PASSE"), UKicksBrandTheme::GetWhiteColor(), X, Y - S(16.0f), Small, 1.0f);
			DrawBar(X, Y, W, H, Passing->GetCurrentPassPower(), UKicksBrandTheme::GetLilacColor(), KicksHUDColors::BarBack);
		}
	}

	// --- Stamina dupla: sprint atual + teto máximo ---
	if (const UKicksStaminaComponent* Stamina = Athlete->GetStaminaComponent())
	{
		const float SY = Anchor.Y + S(4.0f);
		const float SW = S(70.0f);
		const float SX = Anchor.X - (SW * 0.5f);
		const float Sprint01 = FMath::Clamp(Stamina->GetCurrentSprintNormalized(), 0.0f, 1.0f);
		const float Cap01 = FMath::Clamp(Stamina->GetMaxCapNormalized(), 0.0f, 1.0f);
		const FLinearColor SprintColor = Stamina->CanSprint() ? UKicksBrandTheme::GetNeonGreenColor() : KicksHUDColors::Red;

		DrawBar(SX, SY, SW, S(4.0f), Sprint01, SprintColor, KicksHUDColors::BarBack);
		DrawRect(UKicksBrandTheme::GetWhiteColor(), SX + SW * Cap01 - S(1.0f), SY - S(2.0f), S(2.0f), S(8.0f));
	}
}

void AKicksHUD::DrawBallMarker(const AKicksBall* Ball, const AKicksAthleteCharacter* ActiveAthlete)
{
	if (!Ball)
	{
		return;
	}

	const AKicksAthleteCharacter* Controller = Ball->GetCurrentControllerAthlete();
	const FVector BallLoc = Ball->GetActorLocation();
	const FVector Ground(BallLoc.X, BallLoc.Y, 2.0f);

	if (Controller)
	{
		const bool bOurs = (ActiveAthlete && Controller->GetTeamSide() == ActiveAthlete->GetTeamSide());
		const FLinearColor Color = bOurs ? UKicksBrandTheme::GetNeonGreenColor() : UKicksBrandTheme::GetAwayRadarPinkColor();
		DrawWorldCircle(Ground, KicksPitchConstants::BallRadiusCm + 10.0f, FVector::ForwardVector, FVector::RightVector, Color, 1.0f, 16);
	}

	// Sombra/ponto de chão quando a bola está no alto: ajuda a ler cavadinhas e cruzamentos.
	if (BallLoc.Z > 80.0f)
	{
		FVector2D BallScreen, GroundScreen;
		if (ProjectToScreen(BallLoc, BallScreen) && ProjectToScreen(Ground, GroundScreen))
		{
			DrawLine(BallScreen.X, BallScreen.Y, GroundScreen.X, GroundScreen.Y, KicksHUDColors::Dim, 1.0f);
			DrawWorldCircle(Ground, KicksPitchConstants::BallRadiusCm, FVector::ForwardVector, FVector::RightVector, KicksHUDColors::Dim, 1.5f, 12);
		}
	}
}

void AKicksHUD::DrawTrainingTarget(const AKicksTrainingGameMode* TrainingGM)
{
	const UKicksTrainingChallengeComponent* Challenge = TrainingGM->GetChallengeComponent();
	if (!Challenge)
	{
		return;
	}

	const FKicksTrainingTargetZone& Target = Challenge->GetActiveTargetZone();
	if (!Target.bActive)
	{
		return;
	}

	// Alvo no plano da baliza (Y/Z), visível de frente para o gol.
	DrawWorldCircle(Target.WorldCenter, Target.RadiusCm, FVector::RightVector, FVector::UpVector, UKicksBrandTheme::GetNeonGreenColor(), 3.0f);

	FVector2D LabelPos;
	if (ProjectToScreen(Target.WorldCenter + FVector(0.0f, 0.0f, Target.RadiusCm + 25.0f), LabelPos))
	{
		DrawTextLine(FString::Printf(TEXT("+%d"), Target.BonusPoints), UKicksBrandTheme::GetNeonGreenColor(), LabelPos.X, LabelPos.Y, GEngine->GetSmallFont(), 1.0f, true);
	}
}

// ============================================================================
// Legenda e debug
// ============================================================================

void AKicksHUD::DrawResultScreen(const AKicksGameState* KicksGS)
{
	const float CenterX = Canvas->ClipX * 0.5f;
	const float PanelW = S(760.0f);
	const float PanelH = S(330.0f);
	const float PanelX = CenterX - PanelW * 0.5f;
	const float PanelY = Canvas->ClipY * 0.5f - PanelH * 0.5f;
	UFont* Large = GEngine->GetLargeFont();

	DrawPanel(0.0f, 0.0f, Canvas->ClipX, Canvas->ClipY, FLinearColor(0.0f, 0.0f, 0.0f, 0.55f));
	DrawPanel(PanelX, PanelY, PanelW, PanelH, FLinearColor(0.05f, 0.05f, 0.08f, 0.92f));
	DrawPanel(PanelX, PanelY, PanelW, S(6.0f), UKicksBrandTheme::GetNeonGreenColor());

	const int32 Home = KicksGS->GetHomeScore();
	const int32 Away = KicksGS->GetAwayScore();
	float Y = PanelY + S(28.0f);
	Y += DrawTextLine(TEXT("FIM DE JOGO"), UKicksBrandTheme::GetNeonGreenColor(), CenterX, Y, Large, 2.0f, true) + S(10.0f);
	Y += DrawTextLine(FString::Printf(TEXT("CASA  %d  x  %d  VISITANTE"), Home, Away), UKicksBrandTheme::GetWhiteColor(), CenterX, Y, Large, 2.2f, true) + S(10.0f);

	const FString Verdict = (Home == Away) ? TEXT("Empate")
		: (Home > Away ? TEXT("Vitória da casa") : TEXT("Vitória do visitante"));
	Y += DrawTextLine(Verdict, KicksHUDColors::Yellow, CenterX, Y, Large, 1.4f, true) + S(28.0f);

	DrawTextLine(TEXT("Enter / A  jogar de novo      Backspace / B / Start  menu"), KicksHUDColors::Dim, CenterX, Y, Large, 1.0f, true);
}

void AKicksHUD::DrawControlsHint()
{
	static const TCHAR* Lines[] = {
		TEXT("Mover: LS / WASD    Sprint: RT / Shift    Proteger: LT / Ctrl"),
		TEXT("Chute: B / Espaço (segure = força, toque de novo no impacto = Timing)"),
		TEXT("Colocado: RB/E + chute    Cavadinha: LB/Q + chute    Passe: A/J    Enfiada: Y/K    Cruzamento: X/U"),
		TEXT("Sem bola: B / Espaço desarme    LT+B / Ctrl+Espaço bote    X / U carrinho"),
		TEXT("Dribles: RS / setas    Debug: console 'kicks.Debug 1'"),
	};

	UFont* Small = GEngine->GetSmallFont();
	const bool bOffline = GetNetMode() == NM_Standalone;
	const int32 NumLines = UE_ARRAY_COUNT(Lines) + (bOffline ? 1 : 0);
	const float LineH = S(15.0f);
	float Y = Canvas->ClipY - S(24.0f) - LineH * NumLines;
	const float X = S(32.0f);

	DrawPanel(X - S(8.0f), Y - S(6.0f), S(640.0f), LineH * NumLines + S(12.0f), FLinearColor(0.0f, 0.0f, 0.0f, 0.45f));
	for (int32 i = 0; i < UE_ARRAY_COUNT(Lines); ++i)
	{
		DrawTextLine(Lines[i], KicksHUDColors::Dim, X, Y, Small, 1.0f);
		Y += LineH;
	}
	if (bOffline)
	{
		const TCHAR* Hint = ResolveTrainingGameMode()
			? TEXT("Start / Backspace  Menu    M  Partida    T / View  Desafio    R  Repor bola    G  Goleiro")
			: TEXT("Start / Backspace  Menu    M  Treino    Goleiro: segure R3 / F e mova com LS / WASD ou RS / setas");
		DrawTextLine(Hint, UKicksBrandTheme::GetNeonGreenColor(), X, Y, Small, 1.0f);
	}
}

void AKicksHUD::DrawDebugOverlay(const AKicksGameState* KicksGS, const AKicksAthleteCharacter* ActiveAthlete, const AKicksTrainingGameMode* TrainingGM)
{
	TArray<FString> Lines;
	Lines.Add(TEXT("KICKS DEBUG"));

	const AKicksBall* Ball = KicksGS ? KicksGS->GetMatchBall() : nullptr;
	if (KicksGS)
	{
		Lines.Add(FString::Printf(TEXT("Fase: %s"), *GetMatchPhaseLabel(KicksGS->GetMatchPhase())));
	}

	if (Ball)
	{
		const FVector Vel = Ball->GetBallVelocity();
		const AKicksAthleteCharacter* Holder = Ball->GetCurrentControllerAthlete();
		const AKicksAthleteCharacter* LastTouch = Ball->GetLastTouchAthlete();
		Lines.Add(FString::Printf(TEXT("Bola: %.0f km/h  Z=%.0f cm  %s"), Vel.Size() * 0.036f, Ball->GetActorLocation().Z, Ball->IsGrounded() ? TEXT("no chão") : TEXT("no ar")));
		Lines.Add(FString::Printf(TEXT("Posse: %s   Último toque: %s"),
			Holder ? *Holder->GetAthleteDisplayName() : TEXT("livre"),
			LastTouch ? *LastTouch->GetAthleteDisplayName() : TEXT("-")));

		if (UWorld* World = GetWorld())
		{
			const FVector BallLoc = Ball->GetActorLocation();
			DrawDebugDirectionalArrow(World, BallLoc, BallLoc + Vel * 0.25f, 40.0f, FColor::Cyan, false, -1.0f, 0, 2.0f);
		}
	}

	if (ActiveAthlete)
	{
		Lines.Add(FString::Printf(TEXT("Ativo: %s (%s)  Vel: %.0f cm/s"),
			*ActiveAthlete->GetAthleteDisplayName(),
			*UEnum::GetValueAsString(ActiveAthlete->GetTeamSide()),
			ActiveAthlete->GetVelocity().Size2D()));

		if (const UKicksShootingComponent* Shooting = ActiveAthlete->GetShootingComponent())
		{
			Lines.Add(FString::Printf(TEXT("Chute: %s  força=%.2f  windup=%.3f s"),
				*UEnum::GetValueAsString(Shooting->GetShotState()),
				Shooting->GetCurrentShotPower(),
				Shooting->GetWindUpRemainingSec()));
		}
		if (const UKicksStaminaComponent* Stamina = ActiveAthlete->GetStaminaComponent())
		{
			Lines.Add(FString::Printf(TEXT("Stamina: sprint=%.0f  teto=%.0f"), Stamina->GetCurrentSprintStamina(), Stamina->GetMaxEnergyCap()));
		}
	}

	const AKicksAthleteCharacter* GK = TrainingGM ? TrainingGM->GetTrainingGoalkeeper() : nullptr;
	if (GK)
	{
		if (const UKicksGoalkeeperComponent* GKComp = GK->GetGoalkeeperComponent())
		{
			const FString GKState = UEnum::GetValueAsString(GKComp->GetGoalkeeperState());
			Lines.Add(FString::Printf(TEXT("Goleiro: %s (%s)"), *GKState, GKComp->IsGoalkeeperActive() ? TEXT("ativo") : TEXT("desligado")));

			FVector2D GKScreen;
			if (ProjectToScreen(GK->GetActorLocation() + FVector(0.0f, 0.0f, 120.0f), GKScreen))
			{
				DrawTextLine(GKState, KicksHUDColors::Yellow, GKScreen.X, GKScreen.Y, GEngine->GetSmallFont(), 1.0f, true);
			}
		}
	}

	UFont* Small = GEngine->GetSmallFont();
	const float LineH = S(15.0f);
	const float W = S(420.0f);
	const float X = Canvas->ClipX - W - S(24.0f);
	float Y = S(28.0f);
	DrawPanel(X - S(8.0f), Y - S(6.0f), W + S(16.0f), LineH * Lines.Num() + S(12.0f), KicksHUDColors::PanelBack);
	for (int32 i = 0; i < Lines.Num(); ++i)
	{
		DrawTextLine(Lines[i], (i == 0) ? KicksHUDColors::Yellow : UKicksBrandTheme::GetWhiteColor(), X, Y, Small, 1.0f);
		Y += LineH;
	}
}

// ============================================================================
// Utilitários
// ============================================================================

bool AKicksHUD::ProjectToScreen(const FVector& WorldLocation, FVector2D& OutScreen) const
{
	if (!Canvas)
	{
		return false;
	}

	const FVector Projected = Canvas->Project(WorldLocation, false);
	if (Projected.Z <= 0.0f)
	{
		return false; // atrás da câmera
	}

	OutScreen = FVector2D(Projected.X, Projected.Y);
	return true;
}

void AKicksHUD::DrawWorldCircle(const FVector& Center, float RadiusCm, const FVector& AxisA, const FVector& AxisB, const FLinearColor& Color, float Thickness, int32 Segments)
{
	Segments = FMath::Max(6, Segments);
	FVector2D Prev;
	bool bPrevValid = ProjectToScreen(Center + AxisA * RadiusCm, Prev);

	for (int32 i = 1; i <= Segments; ++i)
	{
		const float Angle = (2.0f * PI * i) / Segments;
		const FVector Point = Center + (AxisA * FMath::Cos(Angle) + AxisB * FMath::Sin(Angle)) * RadiusCm;
		FVector2D Curr;
		const bool bCurrValid = ProjectToScreen(Point, Curr);
		if (bPrevValid && bCurrValid)
		{
			DrawLine(Prev.X, Prev.Y, Curr.X, Curr.Y, Color, Thickness);
		}
		Prev = Curr;
		bPrevValid = bCurrValid;
	}
}

void AKicksHUD::DrawPanel(float X, float Y, float W, float H, const FLinearColor& Color)
{
	DrawRect(Color, X, Y, W, H);
}

void AKicksHUD::DrawBar(float X, float Y, float W, float H, float Fill01, const FLinearColor& FillColor, const FLinearColor& BackColor)
{
	DrawRect(BackColor, X, Y, W, H);
	DrawRect(FillColor, X, Y, W * FMath::Clamp(Fill01, 0.0f, 1.0f), H);
}

float AKicksHUD::DrawTextLine(const FString& Text, const FLinearColor& Color, float X, float Y, UFont* Font, float Scale, bool bCenterX)
{
	const float FinalScale = Scale * HUDScale;
	float TextW = 0.0f;
	float TextH = 0.0f;
	GetTextSize(Text, TextW, TextH, Font, FinalScale);

	const float DrawX = bCenterX ? (X - TextW * 0.5f) : X;
	DrawText(Text, Color, DrawX, Y, Font, FinalScale);
	return TextH;
}

float AKicksHUD::S(float Value) const
{
	return Value * HUDScale;
}

float AKicksHUD::NowSeconds() const
{
	const UWorld* World = GetWorld();
	return World ? World->GetTimeSeconds() : 0.0f;
}

FString AKicksHUD::GetTrainingModeLabel(EKicksTrainingMode Mode)
{
	switch (Mode)
	{
	case EKicksTrainingMode::FreePlay1v1:      return TEXT("Livre 1v1 contra o goleiro");
	case EKicksTrainingMode::TimingFinishing:  return TEXT("Desafio: Finalização com Timing");
	case EKicksTrainingMode::SetPieceFreeKick: return TEXT("Desafio: Falta");
	case EKicksTrainingMode::SetPiecePenalty:  return TEXT("Desafio: Pênalti");
	case EKicksTrainingMode::DribbleCircuit:   return TEXT("Desafio: Circuito de Drible");
	default:                                   return TEXT("Treino");
	}
}

FString AKicksHUD::GetMatchPhaseLabel(EKicksMatchPhase Phase)
{
	switch (Phase)
	{
	case EKicksMatchPhase::PreMatch:        return TEXT("Pré-jogo");
	case EKicksMatchPhase::Kickoff:         return TEXT("Saída de bola");
	case EKicksMatchPhase::Playing:         return TEXT("Bola rolando");
	case EKicksMatchPhase::GoalScored:      return TEXT("Gol");
	case EKicksMatchPhase::SetPiece:        return TEXT("Bola parada");
	case EKicksMatchPhase::HalfTime:        return TEXT("Intervalo");
	case EKicksMatchPhase::GoldenGoalPause: return TEXT("Gol de Ouro");
	case EKicksMatchPhase::FullTime:        return TEXT("Fim de jogo");
	default:                                return TEXT("");
	}
}
