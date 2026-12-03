// NUMBERS-STATION-20261203: a numbers station now and then on the air between channels at the array receiver (S47NumbersStation.h).
#include "S47NumbersStation.h"
#include "S47Audio.h"
#include "S47FieldRadio.h"
#include "S47Freeform.h"
#include "S47Happenings.h"
#include "S47Main.h"
#include "S47Story.h"
#include "S47Rx.h"
#include "S47SignalInstrument.h"
#include "S47WebAudio.h"
#include "HAL/IConsoleManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace S47NumbersStationLocal
{
	TAutoConsoleVariable<int32> CVarNumbers(TEXT("s47.rx.Numbers"), 1, TEXT("NUMBERS-STATION-20261203: 1 now and then (seeded, at most two a night, mostly after dark, none on night 1 before a card is tuned) a numbers station breaks in while the TUNE dial sweeps between channels at the array receiver, clear of the card, the neighbour and CROSSTALK; a neutral console line once heard. No task, no score. 0: exactly as before."));
	int32 ForTest = -1;
	const TCHAR* const Names[S47NumbersStation::ClipCount] = { TEXT("numbers_poacher"), TEXT("numbers_gong"), TEXT("numbers_g06"), TEXT("numbers_skylark"), TEXT("numbers_buzzer") };
	uint32 NsHash(uint32 V) { V ^= V >> 16; V *= 0x7feb352du; V ^= V >> 15; V *= 0x846ca68bu; return V ^ (V >> 16); }
	double NsUnit(uint32 V) { return double(NsHash(V) & 0xffffff) / double(0x1000000); }
	uint32 NsKey(uint32 Seed, int32 Night, uint32 Salt) { return NsHash(Seed * 0x9E3779B1u ^ NsHash(uint32(Night) * 0x85EBCA77u + Salt) ^ 0x4E554D53u); }
}

bool S47NumbersStation::On()
{
	const int32 Forced = S47NumbersStationLocal::ForTest;
	return Forced >= 0 ? Forced != 0 : S47NumbersStationLocal::CVarNumbers.GetValueOnAnyThread() != 0;
}
void S47NumbersStation::SetOnForTest(int32 InOn) { S47NumbersStationLocal::ForTest = InOn; }

S47NumbersStation::FPlan S47NumbersStation::Plan(uint32 Seed, int32 Night)
{
	using S47NumbersStationLocal::NsHash; using S47NumbersStationLocal::NsUnit; using S47NumbersStationLocal::NsKey;
	FPlan P;
	if (Night <= 0) return P;
	const double R = NsUnit(NsKey(Seed, Night, 1));
	// night 1: one at most, half the time; later: none 30 %, one 50 %, two 20 % (under one a night on average)
	P.Breaks = Night == 1 ? (R < .5 ? 1 : 0) : R < .30 ? 0 : R < .80 ? 1 : 2;
	for (int32 K = 0; K < MaxBreaks; ++K)
	{
		const double U = NsUnit(NsKey(Seed, Night, 10 + K)), Dark = NsUnit(NsKey(Seed, Night, 20 + K));
		// mostly after dark (19:15 to 03:45), now and then in the dusk before it (16:30 to 19:00)
		P.StartH[K] = Dark < .85 ? 19.25 + 8.5 * U : 16.5 + 2.5 * U;
		P.U[K] = NsUnit(NsKey(Seed, Night, 30 + K));
		P.Clip[K] = int32(NsHash(NsKey(Seed, Night, 40 + K)) % uint32(ClipCount));
	}
	// two breaks: in clock order, apart (one break keeps its own first draw, so the lone one is not skewed early)
	if (P.Breaks >= 2 && P.StartH[1] < P.StartH[0]) Swap(P.StartH[0], P.StartH[1]);
	if (P.StartH[1] < P.StartH[0] + WindowH + .25) P.StartH[1] = P.StartH[0] + WindowH + .25 + NsUnit(NsKey(Seed, Night, 50)) * 2.;
	if (P.Clip[1] == P.Clip[0]) P.Clip[1] = (P.Clip[0] + 1) % ClipCount;
	return P;
}

bool S47NumbersStation::OnAir(const FPlan& P, int32 K, double NightHour)
{
	return K >= 0 && K < P.Breaks && K < MaxBreaks && FMath::IsFinite(NightHour) && NightHour >= P.StartH[K] && NightHour < P.StartH[K] + WindowH;
}

