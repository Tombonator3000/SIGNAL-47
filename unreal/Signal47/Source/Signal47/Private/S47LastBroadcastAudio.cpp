#include "S47LastBroadcastAudio.h"

#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "S47Audio.h"
#include "S47Main.h"

namespace
{
	constexpr double LastBroadcastFade = .045;
	constexpr float LastBroadcastHeadroom = .9f;
	constexpr int32 LastBroadcastRecords = 4;
	constexpr int32 LastBroadcastLongRecord = 2;
	constexpr int32 LastBroadcastReserveRecord = 3;

	struct FDacSound
	{
		const TCHAR* Name;
		double HighPass, LowPass, Gain;
	};
	FDacSound DacSound(EDacListening Place)
	{
		switch (Place)
		{
			case EDacListening::Street: return {TEXT("Street"), 230., 1220., .32};
			case EDacListening::Store: return {TEXT("Store"), 260., 3650., .68};
			default: return {TEXT("Studio"), 30., 11000., 1.};
		}
	}

	float RingRoomGain(EDacListening Place)
	{
		switch (Place)
		{
			case EDacListening::Street: return .04f;
			case EDacListening::Store: return 0.f;
			default: return .36f;
		}
	}
	constexpr int32 LastBroadcastCallerLines[] = {5, 5, 6, 4};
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
		StopShopID();
		AfterStationID = INDEX_NONE;
		Release(RecordChannel);
		RecordIndex = INDEX_NONE;
		return false;
	}
	if (Index == RecordIndex && RecordChannel.Source) return true;
	StopShopID();
	AfterStationID = INDEX_NONE;
	const bool bLong = Index == LastBroadcastLongRecord;
	RecordIndex = Play(RecordChannel, FString::Printf(TEXT("record_%d"), Index), !bLong) > 0 ? Index : INDEX_NONE;
	if (bLong && RecordChannel.Source)
	{
		RecordChannel.Source->OnEnded = [this] { StartStationID(LastBroadcastReserveRecord); };
	}
	return RecordIndex != INDEX_NONE;
}

double FS47LastBroadcastAudio::StationID()
{
	return StartStationID(0);
}

double FS47LastBroadcastAudio::StartStationID(int32 Next)
{
	StopShopID();
	RecordIndex = INDEX_NONE;
	AfterStationID = Next;
	const double Duration = Play(RecordChannel, TEXT("station_id"), false);
	if (RecordChannel.Source) RecordChannel.Source->OnEnded = [this] { FinishStationID(); };
	else FinishStationID();
	return Duration;
}

void FS47LastBroadcastAudio::FinishStationID()
{
	if (!StationIDOn()) return;
	const int32 Next = AfterStationID;
	AfterStationID = INDEX_NONE;
	Record(Next);
}

void FS47LastBroadcastAudio::StartShopID()
{
	if (ListeningPlace != EDacListening::Store || RecordIndex < 0 || RecordChannel.Level <= 0.f) return;
	if (Play(ShopIdent, TEXT("station_id"), false) <= 0.) return;
	SetGain(RecordChannel, RecordChannel.Level);
	ShopIdent.Source->OnEnded = [this] { StopShopID(); };
	UE_LOG(LogTemp, Display, TEXT("DAC shop ID after hum record=%d at=%.2f"), RecordIndex, RecordElapsed());
}

void FS47LastBroadcastAudio::StopShopID()
{
	if (!ShopIdent.Source) return;
	Release(ShopIdent);
	SetGain(RecordChannel, RecordChannel.Level);
}

double FS47LastBroadcastAudio::RecordElapsed() const
{
	return Elapsed(RecordChannel);
}

void FS47LastBroadcastAudio::Listening(EDacListening Place, float Proximity)
{
	const float Level = FMath::Clamp(Proximity, 0.f, 1.f);
	if (Place == ListeningPlace && FMath::IsNearlyEqual(Level, ListeningLevel)) return;
	const bool bChangedPlace = Place != ListeningPlace;
	if (bChangedPlace && ListeningPlace == EDacListening::Store)
	{
		Release(ShopVoice);
		StopShopID();
	}
	ListeningPlace = Place;
	ListeningLevel = Level;
	if (bChangedPlace && RingChannel.Source) SetGain(RingChannel, RingRoomGain(Place) / LastBroadcastHeadroom);
	const auto Profile = DacSound(Place);
	if (const auto Clock = RecordChannel.Clock.Pin(); Clock && ProgramRoom && ProgramHigh && ProgramLow)
	{
		FS47AudioContext::FBatch Batch(*Clock);
		const double Now = Clock->CurrentTime();
		ProgramRoom->Gain.CancelAndHoldAtTime(Now).LinearRampToValueAtTime(Profile.Gain * Level, Now + .18);
		if (bChangedPlace)
		{
			ProgramHigh->Frequency.CancelAndHoldAtTime(Now).LinearRampToValueAtTime(Profile.HighPass, Now + .18);
			ProgramLow->Frequency.CancelAndHoldAtTime(Now).LinearRampToValueAtTime(Profile.LowPass, Now + .18);
		}
	}
	if (bChangedPlace)
		UE_LOG(LogTemp, Display, TEXT("DAC program listening %s record=%d at=%.2f"), Profile.Name, RecordIndex, RecordElapsed());
}

