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
#include "S47Freeform.h"
#include "S47NightTiers.h"
#include "S47Omen.h"
#include "S47Json.h"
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
	// HORROR-LADDER-20261202 (see S47Rumble.h)
	TAutoConsoleVariable<int32> CvOneLadder(TEXT("s47.felt.OneLadder"), 1,
		TEXT("HORROR-LADDER-20261202 (horror critique 1): 1 one felt ladder at a time: a visit's interest owns it and the place's attention steps are dropped meanwhile; before the last step the night goes still for 1.5 to 2.5 s, then the step. 0: both ladders at once and the last step at once, as before."));
	TAutoConsoleVariable<int32> CvWeekShape(TEXT("s47.felt.WeekShape"), 1,
		TEXT("HORROR-LADDER-20261202 (horror critique 2): 1 the felt ladders grow by the week: week 1 the first step only, no far alien noise; week 2 as before; week 3 sooner (0.8) and the second step's sound moves round the player; week 4 the last step has no words, silence then something near behind. 0: every week as before."));
	TAutoConsoleVariable<int32> CvFeltTiers(TEXT("s47.attention.FeltTiers"), 1,
		TEXT("HORROR-LADDER-20261202 (horror critique 3; Tom 17 Nov: near contact rare before 22:00 and before night 5): 1 the place's attention ladder stops at step 2 with no alien sound before 22:00 or before night 5. 0: all three steps any time, as before."));
	TAutoConsoleVariable<int32> CvOffAxis(TEXT("s47.felt.OffAxis"), 1,
		TEXT("HORROR-LADDER-20261202 (horror critique 4): 1 the felt ladders' sounds come from behind a shoulder (110 to 160 degrees from where the player looks) and a visit's steps sound on dirt and gravel out on the land. 0: ahead of the camera and on concrete, as before."));
	TAutoConsoleVariable<int32> CvQuietRules(TEXT("s47.felt.QuietRules"), 1,
		TEXT("HORROR-LADDER-20261202 (horror critique 5): 1 no line says the rules aloud (\"Not tonight.\", \"Lamp off, keep low, or go.\", \"Time to go.\" gone; something withdrawing is steps going off and the night staying wrong a while); a teaching line only the first time in a save. 0: the lines as before."));
	S47Felt::FLadder TheLadder;
	double WorldNow(US47Main* M)
	{
		const UWorld* W = M && M->Web ? M->Web->GetWorld() : nullptr;
		return W ? W->GetTimeSeconds() : 0.0;
	}
	double Unit(uint32 H) { return double(H & 0xffffffu) / double(0x1000000); }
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

// ---------------------------------------------------------------- HORROR-LADDER-20261202: one ladder, the week's shape, the quiet rules

bool S47Felt::OneLadderOn() { return S47RumbleLocal::CvOneLadder.GetValueOnGameThread() != 0; }
bool S47Felt::WeekShapeOn() { return S47RumbleLocal::CvWeekShape.GetValueOnGameThread() != 0; }
bool S47Felt::FeltTiersOn() { return S47RumbleLocal::CvFeltTiers.GetValueOnGameThread() != 0; }
bool S47Felt::OffAxisOn() { return S47RumbleLocal::CvOffAxis.GetValueOnGameThread() != 0; }
bool S47Felt::QuietRulesOn() { return S47RumbleLocal::CvQuietRules.GetValueOnGameThread() != 0; }

bool S47Felt::ClaimWith(FLadder& L, bool bOn, int32 Owner, int32 Step, double Now)
{
	if (!bOn) return true;
	if (Owner == NoOwner || !FMath::IsFinite(Now)) return false;
	const bool bLapsed = L.Owner == NoOwner || !(Now - L.At < LadderHold) || Now < L.At;
	// the same owner goes on; a visit outranks the place; a lapsed claim is anyone's
	if (!bLapsed && L.Owner != Owner && Owner < L.Owner) return false;
	if (L.Owner != Owner) L.Step = 0;
	L.Owner = Owner; L.Step = FMath::Max(L.Step, Step); L.At = Now;
	return true;
}

void S47Felt::ReleaseWith(FLadder& L, int32 Owner) { if (L.Owner == Owner) L = FLadder(); }

