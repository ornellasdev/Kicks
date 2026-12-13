#pragma once

#include "CoreMinimal.h"
#include "KicksTypes.generated.h"

/**
 * Dimensões oficiais do campo em centímetros (1 UU = 1 cm).
 */
namespace KicksPitchConstants
{
	constexpr float PitchLengthCm = 10500.0f; // 105 m
	constexpr float PitchWidthCm  = 6800.0f;  // 68 m
	constexpr float HalfLengthCm  = PitchLengthCm * 0.5f;
	constexpr float HalfWidthCm   = PitchWidthCm * 0.5f;
	constexpr float GoalWidthCm   = 732.0f;   // 7.32 m
	constexpr float GoalHeightCm  = 244.0f;   // 2.44 m
	constexpr float BallRadiusCm  = 11.0f;    // FIFA Size 5 (~22 cm diameter)
	constexpr float PenaltyAreaLengthCm = 1650.0f;    // 16.5 m
	constexpr float PenaltyAreaHalfWidthCm = 2016.0f; // 40.32 m / 2
	constexpr float PenaltySpotFromGoalCm = 1100.0f;  // 11 m
	constexpr float CenterCircleRadiusCm = 915.0f;    // 9.15 m
	constexpr float DefaultHalfDurationSeconds = 300.0f; // 5 min por tempo
}

UENUM(BlueprintType)
enum class EKicksMatchPhase : uint8
{
	PreMatch    UMETA(DisplayName = "Pre-Match"),
	Kickoff     UMETA(DisplayName = "Kickoff"),
	Playing     UMETA(DisplayName = "Playing"),
	GoalScored      UMETA(DisplayName = "Goal Scored"),
	SetPiece        UMETA(DisplayName = "Set Piece"),
	HalfTime        UMETA(DisplayName = "Half Time"),
	GoldenGoalPause UMETA(DisplayName = "Golden Goal Pause"),
	FullTime        UMETA(DisplayName = "Full Time")
};

UENUM(BlueprintType)
enum class EKicksCameraMode : uint8
{
	CompetitiveWide UMETA(DisplayName = "Competitive Wide"),
	ProThirdPerson  UMETA(DisplayName = "Pro Third Person (Clubs)"),
	Broadcast       UMETA(DisplayName = "Broadcast (Spectator)")
};

UENUM(BlueprintType)
enum class EKicksTacticPlan : uint8
{
	Defensive  UMETA(DisplayName = "Defensive"),
	Balanced   UMETA(DisplayName = "Balanced"),
	Attacking  UMETA(DisplayName = "Attacking")
};

UENUM(BlueprintType)
enum class EKicksTeamSide : uint8
{
	None UMETA(DisplayName = "None"),
	Home UMETA(DisplayName = "Home"),
	Away UMETA(DisplayName = "Away")
};

UENUM(BlueprintType)
enum class EKicksPassType : uint8
{
	Short   UMETA(DisplayName = "Short Pass"),
	Through UMETA(DisplayName = "Through Ball"),
	Cross   UMETA(DisplayName = "Cross / Lob")
};

UENUM(BlueprintType)
enum class EKicksShotType : uint8
{
	Standard UMETA(DisplayName = "Standard Shot"),
	Finesse  UMETA(DisplayName = "Finesse Shot"),
	Chip     UMETA(DisplayName = "Chip Shot")
};

UENUM(BlueprintType)
enum class EKicksShotState : uint8
{
	Idle     UMETA(DisplayName = "Idle"),
	Charging UMETA(DisplayName = "Charging"),
	WindUp   UMETA(DisplayName = "WindUp")
};

UENUM(BlueprintType)
enum class EKicksTimingResult : uint8
{
	None         UMETA(DisplayName = "None (Standard Shot)"),
	GreenPerfect UMETA(DisplayName = "Green Neon (Perfect)"),
	YellowOk     UMETA(DisplayName = "Yellow (Regular)"),
	RedMistimed  UMETA(DisplayName = "Red (Mistimed)")
};

