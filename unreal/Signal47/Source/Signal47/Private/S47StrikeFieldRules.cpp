#include "S47StrikeField.h"
#include "S47Dossier.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

// STRIKE-FIELD-20261116: the field's pure rules (S47StrikeField.h): where it is, when storms come, where they strike, the danger's
// warnings and the words. No world: the same for a seed and a day whatever is loaded.

namespace
{
	double Roll(int32 Seed, int32 Day, uint32 Salt)
	{
		uint32 H = uint32(Seed) * 2654435761u ^ uint32(Day) * 2246822519u ^ (Salt + 7u) * 3266489917u;
		H ^= H >> 15; H *= 2246822519u; H ^= H >> 13; H *= 3266489917u; H ^= H >> 16;
		return double(H) / 4294967296.;
	}
	double DistToRect(double X, double Z)
	{
		const double Dx = FMath::Max3(S47StrikeField::X0 - X, 0.0, X - S47StrikeField::X1);
		const double Dz = FMath::Max3(S47StrikeField::Z0 - Z, 0.0, Z - S47StrikeField::Z1);
		return FMath::Sqrt(Dx * Dx + Dz * Dz);
	}
	bool FarFromPeople(double X, double Z)
	{
		using namespace S47StrikeField;
		return FVector2D(X - SaroX, Z - SaroZ).Size() >= KeepAwayM && FVector2D(X - TownX, Z - TownZ).Size() >= KeepAwayM;
	}
}