bool S47Felt::Claim(US47Main* M, int32 Owner, int32 Step) { return ClaimWith(S47RumbleLocal::TheLadder, OneLadderOn(), Owner, Step, S47RumbleLocal::WorldNow(M)); }
void S47Felt::Release(int32 Owner) { ReleaseWith(S47RumbleLocal::TheLadder, Owner); }
int32 S47Felt::LadderOwner(US47Main* M)
{
	const FLadder& L = S47RumbleLocal::TheLadder;
	const double Now = S47RumbleLocal::WorldNow(M);
	return L.Owner != NoOwner && Now - L.At < LadderHold && Now >= L.At ? L.Owner : NoOwner;
}

double S47Felt::HushSecondsWith(bool bOn, uint32 Seed) { return bOn ? FMath::Lerp(HushLeast, HushMost, S47RumbleLocal::Unit(HashCombine(Seed, 0x48555348u))) : 0.0; }

bool S47Felt::Hush(US47Main* M, double Seconds)
{
	if (!M || !M->Player) return false;
	return HushAt(M, FVector(M->Player->Pos.X, M->Player->FloorY, M->Player->Pos.Z), Seconds, TEXT("script:felt_hush"));
}

bool S47Felt::HushAt(US47Main* M, const FVector& At, double Seconds, const FString& IdBase)
{
	if (!M || !M->Omen || !(Seconds > 0) || At.ContainsNaN() || IdBase.IsEmpty()) return false;
	// A hush only the night's sounds read (the crickets, the wind's voices within 80 m; bHushOnly: no level, no animal, no onset): severe enough to still
	// the night (FS47Soundscape's HushSeverity, 0.35), with a reach of half a metre, so the lamp, the walkie and the strain at the eyes
	// read nothing of it. "script:", so the stare and the real heartbeat do not count it. One reader in five misses any source by its
	// id (FS47Omen::Misses): the first of four ids the hush does not miss tonight is taken.
	FS47OmenSource Src;
	Src.At = At; Src.Severity = .36; Src.Reach = .5; Src.bHushOnly = true; // only the night's sounds read it
	Src.Id = IdBase;
	for (int32 I = 0; I < 4; ++I)
	{
		const FString Id = I == 0 ? IdBase : FString::Printf(TEXT("%s_%d"), *IdBase, I);
		if (!M->Omen->Misses(Id, ES47OmenChannel::Hush)) { Src.Id = Id; break; }
	}
	M->Omen->Post(Src, Seconds);
	return true;
}

S47Felt::FPlan S47Felt::FeltPlanWith(bool bOn, int32 Night)
{
	FPlan P;
	if (!bOn) return P;
	switch (S47NightTiers::WeekOf(Night))
	{
	case 1: P.MaxStep = 1; P.bAlienSound = false; break;
	case 2: break;
	case 3: P.AtScale = .8; P.bMovingStep2 = true; break;
	default: P.AtScale = .8; P.bMovingStep2 = true; P.bWords = false; P.bNearBehind = true; P.bAlienSound = false; break;
	}
	return P;
}

S47Felt::FPlan S47Felt::FeltCapWith(bool bOn, const FPlan& In, int32 Night, double Hour)
{
	FPlan P = In;
	if (!bOn) return P;
	// the night's hours run 18:00 to 06:00: past midnight is after 22:00
	const double H = FMath::IsFinite(Hour) ? FMath::Fmod(FMath::Fmod(Hour, 24.0) + 24.0, 24.0) : 12.0;
	const bool bEarly = H >= 8.0 && H < CapHour;
	if (bEarly || Night < CapNight) { P.MaxStep = FMath::Min(P.MaxStep, 2); P.bAlienSound = false; P.bNearBehind = false; }
	return P;
}

