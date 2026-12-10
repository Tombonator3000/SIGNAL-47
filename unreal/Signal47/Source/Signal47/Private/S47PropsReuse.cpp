#include "S47PropsReuse.h"

#include "S47Audio.h"
#include "S47CalicheAccess.h"
#include "S47EventPlaces.h"
#include "S47Freeform.h"
#include "S47HeldView.h"
#include "S47Legs.h"
#include "S47Main.h"
#include "S47Obj.h"
#include "S47PropCatalogue.h"
#include "S47Props.h"
#include "S47RoadTerrain.h"
#include "S47Room6.h"
#include "S47SaroNight.h"
#include "S47SaroPower.h"
#include "S47StationDressing.h"
#include "S47Substation.h"
#include "S47SubstationDetail.h"
#include "S47Three.h"
#include "S47TownRemodelPlan.h"
#include "S47TownSites.h"
#include "S47Visitors.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/StaticMesh.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Math/RandomStream.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "TimerManager.h"
#include "UObject/UObjectGlobals.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47PropsReuse, Log, All);

// PROPS-REUSE-20261113: see S47PropsReuse.h. Unreal only: the web version has none of it.
namespace S47PropsReuseLocal
{
	TAutoConsoleVariable<int32> CVarPreload(TEXT("s47.fix.PropsReusePreload"), 1, TEXT("PLAY-1127-D: 1 = the props-reuse models are loaded asynchronously when the session begins; 0 = old (loaded where first placed)."), ECVF_Default);
	TAutoConsoleVariable<int32> CVarPropsReuse(TEXT("s47.look.PropsReuse"), 1,
		TEXT("PROPS-REUSE-20261113: 1 (default) the game's good small models set down where somebody lives or works (the Gear lantern, cup and ")
		TEXT("cigarette pack, the free office mug, pack and ashtray, the Mesa Diner's mug): the trailer court's coolers, steps and chairs, Caliche's ")
		TEXT("porches, Reyes's table in room 6, the records room's work table, the substation's control front; lanterns lit in the evening at the ")
		TEXT("court, all night on the radio woman's porch, and in the records room when SARO's power goes. Nothing collides. 0: none of it. Read live."),
		ECVF_Default);

	enum class EPlace : uint8 { Trailers, Porch, Room6, Records, Substation, Count };
	enum class EKind : uint8 { Lantern, Cup, DinerCup, Pack, Ashtray, Ends, Count };
	// a lantern's light: never; from From to To o'clock (19 to 31 runs over midnight) unless something big came there tonight (the
	// court's lamps' rule, S47TownSites StepLamps); the same hours, left on for one who is out; while SARO's power is out
	enum class ELit : uint8 { Never, Evening, AllNight, PowerCut };
	constexpr uint8 RowWaits = 0, RowStands = 1, RowLeftOut = 2, RowSkipped = 3; // a row's state

	// One piece. A and B by place:
	//   Trailers    U out from the home's axis (+: its doors' side), V along it from the lane end: S47TownSites.cpp's lived table's terms;
	//               Up over the walker's floor (0 the ground, .43 a cooler's lid, .5 a door step), Tol how far the surface may be off.
	//   Porch       out from the front wall, along it (world z) from the door's middle (S47CalicheAccess::DoorAt); on the plinth.
	//   Room6       Room6.ts's room x and z; Up the authored height (.81 the table top, .844 the tin dish, 0 the floor).
	//   Records     three's world x and z (S47RecordsRoom's own); Up the authored height (.771 the work table).
	//   Substation  the kit's Blender x and y (FS47Substation::Site); Up over the walker's floor and Tol, as Trailers.
	struct FRow
	{
		EPlace Place;
		int32 Lot;            // Trailers: the lot (S47TownSites::TrailerCourt)
		const TCHAR* Home;    // Porch: the room (S47CalicheAccess); otherwise nullptr
		EKind Kind;
		double A, B, Up, Tol;
		double Yaw;           // its own turn on the place's, degrees (a seeded few more are added)
		int32 Group;          // > 0: the rows of a group are one piece in other spots; the first that fits stands
		ELit Lit; double From, To;
		const TCHAR* What;
	};
	const FRow Rows[] = {
		// ---- the trailer court (TRAILERS-LIVED: the coolers by the lawn chairs at lot 0 (U 5.3, V 8.3), 3 (5.2, 8.0) and 6 (5.2, 8.1), the
		// lid .64 by .42 at .43; the door steps .8 by 1.0, .5 high, at U 2.15 to 2.95 and V 3.2 to 4.2 and 12.2 to 13.2)
		{ EPlace::Trailers, 0, nullptr, EKind::Cup, 5.42, 8.26, .43, .09, 30, 0, ELit::Never, 0, 0, TEXT("lot 0, a cup on the cooler between the lawn chairs") },
		{ EPlace::Trailers, 0, nullptr, EKind::Ashtray, 5.19, 8.34, .43, .09, 0, 0, ELit::Never, 0, 0, TEXT("lot 0, an ashtray on the cooler") },
		{ EPlace::Trailers, 0, nullptr, EKind::Lantern, 4.45, 8.30, 0, .12, 0, 0, ELit::Evening, 19.2, 23.6, TEXT("lot 0, a lantern on the ground by the chairs") },
		{ EPlace::Trailers, 1, nullptr, EKind::Cup, 2.78, 4.00, .5, .10, -25, 0, ELit::Never, 0, 0, TEXT("lot 1, a cup left on the door step") },
		{ EPlace::Trailers, 2, nullptr, EKind::Lantern, 2.78, 3.45, .5, .10, 10, 0, ELit::Never, 0, 0, TEXT("lot 2, a lantern on the door step, out") },
		{ EPlace::Trailers, 3, nullptr, EKind::Pack, 5.10, 7.95, .43, .09, 60, 0, ELit::Never, 0, 0, TEXT("lot 3, a pack on the cooler") },
		{ EPlace::Trailers, 3, nullptr, EKind::Cup, 5.31, 8.06, .43, .09, -40, 0, ELit::Never, 0, 0, TEXT("lot 3, a cup on the cooler") },
		{ EPlace::Trailers, 3, nullptr, EKind::Lantern, 4.40, 8.60, 0, .12, 0, 0, ELit::Evening, 19.8, 24.8, TEXT("lot 3, a lantern on the ground by the chair") },
		{ EPlace::Trailers, 4, nullptr, EKind::Ashtray, 5.10, 8.50, 0, .12, 0, 0, ELit::Never, 0, 0, TEXT("lot 4, an ashtray on the ground between the chairs") },
		{ EPlace::Trailers, 5, nullptr, EKind::Ashtray, 2.75, 12.95, .5, .10, 0, 0, ELit::Never, 0, 0, TEXT("lot 5, an ashtray on the back door's step") },
		{ EPlace::Trailers, 5, nullptr, EKind::Pack, 2.62, 12.45, .5, .10, 75, 0, ELit::Never, 0, 0, TEXT("lot 5, a pack on the back door's step") },
		{ EPlace::Trailers, 6, nullptr, EKind::Ashtray, 5.10, 8.05, .43, .09, 0, 0, ELit::Never, 0, 0, TEXT("lot 6, an ashtray on the cooler") },
		{ EPlace::Trailers, 6, nullptr, EKind::Pack, 5.32, 8.18, .43, .09, 20, 0, ELit::Never, 0, 0, TEXT("lot 6, a pack on the cooler") },
		{ EPlace::Trailers, 6, nullptr, EKind::Cup, 6.15, 7.55, 0, .12, 110, 0, ELit::Never, 0, 0, TEXT("lot 6, a cup on the ground by a chair") },
		// ---- Caliche's porches (S47CalicheAccess: the apron is the door's floor 1.4 m out and the door's width and .35 either side of it,
		// .825 from the middle for these doors; the plinth's top 1.5 cm under it). Beside the doorway (.475 from the middle), never in it.
		{ EPlace::Porch, -1, TEXT("H01"), EKind::Ashtray, .32, .58, 0, 0, 0, 0, ELit::Never, 0, 0, TEXT("H01's porch, an ashtray by the door") },
		{ EPlace::Porch, -1, TEXT("H01"), EKind::Pack, .30, .73, 0, 0, 20, 0, ELit::Never, 0, 0, TEXT("H01's porch, a pack beside it") },
		{ EPlace::Porch, -1, TEXT("H02"), EKind::Cup, .30, -.60, 0, 0, 40, 0, ELit::Never, 0, 0, TEXT("H02's porch, a cup by the door") },
		{ EPlace::Porch, -1, TEXT("H03"), EKind::Lantern, .28, .63, 0, 0, 0, 0, ELit::Never, 0, 0, TEXT("H03's porch, a lantern by the door, out") },
		{ EPlace::Porch, -1, TEXT("H04"), EKind::Cup, .30, .60, 0, 0, -30, 0, ELit::Never, 0, 0, TEXT("H04's porch, a cup by the door") },
		{ EPlace::Porch, -1, TEXT("H04"), EKind::Pack, .42, .70, 0, 0, 70, 0, ELit::Never, 0, 0, TEXT("H04's porch, a pack beside it") },
		{ EPlace::Porch, -1, TEXT("H05"), EKind::DinerCup, .30, -.62, 0, 0, 15, 0, ELit::Never, 0, 0, TEXT("the waitress's porch (H05), a Mesa Diner mug she brought home") },
		{ EPlace::Porch, -1, TEXT("H05"), EKind::Ashtray, .34, .60, 0, 0, 0, 0, ELit::Never, 0, 0, TEXT("the waitress's porch (H05), an ashtray") },
		{ EPlace::Porch, -1, TEXT("H06"), EKind::Cup, .30, .62, 0, 0, 10, 0, ELit::Never, 0, 0, TEXT("Earl's porch (H06), a cup by the door") },
		{ EPlace::Porch, -1, TEXT("H06"), EKind::Lantern, .28, -.64, 0, 0, 0, 0, ELit::Never, 0, 0, TEXT("Earl's porch (H06), a lantern, out") },
		// (CALICHE-HOMELIFE: her porch light is on all night while she is out on her bench; she comes home at ten to five)
		{ EPlace::Porch, -1, TEXT("H07"), EKind::Lantern, .28, .63, 0, 0, 0, 0, ELit::AllNight, 19.5, 28.83, TEXT("the radio woman's porch (H07), a lantern left lit for her") },
		{ EPlace::Porch, -1, TEXT("H07"), EKind::Cup, .44, .72, 0, 0, -20, 0, ELit::Never, 0, 0, TEXT("the radio woman's porch (H07), a cup") },
		// ---- room 6 (Room6.ts; ROOM6-FREEFORM: the table top .81 from x .025 to 1.375 and z .975 to 1.925, Reyes's thermos at .33 1.13,
		// the tin dish at .59 1.59, the shoebox .735 to 1.125 by 1.595 to 1.845, the lamp at 1.18 1.15; the bed to z -.38, the table from z .975)
		{ EPlace::Room6, -1, nullptr, EKind::Cup, .45, 1.36, .81, 0, 35, 0, ELit::Never, 0, 0, TEXT("room 6, Reyes's cup by his thermos") },
		{ EPlace::Room6, -1, nullptr, EKind::Pack, .62, 1.80, .81, 0, -15, 0, ELit::Never, 0, 0, TEXT("room 6, Reyes's pack on the table") },
		{ EPlace::Room6, -1, nullptr, EKind::Ends, .59, 1.59, .844, 0, 0, 0, ELit::Never, 0, 0, TEXT("room 6, two ends in the tin dish") },
		{ EPlace::Room6, -1, nullptr, EKind::Lantern, 1.95, .05, 0, 0, 0, 0, ELit::Never, 0, 0, TEXT("room 6, Reyes's lantern on the floor, its battery dead") },
		// ---- the records room (S47RecordsRoom: the work table -4.53 to -2.77 by 8.15 to 9.03, its top .771; the banker lamp at -3.07 8.35,
		// the typewriter at -4.12 8.72, the papers at -3.62 8.47, the folders at -3.40 8.83, the ashtray at -3.33 8.50)
		{ EPlace::Records, -1, nullptr, EKind::Cup, -2.93, 8.80, .771, 0, 20, 0, ELit::Never, 0, 0, TEXT("the records room, a cup on the work table") },
		{ EPlace::Records, -1, nullptr, EKind::Pack, -3.16, 8.66, .771, 0, 100, 0, ELit::Never, 0, 0, TEXT("the records room, a pack by the ashtray") },
		{ EPlace::Records, -1, nullptr, EKind::Lantern, -4.40, 8.30, .771, 0, 0, 0, ELit::PowerCut, 0, 0, TEXT("the records room, a plug-in emergency lantern: lit while the power is out") },
		// ---- the substation's control front (Config/Props/substation.json: the cabinet at Blender x 4.25 to 5.75, y -8.94 to -8.04; the
		// pad's floor x 4.1 to 5.9, y -9.25 to -7.75; the ramp x 3.2 to 6.8, y -14 to -9.25; the fence from y -7.2; the journal at 4.83)
		{ EPlace::Substation, -1, nullptr, EKind::Lantern, 6.35, -9.60, 0, .10, 0, 0, ELit::Never, 0, 0, TEXT("the substation, a lineman's lantern on the ramp by the cabinet") },
		{ EPlace::Substation, -1, nullptr, EKind::Cup, 5.10, -8.49, 1.5, .70, 25, 1, ELit::Never, 0, 0, TEXT("the substation, a cup on the cabinet's top") },
		{ EPlace::Substation, -1, nullptr, EKind::Cup, 6.10, -9.82, 0, .10, 25, 1, ELit::Never, 0, 0, TEXT("the substation, a cup on the ramp by the lantern") },
		{ EPlace::Substation, -1, nullptr, EKind::Pack, 4.85, -8.55, 1.5, .70, -10, 2, ELit::Never, 0, 0, TEXT("the substation, a pack on the cabinet's top") },
		{ EPlace::Substation, -1, nullptr, EKind::Pack, 6.58, -9.86, 0, .10, -10, 2, ELit::Never, 0, 0, TEXT("the substation, a pack on the ramp") },
	};
	constexpr int32 RowCount = UE_ARRAY_COUNT(Rows);

