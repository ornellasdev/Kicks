#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Characters/KicksAthleteGenerator.h"
#include "Core/KicksTypes.h"
#include "Match/KicksArenaSystem.h"
#include "Match/KicksRankedSystem.h"
#include "Misc/DateTime.h"
#include "Networking/KicksNetStatics.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FKicksArenaLeagueProgressionTest,
	"Kicks.Arena.LeagueRulesAndProgression",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter
)

bool FKicksArenaLeagueProgressionTest::RunTest(const FString& Parameters)
{
	const FKicksArenaLeagueRule BronzeRule = UKicksArenaSystem::GetLeagueRule(EKicksArenaLeague::Bronze);
	TestEqual(TEXT("Bronze MaxAttempts"), BronzeRule.MaxAttempts, 20);
	TestTrue(TEXT("Bronze uses MMR matchmaking"), BronzeRule.bUsesMMRMatchmaking);
	TestEqual(TEXT("Bronze Subdivisions count"), BronzeRule.SubdivisionWinsRequired.Num(), 3);
	TestEqual(TEXT("Bronze III wins"), BronzeRule.SubdivisionWinsRequired[0], 2);
	TestEqual(TEXT("Bronze II wins"), BronzeRule.SubdivisionWinsRequired[1], 2);
	TestEqual(TEXT("Bronze I wins"), BronzeRule.SubdivisionWinsRequired[2], 2);

	const FKicksArenaLeagueRule GoldRule = UKicksArenaSystem::GetLeagueRule(EKicksArenaLeague::Gold);
	TestEqual(TEXT("Gold MaxAttempts"), GoldRule.MaxAttempts, 16);
	TestFalse(TEXT("Gold uses pool matchmaking"), GoldRule.bUsesMMRMatchmaking);
	TestEqual(TEXT("Gold III wins"), GoldRule.SubdivisionWinsRequired[0], 4);
	TestEqual(TEXT("Gold II wins"), GoldRule.SubdivisionWinsRequired[1], 3);
	TestEqual(TEXT("Gold I wins"), GoldRule.SubdivisionWinsRequired[2], 2);

	const FKicksArenaLeagueRule EliteRule = UKicksArenaSystem::GetLeagueRule(EKicksArenaLeague::Elite);
	TestEqual(TEXT("Elite MaxAttempts"), EliteRule.MaxAttempts, 14);
	TestEqual(TEXT("Elite III wins"), EliteRule.SubdivisionWinsRequired[0], 5);
	TestEqual(TEXT("Elite II wins"), EliteRule.SubdivisionWinsRequired[1], 3);
	TestEqual(TEXT("Elite I wins"), EliteRule.SubdivisionWinsRequired[2], 2);

	// Simula promocao do Bronze com 6 vitorias (2+2+2)
	FKicksArenaWeeklyRun BronzeRun = UKicksArenaSystem::CreateInitialWeeklyRun(TEXT("2026-12-11"), EKicksArenaLeague::Bronze);
	for (int32 WinIdx = 0; WinIdx < 6; ++WinIdx)
	{
		BronzeRun = UKicksArenaSystem::ApplyMatchResult(BronzeRun, true);
	}
	TestEqual(TEXT("Bronze promoted status"), BronzeRun.Status, EKicksArenaRunStatus::CompletedPromoted);
	TestEqual(TEXT("Next week league becomes Silver"), BronzeRun.NextWeekLeague, EKicksArenaLeague::Silver);
	TestFalse(TEXT("Single-entry lock blocks matches after promotion"), UKicksArenaSystem::CanPlayAnotherArenaMatch(BronzeRun));

	// Verifica que vitoria extra nao altera run concluida
	const FKicksArenaWeeklyRun LockedAfterPromo = UKicksArenaSystem::ApplyMatchResult(BronzeRun, true);
	TestEqual(TEXT("Locked run TotalWins unchanged"), LockedAfterPromo.TotalWins, 6);

	// PRO ARENA: infinito ate 2 derrotas
	FKicksArenaWeeklyRun ProRun = UKicksArenaSystem::CreateInitialWeeklyRun(TEXT("2026-12-11"), EKicksArenaLeague::ProArena);
	for (int32 i = 0; i < 25; ++i)
	{
		ProRun = UKicksArenaSystem::ApplyMatchResult(ProRun, true);
	}
	ProRun = UKicksArenaSystem::ApplyMatchResult(ProRun, false); // 1a derrota
	TestEqual(TEXT("ProArena still active after 1 loss"), ProRun.Status, EKicksArenaRunStatus::Active);
	TestTrue(TEXT("ProArena allows match after 1 loss"), UKicksArenaSystem::CanPlayAnotherArenaMatch(ProRun));

	ProRun = UKicksArenaSystem::ApplyMatchResult(ProRun, false); // 2a derrota
	TestEqual(TEXT("ProArena eliminated after 2 losses"), ProRun.Status, EKicksArenaRunStatus::Eliminated);
	TestFalse(TEXT("ProArena locked after 2 losses"), UKicksArenaSystem::CanPlayAnotherArenaMatch(ProRun));

	// Janela Sexta 09:00 UTC -> Segunda 09:00 UTC (2026-12-11 = Sexta, 2026-12-14 = Segunda)
	TestFalse(TEXT("Friday 08:59 UTC closed"), UKicksArenaSystem::IsArenaWeekendOpenUtc(FDateTime(2026, 12, 11, 8, 59, 0)));
	TestTrue(TEXT("Friday 09:00 UTC open"), UKicksArenaSystem::IsArenaWeekendOpenUtc(FDateTime(2026, 12, 11, 9, 0, 0)));
	TestTrue(TEXT("Sunday 18:00 UTC open"), UKicksArenaSystem::IsArenaWeekendOpenUtc(FDateTime(2026, 12, 13, 18, 0, 0)));
	TestTrue(TEXT("Monday 08:59 UTC open"), UKicksArenaSystem::IsArenaWeekendOpenUtc(FDateTime(2026, 12, 14, 8, 59, 0)));
	TestFalse(TEXT("Monday 09:00 UTC closed"), UKicksArenaSystem::IsArenaWeekendOpenUtc(FDateTime(2026, 12, 14, 9, 0, 0)));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FKicksRankedEloAndDivisionsTest,
	"Kicks.Ranked.EloAndDivisions",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter
)

bool FKicksRankedEloAndDivisionsTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("2047 MMR maps to Diamond II"), UKicksRankedSystem::GetDivisionForMMR(2047, false), EKicksRankedDivision::DiamondII);
	TestEqual(TEXT("2550 MMR Top 500 maps to KicksPro"), UKicksRankedSystem::GetDivisionForMMR(2550, true), EKicksRankedDivision::KicksProTop500);
	TestEqual(TEXT("2550 MMR non-Top500 maps to Master I"), UKicksRankedSystem::GetDivisionForMMR(2550, false), EKicksRankedDivision::MasterI);

	TestEqual(TEXT("MD5 win vs equal MMR (+24)"), UKicksRankedSystem::ComputeEloDelta(1200, 1200, 1.0f, true), 24);
	TestEqual(TEXT("Standard loss vs equal MMR (-12)"), UKicksRankedSystem::ComputeEloDelta(1200, 1200, 0.0f, false), -12);
	TestEqual(TEXT("Soft reset from 2200 -> 1900"), UKicksRankedSystem::ComputeSeasonSoftResetMMR(2200), 1900);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FKicksAthleteCapValidationTest,
	"Kicks.Athlete.CompetitiveCap1260",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter
)

bool FKicksAthleteCapValidationTest::RunTest(const FString& Parameters)
{
	const FKicksProceduralAthleteRecord StrikerA = UKicksAthleteGenerator::GenerateLocalPreviewAthlete(EKicksFieldRole::ST, 42);
	const FKicksProceduralAthleteRecord StrikerB = UKicksAthleteGenerator::GenerateLocalPreviewAthlete(EKicksFieldRole::ST, 42);
	TestEqual(TEXT("Deterministic preview athlete name"), StrikerA.FullName, StrikerB.FullName);
	TestEqual(TEXT("Deterministic DNA hash"), StrikerA.DnaHash, StrikerB.DnaHash);

	FString FailureReason;
	TestTrue(TEXT("Generated striker passes Cap 1260"), UKicksAthleteGenerator::ValidateCompetitiveCap(StrikerA.Stats, StrikerA.PrimaryRole, FailureReason));

	// Estoura soma total (> 1260)
	FKicksAthleteStats OverCapStats = StrikerA.Stats;
	OverCapStats.Acceleration = 85;
	OverCapStats.SprintSpeed = 85;
	OverCapStats.RunningAgility = 85;
	OverCapStats.BallControl = 85;
	OverCapStats.CloseDribbling = 85;
	OverCapStats.Balance = 85;
	OverCapStats.ShortPassing = 85;
	OverCapStats.LongPassing = 85;
	OverCapStats.VisionCurve = 85;
	OverCapStats.Finishing = 85;
	OverCapStats.ShotPower = 85;
	OverCapStats.ComposureLongShots = 85;
	OverCapStats.StandingTackle = 85;
	OverCapStats.SlidingTackle = 85;
	OverCapStats.Interceptions = 85;
	OverCapStats.Stamina = 85;
	OverCapStats.Strength = 85;
	OverCapStats.JumpingAerial = 85;
	TestFalse(TEXT("Over-cap 1530 points must be rejected"), UKicksAthleteGenerator::ValidateCompetitiveCap(OverCapStats, EKicksFieldRole::ST, FailureReason));

	// Testa atributo > 95 fora da assinatura do ST (ShortPassing nao e assinatura do ST)
	FKicksAthleteStats IllegalSubStat = StrikerA.Stats;
	IllegalSubStat.ShortPassing = 98;
	TestFalse(TEXT("Non-signature > 95 rejected for ST"), UKicksAthleteGenerator::ValidateCompetitiveCap(IllegalSubStat, EKicksFieldRole::ST, FailureReason));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FKicksNetTimingCompensationTest,
	"Kicks.Networking.TimingCompensation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter
)

bool FKicksNetTimingCompensationTest::RunTest(const FString& Parameters)
{
	const float NormalComp = UKicksNetStatics::ComputeCompensatedTimingDeltaSec(0.07f, 0.03f);
	TestTrue(TEXT("Normal latency compensation reduces delta to ~0.04s"), FMath::IsNearlyEqual(NormalComp, 0.04f, 0.001f));

	const float ClampedComp = UKicksNetStatics::ComputeCompensatedTimingDeltaSec(0.15f, 0.50f, 0.08f);
	TestTrue(TEXT("High latency clamped at MaxCompensationSec (0.08s -> 0.07s)"), FMath::IsNearlyEqual(ClampedComp, 0.07f, 0.001f));

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
