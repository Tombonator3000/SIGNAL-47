#include "S47CalicheNewHomes.h"
#include "S47Ambience.h"
#include "S47Audio.h"
#include "S47CalicheAccess.h"
#include "S47Drive.h"
#include "S47EventPlaces.h"
#include "S47Freeform.h"
#include "S47Main.h"
#include "S47RoadTerrain.h"
#include "S47Three.h"
#include "S47TownCars.h"
#include "S47TownDay.h"
#include "S47Townsfolk.h"
#include "S47TownSites.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47CountyMap.h"
#include "S47WildLife.h"
#include "S47World.h"
#include "Engine/World.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "HAL/IConsoleManager.h"
#include "Misc/Crc.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47NewHomes, Log, All);

namespace S47CalicheNewHomesLocal
{
 using FHome = S47CalicheNewHomes::FHome;
 constexpr double RoadX = 8000;
 // ---- THE TABLE (road-local metres). Picked against the export's walk colliders and drive obstacles, the street lamps (x -7), the
 // power line (x 15, its wires 13 to 17), the town's fence (x -42 to 48, z 2018 to 2300), the temporary boxes (S47TownSites) and the
 // places for events (S47EventPlaces); the gaps a small town's lots have (four to ten metres to the next building). The footprints
 // of H05 to H07 are their rooms' in Content/CalicheAccess/assembly.json (SelfTest holds the two together).
 const TArray<FHome> Table = {
  // between the church and the empty house, across from the substation: H02's model in cream with blue trim
  { TEXT("H05"), TEXT("mesa_waitress"), false, 24.5, 32.0, 2108.5, 2117.5, -1, 2115.9, 2111.7, 32.0, 39.0, 18.7, 2111.0, 32.6, 2107.8 },
  // south of the souvenir man's, before the school's ground: H01's model in cream
  { TEXT("H06"), TEXT("earl"), false, 24.0, 33.0, 2199.0, 2209.0, -1, 2207.4, 2202.2, 33.0, 40.0, 18.7, 2202.4, 33.6, 2198.3 },
  // between the feed store and the cook's house: H04's model in tan with sage trim
  { TEXT("H07"), TEXT("bench_woman"), false, -28.0, -19.0, 2219.0, 2229.0, 1, 2227.4, 2222.2, -35.0, -28.0, -17.3, 2222.4, -28.6, 2218.3 },
  // past the cook's house, end on to the street: the trailer
  { TEXT("H08"), TEXT("regular"), true, -34.9, -27.1, 2253.1, 2255.9, 1, 2254.5, 2254.5, 0.0, 0.0, -17.3, 2257.6, -26.4, 2257.4 },
 };
 // The cars that are props (Config/Props/town.json): what they stand on, for the plants under them and the self-test.
 struct FCar { const TCHAR* Id; double X0, X1, Z0, Z1; };
 const FCar Cars[] = { { TEXT("earlPickup"), 24.55, 29.45, 2193.55, 2195.65 }, { TEXT("trailerJunker"), -40.6, -37.4, 2257.8, 2259.4 } };
 const TCHAR* const Motorhome = TEXT("/Game/Licensed/TripoNew/SM_Tripo_Motorhome.SM_Tripo_Motorhome"), * const MotorhomePackage = TEXT("/Game/Licensed/TripoNew/SM_Tripo_Motorhome");

 // (CALICHE-HOMELIFE: bTv, the TV home's window: its light flickers blue in the evening; bTvLit, whether it is drawn so now)
 struct FWindow { FString Id; TWeakObjectPtr<UMaterialInstanceDynamic> Pane; TWeakObjectPtr<UPointLightComponent> Spill; double Lumens = 0; float Last = -1; bool bTex = false, bTv = false, bTvLit = false; };
 // CALICHE-HOMELIFE-20261122 (s47.town.HomeLife): what the yards' life keeps between frames (BuildLived, StepLived).
 struct FPorch { FString House; TWeakObjectPtr<UMaterialInstanceDynamic> Bulb; TWeakObjectPtr<UPointLightComponent> L; double Lumens = 200; uint32 Salt = 0; bool bAllNight = false; float Last = -1; };
 struct FYardCar
 {
  FString Id, Who; TWeakObjectPtr<UStaticMeshComponent> Comp; FBox2D Foot = FBox2D(ForceInit); bool bShown = true;
  int32 Walk[2] = { -1, -1 };        // its boxes in the road's and the diner's walk lists, by index
  IS47DriveArea* Area = nullptr;     // the road leg it is in the truck's list of (compared with the leg there now before it is touched)
  int32 Obstacle = -1; FS47Obstacle Real;
 };
 struct FLived
 {
  bool bBuilt = false; int32 Pieces = 0, Meshes = 0, Facades = 0, Barks = 0;
  TArray<FPorch> Porches; FYardCar Car;
  FVector2D Dog = FVector2D::ZeroVector; bool bDog = false, bNear = false; double DogNext = 0, DogQuiet = 0;
  double Tick = -1;
 };
 struct FState
 {
  FLived Lived;
  TWeakObjectPtr<AS47Web> Web;
  bool bBuilt = false, bPlants = false;
  int32 PlantTries = 0, PlantsHidden = 0;
  bool bMotorhome = false;
  TArray<FWindow> Windows;
  TWeakObjectPtr<UPointLightComponent> TrailerLamp;
  TArray<FS47Obstacle> Obstacles;
  const IS47DriveArea* DriveFor = nullptr;
  TArray<FBox2D> Under;      // road-local: where plants go
  FBox2D Trailer = FBox2D(ForceInit); // road-local, as built
 };
 FState State;

 FBox2D Box(double X0, double X1, double Z0, double Z1) { return FBox2D(FVector2D(FMath::Min(X0, X1), FMath::Min(Z0, Z1)), FVector2D(FMath::Max(X0, X1), FMath::Max(Z0, Z1))); }
 FBox2D Foot(const FHome& H) { return Box(H.X0, H.X1, H.Z0, H.Z1); }
 bool HasYard(const FHome& H) { return H.YardX1 > H.YardX0; }
 FBox2D Yard(const FHome& H) { return Box(H.YardX0, H.YardX1, H.Z0, H.Z1); }
 bool Meets(const FBox2D& A, const FBox2D& B, double Pad) { return A.Min.X < B.Max.X + Pad && A.Max.X > B.Min.X - Pad && A.Min.Y < B.Max.Y + Pad && A.Max.Y > B.Min.Y - Pad; }
 // The yard's fence: three runs from the house's back wall out and round, a gate in the last one by the house. Road-local.
 struct FRun { FVector2D A, B; };
 TArray<FRun> Runs(const FHome& H)
 {
  TArray<FRun> Out; if (!HasYard(H)) return Out;
  const double Back = H.Front < 0 ? H.YardX0 : H.YardX1, Far = H.Front < 0 ? H.YardX1 : H.YardX0, Out1 = Far > Back ? 1. : -1.;
  Out.Add({ FVector2D(Back, H.Z0), FVector2D(Far, H.Z0) });
  Out.Add({ FVector2D(Far, H.Z0), FVector2D(Far, H.Z1) });
  // (the gate: a metre and a bit, half a metre out from the house)
  Out.Add({ FVector2D(Far, H.Z1), FVector2D(Back + Out1 * 1.6, H.Z1) });
  Out.Add({ FVector2D(Back + Out1 * .45, H.Z1), FVector2D(Back, H.Z1) });
  return Out;
 }
 FBox2D RunBox(const FRun& R, double Half) { return Box(R.A.X, R.B.X, R.A.Y, R.B.Y).ExpandBy(FVector2D(Half, Half)); }
 double Ground(AS47Web* W, double X, double Z)
 {
  FVector O(RoadX, 0, 0);
  if (W) if (const FS47Obj G = W->Obj(TEXT("world.town.group"))) O = G.WorldPosition();
  return O.Y + S47RoadTerrain::SurfaceY(X + RoadX - O.X, Z - O.Z);
 }
 FS47Rect Rect(const FBox2D& B, const FString& Id) { FS47Rect R; R.MinX = RoadX + B.Min.X; R.MaxX = RoadX + B.Max.X; R.MinZ = B.Min.Y; R.MaxZ = B.Max.Y; R.Id = Id; return R; }
 uint32 Hash(uint32 A, uint32 B) { uint32 H = A * 0x9e3779b1u ^ (B + 0x7f4a7c15u) * 0x85ebca6bu; H ^= H >> 15; H *= 0x2c1b3c6du; H ^= H >> 12; return H; }
 double Unit(uint32 A, uint32 B) { return double(Hash(A, B) & 0xffffff) / double(0xffffff); }

 // ---- drawing: instanced boxes and cylinders in the web's own lit material, one batch a colour ----
 struct FKit
 {
  AS47Web* W = nullptr; int32 Parent = -1; USceneComponent* ParentComp = nullptr;
  UStaticMesh* Cube = nullptr; UStaticMesh* Cyl = nullptr; UMaterialInterface* Lit = nullptr; UMaterialInterface* Unlit = nullptr;
  TMap<FString, UInstancedStaticMeshComponent*> Batches;
  UMaterialInstanceDynamic* Colour(uint32 Hex, float Rough)
  {
   UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(Lit, W);
   Mid->SetVectorParameterValue(TEXT("Color"), S47Three::Hex(Hex)); Mid->SetScalarParameterValue(TEXT("Roughness"), Rough);
   return Mid;
  }
  UInstancedStaticMeshComponent* Batch(const FString& Key, bool bRound, uint32 Hex, float Rough)
  {
   if (UInstancedStaticMeshComponent** Have = Batches.Find(Key)) return *Have;
   auto* C = NewObject<UInstancedStaticMeshComponent>(W);
   C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(bRound ? Cyl : Cube); C->SetMaterial(0, Colour(Hex, Rough));
   C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCastShadow(true); C->SetCullDistances(16000, 20000);
   C->RegisterComponent(); C->AttachToComponent(ParentComp, FAttachmentTransformRules::KeepWorldTransform);
   C->SetWorldTransform(FTransform(S47Three::ToUE(RoadX, 0, 2180)));
   W->AdoptNode(C, Parent, TEXT("newhomes:") + Key);
   Batches.Add(Key, C); return C;
  }
  // A box: its middle (road-local x, height, z), its size across x, up and across z, turned Yaw degrees about the vertical.
  void Add(const FString& Key, uint32 Hex, float Rough, const FVector& At, const FVector& Size, double Yaw = 0, double Pitch = 0, bool bRound = false)
  {
   Batch(Key, bRound, Hex, Rough)->AddInstance(FTransform(FRotator(Pitch, Yaw, 0), S47Three::ToUE(At.X + RoadX, At.Y, At.Z), FVector(Size.X, Size.Z, Size.Y)), true);
  }
  UStaticMeshComponent* Glow(const FVector& At, const FVector& Size, UMaterialInstanceDynamic* Mid, const FString& Name)
  {
   auto* C = NewObject<UStaticMeshComponent>(W);
   C->SetupAttachment(ParentComp); C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(Cube); C->SetMaterial(0, Mid);
   C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCastShadow(false); C->RegisterComponent();
   C->SetWorldLocation(S47Three::ToUE(At.X + RoadX, At.Y, At.Z)); C->SetWorldScale3D(FVector(Size.X, Size.Z, Size.Y));
   W->AdoptNode(C, Parent, TEXT("newhomes:") + Name);
   return C;
  }
  UMaterialInstanceDynamic* Pane()
  {
   UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(Unlit, W);
   Mid->SetVectorParameterValue(TEXT("Color"), FLinearColor(.045f, .04f, .035f)); Mid->SetScalarParameterValue(TEXT("UseMap"), 0.f);
   Mid->SetScalarParameterValue(TEXT("UseInstanceColor"), 0.f); Mid->SetScalarParameterValue(TEXT("Untonemapped"), 0.f);
   return Mid;
  }
  UPointLightComponent* Light(const FVector& At, double Radius, bool bShadows)
  {
   auto* L = NewObject<UPointLightComponent>(W);
   L->SetupAttachment(ParentComp); L->SetMobility(EComponentMobility::Movable); L->SetIntensityUnits(ELightUnits::Lumens); L->SetIntensity(0);
   L->SetLightColor(FLinearColor(1, .8f, .56f)); L->SetAttenuationRadius(float(Radius * 100)); L->SetCastShadows(bShadows); L->RegisterComponent();
   L->SetWorldLocation(S47Three::ToUE(At.X + RoadX, At.Y, At.Z));
   return L;
  }
 };
 // CODEXART-20261122 (s47.town.LivedWindows): a house's lit window as Codex's picture of one (curtain with a lamp, or a TV's blue), one of the two by
 // the house's id, put on its glow pane (the pane is dark with the home's lamp off, and the picture shows as the lamp's level rises). False, and the pane as it was,
 // when the cvar is 0 or the picture is not in the build.
 // (the cvar s47.town.LivedWindows is registered by S47TownSites; looked up here, never made twice)
 // CALICHE-HOMELIFE (s47.town.HomeLife): Force 1 the TV's picture (the TV home), 0 the curtain's (every other home: a warm lamp, so no
 // TV is drawn without its flicker); -1 by the id, as before.
 bool Picture(UMaterialInstanceDynamic* Mid, const TCHAR* Id, int32 Force = -1)
 {
  static IConsoleVariable* Cv = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.town.LivedWindows"));
  if (!Mid || (Cv && Cv->GetInt() == 0)) return false;
  const bool bCurtain = Force >= 0 ? Force == 0 : (FCrc::StrCrc32(Id) & 1u) == 0;
  const TCHAR* Name = bCurtain ? TEXT("T_WindowCurtain") : TEXT("T_WindowTv");
  const FString Pkg = FString::Printf(TEXT("/Game/CodexArt/Windows/%s"), Name);
  if (!FPackageName::DoesPackageExist(Pkg)) return false;
  UTexture2D* Tex = LoadObject<UTexture2D>(nullptr, *FString::Printf(TEXT("%s.%s"), *Pkg, Name), nullptr, LOAD_NoWarn | LOAD_Quiet);
  if (!Tex) return false;
  Mid->SetScalarParameterValue(TEXT("UseMap"), 1.f); Mid->SetTextureParameterValue(TEXT("Map"), Tex);
  Mid->SetVectorParameterValue(TEXT("MapU"), FLinearColor(1, 0, 0, 0)); Mid->SetVectorParameterValue(TEXT("MapV"), FLinearColor(0, 1, 0, 0));
  return true;
 }
 constexpr uint32 Latilla = 0x8a7860, LatillaDark = 0x6b5c48, PostDark = 0x4a3c2e, Galv = 0x9a9d98, GalvDark = 0x7c807c, FlagRed = 0xa3322a;

