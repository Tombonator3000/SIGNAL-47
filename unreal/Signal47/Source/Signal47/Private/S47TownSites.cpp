#include "S47TownSites.h"
#include "S47CountyMap.h"
#include "S47TownPlantMask.h"
#include <atomic>
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "Engine/World.h"
#include "S47TownMap.h"
#include "HAL/IConsoleManager.h"
#include "S47Convent.h"
#include "S47PropCatalogue.h"
#include "S47GroundEdits.h"
#include "S47Relief.h"
#include "S47FreeformTerrain.h"
#include "S47Breather.h"
#include "S47SaroClip.h"
#include "S47CemeteryV2.h"
#include "S47EventPlaces.h"
#include "S47Fab1123.h"
#include "S47FarmWorld.h"
#include "S47Freeform.h"
#include "S47GrangePlan.h"
#include "S47Visitors.h"
#include "Components/PointLightComponent.h"
#include "Components/MaterialBillboardComponent.h"
#include "S47Image.h"
#include "Components/DecalComponent.h"
#include "S47Legs.h"
#include "S47Main.h"
#include "S47Audio.h"
#include "S47Ambience.h"
#include "S47OpenLand.h"
#include "S47Props.h"
#include "S47RoadTerrain.h"
#include "S47Three.h"
#include "S47Tripo1115.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47TownLevel.h"
#include "S47World.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Math/RotationMatrix.h"
#include "Engine/Texture2D.h"
#if WITH_EDITOR && PLATFORM_LINUX
#include "S47Flow.h"
#include "S47Startup.h"
#include "TimerManager.h"
#include "HAL/FileManager.h"
#include <sys/statvfs.h>
#endif
#include <limits>

DEFINE_LOG_CATEGORY_STATIC(LogS47TownSites, Log, All);

namespace S47TownSitesLocal
{
	// ---- THE TABLE: where each temporary box stands. Move one by changing its row. ----
	// X, Z: the middle of the site, road-local metres (x east, z south; the highway runs down x = 0, Caliche's street is z 2018 to
	// 2300). Yaw: degrees the whole site is turned, clockwise seen from above with north up (0: as drawn below, square to the
	// highway). The reasons are in the report of 9 November and in the comments under each site below.
	struct FSpot { const TCHAR* Id; double X, Z, Yaw; };
	const FSpot Spots[] = {
		{ TEXT("trailers"), -72, 1905, 0 },  // west of the highway, just north of the Mesa Diner: the first thing coming in from SARO
		{ TEXT("school"), 48, 2245, 0 },     // east side at the south end of town, behind the power line, facing the highway
		{ TEXT("grange"), -40, 2272, 0 },    // west side at the south end, past the last house, across from the school
		{ TEXT("baca"), 820, 1350, 0 },      // NEIGHBOR-20261108: the old rancher's place, alone on the flat under the east rim
		// N1110 (Caliche history): the Breather's tour entrance, a landmark and not a box: west of the town's fence (x -42), behind the
		// laundromat and the Plaza, facing the street. Its mouth looks east, its gate is 40 m from Main Street's west walk.
		{ TEXT("breather"), -62, 2146, 0 },
		// CHURCH (Tom, 13 November: "lag kirkegården bak også"): San Isidro's graveyard, a landmark and not a box: the plot behind the
		// church (its rear wall is road x 35.1, z 2090.9 to 2100.1), east of the town's lots, north of the waitress's yard (z 2108.5).
		{ TEXT("cemetery"), 49, 2095.5, 0 },
	};
	// Pale grey, as a model maker's grey box is, with the parts a shade apart so the shapes read.
	constexpr uint32 Grey = 0xb4b0a6, GreyDark = 0x8e8a82, GreyLight = 0xc9c5bb, Board = 0x2b2a27, Steel = 0x8b8e8a, CarA = 0x6f4a3c, CarB = 0x4d5866;
	const TCHAR* const CubePath = TEXT("/Engine/BasicShapes/Cube.Cube");
	const TCHAR* const CylPath = TEXT("/Engine/BasicShapes/Cylinder.Cylinder");
	const TCHAR* const SpherePath = TEXT("/Engine/BasicShapes/Sphere.Sphere");
	const TCHAR* const AddPath = TEXT("/Game/Web/Base/M_Web_Unlit_Add_2S.M_Web_Unlit_Add_2S");   // the web's unlit additive two-sided (the town's glows)
	const TCHAR* const LitPath = TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque");
	constexpr double StripM = 1.5, FineStripM = .25;  // FineStripM: a part turned on its own (a trailer, a car): its footprint within .25 m of its walls

	TMap<FString, TArray<S47TownSites::FSite::FDress>> DressOf; // each site's bought pieces as last read (Build)
	S47TownSites::FPart Box(double X, double Z, double W, double D, double H, uint32 Colour, bool bSolid = true)
	{
		S47TownSites::FPart P; P.X = X; P.Z = Z; P.W = W; P.D = D; P.H = H; P.Colour = Colour; P.bSolid = bSolid; return P;
	}
	// Fixed parts of the school plan only. The moving third swing belongs to Happenings.
	const TCHAR* SchoolYardGroup(const S47TownSites::FPart& P, int32 Index)
	{
		if (!P.bKeep) return nullptr;
		if (P.Group == TEXT("swings") && Index >= 4 && Index <= 12) return TEXT("swings");
		if (!P.Group.IsEmpty()) return nullptr; // never the optional dress groups, even without the pack
		if (Index == 2) return TEXT("flagpole");
		if (Index == 3) return TEXT("path");
		if (Index >= 32 && Index <= 43) return TEXT("fence");
		if (Index >= 50 && Index <= 56) return TEXT("rack");
		return nullptr;
	}

	// SCHOOL-V2 stage 3: the school's inside from its plan (~/Assets/signal47-free/own/caliche_school/src/school_plan.py: centimetres, x east,
	// y north, the south-west corner at 0,0; the model turned a quarter clockwise on the site, so the plan's north is the site's +x and the
	// plan's east the site's +z (south)). Walls with the doors as gaps, the floors and the stair, the lights.
	void SchoolInside(S47TownSites::FSite& S)
	{
		using namespace S47TownSites;
		// plan centimetres to the site's metres: py 1200 at ModelX, px 1400 at ModelZ
		const auto PX = [&S](double Py) { return S.ModelX + (Py - 1200) * .01; };
		const auto PZ = [&S](double Px) { return S.ModelZ + (Px - 1400) * .01; };
		constexpr double Door = 1.1, Wide = 2.0, T = .2;
		// a wall along the plan's y (at px, py from A to B) with gaps at the given py; as site rectangles
		const auto AlongY = [&](double Px, double A, double B, std::initializer_list<double> Gaps, double GapW = Door)
		{
			double From = A;
			TArray<double> G(Gaps);
			G.Sort();
			for (double Gy : G) { if (Gy - GapW * 50 > From) S.Walls.Add({ PX(From), PX(Gy - GapW * 50), PZ(Px) - T * .5, PZ(Px) + T * .5 }); From = Gy + GapW * 50; }
			if (B > From) S.Walls.Add({ PX(From), PX(B), PZ(Px) - T * .5, PZ(Px) + T * .5 });
		};
		const auto AlongX = [&](double Py, double A, double B, std::initializer_list<double> Gaps, double GapW = Door)
		{
			double From = A;
			TArray<double> G(Gaps);
			G.Sort();
			for (double Gx : G) { if (Gx - GapW * 50 > From) S.Walls.Add({ PX(Py) - T * .5, PX(Py) + T * .5, PZ(From), PZ(Gx - GapW * 50) }); From = Gx + GapW * 50; }
			if (B > From) S.Walls.Add({ PX(Py) - T * .5, PX(Py) + T * .5, PZ(From), PZ(B) });
		};
		// Which floor a wall holds on, by the height of the walker's feet over the ground floor (12 November, after Tom's d60: one list
		// for both floors let nobody rail the stair well, and the basement had no south wall): G the ground floor and the yard (feet
		// over -0.9), B the basement and the areaway (under -2.5), or every height (the shaft, the outer walls with a door on both floors).
		constexpr double GLo = -.9, BHi = -2.5, Every = 1e9;
		const auto Level = [&S](int32 From, double Lo, double Hi) { for (int32 I = From; I < S.Walls.Num(); ++I) { S.Walls[I].Lo = Lo; S.Walls[I].Hi = Hi; } };
		const auto Rect = [&](double Py0, double Py1, double Px0, double Px1) { S.Walls.Add({ PX(Py0), PX(Py1), PZ(Px0), PZ(Px1) }); };
		int32 N0 = 0;
		// the outer walls: E1 in the south (2 m), E3 east at py 2100 with E4 under it (every height: S2 climbs along that wall), the north wall
		AlongX(0, 0, 2800, { 1400 }, Wide);
		AlongX(2400, 0, 2800, {});
		AlongY(2800, 0, 2400, { 2100 });
		// the west wall: E2 at py 2100 on the ground floor, whole in the basement; and the basement's south retaining wall at py 1200
		N0 = S.Walls.Num(); AlongY(0, 0, 2400, { 2100 }); Level(N0, GLo, Every);
		N0 = S.Walls.Num(); AlongY(0, 1200, 2400, {}); AlongX(1200, 0, 2800, {}); Level(N0, -Every, BHi);
		// the corridor's walls: K1..K8 on the ground floor, K9..K12 in the basement, and the shaft's sides at every height
		N0 = S.Walls.Num(); AlongY(1200, 0, 1800, { 200, 600, 1100, 1700 }); AlongY(1600, 0, 1800, { 200, 600, 1100, 1700 }); Level(N0, GLo, Every);
		N0 = S.Walls.Num(); AlongY(1200, 1200, 1800, { 1400, 1700 }); AlongY(1600, 1200, 1800, { 1400, 1700 }); Level(N0, -Every, BHi);
		AlongY(1200, 1800, 2400, {}); AlongY(1600, 1800, 2400, {});
		// the wings' cross walls: D1 (px 300), D2 (800), D3 (300), D4 (2400); the basement's D5 under D3 and D6 under D4
		N0 = S.Walls.Num();
		AlongX(400, 0, 1200, { 300 }); AlongX(800, 0, 1200, { 800 }); AlongX(1600, 0, 1200, { 300 });
		AlongX(400, 1600, 2800, {}); AlongX(800, 1600, 2800, {}); AlongX(1600, 1600, 2800, { 2400 });
		Level(N0, GLo, Every);
		N0 = S.Walls.Num(); AlongX(1600, 0, 1200, { 300 }); AlongX(1600, 1600, 2800, { 2400 }); Level(N0, -Every, BHi);
		// the stair's doors S1a/S1b across the corridor at py 1800 and the spine wall between the flights
		AlongX(1800, 1200, 1600, { 1400 });
		constexpr double TopY = 1800 + 7.5 + 150, MidY = TopY + 28 * 9;   // the top landing's end, the mid landing (caliche_school.py)
		S.Walls.Add({ PX(TopY), PX(MidY), PZ(1400) - .08, PZ(1400) + .08 });
		// Tom, d60 ("fiks trappa"): the steel rail across the well's open edge on the top landing (the east half, over the lower flight),
		// on the ground floor only; and under the upper flight the nook is walled off in the basement (no headroom there).
		N0 = S.Walls.Num(); Rect(TopY - 5, TopY + 5, 1400, 1600); Level(N0, GLo, Every);
		N0 = S.Walls.Num(); Rect(TopY, TopY + 10, 1200, 1400); Level(N0, -Every, BHi);
		// the portal's wall before E1 and the pipe rails down its steps
		Rect(-40, 0, 1100, 1300); Rect(-40, 0, 1500, 1700); Rect(-352, -40, 1094, 1098); Rect(-352, -40, 1702, 1706);
		// E3's deck over the areaway: rails on its east side (down the steps too) and its north end, for one on the deck or in the yard
		N0 = S.Walls.Num(); Rect(1876, 2200, 2958, 2962); Rect(2198, 2202, 2800, 2962); Level(N0, GLo, Every);
		// E4's areaway and S2: the east retaining wall with its railing, the rail on the west side north of the building; the wall under
		// the deck's south edge in the areaway. The stair's top (py 2620 on) is open to the yard.
		Rect(1980, 2640, 3000, 3020); Rect(2400, 2600, 2780, 2800);
		N0 = S.Walls.Num(); Rect(1980, 2000, 2800, 3020); Level(N0, -Every, BHi);
		// Tom, d60 ("lag kjellervinduer"): the light wells before the basement windows, a curb and a rail round each (caliche_school.py WELLS)
		for (const double Py : { 1400.0, 1800.0, 2300.0 }) Rect(Py - 80, Py + 80, -90, 0);            // west wall: the storage, the boiler room
		for (const double Px : { 400.0, 900.0, 1900.0, 2400.0 }) Rect(2400, 2490, Px - 80, Px + 80);  // north wall: the boiler room, the archive
		// (none on the east wall: the land there lies 0.3 m under the yard and would stand in a well to the window's head)
		// floors: the flights and the mid landing first (they win over the ground floor's rectangle), the exits' landings and steps, then
		// the ground floor over the whole plan, the basement under its north half, and the yard
		S.Floors.Add({ PX(TopY), PX(MidY), PZ(1200), PZ(1400), 0, -1.7, TEXT("x") });
		S.Floors.Add({ PX(TopY), PX(MidY), PZ(1400), PZ(1600), -3.4, -1.7, TEXT("x") });
		S.Floors.Add({ PX(MidY), PX(2400), PZ(1200), PZ(1600), -1.7, -1.7, TEXT("x") });
		// The yard: the pad's level (0.6 m under the ground floor, the spec's Z_TERRAIN) from py -600 to 2700, px -400 to 3000 (E2's steps end on it), with
		// banks 5 m wide down to the land beyond; the exits' steps end on the pad, and the walker has the pad and its banks as floors.
		const double Yard = S.ModelLift - S.ModelFloorUp;
		S.PadX0 = PX(-600); S.PadX1 = PX(2700); S.PadZ0 = PZ(-400); S.PadZ1 = PZ(3000); S.PadBank = 5;
		// The pad is drawn as a ring a metre off the walls (the model's own apron lies in that metre, with the wells and the areaway open in it)
		S.PadTops.Add({ PX(-600), PX(-100), PZ(-400), PZ(3000) });
		S.PadTops.Add({ PX(2660), PX(2700), PZ(-400), PZ(3000) });
		S.PadTops.Add({ PX(-100), PX(2660), PZ(-400), PZ(-100) });
		const auto Pad = [&S](double MinX, double MaxX, double MinZ, double MaxZ, double Y0, double Y1, const TCHAR* Axis, bool bToLand = false)
		{
			FSite::FFloorPad R; R.MinX = MinX; R.MaxX = MaxX; R.MinZ = MinZ; R.MaxZ = MaxZ; R.Y0 = Y0; R.Y1 = Y1; R.Axis = Axis; R.bToLand = bToLand; S.Floors.Add(R);
		};
		// (as the model has them: a landing level with the floor, then the steps)
		Pad(PX(-240), PX(0), PZ(1100), PZ(1700), 0, 0, TEXT("x")); Pad(PX(-324), PX(-240), PZ(1100), PZ(1700), Yard, 0, TEXT("x"));       // E1
		Pad(PX(2000), PX(2200), PZ(-160), PZ(0), 0, 0, TEXT("x")); Pad(PX(2000), PX(2200), PZ(-244), PZ(-160), Yard, 0, TEXT("z"));       // E2, steps west
		Pad(PX(1960), PX(2200), PZ(2800), PZ(2960), 0, 0, TEXT("x")); Pad(PX(1876), PX(1960), PZ(2800), PZ(2960), Yard, 0, TEXT("x"));    // E3's deck, steps south along the wall
		Pad(PX(2000), PX(2200), PZ(2800), PZ(3000), -3.4, -3.4, TEXT("x")); Pad(PX(2200), PX(2620), PZ(2800), PZ(3000), -3.4, Yard, TEXT("x")); // E4's areaway under the deck, S2 north up to the yard
		S.Floors.Add({ PX(0), PX(2400), PZ(0), PZ(2800), 0, 0, TEXT("x") });
		S.Floors.Add({ PX(1200), PX(2400), PZ(0), PZ(2800), -3.4, -3.4, TEXT("x") });
		Pad(S.PadX0, S.PadX1, S.PadZ0, S.PadZ1, Yard, Yard, TEXT("x"));
		const double NaN = std::numeric_limits<double>::quiet_NaN(), Bk = S.PadBank;
		Pad(S.PadX1, S.PadX1 + Bk, S.PadZ0, S.PadZ1, Yard, NaN, TEXT("x"), true);   // the banks: east
		Pad(S.PadX0 - Bk, S.PadX0, S.PadZ0, S.PadZ1, NaN, Yard, TEXT("x"), true);   // west
		Pad(S.PadX0, S.PadX1, S.PadZ1, S.PadZ1 + Bk, Yard, NaN, TEXT("z"), true);   // south
		Pad(S.PadX0, S.PadX1, S.PadZ0 - Bk, S.PadZ0, NaN, Yard, TEXT("z"), true);   // north
		S.ModelFoot = { S.PadX0, S.PadX1, S.PadZ0, S.PadZ1 };
		// CALICHE-GROUND: no land inside the ring (the model's apron, its light wells, E4's areaway and S2 are open down to the basement's floor)
		S.GroundCuts.Add({ PX(-100), PX(2660), PZ(-100), PZ(3000) }); S.GroundCutY = -3.4;
		// lights: two fluorescent fixtures in each classroom, one in the office, the staff room, each WC and the stair, three down the
		// corridor; the basement rooms one each; and the lamp over E1 (the stand-in's stood 1.2 m inside the wall)
		// (modest: a night school lit by a few tubes left on, not a showroom; the first night run at 22:00 was twice this)
		const auto In = [&](double Px, double Py, double Over, float Lm = 210.f) { FSite::FLight L; L.X = PX(Py); L.Z = PZ(Px); L.Up = Over; L.Lumens = Lm; L.Reach = 7; S.Lights.Add(L); };
		for (const double Px : { 600.0, 2200.0 }) for (const double Py : { 1000.0, 1400.0, 1800.0, 2200.0 }) In(Px, Py, 3.3);
		In(600, 200, 3.3); In(600, 600, 3.3); In(2200, 200, 3.3, 130.f); In(2200, 600, 3.3, 130.f); In(1400, 2100, 3.3, 130.f);
		for (const double Py : { 300.0, 900.0, 1500.0 }) In(1400, Py, 3.3, 150.f);
		for (const double Px : { 600.0, 2200.0 }) for (const double Py : { 1400.0, 2000.0 }) In(Px, Py, -.7, 150.f);
		In(1400, 1500, -.7, 150.f);   // the basement corridor (dark in the first night run)
		{ FSite::FLight L; L.X = PX(-60); L.Z = PZ(1400); L.Up = 3.0; L.Lumens = 700.f; L.Reach = 16; L.bOutside = true; S.Lights.Add(L); }
	}
	// ---- GRANGE-SITE-20261123 (Tom 23 Nov: "skolen og Grange må få runder i blender"; S47GrangePlan.h, PLAN.md section 7.3) ----
	// The Grange hall as it stood before (M4's grey box with its TEMP board): the site without its model, and its model's stand-in.
	void GrangeBoxes(S47TownSites::FSite& S)
	{
		// A Grange hall: one big room for dances, meetings and bingo, gable end to the highway, a gravel lot in front.
		S.Sign = TEXT("GRANGE HALL (TEMP)"); S.Title = TEXT("the Grange hall"); S.MapName = TEXT("Grange Hall (temp)");
		S.Traits = ES47PlaceTrait::Town | ES47PlaceTrait::Road | ES47PlaceTrait::Lot | ES47PlaceTrait::Open;
		S.Radius = 16; S.Up = 26; S.NameSide = -1;
		S.PlaceX = 22; S.PlaceZ = 0; S.EntryX = 14.5; S.EntryZ = 0;
		S.Parts.Add(Box(0, 0, 28, 15, 6, Grey));                 // x -54 to -26, z 2264.5 to 2279.5
		S.Words.Add({ S.Sign, 14.06, 0, 4.2, 90, .9 });
	}
	// The model's dead tube (round 3: grange_plan.FIXTURES[6], caliche_grange.DEAD_FIXTURE, its lens plain M_AC): it gets no light.
	constexpr double GrangeDeadTubePx = 836.5, GrangeDeadTubePy = 522.0;
	// The light over the bingo tables (plan X 1127, Y 522: the third of GrangeInside's tubes, Px outer and Py inner, the dead tube at
	// 836.5/522 left out before it) that breathes at night (BuildLamps).
	constexpr int32 GrangeFlickTube = 2;
	// The hall's inside from its plan, as the school's (SchoolInside): the walker's walls with the doors as gaps, its floors, the
	// stage and its stairs, the steps and the ramp, the pad, the lights. Site metres; the model stands square (ModelYaw 0: the plan's
	// +X is the site's +x, its +Y the site's -z). The walls and floors are pasted from the plan's generator, never typed by hand:
	// python3 src/grange_plan.py --cpp in ~/Assets/signal47-free/own/caliche_grange (run it again after any change to the plan).
	void GrangeInside(S47TownSites::FSite& S)
	{
		using namespace S47TownSites;
		constexpr double Every = 1e9;
		// generated by caliche_grange/src/grange_plan.py --cpp (plan cm -> site metres; do not edit by hand, run it again)
		// walls: { MinX, MaxX, MinZ, MaxZ, Lo, Hi }
		S.Walls.Add({ -9.000, -8.550, 3.700, 3.900, -Every, Every });
		S.Walls.Add({ -7.650, -4.950, 3.700, 3.900, -Every, Every });
		S.Walls.Add({ -4.050, 12.000, 3.700, 3.900, -Every, Every });
		S.Walls.Add({ -8.550, -7.650, 3.700, 3.900, -Every, 0.60 });
		S.Walls.Add({ -9.000, 4.000, -3.900, -3.700, -Every, Every });
		S.Walls.Add({ 5.000, 12.000, -3.900, -3.700, -Every, Every });
		S.Walls.Add({ 11.800, 12.000, 0.800, 3.900, -Every, Every });
		S.Walls.Add({ 11.800, 12.000, -3.900, -0.800, -Every, Every });
		S.Walls.Add({ -9.000, -8.800, 0.500, 3.900, -Every, Every });
		S.Walls.Add({ -9.000, -8.800, -3.900, -0.500, -Every, Every });
		S.Walls.Add({ -9.000, -8.800, -0.500, 0.500, -Every, 0.60 });
		S.Walls.Add({ 9.540, 9.660, 3.150, 3.900, -Every, Every });
		S.Walls.Add({ 9.540, 9.660, 0.550, 2.350, -Every, Every });
		S.Walls.Add({ 9.540, 9.660, -2.350, -0.550, -Every, Every });
		S.Walls.Add({ 9.540, 9.660, -3.900, -3.150, -Every, Every });
		S.Walls.Add({ 9.600, 10.400, 1.540, 1.660, -Every, Every });
		S.Walls.Add({ 11.200, 12.000, 1.540, 1.660, -Every, Every });
		S.Walls.Add({ 9.600, 10.400, -1.660, -1.540, -Every, Every });
		S.Walls.Add({ 11.200, 12.000, -1.660, -1.540, -Every, Every });
		S.Walls.Add({ -6.100, -5.900, 2.700, 3.900, 0.60, Every });
		S.Walls.Add({ -6.100, -5.900, -3.900, -2.700, 0.60, Every });
		S.Walls.Add({ -5.050, -4.950, 2.600, 3.900, -Every, 0.60 });
		S.Walls.Add({ -5.050, -4.950, -1.600, 1.600, -Every, 0.60 });
		S.Walls.Add({ -5.050, -4.950, -3.900, -2.600, -Every, 0.60 });
		S.Walls.Add({ -9.000, -5.250, 7.300, 7.500, -Every, Every });
		S.Walls.Add({ -4.350, -3.000, 7.300, 7.500, -Every, Every });
		S.Walls.Add({ -9.000, -8.800, 3.900, 7.500, -Every, Every });
		S.Walls.Add({ -3.200, -3.000, 3.900, 7.500, -Every, Every });
		S.Walls.Add({ -6.060, -5.940, 7.150, 7.500, -Every, Every });
		S.Walls.Add({ -6.060, -5.940, 3.900, 6.250, -Every, Every });
		S.Walls.Add({ -7.530, -7.470, 3.900, 5.000, 0.30, Every });
		S.Walls.Add({ -7.700, -7.500, 4.970, 5.030, 0.30, Every });
		S.Walls.Add({ -7.730, -7.670, 5.000, 6.400, 0.30, Every });
		S.Walls.Add({ -8.800, -7.500, 3.900, 5.000, -Every, 0.60 });
		S.Walls.Add({ 12.000, 14.320, 0.950, 1.200, -Every, Every });
		S.Walls.Add({ 12.000, 14.320, -1.200, -0.950, -Every, Every });
		S.Walls.Add({ -10.330, -10.270, -3.700, 0.900, 0.30, Every });
		S.Walls.Add({ -10.300, -9.000, 0.870, 0.930, 0.30, Every });
		S.Walls.Add({ -10.300, -9.000, -0.900, 0.900, -Every, 0.60 });
		S.Walls.Add({ -11.600, -5.600, 8.870, 8.930, -0.50, Every });
		// floors: { MinX, MaxX, MinZ, MaxZ, Y0, Y1, Axis, bToLand } (Y0 at the low end of Axis in SITE terms)
		S.Floors.Add({ -3.600, 12.000, -3.900, 3.900, 0.00, 0.00, TEXT("x"), false });
		S.Floors.Add({ -5.000, -3.600, 2.600, 3.900, 0.00, 0.00, TEXT("x"), false });
		S.Floors.Add({ -5.000, -3.600, -1.600, 1.600, 0.00, 0.00, TEXT("x"), false });
		S.Floors.Add({ -5.000, -3.600, -3.900, -2.600, 0.00, 0.00, TEXT("x"), false });
		S.Floors.Add({ -9.000, -5.000, -3.900, 3.900, 0.90, 0.90, TEXT("x"), false });
		S.Floors.Add({ -5.000, -3.600, 1.600, 2.600, 0.90, 0.00, TEXT("x"), false });
		S.Floors.Add({ -5.000, -3.600, -2.600, -1.600, 0.90, 0.00, TEXT("x"), false });
		S.Floors.Add({ -9.000, -3.000, 6.400, 7.500, 0.00, 0.00, TEXT("x"), false });
		S.Floors.Add({ -7.700, -3.000, 5.000, 6.400, 0.00, 0.00, TEXT("x"), false });
		S.Floors.Add({ -7.500, -3.000, 3.900, 5.000, 0.00, 0.00, TEXT("x"), false });
		S.Floors.Add({ -9.000, -7.500, 3.900, 5.000, 0.90, 0.90, TEXT("x"), false });
		S.Floors.Add({ -9.000, -7.700, 5.000, 6.400, 0.90, 0.00, TEXT("z"), false });
		S.Floors.Add({ 12.000, 13.200, -0.950, 0.950, 0.00, 0.00, TEXT("x"), false });
		S.Floors.Add({ 13.200, 14.320, -0.950, 0.950, 0.00, -0.75, TEXT("x"), true });
		S.Floors.Add({ -5.600, -4.000, 7.500, 8.900, 0.00, 0.00, TEXT("x"), false });
		S.Floors.Add({ -5.600, -4.000, 8.900, 10.020, 0.00, -0.75, TEXT("z"), true });
		S.Floors.Add({ -11.600, -5.600, 7.500, 8.900, -0.75, 0.00, TEXT("x"), false });
		S.Floors.Add({ -10.300, -9.000, -0.900, 0.900, 0.90, 0.90, TEXT("x"), false });
		S.Floors.Add({ -10.300, -9.000, -3.700, -0.900, -0.75, 0.90, TEXT("z"), false });
		S.Floors.Add({ 3.800, 5.200, -5.100, -3.900, 0.00, 0.00, TEXT("x"), false });
		S.Floors.Add({ 3.800, 5.200, -6.220, -5.100, -0.75, 0.00, TEXT("z"), false });
		// (the steps' land end is the grade given, not the land asked for: kept off bToLand, so that a pad baked into the ground mesh,
		// S47GroundEdits::Baked, does not take the steps' own floors away with the banks')
		for (FSite::FFloorPad& F : S.Floors) if (!FMath::IsNaN(F.Y0) && !FMath::IsNaN(F.Y1)) F.bToLand = false;
		// What the model has and the generator does not yet (caliche_grange.py round 3): the pipe rail down E2's east side (X 497, from
		// the wall to the steps' foot) and the two down E4's steps (X 1283, 1417). The porch's cheek walls are the generator's own since
		// round 2. Every height: nobody steps off a landing's side or up onto it through a wall.
		S.Walls.Add({ -4.060, -4.000, 7.500, 10.020, -Every, Every });
		S.Walls.Add({ 3.800, 3.860, -6.220, -3.900, -Every, Every });
		S.Walls.Add({ 5.140, 5.200, -6.220, -3.900, -Every, Every });
		// The model's own ground (grange_layout.json "ModelFoot", the bounds of everything exported: the ramp's foot to the porch steps',
		// E4's steps to E2's) holds the truck and the plants; the pad (the bounds 1.5 m out, level with the land at the front steps) with
		// banks 3 m wide where the land falls away (5 at the school: here the north bank would reach the junked car by H08).
		S.ModelFoot = { -11.6, 14.32, -6.24, 10.04 };
		// TRUCK-FOOT-20261125: the truck is held by the hall itself (the walls above): the main block, the kitchen wing, the porch and
		// E1's steps, the stage door's landing (E3), the ramp, E2's landing and steps, E4's steps. Not the open ground between them.
		S.TruckFoot.Add({ -9.000, 12.000, -3.900, 3.900 });    // the main block (walls X -9 to 12, Z +-3.9)
		S.TruckFoot.Add({ -9.000, -3.000, 3.900, 7.500 });     // the kitchen wing
		S.TruckFoot.Add({ 12.000, 14.320, -1.200, 1.200 });    // the porch, its cheek walls and E1's steps
		S.TruckFoot.Add({ -10.330, -9.000, -3.700, 0.930 });   // E3: the stage door's landing and its stair
		S.TruckFoot.Add({ -11.600, -5.600, 7.500, 8.930 });    // the ramp
		S.TruckFoot.Add({ -5.600, -4.000, 7.500, 10.020 });    // E2's landing and steps
		S.TruckFoot.Add({ 3.800, 5.200, -6.220, -3.900 });     // E4's steps
		S.PadX0 = -13.1; S.PadX1 = 15.82; S.PadZ0 = -7.74; S.PadZ1 = 11.54; S.PadBank = 3;
		const double Yard = S.ModelLift - S.ModelFloorUp;   // -0.75: the land at the steps' feet (Z_GRADE)
		const auto Pad = [&S](double MinX, double MaxX, double MinZ, double MaxZ, double Y0, double Y1, const TCHAR* Axis, bool bToLand = false)
		{
			FSite::FFloorPad R; R.MinX = MinX; R.MaxX = MaxX; R.MinZ = MinZ; R.MaxZ = MaxZ; R.Y0 = Y0; R.Y1 = Y1; R.Axis = Axis; R.bToLand = bToLand; S.Floors.Add(R);
		};
		Pad(S.PadX0, S.PadX1, S.PadZ0, S.PadZ1, Yard, Yard, TEXT("x"));
		const double NaN = std::numeric_limits<double>::quiet_NaN(), Bk = S.PadBank;
		Pad(S.PadX1, S.PadX1 + Bk, S.PadZ0, S.PadZ1, Yard, NaN, TEXT("x"), true);   // the banks: east
		Pad(S.PadX0 - Bk, S.PadX0, S.PadZ0, S.PadZ1, NaN, Yard, TEXT("x"), true);   // west
		Pad(S.PadX0, S.PadX1, S.PadZ1, S.PadZ1 + Bk, Yard, NaN, TEXT("z"), true);   // south
		Pad(S.PadX0, S.PadX1, S.PadZ0 - Bk, S.PadZ0, NaN, Yard, TEXT("z"), true);   // north
		// Lights (PLAN.md 7.3): seven of the hall's surface fluorescent fixtures, two rows of four under its 3.8 m ceiling less the dead
		// one (400 lm, cool; left on low by day as the school's), and the lamps over the four ways out, warm: the gooseneck over E1 under
		// the porch hood, the one over the kitchen's screen door E2, bare bulbs over the stage door E3 (at the stage's level) and the
		// fire exit E4.
		const auto In = [&S](double Px, double Py, double Up, float Lumens, double Reach, bool bOutside)
		{
			const FVector2D At = S47GrangePlan::SiteXZ(Px, Py);
			FSite::FLight L; L.X = At.X; L.Z = At.Y; L.Up = Up; L.Lumens = Lumens; L.Reach = Reach; L.bOutside = bOutside; S.Lights.Add(L);
		};
		// (round 3: grange_plan.FIXTURES, two rows of five between the tie-beams; the west pair by the apron (X 545.5) gets no light of its
		// own, nor the model's dead tube at 836.5/522 (GrangeDeadTubePx/Py), so the hall has seven; GrangeFlickTube counts in this order)
		for (const double Px : { 836.5, 1127.0, 1417.5, 1708.5 }) for (const double Py : { 267.0, 522.0 })
			if (Px != GrangeDeadTubePx || Py != GrangeDeadTubePy) In(Px, Py, 3.7, 400.f, 8, false);
		In(2130, 390, 3.0, 600.f, 14, true);    // E1
		In(420, -390, 2.55, 350.f, 10, true);   // E2
		In(-30, 390, 3.3, 200.f, 8, true);      // E3, over the stage door's landing (0.9 + 2.4)
		In(1350, 810, 2.4, 200.f, 8, true);     // E4, under its small hood
	}
	// The site standing as its model (when /Game/Free/Town/caliche_grange is in this build and s47.place.GrangeV2 is 1). The box stays
	// as part 0, the stand-in, unseen while the model stands (as the school's); everything added here is the model's own: bKeep, and
	// Group "model", which Build hides with its colliders where the package is there but will not load.
	void GrangeModel(S47TownSites::FSite& S)
	{
		using namespace S47TownSites;
		S.Model = S47GrangePlan::ModelPath();
		// The pivot (the middle of the base of the bounds, Tools/freemodels) in the site's metres, from grange_layout.json "site" (round 3,
		// 23 Nov: bounds x -2.60..23.32, y -6.14..10.14 m in the plan). ModelLift: the footings 0.30 m into the land; the hall floor 1.05 m
		// over them. The self test checks the imported mesh's size against these; IMPORT.md: read them again after each Blender build.
		S.ModelX = 1.36; S.ModelZ = 1.90; S.ModelYaw = 0; S.ModelLift = .30; S.ModelFloorUp = 1.05;
		GrangeInside(S);
		constexpr uint32 Concrete = 0xa9a498, Plank = 0xcfc9bb, Tin = 0x8d8c86, Letters = 0xe9e5da, TankWhite = 0xd8d6cf;
		const auto Keep = [&S](FPart P, double Lift = 0, bool bRound = false) { P.Lift = Lift; P.bRound = bRound; P.bKeep = true; P.Group = TEXT("model"); S.Parts.Add(P); return S.Parts.Num() - 1; };
		const auto At = [](double Px, double Py) { return S47GrangePlan::SiteXZ(Px, Py); };
		const auto Lot = [&Keep](FPart P, double Lift = 0, bool bRound = false)
		{
			P.bLot = true;
			Keep(P, Lift, bRound);
		};
		// The yard (PLAN.md section 3, "Yard"; not in the GLB; caliche_grange.py's context: round 1's site places, the plan moved by the
		// front, X + 300, and the axis, Y - 60). The flagpole before the front steps, 6.5 m on a concrete foot.
		{ const FVector2D F = At(2550, 40); Lot(Box(F.X, F.Y, .1, .1, 6.5, Steel, false), 0, true); Lot(Box(F.X, F.Y, .4, .4, .2, Concrete, false)); }
		// The changeable-letter marquee at the lot's mouth, end on to the highway on two posts, its letters on both faces.
		{
			const FVector2D Mid = At(2950, -220);
			for (const double Py : { -320.0, -120.0 }) { const FVector2D P = At(2950, Py); Lot(Box(P.X, P.Y, .1, .1, 2.3, GreyDark, false)); }
			Lot(Box(Mid.X, Mid.Y, .2, 2.4, 1.0, Letters, false), 1.3);
			S.Words.Add({ TEXT("BINGO FRI 7 PM\nPOTLUCK SAT"), Mid.X + .11, Mid.Y, 1.8, 90, .2, false, true, true });
			S.Words.Add({ TEXT("BINGO FRI 7 PM\nPOTLUCK SAT"), Mid.X - .11, Mid.Y, 1.8, 270, .2, false, true, true });
		}
		// The privy in the west yard (H8, room_graph.json: plan -590, 630, site -14.9, -2.4): board and batten, 1.2 x 1.4 m, its door
		// standing open to the west, away from the hall, so one can step in and stand out of sight of the stage door. Its three walls hold
		// the walker; the open front does not.
		{
			Keep(Box(-14.325, -2.4, .05, 1.4, 2.1, Plank));               // the back (east) wall
			Keep(Box(-14.9, -3.075, 1.2, .05, 2.1, Plank));               // north
			Keep(Box(-14.9, -1.725, 1.2, .05, 2.1, Plank));               // south
			Keep(Box(-14.9, -2.4, 1.15, 1.35, .08, Plank, false));        // its floor boards
			Keep(Box(-14.9, -2.4, 1.45, 1.65, .08, Tin, false), 2.1);     // the roof, a tin sheet over all
			Keep(Box(-16.15, -3.07, 1.3, .04, 1.9, Plank, false), .1);    // the door, swung open flat to the west
		}
		// The 250-gal propane tank on its blocks north-west of the hall (H7: crouch behind it, on its north side): the farmyard's tank
		// (S47Lived, as the trailer court's), a white box of its size where that is not in the build. It holds the walker and the truck.
		{
			const int32 T = Keep(Box(-12.0, -5.7, 2.9, 1.03, 1.5, TankWhite, true));   // (plan -300, 960: H7 is its north side, Y 1060)
			S.Parts[T].Shell = TEXT("/Game/Lived/Farmyard/SM_Yard_PropaneTank.SM_Yard_PropaneTank"); S.Parts[T].bFoot = true;
		}
		// The gravel lot (lot gravel laid on the land, CHURCH's decal; flat pieces where it is not in the build): before the hall east of
		// the porch steps, and the big lot south of it beyond the ramp and E2's steps, to the town's south end. 4 m pieces half a metre
		// over each other, so each lies on the land and the edges thin out together.
		{
			const auto Lay = [&](double X0, double X1, double Z0, double Z1)
			{
				for (double X = X0 + 2; X - 2 < X1 - .5; X += 3.5) for (double Z = Z0 + 2; Z - 2 < Z1 - .5; Z += 3.5)
				{
					const int32 G = Keep(Box(X, Z, 4, 4, .03, 0xa89e88, false));
					S.Parts[G].bGround = true;
				}
			};
			Lay(15.0, 21.5, -7.5, 11.5);
			Lay(-11.0, 21.5, 11.6, 26.0);
		}
		// Its own sign, painted on the board in the front gable (caliche_grange.py: Y 330..570, 4.25 to 5.10 m over the floor, 5 cm proud
		// of the siding): the name and number are invented (PLAN.md decision 6, Tom may change them), cream on the dark board. Inside the
		// model's footprint, its height counts from the hall floor (Seat). Round 2 paints the lettering into M_Sign: these go then.
		S.Words.Add({ TEXT("CALICHE GRANGE No. 61"), 12.07, 0, 4.78, 90, .16, true, true });
		S.Words.Add({ TEXT("ORGANIZED 1914   IN ESSENTIALS, UNITY"), 12.07, 0, 4.44, 90, .07, true, true });
		// and the flyers in the glazed notice case on the wall south of the door (round 3: Y 205..265, 1.2 to 2.1 m)
		S.Words.Add({ TEXT("BINGO\nFRIDAY 7 PM\n\nPOTLUCK\nSATURDAY"), 12.08, 1.55, 1.65, 90, .055, true, true });
	}
	FVector2D Turn(double X, double Z, double YawDeg);   // (defined below)
	// ---- TRAILERS-LIVED-20261122 (Tom, 22 Nov: "the trailer park must look well lived in: people live there, a little trash, a little mess"). ----
	// Each of the eight homes dressed by hand as a 1986 trailer court: garbage cans by the steps, burn barrels, clothes lines, dog houses,
	// propane, tyres, crates and cardboard, bottles and scatter near the doors and in the gaps, lawn chairs with a cooler box, a kid's
	// bike, and a C-band satellite dish beside two homes. Every piece is non-solid (no collider: the walker goes among them), turns with its
	// lot and is placed from this one table (lot index, kind, U out from the trailer's axis (positive: the door side), V along it from the
	// lane end, own turn), its small extra turn drawn from a stream seeded by lot and row, so it is the same every game. A piece that would
	// stand on the lane (|z| < 3.5), on a home, on the 1.2 m before a step or the lane ends, on a car, under the tower or on another piece
	// is left out. s47.town.TrailerLived 0: none of it, and the cooler on each roof a box again.
	bool TrailerLivedOn();   // (defined below)
	enum class EProp : uint8 { Can, Barrel, Burn, Line, Dog, Tank, Bottle, Tyre, FabTyre, Crate, Card, Debris, Bottles, Bags, Chair, Cooler, Bike, Dish };
	struct FProp { int32 Lot; EProp Kind; double U, V, Yaw; };
	struct FSamp { double A, B, R; };   // a circle of a piece's footprint, in the piece's own frame
	TArray<FSamp, TInlineAllocator<3>> PropSamples(EProp Kind)
	{
		TArray<FSamp, TInlineAllocator<3>> Out;
		const auto Add = [&Out](double A, double B, double R) { FSamp Sm; Sm.A = A; Sm.B = B; Sm.R = R; Out.Add(Sm); };
		switch (Kind)
		{
		case EProp::Line: Add(-2.4, 0, .8); Add(0, 0, .8); Add(2.4, 0, .8); break;
		case EProp::Dog: Add(0, -.8, .75); Add(0, 0, .75); Add(0, .8, .75); break;
		case EProp::Tank: Add(-1, 0, .6); Add(0, 0, .6); Add(1, 0, .6); break;
		case EProp::Bike: Add(0, -.45, .35); Add(0, 0, .35); Add(0, .45, .35); break;
		case EProp::Burn: Add(0, 0, .75); break;
		case EProp::Dish: Add(0, 0, 1.6); break;
		case EProp::Can: Add(0, 0, .3); break;
		case EProp::Barrel: case EProp::Bags: Add(0, 0, .4); break;
		case EProp::Tyre: Add(0, 0, .45); break;
		case EProp::Debris: Add(0, 0, .5); break;
		case EProp::Bottle: Add(0, 0, .2); break;
		case EProp::Bottles: Add(0, 0, .25); break;
		case EProp::Card: case EProp::Cooler: Add(0, 0, .35); break;
		case EProp::FabTyre: case EProp::Crate: case EProp::Chair: Add(0, 0, .4); break;
		}
		return Out;
	}
	void DressTrailerCourt(S47TownSites::FSite& S, const S47TownSites::FTrailerCourt& Court)
	{
		using namespace S47TownSites;
		using K = EProp;
		static const FProp Props[] = {
		// lot 0: north, turquoise, 18.3 m
		{ 0, K::Can, 2.85, 5.7, 0 }, { 0, K::Can, 2.9, 14.7, 25 }, { 0, K::Bottle, 2.9, 8.4, 0 }, { 0, K::Chair, 5.7, 7.2, 140 },
		{ 0, K::Chair, 5.9, 9.4, 205 }, { 0, K::Cooler, 5.3, 8.3, 15 }, { 0, K::Bottles, 4.4, 1.9, 30 }, { 0, K::Burn, -5.2, 10.5, 0 },
		{ 0, K::Crate, -3.5, 4.4, 35 }, { 0, K::Card, -3.4, 5.6, 70 }, { 0, K::Tyre, -3.6, 15.8, 0 }, { 0, K::Bags, 3.1, 17.0, 0 },
		// lot 1: north, cream, 20.1 m
		{ 1, K::Can, 2.85, 5.5, 0 }, { 1, K::Barrel, 3.0, 15.0, 0 }, { 1, K::Tank, -4.4, 14.5, 0 }, { 1, K::Line, -5.6, 6.0, 90 },
		{ 1, K::FabTyre, 3.4, 19.0, 20 }, { 1, K::Debris, 4.4, 8.0, 0 }, { 1, K::Crate, -3.4, 18.4, 10 }, { 1, K::Bottles, 3.3, 11.0, 0 },
		{ 1, K::Bike, -4.0, 1.8, 80 },
		// lot 2: north, butter yellow, 16.5 m
		{ 2, K::Dish, 6.4, 8.4, 0 }, { 2, K::Can, 2.85, 5.4, 0 }, { 2, K::Can, 2.85, 1.9, 0 }, { 2, K::Bottle, 2.9, 8.3, 0 }, { 2, K::Burn, 4.9, 10.0, 0 },
		{ 2, K::Dog, -5.0, 6.5, 90 }, { 2, K::Crate, -3.3, 12.0, 20 }, { 2, K::Card, 3.2, 15.4, 0 }, { 2, K::Tyre, -3.4, 1.9, 0 },
		// lot 3: north, white, 19.2 m
		{ 3, K::Can, 2.9, 5.6, 0 }, { 3, K::Can, 2.85, 14.6, 0 }, { 3, K::Line, -5.6, 10.0, 90 }, { 3, K::Bottle, 2.9, 8.3, 0 },
		{ 3, K::Chair, 5.5, 6.8, 160 }, { 3, K::Cooler, 5.2, 8.0, 0 }, { 3, K::Debris, 3.6, 1.7, 0 }, { 3, K::Tyre, 3.6, 16.8, 0 },
		{ 3, K::Card, -3.4, 3.4, 0 }, { 3, K::Bags, 3.1, 17.9, 0 },
		// lot 4: south, salmon, 20.1 m
		{ 4, K::Can, 2.85, 5.5, 0 }, { 4, K::Barrel, 3.0, 16.2, 0 }, { 4, K::Bottle, 2.9, 8.3, 0 }, { 4, K::Burn, -5.0, 12.5, 0 },
		{ 4, K::Dog, -5.2, 4.6, 90 }, { 4, K::Chair, 5.4, 7.4, 150 }, { 4, K::Chair, 5.6, 9.6, 195 }, { 4, K::Card, -3.4, 9.0, 0 },
		{ 4, K::Tyre, 4.0, 18.4, 0 }, { 4, K::Bottles, 4.2, 1.8, 0 },
		// lot 5: south, pale blue, 16.5 m
		{ 5, K::Dish, -6.2, 9.5, 0 }, { 5, K::Can, 2.85, 5.4, 0 }, { 5, K::Can, 2.85, 14.5, 0 }, { 5, K::Bottle, 2.9, 8.2, 0 },
		{ 5, K::Bike, -4.0, 14.8, 100 }, { 5, K::Tyre, -3.5, 3.4, 0 }, { 5, K::Crate, 3.4, 15.9, 0 }, { 5, K::Debris, 3.8, 1.7, 0 },
		// lot 6: south, tan, 19.2 m
		{ 6, K::Chair, 5.5, 7.0, 170 }, { 6, K::Chair, 5.4, 9.2, 215 }, { 6, K::Cooler, 5.2, 8.1, 0 }, { 6, K::Burn, -5.0, 6.0, 0 },
		{ 6, K::Tank, -4.2, 15.0, 0 }, { 6, K::Can, 2.85, 5.5, 0 }, { 6, K::Bags, 3.1, 17.3, 0 }, { 6, K::Crate, -3.4, 10.4, 40 },
		{ 6, K::Card, -3.4, 11.5, 0 }, { 6, K::FabTyre, 3.0, 18.2, 0 },
		// lot 7: south, pale green, 18.3 m
		{ 7, K::Line, -5.6, 10.0, 90 }, { 7, K::Dog, 5.4, 15.8, 0 }, { 7, K::Can, 2.85, 5.6, 0 }, { 7, K::Can, 2.85, 14.6, 0 },
		{ 7, K::Bottle, 2.9, 8.4, 0 }, { 7, K::Tyre, 3.7, 1.8, 0 }, { 7, K::Debris, 4.2, 9.0, 0 }, { 7, K::Bottles, 4.0, 11.0, 0 },
		};
		const TCHAR* const Group = TEXT("trailer_lived");
		const FString Yard = TEXT("/Game/Lived/Farmyard/");
		const auto Fab = [](const TCHAR* Name) { return FString::Printf(TEXT("/Game/OvergrownFactoryENV/Meshes/Props/%s.%s"), Name, Name); };
		const FString PBurn = Yard + TEXT("SM_Yard_BurnBarrel.SM_Yard_BurnBarrel"), PLine = Yard + TEXT("SM_Yard_Clothesline.SM_Yard_Clothesline");
		const FString PDog = Yard + TEXT("SM_Yard_DogHouse.SM_Yard_DogHouse"), PTank = Yard + TEXT("SM_Yard_PropaneTank.SM_Yard_PropaneTank");
		const FString PTyre = TEXT("/Game/EastWing/Props/Workshop/SM_EW_TyreStack.SM_EW_TyreStack");
		TArray<FVector> Taken;   // x, z, radius of every piece placed
		int32 Placed = 0, Left = 0;
		for (int32 N = 0; N < UE_ARRAY_COUNT(Props); ++N)
		{
			const FProp& Pr = Props[N];
			if (!Court.Lots.IsValidIndex(Pr.Lot)) continue;
			const FTrailerLot& L = Court.Lots[Pr.Lot];
			const double Dir = L.bSouth ? -1. : 1.;
			FRandomStream Rnd(19860000 + Pr.Lot * 977 + N * 31);
			const double Jit = Rnd.FRandRange(-8., 8.);
			const int32 Pick = Rnd.RandRange(0, 3);
			const bool bDish = Pr.Kind == K::Dish;
			// (the dish faces south, toward the satellite, whatever the lot's turn; every other piece turns with its lot)
			const double Yaw = bDish ? -90. + Jit * 1.2 : L.Yaw + (L.bSouth ? 180. : 0.) + Pr.Yaw + Jit;
			const FVector2D C = FVector2D(L.X, L.Z) + Turn(Dir * Pr.U, Dir * (L.L * .5 - Pr.V), L.Yaw);
			// -- where it may stand
			bool bFits = C.X >= -50 && C.X <= 52 && FMath::Abs(C.Y) <= 30;
			TArray<FVector> Mine;
			for (const FSamp& Sm : PropSamples(Pr.Kind))
			{
				const FVector2D Q = C + Turn(Sm.A, Sm.B, Yaw);
				Mine.Add(FVector(Q.X, Q.Y, Sm.R));
			}
			for (const FVector& Q : Mine)
			{
				if (!bFits) break;
				if (FMath::Abs(Q.Y) - Q.Z < 3.5) { bFits = false; break; }   // the lane itself stays open
				for (const FTrailerLot& Other : Court.Lots)
				{
					const double OD = Other.bSouth ? -1. : 1.;
					const FVector2D In = Turn(Q.X - Other.X, Q.Y - Other.Z, -Other.Yaw);   // in that home's frame
					const double OU = OD * In.X, OV = Other.L * .5 - OD * In.Y;
					if (FMath::Abs(In.X) < 2.15 + Q.Z + .25 && FMath::Abs(In.Y) < Other.L * .5 + Q.Z + .25) bFits = false;   // on a home
					if (OU > 2.0 - Q.Z && OU < 4.35 + Q.Z && (FMath::Abs(OV - 3.7) < 1.1 + Q.Z || FMath::Abs(OV - 12.7) < 1.1 + Q.Z)) bFits = false;   // the 1.2 m before a step
					if (OV < 0 && OV > -(1.2 + Q.Z) && FMath::Abs(In.X) < 3.4 + Q.Z) bFits = false;   // the lane end
				}
				for (const FTrailerCar& Car : Court.Cars) if (FVector2D::Distance(FVector2D(Q.X, Q.Y), FVector2D(Car.X, Car.Z)) < 3.0 + Q.Z) bFits = false;
				if (FVector2D::Distance(FVector2D(Q.X, Q.Y), FVector2D(Court.TowerX, Court.TowerZ)) < 4.6 + Q.Z) bFits = false;
				for (const FVector& Was : Taken) if (FVector2D::Distance(FVector2D(Q.X, Q.Y), FVector2D(Was.X, Was.Y)) < (Q.Z + Was.Z) * .85) bFits = false;
			}
			if (!bFits) { ++Left; continue; }
			Taken.Append(Mine);
			++Placed;
			// -- what it is made of
			const int32 First = S.Parts.Num();
			// a box or cylinder: Mid is the height of its middle (0: it stands on the ground), Pitch tips it about its middle
			const auto Put = [&S, &C, Yaw, First, Group](double A, double B, double Wd, double Dp, double Ht, uint32 Colour, double Mid, bool bRound, double Tip)
			{
				const FVector2D At = C + Turn(A, B, Yaw);
				FPart Q = Box(At.X, At.Y, Wd, Dp, Ht, Colour, false);
				Q.Yaw = Yaw; Q.bRound = bRound; Q.Pitch = Tip; Q.Group = Group;
				if (Mid - Ht * .5 > .001) { Q.Lift = Mid - Ht * .5; Q.LiftFrom = First; }
				S.Parts.Add(Q);
			};
			// a model by its path (nothing where the pack is missing): stands by the foot of its own bounds, Lift over the piece's ground
			const auto Mesh = [&S, &C, Yaw, First, Group](const FString& Path, double A, double B, double Wd, double Dp, double Ht, double Lift, double Tip, double Turned)
			{
				const FVector2D At = C + Turn(A, B, Yaw);
				FPart Q = Box(At.X, At.Y, Wd, Dp, Ht, 0x8a8478, false);
				Q.Yaw = Yaw; Q.ShellYaw = Turned; Q.Shell = Path; Q.bFoot = true; Q.bShellOnly = true; Q.Pitch = Tip; Q.Group = Group;
				if (Lift > 0) { Q.Lift = Lift; Q.LiftFrom = First; }
				S.Parts.Add(Q);
			};
			switch (Pr.Kind)
			{
			case K::Can:   // a galvanized can and its lid
				Put(0, 0, .5, .5, .72, 0x9a9d98, 0, true, 0); Put(0, 0, .55, .55, .05, 0x777a76, .745, true, 0);
				break;
			case K::Barrel: Mesh(Fab(TEXT("SM_Barrel_02")), 0, 0, .68, .68, .9, 0, 0, 0); break;
			case K::Burn: Mesh(PBurn, 0, 0, 1.4, 1.4, .88, 0, 0, 0); break;
			case K::Line: Mesh(PLine, 0, 0, 7.06, 1.4, 2.3, 0, 0, 0); break;
			case K::Dog: Mesh(PDog, 0, 0, 2.2, 3.0, .93, 0, 0, 0); break;
			case K::Tank: Mesh(PTank, 0, 0, 2.9, 1.03, 1.5, 0, 0, 0); break;
			case K::Bottle:   // a propane bottle, faded white, its collar dark
				Put(0, 0, .32, .32, 1.0, 0xd0cdc2, 0, true, 0); Put(0, 0, .16, .16, .1, 0x6a6e6a, 1.05, true, 0);
				break;
			case K::Tyre: Mesh(PTyre, 0, 0, .8, .8, .55, 0, 0, 0); break;
			case K::FabTyre: Mesh(Fab(TEXT("SM_Tyres_01")), 0, 0, .7, .7, .25, 0, 90, 0); Mesh(Fab(TEXT("SM_Tyres_01")), 0, 0, .7, .7, .25, .34, 90, 40); break;
			case K::Crate:
			{
				static const TCHAR* const Crates[] = { TEXT("SM_WoodCrate_01"), TEXT("SM_Plastic_Crate02"), TEXT("SM_Plastic_Crate03"), TEXT("SM_Plastic_Crate04") };
				Mesh(Fab(Crates[Pick]), 0, 0, Pick ? .6 : .8, Pick ? .45 : .8, Pick ? .4 : .7, 0, 0, 0);
				break;
			}
			case K::Card: Mesh(Fab(TEXT("SM_CardBox_01")), 0, 0, .5, .4, .4, 0, 0, 0); Mesh(Fab(TEXT("SM_CardBox_01")), .55, .25, .5, .4, .4, 0, 0, 27); break;
			case K::Debris: Mesh(Fab(Pick & 1 ? TEXT("SM_DebrisCardBoard_02") : TEXT("SM_DebrisCardBoard_01")), 0, 0, 1.0, .8, .2, 0, 0, 0); break;
			case K::Bottles:   // one lying, one standing, one lying the other way
				Mesh(Fab(TEXT("SM_Bottle_01")), 0, 0, .1, .1, .28, 0, 90, 0); Mesh(Fab(TEXT("SM_Bottle_02")), .35, .2, .1, .1, .28, 0, 0, 0); Mesh(Fab(TEXT("SM_Bottle_01")), -.3, .3, .1, .1, .28, 0, 90, 130);
				break;
			case K::Bags: Mesh(Fab(TEXT("SM_GarbageBud_02")), 0, 0, .8, .8, .6, 0, 0, 0); break;
			case K::Chair:   // a folding lawn chair, aluminium and faded green webbing, facing the piece's +x
			{
				constexpr uint32 Web = 0x5d8a62, Alu = 0xb5b8b4;
				Put(0, 0, .52, .5, .04, Web, .30, false, 0);
				Put(-.25, 0, .04, .5, .42, Web, .52, false, 12);
				for (const double Lx : { -.22, .22 }) for (const double Lz : { -.21, .21 }) Put(Lx, Lz, .03, .03, .28, Alu, 0, false, 0);
				for (const double Lz : { -.26, .26 }) Put(0, Lz, .45, .03, .03, Alu, .5, false, 0);
				break;
			}
			case K::Cooler: Put(0, 0, .62, .4, .38, 0x3a62a0, 0, false, 0); Put(0, 0, .64, .42, .05, 0xe8e6de, .405, false, 0); break;
			case K::Bike:   // a kid's bike standing on its wheels, heading along the piece's z
				Put(0, -.42, .5, .5, .04, 0x262624, .25, true, 90); Put(0, .42, .5, .5, .04, 0x262624, .25, true, 90);
				Put(0, 0, .04, .85, .04, 0xa8302a, .40, false, 0); Put(0, .40, .03, .03, .45, 0xb5b8b4, .40, false, 0); Put(0, .40, .45, .03, .03, 0xb5b8b4, .66, false, 0);
				Put(0, -.30, .03, .03, .2, 0xb5b8b4, .45, false, 0); Put(0, -.30, .1, .2, .04, 0x262624, .56, false, 0);
				break;
			case K::Dish:   // a 1980s C-band dish: 3 m across on a short pole, tipped up toward the south, its feed on a rod
			{
				constexpr double Tilt = 38., Ct = .788, St = .616;   // cos and sin of Tilt
				Put(0, 0, .5, .5, .15, 0x8f8c84, 0, true, 0);
				Put(0, 0, .12, .12, 2.1, 0x8a8d88, 0, true, 0);
				Put(0, 0, 3.0, 3.0, .07, 0xd9d4c6, 2.1, true, Tilt);
				Put(-.65 * St, 0, .07, .07, 1.3, 0x59594f, 2.1 + .65 * Ct, true, Tilt);
				Put(-1.35 * St, 0, .24, .24, .14, 0x3a3a38, 2.1 + 1.35 * Ct, true, Tilt);
				break;
			}
			}
		}
		UE_LOG(LogS47TownSites, Display, TEXT("S47: temp sites: trailers lived in: %d pieces placed, %d left out (%d parts)"), Placed, Left, S.Parts.Num());
	}
	// The shapes on each site's own ground, before it is turned: x east, z south from the middle given in Spots.
	void Shape(S47TownSites::FSite& S)
	{
		using namespace S47TownSites;
		if (S.Id == TEXT("trailers"))
		{
			// A highway trailer court of the sixties: a gravel lane in from the highway, four single-wides each side of it end on to
			// the lane (14 by 60 to 70 feet, a little over 3 m to the roof on their skirting), two cars, and the court's own water
			// tower at the far end. The lane itself is open ground (the place for lights over it, and marks).
			S.Sign = TEXT("TRAILER PARK"); S.Title = TEXT("the trailer park by the highway"); S.MapName = TEXT("Trailer Park");
			S.Traits = ES47PlaceTrait::Open | ES47PlaceTrait::People | ES47PlaceTrait::Road | ES47PlaceTrait::Lot;
			S.Radius = 40; S.Up = 22; S.NameSide = -1; S.bNamedFinal = true;
			S.PlaceX = 12; S.PlaceZ = 0; S.EntryX = 58; S.EntryZ = 0;
			// TRIPO-1115 (Docs/Design/World/TrailerPark/TRIPO_TRAILERHUS.md): Tom's single-wide shell of each lot's length on each box,
			// when this build has it (Tools/tripo20261115); its lane end toward the lane (the north row's south end, the south row's
			// north end: turned half round), so the doors face east on the north row and west on the south row, by the cars.
			// TRAILERS-SPREAD-20261122: where each stands is the one table S47TownSites::TrailerCourt() (spread out, each a little turned).
			const FTrailerCourt& Court = TrailerCourt();
			TArray<int32, TInlineAllocator<8>> LotPartOf;   // each lot's shell part (the strings of lights hang from them)
			for (int32 I = 0; I < Court.Lots.Num(); ++I)
			{
				const FTrailerLot& L = Court.Lots[I];
				FPart P = Box(L.X, L.Z, 4.3, L.L, 3.3, L.Colour ? L.Colour : ((I % 2) != 0) != L.bSouth ? GreyLight : Grey);
				P.Yaw = L.Yaw; P.Shell = S47Tripo1115::SingleWidePath(L.L); P.ShellYaw = L.ShellYaw();
				S.Parts.Add(P);
				const int32 LotPart = S.Parts.Num() - 1;
				LotPartOf.Add(LotPart);
				// TRAILERS-SPREAD-20261122 (the 1986 photo target): small weathered steps under each door, a swamp cooler on the roof and a
				// darker skirting band on both long sides. Only on the spread court (Colour != 0). None is solid (the trailer's own
				// footprint holds the walker at the wall), each turned with the home about its middle (Turn), so no colliders, nothing per frame.
				if (L.Colour)
				{
					const double Dir = L.bSouth ? -1. : 1.;   // the door side: east on the north row, west on the south
					const FVector2D Mid(L.X, L.Z);
					const auto AddOn = [&S, &L, &Mid, LotPart](double LocalX, double LocalZ, double W, double D, double H, uint32 Colour, double Lift)
					{
						const FVector2D At = Mid + Turn(LocalX, LocalZ, L.Yaw);
						FPart Q = Box(At.X, At.Y, W, D, H, Colour, false); Q.Yaw = L.Yaw; Q.Lift = Lift; if (Lift > 0) Q.LiftFrom = LotPart; S.Parts.Add(Q);   // the roof cooler counts from the shell's own base (lot's lowest ground)
					};
					// (TRAILERPARK-TEXTURES-20261122: the steps keep their colour: they are weathered wood in Codex's detail sheet, and his Door set
					// is a door leaf's enamel, his Trim aluminium)
					for (const double FromEnd : { 3.7, 12.7 })   // each door's middle, from the lane end along the axis
						AddOn(Dir * (2.15 + .4), Dir * (L.L * .5 - FromEnd), .8, 1.0, .5, 0x7a6a55, 0);
					AddOn(Dir * .9, double((I % 3) - 1) * L.L / 12., 1.0, 1.0, .8, 0xb9b2a2, 3.3);
					S.Parts.Last().Tex = ETrailerTex::Trim;   // TRAILERPARK-TEXTURES-20261122: the cooler's box, where it is drawn as one, in the sheet aluminium
					// TRAILERS-LIVED-20261122: the real swamp cooler of the east wing on the roof where this build has it (the box when not)
					if (TrailerLivedOn()) { FPart& Cool = S.Parts.Last(); Cool.Shell = TEXT("/Game/EastWing/Props/Extras/SM_EW_SwampCooler.SM_EW_SwampCooler"); Cool.bFoot = true; }
					const uint32 Band = L.Colour == 0x8fc4bd ? 0x5f9a93 : 0x6f6d66;
					for (const double Side : { -1., 1. }) { AddOn(Side * 2.18, 0, .06, L.L, .6, Band, 0); S.Parts.Last().Tex = ETrailerTex::Skirting; }
				}
			}
			// TRAILERS-STRINGLIGHTS-20261122 (Tom 22 Nov, the dusk photo): three festoon strings between the homes (TrailerStrings(); none with
			// s47.town.TrailerLights 0 or on the old court). The wire is thin dark segments about 1.5 m long, tipped to follow the sag; a 7 cm
			// bulb hangs every .45 m (dull glass by day, emissive while the string's lamps are lit: FS47TownSites::StepLamps); a 3 m wooden pole
			// carries the third string's far end. All of it is non-solid and tiny, lifted over the ground counted from the string's first
			// end (its home's lowest ground, or the pole's), placed once from the one table, so nothing is made or searched per frame.
			for (const FTrailerString& St : TrailerStrings())
			{
				int32 From = LotPartOf.IsValidIndex(St.LotA) ? LotPartOf[St.LotA] : -1;
				if (St.bPole) { FPart Pole = Box(St.B.X, St.B.Y, .16, .16, 3.0, 0x6b5a45, false); Pole.bRound = true; S.Parts.Add(Pole); From = S.Parts.Num() - 1; }
				const double Len = TrailerStringLen(St);
				const int32 Segs = FMath::Max(2, FMath::CeilToInt(Len / 1.5)), Bulbs = FMath::Max(2, FMath::RoundToInt(Len / .45));
				for (int32 K = 0; K < Segs; ++K)
				{
					const FVector P0 = TrailerStringAt(St, double(K) / Segs), P1 = TrailerStringAt(St, double(K + 1) / Segs);
					const double Dx = P1.X - P0.X, Dz = P1.Y - P0.Y, Hor = FMath::Sqrt(Dx * Dx + Dz * Dz), Rise = P1.Z - P0.Z;
					FPart Wire = Box((P0.X + P1.X) * .5, (P0.Y + P1.Y) * .5, FMath::Sqrt(Hor * Hor + Rise * Rise), .03, .03, 0x1e1d1b, false);
					Wire.Yaw = FMath::RadiansToDegrees(FMath::Atan2(Dz, Dx)); Wire.Pitch = FMath::RadiansToDegrees(FMath::Atan2(Rise, Hor));   // the piece's x along the wire, its +x end rising with +Pitch
					Wire.Lift = (P0.Z + P1.Z) * .5 - .015; Wire.LiftFrom = From;
					S.Parts.Add(Wire);
				}
				for (int32 K = 0; K < Bulbs; ++K)
				{
					const FVector P = TrailerStringAt(St, (K + .5) / Bulbs);
					FPart Bulb = Box(P.X, P.Y, .07, .07, .07, 0xffc27a, false);   // (hangs its own radius and a socket under the wire)
					Bulb.bBulb = true; Bulb.Lift = P.Z - .07 - .035; Bulb.LiftFrom = From;
					S.Parts.Add(Bulb);
				}
			}
			for (const FTrailerCar& Car : Court.Cars)
			{
				FPart P = Box(Car.X, Car.Z, 1.8, 4.6, 1.45, &Car == Court.Cars ? CarA : CarB);
				P.Yaw = Car.Yaw;
				P.Shell = &Car == Court.Cars
					? TEXT("/Game/Free/ServiceFleet/SM_SaroPark_Sedan.SM_SaroPark_Sedan")
					: TEXT("/Game/Free/ServiceFleet/SM_SaroPark_Pickup.SM_SaroPark_Pickup");
				P.bFoot = true;
				S.Parts.Add(P);
			}
			// TRAILERS-LIVED-20261122: the court lived in (only on the spread court; s47.town.TrailerLived 0 leaves it as it was)
			if (TrailerLivedOn() && !Court.Lots.IsEmpty() && Court.Lots[0].Colour != 0) DressTrailerCourt(S, Court);
			// The water tower: four legs, a tank on them, a ladder's worth of height. Only the legs' square stops anyone.
			const double Tx = Court.TowerX, Tz = Court.TowerZ;
			const uint32 Legs = Court.LegColour ? Court.LegColour : Steel, TankPaint = Court.TankColour ? Court.TankColour : GreyLight;
			// (TRAILERPARK-TEXTURES-20261122: the legs in Codex's rusted tower steel, the footing in his concrete, the tank in his riveted tank
			// steel, 8 tiles round it and 2 up, as he made it for this tank; their colours where the sets are not here)
			for (const double Lx : { -2.2, 2.2 }) for (const double Lz : { -2.2, 2.2 }) { FPart Leg = Box(Tx + Lx, Tz + Lz, .3, .3, 14, Legs, false); Leg.Tex = ETrailerTex::TowerSteel; Leg.bTower = true; S.Parts.Add(Leg); }
			{ FPart Base = Box(Tx, Tz, 4.8, 4.8, 1, Steel); Base.H = .2; Base.Tex = ETrailerTex::Concrete; S.Parts.Add(Base); } // the legs' footing, for the colliders and the sheet
			{ FPart Tank = Box(Tx, Tz, 6.4, 6.4, 5, TankPaint, false); Tank.Lift = 14; Tank.bRound = true; Tank.Tex = ETrailerTex::TankSteel; Tank.bTower = true; S.Parts.Add(Tank); } // (PHOTO-LOOP-20261122: bTower, a landmark)
			// The sign by the highway: two posts and a board, end on to the road so both lanes read it.
			S.Parts.Add(Box(58, -1.3, .14, .14, 2.8, GreyDark, false));
			S.Parts.Add(Box(58, 1.3, .14, .14, 2.8, GreyDark, false));
			{ FPart B = Box(58, 0, .1, 3.2, 1.1, Board, false); B.Lift = 1.6; S.Parts.Add(B); }
			S.Words.Add({ TEXT("TRAILER PARK"), 58.07, 0, 2.15, 90, .4 });
			S.Words.Add({ TEXT("TRAILER PARK"), 57.93, 0, 2.15, 270, .4 });
			// And big on the tank, toward the highway, where a driver sees it first.
			S.Words.Add({ TEXT("TRAILER PARK"), Tx + 3.25, Tz, 16.5, 90, .75 });
		}
		else if (S.Id == TEXT("school"))
		{
			// A one-storey school of the fifties: a long classroom wing along the highway with its front door in the middle, and the
			// gymnasium behind it, taller, as the consolidated rural schools were built. A flagpole on the front lawn.
			S.Sign = TEXT("CALICHE SCHOOL (TEMP)"); S.Title = TEXT("the school at the south end of town"); S.MapName = TEXT("School (temp)");
			S.Traits = ES47PlaceTrait::Town | ES47PlaceTrait::Open | ES47PlaceTrait::Lot;
			S.Radius = 30; S.Up = 26; S.NameSide = 1;
			S.PlaceX = -26; S.PlaceZ = 0; S.EntryX = -18.5; S.EntryZ = 0;
			S.Parts.Add(Box(-12.5, 0, 11, 60, 4.2, Grey));          // the classroom wing: x 30 to 41, z 2215 to 2275
			S.Parts.Add(Box(5, -2, 24, 30, 8, GreyDark));            // the gym: x 41 to 65
			{ FPart Pole = Box(-25, 0, .14, .14, 9, Steel, false); Pole.bRound = true; Pole.bKeep = true; S.Parts.Add(Pole); }   // the flagpole: 4 m before the model's front steps (stage 2)
			S.Words.Add({ S.Sign, -18.06, 0, 3.1, 270, .9 });
			S.Words.Add({ TEXT("GYM (TEMP)"), -6.94, -2, 6.4, 270, .8 });
			// SCHOOL-V2-20261112 stage 2: the real school (Docs/Design/World/CalicheSchool_V2, ~/Assets/signal47-free/own/caliche_school),
			// 28 x 24 m, a basement under its north half. Its front door is in the middle of its south wall: turned a quarter clockwise it
			// faces the highway, the front steps at x 25.5 and the flagpole before them. The mesh's pivot is the middle of its base, 3.6 m
			// under the ground floor; the yard lies 0.6 m under the floor (the spec's Z_TERRAIN), so the pivot goes 3 m into the ground.
			S.Model = TEXT("/Game/Free/Town/caliche_school/StaticMeshes/caliche_school.caliche_school");
			S.ModelX = -8; S.ModelZ = 0; S.ModelYaw = 90; S.ModelLift = 3.0; S.ModelFloorUp = 3.6;
			SchoolInside(S);
			// Stage 3 (Tom): the school's outside, from the same boxes the sites are made of, kept beside the model. A footpath from the
			// highway's shoulder to the pad's front; the playground of the eighties south-west of the building, off the pad (swings, a
			// merry-go-round, a see-saw, monkey bars), inside a chain-link frame (posts and a top rail: the mesh itself is not drawn) with
			// gaps on the pad side and the south, so the way round the building (E2, the yard, E3 and E4) stays open; two benches; a bike
			// rack by the front steps. Nothing with a maker's name.
			{
				constexpr uint32 Galv = 0x9a9d99, Rubber = 0x2a2a2a, Concrete = 0xa9a498, Wood = 0x7a5a3c, Paint = 0x9c3b2e;
				S.Yards.Add({ -28, -5, 16, 30 });   // the playground's ground: no shrubs through the swings, and the truck keeps off
				const auto Keep = [&S](FPart P, double Lift = 0, bool bRound = false) { P.Lift = Lift; P.bRound = bRound; P.bKeep = true; S.Parts.Add(P); };
				const auto Post = [&](double X, double Z, double H, double Dia = .06, uint32 C = Galv) { Keep(Box(X, Z, Dia, Dia, H, C, true), 0, true); };
				// the footpath: 1.5 m of concrete from x -42 (the highway's shoulder) to the pad's edge at -26
				Keep(Box(-34, 0, 16, 1.5, .08, Concrete, false));
				int32 G0 = S.Parts.Num();
				const auto Group = [&S, &G0](const TCHAR* Name) { for (int32 I = G0; I < S.Parts.Num(); ++I) S.Parts[I].Group = Name; G0 = S.Parts.Num(); };
				// swings: two frames' posts, a top bar, two seats on their chains (x -20, z 19 to 25)
				for (const double Z : { 19.0, 25.0 }) Post(-20, Z, 2.5, .09);
				Keep(Box(-20, 22, .09, 6.2, .09, Galv, false), 2.42);
				for (const double Z : { 20.8, 23.2 }) { Keep(Box(-20, Z, .5, .22, .05, Rubber, false), .5); for (const double DZ : { -.2, .2 }) Keep(Box(-20, Z + DZ, .03, .03, 1.85, Galv, false), .55); }
				Group(TEXT("swings"));
				// the merry-go-round: a disc on a centre post, four bars (x -14, z 22)
				Keep(Box(-14, 22, 3, 3, .08, Paint, false), .32, true); Post(-14, 22, 1.1, .1);
				Keep(Box(-14, 22, 2.6, .04, .04, Galv, false), .9); Keep(Box(-14, 22, .04, 2.6, .04, Galv, false), .9);
				Group(TEXT("merry"));
				// the see-saw: a plank over its fulcrum (x -9, z 19)
				Keep(Box(-9, 19, 3, .25, .06, Wood, false), .55); Keep(Box(-9, 19, .3, .5, .5, Galv, true));
				Group(TEXT("seesaw"));
				// monkey bars: four posts, two rails and the rungs (x -24, z 24 to 27)
				for (const double X : { -25.5, -22.5 }) for (const double Z : { 24.0, 27.0 }) Post(X, Z, 2.1, .06);
				for (const double Z : { 24.0, 27.0 }) Keep(Box(-24, Z, 3.1, .04, .04, Galv, false), 2.05);
				for (int32 I = 0; I < 7; ++I) Keep(Box(-25.5 + I * .5, 25.5, .03, 3.0, .03, Galv, false), 2.05);
				Group(TEXT("monkey"));
				// the fence frame: posts every 3 m with a top rail, along z 29 (x -27 to -6) and x -6 (z 17 to 29), gaps at z 20 to 23
				// and x -15 to -12 (the way in and the way out), the pad's side open
				for (double X = -27; X <= -6.01; X += 3) if (X < -15.5 || X > -11.5) Post(X, 29, 1.25);
				Keep(Box(-21.5, 29, 11, .04, .04, Galv, false), 1.2); Keep(Box(-8.5, 29, 5, .04, .04, Galv, false), 1.2);
				for (double Z = 17; Z <= 29.01; Z += 3) if (Z < 19.5 || Z > 23.5) Post(-6, Z, 1.25);
				Keep(Box(-6, 18.5, .04, 3, .04, Galv, false), 1.2); Keep(Box(-6, 26.5, .04, 5, .04, Galv, false), 1.2);
				G0 = S.Parts.Num();
				// two benches facing the playground (x -26, z 20 and -10, z 26.5), and the bike rack by the steps' north side
				for (const FVector2D& At : { FVector2D(-26, 20), FVector2D(-10, 26.5) })
				{
					Keep(Box(At.X, At.Y, .4, 1.8, .06, Wood, false), .44);
					for (const double DZ : { -.75, .75 }) Keep(Box(At.X, At.Y + DZ, .35, .06, .44, Galv, true));
				}
				Group(TEXT("benches"));
				S.DressFile = TEXT("school_cosmos.json");
				for (int32 I = 0; I < 6; ++I) Keep(Box(-23.5, -4.5 + I * .5, .04, .04, .8, Galv, false), 0, true);
				Keep(Box(-23.5, -3.25, .04, 2.6, .04, Galv, false), .78);
			}
		}
		else if (S.Id == TEXT("baca"))
		{
			// An old homestead a long drive out: a flat-roofed adobe house, a shed, a stock tank, nothing else for a mile. Eloy Baca's
			// (S47Visitors): he has watched the sky from this porch for forty years, and is not always right about what he saw.
			S.Sign = TEXT("BACA PLACE (TEMP)"); S.Title = TEXT("the old Baca place under the east rim"); S.MapName = TEXT("Baca Place (temp)");
			S.Traits = ES47PlaceTrait::Farm | ES47PlaceTrait::Open | ES47PlaceTrait::Far | ES47PlaceTrait::People;
			S.Radius = 25; S.Up = 24; S.NameSide = 1;
			S.PlaceX = -8; S.PlaceZ = 12; S.EntryX = -8; S.EntryZ = 4.6;
			S.Parts.Add(Box(-8, 0, 10, 8, 3.6, Grey));               // the house, its porch side to the south
			S.Parts.Add(Box(10, -2, 7, 11, 4.2, GreyDark));          // the shed
			{ FPart Tank = Box(4, 13, 5, 5, 1.2, Steel); Tank.bRound = true; S.Parts.Add(Tank); }
			S.Words.Add({ S.Sign, -8, 4.06, 2.6, 180, .55 });
		}
		else if (S.Id == TEXT("breather"))
		{
			// N1110 (Caliche history, approved by Tom 10 November; S47Breather.h): the cave's tour entrance as the Trujillos keep it. An
			// outcrop of the hard caliche rock with a dark opening in its east face, a poured concrete surround and landing with a pipe
			// rail, a chain-link fence from the rock round the front with a padlocked gate, a sign on two posts, a bronze plaque on a
			// stone, and the stucco ticket hut. The rock and the fence stop the walker; nobody goes down tonight.
			S.Sign = TEXT("THE BREATHER"); S.Title = TEXT("the Breather, the cave west of Main Street"); S.MapName = TEXT("The Breather");
			S.Traits = ES47PlaceTrait::Town | ES47PlaceTrait::Open;
			S.Radius = 14; S.Up = 20; S.NameSide = -1; S.bLandmark = true;
			S.PlaceX = 4.5; S.PlaceZ = .3; S.EntryX = 6; S.EntryZ = .3;
			constexpr uint32 Rock = 0x8c7258, RockDark = 0x76604b, RockLight = 0x9e8468, Concrete = 0xaaa499, Dark = 0x050505, Mesh = 0x6f736f,
				Stucco = 0xd9c8a5, Roof = 0x7a4b33, Ply = 0x8a6a45, Green = 0x2f4a36, Bronze = 0x6b5530, Brass = 0xa08c48, Post = 0x4a3b2c, Card = 0xe6dfc8;
			const TCHAR* const Gate = TEXT("ff:breather:gate");
			const auto Add = [&S](double X, double Z, double W, double D, double H, uint32 Colour, bool bSolid, double Lift, const TCHAR* Use, bool bRound = false)
			{
				FPart P = Box(X, Z, W, D, H, Colour, bSolid); P.Lift = Lift; P.bRound = bRound; if (Use) P.Use = Use; S.Parts.Add(P);
			};
			// The outcrop: scanned closed desert cluster rocks keeping the cave portal (x=-0.47, z=0.3) open while replacing block cubes.
			Add(-4.5, .3, 8, 10, 3.6, Rock, true, 0, Gate);
			{ FPart& R0 = S.Parts.Last(); R0.Shell = TEXT("/Game/Licensed/Fab20261116/Meshes/SM_Fab1116_ClusterRock.SM_Fab1116_ClusterRock"); R0.bFoot = true; R0.ShellScale = FVector(2.5, 3.5, 4.5); }
			Add(-3.2, -6.2, 6, 3.6, 2.5, RockDark, true, 0, Gate);
			{ FPart& R1 = S.Parts.Last(); R1.Shell = TEXT("/Game/Licensed/Fab20261116/Meshes/SM_Fab1116_ClusterRock.SM_Fab1116_ClusterRock"); R1.bFoot = true; R1.ShellYaw = 35; R1.ShellScale = FVector(1.5, 1.35, 3.2); }
			Add(-3.8, 6.8, 5.4, 3.4, 2.1, RockLight, true, 0, Gate);
			{ FPart& R2 = S.Parts.Last(); R2.Shell = TEXT("/Game/Licensed/Fab20261116/Meshes/SM_Fab1116_ClusterRock.SM_Fab1116_ClusterRock"); R2.bFoot = true; R2.ShellYaw = -28; R2.ShellScale = FVector(1.6, 1.3, 2.7); }
			Add(-5.2, -.4, 5, 6.5, 1.5, RockDark, false, 2.5, nullptr);
			{ FPart& R3 = S.Parts.Last(); R3.Shell = TEXT("/Game/Licensed/Fab20261116/Meshes/SM_Fab1116_ClusterRock.SM_Fab1116_ClusterRock"); R3.bFoot = true; R3.ShellYaw = 15; R3.ShellScale = FVector(1.6, 2.1, 2.1); }
			// The mouth in its concrete surround, and the landing in front of it with its rail.
			Add(-.47, .3, .1, 2.0, 1.85, Dark, false, 0, Gate);
			Add(-.38, .3, .26, 2.6, .28, Concrete, false, 1.85, nullptr);
			for (const double Jz : { -.85, 1.45 }) Add(-.38, Jz, .26, .3, 1.85, Concrete, false, 0, nullptr);
			Add(1.4, .3, 3.6, 3.0, .14, Concrete, false, 0, nullptr);
			for (const double Rz : { -1.1, 1.7 })
			{
				for (const double Px : { .4, 2.8 }) Add(Px, Rz, .06, .06, 1.0, Steel, false, 0, nullptr, true);
				Add(1.6, Rz, 2.5, .05, .05, Steel, false, .95, nullptr);
			}
			// The fence at x 3.6 with its gate between z -0.9 and 1.5, and back to the rock at each end. The mesh panels and the gate's
			// top rail stop the walker.
			for (const double Fz : { -6.6, -3.75, -.9, 1.5, 4.35, 7.2 }) Add(3.6, Fz, .07, .07, 2.0, Steel, false, 0, nullptr, true);
			for (const double Cz : { -3.75, 4.35 }) { Add(3.6, Cz, .02, 5.7, 1.75, Mesh, true, .1, Gate); Add(3.6, Cz, .05, 5.7, .05, Steel, false, 1.85, nullptr); }
			Add(1.2, -6.6, 4.8, .02, 1.75, Mesh, true, .1, Gate);
			Add(1.2, 7.2, 4.8, .02, 1.75, Mesh, true, .1, Gate);
			Add(3.6, .3, .05, 2.4, .05, Steel, true, 1.75, Gate);
			Add(3.6, .3, .05, 2.4, .05, Steel, false, .12, nullptr);
			Add(3.6, .3, .05, .05, 1.8, Steel, false, 0, nullptr, true);
			Add(3.64, -.35, .02, .7, .45, Card, false, 1.0, Gate);
			Add(3.65, .3, .03, .14, .34, Steel, false, .85, Gate);
			Add(3.68, .3, .05, .07, .09, Brass, false, .82, Gate);
			S.Words.Add({ TEXT("CLOSED FOR\nTHE SEASON"), 3.66, -.35, 1.22, 90, .085 });
			// The sign, on two posts north of the gate, toward the street.
			const TCHAR* const SignUse = TEXT("ff:breather:sign");
			for (const double Sz : { -4.5, -1.7 }) Add(4.9, Sz, .1, .1, 2.6, Post, true, 0, SignUse);
			Add(4.9, -3.1, .08, 3.2, 1.3, Green, false, 1.2, SignUse);
			S.Words.Add({ TEXT("THE BREATHER\nCAVE TOURS\nCLOSED FOR THE SEASON"), 4.95, -3.1, 1.85, 90, .19, true });
			S.Words.Add({ TEXT("THE BREATHER\nCAVE TOURS\nCLOSED FOR THE SEASON"), 4.85, -3.1, 1.85, 270, .19, true });
			// The plaque, on a stone south of the gate.
			Add(4.4, 2.6, .7, .6, .9, RockLight, true, 0, TEXT("ff:breather:plaque"));
			Add(4.77, 2.6, .03, .5, .36, Bronze, false, .33, TEXT("ff:breather:plaque"));
			S.Words.Add({ TEXT("THE BREATHER\n1923"), 4.80, 2.6, .53, 90, .06, true });
			// The ticket hut: stucco, a flat roof, its window boarded for the winter, its door on the north side.
			const TCHAR* const Hut = TEXT("ff:breather:hut");
			Add(6.5, 9.5, 3.0, 3.2, 2.7, Stucco, true, 0, Hut);
			Add(6.5, 9.5, 3.5, 3.7, .22, Roof, false, 2.7, nullptr);
			Add(8.03, 9.2, .06, 1.1, .7, Ply, false, 1.0, Hut);
			Add(6.0, 7.87, .9, .06, 2.0, 0x5a4632, false, 0, Hut);
			S.Words.Add({ TEXT("TICKETS"), 8.07, 9.2, 2.1, 90, .2 });
		}
		else if (S.Id == TEXT("cemetery"))
		{
			// A small town's graveyard as New Mexico has them: a plot of bare ground 22 m square behind the church, a low fence of iron
			// pipe rail round it, a gravel path from the church's rear corner in at the west gate and straight through to the back.
			// The stones and the bench are bought pieces (Config/Props/church_cosmos.json; a grey box each without them). Three ways
			// through the fence (AGENTS.md, the rule of two routes): the gate to the church, a gap in the east side to the open
			// land, and a panel gone in the north side where a footpath comes in. The land rises 0.6 m from north to south, as
			// it lies: nothing is levelled, each piece stands on the ground under it.
			S.Sign = TEXT("SAN ISIDRO CEMETERY"); S.Title = TEXT("the cemetery behind the church"); S.MapName = TEXT("San Isidro Cemetery");
			S.Traits = ES47PlaceTrait::Town | ES47PlaceTrait::Open;
			S.Radius = 16; S.Up = 20; S.NameSide = 1; S.bLandmark = true;
			S.PlaceX = 0; S.PlaceZ = 0; S.EntryX = -12.4; S.EntryZ = 0;
			if (S47Convent::Present()) S.EntryX = -11.9;   // CHURCH-COLONIAL-20261113: clear of the sacristy's back wall (road x 36.2)
			constexpr double X0 = -11, X1 = 11, Z0 = -11, Z1 = 10, GateHalf = 1.1, NorthA = 3.0, NorthB = 4.8;
			constexpr uint32 Iron = 0x1d1d1b, Gravel = 0xa89e88, Dirt = 0x9a8a70;
			S.Yards.Add({ X0, X1, Z0, Z1 });
			const auto Add = [&S](double X, double Z, double W, double D, double H, uint32 Colour, bool bSolid, double Lift)
			{
				FPart P = Box(X, Z, W, D, H, Colour, bSolid); P.Lift = Lift; S.Parts.Add(P);
			};
			// A run of fence between two points of one side: a post every bay (2.2 m at most), three rails; the middle rail holds the walker.
			const auto Run = [&Add](double Ax, double Az, double Bx, double Bz)
			{
				const bool bAlongX = FMath::Abs(Bx - Ax) > FMath::Abs(Bz - Az);
				const double Len = bAlongX ? Bx - Ax : Bz - Az;
				const int32 Bays = FMath::Max(1, FMath::CeilToInt(Len / 2.2));
				for (int32 I = 0; I <= Bays; ++I)
				{
					const double T = double(I) / Bays, Px = Ax + (Bx - Ax) * T, Pz = Az + (Bz - Az) * T;
					Add(Px, Pz, .06, .06, 1.08, Iron, false, 0);
					if (I == Bays) break;
					const double Mx = Px + (Bx - Ax) * .5 / Bays, Mz = Pz + (Bz - Az) * .5 / Bays, L = Len / Bays;
					for (const double Up : { .22, .6, .98 }) Add(Mx, Mz, bAlongX ? L : .04, bAlongX ? .04 : L, .04, Iron, Up == .6, Up);
				}
			};
			// CHURCH-CEMETERY-20261113 (s47.place.CemeteryV2): the adobe wall and its pillars, the iron arch, the wire fence with its three low
			// places, the lamp's pole and the lived detail from code-made parts (S47CemeteryV2, which also hangs the gate and lights the lamp);
			// 0: the pipe rail and the open gate of boxes, as before. The paths below are the same either way.
			const bool bV2 = S47CemeteryV2::On();
			if (bV2) S47CemeteryV2::Shape(S);
			else
			{
				Run(X0, Z0, X0, -GateHalf); Run(X0, GateHalf, X0, Z1);       // west, the gate between
				Run(X1, Z0, X1, -GateHalf); Run(X1, GateHalf, X1, Z1);       // east, the gap to the open land
				Run(X0, Z0, NorthA, Z0); Run(NorthB, Z0, X1, Z0);            // north, a panel gone
				Run(X0, Z1, X1, Z1);                                         // south, whole (the neighbour's yard)
				// The gate: two taller posts with a bar over them, both leaves standing open into the plot.
				for (const double Gz : { -GateHalf, GateHalf })
				{
					Add(X0, Gz, .1, .1, 2.35, Iron, false, 0);
					const double Lz = Gz + (Gz < 0 ? .04 : -.04);
					for (const double Up : { .2, .98 }) Add(X0 + .55, Lz, 1.0, .03, .03, Iron, false, Up);
					for (const double Lx : { X0 + .3, X0 + .55, X0 + .8, X0 + 1.05 }) Add(Lx, Lz, .03, .03, .81, Iron, false, .2);
				}
				Add(X0, 0, .05, 2 * GateHalf, .05, Iron, false, 2.3);
			}
			// The paths: gravel from the church's south-east corner along its rear wall, in at the gate and through to the east gap;
			// a trodden footpath from the gap in the north side. Short pieces, so each lies on the land.
			const int32 Path0 = S.Parts.Num();
			// (the gravel's picture thins out at its edges, so the pieces lie half over each other and the path is whole)
			// CHURCH-COLONIAL-20261113: the mission church (S47Convent) has a back door on the axis, 2 m from the gate: the path starts
			// at that door's wall and the run round the old church's corner is not laid. Without the pack, as it was.
			const bool bConvent = S47Convent::Present();
			const double PathWest = bConvent ? S47Convent::BackDoorRoad().X - S.X : X0 - 2.85;   // the old church: 0.15 m off its rear wall
			for (double Px = PathWest + 1.6; Px < X1 - .4; Px += 1.5) Add(Px, 0, 3.2, 2.0, .03, Gravel, false, 0);   // to just out of the east gap
			if (!bConvent) for (double Pz = 1.2; Pz < 5.6; Pz += 1.4) Add(X0 - 1.5, Pz, 1.8, 3.0, .03, Gravel, false, 0);
			for (double Pz = Z0 - .6; Pz < -1.5; Pz += 1.3) Add((NorthA + NorthB) * .5, Pz, 1.3, 2.8, .02, Dirt, false, 0);
			for (int32 I = Path0; I < S.Parts.Num(); ++I) S.Parts[I].bGround = true;
			// The name, on a board on the fence north of the gate, read from the church's side (V2: on the arch over the gate).
			if (!bV2)
			{
				Add(X0 - .04, -2.2, .03, 1.5, .5, Board, false, .7);
				S.Words.Add({ TEXT("SAN ISIDRO\nCEMETERY"), X0 - .07, -2.2, .95, 270, .12, true });
			}
			S.DressFile = TEXT("church_cosmos.json");
		}
		else if (S.Id == TEXT("grange"))
		{
			GrangeBoxes(S);
			// GRANGE-SITE-20261123 (s47.place.GrangeV2): the real hall where its model is imported; without it, or with 0, the box as before
			if (S47GrangePlan::On() && S47GrangePlan::ModelHere()) GrangeModel(S);
		}
	}
	FVector2D Turn(double X, double Z, double YawDeg)
	{
		const double A = FMath::DegreesToRadians(YawDeg), C = FMath::Cos(A), S = FMath::Sin(A);
		return FVector2D(X * C - Z * S, X * S + Z * C);
	}
	bool Square(double YawDeg) { const double R = FMath::Fmod(FMath::Abs(YawDeg), 90.0); return R < 1e-6 || R > 90 - 1e-6; }
	// The width of the strips a part of this total yaw is cut into: 0 square (one exact box), narrow for a few degrees off square (a
	// wide strip would stand 1 m and more out of a long wall that drifts across it), else StripM.
	double StripWidth(double YawDeg)
	{
		if (Square(YawDeg)) return 0;
		const double R = FMath::Fmod(FMath::Abs(YawDeg), 90.0);
		return FMath::Min(R, 90 - R) < 10.0 ? FineStripM : StripM;
	}
	// d169 gate: the cars (turned 14 and 16 degrees) fell to the 1.5 m strips and stood 1.22 m out of their boxes. A part turned on its
	// own (the trailer court's) always has the fine strips; a part turned only with its site keeps the site's.
	double PartStripWidth(double SiteYaw, double PartYaw)
	{
		if (Square(SiteYaw + PartYaw)) return 0;
		return PartYaw != 0 ? FineStripM : StripWidth(SiteYaw + PartYaw);
	}
	// A part's corner (Kx, Kz = -1 or 1; 0, 0 the middle), site-local: its half-size turned by its own Yaw about its middle. Turn()
	// is also what ToRoad does with the site's Yaw, so positive is clockwise seen from above for both, and the stand-in box and the
	// shell (FRotator yaw = site Yaw + part Yaw, the same sign) turn the way the footprint does.
	FVector2D PartPoint(const S47TownSites::FPart& P, double Kx, double Kz)
	{
		return FVector2D(P.X, P.Z) + Turn(Kx * P.W * .5, Kz * P.D * .5, P.Yaw);
	}
	TAutoConsoleVariable<int32> CVarTrailerLived(TEXT("s47.town.TrailerLived"), 1,
		TEXT("TRAILERS-LIVED: 1 the trailer park lived in (garbage cans, burn barrels, clothes lines, dog houses, propane, tyres, crates, cardboard, bottles, lawn chairs, a cooler box, a kid's bike, two C-band dishes; the real swamp cooler on each roof), all of it walked through; 0 as it was before. Only on the spread court. Read once, when the town sites are first built: change it before the first Freeform scene."));
	bool TrailerLivedOn() { static const bool bOn = CVarTrailerLived.GetValueOnAnyThread() != 0; return bOn; }
	TAutoConsoleVariable<int32> CVarTrailerLights(TEXT("s47.town.TrailerLights"), 1,
		TEXT("TRAILERS-STRINGLIGHTS: 1 three strings of warm festoon bulbs between the trailer park's homes and a pole (lit 19:00 to 01:00 with their ground lamps, dull glass by day), 0 none, as before. Only on the spread court. Read once, when the town sites are first built: change it before the first Freeform scene."));
	TAutoConsoleVariable<int32> CVarTrailerHalos(TEXT("s47.town.TrailerHalos"), 0,
		TEXT("TRAILERS-HALOS: 1 a soft warm halo in the air at each lit porch light, the yard light and along the festoon strings, and a faint lit mist on the ground under each string lamp and porch light (additive, switched with the lamps, never by day), 0 none, as before. Only on the spread court. Made when the lamps are first built: change it before the first Freeform scene; 0 later hides them."));
	TAutoConsoleVariable<int32> CVarTrailerLife(TEXT("s47.town.TrailerLife"), 1,
		TEXT("TRAILERS-LIFE: 1 people live at the trailer park at night: a TV flickering blue-white behind the windows of three homes (19:30 to 23:30, slow, at most 1.5 swells a second) and a warm steady reading lamp in one, a radio playing low in one yard (19:00 to 00:30, heard within about 25 m, outdoors only) and a dog at one home that barks now and then within about 60 m (quiet in a happening's hush). 0 none, as before. Only on the spread court, at night, outdoors. The lights are made with the lamps (change it before the first Freeform scene; 0 later hides them); the radio and the dog read it live."));
	TAutoConsoleVariable<float> CVarTrailerHaloGain(TEXT("s47.town.TrailerHaloGain"), 2.f, TEXT("Trailer court halos: strength of the soft spot round each lamp and bulb group (read when the court's lamps are built)."));
	TAutoConsoleVariable<float> CVarTrailerMistGain(TEXT("s47.town.TrailerMistGain"), 1.f, TEXT("Trailer court halos: strength of the warm ground mist in each light pool (read when the court's lamps are built)."));
	// A soft radial spot as an additive unlit material (the same gradient and parameters as the town's glow dome, S47Happenings MakeTownDome).
	UMaterialInstanceDynamic* MakeSpot(UObject* Outer, uint32 Tint, float Gain, double Core)
	{
		UMaterialInterface* Add = LoadObject<UMaterialInterface>(nullptr, AddPath, nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (!Add || !Outer) return nullptr;
		constexpr int32 N = 64;
		TArray<FColor> Px; Px.SetNumUninitialized(N * N);
		for (int32 Y = 0; Y < N; ++Y) for (int32 X = 0; X < N; ++X)
		{
			const double Dx = (X + .5) / N * 2 - 1, Dy = (Y + .5) / N * 2 - 1, T = FMath::Min(1., FMath::Sqrt(Dx * Dx + Dy * Dy));
			const double K = 1 - T, V = FMath::Pow(K * K * (3 - 2 * K), Core);   // smooth to nothing at the rim; Core above 1 pulls it tighter
			const uint8 G = uint8(FMath::RoundToInt(255 * FMath::Pow(V, 1 / 2.2)));
			Px[Y * N + X] = FColor(G, G, G, uint8(FMath::RoundToInt(255 * V)));
		}
		UTexture2D* Tex = S47Image::FromPixels(Px, N, N);
		if (!Tex) return nullptr;
		UMaterialInstanceDynamic* D = UMaterialInstanceDynamic::Create(Add, Outer);
		D->SetVectorParameterValue(TEXT("Color"), S47Three::Hex(Tint) * Gain);
		D->SetVectorParameterValue(TEXT("MapU"), FLinearColor(1, 0, 0, 0)); D->SetVectorParameterValue(TEXT("MapV"), FLinearColor(0, 1, 0, 0));
		D->SetScalarParameterValue(TEXT("UseMap"), 1.f); D->SetTextureParameterValue(TEXT("Map"), Tex); D->SetScalarParameterValue(TEXT("UseInstanceColor"), 0.f);
		return D;
	}
	// CODEXART-20261122: the lit windows of the trailer park (the court's TV homes and the reading lamp) get Codex's window card on the wall, switched with their lamp.
	TAutoConsoleVariable<int32> CVarLivedWindows(TEXT("s47.town.LivedWindows"), 1,
		TEXT("CODEXART: 1 a lit window at night in the trailer park (a TV's blue, a curtain's lamp) and in Caliche's new homes shows Codex's picture of one (/Game/CodexArt/Windows, one per house, seeded), as the glow of a lamp behind the glass; 0 the plain glow, as before. The trailer park's cards are made with the lamps (read then; 0 later hides them); Caliche's are read when the homes are built."));
	TAutoConsoleVariable<int32> CVarTrailerSpread(TEXT("s47.town.TrailerSpread"), 1,
		TEXT("TRAILERS-SPREAD: 1 the trailer park grown lot by lot (unequal spacing, setbacks, each trailer and car a little turned, the water tower off the lane's axis), 0 the old straight rows. Read once, when the town sites are first built: change it before the first Freeform scene."));
	TAutoConsoleVariable<int32> CVarTrailerTextures(TEXT("s47.town.TrailerTextures"), 1,
		TEXT("TRAILERPARK-TEXTURES: 1 the trailer park's water tower (tank, legs, footing), its skirting plates and roof cooler boxes in Codex's material sets (/Game/TrailerPark, Tools/trailerpark_textures) where this build has them, each tiled to the part's own size; 0 their flat colours, as before. Without the sets it is as before either way; the Tripo shells keep their own texture. Read when the town sites are built: change it before the first Freeform scene."));
}

// ---------- TRAILERPARK-TEXTURES-20261122: Codex's material sets (Docs/Design/World/TrailerPark/README.md, texture_manifest.json) ----------
// Metres a tile covers, U by V, as Codex made them (TankSteel: 8 tiles round the 6.4 m tank and 2 up its 5 m). Tools/trailerpark_textures/
// trailerpark_sets.py holds the same table and checks it, this one and the manifest against each other. Caliche has no part to wear it
// yet (the lane is open ground, no box or decal of its own).
TConstArrayView<S47TownSites::FTrailerTexSet> S47TownSites::TrailerTexSets()
{
	using E = ETrailerTex;
	static const FTrailerTexSet Sets[] = {
		{ E::Siding, TEXT("Siding"), 1.2, 1.2 },
		{ E::Trim, TEXT("Trim"), 1.0, 1.0 },
		{ E::Door, TEXT("Door"), 1.0, 1.0 },
		{ E::Skirting, TEXT("Skirting"), 1.12, 1.12 },
		{ E::Roof, TEXT("Roof"), 2.4, 2.4 },
		{ E::TankSteel, TEXT("TankSteel"), 2.5132741228718345, 2.5 },
		{ E::TowerSteel, TEXT("TowerSteel"), 1.6, 1.6 },
		{ E::Concrete, TEXT("Concrete"), 1.25, 1.25 },
		{ E::Caliche, TEXT("Caliche"), 3.0, 3.0 },
	};
	return MakeArrayView(Sets);
}

FString S47TownSites::TrailerTexPath(ETrailerTex Kind)
{
	for (const FTrailerTexSet& T : TrailerTexSets()) if (T.Kind == Kind) return FString::Printf(TEXT("/Game/TrailerPark/Materials/MI_TP_%s.MI_TP_%s"), T.Name, T.Name);
	return FString();
}

FVector2D S47TownSites::TrailerTexTiles(const FPart& P, const FVector& Size)
{
	const FTrailerTexSet* Set = nullptr;
	for (const FTrailerTexSet& T : TrailerTexSets()) if (T.Kind == P.Tex) { Set = &T; break; }
	if (!Set) return FVector2D(1, 1);
	const double Across = FMath::Max(Size.X, Size.Y), Narrow = FMath::Min(Size.X, Size.Y);
	// (the engine's cylinder wraps its side once round in U and runs V up it; the engine's cube has each face on the whole 0..1 square, U along
	// the face and V up it on the sides: one tiling per part, so the broad side is the one made right, or the top where the part is a slab)
	if (P.bRound) return FVector2D(UE_DOUBLE_PI * Across / Set->TileU, Size.Z / Set->TileV);
	if (Size.Z < Narrow * .5) return FVector2D(Size.X / Set->TileU, Size.Y / Set->TileV);
	return FVector2D(Across / Set->TileU, Size.Z / Set->TileV);
}

const S47TownSites::FTrailerCourt& S47TownSites::TrailerCourt()
{
	static const FTrailerCourt Court = []
	{
		FTrailerCourt C;
		const bool bSpread = S47TownSitesLocal::CVarTrailerSpread.GetValueOnAnyThread() != 0;
		// The lots in lane order from the highway: X, L, setback (lane middle to lane end), yaw. The south row's lengths are the north's
		// shifted by one, as before. A lot is a hand's work: no two spaced or turned alike.
		struct FRow { double X, L, Setback, Yaw; };
		const FRow Old[2][4] = { { { 38, 18.3, 6, 0 }, { 20, 20.1, 6, 0 }, { 2, 16.5, 6, 0 }, { -16, 19.2, 6, 0 } },
		                         { { 38, 20.1, 6, 0 }, { 20, 16.5, 6, 0 }, { 2, 19.2, 6, 0 }, { -16, 18.3, 6, 0 } } };
		const FRow New[2][4] = { { { 40.5, 18.3, 6.0, 2.5 }, { 21.0, 20.1, 7.6, -3.5 }, { 3.5, 16.5, 5.8, 4.5 }, { -14.0, 19.2, 8.2, -1.5 } },
		                         { { 37.0, 20.1, 7.2, -4.0 }, { 17.5, 16.5, 5.8, 1.5 }, { -1.0, 19.2, 8.4, -2.5 }, { -18.0, 18.3, 6.4, 5.0 } } };
		for (int32 Row = 0; Row < 2; ++Row) for (int32 I = 0; I < 4; ++I)
		{
			const FRow& R = (bSpread ? New : Old)[Row][I];
			FTrailerLot L; L.X = R.X; L.L = R.L; L.Setback = R.Setback; L.Yaw = R.Yaw; L.bSouth = Row == 1;
			L.Z = (Row ? 1. : -1.) * (R.Setback + R.L * .5);
			L.bPorch = Row == 0 || I == 0 || I == 2;   // the north row's four and two of the south row's
			// Tom 22 Nov, after the 1986 photo target (Codex, gptref): each home its own faded paint, as bought one at a time over the
			// sixties: turquoise, cream, butter yellow, white; salmon, pale blue, tan, pale green. Within the panel tint's reach (1.2).
			static const uint32 Paint[2][4] = { { 0x8fc4bd, 0xcdc3a8, 0xd8c98a, 0xd6d4cc }, { 0xd4a99a, 0xa8b8cc, 0xb79c7c, 0xaabd96 } };
			if (bSpread) L.Colour = Paint[Row][I];
			C.Lots.Add(L);
		}
		C.Cars[0] = bSpread ? FTrailerCar{ 28, -11.5, 14 } : FTrailerCar{ 29, -11, 0 };
		C.Cars[1] = bSpread ? FTrailerCar{ 11, 11, -16 } : FTrailerCar{ 11, 11, 0 };
		C.TowerX = bSpread ? -41 : -40; C.TowerZ = bSpread ? -3 : 0;
		// The tank's chalky paint gone tan with rust, the legs rust brown (the photo target); 0 keeps the old grey and steel.
		if (bSpread) { C.TankColour = 0xa8957a; C.LegColour = 0x6e5140; }
		return C;
	}();
	return Court;
}

const TArray<S47TownSites::FTrailerLot>& S47TownSites::TrailerLots() { return TrailerCourt().Lots; }

FVector2D S47TownSites::TrailerPorch(const FTrailerLot& Lot)
{
	// 1.4 m to the door side of the trailer's axis (east on the north row, west on the south), .4 m inside its lane end (as it was: X + 1.4, -6.4),
	// turned with the trailer about its middle
	const double Dir = Lot.bSouth ? -1. : 1.;
	return FVector2D(Lot.X, Lot.Z) + S47TownSitesLocal::Turn(Dir * 1.4, Dir * (Lot.L * .5 - .4), Lot.Yaw);
}

const TArray<S47TownSites::FTrailerString>& S47TownSites::TrailerStrings()
{
	static const TArray<FTrailerString> Strings = []
	{
		TArray<FTrailerString> Out;
		const FTrailerCourt& C = TrailerCourt();
		if (S47TownSitesLocal::CVarTrailerLights.GetValueOnAnyThread() == 0 || C.Lots.Num() < 8 || C.Lots[0].Colour == 0) return Out;
		// a point on a home's wall: U out from its axis (positive: the door side), V along it from the lane end, turned with the home
		const auto Wall = [&C](int32 I, double U, double V)
		{
			const FTrailerLot& L = C.Lots[I]; const double Dir = L.bSouth ? -1. : 1.;
			return FVector2D(L.X, L.Z) + S47TownSitesLocal::Turn(Dir * U, Dir * (L.L * .5 - V), L.Yaw);
		};
		const auto Add = [&Out](const FVector2D& A, const FVector2D& B, double HA, double HB, double Sag, int32 Lot, bool bPole)
		{
			FTrailerString S; S.A = A; S.B = B; S.HA = HA; S.HB = HB; S.Sag = Sag; S.LotA = Lot; S.bPole = bPole; Out.Add(S);
		};
		// 3 m in from each lane end: 9 m or more from the lane's middle, the gaps between the homes
		Add(Wall(2, 2.15, 3.0), Wall(1, -2.15, 3.0), 2.8, 2.7, .55, 2, false);   // north row: lot 2's door side to lot 1's far wall, about 14 m
		Add(Wall(5, -2.15, 3.0), Wall(4, 2.15, 3.0), 2.8, 2.8, .6, 5, false);     // south row: lot 5 to lot 4, about 14.7 m
		Add(Wall(3, 2.15, 3.0), Wall(3, 2.15 + 9.0, 3.0), 2.8, 2.9, .45, 3, true);   // lot 3's roof edge on its door side across its yard to a 3 m pole, 9 m out
		return Out;
	}();
	return Strings;
}

FVector S47TownSites::TrailerStringAt(const FTrailerString& S, double T)
{
	const FVector2D P = FMath::Lerp(S.A, S.B, T);
	return FVector(P.X, P.Y, FMath::Lerp(S.HA, S.HB, T) - 4. * S.Sag * T * (1. - T));
}

double S47TownSites::TrailerStringTop()
{
	double Top = 0;
	for (const FTrailerString& S : TrailerStrings()) Top = FMath::Max(Top, FMath::Max(S.HA, S.HB));
	return Top;
}

// ---------- GRANGE-SITE-20261123: the Grange hall's plan (S47GrangePlan.h; grange_plan.py and room_graph.json, plan cm) ----------
namespace S47GrangePlanLocal
{
	TAutoConsoleVariable<int32> CVarGrangeV2(TEXT("s47.place.GrangeV2"), 1,
		TEXT("GRANGE-SITE: 1 the Grange hall stands as its Blender model where /Game/Free/Town/caliche_grange is imported: its rooms, doors and four ways out (the front doors, the kitchen's screen door, the stage door, the fire exit) hold the walker, the stage up two stairs, its pad, seven tubes inside (one breathing at night, the model's dead one dark) and a lamp over each door, the flagpole, the marquee, the gravel lot, a privy and a propane tank to hide by, its own painted sign; 0 the grey box with GRANGE HALL (TEMP), as before. Without the model it is the box either way. Read once, when the town sites are first built: change it before the first Freeform scene."));
}

TConstArrayView<S47GrangePlan::FRoom> S47GrangePlan::Rooms()
{
	// (round 3, 23 Nov: the main block 21 x 7.8 m, the front rooms a 2.4 m strip behind the partition at X 1860, the wing 6 x 3.6 m)
	static const FRoom Data[] = {
		{ TEXT("secretary"), TEXT("SECRETARY"), 1860, 2100, 0, 230, 0 },
		{ TEXT("anteroom"), TEXT("ANTEROOM"), 1860, 2100, 230, 550, 0 },
		{ TEXT("cloak"), TEXT("CLOAK ROOM"), 1860, 2100, 550, 780, 0 },
		{ TEXT("hall"), TEXT("HALL"), 400, 1860, 0, 780, 0 },
		{ TEXT("stage"), TEXT("STAGE"), 0, 400, 0, 780, .9 },
		{ TEXT("backroom"), TEXT("BACK ROOM"), 0, 300, -360, 0, 0 },
		{ TEXT("kitchen"), TEXT("KITCHEN"), 300, 600, -360, 0, 0 },
	};
	return MakeArrayView(Data);
}

TConstArrayView<S47GrangePlan::FOpening> S47GrangePlan::Openings()
{
	using E = EOpen;
	static const FOpening Data[] = {
		{ TEXT("E1"), TEXT("anteroom"), TEXT("front_lot"), 2100, 390, 0, 1.6, true, E::Exit },    // the double doors under the porch hood
		{ TEXT("K1"), TEXT("anteroom"), TEXT("hall"), 1860, 390, 0, 1.1, true, E::Door },          // the wicket door
		{ TEXT("D1"), TEXT("anteroom"), TEXT("secretary"), 1980, 230, 0, .8, false, E::Door },
		{ TEXT("D2"), TEXT("secretary"), TEXT("hall"), 1860, 115, 0, .8, true, E::Door },
		{ TEXT("D3"), TEXT("anteroom"), TEXT("cloak"), 1980, 550, 0, .8, false, E::Door },
		{ TEXT("D4"), TEXT("cloak"), TEXT("hall"), 1860, 665, 0, .8, true, E::Door },
		{ TEXT("K2"), TEXT("hall"), TEXT("kitchen"), 450, 0, 0, .9, false, E::Door },             // the swing door
		{ TEXT("D5"), TEXT("stage"), TEXT("backroom"), 90, 0, .9, .9, false, E::Door },           // from the stage's wing down the back stair
		{ TEXT("D6"), TEXT("backroom"), TEXT("kitchen"), 300, -280, 0, .9, true, E::Door },
		{ TEXT("E2"), TEXT("kitchen"), TEXT("south_lot"), 420, -360, 0, .9, false, E::Exit },     // the screen door: steps south, the ramp west
		{ TEXT("E3"), TEXT("stage"), TEXT("west_yard"), 0, 390, .9, 1.0, true, E::Exit },         // the stage door: its stair north along the wall
		{ TEXT("E4"), TEXT("hall"), TEXT("north_yard"), 1350, 780, 0, 1.0, false, E::Exit },      // the fire exit
		{ TEXT("S1"), TEXT("hall"), TEXT("stage"), 470, 180, .45, 1.0, false, E::Stair },
		{ TEXT("S2"), TEXT("hall"), TEXT("stage"), 470, 600, .45, 1.0, false, E::Stair },
	};
	return MakeArrayView(Data);
}

TConstArrayView<S47GrangePlan::FHide> S47GrangePlan::Hides()
{
	// (round 3: room_graph.json's own places; H7 is already the tank's far side from the hall, the tank's middle at Y 960)
	static const FHide Data[] = {
		{ TEXT("H1"), TEXT("stage"), 230, 560, .9, TEXT("stand"), TEXT("behind the closed north half of the main curtain") },
		{ TEXT("H2"), TEXT("stage"), 200, 65, .9, TEXT("stand"), TEXT("the south wing behind the proscenium, by D5") },
		{ TEXT("H3"), TEXT("backroom"), 40, -300, 0, TEXT("stand"), TEXT("behind the stage flats leaning off the west wall") },
		{ TEXT("H4"), TEXT("kitchen"), 395, -250, 0, TEXT("crouch"), TEXT("behind the work table island") },
		{ TEXT("H5"), TEXT("hall"), 1240, 48, 0, TEXT("stand"), TEXT("inside the tall storage cabinet on the south wall (one door ajar)") },
		{ TEXT("H6"), TEXT("cloak"), 1910, 740, 0, TEXT("sight"), TEXT("among the coats (breaks sight, not a safe hide)") },
		{ TEXT("H7"), TEXT("west_yard"), -300, 1060, Yard, TEXT("crouch"), TEXT("behind the propane tank") },
		{ TEXT("H8"), TEXT("west_yard"), -590, 630, Yard, TEXT("stand"), TEXT("in the privy") },
	};
	return MakeArrayView(Data);
}

TConstArrayView<S47GrangePlan::FShot> S47GrangePlan::Shots()
{
	// grange_plan.SHOTS (round 3: the front at plan 21.0 m, the axis at 3.9) without the two a walker cannot stand at (P_AIR, 26 m up,
	// and the plan view)
	static const FShot Data[] = {
		{ TEXT("C01"), 35, 22.4, .85, 12.5, 1.9, 2.2, false, TEXT("the front gable and the long north side: the steps, the stem wall, the roof's pitch, the chimney") },
		{ TEXT("C10"), 12.5, -30, .85, 10, 1.5, 2.0, false, TEXT("the long south side from the lot: the kitchen wing, the ramp, the window cooler, the swamp cooler") },
		{ TEXT("C09"), 30, -9, .7, 16, 4.4, 3.6, false, TEXT("close and low on the front gable, the wing beyond: eaves, rakes, wear") },
		{ TEXT("C08"), 33, 15.4, 1.0, 21, 3.9, 2.6, false, TEXT("the porch hood on its posts, the double door and its transom, the stem wall") },
		{ TEXT("C03"), 30.5, 3.9, .85, 21, 3.9, 3.4, false, TEXT("square on the entrance: the sign board, the door, the flanking windows, the cheek walls") },
		{ TEXT("P_SW"), -14, -14, 1.2, 6, 1.5, 1.8, false, TEXT("the back three-quarters: the stage door's stair, the ramp, the wing, the privy and the tank") },
		{ TEXT("P_NW"), -10, 23.4, 1.2, 9, 3.9, 2.0, false, TEXT("the north-west: the stage door's stair, the fire exit, the chimney") },
		{ TEXT("I_HALL"), 18, 3.9, 1.6, 2, 3.9, 1.8, true, TEXT("from the wicket door down the hall to the stage") },
		{ TEXT("I_STAGE"), 3.6, 3.9, 2.5, 20, 3.9, 1.4, true, TEXT("from the stage over the hall to the front") },
		{ TEXT("I_KITCHEN"), 4.5, .8, 1.6, 4.6, -3.2, 1.0, true, TEXT("through the swing door into the kitchen") },
		{ TEXT("I_BACK"), 2.6, -3, 1.6, .6, -.6, 1.3, true, TEXT("the back room: its stair up to D5, the flats") },
		{ TEXT("I_ANTE"), 22, 3.9, 1.6, 12, 3.9, 1.4, true, TEXT("from the porch steps through the front doors and the wicket door") },
	};
	return MakeArrayView(Data);
}

TConstArrayView<S47GrangePlan::FFoot> S47GrangePlan::Feet()
{
	static const FFoot Data[] = { { TEXT("E1"), 2360, 390 }, { TEXT("E2"), 420, -640 }, { TEXT("E3"), -65, 790 }, { TEXT("E4"), 1350, 1040 }, { TEXT("ramp"), -285, -430 } };
	return MakeArrayView(Data);
}

TConstArrayView<S47GrangePlan::FPlanBox> S47GrangePlan::Envelope()
{
	static const FPlanBox Data[] = { { 0, 2100, 0, 780 }, { 0, 600, -360, 0 } };
	return MakeArrayView(Data);
}

const TCHAR* S47GrangePlan::ModelPath() { return TEXT("/Game/Free/Town/caliche_grange/StaticMeshes/caliche_grange.caliche_grange"); }
bool S47GrangePlan::ModelHere() { return FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(FString(ModelPath()))); }
bool S47GrangePlan::On() { static const bool bOn = S47GrangePlanLocal::CVarGrangeV2.GetValueOnAnyThread() != 0; return bOn; }
bool S47GrangePlan::Chosen() { const S47TownSites::FSite* G = S47TownSites::Find(TEXT("grange")); return G && !G->Model.IsEmpty(); }

namespace S47TownSitesLocal
{
	// GRANGE-SITE-20261123: the walker over a model site's own tables, for the self test (no world): site metres, feet over the ground
	// floor, as AS47Walker and AS47Props::FloorAt take them. A wall holds the feet between its Lo and Hi within the walker's radius
	// (0.27 m; a part that stays beside the model holds at every height); a step goes onto the first of the site's floors there that is
	// no more than a metre over the feet, else the first; a bank's land end (NaN) is the yard's level here, and so is ground with no
	// floor. A 10 cm grid over the pad and its banks, the feet in 5 cm steps. Made once a test; nothing kept.
	struct FGrangeWalk
	{
		static constexpr double Cell = .1, Step = .05, R = .27, Low = -1.2;
		static constexpr int32 Levels = 64;
		double X0 = 0, Z0 = 0, Yard = S47GrangePlan::Yard;
		int32 NX = 0, NZ = 0, Leaks = 0;
		TArray<S47TownSites::FSite::FWall> Walls;
		TArray<S47TownSites::FSite::FFloorPad> Floors;
		TArray<bool> AlongZ;
		TArray<int32> WallStart, WallList, FloorStart, FloorList;   // each cell's walls and floors (the first of its run, then the next cell's)
		TArray<S47TownSites::FSite::FWall> Inside;                   // the building's ground (S47GrangePlan::Envelope) in site metres
		TBitArray<> Seen;
		void Make(const S47TownSites::FSite& S)
		{
			Walls = S.Walls;
			for (const S47TownSites::FPart& P : S.Parts) if (P.bSolid && P.bKeep) Walls.Add({ P.X - P.W * .5, P.X + P.W * .5, P.Z - P.D * .5, P.Z + P.D * .5 });
			Floors = S.Floors;
			AlongZ.Reset(); for (const S47TownSites::FSite::FFloorPad& F : Floors) AlongZ.Add(F.Axis == TEXT("z"));
			X0 = S.PadX0 - S.PadBank; Z0 = S.PadZ0 - S.PadBank;
			NX = FMath::Max(1, int32((S.PadX1 + S.PadBank - X0) / Cell) + 1); NZ = FMath::Max(1, int32((S.PadZ1 + S.PadBank - Z0) / Cell) + 1);
			WallStart.SetNumUninitialized(NX * NZ + 1); FloorStart.SetNumUninitialized(NX * NZ + 1);
			WallList.Reset(); FloorList.Reset();
			for (int32 C = 0; C < NX * NZ; ++C)
			{
				const double X = X0 + (C % NX) * Cell, Z = Z0 + (C / NX) * Cell;
				WallStart[C] = WallList.Num(); FloorStart[C] = FloorList.Num();
				for (int32 I = 0; I < Walls.Num(); ++I) { const S47TownSites::FSite::FWall& W = Walls[I]; if (X > W.MinX - R && X < W.MaxX + R && Z > W.MinZ - R && Z < W.MaxZ + R) WallList.Add(I); }
				for (int32 I = 0; I < Floors.Num(); ++I) { const S47TownSites::FSite::FFloorPad& F = Floors[I]; if (X >= F.MinX && X <= F.MaxX && Z >= F.MinZ && Z <= F.MaxZ) FloorList.Add(I); }
			}
			WallStart[NX * NZ] = WallList.Num(); FloorStart[NX * NZ] = FloorList.Num();
			Inside.Reset();
			for (const S47GrangePlan::FPlanBox& B : S47GrangePlan::Envelope())
			{
				const FVector2D A = S47GrangePlan::SiteXZ(B.X0, B.Y1), K = S47GrangePlan::SiteXZ(B.X1, B.Y0);
				Inside.Add({ A.X, K.X, A.Y, K.Y });
			}
		}
		double CellX(int32 C) const { return X0 + (C % NX) * Cell; }
		double CellZ(int32 C) const { return Z0 + (C / NX) * Cell; }
		int32 CellOf(double X, double Z) const { return FMath::Clamp(FMath::RoundToInt((Z - Z0) / Cell), 0, NZ - 1) * NX + FMath::Clamp(FMath::RoundToInt((X - X0) / Cell), 0, NX - 1); }
		static int32 Level(double Feet) { return FMath::Clamp(FMath::RoundToInt((Feet - Low) / Step), 0, Levels - 1); }
		double FloorAt(int32 C, double Ref) const
		{
			const double X = CellX(C), Z = CellZ(C);
			double First = std::numeric_limits<double>::quiet_NaN();
			for (int32 K = FloorStart[C]; K < FloorStart[C + 1]; ++K)
			{
				const S47TownSites::FSite::FFloorPad& F = Floors[FloorList[K]];
				const double T = AlongZ[FloorList[K]] ? (Z - F.MinZ) / FMath::Max(F.MaxZ - F.MinZ, 1e-6) : (X - F.MinX) / FMath::Max(F.MaxX - F.MinX, 1e-6);
				const double A = FMath::IsNaN(F.Y0) ? Yard : F.Y0, B = FMath::IsNaN(F.Y1) ? Yard : F.Y1;
				const double Y = A + (B - A) * T;
				if (Y <= Ref + 1.0) return Y;
				if (FMath::IsNaN(First)) First = Y;
			}
			return FMath::IsNaN(First) ? Yard : First;
		}
		bool Held(int32 C, double Feet, const TArray<FBox2D>& Shut) const
		{
			for (int32 K = WallStart[C]; K < WallStart[C + 1]; ++K) { const S47TownSites::FSite::FWall& W = Walls[WallList[K]]; if (Feet >= W.Lo && Feet <= W.Hi) return true; }
			const double X = CellX(C), Z = CellZ(C);
			for (const FBox2D& B : Shut) if (X > B.Min.X - R && X < B.Max.X + R && Z > B.Min.Y - R && Z < B.Max.Y + R) return true;
			return false;
		}
		bool In(double X, double Z, double Pad = 0) const
		{
			for (const S47TownSites::FSite::FWall& B : Inside) if (X > B.MinX + Pad && X < B.MaxX - Pad && Z > B.MinZ + Pad && Z < B.MaxZ - Pad) return true;
			return false;
		}
		// Everywhere the walker gets from a point with its feet there, the shut openings held at every height; true as soon as Stop says
		// so (then Seen is only part of it). Leaks: the yard's level reached inside the building, under a floor.
		bool Flood(const FVector2D& From, double Feet, const TArray<FBox2D>& Shut, TFunctionRef<bool(double X, double Z, double Feet)> Stop)
		{
			Seen.Init(false, NX * NZ * Levels); Leaks = 0;
			struct FState { int32 C; double Feet; };
			TArray<FState> Queue; Queue.Reserve(16384);
			const int32 C0 = CellOf(From.X, From.Y);
			Seen[C0 * Levels + Level(Feet)] = true; Queue.Add({ C0, Feet });
			for (int32 Head = 0; Head < Queue.Num(); ++Head)
			{
				const FState St = Queue[Head];
				const double X = CellX(St.C), Z = CellZ(St.C);
				if (Stop(X, Z, St.Feet)) return true;
				if (St.Feet <= Yard + .15 && In(X, Z, .3)) ++Leaks;
				const int32 I = St.C % NX, J = St.C / NX;
				for (int32 D = 0; D < 4; ++D)
				{
					const int32 NI = I + (D == 0 ? 1 : D == 1 ? -1 : 0), NJ = J + (D == 2 ? 1 : D == 3 ? -1 : 0);
					if (NI < 0 || NJ < 0 || NI >= NX || NJ >= NZ) continue;
					const int32 N = NJ * NX + NI;
					if (Held(N, St.Feet, Shut)) continue;
					const double F = FloorAt(N, St.Feet);
					const int32 Bit = N * Levels + Level(F);
					if (Seen[Bit]) continue;
					Seen[Bit] = true; Queue.Add({ N, F });
				}
			}
			return false;
		}
		// After a whole flood: whether it came within Tol metres of a point with its feet within HTol of Feet (Feet NaN: at any height).
		bool Reached(double X, double Z, double Feet, double Tol = .35, double HTol = .15) const
		{
			const int32 Rc = FMath::CeilToInt(Tol / Cell), CI = FMath::RoundToInt((X - X0) / Cell), CJ = FMath::RoundToInt((Z - Z0) / Cell);
			const int32 L0 = FMath::IsNaN(Feet) ? 0 : Level(Feet - HTol), L1 = FMath::IsNaN(Feet) ? Levels - 1 : Level(Feet + HTol);
			for (int32 J = FMath::Max(0, CJ - Rc); J <= FMath::Min(NZ - 1, CJ + Rc); ++J)
				for (int32 I = FMath::Max(0, CI - Rc); I <= FMath::Min(NX - 1, CI + Rc); ++I)
					for (int32 L = L0; L <= L1; ++L) if (Seen[(J * NX + I) * Levels + L]) return true;
			return false;
		}
	};
}

namespace S47TownSitesLocal { TSet<FString> ModelsUpSet; }
const TSet<FString>& S47TownSites::ModelsUp() { return S47TownSitesLocal::ModelsUpSet; }

namespace S47TownSitesLocal
{
	// This site alone. The hall, stairs and H7/H8 hides move together. Keep gravel,
	// flagpole, marquee and its lettering in the original road frame.
	bool FitGrange(S47TownSites::FSite& H, const S47TownSites::FSite& Lot, double PivotY, bool& bOriginal)
	{
		using namespace S47TownSites;
		const FBox2D Top = ModelRect(H, { H.PadX0, H.PadX1, H.PadZ0, H.PadZ1 });
		S47GroundEdits::FPad Pad;
		Pad.R.X = Top.GetCenter().X; Pad.R.Z = Top.GetCenter().Y;
		Pad.R.HalfX = Top.GetExtent().X; Pad.R.HalfZ = Top.GetExtent().Y;
		Pad.Y = PivotY + H.ModelLift - .02; Pad.Bank = H.PadBank; // Seat, in SurfaceY metres
		// Keep the original hall's legacy seating policy, including its imported height.
		bOriginal = H.Yaw == 0. && FMath::Abs(H.X - Lot.X) <= 1.e-8 && FMath::Abs(H.Z - Lot.Z) <= 1.e-8
			&& FMath::Abs(PivotY - 12.272881637573241) <= 1.e-8;
		bool bMissing = false;
		if (!S47GroundEdits::BakedSinglePad(H.Id, Pad, bMissing, !bOriginal))
		{
			if (!bMissing || !bOriginal) return false;
			UE_LOG(LogS47TownSites, Display, TEXT("S47 Grange: original pose, no installed pad record, using legacy seating"));
		}

		// Conservative local envelope only. North of it are H08 and its junker
		// (last edge z=2259.4); east is the highway. Never approve another lot.
		const FBox2D Plot(FVector2D(-58., 2260.), FVector2D(-18., 2288.));
		const FBox2D Bank = Top.ExpandBy(H.PadBank);
		if (!Plot.IsInside(Bank.Min) || !Plot.IsInside(Bank.Max)) return false;
		const auto Fixed = [&](double& X, double& Z)
		{
			const FVector2D V = ToRoad(Lot, X, Z) - FVector2D(H.X, H.Z);
			const FVector2D L = Turn(V.X, V.Y, -H.Yaw);
			X = L.X; Z = L.Y;
		};
		const FBox2D Building = ModelRect(H, H.ModelFoot);
		TArray<FBox2D> Furniture;
		for (FPart& P : H.Parts) if (P.bLot || P.bGround)
		{
			Fixed(P.X, P.Z); P.Yaw += Lot.Yaw - H.Yaw;
			for (const FBox2D& B : Footprint(H, P))
			{
				if (B.Intersect(Building)) return false;
				if (!P.bGround) Furniture.Add(B.ExpandBy(.27));
			}
		}
		for (FWords& W : H.Words) if (W.bLot) { Fixed(W.X, W.Z); W.Facing += Lot.Yaw - H.Yaw; }
		for (const FPart& P : H.Parts) if (P.bKeep && !P.bLot && !P.bGround)
			for (const FBox2D& B : Footprint(H, P))
			{
				if (!Plot.IsInside(B.Min) || !Plot.IsInside(B.Max)) return false;
				for (const FBox2D& F : Furniture) if (B.Intersect(F)) return false;
			}
		for (const FSite& Other : Sites()) if (Other.Id != H.Id)
		{
			if (!Other.Model.IsEmpty() && Bank.Intersect(ModelRect(Other, Other.ModelFoot))) return false;
			for (const FPart& P : Other.Parts) if (P.bSolid)
				for (const FBox2D& B : Footprint(Other, P)) if (Bank.Intersect(B)) return false;
		}
		return true;
	}
	// Start from all six sites only once. A rejected site stays absent, and
	// changing a different owner must not reset an already placed building.
	bool UpdatePlacement(TArray<S47TownSites::FSite>& Plan, const FString& Id, const S47TownSites::FSite* Site)
	{
		if (Site && Site->Id != Id) return false;
		if (Plan.IsEmpty()) Plan = S47TownSites::Sites();
		const int32 Index = Plan.IndexOfByPredicate([&](const auto& Row){ return Row.Id == Id; });
		if (Index == INDEX_NONE) return false;
		if (Site) Plan[Index] = *Site;
		else Plan.RemoveAt(Index);
		return true;
	}

}

namespace S47TownSitesLocal
{
	// The admission check and both seating passes must use identical banks and floor levels.
	void MakeSiteGround(const S47TownSites::FSite& Site, double Pivot,
		TArray<S47GroundEdits::FPad>& Pads, TArray<S47GroundEdits::FCut>& Cuts)
	{
		using namespace S47TownSites;
		const auto RectOf = [&](const FSite::FWall& R)
		{
			const FBox2D B = ModelRect(Site, R);
			S47GroundEdits::FRect O;
			O.X = B.GetCenter().X; O.Z = B.GetCenter().Y;
			O.HalfX = B.GetExtent().X; O.HalfZ = B.GetExtent().Y;
			return O;
		};
		// The apron stands two centimetres above the terrain, independent of comparison tolerance.
		const auto Pad = [&](const FSite::FWall& Area, double Bank)
		{
			S47GroundEdits::FPad P; P.R = RectOf(Area);
			P.Y = Pivot + Site.ModelLift - .02; P.Bank = Bank;
			Pads.Add(P);
		};
		Pad({Site.PadX0, Site.PadX1, Site.PadZ0, Site.PadZ1}, Site.PadBank);
		for (const auto& Yard : Site.Yards) Pad(Yard, 3.);
		for (const auto& Hole : Site.GroundCuts)
		{
			S47GroundEdits::FCut K; K.R = RectOf(Hole);
			K.Y = Pivot + Site.ModelFloorUp + Site.GroundCutY;
			Cuts.Add(K);
		}
	}

	bool SchoolShift(const FVector& Delta)
	{
		return !Delta.ContainsNaN() && FMath::Abs(Delta.X) <= 1.e-5 && Delta.Y >= -1.e-5 && Delta.Y <= 10.00001;
	}
}

// Check before other systems read the plan, and again just before the site loop.
// No partial claims. A school in a loaded Town is one owner with 30 fixed yard parts.
void FS47TownLevel::PlaceSchool(bool bInvalid, const AS47Web* Web)
{
	using namespace S47TownSites;
	using namespace S47TownSitesLocal;
	if (!Layer.Get()) return;
	const FString Id = TEXT("school");
	const FSite* Base = Find(Id);
	if (!Base || Base->Model.IsEmpty()) return;
	const auto Reject = [&](const TCHAR* Why)
	{
		UpdatePlacement(PlacedSites, Id, nullptr);
		UE_LOG(LogS47TownSites, Error, TEXT("S47 school: %s, no runtime copy or plan"), Why);
	};
	if (Web && !Find(Id, Web)) return; // rejected at load
	const auto Part = [&](FName Key, const FString& Path) -> UStaticMeshComponent*
	{
		auto* C = Parts.FindRef(Key).Get();
		auto* A = C ? C->GetOwner() : nullptr;
		if (!SingleHallKey(A, Key) || A->GetLevel() != Layer.Get() || A->GetRootComponent() != C
			|| !C->IsRegistered() || C->GetAttachParent() || !IsValid(C->GetStaticMesh())
			|| C->GetStaticMesh()->GetPathName() != Path || C->GetComponentTransform().ContainsNaN()
			|| C->BodyInstance.GetCollisionEnabled(false) != ECollisionEnabled::QueryOnly
			|| C->GetCollisionResponseToChannel(ECC_Visibility) != ECR_Block
			|| C->GetCollisionResponseToChannel(ECC_GameTraceChannel1) != ECR_Block) return nullptr;
		return C;
	};
	const FName Key = RemodelKey(Id, TEXT("Model"));
	auto* C = Part(Key, Base->Model);
	if (bInvalid || !C || !C->GetComponentScale().Equals(FVector::OneVector, 1.e-6)
		|| !C->GetComponentQuat().Equals(FRotator(0, Base->Yaw + Base->ModelYaw, 0).Quaternion(), 1.e-7))
	{ Reject(TEXT("invalid or duplicate school owner")); return; }
	const FVector Road = S47Legs::ORIGINS(TEXT("road"));
	const FVector2D Model = ToRoad(*Base, Base->ModelX, Base->ModelZ);
	const FVector Location = C->GetComponentLocation();
	const FVector Delta = Location - S47Three::ToUE(FVector(Road.X + Model.X, Road.Y, Road.Z + Model.Y));
	if (!SchoolShift(Delta)) { Reject(TEXT("unsupported translation")); return; }
	const double Pivot = S47Three::ToThree(Location).Y - Road.Y;
	FSite S = *Base;
	S.Z += Delta.Y * .01;
	const bool Moved = FMath::Abs(Delta.Y) > 1.e-5;
	if (Web && (FMath::Abs(Find(Id, Web)->Z - S.Z) > 1.e-7
		|| (Moved && (!S47FreeformTerrain::IsOn(Web) || !S47Relief::Active()))))
	{ Reject(TEXT("changed pose or inactive relief")); return; }

	TArray<S47GroundEdits::FPad> Pads; TArray<S47GroundEdits::FCut> Cuts;
	MakeSiteGround(S, Pivot, Pads, Cuts);
	bool Missing = false;
	if (Pads.Num() != 2 || Cuts.Num() != 1 || (!S47GroundEdits::BakedLayout(Id, Pads, Cuts, Missing, true)
		&& !(Missing && !Moved && FMath::Abs(Pivot - 7.929466903686524) <= 1.e-7)))
	{ Reject(TEXT("mismatched terrain or basement")); return; }

	int32 Fixed = 0;
	for (int32 I = 0; I < S.Parts.Num(); ++I)
	{
		const auto& P = S.Parts[I];
		const TCHAR* Group = SchoolYardGroup(P, I);
		if (!Group) continue;
		const FName Role = RemodelKey(Id, FString::Printf(TEXT("Yard_%s_%03d"), Group, I));
		auto* Yard = Part(Role, P.bRound ? CylPath : CubePath);
		const FVector2D At = ToRoad(S, P.X, P.Z);
		if (!Yard || Yard->Mobility != EComponentMobility::Movable
			|| FVector::Dist2D(Yard->GetComponentLocation(), S47Three::ToUE(FVector(Road.X + At.X, 0., Road.Z + At.Y))) > 1.e-4
			|| !Yard->GetComponentQuat().Equals(FRotator(P.Pitch, S.Yaw + P.Yaw, 0).Quaternion(), 1.e-7)
			|| FVector::Dist2D(Yard->GetComponentScale(), FVector(P.W, P.D, 1.)) > 1.e-6
			|| Yard->GetComponentScale().Z <= 0.)
		{ Reject(*Role.ToString()); return; }
		++Fixed;
	}
	if (Fixed != 30) { Reject(TEXT("incomplete fixed yard")); return; }
	if (!Web && Moved && !UpdatePlacement(PlacedSites, Id, &S)) { Reject(TEXT("missing site")); return; }
	if (Web)
	{
		UE_LOG(LogS47TownSites, Display, TEXT("S47 school placement dy_cm=%.6f parts=%d floor=%.6f"), Delta.Y, Fixed, Pivot + S.ModelFloorUp);
	}
}

// The Grange has a single authored root with a separable roadside lot.
// Preserve the source plan. Its local origin is offset from the imported mesh pivot.
void FS47TownLevel::PlaceGrange(bool bInvalid)
{
 using namespace S47TownSites;
 const FString Id = TEXT("grange");
 const FSite* Base = Find(Id);
 if (!Base || Base->Model.IsEmpty()) return; // GrangeV2 off or optional pack absent
 bGrange = true;
 const FName Key = RemodelKey(Id, TEXT("Model"));
 auto* C = Parts.FindRef(Key).Get();
 auto* Owner = C ? C->GetOwner() : nullptr;
 const auto Reject = [&]()
 {
  bGrangeMoved = false;
  S47TownSitesLocal::UpdatePlacement(PlacedSites, Id, nullptr);
  UE_LOG(LogS47TownSites, Error, TEXT("S47 Grange: incompatible map placement, no runtime copy or plan"));
 };
 if (bInvalid || !SingleHallKey(Owner, Key) || Owner->GetLevel() != Layer.Get()
     || Owner->GetRootComponent() != C || !C->IsRegistered()
     || !C->GetStaticMesh() || C->GetStaticMesh()->GetPathName() != Base->Model
     || C->GetComponentTransform().ContainsNaN() || !C->GetComponentScale().Equals(FVector::OneVector, 1.e-6))
 { Reject(); return; }
 // The walker's rectangles and floor slopes are axis-aligned. Never approximate a diagonal.
 const double Yaw = 90. * FMath::RoundToInt((C->GetComponentRotation().Yaw - Base->ModelYaw) / 90.);
 if (!C->GetComponentQuat().Equals(FRotator(0, Yaw + Base->ModelYaw, 0).Quaternion(), 1.e-7))
 { Reject(); return; }
 HallFrame = C->GetComponentTransform();
 const FVector P = S47Three::ToThree(C->GetComponentLocation()) - S47Legs::ORIGINS(TEXT("road"));
 const FVector2D Origin = FVector2D(P.X, P.Z) - S47TownSitesLocal::Turn(Base->ModelX, Base->ModelZ, Yaw);
 // A height-only edit must also agree with the installed ground.
 if (FMath::Abs(Yaw) != 180. && Yaw != 0.) { Reject(); return; }
 FSite H = *Base;
 H.X = Origin.X; H.Z = Origin.Y; H.Yaw = Yaw;
 bool bOriginal = false;
 if (!S47TownSitesLocal::FitGrange(H, *Base, P.Y, bOriginal)) { Reject(); return; }
 if (bOriginal) return;
 if (!S47TownSitesLocal::UpdatePlacement(PlacedSites, Id, &H)) { Reject(); return; }
 bGrangeMoved = true;
 UE_LOG(LogS47TownSites, Display, TEXT("S47 Grange editor plan origin=%.6f,%.6f yaw=%.0f pivot=%s"), H.X,H.Z,H.Yaw,*P.ToString());
}

UStaticMeshComponent* FS47TownLevel::ClaimGrange(const AS47Web* Web)
{
 if (!bGrange) return nullptr;
 const FString Id = TEXT("grange");
 const auto* G = PlacedSites.IsEmpty() ? S47TownSites::Find(Id)
     : PlacedSites.FindByPredicate([&](const auto& Row){ return Row.Id == Id; });
 if (!G) return nullptr; // already rejected during Load
 // Load runs before Reconcile. Only the original pose may use the legacy flat ground.
 if (bGrangeMoved && (!S47FreeformTerrain::IsOn(Web) || !S47Relief::Active()))
 {
  PlaceGrange(true);
  return nullptr;
 }
 const FName Key = RemodelKey(Id, TEXT("Model"));
 auto* C = Parts.FindRef(Key).Get();
 auto* Owner = C ? C->GetOwner() : nullptr;
 if (SingleHallKey(Owner, Key) && Owner->GetLevel() == Layer.Get() && Owner->GetRootComponent() == C
     && C->IsRegistered() && IsValid(C->GetStaticMesh()) && C->GetStaticMesh()->GetPathName() == G->Model
     && !C->GetComponentTransform().ContainsNaN() && C->GetComponentTransform().Equals(HallFrame, 1.e-7))
 {
  const FVector Road = S47Legs::ORIGINS(TEXT("road"));
  const FVector2D At = S47TownSites::ToRoad(*G, G->ModelX, G->ModelZ);
  const FTransform Plan(FRotator(0, G->Yaw + G->ModelYaw, 0), S47Three::ToUE(FVector(Road.X + At.X, 0, Road.Z + At.Y)));
  if (auto* Hall = Claim(Key, &Plan)) return Hall;
 }
 // Revalidate before the site loop. Never abort the other five sites on a stale hall.
 PlaceGrange(true);
 return nullptr;
}

const TArray<S47TownSites::FSite>& S47TownSites::Sites(const AS47Web* Web)
{
	using namespace S47TownSitesLocal;
	static const TArray<FSite> All = []
	{
		TArray<FSite> Out;
		for (const FSpot& Spot : Spots)
		{
			FSite S; S.Id = Spot.Id; S.X = Spot.X; S.Z = Spot.Z; S.Yaw = Spot.Yaw;
			Shape(S);
			Out.Add(MoveTemp(S));
		}
		return Out;
	}();
	if (Web && Web->TownLevel && !Web->TownLevel->SitePlan().IsEmpty()) return Web->TownLevel->SitePlan();
 return All;
}

const S47TownSites::FSite* S47TownSites::Find(const FString& Id, const AS47Web* Web)
{
 return Sites(Web).FindByPredicate([&](const FSite& S) { return S.Id == Id; });
}

FVector2D S47TownSites::ToRoad(const FSite& S, double LocalX, double LocalZ)
{
	return FVector2D(S.X, S.Z) + S47TownSitesLocal::Turn(LocalX, LocalZ, S.Yaw);
}

double S47TownSites::FootprintStrip(const FSite& S, const FPart& P)
{
	return S47TownSitesLocal::PartStripWidth(S.Yaw, P.Yaw);
}

TArray<FBox2D> S47TownSites::Footprint(const FSite& S, const FPart& P)
{
	using namespace S47TownSitesLocal;
	TArray<FVector2D> C;
	for (const FVector2D& K : { FVector2D(-1, -1), FVector2D(1, -1), FVector2D(1, 1), FVector2D(-1, 1) })
	{
		const FVector2D Q = PartPoint(P, K.X, K.Y);
		C.Add(ToRoad(S, Q.X, Q.Y));
	}
	FBox2D All(ForceInit);
	for (const FVector2D& V : C) All += V;
	if (Square(S.Yaw + P.Yaw)) return { All };
	// Strips across x: in each, the z the turned rectangle reaches (at the strip's two edges, and at any corner inside it).
	TArray<FBox2D> Out;
	const auto ZAt = [&C](double X, double& Lo, double& Hi)
	{
		for (int32 I = 0; I < 4; ++I)
		{
			const FVector2D& A = C[I]; const FVector2D& B = C[(I + 1) % 4];
			if ((X < FMath::Min(A.X, B.X) - 1e-9) || (X > FMath::Max(A.X, B.X) + 1e-9) || FMath::IsNearlyEqual(A.X, B.X)) continue;
			const double Z = A.Y + (B.Y - A.Y) * (X - A.X) / (B.X - A.X);
			Lo = FMath::Min(Lo, Z); Hi = FMath::Max(Hi, Z);
		}
	};
	const double Step = PartStripWidth(S.Yaw, P.Yaw);
	for (double X0 = All.Min.X; X0 < All.Max.X - 1e-6; X0 += Step)
	{
		const double X1 = FMath::Min(All.Max.X, X0 + Step);
		double Lo = TNumericLimits<double>::Max(), Hi = -TNumericLimits<double>::Max();
		ZAt(X0, Lo, Hi); ZAt(X1, Lo, Hi);
		for (const FVector2D& V : C) if (V.X >= X0 && V.X <= X1) { Lo = FMath::Min(Lo, V.Y); Hi = FMath::Max(Hi, V.Y); }
		if (Lo < Hi) Out.Add(FBox2D(FVector2D(X0, Lo), FVector2D(X1, Hi)));
	}
	return Out;
}

bool S47TownSites::ReadDress(const FString& File, TArray<FSite::FDress>& Out, FString* Error)
{
	const auto Fail = [&](const FString& Why) { if (Error) *Error = File + TEXT(": ") + Why; return false; };
	FString Text;
	TSharedPtr<FJsonObject> J;
	if (!FFileHelper::LoadFileToString(Text, *(FPaths::ProjectConfigDir() / TEXT("Props") / File))) return Fail(TEXT("not in Config/Props"));
	if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), J) || !J.IsValid()) return Fail(TEXT("does not read"));
	const TArray<TSharedPtr<FJsonValue>>* Pieces = nullptr;
	if (!J->TryGetArrayField(TEXT("pieces"), Pieces)) return Fail(TEXT("has no pieces"));
	for (const TSharedPtr<FJsonValue>& V : *Pieces)
	{
		const TSharedPtr<FJsonObject> P = V->AsObject();
		const TArray<TSharedPtr<FJsonValue>>* At = nullptr;
		if (!P.IsValid() || !P->TryGetArrayField(TEXT("at"), At) || At->Num() != 2) return Fail(TEXT("a piece has no at [x, z]"));
		FSite::FDress D;
		P->TryGetStringField(TEXT("id"), D.Id); P->TryGetStringField(TEXT("asset"), D.Asset); P->TryGetStringField(TEXT("replaces"), D.Replaces);
		// PROPS-REUSE-20261113: or a shared catalogue model by its id (Config/Props/catalogue.json)
		if (FString Model; D.Asset.IsEmpty() && P->TryGetStringField(TEXT("model"), Model)) D.Asset = S47PropCatalogue::Resolve(Model);
		D.X = (*At)[0]->AsNumber(); D.Z = (*At)[1]->AsNumber();
		P->TryGetNumberField(TEXT("yaw"), D.Yaw); P->TryGetNumberField(TEXT("scale"), D.Scale); P->TryGetBoolField(TEXT("collide"), D.bCollide);
		const TArray<TSharedPtr<FJsonValue>>* BoxOf = nullptr;
		if (P->TryGetArrayField(TEXT("box"), BoxOf) && BoxOf->Num() == 3) { D.BoxW = (*BoxOf)[0]->AsNumber(); D.BoxD = (*BoxOf)[1]->AsNumber(); D.BoxH = (*BoxOf)[2]->AsNumber(); }
		Out.Add(MoveTemp(D));
	}
	return true;
}

FBox2D S47TownSites::ModelRect(const FSite& S, const FSite::FWall& R)
{
	// a rectangle of the site's metres in the road's (the site standing square: its corners turned, then the box round them)
	FBox2D Out(ForceInit);
	Out += ToRoad(S, R.MinX, R.MinZ); Out += ToRoad(S, R.MaxX, R.MaxZ);
	return Out;
}

bool S47TownSites::WalkOver(double MinX, double MaxX, double MinZ, double MaxZ, const AS47Web* Web)
{
	const FVector Road = S47Legs::ORIGINS(TEXT("road"));
	const auto Same = [&](const FBox2D& B) { return FMath::Abs(Road.X + B.Min.X - MinX) < .01 && FMath::Abs(Road.X + B.Max.X - MaxX) < .01 && FMath::Abs(Road.Z + B.Min.Y - MinZ) < .01 && FMath::Abs(Road.Z + B.Max.Y - MaxZ) < .01; };
	for (const FSite& S : Sites(Web))
	{
		if (!ModelsUp().Contains(S.Id)) continue;
		if (Same(ModelRect(S, S.ModelFoot))) return true;
		for (const FSite::FWall& Y : S.Yards) if (Same(ModelRect(S, Y))) return true;
		for (const FSite::FWall& T : S.TruckFoot) if (Same(ModelRect(S, T))) return true; // (TRUCK-FOOT: the hall's walls hold the walker)
	}
	return false;
}

namespace { std::atomic<bool> GPlantsStale{ false }; }
void S47TownSites::PlantsStale() { GPlantsStale = true; }

TArray<FBox2D> S47TownSites::SolidFootprints(const AS47Web* Web)
{
	TArray<FBox2D> Out;
	for (const FSite& S : Sites(Web))
	{
		const bool bModel = ModelsUp().Contains(S.Id);
		for (const FPart& P : S.Parts) if (P.bSolid && (!bModel || P.bKeep)) Out.Append(Footprint(S, P));
		if (bModel) { Out.Add(ModelRect(S, S.ModelFoot)); for (const FSite::FWall& Y : S.Yards) Out.Add(ModelRect(S, Y)); }
	}
	return Out;
}

namespace S47TownSitesLocal
{
	TAutoConsoleVariable<int32> CVarTruckFoot(TEXT("s47.town.TruckFoot"), 1,
		TEXT("TRUCK-FOOT-20261125: 1 the truck is held by what a standing town model stands on (the Grange: its main block, kitchen wing, porch, ramp, landings and steps; FSite::TruckFoot), not by the whole box round everything it exported (ModelFoot, 25.9 x 16.3 m with the open ground between the ramp and the steps); 0 the whole box, as before. Plants and visitors keep the whole box either way. Read when the truck's list for the town is first made (the first drive on Main Street)."));

	// BLOCKERS-20261109: baked rock outlines (Config/Walk/rock_strips.json) and hull-strip slicing for large shell rocks
	// (such as the Breather's ClusterRocks) so walk/drive boxes hug the turned rock foot instead of sticking past its hull.
	struct FBakedRockBand { double Z = 0; TArray<FVector2D> Hull; };
	struct FBakedRockFoot { FBox Bounds = FBox(ForceInit); TArray<FBakedRockBand> Bands; };
	const TMap<FString, FBakedRockFoot>& BakedRockFeet()
	{
		static const TMap<FString, FBakedRockFoot> Data = []
		{
			TMap<FString, FBakedRockFoot> Out;
			FString Text;
			TSharedPtr<FJsonObject> Root;
			const TSharedPtr<FJsonObject>* Meshes = nullptr;
			const FString Path = FPaths::ProjectConfigDir() / TEXT("Walk/rock_strips.json");
			if (!FFileHelper::LoadFileToString(Text, *Path) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Root) || !Root.IsValid() || !Root->TryGetObjectField(TEXT("meshes"), Meshes))
				return Out;
			for (const auto& Pair : (*Meshes)->Values)
			{
				const TSharedPtr<FJsonObject>* M = nullptr;
				if (!Pair.Value.IsValid() || !Pair.Value->TryGetObject(M)) continue;
				const TArray<TSharedPtr<FJsonValue>>* Lo = nullptr, *Hi = nullptr, *Bands = nullptr;
				if (!(*M)->TryGetArrayField(TEXT("bounds_min"), Lo) || !(*M)->TryGetArrayField(TEXT("bounds_max"), Hi) || Lo->Num() != 3 || Hi->Num() != 3 || !(*M)->TryGetArrayField(TEXT("bands"), Bands)) continue;
				FBakedRockFoot F;
				F.Bounds = FBox(FVector((*Lo)[0]->AsNumber(), (*Lo)[1]->AsNumber(), (*Lo)[2]->AsNumber()), FVector((*Hi)[0]->AsNumber(), (*Hi)[1]->AsNumber(), (*Hi)[2]->AsNumber()));
				for (const TSharedPtr<FJsonValue>& V : *Bands)
				{
					const TSharedPtr<FJsonObject>* B = nullptr;
					const TArray<TSharedPtr<FJsonValue>>* H = nullptr;
					double Z = 0;
					if (!V.IsValid() || !V->TryGetObject(B) || !(*B)->TryGetNumberField(TEXT("z"), Z) || !(*B)->TryGetArrayField(TEXT("hull"), H) || H->Num() < 6 || H->Num() % 2) continue;
					FBakedRockBand Band;
					Band.Z = Z;
					for (int32 I = 0; I + 1 < H->Num(); I += 2) Band.Hull.Add(FVector2D((*H)[I]->AsNumber(), (*H)[I + 1]->AsNumber()));
					F.Bands.Add(MoveTemp(Band));
				}
				F.Bands.Sort([](const FBakedRockBand& A, const FBakedRockBand& B) { return A.Z < B.Z; });
				if (!F.Bands.IsEmpty()) Out.Add(FString(Pair.Key.ToView()), MoveTemp(F));
			}
			return Out;
		}();
		return Data;
	}

	bool SliceRockFoot(const TArray<FVector2D>& Ground, const FBox& Foot, double InsetCm, TArray<FBox2D>& Out, double StripCm = 60.0)
	{
		if (Ground.Num() < 3 || !Foot.IsValid) return false;
		TArray<FVector2D> P = Ground;
		P.Sort([](const FVector2D& A, const FVector2D& B) { return A.X < B.X || (A.X == B.X && A.Y < B.Y); });
		const auto Turn = [](const FVector2D& O, const FVector2D& A, const FVector2D& B) { return (A.X - O.X) * (B.Y - O.Y) - (A.Y - O.Y) * (B.X - O.X); };
		TArray<FVector2D> Hull;
		Hull.SetNum(2 * P.Num());
		int32 K = 0;
		for (int32 I = 0; I < P.Num(); ++I) { while (K >= 2 && Turn(Hull[K - 2], Hull[K - 1], P[I]) <= 0) --K; Hull[K++] = P[I]; }
		for (int32 I = P.Num() - 2, Lower = K + 1; I >= 0; --I) { while (K >= Lower && Turn(Hull[K - 2], Hull[K - 1], P[I]) <= 0) --K; Hull[K++] = P[I]; }
		Hull.SetNum(FMath::Max(K - 1, 0));
		if (Hull.Num() < 3) return false;
		const FVector Size = Foot.GetSize();
		const int32 Along = Size.X >= Size.Y ? 0 : 1, Across = 1 - Along;
		const double A0 = Foot.Min[Along], A1 = Foot.Max[Along];
		const int32 N = FMath::Max(1, FMath::CeilToInt((A1 - A0) / StripCm));
		const int32 StartCount = Out.Num();
		for (int32 S = 0; S < N; ++S)
		{
			const double S0 = A0 + (A1 - A0) * S / N, S1 = A0 + (A1 - A0) * (S + 1) / N, Mid = (S0 + S1) * .5;
			double C0 = 1e18, C1 = -1e18;
			for (int32 I = 0; I < Hull.Num(); ++I)
			{
				const FVector2D& Pa = Hull[I], &Pb = Hull[(I + 1) % Hull.Num()];
				const double Ha = Pa[Along] - Mid, Hb = Pb[Along] - Mid;
				if (Ha * Hb > 0 || Ha == Hb) continue;
				const double C = Pa[Across] + (Pb[Across] - Pa[Across]) * (Ha / (Ha - Hb));
				C0 = FMath::Min(C0, C);
				C1 = FMath::Max(C1, C);
			}
			C0 += InsetCm;
			C1 -= InsetCm;
			if (C1 - C0 < 10.0) continue;
			FVector2D Lo(0, 0), Hi(0, 0);
			Lo[Along] = S == 0 ? S0 + InsetCm : S0;
			Hi[Along] = S == N - 1 ? S1 - InsetCm : S1;
			Lo[Across] = C0;
			Hi[Across] = C1;
			if (Hi.X > Lo.X && Hi.Y > Lo.Y) Out.Add(FBox2D(Lo / 100.0, Hi / 100.0)); // UE cm -> world metres (X, Z)
		}
		return Out.Num() > StartCount;
	}

	bool ShellRockStrips(const UStaticMeshComponent* C, TArray<FBox2D>& Out)
	{
		UStaticMesh* Mesh = C ? C->GetStaticMesh() : nullptr;
		if (!Mesh) return false;
		const FBakedRockFoot* Baked = BakedRockFeet().Find(Mesh->GetName());
		if (!Baked) return false; // only rock meshes listed in Config/Walk/rock_strips.json
		const FTransform T = C->GetComponentTransform();
		const FBox Local = Mesh->GetBoundingBox();
		const FBox B = Local.TransformBy(T);
		const double Low = B.Min.Z + 150.0;
		FBox Foot(ForceInit);
		TArray<FVector2D> Ground;
		bool bExact = false;
		const TArray<FVector3f>& V = S47SaroClip::Vertices(Mesh, bExact);
		if (bExact)
		{
			for (const FVector3f& Corner : V)
			{
				const FVector At = T.TransformPosition(FVector(Corner));
				if (At.Z <= Low) { Foot += At; Ground.Add(FVector2D(At.X, At.Y)); }
			}
		}
		else if (Local.Min.Equals(Baked->Bounds.Min, 2.0) && Local.Max.Equals(Baked->Bounds.Max, 2.0))
		{
			const double Scale = FMath::Max(T.GetMaximumAxisScale(), 1e-3), Under = Local.Min.Z + 150.0 / Scale;
			const FBakedRockBand* Band = &Baked->Bands[0];
			for (const FBakedRockBand& Each : Baked->Bands) if (Each.Z <= Under + .01) Band = &Each;
			for (const FVector2D& P : Band->Hull)
			{
				const FVector At = T.TransformPosition(FVector(P.X, P.Y, Band->Z));
				Foot += At;
				Ground.Add(FVector2D(At.X, At.Y));
			}
		}
		if (!Foot.IsValid) return false;
		// 5 cm inset keeps strip edges inside the drawn mesh while holding Breather gaps (< 0.54 m walker width) closed.
		return SliceRockFoot(Ground, Foot, 5.0, Out, 60.0);
	}

	bool PartActiveInCollision(const S47TownSites::FSite& S, const S47TownSites::FPart& P, bool bModel, const TSet<FString>& DressedGroups)
	{
		return P.bSolid && (!bModel || P.bKeep) && (P.Group.IsEmpty() || !DressedGroups.Contains(S.Id + TEXT(":") + P.Group));
	}

	void AppendModelDriveRects(const S47TownSites::FSite& S, bool bTruckFoot, TArray<FBox2D>& Out)
	{
		if (!bTruckFoot || S.TruckFoot.IsEmpty()) Out.Add(S47TownSites::ModelRect(S, S.ModelFoot));
		else for (const S47TownSites::FSite::FWall& T : S.TruckFoot) Out.Add(S47TownSites::ModelRect(S, T));
		if (!bTruckFoot) for (const S47TownSites::FSite::FWall& Y : S.Yards) Out.Add(S47TownSites::ModelRect(S, Y));
	}

	// Bounds of a colliding Cosmos dress piece, 5 cm inset (Unreal x is three x, Unreal y is three z).
	bool DressBox(UPrimitiveComponent* DC, FBox2D& Out)
	{
		if (!DC || !DC->IsRegistered() || DC->bHiddenInGame) return false;
		if (const UStaticMeshComponent* SMC = Cast<UStaticMeshComponent>(DC); SMC && !SMC->GetStaticMesh()) return false;
		DC->UpdateBounds();
		const FBox Bd = DC->Bounds.GetBox();
		const double MinX = Bd.Min.X / 100.0 + .05, MaxX = Bd.Max.X / 100.0 - .05;
		const double MinZ = Bd.Min.Y / 100.0 + .05, MaxZ = Bd.Max.Y / 100.0 - .05;
		if (MaxX <= MinX || MaxZ <= MinZ) return false;
		Out = FBox2D(FVector2D(MinX, MinZ), FVector2D(MaxX, MaxZ));
		return true;
	}
}

TArray<FBox2D> S47TownSites::WalkFootprints(const TSet<FString>* DressedGroups)
{
	const TSet<FString> Empty;
	const TSet<FString>& Dressed = DressedGroups ? *DressedGroups : Empty;
	TArray<FBox2D> Out;
	for (const FSite& S : Sites())
	{
		const bool bModel = ModelsUp().Contains(S.Id);
		if (bModel) for (const FSite::FWall& Wl : S.Walls) Out.Add(ModelRect(S, Wl));
		for (const FPart& P : S.Parts) if (S47TownSitesLocal::PartActiveInCollision(S, P, bModel, Dressed)) Out.Append(Footprint(S, P));
	}
	return Out;
}

TArray<FBox2D> S47TownSites::DriveFootprints(const TSet<FString>* DressedGroups)
{
	const bool bTruckFoot = S47TownSitesLocal::CVarTruckFoot.GetValueOnAnyThread() != 0;
	const TSet<FString> Empty;
	const TSet<FString>& Dressed = DressedGroups ? *DressedGroups : Empty;
	TArray<FBox2D> Out;
	for (const FSite& S : Sites())
	{
		const bool bModel = ModelsUp().Contains(S.Id);
		for (const FPart& P : S.Parts) if (S47TownSitesLocal::PartActiveInCollision(S, P, bModel, Dressed)) Out.Append(Footprint(S, P));
		if (!bModel) continue;
		S47TownSitesLocal::AppendModelDriveRects(S, bTruckFoot, Out);
	}
	return Out;
}

TArray<FS47EventPlace> S47TownSites::EventPlaces(const AS47Web* Web)
{
	TArray<FS47EventPlace> Out;
	for (const FSite& S : Sites(Web))
	{
		if (S.bLandmark) continue;
		FS47EventPlace P; P.Id = S.Id; P.Title = S.Title; P.Region = S.Id == TEXT("baca") ? TEXT("land") : TEXT("caliche");
		const FVector2D At = ToRoad(S, S.PlaceX, S.PlaceZ), In = ToRoad(S, S.EntryX, S.EntryZ);
		P.X = At.X; P.Z = At.Y; P.EntryX = In.X; P.EntryZ = In.Y; P.Traits = S.Traits; P.Radius = S.Radius; P.Up = S.Up;
		Out.Add(P);
	}
	return Out;
}

// ---------- -S47SchoolWalkTest / -S47SchoolAltRouteTest ----------
// The walker itself, by its own keys' path (TestMove, the walker's Resolve and floors). Points are the plan's centimetres
// (school_plan.py). A step: walk to the point (PASS: arrived, the floor as said); Hold: walk at it and be held (a rail, a wall).
struct FS47SchoolWalk
{
	struct FStep { const TCHAR* Name; double Px, Py, Floor; bool bHold = false; double Tol = .3; };
	TArray<FStep> Steps;
	int32 At = -1, Fails = 0, Passes = 0;
	double T = 0, Since = 0, Best = 1e9, BestAt = 0, StartFloor = 0, Begun = 0;
	bool bDone = false;
};

static TArray<FS47SchoolWalk::FStep> BuildSchoolWalkSteps(bool bAltRoute)
{
	constexpr double G = 0, Y = -.6, B = -3.4, L = -1.7;
	if (bAltRoute)
	{
		return {
			{ TEXT("class 1 by D3"), 300, 1400, G }, { TEXT("class 3 through D3"), 300, 1750, G },
			{ TEXT("class 3 by E2"), 150, 2100, G }, { TEXT("out E2 on its landing"), -90, 2100, G },
			{ TEXT("the yard west of E2"), -320, 2100, Y }, { TEXT("the yard's north-west corner"), -300, 2600, Y },
			{ TEXT("the yard behind the school"), 2900, 2690, Y }, { TEXT("down S2 to the areaway"), 2900, 2100, B },
			{ TEXT("the archive through E4"), 2600, 2100, B }, { TEXT("the archive by D6"), 2400, 1700, B },
			{ TEXT("the workshop through D6"), 2400, 1450, B }, { TEXT("the workshop by K11"), 1800, 1400, B },
			{ TEXT("the basement corridor through K11"), 1400, 1400, B }, { TEXT("the basement corridor at K12"), 1400, 1700, B },
			{ TEXT("the archive through K12"), 1800, 1700, B }, { TEXT("the archive by E4"), 2600, 2100, B },
			{ TEXT("out E4 in the areaway"), 2900, 2100, B }, { TEXT("up S2 to the yard"), 2900, 2690, Y },
			{ TEXT("east of the areaway's wall"), 3060, 2690, Y, false, .9 }, { TEXT("along the areaway's wall"), 3060, 1820, Y, false, .9 },
			{ TEXT("the foot of E3's steps"), 2880, 1820, Y }, { TEXT("E3's deck"), 2880, 2090, G },
			{ TEXT("class 4 through E3"), 2600, 2100, G }, { TEXT("class 4 by D4"), 2400, 1700, G },
			{ TEXT("class 2 through D4"), 2400, 1450, G }, { TEXT("class 2 by K7"), 1800, 1100, G },
			{ TEXT("class 2 back to D4"), 2400, 1450, G }, { TEXT("class 4 back through D4"), 2400, 1700, G },
			{ TEXT("class 4 back by E3"), 2600, 2100, G }, { TEXT("out E3 on its deck"), 2880, 2090, G },
			{ TEXT("the yard by E3's steps"), 2880, 1820, Y },
		};
	}
	TArray<FS47SchoolWalk::FStep> Steps = {
		{ TEXT("the yard before the front steps"), 1560, -450, Y }, { TEXT("E1's landing"), 1400, -150, G }, { TEXT("in through E1"), 1400, 120, G },
		{ TEXT("the corridor at K3"), 1400, 1100, G }, { TEXT("class 1 through K3"), 1000, 1100, G }, { TEXT("class 1 by D3"), 300, 1400, G },
		{ TEXT("class 3 through D3"), 300, 1750, G }, { TEXT("class 3 by K4"), 1000, 1700, G }, { TEXT("the corridor through K4"), 1400, 1700, G },
		{ TEXT("S1's top landing through S1a"), 1400, 1890, G },
		{ TEXT("held by the rail over the well"), 1500, 2080, G, true },
		{ TEXT("the landing's west half"), 1285, 1890, G }, { TEXT("down the upper flight to the mid landing"), 1285, 2300, L },
		{ TEXT("the mid landing's east half"), 1500, 2300, L }, { TEXT("down the lower flight"), 1500, 1900, B },
		{ TEXT("under the top landing's west half"), 1285, 1890, B }, { TEXT("held by the wall under the upper flight"), 1285, 2100, B, true },
		{ TEXT("before S1b"), 1400, 1890, B }, { TEXT("the basement corridor through S1b"), 1400, 1700, B }, { TEXT("the basement corridor at K9"), 1400, 1400, B },
		{ TEXT("held by the basement's south wall"), 1400, 1000, B, true },
		{ TEXT("back at K9"), 1400, 1400, B }, { TEXT("the storage through K9"), 1000, 1400, B }, { TEXT("the storage by D5"), 300, 1450, B },
		{ TEXT("the boiler room through D5"), 300, 1750, B }, { TEXT("the boiler room by K10"), 1000, 1700, B }, { TEXT("the basement corridor through K10"), 1400, 1700, B },
		{ TEXT("under the landing through S1b"), 1400, 1890, B }, { TEXT("the lower flight's foot"), 1500, 1900, B }, { TEXT("up the lower flight"), 1500, 2300, L },
		{ TEXT("the mid landing's west half"), 1285, 2300, L }, { TEXT("up the upper flight"), 1285, 1890, G }, { TEXT("S1a from the landing"), 1400, 1890, G },
		{ TEXT("the corridor again"), 1400, 1700, G }, { TEXT("class 3 through K4"), 1000, 1700, G }, { TEXT("class 3 by E2"), 150, 2100, G },
		{ TEXT("out E2 on its landing"), -90, 2100, G }, { TEXT("the yard west of E2"), -320, 2100, Y },
		{ TEXT("held by the rail of a light well"), -40, 1800, Y, true },
		{ TEXT("the yard's north-west corner"), -300, 2600, Y }, { TEXT("the yard behind the school"), 2900, 2690, Y },
		{ TEXT("down S2 to the areaway"), 2900, 2100, B }, { TEXT("the archive through E4"), 2600, 2100, B }, { TEXT("the archive by D6"), 2400, 1700, B },
		{ TEXT("the workshop through D6"), 2400, 1450, B }, { TEXT("the workshop by K11"), 1800, 1400, B }, { TEXT("the basement corridor through K11"), 1400, 1400, B },
		{ TEXT("the archive through K12"), 1800, 1700, B, false }, { TEXT("the archive by E4"), 2600, 2100, B }, { TEXT("out E4 in the areaway"), 2900, 2100, B },
		{ TEXT("up S2 to the yard"), 2900, 2690, Y }, { TEXT("east of the areaway's wall"), 3060, 2690, Y, false, .9 }, { TEXT("along the areaway's wall"), 3060, 1820, Y, false, .9 },
		{ TEXT("the foot of E3's steps"), 2880, 1820, Y }, { TEXT("E3's deck"), 2880, 2090, G },
		{ TEXT("held by the deck's rail"), 3100, 2090, G, true },
		{ TEXT("class 4 through E3"), 2600, 2100, G }, { TEXT("class 4 by D4"), 2400, 1700, G }, { TEXT("class 2 through D4"), 2400, 1450, G },
		{ TEXT("class 2 by K7"), 1800, 1100, G }, { TEXT("the corridor through K7"), 1400, 1100, G }, { TEXT("the front door from inside"), 1400, 120, G },
		{ TEXT("out E1"), 1400, -150, G }, { TEXT("the yard again"), 1560, -450, Y },
	};
	// (K10 and K12 are at py 1700; K12's row goes from K11's corridor point up the corridor first)
	Steps.Insert(FS47SchoolWalk::FStep{ TEXT("the basement corridor at K12"), 1400, 1700, B }, Steps.IndexOfByPredicate([](const FS47SchoolWalk::FStep& St) { return FCString::Strcmp(St.Name, TEXT("the archive through K12")) == 0; }));
	return Steps;
}

bool S47TownSites::SelfTest(TArray<FString>& Lines)
{
	using namespace S47TownSitesLocal;
	bool bAll = true;
	const auto Check = [&](bool bOk, const FString& What) { bAll &= bOk; Lines.Add(FString(bOk ? TEXT("PASS ") : TEXT("FAIL ")) + TEXT("temp sites: ") + What); };
	if (const FSite* School = Find(TEXT("school")))
	{
		if (const FSite* Hall = Find(TEXT("grange")))
		{
			TArray<FSite> Plan;
			FSite A = *School, B = *Hall;
			Check(SchoolShift(FVector::ZeroVector) && SchoolShift(FVector(0.,10.,0.))
				&& !SchoolShift(FVector(.01,10.,0.)) && !SchoolShift(FVector(0.,10.1,0.))
				&& !SchoolShift(FVector(0.,-.01,0.)), TEXT("school translation stays inside the validated yard"));
			const auto Layout = [&](const FSite& Site)
			{
				TArray<S47GroundEdits::FPad> Pads; TArray<S47GroundEdits::FCut> Cuts;
				MakeSiteGround(Site, 7.929466903686524, Pads, Cuts);
				return Pads.Num() == 2 && Cuts.Num() == 1 && FMath::Abs(Pads[0].R.Z - Site.Z + 1.) < 1.e-6
					&& FMath::Abs(Pads[1].R.Z - Site.Z - 23.) < 1.e-6 && FMath::Abs(Cuts[0].R.Z - Site.Z - .5) < 1.e-6
					&& FMath::Abs(Cuts[0].Y - 8.129466903686524) < 1.e-6;
			};
			A.Z += .1; B.X += .1;
			Check(Layout(*School) && Layout(A), TEXT("both school pads and the basement move with the owner"));
			const auto SchoolKept = [&]() {
				const FSite* Moved = Plan.FindByPredicate([&](const FSite& Row){ return Row.Id == A.Id; });
				return Moved && Moved->Z == A.Z && Moved->Z != School->Z;
			};
			Check(UpdatePlacement(Plan, A.Id, &A) && UpdatePlacement(Plan, B.Id, &B)
				&& Plan.Num() == 6 && SchoolKept(), TEXT("placing the hall preserves the school plan"));
			Check(UpdatePlacement(Plan, B.Id, nullptr) && Plan.Num() == 5 && SchoolKept()
				&& !UpdatePlacement(Plan, B.Id, &B) && !UpdatePlacement(Plan, A.Id, &B)
				&& SchoolKept(), TEXT("a rejected hall cannot reset the school or return through another owner"));
		}
	}
	Check(Sites().Num() == 6 && Find(TEXT("trailers")) && Find(TEXT("school")) && Find(TEXT("grange")) && Find(TEXT("baca")) && Find(TEXT("breather")) && Find(TEXT("cemetery")), TEXT("the trailer park, the school, the Grange hall, the Baca place, the Breather and the cemetery are in the table"));
	bool bNamed = true, bTitled = true, bInRim = true, bOffRoad = true, bWords = true;
	int32 Trailers = 0, Cars = 0;
	for (const FSite& S : Sites())
	{
		// (N1110: a landmark is there for good, and says so nowhere.)
		// The cemetery V2 hangs its name on the arch itself (S47CemeteryV2, its own text), not in S.Words.
		const bool bOwnSign = S.Id == TEXT("cemetery") && S47CemeteryV2::On();
		const bool bFinalName = S.bLandmark || S.bNamedFinal;
		bNamed &= bFinalName ? !S.Sign.Contains(TEXT("TEMP")) && !S.MapName.Contains(TEXT("temp")) && (bOwnSign || !S.Words.IsEmpty()) : S.Sign.EndsWith(TEXT("(TEMP)")) && S.MapName.EndsWith(TEXT("(temp)")) && !S.Words.IsEmpty();
		bTitled &= !S.Title.IsEmpty() && FChar::IsLower(S.Title[0]) && S.Title.StartsWith(TEXT("the "));
		// (GRANGE-SITE-20261123: a model's own words, kept beside it, are its painted sign and its marquee: no TEMP on them; the box's board is still TEMP)
		for (const FWords& W : S.Words) bWords &= bFinalName || (W.bKeep && !S.Model.IsEmpty()) ? !W.Text.Contains(TEXT("TEMP")) : W.Text.Contains(TEXT("(TEMP)"));
		for (const FPart& P : S.Parts)
		{
			if (!P.bSolid) continue;
			for (const FBox2D& B : Footprint(S, P))
			{
				bInRim &= S47OpenLand::InRim(B.Min.X, B.Min.Y, 50) && S47OpenLand::InRim(B.Max.X, B.Max.Y, 50);
				// Clear of the highway's paving and shoulder and the power line's poles on its east side (road x 15).
				bOffRoad &= B.Min.X > 8 || B.Max.X < -8;
				bOffRoad &= !(B.Min.X < 15.6 && B.Max.X > 14.4 && B.Min.Y < 2300 && B.Max.Y > 1640);
			}
			if (S.Id == TEXT("trailers") && P.W > 4 && P.W < 4.5 && P.D > 15) ++Trailers;
			if (S.Id == TEXT("trailers") && P.H < 1.6 && P.D > 4 && P.D < 5) ++Cars;
		}
	}
	Check(bNamed && bWords, TEXT("each box says TEMP on its board or wall, and (temp) on the sheet; the Breather does not"));
	Check(bTitled, TEXT("each title reads in a radio line (lower case, with its article)"));
	Check(bInRim && bOffRoad, TEXT("every box stands on the land, off the highway and clear of the power line"));
	Check(Trailers >= 6 && Trailers <= 10 && Cars >= 2, FString::Printf(TEXT("the trailer park has %d trailers and %d cars"), Trailers, Cars));
	// TRAILERS-LIVED-20261122: what the court is lived in with is never solid, never on the lane, and there is a lot of it when it is on
	{
		int32 Lived = 0; bool bLived = true;
		if (const FSite* T = Find(TEXT("trailers"))) for (const FPart& P : T->Parts) if (P.Group == TEXT("trailer_lived")) { ++Lived; bLived &= !P.bSolid && FMath::Abs(P.Z) >= 3.5; }
		const bool bExpected = TrailerLivedOn() && TrailerCourt().Lots[0].Colour != 0;
		Check(bLived && (bExpected ? Lived >= 60 : Lived == 0), FString::Printf(TEXT("the trailer park is lived in: %d parts, none solid, none on the lane (%s)"), Lived, bExpected ? TEXT("on") : TEXT("off")));
	}
	// TRAILERS-STRINGLIGHTS-20261122: three festoon strings (or none with the cvar off, or on the old court): 8 to 15 m long, their ends 2.6 to
	// 2.9 m up, a sag of .4 to .7 m, never over the lane (|z| 3.5), a bulb every .45 m and all of it non-solid; one string ends on a 3 m pole
	{
		const TArray<FTrailerString>& Strs = TrailerStrings();
		const bool bExpected = S47TownSitesLocal::CVarTrailerLights.GetValueOnAnyThread() != 0 && TrailerCourt().Lots[0].Colour != 0;
		bool bGeom = true; int32 Poles = 0, WantBulbs = 0;
		for (const FTrailerString& St : Strs)
		{
			const double Len = TrailerStringLen(St);
			bGeom &= Len >= 8. && Len <= 15. && St.HA >= 2.6 && St.HA <= 2.9 && St.HB >= 2.6 && St.HB <= 2.9 && St.Sag >= .4 && St.Sag <= .7;
			for (double T = 0; T <= 1.0001; T += .05) bGeom &= FMath::Abs(TrailerStringAt(St, T).Y) >= 3.5;
			Poles += St.bPole ? 1 : 0; WantBulbs += FMath::Max(2, FMath::RoundToInt(Len / .45));
		}
		int32 Bulbs = 0; bool bSoft = true;
		if (const FSite* T = Find(TEXT("trailers"))) for (const FPart& P : T->Parts) if (P.bBulb) { ++Bulbs; bSoft &= !P.bSolid; }
		Check(bExpected ? (Strs.Num() == 3 && Poles == 1 && bGeom && Bulbs == WantBulbs && bSoft) : (Strs.IsEmpty() && Bulbs == 0),
			FString::Printf(TEXT("the trailer park's festoon strings: %d strings, %d bulbs, %d pole (%s)"), Strs.Num(), Bulbs, Poles, bExpected ? TEXT("on") : TEXT("off")));
	}
	// TRAILERPARK-TEXTURES-20261122: Codex's nine sets, one row each in ETrailerTex order, named apart, each tile .5 to 5 m and its instance at
	// /Game/TrailerPark/Materials/MI_TP_<Set>; the 6.4 by 5 m tank shows 8 tiles round and 2 up (Codex's TankSteel is made for exactly that);
	// the court's tank, four legs, footing, skirting plates (two a home) and roof cooler boxes (one a home) wear the sets the plan gives them,
	// only boxes and cylinders (no bulb, no house shell), and nothing else does (the steps keep their colour). The game's table against the
	// tool's and Codex's manifest: Tools/trailerpark_textures/trailerpark_sets.py.
	{
		const TConstArrayView<FTrailerTexSet> Sets = TrailerTexSets();
		bool bTable = Sets.Num() == 9 && TrailerTexPath(ETrailerTex::None).IsEmpty();
		for (int32 I = 0; I < Sets.Num(); ++I)
		{
			const FTrailerTexSet& T = Sets[I];
			bTable &= int32(T.Kind) == I + 1 && T.TileU >= .5 && T.TileU <= 5. && T.TileV >= .5 && T.TileV <= 5.
				&& TrailerTexPath(T.Kind) == FString::Printf(TEXT("/Game/TrailerPark/Materials/MI_TP_%s.MI_TP_%s"), T.Name, T.Name);
			for (int32 J = 0; J < I; ++J) bTable &= FCString::Strcmp(Sets[J].Name, T.Name) != 0;
		}
		int32 Worn[10] = {};
		bool bParts = true;
		FVector2D Tank(0, 0), Foot(0, 0);
		if (const FSite* T = Find(TEXT("trailers")))
			for (const FPart& P : T->Parts)
			{
				if (P.Tex == ETrailerTex::None) continue;
				const int32 K = int32(P.Tex);
				if (K > 0 && K < 10) ++Worn[K];
				bParts &= !P.bBulb && !P.bShellOnly && (P.Shell.IsEmpty() || P.bFoot);
				if (P.Tex == ETrailerTex::TankSteel) Tank = TrailerTexTiles(P, FVector(P.W, P.D, P.H));   // (lifted: drawn exactly H tall)
				if (P.Tex == ETrailerTex::Concrete) Foot = TrailerTexTiles(P, FVector(P.W, P.D, P.H + .3));   // (standing: .3 into the ground)
			}
		const int32 Homes = TrailerCourt().Lots.Num() && TrailerCourt().Lots[0].Colour != 0 ? TrailerCourt().Lots.Num() : 0;
		const auto Of = [&Worn](ETrailerTex K) { return Worn[int32(K)]; };
		bParts &= Of(ETrailerTex::TankSteel) == 1 && Of(ETrailerTex::TowerSteel) == 4 && Of(ETrailerTex::Concrete) == 1 && Of(ETrailerTex::Skirting) == 2 * Homes
			&& Of(ETrailerTex::Trim) == Homes && Of(ETrailerTex::Siding) + Of(ETrailerTex::Door) + Of(ETrailerTex::Roof) + Of(ETrailerTex::Caliche) == 0;
		const bool bTiles = FMath::IsNearlyEqual(Tank.X, 8., 1e-3) && FMath::IsNearlyEqual(Tank.Y, 2., 1e-3) && FMath::IsNearlyEqual(Foot.X, 3.84, 1e-3) && FMath::IsNearlyEqual(Foot.Y, 3.84, 1e-3);
		Check(bTable && bParts && bTiles, FString::Printf(TEXT("the trailer park's material sets: %d in the table (%s), tank %.3f x %.3f tiles, footing %.2f x %.2f; worn by %d tank, %d legs, %d footing, %d skirting, %d coolers (%d homes)"),
			Sets.Num(), bTable ? TEXT("named and pathed") : TEXT("BROKEN"), Tank.X, Tank.Y, Foot.X, Foot.Y, Of(ETrailerTex::TankSteel), Of(ETrailerTex::TowerSteel), Of(ETrailerTex::Concrete), Of(ETrailerTex::Skirting), Of(ETrailerTex::Trim), Homes));
	}
	// Nothing on top of what is there already: Caliche's buildings as the sheet has them (SS47FieldMap's TownBlocks), the diner and
	// its lot, the two town signs, and the boxes not on each other.
	static const double Built[][4] = {
		{ -27, -17, 2066, 2078 }, { -27, -17.4, 2078, 2088 }, { -26, -16, 2100, 2112 }, { -25, -15, 2126, 2140 }, { -29, -15, 2152, 2172 },
		{ -31, -15, 2190, 2214 }, { 20, 30, 2030, 2042 }, { 20.5, 29.5, 2058, 2070 }, { 21, 35, 2091, 2100 }, { 24, 33, 2128, 2138 },
		{ 24.5, 32, 2152, 2161 }, { 25, 34, 2180, 2190 }, { -28, -19, 2236, 2246 }, { -28.05, -4, 1984, 2016 }, { 18, 61, 2012, 2061 },
		{ -10.2, -7, 1879.8, 1880.2 }, { 7, 10.2, 2334.8, 2335.2 } };
	bool bClear = true; FString Hit;
	TArray<TPair<FString, FBox2D>> Mine;
	for (const FSite& S : Sites()) for (const FPart& P : S.Parts) for (const FBox2D& B : Footprint(S, P)) Mine.Add({ S.Id, B });
	for (const auto& A : Mine)
	{
		for (const auto& K : Built) if (A.Value.Intersect(FBox2D(FVector2D(K[0], K[2]), FVector2D(K[1], K[3])))) { bClear = false; Hit = A.Key; }
		for (const auto& B : Mine) if (A.Key != B.Key && A.Value.ExpandBy(-.01).Intersect(B.Value)) { bClear = false; Hit = A.Key + TEXT("/") + B.Key; }
	}
	Check(bClear, bClear ? FString(TEXT("no box stands on a building, the diner's lot, a town sign or another site")) : TEXT("overlap at ") + Hit);
	// GRANGE-SITE-20261123 (s47.place.GrangeV2, S47GrangePlan.h): both of the Grange hall's shapes, whatever this build has: the box as
	// before (no model imported, or the cvar 0), and the site standing as its model once /Game/Free/Town/caliche_grange is imported.
	// The model's walker tables are held to the plan's building rule (room_graph.json): every room has two ways out, each opening shut
	// in turn leaves every room a way out, the stage gets to the hall with both its stairs shut, one way out on each side, every hiding
	// place reached on its floor, the walls where the plan has them, and the yard's level never under a floor.
	{
		using namespace S47GrangePlan;
		FSite Old; Old.Id = TEXT("grange");
		for (const FSpot& Sp : Spots) if (FCString::Strcmp(Sp.Id, TEXT("grange")) == 0) { Old.X = Sp.X; Old.Z = Sp.Z; Old.Yaw = Sp.Yaw; }
		GrangeBoxes(Old);
		FSite New = Old; GrangeModel(New);
		const FPart& P0 = Old.Parts[0];
		const bool bBox = Old.Parts.Num() == 1 && P0.X == 0 && P0.Z == 0 && P0.W == 28 && P0.D == 15 && P0.H == 6 && P0.bSolid && !P0.bKeep && Old.Words.Num() == 1
			&& Old.Words[0].Text == TEXT("GRANGE HALL (TEMP)") && Old.Model.IsEmpty() && Old.Walls.IsEmpty() && Old.Floors.IsEmpty() && Old.Lights.IsEmpty() && Old.PadX1 <= Old.PadX0
			&& Old.Sign == TEXT("GRANGE HALL (TEMP)") && Old.MapName == TEXT("Grange Hall (temp)") && Old.PlaceX == 22 && Old.EntryX == 14.5;
		Check(bBox, TEXT("grange: without its model (not imported, or s47.place.GrangeV2 0) the Grange hall is the box as before: 28 x 15 x 6 m, GRANGE HALL (TEMP), no model, walls, floors or lights"));
		const FSite* Here = Find(TEXT("grange"));
		const bool bWant = On() && ModelHere();
		Check(Here && Here->Model.IsEmpty() != bWant && Here->Parts.Num() == (bWant ? New.Parts.Num() : 1) && Here->Words.Num() == (bWant ? New.Words.Num() : 1) && Chosen() == bWant,
			FString::Printf(TEXT("grange: this build stands it as %s (s47.place.GrangeV2 %d, %s %s)"), bWant ? TEXT("its model") : TEXT("the box"), On() ? 1 : 0, ModelPath(), ModelHere() ? TEXT("imported") : TEXT("not imported")));
		// the same place on the map and for the night's events; the box is the model's stand-in, part 0
		Check(New.MapName == Old.MapName && New.Sign == Old.Sign && New.Title == Old.Title && New.Traits == Old.Traits && New.PlaceX == Old.PlaceX && New.PlaceZ == Old.PlaceZ
			&& New.EntryX == Old.EntryX && New.EntryZ == Old.EntryZ && New.Radius == Old.Radius && New.Up == Old.Up && New.NameSide == Old.NameSide && !New.bLandmark
			&& New.Parts[0].W == P0.W && New.Parts[0].D == P0.D && New.Parts[0].H == P0.H && !New.Parts[0].bKeep && New.Model == ModelPath() && New.ModelYaw == 0 && Square(New.Yaw)
			&& FMath::IsNearlyEqual(New.ModelLift, .30) && FMath::IsNearlyEqual(New.ModelFloorUp, 1.05) && FMath::IsNearlyEqual(New.ModelLift - New.ModelFloorUp, Yard),
			TEXT("grange: as its model it keeps its map name, title, traits, place and way in; the box is its stand-in; the footings 0.30 m into the land, the floor 0.75 m over it"));
		int32 Own = 0, Temp = 0; bool bOwn = true;
		for (const FWords& W : New.Words) { if (W.bKeep) { ++Own; bOwn &= !W.Text.Contains(TEXT("TEMP")); } else Temp += W.Text.Contains(TEXT("(TEMP)")) ? 1 : 0; }
		Check(bOwn && Own >= 3 && Temp == 1 && New.Words.ContainsByPredicate([](const FWords& W) { return W.bKeep && W.Text.StartsWith(TEXT("CALICHE GRANGE")) && W.Facing == 90 && W.bLight; }),
			FString::Printf(TEXT("grange: its own sign (CALICHE GRANGE No. 61 on the gable, toward the highway), the marquee and the notice case: %d boards, none TEMP; the TEMP board is the box's"), Own));
		// what stays beside the model: on the land, off the highway and the power line, on no building, lot or other site
		{
			int32 Kept = 0, Gravel = 0, Solid = 0; bool bKept = true, bLand = true; FString OnWhat;
			TArray<FBox2D> Others;
			for (const FSite& S : Sites()) if (S.Id != TEXT("grange")) for (const FPart& P : S.Parts) Others.Append(Footprint(S, P));
			for (int32 I = 1; I < New.Parts.Num(); ++I)
			{
				const FPart& P = New.Parts[I];
				++Kept; Gravel += P.bGround ? 1 : 0;
				bKept &= P.bKeep && P.Group == TEXT("model");
				for (const FBox2D& B : Footprint(New, P))
				{
					if (P.bSolid)
					{
						++Solid;
						bLand &= S47OpenLand::InRim(B.Min.X, B.Min.Y, 50) && S47OpenLand::InRim(B.Max.X, B.Max.Y, 50) && (B.Min.X > 8 || B.Max.X < -8) && !(B.Min.X < 15.6 && B.Max.X > 14.4 && B.Min.Y < 2300 && B.Max.Y > 1640);
					}
					for (const auto& K : Built) if (B.Intersect(FBox2D(FVector2D(K[0], K[2]), FVector2D(K[1], K[3])))) OnWhat = TEXT("a building");
					for (const FBox2D& O : Others) if (B.ExpandBy(-.01).Intersect(O)) OnWhat = TEXT("another site");
				}
			}
			Check(bKept && bLand && OnWhat.IsEmpty() && Gravel >= 30 && Solid == 4,
				FString::Printf(TEXT("grange: %d parts stay beside the model (the flagpole, the marquee, the privy, the tank, %d pieces of the gravel lot), %d of them solid, on the land, off the highway%s"), Kept, Gravel, Solid, OnWhat.IsEmpty() ? TEXT("") : *(TEXT(", but on ") + OnWhat)));
		}
		// the walker's tables: the plan's 40 walls and 21 floors (round 3), the three rails the generator lacks, the pad and its four banks, all
		// inside the pad; the seven tubes (8 lit until 23 Nov: round 3's dead tube at 836.5/522 has no light now) and the four door lamps,
		// none at the dead tube; no steps marked as the land's (a baked pad would drop them)
		{
			bool bTables = New.Walls.Num() == 43 && New.Floors.Num() == 26 && New.Lights.Num() == 11 && New.PadX1 > New.PadX0 && New.PadZ1 > New.PadZ0;
			const FBox2D Pad(FVector2D(New.PadX0 - New.PadBank, New.PadZ0 - New.PadBank), FVector2D(New.PadX1 + New.PadBank, New.PadZ1 + New.PadBank));
			for (const FSite::FWall& W : New.Walls) bTables &= W.MinX < W.MaxX && W.MinZ < W.MaxZ && W.Lo < W.Hi && Pad.IsInside(FVector2D(W.MinX, W.MinZ)) && Pad.IsInside(FVector2D(W.MaxX, W.MaxZ));
			int32 Land = 0;
			for (const FSite::FFloorPad& F : New.Floors) { bTables &= F.MinX < F.MaxX && F.MinZ < F.MaxZ && Pad.ExpandBy(.01).IsInside(FVector2D(F.MinX, F.MinZ)) && Pad.ExpandBy(.01).IsInside(FVector2D(F.MaxX, F.MaxZ)); Land += F.bToLand ? 1 : 0; bTables &= !F.bToLand || FMath::IsNaN(F.Y0) || FMath::IsNaN(F.Y1); }
			int32 Tubes = 0, Doors = 0;
			const FVector2D Dead = SiteXZ(GrangeDeadTubePx, GrangeDeadTubePy);
			for (const FSite::FLight& L : New.Lights) { (L.bOutside ? Doors : Tubes) += 1; bTables &= !(FMath::IsNearlyEqual(L.X, Dead.X) && FMath::IsNearlyEqual(L.Z, Dead.Y)); }
			const FVector2D Flick = SiteXZ(1127, 522);
			bTables &= Land == 4 && Tubes == 7 && Doors == 4 && New.Lights.IsValidIndex(GrangeFlickTube) && !New.Lights[GrangeFlickTube].bOutside
				&& FMath::IsNearlyEqual(New.Lights[GrangeFlickTube].X, Flick.X) && FMath::IsNearlyEqual(New.Lights[GrangeFlickTube].Z, Flick.Y);
			bTables &= New.ModelFoot.MinX >= New.PadX0 && New.ModelFoot.MaxX <= New.PadX1 && New.ModelFoot.MinZ >= New.PadZ0 && New.ModelFoot.MaxZ <= New.PadZ1;
			// (clear of H08 at road x -34.9 to -27.1, z 2253.1 to 2255.9, and its junked car at x -40.6 to -37.4, z 2257.8 to 2259.4)
			const FBox2D Banked = ModelRect(New, { New.PadX0 - New.PadBank, New.PadX1 + New.PadBank, New.PadZ0 - New.PadBank, New.PadZ1 + New.PadBank });
			bTables &= !Banked.Intersect(FBox2D(FVector2D(-34.9, 2253.1), FVector2D(-27.1, 2255.9))) && !Banked.Intersect(FBox2D(FVector2D(-40.6, 2257.8), FVector2D(-37.4, 2259.4)));
			Check(bTables, FString::Printf(TEXT("grange: the walker's tables: %d walls, %d floors (4 banks to the land), %d tubes and %d door lamps, the model's ground inside its pad, the pad and banks clear of H08 and its junked car"), New.Walls.Num(), New.Floors.Num(), Tubes, Doors));
		}
		// the building rule over those tables, as the walker goes (FGrangeWalk)
		{
			FGrangeWalk Wk; Wk.Make(New);
			const TArray<FBox2D> None;
			const auto Out = [&Wk](double X, double Z, double Feet) { return Feet <= Wk.Yard + .15 && !Wk.In(X, Z); };
			const auto Mid = [](const FRoom& R) { return SiteXZ((R.X0 + R.X1) * .5, (R.Y0 + R.Y1) * .5); };
			const auto ShutOf = [](const FOpening& O) -> FBox2D
			{
				if (O.Kind == EOpen::Stair) return FBox2D(SiteXZ(400, O.Y + O.Width * 50), SiteXZ(540, O.Y - O.Width * 50));
				const FVector2D C = SiteXZ(O.X, O.Y); const double H = O.Width * .5;
				return O.bAlongY ? FBox2D(FVector2D(C.X - .15, C.Y - H), FVector2D(C.X + .15, C.Y + H)) : FBox2D(FVector2D(C.X - H, C.Y - .15), FVector2D(C.X + H, C.Y + .15));
			};
			FString Stuck;
			for (const FRoom& R : Rooms()) if (!Wk.Flood(Mid(R), R.Floor, None, Out)) Stuck += FString::Printf(TEXT(" %s"), R.Id);
			Check(Stuck.IsEmpty(), FString::Printf(TEXT("grange: every one of its %d rooms has a way out to the yard%s"), Rooms().Num(), Stuck.IsEmpty() ? TEXT("") : *(TEXT(", but not:") + Stuck)));
			Stuck.Reset();
			for (const FOpening& O : Openings())
			{
				const TArray<FBox2D> Shut = { ShutOf(O) };
				for (const FRoom& R : Rooms()) if (!Wk.Flood(Mid(R), R.Floor, Shut, Out)) Stuck += FString::Printf(TEXT(" %s shut: %s;"), O.Id, R.Id);
			}
			Check(Stuck.IsEmpty(), FString::Printf(TEXT("grange: with any one of its %d openings shut (a door, a way out, a stage stair), every room still gets out%s"), Openings().Num(), Stuck.IsEmpty() ? TEXT("") : *(TEXT(", but:") + Stuck)));
			{
				// (the apron's front and the stage door shut too: no jumping down, no way round outside)
				TArray<FBox2D> Stairs;
				for (const FOpening& O : Openings()) if (O.Kind == EOpen::Stair || FCString::Strcmp(O.Id, TEXT("E3")) == 0) Stairs.Add(ShutOf(O));
				Stairs.Add(FBox2D(SiteXZ(390, 780), SiteXZ(410, 0)));
				const FRoom* Stage = Rooms().FindByPredicate([](const FRoom& R) { return FCString::Strcmp(R.Id, TEXT("stage")) == 0; });
				const FVector2D HallX = SiteXZ(570, 0), HallX1 = SiteXZ(1860, 0);
				const bool bRound = Stage && Wk.Flood(Mid(*Stage), Stage->Floor, Stairs, [&](double X, double Z, double Feet) { return FMath::Abs(Feet) < .05 && X > HallX.X && X < HallX1.X && Z > -3.7 && Z < 3.7; });
				// and the other way: from the hall floor, with the stairs, the swing door and the four ways out shut, nobody climbs onto the stage
				const FRoom& Hall = Rooms()[3];
				TArray<FBox2D> Ring;
				for (const FOpening& O : Openings()) if (O.Kind != EOpen::Door || FCString::Strcmp(O.Id, TEXT("K2")) == 0) Ring.Add(ShutOf(O));
				const double ApronX = SiteXZ(400, 0).X;
				const bool bClimbed = Wk.Flood(Mid(Hall), Hall.Floor, Ring, [&Wk, ApronX](double X, double Z, double Feet) { return Feet > .6 && X < ApronX && Wk.In(X, Z); });
				Check(Stairs.Num() == 4 && bRound && !bClimbed, FString::Printf(TEXT("grange: with both stage stairs, the apron's front and the stage door shut the stage still gets to the hall (D5's stair, the back room, the kitchen, K2); the apron's edge holds one on the hall floor%s"), bClimbed ? TEXT(", but NOT: climbed from the hall") : TEXT("")));
			}
			// a whole walk from the hall: the four ways out, one on each side, each down to the land; no yard under a floor
			{
				const FRoom& Hall = Rooms()[3];
				Wk.Flood(Mid(Hall), Hall.Floor, None, [](double, double, double) { return false; });
				FString Missing;
				for (const FFoot& F : Feet()) { const FVector2D P = SiteXZ(F.X, F.Y); if (!Wk.Reached(P.X, P.Y, Yard)) Missing += FString::Printf(TEXT(" %s"), F.Id); }
				Check(Missing.IsEmpty() && Wk.Leaks == 0 && FCString::Strcmp(Hall.Id, TEXT("hall")) == 0,
					FString::Printf(TEXT("grange: from the hall the walker gets down to the land at E1's steps (east), E2's steps and the ramp (south), E3's stair (west) and E4's steps (north)%s; %d yard steps under a floor"), Missing.IsEmpty() ? TEXT("") : *(TEXT(", but not at:") + Missing), Wk.Leaks));
			}
			// a whole walk in from the lot before the porch: every room, every opening, every hiding place on its floor; the walls stand
			{
				const FVector2D Lot = SiteXZ(2450, 390);   // (site 15.5, 0: a metre past the porch steps' foot)
				Wk.Flood(Lot, Yard, None, [](double, double, double) { return false; });
				FString Missing;
				for (const FRoom& R : Rooms()) { const FVector2D P = Mid(R); if (!Wk.Reached(P.X, P.Y, R.Floor)) Missing += FString::Printf(TEXT(" %s"), R.Id); }
				for (const FOpening& O : Openings())
				{
					const FVector2D C = SiteXZ(O.X, O.Y);
					const FVector2D Across = O.Kind == EOpen::Stair ? FVector2D(.6, 0) : O.bAlongY ? FVector2D(.35, 0) : FVector2D(0, .35);
					// (a stair: its middle at half the stage's height, its foot on the hall floor and its top at the stage's)
					const bool bOpen = O.Kind == EOpen::Stair ? Wk.Reached(C.X, C.Y, O.Floor, .2) && Wk.Reached(C.X + Across.X, C.Y, 0, .2) && Wk.Reached(C.X - Across.X, C.Y, .9, .2)
						: Wk.Reached(C.X, C.Y, O.Floor, .2) && Wk.Reached(C.X + Across.X, C.Y + Across.Y, O.Floor, .2) && Wk.Reached(C.X - Across.X, C.Y - Across.Y, O.Floor, .2);
					if (!bOpen) Missing += FString::Printf(TEXT(" %s"), O.Id);
				}
				FString HidesOff;
				for (const FHide& H : S47GrangePlan::Hides())
				{
					const FVector2D P = SiteXZ(H.X, H.Y);
					const FRoom* R = Rooms().FindByPredicate([&H](const FRoom& Q) { return FCString::Strcmp(Q.Id, H.Room) == 0; });
					const bool bWhere = R ? H.X >= R->X0 && H.X <= R->X1 && H.Y >= R->Y0 && H.Y <= R->Y1 && H.Floor == R->Floor : !Wk.In(P.X, P.Y) && H.Floor == Yard;
					if (!bWhere || !Wk.Reached(P.X, P.Y, H.Floor)) HidesOff += FString::Printf(TEXT(" %s"), H.Id);
				}
				// points inside walls the plan has (any height), and the proscenium's side on the stage
				struct FHeld { double X, Y, Feet; };
				const double Any = std::numeric_limits<double>::quiet_NaN();
				const FHeld Walled[] = { { 880, 770, Any }, { 1100, 10, Any }, { 2090, 150, Any }, { 10, 200, Any }, { 1860, 330, Any }, { 1920, 230, Any }, { 300, -350, Any }, { 590, -200, Any }, { 300, 60, .9 } };
				FString Through;
				for (const FHeld& Hd : Walled) { const FVector2D P = SiteXZ(Hd.X, Hd.Y); if (Wk.Reached(P.X, P.Y, Hd.Feet, .04, .1)) Through += FString::Printf(TEXT(" (%.0f %.0f)"), Hd.X, Hd.Y); }
				Check(Missing.IsEmpty() && HidesOff.IsEmpty() && Through.IsEmpty() && Wk.Leaks == 0 && S47GrangePlan::Hides().Num() == 8,
					FString::Printf(TEXT("grange: in from the lot the walker reaches all %d rooms and %d openings on their floors and all %d hiding places (H1 to H8: the curtain, the stage's wing, the flats, the work table, the cabinet, the coats, the tank, the privy); the walls stand where the plan has them%s%s%s"),
						Rooms().Num(), Openings().Num(), S47GrangePlan::Hides().Num(), Missing.IsEmpty() ? TEXT("") : *(TEXT("; not reached:") + Missing), HidesOff.IsEmpty() ? TEXT("") : *(TEXT("; hides not reached or misplaced:") + HidesOff), Through.IsEmpty() ? TEXT("") : *(TEXT("; walked through walls at") + Through)));
			}
		}
		// the imported mesh against the numbers its pivot was placed by (grange_layout.json round 3: 25.92 x 16.28 x 9.07 m, the pivot at the middle
		// of its base): only where it is in this build
		if (ModelHere())
		{
			const UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, ModelPath(), nullptr, LOAD_NoWarn | LOAD_Quiet);
			const FBox B = Mesh ? Mesh->GetBoundingBox() : FBox(ForceInit);
			const FVector Size = B.IsValid ? B.GetSize() : FVector::ZeroVector;
			const double FootX = (New.ModelFoot.MaxX - New.ModelFoot.MinX) * 100, FootZ = (New.ModelFoot.MaxZ - New.ModelFoot.MinZ) * 100;
			const bool bFits = Mesh && FMath::Abs(Size.X - FootX) < 10 && FMath::Abs(Size.Y - FootZ) < 10 && FMath::Abs(Size.Z - 907) < 15 && FMath::Abs(B.Min.Z) < 2
				&& FMath::Abs(B.Min.X + B.Max.X) < 4 && FMath::Abs(B.Min.Y + B.Max.Y) < 4
				&& FMath::IsNearlyEqual(New.ModelX, (New.ModelFoot.MinX + New.ModelFoot.MaxX) * .5, .01) && FMath::IsNearlyEqual(New.ModelZ, (New.ModelFoot.MinZ + New.ModelFoot.MaxZ) * .5, .01);
			Check(bFits, FString::Printf(TEXT("grange: the imported model is %.0f x %.0f x %.0f cm (the site's numbers want %.0f x %.0f x 907, the pivot at the middle of its base)%s"),
				Size.X, Size.Y, Size.Z, FootX, FootZ, bFits ? TEXT("") : TEXT(": read ModelX/Z, ModelFoot and the pad from grange_layout.json again (IMPORT.md)")));
		}
		else Lines.Add(FString::Printf(TEXT("INFO temp sites: grange: the model is not imported (%s, IMPORT.md): the box stands, as before"), ModelPath()));
	}
	// The strips cover a turned box and do not reach far past it.
	{
		FSite T; T.X = 0; T.Z = 0; T.Yaw = 30; FPart P = Box(0, 0, 4.3, 18, 3, Grey);
		const TArray<FBox2D> Strips = Footprint(T, P);
		double Area = 0; for (const FBox2D& B : Strips) Area += B.GetArea();
		bool bCovers = true;
		for (double U = -2.1; U <= 2.1; U += .7) for (double V = -8.9; V <= 8.9; V += 1.1)
		{
			const FVector2D Q = ToRoad(T, U, V);
			bCovers &= Strips.ContainsByPredicate([&Q](const FBox2D& B) { return B.ExpandBy(1e-6).IsInside(Q); });
		}
		FSite Square0; Square0.X = 0; Square0.Z = 0; Square0.Yaw = 0; const FPart Plain = Box(0, 0, 4.3, 18, 3, Grey);   // built fresh: the lots' own Yaw must not enter
		Check(bCovers && Area >= 4.3 * 18 && Area < 4.3 * 18 * 1.6 && Footprint(Square0, Plain).Num() == 1, FString::Printf(TEXT("a box turned 30 degrees is covered by %d strips (%.0f m2 for 77), a square one by one box"), Strips.Num(), Area));
	}
	// A box only a little turned (every lot of the court, as it is): the strips stand under .3 m out of the true rectangle.
	{
		double Worst = 0;
		for (const FSite& S : Sites()) for (const FPart& P : S.Parts)
		{
			if (FMath::IsNearlyZero(P.Yaw) || !P.bSolid) continue;
			const FVector2D Mid = ToRoad(S, P.X, P.Z);
			for (const FBox2D& B : Footprint(S, P))
				for (const FVector2D& V : { B.Min, B.Max, FVector2D(B.Min.X, B.Max.Y), FVector2D(B.Max.X, B.Min.Y) })
				{
					const FVector2D In = S47TownSitesLocal::Turn(V.X - Mid.X, V.Y - Mid.Y, -(S.Yaw + P.Yaw));   // in the box's own frame
					Worst = FMath::Max(Worst, FVector2D(FMath::Max(FMath::Abs(In.X) - P.W * .5, 0.0), FMath::Max(FMath::Abs(In.Y) - P.D * .5, 0.0)).Size());
				}
		}
		Check(Worst < .3, FString::Printf(TEXT("the strips of a slightly turned box stand %.2f m out of it at most"), Worst));
	}
	// On the catalogue, with what an event needs of them.
	const TArray<FS47EventPlace> Places = EventPlaces();
	int32 Boxes = 0; for (const FSite& S : Sites()) Boxes += S.bLandmark ? 0 : 1;
	bool bPlaces = Places.Num() == Boxes && !Places.ContainsByPredicate([](const FS47EventPlace& P) { return P.Id == TEXT("breather"); });
	for (const FS47EventPlace& P : Places) bPlaces &= P.HasAny(ES47PlaceTrait::Open | ES47PlaceTrait::Lot) && !P.Has(ES47PlaceTrait::Door) && !P.Has(ES47PlaceTrait::Window) && S47OpenLand::InRim(P.X, P.Z);
	Check(bPlaces, TEXT("each is a place for events: open ground or a lot, and no door or window it does not have"));
	// Turned by its row: the trailer park turned a quarter round keeps its middle and its entrance swings to the south.
	{
		FSite T = Sites()[0]; T.Yaw = 90;
		const FVector2D In = ToRoad(T, T.EntryX, T.EntryZ);
		Check(FMath::IsNearlyEqual(In.X, T.X, 1e-6) && FMath::IsNearlyEqual(In.Y, T.Z + T.EntryX, 1e-6), TEXT("a row's Yaw turns the whole site about its middle, clockwise"));
	}
	// N1110: the Breather's pieces carry its four uses, and its rock and fence close the mouth off all round.
	if (const FSite* B = Find(TEXT("breather")))
	{
		TSet<FString> Uses; for (const FPart& P : B->Parts) if (!P.Use.IsEmpty()) Uses.Add(P.Use);
		const FVector2D Mouth = ToRoad(*B, -.47, .3), Out = ToRoad(*B, 4.5, .3);
		bool bClosed = true;
		// Every way out of the mouth to the gate's side crosses something solid: the lines from it to points round the front.
		for (double Z = -9; Z <= 10; Z += .5)
		{
			const FVector2D To = ToRoad(*B, 6.0, Z);
			bool bCross = false;
			for (const FPart& P : B->Parts) if (P.bSolid) for (const FBox2D& Fp : Footprint(*B, P))
				for (double U = .02; U <= 1 && !bCross; U += .002) if (Fp.ExpandBy(.01).IsInside(Mouth + (To - Mouth) * U) && !Fp.IsInside(Mouth)) bCross = true;
			bClosed &= bCross;
		}
		Check(Uses.Num() == 4 && Uses.Contains(TEXT("ff:breather:gate")) && bClosed && FVector2D::Distance(Mouth, Out) < 6,
			FString::Printf(TEXT("the Breather: %d uses on its pieces (gate, sign, plaque, hut), and no way from the mouth out to the street but through the fence"), Uses.Num()));
	}
	// BLOCKERS-20261109: school's open playground yard stays in SolidFootprints (plants/visitors) but not DriveFootprints (no unfenced drive rectangle),
	// and SliceRockFoot turns a rotated cluster-rock foot into tight <= 60 cm hull strips that stay inside the drawn rock.
	{
		const bool bWasSchool = S47TownSitesLocal::ModelsUpSet.Contains(TEXT("school"));
		if (!bWasSchool) S47TownSitesLocal::ModelsUpSet.Add(TEXT("school"));
		const FSite* Sch = Find(TEXT("school"));
		const FBox2D Yard = Sch && Sch->Yards.Num() ? ModelRect(*Sch, Sch->Yards[0]) : FBox2D(ForceInit);
		const auto HasBox = [](const TArray<FBox2D>& Boxes, const FBox2D& Target)
		{
			return Boxes.ContainsByPredicate([&Target](const FBox2D& B)
			{
				return FMath::Abs(B.Min.X - Target.Min.X) < .05 && FMath::Abs(B.Max.X - Target.Max.X) < .05
					&& FMath::Abs(B.Min.Y - Target.Min.Y) < .05 && FMath::Abs(B.Max.Y - Target.Max.Y) < .05;
			});
		};
		const bool bYardSolidOnly = S47TownSitesLocal::CVarTruckFoot.GetValueOnAnyThread() == 0
			|| (Yard.bIsValid && HasBox(SolidFootprints(), Yard) && !HasBox(DriveFootprints(), Yard));
		if (!bWasSchool) S47TownSitesLocal::ModelsUpSet.Remove(TEXT("school"));
		Check(bYardSolidOnly, TEXT("school playground yard (23x14 m) stays in SolidFootprints without adding an unfenced DriveFootprints wall"));

		TArray<FVector2D> Oval;
		FBox Foot(ForceInit);
		const double C = FMath::Cos(FMath::DegreesToRadians(-28.0)), Sn = FMath::Sin(FMath::DegreesToRadians(-28.0));
		for (int32 A = 0; A < 16; ++A)
		{
			const double Th = 2.0 * PI * A / 16.0, Lx = 240.0 * FMath::Cos(Th), Ly = 155.0 * FMath::Sin(Th);
			const FVector2D Pt(Lx * C - Ly * Sn, Lx * Sn + Ly * C);
			Oval.Add(Pt);
			Foot += FVector(Pt.X, Pt.Y, 0.0);
		}
		TArray<FBox2D> Strips;
		const bool bSliced = S47TownSitesLocal::SliceRockFoot(Oval, Foot, 5.0, Strips, 60.0);
		bool bTight = bSliced && Strips.Num() >= 4;
		const FVector2D CornerMin(Foot.Min.X / 100.0, Foot.Min.Y / 100.0), CornerMax(Foot.Max.X / 100.0, Foot.Max.Y / 100.0);
		for (const FBox2D& St : Strips)
		{
			const FVector2D Sz = St.GetSize();
			bTight &= FMath::Min(Sz.X, Sz.Y) <= .65 && !St.IsInside(CornerMin) && !St.IsInside(CornerMax);
		}
		Check(bTight, FString::Printf(TEXT("Breather rock SliceRockFoot cuts rotated cluster hull into %d tight strips without bare corners"), Strips.Num()));
	}
	// SCHOOL-PLAYGROUND: the bought pieces' file (passes with and without the assets)
	for (const FSite& S : Sites()) if (!S.DressFile.IsEmpty())
	{
		TArray<FSite::FDress> Dress; FString Error;
		const bool bRead = ReadDress(S.DressFile, Dress, &Error);
		bool bGood = bRead && Dress.Num() > 0; int32 Here = 0;
		TSet<FString> Ids, Groups;
		for (const FPart& P : S.Parts) if (!P.Group.IsEmpty()) Groups.Add(P.Group);
		for (const FSite::FDress& D : Dress)
		{
			bGood &= !D.Id.IsEmpty() && !Ids.Contains(D.Id) && D.Asset.StartsWith(TEXT("/Game/Licensed/Cosmos")) && D.Scale > .5 && D.Scale < 1.5 && (D.Replaces.IsEmpty() || Groups.Contains(D.Replaces));
			// on the yard or the pad, outside the building
			bGood &= S.Yards.ContainsByPredicate([&D](const FSite::FWall& Y) { return D.X > Y.MinX && D.X < Y.MaxX && D.Z > Y.MinZ && D.Z < Y.MaxZ; });
			Ids.Add(D.Id);
			Here += FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(D.Asset)) ? 1 : 0;
		}
		Check(bGood, FString::Printf(TEXT("%s: %s reads%s: %d pieces with an id, a licensed path and a sane scale, each on the site's own yard, each standing in for a known group of boxes or none; %d of the assets are here"), *S.Id, *S.DressFile, bRead ? TEXT("") : *(TEXT(" NOT (") + Error + TEXT(")")), Dress.Num(), Here));
	}
	// BLOCKERS-20261109: DressedGroups (such as school_cosmos.json's seesaw and benches, and missing-model :model groups)
	// leave both walk (SetColliders) and drive (SetDrive) via PartActiveInCollision; non-replaced parts stay active, and
	// without DressedGroups the stand-in groups stay active for both walk and drive.
	if (const FSite* Sch = Find(TEXT("school")))
	{
		TArray<FSite::FDress> Dress; FString Error;
		const bool bRead = ReadDress(Sch->DressFile, Dress, &Error);
		TSet<FString> Dressed;
		for (const FSite::FDress& D : Dress) if (!D.Replaces.IsEmpty()) Dressed.Add(Sch->Id + TEXT(":") + D.Replaces);
		const TSet<FString> Empty;
		int32 Seesaw = 0, Benches = 0, Swings = 0, ReplacedActive = 0, UnreplacedActive = 0, KeptActive = 0;
		for (const FPart& P : Sch->Parts)
		{
			if (!P.bSolid) continue;
			const bool bWithDress = PartActiveInCollision(*Sch, P, true, Dressed);
			const bool bWithoutDress = PartActiveInCollision(*Sch, P, true, Empty);
			if (P.Group == TEXT("seesaw")) { ++Seesaw; ReplacedActive += bWithDress ? 1 : 0; UnreplacedActive += bWithoutDress ? 1 : 0; }
			else if (P.Group == TEXT("benches")) { ++Benches; ReplacedActive += bWithDress ? 1 : 0; UnreplacedActive += bWithoutDress ? 1 : 0; }
			else if (P.Group == TEXT("swings")) { ++Swings; KeptActive += bWithDress ? 1 : 0; }
		}
		bool bGrangeModel = false;
		if (const FSite* Gr = Find(TEXT("grange")))
		{
			const TSet<FString> GrDressed = { TEXT("grange:model") };
			for (const FPart& P : Gr->Parts) if (P.bSolid && P.Group == TEXT("model")) bGrangeModel |= PartActiveInCollision(*Gr, P, false, GrDressed);
		}
		Check(bRead && Seesaw > 0 && Benches > 0 && Swings > 0 && ReplacedActive == 0 && UnreplacedActive == Seesaw + Benches && KeptActive == Swings && !bGrangeModel,
			FString::Printf(TEXT("DressedGroups retire replaced solid parts for both walk and drive (school seesaw=%d, benches=%d, swings=%d kept)"), Seesaw, Benches, Swings));
	}
	// Reconciliation between SolidFootprints() (plants/visitors/sheet) and WalkFootprints()/DriveFootprints() (walker/truck):
	// without models or dress, every solid footprint holds both; with standing ModelsUp() and school_cosmos DressedGroups active,
	// only explicitly replaced footprints (ModelFoot->Walls, Yards, TruckFoot->ModelFoot, DressedGroups) differ, with 0 unexpected misses.
	{
		const TSet<FString> SavedModels = S47TownSitesLocal::ModelsUpSet;
		const auto ContainsCenter = [](const TArray<FBox2D>& Boxes, const FBox2D& Target)
		{
			const FVector2D C = Target.GetCenter();
			return Boxes.ContainsByPredicate([&C](const FBox2D& B) { return C.X >= B.Min.X && C.X <= B.Max.X && C.Y >= B.Min.Y && C.Y <= B.Max.Y; });
		};
		S47TownSitesLocal::ModelsUpSet.Reset();
		const TArray<FBox2D> PlainSolid = SolidFootprints();
		const TArray<FBox2D> PlainWalk = WalkFootprints();
		const TArray<FBox2D> PlainDrive = DriveFootprints();
		int32 PlainWalkMiss = 0, PlainDriveMiss = 0;
		for (const FBox2D& B : PlainSolid)
		{
			if (!ContainsCenter(PlainWalk, B)) ++PlainWalkMiss;
			if (!ContainsCenter(PlainDrive, B)) ++PlainDriveMiss;
		}
		Check(PlainSolid.Num() > 0 && PlainWalk.Num() == PlainSolid.Num() && PlainDrive.Num() == PlainSolid.Num() && PlainWalkMiss == 0 && PlainDriveMiss == 0,
			FString::Printf(TEXT("SolidFootprints matches WalkFootprints and DriveFootprints 1:1 without models/dress (%d boxes, walk miss=%d, drive miss=%d)"), PlainSolid.Num(), PlainWalkMiss, PlainDriveMiss));

		for (const FSite& S : Sites()) if (!S.Model.IsEmpty() && Square(S.Yaw)) S47TownSitesLocal::ModelsUpSet.Add(S.Id);
		TSet<FString> Dressed;
		if (const FSite* Sch = Find(TEXT("school")))
		{
			TArray<FSite::FDress> Dress; FString Error;
			if (ReadDress(Sch->DressFile, Dress, &Error))
				for (const FSite::FDress& D : Dress) if (!D.Replaces.IsEmpty()) Dressed.Add(Sch->Id + TEXT(":") + D.Replaces);
		}
		const bool bTruckFoot = S47TownSitesLocal::CVarTruckFoot.GetValueOnAnyThread() != 0;
		const TArray<FBox2D> ModelSolid = SolidFootprints();
		const TArray<FBox2D> ModelWalk = WalkFootprints(&Dressed);
		const TArray<FBox2D> ModelDrive = DriveFootprints(&Dressed);
		int32 TotalChecked = 0, ExpectedWalkExcluded = 0, ExpectedDriveExcluded = 0, UnexpectedWalkMiss = 0, UnexpectedDriveMiss = 0;
		for (const FSite& S : Sites())
		{
			const bool bModel = ModelsUp().Contains(S.Id);
			for (const FPart& P : S.Parts)
			{
				if (!P.bSolid || (bModel && !P.bKeep)) continue;
				const bool bDressed = !P.Group.IsEmpty() && Dressed.Contains(S.Id + TEXT(":") + P.Group);
				for (const FBox2D& B : Footprint(S, P))
				{
					++TotalChecked;
					if (bDressed)
					{
						if (!ContainsCenter(ModelWalk, B)) ++ExpectedWalkExcluded;
						if (!ContainsCenter(ModelDrive, B)) ++ExpectedDriveExcluded;
					}
					else
					{
						if (!ContainsCenter(ModelWalk, B)) ++UnexpectedWalkMiss;
						if (!ContainsCenter(ModelDrive, B)) ++UnexpectedDriveMiss;
					}
				}
			}
			if (!bModel) continue;
			const FBox2D MF = ModelRect(S, S.ModelFoot);
			++TotalChecked;
			if (S.Walls.Num() > 0 && !ContainsCenter(ModelWalk, MF)) ++ExpectedWalkExcluded;
			else if (!ContainsCenter(ModelWalk, MF)) ++UnexpectedWalkMiss;
			if (bTruckFoot && !S.TruckFoot.IsEmpty())
			{
				if (!ContainsCenter(ModelDrive, MF)) ++ExpectedDriveExcluded;
			}
			else if (!ContainsCenter(ModelDrive, MF)) ++UnexpectedDriveMiss;
			for (const FSite::FWall& Y : S.Yards)
			{
				const FBox2D YF = ModelRect(S, Y);
				++TotalChecked;
				if (!ContainsCenter(ModelWalk, YF)) ++ExpectedWalkExcluded;
				if (bTruckFoot) { if (!ContainsCenter(ModelDrive, YF)) ++ExpectedDriveExcluded; }
				else if (!ContainsCenter(ModelDrive, YF)) ++UnexpectedDriveMiss;
			}
		}
		bool bAllValid = TotalChecked == ModelSolid.Num() && !ModelWalk.IsEmpty() && !ModelDrive.IsEmpty();
		for (const FBox2D& B : ModelWalk) bAllValid &= B.Min.X < B.Max.X && B.Min.Y < B.Max.Y;
		for (const FBox2D& B : ModelDrive) bAllValid &= B.Min.X < B.Max.X && B.Min.Y < B.Max.Y;
		for (const FSite& S : Sites())
		{
			if (!ModelsUp().Contains(S.Id)) continue;
			for (const FSite::FWall& Wl : S.Walls) bAllValid &= ContainsCenter(ModelWalk, ModelRect(S, Wl));
			for (const FSite::FWall& Tf : S.TruckFoot) bAllValid &= ContainsCenter(ModelDrive, ModelRect(S, Tf));
		}
		S47TownSitesLocal::ModelsUpSet = SavedModels;
		Check(bAllValid && UnexpectedWalkMiss == 0 && UnexpectedDriveMiss == 0 && ExpectedWalkExcluded > 0 && ExpectedDriveExcluded > 0,
			FString::Printf(TEXT("SolidFootprints (%d) reconciles with WalkFootprints (%d excluded, %d unexpected miss) and DriveFootprints (%d excluded, %d unexpected miss) with models and dress active"),
				ModelSolid.Num(), ExpectedWalkExcluded, UnexpectedWalkMiss, ExpectedDriveExcluded, UnexpectedDriveMiss));
	}
	// CHURCH: the cemetery is not a trap: three ways through its fence a walker fits (0.3 m each side), and whole runs between them.
	if (const FSite* C = Find(TEXT("cemetery")))
	{
		TArray<FBox2D> Fence;
		for (const FPart& P : C->Parts) if (P.bSolid) Fence.Append(Footprint(*C, P));
		const auto Open = [&](double X, double Z) { const FVector2D At = ToRoad(*C, X, Z); return !Fence.ContainsByPredicate([&At](const FBox2D& B) { return B.ExpandBy(.3).IsInside(At); }); };
		const int32 Ways = (Open(-11, 0) ? 1 : 0) + (Open(11, 0) ? 1 : 0) + (Open(3.9, -11) ? 1 : 0);
		const bool bHeld = !Open(-11, -6) && !Open(11, 6) && !Open(-4, -11) && !Open(0, 10) && !Open(-11, 5);
		const FBox2D Yard = C->Yards.Num() ? ModelRect(*C, C->Yards[0]) : FBox2D(ForceInit);
		Check(C->bLandmark && Ways == 3 && bHeld && Yard.Min.X > 35.5 && Yard.Max.Y < 2108,
			FString::Printf(TEXT("the cemetery: behind the church (road x %.1f to %.1f, z %.1f to %.1f), %d ways through its fence (the gate, the east gap, the north gap), the rest of it whole"), Yard.Min.X, Yard.Max.X, Yard.Min.Y, Yard.Max.Y, Ways));
	}
	{
		const TArray<FS47SchoolWalk::FStep> PrimarySteps = BuildSchoolWalkSteps(false);
		const TArray<FS47SchoolWalk::FStep> AltSteps = BuildSchoolWalkSteps(true);
		bool bStepsOk = PrimarySteps.Num() == 65 && AltSteps.Num() > 0;
		bool bAltGround = false, bAltYard = false, bAltBasement = false, bAvoidsE1S1 = true;
		const auto ValidStep = [](const FS47SchoolWalk::FStep& St)
		{
			return St.Name != nullptr && *St.Name != 0 && FMath::IsFinite(St.Px) && FMath::IsFinite(St.Py) && FMath::IsFinite(St.Floor) && St.Tol > 0;
		};
		for (const FS47SchoolWalk::FStep& St : PrimarySteps) bStepsOk &= ValidStep(St);
		for (const FS47SchoolWalk::FStep& St : AltSteps)
		{
			bStepsOk &= ValidStep(St);
			bAltGround |= FMath::IsNearlyEqual(St.Floor, 0.0, 1e-3);
			bAltYard |= FMath::IsNearlyEqual(St.Floor, -0.6, 1e-3);
			bAltBasement |= FMath::IsNearlyEqual(St.Floor, -3.4, 1e-3);
			bAvoidsE1S1 &= !(FMath::Abs(St.Px - 1400.0) < 120.0 && FMath::Abs(St.Py) < 40.0);
			bAvoidsE1S1 &= !(St.Px >= 1180.0 && St.Px <= 1620.0 && FMath::Abs(St.Py - 1800.0) < 40.0);
		}
		Check(bStepsOk && bAltGround && bAltYard && bAltBasement && bAvoidsE1S1,
			FString::Printf(TEXT("school walk step builder: primary %d steps, alt-route %d steps (ground=%d, yard=%d, basement=%d, avoids E1/S1=%d)"),
				PrimarySteps.Num(), AltSteps.Num(), bAltGround ? 1 : 0, bAltYard ? 1 : 0, bAltBasement ? 1 : 0, bAvoidsE1S1 ? 1 : 0));
	}
	bAll &= S47CemeteryV2::SelfTest(Lines);   // CHURCH-CEMETERY-20261113: the gate, the low places, the lamp, the lived detail
	bAll &= S47Breather::SelfTest(Lines);
	return bAll;
}

// ---------- in the world ----------

double FS47TownSites::Ground(double RoadX, double RoadZ, bool bWithFloor) const
{
	// The walker's own floor where the player is on the road's land; otherwise the land's shape, as FS47Places seats its props.
	if (bWithFloor && M && M->Player && M->Player->Floor && M->Web && (M->Web->Area() == TEXT("road") || M->Web->Area() == TEXT("diner")))
	{
		const FVector Road = S47Legs::ORIGINS(TEXT("road"));
		const double F = M->Player->Floor(Road.X + RoadX, Road.Z + RoadZ);
		if (FMath::IsFinite(F)) return F;
	}
	return S47Legs::ORIGINS(TEXT("road")).Y + S47RoadTerrain::SurfaceY(RoadX, RoadZ);
}

bool FS47TownSites::Build()
{
	using namespace S47TownSitesLocal;
	using namespace S47TownSites;
	if (bBuilt) return true;
	if (!M || !IsValid(M->Web.Get())) return false;
	AS47Web* W = M->Web.Get();
	const int32 Root = W->Handle(TEXT("world.legs.road.area.group"));
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, CubePath);
	UStaticMesh* Cyl = LoadObject<UStaticMesh>(nullptr, CylPath);
	UStaticMesh* Ball = LoadObject<UStaticMesh>(nullptr, SpherePath);   // the festoon bulbs (the cube where it is missing)
	UMaterialInterface* Lit = LoadObject<UMaterialInterface>(nullptr, LitPath);
	if (Root < 0 || !Cube || !Cyl || !Lit) return false;
	TMap<uint32, UMaterialInstanceDynamic*> Mats;
	const auto Mat = [&](uint32 Hex)
	{
		if (UMaterialInstanceDynamic** Had = Mats.Find(Hex)) return *Had;
		UMaterialInstanceDynamic* D = UMaterialInstanceDynamic::Create(Lit, W);
		D->SetVectorParameterValue(TEXT("Color"), S47Three::Hex(Hex)); D->SetScalarParameterValue(TEXT("Roughness"), .9f); D->SetScalarParameterValue(TEXT("NativeLighting"), 1);
		return Mats.Add(Hex, D);
	};
	// TRAILERS-STRINGLIGHTS-20261122: the festoon bulbs' two looks: dull glass (the lit opaque one) and, lit, the web's unlit additive two-sided
	// material in 2700 K (0xffc27a, a little over 1 so the bloom takes it); where that material is missing the lit one in a bright cream.
	{
		UMaterialInterface* AddBase = LoadObject<UMaterialInterface>(nullptr, AddPath, nullptr, LOAD_NoWarn | LOAD_Quiet);
		UMaterialInstanceDynamic* On = AddBase ? UMaterialInstanceDynamic::Create(AddBase, W) : nullptr;
		if (On)
		{
			On->SetVectorParameterValue(TEXT("Color"), S47Three::Hex(0xffc27a) * 2.4f);
			On->SetScalarParameterValue(TEXT("UseMap"), 0.f); On->SetScalarParameterValue(TEXT("UseInstanceColor"), 0.f);
		}
		BulbOff.Reset(Mat(0x8c8678)); BulbOn.Reset(On ? static_cast<UMaterialInterface*>(On) : Mat(0xffe2b0)); BulbLit = -1;
	}
	// TRAILERPARK-TEXTURES-20261122: the parts with a material set get it when they are seated (Seat, below), over the flat colour given here
	bTrailerTex = CVarTrailerTextures.GetValueOnAnyThread() != 0;
	// CHURCH: the lot gravel S47Lived lays in front of Caliche's buildings, for a path on the land
	const TCHAR* const GravelPath = TEXT("/Game/Lived/Town/Materials/M_Lived_LotGravel");
	UMaterialInterface* GravelDecal = FPackageName::DoesPackageExist(GravelPath) ? LoadObject<UMaterialInterface>(nullptr, *(FString(GravelPath) + TEXT(".M_Lived_LotGravel"))) : nullptr;
	UStaticMeshComponent* Hall = W->TownLevel ? W->TownLevel->ClaimGrange(W) : nullptr;
	if (W->TownLevel) W->TownLevel->PlaceSchool(false, W);
 int32 Models = 0;
	S47TownSitesLocal::ModelsUpSet.Reset();
	DressedGroups.Reset();
	for (const FSite& S : Sites(Scene.Get()))
	{
		// CHURCH: a landmark's own yard is kept bare of plants as the land lies (no pad)
		if (S.bLandmark && S.Yards.Num() && S47TownSitesLocal::Square(S.Yaw))
		{
			TArray<S47GroundEdits::FRect> Bare;
			for (const FSite::FWall& Y : S.Yards) { const FBox2D B = ModelRect(S, Y); S47GroundEdits::FRect O; O.X = B.GetCenter().X; O.Z = B.GetCenter().Y; O.HalfX = B.GetExtent().X + .5; O.HalfZ = B.GetExtent().Y + .5; Bare.Add(O); }
			S47GroundEdits::SetBare(S.Id, Bare);
		}
		// SCHOOL-PLAYGROUND: the bought pieces that are here, each on the land where the file says; the boxes they stand in for go unseen.
		if (!S.DressFile.IsEmpty())
		{
			FString Error;
			TArray<FSite::FDress> Dress;
			if (!ReadDress(S.DressFile, Dress, &Error)) UE_LOG(LogS47TownSites, Warning, TEXT("S47: temp sites: %s: %s"), *S.Id, *Error);
			TArray<FString> Missing;
			int32 Up = 0;
			for (int32 I = 0; I < Dress.Num(); ++I)
			{
				const FSite::FDress& D = Dress[I];
				UStaticMesh* Mesh = FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(D.Asset)) ? LoadObject<UStaticMesh>(nullptr, *D.Asset) : nullptr;
				// (CHURCH: a piece with a box stands as that box while its asset is not here)
				const bool bBox = !Mesh && D.BoxH > 0;
				if (!Mesh) { Missing.Add(D.Id); if (!bBox) continue; Mesh = Cube; }
				UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(W, *FString::Printf(TEXT("S47SiteDress_%s_%s"), *S.Id, *D.Id));
				C->SetMobility(EComponentMobility::Movable); C->SetupAttachment(W->GetRootComponent());
				C->SetStaticMesh(Mesh); C->SetCastShadow(true);
				if (bBox) C->SetMaterial(0, Mat(0x8f8d86));
				C->SetCollisionEnabled(ECollisionEnabled::QueryOnly); C->SetCollisionResponseToAllChannels(ECR_Ignore);
				C->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block); C->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Block);
				C->RegisterComponent();
				FBuiltPart B; B.Site = S.Id; B.Dress = I; B.Comp = C; Parts.Add(B);
				if (bBox) continue;
				if (!D.Replaces.IsEmpty()) DressedGroups.Add(S.Id + TEXT(":") + D.Replaces);
				++Up;
			}
			S47TownSitesLocal::DressOf.Add(S.Id, Dress);
			if (Missing.Num()) UE_LOG(LogS47TownSites, Display, TEXT("S47: temp sites: %s: %d of %d Cosmos pieces not here (Tools/cosmosplayground), the boxes stand for them: %s"), *S.Id, Missing.Num(), Dress.Num(), *FString::Join(Missing, TEXT(", ")));
			if (Up) UE_LOG(LogS47TownSites, Display, TEXT("S47: temp sites: %s: %d Cosmos pieces stand on the site, in place of %d groups of boxes"), *S.Id, Up, DressedGroups.Num());
		}
		// The site's real model, when its asset is there (SCHOOL-V2 stage 2); the stand-in boxes and their words go unseen then.
		const FName Key = FS47TownLevel::RemodelKey(S.Id, TEXT("Model"));
		UStaticMeshComponent* Baked = nullptr;
		if (W->TownLevel && !S.Model.IsEmpty())
		{
			const FVector Road = S47Legs::ORIGINS(TEXT("road"));
			const FVector2D At = ToRoad(S, S.ModelX, S.ModelZ);
			const FTransform WalkPlan(FRotator(0, S.Yaw + S.ModelYaw, 0), S47Three::ToUE(FVector(Road.X + At.X, 0, Road.Z + At.Y)));
			Baked = S.Id == TEXT("grange") && Hall ? Hall : W->TownLevel->Claim(Key, &WalkPlan);
		}
		UStaticMesh* Model = nullptr;
		if (Baked) Model = Baked->GetStaticMesh();
		else if (!S.Model.IsEmpty()) Model = LoadObject<UStaticMesh>(nullptr, *S.Model);
		if (!S.Model.IsEmpty() && !Model)
		{
			UE_LOG(LogS47TownSites, Display, TEXT("S47: temp sites: %s has no model at %s (Tools/freemodels/import_free.sh): its boxes stand"), *S.Id, *S.Model);
			// GRANGE-SITE-20261123: what was made to stand beside the model (Group "model") goes unseen with it, and out of the walk
			DressedGroups.Add(S.Id + TEXT(":model"));
		}
		if (Model)
		{
			UStaticMeshComponent* C = Baked;
			if (!C)
			{
				C = NewObject<UStaticMeshComponent>(W, *FString::Printf(TEXT("S47Site_%s_Model"), *S.Id));
				C->ComponentTags.AddUnique(Key);
				C->SetMobility(EComponentMobility::Movable); C->SetupAttachment(W->GetRootComponent());
				C->SetStaticMesh(Model); C->SetCastShadow(true);
			}
			else UE_LOG(LogS47TownSites, Display, TEXT("S47 Town: bound %s at %s"), *Key.ToString(), *C->GetComponentLocation().ToString());
			// As the boxes: sight, camera and use rays stop at its walls (complex collision from the import); the walker and the truck are
			// still held by the stand-in boxes' footprints until the walls get colliders of their own (stage 3).
			C->SetCollisionEnabled(ECollisionEnabled::QueryOnly); C->SetCollisionResponseToAllChannels(ECR_Ignore);
			C->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block); C->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Block);
			if (!Baked) C->RegisterComponent();
			FBuiltPart B; B.Site = S.Id; B.bModel = true; B.Comp = C; Parts.Add(B);
			++Models;
			if (S47TownSitesLocal::Square(S.Yaw)) S47TownSitesLocal::ModelsUpSet.Add(S.Id);
			if (S.PadX1 > S.PadX0)
				for (int32 Side = -FMath::Max(1, S.PadTops.Num()); Side < 4; ++Side)
				{
					// (the top's pieces first, then the four banks)
					UStaticMeshComponent* PC = NewObject<UStaticMeshComponent>(W, *FString::Printf(TEXT("S47Site_%s_Pad%d"), *S.Id, Side + 100));
					PC->SetMobility(EComponentMobility::Movable); PC->SetupAttachment(W->GetRootComponent());
					PC->SetStaticMesh(Cube); PC->SetMaterial(0, Mat(S.PadColour)); PC->SetCastShadow(true);
					PC->SetCollisionEnabled(ECollisionEnabled::QueryOnly); PC->SetCollisionResponseToAllChannels(ECR_Ignore);
					PC->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block); PC->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Block);
					PC->RegisterComponent();
					FBuiltPart PB; PB.Site = S.Id; PB.PadSide = FMath::Max(Side, -1); PB.PadPiece = Side < 0 ? -Side - 1 : 0; PB.Comp = PC; Parts.Add(PB);
				}
			const FBox MB = Model->GetBoundingBox();
			UE_LOG(LogS47TownSites, Display, TEXT("S47: temp sites: %s stands as its model (bounds x %.0f..%.0f y %.0f..%.0f z %.0f..%.0f cm; %d walls, %d floors, %d lights)"), *S.Id, MB.Min.X, MB.Max.X, MB.Min.Y, MB.Max.Y, MB.Min.Z, MB.Max.Z, S.Walls.Num(), S.Floors.Num(), S.Lights.Num());
		}
		int32 BoundaryCount = 0, BoundCount = 0;
		const bool bSchool = S.Id == TEXT("school");
		const bool bAuditBoundary = FParse::Param(FCommandLine::Get(), bSchool ? TEXT("S47SchoolFixedAudit") : TEXT("S47CemeteryAudit"));
		int32 Shells = 0;
		for (int32 I = 0; I < S.Parts.Num(); ++I)
		{
			const FPart& P = S.Parts[I];
			const FString Name = FString::Printf(TEXT("S47TempSite_%s_%d"), *S.Id, I);
			if (P.bGround && GravelDecal)
			{
				UDecalComponent* D = NewObject<UDecalComponent>(W, *Name);
				D->SetupAttachment(W->GetRootComponent()); D->SetDecalMaterial(GravelDecal); D->SetFadeScreenSize(0.f); D->SortOrder = -1;
				D->RegisterComponent();
				S47Fab1123::DressLot(W, D);   // (FAB-1123, s47.look.Fab1123: the gravel road scan under the old outline)
				FBuiltPart B; B.Site = S.Id; B.Part = I; B.Comp = D; Parts.Add(B);
				continue;
			}
			// Only fixed parts. Moving gate leaves and the scenario swing have their own builders.
			const TCHAR* Yard = bSchool ? SchoolYardGroup(P, I) : nullptr;
			const bool bPerimeter = S.Id == TEXT("cemetery")
				&& (P.Group == TEXT("cemetery_wall") || P.Group == TEXT("cemetery_gate") || P.Group == TEXT("cemetery_fence"));
			if ((Yard || bPerimeter) && !P.bGround && !P.bBulb && P.Use.IsEmpty() && P.Shell.IsEmpty()
				&& !P.bShellOnly && P.Tex == ETrailerTex::None && !(Model && !P.bKeep)
				&& !DressedGroups.Contains(S.Id + TEXT(":") + P.Group))
			{
				++BoundaryCount;
				const FName BoundaryKey = FS47TownLevel::RemodelKey(S.Id, Yard
					? FString::Printf(TEXT("Yard_%s_%03d"), Yard, I) : FString::Printf(TEXT("%s_%03d"), *P.Group.Mid(9), I));
				const FVector Road = S47Legs::ORIGINS(TEXT("road"));
				const FVector2D At = ToRoad(S, P.X, P.Z);
				const FTransform Plan(FRotator(P.Pitch, S.Yaw + P.Yaw, 0),
					S47Three::ToUE(FVector(Road.X + At.X, 0, Road.Z + At.Y)), FVector(P.W, P.D, 1));
				UStaticMeshComponent* Boundary = W->TownLevel ? W->TownLevel->Claim(BoundaryKey, &Plan,
					P.bRound ? Cyl : Cube, FS47TownLevel::EProp::Boundary) : nullptr;
				if (bAuditBoundary)
				{
					const FLinearColor RGB = S47Three::Hex(P.Colour);
					UE_LOG(LogS47TownSites, Display, TEXT("%s key=%s hex=%06x rgb=%.9f,%.9f,%.9f bound=%d"), Yard ? TEXT("S47_SCHOOL_FIXED") : TEXT("S47_CEMETERY"),
						*BoundaryKey.ToString(), uint32(P.Colour), RGB.R, RGB.G, RGB.B, Boundary != nullptr);
				}
				if (Boundary)
				{
					// The map owns the material instance. Leave any editor replacement intact.
					if (P.Cull > 0) Boundary->SetCachedMaxDrawDistance(P.Cull * 100.f);
					FBuiltPart B; B.Site = S.Id; B.Part = I; B.Comp = Boundary; Parts.Add(B);
					++BoundCount;
					continue;
				}
			}
			UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(W, *Name);
			C->SetMobility(EComponentMobility::Movable); C->SetupAttachment(W->GetRootComponent());
			// TRIPO-1115: the part's own model when it is here (a single-wide on its lot), its panel in the box's colour
			UStaticMesh* Shell = P.Shell.IsEmpty() ? nullptr : S47Tripo1115::Load(*P.Shell);
			C->SetStaticMesh(Shell ? Shell : P.bBulb && Ball ? Ball : P.bRound ? Cyl : Cube); C->SetCastShadow(!P.bBulb);
			if (Shell && !P.bFoot) S47Tripo1115::TintPanel(C, P.Colour, W); else if (!Shell) C->SetMaterial(0, P.bBulb ? BulbOff.Get() : Mat(P.Colour));
			// The view, the camera's sight and a use ray stop at a wall; the walker and the truck are held by the colliders below.
			C->SetCollisionEnabled(ECollisionEnabled::QueryOnly); C->SetCollisionResponseToAllChannels(ECR_Ignore);
			C->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block); C->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Block);
			if (P.Cull > 0) C->SetCachedMaxDrawDistance(P.Cull * 100.f);   // (CHURCH-CEMETERY: small lived detail only near)
			C->RegisterComponent();
			FBuiltPart B; B.Site = S.Id; B.Part = I; B.bByModel = (Model && !P.bKeep) || (!P.Group.IsEmpty() && DressedGroups.Contains(S.Id + TEXT(":") + P.Group)) || (P.bShellOnly && !Shell); B.bShell = Shell != nullptr; B.bBulb = P.bBulb; B.Comp = C; Parts.Add(B);
			if (Shell) ++Shells;
		}
		if (bSchool)
		{
			UE_LOG(LogS47TownSites, Display, TEXT("S47 school: %d/%d fixed yard parts bound"), BoundCount, BoundaryCount);
		}
		else if (BoundaryCount) UE_LOG(LogS47TownSites, Display, TEXT("S47 cemetery: %d/%d fixed perimeter parts bound"), BoundCount, BoundaryCount);
		if (Shells) UE_LOG(LogS47TownSites, Display, TEXT("S47: temp sites: %s: %d boxes stand as their Tripo model (TRIPO-1115)"), *S.Id, Shells);
		for (int32 I = 0; I < S.Words.Num(); ++I)
		{
			const FWords& Wd = S.Words[I];
			UTextRenderComponent* T = NewObject<UTextRenderComponent>(W, *FString::Printf(TEXT("S47TempSite_%s_Words%d"), *S.Id, I));
			T->SetMobility(EComponentMobility::Movable); T->SetupAttachment(W->GetRootComponent());
			T->SetText(FText::FromString(Wd.Text)); T->SetWorldSize(float(Wd.Size * 100.0));
			T->SetHorizontalAlignment(EHTA_Center); T->SetVerticalAlignment(EVRTA_TextCenter);
			// White on the dark board; near black on a grey wall.
			const bool bOnBoard = Wd.bLight || (S.Id == TEXT("trailers") && Wd.Size < .6);
			T->SetTextRenderColor(bOnBoard ? FColor(236, 232, 214) : FColor(32, 30, 28));
			T->SetCollisionEnabled(ECollisionEnabled::NoCollision); T->SetCastShadow(false);
			T->RegisterComponent();
			// (GRANGE-SITE-20261123: a model's own words, kept beside it, are unseen where its model will not load)
			FBuiltPart B; B.Site = S.Id; B.bWords = true; B.Words = I; B.bByModel = Model ? !Wd.bKeep : Wd.bKeep && !S.Model.IsEmpty(); B.Comp = T; Parts.Add(B);
		}
	}
	for (const FSite& S : Sites(Scene.Get())) Seat(S.Id, false);
	ShowAll(true);
	// Into the road's area, so that they come and go with it as the town does. A part with a use is what a look picks for it (N1110).
	UseNodes.Reset();
	for (const FBuiltPart& B : Parts)
	{
		UPrimitiveComponent* C = Cast<UPrimitiveComponent>(B.Comp.Get());
		if (!C) continue;
		const bool bBoundary = (B.Site == TEXT("cemetery") || B.Site == TEXT("school")) && B.Part >= 0 && C->GetOwner() != W;
		const FString PartName = bBoundary ? FString::Printf(TEXT("S47TempSite_%s_%d"), *B.Site, B.Part) : C->GetName();
		const int32 Node = W->AdoptNode(C, Root, B.bModel ? FString::Printf(TEXT("S47Site_%s_Model"), *B.Site) : PartName);
		const FSite* Owner = B.bWords || Node < 0 ? nullptr : Find(B.Site, Scene.Get());
		const FString Use = Owner && Owner->Parts.IsValidIndex(B.Part) ? Owner->Parts[B.Part].Use : FString();
		if (Use.IsEmpty()) continue;
		W->MarkUsable(Node, Use);
		if (!UseNodes.Contains(Use)) UseNodes.Add(Use, Node);
	}
	bBuilt = true;
	UE_LOG(LogS47TownSites, Display, TEXT("S47: temp sites built: %d sites, %d parts and boards, %d real models"), Sites(Scene.Get()).Num(), Parts.Num(), Models);
	return true;
}

void FS47TownSites::Seat(const FString& Site, bool bWithFloor)
{
	using namespace S47TownSites;
	const FSite* S = Find(Site, Scene.Get());
	if (!S) return;
	const FVector Road = S47Legs::ORIGINS(TEXT("road"));
	// Each box sits as deep as its lowest corner and reaches its height over its highest one: no gap under it on a slope.
	TArray<double> Bottom, Top;
	const auto SampleParts = [&]()
	{
		Bottom.Reset(); Top.Reset();
		for (const FPart& P : S->Parts)
		{
			double Lo = TNumericLimits<double>::Max(), Hi = -TNumericLimits<double>::Max();
			for (const FVector2D& K : { FVector2D(0, 0), FVector2D(-1, -1), FVector2D(1, -1), FVector2D(1, 1), FVector2D(-1, 1) })
			{
				const FVector2D Q = S47TownSitesLocal::PartPoint(P, K.X, K.Y), At = ToRoad(*S, Q.X, Q.Y);
				const double G = Ground(At.X, At.Y, bWithFloor);
				Lo = FMath::Min(Lo, G); Hi = FMath::Max(Hi, G);
			}
			Bottom.Add(Lo); Top.Add(Hi);
		}
	};
	SampleParts();
	int32 Wanted = 0, Worn = 0;   // TRAILERPARK-TEXTURES-20261122: parts with a material set, and those wearing it
	// (the model first: it gives the land its pad, and what stands on the yard is seated on that)
	for (int32 Pass = 0; Pass < 2; ++Pass)
	for (const FBuiltPart& B : Parts)
	{
		if (B.Site != Site || (Pass == 0) != B.bModel) continue;
		USceneComponent* C = B.Comp.Get();
		if (!C) continue;
		if (B.bModel)
		{
			// The real model stands on the highest ground under its footprint (its floor 0.6 m over the yard at the front door, the
			// foundation showing more where the land falls away), its pivot ModelLift under that.
			const UStaticMeshComponent* SMC = Cast<UStaticMeshComponent>(C);
			const FBox Bounds = SMC && SMC->GetStaticMesh() ? SMC->GetStaticMesh()->GetBoundingBox() : FBox(FVector(-100), FVector(100));
			const double Yaw = FMath::DegreesToRadians(S->ModelYaw);
			double Hi = -TNumericLimits<double>::Max();
			for (const FVector2D& K : { FVector2D(0, 0), FVector2D(Bounds.Min.X, Bounds.Min.Y), FVector2D(Bounds.Max.X, Bounds.Min.Y), FVector2D(Bounds.Max.X, Bounds.Max.Y), FVector2D(Bounds.Min.X, Bounds.Max.Y) })
			{
				// a corner of the mesh (Unreal centimetres, x east, y south) turned by the model's own yaw, in the site's metres
				const double LX = (K.X * FMath::Cos(Yaw) - K.Y * FMath::Sin(Yaw)) * .01, LZ = (K.X * FMath::Sin(Yaw) + K.Y * FMath::Cos(Yaw)) * .01;
				const FVector2D At = ToRoad(*S, S->ModelX + LX, S->ModelZ + LZ);
				// (the land as it is without any site's pad: S47GroundEdits changes SurfaceY under this very model)
				Hi = FMath::Max(Hi, Road.Y + S47RoadTerrain::NaturalY(At.X, At.Y));
			}
			const FVector2D At = ToRoad(*S, S->ModelX, S->ModelZ);
			// The streamed actor owns its transform. Keep authored height through both seating passes.
			// Plan coordinates still define the XY footprints of walls and stairs.
			const FVector Pivot = S47Three::ToUE(FVector(Road.X + At.X, Hi - S->ModelLift, Road.Z + At.Y));
			const FRotator Facing(0, S->Yaw + S->ModelYaw, 0);
			if (C->GetOwner() == Scene.Get()) C->SetWorldLocationAndRotation(Pivot, Facing);
			else Hi = S47Three::ToThree(C->GetComponentLocation()).Y + S->ModelLift;
			// SCHOOL-V2 stage 3: the walker's floors inside, over the ground floor (Hi - ModelLift + ModelFloorUp), laid down again at
			// each seating; the exits' steps run down to the land at their far end.
			const double FloorY = Hi - S->ModelLift + S->ModelFloorUp;
			ModelFloorY.Add(S->Id, FloorY);
			// CALICHE-GROUND: the pad, the yards beside it and the cuts go to the land itself (S47GroundEdits: SurfaceY follows them while
			// the relief is on). bLand: the installed ground mesh holds them too, so the land draws the pad and its banks, not boxes.
			bool bLand = false;
			if (S->PadX1 > S->PadX0 && S47TownSitesLocal::Square(S->Yaw))
			{
				TArray<S47GroundEdits::FPad> Pads; TArray<S47GroundEdits::FCut> Cuts;
				S47TownSitesLocal::MakeSiteGround(*S, Hi - Road.Y - S->ModelLift, Pads, Cuts);
				S47GroundEdits::Set(S->Id, Pads, Cuts);
				S47FreeformTerrain::SitesChanged(M->Web.Get());
				bLand = S47GroundEdits::Baked(S->Id);
				// The newly moved yard needs the updated pad and bank even on the first seat.
				if (S->Id == TEXT("school") && bLand && S->Z != Find(S->Id)->Z) SampleParts();
			}
			if (S->PadX1 > S->PadX0)
			{
				// the pad's top level with the yard (Hi), 2 m thick; a bank on each side where the land is more than a step lower
				for (FBuiltPart& PB : Parts)
				{
					UStaticMeshComponent* PC = PB.Site == Site && PB.PadSide > -2 ? Cast<UStaticMeshComponent>(PB.Comp.Get()) : nullptr;
					if (!PC) continue;
					const double CX = (S->PadX0 + S->PadX1) * .5, CZ = (S->PadZ0 + S->PadZ1) * .5, WX = S->PadX1 - S->PadX0, WZ = S->PadZ1 - S->PadZ0;
					if (PB.PadSide < 0)
					{
						// (2 m thick: 5 where it is a ring, so its inner sides stand as the ground's wall behind the model's wells and areaway)
						const bool bRing = S->PadTops.IsValidIndex(PB.PadPiece);
						const FSite::FWall Piece = bRing ? S->PadTops[PB.PadPiece] : FSite::FWall{ S->PadX0, S->PadX1, S->PadZ0, S->PadZ1 };
						const double Deep = bRing ? 5.0 : 2.0, PWX = Piece.MaxX - Piece.MinX, PWZ = Piece.MaxZ - Piece.MinZ;
						const FVector2D PAt = ToRoad(*S, (Piece.MinX + Piece.MaxX) * .5, (Piece.MinZ + Piece.MaxZ) * .5);
						// (bLand: the land lies on it; it stays 3 cm under as the ground's wall behind the wells and the areaway)
						PC->SetWorldLocationAndRotation(S47Three::ToUE(FVector(Road.X + PAt.X, Hi - Deep * .5 - (bLand ? .06 : 0), Road.Z + PAt.Y)), FRotator(0, S->Yaw, 0));
						PC->SetWorldScale3D(FVector(PWX, PWZ, Deep)); // component already rotated
						PC->SetHiddenInGame(false);
						continue;
					}
					// the bank: outward along the side, from the pad's edge down to the land PadBank out (the land sampled there)
					const double OutX = PB.PadSide == 0 ? 1 : PB.PadSide == 1 ? -1 : 0, OutZ = PB.PadSide == 2 ? 1 : PB.PadSide == 3 ? -1 : 0;
					const double EdgeX = OutX > 0 ? S->PadX1 : OutX < 0 ? S->PadX0 : CX, EdgeZ = OutZ > 0 ? S->PadZ1 : OutZ < 0 ? S->PadZ0 : CZ;
					const double L = S->PadBank;
					const FVector2D Far = ToRoad(*S, EdgeX + OutX * L, EdgeZ + OutZ * L);
					const double Drop = Hi - Ground(Far.X, Far.Y, bWithFloor);
					if (Drop < .25 || bLand) { PC->SetHiddenInGame(true); PC->SetCollisionEnabled(ECollisionEnabled::NoCollision); continue; }
					PC->SetCollisionEnabled(ECollisionEnabled::QueryOnly); PC->SetHiddenInGame(false);
					const FVector2D Mid = ToRoad(*S, EdgeX + OutX * L * .5, EdgeZ + OutZ * L * .5);
					const FVector2D OutDir = S47TownSitesLocal::Turn(OutX, OutZ, S->Yaw);
					const FVector Along = S47Three::DirToUE(FVector(OutDir.X * L, -Drop, OutDir.Y * L)).GetSafeNormal();
					FVector Up = FVector::CrossProduct(FVector::CrossProduct(Along, FVector::UpVector), Along).GetSafeNormal();
					if (Up.Z < 0) Up = -Up;
					const FRotator Rot = FRotationMatrix::MakeFromXZ(Along, Up).Rotator();
					const double Len = FMath::Sqrt(L * L + Drop * Drop) + .4, Wide = OutX != 0 ? WZ + 2 * L : WX + 2 * L;
					PC->SetWorldLocationAndRotation(S47Three::ToUE(FVector(Road.X + Mid.X, Hi - Drop * .5 - .35, Road.Z + Mid.Y)), Rot);
					PC->SetWorldScale3D(FVector(Len, Wide, .7));
				}
			}
			const FString Tag = TEXT("site:") + S->Id;
			AS47Props::RemoveFloors(Tag);
			for (int32 FI = S->Floors.Num() - 1; FI >= 0; --FI)
			{
				const FSite::FFloorPad& F = S->Floors[FI];
				const FBox2D FB = ModelRect(*S, { F.MinX, F.MaxX, F.MinZ, F.MaxZ });
				// Transform the low and high endpoints before sampling terrain. A quarter
                // turn exchanges X and Z, and a reversed slope exchanges elevations.
                const bool bLocalZ = F.Axis == TEXT("z");
                const FVector2D A = ToRoad(*S, F.MinX, F.MinZ);
                const FVector2D B1 = ToRoad(*S, bLocalZ ? F.MinX : F.MaxX, bLocalZ ? F.MaxZ : F.MinZ);
                const bool bZ = FMath::Abs(B1.Y - A.Y) > FMath::Abs(B1.X - A.X);
                const bool bFlip = bZ ? B1.Y < A.Y : B1.X < A.X;
                double Y0 = F.Y0, Y1 = F.Y1;
                if (F.bToLand && bLand) continue;
                if (bFlip) Swap(Y0, Y1);
                if (F.bToLand)
                {
                    if (FMath::IsNaN(Y0)) Y0 = Ground(bZ ? FB.GetCenter().X : FB.Min.X, bZ ? FB.Min.Y : FB.GetCenter().Y, bWithFloor) - FloorY;
                    if (FMath::IsNaN(Y1)) Y1 = Ground(bZ ? FB.GetCenter().X : FB.Max.X, bZ ? FB.Max.Y : FB.GetCenter().Y, bWithFloor) - FloorY;
                }
				AS47Props::AddFloor(Road.X + FB.Min.X, Road.X + FB.Max.X, Road.Z + FB.Min.Y, Road.Z + FB.Max.Y, FloorY + Y0, FloorY + Y1, bZ ? TEXT("z") : TEXT("x"), true, Tag);
			}
			WallLevels(*S);
		}
		else if (B.PadSide > -2) {} // the pad and its banks: placed with the model above
		else if (B.Dress >= 0)
		{
			const TArray<FSite::FDress>* Dress = S47TownSitesLocal::DressOf.Find(Site);
			UStaticMeshComponent* DC = Cast<UStaticMeshComponent>(C);
			if (!Dress || !Dress->IsValidIndex(B.Dress) || !DC || !DC->GetStaticMesh()) continue;
			const FSite::FDress& D = (*Dress)[B.Dress];
			// the bottom centre of its turned and scaled bounds on the land at its place (the packs' pivots are not in the middle)
			const FRotator Rot(0, S->Yaw + D.Yaw, 0);
			// (a stand-in box: the engine's metre cube stretched to the piece's size)
			const FVector Size = DC->GetStaticMesh()->GetPathName() == S47TownSitesLocal::CubePath ? FVector(D.BoxW, D.BoxD, D.BoxH) : FVector(D.Scale);
			const FBox Bd = DC->GetStaticMesh()->GetBoundingBox().TransformBy(FTransform(Rot, FVector::ZeroVector, Size));
			const FVector2D At = ToRoad(*S, D.X, D.Z);
			DC->SetWorldTransform(FTransform(Rot, S47Three::ToUE(FVector(Road.X + At.X, Ground(At.X, At.Y, bWithFloor), Road.Z + At.Y)) - FVector(Bd.GetCenter().X, Bd.GetCenter().Y, Bd.Min.Z), Size));
		}
		else if (!B.bWords)
		{
			const FPart& P = S->Parts[B.Part];
			const FVector2D At = ToRoad(*S, P.X, P.Z);
			// Standing parts go into the ground to the lowest corner; a raised one (the tank, the board) hangs over the highest.
			if (UDecalComponent* D = Cast<UDecalComponent>(C))
			{
				// thrown straight down on the land: the decal's y is the land's z, its z the land's x (S47Lived's lots); every other piece turned round
				D->DecalSize = FVector(80.f, float(P.D * 50), float(P.W * 50));
				D->SetWorldLocationAndRotation(S47Three::ToUE(FVector(Road.X + At.X, (Bottom[B.Part] + Top[B.Part]) * .5, Road.Z + At.Y)), FRotator(-90.f, 0.f, S->Yaw + P.Yaw + (B.Part % 2 ? 180.f : 0.f)));
				continue;
			}
			if (B.bShell)
			{
				// TRIPO-1115: the model's base on the lowest ground under the box (its skirting into the ground where the land rises),
				// unscaled, turned with the site and by its own yaw
				// TRAILERS-LIVED-20261122: a prop (bFoot) stands by the middle of its bounds' foot, tipped and lifted (a roof cooler counts from
				// its lot's lowest ground, as the box did); a house (no bFoot, no Lift, no Pitch) is placed exactly as before.
				const FRotator ShellRot(P.Pitch, S->Yaw + P.Yaw + P.ShellYaw, 0);
				FVector Foot = FVector::ZeroVector;
				if (P.bFoot)
					if (const UStaticMeshComponent* SMC = Cast<UStaticMeshComponent>(C)) if (SMC->GetStaticMesh())
					{
						const FBox Bd = SMC->GetStaticMesh()->GetBoundingBox();
						FBox Tipped(ForceInit);
						for (int32 K = 0; K < 8; ++K) Tipped += ShellRot.RotateVector(FVector(K & 1 ? Bd.Max.X : Bd.Min.X, K & 2 ? Bd.Max.Y : Bd.Min.Y, K & 4 ? Bd.Max.Z : Bd.Min.Z) * P.ShellScale);
						Foot = FVector(Tipped.GetCenter().X, Tipped.GetCenter().Y, Tipped.Min.Z);
					}
				const double ShellBase = (P.LiftFrom >= 0 ? Bottom[P.LiftFrom] : Bottom[B.Part]) + (P.Lift > 0 ? P.Lift : 0.);
				C->SetWorldLocationAndRotation(S47Three::ToUE(FVector(Road.X + At.X, ShellBase, Road.Z + At.Y)) - Foot, ShellRot);
				C->SetWorldScale3D(P.ShellScale);
				continue;
			}
			const double LiftBase = P.LiftFrom >= 0 ? Bottom[P.LiftFrom] : Top[B.Part];   // a roof item shares the shell's reference, so it follows the roof on a slope
			const double Y0 = P.Lift > 0 ? LiftBase + P.Lift : Bottom[B.Part] - .3;
			const double Y1 = (P.Lift > 0 ? LiftBase + P.Lift : Top[B.Part]) + P.H;
			if ((B.Site == TEXT("cemetery") || B.Site == TEXT("school")) && C->GetOwner() != Scene.Get())
			{
				// Optional terrain fit on both seat passes. Remove the tag to author vertical placement.
				if (C->GetOwner()->ActorHasTag(TEXT("S47SiteAutoSeat")))
				{
					FVector Pos = C->GetComponentLocation(), Size = C->GetComponentScale();
					Pos.Z = S47Three::ToUE(FVector(Road.X + At.X, (Y0 + Y1) * .5, Road.Z + At.Y)).Z;
					Size.Z = Y1 - Y0;
					C->SetWorldLocation(Pos);
					C->SetWorldScale3D(Size);
				}
				continue;
			}
			C->SetWorldLocationAndRotation(S47Three::ToUE(FVector(Road.X + At.X, (Y0 + Y1) * .5, Road.Z + At.Y)), FRotator(P.Pitch, S->Yaw + P.Yaw, 0));
			C->SetWorldScale3D(FVector(P.W, P.D, Y1 - Y0));
			// TRAILERPARK-TEXTURES-20261122: its material set, tiled to the size it now stands at (into the ground and up a slope included)
			if (P.Tex != ETrailerTex::None && bTrailerTex)
			{
				++Wanted;
				if (UStaticMeshComponent* SC = Cast<UStaticMeshComponent>(C)) Worn += Wear(SC, P, FVector(P.W, P.D, Y1 - Y0)) ? 1 : 0;
			}
		}
		else
		{
			const FWords& Wd = S->Words[B.Words];
			const FVector2D At = ToRoad(*S, Wd.X, Wd.Z);
			// The ground under the words' own wall: the highest of the part they are on, so a sign on a slope still reads at its height.
			double G = Ground(At.X, At.Y, bWithFloor);
			for (int32 I = 0; I < S->Parts.Num(); ++I)
			{
				const FPart& P = S->Parts[I];
				const FVector2D InPart = S47TownSitesLocal::Turn(Wd.X - P.X, Wd.Z - P.Z, -P.Yaw);   // in the part's own turned frame
				if (FMath::Abs(InPart.X) <= P.W * .5 + .2 && FMath::Abs(InPart.Y) <= P.D * .5 + .2 && P.Lift <= 0 && !P.bGround) { G = Top[I]; break; }
			}
			// GRANGE-SITE-20261123: a standing model's own words within its footprint (the hall's painted gable board, its notice case) hang over
			// its ground floor, as the model's own parts do
			if (Wd.bKeep && !S->Model.IsEmpty() && Wd.X >= S->ModelFoot.MinX && Wd.X <= S->ModelFoot.MaxX && Wd.Z >= S->ModelFoot.MinZ && Wd.Z <= S->ModelFoot.MaxZ)
				if (const double* MF = ModelFloorY.Find(S->Id)) G = *MF;
			// TextRender faces its own +X: the compass bearing it faces, as Unreal yaw (east 0, south 90), turned with the site.
			C->SetWorldLocationAndRotation(S47Three::ToUE(FVector(Road.X + At.X, G + Wd.Up, Road.Z + At.Y)), FRotator(0, Wd.Facing - 90 + S->Yaw, 0));
		}
	}
	if (Wanted) UE_LOG(LogS47TownSites, Display, TEXT("S47: temp sites: %s: %d of %d parts in Codex's material sets (TRAILERPARK-TEXTURES, %d tilings)%s"), *Site, Worn, Wanted, TexTiled.Num(),
		Worn < Wanted ? TEXT("; the rest keep their colours (their sets are not in this build: Tools/trailerpark_textures)") : TEXT(""));
	const bool bSchoolAudit = Site == TEXT("school") && FParse::Param(FCommandLine::Get(), TEXT("S47SchoolFixedAudit"));
	if (bWithFloor && (bSchoolAudit || (Site == TEXT("cemetery") && FParse::Param(FCommandLine::Get(), TEXT("S47CemeteryAudit")))))
	{
		auto* MPC = LoadObject<UMaterialParameterCollection>(nullptr, TEXT("/Game/Web/Base/MPC_Web.MPC_Web"));
		auto* Instance = MPC && Scene.IsValid() ? Scene->GetWorld()->GetParameterCollectionInstance(MPC) : nullptr;
		float Native = 0;
		if (!Instance || !Instance->GetScalarParameterValue(TEXT("NativeLighting"), Native) || Native != 1.f)
		{
			UE_LOG(LogS47TownSites, Error, TEXT("S47: %s missing native lighting on MPC_Web"), *Site);
		}
		else
		{
			UE_LOG(LogS47TownSites, Display, TEXT("S47: %s MPC_Web NativeLighting=1"), *Site);
		}
		for (const FBuiltPart& B : Parts)
		{
			if (B.Site != Site || !S->Parts.IsValidIndex(B.Part)) continue;
			const FString& Group = S->Parts[B.Part].Group;
			if (bSchoolAudit ? !S47TownSitesLocal::SchoolYardGroup(S->Parts[B.Part], B.Part)
				: (Group != TEXT("cemetery_wall") && Group != TEXT("cemetery_gate") && Group != TEXT("cemetery_fence"))) continue;
			const auto* Mesh = Cast<UStaticMeshComponent>(B.Comp.Get());
			if (!Mesh || !Mesh->IsRegistered()) continue;
			const bool bBlocks = Mesh->GetCollisionEnabled() == ECollisionEnabled::QueryOnly
				&& Mesh->GetCollisionResponseToChannel(ECC_Visibility) == ECR_Block
				&& Mesh->GetCollisionResponseToChannel(ECC_GameTraceChannel1) == ECR_Block;
			const FVector At = Mesh->GetComponentLocation();
			if (bSchoolAudit)
			{
				UE_LOG(LogS47TownSites, Display, TEXT("S47_SCHOOL_SEAT seat=%d z=%.6f height=%.6f query=%d x=%.6f y=%.6f"),
					B.Part, At.Z, Mesh->GetComponentScale().Z, bBlocks, At.X, At.Y);
			}
			else
			{
				UE_LOG(LogS47TownSites, Display, TEXT("S47_PERIMETER seat=%d z=%.6f height=%.6f query=%d"),
					B.Part, At.Z, Mesh->GetComponentScale().Z, bBlocks);
			}
		}
	}
	// CHURCH-CEMETERY-20261113: the gate's leaves and the lamp's head on the same ground as the site's parts (S47CemeteryV2; nothing with V2 off)
	if (Site == TEXT("cemetery")) S47CemeteryV2::Seat([this, bWithFloor](double RoadX, double RoadZ) { return Ground(RoadX, RoadZ, bWithFloor); });
	if (bWithFloor) SeatedSites.Add(Site);
}

// TRAILERPARK-TEXTURES-20261122: a set's instance, looked up once (a missing one is never asked for again).
UMaterialInterface* FS47TownSites::TrailerSet(S47TownSites::ETrailerTex Kind)
{
	const int32 K = int32(Kind);
	if (K <= 0 || K >= int32(UE_ARRAY_COUNT(TexSet)) || (TexMissing & (1u << K))) return nullptr;
	if (UMaterialInterface* Had = TexSet[K].Get()) return Had;
	const FString Path = S47TownSites::TrailerTexPath(Kind);
	UMaterialInterface* Set = Path.IsEmpty() ? nullptr : LoadObject<UMaterialInterface>(nullptr, *Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (!Set) { TexMissing |= 1u << K; return nullptr; }
	TexSet[K] = Set;
	return Set;
}

// A part's set over its flat colour, tiled to Size (metres, as Seat scales it): the set's own instance where that is one tile each way,
// else the dynamic instance of that set and tiling (to a sixteenth of a tile), made the first time a part of that size is seated and
// shared by every part of it. The web's lit master scales each map's UVs by its own rows (MapU/MapV, NormalU/V, RoughU/V, AOU/V).
bool FS47TownSites::Wear(UStaticMeshComponent* C, const S47TownSites::FPart& P, const FVector& Size)
{
	UMaterialInterface* Set = TrailerSet(P.Tex);
	AS47Web* W = M ? M->Web.Get() : nullptr;
	if (!Set || !C || !W) return false;
	const FVector2D Tiles = S47TownSites::TrailerTexTiles(P, Size);
	const int32 QU = FMath::Clamp(FMath::RoundToInt(Tiles.X * 16.), 1, 0xffff), QV = FMath::Clamp(FMath::RoundToInt(Tiles.Y * 16.), 1, 0xffff);
	UMaterialInterface* Use = Set;
	if (QU != 16 || QV != 16)
	{
		TWeakObjectPtr<UMaterialInterface>& Had = TexTiled.FindOrAdd((uint64(uint8(P.Tex)) << 32) | (uint64(QU) << 16) | uint64(QV));
		if (!Had.IsValid() || Had->GetOuter() != W)
		{
			UMaterialInstanceDynamic* D = UMaterialInstanceDynamic::Create(Set, W);
			if (!D) return false;
			static const FName Rows[][2] = { { TEXT("MapU"), TEXT("MapV") }, { TEXT("NormalU"), TEXT("NormalV") }, { TEXT("RoughU"), TEXT("RoughV") }, { TEXT("AOU"), TEXT("AOV") } };
			const FLinearColor U(float(QU) / 16.f, 0.f, 0.f, 0.f), V(0.f, float(QV) / 16.f, 0.f, 0.f);
			for (const auto& Row : Rows) { D->SetVectorParameterValue(Row[0], U); D->SetVectorParameterValue(Row[1], V); }
			Had = D;
		}
		Use = Had.Get();
	}
	if (C->GetMaterial(0) != Use) C->SetMaterial(0, Use);
	return true;
}

void FS47TownSites::WallLevels(const S47TownSites::FSite& S)
{
	// The walls' floors as world heights, from where the model's ground floor stands now (set again at each seating).
	const double* FY = ModelFloorY.Find(S.Id);
	if (!M || !M->Web || !FY) return;
	const FString Head = FString::Printf(TEXT("temp:%s:wall:"), *S.Id);
	for (FS47Rect& R : M->Web->CollidersMutable(TEXT("road")))
	{
		if (!R.Id.StartsWith(Head)) continue;
		const int32 I = FCString::Atoi(*R.Id.Mid(Head.Len()));
		if (!S.Walls.IsValidIndex(I)) continue;
		R.MinY = S.Walls[I].Lo < -1e8 ? -1e9 : *FY + S.Walls[I].Lo;
		R.MaxY = S.Walls[I].Hi > 1e8 ? 1e9 : *FY + S.Walls[I].Hi;
	}
}

double FS47TownSites::GrangeFloorForAudit(bool bRequireVisible) const
{
	const double Missing = std::numeric_limits<double>::quiet_NaN();
	const FString Id = TEXT("grange");
	if (!bBuilt || !M || !Scene.IsValid() || Scene.Get() != M->Web.Get() || !S47TownSites::ModelsUp().Contains(Id)) return Missing;
	const auto* G = S47TownSites::Find(Id, Scene.Get());
	const double* Height = ModelFloorY.Find(Id);
	if (!G || G->Model.IsEmpty() || !Height) return Missing;
	const FVector O = S47Legs::ORIGINS(TEXT("road"));
	const FVector2D H = S47TownSites::ToRoad(*G, 1., 0.); // plan (1000,390)
	const double Floor = AS47Props::FloorAt(O.X + H.X, O.Z + H.Y, 1e9);
	if (!FMath::IsFinite(Floor) || !FMath::IsNearlyEqual(Floor, *Height, .01)) return Missing;
	const FVector2D At = S47TownSites::ToRoad(*G, G->ModelX, G->ModelZ);
	const FVector Expected = S47Three::ToUE(FVector(O.X + At.X, Floor - G->ModelFloorUp, O.Z + At.Y));
	for (const FBuiltPart& Part : Parts) if (Part.bModel && Part.Site == Id)
	{
		auto* C = Cast<UStaticMeshComponent>(Part.Comp.Get());
		if (!C || !C->IsRegistered() || !IsValid(C->GetOwner()) || C->GetWorld() != Scene->GetWorld()
			|| !C->GetStaticMesh() || C->GetStaticMesh()->GetPathName() != G->Model
			|| !C->GetComponentLocation().Equals(Expected, 1.)
			|| !C->GetComponentQuat().Equals(FRotator(0, G->Yaw + G->ModelYaw, 0).Quaternion(), 1.e-5)
			|| (bRequireVisible && (!C->IsVisible() || C->bHiddenInGame || C->GetOwner()->IsHidden()))) return Missing;
#if WITH_EDITOR && WITH_EDITORONLY_DATA
		// Opt-in only for the shifted, half-turned ED23 fixture. M4 calls this once for each of its 16 views.
		if (bRequireVisible && FParse::Param(FCommandLine::Get(), TEXT("S47GrangeTrace")))
		{
			auto* Web = Scene.Get();
			auto* Road = Cast<UStaticMeshComponent>(Web->BakedTerrainGroundForArea(TEXT("road")));
			const UStaticMesh* Mesh = IsValid(Road) ? Road->GetStaticMesh().Get() : nullptr;
			const bool bReady = Web->AreaName() == TEXT("diner") && Web->HasBakedTerrainRoads()
				&& Web->IsDetachedBakedTerrainNode(1242) && S47GroundEdits::Baked(Id)
				&& C->GetOwner()->ActorHasTag(TEXT("S47TownPart.grange.Model"))
				&& IsValid(Mesh) && Mesh->GetPathName() == S47FreeformTerrain::RoadMeshPath()
				&& IsValid(Mesh->ComplexCollisionMesh.Get())
				&& Mesh->ComplexCollisionMesh->GetPathName() == TEXT("/Game/FreeformTerrain/SM_FF_Ground_Road_Col.SM_FF_Ground_Road_Col")
				&& Road->IsRegistered() && Road->IsVisible() && !Road->bHiddenInGame
				&& IsValid(Road->GetOwner()) && !Road->GetOwner()->IsHidden() && Road->GetOwner()->ActorHasTag(TEXT("S47Scope.RoadOnly"));
			// Plan (1000,390). The floor is 105 cm above the foot, the pad is 28 cm above it.
			// The old and new pads agree in the middle. The north bank differs by 9.07 cm.
			const FVector Deck = S47Three::ToUE(FVector(O.X + H.X, Floor, O.Z + H.Y));
			const auto Trace = [Web](UPrimitiveComponent* Want, const FVector& Target, FHitResult& Hit)
			{
				const FVector Dz(0, 0, 18);
				return Web->GetWorld()->LineTraceSingleByChannel(Hit, Target + Dz, Target - Dz,
					ECC_Visibility, FCollisionQueryParams(SCENE_QUERY_STAT(S47GrangeTrace), true))
					&& !Hit.bStartPenetrating && Hit.GetComponent() == Want && Hit.ImpactNormal.Z > 0.
					&& FVector::Dist(Target, Hit.ImpactPoint) <= 1.;
			};
			FHitResult DeckHit, PadHit, BankHit;
			const bool bOk = bReady && Deck.Equals(FVector(796147., 227605., 1332.288), .1)
				&& Trace(C, Deck, DeckHit) && Trace(Road, Deck - FVector(0, 0, 77), PadHit)
				&& Trace(Road, FVector(796105., 226293., 1214.520), BankHit);
			UE_LOG(LogS47TownSites, Display, TEXT("S47 GrangeLive component=%s material0=%s visible=%d"),
				*C->GetPathName(), *GetPathNameSafe(C->GetMaterial(0)), int32(C->IsVisible() && !C->bHiddenInGame && !C->GetOwner()->IsHidden()));
			UE_LOG(LogS47TownSites, Display, TEXT("S47 GrangeTrace ok=%d ready=%d deck=%s floor=%s soil=%s bank=%s"),
				int32(bOk), int32(bReady), *Deck.ToString(), *DeckHit.ImpactPoint.ToString(),
				*PadHit.ImpactPoint.ToString(), *BankHit.ImpactPoint.ToString());
			if (!bOk) return Missing;
		}
#endif
		return Floor;
	}
	return Missing;
}

int32 FS47TownSites::ColliderCount() const
{
	if (!M || !M->Web) return 0;
	int32 N = 0;
	for (const FS47Rect& R : M->Web->CollidersMutable(TEXT("road"))) N += R.Id.StartsWith(TEXT("temp:")) && R.bEnabled ? 1 : 0;
	return N;
}

bool FS47TownSites::Seated(const FString& Id) const { return SeatedSites.Contains(Id); }
// PHOTO-LOOP-20261122 (S47PhotoLoop.h): the water tower's drawn parts, shown, for the photograph's frame test (FS47FreeformDirector::TagPhoto).
bool FS47TownSites::TowerPhotoBody(FBox& OutBox, TArray<const UPrimitiveComponent*>& OutParts) const
{
	OutBox = FBox(ForceInit); OutParts.Reset();
	if (!bBuilt) return false;
	const TArray<S47TownSites::FSite>& All = S47TownSites::Sites();
	for (const FBuiltPart& B : Parts)
	{
		if (B.bWords || B.Part < 0 || B.Site != TEXT("trailers")) continue;
		const S47TownSites::FSite* Site = All.FindByPredicate([&B](const S47TownSites::FSite& X) { return X.Id == B.Site; });
		if (!Site || !Site->Parts.IsValidIndex(B.Part) || !Site->Parts[B.Part].bTower) continue;
		const UPrimitiveComponent* C = Cast<UPrimitiveComponent>(B.Comp.Get());
		if (!IsValid(C) || !C->IsRegistered() || !C->IsVisible()) continue;
		OutBox += C->Bounds.GetBox(); OutParts.Add(C);
	}
	return OutParts.Num() > 0;
}

void FS47TownSites::CollectActiveWorldBoxes(const S47TownSites::FSite& S, TFunctionRef<void(const FBox2D&, const FString&)> Emit) const
{
	using namespace S47TownSites;
	const FVector Road = S47Legs::ORIGINS(TEXT("road"));
	const bool bModel = ModelsUp().Contains(S.Id);
	if (const TArray<FSite::FDress>* Dress = S47TownSitesLocal::DressOf.Find(S.Id))
	{
		for (const FBuiltPart& B : Parts)
		{
			// a bought piece's walk/drive block from its bounds (Unreal x is the world's x, Unreal y its z), 5 cm in
			UPrimitiveComponent* DC = B.Site == S.Id && Dress->IsValidIndex(B.Dress) && (*Dress)[B.Dress].bCollide ? Cast<UPrimitiveComponent>(B.Comp.Get()) : nullptr;
			FBox2D Box;
			if (S47TownSitesLocal::DressBox(DC, Box))
				Emit(Box, FString::Printf(TEXT("temp:%s:dress:%s"), *S.Id, *(*Dress)[B.Dress].Id));
		}
	}
	for (int32 I = 0; I < S.Parts.Num(); ++I)
	{
		const FPart& P = S.Parts[I];
		if (!S47TownSitesLocal::PartActiveInCollision(S, P, bModel, DressedGroups)) continue;
		const UStaticMeshComponent* BuiltShell = nullptr;
		for (const FBuiltPart& BP : Parts)
			if (BP.Site == S.Id && BP.Part == I && BP.bShell && !BP.bByModel) { BuiltShell = Cast<UStaticMeshComponent>(BP.Comp.Get()); break; }
		TArray<FBox2D> RockStrips;
		int32 K = 0;
		if (BuiltShell && P.bFoot && S47TownSitesLocal::ShellRockStrips(BuiltShell, RockStrips))
		{
			for (const FBox2D& B : RockStrips) Emit(B, FString::Printf(TEXT("temp:%s:%d:%d"), *S.Id, I, K++));
			continue;
		}
		for (const FBox2D& B : Footprint(S, P))
		{
			const FBox2D WorldBox(FVector2D(Road.X + B.Min.X, Road.Z + B.Min.Y), FVector2D(Road.X + B.Max.X, Road.Z + B.Max.Y));
			Emit(WorldBox, FString::Printf(TEXT("temp:%s:%d:%d"), *S.Id, I, K++));
		}
	}
}

void FS47TownSites::ExpectedCollisionBoxes(TArray<FBox2D>& OutWalk, TArray<FBox2D>& OutDrive) const
{
	using namespace S47TownSites;
	OutWalk.Reset();
	OutDrive.Reset();
	if (!bBuilt) return;
	const FVector Road = S47Legs::ORIGINS(TEXT("road"));
	const bool bTruckFoot = S47TownSitesLocal::CVarTruckFoot.GetValueOnAnyThread() != 0;
	for (const FSite& S : Sites(Scene.Get()))
	{
		CollectActiveWorldBoxes(S, [&OutWalk, &OutDrive](const FBox2D& WorldBox, const FString&)
		{
			OutWalk.Add(WorldBox);
			OutDrive.Add(WorldBox);
		});
		if (!ModelsUp().Contains(S.Id)) continue;
		for (const FSite::FWall& Wl : S.Walls)
		{
			const FBox2D B = ModelRect(S, Wl);
			OutWalk.Add(FBox2D(FVector2D(Road.X + B.Min.X, Road.Z + B.Min.Y), FVector2D(Road.X + B.Max.X, Road.Z + B.Max.Y)));
		}
		TArray<FBox2D> ModelDrive;
		S47TownSitesLocal::AppendModelDriveRects(S, bTruckFoot, ModelDrive);
		for (const FBox2D& B : ModelDrive)
			OutDrive.Add(FBox2D(FVector2D(Road.X + B.Min.X, Road.Z + B.Min.Y), FVector2D(Road.X + B.Max.X, Road.Z + B.Max.Y)));
	}
}

void FS47TownSites::SetColliders(bool bOn)
{
	using namespace S47TownSites;
	if (!M || !M->Web) return;
	TArray<FS47Rect>& Walk = M->Web->CollidersMutable(TEXT("road"));
	const FVector Road = S47Legs::ORIGINS(TEXT("road"));
	bool bHave = false;
	for (FS47Rect& R : Walk) if (R.Id.StartsWith(TEXT("temp:"))) { R.bEnabled = bOn; bHave = true; }
	if (bHave || !bOn) return;
	// The walker's list (the diner's area walks the road's): world terms, the road's land at x + 8000.
	for (const FSite& S : Sites(Scene.Get()))
	{
		const bool bModel = ModelsUp().Contains(S.Id);
		if (bModel)
		{
			// SCHOOL-V2 stage 3: the model's walls, the doors as gaps, in the stand-in boxes' place
			int32 KW = 0;
			for (const FSite::FWall& Wl : S.Walls)
			{
				const FBox2D B = ModelRect(S, Wl);
				FS47Rect R; R.MinX = Road.X + B.Min.X; R.MaxX = Road.X + B.Max.X; R.MinZ = Road.Z + B.Min.Y; R.MaxZ = Road.Z + B.Max.Y;
				R.Id = FString::Printf(TEXT("temp:%s:wall:%d"), *S.Id, KW++); R.bEnabled = true;
				Walk.Add(R);
			}
			WallLevels(S);
			if (S.Id == TEXT("school"))
			{
				// Evidence for the log: the walker's own lists at the school's key spots (the ground floor stands FloorUp over the yard at E1).
				const auto Free = [&Walk, &Road](const FVector2D& P) { for (const FS47Rect& R : Walk) if (R.bEnabled && Road.X + P.X >= R.MinX && Road.X + P.X <= R.MaxX && Road.Z + P.Y >= R.MinZ && Road.Z + P.Y <= R.MaxZ) return false; return true; };
				const double* FY = ModelFloorY.Find(S.Id);
				const auto Spot = [&](const TCHAR* Name, double Py, double Px, double RefOver)
				{
					const FVector2D At = ToRoad(S, S.ModelX + (Py - 1200) * .01, S.ModelZ + (Px - 1400) * .01);
					const double X = Road.X + At.X, Z = Road.Z + At.Y;
					const double F = FY ? AS47Props::FloorAt(X, Z, *FY + RefOver) : TNumericLimits<double>::Max();
					return FString::Printf(TEXT("%s %s floor %+.2f"), Name, Free(At) ? TEXT("free") : TEXT("WALLED"), FY ? F - *FY : 99.0);
				};
				UE_LOG(LogS47TownSites, Display, TEXT("S47: temp sites: school inside: %s; %s; %s; %s; %s; %s; %s; wall test %s"),
					*Spot(TEXT("E1"), 0, 1400, 0), *Spot(TEXT("corridor"), 900, 1400, 0), *Spot(TEXT("K3"), 1100, 1200, 0), *Spot(TEXT("class1"), 1200, 600, 0),
					*Spot(TEXT("S1 mid-flight"), 2080, 1275, 0), *Spot(TEXT("S1 landing"), 2300, 1400, -1.7), *Spot(TEXT("basement corridor"), 1500, 1400, -3.4),
					Free(ToRoad(S, S.ModelX + (900 - 1200) * .01, S.ModelZ + (1200 - 1400) * .01)) ? TEXT("FAILED (the corridor wall is not there)") : TEXT("ok"));
			}
			if (S.Id == TEXT("grange"))
			{
				// GRANGE-SITE-20261123: the same evidence at the Grange hall's ways in and through (plan cm, S47GrangePlan.h): each spot free for feet
				// at its floor (the walls of that level only) and the walker's floor there, over the hall floor; and its north wall where it is.
				const double* FY = ModelFloorY.Find(S.Id);
				const auto Spot = [&](const TCHAR* Name, double Px, double Py, double Feet)
				{
					const FVector2D At = ToRoad(S, S47GrangePlan::SiteXZ(Px, Py).X, S47GrangePlan::SiteXZ(Px, Py).Y);
					const double X = Road.X + At.X, Z = Road.Z + At.Y, Y = FY ? *FY + Feet : 0;
					bool bFree = true;
					for (const FS47Rect& R : Walk) if (R.bEnabled && X >= R.MinX && X <= R.MaxX && Z >= R.MinZ && Z <= R.MaxZ && Y >= R.MinY && Y <= R.MaxY) bFree = false;
					const double F = FY ? AS47Props::FloorAt(X, Z, Y) : TNumericLimits<double>::Max();
					return FString::Printf(TEXT("%s %s floor %+.2f"), Name, bFree ? TEXT("free") : TEXT("WALLED"), FY ? F - *FY : 99.0);
				};
				UE_LOG(LogS47TownSites, Display, TEXT("S47: temp sites: grange inside: %s; %s; %s; %s; %s; %s; %s; %s; %s; %s; north wall %s"),
					*Spot(TEXT("E1"), 2100, 390, 0), *Spot(TEXT("K1"), 1860, 390, 0), *Spot(TEXT("hall"), 1000, 390, 0), *Spot(TEXT("S1 mid"), 470, 180, .45),
					*Spot(TEXT("stage"), 200, 390, .9), *Spot(TEXT("D5"), 90, 0, .9), *Spot(TEXT("kitchen"), 450, -180, 0), *Spot(TEXT("E2"), 420, -360, 0),
					*Spot(TEXT("E3"), 0, 390, .9), *Spot(TEXT("E4"), 1350, 780, 0),
					Spot(TEXT("x"), 880, 770, 0).Contains(TEXT("WALLED")) ? TEXT("ok") : TEXT("FAILED (not there)"));
			}
		}
		CollectActiveWorldBoxes(S, [&Walk](const FBox2D& WorldBox, const FString& Id)
		{
			FS47Rect R; R.MinX = WorldBox.Min.X; R.MaxX = WorldBox.Max.X; R.MinZ = WorldBox.Min.Y; R.MaxZ = WorldBox.Max.Y;
			R.Id = Id; R.bEnabled = true;
			Walk.Add(R);
		});
	}
}

void FS47TownSites::SetDrive(bool bOn)
{
	using namespace S47TownSites;
	if (!M || !M->World) return;
	IS47DriveArea* Area = M->World->LegArea(TEXT("road"));
	if (!Area) return;
	const FVector Road = S47Legs::ORIGINS(TEXT("road"));
	if (Obstacles.IsEmpty())
	{
		const bool bTruckFoot = S47TownSitesLocal::CVarTruckFoot.GetValueOnAnyThread() != 0;
		for (const FSite& S : Sites(Scene.Get()))
		{
			CollectActiveWorldBoxes(S, [this](const FBox2D& WorldBox, const FString&)
			{
				Obstacles.Add(FS47Obstacle::Box(WorldBox.Min.X, WorldBox.Max.X, WorldBox.Min.Y, WorldBox.Max.Y));
			});
			if (!ModelsUp().Contains(S.Id)) continue;
			TArray<FBox2D> ModelDrive;
			S47TownSitesLocal::AppendModelDriveRects(S, bTruckFoot, ModelDrive);
			for (const FBox2D& B : ModelDrive)
				Obstacles.Add(FS47Obstacle::Box(Road.X + B.Min.X, Road.X + B.Max.X, Road.Z + B.Min.Y, Road.Z + B.Max.Y));
		}
	}
	// Others keep places in the list by index (the farm's controlled spans): never removed, only sent far off and brought back.
	constexpr double Away = 1000000;
	for (const FS47Obstacle& Mine : Obstacles)
	{
		FS47Obstacle* Found = Area->Obstacles.FindByPredicate([&Mine](const FS47Obstacle& O)
		{
			return !O.bCircle && FMath::IsNearlyEqual(O.MinZ, Mine.MinZ, 1e-6) && FMath::IsNearlyEqual(O.MaxZ, Mine.MaxZ, 1e-6) &&
				(FMath::IsNearlyEqual(O.MinX, Mine.MinX, 1e-6) || FMath::IsNearlyEqual(O.MinX, Mine.MinX + Away, 1e-6));
		});
		if (Found) { Found->MinX = Mine.MinX + (bOn ? 0 : Away); Found->MaxX = Mine.MaxX + (bOn ? 0 : Away); }
		else if (bOn) Area->Obstacles.Add(Mine);
	}
	bDriveAdded = bOn;
}

void FS47TownSites::HidePlants(bool bHide)
{
	if (!bHide)
	{
		S47TownPlantMask::Restore(Scene.Get());
		TSet<UInstancedStaticMeshComponent*> Touched;
		for (const FHidden& H : Hidden) if (UInstancedStaticMeshComponent* C = H.Comp.Get()) { C->UpdateInstanceTransform(H.Index, H.Was, true, false, true); Touched.Add(C); }
		for (UInstancedStaticMeshComponent* C : Touched) { C->MarkRenderStateDirty(); if (auto* H = Cast<UHierarchicalInstancedStaticMeshComponent>(C)) H->BuildTreeIfOutdated(false, true); }
		Hidden.Reset();
		return;
	}
	if (!Hidden.IsEmpty() || !M || !M->Web) return;
	// Caliche's desert plants and the route's (S47CalicheNature, S47RouteNature) where a box stands, a metre round it: a juniper
	// would otherwise stand up through a trailer's roof. Shrunk to nothing, never removed, so that every count they keep is as it was.
	TArray<FBox2D> Under;
	for (const FBox2D& B : S47TownSites::SolidFootprints(Scene.Get())) Under.Add(B.ExpandBy(1.0));
	for (const FBox2D& B : S47GroundEdits::ClearBoxes()) Under.Add(B.ExpandBy(.5)); // CALICHE-GROUND: pads, banks and cuts
	// (N1110: and the Breather's landing and surround, inside its fence.)
	for (const S47TownSites::FSite& S : S47TownSites::Sites(Scene.Get())) if (S.bLandmark)
	{
		for (const S47TownSites::FPart& P : S.Parts) if (!P.bSolid && P.Lift <= 0) for (const FBox2D& B : S47TownSites::Footprint(S, P)) Under.Add(B.ExpandBy(.5));
		for (const S47TownSites::FSite::FWall& Y : S.Yards) Under.Add(S47TownSites::ModelRect(S, Y).ExpandBy(.5)); // CHURCH: no shrub among the graves
	}
	const FVector Road = S47Legs::ORIGINS(TEXT("road"));
	TArray<UInstancedStaticMeshComponent*> All;
	const auto UnderSite = [&Under, &Road](const FVector& L)
	{
		const FVector2D At(L.X / 100.0 - Road.X, L.Y / 100.0 - Road.Z);
		// SetBare includes late town roads, lots, terraces and stairs only with the town map on.
		return Under.ContainsByPredicate([&At](const FBox2D& B) { return B.IsInside(At); })
			|| (S47TownMap::Enabled() && S47GroundEdits::Clears(At.X, At.Y, .5));
	};
	S47TownPlantMask::Apply(M->Web.Get(), UnderSite);
	M->Web->GetComponents<UInstancedStaticMeshComponent>(All);
	int32 Kinds = 0, Seen = 0;
	FVector2D First(0, 0);
	for (UInstancedStaticMeshComponent* C : All)
	{
		const FString Name = C ? C->GetName() : FString();
		if (!C || !(Name.StartsWith(TEXT("Nature_")) || Name.StartsWith(TEXT("RouteNature_")))) continue;
		++Kinds; Seen += C->GetInstanceCount();
		if (Kinds == 1 && C->GetInstanceCount() > 0) { FTransform T0; C->GetInstanceTransform(0, T0, true); First = FVector2D(T0.GetLocation().X / 100.0 - Road.X, T0.GetLocation().Y / 100.0 - Road.Z); }
		bool bAny = false;
		for (int32 I = 0; I < C->GetInstanceCount(); ++I)
		{
			FTransform T;
			if (!C->GetInstanceTransform(I, T, true)) continue;
			if (!UnderSite(T.GetLocation())) continue;
			FHidden H; H.Comp = C; H.Index = I; H.Was = T; Hidden.Add(H);
			FTransform Gone = T; Gone.SetScale3D(FVector(.0001));
			C->UpdateInstanceTransform(I, Gone, true, false, true);
			bAny = true;
		}
		if (bAny) { C->MarkRenderStateDirty(); if (auto* H = Cast<UHierarchicalInstancedStaticMeshComponent>(C)) H->BuildTreeIfOutdated(false, true); }
	}
	UE_LOG(LogS47TownSites, Display, TEXT("S47: temp sites: %d plants under the boxes hidden (%d plant kinds, %d plants looked at, %d components; the first at road %.0f %.0f)"), Hidden.Num(), Kinds, Seen, All.Num(), First.X, First.Y);
}

void FS47TownSites::ShowAll(bool bShow)
{
	for (const FBuiltPart& B : Parts)
		if (UPrimitiveComponent* C = Cast<UPrimitiveComponent>(B.Comp.Get()))
		{
			// A stand-in the site's real model replaces stays unseen (and does not stop a ray) for good.
			const bool bOn = bShow && !B.bByModel;
			C->SetHiddenInGame(!bOn);
			if (!B.bWords) C->SetCollisionEnabled(bOn ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
		}
		else if (UDecalComponent* D = Cast<UDecalComponent>(B.Comp.Get())) D->SetVisibility(bShow);
}

void FS47TownSites::Begin()
{
	if (!M || !M->IsFreeform() || !IsValid(M->Web.Get())) return;
	if (S47CountyMap::IsCountyE(M->Web->GetWorld())) return;
	// A new world (a load that built the scene again): everything is made afresh in it.
	if (Scene.Get() != M->Web.Get()) { Parts.Reset(); Lamps.Reset(); ModelFloorY.Reset(); BulbOn.Reset(); BulbOff.Reset(); Hidden.Reset(); SeatedSites.Reset(); Obstacles.Reset(); UseNodes.Reset(); TexTiled.Reset(); bBuilt = false; bDriveAdded = false; }
	Scene = M->Web;
	if (!Build()) return;
	if (!BreatherPart) BreatherPart = MakeShared<FS47Breather>(M);
	BreatherPart->Begin(M->Web.Get(), UseNodes);
	// CHURCH-CEMETERY-20261113 (s47.place.CemeteryV2): the cemetery's gate, its lamp and the looks at its flowers, flag and lamp
	S47CemeteryV2::Begin(M, UseNodes);
	{
		const bool bFloor = SeatedSites.Contains(TEXT("cemetery"));
		S47CemeteryV2::Seat([this, bFloor](double RoadX, double RoadZ) { return Ground(RoadX, RoadZ, bFloor); });
	}
	ShowAll(true); SetColliders(true); HidePlants(true);
	bActive = true; SeatIn = 0;
	SetDrive(true);
}

void FS47TownSites::Stop()
{
	if (BreatherPart) BreatherPart->Stop();
	S47CemeteryV2::Stop(M);   // (CHURCH-CEMETERY-20261113: the gate and the lamp out of the way, the hum quiet)
	if (bRadioOn) { bRadioOn = false; if (M && M->Audio) M->Audio->Stop(TEXT("town_trailer_radio"), .3f); }
	if (!bActive) return;
	bActive = false;
	if (!IsValid(Scene.Get())) return;
	ShowAll(false); SetColliders(false); HidePlants(false); SetDrive(false);
	for (const FLamp& L : Lamps)
	{
		if (UPointLightComponent* C = L.L.Get()) C->SetVisibility(false);
		for (const TWeakObjectPtr<USceneComponent>& Hl : L.Halo) if (USceneComponent* Sc = Hl.Get()) Sc->SetVisibility(false);
	}
	for (const TWeakObjectPtr<USceneComponent>& Hl : StringHalos) if (USceneComponent* Sc = Hl.Get()) Sc->SetVisibility(false);
}

void FS47TownSites::BuildLamps()
{
	using namespace S47TownSites;
	AS47Web* W = M ? M->Web.Get() : nullptr;
	if (!IsValid(W) || !Lamps.IsEmpty()) return;
	const auto Add = [&](const FString& Site, double LocalX, double LocalZ, double Up, float Lumens, double Reach, double From, double To, const FLinearColor& Colour = FLinearColor(1.f, .78f, .52f), const double* OverY = nullptr, float Day = 0.f)
	{
		const FSite* S = Find(Site, Scene.Get());
		if (!S) return;
		const FVector2D At = ToRoad(*S, LocalX, LocalZ);
		UPointLightComponent* C = NewObject<UPointLightComponent>(W, *FString::Printf(TEXT("S47TempLamp_%s_%d"), *Site, Lamps.Num()));
		C->SetMobility(EComponentMobility::Movable); C->SetupAttachment(W->GetRootComponent());
		C->SetIntensityUnits(ELightUnits::Lumens); C->SetIntensity(Lumens); C->SetAttenuationRadius(float(Reach * 100.)); C->SetLightColor(Colour); C->SetCastShadows(false);
		C->RegisterComponent(); C->SetVisibility(false);
		C->SetWorldLocation(S47Three::ToUE(FVector(8000 + At.X, (OverY ? *OverY : S47FarmWorld::FloorRoad(At.X, At.Y)) + Up, At.Y)));
		FLamp L; L.Site = Site; L.L = C; L.From = From; L.To = To; L.Lumens = Lumens; L.Day = Day; Lamps.Add(L);
	};
	// SCHOOL-V2 stage 3: a site standing as its model lights its rooms from the plan (cool fluorescent tubes under the ceilings, the lamp
	// over the door warm), at heights over its ground floor; its stand-in lamps are left out.
	for (const FSite& S : Sites(Scene.Get())) if (const double* FloorY = ModelFloorY.Find(S.Id))
		for (int32 LI = 0; LI < S.Lights.Num(); ++LI)
		{
			const FSite::FLight& Lt = S.Lights[LI];
			const int32 Before = Lamps.Num();
			Add(S.Id, Lt.X, Lt.Z, Lt.Up, Lt.Lumens, Lt.Reach, 19, 31, Lt.bOutside ? FLinearColor(1.f, .78f, .52f) : FLinearColor(.86f, .92f, 1.f), FloorY, Lt.bOutside ? 0.f : .45f);
			// GRANGE-SITE-20261123: one tube over the Grange hall's bingo tables is going: dark by day, at night it breathes (TvFlicker's slow
			// swells, StepLife; within the strobe rule), so a player at a window or inside sees the hall is not quite right
			if (Lamps.Num() > Before && S.Id == TEXT("grange") && LI == S47TownSitesLocal::GrangeFlickTube) { Lamps.Last().Flick = .35f; Lamps.Last().Day = 0.f; }
		}
	// TRAILERS-HALOS-20261122: the glow sprites and ground mist, made once with the lamps (their materials, a sprite and a card, are shared).
	// The halos on billboards use the street lamps' own soft spot (M_WebGlow: additive, unlit, Color x Brightness, proven camera-facing in
	// S47StreetLamps); the web's Add_2S with a runtime map stays on the flat ground-mist cards, where the town's dome already uses it.
	UMaterialInstanceDynamic* HaloMat = nullptr;
	if (S47TownSitesLocal::CVarTrailerHalos.GetValueOnAnyThread() != 0)
		if (UMaterialInterface* GlowBase = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Web/Base/M_WebGlow.M_WebGlow"), nullptr, LOAD_NoWarn | LOAD_Quiet))
		{
			HaloMat = UMaterialInstanceDynamic::Create(GlowBase, W);
			HaloMat->SetVectorParameterValue(TEXT("Color"), S47Three::Hex(0xffc27a) * (1.2f * FMath::Max(0.f, S47TownSitesLocal::CVarTrailerHaloGain.GetValueOnAnyThread()))); HaloMat->SetScalarParameterValue(TEXT("Brightness"), 1.f);
		}
	UMaterialInstanceDynamic* MistMat = HaloMat ? S47TownSitesLocal::MakeSpot(W, 0xffc27a, .12f * FMath::Max(0.f, S47TownSitesLocal::CVarTrailerMistGain.GetValueOnAnyThread()), 1.0) : nullptr;
	UStaticMesh* PlaneMesh = MistMat ? LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"), nullptr, LOAD_NoWarn | LOAD_Quiet) : nullptr;
	const bool bHalos = HaloMat && MistMat && PlaneMesh;
	const auto Where = [&](double LocalX, double LocalZ, double Up) -> FVector
	{
		const FSite* S = Find(TEXT("trailers"));
		if (!S) return FVector::ZeroVector;
		const FVector2D At = ToRoad(*S, LocalX, LocalZ);
		return S47Three::ToUE(FVector(8000 + At.X, S47FarmWorld::FloorRoad(At.X, At.Y) + Up, At.Y));
	};
	// One camera-facing sprite, Metres across (the billboard's size is half a width each way, in cm). No collision, no shadow, hidden until its lamp is lit.
	const auto Sprite = [&](const FVector& P, double Metres) -> TWeakObjectPtr<USceneComponent>
	{
		UMaterialBillboardComponent* B = NewObject<UMaterialBillboardComponent>(W);
		B->SetupAttachment(W->GetRootComponent()); B->SetMobility(EComponentMobility::Movable);
		B->AddElement(HaloMat, nullptr, false, float(Metres * 50.), float(Metres * 50.), nullptr);
		B->SetCollisionEnabled(ECollisionEnabled::NoCollision); B->SetCastShadow(false);
		B->bVisibleInRayTracing = false; B->bVisibleInReflectionCaptures = false; B->bVisibleInRealTimeSkyCaptures = false;
		B->SetCachedMaxDrawDistance(15000.f);
		B->RegisterComponent(); B->SetVisibility(false); B->SetWorldLocation(P);
		return B;
	};
	// One flat card a few cm over the ground, Metres across (the engine plane is 1 m). Never solid.
	const auto Mist = [&](const FVector& P, double Metres) -> TWeakObjectPtr<USceneComponent>
	{
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(W);
		C->SetStaticMesh(PlaneMesh); C->SetMaterial(0, MistMat);
		C->SetupAttachment(W->GetRootComponent()); C->SetMobility(EComponentMobility::Movable);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCastShadow(false);
		C->bVisibleInRayTracing = false; C->bVisibleInReflectionCaptures = false; C->bVisibleInRealTimeSkyCaptures = false;
		C->SetCachedMaxDrawDistance(9000.f);
		C->SetWorldScale3D(FVector(Metres, Metres, 1.));
		C->RegisterComponent(); C->SetVisibility(false); C->SetWorldLocation(P);
		return C;
	};
	// CODEXART-20261122: one lit-window card on a trailer's wall (Dir x 2.18 m out from its axis, the Along metres from the lane end, 1.4 m up), 1.2 m across,
	// standing up and facing out, unlit and warm or cool as the picture is; hidden until its lamp is lit (StepLamps). bCurtain picks the curtain picture,
	// else the TV's. Nothing is made when the cvar is 0 or the picture is not in the build.
	const auto WindowCard = [&](FLamp& Lamp, int32 LotIndex, double Along, bool bCurtain)
	{
		if (S47TownSitesLocal::CVarLivedWindows.GetValueOnAnyThread() == 0 || !TrailerCourt().Lots.IsValidIndex(LotIndex)) return;
		const TCHAR* Name = bCurtain ? TEXT("T_WindowCurtain") : TEXT("T_WindowTv");
		const FString Pkg = FString::Printf(TEXT("/Game/CodexArt/Windows/%s"), Name);
		UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Web/Base/M_Web_Unlit_Opaque.M_Web_Unlit_Opaque"), nullptr, LOAD_NoWarn | LOAD_Quiet);
		UStaticMesh* Plane = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"), nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (!Base || !Plane || !FPackageName::DoesPackageExist(Pkg)) return;
		UTexture2D* Tex = LoadObject<UTexture2D>(nullptr, *FString::Printf(TEXT("%s.%s"), *Pkg, Name), nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (!Tex) return;
		const FTrailerLot& L = TrailerCourt().Lots[LotIndex]; const double Dir = L.bSouth ? -1. : 1.;
		const FVector2D P = FVector2D(L.X, L.Z) + S47TownSitesLocal::Turn(Dir * 2.18, Dir * (L.L * .5 - Along), L.Yaw);
		const FVector2D Out2 = S47TownSitesLocal::Turn(Dir * 1., 0., L.Yaw);
		const FVector At = Where(P.X, P.Y, 1.4);
		const FVector Normal = (Where(P.X + Out2.X, P.Y + Out2.Y, 1.4) - At).GetSafeNormal();
		UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(Base, W);
		Mid->SetScalarParameterValue(TEXT("UseMap"), 1.f); Mid->SetTextureParameterValue(TEXT("Map"), Tex); Mid->SetScalarParameterValue(TEXT("UseInstanceColor"), 0.f);
		Mid->SetScalarParameterValue(TEXT("Untonemapped"), 0.f);
		Mid->SetVectorParameterValue(TEXT("MapU"), FLinearColor(1, 0, 0, 0));
		// The plane's v grows along its local +Y (up the wall once stood up), the picture's top row is v = 0: flip v so the picture stands upright.
		Mid->SetVectorParameterValue(TEXT("MapV"), FLinearColor(0, -1, 1, 0));
		Mid->SetVectorParameterValue(TEXT("Color"), FLinearColor(.8f, .8f, .8f));
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(W);
		C->SetStaticMesh(Plane); C->SetMaterial(0, Mid);
		C->SetupAttachment(W->GetRootComponent()); C->SetMobility(EComponentMobility::Movable);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCastShadow(false);
		C->bVisibleInRayTracing = false; C->bVisibleInReflectionCaptures = false; C->bVisibleInRealTimeSkyCaptures = false;
		C->SetCachedMaxDrawDistance(9000.f);
		C->SetWorldScale3D(FVector(1.2, 1.2, 1.));
		C->RegisterComponent(); C->SetVisibility(false);
		C->SetWorldLocationAndRotation(At, FRotationMatrix::MakeFromZY(Normal, FVector::UpVector).Rotator()); // Z out, Y up, X along the wall: the plane's u runs across it
		Lamp.Card.Add(C);
	};
	StringHalos.Reset();
	// The trailers' porch lights at the lane ends (north row, and two of the south row), until midnight; the court's yard light under
	// the tank and the school's over its front door, all night.
	for (const FTrailerLot& Lot : TrailerLots()) if (Lot.bPorch) {
		const FVector2D Porch = TrailerPorch(Lot);
		const int32 Before = Lamps.Num();
		Add(TEXT("trailers"), Porch.X, Porch.Y, 2.4, 260.f, 7, 19, 24);
		// The halo half a metre out in front of the lane-end wall (the lamp itself stands .4 m inside it, and a halo there was cut in half
		// by the wall on the pictures of 22 Nov); smaller, so it stays clear of the wall.
		const double PDir = Lot.bSouth ? -1. : 1.;
		const FVector2D Out = FVector2D(Lot.X, Lot.Z) + S47TownSitesLocal::Turn(PDir * 1.4, PDir * (Lot.L * .5 + .5), Lot.Yaw);
		if (bHalos && Lamps.Num() > Before) { Lamps.Last().Halo.Add(Sprite(Where(Out.X, Out.Y, 2.35), .7)); Lamps.Last().Halo.Add(Mist(Where(Out.X, Out.Y, .06), 4.)); }
	}
	{
		const int32 Before = Lamps.Num();
		Add(TEXT("trailers"), TrailerCourt().TowerX, TrailerCourt().TowerZ + 3.6, 13.2, 900.f, 26, 19, 31);
		if (bHalos && Lamps.Num() > Before) Lamps.Last().Halo.Add(Sprite(Where(TrailerCourt().TowerX, TrailerCourt().TowerZ + 3.6, 13.2), 1.6));
	}
	// TRAILERS-STRINGLIGHTS-20261122: three warm pools under each festoon string (2700 K, 180 lm, 8 m, no shadows) from 19:00 to 01:00; the
	// string's bulbs glow while these are lit (StepLamps). The court's night haze takes them by their names, S47TempLamp_trailers_*.
	for (const FTrailerString& St : TrailerStrings()) for (const double T : { .22, .5, .78 })
	{
		const FVector P = TrailerStringAt(St, T);
		const int32 Before = Lamps.Num();
		Add(TEXT("trailers"), P.X, P.Y, P.Z - .25, 180.f, 8, 19, 25, FLinearColor(1.f, .76f, .48f));
		if (Lamps.Num() > Before) { Lamps.Last().bString = true; if (bHalos) Lamps.Last().Halo.Add(Mist(Where(P.X, P.Y, .06), 4.5)); }
	}
	// A halo every 3 to 4 bulbs (the bulbs hang .45 m apart) along each string, a little under the wire.
	if (bHalos) for (const FTrailerString& St : TrailerStrings())
	{
		const int32 Count = FMath::Max(1, FMath::FloorToInt(float(TrailerStringLen(St) / 1.5)));
		for (int32 K = 0; K < Count; ++K) { const FVector P = TrailerStringAt(St, (K + .5) / Count); StringHalos.Add(Sprite(Where(P.X, P.Y, P.Z - .12), .5)); }
	}
	// TRAILERS-LIFE-20261122: a small light just inside a window of a few homes, 1.4 m up and .3 m in from the wall on the door side, no
	// shadows: a TV (cool blue-white, flickering slowly in StepLife) in the north row's second home and the south row's second and third,
	// from 19:30 to 23:30, and a warm steady one (someone reading) in the north row's fourth until 23:00. Seeded by the lot's index.
	if (S47TownSitesLocal::CVarTrailerLife.GetValueOnAnyThread() != 0 && TrailerCourt().Lots.Num() >= 8 && TrailerCourt().Lots[0].Colour != 0)
	{
		const auto Window = [&](int32 I, double AlongFromLaneEnd)
		{
			const FTrailerLot& L = TrailerCourt().Lots[I]; const double Dir = L.bSouth ? -1. : 1.;
			return FVector2D(L.X, L.Z) + S47TownSitesLocal::Turn(Dir * (2.15 - .3), Dir * (L.L * .5 - AlongFromLaneEnd), L.Yaw);
		};
		for (const int32 I : { 1, 5, 6 })
		{
			const FVector2D P = Window(I, 6.2 + .7 * (I % 3));
			const int32 Before = Lamps.Num();
			Add(TEXT("trailers"), P.X, P.Y, 1.4, 70.f, 4.5, 19.5, 23.5, FLinearColor(.62f, .78f, 1.f));
			if (Lamps.Num() > Before) { Lamps.Last().Flick = .15f + .1f * float((I * 37) % 9); Lamps.Last().bLife = true; }
			if (Lamps.Num() > Before) WindowCard(Lamps.Last(), I, 6.2 + .7 * (I % 3), false);   // (a TV home: the blue TV window)
		}
		const FVector2D Rd = Window(3, 7.4);
		const int32 BeforeRd = Lamps.Num();
		Add(TEXT("trailers"), Rd.X, Rd.Y, 1.4, 55.f, 4.0, 19.5, 23.0, FLinearColor(1.f, .72f, .4f));
		if (Lamps.Num() > BeforeRd) Lamps.Last().bLife = true;   // the reading lamp follows the cvar too
		if (Lamps.Num() > BeforeRd) WindowCard(Lamps.Last(), 3, 7.4, true);
	}
	if (!ModelFloorY.Contains(TEXT("school"))) Add(TEXT("school"), -18.8, 0, 3.6, 700.f, 16, 19, 31);
}

void FS47TownSites::StepLamps()
{
	Lamps.RemoveAll([](const FLamp& L) { return !L.L.IsValid(); }); // a new scene: made again
	if (Lamps.IsEmpty()) BuildLamps();
	if (!M || !M->Freeform || !M->Web) return;
	const FS47FreeformSession& F = *M->Freeform;
	const FString Area = M->Web->Area();
	const bool bHere = Area == TEXT("road") || Area == TEXT("diner");
	double H = FMath::Fmod(F.Clock(), 86400.) / 3600.;
	if (H < 8) H += 24; // the night's hours, 19 to 31
	const int32 Night = FS47FreeformSession::NightOf(F.Clock());
	bool bStrings = false;   // any festoon string's lamp lit: its bulbs glow
	const bool bLifeOn = S47TownSitesLocal::CVarTrailerLife.GetValueOnAnyThread() != 0;   // (TRAILERS-LIFE: the TVs follow the cvar)
	const bool bHaloOn = S47TownSitesLocal::CVarTrailerHalos.GetValueOnAnyThread() != 0;   // (TRAILERS-HALOS: the glows follow their lamps)
	const bool bCardsOn = S47TownSitesLocal::CVarLivedWindows.GetValueOnAnyThread() != 0;   // (CODEXART: the window cards follow the cvar)
	for (const FLamp& L : Lamps)
	{
		UPointLightComponent* C = L.L.Get();
		if (!C) continue;
		// Out where something big came tonight: nobody switches it on again.
		const bool bDark = F.EventPlaces && F.EventPlaces->LastNight(L.Site) == Night && FS47Visitors::Big(F.EventPlaces->LastKind(L.Site));
		const bool bHours = H >= L.From && H < L.To;
		const bool bOn = bHere && !bDark && (bHours || L.Day > 0.f) && (!L.bLife || bLifeOn);
		C->SetVisibility(bOn);
		if (L.bString && bOn) bStrings = true;
		for (const TWeakObjectPtr<USceneComponent>& Hl : L.Halo) if (USceneComponent* Sc = Hl.Get()) Sc->SetVisibility(bOn && bHaloOn);
		for (const TWeakObjectPtr<USceneComponent>& Cd : L.Card) if (USceneComponent* Sc = Cd.Get()) Sc->SetVisibility(bOn && bCardsOn);
		if (L.Day > 0.f && L.Lumens > 0.f) C->SetIntensity(L.Lumens * (bHours ? 1.f : L.Day));
	}
	SetBulbs(bStrings);
	for (const TWeakObjectPtr<USceneComponent>& Hl : StringHalos) if (USceneComponent* Sc = Hl.Get()) Sc->SetVisibility(bStrings && bHaloOn);
}

double S47TownSites::TvFlicker(double T, float Flick)
{
	const double Ph = Flick * 40., Sc = .92 + .16 * Flick;
	return .7 + .16 * FMath::Sin(2 * PI * .27 * Sc * T + Ph) + .08 * FMath::Sin(2 * PI * .71 * Sc * T + Ph * 1.7) + .05 * FMath::Sin(2 * PI * 1.3 * Sc * T + Ph * 2.3);
}

void FS47TownSites::StepLife(double Dt)
{
	using namespace S47TownSites;
	LifeT += Dt;
	if (M && M->Freeform && DogNext > M->Freeform->Clock() + 200.) DogNext = 0;   // an earlier save or a new scene: the clock is behind the old schedule
	const bool bWanted = S47TownSitesLocal::CVarTrailerLife.GetValueOnAnyThread() != 0 && M && M->Freeform && M->Web && M->Player && TrailerCourt().Lots.Num() >= 8 && TrailerCourt().Lots[0].Colour != 0;
	// the TVs: lit by the lamps' hours (StepLamps, once a second); their light moves here, every frame. Three slow sines, the fastest 1.3 Hz
	// (times a home's .92 to 1.08): never more than about 1.4 swells a second, the game's strobe rule.
	for (const FLamp& L : Lamps)
	{
		if (L.Flick <= 0.f) continue;
		UPointLightComponent* C = L.L.Get();
		if (!C || !C->IsVisible()) continue;
		C->SetIntensity(L.Lumens * float(TvFlicker(LifeT, L.Flick)));
	}
	static const FString Stop(TEXT("town_trailer_radio"));
	const auto RadioOff = [&]() { if (bRadioOn) { bRadioOn = false; if (M && M->Audio) M->Audio->Stop(Stop, .8f); } };
	if (!bWanted) { RadioOff(); return; }
	// the rest four times a second (no strings built every frame)
	LifeTick += Dt; if (LifeTick < .25) return; LifeTick = 0;
	const FSite* S = Find(TEXT("trailers"));
	if (!S) { RadioOff(); return; }
	if (!bLifeSet)
	{
		// the radio on the first home's cooler box by its chairs; the dog at the third home's dog house (the same pieces as DressTrailerCourt's)
		const auto Lot = [&](int32 I, double U, double V) { const FTrailerLot& L = TrailerCourt().Lots[I]; const double Dir = L.bSouth ? -1. : 1.; return ToRoad(*S, L.X, L.Z) + S47TownSitesLocal::Turn(Dir * U, Dir * (L.L * .5 - V), L.Yaw); };
		RadioRoad = Lot(0, 5.3, 8.3); DogRoad = Lot(2, -5.0, 6.5);
		bLifeSet = true;
	}
	const FString Area = M->Web->Area();
	const bool bOut = Area == TEXT("road") && M->Space == TEXT("yard") && !(M->World && M->World->bDriving);
	double RX = 0, RZ = 0;
	if (!bOut || !S47OpenLand::RoadOf(Area, M->Player->Pos.X, M->Player->Pos.Z, RX, RZ)) { RadioOff(); if (DogNext > 0 && M->Freeform->Clock() >= DogNext) DogNext = M->Freeform->Clock() + FMath::FRandRange(10.f, 60.f); return; }
	const FS47FreeformSession& F = *M->Freeform;
	double H = FMath::Fmod(F.Clock(), 86400.) / 3600.;
	if (H < 8) H += 24;
	const int32 Night = FS47FreeformSession::NightOf(F.Clock());
	const bool bDark = F.EventPlaces && F.EventPlaces->LastNight(TEXT("trailers")) == Night && FS47Visitors::Big(F.EventPlaces->LastKind(TEXT("trailers")));
	const FVector2D Me(RX, RZ);
	// the radio: music through the outdoor bus (so a building's walls take it), within about 25 m of its home (starts inside 22, stops past 27)
	{
		const double Away = FVector2D::Distance(Me, RadioRoad);
		const bool bHours = H >= 19. && H < 24.5;
		// a happening's hush (the night ambience's openness down) ducks the radio too: off below .5, back above .6
		FS47Ambience* Nt = M->Audio ? M->Audio->Night.Get() : nullptr;
		const bool bOpen = !Nt || Nt->Openness() > (bRadioOn ? .5 : .6);
		if (bHours && !bDark && M->Audio && bOpen && (Away < (bRadioOn ? 27. : 22.)))
		{
			if (!bRadioOn)
			{
				const FVector At = S47OpenLand::FromRoad(Area, RadioRoad.X, RadioRoad.Y);
				FS47Sound O; O.Gain = .6f; O.Dest = TEXT("outdoor"); O.Lp = 2600.f;
				O.At = FVector(At.X, S47FarmWorld::FloorRoad(RadioRoad.X, RadioRoad.Y) + .8, At.Z);
				if (M->Audio->LoopSfx(Stop, M->Audio->Or(TEXT("bamaCountry"), M->Audio->Or(TEXT("bama_country"), TEXT("titleMusic"))), O)) bRadioOn = true; // a country song low on somebody's AM set (the cab radio's old song), the title music if not here
			}
		}
		else RadioOff();
	}
	// the dog: a burst of two to four barks every one to three minutes of game time, within about 60 m, at night, outdoors, not in a hush
	{
		const double Now = F.Clock();
		if (DogNext <= 0) DogNext = Now + FMath::FRandRange(20.f, 90.f);
		const bool bHours = H >= 19.5 && H < 29.;
		if (Now >= DogNext)
		{
			FS47Ambience* N = M->Audio ? M->Audio->Night.Get() : nullptr;
			if (bHours && !bDark && N && N->Openness() > .5 && FVector2D::Distance(Me, DogRoad) < 60.)
			{
				const FVector At = S47OpenLand::FromRoad(Area, DogRoad.X, DogRoad.Y);
				const FVector Home(At.X, S47FarmWorld::FloorRoad(DogRoad.X, DogRoad.Y) + .6, At.Z);
				const FVector Eye = S47Three::ToThree(M->Player->EyeUE());
				double When = 0;
				for (int32 K = 0, Barks = FMath::RandRange(2, 4); K < Barks; ++K)
				{
					N->PlayAt(FMath::RandBool() ? TEXT("dog0") : TEXT("dog1"), Eye, Home, .85, FMath::FRandRange(.95f, 1.05f), 35, When);
					When += FMath::FRandRange(.5f, 1.0f);
				}
				DogNext = Now + FMath::FRandRange(60.f, 180.f);
			}
			else DogNext = Now + FMath::FRandRange(10.f, 60.f);
		}
	}
}

void FS47TownSites::SetBulbs(bool bLit)
{
	// once per change (the lamps' hours, a big visitor's night), not per frame: the bulbs' material swapped on each bulb
	if (BulbLit == (bLit ? 1 : 0)) return;
	UMaterialInterface* Look = bLit ? BulbOn.Get() : BulbOff.Get();
	if (!Look) return;
	BulbLit = bLit ? 1 : 0;
	for (const FBuiltPart& B : Parts) if (B.bBulb) if (UStaticMeshComponent* C = Cast<UStaticMeshComponent>(B.Comp.Get())) C->SetMaterial(0, Look);
}

void FS47TownSites::Step(double Dt)
{
	if (!bActive) { if (M && M->IsFreeform() && IsValid(M->Web.Get())) Begin(); return; }
	if (!M || M->Web.Get() != Scene.Get()) { Begin(); return; }
	StepSchoolWalk(Dt);
	// The truck's list is made once the world has its legs, which may be after the session began.
	if (!bDriveAdded) SetDrive(true);
	if (BreatherPart) BreatherPart->Step(Dt); // (N1110: every frame: the draft's level follows the player)
	// PCG-TOWN-BARE: a site came after the first pass: take the plants back and hide them again where the ground is bare now
	if (GPlantsStale.exchange(false)) { HidePlants(false); HidePlants(true); }
	if (Hidden.IsEmpty() && PlantTries < 6 && (PlantIn -= Dt) <= 0) { PlantIn = 5; ++PlantTries; HidePlants(true); }
	StepLife(Dt);
	S47CemeteryV2::Step(M, Dt);   // (CHURCH-CEMETERY-20261113: the gate's swing every frame, its lamp four times a second)
	SeatIn -= Dt;
	if (SeatIn > 0 || !M->Player || !M->Web) return;
	SeatIn = 1;
	StepLamps();
	const FString Area = M->Web->Area();
	if (Area != TEXT("road") && Area != TEXT("diner")) return;
	double RX = 0, RZ = 0;
	if (!S47OpenLand::RoadOf(Area, M->Player->Pos.X, M->Player->Pos.Z, RX, RZ)) return;
	// On the ground the walker really stands on, once the player is near enough for it to be the land's own floor.
	for (const S47TownSites::FSite& S : S47TownSites::Sites(Scene.Get()))
		if (!SeatedSites.Contains(S.Id) && FVector2D::Distance(FVector2D(RX, RZ), FVector2D(S.X, S.Z)) < 400) Seat(S.Id, true);
}

// ---------- -S47SchoolWalkTest / -S47SchoolAltRouteTest (Tom, d60: nobody got into the school; no human needed to know it again) ----------
struct FS47SchoolWalkCfg
{
	const TCHAR* Label;
	double StartPx, StartPy, StartFloor;
	bool bAltRoute, bBlockMainE1S1, bSeedStartFloor, bExitOnDone;
};

static void RunSchoolWalk(FS47SchoolWalk& K, double Dt, US47Main* M, TFunctionRef<void()> EnsureSeated, TFunctionRef<const double*()> SchoolFloorY, const FS47SchoolWalkCfg& Cfg)
{
	using namespace S47TownSites;
	if (!M || !M->Player || !M->World || !M->Web) return;
	if (K.bDone) return;
	K.T += Dt;
	if (K.T < 6) return;
	if (K.At < 0)
	{
		if (M->Web->Area() != TEXT("diner")) M->World->Enter(TEXT("diner"));
		EnsureSeated();
	}
	// Resolve after Enter and seating. Neither the route nor its blocking boxes may use the old site.
	const FSite* S = Find(TEXT("school"), M->Web.Get());
	const double* FY = SchoolFloorY();
	if (!S || !FY || !ModelsUp().Contains(TEXT("school")))
	{
		UE_LOG(LogS47TownSites, Warning, TEXT("S47: %s: FAIL, the school's model does not stand"), Cfg.Label);
		M->Player->TestMove.Reset(); M->Player->bTestRun = false;
		K.Fails = 1; K.bDone = true;
		if (Cfg.bExitOnDone) FPlatformMisc::RequestExitWithStatus(false, 1);
		return;
	}
	AS47Walker* P = M->Player;
	const FVector Road = S47Legs::ORIGINS(TEXT("road"));
	const auto World = [&](double Px, double Py) { const FVector2D R = ToRoad(*S, S->ModelX + (Py - 1200) * .01, S->ModelZ + (Px - 1400) * .01); return FVector2D(Road.X + R.X, Road.Z + R.Y); };
	const auto PlanOf = [&](double X, double Z)
	{
		const auto Local = S47TownSitesLocal::Turn(X - Road.X - S->X, Z - Road.Z - S->Z, -S->Yaw);
		return FVector2D((Local.Y - S->ModelZ) * 100 + 1400, (Local.X - S->ModelX) * 100 + 1200);
	};
	if (K.At < 0)
	{
		K.Steps = BuildSchoolWalkSteps(Cfg.bAltRoute);
		const FVector2D From = World(Cfg.StartPx, Cfg.StartPy);
		if (Cfg.bSeedStartFloor) P->FloorY = *FY + Cfg.StartFloor;
		P->Place(From.X, From.Y, P->Yaw);
		K.At = 0; K.Since = K.T; K.Best = 1e9; K.BestAt = K.T; K.Begun = K.T;
		if (Cfg.bBlockMainE1S1)
		{
			TArray<FS47Rect>& Walk = M->Web->CollidersMutable(TEXT("road"));
			const auto AddBlock = [&](const TCHAR* BlockId, double Py0, double Py1, double Px0, double Px1)
			{
				if (Walk.ContainsByPredicate([BlockId](const FS47Rect& R) { return R.Id == BlockId; })) return;
				const FBox2D Box = ModelRect(*S, { S->ModelX + (Py0 - 1200) * .01, S->ModelX + (Py1 - 1200) * .01, S->ModelZ + (Px0 - 1400) * .01, S->ModelZ + (Px1 - 1400) * .01 });
				FS47Rect R;
				R.MinX = Road.X + Box.Min.X; R.MaxX = Road.X + Box.Max.X;
				R.MinZ = Road.Z + Box.Min.Y; R.MaxZ = Road.Z + Box.Max.Y;
				R.MinY = -1e9; R.MaxY = 1e9; R.Id = BlockId; R.bEnabled = true;
				Walk.Add(R);
			};
			AddBlock(TEXT("temp:school:altblock:E1"), -10, 10, 1300, 1500);
			AddBlock(TEXT("temp:school:altblock:S1"), 1790, 1810, 1200, 1600);
			const auto IsBlocked = [&](double Px, double Py, double FloorRel)
			{
				const FVector2D Pt = World(Px, Py);
				const double Y = *FY + FloorRel;
				return Walk.ContainsByPredicate([&](const FS47Rect& R) { return R.bEnabled && Pt.X >= R.MinX && Pt.X <= R.MaxX && Pt.Y >= R.MinZ && Pt.Y <= R.MaxZ && Y >= R.MinY && Y <= R.MaxY; });
			};
			if (!IsBlocked(1400, 0, 0) || !IsBlocked(1400, 1800, 0) || !IsBlocked(1400, 1800, -3.4) || FMath::Abs((P->FloorY - *FY) - Cfg.StartFloor) >= .3)
			{
				++K.Fails;
				UE_LOG(LogS47TownSites, Warning, TEXT("S47: %s: FAIL, setup invalid (E1/S1 block or start floor %+.2f)"), Cfg.Label, P->FloorY - *FY);
			}
		}
		// the land against the yard where the model is open to it: a well or the areaway shows the land in it if the land is higher than its floor
		FString Land;
		for (const FVector2D& Q : { FVector2D(-45, 1400), FVector2D(-45, 1800), FVector2D(-45, 2300), FVector2D(400, 2445), FVector2D(900, 2445), FVector2D(1900, 2445), FVector2D(2400, 2445), FVector2D(2845, 1400), FVector2D(2900, 2100), FVector2D(2900, 2500), FVector2D(1400, 1800), FVector2D(1400, -300) })
		{
			const FVector2D R = ToRoad(*S, S->ModelX + (Q.Y - 1200) * .01, S->ModelZ + (Q.X - 1400) * .01);
			Land += FString::Printf(TEXT(" (%.0f,%.0f) %+.2f"), Q.X, Q.Y, Road.Y + S47RoadTerrain::SurfaceY(R.X, R.Y) - (*FY - .6));
		}
		UE_LOG(LogS47TownSites, Display, TEXT("S47: %s: the land against the yard, metres, at plan points:%s"), Cfg.Label, *Land);
		UE_LOG(LogS47TownSites, Display, TEXT("S47: %s: begins %s at %.1f %.1f in %s, floor %+.2f over the school's, %s; %d steps%s"), Cfg.Label,
			Cfg.bAltRoute ? TEXT("in class 1") : TEXT("on the footpath"), P->Pos.X, P->Pos.Z, *M->Web->Area(), P->FloorY - *FY,
			P->Walkable(P->Pos.X, P->Pos.Z) ? TEXT("walkable") : TEXT("NOT WALKABLE"), K.Steps.Num(), Cfg.bBlockMainE1S1 ? TEXT(" (E1 and S1 blocked)") : TEXT(""));
		return;
	}
	if (K.At >= K.Steps.Num())
	{
		P->TestMove.Reset(); P->bTestRun = false; K.bDone = true;
		if (K.Fails) { UE_LOG(LogS47TownSites, Warning, TEXT("S47: %s: FAIL, %d of %d steps failed (%.0f s)"), Cfg.Label, K.Fails, K.Steps.Num(), K.T - K.Begun); }
		else { UE_LOG(LogS47TownSites, Display, TEXT("S47: %s: PASS, %d of %d steps (%.0f s)"), Cfg.Label, K.Passes, K.Steps.Num(), K.T - K.Begun); }
		if (Cfg.bExitOnDone) FPlatformMisc::RequestExitWithStatus(false, K.Fails ? 1 : 0);
		return;
	}
	const FS47SchoolWalk::FStep& St = K.Steps[K.At];
	const FVector2D To = World(St.Px, St.Py);
	const double Dx = To.X - P->Pos.X, Dz = To.Y - P->Pos.Z, D = FMath::Sqrt(Dx * Dx + Dz * Dz);
	const FVector2D Plan = PlanOf(P->Pos.X, P->Pos.Z);
	const double Rel = P->FloorY - *FY;
	P->Yaw = FMath::Atan2(-Dx, -Dz); P->Pitch = -0.06; P->TestMove = FVector2D(0, -1); P->bTestRun = true;
	if (D < K.Best - .02) { K.Best = D; K.BestAt = K.T; }
	const auto Next = [&](bool bPass, const FString& Why)
	{
		if (bPass) { ++K.Passes; UE_LOG(LogS47TownSites, Display, TEXT("S47: %s: step %d PASS: %s: at plan %.0f %.0f, floor %+.2f%s"), Cfg.Label, K.At + 1, St.Name, Plan.X, Plan.Y, Rel, *Why); }
		else
		{
			++K.Fails;
			UE_LOG(LogS47TownSites, Warning, TEXT("S47: %s: step %d FAIL: %s: at plan %.0f %.0f, floor %+.2f, %.2f m short of %.0f %.0f%s"), Cfg.Label, K.At + 1, St.Name, Plan.X, Plan.Y, Rel, D, St.Px, St.Py, *Why);
			// put where the step would have ended (a hold: back where it began), so the rest of the way is still tried
			const FVector2D Put = St.bHold && K.At > 0 ? World(K.Steps[K.At - 1].Px, K.Steps[K.At - 1].Py) : To;
			P->FloorY = *FY + (St.bHold && K.At > 0 ? K.Steps[K.At - 1].Floor : St.Floor);
			P->Pos.X = Put.X; P->Pos.Z = Put.Y; P->MoveFrom = P->Pos;
		}
		++K.At; K.Since = K.T; K.Best = 1e9; K.BestAt = K.T;
	};
	if (St.bHold)
	{
		// held: 3 s of walking at it, never there, and the floor never left
		if (D < .45 || FMath::Abs(Rel - St.Floor) > .35) Next(false, D < .45 ? TEXT(" (walked through: nothing held)") : TEXT(" (fell off the floor)"));
		else if (K.T - K.Since > 3) Next(true, FString::Printf(TEXT(", held %.2f m short"), D));
		return;
	}
	if (D < .3)
	{
		if (FMath::Abs(Rel - St.Floor) < St.Tol || K.T - K.BestAt > 1.0) Next(FMath::Abs(Rel - St.Floor) < St.Tol, FMath::Abs(Rel - St.Floor) < St.Tol ? FString() : FString::Printf(TEXT(" (the floor should be %+.2f)"), St.Floor));
		return;
	}
	if (K.T - K.BestAt > 3.5) Next(false, FString::Printf(TEXT(" (held there; %s)"), P->Walkable(P->Pos.X + Dx / D * .5, P->Pos.Z + Dz / D * .5) ? TEXT("the ground ahead is walkable: a collider") : TEXT("the ground ahead is NOT WALKABLE")));
}

#if WITH_EDITOR && PLATFORM_LINUX
// E1 is a permanent opening. Record two ordinary saves on the original school,
// then continue those exact bytes here and on the shifted site. No pose repair by the test.
static void StartSchoolDisk(AS47Web* Web, bool Moved, bool Exclusive)
{
	const TCHAR* Cmd = FCommandLine::Get();
	FString Profile;
	const FString Base = TEXT("/tmp/s47-school-");
	const FString Dir = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("SchoolDisk"));
	IFileManager& Files = IFileManager::Get();
	struct statvfs Mount{};
	auto SafeName=[](const FString& Name) {
		for (const TCHAR C:Name) if (C>127 || !FChar::IsAlnum(C)) return false;
		return Name.Len()==8;
	};
	if (!Exclusive || !FParse::Param(Cmd,TEXT("game")) || !FParse::Param(Cmd,TEXT("S47Freeform"))
		|| !FParse::Param(Cmd,TEXT("S47SchoolFixedAudit")) || !FParse::Param(Cmd,TEXT("S47OwnerAudit"))
		|| !FParse::Value(Cmd,TEXT("UserDir="),Profile) || !Profile.StartsWith(Base,ESearchCase::CaseSensitive)
		|| !SafeName(Profile.Mid(Base.Len()))
		|| !Dir.Equals(Profile/TEXT("Saved/SchoolDisk"),ESearchCase::CaseSensitive)
		|| Files.IsSymlink(*Profile) || Files.IsSymlink(*(Profile/TEXT("Saved"))) || Files.IsSymlink(*Dir)
		|| (Moved ? (!Files.DirectoryExists(*Dir) || statvfs(TCHAR_TO_UTF8(*Dir),&Mount)!=0 || !(Mount.f_flag & ST_RDONLY))
		          : (Files.DirectoryExists(*Dir) || !Files.MakeDirectory(*Dir,true))))
	{
		UE_LOG(LogS47TownSites,Error,TEXT("SchoolDisk FAIL flags or profile"));
		FPlatformMisc::RequestExitWithStatus(false,1); return;
	}
	struct FDisk { int32 Stage=1, Index=0; uint64 Frame=GFrameCounter; double Elapsed=0, Rest=0, LastX=0; };
	const auto D=MakeShared<FDisk>();
	FTimerHandle TickDisk;
	Web->GetWorldTimerManager().SetTimer(TickDisk,[D,Self=TWeakObjectPtr<AS47Web>(Web),Dir,Moved] {
		if (D->Stage<0) return;
		AS47Web* W=Self.Get();
		US47Main* Main=W?US47Main::Get(W):nullptr;
		auto Fail=[&](const TCHAR* Why) {
			if (Main && Main->Player) Main->Player->TestMove.Reset();
			UE_LOG(LogS47TownSites,Error,TEXT("SchoolDisk FAIL moved=%d case=%d stage=%d %s"),Moved,D->Index,D->Stage,Why);
			D->Stage=-1; FPlatformMisc::RequestExitWithStatus(false,1);
		};
		D->Elapsed+=.005;
		if (D->Elapsed>75) { Fail(TEXT("timeout")); return; }
		if (GFrameCounter==D->Frame) return;
		D->Frame=GFrameCounter;
		auto Active=[&] {
			return Main && Main->Flow && !Main->Flow->bStarting && Main->World && Main->Player && Main->Web.Get()==W
				&& Main->IsFreeform() && Main->Freeform && Main->Freeform->Active() && Main->Mode==US47Main::EMode::Play
				&& Main->World->Area==TEXT("diner") && W->Area()==TEXT("diner");
		};
		if (!Active()) { Fail(TEXT("inactive")); return; }
		auto& A=*Main->Player;
		constexpr double FY=11.529466904;
		const double Centre=Moved?2245.10:2245.;
		auto Near=[](double P,double Q) { return FMath::IsNearlyEqual(P,Q,.00001); };
		auto Site=[&] {
			const auto* S=S47TownSites::Find(TEXT("school"),W);
			if (!S || !Near(S->Z,Centre) || !Near(S->X,48.) || !Near(A.Radius,.27)
				|| !S47TownSites::ModelsUp().Contains(TEXT("school"))) return false;
			int32 Left=0, Right=0;
			for (const auto& C:W->Colliders())
			{
				const bool First=C.Id==TEXT("temp:school:wall:0");
				if (!First && C.Id!=TEXT("temp:school:wall:1")) continue;
				if (!C.bEnabled || !(C.MinY<=FY && FY<=C.MaxY) || !Near(C.MinX,8027.9) || !Near(C.MaxX,8028.1)
					|| !Near(C.MinZ,Centre+(First?-14.:1.)) || !Near(C.MaxZ,Centre+(First?-1.:14.))) return false;
				if (First) ++Left; else ++Right;
			}
			return Left==1 && Right==1;
		};
		auto Free=[&](double X,double Z) {
			for (const auto& C:W->Colliders())
				if (C.bEnabled && FY>=C.MinY && FY<=C.MaxY && X+.27>C.MinX+1.e-6 && X-.27<C.MaxX-1.e-6
					&& Z+.27>C.MinZ+1.e-6 && Z-.27<C.MaxZ-1.e-6) return false;
			return true;
		};
		auto Clear=[&] {
			return FMath::IsNearlyEqual(A.FloorY,FY,.001) && A.Walkable(A.Pos.X,A.Pos.Z) && Free(A.Pos.X,A.Pos.Z)
				&& Near(A.Yaw,-UE_DOUBLE_HALF_PI) && Near(A.Pitch,-.06);
		};
		if (!Site()) { Fail(TEXT("wrong opening")); return; }
		auto File=[&](int32 I){return Dir/(I?TEXT("edge.json"):TEXT("inside.json"));};
		auto PX=[](int32 I){return I?8028.:8029.2;};
		auto PZ=[](int32 I){return I?2244.32:2245.;};
		if (D->Stage==1)
		{
			if (!Moved) for (int32 I=0;I<2;++I)
			{
				A.Place(PX(I),PZ(I),-UE_DOUBLE_HALF_PI);
				if (!Clear() || !Near(A.Pos.X,PX(I)) || !Near(A.Pos.Z,PZ(I))
					|| !FFileHelper::SaveStringToFile(S47J::Write(Main->Flow->GameState()),*File(I),
						FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),FILEWRITE_NoReplaceExisting))
				{ Fail(TEXT("original pose or write")); return; }
			}
			D->Stage=2; return;
		}
		const int32 I=D->Index;
		const double X=PX(I), Old=PZ(I), Z=Moved && I?2244.372:Old;
		if (D->Stage==2)
		{
			FString Data;
			if (IFileManager::Get().IsSymlink(*File(I)) || !FFileHelper::LoadFileToString(Data,*File(I)))
			{ Fail(TEXT("read")); return; }
			US47Flow::FStart S; S.bDev=true; S.State=S47J::Read(Data);
			const auto P=S47J::Obj(S.State,TEXT("pose"));
			if (S47J::Num(S47J::Obj(S.State,TEXT("freeform")),TEXT("v"))!=1
				|| S47J::Str(S.State,TEXT("sessionMode"))!=TEXT("freeform") || S47J::Str(S.State,TEXT("checkpoint"))!=TEXT("freeform")
				|| S47J::Str(S.State,TEXT("area"))!=TEXT("diner") || !Near(S47J::Num(P,TEXT("x")),X)
				|| !Near(S47J::Num(P,TEXT("z")),Old) || !Near(S47J::Num(P,TEXT("y")),FY)
				|| !Near(S47J::Num(P,TEXT("yaw")),-UE_DOUBLE_HALF_PI) || !Near(S47J::Num(P,TEXT("pitch")),-.06)
				|| Near(A.Pos.X,X) || A.TestMove.IsSet())
			{ Fail(TEXT("source state")); return; }
			const bool OldWalk=A.Walkable(X,Old), OldFree=Free(X,Old);
			UE_LOG(LogS47TownSites,Display,TEXT("SchoolDisk before moved=%d case=%d oldWalk=%d oldFree=%d"),Moved,I,OldWalk,OldFree);
			if (!OldWalk || OldFree==(Moved && I)) { Fail(TEXT("original clearance")); return; }
			Main->Flow->StartGame(S);
			D->Stage=3;
		}
		if (!Active() || Main->Player.Get()!=&A || !Site() || !Clear() || !Near(A.Pos.Z,Z))
		{ Fail(TEXT("position, floor or clearance")); return; }
		if (D->Stage<=4)
		{
			if (!Near(A.Pos.X,X) || A.TestMove.IsSet()) { Fail(TEXT("pose drift")); return; }
			if (D->Stage==4 && D->Elapsed<D->Rest) return;
			UE_LOG(LogS47TownSites,Display,TEXT("SchoolDisk pose moved=%d case=%d stage=%d x=%.6f z=%.6f floor=%.6f ok=1"),Moved,I,D->Stage,A.Pos.X,A.Pos.Z,A.FloorY);
			if (D->Stage==3) { D->Rest=D->Elapsed+.75; D->Stage=4; return; }
			D->LastX=A.Pos.X; A.bTestRun=false; A.TestMove=FVector2D(0,-1); D->Stage=5; return;
		}
		const int32 Leg=D->Stage-5;
		const double Sign=Leg==1?-1.:1., Target=Leg==0?8029.60:Leg==1?8026.50:8029.20;
		const double Step=Sign*(A.Pos.X-D->LastX);
		if (!A.TestMove.IsSet() || !(Step>=-1.e-6 && Step<=.20)) { Fail(TEXT("walk discontinuity")); return; }
		D->LastX=A.Pos.X;
		if (Sign*(A.Pos.X-Target)<0) return;
		UE_LOG(LogS47TownSites,Display,TEXT("SchoolDisk walk moved=%d case=%d leg=%d x=%.6f z=%.6f floor=%.6f ok=1"),Moved,I,Leg,A.Pos.X,A.Pos.Z,A.FloorY);
		if (Leg<2) { A.TestMove=FVector2D(0,Sign); ++D->Stage; return; }
		A.TestMove.Reset();
		if (++D->Index<2) { D->Stage=2; return; }
		UE_LOG(LogS47TownSites,Display,TEXT("SchoolDisk PARTIAL moved=%d cases=2"),Moved);
		D->Stage=-1; FPlatformMisc::RequestExitWithStatus(false,0);
	},.005f,true);
}
#endif

void FS47TownSites::StepSchoolWalk(double Dt)
{
	static const bool bPrimary = FParse::Param(FCommandLine::Get(), TEXT("S47SchoolWalkTest"));
	static const bool bAlt = FParse::Param(FCommandLine::Get(), TEXT("S47SchoolAltRouteTest"));
#if WITH_EDITOR && PLATFORM_LINUX
	static const bool bDiskStock = FParse::Param(FCommandLine::Get(), TEXT("S47SchoolDiskStock"));
	static const bool bDiskMoved = FParse::Param(FCommandLine::Get(), TEXT("S47SchoolDiskMoved"));
	if (bDiskStock || bDiskMoved)
	{
		if (!M || !M->Player || !M->World || !M->Web || S47Startup::Blocking()) return;
		if (!SchoolWalk) SchoolWalk = MakeShared<FS47SchoolWalk>();
		if (SchoolWalk->bDone || (SchoolWalk->T += Dt) < 6.) return;
		SchoolWalk->bDone = true;
		if (M->Web->Area() != TEXT("diner")) M->World->Enter(TEXT("diner"));
		if (!SeatedSites.Contains(TEXT("school"))) Seat(TEXT("school"), true);
		StartSchoolDisk(M->Web.Get(), bDiskMoved, bDiskStock!=bDiskMoved && !bPrimary && !bAlt
			&& !FParse::Param(FCommandLine::Get(),TEXT("S47SchoolWalkExit")));
		return;
	}
#endif
	if ((!bPrimary && !bAlt) || !M || !M->Player || !M->World || !M->Web) return;
	if (!SchoolWalk) SchoolWalk = MakeShared<FS47SchoolWalk>();
	const FS47SchoolWalkCfg Cfg = bAlt
		? FS47SchoolWalkCfg{ TEXT("school alt-route test"), 1000, 1100, 0., true, true, true, true }
		: FS47SchoolWalkCfg{ TEXT("school walk test"), 1560, -1050, -.6, false, false, false, FParse::Param(FCommandLine::Get(), TEXT("S47SchoolWalkExit")) };
	RunSchoolWalk(*SchoolWalk, Dt, M, [this] { if (!SeatedSites.Contains(TEXT("school"))) Seat(TEXT("school"), true); }, [this] { return ModelFloorY.Find(TEXT("school")); }, Cfg);
}
