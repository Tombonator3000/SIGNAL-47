// SARO-BATCHB-20261126: SARO's lot and yard web models replaced with imported FAB and free assets (S47SaroBatchB.h).
#include "S47SaroBatchB.h"
#include "S47Fab1116.h"
#include "S47Flora.h"
#include "S47SaroSurfaces.h"
#include "S47Three.h"
#include "S47Web.h"
#include "Components/DecalComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/PackageName.h"
#include "RenderUtils.h"
#include "StaticMeshResources.h"
#include "UObject/StrongObjectPtr.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47SaroBatchB, Log, All);

static TAutoConsoleVariable<int32> CVarSaroBatchB(TEXT("s47.saro.BatchB"), 1,
 TEXT("SARO-BATCHB-20261126: 1 (default) SARO's lot and yard in imported FAB/free assets (decals, pad slab, kerbs, wheel stops, lines, ")
 TEXT("railings, ground cover); 0 every part as it was. Sub-switches s47.saro.BatchB.Ground, .Kerbs, .Flora."));
static TAutoConsoleVariable<int32> CVarSaroBatchBGround(TEXT("s47.saro.BatchB.Ground"), 1,
 TEXT("SARO-BATCHB-20261126: 1 (default) oil, patches and debris on SARO's asphalt and the truck pad's top in the FAB concrete slab; 0 as it was."));
static TAutoConsoleVariable<int32> CVarSaroBatchBKerbs(TEXT("s47.saro.BatchB.Kerbs"), 1,
 TEXT("SARO-BATCHB-20261126: 1 (default) the lot's kerbs and wheel stops in the FAB concrete slab, 10 cm bay lines, galvanised railings; 0 as it was."));
static TAutoConsoleVariable<int32> CVarSaroBatchBFlora(TEXT("s47.saro.BatchB.Flora"), 1,
 TEXT("SARO-BATCHB-20261126: 1 (default) SARO's ground cover in real grass, sage and rock models instead of the web cards, no stain cards; 0 as it was."));

static TAutoConsoleVariable<int32> CVarSaroBatchBNoPatch(TEXT("s47.saro.BatchB.NoPatch"), 1,
 TEXT("SARO-HERO round 7: 1 (default) none of the large asphalt-patch decals on SARO's lot (on the wet tar they read as pasted dry discs); 0 as batch B laid them. Read when the lot is built."));

namespace S47SaroBatchBLocal
{
 // All in SARO's Three metres (x east, y up, z south), as S47SaroArrival and S47SaroYardReadable.
 constexpr double AsphaltY = S47SaroSurfaces::Height;   // the lot's visual top, -0.576 (gameplay floor -0.600 untouched)
 constexpr double EdgeClear = 3.0;                      // nothing of this within 3 m of the asphalt's edge (SARO-HERO dresses it)
 constexpr double PadSkinY = .002;                      // the truck pad's top is 0; the yard's yellow edge paint stands to +0.004
 struct FRect
 {
  double X0, X1, Z0, Z1;
  bool Has(double X, double Z, double Grow = 0) const { return X > X0 - Grow && X < X1 + Grow && Z > Z0 - Grow && Z < Z1 + Grow; }
 };
 // SARO-HERO's hand-placed foreground (Fable, S47SaroHeroDress): the dusk frame and the night frame, plus visitor stalls cleanly kept oil-free.
 const FRect HeroBoxes[] = { { 22, 40, 24, 32 }, { 1, 17, 17, 22 }, { -18.5, -7.5, 10.5, 20.5 } };
 // S47SaroFixes' walks (the arrival's concrete route): a kerb is widened away from them.
 const FRect Walks[] = { { -20, -9.4, 5.1, 6.3 }, { -12.2, -11, 6.3, 10.5 }, { -8.725, -7.8, 10.5, 20.5 }, { -8.3, 5.95, 11.65, 12.75 },
  { 4.85, 5.95, 12.75, 17.7 }, { 5.95, 7.3, 16.6, 17.7 }, { 20.1, 39.8, 5.9, 6.5 } };
 // The truck pad's flat top (ServiceYard.ts slabBox, S47SaroYardReadable: x 6.6..13.0, z 3.4..12.4, its top at 0; web node 385, geo 233).
 const FRect Pad = { 6.6, 13.0, 3.4, 12.4 };
 // The asphalt's extent (S47SaroSurfaceGeometry.inl, AsphaltVertices: 191 triangles).
 const FRect AsphaltExtent = { -20.4, 39.8, 6.5, 27.0 };

 const TCHAR* const SlabPath = TEXT("/Game/Licensed/Fab20261126/Surfaces/MI_Fab1126_ConcreteSlab.MI_Fab1126_ConcreteSlab");
 const TCHAR* const SteelPath = TEXT("/Game/SubstationDetail/Materials/M_SubstationDetail_GalvanizedSteel.M_SubstationDetail_GalvanizedSteel");
 // MI_Fab1126_ConcreteSlab: M_TR_Surface, UVScale = 1 / 2 m (Tools/fab20261126/import_assets.py). S47SaroSurfaces::Flat's UVs run
 // one unit per 3.6 m, so the pad's copy takes 1.8 for the same 2 m tile (about 1024 px/m, ART_BIBLE section 3).
 constexpr float PadUVScale = 1.8f;

