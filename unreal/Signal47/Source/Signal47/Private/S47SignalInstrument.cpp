#include "S47SignalInstrument.h"
#include "HAL/IConsoleManager.h"
#include "CoreGlobals.h"
#include "S47Rx.h"
#include "S47RxLook.h"
#include "S47Observing.h"
#include "S47FreeformJobs.h"

// SIGNAL-EXT-03 and -05: see S47SignalInstrument.h. What each dial and the array do to what is heard, on the shared signal basis, and the
// one record of what the monitor heard that the displays draw from.
namespace S47SignalInstrumentLocal
{
	TAutoConsoleVariable<int32> CVarInstrument(TEXT("s47.signal.Instrument"), 1, TEXT("SIGNAL-EXT-03/05: the receiver's dials and the array heard on the monitor (the beats slide off frequency, smear in too narrow a band, drown in too wide a one, clip on too much gain; the source's own bearing; fringes while the dishes move; heard at TRACKING too). 1 on, 0 as before."));
	double Smooth(double X) { X = FMath::Clamp(X, 0., 1.); return X * X * (3. - 2. * X); }
	double Fin(double V, double D = 0.) { return FMath::IsFinite(V) ? V : D; }
	// the session's frame for the receiver's monitor, taken by US47Audio::MonitorReceiver the same frame
	S47SignalInstrument::FMonitor Frame;
	// SIGNAL-EXT-05: what the monitor heard this frame (the TUNE zoom and the waterfall draw from it)
	S47SignalInstrument::FNow Now;
	// The neighbour's key keeps the old monitor's own hash and slots (S47ReceiverMonitor.cpp): a run of three to seven marks in about
	// half the six-second slots, 470 to 760 Hz, each .09 s or .27 s with .09 s between.
	double KeyHash(double N) { const double V = FMath::Sin(N * 12.9898) * 43758.5453; return V - FMath::FloorToDouble(V); }
	constexpr double KeySlot = 6.;
	template <typename F> void KeyMarks(int64 Slot, F&& Each)
	{
		if (Slot < 0 || KeyHash(double(Slot)) >= .5) return;
		const float Hz = float(470. + 290. * KeyHash(Slot * 1.7));
		const int32 Marks = 3 + int32(5. * KeyHash(Slot * 2.3));
		double At = double(Slot) * KeySlot;
		for (int32 I = 0; I < Marks; ++I)
		{
			const double Len = KeyHash(Slot + I * 3.1) < .4 ? .27 : .09;
			Each(At, Len, Hz);
			At += Len + .09;
		}
	}
}

bool S47SignalInstrument::On() { return S47SignalInstrumentLocal::CVarInstrument.GetValueOnAnyThread() != 0; }

S47SignalInstrument::FHeard S47SignalInstrument::Dials(const FS47Rx& Rx, const FS47Profile& Card, double Drift)
{
	using namespace S47SignalInstrumentLocal;
	FHeard H;
	const double G = Fin(Rx.Gain, 50.), B = FMath::Max(1., Fin(Rx.Bandwidth, 50.)), F = Fin(Rx.Frequency, Card.F);
	const double G0 = Card.Gain[0], G1 = FMath::Max(Card.Gain[0], Card.Gain[1]), B0 = Card.Bw[0], B1 = FMath::Max(Card.Bw[0], Card.Bw[1]);
	// the gain window's half (never under 4 dial steps, so that a half window of a generated card is not a knife edge), the band's
	const double GHalf = FMath::Max(4., (G1 - G0) * .5), BHalf = (B1 - B0) * .5;
	const double GMid = FMath::Max(1., (G0 + G1) * .5), BMid = FMath::Max(1., (B0 + B1) * .5);
	// BANDWIDTH: under the window it cuts the source's own band (the beats smear), over it the band lets the noise round it in
	H.Smear = float(Smooth((B0 - B) / FMath::Max(3., BHalf + 2.)));
	H.Flood = float(Smooth((B - B1) / FMath::Max(6., 1.5 * BHalf + 3.)));
	// GAIN: the front end clips past the window's top (a little at the top itself), sooner with a wide band; under its bottom the
	// source sinks under the receiver's own floor. The take level's drift is heard the same way (HIGH clips, LOW sinks).
	const double Drive = (G - G1) / GHalf + .5 * double(H.Flood);
	const double D = FMath::Clamp(Fin(Drift), -1., 1.);
	H.Overload = float(FMath::Max(Smooth((Drive + .25) / 1.25), .7 * Smooth(D)));
	H.Under = float(FMath::Max(Smooth((G0 - G) / GHalf), .6 * Smooth(-D)));
	H.Level = float(FMath::Pow(FMath::Clamp(G / GMid, .2, 1.6), .8));
	// FREQUENCY: past the card's tolerance the beat note slides, 55 Hz for each tolerance further off (at most 220)
	const double Tol = FMath::Max(Card.FTol, .004), Off = F - Card.F, Past = FMath::Max(0., FMath::Abs(Off) - Card.FTol);
	H.Pitch = float((Off < 0. ? -1. : 1.) * FMath::Min(220., 55. * Past / Tol));
	// what passes: of the pattern, of the source's texture, and the static (the band's own hiss follows its width, narrower quieter)
	H.Through = float((1. - .65 * H.Smear) * (1. - .5 * H.Flood) * (1. - .45 * H.Overload) * (1. - .6 * H.Under));
	H.Signal = float((1. - .55 * H.Smear) * (1. - .3 * H.Overload) * (1. - .4 * H.Under));
	H.Noise = float(FMath::Min(1.7, FMath::Clamp(FMath::Sqrt(B / BMid), .45, 1.6) * (1. + .6 * H.Overload) * (1. + .3 * H.Under)));
	H.Bandwidth = FMath::Min(100., B + 45. * H.Overload);
	return H;
}