UENUM(BlueprintType)
enum class EKicksSkillMoveType : uint8
{
	None         UMETA(DisplayName = "None"),
	BallRoll     UMETA(DisplayName = "Ball Roll"),
	BodyFeint    UMETA(DisplayName = "Body Feint"),
	DragBack     UMETA(DisplayName = "Drag Back"),
	KnockOn      UMETA(DisplayName = "Knock-On"),
	Stepover     UMETA(DisplayName = "Stepover"),
	HeelToHeel   UMETA(DisplayName = "Heel-to-Heel"),
	Roulette     UMETA(DisplayName = "360 Roulette"),
	LaCroqueta   UMETA(DisplayName = "La Croqueta"),
	FakeShotStop UMETA(DisplayName = "Fake Shot Stop"),
	Elastico     UMETA(DisplayName = "Elastico"),
	McGeadySpin  UMETA(DisplayName = "McGeady Spin"),
	FlickUp      UMETA(DisplayName = "Flick Up")
};

UENUM(BlueprintType)
enum class EKicksTackleType : uint8
{
	Standing UMETA(DisplayName = "Standing Tackle"),
	Sliding  UMETA(DisplayName = "Sliding Tackle")
};

UENUM(BlueprintType)
enum class EKicksDefendState : uint8
{
	Idle           UMETA(DisplayName = "Idle"),
	StandingTackle UMETA(DisplayName = "Standing Tackle"),
	SlidingTackle  UMETA(DisplayName = "Sliding Tackle"),
	Recovering     UMETA(DisplayName = "Recovering")
};

UENUM(BlueprintType)
enum class EKicksGoalkeeperState : uint8
{
	Idle        UMETA(DisplayName = "Idle"),
	Positioning UMETA(DisplayName = "AI Positioning"),
	RushingOut  UMETA(DisplayName = "Rushing Out (Triangle/Y)"),
	ManualMove  UMETA(DisplayName = "Manual Move (R3+RS)"),
	Diving      UMETA(DisplayName = "Diving"),
	HoldingBall UMETA(DisplayName = "Holding Ball"),
	Recovering  UMETA(DisplayName = "Recovering")
};

UENUM(BlueprintType)
enum class EKicksSaveResult : uint8
{
	None   UMETA(DisplayName = "None"),
	Caught UMETA(DisplayName = "Caught"),
	Parried UMETA(DisplayName = "Parried")
};

UENUM(BlueprintType)
enum class EKicksFormationType : uint8
{
	F_433   UMETA(DisplayName = "4-3-3"),
	F_442   UMETA(DisplayName = "4-4-2"),
	F_4231  UMETA(DisplayName = "4-2-3-1"),
	F_41212 UMETA(DisplayName = "4-1-2-1-2 (Diamond)"),
	F_352   UMETA(DisplayName = "3-5-2"),
	F_343   UMETA(DisplayName = "3-4-3"),
	F_532   UMETA(DisplayName = "5-3-2"),
	F_4141  UMETA(DisplayName = "4-1-4-1")
};

UENUM(BlueprintType)
enum class EKicksDefensiveLineHeight : uint8
{
	Low    UMETA(DisplayName = "Low"),
	Medium UMETA(DisplayName = "Medium"),
	High   UMETA(DisplayName = "High")
};

UENUM(BlueprintType)
enum class EKicksPressingIntensity : uint8
{
	Contain      UMETA(DisplayName = "Contain"),
	Balanced     UMETA(DisplayName = "Balanced"),
	CounterPress UMETA(DisplayName = "Counter-Press")
};

UENUM(BlueprintType)
enum class EKicksAttackingStyle : uint8
{
	Possession       UMETA(DisplayName = "Possession"),
	Balanced         UMETA(DisplayName = "Balanced"),
	DirectTransition UMETA(DisplayName = "Direct Transition")
};

UENUM(BlueprintType)
enum class EKicksFieldRole : uint8
{
	GK  UMETA(DisplayName = "Goalkeeper"),
	CB  UMETA(DisplayName = "Center Back"),
	LB  UMETA(DisplayName = "Left Back"),
	RB  UMETA(DisplayName = "Right Back"),
	CDM UMETA(DisplayName = "Defensive Midfielder"),
	CM  UMETA(DisplayName = "Central Midfielder"),
	CAM UMETA(DisplayName = "Attacking Midfielder"),
	LW  UMETA(DisplayName = "Left Winger"),
	RW  UMETA(DisplayName = "Right Winger"),
	ST  UMETA(DisplayName = "Striker")
};

