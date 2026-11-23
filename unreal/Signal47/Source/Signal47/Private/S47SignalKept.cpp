#include "S47SignalKept.h"
#include "HAL/IConsoleManager.h"
#include "S47SignalBasis.h"
#include "S47SignalInstrument.h"
#include "S47RxLook.h"
#include "S47Script.h"

// SIGNAL-EXT-04: see S47SignalKept.h. A take as the receiver heard it, kept stretch by stretch and read back exactly as it was kept.
namespace S47SignalKeptLocal
{
	TAutoConsoleVariable<int32> CVarKept(TEXT("s47.signal.KeptAsHeard"), 1, TEXT("SIGNAL-EXT-04: every card source's take keeps what the receiver heard of it, stretch by stretch (how clearly, the dials' shaping, the texture's levels), and the reel deck, its trace, needles and spectrogram and the kept marks play and show it so, whatever the dials say later. 1 on, 0 as before."));
	using FBin = S47SignalKept::FBin;
	// The fields as Save writes them and how finely: Get reads exactly what Save writes, so a take sounds the same after a Continue.
	struct FField { float FBin::* Member; double Scale, Lo, Hi; };
	const FField Fields[] = {
		{ &FBin::Seconds, 1000., 0., 60. },
		{ &FBin::Clarity, 1000., 0., 1. },
		{ &FBin::Quality, 1000., 0., 1. },
		{ &FBin::Gain, 10., 0., 100. },
		{ &FBin::Bandwidth, 10., 0., 100. },
		{ &FBin::Pitch, 10., -240., 240. },
		{ &FBin::Level, 1000., 0., 2. },
		{ &FBin::Smear, 1000., 0., 1. },
		{ &FBin::Flood, 1000., 0., 1. },
		{ &FBin::Overload, 1000., 0., 1. },
		{ &FBin::Under, 1000., 0., 1. },
		{ &FBin::Signal, 1000., 0., 1.5 },
		{ &FBin::Noise, 1000., 0., 2. },
	};
	constexpr int32 FieldCount = UE_ARRAY_COUNT(Fields);
	double Fit(double V, const FField& F) { return FMath::Clamp(FMath::IsFinite(V) ? V : 0., F.Lo, F.Hi); }
	float Quant(double V, const FField& F) { return float(FMath::RoundToDouble(Fit(V, F) * F.Scale) / F.Scale); }
	constexpr double MinSeconds = .001; // a stretch with less than a millisecond of the take holds nothing
	constexpr double MaxLength = 120.;
	float Clamp01(float C) { return FMath::IsFinite(C) ? FMath::Clamp(C, 0.f, 1.f) : 0.f; }
	// the tape's one-frame texture shape (the session sets it, MonitorReceiverRecording takes it)
	bool bTape = false;
	double TapeSignal = 1., TapeNoise = 1.;
	// what is wrong in a stretch, by kind: 0 nothing, 1..5 the instrument's faults (EFault), 6 the pattern lost under the noise
	constexpr int32 LostKind = 6;
	int32 KindOf(const FBin& B)
	{
		const int32 F = S47SignalKept::FaultOf(B);
		return F != 0 ? F : B.Clarity < .35f ? LostKind : 0;
	}
	const TCHAR* Phrase(int32 Kind)
	{
		using EF = S47SignalInstrument::EFault;
		switch (Kind)
		{
		case int32(EF::Overload): return TEXT("THE LEVEL CLIPPED");
		case int32(EF::Under): return TEXT("THE LEVEL SANK");
		case int32(EF::Smear): return TEXT("THE BEATS SMEARED");
		case int32(EF::Flood): return TEXT("HISS DROWNED THE BEATS");
		case int32(EF::Detuned): return TEXT("THE BEATS SLID OFF PITCH");
		case LostKind: return TEXT("THE PATTERN WENT UNDER THE NOISE");
		default: return TEXT("");
		}
	}
}

bool S47SignalKept::On() { return S47SignalKeptLocal::CVarKept.GetValueOnAnyThread() != 0; }

void S47SignalKept::FTake::Begin(int32 InSource, double InLength)
{
	Reset();
	if (!S47SignalBasis::Known(InSource) || !FMath::IsFinite(InLength) || InLength <= 0. || InLength > S47SignalKeptLocal::MaxLength) return;
	Source = InSource;
	Length = InLength;
}
bool S47SignalKept::FTake::Begun(int32 InSource, double InLength) const
{
	return S47SignalBasis::Known(Source) && Source == InSource && Length > 0. && FMath::IsFinite(InLength) && FMath::IsNearlyEqual(Length, InLength, 1e-6);
}

