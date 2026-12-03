// LURES-20261203: more lures as the month goes, and their faces (see the header).
#include "S47HiveLures.h"
#include "HAL/IConsoleManager.h"
#include "S47FieldRadio.h"
#include "S47Freeform.h"
#include "S47Happenings.h"
#include "S47Hive.h"
#include "S47HiveAuthor.h"
#include "S47HiveCore.h"
#include "S47Json.h"
#include "S47Main.h"
#include "S47NightRhythm.h"
#include "S47Truck.h"
#include "S47Walker.h"
#include "S47World.h"

// (no file-scope using: the unity build puts other files' locals beside these)
namespace S47HiveLuresLocal
{
	TAutoConsoleVariable<int32> CvMoreLures(TEXT("s47.hive.MoreLures"), 1, TEXT("LURES-20261203 (owner 3 Dec: «more traps from the aliens over time, if they want to try to lure the player / kidnapping»): 1 with s47.alien.Hive the Hive lures more as the month goes: week 1 never (as before), week 2 some nights, weeks 3-4 clearly more (S47HiveCore::MoreLure*: the draw-out tactic worth more, a night with no lure of its own may send one, a lure act takes another act's place in the same plan; the hook still asks the night's loud slots). A lure night of week 2 on may carry its bait another way: a relayed field report on the OPS log (the observer is SARO itself, stamped ahead of the clock), from 22:00 in weeks 3-4 the parked truck's lamps beating once a second by themselves, or from 22:00 Dale's walkie channel opening three times on nobody with no call first. Going raises only the hook's chance (Caught); staying is let go (the retreat debt) or a low battery. Never before night 8, never from night 28, no abduction forced. 0: exactly as before."));
	int32 LuForce = -1;
	using S47HiveLures::EVariant;
	int32 LuPlanNightN = 0;
	EVariant LuVariant = EVariant::Carrier;
	// the world face, one a night
	int32 LuFaceNight = 0;
	double LuFaceH = 0, LuStartClock = 0, LuOpenT = 0, LuBeatT = 0;
	int32 LuOpens = 0;
	bool bLuStarted = false, bLuDone = false, bLuWent = false, bLuLamps = false, bLuReported = false;
	FString LuStatus;
	FS47Truck* LuTruck = nullptr;

	void ResetFace(int32 Night)
	{
		LuFaceNight = Night; LuFaceH = 0; LuStartClock = 0; LuOpenT = 0; LuBeatT = 0; LuOpens = 0;
		bLuStarted = false; bLuDone = false; bLuWent = false; bLuLamps = false; bLuReported = false; LuStatus.Reset(); LuTruck = nullptr;
	}
	void LureJournal(int32 Night, const TCHAR* What, const FString& Detail)
	{
		auto O = S47J::New();
		S47J::Set(O, TEXT("t"), TEXT("lure")); S47J::Set(O, TEXT("night"), Night); S47J::Set(O, TEXT("face"), S47HiveLures::VariantName(LuVariant));
		S47J::Set(O, TEXT("what"), What);
		if (!Detail.IsEmpty()) S47J::Set(O, TEXT("detail"), Detail);
		S47Hive::Journal(S47J::Write(O));
	}
	// tonight's lure emission (a copy), if the plan has one on the air tonight
	bool LureOf(int32 Night, FS47HiveEmission& Out)
	{
		for (const FS47HiveEmission& E : S47Hive::TonightEmissions()) if (E.bLure && E.Night == Night) { Out = E; return true; }
		return false;
	}
	// the bait taken: the lure counts as caught (its hook comes as a planned beat would; every gate its own). Never downgrades a
	// lure already caught or followed.
	void Took(int32 Night, const TCHAR* How)
	{
		FS47HiveEmission E;
		const bool bLure = LureOf(Night, E);
		if (bLure && (E.Heard == ES47HiveHeard::None || E.Heard == ES47HiveHeard::Ignored)) S47Hive::NoteEmission(E.Slot, ES47HiveHeard::Caught);
		bLuWent = true; bLuDone = true; LuStatus = FString::Printf(TEXT("went (%s)"), How);
		UE_LOG(LogTemp, Display, TEXT("S47: lures: night %d the operator took the %s (%s): the lure counts as caught, its hook %s"), Night, S47HiveLures::VariantName(LuVariant), How,
			*S47HiveAuthor::HookActName(Night).ToString());
		LureJournal(Night, TEXT("went"), How);
	}
	void Stayed(int32 Night, const TCHAR* Cost, bool bIgnored)
	{
		FS47HiveEmission E;
		if (bIgnored && LureOf(Night, E) && E.Heard == ES47HiveHeard::None) S47Hive::NoteEmission(E.Slot, ES47HiveHeard::Ignored);
		bLuDone = true; LuStatus = FString::Printf(TEXT("stayed (%s)"), Cost);
		UE_LOG(LogTemp, Display, TEXT("S47: lures: night %d the operator stayed through the %s: %s"), Night, S47HiveLures::VariantName(LuVariant), Cost);
		LureJournal(Night, TEXT("stayed"), Cost);
	}
	void LampsOff(US47Main* M)
	{
		if (!bLuLamps) return;
		bLuLamps = false;
		if (M && M->World && LuTruck && M->World->TruckHere() == LuTruck)
		{
			LuTruck->SetLightLevel(1.);
			LuTruck->SetHeadlights(M->World->bDriving && M->World->CabTruck() == LuTruck);
		}
	}
}

