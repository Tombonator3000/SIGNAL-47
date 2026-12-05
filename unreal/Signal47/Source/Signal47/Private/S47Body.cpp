#include "S47Body.h"
#include "S47CameraKit.h"
#include "S47Freeform.h"
#include "S47PhotoLoop.h"
#include "HAL/IConsoleManager.h"

// N-62 HANDS-REMEMBER-20261205 (S47Body.h)
namespace S47BodyLocal
{
	TAutoConsoleVariable<int32> CvAftershake(TEXT("s47.body.Aftershake"), 1,
		TEXT("N-62 HANDS-REMEMBER-20261205: after a taking (the rest of that night and, smaller, the next) or a figure seen within 15 m (until the next sleep) the hands keep a tremor: the beam wavers, the viewfinder drifts, the STEADY needle is slower and lost now and then, the notebook's hand is unsteady. Coffee halves it for two hours; sleep takes it away. Saved with the aftermath. 0 = none, every place as before."));
	double Live = 0;
	constexpr double Day = 86400.;

	// The taking's part and the near meeting's part, apart (ShakeFloor takes the larger, Cause names it).
	void Parts(double Taken, double Clock, double Near, double SleptAt, double& OutTaken, double& OutNear, bool& bOutNext)
	{
		OutTaken = OutNear = 0; bOutNext = false;
		const auto Fin = [](double V) { return FMath::IsFinite(V) ? V : 0.; };
		Taken = Fin(Taken); Near = Fin(Near); SleptAt = Fin(SleptAt);
		if (Taken > 0 && Clock >= Taken)
		{
			const int32 TN = FS47FreeformSession::NightOf(Taken), N = FS47FreeformSession::NightOf(Clock);
			// the hands as they came back: from the taking until a real sleep, easing a little over the hours
			const double Fresh = SleptAt > Taken ? 0. : S47Body::TakenPeak * (1. - .3 * FMath::Clamp((Clock - Taken) / (10 * 3600.), 0., 1.));
			// the next night's dark (its 18:00) brings a smaller one back, whatever sleep came between; a sleep after that evening ends it
			const double Eve = (N - 1) * Day + 18 * 3600.;
			if (N == TN) OutTaken = Fresh;
			else if (N == TN + 1)
			{
				if (Clock < Eve) OutTaken = Fresh;
				else { OutTaken = SleptAt >= Eve ? 0. : S47Body::TakenNext; bOutNext = OutTaken > 0; }
			}
		}
		if (Near > 0 && Clock >= Near && Clock - Near < S47Body::NearHoldHours * 3600. && !(SleptAt > Near))
			OutNear = S47Body::NearLevel * (1. - .3 * FMath::Clamp((Clock - Near) / (6 * 3600.), 0., 1.));
	}
}

bool S47Body::On() { return S47BodyLocal::CvAftershake.GetValueOnAnyThread() != 0; }
double S47Body::Shake() { return On() ? S47BodyLocal::Live : 0.; }
void S47Body::SetShake(double Floor) { S47BodyLocal::Live = FMath::IsFinite(Floor) ? FMath::Clamp(Floor, 0., MostFloor) : 0.; }

double S47Body::ShakeFloor(bool bOn, double TakenClock, double Clock, double NearClock, double CoffeeUntil, double SleptAt)
{
	if (!bOn || !FMath::IsFinite(Clock)) return 0.;
	double T = 0, N = 0; bool bNext = false;
	S47BodyLocal::Parts(TakenClock, Clock, NearClock, SleptAt, T, N, bNext);
	double F = FMath::Max(T, N);
	// a cup within the last two hours halves it
	if (F > 0 && FMath::IsFinite(CoffeeUntil) && Clock < CoffeeUntil && CoffeeUntil - Clock <= CoffeeHours * 3600. + 1.) F *= .5;
	return FMath::Clamp(F, 0., MostFloor);
}

FString S47Body::Cause(double TakenClock, double Clock, double NearClock, double SleptAt)
{
	if (!FMath::IsFinite(Clock)) return FString();
	double T = 0, N = 0; bool bNext = false;
	S47BodyLocal::Parts(TakenClock, Clock, NearClock, SleptAt, T, N, bNext);
	if (T <= 0 && N <= 0) return FString();
	if (N > T) return TEXT("a figure near");
	const int32 TN = FS47FreeformSession::NightOf(TakenClock);
	return bNext ? FString::Printf(TEXT("the night after night %d"), TN) : FString::Printf(TEXT("taken night %d"), TN);
}

bool S47Body::NearMeeting(const FString& Kind, bool bSeen, double DistM)
{
	return bSeen && (Kind == TEXT("figure") || Kind == TEXT("cryptid")) && FMath::IsFinite(DistM) && DistM >= 0 && DistM <= NearM;
}

