#include "S47OrbAscent.h"
#include "S47Ambience.h"
#include "S47Audio.h"
#include "S47DuskOrb.h"
#include "S47IndoorAudio.h"
#include "S47SoundExport.h"
#include "S47WebAudio.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47OrbAscent, Log, All);

// ORB-ASCENT-20261124: see the header.
namespace S47OrbAscentLocal
{
	TAutoConsoleVariable<int32> CvAscent(TEXT("s47.orb.AscentSound"), 1, TEXT("ORB-ASCENT-20261124 (Tom 24 Nov): 1 the low lights leave by going straight up, at the end of a visit too (a short accelerating climb, shrinking to a point, where before they only faded), and each climb is heard: a rising whoosh at the light that goes up with it, and a moment after the last is gone a low boom from the sky that rolls off (a dull thump indoors); lights going together share one boom. Sound and the climb only: no danger, attention or taking. 0 exactly as before. Read each time."));
	TAutoConsoleVariable<int32> CvFlash(TEXT("s47.orb.AscentFlash"), 1, TEXT("ORB-FLASH-20261124 (Tom 24 Nov): 1 with the boom of the low lights going up (s47.orb.AscentSound), at the same moment, a short flash high where they vanished, like far sheet lightning: the sky's own lightning flash on the dome and the land (never the stars), about 150 ms and one weaker flicker, at most 0.6 of a storm's strike; indoors only through the windows. Once a boom. 0 no flash. Read each time."));
	TAutoConsoleVariable<int32> CvHum(TEXT("s47.audio.OrbHum"), 1, TEXT("ORB-HUM-20261127 (Tom 27 Nov: «susing fra drone lyd må bedres ... mystisk summing ... gratis ..., nå er det bare støy, og drønnet når den forsvinner må bli litt høyere»): 1 the low lights' own sound is a slow beating hum (Raw/night/orbhum0, Freesound 534846, CC0), near a hanging one in place of the electrical hum (its crackle turned down) and going up with it, rising in pitch, the noise and wind of the whoosh kept as a little air; the boom as it leaves 5 dB louder (its felt sine 3 dB). Without the recording the old whoosh and hum, the louder boom still. 0 exactly as 0.9.228. Read each time."));
	struct FFlashNow { double Start = -1e9, Peak = 0; FVector Dir = FVector(0, 1, 0); } FlashState;
	constexpr double WhiteRms = .577, BrownRms = .19, WindRms = .059, ThunderPeakRms = .143, Nyquist = 24000.;
	double Sat(double I) { return FMath::IsFinite(I) ? FMath::Clamp(I, 0., 1.) : 0.; }
	double Frac(uint32 Seed)
	{
		uint32 H = Seed * 2654435761u ^ 0x9e3779b9u; H ^= H >> 15; H *= 2246822519u; H ^= H >> 13; H *= 3266489917u; H ^= H >> 16;
		return double(H & 0xFFFFFFu) / 16777216.;
	}
	double Interior(const FS47OrbAscent::FGroup& G) { return G.Interior >= 0 ? Sat(G.Interior) : Sat(S47IndoorAudio::Current()); }

