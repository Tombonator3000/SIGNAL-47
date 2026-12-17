#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "S47Obj.h"
#include "S47Glow.h"
#include "S47Graphics.h"
#include "S47TubeFlicker.h"
#include "S47Web.generated.h"

struct FPostProcessSettings;
class UStaticMeshComponent;
class UInstancedStaticMeshComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class USpotLightComponent;
class URectLightComponent;
class UDirectionalLightComponent;
class USkyLightComponent;
class UTextureRenderTarget2D;
class UTexture2D;
class ULightComponent;
class ULocalLightComponent;
class UPrimitiveComponent;
class FS47SaroArrival;
class FS47SaroSite;
class FS47FleetParked;
class FS47TownBuildings;
class FS47CalicheHomes;
class FJsonObject;
class FS47MotelV2;
class FS47RouteNature;
struct FS47HighwayRanch;
struct FS47FreeformTerrainState;
// (METAHUMAN-OUT-20261124: FS47RadioWoman, the radio woman's MetaHuman bake prototype, is gone)

// A walkable rectangle or a collider, in the web version's terms (metres, x and z).
struct FS47Rect { double MinX = 0, MaxX = 0, MinZ = 0, MaxZ = 0; FString Id; bool bEnabled = true; double MinY = -1e9, MaxY = 1e9; }; // MinY, MaxY (SCHOOL-V2, 12 November): the heights of the walker's feet a collider holds at (a rail on the floor above, not on the flight under it); every height by default

// One node of the web scene: its three.js local matrix (kept as position, quaternion and
// scale so the story can move it as the web version does), and the component that draws it.
struct FS47WebNode
{
	int32 Parent = -1;
	FString Name;
	double Local[16];
	FVector P = FVector::ZeroVector, S = FVector::OneVector;
	FQuat Q = FQuat::Identity;
	bool bVis = true;
	int32 Geo = -1;
	int32 GeoB = -1; // a pair of flora kinds in one mesh: the second kind's shape (export.js pairGeo)
	TArray<int32> Mats;
	TArray<int32> Children;
	TWeakObjectPtr<USceneComponent> Comp;
	bool bInstanced = false;
	int32 Root = -1; // the top-level node it hangs under
};

struct FS47WebItem { FString Id; int32 Node = -1; double Range = 2.4; bool bLook = false; FVector Min, Max; bool bBox = false; };

// The web version's whole world, rebuilt from its own scene (Tools/webexport): every node, mesh,
// material, texture, light, floodlight, glow point, door, antenna, interactable thing and walk
// zone, in the same places. AS47Story drives the moving parts through the setters below, which
// do what the web version's ControlRoom, Exterior and Doors do.
namespace S47Web { bool SharedManifestOn(); void StartEarlyManifest(); void EndEarlyManifest(); } struct FS47NightLightsState; // LAG-STARTUP-20261126 (s47.startup.SharedManifest); LIGHT-ROOMS-20261203 (S47NightLights.cpp)

UCLASS()
class SIGNAL47_API AS47Web : public AActor
{
	GENERATED_BODY()

public:
	// the fog again now (a developer event changed it); the density the native fog has after it, or -1
	float RefreshFog();
	AS47Web();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	bool IsLoaded() const { return bLoaded; }
	// LAG-STARTUP-20261126 (s47.startup.SharedManifest 1): the web manifest (Content/WebData/manifest.json, 9.5 MB) as Load parsed it, for
	// the startup's other readers (the KELVORA sets, the SARO door detail) instead of their own read and parse of the same file; read only.
	// Null with the switch at 0 (each reads and parses it as before) and after ReleaseManifest (S47Startup::Prepare, the end of the first frame).
	TSharedPtr<class FJsonObject> SharedManifest() const { return WebManifest; }
	void ReleaseManifest() { WebManifest.Reset(); }
	void SetLightingQuality(const FString& Quality);
	void ApplyGraphicsSettings(const FS47GraphicsSettings& Settings);
	const FS47GraphicsSettings& GetGraphicsSettings() const { return Graphics; }
	const FPostProcessSettings* GetGraphicsPostProcess() const;
	TSharedPtr<FJsonObject> GraphicsReadback() const;
	float ExteriorDaylightMask(int32 Set, int32 Slot) const;
	void SetSkyLighting(float Daylight, const FVector& SunDirection, float Sun, float Flash, float Evening = 0.f, float Twilight = 0.f); void SetMoonLight(float K) { SkyMoon = FMath::Clamp(K, .2f, 2.5f); }
	/** MOON-20261108: the moon's light on the land now, as SetMoonLight was last given it (1 a half moon; the night as tuned off Freeform). */
	float MoonLightNow() const { return SkyMoon; }
	/** Rendering only: where the sun is under the horizon at dusk (west) or dawn (east), in degrees, for the colour and direction of the twilight. */
	void SetTwilightSun(bool bWest, float DepthDeg) { bTwilightWest = bWest; TwilightDepth = DepthDeg; }
	/** SKY.md: the volumetric cloud layer. Cover/cirrus 0..1 from the clock; clear directions (three's
	 *  world terms, w = strength) keep story beats in open sky; Flash/FlashDir light them from inside. */
	void SetClouds(float Cover, float Cirrus, const FVector4& Clear0, const FVector4& Clear1, float Flash, const FVector& FlashDir, double Time, float PureSkyWeight = 0.f, float FinaleWeatherWeight = 1.f);
	float CloudCoverNow() const { return CloudCover; }
	// Conservative CPU weather check for actually seen distant Freeform lights.
	bool CloudSightClear(const FVector& EyeUE, const FVector& TargetUE) const;
	bool CloudsActive() const;
	void SuppressFloodLight(int32 Set, int32 Index);
	float LightIntensity(const FString& Uuid) const;
	void SetLightIntensity(const FString& Uuid, float Value);
	int32 PartCount() const { return Nodes.Num(); }
	FString Summary() const;

