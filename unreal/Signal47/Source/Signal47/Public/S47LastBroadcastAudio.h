#pragma once

#include "CoreMinimal.h"

class FS47AudioBuffer;
class FS47AudioContext;
class FS47BufferSourceNode;
class FS47GainNode;
class US47Audio;

// Independent sources for the music deck, incoming line, and archive player.
class SIGNAL47_API FS47LastBroadcastAudio
{
public:
	~FS47LastBroadcastAudio();

	bool Record(int32 Index);
	double Caller(int32 CallerIndex, int32 LineIndex);
	double CallerElapsed() const;
	double Tape(int32 Index);
	void SetRecordGain(float Gain);
	void SetCallerGain(float Gain);
	void Ring(bool bRinging);
	void StopCaller();
	void StopTape();
	void Stop();

private:
	struct FChannel
	{
		TSharedPtr<FS47BufferSourceNode> Source;
		TSharedPtr<FS47GainNode> Gain;
		float Level = 1.f;
	};

	TWeakObjectPtr<US47Audio> Owner;
	TWeakPtr<FS47AudioContext> CallerClock;
	double CallerStart=0.;
	TMap<FString, TSharedPtr<FS47AudioBuffer>> Clips;
	FChannel RecordChannel{nullptr, nullptr, .6f};
	FChannel CallerChannel;
	FChannel TapeChannel{nullptr, nullptr, .78f};
	FChannel RingChannel;
	int32 RecordIndex = INDEX_NONE;

	double Play(FChannel& Channel, const FString& Name, bool bLoop);
	void SetGain(FChannel& Channel, float Level);
	void Release(FChannel& Channel);
};
