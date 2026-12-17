// TOWN-REMODEL-20261118: the four rebuilt Caliche buildings stood up from their contracts (S47TownRemodel.h, S47TownRemodelPlan.h).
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
#include "Misc/App.h"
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

DEFINE_LOG_CATEGORY_STATIC(LogS47TownRemodel, Log, All);

// A contract gives each fixture's real output (a 2x4 troffer 2600 lm, a can 700). The game's interiors are exposed for far less (the
// old lobby and studio had 650 lm between them; a room in S47CalicheAccess has one 650 lm lamp): the same share of every fixture.
static TAutoConsoleVariable<float> CVarTownRemodelLight(TEXT("s47.TownRemodelLight"), .1f,
 TEXT("TOWN-REMODEL-20261118: the share of a contract's fixture lumens that the rebuilt buildings' lights give in the game (0.1: a 2600 lm troffer is 260 lm)."));
static TAutoConsoleVariable<float> CVarTownRemodelLightRect(TEXT("s47.TownRemodelLightRect"), .06f,
 TEXT("TOWN-REMODEL-20261118: the same share for ceiling troffers and tubes (type rect, tube): they fill white rooms, which clip sooner than a spot's pool does."));
static TAutoConsoleVariable<float> CVarTownRemodelGlow(TEXT("s47.TownRemodelGlow"), 1.f,
 TEXT("TOWN-REMODEL-20261118: scales the rebuilt buildings' switched emissive slots (lamp faces, signs)."));
// LOOK-LIFT-20261118 (Tom: «trenger virkelig et løft med teksturer og Lumen, Nanite og Niagara»; recipe LUMEN.md 2, 4, 6). Mode 1: each
// room is lit to a target level (rooms[].lux, else Config/TownRemodel/_look.json by building and room, else by kind) from the lumens
// that are on in it; the fixtures get their shapes (source size, cone, colour temperature, one shadow per troffer room, a cap of six),
// a draw distance, and the flicker the contract names. Mode 0: as before (the flat shares above). The shapes are made when the building
// stands: switch the mode on the command line (-S47TownRemodelLightMode=0) for a before picture.
static TAutoConsoleVariable<int32> CVarTownRemodelFx(TEXT("s47.TownRemodelFx"), 1,
 TEXT("LOOK-LIFT-20261118: 1 (default) the rebuilt buildings' contract effects (moths at the door lamps); 0 none. Read when a building stands. -S47FxOff turns every effect off."));
static TAutoConsoleVariable<int32> CVarTownRemodelLightMode(TEXT("s47.TownRemodelLightMode"), 1,
 TEXT("LOOK-LIFT-20261118: 1 (default) lights each rebuilt room to its target level with shaped fixtures and flicker; 0 the flat shares of s47.TownRemodelLight/LightRect."));

static TAutoConsoleVariable<float> CVarTownRemodelHaze(TEXT("s47.TownRemodelHaze"), 1.f,
 TEXT("TOWN-LOOK2-20261119: the night's thin ground haze round each rebuilt building, times this (0: none; read when it stands for 0)."));
static TAutoConsoleVariable<float> CVarTownRemodelBeam(TEXT("s47.TownRemodelBeam"), 1.f,
 TEXT("TOWN-LOOK3-20261119: the cinema projector's visible beam (soft crossed planes, port to screen, only while the film runs), times this (0: none; read when it stands for 0)."));
static TAutoConsoleVariable<int32> CVarTownRemodelExposure(TEXT("s47.TownRemodelExposure"), 1,
 TEXT("TOWN-LOOK2-20261119: 1 (default) each rebuilt building's rooms get their own exposure (Config/TownRemodel/_look.json exposure; exposure only, no grade); 0 none. Read when it stands."));
static TAutoConsoleVariable<float> CVarTownRemodelShadowNear(TEXT("s47.TownRemodelShadowNear"), 4.f,
 TEXT("TOWN-LOOK2-20261119: a rebuilt building's room lights cast shadows only with the player within this many metres of it (inside, at a door or a window; 0: always). Measured 19 Nov: the sheriff's six from the street at noon cost 1.2 ms."));
// CALICHE-GROUND-20261112 (Docs/Active/TODO.md): the Feed & Seed and the sheriff set in the ground (GroundPad below)
static TAutoConsoleVariable<int32> CVarGroundFeedSheriff(TEXT("s47.town.GroundFeedSheriff"), 1,
 TEXT("CALICHE-GROUND-20261112: 1 (default) the Feed & Seed's and the sheriff's land is levelled under them (a pad at the floor less two risers over the footprint, platforms, steps' feet, ground props and front walk, a smooth bank back to the land; Config/TownRemodel/_look.json ground_pad), the steps, walk and props seated on it; 0 the land as before. Read when a building stands (start or a new world). The drawn ground mesh follows only once site_ground.py has baked it."));
static TAutoConsoleVariable<int32> CVarTownRemodelGround(TEXT("s47.TownRemodelGround"), 1,
 TEXT("TOWN-LOOK2-20261119: 1 (default) the rebuilt buildings stand in a strip of the town's gravel and the street lot is moved under the new front; 0 as before. Read when a building stands."));
// LOOK-VOLUMES-20261123 (Tom 23 Nov: «ja»): the exposure boxes drawn at last, one switch per place (S47TownRemodel.h FLookVolume)
static TAutoConsoleVariable<int32> CVarPPCinema(TEXT("s47.look.PPCinema"), 1,
 TEXT("LOOK-VOLUMES-20261123 (Tom 23 Nov): 1 (default) the Plaza cinema's exposure box (Config/TownRemodel/_look.json exposure.cinema: the hall +0.3 EV) is drawn, as a trim after the tone pass with the star sky kept; 0: as before (the box has no body and is never drawn). Live."));
static TAutoConsoleVariable<int32> CVarPPFeed(TEXT("s47.look.PPFeed"), 1,
 TEXT("LOOK-VOLUMES-20261123 (Tom 23 Nov): 1 (default) the Feed & Seed's exposure box (_look.json exposure.feed: the building +0.3 EV) is drawn, as a trim after the tone pass with the star sky kept; 0: as before (never drawn). Live."));
static TAutoConsoleVariable<int32> CVarPPSheriff(TEXT("s47.look.PPSheriff"), 1,
 TEXT("LOOK-VOLUMES-20261123 (Tom 23 Nov): 1 (default) the sheriff's substation's exposure box (_look.json exposure.sheriff: the building -0.2 EV) is drawn, as a trim after the tone pass with the star sky kept; 0: as before (never drawn). Live."));
// ASYNC-TOWN-20261123 (S47TownRemodel.h ArmPreload)
static TAutoConsoleVariable<int32> CVarAsyncTown(TEXT("s47.startup.AsyncTown"), 1,
 TEXT("ASYNC-TOWN-20261123: 1 (default) every asset the four rebuilt buildings' Init loads by name (their parts, with the materials and textures they bring, the step and walk materials, the shared meshes) is asked for asynchronously when the map's world starts, and Init waits only for what has not come in yet; 0 exactly as before (Init loads each one synchronously as it comes to it). -S47NoAsyncTown: 0. Read at each map load and at Init."));

namespace S47TownRemodel
{
namespace
{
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
 };
 TMap<FString, FBuilt> Built;
 TWeakObjectPtr<US47Main> Main;
 IS47DriveArea* TruckFor = nullptr;
 TWeakPtr<FS47TownLevel> LightOwner; // the TownLevel driving this Built array
 TWeakObjectPtr<AS47Web> InitFor; // the world Init last ran for
 float LastDark = -2.f; double LastHour = -1, LastLamp = -1; bool bLastAir = false;

 FBuilt* Find(const FString& Id)
 {
  const FDecided* D = Decided(Id);
  return D ? Built.Find(D->Id) : nullptr;
 }
 FBuilt* FindOn(const FString& Id) { FBuilt* B = Find(Id); return B && B->bOn ? B : nullptr; }

 // ASYNC-TOWN-20261123: every load by name on Init's way goes through LoadNamed, and is noted while Init runs (with
 // s47.startup.AsyncTown 1), so the preload's list can be held to what Init really asked for. The same LoadObject as before.
 bool bNoting = false;
 TArray<FString> Noted;
 void NoteLoad(const FString& ObjectPath) { if (bNoting) Noted.AddUnique(ObjectPath); }
 template <class T> T* LoadNamed(const FString& ObjectPath, uint32 Flags = LOAD_None) { NoteLoad(ObjectPath); return LoadObject<T>(nullptr, *ObjectPath, nullptr, Flags); }
 // What Init loads by name beside the contracts' parts and look materials (each is on the preload's list)
 const TCHAR* const PathCube = TEXT("/Engine/BasicShapes/Cube.Cube");
 const TCHAR* const PathDisc = TEXT("/Engine/BasicShapes/Cylinder.Cylinder");
 const TCHAR* const PathPlane = TEXT("/Engine/BasicShapes/Plane.Plane");
 const TCHAR* const PathLit = TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque");
 const TCHAR* const PathStain = TEXT("/Game/Web/Base/M_Web_Lit_Trans_2S.M_Web_Lit_Trans_2S");
 const TCHAR* const PathAdd = TEXT("/Game/Web/Base/M_Web_Unlit_Add_2S.M_Web_Unlit_Add_2S");
 const TCHAR* const PathTrim = TEXT("/Game/Signal47/Look/M_StationLook.M_StationLook");
 const TCHAR* const PathPosterPlane = TEXT("/Game/Signal47/Art/CinemaPosters/SM_CinemaPosterPlane.SM_CinemaPosterPlane");
 const TCHAR* const FarmBand = TEXT("M_Farm_GroundBand");
 const TCHAR* const FarmField = TEXT("M_Farm_WornField");
 FString FarmPath(const TCHAR* Name) { return FString::Printf(TEXT("/Game/FarmBuildings/Materials/%s.%s"), Name, Name); }
 FString PosterPath(const TCHAR* Name) { return FString::Printf(TEXT("/Game/Signal47/Art/CinemaPosters/%s.%s"), Name, Name); }
 // (the Plaza's two poster prints: the anchor each hangs on, its material)
 const TCHAR* const CinemaPrints[][2] = { { TEXT("poster_s"), TEXT("MI_Cinema_DesertSky") }, { TEXT("poster_n"), TEXT("MI_Cinema_FridayMatinee") } };

 // LOOK-VOLUMES-20261123: a room's EV drawn after the tone pass on M_StationLook (display values, about the 2.2nd root of the scene's
 // light): darker by a gain (white and the mids down together, black stays black), lighter by a gamma through the mid grey (the mids
 // up, black and white held: nothing blown). Clamped to one EV either way. SkyKeep leaves the sky dome as it came in (make_look.py).
 struct FTrim { double Gain = 1, Gamma = 1; };
 constexpr double TrimSkyKeep = 1000, TrimMid = .42, TrimMaxEv = 1;
 FTrim TrimOf(double Ev)
 {
  FTrim T;
  const double K = FMath::Pow(2.0, FMath::Clamp(FMath::IsFinite(Ev) ? Ev : 0.0, -TrimMaxEv, TrimMaxEv) / 2.2);
  if (K < 1) T.Gain = K;
  else if (K > 1) T.Gamma = FMath::Loge(TrimMid) / FMath::Loge(FMath::Min(TrimMid * K, .9));
  return T;
 }
 // M_StationLook, if it is here and keeps the sky (a material built before SkyKeep would grade the star sky: then nothing is drawn)
 UMaterialInterface* TrimMaterial()
 {
  const FString Path(PathTrim);
  NoteLoad(Path);
  if (!FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(Path))) return nullptr;
  UMaterialInterface* Mat = LoadObject<UMaterialInterface>(nullptr, *Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
  float Keep = 0.f;
  return Mat && Mat->GetScalarParameterValue(FName(TEXT("SkyKeep")), Keep) ? Mat : nullptr;
 }
 // The switch for a building's boxes (null: none, as the radio station)
 TAutoConsoleVariable<int32>* PPSwitch(const FString& Id)
 {
  return Id == TEXT("cinema") ? &CVarPPCinema : Id == TEXT("feed") ? &CVarPPFeed : Id == TEXT("sheriff") ? &CVarPPSheriff : nullptr;
 }

 FString MeshPath(const FPlan& P, const FString& Part) { return FString::Printf(TEXT("/Game/TownRemodel/%s%s/%s.%s"), P.bSide ? TEXT("_Forced_") : TEXT(""), P.D->Access, *Part, *Part); }

 FVector PlanWorld(const FBuilt& B, double BX, double BY, double BZ)
 {
  if (const UStaticMeshComponent* Frame = B.CountyFrame.Get())
   return S47Three::ToThree(Frame->GetComponentTransform().TransformPosition(FVector(BX * 100., -BY * 100., BZ * 100.)));
  return B.Plan.World(BX, BY, BZ);
 }
 FVector PlanDirUE(const FBuilt& B, const FVector& LocalB)
 {
  const FVector LocalUE(LocalB.X, -LocalB.Y, LocalB.Z);
  if (const UStaticMeshComponent* Frame = B.CountyFrame.Get())
   return Frame->GetComponentTransform().TransformVectorNoScale(LocalUE);
  return LocalUE;
 }
 FVector ToLocalB(const FBuilt& B, const FVector& WorldThree)
 {
  if (const UStaticMeshComponent* Frame = B.CountyFrame.Get())
  {
   const FVector Local = Frame->GetComponentTransform().InverseTransformPosition(S47Three::ToUE(WorldThree)) / 100.;
   return FVector(Local.X, -Local.Y, Local.Z);
  }
  return FVector(WorldThree.X - B.Plan.Root.X, B.Plan.Root.Z - WorldThree.Z, WorldThree.Y - B.Plan.Root.Y);
 }
 double PlanBaseY(const FBuilt& B)
 {
  if (const UStaticMeshComponent* Frame = B.CountyFrame.Get())
   return Frame->GetComponentLocation().Z / 100.;
  return B.Plan.Root.Y;
 }
 void PlanBounds(const FBuilt& B, const FBox4& R, double& OutMinX, double& OutMaxX, double& OutMinZ, double& OutMaxZ)
 {
  if (!B.CountyFrame.IsValid())
  {
   OutMinX = B.Plan.Root.X + R.X0; OutMaxX = B.Plan.Root.X + R.X1;
   OutMinZ = B.Plan.Root.Z - R.Y1; OutMaxZ = B.Plan.Root.Z - R.Y0;
   return;
  }
  OutMinX = OutMinZ = 1e12;
  OutMaxX = OutMaxZ = -1e12;
  for (const double BX : { R.X0, R.X1 })
   for (const double BY : { R.Y0, R.Y1 })
   {
    const FVector W = PlanWorld(B, BX, BY, 0.);
    OutMinX = FMath::Min(OutMinX, W.X); OutMaxX = FMath::Max(OutMaxX, W.X);
    OutMinZ = FMath::Min(OutMinZ, W.Z); OutMaxZ = FMath::Max(OutMaxZ, W.Z);
   }
 }
 FS47Rect WalkRect(const FBuilt& B, const FBox4& R, double Z0, double Z1, const FString& Id)
 {
  FS47Rect C;
  PlanBounds(B, R, C.MinX, C.MaxX, C.MinZ, C.MaxZ);
  const double BaseY = PlanBaseY(B);
  C.MinY = BaseY + Z0; C.MaxY = BaseY + Z1; C.Id = Id;
  return C;
 }
 void AddWalkRects(TArray<FS47Rect>& Out, const FBuilt& B, const FBox4& R, double Z0, double Z1, const FString& Id)
 {
  if (const UStaticMeshComponent* Frame = B.CountyFrame.Get())
  {
   const FVector Ex = Frame->GetComponentTransform().GetUnitAxis(EAxis::X);
   const bool bRotated = FMath::Abs(Ex.X) > .02 && FMath::Abs(Ex.Y) > .02;
   const double SpanX = R.X1 - R.X0, SpanY = R.Y1 - R.Y0;
   if (bRotated && FMath::Max(SpanX, SpanY) > .6)
   {
    const bool bLongX = SpanX >= SpanY;
    const int32 Slices = FMath::Clamp(FMath::CeilToInt32((bLongX ? SpanX : SpanY) / .35), 1, 64);
    for (int32 K = 0; K < Slices; ++K)
    {
     const double T0 = double(K) / Slices, T1 = double(K + 1) / Slices;
     const FBox4 Sub = bLongX
      ? FBox4{ FMath::Lerp(R.X0, R.X1, T0), FMath::Lerp(R.X0, R.X1, T1), R.Y0, R.Y1 }
      : FBox4{ R.X0, R.X1, FMath::Lerp(R.Y0, R.Y1, T0), FMath::Lerp(R.Y0, R.Y1, T1) };
     Out.Add(WalkRect(B, Sub, Z0, Z1, Id));
    }
    return;
   }
  }
  Out.Add(WalkRect(B, R, Z0, Z1, Id));
 }
 FS47Rect Zone(const FBuilt& B, const FBox4& R, const FString& Id)
 {
  const double BaseY = PlanBaseY(B);
  return WalkRect(B, R, -1e9 - BaseY, 1e9 - BaseY, Id);
 }
 void Park(FS47Rect& C) { C.bEnabled = false; C.MinX = C.MinZ = 1e9; C.MaxX = C.MaxZ = 1e9 + .01; }

 // The descent from a slab to the ground: which way, how wide, how far.
 struct FDescent { FBox4 R; bool bAxisX = true; bool bDown = true; double Run = 0, Top = 0, Ground = 0; int32 Steps = 0; };
 double GroundAt(AS47Web* W, const FPlan& P, double BX, double BY)
 {
  const FVector O = W->Obj(TEXT("world.town.group")).WorldPosition();
  return O.Y + S47RoadTerrain::SurfaceY(P.Root.X + BX - O.X, P.Root.Z - BY - O.Z);
 }
 FDescent DescentOf(AS47Web* W, const FPlan& P, const FLink& L)
 {
  FDescent Out;
  const FDoor* Dr = P.Door(L.Door);
  Out.Top = P.Root.Y + (Dr ? Dr->Floor : 0);
  Out.bAxisX = L.Dir.EndsWith(TEXT("x"));
  const double Sign = L.Dir.StartsWith(TEXT("-")) ? -1 : 1;
  const double Edge = Out.bAxisX ? (Sign > 0 ? L.Top.X1 : L.Top.X0) : (Sign > 0 ? L.Top.Y1 : L.Top.Y0);
  const double Mid = Out.bAxisX ? (L.Top.Y0 + L.Top.Y1) / 2 : (L.Top.X0 + L.Top.X1) / 2;
  const auto Ground = [&](double Along) { return Out.bAxisX ? GroundAt(W, P, Edge + Sign * Along, Mid) : GroundAt(W, P, Mid, Edge + Sign * Along); };
  // The ground is measured at the foot, and the foot is where the steps end: twice round settles it.
  double G = Ground(1.0), Run = 0;
  for (int32 Pass = 0; Pass < 2; ++Pass)
  {
   const double Drop = FMath::Abs(Out.Top - G);
   // (risers of at most 18 cm, as a builder sets them out: 1.3 m is eight of 16 cm, not a stair of 17 cm and a sliver)
   Out.Steps = Drop < .05 ? 0 : FMath::Clamp(FMath::CeilToInt32(Drop / .18), 1, 40);
   Run = L.bRamp ? FMath::Max(L.Run, Drop / .12) : Out.Steps * .30;
   G = Ground(Run + .3);
  }
  Out.Ground = G; Out.Run = FMath::Abs(Out.Top - G) < .05 ? 0 : Run; Out.bDown = G <= Out.Top;
  const double A = Edge, B = Edge + Sign * FMath::Max(Out.Run, .01), H = L.Width / 2;
  Out.R = Out.bAxisX ? FBox4{ FMath::Min(A, B), FMath::Max(A, B), Mid - H, Mid + H } : FBox4{ Mid - H, Mid + H, FMath::Min(A, B), FMath::Max(A, B) };
  return Out;
 }

 void AddFloor(FBuilt& B, const FBox4& R, double Za, double Zb, bool bAxisX)
 {
  FFloorRt F;
  PlanBounds(B, R, F.MinX, F.MaxX, F.MinZ, F.MaxZ);
  const double BaseY = PlanBaseY(B);
  if (FMath::IsNearlyEqual(Za, Zb, 1e-6))
  {
   F.bAxisZ = false;
   F.Y0 = F.Y1 = BaseY + Za;
  }
  else
  {
   const FVector Dir = PlanDirUE(B, bAxisX ? FVector(1, 0, 0) : FVector(0, 1, 0));
   if (FMath::Abs(Dir.X) >= FMath::Abs(Dir.Y))
   {
    F.bAxisZ = false;
    F.Y0 = BaseY + (Dir.X >= 0 ? Za : Zb);
    F.Y1 = BaseY + (Dir.X >= 0 ? Zb : Za);
   }
   else
   {
    F.bAxisZ = true;
    F.Y0 = BaseY + (Dir.Y >= 0 ? Za : Zb);
    F.Y1 = BaseY + (Dir.Y >= 0 ? Zb : Za);
   }
  }
  B.Floors.Add(F);
 }

 UStaticMeshComponent* Cube(AS47Web* W, USceneComponent* Parent, int32 ParentNode, UStaticMesh* Mesh, UMaterialInterface* Mat, const FVector& AtThree, const FVector& SizeThree, const FString& Name, double PitchDeg = 0, bool bAxisX = true)
 {
  UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(W);
  C->SetupAttachment(Parent); C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(Mesh); C->SetMaterial(0, Mat);
  C->SetCollisionEnabled(ECollisionEnabled::QueryOnly); C->SetCollisionResponseToAllChannels(ECR_Ignore); C->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
  C->SetReceivesDecals(false); // (look2: the ground's strips and lots are projected down; they paint the land, not the steps)
  C->RegisterComponent();
  C->SetWorldLocation(S47Three::ToUE(AtThree));
  // (three x, y up, z) is Unreal (x, z, y): a slope along x pitches, along z rolls.
  C->SetWorldRotation(bAxisX ? FRotator(PitchDeg, 0, 0) : FRotator(0, 0, PitchDeg));
  C->SetWorldScale3D(FVector(SizeThree.X, SizeThree.Z, SizeThree.Y));
  W->AdoptNode(C, ParentNode, Name);
  return C;
 }

 // TOWN-LOOK2-20261119 (feed findings 1-2, critic: «not flat grey»): the generated steps, cheeks and ramps wear one of the building's
 // own look instances (the link's material, else _look.json steps.<building>), its UV scale times the piece's size, since the cube's
 // faces are one repeat each (the geometric mean of the face: a 3 x 0.3 m tread is neither stretched nor squeezed more than 3x).
 const TSharedPtr<FJsonObject>& Look();
 // The look instance a step or walk material's name stands for (empty: none, the plain stone)
 FString WornPath(const FPlan& P, const FString& Name)
 {
  if (Name.IsEmpty() || P.bSide) return FString();
  // (look6: "<Folder>/<Material>" takes another rebuilt building's material, as the feed's front walk takes the sheriff's concrete)
  FString Folder = P.D->Access, Leaf = Name;
  if (FString F2, L2; Name.Split(TEXT("/"), &F2, &L2) && !F2.IsEmpty() && !L2.IsEmpty()) { Folder = F2; Leaf = L2; }
  return FString::Printf(TEXT("/Game/TownRemodel/%s/Materials/%s.%s"), *Folder, *Leaf, *Leaf);
 }
 UMaterialInterface* Worn(AS47Web* W, const FPlan& P, const FString& Name, double Metres, UMaterialInterface* Fallback)
 {
  const FString Path = WornPath(P, Name);
  if (Path.IsEmpty()) return Fallback;
  UMaterialInterface* Base = LoadNamed<UMaterialInterface>(Path, LOAD_NoWarn | LOAD_Quiet);
  if (!Base) { UE_LOG(LogS47TownRemodel, Warning, TEXT("S47: town remodel %s: step material %s is not imported; plain stone"), *P.Id, *Name); return Fallback; }
  float Uv = 1, Macro = 1.f / 7.3f, Macro2 = 1.f / 3.1f;
  Base->GetScalarParameterValue(FMaterialParameterInfo(TEXT("UVScale")), Uv);
  Base->GetScalarParameterValue(FMaterialParameterInfo(TEXT("MacroScale")), Macro);
  Base->GetScalarParameterValue(FMaterialParameterInfo(TEXT("MacroScale2")), Macro2);
  UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(Base, W);
  const float K = float(FMath::Max(.05, Metres));
  Mid->SetScalarParameterValue(TEXT("UVScale"), Uv * K); Mid->SetScalarParameterValue(TEXT("MacroScale"), Macro * K); Mid->SetScalarParameterValue(TEXT("MacroScale2"), Macro2 * K);
  return Mid;
 }
 FString StepMaterial(const FPlan& P, const FLink& L, bool bCheek)
 {
  const TArray<TSharedPtr<FJsonValue>>* Row = nullptr;
  const TSharedPtr<FJsonObject> Steps = S47J::Obj(Look(), TEXT("steps"));
  FString Tread, Cheek;
  if (Steps && Steps->TryGetArrayField(P.Id, Row) && Row && Row->Num() >= 2) { Tread = (*Row)[0]->AsString(); Cheek = (*Row)[1]->AsString(); }
  if (!L.Material.IsEmpty()) Tread = L.Material;
  return bCheek ? (Cheek.IsEmpty() ? Tread : Cheek) : Tread;
 }

 void PoseDoor(const FBuilt& B, FDoorRt& Dr)
 {
  const FDoor& Pd = B.Plan.Doors[Dr.Plan];
  const UStaticMeshComponent* Frame = B.CountyFrame.Get();
  const FQuat FrameQuat = Frame ? Frame->GetComponentQuat() : FQuat::Identity;
  for (int32 I = 0; I < Dr.Leaves.Num(); ++I)
   if (UStaticMeshComponent* C = Dr.Leaves[I].Get())
   {
    const FDoorLeaf& L = Pd.Leaves[I];
    C->SetWorldLocation(S47Three::ToUE(PlanWorld(B, L.HX, L.HY, Pd.Floor)));
    // The contract's swing turns counter-clockwise seen from above in its frame (y north); Unreal's y runs south: the yaw is the other way.
    C->SetWorldRotation((FrameQuat * FQuat(FRotator(0, -L.Swing * Dr.K, 0))).Rotator());
   }
 }
 FString DoorCollider(const FBuilt& B, const FDoor& Dr) { return Dr.Use.IsEmpty() ? FString::Printf(TEXT("access:door:%s:%s"), B.Plan.D->Access, *Dr.Id) : FString(TEXT("access:door:")) + B.Plan.D->Access; }
 void SyncDoor(FBuilt& B, FDoorRt& Dr)
 {
  Dr.K = Dr.bOpen ? 1 : 0;
  PoseDoor(B, Dr);
  if (!Main.IsValid() || !Main->Web) return;
  const FString Id = DoorCollider(B, B.Plan.Doors[Dr.Plan]);
  for (const TCHAR* Area : { TEXT("road"), TEXT("diner") }) for (FS47Rect& C : Main->Web->CollidersMutable(Area)) if (C.Id == Id) C.bEnabled = !Dr.bOpen;
 }
 // Outside its hours a house with a closed_entry is locked from outside at every other exterior door. From inside every door opens
 // (nobody is ever locked in: the building rule), and the closed_entry door always does.
 bool Locked(const FBuilt& B, const FDoor& Dr)
 {
  const FPlan& P = B.Plan;
  if (B.bOpenNow || !B.bHoursKnown || !Dr.bExterior || Dr.Leaves.IsEmpty() || P.ClosedEntry.IsEmpty() || Dr.Id == P.ClosedEntry) return false;
  const US47Main* M = Main.Get();
  if (!M || !M->Player) return true;
  const FVector Local = ToLocalB(B, FVector(M->Player->Pos.X, 0., M->Player->Pos.Z));
  return !P.Foot.In(Local.X, Local.Y);
 }
 // One of this module's own doors used (not the main one: that is S47CalicheAccess's).
 void UseOwnDoor(const FString& Building, int32 Index)
 {
  FBuilt* B = FindOn(Building);
  US47Main* M = Main.Get();
  if (!B || !M || !B->Doors.IsValidIndex(Index)) return;
  FDoorRt& Dr = B->Doors[Index];
  if (!Dr.bOpen && Locked(*B, B->Plan.Doors[Dr.Plan])) { if (M->UI) M->UI->Toast(TEXT("Locked."), 3); return; }
  // Ordinary close only: never shut the blocker round the one standing in the doorway (as S47CalicheAccess::UseDoor).
  if (Dr.bOpen && M->Player && M->World && M->Web && !M->World->bDriving)
  {
   const AS47Walker* Pl = M->Player.Get(); const double R = Pl->Radius, E = 1e-8;
   const FString Id = DoorCollider(*B, B->Plan.Doors[Dr.Plan]);
   for (const FS47Rect& C : M->Web->CollidersMutable(M->World->Area))
    if (C.Id == Id && Pl->Pos.X + R > C.MinX + E && Pl->Pos.X - R < C.MaxX - E && Pl->Pos.Z + R > C.MinZ + E && Pl->Pos.Z - R < C.MaxZ - E)
    { if (M->UI) M->UI->Toast(TEXT("Step clear of the doorway before closing it."), 3); return; }
  }
  Dr.bOpen = !Dr.bOpen; SyncDoor(*B, Dr);
  M->RequestAutosave(false);
  if (M->Audio) M->Audio->Sfx(M->Audio->Or(TEXT("door_latch"), TEXT("switch")), FS47Sound());
 }

 // The building's floors handed to the walker (AS47Props: asked first, the one not more than a metre over the feet).
 void LayFloors(const FBuilt& B)
 {
  const FString Tag = FString(TEXT("remodel:")) + B.Plan.Id;
  AS47Props::RemoveFloors(Tag);
  for (int32 I = B.Floors.Num() - 1; I >= 0; --I) { const FFloorRt& F = B.Floors[I]; AS47Props::AddFloor(F.MinX, F.MaxX, F.MinZ, F.MaxZ, F.Y0, F.Y1, F.bAxisZ ? TEXT("z") : TEXT("x"), true, Tag); }
 }
 // The old station's props out of the world (once; again only if S47Props has placed them anew).
 void RetireOld(FBuilt& B)
 {
  if (B.Plan.Id != TEXT("radio")) return;
  B.Hidden.Reset();
  for (const TCHAR* Prop : { TEXT("radioStationShell"), TEXT("radioStationInterior"), TEXT("radioStationGlass"), TEXT("radioStationDoor") })
  {
   AS47Props::RetireProp(Prop);
   if (UStaticMeshComponent* Old = AS47Props::PlacedMesh(Prop)) B.Hidden.Add(Old);
  }
 }

 // Old walk boxes of the lot: the old solid building, its stoop, whatever of the old town stood inside the new footprint.
 int32 ClearOld(AS47Web* W, const FPlan& P)
 {
  const FDecided& D = *P.D;
  const double X0 = FMath::Min(D.OldX0, P.Root.X + P.Foot.X0) - .3, X1 = FMath::Max(D.OldX1, P.Root.X + P.Foot.X1) + .3;
  const double Z0 = FMath::Min(D.OldZ0, P.Root.Z - P.Foot.Y1) - .3, Z1 = FMath::Max(D.OldZ1, P.Root.Z - P.Foot.Y0) + .3;
  // The old street door's stoop and blockers, exactly as S47CalicheAccess takes them out for the old room: across the old door's
  // middle, within 1.1 m behind and 3.5 m in front of the old front wall, no longer than the old door's own rule. Nothing else in
  // front of the facade is touched (benches, lamps, parked cars, whatever does not lie across where the old door was).
  const double OldFront = D.Front > 0 ? D.OldX1 : D.OldX0;
  int32 Gone = 0;
  for (const TCHAR* Area : { TEXT("road"), TEXT("diner") })
   for (FS47Rect& C : W->CollidersMutable(Area))
   {
    if (!C.bEnabled || C.Id == TEXT("truck") || C.Id == TEXT("personalCar") || C.Id.StartsWith(TEXT("newhomes:")) || C.Id.StartsWith(TEXT("access:")) || C.Id.StartsWith(TEXT("remodel:")) || C.Id.StartsWith(TEXT("prop:")) || C.Id.StartsWith(TEXT("door:"))) continue;
    const bool bInside = C.MinX >= X0 && C.MaxX <= X1 && C.MinZ >= Z0 && C.MaxZ <= Z1;
    const bool bStoop = D.OldDoorW > 0 && C.MinZ < D.OldDoorZ && C.MaxZ > D.OldDoorZ && C.MaxZ - C.MinZ < FMath::Max(D.OldDoorW + 1.2, 12.)
     && (D.Front > 0 ? C.MinX > OldFront - 1.1 && C.MaxX < OldFront + 3.5 : C.MaxX < OldFront + 1.1 && C.MinX > OldFront - 3.5);
    if (!bInside && !bStoop) continue;
    UE_LOG(LogS47TownRemodel, Display, TEXT("S47: town remodel %s: old walk box %s taken out (%s, x %.2f to %.2f, z %.2f to %.2f)"), D.Id, C.Id.IsEmpty() ? TEXT("(unnamed)") : *C.Id, Area, C.MinX, C.MaxX, C.MinZ, C.MaxZ);
    Park(C); ++Gone;
   }
  return Gone;
 }

 // ---- LOOK-LIFT-20261118: the light recipe (LUMEN.md), read from Config/TownRemodel/_look.json
 int32 LightMode()
 {
  static int32 FromLine = [] { int32 V = -1; FParse::Value(FCommandLine::Get(), TEXT("S47TownRemodelLightMode="), V); return V; }();
  return FromLine >= 0 ? FromLine : CVarTownRemodelLightMode.GetValueOnGameThread();
 }
 const TSharedPtr<FJsonObject>& Look()
 {
  static TSharedPtr<FJsonObject> J = []
  {
   TSharedPtr<FJsonObject> Out; FString Text;
   if (FFileHelper::LoadFileToString(Text, *(FPaths::ProjectConfigDir() / TEXT("TownRemodel/_look.json")))) FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Out);
   if (!Out) Out = MakeShared<FJsonObject>();
   return Out;
  }();
  return J;
 }
 double LookNum(const TCHAR* Key, double Default) { return S47J::Num(Look(), Key, Default); }

 // TOWN-LOOK4-20261119 (critic, look3 tour 044/045/061/073/089: «night interiors near black when closed»): _look.json's lights.
 // light_overrides.<building>.<light id>: fields of a contract light replaced (type, cone, radius, lumens, reach, color, aim, on);
 // practicals.<building>.own: contract lights that are practicals; practicals.<building>.add: practicals of its own, rows as the
 // contract's lights rows (frame B metres). A practical burns at its own level (PracticalLevel) times practical_share, is not
 // calibrated with its room and does not light its room's fixtures' glow. Never shadowed (perf rules, look2).
 void ReadLookLight(const TSharedPtr<FJsonObject>& O, FLight& L)
 {
  const auto V3 = [&](const TCHAR* K, FVector& Out) { const TArray<double> A = S47J::Nums(O, K); if (A.Num() != 3) return false; Out = FVector(A[0], A[1], A[2]); return true; };
  if (S47J::Has(O, TEXT("id"))) L.Id = S47J::Str(O, TEXT("id"));
  if (S47J::Has(O, TEXT("room"))) L.Room = S47J::Str(O, TEXT("room"));
  if (S47J::Has(O, TEXT("type"))) L.Type = S47J::Str(O, TEXT("type"));
  if (S47J::Has(O, TEXT("on"))) L.On = S47J::Str(O, TEXT("on"));
  if (S47J::Has(O, TEXT("fixture"))) L.Fixture = S47J::Str(O, TEXT("fixture"));
  V3(TEXT("at"), L.At);
  if (V3(TEXT("aim"), L.Aim)) L.bAim = true;
  if (const TArray<double> C = S47J::Nums(O, TEXT("color")); C.Num() == 3) L.Color = FLinearColor(float(C[0]), float(C[1]), float(C[2]));
  L.Lumens = S47J::Num(O, TEXT("lumens"), L.Lumens); L.Reach = S47J::Num(O, TEXT("reach"), L.Reach); L.Radius = S47J::Num(O, TEXT("radius"), L.Radius);
  if (const TArray<double> Cn = S47J::Nums(O, TEXT("cone")); Cn.Num() == 2) { L.ConeIn = Cn[0]; L.ConeOut = Cn[1]; }
  if (S47J::Has(O, TEXT("flicker"))) L.Flicker = S47J::Str(O, TEXT("flicker"));
 }
 void ApplyLookLights(FPlan& P)
 {
  int32 Over = 0, Own = 0, Added = 0;
  if (const TSharedPtr<FJsonObject> Ov = S47J::Obj(S47J::Obj(Look(), TEXT("light_overrides")), *P.Id))
   for (const auto& Pair : Ov->Values)
   {
    const FString Id(Pair.Key);
    if (FLight* L = P.Lights.FindByPredicate([&](const FLight& K) { return K.Id == Id; }); L && Pair.Value->Type == EJson::Object) { ReadLookLight(Pair.Value->AsObject(), *L); ++Over; }
   }
  const TSharedPtr<FJsonObject> Pr = S47J::Obj(S47J::Obj(Look(), TEXT("practicals")), *P.Id);
  for (const FString& Id : S47J::Strs(Pr, TEXT("own")))
   if (FLight* L = P.Lights.FindByPredicate([&](const FLight& K) { return K.Id == Id; })) { L->bPractical = true; L->bShadow = false; ++Own; }
  for (const TSharedPtr<FJsonValue>& V : S47J::Arr(Pr, TEXT("add")))
  {
   const TSharedPtr<FJsonObject> O = V->Type == EJson::Object ? V->AsObject() : nullptr;
   if (!O || P.Lights.ContainsByPredicate([&](const FLight& K) { return K.Id == S47J::Str(O, TEXT("id")); })) continue;
   FLight L; L.Type = TEXT("point"); L.On = TEXT("night"); L.Lumens = 200; L.Reach = 4;
   ReadLookLight(O, L);
   if (L.Id.IsEmpty() || !P.Room(L.Room)) { UE_LOG(LogS47TownRemodel, Warning, TEXT("S47: town remodel %s: practical %s names no room of the contract (%s); left out"), *P.Id, *L.Id, *L.Room); continue; }
   L.bPractical = true; L.bShadow = false;
   P.Lights.Add(L); ++Added;
  }
  if (Over + Own + Added) UE_LOG(LogS47TownRemodel, Display, TEXT("S47: town remodel %s: look4 lights: %d overridden, %d of its own made practicals, %d practicals added"), *P.Id, Over, Own, Added);
 }
 // A room's target level: the contract's lux, else _look.json's lux.<building>.<room> (or its "*"), else by the room's kind.
 double LookLux(const FString& Building, const FRoom& R)
 {
  const TSharedPtr<FJsonObject> ByB = S47J::Obj(S47J::Obj(Look(), TEXT("lux")), *Building);
  double V = S47J::Num(ByB, *R.Id, -1); if (V >= 0) return V;
  V = S47J::Num(ByB, TEXT("*"), -1); if (V >= 0) return V;
  return S47J::Num(S47J::Obj(Look(), TEXT("lux_by_kind")), *R.Kind, R.Kind == TEXT("public") || R.Kind == TEXT("staff") ? 3.5 : 2.0);
 }
 // Which of the contract's shadowed lights keep their shadow (LUMEN.md 4): one troffer per room (rank 0, else the one nearest the
 // room's middle), at most three bare bulbs per room, six in all per room, one per facade outside; lower shadow_rank first.
 TSet<int32> ShadowPick(const FPlan& P)
 {
  TMap<FString, TArray<int32>> ByRoom;
  for (int32 I = 0; I < P.Lights.Num(); ++I) if (P.Lights[I].bShadow) ByRoom.FindOrAdd(P.Lights[I].Room).Add(I);
  TSet<int32> Out;
  for (auto& Pair : ByRoom)
  {
   const FRoom* R = P.Room(Pair.Key);
   const double CX = R ? (R->R.X0 + R->R.X1) / 2 : 0, CY = R ? (R->R.Y0 + R->R.Y1) / 2 : 0;
   TArray<int32>& L = Pair.Value;
   L.StableSort([&](int32 A, int32 B)
   {
    const FLight& X = P.Lights[A]; const FLight& Y = P.Lights[B];
    const int32 RX = X.ShadowRank < 0 ? 1 : X.ShadowRank, RY = Y.ShadowRank < 0 ? 1 : Y.ShadowRank;
    if (RX != RY) return RX < RY;
    return FMath::Square(X.At.X - CX) + FMath::Square(X.At.Y - CY) < FMath::Square(Y.At.X - CX) + FMath::Square(Y.At.Y - CY);
   });
   int32 Rects = 0, Points = 0, All = 0;
   const int32 Cap = R ? 6 : 1;
   for (const int32 I : L)
   {
    const FLight& X = P.Lights[I];
    const bool bRect = X.Type == TEXT("rect") || X.Type == TEXT("tube");
    if (X.Type == TEXT("tube") || (bRect && Rects >= 1) || (!bRect && X.Type == TEXT("point") && Points >= 3) || All >= Cap) continue;
    Out.Add(I); ++All; Rects += bRect; Points += X.Type == TEXT("point");
   }
  }
  return Out;
 }
 // One contract light as the component its fixture is (LUMEN.md 4). Not registered; the caller places, aims and registers it.
 ULocalLightComponent* Shaped(AS47Web* W, const FPlan& P, const FLight& L, bool bShadow)
 {
  const FRoom* R = P.Room(L.Room);
  const FString Fx = L.Fixture.ToLower();
  const bool bDesk = Fx == TEXT("desk") && L.Type == TEXT("point");
  ULocalLightComponent* C = nullptr;
  if (L.Type == TEXT("spot") || bDesk)
  {
   USpotLightComponent* S = NewObject<USpotLightComponent>(W);
   const float Outer = float(L.ConeOut > 0 ? L.ConeOut : bDesk ? 60 : 38), Inner = float(L.ConeIn >= 0 ? L.ConeIn : bDesk ? 40 : 22);
   S->SetOuterConeAngle(Outer); S->SetInnerConeAngle(FMath::Min(Inner, Outer - 1)); S->SetSourceRadius(float(L.Radius >= 0 ? L.Radius * 100 : bDesk ? 5 : 4));
   C = S;
  }
  else if (L.Type == TEXT("rect") || L.Type == TEXT("tube"))
  {
   URectLightComponent* Rc = NewObject<URectLightComponent>(W);
   const bool bTube = L.Type == TEXT("tube");
   Rc->SetSourceWidth(float(L.SourceW > 0 ? L.SourceW * 100 : 120)); Rc->SetSourceHeight(float(L.SourceH > 0 ? L.SourceH * 100 : bTube ? 10 : 60)); Rc->SetBarnDoorAngle(88);
   C = Rc;
  }
  else
  {
   UPointLightComponent* Pt = NewObject<UPointLightComponent>(W);
   Pt->SetSourceRadius(float(L.Radius >= 0 ? L.Radius * 100 : Fx == TEXT("globe") ? 12 : Fx == TEXT("canopy") || Fx == TEXT("bulkhead") ? 6 : 3)); Pt->SetSoftSourceRadius(6);
   C = Pt;
  }
  C->SetLightColor(L.Color);
  // (kelvin is read but not applied: the contract colours already carry it, and Unreal's temperature on top of them turned the
  // 4100 K troffers orange in the first pictures)
  const double Reach = R ? FMath::Min(L.Reach, 3 * FMath::Sqrt(FMath::Max(1., (R->R.X1 - R->R.X0) * (R->R.Y1 - R->R.Y0)))) : L.Reach;
  C->SetAttenuationRadius(float(Reach * 100)); C->SetCastShadows(bShadow);
  C->SetVolumetricScatteringIntensity(R ? .3f : .6f);
  // (a building across town costs nothing: interior lights end at 120 m, fading over the last 20)
  if (R) { C->MaxDrawDistance = 12000.f; C->MaxDistanceFadeRange = 2000.f; }
  return C;
 }
 // D44-20261110 (S47Props): a Nanite mesh whose base material is not marked for Nanite draws grey in the packaged game: drawn from its
 // ordinary mesh then, and said once.
 void NaniteGuard(UStaticMeshComponent* C, const FString& Building, const FString& Part)
 {
  const UStaticMesh* Mesh = C ? C->GetStaticMesh() : nullptr;
  if (!Mesh || !Mesh->HasValidNaniteData()) return;
  for (const FStaticMaterial& Slot : Mesh->GetStaticMaterials())
   if (const UMaterial* Base = Slot.MaterialInterface ? Slot.MaterialInterface->GetMaterial() : nullptr; Base && !Base->GetUsageByFlag(MATUSAGE_Nanite))
   {
    C->SetForceDisableNanite(true);
    UE_LOG(LogS47TownRemodel, Display, TEXT("S47: town remodel %s %s: drawn without Nanite (%s is not marked for it)"), *Building, *Part, *Base->GetPathName());
    return;
   }
 }

 void GroundDecal(AS47Web* W, const FPlan& P, USceneComponent* Parent, UMaterialInterface* Mat, const FVector2D& A, const FVector2D& Bp, double HalfAcross, int32 Sort, const FString& Name)
 {
  const FVector TA = P.World(A.X, A.Y, 0), TB = P.World(Bp.X, Bp.Y, 0);
  const double Cx = (TA.X + TB.X) / 2, Cz = (TA.Z + TB.Z) / 2, Dx = TB.X - TA.X, Dz = TB.Z - TA.Z, Len = FMath::Max(.01, FMath::Sqrt(Dx * Dx + Dz * Dz));
  const double Cy = GroundAt(W, P, (A.X + Bp.X) / 2, (A.Y + Bp.Y) / 2);
  double Reach = 0;
  for (int32 I = -2; I <= 2; ++I) for (int32 J = -1; J <= 1; ++J) Reach = FMath::Max(Reach, FMath::Abs(GroundAt(W, P, FMath::Lerp(A.X, Bp.X, .5 + I / 4.) + J * HalfAcross * (Bp.Y - A.Y) / Len, FMath::Lerp(A.Y, Bp.Y, .5 + I / 4.) - J * HalfAcross * (Bp.X - A.X) / Len) - Cy));
  const FVector At = S47Three::ToUE(FVector(Cx, Cy, Cz));
  const FRotator Rotation(-90, FMath::RadiansToDegrees(FMath::Atan2(Dz, Dx)) - 90, 90);
  const FVector Size((Reach + .5) * 100, HalfAcross * 100, Len * 50);
  const FName Key(*(TEXT("S47TownDecal.") + Name));
  UDecalComponent* D = W->TownLevel ? W->TownLevel->ClaimDecal(Key, Cast<UMaterialInstanceDynamic>(Mat)) : nullptr;
  const bool bBound = D != nullptr;
  auto* Mid = Cast<UMaterialInstanceDynamic>(Mat);
  if (!D)
  {
   D = NewObject<UDecalComponent>(W, *Name);
   D->SetupAttachment(Parent);
   D->SetDecalMaterial(Mat);
   D->SetFadeScreenSize(0.f);
   D->SortOrder = Sort;
   D->DecalSize = Size;
   D->RegisterComponent();
   D->SetWorldLocationAndRotation(At, Rotation);
  }
  static const bool bAudit = FParse::Param(FCommandLine::Get(), TEXT("S47TownDecalAudit"));
  if (bAudit)
  {
   const FRotator R = D->GetComponentRotation();
   const FVector Position = D->GetComponentLocation(), ActualSize = D->DecalSize;
   const bool bReady = D->IsRegistered() && D->IsVisible() && !D->bHiddenInGame && D->GetComponentScale().Equals(FVector::OneVector, .0001);
   auto* Actual = D->GetDecalMaterial();
   auto* Dynamic = Cast<UMaterialInstanceDynamic>(Actual);
   UE_LOG(LogS47TownRemodel, Display, TEXT("S47 TownDecal key=%s xyz=%.7f,%.7f,%.7f rot=%.7f,%.7f,%.7f size=%.7f,%.7f,%.7f sort=%d fade=%.7f material=%s bound=%d mid=%d ready=%d hidden=%d"),
    *Key.ToString(), Position.X, Position.Y, Position.Z, R.Pitch, R.Yaw, R.Roll, ActualSize.X, ActualSize.Y, ActualSize.Z, D->SortOrder, D->FadeScreenSize,
    *GetPathNameSafe(Dynamic ? Dynamic->Parent.Get() : Actual), int32(bBound), int32(Mid && Mid == Actual), int32(bReady), int32(D->GetOwner()->IsHidden()));
  }
 }

 // TOWN-LOOK2-20261119 (critic: «the ground ... the weak point»; item 3): the footing, with the farm's own ground decals (S47FarmWorld,
 // Tools/farmbuildings/ground_decals.py): the soil band against the walls (M_Farm_GroundBand, 1.8 m across the wall line, in pieces of
 // at most 4 m so it follows the land), worn patches in the corners and before each exterior door (M_Farm_WornField). Tinted as the
 // farm's are and toned with the day (ToneGround). In front only where the lot is not asphalt (_look.json ground.front).
 // s47.TownRemodelGround 0: none.
 struct FGroundTone { TWeakObjectPtr<UMaterialInstanceDynamic> Mid; FLinearColor Tint; };
 TArray<FGroundTone> GroundTones; float GroundDay = -1.f;
 int32 GroundStrips(AS47Web* W, const FPlan& P, USceneComponent* Parent)
 {
  const auto Load = [](const TCHAR* Name) -> UMaterialInterface*
  {
   const FString Package = FString::Printf(TEXT("/Game/FarmBuildings/Materials/%s"), Name);
   NoteLoad(FarmPath(Name));
   return FPackageName::DoesPackageExist(Package) ? LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("%s.%s"), *Package, Name)) : nullptr;
  };
  UMaterialInterface* BandAsset = Load(FarmBand), * FieldAsset = Load(FarmField);
  if (!BandAsset || !FieldAsset || !Parent) return 0;
  const TSharedPtr<FJsonObject> G = S47J::Obj(Look(), TEXT("ground"));
  const auto Tone = [&](UMaterialInterface* Asset, const FLinearColor& Tint, double Opacity)
  {
   UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(Asset, W);
   Mid->SetVectorParameterValue(TEXT("Tint"), Tint); Mid->SetScalarParameterValue(TEXT("Opacity"), float(Opacity));
   Mid->SetForceMipLevelsToBeResident(true, true, -1.f, 0, true);
   GroundTones.Add({ Mid, Tint }); GroundDay = -1.f;
   return Mid;
  };
  UMaterialInterface* Band = Tone(BandAsset, FLinearColor(.6f, .62f, .66f), S47J::Num(G, TEXT("band_opacity"), .7));
  UMaterialInterface* Corner = Tone(FieldAsset, FLinearColor(.5f, .46f, .44f), S47J::Num(G, TEXT("corner_opacity"), .9));
  UMaterialInterface* DoorMat = Tone(FieldAsset, FLinearColor(.8f, .74f, .68f), S47J::Num(G, TEXT("door_opacity"), .6));
  bool bFront = false;
  if (const TArray<TSharedPtr<FJsonValue>>* Fr = nullptr; G && G->TryGetArrayField(TEXT("front"), Fr)) for (const TSharedPtr<FJsonValue>& V : *Fr) bFront |= V->AsString() == P.Id;
  int32 N = 0;
  // From A to B (B frame, metres) along the decal's U, HalfAcross across: as S47FarmWorld's Piece, on the land under it.
  const auto Piece = [&](UMaterialInterface* Mat, const FVector2D& A, const FVector2D& Bp, double HalfAcross)
  {
   GroundDecal(W, P, Parent, Mat, A, Bp, HalfAcross, Mat == Band ? 2 : 1,
    FString::Printf(TEXT("TownRemodelFooting_%s_%03d"), *P.Id, N++));
  };
  const FBox4& F = P.Foot;
  const FVector2D C[4] = { { F.X0, F.Y0 }, { F.X1, F.Y0 }, { F.X1, F.Y1 }, { F.X0, F.Y1 } };
  for (int32 K = 0; K < 4; ++K)
  {
   const FVector2D A = C[K], Bp = C[(K + 1) % 4];
   const bool bFrontSide = (A.X == Bp.X) && FMath::IsNearlyEqual(A.X, P.Front > 0 ? F.X1 : F.X0);
   // (the band's middle 0.3 m out from the wall: the part under the building is not seen)
   const FVector2D Mid = (A + Bp) / 2, Out = FVector2D(Mid.X - (F.X0 + F.X1) / 2, Mid.Y - (F.Y0 + F.Y1) / 2).GetSafeNormal() * .3;
   const FVector2D Axis = (Bp - A).GetSafeNormal();
   const FVector2D Off = FMath::Abs(Axis.X) > .5 ? FVector2D(0, FMath::Sign(Out.Y) * .3) : FVector2D(FMath::Sign(Out.X) * .3, 0);
   if (!bFrontSide || bFront)
   {
    const int32 Count = FMath::Max(1, FMath::RoundToInt(FVector2D::Distance(A, Bp) / 4));
    for (int32 I = 0; I < Count; ++I) Piece(Band, FMath::Lerp(A, Bp, double(I) / Count) + Off, FMath::Lerp(A, Bp, double(I + 1) / Count) + Off, .9);
   }
   Piece(Corner, A - Axis * 1.1, A + Axis * 1.1, 1.1);
  }
  // Along the open edges of the platforms (the feed's veranda and dock): their skirts meet the land there, not the walls.
  for (const FPlatform& Pl : P.Platforms)
  {
   const FBox4& R = Pl.R;
   const FVector2D Pc[4] = { { R.X0, R.Y0 }, { R.X1, R.Y0 }, { R.X1, R.Y1 }, { R.X0, R.Y1 } };
   for (int32 K = 0; K < 4; ++K)
   {
    const FVector2D A = Pc[K], Bp = Pc[(K + 1) % 4], Mid = (A + Bp) / 2;
    const FVector2D Axis = (Bp - A).GetSafeNormal();
    FVector2D Out = FMath::Abs(Axis.X) > .5 ? FVector2D(0, Mid.Y > (R.Y0 + R.Y1) / 2 ? 1 : -1) : FVector2D(Mid.X > (R.X0 + R.X1) / 2 ? 1 : -1, 0);
    if (F.In(Mid.X + Out.X * .2, Mid.Y + Out.Y * .2)) continue; // (against the building)
    const int32 Count = FMath::Max(1, FMath::RoundToInt(FVector2D::Distance(A, Bp) / 4));
    for (int32 I = 0; I < Count; ++I) Piece(Band, FMath::Lerp(A, Bp, double(I) / Count) + Out * .3, FMath::Lerp(A, Bp, double(I + 1) / Count) + Out * .3, .9);
   }
  }
  // Before each exterior door, a worn patch out from it (not on the asphalt fronts' main doors: the steps and the lot are there).
  for (const FDoor& Dr : P.Doors)
  {
   if (!Dr.bExterior) continue;
   const bool bOnFront = !Dr.bAxisX && FMath::Abs(Dr.X - (P.Front > 0 ? F.X1 : F.X0)) < .6;
   if (bOnFront && !bFront) continue;
   FVector2D N2 = Dr.bAxisX ? FVector2D(0, Dr.Y > (F.Y0 + F.Y1) / 2 ? 1 : -1) : FVector2D(Dr.X > (F.X0 + F.X1) / 2 ? 1 : -1, 0);
   const FVector2D At(Dr.X, Dr.Y);
   Piece(DoorMat, At + N2 * .2, At + N2 * 3.2, FMath::Max(1., Dr.Width));
  }
  return N;
 }
 // The ground decals' tone follows the day as the farm's do (S47FarmWorld ToneFarmDecals: the soil by day .781 .785 .765, by night 4.17 3.28 2.96).
 void ToneGround(US47Main* M)
 {
  if (GroundTones.IsEmpty()) return;
  const double Hour = M->Freeform ? FMath::Fmod(M->Freeform->Clock(), 86400.) / 3600. : 12.;
  const float Day = float(FMath::Clamp(FMath::Min((Hour - 4.72) / 1.25, (19.25 - Hour) / 1.25), 0., 1.));
  if (FMath::Abs(Day - GroundDay) < .01f) return;
  GroundDay = Day;
  const FLinearColor ByDay(.781f, .785f, .765f, 1.f), Night(4.17f, 3.28f, 2.96f, 1.f);
  for (const FGroundTone& Row : GroundTones) if (UMaterialInstanceDynamic* Mid = Row.Mid.Get()) Mid->SetVectorParameterValue(TEXT("Tint"), Row.Tint * ByDay * FMath::Lerp(Night, FLinearColor::White, Day));
 }
 // The highway's shoulder on a building's front side, world three-space x (the road's origin is world x 8000, the shoulder
 // S47RoadTerrain::HWY.Shoulder = 6 m out from the centre line): where the street lot ends, the front kit's lot edges and the ground pad's bank stop.
 double RoadEdgeX(const FPlan& P) { return 8000 - P.Front * S47RoadTerrain::HWY.Shoulder; }
 // The street lot in front (S47Lived's LivedLot_<room>, laid from the old building's assembly footprint) put under the new front:
 // across the new footprint and out from the new facade to the shoulder. Once per world, when S47Lived has made it.
 bool MoveLot(AS47Web* W, const FPlan& P)
 {
  UDecalComponent* D = FindObject<UDecalComponent>(W, *FString::Printf(TEXT("LivedLot_%s"), P.D->Access));
  if (!D) return false;
  const double FX = P.Root.X + (P.Front > 0 ? P.Foot.X1 : P.Foot.X0), Edge = RoadEdgeX(P), Out = (Edge - FX) * P.Front;
  if (Out < 1 || Out > 40) return true;
  const double XM = FX + P.Front * Out * .5, ZM = P.Root.Z - (P.Foot.Y0 + P.Foot.Y1) / 2, Half = (P.Foot.Y1 - P.Foot.Y0) / 2;
  const FVector Was = D->GetComponentLocation();
  // TOWN-LOOK5-20261119 (critic, look4 tour 001/028: «hard-edged flat grey asphalt rectangles» in front of the cinema and the sheriff):
  // they were the two square patches of newer blacktop drawn into S47Lived's old asphalt (ArtSource/Lived/town/town_tex.py). Under a
  // rebuilt front the same asphalt with those patches cut as real repairs (feathered, seamed, sanded over); the laundry's lot keeps its own.
  static const TCHAR* const OldAsphalt = TEXT("/Game/Lived/Town/Materials/M_Lived_LotAsphalt.M_Lived_LotAsphalt");
  static const TCHAR* const Repairs = TEXT("/Game/Lived/Town/Materials/M_Lived_LotAsphaltWorn.M_Lived_LotAsphaltWorn");
  if (const UMaterialInterface* Had = D->GetDecalMaterial(); Had && Had->GetPathName() == OldAsphalt && FPackageName::DoesPackageExist(TEXT("/Game/Lived/Town/Materials/M_Lived_LotAsphaltWorn")))
   if (UMaterialInterface* Repaired = LoadObject<UMaterialInterface>(nullptr, Repairs, nullptr, LOAD_NoWarn | LOAD_Quiet)) D->SetDecalMaterial(Repaired);
  D->DecalSize = FVector(250.f, float(Half * 100 + 60), float(Out * 50 + 40));
  D->SetWorldLocation(FVector(XM * 100, ZM * 100, Was.Z));
  D->MarkRenderStateDirty();
  // FAB-WORLD-20261119: an asphalt lot on the scan (S47Lived) has its patches and oil laid again for its new size and place.
  S47Fab1116::DressLot(W, D);
  UE_LOG(LogS47TownRemodel, Display, TEXT("S47: town remodel %s: the street lot moved under the new front (%.1f m out, %.1f m across; was at %.1f %.1f; %s)"), *P.Id, Out, Half * 2, Was.X / 100, Was.Y / 100, D->GetDecalMaterial() ? *D->GetDecalMaterial()->GetName() : TEXT("no material"));
  return true;
 }

 // TOWN-LOOK4-20261119 (critic, look3 tour 001/006/017/028: «hard-edged flat asphalt rectangles, blown-out sand, no curb or
 // apron»): a modest kit where each front meets the land (_look.json front_kit.<building>), local only: no terrain, no town-wide
 // ground colour. A concrete walk along the front from the facade (or the platform standing on it) out apron_m, in slabs seated on
 // the land with a kerb at its edge; a landing slab at the foot of each front flight that ends past the walk, and a worn dirt path
 // on from every flight's foot; soil bands over the side edges of the street lot (S47Lived's) so its edge is not a ruled line;
 // oil stains where the cars stand (front_kit.<building>.oil: [x, y, length, half width, yaw deg] in frame B metres).
 // The surface the eye sees there: the land, or a street lot's own slab lying on it (S47Lived's lots are meshes a hand over the land in
 // places: a sheet laid on the land was under it, look4 N3). A trace down from 1.5 m over the land, taken only within 15 cm over it
 // (a step's tread or a car is not the ground). LotLift: the highest lift found, for the log.
 double LotLift = 0;
 double SurfaceAt(AS47Web* W, const FPlan& P, double BX, double BY, const TArray<const UPrimitiveComponent*>* Ignore = nullptr)
 {
  const double G = GroundAt(W, P, BX, BY);
  UWorld* World = W ? W->GetWorld() : nullptr;
  if (!World) return G;
  const FVector T = P.World(BX, BY, 0);
  FHitResult Hit; FCollisionQueryParams Q(TEXT("S47TownRemodelSurface"), false);
  if (Ignore) for (const UPrimitiveComponent* Ic : *Ignore) if (Ic) Q.AddIgnoredComponent(Ic);
  if (!World->LineTraceSingleByChannel(Hit, S47Three::ToUE(FVector(T.X, G + 1.5, T.Z)), S47Three::ToUE(FVector(T.X, G - .3, T.Z)), ECC_Visibility, Q)) return G;
  const double Y = Hit.ImpactPoint.Z / 100.;
  static const bool bSurfaceAudit = FParse::Param(FCommandLine::Get(), TEXT("S47FrontSurfaceAudit"));
  if (bSurfaceAudit && Ignore && Y > G && Y <= G + .15)
   UE_LOG(LogS47TownRemodel, Display, TEXT("S47 FrontSurface %s x=%.3f y=%.3f lift=%.5f source=%s mesh=%s"),
    *P.Id, BX, BY, Y - G, *GetPathNameSafe(Hit.GetComponent()), *GetPathNameSafe(Cast<UStaticMeshComponent>(Hit.GetComponent()) ? CastChecked<UStaticMeshComponent>(Hit.GetComponent())->GetStaticMesh().Get() : nullptr));
  if (Y < G - .1 || Y > G + .15) return G;
  LotLift = FMath::Max(LotLift, Y - G);
  return FMath::Max(G, Y);
 }
 UMaterialInterface* FarmGround(const TCHAR* Name)
 {
  const FString Package = FString::Printf(TEXT("/Game/FarmBuildings/Materials/%s"), Name);
  NoteLoad(FarmPath(Name));
  return FPackageName::DoesPackageExist(Package) ? LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("%s.%s"), *Package, Name)) : nullptr;
 }
 UMaterialInstanceDynamic* GroundMid(AS47Web* W, UMaterialInterface* Asset, const FLinearColor& Tint, double Opacity)
 {
  UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(Asset, W);
  Mid->SetVectorParameterValue(TEXT("Tint"), Tint); Mid->SetScalarParameterValue(TEXT("Opacity"), float(Opacity));
  Mid->SetForceMipLevelsToBeResident(true, true, -1.f, 0, true);
  GroundTones.Add({ Mid, Tint }); GroundDay = -1.f;
  return Mid;
 }
 // A stain lying on the land as a thin lit translucent disc (the town's M_Web_Lit_Trans_2S, flat colour and Opacity) stretched to an
 // oval: the street lots are slabs of their own a hand over the land that the farm's soil decals do not paint (look4 N1-N4: neither
 // the decals nor a sheet on the measured land were seen there). Oil keeps a defined edge as a real spill does. From A to B (frame B
 // metres), HalfAcross to each side, 2 cm over the surface the eye sees (SurfaceAt).
 UMaterialInstanceDynamic* StainMid(AS47Web* W, const FLinearColor& Tint, double Strength)
 {
  UMaterialInterface* Base = LoadNamed<UMaterialInterface>(PathStain, LOAD_NoWarn | LOAD_Quiet);
  if (!Base) return nullptr;
  UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(Base, W);
  Mid->SetScalarParameterValue(TEXT("UseMap"), 0.f);
  Mid->SetVectorParameterValue(TEXT("Color"), FLinearColor(Tint.R, Tint.G, Tint.B, 1)); Mid->SetScalarParameterValue(TEXT("Roughness"), .35f);
  Mid->SetScalarParameterValue(TEXT("Metallic"), 0.f); Mid->SetScalarParameterValue(TEXT("NativeLighting"), 1.f);
  Mid->SetVectorParameterValue(TEXT("Emissive"), FLinearColor::Black); Mid->SetScalarParameterValue(TEXT("Opacity"), float(Strength));
  return Mid;
 }
 void MeshStain(AS47Web* W, const FPlan& P, USceneComponent* ParentComp, int32 Parent, UMaterialInterface* Mat, const FVector2D& A, const FVector2D& Bp, double HalfAcross, const FString& Name, const TArray<const UPrimitiveComponent*>* Ignore = nullptr)
 {
  NoteLoad(PathDisc);
  UStaticMesh* const Disc = LoadObject<UStaticMesh>(nullptr, PathDisc);
  if (!Disc || !Mat) return;
  const FVector TA = P.World(A.X, A.Y, 0), TB = P.World(Bp.X, Bp.Y, 0);
  const double Dx = TB.X - TA.X, Dz = TB.Z - TA.Z, Len = FMath::Max(.05, FMath::Sqrt(Dx * Dx + Dz * Dz));
  UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(W);
  C->SetupAttachment(ParentComp); C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(Disc); C->SetMaterial(0, Mat);
  C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCastShadow(false); C->SetReceivesDecals(false);
  C->RegisterComponent();
  C->SetWorldLocation(S47Three::ToUE(FVector((TA.X + TB.X) / 2, SurfaceAt(W, P, (A.X + Bp.X) / 2, (A.Y + Bp.Y) / 2, Ignore) + .035, (TA.Z + TB.Z) / 2)));
  C->SetWorldRotation(FRotator(0, FMath::RadiansToDegrees(FMath::Atan2(Dz, Dx)), 0));
  C->SetWorldScale3D(FVector(Len, HalfAcross * 2, .0005));
  W->AdoptNode(C, Parent, Name);
 }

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
  TFunctionRef<void(double X, double Y, double& OutSurfaceZ, double& OutGroundZ)> SampleFn)
 {
  FFrontWalkLayout Out;
  const double WalkW = X1 - X0, SpanY = Y1 - Y0;
  if (!(WalkW > .02) || !(SpanY > .05) || !FMath::IsFinite(SlabTargetM) || SlabTargetM <= .05 || !FMath::IsFinite(ProudM) || !FMath::IsFinite(KerbUpM) || KerbUpM < 0.)
   return Out;
  const double S = FrontSign >= 0. ? 1. : -1.;
  const double KerbW = FMath::Min(.18, WalkW * .5);
  const double SlabW = WalkW - KerbW;
  if (SlabW <= .01 || KerbW <= .01) return Out;
  const int32 Segs = FMath::Max(1, FMath::RoundToInt(SpanY / SlabTargetM));
  const double Seg = SpanY / Segs;
  const double Edge = S > 0. ? X1 : X0;
  const double SlabCX = (X0 + X1) * .5 - S * KerbW * .5;
  const double KerbCX = Edge - S * KerbW * .5;
  Out.SlabW = SlabW; Out.KerbW = KerbW; Out.Seg = Seg;

  const auto SampleSlice = [&](double SliceY, double& OutHi, double& OutLo)
  {
   OutHi = -1e9; OutLo = 1e9;
   for (const double SX : { X0, (X0 + X1) * .5, X1 })
   {
    double Surf = 0., Grnd = 0.;
    SampleFn(SX, SliceY, Surf, Grnd);
    if (!FMath::IsFinite(Grnd)) Grnd = 0.;
    if (!FMath::IsFinite(Surf)) Surf = Grnd;
    OutHi = FMath::Max(OutHi, Surf);
    OutLo = FMath::Min(OutLo, Grnd);
   }
  };

  Out.NodeTop.SetNum(Segs + 1);
  TArray<double> NodeLo; NodeLo.SetNum(Segs + 1);
  for (int32 I = 0; I <= Segs; ++I)
  {
   double Hi = 0., Lo = 0.;
   SampleSlice(Y0 + I * Seg, Hi, Lo);
   Out.NodeTop[I] = Hi + ProudM;
   NodeLo[I] = Lo;
  }

  TArray<double> SegLo; SegLo.SetNum(Segs);
  for (int32 I = 0; I < Segs; ++I)
  {
   const double A = Y0 + I * Seg;
   SegLo[I] = FMath::Min(NodeLo[I], NodeLo[I + 1]);
   for (const double T : { .25, .5, .75 })
   {
    double Hi = 0., Lo = 0.;
    SampleSlice(A + T * Seg, Hi, Lo);
    SegLo[I] = FMath::Min(SegLo[I], Lo);
    const double Req = Hi + ProudM;
    const double Chord = FMath::Lerp(Out.NodeTop[I], Out.NodeTop[I + 1], T);
    if (Req > Chord)
    {
     const double Deficit = Req - Chord;
     Out.NodeTop[I] += Deficit;
     Out.NodeTop[I + 1] += Deficit;
    }
   }
  }

  constexpr double HalfGap = .006;
  constexpr double JointWidth = .020; // overlaps 4 mm into each adjacent 6 mm-inset slab so sloped ends never leak
  constexpr double JointHalf = JointWidth * .5;
  Out.Slabs.Reserve(Segs);
  for (int32 I = 0; I < Segs; ++I)
  {
   FFrontWalkSlab Sb;
   Sb.Y0 = Y0 + I * Seg;
   Sb.Y1 = Sb.Y0 + Seg;
   Sb.TopA = Out.NodeTop[I];
   Sb.TopB = Out.NodeTop[I + 1];
   Sb.Bottom = SegLo[I] - .2;
   const double DY = Sb.TopB - Sb.TopA;
   Sb.SlopeLen = FMath::Sqrt(Seg * Seg + DY * DY);
   const double CosT = Seg / Sb.SlopeLen, SinT = DY / Sb.SlopeLen;
   Sb.RollDeg = FMath::RadiansToDegrees(FMath::Atan2(DY, Seg));
   const double InsetA = I > 0 ? HalfGap : 0.;
   const double InsetB = (I + 1 < Segs) ? HalfGap : 0.;
   Sb.SlabLen = FMath::Max(.05, Sb.SlopeLen - InsetA - InsetB);
   const double MidShift = (InsetA - InsetB) * .5;
   const double TopMidY = (Sb.Y0 + Sb.Y1) * .5 + MidShift * CosT;
   const double TopMidZ = (Sb.TopA + Sb.TopB) * .5 + MidShift * SinT;
   const double SlabH = FMath::Max(.25, FMath::Max(Sb.TopA, Sb.TopB) - Sb.Bottom);
   const double KerbH = FMath::Max(.25, FMath::Max(Sb.TopA, Sb.TopB) + KerbUpM - Sb.Bottom);
   Sb.SlabCenter = FVector(SlabCX, TopMidY + SinT * (SlabH * .5), TopMidZ - CosT * (SlabH * .5));
   Sb.SlabSize = FVector(SlabW, SlabH, Sb.SlabLen);
   Sb.KerbCenter = FVector(KerbCX, TopMidY + SinT * (KerbH * .5), TopMidZ + KerbUpM - CosT * (KerbH * .5));
   Sb.KerbSize = FVector(KerbW, KerbH, Sb.SlabLen);
   Out.Slabs.Add(Sb);
  }

  Out.Joints.Reserve(FMath::Max(0, Segs - 1));
  for (int32 I = 1; I < Segs; ++I)
  {
   FFrontWalkJoint Jt;
   Jt.Y = Y0 + I * Seg;
   Jt.Top = Out.NodeTop[I];
   const double PrevSlope = (Out.NodeTop[I] - Out.NodeTop[I - 1]) / Seg;
   const double NextSlope = (Out.NodeTop[I + 1] - Out.NodeTop[I]) / Seg;
   const double MinNeighbourTop = FMath::Min(Jt.Top - JointHalf * PrevSlope, Jt.Top + JointHalf * NextSlope);
   Jt.JointTop = FMath::Min(Jt.Top - .006, MinNeighbourTop - .002);
   Jt.Bottom = FMath::Min(FMath::Min(SegLo[I - 1], SegLo[I]) - .2, Jt.JointTop - .20);
   const double StripH = Jt.JointTop - Jt.Bottom;
   if (KerbUpM > .001)
   {
    Jt.SlabCenter = FVector(SlabCX, Jt.Y, Jt.JointTop - StripH * .5);
    Jt.SlabSize = FVector(FMath::Max(.01, SlabW - .002), StripH, JointWidth);
    Jt.bHasKerbStrip = true;
    const double KerbJointTop = Jt.JointTop + KerbUpM;
    const double KerbStripH = KerbJointTop - Jt.Bottom;
    Jt.KerbCenter = FVector(KerbCX, Jt.Y, KerbJointTop - KerbStripH * .5);
    Jt.KerbSize = FVector(FMath::Max(.01, KerbW - .002), KerbStripH, JointWidth);
   }
   else
   {
    Jt.SlabCenter = FVector((X0 + X1) * .5, Jt.Y, Jt.JointTop - StripH * .5);
    Jt.SlabSize = FVector(FMath::Max(.01, WalkW - .002), StripH, JointWidth);
   }
   Out.Joints.Add(Jt);
  }

  Out.bValid = true;
  return Out;
 }

 int32 FrontKit(AS47Web* W, const FPlan& P, USceneComponent* ParentComp, int32 Parent, UStaticMesh* CubeMesh, UMaterialInterface* Fallback, int32& Decals, const TArray<const UPrimitiveComponent*>* Ignore = nullptr)
 {
  const TSharedPtr<FJsonObject> K = S47J::Obj(S47J::Obj(Look(), TEXT("front_kit")), *P.Id);
  if (!K || !CubeMesh || !ParentComp || P.bSide) return 0;
  const FBox4& F = P.Foot;
  const double S = P.Front > 0 ? 1 : -1, FX = S > 0 ? F.X1 : F.X0;
  // the front line: the facade, or a platform standing against it (the cinema's apron, the feed's veranda)
  double Line = FX;
  for (const FPlatform& Pl : P.Platforms)
   if (FMath::Abs((S > 0 ? Pl.R.X0 : Pl.R.X1) - FX) < .15) Line = S > 0 ? FMath::Max(Line, Pl.R.X1) : FMath::Min(Line, Pl.R.X0);
  const double Edge = Line + S * S47J::Num(K, TEXT("apron_m"), 1.2), X0 = FMath::Min(FX, Edge), X1 = FMath::Max(FX, Edge);
  const double Y0 = F.Y0 - S47J::Num(K, TEXT("side_m"), .3), Y1 = F.Y1 + S47J::Num(K, TEXT("side_m"), .3);
  const double SlabTarget = S47J::Num(K, TEXT("slab_m"), 2.5);
  const double Proud = S47J::Num(K, TEXT("proud_m"), .05), KerbUp = FMath::Max(0., S47J::Num(K, TEXT("kerb_up_m"), .03));
  const FFrontWalkLayout Walk = BuildFrontWalkLayout(X0, X1, S, Y0, Y1, SlabTarget, Proud, KerbUp,
   [&](double BX, double BY, double& OutSurf, double& OutGrnd)
   {
    OutSurf = SurfaceAt(W, P, BX, BY, Ignore) - P.Root.Y;
    OutGrnd = GroundAt(W, P, BX, BY) - P.Root.Y;
   });
  const double Seg = Walk.bValid ? Walk.Seg : (Y1 - Y0), Kerb = Walk.bValid ? Walk.KerbW : .18;
  const double SlabW = Walk.bValid ? Walk.SlabW : FMath::Max(.05, (X1 - X0) - Kerb);
  const FString SlabName = S47J::Str(K, TEXT("slab"));
  UMaterialInterface* SlabMat = Worn(W, P, SlabName, FMath::Sqrt(Seg * SlabW), Fallback);
  UMaterialInterface* KerbMat = Worn(W, P, S47J::Str(K, TEXT("kerb"), SlabName), FMath::Sqrt(Seg * Kerb), Fallback);
  // TOWN-LOOK6-20261119 (Tom 19 Nov: «the Feed & Seed front walk reads a bit dark and hard»): the walk is the engine cube, which has
  // no Dirt colour layer, so a look instance with VertexDirt on (the feed's Foundation, whose parts export the layer) read the cube's
  // plain white vertex colour as full ground dirt, wear and sun fade (measured: the feed walk's top 118 -> 138 levels without it; the
  // rest of its dark read was its plinth-stone material and its shaded front faces, see proud_m). The kit's slabs take no vertex dirt
  // (front_kit.<building>.vertex_dirt, default 0), only the instance's own texture and macro.
  for (UMaterialInterface* Mi : { SlabMat, KerbMat })
   if (UMaterialInstanceDynamic* Mid = Cast<UMaterialInstanceDynamic>(Mi)) Mid->SetScalarParameterValue(TEXT("VertexDirt"), float(S47J::Num(K, TEXT("vertex_dirt"), 0)));
  UMaterialInterface* JointMat = Fallback;
  if (UMaterialInterface* JointBase = Fallback ? Fallback->GetMaterial() : nullptr)
  {
   UMaterialInstanceDynamic* JMid = UMaterialInstanceDynamic::Create(JointBase, W);
   JMid->SetVectorParameterValue(TEXT("Color"), S47Three::Hex(0x3a3732));
   JMid->SetScalarParameterValue(TEXT("Roughness"), .95f);
   JointMat = JMid;
  }
  const auto Land = [&](double Xa, double Xb, double Ya, double Yb, double& Hi, double& Lo)
  {
   Hi = -1e9; Lo = 1e9;
   for (const double X : { Xa, (Xa + Xb) / 2, Xb }) for (const double Y : { Ya, (Ya + Yb) / 2, Yb }) { const double G = SurfaceAt(W, P, X, Y, Ignore) - P.Root.Y, G0 = GroundAt(W, P, X, Y) - P.Root.Y; Hi = FMath::Max(Hi, G); Lo = FMath::Min(Lo, G0); }
  };
  // All walk probes have finished. Keep the original order: subsequent landings and oil
  // see the walk on ECC_Visibility, including when the town is not yet drawn.
  int32 N = 0, Bound = 0, SlabIndex = 0, JointIndex = 0;
  // Without the TownBuildings trim, the deck heights and slopes are sampled on a different
  // lot. Keep the whole continuous run on that plan. Load already masked its map parts.
  const bool bBareLot = FParse::Param(FCommandLine::Get(), TEXT("S47PropsOff"))
   || FParse::Param(FCommandLine::Get(), TEXT("S47TownBuildingsOff"));
  if (bBareLot) UE_LOG(LogS47TownRemodel, Display, TEXT("S47 FrontWalk %s: runtime on bare lot (original ground mesh)"), *P.Id);
  const auto WalkPiece = [&](const TCHAR* Kind, int32 Index, UMaterialInterface* Material, const FVector& Center, const FVector& Size, double Roll, const TCHAR* NodeKind)
  {
   const FName Key = FS47TownLevel::RemodelKey(P.Id, FString::Printf(TEXT("Front_%s_%02d"), Kind, Index));
   const FString Node = FString(TEXT("town-remodel:front:")) + NodeKind + TEXT(":") + P.Id;
   const FVector At = P.World(Center.X, Center.Y, Center.Z);
   const FTransform Plan(FRotator(0, 0, Roll), S47Three::ToUE(At), FVector(Size.X, Size.Z, Size.Y));
   UMaterialInstanceDynamic* Mid = Cast<UMaterialInstanceDynamic>(Material);
   UMaterialInterface* Base = Mid ? Mid->Parent.Get() : Material;
   UStaticMeshComponent* Baked = W->TownLevel && !bBareLot ? W->TownLevel->Claim(Key, &Plan, CubeMesh, FS47TownLevel::EProp::FrontWalk) : nullptr;
   static const bool bAudit = FParse::Param(FCommandLine::Get(), TEXT("S47FrontKitAudit"));
   if (bAudit)
   {
    const FVector Pos = Plan.GetLocation(), Scale = Plan.GetScale3D();
    UE_LOG(LogS47TownRemodel, Display, TEXT("S47 FrontWalk key=%s xyz=%.7f,%.7f,%.7f scale=%.7f,%.7f,%.7f roll=%.7f material=%s bound=%d"),
     *Key.ToString(), Pos.X, Pos.Y, Pos.Z, Scale.X, Scale.Y, Scale.Z, Roll, *GetPathNameSafe(Base), int32(Baked != nullptr));
   }
   UStaticMeshComponent* Piece = Baked;
   if (Baked)
   {
    // Restore UV/macro scaling, vertex dirt and joint tint only for the authored base.
    if (Mid && Baked->GetMaterial(0) == Base) W->TownLevel->UseMid(Baked, 0, Mid);
    W->AdoptNode(Baked, Parent, Node);
    ++Bound;
   }
   else Piece = Cube(W, ParentComp, Parent, CubeMesh, Material, At, Size, Node, Roll, false);
   const bool bJoint = FCString::Strcmp(NodeKind, TEXT("joint")) == 0;
   if (Piece && bJoint) Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   if (bAudit)
   {
    const bool bMatches = IsValid(Piece) && Piece->IsRegistered() && Piece->GetStaticMesh() == CubeMesh
     && (Baked || (Piece->GetComponentTransform().Equals(Plan, .0001) && Piece->GetMaterial(0) == Material))
     && Piece->GetCollisionEnabled() == (bJoint ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryOnly)
     && (bJoint || Piece->GetCollisionResponseToChannel(ECC_Visibility) == ECR_Block) && W->NodeOf(Piece) != INDEX_NONE;
    UE_LOG(LogS47TownRemodel, Display, TEXT("S47 FrontAudit key=%s bound=%d joint=%d matches=%d"),
     *Key.ToString(), int32(Baked != nullptr), int32(bJoint), int32(bMatches));
   }
  };
  for (const FFrontWalkSlab& Sb : Walk.Slabs)
  {
   WalkPiece(TEXT("Slab"), SlabIndex, SlabMat, Sb.SlabCenter, Sb.SlabSize, Sb.RollDeg, TEXT("slab")); ++N;
   WalkPiece(TEXT("Kerb"), SlabIndex, KerbMat, Sb.KerbCenter, Sb.KerbSize, Sb.RollDeg, TEXT("kerb")); ++N;
   ++SlabIndex;
  }
  for (const FFrontWalkJoint& Jt : Walk.Joints)
  {
   WalkPiece(TEXT("SlabJoint"), JointIndex, JointMat, Jt.SlabCenter, Jt.SlabSize, 0., TEXT("joint"));
   ++N;
   if (Jt.bHasKerbStrip)
   {
    WalkPiece(TEXT("KerbJoint"), JointIndex, JointMat, Jt.KerbCenter, Jt.KerbSize, 0., TEXT("joint"));
    ++N;
   }
   ++JointIndex;
  }
  UE_LOG(LogS47TownRemodel, Display, TEXT("S47 FrontWalk %s: %d/%d bound"), *P.Id, Bound, N);
  // Each flight's foot: on past the walk a landing slab; from the foot (or the walk's edge) a worn path out.
  UMaterialInterface* BandAsset = FarmGround(TEXT("M_Farm_GroundBand"));
  // (a worn path as a flat oval read as a pale hard-edged plate on the lots in the look4 N6 pictures: off unless path_opacity > 0)
  const double PathOpacity = S47J::Num(K, TEXT("path_opacity"), 0);
  UMaterialInterface* Path = PathOpacity > 0 ? StainMid(W, FLinearColor(.26f, .2f, .15f), PathOpacity) : nullptr;
  const FString PathName = TEXT("town-remodel:front:path:") + P.Id;
  for (const FLink& L : P.Links)
  {
   const FDescent Ds = DescentOf(W, P, L);
   if (Ds.Run <= 0 || !Ds.bAxisX) { if (Path && Ds.Run > 0) { const double Sg = L.Dir.StartsWith(TEXT("-")) ? -1 : 1, Ft = Sg > 0 ? Ds.R.Y1 : Ds.R.Y0, Mx = (Ds.R.X0 + Ds.R.X1) / 2; MeshStain(W, P, ParentComp, Parent, Path, FVector2D(Mx, Ft - Sg * .2), FVector2D(Mx, Ft + Sg * 3.), FMath::Max(.7, L.Width / 2 + .15), PathName, Ignore); ++N; } continue; }
   const double Sg = L.Dir.StartsWith(TEXT("-")) ? -1 : 1, Foot = Sg > 0 ? Ds.R.X1 : Ds.R.X0, My = (Ds.R.Y0 + Ds.R.Y1) / 2;
   double From = Foot;
   if (Sg == S && (Foot - Edge) * S > .05)
   {
    const double La = Foot - Sg * .1, Lb = Foot + Sg * 1.1, Ya = My - L.Width / 2 - .2, Yb = My + L.Width / 2 + .2;
    double Hi, Lo; Land(FMath::Min(La, Lb), FMath::Max(La, Lb), Ya, Yb, Hi, Lo);
    Cube(W, ParentComp, Parent, CubeMesh, SlabMat, P.World((La + Lb) / 2, My, (Hi + .04 + Lo - .2) / 2), FVector(FMath::Abs(Lb - La), Hi + .04 - (Lo - .2), Yb - Ya), TEXT("town-remodel:front:landing:") + P.Id + TEXT(":") + L.Id); ++N;
    From = Lb;
   }
   else if (Sg == S) From = Edge;
   if (Path) { MeshStain(W, P, ParentComp, Parent, Path, FVector2D(From - Sg * .15, My), FVector2D(From + Sg * S47J::Num(K, TEXT("path_m"), 3.5), My), FMath::Max(.7, L.Width / 2 + .15), PathName, Ignore); ++N; }
  }
  // The street lot's side edges (S47Lived lays it from the facade to the highway's shoulder, as MoveLot puts it): soil over the edge.
  const double WorldFX = P.Root.X + FX, RoadEdge = RoadEdgeX(P), Out = (RoadEdge - WorldFX) * P.Front;
  if (BandAsset && Out > 1 && Out < 40)
  {
   UMaterialInterface* Band = GroundMid(W, BandAsset, FLinearColor(.6f, .62f, .66f), S47J::Num(K, TEXT("lot_edge_opacity"), .75));
   const double XA = FX, XB = RoadEdge - P.Root.X;
   const int32 Count = FMath::Max(1, FMath::RoundToInt(FMath::Abs(XB - XA) / 4));
   for (const double Y : { F.Y0 - .6, F.Y1 + .6 })
    for (int32 I = 0; I < Count; ++I) GroundDecal(W, P, ParentComp, Band, FVector2D(FMath::Lerp(XA, XB, double(I) / Count), Y), FVector2D(FMath::Lerp(XA, XB, double(I + 1) / Count), Y), .8, 2,
     FString::Printf(TEXT("TownRemodelFront_%s_%03d"), *P.Id, Decals++));
  }
  // Oil where the cars stand (mesh stains: the lot is asphalt).
  UMaterialInterface* Oil = nullptr;
  for (const TSharedPtr<FJsonValue>& V : S47J::Arr(K, TEXT("oil")))
  {
   TArray<double> R; for (const TSharedPtr<FJsonValue>& X : V->AsArray()) R.Add(X->AsNumber());
   if (R.Num() < 5) continue;
   if (!Oil) Oil = StainMid(W, FLinearColor(.02f, .019f, .018f), S47J::Num(K, TEXT("oil_opacity"), .45));
   const FVector2D C(R[0], R[1]), Dir(FMath::Cos(FMath::DegreesToRadians(R[4])), FMath::Sin(FMath::DegreesToRadians(R[4])));
   MeshStain(W, P, ParentComp, Parent, Oil, C - Dir * R[2] / 2, C + Dir * R[2] / 2, R[3], TEXT("town-remodel:front:oil:") + P.Id, Ignore); ++N;
  }
  return N;
 }

 // CALICHE-GROUND-20261112 (s47.town.GroundFeedSheriff): the Feed & Seed and the sheriff's substation set in the ground as the school,
 // Mesa Diner V2 and the church are (S47GroundEdits): the land under the footprint, its platforms, the links' feet, the ground props and
 // the front walk level at the ground floor less proud_m (two risers: the floor stands proud, every door keeps a step or two, no door is
 // under the land), and over Bank metres round it a smooth bank back to the land as it lies, as shallow as slope (the truck's grade,
 // smoothstep's steepest point counted) lets within bank_min_m..bank_max_m. Config/TownRemodel/_look.json ground_pad.<building>.
 // Registered before anything of the building measures the land, so the descents (steps, ramps), the front kit's slabs and kerb, the
 // footing's decals, the street lot and the ground props all seat on the pad as they seat on the land today; the walker, the truck and
 // the plants follow SurfaceY. The drawn ground mesh follows once Tools/freeformterrain/site_ground.py has cut the same list into it
 // (S47GroundEdits::Baked; until then the log says NOT in the ground mesh). 0 (default): nothing registered, the land as today.
 const TCHAR* GroundPadSite(const FString& Id) { return Id == TEXT("feed") ? TEXT("townremodel-feed") : Id == TEXT("sheriff") ? TEXT("townremodel-sheriff") : nullptr; }
 TSet<FString> GroundPadsSet;
 struct FGroundPadPlan { FBox4 R; double Y = 0, Bank = 4, Worst = 0, Grade = 0, Room = 1e9; bool bOk = false, bCapped = false, bPulled = false; };
 TSet<FString> GroundPadsSkipped;   // asked for (s47.town.GroundFeedSheriff 1) but not in the ground mesh: not registered
 FGroundPadPlan PlanGroundPad(AS47Web* W, const FPlan& P)
 {
  FGroundPadPlan Out;
  if (!W) return Out;
  const TSharedPtr<FJsonObject> K = S47J::Obj(S47J::Obj(Look(), TEXT("ground_pad")), *P.Id);
  const double Proud = S47J::Num(K, TEXT("proud_m"), .34), Margin = S47J::Num(K, TEXT("margin_m"), 1.0), Slope = FMath::Max(.05, S47J::Num(K, TEXT("slope"), .2));
  const double BankMin = S47J::Num(K, TEXT("bank_min_m"), 3.0), BankMax = FMath::Max(BankMin, S47J::Num(K, TEXT("bank_max_m"), 10.0));
  // what stands on the ground: the footprint, its platforms (the feed's veranda and dock, the sheriff's stoops), each link's top and
  // the run its steps or ramp take out from it, the ground props, and the front walk out to its kerb
  FBox4 R = P.Foot;
  const auto Add = [&R](const FBox4& B) { if (B.Ok()) { R.X0 = FMath::Min(R.X0, B.X0); R.X1 = FMath::Max(R.X1, B.X1); R.Y0 = FMath::Min(R.Y0, B.Y0); R.Y1 = FMath::Max(R.Y1, B.Y1); } };
  double Floor = 0;
  for (const FPlatform& Pl : P.Platforms) { Add(Pl.R); Floor = FMath::Min(Floor, Pl.Z); }
  for (const FDoor& Dr : P.Doors) if (Dr.bExterior) Floor = FMath::Min(Floor, Dr.Floor);
  for (const FLink& L : P.Links)
  {
   FBox4 T = L.Top;
   const double Sg = L.Dir.StartsWith(TEXT("-")) ? -1 : 1, Run = (L.bRamp ? FMath::Max(L.Run, Proud / .12) : 2 * .30) + .3;
   if (L.Dir.EndsWith(TEXT("x"))) (Sg > 0 ? T.X1 : T.X0) += Sg * Run; else (Sg > 0 ? T.Y1 : T.Y0) += Sg * Run;
   Add(T);
  }
  for (const FGroundProp& G : P.Ground) Add(G.bRect ? G.R : FBox4{ G.X - .5, G.X + .5, G.Y - .5, G.Y + .5 });
  {
   const TSharedPtr<FJsonObject> FK = S47J::Obj(S47J::Obj(Look(), TEXT("front_kit")), *P.Id);
   const double S = P.Front > 0 ? 1 : -1, FX = S > 0 ? P.Foot.X1 : P.Foot.X0;
   double Line = FX;
   for (const FPlatform& Pl : P.Platforms) if (FMath::Abs((S > 0 ? Pl.R.X0 : Pl.R.X1) - FX) < .15) Line = S > 0 ? FMath::Max(Line, Pl.R.X1) : FMath::Min(Line, Pl.R.X0);
   const double Edge = Line + S * (S47J::Num(FK, TEXT("apron_m"), 1.2) + .3);
   Add(FBox4{ FMath::Min(FX, Edge), FMath::Max(FX, Edge), P.Foot.Y0, P.Foot.Y1 });
  }
  R = R.Grown(Margin);
  Out.R = R;
  const FVector O = W->Obj(TEXT("world.town.group")).WorldPosition();
  Out.Y = P.Root.Y + Floor - Proud - O.Y;   // SurfaceY's terms
  const auto Natural = [&](double BX, double BY) { return S47RoadTerrain::NaturalY(P.Root.X + BX - O.X, P.Root.Z - BY - O.Z); };
  // the highway: the pad and its bank stop 0.5 m short of the shoulder on the front side (RoadEdgeX, as the street lot and the front
  // kit's lot edges); the bank is narrowed to the room there, and where not even 1 m is left the pad's front edge is pulled back
  {
   const double FrontEdge = P.Root.X + (P.Front > 0 ? R.X1 : R.X0);
   Out.Room = (RoadEdgeX(P) - FrontEdge) * P.Front - .5;
   if (Out.Room < 1)
   {
    const double Pull = 1 - Out.Room;
    (P.Front > 0 ? R.X1 : R.X0) -= P.Front * Pull;
    Out.Room = 1; Out.bPulled = true;
    Out.R = R;
   }
  }
  // the bank: the narrowest (bank_min_m up, by half metres, to bank_max_m or the room before the highway) whose steepest grade over the
  // whole bank, the land as S47GroundEdits::Apply makes it, measured out from the pad's edge every half metre along rays from every 2 m of
  // the edge, is within slope; none: the gentlest of them
  const auto Edited = [&](double BX, double BY, double Bank)
  {
   const double Dx = FMath::Max3(R.X0 - BX, 0., BX - R.X1), Dy = FMath::Max3(R.Y0 - BY, 0., BY - R.Y1), D = FMath::Sqrt(Dx * Dx + Dy * Dy);
   const double N = Natural(BX, BY);
   if (D >= Bank) return N;
   const double T = FMath::Clamp(D / Bank, 0., 1.), Wt = 1 - T * T * (3 - 2 * T);
   return N + (Out.Y - N) * Wt;
  };
  const auto Steepest = [&](double Bank)
  {
   double G = 0;
   const int32 NX = FMath::Max(2, FMath::CeilToInt32((R.X1 - R.X0) / 2)), NY = FMath::Max(2, FMath::CeilToInt32((R.Y1 - R.Y0) / 2));
   const auto Ray = [&](double BX, double BY, double UX, double UY)
   {
    double Was = Edited(BX, BY, Bank);
    for (double D = .5; D <= Bank + .51; D += .5) { const double Y = Edited(BX + UX * D, BY + UY * D, Bank); G = FMath::Max(G, FMath::Abs(Y - Was) / .5); Was = Y; }
   };
   for (int32 I = 0; I <= NX; ++I) { const double BX = FMath::Lerp(R.X0, R.X1, double(I) / NX); Ray(BX, R.Y0, 0, -1); Ray(BX, R.Y1, 0, 1); }
   for (int32 J = 0; J <= NY; ++J) { const double BY = FMath::Lerp(R.Y0, R.Y1, double(J) / NY); Ray(R.X0, BY, -1, 0); Ray(R.X1, BY, 1, 0); }
   for (const double CX : { -1., 1. }) for (const double CY : { -1., 1. }) Ray(CX < 0 ? R.X0 : R.X1, CY < 0 ? R.Y0 : R.Y1, CX * UE_INV_SQRT_2, CY * UE_INV_SQRT_2);
   return G;
  };
  {
   double Wst = 0;
   for (const double X : { R.X0, (R.X0 + R.X1) / 2, R.X1 }) for (const double Y : { R.Y0, (R.Y0 + R.Y1) / 2, R.Y1 }) if (X == R.X0 || X == R.X1 || Y == R.Y0 || Y == R.Y1) Wst = FMath::Max(Wst, FMath::Abs(Natural(X, Y) - Out.Y));
   Out.Worst = Wst;
  }
  const double Top = FMath::Min(BankMax, Out.Room);
  Out.bCapped = Top < BankMax;
  double Lo = FMath::Min(BankMin, Top), Best = 1e9;
  Out.Bank = Lo;
  for (double Bank = Lo; Bank <= Top + .01; Bank += .5)
  {
   const double G = Steepest(Bank);
   if (G < Best) { Best = G; Out.Bank = Bank; }
   if (G <= Slope) break;
  }
  Out.Grade = Best;
  Out.R = R;
  Out.bOk = true;
  return Out;
 }
 void GroundPad(AS47Web* W, const FPlan& P)
 {
  const TCHAR* Site = GroundPadSite(P.Id);
  if (!Site || !W) return;
  const bool bWant = CVarGroundFeedSheriff.GetValueOnGameThread() != 0 && !P.bSide;
  if (!bWant)
  {
   if (GroundPadsSet.Remove(Site)) { S47GroundEdits::Set(Site, {}, {}); S47FreeformTerrain::SitesChanged(W); }
   return;
  }
  const FGroundPadPlan G = PlanGroundPad(W, P);
  if (!G.bOk) return;
  const FVector O = W->Obj(TEXT("world.town.group")).WorldPosition();
  S47GroundEdits::FPad Pad;
  Pad.R.X = P.Root.X - O.X + (G.R.X0 + G.R.X1) * .5; Pad.R.Z = P.Root.Z - O.Z - (G.R.Y0 + G.R.Y1) * .5;
  Pad.R.HalfX = (G.R.X1 - G.R.X0) * .5; Pad.R.HalfZ = (G.R.Y1 - G.R.Y0) * .5;
  Pad.Y = G.Y; Pad.Bank = G.Bank;
  // Only what the drawn ground mesh and its collision hold is played on: an unbaked pad would put the walker and SurfaceY off the land
  // that is drawn. -S47GroundEditsDump (to make the bake's list) or -S47GroundPadUnbaked (a dev look at the walker's side) register it anyway.
  S47GroundEdits::Set(Site, { Pad }, {});
  const bool bBaked = S47GroundEdits::BakedMatch(Site);
  static const bool bForce = FParse::Param(FCommandLine::Get(), TEXT("S47GroundEditsDump")) || FParse::Param(FCommandLine::Get(), TEXT("S47GroundPadUnbaked"));
  const bool bKeep = bBaked || bForce;
  GroundPadsSkipped.Remove(Site);
  if (bKeep) GroundPadsSet.Add(Site);
  else { S47GroundEdits::Set(Site, {}, {}); GroundPadsSet.Remove(Site); GroundPadsSkipped.Add(Site); }
  S47FreeformTerrain::SitesChanged(W);
  UE_LOG(LogS47TownRemodel, Display, TEXT("S47: town remodel %s: ground pad (s47.town.GroundFeedSheriff 1) frame B x %.1f..%.1f y %.1f..%.1f at the floor %+.2f m, bank %.1f m (the land up to %.2f m off the pad at its edge, the bank's steepest %.0f %% over its whole width; %.1f m left before the highway's shoulder%s%s); %s"),
   *P.Id, G.R.X0, G.R.X1, G.R.Y0, G.R.Y1, G.Y + O.Y - P.Root.Y, G.Bank, G.Worst, G.Grade * 100, G.Room, G.bCapped ? TEXT(", the bank narrowed to it") : TEXT(""), G.bPulled ? TEXT(", the pad's front edge pulled back") : TEXT(""),
   bBaked ? TEXT("baked into the ground mesh") : bForce ? TEXT("NOT in the ground mesh: registered only for the dump or the dev look (-S47GroundEditsDump / -S47GroundPadUnbaked)") : TEXT("not baked; pad skipped (bake: -S47GroundEditsDump, then Tools/freeformterrain/site_ground.py and run_import.py --only Road)"));
 }

 bool Stand(US47Main* M, FBuilt& B)
 {
  AS47Web* W = M->Web;
  const FPlan& P = B.Plan;
  const int32 Parent = W->Handle(TEXT("world.town.group"));
  const FS47WebNode* PN = W->Node(Parent);
  USceneComponent* ParentComp = PN ? PN->Comp.Get() : nullptr;
  if (!ParentComp) { B.Why = TEXT("no town group in this world"); return false; }
  // Every part first: one that does not load leaves the room to S47CalicheAccess, whole.
  TMap<FString, UStaticMesh*> Meshes;
  for (const FPart& Pt : P.Parts)
  {
   UStaticMesh* Mesh = LoadNamed<UStaticMesh>(MeshPath(P, Pt.Name), LOAD_NoWarn | LOAD_Quiet);
   if (!Mesh) { B.Why = FString::Printf(TEXT("part %s is not imported (%s)"), *Pt.Name, *MeshPath(P, Pt.Name)); return false; }
   Meshes.Add(Pt.Name, Mesh);
  }
  // (a leaf that names no listed part would be a door one cannot see: the contract's rules refuse it, and so does this)
  for (const FDoor& Dr : P.Doors) for (const FDoorLeaf& L : Dr.Leaves) if (!Meshes.Contains(L.Part)) { B.Why = FString::Printf(TEXT("door %s: its leaf %s is not one of the parts"), *Dr.Id, *L.Part); return false; }
  UStaticMesh* CubeMesh = LoadNamed<UStaticMesh>(PathCube);
  UMaterialInterface* Lit = LoadNamed<UMaterialInterface>(PathLit);
  const bool bCountyRadio = W->CountyRadio && P.Id == TEXT("radio");
  if (bCountyRadio)
  {
   B.CountyFrame = W->CountyRadio->RadioFrame();
   if (!B.CountyFrame.IsValid())
   {
    B.Why = TEXT("County AM1420 requires its live studio glass frame");
    UE_LOG(LogS47TownRemodel, Error, TEXT("%s"), *B.Why);
    return false;
   }
  }
  ULevel* const RadioLevel = bCountyRadio ? S47CountyMap::FindLayer(W->GetWorld(), S47CountyMap::Radio) : nullptr;
  TMap<FName, UStaticMeshComponent*> CountyParts;
  if (RadioLevel)
  {
   for (AActor* RadioActor : RadioLevel->Actors)
   {
    if (!IsValid(RadioActor)) continue;
    for (const FName ActorTag : RadioActor->Tags)
    {
     if (!ActorTag.ToString().StartsWith(TEXT("S47TownPart.radio."))) continue;
     UStaticMeshComponent* RadioComp = Cast<UStaticMeshComponent>(RadioActor->GetRootComponent());
     if (!RadioComp) RadioComp = RadioActor->FindComponentByClass<UStaticMeshComponent>();
     if (RadioComp && !CountyParts.Contains(ActorTag)) CountyParts.Add(ActorTag, RadioComp);
    }
   }
  }
  // CALICHE-GROUND: the land set to the building before anything of it measures the land (s47.town.GroundFeedSheriff)
  if (!bCountyRadio) GroundPad(W, P);

  // ---- what was there
  RetireOld(B);
  if (P.Id == TEXT("radio"))
  {
   // The old studio's photograph stood against the old rear wall, now the middle of the equipment room.
   for (const FString& Path : W->PathsUnder(TEXT("world.town.runtime.panels.studio."))) { FS47Obj O = W->Obj(Path); if (O) { O.SetVisible(false); B.HiddenObjs.Add(O); } }
   // The buzzer's dialogue stays; it goes where the new jamb has it.
   if (const FAnchor* A = P.Anchors.FindByPredicate([](const FAnchor& K) { return K.Id == TEXT("buzzer"); }))
   {
    FS47Obj Buzzer = W->Obj(TEXT("world.town.proxies.amDoor"));
    if (Buzzer) { const FVector NewAt = PlanWorld(B, A->At.X, A->At.Y, 0); FVector At = Buzzer.Position(); At.X += NewAt.X - Buzzer.WorldPosition().X; At.Z += NewAt.Z - Buzzer.WorldPosition().Z; Buzzer.SetPosition(At); }
   }
  }
  const int32 Gone = bCountyRadio ? 0 : ClearOld(W, P);

  // ---- the parts
  TMap<FString, UStaticMeshComponent*> Comps;
  TArray<const UPrimitiveComponent*> FrontIgnore;
  for (const FPart& Pt : P.Parts)
  {
   if (Pt.Role == TEXT("door") || Pt.Role == TEXT("ground")) continue;
   const FName PartKey = FS47TownLevel::RemodelKey(P.Id, Pt.Name);
   if (bCountyRadio)
   {
    if (UStaticMeshComponent* Existing = CountyParts.FindRef(PartKey))
    {
     NaniteGuard(Existing, P.Id, Pt.Name);
     Comps.Add(Pt.Name, Existing);
     FrontIgnore.Add(Existing);
    }
    else
    {
     UE_LOG(LogS47TownRemodel, Warning, TEXT("S47 County AM1420: missing part %s in level"), *PartKey.ToString());
    }
    continue;
   }
   if (W->TownLevel)
   {
    if (auto* Baked = W->TownLevel->Claim(PartKey))
    {
     NaniteGuard(Baked, P.Id, Pt.Name);
     Comps.Add(Pt.Name, Baked);
     FrontIgnore.Add(Baked);
     continue;
    }
   }
   UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(W);
   C->ComponentTags.AddUnique(PartKey);
   C->SetupAttachment(ParentComp); C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(Meshes[Pt.Name]);
   NaniteGuard(C, P.Id, Pt.Name);
   // (role dirt, look lift: a decal sheet over the walls, neither seen by traces nor casting a shadow)
   const bool bGlass = Pt.Role == TEXT("glass"), bDirt = Pt.Role == TEXT("dirt"), bSeen = !bGlass && !bDirt && Pt.Role != TEXT("fixtures");
   C->SetCollisionEnabled(bSeen ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision); C->SetCollisionResponseToAllChannels(ECR_Ignore);
   C->SetCollisionResponseToChannel(ECC_Visibility, bSeen ? ECR_Block : ECR_Ignore); C->SetCastShadow(!bGlass && !bDirt);
   C->SetReceivesDecals(false); // (look2: the ground's strips and the old lot are projected down; a wall they reach is not painted)
   C->RegisterComponent(); C->SetWorldLocation(S47Three::ToUE(P.Root));
   W->AdoptNode(C, Parent, TEXT("town-remodel:") + Pt.Name);
   Comps.Add(Pt.Name, C);
   FrontIgnore.Add(C);
  }
  for (const FGlow& G : P.Glows)
   if (UStaticMeshComponent* C = Comps.FindRef(G.Part))
   {
    const int32 Slot = C->GetMaterialIndex(FName(*G.Slot));
    UMaterialInterface* Mat = Slot != INDEX_NONE ? C->GetMaterial(Slot) : nullptr;
    FLinearColor Base = FLinearColor::Black;
    if (!Mat || !Mat->GetVectorParameterValue(FMaterialParameterInfo(TEXT("EmissiveFactor")), Base)) { UE_LOG(LogS47TownRemodel, Warning, TEXT("S47: town remodel %s: glow %s/%s has no EmissiveFactor; left as imported"), *P.Id, *G.Part, *G.Slot); continue; }
    FS47TownLevel* MidOwner = bCountyRadio ? W->CountyRadio.Get() : W->TownLevel.Get();
    if (UMaterialInstanceDynamic* Mid = MidOwner ? MidOwner->UseMid(C, Slot) : C->CreateDynamicMaterialInstance(Slot))
    {
     FGlowRt& R = B.Glows.Add_GetRef({ G.Group, Mid, Base, G.Slot, Base });
     R.Part = G.Part;
     // (NEON-20261119: which slots are neon, by name; each its own seed so no two tubes stutter together)
     R.bNeon = S47Neon::SlotKind(G.Slot, R.Tube);
     R.Seed = GetTypeHash(G.Part + G.Slot);
     float CoreWas = 0;
     if (R.bNeon && Mat->GetScalarParameterValue(FMaterialParameterInfo(TEXT("Core")), CoreWas)) R.Core = CoreWas;
    }
   }
  // NEON-20261119: each neon sign's halo and spill, at its anchor (the Plaza's blade and marquee, 1420 AM's ON AIR in the studio
  // window). Size: the halo card past the anchor's own (metres each side); share: the halo's brightness; lm: the spill.
  {
   struct FNeonSpec { const TCHAR* Building; const TCHAR* Anchor; const TCHAR* Part; const TCHAR* SlotHas; double PadW, PadH, Share, Lumens, Out, Reach; bool bTwoSided; };
   static const FNeonSpec Specs[] = {
    { TEXT("cinema"), TEXT("sign_plaza"), TEXT("SM_TR_Cinema_Signs_Blade"), TEXT("Neon"), .7, .8, 1.0, 70, 2.2, 900, true },
    { TEXT("cinema"), TEXT("marquee"), TEXT("SM_TR_Cinema_Signs"), TEXT("Neon"), .6, .5, .35, 90, 1.2, 650, false },
    { TEXT("radio"), TEXT("onair_window"), TEXT("SM_TR_Radio_Fixtures"), TEXT("OnAir"), .8, .6, 1.0, 0, .3, 300, false },
   };
   for (const FNeonSpec& S : Specs)
   {
    if (P.Id != S.Building) continue;
    const FAnchor* A = P.Anchors.FindByPredicate([&S](const FAnchor& K) { return K.Id == S.Anchor; });
    if (!A) continue;
    FNeonRt R;
    for (int32 I = 0; I < B.Glows.Num(); ++I) if (B.Glows[I].bNeon && B.Glows[I].Part == S.Part && B.Glows[I].Slot.Contains(S.SlotHas)) R.Glows.Add(I);
    if (R.Glows.IsEmpty()) continue;
    R.Part = Comps.FindRef(S.Part);
    if (const UStaticMeshComponent* Pc = Comps.FindRef(S.Part); Pc && Pc->GetStaticMesh() && Pc->GetStaticMesh()->GetRenderData())
     for (int32 L = 0; L < Pc->GetStaticMesh()->GetRenderData()->LODResources.Num(); ++L)
     {
      FString Secs;
      for (const FStaticMeshSection& Sec : Pc->GetStaticMesh()->GetRenderData()->LODResources[L].Sections)
       Secs += FString::Printf(TEXT(" %s(%d)"), (Pc->GetStaticMesh()->GetStaticMaterials().IsValidIndex(Sec.MaterialIndex) ? *Pc->GetStaticMesh()->GetStaticMaterials()[Sec.MaterialIndex].MaterialSlotName.ToString() : TEXT("?")), Sec.NumTriangles);
      UE_LOG(LogS47TownRemodel, Display, TEXT("S47: neon %s LOD%d sections:%s"), S.Part, L, *Secs);
     }
    // (the hue: the strongest of its tubes, as their peak is 1)
    FLinearColor Hue = FLinearColor::Black;
    for (const int32 I : R.Glows) { const FLinearColor& Bc = B.Glows[I].Base; const float Pk = FMath::Max3(Bc.R, Bc.G, Bc.B); if (Pk > 1e-4f) Hue += Bc / Pk; }
    { const float Pk = FMath::Max3(Hue.R, Hue.G, Hue.B); Hue = Pk > 1e-4f ? Hue / Pk : FLinearColor::Red; Hue.A = 1; }
    const FVector N3(A->NX, 0, -A->NY);
    R.Sign.Name = FString(S.Building) + TEXT("_") + S.Anchor;
    R.Sign.Centre = S47Three::ToUE(PlanWorld(B, A->At.X, A->At.Y, A->At.Z)); R.Sign.Normal = PlanDirUE(B, FVector(A->NX, A->NY, 0)).GetSafeNormal();
    R.Sign.Size = FVector2D((A->W + S.PadW) * 100, (A->H + S.PadH) * 100);
    R.Sign.Colour = Hue; R.Sign.HaloShare = S.Share; R.Sign.SpillLumens = S.Lumens; R.Sign.SpillOut = S.Out * 100; R.Sign.Reach = S.Reach; R.Sign.bTwoSided = S.bTwoSided; R.Sign.bBillboard = S.bTwoSided;
    if (R.Sign.Make(W)) B.Neon.Add(MoveTemp(R));
   }
  }

  // ---- the walk: walls, furniture, doors
  const FString Tag = FString(TEXT("remodel:")) + P.Id;
  for (const TCHAR* Area : { TEXT("road"), TEXT("diner") })
  {
   TArray<FS47Rect>& Cs = W->CollidersMutable(Area);
   for (const FWall& Wl : P.Walls) AddWalkRects(Cs, B, Wl.R, Wl.Z0, Wl.Z1, Tag + TEXT(":wall:") + Wl.Id);
   for (const FFurniture& Fu : P.Furniture) if (!Fu.bSeat) AddWalkRects(Cs, B, Fu.R, Fu.Floor - .4, Fu.Floor + .9, Tag + TEXT(":furniture:") + Fu.Id);
   for (const FDoor& Dr : P.Doors)
    if (!Dr.Leaves.IsEmpty() || Dr.Locked())
    {
     FBox4 R = Dr.Blocker();
     (Dr.bAxisX ? R.X0 : R.Y0) += .04; (Dr.bAxisX ? R.X1 : R.Y1) -= .04;
     AddWalkRects(Cs, B, R, Dr.Floor - .4, Dr.Floor + .9, DoorCollider(B, Dr));
    }
   TArray<FS47Rect>& Zs = W->ZonesMutable(Area);
   Zs.Add(Zone(B, P.Foot, Tag + TEXT(":zone")));
   for (const FDoor& Dr : P.Doors) if (Dr.bExterior) Zs.Add(Zone(B, Dr.Passage(1.5).Grown(.4), Tag + TEXT(":zone:") + Dr.Id));
   for (const FPlatform& Pl : P.Platforms) Zs.Add(Zone(B, Pl.R.Grown(WalkR), Tag + TEXT(":zone:") + Pl.Id));
  }

  // ---- the floors, low to high (the highest is asked first)
  // (a room's floor reaches a hand into its walls: no sliver without a floor between a room and its door openings)
  for (const FRoom& R : P.Rooms) AddFloor(B, R.R.Grown(.2), R.Floor, R.Floor, true);
  for (const FDoor& Dr : P.Doors) AddFloor(B, Dr.Passage(), Dr.Floor, Dr.Floor, true);
  for (const FPlatform& Pl : P.Platforms) AddFloor(B, Pl.R.Grown(WalkR), Pl.Z, Pl.Z, true);
  for (const FFlight& Fl : P.Flights) AddFloor(B, Fl.R, Fl.Za, Fl.Zb, Fl.bAxisX);
  for (const FLanding& La : P.Landings) AddFloor(B, La.R, La.Z, La.Z, true);
  {
   double MinX = 0, MaxX = 0, MinZ = 0, MaxZ = 0;
   PlanBounds(B, P.Foot, MinX, MaxX, MinZ, MaxZ);
   B.Truck.Add(FS47Obstacle::Box(MinX, MaxX, MinZ, MaxZ));
   for (const FPlatform& Pl : P.Platforms)
   {
    PlanBounds(B, Pl.R, MinX, MaxX, MinZ, MaxZ);
    B.Truck.Add(FS47Obstacle::Box(MinX, MaxX, MinZ, MaxZ));
   }
  }

  // ---- down to the ground at each link: steps or a ramp of the measured height
  UMaterialInstanceDynamic* Stone = nullptr;
  if (!bCountyRadio && CubeMesh && Lit) { Stone = UMaterialInstanceDynamic::Create(Lit, W); Stone->SetVectorParameterValue(TEXT("Color"), S47Three::Hex(0x777366)); Stone->SetScalarParameterValue(TEXT("Roughness"), .95f); }
  if (!bCountyRadio) for (const FLink& L : P.Links)
  {
   const FDescent Ds = DescentOf(W, P, L);
   const double TopZ = Ds.Top - P.Root.Y, GroundZ = Ds.Ground - P.Root.Y;
   const bool bPlus = !L.Dir.StartsWith(TEXT("-"));
   // Out past the foot onto the land, so the walk's zone hands over to the open ground.
   FBox4 Reach = Ds.R;
   (Ds.bAxisX ? (bPlus ? Reach.X1 : Reach.X0) : (bPlus ? Reach.Y1 : Reach.Y0)) += bPlus ? 1.2 : -1.2;
   (Ds.bAxisX ? (bPlus ? Reach.X0 : Reach.X1) : (bPlus ? Reach.Y0 : Reach.Y1)) += bPlus ? -.9 : .9;
   for (const TCHAR* Area : { TEXT("road"), TEXT("diner") }) W->ZonesMutable(Area).Add(Zone(B, Reach.Grown(.1), Tag + TEXT(":zone:") + L.Id));
   AddFloor(B, L.Top.Grown(WalkR), TopZ, TopZ, true);
   if (Ds.Run <= 0) continue;
   if (!Ds.bDown) UE_LOG(LogS47TownRemodel, Warning, TEXT("S47: town remodel %s: the ground at %s is %.2f m OVER the floor; the door is below the land there"), *P.Id, *L.Id, Ds.Ground - Ds.Top);
   // The slope the feet take: from the slab's height at the edge to the ground's at the foot.
   AddFloor(B, Ds.R, bPlus ? TopZ : GroundZ, bPlus ? GroundZ : TopZ, Ds.bAxisX);
   B.Truck.Add(FS47Obstacle::Box(P.Root.X + Ds.R.X0, P.Root.X + Ds.R.X1, P.Root.Z - Ds.R.Y1, P.Root.Z - Ds.R.Y0));
   if (!Stone) continue;
   const double MidX = (Ds.R.X0 + Ds.R.X1) / 2, MidY = (Ds.R.Y0 + Ds.R.Y1) / 2;
   if (L.bRamp)
   {
    const double Len = FMath::Sqrt(Ds.Run * Ds.Run + FMath::Square(TopZ - GroundZ));
    // (the slab's own yaw-free slope: its pitch is the fall along the frame's axis as Unreal sees it)
    // Unreal: a positive pitch lifts the +x end, a positive roll lowers the +y end, and the frame's +y is Unreal's -y.
    const double Fall = FMath::RadiansToDegrees(FMath::Atan2(GroundZ - TopZ, Ds.Run)) * (bPlus ? 1 : -1);
    FrontIgnore.Add(Cube(W, ParentComp, Parent, CubeMesh, Worn(W, P, StepMaterial(P, L, false), FMath::Sqrt(Len * L.Width), Stone), P.World(MidX, MidY, (TopZ + GroundZ) / 2 - .06), Ds.bAxisX ? FVector(Len, .12, L.Width) : FVector(L.Width, .12, Len), TEXT("town-remodel:ramp:") + P.Id + TEXT(":") + L.Id, Fall, Ds.bAxisX));
   }
   else
   {
    const double Tread = Ds.Run / Ds.Steps;
    UMaterialInterface* TreadMat = Worn(W, P, StepMaterial(P, L, false), FMath::Sqrt(L.Width * Tread), Stone);
    for (int32 K = 1; K <= Ds.Steps; ++K)
    {
     const double Top = FMath::Lerp(TopZ, GroundZ, double(K) / Ds.Steps), Bottom = FMath::Min(FMath::Min(TopZ, GroundZ) - .25, Top - .2);
     const double Along = (K - .5) * Tread * (bPlus ? 1 : -1);
     const double Edge = Ds.bAxisX ? (bPlus ? Ds.R.X0 : Ds.R.X1) : (bPlus ? Ds.R.Y0 : Ds.R.Y1);
     const FVector At = Ds.bAxisX ? P.World(Edge + Along, MidY, (Top + Bottom) / 2) : P.World(MidX, Edge + Along, (Top + Bottom) / 2);
     FrontIgnore.Add(Cube(W, ParentComp, Parent, CubeMesh, TreadMat, At, Ds.bAxisX ? FVector(Tread, Top - Bottom, L.Width) : FVector(L.Width, Top - Bottom, Tread), TEXT("town-remodel:step:") + P.Id + TEXT(":") + L.Id));
         }
         // Cheek walls (look lift, defect 3): a flight of more than two risers gets a 20 cm concrete cheek on each open side, its top
         // 25 cm over the nosing line, down into the ground; it holds the walk and the truck like a wall.
         if (Ds.Steps > 2)
         {
     const double Len = FMath::Sqrt(Ds.Run * Ds.Run + FMath::Square(TopZ - GroundZ)), Fall = FMath::RadiansToDegrees(FMath::Atan2(GroundZ - TopZ, Ds.Run)) * (bPlus ? 1 : -1);
     const double Deep = .25 + .55;
     UMaterialInterface* CheekMat = Worn(W, P, StepMaterial(P, L, true), FMath::Sqrt(Len * Deep), Stone);
     for (const double Side : { -1., 1. })
     {
      const double Off = Side * (L.Width / 2 + .1);
      const FVector At = Ds.bAxisX ? P.World(MidX, MidY + Off, (TopZ + GroundZ) / 2 + .25 - Deep / 2) : P.World(MidX + Off, MidY, (TopZ + GroundZ) / 2 + .25 - Deep / 2);
      FrontIgnore.Add(Cube(W, ParentComp, Parent, CubeMesh, CheekMat, At, Ds.bAxisX ? FVector(Len, Deep, .2) : FVector(.2, Deep, Len), TEXT("town-remodel:cheek:") + P.Id + TEXT(":") + L.Id, Fall, Ds.bAxisX));
      // the top step's end is level: a short block there so the cheek meets the slab without a gap
      FBox4 Cheek = Ds.bAxisX ? FBox4{ Ds.R.X0, Ds.R.X1, MidY + Off - .1, MidY + Off + .1 } : FBox4{ MidX + Off - .1, MidX + Off + .1, Ds.R.Y0, Ds.R.Y1 };
      for (const TCHAR* Area : { TEXT("road"), TEXT("diner") }) AddWalkRects(W->CollidersMutable(Area), B, Cheek, FMath::Min(TopZ, GroundZ) - .4, FMath::Max(TopZ, GroundZ) + .9, Tag + TEXT(":cheek:") + L.Id);
     }
         }
   }
  }
  // Highest first, and before every floor a prop laid down (the old station's lobby among them).
  B.Floors.StableSort([](const FFloorRt& X, const FFloorRt& Y) { return FMath::Max(X.Y0, X.Y1) > FMath::Max(Y.Y0, Y.Y1); });
  LayFloors(B);

  // ---- what stands on the ground beside it: each seated on the land where it is, with what it holds of the walk and the truck
  if (!bCountyRadio) for (const FGroundProp& G : P.Ground)
  {
   UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(W);
   C->SetupAttachment(ParentComp); C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(Meshes.FindRef(G.Part));
   NaniteGuard(C, P.Id, G.Part);
   C->SetCollisionEnabled(ECollisionEnabled::QueryOnly); C->SetCollisionResponseToAllChannels(ECR_Ignore); C->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
   C->SetReceivesDecals(false);
   C->RegisterComponent();
   // (the lowest of its corners, so nothing of it hangs in the air; its own foot is modelled a hand deep)
   double Y = GroundAt(W, P, G.X, G.Y);
   if (G.bRect) for (const double CX : { G.R.X0, G.R.X1 }) for (const double CY : { G.R.Y0, G.R.Y1 }) Y = FMath::Min(Y, GroundAt(W, P, CX, CY));
   C->SetWorldLocation(S47Three::ToUE(FVector(P.Root.X + G.X, Y, P.Root.Z - G.Y))); C->SetWorldRotation(FRotator(0, -G.Yaw, 0));
   W->AdoptNode(C, Parent, TEXT("town-remodel:ground:") + P.Id + TEXT(":") + G.Id);
   FrontIgnore.Add(C);
   if (!G.bRect) continue;
   for (const TCHAR* Area : { TEXT("road"), TEXT("diner") }) AddWalkRects(W->CollidersMutable(Area), B, G.R, -1e9 - P.Root.Y, 1e9 - P.Root.Y, Tag + TEXT(":ground:") + G.Id);
   B.Truck.Add(FS47Obstacle::Box(P.Root.X + G.R.X0, P.Root.X + G.R.X1, P.Root.Z - G.R.Y1, P.Root.Z - G.R.Y0));
  }

  // ---- look4: the front's walk, kerb, landings, paths, lot edges and oil (s47.TownRemodelGround 0: none)
  if (!bCountyRadio && CVarTownRemodelGround.GetValueOnGameThread() && Stone)
  {
   int32 Decals = 0; LotLift = 0;
   const int32 Pieces = FrontKit(W, P, ParentComp, Parent, CubeMesh, Stone, Decals, &FrontIgnore);
   if (Pieces + Decals) UE_LOG(LogS47TownRemodel, Display, TEXT("S47: town remodel %s: front kit: %d slabs, kerbs and stain sheets, %d ground decals; lot surface up to %.2f m over the land"), *P.Id, Pieces, Decals, LotLift);
  }
  // (look6: -S47TownRemodelGroundLog: what the eye sees on the ground before the front, every 2 m out to 24 m: the component and its
  // first material, to find a tone step's owner)
  if (FParse::Param(FCommandLine::Get(), TEXT("S47TownRemodelGroundLog")) && W->GetWorld() && !P.bSide)
  {
   const double FX = P.Front > 0 ? P.Foot.X1 : P.Foot.X0;
   for (double Out = 2; Out <= 24; Out += 2) for (double Y = -12; Y <= 12; Y += 3)
   {
    const double G = GroundAt(W, P, FX + P.Front * Out, Y);
    const FVector T = P.World(FX + P.Front * Out, Y, 0);
    FHitResult Hit; FCollisionQueryParams Q(TEXT("S47TownRemodelGroundLog"), true);
    const bool bHit = W->GetWorld()->LineTraceSingleByChannel(Hit, S47Three::ToUE(FVector(T.X, G + 3, T.Z)), S47Three::ToUE(FVector(T.X, G - 1, T.Z)), ECC_Visibility, Q);
    const UPrimitiveComponent* Hc = bHit ? Hit.GetComponent() : nullptr;
    const UMaterialInterface* Hm = Hc ? Hc->GetMaterial(0) : nullptr;
    UE_LOG(LogS47TownRemodel, Display, TEXT("S47: town remodel %s ground out %.0f across %.0f: land %.2f hit %s %.2f %s %s"), *P.Id, Out, Y, G, bHit ? TEXT("yes") : TEXT("no"), bHit ? Hit.ImpactPoint.Z / 100. : 0., Hc ? *Hc->GetName() : TEXT("-"), Hm ? *Hm->GetPathName() : TEXT("-"));
   }
  }

  // ---- the doors
  for (int32 I = 0; I < P.Doors.Num(); ++I)
  {
   const FDoor& Pd = P.Doors[I];
   FDoorRt Dr; Dr.Plan = I; Dr.bOpen = Pd.Start == TEXT("open") || (Pd.Leaves.IsEmpty() && !Pd.Locked());
   for (const FDoorLeaf& L : Pd.Leaves)
   {
    UStaticMeshComponent* C = bCountyRadio ? CountyParts.FindRef(FS47TownLevel::RemodelKey(P.Id, L.Part)) : nullptr;
    if (C)
    {
     C->SetMobility(EComponentMobility::Movable);
     C->SetCollisionEnabled(ECollisionEnabled::QueryOnly); C->SetCollisionResponseToAllChannels(ECR_Ignore);
     C->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block); C->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Block);
    }
    else
    {
     C = NewObject<UStaticMeshComponent>(W);
     C->SetupAttachment(bCountyRadio ? W->GetRootComponent() : ParentComp); C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(Meshes.FindRef(L.Part));
     C->SetCollisionEnabled(ECollisionEnabled::QueryOnly); C->SetCollisionResponseToAllChannels(ECR_Ignore);
     C->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block); C->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Block);
     C->SetReceivesDecals(false);
     C->RegisterComponent();
    }
    const int32 Node = W->AdoptNode(C, bCountyRadio ? INDEX_NONE : Parent, TEXT("town-remodel:") + L.Part);
    if (Dr.Node < 0) Dr.Node = Node;
    Dr.Leaves.Add(C);
   }
   if (!Pd.Use.IsEmpty()) B.Main = B.Doors.Num();
   else if (Dr.Node >= 0 && !Pd.Locked() && M->Inter)
   {
    FS47Interactable It; It.Id = FString::Printf(TEXT("remodel:%s:%s"), *P.Id, *Pd.Id); It.Object = FS47Obj(W, Dr.Node); It.Range = 2.7;
    const FString Building = P.Id; const int32 Index = B.Doors.Num();
    It.Label = [Building, Index] { const FBuilt* K = FindOn(Building); if (!K || !K->Doors.IsValidIndex(Index)) return FString(); return K->Doors[Index].bOpen ? FString(TEXT("Close door")) : Locked(*K, K->Plan.Doors[K->Doors[Index].Plan]) ? FString(TEXT("Locked")) : FString(TEXT("Open door")); };
    It.Use = [Building, Index] { UseOwnDoor(Building, Index); };
    M->Inter->Add(It);
   }
   B.Doors.Add(Dr);
  }
  for (FDoorRt& Dr : B.Doors) SyncDoor(B, Dr);

  // ---- the Plaza's two poster prints (defect 1 of the look lift): the old FS47CinemaPosters' plane and materials
  // (/Game/Signal47/Art/CinemaPosters) hang in the new cases on the contract's anchors.
  if (P.Id == TEXT("cinema"))
  {
   UStaticMesh* Plane = LoadNamed<UStaticMesh>(PathPosterPlane, LOAD_NoWarn | LOAD_Quiet);
   for (const auto& Pr : CinemaPrints)
   {
    const FAnchor* A = P.Anchors.FindByPredicate([&](const FAnchor& K) { return K.Id == Pr[0]; });
    UMaterialInterface* Mat = LoadNamed<UMaterialInterface>(PosterPath(Pr[1]), LOAD_NoWarn | LOAD_Quiet);
    if (!A || !Plane || !Mat) { UE_LOG(LogS47TownRemodel, Warning, TEXT("S47: town remodel cinema: poster %s not hung (anchor %d, plane %d, material %d)"), Pr[0], A != nullptr, Plane != nullptr, Mat != nullptr); continue; }
    // (the frame's normal (nx, ny) is three (nx, 0, -ny), Unreal (nx, -ny, 0); the plane's x is its width, y its height downward, z its face)
    const FVector N = FVector(A->NX, -A->NY, 0).GetSafeNormal(), Down(0, 0, -1);
    UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(W);
    C->SetupAttachment(ParentComp); C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(Plane); C->SetMaterial(0, Mat);
    C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCastShadow(false);
    C->RegisterComponent();
    C->SetWorldLocation(S47Three::ToUE(P.World(A->At.X + A->NX * .004, A->At.Y + A->NY * .004, A->At.Z)));
    C->SetWorldRotation(FRotationMatrix::MakeFromXY(FVector::CrossProduct(Down, N), Down).Rotator());
    // (the prints are 2:3, 1.61 m high as the old posters had them; never wider than the case)
    const double H = FMath::Min(1.61, A->H), Wd = FMath::Min(H * 2. / 3., A->W);
    C->SetWorldScale3D(FVector(Wd, H, 1));
    W->AdoptNode(C, Parent, FString(TEXT("town-remodel:poster:")) + Pr[0]);
   }
  }

  // ---- the film (look lift): _look.json film.pack names the frame pack; without it, or without the staged pack, the screen stays white
  if (const FAnchor* Sc = P.Anchors.FindByPredicate([](const FAnchor& K) { return K.Kind == TEXT("screen"); }))
  {
   const FString Pack = S47J::Str(S47J::Obj(Look(), TEXT("film")), TEXT("pack"));
   TSharedPtr<FFilm> F = MakeShared<FFilm>(); F->Tv.Pack = Pack;
   const FGlowRt* G = Pack.IsEmpty() ? nullptr : B.Glows.FindByPredicate([](const FGlowRt& K) { return K.Group == TEXT("show"); });
   if (G && G->Mid.IsValid() && F->Tv.Available())
   {
    F->Mid = G->Mid; F->At = P.World(Sc->At.X, Sc->At.Y, Sc->At.Z); F->Aspect = Sc->H > 0 ? Sc->W / Sc->H : 2.37;
    const FString HallId = S47J::Str(S47J::Obj(Look(), TEXT("film")), TEXT("room"), TEXT("hall"));
    if (const FRoom* Hall = P.Room(HallId)) F->Hall = Hall->R;
    B.Film = F;
    UE_LOG(LogS47TownRemodel, Display, TEXT("S47: town remodel %s: the film %s on the screen (%.1f x %.1f m) while the house is open"), *P.Id, *Pack, Sc->W, Sc->H);
   }
   else if (!Pack.IsEmpty()) UE_LOG(LogS47TownRemodel, Display, TEXT("S47: town remodel %s: no film (pack %s %s, show glow %d)"), *P.Id, *Pack, F->Tv.Available() ? TEXT("staged") : TEXT("not staged"), G != nullptr);
  }

  // ---- the lights (look4: _look.json's overrides and practicals first, once per plan)
  if (!B.bLookLights) { ApplyLookLights(B.Plan); B.bLookLights = true; }
  const bool bShaped = LightMode() == 1;
  const TSet<int32> Shadowed = bShaped ? ShadowPick(P) : TSet<int32>();
  int32 BoundLights = 0;
  for (int32 I = 0; I < P.Lights.Num(); ++I)
  {
   FLight& L = B.Plan.Lights[I];
   const FName Key(*FString::Printf(TEXT("S47TownLight_%s_%s"), *P.Id, *L.Id));
   ULocalLightComponent* C = nullptr;
   auto* Source = bCountyRadio ? W->CountyRadio.Get() : W->TownLevel.Get();
   if ((bShaped || bCountyRadio) && !P.bSide && Source)
   {
    const bool bDesk = L.Type == TEXT("point") && L.Fixture.Equals(TEXT("desk"), ESearchCase::IgnoreCase);
    const UClass* Expected = L.Type == TEXT("spot") || bDesk ? USpotLightComponent::StaticClass()
       : L.Type == TEXT("rect") || L.Type == TEXT("tube") ? URectLightComponent::StaticClass() : UPointLightComponent::StaticClass();
    C = Source->ClaimLight(Key, Expected, P.Room(L.Room) != nullptr, L.Lumens);
   }
   if (C)
   {
    // Feed the same live plan: room calibration, halo colour, shadow proximity and attached FX.
    // The authored component is already placed 8 cm below the plan's fixture.
    // E's live lamp and halo use their component transform. P.Root is
    // the legacy building, not a County E coordinate frame.
    if (auto* Frame = B.CountyFrame.Get())
    {
     const FVector At = Frame->GetComponentTransform().InverseTransformPosition(C->GetComponentLocation()) / 100.;
     L.At = FVector(At.X, -At.Y, At.Z + .08);
    }
    else if (!bCountyRadio)
    {
     const FVector Local = S47Three::ToThree(C->GetComponentLocation()) - P.Root;
     const FVector Fixture(Local.X, -Local.Z, Local.Y + .08);
     if (!Fixture.Equals(L.At, .00001)) L.At = Fixture;
    }
    if (C->LightColor != L.Color.ToFColor(true)) L.Color = C->GetLightColor();
    if (!Shadowed.Contains(I) && C->CastShadows) C->SetCastShadows(false);
    ++BoundLights;
   }
   else
   {
    if (bCountyRadio)
    {
     UE_LOG(LogS47TownRemodel, Error, TEXT("S47 County missing radio fixture %s, no legacy fallback"), *Key.ToString());
     continue;
    }
    if (bShaped) C = Shaped(W, P, L, Shadowed.Contains(I));
    else
    {
     if (L.Type == TEXT("spot")) { USpotLightComponent* S = NewObject<USpotLightComponent>(W); S->SetOuterConeAngle(42); S->SetInnerConeAngle(24); C = S; }
     else if (L.Type == TEXT("rect") || L.Type == TEXT("tube")) { URectLightComponent* R = NewObject<URectLightComponent>(W); R->SetSourceWidth(L.Type == TEXT("tube") ? 120.f : 60.f); R->SetSourceHeight(L.Type == TEXT("tube") ? 10.f : 30.f); R->SetBarnDoorAngle(88); C = R; }
     else C = NewObject<UPointLightComponent>(W);
     C->SetLightColor(L.Color); C->SetAttenuationRadius(float(L.Reach * 100)); C->SetCastShadows(L.bShadow);
    }
    C->ComponentTags.Add(Key); // ATMOS2: named for the night haze's beam list
    C->SetupAttachment(ParentComp); C->SetMobility(EComponentMobility::Movable); C->SetIntensityUnits(ELightUnits::Lumens);
    C->SetIntensity(0);
    C->RegisterComponent();
    // (a fixture's glowing face is the point given: the light hangs a hand under it so the fixture does not shadow its own room)
    C->SetWorldLocation(S47Three::ToUE(PlanWorld(B, L.At.X, L.At.Y, L.At.Z - .08)));
    if (!C->IsA<UPointLightComponent>() || C->IsA<USpotLightComponent>())
    {
     const FVector Aim = L.bAim ? PlanWorld(B, L.Aim.X, L.Aim.Y, L.Aim.Z) : PlanWorld(B, L.At.X, L.At.Y, L.At.Z - 1);
     C->SetWorldRotation((S47Three::ToUE(Aim) - C->GetComponentLocation()).Rotation());
    }
   }
   const bool bExtHalo = L.Room.StartsWith(TEXT("outside")) && L.Type == TEXT("point") && L.On == TEXT("night") && !L.bPractical;
   const bool bCastShadows = C->CastShadows != 0;
   B.Lights.Add({ I, C, 0, double(GetTypeHash(L.Id) % 1000) * .0137, 0, bCastShadows, bCastShadows, bExtHalo });
  }
  UE_LOG(LogS47TownRemodel, Display, TEXT("S47 Town lights: %s bound %d/%d mode=%d"), *P.Id, BoundLights, B.Lights.Num(), LightMode());
  // ---- the contract's effects (look lift): tonight the moths at the door lamps; every other kind is read and left for later
  if (CVarTownRemodelFx.GetValueOnGameThread() != 0)
   for (const FFx& X : P.Fx)
   {
    if (X.Kind != TEXT("moths")) continue;
    const int32 Li = P.Lights.IndexOfByPredicate([&](const FLight& L) { return L.Id == X.Light; });
    if (Li < 0 || !P.Lights[Li].Room.StartsWith(TEXT("outside"))) continue;
    const FLight& L = P.Lights[Li];
    const FVector Ext = S47Moths::LampExtent(false);
    UNiagaraComponent* C = S47Moths::Attach(W, ParentComp, S47Three::ToUE(PlanWorld(B, L.At.X, L.At.Y, L.At.Z)) + FVector(0, 0, Ext.Z * .45 - 25), Ext, *FString::Printf(TEXT("TownRemodelMoths_%s_%s"), *P.Id, *X.Id));
    if (!C) break; // (S47Fx::Make has said why: -S47FxOff or no system)
    const int32 Rt = B.Lights.IndexOfByPredicate([Li](const FLightRt& R) { return R.Plan == Li; });
    B.Fx.Add({ Rt, C, false });
   }
  // ---- look2: the rest of the contract's effects (NIAGARA.md 3, the project's own systems): the projector's beam, haze, steam, motes.
  // Made deactivated; DriveFx2 lights the nearest few that are wanted.
  if (CVarTownRemodelFx.GetValueOnGameThread() != 0)
   for (const FFx& X : P.Fx)
   {
    FFx2Rt R; R.Id = X.Id; R.Kind = X.Kind; R.Room = X.Room;
    const auto AnchorAt = [&](const FString& Id, FVector& Out) { const FAnchor* A = P.Anchors.FindByPredicate([&](const FAnchor& K) { return K.Id == Id; }); if (A) Out = S47Three::ToUE(PlanWorld(B, A->At.X, A->At.Y, A->At.Z)); return A != nullptr; };
    if (X.bAt) R.At = S47Three::ToUE(PlanWorld(B, X.At.X, X.At.Y, X.At.Z));
    if (X.Extent.X > 0) R.Ext = FVector(X.Extent.X, X.Extent.Y, X.Extent.Z) * 100;
    const TCHAR* Sys = nullptr;
    if (X.Kind == TEXT("projector_beam")) { if (!AnchorAt(X.From, R.At) || !AnchorAt(X.To, R.To)) continue; Sys = S47FxPass::BeamDust; }
    else if (X.Kind == TEXT("haze") || X.Kind == TEXT("steam")) { if (!X.bAt) continue; Sys = S47FxPass::Smoke; }
    else if (X.Kind == TEXT("motes"))
    {
     if (!X.bAt && !X.Light.IsEmpty())
     {
      const int32 Li = P.Lights.IndexOfByPredicate([&](const FLight& L) { return L.Id == X.Light; });
      if (Li < 0) continue;
      R.Light = B.Lights.IndexOfByPredicate([Li](const FLightRt& K) { return K.Plan == Li; });
      R.At = S47Three::ToUE(PlanWorld(B, P.Lights[Li].At.X, P.Lights[Li].At.Y, P.Lights[Li].At.Z - .9)); R.Ext = FVector(90, 90, 80);
     }
     else if (!X.bAt) continue;
    }
    else continue;
    UNiagaraComponent* C = X.Kind == TEXT("motes") ? S47Moths::Attach(W, ParentComp, R.At, R.Ext, *FString::Printf(TEXT("TownRemodelMotes_%s_%s"), *P.Id, *X.Id))
     : S47FxPass::Make(W, ParentComp, Sys, *FString::Printf(TEXT("TownRemodelFx_%s_%s"), *P.Id, *X.Id));
    if (!C) continue;
    if (X.Kind != TEXT("motes")) C->SetWorldLocation(R.At);
    if (X.Kind == TEXT("projector_beam")) C->SetWorldRotation((R.To - R.At).Rotation());
    C->Deactivate();
    // look3: the motes alone never showed in a picture. A faint shaft you can see: soft planes (a raised cosine both ways, so the plane's
    // UV direction does not matter) crossed flat and upright, overlapping by half along the beam so they sum to an even light; each as wide
    // as the beam is there (port to the screen's picture), brighter where it is narrow; the last plane stops short of the screen, so no
    // lit box hangs round the picture (look3 M1). Unlit, additive,
    // two-sided (the web's M_Web_Unlit_Add_2S); level in Color from DriveFx2, the shape's brightness in the instances' colour.
    if (X.Kind == TEXT("projector_beam") && CVarTownRemodelBeam.GetValueOnGameThread() > 0)
    {
     const FAnchor* A0 = P.Anchors.FindByPredicate([&](const FAnchor& K) { return K.Id == X.From; });
     const FAnchor* A1 = P.Anchors.FindByPredicate([&](const FAnchor& K) { return K.Id == X.To; });
     UStaticMesh* PlaneMesh = LoadNamed<UStaticMesh>(PathPlane);
     UMaterialInterface* AddBase = LoadNamed<UMaterialInterface>(PathAdd);
     if (A0 && A1 && PlaneMesh && AddBase)
     {
      constexpr int32 TexN = 64;
      TArray<FColor> Px; Px.SetNumUninitialized(TexN * TexN);
      for (int32 Y = 0; Y < TexN; ++Y) for (int32 X2 = 0; X2 < TexN; ++X2)
      {
       const double U = (X2 + .5) / TexN, V = (Y + .5) / TexN;
       const double Val = (.5 - .5 * FMath::Cos(2 * PI * U)) * (.5 - .5 * FMath::Cos(2 * PI * V));
       const uint8 G = uint8(FMath::RoundToInt(255 * FMath::Pow(Val, 1 / 2.2)));      // sRGB: decodes to the raised cosine
       Px[Y * TexN + X2] = FColor(G, G, G, 255);
      }
      R.ShaftTex.Reset(S47Image::FromPixels(Px, TexN, TexN));
      UMaterialInstanceDynamic* D = UMaterialInstanceDynamic::Create(AddBase, W);
      D->SetVectorParameterValue(TEXT("Color"), FLinearColor::Black);
      D->SetVectorParameterValue(TEXT("MapU"), FLinearColor(1, 0, 0, 0)); D->SetVectorParameterValue(TEXT("MapV"), FLinearColor(0, 1, 0, 0));
      D->SetScalarParameterValue(TEXT("UseMap"), 1.f); D->SetTextureParameterValue(TEXT("Map"), R.ShaftTex.Get());
      D->SetScalarParameterValue(TEXT("UseInstanceColor"), 1.f);
      UInstancedStaticMeshComponent* I = NewObject<UInstancedStaticMeshComponent>(W, *FString::Printf(TEXT("TownRemodelBeamShaft_%s_%s"), *P.Id, *X.Id));
      I->SetStaticMesh(PlaneMesh); I->SetMobility(EComponentMobility::Movable); I->SetCollisionEnabled(ECollisionEnabled::NoCollision);
      I->SetCastShadow(false); I->SetMaterial(0, D); I->NumCustomDataFloats = 3;
      I->SetupAttachment(ParentComp); I->RegisterComponent();
      const FVector Dir = (R.To - R.At).GetSafeNormal(); const double Len = FVector::Dist(R.At, R.To);
      const FQuat Q(Dir.Rotation());
      constexpr int32 N = 8;
      const double W0 = FMath::Max(A0->W, A0->H) * 100, Wide = A1->W * 100, High = A1->H * 100;
      for (int32 Flat = 0; Flat < 2; ++Flat)
       for (int32 K = 1; K < N; ++K)       // (none centred on the port, half of it would hang back in the booth; none on the screen)
       {
        const double T = double(K) / N, Wd = FMath::Lerp(W0, Flat ? Wide : High, T), Mid = FMath::Lerp(W0, Flat ? Wide : High, .5);
        const FQuat Qi = Q * FQuat(FVector::XAxisVector, Flat ? 0. : PI / 2);
        const int32 Ix = I->AddInstance(FTransform(Qi, R.At + Dir * Len * T, FVector(2 * Len / N / 100, Wd / 100, 1)), true);
        const float Br = float(FMath::Min(2.5, FMath::Pow(Mid / Wd, .8)));
        I->SetCustomDataValue(Ix, 0, Br * .9f); I->SetCustomDataValue(Ix, 1, Br * .95f); I->SetCustomDataValue(Ix, 2, Br);
       }
      I->SetVisibility(false);
      R.Shaft = I; R.ShaftMid = D;
     }
    }
    R.C = C; B.Fx2.Add(R);
   }
  // ---- look2: the night's ground haze (LUMEN.md 11, outside): one local fog volume round the footing, low and thin; the star sky is
  // above it. Driven by the dark and the player's distance (DriveFx2); s47.TownRemodelHaze 0: none.
  if (CVarTownRemodelHaze.GetValueOnGameThread() > 0)
  {
   ULocalFogVolumeComponent* F = NewObject<ULocalFogVolumeComponent>(W, *FString::Printf(TEXT("TownRemodelHaze_%s"), *P.Id));
   F->SetupAttachment(ParentComp); F->RegisterComponent();
   const double CX = (P.Foot.X0 + P.Foot.X1) / 2, CY = (P.Foot.Y0 + P.Foot.Y1) / 2, R = .5 * FMath::Sqrt(FMath::Square(P.Foot.X1 - P.Foot.X0) + FMath::Square(P.Foot.Y1 - P.Foot.Y0)) + 9;
   const FVector HazeAt = bCountyRadio ? PlanWorld(B, CX, CY, .3) : FVector(P.Root.X + CX, GroundAt(W, P, CX, CY) + .3, P.Root.Z - CY);
   F->SetWorldLocation(S47Three::ToUE(HazeAt));
   F->SetWorldScale3D(FVector(R / 5, R / 5, .7));
   F->SetFogPhaseG(.6f); F->SetHeightFogFalloff(400.f); F->SetFogAlbedo(FLinearColor(.62f, .64f, .72f));
   F->SetRadialFogExtinction(0.f); F->SetHeightFogExtinction(0.f); F->SetVisibility(false);
   B.Haze = F;
  }
  // ---- look2: interior exposure (LUMEN.md 3, exposure only: no grade, grain or vignette): _look.json exposure.<building>.<room or *>
  // in EV over the game's own bias, a box per room (or the footprint inset 0.3 m) with a 0.7 m blend. s47.TownRemodelExposure 0: none.
  // LOOK-VOLUMES-20261123: never drawn until now (the box had no body); with M_StationLook here, the EV is a trim after the tone pass
  // with the sky kept instead of the bias (no exposure trim: still no grade, grain or vignette), drawn while its place's switch is on
  // (s47.look.PPCinema, PPFeed, PPSheriff; Update gives the box its body). Without the material the box keeps the bias and stays dead.
  B.Exposure.Reset();
  if (CVarTownRemodelExposure.GetValueOnGameThread() != 0)
   if (const TSharedPtr<FJsonObject> Ex = S47J::Obj(S47J::Obj(Look(), TEXT("exposure")), *P.Id))
   {
    const FPostProcessSettings* G = W->GetGraphicsPostProcess();
    const float Global = G && G->bOverride_AutoExposureBias ? G->AutoExposureBias : 0.f;
    for (const auto& Pair : Ex->Values)
    {
     const double Ev = Pair.Value->AsNumber();
     const FString Key(Pair.Key);
     const FRoom* Rm = Key == TEXT("*") ? nullptr : P.Room(Key);
     if (Key != TEXT("*") && !Rm) continue;
     const FBox4 Bx = Rm ? Rm->R : P.Foot.Grown(-.3);
     const double Z0 = Rm ? Rm->Floor - .2 : -1, Z1 = Rm ? Rm->Ceiling + .2 : P.Height;
     UBoxComponent* Box = NewObject<UBoxComponent>(W, *FString::Printf(TEXT("TownRemodelExposureBox_%s_%s"), *P.Id, *Key));
     Box->SetupAttachment(ParentComp); Box->SetMobility(EComponentMobility::Movable); Box->SetCollisionEnabled(ECollisionEnabled::NoCollision); Box->SetGenerateOverlapEvents(false);
     Box->SetBoxExtent(FVector((Bx.X1 - Bx.X0) * 50, (Bx.Y1 - Bx.Y0) * 50, (Z1 - Z0) * 50)); Box->RegisterComponent();
     Box->SetWorldLocation(S47Three::ToUE(PlanWorld(B, (Bx.X0 + Bx.X1) / 2, (Bx.Y0 + Bx.Y1) / 2, (Z0 + Z1) / 2)));
     if (const UStaticMeshComponent* Frame = B.CountyFrame.Get()) Box->SetWorldRotation(Frame->GetComponentQuat());
     UPostProcessComponent* Pp = NewObject<UPostProcessComponent>(W, *FString::Printf(TEXT("TownRemodelExposure_%s_%s"), *P.Id, *Key));
     Pp->SetupAttachment(Box); Pp->bUnbound = false; Pp->bEnabled = true; Pp->Priority = Rm ? 11.f : 10.f; Pp->BlendRadius = 70.f; Pp->BlendWeight = 1.f;
     Pp->Settings.bOverride_AutoExposureBias = true; Pp->Settings.AutoExposureBias = Global + float(Ev);
     FExposureRt& X = B.Exposure.AddDefaulted_GetRef();
     X.Room = Key; X.Ev = Ev; X.Box = Box; X.Pp = Pp;
     const FTrim T = TrimOf(Ev);
     if (UMaterialInterface* Mat = PPSwitch(P.Id) ? TrimMaterial() : nullptr)
     {
      UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(Mat, W);
      Mid->SetVectorParameterValue(TEXT("Gain"), FLinearColor(float(T.Gain), float(T.Gain), float(T.Gain)));
      Mid->SetVectorParameterValue(TEXT("Gamma"), FLinearColor(float(T.Gamma), float(T.Gamma), float(T.Gamma)));
      Mid->SetScalarParameterValue(TEXT("SkyKeep"), float(TrimSkyKeep));
      Pp->Settings.bOverride_AutoExposureBias = false;
      Pp->Settings.WeightedBlendables.Array.Add(FWeightedBlendable(1.f, Mid));
      X.Mid = Mid;
     }
     Pp->RegisterComponent();
     UE_LOG(LogS47TownRemodel, Display, TEXT("S47: town remodel %s: exposure %+.2f EV in %s (over the game's %.2f)%s"), *P.Id, Ev, *Key, Global,
      X.Mid.IsValid() ? *FString::Printf(TEXT("; drawn as a trim after the tone pass (gain %.3f, gamma %.3f, SkyKeep %.0f) while %s is 1"), T.Gain, T.Gamma, TrimSkyKeep, LookVolumeCvar(P.Id))
       : PPSwitch(P.Id) ? TEXT("; M_StationLook with SkyKeep is not here: never drawn, as before") : TEXT("; no switch for this building: never drawn, as before"));
    }
   }
  const int32 Strips = !bCountyRadio && CVarTownRemodelGround.GetValueOnGameThread() ? GroundStrips(W, P, ParentComp) : 0;
  if (Strips) UE_LOG(LogS47TownRemodel, Display, TEXT("S47: town remodel %s: %d ground decals at the footing (soil band, corners, doors)"), *P.Id, Strips);
  UE_LOG(LogS47TownRemodel, Display, TEXT("S47: town remodel %s ON (contract %s): %d parts, %d rooms, %d walls, %d furniture, %d doors, %d floors, %d lights, %d glows; %d old walk boxes taken out"),
   *P.Id, *P.Revision, P.Parts.Num(), P.Rooms.Num(), P.Walls.Num(), P.Furniture.Num(), P.Doors.Num(), B.Floors.Num(), B.Lights.Num(), B.Glows.Num(), Gone);
  return true;
 }

 // How lit one switch group is now: business hours, the dark, the town's power and whether anyone is in.
 // Whether Earl's show is on the air now: the town's day when it runs (S47TownDay::Present: his own plan, midnight to four), else
 // the Night Line's hours, exactly as FS47TripoNpcs seats him.
 bool OnAirNow()
 {
  const US47Main* M = Main.Get();
  bool bOn = M && M->Story && S47Timeline::EarlOnDuty(M->Story->Clock());
  if (bool bDay = false; S47TownDay::Present(TEXT("earl"), bDay)) bOn = bDay;
  return bOn;
 }
 double LevelOf(const FBuilt& B, const FString& On, bool bInside, double Hour, double Dark)
 {
  const FPlan& P = B.Plan;
  const bool bOpen = B.bOpenNow;
  double K = On == TEXT("always") ? 1 : On == TEXT("open") ? (bOpen ? 1 : 0) : On == TEXT("night") ? Dark : On == TEXT("sign") ? (bOpen || B.bShowForced || !P.bSignToClosing ? Dark : 0) : On == TEXT("show") ? (bOpen || B.bShowForced ? (bInside ? .25 : 1) : 0) : On == TEXT("onair") ? (OnAirNow() ? 1 : 0) : 0;
  // The room's lamp switch in S47CalicheAccess: the town's power (a blackout, a flicker) and, inside, whether anyone is in (NPC-DAY).
  // (look lift: a house's business-hours lights burn while it is open, whoever is in; the town's power still holds them. Before, the
  // substation's whole interior went dark at noon whenever the deputy was out on the road.)
  if (bInside) K *= On == TEXT("open") && LightMode() == 1 ? S47CalicheAccess::TownLampLevel() : S47CalicheAccess::LampLevel(P.D->Access);
  else if (On != TEXT("always")) K *= FMath::Clamp(S47CalicheAccess::TownLampLevel(), 0., 1.5);
  return K;
 }
 // Soft optical halo on lit exterior porch/wall/door/dock point lamp heads at night (dark in daytime, power loss, blackout or lamp wave).
 void SyncExtHalo(FLightRt& Rt, const FLight& Pl, double LevelK, double DarkK)
 {
  if (!Rt.bExtHalo) return;
  ULocalLightComponent* LightComp = Rt.Light.Get();
  if (!LightComp) return;
  const float GlowLevel = DarkK > 0.01 ? float(FMath::Clamp(LevelK, 0., 1.5)) : 0.f;
  const bool bShow = GlowLevel > 0.002f;
  if (bShow && !Rt.Halo.IsValid())
  {
   static TWeakObjectPtr<UMaterialInterface> GlowBase;
   static bool bGlowTried = false;
   if (!GlowBase.IsValid() && !bGlowTried)
   {
    bGlowTried = true;
    GlowBase = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Web/Base/M_WebGlow.M_WebGlow"));
   }
   if (UMaterialInterface* BaseMat = GlowBase.Get())
   {
    UMaterialBillboardComponent* Hb = NewObject<UMaterialBillboardComponent>(LightComp->GetOwner());
    Hb->SetupAttachment(LightComp);
    Hb->SetMobility(EComponentMobility::Movable);
    Hb->SetRelativeLocation(FVector(0.f, 0.f, 5.f)); // 5 cm above light component = 3 cm below L.At (on the bulb/lens face)
    UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(BaseMat, LightComp->GetOwner());
    Mid->SetVectorParameterValue(TEXT("Color"), FLinearColor::Black);
    Mid->SetScalarParameterValue(TEXT("Brightness"), 1.f);
    Hb->AddElement(Mid, nullptr, false, 16.f, 16.f, nullptr);
    Hb->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Hb->SetCastShadow(false);
    Hb->bVisibleInRayTracing = false;
    Hb->bVisibleInReflectionCaptures = false;
    Hb->bVisibleInRealTimeSkyCaptures = false;
    Hb->SetVisibility(false);
    Hb->RegisterComponent();
    Rt.Halo = Hb;
    Rt.HaloMid = Mid;
   }
  }
  if (UMaterialInstanceDynamic* Mid = Rt.HaloMid.Get(); Mid && bShow)
  {
   const FLinearColor Want(Pl.Color.R * (0.20f * GlowLevel), Pl.Color.G * (0.20f * GlowLevel), Pl.Color.B * (0.20f * GlowLevel), 1.f);
   if (!Mid->K2_GetVectorParameterValue(TEXT("Color")).Equals(Want, 0.0005f)) Mid->SetVectorParameterValue(TEXT("Color"), Want);
  }
  if (UMaterialBillboardComponent* Hb = Rt.Halo.Get(); Hb && Hb->GetVisibleFlag() != bShow) Hb->SetVisibility(bShow);
 }
 // look4: a practical's level: onair while Earl is on the air, closed while the house is shut and it is dark, night in the dark,
 // always; the town's power holds it (a blackout, a flicker), not whether anyone is in (a lamp left burning).
 double PracticalLevel(const FBuilt& B, const FString& On, double Dark)
 {
  const double K = On == TEXT("onair") ? (OnAirNow() ? 1 : 0) : On == TEXT("closed") ? (B.bOpenNow ? 0 : Dark) : On == TEXT("night") ? Dark : On == TEXT("always") ? 1 : 0;
  return K * S47CalicheAccess::TownLampLevel();
 }
 void ApplyLights(US47Main* M, FBuilt& B)
 {
  const double Hour = M->Story ? FMath::Fmod(M->Story->Clock() / 3600., 24.) : 12;
  const double Dark = M->Web ? M->Web->ExteriorDaylightMask(M->Web->FloodSet(TEXT("town")), 1) : 1;
  TMap<FString, double> RoomK;
  const bool bShaped = LightMode() == 1;
  // Mode 1: the lumens on in each room (weighted by how lit), against all the room has, give the room's factor (LUMEN.md 2).
  TMap<FString, double> On, All;
  TArray<double> Ks; Ks.SetNum(B.Lights.Num());
  for (int32 I = 0; I < B.Lights.Num(); ++I)
  {
   const FLight& Pl = B.Plan.Lights[B.Lights[I].Plan];
   if (Pl.bPractical) { Ks[I] = PracticalLevel(B, Pl.On, Dark); continue; } // (look4: not in its room's sums)
   Ks[I] = B.bArchiveReading && Pl.Room == TEXT("archive") ? 1. : LevelOf(B, Pl.On, !Pl.Room.StartsWith(TEXT("outside")), Hour, Dark);
   On.FindOrAdd(Pl.Room) += Pl.Lumens * Ks[I]; All.FindOrAdd(Pl.Room) += Pl.Lumens;
  }
  TMap<FString, double> Factor;
  if (bShaped)
   for (const auto& Pair : On)
   {
    const FRoom* R = B.Plan.Room(Pair.Key);
    if (!R) { Factor.Add(Pair.Key, LookNum(TEXT("exterior_share"), .12)); continue; }
    // The room is calibrated once, with every lamp of it on: then it reaches its level, and a lamp left on alone at night gives its
    // own share of that (its corner lit, the rest dark), as a real room does. A contract's night_lux overrides that for a room whose
    // night lamp should light it to a level of its own.
    const bool bNight = Pair.Value < .5 * All.FindRef(Pair.Key);
    // (look2: a night lux may also come from _look.json night_lux.<building>.<room>: the feed's store and bay bulbs that should light)
    const double LookNight = S47J::Num(S47J::Obj(S47J::Obj(Look(), TEXT("night_lux")), *B.Plan.Id), *R->Id, -1);
    const double NightLux = R->NightLux >= 0 ? R->NightLux : LookNight;
    const double Lux = B.bArchiveReading && R->Id == TEXT("archive") ? 3.5 : bNight && NightLux >= 0 ? NightLux : R->Lux >= 0 ? R->Lux : LookLux(B.Plan.Id, *R);
    const double Area = FMath::Max(1., (R->R.X1 - R->R.X0) * (R->R.Y1 - R->R.Y0));
    const double Over = bNight && NightLux >= 0 ? Pair.Value : All.FindRef(Pair.Key);
    const double F = Pair.Value > 1 && Over > 1 ? FMath::Clamp(Lux * Area / (.5 * Over), .01, 1.) : 0;
    Factor.Add(Pair.Key, F);
    // (one line per room on initial log, zero crossing, night state flip, or meaningful factor step >= 0.05)
    double& Was = B.LastFactor.FindOrAdd(Pair.Key, -1);
    bool& WasNight = B.LastNight.FindOrAdd(Pair.Key, bNight);
    if (Was < 0 || (Was <= 0) != (F <= 0) || WasNight != bNight || FMath::Abs(Was - F) >= 0.05)
    {
     Was = F;
     WasNight = bNight;
     UE_LOG(LogS47TownRemodel, Display, TEXT("S47: town remodel %s room %s: %.1f m2, %.0f lm on of %.0f, lux %.2f%s, factor %.3f"), *B.Plan.Id, *Pair.Key, Area, Pair.Value, All.FindRef(Pair.Key), Lux, bNight ? TEXT(" (night)") : TEXT(""), F);
    }
   }
  for (int32 I = 0; I < B.Lights.Num(); ++I)
  {
   FLightRt& L = B.Lights[I];
   const FLight& Pl = B.Plan.Lights[L.Plan];
   const double K = Ks[I];
   if (!Pl.bPractical) // (look4: a lamp left burning does not light the room's ceiling fixtures)
   {
    RoomK.FindOrAdd(Pl.Room) = FMath::Max(RoomK.FindRef(Pl.Room), K);
    B.RoomLevel.FindOrAdd(Pl.Room) = RoomK[Pl.Room];
   }
   // (outside, a spot on a sign stands half a metre from it: its share is the exterior_spot_share, else the goosenecks burn white
   // discs into the lettering)
   const double Room = Pl.bPractical ? LookNum(TEXT("practical_share"), .12) : bShaped && Pl.Room.StartsWith(TEXT("outside")) && Pl.Type == TEXT("spot") ? LookNum(TEXT("exterior_spot_share"), .05) : Factor.FindRef(Pl.Room);
   const double Share = bShaped ? Room * CVarTownRemodelLight.GetValueOnGameThread() / .1 : Pl.Type == TEXT("rect") || Pl.Type == TEXT("tube") ? CVarTownRemodelLightRect.GetValueOnGameThread() : CVarTownRemodelLight.GetValueOnGameThread();
   L.Base = Pl.Lumens * K * Share; L.K = K;
   if (ULocalLightComponent* C = L.Light.Get()) { C->SetIntensity(float(L.Base)); C->SetVisibility(K > .001); }
   SyncExtHalo(L, Pl, K, Dark);
   // (look6: -S47TownRemodelLightLog writes every lit light at each change, to find what burns when)
   if (K > .001 && FParse::Param(FCommandLine::Get(), TEXT("S47TownRemodelLightLog")))
    UE_LOG(LogS47TownRemodel, Display, TEXT("S47: town remodel %s light %s (%s, %s%s) K %.3f base %.1f hour %.2f dark %.3f"), *B.Plan.Id, *Pl.Id, *Pl.Room, *Pl.On, Pl.bPractical ? TEXT(", practical") : TEXT(""), K, L.Base, Hour, Dark);
  }
  for (const FGlowRt& G : B.Glows)
   if (UMaterialInstanceDynamic* Mid = G.Mid.Get())
   {
    const double K = G.Group.StartsWith(TEXT("room:")) ? RoomK.FindRef(G.Group.Mid(5), 1.) : LevelOf(B, G.Group, false, Hour, Dark);
    const_cast<FGlowRt&>(G).Now = G.Base * float(K) * CVarTownRemodelGlow.GetValueOnGameThread();
    if (!G.bNeon) Mid->SetVectorParameterValue(TEXT("EmissiveFactor"), G.Now); // (NEON-20261119: a neon glow is set by DriveNeon, each frame)
       }
     }

 // The flicker curves (LUMEN.md 6): deterministic from the light's phase and the game's own running time (a paused game, a still light).
 double FlickerAt(const FString& Name, double T)
 {
  const auto Hash = [](double X) { return FMath::Frac(FMath::Sin(X * 12.9898) * 43758.5453); };
  if (Name == TEXT("tube")) return AS47Props::TubeAt(T);
  if (Name == TEXT("dying"))
  {
   // holds at 0.55, surges to full for a tenth of a second, then cuts out for 0.3 to 2 s; a new cycle every seven seconds
   const double Cycle = FMath::FloorToDouble(T / 7), Pc = T - Cycle * 7, Cut = .3 + 1.7 * Hash(Cycle);
   return Pc < .1 ? 1. : Pc < .1 + Cut ? 0. : .55;
  }
  if (Name == TEXT("neon"))
  {
   const double Cycle = FMath::FloorToDouble(T / 45), Pc = T - Cycle * 45;
   if (Pc > 20 + 20 * Hash(Cycle) && Pc < 20.25 + 20 * Hash(Cycle)) return .3;
   return 1 - .06 * Hash(FMath::FloorToDouble(T * 40));
  }
  return 1;
 }
 double FlickerClock = 0;
 // The film: picture and sound only while the house is open (the show glow lit); the sound from behind the screen, through the hall
 // doors duller when the player is not in the hall.
 void DriveFilm(US47Main* M)
 {
  const double Dt = M->bPausedByMenu ? 0 : FApp::GetDeltaTime();
  for (auto& Pair : Built)
  {
   FBuilt& B = Pair.Value;
   if (!B.bOn || !B.Film) continue;
   FFilm& F = *B.Film;
   UMaterialInstanceDynamic* Mid = F.Mid.Get();
   const FGlowRt* G = B.Glows.FindByPredicate([&](const FGlowRt& K) { return K.Mid == F.Mid; });
   const bool bShow = Mid && G && G->Now.GetMax() > .001f && !B.bShowForced; // (SCEN-SHADOWMAN-20261121: run by itself, the screen is a blank white frame: no film)
   if (bShow != F.bShowing)
   {
    F.bShowing = bShow;
    if (Mid) Mid->SetScalarParameterValue(TEXT("TextureAmount"), bShow && F.Tex ? 1.f : 0.f);
    if (!bShow) F.Tv.Silence();
   }
   if (!bShow) continue;
   FVector Me = M->Player
    ? (M->Player->bCameraHeld ? S47Three::ToThree(M->Player->EyeUE()) : FVector(M->Player->Pos.X, M->Player->FloorY, M->Player->Pos.Z))
    : FVector::ZeroVector;
   if (UWorld* W = M->Web ? M->Web->GetWorld() : nullptr)
   {
    if (APlayerController* PC = W->GetFirstPlayerController())
    {
     if (PC->GetViewTarget() && PC->GetViewTarget() != M->Player.Get())
     {
      FVector EyeUE; FRotator ViewRot;
      PC->GetPlayerViewPoint(EyeUE, ViewRot);
      Me = S47Three::ToThree(EyeUE);
     }
    }
   }
   const FVector MeB = ToLocalB(B, Me);
   const bool bIn = M->Player && F.Hall.In(MeB.X, MeB.Y);
   const double Level = FVector::Dist(Me, F.At) < 30 ? S47J::Num(S47J::Obj(Look(), TEXT("film")), TEXT("level"), .5) : 0;
   F.Tv.Update(Dt, M->Audio.Get(), F.At, Level, !bIn);
   // Gate CPU frame decode and GPU texture upload to Caliche within 65 m once the initial texture exists (TOWN-MEASURE L32).
   const FString Area = M->Web ? M->Web->Area() : FString();
   const bool bNear = !M->Player || ((Area == TEXT("road") || Area == TEXT("diner")) && FVector::DistSquared(Me, F.At) <= 65.0 * 65.0);
   if (!bNear && F.Tex) continue;
   const int32 Index = F.Tv.FrameIndex();
   if (Index == F.Painted) continue;
   constexpr int32 TW = 1136, TH = 480; // (look2: the 640x480 pack at about one to one, pillarboxed in the 2.37 screen)
   TArray<FColor> Px;
   if (!F.Tv.Frame(Px, TW, TH, F.Aspect) || Px.Num() != TW * TH) continue;
   F.Painted = Index;
   if (!F.Tex)
   {
    F.Tex.Reset(S47Image::FromPixels(Px, TW, TH));
    if (F.Tex) { Mid->SetTextureParameterValue(TEXT("FaceTex"), F.Tex.Get()); Mid->SetScalarParameterValue(TEXT("TextureAmount"), 1.f); }
    continue;
   }
   FUpdateTextureRegion2D* Region = new FUpdateTextureRegion2D(0, 0, 0, 0, TW, TH);
   uint8* Data = static_cast<uint8*>(FMemory::Malloc(Px.Num() * sizeof(FColor)));
   FMemory::Memcpy(Data, Px.GetData(), Px.Num() * sizeof(FColor));
   F.Tex->UpdateTextureRegions(0, 1, Region, TW * sizeof(FColor), sizeof(FColor), Data, [](uint8* Src, const FUpdateTextureRegion2D* R) { FMemory::Free(Src); delete R; });
  }
 }
 // The moths of every standing building: the eight nearest lit lamps within 60 m of the player swarm (NIAGARA.md budget), by the
 // canopy's rule (none by day, in rain, in a strong wind; half on low effects).
 void DriveFx(US47Main* M)
 {
  const FVector Eye = M->Player ? FVector(M->Player->Pos.X, M->Player->FloorY, M->Player->Pos.Z) : FVector::ZeroVector;
  TArray<TPair<double, FFxRt*>> Near;
  for (auto& Pair : Built)
  {
   FBuilt& B = Pair.Value;
   if (!B.bOn) continue;
   for (FFxRt& X : B.Fx)
   {
    const FLightRt* L = B.Lights.IsValidIndex(X.Light) ? &B.Lights[X.Light] : nullptr;
    const UNiagaraComponent* C = X.C.Get();
    if (!L || !C) continue;
    const double D = FVector::Dist(S47Three::ToThree(C->GetComponentLocation()), Eye);
    if (L->K > .02 && D < 60) Near.Emplace(D, &X);
   }
  }
  Near.Sort([](const TPair<double, FFxRt*>& A, const TPair<double, FFxRt*>& B) { return A.Key < B.Key; });
  TSet<FFxRt*> Want; for (int32 I = 0; I < Near.Num() && I < 8; ++I) Want.Add(Near[I].Value);
  const S47Weather::FLive& Live = S47Weather::Live();
  const bool bLow = M->Flow && M->Flow->Graphics.Effects == 0;
  for (auto& Pair : Built)
   for (FFxRt& X : Pair.Value.Fx)
   {
    UNiagaraComponent* C = X.C.Get();
    if (!C) continue;
    FS47StationInsects::FIn In;
    In.Lit = Pair.Value.Lights.IsValidIndex(X.Light) ? Pair.Value.Lights[X.Light].K : 0; In.bLow = bLow;
    if (Live.bOn) { In.Wind = Live.Wind; In.Rain = Live.Rain; In.Dust = Live.Dust; }
    const bool bNow = Want.Contains(&X) && FS47StationInsects::InsectRate(In) > 0;
    if (bNow != X.bOn) { X.bOn = bNow; if (bNow) C->Activate(true); else C->Deactivate(); }
    if (bNow) S47Moths::Drive(C, In, S47Moths::LampShare(false));
   }
 }
 // look2 (LUMEN.md 7): how far the hooks hold a group down now: its own level and the room's, a spell of a curve, a blackout (all but
 // "always"), the street's lamp wave passing the building (S47Town::LampWave, the event script's light beat "town").
 double GroupMul(const FBuilt& B, const FString& On, const FString& Room, double Now, double Phase)
 {
  if ((Now < B.BlackoutUntil || B.bWaveDark) && On != TEXT("always")) return 0;
  double K = 1;
  for (const FString& Key : { On, Room.IsEmpty() ? FString() : TEXT("room:") + Room, FString(TEXT("*")) })
   if (const FGroupOv* O = Key.IsEmpty() ? nullptr : B.Ov.Find(Key))
   {
    K *= O->Level;
    if (!O->Curve.IsEmpty() && Now < O->CurveUntil) K *= FlickerAt(O->Curve, Now + Phase);
   }
  return K;
 }
 void Flicker(US47Main* M)
 {
  const double Dt = M->bPausedByMenu ? 0 : FApp::GetDeltaTime();
  FlickerClock += Dt;
  const bool bCurves = LightMode() == 1;
  // (the street's lamp wave: the lamp nearest each front goes at WaveStart + k * WAVE_STEP and is out WAVE_HOLD seconds)
  const FS47Town* Town = M->TownLayer ? M->TownLayer->Town.Get() : nullptr;
  for (auto& Pair : Built)
  {
   FBuilt& B = Pair.Value;
   if (!B.bOn) continue;
   bool bWave = false;
   if (Town)
   {
    if (B.WaveLamp < 0)
    {
     const TArray<FVector> Order = Town->WaveOrder();
     const FVector Mid = PlanWorld(B, (B.Plan.Foot.X0 + B.Plan.Foot.X1) / 2, (B.Plan.Foot.Y0 + B.Plan.Foot.Y1) / 2, 0);
     double Best = 1e9;
     for (int32 I = 0; I < Order.Num(); ++I) { const double D = FMath::Abs(Order[I].Z - Mid.Z); if (D < Best) { Best = D; B.WaveLamp = I; } }
    }
    const double W = M->T - Town->WaveStart() - B.WaveLamp * FS47Town::WAVE_STEP - .4;
    bWave = B.WaveLamp >= 0 && W >= 0 && W < FS47Town::WAVE_HOLD - .8;
   }
   if (bWave != B.bWaveDark) UE_LOG(LogS47TownRemodel, Display, TEXT("S47: town remodel %s: the lamp wave %s"), *B.Plan.Id, bWave ? TEXT("puts it out") : TEXT("passes; lit again"));
   B.bWaveDark = bWave;
   // the fades
   for (auto It = B.Ov.CreateIterator(); It; ++It)
   {
    FGroupOv& O = It.Value();
    O.Level = O.Rate > 0 ? FMath::FInterpConstantTo(O.Level, O.Target, Dt, O.Rate) : O.Target;
    if (O.Level == 1 && O.Target == 1 && (O.Curve.IsEmpty() || FlickerClock >= O.CurveUntil)) It.RemoveCurrent();
   }
   const bool bHooks = !B.Ov.IsEmpty() || FlickerClock < B.BlackoutUntil || B.bWaveDark;
   const bool bAll = bHooks || B.bOvWas; // (one pass more when they end: every light back to its own)
   B.bOvWas = bHooks;
   const double Dark = M->Web ? M->Web->ExteriorDaylightMask(M->Web->FloodSet(TEXT("town")), 1) : 1.;
   for (FLightRt& L : B.Lights)
   {
    const FLight& Pl = B.Plan.Lights[L.Plan];
    const bool bCurve = bCurves && !Pl.Flicker.IsEmpty() && Pl.Flicker != TEXT("hum") && L.Base > 0;
    if (!bCurve && !bAll) continue;
    const double K = (bCurve ? FlickerAt(Pl.Flicker, FlickerClock + L.Phase) : 1.) * GroupMul(B, Pl.On, Pl.Room, FlickerClock, L.Phase);
    if (ULocalLightComponent* C = L.Light.Get()) C->SetIntensity(float(L.Base * K));
    SyncExtHalo(L, Pl, L.K * K, Dark);
    if (bCurve && !Pl.GlowSlot.IsEmpty()) for (const FGlowRt& G : B.Glows) if (G.Slot == Pl.GlowSlot && !G.bNeon) if (UMaterialInstanceDynamic* Mid = G.Mid.Get()) Mid->SetVectorParameterValue(TEXT("EmissiveFactor"), G.Now * float(K));
   }
   if (bAll)
    for (const FGlowRt& G : B.Glows)
     if (UMaterialInstanceDynamic* Mid = G.Mid.Get(); Mid && !G.bNeon)
     {
      const bool bRoom = G.Group.StartsWith(TEXT("room:"));
      Mid->SetVectorParameterValue(TEXT("EmissiveFactor"), G.Now * float(GroupMul(B, bRoom ? FString() : G.Group, bRoom ? G.Group.Mid(5) : FString(), FlickerClock, 0)));
     }
  }
 }
 // NEON-20261119: every neon glow each frame: the owner's level (the hours, the town's power, ApplyLights' G.Now) times the hooks
 // (GroupMul: a group's level, a flicker spell, a blackout, the lamp wave) times the tube's own shimmer and stutter; the colour
 // through S47Neon::Tone. Off (s47.neon 0): G.Now times the hooks, as Flicker gave it, and the imported core.
 void DriveNeon(US47Main* M)
 {
  const bool bOn = S47Neon::On();
  const double Dark = M->Web ? M->Web->ExteriorDaylightMask(M->Web->FloodSet(TEXT("town")), 1) : 1;
  for (auto& Pair : Built)
  {
   FBuilt& B = Pair.Value;
   if (!B.bOn) continue;
   for (FGlowRt& G : B.Glows)
   {
    if (!G.bNeon) continue;
    UMaterialInstanceDynamic* Mid = G.Mid.Get();
    if (!Mid) continue;
    const double Hook = GroupMul(B, G.Group, FString(), FlickerClock, 0);
    const double Tube = S47Neon::TubeAt(G.Tube, FlickerClock, G.Seed);
    Mid->SetVectorParameterValue(TEXT("EmissiveFactor"), (bOn ? S47Neon::Tone(G.Now) : G.Now) * float(Hook * Tube));
    if (G.Core >= 0) { const float C = S47Neon::Core(G.Core); if (C != G.CoreSet) { G.CoreSet = C; Mid->SetScalarParameterValue(TEXT("Core"), C); } }
   }
   for (FNeonRt& N : B.Neon)
   {
    double Sum = 0;
    for (const int32 I : N.Glows)
    {
     const FGlowRt& G = B.Glows[I];
     const float Pb = FMath::Max3(G.Base.R, G.Base.G, G.Base.B), Pn = FMath::Max3(G.Now.R, G.Now.G, G.Now.B);
     Sum += (Pb > 1e-4f ? Pn / Pb : 0) * GroupMul(B, G.Group, FString(), FlickerClock, 0) * S47Neon::TubeAt(G.Tube, FlickerClock, G.Seed);
    }
    N.Sign.Drive(N.Glows.IsEmpty() ? 0 : Sum / N.Glows.Num(), Dark);
    // (the sign's part at its full detail while the neon is on: its LOD2 has no tube sections at all, so from across the street the
    // letters were bare cream enamel; the blade is 913 triangles, the marquee 13k; s47.neon 0 gives the imported LODs back)
    if (UStaticMeshComponent* Pc = N.Part.Get(); Pc && Pc->ForcedLodModel != (bOn ? 1 : 0)) Pc->SetForcedLodModel(bOn ? 1 : 0);
   }
  }
 }
 // look2: the beam, haze, steam and motes (NIAGARA.md budget: the six nearest wanted within 45 m), and the ground haze by night.
 void DriveFx2(US47Main* M)
 {
  const FVector Eye = M->Player ? S47Three::ToUE(FVector(M->Player->Pos.X, M->Player->FloorY + 1.6, M->Player->Pos.Z)) : FVector::ZeroVector;
  const double Dark = M->Web ? M->Web->ExteriorDaylightMask(M->Web->FloodSet(TEXT("town")), 1) : 1;
  const S47FxPass::ETier Tier = S47FxPass::Tier(M);
  const double Share = S47FxPass::Share(Tier);
  TArray<TPair<double, FFx2Rt*>> Near; TMap<FFx2Rt*, double> Want;
  for (auto& Pair : Built)
  {
   FBuilt& B = Pair.Value;
   if (!B.bOn) continue;
   if (ULocalFogVolumeComponent* F = B.Haze.Get())
   {
    const double D = FVector::Dist(F->GetComponentLocation(), Eye) / 100;
    // (outside only: the haze is the street's, and a volume round the eye inside a room fills the room and costs the whole screen)
    const FVector PlayerB = M->Player ? ToLocalB(B, M->Player->Pos) : FVector::ZeroVector;
    const bool bIn = M->Player && B.Plan.Foot.Grown(1).In(PlayerB.X, PlayerB.Y);
    const double K = bIn ? 0 : Dark * FMath::Clamp((160 - D) / 60, 0., 1.) * CVarTownRemodelHaze.GetValueOnGameThread();
    F->SetVisibility(K > .01);
    if (K > .01)
    {
     // FOG-MORE5 (s47.fog.PocketMask): .03 * .1 of the two coverages was a haze of a few thousandths; the radial mode is now an even mask, the height fog's .1 sets it
     F->SetRadialFogExtinction(S47Atmos::PocketRadialMask(float(.03 * K), TEXT("town remodel haze"))); F->SetHeightFogExtinction(float(.1 * K * S47Atmos::PocketMaskGain())); // (Gain: s47.fog.PocketMask.Gain, 1 when the mask is off)
     // FOG-TUNE2-20261204 (d261: the gas station's milky haze went only with s47.TownRemodelHaze 0): the engine draws the volume as a
     // sphere of its LARGEST axis (the .7 Z scale meant to keep it 3.5 m low is ignored), and falloff 400 left a third of it ~R/4 up
     // (5 m and more round a building). Masked, it lies low as designed: a third left 1 m over its floor (falloff 100 * radius / 1 m).
     const float HazeFall = S47Atmos::PocketMaskOn() ? FMath::Clamp(100.f * float(F->GetComponentScale().GetMax()) * 5.f, 1.f, 20000.f) : 400.f;
     if (!FMath::IsNearlyEqual(F->HeightFogFalloff, HazeFall, 1.f)) F->SetHeightFogFalloff(HazeFall);
    }
   }
   for (FFx2Rt& X : B.Fx2)
   {
    UNiagaraComponent* C = X.C.Get();
    if (!C) continue;
    double K = 0;
    const double Room = X.Room.IsEmpty() ? 0 : B.RoomLevel.FindRef(X.Room);
    if (X.Kind == TEXT("projector_beam")) { const FGlowRt* G = B.Glows.FindByPredicate([](const FGlowRt& K2) { return K2.Group == TEXT("show"); }); K = G && G->Now.GetMax() > .001f ? GroupMul(B, TEXT("show"), FString(), FlickerClock, 0) : 0; }
    else if (X.Kind == TEXT("haze")) K = Room * GroupMul(B, TEXT("open"), X.Room, FlickerClock, 0);
    else if (X.Kind == TEXT("steam")) K = B.bOpenNow ? Room : 0;
    else if (X.Kind == TEXT("motes")) K = X.Light >= 0 ? (B.Lights.IsValidIndex(X.Light) ? B.Lights[X.Light].K * Dark : 0) : 1 - Dark;
    const double D = FVector::Dist(X.At, Eye) / 100;
    if (K > .02 && D < 45) { Near.Emplace(D, &X); Want.Add(&X, K); }
   }
  }
  Near.Sort([](const TPair<double, FFx2Rt*>& A, const TPair<double, FFx2Rt*>& B2) { return A.Key < B2.Key; });
  TSet<FFx2Rt*> On; for (int32 I = 0; I < Near.Num() && I < 6; ++I) On.Add(Near[I].Value);
  for (auto& Pair : Built)
   for (FFx2Rt& X : Pair.Value.Fx2)
   {
    UNiagaraComponent* C = X.C.Get();
    if (!C) continue;
    const bool bNow = On.Contains(&X);
    const double K = Want.FindRef(&X);
    if (bNow)
    {
     if (X.Kind == TEXT("projector_beam"))
     {
      const double Len = FVector::Dist(X.At, X.To);
      S47FxPass::Apply(C, S47FxPass::BeamFrame(Len, 110, K, 0, FVector(3, 0, 1), Tier, FLinearColor(.9f, .95f, 1.f)));
     }
     else if (X.Kind == TEXT("haze") || X.Kind == TEXT("steam"))
     {
      S47FxPass::FSmoke Sm;
      if (X.Kind == TEXT("haze")) { Sm.Rate = float(1.2 * Share); Sm.Velocity = FVector(0, 0, 6); Sm.Rise = 4; Sm.Spread = 25; Sm.Size = 35; Sm.Grow = 110; Sm.Life = 9; Sm.Color = FLinearColor(.75f, .75f, .78f, float(.06 * K)); }
      else { Sm.Rate = float(3 * Share); Sm.Velocity = FVector(0, 0, 18); Sm.Rise = 10; Sm.Spread = 3; Sm.Size = 2; Sm.Grow = 12; Sm.Life = 1.4f; Sm.Color = FLinearColor(1, 1, 1, float(.1 * K)); }
      S47FxPass::Apply(C, S47FxPass::SmokeFrame(Sm));
     }
     else
     {
      C->SetVariableFloat(TEXT("User.Count"), 0.f); C->SetVariableFloat(TEXT("User.Motes"), float(3 * Share * K));
      C->SetVariableVec3(TEXT("User.Wind"), FVector(2, 1, 0)); C->SetVariableLinearColor(TEXT("User.Tint"), FLinearColor(1.f, .9f, .74f, 1.f) * float(.6 * K));
     }
    }
    if (bNow != X.bOn) { X.bOn = bNow; if (bNow) C->Activate(true); else C->Deactivate(); }
    // look3: the beam's shaft with the motes (s47.TownRemodelBeam times the show's level; faint: the screen itself is 2 nits)
    if (UInstancedStaticMeshComponent* Sh = X.Shaft.Get())
    {
     const double SK = bNow ? K * CVarTownRemodelBeam.GetValueOnGameThread() : 0;
     if (FMath::Abs(SK - X.ShaftK) > .005)
     {
      X.ShaftK = SK; Sh->SetVisibility(SK > .01);
      if (UMaterialInstanceDynamic* Dm = X.ShaftMid.Get()) Dm->SetVectorParameterValue(TEXT("Color"), FLinearColor(1, 1, 1) * float(.03 * SK));
     }
    }
   }
 }

 // REFACTOR-C-20261119 (Tom 19 Nov: «Fjern de gamle byggene»): all four stand, always. The switch back to the old buildings
 // (-S47TownRemodelOff, s47.TownRemodel, -S47TownRemodel=<list>) and their TB2 parts are gone; a building whose contract or
 // meshes fail still leaves its room to S47CalicheAccess and says so.
 TSet<FString> Asked()
 {
  TSet<FString> Out;
  for (const FString& Id : Ids()) Out.Add(Id);
  return Out;
 }
}

const TArray<FString>& Ids()
{
 static const TArray<FString> Data = { TEXT("cinema"), TEXT("radio"), TEXT("feed"), TEXT("sheriff") };
 return Data;
}
bool SetGroupLevel(const FString& Building, const FString& Group, double Level, double FadeSeconds)
{
 FBuilt* B = FindOn(Building);
 if (!B || Group.IsEmpty()) return false;
 FGroupOv& O = B->Ov.FindOrAdd(Group);
 O.Target = FMath::Clamp(Level, 0., 1.); O.Rate = FadeSeconds > 0 ? FMath::Abs(O.Target - O.Level) / FadeSeconds : 0;
 UE_LOG(LogS47TownRemodel, Display, TEXT("S47: town remodel %s: group %s to %.2f over %.1f s"), *B->Plan.Id, *Group, O.Target, FadeSeconds);
 return true;
}
bool SetGroupFlicker(const FString& Building, const FString& Group, const FString& Curve, double Seconds)
{
 FBuilt* B = FindOn(Building);
 if (!B || Group.IsEmpty()) return false;
 FGroupOv& O = B->Ov.FindOrAdd(Group);
 O.Curve = Curve; O.CurveUntil = FlickerClock + FMath::Max(0., Seconds);
 UE_LOG(LogS47TownRemodel, Display, TEXT("S47: town remodel %s: group %s flickers (%s) for %.1f s"), *B->Plan.Id, *Group, *Curve, Seconds);
 return true;
}
bool CameraView(const FString& Building,const FString& Id,FVector& Eye,FVector& Target)
{
 const FBuilt* B = FindOn(Building);
 if (!B) return false;
 for (const FView& View : B->Plan.Views)
 {
  if (View.Name != Id) continue;
  Eye = PlanWorld(*B, View.At.X, View.At.Y, View.At.Z);
  Target = PlanWorld(*B, View.Look.X, View.Look.Y, View.Look.Z);
  return true;
 }
 return false;
}

void SetRadioArchiveReading(bool bReading)
{
 FBuilt* B = FindOn(TEXT("radio"));
 if (!B || B->bArchiveReading == bReading || !Main.IsValid()) return;
 B->bArchiveReading = bReading;
 ApplyLights(Main.Get(), *B);
}

bool SetShowForced(const FString& Building, bool bOn)
{
 FBuilt* B = FindOn(Building);
 if (!B) return false;
 if (B->bShowForced != bOn) UE_LOG(LogS47TownRemodel, Display, TEXT("S47: town remodel %s: the projector %s by itself"), *B->Plan.Id, bOn ? TEXT("starts") : TEXT("stops"));
 if (B->bShowForced != bOn) LastHour = -1; // (the lights are worked out again at once)
 B->bShowForced = bOn;
 return true;
}
bool ShowForced(const FString& Building) { const FBuilt* B = FindOn(Building); return B && B->bShowForced; }
bool Blackout(const FString& Building, double Seconds)
{
 FBuilt* B = FindOn(Building);
 if (!B) return false;
 B->BlackoutUntil = FlickerClock + FMath::Max(0., Seconds);
 UE_LOG(LogS47TownRemodel, Display, TEXT("S47: town remodel %s: blackout for %.1f s (the battery lamps stay)"), *B->Plan.Id, Seconds);
 return true;
}
bool Wanted(const FString& Id) { const FDecided* D = Decided(Id); return D && Asked().Contains(D->Id); }
bool On(const FString& Id) { return FindOn(Id) != nullptr; }
bool InitDone(const AS47Web* Web) { return Web && InitFor.Get() == Web; }

bool Held(double X, double Z, double Pad, FString* Which)
{
 for (const auto& Pair : Built)
 {
  const FBuilt& B = Pair.Value;
  const FPlan& P = B.Plan;
  if (!B.bOn) continue;
  const FVector Local = ToLocalB(B, FVector(X, PlanBaseY(B), Z));
  if (!P.Foot.Grown(3).In(Local.X, Local.Y)) continue;
  if (P.HeldAt(Local.X, Local.Y, 0, Pad, Which)) { if (Which) *Which = P.Id + TEXT("'s ") + *Which; return true; }
 }
 return false;
}

bool MainDoorAt(const FString& Building, double& X, double& Z)
{
 const FBuilt* B = FindOn(Building);
 const FDoor* Dr = B ? B->Plan.MainDoor() : nullptr;
 if (!Dr) return false;
 const FVector W = PlanWorld(*B, Dr->X, Dr->Y, Dr->Floor);
 X = W.X; Z = W.Z;
 return true;
}

namespace
{
 const FDoorRt* DoorOf(const FBuilt& B, const FString& DoorId)
 {
  for (const FDoorRt& Dr : B.Doors) if (B.Plan.Doors.IsValidIndex(Dr.Plan) && B.Plan.Doors[Dr.Plan].Id == DoorId) return &Dr;
  return nullptr;
 }
}
bool DoorOpen(const FString& Building, const FString& DoorId, bool& bOpen)
{
 const FBuilt* B = FindOn(Building);
 const FDoorRt* Dr = B ? DoorOf(*B, DoorId) : nullptr;
 if (!Dr) return false;
 bOpen = Dr->bOpen;
 return true;
}
bool DoorMiddle(const FString& Building, const FString& DoorId, FVector& OutAt)
{
 const FBuilt* B = FindOn(Building);
 const FDoorRt* Dr = B ? DoorOf(*B, DoorId) : nullptr;
 if (!Dr) return false;
 const FDoor& Pd = B->Plan.Doors[Dr->Plan];
 OutAt = PlanWorld(*B, Pd.X, Pd.Y, Pd.Floor);
 return true;
}
bool RoomSpot(const FString& Building, const FString& RoomId, FVector& OutAt)
{
 const FBuilt* B = FindOn(Building);
 const FRoom* R = B ? B->Plan.Room(RoomId) : nullptr;
 if (!R) return false;
 const FPlan& P = B->Plan;
 const double Cx = (R->R.X0 + R->R.X1) / 2, Cy = (R->R.Y0 + R->R.Y1) / 2;
 double Best = 1e9, Bx = 0, By = 0;
 for (double X = R->R.X0 + .5; X <= R->R.X1 - .5; X += .4)
  for (double Y = R->R.Y0 + .5; Y <= R->R.Y1 - .5; Y += .4)
  {
   const double D = FMath::Square(X - Cx) + FMath::Square(Y - Cy);
   if (D < Best && P.Clear(X, Y, X, Y, R->Floor, .3)) { Best = D; Bx = X; By = Y; }
  }
 if (Best > 1e8) return false;
 OutAt = PlanWorld(*B, Bx, By, R->Floor);
 return true;
}
bool SetDoor(const FString& Building, const FString& DoorId, bool bOpen)
{
 FBuilt* B = FindOn(Building);
 if (!B) return false;
 for (int32 I = 0; I < B->Doors.Num(); ++I)
 {
  FDoorRt& Dr = B->Doors[I];
  if (!B->Plan.Doors.IsValidIndex(Dr.Plan) || B->Plan.Doors[Dr.Plan].Id != DoorId) continue;
  if (I == B->Main || Dr.Leaves.IsEmpty()) return false;
  if (Dr.bOpen != bOpen) { Dr.bOpen = bOpen; SyncDoor(*B, Dr); }
  return true;
 }
 return false;
}

// LAG-STARTUP-20261126 (s47.startup.EarlyTownCheck): FPlan::Load and FPlan::Check are pure (the contract's JSON and its own rules: the
// cinema's reachability floods take some 3 s on the game thread); with the switch at 1 they run on worker threads from the map load's start
// and Init (plus BuildPreload when already ready) takes their result (waiting for it if not done). A plan asked for with other
// -S47TownRemodelForce than it was made with is made again.
static TAutoConsoleVariable<int32> CVarEarlyTownCheck(TEXT("s47.startup.EarlyTownCheck"), 1,
 TEXT("LAG-STARTUP-20261126: 0 as before (each rebuilt building's contract is read and checked on the game thread in Init); 1 (default) the same read and "
  "check run on worker threads from the map load's start (PreLoadMap), Init (and BuildPreload when ready) takes the result. The same files and rules. Read at the map load."));
namespace
{
 TMap<FString, TFuture<TSharedPtr<FEarlyPlan>>> GEarlyPlans;
 bool bEarlyForce = false;

 void WaitAndResetEarlyPlans()
 {
  for (auto& P : GEarlyPlans) if (P.Value.IsValid()) P.Value.Wait(); // LAG-STARTUP-20261126 (no worker left running at reset/shutdown)
  GEarlyPlans.Reset();
 }
 void LaunchEarlyPlans(bool bForce)
 {
  WaitAndResetEarlyPlans();
  bEarlyForce = bForce;
  for (const FString& Id : Asked())
  {
   GEarlyPlans.Add(Id, Async(EAsyncExecution::ThreadPool, [Id, bForce]
   {
    TSharedPtr<FEarlyPlan> R = MakeShared<FEarlyPlan>();
    R->bLoaded = R->Plan.Load(Id, R->Why, R->bMissing, bForce);
    if (R->bLoaded) R->Plan.Check(R->Fails);
    return R;
   }));
  }
 }
}
static TSharedPtr<FEarlyPlan> TakeEarlyPlan(const FString& Id, bool bForce)
{
 TFuture<TSharedPtr<FEarlyPlan>> F;
 if (!GEarlyPlans.RemoveAndCopyValue(Id, F) || !F.IsValid()) return nullptr;
 const double T0 = FPlatformTime::Seconds();
 TSharedPtr<FEarlyPlan> R = F.Get();
 UE_LOG(LogS47TownRemodel, Display, TEXT("S47: town remodel %s: contract read and checked early on a worker (s47.startup.EarlyTownCheck), waited %.3f s"), *Id, FPlatformTime::Seconds() - T0);
 return R && bForce == bEarlyForce ? R : nullptr;
}
static void StartEarlyPlans()
{
 WaitAndResetEarlyPlans();
 if (CVarEarlyTownCheck.GetValueOnGameThread() == 0) return;
 LaunchEarlyPlans(FParse::Param(FCommandLine::Get(), TEXT("S47TownRemodelForce")));
}

// ---- ASYNC-TOWN-20261123: the preload (S47TownRemodel.h ArmPreload). Game thread only: the map load's PreLoadMap arms it, the map's
// world's initialisation starts it, Init waits for each building's share before it stands that building and lets it all go after.
namespace
{
 // One building's share of the list: its parts first, then what its Stand loads by name that no building before it named.
 struct FPreloadGroup { FString Id; TArray<FString> Paths; TArray<int32> Requests; int32 Asked = 0, Done = 0; bool bWaited = false; };
 struct FPreload
 {
  TArray<FPreloadGroup> Groups;
  TArray<FString> All;                    // the whole list, imported or not (what Init is held to)
  TArray<TStrongObjectPtr<UObject>> Held; // what came in, kept until Init has stood the buildings up
  double StartAt = -1, LastDone = -1, Waited = 0;
  int32 Asked = 0, Done = 0, Failed = 0, Missing = 0;
  uint32 Gen = 0;                         // a load's answer for an earlier list is let go
  bool bArmed = false, bStarted = false;
 };
 FPreload Pre;
 FDelegateHandle PreWorldInit;
 bool bPreSaidOff = false;
 // What the last Init found: its loads by name held to the list (bRan: a preload stood beside it)
 struct FPreloadVerdict { bool bRan = false; int32 Noted = 0, Missing = 0, Spare = 0; FString FirstMissing; };
 FPreloadVerdict PreVerdict;

 // Why the preload is off (nullptr: on), in this order
 const TCHAR* PreloadOff(bool bSwitchOff, int32 CVar, bool bEditor)
 {
  if (bSwitchOff) return TEXT("-S47NoAsyncTown");
  if (CVar == 0) return TEXT("s47.startup.AsyncTown 0");
  if (bEditor) return TEXT("the editor");
  return nullptr;
 }
 const TCHAR* PreloadOffNow() { return PreloadOff(FParse::Param(FCommandLine::Get(), TEXT("S47NoAsyncTown")), CVarAsyncTown.GetValueOnGameThread(), GIsEditor); }
 FString PreloadLine(int32 N, double X, double Y) { return FString::Printf(TEXT("S47: async town: %d packages preloaded in %.2f s, Init waited %.2f s"), N, X, Y); }

 // Pure: the object paths Init loads by name for the contracts that are there, in its order (Asked(), and within a building as Stand
 // comes to them), each once, imported or not. A contract that is missing or does not read stands nothing and is left out; one that
 // fails the rules is listed (Check is not run twice: its parts come in and go again).
 void BuildPreload(bool bForce, TArray<FPreloadGroup>& Groups, TArray<FString>& All)
 {
  Groups.Reset(); All.Reset();
  const bool bUseEarly = CVarEarlyTownCheck.GetValueOnGameThread() != 0 && bForce == bEarlyForce;
  for (const FString& Id : Asked())
  {
   FPlan SyncPlan;
   TSharedPtr<FEarlyPlan> Early;
   const FPlan* PlanPtr = nullptr;
   if (bUseEarly)
   {
    if (const TFuture<TSharedPtr<FEarlyPlan>>* EarlyF = GEarlyPlans.Find(Id); EarlyF && EarlyF->IsValid() && EarlyF->IsReady())
    {
     Early = EarlyF->Get();
     if (Early)
     {
      if (!Early->bLoaded) continue;
      PlanPtr = &Early->Plan;
     }
    }
   }
   if (!PlanPtr)
   {
    FString Why; bool bMissing = false;
    if (!SyncPlan.Load(Id, Why, bMissing, bForce)) continue;
    PlanPtr = &SyncPlan;
   }
   const FPlan& P = *PlanPtr;
   FPreloadGroup& G = Groups.AddDefaulted_GetRef();
   G.Id = Id;
   const auto Add = [&All, &G](const FString& Path) { if (!Path.IsEmpty() && !All.Contains(Path)) { All.Add(Path); G.Paths.Add(Path); } };
   for (const FPart& Pt : P.Parts) Add(MeshPath(P, Pt.Name));
   Add(PathCube); Add(PathLit);
   for (const FLink& L : P.Links) { Add(WornPath(P, StepMaterial(P, L, false))); Add(WornPath(P, StepMaterial(P, L, true))); }
   if (const TSharedPtr<FJsonObject> K = S47J::Obj(S47J::Obj(Look(), TEXT("front_kit")), *P.Id))
   {
    const FString Slab = S47J::Str(K, TEXT("slab"));
    Add(WornPath(P, Slab)); Add(WornPath(P, S47J::Str(K, TEXT("kerb"), Slab)));
   }
   Add(FarmPath(FarmBand)); Add(PathStain); Add(PathDisc);
   if (P.Id == TEXT("cinema")) { Add(PathPosterPlane); for (const auto& Pr : CinemaPrints) Add(PosterPath(Pr[1])); }
   Add(PathPlane); Add(PathAdd); // (a projector beam's shaft: the Plaza's today, any building's whose contract asks for one)
   Add(PathTrim); Add(FarmPath(FarmField));
  }
 }

 void ReleasePreload()
 {
  const uint32 Gen = Pre.Gen + 1;
  Pre = FPreload(); // (what was held may go at the next collection unless a building's components use it)
  Pre.Gen = Gen;
 }

 void StartPreload()
 {
  if (!IsInGameThread()) return;
  const double T0 = FPlatformTime::Seconds();
  ReleasePreload();
  Pre.bStarted = true; Pre.StartAt = T0;
  BuildPreload(FParse::Param(FCommandLine::Get(), TEXT("S47TownRemodelForce")), Pre.Groups, Pre.All);
  const uint32 Gen = Pre.Gen;
  // (the building Init stands first is asked for first)
  TAsyncLoadPriority Priority = Pre.Groups.Num();
  FString Per, FirstMissing;
  for (int32 Gi = 0; Gi < Pre.Groups.Num(); ++Gi)
  {
   FPreloadGroup& G = Pre.Groups[Gi];
   for (const FString& Path : G.Paths)
   {
    // (one that is not imported is not asked for: Init finds it missing as before, and no loader warning is printed)
    const FString Package = FPackageName::ObjectPathToPackageName(Path);
    if (!FPackageName::IsValidObjectPath(Path) || !FPackageName::DoesPackageExist(Package)) { if (!Pre.Missing++) FirstMissing = Path; continue; }
    const FString Asset = FPackageName::ObjectPathToObjectName(Path);
    const int32 Request = LoadPackageAsync(Package, FLoadPackageAsyncDelegate::CreateLambda([Gen, Gi, Asset](const FName&, UPackage* Loaded, EAsyncLoadingResult::Type Result)
    {
     if (Gen != Pre.Gen || !Pre.Groups.IsValidIndex(Gi)) return;
     ++Pre.Done; ++Pre.Groups[Gi].Done; Pre.LastDone = FPlatformTime::Seconds();
     UObject* Got = Result == EAsyncLoadingResult::Succeeded && Loaded ? StaticFindObjectFast(UObject::StaticClass(), Loaded, FName(*Asset)) : nullptr;
     if (Got) Pre.Held.Emplace(Got); else ++Pre.Failed;
    }), Priority);
    if (Request == INDEX_NONE) continue;
    G.Requests.Add(Request); ++G.Asked; ++Pre.Asked;
   }
   Per += FString::Printf(TEXT("%s%s %d"), Per.IsEmpty() ? TEXT("") : TEXT(", "), *G.Id, G.Asked);
   Priority = FMath::Max(Priority - 1, 0);
  }
  UE_LOG(LogS47TownRemodel, Display, TEXT("S47: async town: %d packages asked for at the world's start (%s), %d on the list not imported%s; %.3f s on the game thread"),
   Pre.Asked, Per.IsEmpty() ? TEXT("no contract") : *Per, Pre.Missing, FirstMissing.IsEmpty() ? TEXT("") : *FString::Printf(TEXT(" (the first: %s)"), *FirstMissing), FPlatformTime::Seconds() - T0);
 }

 // Before a building stands: every share up to its own in (the earlier ones normally are already; a building that did not stand
 // leaves its share, with the shared assets it carries, to the next)
 void WaitPreload(const FString& Id)
 {
  if (!Pre.bStarted) return;
  const double T = FPlatformTime::Seconds();
  for (FPreloadGroup& G : Pre.Groups)
  {
   if (!G.bWaited) { G.bWaited = true; if (G.Done < G.Asked) FlushAsyncLoading(G.Requests); }
   if (G.Id == Id) break;
  }
  Pre.Waited += FPlatformTime::Seconds() - T;
 }

 // After the buildings stand: the line, the list held to what Init loaded by name, and all of it let go
 void FinishPreload()
 {
  bNoting = false;
  if (!Pre.bStarted) { Noted.Reset(); return; }
  const double Now = FPlatformTime::Seconds();
  const double X = Pre.Asked == 0 ? 0 : (Pre.Done >= Pre.Asked && Pre.LastDone > 0 ? Pre.LastDone : Now) - Pre.StartAt;
  UE_LOG(LogS47TownRemodel, Display, TEXT("%s"), *PreloadLine(Pre.Done - Pre.Failed, X, Pre.Waited));
  FPreloadVerdict V;
  V.bRan = true; V.Noted = Noted.Num();
  for (const FString& N : Noted) if (!Pre.All.Contains(N)) { if (!V.Missing++) V.FirstMissing = N; }
  for (const FString& A : Pre.All) V.Spare += !Noted.Contains(A);
  PreVerdict = V;
  if (V.Missing)
  {
   UE_LOG(LogS47TownRemodel, Warning, TEXT("S47: async town: Init loaded %d assets by name, %d of them not on the preload list (the first: %s): loaded the old way; BuildPreload is behind Stand"), V.Noted, V.Missing, *V.FirstMissing);
  }
  else
  {
   UE_LOG(LogS47TownRemodel, Display, TEXT("S47: async town: Init loaded %d assets by name, every one on the preload list (%d of %d on it not asked for by this Init: a spare, or a building that did not stand); %d failed, %d still coming"),
    V.Noted, V.Spare, Pre.All.Num(), Pre.Failed, FMath::Max(0, Pre.Asked - Pre.Done));
  }
  Noted.Reset();
  ReleasePreload();
 }
}

void ArmPreload()
{
 if (!IsInGameThread()) return;
 StartEarlyPlans(); // LAG-STARTUP-20261126 (s47.startup.EarlyTownCheck)
 ReleasePreload(); // (a new map: what an earlier world asked for and no Init took goes)
 if (const TCHAR* Off = PreloadOffNow())
 {
  if (!bPreSaidOff) UE_LOG(LogS47TownRemodel, Display, TEXT("S47: async town off (%s): Init loads every part as it comes to it, as before"), Off);
  bPreSaidOff = true;
  return;
 }
 Pre.bArmed = true;
 if (!PreWorldInit.IsValid())
  PreWorldInit = FWorldDelegates::OnPostWorldInitialization.AddLambda([](UWorld* World, const UWorld::InitializationValues)
  {
   // (the map's own world, after LoadMap's FlushAsyncLoading: the loads go on beside its BeginPlay and AS47HUD::Start)
   if (!Pre.bArmed || !World || !World->IsGameWorld() || !IsInGameThread()) return;
   Pre.bArmed = false;
   StartPreload();
  });
}

void EndPreload()
{
 WaitAndResetEarlyPlans();
 if (PreWorldInit.IsValid()) FWorldDelegates::OnPostWorldInitialization.Remove(PreWorldInit);
 PreWorldInit.Reset();
 ReleasePreload();
}

// -S47TownLightAudit: the authored plan and actual shaped component, including unlit lamps.
// Read only. Do not export C->Intensity, Rt.Base or runtime visibility as authored lumens.
static bool AuditTownLights(const FBuilt& B, const TMap<FString,double>& Raw, TSet<FName>& Seen)
{
 const FPlan& P = B.Plan;
 bool Ok = B.bOn && B.Lights.Num() == P.Lights.Num() && !B.Lights.IsEmpty();
 for (const FLightRt& Rt : B.Lights)
 {
  const ULocalLightComponent* C = Rt.Light.Get();
  if (!C || !C->IsRegistered() || !P.Lights.IsValidIndex(Rt.Plan)) { Ok = false; continue; }
  const FLight& L = P.Lights[Rt.Plan];
  const FString Key = FString::Printf(TEXT("S47TownLight_%s_%s"), *P.Id, *L.Id);
  const FName Tag(*Key);
  if (L.Id.IsEmpty() || Seen.Contains(Tag) || !C->ComponentHasTag(Tag) || C->IntensityUnits != ELightUnits::Lumens
      || C->Mobility != EComponentMobility::Movable)
  {
   UE_LOG(LogS47TownRemodel, Error, TEXT("S47_TOWN_LIGHT_INVALID %s"), *Key);
   Ok = false; continue;
  }
  Seen.Add(Tag);
  const FVector At = C->GetComponentLocation(), Scale = C->GetComponentScale();
  const FRotator Rot = C->GetComponentRotation();
  const FLinearColor RGB = C->GetLightColor();
  const auto O = S47J::New();
  S47J::Set(O, TEXT("key"), Key); S47J::Set(O, TEXT("building"), P.Id); S47J::Set(O, TEXT("revision"), P.Revision);
  S47J::Set(O, TEXT("id"), L.Id); S47J::Set(O, TEXT("room"), L.Room); S47J::Set(O, TEXT("on"), L.On);
  S47J::Set(O, TEXT("fixture"), L.Fixture); S47J::Set(O, TEXT("flicker"), L.Flicker); S47J::Set(O, TEXT("glowSlot"), L.GlowSlot);
  S47J::Set(O, TEXT("practical"), L.bPractical); S47J::Set(O, TEXT("halo"), Rt.bExtHalo);
  S47J::Set(O, TEXT("contractType"), L.Type); S47J::Set(O, TEXT("componentClass"), C->GetClass()->GetName());
  S47J::Set(O, TEXT("atM"), TArray<double>{L.At.X,L.At.Y,L.At.Z});
  if (L.bAim) S47J::Set(O, TEXT("aimM"), TArray<double>{L.Aim.X,L.Aim.Y,L.Aim.Z});
  if (const double* Original = Raw.Find(L.Id)) S47J::Set(O, TEXT("contractLumens"), *Original);
  else S47J::SetNull(O, TEXT("contractLumens")); // added by _look.json
  S47J::Set(O, TEXT("planLumens"), L.Lumens); S47J::Set(O, TEXT("planRGB"), TArray<double>{L.Color.R,L.Color.G,L.Color.B});
  S47J::Set(O, TEXT("planReachM"), L.Reach); S47J::Set(O, TEXT("planShadow"), L.bShadow); S47J::Set(O, TEXT("shadowRank"), L.ShadowRank);
  S47J::Set(O, TEXT("xyzCm"), TArray<double>{At.X,At.Y,At.Z}); S47J::Set(O, TEXT("pyrDeg"), TArray<double>{Rot.Pitch,Rot.Yaw,Rot.Roll});
  S47J::Set(O, TEXT("scale"), TArray<double>{Scale.X,Scale.Y,Scale.Z}); S47J::Set(O, TEXT("linearRGB"), TArray<double>{RGB.R,RGB.G,RGB.B});
  S47J::Set(O, TEXT("shadowEligible"), Rt.bShadow); S47J::Set(O, TEXT("attenuationCm"), double(C->AttenuationRadius));
  S47J::Set(O, TEXT("volumetric"), double(C->VolumetricScatteringIntensity));
  S47J::Set(O, TEXT("maxDrawCm"), double(C->MaxDrawDistance)); S47J::Set(O, TEXT("fadeCm"), double(C->MaxDistanceFadeRange));
  if (const auto* R = Cast<URectLightComponent>(C))
  {
   S47J::Set(O, TEXT("rectCm"), TArray<double>{R->SourceWidth,R->SourceHeight});
   S47J::Set(O, TEXT("barnDeg"), double(R->BarnDoorAngle)); S47J::Set(O, TEXT("barnCm"), double(R->BarnDoorLength));
  }
  if (const auto* Pt = Cast<UPointLightComponent>(C))
  {
   S47J::Set(O, TEXT("radiusCm"), double(Pt->SourceRadius)); S47J::Set(O, TEXT("softRadiusCm"), double(Pt->SoftSourceRadius));
   S47J::Set(O, TEXT("lengthCm"), double(Pt->SourceLength));
  }
  if (const auto* Spot = Cast<USpotLightComponent>(C))
   S47J::Set(O, TEXT("coneDeg"), TArray<double>{Spot->InnerConeAngle,Spot->OuterConeAngle});
  UE_LOG(LogS47TownRemodel, Display, TEXT("S47_TOWN_LIGHT %s"), *S47J::Write(O));
 }
 UE_LOG(LogS47TownRemodel, Display, TEXT("S47_TOWN_LIGHT_GROUP %s raw=%d plan=%d components=%d"),
  *P.Id, Raw.Num(), P.Lights.Num(), B.Lights.Num());
 return Ok;
}

// Only the billboards made by SyncExtHalo belong to this driver. The lamp actor
// and any independently authored children live in the map and can outlast Web.
void ReleaseTownLights(const FS47TownLevel* Owner)
{
 if (Owner && LightOwner.Pin().Get() != Owner) return;
 for (auto& Pair : Built)
  for (FLightRt& L : Pair.Value.Lights)
  {
   if (auto* Halo = L.Halo.Get())
    if (auto* C = L.Light.Get(); C && Halo->GetOwner() == C->GetOwner() && Halo->GetAttachParent() == C)
     Halo->DestroyComponent();
   L.Halo.Reset();
   L.HaloMid.Reset();
   L.Light.Reset();
  }
 LightOwner.Reset();
}

static void RejectRadioBoard(const TCHAR* Why)
{
 UE_LOG(LogS47TownRemodel, Error, TEXT("S47: invalid 1420 AM board placement: %s"), Why);
 if (!FApp::IsUnattended() && !IsRunningCommandlet())
  FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(FString::Printf(
   TEXT("Cannot start Caliche. Check the 1420 AM board on the reception mesh. %s"), Why)));
#if WITH_EDITOR
 if (GIsEditor)
 {
  if (GEditor && GEditor->PlayWorld && GEditor->PlayWorld->WorldType == EWorldType::PIE)
   GEditor->RequestEndPlayMap();
  return;
 }
#endif
 FPlatformMisc::RequestExitWithStatus(false, 1);
}

// Keep each run's private plan authoritative for every consumer, including the
// picture, the use trace, the stand position and the separate board anchor.
static bool PlaceRadioBoard(FPlan& Plan, double X)
{
 FSpot* Spot = nullptr;
 FAnchor* AnchorPoint = nullptr;
 for (auto& S : Plan.Spots) if (S.Id == TEXT("radio_board"))
 {
  if (Spot || S.bNpc || S.Room != TEXT("reception")) return false;
  Spot = &S;
 }
 for (auto& A : Plan.Anchors) if (A.Id == TEXT("radio_board"))
 {
  if (AnchorPoint || A.Kind != TEXT("board")) return false;
  AnchorPoint = &A;
 }
 if (!Spot || !AnchorPoint || !Plan.Root.Equals(FVector(8020.,4.442167,2036.4), .00001)
     || !Spot->Look.Equals(FVector(3.6,6.67,1.5), .00001)
     || !FVector2D(Spot->X,Spot->Y).Equals(FVector2D(3.6,5.85), .00001)
     || !AnchorPoint->At.Equals(FVector(3.6,6.67,1.49), .00001)) return false;
 const double Shift = X - Spot->Look.X;
 Spot->X += Shift;
 Spot->Look.X = X;
 AnchorPoint->At.X += Shift;
 return true;
}


void Init(US47Main* M)
{
 // Also cover Init twice on a live Web, before Built drops the only halo handles.
 ReleaseTownLights(nullptr);
 if (M && M->Web) LightOwner = M->Web->CountyRadio ? M->Web->CountyRadio : M->Web->TownLevel;
 for (auto& Pair : Built) for (FNeonRt& N : Pair.Value.Neon) N.Sign.Destroy(); // (NEON-20261119: a new world's buildings make their own)
 Main = M; Built.Reset(); TruckFor = nullptr; GroundTones.Reset(); GroundDay = -1.f; LastDark = -2.f; LastHour = -1; LastLamp = -1;
 InitFor = M ? M->Web.Get() : nullptr;
 S47Startup::Mark(TEXT("town remodel init entry")); // LAG-STARTUP-20261126 (log only)
 for (const FString& Id : Ids()) AS47Props::RemoveFloors(TEXT("remodel:") + Id);
 // CALICHE-GROUND: last world's pads go; each building that stands registers its own again (GroundPad)
 const bool bHadPads = !GroundPadsSet.IsEmpty();
 for (const FString& Site : GroundPadsSet) S47GroundEdits::Set(Site, {}, {});
 GroundPadsSet.Reset(); GroundPadsSkipped.Reset();
 if (bHadPads && M && M->Web) S47FreeformTerrain::SitesChanged(M->Web);
 S47Startup::Mark(TEXT("town remodel floors removed")); // LAG-STARTUP-20261126 (log only)
 if (!M || !M->Web || !M->Inter) return;
 const bool bForce = FParse::Param(FCommandLine::Get(), TEXT("S47TownRemodelForce"));
 // ASYNC-TOWN-20261123: switched off since the map load (s47.startup.AsyncTown 0 now): nothing is waited for, every load as before
 if (Pre.bStarted && PreloadOffNow()) ReleasePreload();
 PreVerdict = FPreloadVerdict();
 bNoting = Pre.bStarted; Noted.Reset();
 TOptional<double> BoardX;
 if (M->Web->TownLevel && !M->Web->TownLevel->ReadRadioBoard(BoardX))
 {
  RejectRadioBoard(TEXT("check S47Placement.RadioBoard on the reception mesh"));
  return;
 }
 bool bBoardApplied = false;
 const bool bCountyE = S47CountyMap::IsCountyE(M->Web->GetWorld());
 const bool bAuditLights = FParse::Param(FCommandLine::Get(), TEXT("S47TownLightAudit"));
 TSet<FName> LightKeys;
 bool bLightsOk = true;
 for (const FString& Id : Asked())
 {
  if (bCountyE && Id != TEXT("radio")) continue;
  FBuilt& B = Built.Add(Id);
  bool bMissing = false;
  TArray<FString> Fails;
  S47Startup::Mark(*FString::Printf(TEXT("town remodel %s before contract"), *Id)); // LAG-STARTUP-20261126 (log only)
  // LAG-STARTUP-20261126 (s47.startup.EarlyTownCheck 1): the same Load and Check, run on a worker since the map load began
  TSharedPtr<FEarlyPlan> Early = TakeEarlyPlan(Id, bForce);
  const bool bLoadedPlan = Early ? Early->bLoaded : B.Plan.Load(Id, B.Why, bMissing, bForce);
  if (Early) { B.Plan = MoveTemp(Early->Plan); B.Why = Early->Why; bMissing = Early->bMissing; Fails = MoveTemp(Early->Fails); }
  S47Startup::Mark(*FString::Printf(TEXT("town remodel %s contract read"), *Id)); // LAG-STARTUP-20261126 (log only)
  if (!bLoadedPlan) { UE_LOG(LogS47TownRemodel, Warning, TEXT("S47: town remodel %s does not stand, its room is S47CalicheAccess's plain one: %s"), *Id, *B.Why); continue; }
  const bool bEditBoard = Id == TEXT("radio") && BoardX.IsSet();
  if (bEditBoard && !PlaceRadioBoard(B.Plan, BoardX.GetValue()))
  {
   RejectRadioBoard(TEXT("the reception plan does not match the board"));
   return;
  }
  // Early plans validated the original spot. Check the actual standing point too.
  if (!Early || bEditBoard) B.Plan.Check(Fails);
  if (bEditBoard && !Fails.IsEmpty())
  {
   RejectRadioBoard(*Fails[0]);
   return;
  }
  for (const FString& F : Fails) UE_LOG(LogS47TownRemodel, Warning, TEXT("S47: town remodel %s contract %s: %s"), *Id, *B.Plan.Revision, *F);
  if (!Fails.IsEmpty() && (!bForce || !B.Plan.MainDoor()))
  { B.Why = FString::Printf(TEXT("its contract fails %d rules (the first: %s)"), Fails.Num(), *Fails[0]); UE_LOG(LogS47TownRemodel, Warning, TEXT("S47: town remodel %s does not stand, its room is S47CalicheAccess's plain one: %s"), *Id, *B.Why); continue; }
  S47Startup::Mark(*FString::Printf(TEXT("town remodel %s contract"), *Id)); // LAG-STARTUP-20261126 (log only)
  WaitPreload(Id); // (ASYNC-TOWN-20261123: what of this building has not come in yet; nothing without the preload)
  S47Startup::Mark(*FString::Printf(TEXT("town remodel %s preload wait"), *Id)); // LAG-STARTUP-20261126 (log only)
  TMap<FString,double> RawLumens;
  if (bAuditLights) for (const FLight& L : B.Plan.Lights) RawLumens.Add(L.Id, L.Lumens);
  B.bOn = Stand(M, B);
  if (bEditBoard && B.bOn)
  {
   bBoardApplied = true;
   UE_LOG(LogS47TownRemodel, Display, TEXT("S47: 1420 AM board attached, local X %.4f cm"), BoardX.GetValue()*100.);
  }
  if (bAuditLights) bLightsOk &= AuditTownLights(B, RawLumens, LightKeys);
  S47Startup::Mark(*FString::Printf(TEXT("town remodel %s stand"), *Id)); // LAG-STARTUP-20261126 (log only)
  if (!B.bOn) UE_LOG(LogS47TownRemodel, Warning, TEXT("S47: town remodel %s does not stand, its room is S47CalicheAccess's plain one: %s"), *Id, *B.Why);
 }
 if (BoardX.IsSet() && !bBoardApplied)
 {
  if (Asked().Contains(TEXT("radio"))) { RejectRadioBoard(TEXT("reception unavailable")); return; }
  UE_LOG(LogS47TownRemodel, Display, TEXT("S47: 1420 AM board inactive with radio remodel disabled"));
 }
 if (bAuditLights)
 {
  for (const FString& Id : Ids()) bLightsOk &= Built.Contains(Id) && Built.FindChecked(Id).bOn;
  if (bLightsOk) { UE_LOG(LogS47TownRemodel, Display, TEXT("S47_TOWN_LIGHT_PASS unique=%d mode=%d"), LightKeys.Num(), LightMode()); }
  else { UE_LOG(LogS47TownRemodel, Error, TEXT("S47_TOWN_LIGHT_FAIL unique=%d mode=%d"), LightKeys.Num(), LightMode()); }
 }
 FinishPreload();
 S47TownDay::Reseat();
 S47Startup::Mark(TEXT("town remodel reseat")); // LAG-STARTUP-20261126 (log only)
 if (FS47Town* Town = M->TownLayer ? M->TownLayer->Town.Get() : nullptr) Town->RePlaceCar();
}

namespace
{
 constexpr int32 MaxInteriorShadowsPerBuilding = 4;

 // Per-light interior shadow gating: lights in the player's current room (+1 m XY margin, Floor - 0.5 .. Ceiling + 0.5 Z slab) always cast shadows;
 // cross-room spillover is gated to 3D eye-height (Bz + 1.5 m) proximity (5.5 m enable / 7.0 m hysteresis) and missing rooms fall back to 8.0 / 10.5 m.
 bool InteriorLightShouldCastShadow(const FPlan& Plan, const FLight& PL, double Bx, double By, double Bz, bool bCurrentlyActive)
 {
  const FRoom* R = Plan.Room(PL.Room);
  if (R)
  {
   const double Ceiling = R->Ceiling > R->Floor ? R->Ceiling : R->Floor + 3.0;
   if (R->R.In(Bx, By, 1.0) && Bz >= R->Floor - 0.5 && Bz <= Ceiling + 0.5) return true;
  }
  const double DistM = FMath::Sqrt(FMath::Square(Bx - PL.At.X) + FMath::Square(By - PL.At.Y) + FMath::Square((Bz + 1.5) - PL.At.Z));
  const double EffectiveM = R ? (bCurrentlyActive ? 7.0 : 5.5) : (bCurrentlyActive ? 10.5 : 8.0);
  return DistM <= EffectiveM;
 }

 // True when the player stands inside one of Plan's rooms (0.2 m interior-doorway pad, clamped inside Footprint when valid, within room Floor/Ceiling Z slab).
 bool IsPlayerInsidePlan(const FPlan& Plan, double Bx, double By, double Bz)
 {
  if (Plan.Foot.Ok() && !Plan.Foot.In(Bx, By, -0.05)) return false;
  for (const FRoom& R : Plan.Rooms)
  {
   const double Ceiling = R.Ceiling > R.Floor ? R.Ceiling : R.Floor + 3.0;
   if (R.R.In(Bx, By, 0.2) && Bz >= R.Floor - 0.5 && Bz <= Ceiling + 0.1) return true;
  }
  return false;
 }

 bool IsInStrictRoom(const FPlan& Plan, const FLight& PL, double Bx, double By, double Bz)
 {
  const FRoom* R = Plan.Room(PL.Room);
  if (!R) return false;
  const double Ceiling = R->Ceiling > R->Floor ? R->Ceiling : R->Floor + 3.0;
  return R->R.In(Bx, By, 0.15) && Bz >= R->Floor - 0.5 && Bz <= Ceiling + 0.1;
 }

 // Suppresses distant other-building outside* shadows while the player is indoors (> 16/18 m from footprint), keeping own-building and close exterior transitions intact.
 bool OutsideShadowsShouldCast(double Near, double DistFoot, bool bInOtherBuilding, bool bCurrentlyActive)
 {
  if (Near <= 0) return true;
  constexpr double OutsideShadowNearM = 80.;
  if (bInOtherBuilding)
  {
   constexpr double OtherOutsideEnableM = 16., OtherOutsideHoldM = 18.;
   return DistFoot <= (bCurrentlyActive ? OtherOutsideHoldM : OtherOutsideEnableM);
  }
  return DistFoot <= FMath::Max(Near, OutsideShadowNearM);
 }

 void SetLightShadowActive(FLightRt& L, bool bWantLight)
 {
  if (bWantLight == L.bShadowActive) return;
  if (ULocalLightComponent* C = L.Light.Get()) C->SetCastShadows(bWantLight);
  L.bShadowActive = bWantLight;
 }

 // Selects active interior shadow lights within MaxActive, prioritizing current-room lights, lower ShadowRank (0 hero before 1 before 2+; -1 -> 1),
 // and closer 3D eye distance (with 0.5 m hysteresis for already-active shadows).
 void SelectInteriorShadowLights(const FPlan& Plan, double Bx, double By, double Bz, int32 MaxActive, TArray<FLightRt>& Lights)
 {
  struct FCandidate
  {
   int32 LightIdx = 0;
   bool bSameRoom = false;
   int32 Rank = 1;
   double EffDist = 0;
  };
  TArray<FCandidate, TInlineAllocator<32>> Passing;
  for (int32 I = 0; I < Lights.Num(); ++I)
  {
   FLightRt& L = Lights[I];
   if (!L.bShadow || !Plan.Lights.IsValidIndex(L.Plan)) continue;
   const FLight& PL = Plan.Lights[L.Plan];
   if (PL.Room.StartsWith(TEXT("outside"))) continue;
   if (!InteriorLightShouldCastShadow(Plan, PL, Bx, By, Bz, L.bShadowActive))
   {
    SetLightShadowActive(L, false);
    continue;
   }
   const double DistM = FMath::Sqrt(FMath::Square(Bx - PL.At.X) + FMath::Square(By - PL.At.Y) + FMath::Square((Bz + 1.5) - PL.At.Z));
   const int32 Rank = PL.ShadowRank < 0 ? 1 : PL.ShadowRank;
   Passing.Add({ I, IsInStrictRoom(Plan, PL, Bx, By, Bz), Rank, L.bShadowActive ? DistM - 0.5 : DistM });
  }
  if (MaxActive <= 0 || Passing.Num() <= MaxActive)
  {
   for (const FCandidate& C : Passing) SetLightShadowActive(Lights[C.LightIdx], true);
   return;
  }
  Passing.StableSort([](const FCandidate& X, const FCandidate& Y)
  {
   if (X.bSameRoom != Y.bSameRoom) return X.bSameRoom;
   if (X.Rank != Y.Rank) return X.Rank < Y.Rank;
   return X.EffDist < Y.EffDist;
  });
  for (int32 K = 0; K < Passing.Num(); ++K) SetLightShadowActive(Lights[Passing[K].LightIdx], K < MaxActive);
 }

 // Convert the live UE pose to the plan's local (east, north, up) metres.
 FVector LightObserver(const FBuilt& B, const FVector& PlayerPos)
 {
  if (auto* Frame = B.CountyFrame.Get())
  {
   const FVector Local = Frame->GetComponentTransform().InverseTransformPosition(S47Three::ToUE(PlayerPos)) / 100.;
   return FVector(Local.X, -Local.Y, Local.Z);
  }
  return FVector(PlayerPos.X - B.Plan.Root.X, B.Plan.Root.Z - PlayerPos.Z, PlayerPos.Y - B.Plan.Root.Y);
 }

 void UpdateShadowGating(FBuilt& B, const FVector& PlayerPos, const FBuilt* InsideBuilding)
 {
  const double Near = CVarTownRemodelShadowNear.GetValueOnGameThread();
  const FBox4& Foot = B.Plan.Foot;
  const FVector Observer = LightObserver(B, PlayerPos);
  const double Bx = Observer.X, By = Observer.Y, Bz = Observer.Z;
  const double DistFoot = FMath::Sqrt(FMath::Square(FMath::Max3(Foot.X0 - Bx, 0., Bx - Foot.X1)) + FMath::Square(FMath::Max3(Foot.Y0 - By, 0., By - Foot.Y1)));
  const int32 Want = Near <= 0 || DistFoot < Near ? 1 : 0;
  if (Want == 0)
  {
   if (B.ShadowsNear != 0)
   {
    B.ShadowsNear = 0;
    for (FLightRt& L : B.Lights)
     if (L.bShadow && B.Plan.Lights.IsValidIndex(L.Plan) && !B.Plan.Lights[L.Plan].Room.StartsWith(TEXT("outside")))
      SetLightShadowActive(L, false);
   }
  }
  else
  {
   B.ShadowsNear = 1;
   SelectInteriorShadowLights(B.Plan, Bx, By, Bz, Near > 0 ? MaxInteriorShadowsPerBuilding : 0, B.Lights);
  }
  const bool bInOtherBuilding = InsideBuilding != nullptr && InsideBuilding != &B;
  const int32 WantOutside = OutsideShadowsShouldCast(Near, DistFoot, bInOtherBuilding, B.ShadowsOutsideNear == 1) ? 1 : 0;
  if (WantOutside != B.ShadowsOutsideNear)
  {
   B.ShadowsOutsideNear = WantOutside;
   const bool bWantOutside = WantOutside != 0;
   for (FLightRt& L : B.Lights)
    if (L.bShadow && B.Plan.Lights.IsValidIndex(L.Plan) && B.Plan.Lights[L.Plan].Room.StartsWith(TEXT("outside")))
     SetLightShadowActive(L, bWantOutside);
  }
 }
}

void Update(US47Main* M)
{
 if (!M || !M->Web || Built.IsEmpty()) return;
 bool bAny = false;
 const FBuilt* InsideBuilding = nullptr;
 FVector PlayerPos = FVector::ZeroVector;
 if (M->Player)
 {
  PlayerPos = FVector(M->Player->Pos.X, M->Player->FloorY + M->Player->Lift, M->Player->Pos.Z);
  for (const auto& Pair : Built)
  {
   const FBuilt& B = Pair.Value;
   if (!B.bOn) continue;
   const FVector Observer = LightObserver(B, PlayerPos);
   const double Bx = Observer.X, By = Observer.Y, Bz = Observer.Z;
   if (IsPlayerInsidePlan(B.Plan, Bx, By, Bz)) { InsideBuilding = &B; break; }
  }
 }
 for (auto& Pair : Built)
 {
  FBuilt& B = Pair.Value;
  if (!B.bOn) continue;
  bAny = true;
  // LOOK-VOLUMES-20261123: its exposure boxes drawn while their place's switch is on (a body only then; changed on the change only)
  if (!B.Exposure.IsEmpty())
  {
   const TAutoConsoleVariable<int32>* Sw = PPSwitch(B.Plan.Id);
   const bool bWant = Sw && Sw->GetValueOnGameThread() != 0;
   for (FExposureRt& X : B.Exposure)
   {
    const int32 Alive = bWant && X.Mid.IsValid() && X.Pp.IsValid() ? 1 : 0;
    if (Alive == X.Alive) continue;
    X.Alive = Alive;
    UBoxComponent* Box = X.Box.Get();
    FS47StationLook::GiveBody(Box, Alive != 0);
    UE_LOG(LogS47TownRemodel, Display, TEXT("S47: town remodel %s: the exposure box in %s %s (%s %d): %+.2f EV, the box %s a body"), *B.Plan.Id, *X.Room,
     Alive ? TEXT("drawn") : TEXT("not drawn, as before"), LookVolumeCvar(B.Plan.Id), bWant ? 1 : 0, X.Ev, Box && Box->BodyInstance.IsValidBodyInstance() ? TEXT("has") : TEXT("has no"));
   }
  }
  // (the old studio's photograph is shown and hidden by the town's own night: kept out each frame; a handful of nodes)
  for (FS47Obj& O : B.HiddenObjs) if (O) O.SetVisible(false);
  if (!B.bLotMoved && !B.CountyFrame.IsValid() && CVarTownRemodelGround.GetValueOnGameThread()) B.bLotMoved = MoveLot(M->Web, B.Plan);
  // look2 + perf-b16a + perf-b17a + perf-b18a: outside* lights use an 80 m footprint gate (suppressed past 16/18 m on other buildings while indoors);
  // interior lights gate per 3D room (+1 m XY margin, [-0.5, +0.5] Z slab) with 5.5/7.0 m cross-room proximity and ShadowRank-prioritized cap (4) while within s47.TownRemodelShadowNear. Switched on state change only.
  if (M->Player) UpdateShadowGating(B, PlayerPos, InsideBuilding);
  // S47Props placed anew after this building stood (AS47Props::Build empties its floors and places the old station again): it
  // should not happen without S47CalicheAccess::Init coming after, and if it does it is said loudly and put right.
  bool bLost = !B.Floors.IsEmpty() && AS47Props::FloorCount(FString(TEXT("remodel:")) + B.Plan.Id) == 0;
  for (const TWeakObjectPtr<UPrimitiveComponent>& Old : B.Hidden) bLost |= !Old.IsValid();
  if (bLost)
  {
   UE_LOG(LogS47TownRemodel, Error, TEXT("S47: town remodel %s: the props were built again after it stood (its floors or the old station's retirement were lost); laid down again"), *B.Plan.Id);
   LayFloors(B); RetireOld(B);
  }
 }
 if (!bAny) return;
 // The truck: the old building's box becomes the new footprint, once the road's leg is made, and again for a new one.
 if (M->World)
  if (IS47DriveArea* Area = M->World->LegArea(TEXT("road")); Area && Area != TruckFor)
  {
   for (auto& Pair : Built)
   {
    const FBuilt& B = Pair.Value;
    if (!B.bOn) continue;
    if (!B.CountyFrame.IsValid())
    {
     const FDecided& D = *B.Plan.D;
     for (FS47Obstacle& O : Area->Obstacles)
      if (!O.bCircle && O.MaxX - O.MinX > 4 && O.MaxZ - O.MinZ > 4 && O.MinX >= D.OldX0 - 1.5 && O.MaxX <= D.OldX1 + 1.5 && O.MinZ >= D.OldZ0 - 1.5 && O.MaxZ <= D.OldZ1 + 1.5)
      { O.MinX = O.MinZ = 1e9; O.MaxX = O.MaxZ = 1e9 + 1; }
    }
    for (const FS47Obstacle& Mine : B.Truck)
     if (!Area->Obstacles.ContainsByPredicate([&Mine](const FS47Obstacle& O) { return !O.bCircle && FMath::IsNearlyEqual(O.MinX, Mine.MinX, 1e-6) && FMath::IsNearlyEqual(O.MaxX, Mine.MaxX, 1e-6) && FMath::IsNearlyEqual(O.MinZ, Mine.MinZ, 1e-6) && FMath::IsNearlyEqual(O.MaxZ, Mine.MaxZ, 1e-6); }))
      Area->Obstacles.Add(Mine);
   }
   TruckFor = Area;
  }
 // The hours: at closing the exterior doors are shut (not in the face of one standing in them), at opening those the contract starts
 // open are opened. The first time round only a closed house is put so (an open one keeps what the save had).
 {
  const double H = M->Story ? FMath::Fmod(M->Story->Clock() / 3600., 24.) : 12;
  const int32 WeekDay = M->Freeform ? int32(M->Freeform->Date().GetDayOfWeek()) : 0;
  for (auto& Pair : Built)
  {
   FBuilt& B = Pair.Value;
   if (!B.bOn) continue;
   const FPlan& P = B.Plan;
   const bool bHour = P.Open1 - P.Open0 >= 24 || (P.Open0 <= P.Open1 ? H >= P.Open0 && H < P.Open1 : H >= P.Open0 || H < P.Open1);
   // (1420 AM on the air at night is not open for business: its office lights stay out and E1 stays shut; it has no closed_entry, so nothing locks)
   // (-S47TownRemodelOpen: every house open whatever the day and hour: the picture tour of a house that is mostly shut, the Plaza)
   static const bool bForceOpen = FParse::Param(FCommandLine::Get(), TEXT("S47TownRemodelOpen"));
   const bool bNow = bForceOpen || (bHour && (P.OpenDays.IsEmpty() || P.OpenDays.Contains(WeekDay)));
   if (B.bHoursKnown && bNow == B.bOpenNow) continue;
   const bool bFirst = !B.bHoursKnown;
   B.bHoursKnown = true; B.bOpenNow = bNow; LastHour = -1;
   if (bFirst && bNow) continue;
   for (int32 I = 0; I < B.Doors.Num(); ++I)
   {
    FDoorRt& Dr = B.Doors[I];
    const FDoor& Pd = P.Doors[Dr.Plan];
    if (!Pd.bExterior || Dr.Leaves.IsEmpty() || Pd.Locked()) continue;
    const bool bWant = bNow && Pd.Start == TEXT("open");
    const FVector DoorW = PlanWorld(B, Pd.X, Pd.Y, Pd.Floor);
    if (!bNow && M->Player && FVector2D::Distance(FVector2D(M->Player->Pos.X, M->Player->Pos.Z), FVector2D(DoorW.X, DoorW.Z)) < 2.5) continue;
    if (bNow && !bWant) continue; // (opening time opens only what starts open)
    if (I == B.Main) { if (S47CalicheAccess::IsOpen(P.D->Access) != bWant) { S47CalicheAccess::SetOpenQuietly(P.D->Access, bWant); PoseMainDoor(P.D->Access, bWant ? 1 : 0); } }
    else if (Dr.bOpen != bWant) { Dr.bOpen = bWant; SyncDoor(B, Dr); }
   }
   UE_LOG(LogS47TownRemodel, Display, TEXT("S47: town remodel %s is %s now (hour %.2f, weekday %d)%s"), *P.Id, bNow ? TEXT("open") : TEXT("closed"), H, WeekDay, !bNow && !P.ClosedEntry.IsEmpty() ? *(TEXT("; locked from outside but at ") + P.ClosedEntry) : TEXT(""));
  }
 }
 // The lights: when the hour, the dark or the town's power has moved.
 const float Dark = M->Web->ExteriorDaylightMask(M->Web->FloodSet(TEXT("town")), 1);
 const double Hour = M->Story ? FMath::Fmod(M->Story->Clock() / 3600., 24.) : 12;
 double Lamp = S47CalicheAccess::TownLampLevel(); for (const auto& Pair : Built) if (Pair.Value.bOn) Lamp += S47CalicheAccess::LampLevel(Pair.Value.Plan.D->Access);
 const bool bAir = OnAirNow();
 Flicker(M);
 DriveFx(M);
 DriveFx2(M);
 ToneGround(M);
 DriveFilm(M);
 if (!(Dark == LastDark && FMath::Abs(Hour - LastHour) < 1. / 60 && Lamp == LastLamp && bAir == bLastAir))
 {
  LastDark = Dark; LastHour = Hour; LastLamp = Lamp; bLastAir = bAir;
  for (auto& Pair : Built) if (Pair.Value.bOn) ApplyLights(M, Pair.Value);
 }
 DriveNeon(M); // (NEON-20261119: after ApplyLights, so a new G.Now is never shown a frame without its tube)
}

bool AccessRoom(const FString& AccessId, FAccessRoom& Out)
{
 const FBuilt* B = FindOn(AccessId);
 if (!B || !B->Doors.IsValidIndex(B->Main)) return false;
 const FPlan& P = B->Plan;
 const FDoor& Dr = P.Doors[B->Doors[B->Main].Plan];
 Out.Id = P.D->Access; Out.Use = P.D->Use; Out.Root = B->CountyFrame.IsValid() ? S47Three::ToThree(B->CountyFrame->GetComponentLocation()) : P.Root; Out.X0 = P.Foot.X0; Out.X1 = P.Foot.X1; Out.Y0 = P.Foot.Y0; Out.Y1 = P.Foot.Y1;
 Out.Front = P.Front; Out.DoorY = Dr.Y; Out.Width = Dr.Width; Out.Height = Dr.Height; Out.bOpen = B->Doors[B->Main].bOpen; Out.DoorNode = B->Doors[B->Main].Node;
 return true;
}
FString ExtraAccessRoom() { return On(TEXT("radio")) ? FString(TEXT("Radio")) : FString(); }

bool MainDoorLocked(const FString& AccessId)
{
 const FBuilt* B = FindOn(AccessId);
 return B && B->Doors.IsValidIndex(B->Main) && Locked(*B, B->Plan.Doors[B->Doors[B->Main].Plan]);
}

namespace { void DayCheck(const FPlan& P, TFunctionRef<void(bool, const FString&)> Check); }
bool AuditMainLeaves(const FString& Id, TArray<UStaticMeshComponent*>& Leaves, double& Swing)
{
 const FBuilt* B = FindOn(Id);
 if (!B || !B->Doors.IsValidIndex(B->Main)) return false;
 const FDoorRt& Dr = B->Doors[B->Main];
 Swing = Dr.K;
 for (const auto& Leaf : Dr.Leaves) Leaves.Add(Leaf.Get());
 return Dr.bOpen == (Swing > .5) && Leaves.Num() == 2;
}

bool WorldTest(US47Main* M, TArray<FString>& Lines)
{
 int32 Checks = 0, Bad = 0;
 const auto Check = [&](bool bOk, const FString& What) { ++Checks; if (!bOk) { ++Bad; Lines.Add(TEXT("FAIL town remodel test: ") + What); } };
 if (!M || !M->Player || !M->Web || !M->World) { Lines.Add(TEXT("FAIL town remodel test: no world")); return false; }
 AS47Walker* Pl = M->Player.Get();
 const bool bCountyE = S47CountyMap::IsCountyE(M->Web->GetWorld());
 if (!bCountyE) Check(Asked().Num() == Ids().Num(), TEXT("all four buildings asked for"));
 for (const FString& Id : Asked()) { if (bCountyE && Id != TEXT("radio")) continue; const FBuilt* B = Find(Id); Check(B && B->bOn, FString::Printf(TEXT("%s asked for and does not stand: %s"), *Id, B ? *B->Why : TEXT("not read"))); }
 // ASYNC-TOWN-20261123: with the preload on, every asset Init loaded by name was on its list (one missing from the pack is on it too:
 // the list is what Init asks for, imported or not)
 if (PreVerdict.bRan)
  Check(PreVerdict.Missing == 0, FString::Printf(TEXT("async town: Init loaded %d assets by name, %d not on the preload list (the first: %s)"), PreVerdict.Noted, PreVerdict.Missing, *PreVerdict.FirstMissing));
 // The walker put down at a point of a floor: there, and on that floor.
 const auto Stands = [&](const FBuilt& BuiltB, double BX, double BY, double BZ, const FString& What)
 {
  const FPlan& P = BuiltB.Plan;
  const FVector At = PlanWorld(BuiltB, BX, BY, BZ);
  Pl->FloorY = At.Y; Pl->Place(At.X, At.Z, 0);
  Check(FMath::Abs(Pl->Pos.X - At.X) < .06 && FMath::Abs(Pl->Pos.Z - At.Z) < .06, FString::Printf(TEXT("%s %s: put down at %.2f %.2f the walker was pushed to %.2f %.2f (in a wall or furniture)"), *P.Id, *What, At.X, At.Z, Pl->Pos.X, Pl->Pos.Z));
  Check(FMath::Abs(Pl->FloorY - At.Y) < .03, FString::Printf(TEXT("%s %s: the floor under the feet is %.3f, the contract's is %.3f"), *P.Id, *What, Pl->FloorY, At.Y));
  Check(Pl->Walkable(Pl->Pos.X, Pl->Pos.Z), FString::Printf(TEXT("%s %s: not in a walk zone"), *P.Id, *What));
 };
 for (auto& Pair : Built)
 {
  FBuilt& B = Pair.Value;
  if (!B.bOn) continue;
  const FPlan& P = B.Plan;
  { TArray<FString> Fails; P.Check(Fails); Check(Fails.IsEmpty(), P.Id + TEXT(": the contract's own rules (every room reached from the main door, two ways out): ") + FString::Join(Fails, TEXT("; "))); }
  for (const FRoom& R : P.Rooms)
  {
   // A free point of the room: its middle, else the first clear point of a half-metre grid.
   double X = (R.R.X0 + R.R.X1) / 2, Y = (R.R.Y0 + R.R.Y1) / 2; bool bFree = !P.HeldAt(X, Y, R.Floor, .33);
   for (double GX = R.R.X0 + .5; !bFree && GX < R.R.X1 - .4; GX += .5) for (double GY = R.R.Y0 + .5; !bFree && GY < R.R.Y1 - .4; GY += .5) if (!P.HeldAt(GX, GY, R.Floor, .33)) { X = GX; Y = GY; bFree = true; }
   Check(bFree, FString::Printf(TEXT("%s room %s has no free point"), *P.Id, *R.Id));
   if (bFree) Stands(B, X, Y, R.Floor, TEXT("room ") + R.Id);
  }
  for (const FFlight& Fl : P.Flights)
   for (const double K : { .1, .3, .5, .7, .9 })
   {
    const double X = Fl.bAxisX ? FMath::Lerp(Fl.R.X0, Fl.R.X1, K) : (Fl.R.X0 + Fl.R.X1) / 2, Y = Fl.bAxisX ? (Fl.R.Y0 + Fl.R.Y1) / 2 : FMath::Lerp(Fl.R.Y0, Fl.R.Y1, K);
    Stands(B, X, Y, FMath::Lerp(Fl.Za, Fl.Zb, K), FString::Printf(TEXT("stair %s flight at %.0f%%"), *Fl.Stair, K * 100));
   }
  for (const FLanding& La : P.Landings) Stands(B, (La.R.X0 + La.R.X1) / 2, (La.R.Y0 + La.R.Y1) / 2, La.Z, TEXT("stair ") + La.Stair + TEXT(" landing"));
  // Under an upper floor the ground storey is still the ground storey: from the ground, in the middle of each upper room's rect.
  for (const FRoom& Up : P.Rooms)
   if (Up.Floor > 2)
    for (const FRoom& Under : P.Rooms)
     if (Under.Floor < .3 && Under.R.In((Up.R.X0 + Up.R.X1) / 2, (Up.R.Y0 + Up.R.Y1) / 2) && !P.HeldAt((Up.R.X0 + Up.R.X1) / 2, (Up.R.Y0 + Up.R.Y1) / 2, Under.Floor, .33))
      Stands(B, (Up.R.X0 + Up.R.X1) / 2, (Up.R.Y0 + Up.R.Y1) / 2, Under.Floor, TEXT("room ") + Under.Id + TEXT(" under ") + Up.Id);
  for (const FSpot& S : P.Spots)
  {
   const FRoom* R = P.Room(S.Room);
   if (R && !S.bSit) Stands(B, S.X, S.Y, R->Floor, (S.bNpc ? TEXT("NPC spot ") : TEXT("use spot ")) + S.Id);
  }
  // Each door with a leaf opens and shuts, its walk box with it (the player out of every doorway first).
  if (P.bStreetView) { const FVector Out = PlanWorld(B, P.StreetView.X, P.StreetView.Y, 0); Pl->Place(Out.X, Out.Z, 0); }
  const auto BoxOn = [&](const FString& ColliderId) { int32 N = 0, On = 0; for (const FS47Rect& C : M->Web->CollidersMutable(M->World->Area)) if (C.Id == ColliderId) { ++N; On += C.bEnabled ? 1 : 0; } return N == 1 ? On : -1; };
  for (int32 I = 0; I < B.Doors.Num(); ++I)
  {
   FDoorRt& Dr = B.Doors[I];
   const FDoor& Pd = P.Doors[Dr.Plan];
   if (Dr.Leaves.IsEmpty() || Pd.Locked()) continue;
   const FString Box = DoorCollider(B, Pd);
   bool bAll = true;
   for (int32 Turn = 0; Turn < 2; ++Turn)
   {
    if (I == B.Main) { const bool bTo = !S47CalicheAccess::IsOpen(P.D->Access); S47CalicheAccess::SetOpenQuietly(P.D->Access, bTo); PoseMainDoor(P.D->Access, bTo ? 1 : 0); bAll &= S47CalicheAccess::IsOpen(P.D->Access) == bTo && BoxOn(Box) == (bTo ? 0 : 1); }
    else { Dr.bOpen = !Dr.bOpen; SyncDoor(B, Dr); bAll &= BoxOn(Box) == (Dr.bOpen ? 0 : 1); }
    for (const TWeakObjectPtr<UStaticMeshComponent>& Leaf : Dr.Leaves) bAll &= Leaf.IsValid() && Leaf->GetStaticMesh() != nullptr;
   }
   Check(bAll, FString::Printf(TEXT("%s door %s: opening and shutting it does not switch exactly one walk box %s, or a leaf has no mesh"), *P.Id, *Pd.Id, *Box));
  }
  // The day's walk inside (S47TownDay): each NPC spot reached from its node in a straight clear line, each edge clear of walls.
  DayCheck(P, Check);
  Lines.Add(FString::Printf(TEXT("town remodel test: %s (contract %s): %d rooms, %d flights, %d landings, %d spots, %d doors tried"), *P.Id, *P.Revision, P.Rooms.Num(), P.Flights.Num(), P.Landings.Num(), P.Spots.Num(), B.Doors.Num()));
 }
 // LOOK-VOLUMES-20261123: each exposure box as its switch has it: on, a body, the engine finds its own middle in it (0 cm: the volume
 // draws there), the sky kept and no exposure bias; off, no body (as before). Its switch turned and turned back: the change follows.
 Update(M);
 for (FLookVolume V : LookVolumes(FVector::ZeroVector))
 {
  const FS47StationLook::FVolumeState Mid = [&] { FBuilt* B = Find(V.Building); FExposureRt* X = B ? B->Exposure.FindByPredicate([&V](const FExposureRt& E) { return E.Room == V.Room; }) : nullptr;
   return X ? FS47StationLook::StateOf(X->Pp.Get(), X->Box.Get(), X->Mid.Get(), V.Centre) : FS47StationLook::FVolumeState(); }();
  Check(V.bAlive == V.bWanted && (V.bAlive ? V.bBody && Mid.bEyeIn && V.SkyKeep >= 100 && !V.bBias : !V.bBody),
   FString::Printf(TEXT("%s's exposure box in %s (%s %d): drawn %d, a body %d, its middle found in it %d (%.0f cm), SkyKeep %.0f, exposure bias %d"),
    *V.Building, *V.Room, *V.Cvar, V.bWanted ? 1 : 0, V.bAlive ? 1 : 0, V.bBody ? 1 : 0, Mid.bEyeIn ? 1 : 0, Mid.Distance, V.SkyKeep, V.bBias ? 1 : 0));
  if (IConsoleVariable* Sw = V.Cvar.IsEmpty() ? nullptr : IConsoleManager::Get().FindConsoleVariable(*V.Cvar))
  {
   const int32 Was = Sw->GetInt();
   Sw->Set(Was ? 0 : 1, ECVF_SetByConsole); Update(M);
   const bool bTurned = LookVolumes(FVector::ZeroVector).ContainsByPredicate([&V, Was](const FLookVolume& O) { return O.Building == V.Building && O.Room == V.Room && O.bBody == (Was == 0) && O.bAlive == (Was == 0); });
   Sw->Set(Was, ECVF_SetByConsole); Update(M);
   const bool bBack = LookVolumes(FVector::ZeroVector).ContainsByPredicate([&V](const FLookVolume& O) { return O.Building == V.Building && O.Room == V.Room && O.bBody == V.bBody && O.bAlive == V.bAlive; });
   Check(bTurned && bBack, FString::Printf(TEXT("%s's exposure box in %s: %s turned to %d and back, its body follows (%d, %d)"), *V.Building, *V.Room, *V.Cvar, Was ? 0 : 1, bTurned ? 1 : 0, bBack ? 1 : 0));
  }
  Lines.Add(FString::Printf(TEXT("town remodel test: look volume %s %s %+.2f EV (gain %.3f, gamma %.3f): %s"), *V.Building, *V.Room, V.Ev, V.Gain, V.Gamma, V.bAlive ? TEXT("drawn") : TEXT("not drawn")));
 }
#if WITH_EDITOR
 // Separate from the 443 ordinary checks. Measure the existing driver in one synchronous
 // on/off/on cycle, restoring town power even if the dark sample fails.
 FString PilotCase;
 if (FParse::Value(FCommandLine::Get(), TEXT("-S47BoothPower="), PilotCase))
 {
  const auto Probe = [&]()
  {
   const TCHAR* Args = FCommandLine::Get();
   FString Profile;
   if (!FParse::Param(Args, TEXT("S47AccessAudit")) || !FParse::Param(Args, TEXT("S47TownLightAudit"))
       || !FParse::Param(Args, TEXT("unattended")) || !FParse::Param(Args, TEXT("game"))
       || !FParse::Value(Args, TEXT("UserDir="), Profile) || !Profile.StartsWith(TEXT("/tmp/s47-ed129-"))
       || Profile.Contains(TEXT("..")) || Profile.Mid(15).Contains(TEXT("/"))
       || M->World->Area != TEXT("diner") || LightMode() != 1 || S47CalicheAccess::TownLampLevel() != 1.) return false;
   const bool bMoved = PilotCase == TEXT("Moved");
   if (!bMoved && PilotCase != TEXT("Base") && PilotCase != TEXT("Edited")) return false;
   const double Nominal = PilotCase == TEXT("Base") ? 200. : 275.;
   const double Shift = bMoved ? 10. : 0.;
   const FBuilt* Cinema = FindOn(TEXT("cinema"));
   if (!Cinema || !M->Web->TownLevel.IsValid() || LightOwner.Pin() != M->Web->TownLevel) return false;
   const FLightRt* Rt = Cinema->Lights.FindByPredicate([Cinema](const FLightRt& R)
   {
    return Cinema->Plan.Lights.IsValidIndex(R.Plan) && Cinema->Plan.Lights[R.Plan].Id == TEXT("booth_pilot");
   });
   if (!Rt) return false;
   const FLight& Pilot = Cinema->Plan.Lights[Rt->Plan];
   const FName Tag(TEXT("S47TownLight_cinema_booth_pilot"));
   ULocalLightComponent* Initial = Rt->Light.Get();
   if (!Initial || Pilot.Lumens != Nominal || Pilot.On != TEXT("always") || Pilot.Room != TEXT("booth")
       || !Pilot.At.Equals(FVector(-8.2 + Shift / 100., -1.28, 3.92), .0001)) return false;
   // cinema.json 4.85 x 9.85 m, two 600 lm fixtures, _look.json booth target 1.6.
   const double Lit = Nominal * (2. * 1.6 * 4.85 * 9.85) / (1200. + Nominal);
   const auto Sample = [&](int32 Phase, bool bOn)
   {
    const ULocalLightComponent* C = Rt->Light.Get();
    if (!C || C != Initial || !C->IsRegistered() || !C->bAffectsWorld || !C->ComponentHasTag(Tag)
        || C->GetClass() != UPointLightComponent::StaticClass() || C->IntensityUnits != ELightUnits::Lumens
        || !IsValid(C->GetOwner()) || C->GetOwner()->GetRootComponent() != C || !C->GetOwner()->ActorHasTag(Tag)
        || C->GetOwner()->IsHidden() || C->bHiddenInGame || C->GetWorld() != M->Web->GetWorld()
        || !C->GetPathName().StartsWith(TEXT("/Game/Signal47/Maps/Caliche_Town.Caliche_Town:PersistentLevel."))) return false;
    const FVector At = C->GetComponentLocation();
    const double Power = S47CalicheAccess::TownLampLevel();
    UE_LOG(LogS47TownRemodel, Display, TEXT("S47 pilot %s phase=%d power=%.3f plan=%.2f base=%.6f component=%.6f visible=%d xyz=%.4f,%.4f,%.4f object=%s"),
     *PilotCase, Phase, Power, Pilot.Lumens, Rt->Base, C->Intensity, int32(C->IsVisible()), At.X, At.Y, At.Z, *C->GetPathName());
    const double Expected = bOn ? Lit : 0.;
    return Power == (bOn ? 1. : 0.) && Rt->K == Power && C->IsVisible() == bOn
        && At.Equals(FVector(797680. + Shift, 216328., 1282.7393), .001)
        && FMath::Abs(Rt->Base - Expected) < .001 && FMath::Abs(C->Intensity - Expected) < .001;
   };
   if (!Sample(0, true)) return false;
   S47CalicheAccess::SetLampLevel(0.); Update(M);
   const bool bDark = Sample(1, false);
   S47CalicheAccess::SetLampLevel(1.); Update(M);
   return Sample(2, true) && bDark;
  };
  if (!Probe()) { Lines.Add(TEXT("FAIL booth pilot power")); return false; }
  Lines.Add(TEXT("PASS booth pilot power ") + PilotCase);
 }
#endif
 Lines.Add(FString::Printf(TEXT("%s town remodel test: %d checks, %d failed"), Bad ? TEXT("FAIL") : TEXT("PASS"), Checks, Bad));
 return Bad == 0;
}

TArray<FLightCount> LightCounts()
{
 TArray<FLightCount> Out;
 for (const auto& Pair : Built)
 {
  if (!Pair.Value.bOn) continue;
  FLightCount& N = Out.AddDefaulted_GetRef(); N.Id = Pair.Key; N.Glows = Pair.Value.Glows.Num();
  for (const FLightRt& L : Pair.Value.Lights) if (const ULocalLightComponent* C = L.Light.Get(); C && C->IsVisible() && C->Intensity > 0) { ++N.Lit; N.Shadowed += C->CastShadows ? 1 : 0; }
 }
 return Out;
}

void PoseMainDoor(const FString& AccessId, double K)
{
 FBuilt* B = FindOn(AccessId);
 if (!B || !B->Doors.IsValidIndex(B->Main)) return;
 FDoorRt& Dr = B->Doors[B->Main];
 Dr.K = FMath::Clamp(K, 0., 1.); Dr.bOpen = Dr.K > .5;
 PoseDoor(*B, Dr);
}

TArray<FVector> PeekSpots(const FString& AccessId)
{
 TArray<FVector> Out;
 if (const FBuilt* B = FindOn(AccessId)) for (const FWindow& W : B->Plan.Windows) if (W.bPeek) Out.Add(PlanWorld(*B, W.PX, W.PY, 0));
 return Out;
}

bool FloorAt(double X, double Z, double RefY, double& OutY)
{
 bool bFirst = false;
 for (const auto& Pair : Built)
 {
  if (!Pair.Value.bOn) continue;
  for (const FFloorRt& F : Pair.Value.Floors)
  {
   if (X < F.MinX || X > F.MaxX || Z < F.MinZ || Z > F.MaxZ) continue;
   const double K = F.bAxisZ ? (Z - F.MinZ) / FMath::Max(F.MaxZ - F.MinZ, 1e-6) : (X - F.MinX) / FMath::Max(F.MaxX - F.MinX, 1e-6);
   const double Y = F.Y0 + (F.Y1 - F.Y0) * K;
   if (FMath::IsNaN(RefY) || Y <= RefY + 1.0) { OutY = Y; return true; }
   if (!bFirst) { OutY = Y; bFirst = true; }
  }
 }
 return bFirst;
}

bool Point(const FString& Building, const FString& PointId, FVector& Out, FVector* OutFace)
{
 const FBuilt* B = FindOn(Building);
 if (!B) return false;
 const FPlan& P = B->Plan;
 if (const FSpot* S = P.Spots.FindByPredicate([&](const FSpot& K) { return K.Id == PointId; }))
 {
  const FRoom* R = P.Room(S->Room);
  Out = PlanWorld(*B, S->X, S->Y, R ? R->Floor : 0);
  if (OutFace) *OutFace = PlanWorld(*B, S->Look.X, S->Look.Y, (R ? R->Floor : 0) + (S->bNpc ? 1.5 : S->Look.Z - (R ? R->Floor : 0)));
  return true;
 }
 if (const FAnchor* A = P.Anchors.FindByPredicate([&](const FAnchor& K) { return K.Id == PointId; }))
 {
  Out = PlanWorld(*B, A->At.X, A->At.Y, A->At.Z);
  if (OutFace) *OutFace = PlanWorld(*B, A->At.X + A->NX, A->At.Y + A->NY, A->At.Z);
  return true;
 }
 return false;
}

bool Anchor(const FString& Building, const FString& AnchorId, FVector& OutAt, FVector& OutNormal)
{
 const FBuilt* B = FindOn(Building);
 const FAnchor* A = B ? B->Plan.Anchors.FindByPredicate([&](const FAnchor& K) { return K.Id == AnchorId; }) : nullptr;
 if (!A) return false;
 OutAt = PlanWorld(*B, A->At.X, A->At.Y, A->At.Z);
 OutNormal = S47Three::ToThree(PlanDirUE(*B, FVector(A->NX, A->NY, 0)).GetSafeNormal() * 100.).GetSafeNormal();
 return true;
}

namespace
{
 // The day's nodes of one building, in its frame: each side of each door, and the middle of each room where it is free.
 struct FWalkNode { FString Id, Room; double X = 0, Y = 0, Floor = 0; };
 TArray<FWalkNode> WalkNodes(const FPlan& P)
 {
  TArray<FWalkNode> Out;
  for (const FDoor& Dr : P.Doors)
  {
   // The day is walked on the ground storey only: nobody is sent up a stair (their heights come from the ground storey's floor).
   if (Dr.Locked() || FMath::Abs(Dr.Floor) > .3) continue;
   FWalkNode Two[2]; bool bInA[2];
   const FRoom* A = P.Room(Dr.RoomA); const FRoom* Bm = P.Room(Dr.RoomB);
   for (int32 S = 0; S < 2; ++S)
   {
    FWalkNode& N = Two[S]; const double Side = S ? 1. : -1.; N.Floor = Dr.Floor;
    N.X = Dr.X + (Dr.bAxisX ? 0 : Side * .75); N.Y = Dr.Y + (Dr.bAxisX ? Side * .75 : 0);
    bInA[S] = A && A->R.In(N.X, N.Y, .2);
    N.Room = bInA[S] ? Dr.RoomA : Bm && Bm->R.In(N.X, N.Y, .2) ? Dr.RoomB : Dr.bExterior && !P.Foot.In(N.X, N.Y) ? Dr.RoomB : FString();
   }
   // "a" is the side in the door's first room (the inside of an exterior door); when the rooms' rects do not say, the side inside
   // the footprint, else the first: never the same name twice.
   const int32 SideA = bInA[0] != bInA[1] ? (bInA[0] ? 0 : 1) : Dr.bExterior && P.Foot.In(Two[1].X, Two[1].Y) && !P.Foot.In(Two[0].X, Two[0].Y) ? 1 : 0;
   for (int32 S = 0; S < 2; ++S) { Two[S].Id = FString::Printf(TEXT("%s:%s:%s"), *P.Id, *Dr.Id, S == SideA ? TEXT("a") : TEXT("b")); Out.Add(Two[S]); }
  }
  for (const FRoom& R : P.Rooms)
  {
   if (FMath::Abs(R.Floor) > .3) continue;
   FWalkNode N; N.Room = R.Id; N.Floor = R.Floor; N.X = (R.R.X0 + R.R.X1) / 2; N.Y = (R.R.Y0 + R.R.Y1) / 2; N.Id = FString::Printf(TEXT("%s:%s:mid"), *P.Id, *R.Id);
   if (P.Clear(N.X, N.Y, N.X, N.Y, N.Floor, .3)) Out.Add(N);
  }
  return Out;
 }
}

namespace
{
 void DayCheck(const FPlan& P, TFunctionRef<void(bool, const FString&)> Check)
 {
  const TArray<FWalkNode> Ns = WalkNodes(P);
  for (const FSpot& S : P.Spots)
  {
   if (!S.bNpc) continue;
   const FRoom* R = P.Room(S.Room);
   if (!R || FMath::Abs(R->Floor) > .3) continue;
   FDaySpot D;
   if (!DaySpot(P.Id, S.Id, D)) { Check(false, FString::Printf(TEXT("%s NPC spot %s: no node of the day's walk in its room %s"), *P.Id, *S.Id, *S.Room)); continue; }
   const FWalkNode* N = Ns.FindByPredicate([&D](const FWalkNode& K) { return K.Id == D.Via; });
   Check(N && P.Clear(N->X, N->Y, S.X, S.Y, R->Floor, 0), FString::Printf(TEXT("%s NPC spot %s: the last walk from %s is not clear (a wall or furniture across it)"), *P.Id, *S.Id, *D.Via));
  }
 }
}

bool DayGraph(const FString& Building, TArray<FDayNode>& Nodes, TArray<FDayEdge>& Edges, FString& MainIn)
{
 const FBuilt* B = FindOn(Building);
 if (!B) return false;
 const FPlan& P = B->Plan;
 const TArray<FWalkNode> Ns = WalkNodes(P);
 for (const FWalkNode& N : Ns) { const FVector W = PlanWorld(*B, N.X, N.Y, N.Floor); Nodes.Add({ N.Id, W.X, W.Z }); }
 // Through each door, and across each room where the straight walk is clear.
 for (const FDoor& Dr : P.Doors) if (!Dr.Locked()) Edges.Add({ FString::Printf(TEXT("%s:%s:a"), *P.Id, *Dr.Id), FString::Printf(TEXT("%s:%s:b"), *P.Id, *Dr.Id) });
 for (int32 I = 0; I < Ns.Num(); ++I)
  for (int32 J = I + 1; J < Ns.Num(); ++J)
   if (!Ns[I].Room.IsEmpty() && Ns[I].Room == Ns[J].Room && P.Room(Ns[I].Room) && P.Clear(Ns[I].X, Ns[I].Y, Ns[J].X, Ns[J].Y, Ns[I].Floor)) Edges.Add({ Ns[I].Id, Ns[J].Id });
 if (const FDoor* Dr = P.MainDoor()) MainIn = FString::Printf(TEXT("%s:%s:a"), *P.Id, *Dr->Id);
 return true;
}

bool DaySpot(const FString& Building, const FString& NpcSpot, FDaySpot& Out)
{
 const FBuilt* B = FindOn(Building);
 if (!B) return false;
 const FPlan& P = B->Plan;
 const FSpot* S = P.Spots.FindByPredicate([&](const FSpot& K) { return K.bNpc && K.Id == NpcSpot; });
 if (!S) return false;
 const FVector AtW = PlanWorld(*B, S->X, S->Y, 0);
 const FVector LookW = PlanWorld(*B, S->Look.X, S->Look.Y, 0);
 const double Yaw = FMath::Atan2(LookW.X - AtW.X, LookW.Z - AtW.Z);
 // A spot outside (the stoop, by the car, on a platform): where and facing only; the day keeps the way to it that it has.
 if (!P.Room(S->Room))
 {
  if (!S->Room.StartsWith(TEXT("outside")) && !S->Room.StartsWith(TEXT("platform:"))) return false;
  Out.X = AtW.X; Out.Z = AtW.Z; Out.bSit = S->bSit; Out.Yaw = Yaw; Out.Via.Reset();
  return true;
 }
 // (a spot on an upper floor is not the day's: the day's people keep to the ground storey, where their heights are right)
 if (FMath::Abs(P.Room(S->Room)->Floor) > .3) return false;
 Out.X = AtW.X; Out.Z = AtW.Z; Out.bSit = S->bSit;
 // The day's yaw: atan2(dx, dz) in three-space (east is a quarter turn); the frame's y is the world's -z.
 Out.Yaw = Yaw;
 const FRoom* R = P.Room(S->Room);
 double Best = 1e9, BestAny = 1e9; FString Any;
 for (const FWalkNode& N : WalkNodes(P))
 {
  if (N.Room != S->Room) continue;
  const double Dist = FMath::Sqrt(FMath::Square(N.X - S->X) + FMath::Square(N.Y - S->Y));
  if (Dist < BestAny) { BestAny = Dist; Any = N.Id; }
  // (a seated one ends in its chair: its last step is not held to the furniture's margin)
  if (Dist < Best && P.Clear(N.X, N.Y, S->X, S->Y, R ? R->Floor : 0, S->bSit ? 0 : .12)) { Best = Dist; Out.Via = N.Id; }
 }
 if (Out.Via.IsEmpty()) Out.Via = Any;
 return !Out.Via.IsEmpty();
}

void Save(const S47J::FObj& State)
{
 if (!State) return;
 S47J::FObj Doors = S47J::New();
 for (const auto& Pair : Built)
 {
  if (!Pair.Value.bOn) continue;
  for (int32 I = 0; I < Pair.Value.Doors.Num(); ++I)
   if (I != Pair.Value.Main && !Pair.Value.Doors[I].Leaves.IsEmpty()) S47J::Set(Doors, *(Pair.Key + TEXT(":") + Pair.Value.Plan.Doors[Pair.Value.Doors[I].Plan].Id), Pair.Value.Doors[I].bOpen);
 }
 S47J::Set(State, TEXT("townRemodelDoors"), Doors);
}

void Restore(const S47J::FObj& State)
{
 const S47J::FObj Doors = S47J::Obj(State, TEXT("townRemodelDoors"));
 for (auto& Pair : Built)
 {
  if (!Pair.Value.bOn) continue;
  for (int32 I = 0; I < Pair.Value.Doors.Num(); ++I)
  {
   FDoorRt& Dr = Pair.Value.Doors[I];
   const FDoor& Pd = Pair.Value.Plan.Doors[Dr.Plan];
   if (I == Pair.Value.Main || Dr.Leaves.IsEmpty() || Pd.Locked()) continue;
   // (an old save, or one made with the old building: as the contract starts it)
   Dr.bOpen = S47J::Bool(Doors, *(Pair.Key + TEXT(":") + Pd.Id), Pd.Start == TEXT("open"));
   SyncDoor(Pair.Value, Dr);
  }
  // (the hours again after a save is laid on: a closed house's exterior doors are shut whatever the save or the contract's start said)
  Pair.Value.bHoursKnown = false;
 }
}

// CALICHE-GROUND-20261112: the before/after pictures' views (F10 "Caliche ground (M6)"): from the street, and from the front and the
// back corner on the diagonal, each standing on the land (Feet.Y NaN), looking at the corner's foot a little over the floor.
TArray<FTourView> GroundViews(const FString& Building)
{
 TArray<FTourView> Out;
 const FBuilt* B = FindOn(Building);
 if (!B) return Out;
 const FPlan& P = B->Plan;
 const FBox4& F = P.Foot;
 const double FX = P.Front > 0 ? F.X1 : F.X0, BX = P.Front > 0 ? F.X0 : F.X1;
 const auto Add = [&](const TCHAR* Name, const FVector2D& At, const FVector& Look) { FTourView V; V.Name = P.Id + TEXT("-ground-") + Name; V.Feet = PlanWorld(*B, At.X, At.Y, 0); V.Feet.Y = std::numeric_limits<double>::quiet_NaN(); V.Look = Look; V.Hour = 11; Out.Add(V); };
 const FVector2D Street = P.bStreetView ? P.StreetView : FVector2D(FX + P.Front * 14, (F.Y0 + F.Y1) / 2);
 Add(TEXT("street"), Street, PlanWorld(*B, (F.X0 + F.X1) / 2, (F.Y0 + F.Y1) / 2, .6));
 Add(TEXT("front-corner"), FVector2D(FX + P.Front * 7, F.Y0 - 7), PlanWorld(*B, FX, F.Y0, .2));
 Add(TEXT("back-corner"), FVector2D(BX - P.Front * 7, F.Y1 + 7), PlanWorld(*B, BX, F.Y1, .2));
 return Out;
}

FString GroundReport(const FString& Building, bool& bOk)
{
 bOk = false;
 const FBuilt* B = FindOn(Building);
 US47Main* M = Main.Get();
 if (!B || !M || !M->Web) return FString::Printf(TEXT("%s does not stand"), *Building);
 const FPlan& P = B->Plan;
 const FBox4& F = P.Foot;
 // each corner of the footprint: how far the land lies under the floor (more than the skirt's 2 m: a corner in the air; under 0: the
 // land over the floor); each exterior door: the land 1 m out from it against its floor (under 0.05: the door is under the land)
 double Lo = 1e9, Hi = -1e9, DoorWorst = 1e9; FString Corners, Doors;
 const double BaseY = PlanBaseY(*B);
 for (const double X : { F.X0, F.X1 }) for (const double Y : { F.Y0, F.Y1 })
 {
  const double Under = BaseY - GroundAt(M->Web, P, X + (X > F.X0 ? .3 : -.3), Y + (Y > F.Y0 ? .3 : -.3));
  Lo = FMath::Min(Lo, Under); Hi = FMath::Max(Hi, Under); Corners += FString::Printf(TEXT(" %.2f"), Under);
 }
 for (const FDoor& Dr : P.Doors)
 {
  if (!Dr.bExterior) continue;
  const FVector2D N = Dr.bAxisX ? FVector2D(0, Dr.Y > (F.Y0 + F.Y1) / 2 ? 1 : -1) : FVector2D(Dr.X > (F.X0 + F.X1) / 2 ? 1 : -1, 0);
  // (past a platform the door opens onto: its own edge, then a metre)
  FVector2D At(Dr.X + N.X, Dr.Y + N.Y);
  for (const FPlatform& Pl : P.Platforms) if (Pl.R.In(Dr.X + N.X * .3, Dr.Y + N.Y * .3)) { At = N.X > 0 ? FVector2D(Pl.R.X1 + 1, Dr.Y) : N.X < 0 ? FVector2D(Pl.R.X0 - 1, Dr.Y) : N.Y > 0 ? FVector2D(Dr.X, Pl.R.Y1 + 1) : FVector2D(Dr.X, Pl.R.Y0 - 1); break; }
  const double Under = BaseY + Dr.Floor - GroundAt(M->Web, P, At.X, At.Y);
  DoorWorst = FMath::Min(DoorWorst, Under); Doors += FString::Printf(TEXT(" %s %.2f"), *Dr.Id, Under);
 }
 const TCHAR* Site = GroundPadSite(P.Id);
 // (SurfaceY only: the drawn mesh is what was baked, so a pad asked for and not baked, skipped or forced, is a FAIL)
 const bool bOn = Site && GroundPadsSet.Contains(Site), bSkipped = Site && GroundPadsSkipped.Contains(Site), bBaked = bOn && S47GroundEdits::Baked(Site);
 bOk = Hi <= 2.0 && Lo >= .05 && DoorWorst >= .05 && !bSkipped && (!bOn || bBaked);
 return FString::Printf(TEXT("%s: the land under the floor at the corners%s m, out from the doors%s m; pad %s"), *P.Id, *Corners, *Doors,
  bSkipped ? TEXT("asked for but not baked: skipped (FAIL)") : !bOn ? TEXT("off (s47.town.GroundFeedSheriff 0)") : bBaked ? TEXT("on, baked into the ground mesh") : TEXT("on but NOT in the ground mesh (forced; FAIL)"));
}

TArray<FTourView> TourViews()
{
 TArray<FTourView> Out;
 for (const FString& Id : Ids())
 {
  const FBuilt* B = FindOn(Id);
  if (!B) continue;
  const FPlan& P = B->Plan;
  const FVector Mid = PlanWorld(*B, (P.Foot.X0 + P.Foot.X1) / 2, (P.Foot.Y0 + P.Foot.Y1) / 2, P.Height * .4);
  const FDoor* Dr = P.MainDoor();
  TArray<FTourView> Day;
  const auto Outside = [&](const TCHAR* Name, const FVector2D& At, const FVector& Look) { FTourView V; V.Name = Id + TEXT("-") + Name; V.Feet = PlanWorld(*B, At.X, At.Y, 0); V.Feet.Y = std::numeric_limits<double>::quiet_NaN(); V.Look = Look; Day.Add(V); };
  if (P.bStreetView) Outside(TEXT("street"), P.StreetView, Mid);
  // Along the street from each side, and close at the door.
  Outside(TEXT("street-north"), FVector2D(P.Front * 9, P.Foot.Y1 + 9), Mid);
  Outside(TEXT("street-south"), FVector2D(P.Front * 9, P.Foot.Y0 - 9), Mid);
  if (Dr) Outside(TEXT("door"), FVector2D(Dr->X + P.Front * 4.5, Dr->Y + 1.2), PlanWorld(*B, Dr->X, Dr->Y, 1.4));
  if (P.bYardView) Outside(TEXT("yard"), P.YardView, Mid);
  for (const FRoom& R : P.Rooms)
  {
   // From a quarter in at one corner toward the far one, and back the other way: both ends of every room.
   const double W = R.R.X1 - R.R.X0, H = R.R.Y1 - R.R.Y0;
   for (const int32 Side : { 0, 1 })
   {
    FTourView V; V.Name = FString::Printf(TEXT("%s-room-%s-%s"), *Id, *R.Id, Side ? TEXT("b") : TEXT("a"));
    const double KX = Side ? .8 : .2, KY = Side ? .8 : .2;
    // (look2: a corner on an NPC's spot would stand inside whoever sits there (Earl at the console): a little further in)
    double FX = R.R.X0 + W * KX, FY = R.R.Y0 + H * KY;
    for (const double K2 : { .3, .38 })
     if (P.Spots.ContainsByPredicate([&](const FSpot& Sp) { return Sp.bNpc && FVector2D::Distance(FVector2D(Sp.X, Sp.Y), FVector2D(FX, FY)) < .6; }))
     { FX = R.R.X0 + W * (Side ? 1 - K2 : K2); FY = R.R.Y0 + H * (Side ? 1 - K2 : K2); }
    V.Feet = PlanWorld(*B, FX, FY, R.Floor);
    V.Look = PlanWorld(*B, R.R.X0 + W * (1 - KX), R.R.Y0 + H * (1 - KY), R.Floor + 1.3);
    Day.Add(V);
   }
  }
  // Each NPC spot from two metres in front of it (the way it faces), or from behind where that is in a wall: who sits or stands there.
  for (const FSpot& Sp : P.Spots)
  {
   const FRoom* R = Sp.bNpc ? P.Room(Sp.Room) : nullptr;
   if (!R) continue;
   FVector2D Dir(Sp.Look.X - Sp.X, Sp.Look.Y - Sp.Y); if (!Dir.Normalize()) Dir = FVector2D(1, 0);
   FVector2D At(Sp.X, Sp.Y);
   for (const FVector2D& Try : { Dir * 2., Dir * 1.4, FVector2D(-Dir.Y, Dir.X) * 1.6, FVector2D(Dir.Y, -Dir.X) * 1.6, Dir * -1.6 })
    if (R->R.In(Sp.X + Try.X, Sp.Y + Try.Y, -.3) && !P.HeldAt(Sp.X + Try.X, Sp.Y + Try.Y, R->Floor, .3)) { At += Try; break; }
   if (At.Equals(FVector2D(Sp.X, Sp.Y))) continue;
   FTourView V; V.Name = Id + TEXT("-npc-") + Sp.Id; V.Feet = PlanWorld(*B, At.X, At.Y, R->Floor); V.Look = PlanWorld(*B, Sp.X, Sp.Y, R->Floor + 1.0); Day.Add(V);
   // And from the street through the front windows, where the spot is in a front room: what a passer-by sees of who is there.
   // (look2: where the contract has a window that peeks at this spot, its peek_stand: the line to the chair goes through the glass)
   const FWindow* Peek = P.Windows.FindByPredicate([&](const FWindow& Wi) { return Wi.bPeek && Wi.PeekTarget == Sp.Id; });
   if (FMath::Abs(Sp.X) < 6 && R->Floor < .3) { FTourView S2; S2.Name = Id + TEXT("-npc-") + Sp.Id + TEXT("-fromstreet"); S2.Feet = PlanWorld(*B, P.Front * 5.5, Sp.Y + 1.2, 0);
    // (the contract's peek_stand: from the line through the window's middle the wall filled the picture, 19 Nov L3)
    if (Peek) S2.Feet = PlanWorld(*B, Peek->PX, Peek->PY, 0);
    S2.Feet.Y = std::numeric_limits<double>::quiet_NaN(); S2.Look = PlanWorld(*B, Sp.X, Sp.Y, R->Floor + 1.1); Day.Add(S2); }
  }
  for (const FView& Vw : P.Views) { FTourView V; V.Name = Id + TEXT("-view-") + Vw.Name; V.Feet = PlanWorld(*B, Vw.At.X, Vw.At.Y, FMath::Max(0., Vw.At.Z - 1.62)); if (!P.Foot.In(Vw.At.X, Vw.At.Y)) V.Feet.Y = std::numeric_limits<double>::quiet_NaN(); /* (outside: on the ground the game has there) */ V.Look = PlanWorld(*B, Vw.Look.X, Vw.Look.Y, Vw.Look.Z); Day.Add(V); }
  for (FTourView V : Day) { V.Hour = 12; V.Name += TEXT("-day"); Out.Add(V); }
 }
 // The night after every day view: the clock only goes forward.
 const int32 Days = Out.Num();
 for (int32 I = 0; I < Days; ++I) { FTourView V = Out[I]; V.Hour = 22; V.Name = V.Name.LeftChop(4) + TEXT("-night"); Out.Add(V); }
 // And at one in the morning: what only the small hours have (1420 AM on the air: the ON AIR lamps, Earl at the console).
 for (int32 I = 0; I < Days; ++I) { FTourView V = Out[I]; V.Hour = 1; V.Name = V.Name.LeftChop(4) + TEXT("-0100"); Out.Add(V); }
 return Out;
}

const TCHAR* LookVolumeCvar(const FString& Building)
{
 const TAutoConsoleVariable<int32>* Sw = PPSwitch(Building);
 return Sw == &CVarPPCinema ? TEXT("s47.look.PPCinema") : Sw == &CVarPPFeed ? TEXT("s47.look.PPFeed") : Sw == &CVarPPSheriff ? TEXT("s47.look.PPSheriff") : TEXT("");
}

TArray<FLookVolume> LookVolumes(const FVector& EyeUE)
{
 TArray<FLookVolume> Out;
 for (const auto& Pair : Built)
 {
  const FBuilt& B = Pair.Value;
  if (!B.bOn) continue;
  const TAutoConsoleVariable<int32>* Sw = PPSwitch(B.Plan.Id);
  for (const FExposureRt& X : B.Exposure)
  {
   FLookVolume V;
   V.Building = B.Plan.Id; V.Room = X.Room; V.Cvar = LookVolumeCvar(B.Plan.Id); V.Ev = X.Ev;
   const FTrim T = TrimOf(X.Ev);
   V.Gain = T.Gain; V.Gamma = T.Gamma;
   V.bWanted = Sw && Sw->GetValueOnGameThread() != 0;
   V.bAlive = X.Alive == 1;
   UPostProcessComponent* Pp = X.Pp.Get();
   const FS47StationLook::FVolumeState St = FS47StationLook::StateOf(Pp, X.Box.Get(), X.Mid.Get(), EyeUE);
   V.bBody = St.bBody; V.bEyeIn = St.bEyeIn; V.Distance = St.Distance; V.SkyKeep = St.SkyKeep;
   V.bBias = Pp && Pp->Settings.bOverride_AutoExposureBias;
   if (const UBoxComponent* Box = X.Box.Get()) V.Centre = Box->GetComponentLocation();
   Out.Add(V);
  }
 }
 return Out;
}

bool SelfTest(TArray<FString>& Lines)
{
 bool bAll = true;
 const auto Check = [&](bool bOk, const FString& What) { bAll &= bOk; Lines.Add(FString(bOk ? TEXT("PASS ") : TEXT("FAIL ")) + TEXT("town remodel: ") + What); };
 // look2: the flicker curves stay within 0..1 and are the same for the same time; the hooks hold a group down and spare "always".
 {
  bool bCurves = true;
  for (const TCHAR* C : { TEXT("tube"), TEXT("dying"), TEXT("neon") })
   for (double T = 0; T < 120; T += .37) { const double K = FlickerAt(C, T); bCurves &= K >= 0 && K <= 1.0001 && K == FlickerAt(C, T); }
  FBuilt Fake; Fake.Ov.Add(TEXT("room:hall")).Level = .25; Fake.BlackoutUntil = 10;
  const bool bHooks = FMath::IsNearlyEqual(GroupMul(Fake, TEXT("open"), TEXT("hall"), 20, 0), .25) && GroupMul(Fake, TEXT("open"), TEXT("foyer"), 20, 0) == 1
   && GroupMul(Fake, TEXT("open"), TEXT("foyer"), 5, 0) == 0 && GroupMul(Fake, TEXT("always"), TEXT("foyer"), 5, 0) == 1;
  Check(bCurves && bHooks, TEXT("look2: flicker curves in 0..1 and deterministic; a group's level, a blackout sparing the battery lamps"));
 }
 // LOOK-VOLUMES-20261123: each exposure in _look.json drawn as its trim (through M_StationLook's own HLSL, FS47Look86::Shade): black
 // stays black, white under the top and not dimmed past 0.85 (nothing blown, nothing crushed), the mid grey moved the EV's way by about
 // its 2.2nd root; the sky kept (SkyKeep); every building with an exposure has its switch, and each switch reads 0 or 1
 {
  int32 N = 0, Bad = 0; FString Worst;
  const TSharedPtr<FJsonObject> Ex = S47J::Obj(Look(), TEXT("exposure"));
  if (Ex.IsValid())
   for (const auto& Bld : Ex->Values)
   {
    const FString BKey(Bld.Key);
    const TSharedPtr<FJsonObject> Rooms = Bld.Value.IsValid() ? Bld.Value->AsObject() : nullptr;
    if (!Rooms.IsValid()) continue;
    for (const auto& Rm : Rooms->Values)
    {
     const FString RKey(Rm.Key);
     const double Ev = Rm.Value.IsValid() ? Rm.Value->AsNumber() : 0;
     const FTrim T = TrimOf(Ev);
     FS47Look86::FParams Pr; Pr.Gain = FVector(T.Gain); Pr.Gamma = FVector(T.Gamma);
     const double Black = FS47Look86::Shade(Pr, FVector::ZeroVector).GetMax(), White = FS47Look86::Shade(Pr, FVector::OneVector).GetMin(), Mid = FS47Look86::Shade(Pr, FVector(TrimMid)).X;
     const double Want = TrimMid * FMath::Pow(2.0, FMath::Clamp(Ev, -TrimMaxEv, TrimMaxEv) / 2.2);
     const bool bOk = Black <= 1.0 / 255 && White <= 1 && White >= .85 && FMath::Abs(Mid - Want) <= .02 && PPSwitch(BKey) != nullptr;
     ++N; if (!bOk) { ++Bad; if (Worst.IsEmpty()) Worst = FString::Printf(TEXT(" (not: %s %s %+.2f EV: black %.3f white %.3f mid %.3f for %.3f, switch %s)"), *BKey, *RKey, Ev, Black, White, Mid, Want, PPSwitch(BKey) ? TEXT("yes") : TEXT("none")); }
    }
   }
  bool bSwitches = true;
  for (const TAutoConsoleVariable<int32>* Sw : { &CVarPPCinema, &CVarPPFeed, &CVarPPSheriff }) { const int32 V = Sw->GetValueOnGameThread(); bSwitches &= V == 0 || V == 1; }
  Check(N > 0 && Bad == 0 && bSwitches && TrimSkyKeep >= 100, FString::Printf(TEXT("look volumes: %d exposures in _look.json drawn as trims (darker by a gain, lighter by a gamma: black kept, white not blown), SkyKeep %.0f (the star sky kept); s47.look.PPCinema %d, PPFeed %d, PPSheriff %d%s"),
   N, TrimSkyKeep, CVarPPCinema.GetValueOnGameThread(), CVarPPFeed.GetValueOnGameThread(), CVarPPSheriff.GetValueOnGameThread(), *Worst));
 }
 // ASYNC-TOWN-20261123: the preload's list, built from the contracts that are there (no world, nothing loaded, imported or not): each
 // building's parts first in its contract's order, its step and walk materials, the shared meshes and materials Stand loads by name;
 // each path once and valid, the same list twice; the switches. With no contract there is nothing to list and nothing fails.
 {
  TArray<FPreloadGroup> Groups, Again; TArray<FString> All, All2;
  BuildPreload(false, Groups, All); BuildPreload(false, Again, All2);
  int32 Contracts = 0, Sum = 0, Here = 0; FString Bad;
  for (const FString& Id : Asked())
  {
   FPlan P; FString Why; bool bMissing = false;
   if (!P.Load(Id, Why, bMissing)) continue;
   ++Contracts;
   const FPreloadGroup* G = Groups.FindByPredicate([&Id](const FPreloadGroup& K) { return K.Id == Id; });
   if (!G) { Bad = Id + TEXT(" has no share"); continue; }
   TArray<FString> Parts;
   for (const FPart& Pt : P.Parts) Parts.AddUnique(MeshPath(P, Pt.Name));
   for (int32 I = 0; I < Parts.Num() && Bad.IsEmpty(); ++I) if (!G->Paths.IsValidIndex(I) || G->Paths[I] != Parts[I]) Bad = FString::Printf(TEXT("%s's part %d is not %s"), *Id, I, *Parts[I]);
   TArray<FString> Want = { PathCube, PathLit, PathStain, PathDisc, PathPlane, PathAdd, PathTrim, FarmPath(FarmBand), FarmPath(FarmField) };
   for (const FLink& L : P.Links) for (const bool bCheek : { false, true }) Want.Add(WornPath(P, StepMaterial(P, L, bCheek)));
   if (Id == TEXT("cinema")) { Want.Add(PathPosterPlane); for (const auto& Pr : CinemaPrints) Want.Add(PosterPath(Pr[1])); }
   for (const FString& Wp : Want) if (!Wp.IsEmpty() && !All.Contains(Wp) && Bad.IsEmpty()) Bad = Id + TEXT(": ") + Wp + TEXT(" is not on the list");
  }
  TSet<FString> Seen;
  for (const FPreloadGroup& G : Groups)
   for (const FString& Pth : G.Paths)
   {
    ++Sum;
    if (!FPackageName::IsValidObjectPath(Pth) || Seen.Contains(Pth)) { if (Bad.IsEmpty()) Bad = Pth + TEXT(" is not a valid path or is there twice"); continue; }
    Seen.Add(Pth);
    Here += FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(Pth));
   }
  const bool bSame = All == All2 && Groups.Num() == Again.Num() && Sum == All.Num() && Groups.Num() == Contracts;
  const TCHAR* const Both = PreloadOff(true, 0, true);
  const bool bSwitch = !PreloadOff(false, 1, false) && PreloadOff(true, 1, false) && PreloadOff(false, 0, false) && PreloadOff(false, 1, true) && Both && FCString::Strcmp(Both, TEXT("-S47NoAsyncTown")) == 0;
  const bool bLine = PreloadLine(170, 3.256, .5) == TEXT("S47: async town: 170 packages preloaded in 3.26 s, Init waited 0.50 s");
  Check(Bad.IsEmpty() && bSame && bSwitch && bLine, FString::Printf(TEXT("async town: the preload list from %d contracts holds %d assets (%d of them imported here), each building's parts first in its contract's order, its step and walk materials and the shared ones, each once, the same twice; -S47NoAsyncTown or s47.startup.AsyncTown 0 (now %d) keep the old way%s"),
   Contracts, All.Num(), Here, CVarAsyncTown.GetValueOnGameThread(), Bad.IsEmpty() ? TEXT("") : *(TEXT(": ") + Bad)));
 }
 // LAG-STARTUP-20261126 (s47.startup.EarlyTownCheck): worker Load + Check matches synchronous Load + Check, BuildPreload reuses ready
 // results without draining them before Init, and mismatched-force / empty-cache fallbacks match identically (headless-safe).
 {
  TMap<FString, TFuture<TSharedPtr<FEarlyPlan>>> SavedEarly = MoveTemp(GEarlyPlans);
  const bool bSavedForce = bEarlyForce;
  GEarlyPlans.Reset();

  LaunchEarlyPlans(false);
  for (auto& Pair : GEarlyPlans) if (Pair.Value.IsValid()) Pair.Value.Wait();

  TArray<FPreloadGroup> EarlyGroups, SyncGroups;
  TArray<FString> EarlyAll, SyncAll;
  BuildPreload(false, EarlyGroups, EarlyAll);

  bool bEarlyParity = GEarlyPlans.Num() == Asked().Num();
  FString EarlyBad;
  if (!bEarlyParity) EarlyBad = TEXT("BuildPreload drained GEarlyPlans");

  for (const FString& PlanId : Asked())
  {
   const TSharedPtr<FEarlyPlan> Early = TakeEarlyPlan(PlanId, false);
   FPlan SyncPlan; FString SyncWhy; bool bSyncMissing = false;
   const bool bSyncLoaded = SyncPlan.Load(PlanId, SyncWhy, bSyncMissing, false);
   TArray<FString> SyncFails;
   if (bSyncLoaded) SyncPlan.Check(SyncFails);

   bool bMatch = Early.IsValid()
    && Early->bLoaded == bSyncLoaded
    && Early->bMissing == bSyncMissing
    && Early->Why == SyncWhy
    && Early->Fails == SyncFails;
   if (bMatch && bSyncLoaded)
   {
    bMatch = Early->Plan.Id == SyncPlan.Id
     && Early->Plan.Revision == SyncPlan.Revision
     && Early->Plan.bSide == SyncPlan.bSide
     && Early->Plan.Root.Equals(SyncPlan.Root, 1e-9)
     && Early->Plan.Front == SyncPlan.Front
     && Early->Plan.Height == SyncPlan.Height
     && Early->Plan.Parts.Num() == SyncPlan.Parts.Num()
     && Early->Plan.Rooms.Num() == SyncPlan.Rooms.Num()
     && Early->Plan.Doors.Num() == SyncPlan.Doors.Num()
     && Early->Plan.Walls.Num() == SyncPlan.Walls.Num()
     && Early->Plan.Furniture.Num() == SyncPlan.Furniture.Num()
     && Early->Plan.Lights.Num() == SyncPlan.Lights.Num()
     && Early->Plan.Spots.Num() == SyncPlan.Spots.Num()
     && Early->Plan.Anchors.Num() == SyncPlan.Anchors.Num()
     && Early->Plan.Links.Num() == SyncPlan.Links.Num()
     && Early->Plan.Routes.Num() == SyncPlan.Routes.Num();
    for (int32 PartIdx = 0; bMatch && PartIdx < SyncPlan.Parts.Num(); ++PartIdx)
    {
     const FPart& Ep = Early->Plan.Parts[PartIdx];
     const FPart& Sp = SyncPlan.Parts[PartIdx];
     bMatch = Ep.Name == Sp.Name && Ep.Role == Sp.Role && Ep.Materials == Sp.Materials;
    }
   }
   if (!bMatch)
   {
    bEarlyParity = false;
    if (EarlyBad.IsEmpty()) EarlyBad = PlanId + TEXT(" worker plan/check parity mismatch");
   }
  }

  // Empty GEarlyPlans -> synchronous fallback in BuildPreload and TakeEarlyPlan.
  const bool bDrained = GEarlyPlans.IsEmpty();
  BuildPreload(false, SyncGroups, SyncAll);
  bool bPreloadParity = bDrained && EarlyAll == SyncAll && EarlyGroups.Num() == SyncGroups.Num();
  for (int32 GroupIdx = 0; bPreloadParity && GroupIdx < SyncGroups.Num(); ++GroupIdx)
   bPreloadParity = EarlyGroups[GroupIdx].Id == SyncGroups[GroupIdx].Id && EarlyGroups[GroupIdx].Paths == SyncGroups[GroupIdx].Paths;
  if (!bPreloadParity && EarlyBad.IsEmpty()) EarlyBad = TEXT("BuildPreload ready/fallback mismatch");

  // Mismatched bForce falls back to nullptr and cleanly waits/resets remaining worker futures.
  bool bForceFallbackOk = true;
  if (!Ids().IsEmpty())
  {
   LaunchEarlyPlans(false);
   bForceFallbackOk = !TakeEarlyPlan(Ids()[0], true).IsValid();
   WaitAndResetEarlyPlans();
  }
  if (!bForceFallbackOk && EarlyBad.IsEmpty()) EarlyBad = TEXT("mismatched bForce did not fall back");

  GEarlyPlans = MoveTemp(SavedEarly);
  bEarlyForce = bSavedForce;
  const int32 EarlySwitch = CVarEarlyTownCheck.GetValueOnGameThread();
  const bool bEarlySwitchOk = EarlySwitch == 0 || EarlySwitch == 1;
  Check(bEarlyParity && bPreloadParity && bForceFallbackOk && bEarlySwitchOk,
   FString::Printf(TEXT("early town check: worker Load+Check matches synchronous Load+Check for %d buildings, BuildPreload ready/fallback parity, bForce mismatch fallback; s47.startup.EarlyTownCheck %d%s"),
    Asked().Num(), EarlySwitch, EarlyBad.IsEmpty() ? TEXT("") : *(TEXT(": ") + EarlyBad)));
 }
 // The decided frames agree with what the old town has there: each new facade on the old front wall's line.
 for (const FString& Id : Ids())
 {
  const FDecided* D = Decided(Id);
  if (!D) { Check(false, Id + TEXT(": not in the decided table")); continue; }
  const double Facade = D->Root.X, OldFront = D->Front > 0 ? D->OldX1 : D->OldX0;
  Check(FMath::Abs(Facade - OldFront) < .01 && D->Foot.Ok() && (D->Front > 0 ? D->Foot.X1 == 0 : D->Foot.X0 == 0),
   FString::Printf(TEXT("%s: the facade stays on the old front wall's line (x %.2f), the footprint behind it"), *Id, Facade));
  // Inside the town's fence (road x -42 to 48, z 2018 to 2300: S47CalicheNewHomes) with two metres to walk round the back.
  const double X0 = D->Root.X + D->Foot.X0 - 8000, X1 = D->Root.X + D->Foot.X1 - 8000, Z0 = D->Root.Z - D->Foot.Y1, Z1 = D->Root.Z - D->Foot.Y0;
  Check(X0 >= -42 + 2 && X1 <= 48 - 2 && Z0 >= 2018 + 2 && Z1 <= 2300 - 2, FString::Printf(TEXT("%s: inside the town's fence with two metres round it (road x %.1f to %.1f, z %.1f to %.1f)"), *Id, X0, X1, Z0, Z1));
 }
 // Each contract that is there, through the rules. None yet is no failure.
 for (const FString& Id : Ids())
 {
  FPlan P; FString Why; bool bMissing = false;
  if (!P.Load(Id, Why, bMissing))
  {
   if (bMissing) Lines.Add(FString::Printf(TEXT("SKIP town remodel: %s has no contract yet (Config/TownRemodel/%s.json)"), *Id, *Id));
   else Check(false, Id + TEXT(": ") + Why);
   continue;
  }
  TArray<FString> Fails; P.Check(Fails);
  Check(Fails.IsEmpty(), FString::Printf(TEXT("%s contract %s: %d rooms, %d doors, %d walls, %d furniture; every room reached, two ways out, main door and each inner door blocked in turn%s"),
   *Id, *P.Revision, P.Rooms.Num(), P.Doors.Num(), P.Walls.Num(), P.Furniture.Num(), Fails.IsEmpty() ? TEXT("") : *(TEXT(": ") + FString::Join(Fails, TEXT("; ")))));
  // The day's paths inside it: every NPC spot has a clear last step from a node of its room.
  if (Fails.IsEmpty())
  {
   const TArray<FWalkNode> Ns = WalkNodes(P);
   int32 Lost = 0; FString First;
   for (const FSpot& S : P.Spots)
   {
    // (the day's people keep to the ground storey: a spot upstairs, the Plaza's projectionist, is not walked to by the day)
    if (!S.bNpc || !P.Room(S.Room) || FMath::Abs(P.Room(S.Room)->Floor) > .3) continue;
    bool bWay = false;
    for (const FWalkNode& N : Ns) bWay |= N.Room == S.Room && P.Clear(N.X, N.Y, S.X, S.Y, P.Room(S.Room)->Floor, S.bSit ? 0 : .12);
    if (!bWay) { ++Lost; if (First.IsEmpty()) First = S.Id; }
   }
   Check(Lost == 0, FString::Printf(TEXT("%s: every NPC spot has a straight last step from a door of its room or its middle%s"), *Id, Lost ? *(TEXT(" (not: ") + First + TEXT(")")) : TEXT("")));
  }
 }
 // In this world: what was asked for against what stands.
 for (const auto& Pair : Built)
 {
  const FBuilt& B = Pair.Value;
  if (B.bOn)
  {
   FAccessRoom R; FVector Mid, Normal;
   const bool bRoom = AccessRoom(Pair.Key, R) && S47CalicheAccess::HasDoor(R.Id) && S47CalicheAccess::DoorAt(R.Id, Mid, Normal);
   double Y = 0;
   const FDoor* Dr = B.Plan.MainDoor();
   const FVector Probe = Dr ? PlanWorld(B, Dr->X - B.Plan.Front * .8, Dr->Y, Dr->Floor) : FVector::ZeroVector;
   const bool bFloor = Dr && FloorAt(Probe.X, Probe.Z, PlanBaseY(B), Y) && FMath::Abs(Y - Probe.Y) < .01;
   Check(bRoom && bFloor, FString::Printf(TEXT("%s stands: its room and main door answer in S47CalicheAccess as %s, its floor is under the feet inside the door"), *Pair.Key, B.Plan.D->Access));
  }
  else Lines.Add(FString::Printf(TEXT("SKIP town remodel: %s does not stand (%s)"), *Pair.Key, *B.Why));
 }
 // LOOK-VOLUMES-20261123, in this world: each exposure box given its body and the sky kept while its switch is on, none (as before) at 0
 // (Update gives it the next frame: a box not yet given is skipped)
 for (const FLookVolume& V : LookVolumes(FVector::ZeroVector))
 {
  const FBuilt* B = Find(V.Building);
  const FExposureRt* X = B ? B->Exposure.FindByPredicate([&V](const FExposureRt& E) { return E.Room == V.Room; }) : nullptr;
  if (!X || X->Alive < 0) { Lines.Add(FString::Printf(TEXT("SKIP town remodel: %s's exposure box in %s not given its body yet"), *V.Building, *V.Room)); continue; }
  Check(V.bAlive ? V.bBody && V.SkyKeep >= 100 && !V.bBias : !V.bBody, FString::Printf(TEXT("look volumes: %s's exposure box in %s %s (%s %d): %s a body, SkyKeep %.0f, %s"),
   *V.Building, *V.Room, V.bAlive ? TEXT("drawn") : TEXT("not drawn, as before"), *V.Cvar, V.bWanted ? 1 : 0, V.bBody ? TEXT("has") : TEXT("has no"), V.SkyKeep, V.bBias ? TEXT("an exposure bias") : TEXT("no exposure bias")));
 }
 // TOWN-REMODEL-20261112: front walk slab continuity, non-overlapping kerb/slab X ranges, recessed joint backing, 0 NaNs
 {
  const auto FiniteVec = [](const FVector& Vec) { return FMath::IsFinite(Vec.X) && FMath::IsFinite(Vec.Y) && FMath::IsFinite(Vec.Z); };
  const auto RadioLand = [](double SX, double SY, double& OutSurf, double& OutGrnd)
  {
   const double Base = -.22 + (SY + 7.3) * .006 + (SX + 2.7) * .004;
   const double Hump = FMath::Max(0., .06 - FMath::Abs(SY - 1.2) * .08);
   OutGrnd = Base;
   OutSurf = Base + Hump;
  };
  const FFrontWalkLayout Radio = BuildFrontWalkLayout(-2.7, 0.0, -1.0, -7.3, 7.3, 2.5, .05, .03, RadioLand);
  bool bRadioOk = Radio.bValid && Radio.Slabs.Num() == 6 && Radio.Joints.Num() == 5 && Radio.NodeTop.Num() == 7
   && FMath::IsNearlyEqual(Radio.SlabW + Radio.KerbW, 2.7, 1e-9);
  for (int32 I = 0; I < Radio.Slabs.Num(); ++I)
  {
   const FFrontWalkSlab& Sb = Radio.Slabs[I];
   bRadioOk &= FiniteVec(Sb.SlabCenter) && FiniteVec(Sb.SlabSize) && FiniteVec(Sb.KerbCenter) && FiniteVec(Sb.KerbSize) && FMath::IsFinite(Sb.RollDeg);
   const double SlabMinX = Sb.SlabCenter.X - Sb.SlabSize.X * .5;
   const double KerbMaxX = Sb.KerbCenter.X + Sb.KerbSize.X * .5;
   bRadioOk &= KerbMaxX <= SlabMinX + 1e-9;
   if (I + 1 < Radio.Slabs.Num())
   {
    bRadioOk &= FMath::IsNearlyEqual(Sb.TopB, Radio.Slabs[I + 1].TopA, 1e-9);
    bRadioOk &= FMath::IsNearlyEqual(Sb.TopB, Radio.Joints[I].Top, 1e-9);
   }
   for (const double T : { 0., .25, .5, .75, 1. })
   {
    const double SY = FMath::Lerp(Sb.Y0, Sb.Y1, T);
    double MaxS = -1e9;
    for (const double SX : { -2.7, -1.35, 0.0 }) { double Sf = 0., Gr = 0.; RadioLand(SX, SY, Sf, Gr); MaxS = FMath::Max(MaxS, Sf); }
    bRadioOk &= FMath::Lerp(Sb.TopA, Sb.TopB, T) >= MaxS + .05 - 1e-9;
   }
  }
  for (const FFrontWalkJoint& Jt : Radio.Joints)
  {
   bRadioOk &= FiniteVec(Jt.SlabCenter) && FiniteVec(Jt.SlabSize) && FiniteVec(Jt.KerbCenter) && FiniteVec(Jt.KerbSize);
   const double ActualSlabTop = Jt.SlabCenter.Z + Jt.SlabSize.Y * .5;
   const double ActualKerbTop = Jt.KerbCenter.Z + Jt.KerbSize.Y * .5;
   bRadioOk &= Jt.SlabSize.Z >= .018 && Jt.JointTop <= Jt.Top - .005 && ActualSlabTop <= Jt.Top - .005
    && ActualKerbTop <= Jt.Top + .03 - .005 && Jt.SlabSize.X < Radio.SlabW && Jt.bHasKerbStrip;
  }

  const FFrontWalkLayout Cinema = BuildFrontWalkLayout(0.0, 4.2, 1.0, -10.3, 10.3, 2.5, .05, .03,
   [](double, double SY, double& OutSurf, double& OutGrnd) { OutSurf = OutGrnd = -.30 - (SY + 10.3) * .03; });
  bool bCinemaOk = Cinema.bValid && Cinema.Slabs.Num() == 8 && Cinema.Joints.Num() == 7;
  for (int32 I = 0; I < Cinema.Slabs.Num(); ++I)
  {
   const FFrontWalkSlab& Sb = Cinema.Slabs[I];
   bCinemaOk &= FiniteVec(Sb.SlabCenter) && FiniteVec(Sb.SlabSize) && Sb.RollDeg < -1.0;
   const double SlabMaxX = Sb.SlabCenter.X + Sb.SlabSize.X * .5;
   const double KerbMinX = Sb.KerbCenter.X - Sb.KerbSize.X * .5;
   bCinemaOk &= SlabMaxX <= KerbMinX + 1e-9;
   if (I + 1 < Cinema.Slabs.Num()) bCinemaOk &= FMath::IsNearlyEqual(Sb.TopB, Cinema.Slabs[I + 1].TopA, 1e-9);
  }

  const FFrontWalkLayout Feed = BuildFrontWalkLayout(0.0, 3.6, 1.0, -12.3, 4.3, 2.5, -.03, 0.0,
   [](double, double, double& OutSurf, double& OutGrnd) { OutSurf = OutGrnd = -.34; });
  bool bFeedOk = Feed.bValid && Feed.Slabs.Num() == 7 && Feed.Joints.Num() == 6;
  for (const FFrontWalkSlab& Sb : Feed.Slabs)
  {
   bFeedOk &= FMath::Abs(Sb.RollDeg) < 1e-9 && FMath::IsNearlyEqual(Sb.TopA, -.37, 1e-9)
    && (Sb.SlabCenter.X + Sb.SlabSize.X * .5) <= (Sb.KerbCenter.X - Sb.KerbSize.X * .5) + 1e-9;
  }
  for (const FFrontWalkJoint& Jt : Feed.Joints)
  {
   const double ActualSlabTop = Jt.SlabCenter.Z + Jt.SlabSize.Y * .5;
   bFeedOk &= !Jt.bHasKerbStrip && Jt.SlabSize.Y >= .20 - 1e-9 && ActualSlabTop <= Jt.Top - .005;
  }

  const FFrontWalkLayout Single = BuildFrontWalkLayout(-1.5, 0.0, -1.0, -1.0, 1.0, 2.5, .05, .03,
   [](double, double, double& OutSurf, double& OutGrnd) { OutSurf = OutGrnd = -.2; });
  const bool bSingleOk = Single.bValid && Single.Slabs.Num() == 1 && Single.Joints.IsEmpty()
   && FMath::IsNearlyEqual(Single.Slabs[0].SlabLen, Single.Slabs[0].SlopeLen, 1e-9);

  Check(bRadioOk && bCinemaOk && bFeedOk && bSingleOk,
   TEXT("front walk slabs: continuous joint elevations across unpadded slopes (radio, cinema), non-overlapping kerb/slab X ranges, recessed joint backing strips, flat pad with zero kerb up (feed), and single-slab edge case"));
 }
 // perf-b17a + perf-b18a: per-light 3D interior shadow gating (room match + 1 m XY margin / [-0.5, +0.5] Z slab, 5.5/7.0 m 3D cross-room proximity from eye Bz + 1.5 m, 8.0/10.5 m missing-room fallback)
 {
  FPlan ShadowPlan;
  FRoom Foyer; Foyer.Id = TEXT("foyer"); Foyer.R = { 0., 2., 0., 2. };
  FRoom Hall; Hall.Id = TEXT("hall"); Hall.R = { 12., 35., 0., 16. };
  FRoom Booth; Booth.Id = TEXT("booth"); Booth.R = { -8.925, -4.075, -4.925, 4.925 }; Booth.Floor = 3.0; Booth.Ceiling = 5.7;
  FRoom StairS; StairS.Id = TEXT("stair_s"); StairS.R = { -9.875, -4.075, -9.7, -5.075 }; StairS.Floor = 0.0; StairS.Ceiling = 5.7;
  FRoom CinemaHall; CinemaHall.Id = TEXT("cinema_hall"); CinemaHall.R = { -20.875, -10.125, -7.375, 7.375 }; CinemaHall.Floor = 0.0; CinemaHall.Ceiling = 6.6;
  FRoom BadCeil; BadCeil.Id = TEXT("bad_ceil"); BadCeil.R = { 40., 50., 0., 4. }; BadCeil.Floor = 3.0; BadCeil.Ceiling = 3.0;
  ShadowPlan.Rooms = { Foyer, Hall, Booth, StairS, CinemaHall, BadCeil };

  FLight FoyerLight; FoyerLight.Id = TEXT("l_foyer"); FoyerLight.Room = TEXT("foyer"); FoyerLight.At = FVector(1., 1., 1.5); FoyerLight.Reach = 4.0;
  FLight HallLight; HallLight.Id = TEXT("l_hall"); HallLight.Room = TEXT("hall"); HallLight.At = FVector(34., 8., 1.5); HallLight.Reach = 12.0;
  FLight UnlistedLight; UnlistedLight.Id = TEXT("l_unlisted"); UnlistedLight.Room = TEXT("unlisted"); UnlistedLight.At = FVector(0., 0., 1.5); UnlistedLight.Reach = 6.0;
  FLight BoothLight; BoothLight.Id = TEXT("booth_2"); BoothLight.Room = TEXT("booth"); BoothLight.At = FVector(-6.3, 2.5, 5.5); BoothLight.Reach = 6.0;
  FLight StairUpLight; StairUpLight.Id = TEXT("stair_s_up"); StairUpLight.Room = TEXT("stair_s"); StairUpLight.At = FVector(-6.6, -7.4, 5.5); StairUpLight.Reach = 6.0;
  FLight HighHallLight; HighHallLight.Id = TEXT("hall_1_high"); HighHallLight.Room = TEXT("cinema_hall"); HighHallLight.At = FVector(-13.0, -3.7, 7.0); HighHallLight.Reach = 8.0;
  FLight BadCeilLight; BadCeilLight.Id = TEXT("l_bad_ceil"); BadCeilLight.Room = TEXT("bad_ceil"); BadCeilLight.At = FVector(49., 2., 5.5); BadCeilLight.Reach = 4.0;

  // Same room (+1.0 m XY margin, within floor/ceiling slab): stays true even far beyond 7.0 m; turns false outside margin when beyond 7.0 m.
  const bool bRoomFar = InteriorLightShouldCastShadow(ShadowPlan, HallLight, 12.5, 8.0, 0.0, false)
   && InteriorLightShouldCastShadow(ShadowPlan, HallLight, 11.0, 8.0, 0.0, false)
   && !InteriorLightShouldCastShadow(ShadowPlan, HallLight, 10.9, 8.0, 0.0, true);
  // Different room (outside foyer's +1.0 m margin): enables <= 5.5 m, refuses 6.5 m when inactive, keeps 6.5 m (< 7.0 m) when active, off past 7.0 m.
  const bool bCrossRoom = InteriorLightShouldCastShadow(ShadowPlan, FoyerLight, 1.0 + 5.4, 1.0, 0.0, false)
   && InteriorLightShouldCastShadow(ShadowPlan, FoyerLight, 1.0 + 5.5, 1.0, 0.0, false)
   && !InteriorLightShouldCastShadow(ShadowPlan, FoyerLight, 1.0 + 6.5, 1.0, 0.0, false)
   && InteriorLightShouldCastShadow(ShadowPlan, FoyerLight, 1.0 + 6.5, 1.0, 0.0, true)
   && !InteriorLightShouldCastShadow(ShadowPlan, FoyerLight, 1.0 + 7.1, 1.0, 0.0, true)
   && !InteriorLightShouldCastShadow(ShadowPlan, HallLight, 34.0, 8.0 + 13.9, 0.0, false)
   && !InteriorLightShouldCastShadow(ShadowPlan, HallLight, 34.0, 8.0 + 13.9, 0.0, true);
  // Missing room (R == nullptr): enables <= 8.0 m, keeps up to 10.5 m hysteresis, turns off past 10.5 m.
  const bool bMissingRoom = InteriorLightShouldCastShadow(ShadowPlan, UnlistedLight, 7.9, 0.0, 0.0, false)
   && InteriorLightShouldCastShadow(ShadowPlan, UnlistedLight, 8.0, 0.0, 0.0, false)
   && !InteriorLightShouldCastShadow(ShadowPlan, UnlistedLight, 9.0, 0.0, 0.0, false)
   && InteriorLightShouldCastShadow(ShadowPlan, UnlistedLight, 9.0, 0.0, 0.0, true)
   && InteriorLightShouldCastShadow(ShadowPlan, UnlistedLight, 10.5, 0.0, 0.0, true)
   && !InteriorLightShouldCastShadow(ShadowPlan, UnlistedLight, 10.6, 0.0, 0.0, true);
  // Upstairs 3D room containment (booth floor 3.0..5.7): rejected downstairs at Bz=0.0 even inside XY rect; accepted upstairs at Bz=3.0 (and Ceiling<=Floor fallback).
  const bool bVerticalRoom = !InteriorLightShouldCastShadow(ShadowPlan, BoothLight, -7.960, -2.955, 0.0, false)
   && InteriorLightShouldCastShadow(ShadowPlan, BoothLight, -7.960, -2.955, 3.0, false)
   && !InteriorLightShouldCastShadow(ShadowPlan, BadCeilLight, 41.0, 2.0, 0.0, true)
   && InteriorLightShouldCastShadow(ShadowPlan, BadCeilLight, 41.0, 2.0, 3.0, false);
  // 3D diagonal distance (eye Bz + 1.5 m): stair_s_up (d2d=4.65 m, d3d=6.13 m) rejected when inactive, HighHallLight (d2d=5.10 m, d3d=7.50 m > 7.0 m) rejected even when active.
  const bool bDiagonal3D = !InteriorLightShouldCastShadow(ShadowPlan, StairUpLight, -7.960, -2.955, 0.0, false)
   && !InteriorLightShouldCastShadow(ShadowPlan, HighHallLight, -7.960, -2.955, 0.0, false)
   && !InteriorLightShouldCastShadow(ShadowPlan, HighHallLight, -7.960, -2.955, 0.0, true);

  Check(bRoomFar && bCrossRoom && bMissingRoom && bVerticalRoom && bDiagonal3D,
   TEXT("interior shadow gating: 3D room +1.0 m XY / [-0.5,+0.5] Z slab, 5.5/7.0 m 3D cross-room proximity, 8.0/10.5 m missing-room fallback, upstairs containment, and 3D diagonal rejection"));
 }
 // ShadowRank-aware per-building interior shadow budget and indoor distant-outside* suppression
 {
  const auto MakeLight = [](const TCHAR* Id, const TCHAR* Room, const FVector& At, int32 Rank)
  {
   FLight L; L.Id = Id; L.Room = Room; L.At = At; L.Reach = 8.0; L.bShadow = true; L.ShadowRank = Rank;
   return L;
  };
  const auto MakePlan = [&]()
  {
   FPlan P; P.Foot = { -24., 0., -10., 10. };
   FRoom Foyer; Foyer.Id = TEXT("foyer"); Foyer.R = { -9.875, -0.3, -4.925, 4.925 }; Foyer.Floor = 0.0; Foyer.Ceiling = 2.75;
   FRoom Hall; Hall.Id = TEXT("hall"); Hall.R = { -20.875, -10.125, -7.375, 7.375 }; Hall.Floor = 0.0; Hall.Ceiling = 6.6;
   FRoom Wc; Wc.Id = TEXT("wc"); Wc.R = { -9.875, -6.0, -9.5, -5.1 }; Wc.Floor = 0.0; Wc.Ceiling = 2.75;
   FRoom Stair; Stair.Id = TEXT("stair"); Stair.R = { -9.875, -6.0, 5.1, 9.5 }; Stair.Floor = 0.0; Stair.Ceiling = 2.75;
   P.Rooms = { Foyer, Hall, Wc, Stair };
   return P;
  };
  const FPlan P = MakePlan();
  const bool bInsideOk = IsPlayerInsidePlan(P, -5.0, 0.0, 0.0)
   && IsPlayerInsidePlan(P, -10.0, 0.0, 0.0)
   && !IsPlayerInsidePlan(P, 0.5, 0.0, 0.0)
   && !IsPlayerInsidePlan(P, -5.0, 0.0, 3.5);
  const bool bOutsideOk = OutsideShadowsShouldCast(4.0, 50.0, false, false)
   && OutsideShadowsShouldCast(4.0, 80.0, false, false)
   && !OutsideShadowsShouldCast(4.0, 81.0, false, true)
   && OutsideShadowsShouldCast(4.0, 0.0, false, false)
   && OutsideShadowsShouldCast(4.0, 15.0, true, false)
   && !OutsideShadowsShouldCast(4.0, 17.0, true, false)
   && OutsideShadowsShouldCast(4.0, 17.0, true, true)
   && !OutsideShadowsShouldCast(4.0, 33.0, true, true)
   && !OutsideShadowsShouldCast(4.0, 50.0, true, true)
   && OutsideShadowsShouldCast(0.0, 50.0, true, false);

  // Same-room ShadowRank=0 stays shadowed over closer ShadowRank=1 lights; same-room beats cross-room rank 0.
  FPlan RankPlan = MakePlan();
  RankPlan.Lights = {
   MakeLight(TEXT("foyer_1"), TEXT("foyer"), FVector(-1.9, 0.0, 2.5), 0),
   MakeLight(TEXT("foyer_2"), TEXT("foyer"), FVector(-5.0, 0.0, 2.5), 1),
   MakeLight(TEXT("foyer_3"), TEXT("foyer"), FVector(-7.0, 0.0, 2.5), 1),
   MakeLight(TEXT("foyer_4"), TEXT("foyer"), FVector(-8.0, -1.0, 2.5), 1),
   MakeLight(TEXT("wc_1"), TEXT("wc"), FVector(-8.0, -5.3, 2.5), 0),
  };
  TArray<FLightRt> Rt1;
  for (int32 I = 0; I < RankPlan.Lights.Num(); ++I) Rt1.Add({ I, nullptr, 0, 0, 0, true, false, false });
  SelectInteriorShadowLights(RankPlan, -7.5, -2.5, 0.0, 3, Rt1);
  const bool bSameRoomRank = Rt1[0].bShadowActive && !Rt1[1].bShadowActive && Rt1[2].bShadowActive && Rt1[3].bShadowActive && !Rt1[4].bShadowActive;

  // Cross-room ShadowRank=0 beats closer cross-room ShadowRank=1 when capped at 4.
  FPlan CrossPlan = MakePlan();
  CrossPlan.Lights = {
   MakeLight(TEXT("foyer_1"), TEXT("foyer"), FVector(-5.0, 0.0, 2.5), 0),
   MakeLight(TEXT("foyer_2"), TEXT("foyer"), FVector(-6.0, 0.0, 2.5), 1),
   MakeLight(TEXT("hall_1"), TEXT("hall"), FVector(-10.5, 0.0, 2.5), 1),
   MakeLight(TEXT("hall_2"), TEXT("hall"), FVector(-10.8, 0.5, 2.5), 1),
   MakeLight(TEXT("wc_1"), TEXT("wc"), FVector(-8.0, -4.5, 2.5), 0),
   MakeLight(TEXT("stair_1"), TEXT("stair"), FVector(-8.0, 4.5, 2.5), 0),
  };
  TArray<FLightRt> Rt2;
  for (int32 I = 0; I < CrossPlan.Lights.Num(); ++I) Rt2.Add({ I, nullptr, 0, 0, 0, true, false, false });
  SelectInteriorShadowLights(CrossPlan, -8.0, 0.0, 0.0, 4, Rt2);
  const bool bCrossRoomRank = Rt2[0].bShadowActive && Rt2[1].bShadowActive && !Rt2[2].bShadowActive && !Rt2[3].bShadowActive && Rt2[4].bShadowActive && Rt2[5].bShadowActive;

  // End-to-end UpdateShadowGating across two buildings 40 m apart: indoor player suppresses distant other-building outside* while keeping own outside*.
  bool bGatingE2E = true;
  if (CVarTownRemodelShadowNear.GetValueOnGameThread() > 0.f)
  {
   FBuilt BldA, BldB;
   BldA.Plan = MakePlan(); BldA.Plan.Root = FVector(0., 0., 0.);
   BldA.Plan.Lights = {
    MakeLight(TEXT("a_f1"), TEXT("foyer"), FVector(-2.0, 0.0, 2.5), 0),
    MakeLight(TEXT("a_f2"), TEXT("foyer"), FVector(-6.0, 0.0, 2.5), 1),
    MakeLight(TEXT("a_f3"), TEXT("foyer"), FVector(-7.0, 0.0, 2.5), 1),
    MakeLight(TEXT("a_f4"), TEXT("foyer"), FVector(-8.0, 1.0, 2.5), 1),
    MakeLight(TEXT("a_wc"), TEXT("wc"), FVector(-8.0, -5.2, 2.5), 0),
    MakeLight(TEXT("a_ext"), TEXT("outside:street"), FVector(0.5, 0.0, 2.5), 0),
   };
   for (int32 I = 0; I < BldA.Plan.Lights.Num(); ++I) BldA.Lights.Add({ I, nullptr, 0, 0, 0, true, true, false });

   BldB.Plan = MakePlan(); BldB.Plan.Root = FVector(0., 0., -40.);
   BldB.Plan.Lights = {
    MakeLight(TEXT("b_f1"), TEXT("foyer"), FVector(-5.0, 0.0, 2.5), 0),
    MakeLight(TEXT("b_ext"), TEXT("outside:street"), FVector(0.5, 0.0, 2.5), 0),
   };
   for (int32 I = 0; I < BldB.Plan.Lights.Num(); ++I) BldB.Lights.Add({ I, nullptr, 0, 0, 0, true, true, false });

   const FVector InA(-7.5, 0.0, 2.5); // Three-space: X=-7.5, Y=0, Z=2.5 -> BldA local (-7.5, -2.5, 0.0)
   UpdateShadowGating(BldA, InA, &BldA);
   UpdateShadowGating(BldB, InA, &BldA);
   int32 AInt = 0;
   for (int32 I = 0; I < 5; ++I) AInt += BldA.Lights[I].bShadowActive ? 1 : 0;
   bGatingE2E &= BldA.ShadowsNear == 1 && AInt == 4 && BldA.ShadowsOutsideNear == 1 && BldA.Lights[5].bShadowActive
    && BldB.ShadowsNear == 0 && !BldB.Lights[0].bShadowActive && BldB.ShadowsOutsideNear == 0 && !BldB.Lights[1].bShadowActive;

   const FVector Outdoors(5.0, 0.0, -20.0); // Outside both buildings, 20 m from each
   UpdateShadowGating(BldA, Outdoors, nullptr);
   UpdateShadowGating(BldB, Outdoors, nullptr);
   bGatingE2E &= BldA.ShadowsOutsideNear == 1 && BldA.Lights[5].bShadowActive && BldB.ShadowsOutsideNear == 1 && BldB.Lights[1].bShadowActive;
  }

  Check(bInsideOk && bOutsideOk && bSameRoomRank && bCrossRoomRank && bGatingE2E,
   TEXT("shadow rank & indoor distant-outside gating: inside room/doorway detection, 16/18 m other-building outside* suppression while indoors, same-room & ShadowRank priority within per-building cap of 4"));
 }
 return bAll;
}
}
