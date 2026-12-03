// ANCHOR-ROAD-20261203: the road's anchors (S47RoadAnchors.h).
#include "S47RoadAnchors.h"
#include "S47DirectorMarks.h"
#include "S47Drive.h"
#include "S47Freeform.h"
#include "S47Main.h"
#include "S47Mirrors.h"
#include "S47OpenLand.h"
#include "S47PhotoGaze.h"
#include "S47Three.h"
#include "S47Truck.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "HAL/IConsoleManager.h"

namespace S47RoadAnchorsLocal
{
	using namespace S47RoadAnchors;
	TAutoConsoleVariable<int32> CvAnchorRoad(TEXT("s47.anchor.Road"), 1, TEXT("ANCHOR-ROAD-20261203 (NattForNatt ANKERPUNKTER 3.3): 1 the road's anchors: road:county_bend (the road glimpse, started with the truck on the approach to the county road turnoff, crosses at the turnoff: out of sight until the truck is its own distance off, its stop on the crown kept for the driver's gaze up to 4 s; gone within 45 m as ever) and road:rearview (the woman by the road, passed, from night 8 with the truck's mirrors live: she stays on the shoulder behind until looked at in a mirror, up to 20 s, then is gone as before); each once a night at most, then its rest; marks with the anchor's id as their note place them. 0: exactly as before."));

	// ANKERPUNKTER 3.3, in its order. Road-local metres (x across the highway, east; z along it, south); Up over the ground.
	const FDef Defs[] = {
		{ EAnchor::CountyBend, TEXT("road:county_bend"), EType::Roadside,
			0, 520, 420,                       // the highway both ways from the county road turnoff (S47EventPlaces road:turnoff, 18, 520)
			0, 0, 520, 60, 120,                // the crown where the county road leaves; seen at the glimpse's own 60-120 m (S47RoadGlimpse)
			7, 0, 2, 20,
			TEXT("on along the highway, or back the way you came"), TEXT("the cab; the lights dipped"),
			TEXT("7 something crosses the road (the low one in the lights)"), true },
		{ EAnchor::WindmillView, TEXT("road:windmill_view"), EType::Horizon,
			0, 600, 250,                       // the highway past the Baca lease
			170, 14, 720, 150, 1500,           // the windmill on the Baca lease (S47EventPlaces windmill), its head
			2, 0, 2, 20,
			TEXT("on along the highway"), TEXT("the cab"),
			TEXT("2 the big night or the windmill, 6 the landing behind the windmill, 13 the mark in the sky"), false },
		{ EAnchor::Wagon23, TEXT("road:wagon23"), EType::Roadside,
			0, 830, 200,                       // the highway abreast of the flat
			-300, 1, 830, 150, 450,            // wagon 23 on its flat (S47Predecessor WagonX/WagonZ)
			22, 0, 3, 20,
			TEXT("on along the highway, away from the flat"), TEXT("the cab; the lights off"),
			TEXT("25 the inspector's car at the wagon, the light searching round it; 29 the headlights on the wagon"), false },
		{ EAnchor::MesaNotch, TEXT("road:mesa_notch"), EType::Horizon,
			0, 520, 120,                       // the highway at the county road turnoff
			-900, 60, 1150, 800, 1500,         // low over the dry wash under the west mesa (land:wash_west), toward its notch
			10, 0, 2, 20,
			TEXT("on along the highway"), TEXT("the cab"),
			TEXT("10 the light that holds in front of the mesa"), false },
		{ EAnchor::CairnRise, TEXT("road:cairn_rise"), EType::Horizon,
			0, 430, 150,                       // the highway below the rise
			-320, 2, 430, 150, 600,            // the cairn on the rise (S47EventPlaces cairn)
			22, 0, 3, 20,
			TEXT("on along the highway"), TEXT("the cab"),
			TEXT("28 the tall one on the rise, nearer than ever, turned away"), false },
		{ EAnchor::Rearview, TEXT("road:rearview"), EType::Mirror,
			0, 900, 3300,                      // anywhere on the highway (FS47Happenings::OnHighway: -2400 to 4200)
			0, 1.6, 15, MirrorNearM, 150,      // behind the truck, in its mirrors
			8, 0, 3, 20,
			TEXT("on along the highway"), TEXT("the cab; not looking"),
			TEXT("24 the light over the road behind; weeks 2-4 the woman by the road, passed"), true },
	};
	static_assert(UE_ARRAY_COUNT(Defs) == int32(EAnchor::Num), "one row per anchor, in order");

