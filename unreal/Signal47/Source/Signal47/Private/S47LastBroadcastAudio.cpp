#include "S47LastBroadcastAudio.h"

#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "S47Audio.h"
#include "S47Main.h"

namespace
{
	constexpr double LastBroadcastFade = .045;
	constexpr float LastBroadcastHeadroom = .9f;
	constexpr int32 LastBroadcastRecords = 2;
	constexpr int32 LastBroadcastCallerLines[] = {5, 5, 5, 4};
	constexpr int32 LastBroadcastTapes = 3;
}

FS47LastBroadcastAudio::~FS47LastBroadcastAudio()
{
	Stop();
}

bool FS47LastBroadcastAudio::Record(int32 Index)
{
	if (Index < 0 || Index >= LastBroadcastRecords)
	{
		Release(RecordChannel);
		RecordIndex = INDEX_NONE;
		return false;
	}
	if (Index == RecordIndex && RecordChannel.Source) return true;
	RecordIndex = Play(RecordChannel, FString::Printf(TEXT("record_%d"), Index), true) > 0 ? Index : INDEX_NONE;
	return RecordIndex != INDEX_NONE;
}

double FS47LastBroadcastAudio::Caller(int32 CallerIndex, int32 LineIndex)
{
	if (CallerIndex < 0 || CallerIndex >= UE_ARRAY_COUNT(LastBroadcastCallerLines) ||
	    LineIndex < 0 || LineIndex >= LastBroadcastCallerLines[CallerIndex]) return 0;
	Ring(false);
	StopTape();
	return Play(CallerChannel, FString::Printf(TEXT("caller_%d_%d"), CallerIndex, LineIndex), false);
}

double FS47LastBroadcastAudio::CallerElapsed() const
{
	const auto Clock=CallerClock.Pin();
	return Clock && CallerChannel.Source && CallerChannel.Level>0.f ? Clock->CurrentTime()-CallerStart : 0.;
}

double FS47LastBroadcastAudio::Tape(int32 Index)
{
	if (Index < 0 || Index >= LastBroadcastTapes) return 0;
	StopCaller();
	return Play(TapeChannel, FString::Printf(TEXT("tape_%d"), Index), false);
}

void FS47LastBroadcastAudio::SetRecordGain(float Gain)
{
	SetGain(RecordChannel, Gain);
}

void FS47LastBroadcastAudio::SetCallerGain(float Gain)
{
	SetGain(CallerChannel, Gain);
}

void FS47LastBroadcastAudio::Ring(bool bRinging)
{
	if (!bRinging)
	{
		Release(RingChannel);
		return;
	}
	if (RingChannel.Source) return;
	const US47Main* Main = US47Main::Get(nullptr);
	US47Audio* Audio = Main ? Main->Audio.Get() : nullptr;
	if (!Audio || !Audio->Ctx) return;

	FS47Sound Options;
	Options.Gain = .36f;
	Options.bLoop = true;
	const FS47Play RingSound = Audio->Sfx(TEXT("phoneRing"), Options);
	if (!RingSound) return;
	Owner = Audio;
	RingChannel.Source = RingSound.Src;
	RingChannel.Gain = RingSound.Gain;
}

void FS47LastBroadcastAudio::StopCaller()
{
	Release(CallerChannel);
}

void FS47LastBroadcastAudio::StopTape()
{
	Release(TapeChannel);
}

void FS47LastBroadcastAudio::Stop()
{
	Release(RecordChannel);
	Release(CallerChannel);
	Release(TapeChannel);
	Release(RingChannel);
	RecordIndex = INDEX_NONE;
}

double FS47LastBroadcastAudio::Play(FChannel& Channel, const FString& Name, bool bLoop)
{
	Release(Channel);
	US47Main* Main = US47Main::Get(nullptr);
	US47Audio* Audio = Main ? Main->Audio.Get() : nullptr;
	if (!Audio || !Audio->Ctx) return 0;
	const auto Output = bLoop ? Audio->Music : Audio->SfxBus;
	if (!Output) return 0;
	Owner = Audio;

	auto& Clip = Clips.FindOrAdd(Name);
	if (!Clip)
	{
		TArray<uint8> Bytes;
		const FString Path = FPaths::ProjectContentDir() / TEXT("LastBroadcast/Audio") / (Name + TEXT(".wav"));
		if (FFileHelper::LoadFileToArray(Bytes, *Path, FILEREAD_Silent)) Clip = S47Wa::DecodeWav(Bytes);
		if (!Clip || Clip->Length() <= 0)
		{
			UE_LOG(LogTemp, Warning, TEXT("S47 Dead Air County: could not play %s"), *Path);
			return 0;
		}
	}

	FS47AudioContext& Context = *Audio->Ctx;
	FS47AudioContext::FBatch Batch(Context);
	const double Now = Context.CurrentTime();
	Channel.Source = Context.CreateBufferSource();
	Channel.Gain = Context.CreateGain();
	Channel.Source->Buffer = Clip;
	Channel.Source->bLoop = bLoop;
	Channel.Gain->Gain.SetValueAtTime(0., Now);
	Channel.Gain->Gain.LinearRampToValueAtTime(Channel.Level * LastBroadcastHeadroom, Now + LastBroadcastFade);
	Channel.Source->Connect(Channel.Gain);
	Channel.Gain->Connect(Output);
	Channel.Source->Start(Now);
	if (&Channel==&CallerChannel)
	{
		CallerClock=Audio->Ctx;
		CallerStart=Now;
	}
	const double Duration = double(Clip->Length()) / Clip->SampleRate();
	UE_LOG(LogTemp, Display, TEXT("S47 Dead Air County: playing %s (%.2f s%s)"), *Name, Duration, bLoop ? TEXT(", loop") : TEXT(""));
	return Duration;
}

void FS47LastBroadcastAudio::SetGain(FChannel& Channel, float Level)
{
	Channel.Level = FMath::Clamp(Level, 0.f, 1.f);
	if (!Owner.IsValid() || !Owner->Ctx || !Channel.Gain) return;
	const double Now = Owner->Ctx->CurrentTime();
	Channel.Gain->Gain.CancelAndHoldAtTime(Now);
	Channel.Gain->Gain.LinearRampToValueAtTime(Channel.Level * LastBroadcastHeadroom, Now + LastBroadcastFade);
}

void FS47LastBroadcastAudio::Release(FChannel& Channel)
{
	if (Owner.IsValid() && Owner->Ctx && Channel.Source && Channel.Gain)
	{
		FS47AudioContext::FBatch Batch(*Owner->Ctx);
		const double Now = Owner->Ctx->CurrentTime();
		Channel.Gain->Gain.CancelAndHoldAtTime(Now);
		Channel.Gain->Gain.LinearRampToValueAtTime(0., Now + LastBroadcastFade);
		Channel.Source->Stop(Now + LastBroadcastFade);
	}
	Channel.Source.Reset();
	Channel.Gain.Reset();
}