 // The mailbox at the street's edge (the old houses have theirs at x 18.7 and -17.3): a post, the rounded box on it, its flag.
 void Mailbox(FKit& K, double X, double Z, double Toward)
 {
  const double G = Ground(K.W, X, Z);
  K.Add(TEXT("post"), PostDark, .9f, FVector(X, G + .55, Z), FVector(.09, 1.1, .09));
  K.Add(TEXT("galv"), Galv, .45f, FVector(X, G + 1.155, Z), FVector(.48, .11, .2));
  // (a cylinder lying along x: its height is its length)
  K.Add(TEXT("galvRound"), Galv, .45f, FVector(X, G + 1.21, Z), FVector(.2, .48, .2), 0, 90, true);
  K.Add(TEXT("flag"), FlagRed, .7f, FVector(X - Toward * .08, G + 1.3, Z + .115), FVector(.04, .2, .015));
 }
 // A galvanized garbage can with its lid.
 void Can(FKit& K, double X, double Z, uint32 Seed)
 {
  const double G = Ground(K.W, X, Z);
  K.Add(TEXT("galvRound"), Galv, .45f, FVector(X, G + .39, Z), FVector(.56, .78, .56), 0, 0, true);
  K.Add(TEXT("galvDarkRound"), GalvDark, .5f, FVector(X, G + .805, Z), FVector(.6, .05, .6), 0, 0, true);
  K.Add(TEXT("galvDark"), GalvDark, .5f, FVector(X, G + .85, Z), FVector(.2, .04, .04), Unit(Seed, 3) * 180);
 }
 // A coyote fence: latillas side by side, a little uneven, on two rails.
 void Fence(FKit& K, const FRun& R, uint32 Seed)
 {
  const FVector2D D = R.B - R.A; const double L = D.Size(); if (L < .2) return;
  const FVector2D U = D / L;
  const int32 N = FMath::Max(2, FMath::CeilToInt(L / .1));
  for (int32 I = 0; I <= N; ++I)
  {
   const FVector2D P = R.A + U * (L * I / N) + FVector2D(U.Y, -U.X) * ((Unit(Seed, I * 5) - .5) * .03);
   const double G = Ground(K.W, P.X, P.Y), H = 1.32 + Unit(Seed, I * 5 + 1) * .36, T = .05 + Unit(Seed, I * 5 + 2) * .03;
   K.Add(Unit(Seed, I * 5 + 3) < .45 ? TEXT("latillaDark") : TEXT("latilla"), Unit(Seed, I * 5 + 3) < .45 ? LatillaDark : Latilla, .95f,
    FVector(P.X, G + H * .5 - .05, P.Y), FVector(T, H, T), Unit(Seed, I * 5 + 4) * 90);
  }
  const double Yaw = FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X));
  const FVector2D Mid = (R.A + R.B) * .5; const double G = (Ground(K.W, R.A.X, R.A.Y) + Ground(K.W, R.B.X, R.B.Y)) * .5;
  for (const double Up : { .35, 1.05 }) K.Add(TEXT("post"), PostDark, .9f, FVector(Mid.X, G + Up, Mid.Y), FVector(L, .05, .07), Yaw);
 }
 void AddWalk(AS47Web* W, const FBox2D& B, const FString& Id)
 {
  for (const TCHAR* Area : { TEXT("road"), TEXT("diner") }) W->CollidersMutable(Area).Add(Rect(B, Id));
 }

 // The trailer: Tom's motorhome where it is imported, set down on the land end on to the street; else a single-wide of boxes.
 void BuildTrailer(FKit& K, const FHome& H, FState& S)
 {
  const FBox2D F = Foot(H);
  double G = -1e9; for (const double X : { F.Min.X, F.Max.X }) for (const double Z : { F.Min.Y, F.Max.Y }) G = FMath::Max(G, Ground(K.W, X, Z));
  const FVector2D Mid = F.GetCenter();
  UStaticMesh* Mesh = FPackageName::DoesPackageExist(MotorhomePackage) ? LoadObject<UStaticMesh>(nullptr, Motorhome, nullptr, LOAD_NoWarn | LOAD_Quiet) : nullptr;
  double Top = G + 2.6, Len = F.GetSize().X, Wid = F.GetSize().Y;
  if (Mesh)
  {
   const FBox B = Mesh->GetBoundingBox(); const FVector Size = B.GetSize();
   const bool bAlongX = Size.X >= Size.Y;
   const double L = FMath::Max(Size.X, Size.Y) / 100, Wd = FMath::Min(Size.X, Size.Y) / 100;
   const double Scale = FMath::Min3(1., F.GetSize().X / FMath::Max(L, .1), F.GetSize().Y / FMath::Max(Wd, .1));
   const FRotator Rot(0, bAlongX ? 0 : 90, 0);
   const FVector Off = Rot.RotateVector(FVector(B.GetCenter().X, B.GetCenter().Y, 0)) * Scale;
   auto* C = NewObject<UStaticMeshComponent>(K.W);
   C->SetupAttachment(K.ParentComp); C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(Mesh);
   C->SetCollisionEnabled(ECollisionEnabled::QueryOnly); C->SetCollisionResponseToAllChannels(ECR_Ignore); C->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
   C->SetCastShadow(true); C->RegisterComponent();
   // (sunk two centimetres: its tyres in the dirt, not over it)
   C->SetWorldLocationAndRotation(FVector((Mid.X + RoadX) * 100 - Off.X, Mid.Y * 100 - Off.Y, (G - .02) * 100 - B.Min.Z * Scale), Rot);
   C->SetWorldScale3D(FVector(Scale));
   K.W->AdoptNode(C, K.Parent, TEXT("newhomes:trailer"));
   Len = L * Scale; Wid = Wd * Scale; Top = G - .02 + Size.Z / 100 * Scale; S.bMotorhome = true;
  }
  else
  {
   // A sixties single-wide on blocks: skirting, the body, a brown band, the roof's cap, its door and steps on the south side.
   const double Body0 = G + .45, Body1 = G + 2.75;
   K.Add(TEXT("skirt"), 0x8c8577, .95f, FVector(Mid.X, G + .2, Mid.Y), FVector(Len - .2, .5, Wid - .2));
   K.Add(TEXT("trailer"), 0xd8ccb0, .7f, FVector(Mid.X, (Body0 + Body1) * .5, Mid.Y), FVector(Len, Body1 - Body0, Wid));
   K.Add(TEXT("band"), 0x6b4a32, .7f, FVector(Mid.X, Body0 + 1.0, Mid.Y), FVector(Len + .02, .22, Wid + .02));
   K.Add(TEXT("cap"), 0xb9b2a4, .6f, FVector(Mid.X, Body1 + .03, Mid.Y), FVector(Len + .04, .06, Wid + .04));
   K.Add(TEXT("band"), 0x6b4a32, .7f, FVector(F.Max.X - 1.3, Body0 + .95, F.Max.Y + .015), FVector(.8, 1.9, .03));
   // (two timber steps up to the door: the lower one further out)
   K.Add(TEXT("post"), PostDark, .9f, FVector(F.Max.X - 1.3, G + .1, F.Max.Y + .4), FVector(1.0, .2, .8));
   K.Add(TEXT("post"), PostDark, .9f, FVector(F.Max.X - 1.3, G + .2, F.Max.Y + .2), FVector(1.0, .4, .4));
   Top = Body1;
  }
  S.Trailer = Box(Mid.X - Len * .5, Mid.X + Len * .5, Mid.Y - Wid * .5, Mid.Y + Wid * .5);
  AddWalk(K.W, S.Trailer, TEXT("newhomes:H08:trailer"));
  S.Obstacles.Add(FS47Obstacle::Box(RoadX + S.Trailer.Min.X, RoadX + S.Trailer.Max.X, S.Trailer.Min.Y, S.Trailer.Max.Y));
  // Its window toward the south, in the living end (away from the street), glowing while he is home.
  {
   FWindow Win; Win.Id = H.Id; UMaterialInstanceDynamic* Mid2 = K.Pane(); Win.Pane = Mid2;
   const double WinY = FMath::Lerp(G, Top, .62), WinX = S.Trailer.Min.X + Len * .3;
   // (CALICHE-HOMELIFE: the TV home's window is the TV's picture and flickers blue in the evening; every other one the curtain's)
   const bool bLife = S47TownDay::LifeNow().bHomeLife, bTv = bLife && FCString::Strcmp(H.Id, TEXT("H08")) == 0;
   Win.bTex = Picture(Mid2, H.Id, bLife ? (bTv ? 1 : 0) : -1); Win.bTv = bTv;
   K.Glow(FVector(WinX, WinY, S.Trailer.Max.Y + .015), FVector(.9, .5, .02), Mid2, TEXT("H08:window"));
   if (!S.bMotorhome) K.Glow(FVector(S.Trailer.Min.X + Len * .62, WinY, S.Trailer.Max.Y + .015), FVector(.7, .5, .02), Mid2, TEXT("H08:window2"));
   Win.Spill = K.Light(FVector(WinX, WinY, S.Trailer.Max.Y + .7), 5, false); Win.Lumens = 90;
   S.Windows.Add(Win);
  }
  // A yard light on a post by the street end: the home's lamp (S47CalicheAccess::AddLamp, so S47TownDay lights it while he is in).
  {
   const double PX = S.Trailer.Max.X + .7, PZ = S.Trailer.Max.Y + .5, PG = Ground(K.W, PX, PZ);
   K.Add(TEXT("post"), PostDark, .9f, FVector(PX, PG + 1.3, PZ), FVector(.12, 2.6, .12));
   K.Add(TEXT("post"), PostDark, .9f, FVector(PX - .2, PG + 2.52, PZ), FVector(.42, .05, .05));
   FWindow Bulb; Bulb.Id = H.Id; UMaterialInstanceDynamic* BulbMid = K.Pane(); Bulb.Pane = BulbMid;
   K.Glow(FVector(PX - .38, PG + 2.43, PZ), FVector(.08, .1, .08), BulbMid, TEXT("H08:bulb"));
   S.Windows.Add(Bulb);
   UPointLightComponent* L = K.Light(FVector(PX - .38, PG + 2.36, PZ), 9, true);
   S.TrailerLamp = L;
   AddWalk(K.W, Box(PX - .15, PX + .15, PZ - .15, PZ + .15), TEXT("newhomes:H08:post"));
   S.Obstacles.Add(FS47Obstacle::Circle(RoadX + PX, PZ, .2));
  }
 }

 // Caliche's plants (S47CalicheNature, S47RouteNature) under a house, a yard, the trailer or a car: shrunk to nothing, never removed.
 void HidePlants(AS47Web* W, FState& S)
 {
  if (S.bPlants || !W) return;
  TArray<UInstancedStaticMeshComponent*> All; W->GetComponents<UInstancedStaticMeshComponent>(All);
  int32 Kinds = 0;
  for (UInstancedStaticMeshComponent* C : All)
  {
   const FString Name = C ? C->GetName() : FString();
   if (!C || !(Name.StartsWith(TEXT("Nature_")) || Name.StartsWith(TEXT("RouteNature_")))) continue;
   ++Kinds; bool bAny = false;
   for (int32 I = 0; I < C->GetInstanceCount(); ++I)
   {
    FTransform T; if (!C->GetInstanceTransform(I, T, true)) continue;
    const FVector2D At(T.GetLocation().X / 100. - RoadX, T.GetLocation().Y / 100.);
    if (!S.Under.ContainsByPredicate([&At](const FBox2D& B) { return B.IsInside(At); })) continue;
    if (T.GetScale3D().GetMax() < .001) continue;
    T.SetScale3D(FVector(.0001)); C->UpdateInstanceTransform(I, T, true, false, true); bAny = true; ++S.PlantsHidden;
   }
   if (bAny) { C->MarkRenderStateDirty(); if (auto* Tree = Cast<UHierarchicalInstancedStaticMeshComponent>(C)) Tree->BuildTreeIfOutdated(false, true); }
  }
  // The town's plants are built with the scene; a few tries in case they come after.
  S.bPlants = Kinds > 0 || ++S.PlantTries > 30;
  if (S.bPlants) UE_LOG(LogS47NewHomes, Display, TEXT("S47: new homes: %d plants under them shrunk away (%d plant batches)"), S.PlantsHidden, Kinds);
 }

 // ---- CALICHE-HOMELIFE-20261122 (s47.town.HomeLife): the yards lived in (S47CalicheNewHomes.h has the whole of it) ----
 // The TV home: the regular's trailer (home in the afternoon and evening until the Mesa, and again from 23:00 until bed).
 const TCHAR* const TvHome = TEXT("H08");
 // The sheds. DoorSide: the face with the door, 0 west, 1 east, 2 north, 3 south. The deputy's 2.2 m behind his back wall (between H01's
 // car and H03's, where nothing else stands to hide by); the radio woman's 1.5 m north of her house and 2.1 m south of the feed store,
 // its door toward her yard. Each is held to everything that stands by SelfTest.
 struct FShed { const TCHAR* Id; const TCHAR* House; double X0, X1, Z0, Z1, H; int32 DoorSide; bool bClapboard; uint32 Colour; };
 const FShed Sheds[] = {
  { TEXT("H02:shed"), TEXT("H02"), 34.2, 36.6, 2153.2, 2155.2, 2.1, 0, false, 0xcdb898 },
  { TEXT("H07:shed"), TEXT("H07"), -25.2, -22.8, 2216.1, 2217.5, 2.0, 3, true, 0xd9d5c8 },
 };
 FBox2D ShedFoot(const FShed& Sh) { return Box(Sh.X0, Sh.X1, Sh.Z0, Sh.Z1); }
 // The waitress's car (a Negotiator '80, the diner lot's model) on the bare ground north of her house, 1.6 m off its wall and clear of the
 // church's pad: its footprint the model's bounds 5 cm in, as the props' colliders are made.
 struct FCarSpot { const TCHAR* Id; const TCHAR* Who; const TCHAR* Asset; double X, Z, Yaw, HalfL, HalfW; };
 const FCarSpot WaitressCar = { TEXT("H05:car"), TEXT("mesa_waitress"), TEXT("/Game/Free/Vehicles/negotiator_80/StaticMeshes/negotiator_80.negotiator_80"), 27.0, 2106.0, 180, 2.42, .89 };
 FBox2D CarFoot(const FCarSpot& C) { return Box(C.X - C.HalfL, C.X + C.HalfL, C.Z - C.HalfW, C.Z + C.HalfW); }
 // Porch lights: a bare bulb under the porch hood beside the door (the hood is 1.7 m wide, its underside 2.67 m up: Tools/calichehomes),
 // Along metres from the door's middle. The radio woman's stays on all night: she is out on her bench and comes home at ten to five.
 struct FPorchSpot { const TCHAR* House; double Along; bool bAllNight; };
 const FPorchSpot PorchSpots[] = { { TEXT("H05"), .62, false }, { TEXT("H06"), -.62, false }, { TEXT("H07"), -.62, true } };
 // The radio woman's yard (H07's, x -35 to -28, z 2219 to 2229, its gate in the south side by the house): the clothesline along it
 // (S47TownDay's Routine: "she is hanging wash on the line behind the house"), the dog house in its north-east corner.
 constexpr double LineX = -32.6, LineZ = 2224.0, DogX = -30.0, DogZ = 2220.9;
 // On the flat roofs (the equipment's datum, 3.04 m over the floor, behind the parapet): the TV antenna on the waitress's, the cooler on Earl's.
 constexpr double RoofUp = 3.04, AntennaX = 30.6, AntennaZ = 2110.0, CoolerX = 30.4, CoolerZ = 2204.2;
 const TCHAR* const PLine = TEXT("/Game/Lived/Farmyard/SM_Yard_Clothesline.SM_Yard_Clothesline");
 const TCHAR* const PDogHouse = TEXT("/Game/Lived/Farmyard/SM_Yard_DogHouse.SM_Yard_DogHouse");
 const TCHAR* const PCooler = TEXT("/Game/EastWing/Props/Extras/SM_EW_SwampCooler.SM_EW_SwampCooler");
 const TCHAR* const PStucco = TEXT("/Game/CodexArt/Facade/T_FacadeStucco_BaseColor.T_FacadeStucco_BaseColor");
 const TCHAR* const PClapboard = TEXT("/Game/CodexArt/Facade/T_FacadeClapboard_BaseColor.T_FacadeClapboard_BaseColor");
 // The metres one picture covers (assumed, to be seen in the game: a wall's width of plaster; eight boards of a hand and a half).
 constexpr double StuccoTile = 2.0, ClapboardTile = 1.2;
 // An asset by its path where this build has it; null where not (a pack not cooked): the piece is then a box or left out.
 template <class T> T* Soft(const TCHAR* Path)
 {
  const FString Pkg = FPackageName::ObjectPathToPackageName(FString(Path));
  return FPackageName::DoesPackageExist(Pkg) ? LoadObject<T>(nullptr, Path, nullptr, LOAD_NoWarn | LOAD_Quiet) : nullptr;
 }
 // A model stood on the middle of the foot of its turned bounds at At (road-local x, height, z), turned Yaw degrees: as the trailer
 // court's yard pieces stand. bQuery: the view and the use ray stop at it (a car, a cooler); else nothing does (a clothesline).
 UStaticMeshComponent* Stand(FKit& K, UStaticMesh* Mesh, const FVector& At, double Yaw, const FString& Name, bool bQuery)
 {
  auto* C = NewObject<UStaticMeshComponent>(K.W);
  C->SetupAttachment(K.ParentComp); C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(Mesh);
  if (bQuery) { C->SetCollisionEnabled(ECollisionEnabled::QueryOnly); C->SetCollisionResponseToAllChannels(ECR_Ignore); C->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block); }
  else C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  C->SetCastShadow(true); C->RegisterComponent();
  const FRotator Rot(0, Yaw, 0);
  const FBox B = Mesh->GetBoundingBox(); FBox Turned(ForceInit);
  for (int32 I = 0; I < 8; ++I) Turned += Rot.RotateVector(FVector(I & 1 ? B.Max.X : B.Min.X, I & 2 ? B.Max.Y : B.Min.Y, I & 4 ? B.Max.Z : B.Min.Z));
  C->SetWorldScale3D(FVector(1));
  C->SetWorldLocationAndRotation(S47Three::ToUE(At.X + RoadX, At.Y, At.Z) - FVector(Turned.GetCenter().X, Turned.GetCenter().Y, Turned.Min.Z), Rot);
  K.W->AdoptNode(C, K.Parent, TEXT("newhomes:") + Name);
  return C;
 }
 // A wall's material: Codex's facade picture (sRGB, tiled to the wall) where this build has it, else the flat colour. bPicture: which.
 UMaterialInstanceDynamic* Facade(FKit& K, const TCHAR* Path, double Tile, double Wide, double High, uint32 Hex, bool& bPicture)
 {
  UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(K.Lit, K.W);
  Mid->SetScalarParameterValue(TEXT("Roughness"), .92f);
  UTexture2D* Tex = Soft<UTexture2D>(Path);
  bPicture = Tex != nullptr;
  if (!Tex) { Mid->SetVectorParameterValue(TEXT("Color"), S47Three::Hex(Hex)); return Mid; }
  Mid->SetVectorParameterValue(TEXT("Color"), FLinearColor(.95f, .95f, .95f));
  Mid->SetScalarParameterValue(TEXT("UseMap"), 1.f); Mid->SetScalarParameterValue(TEXT("MapIsLinear"), 0.f); Mid->SetTextureParameterValue(TEXT("Map"), Tex);
  Mid->SetVectorParameterValue(TEXT("MapU"), FLinearColor(float(Wide / Tile), 0, 0, 0)); Mid->SetVectorParameterValue(TEXT("MapV"), FLinearColor(0, float(High / Tile), 0, 0));
  return Mid;
 }
 // A shed: its walls one box in Codex's facade (stucco or clapboard) down into the ground at its low corner and full height at its high
 // one, a tin roof a hand's width over them, a plank door on its door's face. It holds the walker and the truck.
 void BuildShed(FKit& K, FState& S, const FShed& Sh)
 {
  const FBox2D F = ShedFoot(Sh); const FVector2D Mid = F.GetCenter(), Size = F.GetSize();
  double Lo = 1e9, Hi = -1e9;
  for (const double X : { F.Min.X, F.Max.X }) for (const double Z : { F.Min.Y, F.Max.Y }) { const double G = Ground(K.W, X, Z); Lo = FMath::Min(Lo, G); Hi = FMath::Max(Hi, G); }
  const double Base = Lo - .12, Top = Hi + Sh.H;
  bool bPicture = false;
  UMaterialInstanceDynamic* Wall = Facade(K, Sh.bClapboard ? PClapboard : PStucco, Sh.bClapboard ? ClapboardTile : StuccoTile, FMath::Max(Size.X, Size.Y), Top - Base, Sh.Colour, bPicture);
  S.Lived.Facades += bPicture ? 1 : 0;
  auto* C = NewObject<UStaticMeshComponent>(K.W);
  C->SetupAttachment(K.ParentComp); C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(K.Cube); C->SetMaterial(0, Wall);
  C->SetCollisionEnabled(ECollisionEnabled::QueryOnly); C->SetCollisionResponseToAllChannels(ECR_Ignore); C->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
  C->SetCastShadow(true); C->RegisterComponent();
  C->SetWorldLocation(S47Three::ToUE(Mid.X + RoadX, (Base + Top) * .5, Mid.Y)); C->SetWorldScale3D(FVector(Size.X, Size.Y, Top - Base));
  K.W->AdoptNode(C, K.Parent, FString(TEXT("newhomes:")) + Sh.Id);
  K.Add(TEXT("tin"), 0x8d918b, .55f, FVector(Mid.X, Top + .05, Mid.Y), FVector(Size.X + .3, .06, Size.Y + .3), 0, 3);
  const bool bAcrossX = Sh.DoorSide < 2;
  const double Face = Sh.DoorSide == 0 ? F.Min.X - .02 : Sh.DoorSide == 1 ? F.Max.X + .02 : Sh.DoorSide == 2 ? F.Min.Y - .02 : F.Max.Y + .02;
  const FVector2D DoorAt = bAcrossX ? FVector2D(Face, Mid.Y) : FVector2D(Mid.X, Face);
  K.Add(TEXT("latillaDark"), LatillaDark, .95f, FVector(DoorAt.X, Ground(K.W, DoorAt.X, DoorAt.Y) + .93, DoorAt.Y), bAcrossX ? FVector(.04, 1.86, .86) : FVector(.86, 1.86, .04));
  AddWalk(K.W, F, FString::Printf(TEXT("newhomes:%s"), Sh.Id));
  S.Obstacles.Add(FS47Obstacle::Box(RoadX + F.Min.X, RoadX + F.Max.X, F.Min.Y, F.Max.Y));
  S.Under.Add(F.ExpandBy(.5));
  ++S.Lived.Pieces;
 }
 // A porch light: a bracket off the wall, a bare bulb, its light (2700 K, 200 lm, 7 m, no shadows); off until StepLived lights it.
 void BuildPorch(FKit& K, FState& S, const FPorchSpot& P)
 {
  const FHome* H = Table.FindByPredicate([&P](const FHome& Home) { return FCString::Strcmp(Home.Id, P.House) == 0; });
  FVector Floor;
  if (!H || !S47CalicheAccess::RoomMiddle(H->Id, Floor)) return;
  const double FX = H->Front > 0 ? H->X1 : H->X0, Z = H->DoorZ + P.Along, Y = Floor.Y + 2.4;
  K.Add(TEXT("galvDark"), GalvDark, .5f, FVector(FX + H->Front * .1, Y + .12, Z), FVector(.2, .03, .03));
  FPorch Po; Po.House = H->Id; Po.bAllNight = P.bAllNight; Po.Salt = FCrc::StrCrc32(H->Id);
  UMaterialInstanceDynamic* Bulb = K.Pane(); Po.Bulb = Bulb;
  K.Glow(FVector(FX + H->Front * .2, Y, Z), FVector(.07, .11, .07), Bulb, FString(H->Id) + TEXT(":porch"));
  UPointLightComponent* L = K.Light(FVector(FX + H->Front * .45, Y - .2, Z), 7, false);
  L->SetLightColor(FLinearColor(1.f, .74f, .45f));
  Po.L = L;
  S.Lived.Porches.Add(Po); ++S.Lived.Pieces;
 }
 // The waitress's TV antenna: a mast on a foot plate behind the parapet and two bays of elements (VHF under UHF, as the eighties had
 // them), turned toward Roswell's transmitters.
 void BuildAntenna(FKit& K, FState& S)
 {
  FVector Floor; if (!S47CalicheAccess::RoomMiddle(TEXT("H05"), Floor)) return;
  const double Roof = Floor.Y + RoofUp, Yaw = 35;
  const FVector2D Dir(FMath::Cos(FMath::DegreesToRadians(Yaw)), FMath::Sin(FMath::DegreesToRadians(Yaw)));
  K.Add(TEXT("galvDark"), GalvDark, .5f, FVector(AntennaX, Roof + .04, AntennaZ), FVector(.32, .08, .32));
  K.Add(TEXT("galvRound"), Galv, .45f, FVector(AntennaX, Roof + 1.75, AntennaZ), FVector(.045, 3.5, .045), 0, 0, true);
  for (const double Up : { 2.55, 3.25 })
  {
   const double Span = Up < 3 ? 1.0 : .7, Longest = Up < 3 ? 1.5 : 1.0;
   K.Add(TEXT("galv"), Galv, .45f, FVector(AntennaX, Roof + Up, AntennaZ), FVector(2 * Span, .025, .025), Yaw);
   for (int32 I = 0; I < 6; ++I)
   {
    const FVector2D At = FVector2D(AntennaX, AntennaZ) + Dir * (-Span + 2 * Span * I / 5.);
    K.Add(TEXT("galv"), Galv, .45f, FVector(At.X, Roof + Up, At.Y), FVector(.02, .02, Longest - .1 * I), Yaw);
   }
  }
  ++S.Lived.Pieces;
 }
 // Earl's swamp cooler: the east wing's where this build has it, a galvanized box with its louvred side and its duct else.
 void BuildCooler(FKit& K, FState& S)
 {
  FVector Floor; if (!S47CalicheAccess::RoomMiddle(TEXT("H06"), Floor)) return;
  const double Roof = Floor.Y + RoofUp;
  if (UStaticMesh* Mesh = Soft<UStaticMesh>(PCooler)) { Stand(K, Mesh, FVector(CoolerX, Roof, CoolerZ), 90, TEXT("H06:cooler"), true); ++S.Lived.Meshes; }
  else
  {
   K.Add(TEXT("galv"), Galv, .45f, FVector(CoolerX, Roof + .45, CoolerZ), FVector(.95, .9, .95));
   K.Add(TEXT("galvDark"), GalvDark, .5f, FVector(CoolerX - .48, Roof + .45, CoolerZ), FVector(.02, .6, .7));
   K.Add(TEXT("galv"), Galv, .45f, FVector(CoolerX + .7, Roof + .25, CoolerZ), FVector(.5, .4, .45));
  }
  ++S.Lived.Pieces;
 }
 // The radio woman's yard: the clothesline (the farmyard's where this build has it, two T-posts of pipe and three lines else) with her
 // wash on it, and the dog house. Neither holds the walker (the trailer court's yard pieces do not either).
 void BuildYard(FKit& K, FState& S)
 {
  const double G = Ground(K.W, LineX, LineZ);
  double LineTop = G + 2.03;
  if (UStaticMesh* Mesh = Soft<UStaticMesh>(PLine))
  {
   const UStaticMeshComponent* C = Stand(K, Mesh, FVector(LineX, G, LineZ), 90, TEXT("H07:clothesline"), false);
   LineTop = C->Bounds.GetBox().Max.Z / 100. - .12;   // (its lines a hand under the top of its posts: to be seen in the game)
   ++S.Lived.Meshes;
  }
  else
  {
   for (const double Dz : { -3.2, 3.2 })
   {
    const double PG = Ground(K.W, LineX, LineZ + Dz);
    K.Add(TEXT("galvRound"), Galv, .45f, FVector(LineX, PG + 1.05, LineZ + Dz), FVector(.06, 2.15, .06), 0, 0, true);
    K.Add(TEXT("galv"), Galv, .45f, FVector(LineX, PG + 2.06, LineZ + Dz), FVector(1.1, .05, .05));
   }
   for (const double Dx : { -.45, 0., .45 }) K.Add(TEXT("galvDark"), GalvDark, .5f, FVector(LineX + Dx, G + 2.03, LineZ), FVector(.012, .012, 6.4));
  }
  struct FWash { double Along, W, H; uint32 Colour; };
  static const FWash Wash[] = { { -2.2, .95, 1.1, 0xe8e4da }, { -.9, .55, .7, 0xa9bfd0 }, { .5, .8, .95, 0xd8b6a5 }, { 1.8, .45, .5, 0xe2dcc6 } };
  for (const FWash& Wa : Wash) K.Add(FString::Printf(TEXT("wash%06x"), Wa.Colour), Wa.Colour, .95f, FVector(LineX, LineTop - Wa.H * .5, LineZ + Wa.Along), FVector(.015, Wa.H, Wa.W));
  const double DG = Ground(K.W, DogX, DogZ);
  if (UStaticMesh* Mesh = Soft<UStaticMesh>(PDogHouse)) { Stand(K, Mesh, FVector(DogX, DG, DogZ), 90, TEXT("H07:doghouse"), false); ++S.Lived.Meshes; }
  else
  {
   K.Add(TEXT("doghouse"), 0x7a5a3c, .9f, FVector(DogX, DG + .38, DogZ), FVector(.8, .76, .95));
   K.Add(TEXT("tin"), 0x8d918b, .55f, FVector(DogX, DG + .8, DogZ), FVector(.95, .06, 1.1), 0, 8);
  }
  S.Lived.Dog = FVector2D(DogX, DogZ); S.Lived.bDog = true;
  S.Under.Add(Box(LineX - .9, LineX + .9, LineZ - 3.6, LineZ + 3.6)); S.Under.Add(Box(DogX - 1.3, DogX + 1.3, DogZ - 1.6, DogZ + 1.6));
  S.Lived.Pieces += 2;
 }
 // The waitress's car where this build has the free models (no car else). Its walk boxes are kept by index: StepLived switches them.
 void BuildCar(FKit& K, FState& S)
 {
  const FCarSpot& Spot = WaitressCar;
  FYardCar& Car = S.Lived.Car;
  Car = FYardCar(); Car.Id = FString(TEXT("newhomes:")) + Spot.Id; Car.Who = Spot.Who; Car.Foot = CarFoot(Spot);
  Car.Real = FS47Obstacle::Box(RoadX + Car.Foot.Min.X, RoadX + Car.Foot.Max.X, Car.Foot.Min.Y, Car.Foot.Max.Y);
  UStaticMesh* Mesh = Soft<UStaticMesh>(Spot.Asset);
  if (!Mesh) return;
  double G = 0;
  for (const double Dx : { -1.4, 1.4 }) for (const double Dz : { -.75, .75 }) G += .25 * Ground(K.W, Spot.X + Dx, Spot.Z + Dz);
  Car.Comp = Stand(K, Mesh, FVector(Spot.X, G - .02, Spot.Z), Spot.Yaw, Spot.Id, true);
  for (int32 A = 0; A < 2; ++A) Car.Walk[A] = K.W->CollidersMutable(A ? TEXT("diner") : TEXT("road")).Add(Rect(Car.Foot, Car.Id));
  S.Under.Add(Car.Foot.ExpandBy(.5));
  ++S.Lived.Meshes; ++S.Lived.Pieces;
 }
 void BuildLived(FKit& K, FState& S)
 {
  for (const FShed& Sh : Sheds) BuildShed(K, S, Sh);
  for (const FPorchSpot& P : PorchSpots) BuildPorch(K, S, P);
  BuildAntenna(K, S); BuildCooler(K, S); BuildYard(K, S); BuildCar(K, S);
  S.Lived.bBuilt = true;
  UE_LOG(LogS47NewHomes, Display, TEXT("S47: home life: %d pieces (%d models, %d of 2 sheds in Codex's facades), %d porch lights, the waitress's car %s, the TV home %s"),
   S.Lived.Pieces, S.Lived.Meshes, S.Lived.Facades, S.Lived.Porches.Num(), S.Lived.Car.Comp.IsValid() ? TEXT("parked") : TEXT("not here (no free models)"), TvHome);
 }
 // The export's walk boxes on the road (Content/WebData/manifest.json), road-local, read once (the self-test's building rule). bRead:
 // whether it could be read.
 const TArray<FBox2D>& ExportWalk(bool& bRead)
 {
  static bool bDone = false, bOk = false;
  static TArray<FBox2D> Boxes;
  if (!bDone)
  {
   bDone = true;
   FString Text; TSharedPtr<FJsonObject> J;
   const TSharedPtr<FJsonObject>* Walks = nullptr; const TSharedPtr<FJsonObject>* Road = nullptr; const TArray<TSharedPtr<FJsonValue>>* Cs = nullptr;
   if (FFileHelper::LoadFileToString(Text, *(FPaths::ProjectContentDir() / TEXT("WebData/manifest.json"))) && FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), J) && J
    && J->TryGetObjectField(TEXT("walks"), Walks) && (*Walks)->TryGetObjectField(TEXT("road"), Road) && (*Road)->TryGetArrayField(TEXT("colliders"), Cs))
   {
    bOk = true;
    for (const auto& V : *Cs)
    {
     const auto O = V->AsObject();
     const FBox2D B = Box(O->GetNumberField(TEXT("minX")) - RoadX, O->GetNumberField(TEXT("maxX")) - RoadX, O->GetNumberField(TEXT("minZ")), O->GetNumberField(TEXT("maxZ")));
     if (B.GetSize().X < 60 && B.GetSize().Y < 60) Boxes.Add(B);
    }
   }
  }
  bRead = bOk;
  return Boxes;
 }
 // A drive obstacle far out of the way: the car's place in the truck's list while the car is gone (the list is never shortened).
 FS47Obstacle Far() { return FS47Obstacle::Box(1e9, 1e9 + .01, 1e9, 1e9 + .01); }
 bool SameBox(const FS47Obstacle& A, const FS47Obstacle& B)
 {
  return !A.bCircle && !B.bCircle && FMath::IsNearlyEqual(A.MinX, B.MinX, 1e-6) && FMath::IsNearlyEqual(A.MaxX, B.MaxX, 1e-6) && FMath::IsNearlyEqual(A.MinZ, B.MinZ, 1e-6) && FMath::IsNearlyEqual(A.MaxZ, B.MaxZ, 1e-6);
 }
 void ShowCar(US47Main* M, FYardCar& Car, bool bShow)
 {
  Car.bShown = bShow;
  if (UStaticMeshComponent* C = Car.Comp.Get()) { C->SetVisibility(bShow); C->SetCollisionEnabled(bShow ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision); }
  if (M && M->Web)
   for (int32 A = 0; A < 2; ++A)
   {
    TArray<FS47Rect>& Cs = M->Web->CollidersMutable(A ? TEXT("diner") : TEXT("road"));
    if (Cs.IsValidIndex(Car.Walk[A]) && Cs[Car.Walk[A]].Id == Car.Id) Cs[Car.Walk[A]].bEnabled = bShow;
   }
  if (Car.Area && Car.Area->Obstacles.IsValidIndex(Car.Obstacle))
  {
   FS47Obstacle& O = Car.Area->Obstacles[Car.Obstacle];
   // (only its own: the same box, or its stand-in far away)
   if (SameBox(O, Car.Real) || SameBox(O, Far())) O = bShow ? Car.Real : Far();
  }
 }
 // Whether the player could be watching a place in town (road-local): near, or roughly that way within 120 m (S47TownDay's rule).
 bool Seen(US47Main* M, const FVector2D& At)
 {
  if (!M || !M->Player || !M->Web) return false;
  const FString Where = M->Web->Area();
  if (Where != TEXT("diner") && Where != TEXT("road")) return false;
  const FVector P = S47Three::ToThree(M->Player->EyeUE()); const FVector Look = M->Player->ForwardUE();
  const FVector2D D = FVector2D(At.X + RoadX, At.Y) - FVector2D(P.X, P.Z); const double Len = D.Size();
  return Len < 8 || (Len < 120 && FVector2D::DotProduct(D / Len, FVector2D(Look.X, Look.Y).GetSafeNormal()) > .3);
 }
 // Four times a second (the TV's flicker is every frame, in Update's windows): the porch lights, the car, the dog.
 void StepLived(US47Main* M, FState& S, float Mask)
 {
  FLived& L = S.Lived;
  if (!L.bBuilt || !M || !M->Web) return;
  const UWorld* World = M->Web->GetWorld();
  const double Now = World ? World->GetRealTimeSeconds() : 0.;
  if (Now >= L.Tick && Now < L.Tick + .25) return;
  L.Tick = Now;
  const bool bLife = S47TownDay::LifeNow().bHomeLife;
  const FS47FreeformSession* F = M->Freeform.Get();
  const double Clock = F ? F->Clock() : 0., Hour = FMath::Fmod(Clock, 86400.) / 3600.;
  const int32 CalDay = FMath::FloorToInt(Clock / 86400.), Night = Hour >= 12. ? CalDay : CalDay - 1;
  const uint32 Seed = F ? uint32(F->Seed()) : 0u;
  // the porch lights: from dusk (18:36 to 19:06, a house and a night their own) to the owner's bed, or all night for one who is out
  for (FPorch& Po : L.Porches)
  {
   const double DuskOn = 18.6 + .5 * Unit(Po.Salt ^ Seed, uint32(Night + 1000));
   const bool bDark = Hour >= DuskOn || Hour < 5.6;
   const bool bOn = bLife && F && bDark && (Po.bAllNight || S47CalicheAccess::LampLevel(Po.House) > .5);
   const float K = bOn ? float(FMath::Clamp(S47CalicheAccess::TownLampLevel(), 0., 1.)) * Mask : 0.f;
   if (FMath::Abs(K - Po.Last) < .01f) continue;
   Po.Last = K;
   if (UMaterialInstanceDynamic* Mid = Po.Bulb.Get()) Mid->SetVectorParameterValue(TEXT("Color"), FLinearColor(.06f, .055f, .045f) + FLinearColor(1.f, .78f, .5f) * (2.2f * K));
   if (UPointLightComponent* PL = Po.L.Get()) PL->SetIntensity(float(Po.Lumens) * K);
  }
  // the waitress's yard car: gone on the nights she drives to the counter (two in three: S47TownCars::WaitressDrives), never in the
  // player's sight. While the town's cars run (s47.world.Life 1) she drives the wagon S47TownCars stands in a Mesa bay on those nights,
  // and this one stays by the house: one car of hers leaves, the one that arrives (d179: both went, only the wagon came).
  FYardCar& Car = L.Car;
  if (Car.Comp.IsValid())
  {
   IS47DriveArea* Leg = M->World ? M->World->LegArea(TEXT("road")) : nullptr;
   if (Leg != Car.Area) { Car.Area = Leg; Car.Obstacle = Leg ? Leg->Obstacles.Add(Car.bShown ? Car.Real : Far()) : -1; }
   const bool bAway = bLife && F && !S47WildLife::LifeOn() && S47TownDay::Active() && S47TownDay::SpotNow(Car.Who) == TEXT("diner.night")
    && S47TownCars::WaitressDrives(int32(Seed), Night) && !FS47Townsfolk::AwayNow(TEXT("waitress"));
   const bool bShow = S47TownDay::HeldShow(Car.bShown, !bAway, Seen(M, Car.Foot.GetCenter()));
   if (bShow != Car.bShown) ShowCar(M, Car, bShow);
  }
  // the radio woman's dog: by day only (07:30 to 18:30), out of doors, not in a happening's hush; a burst of two to four barks at one who
  // comes within 14 m of its house (then not again for 20 s), and now and then (25 to 70 s) while one is about within 50 m
  if (L.bDog && bLife && F && M->Player && M->Audio && Hour >= 7.5 && Hour < 18.5)
  {
   const FString Where = M->Web->Area();
   const bool bOut = (Where == TEXT("road") || Where == TEXT("diner")) && M->Space == TEXT("yard") && !(M->World && M->World->bDriving);
   const FVector P = S47Three::ToThree(M->Player->EyeUE());
   const double Off = FVector2D::Distance(FVector2D(P.X - RoadX, P.Z), L.Dog);
   if (Off > 16) L.bNear = false;
   const bool bComes = bOut && Off < 14 && !L.bNear && Now >= L.DogQuiet;
   const bool bAbout = bOut && Off < 50 && L.DogNext > 0 && Now >= L.DogNext;
   if (L.DogNext <= 0 || Off >= 50) L.DogNext = Now + FMath::FRandRange(25.f, 70.f);
   FS47Ambience* N = M->Audio->Night.Get();
   if ((bComes || bAbout) && N && N->Openness() > .5)
   {
    const FVector Home(L.Dog.X + RoadX, Ground(M->Web, L.Dog.X, L.Dog.Y) + .5, L.Dog.Y);
    double When = 0;
    for (int32 I = 0, Barks = FMath::RandRange(2, 4); I < Barks; ++I)
    {
     N->PlayAt(FMath::RandBool() ? TEXT("dog0") : TEXT("dog1"), P, Home, .8, FMath::FRandRange(.95f, 1.05f), 35, When);
     When += FMath::FRandRange(.45f, .9f);
    }
    L.DogNext = Now + FMath::FRandRange(25.f, 70.f); L.DogQuiet = Now + 20.;
    if (bComes) L.bNear = true;
    ++L.Barks;
   }
  }
 }
}