	// The Jeep's three mirror glasses, truck-local (S47Mirrors.cpp SPECS: L, R, Rear centres).
	const FVector Glass[] = { FVector(-.876064, 1.665, -.121253), FVector(.864905, 1.665, -.125946), FVector(-.0004, 1.91479, .176112) };

	struct FUse { int32 Seed = 0; int32 Night[int32(EAnchor::Num)] = {}; };
	FUse& Uses() { static FUse U; return U; }
	struct FCache { bool bHave[int32(EAnchor::Num)] = {}; FAnchor A[int32(EAnchor::Num)]; };
	FCache& Cache() { static FCache C; return C; }
	bool& TestOffFlag() { static bool b = false; return b; }

	enum class EPhase : uint8 { None, Approach, Cross, Done };
	struct FBend
	{
		int32 Serial = -1;
		EPhase Phase = EPhase::None;
		double StageZ = 0, AheadM = 0, Wait = 0, StandHeld = 0;
		S47Gaze::FWatcher Gaze;
	};
	FBend& Bend() { static FBend B; return B; }

	struct FMirror
	{
		int32 Serial = -1;
		bool bDecided = false, bHeld = false;
		double Wait = 0, Shown = -1;
		S47Gaze::FWatcher Gaze;
	};
	FMirror& Mirror() { static FMirror R; return R; }

	double HourOf(double Clock) { return FMath::Fmod(FMath::Max(0., Clock), 86400.) / 3600.; }
	FVector EyeThree(const AS47Walker* P) { return S47Three::ToThree(P->EyeUE()); }
	FVector FwdThree(const AS47Walker* P) { const FVector E = P->EyeUE(); return S47Three::ToThree(E + P->ForwardUE() * 100.) - S47Three::ToThree(E); }

	// Straight from the driver's eye (the walker's camera sits in the cab while driving), three points up the thing.
	S47Gaze::FSight Direct(US47Main* M, const FVector& FeetThree, double Head, double RangeM)
	{
		const AS47Web* Web = M->Web;
		const FVector Pts[] = { S47Three::ToUE(FeetThree + FVector(0, .2, 0)), S47Three::ToUE(FeetThree + FVector(0, Head * .5, 0)), S47Three::ToUE(FeetThree + FVector(0, Head, 0)) };
		S47Gaze::FSight S = S47Gaze::Sees(M->Player->EyeUE(), M->Player->ForwardUE(), Pts, S47Gaze::GlanceDeg, RangeM * 100.,
			[Web](const FVector& From, const FVector& To) { return S47Gaze::ClearTo(Web, From, To, TArrayView<UPrimitiveComponent* const>(), 150.); });
		S.Dist /= 100.;
		return S;
	}
	void StandFor(US47Main* M, const FString& Id, int32 Night, const FVector& FeetThree, double Head, double RangeM)
	{
		const FVector Pts[] = { S47Three::ToUE(FeetThree + FVector(0, .2, 0)), S47Three::ToUE(FeetThree + FVector(0, Head * .5, 0)), S47Three::ToUE(FeetThree + FVector(0, Head, 0)) };
		S47PhotoGaze::Stands(Id, Night, Pts, RangeM * 100., 150., TArrayView<UPrimitiveComponent* const>(), false);
	}
	bool Driving(US47Main* M) { return M && M->World && M->World->bDriving && M->World->CabDrive(); }
	int32 NightNow(US47Main* M) { return FS47FreeformSession::NightOf(M->Freeform->Clock()); }
}

bool S47RoadAnchors::On() { return !S47RoadAnchorsLocal::TestOffFlag() && S47RoadAnchorsLocal::CvAnchorRoad.GetValueOnGameThread() != 0; }
void S47RoadAnchors::TestOff(bool bOff) { S47RoadAnchorsLocal::TestOffFlag() = bOff; }

const TCHAR* S47RoadAnchors::TypeName(EType T)
{
	switch (T)
	{
	case EType::Roadside: return TEXT("roadside");
	case EType::Horizon: return TEXT("horizon");
	case EType::Mirror: return TEXT("mirror");
	default: return TEXT("?");
	}
}

TArrayView<const S47RoadAnchors::FDef> S47RoadAnchors::All() { return TArrayView<const FDef>(S47RoadAnchorsLocal::Defs, int32(EAnchor::Num)); }
const S47RoadAnchors::FDef& S47RoadAnchors::Def(EAnchor A) { return S47RoadAnchorsLocal::Defs[FMath::Clamp(int32(A), 0, int32(EAnchor::Num) - 1)]; }
const S47RoadAnchors::FDef* S47RoadAnchors::Find(const FString& Id)
{
	for (const FDef& D : All()) if (Id == D.Id) return &D;
	return nullptr;
}
TArrayView<const FVector> S47RoadAnchors::MirrorGlass() { return TArrayView<const FVector>(S47RoadAnchorsLocal::Glass, UE_ARRAY_COUNT(S47RoadAnchorsLocal::Glass)); }

