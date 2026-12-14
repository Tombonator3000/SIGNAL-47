// ANCHOR-TOWN-20261204: Caliche's anchors (S47TownAnchors.h).
#include "S47TownAnchors.h"
#include "S47AnchorRegistry.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "S47Audio.h"
#include "S47Geo.h"
#include "S47RoadTerrain.h"
#include "Engine/Level.h"
#include "GameFramework/Actor.h"
#include "S47CraftBody.h"
#include "S47DirectorMarks.h"
#include "S47FarmAnchors.h"
#include "S47Figures.h"
#include "S47Freeform.h"
#include "S47FxLift.h"
#include "S47Happenings.h"
#include "S47IndoorAudio.h"
#include "S47LoudSlots.h"
#include "S47Main.h"
#include "S47Motel.h"
#include "S47NightTally.h"
#include "S47OpenLand.h"
#include "S47PhotoGaze.h"
#include "S47RoomTone.h"
#include "S47Three.h"
#include "S47TownDay.h"
#include "S47Townsfolk.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47WeekCasePost.h"
#include "S47WeekCaseChurch.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace S47TownAnchorsLocal
{
	using namespace S47TownAnchors;
	TAutoConsoleVariable<int32> CvAnchorTown(TEXT("s47.anchor.Town"), 1, TEXT("ANCHOR-TOWN-20261204 (NattForNatt ANKERPUNKTER 3.4): 1 Caliche's six anchors, each with its own small act made in code, waiting for the player on its Seat on its nights and hours: town:gas_forecourt (17, 18, 21: a light low over the pump canopy, seen from the diner's lot), town:diner_window (17: a light holds on the lot outside the diner's front windows), town:church_side_door (11, 12: the tall one just inside the back door, seen from the nave), town:church_tower (11: the bell under the gable, three strokes, a small shape in the opening), town:plaza_marquee (22, 24, 29: small lights go round the cinema at the edge of its marquee's light, never in it; on 29 the marquee's warm light stays up), town:room6_window (22: a shadow too tall for room 6's window glides across it, seen from the highway); each waits up to 20 s for the gaze, once a night, then its rest; counted in the night's loud book. 0: none of this."));

	TAutoConsoleVariable<int32> CvWitness17(TEXT("s47.town.Witness17"), 1, TEXT("N-17 (NETTENE night 17, KRITIKK 3.3): 1 on night 17, while town:gas_forecourt's light is up, the attendant walks out to the pumps and stands under it; seen 2 s from the diner's lot, the light sinks, a beam, and he is gone (FS47Townsfolk::Vanish, back on day 19: the week-three case lands on night 18; his counter the day after a note on the door). Not seen: only the light. Refused while anyone else in town is gone (logged). 0: the act exactly as before."));

	TAutoConsoleVariable<int32> CvWitness17Lit(TEXT("s47.town.Witness17Lit"), 1, TEXT("N-49 (d269 picture 05: dark spheres by a lamp post, no light on the ground, no man to be seen): 1 the night-17 witness is lit for the eye: the craft over the pumps is the disc body, larger, its lamps and underside full, a warm light under its belly lighting its hull and the canopy roof; from the moment it shows, its cone stands down onto the pumps at half strength and a cold pool of light lies on the ground round the attendant under the canopy (his shadow in it), full when it takes him. 0: the look as before (the beam only at the taking, no pool, the body as the seed picks it)."));

	TAutoConsoleVariable<int32> CvRefuge29(TEXT("s47.town.Refuge29"), 1, TEXT("N-52 (NETTENE night 29, a refuge with a reason): 1 on night 29, while the marquee's light is up and the player is inside the Plaza cinema, nobody is taken (FS47Taken::Gate, CrewAwayRefuses) and the marquee's three lights hold outside its doors, slow and low, away from the player and never in the marquee's light; they linger before the doors on each pass, and as the player nears the glass they stop before the doors, come in, sink to eye height and brighten. Out before 04:00: normal rules at once, the ring closes 20 m in toward the doors, then rises. 0: the act and the gate exactly as before."));

	// ANKERPUNKTER 3.4, in its order. Road-local metres (x east, z south); Up over what is under the Stage.
	const FDef TownDefs[] = {
		{ EAnchor::GasForecourt, TEXT("town:gas_forecourt"), EType::Horizon, EAct::LightOver,
			-6, 2008, 12, false,               // the diner's lot by the street (S47EventPlaces diner, -6, 2004), across from the gas station
			-10, 16, 2068, 30, 140,            // over the pump canopy between the shop (front x 7983.5, S47FabFactory) and the street (gas, -4)
			17, { 17, 18, 21, 0 }, 22, 26, 0, 20, 4, 1, false,
			TEXT("back to the diner's door, or along the street to the truck"), TEXT("the diner's porch; the parked cars"),
			TEXT("17 the light over the pumps, the man under it; 18 the pale one raking under the canopy; 21 the man at pump 2 with the watch") },
		{ EAnchor::DinerWindow, TEXT("town:diner_window"), EType::Window, EAct::LightSweep,
			-20.45, 2004.6, 3, true,           // in the diner's front aisle by the first window booths (S47MesaDinerV2 plan 4.35, 2.4)
			-9, 2.6, 2005, 8, 40,              // ROUND2: low over the lot 11 m out, on the Seat's straight line through the first window
			                                   // (plan x 1.30-7.40, head 2.35: a light higher than about 3 m over the lot is above the glass)
			17, { 17, 0, 0, 0 }, 22, 26, 2, 20, 4, 1, false,
			TEXT("back from the glass to the counter and the kitchen door"), TEXT("the booths' backs; the counter"),
			TEXT("17 the witness: Marlene in the diner window while the light stands over the pumps") },
		{ EAnchor::ChurchSideDoor, TEXT("town:church_side_door"), EType::Doorway, EAct::DoorFigure,
			28.2, 2095.5, 2, true,             // ROUND2 (shots T1: the back door is behind the altar screen, church_convent.json: the screen at
			                                   // x 10.5-10.8, z +-1.5, the sacristy past the altar wall at 12): the nave's aisle by the altar
			                                   // (church metres 7.2, 0), turned to the altar
			21.6, 0, 2095.5, 6, 16,            // the one doorway seen from the nave: the front door's arch (church metres .6, 0, just inside it)
			11, { 11, 12, 0, 0 }, 22, 27, 0, 20, 1.2, 2, true,
			TEXT("the sacristy's back door past the altar screen, out to the cemetery gate"), TEXT("the altar and its screen; the pews"),
			TEXT("11 the side door unlocked; 12 the tall one in the side door a moment while the others stand heads down") },
		{ EAnchor::ChurchTower, TEXT("town:church_tower"), EType::Sound, EAct::Bell,
			6, 2095.5, 16, false,              // the street before the church (its street front 14, 2095.5)
			21.02, 5.65, 2095.5, 8, 60,        // the bell under the gable over the front door (FS47WeekCaseChurch::Toll, church metres .02, 5.65, 0)
			11, { 11, 0, 0, 0 }, 23, 26, 2, 20, 2, 1, false,
			TEXT("back along the street, or into the truck"), TEXT("the forecourt wall; the houses across the street"),
			TEXT("11 the bell at 23:00, the rope moving behind a locked window, a small shape in the opening") },
		{ EAnchor::PlazaMarquee, TEXT("town:plaza_marquee"), EType::LampEdge, EAct::MarqueeRound,
			6, 2164.5, 14, false,              // Main Street before the Plaza (S47EventPlaces cinema, -9, 2164; its door -15, 2164.6)
			-15.5, 4, 2164.6, 10, 80,          // the marquee over the cinema's door
			22, { 22, 24, 29, 0 }, 22, 28, 1, 20, 3, 1, false,
			TEXT("into the cinema under the marquee, or back along the street"), TEXT("the cinema's lobby; the parked cars"),
			TEXT("22 and 24 the lights go round the Plaza (learnt without words); 29 the cinema is the refuge, the one building with light") },
		{ EAnchor::Room6Window, TEXT("town:room6_window"), EType::Window, EAct::WindowShadow,
			-2, 406, 10, false,                // the highway before the motel (SARO's core: the motel's area)
			-18.95, 1.45, 407.3, 8, 45,        // room 6's window beside its door (SARO -43.15, 705: road -19.15, 405), on the walk's face
			22, { 22, 0, 0, 0 }, 23, 28, 2, 20, 2, 2, true,
			TEXT("on along the highway, or back to the truck on the lot"), TEXT("the truck; the office's corner"),
			TEXT("22 room 6: a shadow too tall glides over the window's edge while the player reads (from the road)") },
	};
	static_assert(UE_ARRAY_COUNT(TownDefs) == int32(EAnchor::Num), "one row per anchor, in order");

	struct FUse { int32 Seed = 0; int32 Night[int32(EAnchor::Num)] = {}; };
	FUse& Uses() { static FUse U; return U; }
	struct FCache
	{
		bool bHave[int32(EAnchor::Num)] = {};
		FAnchor Base[int32(EAnchor::Num)], A[int32(EAnchor::Num)];
	};
	FCache& Cache() { static FCache C; return C; }
	// The registry owns discovery and streaming. Read the weak actor's current transform:
	// moving a target point does not change the visible level signature.
	const FS47AnchorEntry* LivePoint(FName Kind, FName Id, FVector& Road)
	{
		static const FName Town(TEXT("town"));
		const FS47AnchorEntry* Entry = FS47AnchorRegistry::Get().Find(Town, Kind, Id);
		if (!Entry || Entry->Source != S47AnchorRegistry::ESource::LiveActor) return nullptr;
		const AActor* Actor = Entry->Actor.Get();
		if (!Actor || Actor->IsActorBeingDestroyed() || !Actor->GetLevel() || !Actor->GetLevel()->bIsVisible || !Actor->GetRootComponent()) return nullptr;
		const FVector World = Actor->GetActorLocation();
		if (World.ContainsNaN()) return nullptr;
		Road = FS47AnchorRegistry::SceneThreeToArea(Town, Id, FS47AnchorRegistry::WorldUEToThree(World));
		return Entry;
	}
	const TCHAR* Placement(const FAnchor& Anchor)
	{
		if (Anchor.bLiveSeat && Anchor.bLiveStage) return TEXT("live Seat and Stage");
		if (Anchor.bLiveSeat) return TEXT("live Seat");
		if (Anchor.bLiveStage) return TEXT("live Stage");
		return Anchor.bFromMarks ? TEXT("from the marks") : TEXT("the town's own geometry");
	}
	bool& TestOffFlag() { static bool b = false; return b; }

	enum class EPhase : uint8 { None, Pending, Shown, Going };
	struct FAct
	{
		EAnchor Kind = EAnchor::GasForecourt;
		EPhase Phase = EPhase::None;
		int32 Night = 0;
		double Age = 0, OnSeatFor = 0, GoAge = 0, Glide = -1, ArcDeg = 0, ArcDir = 1, BellIn = 0, RingR = -1;
		int32 BellLeft = 0;
		FVector Stage = FVector::ZeroVector, Seat = FVector::ZeroVector, Normal = FVector(0, 0, 1);
		FVector Drawn = FVector::ZeroVector; // where its body or light is now
		FWait W;
		S47Gaze::FWatcher Gaze;
		TUniquePtr<FS47Group> G;
		TArray<FS47Node*> Lights;
		TArray<UMaterialInstanceDynamic*> Glows;
		TWeakObjectPtr<UPointLightComponent> Lamp;
		FS47Node* Body = nullptr;
		// ROUND2
		TUniquePtr<FS47CraftBody> Craft;             // the gas forecourt's body (s47.craft.Bodies), its own lamps
		TWeakObjectPtr<UPointLightComponent> Rim;    // the light behind a figure, so its edge reads
		TWeakObjectPtr<US47Motel> Motel; bool bRoom6Lit = false, bRoom6Was = false; // room 6's window lit while the shadow stands
		double GlideHalf = GlideM, ShadowH = 1.25;   // room 6's window measured: half its width, its height
		// N-17 (s47.town.Witness17): the attendant under the light on night 17
		bool bWitness = false, bTaken = false;
		double TakeAge = -1, SeenAtTake = 0;
		FVector ManFeet = FVector::ZeroVector;
		TUniquePtr<FS47FxUfoLift> Beam;
		// N-49: F10 asked for it (shows at once, the loud book not asked or spent); s47.town.Witness17Lit's pool under the canopy and the
		// warm light under the craft's belly
		bool bForced = false;
		TWeakObjectPtr<UPointLightComponent> Pool;
		TWeakObjectPtr<USpotLightComponent> Belly; // (review: a short spot aimed up at the hull, never into the canopy or the shop)
		// N-52 (s47.town.Refuge29): night 29's hold outside the cinema's doors, and the closing in once the player steps out
		bool bHold = false, bClosing = false, bLeanSaid = false, bHeldLook = false; // (bHeldLook: once held, its look to the end, rising too)
		double HoldBase = 0, HoldUp = -1, Lean = 0, CloseAge = 0;
		FVector HoldAway = FVector::ZeroVector; // the player's feet inside (the ring keeps to the far side of the doors from them)
	};
	FAct& Act() { static FAct A; return A; }
	struct FSession
	{
		bool bSaid[int32(EAnchor::Num)] = {};
		int32 RefusedNight[int32(EAnchor::Num)] = {};
		int32 YieldNight[int32(EAnchor::Num)] = {};
		TWeakObjectPtr<UPointLightComponent> Refuge;
		double IndoorsAt = -1e9; bool bIndoors = false; // (review: the trace up asked at most once a second)
		int32 ForceNight = 0;       // (review: the night F10 asked on; another night drops the ask)
		bool bInRefuge = false; double RefugeOutFor = 0; // N-52: the refuge as StepFrame found it (the gate reads it), the out's hold so far
		int32 ReturnsNight = 0, Returns = 0; bool bReturnsSaid = false; // N-52: the act's returns for the hold this night
		bool bForceWitness = false; // N-49: F10 asked for the witness; the gas forecourt's next act begins on the Seat whatever its rest and the book
	};
	FSession& Session() { static FSession S; return S; }
	bool IndoorsNow(US47Main* M)
	{
		FSession& S = Session();
		const double Now = FPlatformTime::Seconds();
		if (Now - S.IndoorsAt >= 1.) { S.IndoorsAt = Now; S.bIndoors = M && M->Player && S47FarmAnchors::IndoorsAt(M, FVector(M->Player->Pos.X, M->Player->FloorY, M->Player->Pos.Z)); }
		return S.bIndoors;
	}
	double BearingDeg(const FVector& From, const FVector& To)
	{
		const FVector2D D(To.X - From.X, To.Z - From.Z);
		return D.IsNearlyZero() ? 0. : FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X));
	}
	// (review) never shown with the player nearer its Stage than SeeMin (road-local, flat)
	bool FarEnough(const FAnchor& A, const FDef& D, double Rx, double Rz) { return FVector2D::Distance(FVector2D(Rx, Rz), FVector2D(A.StageX, A.StageZ)) >= D.SeeMin; }
	bool ChurchAnchor(EAnchor K) { return K == EAnchor::ChurchSideDoor || K == EAnchor::ChurchTower; }

	double HourOf(double Clock) { return FMath::Fmod(FMath::Max(0., Clock), 86400.) / 3600.; }
	int32 NightNow(US47Main* M) { return FS47FreeformSession::NightOf(M->Freeform->Clock()); }
	FString LegOf(EAnchor A, US47Main* M)
	{
		const FString Area = M && M->Web ? M->Web->Area() : FString();
		if (A == EAnchor::Room6Window) return TEXT("saro");
		return Area == TEXT("diner") ? FString(TEXT("diner")) : FString(TEXT("road"));
	}
	// (review: the marquee's Stage over the ground before its door, not over the cinema's roof)
	bool LowStage(EAct A) { return A != EAct::LightOver; }

	// The height of what is under (X, Z): a trace straight down from FromY to 80 m under it, the first visible part shown in this area;
	// FallbackY when nothing is met (bHit false).
	double GroundAt(US47Main* M, double X, double Z, double FromY, double FallbackY, bool& bHit)
	{
		bHit = false;
		UWorld* World = M && M->Web ? M->Web->GetWorld() : nullptr;
		if (!World) return FallbackY;
		FCollisionQueryParams Q(SCENE_QUERY_STAT(S47TownAnchorGround), true);
		if (M->Player) Q.AddIgnoredActor(M->Player);
		const FVector From = S47Three::ToUE(FVector(X, FromY, Z)), To = S47Three::ToUE(FVector(X, FromY - 80., Z));
		for (int32 K = 0; K < 8; ++K)
		{
			FHitResult Hit;
			if (!World->LineTraceSingleByChannel(Hit, From, To, ECC_Visibility, Q)) return FallbackY;
			UPrimitiveComponent* C = Hit.GetComponent();
			if (!C || (C->IsVisible() && !C->bHiddenInGame && !M->Web->OutOfArea(C))) { bHit = true; return S47Three::ToThree(Hit.ImpactPoint).Y; }
			Q.AddIgnoredComponent(C);
		}
		return FallbackY;
	}
	// The Stage in the area shown: a light's Up over what is under it from high (a roof, the canopy); the rest over the floor or ground
	// a metre toward the Seat (a wall's foot, a doorway's sill), measured from just over the player's own floor.
	bool StagePoint(US47Main* M, EAnchor K, FVector& Out, bool* bOutGround = nullptr)
	{
		if (!M || !M->Web || !M->Player) return false;
		const FDef& D = Def(K);
		const FAnchor& A = Get(K);
		const FString Leg = LegOf(K, M);
		const FVector S = S47OpenLand::FromRoad(Leg, A.StageX, A.StageZ), Seat = S47OpenLand::FromRoad(Leg, A.SeatX, A.SeatZ);
		const double Floor = M->Player->FloorY;
		bool bHit = false;
		double Y = Floor;
		if (LowStage(D.Act))
		{
			FVector2D Probe(S.X, S.Z);
			const FVector2D Toward = FVector2D(Seat.X - S.X, Seat.Z - S.Z).GetSafeNormal();
			Probe += Toward;
			Y = GroundAt(M, Probe.X, Probe.Y, Floor + 2.2, Floor, bHit);
			// On a return to the road, the night 29 lamp can be restored while
			// the player's floor is still below the cinema. Retry from the local
			// grade used by Get() for StageUp, keeping the trace below the roof.
			if (!bHit && K == EAnchor::PlazaMarquee)
			{
				const double Grade = S47RoadTerrain::SurfaceY(A.StageX, A.StageZ);
				Y = GroundAt(M, Probe.X, Probe.Y, Grade + 2.2, Grade, bHit);
			}
		}
		else Y = GroundAt(M, S.X, S.Z, Floor + 60., Floor, bHit);
		Out = FVector(S.X, Y + A.StageUp, S.Z);
		if (bOutGround) *bOutGround = bHit;
		return true;
	}

	// ---- the pieces, made in code (FS47Group: the engine's basic shapes, the web world's unlit masters) ----
	UMaterialInstanceDynamic* Glow(FS47Group& G, const FLinearColor& C, double Bright)
	{
		UMaterialInstanceDynamic* Mi = G.Basic(C, TEXT("M_WebGlow"));
		if (Mi) Mi->SetScalarParameterValue(TEXT("Brightness"), float(Bright));
		return Mi;
	}
	// A dark one, built facing -z from the feet (as FS47JacketWalker): long legs, a narrow body, long arms, a small head; two glints.
	FS47Node* Figure(FS47Group& G, FAct& A, double Scale)
	{
		UMaterialInstanceDynamic* Black = G.Basic(FLinearColor(.004f, .004f, .005f));
		FS47Node* B = G.Group(&G.Root(), FVector::ZeroVector, FVector::ZeroVector, FVector(Scale));
		for (int32 K = 0; K < 2; ++K)
		{
			const double Sd = K ? 1 : -1;
			G.Box(B, .11, 1.1, .12, Black, FVector(Sd * .09, .55, 0));
			G.Box(B, .07, .95, .08, Black, FVector(Sd * .25, 1.32, .02), FVector(0, 0, Sd * .06));
		}
		G.Capsule(B, .16, .55, Black, FVector(0, 1.45, 0));
		G.Box(B, .06, .18, .06, Black, FVector(0, 1.98, 0));
		G.Sphere(B, .12, Black, FVector(0, 2.17, -.01), FVector(.9, 1.25, 1));
		if (UMaterialInstanceDynamic* Gl = Glow(G, FLinearColor(1.f, .98f, .95f), 0.))
		{
			A.Glows.Add(Gl);
			for (int32 K = 0; K < 2; ++K)
				if (FS47Node* S = G.Sprite(B, Gl, FVector(K ? .045 : -.045, 2.19, -.12))) G.SpriteSize(S, .035, .035);
		}
		return B;
	}
	FS47Node* Orb(FS47Group& G, FAct& A, double CoreR, double HaloM, const FLinearColor& C)
	{
		FS47Node* N = G.Group(&G.Root());
		G.Sphere(N, CoreR, G.Basic(C * 6.f), FVector::ZeroVector);
		if (UMaterialInstanceDynamic* Gl = Glow(G, C, 0.))
		{
			A.Glows.Add(Gl);
			if (FS47Node* S = G.Sprite(N, Gl, FVector::ZeroVector)) G.SpriteSize(S, HaloM, HaloM);
		}
		A.Lights.Add(N);
		return N;
	}
	// ROUND2 (Tom 3 Dec: no light without a body): a small dark body, a flattened disc and a low dome, a few dim lamps round its rim and a
	// faint glow under it; R its half width. Spun by the caller.
	// ROUND4 bQuiet (the diner's, seen 11 m off through glass): darker, uneven (the dome off its middle, a fin, a sagging lip, a slight
	// tilt), its lamps small dim points of two colours unevenly spaced, one of them out, and only a faint glow under it.
	FS47Node* SmallCraft(FS47Group& G, FAct& A, double R, const FLinearColor& LampC, bool bQuiet = false)
	{
		UMaterialInstanceDynamic* Black = G.Basic(bQuiet ? FLinearColor(.002f, .002f, .0025f) : FLinearColor(.006f, .006f, .008f));
		FS47Node* N = G.Group(&G.Root());
		FS47Node* Hull = bQuiet ? G.Group(N, FVector::ZeroVector, FVector(.07, 0, -.05)) : N;
		G.Sphere(Hull, R, Black, FVector::ZeroVector, FVector(1, .26, bQuiet ? .86 : 1));
		G.Sphere(Hull, R * .42, Black, FVector(bQuiet ? R * .22 : 0, R * .14, bQuiet ? -R * .1 : 0), FVector(1, .7, bQuiet ? .8 : 1));
		if (bQuiet)
		{
			G.Box(Hull, R * .5, R * .12, .05, Black, FVector(-R * .55, R * .12, R * .2), FVector(0, .5, .2)); // a fin
			G.Sphere(Hull, R * .3, Black, FVector(-R * .62, -R * .08, -R * .35), FVector(1.4, .5, 1));        // a sagging lip
		}
		if (UMaterialInstanceDynamic* Gl = Glow(G, LampC, 0.))
		{
			A.Glows.Add(Gl);
			UMaterialInstanceDynamic* Warm = bQuiet ? Glow(G, FLinearColor(1.f, .6f, .3f), 0.) : nullptr;
			if (Warm) A.Glows.Add(Warm);
			static const double Uneven[] = { .3, 1.5, 2.2, 4.1, 5.3 };
			const int32 Count = bQuiet ? 5 : 4;
			for (int32 K = 0; K < Count; ++K)
			{
				if (bQuiet && K == 2) continue; // (one out)
				const double An = bQuiet ? Uneven[K] : K * UE_DOUBLE_HALF_PI + .4;
				const double Size = bQuiet ? R * (K % 2 ? .07 : .1) : R * .35;
				if (FS47Node* S = G.Sprite(Hull, bQuiet && K % 2 ? Warm : Gl, FVector(FMath::Cos(An) * R * 1.01, -R * .05, FMath::Sin(An) * R * 1.01))) G.SpriteSize(S, Size, Size);
			}
		}
		if (UMaterialInstanceDynamic* Gu = Glow(G, FLinearColor(.75f, .82f, 1.f), 0.))
		{
			A.Glows.Add(Gu);
			if (FS47Node* S = G.Sprite(Hull, Gu, FVector(0, -R * .32, 0))) G.SpriteSize(S, R * (bQuiet ? .5 : .9), R * (bQuiet ? .5 : .9));
		}
		A.Lights.Add(N);
		return N;
	}
	UPointLightComponent* MakeLamp(US47Main* M, const FLinearColor& C, double Lumens, double ReachM)
	{
		AS47Web* W = M ? M->Web.Get() : nullptr;
		if (!W) return nullptr;
		UPointLightComponent* L = NewObject<UPointLightComponent>(W);
		L->SetupAttachment(W->GetRootComponent());
		L->SetMobility(EComponentMobility::Movable);
		L->SetIntensityUnits(ELightUnits::Lumens);
		L->SetIntensity(float(Lumens));
		L->SetLightColor(C);
		L->SetAttenuationRadius(float(ReachM * 100.));
		L->SetCastShadows(false);
		L->SetSourceRadius(20.f);
		L->RegisterComponent();
		return L;
	}
	void Drop(TWeakObjectPtr<UPointLightComponent>& L) { if (UPointLightComponent* C = L.Get()) C->DestroyComponent(); L.Reset(); }
	void SetBright(FAct& A, double K)
	{
		for (UMaterialInstanceDynamic* Gl : A.Glows) if (Gl) Gl->SetScalarParameterValue(TEXT("Brightness"), float(FMath::Max(0., K)));
	}
	// The act's look torn down (its line written by the caller).
	void Clear(FAct& A)
	{
		A.Gaze.End();
		Drop(A.Lamp);
		Drop(A.Rim);
		Drop(A.Pool);
		if (USpotLightComponent* C = A.Belly.Get()) C->DestroyComponent();
		A.Belly.Reset();
		if (A.Craft) { A.Craft->Drop(); A.Craft.Reset(); }
		if (A.bRoom6Lit) { if (US47Motel* Mo = A.Motel.Get()) Mo->SetRoom6Light(A.bRoom6Was); A.bRoom6Lit = false; }
		if (A.bWitness) { S47TownDay::HoldAt(TEXT("attendant"), FString()); A.bWitness = false; } // (N-17: back to his day, or gone)
		A.Beam.Reset();
		A.Lights.Reset(); A.Glows.Reset(); A.Body = nullptr;
		A.G.Reset();
		A.Phase = EPhase::None;
	}
	void Toll(US47Main* M, const FVector& At, int32 Var, float When)
	{
		if (!M || !M->Audio) return;
		// (FS47WeekCaseChurch::Toll: a struck iron tone low, and its ring an octave up)
		FS47Sound B; B.Gain = .95f; B.Rate = .42f + .02f * float(Var % 3); B.Lp = 2600.f; B.At = At; B.When = When;
		M->Audio->Sfx(M->Audio->Or(TEXT("metalTap"), TEXT("thudSoft")), B);
		B.Gain = .4f; B.Rate = .84f; B.When = When + .04f;
		M->Audio->Sfx(M->Audio->Or(TEXT("metalTap"), TEXT("thudSoft")), B);
	}

	// The gaze points of what is up now (the scene's terms): a body's feet, waist and head; a light's middle and above and below it.
	int32 Points(const FAct& A, FVector (&Out)[3])
	{
		const FDef& D = Def(A.Kind);
		switch (D.Act)
		{
		case EAct::DoorFigure: Out[0] = A.Drawn + FVector(0, .2, 0); Out[1] = A.Drawn + FVector(0, 1.2, 0); Out[2] = A.Drawn + FVector(0, 2.15, 0); return 3;
		case EAct::Bell: Out[0] = A.Stage; Out[1] = A.Stage + FVector(0, .45, 0); Out[2] = A.Drawn + FVector(0, 1.1, 0); return 3;
		default: Out[0] = A.Drawn; Out[1] = A.Drawn + FVector(0, .5, 0); Out[2] = A.Drawn - FVector(0, .5, 0); return 3;
		}
	}
	S47Gaze::FSight SightOf(US47Main* M, const FVector (&Pts)[3], int32 N, double ConeDeg, double RangeM, bool bNow)
	{
		const AS47Web* Web = M->Web;
		FVector Ue[3];
		for (int32 I = 0; I < N; ++I) Ue[I] = S47Three::ToUE(Pts[I]);
		const FVector Eye = M->Player->EyeUE(), Fwd = M->Player->ForwardUE();
		(void)bNow;
		S47Gaze::FSight S = S47Gaze::Sees(Eye, Fwd, TArrayView<const FVector>(Ue, N), ConeDeg, RangeM * 100.,
			[Web](const FVector& From, const FVector& To) { return S47Gaze::ClearTo(Web, From, To, TArrayView<UPrimitiveComponent* const>(), 80.); });
		S.Dist /= 100.;
		return S;
	}
	const TCHAR* KindOf(EAct A)
	{
		switch (A)
		{
		case EAct::DoorFigure: return TEXT("figure");
		case EAct::Bell: return TEXT("sound");
		case EAct::WindowShadow: return TEXT("shadow");
		default: return TEXT("light");
		}
	}
	// Room 6's window measured in the world: a trace from the eye toward the Stage, a face hit within 4 m of it (its point and normal).
	void FitWindow(US47Main* M, FAct& A)
	{
		A.Normal = FVector(A.Seat.X - A.Stage.X, 0, A.Seat.Z - A.Stage.Z).GetSafeNormal();
		if (A.Normal.IsNearlyZero()) A.Normal = FVector(1, 0, 0);
		UWorld* World = M->Web ? M->Web->GetWorld() : nullptr;
		if (!World || !M->Player) return;
		const FVector Eye = S47Three::ToThree(M->Player->EyeUE());
		const FVector Dir = (A.Stage - Eye).GetSafeNormal();
		FCollisionQueryParams Q(SCENE_QUERY_STAT(S47TownAnchorWindow), true);
		Q.AddIgnoredActor(M->Player);
		for (int32 K = 0; K < 6; ++K)
		{
			FHitResult Hit;
			if (!World->LineTraceSingleByChannel(Hit, S47Three::ToUE(Eye), S47Three::ToUE(A.Stage + Dir * 3.), ECC_Visibility, Q)) return;
			UPrimitiveComponent* C = Hit.GetComponent();
			if (C && (!C->IsVisible() || C->bHiddenInGame || M->Web->OutOfArea(C))) { Q.AddIgnoredComponent(C); continue; }
			const FVector At = S47Three::ToThree(Hit.ImpactPoint);
			if (FVector::Dist(At, A.Stage) > 4.) return;
			const FVector N = S47Three::ToThree(Hit.ImpactPoint + Hit.ImpactNormal * 100.) - At;
			const FVector Flat = FVector(N.X, 0, N.Z).GetSafeNormal();
			if (Flat.IsNearlyZero()) return;
			A.Normal = Flat;
			A.Stage = FVector(At.X, A.Stage.Y, At.Z) + Flat * .03;
			UE_LOG(LogTemp, Display, TEXT("S47: anchor %s: the window's face measured %.1f m from the table's point"), Def(A.Kind).Id, FVector2D::Distance(FVector2D(At.X, At.Z), FVector2D(A.Drawn.X, A.Drawn.Z)));
			return;
		}
	}

	// ROUND2 (shots T1: the shadow could not be seen at 17 m): room 6's window found in the world by its own live material (the one
	// US47Motel::SetRoom6Light lights, world.motel.m.room6Window): its middle, its face toward the Seat, its width and height.
	bool FindRoom6Window(US47Main* M, FAct& A)
	{
		AS47Web* W = M ? M->Web.Get() : nullptr;
		if (!W) return false;
		const FS47Mat Mat = W->Material(TEXT("world.motel.m.room6Window"));
		UMaterialInstanceDynamic* Mid = Mat ? W->SharedMid(Mat.Id) : nullptr;
		if (!Mid) return false;
		TArray<UStaticMeshComponent*> Cs;
		W->GetComponents<UStaticMeshComponent>(Cs);
		for (UStaticMeshComponent* C : Cs)
		{
			if (!C || !C->IsVisible()) continue;
			bool bIt = false;
			for (int32 I = 0; I < C->GetNumMaterials() && !bIt; ++I) bIt = C->GetMaterial(I) == Mid;
			if (!bIt) continue;
			const FBox B = C->Bounds.GetBox();
			const FVector Ext = B.GetExtent();
			const FVector Mid3 = S47Three::ToThree(B.GetCenter());
			FVector N = Ext.X < Ext.Y ? FVector(1, 0, 0) : FVector(0, 0, 1); // (UE x is three's x, UE y three's z)
			if (FVector::DotProduct(N, A.Seat - Mid3) < 0) N = -N;
			A.Normal = N;
			A.Stage = FVector(Mid3.X, Mid3.Y, Mid3.Z) + N * .04;
			A.GlideHalf = FMath::Clamp(FMath::Max(Ext.X, Ext.Y) / 100., .4, 1.2);
			A.ShadowH = FMath::Clamp(Ext.Z / 100. * 2. * 1.05, .8, 1.8);
			UE_LOG(LogTemp, Display, TEXT("S47: anchor %s: room 6's window found by its material, %.1f by %.1f m, %.1f m from the table's point"), Def(A.Kind).Id, A.GlideHalf * 2., Ext.Z / 50.,
				FVector2D::Distance(FVector2D(Mid3.X, Mid3.Z), FVector2D(A.Drawn.X, A.Drawn.Z)));
			return true;
		}
		return false;
	}

	// ---- one act ----
	bool Build(US47Main* M, FAct& A)
	{
		const FDef& D = Def(A.Kind);
		A.G = MakeUnique<FS47Group>(M->Web.Get(), FString::Printf(TEXT("S47TownAnchor_%s"), D.Id + 5));
		FS47Group& G = *A.G;
		const FLinearColor Pale(1.f, .93f, .82f), Cold(.82f, .9f, 1.f);
		switch (D.Act)
		{
		case EAct::LightOver:
			// ROUND2: a body, not a disc of light: the game's own craft body (its lamps, its underside glow, its near lights), small;
			// without s47.craft.Bodies a small dark body of shapes with dim lamps and one shadowed lamp under it
			if (S47CraftBody::On()) A.Craft = MakeUnique<FS47CraftBody>();
			else
			{
				SmallCraft(G, A, 2.4, FLinearColor(1.f, .55f, .22f));
				if (UPointLightComponent* L = MakeLamp(M, Pale, 2500., 30.)) { L->SetCastShadows(true); A.Lamp = L; }
			}
			// N-49 (s47.town.Witness17Lit): the witness's pool round the man under the canopy (shadowed: his shadow in it, never through a
			// wall) and the warm light under the belly that shows the hull; both dark until it shows (Pose)
			if (A.bWitness && S47TownAnchors::Witness17LitOn())
			{
				if (UPointLightComponent* L = MakeLamp(M, FLinearColor(.86f, .92f, 1.f), 0., WitnessPoolReachM)) { L->SetCastShadows(true); L->SetVisibility(false); A.Pool = L; }
				if (AS47Web* Wb = M->Web.Get())
				{
					USpotLightComponent* L = NewObject<USpotLightComponent>(Wb);
					L->SetupAttachment(Wb->GetRootComponent());
					L->SetMobility(EComponentMobility::Movable);
					L->SetIntensityUnits(ELightUnits::Lumens);
					L->SetIntensity(0.f);
					L->SetLightColor(FLinearColor(1.f, .62f, .3f));
					L->SetAttenuationRadius(float(WitnessBellyReachM * 100.));
					L->SetInnerConeAngle(25.f); L->SetOuterConeAngle(42.f);
					L->SetCastShadows(false);
					L->SetSourceRadius(20.f);
					L->SetVisibility(false);
					L->RegisterComponent();
					A.Belly = L;
				}
			}
			break;
		case EAct::LightSweep:
			// ROUND3 (shots T2: a white blob that blew out the window): a small dark body on the lot with dim cold lamps, and one dim cold
			// lamp under it (shadowed), so it reads as a thing out there at the Seat's eye height through the glass
			SmallCraft(G, A, 1.2, Cold, true); // (ROUND4: darker, uneven, its lamps small dim points, not a toy saucer)
			if (UPointLightComponent* L = MakeLamp(M, Cold, 1200., 14.)) { L->SetCastShadows(true); A.Lamp = L; }
			break;
		case EAct::MarqueeRound:
			// ROUND2: small dark bodies with a few dim lamps, not glowing balls
			for (int32 I = 0; I < 3; ++I) SmallCraft(G, A, I == 0 ? 1.1 : .8, I == 0 ? FLinearColor(1.f, .55f, .22f) : Cold);
			// (review: on night 29 the cinema is the refuge: the ring is only its glowing dots, no lamp that could reach inside; on the
			// other nights its lamp casts shadows, so it never lights a room through a wall)
			if (A.Night != RefugeNight)
				if (UPointLightComponent* L = MakeLamp(M, Pale, 1800., 18.)) { L->SetCastShadows(true); A.Lamp = L; }
			break;
		case EAct::DoorFigure:
			A.Body = Figure(G, A, 1.08); // (2.35 m: the tall one)
			// ROUND2: the arch behind it lit low and warm (the door's own lamp's colour), so it stands black against the lit wood
			if (UPointLightComponent* L = MakeLamp(M, FLinearColor(1.f, .76f, .5f), 160., 2.6)) { L->SetCastShadows(true); A.Rim = L; }
			break;
		case EAct::Bell:
			A.Body = Figure(G, A, .78);  // (ROUND3: about 1.8 m in the opening; .4 was hardly seen, .62 read but small)
			// backlit: a cold light just behind it in the opening (moonlight through the gable), so its edge reads against the bell
			if (UPointLightComponent* L = MakeLamp(M, FLinearColor(.7f, .8f, 1.f), 700., 3.6)) A.Rim = L;
			break;
		case EAct::WindowShadow:
		{
			UMaterialInstanceDynamic* Black = G.Basic(FLinearColor(.003f, .003f, .004f));
			A.Body = G.Group(&G.Root());
			// the shoulders and the body, filling the window's height; the head out of the frame above it (too tall for it)
			// (ROUND2: as high as the window measured, its head still out of the frame)
			// (ROUND3: thin boxes, seen from either side, and broader: the body .7 m, the shoulders .9 m)
			// (ROUND4, shots T3: a blocky T): a tall person in thin boxes, scaled to the window: a narrow chest tapering to the waist, sloping
			// shoulders, long thin arms a little off true, a neck and a head tipped a little, its crown at the window's top edge (too tall
			// for it); a few small pieces break the edges
			const double Sc = A.ShadowH / 1.26;
			const auto Bx = [&](double W, double H, double X, double Y, double Roll) { G.Box(A.Body, W * Sc, H * Sc, .02, Black, FVector(X * Sc, Y * Sc, 0), FVector(0, 0, Roll)); };
			Bx(.42, .5, 0, -.08, 0);          // chest
			Bx(.34, .42, .01, -.5, .02);      // waist and hips, a little off true
			Bx(.27, .09, -.19, .13, .42);     // the shoulders, sloping
			Bx(.27, .09, .19, .12, -.40);
			Bx(.085, .66, -.29, -.22, .07);   // the arms, long, hanging
			Bx(.08, .62, .285, -.25, -.05);
			Bx(.1, .12, 0, .26, .03);         // the neck
			Bx(.2, .27, .01, .44, .08);       // the head, tipped
			Bx(.06, .1, -.11, .5, .3);        // its edges uneven: the back of the head, a shoulder, a hand
			Bx(.05, .08, .23, .1, -.6);
			Bx(.07, .1, -.32, -.58, .2);
			break;
		}
		}
		G.AddToScene();
		return true;
	}

	// N-17: the craft's own beam (FS47FxUfoLift: its cone, the dust in it, the kick on the ground) from the light down onto the attendant
	void WitnessBeamFrame(US47Main* M, FAct& A, const FVector& At, double MinK = 0)
	{
		const double K = FMath::Max(WitnessBeam(A.TakeAge), MinK); // (N-49: MinK, its cone at half from the moment it shows)
		AS47Web* W = M ? M->Web.Get() : nullptr;
		if (K <= .001 || !W || !M->Player) { if (A.Beam) A.Beam->Hide(); return; }
		if (!A.Beam) A.Beam = MakeUnique<FS47FxUfoLift>();
		if (!A.Beam->Build(W)) return;
		FS47FxUfoLift::FFrame L;
		L.BellyUE = S47Three::ToUE(At - FVector(0, 1.2, 0)); L.GroundUE = S47Three::ToUE(A.ManFeet); L.EyeUE = M->Player->EyeUE();
		L.WidthM = 9; L.RadiusM = 2.2; L.OuterDeg = 8; L.Opacity = K; L.Beam = K; L.NearWhite = .85; L.Seconds = A.Age;
		L.Light = FLinearColor(.88f, .93f, 1.f); L.Lamp = FLinearColor(1.f, .55f, .22f);
		L.bFog = W->GetGraphicsSettings().Fog > 0;
		L.Tier = S47FxPass::TierOf(FString(), W->GetGraphicsSettings().Effects, W->GetGraphicsSettings().Detail);
		A.Beam->Frame(L);
	}
	// N-17: on the gas forecourt's night 17, the attendant walked out to the pumps and the light moved over him; else why not (logged).
	void BeginWitness(US47Main* M, FS47FreeformSession& F, FAct& A)
	{
		FString Other; bool bHe = false;
		if (F.Townsfolk.IsValid())
			for (const FString& Who : FS47Townsfolk::People())
				if (F.Townsfolk->Away(Who)) { if (Who == TEXT("attendant")) bHe = true; else if (Other.IsEmpty()) Other = Who; }
		const int32 Big = BigWeekThreeOf(F);
		const EWitness W = WitnessFor(Witness17On() && F.Townsfolk.IsValid(), A.Kind, A.Night, bHe, !Other.IsEmpty(), Big);
		if (W == EWitness::Off || W == EWitness::NotTonight) return;
		if (W != EWitness::Ready)
		{
			UE_LOG(LogTemp, Display, TEXT("S47: town anchor gas_forecourt: witness17: only the light (%s)"),
				W == EWitness::HeGone ? TEXT("the attendant is already gone") : W == EWitness::NoCase ? *FString::Printf(TEXT("week three's big night is %d: gone day 17, back day 19 would leave the week-three case no night"), Big)
				: *FString::Printf(TEXT("%s is already gone in town; Vanish refuses a second"), *Other));
			return;
		}
		const S47TownDay::FSpot* Pumps = S47TownDay::Spot(TEXT("gas.pumps"));
		if (!Pumps || !S47TownDay::Active()) { UE_LOG(LogTemp, Display, TEXT("S47: town anchor gas_forecourt: witness17: only the light (no town day to walk him out)")); return; }
		A.bWitness = true;
		const FString Was = S47TownDay::SpotNow(TEXT("attendant"));
		S47TownDay::HoldAt(TEXT("attendant"), TEXT("gas.pumps"));
		// the light over his spot, lower than the act's own (its Up over the canopy, or the ground there)
		bool bHit = false;
		const double Under = GroundAt(M, Pumps->X, Pumps->Z, M->Player->FloorY + 60., A.Stage.Y - Def(A.Kind).StageUp, bHit);
		A.Stage = FVector(Pumps->X, Under + WitnessUpM, Pumps->Z);
		A.ManFeet = FVector(Pumps->X, S47TownDay::GroundHeight(M, Pumps->X, Pumps->Z), Pumps->Z);
		UE_LOG(LogTemp, Display, TEXT("S47: town anchor gas_forecourt: witness17: the attendant walks out from %s to the pumps; the light over him %.1f m up (%s under it)"),
			Was.IsEmpty() ? TEXT("his day") : *Was, A.Stage.Y - A.ManFeet.Y, bHit ? TEXT("the canopy found") : TEXT("nothing found"));
	}
	// N-17: shown, the witness's own wait (instead of the act's): seen WitnessSeenS with him at the pumps, it takes him; unseen at WaitS, or
	// he never reached the pumps, it goes as before. Taking: the sink, the vacuum, the beam, Vanish at the full beam, then up.
	void StepWitness(US47Main* M, FS47FreeformSession& F, FAct& A, const FDef& D, double Dt)
	{
		if (A.TakeAge < 0)
		{
			A.W.Wait += Dt;
			FVector2D At;
			const bool bThere = S47TownDay::StandsAt(TEXT("attendant"), TEXT("gas.pumps"), &At);
			if (A.Gaze.Secs >= WitnessSeenS && bThere)
			{
				A.ManFeet = FVector(At.X, S47TownDay::GroundHeight(M, At.X, At.Y), At.Y);
				A.TakeAge = 0; A.SeenAtTake = A.Gaze.Secs;
				if (M->Audio) M->Audio->Vacuum(float(WitnessSinkS + .3));
				UE_LOG(LogTemp, Display, TEXT("S47: town anchor gas_forecourt: witness17: the light sinks over the attendant at the pumps (seen %.1fs, %.0f m off)"), A.Gaze.Secs,
					FVector::Dist(S47Three::ToThree(M->Player->EyeUE()), A.ManFeet));
				return;
			}
			const bool bUnseen = A.Gaze.Secs < S47Gaze::SeenSecs && A.W.Wait >= D.WaitS;
			if (bUnseen || A.W.Wait >= D.WaitS + WitnessWalkS)
			{
				A.Phase = EPhase::Going; A.GoAge = 0;
				UE_LOG(LogTemp, Display, TEXT("S47: anchor %s: goes (%s after %.1f s); witness17: the attendant not taken, back to his day"), D.Id,
					bUnseen ? TEXT("the wait is over, not seen") : TEXT("he never stood at the pumps while it was seen"), A.W.Wait);
			}
			return;
		}
		A.TakeAge += Dt;
		if (!A.bTaken && A.TakeAge >= WitnessSinkS)
		{
			A.bTaken = true;
			const bool bGone = F.Townsfolk.IsValid() && F.Townsfolk->Vanish(TEXT("attendant"), TEXT("gas"), WitnessBack, WitnessNight, true);
			if (bGone) { UE_LOG(LogTemp, Display, TEXT("S47: town anchor gas_forecourt: the attendant under the light, taken (seen %.1fs from the diner's lot)"), A.SeenAtTake); }
			else { UE_LOG(LogTemp, Display, TEXT("S47: town anchor gas_forecourt: witness17: Vanish refused at the last (somebody gone meanwhile): he stays under the light")); }
		}
		if (A.TakeAge >= WitnessTakeS)
		{
			A.Phase = EPhase::Going; A.GoAge = 0;
			UE_LOG(LogTemp, Display, TEXT("S47: anchor %s: goes (it took the attendant; straight up)"), D.Id);
		}
	}

	void Pose(US47Main* M, FAct& A, double Dt)
	{
		if (!A.G) return;
		const FDef& D = Def(A.Kind);
		FS47Group& G = *A.G;
		const double Breath = .85 + .15 * FMath::Sin(A.Age * 1.7) * FMath::Sin(A.Age * .43 + 1.);
		const double In = FMath::Clamp(A.Age / 2., 0., 1.);           // lights come up over two seconds
		const double Out = A.Phase == EPhase::Going ? FMath::Clamp(1. - A.GoAge / GoS, 0., 1.) : 1.;
		const FVector Feet(M->Player->Pos.X, M->Player->FloorY, M->Player->Pos.Z);
		switch (D.Act)
		{
		case EAct::LightOver:
		case EAct::LightSweep:
		{
			FVector At = A.Stage + FVector(0, .35 * FMath::Sin(A.Age * .6), 0);
			// N-17: taking the attendant, it sinks over him
			if (A.TakeAge >= 0) At.Y -= WitnessSinkM * FMath::SmoothStep(0., 1., FMath::Min(A.TakeAge, WitnessSinkS) / WitnessSinkS);
			if (A.Phase == EPhase::Going)
				At += D.Act == EAct::LightOver ? FVector(0, 12. * A.GoAge * A.GoAge, 0) : FVector(0, 4. * A.GoAge, 10. * A.GoAge);
			A.Drawn = At;
			G.Root().Position = At;
			if (A.Lights.Num()) { A.Lights[0]->Rotation = FVector(0, A.Age * .35, 0); A.Lights[0]->Apply(); }
			G.Root().Apply();
			const bool bLit = A.bWitness && Witness17LitOn(); // N-49
			if (A.Craft)
			{
				FS47CraftBody::FFrame Bf;
				Bf.CentreUE = S47Three::ToUE(At); Bf.ForwardUE = FVector(1, 0, 0); Bf.SizeM = bLit ? WitnessCraftM : 9; Bf.Seconds = A.Age;
				Bf.Opacity = In * Out; Bf.Glow = (bLit ? 1. : .55) * Breath; Bf.BankDeg = 2. * FMath::Sin(A.Age * .3); Bf.LiftK = .3;
				A.Craft->Show(M->Web.Get(), bLit ? WitnessCraftSeed(uint32(A.Night)) : uint32(A.Night) * 7919u + 17u, Bf);
			}
			SetBright(A, (D.Act == EAct::LightOver ? 1.2 : .9) * Breath * In * Out);
			if (bLit)
			{
				// its cone down onto the pumps at half from the moment it shows, full fast at the taking (WitnessLitBeam), the pool round him,
				// the hull lit; an unseen act going fades them with it (review: no snap)
				const double PoolK = (A.TakeAge < 0 ? WitnessLitBeam(-1.) * In : WitnessLitBeam(A.TakeAge)) * Out;
				WitnessBeamFrame(M, A, At, PoolK);
				if (UPointLightComponent* L = A.Pool.Get())
				{
					L->SetWorldLocation(S47Three::ToUE(A.ManFeet + FVector(0, WitnessPoolUpM, 0)));
					L->SetIntensity(float(WitnessPoolLm * PoolK * (.9 + .1 * Breath))); // (half while it hangs there, full at the taking)
					L->SetVisibility(PoolK > .01);
				}
				if (USpotLightComponent* L = A.Belly.Get())
				{
					L->SetWorldLocationAndRotation(S47Three::ToUE(At - FVector(0, 2.2, 0)), FRotator(90., 0., 0.)); // (straight up at the belly)
					L->SetIntensity(float(WitnessBellyLm * Breath * In * Out));
					L->SetVisibility(In * Out > .01);
				}
			}
			else
			{
				// (review: s47.town.Witness17Lit set to 0 mid-act: its pool, belly light and held cone go dark)
				if (UPointLightComponent* L = A.Pool.Get()) L->SetVisibility(false);
				if (USpotLightComponent* L = A.Belly.Get()) L->SetVisibility(false);
				if (A.TakeAge >= 0) WitnessBeamFrame(M, A, At);
				else if (A.Beam) A.Beam->Hide();
			}
			if (UPointLightComponent* L = A.Lamp.Get()) { L->SetWorldLocation(S47Three::ToUE(At - FVector(0, 1., 0))); L->SetIntensity(float((D.Act == EAct::LightOver ? 2500. : 1200.) * Breath * In * Out)); }
			break;
		}
		case EAct::MarqueeRound:
		{
			// N-52 (s47.town.Refuge29): held outside the cinema's doors while the player is inside; stepped out, closing in on the doors
			if (A.bHeldLook)
			{
				const FVector2D FromAway(A.Stage.X - A.HoldAway.X, A.Stage.Z - A.HoldAway.Z);
				const double Target = FromAway.Size() > .3 ? FMath::RadiansToDegrees(FMath::Atan2(FromAway.Y, FromAway.X)) : A.HoldBase;
				const double Turn = FMath::FindDeltaAngleDegrees(A.HoldBase, Target);
				A.HoldBase += FMath::Clamp(Turn, -HoldTurnDegPerS * Dt, HoldTurnDegPerS * Dt);
				const bool bRound = FMath::Abs(Turn) > 30; // (still coming round the building: high, over its roof)
				const double ToDoor = FVector2D::Distance(FVector2D(Feet.X, Feet.Z), FVector2D(A.Stage.X, A.Stage.Z));
				const double LeanWant = A.bHold && !bRound ? RefugeLean(ToDoor) : 0.;
				A.Lean += (LeanWant - A.Lean) * FMath::Min(1., Dt * (LeanWant > A.Lean ? 2.5 : 1.));
				// the arc: slow, lingering in the band before the doors; attended, drawn to the doors' middle and still
				const double Linger = .25 + .75 * FMath::SmoothStep(0., HoldLingerDeg, FMath::Abs(A.ArcDeg));
				A.ArcDeg += A.ArcDir * HoldArcDegPerS * Linger * (1. - A.Lean) * Dt;
				if (A.ArcDeg > HoldArcDeg) A.ArcDir = -1; // (turned back, never snapped: the round's arc is wider than the hold's)
				if (A.ArcDeg < -HoldArcDeg) A.ArcDir = 1;
				A.ArcDeg -= A.ArcDeg * FMath::Min(1., Dt * 1.2 * A.Lean);
				const double Want = A.bClosing ? CloseRadius(HoldRadius(0.)) : HoldRadius(A.Lean);
				if (A.RingR < 0) A.RingR = Want;
				A.RingR += (Want - A.RingR) * FMath::Min(1., Dt * (Want > A.RingR ? 3. : A.bClosing ? .6 : 1.));
				const double UpWant = bRound ? RingUpM : A.bClosing ? CloseUpM : FMath::Lerp(HoldUpM, HoldUpNearM, A.Lean);
				if (A.HoldUp < 0) A.HoldUp = UpWant;
				A.HoldUp += (UpWant - A.HoldUp) * FMath::Min(1., Dt * .8);
				const double Ground = A.Stage.Y - Def(A.Kind).StageUp;
				for (int32 I = 0; I < A.Lights.Num(); ++I)
				{
					FVector At = RingAtBearing(A.Stage, A.HoldBase, A.ArcDeg, I, A.Lights.Num(), A.RingR, Ground + A.HoldUp + .25 * (1. - A.Lean) * FMath::Sin(A.Age * .9 + I));
					if (A.Phase == EPhase::Going) At.Y += 8. * A.GoAge * A.GoAge;
					A.Lights[I]->Position = At; A.Lights[I]->Rotation = FVector(0, A.Age * .5 + I, 0); A.Lights[I]->Apply();
					if (I == 0) A.Drawn = At;
				}
				// attended, brighter and steadier (the breath held); closing, bright
				const double Lift = A.bClosing ? 1.6 : 1. + HoldBrightK * A.Lean;
				SetBright(A, 1.1 * FMath::Lerp(Breath, 1., A.Lean) * Lift * In * Out);
				break;
			}
			// round behind the marquee at the edge of its light, ping-pong over the far side; never nearer than RefugeM to it, nor to a
			// player standing in its light (the ring widens)
			A.ArcDeg += A.ArcDir * ArcDegPerS * Dt;
			if (A.ArcDeg > 70) { A.ArcDeg = 70; A.ArcDir = -1; }
			if (A.ArcDeg < -70) { A.ArcDeg = -70; A.ArcDir = 1; }
			const double ToPlayer = FVector2D::Distance(FVector2D(Feet.X, Feet.Z), FVector2D(A.Stage.X, A.Stage.Z));
			const double Want = ToPlayer <= RefugeLightM ? FMath::Max(RingM, ToPlayer + RefugeM + 1.) : RingM;
			// (review: eased, never a jump; outward quicker than back in)
			if (A.RingR < 0) A.RingR = Want;
			A.RingR += (Want - A.RingR) * FMath::Min(1., Dt * (Want > A.RingR ? 3. : 1.));
			const double Radius = A.RingR;
			const double UpY = A.Stage.Y - Def(A.Kind).StageUp + RingUpM;
			for (int32 I = 0; I < A.Lights.Num(); ++I)
			{
				FVector At = RingAt(A.Stage, A.Seat, A.ArcDeg, I, A.Lights.Num(), Radius, UpY + .4 * FMath::Sin(A.Age * .9 + I));
				if (A.Phase == EPhase::Going) At.Y += 8. * A.GoAge * A.GoAge;
				A.Lights[I]->Position = At; A.Lights[I]->Rotation = FVector(0, A.Age * .5 + I, 0); A.Lights[I]->Apply();
				if (I == 0) A.Drawn = At;
			}
			SetBright(A, 1.1 * Breath * In * Out);
			if (UPointLightComponent* L = A.Lamp.Get()) { L->SetWorldLocation(S47Three::ToUE(A.Drawn - FVector(0, .6, 0))); L->SetIntensity(float(1800. * Breath * In * Out)); }
			break;
		}
		case EAct::DoorFigure:
		case EAct::Bell:
		{
			const FVector ToSeat = FVector(A.Seat.X - A.Stage.X, 0, A.Seat.Z - A.Stage.Z).GetSafeNormal();
			// (ROUND2: the bell's shape a little in front of the bell, toward the street, so the bell does not hide it)
			FVector At = D.Act == EAct::Bell ? A.Stage - FVector(0, .95, 0) + ToSeat * .35 : A.Stage;
			if (D.Act == EAct::Bell && A.Phase == EPhase::Going) At.Y -= FMath::Min(1.5, A.GoAge * 2.5);
			A.Drawn = At;
			if (UPointLightComponent* L = A.Rim.Get())
			{
				const bool bBell = D.Act == EAct::Bell;
				L->SetWorldLocation(S47Three::ToUE(At - ToSeat * (bBell ? .55 : .45) + FVector(0, bBell ? .9 : 1.9, 0)));
				L->SetVisibility(A.G->Visible());
			}
			G.Root().Position = At;
			G.Root().Rotation = FVector(0, FMath::Atan2(-(Feet.X - At.X), -(Feet.Z - At.Z)), 0); // (turned to the player)
			G.Root().Apply();
			SetBright(A, D.Act == EAct::Bell ? 1.8 : 1.1);
			break;
		}
		case EAct::WindowShadow:
		{
			const FVector Along(A.Normal.Z, 0, -A.Normal.X);
			// ROUND3 (shots T2: it had glided by before the picture): from the look it stands over the lit window ShadowStandS, a little
			// left of its middle, then glides on across and out past its edge
			const double Hold = -.15 * A.GlideHalf;
			const double K = A.Glide < 0 ? -1. : A.Glide < ShadowStandS ? 0. : FMath::Clamp((A.Glide - ShadowStandS) / GlideS, 0., 1.);
			const double S = A.Glide < ShadowStandS ? Hold : FMath::Lerp(Hold, A.GlideHalf + .45, K);
			A.Drawn = A.Stage + Along * S;
			G.Root().Position = A.Drawn;
			G.Root().Rotation = FVector(0, FMath::Atan2(A.Normal.X, A.Normal.Z), 0);
			G.Root().Apply();
			G.SetVisible(K >= 0 && K < 1);
			break;
		}
		}
	}

	FS47FreeformSession* Live(US47Main* M)
	{
		return M && M->IsFreeform() && M->Freeform.IsValid() && M->Freeform->Active() && M->Web && M->Web->IsLoaded() && M->Player ? M->Freeform.Get() : nullptr;
	}
	bool PlayerRoad(US47Main* M, double& Rx, double& Rz)
	{
		return M && M->Web && M->Player && S47OpenLand::RoadOf(M->Web->Area(), M->Player->Pos.X, M->Player->Pos.Z, Rx, Rz);
	}
	bool ChurchHeld(US47Main* M) { return FS47WeekCaseChurch::Holds(M) || FS47WeekCaseChurch::HoldsPlace(M); }
	void SayResolve(US47Main* M, EAnchor K)
	{
		FSession& S = Session();
		if (S.bSaid[int32(K)]) return;
		S.bSaid[int32(K)] = true;
		const FDef& D = Def(K);
		const FAnchor& A = Get(K);
		FVector St;
		bool bGround = false;
		StagePoint(M, K, St, &bGround);
		const FVector Se = S47OpenLand::FromRoad(LegOf(K, M), A.SeatX, A.SeatZ);
		bool bSeatGround = false;
		const double SeatY = GroundAt(M, Se.X, Se.Z, M->Player->FloorY + (D.bSeatIndoors ? 2.2 : 60.), M->Player->FloorY, bSeatGround);
		UE_LOG(LogTemp, Display, TEXT("S47: anchor %s: Seat road %.1f %.1f r %.0f (%s, ground %s %.2f), Stage road %.1f %.1f, %.2f up (%s %s), %.0f m apart (%s)"),
			D.Id, A.SeatX, A.SeatZ, A.SeatM, D.bSeatIndoors ? TEXT("indoors") : TEXT("out of doors"), bSeatGround ? TEXT("found") : TEXT("MISSING"), SeatY,
			A.StageX, A.StageZ, St.Y, LowStage(D.Act) ? TEXT("floor") : TEXT("under it"), bGround ? TEXT("found") : TEXT("MISSING"),
			FVector2D::Distance(FVector2D(A.SeatX, A.SeatZ), FVector2D(A.StageX, A.StageZ)), Placement(A));
	}

	// The act is over: its line, its look gone.
	void End(US47Main* M, FAct& A, const TCHAR* Why)
	{
		if (A.Phase == EPhase::None) return;
		const FDef& D = Def(A.Kind);
		const bool bShown = A.Phase != EPhase::Pending;
		if (bShown) S47NightTally::End(S47LoudSlots::ESys::Glimpse, D.Id, Why);
		const S47Gaze::EVerdict V = A.Gaze.bActive ? A.Gaze.Verdict() : S47Gaze::EVerdict::Missed;
		// N-17: a taking begun (seen, the sink started) is finished even if the act is cut short (another area, the night's end): he is gone
		if (A.bWitness && A.TakeAge >= 0 && !A.bTaken && M && M->Freeform.IsValid() && M->Freeform->Townsfolk.IsValid())
		{
			A.bTaken = true;
			if (M->Freeform->Townsfolk->Vanish(TEXT("attendant"), TEXT("gas"), WitnessBack, WitnessNight, true))
			{ UE_LOG(LogTemp, Display, TEXT("S47: town anchor gas_forecourt: the attendant under the light, taken as it was cut short (seen %.1fs from the diner's lot)"), A.SeenAtTake); }
		}
		UE_LOG(LogTemp, Display, TEXT("S47: anchor %s: over (%s; %s after %.1f s%s)"), D.Id, Why, bShown ? S47Gaze::VerdictName(V) : TEXT("never shown"), A.Age,
			A.Kind == EAnchor::PlazaMarquee && A.Night == RefugeNight ? TEXT("; the marquee's light stays up") : TEXT(""));
		(void)M;
		Clear(A);
	}
}

