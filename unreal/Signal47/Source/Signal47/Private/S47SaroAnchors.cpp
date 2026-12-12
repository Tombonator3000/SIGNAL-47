// ANCHOR-SARO-20261203: the station's anchors (S47SaroAnchors.h).
#include "S47SaroAnchors.h"
#include "S47ArrayShot.h"
#include "S47AnchorRegistry.h"
#include "S47GroundCover.h"
#include "Engine/Level.h"
#include "GameFramework/Actor.h"
#include "S47DirectorMarks.h"
#include "S47DoorLoop.h"
#include "S47Hide.h"
#include "S47DuskOrb.h"
#include "S47FarmAnchors.h"
#include "S47FieldRadio.h"
#include "S47Freeform.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47OpenLand.h"
#include "S47PhotoGaze.h"
#include "S47Three.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47WindowWarn.h"
#include "S47World.h"
#include "HAL/IConsoleManager.h"

namespace S47SaroAnchorsLocal
{
	using namespace S47SaroAnchors;
	// N-19: the dusk orb waits for the gaze anywhere out of doors on SARO's ground, not only at the window or the truck's spot.
	TAutoConsoleVariable<int32> CvDuskYard(TEXT("s47.anchor.DuskYard"), 1, TEXT("N-19 (1): the low lights of a dusk visit also wait for the gaze (up to 20 s, 1 s of it is enough) from anywhere out of doors on SARO's ground within 150 m of them (the gate, the lot, the fence, the ramp), their flight held and drawn toward the player's view by at most 40 degrees; not indoors, not at the wheel, not in scenario A. 0: exactly as before (window and the truck's spot only)."));
	constexpr double GroundsRangeM = 150, GroundsTurnDeg = 40, GroundsMaxElevDeg = 25, GroundsRampS = 2.5, GroundsFloorM = 3;
	// The drawn lights moved toward the view: the angle off the view direction cut by at most TurnDeg, the distance kept. Pure (scene metres).
	FVector GroundsShift(const FVector& Eye, const FVector& Fwd, const FVector& Pos, double TurnDeg)
	{
		const FVector V = Pos - Eye;
		const double Len = V.Size();
		const FVector Fn = Fwd.GetSafeNormal();
		if (Len < 1. || Fn.IsNearlyZero()) return FVector::ZeroVector;
		const FVector Vn = V / Len;
		const double Dot = FMath::Clamp(FVector::DotProduct(Vn, Fn), -1., 1.);
		const double Off = FMath::Acos(Dot), T = FMath::Min(Off, FMath::DegreesToRadians(TurnDeg));
		const FVector P = (Fn - Vn * Dot).GetSafeNormal();
		if (T < FMath::DegreesToRadians(1.) || P.IsNearlyZero()) return FVector::ZeroVector;
		FVector New = Eye + (Vn * FMath::Cos(T) + P * FMath::Sin(T)) * Len;
		// never higher than GroundsMaxElevDeg above the eye's own level (the ground's floor is the caller's: it knows the ground there)
		const double Horiz = FVector2D(New.X - Eye.X, New.Z - Eye.Z).Size();
		New.Y = FMath::Min(New.Y, FMath::Max(Pos.Y, Eye.Y + Horiz * FMath::Tan(FMath::DegreesToRadians(GroundsMaxElevDeg))));
		return New - Pos;
	}
	TAutoConsoleVariable<int32> CvAnchorSaro(TEXT("s47.anchor.Saro"), 1, TEXT("ANCHOR-SARO-20261203 (NattForNatt PLAN item 8): 1 the station's anchors: saro:ctrl_window (a visit of the low lights at the station's own first spot with the player in the control room: the drawn lights lifted a few metres, out of view, so the first hangs over the dishes outside the north glass, its flight held there up to 20 s for the gaze or until the player leaves the Seat, then it plays on) and saro:yard_lamp_edge (the light over the truck in the yard, from night 8 and 22:00: the visit holds and nothing startles until the player out on the yard has looked, or 20 s); each once a night at most, then its rest; marks with the anchor's id as their note place them, else the station's own geometry. ANCHOR-SARO-MORE-20261203: also saro:ctrl_window for the array's own moves (night 1's turn at 00:41, night 4's drives at 02:14: with the player in the control room on its Seat and the dishes out of view, the move waits up to 20 s for the view to come to them, then plays as before; watched 12 s) and saro:hall_service_door (from night 15, the service door the small hint opened, watched up to 20 s from the corridor); every wired anchor stands for the camera while it holds. 0: exactly as before."));

	// ANKERPUNKTER 3.1, in its order. Scene metres (x east, y up, z south). See the header for where each number comes from.
	const FDef Defs[] = {
		{ EAnchor::CtrlWindow, TEXT("saro:ctrl_window"), EType::Window,
			-0.9, -3.55, 6, true,              // the console desk at the north glass (S47ArrayShot::WINDOW_EYE0), the room round it
			-3.25, 5, -47, 30, 60,             // over the dishes between S-02 and S-03 (FS47DuskOrb::HomeX/HomeZ), 5 m up
			1, 0, 2, 20,
			TEXT("the control room's door to the corridor, away from the glass"), TEXT("the console desk; the room's lights off"),
			TEXT("1 the dishes turn (00:41), 4 the 02:14 drives, 10 the light over the dishes, 15 the light that does not turn, 27"), true },
		{ EAnchor::CtrlGlassHigh, TEXT("saro:ctrl_glass_high"), EType::Window,
			-0.9, -3.55, 3, true,
			-0.9, 2.4, -5.25, 1, 4,            // the upper pane from outside (S47WindowWarn: panes to 2.67 m, the peek spots at z -5.25)
			14, 0, 3, 20,
			TEXT("the corridor door"), TEXT("the console desk"), TEXT("14 the handprint"), false },
		{ EAnchor::RoofWest, TEXT("saro:roof_west"), EType::Horizon,
			-1.5, -1.0, 6, false,              // on the roof over the control room (S47AudioMixer's roof point, 3.6 m up)
			-1150, 60, -1.0, 800, 1500,        // low over the land to the west, past the windmill
			2, 0, 2, 20,
			TEXT("the roof hatch down"), TEXT("the parapet"), TEXT("2 second 0 and the column, 13 the mark in the sky, 30 the carrier"), false },
		{ EAnchor::YardLampEdge, TEXT("saro:yard_lamp_edge"), EType::LampEdge,
			9.8, 7.9, 25, false,               // the yard by the truck: the pad (S47Legs::SARO_PAD's middle) and round it
			11.9, 4, -11, 10, 45,              // the yard fence (S47SmallHints::FenceAt), the light in the air over it
			8, 22, 2, 20,
			TEXT("the building's service door, not past the fence"), TEXT("the truck; the building's corner"),
			TEXT("19 the pale one at the fence (and the light over the truck), 20 the light over the gravel"), true },
		{ EAnchor::HallServiceDoor, TEXT("saro:hall_service_door"), EType::Doorway,
			-2.4, 5.6, 2.5, true,              // the corridor by the control room's door (S47AudioMixer's corridor point)
			9, 1, 0, 6, 16,                    // the service door at the corridor's east end (S47SmallHints: service_door_open)
			15, 0, 3, 20,
			TEXT("into the control room, its door shut"), TEXT("the control room's door"), TEXT("15 the door open, 23 the crab in the lamp's cone"), true },
		{ EAnchor::ArchiveWindow, TEXT("saro:archive_window"), EType::Window,
			-3.7, 8.3, 2.5, true,              // the archive table (S47Hide: ff:hide:annex)
			-6, 9, -70, 30, 90,                // the array's middle (S47ArrayShot::TARGET); the archive's line to it not measured in the scene
			15, 0, 3, 20,
			TEXT("the corridor"), TEXT("under the archive table"), TEXT("23 the crab, 30 the carrier over the dishes"), false },
		{ EAnchor::DeskHide, TEXT("saro:desk_hide"), EType::Hide,
			2.05, 2.19, 0.8, true,             // under the desk (S47Hide: ff:hide:desk)
			-2.4, 1, 4.2, 2, 8,                // the control room's door
			15, 0, 3, 30,
			TEXT("out from under the desk to the corridor door"), TEXT("the desk itself"), TEXT("weeks 3-4"), false },
		{ EAnchor::RecordsNook, TEXT("saro:records_nook"), EType::Hide,
			-1.27, 9.25, 0.4, true,            // behind the card index (S47Hide: the nook)
			-2.4, 1, 5.6, 2, 8,                // the records room's way in from the corridor
			15, 0, 3, 30,
			TEXT("past the shelf to the corridor"), TEXT("the card index and the short shelf"), TEXT("weeks 3-4"), false },
		{ EAnchor::ArrayGap, TEXT("saro:array_gap"), EType::LampEdge,
			-3.25, -47, 6, false,              // out in the array (the low lights' first spot); S-03 and S-04 read live when wired
			-3.25, 2, -70, 15, 30,
			16, 22, 3, 20,
			TEXT("back along the service track to the building"), TEXT("the dish pedestals"), TEXT("16 the work lamp under the antenna, 26 the dish that stands wrong"), false },
		{ EAnchor::PhoneHall, TEXT("saro:phone_hall"), EType::Sound,
			-2.4, 5.6, 3, true,
			-1.27, 1.5, 9.25, 1, 12,           // the wall phone (S47Hide: the nook is under it)
			19, 0, 3, 20,
			TEXT("the control room"), TEXT("the corridor's corner"), TEXT("19 the phone at 03:10, 27 the handset and the drone"), false },
	};
	static_assert(UE_ARRAY_COUNT(Defs) == int32(EAnchor::Num), "one row per anchor, in order");

