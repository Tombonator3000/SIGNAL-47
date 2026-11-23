#pragma once

#include "CoreMinimal.h"
#include "Templates/Function.h"
#include "UObject/WeakObjectPtrTemplates.h"

class AS47Web;
class FS47TownPlan;
class UActorComponent;
class UInstancedStaticMeshComponent;
class UMaterialInterface;
class UPrimitiveComponent;
class USceneComponent;
class UStaticMesh;

// PCG-CALICHE-20261123 (Docs/Design/World/PCG_Caliche/PLAN.md), the lots and terraces tool (stage S47TownMap::Lots, after the road).
// Lots: a flat pad over the polygon at the highest ground under it plus 3 cm, a lot decal on it in S47Lived's way (its gravel or old
// asphalt, dressed by S47Fab1116 / S47Fab1123 as Caliche's lots are) and a drive from the lot to its road (a ramp from the lot's level
// to the road's height at its edge, the same decal over it).
// Terraces: a top at "top": "auto" (the highest ground under the polygon + 5 cm: FILL ONLY, the tools never cut the baked land; a
// given top under the ground fails and is raised), a retaining wall from the top down into the ground, an optional rail where it falls
// more than half a metre. Each level is FS47TownPlan::SetLevel(id), read back with LevelY(id) by the stairs, walls and facades.
// Walk data: the top as flat floors in 0.5 m bands (FS47PlanFloor, and AS47Props::AddFloor in world terms, tag "tm:<place>:lots"),
// one zone round it in 1.5 m bands, colliders in short pieces just outside each edge that hold feet more than 35 cm under the level out
// (railed: every height), gaps where a stair of the map comes up, a hide at the foot of the highest wall, links lot -> road.
// Ids "tm:<place>:<element>:<n>" (FS47TownPlan::WalkId). Polygon offset is our own (GeometryCore is not in Signal47.Build.cs).
// Nothing with s47.townmap.Enable 0 (BuildPlace never runs a tool then); nothing in any save; no tick.
namespace S47TownLots
{
	inline constexpr double TERRACE_LIFT = 0.05;   // top: auto = highest ground + this
	inline constexpr double LOT_LIFT = 0.03;       // a lot's pad over its highest ground
	inline constexpr double HOLD_UNDER = 0.35;     // feet more than this under a level are held out at its edge
	inline constexpr double RAIL_DROP = 0.5;       // a terrace's rail only where its edge falls more than this
	inline constexpr double FLOOR_BAND = 0.5;      // the top's floors, bands this deep along z

	// ---- polygons (pure; x, z in three-metres) ----
	/** The signed area, positive counter-clockwise in (x, z) (x to the right, z up on the page). */
	SIGNAL47_API double Area(const TArray<FVector2D>& Poly);
	SIGNAL47_API FVector2D Centroid(const TArray<FVector2D>& Poly);
	SIGNAL47_API bool Inside(const TArray<FVector2D>& Poly, double X, double Z);
	/** The polygon moved D outward (negative: inward) along each edge's normal, mitred corners, a miter never longer than
	 *  MiterLimit * |D| (sharper corners are cut at that length along the bisector). Either winding; repeated points dropped. */
	SIGNAL47_API TArray<FVector2D> OffsetPolygon(const TArray<FVector2D>& Poly, double D, double MiterLimit = 4.0);
	/** Ear clipping of a simple polygon: index triples into Poly. False when it is not simple enough to clip. */
	SIGNAL47_API bool Triangulate(const TArray<FVector2D>& Poly, TArray<int32>& OutTris);
	/** The polygon as axis-aligned boxes: bands Band deep along z, each the polygon's span along x at the band's middle. */
	SIGNAL47_API void BandStrips(const TArray<FVector2D>& Poly, double Band, TArray<FBox2D>& Out);
	/** A line A->B as axis-aligned boxes Thick across, in pieces of at most S47TownMap::STRIP, shorter where it is slanted so
	 *  that no box stands more than about 0.25 m off the line. */
	SIGNAL47_API void EdgeStrips(const FVector2D& A, const FVector2D& B, double Thick, TArray<FBox2D>& Out);