bool S47TownAnchors::On() { return !S47TownAnchorsLocal::TestOffFlag() && S47TownAnchorsLocal::CvAnchorTown.GetValueOnGameThread() != 0; }
void S47TownAnchors::TestOff(bool bOff) { S47TownAnchorsLocal::TestOffFlag() = bOff; }

bool S47TownAnchors::Witness17On() { return S47TownAnchorsLocal::CvWitness17.GetValueOnGameThread() != 0; }
bool S47TownAnchors::Witness17LitOn() { return S47TownAnchorsLocal::CvWitness17Lit.GetValueOnGameThread() != 0; }

uint32 S47TownAnchors::WitnessCraftSeed(uint32 Night)
{
	// (the disc: a craft over him, never the cluster's spheres that read as a lamp post's globes; the first seed from the night's that picks it)
	const uint32 Base = Night * 7919u + 17u;
	for (uint32 I = 0; I < 64; ++I) if (S47CraftBody::Pick(Base + I * 131u) == S47CraftBody::EKind::Disc) return Base + I * 131u;
	return Base;
}

bool S47TownAnchors::DevWitness(US47Main* M, FString& OutWhy)
{
	using namespace S47TownAnchorsLocal;
	FS47FreeformSession* F = Live(M);
	if (!F) { OutWhy = TEXT("no Freeform game"); return false; }
	if (!On() || !Witness17On()) { OutWhy = TEXT("s47.town.Witness17 or s47.anchor.Town is 0: only the light, or nothing"); return false; }
	const int32 Night = NightNow(M);
	if (Night != WitnessNight) { OutWhy = FString::Printf(TEXT("this game is on night %d: the witness plays only on night %d"), Night, WitnessNight); return false; }
	if (!OpenOn(Def(EAnchor::GasForecourt), Night, HourOf(F->Clock()))) { OutWhy = TEXT("not its hours (22:00 to 02:00)"); return false; }
	if (!F->Townsfolk.IsValid()) { OutWhy = TEXT("no townsfolk in this game"); return false; }
	FAct& A = Act();
	// the night's own act is the moment already: on the gas forecourt, the witness, not yet taking or gone: it is F10's now (shows at once)
	if (A.Phase != EPhase::None && A.Kind == EAnchor::GasForecourt && A.bWitness && A.TakeAge < 0 && A.Phase != EPhase::Going)
	{
		A.bForced = true;
		UE_LOG(LogTemp, Display, TEXT("S47: town anchor gas_forecourt: witness17: F10 takes the night's own act (%s)"), A.Phase == EPhase::Pending ? TEXT("waiting to show") : TEXT("shown"));
		return true;
	}
	if (A.Phase != EPhase::None) End(M, A, TEXT("F10 asks for the witness again"));
	// a second F10 the same night: the forecourt given back, whoever is gone back (F10 only: the night's own act stays once a night)
	bool bAway = false;
	for (const FString& Who : FS47Townsfolk::People()) bAway |= F->Townsfolk->Away(Who);
	if (bAway) { F->Townsfolk->DevReturnAll(); UE_LOG(LogTemp, Display, TEXT("S47: town anchor gas_forecourt: witness17: F10 brings back whoever was gone, so he can walk out again")); }
	FUse& U = Uses();
	if (U.Seed == F->Seed() && U.Night[int32(EAnchor::GasForecourt)] == Night) U.Night[int32(EAnchor::GasForecourt)] = 0;
	const EWitness W = WitnessFor(true, EAnchor::GasForecourt, Night, false, false, BigWeekThreeOf(*F));
	if (W != EWitness::Ready) { OutWhy = FString::Printf(TEXT("the witness cannot play: %s"), WitnessName(W)); return false; }
	Session().bForceWitness = true;
	Session().ForceNight = Night;
	UE_LOG(LogTemp, Display, TEXT("S47: town anchor gas_forecourt: witness17: F10 asks for it now (the rest and the night's book aside)"));
	return true;
}