double S47Body::HandTremor(double Floor, double T)
{
	const double F = FMath::Clamp(FMath::IsFinite(Floor) ? Floor : 0., 0., MostFloor);
	if (F <= 0 || !FMath::IsFinite(T)) return 0.;
	// spells: a share of each five-and-a-half-second cycle, as big as the floor (under a third of it at the most), the cycle a little
	// uneven; the spell's hand over SteadyHand and under WalkHand, the calm one under SteadyHand
	constexpr double Cycle = 5.5;
	const double W = FMath::Max(0., T) + .8 * FMath::Sin(T * .37);
	const double Phase = FMath::Fmod(FMath::Max(0., W), Cycle) / Cycle;
	const double Share = F / MostFloor * .3;
	return Phase < Share ? .55 + .25 * F : .5 * F;
}

FString S47Body::LogLine(double Floor, const FString& Why)
{
	FString V = FString::Printf(TEXT("%.2f"), FMath::Clamp(FMath::IsFinite(Floor) ? Floor : 0., 0., 1.));
	if (V.StartsWith(TEXT("0."))) V.RightChopInline(1);
	return Floor > 0 ? FString::Printf(TEXT("S47: body: hands shaking %s (%s)"), *V, *Why) : FString::Printf(TEXT("S47: body: hands steady again (%s)"), *Why);
}

