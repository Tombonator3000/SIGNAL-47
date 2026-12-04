// YARD-READABLE-20261121: the truck pad's ways down, railing openings, painted edges and small lights (S47SaroYardReadable.h).
#include "S47SaroYardReadable.h"
#include "S47ExteriorFixtures.h"
#include "S47SaroBatchB.h"
#include "S47Main.h"
#include "S47Story.h"
#include "S47Three.h"
#include "S47Timeline.h"
#include "S47Web.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47SaroYard, Log, All);

static TAutoConsoleVariable<int32> CVarYardReadable(TEXT("s47.saro.YardReadable"), 1,
 TEXT("YARD-READABLE-20261121: 1 (default) the truck pad's three flights down, railing openings, yellow edges and small lights; 0 the yard as it was ")
 TEXT("(the railing cut itself is chosen when SARO is built)."));
static TAutoConsoleVariable<int32> CVarDockConcrete(TEXT("s47.look.DockConcrete"), 1,
 TEXT("DOCK-CONCRETE-20261204: 1 (default) the truck pad's outer faces and the yard's steps in the FAB concrete slab (the kerbs' material, metre-true UVs); ")
 TEXT("0 the flat brown faces and flat step colour as before."));
static TAutoConsoleVariable<float> CVarYardBattery(TEXT("s47.saro.YardBattery"), .35f,
 TEXT("PT160-DARK-20261121: the yard's step lights and post caps on their battery in a power cut: this share of their light at night whatever SARO's power (0: dark with SARO, as before)."));

namespace
{
 // All in SARO's Three metres. The pad (ServiceYard.ts slabBox 6.6..13.0 x 3.4..12.4) has its top at 0, the ground at -0.6.
 constexpr double PadTop = 0, Ground = -.6, Rise = .15, Tread = .3, Run = 3 * Tread, Body = .27, MaxStep = .3;
 constexpr double SlabBottom = -.70, RailH = 1.05, RailMid = 1.05 * .55, PostR = .025, RodR = .022;
 // A flight down off the pad: along X (east or west side) or along Z (the north edge), from Edge one Run outward (Dir), across A0..A1.
 struct FFlight
 {
  const TCHAR* Id; bool bAlongX; double Edge; int32 Dir; double A0, A1; bool bNeedsCut;
  FVector Lamp; FVector LampOut; FVector2D Post;
 };
 const FFlight Flights[] = {
  // north-east corner: x 11.05..12.95 down north from z 3.4 to the ground strip between the landing and the lab, then east (gEast)
  { TEXT("yard:neSteps"), false, 3.4, -1, 11.05, 12.95, false, FVector(11.0, -.32, 2.95), FVector(1, 0, 0), FVector2D(13.0, 3.4) },
  // east side, the middle of the pad, down to gEast
  { TEXT("yard:eastSteps"), true, 13.0, 1, 7.3, 8.7, true, FVector(13.0, -.32, 7.12), FVector(1, 0, 0), FVector2D(13.0, 8.7) },
  // west side, south of the generator's housing (z 7.05..9.75) and north of the pad's lamp post (z 11.47): up from the pocket
  { TEXT("yard:westSteps"), true, 6.6, -1, 10.1, 11.3, true, FVector(6.6, -.32, 9.93), FVector(-1, 0, 0), FVector2D(6.6, 10.1) },
 };
 // The ground strip north of the NE flight (x 11..13, z 1..2.5: the landing's east railing to the west, the lab's south wall to the north).
 const FBox2D NEStrip(FVector2D(11.0, 1.0), FVector2D(13.05, 2.5));
 struct FZone { const TCHAR* Id; double X0, X1, Z0, Z1; int32 Flight; };
 // Where two zones join they overlap by more than a body's width (ServiceYard.ts: the player must fit inside one at every step).
 const FZone Zones[] = {
  { TEXT("yard:neSteps"), 11.05, 13.0, 1.05, 3.7, 0 }, { TEXT("yard:neStrip"), 11.05, 14.2, 1.05, 2.6, 0 },
  { TEXT("yard:eastSteps"), 12.1, 14.2, 7.3, 8.7, 1 },
  { TEXT("yard:westSteps"), 5.3, 7.5, 10.1, 11.3, 2 },
 };
 struct FLine { double X, Z0, Z1; };
 const FLine Lines[] = { { 13.0, 3.4, 12.4 }, { 6.6, 3.4, 12.4 } };