bool S47TownAnchors::WitnessView(FVector& OutLight, FVector& OutFeet, double& OutTakeAge)
{
	using namespace S47TownAnchorsLocal;
	const FAct& A = Act();
	if (A.Phase == EPhase::None || A.Kind != EAnchor::GasForecourt || !A.bWitness) return false;
	OutLight = A.Phase == EPhase::Pending ? A.Stage : A.Drawn;
	OutFeet = A.ManFeet;
	OutTakeAge = A.Phase == EPhase::Pending ? -1. : A.TakeAge;
	return true;
}
const TCHAR* S47TownAnchors::WitnessName(EWitness W)
{
	switch (W)
	{
	case EWitness::Off: return TEXT("off");
	case EWitness::NotTonight: return TEXT("not tonight");
	case EWitness::HeGone: return TEXT("he is already gone");
	case EWitness::OtherGone: return TEXT("somebody else is gone");
	case EWitness::NoCase: return TEXT("week three's big night is on 18: the week-three case would have no night");
	case EWitness::Ready: return TEXT("ready");
	default: return TEXT("?");
	}
}
S47TownAnchors::EWitness S47TownAnchors::WitnessFor(bool bOn, EAnchor A, int32 Night, bool bHeGone, bool bOtherGone, int32 BigNight)
{
	if (!bOn) return EWitness::Off;
	if (A != EAnchor::GasForecourt || Night != WitnessNight) return EWitness::NotTonight;
	if (bHeGone) return EWitness::HeGone;
	if (bOtherGone) return EWitness::OtherGone; // (FS47Townsfolk::Vanish refuses while anyone is gone)
	// (review: never gone with no case to follow; the seed only picks among nights, and gone 17 back 19 leaves at most night 18)
	if (FS47WeekCasePost::PlanNight(0, WitnessNight, WitnessBack, BigNight) <= 0) return EWitness::NoCase;
	return EWitness::Ready;
}
int32 S47TownAnchors::BigWeekThreeOf(const FS47FreeformSession& F)
{
	// (as FS47WeekCasePost::BigWeekThree: still to come, its planned night; come and not yet put by, the night it came)
	const FS47Happenings* H = F.Happenings.Get();
	if (!H) return 0;
	if (H->BigAhead() == FS47WeekCasePost::BigRound) return H->BigPlan().Night;
	if (H->BigAhead() == FS47WeekCasePost::BigRound + 1 && H->BigLatest() > 0) return H->BigLatest();
	return 0;
}
double S47TownAnchors::WitnessLitBeam(double T)
{
	if (!FMath::IsFinite(T)) return 0;
	if (T < 0) return WitnessHoldBeam;
	if (T < WitnessSinkS) return FMath::Max(WitnessBeam(T), WitnessHoldBeam + (1. - WitnessHoldBeam) * FMath::SmoothStep(0., WitnessLitRiseS, T));
	return WitnessBeam(T);
}