namespace S47StrikeField
{
bool On()
{
	static const bool bOn = FParse::Param(FCommandLine::Get(), TEXT("S47StrikeField"));
	return bOn;
}

bool InField(double X, double Z, double Grow)
{
	return X >= X0 - Grow && X <= X1 + Grow && Z >= Z0 - Grow && Z <= Z1 + Grow;
}

double FieldK(double X, double Z, double Reach)
{
	const double D = DistToRect(X, Z);
	return D <= 0 ? 1.0 : FMath::Clamp(1.0 - D / FMath::Max(1.0, Reach), 0.0, 1.0);
}

TArray<FStorm> Plan(int32 Seed, int32 CalendarDay)
{
	// about two days in three have a storm over the field, one day in five two; the first in the afternoon (13:00 to 17:30), a second
	// in the evening or the night after it has passed (19:00 to 23:30)
	TArray<FStorm> Out;
	const double A = Roll(Seed, CalendarDay, 1);
	const int32 Count = A < .33 ? 0 : A < .8 ? 1 : 2;
	const double DayStart = double(CalendarDay) * 86400.;
	for (int32 I = 0; I < Count; ++I)
	{
		FStorm S; S.Day = CalendarDay; S.Index = I;
		const double R = Roll(Seed, CalendarDay, 10 + I);
		const double Hour = I == 0 ? 13.0 + R * 4.5 : 19.0 + R * 4.5;
		S.Start = DayStart + Hour * 3600.;
		// game seconds: half an hour to forty-five minutes of gathering, an hour to an hour and three quarters of strikes, twenty to
		// thirty minutes moving off (one to two, four to seven and one minute at the table by day)
		S.Build = 1800 + Roll(Seed, CalendarDay, 20 + I) * 900;
		S.Peak = 3600 + Roll(Seed, CalendarDay, 30 + I) * 2700;
		S.Fade = 1200 + Roll(Seed, CalendarDay, 40 + I) * 600;
		if (Out.Num() && S.Start < Out.Last().End() + 1800) S.Start = Out.Last().End() + 1800;
		Out.Add(S);
	}
	return Out;
}

EPhase PhaseAt(const FStorm& S, double Clock, double& OutK)
{
	OutK = 0;
	if (Clock < S.Start || Clock >= S.End()) return EPhase::None;
	if (Clock < S.PeakAt()) { OutK = FMath::SmoothStep(0.0, 1.0, (Clock - S.Start) / FMath::Max(1.0, S.Build)); return EPhase::Build; }
	if (Clock < S.PeakEnd()) { OutK = 1; return EPhase::Peak; }
	OutK = 1.0 - FMath::SmoothStep(0.0, 1.0, (Clock - S.PeakEnd()) / FMath::Max(1.0, S.Fade));
	return EPhase::Fade;
}

TArray<FStrike> Strikes(const FStorm& S, int32 Seed)
{
	TArray<FStrike> Out;
	FRandomStream Rs(int32(uint32(Seed) * 31u + uint32(S.Day) * 977u + uint32(S.Index) * 7919u + (S.bForced ? 104729u : 0u)));
	auto Place = [&Rs](FStrike& K, double EdgeChance)
	{
		for (int32 Try = 0; Try < 8; ++Try)
		{
			if (Rs.FRand() < EdgeChance)
			{
				// just past an edge, up to 150 m out
				const int32 Side = Rs.RandRange(0, 3);
				const double Out = 10 + Rs.FRand() * 140;
				K.X = Side == 0 ? X0 - Out : Side == 1 ? X1 + Out : FMath::Lerp(X0, X1, Rs.FRand());
				K.Z = Side == 2 ? Z0 - Out : Side == 3 ? Z1 + Out : FMath::Lerp(Z0, Z1, Rs.FRand());
			}
			else
			{
				// more of them toward the middle: the mean of two rolls each way
				K.X = FMath::Lerp(X0, X1, (Rs.FRand() + Rs.FRand()) * .5);
				K.Z = FMath::Lerp(Z0, Z1, (Rs.FRand() + Rs.FRand()) * .5);
			}
			if (FarFromPeople(K.X, K.Z)) return true;
		}
		K.X = CX; K.Z = CZ;
		return true;
	};
	// the build: a stroke or two in the last third of it, inside the cloud's middle
	for (int32 I = 0, N = 1 + Rs.RandRange(0, 1); I < N; ++I)
	{
		FStrike K; K.Phase = EPhase::Build; K.At = 30 + 40 * Rs.FRand(); K.Power = .6 + .3 * Rs.FRand(); K.Branches = 2 + Rs.RandRange(0, 2); K.Shape = uint32(Rs.GetUnsignedInt());
		Place(K, 0); Out.Add(K);
	}
	// the peak: runs of 3 to 7, a few seconds apart, then a pause
	double T = 2 + Rs.FRand() * 4;
	while (T < PeakRealS && Out.Num() < 400)
	{
		const int32 Run = 3 + Rs.RandRange(0, 4);
		for (int32 I = 0; I < Run && T < PeakRealS; ++I)
		{
			FStrike K; K.Phase = EPhase::Peak; K.At = T; K.Power = .75 + .25 * Rs.FRand(); K.Branches = 3 + Rs.RandRange(0, 3); K.Shape = uint32(Rs.GetUnsignedInt());
			Place(K, .04); Out.Add(K);
			T += .3 + Rs.FRand() * 2.2;
		}
		T += 15 + Rs.FRand() * 25;
	}
	// moving off: one or two more
	for (int32 I = 0, N = Rs.RandRange(1, 2); I < N; ++I)
	{
		FStrike K; K.Phase = EPhase::Fade; K.At = 4 + 20 * Rs.FRand(); K.Power = .55 + .3 * Rs.FRand(); K.Branches = 2 + Rs.RandRange(0, 2); K.Shape = uint32(Rs.GetUnsignedInt());
		Place(K, .1); Out.Add(K);
	}
	Out.StableSort([](const FStrike& A, const FStrike& B) { return A.Phase != B.Phase ? int32(A.Phase) < int32(B.Phase) : A.At < B.At; });
	return Out;
}

double ThunderLoud(double Metres)
{
	return FMath::Clamp(1.0 - FMath::Max(0.0, Metres) / 9000.0, 0.0, 1.0) * .75 + .25 * FMath::Clamp(1.0 - Metres / 14000.0, 0.0, 1.0);
}

void StepDanger(FDanger& D, bool bExposed, EPhase Phase, double Dt)
{
	// the charge climbs only out in the field on foot while the storm is at its strongest (a little in its build's end), and drops
	// fast in the truck or outside; the stages only go up one at a time, so the hair always comes before the buzz before a strike
	const double Gain = !bExposed ? 0.0 : Phase == EPhase::Peak ? 1.0 : Phase == EPhase::Build ? .35 : Phase == EPhase::Fade ? .2 : 0.0;
	// (capped, so a long stay out there does not leave a long tail of danger behind it)
	D.Charge = Gain > 0 ? FMath::Min(ChargeCap, D.Charge + Dt * Gain) : FMath::Max(0.0, D.Charge - Dt * 3);
	int32 Want = D.Charge >= DrawnAt ? 3 : D.Charge >= BuzzAt ? 2 : D.Charge >= HairAt ? 1 : 0;
	if (Want > D.Stage + 1) Want = D.Stage + 1;
	if (Want >= 1) D.bWarnedHair = true;
	if (Want >= 2 && D.bWarnedHair) D.bWarnedBuzz = true; else if (Want >= 2) Want = 1;
	if (Want >= 3 && !D.bWarnedBuzz) Want = 2;
	D.Stage = Want;
	if (D.Stage == 0 && D.Charge <= 0) { D.bWarnedHair = false; D.bWarnedBuzz = false; }
	D.Buzz = FMath::Clamp((D.Charge - HairAt) / (DrawnAt - HairAt), 0.0, 1.0);
}

TArray<FString> Words()
{
	return {
		Title(),
		TEXT("TAFOYA SECTION. NO HUNTING. KEEP GATE SHUT."),
		TEXT("My hair is standing up. Get off the open ground."),
		TEXT("The air is buzzing. Everything metal on me is humming."),
		TEXT("Too close. I can't see. My ears are ringing."),
		TEXT("The flashlight won't come on. The walkie is dead too."),
		TEXT("The truck took it. Just the light and the noise."),
		TEXT("Fused sand from a strike. A glassy tube, rough outside, smooth inside."),
		TEXT("Nothing out here to draw it. No fence, no tower, no tree. It keeps coming down here anyway."),
		TEXT("The needle won't settle out here."),
		TEXT("Storm building over Tafoya Flat."),
		TEXT("Lightning over Tafoya Flat."),
		TEXT("A strike, close."),
		TEXT("Scorched brush where it came down."),
		TEXT("The old Tafoya section: flat sagebrush, no stock on it, a gate post and nothing else."),
		TEXT("Something glints in the burnt patch."),
	};
}

bool SelfTest(TArray<FString>& Lines)
{
	bool bAll = true;
	auto Check = [&](bool bOk, const FString& What) { Lines.Add(FString::Printf(TEXT("%s strike field: %s"), bOk ? TEXT("PASS") : TEXT("FAIL"), *What)); bAll &= bOk; };

	// the place: flat land far from SARO and town, inside the rim
	Check(FVector2D(CX - SaroX, CZ - SaroZ).Size() > 1500 && FVector2D(CX - TownX, CZ - TownZ).Size() > 2000 && X0 > -2950 && X1 < 2250 && Z0 > -2650 && Z1 < 4350,
		FString::Printf(TEXT("the field (%.0f x %.0f m) is %.0f m from SARO and %.0f m from town, inside the rim"), X1 - X0, Z1 - Z0,
			FVector2D(CX - SaroX, CZ - SaroZ).Size(), FVector2D(CX - TownX, CZ - TownZ).Size()));

	// planning: frequency inside against outside, never near SARO or town, never two storms at once, every storm on its day
	int32 Storms = 0, In = 0, Edge = 0, Near = 0, Overlap = 0, OffDay = 0; double PeakHours = 0;
	for (int32 Seed : { 11, 4242, 90017 })
		for (int32 Day = 1; Day <= 40; ++Day)
		{
			const TArray<FStorm> P = Plan(Seed, Day);
			for (int32 I = 0; I < P.Num(); ++I)
			{
				++Storms; PeakHours += P[I].Peak / 3600.;
				if (I > 0 && P[I].Start < P[I - 1].End()) ++Overlap;
				if (P[I].Start < Day * 86400. || P[I].Start >= (Day + 1) * 86400.) ++OffDay;
				const double PeakReal = P[I].Peak / 26.;
				for (const FStrike& K : Strikes(P[I], Seed))
				{
					if (K.Phase == EPhase::Peak && K.At > PeakReal) continue;
					if (InField(K.X, K.Z)) ++In; else ++Edge;
					if (!FarFromPeople(K.X, K.Z)) ++Near;
				}
			}
		}
	const double AreaKm2 = (X1 - X0) * (Z1 - Z0) / 1e6;
	const double FieldRate = In / FMath::Max(1e-6, AreaKm2 * PeakHours);
	Check(Storms > 60 && Storms < 150 && Overlap == 0 && OffDay == 0, FString::Printf(TEXT("%d storms in 120 days, none overlapping, all on their day"), Storms));
	Check(Near == 0, TEXT("no strike within 1.2 km of SARO or the town"));
	Check(Edge * 10 < In && FieldRate > 100 * ElsewherePerKm2Hour, FString::Printf(TEXT("%d strikes in the field, %d just outside; %.1f per km2 per storm-hour against %.2f elsewhere"), In, Edge, FieldRate, ElsewherePerKm2Hour));
	{
		const TArray<FStorm> P = Plan(4242, 9), Q = Plan(4242, 9);
		bool bSame = P.Num() == Q.Num();
		for (int32 I = 0; bSame && I < P.Num(); ++I) bSame = P[I].Start == Q[I].Start && Strikes(P[I], 4242).Num() == Strikes(Q[I], 4242).Num();
		Check(bSame, TEXT("the same seed and day give the same storms and strikes"));
	}
	{
		// runs: strikes come in groups with long pauses between
		FStorm S; S.Start = 100000; S.Build = 1800; S.Peak = 4800; S.Fade = 1200;
		const TArray<FStrike> K = Strikes(S, 7);
		int32 Long = 0, Short = 0, InFirst = 0; bool bOrder = true;
		for (int32 I = 1; I < K.Num(); ++I)
		{
			bOrder &= int32(K[I].Phase) > int32(K[I - 1].Phase) || (K[I].Phase == K[I - 1].Phase && K[I].At >= K[I - 1].At);
			if (K[I].Phase != EPhase::Peak || K[I - 1].Phase != EPhase::Peak) continue;
			const double G = K[I].At - K[I - 1].At;
			if (G > 12) ++Long; else if (G < 3) ++Short;
			if (K[I].At < 180) ++InFirst;
		}
		Check(bOrder && Short > 2 * Long && Long >= 15 && InFirst >= 12, FString::Printf(TEXT("%d strikes planned for one storm, %d in its first three minutes, %d quick follow-ons, %d pauses"), K.Num(), InFirst, Short, Long));
		double Kk = 0;
		Check(PhaseAt(S, S.Start - 1, Kk) == EPhase::None && PhaseAt(S, S.Start + 300, Kk) == EPhase::Build && Kk > 0 && Kk < 1 && PhaseAt(S, S.PeakAt() + 5, Kk) == EPhase::Peak && Kk == 1
			&& PhaseAt(S, S.PeakEnd() + 10, Kk) == EPhase::Fade && PhaseAt(S, S.End(), Kk) == EPhase::None, TEXT("build, peak, fade, gone"));
	}

	// thunder after the light by the distance
	Check(FMath::IsNearlyEqual(ThunderDelay(343), 1.0) && FMath::IsNearlyEqual(ThunderDelay(1715), 5.0) && ThunderDelay(-5) == 0 && ThunderLoud(50) > ThunderLoud(3000) && ThunderLoud(20000) >= 0,
		TEXT("thunder 1 s per 343 m (5 s at 1.7 km), louder near"));

	// the danger: never a near strike without both warnings first, never in the truck, never at once
	{
		FDanger D; double T = 0; bool bEarly = false; double FirstHair = -1, FirstBuzz = -1, Drawn = -1;
		for (; T < 30; T += .1)
		{
			StepDanger(D, true, EPhase::Peak, .1);
			if (D.Stage >= 1 && FirstHair < 0) FirstHair = T;
			if (D.Stage >= 2 && FirstBuzz < 0) FirstBuzz = T;
			if (MayStrikeNear(D) && Drawn < 0) Drawn = T;
			if (MayStrikeNear(D) && (!D.bWarnedHair || !D.bWarnedBuzz)) bEarly = true;
		}
		FDanger Car; for (double U = 0; U < 60; U += .1) StepDanger(Car, false, EPhase::Peak, .1);
		Check(!bEarly && FirstHair > 0 && FirstBuzz > FirstHair + 2 && Drawn > FirstBuzz + 4 && Car.Stage == 0 && !MayStrikeNear(Car),
			FString::Printf(TEXT("hair at %.1f s, buzz at %.1f s, a strike may come near from %.1f s; the truck never"), FirstHair, FirstBuzz, Drawn));
		// a long stay (five minutes at the peak) still leaves nothing five seconds after stepping out
		for (int32 I = 0; I < 2700; ++I) StepDanger(D, true, EPhase::Peak, .1);
		const double Held = D.Charge;
		for (int32 I = 0; I < 50; ++I) StepDanger(D, false, EPhase::Peak, .1);
		Check(D.Stage == 0 && D.Charge == 0 && Held <= ChargeCap, FString::Printf(TEXT("out of the field the charge drains in seconds (%.1f after five minutes, 0 five seconds out)"), Held));
	}

	// the words
	{
		const FString Bad = S47Dossier::LintWords(Words());
		Check(Bad.IsEmpty(), Bad.IsEmpty() ? TEXT("the words pass the lint") : Bad);
	}
	return bAll;
}
}
