#include "S47OneNear.h"

#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "S47AnchorActs.h"
#include "S47Cryptid.h"
#include "S47Freeform.h"
#include "S47GearFlicker.h"
#include "S47Main.h"
#include "S47Omen.h"
#include "S47PassCurve.h"
#include "S47Three.h"
#include "S47TownAnchors.h"
#include "S47Walker.h"
#include <limits>

DEFINE_LOG_CATEGORY_STATIC(LogS47OneNear, Log, All);

namespace S47OneNearLocal
{
	TAutoConsoleVariable<int32> CvOneNear(TEXT("s47.presence.OneNear"), 1,
		TEXT("PROXIMITY-ONE-20261203 (NattForNatt PLAN item 5): one nearness value (0 at 20 m, 1 at 3 m from the nearest real body; a close craft 150 m to 30 m), ")
		TEXT("eased, drives the lamp's flicker and sag, the receivers' static and SIDEBAND's presence together (each max-combined with its own, under its own caps; ")
		TEXT("in a cryptid's quiet the gear still reads nothing). Never fakes, cues or the night floor's lies. 0: exactly as before."), ECVF_Default);
	TAutoConsoleVariable<int32> CvNearOne(TEXT("s47.near.One"), 1,
		TEXT("NEAR-ONE-20261204 (NattForNatt PLAN item 5): 1 the one nearness value (s47.presence.OneNear) also hears the craft's lights over a place ")
		TEXT("(the farm's, the town's and the response lights, the flyover, the dusk orbs: as a craft, 150 m to 30 m) and the anchors' acts while shown ")
		TEXT("(a figure as a body, a light as a craft), and logs \"S47: nearness <band>\" once per change of band. 0: exactly as before."), ECVF_Default);
	TAutoConsoleVariable<int32> CvLampsCrickets(TEXT("s47.near.LampsCrickets"), 1,
		TEXT("NEAR-ONE-20261204 (NattForNatt PLAN item 6): 1 the lamps and crickets of the pass curve (s47.night.PassCurve) take their target from the ")
		TEXT("one nearness value: the strongest craft by horizontal distance (400 m to 60 m, as the curve had it) or anything near (Near), the larger. ")
		TEXT("Needs s47.presence.OneNear. 0: the curve looks at the omen's crafts itself, exactly as before."), ECVF_Default);
	int32 TestOn = -1, TestWide = -1, TestLamps = -1;
	double LastLogAt = -1e9;
	// Everything a session holds (FState: the self-test saves and puts back the whole of it).
	struct FState
	{
		double Now = 0, NowSb = 0, Metres = 0, ClassifyIn = 0, LastClock = -1, Pass = 0, PassMetres = 0;
		FString From, PassFrom;
		int32 Band = 0;
		S47OneNear::EKind FromKind = S47OneNear::EKind::None;
		bool bAbove = false, bLive = false;
		const void* Session = nullptr;
		int32 Seed = 0;
	};
	FState St;
	// Reused between readings (no allocation a frame once they have grown).
	TArray<S47OneNear::FCandidate> Cands;
	TArray<FVector> CryptidBuf;
}

bool S47OneNear::On()
{
	using namespace S47OneNearLocal;
	return TestOn >= 0 ? TestOn != 0 : CvOneNear.GetValueOnAnyThread() != 0;
}

S47OneNear::FTestHold::FTestHold(int32 bOn) : Was(S47OneNearLocal::TestOn) { S47OneNearLocal::TestOn = bOn; }
S47OneNear::FTestHold::~FTestHold() { S47OneNearLocal::TestOn = Was; }

bool S47OneNear::Wide()
{
	using namespace S47OneNearLocal;
	return On() && (TestWide >= 0 ? TestWide != 0 : CvNearOne.GetValueOnAnyThread() != 0);
}

bool S47OneNear::LampsCrickets()
{
	using namespace S47OneNearLocal;
	return On() && (TestLamps >= 0 ? TestLamps != 0 : CvLampsCrickets.GetValueOnAnyThread() != 0);
}

