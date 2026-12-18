#pragma once

#include "S47TownRemodel.h"
#include "S47TownRemodelPlan.h"
#include "S47CountyMap.h"
#include "S47Startup.h"
#include "Async/Async.h"
#include "S47Audio.h"
#include "S47CalicheAccess.h"
#include "S47Freeform.h"
#include "S47Drive.h"
#include "S47Fab1116.h"
#include "S47Inter.h"
#include "S47Main.h"
#include "S47Props.h"
#include "S47RoadTerrain.h"
#include "S47GroundEdits.h"
#include "S47FreeformTerrain.h"
#include "S47Story.h"
#include "S47Three.h"
#include "S47Timeline.h"
#include "S47TownDay.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47TownLevel.h"
#include "S47World.h"
#include "Components/PointLightComponent.h"
#include "Components/RectLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/MaterialBillboardComponent.h"
#include "Components/DecalComponent.h"
#include "Engine/World.h"
#include "Misc/App.h"
#include "Misc/MessageDialog.h"
#if WITH_EDITOR
#include "Editor.h"
#endif
#include "GameFramework/PlayerController.h"
#include "CollisionQueryParams.h"
#include "Components/LocalFogVolumeComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "S47FxPass.h"
#include "S47Town.h"
#include "S47TownLayer.h"
#include "Engine/StaticMesh.h"
#include "StaticMeshResources.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Materials/Material.h"
#include "Engine/Texture2D.h"
#include "UObject/StrongObjectPtr.h"
#include "S47Image.h"
#include "S47TvProgramme.h"
#include "NiagaraComponent.h"
#include "S47Moths.h"
#include "S47Neon.h"
#include "S47StationInsects.h"
#include "S47Weather.h"
#include "S47Flow.h"
#include "S47Look86.h"
#include "S47StationLook.h"
#include "Misc/PackageName.h"
#include <limits>
#include "S47Atmos.h"

DECLARE_LOG_CATEGORY_EXTERN(LogS47TownRemodel, Log, All);

namespace S47TownRemodel
{
namespace Local
{
	extern bool bPPCinema, bPPFeed, bPPSheriff;
	int32 AsyncTownVal();
	using namespace S47TownRemodelPlan;

 // LAG-STARTUP-20261126 (s47.startup.EarlyTownCheck): one contract read and checked on a worker
 struct FEarlyPlan { FPlan Plan; FString Why; bool bMissing = false, bLoaded = false; TArray<FString> Fails; };