double S47SignalInstrument::NeedleDrift(double Needle, double Tolerance, double Range)
{
	if (!FMath::IsFinite(Needle) || !FMath::IsFinite(Tolerance) || !FMath::IsFinite(Range)) return 0.;
	const double Past = FMath::Abs(Needle) - Tolerance;
	if (Past <= 0.) return 0.;
	return FMath::Clamp((Needle < 0. ? -1. : 1.) * Past / FMath::Max(.5, Range - Tolerance), -1., 1.);
}

S47SignalInstrument::EFault S47SignalInstrument::Fault(const FHeard& H)
{
	if (H.Overload >= .35f) return EFault::Overload;
	if (H.Smear >= .35f) return EFault::Smear;
	if (H.Flood >= .35f) return EFault::Flood;
	if (H.Under >= .35f) return EFault::Under;
	if (FMath::Abs(H.Pitch) >= 25.f) return EFault::Detuned;
	return EFault::None;
}

const TCHAR* S47SignalInstrument::Word(EFault F, bool bLocked)
{
	// (as long as the old words or shorter, so that the readout stands as it did: SEARCHING is nine letters)
	switch (F)
	{
	case EFault::Overload: return TEXT("CLIPPING");
	case EFault::Under: return bLocked ? TEXT("FADING") : TEXT("GAIN LOW");
	case EFault::Smear: return bLocked ? nullptr : TEXT("SMEARING");
	case EFault::Flood: return bLocked ? nullptr : TEXT("NOISY");
	default: return nullptr;
	}
}

FString S47SignalInstrument::Toast(EFault F, const FS47Profile& Card)
{
	using S47RxLook::Num;
	switch (F)
	{
	case EFault::Smear: return FString::Printf(TEXT("RECEIVER: the beats smear into each other. BANDWIDTH under the card's %s-%s kHz cuts off the source's own band. Open it up."), *Num(Card.Bw[0]), *Num(Card.Bw[1]));
	case EFault::Flood: return FString::Printf(TEXT("RECEIVER: hiss floods the speaker. BANDWIDTH past the card's %s-%s kHz lets in the noise round the source, and its pattern sinks in it."), *Num(Card.Bw[0]), *Num(Card.Bw[1]));
	case EFault::Overload: return FString::Printf(TEXT("RECEIVER: the front end is clipping. GAIN past the card's %s-%s drives it into crackle, bright and faint beats alike. Back it off."), *Num(Card.Gain[0]), *Num(Card.Gain[1]));
	case EFault::Under: return FString::Printf(TEXT("RECEIVER: the source sinks under the receiver's own hiss. GAIN under the card's %s-%s is too little to lift it."), *Num(Card.Gain[0]), *Num(Card.Gain[1]));
	case EFault::Detuned: return FString::Printf(TEXT("RECEIVER: the beats slide in pitch. The FREQUENCY is off the card's %s MHz; turn it until they sit still."), *Num(Card.F, 3));
	default: return FString();
	}
}

void S47SignalInstrument::Shape(S47SignalBasis::FSound& S, int32 Source, const FHeard& H)
{
	const S47SignalBasis::FIdentity& I = S47SignalBasis::Of(Source);
	const float Sm = FMath::Clamp(H.Smear, 0.f, 1.f), Ov = FMath::Clamp(H.Overload, 0.f, 1.f), Un = FMath::Clamp(H.Under, 0.f, 1.f);
	S.Hz = FMath::Clamp(S.Hz + (FMath::IsFinite(H.Pitch) ? H.Pitch : 0.f), 120.f, 2400.f);
	// a narrow band rounds each beat off and draws it out (the pulsar's faint second strike runs into its pulse)
	if (Sm > 0.f) { S.Len *= 1.f + 2.5f * Sm; S.Gain *= 1.f - .45f * Sm; if (Sm >= .5f) S.Wave = TEXT("sine"); }
	// clipping: every beat as loud as the loudest (bright and faint alike), squared off, held a little longer
	if (Ov > 0.f) { S.Gain = FMath::Lerp(S.Gain, FMath::Max(S.Gain, I.Gain * .9f), Ov); S.Len *= 1.f + .6f * Ov; if (Ov >= .45f) S.Wave = TEXT("square"); }
	S.Gain *= (1.f - .5f * Un) * FMath::Clamp(FMath::IsFinite(H.Level) ? H.Level : 1.f, 0.f, 2.f);
	S.Gain = FMath::Clamp(S.Gain, 0.f, .3f);
}

double S47SignalInstrument::Beam(double AzOff, double ElOff)
{
	if (!FMath::IsFinite(AzOff) || !FMath::IsFinite(ElOff)) return 0.;
	return FMath::Exp(-FMath::Square(AzOff / .35) - FMath::Square(ElOff / .5));
}