	// Night: the night each anchor was last used (its rest follows). Tonight (ANCHOR-SARO-MORE-20261203): a fixed beat's use, that night
	// only (no rest after it; not saved: the dish beats are once a game and come after the dusk_orb hours).
	struct FUse { int32 Seed = 0; int32 Night[int32(EAnchor::Num)] = {}; int32 Tonight[int32(EAnchor::Num)] = {}; };
	FUse& Uses() { static FUse U; return U; }
	struct FCache { bool bHave[int32(EAnchor::Num)] = {}; FAnchor Base[int32(EAnchor::Num)], A[int32(EAnchor::Num)]; };
	FCache& Cache() { static FCache C; return C; }

	// Actor movement does not change the level signature. Read its current transform
	// on every lookup, and never keep it in the marks/default cache.
	const FS47AnchorEntry* LivePoint(FName Kind, FName Id, FVector& Scene)
	{
		static const FName Saro(TEXT("saro"));
		const auto* E = FS47AnchorRegistry::Get().Find(Saro, Kind, Id);
		if (!E || E->Source != S47AnchorRegistry::ESource::LiveActor) return nullptr;
		const AActor* Actor = E->Actor.Get();
		if (!Actor || Actor->IsActorBeingDestroyed() || !Actor->GetLevel() || !Actor->GetLevel()->bIsVisible || !Actor->GetRootComponent()) return nullptr;
		Scene = FS47AnchorRegistry::WorldUEToThree(Actor->GetActorLocation());
		return Scene.ContainsNaN() ? nullptr : E;
	}

	const TCHAR* Placement(const FAnchor& A)
	{
		if (A.bLiveSeat && A.bLiveStage) return TEXT("live Seat and Stage");
		if (A.bLiveSeat) return TEXT("live Seat");
		if (A.bLiveStage) return TEXT("live Stage");
		return A.bFromMarks ? TEXT("from the marks") : TEXT("the station's own geometry");
	}

	// The visit held now: one anchor at a time, for one incident of dusk_orb in one game on one night. Kept after the hold for that
	// incident (FlightAge's held seconds, the shift fading out) until the next incident.
	struct FHold
	{
		int32 Incident = -1, Seed = 0, Night = 0;
		EAnchor Kind = EAnchor::Num;
		bool bEngaged = false, bDone = false;
		bool bGrounds = false;     // N-19: held from anywhere out of doors (the Kind is then YardLampEdge's, its id saro:grounds)
		double RampFrom = 0;       // N-19: the visit's Age it engaged at: the grounds' shift drifts in over GroundsRampS from there (never a jump)
		bool bFlight = false;      // the flight is held and the shift drawn (saro:ctrl_window; saro:grounds with the light on its flight)
		double H = 0;              // the flight's age it is held at (saro:ctrl_window)
		double HeldS = 0;          // seconds the flight was held
		double ReleaseAge = -1;    // the visit's Age when it played on
		FVector Shift = FVector::ZeroVector;
		FWait Act;
		S47Gaze::FWatcher Gaze;
		double NextSay = 0;        // DISH-SIGHT-20261203: the next time a stopped line may be logged (real seconds)
	};
	FHold& Hold() { static FHold H; return H; }
	bool& TestOffFlag() { static bool b = false; return b; }

	// ANCHOR-SARO-MORE-20261203: one of the array's own moves held for the gaze from the control room, then watched. One a night at a time.
	struct FDish
	{
		enum EPhase : uint8 { Idle, Waiting, Released, Watching, Done };
		int32 Act = -1, Seed = 0, Night = 0;
		EPhase Phase = Idle;
		double Waited = 0, Watched = 0;
		int32 Unasked = 0;         // game frames (not held: no pause, no modal) since it was last asked: a move no longer asked for is let go
		FString Id;                // its gaze line's and the camera's id: the anchor's, or IdDish while a dusk_orb hold owns the anchor
		S47Gaze::FWatcher Gaze;
		double NextSay = 0;        // DISH-SIGHT-20261203: the next time a stopped line may be logged (real seconds)
		S47Gaze::FSampled Sight;   // GAZE-RATE-20261205 (s47.perf.GazeRate): the dishes' sight drawn 10 times a second, held between
		S47Gaze::FParts Parts;     // GAZE-RATE-20261205: the array's own parts, kept while they stand (not built each frame)
	};
	FDish& Dish() { static FDish D; return D; }
	bool& TestOffDishFlag() { static bool b = false; return b; }
	// The service door the small hint opened tonight, watched once from the corridor.
	struct FDoor
	{
		int32 Seed = 0, Night = 0;
		bool bOpened = false, bWatching = false, bDone = false;
		FWait Act;
		S47Gaze::FWatcher Gaze;
		double NextSay = 0;        // DISH-SIGHT-20261203: the next time a stopped line may be logged (real seconds)
		S47Gaze::FSampled Sight;   // GAZE-RATE-20261205 (s47.perf.GazeRate): the door's sight drawn 10 times a second, held between
	};
	FDoor& Door() { static FDoor D; return D; }
	const TCHAR* const ServiceDoorItem = TEXT("doorEast"); // (S47SmallHints' own)
	// DISH-SIGHT-20261203 (anchor shots run 7: 0.0 deg off the middle dish for 3 s, never clear): the dishes' roots are at y 0 of the scene
	// (AS47Web::DrawDishes), the bowl's hub some 12 m up (the yoke 7.8, the elevation axis 4.6 more); the points at 9 m, as the first
	// night's lamp check has them, and the array's own parts let the line through (AS47Web::DishComponents): a dish in the front rows is
	// the array seen, not a wall to the one behind it.
	constexpr double DishY = 9;
	constexpr int32 StaleAskFrames = 3;  // not asked for this many unheld frames: the move is let go
	const TCHAR* const IdDish = TEXT("saro:ctrl_window:dish");
	// The first light's first hop (FS47DuskOrb::Flight), once an incident: the anchor takes the visit only before it.
	struct FFirstHop { int32 Incident = -1, Seed = 0; double Visit = 0, At = 0; };
	double FirstHopAt(int32 Incident, int32 Seed, double Visit)
	{
		static FFirstHop C;
		if (C.Incident != Incident || C.Seed != Seed || C.Visit != Visit) { C.Incident = Incident; C.Seed = Seed; C.Visit = Visit; C.At = FS47DuskOrb::Flight(0, Seed, Visit).FirstHopAt; }
		return C.At;
	}

	double HourOf(double Clock) { return FMath::Fmod(FMath::Max(0., Clock), 86400.) / 3600.; }
	FVector EyeThree(const AS47Walker* P) { return S47Three::ToThree(P->EyeUE()); }
	FVector FwdThree(const AS47Walker* P) { const FVector E = P->EyeUE(); return S47Three::ToThree(E + P->ForwardUE() * 100.) - S47Three::ToThree(E); }
	// A slow hover (it is a thing under rotors, not a lamp on a pole), on the drawn place only.
	FVector Bob(double T) { return FVector(.25 * FMath::Sin(T * .53), .18 * FMath::Sin(T * 1.1 + .6), .2 * FMath::Sin(T * .71 + 1.3)); }
	// How much of the shift and hover is drawn now: all while held, fading out over ReturnS after.
	double Weight(const FHold& S, double Age)
	{
		if (!S.bFlight) return 0;
		const auto Ramp = [&S](double At) { return S.bGrounds ? FMath::SmoothStep(0., GroundsRampS, At - S.RampFrom) : 1.; };
		if (S.bEngaged) return Ramp(Age);
		if (!S.bDone || S.ReleaseAge < 0) return 0;
		return Ramp(S.ReleaseAge) * (1. - FMath::SmoothStep(0., ReturnS, Age - S.ReleaseAge));
	}

	S47Gaze::FSight SightOf(US47Main* M, const FVector& AtThree, double RangeM, bool bOutdoorOnly)
	{
		const AS47Web* Web = M->Web;
		const FVector Eye = M->Player->EyeUE(), Fwd = M->Player->ForwardUE();
		const FVector Pts[] = { S47Three::ToUE(AtThree), S47Three::ToUE(AtThree + FVector(0, .5, 0)), S47Three::ToUE(AtThree - FVector(0, .5, 0)) };
		S47Gaze::FSight S = S47Gaze::Sees(Eye, Fwd, Pts, S47Gaze::GlanceDeg, RangeM * 100.,
			[Web](const FVector& From, const FVector& To) { return S47Gaze::ClearTo(Web, From, To, TArrayView<UPrimitiveComponent* const>(), 150.); });
		S.Dist /= 100.;
		if (bOutdoorOnly && (FS47FieldRadio::InSaroBuilding(M) || S47FarmAnchors::PlayerIndoors(M))) S.bClear = false;
		return S;
	}

	// DISH-SIGHT-20261203: a sight within the glance cone but not clear: what stops the line (S47Gaze::ClearToWhy), at most every 2 s.
	void SayBlock(US47Main* M, const TCHAR* Id, const S47Gaze::FSight& S, TArrayView<const FVector> PtsUE, TArrayView<UPrimitiveComponent* const> Ignore, double SlackUE, double& NextSay)
	{
		if (S.bClear || S.OffDeg < 0 || S.OffDeg > S47Gaze::GlanceDeg || !PtsUE.IsValidIndex(S.Point) || !M || !M->Web || !M->Player) return;
		const double Now = FPlatformTime::Seconds();
		if (Now < NextSay) return;
		NextSay = Now + 2.;
		S47Gaze::FBlock Why;
		S47Gaze::ClearToWhy(M->Web, M->Player->EyeUE(), PtsUE[S.Point], Ignore, SlackUE, &Why);
		UE_LOG(LogTemp, Display, TEXT("S47: anchor %s: in view (%.1f deg off) but the line is stopped: %s pass, %s, %.1f m from the eye (point %d, %.0f m off)"),
			Id, S.OffDeg, *Why.Pass, Why.What.IsEmpty() ? TEXT("nothing named") : *Why.What, Why.FromEyeM, S.Point, FVector::Dist(M->Player->EyeUE(), PtsUE[S.Point]) / 100.);
	}