 struct FState
 {
  bool bBuilt = false, bRailsCut = false, bSides = false, bLastOn = true, bLastShown = true;
  float LastPower = -1;
  int32 Parent = INDEX_NONE;
  TArray<TWeakObjectPtr<UPrimitiveComponent>> Parts, Rails, Fill, OldTreads, Dock;
  TArray<TWeakObjectPtr<UPointLightComponent>> Lights; TArray<float> Lumens;
  TArray<TWeakObjectPtr<UMaterialInstanceDynamic>> Lenses;
  TArray<FString> ZoneIds;
 };
 TMap<TWeakObjectPtr<AS47Web>, FState> States;

 FState* Find(const AS47Web* W) { return W ? States.Find(TWeakObjectPtr<AS47Web>(const_cast<AS47Web*>(W))) : nullptr; }

 // The flight's floor: the treads' line from the pad's edge to the ground one Run out, and a little past onto the ground.
 bool FlightFloor(const FFlight& F, double X, double Z, double& OutY)
 {
  const double Along = F.bAlongX ? X : Z, Across = F.bAlongX ? Z : X;
  const double S = (Along - F.Edge) * F.Dir;
  if (S < 0 || S > Run + .1 || Across < F.A0 - .05 || Across > F.A1 + .05) return false;
  OutY = PadTop + (Ground - PadTop) * FMath::Clamp(S / Run, 0.0, 1.0);
  return true;
 }
 bool PureFloor(double X, double Z, bool bSides, double& OutY)
 {
  for (const FFlight& F : Flights) if ((bSides || !F.bNeedsCut) && FlightFloor(F, X, Z, OutY)) return true;
  if (NEStrip.IsInside(FVector2D(X, Z))) { OutY = Ground; return true; }
  return false;
 }
 float NightFactor(AS47Web* W)
 {
  // (as FS47SaroArrival::Update: dark from 17:30 to 18:45, light again from 06:00 to 07:00)
  const US47Main* M = US47Main::Get(W);
  const double Hour = M && M->Story ? S47Timeline::Day(M->Story->Clock()) / 3600 : 12;
  return Hour < 6 ? 1.f : Hour < 7 ? float(7 - Hour) : float(FMath::Clamp((Hour - 17.5) / 1.25, 0., 1.));
 }