double S47SignalInstrument::TrueShare(int32 Count, TFunctionRef<bool(int32, double&, double&)> Dish, double AimAz, double AimEl, double OffDeg)
{
	if (!FMath::IsFinite(OffDeg) || FMath::Abs(OffDeg) < 1e-9 || !FMath::IsFinite(AimAz) || !FMath::IsFinite(AimEl)) return 1.;
	double Aim = 0., Own = 0.; int32 N = 0;
	for (int32 I = 0; I < Count; ++I)
	{
		double Az = 0., El = 0.;
		if (!Dish(I, Az, El)) continue;
		++N;
		Aim += Beam(FMath::FindDeltaAngleDegrees(Az, AimAz), El - AimEl);
		Own += Beam(FMath::FindDeltaAngleDegrees(Az, AimAz + OffDeg), El - AimEl);
	}
	if (N <= 0) return 1.;
	// a floor under both, so that an array far from either (still coming round) hears the source as it always did
	constexpr double Floor = .15;
	return FMath::Clamp((Own / N + Floor) / (Aim / N + Floor), 0., 1. / Floor);
}

void S47SignalInstrument::Track(FMotion& M, double Speed, double Dt)
{
	if (!FMath::IsFinite(Dt) || Dt <= 0.) return;
	if (!FMath::IsFinite(Speed) || Speed < 0.) Speed = 0.;
	M.Speed += (FMath::Min(Speed, 30.) - M.Speed) * (1. - FMath::Exp(-Dt / .25));
	// the fringes run quicker the quicker the dishes go, and slow and stop as they settle
	M.Phase = FMath::Fmod(M.Phase + (.8 + 1.6 * FMath::Min(M.Speed, 3.)) * Dt, 1.);
}
float S47SignalInstrument::Moving(const FMotion& M) { return float(S47SignalInstrumentLocal::Smooth(M.Speed / .5)); }
float S47SignalInstrument::Fringe(const FMotion& M) { return float(1. - .6 * double(Moving(M)) * (.5 + .5 * FMath::Cos(2. * UE_DOUBLE_PI * M.Phase))); }
float S47SignalInstrument::Clear(float BasisClarity, const FHeard& H, const FMotion& M)
{
	const float C = FMath::IsFinite(BasisClarity) ? BasisClarity : 0.f;
	return FMath::Clamp(C * FMath::Clamp(H.Through, 0.f, 1.f) * (1.f - .5f * Moving(M)), 0.f, 1.f);
}

void S47SignalInstrument::SetMonitor(const FMonitor& Shape) { S47SignalInstrumentLocal::Frame = Shape; S47SignalInstrumentLocal::Frame.bSet = true; }
S47SignalInstrument::FMonitor S47SignalInstrument::TakeMonitor() { const FMonitor Out = S47SignalInstrumentLocal::Frame; S47SignalInstrumentLocal::Frame = FMonitor(); return Out; }

// ---- SIGNAL-EXT-05 ----
void S47SignalInstrument::Heard(int32 Source, double Clock, float Clarity, double Audio, double NeighbourMhz)
{
	FNow& N = S47SignalInstrumentLocal::Now;
	N.Source = Source; N.Clock = Clock; N.Clarity = FMath::IsFinite(Clarity) ? FMath::Clamp(Clarity, 0.f, 1.f) : 0.f; N.Audio = Audio; N.NeighbourMhz = NeighbourMhz;
	N.Frame = GFrameCounter; N.bSet = true;
}
void S47SignalInstrument::Unheard() { S47SignalInstrumentLocal::Now = FNow(); }
bool S47SignalInstrument::HeardNow(FNow& Out)
{
	const FNow& N = S47SignalInstrumentLocal::Now;
	if (!N.bSet || N.Frame + 3 < GFrameCounter) return false; // (a few frames: the displays paint after the session's step)
	Out = N;
	return true;
}

float S47SignalInstrument::Kick(int32 Source, double Clock, float C, double Span)
{
	C = FMath::IsFinite(C) ? FMath::Clamp(C, 0.f, 1.f) : 0.f;
	if (!S47SignalBasis::Known(Source) || C <= 0.f || !FMath::IsFinite(Clock) || !FMath::IsFinite(Span)) return 1.f;
	// the beat's own kick (S47SignalBasis::Level: what the deck's needle reads), at its fullest over the Span back (a waterfall row)
	const int32 Steps = Span > 0. ? FMath::Clamp(int32(FMath::CeilToDouble(Span / .02)), 1, 32) : 0;
	double Beat = 0.;
	for (int32 I = 0; I <= Steps; ++I) Beat = FMath::Max(Beat, double(S47SignalBasis::Level(Source, Clock - (Steps > 0 ? Span * I / Steps : 0.), C)));
	const double Full = .2 + .8 * double(C);
	return float(1. - KickDepth * double(C) * (1. - FMath::Min(1., Beat / Full)));
}

double S47SignalInstrument::NeighbourMhz(const FS47Profile& Card)
{
	using namespace S47SignalInstrumentLocal;
	const double Key = FMath::IsFinite(Card.F) ? Card.F * 1000. : 0.;
	// past the widest band the card allows, its tolerance and the take's last rounding of the lock, by 12 to 20 kHz more
	const double Off = FMath::Max(Card.Bw[0], Card.Bw[1]) / 2000. + Card.FTol + .012 + .008 * KeyHash(Key + 7.1);
	double Side = KeyHash(Key) < .5 ? -1. : 1.;
	if (Card.F - Off < S47Signal::FMin + .01) Side = 1.;
	else if (Card.F + Off > S47Signal::FMax - .01) Side = -1.;
	return Card.F + Side * Off;
}

