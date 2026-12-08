#include "S47MidnightTakeFx.h"
#include "S47MidnightBackrooms.h"
#include "S47CameraMoment.h"
#include "S47Flow.h"
#include "S47FxLift.h"
#include "S47FxPass.h"
#include "S47Main.h"
#include "S47Three.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "NiagaraComponent.h"
#include "HAL/IConsoleManager.h"
#include "UObject/GarbageCollection.h"
#include "CoreGlobals.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47TakeFx, Log, All);

// TAKE-FX (S47MidnightTakeFx.h).
namespace S47MidnightTakeFxLocal
{
	TAutoConsoleVariable<int32> CVarCalicheTakeFx(TEXT("s47.caliche.TakeFx"), 1,
		TEXT("Night Shift: when the hunter finds, strikes or takes the clerk in the back (and when it stops at the clerk's door and moves on), the SARO "
			"abduction's light and sound: brownout and strobe, the craft's beam through the ceiling, dust and loose things lifting, shake, a push in, "
			"and white on a taking (1). 0: today exactly."));
	TAutoConsoleVariable<float> CVarCalicheTakeFxScale(TEXT("s47.caliche.TakeFx.Scale"), 1.f,
		TEXT("Night Shift take fx: the strength of the light, the lift, the shake and the screen (0 to 2, 1)."));
	const TCHAR* const ArcSparksPath = TEXT("/Game/Signal47/FX/NS_S47_ArcSparks.NS_S47_ArcSparks");
	// the station's measures (S47MidnightBackrooms.cpp, S47MidnightStation.cpp): the back building, the bay, the yards, the vent
	constexpr double TakeRear = 7965.60, TakeJoin = 7972.975, TakeSouth = 2065.975, TakeNorth = 2088.025, TakeDivide = 2077.975;
	constexpr double TakeBayEast = 7983.40;
	const FVector2D TakeYardBin(7980.45, 2064.87), TakeVent(7983.54, 2079.21);
	// the light: cold white going violet on the pulse (SARO's near white over the abduction's cold), the key's and the doorway's strength
	const FLinearColor TakeCold(.80f, .82f, 1.f), TakeViolet(.74f, .62f, 1.f);
	constexpr double KeyCandela = 1800., DoorCandela = 900.;
	double Smooth(double E0, double E1, double X)
	{
		if (!FMath::IsFinite(X)) return 0;
		const double K = FMath::Clamp((X - E0) / FMath::Max(1e-6, E1 - E0), 0.0, 1.0);
		return K * K * (3 - 2 * K);
	}
	double Mix(double A, double B, double K) { return A + (B - A) * FMath::Clamp(K, 0.0, 1.0); }
	uint32 Hash(uint32 X) { X ^= X >> 16; X *= 0x7feb352dU; X ^= X >> 15; X *= 0x846ca68bU; X ^= X >> 16; return X; }
	double Unit(uint32 Seed, uint32 Salt) { return double(Hash(Seed * 2654435761U + Salt * 40503U) & 0xffffff) / double(0x1000000); }
	bool CanTouch(const US47Main* M)
	{
		return !IsEngineExitRequested() && !IsGarbageCollecting() && IsValid(M) && M->Web && IsValid(M->Web.Get()) && IsValid(M->Web->GetWorld())
			&& !M->Web->GetWorld()->bIsTearingDown;
	}
}
namespace STFL = S47MidnightTakeFxLocal;

// ---------- the timeline (pure) ----------

bool S47MidnightTakeFx::On() { return STFL::CVarCalicheTakeFx.GetValueOnGameThread() != 0; }
double S47MidnightTakeFx::Scale()
{
	const float S = STFL::CVarCalicheTakeFxScale.GetValueOnGameThread();
	return FMath::IsFinite(S) ? FMath::Clamp(double(S), 0.0, 2.0) : 1.0;
}
const TCHAR* S47MidnightTakeFx::KindId(EKind Kind)
{
	switch (Kind)
	{
	case EKind::Near: return TEXT("near");
	case EKind::Grab: return TEXT("grab");
	case EKind::Taken: return TEXT("taken");
	}
	return TEXT("near");
}
double S47MidnightTakeFx::Length(EKind Kind) { return Kind == EKind::Taken ? 4.8 : Kind == EKind::Grab ? 3.0 : 2.2; }
double S47MidnightTakeFx::StrobeAt(EKind Kind) { return Kind == EKind::Taken ? 1.0 : Kind == EKind::Grab ? .6 : .5; }
double S47MidnightTakeFx::PillarAt(EKind Kind) { return Kind == EKind::Taken ? 2.2 : Kind == EKind::Grab ? 1.75 : .5; }
double S47MidnightTakeFx::EndAt(EKind Kind) { return Kind == EKind::Taken ? 3.6 : Kind == EKind::Grab ? 2.3 : 1.4; }
double S47MidnightTakeFx::PushFov(EKind Kind) { return Kind == EKind::Taken ? 46. : Kind == EKind::Grab ? 54. : 0.; }

double S47MidnightTakeFx::StrobeLights(double S, bool bCalm)
{
	if (!FMath::IsFinite(S) || S < 0) return 1;
	// Calm flashes: a slow sag that never comes back over half (no flash at all)
	if (bCalm) return .30 + .06 * FMath::Sin(S * UE_TWO_PI * .8);
	// three short blips in every 1.4 s: at most three flashes in any second (S47SkyFlicker.h's rule)
	const double P = FMath::Fmod(S, 1.4);
	const bool bOn = P < .09 || (P >= .40 && P < .50) || (P >= .75 && P < .83);
	return bOn ? .80 : .05 + .03 * FMath::Sin(S * 37.0);
}