	// ---------- the scene by the TypeScript code's paths (S47Obj.h) ----------
	FS47Obj Obj(const FString& Path);                 // "room.objs.mug"; invalid when unknown
	FS47Obj ObjAt(int32 Node) { return FS47Obj(this, Node); }
	FS47Light Light(const FString& PathOrUuid);
	FS47Mat Material(const FString& Path);            // a material handle ("yard.m.screen")
	FVector Vec(const FString& Path, const FVector& Default = FVector::ZeroVector) const; // a Vector3 the code holds
	FS47Area Rect(const FString& Path) const;         // a {minX, maxX, minZ, maxZ} the code holds
	FS47Pose Pose(const FString& Path) const;         // an {x, z, yaw} the code holds (an anchor)
	// MESA-DINER-V2-20261119: moves an anchor the export has (false when it has none); for a rebuilt place whose old spot is furniture now
	bool SetPose(const FString& Path, const FS47Pose& P) { FS47Pose* Q = HandlePoses.Find(Path); if (!Q || !P.bValid) return false; *Q = P; return true; }
	bool HasPath(const FString& Path) const;
	bool MesaDinerReady() const { return bMesaDinerReady; }
	// MESA-DINER-V2: V2 is in this world (the only diner since REFACTOR-C-20261119; not when a part is missing or with -S47LegacyMesaDiner).
	bool MesaDinerV2() const { return bMesaDinerV2; }
	bool HighwayLandscapeReady() const { return HighwayLandscapeRoot.IsValid(); }
	bool IsHighwayShared(int32 InNode) const { return HighwaySharedNodes.Contains(InNode); }
	TSharedPtr<FS47FreeformTerrainState> FreeformTerrain;   // S47FreeformTerrain: Freeform's rolling land, once it is asked for
	FVector HighwayMapEye(const FVector& ThreeEye) const;
	bool AuditHighwayLandscape(TArray<FString>& Lines) const;
	bool AuditHighwayRanch(TArray<FString>& Lines) const;
	void ReconcileFarmRanch(bool bFreeform);
	bool AuditSaroArrival(TArray<FString>& Lines) const;
	bool HasBakedSublevel(const TCHAR* SublevelName) const;
	bool HasBakedTerrainRoads() const { return bTerrainRoadsBaked; }
	bool HasBakedOutposts() const { return bOutpostsBaked; }
	const FString& AreaName() const { return CurrentArea; }
	bool IsDetachedBakedTerrainNode(int32 InNode) const { return DetachedBakedTerrainNodes.Contains(InNode); }
	bool IsDetachedBakedOutpostsNode(int32 InNode) const { return DetachedBakedOutpostsNodes.Contains(InNode); }
	void CollectLoadedTerrainRoadsLevels(TArray<class ULevel*>& OutLevels, bool bVisibleOnly = false) const;
	void CollectLoadedOutpostsLevels(TArray<class ULevel*>& OutLevels, bool bVisibleOnly = false) const;
	TSharedPtr<struct FS47TownLevel> TownLevel;
	TSharedPtr<FS47TownLevel> CountyRadio, CountyFuel; // Lights only. Never apply the legacy area mask to E.
	TSharedPtr<struct FS47WorldLayer> SaroLayer;
	class ULevel* BakedOutpostsMainLevel() const;
	class ULevel* BakedOutpostsFarmSaroLevel() const;
	TArray<ULightComponent*> FindBakedLightsByRole(FName RoleTag, bool bIncludeHiddenSublevels = false) const;
	void MarkBakedUsable(class UPrimitiveComponent* Comp, const FString& Id);
	void RefreshOutpostsVisibility();
	UPrimitiveComponent* BakedTerrainGroundForArea(const FString& Area, bool bCorridor = false) const;
	void DetachBakedTerrainRoadsDuplicates();
	void DetachBakedOutpostsDuplicates();
	bool AuditCalicheHomes(TArray<FString>& Lines) const;
	// Editor-authored translation shared by the house, door, fixtures and lights.
	bool CalicheHomeOffset(const FString& Id,FVector& OutThreeMetres) const;
	// D37-SARO-EMPTY-20261109: SARO's staff corner is empty (no parked staff cars), false with a SKIP line when it was not built.
	bool AuditStaffFleet(TArray<FString>& Lines) const;
	bool AuditDoorReach(TArray<FString>& Lines) const; // PLAY2-DOORLEAF-20261124: each SARO door usable from 1.5 m in front of its leaf, both sides
	TArray<FString> PathsUnder(const FString& Prefix) const;
	// what FS47Obj and FS47Mat use
	TArray<class UMaterialInstanceDynamic*> NodeMids(int32 Node);
	class UMaterialInstanceDynamic* SharedMid(int32 MatId);
	// ENTRANCE-USABLE-20261204: a dynamic instance made elsewhere of a web material (its asset as parent, its values copied over) is
	// kept with the web and takes that material's fake floodlight as the web's own instances do.
	void AdoptFloodMid(class UMaterialInstanceDynamic* Mid, int32 MatId);
	// ENTRANCE-USABLE-20261204 (s47.saro.EntranceInward): an open leaf's walk rect mirrored over its hinge's plane (x = HingeX), and
	// a door's open turn the other way about the same axis. Pure.
	static FS47Rect MirrorLeafX(const FS47Rect& R, double HingeX);
	static FQuat SwingTurned(const FQuat& Shut, const FQuat& Open);
	ULightComponent* LightByUuid(const FString& Uuid) const;
	FTransform NodeWorldThree(int32 Node) const;        // three.js world matrix of a node, as a transform in metres
	// A thing the player can use: its node and everything under it answer the use trace.
	void MarkUsable(int32 Node, const FString& Id);
	FString UsableAt(const UPrimitiveComponent* C) const; // the id of what a trace hit, or empty
	int32 NodeOf(const UPrimitiveComponent* C) const { const int32* N = CompNode.Find(C); return N ? *N : -1; }
	// SCEN-K-FIX3-20261122: a part of an area that is not shown now (Enter hid it with its area root; the highway's shared parts
	// in an exterior area excepted). It is not in the world the player is in, though its collision stays: no line of sight stops on it.
	bool OutOfArea(const UPrimitiveComponent* C) const;
	// (Unreal only) A part built here and not in the export (S47ConsoleKit.h: the page under the reel)
	// taken in as a node under Parent, so the things to use can name it (FS47Obj, MarkUsable). Its
	// transform stays the component's own: only its visibility follows the node's. Returns its index.
	int32 AdoptNode(UPrimitiveComponent* C, int32 Parent, const FString& Name);
	// The caller has verified the component pose. Record its local rotation without writing to the level.
	int32 AdoptOrientedNode(UPrimitiveComponent* C, int32 Parent, const FString& Name, const FQuat& LocalRotation);

	void SetFogDensity(float Density); // the scene's FogExp2 density (World.enter)

