#pragma once

#include "CoreMinimal.h"

class AS47Web;

// PCG-CALICHE-20261123 (Docs/Design/World/PCG_Caliche/PLAN.md): the town's vector map and the one plan the five town tools share.
// One map per place, Config/TownMap/<place>.json, and one style table, Config/TownMap/styles.json. The map is lines and polygons:
// roads, lots, terraces, stairs, walls and buildings, each with a fixed id. S47TownMap loads it into FS47TownPlan, evaluates the
// road lines (polyline, or Catmull-Rom through the points when "smooth") and puts every point without a height on the ground
// (S47RoadTerrain::SurfaceY). Then the tools run in their fixed order (road, lots and terraces, stairs, walls, facade, walk), each
// reading the map and what the tools before it wrote into the plan, and adding its own geometry and walk data. No tool reads
// another tool's actors.
//
// Coordinates are three-metres in the road area (as FS47Rect and S47RoadTerrain): a point is [x, z] or [x, z, y], north is -Z.
// Walk data ids are "tm:<place>:<element>:<n>" (S47TownMap::WalkId) so saves and tests find them again.
//
// FIXED RULE (Tom 23 Nov 21:20): no building standing today is deleted or changed. The tools only add new things in empty places.
// Nothing here runs unless s47.townmap.Enable is 1 (default 0 = the town exactly as in 0.9.193); each place also has its own switch
// s47.townmap.Place.<place> (default 1 for new places, 0 for "caliche"). The map is never in the player's save.

// ---------------------------------------------------------------- the map (what the JSON says)

/** A map point. Y is the height when the map gives it (bHasY), else the ground's height there (filled by the loader). */
struct FS47MapPt
{
	double X = 0, Z = 0, Y = 0;
	bool bHasY = false;
	FVector2D XZ() const { return FVector2D(X, Z); }
	FVector V() const { return FVector(X, Y, Z); }   // three-style (x, y up, z)
};

struct FS47MapRoad
{
	FString Id, Kind = TEXT("gravel");              // Kind looks up styles.json "roads"
	double Width = 6, Shoulder = 1.5, Curb = 0.15;   // metres; Width is the driven surface, Shoulder each side
	double MaxGrade = 0.12;                          // rise over run the road tool may climb (map "max_grade", else the style's)
	TArray<FS47MapPt> Points;
	bool bSmooth = false;                            // Catmull-Rom (centripetal) through the points, else straight segments
	FString Joins;                                   // optional: the existing road it starts from ("highway", "old_road", "track"), informative
	// evaluated by the loader: the centreline every ~1 m, its arc length, and the ground height under it (or the given y, lerped)
	TArray<FVector2D> Line;
	TArray<double> S;
	TArray<double> GroundY;
	double Length = 0;
};

struct FS47MapLot
{
	FString Id, Surface = TEXT("gravel"), Road;      // Road: the road id the lot fronts on (may be empty)
	TArray<FVector2D> Polygon;                       // closed, last point != first
};

struct FS47MapTerrace
{
	FString Id, Wall = TEXT("adobe");
	TArray<FVector2D> Polygon;
	bool bTopAuto = true;                            // "top": "auto" = highest ground under the polygon + 0.05
	double Top = 0;                                  // the top when not auto (and after the loader: the resolved top either way)
	bool bRail = false;
};

struct FS47MapStair
{
	FString Id, FromOn, ToOn;                        // FromOn/ToOn: a road, lot or terrace id (or empty = the ground)
	FVector2D From = FVector2D::ZeroVector, To = FVector2D::ZeroVector;
	double Width = 1.4;
};

struct FS47MapOpening
{
	double At = 0, Width = 1.2;                      // At: arc length along the wall's points, metres to the opening's middle
	FString Kind = TEXT("gate");                     // gate (a door that opens), gap (always open), breach
};

struct FS47MapWall
{
	FString Id, Kind = TEXT("adobe"), On;            // On: optional level id the wall stands on (else the ground)
	TArray<FS47MapPt> Points;
	double Height = 1.6;
	bool bClosed = false;                            // a ring (yard wall all round)
	TArray<FS47MapOpening> Openings;
};

struct FS47MapDoor
{
	int32 Edge = 0;                                  // footprint edge Footprint[Edge] -> Footprint[Edge+1]
	double At = 0.5;                                 // 0..1 along the edge
	double Width = 1.0;
	FString Kind = TEXT("door");                     // door, back, cellar
};

