#pragma once
#include "CoreMinimal.h"

class AActor;
class AS47Web;
class UStaticMesh;
class UStaticMeshComponent;
class USceneComponent;
class ULocalLightComponent;
class UMaterialInterface;
class UPrimitiveComponent;

// BACKROOMS-3A-20261208 (Tom 8 Dec after d319: "tomme kjedelige rom", the red light floating, the extinguisher we have real models of,
// "vegg med skeiv textur"; ~/scratch-bm/play-20261208 PLAN.md wave 3A: code and config only, assets already in the project).
// Every mode (Tom 8 Dec: models and look are the same in Freeform/SARO, Dead Air County, County Desk, Invasion and Night Shift; only gameplay
// differs): FS47MidnightBackrooms dresses its rooms wherever it is built, and the switches below are the only off switch.
// Two switches under the master, each times s47.look.GasModels as the other model switches, live, default 1; 0 = d319 exactly:
//   s47.look.GasModels.Backroom   the back rooms' light (tube-sized downward sources at the station's density instead of bare point
//                                 lights), the modelled tube fixture (S47CalicheLift tubes), real shelving, extinguishers on brackets,
//                                 cartons, a hand truck, a calendar, conduit and joists, the wall pack over the receiving door, the
//                                 shop's cleaner fridge and the back rooms' cube faces tiled at the station's own texture spans.
//   s47.look.GasModels.Emergency  the five battery emergency lights as wall units (housing, two heads with lenses, charge lamp, conduit)
//                                 instead of five bare red cubes in the air; the same red cones at a power cut.
// A swap is a pair of sets: the old parts are hidden in game (their collision and S47CalicheLift's HiddenOldTag kept, so sight, shots and
// prompts stop where they did), the new parts have no collision. A new part whose asset is absent is simply not made, and then its old
// parts stay. Walk blocks of a swapped group are enabled with the side that shows.
namespace S47MidnightDressing
{
	// MODELS5 (8 Dec, wave 5): Lockers (the staff room's row of ten, green, with the hero hide unit; the workshop's bank, blue),
	// TimeClock (the punch clock, its hands, lever and card, the card racks) and Janitor (the closet's floor sink, shelf and bottles, the
	// tool rack, mop, broom and wet-floor sign) swap code cubes the same way (s47.look.GasModels.Lockers, .TimeClock, .Janitor)
	enum class EPart : uint8 { Backroom, Emergency, Lockers, TimeClock, Janitor, Count };
	const TCHAR* Name(EPart P);
	/** master x switch, clamped, swap at half (S47CalicheLift::StrengthOf, OnAt) */
	bool Wanted(EPart P);
	/** LooksDev: the part's own switch on or off; returns whether it is now on */
	bool Toggle(EPart P);
	/** s47.look.BackroomLumens: a trim on the new back-room lights (1: the numbers below) */
	float LumenScale();

	/** A mesh by package path, null when absent (bought, not in this copy). An editor build finishes its compilation first. Never warns. */
	UStaticMesh* Mesh(const TCHAR* Package);
	/** MODELS5 review: the closet's string mop hung on the tool rack's middle clip (janitor_kit.json SM_CalicheLift_JK_Mop: pivot
	 *  7967.28, floor, 2066.191 three metres, yaw 0), a look part for every mode: a registered movable component on Owner (no collision),
	 *  null when not imported. The caller owns it (destroys it with its room) and hides it while a carryable mop hangs there (Night
	 *  Shift's) or the closet's modelled side is off (.Janitor). */
	class UStaticMeshComponent* MakeRackMop(class AActor* Owner, double ShopFloor);

	// ---- placing by bounds (pure parts testable) ----
	/** Three metres: X east, Y up, Z north. */
	struct FBox3 { double X0 = 0, X1 = 0, Y0 = 0, Y1 = 0, Z0 = 0, Z1 = 0; };
	/** Native: scale 1 (own assets of known size); Fit: one uniform scale so the mesh fits the box; Stretch: each axis to the box. */
	enum class EFit : uint8 { Native, Fit, Stretch };
	/** The Unreal yaw that turns a mesh's front (+Y Unreal at yaw 0, three +Z: the project's Blender -Y fronts and the Cosmos +Y
	 *  fronts alike) toward (Dx, Dz) in three metres */
	double YawFor(double Dx, double Dz);
	/** Where the pivot goes (Unreal cm) and the scale, for a mesh whose bounds at scale 1, already turned, are Local (Unreal cm about
	 *  the pivot): bottom on the box's floor, centred across, its back against the box's back side (the side away from Dx, Dz) */
	bool FitInto(const FBox& Local, const FBox3& Target, double Dx, double Dz, EFit Fit, FVector& Scale, FVector& Pivot);
	/** A static mesh component on Owner placed by FitInto; no collision. Null when the mesh is null. */
	UStaticMeshComponent* Place(AActor* Owner, UStaticMesh* Mesh, const FBox3& Target, double Dx, double Dz, EFit Fit, double Turn = 0.0);

	// ---- the light budget (pure) ----
	/** The shop's own density: town.json gasInsideTubes' seven downward tubes in the shop (972 lm) x gas_look.json exposure.lamps 0.6,
	 *  over the shop's floor (9.6 x 11.58 m): 5.25 lm/m2, all of it downward (rect lights with barn doors). */
	double ShopLumensPerM2();
	/** A back room's lumens per tube: the shop's density x 0.8 (cream block and tile reflect more than the shop's dark panelling) x the
	 *  room's floor over its tubes, at least 30 */
	float RoomLumens(double FloorM2, int32 Tubes);