void S47SignalKept::FTake::Add(double From, double To, float Clarity, double Quality, double Gain, double Bandwidth, const S47SignalInstrument::FHeard& H)
{
	using namespace S47SignalKeptLocal;
	if (!S47SignalBasis::Known(Source) || !(Length > 0.) || !FMath::IsFinite(From) || !FMath::IsFinite(To)) return;
	From = FMath::Clamp(From, 0., Length);
	To = FMath::Clamp(To, 0., Length);
	if (!(To > From)) return;
	FBin V;
	V.Clarity = Clamp01(Clarity); V.Quality = float(Quality); V.Gain = float(Gain); V.Bandwidth = float(Bandwidth);
	V.Pitch = H.Pitch; V.Level = H.Level; V.Smear = H.Smear; V.Flood = H.Flood; V.Overload = H.Overload; V.Under = H.Under; V.Signal = H.Signal; V.Noise = H.Noise;
	for (int32 F = 1; F < FieldCount; ++F) V.*(Fields[F].Member) = float(Fit(double(V.*(Fields[F].Member)), Fields[F]));
	const double W = Length / Bins;
	const int32 First = FMath::Clamp(int32(FMath::FloorToDouble(From / W)), 0, Bins - 1), Last = FMath::Clamp(int32(FMath::FloorToDouble(To / W)), 0, Bins - 1);
	for (int32 I = First; I <= Last; ++I)
	{
		const double Over = FMath::Min(To, I == Bins - 1 ? Length : double(I + 1) * W) - FMath::Max(From, double(I) * W);
		if (Over <= 0.) continue;
		FBin& R = Raw[I];
		// the running mean of the frames written in this stretch, by how much of it each covers
		const double Share = Over / (double(R.Seconds) + Over);
		for (int32 F = 1; F < FieldCount; ++F)
		{
			float& Was = R.*(Fields[F].Member);
			Was = float(double(Was) + (double(V.*(Fields[F].Member)) - double(Was)) * Share);
		}
		R.Seconds = float(double(R.Seconds) + Over);
	}
}

int32 S47SignalKept::FTake::BinOf(double T) const
{
	if (!S47SignalBasis::Known(Source) || !(Length > 0.) || !FMath::IsFinite(T) || T < 0. || T > Length) return -1;
	return FMath::Clamp(int32(FMath::FloorToDouble(T / (Length / Bins))), 0, Bins - 1);
}
double S47SignalKept::FTake::BinStart(int32 I) const { return Length > 0. ? double(FMath::Clamp(I, 0, Bins)) * (Length / Bins) : 0.; }
bool S47SignalKept::FTake::Get(int32 I, FBin& Out) const
{
	using namespace S47SignalKeptLocal;
	if (I < 0 || I >= Bins || !S47SignalBasis::Known(Source) || !(Length > 0.)) return false;
	for (int32 F = 0; F < FieldCount; ++F) Out.*(Fields[F].Member) = Quant(double(Raw[I].*(Fields[F].Member)), Fields[F]);
	return double(Out.Seconds) >= MinSeconds;
}
bool S47SignalKept::FTake::At(double T, FBin& Out) const { return Get(BinOf(T), Out); }
float S47SignalKept::FTake::ClarityAt(double T, float Fallback) const { FBin B; return At(T, B) ? B.Clarity : S47SignalKeptLocal::Clamp01(Fallback); }
bool S47SignalKept::FTake::Has(int32 I) const
{
	// as Get decides it, from the one field (the displays ask every frame)
	using namespace S47SignalKeptLocal;
	return I >= 0 && I < Bins && S47SignalBasis::Known(Source) && Length > 0. && double(Quant(double(Raw[I].Seconds), Fields[0])) >= MinSeconds;
}
int32 S47SignalKept::FTake::KeptCount() const { int32 N = 0; for (int32 I = 0; I < Bins; ++I) N += Has(I) ? 1 : 0; return N; }
bool S47SignalKept::FTake::Kept() const { for (int32 I = 0; I < Bins; ++I) if (Has(I)) return true; return false; }
float S47SignalKept::FTake::Mean(float Fallback) const
{
	double Sum = 0., Seconds = 0.;
	FBin B;
	for (int32 I = 0; I < Bins; ++I) if (Get(I, B)) { Sum += double(B.Clarity) * B.Seconds; Seconds += B.Seconds; }
	return Seconds > 0. ? float(FMath::Clamp(Sum / Seconds, 0., 1.)) : S47SignalKeptLocal::Clamp01(Fallback);
}

S47J::FObj S47SignalKept::FTake::Save() const
{
	using namespace S47SignalKeptLocal;
	if (!Kept()) return nullptr;
	auto O = S47J::New();
	S47J::Set(O, TEXT("v"), 1); S47J::Set(O, TEXT("src"), Source); S47J::Set(O, TEXT("len"), Length);
	TArray<double> Values;
	Values.Reserve(FieldCount * Bins);
	for (int32 I = 0; I < Bins; ++I) for (int32 F = 0; F < FieldCount; ++F) Values.Add(FMath::RoundToDouble(Fit(double(Raw[I].*(Fields[F].Member)), Fields[F]) * Fields[F].Scale));
	S47J::Set(O, TEXT("bins"), Values);
	return O;
}
bool S47SignalKept::FTake::Load(const S47J::FObj& O, int32 JobSource)
{
	using namespace S47SignalKeptLocal;
	Reset();
	if (!O.IsValid() || S47J::Num(O, TEXT("v"), 0.) != 1.) return false;
	const double Src = S47J::Num(O, TEXT("src"), -1.), Len = S47J::Num(O, TEXT("len"), 0.);
	if (Src != double(JobSource) || !S47SignalBasis::Known(JobSource) || !FMath::IsFinite(Len) || Len <= 0. || Len > MaxLength) return false;
	const TArray<double> Values = S47J::Nums(O, TEXT("bins"));
	if (Values.Num() != FieldCount * Bins) return false;
	for (const double V : Values) if (!FMath::IsFinite(V)) return false;
	Begin(JobSource, Len);
	for (int32 I = 0; I < Bins; ++I)
	{
		for (int32 F = 0; F < FieldCount; ++F) Raw[I].*(Fields[F].Member) = Quant(Values[I * FieldCount + F] / Fields[F].Scale, Fields[F]);
		Raw[I].Seconds = FMath::Min(Raw[I].Seconds, Quant(Len / Bins + MinSeconds, Fields[0])); // (never more of the take than the stretch holds)
	}
	if (!Kept()) { Reset(); return false; }
	return true;
}