double S47TownAnchors::WitnessBeam(double T)
{
	const double A0 = WitnessSinkS * .5, A1 = WitnessSinkS - .3, B0 = WitnessSinkS + .5;
	if (!FMath::IsFinite(T) || T <= A0 || T >= WitnessTakeS) return 0;
	if (T < A1) return (T - A0) / (A1 - A0);
	if (T <= B0) return 1;
	return FMath::Clamp(1. - (T - B0) / (WitnessTakeS - B0), 0., 1.);
}

const TCHAR* S47TownAnchors::TypeName(EType T)
{
	switch (T)
	{
	case EType::Horizon: return TEXT("horizon");
	case EType::Window: return TEXT("window");
	case EType::Doorway: return TEXT("doorway");
	case EType::Sound: return TEXT("sound");
	case EType::LampEdge: return TEXT("lamp edge");
	default: return TEXT("?");
	}
}
const TCHAR* S47TownAnchors::ActName(EAct A)
{
	switch (A)
	{
	case EAct::LightOver: return TEXT("light over");
	case EAct::LightSweep: return TEXT("light outside the glass");
	case EAct::DoorFigure: return TEXT("figure in the doorway");
	case EAct::Bell: return TEXT("bell");
	case EAct::MarqueeRound: return TEXT("lights round the marquee");
	case EAct::WindowShadow: return TEXT("shadow over the window");
	default: return TEXT("?");
	}
}