double S47NumbersStation::StationMhz(double U, double CardF, double NeighbourMhz)
{
	if (!FMath::IsFinite(U) || !FMath::IsFinite(CardF) || !FMath::IsFinite(NeighbourMhz)) return 0;
	const double A = S47Signal::FMin + EdgeMhz, B = S47Signal::FMax - EdgeMhz, Clr = ClearKHz / 1000.;
	const double Lo = FMath::Min(CardF, NeighbourMhz) - Clr, Hi = FMath::Max(CardF, NeighbourMhz) + Clr;
	const double L1 = FMath::Max(0., FMath::Min(Lo, B) - A), L2 = FMath::Max(0., B - FMath::Max(Hi, A));
	if (L1 + L2 <= 1e-6) return 0;
	const double Pos = FMath::Clamp(U, 0., 1.) * (L1 + L2);
	return Pos < L1 || L2 <= 0 ? A + FMath::Min(Pos, L1) : FMath::Max(Hi, A) + (Pos - L1);
}

bool S47NumbersStation::Clear(double At, double CardF, double NeighbourMhz, bool bXt, double XtMhz)
{
	if (!(At > 0) || !FMath::IsFinite(At) || !FMath::IsFinite(CardF) || !FMath::IsFinite(NeighbourMhz)) return false;
	if (FMath::Abs(At - CardF) * 1000. < ClearKHz - 1e-6 || FMath::Abs(At - NeighbourMhz) * 1000. < ClearKHz - 1e-6) return false;
	if (bXt && (!FMath::IsFinite(XtMhz) || FMath::Abs(At - XtMhz) * 1000. < XtClearKHz)) return false;
	return true;
}

double S47NumbersStation::Closeness(double Dial, double At)
{
	if (!FMath::IsFinite(Dial) || !FMath::IsFinite(At) || !(At > 0)) return 0;
	const double Off = FMath::Abs(Dial - At) * 1000.;
	return Off >= SpanKHz - 1e-6 ? 0. : .5 + .5 * FMath::Cos(PI * Off / SpanKHz);
}

double S47NumbersStation::HeterodyneHz(double Dial, double At)
{
	const double Off = FMath::IsFinite(Dial) && FMath::IsFinite(At) ? FMath::Min(FMath::Abs(Dial - At) * 1000., SpanKHz) : SpanKHz;
	return 160. + 120. * Off; // the beat note slides down as the dial closes on the carrier
}

double S47NumbersStation::Qsb(double T, uint32 Seed)
{
	using S47NumbersStationLocal::NsUnit;
	if (!FMath::IsFinite(T)) return 1.;
	const double P1 = 2. * PI * NsUnit(Seed + 1), P2 = 2. * PI * NsUnit(Seed + 2), P3 = 2. * PI * NsUnit(Seed + 3);
	const double V = .55 + .30 * FMath::Sin(2. * PI * .07 * T + P1) + .20 * FMath::Sin(2. * PI * .19 * T + P2) + .10 * FMath::Sin(2. * PI * .43 * T + P3);
	return FMath::Clamp(V, .08, 1.);
}

const TCHAR* S47NumbersStation::ClipName(int32 I) { return S47NumbersStationLocal::Names[FMath::Clamp(I, 0, ClipCount - 1)]; }
FString S47NumbersStation::LogLine() { return TEXT("RX UNLISTED CARRIER - VOICE, NUMBERS"); }

// ---- the voice ----

bool FS47NumbersStation::LoadClip(US47Audio* Audio, int32 I)
{
	// one recording (3 MB at most), the first time it is picked: never the whole set on one frame
	if (I < 0 || I >= S47NumbersStation::ClipCount) return false;
	if (Clips[I].IsValid() || bClipTried[I] || bUsedForTest || !Audio || !Audio->Ctx.IsValid()) return Clips[I].IsValid();
	bClipTried[I] = bTried = true;
	TArray<uint8> Bytes;
	const FString Path = FPaths::ProjectContentDir() / TEXT("NumbersStation/Audio") / FString(S47NumbersStation::ClipName(I)) + TEXT(".wav");
	if (FFileHelper::LoadFileToArray(Bytes, *Path, FILEREAD_Silent)) Clips[I] = S47Wa::DecodeWav(Bytes);
	if (Clips[I].IsValid() && Clips[I]->Length() <= 0) Clips[I].Reset();
	UE_LOG(LogTemp, Display, TEXT("S47: numbers station: %s %s"), S47NumbersStation::ClipName(I), Clips[I].IsValid() ? TEXT("read from Content/NumbersStation/Audio") : TEXT("not there (left out)"));
	return Clips[I].IsValid();
}

