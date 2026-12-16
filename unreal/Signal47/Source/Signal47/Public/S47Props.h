#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "S47Web.h"
#include "S47Props.generated.h"

class AS47Web;
class UStaticMesh;
class UStaticMeshComponent;
class USceneComponent;
class UPrimitiveComponent;
class FJsonObject;

// Unreal only (departs from the web version): the free models (Tools/freemodels, /Game/Free) and
// Tom's own Blender props placed in the exported world, from one data file per area under
// Config/Props/<area>.json. Positions are the web version's (three.js metres, y up); a yaw turns a
// model about y as three's rotation.y does. A prop can replace exported objects: their meshes are
// hidden from view but keep their collision, so the story's things to use stay where they were and
// answer as before, and the prop hangs under the first of them (it shows, moves and is used with
// it). Props that block get a collider in the walk (and the drive's obstacles where the leg reads
// them from the export). Exported meshes merged with others (a room's static parts) cannot be hidden
// one by one: a prop stands beside those, or over them where it covers them.
//
// The file's fields: area (whose ground and visibility), walk (the walk's key, default the area),
// leg (the drive leg whose obstacles get the colliders, if any), parent (a node path the props hang
// under; default the area's first root), props [ { id, model, at [x, y, z], yaw (degrees), scale,
// ground (true: y found by a trace down from 'at' + lift; 'at' y null: from high above), lift,
// collide, pad, replaces [paths], parent, when (a node path: shown only while it is), paper,
// local (true: 'at' and 'yaw' in the parent's own terms, no trace: the prop moves with a node the
// story moves, the deputy's car), swing { open (a node path: open while it is shown), hinge [x, z]
// (metres in the model: x forward, z to its right), deg }, beacon { on (a node path: lit while it
// is shown), bar [x0, x1, y0, y1, z0, z1] (the light bar's glass in the model, metres) },
// trace (false: the use trace passes through it to the exported things to use, as before it stood
// there), walk (its colliders' walk, if not the file's), trim (a model's name: the exported meshes it
// replaces swapped for the ones trim_web.py cut it out of), unblock [[minX, maxX, minZ, maxZ], ...]
// (exported colliders, world terms, taken away: the building is walked into now), zones [[x0, x1,
// z0, z1]] and floors [[x0, x1, z0, z1, y0, y1, axis]] (its inside walkable, at these heights over
// its pivot, a ramp along x or z from y0 to y1), door { use (the exported thing to use that opens
// it), hinge [x, z], deg, block [x0, x1, z0, z1] (its collider while shut) }, blocks [[x0, x1, z0, z1], ...] (colliders for the walk and the drive, metres in the
// model's own terms, turned and placed with it), lit { flood, slot (the flood set and slot whose
// width says whether it is lit: the town's canopy), suppress (that slot's own point light off: the
// prop's lights replace it), gain (its emissive materials' glow), flicker (the name a material's
// must hold to stutter like a failing tube), lights [ { at [x, y, z], face [x, y, z] (metres and the
// way it shines, in the model's terms), size [w, h], lumens, reach, color [r, g, b], shadow,
// flicker (its share of the stutter, 0..1) } ] } } ].
//
// Lit props (Tom, 23.10: the gas station in Caliche, its canopy's tubes and its sign lit at night):
// every emissive material of the prop dimmed with the flood slot, and a few rect lights of its own
// (the cold fluorescent pool under the canopy, the sign's faces), no more than the slot's lamp cost.
//
// The beacon (Tom, 23.10: the patrol car on the shoulder, its roof lights on and flashing): the bar's
// two halves as lenses of their own, red and blue, and one small spot light on each that turns as an
// old rotating beacon does (1.5 turns a second, the two halves half a turn apart) with a quick double
// flash on the lens as its beam comes round; no shadows, a short reach, two lights only. Unreal only.
UCLASS()
class SIGNAL47_API AS47Props : public AActor
{
	GENERATED_BODY()

public:
	AS47Props();
	virtual void Tick(float DeltaSeconds) override;

	/** Reads every Config/Props/<area>.json and places what they hold (AS47Web::BeginPlay, once). */
	void Build(AS47Web* InWeb);
	int32 PlacedCount() const { return Placed.Num(); }