 // The FAB 16 Nov decals (as S47Fab1116's Kinds: their size on the ground per unit of length, along the texture's width and height)
 // and the lengths here: oil 0.6-1.25 x 1.2-2.5 m, large oil 3.2-4 m, patches 2.5-4 m, debris 1.5-3 m (all 2K: about 700-1000 px/m).
 struct FDecalKind { const TCHAR* Path; double U, V, LenMin, LenMax, Share; };
 const FDecalKind DecalKinds[] = {
  { TEXT("/Game/Licensed/Fab20261116/Decals/M_Fab1116_Decal_OilStain.M_Fab1116_Decal_OilStain"), .5, 1., 1.2, 2.5, .40 },
  { TEXT("/Game/Licensed/Fab20261116/Decals/M_Fab1116_Decal_LargeOilStain.M_Fab1116_Decal_LargeOilStain"), 2., 1., 1.6, 2.0, .10 },
  { TEXT("/Game/Licensed/Fab20261116/Decals/M_Fab1116_Decal_AsphaltPatch.M_Fab1116_Decal_AsphaltPatch"), .5, .5, 5., 8., .30 },
  { TEXT("/Game/Licensed/Fab20261116/Decals/M_Fab1116_Decal_RoadDebris.M_Fab1116_Decal_RoadDebris"), 1., 1., 1.5, 3., .20 } };
 constexpr int32 DecalKindCount = UE_ARRAY_COUNT(DecalKinds);
 constexpr int32 DecalBudget = 12;
 constexpr uint32 DecalSeed = 0x5a40b26u;
 struct FSpot { double X = 0, Z = 0, Yaw = 0, Len = 1; int32 Kind = 0; };

 uint32 Mix(uint32 H) { H ^= H >> 15; H *= 0x2c1b3c6du; H ^= H >> 12; H *= 0x297a2d39u; H ^= H >> 15; return H; }
 double Unit(uint32 Seed, uint32 Salt) { return double(Mix(Seed * 0x9e3779b1u ^ Salt * 0x85ebca6bu) >> 8) / double(1u << 24); }

 bool OutOfHero(double X, double Z, double Grow)
 {
  for (const FRect& R : HeroBoxes) if (R.Has(X, Z, Grow)) return false;
  return true;
 }
 /** A point on the asphalt with the asphalt all round it EdgeClear out (eight compass points), outside the hero boxes. */
 bool Clear(double X, double Z)
 {
  if (!S47SaroSurfaces::OnAsphalt(X, Z) || !OutOfHero(X, Z, .5)) return false;
  for (int32 K = 0; K < 8; ++K)
  {
   const double A = K * UE_DOUBLE_PI / 4;
   if (!S47SaroSurfaces::OnAsphalt(X + EdgeClear * FMath::Cos(A), Z + EdgeClear * FMath::Sin(A))) return false;
  }
  return true;
 }
 double Radius(const FSpot& S) { const FDecalKind& K = DecalKinds[S.Kind]; return .5 * S.Len * FMath::Sqrt(K.U * K.U + K.V * K.V); }
 /** The whole decal (its bounding circle) on the asphalt and outside the hero boxes. */
 bool Fits(const FSpot& S)
 {
  const double R = Radius(S);
  if (!OutOfHero(S.X, S.Z, R)) return false;
  for (int32 K = 0; K < 8; ++K)
  {
   const double A = K * UE_DOUBLE_PI / 4 + UE_DOUBLE_PI / 8;
   if (!S47SaroSurfaces::OnAsphalt(S.X + R * FMath::Cos(A), S.Z + R * FMath::Sin(A))) return false;
  }
  return true;
 }
 TArray<FSpot> Plan(uint32 Seed)
 {
  TArray<FSpot> Out;
  for (uint32 Try = 0; Try < 900 && Out.Num() < DecalBudget; ++Try)
  {
   FSpot S;
   S.X = FMath::Lerp(AsphaltExtent.X0, AsphaltExtent.X1, Unit(Seed, 1 + Try * 6));
   S.Z = FMath::Lerp(AsphaltExtent.Z0, AsphaltExtent.Z1, Unit(Seed, 2 + Try * 6));
   if (!Clear(S.X, S.Z)) continue;
   const double Pick = Unit(Seed, 3 + Try * 6);
   double Sum = 0;
   S.Kind = DecalKindCount - 1;
   for (int32 K = 0; K < DecalKindCount; ++K) { Sum += DecalKinds[K].Share; if (Pick < Sum) { S.Kind = K; break; } }
   S.Len = FMath::Lerp(DecalKinds[S.Kind].LenMin, DecalKinds[S.Kind].LenMax, Unit(Seed, 4 + Try * 6));
   S.Yaw = Unit(Seed, 5 + Try * 6) * 360.;
   if (!Fits(S)) continue;
   bool bApart = true;
   for (const FSpot& O : Out) if (FVector2D::Distance(FVector2D(O.X, O.Z), FVector2D(S.X, S.Z)) < 1.5 + .5 * (Radius(O) + Radius(S))) { bApart = false; break; }
   if (bApart) Out.Add(S);
  }
  return Out;
 }

 // ---- the arrival's boxes (S47SaroArrival: "arrival:<name>", engine cubes scaled to their size in metres) ----
 enum class EBox : uint8 { Kerb, Stop, Line };
 struct FBoxRule { const TCHAR* Name; int32 Count; EBox Kind; };
 const FBoxRule BoxRules[] = {
  { TEXT("arrival:westKerb"), 1, EBox::Kerb }, { TEXT("arrival:northKerb"), 2, EBox::Kerb }, { TEXT("arrival:eastKerb"), 2, EBox::Kerb },
  { TEXT("arrival:entryKerb"), 2, EBox::Kerb }, { TEXT("arrival:wheelStop"), 3, EBox::Stop },
  { TEXT("arrival:bayLine"), 4, EBox::Line }, { TEXT("arrival:bayEndLine"), 3, EBox::Line } };
 constexpr double KerbWide = .16, LineWide = .10;
 /** The new box for an old one (pure): the kerbs 10 -> 16 cm, never onto the concrete walk: the west kerb towards the lot, the north,
  *  east and entry kerbs outwards (the walk x -8.725..-7.8 runs along the lot's east side between z 10.5 and 20.5, under the north and
  *  entry kerbs' east spans and between the east kerb and the lot); the bay lines 6.5 -> 10 cm; the stops as they are. The long axis and the height stay, so the ramp's and
  *  the walk's openings stay where they are. False: the old box is not the size S47SaroArrival makes (nothing is changed then). */
 bool Adjust(const FString& Name, FVector& At, FVector& Size)
 {
  auto Is = [](double V, double Want) { return FMath::Abs(V - Want) < .002; };
  if (Name == TEXT("arrival:westKerb")) { if (!Is(Size.X, .10)) return false; Size.X = KerbWide; At.X += (KerbWide - .10) * .5; return true; }
  if (Name == TEXT("arrival:northKerb")) { if (!Is(Size.Z, .10)) return false; Size.Z = KerbWide; At.Z -= (KerbWide - .10) * .5; return true; }
  if (Name == TEXT("arrival:eastKerb")) { if (!Is(Size.X, .10)) return false; Size.X = KerbWide; At.X += (KerbWide - .10) * .5; return true; }
  if (Name == TEXT("arrival:entryKerb")) { if (!Is(Size.Z, .10)) return false; Size.Z = KerbWide; At.Z += (KerbWide - .10) * .5; return true; }
  if (Name == TEXT("arrival:wheelStop")) return Is(Size.X, 1.8) && Is(Size.Y, .12) && Is(Size.Z, .18);
  if (Name == TEXT("arrival:bayLine")) { if (!Is(Size.X, .065)) return false; Size.X = LineWide; return true; }
  if (Name == TEXT("arrival:bayEndLine")) { if (!Is(Size.Z, .065)) return false; Size.Z = LineWide; return true; }
  return false;
 }