	// ---- surfaces (pure) ----
	/** The UV scale and offset (glTF OffsetScale: offset u, v, scale u, v) that tiles a cube of SizeM (Unreal axes, metres) at MinM
	 *  (its lower corner, Unreal metres) with Tom's texture span TileM: a slab (thinnest up) across its two plan axes, a wall along its
	 *  longer plan axis and up */
	FVector4 CubeTiling(const FVector& SizeM, const FVector& MinM, double TileM);
	/** Tom's texture span for a station material (gs_tex.py, gs_interior.py; 0: not tiled) */
	double TileSpan(const TCHAR* Material);

	// ---- the back rooms' dressing as data (pure: the self-test checks it against the routes) ----
	enum class ERoomId : uint8 { Stock, Janitor, Hall, Parts, Bay, Yard };
	struct FItem
	{
		const TCHAR* Id;
		const TCHAR* Package;           // the mesh (own in Git, or bought: absent in some copies)
		const TCHAR* Fallback;          // another mesh if that one is absent (may be null)
		FBox3 Box;                      // where it may stand (three metres)
		double Dx, Dz;                  // its front faces this way
		EFit Fit;
		double Turn;                    // a few degrees off square, so a stack does not look stamped
		bool bBlock;                    // a walk block on its box
		int32 On;                       // stands on the top of this earlier item (index), -1 on its own Y0
		ERoomId Room;
	};
	TConstArrayView<FItem> BackroomItems();
	/** A route's clear width kept (metres) and what the dressing would need to block it. */
	struct FRoute { const TCHAR* Name; FVector2D A, B; double Needed; };
	TConstArrayView<FRoute> KeptRoutes();
	/** The clear width across a route kept by the floor items of its room: between the nearest item box (or the route's walls, or a
	 *  fixed obstacle as today, the stock rack's front) on each side of its centre line, along its length (pure) */
	double ClearWidth(const FRoute& R);

	// ---- a swap: old parts against new ----
	class FSwap
	{
	public:
		explicit FSwap(EPart InPart) : Part(InPart) {}
		~FSwap();
		FSwap(const FSwap&) = delete;
		FSwap& operator=(const FSwap&) = delete;
		/** Begin on a web (walk blocks live in its area); registers for StepAll */
		void Begin(AS47Web* InWeb, const TCHAR* InArea);
		int32 Group();
		/** An old part, hidden while the group's new parts show. bKeepCollision: it still stops sight, shots and prompts there (the new
		 *  part stands in its place); false: it is moved out of the way (its collision off while hidden: the new part stands elsewhere) */
		void Old(int32 G, USceneComponent* C, bool bKeepCollision = true);
		void New(int32 G, USceneComponent* C);
		/** A2: a new part that stops sight, shots and prompts as the old solid parts did: its collision as it is now (the caller set the
		 *  station's responses) only while the new side shows, none while it is hidden (the mirror of Old's bKeepCollision false) */
		void NewSolid(int32 G, UPrimitiveComponent* C);
		void OldRect(int32 G, const FString& Id);
		void NewRect(int32 G, const FString& Id);
		/** A new light, its lumens trimmed live by LumenScale */
		void NewLight(int32 G, ULocalLightComponent* L, float BaseLumens);
		/** A surface: the material while the part shows and the old one otherwise */
		void Surface(int32 G, UPrimitiveComponent* C, int32 Slot, UMaterialInterface* OldMaterial, UMaterialInterface* NewMaterial);
		/** Every frame: applies the switch when it changed, and the lumen trim */
		void Step();
		/** Everything back as it was before Begin (the new parts are the caller's to destroy); unregisters */
		void End();
		bool Shows() const { return Applied == 1; }
		EPart Kind() const { return Part; }
		int32 ReadyGroups() const;
		int32 NewParts() const;
	private:
		struct FGroup
		{
			TArray<TWeakObjectPtr<USceneComponent>> Olds, News;
			struct FDrop { TWeakObjectPtr<UPrimitiveComponent> C; uint8 Was = 0; };
			TArray<FDrop> Drops; // (old parts whose collision goes while hidden; Was: their ECollisionEnabled)
			TArray<FDrop> Solids; // (A2: new parts whose collision is there only while they show)
			TArray<FString> OldRects, NewRects;
			struct FSurf { TWeakObjectPtr<UPrimitiveComponent> C; int32 Slot = 0; TWeakObjectPtr<UMaterialInterface> Was, Now; };
			TArray<FSurf> Surfs;
			bool Ready() const { return News.Num() > 0 || Surfs.Num() > 0 || NewRects.Num() > 0; }
		};
		struct FLight { TWeakObjectPtr<ULocalLightComponent> L; float Base = 0.f; };
		void Apply(bool bOn);
		EPart Part;
		TArray<FGroup> Groups;
		TArray<FLight> Lights;
		TWeakObjectPtr<AS47Web> Web;
		FString Area;
		int8 Applied = -1;
		float LumensApplied = -1.f;
		bool bRegistered = false;
	};
	/** Steps every live swap (called once a frame from the back rooms' step) */
	void StepAll();
	/** INT-D321 (S47OneStation's per-mode check): the live swaps of a part that have new parts (made: the meshes are here), and how many of
	 *  them show now */
	int32 LiveSwaps(EPart P, int32& Showing);

	bool SelfTest(TArray<FString>& Lines);
}