TArrayView<const S47TownAnchors::FDef> S47TownAnchors::All() { return TArrayView<const FDef>(S47TownAnchorsLocal::TownDefs, int32(EAnchor::Num)); }
const S47TownAnchors::FDef& S47TownAnchors::Def(EAnchor A) { return S47TownAnchorsLocal::TownDefs[FMath::Clamp(int32(A), 0, int32(EAnchor::Num) - 1)]; }
const S47TownAnchors::FDef* S47TownAnchors::Find(const FString& Id)
{
	for (const FDef& D : All()) if (Id == D.Id) return &D;
	return nullptr;
}
bool S47TownAnchors::InArea(EAnchor A, const FString& Area)
{
	if (A == EAnchor::Room6Window) return Area == TEXT("saro") || Area == TEXT("motel");
	return Area == TEXT("road") || Area == TEXT("diner");
}

S47TownAnchors::FAnchor S47TownAnchors::Resolve(EAnchor A, TArrayView<const FS47DirectorMark> Marks)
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
		const FString Rest = Note.Mid(Id.Len());
		if (!Rest.IsEmpty() && (FChar::IsAlnum(Rest[0]) || Rest[0] == TEXT('_'))) continue; // (a longer id is not this one)
		if (K.Kind == TEXT("place"))
		{
			const FS47ScriptPoint& Pt = K.Look.bSet ? K.Look : K.Cam;
			if (!Pt.bSet) continue;
			Out.StageX = Pt.X; Out.StageZ = Pt.Z; Out.StageUp = Pt.Up;
			Out.bFromMarks = true;
		}
		else if (K.Kind == TEXT("view"))
		{
			if (!K.Cam.bSet) continue;
			Out.SeatX = K.Cam.X; Out.SeatZ = K.Cam.Z; Out.SeatM = D.bSeatIndoors ? MarkSeatInM : MarkSeatOutM;
			Out.bFromMarks = true;
		}
	}
	return Out;
}

const S47TownAnchors::FAnchor& S47TownAnchors::Get(EAnchor A)
{
	S47TownAnchorsLocal::FCache& C = S47TownAnchorsLocal::Cache();
	const int32 I = FMath::Clamp(int32(A), 0, int32(EAnchor::Num) - 1);
	if (!C.bHave[I]) { C.Base[I] = Resolve(EAnchor(I), S47DirectorMarks::Known()); C.bHave[I] = true; }
	FAnchor Out = C.Base[I];
	const FDef& D = Def(Out.Kind);
	const FName Id(D.Id + 5); // strip "town:" as in the baked tags
	static const FName Seat(TEXT("seat")), Stage(TEXT("stage"));
	FVector Road;
	if (const FS47AnchorEntry* Live = S47TownAnchorsLocal::LivePoint(Seat, Id, Road))
	{
		Out.bLiveSeat = true;
		Out.SeatX = Road.X; Out.SeatZ = Road.Z;
		if (Live->RadiusM > 0.) Out.SeatM = Live->RadiusM;
	}
	if (S47TownAnchorsLocal::LivePoint(Stage, Id, Road))
	{
		Out.bLiveStage = true;
		Out.StageX = Road.X; Out.StageZ = Road.Z;
		// StagePoint adds the measured floor or canopy. Sample the current relief,
		// including after a mode switch that leaves the same world coordinates.
		const double BaseY = Out.Kind == EAnchor::Room6Window ? S47Geo::MOTEL_AT().Y : S47RoadTerrain::SurfaceY(Road.X, Road.Z);
		Out.StageUp = Road.Y - BaseY;
	}
	if (Out.bLiveSeat && Out.bLiveStage) Out.bFromMarks = false;
	C.A[I] = Out;
	return C.A[I];
}

bool S47TownAnchors::OnSeat(const FAnchor& A, double RoadX, double RoadZ)
{
	return FVector2D::Distance(FVector2D(RoadX, RoadZ), FVector2D(A.SeatX, A.SeatZ)) <= A.SeatM;
}

double S47TownAnchors::NightHourOf(double HourOfDay) { return HourOfDay < 8 ? HourOfDay + 24 : HourOfDay; }

bool S47TownAnchors::ItsNight(const FDef& D, int32 Night)
{
	if (Night < D.FromNight) return false;
	for (int32 I = 0; I < MaxNights && D.Nights[I] > 0; ++I) if (D.Nights[I] == Night) return true;
	return false;
}

bool S47TownAnchors::OpenOn(const FDef& D, int32 Night, double HourOfDay)
{
	if (!ItsNight(D, Night)) return false;
	const double H = NightHourOf(HourOfDay);
	if (H < D.FromHour || H >= D.UntilHour) return false;
	if (D.bFigure && (Night < 5 || H < 22)) return false; // (Tom 17 and 22 Nov: near contact never before night 5 nor 22:00)
	return true;
}

bool S47TownAnchors::Free(EAnchor A, int32 Seed, int32 Night)
{
	const S47TownAnchorsLocal::FUse& U = S47TownAnchorsLocal::Uses();
	return FreeOn(Night, U.Seed == Seed ? U.Night[int32(A)] : 0, Def(A).RestNights);
}

void S47TownAnchors::Use(EAnchor A, int32 Seed, int32 Night)
{
	S47TownAnchorsLocal::FUse& U = S47TownAnchorsLocal::Uses();
	if (U.Seed != Seed) { U = S47TownAnchorsLocal::FUse(); U.Seed = Seed; }
	U.Night[int32(A)] = Night;
}

bool S47TownAnchors::CostFor(const FString& What, int32& OutPoints, int32& OutEarliest)
{
	if (!What.StartsWith(TEXT("town:"))) return false;
	const FDef* D = Find(What);
	if (!D) return false;
	OutPoints = D->Cost;
	OutEarliest = D->FromNight;
	return true;
}

bool S47TownAnchors::FWait::Step(double Dt, double SeenSecs, double WaitS, double ShowS)
{
	if (!bOn || bDone) return false;
	if (!FMath::IsFinite(Dt) || Dt < 0) Dt = 0;
	Wait += Dt;
	if (Shown < 0 && SeenSecs >= S47Gaze::SeenSecs) Shown = 0;
	else if (Shown >= 0) Shown += Dt;
	if ((Shown >= 0 && Shown >= ShowS) || (Shown < 0 && Wait >= WaitS)) { bDone = true; return true; }
	return false;
}

FVector S47TownAnchors::RingAt(const FVector& Centre, const FVector& Away, double ArcDeg, int32 Index, int32 Count, double RadiusM, double UpY)
{
	// the side away from the Seat: the bearing from the Seat through the marquee, then the arc round it; the lights a few degrees apart
	const FVector2D Dir = FVector2D(Centre.X - Away.X, Centre.Z - Away.Z).GetSafeNormal();
	const double Base = Dir.IsNearlyZero() ? 0. : FMath::Atan2(Dir.Y, Dir.X);
	const double Spread = Count > 1 ? (double(Index) - (Count - 1) * .5) * 9. : 0.;
	const double A = Base + FMath::DegreesToRadians(ArcDeg + Spread);
	return FVector(Centre.X + FMath::Cos(A) * RadiusM, UpY, Centre.Z + FMath::Sin(A) * RadiusM);
}

bool S47TownAnchors::KeepsRefuge(const FVector& At, const FVector& Marquee, const FVector& PlayerFeet, double RefugeMetres, double LightMetres)
{
	const auto Flat = [](const FVector& A, const FVector& B) { return FVector2D::Distance(FVector2D(A.X, A.Z), FVector2D(B.X, B.Z)); };
	if (Flat(At, Marquee) < RefugeMetres) return false;
	if (Flat(PlayerFeet, Marquee) <= LightMetres && Flat(At, PlayerFeet) < RefugeMetres) return false;
	return true;
}

bool S47TownAnchors::Refuge29On() { return S47TownAnchorsLocal::CvRefuge29.GetValueOnGameThread() != 0; }

bool S47TownAnchors::InCinemaBox(double RoadX, double RoadZ)
{
	return RoadX >= CinemaMinX && RoadX <= CinemaMaxX && RoadZ >= CinemaMinZ && RoadZ <= CinemaMaxZ;
}

double S47TownAnchors::RefugeLean(double ToDoorM)
{
	if (!FMath::IsFinite(ToDoorM)) return 0;
	return FMath::SmoothStep(0., 1., FMath::Clamp((HoldNearM - ToDoorM) / (HoldNearM - HoldGlassM), 0., 1.));
}

double S47TownAnchors::HoldRadius(double Lean) { return FMath::Lerp(RingM, HoldNearRingM, FMath::Clamp(FMath::IsFinite(Lean) ? Lean : 0., 0., 1.)); }
double S47TownAnchors::CloseRadius(double HeldRadius) { return FMath::Max(CloseMinM, HeldRadius - CloseInM); }

FVector S47TownAnchors::RingAtBearing(const FVector& Centre, double BaseDeg, double ArcDeg, int32 Index, int32 Count, double RadiusM, double UpY)
{
	const double Spread = Count > 1 ? (double(Index) - (Count - 1) * .5) * 9. : 0.; // (as RingAt)
	const double A = FMath::DegreesToRadians(BaseDeg + ArcDeg + Spread);
	return FVector(Centre.X + FMath::Cos(A) * RadiusM, UpY, Centre.Z + FMath::Sin(A) * RadiusM);
}

bool S47TownAnchors::RefugeUp(US47Main* M)
{
	return S47TownAnchorsLocal::Live(M) && S47TownAnchorsLocal::Session().Refuge.IsValid();
}

bool S47TownAnchors::InRefuge(US47Main* M)
{
	return S47TownAnchorsLocal::Live(M) && S47TownAnchorsLocal::Session().bInRefuge;
}

bool S47TownAnchors::RefugeInside(bool bWas, double RoadX, double RoadZ, bool bProbeCinema, bool bRoof, double Dt, double& OutFor)
{
	if (!FMath::IsFinite(Dt) || Dt < 0) Dt = 0;
	const bool bDeep = RoadX >= CinemaMinX + RefugeEdgeM && RoadX <= RefugeEnterX && RoadZ >= CinemaMinZ + RefugeEdgeM && RoadZ <= CinemaMaxZ - RefugeEdgeM;
	const bool bWide = RoadX >= CinemaMinX - RefugeEdgeM && RoadX <= RefugeLeaveX && RoadZ >= CinemaMinZ - RefugeEdgeM && RoadZ <= CinemaMaxZ + RefugeEdgeM;
	const bool bIn = bDeep || (bProbeCinema && bRoof); // (deep inside, the box alone: the hall's roof may be beyond the trace)
	if (!bWas) { OutFor = 0; return bIn; }
	const bool bOut = !bWide || !bIn;
	OutFor = bOut ? OutFor + Dt : 0.;
	return OutFor < RefugeLeaveS;
}

bool S47TownAnchors::DevRefuge(US47Main* M, FString& OutWhy)
{
	using namespace S47TownAnchorsLocal;
	FS47FreeformSession* F = Live(M);
	if (!F) { OutWhy = TEXT("no Freeform game"); return false; }
	if (!On() || !Refuge29On()) { OutWhy = TEXT("s47.town.Refuge29 or s47.anchor.Town is 0: the cinema as before"); return false; }
	const int32 Night = NightNow(M);
	if (Night != RefugeNight) { OutWhy = FString::Printf(TEXT("this game is on night %d: the refuge is night %d's"), Night, RefugeNight); return false; }
	const FDef& D = Def(EAnchor::PlazaMarquee);
	const double H = NightHourOf(HourOf(F->Clock()));
	if (H < D.FromHour || H >= D.UntilHour) { OutWhy = TEXT("not its hours (22:00 to 04:00)"); return false; }
	if (!InArea(EAnchor::PlazaMarquee, M->Web->Area())) { OutWhy = TEXT("not in town"); return false; }
	FAct& A = Act();
	if (A.Phase != EPhase::None && !(A.Kind == EAnchor::PlazaMarquee && A.Night == Night)) End(M, A, TEXT("F10 asks for the refuge"));
	Use(EAnchor::PlazaMarquee, F->Seed(), Night);
	UE_LOG(LogTemp, Display, TEXT("S47: anchor %s: refuge29: F10 counts the marquee's act as shown tonight (its light up); inside the cinema its lights hold outside the doors"), D.Id);
	return true;
}

bool S47TownAnchors::RefugeView(FVector& OutLight, double& OutLean)
{
	const S47TownAnchorsLocal::FAct& A = S47TownAnchorsLocal::Act();
	if (A.Phase != S47TownAnchorsLocal::EPhase::Shown || !A.bHold) return false;
	OutLight = A.Drawn;
	OutLean = A.Lean;
	return true;
}

bool S47TownAnchors::ShownAt(FVector& Out)
{
	const S47TownAnchorsLocal::FAct& A = S47TownAnchorsLocal::Act();
	if (A.Phase != S47TownAnchorsLocal::EPhase::Shown && A.Phase != S47TownAnchorsLocal::EPhase::Going) return false;
	Out = A.Drawn;
	const EAct K = Def(A.Kind).Act;
	if (K == EAct::DoorFigure) Out.Y += 1.25; // (its middle, not its feet)
	else if (K == EAct::Bell) Out.Y += .45;
	return true;
}

bool S47TownAnchors::MayArrive(US47Main* M, EAnchor K, int32 Night, double HourOfDay, double RoadX, double RoadZ)
{
	using namespace S47TownAnchorsLocal;
	const FDef& D = Def(K);
	if (!M || !OpenOn(D, Night, HourOfDay) || !OnSeat(Get(K), RoadX, RoadZ) || !FarEnough(Get(K), D, RoadX, RoadZ)) return false;
	if (IndoorsNow(M) != D.bSeatIndoors) return false;
	if (ChurchAnchor(K) && ChurchHeld(M)) return false;
	// the night's book alone (its slots or points, not the shape's phase, which this arrival is what moves): would it grant
	const S47LoudSlots::FNight& B = S47LoudSlots::Tonight();
	return !S47LoudSlots::On() || B.Night != Night || B.May(S47LoudSlots::ESys::Glimpse, D.Id, NightHourOf(HourOfDay), false);
}