int32 S47OneNear::BandOf(int32 Was, double V)
{
	V = FMath::IsFinite(V) ? FMath::Clamp(V, 0.0, 1.0) : 0.0;
	const double Edge[3] = { BandFaint, BandNear, BandClose };
	int32 Raw = 0;
	while (Raw < 3 && V >= Edge[Raw]) ++Raw;
	Was = FMath::Clamp(Was, 0, 3);
	if (Raw > Was) { int32 B = Was; while (B < 3 && V >= Edge[B] + BandMargin) ++B; return B; }
	if (Raw < Was) { int32 B = Was; while (B > 0 && V < Edge[B - 1] - BandMargin) --B; return B; }
	return Was;
}

const TCHAR* S47OneNear::BandName(int32 Band)
{
	return Band >= 3 ? TEXT("close") : Band == 2 ? TEXT("near") : Band == 1 ? TEXT("faint") : TEXT("none");
}

S47OneNear::EKind S47OneNear::KindOfWide(const FString& OmenId)
{
	const EKind Old = KindOf(OmenId);
	if (Old != EKind::None) return Old;
	// the craft's lights over a place (S47Omen::Gather: the Director's lights events and the dusk orbs)
	if (OmenId == TEXT("director:farm_lights") || OmenId == TEXT("director:town_lights") || OmenId == TEXT("director:response_lights")
		|| OmenId == TEXT("director:flyover") || OmenId.StartsWith(TEXT("orb:"))) return EKind::Craft;
	return EKind::None;
}

S47OneNear::EKind S47OneNear::AnchorKind(bool bFigure, bool bLight)
{
	return bFigure ? EKind::Body : bLight ? EKind::Craft : EKind::None;
}

double S47OneNear::LampsTarget(double Pass, double Near)
{
	Pass = FMath::IsFinite(Pass) ? FMath::Clamp(Pass, 0.0, 1.0) : 0.0;
	Near = FMath::IsFinite(Near) ? FMath::Clamp(Near, 0.0, 1.0) : 0.0;
	return FMath::Max(Pass, Near);
}

bool S47OneNear::PassesOver(const FString& OmenId)
{
	return S47PassCurve::IsCraftSource(OmenId) || OmenId == TEXT("director:farm_lights") || OmenId == TEXT("director:town_lights") || OmenId == TEXT("director:flyover");
}

double S47OneNear::PassOf(const FVector& Eye, const TArray<FCandidate>& Candidates, int32& OutIndex)
{
	double Top = 0;
	OutIndex = INDEX_NONE;
	if (Eye.ContainsNaN()) return 0;
	for (int32 I = 0; I < Candidates.Num(); ++I)
	{
		const FCandidate& C = Candidates[I];
		if (C.Kind != EKind::Craft || !C.bPasses) continue;
		const double Got = S47PassCurve::TargetFor(FVector2D(C.At.X - Eye.X, C.At.Z - Eye.Z).Size());
		if (Got > Top) { Top = Got; OutIndex = I; }
	}
	return Top;
}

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
	if (OmenId.StartsWith(TEXT("body:")) || OmenId.StartsWith(TEXT("field:")) || OmenId.StartsWith(TEXT("ticker:"))) return EKind::Body;
	if (OmenId.StartsWith(TEXT("ufo:")) || OmenId == TEXT("lure:pacer")) return EKind::Craft;
	if (OmenId.StartsWith(TEXT("lure:"))) return EKind::Body;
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

double S47OneNear::Weight(double Severity)
{
	return FMath::IsFinite(Severity) ? FMath::Clamp(Severity / SevFull, 0.0, 1.0) : 0.0;
}