void S47SignalKept::Heard(const FBin& B, S47SignalInstrument::FHeard& Out)
{
	Out = S47SignalInstrument::FHeard();
	Out.Pitch = B.Pitch; Out.Level = B.Level; Out.Smear = B.Smear; Out.Flood = B.Flood; Out.Overload = B.Overload; Out.Under = B.Under;
	Out.Signal = B.Signal; Out.Noise = B.Noise; Out.Bandwidth = B.Bandwidth;
	Out.Through = (1.f - .65f * B.Smear) * (1.f - .5f * B.Flood) * (1.f - .45f * B.Overload) * (1.f - .6f * B.Under); // (as the dials gave it)
}
int32 S47SignalKept::FaultOf(const FBin& B)
{
	S47SignalInstrument::FHeard H;
	Heard(B, H);
	return int32(S47SignalInstrument::Fault(H));
}

// ---- listening ----
void S47SignalKept::Sounds(const FTake& K, double From, double To, double Length, float Fallback, TFunctionRef<void(const S47SignalBasis::FSound&)> Out)
{
	using namespace S47SignalKeptLocal;
	if (!S47SignalBasis::Known(K.Source) || !FMath::IsFinite(From) || !FMath::IsFinite(To) || !(To > From)) return;
	const float Plain = Clamp01(Fallback);
	const int32 Src = K.Source;
	// (From, To] cut where the stretches meet: each part's sounds at its own stretch's clarity and dials, or as before
	auto Part = [&](double A, double B, int32 I)
	{
		if (!(B > A)) return;
		FBin Bin;
		if (I >= 0 && K.Get(I, Bin))
		{
			S47SignalInstrument::FHeard H;
			Heard(Bin, H);
			S47SignalBasis::Sounds(Src, A, B, Length, Bin.Clarity, [&](const S47SignalBasis::FSound& S) { S47SignalBasis::FSound X = S; S47SignalInstrument::Shape(X, Src, H); Out(X); });
		}
		else S47SignalBasis::Sounds(Src, A, B, Length, Plain, Out);
	};
	if (!(K.Length > 0.)) { Part(From, To, -1); return; }
	const double W = K.Length / Bins;
	Part(From, FMath::Min(To, 0.), -1);
	for (int32 I = 0; I < Bins; ++I) Part(FMath::Max(From, double(I) * W), FMath::Min(To, I == Bins - 1 ? K.Length : double(I + 1) * W), I);
	Part(FMath::Max(From, K.Length), To, -1);
}
void S47SignalKept::Tick(const FTake& K, double At, float Fallback, TFunctionRef<void(const S47SignalBasis::FSound&)> Out)
{
	S47SignalBasis::Tick(K.Source, K.ClarityAt(At, Fallback), Out);
}
bool S47SignalKept::Texture(const FTake& K, double T, FTexture& Out)
{
	FBin B;
	if (!K.At(T, B)) return false;
	Out.Gain = B.Gain; Out.Bandwidth = B.Bandwidth; Out.Quality = B.Quality; Out.SignalMul = B.Signal; Out.NoiseMul = B.Noise;
	return true;
}
void S47SignalKept::SetTape(double SignalMul, double NoiseMul)
{
	using namespace S47SignalKeptLocal;
	bTape = true;
	TapeSignal = FMath::IsFinite(SignalMul) ? FMath::Clamp(SignalMul, 0., 1.5) : 1.;
	TapeNoise = FMath::IsFinite(NoiseMul) ? FMath::Clamp(NoiseMul, 0., 2.) : 1.;
}
bool S47SignalKept::TakeTape(double& SignalMul, double& NoiseMul)
{
	using namespace S47SignalKeptLocal;
	const bool bWas = bTape;
	SignalMul = bWas ? TapeSignal : 1.; NoiseMul = bWas ? TapeNoise : 1.;
	bTape = false; TapeSignal = TapeNoise = 1.;
	return bWas;
}