S47RoadAnchors::FAnchor S47RoadAnchors::Resolve(EAnchor A, TArrayView<const FS47DirectorMark> Marks)
{
	const FDef& D = Def(A);
	FAnchor Out;
	Out.Kind = A;
	Out.SeatX = D.SeatX; Out.SeatZ = D.SeatZ; Out.SeatM = D.SeatM;
	Out.StageX = D.StageX; Out.StageUp = D.StageUp; Out.StageZ = D.StageZ;
	const FString Id = D.Id;
	for (const FS47DirectorMark& K : Marks)
	{
		const FString Note = K.Note.TrimStartAndEnd();
		if (!Note.StartsWith(Id)) continue;
		// (a mark's note "road:county_bend" must not be taken by an id it only begins: the next character ends the id)
		const FString Rest = Note.Mid(Id.Len());
		if (!Rest.IsEmpty() && (FChar::IsAlnum(Rest[0]) || Rest[0] == TEXT('_'))) continue;
		if (K.Kind == TEXT("place"))
		{
			if (D.Type == EType::Mirror) continue; // (behind the truck, wherever it is)
			const FS47ScriptPoint& Pt = K.Look.bSet ? K.Look : K.Cam;
			if (!Pt.bSet) continue;
			Out.StageX = Pt.X; Out.StageZ = Pt.Z; Out.StageUp = Pt.Up;
			Out.bFromMarks = true;
		}
		else if (K.Kind == TEXT("view"))
		{
			if (!K.Cam.bSet) continue;
			Out.SeatX = K.Cam.X; Out.SeatZ = K.Cam.Z; Out.SeatM = D.Type == EType::Mirror ? D.SeatM : MarkSeatM;
			Out.bFromMarks = true;
		}
	}
	return Out;
}

const S47RoadAnchors::FAnchor& S47RoadAnchors::Get(EAnchor A)
{
	S47RoadAnchorsLocal::FCache& C = S47RoadAnchorsLocal::Cache();
	const int32 I = FMath::Clamp(int32(A), 0, int32(EAnchor::Num) - 1);
	if (!C.bHave[I]) { C.A[I] = Resolve(EAnchor(I), S47DirectorMarks::Known()); C.bHave[I] = true; }
	return C.A[I];
}

bool S47RoadAnchors::OnSeat(const FAnchor& A, double RoadX, double RoadZ)
{
	return FMath::Abs(RoadX - A.SeatX) <= HwyHalfM && FMath::Abs(RoadZ - A.SeatZ) <= A.SeatM;
}

bool S47RoadAnchors::OpenOn(const FDef& D, int32 Night, double HourOfDay)
{
	if (Night < D.FromNight) return false;
	if (D.NotBeforeHour <= 0) return true;
	const double H = HourOfDay < 8 ? HourOfDay + 24 : HourOfDay; // (the night runs to 08:00, as FS47FreeformSession::NightOf)
	return H >= D.NotBeforeHour;
}

bool S47RoadAnchors::Free(EAnchor A, int32 Seed, int32 Night)
{
	const S47RoadAnchorsLocal::FUse& U = S47RoadAnchorsLocal::Uses();
	return FreeOn(Night, U.Seed == Seed ? U.Night[int32(A)] : 0, Def(A).RestNights);
}

void S47RoadAnchors::Use(EAnchor A, int32 Seed, int32 Night)
{
	S47RoadAnchorsLocal::FUse& U = S47RoadAnchorsLocal::Uses();
	if (U.Seed != Seed) { U = S47RoadAnchorsLocal::FUse(); U.Seed = Seed; }
	U.Night[int32(A)] = Night;
}

// ---------------------------------------------------------------- road:county_bend

bool S47RoadAnchors::BendFits(double TruckZ, double Dir, double Speed, double AheadM, double StageZ, double WaitS, double& OutAway)
{
	OutAway = (StageZ - TruckZ) * (Dir < 0 ? -1. : 1.);
	if (!FMath::IsFinite(OutAway) || OutAway < AheadM) return false;
	const double Reach = AheadM + FMath::Max(FMath::Abs(Speed), 8.) * WaitS;
	return OutAway <= FMath::Min(BendFarM, Reach);
}