 struct FKit
 {
  AS47Web* W = nullptr; FState* S = nullptr;
  UStaticMesh* Cube = nullptr, * Cylinder = nullptr;
  UMaterialInterface* Concrete = nullptr, * Paint = nullptr, * Dark = nullptr, * Steel = nullptr;
  UStaticMeshComponent* Piece(UStaticMesh* Mesh, UMaterialInterface* Mat, const FVector& At, const FRotator& Turn, const FVector& Scale,
   const TCHAR* Name, TArray<TWeakObjectPtr<UPrimitiveComponent>>& Into, bool bShadow = true) const
  {
   auto* C = NewObject<UStaticMeshComponent>(W, MakeUniqueObjectName(W, UStaticMeshComponent::StaticClass(), FName(Name)));
   C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(Mesh); C->SetMaterial(0, Mat);
   C->SetupAttachment(W->Node(S->Parent)->Comp.Get());
   C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCollisionResponseToAllChannels(ECR_Ignore);
   C->SetCastShadow(bShadow);
   C->RegisterComponent();
   C->SetWorldLocationAndRotation(S47Three::ToUE(At), Turn); C->SetWorldScale3D(Scale);
   W->AdoptNode(C, S->Parent, FString(TEXT("yardReadable:")) + Name);
   Into.Add(C);
   return C;
  }
  /** A box by its Three centre and size (metres). */
  UStaticMeshComponent* Box(const FVector& At, const FVector& Size, UMaterialInterface* Mat, const TCHAR* Name, TArray<TWeakObjectPtr<UPrimitiveComponent>>& Into) const
  { return Piece(Cube, Mat, At, FRotator::ZeroRotator, S47Three::DirToUE(Size), Name, Into); }
  /** A box in the FAB concrete slab (metre-true UVs) by its Three centre and size; nullptr (nothing built) when the slab asset is missing. */
  UStaticMeshComponent* Skin(const FVector& At, const FVector& Size, const TCHAR* Name, TArray<TWeakObjectPtr<UPrimitiveComponent>>& Into) const
  {
   UStaticMesh* Mesh = S47SaroBatchB::ConcreteBox(W, S47Three::DirToUE(Size) * 50.);
   return Mesh ? Piece(Mesh, Mesh->GetMaterial(0), At, FRotator::ZeroRotator, FVector::OneVector, Name, Into) : nullptr;
  }
  void Post(double X, double Z, TArray<TWeakObjectPtr<UPrimitiveComponent>>& Into) const
  { Piece(Cylinder, Steel, FVector(X, PadTop + RailH * .5, Z), FRotator::ZeroRotator, FVector(PostR * 2, PostR * 2, RailH), TEXT("YardRailPost"), Into); }
  /** The two rods of a railing along Z at x, from z0 to z1. */
  void Rods(double X, double Z0, double Z1, TArray<TWeakObjectPtr<UPrimitiveComponent>>& Into) const
  {
   for (const double Y : { RailH, RailMid })
    Piece(Cylinder, Steel, FVector(X, PadTop + Y, (Z0 + Z1) * .5), FRotator(0, 0, 90), FVector(RodR * 2, RodR * 2, Z1 - Z0), TEXT("YardRailRod"), Into);
  }
  /** One railing run as props.ts railing() draws it: a post at least every two metres, both ends included. */
  void Railing(double X, double Z0, double Z1, TArray<TWeakObjectPtr<UPrimitiveComponent>>& Into) const
  {
   const int32 N = FMath::Max(1, FMath::RoundToInt((Z1 - Z0) / 2));
   for (int32 I = 0; I <= N; ++I) Post(X, FMath::Lerp(Z0, Z1, double(I) / N), Into);
   Rods(X, Z0, Z1, Into);
  }
  UMaterialInstanceDynamic* Lens() const
  {
   UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque"));
   if (!Base) return nullptr;
   UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(Base, W);
   M->SetVectorParameterValue(TEXT("Color"), FLinearColor(.75f, .66f, .5f)); M->SetScalarParameterValue(TEXT("NativeLighting"), 1);
   M->SetScalarParameterValue(TEXT("Roughness"), .3f); M->SetScalarParameterValue(TEXT("Metalness"), 0);
   M->SetVectorParameterValue(TEXT("Emissive"), FLinearColor(1.f, .78f, .5f)); M->SetScalarParameterValue(TEXT("EmissivePower"), 0);
   S->Lenses.Add(M);
   return M;
  }
  void Light(const FVector& At, float Lumens, float ReachCm)
  {
   auto* L = NewObject<UPointLightComponent>(W, MakeUniqueObjectName(W, UPointLightComponent::StaticClass(), FName(TEXT("YardReadableLight"))));
   L->SetupAttachment(W->Node(S->Parent)->Comp.Get()); L->SetMobility(EComponentMobility::Movable);
   L->SetIntensityUnits(ELightUnits::Lumens); L->SetIntensity(0); L->SetLightColor(FLinearColor(1.f, .8f, .55f));
   L->SetAttenuationRadius(ReachCm); L->SetSourceRadius(2.f); L->SetSoftSourceRadius(0);
   // Small and low: no shadows of their own and nothing in the fog, so nothing reaches the sky.
   L->SetCastShadows(false); L->SetVolumetricScatteringIntensity(0.f); L->SetAffectTranslucentLighting(false);
   L->SetVisibility(false); L->RegisterComponent(); L->SetWorldLocation(S47Three::ToUE(At));
   S->Lights.Add(L); S->Lumens.Add(Lumens);
  }
  /** A lit cap on a railing post: a small cast housing with a warm lens, and its light just over it. */
  void LitPost(const FVector2D& P)
  {
   Box(FVector(P.X, PadTop + RailH + .035, P.Y), FVector(.085, .06, .085), Dark, TEXT("YardPostCap"), S->Parts);
   if (UMaterialInstanceDynamic* M = Lens()) Box(FVector(P.X, PadTop + RailH + .085, P.Y), FVector(.065, .04, .065), M, TEXT("YardPostLens"), S->Parts);
   Light(FVector(P.X, PadTop + RailH + .16, P.Y), 45.f, 300.f);
  }
  /** A step light low in the retaining face beside the flight, looking out over the treads. */
  void StepLight(const FFlight& F)
  {
   const FVector Out = F.LampOut;
   const bool bX = FMath::Abs(Out.X) > .5;
   Box(F.Lamp + Out * .015, bX ? FVector(.03, .09, .17) : FVector(.17, .09, .03), Dark, TEXT("YardStepLightHousing"), S->Parts);
   if (UMaterialInstanceDynamic* M = Lens()) Box(F.Lamp + Out * .032, bX ? FVector(.006, .035, .12) : FVector(.12, .035, .006), M, TEXT("YardStepLightLens"), S->Parts);
   Light(F.Lamp + Out * .12, 30.f, 230.f);
  }
  void BuildFlight(const FFlight& F)
  {
   for (int32 K = 0; K < 3; ++K)
   {
    const double Top = PadTop - Rise * (K + 1), Mid = F.Edge + F.Dir * (Tread * K + Tread * .5), Nose = F.Edge + F.Dir * (Tread * (K + 1) - .025);
    const double Across = (F.A0 + F.A1) * .5, Wide = F.A1 - F.A0, H = Top - SlabBottom;
    const FVector TreadAt = F.bAlongX ? FVector(Mid, SlabBottom + H * .5, Across) : FVector(Across, SlabBottom + H * .5, Mid);
    const FVector TreadSize = F.bAlongX ? FVector(Tread, H, Wide) : FVector(Wide, H, Tread);
    // (DOCK-CONCRETE-20261204: the slab's concrete for the tread; the flat one stays under s47.look.DockConcrete 0)
    Box(TreadAt, TreadSize, Concrete, TEXT("YardStepTread"), S->OldTreads);
    Skin(TreadAt, TreadSize, TEXT("YardStepTreadSlab"), S->Dock);
    Box(F.bAlongX ? FVector(Nose, Top + .002, Across) : FVector(Across, Top + .002, Nose),
     F.bAlongX ? FVector(.05, .004, Wide - .04) : FVector(Wide - .04, .004, .05), Paint, TEXT("YardStepNosing"), S->Parts);
   }
   StepLight(F);
   LitPost(F.Post);
  }
 };