bool S47HiveLures::On()
{
	using namespace S47HiveLuresLocal;
	return (LuForce >= 0 ? LuForce != 0 : CvMoreLures.GetValueOnGameThread() != 0) && S47Hive::On();
}
void S47HiveLures::SetForTest(int32 InOn) { S47HiveLuresLocal::LuForce = InOn; }

const TCHAR* S47HiveLures::VariantName(EVariant V)
{
	switch (V)
	{
	case EVariant::Report: return TEXT("report");
	case EVariant::TruckWakes: return TEXT("truck wakes");
	case EVariant::OpenChannel: return TEXT("open channel");
	default: return TEXT("carrier");
	}
}
const TCHAR* S47HiveLures::TellOf(EVariant V)
{
	switch (V)
	{
	case EVariant::Report: return TEXT("the observer is SARO itself, and the line is stamped at its act's minute, ahead of the clock");
	case EVariant::TruckWakes: return TEXT("the lamps beat once a second, the lure's own too-regular key");
	case EVariant::OpenChannel: return TEXT("no two-tone call before it, and the gaps between the opens never vary");
	default: return TEXT("the clean beat on the receiver, one a second");
	}
}

S47HiveLures::EVariant S47HiveLures::VariantFor(bool bOn, int32 Seed, int32 Night, int32 Week, bool bLure, uint8 HookWhere)
{
	using namespace S47HiveCore;
	if (!bOn || !bLure || Week < 2 || Week > 4 || Night < FirstNight || Night > LastNight) return EVariant::Carrier;
	const float R = Roll(Seed, Night, 0x4c464143u);
	if (Week == 2) return R < .4f ? EVariant::Report : R < .65f ? EVariant::OpenChannel : EVariant::Carrier;
	const bool bOut = (HookWhere & (WLand | WRoad)) != 0, bRoad = (HookWhere & WRoad) != 0;
	const float T = bOut ? (bRoad ? .4f : .3f) : 0.f; // the truck: only when the hook waits out on the land or the road
	if (R < T) return EVariant::TruckWakes;
	if (R < T + .25f) return EVariant::Report;
	if (R < T + .45f) return EVariant::OpenChannel;
	return EVariant::Carrier;
}
double S47HiveLures::FaceHour(int32 Seed, int32 Night, double LureStartH)
{
	const double Own = FaceFromH + .75 * double(S47HiveCore::Roll(Seed, Night, 0x4c464831u));
	const double H = FMath::Max(Own, FMath::IsFinite(LureStartH) ? LureStartH : Own);
	return FMath::Clamp(H, FaceFromH, FaceUntilH - 1.);
}
FString S47HiveLures::ReportLine(bool bBearing, double Deg, double Metres)
{
	if (!bBearing || !FMath::IsFinite(Deg) || !FMath::IsFinite(Metres)) return TEXT("FIELD RPT  LIGHTS LOW  BRG ---  OBS SARO");
	int32 D = int32(FMath::RoundToDouble(FMath::Fmod(FMath::Fmod(Deg, 360.) + 360., 360.))) % 360;
	if (D == 47) D = 48; // (the mark's number is never printed: S47HiveMark)
	int32 Tenths = FMath::Clamp(int32(FMath::RoundToDouble(FMath::Max(0., Metres) / 1609.344 * 10.)), 1, 999);
	if (Tenths == 47) Tenths = 48;
	return FString::Printf(TEXT("FIELD RPT  LIGHTS LOW  BRG %03d  %d.%d MI  OBS SARO"), D, Tenths / 10, Tenths % 10);
}