	// ---- the models (load-if-present; Gear's first while s47.gear.Models is on, as the held gear has them) ----
	const TCHAR* const GearRoot = TEXT("/Game/Gear20261122/");
	const TCHAR* const LanternChain[] = { TEXT("/Game/Gear20261122/Lantern/SM_Lantern"), TEXT("/Game/Rocket/MineCave/AbandonedVillage/SM_Lantern") };
	const TCHAR* const CupChain[] = { TEXT("/Game/Gear20261122/Cup/SM_Cup"), TEXT("/Game/Free/Office/retro_office_props/StaticMeshes/retro_office_props_Cup") };
	const TCHAR* const PackChain[] = { TEXT("/Game/Gear20261122/Cigarette/SM_Cigarette_Pack"), TEXT("/Game/Free/Office/office_assets_radio/StaticMeshes/office_assets_radio_CigarettePack_Brown_31") };
	const TCHAR* const TrayChain[] = { TEXT("/Game/Free/Office/office_assets_radio/StaticMeshes/office_assets_radio_Ashtray_27") };
	const TCHAR* const AshChain[] = { TEXT("/Game/Free/Office/office_assets_radio/StaticMeshes/office_assets_radio_Ashtray_Ash_30") };
	const TCHAR* const BentChain[] = { TEXT("/Game/Free/Office/office_assets_radio/StaticMeshes/office_assets_radio_Cigarette_Stub_Bent_28") };
	const TCHAR* const StraightChain[] = { TEXT("/Game/Free/Office/office_assets_radio/StaticMeshes/office_assets_radio_Cigarette_Stub_Straight_29") };
	const TCHAR* const DinerCupPath = TEXT("world.diner.objs.cup");
	// what each kind may measure along its longest side, centimetres (a unit mistake in an import is not set down)
	const double SaneCm[int32(EKind::Count)][2] = { { 15, 60 }, { 6, 20 }, { 6, 25 }, { 4, 15 }, { 6, 30 }, { 1, 12 } };

	struct FPiece { TWeakObjectPtr<UStaticMeshComponent> Comp; int32 Row = -1; };
	struct FLamp
	{
		int32 Row = -1; FVector2D At = FVector2D::ZeroVector; FString Dark; // the event place whose big night keeps it dark
		TWeakObjectPtr<UPointLightComponent> Light; TWeakObjectPtr<UMaterialInstanceDynamic> Globe, Bulb;
		int8 Shown = -1;
	};
	struct FState
	{
		TWeakObjectPtr<US47Main> Main;
		TWeakObjectPtr<AS47Web> Scene;
		TWeakObjectPtr<UWorld> TimerWorld;
		FTimerHandle Timer;
		TArray<FPiece> Pieces;
		TArray<FLamp> Lamps;
		uint8 Done[RowCount] = {};
		uint8 Tries[RowCount] = {};
		int32 Pending = RowCount, Ticks = 0, RecordsLook = 0;
		double RecordsTop = 0;
		bool bActive = false, bShown = true, bRecords = false, bSaid = false;
		TSharedPtr<FStreamableHandle> Preload; // PLAY-1127-D: the async load of the models, released in Stop
	};
	FState State;

	FVector2D Turn(double X, double Z, double YawDeg)
	{
		// (S47TownSites' own: clockwise seen from above, x east and z south)
		const double A = FMath::DegreesToRadians(YawDeg), C = FMath::Cos(A), S = FMath::Sin(A);
		return FVector2D(X * C - Z * S, X * S + Z * C);
	}
	bool Outdoors(EPlace P) { return P == EPlace::Trailers || P == EPlace::Porch || P == EPlace::Substation; }
	const TCHAR* PlaceName(EPlace P)
	{
		switch (P)
		{
		case EPlace::Trailers: return TEXT("trailer court");
		case EPlace::Porch: return TEXT("Caliche porches");
		case EPlace::Room6: return TEXT("room 6");
		case EPlace::Records: return TEXT("records room");
		case EPlace::Substation: return TEXT("substation");
		default: return TEXT("?");
		}
	}