bool S47RoadAnchors::BeginGlimpse(US47Main* M, int32 Serial, double TruckX, double TruckZ, double Dir, double Speed, double AheadM, bool bForced, bool bOwnPlace, double& OutStageZ)
{
	using namespace S47RoadAnchorsLocal;
	if (!On() || bForced || bOwnPlace || !M || !M->Freeform || !Driving(M)) return false; // (off: not even the marks file is read)
	const EAnchor K = EAnchor::CountyBend;
	const FDef& D = Def(K);
	const FAnchor& A = Get(K);
	const int32 Seed = M->Freeform->Seed(), Night = NightNow(M);
	double Away = 0;
	if (!OpenOn(D, Night, HourOf(M->Freeform->Clock())) || !OnSeat(A, TruckX, TruckZ) || !BendFits(TruckZ, Dir, Speed, AheadM, A.StageZ, D.WaitS, Away) || !Free(K, Seed, Night)) return false;
	FBend& B = Bend();
	B.Gaze.End();
	B = FBend();
	B.Serial = Serial; B.Phase = EPhase::Approach; B.StageZ = A.StageZ; B.AheadM = AheadM;
	Use(K, Seed, Night);
	OutStageZ = A.StageZ;
	UE_LOG(LogTemp, Display, TEXT("S47: anchor %s: the crossing put at the bend, %.0f m ahead of the truck (its own %.0f m), out of sight until the truck comes on, waiting up to %.0f s (%s)"),
		D.Id, Away, AheadM, D.WaitS, A.bFromMarks ? TEXT("from the marks") : TEXT("the road's own geometry"));
	return true;
}

S47RoadAnchors::FGlimpseDo S47RoadAnchors::StepGlimpse(US47Main* M, double Dt, int32 Serial, bool bOnHwy, double TruckZ, double DirNow, bool bStanding)
{
	using namespace S47RoadAnchorsLocal;
	FGlimpseDo Do;
	FBend& B = Bend();
	if (B.Serial != Serial || B.Phase == EPhase::None || B.Phase == EPhase::Done || !M || !M->Freeform || !M->Player || !M->Web) return Do;
	const FDef& D = Def(EAnchor::CountyBend);
	if (!FMath::IsFinite(Dt) || Dt < 0) Dt = 0;
	if (B.Phase == EPhase::Approach)
	{
		B.Wait += Dt;
		const bool bWheel = bOnHwy && Driving(M);
		const double Away = (B.StageZ - TruckZ) * (DirNow < 0 ? -1. : 1.);
		if (bWheel && Away <= B.AheadM && Away > 0)
		{
			B.Phase = EPhase::Cross;
			B.Gaze.Begin(D.Id, TEXT("road"), TEXT("road"), NightNow(M));
			Do.bShows = true;
			UE_LOG(LogTemp, Display, TEXT("S47: anchor %s: the truck %.0f m off the bend after %.1f s: it crosses"), D.Id, Away, B.Wait);
			return Do;
		}
		// Off the highway or out of the cab it keeps waiting, hidden (the truck may come back on); turned, past, or the wait over: back
		// ahead of the truck (or the player) where it is now, by its heading now.
		if ((bWheel && Away <= 0) || B.Wait >= D.WaitS)
		{
			B.Phase = EPhase::Done;
			Do.bBack = Do.bShows = true;
			UE_LOG(LogTemp, Display, TEXT("S47: anchor %s: the crossing put back %.0f m ahead of the %s, by its heading now (%s after %.1f s)"), D.Id, B.AheadM,
				bWheel ? TEXT("truck") : TEXT("player"), bWheel && Away <= 0 ? TEXT("the truck turned or passed the bend") : !bWheel ? TEXT("the wait is over, off the highway or out of the cab") : TEXT("the wait is over"), B.Wait);
			return Do;
		}
		Do.bHold = Do.bHide = true;
		return Do;
	}
	// Crossing: its stop on the crown held for the driver's gaze (WatchGlimpse counts it).
	if (bStanding && B.Gaze.Secs < S47Gaze::SeenSecs && B.StandHeld < BendStandMaxS)
	{
		B.StandHeld += Dt;
		Do.bHold = true;
	}
	return Do;
}

