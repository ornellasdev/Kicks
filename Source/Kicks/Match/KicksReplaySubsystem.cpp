#include "Match/KicksReplaySubsystem.h"
#include "Ball/KicksBall.h"
#include "Characters/KicksAthleteCharacter.h"
#include "Core/KicksGameState.h"
#include "Engine/World.h"
#include "Stats/Stats.h"
#include "Tactics/KicksTeamManager.h"

void UKicksReplaySubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (bIsPlayingReplay)
	{
		PlaybackTimeCursor += DeltaTime * PlaybackSpeed;
		if (PlaybackTimeCursor >= PlaybackEndTime)
		{
			StopPlayback();
		}
		return;
	}

	if (!bIsRecording)
	{
		return;
	}

	const UWorld* World = GetWorld();
	const AKicksGameState* KicksGS = World ? World->GetGameState<AKicksGameState>() : nullptr;
	if (!KicksGS || KicksGS->GetMatchPhase() != EKicksMatchPhase::Playing)
	{
		return;
	}

	const float SampleInterval = 1.0f / FMath::Max(1.0f, RecordRateHz);
	SampleAccumulator += DeltaTime;
	if (SampleAccumulator >= SampleInterval)
	{
		SampleAccumulator = FMath::Fmod(SampleAccumulator, SampleInterval);
		CaptureCurrentFrame();
	}
}

TStatId UKicksReplaySubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UKicksReplaySubsystem, STATGROUP_Tickables);
}

bool UKicksReplaySubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UKicksReplaySubsystem::StartRecording()
{
	bIsRecording = true;
}

void UKicksReplaySubsystem::StopRecording()
{
	bIsRecording = false;
}

void UKicksReplaySubsystem::ClearReplayBuffer()
{
	RingBuffer.Reset();
	RingHeadIndex = 0;
	RingFrameCount = 0;
	SampleAccumulator = 0.0f;
}

bool UKicksReplaySubsystem::StartGoalHighlightReplay(float LastNSeconds, float Speed)
{
	if (RingFrameCount < 2)
	{
		return false;
	}

	const float LatestTime = GetOrderedFrame(RingFrameCount - 1).MatchTimeSeconds;
	const float DesiredStart = FMath::Max(GetOrderedFrame(0).MatchTimeSeconds, LatestTime - FMath::Max(0.5f, LastNSeconds));
	return StartPlaybackFromTime(DesiredStart, Speed);
}

bool UKicksReplaySubsystem::StartPlaybackFromTime(float StartMatchTimeSeconds, float Speed)
{
	if (RingFrameCount < 2)
	{
		return false;
	}

	const float EarliestTime = GetOrderedFrame(0).MatchTimeSeconds;
	const float LatestTime = GetOrderedFrame(RingFrameCount - 1).MatchTimeSeconds;
	if (LatestTime <= EarliestTime)
	{
		return false;
	}

	PlaybackStartTime = FMath::Clamp(StartMatchTimeSeconds, EarliestTime, LatestTime);
	PlaybackEndTime = LatestTime;
	PlaybackTimeCursor = PlaybackStartTime;
	PlaybackSpeed = FMath::Clamp(Speed, 0.1f, 4.0f);
	bIsPlayingReplay = true;

	OnReplayStateChanged.Broadcast(true);
	return true;
}

void UKicksReplaySubsystem::StopPlayback()
{
	if (!bIsPlayingReplay)
	{
		return;
	}

	bIsPlayingReplay = false;
	OnReplayStateChanged.Broadcast(false);
}

void UKicksReplaySubsystem::SetPlaybackSpeed(float NewSpeed)
{
	PlaybackSpeed = FMath::Clamp(NewSpeed, 0.1f, 4.0f);
}

void UKicksReplaySubsystem::SeekToNormalizedProgress(float Alpha01)
{
	if (!bIsPlayingReplay || PlaybackEndTime <= PlaybackStartTime)
	{
		return;
	}

	const float ClampedAlpha = FMath::Clamp(Alpha01, 0.0f, 1.0f);
	PlaybackTimeCursor = FMath::Lerp(PlaybackStartTime, PlaybackEndTime, ClampedAlpha);
}

float UKicksReplaySubsystem::GetRecordedDurationSeconds() const
{
	if (RingFrameCount < 2)
	{
		return 0.0f;
	}

	const float EarliestTime = GetOrderedFrame(0).MatchTimeSeconds;
	const float LatestTime = GetOrderedFrame(RingFrameCount - 1).MatchTimeSeconds;
	return FMath::Max(0.0f, LatestTime - EarliestTime);
}

float UKicksReplaySubsystem::GetPlaybackProgress01() const
{
	if (!bIsPlayingReplay || PlaybackEndTime <= PlaybackStartTime)
	{
		return 0.0f;
	}

	return FMath::Clamp((PlaybackTimeCursor - PlaybackStartTime) / (PlaybackEndTime - PlaybackStartTime), 0.0f, 1.0f);
}