 bool MakeKit(AS47Web* W, FState& S, FKit& K)
 {
  K.W = W; K.S = &S;
  K.Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
  K.Cylinder = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
  UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque"));
  if (!K.Cube || !K.Cylinder || !Base || S.Parent < 0 || !W->Node(S.Parent) || !W->Node(S.Parent)->Comp.IsValid()) return false;
  auto Mat = [&](const FLinearColor& C, float Rough, float Metal)
  {
   UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(Base, W);
   M->SetVectorParameterValue(TEXT("Color"), C); M->SetScalarParameterValue(TEXT("NativeLighting"), 1);
   M->SetScalarParameterValue(TEXT("Roughness"), Rough); M->SetScalarParameterValue(TEXT("Metalness"), Metal); M->SetScalarParameterValue(TEXT("EmissivePower"), 0);
   return M;
  };
  // the slab's own concrete (manifest material 139's colour), a worn safety yellow, and dark cast metal for the lamp housings
  K.Concrete = Mat(FLinearColor(.45f, .40f, .31f), .92f, 0.f);
  K.Paint = Mat(FLinearColor(.66f, .46f, .06f), .55f, 0.f);
  K.Dark = Mat(FLinearColor(.035f, .037f, .04f), .6f, .4f);
  // the railings' own steel: the yard's steel batch (g234), as the original posts and rods have it
  for (int32 I = 0; I < W->PartCount() && !K.Steel; ++I)
   if (const FS47WebNode* N = W->Node(I); N && N->Geo == 234)
    if (auto* C = Cast<UStaticMeshComponent>(N->Comp.Get())) K.Steel = C->GetMaterial(0);
  if (!K.Steel) K.Steel = Mat(FLinearColor(.2f, .227f, .242f), .4f, .8f);
  return true;
 }

 void AddZones(AS47Web* W, FState& S, bool bSides)
 {
  TArray<FS47Rect>& Walk = W->ZonesMutable(TEXT("saro"));
  for (const FZone& Z : Zones)
  {
   if (Flights[Z.Flight].bNeedsCut != bSides || S.ZoneIds.Contains(Z.Id)) continue;
   FS47Rect R; R.MinX = Z.X0; R.MaxX = Z.X1; R.MinZ = Z.Z0; R.MaxZ = Z.Z1; R.Id = Z.Id; R.bEnabled = S47SaroYard::Enabled();
   Walk.Add(R); S.ZoneIds.Add(Z.Id);
  }
 }

