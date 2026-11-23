#pragma once

#include "CoreMinimal.h"
#include "S47TownMap.h"

class AS47Web;
class UInstancedStaticMeshComponent;

// PCG-CALICHE-20261123, the walls and fences tool (Docs/Design/World/PCG_Caliche/PLAN.md, stage S47TownMap::Walls). Every map wall's
// polyline is cut at its corners and at its openings into straight runs, and each run into modules of the kind's length (adobe 2 m,
// stone 1.5 m, picket 2.4 m, wire 3 m), stretched so that a whole number fits. Each module stands on the ground (or on the level its
// "on" names) as TownSites seats a box: as deep as its lowest end, its height over the highest (stepped courses on a slope); a
// picket's pickets and a wire fence's strands follow the slope. An opening at arc length "at" is a gate (a leaf and a door-state
// collider, as S47TownRemodel's doors: the collider is enabled while the gate is shut), a gap or a breach (always open). Each opening
// is a plan door and a link: a possible escape route for the walk tool's check. Hides: at each sharp corner (the inside of the angle)
// and beside each gate.
//
// Drawn only when s47.townmap.Enable and the place's own switch are on (S47TownMap::PlaceEnabled): code-made boxes, instanced per
// module and colour (S47TownKit below), or the module's own mesh /Game/Free/TownKit/SM_TK_<Module> where this build has it (fitted
// to the same box, so the box is always the fallback). Nothing is saved; no existing building, fence or wall is touched.

// ---------------------------------------------------------------- the shared kit (walls and facade draw through it)
namespace S47TownKit
{
	/** One code-made part in the place's road-local three metres (x, y up, z). Dir: the box's own x (along) on the ground; Size is
	 *  (along, up, across); Pitch: degrees the along axis rises (a strand on a slope). Module names the mesh SM_TK_<Module>. */
	struct FKitBox
	{
		FVector Mid = FVector::ZeroVector;
		FVector Size = FVector(1);
		FVector2D Dir = FVector2D(1, 0);
		double Pitch = 0;
		uint32 Colour = 0xa8a49b;
		FName Module = NAME_None;
		bool bSolid = true;          // the view, the camera's sight and a use ray stop on it (QueryOnly); the walker is held by plan colliders
		bool bShadow = true;
	};

	/** A part that moves (a gate's or a door's leaf): drawn shut (Box, its along axis across the opening, from the hinge) or open
	 *  (turned about the hinge so that its along axis is OpenDir), switched by SetOpen. */
	struct FKitLeaf
	{
		FString DoorId;              // the plan door it belongs to
		FKitBox Box;                 // as it stands shut
		FVector Hinge = FVector::ZeroVector;     // the hinge's foot, three metres (its y is ignored: the leaf keeps Box's height)
		FVector2D OpenDir = FVector2D(0, 1);    // unit: where the leaf points from the hinge when open
		bool bOpen = true;
		/** The box as drawn now (shut or open). */
		SIGNAL47_API FKitBox Posed(bool bAsOpen) const;
	};

	/** Everything one tool draws for one place. */
	struct FKitDraw
	{
		TArray<FKitBox> Boxes;
		TArray<FKitLeaf> Leaves;
		void Add(const FKitBox& B) { Boxes.Add(B); }
	};

	/** A colour shaded by a fixed seed (wear): one of three shades, 0.9, 1 and 1.07 of it, so the instance buckets stay few. */
	SIGNAL47_API uint32 Shade(uint32 Colour, uint32 Seed);
	/** A fixed seed from an id and a number (FNV-1a): the same id gives the same wear and window choice on every build. */
	SIGNAL47_API uint32 Seed(const FString& Id, uint32 Salt = 0);
	/** A colour from a style: Str "<key>" as "#rrggbb" or "rrggbb", or Num "<key>" as an integer; else Def. */
	SIGNAL47_API uint32 StyleColour(const FS47MapStyle* S, const TCHAR* Key, uint32 Def);

