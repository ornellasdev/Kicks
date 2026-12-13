#include "Match/KicksArenaSystem.h"

FKicksArenaLeagueRule UKicksArenaSystem::GetLeagueRule(EKicksArenaLeague League)
{
	FKicksArenaLeagueRule Rule;
	Rule.League = League;

	switch (League)
	{
	case EKicksArenaLeague::Bronze:
		Rule.MaxAttempts = 20;
		Rule.MaxLossesToEliminate = 0;
		Rule.SubdivisionWinsRequired = { 2, 2, 2 };
		Rule.bUsesMMRMatchmaking = true;
		Rule.NextLeague = EKicksArenaLeague::Silver;
		break;

	case EKicksArenaLeague::Silver:
		Rule.MaxAttempts = 18;
		Rule.MaxLossesToEliminate = 0;
		Rule.SubdivisionWinsRequired = { 3, 2, 2 };
		Rule.bUsesMMRMatchmaking = false;
		Rule.NextLeague = EKicksArenaLeague::Gold;
		break;

	case EKicksArenaLeague::Gold:
		Rule.MaxAttempts = 16;
		Rule.MaxLossesToEliminate = 0;
		Rule.SubdivisionWinsRequired = { 4, 3, 2 };
		Rule.bUsesMMRMatchmaking = false;
		Rule.NextLeague = EKicksArenaLeague::Elite;
		break;

	case EKicksArenaLeague::Elite:
		Rule.MaxAttempts = 14;
		Rule.MaxLossesToEliminate = 0;
		Rule.SubdivisionWinsRequired = { 5, 3, 2 };
		Rule.bUsesMMRMatchmaking = false;
		Rule.NextLeague = EKicksArenaLeague::ProArena;
		break;

	case EKicksArenaLeague::ProArena:
	default:
		Rule.MaxAttempts = 0; // Ilimitado enquanto não atingir 2 derrotas
		Rule.MaxLossesToEliminate = 2;
		Rule.SubdivisionWinsRequired.Reset();
		Rule.bUsesMMRMatchmaking = false;
		Rule.NextLeague = EKicksArenaLeague::ProArena;
		break;
	}

	return Rule;
}

int32 UKicksArenaSystem::GetWinsRequiredForSubdivision(EKicksArenaLeague League, int32 SubdivisionIndex)
{
	const FKicksArenaLeagueRule Rule = GetLeagueRule(League);
	if (Rule.SubdivisionWinsRequired.IsValidIndex(SubdivisionIndex))
	{
		return Rule.SubdivisionWinsRequired[SubdivisionIndex];
	}
	return 0;
}

int32 UKicksArenaSystem::GetRemainingWinsNeededToPromote(const FKicksArenaWeeklyRun& Run)
{
	if (Run.CurrentLeague == EKicksArenaLeague::ProArena
		|| Run.Status == EKicksArenaRunStatus::CompletedPromoted
		|| Run.Status == EKicksArenaRunStatus::Eliminated)
	{
		return 0;
	}

	const FKicksArenaLeagueRule Rule = GetLeagueRule(Run.CurrentLeague);
	int32 Remaining = 0;

	for (int32 Idx = Run.CurrentSubdivisionIndex; Idx < Rule.SubdivisionWinsRequired.Num(); ++Idx)
	{
		const int32 TargetWins = Rule.SubdivisionWinsRequired[Idx];
		if (Idx == Run.CurrentSubdivisionIndex)
		{
			Remaining += FMath::Max(0, TargetWins - Run.WinsInCurrentSubdivision);
		}
		else
		{
			Remaining += TargetWins;
		}
	}

	return Remaining;
}

