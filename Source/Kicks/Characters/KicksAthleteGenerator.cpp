#include "Characters/KicksAthleteGenerator.h"
#include "Misc/SecureHash.h"

FString UKicksAthleteGenerator::ComputePreviewDnaHash(
	const FString& FullName,
	const FString& NationalityCode,
	const FString& AppearanceDnaJson)
{
	const FString Payload = FString::Printf(TEXT("%s|%s|%s"), *FullName, *NationalityCode, *AppearanceDnaJson);
	FTCHARToUTF8 Utf8Payload(*Payload);

	uint8 Digest[FSHA1::DigestSize];
	FSHA1::HashBuffer(Utf8Payload.Get(), Utf8Payload.Length(), Digest);
	return BytesToHex(Digest, FSHA1::DigestSize).ToLower();
}

FKicksProceduralAthleteRecord UKicksAthleteGenerator::GenerateLocalPreviewAthlete(EKicksFieldRole PrimaryRole, int32 Seed)
{
	FRandomStream Rng(Seed);

	static const TCHAR* FirstNames[] = {
		TEXT("Lucas"), TEXT("Mateus"), TEXT("Gabriel"), TEXT("Rafael"),
		TEXT("Bruno"), TEXT("Thiago"), TEXT("Diego"), TEXT("Enzo"),
		TEXT("Caua"), TEXT("Leo"), TEXT("Nico"), TEXT("Yuri")
	};
	static const TCHAR* LastNames[] = {
		TEXT("Silva"), TEXT("Santos"), TEXT("Costa"), TEXT("Oliveira"),
		TEXT("Mendes"), TEXT("Rocha"), TEXT("Ribeiro"), TEXT("Almeida"),
		TEXT("Cardoso"), TEXT("Ferreira"), TEXT("Nunes"), TEXT("Gomes")
	};
	static const TCHAR* Nationalities[] = {
		TEXT("BR"), TEXT("AR"), TEXT("PT"), TEXT("ES"), TEXT("FR"), TEXT("DE"), TEXT("JP"), TEXT("GB")
	};

	const int32 FirstIdx = Rng.RandRange(0, UE_ARRAY_COUNT(FirstNames) - 1);
	const int32 LastIdx = Rng.RandRange(0, UE_ARRAY_COUNT(LastNames) - 1);
	const int32 NatIdx = Rng.RandRange(0, UE_ARRAY_COUNT(Nationalities) - 1);

	FKicksProceduralAthleteRecord Record;
	Record.FullName = FString::Printf(TEXT("%s %s"), FirstNames[FirstIdx], LastNames[LastIdx]);
	Record.NationalityCode = Nationalities[NatIdx];
	Record.PrimaryRole = PrimaryRole;
	Record.AthleteUuid = FGuid::NewGuid().ToString(EGuidFormats::DigitsWithHyphensLower);

	const int32 FaceId = Rng.RandRange(1, 32);
	const int32 HairId = Rng.RandRange(1, 24);
	const int32 SkinTone = Rng.RandRange(1, 8);
	const FString AppearanceJson = FString::Printf(TEXT("{\"face\":%d,\"hair\":%d,\"skin\":%d}"), FaceId, HairId, SkinTone);
	Record.DnaHash = ComputePreviewDnaHash(Record.FullName, Record.NationalityCode, AppearanceJson);

	FKicksAthleteStats& S = Record.Stats;
	S.HeightCm = (PrimaryRole == EKicksFieldRole::GK) ? Rng.FRandRange(185.0f, 198.0f) : Rng.FRandRange(168.0f, 192.0f);
	S.WeightKg = Rng.FRandRange(64.0f, 88.0f);
	S.WeakFootStars = Rng.RandRange(2, 5);

	// Base inicial equilibrada (~64) com afinidade posicional antes da evolução até o Cap 1260
	auto RollBase = [&Rng](int32 Bias) -> int32
	{
		return FMath::Clamp(62 + Bias + Rng.RandRange(-4, 6), 40, 82);
	};

	const bool bForward = (PrimaryRole == EKicksFieldRole::ST || PrimaryRole == EKicksFieldRole::LW || PrimaryRole == EKicksFieldRole::RW);
	const bool bMid = (PrimaryRole == EKicksFieldRole::CAM || PrimaryRole == EKicksFieldRole::CM || PrimaryRole == EKicksFieldRole::CDM);
	const bool bDef = (PrimaryRole == EKicksFieldRole::CB || PrimaryRole == EKicksFieldRole::LB || PrimaryRole == EKicksFieldRole::RB);
	const bool bGK = (PrimaryRole == EKicksFieldRole::GK);

	S.Acceleration = RollBase(bForward ? 8 : (bDef ? 2 : -4));
	S.SprintSpeed = RollBase(bForward ? 8 : (bDef ? 3 : -4));
	S.RunningAgility = RollBase(bForward || bMid ? 6 : 0);

	S.BallControl = RollBase(bMid || bForward ? 8 : -2);
	S.CloseDribbling = RollBase(bForward || bMid ? 7 : -3);
	S.Balance = RollBase(bMid ? 6 : 2);

	S.ShortPassing = RollBase(bMid ? 10 : (bDef ? 2 : 0));
	S.LongPassing = RollBase(bMid ? 8 : (bDef ? 2 : -4));
	S.VisionCurve = RollBase(bMid ? 9 : 0);

	S.Finishing = RollBase(bForward ? 12 : (bMid ? 2 : -10));
	S.ShotPower = RollBase(bForward ? 9 : 0);
	S.ComposureLongShots = RollBase(bForward || bMid ? 6 : -4);

	S.StandingTackle = RollBase(bDef ? 12 : (PrimaryRole == EKicksFieldRole::CDM ? 10 : -10));
	S.SlidingTackle = RollBase(bDef ? 10 : -12);
	S.Interceptions = RollBase(bDef || PrimaryRole == EKicksFieldRole::CDM ? 11 : -8);

	S.Stamina = RollBase(bMid ? 8 : 4);
	S.Strength = RollBase(bDef || PrimaryRole == EKicksFieldRole::ST ? 8 : 0);
	S.JumpingAerial = RollBase(PrimaryRole == EKicksFieldRole::CB || bGK ? 10 : 0);

	if (bGK)
	{
		S.GKReflexes = Rng.RandRange(70, 80);
		S.GKPositioning = Rng.RandRange(68, 78);
		S.GKDivingReach = Rng.RandRange(68, 78);
		S.GKHandling = Rng.RandRange(66, 76);
		S.GKRushSpeed = Rng.RandRange(64, 75);
		S.GKKicking = Rng.RandRange(62, 74);
	}

	Record.CapPointsUsed = CalculateOutfieldCapPointsUsed(Record.Stats);
	return Record;
}

