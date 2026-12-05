#include "S47SelfSource.h"
#include "S47Body.h" // N-91 (s47.body.Budget)

#include "HAL/IConsoleManager.h"
#include "S47Aftermath.h"
#include "S47FieldRadio.h"
#include "S47Flashlight.h"
#include "S47Freeform.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47Omen.h"
#include "S47Taken.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include <limits>

DEFINE_LOG_CATEGORY_STATIC(LogS47Self, Log, All);

namespace S47SelfLocal
{
	TAutoConsoleVariable<int32> CvSelfSource(TEXT("s47.body.SelfSource"), 1,
		TEXT("N-71: 1 (default) the night after a taking and the one after that the gear reads the player: the lamp blinks on a sharp turn, the walkie hisses as it is raised, the truck's AM set crackles as they get in, the watch hops a minute now and then, the control-room monitors roll as they pass within 2 m, and the first recording of those nights has an odd of its own (never in the records, never paid). Only the gear: no animal, no hush, no stress, no real sign. 0 exactly as before."));

	struct FState
	{
		bool bActive = false, bWalkieUp = false, bDriving = false, bScreenArmed = true;
		bool bCar = false, bWatch = false;
		double Turn = 0, TurnRestLeft = 0, YawWas = 0; bool bYawKnown = false;
		double LampLeft = 0, LampMark = 0, RadioLeft = 0, ScreenLeft = 0, WatchIn = -1, ScreensIn = 0;
		TArray<FVector> Glass; // the control room's screens, Unreal space (refreshed now and then at SARO)
		int32 LoggedNight = 0;
		uint32 Kinds = 0; // which moments were logged tonight (one line each)
	};
	FState G;

	void Note(int32 Bit, const TCHAR* What)
	{
		if (G.Kinds & (1u << Bit)) return;
		G.Kinds |= 1u << Bit;
		UE_LOG(LogS47Self, Display, TEXT("S47: body: the gear reads the player: %s"), What);
	}
}

bool S47SelfSource::On() { return S47SelfLocal::CvSelfSource.GetValueOnAnyThread() != 0; }

bool S47SelfSource::SelfDue(int32 TakenNight, int32 Night) { return NightOfTwo(TakenNight, Night) > 0; }

int32 S47SelfSource::NightOfTwo(int32 TakenNight, int32 Night)
{
	if (TakenNight <= 0) return 0;
	const int32 K = Night - TakenNight;
	return K >= 1 && K <= Nights ? K : 0;
}

double S47SelfSource::TurnAcc(double Was, double DYaw, double Dt)
{
	if (!FMath::IsFinite(Was) || !FMath::IsFinite(DYaw) || !FMath::IsFinite(Dt) || Dt <= 0) return 0;
	return Was * FMath::Exp(-Dt / TurnTau) + FMath::Abs(DYaw);
}

double S47SelfSource::PulseAt(double Peak, double Seconds, double Left)
{
	if (!(Seconds > 0) || !(Left > 0) || !FMath::IsFinite(Left)) return 0;
	return FMath::Clamp(Peak, 0.0, 1.0) * FMath::Clamp(Left / Seconds, 0.0, 1.0);
}

FS47OmenSource S47SelfSource::AsSource(const FVector& At)
{
	FS47OmenSource Src; Src.Id = Id; Src.At = At; Src.Severity = Severity; Src.Reach = Reach; Src.bResidual = true;
	return Src;
}

void S47SelfSource::Reset()
{
	using namespace S47SelfLocal;
	const int32 Logged = G.LoggedNight; const uint32 Kinds = G.Kinds;
	G = FState();
	G.LoggedNight = Logged; G.Kinds = Kinds; // one line a night, whatever comes and goes
}

bool S47SelfSource::Active() { return S47SelfLocal::G.bActive; }
double S47SelfSource::Lamp() { return S47SelfLocal::G.bActive ? PulseAt(LampPulse, LampSeconds, S47SelfLocal::G.LampLeft) : 0; }
double S47SelfSource::Radio() { return S47SelfLocal::G.bActive ? PulseAt(RadioPulse, RadioSeconds, S47SelfLocal::G.RadioLeft) : 0; }
double S47SelfSource::Screens() { return S47SelfLocal::G.bActive ? PulseAt(ScreenPulse, ScreenSeconds, S47SelfLocal::G.ScreenLeft) : 0; }
bool S47SelfSource::LampMarked() { return S47SelfLocal::G.bActive && S47SelfLocal::G.LampMark > 0; }
bool S47SelfSource::TakeCarCrackle() { const bool b = S47SelfLocal::G.bActive && S47SelfLocal::G.bCar; S47SelfLocal::G.bCar = false; return b; }
bool S47SelfSource::TakeWatchHop() { const bool b = S47SelfLocal::G.bActive && S47SelfLocal::G.bWatch; S47SelfLocal::G.bWatch = false; return b; }