	// ---------- story lamp state (kit.ts floodSet / setFlood) ----------
	int32 FloodSet(const FString& Key) const;         // 'site', 'annex', ...; -1 when unknown
	// FELT-EVENTS-20261204 (S47FeltEvents): SARO's lit yard lamps (the site's and the field station's), where they stand (three-space)
	void LitSaroLamps(TArray<FVector>& Out) const;
	void SetFlood(int32 Set, int32 Index, float Width); // setFlood(i, intensity, set)
	void SetFloodColor(int32 Set, int32 Index, const FLinearColor& C);
	void SetFloodScale(int32 Set, float Scale);
	// A pool moved, as kit.ts sets pos[i] (x, y, z, reach) and col[i] (the truck's headlights and
	// its cab, Truck.ts placeFloods): bUpload false leaves it for FlushFlood, so a set changed in
	// several slots is sent once.
	void SetFloodPool(int32 Set, int32 Index, const FVector& P, float Width, const FLinearColor& C, bool bUpload = true);
	void FlushFlood(int32 Set);
	// Apply changed pool state before a one-shot photo, without advancing fog or sky captures.
	void SyncFloodLights();
	// A pool as it is now (pos[i]: x, y, z and its width) and its colour
	// (world/saroPower.ts takes SARO's lamps down from what they are and puts them back).
	FLinearColor FloodPool(int32 Set, int32 Index) const { return FloodSets.IsValidIndex(Set) && FloodSets[Set].Pos.IsValidIndex(Index) ? FloodSets[Set].Pos[Index] : FLinearColor(0, -999, 0, 0); }
	FLinearColor FloodColOf(int32 Set, int32 Index) const { return FloodSets.IsValidIndex(Set) && FloodSets[Set].Col.IsValidIndex(Index) ? FloodSets[Set].Col[Index] : FLinearColor::Black; }
	// (FloodCount and FloodScaleOf: with the world life's below; the count is kit.ts's count in use)
	// core/cutouts.ts litMat: the wandering card switches to the shown area's flood set.
	void UseFlood(const FS47Obj& Object, int32 Set, float Fall);
	bool FloodPool(int32 Set, int32 Index, FVector& P, float& Width, FLinearColor& Color) const;
	void SetHemi(const FString& Area, const FLinearColor& Sky, const FLinearColor& Ground, float Intensity);

	// What the drive needs that only exists while the web game runs (export.js extras: drive):
	// each leg's obstacles, lots and headlight slots, each truck's own flood sets. Null when the
	// manifest is older than that.
	const TSharedPtr<class FJsonObject>& DriveData() const { return Drive; }

	// ---------- the world's own life (S47WorldLife) ----------
	// What the world's modules change every frame and keep in private fields (export.js lifeOf): the
	// sky's parts, the shared lights' slots, the light in the air, the life in the night, the windows'
	// light. Null when the manifest is older than that.
	const TSharedPtr<class FJsonObject>& LifeData() const { return Life; }
	// world/glow.ts: the GlowPoints of a points node (its billboards), or null
	FS47GlowPoints* Glow(int32 Node);
	FS47GlowPoints* Glow(const FString& Path) { return Glow(Handle(Path)); }
	void UpdateGlows(double T); // every GlowPoints.update(t), on main.ts's t
	// a points node's points as exported (x, y, z, r, g, b, size: seven floats a point), and the
	// stars' twinkle phases (aPh); null for a node without
	const TArray<float>* PointsOf(int32 Node) const { return PointsRaw.Find(Node); }
	const TArray<float>* PointsPhOf(int32 Node) const { return PointsPh.Find(Node); }
	// the geometry and the material assets, by the export's ids (for the parts the world's life builds)
	class UStaticMesh* GeoMesh(int32 Geo) const;
	UMaterialInterface* MatAsset(int32 Id) { return Mat(Id); }
	// a copy of a node's own material with all it has, lit by the same floods (a pair's second flora kind)
	class UMaterialInstanceDynamic* CopyMid(class UMaterialInstanceDynamic* Of);
	// a value of MPC_Web (the wind's, world/wind.ts)
	void SetEnvScalar(const FName& Name, float V);
	// the fake floodlights as kit.ts's FloodSet holds them: n slots, count in use, those never handed
	// to a real light (skip), each pool's place and strength (pos: x, y, z, w) and colour, the scale
	int32 FloodSetCount() const { return FloodSets.Num(); }
	FString FloodKey(int32 Set) const { return FloodSets.IsValidIndex(Set) ? FloodSets[Set].Key : FString(); }
	int32 FloodSlots(int32 Set) const { return FloodSets.IsValidIndex(Set) ? FloodSets[Set].W : 0; }
	int32 FloodCount(int32 Set) const { return FloodSets.IsValidIndex(Set) ? FloodSets[Set].Count : 0; }
	bool FloodSkip(int32 Set, int32 I) const { return FloodSets.IsValidIndex(Set) && FloodSets[Set].Skip.Contains(I); }
	FLinearColor FloodPos(int32 Set, int32 I) const { return FloodSets.IsValidIndex(Set) && FloodSets[Set].Pos.IsValidIndex(I) ? FloodSets[Set].Pos[I] : FLinearColor(0, -999, 0, 0); }
	FLinearColor FloodCol(int32 Set, int32 I) const { return FloodSets.IsValidIndex(Set) && FloodSets[Set].Col.IsValidIndex(I) ? FloodSets[Set].Col[I] : FLinearColor::Black; }
	float FloodScaleOf(int32 Set) const { return FloodSets.IsValidIndex(Set) ? FloodSets[Set].Scale : 0.f; }
	// main.ts: the scene's fog colour (the sky's haze, every frame), and the area's hemisphere light at
	// an intensity of its own (room.lights.hemi.intensity: the lightning's flash in it)
	void SetFogColor(const FLinearColor& C);
	void SetHemiIntensity(float Intensity);
	class UStaticMeshComponent* SkySphereComponent() const { return SkySphere; }

	// ---------- nodes ----------
	int32 Handle(const FString& Key) const; // "room.objs.mug" and the like, -1 when unknown
	class FS47SaroSite* Site() const { return SaroSite.Get(); } // the native SARO site facade (S47EastWing replaces its wing)
	int32 HandleMat(const FString& Key) const;
	int32 HandleTex(const FString& Key) const;
	void SetVisible(int32 Node, bool bOn);
	bool IsVisible(int32 Node) const { return Nodes.IsValidIndex(Node) && Nodes[Node].bVis; }
	void SetLocal(int32 Node, const FVector& P, const FQuat& Q, const FVector& S);
	void SetPosition(int32 Node, const FVector& P) { if (Nodes.IsValidIndex(Node)) SetLocal(Node, P, Nodes[Node].Q, Nodes[Node].S); }
	void SetRotation(int32 Node, double X, double Y, double Z) { if (Nodes.IsValidIndex(Node)) SetLocal(Node, Nodes[Node].P, S47ThreeEuler(X, Y, Z), Nodes[Node].S); }
	void SetScale(int32 Node, const FVector& S) { if (Nodes.IsValidIndex(Node)) SetLocal(Node, Nodes[Node].P, Nodes[Node].Q, S); }
	const FS47WebNode* Node(int32 I) const { return Nodes.IsValidIndex(I) ? &Nodes[I] : nullptr; }
	FVector WorldThree(int32 Node) const; // three.js world position of a node
	FVector WorldUE(int32 Node) const;