UENUM(BlueprintType)
enum class EKicksQuickTacticToggle : uint8
{
	AttackingFullbacks UMETA(DisplayName = "Attacking Fullbacks"),
	BoxInfiltration    UMETA(DisplayName = "Box Infiltration"),
	HugSideline        UMETA(DisplayName = "Hug Sideline"),
	ExtraStriker       UMETA(DisplayName = "Extra Striker"),
	OffsideTrap        UMETA(DisplayName = "Offside Trap"),
	CounterPressToggle UMETA(DisplayName = "Counter-Press"),
	CompactBlock       UMETA(DisplayName = "Compact Block"),
	DropBack           UMETA(DisplayName = "Drop Back")
};

UENUM(BlueprintType)
enum class EKicksAIRunCommand : uint8
{
	None              UMETA(DisplayName = "None"),
	TriggerRunInBehind UMETA(DisplayName = "Trigger Run In Behind (L1)"),
	CallShortSupport  UMETA(DisplayName = "Call Short Support (R1)")
};

UENUM(BlueprintType)
enum class EKicksSetPieceType : uint8
{
	None            UMETA(DisplayName = "None"),
	Kickoff         UMETA(DisplayName = "Kickoff"),
	ThrowIn         UMETA(DisplayName = "Throw-In"),
	CornerKick      UMETA(DisplayName = "Corner Kick"),
	GoalKick        UMETA(DisplayName = "Goal Kick"),
	FreeKick        UMETA(DisplayName = "Free Kick"),
	OffsideFreeKick UMETA(DisplayName = "Offside Free Kick"),
	Penalty         UMETA(DisplayName = "Penalty Kick")
};

UENUM(BlueprintType)
enum class EKicksCardType : uint8
{
	None   UMETA(DisplayName = "None"),
	Yellow UMETA(DisplayName = "Yellow Card"),
	Red    UMETA(DisplayName = "Red Card")
};

UENUM(BlueprintType)
enum class EKicksMatchHalf : uint8
{
	FirstHalf       UMETA(DisplayName = "1st Half"),
	SecondHalf      UMETA(DisplayName = "2nd Half"),
	ExtraTimeFirst  UMETA(DisplayName = "Extra Time 1st"),
	ExtraTimeSecond UMETA(DisplayName = "Extra Time 2nd"),
	GoldenGoal      UMETA(DisplayName = "Golden Goal (Sudden Death)")
};

UENUM(BlueprintType)
enum class EKicksRankedDivision : uint8
{
	Unranked       UMETA(DisplayName = "Unranked (MD5)"),
	BronzeIII      UMETA(DisplayName = "Bronze III"),
	BronzeII       UMETA(DisplayName = "Bronze II"),
	BronzeI        UMETA(DisplayName = "Bronze I"),
	SilverIII      UMETA(DisplayName = "Silver III"),
	SilverII       UMETA(DisplayName = "Silver II"),
	SilverI        UMETA(DisplayName = "Silver I"),
	GoldIII        UMETA(DisplayName = "Gold III"),
	GoldII         UMETA(DisplayName = "Gold II"),
	GoldI          UMETA(DisplayName = "Gold I"),
	PlatinumIII    UMETA(DisplayName = "Platinum III"),
	PlatinumII     UMETA(DisplayName = "Platinum II"),
	PlatinumI      UMETA(DisplayName = "Platinum I"),
	DiamondIII     UMETA(DisplayName = "Diamond III"),
	DiamondII      UMETA(DisplayName = "Diamond II"),
	DiamondI       UMETA(DisplayName = "Diamond I"),
	MasterIII      UMETA(DisplayName = "Master III"),
	MasterII       UMETA(DisplayName = "Master II"),
	MasterI        UMETA(DisplayName = "Master I"),
	KicksProTop500 UMETA(DisplayName = "Kicks Pro (Top 500)")
};

UENUM(BlueprintType)
enum class EKicksMatchType : uint8
{
	KicksTraining UMETA(DisplayName = "Kicks Training (Practice)"),
	KicksArena    UMETA(DisplayName = "Kicks Arena (Knockouts)"),
	Ranked1v1     UMETA(DisplayName = "Kicks Ranked (1v1)"),
	CustomMatch   UMETA(DisplayName = "Custom Match"),
	KicksClubs    UMETA(DisplayName = "Kicks Clubs (v2.0)")
};