bool S47TownAnchors::StageScene(US47Main* M, EAnchor A, FVector& Out)
{
	if (!M || !M->Web || !InArea(A, M->Web->Area())) return false;
	return S47TownAnchorsLocal::StagePoint(M, A, Out);
}

const TCHAR* S47TownAnchors::HoldingNow()
{
	const S47TownAnchorsLocal::FAct& A = S47TownAnchorsLocal::Act();
	return A.Phase == S47TownAnchorsLocal::EPhase::None ? nullptr : Def(A.Kind).Id;
}

void S47TownAnchors::StepFrame(US47Main* M, double Dt)
{
	using namespace S47TownAnchorsLocal;
	FAct& A = Act();
	FSession& Ss = Session();
	FS47FreeformSession* F = Live(M);
	if (!On() || !F)
	{
		if (A.Phase != EPhase::None) End(M, A, !On() ? TEXT("s47.anchor.Town 0") : TEXT("not in play"));
		Drop(Ss.Refuge);
		Ss.bInRefuge = false; Ss.RefugeOutFor = 0; // N-52
		return;
	}
	if (!FMath::IsFinite(Dt) || Dt < 0) Dt = 0;
	if (F->Held() || M->ModalOpen()) Dt = 0; // (a pause, a menu or a paper stops its clocks; it never lets an act go)
	const int32 Night = NightNow(M), Seed = F->Seed();
	const double Hour = HourOf(F->Clock());
	const FString Area = M->Web->Area();
	double Rx = 0, Rz = 0;
	const bool bRoad = PlayerRoad(M, Rx, Rz);
	const FVector Feet(M->Player->Pos.X, M->Player->FloorY, M->Player->Pos.Z);

	// night 29's refuge: the marquee's warm light, from the moment its act showed to the night's end (also after a Continue)
	{
		const bool bRefuge = Night == RefugeNight && Uses().Seed == Seed && Uses().Night[int32(EAnchor::PlazaMarquee)] == RefugeNight && InArea(EAnchor::PlazaMarquee, Area);
		if (bRefuge && !Ss.Refuge.IsValid())
		{
			FVector St;
			bool bGround = false;
			if (StagePoint(M, EAnchor::PlazaMarquee, St, &bGround))
				if (UPointLightComponent* L = MakeLamp(M, FLinearColor(1.f, .78f, .52f), 3000., 11.))
				{
					L->SetCastShadows(true); // (review: the marquee's light on the walk and the street, not through the walls)
					const FVector Toward = FVector(Get(EAnchor::PlazaMarquee).SeatX - Get(EAnchor::PlazaMarquee).StageX, 0, Get(EAnchor::PlazaMarquee).SeatZ - Get(EAnchor::PlazaMarquee).StageZ).GetSafeNormal();
					L->SetWorldLocation(S47Three::ToUE(St + Toward * 3. - FVector(0, .8, 0)));
					Ss.Refuge = L;
					UE_LOG(LogTemp, Display, TEXT("S47: anchor town:plaza_marquee: night %d, the marquee's light is up for the rest of the night (the refuge), floor %.3f, ground %d, stage %.3f, lamp %.3f, registered %d, visible %d"),
						Night, M->Player->FloorY, int32(bGround), St.Y, S47Three::ToThree(L->GetComponentLocation()).Y, int32(L->IsRegistered()), int32(L->IsVisible()));
				}
		}
		else if (!bRefuge && Ss.Refuge.IsValid()) Drop(Ss.Refuge);
	}

	// N-52 (s47.town.Refuge29): the player inside the cinema under the marquee's light, in its hours
	const FDef& RefugeDef = Def(EAnchor::PlazaMarquee);
	const bool bRefugeHours = NightHourOf(Hour) >= RefugeDef.FromHour && NightHourOf(Hour) < RefugeDef.UntilHour;
	const bool bRefugeLive = Refuge29On() && Night == RefugeNight && bRefugeHours && Ss.Refuge.IsValid();
	if (bRefugeLive && bRoad)
	{
		const bool bProbe = S47RoomTone::ForRoom(S47IndoorAudio::LastProbe().Room) == S47RoomTone::EBuilding::Cinema;
		const bool bWas = Ss.bInRefuge;
		Ss.bInRefuge = RefugeInside(bWas, Rx, Rz, bProbe, IndoorsNow(M), Dt, Ss.RefugeOutFor);
		if (bWas && !Ss.bInRefuge) UE_LOG(LogTemp, Display, TEXT("S47: anchor %s: refuge29: the player is out of the cinema (out held %.2f s)"), RefugeDef.Id, Ss.RefugeOutFor);
		if (!Ss.bInRefuge) Ss.RefugeOutFor = 0;
	}
	else { Ss.bInRefuge = false; Ss.RefugeOutFor = 0; } // (04:00, the light down, the switch 0, off the road: the gate opens with the lights)
	const bool bInRefuge = Ss.bInRefuge;
	if (Ss.ReturnsNight != Night) { Ss.ReturnsNight = Night; Ss.Returns = 0; Ss.bReturnsSaid = false; }
	// the act over (or never begun this session) when the player goes in: it comes back for the hold (the same act: the book not asked),
	// at most RefugeReturnsMax times a night (the refuge itself holds on without it)
	if (A.Phase == EPhase::None && bInRefuge && Ss.Returns >= RefugeReturnsMax && !Ss.bReturnsSaid)
	{
		Ss.bReturnsSaid = true;
		UE_LOG(LogTemp, Display, TEXT("S47: anchor %s: refuge29: the lights do not come back again tonight (%d returns); the refuge still holds"), RefugeDef.Id, Ss.Returns);
	}
	if (A.Phase == EPhase::None && bInRefuge && Ss.Returns < RefugeReturnsMax)
	{
		++Ss.Returns;
		A = FAct();
		A.Kind = EAnchor::PlazaMarquee; A.Phase = EPhase::Shown; A.Night = Night;
		const FAnchor& Ra = Get(A.Kind);
		const FVector Se = S47OpenLand::FromRoad(LegOf(A.Kind, M), Ra.SeatX, Ra.SeatZ);
		A.Seat = FVector(Se.X, Feet.Y, Se.Z);
		if (!StagePoint(M, A.Kind, A.Stage)) { A = FAct(); return; }
		A.Drawn = A.Stage; A.ArcDeg = -HoldArcDeg; A.ArcDir = 1;
		A.bHold = A.bHeldLook = true; A.HoldAway = Feet; A.HoldBase = BearingDeg(Feet, A.Stage);
		Build(M, A);
		A.G->SetVisible(true);
		A.W.Begin();
		A.Gaze.Begin(RefugeDef.Id, KindOf(RefugeDef.Act), TEXT("town"), Night);
		UE_LOG(LogTemp, Display, TEXT("S47: anchor %s: refuge29: the player is inside the cinema; its lights come back to hold outside the doors (night %d %02d:%02d, return %d of %d)"), RefugeDef.Id, Night,
			int32(Hour), int32(FMath::Fmod(Hour * 60., 60.)), Ss.Returns, RefugeReturnsMax);
	}

	// the Seats and the Stages said once a session, the first time the player is in their area
	for (const FDef& D : All()) if (InArea(D.Kind, Area)) SayResolve(M, D.Kind);

	if (Ss.bForceWitness && Ss.ForceNight != Night) Ss.bForceWitness = false; // (review: F10's ask is for its own night only)

	// ---- no act up: the Seats ----
	if (A.Phase == EPhase::None)
	{
		if (!bRoad) return;
		for (const FDef& D : All())
		{
			const EAnchor K = D.Kind;
			const bool bForce = Ss.bForceWitness && K == EAnchor::GasForecourt; // N-49: F10's witness, whatever its rest
			if (!InArea(K, Area) || !OpenOn(D, Night, Hour) || (!bForce && !Free(K, Seed, Night)) || !OnSeat(Get(K), Rx, Rz)) continue;
			if (IndoorsNow(M) != D.bSeatIndoors || !FarEnough(Get(K), D, Rx, Rz)) continue;
			if (ChurchAnchor(K) && ChurchHeld(M))
			{
				if (Ss.YieldNight[int32(K)] != Night) { Ss.YieldNight[int32(K)] = Night; UE_LOG(LogTemp, Display, TEXT("S47: anchor %s: yields, the week-two case holds the church tonight"), D.Id); }
				continue;
			}
			if (!bForce && !S47LoudSlots::May(S47LoudSlots::ESys::Glimpse, Night, FS47Happenings::NightHour(F->Clock()), false, D.Id))
			{
				if (Ss.RefusedNight[int32(K)] != Night) { Ss.RefusedNight[int32(K)] = Night; UE_LOG(LogTemp, Display, TEXT("S47: anchor %s: waits on its Seat, the night's loud book says not now (%s)"), D.Id, *S47LoudSlots::Readout()); }
				continue;
			}
			// begun: placed, not yet shown
			A = FAct();
			A.Kind = K; A.Phase = EPhase::Pending; A.Night = Night;
			if (bForce) { A.bForced = true; Ss.bForceWitness = false; }
			const FAnchor& An = Get(K);
			const FVector Se = S47OpenLand::FromRoad(LegOf(K, M), An.SeatX, An.SeatZ);
			A.Seat = FVector(Se.X, Feet.Y, Se.Z);
			bool bStageGround = false;
			if (!StagePoint(M, K, A.Stage, &bStageGround)) { A = FAct(); return; }
#if WITH_EDITOR
			if (K == EAnchor::DinerWindow)
			{
				FString Budget;
				if (FParse::Value(FCommandLine::Get(), TEXT("S47TownBudget="), Budget) && Budget == TEXT("T4"))
					UE_LOG(LogTemp, Display, TEXT("S47 T4 pending hit=%d y=%.5f"), bStageGround, A.Stage.Y);
			}
#endif
			if (K == EAnchor::GasForecourt) BeginWitness(M, *F, A); // N-17 (s47.town.Witness17)
			A.Drawn = A.Stage;
			A.ArcDeg = -70; A.ArcDir = 1;
			if (D.Act == EAct::WindowShadow)
			{
				// Keep the original fit for the as-baked point. A moved live Stage owns
				// its position, while the window still supplies orientation and size.
				const FVector Placed = A.Stage;
				if (!FindRoom6Window(M, A)) FitWindow(M, A);
				if (An.bLiveStage && !FVector(An.StageX, An.StageUp, An.StageZ).Equals(FVector(D.StageX, D.StageUp, D.StageZ), .001))
					A.Stage = Placed;
			}
			Build(M, A);
			A.G->SetVisible(false);
			if (UPointLightComponent* L = A.Lamp.Get()) L->SetVisibility(false); // (ROUND2: nothing lit before it shows)
			if (UPointLightComponent* L = A.Rim.Get()) L->SetVisibility(false);
			UE_LOG(LogTemp, Display, TEXT("S47: anchor %s: the player is on the Seat (%s), night %d %02d:%02d; its %s waits to show out of view (%s)"), D.Id, TypeName(D.Type), Night,
				int32(Hour), int32(FMath::Fmod(Hour * 60., 60.)), ActName(D.Act), Placement(An));
			break;
		}
		if (A.Phase == EPhase::None) return;
	}

	const FDef& D = Def(A.Kind);
	const FAnchor& An = Get(A.Kind);
	// N-52 (s47.town.Refuge29): the hold follows the player into the cinema and out of it
	if (A.Kind == EAnchor::PlazaMarquee && A.Night == RefugeNight && A.Phase == EPhase::Shown)
	{
		if (bInRefuge)
		{
			if (!A.bHold)
			{
				if (!A.bClosing) { A.HoldBase = BearingDeg(A.Seat, A.Stage); A.HoldUp = RingUpM; } // (from the round behind the building, its bearing kept: it comes round)
				A.bHold = A.bHeldLook = true; A.bClosing = false; A.CloseAge = 0;
				UE_LOG(LogTemp, Display, TEXT("S47: anchor %s: refuge29: the player is inside the cinema; the lights come round to hold outside its doors (night %d, nobody taken while they stay in)"), D.Id, Night);
			}
			A.HoldAway = Feet;
		}
		else if (A.bHold)
		{
			A.bHold = false; A.bLeanSaid = false;
			if (bRefugeLive)
			{
				A.bClosing = true; A.CloseAge = 0;
				UE_LOG(LogTemp, Display, TEXT("S47: anchor %s: refuge29: the player stepped out before 04:00; the refuge is gone, the lights close %.0f m in toward the doors"), D.Id, CloseInM);
			}
			else
			{
				A.Phase = EPhase::Going; A.GoAge = 0;
				UE_LOG(LogTemp, Display, TEXT("S47: anchor %s: refuge29: the hold is over (%s); the lights rise"), D.Id, bRefugeHours ? TEXT("s47.town.Refuge29 0 or the light down") : TEXT("04:00"));
			}
		}
	}
	// (N-17: the taking, once begun, finishes wherever the player goes in the town's area)
	const bool bTaking = A.TakeAge >= 0 && A.Phase == EPhase::Shown;
	const bool bHeld = A.bHold || (A.bHeldLook && A.Phase == EPhase::Going) // N-52 (rising from the hold, wherever the player is)
		|| (A.bClosing && FVector2D::Distance(FVector2D(Feet.X, Feet.Z), FVector2D(A.Stage.X, A.Stage.Z)) < 40.);
	const bool bOnSeat = bTaking || bHeld || (bRoad && FVector2D::Distance(FVector2D(Rx, Rz), FVector2D(An.SeatX, An.SeatZ)) <= An.SeatM + (A.Phase == EPhase::Pending ? 0. : LeaveM));
	if (!InArea(A.Kind, Area) || !bOnSeat)
	{
		End(M, A, A.Phase == EPhase::Pending ? TEXT("the player left the Seat before it showed; nothing spent") : TEXT("the player left the Seat"));
		return;
	}
	if (A.Night != Night) { End(M, A, TEXT("the night is over")); return; }
	if (ChurchAnchor(A.Kind) && ChurchHeld(M) && A.Phase != EPhase::Going) { End(M, A, TEXT("the week-two case took the church")); return; }

	FVector Pts[3];
	// ---- pending: shown only out of view (a light also after 6 s looked at, coming up slowly; the bell and the window at once) ----
	if (A.Phase == EPhase::Pending)
	{
		if (!OpenOn(D, Night, Hour)) { End(M, A, TEXT("its hours are over before it showed; nothing spent")); return; }
		A.OnSeatFor += Dt;
		if (!FarEnough(An, D, Rx, Rz)) return; // (too near its Stage: it waits for the player to step back)
		Points(A, Pts);
		const S47Gaze::FSight Hid = SightOf(M, Pts, 3, HiddenDeg, D.SeeMax * 1.6, true);
		const bool bOut = !(Hid.bInCone && Hid.bClear);
		const bool bLight = D.Act == EAct::LightOver || D.Act == EAct::LightSweep || D.Act == EAct::MarqueeRound;
		const bool bNow = D.Act == EAct::Bell || D.Act == EAct::WindowShadow || bOut || (bLight && A.OnSeatFor >= 6.) || A.bForced; // (N-49: F10's at once)
		if (!bNow) return;
		if (!A.bForced)
		{
			if (!S47LoudSlots::May(S47LoudSlots::ESys::Glimpse, Night, FS47Happenings::NightHour(F->Clock()), false, D.Id)) return; // (asked again: the book may have changed)
			S47LoudSlots::Took(S47LoudSlots::ESys::Glimpse, Night, false, D.Id);
		}
		Use(A.Kind, Seed, Night);
		A.Phase = EPhase::Shown; A.Age = 0;
		A.W.Begin();
		A.Gaze.Begin(D.Id, KindOf(D.Act), A.Kind == EAnchor::Room6Window ? TEXT("motel") : TEXT("town"), Night);
		if (D.Act != EAct::WindowShadow) A.G->SetVisible(true);
		if (UPointLightComponent* L = A.Lamp.Get()) L->SetVisibility(true);
		if (D.Act == EAct::WindowShadow && M->Motel)
		{
			// ROUND2: room 6 lit from inside while the shadow stands (the lit picture, its glow and the light on the walk), brighter than
			// its own; the motel's own state back after
			A.Motel = M->Motel; A.bRoom6Was = M->Motel->bRoom6LightOn; A.bRoom6Lit = true;
			M->Motel->SetRoom6Light(true);
			if (const FS47Mat Win = M->Web->Material(TEXT("world.motel.m.room6Window"))) Win.SetEmissive(FLinearColor(.85f, .59f, .26f), 1.4f);
		}
		if (D.Act == EAct::Bell) { A.BellLeft = BellSets - 1; A.BellIn = BellEveryS; for (int32 I = 0; I < 3; ++I) Toll(M, A.Stage, I + Night, float(I == 0 ? 0. : I == 1 ? 2.8 : 7.1)); }
		UE_LOG(LogTemp, Display, TEXT("S47: anchor %s: shows (%s, %.0f deg off the view%s), %.0f m from the player, waiting up to %.0f s for the gaze"), D.Id, ActName(D.Act),
			Hid.OffDeg, bOut ? TEXT(", out of it") : TEXT(", coming up slowly"), FVector::Dist(S47Three::ToThree(M->Player->EyeUE()), A.Stage), D.WaitS);
	}

	// ---- shown, going ----
	A.Age += Dt;
	if (A.Phase == EPhase::Going) A.GoAge += Dt;
	if (D.Act == EAct::WindowShadow && A.Glide >= 0) A.Glide += Dt;
	Pose(M, A, Dt);
	Points(A, Pts);
	const S47Gaze::FSight S = SightOf(M, Pts, 3, S47Gaze::GlanceDeg, D.SeeMax * 1.6, true);
	const bool bVisible = D.Act != EAct::WindowShadow || (A.Glide >= 0 && A.Glide < ShadowStandS + GlideS);
#if WITH_EDITOR
	const bool bFirstDinerSight = A.Kind == EAnchor::DinerWindow && A.Phase == EPhase::Shown && A.Gaze.Secs < S47Gaze::SeenSecs;
#endif
	A.Gaze.Tick(Dt, bVisible ? S : S47Gaze::FSight());
#if WITH_EDITOR
	if (bFirstDinerSight && A.Gaze.Secs >= S47Gaze::SeenSecs)
	{
		FString Budget;
		if (FParse::Value(FCommandLine::Get(), TEXT("S47TownBudget="), Budget) && Budget == TEXT("T4"))
		{
			const auto* Lamp = A.Lamp.Get();
			const FVector Light = Lamp ? S47Three::ToThree(Lamp->GetComponentLocation()) : FVector::ZeroVector;
			const FVector2D Probe = FVector2D(A.Stage.X, A.Stage.Z) + FVector2D(A.Seat.X-A.Stage.X, A.Seat.Z-A.Stage.Z).GetSafeNormal();
			const double Grade = S47RoadTerrain::SurfaceY(Probe.X-8000., Probe.Y);
			bool bLocal=false, bSeat=false, bStage=false;
			const double Local = GroundAt(M, Probe.X, Probe.Y, Grade+2.2, Grade, bLocal);
			const double AtSeat = GroundAt(M, A.Seat.X, A.Seat.Z, M->Player->FloorY+2.2, 0., bSeat);
			FVector Now;
			const bool bFound = StagePoint(M, A.Kind, Now, &bStage) && bStage && Now.Equals(A.Stage,.005);
			UE_LOG(LogTemp, Display, TEXT("S47 T4 seen live=%d/%d seat=%.5f,%.5f player=%.5f,%.5f floor=%.5f seatHit=%d,%.5f stage=%.5f,%.5f,%.5f up=%.5f sameHit=%d localHit=%d,%.5f drawn=%.5f age=%.5f light=%d,%.5f"),
				An.bLiveSeat, An.bLiveStage, A.Seat.X-8000., A.Seat.Z, Rx, Rz, M->Player->FloorY, bSeat, AtSeat,
				A.Stage.X-8000., A.Stage.Z, A.Stage.Y, An.StageUp, bFound, bLocal, Local, A.Drawn.Y, A.Age,
				Lamp && Lamp->IsRegistered() && Lamp->IsVisible() && Lamp->Intensity > 0.f && Light.Equals(A.Drawn-FVector(0.,1.,0.),.005), Light.Y);
		}
	}
#endif
	if (bVisible && A.Phase != EPhase::Going)
	{
		FVector Ue[3];
		for (int32 I = 0; I < 3; ++I) Ue[I] = S47Three::ToUE(Pts[I]);
		S47PhotoGaze::Stands(D.Id, A.Night, TArrayView<const FVector>(Ue, 3), D.SeeMax * 160., 80., TArrayView<UPrimitiveComponent* const>(), IndoorsNow(M) && !D.bSeatIndoors);
	}
	if (A.Phase == EPhase::Shown && A.TakeAge < 0 && !A.bHold && !A.bClosing && !FarEnough(An, D, Rx, Rz)) // (N-17: once the sink has begun it finishes, however near)
	{
		A.Phase = EPhase::Going; A.GoAge = 0; A.Glide = FMath::Max(A.Glide, ShadowStandS + GlideS);
		UE_LOG(LogTemp, Display, TEXT("S47: anchor %s: goes (the player came nearer than %.0f m)"), D.Id, D.SeeMin);
		return;
	}
	if (A.Phase == EPhase::Shown)
	{
		if (D.Act == EAct::Bell && A.BellLeft > 0 && A.Gaze.Secs < S47Gaze::SeenSecs)
		{
			A.BellIn -= Dt;
			if (A.BellIn <= 0) { --A.BellLeft; A.BellIn = BellEveryS; Toll(M, A.Stage, A.BellLeft, 0.f); Toll(M, A.Stage, A.BellLeft + 1, 3.3f); }
		}
		if (D.Act == EAct::WindowShadow)
		{
			A.W.Wait += Dt;
			if (A.Glide < 0 && ((S.bInCone && S.bClear) || A.W.Wait >= D.WaitS * .5))
			{
				A.Glide = 0;
				UE_LOG(LogTemp, Display, TEXT("S47: anchor %s: the shadow glides across the window (%s, after %.1f s)"), D.Id, S.bInCone && S.bClear ? TEXT("looked at") : TEXT("half the wait gone"), A.W.Wait);
			}
			if (A.Glide >= ShadowStandS + GlideS) { A.Phase = EPhase::Going; A.GoAge = 0; }
		}
		else if (A.bHold) // N-52: held while the player is inside; said once each time they come to the glass
		{
			if (!A.bLeanSaid && A.Lean >= .8)
			{
				A.bLeanSaid = true;
				UE_LOG(LogTemp, Display, TEXT("S47: anchor %s: refuge29: the lights stop before the doors and brighten, the player at the glass (%.1f m from the doors, %.0f m out)"), D.Id,
					FVector2D::Distance(FVector2D(Feet.X, Feet.Z), FVector2D(A.Stage.X, A.Stage.Z)), A.RingR);
			}
			else if (A.bLeanSaid && A.Lean < .2) A.bLeanSaid = false;
		}
		else if (A.bClosing)
		{
			A.CloseAge += Dt;
			if (A.CloseAge >= CloseS)
			{
				A.Phase = EPhase::Going; A.GoAge = 0;
				UE_LOG(LogTemp, Display, TEXT("S47: anchor %s: refuge29: closed in %.0f s at %.0f m from the doors; they rise"), D.Id, A.CloseAge, A.RingR);
			}
		}
		else if (A.bWitness) StepWitness(M, *F, A, D, Dt);
		else if (A.W.Step(Dt, A.Gaze.Secs, D.WaitS, D.ShowS))
		{
			A.Phase = EPhase::Going; A.GoAge = 0;
			UE_LOG(LogTemp, Display, TEXT("S47: anchor %s: goes (%s after %.1f s)"), D.Id, A.W.Shown >= 0 ? TEXT("seen") : TEXT("the wait is over"), A.W.Wait);
		}
		return;
	}
	// going
	bool bGone = A.GoAge >= GoS;
	if (D.Act == EAct::DoorFigure) bGone |= !(S.bInCone && S.bClear); // (gone the first frame it is not looked at)
	if (D.Act == EAct::Bell) bGone |= A.GoAge >= .6;
	if (D.Act == EAct::WindowShadow) bGone = true;
	if (bGone) End(M, A, TEXT("gone"));
}