void S47SelfSource::Frame(US47Main* M, double Dt)
{
	using namespace S47SelfLocal;
	const bool bPlay = On() && M && M->IsFreeform() && M->Mode == US47Main::EMode::Play && M->Freeform && M->Freeform->Aftermath && M->Player;
	const int32 Night = bPlay ? FS47FreeformSession::NightOf(M->Freeform->Clock()) : 0;
	int32 Of = bPlay ? NightOfTwo(M->Freeform->Aftermath->TakenOn(), Night) : 0;
	if (Of > 0 && !S47Body::ChannelOn(S47Body::EChannel::Gear, M->Freeform->Aftermath->TakenOn(), Night)) Of = 0; // N-91 (s47.body.Budget): the gear is T+2's channel
	if (Of <= 0) { if (G.bActive) Reset(); return; }
	// the walkie: raised by the player (FS47FieldRadio::RaisedByPlayer), its edge kept every frame, a pause or a page too, so that a
	// raise is never taken late
	const bool bRaised = M->FieldRadio && M->FieldRadio->RaisedByPlayer();
	const bool bRaiseEdge = G.bActive && bRaised && !G.bWalkieUp;
	G.bWalkieUp = bRaised;
	if (M->bPausedByMenu || M->ModalOpen() || !FMath::IsFinite(Dt) || Dt <= 0) return;
	if (!G.bActive)
	{
		// the first frame of it: the edges start from what is, so nothing already up or already driving counts as a moment
		G.bActive = true;
		G.bDriving = M->World && M->World->bDriving;
		G.bYawKnown = false;
	}
	if (G.LoggedNight != Night)
	{
		G.LoggedNight = Night; G.Kinds = 0; G.WatchIn = -1;
		UE_LOG(LogS47Self, Display, TEXT("S47: body: the gear reads the player (night %d, %d of %d)"), Night, Of, Nights);
	}
	G.LampLeft = FMath::Max(0.0, G.LampLeft - Dt);
	G.LampMark = FMath::Max(0.0, G.LampMark - Dt);
	G.RadioLeft = FMath::Max(0.0, G.RadioLeft - Dt);
	G.ScreenLeft = FMath::Max(0.0, G.ScreenLeft - Dt);
	G.TurnRestLeft = FMath::Max(0.0, G.TurnRestLeft - Dt);
	const bool bDriving = M->World && M->World->bDriving;

	// the lamp: a sharp turn on foot with it lit
	const double Yaw = M->Player->Yaw;
	const double DYaw = G.bYawKnown && FMath::IsFinite(Yaw) ? FMath::FindDeltaAngleRadians(G.YawWas, Yaw) : 0.0;
	G.YawWas = FMath::IsFinite(Yaw) ? Yaw : 0.0; G.bYawKnown = FMath::IsFinite(Yaw);
	G.Turn = bDriving ? 0.0 : TurnAcc(G.Turn, DYaw, Dt);
	const bool bLampLit = M->Night && M->Night->Flashlight && M->Night->Flashlight->bOn;
	if (!bDriving && bLampLit && G.Turn > TurnSharp && G.TurnRestLeft <= 0)
	{
		G.LampLeft = LampSeconds; G.LampMark = LampSeconds + LampMarkTail; G.TurnRestLeft = TurnRest; G.Turn = 0;
		Note(0, TEXT("the lamp on a sharp turn"));
	}

	// the walkie: the player's raise, never over a line of Dale's or the air's (nor WalkieQuiet after one), never while something else
	// has the night (OneAtATime) or a taking is under way
	if (bRaiseEdge && M->FieldRadio->QuietOfLines(WalkieQuiet) && !M->OneAtATime() && !(M->Freeform->Taken && M->Freeform->Taken->Busy()))
	{
		G.RadioLeft = RadioSeconds; Note(1, TEXT("the walkie as it is raised"));
	}

	// the truck's AM set: getting in
	if (bDriving && !G.bDriving) { G.bCar = true; Note(2, TEXT("the car radio as they get in")); }
	G.bDriving = bDriving;

	// the watch: a hop now and then (drawn per gap; the gear's own chirp and the HUD's watch show it)
	if (G.WatchIn < 0) G.WatchIn = FMath::FRandRange(WatchEveryLeast, WatchEveryMost);
	if ((G.WatchIn -= Dt) <= 0) { G.WatchIn = FMath::FRandRange(WatchEveryLeast, WatchEveryMost); G.bWatch = true; Note(3, TEXT("the watch hops")); }

	// the control room's monitors: passing within ScreenNear of one, once per pass
	if (M->Web && M->Web->Area() == TEXT("saro"))
	{
		if ((G.ScreensIn -= Dt) <= 0)
		{
			G.ScreensIn = 2.0;
			G.Glass.Reset();
			for (int32 S = 0; S < 4; ++S)
			{
				FVector C, Up, Across; FVector2D Size;
				if (M->Web->CrtGlass(S, C, Up, Across, Size)) G.Glass.Add(C);
			}
		}
		const FVector Eye = M->Player->EyeUE();
		double Nearest = 1e9;
		for (const FVector& C : G.Glass) Nearest = FMath::Min(Nearest, FVector::Dist2D(Eye, C) / 100.0);
		if (G.bScreenArmed && Nearest < ScreenNear)
		{
			G.ScreenLeft = ScreenSeconds; G.bScreenArmed = false;
			Note(4, TEXT("the monitors as they pass"));
		}
		else if (!G.bScreenArmed && Nearest > ScreenRearm) G.bScreenArmed = true;
	}
	else { G.Glass.Reset(); G.ScreensIn = 0; G.bScreenArmed = true; }
}