	// ---- the floors ----
	// The walker's own floor there, asked in AS47Walker::FloorAt's order (the substation's shoulder, the props' floors, then the area's:
	// Caliche's rooms and porches, the open land, the area's height); NaN where none of them has one.
	double WalkerFloor(US47Main* M, double X, double Z, double RefY)
	{
		double Y = 0;
		if (S47SubstationDetail::FloorAt(X, Z, Y)) return Y;
		Y = AS47Props::FloorAt(X, Z, RefY);
		if (FMath::IsFinite(Y)) return Y;
		Y = S47CalicheAccess::FloorAt(X, Z, RefY);
		if (FMath::IsFinite(Y)) return Y;
		if (M && M->Player)
		{
			if (M->Player->LandFloor) { Y = M->Player->LandFloor(X, Z); if (FMath::IsFinite(Y)) return Y; }
			if (M->Player->Floor) { Y = M->Player->Floor(X, Z); if (FMath::IsFinite(Y)) return Y; }
		}
		return std::numeric_limits<double>::quiet_NaN();
	}
	// The first surface straight down from FromY to ToY (three metres) that blocks the sight (the walls, the boxes, the pad, the land);
	// NaN: none.
	double Down(UWorld* World, const AActor* Ignore, double X, double Z, double FromY, double ToY)
	{
		if (!World) return std::numeric_limits<double>::quiet_NaN();
		FHitResult Hit;
		FCollisionQueryParams Q(SCENE_QUERY_STAT(S47PropsReuseDown), true, Ignore);
		if (!World->LineTraceSingleByChannel(Hit, S47Three::ToUE(X, FromY, Z), S47Three::ToUE(X, ToY, Z), ECC_Visibility, Q)) return std::numeric_limits<double>::quiet_NaN();
		return Hit.ImpactPoint.Z / 100.0;
	}

	// ---- where a row is ----
	struct FSpot
	{
		FVector2D At = FVector2D::ZeroVector;   // three's world x, z
		double Base = 0;                        // the place's own turn (Unreal yaw, degrees)
		double Up = 0;                          // Room6, Records: the authored height (world)
		double Door = 0;                        // Porch: the door's floor (world)
		double Land = std::numeric_limits<double>::quiet_NaN(); // Trailers: the land's shape there, where the walker has no floor of its own
		double RefY = std::numeric_limits<double>::quiet_NaN();
	};
	bool Frame(US47Main* M, const FRow& R, FSpot& Out)
	{
		switch (R.Place)
		{
		case EPlace::Trailers:
		{
			const S47TownSites::FSite* Site = S47TownSites::Find(TEXT("trailers"));
			const S47TownSites::FTrailerCourt& Court = S47TownSites::TrailerCourt();
			if (!Site || !Court.Lots.IsValidIndex(R.Lot)) return false;
			const S47TownSites::FTrailerLot& L = Court.Lots[R.Lot];
			const double Dir = L.bSouth ? -1. : 1.;
			// (as the lived table's pieces: the lot's middle, U and V turned with the home, then the site turned on the road)
			const FVector2D Local = FVector2D(L.X, L.Z) + Turn(Dir * R.A, Dir * (L.L * .5 - R.B), L.Yaw);
			const FVector2D OnRoad = S47TownSites::ToRoad(*Site, Local.X, Local.Y);
			const FVector Road = S47Legs::ORIGINS(TEXT("road"));
			Out.At = FVector2D(Road.X + OnRoad.X, Road.Z + OnRoad.Y);
			Out.Base = Site->Yaw + L.Yaw + (L.bSouth ? 180. : 0.);
			Out.Land = Road.Y + S47RoadTerrain::SurfaceY(OnRoad.X, OnRoad.Y);
			return true;
		}
		case EPlace::Porch:
		{
			FVector Mid, Normal;
			if (!R.Home || !S47CalicheAccess::DoorAt(R.Home, Mid, Normal)) return false;
			Out.At = FVector2D(Mid.X + Normal.X * R.A, Mid.Z + R.B);
			Out.Base = Normal.X > 0 ? 0. : 180.;
			Out.Door = Mid.Y;
			return FMath::IsFinite(Mid.Y);
		}
		case EPlace::Room6:
		{
			// in the table's own terms, as Reyes's thermos is (S47PredecessorRoom6): whatever the room is turned to, it stands on the top
			const FS47Obj Table = M && M->Room6 ? M->Room6->Proxy(TEXT("table")) : FS47Obj();
			if (!Table) return false;
			const FS47Obj Holder = Table.Parent();
			const FVector P = Table.Position() + FVector(R.A - .7, R.Up - .775, R.B - 1.45);
			const FVector W0 = Holder ? Holder.LocalToWorld(P) : P, W1 = Holder ? Holder.LocalToWorld(P + FVector(1, 0, 0)) : P + FVector(1, 0, 0);
			if (!FMath::IsFinite(W0.X) || !FMath::IsFinite(W0.Y) || !FMath::IsFinite(W0.Z)) return false;
			Out.At = FVector2D(W0.X, W0.Z);
			Out.Up = W0.Y;
			Out.Base = FMath::RadiansToDegrees(FMath::Atan2(W1.Z - W0.Z, W1.X - W0.X));
			return true;
		}
		case EPlace::Records:
			Out.At = FVector2D(R.A, R.B); Out.Up = R.Up; Out.Base = 0;
			return true;
		case EPlace::Substation:
		{
			const FVector S = FS47Substation::Site(FVector(R.A, R.B, 0));
			Out.At = FVector2D(S.X, S.Z);
			Out.RefY = S.Y;
			Out.Base = -90.; // the kit's -y (toward the one reading the journal) is three's -z
			return true;
		}
		default:
			return false;
		}
	}

	// ---- the models ----
	UStaticMesh* FirstOf(const TCHAR* const* Chain, int32 N, double MinCm, double MaxCm)
	{
		for (int32 K = 0; K < N; ++K)
		{
			if (!S47HeldView::ModelsOn() && FCString::Strncmp(Chain[K], GearRoot, FCString::Strlen(GearRoot)) == 0) continue;
			UStaticMesh* Mesh = S47HeldView::SoftMesh(Chain[K]);
			if (!Mesh) continue;
			const double Longest = Mesh->GetBoundingBox().GetSize().GetMax();
			if (Longest >= MinCm && Longest <= MaxCm) return Mesh;
			UE_LOG(LogS47PropsReuse, Warning, TEXT("S47: props reuse: %s is %.1f cm long, not %.0f to %.0f: not set down"), Chain[K], Longest, MinCm, MaxCm);
		}
		return nullptr;
	}
	UStaticMesh* FirstOf(const TCHAR* const* Chain, int32 N, EKind Kind)
	{
		const double* Lim = SaneCm[FMath::Clamp(int32(Kind), 0, int32(EKind::Count) - 1)];
		return FirstOf(Chain, N, Lim[0], Lim[1]);
	}
	bool IsGear(const UStaticMesh* Mesh) { return Mesh && Mesh->GetPathName().StartsWith(GearRoot); }
	// The Mesa Diner's own cream mug (the web diner's, world.diner.objs.cup): its first mesh and that mesh's materials, as they are.
	UStaticMesh* DinerMug(AS47Web* W, TArray<UMaterialInterface*>& Mats)
	{
		Mats.Reset();
		if (!W) return nullptr;
		UStaticMeshComponent* Found = nullptr;
		W->Obj(DinerCupPath).Traverse([W, &Found](FS47Obj O)
		{
			if (Found) return;
			const FS47WebNode* N = W->Node(O.I);
			UStaticMeshComponent* Sm = N ? Cast<UStaticMeshComponent>(N->Comp.Get()) : nullptr;
			if (Sm && Sm->GetStaticMesh()) Found = Sm;
		});
		if (!Found) return nullptr;
		for (int32 K = 0; K < Found->GetNumMaterials(); ++K) Mats.Add(Found->GetMaterial(K));
		UStaticMesh* Mesh = Found->GetStaticMesh();
		const double Longest = Mesh->GetBoundingBox().GetSize().GetMax() * Found->GetComponentScale().GetMax();
		return Longest >= SaneCm[int32(EKind::DinerCup)][0] && Longest <= SaneCm[int32(EKind::DinerCup)][1] && Found->GetComponentScale().Equals(FVector::OneVector, .01) ? Mesh : nullptr;
	}
	// A mesh's bounds turned and scaled as it will stand (Unreal centimetres, about its pivot).
	FBox Turned(const UStaticMesh* Mesh, const FRotator& Rot, double Scale)
	{
		const FBox Bd = Mesh->GetBoundingBox();
		FBox Out(ForceInit);
		for (int32 K = 0; K < 8; ++K) Out += Rot.RotateVector(FVector(K & 1 ? Bd.Max.X : Bd.Min.X, K & 2 ? Bd.Max.Y : Bd.Min.Y, K & 4 ? Bd.Max.Z : Bd.Min.Z) * Scale);
		return Out;
	}
	// One piece: the bottom middle of its turned bounds on the spot (three metres), drawn, never in anybody's way.
	UStaticMeshComponent* Make(AS47Web* W, UStaticMesh* Mesh, const TCHAR* Name, const FVector& Three, const FRotator& Rot, double Scale, const TArray<UMaterialInterface*>* Mats, float CullCm)
	{
		if (!W || !Mesh || !W->GetRootComponent()) return nullptr;
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(W, MakeUniqueObjectName(W, UStaticMeshComponent::StaticClass(), FName(Name)));
		C->SetMobility(EComponentMobility::Movable);
		C->SetupAttachment(W->GetRootComponent());
		C->SetStaticMesh(Mesh);
		if (Mats) for (int32 K = 0; K < Mats->Num(); ++K) if ((*Mats)[K]) C->SetMaterial(K, (*Mats)[K]);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCollisionResponseToAllChannels(ECR_Ignore);
		C->SetGenerateOverlapEvents(false);
		C->SetCanEverAffectNavigation(false);
		C->SetCastShadow(true);
		C->SetCullDistance(CullCm);
		C->RegisterComponent();
		const FBox T = Turned(Mesh, Rot, Scale);
		C->SetWorldLocationAndRotation(S47Three::ToUE(Three) - FVector(T.GetCenter().X, T.GetCenter().Y, T.Min.Z), Rot);
		C->SetWorldScale3D(FVector(Scale));
		return C;
	}