S47MidnightTakeFx::FLook S47MidnightTakeFx::LookAt(EKind Kind, double T, double InScale, bool bCalm)
{
	FLook L;
	if (!FMath::IsFinite(T) || T < 0 || T >= Length(Kind)) return L;
	const double S0 = StrobeAt(Kind), P0 = PillarAt(Kind), E0 = EndAt(Kind), Len = Length(Kind);
	const double Pulse = .85 + .15 * FMath::Sin(T * 4.4);
	if (Kind == EKind::Near)
	{
		// the tubes sag and buzz, a pale wash comes through the ceiling for a breath and goes; nothing lifts, no push, no white
		if (T < S0) { const double K = STFL::Smooth(0, S0, T); L.Stage = TEXT("leak"); L.Lights = STFL::Mix(1, .42, K); L.Beam = .22 * K; L.Drone = .25 * K; L.Grain = .12 * K; }
		else if (T < E0) { L.Stage = TEXT("hold"); L.Lights = .40 + .05 * FMath::Sin(T * 9.0); L.Beam = .22 * Pulse; L.Drone = .25; L.Grain = .12; L.Fringe = .4; }
		else { const double K = 1 - STFL::Smooth(E0, Len, T); L.Stage = TEXT("release"); L.Lights = STFL::Mix(1, .42, K); L.Beam = .22 * K; L.Drone = .25 * K; L.Grain = .12 * K; L.Fringe = .4 * K; }
	}
	else if (Kind == EKind::Grab)
	{
		if (T < S0)
		{
			const double K = STFL::Smooth(0, S0, T);
			L.Stage = TEXT("leak"); L.Lights = STFL::Mix(1, .40, K); L.Beam = .35 * K; L.Door = .4 * K; L.Drone = .3 * K; L.Bed = .2 * K; L.Grain = .15 * K;
		}
		else if (T < P0)
		{
			const double K = (T - S0) / (P0 - S0);
			L.Stage = TEXT("strobe"); L.Lights = StrobeLights(T - S0, bCalm); L.bBattery = true; L.Beam = STFL::Mix(.35, .6, K); L.Door = .6;
			L.Lift = .4 * K; L.Shake = .2; L.Drone = .5; L.Bed = .35; L.Grain = .3; L.Fringe = 1;
		}
		else if (T < E0)
		{
			L.Stage = TEXT("pillar"); L.Lights = .02; L.bBattery = true; L.Beam = 1; L.Key = Pulse; L.Door = 1; L.Lift = 1; L.Shake = .55;
			L.Fringe = 2.5; L.Grain = .55; L.Drone = 1; L.Bed = .6;
			L.Bleach = bCalm ? 0 : .35 * FMath::Exp(-(T - P0) / .12);
		}
		else
		{
			const double K = 1 - STFL::Smooth(E0, Len, T);
			L.Stage = TEXT("release"); L.Lights = STFL::Mix(1, .02, K); L.bBattery = K > .5; L.Beam = K; L.Key = K * Pulse; L.Door = K; L.Lift = K;
			L.Shake = .55 * K; L.Fringe = 2.5 * K; L.Grain = .55 * K; L.Drone = K; L.Bed = .6 * K;
		}
	}
	else
	{
		if (T < S0)
		{
			const double K = STFL::Smooth(0, S0, T);
			L.Stage = TEXT("leak"); L.Lights = STFL::Mix(1, .30, K); L.Beam = .4 * K; L.Door = .4 * K; L.Drone = .35 * K; L.Bed = .25 * K; L.Grain = .2 * K;
		}
		else if (T < P0)
		{
			const double K = (T - S0) / (P0 - S0);
			L.Stage = TEXT("strobe"); L.Lights = StrobeLights(T - S0, bCalm); L.bBattery = true; L.Beam = STFL::Mix(.4, .7, K); L.Door = .7;
			L.Lift = .5 * K; L.Shake = .25; L.Drone = .6; L.Bed = .4; L.Grain = .35; L.Fringe = 1.2;
		}
		else
		{
			const double K = STFL::Smooth(P0, E0, T);
			L.Stage = T < E0 ? TEXT("pillar") : T < 4.4 ? TEXT("white") : TEXT("cut");
			L.Lights = 0; L.bBattery = true; L.Beam = 1; L.Key = STFL::Mix(1, 1.6, K) * Pulse; L.Door = 1; L.Lift = STFL::Mix(.5, 1, K);
			L.Shake = STFL::Mix(.45, .75, K); L.Fringe = STFL::Mix(1.2, 4.5, K); L.Grain = STFL::Mix(.4, .8, K); L.Drone = 1; L.Bed = STFL::Mix(.5, .8, K);
			// the white: a smooth rise over .8 s, held to the cut; with Calm flashes over a second, never a jump
			L.Bleach = bCalm ? STFL::Smooth(E0, E0 + 1.0, T) : STFL::Smooth(E0, 4.4, T);
			if (T >= E0) L.Key = STFL::Mix(1.6, 2.2, STFL::Smooth(E0, 4.4, T));
			// the cut (the click K3 made at SARO): the sound gone, the white held to the end
			if (T >= 4.4) { L.Drone = 0; L.Bed = 0; L.Bleach = 1; }
		}
	}
	// the strength: everything but the white of a taking scales; at 0 nothing at all
	const double Sc = FMath::IsFinite(InScale) ? FMath::Clamp(InScale, 0.0, 2.0) : 1.0;
	if (Sc <= 0) { FLook Off; Off.Stage = L.Stage; return Off; }
	const double Dim = FMath::Min(Sc, 1.0);
	L.Lights = FMath::Clamp(1 - (1 - L.Lights) * Dim, 0.0, 1.0);
	L.Beam = FMath::Clamp(L.Beam * Sc, 0.0, 1.0); L.Key *= Sc; L.Door = FMath::Clamp(L.Door * Sc, 0.0, 1.5);
	L.Lift = FMath::Clamp(L.Lift * Sc, 0.0, 1.5); L.Shake = FMath::Clamp(L.Shake * Sc, 0.0, 1.0);
	L.Fringe *= Sc; L.Grain = FMath::Clamp(L.Grain * Sc, 0.0, 1.0);
	if (Kind != EKind::Taken) L.Bleach = FMath::Clamp(L.Bleach * Sc, 0.0, .6);
	return L;
}

int32 S47MidnightTakeFx::Flashes(EKind Kind, double From, double To, bool bCalm)
{
	TArray<bool> Lit;
	for (double X = FMath::Max(0.0, From); X < To; X += 1. / 240.) Lit.Add(FlashLit(LookAt(Kind, X, 1, bCalm)));
	int32 N = 0;
	for (int32 I = 1; I < Lit.Num(); ++I) N += Lit[I] && !Lit[I - 1];
	return N;
}

bool S47MidnightTakeFx::FlashLit(const FLook& L) { return L.Lights >= .5 || L.Bleach > .2; }

int32 S47MidnightTakeFx::WorstRaised(EKind From, EKind To, double RaiseT, bool bCalm)
{
	// From's timeline to RaiseT, then To's from RaiseAt onward, sampled at 240 Hz; the most flashes in any one second of it
	TArray<bool> Lit;
	const double Dt = 1. / 240.;
	for (double X = 0; X < RaiseT; X += Dt) Lit.Add(FlashLit(LookAt(From, X, 1, bCalm)));
	for (double X = RaiseAt(From, To, RaiseT); X < Length(To) + .5; X += Dt) Lit.Add(FlashLit(LookAt(To, X, 1, bCalm)));
	TArray<int32> Rise;
	for (int32 I = 1; I < Lit.Num(); ++I) if (Lit[I] && !Lit[I - 1]) Rise.Add(I);
	int32 Worst = 0;
	for (int32 I = 0; I < Rise.Num(); ++I)
	{
		int32 N = 0;
		for (int32 J = I; J < Rise.Num() && Rise[J] - Rise[I] <= 240; ++J) ++N; // (a closed second: the strictest reading)
		Worst = FMath::Max(Worst, N);
	}
	return Worst;
}