FVector2D FS47LastBroadcastAudio::Meters() const
{
	return FVector2D(Meter(RecordChannel), Meter(CallerChannel));
}

double FS47LastBroadcastAudio::Caller(int32 CallerIndex, int32 LineIndex)
{
	if (CallerIndex < 0 || CallerIndex >= UE_ARRAY_COUNT(LastBroadcastCallerLines) ||
	    LineIndex < 0 || LineIndex >= LastBroadcastCallerLines[CallerIndex]) return 0;
	Ring(false);
	if (AfterStationID == 0) FinishStationID();
	StopTape();
	return Play(CallerChannel, FString::Printf(TEXT("caller_%d_%d"), CallerIndex, LineIndex), false);
}

double FS47LastBroadcastAudio::CallerElapsed() const
{
	return CallerChannel.Level > 0.f ? CallerTransport() : 0.;
}

double FS47LastBroadcastAudio::CallerTransport() const
{
	return Elapsed(CallerChannel);
}

double FS47LastBroadcastAudio::Tape(int32 Index)
{
	if (Index < 0 || Index >= LastBroadcastTapes) return 0;
	StopCaller();
	return Play(TapeChannel, FString::Printf(TEXT("tape_%d"), Index), false);
}

double FS47LastBroadcastAudio::TapeElapsed() const
{
	return Elapsed(TapeChannel);
}

double FS47LastBroadcastAudio::RequestLine(int32 Index)
{
	if (Index == 0) return Play(ShopVoice, TEXT("request_0"), false);
	if (Index == 2)
	{
		const double Duration = Play(ShopVoice, TEXT("shop_hum"), false);
		if (ShopVoice.Source) ShopVoice.Source->OnEnded = [this] { StartShopID(); };
		return Duration;
	}
	if (Index != 1) return 0.;
	Ring(false);
	StopTape();
	if (AfterStationID == 0) FinishStationID();
	return Play(CallerChannel, TEXT("request_1"), false);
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
	Options.Gain = RingRoomGain(ListeningPlace);
	Options.bLoop = true;
	const FS47Play RingSound = Audio->Sfx(TEXT("phoneRing"), Options);
	if (!RingSound) return;
	RingChannel.Source = RingSound.Src;
	RingChannel.Gain = RingSound.Gain;
	RingChannel.Clock = Audio->Ctx;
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
	StopShopID();
	Release(RecordChannel);
	Release(CallerChannel);
	Release(TapeChannel);
	Release(RingChannel);
	Release(ShopVoice);
	RecordIndex = AfterStationID = INDEX_NONE;
	ListeningPlace = EDacListening::Studio;
	ListeningLevel = 1.f;
}

double FS47LastBroadcastAudio::Play(FChannel& Channel, const FString& Name, bool bLoop)
{
	Release(Channel);
	US47Main* Main = US47Main::Get(nullptr);
	US47Audio* Audio = Main ? Main->Audio.Get() : nullptr;
	if (!Audio || !Audio->Ctx) return 0;
	const bool bProgram = &Channel == &RecordChannel;
	const bool bShopIdent = &Channel == &ShopIdent;
	if (bShopIdent && !ProgramHigh) return 0;
	const auto Output = bProgram ? Audio->Music : Audio->SfxBus;
	if (!Output) return 0;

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
	Channel.Clip = Clip;
	Channel.Clock = Audio->Ctx;
	Channel.Start = Now;
	Channel.bLoop = bLoop;
	Channel.Source->Buffer = Clip;
	Channel.Source->bLoop = bLoop;
	Channel.Gain->Gain.SetValueAtTime(0., Now);
	Channel.Gain->Gain.LinearRampToValueAtTime(Channel.Level * LastBroadcastHeadroom, Now + LastBroadcastFade);
	Channel.Source->Connect(Channel.Gain);

	if (bProgram)
	{
		const auto Profile = DacSound(ListeningPlace);
		ProgramHigh = Context.CreateBiquadFilter();
		ProgramHigh->SetType(TEXT("highpass"));
		ProgramHigh->Frequency.SetValue(Profile.HighPass);
		ProgramHigh->Q.SetValue(.707);
		ProgramLow = Context.CreateBiquadFilter();
		ProgramLow->SetType(TEXT("lowpass"));
		ProgramLow->Frequency.SetValue(Profile.LowPass);
		ProgramLow->Q.SetValue(.707);
		ProgramRoom = Context.CreateGain();
		ProgramRoom->Gain.SetValue(Profile.Gain * ListeningLevel);
		Channel.Gain->Connect(ProgramHigh);
		ProgramHigh->Connect(ProgramLow);
		ProgramLow->Connect(ProgramRoom);
		ProgramRoom->Connect(Output);
	}
	else if (bShopIdent) Channel.Gain->Connect(ProgramHigh);
	else Channel.Gain->Connect(Output);
	Channel.Source->Start(Now);
	const double Duration = Clip->Duration();
	if (!bShopIdent)
		UE_LOG(LogTemp, Display, TEXT("S47 Dead Air County: playing %s (%.2f s%s)"), *Name, Duration, bLoop ? TEXT(", loop") : TEXT(""));
	return Duration;
}