 /** A box with metre-true UVs (one UV unit a metre, each face its own place in the texture), half sizes in centimetres (UE axes), as
  *  S47SaroSurfaces builds its paving. The engine cube has one 0..1 square a face: a scan on a 1.8 m by 12 cm face of it stretches. */
 UStaticMesh* MetreBox(AS47Web* W, UMaterialInterface* Material, const FVector& Half)
 {
  if (!W || !Material) return nullptr;
  UStaticMesh* Box = NewObject<UStaticMesh>(W, NAME_None, RF_Transient);
  Box->bAllowCPUAccess = true; Box->NeverStream = true; Box->bSupportRayTracing = true;
  FStaticMaterial Slot(Material); Slot.UVChannelData = FMeshUVChannelInfo(100.f); Box->GetStaticMaterials().Add(Slot);
  auto Data = MakeUnique<FStaticMeshRenderData>(); Data->AllocateLODResources(1);
  Data->ScreenSize[0].Default = 1; Data->NumInlinedLODs = 1; Data->CurrentFirstLODIdx = 0; Data->bReadyForStreaming = false;
  FStaticMeshLODResources& Lod = Data->LODResources[0];
  constexpr uint32 VertexCount = 24;
  Lod.VertexBuffers.PositionVertexBuffer.Init(VertexCount, true);
  FStaticMeshVertexBuffer& Tb = Lod.VertexBuffers.StaticMeshVertexBuffer; Tb.SetUseFullPrecisionUVs(true); Tb.Init(VertexCount, 1, true);
  TArray<uint32> Indices; Indices.Reserve(36);
  // each face: its normal and the two axes its UVs run along
  const FVector Faces[6][3] = { { FVector(0, 0, 1), FVector(1, 0, 0), FVector(0, 1, 0) }, { FVector(0, 0, -1), FVector(1, 0, 0), FVector(0, 1, 0) },
   { FVector(0, 1, 0), FVector(1, 0, 0), FVector(0, 0, 1) }, { FVector(0, -1, 0), FVector(1, 0, 0), FVector(0, 0, 1) },
   { FVector(1, 0, 0), FVector(0, 1, 0), FVector(0, 0, 1) }, { FVector(-1, 0, 0), FVector(0, 1, 0), FVector(0, 0, 1) } };
  for (uint32 F = 0; F < 6; ++F)
  {
   const FVector Nrm = Faces[F][0], Ua = Faces[F][1], Va = Faces[F][2];
   FVector P[4];
   for (uint32 K = 0; K < 4; ++K)
   {
    const double Su = (K == 1 || K == 2) ? 1 : -1, Sv = K >= 2 ? 1 : -1;
    P[K] = (Nrm + Ua * Su + Va * Sv) * Half;
    const uint32 Vi = F * 4 + K;
    Lod.VertexBuffers.PositionVertexBuffer.VertexPosition(Vi) = FVector3f(P[K]);
    Tb.SetVertexTangents(Vi, FVector3f(Ua), FVector3f(Va), FVector3f(Nrm));
    Tb.SetVertexUV(Vi, 0, FVector2f(float(FVector::DotProduct(P[K], Ua) / 100. + F * .37), float(FVector::DotProduct(P[K], Va) / 100. + F * .23)));
   }
   // (the engine draws a triangle whose (B - A) x (C - A) points away from its normal)
   const uint32 Tris[2][3] = { { 0, 1, 2 }, { 0, 2, 3 } };
   for (const auto& Tri : Tris)
   {
    uint32 A = Tri[0], B = Tri[1], C = Tri[2];
    if (FVector::DotProduct(FVector::CrossProduct(P[B] - P[A], P[C] - P[A]), Nrm) > 0) Swap(B, C);
    Indices.Append({ F * 4 + A, F * 4 + B, F * 4 + C });
   }
  }
  const FBox Bounds(-Half, Half);
  Data->Bounds = FBoxSphereBounds(Bounds);
  FStaticMeshSection Section;
  Section.MaterialIndex = 0; Section.FirstIndex = 0; Section.NumTriangles = 12; Section.MinVertexIndex = 0; Section.MaxVertexIndex = VertexCount - 1;
  Section.bEnableCollision = false; Section.bCastShadow = true; Lod.Sections.Add(Section);
  Lod.bHasColorVertexData = false; Lod.bBuffersInlined = true; Lod.bIsOptionalLOD = false; Lod.SourceMeshBounds = Data->Bounds; Lod.MaxDeviation = 0;
  Lod.IndexBuffer.TrySetAllowCPUAccess(true); Lod.IndexBuffer.SetIndices(Indices, EIndexBufferStride::Force32Bit);
  bool bRT = true;
#if !WITH_EDITOR
  bRT = IsRayTracingAllowed();
#endif
  if (bRT) Data->InitializeRayTracingRepresentationFromRenderingLODs();
  Box->SetRenderData(MoveTemp(Data)); Box->SetExtendedBounds(FBoxSphereBounds(Bounds)); Box->InitResources();
  return Box;
 }