 struct FDoorRt { int32 Plan = -1; bool bOpen = true; double K = 1; int32 Node = -1; TArray<TWeakObjectPtr<UStaticMeshComponent>> Leaves; };
 // (Base: the intensity ApplyLights gave it, before flicker; Phase: the light's own offset into its curve)
 struct FLightRt { int32 Plan = -1; TWeakObjectPtr<ULocalLightComponent> Light; double Base = 0, Phase = 0, K = 0; bool bShadow = false;
  bool bShadowActive = false; bool bExtHalo = false; TWeakObjectPtr<UMaterialBillboardComponent> Halo; TWeakObjectPtr<UMaterialInstanceDynamic> HaloMid; };
 // (look lift, NIAGARA.md 5.1: the moths at a lit door lamp, the station's swarm (S47Moths); Light: index into FBuilt::Lights)
 struct FFxRt { int32 Light = -1; TWeakObjectPtr<UNiagaraComponent> C; bool bOn = false; };
 // (look2, NIAGARA.md 3: the projector's beam, haze, steam and motes from the contract's fx; At/To world UE cm, Ext half box cm)
 struct FFx2Rt { FString Id, Kind, Room; int32 Light = -1; TWeakObjectPtr<UNiagaraComponent> C; FVector At = FVector::ZeroVector, To = FVector::ZeroVector, Ext = FVector(60); bool bOn = false;
  // (look3: the beam's visible shaft, soft crossed planes in one draw; ShaftK: the level it was last given)
  TWeakObjectPtr<UInstancedStaticMeshComponent> Shaft; TWeakObjectPtr<UMaterialInstanceDynamic> ShaftMid; TStrongObjectPtr<UTexture2D> ShaftTex; double ShaftK = -1; };
 // (look2, LUMEN.md 7: the horror hooks. A group's level (fading to a target), a spell of a flicker curve; per building)
 struct FGroupOv { double Level = 1, Target = 1, Rate = 0; FString Curve; double CurveUntil = -1; };
 // (look lift, the Plaza: the film on the screen. The project's own picture path (FS47TvProgramme, a JPEG frame pack and its WAV,
 // staged as loose files, never in Git); the screen's slot is the contract's anchor screen, its emissive the glow group show.)
 struct FFilm { FS47TvProgramme Tv; TWeakObjectPtr<UMaterialInstanceDynamic> Mid; TStrongObjectPtr<UTexture2D> Tex; FVector At = FVector::ZeroVector; FBox4 Hall; double Aspect = 2.37; int32 Painted = -1; bool bShowing = false; };
 struct FGlowRt { FString Group; TWeakObjectPtr<UMaterialInstanceDynamic> Mid; FLinearColor Base = FLinearColor::Black; FString Slot; FLinearColor Now = FLinearColor::Black;
  // (NEON-20261119: a neon tube or a lit sign box, driven each frame by DriveNeon; Core: M_TR_Neon's imported white core, -1 none)
  bool bNeon = false; S47Neon::ETube Tube = S47Neon::ETube::Steady; uint32 Seed = 0; float Core = -1, CoreSet = -1; FString Part; };
 // (NEON-20261119: a sign's halo and spill, fed by the neon glows of its part)
 struct FNeonRt { S47Neon::FSign Sign; TArray<int32> Glows; TWeakObjectPtr<UStaticMeshComponent> Part; };
 struct FFloorRt { double MinX = 0, MaxX = 0, MinZ = 0, MaxZ = 0, Y0 = 0, Y1 = 0; bool bAxisZ = false; };
 // (LOOK-VOLUMES-20261123: an exposure box: its room ("*" the footprint), its EV, the box, its volume and trim material, and whether it
 // was given its body last: -1 not yet)
 struct FExposureRt { FString Room; double Ev = 0; TWeakObjectPtr<UBoxComponent> Box; TWeakObjectPtr<UPostProcessComponent> Pp; TWeakObjectPtr<UMaterialInstanceDynamic> Mid; int32 Alive = -1; };
 struct FBuilt
 {
  FPlan Plan;
  TWeakObjectPtr<UStaticMeshComponent> CountyFrame;
  bool bOn = false;
  FString Why;                       // why it does not stand, said once
  bool bOpenNow = true, bHoursKnown = false; // within its business hours (or on the air); whether that has been worked out yet
  bool bArchiveReading = false;
  bool bShowForced = false;          // SCEN-SHADOWMAN-20261121: the projector runs (the "show" group lit) though the house is shut, for a night event
  int32 Main = -1;                   // the main street door, in Doors
  TArray<FDoorRt> Doors;
  TArray<FLightRt> Lights;
  TArray<FGlowRt> Glows;
  TArray<FFxRt> Fx;
  TMap<FString, double> LastFactor;  // the light factor last logged per room
  TMap<FString, bool> LastNight;     // whether the room was in its night state when last logged
  TSharedPtr<FFilm> Film;
  TArray<FFloorRt> Floors;           // highest first
  TArray<FS47Obstacle> Truck;        // what holds the truck: the footprint and the platforms
  TArray<TWeakObjectPtr<UPrimitiveComponent>> Hidden; // old things kept out of sight every frame
  TArray<FS47Obj> HiddenObjs;
  bool bLotMoved = false;            // look2: S47Lived's street lot put under the new front
  int32 ShadowsNear = -1;            // look2: whether its rooms' lights cast shadows now (only with the player near: perf)
  int32 ShadowsOutsideNear = -1;     // whether its outside* lights cast shadows now (within 80 m of the footprint)
  TArray<FFx2Rt> Fx2;
  TMap<FString, FGroupOv> Ov;        // look2: by group ("open", "night", "sign", "show", "onair", "always", "room:<id>", "*")
  double BlackoutUntil = -1;         // look2: every group but "always" out until then (the hooks' clock)
  bool bWaveDark = false, bOvWas = false;
  int32 WaveLamp = -1;               // look2: which of the street's lamps (S47Town's wave order) stands nearest its front
  TMap<FString, double> RoomLevel;   // look2: how lit each room is now (the strongest of its lights' levels)
  TWeakObjectPtr<ULocalFogVolumeComponent> Haze; // look2: the night's ground haze round it
  TArray<FNeonRt> Neon;              // NEON-20261119: the halos and spills of its neon signs
  bool bLookLights = false;          // look4: _look.json's light overrides and practicals applied to Plan
  TArray<FExposureRt> Exposure;      // LOOK-VOLUMES-20261123: its exposure boxes
 };	extern TMap<FString, FBuilt> Built;
	extern TWeakObjectPtr<US47Main> Main;
	extern IS47DriveArea* TruckFor;
	extern TWeakPtr<FS47TownLevel> LightOwner;
	extern TWeakObjectPtr<AS47Web> InitFor;
	extern float LastDark;
	extern double LastHour, LastLamp;
	extern bool bLastAir;


