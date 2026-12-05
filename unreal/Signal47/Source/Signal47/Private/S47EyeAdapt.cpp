// LIGHT-EYE-20261203: see S47EyeAdapt.h.
#include "S47EyeAdapt.h"

double S47EyeAdapt::DarkWanted(double Night, double Outdoors, double RoomLit)
{
	auto Unit = [](double V) { return FMath::Clamp(FMath::IsFinite(V) ? V : 0.0, 0.0, 1.0); };
	const double N = Unit(Night), O = Unit(Outdoors), L = Unit(RoomLit);
	// out in the open at night it is dark; under a roof as dark as the room's lamps leave it
	return N * (O + (1 - O) * (1 - L));
}

double S47EyeAdapt::ScarOf(int32 TakenOn, int32 Night, double HandsFloor)
{
	double Win = 0;
	if (TakenOn > 0 && Night >= TakenOn) { const int32 D = Night - TakenOn; Win = D <= 1 ? 1.0 : (D == 2 ? .5 : 0.0); }
	const double Hands = FMath::Clamp(FMath::IsFinite(HandsFloor) ? HandsFloor / .4 : 0.0, 0.0, 1.0);
	return FMath::Max(Win, Hands);
}

S47EyeAdapt::FTune S47EyeAdapt::Scarred(const FTune& T, double Scar)
{
	Scar = FMath::Clamp(FMath::IsFinite(Scar) ? Scar : 0.0, 0.0, 1.0);
	if (Scar <= 0) return T;
	FTune R = T;
	R.DarkSecs = FMath::Min(20.0, T.DarkSecs * (1 + 2 * Scar));
	R.DarkEv = FMath::Min(3.0, T.DarkEv + 1.0 * Scar);
	R.GlareEv = FMath::Min(2.0, T.GlareEv + .7 * Scar);
	return R;
}

double S47EyeAdapt::EvOf(double Want, double Adapted, const FTune& T)
{
	if (!FMath::IsFinite(Want) || !FMath::IsFinite(Adapted)) return 0;
	const double D = Want - Adapted;
	if (D > 0) return -FMath::Max(0.0, T.DarkEv) * Ease(D);     // still opening: the scene darker
	if (D < 0) return FMath::Max(0.0, T.GlareEv) * Ease(-D);    // dazzled: the scene toward white
	return 0;
}

double S47EyeAdapt::Step(FEye& E, double Want, double Dt, const FTune& T)
{
	Want = FMath::Clamp(FMath::IsFinite(Want) ? Want : 0.0, 0.0, 1.0);
	if (E.Adapted < 0 || !FMath::IsFinite(E.Adapted) || !FMath::IsFinite(Dt) || Dt > .5) { E.Adapted = Want; return 0; }
	if (Dt > 0)
	{
		// at an even pace: the whole way into the dark in DarkSecs, into the light in GlareSecs; the curve's ease is in EvOf
		if (Want > E.Adapted) E.Adapted = FMath::Min(Want, E.Adapted + Dt / FMath::Max(.1, T.DarkSecs));
		else if (Want < E.Adapted) E.Adapted = FMath::Max(Want, E.Adapted - Dt / FMath::Max(.1, T.GlareSecs));
	}
	return EvOf(Want, E.Adapted, T);
}