 template<class T> T* LoadGuarded(const TCHAR* Path)
 {
  if (!Path || !FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(FString(Path)))) return nullptr;
  return LoadObject<T>(nullptr, Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
 }
 UMaterialInterface* LoadDecal(const TCHAR* Path)
 {
  UMaterialInterface* M = LoadGuarded<UMaterialInterface>(Path);
  const UMaterial* Base = M ? M->GetMaterial() : nullptr;
  return Base && Base->MaterialDomain == MD_DeferredDecal ? M : nullptr;
 }
 /** A real model for instanced ground cover: a triangle, and every slot's material usable on instances; nullptr otherwise. */
 UStaticMesh* InstanceReady(UStaticMesh* M)
 {
  if (!M || M->GetNumLODs() < 1 || M->GetNumTriangles(0) <= 0 || M->GetStaticMaterials().IsEmpty()) return nullptr;
  for (const FStaticMaterial& Slot : M->GetStaticMaterials())
   if (!Slot.MaterialInterface || !Slot.MaterialInterface->CheckMaterialUsage_Concurrent(MATUSAGE_InstancedStaticMeshes)) return nullptr;
  return M;
 }

 struct FMatSwap
 {
  TWeakObjectPtr<UMeshComponent> Comp;
  TArray<TStrongObjectPtr<UMaterialInterface>> Old;
  bool bApplied = false;
 };
 struct FFloraSwap
 {
  TWeakObjectPtr<UInstancedStaticMeshComponent> Comp;
  TStrongObjectPtr<UStaticMesh> OldMesh, NewMesh;
  TArray<TStrongObjectPtr<UMaterialInterface>> OldMats;
  double Scale = 1;
  bool bMain = true;     // the kind's own mesh (S47Flora puts its copies' matrices with the pre-scale); false: its shadow proxy
  bool bApplied = false;
 };
 struct FState
 {
  bool bBuilt = false, bScanDone = false, bLastShown = false, bFloraTaken = false, bRampRailTaken = false;
  int32 LastGround = -1, LastKerbs = -1, LastFlora = -1, RailsSeen = 0, QuietScans = 0;
  double NextScan = 0, ScanUntil = 0;
  TArray<TWeakObjectPtr<UDecalComponent>> Decals;
  TWeakObjectPtr<UStaticMeshComponent> PadSkin;
  TArray<TWeakObjectPtr<UStaticMeshComponent>> NewBoxes, OldBoxes;
  TStrongObjectPtr<UMaterialInterface> Steel;
  TArray<FMatSwap> Rails;
  TArray<FFloraSwap> Flora;
  TWeakObjectPtr<UInstancedStaticMeshComponent> Stain;
 };
 TMap<TWeakObjectPtr<AS47Web>, FState>& States() { static TMap<TWeakObjectPtr<AS47Web>, FState> Map; return Map; }
 FState* Find(AS47Web* W) { return W ? States().Find(TWeakObjectPtr<AS47Web>(W)) : nullptr; }

 bool MasterOn() { return CVarSaroBatchB.GetValueOnGameThread() != 0; }
 bool GroundOn() { return MasterOn() && CVarSaroBatchBGround.GetValueOnGameThread() != 0; }
 bool KerbsOn() { return MasterOn() && CVarSaroBatchBKerbs.GetValueOnGameThread() != 0; }
 bool FloraOn() { return MasterOn() && CVarSaroBatchBFlora.GetValueOnGameThread() != 0; }

 UStaticMeshComponent* Piece(AS47Web* W, UStaticMesh* Mesh, UMaterialInterface* Mat, const FVector& At, const FVector& UEScale, bool bShadow)
 {
  UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(W, MakeUniqueObjectName(W, UStaticMeshComponent::StaticClass(), FName(TEXT("SaroBatchB"))));
  C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(Mesh); if (Mat) C->SetMaterial(0, Mat);
  C->SetupAttachment(W->GetRootComponent());
  C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCollisionResponseToAllChannels(ECR_Ignore); C->SetCanEverAffectNavigation(false);
  C->SetCastShadow(bShadow); C->bAffectDistanceFieldLighting = false;
  C->SetVisibility(false);
  C->RegisterComponent();
  C->SetWorldLocationAndRotation(S47Three::ToUE(At), FRotator::ZeroRotator); C->SetWorldScale3D(UEScale);
  return C;
 }

 void Rescale(UInstancedStaticMeshComponent* I, double K)
 {
  const int32 N = I ? I->GetInstanceCount() : 0;
  if (N <= 0 || FMath::IsNearlyEqual(K, 1.0)) return;
  const FTransform Pre(FQuat::Identity, FVector::ZeroVector, FVector(K));
  TArray<FTransform> T; T.SetNum(N);
  for (int32 Ix = 0; Ix < N; ++Ix) { FTransform Was; I->GetInstanceTransform(Ix, Was, false); T[Ix] = Pre * Was; }
  I->BatchUpdateInstancesTransforms(0, T, false, true, true);
 }
 void SetFlora(FFloraSwap& F, bool bOn)
 {
  UInstancedStaticMeshComponent* C = F.Comp.Get();
  if (!C || F.bApplied == bOn || !F.OldMesh.IsValid() || !F.NewMesh.IsValid()) return;
  if (bOn)
  {
   C->SetStaticMesh(F.NewMesh.Get());
   C->EmptyOverrideMaterials();   // (the model's own materials)
   if (F.bMain) FS47Flora::SetPreScale(C, F.Scale);
   Rescale(C, F.Scale);
  }
  else
  {
   C->SetStaticMesh(F.OldMesh.Get());
   C->EmptyOverrideMaterials();
   for (int32 Si = 0; Si < F.OldMats.Num(); ++Si) C->SetMaterial(Si, F.OldMats[Si].Get());
   if (F.bMain) FS47Flora::SetPreScale(C, 1.0);
   Rescale(C, 1.0 / F.Scale);
  }
  C->MarkRenderStateDirty();
  F.bApplied = bOn;
 }
 void SetMats(FMatSwap& S, UMaterialInterface* Steel, bool bOn)
 {
  UMeshComponent* C = S.Comp.Get();
  if (!C || !Steel || S.bApplied == bOn) return;
  for (int32 Si = 0; Si < S.Old.Num(); ++Si) C->SetMaterial(Si, bOn ? Steel : S.Old[Si].Get());
  S.bApplied = bOn;
 }
 FMatSwap TakeMats(UMeshComponent* C)
 {
  FMatSwap S; S.Comp = C;
  for (int32 Si = 0; Si < C->GetNumMaterials(); ++Si) S.Old.Emplace(C->GetMaterial(Si));
  return S;
 }

