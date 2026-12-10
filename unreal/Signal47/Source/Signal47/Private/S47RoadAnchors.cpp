// ANCHOR-ROAD-20261203: the road's anchors (S47RoadAnchors.h).
#include "S47RoadAnchors.h"
#include "S47AlienInPlay.h"
#include "S47AnchorActs.h"
#include "S47Away.h"
#include "S47DirectorMarks.h"
#include "S47Drive.h"
#include "S47FarmAnchors.h"
#include "S47Freeform.h"
#include "S47Happenings.h"
#include "S47LoudSlots.h"
#include "S47Main.h"
#include "S47Mirrors.h"
#include "S47NightTally.h"
#include "S47OneNear.h"
#include "S47OpenLand.h"
#include "S47PaleBody.h"
#include "S47PhotoGaze.h"
#include "S47SaroAnchors.h"
#include "S47Three.h"
#include "S47TownAnchors.h"
#include "S47Truck.h"
#include "S47Taken.h"
#include "S47TripoCreature.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47WeekCase.h"
#include "S47World.h"
#include "Components/PointLightComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "HAL/IConsoleManager.h"

namespace S47RoadAnchorsLocal
{
	using namespace S47RoadAnchors;
	TAutoConsoleVariable<int32> CvAnchorRoad(TEXT("s47.anchor.Road"), 1, TEXT("ANCHOR-ROAD-20261203 (NattForNatt ANKERPUNKTER 3.3): 1 the road's anchors: road:county_bend (the road glimpse, started with the truck on the approach to the county road turnoff, crosses at the turnoff: out of sight until the truck is its own distance off, its stop on the crown kept for the driver's gaze up to 4 s; gone within 45 m as ever) and road:rearview (the woman by the road, passed, from night 8 with the truck's mirrors live: she stays on the shoulder behind until looked at in a mirror, up to 20 s, then is gone as before); each once a night at most, then its rest; marks with the anchor's id as their note place them. 0: exactly as before."));

	TAutoConsoleVariable<int32> CvMirrorStart(TEXT("s47.road.MirrorStart"), 1, TEXT("N-42 (RANKING-5; NETTENE night 10, the price): 1 from night 10 after 22:00, on a night the player has been near (a figure seen or glimpsed within 40 m, or the nearness band close), the first engine start after it puts the Pale One 6-9 m behind the truck in the mirrors, lit by the tail lights; only in the mirror: gone when the view turns to it, the truck has gone 15 m, or after it was seen; once a game (given back if never looked at). Needs s47.anchor.Road. 0: exactly as before."));
	TAutoConsoleVariable<float> CvMirrorStartLm(TEXT("s47.road.MirrorStartLm"), 1400.f, TEXT("N-42: the tail lights' red glow on the Pale One behind the truck at the start, lumens, on its body alone (lighting channel 1). 0: none."));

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
		{ EAnchor::StartMirror, TEXT("road:start_mirror"), EType::Mirror,
			0, 900, 3300,                      // wherever the truck stands when its engine starts (the Seat is not asked)
			0, 0, 7.5, StartBackMinM, StartBackMaxM, // behind the truck, in its mirrors (seeded within this)
			10, 22, 30, 20,                    // night 10, after 22:00; once a game
			TEXT("drive on, or turn round"), TEXT("the cab; not turning round"),
			TEXT("10 the price: the pale one in the mirror when the engine starts"), true },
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