void S47HiveLures::OnPlan(int32 Night)
{
	using namespace S47HiveLuresLocal;
	LuPlanNightN = Night; LuVariant = EVariant::Carrier;
	if (LuFaceNight != Night) ResetFace(Night);
	if (!On()) return;
	const S47HiveCore::FMind* Mind = S47Hive::LiveMind();
	if (!Mind || Mind->Plan.Night != Night) return;
	const S47HiveAuthor::FBook& B = S47HiveAuthor::Live();
	const bool bLure = Mind->Plan.bLure || (B.HookNight == Night && B.bHookForced);
	const FName Hook = S47HiveAuthor::HookActName(Night);
	const int32 HookI = Hook.IsNone() ? -1 : S47Hive::Find(Hook);
	const TArray<S47HiveCore::FAct>& A = S47Hive::Catalog();
	const uint8 Where = A.IsValidIndex(HookI) ? A[HookI].Where : uint8(0);
	LuVariant = VariantFor(true, Mind->Seed, Night, S47Hive::WeekOfNight(Night), bLure, Where);
	if (bLure) UE_LOG(LogTemp, Display, TEXT("S47: lures: night %d the lure's face is %s%s%s (hook %s)%s"), Night, VariantName(LuVariant), LuVariant == EVariant::Carrier ? TEXT("") : TEXT("; tell: "),
		LuVariant == EVariant::Carrier ? TEXT("") : TellOf(LuVariant), Hook.IsNone() ? TEXT("none") : *Hook.ToString(), (Mind->Plan.Why & S47HiveCore::YMoreLure) ? TEXT("; a lure night by the week") : TEXT(""));
	if (LuVariant != EVariant::Carrier) LureJournal(Night, TEXT("planned"), TellOf(LuVariant));
}
S47HiveLures::EVariant S47HiveLures::Tonight(int32 Night)
{
	using namespace S47HiveLuresLocal;
	return On() && LuPlanNightN == Night ? LuVariant : EVariant::Carrier;
}
bool S47HiveLures::ReportFor(const FS47HiveEmission& E, int32 Night, FString& OutLine, double& OutStamp)
{
	using namespace S47HiveLuresLocal;
	if (!E.bLure || E.Night != Night || Tonight(Night) != EVariant::Report) return false;
	OutLine = ReportLine(E.bBearing && !E.bAtSaro && !E.bNoPlace, E.BearingDeg, E.DistanceM);
	OutStamp = E.ActClock; // (the console's own column shows the act's minute: still to come)
	if (LuFaceNight != Night) ResetFace(Night);
	if (!bLuReported)
	{
		bLuReported = true; LuStatus = TEXT("logged");
		UE_LOG(LogTemp, Display, TEXT("S47: lures: night %d the lure logged as a field report: %s"), Night, *OutLine);
		LureJournal(Night, TEXT("shown"), OutLine);
	}
	return true;
}

