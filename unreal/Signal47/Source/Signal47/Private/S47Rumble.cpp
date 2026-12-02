#include "S47Rumble.h"

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "TimerManager.h"
#include "S47Attention.h"
#include "S47Audio.h"
#include "S47Crosstalk.h"
#include "S47FarmSite.h"
#include "S47Main.h"
#include "S47MessageQueue.h"
#include "S47Stress.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include <limits>

DEFINE_LOG_CATEGORY_STATIC(LogS47Rumble, Log, All);

// FELT-0212: see S47Rumble.h.
namespace S47RumbleLocal
{
	TAutoConsoleVariable<int32> CvRumble(TEXT("s47.input.Rumble"), 1,
		TEXT("FELT-0212 (Tom 2 Dec): 1 the pad rumbles where danger is felt (a hunt beginning, being found, something near the hidden player's heartbeat, a CROSSTALK circle reached, a bearing circle entered, attention earned on site). Nothing without a pad. 0: no rumble anywhere, as before."));
	TAutoConsoleVariable<float> CvScale(TEXT("s47.input.RumbleScale"), 1.f,
		TEXT("FELT-0212: the rumble's strength, times this (0 to 2). 1: as designed."));
	TAutoConsoleVariable<int32> CvDanger(TEXT("s47.ui.DangerPriority"), 1,
		TEXT("FELT-0212 (Tom 2 Dec): 1 a danger cue (a hunt beginning, being found, something withdrawing, the hidden player's near miss) is the player's thought sent first: shown at once before any line waiting, never let go for its age, never held by the pacing (FS47MessageQueue::EPri::Cue). 0: a plain thought, waiting its turn, as before."));
	TAutoConsoleVariable<int32> CvCircle(TEXT("s47.signal.CircleFelt"), 1,
		TEXT("FELT-0212: 1 stepping into a bearing circle on the map is felt: the map's paper, a pencil click, a soft tick on the pad and a small start of the view, with its toast. 0: the toast alone, as before."));
	int32 PulseCount = 0;
}

bool S47Rumble::On() { return S47RumbleLocal::CvRumble.GetValueOnGameThread() != 0; }
float S47Rumble::Scale() { return FMath::Clamp(S47RumbleLocal::CvScale.GetValueOnGameThread(), 0.f, 2.f); }
int32 S47Rumble::Pulses() { return S47RumbleLocal::PulseCount; }

S47Rumble::FMotors S47Rumble::Shape(float Strength01, float Seconds, int32 Kind, bool bOn, float InScale)
{
	FMotors O;
	const float K = FMath::IsFinite(Strength01) ? FMath::Clamp(Strength01, 0.f, 1.f) * FMath::Clamp(FMath::IsFinite(InScale) ? InScale : 0.f, 0.f, 2.f) : 0.f;
	const float S = FMath::IsFinite(Seconds) ? FMath::Clamp(Seconds, 0.f, 3.f) : 0.f;
	if (!bOn || K <= 0.f || S <= 0.f) return O;
	O.Intensity = FMath::Min(K, 1.f);
	O.Seconds = S;
	switch (Kind)
	{
	case Heartbeat:
		O.bLeftLarge = true;
		O.Seconds = FMath::Min(S, .12f);
		O.EchoAfter = .2f; O.EchoIntensity = O.Intensity * .6f;
		break;
	case Low:
		O.bLeftLarge = O.bRightLarge = true;
		O.Intensity *= .8f;
		break;
	case Tick:
		O.bRightSmall = true;
		O.Seconds = FMath::Min(S, .15f);
		break;
	default:
		O.bLeftLarge = O.bLeftSmall = O.bRightLarge = O.bRightSmall = true;
		break;
	}
	return O;
}

void S47Rumble::Pulse(const UObject* WorldContext, float Strength01, float Seconds, int32 Kind)
{
	const FMotors O = Shape(Strength01, Seconds, Kind, On(), Scale());
	if (!O.Any()) return;
	UWorld* W = WorldContext && GEngine ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	if (!W) if (const US47Main* M = US47Main::Get(WorldContext); M && M->Web) W = M->Web->GetWorld();
	if (!W || !W->IsGameWorld()) return;
	APlayerController* PC = W->GetFirstPlayerController();
	// no pad, or force feedback turned off in the player's settings: PlayDynamicForceFeedback finds no device and does nothing
	if (!PC || !PC->IsLocalController() || !PC->bForceFeedbackEnabled) return;
	++S47RumbleLocal::PulseCount;
	PC->PlayDynamicForceFeedback(O.Intensity, O.Seconds, O.bLeftLarge, O.bLeftSmall, O.bRightLarge, O.bRightSmall);
	if (O.EchoAfter > 0.f)
	{
		const FMotors Echo = O;
		FTimerHandle H;
		W->GetTimerManager().SetTimer(H, FTimerDelegate::CreateWeakLambda(PC, [PC, Echo]()
		{
			PC->PlayDynamicForceFeedback(Echo.EchoIntensity, Echo.Seconds, Echo.bLeftLarge, Echo.bLeftSmall, Echo.bRightLarge, Echo.bRightSmall);
		}), Echo.EchoAfter, false);
	}
	UE_LOG(LogS47Rumble, Verbose, TEXT("S47: rumble kind %d, %.2f for %.2f s"), Kind, O.Intensity, O.Seconds);
}