	// The boom, now, from the sky: the sine falling, the roll, the slowed thunder; low-passed and turned down by the walls.
	void PlayBoom(US47Audio* A, double Level, double In)
	{
		if (!A || !A->Ctx.IsValid()) return;
		FS47AudioContext::FBatch B(*A->Ctx);
		const double T = A->Ctx->CurrentTime();
		const double Roll = Level * FMath::Lerp(1., FS47OrbAscent::IndoorRoll, In), Sub = Level * FMath::Lerp(1., FS47OrbAscent::IndoorSub, In);
		const double Cut = FMath::Lerp(FS47OrbAscent::OutdoorCut, FS47OrbAscent::IndoorCut, In);
		const TSharedPtr<FS47AudioNode> Out = A->Amb.IsValid() ? TSharedPtr<FS47AudioNode>(A->Amb) : TSharedPtr<FS47AudioNode>(A->SfxBus);
		if (!Out) return;
		const double LoudK = FS47OrbAscent::RollK(), SubNow = FS47OrbAscent::SubK(); // ORB-HUM-20261127: heard louder
		{ // felt: a sine from 58 Hz down to 27, a soft onset (no crack: it is far up)
			auto O = A->Ctx->CreateOscillator(); O->SetType(TEXT("sine"));
			O->Frequency.SetValueAtTime(58, T); O->Frequency.ExponentialRampToValueAtTime(27, T + 1.6);
			auto G = A->Ctx->CreateGain(); G->Gain.SetValueAtTime(0, T); G->Gain.LinearRampToValueAtTime(FS47OrbAscent::BoomSub * Sub * SubNow, T + .06); G->Gain.ExponentialRampToValueAtTime(.001, T + 2.4);
			O->Connect(G); G->Connect(Out); O->Start(T); O->Stop(T + 2.5);
		}
		if (A->NoiseBuffer().IsValid())
		{ // the roll: brown noise, its low-pass closing from Cut to 70 Hz as it goes
			auto N = A->NoiseSrc(true, false); auto Lp = A->Ctx->CreateBiquadFilter(); Lp->SetType(TEXT("lowpass"));
			Lp->Frequency.SetValueAtTime(Cut, T); Lp->Frequency.ExponentialRampToValueAtTime(70, T + 2.6);
			auto G = A->Ctx->CreateGain(); G->Gain.SetValueAtTime(0, T); G->Gain.LinearRampToValueAtTime(FS47OrbAscent::BoomRumble * Roll * LoudK, T + .05); G->Gain.ExponentialRampToValueAtTime(.001, T + 3.);
			N->Connect(Lp); Lp->Connect(G); G->Connect(Out); N->Start(T); N->Stop(T + 3.1);
		}
		if (const TSharedPtr<FS47AudioBuffer> Rec = FS47Ambience::NightClipAt(TEXT("thunder"), 0))
		{ // rolling off: the first thunder recording from its loudest, slowed, low-passed with the rest
			auto S = A->Ctx->CreateBufferSource(); S->Buffer = Rec; S->PlaybackRate.SetValue(.72);
			auto Lp = A->Ctx->CreateBiquadFilter(); Lp->SetType(TEXT("lowpass")); Lp->Frequency.SetValue(Cut * 2.);
			auto G = A->Ctx->CreateGain(); G->Gain.SetValueAtTime(0, T + .1); G->Gain.LinearRampToValueAtTime(FS47OrbAscent::BoomRoll * Roll * LoudK, T + .35); G->Gain.ExponentialRampToValueAtTime(.001, T + 4.2);
			S->Connect(Lp); Lp->Connect(G); G->Connect(Out); S->Start(T + .1, FMath::Min(2.6, FMath::Max(0., Rec->Duration() - 4.))); S->Stop(T + 4.4);
		}
	}
	void Fire(TWeakObjectPtr<US47Audio> Weak, TSharedPtr<FS47OrbAscent::FGroup> G)
	{
		US47Audio* A = Weak.Get();
		if (!A || !A->Ctx.IsValid() || !G || G->bFired) return;
		const double Now = A->Ctx->CurrentTime();
		// one more went up after this was set: wait for it
		if (Now < G->Due - .02) { A->Ctx->SetTimeout(G->Due - Now, [Weak, G] { Fire(Weak, G); }); return; }
		G->bFired = true;
		const double In = Interior(*G), Level = FS47OrbAscent::BoomLevel(G->Dist);
		PlayBoom(A, Level, In);
		// ORB-FLASH-20261124: the flash with the bang, once a boom
		if (FS47OrbAscent::FlashOn() && G->Interior < 0) FS47OrbAscent::StartFlash(G->Top, G->Ear, G->Dist, In, FPlatformTime::Seconds());
		UE_LOG(LogS47OrbAscent, Display, TEXT("S47: orb ascent: %d light%s, %.0f m, %s, whoosh %.2f/%.2f%s (heard %.3f), boom %.2f s after (sub %.2f, roll %.2f, thunder %.2f, x%.2f; heard %.3f, sub %.3f)%s"),
			G->Lights, G->Lights == 1 ? TEXT("") : TEXT("s"), G->Dist, In > .5 ? TEXT("indoors") : TEXT("outdoors"), FS47OrbAscent::WhooshNoise * G->AirK, FS47OrbAscent::WhooshWind * G->AirK, G->bHum ? TEXT(" + hum orbhum0") : TEXT(""), G->Whoosh,
			FS47OrbAscent::BoomDelay(G->Dist, G->Seed), FS47OrbAscent::BoomSub * FS47OrbAscent::SubK(), FS47OrbAscent::BoomRumble * FS47OrbAscent::RollK(), FS47OrbAscent::BoomRoll * FS47OrbAscent::RollK(), Level, FS47OrbAscent::HeardRumble(G->Dist, In), FS47OrbAscent::HeardSub(G->Dist, In),
			FS47Ambience::NightClipAt(TEXT("thunder"), 0).IsValid() ? TEXT("") : TEXT(", no thunder0 recording: the made roll alone"));
	}
}