	// The player where each anchor wants them now.
	bool OnCtrlSeat(US47Main* M)
	{
		const AS47Walker* P = M->Player;
		return FS47FieldRadio::InSaroBuilding(M) && FS47ArrayShot::InControlRoom(P->Pos) && OnSeat(Get(EAnchor::CtrlWindow), P->Pos.X, P->Pos.Z);
	}
	bool OnYardSeat(US47Main* M)
	{
		const AS47Walker* P = M->Player;
		return !FS47FieldRadio::InSaroBuilding(M) && !S47FarmAnchors::PlayerIndoors(M) && OnSeat(Get(EAnchor::YardLampEdge), P->Pos.X, P->Pos.Z);
	}

	bool TryCtrl(US47Main* M, const FOrbFrame& In, int32 Seed, int32 Night, double Hour, const FVector& Anchor, double Age, FHold& S)
	{
		const EAnchor K = EAnchor::CtrlWindow;
		const FDef& D = Def(K);
		AS47Walker* P = M->Player;
		// Only the station's own first spot: never a visit its seed or a scenario put elsewhere.
		if (FVector2D::Distance(FVector2D(Anchor.X, Anchor.Z), FVector2D(FS47DuskOrb::HomeX, FS47DuskOrb::HomeZ)) > HomeNearM) return false;
		if (!OnCtrlSeat(M) || !OpenOn(D, Night, Hour) || Age > In.Visit - LateS) return false;
		// Only while the first light is still on its first leg, a second before its first hop.
		const double H = FMath::Max(Age, HoldFromS);
		if (H > FirstHopAt(In.Incident, In.Seed, In.Visit) - 1.) return false;
		if (!Free(K, Seed, Night)) return false;
		FVector Stage;
		if (!StageScene(M, K, Stage)) return false;
		const FVector Shift = Stage - FS47DuskOrb::Position(Anchor, H, 0, In.Seed);
		if (Shift.Size() > ShiftMaxM) return false; // (a Stage marked elsewhere: not relocated, the visit plays as it always did)
		// Lifted only out of view: every light shown now, where it is and where it will be, and the Stage (unless the first has not yet
		// faded in, so it comes up there in front of the player as a visit always begins).
		const FVector Eye = EyeThree(P), Fwd = FwdThree(P);
		for (int32 I = 0; I < FMath::Clamp(In.Lights, 1, FS47DuskOrb::Count); ++I)
		{
			if (FS47DuskOrb::Presence(Age, I, In.Seed, In.Visit) <= .02) continue;
			const FVector Now = FS47DuskOrb::Position(Anchor, Age, I, In.Seed);
			const double OffNow = S47Gaze::OffDeg(Eye, Fwd, Now), OffThen = S47Gaze::OffDeg(Eye, Fwd, Now + Shift);
			if ((OffNow >= 0 && OffNow < HiddenDeg) || (OffThen >= 0 && OffThen < HiddenDeg)) return false;
		}
		const double OffStage = S47Gaze::OffDeg(Eye, Fwd, Stage);
		if (FS47DuskOrb::Presence(Age, 0, In.Seed, In.Visit) > .05 && OffStage >= 0 && OffStage < HiddenDeg) return false;
		Use(K, Seed, Night);
		S.Kind = K; S.H = H; S.Shift = Shift; S.bFlight = true;
		UE_LOG(LogTemp, Display, TEXT("S47: anchor %s: the low lights hold over the dishes, %.0f m out from the control room's glass, lifted %.1f m (%s), waiting up to %.0f s for the gaze"),
			D.Id, FVector2D::Distance(FVector2D(P->Pos.X, P->Pos.Z), FVector2D(Stage.X, Stage.Z)), Shift.Size(), S47SaroAnchorsLocal::Placement(Get(K)), D.WaitS);
		return true;
	}

	bool TryYard(US47Main* M, const FOrbFrame& In, int32 Seed, int32 Night, double Hour, double Age, FHold& S)
	{
		const EAnchor K = EAnchor::YardLampEdge;
		const FDef& D = Def(K);
		AS47Walker* P = M->Player;
		if (!In.bTruck || !OpenOn(D, Night, Hour) || Age > In.Visit - LateS) return false;
		if (!OnYardSeat(M)) return false;
		if (FVector2D::Distance(FVector2D(P->Pos.X, P->Pos.Z), FVector2D(In.TruckAt.X, In.TruckAt.Z)) > YardSeeMaxM) return false;
		if (!Free(K, Seed, Night)) return false;
		Use(K, Seed, Night);
		S.Kind = K;
		UE_LOG(LogTemp, Display, TEXT("S47: anchor %s: the light over the truck holds, %.0f m from the player in the yard (%s), waiting up to %.0f s for the gaze"),
			D.Id, FVector::Dist(In.TruckAt, FVector(P->Pos.X, P->FloorY, P->Pos.Z)), S47SaroAnchorsLocal::Placement(Get(K)), D.WaitS);
		return true;
	}

	const TCHAR* IdOf(const FHold& S) { return S.bGrounds ? TEXT("saro:grounds") : Def(S.Kind).Id; }
	// N-19: out of doors on SARO's ground (StepDuskOrb has checked the area and that the player is not driving), the lights within range.
	bool OnGrounds(US47Main* M, const FVector& At)
	{
		const AS47Walker* P = M->Player;
		if (M->Freeform && ((M->Freeform->Hide && M->Freeform->Hide->Hidden()) || (M->Freeform->DoorLoop && M->Freeform->DoorLoop->Active()))) return false; // (hiding, the door loop and its chase)
		return !FS47FieldRadio::InSaroBuilding(M) && !S47FarmAnchors::PlayerIndoors(M)
			&& FVector2D::Distance(FVector2D(P->Pos.X, P->Pos.Z), FVector2D(At.X, At.Z)) <= GroundsRangeM;
	}
	// N-56: the light over the truck is the yard anchor's own: its night gate and its rest apply (the flight variant has neither). Pure.
	bool GroundsMay(bool bSwitch, bool bTruck, bool bOpen, bool bFree) { return bSwitch && (!bTruck || (bOpen && bFree)); }
	bool TryGrounds(US47Main* M, const FOrbFrame& In, int32 Seed, int32 Night, double Hour, const FVector& Anchor, double Age, FHold& S)
	{
		if (CvDuskYard.GetValueOnGameThread() == 0 || Age > In.Visit - LateS) return false;
		if (In.bTruck && !GroundsMay(true, true, OpenOn(Def(EAnchor::YardLampEdge), Night, Hour), Free(EAnchor::YardLampEdge, Seed, Night))) return false; // (the light over the truck keeps the yard anchor's own gate and rest)
		const double H = FMath::Max(Age, HoldFromS);
		const FVector At = In.bTruck ? In.TruckAt : FS47DuskOrb::Position(Anchor, H, 0, In.Seed);
		if (!OnGrounds(M, At)) return false;
		AS47Walker* P = M->Player;
		S.Kind = EAnchor::YardLampEdge; S.bGrounds = true;
		if (In.bTruck) Use(EAnchor::YardLampEdge, Seed, Night); // (N-56: the truck's light is the yard anchor's: it rests the next two nights)
		if (!In.bTruck)
		{
			S.H = H; S.bFlight = true;
			S.Shift = GroundsShift(EyeThree(P), FwdThree(P), At, GroundsTurnDeg);
			S.RampFrom = Age;
			const FVector To = At + S.Shift;
			const double Floor = US47Night::SaroFloorAt(M->Web, To.X, To.Z) + GroundsFloorM;
			if (To.Y < Floor) S.Shift.Y += Floor - To.Y;
		}
		UE_LOG(LogTemp, Display, TEXT("S47: anchor saro:grounds holds the dusk orb at the %s, %.0f m from the player out of doors night %d, waiting up to %.0f s for the gaze (turned %.1f m toward the view)"),
			In.bTruck ? TEXT("truck") : TEXT("flight"), FVector2D::Distance(FVector2D(P->Pos.X, P->Pos.Z), FVector2D(At.X, At.Z)), Night, Def(EAnchor::YardLampEdge).WaitS, S.Shift.Size());
		return true;
	}

	void Release(FHold& S, double Age, const TCHAR* Why)
	{
		S.bEngaged = false; S.bDone = true; S.ReleaseAge = Age;
		S.Gaze.End();
		UE_LOG(LogTemp, Display, TEXT("S47: anchor %s: the lights play on (%s after %.1f s)"), IdOf(S), Why, S.Act.Wait);
	}
}

bool S47SaroAnchors::On() { return !S47SaroAnchorsLocal::TestOffFlag() && S47SaroAnchorsLocal::CvAnchorSaro.GetValueOnGameThread() != 0; }
void S47SaroAnchors::TestOff(bool bOff) { S47SaroAnchorsLocal::TestOffFlag() = bOff; }

const TCHAR* S47SaroAnchors::TypeName(EType T)
{
	switch (T)
	{
	case EType::Window: return TEXT("window");
	case EType::Horizon: return TEXT("horizon");
	case EType::LampEdge: return TEXT("lamp edge");
	case EType::Doorway: return TEXT("doorway");
	case EType::Hide: return TEXT("hide");
	case EType::Sound: return TEXT("sound");
	default: return TEXT("?");
	}
}

TArrayView<const S47SaroAnchors::FDef> S47SaroAnchors::All() { return TArrayView<const FDef>(S47SaroAnchorsLocal::Defs, int32(EAnchor::Num)); }
const S47SaroAnchors::FDef& S47SaroAnchors::Def(EAnchor A) { return S47SaroAnchorsLocal::Defs[FMath::Clamp(int32(A), 0, int32(EAnchor::Num) - 1)]; }
const S47SaroAnchors::FDef* S47SaroAnchors::Find(const FString& Id)
{
	for (const FDef& D : All()) if (Id == D.Id) return &D;
	return nullptr;
}

