#include "S47SignalBasis.h"
#include "HAL/IConsoleManager.h"
#include "S47RxLook.h"

// SIGNAL-EXT-02: see S47SignalBasis.h. The four sources' rhythms, sounds and deviations, and how the reception hides them.
namespace S47SignalBasisLocal
{
	TAutoConsoleVariable<int32> CVarSharedBasis(TEXT("s47.signal.SharedBasis"), 1, TEXT("SIGNAL-EXT-02: one signal basis for the four card sources: each its own rhythm, beat sound and deviation, heard live, drawn on the trace and the DATA page and kept on tape alike; poor reception hides it. 1 on, 0 as before."));
	uint32 Mix(uint32 V) { V ^= V >> 16; V *= 0x7feb352du; V ^= V >> 15; V *= 0x846ca68bu; return V ^ (V >> 16); }
	double Unit(uint32 V) { return double(Mix(V) & 0xffffffu) / double(0x1000000); } // [0, 1)
	uint32 Key(int32 Source, int32 K, uint32 Salt) { return Mix(uint32(Source) * 0x9e3779b9u ^ Mix(uint32(K) * 0x85ebca6bu ^ Salt)); }
	double Bump(double X) { X = FMath::Abs(X); return X >= 1. ? 0. : .5 + .5 * FMath::Cos(UE_DOUBLE_PI * X); }
	double Tri(double X) { X = FMath::Abs(X); return X >= 1. ? 0. : 1. - X; }
	double Smooth(double X) { X = FMath::Clamp(X, 0., 1.); return X * X * (3. - 2. * X); }
	float Clamp01(float C) { return FMath::IsFinite(C) ? FMath::Clamp(C, 0.f, 1.f) : 0.f; }
	// Rhythm, deviation words; Period, Second, SecondShare; Hz, Len, Gain, Wave; SecondHz, SecondLen; Drift, Wander, Jitter, Breath;
	// Hump, HumpWide; Pitch. The beats stay below 1 kHz and soft (the pulsar's own 820 Hz square at .16 as it always was); the extra
	// ticks (Tick) are 1 kHz and up and always one short click. No source beats in fours or sevens.
	const S47SignalBasis::FIdentity Ids[S47SignalBasis::Count] = {
		// 3C 286, the pointing calibrator: a slow even swell, every beat alike; it never wavers.
		{ TEXT("A SLOW EVEN SWELL, EVERY BEAT ALIKE"), TEXT("EXTRA TICKS: HARD AND BRIGHT"),
		  2.4, 0., 0.f, 300.f, .20f, .045f, TEXT("sine"), 0.f, 0.f, 0.f, 0.f, 0.f, .30f, .55f, .45f, .30f },
		// PSR B1133+16: the old period and pulse, now with its faint second strike just after, bright and faint pulses by turns.
		{ TEXT("A SHARP PULSE WITH A FAINT SECOND STRIKE, BRIGHT AND FAINT BY TURNS"), TEXT("EXTRA TICKS: PLAIN CLICKS BETWEEN THE PULSES"),
		  S47SignalBasis::PulsarPeriod, .030, .5f, 820.f, .012f, .16f, TEXT("square"), 700.f, .010f, 0.f, .4f, 0.f, 0.f, 1.f, .045f, .5f },
		// HI strip 12: long swells as the strip drifts through, the line creeping up in pitch beat by beat.
		{ TEXT("LONG SWELLS THAT CREEP UP IN PITCH"), TEXT("EXTRA TICKS: SOFT, EACH SLIDING UP AT ITS END"),
		  3.3, 0., 0.f, 380.f, .30f, .04f, TEXT("sine"), 0.f, 0.f, 5.f, .15f, 0.f, .40f, .45f, .70f, .55f },
		// Virgo A: beats in pairs, the second one never quite on time.
		{ TEXT("BEATS IN PAIRS, THE SECOND NEVER QUITE ON TIME"), TEXT("EXTRA TICKS: DULL AND LOW, LIKE A KNOCK"),
		  2.7, .42, .65f, 940.f, .08f, .05f, TEXT("triangle"), 940.f, .06f, 0.f, .2f, .06f, .25f, .70f, .12f, .42f },
	};
	const S47SignalBasis::FIdentity Nothing = { TEXT(""), TEXT(""), 1., 0., 0.f, 0.f, 0.f, 0.f, TEXT("sine"), 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, .1f, .5f };
	// The plain old extra tick (S47Freeform.cpp, S47CaptureSound.cpp): 1240 Hz square, 8 ms, .1.
	const S47SignalBasis::FSound PlainTick = { 0., 1240.f, .008f, .1f, TEXT("square") };
	// The pair's second beat against the first. The pulsar's faint second strike fades as its take thins (the pulse itself stays,
	// BeatLevel); the other sources' pairs keep their share.
	float Share(int32 Source, float C) { const float S = S47SignalBasis::Of(Source).SecondShare; return Source == 1 ? S * Clamp01(C) : S; }
	// The beats of the source near T, for the trace, the swell, the level and the spectrogram: K from Kc-1 to Kc+1 about T's own.
	template <typename F> void Near(int32 Source, double T, float C, F&& Each)
	{
		const S47SignalBasis::FIdentity& I = S47SignalBasis::Of(Source);
		if (!S47SignalBasis::Known(Source) || !FMath::IsFinite(T) || T < 0 || T > 1.e7) return;
		const int32 Kc = int32(FMath::RoundToDouble(T / I.Period));
		for (int32 K = FMath::Max(1, Kc - 1); K <= Kc + 1; ++K)
		{
			const float L = S47SignalBasis::BeatLevel(Source, K, C);
			if (L <= 0.f) continue;
			Each(S47SignalBasis::BeatAt(Source, K), L, false);
			if (const float L2 = L * Share(Source, C); I.Second > 0. && L2 > 0.f) Each(S47SignalBasis::SecondAt(Source, K), L2, true);
		}
	}
}

