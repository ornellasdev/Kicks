#include "Match/KicksRankedSystem.h"

EKicksRankedDivision UKicksRankedSystem::GetDivisionForMMR(int32 MMR, bool bIsTop500)
{
	if (MMR >= 2500 && bIsTop500)
	{
		return EKicksRankedDivision::KicksProTop500;
	}

	if (MMR < 800)  return EKicksRankedDivision::BronzeIII;
	if (MMR < 900)  return EKicksRankedDivision::BronzeII;
	if (MMR < 1000) return EKicksRankedDivision::BronzeI;

	if (MMR < 1100) return EKicksRankedDivision::SilverIII;
	if (MMR < 1200) return EKicksRankedDivision::SilverII;
	if (MMR < 1300) return EKicksRankedDivision::SilverI;

	if (MMR < 1400) return EKicksRankedDivision::GoldIII;
	if (MMR < 1500) return EKicksRankedDivision::GoldII;
	if (MMR < 1600) return EKicksRankedDivision::GoldI;

	if (MMR < 1700) return EKicksRankedDivision::PlatinumIII;
	if (MMR < 1800) return EKicksRankedDivision::PlatinumII;
	if (MMR < 1900) return EKicksRankedDivision::PlatinumI;

	if (MMR < 2000) return EKicksRankedDivision::DiamondIII;
	if (MMR < 2100) return EKicksRankedDivision::DiamondII;
	if (MMR < 2200) return EKicksRankedDivision::DiamondI;

	if (MMR < 2300) return EKicksRankedDivision::MasterIII;
	if (MMR < 2400) return EKicksRankedDivision::MasterII;
	return EKicksRankedDivision::MasterI;
}

int32 UKicksRankedSystem::ComputeEloDelta(int32 PlayerMMR, int32 OpponentMMR, float ActualScore01, bool bIsPlacementMatch)
{
	const float ExpectedScore = 1.0f / (1.0f + FMath::Pow(10.0f, static_cast<float>(OpponentMMR - PlayerMMR) / 400.0f));
	const float KFactor = bIsPlacementMatch ? 48.0f : (PlayerMMR >= 2200 ? 16.0f : 24.0f);
	return FMath::RoundToInt(KFactor * (FMath::Clamp(ActualScore01, 0.0f, 1.0f) - ExpectedScore));
}

int32 UKicksRankedSystem::ComputeSeasonSoftResetMMR(int32 PreviousSeasonMMR)
{
	return FMath::RoundToInt(1200.0f + (static_cast<float>(PreviousSeasonMMR - 1200) * 0.70f));
}