bool UKicksReplaySubsystem::GetInterpolatedPlaybackFrame(FKicksReplayFrame& OutFrame) const
{
	if (RingFrameCount == 0)
	{
		return false;
	}

	if (RingFrameCount == 1)
	{
		OutFrame = GetOrderedFrame(0);
		return true;
	}

	const float FirstTime = GetOrderedFrame(0).MatchTimeSeconds;
	const float LastTime = GetOrderedFrame(RingFrameCount - 1).MatchTimeSeconds;

	if (PlaybackTimeCursor <= FirstTime)
	{
		OutFrame = GetOrderedFrame(0);
		return true;
	}
	if (PlaybackTimeCursor >= LastTime)
	{
		OutFrame = GetOrderedFrame(RingFrameCount - 1);
		return true;
	}

	// Busca binária do primeiro frame >= PlaybackTimeCursor
	int32 Low = 0;
	int32 High = RingFrameCount - 1;
	while (Low < High)
	{
		const int32 Mid = Low + (High - Low) / 2;
		if (GetOrderedFrame(Mid).MatchTimeSeconds < PlaybackTimeCursor)
		{
			Low = Mid + 1;
		}
		else
		{
			High = Mid;
		}
	}

	const int32 NextIdx = FMath::Clamp(Low, 1, RingFrameCount - 1);
	const int32 PrevIdx = NextIdx - 1;

	const FKicksReplayFrame& PrevFrame = GetOrderedFrame(PrevIdx);
	const FKicksReplayFrame& NextFrame = GetOrderedFrame(NextIdx);

	const float Span = FMath::Max(KINDA_SMALL_NUMBER, NextFrame.MatchTimeSeconds - PrevFrame.MatchTimeSeconds);
	const float Alpha = FMath::Clamp((PlaybackTimeCursor - PrevFrame.MatchTimeSeconds) / Span, 0.0f, 1.0f);

	OutFrame.MatchTimeSeconds = FMath::Lerp(PrevFrame.MatchTimeSeconds, NextFrame.MatchTimeSeconds, Alpha);
	OutFrame.BallLocation = FMath::Lerp(PrevFrame.BallLocation, NextFrame.BallLocation, Alpha);
	OutFrame.BallRotation = FQuat::Slerp(PrevFrame.BallRotation.Quaternion(), NextFrame.BallRotation.Quaternion(), Alpha).Rotator();

	OutFrame.Athletes.Reset(PrevFrame.Athletes.Num());
	for (const FKicksReplayActorSample& PrevAthlete : PrevFrame.Athletes)
	{
		FKicksReplayActorSample Sample = PrevAthlete;

		for (const FKicksReplayActorSample& NextAthlete : NextFrame.Athletes)
		{
			if (NextAthlete.TeamSide == PrevAthlete.TeamSide && NextAthlete.SlotIndex == PrevAthlete.SlotIndex)
			{
				Sample.Location = FMath::Lerp(PrevAthlete.Location, NextAthlete.Location, Alpha);
				Sample.Rotation = FQuat::Slerp(PrevAthlete.Rotation.Quaternion(), NextAthlete.Rotation.Quaternion(), Alpha).Rotator();
				break;
			}
		}

		OutFrame.Athletes.Add(Sample);
	}

	return true;
}

int32 UKicksReplaySubsystem::GetMaxBufferCapacity() const
{
	return FMath::Max(60, FMath::RoundToInt(RecordRateHz * MaxBufferedSeconds));
}

const FKicksReplayFrame& UKicksReplaySubsystem::GetOrderedFrame(int32 LogicalIndex) const
{
	const int32 Capacity = RingBuffer.Num();
	const int32 StartIndex = (RingFrameCount < Capacity) ? 0 : RingHeadIndex;
	const int32 ActualIndex = (StartIndex + LogicalIndex) % Capacity;
	return RingBuffer[ActualIndex];
}

void UKicksReplaySubsystem::CaptureCurrentFrame()
{
	const UWorld* World = GetWorld();
	const AKicksGameState* KicksGS = World ? World->GetGameState<AKicksGameState>() : nullptr;
	if (!KicksGS)
	{
		return;
	}

	FKicksReplayFrame Frame;
	Frame.MatchTimeSeconds = KicksGS->GetMatchTimeSeconds();

	if (const AKicksBall* MatchBall = KicksGS->GetMatchBall())
	{
		Frame.BallLocation = MatchBall->GetActorLocation();
		Frame.BallRotation = MatchBall->GetActorRotation();
	}

	auto SampleTeam = [&Frame](const AKicksTeamManager* TeamManager)
	{
		if (!TeamManager)
		{
			return;
		}

		for (const AKicksAthleteCharacter* Athlete : TeamManager->GetRoster())
		{
			if (!Athlete)
			{
				continue;
			}

			FKicksReplayActorSample Sample;
			Sample.Location = Athlete->GetActorLocation();
			Sample.Rotation = Athlete->GetActorRotation();
			Sample.TeamSide = Athlete->GetTeamSide();
			Sample.SlotIndex = Athlete->GetFormationSlotIndex();
			Frame.Athletes.Add(Sample);
		}
	};

	SampleTeam(KicksGS->GetTeamManager(EKicksTeamSide::Home));
	SampleTeam(KicksGS->GetTeamManager(EKicksTeamSide::Away));

	PushFrame(MoveTemp(Frame));
}

void UKicksReplaySubsystem::PushFrame(FKicksReplayFrame&& NewFrame)
{
	const int32 MaxCapacity = GetMaxBufferCapacity();
	if (RingBuffer.Num() > MaxCapacity)
	{
		ClearReplayBuffer();
	}

	if (RingBuffer.Num() < MaxCapacity)
	{
		RingBuffer.Add(MoveTemp(NewFrame));
		RingFrameCount = RingBuffer.Num();
		RingHeadIndex = 0;
		return;
	}

	RingBuffer[RingHeadIndex] = MoveTemp(NewFrame);
	RingHeadIndex = (RingHeadIndex + 1) % MaxCapacity;
	RingFrameCount = MaxCapacity;
}