bool S47MidnightTakeFx::InBack(const FVector2D& P)
{
	if (!FMath::IsFinite(P.X) || !FMath::IsFinite(P.Y)) return false;
	const bool bRear = P.X >= STFL::TakeRear - .2 && P.X <= STFL::TakeJoin + .08 && P.Y >= STFL::TakeSouth - .2 && P.Y <= STFL::TakeNorth + .2;   // hall, washrooms, closet, stockroom, parts and staff room
	const bool bBay = P.X > STFL::TakeJoin + .08 && P.X <= STFL::TakeBayEast && P.Y >= STFL::TakeDivide + .12 && P.Y <= STFL::TakeNorth + .2;    // the service bay
	const bool bWestYard = P.X >= 7955. && P.X < STFL::TakeRear - .2 && P.Y >= 2058. && P.Y <= 2096.;                          // behind the receiving door
	// the refuse hopper's yard: south of the shop and west of its front (the forecourt starts at the shop's east wall, x 7983.3)
	const bool bBinYard = P.Y < STFL::TakeSouth - .2 && P.X >= 7972.5 && P.X < 7983.0 && FVector2D::Distance(P, STFL::TakeYardBin) < 6.;
	const bool bVent = FVector2D::Distance(P, STFL::TakeVent) < 1.0;                                                             // the service intake
	return bRear || bBay || bWestYard || bBinYard || bVent;
}

double S47MidnightTakeFx::CeilingAt(const FVector2D& P, double Floor, bool& bOpenSky)
{
	bOpenSky = false;
	const bool bRear = P.X >= STFL::TakeRear - .2 && P.X <= STFL::TakeJoin + .08 && P.Y >= STFL::TakeSouth - .2 && P.Y <= STFL::TakeNorth + .2;
	const bool bBay = P.X > STFL::TakeJoin + .08 && P.X <= STFL::TakeBayEast && P.Y >= STFL::TakeDivide + .12 && P.Y <= STFL::TakeNorth + .2;
	// (the back rooms' ceiling at 8.40, the parts room's and the bay's under the higher roof at 10.075: S47MidnightBackrooms DressTube)
	if (bRear) return P.Y >= STFL::TakeDivide + .06 ? 10.075 : 8.40;
	if (bBay) return 10.075;
	bOpenSky = true;
	return Floor + 9.0;
}

double S47MidnightTakeFx::RaiseAt(EKind From, EKind To, double T)
{
	if (!FMath::IsFinite(T) || T < 0) return 0;
	// the same again: while it runs it goes on; once letting go, back to its pillar (never its strobe again: no new blips)
	if (From == To) return T >= EndAt(To) ? PillarAt(To) : T;
	// in the leak: the same share of the new leak (the lamps only go on falling)
	if (T < StrobeAt(From)) return T * StrobeAt(To) / StrobeAt(From);
	// a grab in its strobe: the taking's strobe at the same phase (the blips keep their rhythm), short of its pillar
	if (From == EKind::Grab && T < PillarAt(From)) return FMath::Min(StrobeAt(To) + (T - StrobeAt(From)), PillarAt(To) - .001);
	// after a near miss's leak, or a grab's pillar or release: straight into the new pillar
	return PillarAt(To);
}