	// ---------- areas ----------
	void Enter(const FString& Area);
	FString Area() const { return CurrentArea; }
	const TArray<FS47Rect>& Zones() const;
	const TArray<FS47Rect>& Colliders() const;
	bool HasWalkArea(const FString& A) const { return Walks.Contains(A); }
	TArray<FS47Rect>& ZonesMutable(const FString& A) { return Walks.FindOrAdd(A).Key; }
	TArray<FS47Rect>& CollidersMutable(const FString& A) { return Walks.FindOrAdd(A).Value; }
	// Change bounds in place and keep the export's named room rectangles in sync.
	// The zone's index, enabled state and door bindings are preserved; all aliases must exist.
	bool SetWalkZoneBounds(const FString& Area, const FString& Id, const FS47Area& Bounds, const TArray<FString>& RectAliases);
	// Validated 0.35m relocation into the native Operations passing bay. False is read-only verification.
	bool RecessSaroVending(bool bApply);
	bool RehouseSaroCorridorLights(bool bApply);
	// RECORDS-ROOM-LIFT-20261113: the records room's two tubes in the hung ceiling's troffers (S47RecordsRoom.cpp gives the ceiling).
	// The exported nodes and flood slots keep power, dimming, flicker and the wall switch. False is read-only verification.
	bool RehouseSaroRecordsLights(class UStaticMeshComponent* Ceiling, bool bApply);
	// The records room's desk lamp (annex slot 5) as the banker's lamp's bulb at this Unreal point, shining down; its light, or nullptr.
	class URectLightComponent* RehouseSaroRecordsLamp(const FVector& AtUE, bool bApply);

	// ---------- interactable things ----------
	const TArray<FS47WebItem>& Items() const { return ItemList; }
	const TMap<int32, FString>& UsableNodes() const { return Usable; } // PERF-N37: node -> id of what MarkUsable marked
	const FS47WebItem* Item(const FString& Id) const;
	// The item a component belongs to (it, or a node above it), or null.
	const FS47WebItem* ItemOf(const UPrimitiveComponent* C) const;
	FVector PropLocation(const FString& Id) const; // Unreal position, for sounds

	// ---------- the control room (ControlRoom.ts) ----------
	void SetLever(bool bOn);
	void SetLeds(bool bOn);
	void SetLed(int32 Index, bool bOn);
	int32 LedCount() const { return 18; }
	void FlickerLed();
	void SetCrtPowered(int32 Screen, bool bOn); // 0 left, 1 centre, 2 right, 3 ops
	bool IsCrtPowered(int32 Screen) const { return CrtOn.IsValidIndex(Screen) && CrtOn[Screen]; }
	void SetCrtGlow(float Intensity);
	void SetCrtFlicker(int32 Screen, float K) { if (Screen >= 0 && Screen < 4) CrtFlicker[Screen] = K; }
	UTextureRenderTarget2D* CrtTarget(int32 Screen) const { return CrtTargets.IsValidIndex(Screen) ? CrtTargets[Screen].Get() : nullptr; }
	static constexpr int32 CrtW = 512, CrtH = 384;
	// A screen in use (SS47ScreenView): its picture from another texture while it is (null: its own
	// render target again), and its glass as a rectangle in Unreal's space, the plane the picture is
	// on: the centre, its two directions (unit; Up runs up the picture, Across along it, either way)
	// and its size in centimetres. False when the export has no such screen.
	void SetCrtPicture(int32 Screen, class UTexture* Picture);
	bool CrtGlass(int32 Screen, FVector& Centre, FVector& Up, FVector& Across, FVector2D& Size) const;
	void SetPrinterPaper(float Share);
	void SetHandsetVisible(bool bOn);
	void SetHandsetRattle(bool bOn) { bRattle = bOn; }
	bool IsMugVisible() const;
	void SetCoffee(bool bFull) { CoffeeState = bFull ? 1 : 0; ApplyCoffee(); }
	void SetCoffeeLevel(double Y);
	void DropMug();
	void ResetMug();
	/** VISIBLE-GEAR-20261114: Freeform's own mug (S47Handling) stands in for this one: hidden with its coffee, and its use and its
	 *  parts answer no ray (so that it neither blocks the new one on the desk nor can be drunk unseen). False: as it was. */
	void SetMugAway(bool bAway);
	bool MugAway() const { return bMugAway; }
	TFunction<void(const FVector&)> OnMugShatter; // Unreal position
	void SetJacketVisible(bool bOn);
	void SetClock(double Seconds);
	void SetLightsScale(float Ceiling, float Lamps);
	void SetTubes(bool bOn, int32 KeepOff = -1);
	// the tubes one by one (room.tubes[k].material: world/saroPower.ts keeps them as they were)
	int32 TubeCount() const { return TubeNodes.Num(); }
	bool TubeLit(int32 K) const;
	void SetTube(int32 K, bool bLit);
	// PLAY-31-34: where tube K hangs (Unreal position, for its spark's sound); zero if there is no such tube
	FVector TubeLocation(int32 K) const { return TubeNodes.IsValidIndex(K) ? WorldUE(TubeNodes[K]) : FVector::ZeroVector; }
	// room.lights.hemi.intensity = hemiBase * k (main.ts: the starlight as the eyes open, story/saroDark.ts)
	void SetHemiScale(float K);