// ---------------------------------------------------------------- the shared felt cues

bool S47Felt::DangerPriorityOn() { return S47RumbleLocal::CvDanger.GetValueOnGameThread() != 0; }

void S47Felt::DangerThought(US47Main* M, const FString& Text, float Secs)
{
	if (!M || !M->UI || Text.TrimStartAndEnd().IsEmpty()) return;
	// as a thought, but on the danger line: the queue takes a danger line that is a thought as a cue (EPri::Cue) and shows it now
	if (DangerPriorityOn()) M->UI->Alert(S47Thought::Line(Text), Secs);
	else M->UI->Thought(Text, Secs);
}

void S47Felt::Shake(US47Main* M, double Amount)
{
	if (!M || !M->Player || !M->Player->bHeadMotion || !(Amount > 0)) return;
	M->Player->Shake = FMath::Max(M->Player->Shake, FMath::Min(Amount, 1.));
}

bool S47Felt::CircleFeltOn() { return S47RumbleLocal::CvCircle.GetValueOnGameThread() != 0; }

bool S47Felt::CircleEntry(US47Main* M)
{
	if (!M || !CircleFeltOn()) return false;
	if (M->Audio)
	{
		// the map's paper in the hand, and the pencil's tap on it
		FS47Sound Paper; Paper.Gain = .55f; M->Audio->Sfx(TEXT("paper1"), Paper);
		FS47Sound Tap; Tap.Gain = .35f; Tap.Rate = 1.3f; Tap.When = .18f; M->Audio->Sfx(TEXT("click"), Tap);
	}
	S47Rumble::Pulse(M, .35f, .15f, S47Rumble::Tick);
	Shake(M, .14);
	return true;
}

// ---------------------------------------------------------------- the self test (pure)