bool FS47OrbAscent::On() { return S47OrbAscentLocal::CvAscent.GetValueOnGameThread() != 0; }
bool FS47OrbAscent::HumOn() { return S47OrbAscentLocal::CvHum.GetValueOnGameThread() != 0; }
double FS47OrbAscent::HumRate(double U) { return FMath::Pow(HumRate1, FMath::Clamp(FMath::IsFinite(U) ? U : 0., 0., 1.)); }
double FS47OrbAscent::RollK() { return HumOn() ? FMath::Pow(10., BoomLouderDb / 20.) : 1.; }
double FS47OrbAscent::SubK() { return HumOn() ? FMath::Pow(10., SubLouderDb / 20.) : 1.; }
double FS47OrbAscent::Rise(double T, double Pace) { return FS47DuskOrb::FleeRise(FMath::Max(0., FMath::IsFinite(T) ? T : 0.) * (FMath::IsFinite(Pace) ? FMath::Max(0., Pace) : 1.)); }
double FS47OrbAscent::Shown(double T, double Secs) { return Secs > 0 && FMath::IsFinite(T) ? FMath::Clamp(1. - T / Secs, 0., 1.) : 0.; }
double FS47OrbAscent::Envelope(double U)
{
	if (!FMath::IsFinite(U)) return 0;
	return FMath::SmoothStep(0., .3, U) * (1. - FMath::SmoothStep(.65, 1., U));
}
double FS47OrbAscent::BandHz(double U) { return 300. * FMath::Pow(8., FMath::Clamp(FMath::IsFinite(U) ? U : 0., 0., 1.)); }
double FS47OrbAscent::WindRate(double U) { return .7 + 1.1 * FMath::Clamp(FMath::IsFinite(U) ? U : 0., 0., 1.); }
double FS47OrbAscent::SourceRms(double U)
{
	using namespace S47OrbAscentLocal;
	// white noise through a band-pass: its equivalent bandwidth (pi/2 f/Q) of the half band
	// ORB-HUM-20261127: with the hum the two kept at AirK, the hum's own on top
	const double K = HumOn() ? AirK : 1., Hum = HumOn() ? WhooshHum * HumRms : 0.;
	const double Noise = K * WhooshNoise * WhiteRms * FMath::Sqrt(FMath::Min(1., UE_DOUBLE_HALF_PI * BandHz(U) / WhooshQ / Nyquist));
	const double Wind = K * WhooshWind * WindRms;
	return FMath::Sqrt(Noise * Noise + Wind * Wind + Hum * Hum);
}
double FS47OrbAscent::Falloff(double Dist) { return FS47PannerNode::DistanceGain(ES47DistanceModel::Inverse, FMath::Max(0., FMath::IsFinite(Dist) ? Dist : WhooshMax), WhooshRef, WhooshMax, WhooshRoll); }
double FS47OrbAscent::HeardWhoosh(double Ground, double Up, double Secs, double Pace, double Interior)
{
	double Best = 0;
	for (double U = 0; U <= 1.0001; U += .02)
	{
		const double H = Up + Rise(U * Secs, Pace);
		Best = FMath::Max(Best, Envelope(U) * SourceRms(U) * Falloff(FMath::Sqrt(Ground * Ground + H * H)));
	}
	return Best * S47IndoorAudio::GainOf(S47OrbAscentLocal::Sat(Interior));
}
double FS47OrbAscent::Design(uint32 Seed) { return DesignMin + (DesignMax - DesignMin) * S47OrbAscentLocal::Frac(Seed); }
double FS47OrbAscent::Travel(double Dist) { return FMath::Min(TravelCap, FMath::Max(0., FMath::IsFinite(Dist) ? Dist : 1e9) * SecondsPerKm / 1000.); }
double FS47OrbAscent::BoomDelay(double Dist, uint32 Seed) { return Design(Seed) + Travel(Dist); }
double FS47OrbAscent::BoomLevel(double Dist)
{
	const double D = FMath::IsFinite(Dist) ? FMath::Max(1., Dist) : 1e9;
	return FMath::Clamp(FMath::Sqrt(300. / D), .35, 1.);
}
double FS47OrbAscent::HeardRumble(double Dist, double Interior)
{
	using namespace S47OrbAscentLocal;
	// the brown roll at once, the slowed thunder a little after: whichever is the louder at its peak
	return FMath::Max(BrownRms * BoomRumble, ThunderPeakRms * BoomRoll) * RollK() * BoomLevel(Dist) * FMath::Lerp(1., IndoorRoll, Sat(Interior));
}
double FS47OrbAscent::HeardSub(double Dist, double Interior) { return UE_INV_SQRT_2 * BoomSub * SubK() * BoomLevel(Dist) * FMath::Lerp(1., IndoorSub, S47OrbAscentLocal::Sat(Interior)); }
bool FS47OrbAscent::FlashOn() { return S47OrbAscentLocal::CvFlash.GetValueOnGameThread() != 0; }
double FS47OrbAscent::FlashEnvelope(double T)
{
	if (!FMath::IsFinite(T) || T < 0 || T >= FlashEnd) return 0;
	const double Main = T < FlashRise ? T / FlashRise : FMath::Exp(-(T - FlashRise) / FlashFall);
	const double After = FlashAfter * FMath::Exp(-FMath::Square((T - FlashAfterAt) / FlashAfterWidth));
	return FMath::Clamp(FMath::Max(Main, After), 0., 1.);
}
double FS47OrbAscent::FlashPeak(double Dist)
{
	const double D = FMath::IsFinite(Dist) ? FMath::Max(1., Dist) : 1e9;
	return FlashMax * FMath::Clamp(FMath::Sqrt(300. / D), 1. / 3., 1.);
}
double FS47OrbAscent::FlashNow(double PlatformNow, FVector& OutDir)
{
	const S47OrbAscentLocal::FFlashNow& F = S47OrbAscentLocal::FlashState;
	OutDir = F.Dir;
	return F.Peak * FlashEnvelope(PlatformNow - F.Start);
}
void FS47OrbAscent::StartFlash(const FVector& Top, const FVector& Ear, double Dist, double Interior, double PlatformNow)
{
	S47OrbAscentLocal::FFlashNow& F = S47OrbAscentLocal::FlashState;
	// one at a time: a second boom while one still shows waits for nothing, it starts again from its own bang
	F.Start = PlatformNow; F.Peak = FlashPeak(Dist);
	const FVector D = Top - Ear; F.Dir = D.IsNearlyZero() ? FVector(0, 1, 0) : D.GetSafeNormal();
	UE_LOG(LogS47OrbAscent, Display, TEXT("S47: orb flash: at (%.0f %.0f), height %.0f m, distance %.0f m, %s, peak %.2f of a storm's strike, %.0f ms"),
		Top.X, Top.Z, Top.Y, Dist, Interior > .5 ? TEXT("indoors (the windows only)") : TEXT("outdoors"), F.Peak, FlashEnd * 1000.);
}
bool FS47OrbAscent::Joins(double LastVanish, bool bFired, double Vanish) { return !bFired && FMath::IsFinite(Vanish) && FMath::Abs(Vanish - LastVanish) <= JoinSeconds; }