	/** The data files read and checked without the world: each prop names a model the manifest
	 *  knows (when Content/Free is there), a place, and the files agree on their fields. */
	static bool SelfTest(TArray<FString>& Lines);

	/** -S47PropsAt=<area>:x;z;yaw;pitch (the yaw and pitch in radians, three's): 1.5 s after the
	 *  world is up the player stands there in that area (for before and after pictures). */
	static void TestPlace(class US47Main* M);

	/** The beacon at time T (seconds): each half's lens (0..1: its glow, 1 in the double flash) and
	 *  its light's turn (degrees about the bar's up axis). Half 0 is red, half 1 blue. */
	static void BeaconAt(double T, float Lens[2], float Turn[2]);

	/** A failing fluorescent tube at time T (seconds): about 1 with a faint hum, and every eleven
	 *  seconds a stutter of a little over half a second, dark and lit by turns. */
	static float TubeAt(double T);
	/** L-08 (s47.look.TubePhase): one lamp's tube at time T. The failing one is TubeAt itself; each of the
	 *  others hums on its own phase and rate with a faint slow pulse (never below 0.95, never above 1). */
	static float TubeLampAt(double T, bool bFailing, int32 LampIndex);

	/** A prop's door used (its "door" use id, S47Caliche's gasDoor): opened or shut. False when no
	 *  prop has that door (the exported thing answers as before). */
	static bool UseDoor(const FString& Use);
	static bool IsDoorOpen(const FString& Use);
	static void RebaseCountyDoors(const FVector& ShiftUE);
	/** A story-opened swing (a prop's "swing", by prop id: patrolCarDoor) shut by the player with
	 *  the use key. It eases closed and stays shut until the story hides its open node again. */
	static bool ShutSwing(const FString& PropId);
	static bool IsSwingOpen(const FString& PropId);
	/** Retarget the existing deputy car, story swing and beacon to inspected source parts. */
	/** LAMP-LIFT-20261125 (F10 "Lamps (lift)"): bForce lights every patrol car's bar whatever its story switch (false: as the story has
	 *  it); returns where the first car with a bar stands (Unreal), false when none is placed. */
	static bool ForceBeacons(bool bForce, FVector& OutCarUE);
	/** FX-LOOSE-20261125 (F10 "Sheriff's car lights"): the first patrol car with a bar: its body (the component the story moves with the
	 *  town's car node), the middle of the bar between its two lenses (Unreal; the body's place 1.5 m up when it has none), and whether the
	 *  body is drawn now. False when none is placed. */
	static bool PatrolBar(UStaticMeshComponent*& OutCar, FVector& OutBarUE, bool& bOutShown);
	static bool RetargetPatrolCar(UStaticMesh* Body,UStaticMesh* Door,const FVector& HingeThree);