void S47TownAnchors::ResetSession()
{
	using namespace S47TownAnchorsLocal;
	End(nullptr, Act(), TEXT("session start or Continue"));
	Act() = FAct();
	Drop(Session().Refuge);
	Session() = FSession();
	Cache() = FCache();
}

S47J::FObj S47TownAnchors::Save()
{
	const S47TownAnchorsLocal::FUse& U = S47TownAnchorsLocal::Uses();
	S47J::FObj O;
	for (int32 I = 0; I < int32(EAnchor::Num); ++I)
	{
		if (U.Night[I] <= 0) continue;
		if (!O.IsValid()) { O = S47J::New(); S47J::Set(O, TEXT("seed"), U.Seed); }
		S47J::Set(O, Def(EAnchor(I)).Id, U.Night[I]);
	}
	return O;
}

void S47TownAnchors::Load(const S47J::FObj& O)
{
	S47TownAnchorsLocal::FUse& U = S47TownAnchorsLocal::Uses();
	U = S47TownAnchorsLocal::FUse();
	if (!O.IsValid()) return;
	U.Seed = S47J::Int(O, TEXT("seed"));
	for (int32 I = 0; I < int32(EAnchor::Num); ++I) U.Night[I] = FMath::Max(0, S47J::Int(O, Def(EAnchor(I)).Id));
}