 /** The children of a flora mesh that are instanced meshes of the given mesh, shown (the pair's second kind) or hidden (a shadow proxy). */
 TArray<UInstancedStaticMeshComponent*> ChildrenOf(USceneComponent* Parent, const UStaticMesh* Mesh, bool bHiddenProxy)
 {
  TArray<UInstancedStaticMeshComponent*> Out;
  if (!Parent || !Mesh) return Out;
  for (USceneComponent* Ch : Parent->GetAttachChildren())
   if (auto* I = Cast<UInstancedStaticMeshComponent>(Ch)) if (I->GetStaticMesh() == Mesh && I->bHiddenInGame == bHiddenProxy) Out.Add(I);
  return Out;
 }
 /** Take SARO's ground cover once S47Flora has bound it (its pairs' second meshes exist): which mesh gets which model, at what scale. */
 bool TakeFlora(AS47Web* W, FState& S)
 {
  int32 Group = INDEX_NONE;
  for (int32 Ix = 0; Ix < W->PartCount() && Group == INDEX_NONE; ++Ix) if (const FS47WebNode* N = W->Node(Ix)) if (N->Name == TEXT("flora:saro")) Group = Ix;
  const FS47WebNode* G = W->Node(Group);
  if (!G) return false;
  struct FWant { const TCHAR* Node; bool bSecond; const TCHAR* Path; bool bPile; };
  const FWant Wants[] = {
   { TEXT("flora-grass+sage"), false, TEXT("/Game/CalicheStreet/NatureVegetation/SM_CN_Grass_A.SM_CN_Grass_A"), false },
   { TEXT("flora-grass+sage"), true, TEXT("/Game/CalicheStreet/NatureVegetation/SM_CN_Sage_A.SM_CN_Sage_A"), false },
   { TEXT("flora-creosote+stalks"), true, TEXT("/Game/CalicheStreet/NatureVegetation/SM_CN_Grass_B.SM_CN_Grass_B"), false },
   { TEXT("flora-stones"), false, nullptr, true } };
  TArray<FFloraSwap> Got;
  UInstancedStaticMeshComponent* StainMesh = nullptr;
  for (int32 Ch : G->Children)
  {
   const FS47WebNode* N = W->Node(Ch);
   if (!N) continue;
   UInstancedStaticMeshComponent* A = Cast<UInstancedStaticMeshComponent>(N->Comp.Get());
   if (!A || !A->GetStaticMesh()) continue;
   if (N->Name == TEXT("flora-stain")) StainMesh = A;
   for (const FWant& Wt : Wants)
   {
    if (N->Name != Wt.Node) continue;
    UInstancedStaticMeshComponent* Kind = A;
    if (Wt.bSecond)
    {
     if (N->GeoB < 0) continue;
     const TArray<UInstancedStaticMeshComponent*> Bs = ChildrenOf(A, W->GeoMesh(N->GeoB), false);
     if (Bs.IsEmpty()) return false;   // (S47Flora has not bound this patch yet: asked again)
     if (Bs.Num() != 1) continue;
     Kind = Bs[0];
    }
    UStaticMesh* Model = InstanceReady(Wt.bPile ? S47Fab1116::Mesh(S47Fab1116::EMesh::PileRock) : LoadGuarded<UStaticMesh>(Wt.Path));
    UStaticMesh* Card = Kind->GetStaticMesh();
    if (!Model || !Card) { UE_LOG(LogS47SaroBatchB, Display, TEXT("S47: SARO batch B: no model for %s%s; the card stays"), Wt.Node, Wt.bSecond ? TEXT(" (second)") : TEXT("")); continue; }
    // the model to the card's height above its foot (both stand on their pivot: the card's foot is at 0)
    const FBox CardBox = Card->GetBoundingBox(), ModelBox = Model->GetBoundingBox();
    const double Scale = ModelBox.Max.Z > 1. ? CardBox.Max.Z / ModelBox.Max.Z : 0.;
    if (!CardBox.IsValid || !ModelBox.IsValid || Scale < .05 || Scale > 20.) { UE_LOG(LogS47SaroBatchB, Warning, TEXT("S47: SARO batch B: %s not to scale (%.3f); the card stays"), *Model->GetName(), Scale); continue; }
    FFloraSwap F; F.Comp = Kind; F.OldMesh.Reset(Card); F.NewMesh.Reset(Model); F.Scale = Scale; F.bMain = true;
    for (int32 Si = 0; Si < Kind->GetNumMaterials(); ++Si) F.OldMats.Emplace(Kind->GetMaterial(Si));
    Got.Add(MoveTemp(F));
    // the near ones' shadow proxy (S47Flora MakeShadow: a hidden copy of the card under it) takes the model too
    for (UInstancedStaticMeshComponent* Sh : ChildrenOf(Kind, Card, true))
    {
     FFloraSwap P; P.Comp = Sh; P.OldMesh.Reset(Card); P.NewMesh.Reset(Model); P.Scale = Scale; P.bMain = false;
     for (int32 Si = 0; Si < Sh->GetNumMaterials(); ++Si) P.OldMats.Emplace(Sh->GetMaterial(Si));
     Got.Add(MoveTemp(P));
    }
    UE_LOG(LogS47SaroBatchB, Display, TEXT("S47: SARO batch B: %s%s draws %s at %.2f (card %.2f m high)"), Wt.Node, Wt.bSecond ? TEXT(" (second)") : TEXT(""), *Model->GetName(), Scale, CardBox.Max.Z / 100.);
   }
  }
  S.Flora = MoveTemp(Got);
  S.Stain = StainMesh;
  return true;
 }
 /** Whether any model stands in for a card now (the stain cards go only then). */
 bool AnyFloraApplied(const FState& S)
 {
  for (const FFloraSwap& F : S.Flora) if (F.bMain && F.bApplied) return true;
  return false;
 }
 /** The yard's pad railings (S47SaroYardReadable's posts and rods, built once the steel batch is cut) and the entrance ramp's
  *  handrails (web node 628, geo 427, dark metal material 21: Grounds.ts, the rails beside the ramp at x -10.5..-6.4, z 5..6.4). */
 void TakeRails(AS47Web* W, FState& S, bool bOn)
 {
  if (!S.Steel.IsValid()) return;
  for (int32 Ix = 0; Ix < W->PartCount(); ++Ix)
  {
   const FS47WebNode* N = W->Node(Ix);
   if (!N) continue;
   const bool bRail = N->Name == TEXT("yardReadable:YardRailPost") || N->Name == TEXT("yardReadable:YardRailRod");
   const bool bRamp = !S.bRampRailTaken && Ix == 628 && N->Geo == 427 && N->Mats.Num() == 1 && N->Mats[0] == 21;
   if (!bRail && !bRamp) continue;
   UMeshComponent* C = Cast<UMeshComponent>(N->Comp.Get());
   if (!C) continue;
   bool bHad = false;
   for (const FMatSwap& R : S.Rails) if (R.Comp.Get() == C) { bHad = true; break; }
   if (bHad) continue;
   FMatSwap R = TakeMats(C);
   SetMats(R, S.Steel.Get(), bOn);
   S.Rails.Add(MoveTemp(R));
   if (bRamp) S.bRampRailTaken = true;
   else ++S.RailsSeen;
  }
 }
}
namespace SBB = S47SaroBatchBLocal;