const TArray<S47CalicheNewHomes::FHome>& S47CalicheNewHomes::Homes() { return S47CalicheNewHomesLocal::Table; }

void S47CalicheNewHomes::Build(US47Main* M)
{
 using namespace S47CalicheNewHomesLocal;
 if (FParse::Param(FCommandLine::Get(), TEXT("S47CalicheNewHomesOff")) || !M || !M->Web || S47CountyMap::IsCountyE(M->Web->GetWorld())) return;
 AS47Web* W = M->Web;
 FState& S = State;
 // The same scene again (the rooms made afresh): its lamp goes back on the list, nothing is built twice.
 if (S.Web.Get() == W && S.bBuilt) { if (UPointLightComponent* L = S.TrailerLamp.Get()) S47CalicheAccess::AddLamp(TEXT("H08"), L, 260); return; }
 S = FState(); S.Web = W;
 FKit K; K.W = W; K.Parent = W->Handle(TEXT("world.town.group"));
 const auto* PN = W->Node(K.Parent);
 K.ParentComp = PN ? PN->Comp.Get() : nullptr;
 K.Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
 K.Cyl = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
 K.Lit = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque"));
 K.Unlit = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Web/Base/M_Web_Unlit_Opaque.M_Web_Unlit_Opaque"));
 if (!K.ParentComp || !K.Cube || !K.Cyl || !K.Lit || !K.Unlit) { UE_LOG(LogS47NewHomes, Warning, TEXT("S47: new homes: no town group or basic shapes; only their rooms")); return; }
 for (auto& R : W->CollidersMutable(TEXT("road"))) if (R.Id.StartsWith(TEXT("newhomes:"))) R.bEnabled = false;
 for (auto& R : W->CollidersMutable(TEXT("diner"))) if (R.Id.StartsWith(TEXT("newhomes:"))) R.bEnabled = false;
 int32 Houses = 0;
 for (int32 Index = 0; Index < Table.Num(); ++Index)
 {
  const FHome& H = Table[Index]; const uint32 Seed = FCrc::StrCrc32(H.Id);
  if (H.bTrailer) BuildTrailer(K, H, S);
  else
  {
   // Its room: built by S47CalicheAccess from the assembly (left out there if a part did not load: then nothing here either).
   FVector Floor;
   if (!S47CalicheAccess::RoomMiddle(H.Id, Floor)) { UE_LOG(LogS47NewHomes, Warning, TEXT("S47: new homes: %s has no room; left out"), H.Id); continue; }
   ++Houses;
   S.Obstacles.Add(FS47Obstacle::Box(RoadX + H.X0, RoadX + H.X1, H.Z0, H.Z1));
   // The front window (Tools/calichehomes: 1.5 by 1.15 m, its middle 1.5 m up): a pane inside the opening, a little light outside.
   const double FX = H.Front > 0 ? H.X1 : H.X0;
   FWindow Win; Win.Id = H.Id; UMaterialInstanceDynamic* Mid = K.Pane(); Win.Pane = Mid;
   Win.bTex = Picture(Mid, H.Id, S47TownDay::LifeNow().bHomeLife ? 0 : -1); // (CALICHE-HOMELIFE: a warm lamp behind a curtain; the TV home is the trailer)
   K.Glow(FVector(FX - H.Front * .09, Floor.Y + 1.5, H.WindowZ), FVector(.02, 1.17, 1.52), Mid, FString(H.Id) + TEXT(":window"));
   Win.Spill = K.Light(FVector(FX + H.Front * .7, Floor.Y + 1.4, H.WindowZ), 5, false); Win.Lumens = 110;
   S.Windows.Add(Win);
   for (const FRun& R : Runs(H))
   {
    Fence(K, R, Seed + uint32(S.Obstacles.Num()) * 131u);
    const FBox2D B = RunBox(R, .08);
    AddWalk(W, B, FString::Printf(TEXT("newhomes:%s:fence"), H.Id));
    S.Obstacles.Add(FS47Obstacle::Box(RoadX + B.Min.X, RoadX + B.Max.X, B.Min.Y, B.Max.Y));
   }
  }
  Mailbox(K, H.MailX, H.MailZ, H.MailX > 0 ? -1. : 1.);
  AddWalk(W, Box(H.MailX - .12, H.MailX + .12, H.MailZ - .12, H.MailZ + .12), FString::Printf(TEXT("newhomes:%s:mailbox"), H.Id));
  S.Obstacles.Add(FS47Obstacle::Circle(RoadX + H.MailX, H.MailZ, .2));
  Can(K, H.CanX, H.CanZ, Seed);
  AddWalk(W, Box(H.CanX - .3, H.CanX + .3, H.CanZ - .3, H.CanZ + .3), FString::Printf(TEXT("newhomes:%s:can"), H.Id));
  S.Obstacles.Add(FS47Obstacle::Circle(RoadX + H.CanX, H.CanZ, .35));
  S.Under.Add(Foot(H).ExpandBy(1.0));
  if (HasYard(H)) S.Under.Add(Yard(H).ExpandBy(.6));
  S.Under.Add(Box(H.MailX - .5, H.MailX + .5, H.MailZ - .5, H.MailZ + .5));
  S.Under.Add(Box(H.CanX - .6, H.CanX + .6, H.CanZ - .6, H.CanZ + .6));
 }
 for (const FCar& C : Cars) S.Under.Add(Box(C.X0, C.X1, C.Z0, C.Z1).ExpandBy(.5));
 // CALICHE-HOMELIFE (s47.town.HomeLife, read now): the yards lived in, their pieces in the same batches, under the same plants rule
 if (S47TownDay::LifeNow().bHomeLife) BuildLived(K, S);
 if (UPointLightComponent* L = S.TrailerLamp.Get()) S47CalicheAccess::AddLamp(TEXT("H08"), L, 260);
 for (auto& Pair : K.Batches) if (Pair.Value) Pair.Value->MarkRenderStateDirty();
 S.bBuilt = true;
 HidePlants(W, S);
 UE_LOG(LogS47NewHomes, Display, TEXT("S47: new homes: %d houses dressed (yard, mailbox, can, window), the trailer as %s; %d obstacles for the truck"),
  Houses, S.bMotorhome ? TEXT("the Tripo motorhome") : TEXT("a single-wide of boxes (no motorhome imported)"), S.Obstacles.Num());
}

