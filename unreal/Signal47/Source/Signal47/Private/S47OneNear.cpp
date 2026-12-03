#include "S47OneNear.h"

#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "S47Cryptid.h"
#include "S47GearFlicker.h"
#include "S47Main.h"
#include "S47Omen.h"
#include "S47Three.h"
#include "S47Walker.h"
#include <limits>

DEFINE_LOG_CATEGORY_STATIC(LogS47OneNear, Log, All);

namespace S47OneNearLocal
{
	TAutoConsoleVariable<int32> CvOneNear(TEXT("s47.presence.OneNear"), 1,
		TEXT("PROXIMITY-ONE-20261203 (NattForNatt PLAN item 5): one nearness value (0 at 20 m, 1 at 3 m from the nearest real body; a close craft 150 m to 30 m), ")
		TEXT("eased, drives the lamp's flicker and sag, the receivers' static and SIDEBAND's presence together (each max-combined with its own, under its own caps; ")
		TEXT("in a cryptid's quiet the gear still reads nothing). Never fakes, cues or the night floor's lies. 0: exactly as before."), ECVF_Default);
	int32 TestOn = -1;
	double Now = 0, Metres = 0, LastLogAt = -1e9;
	FString From;
	S47OneNear::EKind FromKind = S47OneNear::EKind::None;
	bool bAbove = false;
}

bool S47OneNear::On()
{
	using namespace S47OneNearLocal;
	return TestOn >= 0 ? TestOn != 0 : CvOneNear.GetValueOnAnyThread() != 0;
}

S47OneNear::FTestHold::FTestHold(int32 bOn) : Was(S47OneNearLocal::TestOn) { S47OneNearLocal::TestOn = bOn; }
S47OneNear::FTestHold::~FTestHold() { S47OneNearLocal::TestOn = Was; }

S47OneNear::EKind S47OneNear::KindOf(const FString& OmenId)
{
	// The bodies: the small ones out (FS47RoswellGroup), a visit's body (the Pale One, the crab, the Tall One), the Director's figures,
	// the face at the window and the one at the door, the night's figures, the in-play aliens, the week cases' figures.
	static const TCHAR* const Bodies[] = {
		TEXT("visit"), TEXT("peek"), TEXT("door"), TEXT("alienai"),
		TEXT("director:service_presence"), TEXT("director:observer"), TEXT("director:feeder_presence"), TEXT("director:array_presence"),
		TEXT("director:roof_steps"), TEXT("night:hitchhiker"), TEXT("night:horizon_figure"), TEXT("weekcase:field"), TEXT("weekcase:church") };
	// The craft close: the pass over the station, the highway's light, the craft up close (S47UfoClose), a landing, the car's light,
	// the car dying under it, the big night's, being taken, the mission's saucer.
	static const TCHAR* const Craft[] = {
		TEXT("director:close_pass"), TEXT("highway"), TEXT("night:landing"), TEXT("night:car_light"), TEXT("night:car_dies"),
		TEXT("night:big_night"), TEXT("taken"), TEXT("mission:saucer") };
	if (OmenId.StartsWith(TEXT("body:"))) return EKind::Body;
	if (OmenId.StartsWith(TEXT("ufo:"))) return EKind::Craft;
	for (const TCHAR* Id : Bodies) if (OmenId == Id) return EKind::Body;
	for (const TCHAR* Id : Craft) if (OmenId == Id) return EKind::Craft;
	return EKind::None;
}

const TCHAR* S47OneNear::KindName(EKind Kind)
{
	return Kind == EKind::Body ? TEXT("body") : Kind == EKind::Craft ? TEXT("craft") : TEXT("none");
}

double S47OneNear::Map(double Distance, EKind Kind)
{
	if (Kind == EKind::None || !FMath::IsFinite(Distance)) return 0;
	const double Far = Kind == EKind::Craft ? CraftFar : BodyFar, Full = Kind == EKind::Craft ? CraftFull : BodyFull;
	return FMath::SmoothStep(0.0, 1.0, FMath::Clamp((Far - FMath::Max(0.0, Distance)) / (Far - Full), 0.0, 1.0));
}