bool S47SignalBasis::On() { return S47SignalBasisLocal::CVarSharedBasis.GetValueOnAnyThread() != 0; }

int32 S47SignalBasis::SourceOfId(const FString& Id)
{
	// asked every frame by the receiver monitor: no copy of the string
	static const TCHAR* const Prefix = TEXT("freeform-source-");
	const int32 At = FCString::Strlen(Prefix);
	if (Id.Len() != At + 1 || !Id.StartsWith(Prefix, ESearchCase::CaseSensitive) || !FChar::IsDigit(Id[At])) return -1;
	const int32 N = Id[At] - TEXT('0');
	return Known(N) ? N : -1;
}

const S47SignalBasis::FIdentity& S47SignalBasis::Of(int32 Source) { return Known(Source) ? S47SignalBasisLocal::Ids[Source] : S47SignalBasisLocal::Nothing; }

float S47SignalBasis::Clarity(double Quality)
{
	if (!FMath::IsFinite(Quality)) return 0.f;
	return float(S47SignalBasisLocal::Smooth((Quality - HiddenBelow) / (ClearFrom - HiddenBelow)));
}
float S47SignalBasis::TakeClarity(int32 SoundVersion, double RecordingQuality) { return SoundVersion < 1 ? 1.f : Clarity(RecordingQuality); }

double S47SignalBasis::BeatAt(int32 Source, int32 K) { return double(FMath::Max(1, K)) * Of(Source).Period; }
double S47SignalBasis::SecondAt(int32 Source, int32 K)
{
	const FIdentity& I = Of(Source);
	if (I.Second <= 0.) return -1.;
	return BeatAt(Source, K) + I.Second + double(I.Jitter) * (2. * S47SignalBasisLocal::Unit(S47SignalBasisLocal::Key(Source, K, 0x51ed27u)) - 1.);
}
float S47SignalBasis::BeatLevel(int32 Source, int32 K, float C)
{
	using namespace S47SignalBasisLocal;
	if (!Known(Source) || K < 1) return 0.f;
	C = Clamp01(C);
	// Under the noise: at full clarity every beat comes through; below it fewer and fewer, the same ones for the same take. The pulsar
	// keeps perfect time (its catalogue period, the PulsarTiming control's reference, S47Observing): on any take that reads, from
	// HiddenBelow (PoorRecordQuality) up, every pulse is there, only fainter and with less of its second strike (Share), so a clean
	// take (CleanRecordQuality .6) never shows holes beside the 8 s control. It breaks up only where the recording does not read (C 0).
	const bool bKeepsTime = Source == 1 && C > 0.f;
	if (!bKeepsTime && C < 1.f && Unit(Key(Source, K, 0x2f1d3a5bu)) >= .15 + .85 * double(C)) return 0.f;
	const double Wander = 1. - double(Of(Source).Wander) * Unit(Key(Source, K, 0x77a1c3e5u));
	return float((.2 + .8 * double(C)) * Wander);
}