	/** The floor a prop lays down there (its "floors": a building one walks into, its steps), NaN
	 *  where it has none (AS47Walker::FloorAt asks first). Three's world terms. */
	static double FloorAt(double X, double Z);
	/** SCHOOL-V2 stage 3: the same with the walker's present floor: where floors lie over one another (a basement under a ground floor,
	 *  a stair's flights), the first one the walker can be on from RefY (not over a metre up); the first of them when none is. */
	static double FloorAt(double X, double Z, double RefY);
	/** A placed prop by its id (Config/Props): its mesh and its node, for a system that uses it (FS47Tape: the recorder on the
	 *  desk by the array's PC). Null and -1: not placed. */
	static UStaticMeshComponent* PlacedMesh(const FString& Id);
	/** GAS-STATION-LIFT-01: how lit a lit prop is now (its "lit": the flood slot's power times the photocell, 0 when off, dark by day
	 *  or in a power cut); -1 when no lit prop has that id or it has not been stepped yet. */
	static float LitLevel(const FString& Id);
	/** Switch a fixture circuit independently of the physical mesh and the flood/time-of-day driver. */
	static bool SetLitPower(const FString& Id, bool bPowered);
	static void SetLitLampMask(const FString& Id, uint32 Off, bool bGlow);
	/** GAS-EXPOSURE-20261123: a lit prop's look over its file's values, kept until set again: its glowing materials' emissive times
	 *  Glow, and for each of its lamps what Lamp makes of the lamp's place and the way it shines (the model's own Unreal terms: cm and
	 *  a unit vector) and its file colour: a gain on its lumens and the colour it shines (both left as given: the file's). Glow 1 with
	 *  every lamp left as given is the file exactly. Drawn from the prop's next step; nothing is allocated. False when no lit prop has
	 *  that id. GAS-COOL-20261123: GlowTint, per channel over the emissive (and the file's emissive_tint); white is the file's. */
	static bool SetLitLook(const FString& Id, float Glow, const FLinearColor& GlowTint, TFunctionRef<void(const FVector& At, const FVector& Facing, const FLinearColor& FileColour, float& Gain, FLinearColor& Colour)> Lamp);
	static int32 PlacedNode(const FString& Id);
	/** A native building's own floor or ramp (S47EastWing); bFirst takes precedence over existing floors. */
	static void AddFloor(double MinX, double MaxX, double MinZ, double MaxZ, double Y0, double Y1, const FString& Axis, bool bFirst, const FString& Tag = FString());
	/** TOWN-REMODEL-20261118: a placed prop taken out of the world for good (the old 1420 AM station while the rebuilt one stands):
	 *  it and what hangs on it out of sight and out of the way of the eye, its blocks, zones and door out of the walk, its lamps gone.
	 *  Its floors stay (a native building's own, laid first, lie over them). Once for a prop. */
	static void RetireProp(const FString& Id);
	/** How many floors lie there with that tag (TOWN-REMODEL-20261118: whether a native building's floors survived a rebuild of the props). */
	static int32 FloorCount(const FString& Tag);
	/** Every floor laid down with that tag (a site seated again). */
	static void RemoveFloors(const FString& Tag);

private:
	struct FPlaced
	{
		FString Id;
		TWeakObjectPtr<UStaticMeshComponent> Comp;
		int32 Node = -1;  // its node (AdoptNode)
		int32 When = -1;  // shown only while this node is
		bool bPaper = false; // the printer's paper: follows room.printerPaper (ControlRoom.ts printerPaper)
		FTransform Rest;  // its own transform as placed (relative)
	};
	TArray<FPlaced> Placed;
	struct FSwing
	{
		TWeakObjectPtr<UStaticMeshComponent> Comp;
		int32 Open = -1;
		FVector Hinge = FVector::ZeroVector; // in the model's own Unreal terms (cm)
		float Deg = 55.f, K = 0.f;
		bool bShut = false; // shut by the player while its open node is still shown
		FTransform Rest;
	};
	TArray<FSwing> Swings;
	FSwing* SwingOf(const FString& PropId);
	struct FBeacon
	{
		TWeakObjectPtr<UStaticMeshComponent> Car;
		int32 On = -1;
		TWeakObjectPtr<UStaticMeshComponent> Lens[2];
		TWeakObjectPtr<class UMaterialInstanceDynamic> Mid[2];
		TWeakObjectPtr<class USpotLightComponent> Light[2];
		// LAMP-LIFT-20261125 (s47.look.LampLift): a soft halo on each lens and a low wash under each half, made the first time they are wanted
		TWeakObjectPtr<class UMaterialBillboardComponent> Halo[2];
		TWeakObjectPtr<class UMaterialInstanceDynamic> HaloMid[2];
		TWeakObjectPtr<class UPointLightComponent> Wash[2];
		bool bLit = false;
		double T = 0;
	};
	TArray<FBeacon> Beacons;
	struct FLit
	{
		FString Id; // the prop's id (LitLevel)
		TWeakObjectPtr<UStaticMeshComponent> Comp;
		int32 Node = -1, Set = -1, Slot = -1;
		float Gain = 1.f, K = -1.f;
		float GlowGain = 1.f; // SetLitLook's, over the file's
		FLinearColor GlowTint = FLinearColor::White; // SetLitLook's (GAS-COOL-20261123), per channel over the file's
		bool bDirty = false;  // SetLitLook changed a gain: the next step writes them all
		bool bPowered = true, bGlow = true;
		int32 FailingLamp = -1; // L-08: the flickering lamp whose starter fails (the others hum steadily), -1 none
		uint32 LampsOff = 0;
		double T = 0;
		struct FGlow { TWeakObjectPtr<class UMaterialInstanceDynamic> Mid; FLinearColor Factor = FLinearColor::Black; bool bFlicker = false; };
		TArray<FGlow> Glows;
		struct FLamp
		{
			TWeakObjectPtr<class URectLightComponent> Light;
			float Lumens = 0.f, Flicker = 0.f;
			float Gain = 1.f; // SetLitLook's, over the file's lumens
			FLinearColor FileColour = FLinearColor::White, Colour = FLinearColor::White; // the file's, and the one it shines now
		};
		TArray<FLamp> Lamps;
	};
	TArray<FLit> Lits;
	struct FDoor
	{
		TWeakObjectPtr<UStaticMeshComponent> Comp;
		FString Use, Walk;
		FVector Hinge = FVector::ZeroVector;
		float Deg = 95.f, K = 0.f;
		bool bOpen = false;
		FTransform Rest;
		FS47Rect Closed;
	};
	TArray<FDoor> Doors;
	struct FFloor { double MinX = 0, MaxX = 0, MinZ = 0, MaxZ = 0, Y0 = 0, Y1 = 0; FString Axis; FString Tag; };
	static TArray<FFloor> Floors;
	static TWeakObjectPtr<AS47Props> Instance;
	TSharedPtr<FJsonObject> Trims;
	void AddDoor(UStaticMeshComponent* C, const TSharedPtr<FJsonObject>& Door, const FString& Walk, const FTransform& T);
	void ApplyTrim(const FString& Model);
	// -S47PropsTour=<dir>[@name,name]: every file's views (or those named), one picture each, then the
	// game ends; with -S47PropsOff the same views without the props (the before pictures)
	struct FView { FString Name, Area, Car; double X = 0, Z = 0, Yaw = 0, Pitch = 0, Clock = -1; };
	TArray<FView> Views;
	FString TourDir;
	int32 TourStep = -1;
	bool bTourShot = false;
	double TourT = 0;
	void ReadViews(const TSharedPtr<FJsonObject>& File, const TArray<FString>& Only);
	// the walk's collider for a footprint (and the drive leg's obstacle); 1 when added
	int32 AddCollider(const FString& Walk, const FString& Leg, const FBox& UE, double Pad, const FString& Id);
	// rows (fences, poles with their wires) and scattered things (rocks, brush), instanced
	int32 BuildRows(const TSharedPtr<FJsonObject>& File, const FString& Name, const FString& Walk, const FString& Leg, const TArray<FString>& Areas, int32 Parent, int32& Count);
	int32 BuildScatter(const TSharedPtr<FJsonObject>& File, const FString& Name, const FString& Walk, const FString& Leg, const TArray<FString>& Areas, int32 Parent, int32& Count);
	class UInstancedStaticMeshComponent* Instanced(UStaticMesh* Mesh, int32 Parent, const FString& Id, bool bShadow);
	void Tour(float Dt);
	void AddSwing(UStaticMeshComponent* C, const TSharedPtr<FJsonObject>& Swing);
	void AddBeacon(UStaticMeshComponent* Car, const TSharedPtr<FJsonObject>& Beacon);
	void UpdateBeacon(FBeacon& B, float Dt);
	void LiftBeacon(FBeacon& B); // LAMP-LIFT-20261125
	void AddLit(UStaticMeshComponent* C, int32 Node, const TSharedPtr<FJsonObject>& Lit);
	void UpdateLit(FLit& L, float Dt);
	bool Shown(int32 Node) const;
	TWeakObjectPtr<AS47Web> Web;
	TMap<FString, FString> Assets; // model name and asset name -> asset path (Content/Free/free_models.json)
	TMap<FString, TSet<int32>> AreaNodes; // the manifest's areas: their nodes
	int32 PaperNode = -1;

	void LoadManifests();
	void BuildFile(const TSharedPtr<FJsonObject>& File, const FString& Name);
	UStaticMesh* MeshOf(const FString& Model) const;
	bool InArea(int32 Node, const TArray<FString>& Areas) const;
	bool Ground(const FVector& Three, double From, double To, const TArray<FString>& Areas, const TArray<UPrimitiveComponent*>& Ignore, double& OutY) const;
	void HideMeshes(int32 Node, TArray<UPrimitiveComponent*>& Hidden);
};