UENUM(BlueprintType)
enum class EKicksArenaLeague : uint8
{
	Bronze   UMETA(DisplayName = "Bronze"),
	Silver   UMETA(DisplayName = "Prata"),
	Gold     UMETA(DisplayName = "Ouro"),
	Elite    UMETA(DisplayName = "Elite"),
	ProArena UMETA(DisplayName = "PRO ARENA")
};

UENUM(BlueprintType)
enum class EKicksArenaRunStatus : uint8
{
	NotStarted        UMETA(DisplayName = "Not Started"),
	Active            UMETA(DisplayName = "Active"),
	CompletedPromoted UMETA(DisplayName = "Completed & Promoted"),
	Eliminated        UMETA(DisplayName = "Eliminated")
};

UENUM(BlueprintType)
enum class EKicksPlayStyle : uint8
{
	None             UMETA(DisplayName = "None"),
	FirstTimePass    UMETA(DisplayName = "First-Time Pass"),
	IncisiveThrough  UMETA(DisplayName = "Incisive Through Ball"),
	FinesseShot      UMETA(DisplayName = "Finesse Shot"),
	ColdBlooded      UMETA(DisplayName = "Cold Blooded (Timing)"),
	SilkFirstTouch   UMETA(DisplayName = "Silk First Touch"),
	Anticipation     UMETA(DisplayName = "Anticipation"),
	ShieldTank       UMETA(DisplayName = "Shield Tank"),
	OneOnOneWall     UMETA(DisplayName = "1v1 Wall (GK)")
};

/**
 * 6 Pilares + 18 Subatributos (escala 40-99) + 6 Subatributos de Goleiro.
 * Definido em Docs/07-atributos-arquetipos-e-playstyles.md
 */
USTRUCT(BlueprintType)
struct KICKS_API FKicksAthleteStats
{
	GENERATED_BODY()

	// 1. Ritmo (PAC)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pace", meta = (ClampMin = "40", ClampMax = "99"))
	int32 Acceleration = 70;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pace", meta = (ClampMin = "40", ClampMax = "99"))
	int32 SprintSpeed = 70;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pace", meta = (ClampMin = "40", ClampMax = "99"))
	int32 RunningAgility = 70;

	// 2. Drible (DRI)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dribbling", meta = (ClampMin = "40", ClampMax = "99"))
	int32 BallControl = 70;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dribbling", meta = (ClampMin = "40", ClampMax = "99"))
	int32 CloseDribbling = 70;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dribbling", meta = (ClampMin = "40", ClampMax = "99"))
	int32 Balance = 70;

	// 3. Passe (PAS)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Passing", meta = (ClampMin = "40", ClampMax = "99"))
	int32 ShortPassing = 70;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Passing", meta = (ClampMin = "40", ClampMax = "99"))
	int32 LongPassing = 70;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Passing", meta = (ClampMin = "40", ClampMax = "99"))
	int32 VisionCurve = 70;

	// 4. Finalização (SHO)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shooting", meta = (ClampMin = "40", ClampMax = "99"))
	int32 Finishing = 70;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shooting", meta = (ClampMin = "40", ClampMax = "99"))
	int32 ShotPower = 70;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shooting", meta = (ClampMin = "40", ClampMax = "99"))
	int32 ComposureLongShots = 70;

	// 5. Defesa (DEF)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Defending", meta = (ClampMin = "40", ClampMax = "99"))
	int32 StandingTackle = 70;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Defending", meta = (ClampMin = "40", ClampMax = "99"))
	int32 SlidingTackle = 70;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Defending", meta = (ClampMin = "40", ClampMax = "99"))
	int32 Interceptions = 70;

	// 6. Físico (PHY)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Physical", meta = (ClampMin = "40", ClampMax = "99"))
	int32 Stamina = 70;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Physical", meta = (ClampMin = "40", ClampMax = "99"))
	int32 Strength = 70;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Physical", meta = (ClampMin = "40", ClampMax = "99"))
	int32 JumpingAerial = 70;