void S47MidnightTakeFx::SelfTest(TFunctionRef<void(bool, const FString&)> Check)
{
	const EKind Kinds[] = { EKind::Near, EKind::Grab, EKind::Taken };
	bool bOrder = true, bQuiet = true, bStrobe = true, bCalmOk = true, bWhite = true, bScale = true, bNearSoft = true;
	int32 Worst = 0;
	for (EKind K : Kinds)
	{
		bOrder &= StrobeAt(K) <= PillarAt(K) && PillarAt(K) <= EndAt(K) && EndAt(K) < Length(K) && Length(K) <= 5.0;
		const FLook End = LookAt(K, Length(K), 1, false), Start = LookAt(K, 0, 1, false);
		bQuiet &= End.Lights == 1 && End.Beam == 0 && End.Key == 0 && End.Bleach == 0 && End.Lift == 0 && !End.bBattery && FString(End.Stage) == TEXT("calm");
		bQuiet &= Start.Lights >= .99 && Start.Beam <= .01 && Start.Bleach == 0;
		// the strobe rule: never more than three flashes in any second; none at all with Calm flashes
		for (double W = 0; W + 1 <= Length(K) + .5; W += .05) { const int32 N = Flashes(K, W, W + 1, false); Worst = FMath::Max(Worst, N); bStrobe &= N <= 3; }
		// (up to the release: the lamps coming back on once at the end is the rooms as they were, not a flash)
		bCalmOk &= Flashes(K, 0, EndAt(K), true) == 0;
		for (double X = 0; X < Length(K); X += .01)
		{
			const FLook L = LookAt(K, X, 1, false), C = LookAt(K, X, 1, true), Z = LookAt(K, X, 0, false), H = LookAt(K, X, 2, false);
			if (K != EKind::Taken) bWhite &= L.Bleach <= .36 && C.Bleach == 0;
			bScale &= Z.Lights == 1 && Z.Beam == 0 && Z.Shake == 0 && Z.Bleach == 0 && Z.Key == 0;
			bScale &= H.Shake <= 1 && H.Lights >= 0 && H.Beam <= 1 && H.Bleach <= 1;
			if (K == EKind::Near) bNearSoft &= L.Lift == 0 && L.Shake == 0 && L.Key == 0 && L.Bleach == 0 && !L.bBattery;
		}
	}
	Check(bOrder, TEXT("take fx: each timeline runs leak, strobe, pillar, end in order and within five seconds"));
	Check(bQuiet, TEXT("take fx: every timeline starts at the rooms as they are and ends with nothing left lit, lifted or white"));
	Check(bStrobe, FString::Printf(TEXT("take fx: never more than three flashes in any second (worst %d)"), Worst));
	Check(bCalmOk, TEXT("take fx: Calm flashes: the lamps only sag, no flash at all"));
	{
		const FLook Peak = LookAt(EKind::Taken, 4.5, 1, false), Calm = LookAt(EKind::Taken, 4.0, 1, true), Before = LookAt(EKind::Taken, 3.5, 1, false);
		const FLook Low = LookAt(EKind::Taken, 4.5, .3, false);
		bWhite &= Peak.Bleach == 1 && Peak.Drone == 0 && Peak.Bed == 0 && Before.Bleach == 0 && Calm.Bleach < LookAt(EKind::Taken, 4.0, 1, false).Bleach && Low.Bleach == 1;
		bWhite &= FString(LookAt(EKind::Taken, 3.7, 1, false).Stage) == TEXT("white") && FString(LookAt(EKind::Taken, 4.5, 1, false).Stage) == TEXT("cut");
	}
	Check(bWhite, TEXT("take fx: only a taking goes white (to the cut, the sound gone with it, at any strength); a grab only kicks, never with Calm flashes"));
	Check(bScale, TEXT("take fx: strength 0 shows nothing; strength 2 stays within the shake, the light and the white"));
	Check(bNearSoft && PushFov(EKind::Near) == 0 && PushFov(EKind::Grab) > PushFov(EKind::Taken) && PushFov(EKind::Taken) >= S47CameraMoment::FovMin,
		TEXT("take fx: a near miss only sags and washes (no lift, no shake, no push, no white); the taking pushes in furthest"));
	{
		const bool bPillar = LookAt(EKind::Grab, 1.8, 1, false).Beam == 1 && LookAt(EKind::Grab, 1.8, 1, false).Lights < .05 && LookAt(EKind::Taken, 3.0, 1, false).Lift >= .5;
		Check(bPillar, TEXT("take fx: in the pillar the beam is full, the rooms' own lamps are out and the loose things are up"));
	}
	Check(RaiseAt(EKind::Grab, EKind::Taken, 2.5) == PillarAt(EKind::Taken) && FMath::IsNearlyEqual(RaiseAt(EKind::Near, EKind::Grab, .3), .36)
		&& RaiseAt(EKind::Near, EKind::Taken, 1.0) == PillarAt(EKind::Taken) && FMath::IsNearlyEqual(RaiseAt(EKind::Grab, EKind::Taken, .3), .5)
		&& FMath::IsNearlyEqual(RaiseAt(EKind::Grab, EKind::Taken, 1.0), 1.4) && RaiseAt(EKind::Grab, EKind::Grab, 2.5) == PillarAt(EKind::Grab)
		&& RaiseAt(EKind::Grab, EKind::Grab, 1.0) == 1.0,
		TEXT("take fx: a raise keeps the leak's share and the strobe's phase; from a pillar or a release straight to the new pillar; the same again only from its pillar"));
	{
		// the strobe rule across every raise (and every same-again) at every twentieth of a second, the white counted as a flash
		int32 WorstAny = 0, WorstCalm = 0;
		const EKind All[] = { EKind::Near, EKind::Grab, EKind::Taken };
		for (EKind From : All)
			for (EKind To : All)
			{
				if (To < From) continue;
				for (double R = .05; R < Length(From); R += .05)
				{
					WorstAny = FMath::Max(WorstAny, WorstRaised(From, To, R, false));
					WorstCalm = FMath::Max(WorstCalm, WorstRaised(From, To, R, true));
				}
			}
		Check(WorstAny <= 3 && WorstCalm <= 2, FString::Printf(TEXT("take fx: with any raise, never more than three flashes in any second (worst %d; Calm flashes %d, the lamps back and the white only)"), WorstAny, WorstCalm));
	}
	{
		bool bBack = true;
		for (const FVector2D& P : { FVector2D(7969.30, 2067.30), FVector2D(7969.80, 2070.07), FVector2D(7966.70, 2071.10), FVector2D(7968.52, 2074.70),
			FVector2D(7970.62, 2081.52), FVector2D(7972.25, 2084.48), FVector2D(7981.60, 2083.), FVector2D(7964.90, 2076.), FVector2D(7980.45, 2063.5),
			FVector2D(7983.54, 2079.21) })
			bBack &= InBack(P);
		for (const FVector2D& P : { FVector2D(7981.15, 2071.55), FVector2D(7982.35, 2067.20), FVector2D(7984.8, 2067.20), FVector2D(7976.0, 2070.0),
			FVector2D(7990.0, 2075.0), FVector2D(7983.6, 2064.0), FVector2D(7985.5, 2063.0), FVector2D(7984.8, 2065.5) })
			bBack &= !InBack(P);
		Check(bBack, TEXT("take fx: the washrooms, closet, stockroom, parts room, bay, receiving and hopper yards are the back; the till, the shop and the forecourt are not"));
	}
	{
		bool bSky = false, bSky2 = false, bSky3 = false;
		const double Hall = CeilingAt(FVector2D(7969.30, 2067.30), 5.446, bSky), Parts = CeilingAt(FVector2D(7970.62, 2081.52), 5.446, bSky2);
		const double Yard = CeilingAt(FVector2D(7964.90, 2076.), 5.1, bSky3);
		Check(Hall == 8.40 && !bSky && Parts == 10.075 && !bSky2 && bSky3 && Yard > 5.1 + 5,
			TEXT("take fx: the light comes from just over the back rooms' ceiling (8.40, the parts room's 10.075) and from high over the yards"));
	}
}

// ---------- the effect ----------

FS47MidnightTakeFx::FS47MidnightTakeFx() = default;
FS47MidnightTakeFx::~FS47MidnightTakeFx() { Stop(); }

void FS47MidnightTakeFx::Start(US47Main* Main, FS47MidnightBackrooms* InRooms)
{
	Stop();
	M = Main; Rooms = InRooms; Mirrored = INDEX_NONE; Played = 0;
	// built once with the night (no hitch at the first take); a switch turned on later builds it at its first take
	if (S47MidnightTakeFx::On() && STFL::CanTouch(M)) Build();
}

void FS47MidnightTakeFx::Stop()
{
	if (!STFL::CanTouch(M))
	{
		// (engine exit or a collection: the components go with the web; nothing to give back)
		Lift.Reset(); Push.Reset(); KeyLight.Reset(); DoorLight.Reset(); Sparks.Reset(); Loose.Reset(); Bed = FS47Pressure(); ToneGain.Reset(); ToneOsc.Reset();
		bLive = bPost = false; HoldLeft = WhiteLeft = 0; M = nullptr; Rooms = nullptr;
		return;
	}
	Settle();
	if (USpotLightComponent* L = KeyLight.Get()) L->DestroyComponent();
	if (UPointLightComponent* L = DoorLight.Get()) L->DestroyComponent();
	if (UNiagaraComponent* C = Sparks.Get()) C->DestroyComponent();
	KeyLight.Reset(); DoorLight.Reset(); Sparks.Reset();
	Lift.Reset(); // (its components with it)
	Push.Reset();
	M = nullptr; Rooms = nullptr;
}

FVector FS47MidnightTakeFx::Three(double Y) const { return FVector(At.X, Y, At.Y); }

bool FS47MidnightTakeFx::LiftShownForTest() const { return Lift.IsValid() && Lift->Shown(); }

void FS47MidnightTakeFx::Last(int32& OutKind, FVector2D& OutAt, double& OutFloor, int32& OutWho, int32& OutDoor) const
{
	OutKind = int32(LastKind); OutAt = LastAt; OutFloor = LastFloor; OutWho = LastWho; OutDoor = LastDoor;
}