double S47OneNear::Ease(double Was, double Want, double Dt)
{
	Was = FMath::IsFinite(Was) ? FMath::Clamp(Was, 0.0, 1.0) : 0.0;
	Want = FMath::IsFinite(Want) ? FMath::Clamp(Want, 0.0, 1.0) : 0.0;
	if (!FMath::IsFinite(Dt) || Dt <= 0) return Was;
	const double Tau = Want > Was ? AttackTau : ReleaseTau;
	double Out = Was + (Want - Was) * (1.0 - FMath::Exp(-Dt / Tau));
	if (FMath::Abs(Out - Want) < .0005 || (Want <= 0 && Out < .002)) Out = Want;
	return FMath::Clamp(Out, 0.0, 1.0);
}

double S47OneNear::Target(const FVector& Eye, const TArray<FS47OmenSource>& Sources, const TArray<FVector>& Cryptids, FString* OutFrom, double* OutMetres, EKind* OutKind)
{
	double Best = 0, BestM = 0;
	FString BestFrom;
	EKind BestKind = EKind::None;
	if (!Eye.ContainsNaN())
	{
		for (const FS47OmenSource& Src : Sources)
		{
			if (Src.bComing || Src.bResidual || Src.bHushOnly || Src.Severity <= 0 || Src.At.ContainsNaN()) continue;
			const EKind SrcKind = KindOf(Src.Id);
			const double Dist = FVector::Distance(Eye, Src.At);
			const double Got = Map(Dist, SrcKind);
			if (Got > Best) { Best = Got; BestM = Dist; BestFrom = Src.Id; BestKind = SrcKind; }
		}
		for (const FVector& Body : Cryptids)
		{
			if (Body.ContainsNaN()) continue;
			const double Dist = FVector::Distance(Eye, Body);
			const double Got = Map(Dist, EKind::Body);
			if (Got > Best) { Best = Got; BestM = Dist; BestFrom = TEXT("cryptid"); BestKind = EKind::Body; }
		}
	}
	if (OutFrom) *OutFrom = BestFrom;
	if (OutMetres) *OutMetres = BestM;
	if (OutKind) *OutKind = BestKind;
	return Best;
}

void S47OneNear::Reset()
{
	using namespace S47OneNearLocal;
	Now = 0; Metres = 0; From.Reset(); FromKind = EKind::None; bAbove = false;
}

void S47OneNear::Frame(US47Main* M, double Dt)
{
	using namespace S47OneNearLocal;
	if (!On() || !M || !M->IsFreeform() || M->Mode != US47Main::EMode::Play || !M->Omen.IsValid() || !M->Player)
	{
		if (Now > 0 || !From.IsEmpty() || bAbove) Reset();
		return;
	}
	if (M->bPausedByMenu || M->ModalOpen() || !FMath::IsFinite(Dt) || Dt <= 0) return;
	const FVector Eye = S47Three::ToThree(M->Player->EyeUE());
	TArray<FVector> Cryptids;
	S47Cryptid::Bodies(Cryptids);
	FString WantFrom;
	double WantM = 0;
	EKind WantKind = EKind::None;
	const double Want = Target(Eye, M->Omen->Sources(), Cryptids, &WantFrom, &WantM, &WantKind);
	Now = Ease(Now, Want, Dt);
	if (Want > 0) { From = WantFrom; Metres = WantM; FromKind = WantKind; }
	else if (Now <= 0) { From.Reset(); Metres = 0; FromKind = EKind::None; }
	const bool bWas = bAbove;
	bAbove = bAbove ? Now >= LogDown : Now >= LogUp;
	if (bAbove != bWas)
	{
		const double Wall = FPlatformTime::Seconds();
		if (Wall - LastLogAt >= LogGap)
		{
			LastLogAt = Wall;
			UE_LOG(LogS47OneNear, Display, TEXT("S47: near %s %.2f from %s (%s) at %.1f m"), bAbove ? TEXT("up") : TEXT("down"), Now,
				From.IsEmpty() ? TEXT("nothing") : *From, KindName(FromKind), Metres);
		}
	}
}

double S47OneNear::Value() { return On() ? S47OneNearLocal::Now : 0.0; }

double S47OneNear::Gear()
{
	if (!On()) return 0;
	const double Quiet = FMath::Clamp(S47Cryptid::Here(), 0.0, 1.0);
	return FMath::Clamp(S47OneNearLocal::Now * (1.0 - Quiet), 0.0, 1.0);
}