	// ---------- the array (Exterior.ts, Dish.ts) ----------
	void PointDishes(double Az, double El, double Slew);
	// Observing owns these temporary evening service/measurement controls.
	bool PointDish(int32 I, double Az, double El, double Slew, bool bLocal = false);
	void SetDishRemoteAvailable(int32 I, bool bAvailable);
	bool DishRemoteAvailable(int32 I) const { return Dishes.IsValidIndex(I) && Dishes[I].bRemoteAvailable; }
	double DishTargetAz(int32 I) const { return Dishes.IsValidIndex(I) ? Dishes[I].TgtAz : 0; }
	double DishTargetEl(int32 I) const { return Dishes.IsValidIndex(I) ? Dishes[I].TgtEl : 0; }
	void SetWorkMotionPaused(bool bPause) { bWorkMotionPaused = bPause; }
	void SnapDishes(double Az, double El);
	bool DishesMoving() const;
	// DISH-SIGHT-20261203: the array's own drawn parts (each dish level's instanced mesh: pedestal, yoke, bowl), for a sight line that
	// counts the whole array as the thing looked at (S47SaroAnchors: a dish in the front rows is not a wall to the one behind it)
	void DishComponents(TArray<class UPrimitiveComponent*>& Out) const;
	int32 DishCount() const { return Dishes.Num(); }
	double DishAz(int32 I) const { return Dishes.IsValidIndex(I) ? Dishes[I].CurAz : 0; }
	double DishEl(int32 I) const { return Dishes.IsValidIndex(I) ? Dishes[I].CurEl : 0; }
	bool DishMoving(int32 I) const;
	FString DishId(int32 I) const { return Dishes.IsValidIndex(I) ? Dishes[I].Id : FString(); }
	// where a dish stands and its size (ext.dishes: x, z, scale)
	double DishX(int32 I) const { return Dishes.IsValidIndex(I) ? Dishes[I].X : 0; }
	double DishZ(int32 I) const { return Dishes.IsValidIndex(I) ? Dishes[I].Z : 0; }
	double DishScale(int32 I) const { return Dishes.IsValidIndex(I) ? Dishes[I].Scale : 1; }
	// ANYMACHINE-20261120: the dishes' pivots and feed in root units (times each dish's scale): the
	// azimuth bearing (AzY), the elevation axle over it (ElRise), the red lamp and the bowl's centre
	// along the boresight from the axle, the reflector's radius, the point the album frames a dish by,
	// and the meshes' own scale. The authored VLA-style array's by default; s47.look.AnyDish 1 sets
	// the AnyMachine dish's once its meshes are imported (S47AuthoredArray.cpp).
	// (DISH-LADDER-20261124: bHuman, the AnyDish15 set with human-size ladders on a low pad; S47AuthoredArray.cpp)
	struct FDishRig { double AzY = 7.8, ElRise = 4.6, Beacon = 1.1 + 7.2 + 0.9, Bowl = 1.1 + 81.0 / 28.8, Radius = 9, Subject = 9, MeshScale = 1; bool bHuman = false; };
	const FDishRig& DishRig() const { return DishRigNow; }
	/** A dish's elevation axle over the ground, in metres. */
	double DishAxle(int32 I) const { return (DishRigNow.AzY + DishRigNow.ElRise) * DishScale(I); }
	// one dish (Dish.snap: story/arrayBack.ts and story/dishesFollow.ts turn them one by one); drawn
	// with the next frame's
	void SnapDish(int32 I, double Az, double El);

	// ---------- doors (Doors.ts) ----------
	bool IsDoor(const FString& ItemId) const;
	FString DoorLabel(const FString& ItemId) const;
	bool ToggleDoor(const FString& ItemId);
	bool RestoreDoorwayAt(const FVector& PlayerThree, double Radius);
	// Doors.set(id, open, instant): by the door's id ('south') or its thing's id ('doorSouth');
	// instant: no swing and no sound (restoring a save)
	void SetDoorOpen(const FString& DoorOrItemId, bool bOpen, bool bInstant = true);
	bool IsDoorOpen(const FString& ItemId) const;
	// TOM-LOCKS-20261117 (S47SaroLocks): the node that swings with the leaf (its hinge), and whether it is swinging now
	int32 DoorHingeNode(const FString& ItemId) const { const FDoor* D = DoorByItem(ItemId); return D && D->MovedNodes.Num() ? D->MovedNodes[0] : -1; }
	bool IsDoorSwinging(const FString& ItemId) const { const FDoor* D = DoorByItem(ItemId); return D && D->T0 >= 0; }
	void CloseAllDoors();
	// PATH-TEST2-20261125: R is the leaf of a door of the current area that stands open (SetDoor puts the leaf's rect among the walk's
	// colliders while it is open, with no id); the alien path grid takes no door leaf as a wall (S47AlienPathWorld, s47.alien.PathOpenLeaves)
	bool IsOpenDoorLeaf(const FS47Rect& R) const;
	TFunction<void(const FString&, bool, const FVector&, bool)> OnDoor; // id, open, where (UE), heavy
	// Doors.states / restore / set by the door's own id ('east', 'south', 'lab', 'exit', 'records'),
	// and Doors.onChange: whenever a door changes, however it was moved
	TMap<FString, bool> DoorStates() const;
	// D81-DOORS-20261116: each door's own doorway in an area (its thing's box, three metres), for dressing that must keep out of it
	TArray<FBox> DoorwayBoxes(const FString& Area) const;
	void SetDoorById(const FString& Id, bool bOpen, bool bInstant);
	// PLAY-31-19 (s47.alien.DoorPass2, -S47AlienDoorTest): the walk zones a door's state turns on and off (its doorway, Three metres), by the
	// door's own id ('exit', 'south' ...), on or off as they stand; and its thing's id ('exitDoor'), empty when there is no such door.
	TArray<FS47Rect> DoorZoneRects(const FString& Id) const;
	FString DoorItemOf(const FString& Id) const;
	FString DoorAreaOf(const FString& Id) const; // (the area the door stands in; empty: no such door)
	// PLAY-31-19 (s47.alien.DoorPass3): the undrawn use boxes of the doors of Area (a hidden part under a door's own item that does not
	// swing: never a leaf nor anything under a moved node), which block a Visibility sweep where no wall is (the visitor entrance's, exitDoor node 601, in its doorway)
	void DoorPickBoxes(const FString& Area, TArray<UPrimitiveComponent*>& Out) const;
	TFunction<void(const FString&, bool)> OnDoorChanged;