struct FS47MapBuilding
{
	FString Id, Style = TEXT("adobe_flat"), Front, Grammar, Remodel, On;   // Front: road/lot id; On: level id it stands on (else its lot/ground)
	TArray<FVector2D> Footprint;
	int32 Floors = 1;
	TArray<FS47MapDoor> Doors;
	TArray<FString> Hides;
	FVector2D DoorPoint(int32 DoorIndex) const;       // the door's middle on its edge
	FVector2D DoorNormal(int32 DoorIndex) const;      // outward (for a counter-clockwise or clockwise footprint alike)
};

/** One entry of styles.json: numbers and strings by name (materials, modules, measures). */
struct FS47MapStyle
{
	FString Id, Group;                               // Group: "roads", "surfaces", "walls", "buildings"
	TMap<FString, double> Num;
	TMap<FString, FString> Str;
	double N(const TCHAR* Key, double Def) const { const double* V = Num.Find(Key); return V ? *V : Def; }
	FString T(const TCHAR* Key, const FString& Def = FString()) const { const FString* V = Str.Find(Key); return V ? *V : Def; }
};

struct FS47TownMapData
{
	int32 Version = 1;
	FString Place, Area = TEXT("road");              // Area: the walk area the place's zones go into
	TArray<FS47MapRoad> Roads;
	TArray<FS47MapLot> Lots;
	TArray<FS47MapTerrace> Terraces;
	TArray<FS47MapStair> Stairs;
	TArray<FS47MapWall> Walls;
	TArray<FS47MapBuilding> Buildings;
};

// ---------------------------------------------------------------- what the tools write (the shared plan)

/** An axis-aligned walk box the tool wants (strips of 1.5 m for slanted things); the walk tool puts it in ZonesMutable/CollidersMutable. */
struct FS47PlanBox
{
	FString Id, Owner;                               // Id "tm:<place>:<element>:<n>", Owner the element id
	double MinX = 0, MaxX = 0, MinZ = 0, MaxZ = 0;
	double MinY = -1e9, MaxY = 1e9;
	bool bEnabled = true;
};

/** A walking floor for AS47Props::AddFloor (Y0 at the low end, Y1 at the high end along Axis "x" or "z"; flat when equal). */
struct FS47PlanFloor
{
	FString Id, Owner, Axis = TEXT("x");
	double MinX = 0, MaxX = 0, MinZ = 0, MaxZ = 0, Y0 = 0, Y1 = 0;
};

/** A door, gate or opening: a way in or out. ColliderId is the plan box that shuts it (empty for an always-open gap). */
struct FS47PlanDoor
{
	FString Id, Owner, Kind, ColliderId;             // Owner: building or wall id; Kind door/back/gate/gap
	FVector2D At = FVector2D::ZeroVector, Out = FVector2D::ZeroVector;   // middle and outward normal
	double Y = 0, Width = 1;
	bool bExterior = true;
};

struct FS47PlanHide
{
	FString Id, Owner, Kind;                         // Kind: map (from "hides"), wall_corner, under_stair, gate
	FVector Pos = FVector::ZeroVector;               // three-style (x, y, z)
};

/** A link in the walk graph: from one element to another (stair from road to terrace, door from building to lot, ...). */
struct FS47PlanLink
{
	FString From, To, Via;                           // element ids; Via: the stair/door/opening id
};

/** A height profile along a road (written by the road tool; the loader fills the ground profile first). */
struct FS47RoadProfile
{
	TArray<double> S, Y;
};

/** A tool: Stage orders it (lower first), Name for the log. Fn returns false to mark the place FAIL (the place still continues). */
struct FS47TownTool
{
	int32 Stage = 0;
	FString Name;
	TFunction<bool(class FS47TownPlan&, AS47Web*)> Fn;
};

namespace S47TownMap
{
	/** The tools' fixed order. A lane registers its tool at one of these. */
	enum EStage : int32 { Road = 100, Lots = 200, Stairs = 300, Walls = 400, Facade = 500, Walk = 600 };
}

class SIGNAL47_API FS47TownPlan
{
public:
	FS47TownMapData Map;
	TMap<FString, FS47MapStyle> Styles;              // key "<group>/<id>", e.g. "walls/adobe"