bool FS47NumbersStation::ClearOfAll(const FIn& In, double At) const
{
	if (!S47NumbersStation::Clear(At, In.CardF, In.NeighbourMhz, false, 0)) return false;
	for (int32 I = 0; I < FMath::Min(In.XtCount, FIn::MaxXt); ++I) if (!S47NumbersStation::Clear(At, In.CardF, In.NeighbourMhz, true, In.XtMhz[I])) return false;
	return true;
}

void FS47NumbersStation::UseClips(const TArray<TSharedPtr<FS47AudioBuffer>>& In)
{
	bTried = bUsedForTest = true;
	for (int32 I = 0; I < S47NumbersStation::ClipCount; ++I) Clips[I] = In.IsValidIndex(I) ? In[I] : nullptr;
}

int32 FS47NumbersStation::Voices() const { return Src.IsValid() ? 1 : 0; }
int32 FS47NumbersStation::Used() const { int32 N = 0; for (bool B : Done) N += B ? 1 : 0; return N; }

void FS47NumbersStation::Start(US47Audio* A, int32 Clip)
{
	FS47AudioContext& C = *A->Ctx;
	Owner = A;
	if (!NoiseBuf.IsValid())
	{
		const int32 Len = int32(C.SampleRate);
		NoiseBuf = C.CreateBuffer(1, Len, C.SampleRate);
		float* D = NoiseBuf->GetChannelData(0);
		for (int32 I = 0; I < Len; ++I) D[I] = float(S47NumbersStationLocal::NsUnit(uint32(I) * 2654435761u + 77u) * 2. - 1.);
	}
	FS47AudioContext::FBatch Batch(C);
	const double T = C.CurrentTime();
	Src = C.CreateBufferSource(); Src->Buffer = Clips[Clip];
	Noise = C.CreateBufferSource(); Noise->Buffer = NoiseBuf; Noise->bLoop = true;
	Het = C.CreateOscillator(); Het->Frequency.SetValue(S47NumbersStation::HeterodyneHz(0, S47NumbersStation::SpanKHz));
	// the receiver's own filters: a high-pass for the set's small speaker, the band noise's bandpass, the bandwidth dial's low-pass
	Hp = C.CreateBiquadFilter(); Hp->SetType(TEXT("highpass")); Hp->Frequency.SetValue(300); Hp->Q.SetValue(.7);
	Bp = C.CreateBiquadFilter(); Bp->SetType(TEXT("bandpass")); Bp->Frequency.SetValue(1500); Bp->Q.SetValue(.5);
	Lp = C.CreateBiquadFilter(); Lp->SetType(TEXT("lowpass")); Lp->Frequency.SetValue(2000); Lp->Q.SetValue(.65);
	VoiceGain = C.CreateGain(); HetGain = C.CreateGain(); NoiseGain = C.CreateGain(); Out = C.CreateGain();
	VoiceGain->Gain.SetValue(0); HetGain->Gain.SetValue(0); NoiseGain->Gain.SetValue(0); Out->Gain.SetValue(S47NumbersStation::Level);
	Src->Connect(Hp); Hp->Connect(VoiceGain); VoiceGain->Connect(Lp);
	Het->Connect(HetGain); HetGain->Connect(Lp);
	Noise->Connect(Bp); Bp->Connect(NoiseGain); NoiseGain->Connect(Lp);
	Lp->Connect(Out); Out->Connect(A->SfxBus);
	Src->Start(T); Het->Start(T); Noise->Start(T);
}

void FS47NumbersStation::Release(US47Audio* A, double Fade)
{
	if (Src.IsValid() && A && A->Ctx.IsValid())
	{
		FS47AudioContext::FBatch Batch(*A->Ctx);
		const double T = A->Ctx->CurrentTime();
		Out->Gain.CancelAndHoldAtTime(T); Out->Gain.LinearRampToValueAtTime(0, T + Fade);
		Src->Stop(T + Fade + .05); Noise->Stop(T + Fade + .05); Het->Stop(T + Fade + .05);
	}
	Src.Reset(); Noise.Reset(); Het.Reset(); VoiceGain.Reset(); HetGain.Reset(); NoiseGain.Reset(); Out.Reset(); Hp.Reset(); Bp.Reset(); Lp.Reset();
	Break = -1; NearNow = NearFor = AwayFor = 0; bHeard = false;
}