	// ---------- the sky, lights and floods ----------
	void SetPlayerEye(const FVector& UE) { Eye = UE; }
	FVector SpawnThree() const { return Spawn; } // x, yaw, z
	double ToneMappingExposure = 1.05;
	float ExposureOffset = 0.f; // Unreal against three.js, set by -S47Exposure= for calibration
	float SceneScale = 1.f;     // and -S47Scene=, a factor on the light going into the tone curve
	float BrightnessEV = 0.f;   // User brightness slider offset in EV
	float BaseACESExposureEV() const { return FMath::Log2(FMath::Max(0.1f, float(ToneMappingExposure / 0.6) * SceneScale)) - 0.28f; }
	float CurrentAutoExposureEV() const { return ExposureOffset + LookdevEnvironmentNow().ExposureEV + BaseACESExposureEV() + BrightnessEV; }
	void RefreshExposure();
	FLinearColor FogColor = FLinearColor(0.0155f, 0.0212f, 0.0353f);
	float FogDensity = 0.0021f;

private:
	friend struct FS47Obj;
	friend struct FS47Light;
	friend struct FS47Mat;
	friend struct FS47WorldSnapshotAccess;
	static FQuat S47ThreeEuler(double X, double Y, double Z);
	bool bLoaded = false;
	void BuildRetroProps();
	void BuildFieldModels();
	void UpdateFieldModels();
	void DetachBakedFieldModelsDuplicates();
	TArray<TWeakObjectPtr<class UStaticMeshComponent>> FieldModelComponents, FieldModelRetired;
	struct FFieldModelBinding { TWeakObjectPtr<class UMaterialInstanceDynamic> Mid; int32 Source; bool Shared; float Emission; };
	TArray<FFieldModelBinding> FieldModelBindings;
	void BuildRadioStation();
	void BuildCalicheStreet();
	void BuildMesaDiner();
	bool bMesaDinerReady = false;
	bool bMesaDinerV2 = false;
	void BuildCalicheNature();
	void BuildCalichePilotNature();
	TWeakObjectPtr<AActor> CalichePilotNatureActor;
	void BuildHighwayPower();
	void BuildHighwayRanch();
	void BuildHighwayLandscape();
	void BeginHighwayAudit();
	void BeginSaroArrivalViews();
	TSharedPtr<FS47SaroArrival> SaroArrival;
	TSharedPtr<FS47SaroSite> SaroSite;
	TSharedPtr<FS47FleetParked> FleetParked;
	TSharedPtr<FS47TownBuildings> TownBuildings;
	TSharedPtr<FS47CalicheHomes> CalicheHomes;
	TSharedPtr<FS47MotelV2> MotelV2;
	TSharedPtr<FS47RouteNature> RouteNature;
	void BeginProductionViews();
	void UpdateHighwayLandscape();
	TSharedPtr<FS47HighwayRanch> HighwayRanch;
	TWeakObjectPtr<USceneComponent> HighwayLandscapeRoot;
	TMap<int32, FTransform> HighwayVisuals;
	TSet<int32> HighwaySharedNodes;
	FVector HighwayOffset = FVector::ZeroVector;
	int32 HighwayBridgeInstances = 0;
	void BuildAuthoredArray(TFunctionRef<void(bool)> BeforeInstances);
	void UpdateRetroProps();
	struct FRetroTv { TWeakObjectPtr<UMaterialInstanceDynamic> Screen, Pilot; };
	TArray<FRetroTv> RetroTvs;
	TArray<FS47WebNode> Nodes;
	TArray<FString> GeoPaths;
	TMap<FString, int32> Handles, HandleMats, HandleTexs;
	TMap<FString, FString> HandleLights;
	TMap<FString, FVector> HandleVecs;
	TMap<FString, FS47Area> HandleRects;
	TMap<FString, FS47Pose> HandlePoses;
	TMap<int32, TArray<TWeakObjectPtr<class UMaterialInstanceDynamic>>> NodeMidCache;
	TMap<int32, TWeakObjectPtr<class UMaterialInstanceDynamic>> SharedMidCache;
	TMap<int32, FString> Usable;
	struct FFloodSet { FString Key; TArray<FLinearColor> Pos, Col; float Scale = 0.07f; int32 W = 1; int32 Count = 0; TSet<int32> Skip; };
	TArray<FFloodSet> FloodSets;
	TMap<int32, TArray<TWeakObjectPtr<class UMaterialInstanceDynamic>>> FloodMids;
	TMap<int32, int32> MatFloodSet; // material id -> flood set
	void UploadFlood(int32 Set);
	TSet<int32> FloodDirty;
	TSharedPtr<class FJsonObject> Drive;
	TSharedPtr<class FJsonObject> Life;
	TMap<int32, TSharedPtr<FS47GlowPoints>> Glows;
	TMap<int32, TArray<float>> PointsRaw, PointsPh;
	TMap<FString, TArray<int32>> AreaRoots;
	TSet<int32> HiddenAreaRoots; // the area roots the last Enter left hidden (OutOfArea)
	TMap<int32, FString> RootArea;
	TMap<FString, TPair<TArray<FS47Rect>, TArray<FS47Rect>>> Walks;
	FString CurrentArea = TEXT("saro");
	TArray<FS47WebItem> ItemList;
	TMap<int32, int32> NodeItem;
	TMap<const UPrimitiveComponent*, int32> CompNode;
	UPROPERTY() TArray<TObjectPtr<UMaterialInterface>> MatCache;
	TArray<bool> MatLoaded;
	UMaterialInterface* Mat(int32 Id);