bool S47Rumble::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	const double Nan = std::numeric_limits<double>::quiet_NaN();
	auto Check = [&](bool bCond, const TCHAR* What) { Lines.Add(FString::Printf(TEXT("%s felt: %s"), bCond ? TEXT("ok  ") : TEXT("FAIL"), What)); bOk &= bCond; };
	// the rumble's shape
	{
		const FMotors Off = Shape(1.f, 1.f, Thump, false, 1.f), Zero = Shape(1.f, 1.f, Thump, true, 0.f), Nothing = Shape(0.f, 1.f, Thump, true, 1.f), Bad = Shape(float(Nan), 1.f, Thump, true, 1.f);
		Check(!Off.Any() && !Zero.Any() && !Nothing.Any() && !Bad.Any(), TEXT("no rumble with s47.input.Rumble 0, a scale of 0, no strength or a bad number"));
		const FMotors T = Shape(.5f, 1.f, Thump, true, 1.f), B = Shape(.5f, 1.f, Heartbeat, true, 1.f), L = Shape(.5f, 1.f, Low, true, 1.f), K = Shape(.5f, 1.f, Tick, true, 1.f);
		Check(T.Any() && T.bLeftLarge && T.bRightSmall && FMath::IsNearlyEqual(T.Intensity, .5f) && T.EchoAfter < 0, TEXT("a thump is every motor at the strength asked"));
		Check(B.bLeftLarge && !B.bRightSmall && B.Seconds <= .12f && B.EchoAfter > 0 && B.EchoIntensity < B.Intensity, TEXT("a heartbeat is two short beats on the left, the second softer"));
		Check(L.bLeftLarge && L.bRightLarge && !L.bLeftSmall && !L.bRightSmall && L.Intensity < T.Intensity, TEXT("a low rumble is the large motors only, softer"));
		Check(K.bRightSmall && !K.bLeftLarge && K.Seconds <= .15f, TEXT("a tick is the small right motor, very short"));
		Check(Shape(1.f, 9.f, Thump, true, 2.f).Intensity <= 1.f && Shape(1.f, 9.f, Thump, true, 2.f).Seconds <= 3.f && Shape(.25f, 1.f, Thump, true, 2.f).Intensity > Shape(.25f, 1.f, Thump, true, 1.f).Intensity, TEXT("the scale raises it, never past full or three seconds"));
	}
	// a pulse with no game world is safe
	{
		const int32 Was = Pulses();
		Pulse(nullptr, 0.f, 1.f, Thump);
		Check(Pulses() == Was, TEXT("nothing asked, nothing done, with no world"));
	}
	// the danger cue's class in the queue: a danger line that is a thought goes first, past the pacing, and a plain thought does not
	{
		using FQ = FS47MessageQueue;
		Check(FQ::IsCue(S47Thought::Line(TEXT("It knows I'm here.")), FQ::EPri::Danger, 1) && !FQ::IsCue(S47Thought::Line(TEXT("It knows I'm here.")), FQ::EPri::Danger, 0)
			&& !FQ::IsCue(S47Thought::Line(TEXT("A thought.")), FQ::EPri::Thought, 1) && !FQ::IsCue(TEXT("COUNTER / Pegged."), FQ::EPri::Danger, 1),
			TEXT("a danger thought is a cue with s47.ui.DangerPriority 1, nothing else is, and with 0 it is not"));
	}
	// the visit's interest in steps (s47.farm.HuntFelt), and its approach
	{
		Check(FS47FarmSite::HuntStep(0) == 0 && FS47FarmSite::HuntStep(.24) == 0 && FS47FarmSite::HuntStep(.25) == 1 && FS47FarmSite::HuntStep(.5) == 2 && FS47FarmSite::HuntStep(.75) == 3 && FS47FarmSite::HuntStep(2) == 3 && FS47FarmSite::HuntStep(Nan) == 0,
			TEXT("a visit's interest is felt at a quarter, a half and three quarters of the way to its hunt"));
		Check(FS47FarmSite::ApproachInterest(60) == 0 && FS47FarmSite::ApproachInterest(10) == 1 && FS47FarmSite::ApproachInterest(25) > FS47FarmSite::ApproachInterest(35) && FS47FarmSite::HuntStep(FS47FarmSite::ApproachInterest(20)) >= 2,
			TEXT("a low or tall one coming on is felt nearer and nearer, in the same steps"));
	}
	// attention earned on site (s47.attention.Felt)
	{
		using FA = FS47Attention;
		Check(FA::FeltStep(0) == 0 && FA::FeltStep(FA::FeltAt1 - .01) == 0 && FA::FeltStep(FA::FeltAt1) == 1 && FA::FeltStep(FA::FeltAt2) == 2 && FA::FeltStep(FA::FeltAt3) == 3 && FA::FeltStep(1e6) == 3 && FA::FeltStep(Nan) == 0,
			TEXT("attention earned at one place is felt there in three steps"));
		Check(FA::FeltAt1 < FA::FeltAt2 && FA::FeltAt2 < FA::FeltAt3 && FA::FeltAt3 < FA::WarnAt, TEXT("the on-site tells all come before the first warning at the station"));
		Check(FA::FollowedLine(TEXT("the Alderete place")) == TEXT("It followed me back from the Alderete place.") && FA::FollowedLine(TEXT("")).Contains(TEXT("out there")),
			TEXT("the cost at the station names the place it was earned"));
		Check(FA::TieBackPlace({ { TEXT("the Alderete place"), 4. }, { TEXT("the water tank"), 9. } }) == TEXT("the water tank") && FA::TieBackPlace({ { TEXT("the Alderete place"), 1. } }).IsEmpty() && FA::TieBackPlace({}).IsEmpty(),
			TEXT("the place named is the one where most was earned, and only past a little"));
	}
	// CROSSTALK arrival (s47.signal.ArrivalFelt)
	{
		using E = S47Crosstalk::EArrival;
		Check(S47Crosstalk::ArrivalDo(true, true, false, false, false, 0, false) == E::Arrive && S47Crosstalk::ArrivalDo(false, true, false, false, false, 0, false) == E::None,
			TEXT("reaching the circle is always an arrival with s47.signal.ArrivalFelt 1, nothing new with 0"));
		Check(S47Crosstalk::ArrivalDo(true, true, true, false, false, S47Crosstalk::TraceAfterS, false) == E::Trace && S47Crosstalk::ArrivalDo(true, true, true, true, false, 1e4, false) == E::None
			&& S47Crosstalk::ArrivalDo(true, true, true, false, true, 1e4, false) == E::None && S47Crosstalk::ArrivalDo(true, true, true, false, false, 1e4, true) == E::None
			&& S47Crosstalk::ArrivalDo(true, true, true, false, false, S47Crosstalk::TraceAfterS - 1, false) == E::None,
			TEXT("an act that never comes leaves a trace after a while, once; one that came leaves none"));
	}
	// the hidden player's tells (s47.sneak.Felt)
	{
		Check(FS47Stress::HiddenFeel(0, false) == 0 && FS47Stress::HiddenFeel(2, true) == 0 && FS47Stress::HiddenFeel(1, false) > .5 && FS47Stress::HiddenFeel(2, false) > .999 && FS47Stress::HiddenFeel(Nan, false) == 0,
			TEXT("low and dark reads as hidden, a lamp on never does"));
		Check(FS47Stress::HideEdge(0) == 0 && FS47Stress::HideEdge(1) > 0 && FS47Stress::HideEdge(1) < FS47Stress::VignetteAlpha(1) && FS47Stress::BreathMuffle(0) == 1 && FS47Stress::BreathMuffle(1) < .6,
			TEXT("hidden, the edge deepens a little and the breath is muffled"));
		Check(FS47Stress::HeartGap(1, .5, 0) > 0 && FS47Stress::HeartGap(1, 0, 0) == 0 && FS47Stress::HeartGap(0, 1, 1) == 0 && FS47Stress::HeartGap(1, 1, 1) < FS47Stress::HeartGap(1, .3, 0),
			TEXT("the heartbeat comes only hidden with something near, faster the nearer and the more afraid"));
	}
	return bOk;
}