bool FS47OrbAscent::Begin(US47Audio* A, const FVector& From, const FVector& Ear, double Secs, double Pace, double Elapsed, uint32 Seed)
{
	if (!On() || !A || !A->Ctx.IsValid() || !A->SfxBus.IsValid() || !(Secs > 0)) return false;
	const double Gone = FMath::Clamp(FMath::IsFinite(Elapsed) ? Elapsed : 0., 0., Secs), Left = Secs - Gone;
	if (Left < .05) return false;
	const TSharedRef<FS47AudioContext> Ctx = A->Ctx.ToSharedRef();
	const double T = Ctx->CurrentTime();
	const double U0 = Gone / Secs;
	const FVector Top = From + FVector(0, Rise(Secs, Pace), 0);
	const double Dist = FVector::Distance(Top, Ear);
	const double Ground = FVector2D::Distance(FVector2D(From.X, From.Z), FVector2D(Ear.X, Ear.Z));
	const double Heard = HeardWhoosh(Ground, From.Y - Ear.Y, Secs, Pace, InteriorOverride >= 0 ? InteriorOverride : 0.);
	// ORB-HUM-20261127: the light's hum going up with it, the air kept as a little of it
	const TSharedPtr<FS47AudioBuffer> HumRec = HumOn() ? FS47Ambience::NightClipAt(TEXT("orbhum"), 0) : TSharedPtr<FS47AudioBuffer>();
	const double AirNow = HumRec.IsValid() ? AirK : 1.;
	{
		FS47AudioContext::FBatch B(*Ctx);
		// at the light, and up with it: the panner's place along the climb, on the audio clock
		const TSharedRef<FS47PannerNode> P = Ctx->CreatePanner();
		P->PanningModel = TEXT("equalpower"); P->DistanceModel = ES47DistanceModel::Inverse; P->RefDistance = WhooshRef; P->RolloffFactor = WhooshRoll; P->MaxDistance = WhooshMax;
		P->PositionX.SetValueAtTime(From.X, T); P->PositionZ.SetValueAtTime(From.Z, T); P->PositionY.SetValueAtTime(From.Y + Rise(Gone, Pace), T);
		const TSharedRef<FS47GainNode> Level = Ctx->CreateGain();
		Level->Gain.SetValueAtTime(Envelope(U0), T);
		constexpr int32 Keys = 12;
		for (int32 K = 1; K <= Keys; ++K)
		{
			const double At = T + Left * K / Keys, U = U0 + (1. - U0) * K / Keys;
			P->PositionY.LinearRampToValueAtTime(From.Y + Rise(U * Secs, Pace), At);
			Level->Gain.LinearRampToValueAtTime(Envelope(U), At);
		}
		Level->Gain.LinearRampToValueAtTime(0, T + Left + WhooshTail);
		Level->Connect(P);
		if (InteriorOverride >= 0)
		{ // the export: as the outdoor bus would treat it in a building
			auto W = Ctx->CreateGain(); W->Gain.SetValue(S47IndoorAudio::GainOf(InteriorOverride));
			auto Lp = Ctx->CreateBiquadFilter(); Lp->SetType(TEXT("lowpass")); Lp->Frequency.SetValue(S47IndoorAudio::CutOf(InteriorOverride));
			P->Connect(Lp); Lp->Connect(W); W->Connect(A->SfxBus);
		}
		else P->Connect(A->OutdoorBus.IsValid() ? A->OutdoorBus : A->SfxBus);
		const double End = T + Left + WhooshTail + .05;
		if (A->NoiseBuffer().IsValid())
		{ // the air: noise through a band-pass sweeping up
			auto N = A->NoiseSrc(false, true);
			auto Bp = Ctx->CreateBiquadFilter(); Bp->SetType(TEXT("bandpass")); Bp->Q.SetValue(WhooshQ);
			Bp->Frequency.SetValueAtTime(BandHz(U0), T); Bp->Frequency.ExponentialRampToValueAtTime(BandHz(1.), T + Left);
			auto G = Ctx->CreateGain(); G->Gain.SetValue(WhooshNoise * AirNow);
			N->Connect(Bp); Bp->Connect(G); G->Connect(Level); N->Start(T, 3. * S47OrbAscentLocal::Frac(Seed + 11)); N->Stop(End);
		}
		if (const TSharedPtr<FS47AudioBuffer> Wind = A->Buf.FindRef(TEXT("wind")))
		{ // and the wind recording pitched up as it goes
			auto S = Ctx->CreateBufferSource(); S->Buffer = Wind; S->bLoop = true;
			S->PlaybackRate.SetValueAtTime(WindRate(U0), T); S->PlaybackRate.LinearRampToValueAtTime(WindRate(1.), T + Left);
			auto G = Ctx->CreateGain(); G->Gain.SetValue(WhooshWind * AirNow);
			S->Connect(G); G->Connect(Level); S->Start(T, FMath::Max(0., Wind->Duration() - 4.) * S47OrbAscentLocal::Frac(Seed + 23)); S->Stop(End);
		}
		if (HumRec)
		{ // the hum, its pitch rising as the light climbs (keyed with the panner's place)
			auto S = Ctx->CreateBufferSource(); S->Buffer = HumRec; S->bLoop = true;
			S->PlaybackRate.SetValueAtTime(HumRate(U0), T);
			constexpr int32 RateKeys = 6;
			for (int32 K = 1; K <= RateKeys; ++K) S->PlaybackRate.LinearRampToValueAtTime(HumRate(U0 + (1. - U0) * K / RateKeys), T + Left * K / RateKeys);
			auto G = Ctx->CreateGain(); G->Gain.SetValue(WhooshHum);
			S->Connect(G); G->Connect(Level); S->Start(T, FMath::Max(0., HumRec->Duration() - 4.) * S47OrbAscentLocal::Frac(Seed + 37)); S->Stop(End);
		}
		const TSharedPtr<FS47PannerNode> Keep = P;
		Ctx->SetTimeout(Left + WhooshTail + .6, [Keep] { if (Keep) Keep->Disconnect(); });
	}
	++Count;
	// the boom: one for lights that go together
	const double Vanish = T + Left, Due = Vanish + BoomDelay(Dist, Seed);
	if (Group && Joins(Group->LastVanish, Group->bFired, Vanish))
	{
		++Group->Lights; Group->LastVanish = FMath::Max(Group->LastVanish, Vanish); Group->Due = FMath::Max(Group->Due, Vanish + BoomDelay(FMath::Min(Group->Dist, Dist), Group->Seed));
		Group->Dist = FMath::Min(Group->Dist, Dist); Group->Whoosh = FMath::Max(Group->Whoosh, Heard); Group->bHum |= HumRec.IsValid(); Group->AirK = FMath::Min(Group->AirK, AirNow);
		return true;
	}
	Group = MakeShared<FGroup>();
	Group->Lights = 1; Group->LastVanish = Vanish; Group->Due = Due; Group->Dist = Dist; Group->Whoosh = Heard; Group->Interior = InteriorOverride; Group->Seed = Seed; Group->Top = Top; Group->Ear = Ear; Group->bHum = HumRec.IsValid(); Group->AirK = AirNow;
	const TWeakObjectPtr<US47Audio> Weak(A); const TSharedPtr<FGroup> G = Group;
	Ctx->SetTimeout(Due - T, [Weak, G] { S47OrbAscentLocal::Fire(Weak, G); });
	return true;
}