	// ---- standing it on its floor ----
	// Out of doors (the trailer court, the substation): the walker's floor there plus Up, and the surface a trace down finds within Tol of
	// it, every corner of the piece's footprint (seven tenths out) within a hand of the middle's; nothing found under a piece on the ground:
	// the walker's floor itself, if nothing stands at a corner either.
	bool SeatTraced(US47Main* M, UWorld* World, const FRow& R, const FSpot& S, const FBox& Foot, double& OutY, FString& Why)
	{
		const AActor* Ignore = M ? static_cast<const AActor*>(M->Player.Get()) : nullptr;
		const double X = S.At.X, Z = S.At.Y;
		double F = WalkerFloor(M, X, Z, S.RefY);
		if (!FMath::IsFinite(F)) F = S.Land;
		if (!FMath::IsFinite(F)) { Why = TEXT("the walker has no floor there"); return false; }
		const double Want = F + R.Up, Flat = R.Up > .01 ? .015 : .03;
		const double Hx = Foot.GetExtent().X * .007, Hz = Foot.GetExtent().Y * .007; // (centimetres to metres, seven tenths of the half size)
		const double H = Down(World, Ignore, X, Z, Want + R.Tol + .4, F - .6);
		if (!FMath::IsFinite(H) && R.Up > .01) { Why = FString::Printf(TEXT("nothing to stand on %.2f m over the floor"), R.Up); return false; }
		if (FMath::IsFinite(H) && FMath::Abs(H - Want) > R.Tol) { Why = FString::Printf(TEXT("the surface is %.2f m off where it should be"), H - Want); return false; }
		const double Seat = FMath::IsFinite(H) ? H : F;
		for (int32 K = 0; K < 4; ++K)
		{
			const double Cx = X + (K & 1 ? Hx : -Hx), Cz = Z + (K & 2 ? Hz : -Hz);
			const double Hc = Down(World, Ignore, Cx, Cz, Seat + .4, Seat - .3);
			if (FMath::IsFinite(Hc) ? FMath::Abs(Hc - Seat) > Flat : FMath::IsFinite(H)) { Why = TEXT("not all of it on the surface (an edge, or something beside it)"); return false; }
		}
		OutY = Seat;
		return true;
	}
	// On a porch (S47CalicheAccess): all of the footprint on the walker's porch floor, the door's own (not a step, not the house), and
	// nothing standing over it up to a metre and a half; it stands on the plinth's top, 1.5 cm under that floor (S47CalicheAccess Init).
	bool SeatApron(US47Main* M, UWorld* World, const FSpot& S, const FBox& Foot, double& OutY, FString& Why)
	{
		const AActor* Ignore = M ? static_cast<const AActor*>(M->Player.Get()) : nullptr;
		const double Hx = Foot.GetExtent().X * .01, Hz = Foot.GetExtent().Y * .01;
		for (int32 K = 0; K < 5; ++K)
		{
			const double Cx = S.At.X + (K == 4 ? 0. : K & 1 ? Hx : -Hx), Cz = S.At.Y + (K == 4 ? 0. : K & 2 ? Hz : -Hz);
			const double Fp = S47CalicheAccess::FloorAt(Cx, Cz);
			if (!FMath::IsFinite(Fp) || FMath::Abs(Fp - S.Door) > .01) { Why = TEXT("not all of it on the porch's floor"); return false; }
			if (FMath::IsFinite(Down(World, Ignore, Cx, Cz, S.Door + 1.5, S.Door + .03))) { Why = TEXT("something stands there"); return false; }
		}
		OutY = S.Door - .015;
		return true;
	}

	// ---- a row set down ----
	void AddLamp(AS47Web* W, int32 Row, UStaticMeshComponent* C, const FVector& Foot)
	{
		const FRow& R = Rows[Row];
		const int32 GlobeAt = C->GetMaterialIndex(TEXT("Globe")), BulbAt = C->GetMaterialIndex(TEXT("Bulb"));
		if (GlobeAt == INDEX_NONE) { UE_LOG(LogS47PropsReuse, Display, TEXT("S47: props reuse: %s: the old lantern has no glass to light (the Gear lantern is not here): it stands dark"), R.What); return; }
		FLamp L;
		L.Row = Row; L.At = FVector2D(Foot.X, Foot.Z);
		L.Dark = R.Place == EPlace::Trailers ? FString(TEXT("trailers")) : R.Home ? FString(R.Home).ToLower() : FString();
		L.Globe = C->CreateDynamicMaterialInstance(GlobeAt);
		if (BulbAt != INDEX_NONE) L.Bulb = C->CreateDynamicMaterialInstance(BulbAt);
		if (UMaterialInstanceDynamic* G = L.Globe.Get()) G->SetVectorParameterValue(TEXT("Emissive"), FLinearColor::Black);
		if (UMaterialInstanceDynamic* B = L.Bulb.Get()) B->SetVectorParameterValue(TEXT("Emissive"), FLinearColor::Black);
		// a small warm pool round it: the records room's lights the table in the dark (its shadows), the others are a glow on the ground
		const bool bRoom = R.Lit == ELit::PowerCut;
		UPointLightComponent* P = NewObject<UPointLightComponent>(W, MakeUniqueObjectName(W, UPointLightComponent::StaticClass(), FName(TEXT("S47PropsReuseLantern"))));
		P->SetMobility(EComponentMobility::Movable);
		P->SetupAttachment(W->GetRootComponent());
		P->SetIntensityUnits(ELightUnits::Lumens);
		P->SetIntensity(bRoom ? 160.f : R.Lit == ELit::AllNight ? 70.f : 110.f);
		P->SetLightColor(FLinearColor(1.f, .78f, .52f));
		P->SetAttenuationRadius(bRoom ? 520.f : 420.f);
		P->SetSourceRadius(3.f);
		P->SetCastShadows(bRoom);
		P->SetVolumetricScatteringIntensity(0.f);
		P->SetVisibility(false);
		P->RegisterComponent();
		P->SetWorldLocation(S47Three::ToUE(Foot.X, Foot.Y + S47HeldView::LanternGlobeUp / 100.0, Foot.Z));
		L.Light = P;
		State.Lamps.Add(MoveTemp(L));
	}
	bool PlaceRow(US47Main* M, AS47Web* W, int32 Row, const FSpot& S, FString& Why)
	{
		const FRow& R = Rows[Row];
		UWorld* World = W->GetWorld();
		// the model(s)
		TArray<UMaterialInterface*> Mats;
		const TArray<UMaterialInterface*>* UseMats = nullptr;
		UStaticMesh* Mesh = nullptr;
		switch (R.Kind)
		{
		case EKind::Lantern: Mesh = FirstOf(LanternChain, UE_ARRAY_COUNT(LanternChain), R.Kind); break;
		case EKind::DinerCup:
			Mesh = DinerMug(W, Mats);
			if (Mesh) UseMats = &Mats;
			else Mesh = FirstOf(CupChain, UE_ARRAY_COUNT(CupChain), EKind::Cup);
			break;
		case EKind::Cup: Mesh = FirstOf(CupChain, UE_ARRAY_COUNT(CupChain), R.Kind); break;
		case EKind::Pack: Mesh = FirstOf(PackChain, UE_ARRAY_COUNT(PackChain), R.Kind); break;
		case EKind::Ashtray: Mesh = FirstOf(TrayChain, UE_ARRAY_COUNT(TrayChain), R.Kind); break;
		case EKind::Ends: Mesh = FirstOf(BentChain, UE_ARRAY_COUNT(BentChain), R.Kind); break;
		default: break;
		}
		if (!Mesh) { Why = TEXT("none of its models is in this build"); return false; }
		// its turn: the place's, its own, and a seeded few degrees (the same every game)
		FRandomStream Rnd(19861123 + Row * 131);
		const double Jit = Rnd.FRandRange(-12.f, 12.f);
		// (the Gear pack lies on its back, its torn front up; the free one stands as it was made)
		const FRotator Rot(0., S.Base + R.Yaw + Jit, R.Kind == EKind::Pack && IsGear(Mesh) ? 90. : 0.);
		const FBox Foot = Turned(Mesh, Rot, 1.0);
		double Y = 0;
		if (R.Place == EPlace::Trailers || R.Place == EPlace::Substation) { if (!SeatTraced(M, World, R, S, Foot, Y, Why)) return false; }
		else if (R.Place == EPlace::Porch) { if (!SeatApron(M, World, S, Foot, Y, Why)) return false; }
		else
		{
			// (the rooms: the heights their own code sets their things on; the records room's table is looked at as it is drawn)
			if (R.Place == EPlace::Records && R.Up > .5 && (State.RecordsTop < R.Up - .03 || State.RecordsTop > R.Up + .25))
			{ Why = FString::Printf(TEXT("the work table's top is drawn at %.3f, not %.3f"), State.RecordsTop, R.Up); return false; }
			Y = S.Up;
		}
		const FVector At(S.At.X, Y, S.At.Y);
		const float Cull = R.Kind == EKind::Lantern ? 9000.f : 5000.f;
		UStaticMeshComponent* C = Make(W, Mesh, TEXT("S47PropsReuse"), At, Rot, 1.0, UseMats, Cull);
		if (!C) { Why = TEXT("the scene has no root"); return false; }
		State.Pieces.Add({ C, Row });
		// what goes with it: the ash and an end in the tray (as S47Handling's tray holds them), the dish's second end
		if (R.Kind == EKind::Ashtray)
		{
			if (UStaticMesh* Ash = FirstOf(AshChain, UE_ARRAY_COUNT(AshChain), 1., 30.)) State.Pieces.Add({ Make(W, Ash, TEXT("S47PropsReuseAsh"), At + FVector(0, .005, 0), Rot, .7, nullptr, Cull), Row });
			if (UStaticMesh* End = FirstOf(BentChain, UE_ARRAY_COUNT(BentChain), EKind::Ends))
			{
				const FVector2D Off = Turn(.018, .006, Rot.Yaw);
				State.Pieces.Add({ Make(W, End, TEXT("S47PropsReuseEnd"), At + FVector(Off.X, .012, Off.Y), FRotator(0, Rot.Yaw + 70, 0), 1.0, nullptr, Cull), Row });
			}
		}
		else if (R.Kind == EKind::Ends)
		{
			if (UStaticMesh* Straight = FirstOf(StraightChain, UE_ARRAY_COUNT(StraightChain), EKind::Ends))
			{
				const FVector2D Off = Turn(.022, -.012, Rot.Yaw);
				State.Pieces.Add({ Make(W, Straight, TEXT("S47PropsReuseEnd"), At + FVector(Off.X, .001, Off.Y), FRotator(0, Rot.Yaw - 55, 0), 1.0, nullptr, Cull), Row });
			}
		}
		else if (R.Kind == EKind::Lantern && R.Lit != ELit::Never) AddLamp(W, Row, C, At);
		UE_LOG(LogS47PropsReuse, Display, TEXT("S47: props reuse: %s (%s) at %.2f %.2f %.2f"), R.What, *Mesh->GetName(), At.X, At.Y, At.Z);
		return true;
	}