 FBuilt* Find(const FString& Id);

 FBuilt* FindOn(const FString& Id);
	extern bool bNoting;
	extern TArray<FString> Noted;

 void NoteLoad(const FString& ObjectPath);

 template <class T> T* LoadNamed(const FString& ObjectPath, uint32 Flags = LOAD_None) { NoteLoad(ObjectPath); return LoadObject<T>(nullptr, *ObjectPath, nullptr, Flags); }	inline const TCHAR* const PathCube = TEXT("/Engine/BasicShapes/Cube.Cube");
	inline const TCHAR* const PathDisc = TEXT("/Engine/BasicShapes/Cylinder.Cylinder");
	inline const TCHAR* const PathPlane = TEXT("/Engine/BasicShapes/Plane.Plane");
	inline const TCHAR* const PathLit = TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque");
	inline const TCHAR* const PathStain = TEXT("/Game/Web/Base/M_Web_Lit_Trans_2S.M_Web_Lit_Trans_2S");
	inline const TCHAR* const PathAdd = TEXT("/Game/Web/Base/M_Web_Unlit_Add_2S.M_Web_Unlit_Add_2S");
	inline const TCHAR* const PathTrim = TEXT("/Game/Signal47/Look/M_StationLook.M_StationLook");
	inline const TCHAR* const PathPosterPlane = TEXT("/Game/Signal47/Art/CinemaPosters/SM_CinemaPosterPlane.SM_CinemaPosterPlane");
	inline const TCHAR* const FarmBand = TEXT("M_Farm_GroundBand");
	inline const TCHAR* const FarmField = TEXT("M_Farm_WornField");

 FString FarmPath(const TCHAR* Name);

 FString PosterPath(const TCHAR* Name);
	inline const TCHAR* const CinemaPrints[][2] = { { TEXT("poster_s"), TEXT("MI_Cinema_DesertSky") }, { TEXT("poster_n"), TEXT("MI_Cinema_FridayMatinee") } };


 // LOOK-VOLUMES-20261123: a room's EV drawn after the tone pass on M_StationLook (display values, about the 2.2nd root of the scene's
 // light): darker by a gain (white and the mids down together, black stays black), lighter by a gamma through the mid grey (the mids
 // up, black and white held: nothing blown). Clamped to one EV either way. SkyKeep leaves the sky dome as it came in (make_look.py).
 struct FTrim { double Gain = 1, Gamma = 1; };	inline constexpr double TrimSkyKeep = 1000, TrimMid = .42, TrimMaxEv = 1;