bool FS47MidnightTakeFx::HoldsReport() const
{
	return (bLive && Current == S47MidnightTakeFx::EKind::Taken) || HoldLeft > 0;
}

bool FS47MidnightTakeFx::Play(S47MidnightTakeFx::EKind NewKind, const FVector2D& InAt, double InFloor, bool bInSelf, int32 InWho, int32 InDoor)
{
	using namespace S47MidnightTakeFx;
	if (!On() || Scale() <= 0 || !Rooms || !STFL::CanTouch(M) || !M->Player || !InBack(InAt) || !FMath::IsFinite(InFloor)) return false;
	if (!bMirroring)
	{
		++Played; LastKind = NewKind; LastAt = InAt; LastFloor = InFloor; LastWho = InWho; LastDoor = InDoor;
	}
	if (bLive)
	{
		if (NewKind < Current) return false;
		if (NewKind == Current)
		{
			// the same again while it runs: only once it is letting go, and then back to its pillar (RaiseAt)
			if (T < EndAt(NewKind)) return false;
			T = RaiseAt(NewKind, NewKind, T);
			Beat(TEXT("again"));
			return true;
		}
		const double From = T;
		T = RaiseAt(Current, NewKind, T);
		UE_LOG(LogS47TakeFx, Display, TEXT("S47 Midnight take fx: raised %s -> %s at %.2f s (to %.2f s)"), KindId(Current), KindId(NewKind), From, T);
		Current = NewKind; bSelf |= bInSelf; bPushed = false;
		Stages.Reset(); // (the stages from here are the stronger take's)
		Beat(TEXT("raised"));
		return true;
	}
	At = InAt; Floor = InFloor; bSelf = bInSelf; Who = InWho; Door = InDoor; Current = NewKind;
	T = 0; Stages.Reset(); StageNow.Reset(); bCut = false; bBedTried = false; PeakBleach = 0; bPushed = false; PushTry = 0; RattleIn = .3; HoldLeft = 0;
	bCalm = M->Flow && M->Flow->bCalmFlash;
	Ceiling = CeilingAt(At, Floor, bOpenSky);
	Build();
	// the loose dressing round the clerk (the back rooms' own small parts), as they stand now
	Loose.Reset();
	{
		const S47FxPass::ETier Tier = S47FxPass::Tier(M);
		TArray<TWeakObjectPtr<UStaticMeshComponent>> Found;
		Rooms->TakeLoose(S47Three::ToUE(At.X, Floor, At.Y), 260., 40., Tier == S47FxPass::ETier::Low ? 3 : 6, Found);
		uint32 Seed = uint32(Played * 131 + int32(NewKind) * 17 + 7);
		for (const TWeakObjectPtr<UStaticMeshComponent>& C : Found)
		{
			if (!C.IsValid()) continue;
			++Seed;
			FLoose X; X.C = C; X.Was = C->GetComponentTransform();
			X.Up = 8. + 26. * STFL::Unit(Seed, 1); X.Freq = 9. + 6. * STFL::Unit(Seed, 2); X.Phase = UE_TWO_PI * STFL::Unit(Seed, 3);
			Loose.Add(X);
		}
	}
	bHasTube = Rooms->TakeTubeNear(S47Three::ToUE(At.X, Floor + 2., At.Y), TubeUE);
	if (!bHasTube) TubeUE = S47Three::ToUE(At.X, FMath::Min(Ceiling, Floor + 2.6), At.Y);
	bLive = true;
	UE_LOG(LogS47TakeFx, Display, TEXT("S47 Midnight take fx: start %s at %.2f,%.2f floor %.2f light from %.2f%s, %s, who %d, door %d, craft rig %s, loose %d, tube %d, tier %d, calm %d, strength %.2f"),
		KindId(NewKind), At.X, At.Y, Floor, Ceiling, bOpenSky ? TEXT(" (open sky)") : TEXT(""), bSelf ? TEXT("the clerk's own") : TEXT("seen from outside"), Who, Door,
		bLiftReady ? TEXT("ready") : TEXT("absent"), Loose.Num(), bHasTube, int32(S47FxPass::Tier(M)), bCalm, Scale());
	Beat(TEXT("start"));
	return true;
}

void FS47MidnightTakeFx::Mirror(int32 Serial, int32 InKind, const FVector2D& InAt, double InFloor, int32 InWho, int32 InDoor, int32 Me)
{
	// The first snapshot after joining names a take that is long over: kept, not played.
	if (Mirrored == INDEX_NONE) { Mirrored = Serial; return; }
	if (Serial <= Mirrored) return;
	Mirrored = Serial;
	const S47MidnightTakeFx::EKind Kind = S47MidnightTakeFx::EKind(FMath::Clamp(InKind, 0, S47MidnightTakeFx::KindCount - 1));
	bMirroring = true;
	Play(Kind, InAt, InFloor, InWho == Me, InWho, InDoor);
	bMirroring = false;
}

void FS47MidnightTakeFx::Build()
{
	AS47Web* W = M ? M->Web.Get() : nullptr;
	if (!W) return;
	if (!Lift) Lift = MakeUnique<FS47FxUfoLift>();
	bLiftReady = Lift->Build(W, TEXT("_TakeFx")); // (its own names: never another lift's components)
	USceneComponent* Root = W->GetRootComponent();
	const S47FxPass::ETier Tier = S47FxPass::Tier(M);
	const bool bFog = W->GetGraphicsSettings().Fog > 0;
	if (!KeyLight.IsValid())
	{
		auto* L = NewObject<USpotLightComponent>(W, MakeUniqueObjectName(W, USpotLightComponent::StaticClass(), FName(TEXT("S47TakeFxKey"))));
		L->SetupAttachment(Root); L->SetMobility(EComponentMobility::Movable);
		L->SetIntensityUnits(ELightUnits::Candelas); L->SetUseInverseSquaredFalloff(true); L->SetIntensity(0);
		L->SetAttenuationRadius(700.f); L->SetInnerConeAngle(14.f); L->SetOuterConeAngle(34.f); L->SetSourceRadius(20.f);
		L->SetIndirectLightingIntensity(1.f); L->SetSpecularScale(.6f);
		L->SetVisibility(false); L->RegisterComponent();
		KeyLight = L;
	}
	if (USpotLightComponent* L = KeyLight.Get())
	{
		// shadowed on Medium and up, the haze too, so it stays in the room (on Low it is not lit at all: Apply)
		L->SetCastShadows(Tier != S47FxPass::ETier::Low);
		L->SetCastVolumetricShadow(Tier != S47FxPass::ETier::Low);
		L->SetVolumetricScatteringIntensity(bFog && Tier != S47FxPass::ETier::Low ? 3.f : 0.f);
	}
	// the tube's sparks (S1 TrueForm's NS_S47_ArcSparks): one component, made once, re-fired at each strobe
	if (!Sparks.IsValid() && S47FxPass::Has(STFL::ArcSparksPath))
		Sparks = S47FxPass::Make(W, Root, STFL::ArcSparksPath, *MakeUniqueObjectName(W, UNiagaraComponent::StaticClass(), FName(TEXT("S47TakeFxSparks"))).ToString());
	if (UNiagaraComponent* C = Sparks.Get()) { C->DeactivateImmediate(); C->SetVisibility(false); }
	if (!DoorLight.IsValid())
	{
		auto* L = NewObject<UPointLightComponent>(W, MakeUniqueObjectName(W, UPointLightComponent::StaticClass(), FName(TEXT("S47TakeFxDoor"))));
		L->SetupAttachment(Root); L->SetMobility(EComponentMobility::Movable);
		L->SetIntensityUnits(ELightUnits::Candelas); L->SetUseInverseSquaredFalloff(true); L->SetIntensity(0);
		L->SetAttenuationRadius(650.f); L->SetSourceRadius(30.f); L->SetIndirectLightingIntensity(.8f);
		L->SetVisibility(false); L->RegisterComponent();
		DoorLight = L;
	}
	if (UPointLightComponent* L = DoorLight.Get())
	{
		// through the doorway only where the walls hold it back (a shadow), so it reads as light behind the door (not lit on Low)
		L->SetCastShadows(Tier != S47FxPass::ETier::Low);
		L->SetCastVolumetricShadow(Tier != S47FxPass::ETier::Low);
		L->SetVolumetricScatteringIntensity(bFog && Tier != S47FxPass::ETier::Low ? 2.f : 0.f);
	}
}

