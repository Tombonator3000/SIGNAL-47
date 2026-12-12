// LURES-20261203: more lures as the month goes, and their faces (see the header).
#include "S47HiveLures.h"
#include "HAL/IConsoleManager.h"
#include "S47AlienAgenda.h"
#include "S47FarmSite.h"
#include "S47FieldRadio.h"
#include "S47Freeform.h"
#include "S47Happenings.h"
#include "S47Hive.h"
#include "S47HiveAuthor.h"
#include "S47HiveCore.h"
#include "S47HiveFieldManifest.h"
#include "S47Json.h"
#include "S47Main.h"
#include "S47NightRhythm.h"
#include "S47NightTally.h"
#include "S47OneNear.h"
#include "S47Taken.h"
#include "S47Truck.h"
#include "S47Walker.h"
#include "S47World.h"

// (no file-scope using: the unity build puts other files' locals beside these)
namespace S47HiveLuresLocal
{
	TAutoConsoleVariable<int32> CvMoreLures(TEXT("s47.hive.MoreLures"), 1, TEXT("LURES-20261203 (owner 3 Dec: «more traps from the aliens over time, if they want to try to lure the player / kidnapping»): 1 with s47.alien.Hive the Hive lures more as the month goes: week 1 never (as before), week 2 some nights, weeks 3-4 clearly more (S47HiveCore::MoreLure*: the draw-out tactic worth more, a night with no lure of its own may send one, a lure act takes another act's place in the same plan; the hook still asks the night's loud slots). A lure night of week 2 on may carry its bait another way: a relayed field report on the OPS log (the observer is SARO itself, stamped ahead of the clock), from 22:00 in weeks 3-4 the parked truck's lamps beating once a second by themselves, or from 22:00 Dale's walkie channel opening three times on nobody with no call first. Going raises only the hook's chance (Caught, never over a lure already let go); staying is let go (the retreat debt) or a low battery. Never before night 8, never from night 28, no abduction forced. 0: exactly as before."));
	int32 LuForce = -1;
	using S47HiveLures::EVariant;
	int32 LuPlanNightN = 0;
	EVariant LuVariant = EVariant::Carrier;
	S47HiveLures::FState LuS;            // the face's night and what came of it (saved)
	double LuFaceH = 0, LuOpenT = 0, LuBeatT = 0;
	bool bLuLamps = false, bLuStallSet = false;
	bool bLuIgnoredBefore = false; // the carrier went by uncaught before this face began (in this session only: a loaded face never runs again)
	FS47Truck* LuTruck = nullptr;
	TWeakObjectPtr<US47Main> LuMain;
	// the open channel's door watch
	bool bLuPrevInside = false, bLuPrev = false;
	FVector LuPrevPos = FVector::ZeroVector;
	FString LuPrevArea;
	double LuInsideY = 0;

	void LampsOff(US47Main* M)
	{
		if (!bLuLamps) return;
		bLuLamps = false;
		// (it only ever lit a truck whose lamps were off and which was not idling: back to that, at the level the truck keeps)
		if (M && M->World && LuTruck && M->World->TruckHere() == LuTruck)
		{
			LuTruck->SetLightLevel(1.);
			LuTruck->SetHeadlights(M->World->bDriving && M->World->CabTruck() == LuTruck);
		}
		LuTruck = nullptr;
	}
	void ResetFace(int32 Night)
	{
		LampsOff(LuMain.Get());
		const int32 Stall = LuS.StallNight;
		LuS = S47HiveLures::FState(); LuS.Night = Night; LuS.StallNight = Stall;
		LuFaceH = 0; LuOpenT = 0; LuBeatT = 0; bLuPrev = false; bLuPrevInside = false; bLuIgnoredBefore = false; LuPrevArea.Reset(); LuInsideY = 0;
	}
	void LureJournal(int32 Night, const TCHAR* What, const FString& Detail)
	{
		auto O = S47J::New();
		S47J::Set(O, TEXT("t"), TEXT("lure")); S47J::Set(O, TEXT("night"), Night); S47J::Set(O, TEXT("face"), S47HiveLures::VariantName(LuVariant));
		S47J::Set(O, TEXT("what"), What);
		if (!Detail.IsEmpty()) S47J::Set(O, TEXT("detail"), Detail);
		S47Hive::Journal(S47J::Write(O));
	}
	// The carrier is available only while it is on air. A live second bait
	// (truck, channel or report) has a separate schedule and is handled below.
	bool CarrierAvailable(const FS47HiveEmission& E, double Clock)
	{
		return E.StartClock <= Clock && Clock < E.EndClock
			&& (E.Heard == ES47HiveHeard::None || E.Heard == ES47HiveHeard::Caught);
	}