double S47OneNear::SidebandOf(double Contribution, EKind Kind)
{
	const double C = FMath::IsFinite(Contribution) ? FMath::Clamp(Contribution, 0.0, 1.0) : 0.0;
	if (Kind != EKind::Craft) return C;
	return FMath::Clamp((C - CraftSideband) / (1.0 - CraftSideband), 0.0, 1.0);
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

void S47OneNear::Classify(const TArray<FS47OmenSource>& Sources, const TArray<FVector>& Cryptids, TArray<FCandidate>& Out, bool bWide, bool bPass)
{
	Out.Reset();
	for (const FS47OmenSource& Src : Sources)
	{
		if (Src.bResidual || Src.bHushOnly || Src.Severity <= 0 || Src.At.ContainsNaN()) continue;
		const EKind SrcKind = bWide ? KindOfWide(Src.Id) : KindOf(Src.Id);
		if (SrcKind == EKind::None) continue;
		// NEAR-ONE: a passing craft only coming still takes the lamps' curve (as S47PassCurve read it), never Near
		const bool bPassOnly = Src.bComing, bPasses = SrcKind == EKind::Craft && PassesOver(Src.Id);
		if (bPassOnly && !(bPass && bPasses)) continue;
		FCandidate& C = Out.AddDefaulted_GetRef();
		C.Id = Src.Id; C.At = Src.At; C.Kind = SrcKind; C.Weight = Weight(Src.Severity); C.bPassOnly = bPassOnly; C.bPasses = bPasses;
	}
	for (const FVector& Body : Cryptids)
	{
		if (Body.ContainsNaN()) continue;
		FCandidate& C = Out.AddDefaulted_GetRef();
		C.Id = TEXT("cryptid"); C.At = Body; C.Kind = EKind::Body; C.Weight = 1;
	}
}

double S47OneNear::Best(const FVector& Eye, const TArray<FCandidate>& Candidates, double& OutSideband, int32& OutIndex, double& OutMetres)
{
	double Top = 0, TopSb = 0;
	OutIndex = INDEX_NONE; OutMetres = 0;
	if (!Eye.ContainsNaN())
	{
		for (int32 I = 0; I < Candidates.Num(); ++I)
		{
			const FCandidate& C = Candidates[I];
			if (C.bPassOnly) continue; // NEAR-ONE: only the lamps' curve reads a craft that is only coming
			const double Dist = FVector::Distance(Eye, C.At);
			const double Got = Map(Dist, C.Kind) * C.Weight;
			TopSb = FMath::Max(TopSb, SidebandOf(Got, C.Kind));
			if (Got > Top) { Top = Got; OutIndex = I; OutMetres = Dist; }
		}
	}
	OutSideband = TopSb;
	return Top;
}

double S47OneNear::Target(const FVector& Eye, const TArray<FS47OmenSource>& Sources, const TArray<FVector>& Cryptids, FString* OutFrom, double* OutMetres, EKind* OutKind, double* OutSideband)
{
	TArray<FCandidate> Got;
	Classify(Sources, Cryptids, Got);
	double Sb = 0, Dist = 0;
	int32 Index = INDEX_NONE;
	const double Top = Best(Eye, Got, Sb, Index, Dist);
	if (OutFrom) *OutFrom = Got.IsValidIndex(Index) ? Got[Index].Id : FString();
	if (OutMetres) *OutMetres = Dist;
	if (OutKind) *OutKind = Got.IsValidIndex(Index) ? Got[Index].Kind : EKind::None;
	if (OutSideband) *OutSideband = Sb;
	return Top;
}

void S47OneNear::Reset()
{
	using namespace S47OneNearLocal;
	St = FState();
	Cands.Reset();
}

void S47OneNear::Frame(US47Main* M, double Dt)
{
	using namespace S47OneNearLocal;
	if (!On() || !M || !M->IsFreeform() || !M->Freeform.IsValid() || M->Mode != US47Main::EMode::Play || !M->Omen.IsValid() || !M->Player)
	{
		if (St.bLive || St.Now > 0 || St.NowSb > 0 || !St.From.IsEmpty() || St.bAbove) Reset();
		return;
	}
	// a new session, or a Continue (the same session's clock put back): nothing carried over
	const void* ThisSession = M->Freeform.Get();
	const int32 SessionSeed = M->Freeform->Seed();
	const double NowClock = M->Freeform->Clock();
	if (ThisSession != St.Session || SessionSeed != St.Seed || (St.LastClock >= 0 && NowClock < St.LastClock - 1.0))
	{
		Reset();
		St.Session = ThisSession; St.Seed = SessionSeed;
	}
	St.LastClock = NowClock;
	St.bLive = true;
	// only the pause menu holds it; a paper or a panel open, it goes on (the omen's last reading)
	if (M->bPausedByMenu || !FMath::IsFinite(Dt) || Dt <= 0) return;
	St.ClassifyIn -= Dt;
	if (St.ClassifyIn <= 0)
	{
		St.ClassifyIn = ClassifyEvery;
		S47Cryptid::Bodies(CryptidBuf);
		const bool bWide = Wide(), bLamps = LampsCrickets();
		Classify(M->Omen->Sources(), CryptidBuf, Cands, bWide, bLamps);
		// NEAR-ONE (s47.near.One): the anchors' acts while shown, where they are drawn (the scene's three-space, as the eyes)
		if (bWide)
		{
			auto AddAnchor = [](const TCHAR* Id, const FVector& At, bool bFigure, bool bLight)
			{
				const EKind AnchorK = AnchorKind(bFigure, bLight);
				if (AnchorK == EKind::None || At.ContainsNaN()) return;
				FCandidate& C = Cands.AddDefaulted_GetRef();
				C.Id = Id; C.At = At; C.Kind = AnchorK; C.Weight = Weight(bFigure ? .65 : .6); C.bPasses = AnchorK == EKind::Craft; // (an anchor's light passes over its place)
			};
			S47AnchorActs::EAct Act = S47AnchorActs::EAct::Handprint;
			FVector At = FVector::ZeroVector;
			if (S47AnchorActs::ShownAct(Act, At))
			{
				const S47AnchorActs::FDef& D = S47AnchorActs::Def(Act);
				using AA = S47AnchorActs::EAct;
				AddAnchor(D.Id, At, D.bFigure, Act == AA::MarkInSky || Act == AA::GlowBehind || Act == AA::WagonSearch || Act == AA::LightRises);
			}
			if (const TCHAR* TownId = S47TownAnchors::HoldingNow())
				if (const S47TownAnchors::FDef* D = S47TownAnchors::Find(TownId); D && S47TownAnchors::ShownAt(At))
					AddAnchor(D->Id, At, D->bFigure, D->Act == S47TownAnchors::EAct::LightOver || D->Act == S47TownAnchors::EAct::LightSweep);
		}
	}
	const FVector Eye = S47Three::ToThree(M->Player->EyeUE());
	double WantSb = 0, WantM = 0;
	int32 Index = INDEX_NONE;
	const double Want = Best(Eye, Cands, WantSb, Index, WantM);
	St.Now = Ease(St.Now, Want, Dt);
	St.NowSb = Ease(St.NowSb, WantSb, Dt);
	if (Cands.IsValidIndex(Index))
	{
		const FCandidate& C = Cands[Index];
		if (!St.From.Equals(C.Id, ESearchCase::CaseSensitive)) St.From = C.Id;
		St.Metres = WantM; St.FromKind = C.Kind;
	}
	else if (St.Now <= 0) { if (!St.From.IsEmpty()) St.From.Reset(); St.Metres = 0; St.FromKind = EKind::None; }
	// NEAR-ONE (s47.near.LampsCrickets): the craft's pass on the lamps' scale, for S47PassCurve (it eases it itself)
	if (LampsCrickets())
	{
		int32 PassIndex = INDEX_NONE;
		St.Pass = PassOf(Eye, Cands, PassIndex);
		if (Cands.IsValidIndex(PassIndex))
		{
			if (!St.PassFrom.Equals(Cands[PassIndex].Id, ESearchCase::CaseSensitive)) St.PassFrom = Cands[PassIndex].Id;
			St.PassMetres = FVector2D(Cands[PassIndex].At.X - Eye.X, Cands[PassIndex].At.Z - Eye.Z).Size();
		}
		else if (!St.PassFrom.IsEmpty()) { St.PassFrom.Reset(); St.PassMetres = 0; }
	}
	else if (St.Pass > 0 || !St.PassFrom.IsEmpty()) { St.Pass = 0; St.PassFrom.Reset(); St.PassMetres = 0; }
	// NEAR-ONE (s47.near.One): one line each time Near changes band
	if (Wide())
	{
		const int32 NewBand = BandOf(St.Band, St.Now);
		if (NewBand != St.Band)
		{
			UE_LOG(LogS47OneNear, Display, TEXT("S47: nearness %s (was %s) %.2f from %s (%s) at %.1f m; pass %.2f from %s; sideband %.2f"), BandName(NewBand), BandName(St.Band), St.Now,
				St.From.IsEmpty() ? TEXT("nothing") : *St.From, KindName(St.FromKind), St.Metres, St.Pass, St.PassFrom.IsEmpty() ? TEXT("nothing") : *St.PassFrom, St.NowSb);
			St.Band = NewBand;
		}
	}
	else St.Band = 0;
	const bool bWas = St.bAbove;
	St.bAbove = St.bAbove ? St.Now >= LogDown : St.Now >= LogUp;
	if (St.bAbove != bWas)
	{
		const double Wall = FPlatformTime::Seconds();
		if (Wall - LastLogAt >= LogGap)
		{
			LastLogAt = Wall;
			UE_LOG(LogS47OneNear, Display, TEXT("S47: near %s %.2f from %s (%s) at %.1f m"), St.bAbove ? TEXT("up") : TEXT("down"), St.Now,
				St.From.IsEmpty() ? TEXT("nothing") : *St.From, KindName(St.FromKind), St.Metres);
		}
	}
}

double S47OneNear::Value() { return On() && S47OneNearLocal::St.bLive ? S47OneNearLocal::St.Now : 0.0; }
double S47OneNear::Sideband() { return On() && S47OneNearLocal::St.bLive ? S47OneNearLocal::St.NowSb : 0.0; }
bool S47OneNear::Live() { return On() && S47OneNearLocal::St.bLive; }
double S47OneNear::Pass() { return LampsCrickets() && S47OneNearLocal::St.bLive ? S47OneNearLocal::St.Pass : 0.0; }
FString S47OneNear::PassSource() { return LampsCrickets() && S47OneNearLocal::St.bLive ? S47OneNearLocal::St.PassFrom : FString(); }
int32 S47OneNear::Band() { return Wide() && S47OneNearLocal::St.bLive ? S47OneNearLocal::St.Band : 0; }

double S47OneNear::Gear()
{
	const double V = Value();
	if (V <= 0) return 0;
	const double Quiet = FMath::Clamp(S47Cryptid::Here(), 0.0, 1.0);
	return FMath::Clamp(V * (1.0 - Quiet), 0.0, 1.0);
}

FString S47OneNear::Source() { return On() && S47OneNearLocal::St.bLive ? S47OneNearLocal::St.From : FString(); }
double S47OneNear::SourceMetres() { return On() && S47OneNearLocal::St.bLive ? S47OneNearLocal::St.Metres : 0.0; }

FString S47OneNear::Describe()
{
	using namespace S47OneNearLocal;
	if (!On()) return TEXT("Near: s47.presence.OneNear 0 (the lamp, the receivers and SIDEBAND as before)");
	if (!St.bLive) return TEXT("Near: not in Freeform play (0)");
	const FString Base = FString::Printf(TEXT("Near %.2f from %s (%s, %.1f m); the gear reads %.2f (cryptid quiet %.2f): lamp flicker %.2f, receiver static %.2f; SIDEBAND presence %.2f"),
		St.Now, St.From.IsEmpty() ? TEXT("nothing real") : *St.From, KindName(St.FromKind), St.Metres, Gear(), FMath::Clamp(S47Cryptid::Here(), 0.0, 1.0),
		FS47GearFlicker::LampFlicker(Gear()), FS47GearFlicker::RadioBreak(Gear()), Sideband());
	// NEAR-ONE: the band and the lamps' and crickets' share
	const FString Band = Wide() ? FString::Printf(TEXT("; band %s"), BandName(St.Band)) : FString(TEXT("; s47.near.One 0"));
	const FString Lamps = LampsCrickets() ? FString::Printf(TEXT("; lamps target %.2f, crickets %.2f (pass %.2f from %s, %.0f m)"), LampsTarget(St.Pass, Gear()), LampsTarget(St.Pass, St.Now), St.Pass,
		St.PassFrom.IsEmpty() ? TEXT("nothing") : *St.PassFrom, St.PassMetres) : FString(TEXT("; s47.near.LampsCrickets 0 (the curve looks itself)"));
	return Base + Band + Lamps;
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
		&& KindOf(TEXT("ufo:craft")) == EKind::Craft && KindOf(TEXT("director:close_pass")) == EKind::Craft
		&& KindOf(TEXT("field:chase")) == EKind::Body && KindOf(TEXT("ticker:pulse")) == EKind::Body
		&& KindOf(TEXT("lure:voice")) == EKind::Body && KindOf(TEXT("lure:pacer")) == EKind::Craft,
		TEXT("the small ones, a visit's body, the door, the highway's light, field/lure/ticker sources and the craft up close count"));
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
		// by how dangerous: the roof's steps (0.25) at 3 m are under half the Pale One's at the door (0.85)
		FS47OmenSource Steps = Src(TEXT("director:roof_steps"), Eye + FVector(3, 0, 0), false, false); Steps.Severity = .25;
		FS47OmenSource Pale = Src(TEXT("visit"), Eye + FVector(3, 0, 0), false, false); Pale.Severity = .85;
		const double StepsK = Target(Eye, { Steps }, NoCryptids), PaleK = Target(Eye, { Pale }, NoCryptids);
		Check(FMath::IsNearlyEqual(StepsK, .25 / SevFull, 1e-6) && PaleK == 1 && FS47GearFlicker::LampFlicker(StepsK) < .5 * FS47GearFlicker::LampFlicker(PaleK)
			&& Weight(0) == 0 && Weight(SevFull) == 1 && Weight(2) == 1, TEXT("weighed by severity: the steps on the roof never flicker the lamp like the Pale One at the door; the ends kept"));
		// SIDEBAND: a craft only past CraftSideband (no step), the bodies as Near; the lamp and the radio keep the craft's range
		double Sb = 1;
		const double FarCraft = Target(Eye, { Src(TEXT("ufo:craft"), Eye + FVector(0, 140, 0), false, false) }, NoCryptids, nullptr, nullptr, nullptr, &Sb);
		const double FarSb = Sb;
		const double NearCraft = Target(Eye, { Src(TEXT("ufo:craft"), Eye + FVector(0, 30, 0), false, false) }, NoCryptids, nullptr, nullptr, nullptr, &Sb);
		const double NearSb = Sb;
		const double BodyK = Target(Eye, { Src(TEXT("body:4"), Eye + FVector(8, 0, 0), false, false) }, NoCryptids, nullptr, nullptr, nullptr, &Sb);
		Check(FarCraft > 0 && FarSb == 0 && NearCraft == 1 && NearSb == 1 && BodyK > 0 && Sb == BodyK && SidebandOf(CraftSideband, EKind::Craft) == 0
			&& SidebandOf(.3, EKind::Body) == .3 && SidebandOf(.65, EKind::Craft) > 0 && SidebandOf(.65, EKind::Craft) < .65,
			TEXT("SIDEBAND: a craft 140 m off moves the lamp, not the music; at 30 m both; a body the same for both"));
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
	// NEAR-ONE-20261204: the wider hearing, the anchors, the lamps' and crickets' pass and the bands
	{
		Check(KindOfWide(TEXT("director:farm_lights")) == EKind::Craft && KindOfWide(TEXT("director:flyover")) == EKind::Craft && KindOfWide(TEXT("orb:2")) == EKind::Craft
			&& KindOfWide(TEXT("director:town_lights")) == EKind::Craft && KindOfWide(TEXT("director:response_lights")) == EKind::Craft
			&& KindOf(TEXT("director:farm_lights")) == EKind::None && KindOf(TEXT("orb:2")) == EKind::None
			&& KindOfWide(TEXT("visit")) == EKind::Body && KindOfWide(TEXT("dev")) == EKind::None && KindOfWide(TEXT("script:attention_felt")) == EKind::None
			&& KindOfWide(TEXT("marks")) == EKind::None && KindOfWide(TEXT("dread:call")) == EKind::None,
			TEXT("s47.near.One hears the lights over a place as a craft; KindOf as before; still no fakes, cues or what was left"));
		Check(AnchorKind(true, false) == EKind::Body && AnchorKind(true, true) == EKind::Body && AnchorKind(false, true) == EKind::Craft && AnchorKind(false, false) == EKind::None,
			TEXT("an anchor's figure is a body, its light a craft, a mark or a sound nothing"));
		const FVector Eye(0, 1.7, 0);
		auto Src = [](const TCHAR* Id, const FVector& At, bool bComing)
		{
			FS47OmenSource S; S.Id = Id; S.At = At; S.Severity = .8; S.Reach = 200; S.bComing = bComing; return S;
		};
		const TArray<FVector> NoCryptids;
		// a craft only coming: the lamps' curve hears it (as S47PassCurve did), Near never; a coming body nowhere
		const TArray<FS47OmenSource> Coming = { Src(TEXT("ufo:craft"), Eye + FVector(40, 90, 0), true), Src(TEXT("visit"), Eye + FVector(2, 0, 0), true) };
		TArray<FCandidate> Old, WithPass;
		Classify(Coming, NoCryptids, Old);
		Classify(Coming, NoCryptids, WithPass, false, true);
		double Sb = 0, Dm = 0; int32 Ix = INDEX_NONE, PassIx = INDEX_NONE;
		Check(Old.Num() == 0 && WithPass.Num() == 1 && WithPass[0].bPassOnly && Best(Eye, WithPass, Sb, Ix, Dm) == 0 && Ix == INDEX_NONE
			&& PassOf(Eye, WithPass, PassIx) == 1 && PassIx == 0, TEXT("a craft only coming dims the lamps, not Near; a coming body nothing; both off as before"));
		// the pass reading is the curve's own look: the old four crafts by horizontal distance give the same target as before
		bool bSame = true;
		for (double Flat : { 30.0, 60.0, 150.0, 230.0, 399.0, 650.0 })
		{
			const TArray<FS47OmenSource> Crafts = { Src(TEXT("ufo:craft"), Eye + FVector(Flat, 120, 0), false), Src(TEXT("highway"), Eye + FVector(0, 30, Flat + 90), false),
				Src(TEXT("director:close_pass"), Eye + FVector(-Flat - 40, 80, 0), true), Src(TEXT("body:1"), Eye + FVector(Flat * .1, 0, 0), false),
				Src(TEXT("night:landing"), Eye + FVector(Flat * .2, 10, 0), false), Src(TEXT("ufo:landing"), Eye + FVector(0, 20, Flat * .2), true), Src(TEXT("orb:1"), Eye + FVector(Flat * .1, 5, 0), false) };
			double OldT = 0;
			for (const FS47OmenSource& C : Crafts) if (S47PassCurve::IsCraftSource(C.Id)) OldT = FMath::Max(OldT, S47PassCurve::TargetFor(FVector2D(C.At.X - Eye.X, C.At.Z - Eye.Z).Size()));
			TArray<FCandidate> Got;
			Classify(Crafts, NoCryptids, Got, true, true);
			int32 GotIx = INDEX_NONE;
			bSame &= FMath::IsNearlyEqual(PassOf(Eye, Got, GotIx), OldT, 1e-12);
		}
		Check(bSame && LampsTarget(.3, .8) == .8 && LampsTarget(.9, .2) == .9 && LampsTarget(std::numeric_limits<double>::quiet_NaN(), 2) == 1,
			TEXT("the lamps' pass from the one provider is the curve's own target for the crafts it read; a body near takes it up too (the larger)"));
		// only a craft really passing over a place dims the lamps: not a far light, a landing, the window flood, an orb, the car's, being taken
		{
			bool bNone = true;
			for (const TCHAR* Id : { TEXT("director:response_lights"), TEXT("night:landing"), TEXT("ufo:landing"), TEXT("ufo:saro"), TEXT("orb:1"), TEXT("night:car_light"),
				TEXT("night:car_dies"), TEXT("night:big_night"), TEXT("taken"), TEXT("mission:saucer"), TEXT("lure:pacer") })
			{
				TArray<FCandidate> Got;
				Classify({ Src(Id, Eye + FVector(10, 30, 0), false), Src(Id, Eye + FVector(0, 30, 15), true) }, NoCryptids, Got, true, true);
				int32 GotIx = INDEX_NONE;
				bNone &= PassOf(Eye, Got, GotIx) == 0 && GotIx == INDEX_NONE && !PassesOver(Id);
			}
			bool bSome = true;
			for (const TCHAR* Id : { TEXT("director:farm_lights"), TEXT("director:town_lights"), TEXT("director:flyover"), TEXT("ufo:craft"), TEXT("ufo:car"), TEXT("highway") })
			{
				TArray<FCandidate> Got;
				Classify({ Src(Id, Eye + FVector(10, 80, 0), false) }, NoCryptids, Got, true, true);
				int32 GotIx = INDEX_NONE;
				bSome &= PassOf(Eye, Got, GotIx) == 1 && GotIx == 0;
			}
			Check(bNone && bSome, TEXT("the lamps and crickets: a far light, a landing, the window flood, an orb, the car's light, being taken: never; the lights over a place and the passes: yes"));
		}
		// the bands, with a margin both ways
		Check(BandOf(0, 0) == 0 && BandOf(0, .06) == 0 && BandOf(0, .09) == 1 && BandOf(1, .03) == 1 && BandOf(1, .01) == 0 && BandOf(1, .32) == 1 && BandOf(1, .34) == 2
			&& BandOf(0, .95) == 3 && BandOf(3, .68) == 3 && BandOf(3, .6) == 2 && BandOf(3, 0) == 0 && BandOf(2, std::numeric_limits<double>::quiet_NaN()) == 0
			&& FString(BandName(0)) == TEXT("none") && FString(BandName(3)) == TEXT("close"), TEXT("the log's bands: none, faint, near, close, left and entered only past a margin"));
	}
	// the switch: 0 leaves everything as it was; on, nothing outside Freeform play (the whole state saved and put back round it)
	{
		const S47OneNearLocal::FState Kept = S47OneNearLocal::St;
		const TArray<FCandidate> KeptCands = S47OneNearLocal::Cands;
		{
			FTestHold Off(0);
			S47OneNearLocal::St.Now = S47OneNearLocal::St.NowSb = .9; S47OneNearLocal::St.bLive = true;
			const bool bZero = Value() == 0 && Sideband() == 0 && Gear() == 0 && Source().IsEmpty();
			Frame(nullptr, .1);
			const bool bCleared = S47OneNearLocal::St.Now == 0 && !S47OneNearLocal::St.bLive;
			// what the gear and SIDEBAND combine with: max(x, 0) is x, so with the switch off they are what they were
			bool bSame = true;
			for (double K : { 0.0, .1, .3, .7, 1.0 })
				bSame &= FS47GearFlicker::LampFlicker(FMath::Max(K, Gear())) == FS47GearFlicker::LampFlicker(K) && FS47GearFlicker::RadioBreak(FMath::Max(K, Gear())) == FS47GearFlicker::RadioBreak(K)
					&& FMath::Max(K, Sideband()) == K;
			Check(bZero && bCleared && bSame && Describe().Contains(TEXT("OneNear 0")), TEXT("s47.presence.OneNear 0: Near and the gear's read 0, the lamp, the receivers and SIDEBAND untouched"));
		}
		{
			FTestHold OnHold(1);
			S47OneNearLocal::St.Now = .7; S47OneNearLocal::St.bLive = false;
			const bool bNotLive = Value() == 0 && Gear() == 0 && Sideband() == 0;
			Frame(nullptr, .1);
			Check(bNotLive && Value() == 0 && Source().IsEmpty() && !S47OneNearLocal::St.bLive, TEXT("on: 0 unless the last frame saw Freeform play; outside it, reset"));
		}
		{
			// NEAR-ONE: each new switch 0 on its own, and both off with OneNear off
			FTestHold OnHold(1);
			const int32 WasWide = S47OneNearLocal::TestWide, WasLamps = S47OneNearLocal::TestLamps;
			S47OneNearLocal::St.bLive = true; S47OneNearLocal::St.Pass = .8; S47OneNearLocal::St.PassFrom = TEXT("ufo:craft"); S47OneNearLocal::St.Band = 2;
			S47OneNearLocal::TestWide = 0; S47OneNearLocal::TestLamps = 0;
			const bool bBothOff = !Wide() && !LampsCrickets() && Pass() == 0 && PassSource().IsEmpty() && Band() == 0 && Live();
			S47OneNearLocal::TestWide = 1; S47OneNearLocal::TestLamps = 1;
			const bool bBothOn = Wide() && LampsCrickets() && Pass() == .8 && PassSource() == TEXT("ufo:craft") && Band() == 2;
			bool bOneOff = false;
			{
				FTestHold Off(0);
				bOneOff = !Wide() && !LampsCrickets() && Pass() == 0 && Band() == 0 && !Live();
			}
			S47OneNearLocal::TestWide = WasWide; S47OneNearLocal::TestLamps = WasLamps;
			Check(bBothOff && bBothOn && bOneOff, TEXT("s47.near.One and s47.near.LampsCrickets 0: no band, no pass (the curve looks itself); OneNear 0: both off"));
		}
		S47OneNearLocal::St = Kept;
		S47OneNearLocal::Cands = KeptCands;
	}
	return bOk;
}