void FS47NumbersStation::Off(US47Audio* A) { Release(A, .05); }
FS47NumbersStation::~FS47NumbersStation() { if (Src.IsValid()) Release(Owner.Get(), .05); }

uint32 FS47NumbersStation::Frame(US47Audio* A, const FIn& In, double Dt)
{
	using namespace S47NumbersStation;
	if (!On()) { if (Break >= 0 || Src.IsValid()) Off(A); return 0; } // 0: exactly as before (a running break let go)
	if (!A || !A->Ctx.IsValid() || !A->SfxBus.IsValid()) { if (Break >= 0 || Src.IsValid()) Release(A, .05); return 0; }
	const double Step = FMath::IsFinite(Dt) ? FMath::Clamp(Dt, 0., .25) : 0.;
	if (In.bListen && In.bOnCard) bTunedOnce = true;
	if (In.Night != PlanNight || In.Seed != PlanSeed)
	{
		if (Break >= 0) Release(A, .3);
		PlanNight = In.Night; PlanSeed = In.Seed; Tonight = Plan(In.Seed, In.Night);
		for (bool& B : Done) B = false;
	}
	// a sweep: the dial has moved lately (a leaky sum of its movement, kHz)
	if (In.bListen && FMath::IsFinite(In.DialMhz))
	{
		if (LastDial > 0) Swept = Swept * FMath::Exp(-Step / SweepTau) + FMath::Abs(In.DialMhz - LastDial) * 1000.;
		LastDial = In.DialMhz;
	}
	else { LastDial = -1; Swept = 0; }
	uint32 Ev = 0;
	const double T = A->Ctx->CurrentTime();
	if (Break < 0)
	{
		if (!In.bListen || In.bOnCard || Swept < SweepKHz || In.Night <= 0 || (In.Night == 1 && !bTunedOnce)) return 0;
		for (int32 K = 0; K < Tonight.Breaks && K < MaxBreaks; ++K)
		{
			if (Done[K] || !OnAir(Tonight, K, In.NightHour)) continue;
			const double At = StationMhz(Tonight.U[K], In.CardF, In.NeighbourMhz);
			if (!ClearOfAll(In, At) || Closeness(In.DialMhz, At) < StartNear) continue;
			// the night's recording, read now if it has not been; one not staged gives way to the next (none: nothing plays, nothing fails)
			int32 Clip = -1;
			for (int32 I = 0; I < ClipCount && Clip < 0; ++I) if (LoadClip(A, (Tonight.Clip[K] + I) % ClipCount)) Clip = (Tonight.Clip[K] + I) % ClipCount;
			if (Clip < 0) return 0;
			Break = K; AtMhz = At; bHeard = false; NearFor = AwayFor = 0;
			Start(A, Clip);
			EndAt = T + Clips[Clip]->Duration();
			Ev |= EvStart;
			UE_LOG(LogTemp, Display, TEXT("S47: numbers station: night %d break %d on the air at %.3f MHz (%s), the dial at %.3f"), In.Night, K, At, ClipName(Clip), In.DialMhz);
			break;
		}
		if (Break < 0) return Ev;
	}
	const bool bClear = ClearOfAll(In, AtMhz);
	NearNow = In.bListen && !In.bOnCard && bClear ? Closeness(In.DialMhz, AtMhz) : 0.;
	NearFor = NearNow >= HeardNear ? NearFor + Step : 0.;
	if (!bHeard && NearFor >= HeardS) { bHeard = true; Ev |= EvHeard; }
	AwayFor = In.bListen ? 0. : AwayFor + Step;
	if (T >= EndAt || AwayFor >= LeaveS)
	{
		UE_LOG(LogTemp, Display, TEXT("S47: numbers station: break %d off the air (%s)"), Break, T >= EndAt ? TEXT("the recording ran out") : TEXT("the receiver left"));
		Done[Break] = true; Release(A, .4);
		return Ev | EvEnd;
	}
	const double Fade = Qsb(T, PlanSeed ^ uint32(Break * 977 + 13)), Duck = In.bDuck ? DuckK : 1., Away = 1. - NearNow;
	const double Bw = FMath::IsFinite(In.Bandwidth) ? FMath::Clamp(In.Bandwidth / 100., 0., 1.) : .8;
	FS47AudioContext::FBatch Batch(*A->Ctx);
	VoiceGain->Gain.SetTargetAtTime(FMath::Pow(NearNow, .7) * Fade, T, .08);
	HetGain->Gain.SetTargetAtTime(NearNow > 0 ? .07 * (.25 + .75 * Away) * FMath::Sqrt(NearNow) : 0., T, .06);
	Het->Frequency.SetTargetAtTime(HeterodyneHz(In.DialMhz, AtMhz), T, .05);
	NoiseGain->Gain.SetTargetAtTime(.10 * NearNow * (1.15 - Fade), T, .08);
	Lp->Frequency.SetTargetAtTime((650. + 3300. * FMath::Sqrt(Bw)) * (.55 + .45 * NearNow), T, .08); // the monitor's own low-pass, muffled off the carrier
	Out->Gain.SetTargetAtTime(Level * Duck, T, .1);
	return Ev;
}