bool S47SelfSource::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&](bool bCond, const TCHAR* What) { Lines.Add(FString::Printf(TEXT("%s self source: %s"), bCond ? TEXT("ok") : TEXT("FAIL"), What)); bOk &= bCond; };
	// the nights
	Check(SelfDue(12, 13) && SelfDue(12, 14) && !SelfDue(12, 12) && !SelfDue(12, 15) && !SelfDue(0, 1) && !SelfDue(0, 2) && !SelfDue(12, 11)
		&& NightOfTwo(12, 13) == 1 && NightOfTwo(12, 14) == 2 && NightOfTwo(12, 15) == 0, TEXT("the night after the taking and the one after, never the taking's own night, never the third, never without a taking"));
	// what it would be as an omen source: nothing real, nothing the animals or the night feel, only the gear within its 4 m
	{
		TArray<FS47OmenSource> Only;
		Only.Add(AsSource(FVector::ZeroVector));
		Check(FS47Omen::IsScript(Only[0].Id) && Only[0].bResidual && FMath::IsNearlyEqual(Only[0].Severity, Severity) && FMath::IsNearlyEqual(Only[0].Reach, Reach), TEXT("as an omen source it is a script cue, residual, weak and short"));
		Check(FS47Omen::LevelRealAt(FVector::ZeroVector, Only) == 0 && FS47Omen::LevelThreatAt(FVector::ZeroVector, Only) == 0, TEXT("it is never a real level (no heartbeat, no threat)"));
		Check(FS47Omen::SenseFrom(FVector::ZeroVector, Only, FS47Omen::SenseWiden, nullptr, nullptr) == 0 && FS47Omen::SenseFrom(FVector(3, 0, 0), Only, 1, nullptr, nullptr) == 0, TEXT("the animals, the silence and the tape's own search never feel it"));
		Check(FS47Omen::LevelAt(FVector(1, 0, 0), Only) > 0 && FS47Omen::LevelAt(FVector(3.5, 0, 0), Only) > 0 && FS47Omen::LevelAt(FVector(5, 0, 0), Only) == 0, TEXT("only the gear reads it, within 4 m and not at 5"));
	}
	// the turn and the pulses
	{
		double Acc = 0;
		for (int32 I = 0; I < 6; ++I) Acc = TurnAcc(Acc, .15, 1.0 / 60); // 0.9 rad in a tenth of a second: a sharp turn
		double Slow = 0;
		for (int32 I = 0; I < 120; ++I) Slow = TurnAcc(Slow, 1.2 / 120, 1.0 / 60); // 1.2 rad over two seconds: looking round
		Check(Acc > TurnSharp && Slow < TurnSharp && TurnAcc(5, 0, 2) < .01 && TurnAcc(1, std::numeric_limits<double>::quiet_NaN(), .1) == 0, TEXT("a sharp turn is told from looking round, and it lets go"));
		Check(PulseAt(LampPulse, LampSeconds, LampSeconds) == LampPulse && PulseAt(LampPulse, LampSeconds, 0) == 0 && PulseAt(LampPulse, LampSeconds, LampSeconds / 2) < LampPulse
			&& PulseAt(1, 0, 1) == 0, TEXT("a pulse falls from its peak to nothing"));
	}
	// no game (and, the same gate, the switch off: Frame asks On() first): no source, nothing for the gear, nothing kept to take
	{
		Frame(nullptr, .1);
		Check(!Active() && Lamp() == 0 && !LampMarked() && Radio() == 0 && Screens() == 0 && !TakeCarCrackle() && !TakeWatchHop(), TEXT("without a game (or with the switch off) no source, nothing for the gear"));
	}
	return bOk;
}