	// Exported lamp state feeds native lights; shared material pools never add light twice.
	UPROPERTY() TObjectPtr<class APostProcessVolume> LightingPost;
	UPROPERTY() TArray<TObjectPtr<class UPostProcessComponent>> ZonePostVolumes;
	TSharedPtr<FS47WorldLayer> ArtLayer, RoadLayer, OutpostsLayer;
	UPROPERTY() TObjectPtr<class ULevelStreamingDynamic> TerrainRoadsRoad;
	UPROPERTY() TObjectPtr<class ULevelStreamingDynamic> TerrainRoadsSaro;
	UPROPERTY() TObjectPtr<class ULevelStreamingDynamic> TerrainRoadsStation01;
	bool bTerrainRoadsBaked = false;
	TSet<int32> DetachedBakedTerrainNodes;
	UPROPERTY() TObjectPtr<class ULevelStreamingDynamic> OutpostsMain;
	UPROPERTY() TObjectPtr<class ULevelStreamingDynamic> OutpostsFarmSaro;
	bool bOutpostsBaked = false;
	TSet<int32> DetachedBakedOutpostsNodes;
	TMap<TWeakObjectPtr<const class UPrimitiveComponent>, FString> BakedUsable;
	FString AppliedOutpostsScopeKey; // area, mode and loaded levels the scopes were last applied for (skips the per-frame pass)
	void BuildZonePostVolumes();
	void BuildArtSublevel();
	void BuildTerrainRoadsSublevels();
	void UpdateTerrainRoadsSublevels(const FString& Area, bool bForceFlush = false);
	void HideRoadOnlyActorsInLevel(class ULevelStreamingDynamic* Sublevel);
	void BuildOutpostsSublevels();
	void UpdateOutpostsSublevels(const FString& Area, bool bForceFlush = false);
	void ApplyOutpostsActorScopes(const FString& Area);
	UPROPERTY() TObjectPtr<class UExponentialHeightFogComponent> LightingFog;
	UPROPERTY() TObjectPtr<USkyLightComponent> NightSky;
	UPROPERTY() TObjectPtr<UDirectionalLightComponent> DawnSun;
	struct FPoolLight { int32 Set = -1, Slot = -1; float Reach = 0; TWeakObjectPtr<UPointLightComponent> Light; };
	TArray<FPoolLight> PoolLights;
	struct FArrayLight { int32 Dish = -1, Glow = -1; FVector At; TWeakObjectPtr<USpotLightComponent> Light; };
	TArray<FArrayLight> ArrayLights;
	void BuildArrayLighting();
	void UpdateArrayLighting();
	struct FExteriorLight
	{
		int32 Node = -1, Set = -1, Slot = -1, GlowNode = -1, Glow = -1, Material = -1;
		FVector At, Target;
		float Reference = 1, Candela = 0, GlowReference = 1, LastK = -1;
		bool bWasOn = false;
		bool bAuthoredLens = false;
		bool bSodium = false;      // a street lamp (STREETLAMPS-20261108): high-pressure sodium yellow at the feed's brightness
		bool bStreetHead = false;  // its light comes from a cobra head's bowl (S47StreetLamps)
		TWeakObjectPtr<USpotLightComponent> Light;
		TWeakObjectPtr<UMaterialInstanceDynamic> Diffuser;
		TWeakObjectPtr<UStaticMeshComponent> Fixture;
	};
	TArray<FExteriorLight> ExteriorLights;
	void BuildExteriorLighting();
	void UpdateExteriorLighting();
	struct FLabLight
	{
		int32 Node = -1, Role = -1, Slot = -1;
		float WidthBase = 1, Lumens = 0;
		FS47TubeFlicker Flicker; // ceiling and task tubes strike / die off on switching
		TWeakObjectPtr<ULocalLightComponent> Light;
		TWeakObjectPtr<UMaterialInstanceDynamic> Diffuser;
	};
	TArray<FLabLight> LabLights;
	float LabScaleBase = 0.22f;
	void BuildLabLighting();
	void UpdateLabLighting();
	// Physical sources fitted to exported diffuser/screen meshes. Original room lights carry state only.
	struct FFixtureLight
	{
		int32 Node = -1, Set = -1, Slot = -1, Tube = -1, Driver = -1;
		float Reference = 1, Lumens = 0, LastK = -1;
		bool bDesk = false;
		FS47TubeFlicker Flicker; // fluorescent strike / die-off on switching (not desk lamps)
		// PLAY-31-34: a control room tube seen breaking for good sputters (FS47TubeFlicker::BreakLevel) from BrokeAt;
		// the first update only notes the state, so a load or a change of area shows broken tubes already dark.
		bool bBreakSeen = false, bBroken = false, bWorn = false; double BrokeAt = -100.0; // bWorn: PLAY-31-34 (14 Nov), burned out of age: one spark
		FLinearColor Color = FLinearColor::White;
		// SARO-INSIDE-20261201: the gain and colour s47.look.SaroInside last gave this tube (-1: none yet; set again on a change)
		float LastGain = -1.f; FLinearColor LastColor = FLinearColor(-1, -1, -1);
		// LIGHT-ROOMS-20261203 (S47NightLights.h): the reach and barn door as built (s47.look.NightPools narrows them at night; -1 not
		// read yet), a ceiling light (not a desk shade), and the room's one tired tube (s47.look.TiredTubes)
		float BaseReach = -1.f, BaseBarn = -1.f;
		bool bCeiling = true, bTired = false;
		S47NightLights::FTiredTube Tired;
		TWeakObjectPtr<URectLightComponent> Light;
		TWeakObjectPtr<UMaterialInstanceDynamic> Diffuser;
		TWeakObjectPtr<UMaterialInstanceDynamic> NativeDiffuser;
	};
	TArray<FFixtureLight> FixtureLights;
	struct FScreenLight { int32 Node = -1, Screen = -1; float Base = 0, Reference = 1; TWeakObjectPtr<URectLightComponent> Light; };
	TArray<FScreenLight> ScreenLights;
	float CrtFlicker[4] = { 1, 1, 1, 1 };
	void BuildFixtureLighting();
	void UpdateFixtureLighting();
	// LIGHT-ROOMS-20261203 (S47NightLights.h, S47NightLights.cpp): the line under shut doors and the yard lamps dying toward the player
	TSharedPtr<FS47NightLightsState> NightLightsState;
	void UpdateNightLights();
	void UpdateDoorLeak(FS47NightLightsState& S, double Now);
	void UpdateLampsDie(FS47NightLightsState& S, double Now);
	float NightLampK(int32 ExteriorIndex) const;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override; // (gives a broken-off lamps beat's ledger slot back)
	void BuildScreenLighting();
	void UpdateScreenLighting();
	// Indicator state stays separate from station dimming and from the generated material slots.
	struct FIndicatorBrightness { float Authored = 1, Applied = 1, EmissiveAuthored = 1, EmissiveApplied = 1; };
	struct FIndicatorSurface
	{
		int32 Node = -1, Screen = -1;
		bool bFixed = false, bMapped = false;
		TWeakObjectPtr<UStaticMeshComponent> Mesh;
		TArray<FIndicatorBrightness> Slots;
	};
	TArray<FIndicatorSurface> IndicatorSurfaces;
	// Native glTF props are adopted after BuildRoom; only their authored emitting slots are gated.
	struct FNativeIndicatorSurface
	{
		int32 Node = -1, Slot = -1;
		FLinearColor Emissive = FLinearColor::Black;
		TWeakObjectPtr<UStaticMeshComponent> Mesh;
	};
	TArray<FNativeIndicatorSurface> NativeIndicatorSurfaces;
	int32 NativeIndicatorNodeCount = -1;
	TArray<bool> RackLedOn;
	void BuildIndicatorLighting();
	void DrawRackIndicator(int32 Index);
	void UpdateIndicatorLighting(float Power);
	void GateIndicatorMesh(UStaticMeshComponent* Mesh, float Power);
	float SaroLightingPower() const;
	void ReviewIndicators(); // -S47IndicatorTest=<directory>, one short camera run at a time
	URectLightComponent* SurfaceLight(int32 Node, const FVector& FacingThree, float Lumens, float Reach);
	TArray<TArray<int32>> PoolRoots;
	bool bSkyCaptured = false;
	float PureSkyCaptureWeight = 0;
	bool bLightingProfiled = false;
	float CapturedDawn = 0;
	float CapturedCaliche = 0;
	double SkyCaptureTime = 0;
	TArray<float> PerfFrames, PerfGame, PerfDraw, PerfGpu;
	TSet<uint64> SuppressedPools;
	int32 LightingQuality = 1;
	FS47GraphicsSettings Graphics;
	float SkyDawn = 0, SkySun = 0, SkyFlash = 0, SkyEvening = 0, SkyGlow = 0, SkyTwilight = 0, SkyMoon = 1; // SkyMoon: the moon's light against the half moon the night was tuned for (MOON-20261108)
	bool bTwilightWest = true; float TwilightDepth = 0;
	TWeakObjectPtr<class UDirectionalLightComponent> DuskBlue;   // the rest of the twilight sky's light, made when first wanted (S47Lighting.cpp)
	float FinaleGroundShade = 0;
	TOptional<FVector> FinaleSkyCaptureRestore;
	// Authored lookdev modifies the existing time-driven rig only near SARO and its motel.
	// These gains never replace story sun directions, user ToneK or -S47Exposure.
	struct FLookdevEnvironmentValues
	{
		float SkyGain = 1, SunGain = 1, MoonGain = 1, IndirectGain = 1, ExposureEV = 0;
		float FogDensityGain = 1, Scattering = .35f, ExteriorScattering = .35f, Fsss = 0;
		FLinearColor FogAlbedo = FLinearColor(210.f / 255.f, 220.f / 255.f, 235.f / 255.f);
	};
	FLookdevEnvironmentValues LookdevDay, LookdevNight;
	bool bLookdevEnvironment = false;
	void LoadLookdevEnvironment();
	float LookdevEnvironmentWeight() const;
	FLookdevEnvironmentValues LookdevEnvironmentNow() const;
	// SKY.md: volumetric clouds, their cloud-only light (set sun from below / moon) and drift.
	UPROPERTY() TObjectPtr<class UVolumetricCloudComponent> Clouds;
	UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> CloudMid;
	UPROPERTY() TObjectPtr<UDirectionalLightComponent> CloudLight;
	float CloudCover = 0, CloudCirrus = 0;
	float CloudFinaleWeatherWeight = 1; // Visual extinction/visibility only; CloudsActive remains capability.
	double CloudTime = -1;
	float CloudFlash = 0.f;
	FVector CloudWind = FVector::ZeroVector;
	void BuildClouds();
	void ApplyCloudQuality();
	void UpdateCloudLight(const FVector& SunDirection, float Daylight);
	void BuildNativeLighting();
	void UpdateNativeLighting();
	void UpdateFinaleSkyCapture();
	void UpdateNativeFog();
	void SampleLightingPerformance(float Dt);
	void ReviewLighting(); // -S47LightingReview=<directory>: fixed cameras, no gameplay input
	int32 LightingReviewStep = -1, LightingReviewShot = -1;
	bool bLightingReviewPower = false;
	double LightingRunTime = 0, LightingLogTime = 0;
	int32 AtmosphereReviewShot = 0; // opt-in two-frame wind evidence only
	// lights, per area
	// Rest and Color: a moon's own direction and colour, which the dusk light borrows and gives back (UpdateNativeLighting).
	struct FLightRef { TWeakObjectPtr<ULightComponent> L; FString Area; float Base = 0; FString Uuid; FQuat Rest = FQuat::Identity; FLinearColor Color = FLinearColor::White; };
	TArray<FLightRef> Lights;
	UPROPERTY() TObjectPtr<class UMaterialParameterCollection> Env;
	struct FHemi { FLinearColor Sky, Ground; float Intensity; };
	TMap<FString, FHemi> Hemis;
	TArray<TWeakObjectPtr<UPointLightComponent>> CeilingLights, LampLights;
	TArray<float> CeilingBase, LampBase;
	TWeakObjectPtr<UPointLightComponent> CrtLight;
	float CrtLightBase = 0.9f;