void S47SignalBasis::Sounds(int32 Source, double From, double To, double Length, float C, TFunctionRef<void(const FSound&)> Out)
{
	if (!Known(Source) || !FMath::IsFinite(From) || !FMath::IsFinite(To) || !(To > From) || To <= 0.) return;
	const FIdentity& I = Of(Source);
	const float Second = S47SignalBasisLocal::Share(Source, C);
	const double Late = I.Second + I.Jitter;
	const int32 K1 = int32(FMath::Min(FMath::FloorToDouble(To / I.Period), 2.e9));
	const int32 K0 = FMath::Max3(1, int32(FMath::Max(FMath::FloorToDouble((From - Late) / I.Period), -1.)), K1 - 4096);
	for (int32 K = K0; K <= K1; ++K)
	{
		const float L = BeatLevel(Source, K, C);
		if (L <= 0.f) continue;
		// HI's line creeps up over a take; on the open monitor it starts again every eight beats (a new drift through the strip).
		const float Hz = I.Hz + I.Drift * float((K - 1) % 8);
		const double A = BeatAt(Source, K);
		if (A > From && A <= To && (Length <= 0. || A < Length)) Out(FSound{ A, Hz, I.Len, I.Gain * L, I.Wave });
		if (I.Second > 0. && Second > 0.f)
		{
			const double B = SecondAt(Source, K);
			if (B > From && B <= To && (Length <= 0. || B < Length)) Out(FSound{ B, I.SecondHz + I.Drift * float((K - 1) % 8), I.SecondLen, I.Gain * Second * L, I.Wave });
		}
	}
}

void S47SignalBasis::Tick(int32 Source, float C, TFunctionRef<void(const FSound&)> Out)
{
	using namespace S47SignalBasisLocal;
	if (!Known(Source) || Source == 1 || Clamp01(C) < .5f) { Out(PlainTick); return; }
	switch (Source)
	{
	case 0: Out(PlainTick); Out(FSound{ .012, 1660.f, .004f, .05f, TEXT("square") }); break;                 // hard and bright: struck twice at once
	case 2: Out(FSound{ 0., 1150.f, .012f, .09f, TEXT("sine") }); Out(FSound{ .012, 1380.f, .008f, .06f, TEXT("sine") }); break; // soft, sliding up
	default: Out(FSound{ 0., 1040.f, .016f, .12f, TEXT("triangle") }); Out(FSound{ 0., 620.f, .012f, .05f, TEXT("sine") }); break; // dull, low
	}
}

double S47SignalBasis::Swell(int32 Source, double T, float C)
{
	const FIdentity& I = Of(Source);
	C = S47SignalBasisLocal::Clamp01(C);
	if (!Known(Source) || I.Breath <= 0.f || C <= 0.f) return 1.;
	double Env = 0.;
	S47SignalBasisLocal::Near(Source, T, C, [&](double At, float, bool) { Env = FMath::Max(Env, S47SignalBasisLocal::Bump((T - At) / (1.6 * double(I.HumpWide) + .15))); });
	return 1. - double(I.Breath) * double(C) * (1. - Env);
}

float S47SignalBasis::Level(int32 Source, double T, float C)
{
	const FIdentity& I = Of(Source);
	const double Fall = FMath::Max(.3, double(I.HumpWide));
	double V = 0.;
	S47SignalBasisLocal::Near(Source, T, C, [&](double At, float L, bool) { const double Since = T - At; if (Since >= 0. && Since < Fall) V = FMath::Max(V, double(L) * (1. - Since / Fall)); });
	return float(FMath::Clamp(V, 0., 1.));
}

float S47SignalBasis::Trace(int32 Source, double T, double Length, float C)
{
	const FIdentity& I = Of(Source);
	if (!Known(Source)) return 0.f;
	double V = 0.;
	S47SignalBasisLocal::Near(Source, T, C, [&](double At, float L, bool)
	{
		const double X = (T - At) / double(I.HumpWide);
		V += double(I.Hump) * double(L) * (Source == 1 ? S47SignalBasisLocal::Tri(X) : S47SignalBasisLocal::Bump(X));
	});
	// HI: the strip drifting through the arm, a broad rise over the whole take
	if (Source == 2 && Length > 0. && FMath::IsFinite(T)) V += .25 * double(S47SignalBasisLocal::Clamp01(C)) * FMath::Sin(UE_DOUBLE_PI * FMath::Clamp(T / Length, 0., 1.));
	return float(FMath::Clamp(V, 0., 1.));
}