namespace S47SaroBatchB
{
UStaticMesh* ConcreteBox(AS47Web* W, const FVector& HalfCm)
{
 return SBB::MetreBox(W, SBB::LoadGuarded<UMaterialInterface>(SBB::SlabPath), HalfCm);
}

void Build(AS47Web* W)
{
 if (!W || !W->IsLoaded()) return;
 for (auto It = SBB::States().CreateIterator(); It; ++It) if (!It.Key().IsValid()) It.RemoveCurrent();
 SBB::FState& S = SBB::States().FindOrAdd(TWeakObjectPtr<AS47Web>(W));
 if (S.bBuilt) return;
 S.bBuilt = true;
 S.ScanUntil = FPlatformTime::Seconds() + 600.;
 UMaterialInterface* Slab = SBB::LoadGuarded<UMaterialInterface>(SBB::SlabPath);
 if (UMaterialInterface* Steel = SBB::LoadGuarded<UMaterialInterface>(SBB::SteelPath)) S.Steel.Reset(Steel);

 // ---- ground: decals on the tar, the pad's top ----
 UMaterialInterface* DecalMats[SBB::DecalKindCount];
 for (int32 K = 0; K < SBB::DecalKindCount; ++K) DecalMats[K] = SBB::LoadDecal(SBB::DecalKinds[K].Path);
 for (const SBB::FSpot& Sp : SBB::Plan(SBB::DecalSeed))
 {
  UMaterialInterface* M = DecalMats[Sp.Kind];
  if (!M) continue;
  if (Sp.Kind == 2 && CVarSaroBatchBNoPatch.GetValueOnGameThread() != 0) continue;   // (the plan itself is unchanged: the other decals lie where they lay)
  const SBB::FDecalKind& K = SBB::DecalKinds[Sp.Kind];
  UDecalComponent* D = NewObject<UDecalComponent>(W, MakeUniqueObjectName(W, UDecalComponent::StaticClass(), FName(TEXT("SaroBatchBDecal"))));
  D->SetDecalMaterial(M);
  // X is the projection (straight down), half sizes in centimetres: 6 cm either way of the tar's top, under a wheel stop's top
  D->DecalSize = FVector(6., K.U * Sp.Len * 50., K.V * Sp.Len * 50.);
  D->SetSortOrder(-1);   // (under SARO-HERO's own decals, which keep the default 0)
  D->SetFadeScreenSize(.004f);
  D->SetupAttachment(W->GetRootComponent());
  D->SetVisibility(false);
  D->RegisterComponent();
  D->SetWorldLocationAndRotation(S47Three::ToUE(FVector(Sp.X, SBB::AsphaltY, Sp.Z)), FRotator(-90., Sp.Yaw, 0.));
  S.Decals.Add(D);
 }
 if (Slab)
 {
  UMaterialInstanceDynamic* PadMat = UMaterialInstanceDynamic::Create(Slab, W);
  PadMat->SetScalarParameterValue(TEXT("UVScale"), SBB::PadUVScale);
  const SBB::FRect& P = SBB::Pad;
  const TArray<FVector2D> Tris = { { P.X0, P.Z0 }, { P.X1, P.Z0 }, { P.X1, P.Z1 }, { P.X0, P.Z0 }, { P.X1, P.Z1 }, { P.X0, P.Z1 } };
  if (UStaticMesh* Skin = S47SaroSurfaces::Flat(W, PadMat, Tris, SBB::PadSkinY))
  {
   UStaticMeshComponent* C = SBB::Piece(W, Skin, PadMat, FVector::ZeroVector, FVector::OneVector, false);
   C->SetWorldTransform(FTransform::Identity);
   S.PadSkin = C;
  }
 }

 // ---- kerbs, wheel stops and bay lines: the arrival's boxes hidden, new ones in their place ----
 TMap<FString, TArray<UStaticMeshComponent*>> Old;
 for (int32 Ix = 0; Ix < W->PartCount(); ++Ix)
  if (const FS47WebNode* N = W->Node(Ix)) if (N->Name.StartsWith(TEXT("arrival:")))
   if (auto* C = Cast<UStaticMeshComponent>(N->Comp.Get())) Old.FindOrAdd(N->Name).Add(C);
 bool bExact = Slab != nullptr;
 for (const SBB::FBoxRule& R : SBB::BoxRules) { const TArray<UStaticMeshComponent*>* Had = Old.Find(R.Name); bExact &= Had && Had->Num() == R.Count; }
 struct FNew { UStaticMeshComponent* OldC; FVector At, Size; SBB::EBox Kind; };
 TArray<FNew> Planned;
 if (bExact) for (const SBB::FBoxRule& R : SBB::BoxRules) for (UStaticMeshComponent* C : Old[R.Name])
 {
  const FVector L = C->GetComponentLocation(), Sc = C->GetComponentScale();
  FVector At(L.X / 100., L.Z / 100., L.Y / 100.), Size(Sc.X, Sc.Z, Sc.Y);   // (UE back to Three: S47Three::ToUE, DirToUE)
  if (!SBB::Adjust(R.Name, At, Size)) { bExact = false; break; }
  Planned.Add({ C, At, Size, R.Kind });
 }
 if (bExact)
 {
  TMap<FString, UStaticMesh*> Boxes;   // one mesh a size
  UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
  for (const FNew& P : Planned)
  {
   UStaticMeshComponent* C = nullptr;
   if (P.Kind == SBB::EBox::Line)
   {
    // (the old paint colour: no texture on a 10 cm strip)
    if (Cube) C = SBB::Piece(W, Cube, P.OldC->GetMaterial(0), P.At, S47Three::DirToUE(P.Size), false);
   }
   else
   {
    const FVector Half = S47Three::DirToUE(P.Size) * 50.;
    const FString Key = FString::Printf(TEXT("%.1f/%.1f/%.1f"), Half.X, Half.Y, Half.Z);
    UStaticMesh*& Mesh = Boxes.FindOrAdd(Key);
    if (!Mesh) Mesh = SBB::MetreBox(W, Slab, Half);
    if (Mesh) C = SBB::Piece(W, Mesh, Slab, P.At, FVector::OneVector, true);
   }
   if (!C) continue;
   S.NewBoxes.Add(C);
   S.OldBoxes.Add(P.OldC);
  }
 }
 else UE_LOG(LogS47SaroBatchB, Display, TEXT("S47: SARO batch B: kerbs kept (%s)"), Slab ? TEXT("the arrival's boxes are not the ones measured") : TEXT("no MI_Fab1126_ConcreteSlab"));

 UE_LOG(LogS47SaroBatchB, Display, TEXT("S47: SARO batch B built: %d decals on the asphalt, pad slab %s, %d kerbs/stops/lines, steel %s (the railings and the ground cover are found when they exist)"),
  S.Decals.Num(), S.PadSkin.IsValid() ? TEXT("on") : TEXT("kept"), S.NewBoxes.Num(), S.Steel.IsValid() ? TEXT("found") : TEXT("missing"));
 Update(W);
}

void Update(AS47Web* W)
{
 SBB::FState* S = SBB::Find(W);
 if (!S || !S->bBuilt) return;
 const bool bShown = W->Area() == TEXT("saro");
 const int32 Ground = SBB::GroundOn() ? 1 : 0, Kerbs = SBB::KerbsOn() ? 1 : 0, Flora = SBB::FloraOn() ? 1 : 0;
 // the railings and the ground cover come later than this (the steel batch's cut, S47Flora's bind): looked for every two seconds
 const double Now = FPlatformTime::Seconds();
 if (!S->bScanDone && Now >= S->NextScan)
 {
  S->NextScan = Now + 2.;
  const int32 Before = S->RailsSeen;
  SBB::TakeRails(W, *S, Kerbs != 0);
  if (!S->bFloraTaken && SBB::TakeFlora(W, *S))
  {
   S->bFloraTaken = true;
   for (SBB::FFloraSwap& F : S->Flora) SBB::SetFlora(F, Flora != 0);
   if (UInstancedStaticMeshComponent* St = S->Stain.Get()) St->SetHiddenInGame(Flora != 0 && SBB::AnyFloraApplied(*S));
  }
  // (done once the yard's railings have been there a while: they are all built at once, when the steel batch is cut)
  S->QuietScans = S->RailsSeen == Before && S->RailsSeen > 0 ? S->QuietScans + 1 : 0;
  S->bScanDone = (S->bFloraTaken && S->QuietScans >= 15) || Now > S->ScanUntil;
 }
 if (bShown != S->bLastShown || Ground != S->LastGround)
 {
  for (const auto& D : S->Decals) if (UDecalComponent* C = D.Get()) C->SetVisibility(bShown && Ground != 0);
  if (UStaticMeshComponent* C = S->PadSkin.Get()) C->SetVisibility(bShown && Ground != 0);
 }
 if (bShown != S->bLastShown || Kerbs != S->LastKerbs)
 {
  for (const auto& N : S->NewBoxes) if (UStaticMeshComponent* C = N.Get()) C->SetVisibility(bShown && Kerbs != 0);
  // (hidden in game, not invisible: the arrival's own Update sets their visibility with the area every frame)
  for (const auto& O : S->OldBoxes) if (UStaticMeshComponent* C = O.Get()) C->SetHiddenInGame(Kerbs != 0);
  if (Kerbs != S->LastKerbs) for (SBB::FMatSwap& R : S->Rails) SBB::SetMats(R, S->Steel.Get(), Kerbs != 0);
 }
 if (Flora != S->LastFlora && S->bFloraTaken)
 {
  for (SBB::FFloraSwap& F : S->Flora) SBB::SetFlora(F, Flora != 0);
  if (UInstancedStaticMeshComponent* St = S->Stain.Get()) St->SetHiddenInGame(Flora != 0 && SBB::AnyFloraApplied(*S));
 }
 S->bLastShown = bShown; S->LastGround = Ground; S->LastKerbs = Kerbs;
 if (S->bFloraTaken) S->LastFlora = Flora;
}

bool SelfTest(TArray<FString>& Lines)
{
 bool bOk = true;
 auto Check = [&](bool bPass, const FString& Why) { Lines.Add(FString::Printf(TEXT("%s SARO batch B %s"), bPass ? TEXT("OK") : TEXT("FAIL"), *Why)); bOk &= bPass; };
 const TArray<SBB::FSpot> A = SBB::Plan(SBB::DecalSeed), B = SBB::Plan(SBB::DecalSeed);
 bool bSame = A.Num() == B.Num(), bClear = true;
 for (int32 Ix = 0; Ix < A.Num(); ++Ix)
 {
  bSame &= Ix < B.Num() && FMath::IsNearlyEqual(A[Ix].X, B[Ix].X) && FMath::IsNearlyEqual(A[Ix].Z, B[Ix].Z) && A[Ix].Kind == B[Ix].Kind;
  bClear &= SBB::Clear(A[Ix].X, A[Ix].Z) && SBB::Fits(A[Ix]);
 }
 Check(A.Num() >= 4 && A.Num() <= SBB::DecalBudget && bSame && bClear,
  FString::Printf(TEXT("%d decals, the same each time, each wholly on the asphalt, its middle 3 m in from the edge, none in the hero boxes"), A.Num()));
 // the arrival's kerbs as S47SaroArrival makes them: centre and size (Three metres)
 struct FOld { const TCHAR* Name; FVector At, Size; };
 const FOld Kerbs[] = {
  { TEXT("arrival:westKerb"), FVector(-18.25, -.57, 15.5), FVector(.10, .18, 10.10) },
  { TEXT("arrival:northKerb"), FVector(-15.25, -.57, 10.45), FVector(6.1, .18, .10) }, { TEXT("arrival:northKerb"), FVector(-9.35, -.57, 10.45), FVector(3.3, .18, .10) },
  { TEXT("arrival:eastKerb"), FVector(-7.75, -.57, 11.05), FVector(.10, .18, 1.1) }, { TEXT("arrival:eastKerb"), FVector(-7.75, -.57, 16.65), FVector(.10, .18, 7.7) },
  { TEXT("arrival:entryKerb"), FVector(-17.35, -.57, 20.55), FVector(1.7, .18, .10) }, { TEXT("arrival:entryKerb"), FVector(-8.65, -.57, 20.55), FVector(1.7, .18, .10) } };
 bool bKerbs = true, bOffWalk = true;
 for (const FOld& K : Kerbs)
 {
  FVector At = K.At, Size = K.Size;
  bKerbs &= SBB::Adjust(K.Name, At, Size);
  // the long axis, the height and the openings stay; the short one 16 cm, its old face kept on the side it widens from
  const bool bAlongZ = K.Size.Z > K.Size.X;
  bKerbs &= FMath::IsNearlyEqual(At.Y, K.At.Y) && FMath::IsNearlyEqual(Size.Y, K.Size.Y);
  bKerbs &= bAlongZ ? (FMath::IsNearlyEqual(At.Z, K.At.Z) && FMath::IsNearlyEqual(Size.Z, K.Size.Z) && FMath::IsNearlyEqual(Size.X, SBB::KerbWide))
   : (FMath::IsNearlyEqual(At.X, K.At.X) && FMath::IsNearlyEqual(Size.X, K.Size.X) && FMath::IsNearlyEqual(Size.Z, SBB::KerbWide));
  const double X0 = At.X - Size.X * .5 + .001, X1 = At.X + Size.X * .5 - .001, Z0 = At.Z - Size.Z * .5 + .001, Z1 = At.Z + Size.Z * .5 - .001;
  const double OX0 = K.At.X - K.Size.X * .5 + .001, OX1 = K.At.X + K.Size.X * .5 - .001, OZ0 = K.At.Z - K.Size.Z * .5 + .001, OZ1 = K.At.Z + K.Size.Z * .5 - .001;
  for (const SBB::FRect& R : SBB::Walks)
  {
   const bool bNew = X1 > R.X0 && X0 < R.X1 && Z1 > R.Z0 && Z0 < R.Z1, bWas = OX1 > R.X0 && OX0 < R.X1 && OZ1 > R.Z0 && OZ0 < R.Z1;
   bOffWalk &= !bNew || bWas;
  }
 }
 Check(bKerbs, TEXT("kerbs 16 cm wide, their length, height and the ramp's and walk's openings unchanged"));
 Check(bOffWalk, TEXT("no widened kerb reaches onto a concrete walk"));
 FVector At(-12.8, -.54, 11.2), Size(1.8, .12, .18), Odd = Size; Odd.X = 2.0;
 FVector At2 = At;
 Check(SBB::Adjust(TEXT("arrival:wheelStop"), At, Size) && !SBB::Adjust(TEXT("arrival:wheelStop"), At2, Odd) && !SBB::Adjust(TEXT("arrival:signCap"), At2, Size),
  TEXT("wheel stops keep their size; a box of another size or name is left as it was"));
 Check(!SBB::Pad.Has(0, 0) && SBB::OutOfHero(SBB::Pad.X0, SBB::Pad.Z0, 0) && SBB::OutOfHero(SBB::Pad.X1, SBB::Pad.Z1, 0),
  TEXT("the pad's slab skin lies outside the hero boxes"));
 return bOk;
}
}

#if WITH_EDITOR
namespace S47PieCleanup
{
void ReleaseYard(AS47Web* Web)
{
 SBB::States().Remove(TWeakObjectPtr<AS47Web>(Web));
}
}
#endif