// ---- the graph ----
float S47SignalKept::Trace(const FTake& K, double T, double Length, float Fallback)
{
	FBin B;
	if (!K.At(T, B)) return S47SignalBasis::Trace(K.Source, T, Length, S47SignalKeptLocal::Clamp01(Fallback));
	double V = double(S47SignalBasis::Trace(K.Source, T, Length, B.Clarity));
	// louder with more gain, rounded off in too narrow a band, sunk under the floor; clipped: squared off at a ceiling, faint and
	// bright beats alike
	V *= FMath::Clamp(double(B.Level), 0., 1.5) * (1. - .45 * double(B.Smear)) * (1. - .5 * double(B.Under));
	if (B.Overload > 0.f && V > .02)
	{
		const double Ov = double(B.Overload), Ceil = 1. - .5 * Ov;
		V = FMath::Min(Ceil, FMath::Lerp(V, V * (1. + 4. * Ov), Ov));
	}
	return float(FMath::Clamp(V, 0., 1.));
}
float S47SignalKept::NoiseLift(const FTake& K, double T, float Fallback)
{
	FBin B;
	if (!K.At(T, B)) return S47SignalBasis::NoiseLift(Fallback);
	return S47SignalBasis::NoiseLift(B.Clarity) * FMath::Clamp(B.Noise, .5f, 2.f);
}
float S47SignalKept::TickTrace(const FTake& K, double Tick, double D, float Fallback) { return S47SignalBasis::TickTrace(K.Source, D, K.ClarityAt(Tick, Fallback)); }
float S47SignalKept::Level(const FTake& K, double T, float Fallback)
{
	FBin B;
	if (!K.At(T, B)) return S47SignalBasis::Level(K.Source, T, S47SignalKeptLocal::Clamp01(Fallback));
	double L = double(S47SignalBasis::Level(K.Source, T, B.Clarity)) * FMath::Clamp(double(B.Level), 0., 1.5) * (1. - .5 * double(B.Under)) * (1. - .45 * double(B.Smear));
	if (B.Overload > 0.f && L > .02) L = FMath::Lerp(L, FMath::Max(L, .92), double(B.Overload)); // clipped: every beat pins the needle
	return float(FMath::Clamp(L, 0., 1.));
}
float S47SignalKept::Spectro(const FTake& K, double T, double Length, float Pitch, double HalfCol, float Fallback)
{
	FBin B;
	if (!K.At(T, B)) return S47SignalBasis::Spectro(K.Source, T, Length, Pitch, S47SignalKeptLocal::Clamp01(Fallback), HalfCol);
	float V = S47SignalBasis::Spectro(K.Source, T, Length, Pitch, B.Clarity, HalfCol) * (1.f - .35f * B.Under);
	if (B.Overload > .1f) V = FMath::Max(V, .15f + .35f * B.Overload); // clipping: a haze up the whole column
	return FMath::Clamp(V, 0.f, 1.f);
}
float S47SignalKept::TickSpectro(const FTake& K, double Tick, double D, float Pitch, double HalfCol, float Fallback)
{
	return S47SignalBasis::TickSpectro(K.Source, D, Pitch, K.ClarityAt(Tick, Fallback), HalfCol);
}

// ---- words ----
const TCHAR* S47SignalKept::WordAt(const FTake& K, double T)
{
	using EF = S47SignalInstrument::EFault;
	FBin B;
	if (!K.At(T, B)) return nullptr;
	switch (S47SignalKeptLocal::KindOf(B))
	{
	case int32(EF::Overload): return TEXT("CLIPPING");
	case int32(EF::Under): return TEXT("FADING");
	case int32(EF::Smear): return TEXT("SMEARING");
	case int32(EF::Flood): return TEXT("NOISY");
	case int32(EF::Detuned): return TEXT("DETUNED");
	case S47SignalKeptLocal::LostKind: return TEXT("UNDER NOISE");
	default: return nullptr;
	}
}
double S47SignalKept::FirstFault(const FTake& K, double From, double To)
{
	if (!(K.Length > 0.) || !FMath::IsFinite(From) || !FMath::IsFinite(To) || To < From) return -1.;
	FBin B;
	for (int32 I = 0; I < Bins; ++I)
	{
		const double S0 = K.BinStart(I), S1 = K.BinStart(I + 1);
		if (S1 <= From || S0 > To || !K.Get(I, B)) continue;
		if (S47SignalKeptLocal::KindOf(B) != 0) return FMath::Max(From, S0);
	}
	return -1.;
}
FString S47SignalKept::Stretch(const FTake& K, double From, double To)
{
	using namespace S47SignalKeptLocal;
	if (!(K.Length > 0.) || !FMath::IsFinite(From) || !FMath::IsFinite(To) || To < From) return FString();
	// the longest run of one kind of fault among the kept stretches From..To covers, and the clarity there as it was heard
	int32 Kept = 0, RunKind = 0, RunFrom = -1, BestKind = 0, BestFrom = -1, BestTo = -1, Kinds = 0;
	uint32 Seen = 0;
	double Sum = 0., Seconds = 0.;
	FBin B;
	for (int32 I = 0; I <= Bins; ++I)
	{
		const double S0 = K.BinStart(I), S1 = K.BinStart(I + 1);
		const bool bIn = I < Bins && S1 > From && S0 <= To && K.Get(I, B);
		const int32 Kind = bIn ? KindOf(B) : 0;
		if (bIn) { ++Kept; Sum += double(B.Clarity) * B.Seconds; Seconds += B.Seconds; if (Kind != 0 && !(Seen & (1u << uint32(Kind)))) { Seen |= 1u << uint32(Kind); ++Kinds; } }
		if (Kind != RunKind)
		{
			if (RunKind != 0 && (BestKind == 0 || I - RunFrom > BestTo - BestFrom)) { BestKind = RunKind; BestFrom = RunFrom; BestTo = I; }
			RunKind = Kind; RunFrom = I;
		}
	}
	if (Kept == 0) return FString();
	if (BestKind == 0)
	{
		const float C = Seconds > 0. ? float(Sum / Seconds) : 0.f;
		return C >= .75f ? FString(TEXT("CLEAN, ITS OWN PATTERN CLEAR")) : FString(TEXT("CLEAN DIALS, THE PATTERN HALF UNDER THE NOISE"));
	}
	const double A = FMath::Max(From, K.BinStart(BestFrom)), Z = FMath::Min(To, K.BinStart(BestTo));
	FString Said = FString::Printf(TEXT("%s %s TO %s SECONDS"), Phrase(BestKind), *S47Script::TapeSeconds(A), *S47Script::TapeSeconds(FMath::Max(A, Z)));
	if (Kinds > 1) Said += TEXT(", AND OTHER FAULTS ELSEWHERE");
	return Said;
}