void S47HiveLures::Step(US47Main* M, FS47FreeformSession& S, double Dt)
{
	using namespace S47HiveLuresLocal;
	if (!M) return;
	if (!On()) { LampsOff(M); return; }
	const double Clock = S.Clock();
	const int32 Night = FS47FreeformSession::NightOf(Clock);
	if (LuFaceNight != Night) { LampsOff(M); ResetFace(Night); }
	const S47HiveCore::FMind* Mind = S47Hive::LiveMind();
	if (Mind && Mind->Plan.Night == Night && LuPlanNightN != Night) OnPlan(Night); // (a Continue: the same face again, from the seed)
	const EVariant V = Tonight(Night);
	if (bLuDone || (V != EVariant::TruckWakes && V != EVariant::OpenChannel)) { LampsOff(M); return; }
	FS47HiveEmission E;
	if (!LureOf(Night, E)) return; // (no lure on the air tonight after all: the finale's, a cryptid's quiet night)
	const double H = FS47Happenings::NightHour(Clock);
	if (LuFaceH <= 0) LuFaceH = FaceHour(Mind ? Mind->Seed : S47Hive::GameSeed(), Night, FS47Happenings::NightHour(E.StartClock));
	US47World* W = M->World;
	if (!bLuStarted)
	{
		if (H < LuFaceH) return;
		if (H >= FaceUntilH || !W) { bLuDone = true; LuStatus = TEXT("not shown (the night went on)"); return; }
		if (V == EVariant::TruckWakes)
		{
			FS47Truck* T = W->TruckHere();
			if (W->bDriving || W->Area != TEXT("saro") || !T || W->CabTruck() == T || !M->Player) return;
			if (FVector2D(M->Player->Pos.X - T->Position.X, M->Player->Pos.Z - T->Position.Z).Size() < TruckNearM * 2.) return; // (it wakes while nobody is at it)
			LuTruck = T; bLuLamps = true; LuBeatT = 0;
			T->SetLightLevel(1.); T->SetHeadlights(true);
			FS47FieldRadio::CbSwitchSound(M, true);
		}
		else
		{
			if (!FS47FieldRadio::InSaroBuilding(M) || !M->FieldRadio.IsValid()) return;
			FS47FieldRadio& R = *M->FieldRadio;
			if (!(R.HearsDale() || R.OnDesk()) || FS47FieldRadio::DaleOnAir(M) || R.Hailing()) return;
			LuOpens = 0; LuOpenT = 0;
		}
		bLuStarted = true; LuStartClock = Clock; LuStatus = TEXT("showing");
		UE_LOG(LogTemp, Display, TEXT("S47: lures: night %d at %.2f h the %s begins (tell: %s)"), Night, H, VariantName(V), TellOf(V));
		LureJournal(Night, TEXT("shown"), TellOf(V));
	}
	if (V == EVariant::TruckWakes)
	{
		if (!W || !LuTruck || W->TruckHere() != LuTruck) { bLuLamps = false; bLuDone = true; LuStatus = TEXT("broken off (the truck gone)"); return; }
		const bool bCab = W->CabTruck() == LuTruck || W->bDriving;
		const bool bAt = M->Player && FVector2D(M->Player->Pos.X - LuTruck->Position.X, M->Player->Pos.Z - LuTruck->Position.Z).Size() <= TruckNearM;
		if (bCab || bAt) { LampsOff(M); Took(Night, bCab ? TEXT("got in the truck") : TEXT("went to the truck")); return; }
		if (Clock - LuStartClock >= TruckBeatS)
		{
			LampsOff(M);
			W->bKeyStall = true; // (the lamps burned their time: the next key turn finds the battery low, once)
			Stayed(Night, TEXT("the lamps ran the battery down: the next key turn stalls"), false);
			return;
		}
		LuBeatT += FMath::Max(0., Dt);
		LuTruck->SetLightLevel(FMath::Fmod(LuBeatT, 1.) < .55 ? 1. : .3); // once a second, too regular: the lure's own key
		return;
	}
	// the open channel
	const bool bInside = FS47FieldRadio::InSaroBuilding(M);
	if (LuOpens > 0 && !bInside) { Took(Night, W && W->bDriving ? TEXT("drove off") : TEXT("went out")); return; }
	if (Clock - LuStartClock >= OpenWindowS) { Stayed(Night, TEXT("let go: the retreat debt"), true); return; }
	if (LuOpens >= 3) return;
	LuOpenT -= FMath::Max(0., Dt);
	if (LuOpenT > 0) return;
	FS47FieldRadio* R = M->FieldRadio.Get();
	if (!R || FS47FieldRadio::DaleOnAir(M) || R->Hailing() || !R->EmptyHiss())
	{
		// Dale's own call always wins; the gaps would no longer be exact: it ends here, nothing owed
		bLuDone = true; LuStatus = TEXT("broken off (the set was busy)");
		UE_LOG(LogTemp, Display, TEXT("S47: lures: night %d the open channel broke off after %d (the set busy or out of hearing)"), Night, LuOpens);
		return;
	}
	++LuOpens; LuOpenT = OpenGapS;
}
void S47HiveLures::Stop()
{
	using namespace S47HiveLuresLocal;
	LuPlanNightN = 0; LuVariant = EVariant::Carrier; ResetFace(0);
}
FString S47HiveLures::TonightLine(int32 Night)
{
	using namespace S47HiveLuresLocal;
	if (!On()) return TEXT("lures: off");
	const S47HiveCore::FMind* Mind = S47Hive::LiveMind();
	const bool bLure = Mind && Mind->Plan.Night == Night && Mind->Plan.bLure;
	const EVariant V = Tonight(Night);
	return FString::Printf(TEXT("lure: %s, face %s%s%s"), bLure ? TEXT("the plan's") : (V != EVariant::Carrier ? TEXT("the author's") : TEXT("none")), VariantName(V),
		LuFaceNight == Night && !LuStatus.IsEmpty() ? *FString::Printf(TEXT(", %s"), *LuStatus) : TEXT(""), (Mind && Mind->Plan.Night == Night && (Mind->Plan.Why & S47HiveCore::YMoreLure)) ? TEXT(" (by the week)") : TEXT(""));
}