	// the sky picture, per area, on a sphere round the eye
	UPROPERTY() TObjectPtr<UStaticMeshComponent> SkySphere;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> SkyMid;
	TMap<FString, FString> SkyTex;
	FVector Eye = FVector::ZeroVector;

	// the control room
	UPROPERTY() TArray<TObjectPtr<UTextureRenderTarget2D>> CrtTargets;
	TArray<bool> CrtOn;
	int32 CrtMat[4] = { -1, -1, -1, -1 };
	UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> CrtMids; // one per screen, shared by its slots
	UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> KeepMids;
	UPROPERTY() TArray<TObjectPtr<UTexture2D>> FloodTex;
	int32 LeverNode = -1, LedNode = -1, PaperNode = -1, HandsetNode = -1, MugNode = -1, CoffeeNode = -1, JacketNode = -1;
	int32 HandH = -1, HandM = -1, HandS = -1;
	TArray<int32> TubeNodes;
	TArray<bool> TubePowered;
	FVector MugHome = FVector::ZeroVector;
	int32 CoffeeState = 0;
	double CoffeeY = 0.088;
	bool bRattle = false;
	float RattleT = 0.f;
	struct FMugFall { float T = 0; FVector V; float Spin = 0; int32 Stage = 0; FVector Rot; };
	TOptional<FMugFall> MugFall;
	void ApplyCoffee();
	bool bMugAway = false;
	TArray<TPair<TWeakObjectPtr<UPrimitiveComponent>, uint8>> MugAwayCollision; // what each answered before it went away

	// the dishes: pointing and the instanced parts that draw them
	struct FDish { FString Id; double X = 0, Z = 0, Scale = 1, CurAz = 18, CurEl = 48, TgtAz = 18, TgtEl = 48, Slew = 6; bool bRemoteAvailable = true; };
	TArray<FDish> Dishes;
	bool bWorkMotionPaused = false;
	struct FDishPart { int32 Node = -1; int32 Level = 0; TArray<int32> DishIdx; };
	TArray<FDishPart> DishParts;
	FDishRig DishRigNow;
	void DrawDishes();
	bool bDishesDirty = false;
	float HemiK = 1.f;
	void ApplyHemi();

	// doors
	struct FDoor { FString Id, Inter, Name, Area, Sound; double Range = 2.4; bool bOpen = false; double K = 0, From = 0, T0 = -1; TArray<int32> MovedNodes; TArray<TArray<double>> Shut, Open; TArray<int32> Zones; TOptional<FS47Rect> Leaf; int32 Proxy = -1; TWeakObjectPtr<class UBoxComponent> Doorway; };
	TArray<FDoor> Doors;
	double DoorT = 0;
	void ApplyDoor(FDoor& D, double K);
	static bool InwardDoor(const FDoor& D); // ENTRANCE-USABLE-20261204: SARO's visitor entrance with s47.saro.EntranceInward on
	void SetDoor(FDoor& D, bool bOpen, bool bInstant);
	void DoorwayPick(FDoor& D);
	FDoor* DoorByItem(const FString& ItemId);
	const FDoor* DoorByItem(const FString& ItemId) const;

	FVector Spawn = FVector::ZeroVector;

	bool Load();
	TSharedPtr<class FJsonObject> WebManifest; // LAG-STARTUP-20261126 (SharedManifest)
	void Build();
	void BuildLights(const TArray<TSharedPtr<class FJsonValue>>& Json);
	void BuildFloods(const TArray<TSharedPtr<class FJsonValue>>& Json);
	void BuildRoom();
	void ApplyVisibility(int32 Node, bool bParent);
	void UpdateCrtMaterials();

	// ---------- Chapter6.ts / main.ts: the pull-out's air and sky overrides ----------
public:
	void SetChapter6Fog(TOptional<double> Density); // null: the area's own FogExp2 density
	void SetDawnLift(TOptional<double> K);
	void SetSunElevation(TOptional<double> Degrees);
	TOptional<double> DawnLift() const { return Chapter6DawnLift; }
	TOptional<double> SunElevation() const { return Chapter6SunElevation; }
	// M_WebSky currently contains an exported panorama only. The world-life sky renderer
	// binds these hooks (or reads the getters); its dawn/sun material is a separate dependency.
	TFunction<void(TOptional<double>)> OnDawnLift;
	TFunction<void(TOptional<double>)> OnSunElevation;

private:
	TOptional<double> Chapter6DawnLift, Chapter6SunElevation;

	UFUNCTION()
	void OnSublevelShown();
};
