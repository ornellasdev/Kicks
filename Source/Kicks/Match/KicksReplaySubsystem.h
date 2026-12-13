#pragma once

#include "CoreMinimal.h"
#include "Core/KicksTypes.h"
#include "Subsystems/WorldSubsystem.h"
#include "KicksReplaySubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnKicksReplayStateChanged, bool, bIsPlaying);

/**
 * Subsistema de Replay Data-Driven do KICKS (v1.0):
 * - Grava snapshots leves (bola + 22 atletas) a 30 Hz em ring buffer durante EKicksMatchPhase::Playing.
 * - Fornece reprodução de highlights (ex: últimos 8s após gol) com câmera lenta e interpolação suave (Lerp + Slerp).
 */
UCLASS()
class KICKS_API UKicksReplaySubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

	UFUNCTION(BlueprintCallable, Category = "Kicks|Replay")
	void StartRecording();

	UFUNCTION(BlueprintCallable, Category = "Kicks|Replay")
	void StopRecording();

	UFUNCTION(BlueprintCallable, Category = "Kicks|Replay")
	void ClearReplayBuffer();

	UFUNCTION(BlueprintCallable, Category = "Kicks|Replay")
	bool StartGoalHighlightReplay(float LastNSeconds = 8.0f, float Speed = 0.65f);

	UFUNCTION(BlueprintCallable, Category = "Kicks|Replay")
	bool StartPlaybackFromTime(float StartMatchTimeSeconds, float Speed = 1.0f);

	UFUNCTION(BlueprintCallable, Category = "Kicks|Replay")
	void StopPlayback();

	UFUNCTION(BlueprintCallable, Category = "Kicks|Replay")
	void SetPlaybackSpeed(float NewSpeed);

	UFUNCTION(BlueprintCallable, Category = "Kicks|Replay")
	void SeekToNormalizedProgress(float Alpha01);

	UFUNCTION(BlueprintPure, Category = "Kicks|Replay")
	bool IsRecording() const { return bIsRecording; }

	UFUNCTION(BlueprintPure, Category = "Kicks|Replay")
	bool IsPlayingReplay() const { return bIsPlayingReplay; }

	UFUNCTION(BlueprintPure, Category = "Kicks|Replay")
	float GetRecordedDurationSeconds() const;

	UFUNCTION(BlueprintPure, Category = "Kicks|Replay")
	float GetPlaybackProgress01() const;

	UFUNCTION(BlueprintPure, Category = "Kicks|Replay")
	bool GetInterpolatedPlaybackFrame(FKicksReplayFrame& OutFrame) const;

	UPROPERTY(BlueprintAssignable, Category = "Kicks|Replay")
	FOnKicksReplayStateChanged OnReplayStateChanged;

protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Replay|Config", meta = (ClampMin = "10.0", ClampMax = "60.0"))
	float RecordRateHz = 30.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kicks|Replay|Config", meta = (ClampMin = "10.0", ClampMax = "300.0"))
	float MaxBufferedSeconds = 90.0f;

private:
	TArray<FKicksReplayFrame> RingBuffer;
	int32 RingHeadIndex = 0;
	int32 RingFrameCount = 0;

	bool bIsRecording = true;
	bool bIsPlayingReplay = false;

	float SampleAccumulator = 0.0f;
	float PlaybackTimeCursor = 0.0f;
	float PlaybackStartTime = 0.0f;
	float PlaybackEndTime = 0.0f;
	float PlaybackSpeed = 1.0f;

	int32 GetMaxBufferCapacity() const;
	const FKicksReplayFrame& GetOrderedFrame(int32 LogicalIndex) const;
	void CaptureCurrentFrame();
	void PushFrame(FKicksReplayFrame&& NewFrame);
};