bool S47Body::SelfTest(TArray<FString>& Lines)
{
	using namespace S47BodyLocal;
	bool bOk = true;
	const auto Check = [&](bool bGood, const TCHAR* What) { Lines.Add(FString::Printf(TEXT("%s body: %s"), bGood ? TEXT("ok") : TEXT("FAIL"), What)); bOk &= bGood; };
	const auto At = [](int32 Night, double Hour) { return (Night - 1) * Day + Hour * 3600.; }; // Hour from 8 (night N's 08:00) to 32 (its last 08:00)
	// (a) the taking: biggest that night, smaller the next, nothing the night after
	{
		const double Taken = At(12, 26.);                 // night 12, 02:00
		const double Now = ShakeFloor(true, Taken, At(12, 27.), 0, 0, 0);
		const double Morning = ShakeFloor(true, Taken, At(12, 31.), 0, 0, 0);
		const double NextEve = ShakeFloor(true, Taken, At(13, 22.), 0, 0, At(12, 31.5)); // slept 07:30, out again at 22:00
		const double After = ShakeFloor(true, Taken, At(14, 22.), 0, 0, At(13, 31.));
		Check(FMath::IsNearlyEqual(Now, TakenPeak * (1. - .3 * .1), 1e-6) && Morning < Now && Morning > TakenNext && FMath::IsNearlyEqual(NextEve, TakenNext) && After == 0.
			&& Cause(Taken, At(12, 27.), 0, 0) == TEXT("taken night 12") && Cause(Taken, At(13, 22.), 0, At(12, 31.5)) == TEXT("the night after night 12"),
			TEXT("ShakeFloor (a): after a taking it is biggest that night (.42, easing over the hours), smaller the next night (.22), 0 the night after"));
		Check(ShakeFloor(true, 0, At(12, 27.), 0, 0, 0) == 0. && ShakeFloor(true, Taken, At(12, 25.), 0, 0, 0) == 0. && Cause(0, At(12, 27.), 0, 0).IsEmpty(),
			TEXT("ShakeFloor (b): 0 without a meeting, and 0 before the taking's clock"));
	}
	// (c) coffee halves it for two hours, sleep takes it to 0
	{
		const double Taken = At(12, 26.), Now = At(12, 28.);
		const double Plain = ShakeFloor(true, Taken, Now, 0, 0, 0);
		Check(FMath::IsNearlyEqual(ShakeFloor(true, Taken, Now, 0, Now + 1.5 * 3600., 0), Plain * .5) && ShakeFloor(true, Taken, Now, 0, Now - 1, 0) == Plain,
			TEXT("ShakeFloor (c): a cup halves it while its two hours last, and not after"));
		const double Slept = At(12, 30.);
		Check(ShakeFloor(true, Taken, At(12, 30.5), 0, 0, Slept) == 0. && ShakeFloor(true, Taken, At(13, 12.), 0, 0, Slept) == 0. && ShakeFloor(true, Taken, At(13, 23.), 0, 0, At(13, 22.5)) == 0.,
			TEXT("ShakeFloor (d): sleep takes it to 0 (the rest of the day; the next night's evening brings the smaller one back until slept again)"));
	}
	// (e) a near meeting holds until the next sleep, and fades a little, never past a day and a half
	{
		const double Near = At(9, 23.);
		const double Then = ShakeFloor(true, 0, At(9, 23.1), Near, 0, 0);
		Check(Then > .29 && Then <= NearLevel && ShakeFloor(true, 0, At(9, 30.), Near, 0, 0) > .2 && ShakeFloor(true, 0, At(9, 30.), Near, 0, At(9, 29.)) == 0.
			&& ShakeFloor(true, 0, Near + NearHoldHours * 3600. + 60, Near, 0, 0) == 0. && Cause(0, At(9, 23.1), Near, 0) == TEXT("a figure near"),
			TEXT("ShakeFloor (e): a figure seen near holds it until the next sleep (and never past a day and a half)"));
		Check(NearMeeting(TEXT("figure"), true, 9.) && NearMeeting(TEXT("cryptid"), true, 15.) && !NearMeeting(TEXT("figure"), false, 9.) && !NearMeeting(TEXT("figure"), true, 16.)
			&& !NearMeeting(TEXT("place"), true, 5.) && !NearMeeting(TEXT("figure"), true, -1.),
			TEXT("NearMeeting: a figure or a cryptid body, seen, within 15 m"));
	}
	// (f) the switch: 0 always 0
	{
		Check(ShakeFloor(false, At(12, 26.), At(12, 27.), At(12, 26.5), 0, 0) == 0., TEXT("ShakeFloor (f): the switch 0 gives 0 always"));
		IConsoleVariable* Cv = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.body.Aftershake"));
		const double Was = Live;
		bool bOff = false;
		if (Cv)
		{
			const int32 Old = Cv->GetInt();
			Live = .3; Cv->Set(0, ECVF_SetByCode); bOff = Shake() == 0.; Cv->Set(Old, ECVF_SetByCode);
		}
		Live = Was;
		Check(Cv && FCString::Atoi(*Cv->GetDefaultValue()) == 1 && bOff, TEXT("s47.body.Aftershake is there, 1 by default; 0 makes the live floor 0 for every reader"));
	}
	// (g) never past the stress's top, never a walking hand
	{
		double MostCalm = 0, MostSpell = 0;
		for (int32 I = 0; I < 6000; ++I)
		{
			const double H = HandTremor(MostFloor, I * .01);
			if (H > .5 * MostFloor + 1e-9) MostSpell = FMath::Max(MostSpell, H); else MostCalm = FMath::Max(MostCalm, H);
		}
		Check(BeamStress(1.) < .85 && BeamStress(TakenPeak) > TakenPeak && NotebookShake(TakenPeak) > .65f && NotebookShake(0) == 0.f && HandTremor(0, 3) == 0.
			&& MostCalm < S47PhotoLoop::SteadyHand && MostSpell > S47PhotoLoop::SteadyHand && MostSpell < S47PhotoLoop::WalkHand,
			TEXT("the beam stays under a near thing's flicker (.85), the notebook's hand near the worst week's, the photo hand's spells over STEADY's hand and under a walk's"));
	}
	// (h) the STEADY needle: held still on a subject, it takes longer with the hands shaking, and is always reached
	{
		const auto TimeToSteady = [](double Floor, double T0)
		{
			double Smooth = 0, For = 0;
			const double Dt = 1. / 60.;
			for (int32 I = 0; I < 60 * 20; ++I)
			{
				const double T = T0 + I * Dt;
				Smooth += (HandTremor(Floor, T) - Smooth) * FMath::Min(1., Dt / .33); // as FS47PhotoLab::Update's hand
				For = S47PhotoLoop::SteadyStep(For, Dt, Smooth <= S47PhotoLoop::SteadyHand, 0.);
				if (S47PhotoLoop::SteadyEarned(For)) return (I + 1) * Dt;
			}
			return 99.;
		};
		double Plain = 0, Shaky = 0, Worst = 0;
		for (int32 S = 0; S < 22; ++S)
		{
			Plain += TimeToSteady(0, S * .25) / 22; const double Sh = TimeToSteady(TakenPeak, S * .25); Shaky += Sh / 22; Worst = FMath::Max(Worst, Sh);
		}
		Check(Plain < S47PhotoLoop::SteadyHoldS + .1 && Shaky > Plain + .4 && Worst < 8.,
			TEXT("the STEADY needle takes longer with the hands shaking after a taking (on average), and is always reached within eight seconds"));
		Lines.Add(FString::Printf(TEXT("ok body: STEADY held still: %.2f s rested, %.2f s on average after a taking (worst %.2f s)"), Plain, Shaky, Worst));
	}
	// (i) the lens: the floor moves the finder at the standard lens too, and nothing without it (S47CameraKit::Shake)
	{
		Check(S47CameraKit::Shake(1, 3, 0).IsZero() && S47CameraKit::Shake(1, 3.3, TakenPeak).Size() > .05 && S47CameraKit::Shake(S47CameraKit::MaxZoom, 3.3, TakenPeak).Size() > S47CameraKit::Shake(S47CameraKit::MaxZoom, 3.3, 0).Size()
			&& S47CameraKit::Shake(S47CameraKit::MaxZoom, 3.3, MostFloor).Size() < 1.,
			TEXT("the finder drifts with the floor at the standard lens and more through the long one, under a degree"));
	}
	Check(LogLine(.42, TEXT("taken night 12")) == TEXT("S47: body: hands shaking .42 (taken night 12)"), TEXT("the log line"));
	return bOk;
}