bool FS47OrbAscent::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&](bool b, const FString& What) { Lines.Add(FString::Printf(TEXT("%s orb ascent: %s"), b ? TEXT("PASS") : TEXT("FAIL"), *What)); bOk &= b; };
	Check(Rise(0, LeavePace) == 0 && Rise(LeaveSeconds, LeavePace) > 100 && Rise(LeaveSeconds, LeavePace) < Rise(FS47DuskOrb::FleeSeconds, 1.) + 1 && Rise(1, LeavePace) - Rise(.5, LeavePace) > Rise(.5, LeavePace) - Rise(0, LeavePace)
		&& Shown(0, LeaveSeconds) == 1 && Shown(LeaveSeconds, LeaveSeconds) == 0 && LeaveSeconds >= 1.5 && LeaveSeconds <= 2.5,
		FString::Printf(TEXT("a visit's end is a climb of %.1f s that speeds up, %.0f m up as it shrinks to nothing (a startled one: %.0f m in %.1f s)"), LeaveSeconds, Rise(LeaveSeconds, LeavePace), Rise(FS47DuskOrb::FleeSeconds, 1.), FS47DuskOrb::FleeSeconds));
	bool bUp = true; for (double U = .05; U <= 1.; U += .05) bUp &= BandHz(U) > BandHz(U - .05) && WindRate(U) > WindRate(U - .05);
	Check(bUp && Envelope(0) == 0 && Envelope(.4) == 1 && Envelope(1) == 0 && Envelope(.2) > Envelope(.1), TEXT("the whoosh rises in pitch the whole climb, swells in and is gone as the light is"));
	const double W10 = HeardWhoosh(10, .8, FS47DuskOrb::FleeSeconds, 1.), W40 = HeardWhoosh(40, .8, FS47DuskOrb::FleeSeconds, 1.), L40 = HeardWhoosh(40, .8, LeaveSeconds, LeavePace), WIn = HeardWhoosh(10, .8, FS47DuskOrb::FleeSeconds, 1., 1.);
	Check(W40 >= 1.4 * GeneratorRms && W10 > W40 && W10 <= 6 * GeneratorRms && L40 >= 1.4 * GeneratorRms && WIn < .01 * W10,
		FString::Printf(TEXT("the whoosh is heard: %.3f at 10 m, %.3f at 40 m (%.3f at a visit's end), %.1fx and %.1fx the generator close to (%.3f); none of it shut in a building"), W10, W40, L40, W10 / GeneratorRms, W40 / GeneratorRms, GeneratorRms));
	bool bDesign = true; for (uint32 S = 0; S < 64; ++S) bDesign &= Design(S) >= DesignMin && Design(S) <= DesignMax;
	Check(bDesign && FMath::IsNearlyEqual(Travel(1000), FMath::Min(3., TravelCap)) && FMath::IsNearlyEqual(Travel(500), 1.5) && Travel(1e6) == TravelCap && Travel(150) < .5
		&& BoomDelay(150, 3) >= .8 && BoomDelay(150, 3) <= 1.6 + .45 && BoomDelay(1e6, 3) <= DesignMax + TravelCap,
		FString::Printf(TEXT("the boom comes %.2f-%.2f s after the yard's light is gone (designed %.1f-%.1f, the sound's way down 3 s a kilometre, at most %.1f)"), DesignMin + Travel(150), DesignMax + Travel(150), DesignMin, DesignMax, TravelCap));
	const double R = HeardRumble(150, 0), RIn = HeardRumble(150, 1), S = HeardSub(150, 0), SIn = HeardSub(150, 1);
	// ORB-HUM-20261127: louder by RollK (Tom: «drønnet ... litt høyere»), never past a storm's peak (two of its recorded rolls at full strength at once)
	const double K = RollK(), Storm = FMath::Sqrt(2.) * StormRollRms;
	Check(R >= .5 * GeneratorRms && R <= 2 * GeneratorRms * K && R <= 2 * ThunderRms * K && R <= Storm && RIn >= .3 * GeneratorRms && RIn < R && SIn >= .75 * S && SIn < S && BoomLevel(1400) < BoomLevel(150) && BoomLevel(1e7) >= .35,
		FString::Printf(TEXT("the boom is felt rather than loud: roll %.3f (%.1fx the generator, %.1fx the night's thunder, %.2f of a storm's peak; x%.2f, s47.audio.OrbHum %d), sub %.3f; indoors a dull thump, roll %.3f, sub %.3f"), R, R / GeneratorRms, R / ThunderRms, R / Storm, K, HumOn() ? 1 : 0, S, RIn, SIn));
	Check(HumRate(0) == 1 && FMath::IsNearlyEqual(HumRate(1), HumRate1) && HumRate(.5) > 1 && HumRate(.5) < HumRate1 && AirK > 0 && AirK < 1 && BuzzCrackleK > 0 && BuzzCrackleK < 1
		&& (!HumOn() || (FMath::IsNearlyEqual(RollK(), FMath::Pow(10., BoomLouderDb / 20.)) && BoomLouderDb >= 4 && BoomLouderDb <= 6)),
		FString::Printf(TEXT("ORB-HUM: the hum rises %.2fx as the light climbs, the air kept at %.2f, the boom %+.0f dB (sub %+.0f dB) with s47.audio.OrbHum 1; the recording orbhum0 %s"),
			HumRate1, AirK, BoomLouderDb, SubLouderDb, FS47Ambience::NightClipAt(TEXT("orbhum"), 0).IsValid() ? TEXT("there") : TEXT("missing (Scripts/make-orb-bat-sounds.py --stage): the old whoosh and hum")));
	Check(Joins(10, false, 10.6) && !Joins(10, true, 10.2) && !Joins(10, false, 12.) && JoinSeconds >= .5, TEXT("lights that go up together share one boom; a boom already heard is not joined"));
	{ // ORB-FLASH-20261124: the flash with the bang, short, capped
		const double Pk = FlashPeak(150), Far = FlashPeak(1e6);
		double Above = 0; for (double T = .2; T < FlashEnd; T += .005) if (FlashEnvelope(T) > .5) Above = T;
		double After = 0; for (double T = .2; T < .3; T += .005) After = FMath::Max(After, FlashEnvelope(T));
		Check(FlashEnvelope(-.01) == 0 && FlashEnvelope(FlashRise) > .99 && FlashEnvelope(.08) < .4 && FlashEnvelope(.2) < .1 && After > .25 && After < .5 && FlashEnvelope(FlashEnd) == 0 && Above == 0
			&& Pk <= FlashMax && FlashMax < 1 && Far >= FlashMax / 3 - 1e-9 && Far < Pk,
			FString::Printf(TEXT("the flash comes with the bang (the same timeout as the boom's sound, %.2f-%.2f s after the yard's light is gone), up in %.0f ms, below half by %.0f ms, one flicker at %.0f ms, gone by %.0f ms; at most %.2f of a storm's strike"),
				BoomDelay(150, 0) , DesignMax + Travel(150), FlashRise * 1000, FlashRise * 1000 + FlashFall * 693, FlashAfterAt * 1000, FlashEnd * 1000, FlashMax));
	}
	FS47OrbAscent Bare; Check(!Bare.Begin(nullptr, FVector::ZeroVector, FVector(5, 0, 0), 1.4, 1., 0, 1) && Bare.Started() == 0, TEXT("without audio nothing is made"));
	return bOk;
}