void S47RoadAnchors::WatchGlimpse(US47Main* M, double Dt, int32 Serial, bool bShown, const FVector& AtScene, double Head, bool bLit)
{
	using namespace S47RoadAnchorsLocal;
	FBend& B = Bend();
	if (B.Serial != Serial || B.Phase != EPhase::Cross || !B.Gaze.bActive || !M || !M->Player || !M->Web) return;
	if (!bShown) { B.Gaze.Tick(Dt, S47Gaze::FSight()); return; } // (not there to be seen: no time counted)
	S47Gaze::FSight S = Direct(M, AtScene, Head, 130.);
	S.bClear &= bLit; // the act's own light rule: the shade in the dark is not seen however it is looked at
	B.Gaze.Tick(Dt, S);
	StandFor(M, Def(EAnchor::CountyBend).Id, B.Gaze.Night, AtScene, Head, 130.);
}

bool S47RoadAnchors::GlimpseWaiting(int32 Serial)
{
	const S47RoadAnchorsLocal::FBend& B = S47RoadAnchorsLocal::Bend();
	return B.Serial == Serial && B.Phase == S47RoadAnchorsLocal::EPhase::Approach;
}

bool S47RoadAnchors::GlimpseWatching(int32 Serial)
{
	const S47RoadAnchorsLocal::FBend& B = S47RoadAnchorsLocal::Bend();
	return B.Serial == Serial && (B.Phase == S47RoadAnchorsLocal::EPhase::Approach || B.Phase == S47RoadAnchorsLocal::EPhase::Cross);
}

void S47RoadAnchors::EndGlimpse(int32 Serial)
{
	S47RoadAnchorsLocal::FBend& B = S47RoadAnchorsLocal::Bend();
	if (B.Serial != Serial || B.Phase != S47RoadAnchorsLocal::EPhase::Cross) return;
	B.Phase = S47RoadAnchorsLocal::EPhase::Done;
	B.Gaze.End();
	UE_LOG(LogTemp, Display, TEXT("S47: anchor %s: the crossing is over (its stop held %.1f s for the gaze)"), Def(EAnchor::CountyBend).Id, B.StandHeld);
}

void S47RoadAnchors::CloseAct(const FString& Id)
{
	using namespace S47RoadAnchorsLocal;
	FBend& B = Bend();
	if ((Id.IsEmpty() || Id == TEXT("road_glimpse")) && (B.Phase == EPhase::Approach || B.Phase == EPhase::Cross))
	{
		UE_LOG(LogTemp, Display, TEXT("S47: anchor %s: the act ended (%s) before its crossing was over"), Def(EAnchor::CountyBend).Id, B.Phase == EPhase::Approach ? TEXT("still waiting at the bend") : TEXT("crossing"));
		B.Phase = EPhase::Done;
		B.Gaze.End();
	}
	FMirror& R = Mirror();
	if ((Id.IsEmpty() || Id == TEXT("hitchhiker")) && R.bHeld)
	{
		UE_LOG(LogTemp, Display, TEXT("S47: anchor %s: the act ended while she was held (after %.1f s)"), Def(EAnchor::Rearview).Id, R.Wait);
		R.bHeld = false; R.bDecided = true;
		R.Gaze.End();
	}
}

// ---------------------------------------------------------------- road:rearview

bool S47RoadAnchors::InMirror(const FVector& BackFlat, const FVector& From, const FVector& Her, double ConeDeg, double MinM, double MaxM)
{
	const FVector To(Her.X - From.X, 0, Her.Z - From.Z), Back(BackFlat.X, 0, BackFlat.Z);
	const double Dist = To.Size();
	if (Dist < MinM || Dist > MaxM || Back.IsNearlyZero()) return false;
	const double Cos = FVector::DotProduct(To / Dist, Back.GetSafeNormal());
	return Cos >= FMath::Cos(FMath::DegreesToRadians(ConeDeg));
}