FVector S47Felt::FeltSoundAtWith(bool bOn, const FVector& Feet, const FVector& Forward, double Dist, uint32 Seed)
{
	FVector F(Forward.X, 0, Forward.Z);
	F = F.GetSafeNormal();
	if (F.IsNearlyZero()) F = FVector(0, 0, -1);
	const double D = FMath::IsFinite(Dist) ? FMath::Max(0.0, Dist) : 0.0;
	if (!bOn) return Feet + F * D;
	const double Deg = FMath::Lerp(OffAxisLeast, OffAxisMost, S47RumbleLocal::Unit(HashCombine(Seed, 0x4f464658u)));
	const double A = FMath::DegreesToRadians(Deg) * ((Seed >> 7) & 1u ? 1.0 : -1.0);
	const double C = FMath::Cos(A), S = FMath::Sin(A);
	const FVector R(F.X * C - F.Z * S, 0, F.X * S + F.Z * C);
	return Feet + R * D;
}

FVector S47Felt::FeltSoundAt(const FVector& Feet, const FVector& Forward, double Dist, uint32 Seed) { return FeltSoundAtWith(OffAxisOn(), Feet, Forward, Dist, Seed); }

FString S47Felt::StepSoundForWith(bool bOn, const FString& Surface, int32 V)
{
	if (!bOn) return TEXT("stepConcrete0");
	const int32 K = FMath::Abs(V) % 5;
	if (Surface == TEXT("wood")) return K % 2 ? TEXT("stepWood1") : TEXT("stepWood");
	if (Surface == TEXT("concrete") || Surface == TEXT("tile")) return FString::Printf(TEXT("stepConcrete%d"), K % 4);
	return FString::Printf(TEXT("stepGravel%d"), K); // the land: dirt, caliche and gravel (and a carpet is not out there)
}

bool S47Felt::FirstTime(US47Main* M, const FString& Key)
{
	if (!QuietRulesOn()) return true;
	if (!M || !M->Freeform || !M->Freeform->Attention) return true;
	return M->Freeform->Attention->FeltSayOnce(Key);
}