// The export (-S47ExportSounds): one startled light near, one leaving at a visit's end far off, three going together heard from indoors.
void S47SoundExport::OrbAscentClips(const US47Audio& Live, TArray<FClip>& Out)
{
	struct FCase { const TCHAR* File; double Ground; int32 Lights; double Secs, Pace, Interior; };
	const FCase Cases[] = {
		{ TEXT("orb_ascent_near"), 10., 1, FS47DuskOrb::FleeSeconds, 1., 0. },
		{ TEXT("orb_ascent_far"), 40., 1, FS47OrbAscent::LeaveSeconds, FS47OrbAscent::LeavePace, 0. },
		{ TEXT("orb_ascent_indoors"), 15., 3, FS47DuskOrb::FleeSeconds, 1., 1. } };
	for (const FCase& C : Cases)
	{
		FRun Run(Live);
		US47Audio* Au = Run.Audio();
		if (!Au || !Au->Ctx.IsValid()) continue;
		FS47OrbAscent Asc; Asc.InteriorOverride = C.Interior;
		// the listener at the origin, eyes 1.6 m up; the light 2.2 m over the ground ahead and a little to the right
		const FVector Ear(0, 1.6, 0);
		Run.Go(.5);
		for (int32 I = 0; I < C.Lights; ++I)
		{
			const FVector From(C.Ground * .5 + I * 1.5, 2.2 + .3 * I, -C.Ground * .87);
			Asc.Begin(Au, From, Ear, C.Secs, C.Pace, 0, 4711u + uint32(I));
			Run.Go(.12);
		}
		Run.Go(C.Secs + FS47OrbAscent::DesignMax + .6 + 4.6);
		const FVector Top = FVector(C.Ground * .5, 2.2, -C.Ground * .87) + FVector(0, FS47OrbAscent::Rise(C.Secs, C.Pace), 0);
		const double D = FVector::Distance(Top, Ear);
		Out.Add({ C.File, FString::Printf(TEXT("ORB-ASCENT-20261124: %s %.0f m off along the ground going straight up (%s, %.1f s, %.0f m up): the whoosh at the light rising with it (heard %.3f est. RMS), then %s the boom from the sky %.1f-%.1f s after it is gone (roll %.3f, sub %.3f est. RMS)%s."),
			C.Lights == 1 ? TEXT("one low light") : TEXT("three low lights together,"), C.Ground, C.Pace < 1 ? TEXT("at its visit's end") : TEXT("startled at 7 m"), C.Secs, FS47OrbAscent::Rise(C.Secs, C.Pace),
			FS47OrbAscent::HeardWhoosh(C.Ground, .6, C.Secs, C.Pace, C.Interior), C.Lights > 1 ? TEXT("one shared,") : TEXT(""), FS47OrbAscent::DesignMin + FS47OrbAscent::Travel(D), FS47OrbAscent::DesignMax + FS47OrbAscent::Travel(D),
			FS47OrbAscent::HeardRumble(D, C.Interior), FS47OrbAscent::HeardSub(D, C.Interior), C.Interior > .5 ? TEXT(", heard shut in a building: no whoosh, the boom a dull thump") : TEXT("")), MoveTemp(Run.Pcm) });
	}
}