float S47SignalBasis::TickTrace(int32 Source, double D, float C)
{
	using namespace S47SignalBasisLocal;
	if (!FMath::IsFinite(D)) return 0.f;
	const double Plain = Tri(D / .09); // the old tick: 1-|D|/.09
	C = Clamp01(C);
	if (!Known(Source) || Source == 1 || C < .5f) return float(Plain);
	double Own = 0.;
	switch (Source)
	{
	case 0: Own = Tri(D / .045); break;                                                     // hard: narrow and sheer
	case 2: Own = D < 0. ? Tri(D / .04) : (D < .45 ? FMath::Exp(-D / .12) : 0.); break;     // soft: a quick rise, a long tail
	default: Own = (FMath::Abs(D) < .05 ? 1. : Tri((FMath::Abs(D) - .05) / .07)) - .15 * Bump((D - .22) / .1); break; // dull: blunt, a dip after
	}
	const double K = Smooth((double(C) - .5) / .3);
	return float(Plain * (1. - K) + Own * K);
}

float S47SignalBasis::Spectro(int32 Source, double T, double Length, float Pitch, float C, double HalfCol)
{
	using namespace S47SignalBasisLocal;
	C = Clamp01(C);
	const float P = FMath::Clamp(Pitch, 0.f, 1.f);
	const double Grain = .08 + .07 * Unit(uint32(int32(FMath::Clamp(T, 0., 1.e6) * 97.)) * 7919u ^ uint32(P * 53.f) * 104729u ^ uint32(Source + 7) * 31u);
	double V = Grain * (1. + .9 * (1. - double(C)));
	if (!Known(Source) || !FMath::IsFinite(T)) return float(FMath::Clamp(V, 0., 1.));
	const FIdentity& I = Of(Source);
	const double Col = FMath::Max(.02, HalfCol);
	double Env = 0., Line = 0.;
	Near(Source, T, C, [&](double At, float L, bool)
	{
		Env = FMath::Max(Env, double(L) * Bump((T - At) / FMath::Max(1.2 * Col, double(I.HumpWide))));
		if (FMath::Abs(T - At) <= Col) Line = FMath::Max(Line, double(L));
	});
	switch (Source)
	{
	case 0: V += double(C) * FMath::Exp(-FMath::Square((P - .30) / .05)) * (.22 + .6 * Env); break;          // one steady band, brighter on each beat
	case 1: V += .9 * Line; break;                                                                         // thin even vertical lines
	case 2: { const double Mid = Length > 0. ? .55 + .13 * FMath::Clamp(T / Length, 0., 1.) : .6;            // a band creeping up the take
		V += double(C) * FMath::Exp(-FMath::Square((P - Mid) / .04)) * (.25 + .55 * Env); break; }
	default: V += P > .2f && P < .8f ? .75 * Line : 0.; break;                                             // paired stripes over the middle
	}
	return float(FMath::Clamp(V, 0., 1.));
}

float S47SignalBasis::TickSpectro(int32 Source, double D, float Pitch, float C, double HalfCol)
{
	const double Col = FMath::Max(.02, HalfCol);
	if (!FMath::IsFinite(D) || FMath::Abs(D) >= Col) return 0.f;
	C = S47SignalBasisLocal::Clamp01(C);
	if (!Known(Source) || Source == 1 || C < .5f) return .95f; // the old full column
	const float P = FMath::Clamp(Pitch, 0.f, 1.f);
	switch (Source)
	{
	case 0: return P > .6f ? .98f : .7f;                                                                    // bright at the top
	case 2: return FMath::Abs(double(P) - (.3 + .5 * (D + Col) / (2. * Col))) < .09 ? .95f : .35f;           // a dash leaning up
	default: return P < .5f ? .95f : .25f;                                                                  // low
	}
}

float S47SignalBasis::Burst(const FSound& S, double Time)
{
	const double T = Time - S.At;
	if (!(T >= 0.) || T >= double(S.Len)) return 0.f;
	const bool bSquare = FCString::Strcmp(S.Wave, TEXT("square")) == 0;
	const double Fade = bSquare ? .001 : FMath::Min(.02, double(S.Len) * .25);
	const double Edge = FMath::Min3(1., T / Fade, (double(S.Len) - T) / Fade);
	const double Phase = 2. * UE_DOUBLE_PI * double(S.Hz) * T;
	const double W = bSquare ? (FMath::Sin(Phase) >= 0. ? 1. : -1.) : FCString::Strcmp(S.Wave, TEXT("triangle")) == 0 ? 2. / UE_DOUBLE_PI * FMath::Asin(FMath::Sin(Phase)) : FMath::Sin(Phase);
	return float(double(S.Gain) * Edge * W);
}