	// road:start_mirror (N-42)
	struct FStart
	{
		int32 Seed = 0; bool bSeeded = false;
		int32 NearNight = 0;         // the last night the nearness band was close
		bool bWasRun = false;        // last frame: at the wheel with the engine running
		bool bForced = false;        // F10: the next start brings it
		bool bHeld = false, bWasForced = false;
		double Wait = 0, Shown = -1;
		FVector Feet = FVector::ZeroVector, TruckAt = FVector::ZeroVector;
		double Yaw = 0, Back = 0;
		S47Gaze::FWatcher Gaze;
		TSharedPtr<FS47PaleBody> Body;
		TWeakObjectPtr<AS47Web> Web;
		TWeakObjectPtr<UPointLightComponent> Glow;
		bool bOwnLight = false; // its body on lighting channel 1 alone (channel 0 dropped) while it stands
	};
	FStart& Start() { static FStart S; return S; }
	bool& StartTestOff() { static bool b = false; return b; }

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
	if (S47NightTally::Busy()) return false;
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

// ---------------------------------------------------------------- road:start_mirror (N-42)

bool S47RoadAnchors::StartMirrorOn()
{
	return On() && !S47RoadAnchorsLocal::StartTestOff() && S47RoadAnchorsLocal::CvMirrorStart.GetValueOnGameThread() != 0;
}

bool S47RoadAnchors::StartMirrorDue(int32 Night, double HourOfDay, bool bNear, int32 LastNight)
{
	return LastNight <= 0 && bNear && OpenOn(Def(EAnchor::StartMirror), Night, HourOfDay);
}

bool S47RoadAnchors::NearRecord(const S47Gaze::FRecord& R, int32 Night)
{
	return R.Night == Night && R.Kind == TEXT("figure") && (R.Verdict == S47Gaze::EVerdict::Seen || R.Verdict == S47Gaze::EVerdict::Glimpsed)
		&& R.Dist >= 0 && R.Dist <= StartNearGazeM;
}

void S47RoadAnchors::StartMirrorSpot(int32 Seed, double& OutBack, double& OutSide)
{
	FRandomStream Rs(int32(uint32(Seed) * 2654435761u ^ 0x4E42u));
	OutBack = Rs.FRandRange(float(StartBackMinM), float(StartBackMaxM));
	OutSide = Rs.FRandRange(-.8f, .8f);
}

namespace S47RoadAnchorsLocal
{
	const TCHAR* StartId() { return Def(EAnchor::StartMirror).Id; }
	// bOwn: channel 1 alone (the tail lights' glow its only light; the moon, the yard lamps and the sky's light on channel 0 do not reach
	// it); else channel 0 alone, as the body is built. (Its own body: no one else's pale is changed.)
	void StartChannel(FS47PaleBody& B, bool bOwn)
	{
		const auto Set = [bOwn](UPrimitiveComponent* P)
		{
			if (P && (P->LightingChannels.bChannel0 == bOwn || P->LightingChannels.bChannel1 != bOwn)) P->SetLightingChannels(!bOwn, bOwn, P->LightingChannels.bChannel2);
		};
		Set(B.Creature.Mesh.Get());
		for (const auto& C : B.All) Set(C.Get());
	}
	void StartHide(FStart& S)
	{
		if (S.Body && S.Body->bBuilt)
		{
			S.Body->Apply(false, FVector::ZeroVector, 0, 0, 0, 0, 0, FS47PaleBody::EPose::Walk);
			if (S.bOwnLight) StartChannel(*S.Body, false);
		}
		S.bOwnLight = false;
		if (UPointLightComponent* L = S.Glow.Get()) if (L->IsVisible()) L->SetVisibility(false);
	}
	void StartEnd(FStart& S, const TCHAR* Why)
	{
		if (!S.bHeld) return;
		S.bHeld = false;
		S47NightTally::End(S47LoudSlots::ESys::Glimpse, StartId(), Why);
		const bool bLooked = S.Gaze.bGlance || S.Gaze.Secs > 0;
		S.Gaze.End();
		StartHide(S);
		// Events wait for the player: never looked at in a mirror at all, the game's one time is given back (F10's never took it).
		bool bBack = false;
		if (!bLooked && !S.bWasForced)
		{
			FUse& U = Uses();
			if (U.Seed == S.Seed && U.Night[int32(EAnchor::StartMirror)] > 0) { U.Night[int32(EAnchor::StartMirror)] = 0; bBack = true; }
		}
		UE_LOG(LogTemp, Display, TEXT("S47: anchor %s: gone (%s after %.1f s)%s"), StartId(), Why, S.Wait, bBack ? TEXT("; never looked at in a mirror: it may come again") : TEXT(""));
	}
	// Why it cannot stand there now (nullptr: it can).
	// Why it cannot stand there now (nullptr: it can). Never two Pale Ones at once: no anchor's act, happening, encounter or real body near.
	const TCHAR* StartRefused(US47Main* M, int32 Night, double LoudHour, bool bForced)
	{
		if (M->World->bCommuteVehicle) return TEXT("another vehicle");
		if (M->World->Trouble.Kind() != ES47Trouble::None) return TEXT("the truck in trouble");
		if (FS47WeekCase::Holds(M)) return TEXT("the week's case holds the ground");
		if ((M->Freeform->Taken && M->Freeform->Taken->Busy()) || (M->Away && M->Away->Abduction && M->Away->Abduction->Busy())) return TEXT("being taken");
		if (S47AnchorActs::HoldingNow() || HoldingNow() || S47SaroAnchors::HoldingNow() || S47TownAnchors::HoldingNow()) return TEXT("another anchor's act is up");
		if (S47FarmAnchors::HoldingNow()) return TEXT("the farm's mesa light is up");
		if (M->Freeform->Happenings && M->Freeform->Happenings->EventOn()) return TEXT("a happening is under way");
		if (S47AlienInPlay::Live(M)) return TEXT("an encounter is under way");
		if (S47OneNear::Band() >= 1) return TEXT("something real is near now");
		if (!bForced && S47NightTally::Busy()) return TEXT("another loud act is up");
		if (!bForced && !S47LoudSlots::May(S47LoudSlots::ESys::Glimpse, Night, LoudHour, false, StartId())) return TEXT("the night's loud book says no");
		return nullptr;
	}
	FVector StartGlowAt(const FS47Truck& T) { return T.LocalToWorld(FVector(0, .9, 3.3)); } // (the tail lights, about the tailgate)
	bool StartBegin(US47Main* M, FStart& S, bool bForced, int32 Night)
	{
		FS47Truck* T = M->World->CabTruck();
		FS47DriveController* Dr = M->World->CabDrive();
		const FS47Mirrors* Mi = T ? T->Mirrors() : nullptr;
		if (!T || !Dr || !Mi || !Mi->Live() || !M->Web || !M->Web->IsLoaded() || !M->Player)
		{
			UE_LOG(LogTemp, Display, TEXT("S47: anchor %s: due at the start, but no mirrors (another vehicle, or Settings > Vehicle mirrors off)"), StartId());
			return false;
		}
		if (const TCHAR* Why = StartRefused(M, Night, FS47Happenings::NightHour(M->Freeform->Clock()), bForced)) { UE_LOG(LogTemp, Display, TEXT("S47: anchor %s: due at the start, not now (%s)"), StartId(), Why); return false; }
		const FVector BackDir = T->LocalToWorld(FVector(0, 0, 1)) - T->LocalToWorld(FVector::ZeroVector), From = T->LocalToWorld(Glass[2]);
		double Back = 0, Side = 0;
		StartMirrorSpot(S.Seed, Back, Side);
		const double Tries[][2] = { { Back, Side }, { StartBackMinM, 0 }, { StartBackMaxM, -Side } };
		bool bFound = false;
		FVector Feet = FVector::ZeroVector;
		for (const auto& Tr : Tries)
		{
			FVector P = T->LocalToWorld(FVector(Tr[1], 0, Glass[2].Z + Tr[0]));
			P.Y = Dr->Area && Dr->Area->HasHeight() ? Dr->Area->Height(P.X, P.Z) : T->Position.Y;
			if (!InMirror(BackDir, From, P, MirrorConeDeg, StartTooNearM, StartBackMaxM + 1.5)) continue;
			if (!S47Gaze::ClearTo(M->Web, S47Three::ToUE(T->LocalToWorld(TailOut)), S47Three::ToUE(P + FVector(0, 1.2, 0)), TArrayView<UPrimitiveComponent* const>(), 150.)) continue;
			Feet = P; Back = Tr[0]; bFound = true;
			break;
		}
		if (!bFound) { UE_LOG(LogTemp, Display, TEXT("S47: anchor %s: due at the start, but nothing clear behind the truck in the mirrors"), StartId()); return false; }
		AS47Web* W = M->Web.Get();
		if (S.Web.Get() != W) { S.Body.Reset(); S.Glow.Reset(); S.Web = W; }
		if (!S.Body) { S.Body = MakeShared<FS47PaleBody>(); S.Body->CreatureAsset = S47KindBody::Pale; }
		if (!S.Body->bBuilt && !S.Body->Build(W, TEXT("#root"), TEXT("RoadStartMirrorPale"))) { UE_LOG(LogTemp, Warning, TEXT("S47: anchor %s: the Pale One's body could not be built"), StartId()); return false; }
		S.bHeld = true; S.bWasForced = bForced; S.Wait = 0; S.Shown = -1;
		S.Feet = Feet; S.TruckAt = T->Position; S.Back = Back;
		const FVector To = From;
		S.Yaw = FMath::Atan2(To.Z - Feet.Z, To.X - Feet.X); // (as the farm's bodies are turned: S47FarmScares YawTo)
		if (!bForced)
		{
			Use(EAnchor::StartMirror, S.Seed, Night);
			S47LoudSlots::Took(S47LoudSlots::ESys::Glimpse, Night, false, StartId());
		}
		S.Gaze.Begin(StartId(), TEXT("figure"), TEXT("road"), Night);
		StartChannel(*S.Body, true); S.bOwnLight = true;
		UE_LOG(LogTemp, Display, TEXT("S47: anchor %s: the engine started; the pale one stands %.1f m behind, turned to the truck, in the mirrors%s"), StartId(), Back, bForced ? TEXT(" (F10)") : TEXT(""));
		return true;
	}
	void StartPose(US47Main* M, FStart& S, const FS47Truck& T)
	{
		S.Body->Act = ES47Clip::Num; S.Body->Stand = ES47Clip::Listen;
		S.Body->Apply(true, S.Feet, S.Yaw, S.Yaw, 0, 0, S.Wait, FS47PaleBody::EPose::Listen);
		const float Lm = FMath::Max(0.f, CvMirrorStartLm.GetValueOnGameThread());
		AS47Web* W = M->Web.Get();
		UPointLightComponent* L = S.Glow.Get();
		if (Lm > 0 && W && (!L || L->GetOwner() != W))
		{
			L = NewObject<UPointLightComponent>(W, MakeUniqueObjectName(W, UPointLightComponent::StaticClass(), TEXT("S47RoadStartMirrorGlow")));
			L->SetupAttachment(W->GetRootComponent()); L->SetMobility(EComponentMobility::Movable);
			L->SetIntensityUnits(ELightUnits::Lumens); L->SetLightColor(FLinearColor(1.f, .09f, .05f));
			L->SetAttenuationRadius(1400.f); L->SetSourceRadius(20.f); L->SetCastShadows(false); L->SetVolumetricScatteringIntensity(0);
			L->SetIndirectLightingIntensity(0.f);
			L->SetLightingChannels(false, true, false); // (its body alone: nothing else round it is lit)
			L->RegisterComponent();
			S.Glow = L;
		}
		if (L)
		{
			L->SetWorldLocation(S47Three::ToUE(StartGlowAt(T)));
			L->SetIntensity(Lm);
			if (L->IsVisible() != (Lm > 0)) L->SetVisibility(Lm > 0);
		}
	}
}

void S47RoadAnchors::StepStartMirror(US47Main* M, double Dt)
{
	using namespace S47RoadAnchorsLocal;
	FStart& S = Start();
	FS47FreeformSession* F = M && M->IsFreeform() && M->Freeform.IsValid() && M->Freeform->Active() && M->World && M->Web && M->Player ? M->Freeform.Get() : nullptr;
	if (!F || !StartMirrorOn())
	{
		StartEnd(S, !F ? TEXT("not in play") : TEXT("s47.road.MirrorStart 0"));
		S.bWasRun = false; S.bForced = false;
		return;
	}
	const int32 Seed = F->Seed(), Night = NightNow(M);
	if (!S.bSeeded || S.Seed != Seed) { StartEnd(S, TEXT("another game (seed)")); const auto Body = S.Body; const auto Web = S.Web; const auto Glow = S.Glow; S = FStart(); S.Body = Body; S.Web = Web; S.Glow = Glow; S.Seed = Seed; S.bSeeded = true; }
	if (!FMath::IsFinite(Dt) || Dt < 0) Dt = 0;
	if (F->Held() || M->ModalOpen()) Dt = 0;
	// tonight near: the nearness band close (S47OneNear), or a figure's gaze line (seen or glimpsed within StartNearGazeM)
	if (S47OneNear::Band() >= 3) S.NearNight = Night;
	FS47DriveController* Dr = Driving(M) ? M->World->CabDrive() : nullptr;
	const bool bRun = Dr && Dr->bEngine;
	const bool bEdge = bRun && !S.bWasRun;
	S.bWasRun = bRun;
	if (bEdge && !S.bHeld)
	{
		bool bNear = S.NearNight == Night;
		if (!bNear) for (const S47Gaze::FRecord& R : S47Gaze::Records()) if (NearRecord(R, Night)) { bNear = true; break; }
		const FUse& U = Uses();
		const int32 Last = U.Seed == Seed ? U.Night[int32(EAnchor::StartMirror)] : 0;
		const bool bForced = S.bForced;
		S.bForced = false;
		if (bForced || StartMirrorDue(Night, HourOf(F->Clock()), bNear, Last)) StartBegin(M, S, bForced, Night);
	}
	if (!S.bHeld) return;
	FS47Truck* T = Driving(M) ? M->World->CabTruck() : nullptr;
	if (!T || !S.Body || !S.Body->bBuilt) { StartEnd(S, TEXT("the driver left the cab")); return; }
	S.Wait += Dt;
	const FVector Eye = EyeThree(M->Player), Fwd = FwdThree(M->Player);
	const FVector Chest = S.Feet + FVector(0, 1.0, 0);
	const double Straight = S47Gaze::OffDeg(Eye, Fwd, Chest);
	const double Moved = FVector2D::Distance(FVector2D(T->Position.X, T->Position.Z), FVector2D(S.TruckAt.X, S.TruckAt.Z));
	const TCHAR* Why = Straight >= 0 && Straight <= StartTurnDeg ? TEXT("the driver turned round") : Moved >= StartGoneM ? TEXT("the truck drove on") : S.Wait >= Def(EAnchor::StartMirror).WaitS ? TEXT("the wait is over") : nullptr;
	if (!Why)
	{
		// In a mirror: the view on one of the glasses, the line from the tailgate to it clear (as road:rearview).
		double Off = -1;
		for (const FVector& G : Glass)
		{
			const double O = S47Gaze::OffDeg(Eye, Fwd, T->LocalToWorld(G));
			if (O >= 0 && (Off < 0 || O < Off)) Off = O;
		}
		S47Gaze::FSight Si;
		Si.OffDeg = Off;
		Si.Dist = FVector2D::Distance(FVector2D(Eye.X, Eye.Z), FVector2D(S.Feet.X, S.Feet.Z));
		Si.bInCone = Off >= 0 && Off <= S47Gaze::GlanceDeg;
		Si.bClear = Si.bInCone && S47Gaze::ClearTo(M->Web, S47Three::ToUE(T->LocalToWorld(TailOut)), S47Three::ToUE(Chest + FVector(0, .2, 0)), TArrayView<UPrimitiveComponent* const>(), 150.);
		S.Gaze.Tick(Dt, Si);
		StandFor(M, StartId(), S.Gaze.Night, S.Feet, 1.6, 30.);
		if (S.Shown < 0 && S.Gaze.Secs >= S47Gaze::SeenSecs)
		{
			S.Shown = 0;
			UE_LOG(LogTemp, Display, TEXT("S47: anchor %s: in the mirror at the start (%.1f m behind, seen %.1fs)"), StartId(), Si.Dist, S.Gaze.Secs);
		}
		else if (S.Shown >= 0) S.Shown += Dt;
		if (S.Shown >= MirrorShowS && !S.Gaze.bLookingNow) Why = TEXT("seen in the mirror, the view off the glass");
	}
	if (Why) { StartEnd(S, Why); return; }
	StartPose(M, S, *T);
}

void S47RoadAnchors::StopStartMirror(const TCHAR* Why)
{
	S47RoadAnchorsLocal::FStart& S = S47RoadAnchorsLocal::Start();
	S47RoadAnchorsLocal::StartEnd(S, Why ? Why : TEXT("the game stopped"));
	S47RoadAnchorsLocal::StartHide(S); // (nothing held: the light and the body put away all the same)
	S.bWasRun = false; S.bForced = false;
}

bool S47RoadAnchors::DevStartMirror(US47Main* M, FString& OutWhy)
{
	if (!StartMirrorOn()) { OutWhy = TEXT("s47.road.MirrorStart or s47.anchor.Road is 0"); return false; }
	if (!M || !M->IsFreeform() || !M->Freeform.IsValid() || !M->Freeform->Active()) { OutWhy = TEXT("no Freeform game"); return false; }
	S47RoadAnchorsLocal::Start().bForced = true;
	UE_LOG(LogTemp, Display, TEXT("S47: anchor %s: F10 arms it for the next engine start"), S47RoadAnchorsLocal::StartId());
	return true;
}

bool S47RoadAnchors::StartMirrorSelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&](bool bCond, const FString& What) { Lines.Add(FString::Printf(TEXT("%s start mirror: %s"), bCond ? TEXT("ok") : TEXT("FAIL"), *What)); bOk &= bCond; };
	// part 1: the week rule
	Check(!StartMirrorDue(9, 23, true, 0) && !StartMirrorDue(10, 21.5, true, 0) && !StartMirrorDue(10, 19, true, 0) && !StartMirrorDue(10, 12, true, 0)
		&& StartMirrorDue(10, 22.5, true, 0) && StartMirrorDue(11, 2, true, 0) && StartMirrorDue(20, 23, true, 0),
		TEXT("never before night 10 nor before 22:00 (nor by day); from 22:00 to the night's end"));
	// part 2: nearness
	{
		S47Gaze::FRecord R; R.Night = 11; R.Kind = TEXT("figure"); R.Verdict = S47Gaze::EVerdict::Seen; R.Dist = 25;
		S47Gaze::FRecord Far = R; Far.Dist = 55;
		S47Gaze::FRecord Missed = R; Missed.Verdict = S47Gaze::EVerdict::Missed;
		S47Gaze::FRecord Light = R; Light.Kind = TEXT("light");
		S47Gaze::FRecord Glimpsed = R; Glimpsed.Verdict = S47Gaze::EVerdict::Glimpsed; Glimpsed.Dist = 40;
		Check(!StartMirrorDue(11, 23, false, 0) && NearRecord(R, 11) && NearRecord(Glimpsed, 11) && !NearRecord(R, 10) && !NearRecord(Far, 11) && !NearRecord(Missed, 11) && !NearRecord(Light, 11),
			TEXT("never without nearness: a figure seen or glimpsed within 40 m that night, not farther, missed, another night or a light"));
	}
	// part 3: once a game
	{
		Check(!StartMirrorDue(12, 23, true, 11) && !StartMirrorDue(29, 23, true, 10) && Def(EAnchor::StartMirror).RestNights >= 30 - Def(EAnchor::StartMirror).FromNight,
			TEXT("once a game: used, never again (its rest outlasts the month)"));
		const S47RoadAnchorsLocal::FUse Was = S47RoadAnchorsLocal::Uses();
		Use(EAnchor::StartMirror, 4711, 10);
		const bool bCap = !Free(EAnchor::StartMirror, 4711, 30) && Free(EAnchor::StartMirror, 4712, 12) && Free(EAnchor::Rearview, 4711, 10);
		S47RoadAnchorsLocal::Uses() = Was;
		Check(bCap, TEXT("its cap by the game's seed, apart from the woman in the mirror"));
	}
	// part 4: the spot in the mirrors' cone
	{
		const FVector Back(0, 0, 1), From(0, 1.9, 0);
		bool bSpots = true, bVaries = false;
		double B0 = 0, S0 = 0;
		StartMirrorSpot(1, B0, S0);
		for (int32 Seed = 1; Seed <= 64; ++Seed)
		{
			double B = 0, Sd = 0;
			StartMirrorSpot(Seed, B, Sd);
			double B2 = 0, Sd2 = 0;
			StartMirrorSpot(Seed, B2, Sd2);
			bSpots &= B >= StartBackMinM && B <= StartBackMaxM && FMath::Abs(Sd) <= .8 && B == B2 && Sd == Sd2
				&& InMirror(Back, From, FVector(Sd, 0, B), MirrorConeDeg, StartTooNearM, StartBackMaxM + 1.5);
			bVaries |= FMath::Abs(B - B0) > .3;
		}
		Check(bSpots && bVaries && InMirror(Back, From, FVector(0, 0, 6), MirrorConeDeg, StartTooNearM, StartBackMaxM + 1.5) && InMirror(Back, From, FVector(.5, 0, 9), MirrorConeDeg, StartTooNearM, StartBackMaxM + 1.5)
			&& !InMirror(Back, From, FVector(0, 0, 3), MirrorConeDeg, StartTooNearM, StartBackMaxM + 1.5) && !InMirror(Back, From, FVector(0, 0, -7), MirrorConeDeg, StartTooNearM, StartBackMaxM + 1.5),
			TEXT("6 to 9 m behind by the seed (the same each time), inside the mirrors' cone; 3 m (too near) and ahead are not"));
		// turning round: the body straight behind is far off the view ahead and at a side mirror, within StartTurnDeg when turned to it
		const FVector Eye(0, 1.6, 0), Body(0, 1.0, 7.5);
		Check(S47Gaze::OffDeg(Eye, FVector(0, 0, -1), Body) > 150 && S47Gaze::OffDeg(Eye, FVector(-.6, 0, -.8), Body) > StartTurnDeg
			&& S47Gaze::OffDeg(Eye, FVector(0, 0, 1), Body) <= StartTurnDeg && StartTurnDeg > S47Gaze::GlanceDeg && StartGoneM >= 10,
			TEXT("only in the mirror: ahead or at a side mirror it is out of sight; turned round to it, it is gone"));
	}
	// part 5: the row and the switch
	{
		const FDef& D = Def(EAnchor::StartMirror);
		IConsoleVariable* Cv = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.road.MirrorStart"));
		Check(FString(D.Id) == TEXT("road:start_mirror") && D.Type == EType::Mirror && D.bWired && D.FromNight == 10 && D.NotBeforeHour == 22 && D.WaitS <= 20
			&& Cv && FCString::Atoi(*Cv->GetDefaultValue()) == 1, TEXT("its row (road:start_mirror, a mirror's, night 10 from 22:00) and s47.road.MirrorStart there, 1 by default"));
		const bool bWas = S47RoadAnchorsLocal::StartTestOff();
		S47RoadAnchorsLocal::StartTestOff() = true; const bool bHeldOff = !StartMirrorOn(); S47RoadAnchorsLocal::StartTestOff() = bWas;
		Check(bHeldOff, TEXT("held off, nothing of it"));
	}
	return bOk;
}