	// Bloco de Goleiro (GK)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Goalkeeper", meta = (ClampMin = "40", ClampMax = "99"))
	int32 GKReflexes = 50;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Goalkeeper", meta = (ClampMin = "40", ClampMax = "99"))
	int32 GKPositioning = 50;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Goalkeeper", meta = (ClampMin = "40", ClampMax = "99"))
	int32 GKDivingReach = 50;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Goalkeeper", meta = (ClampMin = "40", ClampMax = "99"))
	int32 GKHandling = 50;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Goalkeeper", meta = (ClampMin = "40", ClampMax = "99"))
	int32 GKRushSpeed = 50;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Goalkeeper", meta = (ClampMin = "40", ClampMax = "99"))
	int32 GKKicking = 50;

	// Características físicas e PlayStyles
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Profile", meta = (ClampMin = "155.0", ClampMax = "210.0"))
	float HeightCm = 180.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Profile", meta = (ClampMin = "55.0", ClampMax = "110.0"))
	float WeightKg = 75.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Profile", meta = (ClampMin = "1", ClampMax = "5"))
	int32 WeakFootStars = 3;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Profile")
	EKicksPlayStyle PrimaryPlayStyle = EKicksPlayStyle::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Profile")
	EKicksPlayStyle SecondaryPlayStyle = EKicksPlayStyle::None;

	static float NormalizeStat(int32 StatValue)
	{
		return FMath::Clamp(static_cast<float>(StatValue - 40) / 59.0f, 0.0f, 1.0f);
	}
};

USTRUCT(BlueprintType)
struct KICKS_API FKicksPassRequest
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Passing")
	FVector AimDirection = FVector::ForwardVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Passing", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float Power01 = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Passing")
	EKicksPassType PassType = EKicksPassType::Short;
};

USTRUCT(BlueprintType)
struct KICKS_API FKicksShotRequest
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Shooting")
	FVector AimDirection = FVector::ForwardVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Shooting", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float Power01 = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Shooting")
	EKicksShotType ShotType = EKicksShotType::Standard;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Shooting")
	EKicksTimingResult TimingResult = EKicksTimingResult::None;
};