FKicksArenaWeeklyRun UKicksArenaSystem::CreateInitialWeeklyRun(const FString& EventWeekId, EKicksArenaLeague StartingLeague)
{
	const FKicksArenaLeagueRule Rule = GetLeagueRule(StartingLeague);

	FKicksArenaWeeklyRun Run;
	Run.EventWeekId = EventWeekId;
	Run.CurrentLeague = StartingLeague;
	Run.NextWeekLeague = StartingLeague;
	Run.CurrentSubdivisionIndex = 0;
	Run.WinsInCurrentSubdivision = 0;
	Run.AttemptsUsed = 0;
	Run.MaxAttempts = Rule.MaxAttempts;
	Run.TotalWins = 0;
	Run.TotalLosses = 0;
	Run.Status = EKicksArenaRunStatus::Active;
	Run.bRewardsClaimed = false;
	return Run;
}

bool UKicksArenaSystem::CanPlayAnotherArenaMatch(const FKicksArenaWeeklyRun& Run)
{
	return Run.Status == EKicksArenaRunStatus::Active || Run.Status == EKicksArenaRunStatus::NotStarted;
}

FKicksArenaWeeklyRun UKicksArenaSystem::ApplyMatchResult(const FKicksArenaWeeklyRun& CurrentRun, bool bWon)
{
	// Trava de tentativa única: run concluída ou eliminada não aceita novas partidas na mesma semana
	if (CurrentRun.Status == EKicksArenaRunStatus::CompletedPromoted
		|| CurrentRun.Status == EKicksArenaRunStatus::Eliminated)
	{
		return CurrentRun;
	}

	const FKicksArenaLeagueRule Rule = GetLeagueRule(CurrentRun.CurrentLeague);
	FKicksArenaWeeklyRun Updated = CurrentRun;
	Updated.MaxAttempts = Rule.MaxAttempts;

	if (Updated.Status == EKicksArenaRunStatus::NotStarted)
	{
		Updated.Status = EKicksArenaRunStatus::Active;
		Updated.NextWeekLeague = Updated.CurrentLeague;
	}

	++Updated.AttemptsUsed;

	if (bWon)
	{
		++Updated.TotalWins;
	}
	else
	{
		++Updated.TotalLosses;
	}

	// Caso especial: PRO ARENA (Top 500, eliminado ao acumular 2 derrotas)
	if (Updated.CurrentLeague == EKicksArenaLeague::ProArena)
	{
		Updated.NextWeekLeague = EKicksArenaLeague::ProArena;
		if (!bWon && Updated.TotalLosses >= Rule.MaxLossesToEliminate)
		{
			Updated.Status = EKicksArenaRunStatus::Eliminated;
		}
		return Updated;
	}

	// Ligas Bronze, Prata, Ouro e Elite (3 subdivisões por liga)
	if (bWon && Rule.SubdivisionWinsRequired.IsValidIndex(Updated.CurrentSubdivisionIndex))
	{
		++Updated.WinsInCurrentSubdivision;
		const int32 TargetWins = Rule.SubdivisionWinsRequired[Updated.CurrentSubdivisionIndex];

		if (Updated.WinsInCurrentSubdivision >= TargetWins)
		{
			if (Updated.CurrentSubdivisionIndex < (Rule.SubdivisionWinsRequired.Num() - 1))
			{
				++Updated.CurrentSubdivisionIndex;
				Updated.WinsInCurrentSubdivision = 0;
			}
			else
			{
				// Concluiu todas as subdivisões da liga: sobe para a próxima liga no próximo fim de semana
				Updated.Status = EKicksArenaRunStatus::CompletedPromoted;
				Updated.NextWeekLeague = Rule.NextLeague;
				return Updated;
			}
		}
	}

	// Verifica se esgotou o limite semanal de tentativas da liga sem completar a promoção
	if (Rule.MaxAttempts > 0 && Updated.AttemptsUsed >= Rule.MaxAttempts)
	{
		Updated.Status = EKicksArenaRunStatus::Eliminated;
		Updated.NextWeekLeague = Updated.CurrentLeague;
	}

	return Updated;
}