void S47SignalInstrument::NeighbourMarks(double From, double To, TFunctionRef<void(const S47SignalBasis::FSound&)> Out)
{
	using namespace S47SignalInstrumentLocal;
	if (!FMath::IsFinite(From) || !FMath::IsFinite(To) || !(To > From) || To < 0. || To - From > 3600.) return;
	const int64 First = int64(FMath::FloorToDouble(FMath::Max(0., From) / KeySlot)), Last = int64(FMath::FloorToDouble(To / KeySlot));
	for (int64 Slot = First; Slot <= Last; ++Slot)
		KeyMarks(Slot, [&](double At, double Len, float Hz) { if (At > From && At <= To) Out(S47SignalBasis::FSound{ At, Hz, float(Len), .016f, TEXT("sine") }); });
}
float S47SignalInstrument::NeighbourKeyedOver(double From, double To)
{
	using namespace S47SignalInstrumentLocal;
	if (!FMath::IsFinite(From) || !FMath::IsFinite(To) || To < From || To < 0. || To - From > 3600.) return 0.f;
	bool bDown = false;
	const int64 First = int64(FMath::FloorToDouble(FMath::Max(0., From) / KeySlot)), Last = int64(FMath::FloorToDouble(To / KeySlot));
	for (int64 Slot = First; Slot <= Last && !bDown; ++Slot) KeyMarks(Slot, [&](double At, double Len, float) { bDown |= At <= To && At + Len > From; });
	return bDown ? 1.f : 0.f;
}
float S47SignalInstrument::NeighbourKeyed(double T) { return NeighbourKeyedOver(T, T); }

float S47SignalInstrument::NeighbourInBand(const FS47Rx& Rx, double NeighbourAt)
{
	if (!FMath::IsFinite(Rx.Frequency) || !FMath::IsFinite(Rx.Bandwidth) || !FMath::IsFinite(NeighbourAt)) return 0.f;
	// the passband's half (MHz) against how far off the neighbour stands, with a soft edge of 3 kHz
	const double Half = FMath::Max(0., Rx.Bandwidth) / 2000., Off = FMath::Abs(NeighbourAt - Rx.Frequency);
	return float(S47SignalInstrumentLocal::Smooth((Half - Off) / .003 + .5));
}

double S47SignalInstrument::TapeShare(double OffDeg)
{
	if (!FMath::IsFinite(OffDeg) || FMath::Abs(OffDeg) < 1e-9) return 1.;
	// TrueShare's, with every dish where the take was sent
	return (Beam(OffDeg, 0.) + .15) / (1. + .15);
}

int32 S47SignalInstrument::GhostKnocks(const TArray<double>& Ticks, double (&Out)[3])
{
	// the first tick, the one after the widest gap (the next group's first) and the last; no copy (the deck asks every frame)
	int32 FirstAt = INDEX_NONE, LastAt = INDEX_NONE, GapAt = INDEX_NONE;
	double Widest = 0.;
	for (int32 I = 0; I < Ticks.Num(); ++I)
	{
		const double T = Ticks[I];
		if (!FMath::IsFinite(T)) continue;
		if (FirstAt == INDEX_NONE || T < Ticks[FirstAt]) FirstAt = I;
		if (LastAt == INDEX_NONE || T > Ticks[LastAt]) LastAt = I;
		double Before = -1.;
		for (const double U : Ticks) if (FMath::IsFinite(U) && U < T) Before = FMath::Max(Before, U);
		if (Before >= 0. && T - Before > Widest) { Widest = T - Before; GapAt = I; }
	}
	if (FirstAt == INDEX_NONE) return 0;
	int32 N = 0;
	Out[N++] = Ticks[FirstAt];
	if (GapAt != INDEX_NONE && Ticks[GapAt] > Out[0] && Ticks[GapAt] < Ticks[LastAt]) Out[N++] = Ticks[GapAt];
	if (Ticks[LastAt] > Out[N - 1]) Out[N++] = Ticks[LastAt];
	return N;
}