float S47SignalBasis::Sample(int32 Source, double T, double Length, float C)
{
	if (!Known(Source) || !FMath::IsFinite(T) || T <= 0.) return 0.f;
	float V = 0.f;
	Sounds(Source, T - .35, T, Length, C, [&](const FSound& S) { V += Burst(S, T); });
	return V;
}

FString S47SignalBasis::Words(int32 Source, float C, bool bTicks)
{
	if (!Known(Source)) return FString();
	C = S47SignalBasisLocal::Clamp01(C);
	if (C < .35f) return TEXT("PATTERN: LOST IN THE NOISE. A CLEANER TAKE WOULD SHOW IT.");
	FString Out = FString(TEXT("PATTERN: ")) + Of(Source).Rhythm + (C < .75f ? TEXT(" / HALF UNDER THE NOISE") : TEXT(""));
	if (bTicks && C >= .5f) Out += FString(TEXT(". ")) + Of(Source).OddWords;
	return Out;
}

const TCHAR* S47SignalBasis::State(float C)
{
	C = S47SignalBasisLocal::Clamp01(C);
	return C < .35f ? TEXT("PATTERN LOST IN THE NOISE") : C < .75f ? TEXT("PATTERN HALF UNDER THE NOISE") : TEXT("ITS OWN PATTERN, CLEAR");
}