	/** top: auto: the highest ground under the polygon (its corners, its edges every 0.5 m, inside every 0.5 m) plus Lift.
	 *  OutLow: the lowest ground found; OutHighAt: where the highest was. */
	SIGNAL47_API double TopAuto(const TArray<FVector2D>& Poly, TFunctionRef<double(double, double)> Ground, double Lift = TERRACE_LIFT, double* OutLow = nullptr, FVector2D* OutHighAt = nullptr);

	/** A lot's or terrace's level (FS47TownPlan::LevelY, which this tool sets): NaN when it has none. */
	SIGNAL47_API double LevelY(const FS47TownPlan& Plan, const FString& Id);

	/** The tool (registered at S47TownMap::Lots). Web null: walk data only (self-tests). */
	SIGNAL47_API bool Run(FS47TownPlan& Plan, AS47Web* Web);
	/** Polygon offset, triangulation, bands, top: auto and a small plan on test ground: lines "PASS townmap lots: ..." /
	 *  "FAIL townmap lots: ...". No meshes, no world, independent of s47.townmap.Enable. */
	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);

	// ---- drawing, shared with the stairs tool (game code; nothing editor-only) ----
	namespace Draw
	{
		/** A tool's drawing for one place: under the place's area group, what it drew the last time (Key) taken away first. */
		struct FKit
		{
			AS47Web* Web = nullptr;
			USceneComponent* Under = nullptr;
			int32 Root = -1;
			UStaticMesh* Cube = nullptr;
			UMaterialInterface* Lit = nullptr;
			FString Key;
			TMap<uint32, UMaterialInterface*> Mats;
			TMap<uint32, UInstancedStaticMeshComponent*> Boxes;
		};
		/** False (and nothing drawn) without a world, the area's group, the engine cube or the web's lit material. */
		SIGNAL47_API bool Begin(AS47Web* Web, const FString& Area, const FString& Key, FKit& Out);
		/** The web's lit opaque material in a colour (one per colour per kit). */
		SIGNAL47_API UMaterialInterface* Colour(FKit& K, uint32 Hex);
		/** A box of the engine cube: middle (three-metres, area-local), size in metres (along its yaw, across, up), yaw degrees
		 *  (three-style, from +x towards +z), pitch degrees (nose up). One instanced component per colour per kit. */
		SIGNAL47_API void Box(FKit& K, uint32 Hex, const FVector& Mid, const FVector& Size, double YawDeg, double PitchDeg = 0);
		/** A bar from A to B (three-metres), Thick metres square. */
		SIGNAL47_API void Bar(FKit& K, uint32 Hex, const FVector& A, const FVector& B, double Thick);
		/** A mesh built at run time (flat-shaded triangles in two sections). Positions three-metres, area-local. */
		struct FMesh
		{
			TArray<FVector> P, N;
			TArray<FVector2f> UV;
			TArray<uint32> Idx[2];
			/** One triangle in Section, its front facing N (three-style); the winding is put right for the engine. */
			void Tri(int32 Section, const FVector& A, const FVector& B, const FVector& C, const FVector2f& UA, const FVector2f& UB, const FVector2f& UC, const FVector& Normal);
			void Quad(int32 Section, const FVector& A, const FVector& B, const FVector& C, const FVector& D, const FVector2f& UA, const FVector2f& UB, const FVector2f& UC, const FVector2f& UD, const FVector& Normal);
		};
		SIGNAL47_API bool Mesh(FKit& K, const FString& Name, const FMesh& M, UMaterialInterface* M0, UMaterialInterface* M1);
		/** Into the area's group, registered, taken into the web, remembered under the kit's key. */
		SIGNAL47_API void Keep(FKit& K, USceneComponent* C, const FString& Name);
		/** Instanced boxes: their trees, once all are in. */
		SIGNAL47_API void Finish(FKit& K);
		/** A style's colour (styles.json "<group>/<id>": "colour" as "#rrggbb" or "0xrrggbb", or a number), else Def. */
		SIGNAL47_API uint32 StyleColour(const FS47TownPlan& Plan, const FString& Group, const FString& Id, const TCHAR* Key, uint32 Def);
	}
}