bool S47SignalInstrument::SelfTest(TArray<FString>& Lines)
{
	bool OK = true;
	auto Check = [&](bool B, const TCHAR* What) { OK &= B; Lines.Add(FString(B ? TEXT("PASS ") : TEXT("FAIL ")) + TEXT("signal instrument: ") + What); };
	// every card the session tunes to: the four runs and a few months of generated cards (each with its two legal half windows)
	TArray<FS47Profile> Cards;
	for (const auto& Run : FS47Observing::Runs()) Cards.Add(Run.P);
	for (const int32 Seed : { 0, 1, 2026 }) for (int32 Day = 1; Day <= 12; ++Day) for (const auto& Card : FS47FreeformJobs::Generate(Seed, Day)) Cards.Add(Card.Receiver);
	auto Middle = [](const FS47Profile& P)
	{
		FS47Rx Rx; Rx.bPowered = true; Rx.Frequency = P.F; Rx.Azimuth = (P.Az[0] + P.Az[1]) * .5;
		Rx.Gain = FMath::RoundToDouble((P.Gain[0] + P.Gain[1]) * .5); Rx.Bandwidth = FMath::RoundToDouble((P.Bw[0] + P.Bw[1]) * .5);
		return Rx;
	};
	// ---- the card is the right setting: nothing changes the take's gate, and within the windows nothing is wrong ----
	{
		bool Gate = true, Centre = true, Window = true;
		for (const FS47Profile& P : Cards)
		{
			const FS47Rx Rx = Middle(P);
			const FHeard H = Dials(Rx, P);
			Gate &= Rx.Pass(P);
			Centre &= H.Through == 1.f && H.Smear == 0.f && H.Flood == 0.f && H.Overload == 0.f && H.Under == 0.f && H.Pitch == 0.f && FMath::Abs(H.Noise - 1.f) < .08f
				&& FMath::Abs(H.Level - 1.f) < .06f && Fault(H) == EFault::None;
			for (int32 Gs = 0; Gs <= 8; ++Gs) for (int32 Bs = 0; Bs <= 8; ++Bs) for (const double Fs : { -1., 0., 1. })
			{
				FS47Rx W = Rx; W.Gain = FMath::Lerp(P.Gain[0], P.Gain[1], Gs / 8.); W.Bandwidth = FMath::Lerp(P.Bw[0], P.Bw[1], Bs / 8.); W.Frequency = P.F + Fs * P.FTol;
				const FHeard In = Dials(W, P);
				Window &= In.Smear < 1e-4f && In.Flood < 1e-4f && In.Under < 1e-4f && FMath::Abs(In.Pitch) < .01f && In.Overload <= .11f && In.Through >= .95f && Fault(In) == EFault::None;
			}
		}
		Check(Gate && Centre, TEXT("SIGNAL-EXT-03: every card's own setting still passes, and there the receiver sounds exactly as before"));
		Check(Window, TEXT("SIGNAL-EXT-03: anywhere within a card's windows nothing is wrong by ear (at the gain's very top a first trace of grit)"));
	}
	// ---- BANDWIDTH: narrower is quieter, until it cuts the source; wider drowns it ----
	{
		bool Quieter = true, Cuts = true, Drowns = true;
		for (const auto& Run : FS47Observing::Runs())
		{
			const FS47Profile& P = Run.P;
			FS47Rx Rx = Middle(P);
			float Was = 10.f;
			for (double B = P.Bw[1]; B >= P.Bw[0]; B -= 1.) { Rx.Bandwidth = B; const FHeard H = Dials(Rx, P); Quieter &= H.Noise <= Was && H.Smear < 1e-4f; Was = H.Noise; }
			Rx.Bandwidth = P.Bw[0]; const FHeard Edge = Dials(Rx, P);
			Rx.Bandwidth = FMath::Max(1., P.Bw[0] - ((P.Bw[1] - P.Bw[0]) * .5 + 3.)); const FHeard Cut = Dials(Rx, P);
			Cuts &= Cut.Noise < Edge.Noise && Cut.Smear > .9f && Cut.Through < .4f && Fault(Cut) == EFault::Smear;
			const double Wide = P.Bw[1] + 1.5 * (P.Bw[1] - P.Bw[0]) * .5 + 6.;
			if (Wide > 100.) continue; // (the pulsar's band is the dial's widest already)
			Rx.Bandwidth = P.Bw[1]; const FHeard Top = Dials(Rx, P);
			Rx.Bandwidth = Wide; const FHeard Flooded = Dials(Rx, P);
			Drowns &= Flooded.Flood > .9f && Flooded.Noise > Top.Noise && Flooded.Through <= .51f && Fault(Flooded) == EFault::Flood;
		}
		Check(Quieter && Cuts && Drowns, TEXT("SIGNAL-EXT-03: BANDWIDTH: narrower is quieter hiss down to the card's edge; under it the source's own band is cut and its beats smear; past the top the hiss drowns the pattern. Narrower is not always better"));
	}
	// ---- GAIN: louder, until it clips; too little sinks ----
	{
		bool Louder = true, Clips = true, Sooner = true, Sinks = true;
		for (const auto& Run : FS47Observing::Runs())
		{
			const FS47Profile& P = Run.P;
			FS47Rx Rx = Middle(P);
			float Was = 0.f;
			for (double G = P.Gain[0]; G <= P.Gain[1]; G += 1.) { Rx.Gain = G; const FHeard H = Dials(Rx, P); Louder &= H.Level >= Was && H.Overload <= .11f; Was = H.Level; }
			const double Half = FMath::Max(4., (P.Gain[1] - P.Gain[0]) * .5);
			Rx.Gain = P.Gain[1] + .8 * Half; const FHeard Hot = Dials(Rx, P);
			Clips &= Hot.Overload >= .9f && Hot.Through < .6f && Hot.Level > Was && Hot.Noise > 1.4f && Fault(Hot) == EFault::Overload;
			Rx.Gain = P.Gain[0] - Half; const FHeard Low = Dials(Rx, P);
			Sinks &= Low.Under > .99f && Low.Through < .45f && Fault(Low) == EFault::Under;
			Rx.Gain = P.Gain[1];
			const FHeard Plain = Dials(Rx, P);
			Rx.Bandwidth = FMath::Min(100., P.Bw[1] + 1.5 * (P.Bw[1] - P.Bw[0]) * .5 + 6.);
			if (Rx.Bandwidth > P.Bw[1] + 1.) Sooner &= Dials(Rx, P).Overload > Plain.Overload + .3f;
		}
		Check(Louder && Clips && Sinks, TEXT("SIGNAL-EXT-03: GAIN: louder beats through the card's window; past its top the front end clips (louder, the pattern flattened, the hiss gritty); under its bottom the source sinks. Higher gain is not always better"));
		Check(Sooner, TEXT("SIGNAL-EXT-03: a wide band clips sooner: the same gain at the window's top drives a flooded band into crackle"));
	}
	// ---- FREQUENCY: the beats slide, more the further off, and sit still on the card ----
	{
		bool Slides = true;
		for (const auto& Run : FS47Observing::Runs())
		{
			const FS47Profile& P = Run.P;
			FS47Rx Rx = Middle(P);
			float Was = 0.f;
			for (int32 K = 0; K <= 40; ++K)
			{
				const double Off = K * .1 * P.FTol;
				Rx.Frequency = P.F + Off; const FHeard Up = Dials(Rx, P);
				Rx.Frequency = P.F - Off; const FHeard Down = Dials(Rx, P);
				Slides &= Up.Pitch >= Was - 1e-3f && FMath::IsNearlyEqual(Up.Pitch, -Down.Pitch, 1e-3f) && (Off > P.FTol * 1.001 || FMath::Abs(Up.Pitch) < .01f);
				Was = Up.Pitch;
			}
			Rx.Frequency = P.F + 3. * P.FTol; const FHeard Far = Dials(Rx, P);
			Rx.Frequency = P.F + 2. * P.FTol; const FHeard Near = Dials(Rx, P);
			Slides &= Far.Pitch >= 100.f && Far.Pitch <= 220.f && Fault(Near) == EFault::Detuned && Near.Through == 1.f;
		}
		Check(Slides, TEXT("SIGNAL-EXT-03: FREQUENCY: past the card's tolerance the beats slide in pitch, up for up and down for down, more the further off; within it they sit still"));
	}
	// ---- the take level's drift: HIGH clips, LOW sinks ----
	{
		const FS47Profile& P = FS47Observing::Runs()[1].P;
		const FS47Rx Rx = Middle(P);
		const FHeard High = Dials(Rx, P, 1.), Low = Dials(Rx, P, -1.), Held = Dials(Rx, P, 0.);
		Check(High.Overload >= .69f && Fault(High) == EFault::Overload && Low.Under >= .59f && Fault(Low) == EFault::Under && Fault(Held) == EFault::None
			&& NeedleDrift(1., 2., 6.) == 0. && FMath::IsNearlyEqual(NeedleDrift(4., 2., 6.), .5, 1e-9) && NeedleDrift(9., 2., 6.) == 1. && NeedleDrift(-6., 2., 6.) == -1.,
			TEXT("SIGNAL-EXT-03: the take level heard: drifted HIGH the beats clip, LOW they sink, held CENTRED they are clean"));
	}
	// ---- a beat as the dials shape it: never added, never moved ----
	{
		bool Kept = true, Pitched = true, Flat = true, Drawn = true;
		FHeard Slid; Slid.Pitch = 80.f;
		FHeard Clipped; Clipped.Overload = 1.f;
		FHeard Narrow; Narrow.Smear = 1.f;
		for (int32 S = 0; S < S47SignalBasis::Count; ++S)
		{
			float Lo[2] = { 1.f, 1.f }, Hi[2] = { 0.f, 0.f };
			int32 Plain = 0, Shaped = 0;
			S47SignalBasis::Sounds(S, 0., 60., 60., 1.f, [&](const S47SignalBasis::FSound& X)
			{
				++Plain;
				for (const FHeard* H : { &Slid, &Clipped, &Narrow })
				{
					S47SignalBasis::FSound Y = X; Shape(Y, S, *H); ++Shaped;
					Kept &= Y.At == X.At && Y.Gain > 0.f && Y.Gain <= .3f && Y.Len > 0.f;
					if (H == &Slid) Pitched &= FMath::IsNearlyEqual(Y.Hz, FMath::Clamp(X.Hz + 80.f, 120.f, 2400.f), .01f) && Y.Len == X.Len;
					if (H == &Narrow) Drawn &= Y.Len > X.Len * 3.f && Y.Gain < X.Gain && FCString::Strcmp(Y.Wave, TEXT("sine")) == 0;
					if (H == &Clipped) { Lo[1] = FMath::Min(Lo[1], Y.Gain); Hi[1] = FMath::Max(Hi[1], Y.Gain); Flat &= FCString::Strcmp(Y.Wave, TEXT("square")) == 0; }
				}
				Lo[0] = FMath::Min(Lo[0], X.Gain); Hi[0] = FMath::Max(Hi[0], X.Gain);
			});
			Kept &= Plain >= 10 && Shaped == Plain * 3;
			if (S != 0) Flat &= Hi[1] / FMath::Max(Lo[1], 1e-6f) < 1.15f; // (3C 286 never wavers)
			if (S47SignalBasis::Of(S).Second > 0.) Flat &= Hi[0] / FMath::Max(Lo[0], 1e-6f) > 1.3f; // (a pair: its faint second beat)
		}
		Check(Kept, TEXT("SIGNAL-EXT-03 / EXT-05: the dials shape each beat and never add, drop or move one: the same beats at the same times"));
		Check(Pitched && Drawn && Flat, TEXT("SIGNAL-EXT-03: off frequency the beats slide; in too narrow a band they are drawn out and rounded off; clipped, bright and faint beats come out alike"));
	}
	// ---- the array: the fringes while the dishes move, and the source's own bearing ----
	{
		FMotion Mo; bool Still = true;
		for (int32 I = 0; I < 60; ++I) { Track(Mo, 0., 1. / 60.); Still &= Fringe(Mo) == 1.f && Moving(Mo) == 0.f; }
		float Lo = 1.f, Hi = 0.f;
		for (int32 I = 0; I < 120; ++I) { Track(Mo, 2.2, 1. / 60.); if (I >= 60) { Lo = FMath::Min(Lo, Fringe(Mo)); Hi = FMath::Max(Hi, Fringe(Mo)); } }
		const bool Fringes = Lo < .5f && Hi > .95f && Moving(Mo) > .99f;
		FHeard Clean;
		const float WhileMoving = Clear(1.f, Clean, Mo);
		for (int32 I = 0; I < 90; ++I) Track(Mo, 0., 1. / 60.);
		const bool Settles = Moving(Mo) < .02f && Fringe(Mo) > .98f && Clear(1.f, Clean, Mo) > .98f && WhileMoving < .55f;
		Check(Still && Fringes && Settles, TEXT("SIGNAL-EXT-03: the dishes moving are heard as fringes over the source (and its pattern half lost), slowing and gone as they settle"));
		auto At = [](double Az, double El) { return [Az, El](int32, double& OutAz, double& OutEl) { OutAz = Az; OutEl = El; return true; }; };
		const double Same = TrueShare(27, At(100., 40.), 100., 40., 0.);
		const double Wrong = TrueShare(27, At(100., 40.), 100., 40., .5), East = TrueShare(27, At(100.5, 40.), 100., 40., .5), West = TrueShare(27, At(99.5, 40.), 100., 40., .5);
		const double OffSource = TrueShare(27, At(100.6, 40.), 100.6, 40., -.6), Coming = TrueShare(27, At(130., 40.), 100., 40., .5);
		const double Nobody = TrueShare(27, [](int32, double&, double&) { return false; }, 100., 40., .5);
		Check(Same == 1. && Wrong < .3 && East > 2. && West < .6 && OffSource < .2 && FMath::Abs(Coming - 1.) < .01 && Nobody == 1. && FMath::IsNearlyEqual(Beam(.5, 0.), FMath::Exp(-FMath::Square(.5 / .35)), 1e-12),
			TEXT("SIGNAL-EXT-03: the source's own bearing: on the card's bearing all is as before; a source half a degree east is faint there, strong on the east beam, gone on the west; an off-source control loses it; an array still coming round hears it as it always did"));
	}
	// ---- the words and the monitor's frame ----
	{
		bool Said = true;
		for (const auto& Run : FS47Observing::Runs()) for (const EFault F : { EFault::Smear, EFault::Flood, EFault::Overload, EFault::Under, EFault::Detuned })
		{
			const FString T = Toast(F, Run.P);
			Said &= !T.IsEmpty() && S47RxLook::TextFault(T).IsEmpty() && !S47RxLook::Shows47(T);
		}
		for (const EFault F : { EFault::None, EFault::Smear, EFault::Flood, EFault::Overload, EFault::Under, EFault::Detuned }) for (const bool bLocked : { false, true })
			if (const TCHAR* W = Word(F, bLocked)) Said &= FCString::Strlen(W) <= 9 && S47RxLook::TextFault(FString(W)).IsEmpty();
		Said &= Word(EFault::None, false) == nullptr && Word(EFault::Detuned, false) == nullptr && Word(EFault::Smear, true) == nullptr && Toast(EFault::None, FS47Observing::Runs()[0].P).IsEmpty();
		const FMonitor Before = TakeMonitor();
		FMonitor Distant; Distant.Far = TrackingFar; SetMonitor(Distant);
		const FMonitor Got = TakeMonitor(), Again = TakeMonitor();
		if (Before.bSet) SetMonitor(Before);
		Check(Said && Got.bSet && Got.Far == TrackingFar && !Again.bSet && Again.Far == 1., TEXT("SIGNAL-EXT-03: the receiver's words keep Freeform's text rule and the readout's width; the monitor's frame is taken once, the same frame"));
	}
	// ==== SIGNAL-EXT-05: sound and display agree on the evidence ====
	{
		// one list of events for each source, its beats as the monitor plays them: the displays' kick rises on each of them (in a waterfall
		// row too) and nowhere else, the same every time; where the pattern is hidden they stand still
		bool Lifts = true, OnlyThere = true, Hidden = true, Same = true;
		const float Base = float(1. - KickDepth);
		for (int32 S = 0; S < S47SignalBasis::Count; ++S)
		{
			TArray<double> Onsets;
			S47SignalBasis::Sounds(S, 0., 30., 30., 1.f, [&](const S47SignalBasis::FSound& X) { Onsets.Add(X.At); });
			const double Fall = FMath::Max(.3, double(S47SignalBasis::Of(S).HumpWide));
			for (const double At : Onsets) Lifts &= Kick(S, At + .002, 1.f) > Base + .15f && Kick(S, At + .2, 1.f, .22) > Base + .15f;
			for (int32 I = 0; I < 3000; ++I)
			{
				const double T = I * .01;
				const float K = Kick(S, T, 1.f);
				if (K > Base + .02f) { bool Beat = false; for (const double At : Onsets) Beat |= T >= At - 1e-9 && T - At < Fall + 1e-6; OnlyThere &= Beat; }
				Hidden &= Kick(S, T, 0.f) == 1.f;
				Same &= K == Kick(S, T, 1.f);
			}
			Lifts &= Onsets.Num() >= 8;
		}
		Check(Lifts && OnlyThere && Hidden && Same, TEXT("SIGNAL-EXT-05: the TUNE zoom and the waterfall kick on the beats the monitor plays and nowhere else, the same every time; where the pattern is hidden they stand still"));
	}
	{
		// the neighbour: past every card's window, so never in the band a take is written with; let in by the dial on it (or a band wide
		// enough); inside the zoom's window, so that what is heard is drawn; its key the same marks wherever it is asked
		bool Outside = true, LetIn = true, InZoom = true;
		for (const FS47Profile& P : Cards)
		{
			const double At = NeighbourMhz(P), Side = At > P.F ? 1. : -1., Off = FMath::Abs(At - P.F);
			InZoom &= Off < FMath::Max(.04, P.FTol * 5.) * .95 && Off > FMath::Max(P.Bw[0], P.Bw[1]) / 2000. + P.FTol + .011 && At > S47Signal::FMin && At < S47Signal::FMax;
			FS47Rx Rx = Middle(P);
			for (int32 Fs = 0; Fs <= 40; ++Fs) for (int32 Bs = 0; Bs <= 24; ++Bs)
			{
				Rx.Frequency = P.F + Side * (P.FTol + .012) * Fs / 40.; Rx.Bandwidth = P.Bw[0] + (P.Bw[1] + 2. - P.Bw[0]) * Bs / 24.;
				if (Rx.Pass(P)) Outside &= NeighbourInBand(Rx, At) == 0.f;
			}
			Rx = Middle(P); Rx.Frequency = At; LetIn &= NeighbourInBand(Rx, At) == 1.f;
		}
		struct FMark { double At, Len; };
		TArray<FMark> Marks;
		bool Kept = true;
		NeighbourMarks(-1., 120., [&](const S47SignalBasis::FSound& X)
		{
			Kept &= X.Hz >= 470.f && X.Hz <= 760.f && (X.Len == .27f || X.Len == .09f) && X.Gain == .016f;
			Kept &= FMath::FloorToDouble(X.At / 6.) == FMath::FloorToDouble((X.At + X.Len) / 6.); // a run stays in its slot
			Marks.Add({ X.At, double(X.Len) });
		});
		int32 Split = 0; // the same marks asked a frame at a time
		for (int32 I = 0; I <= 7200; ++I) NeighbourMarks((I - 1) / 60., I / 60., [&](const S47SignalBasis::FSound&) { ++Split; });
		bool Agree = Split == Marks.Num() && Marks.Num() >= 9;
		for (int32 I = 0; I < 12000; ++I)
		{
			const double T = I * .01 + .005;
			bool Down = false, Over = false;
			for (const FMark& K : Marks) { Down |= K.At <= T && T < K.At + K.Len; Over |= K.At <= T && K.At + K.Len > T - .22; }
			Agree &= (NeighbourKeyed(T) == 1.f) == Down && (NeighbourKeyedOver(T - .22, T) == 1.f) == Over;
		}
		Check(Outside && LetIn && InZoom, TEXT("SIGNAL-EXT-05: the neighbour station stands past every card's window, inside the zoom: never in the band a take is written with, let in by the dial on it"));
		Check(Kept && Agree, TEXT("SIGNAL-EXT-05: the neighbour's key is the same marks for the ear and the displays, asked at once or a frame at a time"));
	}
	{
		// the off-source control: pointed off the source, a retained take's own pattern sinks under the noise and its extra ticks stay;
		// pointed at it, the same take shows its pattern clean
		const float Off = S47SignalBasis::Clarity(.95 * TapeShare(-FMath::Abs(.6))), On = S47SignalBasis::Clarity(.95 * TapeShare(0.));
		int32 Ticked = 0; S47SignalBasis::Tick(1, Off, [&](const S47SignalBasis::FSound&) { ++Ticked; });
		Check(TapeShare(0.) == 1. && TapeShare(.5) < .3 && TapeShare(-.6) < .2 && Off == 0.f && On == 1.f && Ticked >= 1,
			TEXT("SIGNAL-EXT-05: an off-source control: the source's own pattern sinks under the noise while the extra ticks stay; on the source the same take shows it clean"));
	}
	{
		// the reel deck's ghost knocks: on the take's own extra ticks, never at a time of their own
		const TArray<double> Std = { 9.30, 9.48, 9.66, 9.84, 11.40, 11.60, 11.80, 12.00, 12.20, 12.40, 12.60 };
		double K3[3] = { 0., 0., 0. }, K0[3] = { 0., 0., 0. }, K1[3] = { 0., 0., 0. }, K2[3] = { 0., 0., 0. }, KM[3] = { 0., 0., 0. };
		const int32 N = GhostKnocks(Std, K3);
		bool Knocks = N == 3 && K3[0] == 9.30 && K3[1] == 11.40 && K3[2] == 12.60 && GhostKnocks(TArray<double>(), K0) == 0;
		Knocks &= GhostKnocks(TArray<double>{ 5. }, K1) == 1 && K1[0] == 5.;
		Knocks &= GhostKnocks(TArray<double>{ 6., 5. }, K2) == 2 && K2[0] == 5. && K2[1] == 6.;
		Knocks &= GhostKnocks(TArray<double>{ 12.6, 9.3, 11.4, 9.48 }, KM) == 3 && KM[0] == 9.3 && KM[1] == 11.4 && KM[2] == 12.6;
		for (int32 I = 0; I < N; ++I) Knocks &= Std.Contains(K3[I]);
		Check(Knocks, TEXT("SIGNAL-EXT-05: the reel deck's ghost knocks fall on the take's own extra ticks (the first, the next group's first, the last), never at a time of their own"));
	}
	{
		// the one record of what the monitor heard: read back as written, gone when unheard (and put back as it was)
		FNow Was; const bool bWas = HeardNow(Was);
		Heard(2, 3.3, .8f, 10., 1420.43);
		FNow Got; const bool bGot = HeardNow(Got);
		Unheard(); FNow Gone; const bool bGone = HeardNow(Gone);
		if (bWas) Heard(Was.Source, Was.Clock, Was.Clarity, Was.Audio, Was.NeighbourMhz);
		Check(bGot && Got.Source == 2 && Got.Clock == 3.3 && Got.Clarity == .8f && Got.Audio == 10. && Got.NeighbourMhz == 1420.43 && !bGone,
			TEXT("SIGNAL-EXT-05: the displays read the monitor's own frame: source, clock, clarity and the neighbour, nothing once it is not heard"));
	}
	return OK;
}