bool S47RoadAnchors::StepRearview(US47Main* M, double Dt, int32 Serial, bool bForced, bool bHere, const FVector& HerScene)
{
	using namespace S47RoadAnchorsLocal;
	FMirror& R = Mirror();
	if (R.Serial != Serial) { R.Gaze.End(); R = FMirror(); R.Serial = Serial; }
	if (R.bDecided && !R.bHeld) return false;
	const EAnchor K = EAnchor::Rearview;
	const FDef& D = Def(K);
	if (!FMath::IsFinite(Dt) || Dt < 0) Dt = 0;
	FS47Truck* T = M && M->World && Driving(M) ? M->World->CabTruck() : nullptr;
	const FS47DriveController* Dr = T ? M->World->CabDrive() : nullptr;
	const FS47Mirrors* Mi = T ? T->Mirrors() : nullptr;
	const bool bLive = Mi && Mi->Live() && M->Player && M->Web && M->Freeform;
	double Rx = 0, Rz = 0;
	const bool bHwy = bLive && Dr && S47OpenLand::RoadOf(M->Web->Area(), Dr->Pos.X, Dr->Pos.Z, Rx, Rz) && FMath::Abs(Rx) < HwyHalfM;
	FVector Back = FVector::ZeroVector, From = FVector::ZeroVector;
	if (T) { Back = T->LocalToWorld(FVector(0, 0, 1)) - T->LocalToWorld(FVector::ZeroVector); From = T->LocalToWorld(Glass[2]); }
	const auto InField = [&] { return T && InMirror(Back, From, HerScene, MirrorConeDeg, MirrorNearM, D.SeeMax); };
	if (!R.bDecided)
	{
		R.bDecided = true;
		if (!On() || bForced || !bHere || !bHwy) return false;
		const int32 Seed = M->Freeform->Seed(), Night = NightNow(M);
		const FAnchor& A = Get(K); // (off: not even the marks file is read)
		if (!OpenOn(D, Night, HourOf(M->Freeform->Clock())) || !OnSeat(A, Rx, Rz) || !InField() || !Free(K, Seed, Night)) return false;
		Use(K, Seed, Night);
		R.bHeld = true;
		R.Gaze.Begin(D.Id, TEXT("figure"), TEXT("road"), Night);
		UE_LOG(LogTemp, Display, TEXT("S47: anchor %s: she stays on the shoulder behind, %.0f m back, in the mirrors, waiting up to %.0f s for the driver's look"),
			D.Id, FVector2D::Distance(FVector2D(From.X, From.Z), FVector2D(HerScene.X, HerScene.Z)), D.WaitS);
	}
	R.Wait += Dt;
	// Gone at once: the truck stopped near her or left (on foot, off the highway), she out of the mirrors' field, or the wait over.
	const TCHAR* Why = !bHere || !bHwy ? TEXT("the driver left the cab or the highway") : !InField() ? TEXT("out of the mirrors") : R.Wait >= D.WaitS ? TEXT("the wait is over") : nullptr;
	if (!Why)
	{
		// In a mirror: the view on one of the glasses, she in its field, the line from the tailgate to her clear; or straight at her.
		const FVector Eye = EyeThree(M->Player), Fwd = FwdThree(M->Player);
		double Off = -1;
		for (const FVector& G : Glass)
		{
			const double O = S47Gaze::OffDeg(Eye, Fwd, T->LocalToWorld(G));
			if (O >= 0 && (Off < 0 || O < Off)) Off = O;
		}
		S47Gaze::FSight S;
		S.OffDeg = Off;
		S.Dist = FVector2D::Distance(FVector2D(From.X, From.Z), FVector2D(HerScene.X, HerScene.Z));
		S.bInCone = Off >= 0 && Off <= S47Gaze::GlanceDeg;
		S.bClear = S.bInCone && S47Gaze::ClearTo(M->Web, S47Three::ToUE(T->LocalToWorld(TailOut)), S47Three::ToUE(HerScene + FVector(0, 1.2, 0)), TArrayView<UPrimitiveComponent* const>(), 150.);
		const S47Gaze::FSight Straight = Direct(M, HerScene, 1.65, D.SeeMax);
		const bool bStraight = Straight.bClear && Straight.OffDeg >= 0 && (!S.bClear || Straight.OffDeg < S.OffDeg);
		R.Gaze.Tick(Dt, bStraight ? Straight : S);
		StandFor(M, D.Id, R.Gaze.Night, HerScene, 1.65, D.SeeMax);
		if (R.Shown < 0 && R.Gaze.Secs >= S47Gaze::SeenSecs) R.Shown = 0;
		else if (R.Shown >= 0) R.Shown += Dt;
		if (R.Shown >= MirrorShowS) Why = TEXT("seen");
	}
	if (Why)
	{
		R.bHeld = false;
		R.Gaze.End();
		UE_LOG(LogTemp, Display, TEXT("S47: anchor %s: she is gone (%s after %.1f s)"), D.Id, Why, R.Wait);
		return false;
	}
	return true;
}

void S47RoadAnchors::ResetSession()
{
	using namespace S47RoadAnchorsLocal;
	Bend().Gaze.End(); Bend() = FBend();
	Mirror().Gaze.End(); Mirror() = FMirror();
	Cache() = FCache();
}