	// ---- the query interface the tools code against ----
	const FS47MapRoad* FindRoad(const FString& Id) const;
	const FS47MapLot* FindLot(const FString& Id) const;
	const FS47MapTerrace* FindTerrace(const FString& Id) const;
	const FS47MapBuilding* FindBuilding(const FString& Id) const;
	const FS47MapStyle* Style(const FString& Group, const FString& Id) const;

	/** The road's height at arc length S (clamped to the ends): the road tool's profile when set, else the ground under the line. NaN if no such road. */
	double RoadY(const FString& RoadId, double S) const;
	/** The road's centreline point and unit tangent at arc length S (clamped). */
	FVector2D RoadAt(const FString& RoadId, double S, FVector2D* OutTangent = nullptr) const;
	/** Nearest point on the road's centreline: arc length and distance (Dist = +inf if no such road). */
	struct FNear { double S = 0, Dist = TNumericLimits<double>::Max(); };
	FNear RoadNearest(const FString& RoadId, double X, double Z) const;
	/** Half the road's full width (Width/2 + Shoulder + Curb): what a lot or stair must stand clear of or reach. */
	double RoadHalf(const FString& RoadId) const;

	/** The level a lot or terrace was set to (lots and terraces tool; the loader puts a terrace's resolved top in first). NaN if none. */
	double LevelY(const FString& LevelId) const;
	bool HasLevel(const FString& LevelId) const { return Levels.Contains(LevelId); }

	/** The height to stand at (x, z) on element Id: a road (RoadY at its nearest point), a lot or terrace (LevelY), else the ground. */
	double OnY(const FString& Id, double X, double Z) const;
	/** The ground's height (S47RoadTerrain::SurfaceY, or the test ground while self-tests run). */
	double GroundY(double X, double Z) const;

	// ---- the registration points the tools fill ----
	void SetRoadProfile(const FString& RoadId, const TArray<double>& S, const TArray<double>& Y);
	void SetLevel(const FString& LevelId, double Y);
	void AddZone(const FS47PlanBox& B) { Zones.Add(B); }
	void AddCollider(const FS47PlanBox& B) { Colliders.Add(B); }
	void AddFloor(const FS47PlanFloor& F) { Floors.Add(F); }
	void AddDoor(const FS47PlanDoor& D) { Doors.Add(D); }
	void AddHide(const FS47PlanHide& H) { Hides.Add(H); }
	void AddLink(const FS47PlanLink& L) { Links.Add(L); }
	/** Logs "S47 TOWNMAP FAIL: <place> <id> <why>" and keeps it in Fails (the walk tool's check and F10 "Check place" read them). */
	void Fail(const FString& Id, const FString& Why);
	void Note(const FString& Line) { Notes.Add(Line); }

	/** The next "tm:<place>:<element>:<n>" for this element (n counts from 0 per element). */
	FString WalkId(const FString& ElementId);

	TMap<FString, FS47RoadProfile> RoadProfiles;
	TMap<FString, double> Levels;
	TArray<FS47PlanBox> Zones, Colliders;
	TArray<FS47PlanFloor> Floors;
	TArray<FS47PlanDoor> Doors;
	TArray<FS47PlanHide> Hides;
	TArray<FS47PlanLink> Links;
	TArray<FString> Fails, Notes;
	TMap<FString, int32> IdCount;

	/** Test ground (self-tests only): when set, GroundY uses it instead of the real terrain. */
	TFunction<double(double, double)> TestGround;
};

namespace S47TownMap
{
	// ---- switches ----
	/** s47.townmap.Enable (default 0). */
	SIGNAL47_API bool Enabled();
	/** s47.townmap.Enable and s47.townmap.Place.<place>. */
	SIGNAL47_API bool PlaceEnabled(const FString& Place);

	// ---- tools register here (a static FRegistrar in each tool's .cpp) ----
	SIGNAL47_API void RegisterTool(int32 Stage, const FString& Name, TFunction<bool(FS47TownPlan&, AS47Web*)> Fn);
	SIGNAL47_API const TArray<FS47TownTool>& Tools();
	struct FRegistrar
	{
		FRegistrar(int32 Stage, const TCHAR* Name, TFunction<bool(FS47TownPlan&, AS47Web*)> Fn) { RegisterTool(Stage, Name, MoveTemp(Fn)); }
	};