 /** The flights that need the railings open, and the railings rebuilt with those openings (and their fill pieces for s47.saro.YardReadable 0). */
 void BuildSides(AS47Web* W, FState& S)
 {
  if (S.bSides || !S.bBuilt || !S.bRailsCut) return;
  FKit K; if (!MakeKit(W, S, K)) return;
  for (const FLine& L : Lines)
  {
   double From = L.Z0;
   for (const FFlight& F : Flights)
   {
    if (!F.bNeedsCut || !F.bAlongX || FMath::Abs(F.Edge - L.X) > .01) continue;
    K.Railing(L.X, From, F.A0, S.Rails);
    K.Rods(L.X, F.A0, F.A1, S.Fill);
    From = F.A1;
   }
   K.Railing(L.X, From, L.Z1, S.Rails);
  }
  for (const FFlight& F : Flights) if (F.bNeedsCut) K.BuildFlight(F);
  AddZones(W, S, true);
  S.bSides = true; S.LastPower = -1;
  UE_LOG(LogS47SaroYard, Display, TEXT("S47: SARO yard readable: the pad's east and west railings rebuilt with openings at z %.1f..%.1f and %.1f..%.1f, flights down both sides"),
   Flights[1].A0, Flights[1].A1, Flights[2].A0, Flights[2].A1);
 }
}