S47SaroAnchors::FAnchor S47SaroAnchors::Resolve(EAnchor A, TArrayView<const FS47DirectorMark> Marks)
{
	const FDef& D = Def(A);
	FAnchor Out;
	Out.Kind = A;
	Out.SeatX = D.SeatX; Out.SeatZ = D.SeatZ; Out.SeatM = D.SeatM;
	Out.StageX = D.StageX; Out.StageUp = D.StageUp; Out.StageZ = D.StageZ;
	const FString Id = D.Id;
	for (const FS47DirectorMark& K : Marks)
	{
		if (!K.Note.TrimStartAndEnd().StartsWith(Id)) continue;
		// (a mark's note "saro:ctrl_window" must not be taken by an id it only begins: the next character ends the id)
		const FString Rest = K.Note.TrimStartAndEnd().Mid(Id.Len());
		if (!Rest.IsEmpty() && (FChar::IsAlnum(Rest[0]) || Rest[0] == TEXT('_'))) continue;
		if (K.Kind == TEXT("place"))
		{
			const FS47ScriptPoint& Pt = K.Look.bSet ? K.Look : K.Cam;
			if (Pt.bSet)
			{
				const FVector S = S47OpenLand::FromRoad(TEXT("saro"), Pt.X, Pt.Z);
				Out.StageX = S.X; Out.StageZ = S.Z; Out.StageUp = Pt.Up;
			}
			else if (K.Area == TEXT("saro")) { Out.StageX = K.Eye.X; Out.StageZ = K.Eye.Z; Out.StageUp = 1.5; } // (indoors: no land under it, the eye)
			else continue;
			Out.bStageFromMarks = Out.bFromMarks = true;
		}
		else if (K.Kind == TEXT("view"))
		{
			// The eye, in the scene's frame, when it was dropped at SARO (indoors too); else the camera over the land.
			if (K.Area == TEXT("saro")) { Out.SeatX = K.Eye.X; Out.SeatZ = K.Eye.Z; }
			else if (K.Cam.bSet) { const FVector S = S47OpenLand::FromRoad(TEXT("saro"), K.Cam.X, K.Cam.Z); Out.SeatX = S.X; Out.SeatZ = S.Z; }
			else continue;
			Out.SeatM = D.bSeatIndoors ? MarkSeatInM : MarkSeatOutM;
			Out.bSeatFromMarks = Out.bFromMarks = true;
		}
	}
	return Out;
}

const S47SaroAnchors::FAnchor& S47SaroAnchors::Get(EAnchor A)
{
	S47SaroAnchorsLocal::FCache& C = S47SaroAnchorsLocal::Cache();
	const int32 I = FMath::Clamp(int32(A), 0, int32(EAnchor::Num) - 1);
	if (!C.bHave[I]) { C.Base[I] = Resolve(EAnchor(I), S47DirectorMarks::Known()); C.bHave[I] = true; }
	FAnchor Out = C.Base[I];
	const FName Id(Def(Out.Kind).Id + 5); // strip "saro:" as in the level tags
	static const FName Seat(TEXT("seat")), Stage(TEXT("stage"));
	FVector Scene;
	if (const auto* Live = S47SaroAnchorsLocal::LivePoint(Seat, Id, Scene))
	{
		Out.bLiveSeat = true;
		Out.bSeatFromMarks = false;
		Out.SeatX = Scene.X; Out.SeatZ = Scene.Z;
		if (Live->RadiusM > 0.) Out.SeatM = Live->RadiusM;
	}
	if (S47SaroAnchorsLocal::LivePoint(Stage, Id, Scene))
	{
		Out.bLiveStage = true;
		Out.bStageFromMarks = false;
		Out.StageX = Scene.X; Out.StageZ = Scene.Z;
		Out.LiveStageY = Scene.Y;
		// Invert S47WorldSnapshot's projection, including exterior Stages viewed from indoors.
		const bool bIndoor = Out.Kind == EAnchor::HallServiceDoor || Out.Kind == EAnchor::DeskHide
			|| Out.Kind == EAnchor::RecordsNook || Out.Kind == EAnchor::PhoneHall;
		Out.StageUp = Scene.Y - (bIndoor ? 0. : S47GroundCover::SaroLand(Scene.X, Scene.Z));
	}
	Out.bFromMarks = Out.bSeatFromMarks || Out.bStageFromMarks;
	C.A[I] = Out;
	return C.A[I];
}

bool S47SaroAnchors::OnSeat(const FAnchor& A, double X, double Z)
{
	return FVector2D::Distance(FVector2D(X, Z), FVector2D(A.SeatX, A.SeatZ)) <= A.SeatM;
}

bool S47SaroAnchors::OpenOn(const FDef& D, int32 Night, double HourOfDay)
{
	if (Night < D.FromNight) return false;
	if (D.NotBeforeHour <= 0) return true;
	const double H = HourOfDay < 8 ? HourOfDay + 24 : HourOfDay; // (the night runs to 08:00, as FS47FreeformSession::NightOf)
	return H >= D.NotBeforeHour;
}

bool S47SaroAnchors::Free(EAnchor A, int32 Seed, int32 Night)
{
	const S47SaroAnchorsLocal::FUse& U = S47SaroAnchorsLocal::Uses();
	if (U.Seed == Seed && U.Tonight[int32(A)] == Night && Night > 0) return false; // (a fixed beat had it tonight)
	return FreeOn(Night, U.Seed == Seed ? U.Night[int32(A)] : 0, Def(A).RestNights);
}

bool S47SaroAnchors::Release(EAnchor A, int32 Seed, int32 Night)
{
	S47SaroAnchorsLocal::FUse& U = S47SaroAnchorsLocal::Uses();
	if (U.Seed != Seed || U.Night[int32(A)] != Night) return false;
	U.Night[int32(A)] = 0;
	return true;
}

void S47SaroAnchors::Use(EAnchor A, int32 Seed, int32 Night)
{
	S47SaroAnchorsLocal::FUse& U = S47SaroAnchorsLocal::Uses();
	if (U.Seed != Seed) { U = S47SaroAnchorsLocal::FUse(); U.Seed = Seed; }
	U.Night[int32(A)] = Night;
}

namespace S47SaroAnchorsLocal
{
	// ANCHOR-SARO-MORE-20261203: a fixed beat used the anchor tonight: no other act takes it tonight, and no rest follows.
	void UseTonight(EAnchor A, int32 Seed, int32 Night)
	{
		FUse& U = Uses();
		if (U.Seed != Seed) { U = FUse(); U.Seed = Seed; }
		U.Tonight[int32(A)] = Night;
	}
}

bool S47SaroAnchors::FWait::Step(double Dt, double SeenSecs, double WaitS, double HoldS)
{
	if (!bOn || bDone || !FMath::IsFinite(Dt) || Dt < 0) return false;
	Wait += Dt;
	if (Shown < 0 && SeenSecs >= S47Gaze::SeenSecs) Shown = 0;
	else if (Shown >= 0) Shown += Dt;
	bDone = Shown >= HoldS || (Shown < 0 && Wait >= WaitS);
	return bDone;
}

bool S47SaroAnchors::StageScene(US47Main* M, EAnchor A, FVector& Out)
{
	if (!M || !M->Web) return false;
	const FAnchor& An = Get(A);
	Out = FVector(An.StageX, An.bLiveStage ? An.LiveStageY : US47Night::SaroFloorAt(M->Web, An.StageX, An.StageZ) + An.StageUp, An.StageZ);
	return true;
}

const TCHAR* S47SaroAnchors::HoldingNow()
{
	const S47SaroAnchorsLocal::FHold& S = S47SaroAnchorsLocal::Hold();
	return S.bEngaged ? S47SaroAnchorsLocal::IdOf(S) : nullptr;
}