 FTrim TrimOf(double Ev);

 // M_StationLook, if it is here and keeps the sky (a material built before SkyKeep would grade the star sky: then nothing is drawn)
 UMaterialInterface* TrimMaterial();

 // The switch for a building's boxes (null: none, as the radio station)
 bool* PPSwitch(const FString& Id);


 FString MeshPath(const FPlan& P, const FString& Part);


 FVector PlanWorld(const FBuilt& B, double BX, double BY, double BZ);

 FVector PlanDirUE(const FBuilt& B, const FVector& LocalB);

 FVector ToLocalB(const FBuilt& B, const FVector& WorldThree);

 double PlanBaseY(const FBuilt& B);

 void PlanBounds(const FBuilt& B, const FBox4& R, double& OutMinX, double& OutMaxX, double& OutMinZ, double& OutMaxZ);

 FS47Rect WalkRect(const FBuilt& B, const FBox4& R, double Z0, double Z1, const FString& Id);

 void AddWalkRects(TArray<FS47Rect>& Out, const FBuilt& B, const FBox4& R, double Z0, double Z1, const FString& Id);

 FS47Rect Zone(const FBuilt& B, const FBox4& R, const FString& Id);

 void Park(FS47Rect& C);


 // The descent from a slab to the ground: which way, how wide, how far.
 struct FDescent { FBox4 R; bool bAxisX = true; bool bDown = true; double Run = 0, Top = 0, Ground = 0; int32 Steps = 0; };
 double GroundAt(AS47Web* W, const FPlan& P, double BX, double BY);

 FDescent DescentOf(AS47Web* W, const FPlan& P, const FLink& L);


 void AddFloor(FBuilt& B, const FBox4& R, double Za, double Zb, bool bAxisX);


 UStaticMeshComponent* Cube(AS47Web* W, USceneComponent* Parent, int32 ParentNode, UStaticMesh* Mesh, UMaterialInterface* Mat, const FVector& AtThree, const FVector& SizeThree, const FString& Name, double PitchDeg = 0, bool bAxisX = true);
 const TSharedPtr<FJsonObject>& Look();

 // The look instance a step or walk material's name stands for (empty: none, the plain stone)
 FString WornPath(const FPlan& P, const FString& Name);

 UMaterialInterface* Worn(AS47Web* W, const FPlan& P, const FString& Name, double Metres, UMaterialInterface* Fallback);

 FString StepMaterial(const FPlan& P, const FLink& L, bool bCheek);


 void PoseDoor(const FBuilt& B, FDoorRt& Dr);

 FString DoorCollider(const FBuilt& B, const FDoor& Dr);

 void SyncDoor(FBuilt& B, FDoorRt& Dr);

 // Outside its hours a house with a closed_entry is locked from outside at every other exterior door. From inside every door opens
 // (nobody is ever locked in: the building rule), and the closed_entry door always does.
 bool Locked(const FBuilt& B, const FDoor& Dr);

 // One of this module's own doors used (not the main one: that is S47CalicheAccess's).
 void UseOwnDoor(const FString& Building, int32 Index);


 // The building's floors handed to the walker (AS47Props: asked first, the one not more than a metre over the feet).
 void LayFloors(const FBuilt& B);

 // The old station's props out of the world (once; again only if S47Props has placed them anew).
 void RetireOld(FBuilt& B);


 // Old walk boxes of the lot: the old solid building, its stoop, whatever of the old town stood inside the new footprint.
 int32 ClearOld(AS47Web* W, const FPlan& P);


 // ---- LOOK-LIFT-20261118: the light recipe (LUMEN.md), read from Config/TownRemodel/_look.json
 int32 LightMode();

 const TSharedPtr<FJsonObject>& Look();

 double LookNum(const TCHAR* Key, double Default);