uint32 S47Felt::BeatSeed(US47Main* M, int32 Night, uint32 Salt)
{
	const uint32 Seed = M && M->Freeform ? uint32(M->Freeform->Seed()) : 0u;
	return HashCombine(HashCombine(Seed, uint32(Night)), Salt);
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
	// HORROR-LADDER-20261202: one ladder at a time (s47.felt.OneLadder)
	{
		using namespace S47Felt;
		FLadder L;
		Check(ClaimWith(L, false, PlaceOwner, 3, 0) && ClaimWith(L, false, VisitOwner, 3, 0) && L.Owner == NoOwner, TEXT("ladder: with s47.felt.OneLadder 0 every ladder climbs and nothing is kept, as before"));
		const bool bPlace = ClaimWith(L, true, PlaceOwner, 1, 100);
		const bool bVisit = ClaimWith(L, true, VisitOwner, 0, 110);
		const bool bPlaceHeld = ClaimWith(L, true, PlaceOwner, 2, 120);
		const bool bVisitGoes = ClaimWith(L, true, VisitOwner, 1, 130);
		const bool bPlaceLapsed = ClaimWith(L, true, PlaceOwner, 2, 130 + LadderHold + 1);
		Check(bPlace && bVisit && !bPlaceHeld && bVisitGoes && bPlaceLapsed && L.Owner == PlaceOwner, TEXT("ladder: a visit takes the ladder from the place, the place's steps drop while it holds, and climb again once it lapses"));
		FLadder R; ClaimWith(R, true, VisitOwner, 2, 10); const bool bHeld = !ClaimWith(R, true, PlaceOwner, 1, 11); ReleaseWith(R, VisitOwner);
		Check(bHeld && ClaimWith(R, true, PlaceOwner, 1, 12) && !ClaimWith(R, true, NoOwner, 1, 12), TEXT("ladder: a visit that lets go gives it back at once; no owner never climbs"));
		bool bHush = HushSecondsWith(false, 7) == 0;
		for (uint32 Sd = 0; Sd < 64; ++Sd) { const double H = HushSecondsWith(true, Sd * 2654435761u); bHush &= H >= HushLeast && H <= HushMost; }
		Check(bHush, TEXT("ladder: the silence before the last step is 1.5 to 2.5 s, none with the switch off"));
	}
	// the week's shape (s47.felt.WeekShape) and the owner's hours (s47.attention.FeltTiers)
	{
		using namespace S47Felt;
		bool bOff = true;
		for (int32 N = 1; N <= 30; ++N) bOff &= FeltPlanWith(false, N).Same(FPlan()) && FeltCapWith(false, FeltPlanWith(true, N), N, 19).Same(FeltPlanWith(true, N));
		Check(bOff, TEXT("week shape: with the switches 0 every night is as before, and no cap"));
		const FPlan W1 = FeltPlanWith(true, 3), W2 = FeltPlanWith(true, 10), W3 = FeltPlanWith(true, 17), W4 = FeltPlanWith(true, 24);
		Check(W1.MaxStep == 1 && !W1.bAlienSound && W2.Same(FPlan()) && W3.AtScale < 1 && W3.bMovingStep2 && W3.bWords && W4.bNearBehind && !W4.bWords && W4.MaxStep == 3,
			TEXT("week shape: week 1 one step and no alien noise, week 2 as before, week 3 sooner and moving, week 4 no words and something near behind"));
		const FPlan Full = FPlan();
		Check(FeltCapWith(true, Full, 3, 23.5).MaxStep == 2 && !FeltCapWith(true, Full, 3, 23.5).bAlienSound && FeltCapWith(true, Full, 8, 21.).MaxStep == 2
			&& FeltCapWith(true, Full, 8, 22.5).MaxStep == 3 && FeltCapWith(true, Full, 8, 1.).MaxStep == 3 && FeltCapWith(true, W4, 24, 20.).MaxStep == 2 && !FeltCapWith(true, W4, 24, 20.).bNearBehind,
			TEXT("felt tiers: before 22:00 or before night 5 the place stops at step 2 with no alien sound; after it (past midnight too) all three"));
		using FA = FS47Attention;
		Check(FA::FeltStepScaled(FA::FeltAt3 * .8, .8) == 3 && FA::FeltStepScaled(FA::FeltAt3 * .8, 1.) < 3 && FA::FeltStepScaled(FA::FeltAt2, 1.) == FA::FeltStep(FA::FeltAt2) && FA::FeltStepScaled(1., 0.) == FA::FeltStep(1.),
			TEXT("week shape: week 3's place answers at 0.8 of the marks"));
	}
	// sounds off the line of sight, on the right ground (s47.felt.OffAxis)
	{
		using namespace S47Felt;
		const FVector Feet(10, 0, -4), Fwd(0, 0, -1);
		bool bAngle = true, bLeft = false, bRight = false;
		for (uint32 Sd = 1; Sd < 200; Sd += 3)
		{
			const FVector At = FeltSoundAtWith(true, Feet, Fwd, 20., Sd * 40503u);
			const FVector D = At - Feet;
			const double Deg = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(D.GetSafeNormal(), Fwd), -1.0, 1.0)));
			bAngle &= FMath::IsNearlyEqual(D.Size(), 20., 1e-6) && FMath::IsNearlyZero(D.Y) && Deg >= OffAxisLeast - .01 && Deg <= OffAxisMost + .01;
			(FVector::CrossProduct(Fwd, D).Y > 0 ? bLeft : bRight) = true;
		}
		Check(bAngle && bLeft && bRight, TEXT("off axis: the sound is 110 to 160 degrees round from the view, at its distance, behind either shoulder"));
		Check(FeltSoundAtWith(false, Feet, Fwd, 20., 5).Equals(Feet + Fwd * 20.), TEXT("off axis: with the switch 0 ahead of the camera, as before"));
		Check(StepSoundForWith(false, TEXT(""), 2) == TEXT("stepConcrete0") && StepSoundForWith(true, TEXT(""), 2).StartsWith(TEXT("stepGravel")) && StepSoundForWith(true, TEXT("dirt"), 9).StartsWith(TEXT("stepGravel"))
			&& StepSoundForWith(true, TEXT("wood"), 1).StartsWith(TEXT("stepWood")) && StepSoundForWith(true, TEXT("concrete"), 7).StartsWith(TEXT("stepConcrete")),
			TEXT("off axis: a step out on the land is dirt and gravel, wood on wood, concrete only on concrete (0: concrete, as before)"));
	}
	// the quiet rules (s47.felt.QuietRules): a teaching line once a save, kept in the save
	{
		FS47Attention A(nullptr); A.Begin(S47J::FObj());
		const bool bFirst = A.FeltSayOnce(TEXT("hunt_rule")), bAgain = A.FeltSayOnce(TEXT("hunt_rule")), bOther = A.FeltSayOnce(TEXT("hide_rule"));
		const S47J::FObj Saved = A.Save();
		Check(bFirst && !bAgain && bOther && S47J::Strs(Saved, TEXT("feltSaid")).Num() == 2 && !S47J::Has(Saved, TEXT("score")),
			TEXT("quiet rules: a teaching line is said once in a save and kept in it, nothing else written with it"));
		FS47Attention B(nullptr); B.Begin(S47J::Read(S47J::Write(Saved)));
		FS47Attention Old(nullptr); Old.Begin(S47J::FObj());
		Check(!B.FeltSayOnce(TEXT("hunt_rule")) && B.FeltSayOnce(TEXT("other")) && Old.FeltSayOnce(TEXT("hunt_rule")), TEXT("quiet rules: a loaded save remembers what it taught; an older save has taught nothing"));
		Check(FS47FarmSite::WithdrawLinger(1) >= 20 && FS47FarmSite::WithdrawLinger(1) <= 40 && FS47FarmSite::WithdrawLinger(99) >= 20 && FS47FarmSite::WithdrawLinger(99) <= 40,
			TEXT("quiet rules: something withdrawing leaves the night wrong 20 to 40 s"));
	}
	// the real heartbeat (s47.sneak.RealHeart): the felt ladders' own signs are no threat
	{
		TArray<FS47OmenSource> Signs;
		FS47OmenSource Sc; Sc.Id = TEXT("script:hunt_felt"); Sc.At = FVector::ZeroVector; Sc.Severity = .5; Sc.Reach = 60; Signs.Add(Sc);
		const double All = FS47Omen::LevelAt(FVector::ZeroVector, Signs), Real = FS47Omen::LevelRealAt(FVector::ZeroVector, Signs);
		FS47OmenSource Rl = Sc; Rl.Id = TEXT("visit"); Signs.Add(Rl);
		Check(All > .4 && Real == 0 && FS47Omen::LevelRealAt(FVector::ZeroVector, Signs) > .4 && FS47Omen::IsScript(TEXT("script:x")) && !FS47Omen::IsScript(TEXT("visit")),
			TEXT("real heart: a script: sign counts in the level, not in what is really out there"));
		TArray<FS47OmenSource> Hushed;
		FS47OmenSource Hs; Hs.Id = TEXT("script:felt_hush"); Hs.At = FVector::ZeroVector; Hs.Severity = .36; Hs.Reach = .5; Hs.bHushOnly = true; Hushed.Add(Hs);
		Check(FS47Omen::LevelAt(FVector::ZeroVector, Hushed) == 0 && FS47Omen::SenseFrom(FVector(30, 0, 0), Hushed, FS47Omen::SenseWiden, nullptr, nullptr) == 0,
			TEXT("hush: a felt hush is no level and nothing an animal, the tape or the lights sense (only the night's sounds read it)"));
		Check(FS47Stress::HeartGap(1, FS47Stress::HeartNear(true, 0, .6, 0), .5) == 0 && FS47Stress::HeartGap(1, FS47Stress::HeartNear(false, 0, .6, 0), .5) > 0
			&& FS47Stress::HeartNear(true, .7, 0, 0) == .7 && FS47Stress::HeartNear(true, 0, .6, .3) == .3,
			TEXT("real heart: hidden with only a felt sign near, no heartbeat (0: one, as before); the walkie's presence and a real source still do"));
	}
	// the aftermath of a hunt survived (s47.farm.Aftermath)
	{
		Check(FS47FarmSite::AftermathWith(true, false, true) && !FS47FarmSite::AftermathWith(false, false, true) && !FS47FarmSite::AftermathWith(true, true, true)
			&& !FS47FarmSite::AftermathWith(true, false, false),
			TEXT("aftermath: only the visit that hunted the player, and did not take them, leaves the place wrong (0: never)"));
	}
	return bOk;
}