bool S47SaroAnchors::StepDuskOrb(US47Main* M, double Dt, const FOrbFrame& In, const FVector& Anchor, double Age)
{
	using namespace S47SaroAnchorsLocal;
	FHold& S = Hold();
	if (!M || !M->Freeform || !M->Player || !M->Web) return false;
	const int32 Seed = M->Freeform->Seed(), Night = FS47FreeformSession::NightOf(M->Freeform->Clock());
	// Another visit's (another incident, game or night): dropped, its line written if it never was.
	if ((S.bEngaged || S.bDone) && (S.Incident != In.Incident || S.Seed != Seed || S.Night != Night)) { S.Gaze.End(); S = FHold(); }
	if (S.bDone || In.bScenario) return false;
	const bool bHere = M->Web->Area() == TEXT("saro") && !(M->World && M->World->bDriving);
	if (!S.bEngaged)
	{
		if (!On() || !bHere) return false; // (off: not even the marks file is read)
		const double Hour = HourOf(M->Freeform->Clock());
		S.Incident = In.Incident; S.Seed = Seed; S.Night = Night;
		if (!TryCtrl(M, In, Seed, Night, Hour, Anchor, Age, S) && !TryYard(M, In, Seed, Night, Hour, Age, S)
			&& !TryGrounds(M, In, Seed, Night, Hour, Anchor, Age, S)) { S = FHold(); return false; }
		S.bEngaged = true; S.Act.Begin();
		S.Gaze.Begin(IdOf(S), TEXT("lights"), TEXT("saro"), Night);
	}
	const bool bCtrl = S.Kind == EAnchor::CtrlWindow;
	const bool bFlight = S.bFlight;
	if (bFlight) S.HeldS = FMath::Max(0., Age - S.H); // (the flight held at H; everything else of the visit runs on)
	// Off the Seat (out of the control room, indoors from the yard), or away from the station: it plays on at once.
	const FVector GroundsAt = S.bGrounds ? (In.bTruck ? In.TruckAt : FS47DuskOrb::Position(Anchor, FMath::Max(S.H, HoldFromS), 0, In.Seed)) : FVector::ZeroVector;
	if (!bHere || !(bCtrl ? OnCtrlSeat(M) : S.bGrounds ? OnGrounds(M, GroundsAt) : OnYardSeat(M)))
	{
		Release(S, Age, bHere ? TEXT("the player left the Seat") : TEXT("the player left the station"));
		return false;
	}
	const FVector At = bFlight ? OrbDrawn(In.Incident, Anchor, Age, 0, In.Seed) : In.TruckAt;
	// The gaze, measured whatever s47.gaze.Log says (the act waits on it); only its line, list and journal are the switch's.
	// The window's line goes through the glass (S47Gaze::ClearTo looks through glass); the yard's only out of doors.
	const S47Gaze::FSight OrbSight = SightOf(M, At, bCtrl || S.bGrounds ? 150. : 100., !bCtrl);
	S.Gaze.Tick(Dt, OrbSight);
	{
		// DISH-SIGHT-20261203: in view but stopped: what stops it, in the log (as the array's moves and the door)
		const FVector OrbPts[] = { S47Three::ToUE(At), S47Three::ToUE(At + FVector(0, .5, 0)), S47Three::ToUE(At - FVector(0, .5, 0)) };
		if (OrbSight.bInCone || (OrbSight.OffDeg >= 0 && OrbSight.OffDeg <= S47Gaze::GlanceDeg)) SayBlock(M, IdOf(S), OrbSight, OrbPts, TArrayView<UPrimitiveComponent* const>(), 150., S.NextSay);
	}
	// ANCHOR-SARO-MORE-20261203: it stands for the camera while it holds (the window's through the glass: not an outdoor-only thing)
	{
		const FVector Pts[] = { S47Three::ToUE(At), S47Three::ToUE(At + FVector(0, .5, 0)), S47Three::ToUE(At - FVector(0, .5, 0)) };
		S47PhotoGaze::Stands(IdOf(S), Night, Pts, (bCtrl || S.bGrounds ? 150. : 100.) * 100., 150., TArrayView<UPrimitiveComponent* const>(),
			!bCtrl && (FS47FieldRadio::InSaroBuilding(M) || S47FarmAnchors::PlayerIndoors(M)));
	}
	if (S.Act.Step(Dt, S.Gaze.Secs, Def(S.Kind).WaitS, ShowS))
	{
		Release(S, Age, S.Act.Shown >= 0 ? TEXT("seen") : TEXT("the wait is over"));
		return false;
	}
	return true;
}

double S47SaroAnchors::FlightAge(int32 Incident, double Age)
{
	const S47SaroAnchorsLocal::FHold& S = S47SaroAnchorsLocal::Hold();
	if (S.Incident != Incident || !S.bFlight || !(S.bEngaged || S.bDone)) return Age;
	return S.bEngaged ? FMath::Min(Age, S.H) : Age - S.HeldS;
}

FVector S47SaroAnchors::OrbDrawn(int32 Incident, const FVector& Anchor, double Age, int32 Index, int32 Seed)
{
	const S47SaroAnchorsLocal::FHold& S = S47SaroAnchorsLocal::Hold();
	const FVector At = FS47DuskOrb::Position(Anchor, FlightAge(Incident, Age), Index, Seed);
	if (S.Incident != Incident) return At;
	const double W = S47SaroAnchorsLocal::Weight(S, Age);
	return W > 0 ? At + (S.Shift + S47SaroAnchorsLocal::Bob(Age)) * W : At;
}

void S47SaroAnchors::EndDuskOrb()
{
	S47SaroAnchorsLocal::FHold& S = S47SaroAnchorsLocal::Hold();
	S.Gaze.End();
	if (S.bEngaged) { S.bEngaged = false; S.bDone = true; }
}

void S47SaroAnchors::ResetSession()
{
	S47SaroAnchorsLocal::FHold& S = S47SaroAnchorsLocal::Hold();
	S.Gaze.End();
	S = S47SaroAnchorsLocal::FHold();
	S47SaroAnchorsLocal::Cache() = S47SaroAnchorsLocal::FCache();
	// ANCHOR-SARO-MORE-20261203: a held move is let go (its caller starts it on its next ask); the door's watch dropped, its line written
	S47SaroAnchorsLocal::Dish().Gaze.End();
	S47SaroAnchorsLocal::Dish() = S47SaroAnchorsLocal::FDish();
	S47SaroAnchorsLocal::Door().Gaze.End();
	S47SaroAnchorsLocal::Door() = S47SaroAnchorsLocal::FDoor();
}

S47J::FObj S47SaroAnchors::Save()
{
	const S47SaroAnchorsLocal::FUse& U = S47SaroAnchorsLocal::Uses();
	S47J::FObj O;
	for (int32 I = 0; I < int32(EAnchor::Num); ++I)
	{
		if (U.Night[I] <= 0) continue;
		if (!O.IsValid()) { O = S47J::New(); S47J::Set(O, TEXT("seed"), U.Seed); }
		S47J::Set(O, Def(EAnchor(I)).Id, U.Night[I]);
	}
	return O;
}

void S47SaroAnchors::Load(const S47J::FObj& O)
{
	S47SaroAnchorsLocal::FUse& U = S47SaroAnchorsLocal::Uses();
	U = S47SaroAnchorsLocal::FUse();
	if (!O.IsValid()) return;
	U.Seed = S47J::Int(O, TEXT("seed"));
	for (int32 I = 0; I < int32(EAnchor::Num); ++I) U.Night[I] = FMath::Max(0, S47J::Int(O, Def(EAnchor(I)).Id));
}

// ---------------------------------------------------------------- ANCHOR-SARO-MORE-20261203
namespace S47SaroAnchorsLocal
{
	// Three of the dishes (the first, the middle, the last), DishY up, in Unreal's terms.
	// GAZE-HIDDEN-20261203 (anchor shots run 8: the middle dish S-14 is 231 m from the Seat; the array runs 40 to 421 m out): the dish
	// nearest the control room's Seat as well, and DishRangeM wide enough for the farthest.
	int32 DishPoints(US47Main* M, FVector (&Out)[4])
	{
		const AS47Web* W = M->Web;
		const int32 C = W ? W->DishCount() : 0;
		if (C <= 0) return 0;
		const FAnchor& A = Get(EAnchor::CtrlWindow);
		int32 Near = 0;
		for (int32 I = 1; I < C; ++I)
			if (FVector2D::DistSquared(FVector2D(W->DishX(I), W->DishZ(I)), FVector2D(A.SeatX, A.SeatZ)) < FVector2D::DistSquared(FVector2D(W->DishX(Near), W->DishZ(Near)), FVector2D(A.SeatX, A.SeatZ))) Near = I;
		const int32 Pick[4] = { Near, 0, C / 2, C - 1 };
		int32 N = 0;
		for (int32 K = 0; K < 4; ++K)
		{
			bool bHad = false;
			for (int32 J = 0; J < K; ++J) bHad |= Pick[J] == Pick[K];
			if (bHad) continue;
			Out[N++] = S47Three::ToUE(FVector(W->DishX(Pick[K]), DishY, W->DishZ(Pick[K])));
		}
		return N;
	}
	// The best sight of some points (Unreal's terms) within GlanceDeg and RangeM; a hit within SlackUE of a point is the thing itself.
	S47Gaze::FSight SightOfPts(US47Main* M, TArrayView<const FVector> PtsUE, double RangeM, double SlackUE, TArrayView<UPrimitiveComponent* const> Ignore = TArrayView<UPrimitiveComponent* const>())
	{
		const AS47Web* Web = M->Web;
		S47Gaze::FSight S = S47Gaze::Sees(M->Player->EyeUE(), M->Player->ForwardUE(), PtsUE, S47Gaze::GlanceDeg, RangeM * 100.,
			[Web, SlackUE, Ignore](const FVector& From, const FVector& To) { return S47Gaze::ClearTo(Web, From, To, Ignore, SlackUE); });
		S.Dist /= 100.;
		return S;
	}
	// The array's own parts (DISH-SIGHT-20261203). GAZE-RATE-20261205: kept in the watch's state while every part stands and the web is
	// the same (built again when the area is built again); with s47.perf.GazeRate 0 built every call, as before.
	TArrayView<UPrimitiveComponent* const> DishParts(US47Main* M, S47Gaze::FParts& Kept)
	{
		const AS47Web* W = M ? M->Web.Get() : nullptr;
		if (!Kept.Fresh(W))
		{
			TArray<UPrimitiveComponent*> All;
			if (W) W->DishComponents(All);
			Kept.Set(W, All);
		}
		return Kept.View();
	}
	bool AtStation(US47Main* M) { return M->Web->Area() == TEXT("saro") && !(M->World && M->World->bDriving); }
	bool OnHallSeat(US47Main* M)
	{
		const AS47Walker* P = M->Player;
		return FS47FieldRadio::InSaroBuilding(M) && OnSeat(Get(EAnchor::HallServiceDoor), P->Pos.X, P->Pos.Z);
	}
	void BeginDishWatch(FDish& D, int32 Night)
	{
		D.Phase = FDish::Watching; D.Watched = 0;
		D.Sight.Reset(); // (GAZE-RATE-20261205: drawn afresh for the watch)
		// (a dusk_orb hold on the same anchor now has its own watcher: this one gets its own id)
		D.Id = Hold().bEngaged && Hold().Kind == EAnchor::CtrlWindow ? FString(IdDish) : FString(Def(EAnchor::CtrlWindow).Id);
		D.Gaze.Begin(D.Id, DishActName(EDishAct(D.Act)), TEXT("saro"), Night);
	}
}