	bool LureOf(int32 Night, FS47HiveEmission& Out)
	{
		for (const FS47HiveEmission& E : S47Hive::TonightEmissions()) if (E.bLure && E.Night == Night) { Out = E; return true; }
		return false;
	}
	// the bait taken: the lure counts as caught when nothing has been made of it yet, or when its carrier went by uncaught before this
	// face began (the face is a second bait, live in this session). Never over a lure caught or followed, never over one this face let
	// go, never from a replay (a face saved under way is not shown again: LoadState)
	void Took(int32 Night, const TCHAR* How)
	{
		FS47HiveEmission E;
		const bool bNew = LureOf(Night, E) && (E.Heard == ES47HiveHeard::None || (E.Heard == ES47HiveHeard::Ignored && bLuIgnoredBefore));
		if (bNew) S47Hive::NoteEmission(E.Slot, ES47HiveHeard::Caught);
		LuS.bWent = true; LuS.bDone = true; LuS.Status = FString::Printf(TEXT("went (%s)%s"), How, bNew ? TEXT("") : TEXT(", the lure already settled"));
		UE_LOG(LogTemp, Display, TEXT("S47: lures: night %d the operator took the %s (%s): %s, its hook %s"), Night, S47HiveLures::VariantName(LuVariant), How,
			bNew ? TEXT("the lure counts as caught") : TEXT("the lure was already settled, nothing changed"), *S47HiveAuthor::HookActName(Night).ToString());
		LureJournal(Night, TEXT("went"), How);
		if (US47Main* MainPtr = LuMain.Get())
		{
			if (MainPtr->Freeform && !FS47HiveFieldManifest::Active())
			{
				FS47HiveFieldManifest::TriggerFromLure(MainPtr, *MainPtr->Freeform, S47HiveLures::VariantName(LuVariant), Night, bNew ? E.Slot : -1);
			}
		}
	}
	void Stayed(int32 Night, const TCHAR* Cost, bool bIgnored)
	{
		FS47HiveEmission E;
		if (bIgnored && LureOf(Night, E) && E.Heard == ES47HiveHeard::None) S47Hive::NoteEmission(E.Slot, ES47HiveHeard::Ignored);
		LuS.bDone = true; LuS.Status = FString::Printf(TEXT("stayed (%s)"), Cost);
		UE_LOG(LogTemp, Display, TEXT("S47: lures: night %d the operator stayed through the %s: %s"), Night, S47HiveLures::VariantName(LuVariant), Cost);
		LureJournal(Night, TEXT("stayed"), Cost);
		if (bIgnored && LuMain.IsValid() && LuMain->Freeform)
		{
			FS47HiveFieldManifest::NoteLureIgnored(LuMain.Get(), *LuMain->Freeform, Night, S47HiveLures::VariantName(LuVariant));
		}
	}
	void BrokeOff(int32 Night, const TCHAR* Why)
	{
		LuS.bDone = true; LuS.Status = FString::Printf(TEXT("broken off (%s)"), Why);
		UE_LOG(LogTemp, Display, TEXT("S47: lures: night %d the %s broke off: %s (nothing counted)"), Night, S47HiveLures::VariantName(LuVariant), Why);
	}
	// something else is on: a loud act, a happening, a visit's body out, a taking, a near contact
	bool Busy(US47Main* M, FS47FreeformSession& S)
	{
		return S47NightTally::Busy() || (S.Happenings.IsValid() && S.Happenings->EventOn()) || (S.FarmSite.IsValid() && S.FarmSite->BodyOut())
			|| (S.Taken.IsValid() && S.Taken->Busy()) || S47OneNear::Value() > .5;
	}
	double TruckM(US47Main* M, const FS47Truck* T)
	{
		return M && M->Player && T ? FVector2D(M->Player->Pos.X - T->Position.X, M->Player->Pos.Z - T->Position.Z).Size() : 1e9;
	}
	// the owed low battery: armed only at the truck with nothing else on and no other stall waiting; taken back if the player walks off
	// or something starts; spent when the world's key turn takes it; lapses at 08:00 (a new night)
	void StepStall(US47Main* M, FS47FreeformSession& S, int32 Night)
	{
		US47World* W = M ? M->World : nullptr;
		if (LuS.StallNight <= 0 || !W) return;
		if (Night != LuS.StallNight)
		{
			if (bLuStallSet && W->bKeyStall) W->bKeyStall = false;
			bLuStallSet = false; LuS.StallNight = 0;
			UE_LOG(LogTemp, Display, TEXT("S47: lures: the truck's low battery lapsed unused at 08:00"));
			return;
		}
		FS47Truck* T = W->TruckHere();
		if (bLuStallSet)
		{
			if (!W->bKeyStall) { bLuStallSet = false; LuS.StallNight = 0; UE_LOG(LogTemp, Display, TEXT("S47: lures: night %d the low battery spent at the key"), Night); return; }
			if (!W->bDriving && W->CabTruck() != T && (TruckM(M, T) > 12. || Busy(M, S))) { W->bKeyStall = false; bLuStallSet = false; }
			return;
		}
		if (S47HiveLures::StallMay(Busy(M, S), W->bDriving, T && W->CabTruck() == T, T && W->TruckAt == TEXT("saro") && W->Area == TEXT("saro"), TruckM(M, T), W->bKeyStall))
		{
			W->bKeyStall = true; bLuStallSet = true;
			UE_LOG(LogTemp, Display, TEXT("S47: lures: night %d the low battery armed at the truck (the next key turn stalls)"), Night);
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
double S47HiveLures::ReportStamp(double ActClock, double Fallback)
{
	if (!(FMath::IsFinite(ActClock) && ActClock > 0)) return FMath::IsFinite(Fallback) ? FMath::Fmod(FMath::Max(0., Fallback), 86400.) : 0.;
	double S = FMath::FloorToDouble(FMath::Fmod(ActClock, 86400.) / 60.) * 60. + 44.;
	if ((int32(S) / 60) % 60 == 47) S += 60.;
	return FMath::Fmod(S, 86400.);
}
bool S47HiveLures::StallMay(bool bBusy, bool bDriving, bool bInCab, bool bAtSaro, double TruckMetres, bool bKeyStallSet)
{
	return !bBusy && !bDriving && !bInCab && bAtSaro && TruckMetres <= 5. && !bKeyStallSet;
}

S47J::FObj S47HiveLures::SaveState(const FState& S)
{
	if (S.Night <= 0 && S.StallNight <= 0) return S47J::FObj();
	auto O = S47J::New();
	S47J::Set(O, TEXT("night"), S.Night); S47J::Set(O, TEXT("face"), int32(S.Variant));
	S47J::Set(O, TEXT("started"), S.bStarted); S47J::Set(O, TEXT("done"), S.bDone); S47J::Set(O, TEXT("went"), S.bWent); S47J::Set(O, TEXT("reported"), S.bReported);
	S47J::Set(O, TEXT("opens"), S.Opens); S47J::Set(O, TEXT("start"), S.StartClock); S47J::Set(O, TEXT("status"), S.Status);
	if (S.StallNight > 0) S47J::Set(O, TEXT("stall"), S.StallNight);
	return O;
}
S47HiveLures::FState S47HiveLures::LoadState(const S47J::FObj& O)
{
	FState S;
	if (!O.IsValid()) return S;
	S.Night = FMath::Clamp(S47J::Int(O, TEXT("night")), 0, 1000000);
	S.Variant = uint8(FMath::Clamp(S47J::Int(O, TEXT("face")), 0, int32(EVariant::OpenChannel)));
	S.bStarted = S47J::Bool(O, TEXT("started")); S.bDone = S47J::Bool(O, TEXT("done")); S.bWent = S47J::Bool(O, TEXT("went")); S.bReported = S47J::Bool(O, TEXT("reported"));
	S.Opens = FMath::Clamp(S47J::Int(O, TEXT("opens")), 0, 3);
	const double St = S47J::Num(O, TEXT("start")); S.StartClock = FMath::IsFinite(St) ? FMath::Max(0., St) : 0.;
	S.Status = S47J::Str(O, TEXT("status")).Left(80);
	S.StallNight = FMath::Clamp(S47J::Int(O, TEXT("stall")), 0, 1000000);
	// a face under way when saved: it is not shown again (its lamps or opens would start over): it ends there, nothing counted
	if (S.bStarted && !S.bDone) { S.bDone = true; S.Status = TEXT("broken off (a Continue)"); }
	return S;
}
S47J::FObj S47HiveLures::Save()
{
	using namespace S47HiveLuresLocal;
	if (!On()) return S47J::FObj();
	FState S = LuS; S.Variant = uint8(LuVariant);
	return SaveState(S);
}
void S47HiveLures::Load(const S47J::FObj& O)
{
	using namespace S47HiveLuresLocal;
	LampsOff(LuMain.Get());
	LuS = LoadState(O); bLuStallSet = false; bLuIgnoredBefore = false; LuFaceH = 0; LuOpenT = 0; LuBeatT = 0; bLuPrev = false;
	LuPlanNightN = LuS.Night; LuVariant = EVariant(LuS.Variant);
}

void S47HiveLures::OnPlan(int32 Night)
{
	using namespace S47HiveLuresLocal;
	if (LuS.Night == Night && LuPlanNightN == Night && (LuS.bStarted || LuS.bDone || LuS.bReported)) return; // (said already: a loaded night keeps its face)
	LuPlanNightN = Night; LuVariant = EVariant::Carrier;
	if (LuS.Night != Night) ResetFace(Night);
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
	LuS.Variant = uint8(LuVariant);
	if (bLure) UE_LOG(LogTemp, Display, TEXT("S47: lures: night %d the lure's face is %s%s%s (hook %s)%s"), Night, VariantName(LuVariant), LuVariant == EVariant::Carrier ? TEXT("") : TEXT("; tell: "),
		LuVariant == EVariant::Carrier ? TEXT("") : TellOf(LuVariant), Hook.IsNone() ? TEXT("none") : *Hook.ToString(), (Mind->Plan.Why & S47HiveCore::YMoreLure) ? TEXT("; a lure night by the week") : TEXT(""));
	if (LuVariant != EVariant::Carrier) LureJournal(Night, TEXT("planned"), TellOf(LuVariant));
}
S47HiveLures::EVariant S47HiveLures::Tonight(int32 Night)
{
	using namespace S47HiveLuresLocal;
	return On() && LuPlanNightN == Night ? LuVariant : EVariant::Carrier;
}
bool S47HiveLures::ReportFor(const FS47HiveEmission& E, int32 Night, bool bBearing, double Deg, double Metres, FString& OutLine)
{
	using namespace S47HiveLuresLocal;
	if (!E.bLure || E.Night != Night || Tonight(Night) != EVariant::Report) return false;
	OutLine = ReportLine(bBearing, Deg, Metres);
	if (LuS.Night != Night) ResetFace(Night);
	if (!LuS.bReported)
	{
		LuS.bReported = true; LuS.Status = TEXT("logged");
		UE_LOG(LogTemp, Display, TEXT("S47: lures: night %d the lure logged as a field report: %s"), Night, *OutLine);
		LureJournal(Night, TEXT("shown"), OutLine);
		if (US47Main* MainPtr = LuMain.Get())
		{
			if (MainPtr->Freeform && !FS47HiveFieldManifest::Active())
			{
				FS47HiveFieldManifest::TriggerFromLure(MainPtr, *MainPtr->Freeform, VariantName(EVariant::Report), Night, E.Slot);
			}
		}
	}
	return true;
}

void S47HiveLures::Step(US47Main* M, FS47FreeformSession& S, double Dt)
{
	using namespace S47HiveLuresLocal;
	if (!M) return;
	LuMain = M;
	if (!On()) { LampsOff(M); if (bLuStallSet && M->World && M->World->bKeyStall) M->World->bKeyStall = false; bLuStallSet = false; LuS.StallNight = 0; return; }
	const double Clock = S.Clock();
	const int32 Night = FS47FreeformSession::NightOf(Clock);
	StepStall(M, S, Night);
	if (LuS.Night != Night) ResetFace(Night);
	const S47HiveCore::FMind* Mind = S47Hive::LiveMind();
	if (Mind && Mind->Plan.Night == Night && LuPlanNightN != Night) OnPlan(Night); // (a Continue with no face saved: the same face, from the seed)
	const EVariant V = Tonight(Night);
	if (V == EVariant::Carrier && Night >= FirstNight && Night <= LastNight && !LuS.bDone)
	{
		FS47HiveEmission CarrierE;
		if (LureOf(Night, CarrierE) && CarrierAvailable(CarrierE, Clock) && !M->ModalOpen() && !Busy(M, S) && !FS47HiveFieldManifest::Active())
		{
			FS47HiveFieldManifest::TriggerFromLure(M, S, VariantName(V), Night, CarrierE.Slot);
		}
	}
	if (LuS.bDone || (V != EVariant::TruckWakes && V != EVariant::OpenChannel)) { LampsOff(M); return; }
	if (Night < FirstNight || Night > LastNight) return;
	FS47HiveEmission E;
	if (!LureOf(Night, E)) return; // (no lure on the air tonight after all: the finale's, a cryptid's quiet night)
	const double H = FS47Happenings::NightHour(Clock);
	if (LuFaceH <= 0) LuFaceH = FaceHour(Mind ? Mind->Seed : S47Hive::GameSeed(), Night, FS47Happenings::NightHour(E.StartClock));
	US47World* W = M->World;
	if (!LuS.bStarted)
	{
		if (H < LuFaceH) return;
		if (H >= FaceUntilH || !W) { LuS.bDone = true; LuS.Status = TEXT("not shown (the night went on)"); return; }
		if (M->ModalOpen() || Busy(M, S)) return;
		if (V == EVariant::TruckWakes)
		{
			FS47Truck* T = W->TruckHere();
			// never the player's own lamps, an idling truck, a truck away from SARO, or with the player in it or near it
			if (W->bDriving || W->Area != TEXT("saro") || W->TruckAt != TEXT("saro") || !T || W->CabTruck() == T || W->IdleTruckNow() == T || W->EngineIdling() || T->Beam() > 0 || !M->Player) return;
			if (TruckM(M, T) < TruckNearM * 2.) return; // (it wakes while nobody is at it)
			LuTruck = T; bLuLamps = true; LuBeatT = 0;
			T->SetLightLevel(1.); T->SetHeadlights(true);
			FS47FieldRadio::CbSwitchSound(M, true);
		}
		else
		{
			if (!FS47FieldRadio::InSaroBuilding(M) || !M->FieldRadio.IsValid() || !M->Player) return;
			FS47FieldRadio& R = *M->FieldRadio;
			if (!(R.HearsDale() || R.OnDesk()) || FS47FieldRadio::DaleOnAir(M) || R.Hailing() || R.InUse() || R.LoudNow()) return;
			LuS.Opens = 0; LuOpenT = 0;
		}
		LuS.bStarted = true; LuS.StartClock = Clock; LuS.Status = TEXT("showing"); bLuIgnoredBefore = E.Heard == ES47HiveHeard::Ignored;
		UE_LOG(LogTemp, Display, TEXT("S47: lures: night %d at %.2f h the %s begins (tell: %s)"), Night, H, VariantName(V), TellOf(V));
		LureJournal(Night, TEXT("shown"), TellOf(V));
	}
	if (V == EVariant::TruckWakes)
	{
		if (!W || !LuTruck || W->TruckHere() != LuTruck) { bLuLamps = false; LuTruck = nullptr; BrokeOff(Night, TEXT("the truck gone")); return; }
		const bool bCab = W->CabTruck() == LuTruck || W->bDriving;
		const bool bAt = TruckM(M, LuTruck) <= TruckNearM;
		if (bCab || bAt) { LampsOff(M); Took(Night, bCab ? TEXT("got in the truck") : TEXT("went to the truck")); return; }
		if (Busy(M, S)) { LampsOff(M); BrokeOff(Night, TEXT("something else came")); return; }
		if (Clock - LuS.StartClock >= TruckBeatS)
		{
			LampsOff(M);
			LuS.StallNight = Night; // (the lamps burned their time: the next key turn at the truck finds the battery low, once; armed by StepStall)
			Stayed(Night, TEXT("the lamps ran the battery down: the next key turn stalls"), false);
			return;
		}
		LuBeatT += FMath::Max(0., Dt);
		LuTruck->SetLightLevel(FMath::Fmod(LuBeatT, 1.) < .55 ? 1. : .3); // once a second, too regular: the lure's own key
		return;
	}
	// the open channel
	if (!W || !M->Player) return;
	const bool bInside = FS47FieldRadio::InSaroBuilding(M);
	const FVector Pos = M->Player->Pos;
	if (bLuPrev && bLuPrevInside && !bInside && LuS.Opens > 0)
	{
		// out through a door into the yard on foot: the same area, a step not a jump, not up on the roof, no taking under way
		const bool bDoor = !W->bDriving && W->Area == LuPrevArea && W->Area == TEXT("saro") && FVector::Dist(Pos, LuPrevPos) < 3. && Pos.Y < LuInsideY + 1.5
			&& !(S.Taken.IsValid() && S.Taken->Busy());
		if (bDoor) Took(Night, TEXT("walked out into the yard"));
		else BrokeOff(Night, TEXT("left the building another way"));
		return;
	}
	if (bInside) LuInsideY = Pos.Y;
	bLuPrev = true; bLuPrevInside = bInside; LuPrevPos = Pos; LuPrevArea = W->Area;
	if (!bInside && LuS.Opens == 0) { BrokeOff(Night, TEXT("out of the building before it opened")); return; }
	if (Clock - LuS.StartClock >= OpenWindowS) { Stayed(Night, TEXT("let go: the retreat debt"), true); return; }
	if (LuS.Opens >= 3) return;
	LuOpenT -= FMath::Max(0., Dt);
	if (LuOpenT > 0) return;
	FS47FieldRadio* R = M->FieldRadio.Get();
	// a panel open, Dale's own call, another hiss or message on the set: the gaps would no longer be exact: it ends here, nothing owed
	if (!R || M->ModalOpen() || FS47FieldRadio::DaleOnAir(M) || R->Hailing() || R->LoudNow() || (LuS.Opens == 0 && R->InUse()) || !R->EmptyHiss())
	{
		BrokeOff(Night, TEXT("the set was busy or out of hearing"));
		return;
	}
	++LuS.Opens; LuOpenT = OpenGapS;
}
void S47HiveLures::Stop()
{
	using namespace S47HiveLuresLocal;
	LampsOff(LuMain.Get());
	if (bLuStallSet && LuMain.IsValid() && LuMain->World && LuMain->World->bKeyStall) LuMain->World->bKeyStall = false;
	bLuStallSet = false;
	LuPlanNightN = 0; LuVariant = EVariant::Carrier; LuS = FState(); ResetFace(0);
}
FString S47HiveLures::TonightLine(int32 Night)
{
	using namespace S47HiveLuresLocal;
	if (!On()) return TEXT("lures: off");
	const S47HiveCore::FMind* Mind = S47Hive::LiveMind();
	const bool bLure = Mind && Mind->Plan.Night == Night && Mind->Plan.bLure;
	const EVariant V = Tonight(Night);
	return FString::Printf(TEXT("lure: %s, face %s%s%s%s"), bLure ? TEXT("the plan's") : (V != EVariant::Carrier ? TEXT("the author's") : TEXT("none")), VariantName(V),
		LuS.Night == Night && !LuS.Status.IsEmpty() ? *FString::Printf(TEXT(", %s"), *LuS.Status) : TEXT(""), (Mind && Mind->Plan.Night == Night && (Mind->Plan.Why & S47HiveCore::YMoreLure)) ? TEXT(" (by the week)") : TEXT(""),
		LuS.StallNight == Night ? TEXT("; low battery owed") : TEXT(""));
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
	{
		FS47HiveEmission Test;
		Test.StartClock = 100.; Test.EndClock = 200.;
		using S47HiveLuresLocal::CarrierAvailable;
		Check(!CarrierAvailable(Test, 99.) && CarrierAvailable(Test, 100.) && !CarrierAvailable(Test, 200.),
			TEXT("carrier opens at start and closes exactly at end"));
		Test.Heard = ES47HiveHeard::Caught;
		const bool Caught = CarrierAvailable(Test, 150.);
		Test.Heard = ES47HiveHeard::Followed;
		const bool Followed = CarrierAvailable(Test, 150.);
		Test.Heard = ES47HiveHeard::Ignored;
		Check(Caught && !Followed && !CarrierAvailable(Test, 150.), TEXT("only an unresolved carrier can still lead into the field"));
	}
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
			RunMonth(A.GetData(), N, Seed * 7919 + 3, St, &FS47NightRhythm::Quiet, &S47Hive::FixedOn, Def); // a second fresh run, the old signature: off
			FMind KeepMind; FMonth ViaKeep; // a third, through a kept mind, off
			RunMonth(A.GetData(), N, Seed * 7919 + 3, St, &FS47NightRhythm::Quiet, &S47Hive::FixedOn, ViaKeep, &KeepMind, false);
			bSame &= SameMonth(Def, ViaKeep) && !KeepMind.bMoreLures;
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
	// expected from the old share: at least 40% of the extra chance lands on the nights that had no lure (calm, rest and cover-tracks
	// nights never take one), and the later weeks no lower than week 2 (a little slack for the seeds)
	bool bRise = true;
	for (int32 W = 1; W < 4; ++W) bRise &= Sh[1][W] >= Sh[0][W] + .4 * (1. - Sh[0][W]) * double(MoreLureChance[W]);
	bRise &= Sh[1][2] + .03 >= Sh[1][1] && Sh[1][3] + .03 >= Sh[1][1];
	Check(bRise, FString::Printf(TEXT("the lure nights rise by the week from the old share (week 2 at least %.2f, week 3 %.2f, week 4 %.2f)"),
		Sh[0][1] + .4 * (1. - Sh[0][1]) * MoreLureChance[1], Sh[0][2] + .4 * (1. - Sh[0][2]) * MoreLureChance[2], Sh[0][3] + .4 * (1. - Sh[0][3]) * MoreLureChance[3]));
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
	// the report's stamp: the act's minute with 44 seconds, never minute 47; no act clock: the fallback
	{
		const double Due = 2. * 3600. + 47. * 60. + 10.;
		Check(ReportStamp(Due, 5.) == 2. * 3600. + 48. * 60. + 44. && ReportStamp(1. * 3600. + 5. * 60., 5.) == 1. * 3600. + 5. * 60. + 44. && ReportStamp(0., 1234.) == 1234. && ReportStamp(-1., 86400. + 10.) == 10.,
			TEXT("the report's stamp: the act's minute (seconds 44, never minute 47); with no act clock the fallback"));
	}
	// the save: a face's state round trips; one under way when saved never runs again; the owed battery kept; nothing saved for nothing
	{
		FState F; F.Night = 17; F.Variant = uint8(EVariant::TruckWakes); F.bStarted = true; F.bDone = true; F.bWent = true; F.Opens = 2; F.StartClock = 16. * 86400. + 3600.; F.Status = TEXT("went (got in the truck)"); F.StallNight = 17;
		const FState G = LoadState(S47J::Read(S47J::Write(SaveState(F))));
		FState U; U.Night = 18; U.Variant = uint8(EVariant::OpenChannel); U.bStarted = true; U.Opens = 1;
		const FState V2 = LoadState(SaveState(U));
		Check(G.Night == 17 && G.Variant == F.Variant && G.bStarted && G.bDone && G.bWent && G.Opens == 2 && G.StartClock == F.StartClock && G.Status == F.Status && G.StallNight == 17
			&& V2.bDone && !V2.bWent && !SaveState(FState()).IsValid() && LoadState(S47J::FObj()).Night == 0,
			TEXT("the face saved: what came of it comes back; a face under way at the save ends there (never shown twice, never made caught by a replay)"));
	}
	// the low battery: armed only at the truck (5 m), at SARO, not driving or in the cab, nothing else on, no other stall waiting
	Check(StallMay(false, false, false, true, 4., false) && !StallMay(true, false, false, true, 4., false) && !StallMay(false, true, false, true, 4., false) && !StallMay(false, false, true, true, 4., false)
		&& !StallMay(false, false, false, false, 4., false) && !StallMay(false, false, false, true, 9., false) && !StallMay(false, false, false, true, 4., true),
		TEXT("the low battery is armed only at the truck at SARO with nothing else on and no other owner's stall waiting"));
	// the plan's reasons through a save and a Continue: the new bit kept, no other bit set (a calm night's would bar the debt)
	{
		const S47Hive::FLiveHold LiveAsItWas;
		const S47AlienAgenda::FTestHold AgendaOn(1, 1);
		const S47Hive::FTestHold HiveOn(1, 1);
		S47Hive::Begin(4711, S47J::FObj());
		bool bRound = S47Hive::Plan(12);
		if (FMind* L = S47Hive::LiveMind())
		{
			const uint32 Want = YMoreLure | YLureSignal | YHome;
			L->Plan.Why = Want;
			const S47J::FObj Saved = S47J::Read(S47J::Write(S47Hive::Save()));
			S47Hive::Begin(4711, Saved);
			const FMind* L2 = S47Hive::LiveMind();
			bRound &= L2 && L2->Plan.Why == Want && !(L2->Plan.Why & YQuiet) && YAll == (YMoreLure << 1) - 1u;
		}
		else bRound = false;
		S47Hive::Begin(4711, S47J::FObj());
		Check(bRound, TEXT("the plan's reasons round trip a save with the new bit (never read back as every bit)"));
	}
	return bOk;
}