FString S47OneNear::Source() { return On() ? S47OneNearLocal::From : FString(); }
double S47OneNear::SourceMetres() { return On() ? S47OneNearLocal::Metres : 0.0; }

FString S47OneNear::Describe()
{
	using namespace S47OneNearLocal;
	if (!On()) return TEXT("Near: s47.presence.OneNear 0 (the lamp, the receivers and SIDEBAND as before)");
	return FString::Printf(TEXT("Near %.2f from %s (%s, %.1f m); the gear reads %.2f (cryptid quiet %.2f): lamp flicker %.2f, receiver static %.2f; SIDEBAND presence %.2f"),
		Now, From.IsEmpty() ? TEXT("nothing real") : *From, KindName(FromKind), Metres, Gear(), FMath::Clamp(S47Cryptid::Here(), 0.0, 1.0),
		FS47GearFlicker::LampFlicker(Gear()), FS47GearFlicker::RadioBreak(Gear()), Value());
}

bool S47OneNear::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&Lines, &bOk](bool bCond, const TCHAR* What) { Lines.Add(FString::Printf(TEXT("%s one near: %s"), bCond ? TEXT("ok") : TEXT("FAIL"), What)); bOk &= bCond; };
	// the mapping's ends, and smooth between
	Check(Map(BodyFar, EKind::Body) == 0 && Map(40, EKind::Body) == 0 && Map(BodyFull, EKind::Body) == 1 && Map(.5, EKind::Body) == 1
		&& FMath::IsNearlyEqual(Map((BodyFar + BodyFull) / 2, EKind::Body), .5, 1e-6), TEXT("a body: 0 at 20 m and beyond, 1 at 3 m and nearer, a half between"));
	Check(Map(CraftFar, EKind::Craft) == 0 && Map(CraftFull, EKind::Craft) == 1 && FMath::IsNearlyEqual(Map((CraftFar + CraftFull) / 2, EKind::Craft), .5, 1e-6)
		&& Map(60, EKind::Body) == 0 && Map(60, EKind::Craft) > .5, TEXT("a craft: 0 at 150 m, 1 at 30 m; a body as far is nothing"));
	{
		bool bRises = true, bSoft = true;
		double Prev = 0;
		for (double D = 22; D >= 2; D -= .25) { const double K = Map(D, EKind::Body); bRises &= K >= Prev; bSoft &= K - Prev < .05; Prev = K; }
		Check(bRises && bSoft && Map(-1, EKind::Body) == 1 && Map(std::numeric_limits<double>::quiet_NaN(), EKind::Body) == 0 && Map(5, EKind::None) == 0, TEXT("it only rises as it comes, with no step (smoothstep)"));
	}
	// what counts: real bodies and close craft only
	Check(KindOf(TEXT("body:3")) == EKind::Body && KindOf(TEXT("visit")) == EKind::Body && KindOf(TEXT("door")) == EKind::Body && KindOf(TEXT("highway")) == EKind::Craft
		&& KindOf(TEXT("ufo:craft")) == EKind::Craft && KindOf(TEXT("director:close_pass")) == EKind::Craft, TEXT("the small ones, a visit's body, the door, the highway's light and the craft up close count"));
	Check(KindOf(TEXT("dev")) == EKind::None && KindOf(TEXT("script:haunt_waits")) == EKind::None && KindOf(TEXT("dread:echo")) == EKind::None
		&& KindOf(TEXT("script:cryptid_quiet")) == EKind::None && KindOf(TEXT("marks")) == EKind::None && KindOf(TEXT("ring")) == EKind::None
		&& KindOf(TEXT("rx:answer")) == EKind::None && KindOf(TEXT("event:x")) == EKind::None, TEXT("no fakes: F10's made-up one, the felt cues, the dread, a hush, what was left behind"));
	// nothing near is 0
	{
		const FVector Eye(0, 1.7, 0);
		auto Src = [](const TCHAR* Id, const FVector& At, bool bComing, bool bResidual)
		{
			FS47OmenSource S; S.Id = Id; S.At = At; S.Severity = .8; S.Reach = 60; S.bComing = bComing; S.bResidual = bResidual; return S;
		};
		const TArray<FVector> NoCryptids;
		Check(Target(Eye, {}, NoCryptids) == 0, TEXT("nothing out: 0"));
		FS47OmenSource Hush = Src(TEXT("script:cryptid_quiet"), Eye, false, false); Hush.bHushOnly = true;
		const TArray<FS47OmenSource> Fakes = { Src(TEXT("dev"), Eye + FVector(2, 0, 0), false, false), Src(TEXT("script:attention_felt"), Eye, false, false), Src(TEXT("dread:call"), Eye, false, false),
			Src(TEXT("visit"), Eye + FVector(2, 0, 0), true, false), Src(TEXT("marks"), Eye, false, true), Hush, Src(TEXT("body:1"), Eye + FVector(30, 0, 0), false, false) };
		Check(Target(Eye, Fakes, NoCryptids) == 0, TEXT("only fakes, cues, a sign before the body, what was left and a body 30 m off: 0"));
		FString Why; double Dist = 0; EKind Kd = EKind::None;
		const TArray<FS47OmenSource> Real = { Src(TEXT("body:2"), Eye + FVector(3, 0, 0), false, false), Src(TEXT("highway"), Eye + FVector(0, 100, 0), false, false) };
		Check(Target(Eye, Real, NoCryptids, &Why, &Dist, &Kd) == 1 && Why == TEXT("body:2") && FMath::IsNearlyEqual(Dist, 3.0) && Kd == EKind::Body, TEXT("a body at 3 m: 1, and it says which"));
		const TArray<FVector> OneCryptid = { Eye + FVector(0, 0, 11.5) };
		Check(FMath::IsNearlyEqual(Target(Eye, {}, OneCryptid, &Why), .5, 1e-6) && Why == TEXT("cryptid"), TEXT("a cryptid's body counts as a body"));
	}
	// the easing: quick up, slower down, the same at 30 and 60 frames a second, and all the way to 0
	{
		double Up = 0; for (int32 I = 0; I < 15; ++I) Up = Ease(Up, 1, 1.0 / 60);
		double Down = 1; for (int32 I = 0; I < 15; ++I) Down = Ease(Down, 0, 1.0 / 60);
		Check(Up > .55 && Up < .7 && Down > .75, TEXT("up in about a quarter second, down over more than a second"));
		double A = 0, B = 0; for (int32 I = 0; I < 30; ++I) A = Ease(A, .8, 1.0 / 30); for (int32 I = 0; I < 60; ++I) B = Ease(B, .8, 1.0 / 60);
		double Gone = 1; for (int32 I = 0; I < 600; ++I) Gone = Ease(Gone, 0, 1.0 / 60);
		Check(FMath::IsNearlyEqual(A, B, 1e-6) && Gone == 0 && Ease(.4, 1, 0) == .4 && Ease(.4, 1, std::numeric_limits<double>::quiet_NaN()) == .4, TEXT("frame-rate independent, settles at 0, holds with no time"));
	}
	// the switch: 0 leaves everything as it was
	{
		const double KeepNow = S47OneNearLocal::Now;
		const FString KeepFrom = S47OneNearLocal::From;
		{
			FTestHold Off(0);
			S47OneNearLocal::Now = .9;
			const bool bZero = Value() == 0 && Gear() == 0 && Source().IsEmpty();
			Frame(nullptr, .1);
			const bool bCleared = S47OneNearLocal::Now == 0;
			// what the gear and SIDEBAND combine with: max(x, 0) is x, so with the switch off they are what they were
			bool bSame = true;
			for (double K : { 0.0, .1, .3, .7, 1.0 })
				bSame &= FS47GearFlicker::LampFlicker(FMath::Max(K, Gear())) == FS47GearFlicker::LampFlicker(K) && FS47GearFlicker::RadioBreak(FMath::Max(K, Gear())) == FS47GearFlicker::RadioBreak(K)
					&& FMath::Max(K, Value()) == K;
			Check(bZero && bCleared && bSame && Describe().Contains(TEXT("OneNear 0")), TEXT("s47.presence.OneNear 0: Near and the gear's read 0, the lamp, the receivers and SIDEBAND untouched"));
		}
		{
			FTestHold OnHold(1);
			Frame(nullptr, .1);
			Check(Value() == 0 && Source().IsEmpty(), TEXT("on, outside Freeform play: 0"));
		}
		S47OneNearLocal::Now = KeepNow; S47OneNearLocal::From = KeepFrom;
	}
	return bOk;
}