	// ---- twice a second ----
	void Reset(AS47Web* W)
	{
		State.Scene = W;
		State.Pieces.Reset();
		State.Lamps.Reset();
		FMemory::Memzero(State.Done, sizeof(State.Done));
		FMemory::Memzero(State.Tries, sizeof(State.Tries));
		State.Pending = RowCount;
		State.Ticks = State.RecordsLook = 0;
		State.bShown = true;
		State.bRecords = State.bSaid = false;
	}
	void Show(bool bShow)
	{
		if (State.bShown == bShow) return;
		State.bShown = bShow;
		for (const FPiece& P : State.Pieces) if (UStaticMeshComponent* C = P.Comp.Get()) C->SetVisibility(bShow);
		for (FLamp& L : State.Lamps)
		{
			if (UPointLightComponent* P = L.Light.Get()) P->SetVisibility(false);
			if (UMaterialInstanceDynamic* G = L.Globe.Get()) G->SetVectorParameterValue(TEXT("Emissive"), FLinearColor::Black);
			if (UMaterialInstanceDynamic* B = L.Bulb.Get()) B->SetVectorParameterValue(TEXT("Emissive"), FLinearColor::Black);
			L.Shown = -1;
		}
	}
	bool Ready(US47Main* M, AS47Web* W, EPlace P)
	{
		switch (P)
		{
		case EPlace::Trailers:
		{
			// the spread court lived in (TRAILERS-LIVED), seated on its ground where the player came near
			static const FString Id(TEXT("trailers"));
			static IConsoleVariable* Lived = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.town.TrailerLived"));
			const S47TownSites::FTrailerCourt& Court = S47TownSites::TrailerCourt();
			return M->Freeform.IsValid() && M->Freeform->TownSites.IsValid() && M->Freeform->TownSites->Seated(Id)
				&& !Court.Lots.IsEmpty() && Court.Lots[0].Colour != 0 && (!Lived || Lived->GetInt() != 0);
		}
		case EPlace::Porch: return true;
		case EPlace::Room6: return M->Room6 && M->Room6->Proxy(TEXT("table"));
		case EPlace::Records:
		{
			// the work table stood up (S47RecordsRoom: "records:workTable"; without it the old table stands at another height)
			if (!State.bRecords && State.RecordsLook-- <= 0)
			{
				State.RecordsLook = 4; // (looked for every ten seconds: a long list)
				static const FString Name(TEXT("records:workTable"));
				for (int32 I = 0; I < W->PartCount() && !State.bRecords; ++I)
					if (const FS47WebNode* N = W->Node(I); N && N->Name == Name)
						if (const UPrimitiveComponent* Pc = Cast<UPrimitiveComponent>(N->Comp.Get()))
						{
							// (its drawn top: what the cup and the lantern stand on)
							State.RecordsTop = Pc->Bounds.GetBox().Max.Z / 100.0;
							State.bRecords = true;
						}
			}
			return State.bRecords;
		}
		case EPlace::Substation:
		{
			static const FString Id(TEXT("substationControl"));
			return AS47Props::PlacedMesh(Id) != nullptr;
		}
		default: return false;
		}
	}
	bool GroupPlaced(const FRow& R)
	{
		for (int32 K = 0; K < RowCount; ++K)
			if (State.Done[K] == RowStands && Rows[K].Group == R.Group && Rows[K].Place == R.Place && &Rows[K] != &R) return true;
		return false;
	}
	void Try(US47Main* M, AS47Web* W)
	{
		bool bAsked[int32(EPlace::Count)] = {}, bReady[int32(EPlace::Count)] = {};
		const FVector2D Me = M->Player ? FVector2D(M->Player->Pos.X, M->Player->Pos.Z) : FVector2D(1e9, 1e9);
		for (int32 I = 0; I < RowCount; ++I)
		{
			if (State.Done[I] != RowWaits) continue;
			const FRow& R = Rows[I];
			if (R.Group > 0 && GroupPlaced(R)) { State.Done[I] = RowSkipped; --State.Pending; continue; }
			const int32 Pl = int32(R.Place);
			if (!bAsked[Pl]) { bAsked[Pl] = true; bReady[Pl] = Ready(M, W, R.Place); }
			if (!bReady[Pl]) continue;
			FSpot S;
			FString Why;
			// (a place whose anchors are not up yet, a door or a lot, waits without a try; outdoors, a row is seated where the player comes near)
			if (!Frame(M, R, S)) continue;
			if (Outdoors(R.Place) && FVector2D::DistSquared(Me, S.At) > 80. * 80.) continue;
			if (PlaceRow(M, W, I, S, Why)) { State.Done[I] = RowStands; --State.Pending; continue; }
			if (++State.Tries[I] >= 6)
			{
				State.Done[I] = RowLeftOut; --State.Pending;
				UE_LOG(LogS47PropsReuse, Display, TEXT("S47: props reuse: %s left out: %s"), R.What, *Why);
			}
		}
		if (State.Pending == 0 && !State.bSaid)
		{
			State.bSaid = true;
			int32 PerPlace[int32(EPlace::Count)] = {}, Rows0[int32(EPlace::Count)] = {};
			for (int32 I = 0; I < RowCount; ++I) { ++Rows0[int32(Rows[I].Place)]; if (State.Done[I] == RowStands) ++PerPlace[int32(Rows[I].Place)]; }
			FString Line;
			for (int32 P = 0; P < int32(EPlace::Count); ++P) Line += FString::Printf(TEXT("%s%s %d of %d"), P ? TEXT(", ") : TEXT(""), PlaceName(EPlace(P)), PerPlace[P], Rows0[P]);
			UE_LOG(LogS47PropsReuse, Display, TEXT("S47: props reuse: every place looked at: %s (%d pieces, %d lanterns that light)"), *Line, State.Pieces.Num(), State.Lamps.Num());
		}
	}
	void StepLamps(US47Main* M)
	{
		if (State.Lamps.IsEmpty() || !M->Freeform.IsValid()) return;
		const FS47FreeformSession& F = *M->Freeform;
		const double Clock = F.Clock();
		double H = FMath::Fmod(Clock, 86400.) / 3600.;
		if (H < 8) H += 24; // the night's hours, 19 to 31 (as S47TownSites StepLamps)
		const int32 Night = FS47FreeformSession::NightOf(Clock);
		const bool bCut = IsValid(M->SaroNight) && M->SaroNight->Power && M->SaroNight->Power->Out();
		const FVector2D Me = M->Player ? FVector2D(M->Player->Pos.X, M->Player->Pos.Z) : FVector2D(1e9, 1e9);
		for (FLamp& L : State.Lamps)
		{
			const FRow& R = Rows[L.Row];
			bool bLit = false;
			if (R.Lit == ELit::PowerCut) bLit = bCut;
			else if (R.Lit == ELit::Evening || R.Lit == ELit::AllNight)
			{
				// out where something big came tonight: nobody lit it (the court's lamps' rule)
				const bool bDark = !L.Dark.IsEmpty() && F.EventPlaces.IsValid() && F.EventPlaces->LastNight(L.Dark) == Night && FS47Visitors::Big(F.EventPlaces->LastKind(L.Dark));
				bLit = H >= R.From && H < R.To && !bDark;
			}
			bLit = bLit && State.bShown && FVector2D::DistSquared(Me, L.At) < 150. * 150.;
			if (int8(bLit) == L.Shown) continue;
			// the emergency lantern's relay as it switches itself on when the power goes (the game's own click; heard from the annex)
			if (bLit && L.Shown == 0 && R.Lit == ELit::PowerCut && M->Audio && FVector2D::DistSquared(Me, L.At) < 30. * 30.)
			{
				FS47Sound O; O.At = FVector(L.At.X, Rows[L.Row].Up + .15, L.At.Y); O.Gain = .35f; O.Rate = .85f;
				M->Audio->Sfx(TEXT("click"), O);
			}
			L.Shown = int8(bLit);
			if (UPointLightComponent* P = L.Light.Get()) P->SetVisibility(bLit);
			// (the master has no EmissivePower: the glow is in the colour, as S47Flashlight lights the held lantern)
			if (UMaterialInstanceDynamic* G = L.Globe.Get()) G->SetVectorParameterValue(TEXT("Emissive"), bLit ? FLinearColor(1.f, .85f, .62f) * 2.4f : FLinearColor::Black);
			if (UMaterialInstanceDynamic* B = L.Bulb.Get()) B->SetVectorParameterValue(TEXT("Emissive"), bLit ? FLinearColor(1.f, .9f, .75f) * 7.f : FLinearColor::Black);
		}
	}
	void Tick()
	{
		US47Main* M = State.Main.Get();
		AS47Web* W = M ? M->Web.Get() : nullptr;
		if (!State.bActive || !M || !IsValid(W) || !M->IsFreeform() || CVarPropsReuse.GetValueOnGameThread() == 0) { Show(false); return; }
		if (State.Scene.Get() != W) Reset(W);
		Show(true);
		// (a row waits for its place every two seconds; once all have stood or been left out only the lanterns are looked at)
		if (State.Pending > 0 && (State.Ticks++ % 4) == 0) Try(M, W);
		StepLamps(M);
	}
}