double FS47LastBroadcastAudio::Elapsed(const FChannel& Channel)
{
	const auto Clock = Channel.Clock.Pin();
	if (!Clock || !Channel.Source || !Channel.Clip) return 0.;
	const double Age = FMath::Max(0., Clock->CurrentTime() - Channel.Start);
	const double Duration = Channel.Clip->Duration();
	return Channel.bLoop ? FMath::Fmod(Age, Duration) : FMath::Min(Age, Duration);
}

double FS47LastBroadcastAudio::Meter(const FChannel& Channel)
{
	const auto Clock = Channel.Clock.Pin();
	if (!Clock || !Channel.Clip || !Channel.Gain || Channel.Level <= 0.f) return 0.;
	const double Now = Clock->CurrentTime();
	const double Age = Now - Channel.Start;
	const FS47AudioBuffer& Clip = *Channel.Clip;
	const int32 Frames = Clip.Length();
	const double Rate = Clip.SampleRate();
	const float* Samples = Clip.GetChannelData(0);
	constexpr int32 Count = 180;
	constexpr double Window = .14;
	if (Age <= 0. || (!Channel.bLoop && Age >= Clip.Duration() + Window)) return 0.;
	const double Cursor = Channel.bLoop ? FMath::Fmod(Age, Clip.Duration()) : Age;
	double Sum = 0.;
	for (int32 I = 0; I < Count; ++I)
	{
		const double At = Cursor - I * Window / Count;
		int32 Frame = FMath::FloorToInt(At * Rate);
		if (Channel.bLoop && Age > Clip.Duration()) Frame = (Frame % Frames + Frames) % Frames;
		if (Frame >= 0 && Frame < Frames) Sum += FMath::Square(double(Samples[Frame]));
	}
	const double Rms = FMath::Sqrt(Sum / Count) * Channel.Gain->Gain.Value();
	const double Db = 20. * FMath::LogX(10., FMath::Max(1.e-6, Rms));
	return FMath::Clamp((Db + 48.) / 36., 0., 1.);
}

void FS47LastBroadcastAudio::SetGain(FChannel& Channel, float Level)
{
	Channel.Level = FMath::Clamp(Level, 0.f, 1.f);
	const auto Clock = Channel.Clock.Pin();
	if (!Clock || !Channel.Gain) return;
	const double Now = Clock->CurrentTime();
	const double Duck = &Channel == &RecordChannel && ShopIdent.Source ? .50 : 1.;
	Channel.Gain->Gain.CancelAndHoldAtTime(Now);
	Channel.Gain->Gain.LinearRampToValueAtTime(Channel.Level * LastBroadcastHeadroom * Duck, Now + LastBroadcastFade);
}

void FS47LastBroadcastAudio::Release(FChannel& Channel)
{
	if (Channel.Source) Channel.Source->OnEnded = nullptr;
	if (const auto Clock = Channel.Clock.Pin(); Clock && Channel.Source && Channel.Gain)
	{
		FS47AudioContext::FBatch Batch(*Clock);
		const double Now = Clock->CurrentTime();
		Channel.Gain->Gain.CancelAndHoldAtTime(Now);
		Channel.Gain->Gain.LinearRampToValueAtTime(0., Now + LastBroadcastFade);
		Channel.Source->Stop(Now + LastBroadcastFade);
	}
	Channel.Source.Reset();
	Channel.Gain.Reset();
	Channel.Clip.Reset();
	Channel.Clock.Reset();
	if (&Channel == &RecordChannel)
	{
		ProgramHigh.Reset();
		ProgramLow.Reset();
		ProgramRoom.Reset();
	}
}