int32 UKicksAthleteGenerator::CalculateOutfieldCapPointsUsed(const FKicksAthleteStats& Stats)
{
	return Stats.Acceleration + Stats.SprintSpeed + Stats.RunningAgility
		+ Stats.BallControl + Stats.CloseDribbling + Stats.Balance
		+ Stats.ShortPassing + Stats.LongPassing + Stats.VisionCurve
		+ Stats.Finishing + Stats.ShotPower + Stats.ComposureLongShots
		+ Stats.StandingTackle + Stats.SlidingTackle + Stats.Interceptions
		+ Stats.Stamina + Stats.Strength + Stats.JumpingAerial;
}

bool UKicksAthleteGenerator::ValidateCompetitiveCap(const FKicksAthleteStats& Stats, EKicksFieldRole PrimaryRole, FString& OutFailureReason)
{
	const int32 TotalPoints = CalculateOutfieldCapPointsUsed(Stats);
	if (TotalPoints > CompetitiveOutfieldCapPoints)
	{
		OutFailureReason = FString::Printf(
			TEXT("Total de pontos (%d) excede o Cap Competitivo (%d)."),
			TotalPoints,
			CompetitiveOutfieldCapPoints
		);
		return false;
	}

	auto IsPaceRole = [PrimaryRole]() {
		return PrimaryRole == EKicksFieldRole::LW || PrimaryRole == EKicksFieldRole::RW
			|| PrimaryRole == EKicksFieldRole::LB || PrimaryRole == EKicksFieldRole::RB;
	};
	auto IsForwardRole = [PrimaryRole]() {
		return PrimaryRole == EKicksFieldRole::ST || PrimaryRole == EKicksFieldRole::LW || PrimaryRole == EKicksFieldRole::RW;
	};
	auto IsPlaymakerRole = [PrimaryRole]() {
		return PrimaryRole == EKicksFieldRole::CAM || PrimaryRole == EKicksFieldRole::CM || PrimaryRole == EKicksFieldRole::CDM;
	};
	auto IsDefenderRole = [PrimaryRole]() {
		return PrimaryRole == EKicksFieldRole::CB || PrimaryRole == EKicksFieldRole::LB
			|| PrimaryRole == EKicksFieldRole::RB || PrimaryRole == EKicksFieldRole::CDM;
	};

	auto CheckStat = [&OutFailureReason](const TCHAR* Name, int32 Value, bool bIsSignature) -> bool
	{
		const int32 AllowedMax = bIsSignature ? ArchetypeSignatureMaxSubStat : StandardMaxSubStat;
		if (Value < 40 || Value > AllowedMax)
		{
			OutFailureReason = FString::Printf(TEXT("Atributo %s (%d) fora da faixa permitida [40..%d]."), Name, Value, AllowedMax);
			return false;
		}
		return true;
	};

	if (!CheckStat(TEXT("Acceleration"), Stats.Acceleration, IsPaceRole() || PrimaryRole == EKicksFieldRole::ST)) return false;
	if (!CheckStat(TEXT("SprintSpeed"), Stats.SprintSpeed, IsPaceRole())) return false;
	if (!CheckStat(TEXT("RunningAgility"), Stats.RunningAgility, IsPaceRole() || IsPlaymakerRole())) return false;
	if (!CheckStat(TEXT("BallControl"), Stats.BallControl, IsPlaymakerRole() || IsForwardRole())) return false;
	if (!CheckStat(TEXT("CloseDribbling"), Stats.CloseDribbling, IsForwardRole() || PrimaryRole == EKicksFieldRole::CAM)) return false;
	if (!CheckStat(TEXT("Balance"), Stats.Balance, IsPlaymakerRole() || IsForwardRole())) return false;
	if (!CheckStat(TEXT("ShortPassing"), Stats.ShortPassing, IsPlaymakerRole())) return false;
	if (!CheckStat(TEXT("LongPassing"), Stats.LongPassing, IsPlaymakerRole() || PrimaryRole == EKicksFieldRole::LB || PrimaryRole == EKicksFieldRole::RB)) return false;
	if (!CheckStat(TEXT("VisionCurve"), Stats.VisionCurve, IsPlaymakerRole())) return false;
	if (!CheckStat(TEXT("Finishing"), Stats.Finishing, IsForwardRole())) return false;
	if (!CheckStat(TEXT("ShotPower"), Stats.ShotPower, IsForwardRole())) return false;
	if (!CheckStat(TEXT("ComposureLongShots"), Stats.ComposureLongShots, IsForwardRole() || PrimaryRole == EKicksFieldRole::CAM)) return false;
	if (!CheckStat(TEXT("StandingTackle"), Stats.StandingTackle, IsDefenderRole())) return false;
	if (!CheckStat(TEXT("SlidingTackle"), Stats.SlidingTackle, IsDefenderRole())) return false;
	if (!CheckStat(TEXT("Interceptions"), Stats.Interceptions, IsDefenderRole())) return false;
	if (!CheckStat(TEXT("Stamina"), Stats.Stamina, PrimaryRole == EKicksFieldRole::CM || PrimaryRole == EKicksFieldRole::LB || PrimaryRole == EKicksFieldRole::RB)) return false;
	if (!CheckStat(TEXT("Strength"), Stats.Strength, PrimaryRole == EKicksFieldRole::CB || PrimaryRole == EKicksFieldRole::ST || PrimaryRole == EKicksFieldRole::CDM)) return false;
	if (!CheckStat(TEXT("JumpingAerial"), Stats.JumpingAerial, PrimaryRole == EKicksFieldRole::CB || PrimaryRole == EKicksFieldRole::ST)) return false;

	const bool bIsGK = (PrimaryRole == EKicksFieldRole::GK);
	if (!CheckStat(TEXT("GKReflexes"), Stats.GKReflexes, bIsGK)) return false;
	if (!CheckStat(TEXT("GKPositioning"), Stats.GKPositioning, bIsGK)) return false;
	if (!CheckStat(TEXT("GKDivingReach"), Stats.GKDivingReach, bIsGK)) return false;
	if (!CheckStat(TEXT("GKHandling"), Stats.GKHandling, bIsGK)) return false;
	if (!CheckStat(TEXT("GKRushSpeed"), Stats.GKRushSpeed, bIsGK)) return false;
	if (!CheckStat(TEXT("GKKicking"), Stats.GKKicking, bIsGK)) return false;

	OutFailureReason.Empty();
	return true;
}