bool S47SignalBasis::SelfTest(TArray<FString>& Lines)
{
	using namespace S47SignalBasisLocal;
	bool OK = true;
	auto Check = [&](bool B, const TCHAR* What) { OK &= B; Lines.Add(FString(B ? TEXT("PASS ") : TEXT("FAIL ")) + TEXT("signal basis: ") + What); };
	constexpr double Take = 18.;
	// ---- the old numbers hold ----
	bool Period = true;
	for (int32 K = 1; K <= 15; ++K) Period &= FMath::IsNearlyEqual(BeatAt(1, K), K * 1.1879, 1e-12);
	Check(Period && PulsarPeriod == 1.1879 && Of(1).Hz == 820.f && Of(1).Len == .012f && Of(1).Gain == .16f && FCString::Strcmp(Of(1).Wave, TEXT("square")) == 0,
		TEXT("SIGNAL-EXT-02: the pulsar keeps its 1.1879 s period and its 820 Hz pulse, the first one period in"));
	{
		int32 Plain = 0; bool Same = true;
		for (int32 S = -1; S <= Count; ++S) for (const float C : { 0.f, .3f, .49f })
			Tick(S, C, [&](const FSound& X) { ++Plain; Same &= X.At == 0. && X.Hz == 1240.f && X.Len == .008f && X.Gain == .1f && FCString::Strcmp(X.Wave, TEXT("square")) == 0; });
		Tick(1, 1.f, [&](const FSound& X) { ++Plain; Same &= X.Hz == 1240.f && X.Gain == .1f; });
		Check(Same && Plain == 19, TEXT("SIGNAL-EXT-02: under half clarity, on the pulsar and on no source an extra tick is the plain old click"));
	}
	{
		bool Mute = true;
		Sounds(-1, 0, Take, Take, 1.f, [&](const FSound&) { Mute = false; });
		Sounds(Count, 0, Take, Take, 1.f, [&](const FSound&) { Mute = false; });
		Mute &= Trace(-1, 2.4, Take, 1.f) == 0.f && Swell(-1, 1, 1.f) == 1. && Level(-1, 1.19, 1.f) == 0.f && Sample(-1, 1.19, Take, 1.f) == 0.f && Words(-1, 1.f, true).IsEmpty();
		Check(Mute && SourceOfId(TEXT("freeform-source-2")) == 2 && SourceOfId(TEXT("freeform-source-9")) == -1 && SourceOfId(TEXT("3C286")) == -1 && SourceOfId(TEXT("freeform-source-12")) == -1,
			TEXT("SIGNAL-EXT-02: no source, no pattern: the texture ids name the four card sources only"));
	}
	Check(TakeClarity(0, 0.) == 1.f && TakeClarity(2, .1) == 0.f && TakeClarity(2, .95) == 1.f && Clarity(.55) > .3f && Clarity(.55) < .7f && Clarity(-5.) == 0.f && Clarity(5.) == 1.f,
		TEXT("SIGNAL-EXT-02: a legacy take shows its whole pattern; a take that does not read (under .3) hides it, a clean one shows it"));
	// ---- each source its own: listening, the graph, the recording ----
	struct FHeard { int32 N = 0; double Sum = 0, HzSum = 0; };
	FHeard Heard[Count];
	TArray<float> Traces[Count], Takes[Count], Spec[Count];
	for (int32 S = 0; S < Count; ++S)
	{
		Sounds(S, 0., Take, Take, 1.f, [&](const FSound& X) { ++Heard[S].N; Heard[S].Sum += X.At; Heard[S].HzSum += X.Hz; });
		Traces[S].Reserve(1800); Takes[S].Reserve(36000); Spec[S].Reserve(56 * 16);
		for (int32 I = 0; I < 1800; ++I) Traces[S].Add(Trace(S, I * .01, Take, 1.f));
		for (int32 I = 0; I < 36000; ++I) Takes[S].Add(Sample(S, I / 2000., Take, 1.f));
		for (int32 X = 0; X < 56; ++X) for (int32 Y = 0; Y < 16; ++Y) Spec[S].Add(Spectro(S, (X + .5) * Take / 56., Take, (Y + .5f) / 16.f, 1.f, .5 * Take / 56.));
	}
	auto Apart = [](const TArray<float>& A, const TArray<float>& B, double Share)
	{
		double D = 0, E = 0; for (int32 I = 0; I < A.Num(); ++I) { D += FMath::Abs(A[I] - B[I]); E += FMath::Abs(A[I]) + FMath::Abs(B[I]); }
		return E > 0 && D > E * Share;
	};
	bool Ear = true, Graph = true, Tape = true, Paper = true;
	for (int32 A = 0; A < Count; ++A) for (int32 B = A + 1; B < Count; ++B)
	{
		Ear &= Heard[A].N != Heard[B].N || !FMath::IsNearlyEqual(Heard[A].Sum, Heard[B].Sum, .05) || !FMath::IsNearlyEqual(Heard[A].HzSum, Heard[B].HzSum, 1.);
		Graph &= Apart(Traces[A], Traces[B], .3);
		Tape &= Apart(Takes[A], Takes[B], .5);
		Paper &= Apart(Spec[A], Spec[B], .08);
	}
	for (int32 S = 0; S < Count; ++S) Ear &= Heard[S].N >= 4;
	Check(Ear, TEXT("SIGNAL-EXT-02: listening: every two sources beat differently (times, pairs and pitch) over an 18 s take"));
	Check(Graph && Paper, TEXT("SIGNAL-EXT-02: the graph: every two sources draw a different trace and a different spectrogram"));
	Check(Tape, TEXT("SIGNAL-EXT-02: the recording: every two sources render different samples on tape"));
	{
		// the deviation: an extra tick is one tick at its own time, coloured by its source
		bool One = true, Own = true;
		float First[Count] = { 0, 0, 0, 0 };
		for (int32 S = 0; S < Count; ++S)
		{
			double Last = 0; int32 N = 0;
			Tick(S, 1.f, [&](const FSound& X) { ++N; Last = FMath::Max(Last, X.At + X.Len); One &= X.Hz >= 600.f && X.Len <= .02f; if (N == 1) First[S] = X.Hz; });
			One &= N >= 1 && Last <= .025;
		}
		for (int32 A = 0; A < Count; ++A) for (int32 B = A + 1; B < Count; ++B)
		{
			bool Differs = First[A] != First[B];
			for (int32 I = -12; I <= 12 && !Differs; ++I) Differs |= FMath::Abs(TickTrace(A, I * .02, 1.f) - TickTrace(B, I * .02, 1.f)) > .05f;
			for (int32 Y = 0; Y < 16 && !Differs; ++Y) Differs |= TickSpectro(A, 0., (Y + .5f) / 16.f, 1.f, .16) != TickSpectro(B, 0., (Y + .5f) / 16.f, 1.f, .16);
			Own &= Differs;
		}
		Check(One, TEXT("SIGNAL-EXT-02: an extra tick stays one short click (all of it within 25 ms), never two"));
		Check(Own, TEXT("SIGNAL-EXT-02: every source colours its extra ticks its own way, by ear, on the trace and on the spectrogram"));
	}
	// ---- poor reception hides the pattern ----
	{
		// a poor take: just above the line that does not read; the pulsar's is the recording that does not read (above it the pulsar
		// keeps every pulse, checked below)
		const float PoorC[Count] = { .05f, 0.f, .05f, .05f };
		bool Fewer = true, Quiet = true, Flat = true;
		for (int32 S = 0; S < Count; ++S)
		{
			int32 Clear = 0, Poor = 0; float Loud = 0;
			Sounds(S, 0., 120., 120., 1.f, [&](const FSound&) { ++Clear; });
			Sounds(S, 0., 120., 120., PoorC[S], [&](const FSound& X) { ++Poor; Loud = FMath::Max(Loud, X.Gain); });
			Fewer &= Poor * 2 < Clear;
			Quiet &= Loud <= Of(S).Gain * .3f;
			for (int32 I = 0; I < 300; ++I) Flat &= Swell(S, I * .05, 0.f) == 1.;
		}
		bool Breathes = true;
		for (const int32 S : { 0, 2, 3 }) { double Lo = 1, Hi = 0; for (int32 I = 0; I < 600; ++I) { const double W = Swell(S, I * .02, 1.f); Lo = FMath::Min(Lo, W); Hi = FMath::Max(Hi, W); } Breathes &= Hi - Lo > Of(S).Breath * .8; }
		Check(Fewer && Quiet, TEXT("SIGNAL-EXT-02: poor reception: fewer than half the beats come through, and those at under a third of their level"));
		Check(Flat && Breathes, TEXT("SIGNAL-EXT-02: the texture swells on the beats only when they are heard; poor reception leaves it flat"));
		// the pattern as a listener or a reader finds it: how much the take repeats itself one period on, against the receiver's noise
		auto Repeats = [](const TArray<float>& Env, int32 Lag)
		{
			double Mean = 0; for (const float V : Env) Mean += V; Mean /= FMath::Max(1, Env.Num());
			double Num = 0, Den = 0;
			for (int32 I = 0; I < Env.Num(); ++I) { Den += FMath::Square(Env[I] - Mean); if (I + Lag < Env.Num()) Num += (Env[I] - Mean) * (Env[I + Lag] - Mean); }
			return Den > 0 ? Num / Den : 0.;
		};
		bool HiddenEar = true, HiddenTrace = true;
		TArray<float> Env, Line;
		Env.Reserve(1200); Line.Reserve(1200);
		for (int32 S = 0; S < Count; ++S)
		{
			double Seen[2] = { 0, 0 }, Read[2] = { 0, 0 };
			for (int32 Pass = 0; Pass < 2; ++Pass)
			{
				const float C = Pass == 0 ? 1.f : PoorC[S];
				Env.Reset(); Line.Reset();
				for (int32 F = 0; F < 1200; ++F) // 60 s in frames of 50 ms
				{
					double E = 0, Tr = 0;
					for (int32 I = 0; I < 100; ++I)
					{
						const double T = F * .05 + I / 2000.;
						const double Noise = .02 * (2. * Unit(uint32(F * 100 + I) * 2654435761u + uint32(S)) - 1.);
						E += FMath::Square(double(Sample(S, T, 0., C)) + Noise);
					}
					for (int32 I = 0; I < 5; ++I) { const double T = F * .05 + I * .01; Tr = FMath::Max(Tr, double(Trace(S, T, 0., C)) * .23 + .1 * NoiseLift(C) * Unit(uint32(F * 5 + I) * 40503u + uint32(S) * 7u)); }
					Env.Add(float(E)); Line.Add(float(Tr));
				}
				const int32 Lag = int32(FMath::RoundToDouble(Of(S).Period / .05));
				for (int32 L = Lag - 1; L <= Lag + 1; ++L) { Seen[Pass] = FMath::Max(Seen[Pass], Repeats(Env, L)); Read[Pass] = FMath::Max(Read[Pass], Repeats(Line, L)); }
			}
			HiddenEar &= Seen[0] > .45 && Seen[1] < Seen[0] * .5;
			HiddenTrace &= Read[0] > .3 && Read[1] < Read[0] * .5;
			Lines.Add(FString::Printf(TEXT("INFO signal basis: source %d repeats one period on: heard %.2f clear / %.2f poor, on the trace %.2f / %.2f"), S, Seen[0], Seen[1], Read[0], Read[1]));
		}
		Check(HiddenEar, TEXT("SIGNAL-EXT-02: poor reception hides the rhythm by ear and on tape: the take no longer repeats itself one period on"));
		Check(HiddenTrace, TEXT("SIGNAL-EXT-02: poor reception hides the rhythm on the trace: its beats sink into the raised hiss"));
		bool TickPlain = true;
		for (int32 S = 0; S < Count; ++S) for (int32 I = -10; I <= 10; ++I) TickPlain &= TickTrace(S, I * .02, .3f) == float(Tri(I * .02 / .09)) && TickSpectro(S, I * .02, .8f, .3f, .16) == (FMath::Abs(I * .02) < .16 ? .95f : 0.f);
		bool Lost = true;
		for (int32 S = 0; S < Count; ++S) Lost &= Words(S, .1f, true).Contains(TEXT("LOST")) && !Words(S, 1.f, false).Contains(TEXT("LOST")) && Words(S, 1.f, true).Contains(Of(S).OddWords);
		Lost &= FCString::Strcmp(State(.1f), TEXT("PATTERN LOST IN THE NOISE")) == 0 && FCString::Strcmp(State(Clarity(.95)), TEXT("ITS OWN PATTERN, CLEAR")) == 0;
		Check(TickPlain && Lost, TEXT("SIGNAL-EXT-02: poor reception: an extra tick is drawn plain, and the DATA page says the pattern is lost"));
	}
	{
		// the pulsar keeps perfect time: on any take that reads, from just over the poor line through a clean .6 and up, every pulse is
		// at its period, none missing; a thinner take is fainter, and its second strike fainter still. Only a recording that does not
		// read (under PoorRecordQuality) loses pulses.
		constexpr int32 Beats = 200;
		bool None = true, Fainter = true; int32 Broken = 0;
		double WasPulse = 0, WasStrike = 0, WasShare = 0;
		for (const double Q : { .301, .4, .5, .6, .7, .79, .9 })
		{
			const float C = Clarity(Q); double Pulse = 0, Strike = 0; int32 N = 0;
			for (int32 K = 1; K <= Beats; ++K) None &= BeatLevel(1, K, C) > 0.f;
			Sounds(1, 0., Beats * PulsarPeriod + .5, 0., C, [&](const FSound& X)
			{
				if (X.Hz == Of(1).Hz) { ++N; Pulse = FMath::Max(Pulse, double(X.Gain)); }
				else Strike = FMath::Max(Strike, double(X.Gain));
			});
			None &= N == Beats;
			const double Ratio = Pulse > 0 ? Strike / Pulse : 0.;
			Fainter &= Pulse > WasPulse && Strike > WasStrike && Ratio > WasShare;
			WasPulse = Pulse; WasStrike = Strike; WasShare = Ratio;
		}
		for (int32 K = 1; K <= Beats; ++K) Broken += BeatLevel(1, K, 0.f) <= 0.f ? 1 : 0;
		Check(None && Fainter && Broken * 2 > Beats, TEXT("SIGNAL-EXT-02: the pulsar keeps perfect time: on any take that reads (a clean .6 too) every pulse is there, fainter and with less of its second strike as the take thins; only a recording that does not read loses pulses"));
	}
	{
		// the same everywhere: the tape's samples are the sounds the receiver plays, and the trace peaks where they are heard
		bool Agree = true;
		for (int32 S = 0; S < Count; ++S)
			Sounds(S, 0., Take, Take, 1.f, [&](const FSound& X)
			{
				Agree &= Trace(S, X.At, Take, 1.f) > .2f && Level(S, X.At + .001, 1.f) > .2f;
				double Peak = 0; for (int32 I = 0; I < 40; ++I) Peak = FMath::Max(Peak, double(FMath::Abs(Sample(S, X.At + .0013 + I * double(X.Len) / 41.3, Take, 1.f)))); // off any whole cycle
				Agree &= Peak > X.Gain * .5;
			});
		bool Again = true;
		for (int32 S = 0; S < Count; ++S) for (int32 K = 1; K < 40; ++K) for (const float C : { .2f, .6f, 1.f }) Again &= BeatLevel(S, K, C) == BeatLevel(S, K, C) && SecondAt(S, K) == SecondAt(S, K);
		Check(Agree && Again, TEXT("SIGNAL-EXT-02: the three views agree: each beat heard is on the tape and on the trace, the same every time"));
		bool Rule = true;
		for (int32 S = 0; S < Count; ++S) Rule &= S47RxLook::TextFault(Words(S, 1.f, true)).IsEmpty() && S47RxLook::TextFault(Words(S, .5f, true)).IsEmpty() && !S47RxLook::Shows47(Words(S, 1.f, true));
		for (const float C : { 0.f, .5f, 1.f }) Rule &= S47RxLook::TextFault(State(C)).IsEmpty() && S47RxLook::TextFault(FString(TEXT("LAST TAKE / ")) + State(C)).IsEmpty();
		Check(Rule, TEXT("SIGNAL-EXT-02: the DATA page's pattern words keep Freeform's text rule"));
	}
	return OK;
}
