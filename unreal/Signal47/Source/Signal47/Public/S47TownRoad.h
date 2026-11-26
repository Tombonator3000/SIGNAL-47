#pragma once

#include "CoreMinimal.h"
#include "S47GroundEdits.h"

class AS47Web;
class FS47TownPlan;
struct FS47PlanBox;

// PCG-CALICHE-20261123, the road tool (stage S47TownMap::Road; Docs/Design/World/PCG_Caliche/PLAN.md). For each road of a place's map it
//  - fits a height profile to the ground under the centreline with a maximum grade (a smoothed ground, then the g-Lipschitz middle of its
//    lower and upper envelopes, never more than CutMax under the ground, so the road fills and does not cut: the ground mesh is baked),
//    and hands it to the plan (FS47TownPlan::SetRoadProfile, read back by RoadY(id, s) and by the lots and stairs tools);
//  - builds a ribbon along the line as a runtime mesh by the method of S47RoadEdge (a grid of rows along the road and columns across it:
//    skirt, shoulder, the curb's foot, its top, the driven surface with a small crown), material from styles.json "roads/<kind>";
//  - gives S47GroundEdits level pads along the road (1 m of arc each, small bank; fill where the land is low, and levelled across the road, so a cross slope also cuts its high side) under the id "tm:<place>:<road>:pads", and keeps the road's footprint (half width + 1 m) bare of plants with S47GroundEdits::SetBare under "tm:<place>:<road>:bare";
//  - lays the road's walk zones as 1.5 m strips (S47TownMap::STRIP, as S47TownSites::Footprint does for turned parts) in the plan's Zones,
//    ids tm:<place>:<road>:<n>;
//  - keeps the road's edge polylines for the lots and stairs tools (Edges below).
// Nothing here touches S47RoadEdge, S47RoadTerrain or the highway. It only runs as a registered tool, so only with s47.townmap.Enable 1.
// Style "roads/<kind>" (styles.json): Str "material" (an asset path, optional), Str "surface" (asphalt, gravel, dirt; default the kind),
// Num "r","g","b" (tint, optional), "crown" (metres, optional), "bank" (the pad's soft bank, metres, optional).
namespace S47TownRoad
{
	// ---- pure parts (self-tested) ----
	struct FFitParams
	{
		double MaxGrade = 0.12;   // rise over run
		double Window = 10.0;     // metres each side the ground is averaged over (the road does not follow every bump)
		double CutMax = 0.10;     // the road is never lower than the ground by more than this: fill only
	};
	/** Heights along a road at arc lengths S (increasing) fitted to Ground: grade never over MaxGrade, never lower than Ground - CutMax. */
	SIGNAL47_API void FitProfile(const TArray<double>& S, const TArray<double>& Ground, const FFitParams& P, TArray<double>& OutY);
	/** The steepest grade of a profile (0 for fewer than two points). */
	SIGNAL47_API double MaxGradeOf(const TArray<double>& S, const TArray<double>& Y);

	struct FRibbonParams
	{
		double Width = 6, Shoulder = 1.5, Curb = 0.15;
		double Crown = 0.02;      // the middle of the driven surface above its edges
		double Skirt = 0.4;       // metres the ribbon runs on outwards, down under the ground
		FLinearColor Tint = FLinearColor(0.7f, 0.7f, 0.7f, 1.f);
		// T16-15 (s47.look.TownRoadEdge): the asphalt's edge darkened by tyres and fading into a low gravel kerb where it meets dirt; false = as before.
		bool bEdge2 = false, bAsphalt = false;
	};
	struct FRibbonVertex { FVector Pos; FVector2f UV; FLinearColor Color; };   // Pos three-style (x, y up, z), road-local metres
	struct FRibbon { TArray<FRibbonVertex> V; TArray<uint32> I; int32 Cols = 0, Rows = 0; };
	/** The columns across a road (left to right), the number of vertices in each row. */
	SIGNAL47_API int32 ColumnCount();
	/** A ribbon along Line (one row per point) at heights Y; Ground(x, z) is what the skirt goes down under. Triangles face up. */
	SIGNAL47_API void BuildRibbon(const TArray<FVector2D>& Line, const TArray<double>& Y, const FRibbonParams& P, TFunctionRef<double(double, double)> Ground, FRibbon& Out);

	/** The road's edges as polylines (one point per centreline point): the driven surface's two edges and the outer edge of shoulder and curb. */
	struct FEdgeLines { TArray<FVector2D> Left, Right, OuterLeft, OuterRight; };
	/** The across direction is N = (tz, -tx) for the tangent (tx, tz): Right is on +N, Left on -N (the ribbon's columns run along it). */
	SIGNAL47_API void EdgeLines(const TArray<FVector2D>& Line, double Width, double Shoulder, double Curb, FEdgeLines& Out);

	/** The axis-aligned strips (Strip metres wide across the road's main direction) that cover the road ribbon of half width Half. */
	SIGNAL47_API void StripBoxes(const TArray<FVector2D>& Line, double Half, double Strip, TArray<FBox2D>& Out);

	/** Level pads along the road at heights Y, only where the road is above the ground by more than MinFill (Ground at the middle and both edges). Step is metres of arc along Line (not points). */
	SIGNAL47_API void MakePads(const TArray<FVector2D>& Line, const TArray<double>& Y, double Half, double Step, double Bank, double MinFill,
		TFunctionRef<double(double, double)> Ground, TArray<S47GroundEdits::FPad>& Out);

	/** Rectangles of half width Half along the line, about Step metres of arc each (a chord's bend taken on the half width): ground to keep bare of plants. */
	SIGNAL47_API void BareRects(const TArray<FVector2D>& Line, double Half, double Step, TArray<S47GroundEdits::FRect>& Out);

	// ---- the tool ----
	/** The tool, as registered at S47TownMap::Road. Web may be null (no mesh and no ground pads are made: for tests). */
	SIGNAL47_API bool Run(FS47TownPlan& Plan, AS47Web* Web);
	/** PCG-LOOK2-20261124: a place built again must read the land as its first build did. The loader (S47TownMap Evaluate) samples
	 *  GroundY for the roads' profiles and the terraces' tops, and that ground includes the place's own road pads from the last build,
	 *  so each rebuild fitted to the last one's pads and drifted (195, 192, 190 pads). LiftPads takes the place's pads off the land
	 *  (they are kept; the road tool sets them anew when it runs) and returns how many; RestorePads puts them back when the place is
	 *  then not built after all (a load error, a strict map). Both do nothing for a place the road tool has not built. */
	SIGNAL47_API int32 LiftPads(const FString& Place);
	SIGNAL47_API void RestorePads(const FString& Place);
	/** The road's edge polylines of a place (nullptr if the road was not built). Valid until the place is built again. */
	SIGNAL47_API const FEdgeLines* Edges(const FString& Place, const FString& RoadId);

	/** Console s47.townroad.SelfTest and automation S47.TownMap.Road: false and the reasons in Errs. */
	SIGNAL47_API bool SelfTest(TArray<FString>& Errs);
}
