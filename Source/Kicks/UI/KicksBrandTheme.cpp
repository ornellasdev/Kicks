#include "UI/KicksBrandTheme.h"

namespace KicksBrandColorUtils
{
	static FLinearColor FromHexSRGB(const TCHAR* HexString)
	{
		return FLinearColor::FromSRGBColor(FColor::FromHex(HexString));
	}
}

FLinearColor UKicksBrandTheme::GetCarbonColor()
{
	return KicksBrandColorUtils::FromHexSRGB(TEXT("101014"));
}

FLinearColor UKicksBrandTheme::GetCarbon800Color()
{
	return KicksBrandColorUtils::FromHexSRGB(TEXT("1C1C23"));
}

FLinearColor UKicksBrandTheme::GetCarbon700Color()
{
	return KicksBrandColorUtils::FromHexSRGB(TEXT("2A2A33"));
}

FLinearColor UKicksBrandTheme::GetWhiteColor()
{
	return FLinearColor::White;
}

FLinearColor UKicksBrandTheme::GetElectricPurpleColor()
{
	return KicksBrandColorUtils::FromHexSRGB(TEXT("7C3AED"));
}

FLinearColor UKicksBrandTheme::GetDeepPurpleColor()
{
	return KicksBrandColorUtils::FromHexSRGB(TEXT("5B21B6"));
}

FLinearColor UKicksBrandTheme::GetLilacColor()
{
	return KicksBrandColorUtils::FromHexSRGB(TEXT("C4B5FD"));
}

FLinearColor UKicksBrandTheme::GetNeonGreenColor()
{
	return KicksBrandColorUtils::FromHexSRGB(TEXT("BFFF00"));
}

FLinearColor UKicksBrandTheme::GetErrorColor()
{
	return KicksBrandColorUtils::FromHexSRGB(TEXT("FF3B5C"));
}

FLinearColor UKicksBrandTheme::GetAlertColor()
{
	return KicksBrandColorUtils::FromHexSRGB(TEXT("FFB020"));
}

FLinearColor UKicksBrandTheme::GetAwayRadarPinkColor()
{
	return KicksBrandColorUtils::FromHexSRGB(TEXT("FF5C8A"));
}

FLinearColor UKicksBrandTheme::GetPitchGreenRefColor()
{
	return KicksBrandColorUtils::FromHexSRGB(TEXT("2F7D3A"));
}

FLinearColor UKicksBrandTheme::GetRankedDivisionColor(EKicksRankedDivision Division)
{
	switch (Division)
	{
	case EKicksRankedDivision::BronzeIII:
	case EKicksRankedDivision::BronzeII:
	case EKicksRankedDivision::BronzeI:
		return KicksBrandColorUtils::FromHexSRGB(TEXT("B87333"));

	case EKicksRankedDivision::SilverIII:
	case EKicksRankedDivision::SilverII:
	case EKicksRankedDivision::SilverI:
		return KicksBrandColorUtils::FromHexSRGB(TEXT("C3CAD4"));

	case EKicksRankedDivision::GoldIII:
	case EKicksRankedDivision::GoldII:
	case EKicksRankedDivision::GoldI:
		return KicksBrandColorUtils::FromHexSRGB(TEXT("F2C230"));

	case EKicksRankedDivision::PlatinumIII:
	case EKicksRankedDivision::PlatinumII:
	case EKicksRankedDivision::PlatinumI:
		return KicksBrandColorUtils::FromHexSRGB(TEXT("4FD8C4"));

	case EKicksRankedDivision::DiamondIII:
	case EKicksRankedDivision::DiamondII:
	case EKicksRankedDivision::DiamondI:
		return KicksBrandColorUtils::FromHexSRGB(TEXT("5B9BFF"));

	case EKicksRankedDivision::MasterIII:
	case EKicksRankedDivision::MasterII:
	case EKicksRankedDivision::MasterI:
		return KicksBrandColorUtils::FromHexSRGB(TEXT("E64DFF"));

	case EKicksRankedDivision::KicksProTop500:
		return GetElectricPurpleColor();

	case EKicksRankedDivision::Unranked:
	default:
		return KicksBrandColorUtils::FromHexSRGB(TEXT("5C5C6E"));
	}
}

FLinearColor UKicksBrandTheme::GetArenaLeagueColor(EKicksArenaLeague League)
{
	switch (League)
	{
	case EKicksArenaLeague::Bronze:
		return KicksBrandColorUtils::FromHexSRGB(TEXT("B87333"));
	case EKicksArenaLeague::Silver:
		return KicksBrandColorUtils::FromHexSRGB(TEXT("C3CAD4"));
	case EKicksArenaLeague::Gold:
		return KicksBrandColorUtils::FromHexSRGB(TEXT("F2C230"));
	case EKicksArenaLeague::Elite:
		return KicksBrandColorUtils::FromHexSRGB(TEXT("E64DFF"));
	case EKicksArenaLeague::ProArena:
	default:
		return GetNeonGreenColor();
	}
}