bool S47SignalKept::SelfTest(TArray<FString>& Lines)
{
	using namespace S47SignalKeptLocal;
	bool OK = true;
	auto Check = [&](bool B, const TCHAR* What) { OK &= B; Lines.Add(FString(B ? TEXT("PASS ") : TEXT("FAIL ")) + TEXT("signal kept: ") + What); };
	constexpr double Take = 18., Fps = 1. / 60.;
	// a take written frame by frame at 60 frames a second, heard as Each says at T
	auto Write = [&](FTake& K, int32 Source, double Length, TFunctionRef<void(double, float&, S47SignalInstrument::FHeard&)> Each)
	{
		K.Begin(Source, Length);
		for (int32 F = 0; double(F) * Fps < Length - 1e-9; ++F)
		{
			const double T = double(F) * Fps, To = FMath::Min(Length, T + Fps);
			float C = 1.f; S47SignalInstrument::FHeard H;
			Each(.5 * (T + To), C, H);
			K.Add(T, To, C, .95, 55., H.Bandwidth >= 0 ? H.Bandwidth : 40., H);
		}
	};
	struct FOnset { double At; float Hz, Len, Gain; const TCHAR* Wave; };
	auto List = [](TFunctionRef<void(TFunctionRef<void(const S47SignalBasis::FSound&)>)> Ask)
	{
		TArray<FOnset> L;
		Ask([&](const S47SignalBasis::FSound& S) { L.Add({ S.At, S.Hz, S.Len, S.Gain, S.Wave }); });
		return L;
	};
	auto Same = [](const TArray<FOnset>& A, const TArray<FOnset>& B, bool bTimesOnly)
	{
		if (A.Num() != B.Num()) return false;
		for (int32 I = 0; I < A.Num(); ++I)
		{
			if (A[I].At != B[I].At) return false;
			if (!bTimesOnly && (A[I].Hz != B[I].Hz || A[I].Len != B[I].Len || A[I].Gain != B[I].Gain || FCString::Strcmp(A[I].Wave, B[I].Wave) != 0)) return false;
		}
		return true;
	};
	// the take level drifted HIGH 6-9 s (clipping, as the instrument hears it) and LOW 12-13.5 s (sinking); clean elsewhere
	auto Drifted = [](double T, float& C, S47SignalInstrument::FHeard& H)
	{
		H = S47SignalInstrument::FHeard();
		if (T >= 6. && T < 9.) { H.Overload = .7f; H.Bandwidth = 40. + 45. * .7; H.Noise = 1.42f; H.Signal = .79f; C = .62f; }
		else if (T >= 12. && T < 13.5) { H.Under = .6f; H.Signal = .76f; H.Noise = 1.18f; C = .55f; }
	};
	// ---- what was heard is what is kept ----
	{
		bool Kept = true, Steady = true;
		for (int32 S = 0; S < S47SignalBasis::Count; ++S)
		{
			FTake K; Write(K, S, Take, [](double, float& C, S47SignalInstrument::FHeard&) { C = .9f; });
			FBin B;
			Kept &= K.Kept() && K.KeptCount() == Bins && FMath::IsNearlyEqual(K.Mean(0.f), .9f, 1e-3f);
			for (int32 I = 0; I < Bins; ++I) Steady &= K.Get(I, B) && FMath::IsNearlyEqual(double(B.Seconds), Take / Bins, 1e-3) && B.Clarity == .9f && B.Gain == 55.f && B.Quality == .95f && B.Level == 1.f && B.Overload == 0.f;
		}
		FTake None; FBin B;
		Check(Kept && Steady && !None.Kept() && !None.At(3., B) && None.ClarityAt(3., .4f) == .4f && None.Mean(.6f) == .6f,
			TEXT("SIGNAL-EXT-04: a take written frame by frame keeps every stretch as it was heard (clarity, levels, dials); an empty record keeps nothing and reads as before"));
	}
	{
		// a frame across two stretches is shared by how much of each it covers; a stretch is the mean of its frames
		FTake K; K.Begin(1, Take);
		const double W = Take / Bins;
		S47SignalInstrument::FHeard Clean;
		K.Add(W - .25, W + .25, 1.f, 1., 50., 40., Clean);
		K.Add(W + .25, W + .5, .2f, 1., 50., 40., Clean);
		FBin A, Z;
		Check(K.Get(0, A) && K.Get(1, Z) && FMath::IsNearlyEqual(double(A.Seconds), .25, 1e-3) && FMath::IsNearlyEqual(double(Z.Seconds), .5, 1e-3)
			&& A.Clarity == 1.f && FMath::IsNearlyEqual(double(Z.Clarity), .6, 1e-3) && !K.Get(2, A) && K.BinOf(W * .5) == 0 && K.BinOf(-1.) == -1 && K.BinOf(Take + .1) == -1,
			TEXT("SIGNAL-EXT-04: a frame across two stretches is kept in both by how much of each it covers; each stretch the mean of its frames"));
	}
	// ---- the reel plays it so: the same beats at the same times, each stretch as it was heard ----
	{
		bool Times = true, AsHeard = true, Clean = true, Split = true;
		for (int32 S = 0; S < S47SignalBasis::Count; ++S)
		{
			FTake K; Write(K, S, Take, Drifted);
			const TArray<FOnset> Reel = List([&](TFunctionRef<void(const S47SignalBasis::FSound&)> O) { Sounds(K, 0., Take, Take, 1.f, O); });
			// the same beats the basis plays for each stretch at its own clarity
			TArray<FOnset> Basis;
			for (int32 I = 0; I < Bins; ++I)
			{
				FBin B; K.Get(I, B);
				S47SignalBasis::Sounds(S, K.BinStart(I), FMath::Min(Take, K.BinStart(I + 1)), Take, B.Clarity, [&](const S47SignalBasis::FSound& X) { Basis.Add({ X.At, X.Hz, X.Len, X.Gain, X.Wave }); });
			}
			// and not an empty comparison: every beat the basis has in the stretches heard clean (at clarity 1 every beat comes through) is
			// on the reel. Not a fixed count: HI's slow 3.3 s beat has five in the 18 s, and the stretch heard sinking (clarity .55) hides
			// the one at 13.2 s, in the basis and on the reel alike, as poor reception should.
			const double CleanParts[][2] = { { 0., 6. }, { 9., 12. }, { 13.5, Take } }; // (Drifted: clipping 6-9 s, sinking 12-13.5 s)
			int32 CleanBeats = 0;
			for (const auto& R : CleanParts) S47SignalBasis::Sounds(S, R[0], R[1], Take, 1.f, [&](const S47SignalBasis::FSound&) { ++CleanBeats; });
			Times &= CleanBeats > 0 && Reel.Num() >= CleanBeats && Same(Reel, Basis, true);
			for (int32 I = 0; I < FMath::Min(Reel.Num(), Basis.Num()); ++I)
			{
				const FOnset& R = Reel[I];
				if (R.At >= 6.1 && R.At < 8.9) AsHeard &= FCString::Strcmp(R.Wave, TEXT("square")) == 0 && R.Len > Basis[I].Len;
				else if (R.At >= 12.1 && R.At < 13.4) AsHeard &= R.Gain < Basis[I].Gain;
				else if (R.At < 5.9 || (R.At > 9.1 && R.At < 11.9) || R.At > 13.6) Clean &= R.Hz == Basis[I].Hz && R.Len == Basis[I].Len && R.Gain == Basis[I].Gain && FCString::Strcmp(R.Wave, Basis[I].Wave) == 0;
			}
			// asked a frame at a time, as the deck asks it: the same sounds
			TArray<FOnset> Framed;
			for (double T = 0.; T < Take; T += Fps) Sounds(K, T, FMath::Min(Take, T + Fps), Take, 1.f, [&](const S47SignalBasis::FSound& X) { Framed.Add({ X.At, X.Hz, X.Len, X.Gain, X.Wave }); });
			Split &= Same(Reel, Framed, false);
		}
		Check(Times, TEXT("SIGNAL-EXT-04: the reel plays the take's beats where the basis has them, each stretch at the clarity it was heard with: no beat added, dropped or moved"));
		Check(AsHeard && Clean, TEXT("SIGNAL-EXT-04: a stretch heard clipping plays back clipped (squared, drawn out), one heard sinking plays back faint; the clean stretches exactly as the basis has them"));
		Check(Split, TEXT("SIGNAL-EXT-04: the same sounds asked at once or a frame at a time, as the deck asks them"));
	}
	{
		// nothing kept: exactly as before (the take's saved clarity, unshaped)
		bool Before = true;
		for (int32 S = 0; S < S47SignalBasis::Count; ++S) for (const float C : { 0.f, .4f, 1.f })
		{
			FTake K; K.Begin(S, Take);
			FTake Empty;
			const TArray<FOnset> A = List([&](TFunctionRef<void(const S47SignalBasis::FSound&)> O) { Sounds(K, 0., Take, Take, C, O); });
			const TArray<FOnset> E = List([&](TFunctionRef<void(const S47SignalBasis::FSound&)> O) { Sounds(Empty, 0., Take, Take, C, O); });
			const TArray<FOnset> Old = List([&](TFunctionRef<void(const S47SignalBasis::FSound&)> O) { S47SignalBasis::Sounds(S, 0., Take, Take, C, O); });
			Before &= Same(A, Old, false) && (S47SignalBasis::Known(Empty.Source) || E.Num() == 0);
			for (int32 I = 0; I < 360; ++I)
			{
				const double T = I * .05;
				Before &= Trace(K, T, Take, C) == S47SignalBasis::Trace(S, T, Take, C) && Level(K, T, C) == S47SignalBasis::Level(S, T, C) && NoiseLift(K, T, C) == S47SignalBasis::NoiseLift(C)
					&& Spectro(K, T, Take, .3f, .16, C) == S47SignalBasis::Spectro(S, T, Take, .3f, C, .16) && TickTrace(K, 9.3, T - 9.3, C) == S47SignalBasis::TickTrace(S, T - 9.3, C);
			}
			FTexture X; Before &= !Texture(K, 5., X) && WordAt(K, 5.) == nullptr && Stretch(K, 0., Take).IsEmpty() && FirstFault(K, 0., Take) < 0.;
		}
		Check(Before, TEXT("SIGNAL-EXT-04: a take with nothing kept (from before, or the switch off) sounds and draws exactly as before"));
	}
	{
		// a Continue in the middle of a take from an older save: the first half as before, the rest as it was heard
		FTake K; K.Begin(2, Take);
		S47SignalInstrument::FHeard Hot; Hot.Overload = .8f;
		for (double T = 9.; T < Take - 1e-9; T += Fps) K.Add(T, FMath::Min(Take, T + Fps), .5f, .7, 62., 70., Hot);
		Check(K.ClarityAt(4., .9f) == .9f && K.ClarityAt(12., .9f) == .5f && WordAt(K, 4.) == nullptr && FCString::Strcmp(WordAt(K, 12.), TEXT("CLIPPING")) == 0
			&& Trace(K, 4., Take, .9f) == S47SignalBasis::Trace(2, 4., Take, .9f),
			TEXT("SIGNAL-EXT-04: a take kept only from a Continue on plays its first part as before and the rest as it was heard"));
	}
	// ---- later settings, Save and Continue never rewrite it ----
	{
		bool Exact = true;
		for (int32 S = 0; S < S47SignalBasis::Count; ++S)
		{
			FTake K; Write(K, S, Take, Drifted);
			FTake Back;
			const bool bLoaded = Back.Load(S47J::Read(S47J::Write(K.Save())), S);
			FBin A, B;
			Exact &= bLoaded && Back.Source == S && Back.Length == Take && Back.KeptCount() == K.KeptCount() && S47J::Write(Back.Save()) == S47J::Write(K.Save());
			for (int32 I = 0; I < Bins; ++I) Exact &= K.Get(I, A) == Back.Get(I, B) && FMemory::Memcmp(&A, &B, sizeof(FBin)) == 0;
			const TArray<FOnset> Before = List([&](TFunctionRef<void(const S47SignalBasis::FSound&)> O) { Sounds(K, 0., Take, Take, .3f, O); });
			const TArray<FOnset> After = List([&](TFunctionRef<void(const S47SignalBasis::FSound&)> O) { Sounds(Back, 0., Take, Take, .3f, O); });
			Exact &= Same(Before, After, false);
			for (int32 I = 0; I < 180; ++I) { const double T = I * .1; Exact &= Trace(K, T, Take, .3f) == Trace(Back, T, Take, .3f) && Level(K, T, .3f) == Level(Back, T, .3f) && Spectro(K, T, Take, .5f, .16, .3f) == Spectro(Back, T, Take, .5f, .16, .3f); }
			Exact &= Stretch(K, 0., Take) == Stretch(Back, 0., Take);
		}
		Check(Exact, TEXT("SIGNAL-EXT-04: a kept take survives Save and Continue exactly: the same stretches, sounds, trace, needles, spectrogram and words (nothing read from today's dials)"));
	}
	{
		// an old save, a damaged one, another job's: nothing kept, the take plays as before
		FTake K; Write(K, 1, Take, Drifted);
		const S47J::FObj Good = K.Save();
		auto With = [&](TFunctionRef<void(const S47J::FObj&)> Spoil) { const S47J::FObj O = S47J::Clone(Good); Spoil(O); FTake X; return X.Load(O, 1) || X.Kept(); };
		FTake Old;
		const bool bRefused = !Old.Load(nullptr, 1) && !Old.Kept() && !With([](const S47J::FObj& O) { S47J::Set(O, TEXT("v"), 2); })
			&& !With([](const S47J::FObj& O) { S47J::Set(O, TEXT("src"), 3); }) && !With([](const S47J::FObj& O) { S47J::Set(O, TEXT("len"), -4.); })
			&& !With([](const S47J::FObj& O) { S47J::Set(O, TEXT("bins"), TArray<double>{ 1., 2., 3. }); });
		FTake Wild; const S47J::FObj Odd = S47J::Clone(Good); TArray<double> Vals = S47J::Nums(Odd, TEXT("bins")); for (double& V : Vals) V = 1.e9; S47J::Set(Odd, TEXT("bins"), Vals);
		const bool bClamped = Wild.Load(Odd, 1) && Wild.ClarityAt(3., 0.f) == 1.f && Trace(Wild, 3., Take, 1.f) <= 1.f && Level(Wild, 3., 1.f) <= 1.f;
		FTake Other; Write(Other, 0, Take, Drifted);
		Check(bRefused && bClamped && !FTake().Load(Other.Save(), 1) && FTake().Load(Other.Save(), 0),
			TEXT("SIGNAL-EXT-04: an old save (no record), a record of another version, source or shape is not kept (the take as before); wild numbers are held to their ranges"));
	}
	// ---- the graph shows it so ----
	{
		bool Flat = true, Sunk = true, Clean = true, Pinned = true, Haze = true;
		for (int32 S = 0; S < S47SignalBasis::Count; ++S)
		{
			FTake K; Write(K, S, Take, Drifted);
			float Top = 0.f;
			for (int32 I = 0; I < 300; ++I)
			{
				const double T = 6.05 + I * .0095;
				Top = FMath::Max(Top, Trace(K, T, Take, 1.f));
				const float Lv = Level(K, T, 1.f);
				Pinned &= Lv <= .03f || Lv >= .6f;
				Haze &= Spectro(K, T, Take, .9f, .16, 1.f) >= .15f + .35f * .7f - 1e-4f;
			}
			Flat &= Top <= 1.f - .5f * .7f + 1e-4f;
			for (int32 I = 0; I < 140; ++I) { const double T = 12.05 + I * .0095; FBin B; K.At(T, B); Sunk &= Trace(K, T, Take, 1.f) <= S47SignalBasis::Trace(S, T, Take, B.Clarity) + 1e-6f; }
			for (int32 I = 0; I < 50; ++I) { const double T = .1 + I * .1; Clean &= FMath::Abs(Trace(K, T, Take, .2f) - S47SignalBasis::Trace(S, T, Take, 1.f)) < 1e-6f; }
		}
		Check(Flat && Sunk && Clean, TEXT("SIGNAL-EXT-04: the trace draws each stretch as it was heard: clipped tops squared off at a ceiling, a sunk stretch lower, the clean ones as the basis has them"));
		Check(Pinned && Haze, TEXT("SIGNAL-EXT-04: a clipped stretch pins the needles on its beats and hazes the spectrogram's whole column"));
	}
	{
		// an extra tick keeps its time and stays one tick; its colour is as clearly as it was heard there
		FTake K; Write(K, 3, Take, [](double T, float& C, S47SignalInstrument::FHeard&) { C = T < 9. ? 1.f : .2f; });
		int32 Own = 0, Plain = 0; bool One = true;
		Tick(K, 5., 1.f, [&](const S47SignalBasis::FSound& X) { ++Own; One &= X.At < .02; });
		Tick(K, 11.4, 1.f, [&](const S47SignalBasis::FSound& X) { ++Plain; One &= X.At == 0. && X.Hz == 1240.f; });
		Check(Own >= 1 && Plain == 1 && One && TickTrace(K, 11.4, 0., 1.f) == 1.f,
			TEXT("SIGNAL-EXT-04: an extra tick is always there at its own time, in its source's colour where the take was heard clearly, the plain click where it was not"));
	}
	{
		// the texture's frame and the tape's one-frame shape
		FTake K; Write(K, 1, Take, Drifted);
		FTexture X, Y;
		const bool bHot = Texture(K, 7., X) && X.NoiseMul > 1.3 && X.SignalMul < .85 && X.Bandwidth > 60. && X.Gain == 55.;
		const bool bCool = Texture(K, 2., Y) && Y.NoiseMul == 1. && Y.SignalMul == 1. && Y.Bandwidth == 40.;
		double Sm = 0., Nm = 0., Sm2 = 0., Nm2 = 0.;
		double WasS = 0., WasN = 0.; const bool bWas = TakeTape(WasS, WasN);
		SetTape(.7, 1.4);
		const bool bGot = TakeTape(Sm, Nm), bAgain = TakeTape(Sm2, Nm2);
		if (bWas) SetTape(WasS, WasN);
		Check(bHot && bCool && bGot && Sm == .7 && Nm == 1.4 && !bAgain && Sm2 == 1. && Nm2 == 1.,
			TEXT("SIGNAL-EXT-04: the tape's texture follows its own stretches (a clipped one gritty, its filter open, the source thinner); the tape's frame is taken once, the same frame"));
	}
	// ---- the kept marks say what their stretch held as it was heard ----
	{
		FTake K; Write(K, 1, Take, Drifted);
		FTake Clear; Write(Clear, 1, Take, [](double, float& C, S47SignalInstrument::FHeard&) { C = 1.f; });
		FTake Thin; Write(Thin, 2, Take, [](double, float& C, S47SignalInstrument::FHeard&) { C = .55f; });
		FTake Lost; Write(Lost, 3, Take, [](double, float& C, S47SignalInstrument::FHeard&) { C = .1f; });
		const FString Marked = Stretch(K, 5., 10.), Whole = Stretch(K, 0., Take), Low = Stretch(K, 11.5, 14.5);
		bool Said = Marked.StartsWith(TEXT("THE LEVEL CLIPPED 6.0 TO 9.0 SECONDS")) && !Marked.Contains(TEXT("WORSE")) && Whole.Contains(TEXT("THE LEVEL CLIPPED")) && Whole.EndsWith(TEXT(", AND OTHER FAULTS ELSEWHERE"))
			&& Low.StartsWith(TEXT("THE LEVEL SANK 12.0 TO 13.5 SECONDS")) && Stretch(Clear, 9., 13.) == TEXT("CLEAN, ITS OWN PATTERN CLEAR")
			&& Stretch(Thin, 0., Take).Contains(TEXT("HALF UNDER THE NOISE")) && Stretch(Lost, 0., Take).StartsWith(TEXT("THE PATTERN WENT UNDER THE NOISE"))
			&& FMath::IsNearlyEqual(FirstFault(K, 0., Take), 6., 1e-6) && FirstFault(Clear, 0., Take) < 0. && FMath::IsNearlyEqual(FirstFault(K, 7., 10.), 7., 1e-6)
			&& FCString::Strcmp(WordAt(K, 7.), TEXT("CLIPPING")) == 0 && FCString::Strcmp(WordAt(K, 13.), TEXT("FADING")) == 0 && WordAt(K, 3.) == nullptr && FCString::Strcmp(WordAt(Lost, 3.), TEXT("UNDER NOISE")) == 0;
		for (const FString& T : { Marked, Whole, Low, Stretch(Clear, 0., Take), Stretch(Thin, 0., Take), Stretch(Lost, 0., Take) }) Said &= S47RxLook::TextFault(T).IsEmpty() && !S47RxLook::Shows47(T);
		// a stretch that begins at 4.7 s on a longer card: the words never show a 47 (the tape counter's own rule moves it a tenth)
		FTake Edge; Write(Edge, 1, 18.8, [](double T, float& C, S47SignalInstrument::FHeard& H) { C = 1.f; if (T > 4.72 && T < 5.46) H.Overload = .9f; });
		const FString EdgeSaid = Stretch(Edge, 0., 18.8);
		Said &= EdgeSaid.StartsWith(TEXT("THE LEVEL CLIPPED")) && !S47RxLook::Shows47(EdgeSaid) && S47RxLook::TextFault(EdgeSaid).IsEmpty();
		Check(Said, TEXT("SIGNAL-EXT-04: the kept marks say what their stretch held as it was heard (the longest fault and where, or clean), in Freeform's words and never a 47"));
	}
	return OK;
}