bool S47HiveLures::SelfTest(TArray<FString>& Lines)
{
	using namespace S47HiveCore;
	bool bOk = true;
	const auto Check = [&](bool b, const FString& What) { Lines.Add(FString::Printf(TEXT("%s hive lures: %s"), b ? TEXT("ok") : TEXT("FAIL"), *What)); bOk &= b; };
	const TArray<FAct>& A = S47Hive::Catalog();
	const int32 N = FMath::Min(A.Num(), MaxActs);
	Check(N > 20, FString::Printf(TEXT("the catalog is there (%d acts)"), N));
	if (N <= 20) return bOk;
	// the share by week, old and new, over seeds and the four ways of playing
	double LN[2][4] = {}, NN[2][4] = {}, LA[2][4] = {}, AA[2][4] = {};
	bool bRules = true, bSame = true, bDiffer = false, bDet = true, bFinale = true;
	for (int32 Seed = 1; Seed <= 24; ++Seed) for (int32 St = 0; St < StyleN; ++St)
	{
		FMonth Old, New, Def;
		RunMonth(A.GetData(), N, Seed * 7919 + 3, St, &FS47NightRhythm::Quiet, &S47Hive::FixedOn, Old, nullptr, false);
		RunMonth(A.GetData(), N, Seed * 7919 + 3, St, &FS47NightRhythm::Quiet, &S47Hive::FixedOn, New, nullptr, true);
		if (Seed <= 4)
		{
			RunMonth(A.GetData(), N, Seed * 7919 + 3, St, &FS47NightRhythm::Quiet, &S47Hive::FixedOn, Def); // the old signature: off
			bSame &= SameMonth(Old, Def);
			FMonth Again; RunMonth(A.GetData(), N, Seed * 7919 + 3, St, &FS47NightRhythm::Quiet, &S47Hive::FixedOn, Again, nullptr, true);
			bDet &= SameMonth(New, Again);
		}
		bDiffer |= !SameMonth(Old, New);
		bRules &= New.bCaps && New.bCount && New.bNoRepeat && New.bGone && New.bBoost && New.bEmit;
		for (int32 W = 0; W < 4; ++W)
		{
			LN[0][W] += Old.WeekLureNights[W]; NN[0][W] += Old.WeekNights[W]; LA[0][W] += Old.WeekLureActs[W]; AA[0][W] += Old.WeekActs[W];
			LN[1][W] += New.WeekLureNights[W]; NN[1][W] += New.WeekNights[W]; LA[1][W] += New.WeekLureActs[W]; AA[1][W] += New.WeekActs[W];
		}
		// nights 28-30: no more lures by the week than before (the finale and the cinema are the story's)
		FMind Mo; Reset(Mo, Seed); Mo.bMoreLures = true; FMind Mf; Reset(Mf, Seed);
		for (int32 Night = 1; Night <= 30; ++Night)
		{
			bool Fx[MaxActs] = {}; S47Hive::FixedOn(Seed, Night, Fx);
			PlanNight(A.GetData(), N, Mo, Night, PhaseOfMonth(Night), FS47NightRhythm::Quiet(Seed, Night), Fx);
			PlanNight(A.GetData(), N, Mf, Night, PhaseOfMonth(Night), FS47NightRhythm::Quiet(Seed, Night), Fx);
			if (Night > MoreLureLast) bFinale &= !(Mo.Plan.Why & YMoreLure);
			if (PhaseOfMonth(Night) == 0) bFinale &= !Mo.Plan.bLure; // week one: never
			SimNight(A.GetData(), N, Mo, Night, St); SimNight(A.GetData(), N, Mf, Night, St);
		}
	}
	double Sh[2][4], ShA[2][4];
	for (int32 K = 0; K < 2; ++K) for (int32 W = 0; W < 4; ++W) { Sh[K][W] = NN[K][W] > 0 ? LN[K][W] / NN[K][W] : 0; ShA[K][W] = AA[K][W] > 0 ? LA[K][W] / AA[K][W] : 0; }
	Lines.Add(TEXT("   hive lures: share of nights with a lure | week 1 | week 2 | week 3 | week 4 (22-27)"));
	for (int32 K = 0; K < 2; ++K)
		Lines.Add(FString::Printf(TEXT("   hive lures: %s nights %.2f | %.2f | %.2f | %.2f ; lure acts of the plan %.2f | %.2f | %.2f | %.2f"), K ? TEXT("MoreLures 1") : TEXT("MoreLures 0"),
			Sh[K][0], Sh[K][1], Sh[K][2], Sh[K][3], ShA[K][0], ShA[K][1], ShA[K][2], ShA[K][3]));
	Check(Sh[1][0] == 0 && Sh[0][0] == 0, TEXT("week 1: no lure night, on or off"));
	Check(Sh[1][1] > Sh[0][1] && Sh[1][2] > Sh[1][1] && Sh[1][3] >= Sh[1][2] - .05 && Sh[1][2] > Sh[0][2] + .15 && Sh[1][3] > Sh[0][3] + .15, TEXT("the lure nights rise by the week: week 2 some, weeks 3-4 clearly more than before"));
	Check(ShA[1][1] >= ShA[0][1] && ShA[1][2] > ShA[0][2] && ShA[1][3] > ShA[0][3] && FMath::Abs(ShA[1][0] - ShA[0][0]) < 1e-9, TEXT("lure acts take a larger part of the plan from week 2 (week 1 as before)"));
	Check(FMath::Abs(AA[1][1] - AA[0][1]) / FMath::Max(1., AA[0][1]) < .1 && FMath::Abs(AA[1][2] - AA[0][2]) / FMath::Max(1., AA[0][2]) < .1 && FMath::Abs(AA[1][3] - AA[0][3]) / FMath::Max(1., AA[0][3]) < .1,
		TEXT("the plans are no fuller: lure acts replace others (acts a night within 10% of before)"));
	Check(bRules, TEXT("with more lures every rule of the month holds (caps, 2-6 acts, no repeats, nothing once gone, boosts and emissions in bounds)"));
	Check(bSame && bDiffer, TEXT("off is exactly the month before (the old signature the same); on, the months differ"));
	Check(bDet, TEXT("the same seed and play: the same month with more lures"));
	Check(bFinale, TEXT("never a lure in week one, never a lure night by the week from night 28"));
	// the faces: never before night 8 nor after 27, none with the switch off, the world faces never before 22:00, the same for a seed
	bool bFaceNights = true, bFaceOff = true, bFaceHour = true, bFaceDet = true; int32 Faces[4] = {};
	for (int32 Seed = 1; Seed <= 60; ++Seed) for (int32 Night = 1; Night <= 35; ++Night) for (uint8 Wh : { uint8(0), uint8(WSaro), uint8(WLand), uint8(WRoad) })
	{
		const int32 Week = Night > 30 ? 0 : Night >= 22 ? 4 : (Night - 1) / 7 + 1;
		const EVariant V = VariantFor(true, Seed, Night, Week, true, Wh);
		bFaceOff &= VariantFor(false, Seed, Night, Week, true, Wh) == EVariant::Carrier && VariantFor(true, Seed, Night, Week, false, Wh) == EVariant::Carrier;
		bFaceDet &= VariantFor(true, Seed, Night, Week, true, Wh) == V;
		if (V != EVariant::Carrier) bFaceNights &= Night >= FirstNight && Night <= LastNight && Week >= 2;
		if (V == EVariant::TruckWakes) bFaceNights &= Week >= 3 && (Wh & (WLand | WRoad)) != 0;
		++Faces[int32(V)];
		for (double L : { 19.5, 20.5, 22.4, 26.9, 30. }) bFaceHour &= FaceHour(Seed, Night, L) >= FaceFromH && FaceHour(Seed, Night, L) < FaceUntilH;
	}
	Check(bFaceNights, TEXT("a face only on nights 8-27 (well after night 5), the truck only in weeks 3-4 with the hook out on the land or road"));
	Check(bFaceOff, TEXT("no face with the switch off or with no lure tonight"));
	Check(bFaceHour, TEXT("the truck and the open channel never before 22:00, never after 03:30"));
	Check(bFaceDet && Faces[1] > 0 && Faces[2] > 0 && Faces[3] > 0 && Faces[0] > 0, FString::Printf(TEXT("the face is the seed's, and every face comes (carrier %d, report %d, truck %d, channel %d)"), Faces[0], Faces[1], Faces[2], Faces[3]));
	// the report's words: short, no 47, nothing the player must not read
	bool bWords = true;
	for (const FString& L : { ReportLine(true, 47., 7564.), ReportLine(true, 212., 2100.), ReportLine(false, 0., 0.), ReportLine(true, 359.7, 50.) })
	{
		const FString Low = L.ToLower();
		bWords &= !L.Contains(TEXT("47")) && L.Contains(TEXT("OBS SARO")) && L.Len() <= 60;
		for (const TCHAR* Bad : { TEXT("dale"), TEXT("grey"), TEXT("jeep"), TEXT("ford"), TEXT("colour"), TEXT("silhouette"), TEXT("alien"), TEXT("ufo"), TEXT("saucer"), TEXT("abduct"), TEXT("cable"), TEXT("thermos") }) bWords &= !Low.Contains(Bad);
	}
	Check(bWords && ReportLine(true, 212., 2100.) == TEXT("FIELD RPT  LIGHTS LOW  BRG 212  1.3 MI  OBS SARO") && ReportLine(true, 359.7, 50.).Contains(TEXT("BRG 000")), TEXT("the report line: bearing and miles, OBS SARO, never 47, none of the barred words"));
	return bOk;
}