const TCHAR* S47SaroAnchors::DishActName(EDishAct A) { return A == EDishAct::FirstTurn ? TEXT("array turn") : TEXT("drives"); }
void S47SaroAnchors::TestOffDish(bool bOff) { S47SaroAnchorsLocal::TestOffDishFlag() = bOff; }
bool S47SaroAnchors::DishHolds(bool bOnSeat, bool bLooking, double Waited, double WaitS) { return bOnSeat && !bLooking && Waited < WaitS; }

bool S47SaroAnchors::HoldDishAct(US47Main* M, EDishAct Act)
{
	using namespace S47SaroAnchorsLocal;
	FDish& D = Dish();
	if (!M || !M->Freeform || !M->Player || !M->Web) return false;
	const int32 Seed = M->Freeform->Seed(), Night = FS47FreeformSession::NightOf(M->Freeform->Clock());
	if (D.Act == int32(Act) && D.Seed == Seed && D.Night == Night && D.Phase != FDish::Idle)
	{
		D.Unasked = 0;
		if (D.Phase == FDish::Waiting) return true;
		if (D.Phase == FDish::Released)
		{
			BeginDishWatch(D, Night);
			UE_LOG(LogTemp, Display, TEXT("S47: anchor %s: the %s plays now (after %.1f s), watched %.0f s"), Def(EAnchor::CtrlWindow).Id, DishActName(Act), D.Waited, DishWatchS);
		}
		return false;
	}
	// another act's or night's: dropped (its line written, if it was being watched)
	D.Gaze.End();
	D = FDish();
	if (!On() || TestOffDishFlag()) return false; // (off: exactly as before, not even the marks file is read)
	if (!AtStation(M) || !OnCtrlSeat(M) || !OpenOn(Def(EAnchor::CtrlWindow), Night, HourOf(M->Freeform->Clock()))) return false;
	FVector Pts[4];
	const int32 N = DishPoints(M, Pts);
	if (N <= 0) return false;
	D.Act = int32(Act); D.Seed = Seed; D.Night = Night; D.Unasked = 0;
	// A fixed beat of the night (once a game): the cap and rest do not refuse it; the anchor is taken for tonight only (no rest after).
	UseTonight(EAnchor::CtrlWindow, Seed, Night);
	const auto Parts = DishParts(M, D.Parts); // (GAZE-RATE-20261205: built here, kept for the watch)
	const S47Gaze::FSight Now = SightOfPts(M, TArrayView<const FVector>(Pts, N), DishRangeM, 400., Parts);
	if (Now.bClear && Now.bInCone)
	{
		BeginDishWatch(D, Night);
		UE_LOG(LogTemp, Display, TEXT("S47: anchor %s: the %s plays at once, the dishes already in view through the glass (%.0f deg off), watched %.0f s"),
			Def(EAnchor::CtrlWindow).Id, DishActName(Act), Now.OffDeg, DishWatchS);
		return false;
	}
	D.Phase = FDish::Waiting;
	UE_LOG(LogTemp, Display, TEXT("S47: anchor %s: the %s waits for the view to come to the dishes (%.0f deg off, %s), up to %.0f s"),
		Def(EAnchor::CtrlWindow).Id, DishActName(Act), Now.OffDeg, S47SaroAnchorsLocal::Placement(Get(EAnchor::CtrlWindow)), Def(EAnchor::CtrlWindow).WaitS);
	return true;
}

void S47SaroAnchors::ServiceDoorOpened(US47Main* M)
{
	using namespace S47SaroAnchorsLocal;
	if (!On() || !M || !M->Freeform) return;
	FDoor& R = Door();
	R.Gaze.End();
	R = FDoor();
	R.Seed = M->Freeform->Seed(); R.Night = FS47FreeformSession::NightOf(M->Freeform->Clock()); R.bOpened = true;
}

void S47SaroAnchors::StepFrame(US47Main* M, double Dt)
{
	using namespace S47SaroAnchorsLocal;
	FDish& D = Dish();
	FDoor& R = Door();
	// (nothing held or watched: nothing to do this frame)
	if (D.Phase != FDish::Waiting && D.Phase != FDish::Watching && !(R.bOpened && !R.bDone)) return;
	if (!M || !M->Freeform || !M->Player || !M->Web || !FMath::IsFinite(Dt) || Dt < 0) return;
	// A pause, a menu or a modal (the night held): nothing counts, the wait and the watch go on after it (its caller is not asked then either).
	if (M->Freeform->Held() || M->ModalOpen()) return;
	const int32 Seed = M->Freeform->Seed(), Night = FS47FreeformSession::NightOf(M->Freeform->Clock());
	const bool bHere = AtStation(M);
	// ---- the array's own move ----
	if (D.Phase == FDish::Waiting || D.Phase == FDish::Watching)
	{
		FVector Pts[4];
		const int32 N = DishPoints(M, Pts);
		const bool bGone = D.Seed != Seed || D.Night != Night || N <= 0;
		if (D.Phase == FDish::Waiting)
		{
			D.Waited += Dt;
			const auto Parts = DishParts(M, D.Parts);
			// GAZE-RATE-20261205 (s47.perf.GazeRate): the traces drawn 10 times a second, the last sight held between
			if (N > 0 && bHere) { if (D.Sight.Due(Dt)) D.Sight.Keep(SightOfPts(M, TArrayView<const FVector>(Pts, N), DishRangeM, 400., Parts)); }
			else D.Sight.Reset();
			const S47Gaze::FSight S = N > 0 && bHere ? D.Sight.Last : S47Gaze::FSight();
			if (N > 0 && bHere) SayBlock(M, Def(EAnchor::CtrlWindow).Id, S, TArrayView<const FVector>(Pts, N), Parts, 400., D.NextSay);
			const bool bSeat = bHere && OnCtrlSeat(M), bLooking = S.bClear && S.bInCone;
			const bool bStale = ++D.Unasked > StaleAskFrames;
			if (bGone || bStale || !DishHolds(bSeat, bLooking, D.Waited, Def(EAnchor::CtrlWindow).WaitS))
			{
				D.Phase = FDish::Released;
				UE_LOG(LogTemp, Display, TEXT("S47: anchor %s: the %s is let go (%s after %.1f s)"), Def(EAnchor::CtrlWindow).Id, DishActName(EDishAct(D.Act)),
					bGone ? TEXT("another night") : bStale ? TEXT("no longer asked for") : bLooking ? TEXT("the view came to the dishes") : !bSeat ? TEXT("the player left the Seat") : TEXT("the wait is over"), D.Waited);
			}
		}
		else if (bGone || !bHere)
		{
			D.Gaze.End(); D.Phase = FDish::Done;
		}
		else
		{
			const TArrayView<const FVector> P(Pts, N);
			const auto Parts = DishParts(M, D.Parts);
			if (D.Sight.Due(Dt)) D.Sight.Keep(SightOfPts(M, P, DishRangeM, 400., Parts)); // GAZE-RATE-20261205: 10 times a second
			const S47Gaze::FSight S = D.Sight.Last;
			D.Gaze.Tick(Dt, S);
			SayBlock(M, *D.Id, S, P, Parts, 400., D.NextSay);
			S47PhotoGaze::Stands(D.Id, Night, P, DishRangeM * 100., 400., Parts, false);
			D.Watched += Dt;
			if (D.Watched >= DishWatchS) { D.Gaze.End(); D.Phase = FDish::Done; }
		}
	}
	// ---- the service door the small hint opened ----
	if (R.bOpened && !R.bDone)
	{
		const FDef& Df = Def(EAnchor::HallServiceDoor);
		if (R.Seed != Seed || R.Night != Night) { R.Gaze.End(); R = FDoor(); }
		else if (!bHere) { if (R.bWatching) { R.Gaze.End(); R.bDone = true; } }
		else if (!M->Web->IsDoorOpen(ServiceDoorItem))
		{
			// shut again before it was watched (or while): nothing left to see
			if (R.bWatching) UE_LOG(LogTemp, Display, TEXT("S47: anchor %s: the door was shut while watched (%.1f s)"), Df.Id, R.Act.Wait);
			R.Gaze.End(); R.bDone = true;
		}
		else
		{
			FVector Base;
			const bool bStage = StageScene(M, EAnchor::HallServiceDoor, Base);
			const FVector Pts[] = { S47Three::ToUE(Base + FVector(0, -.7, 0)), S47Three::ToUE(Base), S47Three::ToUE(Base + FVector(0, .8, 0)) };
			if (!R.bWatching)
			{
				if (On() && bStage && OnHallSeat(M) && OpenOn(Df, Night, HourOf(M->Freeform->Clock())) && Free(EAnchor::HallServiceDoor, Seed, Night))
				{
					Use(EAnchor::HallServiceDoor, Seed, Night);
					R.bWatching = true; R.Act.Begin();
					R.Gaze.Begin(Df.Id, TEXT("door open"), TEXT("saro"), Night);
					UE_LOG(LogTemp, Display, TEXT("S47: anchor %s: the service door stands open %.0f m down the corridor (%s), watched up to %.0f s"),
						Df.Id, FVector::Dist(Base, FVector(M->Player->Pos.X, Base.Y, M->Player->Pos.Z)), S47SaroAnchorsLocal::Placement(Get(EAnchor::HallServiceDoor)), Df.WaitS);
				}
			}
			else
			{
				const bool bSeat = OnHallSeat(M);
				if (R.Sight.Due(Dt)) R.Sight.Keep(SightOfPts(M, Pts, Df.SeeMax + Df.SeatM, 60.)); // GAZE-RATE-20261205: 10 times a second
				const S47Gaze::FSight S = R.Sight.Last;
				R.Gaze.Tick(Dt, S);
				SayBlock(M, Df.Id, S, Pts, TArrayView<UPrimitiveComponent* const>(), 60., R.NextSay);
				S47PhotoGaze::Stands(Df.Id, Night, Pts, (Df.SeeMax + Df.SeatM) * 100., 60., TArrayView<UPrimitiveComponent* const>(), false);
				if (!bSeat || R.Act.Step(Dt, R.Gaze.Secs, Df.WaitS, ShowS))
				{
					UE_LOG(LogTemp, Display, TEXT("S47: anchor %s: the watch ends (%s after %.1f s)"), Df.Id, !bSeat ? TEXT("the player left the Seat") : R.Act.Shown >= 0 ? TEXT("seen") : TEXT("the wait is over"), R.Act.Wait);
					R.Gaze.End(); R.bDone = true;
				}
			}
		}
	}
}