const TCHAR* S47RoadAnchors::HoldingNow()
{
	using namespace S47RoadAnchorsLocal;
	if (Mirror().bHeld) return Def(EAnchor::Rearview).Id;
	if (Bend().Phase == EPhase::Approach || Bend().Phase == EPhase::Cross) return Def(EAnchor::CountyBend).Id;
	return nullptr;
}

bool S47RoadAnchors::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&](bool bCond, const FString& What) { Lines.Add(FString::Printf(TEXT("%s road anchors: %s"), bCond ? TEXT("ok") : TEXT("FAIL"), *What)); bOk &= bCond; };
	// the list
	{
		bool bRows = All().Num() == 6, bIds = true, bRanges = true, bOrder = true;
		TSet<FString> Seen;
		int32 Wired = 0;
		for (int32 I = 0; I < All().Num(); ++I)
		{
			const FDef& D = All()[I];
			const FString Id = D.Id;
			bIds &= Id.StartsWith(TEXT("road:")) && !Seen.Contains(Id) && Find(Id) == &D;
			Seen.Add(Id);
			bOrder &= int32(D.Kind) == I;
			Wired += D.bWired ? 1 : 0;
			const double Flat = FVector2D::Distance(FVector2D(D.SeatX, D.SeatZ), FVector2D(D.StageX, D.StageZ));
			bRanges &= D.SeatM > 0 && D.SeeMin < D.SeeMax && D.RestNights >= 1 && D.WaitS > 0 && D.WaitS <= 20 && D.FromNight >= 1 && D.Exit && D.Cover && D.Nights
				&& FMath::Abs(D.SeatX) <= HwyHalfM && (D.Type == EType::Mirror || (Flat >= D.SeeMin - D.SeatM && Flat <= D.SeeMax + D.SeatM));
		}
		Check(bRows && bIds && bOrder && bRanges && Find(TEXT("road:none")) == nullptr,
			TEXT("six anchors of ANKERPUNKTER 3.3, ids unique, each Seat on the highway, its Stage within seeing distance, a rest, a wait of at most 20 s, a way out and cover"));
		Check(Wired == 2 && Def(EAnchor::CountyBend).bWired && Def(EAnchor::Rearview).bWired && Def(EAnchor::CountyBend).Type == EType::Roadside && Def(EAnchor::Rearview).Type == EType::Mirror
			&& Def(EAnchor::WindmillView).Type == EType::Horizon && Def(EAnchor::Wagon23).Type == EType::Roadside,
			TEXT("two wired (county_bend, rearview), the rest data; the types as the table has them"));
		Check(Def(EAnchor::CountyBend).FromNight <= 7 && Def(EAnchor::Rearview).FromNight >= 8 && Def(EAnchor::Wagon23).FromNight >= 22 && Def(EAnchor::CairnRise).FromNight >= 22,
			TEXT("the bend open for night 7's crossing; the mirror from week 2; the wagon and the rise in week 4"));
	}
	// marks
	{
		const FAnchor Fb = Resolve(EAnchor::CountyBend, TArrayView<const FS47DirectorMark>());
		TArray<FS47DirectorMark> Marks;
		FS47DirectorMark Stage; Stage.Kind = TEXT("place"); Stage.Note = TEXT("road:county_bend crown"); Stage.Look.bSet = true; Stage.Look.X = 1; Stage.Look.Z = 640; Stage.Look.Up = .5;
		FS47DirectorMark Seat; Seat.Kind = TEXT("view"); Seat.Note = TEXT("road:county_bend"); Seat.Cam.bSet = true; Seat.Cam.X = -2; Seat.Cam.Z = 400;
		FS47DirectorMark Longer; Longer.Kind = TEXT("place"); Longer.Note = TEXT("road:county_bend_far"); Longer.Look.bSet = true; Longer.Look.X = 5; Longer.Look.Z = 5;
		FS47DirectorMark Behind; Behind.Kind = TEXT("place"); Behind.Note = TEXT("road:rearview"); Behind.Look.bSet = true; Behind.Look.X = 50; Behind.Look.Z = 50;
		Marks.Add(Stage); Marks.Add(Seat); Marks.Add(Longer); Marks.Add(Behind);
		const FAnchor Mk = Resolve(EAnchor::CountyBend, Marks);
		const FAnchor Rv = Resolve(EAnchor::Rearview, Marks);
		Check(!Fb.bFromMarks && Fb.StageZ == 520 && Mk.bFromMarks && Mk.StageX == 1 && Mk.StageZ == 640 && Mk.StageUp == .5 && Mk.SeatX == -2 && Mk.SeatZ == 400 && Mk.SeatM == MarkSeatM
			&& !Rv.bFromMarks && Rv.StageZ == Def(EAnchor::Rearview).StageZ,
			TEXT("marks with the id as their note place the Stage and the Seat (road-local); a longer id is not its own; the mirror's Stage is never a mark's"));
		Check(OnSeat(Fb, 0, 520) && OnSeat(Fb, -8, 120) && !OnSeat(Fb, 0, 1000) && !OnSeat(Fb, 20, 520), TEXT("on the Seat: on the highway, within its stretch"));
	}
	// the week rule, cap and rest
	{
		const FDef& B = Def(EAnchor::CountyBend);
		const FDef& R = Def(EAnchor::Rearview);
		Check(!OpenOn(B, 6, 1) && OpenOn(B, 7, 0.5) && !OpenOn(R, 7, 1) && OpenOn(R, 8, 23), TEXT("the bend from night 7, the mirror from night 8, any hour (the acts keep their own)"));
		Check(FreeOn(5, 0, 2) && !FreeOn(5, 5, 2) && !FreeOn(7, 5, 2) && FreeOn(8, 5, 2), TEXT("once a night, then its rest"));
		const S47RoadAnchorsLocal::FUse Was = S47RoadAnchorsLocal::Uses();
		Use(EAnchor::CountyBend, 4711, 9);
		const bool bCap = !Free(EAnchor::CountyBend, 4711, 9) && Free(EAnchor::Rearview, 4711, 9) && Free(EAnchor::CountyBend, 4712, 9) && Free(EAnchor::CountyBend, 4711, 12);
		S47RoadAnchorsLocal::Uses() = Was;
		Check(bCap, TEXT("each anchor its own cap, for its own game"));
	}
	// the bend's fit
	{
		double Away = 0;
		const bool bSouth = BendFits(200, 1, 25, 90, 520, 20, Away) && FMath::IsNearlyEqual(Away, 320.);
		const bool bNorth = BendFits(900, -1, 25, 90, 520, 20, Away) && FMath::IsNearlyEqual(Away, 380.);
		const bool bTooNear = !BendFits(460, 1, 25, 90, 520, 20, Away);
		const bool bBehind = !BendFits(700, 1, 25, 90, 520, 20, Away);
		const bool bTooFar = !BendFits(-200, 1, 25, 90, 520, 20, Away) && BendFits(300, 1, 5, 60, 520, 20, Away) && !BendFits(250, 1, 5, 60, 520, 20, Away);
		const bool bSlow = !BendFits(100, 1, 2, 60, 520, 20, Away); // (420 m at no less than 8 m/s is 52.5 s: not within the wait)
		Check(bSouth && bNorth && bTooNear && bBehind && bTooFar && bSlow && BendFarM <= 600 && BendStandMaxS <= 20,
			TEXT("the bend takes a crossing only ahead of the truck, past the crossing's own distance, reached within the wait and BendFarM"));
	}
	// the mirror's field
	{
		const FVector Back(0, 0, 1), From(0, 1.9, 0);
		Check(InMirror(Back, From, FVector(2, 0, 40), MirrorConeDeg, MirrorNearM, 150) && !InMirror(Back, From, FVector(0, 0, -40), MirrorConeDeg, MirrorNearM, 150)
			&& !InMirror(Back, From, FVector(30, 0, 30), MirrorConeDeg, MirrorNearM, 150) && !InMirror(Back, From, FVector(0, 0, 8), MirrorConeDeg, MirrorNearM, 150)
			&& !InMirror(Back, From, FVector(0, 0, 200), MirrorConeDeg, MirrorNearM, 150) && MirrorGlass().Num() == 3 && TailOut.Z > 2,
			TEXT("rearview: behind within the mirrors' cone, MirrorNearM to SeeMax off; ahead, wide, too near or too far is not in them"));
		Check(MirrorHoldAge > .4 && MirrorHoldAge < 1.3 && MirrorShowS > 0, TEXT("rearview: her held pose is the turned one, shown (stage 4 turns at .4 s, hides at 1.3 s)"));
	}
	{
		IConsoleVariable* Cv = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.anchor.Road"));
		Check(Cv && FCString::Atoi(*Cv->GetDefaultValue()) == 1, TEXT("s47.anchor.Road is there, 1 by default"));
		const bool bWas = S47RoadAnchorsLocal::TestOffFlag();
		TestOff(true); const bool bHeldOff = !On(); TestOff(bWas);
		Check(bHeldOff, TEXT("a test holds the road's anchors off"));
	}
	return bOk;
}