 // TOWN-LOOK4-20261119 (critic, look3 tour 044/045/061/073/089: «night interiors near black when closed»): _look.json's lights.
 // light_overrides.<building>.<light id>: fields of a contract light replaced (type, cone, radius, lumens, reach, color, aim, on);
 // practicals.<building>.own: contract lights that are practicals; practicals.<building>.add: practicals of its own, rows as the
 // contract's lights rows (frame B metres). A practical burns at its own level (PracticalLevel) times practical_share, is not
 // calibrated with its room and does not light its room's fixtures' glow. Never shadowed (perf rules, look2).
 void ReadLookLight(const TSharedPtr<FJsonObject>& O, FLight& L);

 void ApplyLookLights(FPlan& P);

 // A room's target level: the contract's lux, else _look.json's lux.<building>.<room> (or its "*"), else by the room's kind.
 double LookLux(const FString& Building, const FRoom& R);

 // Which of the contract's shadowed lights keep their shadow (LUMEN.md 4): one troffer per room (rank 0, else the one nearest the
 // room's middle), at most three bare bulbs per room, six in all per room, one per facade outside; lower shadow_rank first.
 TSet<int32> ShadowPick(const FPlan& P);

 // One contract light as the component its fixture is (LUMEN.md 4). Not registered; the caller places, aims and registers it.
 ULocalLightComponent* Shaped(AS47Web* W, const FPlan& P, const FLight& L, bool bShadow);

 // D44-20261110 (S47Props): a Nanite mesh whose base material is not marked for Nanite draws grey in the packaged game: drawn from its
 // ordinary mesh then, and said once.
 void NaniteGuard(UStaticMeshComponent* C, const FString& Building, const FString& Part);


 void GroundDecal(AS47Web* W, const FPlan& P, USceneComponent* Parent, UMaterialInterface* Mat, const FVector2D& A, const FVector2D& Bp, double HalfAcross, int32 Sort, const FString& Name);


 // TOWN-LOOK2-20261119 (critic: «the ground ... the weak point»; item 3): the footing, with the farm's own ground decals (S47FarmWorld,
 // Tools/farmbuildings/ground_decals.py): the soil band against the walls (M_Farm_GroundBand, 1.8 m across the wall line, in pieces of
 // at most 4 m so it follows the land), worn patches in the corners and before each exterior door (M_Farm_WornField). Tinted as the
 // farm's are and toned with the day (ToneGround). In front only where the lot is not asphalt (_look.json ground.front).
 // s47.TownRemodelGround 0: none.
 struct FGroundTone { TWeakObjectPtr<UMaterialInstanceDynamic> Mid; FLinearColor Tint; };	extern TArray<FGroundTone> GroundTones;
	extern float GroundDay;

 int32 GroundStrips(AS47Web* W, const FPlan& P, USceneComponent* Parent);

 // The ground decals' tone follows the day as the farm's do (S47FarmWorld ToneFarmDecals: the soil by day .781 .785 .765, by night 4.17 3.28 2.96).
 void ToneGround(US47Main* M);

 // The highway's shoulder on a building's front side, world three-space x (the road's origin is world x 8000, the shoulder
 // S47RoadTerrain::HWY.Shoulder = 6 m out from the centre line): where the street lot ends, the front kit's lot edges and the ground pad's bank stop.
 double RoadEdgeX(const FPlan& P);

 // The street lot in front (S47Lived's LivedLot_<room>, laid from the old building's assembly footprint) put under the new front:
 // across the new footprint and out from the new facade to the shoulder. Once per world, when S47Lived has made it.
 bool MoveLot(AS47Web* W, const FPlan& P);
	extern double LotLift;

 double SurfaceAt(AS47Web* W, const FPlan& P, double BX, double BY, const TArray<const UPrimitiveComponent*>* Ignore = nullptr);

 UMaterialInterface* FarmGround(const TCHAR* Name);

 UMaterialInstanceDynamic* GroundMid(AS47Web* W, UMaterialInterface* Asset, const FLinearColor& Tint, double Opacity);