bool S47PropsReuse::On() { return S47PropsReuseLocal::CVarPropsReuse.GetValueOnAnyThread() != 0; }

void S47PropsReuse::Begin(US47Main* M)
{
	using namespace S47PropsReuseLocal;
	// PLAY-1127-D (3.3 s hitch the first time the mailbox letter is opened, the records room's props loaded on the game thread):
	// ask for every model of the chains at session start, off the game thread; the later SoftMesh finds them already in memory.
	if (CVarPreload.GetValueOnGameThread() != 0 && On() && !State.Preload.IsValid())
	{
		TArray<FSoftObjectPath> Paths;
		const auto AddChain = [&Paths](const TCHAR* const* Chain, int32 N) { for (int32 K = 0; K < N; ++K) if (FPackageName::DoesPackageExist(Chain[K])) Paths.AddUnique(FSoftObjectPath(FString(Chain[K]) + TEXT(".") + FPackageName::GetShortName(Chain[K]))); };
		AddChain(LanternChain, UE_ARRAY_COUNT(LanternChain)); AddChain(CupChain, UE_ARRAY_COUNT(CupChain)); AddChain(PackChain, UE_ARRAY_COUNT(PackChain));
		AddChain(TrayChain, UE_ARRAY_COUNT(TrayChain)); AddChain(AshChain, UE_ARRAY_COUNT(AshChain)); AddChain(BentChain, UE_ARRAY_COUNT(BentChain)); AddChain(StraightChain, UE_ARRAY_COUNT(StraightChain));
		State.Preload = UAssetManager::GetStreamableManager().RequestAsyncLoad(Paths);
	}
	State.Main = M;
	State.bActive = true;
	if (!M || !IsValid(M->Web.Get())) return;
	if (State.Scene.Get() != M->Web.Get()) Reset(M->Web.Get());
	UWorld* World = M->Web->GetWorld();
	if (World && (State.TimerWorld.Get() != World || !World->GetTimerManager().IsTimerActive(State.Timer)))
	{
		World->GetTimerManager().SetTimer(State.Timer, FTimerDelegate::CreateStatic(&S47PropsReuseLocal::Tick), .5f, true);
		State.TimerWorld = World;
	}
}

void S47PropsReuse::Stop(US47Main*)
{
	using namespace S47PropsReuseLocal;
	State.bActive = false;
	State.Preload.Reset();
	Show(false);
	if (UWorld* World = State.TimerWorld.Get()) World->GetTimerManager().ClearTimer(State.Timer);
	State.TimerWorld.Reset();
}

int32 S47PropsReuse::PlacedCount()
{
	int32 N = 0;
	for (const S47PropsReuseLocal::FPiece& P : S47PropsReuseLocal::State.Pieces) N += P.Comp.IsValid() ? 1 : 0;
	return N;
}

