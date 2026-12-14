#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Core/KicksTypes.h"
#include "Dribbling/KicksDribblingComponent.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FKicksSkillMoveProfileTest,
	"Kicks.Dribbling.SkillMoveProfiles",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter
)

bool FKicksSkillMoveProfileTest::RunTest(const FString& Parameters)
{
	const FVector Forward = FVector::ForwardVector;
	const FVector Right = FVector::RightVector;
	const UEnum* MoveEnum = StaticEnum<EKicksSkillMoveType>();

	for (int32 Index = 0; Index < MoveEnum->NumEnums() - 1; ++Index)
	{
		const EKicksSkillMoveType Move = static_cast<EKicksSkillMoveType>(MoveEnum->GetValueByIndex(Index));
		if (Move == EKicksSkillMoveType::None)
		{
			continue;
		}
		const FString Name = MoveEnum->GetNameStringByIndex(Index);
		const FKicksSkillMoveProfile Profile = UKicksDribblingComponent::GetSkillMoveProfile(Move, Forward, Right, 1.0f);
		const bool bShouldRelease = Move == EKicksSkillMoveType::KnockOn || Move == EKicksSkillMoveType::FlickUp;

		// Dribles úteis: só os toques longos soltam a bola; os demais mantêm a posse.
		TestEqual(Name + TEXT(" releases ball"), Profile.bReleasesBall, bShouldRelease);
		// Cada drible tem arrancada própria e dura um toque curto.
		TestTrue(Name + TEXT(" body burst"), Profile.BodyBurstSpeed >= 200.0f && Profile.BodyBurstSpeed <= 700.0f);
		TestTrue(Name + TEXT(" duration"), Profile.DurationSec >= 0.2f && Profile.DurationSec <= 0.5f);
		// A bola não pode ficar isolada longe do pé durante o toque.
		TestTrue(Name + TEXT(" lead"), Profile.LeadScale >= 0.5f && Profile.LeadScale <= 1.8f);
	}
	return true;
}

#endif