USTRUCT(BlueprintType)
struct KICKS_API FKicksFormationSlot
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Tactics")
	EKicksFieldRole Role = EKicksFieldRole::CM;

	/** X in [0..1] (own goal -> opponent goal), Y in [-1..1] (left -> right touchline). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Tactics")
	FVector2D NormalizedAnchor = FVector2D(0.5f, 0.0f);
};

USTRUCT(BlueprintType)
struct KICKS_API FKicksTacticalPlanConfig
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Tactics")
	EKicksFormationType Formation = EKicksFormationType::F_433;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Tactics")
	EKicksDefensiveLineHeight LineHeight = EKicksDefensiveLineHeight::Medium;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Tactics")
	EKicksPressingIntensity Pressing = EKicksPressingIntensity::Balanced;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Tactics")
	EKicksAttackingStyle AttackingStyle = EKicksAttackingStyle::Balanced;
};

USTRUCT(BlueprintType)
struct KICKS_API FKicksRefereeCall
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Referee")
	EKicksSetPieceType SetPieceType = EKicksSetPieceType::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Referee")
	EKicksTeamSide AwardedTeam = EKicksTeamSide::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Referee")
	FVector SpotLocation = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Referee")
	EKicksCardType CardIssued = EKicksCardType::None;
};

USTRUCT(BlueprintType)
struct KICKS_API FKicksHUDVisibilitySettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|UI")
	bool bShowScoreboard = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|UI")
	bool bShowRadar = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|UI")
	bool bShowStaminaBar = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|UI")
	bool bShowTimingBar = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|UI")
	bool bShowPlayerNames = true;
};

USTRUCT(BlueprintType)
struct KICKS_API FKicksRadarBlip
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|UI|Radar")
	FVector2D NormalizedPitchPos = FVector2D(0.5f, 0.5f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|UI|Radar")
	EKicksTeamSide TeamSide = EKicksTeamSide::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|UI|Radar")
	bool bIsBall = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|UI|Radar")
	bool bIsActiveHuman = false;
};

USTRUCT(BlueprintType)
struct KICKS_API FKicksPlayerProfile
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Profile")
	FString PlayFabId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Profile")
	FString DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Profile")
	int32 BalanceKP = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Profile")
	int32 BalanceKC = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Profile")
	int32 SeasonPassLevel = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Profile")
	int32 SeasonPassXP = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Profile")
	int32 MMR = 1200;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Profile")
	int32 PlacementMatchesPlayed = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Profile")
	EKicksRankedDivision PeakDivision = EKicksRankedDivision::Unranked;
};

USTRUCT(BlueprintType)
struct KICKS_API FKicksProceduralAthleteRecord
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Athlete")
	FString AthleteUuid;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Athlete")
	FString DnaHash;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Athlete")
	FString OwnerPlayFabId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Athlete")
	FString PlayFabItemId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Athlete")
	FString FullName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Athlete")
	FString NationalityCode = TEXT("BR");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Athlete")
	EKicksFieldRole PrimaryRole = EKicksFieldRole::ST;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Athlete")
	FKicksAthleteStats Stats;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Athlete")
	int32 XP = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Athlete")
	int32 CapPointsUsed = 0;
};

USTRUCT(BlueprintType)
struct KICKS_API FKicksCustomMatchSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|CustomMatch")
	FString LobbyCode;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|CustomMatch")
	FString Region = TEXT("SouthAmerica");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|CustomMatch", meta = (ClampMin = "120.0", ClampMax = "600.0"))
	float HalfDurationSeconds = KicksPitchConstants::DefaultHalfDurationSeconds;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|CustomMatch")
	bool bEnableExtraTimeAndPenalties = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|CustomMatch")
	bool bCompetitiveRulesLocked = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|CustomMatch", meta = (ClampMin = "0", ClampMax = "16"))
	int32 MaxSpectators = 4;
};

USTRUCT(BlueprintType)
struct KICKS_API FKicksMarketListing
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Market")
	FString ListingId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Market")
	FString AthleteUuid;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Market")
	FString SellerPlayFabId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Market")
	int32 PriceKP = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Market")
	FString FullName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Market")
	EKicksFieldRole PrimaryRole = EKicksFieldRole::ST;
};

USTRUCT(BlueprintType)
struct KICKS_API FKicksReplayActorSample
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Replay")
	FVector Location = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Replay")
	FRotator Rotation = FRotator::ZeroRotator;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Replay")
	EKicksTeamSide TeamSide = EKicksTeamSide::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Replay")
	int32 SlotIndex = -1;
};

USTRUCT(BlueprintType)
struct KICKS_API FKicksReplayFrame
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Replay")
	float MatchTimeSeconds = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Replay")
	FVector BallLocation = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Replay")
	FRotator BallRotation = FRotator::ZeroRotator;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Replay")
	TArray<FKicksReplayActorSample> Athletes;
};

USTRUCT(BlueprintType)
struct KICKS_API FKicksMatchLiveStats
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Match|Stats")
	float HomePossessionPercent = 50.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Match|Stats")
	float AwayPossessionPercent = 50.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Match|Stats")
	int32 HomeShots = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Match|Stats")
	int32 AwayShots = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Match|Stats")
	int32 HomePasses = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Match|Stats")
	int32 AwayPasses = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Match|Stats")
	int32 HomeSaves = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Match|Stats")
	int32 AwaySaves = 0;
};

USTRUCT(BlueprintType)
struct KICKS_API FKicksArenaLeagueRule
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Arena")
	EKicksArenaLeague League = EKicksArenaLeague::Bronze;

	/** 0 = ilimitado por tentativas (eliminação ocorre por MaxLossesToEliminate). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Arena")
	int32 MaxAttempts = 20;

	/** 0 = sem limite direto de derrotas (eliminação ocorre ao esgotar MaxAttempts). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Arena")
	int32 MaxLossesToEliminate = 0;

	/** Vitórias exigidas por subdivisão (III -> II -> I). Vazio em PRO ARENA. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Arena")
	TArray<int32> SubdivisionWinsRequired;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Arena")
	bool bUsesMMRMatchmaking = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Arena")
	EKicksArenaLeague NextLeague = EKicksArenaLeague::Silver;
};

USTRUCT(BlueprintType)
struct KICKS_API FKicksArenaWeeklyRun
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Arena")
	FString EventWeekId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Arena")
	EKicksArenaLeague CurrentLeague = EKicksArenaLeague::Bronze;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Arena")
	EKicksArenaLeague NextWeekLeague = EKicksArenaLeague::Bronze;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Arena")
	int32 CurrentSubdivisionIndex = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Arena")
	int32 WinsInCurrentSubdivision = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Arena")
	int32 AttemptsUsed = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Arena")
	int32 MaxAttempts = 20;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Arena")
	int32 TotalWins = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Arena")
	int32 TotalLosses = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Arena")
	EKicksArenaRunStatus Status = EKicksArenaRunStatus::NotStarted;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Arena")
	bool bRewardsClaimed = false;
};

USTRUCT(BlueprintType)
struct KICKS_API FKicksArenaRewardSummary
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Arena|Rewards")
	int32 RewardKP = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Arena|Rewards")
	int32 SeasonPassXP = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Arena|Rewards")
	int32 CosmeticPackTier = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Arena|Rewards")
	FString TitleBadge;
};

USTRUCT(BlueprintType)
struct KICKS_API FKicksArenaLeaderboardEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Arena|Leaderboard")
	int32 Rank = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Arena|Leaderboard")
	FString PlayFabId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Arena|Leaderboard")
	FString DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Arena|Leaderboard")
	int32 ProArenaWins = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Arena|Leaderboard")
	int32 ProArenaLosses = 0;
};

UENUM(BlueprintType)
enum class EKicksTrainingMode : uint8
{
	FreePlay1v1      UMETA(DisplayName = "Free Play 1v1 vs GK"),
	TimingFinishing  UMETA(DisplayName = "Timing Finishing Challenge"),
	SetPieceFreeKick UMETA(DisplayName = "Free Kick Practice"),
	SetPiecePenalty  UMETA(DisplayName = "Penalty Kick Practice"),
	DribbleCircuit   UMETA(DisplayName = "Dribble Circuit (RS)")
};

USTRUCT(BlueprintType)
struct KICKS_API FKicksTrainingTargetZone
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Training")
	FVector WorldCenter = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Training")
	float RadiusCm = 85.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Training")
	int32 BonusPoints = 250;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Training")
	bool bActive = false;
};

USTRUCT(BlueprintType)
struct KICKS_API FKicksTrainingSessionStats
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Training")
	EKicksTrainingMode ActiveMode = EKicksTrainingMode::FreePlay1v1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Training")
	int32 CurrentScore = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Training")
	int32 PersonalBestScore = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Training")
	int32 CurrentStreak = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Training")
	int32 BestStreak = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Training")
	int32 GoalsScored = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Training")
	int32 GreenTimingShots = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Training")
	int32 CleanSkillMoves = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Training")
	int32 TargetsHit = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Training")
	int32 AttemptsTotal = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Training")
	float RemainingChallengeSeconds = 0.0f;
};

USTRUCT(BlueprintType)
struct KICKS_API FKicksPendingSubstitution
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Match|Substitution")
	int32 OutFormationSlotIndex = -1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Match|Substitution")
	int32 BenchIndex = -1;
};

USTRUCT(BlueprintType)
struct KICKS_API FKicksMatchPauseState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Match|Pause")
	bool bIsPaused = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Match|Pause")
	EKicksTeamSide RequestedByTeam = EKicksTeamSide::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Match|Pause")
	float RemainingSeconds = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Match|Pause")
	bool bPauseQueuedForNextStoppage = false;
};

USTRUCT(BlueprintType)
struct KICKS_API FKicksPlayerCardViewData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|UI|Card")
	FString DisplayName = TEXT("Athlete");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|UI|Card")
	EKicksFieldRole PrimaryRole = EKicksFieldRole::CM;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|UI|Card")
	int32 OverallRating = 70;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|UI|Card")
	float SprintStamina01 = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|UI|Card")
	float MaxCapStamina01 = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|UI|Card")
	int32 Pace = 70;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|UI|Card")
	int32 Shooting = 70;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|UI|Card")
	int32 Passing = 70;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|UI|Card")
	int32 Dribbling = 70;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|UI|Card")
	int32 Defending = 70;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|UI|Card")
	int32 Physical = 70;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|UI|Card")
	bool bIsOpponent = false;
};
