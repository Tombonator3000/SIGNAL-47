#pragma once
#include "CoreMinimal.h"

class AS47Web;
class UObject;
class UPrimitiveComponent;
class USceneComponent;

// MEGAPLANTS-20261123 (USE_PLAN section 3, scratch-bm/fab-20261123): Tom's three Megascans Megaplants, added by him through the editor's
// Fab plugin (Greasewood, Dry Common Reed, Utah Juniper). Licensed: never in Git (Content/Fab, Content/Megascans and Content/Licensed are
// ignored). Fab's import paths vary (/Game/Fab/Megascans/Plants/<name>_<id>/<tier>, or a pack's own /Game/<top folder>), so the plants are
// looked up once, by name, in the asset registry under /Game/Fab, /Game/Megascans and /Game/Licensed/Megaplants20261123 (where Claude moves
// them afterwards); a branch, leaf or part of a plant is not a plant. What was found is logged once ("S47: Megaplants: ..."). Where each
// stands, with the code that was there (no new system):
//  - Greasewood: a variant of FS47Flora's creosote (as EnsureCreosote's models). In the ring round the playa east of the Baca lease
//    (S47Fab1123::Playa) and round the arroyo below the old mine and the west wash (land:wash_mine, land:wash_west) a share of the
//    creosote copies nearer the eye than GreaseReachM stand in greasewood instead (GreasewoodShare): the same cells, places and sizes.
//  - Dry Common Reed: two fixed clumps beside the stock tank on the old grade and one past the trough, outside the churned mud
//    (FS47TruckCare's patches, ReedClearM): the mud the truck sinks in stays in sight; the sides toward the highway and the grade stay open.
//  - Utah Juniper: a few dozen on the range's foot beside S47TerrainOwned's rocks, on ground nobody climbs, and four by the windmill.
// Every plant on its ground is off the ways, the lots and a site's bare ground (S47GroundCover::RoadCover), with no collision: routes and
// hiding places stay as they were. Nanite only (a mesh without Nanite data is refused), no navigation, no ray tracing, no distance field,
// culled by distance (a cap on the greasewood), its world position offset off past WpoM and its shadow not invalidated by the sway. A
// Dynamic Wind plant that comes only as a skeletal mesh is drawn as instanced skinned meshes when its wind data is there. Low graphics
// keep the old plants.
// s47.look.Megaplants: 0 (default, until the GPU cost is measured: USE_PLAN 3.6) none of it, as before, and nothing of it is loaded; 1 all
// of it, where the plant is in the build. At once, either way. -S47MegaplantsOff: not even looked up. The star sky is not touched.
namespace S47Megaplants
{
	enum class EPlant : uint8 { Greasewood, Reed, Juniper, Count };
	SIGNAL47_API const TCHAR* Title(EPlant Plant);
	/** Where Fab's imports are looked for, and where Claude moves them (Count: 3). */
	SIGNAL47_API int32 RootCount();
	SIGNAL47_API const TCHAR* Root(int32 Index);
	/** Whether an asset of this name is one of the plant's variants (pure: Shrub_Greasewood_01_A is, Shrub_Greasewood_01_Branches is not). */
	SIGNAL47_API bool NameIs(EPlant Plant, const FString& AssetName);

	/** -S47MegaplantsOff. */
	SIGNAL47_API bool Off();
	/** Not Off and s47.look.Megaplants 1. Cheap: asked every frame. */
	SIGNAL47_API bool On();
	/** The graphics tier of this frame (FS47Flora::Follow): Low keeps the old plants. */
	SIGNAL47_API void NoteLow(bool bLow);
	SIGNAL47_API bool Low();

	/** How many of the plant's variants the asset registry has under the roots (searched once, when it has finished loading; 0 before). */
	SIGNAL47_API int32 Found(EPlant Plant);
	/** Load the plant's variants (once; only when asked, so never with s47.look.Megaplants 0) and check each is whole: >0 the variants
	 *  ready, 0 none (not in the build, or every one refused, logged), -1 not yet (the registry is loading or a mesh is still compiling:
	 *  ask again later; it tries at most every 2 s). */
	SIGNAL47_API int32 Prepare(EPlant Plant);