bool S47EyeAdapt::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&](bool bCond, const TCHAR* What) { Lines.Add(FString::Printf(TEXT("%s eye adapt: %s"), bCond ? TEXT("ok") : TEXT("FAIL"), What)); bOk &= bCond; };
	Check(DarkWanted(0, 1, 0) == 0 && DarkWanted(0, 0, 0) == 0 && DarkWanted(1, 0, 1) == 0 && DarkWanted(1, 1, 1) == 1 && DarkWanted(1, 0, 0) == 1 && DarkWanted(.5, 1, 0) == .5,
		TEXT("dark only at night: the yard and a dark room dark, a lit room and the day not (LIGHT-EYE)"));
	const FTune T;
	// out of a lit room into the yard at night, at 60 frames a second
	{
		FEye E;
		Step(E, 0, 1.0 / 60, T);
		double At0 = 0, At3 = 0, Under = -1, At61 = 1;
		for (int32 I = 1; I <= 500; ++I)
		{
			const double Ev = Step(E, 1, 1.0 / 60, T), S = I / 60.0;
			if (I == 1) At0 = Ev;
			if (I == 180) At3 = Ev;
			if (Under < 0 && Ev > -.1) Under = S;
			if (I == 366) At61 = Ev;
		}
		Check(At0 <= -1.45 && At3 < -.3 && At3 > -1.2 && Under >= 4 && Under <= 8 && At61 == 0,
			TEXT("into the dark: about -1.5 EV at first, coming back over 4 to 8 s, adapted after 6 (LIGHT-EYE)"));
		// and back into the lit room: dazzled for a moment, settled in about a second
		double G0 = 0, G105 = 1;
		for (int32 I = 1; I <= 63; ++I) { const double Ev = Step(E, 0, 1.0 / 60, T); if (I == 1) G0 = Ev; if (I == 63) G105 = Ev; }
		Check(G0 > .95 && G0 <= 1 && G105 == 0, TEXT("into the light: over-exposed at first, settled in about a second (LIGHT-EYE)"));
	}
	// the same at 30 frames a second
	{
		FEye A, B;
		Step(A, 0, 1.0 / 60, T); Step(B, 0, 1.0 / 30, T);
		double EvA = 0, EvB = 0;
		for (int32 I = 0; I < 180; ++I) EvA = Step(A, 1, 1.0 / 60, T);
		for (int32 I = 0; I < 90; ++I) EvB = Step(B, 1, 1.0 / 30, T);
		Check(FMath::IsNearlyEqual(EvA, EvB, 1e-6), TEXT("the same curve at 30 and 60 frames a second (LIGHT-EYE)"));
	}
	// a first step and a jump: adapted at once (no flash on a load)
	{
		FEye E;
		const double First = Step(E, 1, 1.0 / 60, T);
		Step(E, 1, 1.0 / 60, T);
		const double Jump = Step(E, 0, 3.0, T);
		Check(First == 0 && Jump == 0 && E.Adapted == 0, TEXT("a first look and a load are adapted at once (LIGHT-EYE)"));
	}
	// a slow dusk is followed without a visible dip
	{
		FEye E; double Worst = 0;
		for (int32 I = 0; I <= 60 * 600; ++I) Worst = FMath::Min(Worst, Step(E, I / (60.0 * 600), 1.0 / 60, T));
		Check(Worst > -.01, TEXT("nightfall over minutes never shows (LIGHT-EYE)"));
	}
	// N-85: the eyes after the light
	{
		const FTune Same = Scarred(T, 0), Hurt = Scarred(T, 1);
		Check(Same.DarkSecs == T.DarkSecs && Same.DarkEv == T.DarkEv && Same.GlareEv == T.GlareEv && Same.GlareSecs == T.GlareSecs
			&& FMath::IsNearlyEqual(Hurt.DarkSecs, 18.0) && FMath::IsNearlyEqual(Hurt.DarkEv, 2.5) && FMath::IsNearlyEqual(Hurt.GlareEv, 1.7) && Hurt.DarkSecs <= 20 && Hurt.DarkEv <= 3 && Hurt.GlareEv <= 2 && Hurt.DarkEv > T.DarkEv && Hurt.GlareEv > T.GlareEv,
			TEXT("scar 0 is the same tune, scar 1 gives 18 s, 2.5 EV dark, 1.7 EV glare, inside the clamps (N-85)"));
		const FTune Wide = Scarred(FTune{ 20, 1, 3, 2 }, 1);
		Check(Wide.DarkSecs == 20 && Wide.DarkEv == 3 && Wide.GlareEv == 2, TEXT("the clamps hold at the top (N-85)"));
		FEye A, B; Step(A, 0, 1.0 / 60, T); Step(B, 0, 1.0 / 60, Hurt);
		double EvA = 0, EvB = 0;
		for (int32 I = 0; I < 360; ++I) { EvA = Step(A, 1, 1.0 / 60, T); EvB = Step(B, 1, 1.0 / 60, Hurt); }
		Check(EvB < -.5 && EvA > -.05, TEXT("6 s on: still dark with the scar (under -.5 EV), about adapted without (N-85)"));
		Check(ScarOf(0, 5, 0) == 0 && ScarOf(5, 5, 0) == 1 && ScarOf(5, 6, 0) == 1 && ScarOf(5, 7, 0) == .5 && ScarOf(5, 8, 0) == 0 && ScarOf(5, 4, 0) == 0
			&& ScarOf(0, 5, .4) == 1 && ScarOf(0, 5, .2) == .5 && ScarOf(0, 5, NAN) == 0, TEXT("the scar follows the nights since the taking and the hands' floor (N-85)"));
	}
	Check(DisplayGain(0) == 1 && DisplayGain(-1.5) < .7 && DisplayGain(-1.5) > .55 && DisplayGain(1) > 1.3, TEXT("an EV as a gain after the tone pass (LIGHT-EYE)"));
	Check(Ease(0) == 0 && Ease(1) == 1 && FMath::IsNearlyEqual(Ease(.5), .5), TEXT("the eased step (S47SaroDark's ADAPT curve) (LIGHT-EYE)"));
	return bOk;
}
