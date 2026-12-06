#pragma once

#include "CoreMinimal.h"

class FS47AudioBuffer;
class FS47BufferSourceNode;
class FS47GainNode;
class US47Audio;

// Two independent mixer channels for the record deck and the phone line.
class SIGNAL47_API FS47LastBroadcastAudio
{
public:
	~FS47LastBroadcastAudio();

	bool Record(int32 Index);
	double Caller(int32 CallerIndex, int32 LineIndex);
	void SetRecordGain(float Gain);
	void SetCallerGain(float Gain);
	void Ring(bool bRinging);
	void StopCaller();
	void Stop();

private:
	struct FChannel
	{
		TSharedPtr<FS47BufferSourceNode> Source;
		TSharedPtr<FS47GainNode> Gain;
		float Level = 1.f;
	};

	TWeakObjectPtr<US47Audio> Owner;
	TMap<FString, TSharedPtr<FS47AudioBuffer>> Clips;
	FChannel RecordChannel{nullptr, nullptr, .6f};
	FChannel CallerChannel;
	FChannel RingChannel;
	int32 RecordIndex = INDEX_NONE;

	double Play(FChannel& Channel, const FString& Name, bool bLoop);
	void SetGain(FChannel& Channel, float Level);
	void Release(FChannel& Channel);
};