void S47CalicheNewHomes::Update(US47Main* M)
{
 using namespace S47CalicheNewHomesLocal;
 FState& S = State;
 if (!S.bBuilt || !M || S.Web.Get() != M->Web.Get()) return;
 HidePlants(M->Web, S);
 // The truck: once the road's leg is made (US47World::EnsureLegs), and again for a new one. Never removed (others keep places by index).
 if (M->World)
  if (IS47DriveArea* Area = M->World->LegArea(TEXT("road")); Area && Area != S.DriveFor)
  {
   for (const FS47Obstacle& Mine : S.Obstacles)
    if (!Area->Obstacles.ContainsByPredicate([&Mine](const FS47Obstacle& O) { return O.bCircle == Mine.bCircle && FMath::IsNearlyEqual(O.MinX, Mine.MinX, 1e-6) && FMath::IsNearlyEqual(O.MaxZ, Mine.MaxZ, 1e-6) && FMath::IsNearlyEqual(O.X, Mine.X, 1e-6) && FMath::IsNearlyEqual(O.Z, Mine.Z, 1e-6); }))
     Area->Obstacles.Add(Mine);
   S.DriveFor = Area;
  }
 // The windows: lit while the home's lamp is (somebody home and awake), against the dark only. CALICHE-HOMELIFE: the TV home's
 // flickers blue from four in the afternoon to dawn while lit (S47TownSites::TvFlicker, the trailer court's TVs), every frame then.
 const float Mask = M->Web->ExteriorDaylightMask(M->Web->FloodSet(TEXT("town")), 1);
 const bool bLife = S47TownDay::LifeNow().bHomeLife;
 const double Hour = M->Freeform ? FMath::Fmod(M->Freeform->Clock(), 86400.) / 3600. : 12.;
 const bool bTvHours = Hour >= 16. || Hour < 5.5;
 const UWorld* World = M->Web->GetWorld();
 const double T = World ? World->GetTimeSeconds() : 0.;
 for (FWindow& Win : S.Windows)
 {
  float K = float(FMath::Clamp(S47CalicheAccess::LampLevel(Win.Id), 0., 1.5)) * Mask;
  const bool bTv = Win.bTv && bLife && bTvHours && K > .01f;
  if (bTv) K *= float(S47TownSites::TvFlicker(T, .55f));
  else if (FMath::Abs(K - Win.Last) < .01f && !Win.bTvLit) continue;
  Win.Last = K;
  if (bTv != Win.bTvLit)
  {
   Win.bTvLit = bTv;
   if (UPointLightComponent* L = Win.Spill.Get()) L->SetLightColor(bTv ? FLinearColor(.62f, .78f, 1.f) : FLinearColor(1, .8f, .56f));
  }
  const FLinearColor Glow = Win.bTex ? FLinearColor(1.f, 1.f, 1.f) * (1.1f * K) : bTv ? FLinearColor(.5f, .66f, 1.f) * (1.5f * K) : FLinearColor(1.f, .7f, .4f) * (1.5f * K);
  if (UMaterialInstanceDynamic* Mid = Win.Pane.Get()) Mid->SetVectorParameterValue(TEXT("Color"), FLinearColor(.045f, .04f, .035f) + Glow);
  if (UPointLightComponent* L = Win.Spill.Get()) L->SetIntensity(float(Win.Lumens * K));
 }
 // CALICHE-HOMELIFE: the porch lights, the waitress's car and the radio woman's dog
 StepLived(M, S, Mask);
}