bool S47TownAnchors::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&](bool bCond, const FString& What) { Lines.Add(FString::Printf(TEXT("%s town anchors: %s"), bCond ? TEXT("ok") : TEXT("FAIL"), *What)); bOk &= bCond; };
	// the list
	{
		bool bIds = true, bRanges = true, bOrder = true, bNear = true;
		TSet<FString> Seen;
		for (int32 I = 0; I < All().Num(); ++I)
		{
			const FDef& D = All()[I];
			const FString Id = D.Id;
			bIds &= Id.StartsWith(TEXT("town:")) && !Seen.Contains(Id) && Find(Id) == &D;
			Seen.Add(Id);
			bOrder &= int32(D.Kind) == I;
			const double Flat = FVector2D::Distance(FVector2D(D.SeatX, D.SeatZ), FVector2D(D.StageX, D.StageZ));
			bRanges &= D.SeatM > 0 && D.SeeMin < D.SeeMax && D.RestNights >= 0 && D.WaitS > 0 && D.WaitS <= 20 && D.ShowS > 0 && D.FromNight >= 1 && D.Exit && D.Cover && D.NightsText
				&& D.Nights[0] >= D.FromNight && D.FromHour >= 19 && D.UntilHour > D.FromHour && D.UntilHour <= 32 && D.Cost >= 1 && D.Cost <= 4
				&& Flat >= D.SeeMin - D.SeatM && Flat <= D.SeeMax;
			// a body: never before 22:00, never before night 5, and its Stage never nearer its Seat's middle than SeeMin
			if (D.bFigure) bNear &= D.FromHour >= 22 && D.FromNight >= 5 && Flat >= D.SeeMin && D.Cost >= 2;
		}
		Check(All().Num() == 6 && bIds && bOrder && bRanges && Find(TEXT("town:none")) == nullptr,
			TEXT("six anchors of ANKERPUNKTER 3.4 in order, ids unique, each Stage within seeing distance of its Seat, its nights, its hours, a rest, a wait of at most 20 s, a way out and cover"));
		Check(bNear, TEXT("the bodies (the side door, room 6's shadow) from 22:00 and night 5 at the earliest, never nearer their Seat than SeeMin, priced as a glimpse"));
		Check(Def(EAnchor::GasForecourt).Type == EType::Horizon && Def(EAnchor::DinerWindow).Type == EType::Window && Def(EAnchor::ChurchSideDoor).Type == EType::Doorway
			&& Def(EAnchor::ChurchTower).Type == EType::Sound && Def(EAnchor::PlazaMarquee).Type == EType::LampEdge && Def(EAnchor::Room6Window).Type == EType::Window
			&& Def(EAnchor::DinerWindow).bSeatIndoors && Def(EAnchor::ChurchSideDoor).bSeatIndoors && !Def(EAnchor::GasForecourt).bSeatIndoors && !Def(EAnchor::Room6Window).bSeatIndoors,
			TEXT("the types as the table has them; the diner's and the nave's Seats indoors, the rest out of doors"));
		Check(InArea(EAnchor::Room6Window, TEXT("saro")) && !InArea(EAnchor::Room6Window, TEXT("road")) && InArea(EAnchor::GasForecourt, TEXT("road")) && InArea(EAnchor::DinerWindow, TEXT("diner"))
			&& !InArea(EAnchor::ChurchTower, TEXT("saro")),
			TEXT("room 6 in SARO's area (the motel's court), the rest in the town's (road, diner)"));
	}
	// the nights and the hours
	{
		const FDef& G = Def(EAnchor::GasForecourt);
		const FDef& T = Def(EAnchor::ChurchTower);
		const FDef& Sd = Def(EAnchor::ChurchSideDoor);
		const FDef& P = Def(EAnchor::PlazaMarquee);
		const FDef& R = Def(EAnchor::Room6Window);
		const FDef& Dw = Def(EAnchor::DinerWindow);
		Check(OpenOn(G, 17, 22.5) && OpenOn(G, 17, 1.5) && !OpenOn(G, 17, 21.9) && !OpenOn(G, 17, 2.5) && OpenOn(G, 18, 23) && OpenOn(G, 21, 23) && !OpenOn(G, 19, 23) && !OpenOn(G, 16, 23),
			TEXT("gas_forecourt on nights 17, 18 and 21, 22:00 to 02:00 only"));
		Check(OpenOn(Dw, 17, 22) && !OpenOn(Dw, 18, 22) && !OpenOn(Dw, 17, 21.5), TEXT("diner_window on night 17 from 22:00"));
		Check(OpenOn(Sd, 11, 22) && OpenOn(Sd, 12, 2.5) && !OpenOn(Sd, 12, 3.5) && !OpenOn(Sd, 12, 21.9) && !OpenOn(Sd, 10, 23) && !OpenOn(Sd, 13, 23),
			TEXT("church_side_door on nights 11 and 12, 22:00 to 03:00"));
		Check(OpenOn(T, 11, 23) && !OpenOn(T, 11, 22.9) && OpenOn(T, 11, 1.9) && !OpenOn(T, 12, 23), TEXT("church_tower on night 11, 23:00 to 02:00"));
		Check(OpenOn(P, 22, 22) && OpenOn(P, 24, 3.5) && OpenOn(P, 29, 23) && !OpenOn(P, 23, 23) && !OpenOn(P, 29, 4.5) && !OpenOn(P, 21, 23),
			TEXT("plaza_marquee on nights 22, 24 and 29, 22:00 to 04:00"));
		Check(OpenOn(R, 22, 23) && OpenOn(R, 22, 3.9) && !OpenOn(R, 22, 22.9) && !OpenOn(R, 23, 23), TEXT("room6_window on night 22, 23:00 to 04:00 (the TV's hours)"));
		FDef Early = Sd; Early.FromNight = 1; Early.Nights[0] = 3; Early.Nights[1] = 0; Early.FromHour = 20;
		Check(!OpenOn(Early, 3, 23) && !ItsNight(Early, 4) && ItsNight(Early, 3), TEXT("a body is never open before night 5 nor 22:00, whatever its row says"));
		FDef Late = Sd; Late.Nights[0] = 12; Late.Nights[1] = 0; Late.FromHour = 20;
		Check(!OpenOn(Late, 12, 21.5) && OpenOn(Late, 12, 22.1), TEXT("... and not before 22:00 on its night"));
	}
	// marks
	{
		const FAnchor Fb = Resolve(EAnchor::ChurchTower, TArrayView<const FS47DirectorMark>());
		TArray<FS47DirectorMark> Marks;
		FS47DirectorMark Stage; Stage.Kind = TEXT("place"); Stage.Note = TEXT("town:church_tower the opening"); Stage.Look.bSet = true; Stage.Look.X = 22; Stage.Look.Z = 2096; Stage.Look.Up = 6;
		FS47DirectorMark Seat; Seat.Kind = TEXT("view"); Seat.Note = TEXT("town:church_tower"); Seat.Cam.bSet = true; Seat.Cam.X = 4; Seat.Cam.Z = 2090;
		FS47DirectorMark Longer; Longer.Kind = TEXT("place"); Longer.Note = TEXT("town:church_tower_far"); Longer.Look.bSet = true; Longer.Look.X = 5; Longer.Look.Z = 5;
		FS47DirectorMark Inside; Inside.Kind = TEXT("view"); Inside.Note = TEXT("town:diner_window"); Inside.Cam.bSet = true; Inside.Cam.X = -20; Inside.Cam.Z = 2003;
		Marks.Add(Stage); Marks.Add(Seat); Marks.Add(Longer); Marks.Add(Inside);
		const FAnchor Mk = Resolve(EAnchor::ChurchTower, Marks);
		const FAnchor Dn = Resolve(EAnchor::DinerWindow, Marks);
		const FAnchor Gs = Resolve(EAnchor::GasForecourt, Marks);
		Check(!Fb.bFromMarks && Fb.StageX == 21.02 && Fb.StageUp == 5.65 && Mk.bFromMarks && Mk.StageX == 22 && Mk.StageZ == 2096 && Mk.StageUp == 6 && Mk.SeatX == 4 && Mk.SeatZ == 2090
			&& Mk.SeatM == MarkSeatOutM && Dn.bFromMarks && Dn.SeatM == MarkSeatInM && Dn.StageX == Def(EAnchor::DinerWindow).StageX && !Gs.bFromMarks,
			TEXT("marks with the id as their note place the Stage and the Seat (road-local; an indoor Seat 3 m, out of doors 10 m); a longer id is not its own; no mark: the table"));
		Check(OnSeat(Fb, 6, 2095.5) && OnSeat(Fb, 6, 2110) && !OnSeat(Fb, 6, 2113) && !OnSeat(Fb, 30, 2095.5), TEXT("on the Seat: within its radius"));
	}
	// cap and rest, the cost
	{
		Check(FreeOn(5, 0, 0) && !FreeOn(5, 5, 0) && FreeOn(6, 5, 0) && !FreeOn(7, 5, 2) && FreeOn(8, 5, 2), TEXT("once a night, then its rest"));
		const S47TownAnchorsLocal::FUse Was = S47TownAnchorsLocal::Uses();
		Use(EAnchor::GasForecourt, 4711, 17);
		const bool bCap = !Free(EAnchor::GasForecourt, 4711, 17) && Free(EAnchor::GasForecourt, 4711, 18) && Free(EAnchor::DinerWindow, 4711, 17) && Free(EAnchor::GasForecourt, 4712, 17);
		Use(EAnchor::ChurchTower, 4711, 11);
		const bool bRest = !Free(EAnchor::ChurchTower, 4711, 11) && !Free(EAnchor::ChurchTower, 4711, 13) && Free(EAnchor::ChurchTower, 4711, 14);
		// save and load: the nights by the seed, and nothing from an older save
		const S47J::FObj O = Save();
		S47TownAnchorsLocal::Uses() = S47TownAnchorsLocal::FUse();
		const bool bEmpty = !Save().IsValid();
		Load(O);
		const bool bBack = !Free(EAnchor::GasForecourt, 4711, 17) && !Free(EAnchor::ChurchTower, 4711, 12) && Free(EAnchor::Room6Window, 4711, 22) && S47TownAnchorsLocal::Uses().Seed == 4711;
		Load(S47J::FObj());
		const bool bOld = Free(EAnchor::GasForecourt, 4711, 17) && Free(EAnchor::ChurchTower, 4711, 11);
		S47TownAnchorsLocal::Uses() = Was;
		Check(bCap && bRest, TEXT("each anchor its own cap and rest, for its own game"));
		Check(O.IsValid() && bEmpty && bBack && bOld, TEXT("saved as the nights each was used by the game's seed; loaded back; an older save (none) frees them all"));
		int32 Pts = 0, Earliest = 0;
		const bool bCost = CostFor(TEXT("town:church_side_door"), Pts, Earliest) && Pts == 2 && Earliest == 11 && CostFor(TEXT("town:church_tower"), Pts, Earliest) && Pts == 1
			&& !CostFor(TEXT("screen_tall"), Pts, Earliest) && !CostFor(TEXT("town:none"), Pts, Earliest);
		Check(bCost, TEXT("their cost in the night's budget: a sound, a light far off 1, a body or its shadow 2; earliest their first night"));
	}
	// the wait
	{
		FWait W; W.Begin();
		bool bGo = false;
		for (int32 I = 0; I < 30 && !bGo; ++I) bGo = W.Step(.5, I >= 4 ? 1.2 : 0., 20, 4);
		const bool bSeen = bGo && W.Shown >= 4 && W.Wait < 10;
		FWait U; U.Begin();
		bool bOut = false;
		for (int32 I = 0; I < 50 && !bOut; ++I) bOut = U.Step(.5, .3, 20, 4);
		const bool bTimed = bOut && U.Shown < 0 && FMath::IsNearlyEqual(U.Wait, 20.);
		FWait P; P.Begin();
		const bool bPause = !P.Step(0, 0, 20, 4) && P.Wait == 0;
		Check(bSeen && bTimed && bPause, TEXT("seen: ShowS more then it goes; not seen: it goes at WaitS; a paused frame does not count"));
	}
	// the marquee's ring, the refuge
	{
		const FVector Marquee(7984.5, 4, 2164.6), Seat(8006, 0, 2164.5);
		bool bBehind = true, bKeeps = true;
		for (double Arc = -70; Arc <= 70; Arc += 10)
			for (int32 I = 0; I < 3; ++I)
			{
				const FVector At = RingAt(Marquee, Seat, Arc, I, 3, RingM, 18);
				bBehind &= At.X < Marquee.X + 1. && FMath::IsNearlyEqual(At.Y, 18.);
				bKeeps &= KeepsRefuge(At, Marquee, Seat, RefugeM, RefugeLightM);
			}
		const FVector InLight(7990, 0, 2164.6);
		const double Wider = FMath::Max(RingM, FVector2D::Distance(FVector2D(InLight.X, InLight.Z), FVector2D(Marquee.X, Marquee.Z)) + RefugeM + 1.);
		bool bWide = true;
		for (double Arc = -70; Arc <= 70; Arc += 10) bWide &= KeepsRefuge(RingAt(Marquee, InLight, Arc, 0, 3, Wider, 18), Marquee, InLight, RefugeM, RefugeLightM);
		Check(bBehind && bKeeps && bWide && !KeepsRefuge(Marquee + FVector(5, 0, 0), Marquee, Seat, RefugeM, RefugeLightM) && RingM > RefugeM,
			TEXT("the marquee's lights go round behind it, never within RefugeM of it nor of the player standing in its light (the ring widens)"));
	}
	// N-17, the witness on night 17 (s47.town.Witness17), in its parts
	{
		const EAnchor Gas = EAnchor::GasForecourt;
		const bool bWhen = WitnessFor(true, Gas, 17, false, false) == EWitness::Ready && WitnessFor(false, Gas, 17, false, false) == EWitness::Off
			&& WitnessFor(true, Gas, 18, false, false) == EWitness::NotTonight && WitnessFor(true, Gas, 21, false, false) == EWitness::NotTonight
			&& WitnessFor(true, EAnchor::DinerWindow, 17, false, false) == EWitness::NotTonight;
		Check(bWhen, TEXT("N-17 witness17 (night): the attendant under the light only on night 17 at the gas forecourt; nights 18 and 21 the light as before; 0: never"));
		const bool bRefuse = WitnessFor(true, Gas, 17, false, true) == EWitness::OtherGone && WitnessFor(true, Gas, 17, true, false) == EWitness::HeGone;
		Check(bRefuse, TEXT("N-17 witness17 (refused): with somebody else gone in town only the light (Vanish refuses a second), likewise with him already gone"));
		const bool bBig = WitnessFor(true, Gas, 17, false, false, 18) == EWitness::NoCase && WitnessFor(true, Gas, 17, false, false, 17) == EWitness::Ready
			&& WitnessFor(true, Gas, 17, false, false, 19) == EWitness::Ready && WitnessFor(true, Gas, 17, false, false, 21) == EWitness::Ready
			&& FS47WeekCasePost::PlanNight(4711, WitnessNight, WitnessBack, 18) == 0;
		Check(bBig, TEXT("N-17 witness17 (big night 18): with week three's big night on 18 the case would have no night, so only the light (NoCase); big nights 17, 19, 21 leave night 18"));
		bool bCase = FS47WeekCasePost::Counts(WitnessNight) && WitnessBack == 19 && WitnessNight == 17;
		for (const int32 Seed : { 1, 47, 4711, -9 }) bCase &= FS47WeekCasePost::PlanNight(Seed, WitnessNight, WitnessBack, 0) == 18 && FS47WeekCasePost::PlanNight(Seed, WitnessNight, WitnessBack, 21) == 18;
		Check(bCase, TEXT("N-17 witness17 (case): gone on day 17, back on day 19: the week-three case's night is 18 (PlanNight), and he is back before the spine's beat on night 21"));
		const bool bBeam = WitnessBeam(0) == 0 && WitnessBeam(WitnessSinkS * .5) == 0 && WitnessBeam(WitnessSinkS) == 1 && WitnessBeam(WitnessSinkS + .4) == 1
			&& WitnessBeam(WitnessTakeS - .1) > 0 && WitnessBeam(WitnessTakeS - .1) < 1 && WitnessBeam(WitnessTakeS) == 0 && WitnessTakeS - WitnessSinkS < 2
			&& WitnessSeenS >= S47Gaze::SeenSecs && WitnessSeenS == 2;
		Check(bBeam, TEXT("N-17 witness17 (taking): only after 2 s of gaze; the beam full the moment he goes (the sink's end), off a second later, brief"));
		IConsoleVariable* Cw = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.town.Witness17"));
		Check(Cw && FCString::Atoi(*Cw->GetDefaultValue()) == 1, TEXT("N-17 witness17: s47.town.Witness17 is there, 1 by default"));
		// N-49 (s47.town.Witness17Lit), in its parts
		IConsoleVariable* Cl = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.town.Witness17Lit"));
		Check(Cl && FCString::Atoi(*Cl->GetDefaultValue()) == 1, TEXT("N-49 witness lit: s47.town.Witness17Lit is there, 1 by default"));
		bool bDisc = true;
		for (uint32 Nt = 1; Nt <= 30; ++Nt) bDisc &= S47CraftBody::Pick(WitnessCraftSeed(Nt)) == S47CraftBody::EKind::Disc;
		Check(bDisc, TEXT("N-49 witness lit (craft): the craft over him is the disc on every night (never the cluster's spheres that read as lamp globes)"));
		Check(WitnessPoolUpM >= 2. && WitnessPoolUpM <= 3.2 && WitnessPoolReachM >= 6. && WitnessPoolLm >= 8000. && WitnessHoldBeam >= .3 && WitnessHoldBeam < 1. && WitnessCraftM > 9. && WitnessCraftM <= 40.,
			TEXT("N-49 witness lit (pool): a strong pool under the canopy round him (2-3.2 m over his feet, 6 m reach or more), the cone at part strength before the taking, the craft larger than the act's own 9 m"));
		Check(WitnessLitBeam(WitnessPictureS) >= .95 && WitnessSinkS - WitnessPictureS >= .4 && FMath::IsNearlyEqual(WitnessLitBeam(-1.), WitnessHoldBeam)
			&& WitnessLitBeam(WitnessSinkS) >= .99 && FMath::IsNearlyEqual(WitnessLitBeam(WitnessSinkS + .6), WitnessBeam(WitnessSinkS + .6)) && WitnessLitBeam(WitnessTakeS) <= .001,
			FString::Printf(TEXT("N-49 witness (F10 picture): the lit beam is %.2f at %.2f s into the taking, %.2f s before he is gone; half before it, full at the sink's end, off at the end"), WitnessLitBeam(WitnessPictureS), WitnessPictureS, WitnessSinkS - WitnessPictureS));
		bool bRises = true;
		for (double T = 0; T < WitnessSinkS; T += .05) bRises &= WitnessLitBeam(T + .05) >= WitnessLitBeam(T) - 1e-9;
		Check(bRises, TEXT("N-49 witness lit: the beam only grows from its hold to full over the sink (no dip when the taking begins)"));
	}
	{
		IConsoleVariable* Cv = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.anchor.Town"));
		Check(Cv && FCString::Atoi(*Cv->GetDefaultValue()) == 1, TEXT("s47.anchor.Town is there, 1 by default"));
		const bool bWas = S47TownAnchorsLocal::TestOffFlag();
		TestOff(true); const bool bHeldOff = !On(); TestOff(bWas);
		Check(bHeldOff, TEXT("a test holds the town's anchors off"));
	}
	return bOk;
}

bool S47TownAnchors::RefugeSelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	const auto Check = [&](bool B, const TCHAR* Why) { bOk &= B; Lines.Add(FString::Printf(TEXT("%s town refuge29: %s"), B ? TEXT("PASS") : TEXT("FAIL"), Why)); };
	const FDef& D = Def(EAnchor::PlazaMarquee);
	const FVector Door(D.StageX, 0, D.StageZ), Seat(D.SeatX, 0, D.SeatZ);
	// the footprint: the lobby behind the doors inside, the walk and the street outside
	Check(InCinemaBox(D.StageX - 3., D.StageZ) && InCinemaBox(-25., 2160.) && !InCinemaBox(D.StageX + 2., D.StageZ) && !InCinemaBox(D.SeatX, D.SeatZ) && !InCinemaBox(-20., 2140.),
		TEXT("the cinema's footprint holds its lobby and hall, never the walk before its doors, the street or the laundromat"));
	// the attention: none deep in the hall, full at the glass, rising as the player comes nearer
	const double L0 = RefugeLean(14.), L1 = RefugeLean(6.), L2 = RefugeLean(HoldGlassM), L3 = RefugeLean(1.);
	Check(L0 == 0. && L1 > 0. && L1 < 1. && L2 == 1. && L3 == 1. && RefugeLean(std::numeric_limits<double>::quiet_NaN()) == 0., TEXT("the lights attend as the player nears the glass (0 from 9 m back, full at 2.5 m)"));
	// the held ring: never in the marquee's light (RefugeM), always on the far side of the doors from the player inside, nearer when attended
	bool bOut = true, bAway = true;
	for (double Lean = 0; Lean <= 1.0001; Lean += .25)
		for (double Back = HoldGlassM; Back <= 12; Back += 2.75)
		{
			const FVector Inside(Door.X - Back, 0, Door.Z + (Back > 6 ? 3 : -1));
			const double Base = FMath::RadiansToDegrees(FMath::Atan2(Door.Z - Inside.Z, Door.X - Inside.X));
			for (double Arc = -HoldArcDeg; Arc <= HoldArcDeg; Arc += 11)
				for (int32 I = 0; I < 3; ++I)
				{
					const FVector P = RingAtBearing(Door, Base, Arc, I, 3, HoldRadius(Lean), 3.);
					bOut &= KeepsRefuge(P, Door, Inside, RefugeM, RefugeLightM) && P.X > Door.X; // (the street side: east of the doors)
					bAway &= FVector2D::Distance(FVector2D(P.X, P.Z), FVector2D(Inside.X, Inside.Z)) > FVector2D::Distance(FVector2D(P.X, P.Z), FVector2D(Door.X, Door.Z));
				}
		}
	Check(bOut && bAway && HoldRadius(0) == RingM && HoldRadius(1) == HoldNearRingM && HoldNearRingM > RefugeM + 1,
		TEXT("held, the lights stay outside the doors on the street side, beyond the marquee's light and away from the player inside, closer (20 m) when attended"));
	// stepping out: 20 m nearer the doors
	Check(CloseRadius(HoldRadius(0)) == RingM - CloseInM && CloseRadius(HoldRadius(0)) < RefugeM && CloseRadius(3.) == CloseMinM,
		TEXT("stepped out before 04:00, the ring closes 20 m in toward the doors, into the marquee's light"));
	// the bearing ring as the round's own: the hold begins where the round is (no jump)
	bool bSame = true;
	for (double Arc = -70; Arc <= 70; Arc += 14)
		for (int32 I = 0; I < 3; ++I)
		{
			const FVector P = RingAt(Door, Seat, Arc, I, 3, RingM, RingUpM), Q = RingAtBearing(Door, FMath::RadiansToDegrees(FMath::Atan2(Door.Z - Seat.Z, Door.X - Seat.X)), Arc, I, 3, RingM, RingUpM);
			bSame &= P.Equals(Q, 1e-6);
		}
	Check(bSame, TEXT("the hold takes over from the round where its lights are (RingAtBearing from the Seat's bearing equals RingAt)"));
	Check(ItsNight(D, RefugeNight), TEXT("the marquee's act plays on night 29"));
	// review: the doorway's hysteresis (in at x <= -15.25 or the probe with a roof; out only once x > -14 or the probe or roof out has held .75 s)
	{
		double Of = 0;
		const bool bEdgeNo = !RefugeInside(false, -15.0, D.StageZ, false, true, .1, Of);   // the doorway band, no probe: not in yet
		const bool bIn = RefugeInside(false, -15.3, D.StageZ, false, false, .1, Of);       // just inside the shrunk box, no roof: in
		const bool bProbeIn = RefugeInside(false, -14.8, D.StageZ, true, true, .1, Of);    // the probe with a roof: in
		Of = 0;
		bool bBrief = RefugeInside(true, -13.9, D.StageZ, false, false, .3, Of) && RefugeInside(true, -13.9, D.StageZ, false, false, .3, Of); // out .6 s: still in
		bBrief &= RefugeInside(true, -15.5, D.StageZ, false, false, .1, Of) && Of == 0.;   // back in: the hold starts over
		bool bSill = true;
		for (int32 K = 0; K < 20; ++K) bSill &= RefugeInside(true, -14.3, D.StageZ, true, true, .1, Of); // on the sill, probe and roof in: stays
		Of = 0;
		bool bDeepHall = true;
		for (int32 K = 0; K < 30; ++K) bDeepHall &= RefugeInside(true, -27., 2160., false, false, .1, Of); // the hall: no roof found, no probe: still in
		Of = 0;
		const bool bLate = RefugeInside(true, -13., D.StageZ, false, false, .3, Of) && RefugeInside(true, -13., D.StageZ, false, false, .3, Of);
		const bool bGone = !RefugeInside(true, -13., D.StageZ, false, false, .3, Of);
		Check(bEdgeNo && bIn && bProbeIn && bBrief && bSill && bDeepHall && bLate && bGone && RefugeEnterX == -15.25,
			TEXT("the doorway: in at x <= -15.25 or by the probe with a roof; out only after .75 s past x -14 (or the probe or roof out); the deep hall needs no roof"));
	}
	return bOk;
}
