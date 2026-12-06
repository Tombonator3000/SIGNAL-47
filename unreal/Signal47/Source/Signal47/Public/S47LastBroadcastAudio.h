#pragma once

#include "CoreMinimal.h"

class FS47AudioBuffer;
class FS47AudioContext;
class FS47BiquadFilterNode;
class FS47BufferSourceNode;
class FS47GainNode;

enum class EDacListening : uint8 { Studio, Street, Store };

// The program keeps one playhead across the control room, street, and store.
class SIGNAL47_API FS47LastBroadcastAudio
{
public:
	FS47LastBroadcastAudio() = default;
	~FS47LastBroadcastAudio();
	FS47LastBroadcastAudio(const FS47LastBroadcastAudio&) = delete;
	FS47LastBroadcastAudio& operator=(const FS47LastBroadcastAudio&) = delete;

	bool Record(int32 Index);
	double StationID();
	bool StationIDOn() const { return AfterStationID != INDEX_NONE; }
	int32 RecordIndexNow() const { return RecordIndex; }
	double RecordElapsed() const;
	void Listening(EDacListening Place, float Proximity=1.f);
	FVector2D Meters() const;

	double Caller(int32 CallerIndex, int32 LineIndex);
	double CallerElapsed() const;
	double CallerTransport() const;
	double Tape(int32 Index);
	double TapeElapsed() const;
	double RequestLine(int32 Index);
	void SetRecordGain(float Gain);
	void SetCallerGain(float Gain);
	void Ring(bool bRinging);
	void StopCaller();
	void StopTape();
	void Stop();

private:
	struct FChannel
	{
		explicit FChannel(float InLevel=1.f) : Level(InLevel) {}

		TSharedPtr<FS47BufferSourceNode> Source;
		TSharedPtr<FS47GainNode> Gain;
		TSharedPtr<const FS47AudioBuffer> Clip;
		TWeakPtr<FS47AudioContext> Clock;
		double Start = 0.;
		float Level;
		bool bLoop = false;
	};

	TMap<FString, TSharedPtr<FS47AudioBuffer>> Clips;
	FChannel RecordChannel{.6f};
	FChannel CallerChannel;
	FChannel TapeChannel{.78f};
	FChannel RingChannel;
	FChannel ShopVoice{.88f};
	FChannel ShopIdent{.78f};
	TSharedPtr<FS47BiquadFilterNode> ProgramHigh, ProgramLow;
	TSharedPtr<FS47GainNode> ProgramRoom;
	EDacListening ListeningPlace = EDacListening::Studio;
	float ListeningLevel = 1.f;
	int32 RecordIndex = INDEX_NONE;
	int32 AfterStationID = INDEX_NONE;

	double StartStationID(int32 Next);
	void FinishStationID();
	void StartShopID();
	void StopShopID();
	double Play(FChannel& Channel, const FString& Name, bool bLoop);
	static double Elapsed(const FChannel& Channel);
	static double Meter(const FChannel& Channel);
	void SetGain(FChannel& Channel, float Level);
	void Release(FChannel& Channel);
};