int32 S47CalicheNewHomes::Measure(US47Main* M, TArray<FString>& Lines)
{
 using namespace S47CalicheNewHomesLocal;
 if (!M || !M->Web) { Lines.Add(TEXT("FAIL new homes: no world")); return 1; }
 int32 Bad = 0; TArray<FString> Each;
 const auto Note = [&](bool bOk, const FString& What) { Bad += !bOk; Each.Add(FString::Printf(TEXT("%s %s"), bOk ? TEXT("PASS") : TEXT("FAIL"), *What)); };
 for (const FHome& H : Table)
 {
  const bool bBuilt = H.bTrailer ? State.bBuilt && State.Trailer.bIsValid : S47CalicheAccess::HasDoor(H.Id);
  // Clear of the walk's colliders that are not its own (its walls and door, its fence, mailbox and can).
  FString In;
  for (const TCHAR* Area : { TEXT("road"), TEXT("diner") }) for (const FS47Rect& R : M->Web->CollidersMutable(Area))
  {
   if (!R.bEnabled || R.Id.Contains(H.Id) || R.MaxX - R.MinX > 60 || R.MaxZ - R.MinZ > 60) continue;
   const FBox2D C = Box(R.MinX - RoadX, R.MaxX - RoadX, R.MinZ, R.MaxZ);
   if (Meets(C, Foot(H).ExpandBy(-.05), 0) || (HasYard(H) && Meets(C, Yard(H).ExpandBy(-.15), 0))) { In = R.Id.IsEmpty() ? TEXT("(unnamed)") : R.Id; break; }
  }
  const FString Spot = S47TownDay::SpotNow(H.Who);
  const bool bHome = S47TownDay::Active() && S47TownDay::HomeAwake(Spot);
  const double Level = S47CalicheAccess::LampLevel(H.Id);
  // CALICHE-HOMELIFE: the day's own reckoning of the lamp (WalkHome: a minute after one is in, "waiting" until then; HomeLife: the night
  // owl's lit asleep), which must be what the house shows, and lit only for one who is in or the owl; dark at a home spot only while
  // waiting, away or still on the walk there (SpotNow is the walk's target)
  FString Why; const bool bWant = S47TownDay::LampNow(H.Who, &Why);
  const bool bLampOk = !S47TownDay::Active() || ((Level > .5) == bWant && (!bWant || Why == TEXT("in") || Why == TEXT("owl"))
   && (bWant || !bHome || Why == TEXT("waiting") || Why == TEXT("away") || Why == TEXT("on the way")));
  Note(bBuilt && In.IsEmpty() && bLampOk, FString::Printf(TEXT("%s (%s, %s): %s%s; %s, lamp %.2f (%s)"), H.Id, H.Who, H.bTrailer ? TEXT("trailer") : TEXT("house"),
   bBuilt ? TEXT("built") : TEXT("NOT BUILT"), In.IsEmpty() ? TEXT("") : *(TEXT(", in ") + In), Spot.IsEmpty() ? TEXT("no day running") : *Spot, Level, *Why));
 }
 Lines.Add(FString::Printf(TEXT("%s new homes: %d homes, %d windows, %d plants shrunk away, the trailer %s; %d wrong"), Bad ? TEXT("FAIL") : TEXT("PASS"),
  Table.Num(), State.Windows.Num(), State.PlantsHidden, State.bMotorhome ? TEXT("the motorhome") : TEXT("of boxes"), Bad));
 Lines.Append(Each);
 return Bad;
}