FKicksArenaRewardSummary UKicksArenaSystem::CalculateRewardSummary(const FKicksArenaWeeklyRun& Run, int32 ProArenaLeaderboardRank)
{
	FKicksArenaRewardSummary Reward;

	int32 BaseKP = 300;
	int32 BaseXP = 250;
	int32 BasePackTier = 1;

	switch (Run.CurrentLeague)
	{
	case EKicksArenaLeague::Bronze:
		BaseKP = 450;
		BaseXP = 350;
		BasePackTier = 1;
		break;
	case EKicksArenaLeague::Silver:
		BaseKP = 900;
		BaseXP = 600;
		BasePackTier = 2;
		break;
	case EKicksArenaLeague::Gold:
		BaseKP = 1600;
		BaseXP = 950;
		BasePackTier = 3;
		break;
	case EKicksArenaLeague::Elite:
		BaseKP = 2600;
		BaseXP = 1400;
		BasePackTier = 4;
		break;
	case EKicksArenaLeague::ProArena:
		BaseKP = 4000;
		BaseXP = 2000;
		BasePackTier = 5;
		break;
	}

	const int32 PromotionBonusKP = (Run.Status == EKicksArenaRunStatus::CompletedPromoted) ? (BaseKP / 2) : 0;
	const int32 ProgressBonusKP = (Run.TotalWins * 120) + (Run.CurrentSubdivisionIndex * 180);

	Reward.RewardKP = BaseKP + PromotionBonusKP + ProgressBonusKP;
	Reward.SeasonPassXP = BaseXP + (Run.TotalWins * 90) + ((Run.Status == EKicksArenaRunStatus::CompletedPromoted) ? 400 : 0);
	Reward.CosmeticPackTier = BasePackTier + ((Run.Status == EKicksArenaRunStatus::CompletedPromoted) ? 1 : 0);

	if (Run.CurrentLeague == EKicksArenaLeague::ProArena)
	{
		if (ProArenaLeaderboardRank > 0 && ProArenaLeaderboardRank <= 10)
		{
			Reward.RewardKP += 5000;
			Reward.CosmeticPackTier = 7;
			Reward.TitleBadge = TEXT("Kicks Arena Top 10");
		}
		else if (ProArenaLeaderboardRank > 0 && ProArenaLeaderboardRank <= 100)
		{
			Reward.RewardKP += 2500;
			Reward.CosmeticPackTier = 6;
			Reward.TitleBadge = TEXT("Kicks Arena Top 100");
		}
		else if (ProArenaLeaderboardRank > 0 && ProArenaLeaderboardRank <= 500)
		{
			Reward.RewardKP += 1200;
			Reward.CosmeticPackTier = 6;
			Reward.TitleBadge = TEXT("Kicks Arena Top 500");
		}
		else
		{
			Reward.TitleBadge = TEXT("PRO ARENA Contender");
		}
	}
	else if (Run.Status == EKicksArenaRunStatus::CompletedPromoted)
	{
		Reward.TitleBadge = TEXT("Arena League Champion");
	}

	return Reward;
}

bool UKicksArenaSystem::IsArenaWeekendOpenUtc(const FDateTime& UtcNow)
{
	const EDayOfWeek Day = UtcNow.GetDayOfWeek();
	const int32 Hour = UtcNow.GetHour();

	if (Day == EDayOfWeek::Friday)
	{
		return Hour >= 9;
	}
	if (Day == EDayOfWeek::Saturday || Day == EDayOfWeek::Sunday)
	{
		return true;
	}
	if (Day == EDayOfWeek::Monday)
	{
		return Hour < 9;
	}
	return false;
}

FString UKicksArenaSystem::GetCurrentEventWeekIdUtc(const FDateTime& UtcNow)
{
	// EDayOfWeek: Monday=0, Tuesday=1, Wednesday=2, Thursday=3, Friday=4, Saturday=5, Sunday=6
	const int32 Dow = static_cast<int32>(UtcNow.GetDayOfWeek());
	const int32 DaysSinceFriday = (Dow - 4 + 7) % 7;
	const FDateTime FridayDate = UtcNow - FTimespan::FromDays(DaysSinceFriday);
	return FString::Printf(TEXT("%04d-%02d-%02d"), FridayDate.GetYear(), FridayDate.GetMonth(), FridayDate.GetDay());
}