void FS47MidnightTakeFx::Beat(const TCHAR* Stage)
{
	using namespace S47MidnightTakeFx;
	StageNow = Stage;
	if (!Stages.IsEmpty()) Stages += TEXT(" ");
	Stages += FString::Printf(TEXT("%s@%.2f"), Stage, T);
	UE_LOG(LogS47TakeFx, Display, TEXT("S47 Midnight take fx: %s %s t=%.2f"), Stage, KindId(Current), T);
	US47Audio* A = M ? M->Audio.Get() : nullptr;
	const FVector Tube = S47Three::ToThree(TubeUE);
	const FString S(Stage);
	if (S == TEXT("start"))
	{
		// the tubes' contactor drops out: the room is about to lose its light (placed: heard from outside too)
		if (A) A->Contactor(Tube, .9f);
	}
	else if (S == TEXT("strobe") || S == TEXT("hold"))
	{
		if (A) A->PowerDown(Tube);
		// the low beep of 02:13 and the small one over it, as at SARO's :16 (in the head: this clerk's only)
		if (A && bSelf) { A->Beep(52, 2.8f, .09f, 0, TEXT("sine")); A->Beep(1046, .05f, .035f, 0, TEXT("sine")); }
		// sparks out of the tube overhead (S1 TrueForm's), not for a near miss
		if (Current != EKind::Near)
		{
			if (UNiagaraComponent* C = Sparks.Get())
			{
				const S47FxPass::ETier Tier = S47FxPass::Tier(M);
				C->SetWorldLocation(TubeUE);
				C->SetVariableInt(TEXT("User.SparkCount"), Tier == S47FxPass::ETier::Low ? 20 : Current == EKind::Taken ? 70 : 45);
				C->SetVariableLinearColor(TEXT("User.SparkColor"), FLinearColor(.85f, .86f, 1.f));
				C->SetVariableVec3(TEXT("User.Direction"), FVector(.15, -.1, -1.));
				C->SetVariableFloat(TEXT("User.GroundZ"), float(-(TubeUE.Z - Floor * 100.)));
				C->SetVisibility(true); C->Activate(true);
			}
		}
	}
	else if (S == TEXT("pillar"))
	{
		if (A && bSelf && Current == EKind::Grab) A->Gasp();
	}
	else if (S == TEXT("cut"))
	{
		// SARO's :40: the click K3 made, and the sound is gone (the bed and the tone cut, not faded)
		if (A && bSelf)
		{
			FS47Sound O; O.Gain = .75f; O.Rate = .62f; A->Sfx(A->Or(TEXT("rack_switch"), TEXT("switch")), O);
			FS47Sound Th; Th.Gain = .32f; Th.Rate = 1.4f; Th.When = .03f; A->Sfx(TEXT("thudSoft"), Th);
		}
		Bed.Stop(0); Bed = FS47Pressure();
		ToneOff();
	}
	else if (S == TEXT("release"))
	{
		if (A && Current != EKind::Near) A->PowerUp(Tube);
	}
}

void FS47MidnightTakeFx::Step(double Dt)
{
	if (!bLive)
	{
		if (HoldLeft > 0) HoldLeft = FMath::Max(0.0, HoldLeft - FMath::Max(0.0, Dt));
		// (a white left over a taking whose closing sheet never came: given back after a second)
		if (WhiteLeft > 0 && (WhiteLeft -= FMath::Max(0.0, Dt)) <= 0) RestoreScreen();
		return;
	}
	if (!STFL::CanTouch(M) || !M->Player || !S47MidnightTakeFx::On()) { Settle(); return; }
	if (!FMath::IsFinite(Dt) || Dt <= 0) return;
	Dt = FMath::Min(Dt, .1);
	T += Dt; Clock += Dt;
	const S47MidnightTakeFx::FLook L = S47MidnightTakeFx::LookAt(Current, T, S47MidnightTakeFx::Scale(), bCalm);
	if (StageNow != L.Stage && T < S47MidnightTakeFx::Length(Current)) Beat(L.Stage);
	Apply(L, Dt);
	if (bSelf) Screen(L);
	Sounds(L, Dt);
	PeakBleach = FMath::Max(PeakBleach, L.Bleach);
	if (T >= S47MidnightTakeFx::Length(Current)) Release(Current == S47MidnightTakeFx::EKind::Taken);
}