// ---- the session's side ----

void FS47FreeformSession::StepNumbers(bool bListen, const FS47Profile* Card, double Dt)
{
	// Stepped with the receiver's monitor every frame (bListen false away from the TUNE page: a running break fades and is let go).
	if (!M || !IsValid(M->Audio)) { if (NumbersRx.IsValid()) { NumbersRx->Off(nullptr); NumbersRx.Reset(); } return; }
	if (!S47NumbersStation::On()) { if (NumbersRx.IsValid()) { NumbersRx->Off(M->Audio); NumbersRx.Reset(); } return; } // 0: as before
	if (!bListen && !NumbersRx.IsValid()) return; // nothing heard yet: nothing made
	if (!NumbersRx.IsValid()) NumbersRx = MakeShared<FS47NumbersStation>();
	FS47NumbersStation::FIn In;
	In.bListen = bListen && Card && M->Story && M->Story->Rx.bPowered;
	if (Card && M->Story)
	{
		const FS47Rx& Rx = M->Story->Rx;
		In.bOnCard = Rx.Pass(*Card);
		In.DialMhz = Rx.Frequency; In.Bandwidth = Rx.Bandwidth;
		In.CardF = Card->F; In.NeighbourMhz = S47SignalInstrument::NeighbourMhz(*Card);
		In.XtCount = CrosstalkCarriersAt(*Card, In.XtMhz, FS47NumbersStation::FIn::MaxXt);
	}
	In.Seed = uint32(Seed()); In.Night = NightOf(Clock()); In.NightHour = FS47Happenings::NightHour(Clock());
	In.bDuck = bAudioPlaying || M->Audio->PhonePlaying() || (M->FieldRadio.IsValid() && M->FieldRadio->DaleSpeaking());
	const uint32 Ev = NumbersRx->Frame(M->Audio, In, Dt);
	// heard a moment: one plain station line in the console log (the station's own stamp; never the hive's unscheduled-carrier line)
	if ((Ev & FS47NumbersStation::EvHeard) && M->Story) M->Story->ConsoleLog(S47NumbersStation::LogLine());
}

// ---- self tests ----