bool S47SaroAnchors::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&](bool bCond, const FString& What) { Lines.Add(FString::Printf(TEXT("%s saro anchors: %s"), bCond ? TEXT("ok") : TEXT("FAIL"), *What)); bOk &= bCond; };
	// the list
	{
		bool bRows = All().Num() == 10, bIds = true, bRanges = true, bOrder = true;
		TSet<FString> Seen;
		for (int32 I = 0; I < All().Num(); ++I)
		{
			const FDef& D = All()[I];
			const FString Id = D.Id;
			bIds &= Id.StartsWith(TEXT("saro:")) && !Seen.Contains(Id) && Find(Id) == &D;
			Seen.Add(Id);
			bOrder &= int32(D.Kind) == I;
			const double Flat = FVector2D::Distance(FVector2D(D.SeatX, D.SeatZ), FVector2D(D.StageX, D.StageZ));
			bRanges &= D.SeatM > 0 && D.SeeMin < D.SeeMax && D.RestNights >= 1 && D.WaitS > 0 && D.WaitS <= 40 && D.FromNight >= 1 && D.Exit && D.Cover && D.Nights
				&& Flat >= D.SeeMin - D.SeatM && Flat <= D.SeeMax + D.SeatM;
		}
		Check(bRows && bIds && bOrder && bRanges && Find(TEXT("saro:none")) == nullptr,
			TEXT("ten anchors of ANKERPUNKTER 3.1, ids unique, each with a Seat, a Stage within its seeing distance, a rest, a wait, a way out and cover"));
		const FDef& W = Def(EAnchor::CtrlWindow);
		const FDef& Y = Def(EAnchor::YardLampEdge);
		int32 Wired = 0;
		for (const FDef& D : All()) Wired += D.bWired ? 1 : 0;
		Check(W.bWired && Y.bWired && Def(EAnchor::HallServiceDoor).bWired && Wired == 3 && W.Type == EType::Window && Y.Type == EType::LampEdge && Def(EAnchor::HallServiceDoor).Type == EType::Doorway
			&& Def(EAnchor::DeskHide).Type == EType::Hide && Def(EAnchor::PhoneHall).Type == EType::Sound,
			TEXT("three wired (ctrl_window, yard_lamp_edge, hall_service_door), the rest data; the types as the table has them"));
		// the window's line: from its Seat's eye over the desk, through a pane of the north glass, to the Stage over the dishes (ground 0)
		const FVector Eye(W.SeatX, FS47ArrayShot::WINDOW_EYE0.Y, W.SeatZ), Stage(W.StageX, W.StageUp, W.StageZ);
		const TOptional<FVector> OnGlass = FS47WindowWarn::OnGlass(Eye, Stage);
		const double Flat = FVector2D::Distance(FVector2D(Eye.X, Eye.Z), FVector2D(Stage.X, Stage.Z));
		Check(FS47ArrayShot::InControlRoom(FVector(W.SeatX, 1.6, W.SeatZ)) && OnGlass.IsSet() && FS47WindowWarn::PaneAt(OnGlass.GetValue()) != INDEX_NONE && Flat >= 30 && Flat <= 60
			&& W.StageX == FS47DuskOrb::HomeX && W.StageZ == FS47DuskOrb::HomeZ,
			FString::Printf(TEXT("ctrl_window: the Seat in the control room, the Stage %.0f m out over the low lights' first spot, seen through pane %d of the north glass"), Flat, OnGlass.IsSet() ? FS47WindowWarn::PaneAt(OnGlass.GetValue()) : -1));
		const FDef& H = Def(EAnchor::DeskHide);
		const FDef& N = Def(EAnchor::RecordsNook);
		Check(H.SeatX == 2.05 && H.SeatZ == 2.19 && N.SeatX == -1.27 && N.SeatZ == 9.25 && H.bSeatIndoors && N.bSeatIndoors && !Y.bSeatIndoors && !Def(EAnchor::RoofWest).bSeatIndoors,
			TEXT("the hides at S47Hide's desk and nook; the yard and the roof out of doors"));
	}
	// marks
	{
		const FAnchor Fb = Resolve(EAnchor::CtrlWindow, TArrayView<const FS47DirectorMark>());
		TArray<FS47DirectorMark> Marks;
		FS47DirectorMark Stage; Stage.Kind = TEXT("place"); Stage.Note = TEXT("saro:ctrl_window stage"); Stage.Area = TEXT("saro");
		Stage.Look.bSet = true; Stage.Look.Up = 7;
		{ double Rx = 0, Rz = 0; S47OpenLand::RoadOf(TEXT("saro"), -10, -40, Rx, Rz); Stage.Look.X = Rx; Stage.Look.Z = Rz; }
		FS47DirectorMark Seat; Seat.Kind = TEXT("view"); Seat.Note = TEXT("saro:ctrl_window"); Seat.Area = TEXT("saro"); Seat.Eye = FVector(1.0, 1.6, -3.0);
		FS47DirectorMark High; High.Kind = TEXT("place"); High.Note = TEXT("saro:ctrl_window_high"); High.Area = TEXT("saro"); High.Eye = FVector(5, 1, 5);
		FS47DirectorMark Other; Other.Kind = TEXT("view"); Other.Note = TEXT("farm:mesa_light"); Other.Cam.bSet = true; Other.Cam.X = 1; Other.Cam.Z = 1;
		Marks.Add(Stage); Marks.Add(Seat); Marks.Add(High); Marks.Add(Other);
		const FAnchor Mk = Resolve(EAnchor::CtrlWindow, Marks);
		const FAnchor Hg = Resolve(EAnchor::CtrlGlassHigh, Marks);
		Check(!Fb.bFromMarks && Fb.StageX == FS47DuskOrb::HomeX && Mk.bFromMarks && FMath::IsNearlyEqual(Mk.StageX, -10., 1e-6) && FMath::IsNearlyEqual(Mk.StageZ, -40., 1e-6) && Mk.StageUp == 7
			&& Mk.SeatX == 1.0 && Mk.SeatZ == -3.0 && Mk.SeatM == MarkSeatInM && !Hg.bFromMarks,
			TEXT("marks with the id as their note place the Stage (road-local to the scene) and the Seat (the eye at SARO); a longer id or another anchor's are not its own"));
		Check(OnSeat(Fb, -0.9, -3.55) && OnSeat(Fb, 3.5, 0) && !OnSeat(Fb, 9, 0), TEXT("on the Seat by its radius"));
	}
	// the week rule
	{
		const FDef& Y = Def(EAnchor::YardLampEdge);
		const FDef& W = Def(EAnchor::CtrlWindow);
		Check(!OpenOn(Y, 7, 23) && !OpenOn(Y, 8, 21.9) && OpenOn(Y, 8, 22) && OpenOn(Y, 8, 1.5) && !OpenOn(Y, 8, 9) && OpenOn(W, 1, 20.5) && OpenOn(W, 1, 0.7)
			&& !OpenOn(Def(EAnchor::HallServiceDoor), 14, 23) && OpenOn(Def(EAnchor::HallServiceDoor), 15, 23),
			TEXT("the lamp edge from night 8 and 22:00 to dawn; the window from night 1, any hour; the doorway from week 3"));
	}
	// cap and rest
	{
		Check(FreeOn(5, 0, 2) && !FreeOn(5, 5, 2) && !FreeOn(7, 5, 2) && FreeOn(8, 5, 2) && !FreeOn(8, 5, 3) && FreeOn(9, 5, 3), TEXT("once a night, then its rest"));
		const S47SaroAnchorsLocal::FUse Was = S47SaroAnchorsLocal::Uses();
		Use(EAnchor::CtrlWindow, 4711, 9);
		const bool bCap = !Free(EAnchor::CtrlWindow, 4711, 9) && Free(EAnchor::YardLampEdge, 4711, 9) && Free(EAnchor::CtrlWindow, 4712, 9) && Free(EAnchor::CtrlWindow, 4711, 12)
			&& S47FarmAnchors::Free(S47FarmAnchors::EAnchor::MesaLight, 4711, 9);
		S47SaroAnchorsLocal::Uses() = Was;
		Check(bCap, TEXT("each anchor its own cap, for its own game; the farm's caps untouched"));
		// ANCHOR-SARO-MORE-20261203: a fixed beat takes the anchor for its night only
		S47SaroAnchorsLocal::Uses() = S47SaroAnchorsLocal::FUse();
		S47SaroAnchorsLocal::UseTonight(EAnchor::CtrlWindow, 4711, 4);
		const bool bTonight = !Free(EAnchor::CtrlWindow, 4711, 4) && Free(EAnchor::CtrlWindow, 4711, 5) && Free(EAnchor::CtrlWindow, 4711, 6) && !Save().IsValid();
		S47SaroAnchorsLocal::Uses() = Was;
		Check(bTonight, TEXT("a fixed beat (the array's moves) takes ctrl_window for its own night only: no rest after it, nothing saved"));
	}
	// N-19: the grounds' shift
	{
		using namespace S47SaroAnchorsLocal;
		const FVector Eye(0, 1.7, 0), Fwd(0, 0, -1);
		const FVector Far(100, 20, -80); // ~51 deg off the view
		const FVector Sh = GroundsShift(Eye, Fwd, Far, GroundsTurnDeg);
		const FVector V0 = Far - Eye, V1 = Far + Sh - Eye;
		const double Off0 = FMath::RadiansToDegrees(FMath::Acos(FVector::DotProduct(V0.GetSafeNormal(), Fwd)));
		const double Off1 = FMath::RadiansToDegrees(FMath::Acos(FVector::DotProduct(V1.GetSafeNormal(), Fwd)));
		const FVector Near(5, 20, -80); // already 3.6 deg off: turned the whole way
		const FVector Sn = GroundsShift(Eye, Fwd, Near, GroundsTurnDeg);
		const FVector Dead(0, 1.7, -80); // straight ahead at the eye's height: 0 degrees off
		Check(FMath::IsNearlyEqual(Off0 - Off1, GroundsTurnDeg, .5) && FMath::IsNearlyEqual(V0.Size(), V1.Size(), .5) && !Sn.IsNearlyZero()
			&& GroundsShift(Eye, Fwd, Dead, GroundsTurnDeg).IsNearlyZero() && GroundsShift(Eye, Fwd, Far, GroundsTurnDeg).Y + Far.Y >= 3. && GroundsRangeM == 150,
			TEXT("saro:grounds turns the lights toward the view by 40 degrees at most, at the same distance; already in view: not moved; range 150 m"));
		{
			// N-56: the truck's light over the grounds obeys the yard anchor's gate and rest; the flight variant and the switch as before
			const S47SaroAnchorsLocal::FUse WasN56 = S47SaroAnchorsLocal::Uses();
			S47SaroAnchorsLocal::Uses() = S47SaroAnchorsLocal::FUse();
			const bool bFreeBefore = Free(EAnchor::YardLampEdge, 8801, 8);
			Use(EAnchor::YardLampEdge, 8801, 8);
			const bool bRests = !Free(EAnchor::YardLampEdge, 8801, 9) && !Free(EAnchor::YardLampEdge, 8801, 10) && Free(EAnchor::YardLampEdge, 8801, 11);
			S47SaroAnchorsLocal::Uses() = WasN56;
			Check(bFreeBefore && bRests && !GroundsMay(true, true, true, false) && GroundsMay(true, true, true, true) && !GroundsMay(true, true, false, true)
				&& GroundsMay(true, false, false, false) && !GroundsMay(false, true, true, true),
				TEXT("N-56: a grounds hold at the truck uses the yard anchor, which rests the next two nights; the truck's light needs the gate open and the anchor free; the flight variant is not gated"));
		}
		FHold G; G.bFlight = true; G.bEngaged = true; G.Kind = EAnchor::YardLampEdge; G.bGrounds = true;
		FHold Y; Y.bEngaged = true; Y.Kind = EAnchor::YardLampEdge;
		Check(Weight(G, 5.) == 1 && Weight(Y, 5.) == 0 && FString(IdOf(G)) == TEXT("saro:grounds") && FString(IdOf(Y)) == TEXT("saro:yard_lamp_edge"),
			TEXT("the grounds hold draws its shift like the window's; the truck's spot as before; each its own gaze id"));
	}
	// the wait
	{
		FWait Missed; Missed.Begin();
		bool bEarly = false, bLate = false;
		for (double T = 0; T < 20 - .2; T += .1) bEarly |= Missed.Step(.1, 0, 20, ShowS);
		for (int32 K = 0; K < 4; ++K) bLate |= Missed.Step(.1, 0, 20, ShowS);
		FWait Seen; Seen.Begin();
		bool bOut = false; double OutAt = -1;
		for (double T = 0; T < 12 && !bOut; T += .1) { bOut = Seen.Step(.1, T >= 2. ? S47Gaze::SeenSecs : 0., 20, ShowS); if (bOut) OutAt = T; }
		Check(!bEarly && bLate && bOut && OutAt > 2. + ShowS - .3 && OutAt < 2. + ShowS + .3 && Seen.Shown >= 0 && Missed.Shown < 0,
			TEXT("unseen it waits 20 s, then plays on; seen, it hangs ShowS more, then plays on"));
		// the hold keeps the first light where it was put: the shift puts it on the Stage at the held age, whatever the visit's seed
		bool bOnStage = true;
		for (const int32 Sd : { 0, 7, 4242 })
		{
			const FVector Anchor0(-3.25, 2.2, -47), Stage(-3.25, 5, -47);
			const double HoldAge = FMath::Max(1.0, HoldFromS);
			const FVector Moved = Anchor0 + (Stage - FS47DuskOrb::Position(Anchor0, HoldAge, 0, Sd));
			bOnStage &= FVector::Dist(FS47DuskOrb::Position(Moved, HoldAge, 0, Sd), Stage) < 1e-6;
		}
		Check(bOnStage && FS47DuskOrb::Visibility(HoldFromS) >= 1. && HiddenDeg > S47Gaze::GlanceDeg,
			TEXT("held, the first light hangs on the Stage, faded in; moved only while out of the picture"));
		// a home visit's first light on its first leg is a few metres under the Stage: the lift stays small (never a relocation)
		bool bSmall = true;
		const FDef& W = Def(EAnchor::CtrlWindow);
		for (int32 Sd = 0; Sd < 10; ++Sd)
		{
			const FVector Home(FS47DuskOrb::HomeX, FS47DuskOrb::HomeUp, FS47DuskOrb::HomeZ), Stage(W.StageX, W.StageUp, W.StageZ);
			bSmall &= (Stage - FS47DuskOrb::Position(Home, HoldFromS, 0, Sd)).Size() <= ShiftMaxM;
		}
		Check(bSmall, TEXT("ctrl_window: from the station's own first spot the first light is lifted at most ShiftMaxM to the Stage"));
		// held and played on, the flight goes on from where it was held (no jump)
		{
			const S47SaroAnchorsLocal::FHold Was = S47SaroAnchorsLocal::Hold();
			S47SaroAnchorsLocal::FHold& Hd = S47SaroAnchorsLocal::Hold();
			Hd = S47SaroAnchorsLocal::FHold(); Hd.Incident = 99001; Hd.Kind = EAnchor::CtrlWindow; Hd.bFlight = true; Hd.bEngaged = true; Hd.H = 4; Hd.Shift = FVector(0, 2.8, 0);
			const double HeldAt = FlightAge(99001, 9), Other = FlightAge(99002, 9);
			Hd.HeldS = 9 - 4; Hd.bEngaged = false; Hd.bDone = true; Hd.ReleaseAge = 9;
			const double After = FlightAge(99001, 9), Later = FlightAge(99001, 12);
			const FVector A0 = OrbDrawn(99001, FVector::ZeroVector, 9, 0, 3), A1 = OrbDrawn(99001, FVector::ZeroVector, 9 + ReturnS + .01, 0, 3);
			const bool bBack = FVector::Dist(A1, FS47DuskOrb::Position(FVector::ZeroVector, 9 + ReturnS + .01 - 5, 0, 3)) < 1e-9 && FVector::Dist(A0, FS47DuskOrb::Position(FVector::ZeroVector, 4, 0, 3)) > 2;
			Hd = Was;
			Check(HeldAt == 4 && Other == 9 && After == 4 && Later == 7 && bBack,
				TEXT("held, only the flight waits (its own incident); played on, it goes on from there and the lift fades out over ReturnS"));
		}
	}
	// the save
	{
		const S47SaroAnchorsLocal::FUse Was = S47SaroAnchorsLocal::Uses();
		S47SaroAnchorsLocal::Uses() = S47SaroAnchorsLocal::FUse();
		const bool bEmpty = !Save().IsValid();
		Use(EAnchor::YardLampEdge, 777, 19);
		const S47J::FObj O = S47J::Read(S47J::Write(Save()));
		Load(nullptr);
		const bool bCleared = Free(EAnchor::YardLampEdge, 777, 19);
		Load(O);
		const bool bBack = !Free(EAnchor::YardLampEdge, 777, 19) && Free(EAnchor::CtrlWindow, 777, 19);
		S47SaroAnchorsLocal::Uses() = Was;
		Check(bEmpty && bCleared && bBack, TEXT("the nights used are saved and read back (a Continue gives no anchor twice a night); none used, nothing saved"));
	}
	// ANCHOR-SARO-MORE-20261203: the array's moves and the door
	{
		const FDef& W = Def(EAnchor::CtrlWindow);
		Check(DishHolds(true, false, 0, W.WaitS) && DishHolds(true, false, W.WaitS - .1, W.WaitS) && !DishHolds(true, false, W.WaitS, W.WaitS)
			&& !DishHolds(true, true, 0, W.WaitS) && !DishHolds(false, false, 0, W.WaitS) && W.WaitS <= 20 && DishWatchS > 0,
			TEXT("a move of the array waits only on the Seat with the dishes out of view, and never past 20 s"));
		Check(!HoldDishAct(nullptr, EDishAct::FirstTurn) && FString(DishActName(EDishAct::FirstTurn)) == TEXT("array turn") && FString(DishActName(EDishAct::Drives0214)) == TEXT("drives"),
			TEXT("no game, no hold; the gaze lines' kinds"));
		const FDef& H = Def(EAnchor::HallServiceDoor);
		Check(FVector(H.StageX, H.StageUp, H.StageZ).Equals(FVector(9, 1, 0)) && H.bSeatIndoors && H.FromNight == 15 && H.WaitS <= 20,
			TEXT("hall_service_door: the Stage at S47SmallHints' service door, the Seat in the corridor, from week 3, waits at most 20 s"));
	}
	{
		IConsoleVariable* Cv = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.anchor.Saro"));
		Check(Cv && FCString::Atoi(*Cv->GetDefaultValue()) == 1, TEXT("s47.anchor.Saro is there, 1 by default"));
	}
	return bOk;
}