void FS47MidnightTakeFx::Apply(const S47MidnightTakeFx::FLook& L, double Dt)
{
	using namespace S47MidnightTakeFx;
	AS47Web* W = M->Web.Get();
	AS47Walker* P = M->Player.Get();
	const S47FxPass::ETier Tier = S47FxPass::Tier(M);
	// the back rooms' own lamps, their glass and the battery heads
	if (Rooms) Rooms->TakeLights(L.Lights, L.bBattery);
	// the craft over the ceiling: its beam down onto the clerk, the cone in its pocket of air, the dust and the kick at the feet
	if (Lift && bLiftReady)
	{
		if (L.Beam > .002)
		{
			FS47FxUfoLift::FFrame F;
			// indoors the craft is just under the ceiling with no rim (bIndoor): nothing of it over the roof, no light through the walls
			F.BellyUE = S47Three::ToUE(At.X, bOpenSky ? Ceiling : Ceiling - .02, At.Y);
			F.GroundUE = S47Three::ToUE(At.X, Floor + .02, At.Y);
			F.EyeUE = P->EyeUE();
			F.WidthM = bOpenSky ? 7. : 2.2; F.bIndoor = !bOpenSky; F.RadiusM = bOpenSky ? 3. : 1.1; F.OuterDeg = bOpenSky ? 14. : 24.;
			F.Opacity = L.Beam; F.Beam = L.Beam; F.NearWhite = .85; F.Seconds = Clock;
			F.Light = STFL::TakeCold; F.Lamp = STFL::TakeViolet;
			F.bLowFx = Tier == S47FxPass::ETier::Low; F.bCalm = bCalm; F.bFog = W->GetGraphicsSettings().Fog > 0; F.Tier = Tier;
			Lift->Frame(F);
		}
		else if (Lift->Shown()) Lift->Hide();
	}
	// the key: straight down onto the clerk from just under the ceiling, its slow pulse going violet
	if (USpotLightComponent* K = KeyLight.Get())
	{
		const double Cd = Tier == S47FxPass::ETier::Low ? 0. : L.Key * STFL::KeyCandela; // (unshadowed on Low it would light the shop)
		if (Cd > .5)
		{
			const double Y = bOpenSky ? Floor + 4.5 : FMath::Min(Ceiling - .12, Floor + 2.45);
			K->SetWorldLocationAndRotation(S47Three::ToUE(At.X, Y, At.Y), FRotator(-90., 0., 0.));
			K->SetLightColor(FMath::Lerp(STFL::TakeCold, STFL::TakeViolet, float(.5 + .5 * FMath::Sin(Clock * 4.4))));
			K->SetIntensity(float(Cd));
			if (!K->IsVisible()) K->SetVisibility(true);
		}
		else if (K->IsVisible()) { K->SetIntensity(0); K->SetVisibility(false); }
	}
	// the doorway it came through: the same light behind it, pouring in past the hunter
	if (UPointLightComponent* D = DoorLight.Get())
	{
		const double Cd = Door != INDEX_NONE && Tier != S47FxPass::ETier::Low ? L.Door * STFL::DoorCandela : 0.;
		if (Cd > .5)
		{
			FVector2D Out, In;
			FS47MidnightBackrooms::HunterStands(Door, Out, In);
			const FVector2D Away = (Out - In).GetSafeNormal();
			const FVector2D Spot = Out + Away * .9;
			D->SetWorldLocation(S47Three::ToUE(Spot.X, Floor + 1.4, Spot.Y));
			D->SetLightColor(STFL::TakeCold);
			D->SetIntensity(float(Cd));
			if (!D->IsVisible()) D->SetVisibility(true);
		}
		else if (D->IsVisible()) { D->SetIntensity(0); D->SetVisibility(false); }
	}
	// the loose things: up off what they stand on, turning a little and rattling
	for (const FLoose& X : Loose)
	{
		UStaticMeshComponent* C = X.C.Get();
		if (!C) continue;
		const double K = L.Lift;
		const FVector Off(0, 0, K * X.Up + K * 1.4 * FMath::Sin(Clock * X.Freq + X.Phase));
		const FRotator Turn(K * 3. * FMath::Sin(Clock * X.Freq * 1.3 + X.Phase), K * 14. * FMath::Sin(Clock * .9 + X.Phase), K * 3. * FMath::Cos(Clock * X.Freq * .8 + X.Phase));
		C->SetWorldLocationAndRotation(X.Was.GetLocation() + Off, (X.Was.GetRotation() * Turn.Quaternion()), false, nullptr, ETeleportType::TeleportPhysics);
	}
	if (!bSelf || !P) return;
	// heavy hand-held: the walker's own shake held up (it leaves it out with head motion off)
	if (P->bHeadMotion && L.Shake > 0) P->Shake = FMath::Max(P->Shake, L.Shake);
	// the slow push in (the field of view only; the look stays the player's), tried until the view is free (a gore snap may hold it)
	const double Fov = PushFov(Current);
	if (!bPushed && Fov > 0 && T >= StrobeAt(Current) && T < EndAt(Current) && (PushTry -= Dt) <= 0)
	{
		PushTry = .25;
		if (!Push) Push = MakeShared<FS47CameraMoment>(M);
		FS47CameraSnap S;
		S.At = Three(Floor + 1.5); S.bNoTurn = true; S.Fov = Fov; S.Shake = 0;
		S.In = FMath::Max(.3, PillarAt(Current) - T + .3); S.Out = Current == EKind::Taken ? .3 : .8;
		// (a taking holds it through the white to the cut; a grab lets go as its pillar does)
		S.Hold = FMath::Max(.1, (Current == EKind::Taken ? Length(Current) : EndAt(Current)) - PillarAt(Current));
		const double Whole = S.In + S.Hold + S.Out;
		if (Whole > S47CameraMoment::MostSeconds) S.Hold = FMath::Max(0.0, S.Hold - (Whole - S47CameraMoment::MostSeconds));
		FString Why;
		bPushed = Push->Start(S, Why);
		if (!bPushed) UE_LOG(LogS47TakeFx, Verbose, TEXT("S47 Midnight take fx: push waits: %s"), *Why);
	}
}

void FS47MidnightTakeFx::Screen(const S47MidnightTakeFx::FLook& L)
{
	AS47Walker* P = M ? M->Player.Get() : nullptr;
	UCameraComponent* Cam = P ? P->FindComponentByClass<UCameraComponent>() : nullptr;
	if (!Cam) return;
	const bool bAny = L.Fringe > .01 || L.Grain > .05 || L.Bleach > .001;
	if (!bAny) { RestoreScreen(); return; }
	FPostProcessSettings& S = Cam->PostProcessSettings;
	if (!bPost)
	{
		// (S2 GORE writes the vignette and the tint; these three are nobody else's on the walker's camera)
		bPost = true;
		bWasFringe = S.bOverride_SceneFringeIntensity != 0; WasFringe = S.SceneFringeIntensity;
		bWasGrain = S.bOverride_FilmGrainIntensity != 0; WasGrain = S.FilmGrainIntensity;
		bWasOffset = S.bOverride_ColorOffset != 0; WasOffset = S.ColorOffset;
	}
	S.bOverride_SceneFringeIntensity = true; S.SceneFringeIntensity = (bWasFringe ? WasFringe : 0.f) + float(L.Fringe);
	if (L.Grain > .05) { S.bOverride_FilmGrainIntensity = true; S.FilmGrainIntensity = FMath::Max(bWasGrain ? WasGrain : 0.f, float(L.Grain)); }
	else { S.bOverride_FilmGrainIntensity = bWasGrain; S.FilmGrainIntensity = WasGrain; }
	// the white: an offset in the grade, so even the black goes (cold, as SARO's light from above)
	const double B = FMath::Clamp(L.Bleach, 0.0, 1.0);
	if (B > .001) { S.bOverride_ColorOffset = true; S.ColorOffset = (bWasOffset ? WasOffset : FVector4(0, 0, 0, 0)) + FVector4(2.8 * B, 2.9 * B, 3.2 * B, 0); }
	else { S.bOverride_ColorOffset = bWasOffset; S.ColorOffset = WasOffset; }
}