bool S47CalicheNewHomes::SelfTest(TArray<FString>& Lines)
{
 using namespace S47CalicheNewHomesLocal;
 bool bOk = true;
 const auto Check = [&](bool B, const FString& Why) { bOk &= B; Lines.Add(FString::Printf(TEXT("%s caliche homes: %s"), B ? TEXT("PASS") : TEXT("FAIL"), *Why)); };
 // Everything that stands: the new homes with their yards, mailboxes, cans and the props' cars; the buildings in the assembly.
 struct FThing { FString Id; FBox2D B; };
 TArray<FThing> Mine, Others;
 for (const FHome& H : Table)
 {
  Mine.Add({ H.Id, Foot(H) });
  if (HasYard(H)) Mine.Add({ FString(H.Id) + TEXT(" yard"), Yard(H) });
  Mine.Add({ FString(H.Id) + TEXT(" mailbox"), Box(H.MailX - .12, H.MailX + .12, H.MailZ - .12, H.MailZ + .12) });
  Mine.Add({ FString(H.Id) + TEXT(" can"), Box(H.CanX - .3, H.CanX + .3, H.CanZ - .3, H.CanZ + .3) });
 }
 for (const FCar& C : Cars) Mine.Add({ C.Id, Box(C.X0, C.X1, C.Z0, C.Z1) });
 // CALICHE-HOMELIFE: the yards' solid pieces (the sheds, the waitress's car) held to every rule below as the homes are
 for (const FShed& Sh : Sheds) Mine.Add({ FString(Sh.House) + TEXT(" shed"), ShedFoot(Sh) });
 Mine.Add({ FString(TEXT("H05 car")), CarFoot(WaitressCar) });
 const auto OwnerOf = [](const FString& Id) { return Id.Left(3); };
 // The rooms' assembly: H05 to H07 there, seated, with the footprints this table has.
 TMap<FString, FBox2D> Houses;
 TSet<FString> WithDoor; // (CALICHE-HOMELIFE: the rooms with a door in the assembly)
 {
  FString Text; TSharedPtr<FJsonObject> J; int32 Agree = 0;
  if (FFileHelper::LoadFileToString(Text, *(FPaths::ProjectContentDir() / TEXT("CalicheAccess/assembly.json"))) && FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), J) && J)
   for (const auto& V : J->GetArrayField(TEXT("buildings")))
   {
    const auto B = V->AsObject(); const FString Id = B->GetStringField(TEXT("id"));
    const auto& Root = B->GetArrayField(TEXT("root")); const auto& Fp = B->GetArrayField(TEXT("footprint"));
    const double RX = Root[0]->AsNumber() - RoadX, RZ = Root[2]->AsNumber();
    const FBox2D F = Box(RX + Fp[0]->AsNumber(), RX + Fp[1]->AsNumber(), RZ - Fp[3]->AsNumber(), RZ - Fp[2]->AsNumber());
    Houses.Add(Id, F);
    if (B->HasField(TEXT("door")) && B->GetArrayField(TEXT("door")).Num() == 4) WithDoor.Add(Id);
    if (const FHome* H = Table.FindByPredicate([&Id](const FHome& X) { return Id == X.Id; }))
    {
     bool bSeat = false; B->TryGetBoolField(TEXT("ground_seat"), bSeat);
     Agree += bSeat && F.Min.Equals(Foot(*H).Min, .01) && F.Max.Equals(Foot(*H).Max, .01);
    }
    else Others.Add({ Id, F });
   }
  Check(Agree == 3, FString::Printf(TEXT("H05 to H07 are rooms in Content/CalicheAccess/assembly.json, seated on the land, on this table's footprints (%d of 3)"), Agree));
 }
 for (const FBox2D& B : S47TownSites::SolidFootprints()) Others.Add({ TEXT("a temporary box (S47TownSites)"), B });
 // Not in the road, on the power line, by a street lamp, outside the fence.
 {
  constexpr double LampZ[] = { 2030, 2092, 2122, 2150, 2184, 2222, 2262 };
  FString Why;
  for (const FThing& T : Mine)
  {
   const bool bMail = T.Id.EndsWith(TEXT("mailbox"));
   const double Clear = bMail ? 16.5 : 18.0; // (the mailboxes at the street's edge, as the old houses' are)
   if (T.B.Max.X > -Clear && T.B.Min.X < Clear) Why = T.Id + TEXT(" by the highway");
   if (T.B.Min.X < 17.5 && T.B.Max.X > 12.5) Why = T.Id + TEXT(" under the power line");
   for (const double Z : LampZ) if (Meets(T.B, Box(-7.4, -6.6, Z - .4, Z + .4), 1.0)) Why = T.Id + TEXT(" at a street lamp");
   if (T.B.Min.X < -41 || T.B.Max.X > 47 || T.B.Min.Y < 2019 || T.B.Max.Y > 2299) Why = T.Id + TEXT(" outside the town's fence");
  }
  Check(Why.IsEmpty(), TEXT("no house, yard, mailbox, can or car in the road, under the power line, at a street lamp or outside the town's fence") + (Why.IsEmpty() ? FString() : TEXT(": ") + Why));
 }
 // Not in another house, nor in each other.
 {
  FString Why;
  for (const FThing& T : Mine)
  {
   for (const FThing& O : Others) if (Meets(T.B, O.B, 2.0)) Why = T.Id + TEXT(" at ") + O.Id;
   for (const FThing& O : Mine) if (&O != &T && OwnerOf(O.Id) != OwnerOf(T.Id) && Meets(T.B, O.B, 1.5)) Why = T.Id + TEXT(" at ") + O.Id;
  }
  Check(Why.IsEmpty() && Others.Num() >= 10, FString::Printf(TEXT("no new home in another house or building (%d of them) or a temporary box, two metres apart"), Others.Num()) + (Why.IsEmpty() ? FString() : TEXT(": ") + Why));
 }
 // Not on a place for the night's events (where lights hang, the way in) other than its own.
 {
  FS47EventPlaces Places(nullptr); FString Why; int32 Own = 0;
  for (const FS47EventPlace& P : Places.All())
  {
   const FString Of = P.Id.ToUpper();
   if (Table.ContainsByPredicate([&Of](const FHome& H) { return Of == H.Id; }))
   { ++Own; if (P.Title.Contains(TEXT("empty")) || !P.Has(ES47PlaceTrait::People) || !P.Has(ES47PlaceTrait::Town)) Why = P.Id + TEXT(" is not a lived-in town place"); continue; }
   for (const FThing& T : Mine) for (const FVector2D& At : { FVector2D(P.X, P.Z), FVector2D(P.EntryX, P.EntryZ) })
    if (T.B.ExpandBy(.5).IsInside(At)) Why = T.Id + TEXT(" on ") + P.Id;
  }
  Check(Why.IsEmpty() && Own == Table.Num(), FString::Printf(TEXT("h05 to h08 on the event places, lived in (%d), and no home on another place's spot"), Own) + (Why.IsEmpty() ? FString() : TEXT(": ") + Why));
 }
 // Not in anything the export stands there (its walk's colliders and the road leg's obstacles), where the export can be read.
 {
  FString Text; TSharedPtr<FJsonObject> J;
  if (!FFileHelper::LoadFileToString(Text, *(FPaths::ProjectContentDir() / TEXT("WebData/manifest.json"))) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), J) || !J)
   Lines.Add(TEXT("SKIP caliche homes: Content/WebData/manifest.json not read (the export's colliders)"));
  else
  {
   TArray<FBox2D> Export;
   const TSharedPtr<FJsonObject>* Walks = nullptr; const TSharedPtr<FJsonObject>* Road = nullptr; const TArray<TSharedPtr<FJsonValue>>* Cs = nullptr;
   if (J->TryGetObjectField(TEXT("walks"), Walks) && (*Walks)->TryGetObjectField(TEXT("road"), Road) && (*Road)->TryGetArrayField(TEXT("colliders"), Cs))
    for (const auto& V : *Cs) { const auto O = V->AsObject(); Export.Add(Box(O->GetNumberField(TEXT("minX")) - RoadX, O->GetNumberField(TEXT("maxX")) - RoadX, O->GetNumberField(TEXT("minZ")), O->GetNumberField(TEXT("maxZ")))); }
   const TSharedPtr<FJsonObject>* Drive = nullptr; const TSharedPtr<FJsonObject>* Legs = nullptr; const TSharedPtr<FJsonObject>* Leg = nullptr; const TArray<TSharedPtr<FJsonValue>>* Os = nullptr;
   if (J->TryGetObjectField(TEXT("drive"), Drive) && (*Drive)->TryGetObjectField(TEXT("legs"), Legs) && (*Legs)->TryGetObjectField(TEXT("road"), Leg) && (*Leg)->TryGetArrayField(TEXT("obstacles"), Os))
    for (const auto& V : *Os)
    {
     const TArray<TSharedPtr<FJsonValue>>& A = V->AsArray();
     if (A.Num() == 4) Export.Add(Box(A[0]->AsNumber() - RoadX, A[1]->AsNumber() - RoadX, A[2]->AsNumber(), A[3]->AsNumber()));
     else if (A.Num() == 3) Export.Add(Box(A[0]->AsNumber() - RoadX - A[2]->AsNumber(), A[0]->AsNumber() - RoadX + A[2]->AsNumber(), A[1]->AsNumber() - A[2]->AsNumber(), A[1]->AsNumber() + A[2]->AsNumber()));
    }
   FString Why;
   for (const FThing& T : Mine) for (const FBox2D& E : Export) if (Meets(T.B, E, .3)) Why = FString::Printf(TEXT("%s in the export's %.1f-%.1f x %.1f-%.1f"), *T.Id, E.Min.X, E.Max.X, E.Min.Y, E.Max.Y);
   Check(Why.IsEmpty() && Export.Num() > 100, FString::Printf(TEXT("nothing of the new homes in the export's %d walk colliders and road obstacles"), Export.Num()) + (Why.IsEmpty() ? FString() : TEXT(": ") + Why));
  }
 }
 // Every one of the town's people has a home to sleep in, and sleeps in it every day; those who work by day are home at 02:00.
 {
  for (const FHome& H : Table) if (H.bTrailer) Houses.Add(H.Id, Foot(H));
  const int32 Seeds[] = { 1, 47, -9, 2024 };
  FString Why; TMap<FString, FString> Owner;
  for (const FString& Who : S47TownDay::People())
  {
   const FString Home = S47TownDay::HomeOf(Who);
   if (Who == TEXT("attendant"))
   {
    // (the night man lives at his station: its back room)
    for (int32 Seed : Seeds) for (int32 Day = 0; Day < 7; ++Day)
     if (S47TownDay::PlaceOf(S47TownDay::SpotIn(S47TownDay::Plan(Seed, Day, Day % 7, Who), 2.)) != TEXT("gas")) Why = TEXT("the attendant not at his station at 02:00");
    continue;
   }
   const FBox2D* F = Houses.Find(Home);
   if (Home.IsEmpty() || !F) { Why = Who + TEXT(" has no house"); continue; }
   if (const FString* Other = Owner.Find(Home)) Why = Home + TEXT(" is both ") + *Other + TEXT("'s and ") + Who + TEXT("'s");
   Owner.Add(Home, Who);
   const bool bDayWork = Who == TEXT("deputy") || Who == TEXT("cook") || Who == TEXT("souvenir_man") || Who == TEXT("regular");
   for (int32 Seed : Seeds) for (int32 Day = 0; Day < 7; ++Day)
   {
    const TArray<S47TownDay::FRow> Rows = S47TownDay::Plan(Seed, Day, Day % 7, Who);
    double Slept = 0;
    for (const S47TownDay::FRow& R : Rows) if (R.Spot.StartsWith(TEXT("sleep.")))
    {
     const S47TownDay::FSpot* Sp = S47TownDay::Spot(R.Spot);
     if (!Sp || !F->ExpandBy(.01).IsInside(FVector2D(Sp->X - RoadX, Sp->Z))) Why = Who + TEXT(" sleeps outside ") + Home;
     Slept += R.To - R.From;
    }
    if (Slept < 5) Why = FString::Printf(TEXT("%s sleeps %.1f h at %s"), *Who, Slept, *Home);
    if (bDayWork && S47TownDay::PlaceOf(S47TownDay::SpotIn(Rows, 2.)) != TEXT("home")) Why = Who + TEXT(" not at home at 02:00");
   }
  }
  for (const FHome& H : Table) if (!Owner.Contains(H.Id)) Why = FString(H.Id) + TEXT(" with nobody living in it");
  Check(Why.IsEmpty() && Owner.Num() >= 7, FString::Printf(TEXT("every one of the town's people has a home to sleep in (%d homes lived in, the attendant at his station) and sleeps there every day; the day workers are home at 02:00"), Owner.Num())
   + (Why.IsEmpty() ? FString() : TEXT(": ") + Why));
 }
 // CALICHE-HOMELIFE-20261122: the building rule (AGENTS.md: every building lets one investigate it, sneak and hide by it and get away
 // another way) for every house of the town, H01 to H08: a door (its room's in the assembly; the trailer's on its south side), a way
 // round it (a strip 1.2 m wide clear along at least two of its four sides), and cover by it within 6 m that holds the walker (a car, a
 // shed, its yard's coyote fence). What stands: the assembly's buildings, the yards, the sheds, the cars, the temporary boxes, and the
 // export's walk boxes of more than half a square metre that are not the house's own (its old box and stoop, retired by S47CalicheAccess).
 {
  struct FCover { FString House, What; FBox2D B; bool bExport; };
  TArray<FCover> Covers;
  Covers.Add({ TEXT("H01"), TEXT("the car beside it (the export's)"), Box(23.55, 29.45, 2139.28, 2141.33), true });
  Covers.Add({ TEXT("H03"), TEXT("the car beside it (the export's)"), Box(24.4, 30.0, 2176.46, 2178.74), true });
  Covers.Add({ TEXT("H04"), TEXT("the car beside it (the export's)"), Box(-26.45, -20.55, 2232.78, 2234.83), true });
  for (const FHome& H : Table) if (HasYard(H)) Covers.Add({ H.Id, TEXT("its yard's coyote fence"), Yard(H), false });
  for (const FShed& Sh : Sheds) Covers.Add({ Sh.House, Sh.bClapboard ? TEXT("the clapboard shed") : TEXT("the stucco shed"), ShedFoot(Sh), false });
  Covers.Add({ TEXT("H06"), TEXT("Earl's pickup (a prop)"), Box(Cars[0].X0, Cars[0].X1, Cars[0].Z0, Cars[0].Z1), false });
  Covers.Add({ TEXT("H08"), TEXT("the junker (a prop)"), Box(Cars[1].X0, Cars[1].X1, Cars[1].Z0, Cars[1].Z1), false });
  TArray<FThing> Solid;
  for (const auto& Pair : Houses) Solid.Add({ Pair.Key, Pair.Value });
  for (const FHome& H : Table) if (HasYard(H)) Solid.Add({ FString(H.Id) + TEXT(" yard"), Yard(H) });
  for (const FShed& Sh : Sheds) Solid.Add({ Sh.Id, ShedFoot(Sh) });
  for (const FCar& C : Cars) Solid.Add({ C.Id, Box(C.X0, C.X1, C.Z0, C.Z1) });
  Solid.Add({ TEXT("H05:car"), CarFoot(WaitressCar) });
  for (const FBox2D& B : S47TownSites::SolidFootprints()) Solid.Add({ TEXT("a temporary box"), B });
  bool bRead = false;
  const TArray<FBox2D>& Export = ExportWalk(bRead);
  if (!bRead) Lines.Add(TEXT("SKIP caliche homes: Content/WebData/manifest.json not read (the building rule's export boxes and cars)"));
  const auto Gap = [](const FBox2D& A, const FBox2D& B) { const double DX = FMath::Max3(0., A.Min.X - B.Max.X, B.Min.X - A.Max.X), DZ = FMath::Max3(0., A.Min.Y - B.Max.Y, B.Min.Y - A.Max.Y); return FMath::Sqrt(DX * DX + DZ * DZ); };
  FString Why; int32 Held = 0;
  static const TCHAR* const All[] = { TEXT("H01"), TEXT("H02"), TEXT("H03"), TEXT("H04"), TEXT("H05"), TEXT("H06"), TEXT("H07"), TEXT("H08") };
  for (const TCHAR* Id : All)
  {
   const FBox2D* Found = Houses.Find(Id);
   if (!Found) { if (WithDoor.Num()) Why = FString(Id) + TEXT(" not found"); continue; }
   const FBox2D F = *Found;
   const bool bTrailer = FCString::Strcmp(Id, TEXT("H08")) == 0;
   const bool bDoor = bTrailer || WithDoor.Contains(Id);
   const FCover* Cover = Covers.FindByPredicate([&](const FCover& C) { return C.House == Id && Gap(C.B, F) <= 6.; });
   bool bCoverHere = Cover != nullptr;
   if (Cover && Cover->bExport && bRead)
    bCoverHere = Export.ContainsByPredicate([Cover](const FBox2D& E) { return E.Min.Equals(Cover->B.Min, .05) && E.Max.Equals(Cover->B.Max, .05); });
   int32 Free = 0;
   for (int32 Side = 0; Side < 4; ++Side)
   {
    const FBox2D Strip = (Side == 0 ? Box(F.Min.X - 1.2, F.Min.X, F.Min.Y, F.Max.Y) : Side == 1 ? Box(F.Max.X, F.Max.X + 1.2, F.Min.Y, F.Max.Y)
     : Side == 2 ? Box(F.Min.X, F.Max.X, F.Min.Y - 1.2, F.Min.Y) : Box(F.Min.X, F.Max.X, F.Max.Y, F.Max.Y + 1.2)).ExpandBy(-.01);
    bool bClear = !Solid.ContainsByPredicate([&](const FThing& T) { return T.Id != Id && OwnerOf(T.Id) != Id && Meets(T.B, Strip, 0); })
     && !Solid.ContainsByPredicate([&](const FThing& T) { return OwnerOf(T.Id) == Id && T.Id.Contains(TEXT("yard")) && Meets(T.B, Strip, 0); });
    for (const FBox2D& E : Export)
     if (bClear && E.GetArea() > .5 && Meets(E, Strip, 0) && !F.ExpandBy(1.1).IsInside(E)) bClear = false;
    Free += bClear ? 1 : 0;
   }
   const bool bOkHere = bDoor && bCoverHere && Free >= 2;
   Held += bOkHere ? 1 : 0;
   if (!bOkHere) Why = FString::Printf(TEXT("%s: door %s, cover %s, %d sides clear"), Id, bDoor ? TEXT("yes") : TEXT("NO"), Cover ? *Cover->What : TEXT("NONE"), Free);
  }
  if (WithDoor.IsEmpty()) Lines.Add(TEXT("SKIP caliche homes: Content/CalicheAccess/assembly.json not read (the building rule's houses)"));
  Check(Why.IsEmpty() && (Held == 8 || WithDoor.IsEmpty()), FString::Printf(TEXT("CALICHE-HOMELIFE: the building rule for every house (%d of 8): a door, a way round it on two sides or more, cover within 6 m that holds the walker"), Held)
   + (Why.IsEmpty() ? FString() : TEXT(": ") + Why));
 }
 return bOk;
}