	// ---- loading ----
	/** Config/TownMap/<file> under the project dir. */
	SIGNAL47_API FString ConfigPath(const FString& File);
	/** Parse a map's JSON text into Out (no evaluation). False and Err on a malformed map. */
	SIGNAL47_API bool ParseMap(const FString& Json, FS47TownMapData& Out, FString& Err);
	/** Parse styles.json text. */
	SIGNAL47_API bool ParseStyles(const FString& Json, TMap<FString, FS47MapStyle>& Out, FString& Err);
	/** Evaluate: road lines and arc lengths, ground heights for points without y, terrace tops, the ground road profiles. */
	SIGNAL47_API void Evaluate(FS47TownPlan& Plan);
	/** Load Config/TownMap/<place>.json and styles.json into Plan and evaluate it. */
	SIGNAL47_API bool LoadPlace(const FString& Place, FS47TownPlan& Plan, FString& Err);
	/** The map rules of Tools/townmap/check_map.py, in C++: each broken rule is a Plan.Fail. Returns the number of fails. */
	SIGNAL47_API int32 CheckMap(FS47TownPlan& Plan);

	// ---- running ----
	/** Load, check and run every tool for one place. Does nothing (returns nullptr) unless PlaceEnabled. The plan lives until Regen/End. */
	SIGNAL47_API FS47TownPlan* BuildPlace(AS47Web* Web, const FString& Place);
	/** The startup hook (one call in Freeform start after FS47TownSites::Begin): every place listed in Config/TownMap/places.json
	 *  (or every *.json but styles/places). Returns at once when s47.townmap.Enable is 0. */
	SIGNAL47_API void BeginAll(AS47Web* Web);
	/** The plan built for a place (nullptr if not built). */
	SIGNAL47_API FS47TownPlan* Plan(const FString& Place);
	SIGNAL47_API TArray<FString> BuiltPlaces();

	// ---- spline maths (shared by the loader and the tools) ----
	/** A polyline or a centripetal Catmull-Rom through Pts, sampled about every Step metres (the given points always on it). */
	SIGNAL47_API TArray<FVector2D> SampleLine(const TArray<FVector2D>& Pts, bool bSmooth, double Step = 1.0);
	/** Cumulative arc lengths of a polyline (S[0] = 0). */
	SIGNAL47_API TArray<double> ArcLengths(const TArray<FVector2D>& Line);
	/** Point and unit tangent at arc length S on a sampled line (clamped). */
	SIGNAL47_API FVector2D LineAt(const TArray<FVector2D>& Line, const TArray<double>& S, double At, FVector2D* OutTangent = nullptr);
	/** Nearest point on a polyline: arc length and distance. */
	SIGNAL47_API void LineNearest(const TArray<FVector2D>& Line, const TArray<double>& S, double X, double Z, double& OutS, double& OutDist);
	/** Linear lookup of Y at S in a profile (clamped). */
	SIGNAL47_API double ProfileAt(const TArray<double>& S, const TArray<double>& Y, double At);

	// ---- polygons ----
	SIGNAL47_API double SignedArea(const TArray<FVector2D>& Poly);
	SIGNAL47_API bool PointInPolygon(const TArray<FVector2D>& Poly, double X, double Z);
	SIGNAL47_API double DistToPolygonEdge(const TArray<FVector2D>& Poly, double X, double Z);
	SIGNAL47_API bool IsSimplePolygon(const TArray<FVector2D>& Poly);
	SIGNAL47_API FBox2D Bounds(const TArray<FVector2D>& Poly);

	// ---- rules shared with check_map.py ----
	inline constexpr double STEP_RISE = 0.18;        // stair step height
	inline constexpr int32 STEPS_PER_FLIGHT = 12;    // a landing after every 12th step
	inline constexpr double MAX_STAIR_DEG = 40.0;    // steeper fails
	inline constexpr double MIN_ROAD_W = 3.0, MAX_ROAD_W = 14.0;
	inline constexpr double MIN_STAIR_W = 0.9, MAX_STAIR_W = 4.0;
	inline constexpr double MIN_DOOR_W = 0.8;
	inline constexpr double DOOR_REACH = 6.0;        // a door's outside must be within this of a road edge, a lot or a terrace
	inline constexpr double STRIP = 1.5;             // slanted things become 1.5 m axis-aligned strips in the walk data

	/** Self-tests (loader, spline, map rules): false and the reasons in Errs. Also console s47.townmap.SelfTest and automation S47.TownMap.*. */
	SIGNAL47_API bool SelfTest(TArray<FString>& Errs);
}