void FS47MidnightTakeFx::RestoreScreen()
{
	WhiteLeft = 0;
	if (!bPost) return;
	bPost = false;
	AS47Walker* P = STFL::CanTouch(M) ? M->Player.Get() : nullptr;
	UCameraComponent* Cam = P ? P->FindComponentByClass<UCameraComponent>() : nullptr;
	if (!Cam) return;
	FPostProcessSettings& S = Cam->PostProcessSettings;
	S.bOverride_SceneFringeIntensity = bWasFringe; S.SceneFringeIntensity = WasFringe;
	S.bOverride_FilmGrainIntensity = bWasGrain; S.FilmGrainIntensity = WasGrain;
	S.bOverride_ColorOffset = bWasOffset; S.ColorOffset = WasOffset;
}

void FS47MidnightTakeFx::Sounds(const S47MidnightTakeFx::FLook& L, double Dt)
{
	US47Audio* A = M ? M->Audio.Get() : nullptr;
	if (!A) return;
	// the loose things rattle where they hang (placed: heard from outside too)
	if (L.Lift > .3 && !Loose.IsEmpty() && (RattleIn -= Dt) <= 0)
	{
		const uint32 Seed = uint32(Clock * 1000.);
		const FLoose& X = Loose[int32(Seed % uint32(Loose.Num()))];
		if (const UStaticMeshComponent* C = X.C.Get())
		{
			FS47Sound O; O.Gain = float(.14 + .14 * FMath::Min(1.0, L.Lift)); O.Rate = float(.8 + .5 * STFL::Unit(Seed, 5)); O.At = S47Three::ToThree(C->GetComponentLocation());
			A->Sfx(TEXT("metalTap"), O);
		}
		RattleIn = .22 + .3 * STFL::Unit(Seed, 6);
	}
	if (!bSelf) return;
	// SARO's tone under it all, and its bought pressure bed (in the head: this clerk's only)
	if (L.Drone > .001 && !ToneGain) ToneOn();
	if (ToneGain) ToneGain->Gain.SetValue(float(L.Drone > .001 ? .08 + .22 * L.Drone : 0.));
	if (L.Bed > .001 && !Bed && !bBedTried) { bBedTried = true; Bed = A->Pressure(); } // (unset without the bought file: the tone alone, as at SARO)
	if (Bed) Bed.Gain->Gain.SetValue(float(FMath::Min(.3 * L.Bed, .5)));
}

void FS47MidnightTakeFx::ToneOn()
{
	// FS47Abduction::ToneOn's tone (story/abduction.ts): 37, 52.5 and 74 Hz under a 160 Hz low-pass
	US47Audio* A = M ? M->Audio.Get() : nullptr;
	const TSharedPtr<FS47AudioContext> Ctx = A ? A->Ctx : nullptr;
	if (!Ctx || !A->SfxBus) return;
	FS47AudioContext::FBatch Bt(*Ctx);
	const TSharedRef<FS47GainNode> G = Ctx->CreateGain(); G->Gain.SetValue(0);
	const TSharedRef<FS47BiquadFilterNode> Lp = Ctx->CreateBiquadFilter(); Lp->SetType(TEXT("lowpass")); Lp->Frequency.SetValue(160);
	ToneOsc.Reset();
	for (const double F : { 37.0, 52.5, 74.0 }) { const TSharedRef<FS47OscillatorNode> X = Ctx->CreateOscillator(); X->Frequency.SetValue(F); X->Connect(Lp); X->Start(); ToneOsc.Add(X); }
	Lp->Connect(G); G->Connect(A->SfxBus);
	ToneGain = G;
}

void FS47MidnightTakeFx::ToneOff()
{
	if (!ToneGain) return;
	US47Audio* A = M ? M->Audio.Get() : nullptr;
	if (A && A->Ctx)
	{
		FS47AudioContext::FBatch Bt(*A->Ctx);
		for (const TSharedPtr<FS47OscillatorNode>& X : ToneOsc) if (X) X->Stop();
		ToneGain->Disconnect();
	}
	ToneOsc.Reset(); ToneGain.Reset();
}

void FS47MidnightTakeFx::Release(bool bTaken)
{
	using namespace S47MidnightTakeFx;
	bLive = false;
	// everything in the world back as it was (under the white, for a taking)
	if (Rooms) Rooms->TakeLights(1., false);
	for (const FLoose& X : Loose) if (UStaticMeshComponent* C = X.C.Get()) C->SetWorldTransform(X.Was, false, nullptr, ETeleportType::TeleportPhysics);
	Loose.Reset();
	if (Lift) Lift->Hide();
	if (USpotLightComponent* K = KeyLight.Get()) { K->SetIntensity(0); K->SetVisibility(false); }
	if (UPointLightComponent* D = DoorLight.Get()) { D->SetIntensity(0); D->SetVisibility(false); }
	if (UNiagaraComponent* C = Sparks.Get()) { C->DeactivateImmediate(); C->SetVisibility(false); } // (kept for the next take)
	ToneOff();
	if (bTaken)
	{
		// the white stays until the closing sheet takes the screen (Settle); the shift waits a moment past the cut for it
		Bed.Stop(0); Bed = FS47Pressure();
		if (Push) Push->Stop();
		bCut = true; HoldLeft = .3; WhiteLeft = bPost ? 1.5 : 0;
	}
	else
	{
		Bed.Stop(1.2f); Bed = FS47Pressure();
		RestoreScreen();
	}
	UE_LOG(LogS47TakeFx, Display, TEXT("S47 Midnight take fx: end %s at %.2f s, stages %s, peak white %.2f"), KindId(Current), T, *Stages, PeakBleach);
}

void FS47MidnightTakeFx::Settle()
{
	if (!bLive && !bPost && HoldLeft <= 0) return;
	if (!STFL::CanTouch(M)) { bLive = bPost = false; HoldLeft = WhiteLeft = 0; return; }
	if (bLive)
	{
		Release(false);
		UE_LOG(LogS47TakeFx, Display, TEXT("S47 Midnight take fx: settled (a paper or the night's end)"));
	}
	if (Push) Push->Stop();
	Bed.Stop(0); Bed = FS47Pressure();
	ToneOff();
	RestoreScreen();
	HoldLeft = 0;
}