TArray<FBox2D> S47CalicheNewHomes::LifeSolids(bool bHomeLife)
{
 using namespace S47CalicheNewHomesLocal;
 TArray<FBox2D> Out;
 if (!bHomeLife) return Out;
 for (const FShed& Sh : Sheds) Out.Add(ShedFoot(Sh));
 Out.Add(CarFoot(WaitressCar));
 return Out;
}

int32 S47CalicheNewHomes::MeasureLife(US47Main* M, TArray<FString>& Lines)
{
 using namespace S47CalicheNewHomesLocal;
 if (!M || !M->Web) { Lines.Add(TEXT("FAIL home life: no world")); return 1; }
 const FLived& L = State.Lived;
 if (!S47TownDay::LifeNow().bHomeLife)
 {
  Lines.Add(L.bBuilt ? TEXT("PASS home life: s47.town.HomeLife 0 now (the yards stand as built; their lights, car and dog are still)") : TEXT("PASS home life: s47.town.HomeLife 0 (the homes as they were)"));
  return 0;
 }
 int32 Bad = 0; TArray<FString> Each;
 const auto Note = [&](bool bOk, const FString& What) { Bad += !bOk; Each.Add(FString::Printf(TEXT("%s %s"), bOk ? TEXT("PASS") : TEXT("FAIL"), *What)); };
 const FS47FreeformSession* F = M->Freeform.Get();
 const double Clock = F ? F->Clock() : 0., Hour = FMath::Fmod(Clock, 86400.) / 3600.;
 const int32 CalDay = FMath::FloorToInt(Clock / 86400.), Night = Hour >= 12. ? CalDay : CalDay - 1;
 Note(L.bBuilt && L.Porches.Num() == int32(UE_ARRAY_COUNT(PorchSpots)) && L.Pieces >= 8, FString::Printf(TEXT("the yards built: %d pieces, %d models, %d of 2 sheds in Codex's facades, %d porch lights, the car %s"),
  L.Pieces, L.Meshes, L.Facades, L.Porches.Num(), L.Car.Comp.IsValid() ? TEXT("here") : TEXT("not here (no free models)")));
 for (const FShed& Sh : Sheds)
 {
  const FString Id = FString(TEXT("newhomes:")) + Sh.Id; bool bWalk = false;
  for (const FS47Rect& R : M->Web->CollidersMutable(TEXT("road"))) bWalk |= R.bEnabled && R.Id == Id;
  Note(bWalk, FString::Printf(TEXT("%s holds the walker"), Sh.Id));
 }
 // the porch lights: lit only in the dark hours and only while their owner is home (the radio woman's all night); her all-night one lit
 // from 19:06 to 05:36 but in a blackout
 for (const FPorch& Po : L.Porches)
 {
  const bool bLit = Po.Last > .01f, bOwner = S47CalicheAccess::LampLevel(Po.House) > .5, bDarkHours = Hour >= 18.6 || Hour < 5.6, bSureDark = Hour >= 19.1 || Hour < 5.55;
  const bool bOk = (!bLit || (bDarkHours && (Po.bAllNight || bOwner))) && (!Po.bAllNight || !bSureDark || bLit || S47CalicheAccess::TownLampLevel() < .5);
  Note(bOk, FString::Printf(TEXT("%s porch light %s (%s; the owner's lamp %s)"), *Po.House, bLit ? TEXT("lit") : TEXT("off"), Po.bAllNight ? TEXT("left on all night") : TEXT("while home"), bOwner ? TEXT("lit") : TEXT("out")));
 }
 // the waitress's yard car: gone while she is at the counter on a night she drives, unless the player has been watching it; while the
 // town's cars run she drives their wagon (S47TownCars) and this one stays
 if (L.Car.Comp.IsValid())
 {
  const FString Spot = S47TownDay::SpotNow(L.Car.Who);
  const bool bDrives = S47TownCars::WaitressDrives(F ? F->Seed() : 0, Night), bWagon = S47WildLife::LifeOn();
  const bool bAway = !bWagon && S47TownDay::Active() && Spot == TEXT("diner.night") && bDrives && !FS47Townsfolk::AwayNow(TEXT("waitress"));
  Note(L.Car.bShown == !bAway || Seen(M, L.Car.Foot.GetCenter()), FString::Printf(TEXT("the waitress's yard car %s (she is at %s; she %s tonight%s)"), L.Car.bShown ? TEXT("parked") : TEXT("gone"),
   Spot.IsEmpty() ? TEXT("no day running") : *Spot, bDrives ? TEXT("drives") : TEXT("walks"), bWagon ? TEXT(", in the town's wagon") : TEXT("")));
 }
 // the TV home: flickering blue while its lamp is lit from 16:00 to dawn
 for (const FWindow& Win : State.Windows)
  if (Win.bTv)
  {
   const bool bWant = S47CalicheAccess::LampLevel(Win.Id) > .5 && (Hour >= 16. || Hour < 5.5) && Win.Last > .01f;
   Note(Win.bTvLit == bWant || Win.Last <= .01f, FString::Printf(TEXT("the TV home %s: %s"), *Win.Id, Win.bTvLit ? TEXT("flickering blue") : TEXT("no TV now")));
  }
 // the small hours: of the homes slept in, only the night owl's lamp lit (00:30 to 04:00)
 {
  const FString Owl = F ? S47TownDay::NightOwl(F->Seed(), Night) : FString();
  TArray<FString> Lit;
  for (const TCHAR* House : { TEXT("H02"), TEXT("H03"), TEXT("H04"), TEXT("H05"), TEXT("H06"), TEXT("H07"), TEXT("H08") }) if (S47CalicheAccess::LampLevel(House) > .5) Lit.Add(House);
  const bool bSmall = Hour >= .5 && Hour < 4.;
  Note(!bSmall || !S47TownDay::Active() || Lit.Num() == 0 || (Lit.Num() == 1 && Lit[0] == Owl), FString::Printf(TEXT("lit now: %s; tonight's night owl %s%s"), Lit.Num() ? *FString::Join(Lit, TEXT(" ")) : TEXT("none"),
   Owl.IsEmpty() ? TEXT("(none)") : *Owl, bSmall ? TEXT(" (the small hours: only the owl's may be)") : TEXT("")));
 }
 Lines.Add(FString::Printf(TEXT("%s home life at %02d:%02d: %d checks, %d wrong; the dog has barked %d times"), Bad ? TEXT("FAIL") : TEXT("PASS"), int32(Hour), int32(FMath::Fmod(Hour, 1.) * 60), Each.Num(), Bad, L.Barks));
 Lines.Append(Each);
 return Bad;
}