 // A stain lying on the land as a thin lit translucent disc (the town's M_Web_Lit_Trans_2S, flat colour and Opacity) stretched to an
 // oval: the street lots are slabs of their own a hand over the land that the farm's soil decals do not paint (look4 N1-N4: neither
 // the decals nor a sheet on the measured land were seen there). Oil keeps a defined edge as a real spill does. From A to B (frame B
 // metres), HalfAcross to each side, 2 cm over the surface the eye sees (SurfaceAt).
 UMaterialInstanceDynamic* StainMid(AS47Web* W, const FLinearColor& Tint, double Strength);

 void MeshStain(AS47Web* W, const FPlan& P, USceneComponent* ParentComp, int32 Parent, UMaterialInterface* Mat, const FVector2D& A, const FVector2D& Bp, double HalfAcross, const FString& Name, const TArray<const UPrimitiveComponent*>* Ignore = nullptr);


 // TOWN-REMODEL-20261112: continuous, non-overlapping front walk slabs, kerbs and recessed joint backing strips.
 // Adjacent slabs share NodeTop[i] at each joint (no vertical step jumps on sloping unpadded lots such as radio/cinema),
 // the main slab stops at the inner kerb face (no coplanar slab/kerb Z-fighting), and interior 12 mm expansion joints
 // sit over a recessed dark joint strip so no open air slit cuts through to the ground.
 struct FFrontWalkSlab
 {
  double Y0 = 0, Y1 = 0, TopA = 0, TopB = 0, Bottom = 0, RollDeg = 0, SlopeLen = 0, SlabLen = 0;
  FVector SlabCenter = FVector::ZeroVector, SlabSize = FVector::ZeroVector;
  FVector KerbCenter = FVector::ZeroVector, KerbSize = FVector::ZeroVector;
 };
 struct FFrontWalkJoint
 {
  double Y = 0, Top = 0, JointTop = 0, Bottom = 0;
  FVector SlabCenter = FVector::ZeroVector, SlabSize = FVector::ZeroVector;
  bool bHasKerbStrip = false;
  FVector KerbCenter = FVector::ZeroVector, KerbSize = FVector::ZeroVector;
 };
 struct FFrontWalkLayout
 {
  double SlabW = 0, KerbW = 0, Seg = 0;
  TArray<double> NodeTop;
  TArray<FFrontWalkSlab> Slabs;
  TArray<FFrontWalkJoint> Joints;
  bool bValid = false;
 };
 FFrontWalkLayout BuildFrontWalkLayout(double X0, double X1, double FrontSign, double Y0, double Y1, double SlabTargetM, double ProudM, double KerbUpM,
  TFunctionRef<void(double X, double Y, double& OutSurfaceZ, double& OutGroundZ)> SampleFn);


 int32 FrontKit(AS47Web* W, const FPlan& P, USceneComponent* ParentComp, int32 Parent, UStaticMesh* CubeMesh, UMaterialInterface* Fallback, int32& Decals, const TArray<const UPrimitiveComponent*>* Ignore = nullptr);


 // CALICHE-GROUND-20261112 (s47.town.GroundFeedSheriff): the Feed & Seed and the sheriff's substation set in the ground as the school,
 // Mesa Diner V2 and the church are (S47GroundEdits): the land under the footprint, its platforms, the links' feet, the ground props and
 // the front walk level at the ground floor less proud_m (two risers: the floor stands proud, every door keeps a step or two, no door is
 // under the land), and over Bank metres round it a smooth bank back to the land as it lies, as shallow as slope (the truck's grade,
 // smoothstep's steepest point counted) lets within bank_min_m..bank_max_m. Config/TownRemodel/_look.json ground_pad.<building>.
 // Registered before anything of the building measures the land, so the descents (steps, ramps), the front kit's slabs and kerb, the
 // footing's decals, the street lot and the ground props all seat on the pad as they seat on the land today; the walker, the truck and
 // the plants follow SurfaceY. The drawn ground mesh follows once Tools/freeformterrain/site_ground.py has cut the same list into it
 // (S47GroundEdits::Baked; until then the log says NOT in the ground mesh). 0 (default): nothing registered, the land as today.
 const TCHAR* GroundPadSite(const FString& Id);
	extern TSet<FString> GroundPadsSet;

