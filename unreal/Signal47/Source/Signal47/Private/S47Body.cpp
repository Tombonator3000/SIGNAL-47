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
	// N-91 BODY-BUDGET-20261205 (S47Body.h)
	TAutoConsoleVariable<int32> CvBudget(TEXT("s47.body.Budget"), 1,
		TEXT("N-91 BODY-BUDGET-20261205: after a taking the body tells at most two beats a night on T+1 and T+2 and one on T+3, one a waking, highest first (the echo with the waking at the minute, the place's minutes, the sleepwalk, the hair, the nosebleed, the watch, the thin sleep, the glimpse); a beat that loses waits for the next sleep or night where it can, else only its words go. The felt ones spread: T+1 hands, eyes, ears; T+2 breath, gear, compass; T+3 compass, breath. One clock lie a night (the watch from T+2's evening, never on a place-gap night), one photo penalty a frame (the veil only with steady hands), the thin sleep's toast never in the echo's or the sleepwalk's waking, the nose's toast in fresh words. Counted in the dread ledger (saved). 0: every one exactly as before."));
	double WakeAt = -1;
	bool bWakeTold = false;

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

// ---- N-91 BODY-BUDGET-20261205 ----
bool S47Body::BudgetOn() { return S47BodyLocal::CvBudget.GetValueOnAnyThread() != 0; }
FName S47Body::BeatRow(EBeat B)
{
	static const FName Rows[] = { FName(TEXT("BodyWake")), FName(TEXT("PlaceGap")), FName(TEXT("BodyWalk")), FName(TEXT("BodyHair")),
		FName(TEXT("BodyNose")), FName(TEXT("BodyWatch")), FName(TEXT("BodySleep")), FName(TEXT("BodyGlimpse")) };
	const int32 I = int32(B) - 1;
	return I >= 0 && I < UE_ARRAY_COUNT(Rows) ? Rows[I] : NAME_None;
}
const TCHAR* S47Body::BeatName(EBeat B)
{
	switch (B)
	{
	case EBeat::Wake: return TEXT("the echo (N-82)");
	case EBeat::Place: return TEXT("the place's minutes (N-83)");
	case EBeat::Walk: return TEXT("the sleepwalk (N-86)");
	case EBeat::Hair: return TEXT("the hair (N-88)");
	case EBeat::Nose: return TEXT("the nosebleed (N-73)");
	case EBeat::Watch: return TEXT("the watch (N-87)");
	case EBeat::Sleep: return TEXT("the thin sleep (N-84)");
	case EBeat::Glimpse: return TEXT("the glimpse");
	default: return TEXT("?");
	}
}
int32 S47Body::BeatCap(int32 TakenOn, int32 Night)
{
	if (TakenOn <= 0) return 0;
	const int32 D = Night - TakenOn;
	return D == 1 || D == 2 ? 2 : D == 3 ? 1 : 0;
}
bool S47Body::BeatMay(bool bOn, EBeat Beat, int32 TakenOn, int32 Night, int32 ToldTonight, bool bWakeTaken, int32 HeldAbove)
{
	const int32 Cap = BeatCap(TakenOn, Night);
	if (!bOn || Cap <= 0 || Beat == EBeat::Wake) return true; // (the echo is the anchor: never refused, its slot kept by HeldAbove)
	if (bWakeTaken) return false;
	// the last three never take the night's last slot: what is above them may still come
	const int32 Need = FMath::Max(0, ToldTonight) + FMath::Max(0, HeldAbove) + (Beat >= EBeat::Watch ? 1 : 0);
	return Need < Cap;
}
bool S47Body::CanWait(EBeat B, int32 TakenOn, int32 Night)
{
	if (TakenOn <= 0) return false;
	const int32 D = Night - TakenOn;
	switch (B)
	{
	case EBeat::Hair: return D <= 1;                 // (S47Samples::HairWakeDue: nights +1 and +2)
	case EBeat::Glimpse: return true;                // (owed until a real sleep gives it: FS47TakenGlimpse::DreamOnSleep)
	case EBeat::Place: case EBeat::Walk: return D <= 2; // (FS47Aftermath::PlaceNights, S47SaroDisturbed::SleepWalkDue: nights +1 to +3)
	case EBeat::Wake: case EBeat::Nose: case EBeat::Watch: case EBeat::Sleep: default: return false;
	}
}
bool S47Body::ChannelOn(bool bOn, EChannel C, int32 TakenOn, int32 Night)
{
	if (!bOn || TakenOn <= 0) return true;
	const int32 D = Night - TakenOn;
	if (D < 1 || D > 3) return true;
	switch (C)
	{
	case EChannel::Hands: return true;
	case EChannel::Eyes: case EChannel::Ears: return D == 1;
	case EChannel::Gear: return D == 2;
	case EChannel::Breath: case EChannel::Compass: return D >= 2;
	default: return true;
	}
}
bool S47Body::ChannelOn(EChannel C, int32 TakenOn, int32 Night) { return ChannelOn(BudgetOn(), C, TakenOn, Night); }
FString S47Body::ChannelsOn(int32 TakenOn, int32 Night)
{
	static const TPair<EChannel, const TCHAR*> All[] = { { EChannel::Hands, TEXT("hands") }, { EChannel::Eyes, TEXT("eyes") }, { EChannel::Ears, TEXT("ears") },
		{ EChannel::Breath, TEXT("breath") }, { EChannel::Gear, TEXT("gear") }, { EChannel::Compass, TEXT("compass") } };
	TArray<FString> On;
	for (const auto& P : All) if (ChannelOn(P.Key, TakenOn, Night)) On.Add(P.Value);
	return FString::Join(On, TEXT(" "));
}
void S47Body::WakeBegin(double Clock) { S47BodyLocal::WakeAt = Clock; S47BodyLocal::bWakeTold = false; }
bool S47Body::WakeTaken(double Clock) { return S47BodyLocal::bWakeTold && FMath::Abs(Clock - S47BodyLocal::WakeAt) < 1.; }
void S47Body::WakeTake(double Clock) { if (FMath::Abs(Clock - S47BodyLocal::WakeAt) >= 1.) S47BodyLocal::WakeAt = Clock; S47BodyLocal::bWakeTold = true; }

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
	// ---- N-91 BODY-BUDGET-20261205 ----
	{
		const int32 T = 17;
		Check(BeatCap(T, 17) == 0 && BeatCap(T, 18) == 2 && BeatCap(T, 19) == 2 && BeatCap(T, 20) == 1 && BeatCap(T, 21) == 0 && BeatCap(0, 18) == 0,
			TEXT("budget (a): two told beats on T+1 and T+2, one on T+3, no budget on the taking's own night, after T+3 or without a taking"));
		// T+1 as the pacing doc's variant A: 14:00 the hair (the echo still due keeps its slot), the glimpse waits; the echo at 02:40
		const bool bHair = BeatMay(true, EBeat::Hair, T, 18, 0, false, 1);
		const bool bGlimpseWaits = !BeatMay(true, EBeat::Glimpse, T, 18, 0, true, 1) && !BeatMay(true, EBeat::Glimpse, T, 18, 1, false, 1) && CanWait(EBeat::Glimpse, T, 18);
		const bool bEcho = BeatMay(true, EBeat::Wake, T, 18, 2, true, 0);
		const bool bPlaceWaits = !BeatMay(true, EBeat::Place, T, 18, 1, false, 1) && CanWait(EBeat::Place, T, 18);
		Check(bHair && bGlimpseWaits && bEcho && bPlaceWaits,
			TEXT("budget (b): T+1: the hair at the first waking, the glimpse waits for the next sleep, the place's minutes wait while the echo is still due, the echo is never refused"));
		// T+2: the glimpse at the waking, then one more (the place or the sleepwalk), the watch's words only with room to spare
		const bool bT2 = BeatMay(true, EBeat::Glimpse, T, 19, 0, false) && !BeatMay(true, EBeat::Hair, T, 19, 0, true) && BeatMay(true, EBeat::Walk, T, 19, 1, false)
			&& !BeatMay(true, EBeat::Watch, T, 19, 1, false) && BeatMay(true, EBeat::Watch, T, 19, 0, false) && !BeatMay(true, EBeat::Nose, T, 19, 2, false);
		// T+3: one, and never one of the last three
		const bool bT3 = BeatMay(true, EBeat::Nose, T, 20, 0, false) && !BeatMay(true, EBeat::Walk, T, 20, 1, false) && !BeatMay(true, EBeat::Sleep, T, 20, 0, false) && !BeatMay(true, EBeat::Glimpse, T, 20, 0, false);
		Check(bT2 && bT3, TEXT("budget (c): one a waking; T+2 two, the watch's words only with a slot to spare; T+3 one, never the watch, the thin sleep or the glimpse"));
		const bool bWaits = CanWait(EBeat::Hair, T, 18) && !CanWait(EBeat::Hair, T, 19) && CanWait(EBeat::Walk, T, 19) && !CanWait(EBeat::Walk, T, 20) && CanWait(EBeat::Place, T, 19) && !CanWait(EBeat::Place, T, 20)
			&& !CanWait(EBeat::Nose, T, 18) && !CanWait(EBeat::Watch, T, 19) && !CanWait(EBeat::Sleep, T, 18) && CanWait(EBeat::Glimpse, T, 20);
		Check(bWaits, TEXT("budget (d): the hair waits within its two nights, the place's minutes and the sleepwalk within their three, the glimpse always; the nose, the watch and the thin sleep lose only their words"));
		bool bOff = true;
		for (int32 N = 15; N <= 22; ++N) for (int32 B = 1; B <= 8; ++B) bOff &= BeatMay(false, EBeat(B), T, N, 5, true, 1) && BeatMay(true, EBeat(B), T, N == 18 ? 21 : N < 18 ? N : N + 4, 5, true, 1);
		Check(bOff, TEXT("budget (e): the switch 0 (or a night off the three) never holds anything back"));
		// the channels: three new a night
		bool bThree = true;
		for (int32 D = 1; D <= 2; ++D)
		{
			int32 N = 0;
			for (int32 C = 0; C <= 5; ++C) N += ChannelOn(true, EChannel(C), T, T + D) && !(D == 2 && ChannelOn(true, EChannel(C), T, T + 1)) ? 1 : 0;
			bThree &= N == 3;
		}
		Check(bThree && ChannelOn(true, EChannel::Hands, T, 18) && ChannelOn(true, EChannel::Eyes, T, 18) && ChannelOn(true, EChannel::Ears, T, 18) && !ChannelOn(true, EChannel::Breath, T, 18)
			&& ChannelOn(true, EChannel::Breath, T, 19) && ChannelOn(true, EChannel::Gear, T, 19) && ChannelOn(true, EChannel::Compass, T, 19) && !ChannelOn(true, EChannel::Ears, T, 19)
			&& ChannelOn(true, EChannel::Compass, T, 20) && ChannelOn(true, EChannel::Breath, T, 20) && !ChannelOn(true, EChannel::Gear, T, 20)
			&& ChannelOn(true, EChannel::Eyes, T, 17) && ChannelOn(true, EChannel::Gear, T, 21) && ChannelOn(false, EChannel::Breath, T, 18) && ChannelOn(true, EChannel::Breath, 0, 18),
			TEXT("budget (f): the felt channels, three new a night: T+1 hands, eyes, ears; T+2 breath, gear, compass; T+3 compass and breath; everything as before off the three nights or with the switch 0"));
		const double WasAt = WakeAt; const bool bWasTold = bWakeTold;
		WakeBegin(1000.); const bool bFree = !WakeTaken(1000.); WakeTake(1000.); const bool bTaken = WakeTaken(1000.) && !WakeTaken(5000.);
		WakeAt = WasAt; bWakeTold = bWasTold;
		IConsoleVariable* Cv = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.body.Budget"));
		Check(bFree && bTaken && Cv && FCString::Atoi(*Cv->GetDefaultValue()) == 1 && BeatRow(EBeat::Place) == FName(TEXT("PlaceGap")) && BeatRow(EBeat::Glimpse) == FName(TEXT("BodyGlimpse")),
			TEXT("budget (g): one told beat a waking (another waking is free again); s47.body.Budget is there, 1 by default; the rows' names"));
	}
	return bOk;
}