namespace S47SaroYard
{
bool Enabled() { return CVarYardReadable.GetValueOnGameThread() != 0; }

TArray<FBox> RailCutBoxes()
{
 TArray<FBox> Out;
 if (!Enabled()) return Out;
 // Each line: six posts (two with the rods' end caps) and the two rods, 192 triangles, every vertex within 3 cm of the line
 // (measured on the export's geo_001.glb, mesh g234; nothing else of the batch has all three corners in these boxes).
 for (const FLine& L : Lines) Out.Add(FBox(FVector(L.X - .05, -.05, L.Z0 - .07), FVector(L.X + .05, RailH + .07, L.Z1 + .07)));
 return Out;
}

void RailsCut(AS47Web* W)
{
 if (!W) return;
 FState& S = States.FindOrAdd(W);
 S.bRailsCut = true;
 BuildSides(W, S);
}

void Build(AS47Web* W)
{
 if (!W || !W->IsLoaded()) return;
 FState& S = States.FindOrAdd(W);
 if (S.bBuilt) return;
 if (!Enabled() && !S.bRailsCut) { UE_LOG(LogS47SaroYard, Display, TEXT("S47: SARO yard readable off (s47.saro.YardReadable 0): the yard as exported")); return; }
 S.Parent = W->Handle(TEXT("yard.group"));
 FKit K;
 if (!MakeKit(W, S, K)) { UE_LOG(LogS47SaroYard, Warning, TEXT("S47: SARO yard readable: no yard group or basic shapes; the yard stays as it was")); return; }
 S.bBuilt = true;
 // The north-east flight needs no cut: no railing stands on that edge.
 K.BuildFlight(Flights[0]);
 // Safety yellow along the pad's two long top edges and a band down their outer faces (not where a flight stands against them).
 for (const FLine& L : Lines)
 {
  const double In = L.X > 10 ? -1 : 1;
  K.Box(FVector(L.X + In * .04, PadTop + .002, (L.Z0 + L.Z1) * .5), FVector(.08, .004, L.Z1 - L.Z0), K.Paint, TEXT("YardEdgePaint"), S.Parts);
  double From = L.Z0;
  for (const FFlight& F : Flights)
  {
   if (!F.bAlongX || FMath::Abs(F.Edge - L.X) > .01) continue;
   K.Box(FVector(L.X - In * .004, PadTop - .05, (From + F.A0) * .5), FVector(.008, .10, F.A0 - From), K.Paint, TEXT("YardEdgeBand"), S.Parts);
   // (with s47.saro.YardReadable 0 the face behind a flight shows bare concrete, as before; the band there goes with the flight)
   K.Box(FVector(L.X - In * .004, PadTop - .05, (F.A0 + F.A1) * .5), FVector(.008, .10, F.A1 - F.A0), K.Paint, TEXT("YardEdgeBandGap"), S.Fill);
   From = F.A1;
  }
  K.Box(FVector(L.X - In * .004, PadTop - .05, (From + L.Z1) * .5), FVector(.008, .10, L.Z1 - From), K.Paint, TEXT("YardEdgeBand"), S.Parts);
 }
 // DOCK-CONCRETE-20261204: the pad's outer faces (west, east, north) were the export's flat brown box; a 3 mm skin of the slab over them,
 // from the ground (-0.6) to the top, under the yellow band (which stands 8 mm out). Collision untouched (the pieces have none).
 {
  const double X0 = 6.6, X1 = 13.0, Z0 = 3.4, Skin = .003, Drop = -Ground, MidY = PadTop + Ground * .5;
  K.Skin(FVector(X0 - Skin * .5, MidY, (Z0 + 12.4) * .5), FVector(Skin, Drop, 12.4 - Z0), TEXT("YardPadFaceW"), S.Dock);
  K.Skin(FVector(X1 + Skin * .5, MidY, (Z0 + 12.4) * .5), FVector(Skin, Drop, 12.4 - Z0), TEXT("YardPadFaceE"), S.Dock);
  K.Skin(FVector((X0 + X1) * .5, MidY, Z0 - Skin * .5), FVector(X1 - X0, Drop, Skin), TEXT("YardPadFaceN"), S.Dock);
 }
 AddZones(W, S, false);
 BuildSides(W, S);
 S.LastPower = -1;
 UE_LOG(LogS47SaroYard, Display, TEXT("S47: SARO yard readable: north-east flight x %.2f..%.2f, yellow edges, %d small lights; railing openings %s"),
  Flights[0].A0, Flights[0].A1, S.Lights.Num(), S.bSides ? TEXT("built") : TEXT("wait for the steel batch's cut"));
}

void Update(AS47Web* W)
{
 FState* S = Find(W);
 if (!S || !S->bBuilt) return;
 const bool bOn = Enabled(), bShown = W->Area() == TEXT("saro");
 const float Power = bOn && bShown ? LightLevel(NightFactor(W), S47ExteriorFixtures::SaroPower(W), CVarYardBattery.GetValueOnGameThread()) : 0.f;
 // (every frame, as FS47SaroArrival::Update: an area's own visibility pass must not bring back what the cvar put away)
 for (const auto& P : S->Parts) if (UPrimitiveComponent* C = P.Get()) C->SetVisibility(bShown && bOn, false);
 const bool bDock = CVarDockConcrete.GetValueOnGameThread() != 0;
 for (const auto& P : S->Dock) if (UPrimitiveComponent* C = P.Get()) C->SetVisibility(bShown && bOn && bDock, false);
 for (const auto& P : S->OldTreads) if (UPrimitiveComponent* C = P.Get()) C->SetVisibility(bShown && bOn && !(bDock && S->Dock.Num() > 0), false);
 for (const auto& P : S->Rails) if (UPrimitiveComponent* C = P.Get()) C->SetVisibility(bShown, false);
 // the rods across the openings and the paint behind the flights: with the cvar off, or while the side flights wait for the cut
 for (const auto& P : S->Fill) if (UPrimitiveComponent* C = P.Get()) C->SetVisibility(bShown && (!bOn || !S->bSides), false);
 if (bOn != S->bLastOn || bShown != S->bLastShown)
 {
  for (FS47Rect& R : W->ZonesMutable(TEXT("saro"))) if (S->ZoneIds.Contains(R.Id)) R.bEnabled = bOn;
  S->bLastOn = bOn; S->bLastShown = bShown; S->LastPower = -1;
 }
 if (FMath::Abs(Power - S->LastPower) < .002f) return;
 S->LastPower = Power;
 for (int32 I = 0; I < S->Lights.Num(); ++I) if (UPointLightComponent* L = S->Lights[I].Get())
 { L->SetVisibility(Power > .0001f); L->SetIntensity(S->Lumens[I] * Power); }
 for (const auto& M : S->Lenses) if (UMaterialInstanceDynamic* D = M.Get()) D->SetScalarParameterValue(TEXT("EmissivePower"), 3.f * Power);
}

float LightLevel(float Night, float SaroPower, float Battery)
{
 return FMath::Clamp(Night, 0.f, 1.f) * FMath::Max(FMath::Clamp(SaroPower, 0.f, 1.f), FMath::Clamp(Battery, 0.f, 1.f));
}

bool FloorAt(const AS47Web* W, double X, double Z, double& OutY)
{
 const FState* S = Find(W);
 if (!S || !S->bBuilt || !S->bLastOn) return false;
 return PureFloor(X, Z, S->bSides, OutY);
}

bool SelfTest(TArray<FString>& Out)
{
 bool OK = true;
 auto C = [&](bool B, const FString& T) { OK &= B; Out.Add(FString(B ? TEXT("PASS ") : TEXT("FAIL ")) + TEXT("YARD-READABLE: ") + T); };
 // The yard's walk as exported (ServiceYard.ts and Grounds.ts zones and colliders near the pad; the lab's inside is left out), the truck parked.
 struct FR { double X0, X1, Z0, Z1; };
 const FR BaseZones[] = { { 6.3, 11, -.6, 3.4 }, { 8, 11, -19.55, .5 }, { 10.2, 12.7, -1.9, -.5 }, { 6.6, 13, 2.7, 12.4 }, { 2.65, 6.55, 5.95, 20 },
  { -27.7, 6.55, 11.15, 34 }, { -27.7, 46, 16.65, 34 }, { 13.05, 20.15, 1.05, 34 }, { 13.05, 46, 5.95, 34 }, { 6.9, 12.7, 11.5, 17.5 } };
 const FR Colliders[] = { { 1.68, 3.52, 2.08, 3.02 }, { 4.05, 4.71, 3.55, 4.5 }, { 7.85, 9.95, 5.25, 10.75 }, { 6.3, 9.4, 3.35, 3.45 }, { 10.95, 11.05, 2.6, 3.45 },
  { 6.72, 6.98, 11.47, 11.73 }, { 15.65, 18.35, .05, .85 }, { 6.45, 7.12, 2.7, 3.3 }, { 3.7, 4.9, 7.05, 9.75 }, { 6.15, 6.45, 16.75, 17.05 }, { 13.15, 13.45, 16.75, 17.05 } };
 // US47Night::SaroFloorAt's raised floors near the pad, and the truck ramp down to the ground
 const FR Raised[] = { { 6.3, 11, -.6, 3.4 }, { 8, 11, -19.6, -.6 }, { 11, 12.6, -13.4, -8.6 }, { 11, 12.6, -1.9, -.6 }, { 6.6, 13, 3.4, 12.4 }, { 12.6, 19.2, -6, 1 } };
 auto Floor = [&](double X, double Z, bool bReadable)
 {
  double Y = 0;
  if (bReadable && PureFloor(X, Z, true, Y)) return Y;
  for (const FR& B : Raised) if (X >= B.X0 && X <= B.X1 && Z >= B.Z0 && Z <= B.Z1) return PadTop;
  if (X >= 6.6 && X <= 13 && Z >= 12.4 && Z <= 16.7) return Ground * FMath::Clamp((Z - 12.4) / 4.2, 0.0, 1.0);
  return Ground;
 };
 auto Walkable = [&](double X, double Z, bool bReadable)
 {
  bool bIn = false;
  for (const FR& B : BaseZones) bIn |= X >= B.X0 + Body && X <= B.X1 - Body && Z >= B.Z0 + Body && Z <= B.Z1 - Body;
  if (bReadable) for (const FZone& B : Zones) bIn |= X >= B.X0 + Body && X <= B.X1 - Body && Z >= B.Z0 + Body && Z <= B.Z1 - Body;
  if (!bIn) return false;
  for (const FR& B : Colliders) if (X > B.X0 - Body && X < B.X1 + Body && Z > B.Z0 - Body && Z < B.Z1 + Body) return false;
  return true;
 };
 // 5 cm cells over x 2..21, z -1..22; a move may climb or drop at most a stair's share over 5 cm (a 0.6 m slab side never)
 constexpr double Cell = .05, X0 = 2, Z0 = -1; constexpr int32 NX = 381, NZ = 461;
 auto Walk = [&](const FVector2D& From, bool bReadable, TFunctionRef<bool(double, double)> Goal)
 {
  TArray<int32> Dist; Dist.Init(-1, NX * NZ);
  const int32 SX = FMath::RoundToInt((From.X - X0) / Cell), SZ = FMath::RoundToInt((From.Y - Z0) / Cell);
  if (SX < 0 || SX >= NX || SZ < 0 || SZ >= NZ || !Walkable(X0 + SX * Cell, Z0 + SZ * Cell, bReadable)) return -2.0;
  TArray<int32> Queue; Queue.Reserve(NX * NZ); Queue.Add(SZ * NX + SX); Dist[SZ * NX + SX] = 0;
  for (int32 Head = 0; Head < Queue.Num(); ++Head)
  {
   const int32 Here = Queue[Head], HX = Here % NX, HZ = Here / NX;
   const double PX = X0 + HX * Cell, PZ = Z0 + HZ * Cell;
   if (Goal(PX, PZ)) return Dist[Here] * Cell;
   const double PY = Floor(PX, PZ, bReadable);
   for (const FIntPoint D : { FIntPoint(1, 0), FIntPoint(-1, 0), FIntPoint(0, 1), FIntPoint(0, -1) })
   {
    const int32 TX = HX + D.X, TZ = HZ + D.Y;
    if (TX < 0 || TX >= NX || TZ < 0 || TZ >= NZ || Dist[TZ * NX + TX] >= 0) continue;
    const double QX = X0 + TX * Cell, QZ = Z0 + TZ * Cell;
    if (!Walkable(QX, QZ, bReadable) || FMath::Abs(Floor(QX, QZ, bReadable) - PY) > Rise * Cell / Tread * 2 + 1e-6) continue;
    Dist[TZ * NX + TX] = Dist[Here] + 1; Queue.Add(TZ * NX + TX);
   }
  }
  return -1.0;
 };
 // the stairs themselves: risers well under a stride (the walker's side step, Lift + 0.3), openings wider than a body
 C(Rise <= MaxStep && Run >= -Ground * 1.2 && FMath::IsNearlyEqual(Rise * 4, -Ground), FString::Printf(TEXT("four risers of %.2f m (max step %.2f m) over a %.2f m run"), Rise, MaxStep, Run));
 for (const FFlight& F : Flights)
 {
  C(F.A1 - F.A0 >= 2 * Body + .3, FString::Printf(TEXT("%s: opening %.2f m for a body of %.2f m"), F.Id, F.A1 - F.A0, 2 * Body));
  double Top = 1, Foot = 1;
  const double MidA = (F.A0 + F.A1) * .5;
  const bool bFloor = FlightFloor(F, F.bAlongX ? F.Edge : MidA, F.bAlongX ? MidA : F.Edge, Top) && FlightFloor(F, F.bAlongX ? F.Edge + F.Dir * Run : MidA, F.bAlongX ? MidA : F.Edge + F.Dir * Run, Foot);
  C(bFloor && FMath::IsNearlyEqual(Top, PadTop) && FMath::IsNearlyEqual(Foot, Ground), FString::Printf(TEXT("%s: the floor runs from the pad's top to the ground"), F.Id));
 }
 // every trap spot from playtest N1: a way out to the open yard, and down or up within a few metres
 struct FTrap { const TCHAR* Name; FVector2D At; double Near; };
 const FTrap Traps[] = { { TEXT("generator pocket"), FVector2D(5.45, 6.4), 8 }, { TEXT("pad's north-east niche"), FVector2D(12.6, 3.9), 5 }, { TEXT("pad behind the east railing"), FVector2D(12.6, 10.5), 5 } };
 const auto Open = [](double, double PZ) { return PZ >= 20; };
 for (const FTrap& T : Traps)
 {
  const bool bLow = Floor(T.At.X, T.At.Y, true) < -.3;
  // (the other level: the pad's top from the pocket; the ground east of the pad from on it)
  const auto Other = [&](double PX, double PZ) { return bLow ? (PX >= 6.9 && PX <= 12.7 && PZ >= 3.4 && PZ <= 12.2 && Floor(PX, PZ, true) > -.01) : (PX >= 13.5 && Floor(PX, PZ, true) < -.59); };
  const double ToOpen = Walk(T.At, true, Open), Near = Walk(T.At, true, Other), Before = Walk(T.At, false, Other);
  C(ToOpen >= 0, FString::Printf(TEXT("%s (%.2f, %.2f): the open yard in %.1f m"), T.Name, T.At.X, T.At.Y, ToOpen));
  C(Near >= 0 && Near <= T.Near, FString::Printf(TEXT("%s: %s in %.1f m (was %s)"), T.Name, bLow ? TEXT("up onto the pad") : TEXT("down to the ground east"), Near,
   Before < 0 ? TEXT("no way within the yard") : *FString::Printf(TEXT("%.1f m"), Before)));
 }
 // PT160-DARK-20261121: in a cut the step lights stay on at the battery's share at night, full with SARO's power, nothing by day
 C(LightLevel(1, 0, .35f) > .3f && LightLevel(1, 0, .35f) < .5f && LightLevel(1, 1, .35f) == 1.f && LightLevel(0, 0, .35f) == 0.f && LightLevel(1, 0, 0) == 0.f,
  TEXT("PT160-DARK: the step lights fall back to a dim battery light in a power cut at night (0.35 of full), full with power, off by day"));
 return OK;
}
}
