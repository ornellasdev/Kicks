#pragma once

#include "CoreMinimal.h"
#include "KicksTypes.generated.h"

UENUM(BlueprintType)
enum class EKicksMatchPhase : uint8
{
	PreMatch    UMETA(DisplayName = "Pre-Match"),
	Kickoff     UMETA(DisplayName = "Kickoff"),
	Playing     UMETA(DisplayName = "Playing"),
	GoalScored  UMETA(DisplayName = "Goal Scored"),
	SetPiece    UMETA(DisplayName = "Set Piece"),
	HalfTime    UMETA(DisplayName = "Half Time"),
	FullTime    UMETA(DisplayName = "Full Time")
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
	ExtraTimeSecond UMETA(DisplayName = "Extra Time 2nd")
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