 struct FGroundPadPlan { FBox4 R; double Y = 0, Bank = 4, Worst = 0, Grade = 0, Room = 1e9; bool bOk = false, bCapped = false, bPulled = false; };	extern TSet<FString> GroundPadsSkipped;
   // asked for (s47.town.GroundFeedSheriff 1) but not in the ground mesh: not registered
 FGroundPadPlan PlanGroundPad(AS47Web* W, const FPlan& P);

 void GroundPad(AS47Web* W, const FPlan& P);


 bool Stand(US47Main* M, FBuilt& B);


 // How lit one switch group is now: business hours, the dark, the town's power and whether anyone is in.
 // Whether Earl's show is on the air now: the town's day when it runs (S47TownDay::Present: his own plan, midnight to four), else
 // the Night Line's hours, exactly as FS47TripoNpcs seats him.
 bool OnAirNow();

 double LevelOf(const FBuilt& B, const FString& On, bool bInside, double Hour, double Dark);

 // Soft optical halo on lit exterior porch/wall/door/dock point lamp heads at night (dark in daytime, power loss, blackout or lamp wave).
 void SyncExtHalo(FLightRt& Rt, const FLight& Pl, double LevelK, double DarkK);

 // look4: a practical's level: onair while Earl is on the air, closed while the house is shut and it is dark, night in the dark,
 // always; the town's power holds it (a blackout, a flicker), not whether anyone is in (a lamp left burning).
 double PracticalLevel(const FBuilt& B, const FString& On, double Dark);

 void ApplyLights(US47Main* M, FBuilt& B);


 // The flicker curves (LUMEN.md 6): deterministic from the light's phase and the game's own running time (a paused game, a still light).
 double FlickerAt(const FString& Name, double T);
	extern double FlickerClock;

 // The film: picture and sound only while the house is open (the show glow lit); the sound from behind the screen, through the hall
 // doors duller when the player is not in the hall.
 void DriveFilm(US47Main* M);

 // The moths of every standing building: the eight nearest lit lamps within 60 m of the player swarm (NIAGARA.md budget), by the
 // canopy's rule (none by day, in rain, in a strong wind; half on low effects).
 void DriveFx(US47Main* M);

 // look2 (LUMEN.md 7): how far the hooks hold a group down now: its own level and the room's, a spell of a curve, a blackout (all but
 // "always"), the street's lamp wave passing the building (S47Town::LampWave, the event script's light beat "town").
 double GroupMul(const FBuilt& B, const FString& On, const FString& Room, double Now, double Phase);

 void Flicker(US47Main* M);

 // NEON-20261119: every neon glow each frame: the owner's level (the hours, the town's power, ApplyLights' G.Now) times the hooks
 // (GroupMul: a group's level, a flicker spell, a blackout, the lamp wave) times the tube's own shimmer and stutter; the colour
 // through S47Neon::Tone. Off (s47.neon 0): G.Now times the hooks, as Flicker gave it, and the imported core.
 void DriveNeon(US47Main* M);

 // look2: the beam, haze, steam and motes (NIAGARA.md budget: the six nearest wanted within 45 m), and the ground haze by night.
 void DriveFx2(US47Main* M);


 // REFACTOR-C-20261119 (Tom 19 Nov: «Fjern de gamle byggene»): all four stand, always. The switch back to the old buildings
 // (-S47TownRemodelOff, s47.TownRemodel, -S47TownRemodel=<list>) and their TB2 parts are gone; a building whose contract or
 // meshes fail still leaves its room to S47CalicheAccess and says so.
 TSet<FString> Asked();
}
}