bool FS47NumbersStation::SelfTest(TArray<FString>& Lines)
{
	using namespace S47NumbersStation;
	bool Good = true;
	auto Check = [&](bool Ok, const TCHAR* Name) { Good &= Ok; Lines.Add(FString::Printf(TEXT("%s NUMBERS-STATION-20261203: %s"), Ok ? TEXT("PASS") : TEXT("FAIL"), Name)); };
	// the roll: rare, seeded, mostly after dark
	{
		// (night 0 is no night: no breaks, and its empty plan has no windows to keep apart)
		bool Same = true; int32 Nights = 0, Total = 0, Starts = 0, Dark = 0, MostNight = 0, MostFirst = 0, AtZero = 0, Close = 0, SameClip = 0;
		double MinGap = 1e9;
		for (uint32 Seed = 1; Seed <= 400; ++Seed)
			for (int32 Night = 0; Night <= 30; ++Night)
			{
				const FPlan P = Plan(Seed * 7919u, Night), Q = Plan(Seed * 7919u, Night);
				Same &= P.Breaks == Q.Breaks && P.StartH[0] == Q.StartH[0] && P.StartH[1] == Q.StartH[1] && P.U[0] == Q.U[0] && P.Clip[1] == Q.Clip[1];
				if (Night <= 0) { AtZero = FMath::Max(AtZero, P.Breaks); continue; }
				MostNight = FMath::Max(MostNight, P.Breaks);
				if (Night == 1) MostFirst = FMath::Max(MostFirst, P.Breaks);
				MinGap = FMath::Min(MinGap, P.StartH[1] - P.StartH[0]);
				Close += P.StartH[1] < P.StartH[0] + WindowH ? 1 : 0;
				SameClip += P.Clip[0] == P.Clip[1] ? 1 : 0;
				++Nights; Total += P.Breaks;
				for (int32 K = 0; K < P.Breaks; ++K) { ++Starts; Dark += P.StartH[K] >= 19. ? 1 : 0; }
			}
		const double Mean = double(Total) / FMath::Max(1, Nights), DarkShare = double(Dark) / FMath::Max(1, Starts);
		const bool bBounded = MostNight <= MaxBreaks && MostFirst <= 1 && AtZero == 0, bRare = Mean > .5 && Mean < 1.2, bDark = DarkShare >= .75, bApart = Close == 0 && SameClip == 0;
		const FString Why = FString::Printf(TEXT(" [most a night %d, night 1 %d, night 0 %d; mean %.3f a night; %.1f %% after 19:00 of %d; least gap %.2f h, %d windows overlapping, %d same clip; seeded %s]"),
			MostNight, MostFirst, AtZero, Mean, 100. * DarkShare, Starts, MinGap, Close, SameClip, Same ? TEXT("yes") : TEXT("NO"));
		Check(bBounded && Same && bRare && bDark && bApart, *(FString(TEXT("the roll is rare and seeded: at most two a night (one on night 1), the same plan for the same seed and night, under about one a night, mostly after dark, its windows apart")) + Why));
	}
	// never on the card, the neighbour or a CROSSTALK carrier
	{
		bool Placed = true, Silent = true;
		TArray<FS47Profile> Cards = S47Signal::Profiles();
		for (int32 I = 0; I <= 240; ++I) { FS47Profile P = Cards[I % Cards.Num()]; P.F = S47Signal::FMin + (S47Signal::FMax - S47Signal::FMin) * I / 240.; Cards.Add(P); }
		for (const FS47Profile& P : Cards)
		{
			const double Nb = S47SignalInstrument::NeighbourMhz(P);
			for (int32 K = 0; K < 20; ++K)
			{
				const double At = StationMhz(K / 19., P.F, Nb);
				Placed &= At >= S47Signal::FMin + EdgeMhz - 1e-9 && At <= S47Signal::FMax - EdgeMhz + 1e-9 && Clear(At, P.F, Nb, false, 0);
				// the card's whole window and the neighbour stay out of its stretch of the dial
				Silent &= Closeness(P.F, At) == 0 && Closeness(P.F + P.FTol, At) == 0 && Closeness(P.F - P.FTol, At) == 0 && Closeness(Nb, At) == 0;
				Silent &= !Clear(At, P.F, Nb, true, At + .02) && !Clear(At, P.F, Nb, true, At - .039) && Clear(At, P.F, Nb, true, At + .05);
			}
		}
		Silent &= !Clear(1420.0, 1420.1, 1420.5, false, 0) && StationMhz(.5, TNumericLimits<double>::Max(), 0) == 0 && Closeness(1420.0, 0) == 0;
		Check(Placed && Silent, TEXT("never on the card or its window, the neighbour station, or within 40 kHz of a CROSSTALK carrier; always inside the dial's range"));
	}
	{
		bool Shape = Closeness(1420.2, 1420.2) == 1. && Closeness(1420.2 + SpanKHz / 1000., 1420.2) == 0. && Closeness(1420.203, 1420.2) > Closeness(1420.206, 1420.2);
		Shape &= HeterodyneHz(1420.2, 1420.2) < HeterodyneHz(1420.205, 1420.2);
		double Lo = 1, Hi = 0; for (int32 I = 0; I < 2000; ++I) { const double V = Qsb(I * .05, 99u); Lo = FMath::Min(Lo, V); Hi = FMath::Max(Hi, V); }
		Shape &= Lo >= .08 && Hi <= 1. && Hi - Lo > .4;
		Check(Shape, TEXT("it fades in over its stretch of the dial, the beat note falls as the dial closes, the fading swings and stays bounded"));
	}
	{
		const FString L = LogLine().ToLower();
		bool Clean = L.Contains(TEXT("unlisted carrier")) && !L.StartsWith(TEXT("rx unsched"));
		for (const TCHAR* W : { TEXT("dale"), TEXT("grey"), TEXT("jeep"), TEXT("ford"), TEXT("colour"), TEXT("silhouette"), TEXT("alien"), TEXT("ufo"), TEXT("saucer"), TEXT("abduct"), TEXT("cable"), TEXT("thermos") }) Clean &= !L.Contains(W);
		Check(Clean, TEXT("the console line is neutral and is not the hive's unscheduled-carrier line"));
	}
	// (the graph on an unlocked context: GraphSelfTest, run from US47Audio::ReceiverMonitorSelfTest as the search layer's is)
	return Good;
}