void S47RoadAnchors::ResetSession()
{
	using namespace S47RoadAnchorsLocal;
	Bend().Gaze.End(); Bend() = FBend();
	Mirror().Gaze.End(); Mirror() = FMirror();
	StartEnd(Start(), TEXT("session start or Continue")); Start().bWasRun = false; Start().bForced = false; Start().NearNight = 0; // (its cap stays with the seed)
	Cache() = FCache();
}

const TCHAR* S47RoadAnchors::HoldingNow()
{
	using namespace S47RoadAnchorsLocal;
	if (Mirror().bHeld) return Def(EAnchor::Rearview).Id;
	if (Start().bHeld) return Def(EAnchor::StartMirror).Id;
	if (Bend().Phase == EPhase::Approach || Bend().Phase == EPhase::Cross) return Def(EAnchor::CountyBend).Id;
	return nullptr;
}

bool S47RoadAnchors::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&](bool bCond, const FString& What) { Lines.Add(FString::Printf(TEXT("%s road anchors: %s"), bCond ? TEXT("ok") : TEXT("FAIL"), *What)); bOk &= bCond; };
	// the list
	{
		bool bRows = All().Num() == 7, bIds = true, bRanges = true, bOrder = true;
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
			TEXT("six anchors of ANKERPUNKTER 3.3 and N-42's start mirror, ids unique, each Seat on the highway, its Stage within seeing distance, a rest, a wait of at most 20 s, a way out and cover"));
		Check(Wired == 3 && Def(EAnchor::CountyBend).bWired && Def(EAnchor::Rearview).bWired && Def(EAnchor::StartMirror).bWired && Def(EAnchor::CountyBend).Type == EType::Roadside && Def(EAnchor::Rearview).Type == EType::Mirror
			&& Def(EAnchor::WindmillView).Type == EType::Horizon && Def(EAnchor::Wagon23).Type == EType::Roadside,
			TEXT("three wired (county_bend, rearview, start_mirror), the rest data; the types as the table has them"));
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