	/** Draw (or draw anew: the components of this place and tool are reused, their instances replaced) in Web's area group of the
	 *  plan's area, at the area's origin. Owner: "walls" or "facade". Does nothing without a Web or with the place switched off.
	 *  Returns the number of instances drawn. Build time only (never per frame). */
	SIGNAL47_API int32 Draw(AS47Web* Web, const FS47TownPlan& Plan, const TCHAR* Owner, const FKitDraw& D);
	/** Clear what Draw drew for this place and tool (instances cleared, components kept for the next draw). */
	SIGNAL47_API void Clear(const FString& Place, const TCHAR* Owner);

	/** Open or shut a plan door, gate or opening by its plan door id: its collider (in the plan and, by the same id, in the Web's
	 *  walk lists of the plan's area) is enabled while shut, and its leaf (if drawn) swings. False: no such door, or it has no collider. */
	SIGNAL47_API bool SetOpen(FS47TownPlan& Plan, AS47Web* Web, const FString& DoorId, bool bOpen);
	/** Whether a plan door stands open (a gap always does). */
	SIGNAL47_API bool IsOpen(const FS47TownPlan& Plan, const FString& DoorId);

	/** The axis-aligned walk boxes (strips of S47TownMap::STRIP along it) that cover a straight thick line from A to B: what
	 *  Footprint/FootprintStrip of S47TownSites do for a turned part. Exact (one box) when the line runs along x or z. */
	SIGNAL47_API TArray<FBox2D> Strips(const FVector2D& A, const FVector2D& B, double Thick, double Strip = S47TownMap::STRIP);
}

// ---------------------------------------------------------------- the walls tool
namespace S47TownWalls
{
	/** A kind's measures (styles.json "walls/<kind>" overrides them by name: module, thick, height_cap, post, colour, cap_colour). */
	struct FKind
	{
		FString Id = TEXT("adobe");
		double Module = 2.0;         // metres of one module along the wall
		double Thick = 0.35;
		double Cap = 0.08;           // the cap or coping on top (adobe, stone), 0 none
		double Post = 0.10;          // post section (picket, wire), 0 none
		uint32 Colour = 0xb08a68, CapColour = 0xc09c7a, PostColour = 0x6b5640;
		bool bSolid = true;          // adobe, stone: one mass; picket, wire: posts, pickets or strands
		bool bSeeThrough = false;    // picket, wire: one can be seen through it (a hide behind it does not count as cover)
	};
	SIGNAL47_API FKind Kind(const FS47TownPlan& Plan, const FString& KindId);

	/** One piece of a wall along its arc length: a straight stretch between two corners or openings, or an opening itself. */
	struct FSpan
	{
		double S0 = 0, S1 = 0;
		int32 Opening = -1;          // >= 0: the index into the wall's Openings this span is
	};
	/** The segmentation: [0, Length] cut at every corner's arc length (Corners, ascending, may include 0 and Length) and at every
	 *  opening ([At - Width/2, At + Width/2], clamped to the wall). An opening off the wall, overlapping an earlier one or narrower
	 *  than 0.3 m is left out with a line in Warn. Spans shorter than 5 cm are dropped. The spans cover [0, Length] without gaps. */
	SIGNAL47_API TArray<FSpan> Split(double Length, const TArray<double>& Corners, const TArray<FS47MapOpening>& Openings, TArray<FString>* Warn = nullptr);
	/** A straight run [S0, S1] in whole modules of about Module metres (at least one): the module boundaries, S0 first, S1 last. */
	SIGNAL47_API TArray<double> Modules(double S0, double S1, double Module);

	/** One wall into the plan (colliders, zones, doors, links, hides) and its parts into Draw (may be null). False: the wall fails
	 *  (fewer than two points, zero length); a skipped opening is a Plan.Fail but the wall still stands. */
	SIGNAL47_API bool BuildWall(FS47TownPlan& Plan, const FS47MapWall& W, S47TownKit::FKitDraw* Draw);
	/** The tool (registered at S47TownMap::Walls): every map wall, then the draw. */
	SIGNAL47_API bool Run(FS47TownPlan& Plan, AS47Web* Web);

	/** Self-test: the segmentation, the module split, a wall built on a sloped test ground. Lines "PASS townwalls: ..." / "FAIL ...".
	 *  Needs neither the switch, the engine's meshes nor a world. Console s47.townmap.SelfTestWalls; automation S47.TownMap.Walls. */
	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