bool S47PropsReuse::SelfTest(TArray<FString>& Lines)
{
	using namespace S47PropsReuseLocal;
	bool bOk = true;
	auto Check = [&](bool bCond, const FString& Text) { Lines.Add(FString::Printf(TEXT("%s props reuse: %s"), bCond ? TEXT("PASS") : TEXT("FAIL"), *Text)); bOk &= bCond; };
	// how far a piece reaches from its middle on the floor, metres (the Gear models' and the free sets' measures, a little over)
	const double Reach[int32(EKind::Count)] = { .07, .065, .065, .05, .075, .03 };
	struct FDisc { double X, Z, R; };
	struct FRect { double X0, X1, Z0, Z1; };
	const auto InRect = [](const FRect& Q, double X, double Z, double Grow) { return X > Q.X0 - Grow && X < Q.X1 + Grow && Z > Q.Z0 - Grow && Z < Q.Z1 + Grow; };
	const auto Clear = [](const FDisc& D, double X, double Z, double Rr) { return FVector2D::Distance(FVector2D(D.X, D.Z), FVector2D(X, Z)) > D.R + Rr; };
	TArray<FString> Bad;
	int32 Lit = 0;
	for (int32 I = 0; I < RowCount; ++I)
	{
		const FRow& R = Rows[I];
		const double Rr = Reach[FMath::Clamp(int32(R.Kind), 0, int32(EKind::Count) - 1)];
		bool bGood = R.What && *R.What && int32(R.Kind) < int32(EKind::Count) && int32(R.Place) < int32(EPlace::Count);
		// a lantern's hours inside the night (19 to 31), a lit one only a lantern
		if (R.Lit == ELit::Evening || R.Lit == ELit::AllNight) bGood &= R.Kind == EKind::Lantern && R.From >= 17 && R.From < R.To && R.To <= 31;
		if (R.Lit == ELit::PowerCut) bGood &= R.Kind == EKind::Lantern && R.Place == EPlace::Records;
		Lit += R.Lit != ELit::Never ? 1 : 0;
		switch (R.Place)
		{
		case EPlace::Trailers:
		{
			bGood &= R.Lot >= 0 && R.Lot < 8 && R.B > 0 && R.B < 18;
			if (FMath::IsNearlyEqual(R.Up, .43))
			{
				// on a cooler's lid (.64 by .42, turned with its lot by up to 23 degrees): within its narrow half of the middle
				const FDisc Coolers[] = { { 5.3, 8.3, 0 }, { 5.2, 8.0, 0 }, { 5.2, 8.1, 0 } };
				const int32 Which = R.Lot == 0 ? 0 : R.Lot == 3 ? 1 : R.Lot == 6 ? 2 : -1;
				bGood &= Which >= 0 && FVector2D::Distance(FVector2D(R.A, R.B), FVector2D(Coolers[Which].X, Coolers[Which].Z)) + Rr < .21;
			}
			else if (FMath::IsNearlyEqual(R.Up, .5))
			{
				// on a door step: U 2.15 to 2.95, V 3.2 to 4.2 or 12.2 to 13.2
				bGood &= R.A - Rr > 2.15 && R.A + Rr < 2.95 && ((R.B - Rr > 3.2 && R.B + Rr < 4.2) || (R.B - Rr > 12.2 && R.B + Rr < 13.2));
			}
			else
			{
				// on the ground, as the lived table's own rule: off the home (2.15 from its axis and a quarter more), out of the 1.2 m before
				// either step (U 2.0 to 4.35, 1.1 either side of the steps' middles at V 3.7 and 12.7)
				const bool bOffHome = FMath::Abs(R.A) - Rr > 2.15 + .25;
				const bool bByStep = R.A + Rr > 2.0 && R.A - Rr < 4.35 && (FMath::Abs(R.B - 3.7) < 1.1 + Rr || FMath::Abs(R.B - 12.7) < 1.1 + Rr);
				bGood &= R.Up == 0 && bOffHome && !bByStep && R.Tol > 0;
			}
			break;
		}
		case EPlace::Porch:
			// on the apron (1.4 out, .825 along), beside the doorway (.475 from its middle), off the wall's own box (.12)
			bGood &= R.Home && FString(R.Home).StartsWith(TEXT("H")) && R.A - Rr > .12 && R.A + Rr < 1.4 && FMath::Abs(R.B) + Rr < .825 && FMath::Abs(R.B) - Rr > .475;
			break;
		case EPlace::Room6:
		{
			const FRect Table = { .025, 1.375, .975, 1.925 }, Shoebox = { .735, 1.125, 1.595, 1.845 };
			const FDisc Thermos = { .33, 1.13, .05 }, Dish = { .59, 1.59, .08 }, Lamp = { 1.18, 1.15, .22 };
			if (R.Up > .5)
			{
				bGood &= R.A - Rr > Table.X0 && R.A + Rr < Table.X1 && R.B - Rr > Table.Z0 && R.B + Rr < Table.Z1 && !InRect(Shoebox, R.A, R.B, Rr)
					&& Clear(Thermos, R.A, R.B, Rr) && Clear(Lamp, R.A, R.B, Rr) && (R.Kind == EKind::Ends ? !Clear(Dish, R.A, R.B, 0) : Clear(Dish, R.A, R.B, Rr));
			}
			else
			{
				// the floor: out of the bed, the table, the nightstand, the dresser and the door's boxes (Room6.ts col), inside the walls
				const FRect Boxes[] = { { .15, 2.12, -2.98, -.38 }, Table, { -.57, .04, -2.85, -2.14 }, { -2.25, -1.48, -1.58, -.02 }, { -2.0, -1.89, 1.9, 3.05 } };
				for (const FRect& Q : Boxes) bGood &= !InRect(Q, R.A, R.B, Rr);
				bGood &= FMath::Abs(R.A) + Rr < 2.33 && FMath::Abs(R.B) + Rr < 3.0 && R.Up == 0;
			}
			break;
		}
		case EPlace::Records:
		{
			const FRect Table = { -4.53, -2.77, 8.15, 9.03 }, Typewriter = { -4.35, -3.89, 8.52, 8.92 };
			const FDisc Lamp = { -3.07, 8.35, .17 }, Papers = { -3.62, 8.47, .18 }, Folders = { -3.40, 8.83, .19 }, Tray = { -3.33, 8.50, .07 };
			bGood &= FMath::IsNearlyEqual(R.Up, .771) && R.A - Rr > Table.X0 && R.A + Rr < Table.X1 && R.B - Rr > Table.Z0 && R.B + Rr < Table.Z1
				&& !InRect(Typewriter, R.A, R.B, Rr) && Clear(Lamp, R.A, R.B, Rr) && Clear(Papers, R.A, R.B, Rr) && Clear(Folders, R.A, R.B, Rr) && Clear(Tray, R.A, R.B, Rr);
			break;
		}
		case EPlace::Substation:
		{
			// on the cabinet's top, or on the pad's floor or the ramp; outside the fence (y -7.2); never in front of the journal (x 4.83,
			// y -8.99: the one reading it stands at about y -9.5 over x 4.3 to 5.4)
			const FRect Cabinet = { 4.25, 5.75, -8.94, -8.04 }, Pad = { 4.1, 5.9, -9.25, -7.75 }, Ramp = { 3.2, 6.8, -14.0, -9.25 }, Reader = { 4.3, 5.4, -10.2, -8.94 };
			const auto Inside = [&](const FRect& Q) { return R.A - Rr > Q.X0 && R.A + Rr < Q.X1 && R.B - Rr > Q.Z0 && R.B + Rr < Q.Z1; };
			if (R.Up > 1) bGood &= Inside(Cabinet) && R.Group > 0 && R.Tol > 0;
			else bGood &= (Inside(Pad) || Inside(Ramp)) && !InRect(Cabinet, R.A, R.B, Rr) && !InRect(Reader, R.A, R.B, Rr) && R.Tol > 0;
			bGood &= R.B + Rr < -7.2;
			break;
		}
		default: bGood = false; break;
		}
		if (!bGood) Bad.Add(FString::Printf(TEXT("%d (%s)"), I, R.What ? R.What : TEXT("?")));
	}
	Check(Bad.IsEmpty(), Bad.IsEmpty() ? FString::Printf(TEXT("%d pieces, each on its place's surface, clear of what stands there, beside the doorways; %d lanterns with their hours"), RowCount, Lit)
		: TEXT("off its surface or in the way: ") + FString::Join(Bad, TEXT("; ")));
	// every group (a piece in other spots) ends in a spot on the floor
	bool bGroups = true;
	for (int32 I = 0; I < RowCount; ++I)
	{
		if (Rows[I].Group <= 0) continue;
		bool bFloor = false;
		for (int32 K = 0; K < RowCount; ++K) bFloor |= Rows[K].Group == Rows[I].Group && Rows[K].Place == Rows[I].Place && Rows[K].Up == 0;
		bGroups &= bFloor;
	}
	Check(bGroups, TEXT("each piece that may stand up high has a place on the floor besides"));
	// the models: Gear's under /Game/Gear20261122 and first, a free one after it for the cup and the pack
	Check(FString(LanternChain[0]).StartsWith(GearRoot) && FString(CupChain[0]).StartsWith(GearRoot) && FString(PackChain[0]).StartsWith(GearRoot)
		&& FString(CupChain[1]).StartsWith(TEXT("/Game/Free/")) && FString(PackChain[1]).StartsWith(TEXT("/Game/Free/")) && FString(TrayChain[0]).StartsWith(TEXT("/Game/Free/")),
		TEXT("the Gear lantern, cup and pack first, the free mug, pack and ashtray after them"));
	// load-if-present: either way is a pass; the line says what this build has
	int32 Here = 0, All = 0;
	for (const TCHAR* const* Chain : { LanternChain, CupChain, PackChain }) for (int32 K = 0; K < 2; ++K) { ++All; Here += S47HeldView::SoftMesh(Chain[K]) ? 1 : 0; }
	for (const TCHAR* P : { TrayChain[0], AshChain[0], BentChain[0], StraightChain[0] }) { ++All; Here += S47HeldView::SoftMesh(P) ? 1 : 0; }
	Lines.Add(FString::Printf(TEXT("PASS props reuse: %d of %d models in this build (s47.look.PropsReuse %d, s47.gear.Models %d)"), Here, All, On() ? 1 : 0, S47HeldView::ModelsOn() ? 1 : 0));

	// PROPS-REUSE-20261113: Config/Props/props_reuse_desks.json against catalogue.json and S47TownRemodel contracts
	{
		const FString DeskPath = FPaths::ProjectConfigDir() / TEXT("Props") / TEXT("props_reuse_desks.json");
		FString DeskText;
		TSharedPtr<FJsonObject> DeskJson;
		const bool bDeskLoaded = FFileHelper::LoadFileToString(DeskText, *DeskPath)
			&& FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(DeskText), DeskJson) && DeskJson.IsValid();
		Check(bDeskLoaded, bDeskLoaded ? TEXT("Config/Props/props_reuse_desks.json reads cleanly") : TEXT("Config/Props/props_reuse_desks.json missing or invalid JSON"));
		if (bDeskLoaded)
		{
			FString DeskArea, DeskWalk;
			DeskJson->TryGetStringField(TEXT("area"), DeskArea);
			DeskJson->TryGetStringField(TEXT("walk"), DeskWalk);
			const TArray<TSharedPtr<FJsonValue>>* DeskArr = nullptr;
			const bool bHeaderOk = DeskArea == TEXT("diner") && DeskWalk == TEXT("road")
				&& DeskJson->TryGetArrayField(TEXT("props"), DeskArr) && DeskArr && DeskArr->Num() == 5;
			Check(bHeaderOk, FString::Printf(TEXT("props_reuse_desks.json header (area diner, walk road) and 5 rows (%d found)"), DeskArr ? DeskArr->Num() : 0));

			struct FExpectedDeskProp { const TCHAR* Id; const TCHAR* Model; const TCHAR* Building; const TCHAR* FurnId; };
			const FExpectedDeskProp Expected[] = {
				{ TEXT("radioStaffDeskLamp"), TEXT("cat:deskLamp"), TEXT("radio"), TEXT("office_desk") },
				{ TEXT("radioStaffDeskPhone"), TEXT("cat:deskTelephone"), TEXT("radio"), TEXT("office_desk") },
				{ TEXT("feedOfficeDeskPhone"), TEXT("cat:deskTelephone"), TEXT("feed"), TEXT("desk") },
				{ TEXT("cinemaBoothDeskLamp"), TEXT("cat:deskLamp"), TEXT("cinema"), TEXT("booth_desk") },
				{ TEXT("cinemaOfficeDeskPhone"), TEXT("cat:deskTelephone"), TEXT("cinema"), TEXT("office_desk") },
			};
			TMap<FString, S47TownRemodelPlan::FPlan> Plans;
			bool bPlansOk = true;
			FString PlanErr;
			for (const TCHAR* Bld : { TEXT("radio"), TEXT("feed"), TEXT("cinema") })
			{
				S47TownRemodelPlan::FPlan Plan;
				FString Why;
				bool bMissing = false;
				if (!Plan.Load(Bld, Why, bMissing)) { bPlansOk = false; PlanErr += FString::Printf(TEXT("%s (%s); "), Bld, *Why); }
				else Plans.Add(Bld, MoveTemp(Plan));
			}
			Check(bPlansOk, bPlansOk ? TEXT("TownRemodel plans (radio, feed, cinema) load for desk placement check") : TEXT("TownRemodel plan load failed: ") + PlanErr);

			if (DeskArr && bPlansOk)
			{
				struct FPlacedFoot { FString Id, Building, FurnId; S47TownRemodelPlan::FBox4 Box; };
				TArray<FPlacedFoot> PlacedFoots;
				TSet<FString> SeenIds;
				TArray<FString> DeskBad;
				for (const TSharedPtr<FJsonValue>& Val : *DeskArr)
				{
					const TSharedPtr<FJsonObject> Obj = Val.IsValid() ? Val->AsObject() : nullptr;
					if (!Obj.IsValid()) { DeskBad.Add(TEXT("(non-object row)")); continue; }
					FString RowId, RowModel, RowWhat;
					Obj->TryGetStringField(TEXT("id"), RowId);
					Obj->TryGetStringField(TEXT("model"), RowModel);
					Obj->TryGetStringField(TEXT("what"), RowWhat);
					bool bGround = true, bTrace = true;
					Obj->TryGetBoolField(TEXT("ground"), bGround);
					Obj->TryGetBoolField(TEXT("trace"), bTrace);
					double RowYaw = 0.;
					const bool bHasYaw = Obj->TryGetNumberField(TEXT("yaw"), RowYaw) && FMath::IsFinite(RowYaw);
					const TArray<TSharedPtr<FJsonValue>>* AtArr = nullptr;
					FVector At3 = FVector::ZeroVector;
					const bool bHasAt = Obj->TryGetArrayField(TEXT("at"), AtArr) && AtArr && AtArr->Num() == 3
						&& (*AtArr)[0]->TryGetNumber(At3.X) && (*AtArr)[1]->TryGetNumber(At3.Y) && (*AtArr)[2]->TryGetNumber(At3.Z)
						&& !At3.ContainsNaN();

					const FExpectedDeskProp* Spec = nullptr;
					for (const FExpectedDeskProp& E : Expected) if (RowId == E.Id) { Spec = &E; break; }
					const S47PropCatalogue::FEntry* Cat = S47PropCatalogue::Find(RowModel);
					const FString Resolved = S47PropCatalogue::Resolve(RowModel);
					const bool bCatOk = Cat != nullptr && RowModel.StartsWith(TEXT("cat:")) && Resolved == Cat->Asset
						&& Cat->Asset.StartsWith(TEXT("/Game/")) && Cat->Asset.Contains(TEXT(".")) && Cat->SizeCm.GetMin() > 0. && Cat->SizeCm.GetMax() < 1000.;
					bool bRowOk = Spec != nullptr && !SeenIds.Contains(RowId) && RowModel == Spec->Model && !RowWhat.IsEmpty()
						&& !bGround && !bTrace && bHasYaw && bHasAt && bCatOk;
					SeenIds.Add(RowId);

					if (bRowOk)
					{
						const S47TownRemodelPlan::FPlan& Plan = Plans[Spec->Building];
						const double BX = At3.X - Plan.Root.X;
						const double BY = Plan.Root.Z - At3.Z;
						const double BZ = At3.Y - Plan.Root.Y;
						const double RadYaw = FMath::DegreesToRadians(RowYaw);
						const double C = FMath::Abs(FMath::Cos(RadYaw)), S = FMath::Abs(FMath::Sin(RadYaw));
						const double HX = Cat->SizeCm.X / 200., HY = Cat->SizeCm.Y / 200., HZ = Cat->SizeCm.Z / 100.;
						const double HalfX = C * HX + S * HY, HalfY = S * HX + C * HY;
						const S47TownRemodelPlan::FBox4 Foot{ BX - HalfX, BX + HalfX, BY - HalfY, BY + HalfY };

						const S47TownRemodelPlan::FFurniture* Desk = Plan.Furniture.FindByPredicate([&](const S47TownRemodelPlan::FFurniture& F) { return F.Id == Spec->FurnId; });
						const bool bOnDesk = Desk != nullptr && !Desk->bSeat && Foot.X0 >= Desk->R.X0 && Foot.X1 <= Desk->R.X1
							&& Foot.Y0 >= Desk->R.Y0 && Foot.Y1 <= Desk->R.Y1 && FMath::Abs(BZ - (Desk->Floor + 0.76)) <= 0.02;
						bool bClear = bOnDesk;
						if (bOnDesk)
						{
							for (const S47TownRemodelPlan::FWall& W : Plan.Walls)
								if (W.Z0 <= BZ + HZ && W.Z1 >= BZ && Foot.Meets(W.R, 0.)) bClear = false;
							for (const S47TownRemodelPlan::FDoor& Dr : Plan.Doors)
								if (FMath::Abs(Dr.Floor - Desk->Floor) < 1. && Foot.Meets(Dr.Passage(1.0), 0.)) bClear = false;
							for (const S47TownRemodelPlan::FFurniture& F : Plan.Furniture)
								if (F.bSeat && FMath::Abs(F.Floor - Desk->Floor) < 0.5 && Foot.Meets(F.R, 0.)) bClear = false;
						}
						bRowOk &= bClear;
						if (bClear) PlacedFoots.Add({ RowId, Spec->Building, Spec->FurnId, Foot });
					}
					if (!bRowOk) DeskBad.Add(RowId.IsEmpty() ? TEXT("(no id)") : RowId);
				}
				for (const FExpectedDeskProp& E : Expected) if (!SeenIds.Contains(E.Id)) DeskBad.Add(FString(TEXT("missing ")) + E.Id);
				for (int32 A = 0; A < PlacedFoots.Num(); ++A)
					for (int32 B = A + 1; B < PlacedFoots.Num(); ++B)
						if (PlacedFoots[A].Building == PlacedFoots[B].Building && PlacedFoots[A].FurnId == PlacedFoots[B].FurnId
							&& PlacedFoots[A].Box.Meets(PlacedFoots[B].Box, 0.))
							DeskBad.Add(FString::Printf(TEXT("%s overlaps %s"), *PlacedFoots[A].Id, *PlacedFoots[B].Id));
				Check(DeskBad.IsEmpty(), DeskBad.IsEmpty()
					? TEXT("props_reuse_desks.json: all 5 desk rows resolve in catalogue.json, sit within desk bounds, and clear walls, doors, seats, and each other")
					: TEXT("props_reuse_desks.json: ") + FString::Join(DeskBad, TEXT("; ")));
			}
		}
	}

	// PROPS-REUSE-20261113: Config/Props/gas_cosmos.json stand-in and phone/chair rows resolve cleanly
	{
		FVector GasOrigin = FVector::ZeroVector;
		TArray<FS47StationDressing::FPiece> GasPieces;
		FString GasErr;
		const bool bGasRead = FS47StationDressing::ReadFile(GasOrigin, GasPieces, &GasErr) && GasPieces.Num() > 0;
		Check(bGasRead, bGasRead ? FString::Printf(TEXT("Config/Props/gas_cosmos.json reads cleanly (%d pieces)"), GasPieces.Num()) : GasErr);
		if (bGasRead)
		{
			auto FindPiece = [&](const TCHAR* Id) -> const FS47StationDressing::FPiece*
			{
				return GasPieces.FindByPredicate([Id](const FS47StationDressing::FPiece& P) { return P.Id == Id; });
			};
			const FS47StationDressing::FPiece* DispatchPhone = FindPiece(TEXT("dispatchPhone"));
			const FS47StationDressing::FPiece* CoffeeMachine = FindPiece(TEXT("coffeeMachine"));
			const FS47StationDressing::FPiece* NightChair = FindPiece(TEXT("nightChair"));

			const S47PropCatalogue::FEntry* RotaryCat = S47PropCatalogue::Find(TEXT("rotaryPhone"));
			const S47PropCatalogue::FEntry* CoffeeCat = S47PropCatalogue::Find(TEXT("coffeeMachine"));
			const S47PropCatalogue::FEntry* ChairCat = S47PropCatalogue::Find(TEXT("officeChair"));

			const TCHAR* const BrewerStandin = TEXT("/Game/Free/Town/gas_station/StaticMeshes/gas_station_Brewer.gas_station_Brewer");
			const TCHAR* const NightChairStandin = TEXT("/Game/Free/Town/gas_station/StaticMeshes/gas_station_NightChair.gas_station_NightChair");

			const bool bDispatchOk = DispatchPhone != nullptr && RotaryCat != nullptr
				&& DispatchPhone->Model == TEXT("rotaryPhone") && DispatchPhone->Asset == RotaryCat->Asset
				&& DispatchPhone->Asset == S47PropCatalogue::Resolve(TEXT("rotaryPhone")) && DispatchPhone->Asset.StartsWith(TEXT("/Game/Free/"))
				&& DispatchPhone->Standin.IsEmpty() && DispatchPhone->Scale > 0.2 && DispatchPhone->Scale < 3.0;
			const bool bCoffeeOk = CoffeeMachine != nullptr && CoffeeCat != nullptr
				&& CoffeeMachine->Model == TEXT("coffeeMachine") && CoffeeMachine->Asset == CoffeeCat->Asset
				&& CoffeeMachine->Asset == S47PropCatalogue::Resolve(TEXT("coffeeMachine"))
				&& CoffeeMachine->Standin == BrewerStandin && !CoffeeMachine->bWaitForStandin;
			const bool bNightChairOk = NightChair != nullptr && ChairCat != nullptr
				&& NightChair->Model == TEXT("officeChair") && NightChair->Asset == ChairCat->Asset
				&& NightChair->Asset == S47PropCatalogue::Resolve(TEXT("officeChair"))
				&& NightChair->Standin == NightChairStandin && NightChair->bWaitForStandin;

			bool bAllCatModelsOk = true;
			for (const FS47StationDressing::FPiece& Pc : GasPieces)
				if (!Pc.Model.IsEmpty())
					bAllCatModelsOk &= S47PropCatalogue::Find(Pc.Model) != nullptr && Pc.Asset == S47PropCatalogue::Resolve(Pc.Model)
						&& Pc.Asset.StartsWith(TEXT("/Game/")) && Pc.Asset.Contains(TEXT("."));

			Check(bDispatchOk && bCoffeeOk && bNightChairOk && bAllCatModelsOk,
				FString::Printf(TEXT("gas_cosmos.json: dispatchPhone(rotaryPhone)=%d, coffeeMachine(gas_station_Brewer)=%d, nightChair(gas_station_NightChair)=%d, all catalogue refs=%d"),
					bDispatchOk ? 1 : 0, bCoffeeOk ? 1 : 0, bNightChairOk ? 1 : 0, bAllCatModelsOk ? 1 : 0));

			const int32 StandinsHere = (S47PropCatalogue::Here(BrewerStandin) ? 1 : 0) + (S47PropCatalogue::Here(NightChairStandin) ? 1 : 0);
			const int32 ModelsHere = (RotaryCat && S47PropCatalogue::Here(RotaryCat->Asset) ? 1 : 0)
				+ (CoffeeCat && S47PropCatalogue::Here(CoffeeCat->Asset) ? 1 : 0)
				+ (ChairCat && S47PropCatalogue::Here(ChairCat->Asset) ? 1 : 0);
			Lines.Add(FString::Printf(TEXT("PASS props reuse: gas_cosmos stand-ins %d/2 here, phone/coffee/chair catalogue models %d/3 here"), StandinsHere, ModelsHere));
		}
	}
	return bOk;
}