	/** The sway (world position offset) is off past this far, metres (USE_PLAN 3.6: 30-50 m). */
	inline constexpr double WpoM = 40;

	/** One plant's components, one to a ready variant (instanced static meshes, or instanced skinned meshes for a skeletal plant). */
	struct SIGNAL47_API FSet
	{
		EPlant Plant = EPlant::Count;
		TArray<TWeakObjectPtr<UPrimitiveComponent>> Parts;
		/** Each variant's scale for the plant's own size at 1 (greasewood: a creosote copy's 1.4 m; the others their scanned size). */
		TArray<double> Unit;
		int32 Num() const { return Parts.Num(); }
		/** Replace variant V's instances (in its component's terms). Instances change only here. */
		void Put(int32 V, const TArray<FTransform>& Local);
		void Clear();
		/** Shown or hidden (no change, no call). */
		void Show(bool bShown);
		int32 Instances() const;
	private:
		TArray<int32> Zeros;   // (instanced skinned meshes: each instance's animation, all 0)
	};
	/** The plant's components under Attach at Relative, owned by Outer, drawn to CullM. False (Out empty) without a ready variant. */
	SIGNAL47_API bool Make(EPlant Plant, UObject* Outer, USceneComponent* Attach, const FTransform& Relative, double CullM, FSet& Out);

	// ---- the greasewood, in FS47Flora's creosote (road-local metres: the road's and SARO's patches are in the road's terms) ----
	inline constexpr double GreaseReachM = 180;   // only the creosote copies this near the eye of a fill
	inline constexpr int32 GreaseCap = 900;       // at most this many in a patch
	/** The share of the creosote at a road-local point that stands in greasewood: 0 nearly everywhere, up to .85 on the playa's rim and
	 *  .7 round the arroyo (pure). */
	SIGNAL47_API double GreasewoodShare(double RoadX, double RoadZ);
	/** A patch's greasewood components, for the report (held weakly). */
	SIGNAL47_API void NoteGreaseSet(const TSharedPtr<FSet>& Set);

	// ---- the reeds and the junipers, on the shared highway landscape (road-local metres) ----
	/** A spot: where, the turn (degrees), the size against the plant's own and which variant (0-1, of those ready). */
	struct FSpot { double X = 0, Z = 0, Yaw = 0, Scale = 1, Pick = 0; };
	/** A rock S47TerrainOwned stood on the range's foot: its road-local foot, its half-width, whether it is one of the big ones. */
	struct FFoot { double X = 0, Z = 0, Radius = 0; bool bBig = false; };
	/** How far from the tank's and the trough's middles no reed stands (the outermost mud patch FS47TruckCare::ShowMud lays and a metre). */
	inline constexpr double ReedClearM[2] = { 15, 12.8 };
	/** The reeds' spots by the tank (Waters[0]) and the trough (Waters[1]); Free: whether a plant may stand at a road-local point (pure). */
	SIGNAL47_API void ReedSpots(const FVector2D Waters[2], TFunctionRef<bool(double, double)> Free, TArray<FSpot>& Out);
	/** The junipers' spots beside the rocks of the range's foot (at most FootJunipers) and, with Windmill, four by it; Free(x, z, bFoot) (pure). */
	inline constexpr int32 FootJunipers = 40;
	SIGNAL47_API void JuniperSpots(const TArray<FFoot>& Feet, const FVector2D* Windmill, TFunctionRef<bool(double, double, bool)> Free, TArray<FSpot>& Out);
	/** S47TerrainOwned has stood its rocks on the range's foot (once a world): the junipers go beside them. */
	SIGNAL47_API void NoteFoot(AS47Web* W, const TArray<FFoot>& Feet);
	/** Every frame from S47TerrainOwned::Reconcile while Freeform's land is on; bLand: the land is shown (outside, the range in sight). Built
	 *  the first time it is wanted, then only shown and hidden. No allocation per frame. */
	SIGNAL47_API void Reconcile(AS47Web* W, bool bLand);

	SIGNAL47_API void Report(TArray<FString>& Lines);
	/** Passes with no plant in the build. */
	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