bool FS47NumbersStation::GraphSelfTest(US47Audio* A, TArray<FString>& Lines)
{
	using namespace S47NumbersStation;
	bool Good = true;
	auto Check = [&](bool Ok, const TCHAR* Name) { Good &= Ok; Lines.Add(FString::Printf(TEXT("%s NUMBERS-STATION-20261203: %s"), Ok ? TEXT("PASS") : TEXT("FAIL"), Name)); };
	if (!A || !A->Ctx.IsValid() || !A->SfxBus.IsValid()) { Check(false, TEXT("an audio context for the graph checks")); return Good; }
	auto Render = [&A](double Secs)
	{
		const int32 N = FMath::Max(128, FMath::RoundToInt32(Secs * A->Ctx->SampleRate));
		TArray<float> PCM; PCM.SetNumZeroed(N * 2); A->Ctx->Render(PCM.GetData(), N, 2);
		double E = 0; bool bFinite = true; for (float V : PCM) { bFinite &= FMath::IsFinite(V); E += double(V) * V; }
		return bFinite ? FMath::Sqrt(E / N) : -1.;
	};
	// a night with a break, a card and its neighbour
	uint32 Seed = 0; int32 Night = 0; FPlan P;
	for (uint32 S = 1; S < 5000 && Seed == 0; ++S) { const FPlan Q = Plan(S, 4); if (Q.Breaks >= 1) { Seed = S; Night = 4; P = Q; } }
	FIn In; In.Seed = Seed; In.Night = Night; In.NightHour = P.StartH[0] + .1; In.CardF = 1420.0; In.NeighbourMhz = 1420.05; In.Bandwidth = 80; In.bListen = true;
	const double At = StationMhz(P.U[0], In.CardF, In.NeighbourMhz);
	TArray<TSharedPtr<FS47AudioBuffer>> Fake;
	for (int32 K = 0; K < ClipCount; ++K)
	{
		TSharedRef<FS47AudioBuffer> B = A->Ctx->CreateBuffer(1, int32(A->Ctx->SampleRate * 3), A->Ctx->SampleRate);
		float* D = B->GetChannelData(0); for (int32 I = 0; I < B->Length(); ++I) D[I] = float(.3 * FMath::Sin(2. * PI * (420. + 30. * K) * I / A->Ctx->SampleRate));
		Fake.Add(B);
	}
	// sweep the dial from 30 kHz off onto it, a kHz a frame; returns the events seen
	auto Sweep = [&](FS47NumbersStation& S, FIn I, double FromKHz)
	{
		uint32 Ev = 0;
		for (double Off = FromKHz; Off >= 0; Off -= 1.) { I.DialMhz = At - Off / 1000.; Ev |= S.Frame(A, I, 1. / 30.); Render(1. / 30.); }
		return Ev;
	};
	{
		FS47NumbersStation S; S.UseClips(Fake);
		const uint32 Ev = Sweep(S, In, 30.);
		double Rms = 0; uint32 Heard = 0;
		FIn OnIt = In; OnIt.DialMhz = At;
		for (int32 F = 0; F < 60; ++F) { Heard |= S.Frame(A, OnIt, 1. / 30.); Rms = FMath::Max(Rms, Render(1. / 30.)); }
		Check(Seed != 0 && (Ev & FS47NumbersStation::EvStart) && S.Active() && S.Voices() == 1 && (Heard & FS47NumbersStation::EvHeard) && Rms > 1e-3,
			TEXT("swept onto it while on the air: it breaks in, plays finite samples and counts as heard after a moment"));
		FIn Gone = In; Gone.bListen = false; uint32 End = 0;
		for (int32 F = 0; F < int32(30 * (LeaveS + 1)); ++F) { End |= S.Frame(A, Gone, 1. / 30.); Render(1. / 30.); }
		const double After = Render(.2);
		Check((End & FS47NumbersStation::EvEnd) && !S.Active() && S.Voices() == 0 && After >= 0 && After < 1e-5 && S.Used() == 1, TEXT("leaving the receiver ends the break, lets its graph go and counts it for the night"));
		const uint32 Again = Sweep(S, In, 30.);
		Check(!(Again & FS47NumbersStation::EvStart) && !S.Active(), TEXT("a break done is not on the air again that night"));
	}
	{
		// the clip running out ends it on its own
		FS47NumbersStation S; S.UseClips(Fake); Sweep(S, In, 30.);
		uint32 End = 0; for (int32 F = 0; F < 30 * 4 && !(End & FS47NumbersStation::EvEnd); ++F) { End |= S.Frame(A, In, 1. / 30.); Render(1. / 30.); }
		Check((End & FS47NumbersStation::EvEnd) && S.Voices() == 0, TEXT("staying on it plays the recording through, then it is off the air"));
	}
	{
		bool Never = true;
		FIn Card = In; Card.bOnCard = true; FS47NumbersStation S1; S1.UseClips(Fake); Never &= !(Sweep(S1, Card, 30.) & FS47NumbersStation::EvStart) && S1.Voices() == 0;
		FIn Xt = In; Xt.XtCount = 2; Xt.XtMhz[0] = 1419.55; Xt.XtMhz[1] = At + .01; // the second carrier on the air is the near one FS47NumbersStation S2; S2.UseClips(Fake); Never &= !(Sweep(S2, Xt, 30.) & FS47NumbersStation::EvStart) && S2.Voices() == 0;
		FIn Day = In; Day.NightHour = P.StartH[0] - .5; FS47NumbersStation S3; S3.UseClips(Fake); Never &= !(Sweep(S3, Day, 30.) & FS47NumbersStation::EvStart);
		FIn Still = In; Still.DialMhz = At; FS47NumbersStation S4; S4.UseClips(Fake); for (int32 F = 0; F < 30; ++F) Never &= !(S4.Frame(A, Still, 1. / 30.) & FS47NumbersStation::EvStart);
		FS47NumbersStation S5; S5.UseClips({}); Never &= !(Sweep(S5, In, 30.) & FS47NumbersStation::EvStart) && S5.Voices() == 0;
		Check(Never, TEXT("never while the dials pass the card, near a CROSSTALK carrier, off its window, without a sweep, or with no recordings staged"));
	}
	{
		// night 1: not before the player has tuned a card normally
		uint32 S1Seed = 0; FPlan P1;
		for (uint32 S = 1; S < 5000 && S1Seed == 0; ++S) { const FPlan Q = Plan(S, 1); if (Q.Breaks >= 1) { S1Seed = S; P1 = Q; } }
		FIn N1 = In; N1.Seed = S1Seed; N1.Night = 1; N1.NightHour = P1.StartH[0] + .1;
		const double At1 = StationMhz(P1.U[0], N1.CardF, N1.NeighbourMhz);
		FS47NumbersStation S; S.UseClips(Fake);
		uint32 Before = 0; for (double Off = 30; Off >= 0; Off -= 1.) { N1.DialMhz = At1 - Off / 1000.; Before |= S.Frame(A, N1, 1. / 30.); }
		FIn Tuned = N1; Tuned.bOnCard = true; Tuned.DialMhz = N1.CardF; S.Frame(A, Tuned, 1. / 30.);
		uint32 After = 0; for (double Off = 30; Off >= 0; Off -= 1.) { N1.DialMhz = At1 - Off / 1000.; After |= S.Frame(A, N1, 1. / 30.); }
		S.Off(A);
		Check(S1Seed != 0 && !(Before & FS47NumbersStation::EvStart) && (After & FS47NumbersStation::EvStart), TEXT("none on night 1 before a card is tuned; after it, it may come"));
	}
	{
		// the switch 0: nothing at all
		SetOnForTest(0);
		FS47NumbersStation S; // no clips given: a load would be tried by Frame if it ran
		const uint32 Ev = Sweep(S, In, 30.);
		bool Nothing = Ev == 0 && !S.Active() && S.Voices() == 0 && !S.bTried && S.PlanNight == -1 && Render(.1) < 1e-5;
		FS47NumbersStation R; R.UseClips(Fake); SetOnForTest(1); Sweep(R, In, 30.); const bool bWas = R.Active();
		SetOnForTest(0); R.Frame(A, In, 1. / 30.); Render(.2);
		Nothing &= bWas && !R.Active() && R.Voices() == 0 && Render(.1) < 1e-5;
		SetOnForTest(-1);
		Check(Nothing, TEXT("s47.rx.Numbers 0: nothing loaded, planned or played, and a running break is let go"));
	}
	return Good;
}
