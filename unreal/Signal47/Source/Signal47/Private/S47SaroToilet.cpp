#include "S47SaroToilet.h"
#include "S47OfficeAudit.h"
#include "S47SaroInside.h"
#include "S47TextCritic.h"
#include "S47Image.h"
#include "S47Main.h"
#include "S47Web.h"
#include "S47WorldLayer.h"
#include "Engine/Level.h"
#include "S47Walker.h"
#include "S47World.h"
#include "S47Inter.h"
#include "S47UI.h"
#include "S47Audio.h"
#include "S47WebAudio.h"
#include "S47Three.h"
#include "S47Freeform.h"
#include "S47DoorLoop.h"
#include "S47Taken.h"
#include "S47Stress.h"
#include "S47Night.h"
#include "S47Flashlight.h"
#include "S47Story.h"
#include "S47RoomLights.h"
#include "S47Office.h"
#include "S47Props.h"
#include "S47GreyErrand.h"
#include "S47Score.h"
#include "S47Sneak.h"
#include "S47FreeformDirector.h"
#include "S47IndoorDread.h"
#include "S47NightTiers.h"
#include "S47Dossier.h"
#include "S47SaroLocks.h"
#include "S47TripoCreature.h"
#include "S47CreatureClips.h"
#include "S47RoswellMotion.h"
#include "S47RoswellAudio.h"
#include "S47OutsideLight.h"
#include "CollisionQueryParams.h"
#include "CoreGlobals.h"
#include "Components/LocalFogVolumeComponent.h"
#include "Components/RectLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMisc.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Math/RotationMatrix.h"
#include "Misc/CommandLine.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "RenderUtils.h"
#include "StaticMeshResources.h"
#include "UnrealClient.h"
#include "S47Atmos.h"
#include <limits>

DEFINE_LOG_CATEGORY_STATIC(LogS47SaroToilet, Log, All);

// SARO-TOILET-V2-20261125 (TOILET-LOOK-20261124, Tom 24 Nov: «doen på SARO må se mer ekte ut»; 25 Nov: AnyScene's process): the
// restroom's finishes and fixtures as original Blender assets (Tools/sarotoiletv2: scene_spec.json, build_toilet.py, baked BC/R/M/N
// maps with AO contact dirt, upward dust, rust and water runs), /Game/SaroToiletV2/Meshes, every one placed with an identity
// transform (its pivot is the SARO origin). A tired ballast makes the tube stutter now and then. 0 = the old primitives (read when
// the room is built). Without every asset (a public clone) the old room is built whatever this says.
static TAutoConsoleVariable<int32> CVarToiletV2(TEXT("s47.look.ToiletV2"), 1,
 TEXT("SARO-TOILET-V2: 1 (default) the restroom's V2 fixtures and finishes (/Game/SaroToiletV2) and the stuttering tube; 0 = the old primitives (read when the room is built)."));

// SARO-TOILET-V2 round 2 (AnyScene's motivated light + bounded haze): a faint dust haze in the restroom's air, seen in the tube's light
// and gone with it. One Local Fog Volume, a sphere under the tube (uniform scale, FOG4), shown only with the tube lit and the player in
// the room or its doorway. The engine keeps local fog 10 m off the eye (r.LocalFogVolume.GlobalStartDistance 1000 cm), more than the
// room is wide, so while it shows the start is held at s47.look.ToiletV2HazeStart and given back after, as S47EastWing does for its lab
// (FOG4) and S47FarmNight for the yard; never while the massive light holds it (FS47OutsideLight). 1: the air's own glow, the tube's
// colour times its level smoothed (cheap: no lit volumetric pass; a stutter sampled into the volumetric fog would leave a ghost, as
// S47FixtureLighting and S47FarmNight say); 2: no glow, the dust lit only by the tube's own volumetric scattering (pictures, to compare).
// 0 (default): none, the start distance never touched. Tom decides.
static TAutoConsoleVariable<int32> CVarToiletV2Haze(TEXT("s47.look.ToiletV2Haze"), 1,
 TEXT("SARO-TOILET-V2: the restroom's dust haze while the tube is lit and the player is in there. 0 none; 1 (default, Tom 26 Nov) a faint glow that follows the tube (cheap); 2 dust lit by the tube's volumetric scattering."));
static TAutoConsoleVariable<float> CVarToiletV2HazeDensity(TEXT("s47.look.ToiletV2HazeDensity"), .12f,
 TEXT("SARO-TOILET-V2 haze: the radial extinction at the sphere's middle (East Wing's lab pocket .18 to .35)."));
static TAutoConsoleVariable<float> CVarToiletV2HazeGlow(TEXT("s47.look.ToiletV2HazeGlow"), .03f,
 TEXT("SARO-TOILET-V2 haze, mode 1: the air's glow at the tube's full level (SARO's rooms' glow .045, .2 of it indoors)."));
static TAutoConsoleVariable<float> CVarToiletV2HazeStart(TEXT("s47.look.ToiletV2HazeStart"), 30.f,
 TEXT("SARO-TOILET-V2 haze: r.LocalFogVolume.GlobalStartDistance in cm while the haze shows (at least 10; 0 leaves the engine's alone, so the haze stays unseen)."));

// ---------------------------------------------------------------- the rules ----------------------------------------------------------------

double S47SaroToilet::CoverOf(bool bInside, bool bShut, bool bBolted, bool bDark)
{
 if (!bInside || !bShut) return 0.;
 return bBolted && bDark ? 2. : bBolted || bDark ? 1. : 0.;
}

double S47SaroToilet::StopChance(bool bLit, bool bStill)
{
 // The line under the door, or a lamp: almost always. Dark, half. Dark and nobody moving in there: under a third.
 return bLit ? .9 : bStill ? .3 : .55;
}

double S47SaroToilet::WaitSeconds(bool bLit, bool bStill, int32 Night) { return Night >= FeetFrom ? (bLit ? WaitLongLit : WaitLongDark) : !bLit && bStill ? 3.5 : 7.; }

bool S47SaroToilet::TriesAgain(bool bLit, bool bMoved) { return bLit || bMoved; }

S47SaroToilet::EAfterTry S47SaroToilet::AfterTry(bool bBolted) { return bBolted ? EAfterTry::Wait : EAfterTry::Peek; }

bool S47SaroToilet::SeenThroughCrack(bool bLit, double X, double Z)
{
 if (bLit) return true;
 // The leaf opens a hand's width at its latch edge (z 5.235): the gap looks in along the north half of the room, to the basin and the
 // toilet. South of the hinge's half, or right in the far corner, nothing is in its line.
 return FMath::IsFinite(X) && FMath::IsFinite(Z) && Z < 5.9 && X < 3.95;
}

bool S47SaroToilet::NearForMusic(bool bInside, bool bShut, bool bVisit, double VisitDist)
{
 return bInside && bShut && bVisit && FMath::IsFinite(VisitDist) && VisitDist < 10.;
}

double S47SaroToilet::FootShade(double StripZ, double FeetX, double FeetZ)
{
 if (!FMath::IsFinite(StripZ) || !FMath::IsFinite(FeetX) || !FMath::IsFinite(FeetZ)) return 0.;
 const double D = WallX0 - FeetX; // in front of the door, corridor side
 if (D < 0. || D > 1.6) return 0.;
 const double Near = FMath::Clamp(1. - (D - .3) / 1.3, 0., 1.);
 return Near * FMath::Exp(-FMath::Square((StripZ - FeetZ) / .16));
}

bool S47SaroToilet::MeetingComes(bool bDoorVisit, bool bYardHunt, bool bBolted, bool bFullHours) { return (bDoorVisit || bYardHunt) && bBolted && bFullHours; }

S47SaroToilet::EVisitWhy S47SaroToilet::VisitWhy(bool bForce, double InsideFor, bool bDone, bool bNight, bool bErrand, bool bMeeting)
{
 if (bForce) return InsideFor > 2. ? EVisitWhy::Forced : EVisitWhy::None;
 if (bDone) return EVisitWhy::None;
 if (bErrand) return bNight && InsideFor > 12. ? EVisitWhy::Errand : EVisitWhy::None;
 return bMeeting && InsideFor > 4. ? EVisitWhy::Meeting : EVisitWhy::None;
}

// ---------------------------------------------------------------- the room ----------------------------------------------------------------

namespace S47SaroToiletLocal
{
 // (using-declarations, not a using-directive: in a unity build another file's unnamed-namespace HingeX or LeafWidth would otherwise be
 // ambiguous with these)
 using S47SaroToilet::RoomX0;
 using S47SaroToilet::RoomX1;
 using S47SaroToilet::RoomZ0;
 using S47SaroToilet::RoomZ1;
 using S47SaroToilet::DoorZ0;
 using S47SaroToilet::DoorZ1;
 using S47SaroToilet::DoorTop;
 using S47SaroToilet::WallX0;
 using S47SaroToilet::WallX1;
 using S47SaroToilet::HingeX;
 using S47SaroToilet::HingeZ;
 using S47SaroToilet::LeafWidth;
 using S47SaroToilet::LeafHeight;
 using S47SaroToilet::LeafDepth;
 using S47SaroToilet::TrySeconds;
 using S47SaroToilet::PeekK;
 using S47SaroToilet::CoverOf;
 using S47SaroToilet::StopChance;
 using S47SaroToilet::WaitSeconds;
 using S47SaroToilet::FeetFrom; // LOOP-R4C
 using S47SaroToilet::FeetLineK;
 using S47SaroToilet::WaitLongDark;
 using S47SaroToilet::WaitLongLit;
 using S47SaroToilet::TriesAgain;
 using S47SaroToilet::EAfterTry;
 using S47SaroToilet::AfterTry;
 using S47SaroToilet::SeenThroughCrack;
 using S47SaroToilet::NearForMusic;
 using S47SaroToilet::FootShade;
 using S47SaroToilet::HiddenNow;
 using S47SaroToilet::MusicNear;

 // ---- a mesh made here (as S47SaroFixes' walks): three-metre vertices, triangles turned to their normal, UVs in metres ----
 struct FVert { FVector P, N, T; FVector2f UV; };
 // SARO-TOILET d98 (Tom: «tilbygget har fortsatt ikke SARO sine veggteksturer utvendig»): the UVs the SARO skin has
 // (/Game/Lived/Saro/SM_Lived_SaroExterior, ArtSource/Lived/geo.py build(): a three point is Blender (x, -z, y), the face's largest
 // normal axis picks the other two, divided by the material's uvscale; the FBX import turns V over). The tangent runs where U grows.
 FVector2f LivedUV(const FVector& P, const FVector& N, double K, FVector& OutT)
 {
  const FVector B(P.X, -P.Z, P.Y), Bn(FMath::Abs(N.X), FMath::Abs(N.Z), FMath::Abs(N.Y));
  const int32 Ax = Bn.X >= Bn.Y && Bn.X >= Bn.Z ? 0 : Bn.Y >= Bn.Z ? 1 : 2;
  const FVector2D T = Ax == 0 ? FVector2D(B.Y, B.Z) : Ax == 1 ? FVector2D(B.X, B.Z) : FVector2D(B.X, B.Y);
  OutT = Ax == 0 ? FVector(0, 0, -1) : FVector(1, 0, 0);
  return FVector2f(float(T.X / K), float(1. - T.Y / K));
 }
 struct FMeshData
 {
  TArray<FVert> V; TArray<uint32> I;
  double Proj = 0; // > 0: UVs as the SARO skin lays them (LivedUV), this many metres a tile
  void Quad(const FVector& A, const FVector& B, const FVector& C, const FVector& D, const FVector& N, double Tile)
  {
   // U along the quad's first edge, V along its second: tiles laid square to the wall.
   const FVector Along = (B - A).GetSafeNormal(), Across = (D - A).GetSafeNormal();
   FVector2f UVs[4]; FVector T = Along;
   const FVector Corners[4] = { A, B, C, D };
   for (int32 K = 0; K < 4; ++K)
    UVs[K] = Proj > 0 ? LivedUV(Corners[K], N, Proj, T)
     : FVector2f(float(FVector::DotProduct(Corners[K], Along) / Tile), float(FVector::DotProduct(Corners[K], Across) / Tile));
   QuadUV(A, B, C, D, N, T, UVs);
  }
  // A quad with its own UVs (the skin's grime bands: a strip of their atlas each).
  void QuadUV(const FVector& A, const FVector& B, const FVector& C, const FVector& D, const FVector& N, const FVector& T, const FVector2f (&UVs)[4])
  {
   const uint32 Base = uint32(V.Num());
   const FVector Corners[4] = { A, B, C, D };
   for (int32 K = 0; K < 4; ++K)
   {
    FVert X; X.P = Corners[K]; X.N = N; X.T = T; X.UV = UVs[K];
    V.Add(X);
   }
   auto Tri = [this, &N](uint32 Ia, uint32 Ib, uint32 Ic)
   {
    const FVector Turn = FVector::CrossProduct(V[Ib].P - V[Ia].P, V[Ic].P - V[Ia].P);
    if (FVector::DotProduct(Turn, N) < 0) I.Append({ Ia, Ic, Ib }); else I.Append({ Ia, Ib, Ic });
   };
   Tri(Base, Base + 1, Base + 2); Tri(Base, Base + 2, Base + 3);
  }
  // A face of an axis box: Axis 0 x, 1 y, 2 z; Sign +1 or -1 (its normal); the rectangle in the other two axes.
  void Face(int32 Axis, int32 Sign, double At, double A0, double A1, double B0, double B1, double Tile)
  {
   auto P = [Axis, At](double U, double W)
   {
    return Axis == 0 ? FVector(At, U, W) : Axis == 1 ? FVector(U, At, W) : FVector(U, W, At);
   };
   FVector N = FVector::ZeroVector; N[Axis] = Sign;
   // A: the first of the other two axes, B the second (x: y then z; y: x then z; z: x then y). U runs along the wall, V up it: on an
   // x face the first edge goes along z
   if (Axis == 0) Quad(P(A0, B0), P(A0, B1), P(A1, B1), P(A1, B0), N, Tile);
   else Quad(P(A0, B0), P(A1, B0), P(A1, B1), P(A0, B1), N, Tile);
  }
  // A box's faces; Skip: bits 1 -x, 2 +x, 4 -y, 8 +y, 16 -z, 32 +z left out.
  void Box(const FVector& Lo, const FVector& Hi, double Tile, int32 Skip = 0)
  {
   if (!(Skip & 1)) Face(0, -1, Lo.X, Lo.Y, Hi.Y, Lo.Z, Hi.Z, Tile);
   if (!(Skip & 2)) Face(0, 1, Hi.X, Lo.Y, Hi.Y, Lo.Z, Hi.Z, Tile);
   if (!(Skip & 4)) Face(1, -1, Lo.Y, Lo.X, Hi.X, Lo.Z, Hi.Z, Tile);
   if (!(Skip & 8)) Face(1, 1, Hi.Y, Lo.X, Hi.X, Lo.Z, Hi.Z, Tile);
   if (!(Skip & 16)) Face(2, -1, Lo.Z, Lo.X, Hi.X, Lo.Y, Hi.Y, Tile);
   if (!(Skip & 32)) Face(2, 1, Hi.Z, Lo.X, Hi.X, Lo.Y, Hi.Y, Tile);
  }
 };
 UStaticMesh* BuildMesh(AS47Web* W, const FMeshData& D, UMaterialInterface* Mat)
 {
  const uint32 Count = uint32(D.V.Num());
  if (!W || !Mat || !Count || D.I.IsEmpty()) return nullptr;
  auto* Mesh = NewObject<UStaticMesh>(W, NAME_None, RF_Transient);
  Mesh->bAllowCPUAccess = true; Mesh->NeverStream = true; Mesh->bSupportRayTracing = true;
  FStaticMaterial Slot(Mat); Slot.UVChannelData = FMeshUVChannelInfo(100.f); Mesh->GetStaticMaterials().Add(Slot);
  auto Data = MakeUnique<FStaticMeshRenderData>(); Data->AllocateLODResources(1);
  Data->ScreenSize[0].Default = 1; Data->NumInlinedLODs = 1; Data->CurrentFirstLODIdx = 0; Data->bReadyForStreaming = false;
  FStaticMeshLODResources& L = Data->LODResources[0];
  L.VertexBuffers.PositionVertexBuffer.Init(Count, true);
  auto& Tan = L.VertexBuffers.StaticMeshVertexBuffer; Tan.SetUseFullPrecisionUVs(true); Tan.Init(Count, 1, true);
  TArray<FColor> Colors; Colors.Init(FColor::White, Count);
  FBox Bounds(ForceInit);
  for (uint32 K = 0; K < Count; ++K)
  {
   const FVert& X = D.V[K];
   const FVector At = S47Three::ToUE(X.P); Bounds += At;
   L.VertexBuffers.PositionVertexBuffer.VertexPosition(K) = FVector3f(At);
   const FVector Nz = S47Three::DirToUE(X.N).GetSafeNormal(), Tx = S47Three::DirToUE(X.T).GetSafeNormal();
   Tan.SetVertexTangents(K, FVector3f(Tx), FVector3f(FVector::CrossProduct(Nz, Tx)), FVector3f(Nz));
   Tan.SetVertexUV(K, 0, X.UV);
  }
  L.VertexBuffers.ColorVertexBuffer.InitFromColorArray(Colors);
  FStaticMeshSection Section;
  Section.MaterialIndex = 0; Section.FirstIndex = 0; Section.NumTriangles = uint32(D.I.Num() / 3); Section.MinVertexIndex = 0; Section.MaxVertexIndex = Count - 1;
  Section.bEnableCollision = false; Section.bCastShadow = true; L.Sections.Add(Section);
  L.bHasColorVertexData = true; L.bBuffersInlined = true; L.bIsOptionalLOD = false; L.MaxDeviation = 0;
  L.SourceMeshBounds = FBoxSphereBounds(Bounds); Data->Bounds = FBoxSphereBounds(Bounds);
  L.IndexBuffer.TrySetAllowCPUAccess(true); L.IndexBuffer.SetIndices(D.I, EIndexBufferStride::Force32Bit);
  bool bRT = true;
#if !WITH_EDITOR
  bRT = IsRayTracingAllowed();
#endif
  if (bRT) Data->InitializeRayTracingRepresentationFromRenderingLODs();
  Mesh->SetRenderData(MoveTemp(Data)); Mesh->SetExtendedBounds(FBoxSphereBounds(Bounds)); Mesh->InitResources();
  return Mesh;
 }

 // The export's batches with the old door in them: keep every triangle but those wholly inside the box. -1: no CPU data.
 int32 CutComponent(AS47Web* W, UStaticMeshComponent* Comp, const FBox& Box3, bool& bAllGone)
 {
  bAllGone = false;
  UStaticMesh* Original = Comp ? Comp->GetStaticMesh() : nullptr;
  if (!Original || !Original->bAllowCPUAccess || !Original->GetRenderData() || Original->GetRenderData()->LODResources.Num() != 1) return -1;
  const FStaticMeshLODResources& Src = Original->GetRenderData()->LODResources[0];
  const FStaticMeshVertexBuffers& Buffers = Src.VertexBuffers;
  if (!Buffers.PositionVertexBuffer.GetVertexData() || !Buffers.StaticMeshVertexBuffer.GetTangentData() || !Buffers.StaticMeshVertexBuffer.GetTexCoordData() || Src.IndexBuffer.GetIndexDataSize() == 0) return -1;
  TArray<uint32> Old, Keep; Src.IndexBuffer.GetCopy(Old); Keep.Reserve(Old.Num());
  TArray<FStaticMeshSection> Sections; int32 Cut = 0;
  const FTransform Xf = Comp->GetComponentTransform();
  auto In = [&](uint32 Idx) { return Box3.IsInsideOrOn(S47Three::ToThree(Xf.TransformPosition(FVector(Buffers.PositionVertexBuffer.VertexPosition(Idx))))); };
  for (const FStaticMeshSection& Section : Src.Sections)
  {
   FStaticMeshSection Copy = Section; Copy.FirstIndex = uint32(Keep.Num()); Copy.NumTriangles = 0;
   for (uint32 Index = Section.FirstIndex; Index < Section.FirstIndex + Section.NumTriangles * 3; Index += 3)
   {
    if (Index + 2 >= uint32(Old.Num())) return -1;
    const uint32 A = Old[Index], B = Old[Index + 1], C = Old[Index + 2];
    if (FMath::Max3(A, B, C) >= Buffers.PositionVertexBuffer.GetNumVertices()) return -1;
    if (In(A) && In(B) && In(C)) { ++Cut; continue; }
    Keep.Append({ A, B, C }); ++Copy.NumTriangles;
   }
   if (Copy.NumTriangles) Sections.Add(Copy);
  }
  if (!Cut) return 0;
  if (Keep.IsEmpty()) { bAllGone = true; return Cut; }
  UStaticMesh* Mesh = NewObject<UStaticMesh>(W, NAME_None, RF_Transient);
  Mesh->bAllowCPUAccess = true; Mesh->NeverStream = true; Mesh->GetStaticMaterials() = Original->GetStaticMaterials(); Mesh->bSupportRayTracing = true;
  auto Data = MakeUnique<FStaticMeshRenderData>(); Data->AllocateLODResources(1);
  Data->Bounds = Original->GetRenderData()->Bounds; Data->ScreenSize[0].Default = 1;
  Data->NumInlinedLODs = 1; Data->CurrentFirstLODIdx = 0; Data->bReadyForStreaming = false;
  FStaticMeshLODResources& Dst = Data->LODResources[0]; Dst.Sections.Append(Sections);
  Dst.VertexBuffers.PositionVertexBuffer.Init(Buffers.PositionVertexBuffer, true);
  auto& Tan = Dst.VertexBuffers.StaticMeshVertexBuffer;
  Tan.SetUseHighPrecisionTangentBasis(Buffers.StaticMeshVertexBuffer.GetUseHighPrecisionTangentBasis());
  Tan.SetUseFullPrecisionUVs(Buffers.StaticMeshVertexBuffer.GetUseFullPrecisionUVs());
  Tan.Init(Buffers.StaticMeshVertexBuffer.GetNumVertices(), Buffers.StaticMeshVertexBuffer.GetNumTexCoords(), true);
  for (uint32 Vx = 0; Vx < Buffers.StaticMeshVertexBuffer.GetNumVertices(); ++Vx)
  {
   Tan.SetVertexTangents(Vx, FVector3f(Buffers.StaticMeshVertexBuffer.VertexTangentX(Vx)), Buffers.StaticMeshVertexBuffer.VertexTangentY(Vx), FVector3f(Buffers.StaticMeshVertexBuffer.VertexTangentZ(Vx)));
   for (uint32 Uv = 0; Uv < Buffers.StaticMeshVertexBuffer.GetNumTexCoords(); ++Uv) Tan.SetVertexUV(Vx, Uv, Buffers.StaticMeshVertexBuffer.GetVertexUV(Vx, Uv));
  }
  const uint32 Colors = Buffers.ColorVertexBuffer.GetNumVertices();
  if (Colors)
  {
   if (!Buffers.ColorVertexBuffer.GetVertexData()) return -1;
   Dst.VertexBuffers.ColorVertexBuffer.Init(Colors, true);
   for (uint32 Vx = 0; Vx < Colors; ++Vx) Dst.VertexBuffers.ColorVertexBuffer.VertexColor(Vx) = Buffers.ColorVertexBuffer.VertexColor(Vx);
  }
  Dst.bHasColorVertexData = Colors > 0; Dst.bBuffersInlined = true; Dst.bIsOptionalLOD = false;
  Dst.SourceMeshBounds = Data->Bounds; Dst.MaxDeviation = 0;
  Dst.IndexBuffer.TrySetAllowCPUAccess(true);
  Dst.IndexBuffer.SetIndices(Keep, EIndexBufferStride::Force32Bit);
  bool bRT = Mesh->bSupportRayTracing;
#if !WITH_EDITOR
  bRT = bRT && IsRayTracingAllowed();
#endif
  if (bRT) Data->InitializeRayTracingRepresentationFromRenderingLODs();
  Mesh->SetRenderData(MoveTemp(Data)); Mesh->SetExtendedBounds(Original->GetBounds());
  const TArray<UMaterialInterface*> Mats = Comp->GetMaterials();
  Mesh->InitResources(); Comp->SetStaticMesh(Mesh);
  for (int32 S = 0; S < Mats.Num(); ++S) if (Mats[S]) Comp->SetMaterial(S, Mats[S]);
  return Cut;
 }

 UMaterialInterface* LoadMat(const FString& Package)
 {
  if (!FPackageName::DoesPackageExist(Package)) return nullptr;
  return LoadObject<UMaterialInterface>(nullptr, *(Package + TEXT(".") + FPaths::GetBaseFilename(Package)), nullptr, LOAD_NoWarn | LOAD_Quiet);
 }
 // SARO-TOILET-V2: a mesh of /Game/SaroToiletV2/Meshes, or null
 UStaticMesh* V2Mesh(const TCHAR* Name)
 {
  const FString Package = FString(TEXT("/Game/SaroToiletV2/Meshes/")) + Name;
  if (!FPackageName::DoesPackageExist(Package)) return nullptr;
  return LoadObject<UStaticMesh>(nullptr, *(Package + TEXT(".") + Name), nullptr, LOAD_NoWarn | LOAD_Quiet);
 }
 UMaterialInstanceDynamic* Flat(AS47Web* W, uint32 Color, float Rough, float Metal = 0.f)
 {
  UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque"));
  if (!Base) return nullptr;
  UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(Base, W);
  Mid->SetVectorParameterValue(TEXT("Color"), S47Three::Hex(Color)); Mid->SetScalarParameterValue(TEXT("NativeLighting"), 1);
  Mid->SetScalarParameterValue(TEXT("Roughness"), Rough); Mid->SetScalarParameterValue(TEXT("Metalness"), Metal); Mid->SetScalarParameterValue(TEXT("EmissivePower"), 0);
  return Mid;
 }
 UMaterialInstanceDynamic* Glow(AS47Web* W, uint32 Color, UTexture2D* Map = nullptr)
 {
  UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Web/Base/M_Web_Unlit_Trans.M_Web_Unlit_Trans"));
  if (!Base) return nullptr;
  UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(Base, W);
  Mid->SetVectorParameterValue(TEXT("Color"), S47Three::Hex(Color)); Mid->SetScalarParameterValue(TEXT("Opacity"), 0.f);
  if (Map)
  {
   Mid->SetScalarParameterValue(TEXT("UseMap"), 1.f);
   Mid->SetTextureParameterValue(TEXT("Map"), Map);
   Mid->SetVectorParameterValue(TEXT("MapU"), FLinearColor(1, 0, 0, 0));
   Mid->SetVectorParameterValue(TEXT("MapV"), FLinearColor(0, 1, 0, 0));
  }
  return Mid;
 }
 UTexture2D* MakeSlitMap(int32 W, double PeakU, double Power)
 {
  TArray<FColor> Px; Px.SetNumUninitialized(W * 4);
  for (int32 X = 0; X < W; ++X)
  {
   const double U = (X + .5) / W;
   const double Up = FMath::SmoothStep(0., PeakU, U);
   const double Tail = U <= PeakU ? 1. : FMath::Pow(FMath::Max(0., 1. - (U - PeakU) / FMath::Max(1e-4, 1. - PeakU)), Power);
   const double End = 1. - FMath::SmoothStep(.90, 1., U);
   const uint8 A = uint8(FMath::RoundToInt(FMath::Clamp(Up * Tail * End, 0., 1.) * 255.));
   for (int32 Y = 0; Y < 4; ++Y) Px[Y * W + X] = FColor(255, 255, 255, A);
  }
  UTexture2D* Tex = S47Image::FromPixels(Px, W, 4);
  if (Tex) { Tex->AddressX = TA_Clamp; Tex->AddressY = TA_Clamp; Tex->UpdateResource(); }
  return Tex;
 }
 UStaticMesh* StripSliceMesh(AS47Web* W, UMaterialInterface* Mat, double X0, double X1, double WidthZ)
 {
  FMeshData D;
  D.QuadUV(FVector(X0, 0, -WidthZ * .5), FVector(X1, 0, -WidthZ * .5), FVector(X1, 0, WidthZ * .5), FVector(X0, 0, WidthZ * .5),
   FVector(0, 1, 0), FVector(1, 0, 0), { FVector2f(0, 0), FVector2f(1, 0), FVector2f(1, 1), FVector2f(0, 1) });
  return BuildMesh(W, D, Mat);
 }
 FTransform ThreeXf(const FVector& P, double Yaw, const FVector& Scale)
 {
  double Mx[16]; S47Three::Compose(P, S47Three::Euler(0, Yaw, 0), Scale, Mx);
  return S47Three::MatToUE(Mx);
 }

 // ---- the visit ----
 enum class EVisit : uint8 { None, Enter, AtDoor, Try, Wait, Peek, Pass, Leave, Flee };
 const TCHAR* VisitName(EVisit V)
 {
  switch (V) { case EVisit::Enter: return TEXT("enter"); case EVisit::AtDoor: return TEXT("at the door"); case EVisit::Try: return TEXT("tries the handle");
  case EVisit::Wait: return TEXT("waits"); case EVisit::Peek: return TEXT("opens a crack"); case EVisit::Pass: return TEXT("goes past"); case EVisit::Leave: return TEXT("leaves");
  case EVisit::Flee: return TEXT("runs"); default: return TEXT("none"); }
 }
 // Its way in (scene metres): outside the fire exit on its step, just inside, and the place before the restroom door (north of the
 // vending machine's box, x .93..1.77, z 5.8..6.6), or where it turns when it goes past.
 const FVector2D Outside(-6.75, 5.70), InsideExit(-5.45, 5.70), StopAt(1.42, 5.46), TurnAt(.95, 5.55);
 constexpr double WalkMps = .85, FleeMps = 3.2, AtDoorSeconds = 1.4, PassSeconds = 1.6, PeekOpenSeconds = 1.6, PeekLookSeconds = 2.0;
 constexpr int32 StripN = 28;

 // ---- walking through the doorway (pure, tested) ----
 // The restroom's walk rectangles (Annex.ts's frame): the room, the threshold (on while the leaf is open), the walls from the yard, the
 // toilet, the basin, the open leaf (on while open).
 void AddWalk(TArray<FS47Rect>& Zones, TArray<FS47Rect>& Cols, double TZ, double SX, bool bBucket = false)
 {
  if (bBucket) Cols.Add({ 3.84, 4.30, 6.36, 6.85, TEXT("saroToilet:bucket"), true });   // SARO-TOILET-V2: the mop bucket in the south-east corner
  Zones.Add({ RoomX0, RoomX1, RoomZ0, RoomZ1, TEXT("saroToilet:room"), true });
  Zones.Add({ 1.20, 2.90, DoorZ0 + .02, DoorZ1 - .02, TEXT("saroToilet:threshold"), false });
  Cols.Add({ 4.30, 4.45, 4.80, 7.00, TEXT("saroToilet:eastWall"), true });
  Cols.Add({ 2.30, 4.45, 6.85, 7.00, TEXT("saroToilet:southWall"), true });
  Cols.Add({ 3.66, 4.30, TZ - .23, TZ + .23, TEXT("saroToilet:toilet"), true });
  Cols.Add({ SX - .26, SX + .26, RoomZ0, RoomZ0 + .40, TEXT("saroToilet:basin"), true });
  Cols.Add({ 2.08, 3.0, 6.10, 6.18, TEXT("saroToilet:leaf"), false });
 }
 constexpr double ToiletZ = 5.35, BasinX = 2.98;
 // The way through (SARO-TOILET-FIX, Tom's d81: «inne på doen og ser ut i gangen går det ikke»): from the corridor south of the vending
 // machine, through the middle of the opening, to the room's middle; walked both ways.
 // SARO-TOILET-FIX 26 Nov: through the doorway at z 5.60, as the player walks; the old line (z 5.45..5.50) grazed the corridor's mop
 // bucket (dressing.ts, collider x 1.56..2.00 z 4.80..5.21, "corridor:mopBucket") inside the walker's radius. 5.60 keeps the radius
 // clear of it, of the recessed vending machine (z 6.15..6.95, S47SaroInterior) and, with s47.look.ToiletV2 0, of the generator
 // disconnect's walk box that still stands inside the restroom by the door (fab:panel:generator, z 6.00..6.60).
 const FVector2D Passage[] = { { 1.00, 5.60 }, { 2.10, 5.60 }, { 3.30, 5.80 } };
 // Every point along the way is in an enabled zone and at least R from every enabled collider (as AS47Walker::Walkable and Resolve
 // read them); empty if clear, else where it stops and on what.
 FString PassageBlock(const TArray<FS47Rect>& Zones, const TArray<FS47Rect>& Cols, double R, bool bForward)
 {
  const int32 N = UE_ARRAY_COUNT(Passage);
  for (int32 K = 0; K + 1 < N; ++K)
  {
   const FVector2D A = bForward ? Passage[K] : Passage[N - 1 - K], B = bForward ? Passage[K + 1] : Passage[N - 2 - K];
   const int32 Steps = FMath::Max(1, FMath::CeilToInt(FVector2D::Distance(A, B) / .02));
   for (int32 I = 0; I <= Steps; ++I)
   {
    const FVector2D P = FMath::Lerp(A, B, double(I) / Steps);
    bool bIn = false;
    for (const FS47Rect& Z : Zones) bIn |= Z.bEnabled && P.X >= Z.MinX && P.X <= Z.MaxX && P.Y >= Z.MinZ && P.Y <= Z.MaxZ;
    if (!bIn) return FString::Printf(TEXT("(%.2f, %.2f) is in no walk zone"), P.X, P.Y);
    for (const FS47Rect& C : Cols)
     if (C.bEnabled && P.X > C.MinX - R && P.X < C.MaxX + R && P.Y > C.MinZ - R && P.Y < C.MaxZ + R) return FString::Printf(TEXT("(%.2f, %.2f) runs into %s (x %.2f..%.2f z %.2f..%.2f)"), P.X, P.Y, C.Id.IsEmpty() ? TEXT("an unnamed collider") : *C.Id, C.MinX, C.MaxX, C.MinZ, C.MaxZ);
   }
  }
  return FString();
 }
 // The room-side casing round the opening (a painted steel stop, as the corridor's surround): legs just outside the reveals, a head
 // over it, standing proud of the tiles. Never inside the opening.
 constexpr double CasingW = .07, CasingD = .025;
 // DOORFIT2-20261125 (s47.look.DoorFit, S47EastWing.cpp's switch; 0 = as up to 0.9.208): the leaf as it hangs (pivot, swing, use box,
 // walking rectangles unchanged) stood 15 mm from both reveals and 18 mm under the head, on the saddle with nothing between, and shut
 // against nothing. Fitted: a painted liner 12 mm on each reveal and 7 mm under the head (the same enamel as the casing), the leaf
 // lifted 8 mm off the 12 mm saddle, so 3 mm at the jambs and the head and 8 mm under it; a stop on the corridor side (the leaf swings
 // into the room, so it shuts toward the corridor) that laps the leaf 12 mm and stands 2 mm off its face. SM_Office_Door's own pins
 // stand 12 mm out of its hinge edge at mid-thickness (build_office.py Door_hinge_pin, r 13 mm at x -.50), so they lie buried in
 // the hinge liner while shut; the hinges that show are real butt hinges on the pivot: a knuckle on the axis at the room face, the
 // jamb leaf on the liner and the door leaf on the edge, each 1.5 mm, filling the 3 mm gap as a shut butt hinge does.
 constexpr double FitGap = .003, FitLift = .008, SaddleTop = .012;
 constexpr double FitLinerSide = DoorZ1 - HingeZ - FitGap;                          // 12 mm (and the latch side: HingeZ - LeafWidth - DoorZ0 - FitGap)
 constexpr double FitLinerHead = DoorTop - (SaddleTop + FitLift + LeafHeight) - FitGap; // 7 mm
 constexpr double FitStopX1 = HingeX - LeafDepth - .002, FitStopX0 = FitStopX1 - .018, FitStopLip = .015;
 constexpr double FitHingeH = .12, FitHingeLeafW = .036, FitKnuckleR = .0065;
 // the hinges at the mesh's own pins (.012 + 1.035 + -.80 / 0 / .80 over the floor), lifted with the leaf
 constexpr double FitHingeY[3] = { SaddleTop + FitLift + LeafHeight * .5 - .80, SaddleTop + FitLift + LeafHeight * .5, SaddleTop + FitLift + LeafHeight * .5 + .80 };
 struct FToiletFit { double Hinge = 0, Latch = 0, Head = 0, Bottom = 0, StopLap = 0, StopClear = 0; bool bStop = false; };
 FToiletFit ToiletFit(bool bOn)
 {
  FToiletFit F;
  const double Bottom = SaddleTop + (bOn ? FitLift : 0.), Top = Bottom + LeafHeight, Side = bOn ? FitLinerSide : 0.;
  F.Hinge = DoorZ1 - Side - HingeZ; F.Latch = HingeZ - LeafWidth - (DoorZ0 + Side); F.Head = DoorTop - (bOn ? FitLinerHead : 0.) - Top;
  F.Bottom = Bottom - SaddleTop; F.bStop = bOn; F.StopLap = bOn ? FitStopLip - FitGap : 0.; F.StopClear = bOn ? HingeX - LeafDepth - FitStopX1 : 0.;
  return F;
 }
 bool DoorFitOn()
 {
  static IConsoleVariable* Cv = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.look.DoorFit"));
  return !Cv || Cv->GetInt() != 0;
 }
 // The annex's roof line (Annex.ts: walls 2.8, the slab .4 over them; build_saro.py: the skin and the coping to 3.2): the addition's too.
 constexpr double AnnexTop = 3.2;

 struct FBody
 {
  TWeakObjectPtr<USceneComponent> Root;
  FS47TripoCreature Body;
  FS47RoswellMotion Motion;
  FS47RoswellAudio Foley;
  double Travel = 0;
  bool bShown = false;
 };

 enum class ETest : uint8 { Off, Wait, Corridor, Inside, Visit, After, Done, Exit };

 struct FState
 {
  TWeakObjectPtr<US47Main> Main;
  TWeakObjectPtr<AS47Web> Web;
  TSharedPtr<uint8> Life = MakeShared<uint8>(0);
  bool bBuilt = false, bFloor = false, bFlagsRead = false, bForceFlag = false, bOff = false;
  double LoadedFor = 0;
  FString CutReport;
  // the room
  TWeakObjectPtr<UStaticMeshComponent> Leaf, LeafPick, Knob, KnobPick, SwitchLever, Diffuser, Plaque;
  TWeakObjectPtr<UTextRenderComponent> PlaqueText;
  TArray<TWeakObjectPtr<UStaticMeshComponent>> Blades, StripIn, StripSpill;
  TWeakObjectPtr<UStaticMeshComponent> OutLine;
  TArray<TWeakObjectPtr<UMaterialInstanceDynamic>> StripInMat, StripSpillMat;
  TWeakObjectPtr<UMaterialInstanceDynamic> DiffuserMat, OutLineMat;
  TWeakObjectPtr<URectLightComponent> Tube;
  // SARO-TOILET-V2 round 2: the dust haze (s47.look.ToiletV2Haze) and its level, the tube's smoothed
  TWeakObjectPtr<ULocalFogVolumeComponent> Haze; double HazeK = 0;
  // the outside faces (for the test: their materials), and the site's wear on the annex's east face (g455, no CPU copy once
  // S47SaroSite has its trimmed asset in): it lies across the doorway 12 mm off the old wall and faces the room
  TArray<TWeakObjectPtr<UStaticMeshComponent>> Outside;
  TWeakObjectPtr<UStaticMeshComponent> Grime; int32 GrimeNode = -1; bool bGrimeHidden = false;
  // SARO-TOILET d98: the SARO skin (S47Lived's SM_Lived_SaroExterior, no CPU copy to cut), its block 6 mm off the annex's east face
  // right across the doorway: hidden in game while the player is where it could be seen from (SkinHidden)
  TWeakObjectPtr<UStaticMeshComponent> Skin; bool bSkinHidden = false; double SkinLook = 0;
  double DoorK = 0, DoorTarget = 0, Shake = 0, Spin = 0, TubeStart = 0, T = 0;
  // SARO-TOILET-V2: the V2 room is up; the tube's next stutter and the end of the one under way
  bool bV2 = false; double StutterNext = 0, StutterUntil = -1;
  bool bBolted = false, bLight = true, bLeafMesh = false;
  // DOORFIT2-20261125: the liners, the stop and the hinges' fixed parts (hidden in game while s47.look.DoorFit is 0), the hinges' door
  // leaves (they swing with the leaf), the saddle; bFit as last applied (-1 not yet)
  TArray<TWeakObjectPtr<UStaticMeshComponent>> FitParts, FitLeafPlates;
  int32 FitShown = -1; bool bFit = false;
  // the fan's sound, and the tube's hum
  TWeakObjectPtr<US47Audio> FanAudio;
  TSharedPtr<FS47BufferSourceNode> FanNoise; TSharedPtr<FS47OscillatorNode> FanMotor; TSharedPtr<FS47GainNode> FanGain;
  bool bTubeHum = false;
  // the player
  FVector2D LastPos = FVector2D::ZeroVector; double StillFor = 0, InsideFor = 0; bool bMovedInWait = false;
  // the visit
  EVisit Stage = EVisit::None; double StageT = 0, PathS = 0, PathLen = 0, Yaw = 0, StepSound = 0, ShadeSeen = 0;
  TArray<FVector2D> Path; FVector2D Pos = FVector2D::ZeroVector;
  bool bStops = false, bOpenedExit = false, bTriedTwice = false, bSaw = false, bRattled = false, bForced = false;
  int32 RattleN = 0, VisitNight = 0;
  TUniquePtr<FBody> Body; bool bBodyTried = false;
  // the test
  ETest Test = ETest::Off; double TestT = 0; FString ShotDir; bool bSnapped = false;
  bool bTPassage = false, bTOutside = false, bTLooks = false;
  bool bTCheck = false, bTHidden = false, bTStopped = false, bTTried = false, bTNeverOpen = true, bTHiddenThrough = true, bTMusic = false, bTMusicPool = false, bTOpenAgain = false;
  double TMaxK = 0, TStopDist = 1e9;
 };
 TUniquePtr<FState>& State() { static TUniquePtr<FState> S; return S; }

 FS47FreeformSession* Session(const US47Main* M) { return M && M->IsFreeform() && M->Freeform && M->Freeform->Active() ? M->Freeform.Get() : nullptr; }
 bool AtSaro(const US47Main* M) { return M && M->Web && M->World && M->Web->IsLoaded() && M->Web->Area() == TEXT("saro") && M->World->Area == TEXT("saro"); }
 bool Powered(const US47Main* M) { return M && M->Story && !M->Story->bDark; }
 bool CorridorLit(const US47Main* M) { return Powered(M) && (!M->RoomLights || M->RoomLights->RoomEnabled(TEXT("corridor"))); }
 bool TubeOn(const US47Main* M, const FState& St) { return St.bLight && Powered(M); }
 bool LampOn(const US47Main* M) { return M && M->Night && M->Night->Flashlight && M->Night->Flashlight->bOn; }
 bool InRoom(double X, double Z) { return X >= RoomX0 - .02 && X <= RoomX1 && Z >= RoomZ0 && Z <= RoomZ1; }
 bool InDoorway(double X, double Z) { return X >= WallX0 && X < RoomX0 - .02 && Z >= DoorZ0 && Z <= DoorZ1; }
 bool PlayerInside(const US47Main* M) { return AtSaro(M) && M->Player && InRoom(M->Player->Pos.X, M->Player->Pos.Z); }
 bool Shut(const FState& St) { return St.DoorK < .01; }
 bool Lit(const US47Main* M, const FState& St) { return TubeOn(M, St) || LampOn(M); }

 // The leaf at an angle (radians, into the room): its middle and its yaw. SM_Office_Door is centred, 1 x 2.07 x .055, hinged at -X.
 FVector LeafDir(double A) { return FVector(FMath::Sin(A), 0, -FMath::Cos(A)); }        // hinge to latch
 FVector LeafOut(double A) { return FVector(-FMath::Cos(A), 0, -FMath::Sin(A)); }       // the corridor face's normal
 FVector LeafMiddle(double A) { return FVector(HingeX, .012 + LeafHeight * .5, HingeZ) + LeafDir(A) * (LeafWidth * .5) + LeafOut(A) * (LeafDepth * .5); }
 // A point on the leaf in its own terms (along from the hinge, up from the floor, out toward the corridor).
 FVector LeafPoint(double A, double Along, double Up, double Out) { return FVector(HingeX, Up, HingeZ) + LeafDir(A) * Along + LeafOut(A) * (LeafDepth * .5 + Out); }
 // (fitted, the rattle goes into the room and back to the stop, never through it)
 double LeafAngle(const FState& St) { const double R = FMath::Sin(St.T * 57.); return HALF_PI * St.DoorK + St.Shake * .012 * (St.bFit ? FMath::Abs(R) : R); }

 void Sfx(US47Main* M, const FString& Name, const FVector& At, float Gain, float Rate = 1.f, float When = 0.f, float Lp = 0.f)
 {
  if (!M || !M->Audio) return;
  FS47Sound O; O.At = At; O.Gain = Gain; O.Rate = Rate; O.When = When; O.Lp = Lp;
  M->Audio->Sfx(Name, O);
 }
 // Whatever comes from the corridor while the player is shut in: through the leaf, low and duller.
 bool Muffled(const US47Main* M, const FState& St) { return PlayerInside(M) && Shut(St); }
 void OutsideSfx(US47Main* M, const FState& St, const FString& Name, const FVector& At, float Gain, float Rate = 1.f, float When = 0.f)
 {
  const bool bM = Muffled(M, St);
  Sfx(M, Name, At, bM ? Gain * .6f : Gain, Rate, When, bM ? 760.f : 0.f);
 }

 // ---------------------------------------------------------------- build ----------------------------------------------------------------
 UStaticMeshComponent* Part(AS47Web* W, int32 Parent, const FString& Name, UStaticMesh* Mesh, UMaterialInterface* Mat, const FVector& At, const FVector& Size,
  const FRotator& Rot = FRotator::ZeroRotator, bool bShadow = true)
 {
  const FS47WebNode* P = W->Node(Parent);
  if (!P || !P->Comp.IsValid() || !Mesh) return nullptr;
  auto* C = NewObject<UStaticMeshComponent>(W, MakeUniqueObjectName(W, UStaticMeshComponent::StaticClass(), FName(*(TEXT("S47SaroToilet_") + Name))));
  C->SetMobility(EComponentMobility::Movable); C->SetupAttachment(P->Comp.Get()); C->SetStaticMesh(Mesh);
  if (Mat) C->SetMaterial(0, Mat);
  C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCollisionResponseToAllChannels(ECR_Ignore); C->SetCastShadow(bShadow);
  W->AddInstanceComponent(C); C->RegisterComponent();
  C->SetWorldLocationAndRotation(S47Three::ToUE(At), Rot); C->SetWorldScale3D(S47Three::DirToUE(Size));
  W->AdoptNode(C, Parent, TEXT("saroToilet:") + Name);
  return C;
 }
 // An invisible box for the line of sight to pick (as S47Hide's), or to block sight (Visibility) as the walls do.
 UStaticMeshComponent* Blocker(AS47Web* W, int32 Parent, const FString& Name, const FVector& At, const FVector& Size, bool bPick, int32* OutNode = nullptr, bool bAlsoSight = false)
 {
  const FS47WebNode* P = W->Node(Parent);
  UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
  if (!P || !P->Comp.IsValid() || !Cube) return nullptr;
  auto* C = NewObject<UStaticMeshComponent>(W, MakeUniqueObjectName(W, UStaticMeshComponent::StaticClass(), FName(*(TEXT("S47SaroToilet_") + Name))));
  C->SetStaticMesh(Cube); C->SetupAttachment(P->Comp.Get()); C->SetMobility(EComponentMobility::Movable); C->SetCastShadow(false);
  C->SetCollisionResponseToAllChannels(ECR_Ignore);
  C->SetCollisionResponseToChannel(bPick ? ECC_GameTraceChannel1 : ECC_Visibility, ECR_Block);
  if (bAlsoSight) C->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
  C->SetCollisionEnabled(ECollisionEnabled::QueryOnly); C->SetVisibility(false); C->SetHiddenInGame(true);
  W->AddInstanceComponent(C); C->RegisterComponent();
  C->SetWorldLocation(S47Three::ToUE(At)); C->SetWorldScale3D(S47Three::DirToUE(Size));
  const int32 Node = W->AdoptNode(C, Parent, TEXT("saroToilet:") + Name);
  if (Node >= 0) W->ObjAt(Node).SetScale(Size);
  if (OutNode) *OutNode = Node;
  return C;
 }
 UStaticMeshComponent* MeshPart(AS47Web* W, int32 Parent, const FString& Name, const FMeshData& D, UMaterialInterface* Mat)
 {
  UStaticMesh* Mesh = BuildMesh(W, D, Mat);
  const FS47WebNode* P = W->Node(Parent);
  if (!Mesh || !P || !P->Comp.IsValid()) return nullptr;
  auto* C = NewObject<UStaticMeshComponent>(W, MakeUniqueObjectName(W, UStaticMeshComponent::StaticClass(), FName(*(TEXT("S47SaroToilet_") + Name))));
  C->SetMobility(EComponentMobility::Movable); C->SetupAttachment(P->Comp.Get()); C->SetStaticMesh(Mesh); C->SetMaterial(0, Mat);
  C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCollisionResponseToAllChannels(ECR_Ignore); C->SetCastShadow(true);
  W->AddInstanceComponent(C); C->RegisterComponent(); C->SetWorldTransform(FTransform::Identity);
  W->AdoptNode(C, Parent, TEXT("saroToilet:") + Name);
  return C;
 }

 // The export's old door, its handle and sign, and the wall's faces where the doorway goes (Annex.ts; measured on the export's
 // geo_002.glb: g313 the shell's east wall, 14 triangles; g341 its corridor face, 2; g346 the skirting at x 2.0, 4; g349 the leaf, 12;
 // g351 the handle, 12; node 534 the RESTROOMS card on the leaf, its own 2). The site's wear on the outer face (g455, node 661) is not cut:
 // its faces run the annex's whole length (z 4.8..10.8, so none lies inside a doorway box), S47SaroSite swaps its mesh for a trimmed
 // asset without a CPU copy and checks its 1712 triangles. That was the wall Tom saw in the doorway from inside (d81); see Grime.
 bool Cut(AS47Web* W, FState& St)
 {
  struct FCut { int32 Node, Geo; FBox Box; int32 Min, Max; bool bRequired; };
  const FCut Cuts[] = {
   { 480, 313, FBox(FVector(1.99, -.01, 4.79), FVector(2.31, 2.81, 10.81)), 6, 16, true },
   { 522, 341, FBox(FVector(1.99, -.01, 4.79), FVector(2.01, 2.81, 10.81)), 2, 2, true },
   { 527, 346, FBox(FVector(1.99, -.01, 4.80), FVector(2.01, .11, 6.60)), 2, 4, false },
   { 530, 349, FBox(FVector(1.95, -.01, 5.21), FVector(2.011, 2.06, 6.19)), 12, 12, true },
   { 532, 351, FBox(FVector(1.90, .94, 5.24), FVector(1.975, 1.06, 5.46)), 12, 12, false },
  };
  // all or nothing for the wall: check first that every required batch is there and cuttable
  for (const FCut& C : Cuts)
  {
   const FS47WebNode* N = W->Node(C.Node);
   const auto* Comp = N ? Cast<UStaticMeshComponent>(N->Comp.Get()) : nullptr;
   const UStaticMesh* Mesh = Comp ? Comp->GetStaticMesh() : nullptr;
   if (C.bRequired && (!N || N->Geo != C.Geo || !Mesh || !Mesh->bAllowCPUAccess)) { St.CutReport = FString::Printf(TEXT("node %d (g%d) differs or has no CPU data; the old door stays"), C.Node, C.Geo); return false; }
  }
  FString Report;
  for (const FCut& C : Cuts)
  {
   const FS47WebNode* N = W->Node(C.Node);
   auto* Comp = N && N->Geo == C.Geo ? Cast<UStaticMeshComponent>(N->Comp.Get()) : nullptr;
   bool bAll = false;
   UStaticMesh* Before = Comp ? Comp->GetStaticMesh() : nullptr;
   const int32 Got = Comp ? CutComponent(W, Comp, C.Box, bAll) : -1;
   if (C.Geo == 313 && Comp) S47OfficeWindow::RestroomCut(W, Comp, Before, Comp->GetStaticMesh());
   if (bAll) { W->SetVisible(C.Node, false); Comp->SetVisibility(false); Comp->SetHiddenInGame(true); Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision); }
   Report += FString::Printf(TEXT(" g%d %s"), C.Geo, Got < 0 ? TEXT("kept (no CPU data)") : *FString::Printf(TEXT("-%d%s"), Got, Got < C.Min || Got > C.Max ? TEXT(" (unexpected)") : TEXT("")));
  }
  // the RESTROOMS card on the old leaf: its own node (a new plate is on the new leaf)
  if (const FS47WebNode* N = W->Node(534); N && N->Geo == 353)
  {
   W->SetVisible(534, false);
   if (auto* C = Cast<UPrimitiveComponent>(N->Comp.Get())) { C->SetVisibility(false); C->SetHiddenInGame(true); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); }
   Report += TEXT(" card hidden");
  }
  // the old pick box (Chapter2's "Not now.", looks.ts's words): the new leaf answers for it
  FS47Obj Old = W->Obj(TEXT("annex.objs.restroomDoor"));
  if (Old) { Old.SetVisible(false); if (const FS47WebNode* N = W->Node(Old.I)) if (auto* C = Cast<UPrimitiveComponent>(N->Comp.Get())) C->SetCollisionEnabled(ECollisionEnabled::NoCollision); }
  St.CutReport = Report;
  return true;
 }

 void AddInteractions(US47Main* M, FState& St, int32 DoorNode, int32 BoltNode, int32 SwitchNode, const TArray<TPair<int32, FString>>& Looks);

 bool Build(US47Main* M, FState& St)
 {
  AS47Web* W = M->Web.Get();
  const int32 Group = W->Handle(TEXT("annex.group")), Interior = W->Handle(TEXT("annex.interior"));
  USceneComponent* GroupComp = nullptr; USceneComponent* InteriorComp = nullptr;
  if (const FS47WebNode* G = W->Node(Group)) GroupComp = G->Comp.Get();
  if (const FS47WebNode* In = W->Node(Interior)) InteriorComp = In->Comp.Get();
  if (!GroupComp || !InteriorComp || !W->NodeWorldThree(Group).Equals(FTransform::Identity, .0001)) return false;
  // the materials the walls already have, before the cut
  UMaterialInterface* Ext = nullptr; UMaterialInterface* Paint = nullptr;
  if (const FS47WebNode* N = W->Node(480)) if (auto* C = Cast<UStaticMeshComponent>(N->Comp.Get())) Ext = C->GetMaterial(0);
  if (const FS47WebNode* N = W->Node(522)) if (auto* C = Cast<UStaticMeshComponent>(N->Comp.Get())) Paint = C->GetMaterial(0);
  if (!Ext) Ext = Flat(W, 0x9a958a, .95f);
  if (!Paint) Paint = Flat(W, 0xa69d88, .92f);
  // the project's own finishes first (Town laundromat tiles, its floor tile, the Office ceiling tile and metal); flat colours where a
  // package is missing (a public clone)
  UMaterialInterface* Tile = LoadMat(TEXT("/Game/TownBuildings/Materials/M_Town_LaundryTileCream"));
  UMaterialInterface* Band = LoadMat(TEXT("/Game/TownBuildings/Materials/M_Town_LaundryTileGreen"));
  UMaterialInterface* Floor = LoadMat(TEXT("/Game/TownBuildings/Materials/M_Town_FloorTile"));
  UMaterialInterface* Ceiling = LoadMat(TEXT("/Game/Signal47/Art/Office/Materials/M_Office_CeilingTile"));
  UMaterialInterface* Chrome = LoadMat(TEXT("/Game/Signal47/Art/Office/Materials/M_Office_BrushedMetal"));
  UMaterialInterface* Enamel = LoadMat(TEXT("/Game/Signal47/Art/Office/Materials/M_Office_CabinetEnamel"));
  if (!Tile) Tile = Flat(W, 0xd9d4c2, .35f);
  if (!Band) Band = Flat(W, 0x5d7f6e, .35f);
  if (!Floor) Floor = Flat(W, 0xbdb8aa, .5f);
  if (!Ceiling) Ceiling = Flat(W, 0xd6d2c6, .95f);
  if (!Chrome) Chrome = Flat(W, 0xb8bcbe, .3f, 1.f);
  if (!Enamel) Enamel = Flat(W, 0xe6e2d6, .5f);
  UMaterialInterface* UpperPaint = Flat(W, 0xd8d2c0, .88f);
  UMaterialInterface* Porcelain = Flat(W, 0xeeebe2, .16f);
  UMaterialInterface* Seat = Flat(W, 0x1d1c1a, .4f);
  UMaterialInterface* Water = Flat(W, 0x8f9a9a, .04f, .2f);
  UMaterialInterface* Mirror = Flat(W, 0xe2e6e6, .01f, 1.f);
  UMaterialInterface* Grille = Flat(W, 0xcfccc3, .5f, .2f);
  UMaterialInterface* Blade = Flat(W, 0x4b4f50, .5f, .3f);
  UMaterialInterface* Plate = Flat(W, 0xe9e3cf, .45f);
  UMaterialInterface* Dark = Flat(W, 0x2a2724, .5f);
  UMaterialInterface* Saddle = Flat(W, 0x8c8a84, .35f, .8f);
  UMaterialInstanceDynamic* DiffuserMat = Flat(W, 0xe9ebe6, .3f);
  UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
  UStaticMesh* Cyl = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
  UStaticMesh* Plane = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
  if (!Cube || !Cyl || !Plane || !Porcelain || !Ext || !Paint) return false;
  // SARO-TOILET-V2: all eight or none
  UStaticMesh* V2Shell = nullptr; UStaticMesh* V2WC = nullptr; UStaticMesh* V2Basin = nullptr; UStaticMesh* V2Mirror = nullptr;
  UStaticMesh* V2Towels = nullptr; UStaticMesh* V2Paper = nullptr; UStaticMesh* V2Bucket = nullptr; UStaticMesh* V2Tube = nullptr;
  if (CVarToiletV2.GetValueOnGameThread() != 0)
  {
   V2Shell = V2Mesh(TEXT("SM_SaroToiletV2_Shell")); V2WC = V2Mesh(TEXT("SM_SaroToiletV2_WC")); V2Basin = V2Mesh(TEXT("SM_SaroToiletV2_Basin"));
   V2Mirror = V2Mesh(TEXT("SM_SaroToiletV2_Mirror")); V2Towels = V2Mesh(TEXT("SM_SaroToiletV2_Towels")); V2Paper = V2Mesh(TEXT("SM_SaroToiletV2_Paper"));
   V2Bucket = V2Mesh(TEXT("SM_SaroToiletV2_Bucket")); V2Tube = V2Mesh(TEXT("SM_SaroToiletV2_Tube"));
  }
  const bool bV2 = V2Shell && V2WC && V2Basin && V2Mirror && V2Towels && V2Paper && V2Bucket && V2Tube && V2Tube->GetStaticMaterials().Num() >= 2;
  St.bV2 = bV2;
  // everything this needs is here: now the old door goes
  if (!Cut(W, St)) { UE_LOG(LogS47SaroToilet, Warning, TEXT("S47: saro toilet: %s"), *St.CutReport); return false; }

  // ---- the shell: outside, the corridor's end wall round its opening, the room's finishes ----
  // SARO-TOILET-FIX (Tom, d81: «do-tilbygget har ikke utvendige teksturer»): the addition is rendered as the SARO building's own
  // finishes (S47SaroSite's SM_SaroSite_Facade: M_SaroSite_Stucco on the walls, M_SaroSite_Concrete on the slab, M_SaroSite_Roof on
  // top), with Tools/sarosite/meshkit.py's UVs (stucco 1 m a tile, concrete 2 m), not the export's annex batch material spread over
  // new faces. The export's material and flat colours only where a package is missing (a public clone).
  // SARO-TOILET d98 (Tom, d98: «tilbygget ... har fortsatt ikke SARO sine veggteksturer utvendig, og matcher heller ikke høyden»):
  // the stucco above was SM_SaroSite_Facade's, the east wing's; the annex it stands against wears the painted block skin
  // (SM_Lived_SaroExterior, ArtSource/Lived/saro/build_saro.py: M_Lived_BlockSaro 1.6 m a tile from y -.6 to the annex's roof at
  // 3.2, M_Lived_Coping 2 m round the roof's edge at 3.2, M_Lived_OutGrime bands at the foot and under the coping). So the addition's
  // two outer faces are that block, laid by the same projection (the joints run on from the annex's), from -.66 to 3.2, its roof
  // level with the annex's (Annex.ts: H 2.8 and the 0.4 slab), coping on the open edges as the annex's (build_saro coping(): .34 wide,
  // .055 thick, a .05 lip outside, its line .12 off the wall), the dust and the rain bands as the skin's. The SaroSite and export
  // materials, and flat colours, only where a package is missing (a public clone).
  {
   constexpr double Foot = -.66, Top = AnnexTop, CopW = .34, CopT = .055, CopLip = .05, CopOut = .12;
   UMaterialInterface* Block = LoadMat(TEXT("/Game/Lived/Saro/Materials/M_Lived_BlockSaro"));
   UMaterialInterface* Coping = LoadMat(TEXT("/Game/Lived/Saro/Materials/M_Lived_Coping"));
   UMaterialInterface* Dirt = LoadMat(TEXT("/Game/Lived/Saro/Materials/M_Lived_OutGrime"));
   UMaterialInterface* RoofTop = LoadMat(TEXT("/Game/SaroSite/Materials/M_SaroSite_Roof"));
   if (!Block) Block = LoadMat(TEXT("/Game/SaroSite/Materials/M_SaroSite_Stucco"));
   if (!Block) Block = Ext;
   if (!Coping) Coping = Flat(W, 0x8d8f8a, .45f, .6f);
   if (!RoofTop) RoofTop = Flat(W, 0x3a3b36, .95f);
   FMeshData Wa, Co, Ro;
   Wa.Proj = 1.6; Co.Proj = 2.;
   Wa.Box(FVector(4.30, Foot, 4.80), FVector(4.45, Top, 7.00), 1., 1 | 4 | 8 | 16);        // east wall (the inside is tiled)
   Wa.Box(FVector(2.30, Foot, 6.85), FVector(4.30, Top, 7.00), 1., 1 | 2 | 4 | 8 | 16);    // south wall
   // the coping: east edge from the control room's wall (z 4.8) round the corner, south edge to the annex's own (its outer edge x 2.59)
   const double Ex = 4.45 + CopOut, Sz = 7.00 + CopOut;
   Co.Box(FVector(Ex - CopW * .5, Top, 4.81), FVector(Ex + CopW * .5, Top + CopT, Sz + CopW * .5), 1., 16);
   Co.Box(FVector(2.30 + CopOut + CopW * .5, Top, Sz - CopW * .5), FVector(Ex - CopW * .5, Top + CopT, Sz + CopW * .5), 1., 1 | 2);
   Co.Box(FVector(Ex + CopW * .5 + .006, Top - CopLip, 4.81), FVector(Ex + CopW * .5 + .018, Top, Sz + CopW * .5 + .018), 1., 16);
   Co.Box(FVector(2.30 + CopOut + CopW * .5, Top - CopLip, Sz + CopW * .5 + .006), FVector(Ex + CopW * .5 + .006, Top, Sz + CopW * .5 + .018), 1., 1 | 2);
   Ro.Face(1, 1, Top, 2.30, 4.45, 4.80, 7.00, 2.);                                          // the roof, under the coping's inner edge
   St.Outside.Add(MeshPart(W, Group, TEXT("shell"), Wa, Block));
   St.Outside.Add(MeshPart(W, Group, TEXT("coping"), Co, Coping));
   St.Outside.Add(MeshPart(W, Group, TEXT("roof"), Ro, RoofTop));
   FMeshData An; An.Face(0, 1, 2.30, 0, 2.80, 7.00, 10.80, 2.);                           // the annex wall's outer face, south of it, as before
   St.Outside.Add(MeshPart(W, Group, TEXT("annexFace"), An, Ext));
   if (Dirt)
   {
    // build_saro.py band(): 12 mm off the wall, U the length / 3 from a random start, V a strip of the atlas (after the import's turn:
    // dust .25 at the foot to 0 at its top, rain .5 at its foot to .25 under the coping)
    FMeshData Gr;
    FRandomStream R(4711);
    auto AddBand = [&](bool bEast, double Y0, double Y1, float VFoot, float VTop)
    {
     const float U = R.FRand(), L = float((bEast ? 7.00 + .012 - 4.80 : 4.45 + .012 - 2.30) / 3.);
     if (bEast)
     {
      const double X = 4.45 + .012;   // along z; U grows toward -z as the skin's
      Gr.QuadUV(FVector(X, Y0, 7.012), FVector(X, Y0, 4.80), FVector(X, Y1, 4.80), FVector(X, Y1, 7.012), FVector(1, 0, 0), FVector(0, 0, -1),
       { FVector2f(U, VFoot), FVector2f(U + L, VFoot), FVector2f(U + L, VTop), FVector2f(U, VTop) });
     }
     else
     {
      const double Z = 7.00 + .012;
      Gr.QuadUV(FVector(2.30, Y0, Z), FVector(4.462, Y0, Z), FVector(4.462, Y1, Z), FVector(2.30, Y1, Z), FVector(0, 0, 1), FVector(1, 0, 0),
       { FVector2f(U, VFoot), FVector2f(U + L, VFoot), FVector2f(U + L, VTop), FVector2f(U, VTop) });
     }
    };
    for (const bool bEast : { true, false }) { AddBand(bEast, -.5, 1.15, .25f, 0.f); AddBand(bEast, Top - 1.0, Top - .02, .5f, .25f); }
    if (UStaticMeshComponent* GrimeC = MeshPart(W, Group, TEXT("grime"), Gr, Dirt)) GrimeC->SetCastShadow(false);
   }
  }
  {
   FMeshData D;
   D.Face(0, -1, WallX0, 0, 2.80, 4.80, DoorZ0, 1.2);
   D.Face(0, -1, WallX0, 0, 2.80, DoorZ1, 10.80, 1.2);
   D.Face(0, -1, WallX0, DoorTop, 2.80, DoorZ0, DoorZ1, 1.2);
   D.Face(2, 1, DoorZ0, WallX0, WallX1, 0, DoorTop, 1.2);                                   // the reveals and the head
   D.Face(2, -1, DoorZ1, WallX0, WallX1, 0, DoorTop, 1.2);
   D.Face(1, -1, DoorTop, WallX0, WallX1, DoorZ0, DoorZ1, 1.2);
   MeshPart(W, Group, TEXT("endWall"), D, Paint);
  }
  // The six FBX meshes have room coordinates baked in. The tube and mirror
  // use per-session dynamic materials and stay with Web.
  int32 Authored = 0, Bound = 0;
  TMap<FName, AActor*> Fixtures;
  if (ULevel* Level = W->SaroLayer ? W->SaroLayer->Get() : nullptr)
   for (AActor* A : Level->Actors)
    if (IsValid(A))
     for (const FName& Key : A->Tags)
      if (Key.ToString().StartsWith(TEXT("S47SaroPart.toilet.")))
      {
       ++Authored;
       Fixtures.Add(Key, A);
       W->SaroLayer->Mask(A, true);
      }
  const auto FixedV2 = [&](const TCHAR* PartName, UStaticMesh* Model) -> UStaticMeshComponent*
  {
   if (Authored)
   {
    const FName Key(*(TEXT("S47SaroPart.toilet.") + Model->GetName()));
    const FString NodeName = FString(TEXT("saroToilet:")) + PartName;
    int32 Index = INDEX_NONE;
    // Only these two props ride the north wall. Their pivots are at the SARO origin.
    // Stay clear of the mirror to the west. The other four have fixed walk or shell geometry.
    AActor* Fixture = Fixtures.FindRef(Key);
    const bool bWall = Fixture && (Model == V2Towels || Model == V2Paper);
    FTransform Required = FTransform::Identity;
    if (bWall)
    {
     const double X = Fixture->GetActorLocation().X;
     if (Fixture->GetAttachParentActor() || Fixture->IsEditorOnly() || !FMath::IsFinite(X)
         || (Model == V2Towels ? X < 0. || X > 25. : X < -10. || X > 10.))
     {
      UE_LOG(LogS47SaroToilet, Error, TEXT("S47: invalid north wall mount %s"), *Key.ToString());
      return nullptr;
     }
     Required.SetTranslation(FVector(X, 0., 0.));
    }
    if (auto* C = W->SaroLayer->BindSaroPart(W, Key, Interior, *NodeName, Index, Model, &Required))
    {
     ++Bound;
     return C;
    }
    if (bWall) return nullptr; // An invalid authored mount must not silently respawn at the old position.
   }
   return Part(W, Interior, PartName, Model, nullptr, FVector::ZeroVector, FVector(1));
  };
  if (bV2) FixedV2(TEXT("v2Shell"), V2Shell);   // the floor, the tiles, the band, the paint
  // SARO-TOILET-V2 dark fix: with only the imported shell inside, Lumen lit the shut, switched-off room evenly (the shell's surface cache
  // carries light from outside its single-sided box; s47.debug bisect 26 Nov: the old faces as hidden GI-only geometry make it dark again).
  // So under V2 the old floor, tiles, band and paint are still built, hidden in game, but kept for Lumen and for shadows, offset 3 mm
  // behind V2Shell's faces so coplanar faces never self-shadow V2Shell's Lumen surface cache cards.
  auto GiOnly = [bV2](UStaticMeshComponent* C) { if (C && bV2) { C->SetAffectIndirectLightingWhileHidden(true); C->SetCastHiddenShadow(true); C->SetHiddenInGame(true); } };
  const double GiOut = bV2 ? .003 : 0.;
  {
   {
    FMeshData F;
    F.Face(1, 1, .004 - GiOut, WallX0, RoomX1 + GiOut, RoomZ0 - GiOut, RoomZ1 + GiOut, 1.);
    GiOnly(MeshPart(W, Interior, TEXT("floor"), F, Floor));
   }
   FMeshData Ce; Ce.Face(1, -1, 2.55, WallX1, RoomX1, RoomZ0, RoomZ1, 1.2);
   MeshPart(W, Interior, TEXT("ceiling"), Ce, Ceiling);
   // tiles to 1.4 m, a green band, cream paint over it to the ceiling; the west wall round the doorway
   auto Walls = [GiOut](FMeshData& Out, double Y0, double Y1, double Rep)
   {
    Out.Face(2, 1, RoomZ0 - GiOut, WallX1, RoomX1 + GiOut, Y0, Y1, Rep);
    Out.Face(2, -1, RoomZ1 + GiOut, WallX1, RoomX1 + GiOut, Y0, Y1, Rep);
    Out.Face(0, -1, RoomX1 + GiOut, Y0, Y1, RoomZ0 - GiOut, RoomZ1 + GiOut, Rep);
    Out.Face(0, 1, WallX1 + .02 - GiOut, Y0, Y1, RoomZ0 - GiOut, DoorZ0, Rep);
    Out.Face(0, 1, WallX1 + .02 - GiOut, Y0, Y1, DoorZ1, RoomZ1 + GiOut, Rep);
    if (Y1 > DoorTop) Out.Face(0, 1, WallX1 + .02 - GiOut, FMath::Max(Y0, DoorTop), Y1, DoorZ0, DoorZ1, Rep);
   };
   {
    FMeshData Ti; Walls(Ti, 0, 1.40, 1.); GiOnly(MeshPart(W, Interior, TEXT("tiles"), Ti, Tile));
    FMeshData Ba; Walls(Ba, 1.40, 1.48, 1.); GiOnly(MeshPart(W, Interior, TEXT("band"), Ba, Band));
    FMeshData Up; Walls(Up, 1.48, 2.55, 1.2); GiOnly(MeshPart(W, Interior, TEXT("paint"), Up, UpperPaint));
   }
   // the doorway's west lining edge (between the old wall's face at 2.30 and the tiles at 2.32)
   FMeshData Ed;
   Ed.Face(2, 1, DoorZ0, WallX1, WallX1 + .02, 0, DoorTop, 1.); Ed.Face(2, -1, DoorZ1, WallX1, WallX1 + .02, 0, DoorTop, 1.);
   MeshPart(W, Interior, TEXT("liningEdge"), Ed, Tile);
  }
  // sight: the walls block the Visibility channel (the grey ones' ClearLine, the light's search), the shut leaf too
  Blocker(W, Group, TEXT("sightNorthOfDoor"), FVector(2.15, 1.4, (4.80 + DoorZ0) * .5), FVector(.3, 2.8, DoorZ0 - 4.80), false);
  Blocker(W, Group, TEXT("sightSouthOfDoor"), FVector(2.15, 1.4, (DoorZ1 + 10.80) * .5), FVector(.3, 2.8, 10.80 - DoorZ1), false);
  Blocker(W, Group, TEXT("sightHead"), FVector(2.15, (DoorTop + 2.8) * .5, 5.70), FVector(.3, 2.8 - DoorTop, DoorZ1 - DoorZ0), false);
  Blocker(W, Group, TEXT("sightEast"), FVector(4.375, 1.31, 5.90), FVector(.15, 2.62, 2.2), false);
  Blocker(W, Group, TEXT("sightSouth"), FVector(3.375, 1.31, 6.925), FVector(2.15, 2.62, .15), false);
  Blocker(W, Group, TEXT("sightRoof"), FVector(3.40, 2.74, 5.95), FVector(2.3, .24, 2.3), false);

  // ---- the toilet against the east wall, facing the door ----
  TArray<TPair<int32, FString>> Looks;
  auto Look = [&](UStaticMeshComponent* C, const TCHAR* Say)
  {
   if (!C) return;
   if (C->GetOwner() != W)
   {
    if (!W->SaroLayer || !W->SaroLayer->EnableRestroomLook(C))
    {
     UE_LOG(LogS47SaroToilet, Error, TEXT("S47: restroom use binding failed for %s"), *C->GetName());
     return;
    }
   }
   else
   {
    C->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Block);
    C->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
   }
   for (int32 I = 0; I < W->PartCount(); ++I) if (const FS47WebNode* N = W->Node(I)) if (N->Comp.Get() == C) { Looks.Add({ I, FString(Say) }); break; }
  };
  const double TZ = ToiletZ;
  const double SX = BasinX;
  if (bV2)
  {
   // SARO-TOILET-V2: the WC, the basin and its taps and trap, the mirror, the paper, the towel cabinet, the mop bucket (scene_spec.json)
   Look(FixedV2(TEXT("v2WC"), V2WC), TEXT("A plain white toilet with a black seat. Somebody has scrubbed it since Dale's note came down; the rust under the rim stayed."));
   Look(FixedV2(TEXT("v2Basin"), V2Basin), TEXT("A wall basin, one tap for hot that runs cold. The cold one has left a brown line down to the drain."));
   if (UStaticMeshComponent* MirrorC = Part(W, Interior, TEXT("v2Mirror"), V2Mirror, nullptr, FVector::ZeroVector, FVector(1)))
   {
    if (UMaterialInstanceDynamic* Mid = MirrorC->CreateDynamicMaterialInstance(0))
     Mid->SetScalarParameterValue(TEXT("GlassRoughScale"), .05f);
    Look(MirrorC, TEXT("The mirror is going black from its edges in. In the dark it holds nothing at all."));
   }
   FixedV2(TEXT("v2Paper"), V2Paper);
   Look(FixedV2(TEXT("v2Towels"), V2Towels), TEXT("Paper towels, the brown kind. One hangs out of the slot, as somebody left it."));
   Look(FixedV2(TEXT("v2Bucket"), V2Bucket), S47TextCritic::T(TEXT("A mop in a bucket of gray water. Whoever had the night shift before you meant to come back for it."),TEXT("A mop in a bucket of grey water. Whoever had the night shift before you meant to come back for it.")));
  }
  else
  {
  Part(W, Interior, TEXT("tank"), Cube, Porcelain, FVector(4.195, .68, TZ), FVector(.19, .36, .46));
  Part(W, Interior, TEXT("tankLid"), Cube, Porcelain, FVector(4.19, .875, TZ), FVector(.22, .03, .49));
  Part(W, Interior, TEXT("flush"), Cube, Chrome, FVector(4.092, .80, TZ - .17), FVector(.03, .015, .07));
  Part(W, Interior, TEXT("pedestal"), Cyl, Porcelain, FVector(4.0, .19, TZ), FVector(.26, .38, .22));
  UStaticMeshComponent* Bowl = Part(W, Interior, TEXT("bowl"), Cyl, Porcelain, FVector(3.93, .355, TZ), FVector(.50, .12, .38));
  Part(W, Interior, TEXT("seat"), Cyl, Seat, FVector(3.915, .428, TZ), FVector(.46, .025, .37));
  Part(W, Interior, TEXT("water"), Cyl, Water, FVector(3.905, .433, TZ), FVector(.30, .02, .22));
  Part(W, Interior, TEXT("lid"), Cube, Seat, FVector(4.08, .66, TZ), FVector(.025, .40, .36));
  Part(W, Interior, TEXT("paperHolder"), Cube, Chrome, FVector(3.92, .72, RoomZ0 + .03), FVector(.15, .03, .05));
  Part(W, Interior, TEXT("paper"), Cyl, UpperPaint, FVector(3.92, .69, RoomZ0 + .09), FVector(.11, .11, .11), FRotator(90, 0, 0));
  Look(Bowl, TEXT("A plain white toilet with a black seat. Somebody has scrubbed it since Dale's note came down."));
  // ---- the basin on the north wall, a steel mirror over it ----
  UStaticMeshComponent* Basin = Part(W, Interior, TEXT("basin"), Cube, Porcelain, FVector(SX, .80, RoomZ0 + .20), FVector(.50, .14, .40));
  Part(W, Interior, TEXT("basinWell"), Cyl, Water, FVector(SX, .871, RoomZ0 + .22), FVector(.36, .006, .26));
  Part(W, Interior, TEXT("tapBody"), Cube, Chrome, FVector(SX, .92, RoomZ0 + .05), FVector(.06, .08, .05));
  Part(W, Interior, TEXT("spout"), Cube, Chrome, FVector(SX, .955, RoomZ0 + .11), FVector(.03, .025, .12));
  for (const double Dx : { -.12, .12 }) Part(W, Interior, TEXT("tap"), Cube, Chrome, FVector(SX + Dx, .915, RoomZ0 + .06), FVector(.05, .03, .04));
  Part(W, Interior, TEXT("trap"), Cyl, Chrome, FVector(SX, .46, RoomZ0 + .08), FVector(.04, .62, .04));
  Part(W, Interior, TEXT("mirrorFrame"), Cube, Chrome, FVector(SX, 1.58, RoomZ0 + .004), FVector(.50, .64, .006));
  UStaticMeshComponent* Glass = Part(W, Interior, TEXT("mirror"), Cube, Mirror, FVector(SX, 1.58, RoomZ0 + .009), FVector(.46, .60, .006));
  Look(Basin, TEXT("A wall basin, one tap for hot that runs cold. A sliver of soap."));
  Look(Glass, TEXT("A steel mirror screwed to the tiles. In the dark it holds nothing at all."));
  }
  // ---- the tube on the ceiling ----
  if (bV2)
  {
   // SARO-TOILET-V2: the wraparound fixture; its lens (slot 1) is driven as the old diffuser was. No shadow: the light is under it.
   St.Diffuser = Part(W, Interior, TEXT("v2Tube"), V2Tube, nullptr, FVector::ZeroVector, FVector(1), FRotator::ZeroRotator, false);
   if (UStaticMeshComponent* TubeC = St.Diffuser.Get()) St.DiffuserMat = TubeC->CreateDynamicMaterialInstance(1);
  }
  else
  {
   Part(W, Interior, TEXT("tubeHousing"), Cube, Enamel, FVector(3.30, 2.525, 5.84), FVector(1.24, .05, .30));
   St.Diffuser = Part(W, Interior, TEXT("tubeDiffuser"), Cube, DiffuserMat ? (UMaterialInterface*)DiffuserMat : Plate, FVector(3.30, 2.497, 5.84), FVector(1.18, .008, .26), FRotator::ZeroRotator, false);
   St.DiffuserMat = DiffuserMat;
  }
  {
   URectLightComponent* L = NewObject<URectLightComponent>(W, TEXT("S47SaroToiletTube")); L->SetMobility(EComponentMobility::Movable); L->SetupAttachment(InteriorComp);
   L->SetWorldLocation(S47Three::ToUE(FVector(3.30, bV2 ? 2.468 : 2.49, 5.84))); L->SetWorldRotation(FRotator(-90, 0, 0));   // (V2: under its lens)
   L->SetSourceWidth(118); L->SetSourceHeight(26); L->SetIntensityUnits(ELightUnits::Lumens); L->SetIntensity(0); L->SetLightColor(FLinearColor(.93f, .97f, 1.f));
   L->SetAttenuationRadius(330); L->SetCastShadows(true); L->RegisterComponent(); W->AddInstanceComponent(L); St.Tube = L;
  }
  if (bV2)
  {
   // SARO-TOILET-V2 round 2: the dust haze, hidden until s47.look.ToiletV2Haze asks for it (StepHaze). A unit volume is 500 cm across its
   // radius: .23 gives 1.15 m round the room's middle under the tube, the floor to near the ceiling, corners thin, the corridor untouched.
   ULocalFogVolumeComponent* F = NewObject<ULocalFogVolumeComponent>(W, TEXT("S47SaroToiletHaze"));
   F->SetupAttachment(InteriorComp); F->RegisterComponent(); W->AddInstanceComponent(F);
   F->SetWorldLocation(S47Three::ToUE(FVector(3.31, 1.30, 5.84))); F->SetWorldScale3D(FVector(.23));
   F->SetRadialFogExtinction(0.f);
   // FOG-MORE5 (s47.fog.PocketMask): a height mode of 0 made the engine's product of coverages 0 and the volume drew nothing; the height mode is now an even mask.
   { float He, Fo; S47Atmos::PocketHeightMask(0.f, 1000.f, He, Fo, TEXT("toilet dust haze")); F->SetHeightFogExtinction(He); F->SetHeightFogFalloff(Fo); }
   F->SetFogAlbedo(FLinearColor(.85f, .82f, .74f)); F->SetFogPhaseG(.55f);
   F->SetFogEmissive(FLinearColor::Black); F->SetVisibility(false); St.Haze = F;
  }
  // ---- the switch by the door, on the west wall's tiles ----
  const FVector SwitchAt(WallX1 + .027, 1.30, 5.02);
  Part(W, Interior, TEXT("switchPlate"), Cube, Plate, SwitchAt, FVector(.012, .115, .07));
  St.SwitchLever = Part(W, Interior, TEXT("switchLever"), Cube, Dark, SwitchAt + FVector(.01, .012, 0), FVector(.014, .024, .012));
  int32 SwitchNode = -1; Blocker(W, Interior, TEXT("switchPick"), SwitchAt + FVector(.04, 0, 0), FVector(.08, .2, .16), true, &SwitchNode);
  // ---- the extract fan, high in the east wall: a grille, and the blades going round behind it ----
  const FVector FanAt(RoomX1, 2.20, 6.40);
  UStaticMeshComponent* Frame = Part(W, Interior, TEXT("fanFrame"), Cube, Grille, FanAt + FVector(-.004, 0, 0), FVector(.008, .30, .30));
  if (Frame) Frame->SetMaterial(0, Dark); // the hole behind the slats is dark; the slats are the grille's colour
  for (int32 K = 0; K < 7; ++K) Part(W, Interior, TEXT("fanSlat"), Cube, Grille, FanAt + FVector(-.016, -.12 + K * .04, 0), FVector(.006, .012, .27), FRotator(0, 0, 0), false);
  for (int32 K = 0; K < 4; ++K) St.Blades.Add(Part(W, Interior, TEXT("fanBlade"), Cube, Blade, FanAt + FVector(-.010, 0, 0), FVector(.004, .11, .035)));
  Look(Frame, TEXT("The extract fan. It runs all night while there is power, and it covers the small sounds."));
  // ---- the threshold: an aluminium saddle in the doorway; the corridor's light lies in the gap under the leaf ----
  // the casing on the room side (the corridor side has the authored steel surround, corridor_dressing.py Restroom_steel_*)
  {
   const double CX = WallX1 + .02 + CasingD * .5;
   for (const double CZ : { DoorZ0 - CasingW * .5, DoorZ1 + CasingW * .5 })
    Part(W, Interior, TEXT("casingLeg"), Cube, Enamel, FVector(CX, (DoorTop + CasingW) * .5, CZ), FVector(CasingD, DoorTop + CasingW, CasingW));
   Part(W, Interior, TEXT("casingHead"), Cube, Enamel, FVector(CX, DoorTop + CasingW * .5, (DoorZ0 + DoorZ1) * .5), FVector(CasingD, CasingW, DoorZ1 - DoorZ0 + 2 * CasingW));
  }
  Part(W, Group, TEXT("saddle"), Cube, Saddle, FVector((WallX0 + WallX1) * .5, .006, (DoorZ0 + DoorZ1) * .5), FVector(WallX1 - WallX0, .012, DoorZ1 - DoorZ0 - .02));
  // DOORFIT2-20261125: the liners, the stop on the corridor side and the butt hinges (see FitLinerSide); no collision (the use box and
  // the walking rectangles are as they were), drawn with the doorway's group, hidden in game while s47.look.DoorFit is 0
  {
   auto Fit = [&](const TCHAR* Name, UStaticMesh* Mesh, UMaterialInterface* Mat, const FVector& Min, const FVector& Max)
   {
    if (UStaticMeshComponent* C = Part(W, Group, Name, Mesh, Mat, (Min + Max) * .5, (Max - Min).GetAbs())) { C->SetHiddenInGame(true); St.FitParts.Add(C); }
   };
   const double LinerX1 = WallX1 + .02, HeadY = DoorTop - FitLinerHead, ZH = DoorZ1 - FitLinerSide, ZL = DoorZ0 + FitLinerSide;
   Fit(TEXT("fitLinerHinge"), Cube, Enamel, FVector(WallX0, 0, ZH), FVector(LinerX1, DoorTop, DoorZ1));
   Fit(TEXT("fitLinerLatch"), Cube, Enamel, FVector(WallX0, 0, DoorZ0), FVector(LinerX1, DoorTop, ZL));
   Fit(TEXT("fitLinerHead"), Cube, Enamel, FVector(WallX0, HeadY, ZL), FVector(LinerX1, DoorTop, ZH));
   Fit(TEXT("fitStopHinge"), Cube, Enamel, FVector(FitStopX0, SaddleTop, ZH - FitStopLip), FVector(FitStopX1, HeadY, ZH));
   Fit(TEXT("fitStopLatch"), Cube, Enamel, FVector(FitStopX0, SaddleTop, ZL), FVector(FitStopX1, HeadY, ZL + FitStopLip));
   Fit(TEXT("fitStopHead"), Cube, Enamel, FVector(FitStopX0, HeadY - FitStopLip, ZL), FVector(FitStopX1, HeadY, ZH));
   for (const double Y : FitHingeY)
   {
    // the knuckle on the axis (a cylinder looks the same at any angle of the leaf), its two tips, the jamb leaf on the liner's face
    Fit(TEXT("fitHingeKnuckle"), Cyl, Chrome, FVector(HingeX - FitKnuckleR, Y - FitHingeH * .5, HingeZ - FitKnuckleR), FVector(HingeX + FitKnuckleR, Y + FitHingeH * .5, HingeZ + FitKnuckleR));
    for (const double S : { -1., 1. })
     Fit(TEXT("fitHingeTip"), Cyl, Chrome, FVector(HingeX - FitKnuckleR * .8, Y + S * FitHingeH * .5, HingeZ - FitKnuckleR * .8), FVector(HingeX + FitKnuckleR * .8, Y + S * (FitHingeH * .5 + .005), HingeZ + FitKnuckleR * .8));
    Fit(TEXT("fitHingeJambLeaf"), Cube, Chrome, FVector(HingeX - FitHingeLeafW, Y - FitHingeH * .5, ZH - FitGap * .5), FVector(HingeX, Y + FitHingeH * .5, ZH));
    if (UStaticMeshComponent* C = Part(W, Group, TEXT("fitHingeDoorLeaf"), Cube, Chrome, FVector(HingeX - FitHingeLeafW * .5, Y, HingeZ + FitGap * .25), FVector(FitHingeLeafW, FitHingeH, FitGap * .5)))
    { C->SetHiddenInGame(true); St.FitLeafPlates.Add(C); }
   }
  }
  UTexture2D* SlitTex = MakeSlitMap(64, .14, 2.2);
  UTexture2D* SpillTex = MakeSlitMap(64, .12, 2.6);
  const double Step = (DoorZ1 - DoorZ0 - .04) / StripN;
  UMaterialInstanceDynamic* LineMat = Glow(W, 0xeef3ff, SlitTex);
  UStaticMesh* InMesh = StripSliceMesh(W, LineMat ? static_cast<UMaterialInterface*>(LineMat) : Porcelain, 2.078, 2.298, Step);
  UStaticMesh* SpillMesh = StripSliceMesh(W, LineMat ? static_cast<UMaterialInterface*>(LineMat) : Porcelain, 2.24, 2.52, Step);
  UStaticMesh* OutMesh = StripSliceMesh(W, LineMat ? static_cast<UMaterialInterface*>(LineMat) : Porcelain, 2.025, 1.84, DoorZ1 - DoorZ0 - .04);
  for (int32 K = 0; K < StripN; ++K)
  {
   const double Z = DoorZ0 + .02 + (K + .5) * Step;
   UMaterialInstanceDynamic* A = Glow(W, 0xfff1d8, SlitTex); UMaterialInstanceDynamic* B = Glow(W, 0xfff1d8, SpillTex);
   St.StripIn.Add(Part(W, Group, TEXT("stripIn"), InMesh ? InMesh : Plane, A, InMesh ? FVector(0, .0135, Z) : FVector(2.19, .0135, Z), InMesh ? FVector(1) : FVector(.22, 1, Step), FRotator::ZeroRotator, false));
   St.StripSpill.Add(Part(W, Interior, TEXT("stripSpill"), SpillMesh ? SpillMesh : Plane, B, SpillMesh ? FVector(0, .0062, Z) : FVector(2.38, .0062, Z), SpillMesh ? FVector(1) : FVector(.26, 1, Step), FRotator::ZeroRotator, false));
   St.StripInMat.Add(A); St.StripSpillMat.Add(B);
  }
  St.OutLine = Part(W, Group, TEXT("outLine"), OutMesh ? OutMesh : Plane, LineMat, OutMesh ? FVector(0, .0072, (DoorZ0 + DoorZ1) * .5) : FVector(1.93, .0072, (DoorZ0 + DoorZ1) * .5), OutMesh ? FVector(1) : FVector(.13, 1, DoorZ1 - DoorZ0 - .04), FRotator::ZeroRotator, false);
  St.OutLineMat = LineMat;
  for (auto& C : St.StripIn) if (C.IsValid()) C->SetTranslucentSortPriority(2);

  // ---- the leaf: the project's SM_Office_Door (walnut, brass lever and plaque), as S47SaroDoorDetail uses it; boxes without it ----
  UStaticMesh* Door = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Signal47/Art/Office/SM_Office_Door.SM_Office_Door"), nullptr, LOAD_NoWarn | LOAD_Quiet);
  St.bLeafMesh = Door != nullptr;
  UStaticMeshComponent* LeafC = Part(W, Group, TEXT("leaf"), Door ? Door : Cube, Door ? nullptr : (UMaterialInterface*)Flat(W, 0x6b5a45, .7f), LeafMiddle(0), FVector(1));
  if (!LeafC) return false;
  St.Leaf = LeafC;
  // what is picked and what blocks sight is a box that follows the leaf (the authored mesh's own collision is not relied on)
  int32 DoorNode = -1;
  St.LeafPick = Blocker(W, Group, TEXT("leafPick"), LeafMiddle(0), FVector(LeafWidth, LeafHeight, LeafDepth + .01), true, &DoorNode, true);
  if (!Door) Part(W, Group, TEXT("leafLever"), Cube, Chrome, LeafPoint(0, .86, 1.02, .03), FVector(.03, .02, .12)); // (the box door's lever)
  St.Knob = Part(W, Group, TEXT("bolt"), Cube, Chrome, LeafPoint(0, .86, .93, -LeafDepth - .03), FVector(.02, .05, .014));
  int32 BoltNode = -1; St.KnobPick = Blocker(W, Group, TEXT("boltPick"), LeafPoint(0, .86, .93, -LeafDepth - .04), FVector(.08, .14, .14), true, &BoltNode);
  if (UTextRenderComponent* Text = NewObject<UTextRenderComponent>(W, TEXT("S47SaroToiletPlaque")))
  {
   Text->SetupAttachment(GroupComp); Text->SetMobility(EComponentMobility::Movable);
   Text->SetText(FText::FromString(TEXT("RESTROOM"))); Text->SetWorldSize(3.2f); Text->SetHorizontalAlignment(EHTA_Center); Text->SetVerticalAlignment(EVRTA_TextCenter);
   Text->SetTextRenderColor(FColor(36, 30, 20)); Text->SetCollisionEnabled(ECollisionEnabled::NoCollision); W->AddInstanceComponent(Text); Text->RegisterComponent();
   W->AdoptNode(Text, Group, TEXT("saroToilet:plaque"));
   St.PlaqueText = Text;
  }

  // ---- walking: the room, its doorway while the leaf is open, the walls from the yard, the toilet, the basin, the open leaf ----
  TArray<FS47Rect>& Zones = W->ZonesMutable(TEXT("saro"));
  Zones.RemoveAll([](const FS47Rect& R) { return R.Id.StartsWith(TEXT("saroToilet:")); });
  TArray<FS47Rect>& Cols = W->CollidersMutable(TEXT("saro"));
  Cols.RemoveAll([](const FS47Rect& R) { return R.Id.StartsWith(TEXT("saroToilet:")); });
  // the corridor's mop bucket by the restroom door (dressing.ts d.col(1.56, 2.0, 4.8, 5.21)) came without a name
  for (FS47Rect& R : Cols)
   if (R.Id.IsEmpty() && FMath::IsNearlyEqual(R.MinX, 1.56, 1e-3) && FMath::IsNearlyEqual(R.MaxX, 2.0, 1e-3) && FMath::IsNearlyEqual(R.MinZ, 4.8, 1e-3) && FMath::IsNearlyEqual(R.MaxZ, 5.21, 1e-3))
    R.Id = TEXT("corridor:mopBucket");
  AddWalk(Zones, Cols, TZ, SX, bV2);
  // the site's wear across the doorway (see Cut): found by its geometry, hidden only while the player is at this end of the annex
  for (int32 I = 0; I < W->PartCount(); ++I)
   if (const FS47WebNode* N = W->Node(I); N && N->Geo == 455)
    if (auto* C = Cast<UStaticMeshComponent>(N->Comp.Get())) { St.Grime = C; St.GrimeNode = I; break; }

  if (Authored && (Authored != 6 || Bound != (bV2 ? 6 : 0)))
   UE_LOG(LogS47SaroToilet, Error, TEXT("S47: restroom binding mismatch %d/%d v2=%d"), Bound, Authored, int32(bV2));
  UE_LOG(LogS47SaroToilet, Display, TEXT("S47: restroom ownership level=%d fixedRuntime=%d v2=%d looks=%d"), Bound, bV2 ? 6-Bound : 0, int32(bV2), Looks.Num());
  AddInteractions(M, St, DoorNode, BoltNode, SwitchNode, Looks);
  UE_LOG(LogS47SaroToilet, Display, TEXT("S47: saro toilet built: room x %.2f..%.2f z %.2f..%.2f, leaf %s, fixtures %s; cut:%s"), RoomX0, RoomX1, RoomZ0, RoomZ1,
   Door ? TEXT("SM_Office_Door") : TEXT("stand-in box"), bV2 ? TEXT("V2") : TEXT("primitives"), *St.CutReport);
  return true;
 }

 // ---------------------------------------------------------------- the door, the bolt, the switch ----------------------------------------------------------------
 bool InSweep(const US47Main* M)
 {
  if (!M || !M->Player) return false;
  const double X = M->Player->Pos.X - HingeX, Z = HingeZ - M->Player->Pos.Z, R = M->Player->Radius + .08;
  return X > -R && Z > -R && X * X + Z * Z < FMath::Square(LeafWidth + R);
 }
 void SetDoor(US47Main* M, FState& St, bool bOpen, bool bQuiet = false)
 {
  if (bOpen == (St.DoorTarget > .5)) return;
  const FVector At(WallX0 + .05, 1.0, 5.70);
  if (bOpen && St.bBolted) { St.bBolted = false; Sfx(M, TEXT("click"), At, .35f, .7f); }
  St.DoorTarget = bOpen ? 1. : 0.;
  if (bQuiet) return;
  if (M && M->Audio)
  {
   if (bOpen) { Sfx(M, M->Audio->Or(TEXT("door_latch"), TEXT("switch")), At, .45f); Sfx(M, FMath::FRand() < .5f ? TEXT("doorCreak0") : TEXT("doorCreak1"), At, .12f, 1.f, .1f); }
   else Sfx(M, TEXT("doorClose"), At, .5f, 1.f, .7f);
  }
 }
 void SetBolt(US47Main* M, FState& St, bool bOn)
 {
  if (St.bBolted == bOn || !Shut(St) || St.DoorTarget > .5) return;
  St.bBolted = bOn;
  const FVector At(WallX0 + .1, .93, 5.29);
  Sfx(M, TEXT("click"), At, .4f, bOn ? .62f : .75f);
  Sfx(M, TEXT("metalTap"), At, .12f, 1.6f, .03f);
  UE_LOG(LogS47SaroToilet, Display, TEXT("S47: saro toilet: %s"), bOn ? TEXT("bolted") : TEXT("unbolted"));
 }
 void SetLight(US47Main* M, FState& St, bool bOn)
 {
  if (St.bLight == bOn) return;
  St.bLight = bOn; St.TubeStart = bOn ? St.T : -1;
  if (M && M->Audio) Sfx(M, M->Audio->Or(TEXT("small_switch"), TEXT("switch")), FVector(WallX1 + .03, 1.30, 5.02), .45f);
  UE_LOG(LogS47SaroToilet, Display, TEXT("S47: saro toilet: light %s"), bOn ? TEXT("on") : TEXT("off"));
 }
 bool VisitAtDoor(const FState& St) { return St.Stage == EVisit::AtDoor || St.Stage == EVisit::Try || St.Stage == EVisit::Wait || St.Stage == EVisit::Peek; }

 void AddInteractions(US47Main* M, FState& St, int32 DoorNode, int32 BoltNode, int32 SwitchNode, const TArray<TPair<int32, FString>>& Looks)
 {
  AS47Web* W = M->Web.Get();
  const TWeakPtr<uint8> Guard = St.Life;
  FState* S = &St;
  auto Live = [M, Guard]() { return Guard.IsValid() && M && M->IsFreeform() && M->Mode == US47Main::EMode::Play && AtSaro(M); };
  if (DoorNode >= 0)
  {
   FS47Interactable It; It.Id = TEXT("saroToilet:door"); It.Object = W->ObjAt(DoorNode); It.Range = 2.0;
   It.Label = [M, S, Live]() -> FString
   {
    if (!Live() || FMath::Abs(S->DoorK - S->DoorTarget) > .02 || S->Stage == EVisit::Peek) return FString();
    const bool bIn = PlayerInside(M);
    if (S->DoorTarget > .5) return TEXT("Close the door");
    // TOM-LOCKS-20261117 (S47SaroLocks): the handle never bolts or unbolts; the thumb-turn over it does, always from in here
    if (S->bBolted) return bIn ? TEXT("Bolted. Turn the thumb-turn above the handle") : FString();
    return TEXT("Open the door");
   };
   It.Use = [M, S, Live]
   {
    if (!Live() || FMath::Abs(S->DoorK - S->DoorTarget) > .02) return;
    const bool bIn = PlayerInside(M);
    // TOM-LOCKS-20261117: bolted, the handle only moves the latch against the bolt (inside; outside it is not offered)
    if (S->DoorTarget < .5 && S->bBolted) { if (bIn) Sfx(M, M->Audio ? M->Audio->Or(TEXT("door_latch"), TEXT("switch")) : FString(TEXT("switch")), FVector(WallX0 + .05, 1.0, 5.70), .35f, .9f); return; }
    // the leaf swings into the room: not through the player
    if (InSweep(M)) { if (M->UI) M->UI->Toast(TEXT("Step back from the door."), 2.f); return; }
    SetDoor(M, *S, S->DoorTarget < .5);
   };
   It.Examine = [S]() -> FString { return S->bBolted ? FString(TEXT("RESTROOM. Bolted from this side.")) : FString(TEXT("RESTROOM. One room, a bolt on the inside. The fan runs all night.")); };
   M->Inter->Add(It);
  }
  if (BoltNode >= 0)
  {
   FS47Interactable It; It.Id = TEXT("saroToilet:bolt"); It.Object = W->ObjAt(BoltNode); It.Range = 1.6;
   It.Label = [M, S, Live]() -> FString
   {
    if (!Live() || !PlayerInside(M) || !Shut(*S) || S->DoorTarget > .5 || S->Stage == EVisit::Peek) return FString();
    return S->bBolted ? TEXT("Unbolt the door") : TEXT("Bolt the door");
   };
   It.Use = [M, S, Live] { if (Live() && PlayerInside(M) && Shut(*S) && S->Stage != EVisit::Peek) SetBolt(M, *S, !S->bBolted); };
   It.Examine = [S]() -> FString { return S->bBolted ? FString(TEXT("The thumb-turn lies across: bolted.")) : FString(TEXT("A thumb-turn bolt. Upright: open.")); };
   M->Inter->Add(It);
  }
  if (SwitchNode >= 0)
  {
   FS47Interactable It; It.Id = TEXT("saroToilet:switch"); It.Object = W->ObjAt(SwitchNode); It.Range = 1.8;
   It.Label = [M, S, Live]() -> FString
   {
    if (!Live() || !M->Player || !(InRoom(M->Player->Pos.X, M->Player->Pos.Z) || InDoorway(M->Player->Pos.X, M->Player->Pos.Z))) return FString();
    return S->bLight ? TEXT("Switch the light off") : TEXT("Switch the light on");
   };
   It.Use = [M, S, Live] { if (Live()) SetLight(M, *S, !S->bLight); };
   It.Examine = [M]() -> FString { return Powered(M) ? FString(TEXT("The light switch. The tube takes a moment to catch.")) : FString(TEXT("The light switch. Nothing comes on without the power.")); };
   M->Inter->Add(It);
  }
  for (const TPair<int32, FString>& L : Looks)
  {
   FS47Interactable It; It.Id = FString::Printf(TEXT("saroToilet:look%d"), L.Key); It.Object = W->ObjAt(L.Key); It.bLook = true; It.ExamineRange = 3;
   It.Label = [] { return FString(); };
   const FString Say = L.Value;
   It.Examine = [Guard, Say]() -> FString { return Guard.IsValid() ? Say : FString(); };
   M->Inter->Add(It);
  }
 }

 // ---------------------------------------------------------------- each frame: the door, the light, the fan, the strip ----------------------------------------------------------------
 void StopFan(FState& St)
 {
  if (US47Audio* A = St.FanAudio.Get(); A && !IsEngineExitRequested())
  {
   if (St.FanGain.IsValid() && A->Ctx.IsValid()) St.FanGain->Gain.SetTargetAtTime(0, A->Ctx->CurrentTime(), .05);
   if (St.FanNoise.IsValid()) St.FanNoise->Stop(A->Ctx.IsValid() ? A->Ctx->CurrentTime() + .3 : 0);
   if (St.FanMotor.IsValid()) St.FanMotor->Stop(A->Ctx.IsValid() ? A->Ctx->CurrentTime() + .3 : 0);
   if (St.bTubeHum) A->StopSoundMix(TEXT("equipment:saro_toilet_tube"), .08f);
  }
  St.FanNoise.Reset(); St.FanMotor.Reset(); St.FanGain.Reset(); St.FanAudio.Reset(); St.bTubeHum = false;
 }
 void StepSound(US47Main* M, FState& St, double Near)
 {
  US47Audio* A = M ? M->Audio.Get() : nullptr;
  const bool bWant = A && A->Ctx.IsValid() && M->Mode == US47Main::EMode::Play && AtSaro(M) && Powered(M) && Near < 18 && !M->bPausedByMenu;
  if (!bWant) { if (St.FanNoise.IsValid() || St.bTubeHum) StopFan(St); return; }
  const FVector FanAt(RoomX1 - .05, 2.2, 6.40);
  if (!St.FanNoise.IsValid())
  {
   // the fan: an air rush (brown noise through a band) and the motor's low hum, at the grille
   St.FanAudio = A;
   auto N = A->NoiseSrc(true, true); auto Bp = A->Ctx->CreateBiquadFilter(); Bp->SetType(TEXT("bandpass")); Bp->Frequency.SetValue(380); Bp->Q.SetValue(.7);
   auto G = A->Ctx->CreateGain(); G->Gain.SetValue(0.);
   auto Mo = A->Ctx->CreateOscillator(); Mo->Frequency.SetValue(97); auto Mg = A->Ctx->CreateGain(); Mg->Gain.SetValue(.05);
   N->Connect(Bp); Bp->Connect(G); Mo->Connect(Mg); Mg->Connect(G); G->Connect(A->Spatial(FanAt, .7f));
   N->Start(); Mo->Start(); G->Gain.SetTargetAtTime(.32, A->Ctx->CurrentTime(), .6);
   St.FanNoise = N; St.FanMotor = Mo; St.FanGain = G;
  }
  // through the shut door from the corridor it is a far, dull thing; inside it fills the little room
  if (St.FanGain.IsValid()) St.FanGain->Gain.SetTargetAtTime(PlayerInside(M) || !Shut(St) ? .32 : .12, A->Ctx->CurrentTime(), .25);
  const bool bTube = TubeOn(M, St);
  if (bTube && !St.bTubeHum)
  {
   TArray<FString> Errors;
   St.bTubeHum = A->PlaySoundMix(TEXT("equipment:saro_toilet_tube"), TEXT("fluorescent_hum"), ES47SoundUse::Equipment, Errors, A->Spatial(FVector(3.3, 2.45, 5.84), .6f));
  }
  if (!bTube && St.bTubeHum) { A->StopSoundMix(TEXT("equipment:saro_toilet_tube"), .05f); St.bTubeHum = false; }
  if (St.bTubeHum) A->SoundMixFrame(TEXT("equipment:saro_toilet_tube"), 0, 0, PlayerInside(M) ? .3 : .08, A->Ctx->CurrentTime());
 }

 // ---- SARO-TOILET-V2 round 2: the dust haze and the local fog's start distance while it shows ----
 struct FHazeStart { bool bHeld = false; float Was = 1000.f, Set = 0.f; };
 FHazeStart& HazeStart() { static FHazeStart H; return H; }
 bool& HazeWanted() { static bool b = false; return b; }
 // Once a frame (UpdateImpl's scope exit): held while StepHaze asked for it this frame, given back (only if still ours) when not.
 void HoldHazeStart(bool bWant)
 {
  const float Asked = CVarToiletV2HazeStart.GetValueOnGameThread();
  const bool bHold = bWant && Asked > 0.f && !FS47OutsideLight::AnyShown();
  if (S47Atmos::StartOwnerOn())
  {
   if (bHold) S47Atmos::ClaimStart(TEXT("SARO toilet"), FMath::Max(10.f, Asked));
   else S47Atmos::ReleaseStart(TEXT("SARO toilet"));
   return;
  }
  FHazeStart& H = HazeStart();
  if (!bWant && !H.bHeld) return;
  static IConsoleVariable* const Sd = IConsoleManager::Get().FindConsoleVariable(TEXT("r.LocalFogVolume.GlobalStartDistance"));
  if (!Sd) return;
  if (bHold)
  {
   if (!H.bHeld) { H.bHeld = true; H.Was = Sd->GetFloat(); }
   H.Set = FMath::Max(10.f, Asked);
   if (!FMath::IsNearlyEqual(Sd->GetFloat(), H.Set)) Sd->Set(H.Set, ECVF_SetByGameOverride);
  }
  else if (H.bHeld)
  {
   H.bHeld = false;
   if (FMath::IsNearlyEqual(Sd->GetFloat(), H.Set)) Sd->Set(H.Was, ECVF_SetByGameOverride);
  }
 }
 void StepHaze(US47Main* M, FState& St, double TubeK, bool bShown, double Dt)
 {
  ULocalFogVolumeComponent* F = St.Haze.Get();
  if (!F) return;
  const int32 Mode = CVarToiletV2Haze.GetValueOnGameThread();
  const bool bNear = AtSaro(M) && M->Player && (InRoom(M->Player->Pos.X, M->Player->Pos.Z) || InDoorway(M->Player->Pos.X, M->Player->Pos.Z));
  const bool bWant = St.bV2 && Mode > 0 && bShown && bNear && TubeK > .001 && !FS47OutsideLight::AnyShown();
  // mode 1 follows the tube's level smoothed (a stutter dims it, softly); mode 2 is the dust itself, the tube's scattering does the rest
  St.HazeK = !bWant ? 0. : Mode == 2 ? 1. : FMath::FInterpTo(St.HazeK, FMath::Clamp(TubeK, 0., 1.), Dt, 6.);
  const bool bShow = bWant && St.HazeK > .01;
  const float Rad = bShow ? FMath::Max(0.f, CVarToiletV2HazeDensity.GetValueOnGameThread()) * (Mode == 2 ? 1.f : float(St.HazeK)) : 0.f;
  const float RadG = Rad * S47Atmos::PocketMaskGain(); // (FOG-TUNE review: tuned while the engine drew none of it; 1 with s47.fog.PocketMask 0)
  if (!FMath::IsNearlyEqual(F->RadialFogExtinction, RadG, .0005f)) F->SetRadialFogExtinction(RadG);
  const FLinearColor AirGlow = bShow && Mode == 1 ? FLinearColor(.93f, .97f, 1.f) * (FMath::Max(0.f, CVarToiletV2HazeGlow.GetValueOnGameThread()) * float(St.HazeK)) : FLinearColor::Black;
  if (!F->FogEmissive.Equals(AirGlow, .0005f)) F->SetFogEmissive(AirGlow);
  if (F->IsVisible() != bShow) F->SetVisibility(bShow);
  if (bShow) HazeWanted() = true;
 }

 void Pose(US47Main* M, FState& St, double Dt)
 {
  AS47Web* W = M->Web.Get();
  // the leaf toward where it is going, a door's pace; the rattle dies away
  const double Speed = St.Stage == EVisit::Peek ? PeekK / PeekOpenSeconds : 1.1;
  St.DoorK = FMath::FInterpConstantTo(St.DoorK, St.DoorTarget, Dt, Speed);
  St.Shake = FMath::Max(0., St.Shake - Dt * 2.4);
  // DOORFIT2-20261125: the fitted frame shown or hidden as the switch stands; the leaf and all it carries lifted 8 mm while it does
  St.bFit = DoorFitOn();
  if (St.FitShown != int32(St.bFit))
  {
   St.FitShown = int32(St.bFit);
   for (const auto& P : St.FitParts) if (UStaticMeshComponent* C = P.Get()) C->SetHiddenInGame(!St.bFit);
   for (const auto& P : St.FitLeafPlates) if (UStaticMeshComponent* C = P.Get()) C->SetHiddenInGame(!St.bFit);
  }
  const FVector Lift(0, St.bFit ? FitLift : 0., 0);
  const double A = LeafAngle(St);
  if (UStaticMeshComponent* L = St.Leaf.Get())
  {
   const FVector Scale = St.bLeafMesh ? FVector(LeafWidth, LeafHeight / 2.07, LeafDepth / .055) : FVector(LeafWidth, LeafHeight, LeafDepth);
   L->SetWorldTransform(ThreeXf(LeafMiddle(A) + Lift, HALF_PI - A, Scale));
  }
  // the hinges' door leaves on the hinge edge, in the gap (along -0.75 mm, from the room face 18 mm toward the corridor)
  for (int32 I = 0; I < St.FitLeafPlates.Num() && I < int32(UE_ARRAY_COUNT(FitHingeY)); ++I)
   if (UStaticMeshComponent* C = St.FitLeafPlates[I].Get(); C && St.bFit)
    C->SetWorldTransform(ThreeXf(LeafPoint(A, -FitGap * .25, FitHingeY[I], FitHingeLeafW * .5 - LeafDepth * .5), HALF_PI - A, FVector(FitGap * .5, FitHingeH, FitHingeLeafW)));
  const FVector In = -LeafOut(A);
  const FQuat Face = FRotationMatrix::MakeFromXZ(S47Three::DirToUE(In), FVector::UpVector).ToQuat();
  if (UStaticMeshComponent* K = St.Knob.Get())
  {
   // the thumb-turn: upright open, across bolted
   const FQuat Turn(S47Three::DirToUE(In).GetSafeNormal(), St.bBolted ? HALF_PI : 0.);
   K->SetWorldLocationAndRotation(S47Three::ToUE(LeafPoint(A, .86, .93, -LeafDepth - .03) + Lift), Turn * Face);
  }
  if (UStaticMeshComponent* Lp = St.LeafPick.Get()) Lp->SetWorldTransform(ThreeXf(LeafMiddle(A) + Lift, HALF_PI - A, FVector(LeafWidth, LeafHeight, LeafDepth + .01)));
  if (UStaticMeshComponent* K = St.KnobPick.Get()) K->SetWorldLocationAndRotation(S47Three::ToUE(LeafPoint(A, .86, .93, -LeafDepth - .04) + Lift), Face);
  if (UTextRenderComponent* T = St.PlaqueText.Get())
  {
   // on the leaf's brass plaque, corridor side (SM_Office_Door: .615 over its middle)
   const FVector Out = LeafOut(A);
   T->SetWorldLocationAndRotation(S47Three::ToUE(LeafPoint(A, LeafWidth * .5, .012 + LeafHeight * .5 + .615, St.bLeafMesh ? .0145 : .003) + Lift),FRotationMatrix::MakeFromXZ(S47Three::DirToUE(Out), FVector::UpVector).Rotator());
  }
  // walking: the doorway open, the open leaf in the way
  for (FS47Rect& R : W->ZonesMutable(TEXT("saro"))) if (R.Id == TEXT("saroToilet:threshold")) R.bEnabled = St.DoorK > .9;
  for (FS47Rect& R : W->CollidersMutable(TEXT("saro"))) if (R.Id == TEXT("saroToilet:leaf")) R.bEnabled = St.DoorK > .9;
  // the switch's lever, the tube (a flicker as it catches), the fan's blades
  if (UStaticMeshComponent* Lv = St.SwitchLever.Get()) Lv->SetWorldLocation(S47Three::ToUE(FVector(WallX1 + .037, 1.30 + (St.bLight ? .012 : -.012), 5.02)));
  const bool bOn = TubeOn(M, St);
  double TubeK = bOn ? 1. : 0.;
  if (bOn && St.TubeStart >= 0)
  {
   const double Age = St.T - St.TubeStart;
   if (Age < .7) TubeK = FMath::Frac(FMath::Sin(FMath::FloorToDouble(Age * 16.) * 12.9898) * 43758.5453) > .5 ? .85 : .05;
   else St.TubeStart = -1;
  }
  // SARO-TOILET-V2: a tired ballast: every 12-40 s the tube stutters for a quarter to most of a second
  if (bOn && St.bV2 && St.TubeStart < 0)
  {
   if (St.StutterNext <= 0) St.StutterNext = St.T + FMath::FRandRange(9., 26.);
   if (St.T >= St.StutterNext) { St.StutterUntil = St.T + FMath::FRandRange(.25, .9); St.StutterNext = St.T + FMath::FRandRange(12., 40.); }
   if (St.T < St.StutterUntil) TubeK = FMath::Frac(FMath::Sin(FMath::FloorToDouble(St.T * 22.) * 78.233) * 43758.5453) > .35 ? .9 : .12;
  }
  const bool bShown = W->Obj(TEXT("annex.interior")).Shown();
  if (URectLightComponent* L = St.Tube.Get())
  {
   L->SetIntensity(float(24. * TubeK)); L->SetVisibility(bShown && TubeK > .001);
   // SARO-INSIDE-20261201: the station's one 1986 tube colour (s47.look.SaroInside; its own cool white when off), written on a change
   const FLinearColor Tube = FS47SaroInside::TubeColor(FLinearColor(.93f, .97f, 1.f));
   if (!L->GetLightColor().Equals(Tube, .01f)) L->SetLightColor(Tube);
  }
  StepHaze(M, St, TubeK, bShown, Dt);
  if (UMaterialInstanceDynamic* D = St.DiffuserMat.Get())
  {
   D->SetVectorParameterValue(TEXT("Emissive"), TubeK > 0 ? FS47SaroInside::TubeColor(FLinearColor(.93f, .97f, 1.f)) : FLinearColor::Black); // (SARO-INSIDE: as its light)
   D->SetScalarParameterValue(TEXT("EmissivePower"), float(2.6 * TubeK));
  }
  if (Powered(M)) St.Spin += Dt * 9.5;
  for (int32 I = 0; I < St.Blades.Num(); ++I) if (UStaticMeshComponent* B = St.Blades[I].Get())
  {
   const double Ang = St.Spin + I * HALF_PI;
   const FVector At = FVector(RoomX1 - .010, 2.20, 6.40) + FVector(0, FMath::Cos(Ang), FMath::Sin(Ang)) * .055;
   B->SetWorldLocationAndRotation(S47Three::ToUE(At), FRotator(0, 0, FMath::RadiansToDegrees(-Ang)));
  }
  // the light under the door: the corridor's, shut, less where feet stand in it
  double Corr = CorridorLit(M) && St.DoorK < .02 ? 1. : 0.;
  // LOOP-R4C: from the fourth night, while it stands at the door, the line is there even with the corridor dark, and its feet in it
  if (St.DoorK < .02 && VisitAtDoor(St) && Session(M) && FS47FreeformSession::NightOf(Session(M)->Clock()) >= FeetFrom) Corr = FMath::Max(Corr, FeetLineK);
  FVector2D Feet[2] = { FVector2D(1e9, 1e9), FVector2D(1e9, 1e9) };
  if (St.Stage != EVisit::None)
  {
   const FVector2D Side(-FMath::Cos(St.Yaw), FMath::Sin(St.Yaw));
   const double Step = St.Body && St.Body->Body.Ready() ? 0. : .05 * FMath::Sin(St.PathS * 6.);
   Feet[0] = St.Pos + Side * .09 + FVector2D(Step, 0); Feet[1] = St.Pos - Side * .09 - FVector2D(Step, 0);
  }
  double Darkest = 0;
  for (int32 K = 0; K < St.StripIn.Num(); ++K)
  {
   const double Z = DoorZ0 + .02 + (K + .5) * (DoorZ1 - DoorZ0 - .04) / StripN;
   const double Edge = FMath::Min(Z - (DoorZ0 + .02), (DoorZ1 - .02) - Z);
   const double EndFade = FMath::SmoothStep(0., .045, Edge);
   const double Shade = FMath::Max(FootShade(Z, Feet[0].X, Feet[0].Y), FootShade(Z, Feet[1].X, Feet[1].Y));
   Darkest = FMath::Max(Darkest, Shade);
   const double K0 = Corr * (1. - .88 * FMath::Clamp(Shade, 0., 1.)) * (.97 + .03 * FMath::Sin(St.T * 7.)) * EndFade;
   if (UMaterialInstanceDynamic* Mi = St.StripInMat.IsValidIndex(K) ? St.StripInMat[K].Get() : nullptr) Mi->SetScalarParameterValue(TEXT("Opacity"), float(.36 * K0));
   if (UMaterialInstanceDynamic* Ms = St.StripSpillMat.IsValidIndex(K) ? St.StripSpillMat[K].Get() : nullptr) Ms->SetScalarParameterValue(TEXT("Opacity"), float(.05 * K0));
  }
  St.ShadeSeen = Corr * Darkest;
  if (UMaterialInstanceDynamic* O = St.OutLineMat.Get()) O->SetScalarParameterValue(TEXT("Opacity"), float(St.DoorK < .02 ? .32 * TubeK : 0.));
 }

 // ---------------------------------------------------------------- the visit ----------------------------------------------------------------
 FString WhyNoVisit(const US47Main* M)
 {
  FS47FreeformSession* F = Session(M);
  if (!F) return TEXT("no Freeform night");
  if (F->Held()) return TEXT("held");
  if (!AtSaro(M)) return TEXT("not at SARO");
  if (M->World->bDriving) return TEXT("driving");
  if (F->DoorLoop && F->DoorLoop->Active()) return TEXT("the door loop");
  if (F->Taken && F->Taken->Busy()) return TEXT("the light");
  return FString();
 }
 double NightHour(double Clock) { return FMath::Fmod(FMath::Max(0., Clock), 86400.) / 3600.; }
 bool NightNow(double Clock) { const double H = NightHour(Clock); return H >= 20.5 || H < 5.; }

 void BeginPath(FState& St, const TArray<FVector2D>& P)
 {
  St.Path = P; St.PathS = 0; St.PathLen = 0;
  for (int32 I = 1; I < P.Num(); ++I) St.PathLen += FVector2D::Distance(P[I - 1], P[I]);
  St.Pos = P.Num() ? P[0] : FVector2D::ZeroVector;
 }
 FVector2D PathAt(const FState& St, double S)
 {
  double Left = FMath::Clamp(S, 0., St.PathLen);
  for (int32 I = 1; I < St.Path.Num(); ++I)
  {
   const double L = FVector2D::Distance(St.Path[I - 1], St.Path[I]);
   if (Left <= L || I == St.Path.Num() - 1) return FMath::Lerp(St.Path[I - 1], St.Path[I], L > 1e-6 ? FMath::Clamp(Left / L, 0., 1.) : 1.);
   Left -= L;
  }
  return St.Path.Num() ? St.Path.Last() : FVector2D::ZeroVector;
 }
 void To(FState& St, EVisit V)
 {
  if (St.Stage != V) UE_LOG(LogS47SaroToilet, Display, TEXT("S47: saro toilet visit: %s"), VisitName(V));
  St.Stage = V; St.StageT = 0;
 }
 void HideBody(FState& St)
 {
  if (St.Body && St.Body->bShown && St.Body->Body.Mesh.IsValid()) { FS47RoswellPose Off; Off.bVisible = false; St.Body->Motion.Apply(St.Body->Body, Off, 0); }
  if (St.Body) { St.Body->bShown = false; St.Body->Foley.Reset(); }
 }
 void EndVisit(US47Main* M, FState& St, const TCHAR* Why)
 {
  if (St.Stage == EVisit::None) return;
  HideBody(St);
  if (St.bOpenedExit && M && M->Web) { M->Web->SetDoorById(TEXT("exit"), false, false); OutsideSfx(M, St, TEXT("doorClose"), FVector(-6.05, 1., 5.70), .4f, .8f); }
  St.bOpenedExit = false;
  if (St.DoorTarget > 0 && St.DoorTarget < .5 && !St.bSaw) St.DoorTarget = 0; // a crack it had opened is pulled to (seen, it ran and left it ajar)
  UE_LOG(LogS47SaroToilet, Display, TEXT("S47: saro toilet visit over (%s)"), Why);
  St.Stage = EVisit::None; St.StageT = 0; St.bForced = false;
 }
 // TOM-LOCKS-20261117: the entrance locked (S47SaroLocks): what would come in by it tries its handle from outside, and goes. Nothing
 // comes down the corridor tonight by that door; the rest of the night is as it was.
 bool EntranceHolds(US47Main* M, FState& St)
 {
  if (S47SaroLocks::VisitorMayOpen(S47SaroLocks::LockedNow(M, TEXT("exitDoor")))) return false;
  const FString Latch = M->Audio ? M->Audio->Or(TEXT("door_latch"), TEXT("switch")) : FString(TEXT("switch"));
  for (int32 I = 0; I < 3; ++I) OutsideSfx(M, St, Latch, FVector(-6.05, 1., 5.70), .4f, FMath::FRandRange(.8f, .95f), .3f + I * .36f);
  OutsideSfx(M, St, TEXT("stepConcrete0"), FVector(-6.6, .3, 5.70), .22f, .55f, 2.4f);
  UE_LOG(LogS47SaroToilet, Display, TEXT("S47: saro toilet visit: the entrance is locked; its handle is tried from outside, nobody comes in"));
  return true;
 }
 void BeginVisit(US47Main* M, FState& St, bool bStops, bool bForced)
 {
  if (EntranceHolds(M, St)) return;
  St.bStops = bStops; St.bForced = bForced; St.bTriedTwice = false; St.bSaw = false; St.RattleN = 0; St.bMovedInWait = false;
  BeginPath(St, { Outside, InsideExit, bStops ? StopAt : TurnAt });
  St.Yaw = HALF_PI;
  St.bOpenedExit = false;
  if (M->Web && !M->Web->DoorStates().FindRef(TEXT("exit")))
  {
   M->Web->SetDoorById(TEXT("exit"), true, false); St.bOpenedExit = true;
   OutsideSfx(M, St, TEXT("doorMetal"), FVector(-6.05, 1., 5.70), .45f, .7f);
  }
  if (!St.bBodyTried)
  {
   St.bBodyTried = true;
   auto B = MakeUnique<FBody>();
   auto* Root = NewObject<USceneComponent>(M->Web.Get(), TEXT("S47SaroToiletBodyRoot"));
   M->Web->AddInstanceComponent(Root); Root->SetMobility(EComponentMobility::Movable); Root->SetupAttachment(M->Web->GetRootComponent()); Root->RegisterComponent();
   B->Root = Root;
   if (B->Body.Build(M->Web.Get(), Root, TEXT("S47SaroToiletBody"), S47KindBody::Roswell)) St.Body = MoveTemp(B);
   else { Root->DestroyComponent(); UE_LOG(LogS47SaroToilet, Display, TEXT("S47: saro toilet visit: no small body in this build; steps, the handle and the shadow only")); }
  }
  To(St, EVisit::Enter);
  UE_LOG(LogS47SaroToilet, Display, TEXT("S47: saro toilet visit begins (%s, %s)"), bStops ? TEXT("stops at the door") : TEXT("goes past"), bForced ? TEXT("forced") : TEXT("the errand's night"));
 }
 void Rattle(US47Main* M, FState& St, float Gain)
 {
  const FVector At(WallX0 - .02, 1.0, 5.30);
  // the latch is in the leaf: inside it is heard as it is, not through anything
  Sfx(M, M->Audio ? M->Audio->Or(TEXT("door_latch"), TEXT("switch")) : FString(TEXT("switch")), At, Gain, FMath::FRandRange(.8f, 1.f));
  Sfx(M, TEXT("thudSoft"), At, Gain * .45f, 1.35f, .06f);
  if (St.bBolted) Sfx(M, TEXT("metalTap"), At, Gain * .3f, 1.5f, .1f);
  St.Shake = 1;
  if (M->Stress && PlayerInside(M)) M->Stress->Startle(.45);
 }
 void StepVisit(US47Main* M, FState& St, double Dt)
 {
  if (St.Stage == EVisit::None) return;
  const FString Why = WhyNoVisit(M);
  if (!Why.IsEmpty() && !St.bForced) { EndVisit(M, St, *Why); return; }
  if (!AtSaro(M)) { EndVisit(M, St, TEXT("not at SARO")); return; }
  St.StageT += Dt;
  const bool bIn = PlayerInside(M), bShutNow = Shut(St);
  const bool bLit = Lit(M, St);
  const FVector2D Me(M->Player->Pos.X, M->Player->Pos.Z);
  // the player out in the corridor (or the door open on them) where it can see: it draws back and goes, fast
  if (St.Stage != EVisit::Flee && St.Stage != EVisit::Leave && (!bIn || !bShutNow) && St.Stage != EVisit::Peek)
  {
   const double D = FVector2D::Distance(Me, St.Pos);
   if (D < 9. && (St.Stage != EVisit::Enter || St.PathS > 1.2))
   {
    FHitResult Hit; FCollisionQueryParams Q(SCENE_QUERY_STAT(S47SaroToiletSight), true); Q.AddIgnoredActor(M->Player);
    const FVector Eye(St.Pos.X, S47Roswell::HeadM, St.Pos.Y), PEye(Me.X, M->Player->FloorY + 1.2, Me.Y);
    const bool bClear = !M->Web->GetWorld()->LineTraceSingleByChannel(Hit, S47Three::ToUE(Eye), S47Three::ToUE(PEye), ECC_Visibility, Q);
    if (bClear) { St.bSaw = true; BeginPath(St, { St.Pos, InsideExit, Outside }); To(St, EVisit::Flee); if (M->Stress) M->Stress->Startle(.6); }
   }
  }
  switch (St.Stage)
  {
  case EVisit::Enter:
   St.PathS = FMath::Min(St.PathLen, St.PathS + Dt * WalkMps * (St.bOpenedExit && St.StageT < 1.1 ? 0. : 1.));
   St.Pos = PathAt(St, St.PathS);
   if (St.PathS >= St.PathLen - 1e-3)
   {
    if (St.bStops) { To(St, EVisit::AtDoor); if (!St.bForced && M->Stress && bIn) M->Stress->Startle(.3); }
    else To(St, EVisit::Pass);
   }
   break;
  case EVisit::AtDoor:
   if (St.StageT >= AtDoorSeconds) { To(St, EVisit::Try); St.RattleN = 0; }
   break;
  case EVisit::Try:
  {
   // the latch pressed down slowly (the warning), then the leaf tried in its frame two or three times
   const double Beats[] = { .15, 1.2, 1.9, 2.6 };
   const int32 Want = St.bBolted ? 4 : 2;
   while (St.RattleN < Want && St.StageT >= Beats[St.RattleN]) { Rattle(M, St, St.RattleN == 0 ? .5f : .65f); ++St.RattleN; }
   if (St.RattleN == 1 && !St.bBolted && St.StageT >= .4 && St.StageT - Dt < .4) Sfx(M, TEXT("doorCreak1"), FVector(WallX0, 1.0, 5.3), .1f, .55f);
   if (St.StageT >= TrySeconds)
   {
    if (AfterTry(St.bBolted) == EAfterTry::Peek) { St.DoorTarget = PeekK; Sfx(M, TEXT("doorCreak0"), FVector(WallX0, 1.0, 5.3), .35f, .55f); To(St, EVisit::Peek); }
    else { St.bMovedInWait = false; To(St, EVisit::Wait); }
   }
   break;
  }
  case EVisit::Wait:
   if (St.StillFor < .3 && bIn) St.bMovedInWait = true;
   // LOOP-R4C: from the fourth night it stands there much longer (WaitSeconds, FeetFrom)
   if (St.StageT >= WaitSeconds(bLit, St.StillFor > 1., Session(M) ? FS47FreeformSession::NightOf(Session(M)->Clock()) : 0)) // (still: a second without a step, as it listens)
   {
    if (!St.bTriedTwice && TriesAgain(bLit, St.bMovedInWait)) { St.bTriedTwice = true; St.RattleN = 0; To(St, EVisit::Try); }
    else { BeginPath(St, { St.Pos, InsideExit, Outside }); To(St, EVisit::Leave); }
   }
   break;
  case EVisit::Peek:
   if (St.DoorK > .06 && SeenThroughCrack(bLit, Me.X, Me.Y) && bIn)
   {
    St.bSaw = true;
    if (M->Stress) M->Stress->Startle(.9);
    UE_LOG(LogS47SaroToilet, Display, TEXT("S47: saro toilet visit: seen through the crack; it runs"));
    BeginPath(St, { St.Pos, InsideExit, Outside }); To(St, EVisit::Flee);
    break;
   }
   if (St.StageT >= PeekOpenSeconds + PeekLookSeconds && St.DoorTarget > 0)
   {
    St.DoorTarget = 0; Sfx(M, TEXT("doorClose"), FVector(WallX0, 1.0, 5.7), .25f, .9f, .6f);
   }
   if (St.StageT >= PeekOpenSeconds + PeekLookSeconds + 1.4) { BeginPath(St, { St.Pos, InsideExit, Outside }); To(St, EVisit::Leave); }
   break;
  case EVisit::Pass:
   if (St.StageT >= PassSeconds) { BeginPath(St, { St.Pos, InsideExit, Outside }); To(St, EVisit::Leave); }
   break;
  case EVisit::Leave:
  case EVisit::Flee:
   St.PathS = FMath::Min(St.PathLen, St.PathS + Dt * (St.Stage == EVisit::Flee ? FleeMps : WalkMps));
   St.Pos = PathAt(St, St.PathS);
   if (St.PathS >= St.PathLen - 1e-3) EndVisit(M, St, St.Stage == EVisit::Flee ? TEXT("ran") : TEXT("went"));
   break;
  default: break;
  }
  if (St.Stage == EVisit::None) return;
  // its heading: along the way, at the door toward it
  const bool bMoving = St.Stage == EVisit::Enter || St.Stage == EVisit::Leave || St.Stage == EVisit::Flee;
  const FVector2D Ahead = bMoving ? PathAt(St, St.PathS + .3) - PathAt(St, St.PathS - .3) : FVector2D(WallX0, 5.70) - St.Pos;
  if (Ahead.SizeSquared() > 1e-6)
  {
   const double Want = FMath::Atan2(Ahead.X, Ahead.Y);
   St.Yaw = FMath::UnwindRadians(St.Yaw + FMath::UnwindRadians(Want - St.Yaw) * FMath::Min(1., Dt * 5.));
  }
  // the body, or its steps without one
  const double SpeedNow = bMoving ? (St.Stage == EVisit::Flee ? FleeMps : WalkMps) : 0.;
  if (St.Body && St.Body->Root.IsValid() && St.Body->Body.Ready())
  {
   FBody& B = *St.Body;
   const FVector Feet(St.Pos.X, 0, St.Pos.Y);
   B.Root->SetWorldLocation(S47Three::ToUE(Feet));
   B.Root->SetWorldRotation(FRotationMatrix::MakeFromX(S47Three::DirToUE(FVector(FMath::Sin(St.Yaw), 0, FMath::Cos(St.Yaw)))).Rotator());
   B.Travel += SpeedNow * Dt;
   FS47RoswellPose P; P.bVisible = true; P.SpeedMps = SpeedNow; P.DistanceTravelled = B.Travel;
   P.Mode = SpeedNow > 1.6 ? ES47RoswellMotion::Run : SpeedNow > .03 ? ES47RoswellMotion::Walk : St.Stage == EVisit::Wait || St.Stage == EVisit::AtDoor ? ES47RoswellMotion::Listen : ES47RoswellMotion::Idle;
   if (St.Stage == EVisit::Try) { P.Crouch = .12; P.Act = ES47Clip::Observe; }
   if (St.Stage == EVisit::Wait || St.Stage == EVisit::AtDoor) P.Act = ES47Clip::Listen;
   if (St.Stage == EVisit::Peek) { P.Crouch = .2; P.Act = ES47Clip::LookAround; }
   if (St.Stage == EVisit::Flee) P.Act = ES47Clip::Afraid;
   const FS47RoswellContacts Contact = B.Motion.Apply(B.Body, P, Dt);
   FS47RoswellFoley Surface; Surface.Crouch = P.Crouch; Surface.bOccluded = Muffled(M, St) || (!bIn && FVector2D::Distance(Me, St.Pos) > 6.);
   B.Foley.Step(M->Audio, Contact, Surface);
   B.bShown = true;
  }
  else if (SpeedNow > 0)
  {
   St.StepSound -= Dt;
   if (St.StepSound <= 0)
   {
    St.StepSound = St.Stage == EVisit::Flee ? .2 : .55 + .15 * FMath::FRand();
    OutsideSfx(M, St, FString::Printf(TEXT("stepConcrete%d"), FMath::RandRange(0, 4)), FVector(St.Pos.X, .05, St.Pos.Y), .16f, 1.3f + .1f * FMath::FRand());
   }
  }
 }

 // ---------------------------------------------------------------- the test (-S47SaroToiletTest) ----------------------------------------------------------------
 void Aim(US47Main* M, const FVector& At)
 {
  if (!M->Player) return;
  const FVector D = At - FVector(M->Player->Pos.X, M->Player->FloorY + M->Player->Eye, M->Player->Pos.Z);
  M->Player->Yaw = FMath::Atan2(-D.X, -D.Z); M->Player->Pitch = FMath::Atan2(D.Y, FVector2D(D.X, D.Z).Size());
 }
 void Line(bool bOk, const FString& What)
 {
  UE_LOG(LogS47SaroToilet, Display, TEXT("S47: saro toilet test %s %s"), bOk ? TEXT("PASS") : TEXT("FAIL"), *What);
 }
 // With the leaf open: the way through the doorway is clear both ways, for the feet (the walk zones and colliders) and for anything that
 // blocks (a trace on Visibility, Camera and Pawn at three heights, corridor to room and back: the sight blockers, the leaf, an export
 // batch left in the opening); nothing still drawn lies across the opening from the room side (the site's wear hidden here); the
 // outside faces carry real materials, not the engine's default.
 bool TestV2Looks(US47Main* M)
 {
  AS47Web* W = M ? M->Web.Get() : nullptr;
  if (!W || !W->GetWorld() || !M->Inter || !M->Player || W->Area() != TEXT("saro")) return false;
  const FVector Eye = M->Player->EyeUE();
  if (!S47Three::ToThree(Eye).Equals(FVector(3.45, 1.62, 6.35), .12)) return false;
  const bool bEdit = FParse::Param(FCommandLine::Get(), TEXT("S47RestroomWallEdit"));
  double TowelsAimX = 3.52;
  {
   ULevel* Level = W->SaroLayer ? W->SaroLayer->Get() : nullptr;
   if (!Level) return false;
   for (const bool bTowels : { true, false })
   {
    if (!bTowels && !bEdit) continue;
    const FName Key(bTowels ? TEXT("S47SaroPart.toilet.SM_SaroToiletV2_Towels") : TEXT("S47SaroPart.toilet.SM_SaroToiletV2_Paper"));
    int32 Count = 0;
    for (AActor* A : Level->Actors) if (IsValid(A) && A->ActorHasTag(Key))
    {
     auto* C = Cast<UStaticMeshComponent>(A->GetRootComponent());
     if (++Count != 1 || !C || !C->IsRegistered() || !C->IsVisible() || A->IsHidden() || C->bHiddenInGame
         || W->NodeOf(C) == INDEX_NONE) return false;
     const double X = C->GetComponentLocation().X;
     if (!FMath::IsFinite(X) || (bTowels ? X < 0. || X > 25. : X < -10. || X > 10.)
         || (bEdit && !FMath::IsNearlyEqual(X, bTowels ? 25. : -10., .0001))
         || !C->GetComponentTransform().Equals(FTransform(FVector(X, 0., 0.)), .0001))
      return false;
     if (bTowels) TowelsAimX = bEdit ? 3.77 : 3.52 + X / 100.;
     if (bEdit) Line(true, FString::Printf(TEXT("north wall %s x=%.3f cm"), *Key.ToString(), C->GetComponentLocation().X));
    }
    if (Count != 1) return false;
   }
  }
  struct FRay { const TCHAR* Name; FVector AimThree; const TCHAR* Opening; };
  const FRay Rays[] = {
   { TEXT("WC"), FVector(4.135,.61,5.35), TEXT("A plain white toilet") },
   { TEXT("Basin"), FVector(2.98,.74,5.20), TEXT("A wall basin") },
   { TEXT("Bucket"), FVector(3.982,.075,6.575), TEXT("A mop in a bucket") },
   { TEXT("Towels"), FVector(TowelsAimX,1.22,4.90), TEXT("Paper towels") }
  };
  bool All = true;
  const FCollisionQueryParams Query(SCENE_QUERY_STAT(S47ToiletLook), true);
  for (const FRay& Ray : Rays)
  {
   const FVector Dir = (S47Three::ToUE(Ray.AimThree) - Eye).GetSafeNormal();
   FHitResult Hit;
   const bool Blocked = W->GetWorld()->LineTraceSingleByChannel(Hit, Eye, Eye + Dir * 300., ECC_GameTraceChannel1, Query);
   auto* C = Cast<UStaticMeshComponent>(Hit.GetComponent());
   const int32 Index = C ? W->NodeOf(C) : INDEX_NONE;
   const auto* N = W->Node(Index);
   const FString Mesh = FString(TEXT("SM_SaroToiletV2_")) + Ray.Name;
   const FString Expected = FString::Printf(TEXT("saroToilet:look%d"), Index);
   auto* It = M->Inter->Get(Expected);
   auto* Owner = C ? C->GetOwner() : nullptr;
   FString Id, Say;
   const bool Ok = Blocked && !Hit.bStartPenetrating && Hit.Distance > 0 && Hit.Distance <= 300
    && IsValid(C) && IsValid(Owner) && !Owner->IsHidden() && Owner->GetActorEnableCollision()
    && C->IsRegistered() && C->IsVisible() && !C->bHiddenInGame && C->GetStaticMesh()
    && C->GetStaticMesh()->GetPathName() == TEXT("/Game/SaroToiletV2/Meshes/") + Mesh + TEXT(".") + Mesh
    && (W->SaroLayer && W->SaroLayer->Get() && Owner->GetLevel() == W->SaroLayer->Get()
                   && Owner->GetRootComponent() == C && Owner->ActorHasTag(FName(*(TEXT("S47SaroPart.toilet.") + Mesh))))
    && N && N->Comp.Get() == C && N->Name == FString(TEXT("saroToilet:v2")) + Ray.Name
    && C->GetCollisionEnabled() == ECollisionEnabled::QueryOnly
    && C->GetCollisionResponseToChannel(ECC_GameTraceChannel1) == ECR_Block
    && C->GetCollisionResponseToChannel(ECC_Visibility) == ECR_Ignore
    && W->UsableAt(C) == Expected && It && It->Object == W->ObjAt(Index)
    && It->bLook && !It->Use && It->Examine && It->ExamineRange == 3.
    && M->Inter->ExamineAt(Eye, Dir, Id, Say) && Id == Expected && Say.StartsWith(Ray.Opening);
   Line(Ok, FString::Printf(TEXT("S47Use %s native=1 hit=%s owner=%s node=%d examine=%s distance=%.1f cm"),
    Ray.Name, *GetNameSafe(C), *GetNameSafe(Owner), Index, *Id, Hit.Distance));
   All &= Ok;
  }
  return All;
 }

 void TestGeometry(US47Main* M, FState& St)
 {
  AS47Web* W = M->Web.Get();
  const bool bWorld = W && M->Player; bool bWalk = bWorld;
  for (const bool bFwd : { true, false })
  {
   const FString Why = bWorld ? PassageBlock(W->Zones(), W->Colliders(), M->Player->Radius, bFwd) : FString(TEXT("no world"));
   Line(Why.IsEmpty(), FString::Printf(TEXT("walking %s through the open doorway: %s"), bFwd ? TEXT("in") : TEXT("out"), Why.IsEmpty() ? TEXT("clear") : *Why));
   bWalk &= Why.IsEmpty();
  }
  bool bTrace = W && W->GetWorld();
  if (bTrace)
  {
   FCollisionQueryParams Q(SCENE_QUERY_STAT(S47SaroToiletPassage), true); if (M->Player) Q.AddIgnoredActor(M->Player);
   const int32 N = UE_ARRAY_COUNT(Passage);
   for (const double Y : { .4, 1.2, 1.9 })
    for (int32 K = 0; K + 1 < N; ++K)
     for (const bool bFwd : { true, false })
      for (const ECollisionChannel Ch : { ECC_Visibility, ECC_Camera, ECC_Pawn })
      {
       const FVector A(Passage[K].X, Y, Passage[K].Y), B(Passage[K + 1].X, Y, Passage[K + 1].Y);
       FHitResult Hit;
       if (W->GetWorld()->LineTraceSingleByChannel(Hit, S47Three::ToUE(bFwd ? A : B), S47Three::ToUE(bFwd ? B : A), Ch, Q))
       {
        const FVector At = S47Three::ToThree(Hit.ImpactPoint);
        Line(false, FString::Printf(TEXT("the doorway is blocked (channel %d, %s) at (%.2f, %.2f, %.2f) by %s"), int32(Ch), bFwd ? TEXT("corridor to room") : TEXT("room to corridor"),
         At.X, At.Y, At.Z, Hit.GetComponent() ? *Hit.GetComponent()->GetName() : TEXT("?")));
        bTrace = false;
       }
      }
  }
  Line(bTrace, TEXT("nothing that blocks stands in the open doorway, from either side"));
  bool bWear = !St.Grime.IsValid() || !St.Grime->IsVisible();
  Line(bWear, St.Grime.IsValid() ? TEXT("the site's wear across the doorway is not drawn from in here") : TEXT("no site wear (g455) in this world"));
  // SARO-TOILET d98: nor the SARO skin's block in the opening (the wall Tom saw from in here in d98)
  const bool bSkin = !St.Skin.IsValid() || St.Skin->bHiddenInGame || !St.Skin->IsVisible();
  Line(bSkin, St.Skin.IsValid() ? TEXT("the SARO skin's block across the doorway is not drawn from in here") : TEXT("no SARO skin (SM_Lived_SaroExterior) in this world"));
  bWear &= bSkin;
  St.bTPassage = bWalk && bTrace && bWear;
  bool bMats = St.Outside.Num() == 4;
  FString Names;
  for (const auto& P : St.Outside)
  {
   UMaterialInterface* Mi = P.IsValid() ? P->GetMaterial(0) : nullptr;
   const bool bOk = Mi && Mi != UMaterial::GetDefaultMaterial(MD_Surface) && Mi->GetMaterial() != UMaterial::GetDefaultMaterial(MD_Surface);
   bMats &= bOk; Names += FString::Printf(TEXT(" %s=%s"), P.IsValid() ? *P->GetName() : TEXT("(none)"), Mi ? *Mi->GetName() : TEXT("(none)"));
  }
  Line(bMats, FString::Printf(TEXT("the addition's outside faces have real materials:%s"), *Names));
  St.bTOutside = bMats;
 }
 void StepTest(US47Main* M, FState& St, double Dt)
 {
  if (St.Test == ETest::Off || St.Test == ETest::Exit) return;
  St.TestT += Dt;
  auto Next = [&St](ETest T) { St.Test = T; St.TestT = 0; St.bSnapped = false; St.bTCheck = false; };
  auto Snap = [&](double At, const TCHAR* Name)
  {
   if (St.TestT < At || St.bSnapped) return St.bSnapped && St.TestT >= At + .75;
   const FString Path = St.ShotDir / FString(Name) + TEXT(".png");
   FScreenshotRequest::RequestScreenshot(Path, false, false);
   UE_LOG(LogS47SaroToilet, Display, TEXT("S47: saro toilet test picture %s"), *Path);
   St.bSnapped = true; return false;
  };
  FS47FreeformSession* F = Session(M);
  switch (St.Test)
  {
  case ETest::Wait:
   if (St.TestT > 240) { Line(false, TEXT("the world or the room never came (no Freeform session at SARO)")); Next(ETest::Done); return; }
   if (St.TestT < 4 || !F || !M->Web || !M->Web->IsLoaded() || !M->Player || M->Mode != US47Main::EMode::Play) return;
   if (F->Day() < 2) F->TestAdvance((2 - F->Day()) * 86400.);
   { const double H = NightHour(F->Clock()); if (H > 5 && H < 22.5) F->TestAdvance((22.5 - H) * 3600.); }
   if (M->World->bDriving) M->World->StopDriving();
   if (M->Web->Area() != TEXT("saro")) M->World->Enter(TEXT("saro"));
   if (!St.bBuilt) return;
   Next(ETest::Corridor);
   return;
  case ETest::Corridor:
   M->Player->Place(.55, 5.62, 0); Aim(M, FVector(2.0, 1.1, 5.70));
   if (St.TestT < 1.5) return;
   if (Snap(2.5, TEXT("saro_toilet_1_door")))
   {
    SetDoor(M, St, true);
    Next(ETest::Inside);
   }
   return;
  case ETest::Inside:
   if (St.TestT < 1.6) { M->Player->Place(.55, 5.62, 0); Aim(M, FVector(3.4, 1.0, 5.6)); return; }
   M->Player->Place(3.45, 6.35, 0); Aim(M, FVector(2.05, .25, 5.70));
   if (St.TestT >= 2.0 && St.DoorTarget > .5) SetDoor(M, St, false);
   if (St.TestT >= 3.4 && !St.bBolted) SetBolt(M, St, true);
   if (St.TestT >= 3.8 && St.bLight) SetLight(M, St, false);
   if (St.TestT >= 3.8 && LampOn(M)) M->Night->Flashlight->bOn = false; // (a lamp in the hand is light under the door too)
   if (St.TestT >= 5.0 && !St.bTCheck)
   {
    St.bTCheck = true;
    St.bTHidden = HiddenNow(M) && M->Player->Sneak() >= 1.99;
    Line(St.bTHidden, FString::Printf(TEXT("shut, bolted and dark the player is hidden (Sneak %.2f, sight %.1f m)"), M->Player->Sneak(), S47Sneak::SightReach(M->Player->Sneak())));
   }
   if (Snap(5.2, TEXT("saro_toilet_2_dark")))
   {
    BeginVisit(M, St, true, true);
    Next(ETest::Visit);
   }
   return;
  case ETest::Visit:
  {
   M->Player->Place(3.45, 6.35, 0); Aim(M, FVector(2.05, .25, 5.70));
   if (LampOn(M)) M->Night->Flashlight->bOn = false;
   St.TMaxK = FMath::Max(St.TMaxK, St.DoorK);
   if (St.Stage != EVisit::None) St.bTHiddenThrough &= HiddenNow(M);
   if (St.Stage == EVisit::AtDoor) { St.bTStopped = true; St.TStopDist = FMath::Min(St.TStopDist, FVector2D::Distance(St.Pos, StopAt)); }
   if (St.Stage == EVisit::Try && St.Shake > .5) St.bTTried = true;
   if (MusicNear(M))
   {
    St.bTMusic = true;
    if (M->Score && (M->Score->Present(S47Score::SneakStill) || M->Score->Present(S47Score::SneakNear))) St.bTMusicPool |= M->Score->MusicWant() == S47Score::SneakCue;
   }
   if (St.Stage == EVisit::Try && St.StageT > 1.25 && !St.bSnapped) Snap(St.TestT, TEXT("saro_toilet_3_handle"));
   if (St.Stage == EVisit::None || St.TestT > 120)
   {
    St.bTNeverOpen = St.TMaxK < .001 && St.bBolted;
    Line(St.bTStopped && St.TStopDist < .35, FString::Printf(TEXT("the visit stopped at the door (%.2f m from its place)"), St.TStopDist));
    Line(St.bTTried, TEXT("it tried the handle: the latch and the leaf rattling in its frame"));
    Line(St.bTNeverOpen, FString::Printf(TEXT("the bolted door never opened (leaf at most %.3f) and is still bolted"), St.TMaxK));
    Line(St.bTHiddenThrough, TEXT("the player stayed hidden while it was there"));
    Line(St.Stage == EVisit::None && St.TestT <= 120, TEXT("it went on and out the way it came"));
    if (M->Score && (M->Score->Present(S47Score::SneakStill) || M->Score->Present(S47Score::SneakNear))) Line(St.bTMusicPool, TEXT("the score wanted the sneak pool while it was near"));
    else UE_LOG(LogS47SaroToilet, Display, TEXT("S47: saro toilet test INFO the sneak pool's pieces are not in this build; music asked: %s"), St.bTMusic ? TEXT("yes") : TEXT("no"));
    Line(St.bTMusic, TEXT("in there with it near, the music's place is the sneak pool (MusicNear)"));
    if (St.Stage != EVisit::None) EndVisit(M, St, TEXT("the test's time"));
    Next(ETest::After);
   }
   return;
  }
  case ETest::After:
   M->Player->Place(3.45, 6.35, 0); Aim(M, FVector(1.2, 1.2, 5.70));
   if (St.TestT >= .6 && St.bBolted) SetBolt(M, St, false);
   if (St.TestT >= 1.0 && !St.bLight) SetLight(M, St, true);
   if (St.TestT >= 1.4 && St.DoorTarget < .5) SetDoor(M, St, true);
   if (St.TestT >= 3.2 && !St.bTCheck)
   {
    St.bTCheck = true;
    St.bTOpenAgain = St.DoorK > .99 && !HiddenNow(M) && M->Player->Sneak() < .5;
    Line(St.bTOpenAgain, FString::Printf(TEXT("unbolted, lit and open again: not hidden (Sneak %.2f)"), M->Player->Sneak()));
    TestGeometry(M, St);
    if (FParse::Param(FCommandLine::Get(), TEXT("S47RestroomAudit")))
    {
     const bool Looks = St.bV2 && TestV2Looks(M);
     Line(Looks, TEXT("all four fixed restroom fixtures can be examined"));
     St.bTLooks = Looks;
    }
   }
   if (Snap(3.3, TEXT("saro_toilet_4_open"))) Next(ETest::Done);
   return;
  case ETest::Done:
   if (St.TestT < 1.5) return;
   {
    const bool bAll = St.bTHidden && St.bTStopped && St.TStopDist < .35 && St.bTTried && St.bTNeverOpen && St.bTHiddenThrough && St.bTMusic && St.bTOpenAgain && St.bTPassage && St.bTOutside
     && (!FParse::Param(FCommandLine::Get(), TEXT("S47RestroomWallEdit")) || St.bTLooks)
     && (!FParse::Param(FCommandLine::Get(), TEXT("S47RestroomAudit")) || St.bTLooks);
    UE_LOG(LogS47SaroToilet, Display, TEXT("S47: saro toilet test %s (pictures in %s)"), bAll ? TEXT("PASS") : TEXT("FAIL"), *St.ShotDir);
    St.Test = ETest::Exit;
    FPlatformMisc::RequestExitWithStatus(false, bAll ? 0 : 1);
   }
   return;
  default: return;
  }
 }


// ---------------------------------------------------------------- the game ----------------------------------------------------------------

// Near the restroom (its room, its doorway, the corridor's east half) the site's wear on the annex's east face is hidden: from there
// it can only be seen through the doorway, where it stood as a wall (d81), and nothing of the outside it dresses can be seen at all.
// Everywhere else it is as the site has it.
bool NearRestroom(double X, double Z) { return X >= -1.0 && X <= RoomX1 + .1 && Z >= RoomZ0 - .1 && Z <= RoomZ1 + .1; }
// SARO-TOILET d98 (Tom: «Do er murt igjen innenfra»): the wall in the doorway was the SARO skin (S47Lived: SM_Lived_SaroExterior,
// ArtSource/Lived/saro/build_saro.py wall('x', 2.3, 1, 4.8, 10.8, -.6, 3.2): painted block 6 mm off the annex's east face, its dust band
// 12 mm off, whole across z 5.22..6.18). It faces east, into the restroom: from the corridor it is a back face and not drawn, from the
// room and the doorway it stood in the opening. It has no CPU copy to cut, so it is hidden in game while the player stands where it
// could be seen through the opening (from the corridor's end, x 1.6, into the room); from there no other part of it can be seen (the
// restroom has no window, the fire exit's opening looks out west past faces that turn away). Everywhere else it is as S47Lived has it.
bool SkinHidden(double X, double Z) { return X >= 1.6 && X <= RoomX1 + .1 && Z >= RoomZ0 - .1 && Z <= RoomZ1 + .1; }
// What Skin writes each frame: the skin hidden in game while SARO is the area and the player stands where SkinHidden says.
void ApplySkin(UStaticMeshComponent* C, bool& bHidden, bool bAtSaro, const FVector2D* Player)
{
 if (!C) return;
 const bool bHide = bAtSaro && Player && SkinHidden(Player->X, Player->Y);
 if (bHide != bHidden) { bHidden = bHide; C->SetHiddenInGame(bHide); }
}
void Skin(US47Main* M, FState& St, double Dt)
{
 AS47Web* W = M ? M->Web.Get() : nullptr;
 if (!W) return;
 if (!St.Skin.IsValid() && AtSaro(M) && (St.SkinLook -= Dt) <= 0)
 {
  St.SkinLook = 1.;   // (S47Lived places it when ext.group is there: looked for once a second until then)
  for (int32 I = 0; I < W->PartCount(); ++I)
   if (const FS47WebNode* N = W->Node(I))
    if (auto* C = Cast<UStaticMeshComponent>(N->Comp.Get()); C && C->GetStaticMesh() && C->GetStaticMesh()->GetName() == TEXT("SM_Lived_SaroExterior")) { St.Skin = C; St.bSkinHidden = false; break; }
 }
 const FVector2D At = M && M->Player ? FVector2D(M->Player->Pos.X, M->Player->Pos.Z) : FVector2D::ZeroVector;
 ApplySkin(St.Skin.Get(), St.bSkinHidden, AtSaro(M), M && M->Player ? &At : nullptr);
}
void Grime(US47Main* M, FState& St)
{
 UStaticMeshComponent* C = St.Grime.Get();
 AS47Web* W = M ? M->Web.Get() : nullptr;
 if (!C || !W) return;
 const bool bHide = AtSaro(M) && M->Player && NearRestroom(M->Player->Pos.X, M->Player->Pos.Z);
 if (bHide) { if (C->IsVisible()) C->SetVisibility(false); St.bGrimeHidden = true; }
 else if (St.bGrimeHidden) { St.bGrimeHidden = false; if (AtSaro(M)) C->SetVisibility(W->ObjAt(St.GrimeNode).Shown()); }
}

bool ContainsImpl(const US47Main* M, const FVector& P)
{
 const auto& S = State();
 return S && S->Main.Get() == M && S->bBuilt && AtSaro(M) && (InRoom(P.X, P.Z) || (InDoorway(P.X, P.Z) && S->DoorK > .3));
}

bool HiddenNowImpl(const US47Main* M)
{
 const auto& S = State();
 if (!S || S->Main.Get() != M || !S->bBuilt) return false;
 return CoverOf(PlayerInside(M), Shut(*S), S->bBolted, !Lit(M, *S)) >= 2.;
}

bool MusicNearImpl(const US47Main* M)
{
 const auto& S = State();
 if (!S || S->Main.Get() != M || !S->bBuilt || !M->Player) return false;
 return NearForMusic(PlayerInside(M), Shut(*S), S->Stage != EVisit::None && S->Stage != EVisit::Flee, FVector2D::Distance(S->Pos, FVector2D(WallX0, 5.70)));
}

void UpdateImpl(US47Main* M, double Dt)
{
 // SARO-TOILET-V2 round 2: the haze's start-distance hold follows what StepHaze asked for this frame, whatever path returns below
 HazeWanted() = false;
 ON_SCOPE_EXIT { HoldHazeStart(HazeWanted()); };
 TUniquePtr<FState>& Ptr = State();
 if (!M) return;
 if (Ptr && Ptr->Main.Get() != M) { StopFan(*Ptr); Ptr.Reset(); }
 if (!M->Web || !M->Web->IsLoaded()) { if (Ptr) { StopFan(*Ptr); if (M->Player) M->Player->CoverK = 0; } return; }
 if (!Ptr) { Ptr = MakeUnique<FState>(); Ptr->Main = M; }
 FState& St = *Ptr;
 if (!St.bFlagsRead)
 {
  St.bFlagsRead = true;
  St.bForceFlag = FParse::Param(FCommandLine::Get(), TEXT("S47SaroToiletVisit"));
  St.bOff = FParse::Param(FCommandLine::Get(), TEXT("S47SaroToiletOff"));
  FString Dir;
  if (FParse::Value(FCommandLine::Get(), TEXT("S47SaroToiletTest="), Dir) && !Dir.IsEmpty()) { St.ShotDir = Dir; St.Test = ETest::Wait; }
  else if (FParse::Param(FCommandLine::Get(), TEXT("S47SaroToiletTest"))) { St.ShotDir = FPaths::ProjectSavedDir() / TEXT("SaroToiletTest"); St.Test = ETest::Wait; }
  FPaths::NormalizeDirectoryName(St.ShotDir);
 }
 if (St.bOff) { if (M->Player) M->Player->CoverK = 0; return; } // (the old locked door, as before)
 // a new world (a new game, a load): the old room went with it
 if (St.bBuilt && (St.Web.Get() != M->Web.Get() || !St.Leaf.IsValid()))
 {
  StopFan(St);
  const ETest Test = St.Test; const FString Dir = St.ShotDir; const bool bForce = St.bForceFlag;
  Ptr = MakeUnique<FState>(); Ptr->Main = M; Ptr->bFlagsRead = true; Ptr->Test = Test; Ptr->ShotDir = Dir; Ptr->bForceFlag = bForce;
  if (M->Player) M->Player->CoverK = 0;
  return;
 }
 Dt = FMath::IsFinite(Dt) ? FMath::Clamp(Dt, 0., .1) : 0.;
 St.T += Dt;
 if (!St.bBuilt)
 {
  St.LoadedFor += Dt;
  // after the Office has cut its own doorway from the same batches (or, without it, a while after the load)
  const bool bOfficeDone = M->Office && M->Office->Ready();
  if ((bOfficeDone || St.LoadedFor > 20.) && St.LoadedFor > 2. && FMath::Fmod(St.LoadedFor, 1.) < Dt + 1e-6)
  {
   St.Web = M->Web.Get();
   St.bBuilt = Build(M, St);
   if (!St.bBuilt && St.LoadedFor > 60.) { St.bBuilt = false; St.LoadedFor = -1e9; UE_LOG(LogS47SaroToilet, Warning, TEXT("S47: saro toilet not built: %s"), *St.CutReport); }
  }
  StepTest(M, St, Dt);
  return;
 }
 // the floor at the corridor's level (the yard's ground is under the pocket): only while SARO is the area, floors being global
 const bool bSaro = AtSaro(M);
 if (bSaro != St.bFloor)
 {
  AS47Props::RemoveFloors(TEXT("saroToilet"));
  if (bSaro) AS47Props::AddFloor(WallX0, RoomX1, RoomZ0, RoomZ1, 0, 0, TEXT("x"), true, TEXT("saroToilet"));
  St.bFloor = bSaro;
 }
 Pose(M, St, Dt);
 Grime(M, St);
 Skin(M, St, Dt);
 // the player: inside, still or not; the bolt drawn back when nobody is in there (a load, a rest elsewhere)
 AS47Walker* P = M->Player;
 if (P)
 {
  const FVector2D Now(P->Pos.X, P->Pos.Z);
  const double Moved = FVector2D::Distance(Now, St.LastPos); St.LastPos = Now;
  St.StillFor = Dt > 0 && Moved / Dt < .4 ? St.StillFor + Dt : 0.;
  const bool bIn = PlayerInside(M);
  St.InsideFor = bIn && Shut(St) ? St.InsideFor + Dt : 0.;
  if (!bIn && St.bBolted && Shut(St) && St.Stage == EVisit::None && St.Test == ETest::Off) St.bBolted = false;
  P->CoverK = M->IsFreeform() ? CoverOf(bIn, Shut(St), St.bBolted, !Lit(M, St)) : 0.;
 }
 StepSound(M, St, P ? FVector2D::Distance(FVector2D(P->Pos.X, P->Pos.Z), FVector2D(3.3, 5.8)) : 1e9);
 // a visit: on the errand's night, once, to a player shut in there a little while; or forced (-S47SaroToiletVisit)
 if (St.Stage == EVisit::None && St.Test == ETest::Off && P && WhyNoVisit(M).IsEmpty() && PlayerInside(M) && Shut(St))
 {
  FS47FreeformSession* F = Session(M);
  const int32 Night = F ? FS47FreeformSession::NightOf(F->Clock()) : 0;
  const bool bDoor = F && F->IndoorDread && F->IndoorDread->DoorActive();
  const bool bYard = F && F->Director && F->Director->ActiveEvent() == TEXT("service_presence");
  const S47SaroToilet::EVisitWhy Why = S47SaroToilet::VisitWhy(St.bForceFlag, St.InsideFor, !F || St.VisitNight == Night, F && NightNow(F->Clock()), F && S47GreyErrand::Active(M),
   F && S47SaroToilet::MeetingComes(bDoor, bYard, St.bBolted, S47NightTiers::AtClock(F->Clock(), Night) == ES47Allowed::Full));
  if (Why == S47SaroToilet::EVisitWhy::Forced) { St.bForceFlag = false; BeginVisit(M, St, true, true); }
  else if (Why == S47SaroToilet::EVisitWhy::Errand)
  {
   St.VisitNight = Night;
   if (FMath::FRand() < .65f) BeginVisit(M, St, FMath::FRand() < StopChance(Lit(M, St), St.StillFor > 2.), false);
   else UE_LOG(LogS47SaroToilet, Display, TEXT("S47: saro toilet: the errand's night, nobody comes in"));
  }
  // LOOP-R10B: what is out there tonight comes looking in here too: a door visit or the yard's hunt live, the player bolted in. One
  // body at a time: the yard's hunt withdraws, and what comes down the corridor is it.
  else if (Why == S47SaroToilet::EVisitWhy::Meeting)
  {
   St.VisitNight = Night;
   // TOM-LOCKS-20261117: the entrance locked, nothing comes down the corridor (its handle is tried); the yard keeps its own hunt
   if (!EntranceHolds(M, St))
   {
    if (bYard) F->Director->YieldYard(TEXT("it comes down the corridor to the restroom instead"));
    UE_LOG(LogS47SaroToilet, Display, TEXT("S47: saro toilet: visit, the %s is live and the player is bolted in (night %d)"), bDoor ? TEXT("door visit") : TEXT("yard's hunt"), Night);
    BeginVisit(M, St, FMath::FRand() < StopChance(Lit(M, St), St.StillFor > 2.), false);
   }
  }
 }
 StepVisit(M, St, Dt);
 StepTest(M, St, Dt);
}

bool SelfTestImpl(TArray<FString>& Lines)
{
 bool bOk = true;
 auto Check = [&](bool bCond, const TCHAR* What) { Lines.Add(FString::Printf(TEXT("%s saro toilet: %s"), bCond ? TEXT("ok") : TEXT("FAIL"), What)); bOk &= bCond; };
 Check(CoverOf(true, true, true, true) == 2. && CoverOf(true, true, true, false) == 1. && CoverOf(true, true, false, true) == 1. && CoverOf(true, true, false, false) == 0.
  && CoverOf(true, false, true, true) == 0. && CoverOf(false, true, true, true) == 0.
  && CoverOf(false, false, false, false) == 0. && CoverOf(true, false, false, true) == 0. && CoverOf(false, true, false, true) == 0.,
  TEXT("hidden only shut, bolted and dark; shut and bolted or dark, as crouching; open or outside, nothing"));
 Check(FMath::IsNearlyEqual(S47Sneak::SightReach(CoverOf(true, true, true, true)), S47Sneak::HiddenSight, 1e-6) && S47Sneak::HuntPace(2, false) < S47Sneak::HuntPace(1, false)
  && S47Sneak::SightReach(CoverOf(true, true, true, false)) < 24.,
  TEXT("the sneak rules read it: seen from three metres hidden, interest slow; never invisible"));
 Check(StopChance(false, true) < StopChance(false, false) && StopChance(false, false) < StopChance(true, false) && StopChance(true, true) >= .8 && StopChance(false, true) > .1,
  TEXT("a visit stops at the door less often dark, least dark and still, but never never"));
 Check(WaitSeconds(false, true) < WaitSeconds(true, false) && TriesAgain(true, false) && TriesAgain(false, true) && !TriesAgain(false, false),
  TEXT("it waits less and does not try again at a dark, still room"));
 Check(WaitSeconds(false, true, 4) == WaitLongDark && WaitSeconds(false, false, 4) == WaitLongDark && WaitSeconds(true, false, 6) == WaitLongLit && WaitSeconds(true, true, 3) == 7. && WaitSeconds(false, true, 3) == 3.5
  && FootShade(5.7, StopAt.X, 5.7) > .5 && FeetLineK > .3,
  TEXT("LOOP-R4C: from night four it stands 12 s at a dark door, 20 s at a lit one, its feet in the line under the door; before, as it was"));
 Check(AfterTry(true) == EAfterTry::Wait && AfterTry(false) == EAfterTry::Peek && TrySeconds >= 2.5 && PeekK < .2,
  TEXT("a bolted door is never opened; unbolted, the handle tried first (the warning, long enough to reach the bolt), then a crack only"));
 Check(S47SaroToilet::MeetingComes(true, false, true, true) && S47SaroToilet::MeetingComes(false, true, true, true) && !S47SaroToilet::MeetingComes(false, false, true, true) && !S47SaroToilet::MeetingComes(true, true, false, true) && !S47SaroToilet::MeetingComes(true, true, true, false),
  TEXT("LOOP-R10B: a door visit or the yard's hunt live comes to the restroom too, but only to a player bolted in, and only from 02:00"));
 Check(S47SaroToilet::VisitWhy(false, 5., false, true, false, true) == S47SaroToilet::EVisitWhy::Meeting && S47SaroToilet::VisitWhy(false, 3.9, false, true, false, true) == S47SaroToilet::EVisitWhy::None
  && S47SaroToilet::VisitWhy(false, 4., false, false, false, true) == S47SaroToilet::EVisitWhy::None
  && S47SaroToilet::VisitWhy(false, 5., true, true, false, true) == S47SaroToilet::EVisitWhy::None && S47SaroToilet::VisitWhy(false, 5., false, true, false, false) == S47SaroToilet::EVisitWhy::None
  && S47SaroToilet::VisitWhy(false, 5., false, true, true, true) == S47SaroToilet::EVisitWhy::None && S47SaroToilet::VisitWhy(false, 12., false, true, true, true) == S47SaroToilet::EVisitWhy::None
  && S47SaroToilet::VisitWhy(false, 12.5, false, true, true, true) == S47SaroToilet::EVisitWhy::Errand
  && S47SaroToilet::VisitWhy(false, 12.5, false, false, true, true) == S47SaroToilet::EVisitWhy::None && S47SaroToilet::VisitWhy(true, 2.5, true, false, false, false) == S47SaroToilet::EVisitWhy::Forced
  && S47SaroToilet::VisitWhy(true, 2., false, true, true, true) == S47SaroToilet::EVisitWhy::None,
  TEXT("LOOP-R10B: the branch: a live meeting after 4 s bolted in, once a night; on the errand's night only the errand's own rule (12 s, its dice); forced first"));
 {
  const double NaN = std::numeric_limits<double>::quiet_NaN();
  Check(SeenThroughCrack(true, 3.5, 6.6) && SeenThroughCrack(true, NaN, NaN)
   && SeenThroughCrack(false, 2.8, 5.4) && SeenThroughCrack(false, 3.94, 5.89)
   && !SeenThroughCrack(false, 3.95, 5.4) && !SeenThroughCrack(false, 2.8, 5.9)
   && !SeenThroughCrack(false, 3.45, 6.35) && !SeenThroughCrack(false, 4.1, 6.6)
   && !SeenThroughCrack(false, NaN, 5.4) && !SeenThroughCrack(false, 2.8, NaN),
   TEXT("through the crack: lit, anywhere; dark, only in its line (the south half by the hinge and non-finite coords are out of it)"));
 }
 Check(NearForMusic(true, true, true, 3.) && !NearForMusic(false, true, true, 3.) && !NearForMusic(true, false, true, 3.) && !NearForMusic(true, true, false, 3.) && !NearForMusic(true, true, true, 12.),
  TEXT("the sneak pool in there, shut, with it near"));
 Check(FootShade(5.7, 1.75, 5.7) > .8 && FootShade(5.7, 1.75, 6.3) < .05 && FootShade(5.7, -2., 5.7) == 0. && FootShade(5.7, 2.2, 5.7) == 0. && FootShade(5.7, StopAt.X, 5.7) > .5,
  TEXT("feet before the door darken the strip under it, at their place along it; far off or not there, nothing"));
 // the geometry: the leaf shut fills the opening, open it lies in the room by the south reveal; the room inside its walls
 const FVector Shut0 = LeafPoint(0, 0, 1, -LeafDepth * .5), Shut1 = LeafPoint(0, LeafWidth, 1, -LeafDepth * .5), Open1 = LeafPoint(HALF_PI, LeafWidth, 1, -LeafDepth * .5);
 Check(FMath::Abs(Shut0.Z - DoorZ1) < .03 && FMath::Abs(Shut1.Z - DoorZ0) < .03 && Shut0.X > WallX0 && Shut0.X < WallX1 && Open1.X < RoomX1 - .5 && Open1.Z > 6.05 && Open1.Z < DoorZ1,
  TEXT("the leaf shut spans the opening inside the wall; open, it lies along the south reveal inside the room"));
 {
  // DOORFIT2-20261125: fitted (s47.look.DoorFit 1), 3 mm at the jambs and head and 8 mm over the saddle, a stop lapping the leaf on the
  // corridor side; before (0), what Tom saw. The swing clears the liners: the corridor face's hinge corner only ever moves away from
  // the hinge liner (z = HingeZ - D sin A), the latch side's corridor corner comes nearest at its first degrees (HingeZ less the
  // diagonal) and the room corner never nearer than shut; the mesh's own pins reach into the hinge liner but not through the reveal;
  // the hinges' two leaves fill the hinge gap
  const FToiletFit F = ToiletFit(true), Was = ToiletFit(false);
  auto Gap = [](double G) { return G >= .002 - 1e-9 && G <= .005 + 1e-9; };
  const double ZH = DoorZ1 - FitLinerSide, ZL = DoorZ0 + FitLinerSide;
  const double Nearest = HingeZ - FMath::Sqrt(LeafWidth * LeafWidth + LeafDepth * LeafDepth), Pin = HingeZ + .013 * LeafWidth;
  const bool bFit = Gap(F.Hinge) && Gap(F.Latch) && Gap(F.Head) && F.Bottom >= .006 - 1e-9 && F.Bottom <= .010 + 1e-9 && F.bStop && F.StopLap >= .010 && F.StopClear > 0 && F.StopClear <= .004
   && FMath::IsNearlyEqual(Was.Hinge, .015, 1e-6) && FMath::IsNearlyEqual(Was.Latch, .015, 1e-6) && FMath::IsNearlyEqual(Was.Head, .018, 1e-6) && FMath::Abs(Was.Bottom) < 1e-9 && !Was.bStop
   && Nearest > ZL && HingeZ - LeafWidth > ZL && HingeZ < ZH && Pin > ZH && Pin < DoorZ1 && FMath::IsNearlyEqual(ZH - HingeZ, FitGap, 1e-9)
   && FitStopX0 > WallX0 && FitLinerHead > 0 && FitHingeY[0] - FitHingeH * .5 > SaddleTop && FitHingeY[2] + FitHingeH * .5 < DoorTop - FitLinerHead;
  Lines.Add(FString::Printf(TEXT("%s saro toilet: DOORFIT2 the leaf in its frame: %.1f mm at the hinge, %.1f at the latch, %.1f at the head, %.1f over the saddle, a stop lapping %.0f mm %.0f mm off it; the swing %.1f mm clear of the latch liner; before %.0f / %.0f / %.0f / %.0f mm, no stop"),
   bFit ? TEXT("ok") : TEXT("FAIL"), F.Hinge * 1000, F.Latch * 1000, F.Head * 1000, F.Bottom * 1000, F.StopLap * 1000, F.StopClear * 1000, (Nearest - ZL) * 1000,
   Was.Hinge * 1000, Was.Latch * 1000, Was.Head * 1000, Was.Bottom * 1000));
  bOk &= bFit;
 }
 Check(RoomX0 >= WallX1 && RoomX1 <= 4.30 && RoomZ0 >= 4.80 && RoomZ1 <= 6.85 && DoorZ0 > RoomZ0 && DoorZ1 < RoomZ1 && !InRoom(1.5, 5.7) && InRoom(3.3, 5.8) && InDoorway(2.1, 5.7),
  TEXT("the room inside its walls, the doorway between it and the corridor"));
 Check(StopAt.X < 1.77 && (StopAt.Y < 5.8 - .27 || StopAt.X < .93 - .27) && StopAt.Y > 5.05 + .27,
  TEXT("its place before the door is clear of the vending machine and in the corridor"));
 {
  // the walk through the doorway, both ways, with the corridor (Annex.ts) and the vending machine's collider, the walker's radius
  TArray<FS47Rect> Zones, Cols;
  Zones.Add({ -5.75, 1.75, 4.84, 6.57, TEXT("corridor"), true });   // (S47SaroInterior's corridor, the vending machine recessed)
  Cols.Add({ .93, 1.77, 6.15, 6.95, TEXT("vending"), true });
  Cols.Add({ 1.56, 2.0, 4.8, 5.21, TEXT("corridor:mopBucket"), true });
  AddWalk(Zones, Cols, ToiletZ, BasinX);
  const FString Shut = PassageBlock(Zones, Cols, .27, true);
  for (FS47Rect& R : Zones) if (R.Id == TEXT("saroToilet:threshold")) R.bEnabled = true;
  for (FS47Rect& R : Cols) if (R.Id == TEXT("saroToilet:leaf")) R.bEnabled = true;
  const FString In = PassageBlock(Zones, Cols, .27, true), Out = PassageBlock(Zones, Cols, .27, false);
  Check(!Shut.IsEmpty() && In.IsEmpty() && Out.IsEmpty(), *FString::Printf(TEXT("the open doorway walks clear both ways, the shut one not (in: %s; out: %s)"), In.IsEmpty() ? TEXT("clear") : *In, Out.IsEmpty() ? TEXT("clear") : *Out));
  // the way runs through the opening itself, clear of its reveals by the walker's radius, and the casing stands outside it
  bool bThrough = Passage[0].X < WallX0 && Passage[UE_ARRAY_COUNT(Passage) - 1].X > WallX1;
  for (const double X : { WallX0, WallX1 })
   for (int32 K = 0; K + 1 < int32(UE_ARRAY_COUNT(Passage)); ++K)
    if (Passage[K].X <= X && Passage[K + 1].X >= X)
    {
     const double Zc = FMath::Lerp(Passage[K].Y, Passage[K + 1].Y, (X - Passage[K].X) / (Passage[K + 1].X - Passage[K].X));
     bThrough &= Zc - .27 > DoorZ0 && Zc + .27 < DoorZ1;
    }
  Check(bThrough, TEXT("the way crosses the wall inside the opening, a walker's width clear of both reveals"));
  Check(DoorZ0 - CasingW >= RoomZ0 && DoorZ1 + CasingW <= RoomZ1 && DoorTop + CasingW < 2.55 && DoorZ0 - CasingW > 5.02 + .06,
   TEXT("the casing stands outside the opening, under the ceiling, clear of the switch"));
  Check(!NearRestroom(-3., 5.7) && NearRestroom(1.5, 5.7) && NearRestroom(3.3, 5.8) && !NearRestroom(3.3, 9.),
   TEXT("the site's wear is hidden only at the restroom's end of the annex"));
  // SARO-TOILET d98: the SARO skin's block (x 2.306, the whole east face) is not drawn wherever the opening shows it: every point of
  // the room and the doorway, the way in from the corridor's end; drawn from the corridor's west, the yard and the pocket
  // (through ApplySkin, what the game writes each frame, on a component of its own: walked in along the way and back out, and every
  // point of the room and the doorway; then the corridor's west, the yard, the pocket, and SARO not the area)
  bool bSkinAll = true; FVector Tmp;
  UStaticMeshComponent* SkinC = NewObject<UStaticMeshComponent>(GetTransientPackage());
  bool bSkinHid = false;
  auto Walk = [&](const FVector2D& P, bool bAt) { ApplySkin(SkinC, bSkinHid, bAt, &P); return SkinC->bHiddenInGame && bSkinHid; };
  for (const bool bFwd : { true, false })
   for (int32 K = 0; K + 1 < int32(UE_ARRAY_COUNT(Passage)); ++K)
    for (int32 I = 0; I <= 20; ++I)
    {
     const int32 N = UE_ARRAY_COUNT(Passage);
     const FVector2D P = FMath::Lerp(bFwd ? Passage[K] : Passage[N - 1 - K], bFwd ? Passage[K + 1] : Passage[N - 2 - K], I / 20.);
     if (P.X >= 1.6) bSkinAll &= Walk(P, true);
    }
  for (double X = WallX0; X <= RoomX1; X += .05) for (double Z = RoomZ0; Z <= RoomZ1; Z += .05) if (InRoom(X, Z) || InDoorway(X, Z)) bSkinAll &= Walk(FVector2D(X, Z), true);
  const bool bOut = !Walk(FVector2D(-3., 5.7), true) && !Walk(FVector2D(1.0, 5.45), true) && !Walk(FVector2D(5.0, 6.5), true) && !Walk(FVector2D(3.3, 9.), true)
   && Walk(FVector2D(3.3, 5.8), true) && !Walk(FVector2D(3.3, 5.8), false);
  Check(bSkinAll && bOut && 2.306 > WallX0 && 2.306 < RoomX0,
   TEXT("the SARO skin (its block 6 mm off the annex's east face, across the doorway) is hidden from the room, the doorway and its approach, drawn elsewhere"));
  Check(FMath::IsNearlyEqual(AnnexTop, 2.8 + .4) && LivedUV(FVector(4.45, 1.6, 5.0), FVector(1, 0, 0), 1.6, Tmp).Equals(FVector2f(-5.0f / 1.6f, 0.f), 1e-5f)
   && LivedUV(FVector(3.2, 0, 7.0), FVector(0, 0, 1), 1.6, Tmp).Equals(FVector2f(2.f, 1.f), 1e-5f) && Tmp.Equals(FVector(1, 0, 0)),
   TEXT("the addition's walls rise to the annex's roof line (3.2), their block laid by the SARO skin's projection (1.6 m, V turned as imported)"));
 }
 const FString Bad = S47Dossier::LintWords({ TEXT("Open the door"), TEXT("Close the door"), TEXT("Bolt the door"), TEXT("Unbolt the door"), TEXT("Bolted. Turn the thumb-turn above the handle"),
  TEXT("Switch the light off"), TEXT("Switch the light on"), TEXT("Step back from the door."), TEXT("RESTROOM"), TEXT("RESTROOM. Bolted from this side."),
  TEXT("RESTROOM. One room, a bolt on the inside. The fan runs all night."), TEXT("The thumb-turn lies across: bolted."), TEXT("A thumb-turn bolt. Upright: open."),
  TEXT("The light switch. The tube takes a moment to catch."), TEXT("The light switch. Nothing comes on without the power."),
  TEXT("A plain white toilet with a black seat. Somebody has scrubbed it since Dale's note came down."), TEXT("A wall basin, one tap for hot that runs cold. A sliver of soap."),
  TEXT("A steel mirror screwed to the tiles. In the dark it holds nothing at all."), TEXT("The extract fan. It runs all night while there is power, and it covers the small sounds."),
  TEXT("RESTROOMS. The fan inside runs all night."),
  TEXT("A plain white toilet with a black seat. Somebody has scrubbed it since Dale's note came down; the rust under the rim stayed."),
  TEXT("A wall basin, one tap for hot that runs cold. The cold one has left a brown line down to the drain."),
  TEXT("The mirror is going black from its edges in. In the dark it holds nothing at all."),
  TEXT("Paper towels, the brown kind. One hangs out of the slot, as somebody left it.") });
 Check(Bad.IsEmpty(), *(FString(TEXT("the words on screen pass the design's word check")) + (Bad.IsEmpty() ? FString() : TEXT(": ") + Bad)));

 // SARO-TOILET-V2 + haze defaults and WalkRects clearance against S47FabFactory's annex generator move zone (bSouth / GenZ)
 {
  const int32 V2Val = CVarToiletV2.GetValueOnGameThread();
  const int32 HazeVal = CVarToiletV2Haze.GetValueOnGameThread();
  const float HazeDens = CVarToiletV2HazeDensity.GetValueOnGameThread();
  const float HazeGlow = CVarToiletV2HazeGlow.GetValueOnGameThread();
  const float HazeStart = CVarToiletV2HazeStart.GetValueOnGameThread();
  const bool bV2Defaults = V2Val == 1 && HazeVal == 1
   && FMath::IsNearlyEqual(HazeDens, .12f, 1e-5f)
   && FMath::IsNearlyEqual(HazeGlow, .03f, 1e-5f)
   && FMath::IsNearlyEqual(HazeStart, 30.f, 1e-5f)
   && HazeStart >= 10.f && HazeDens > 0.f && HazeGlow > 0.f;
  Check(bV2Defaults, *FString::Printf(TEXT("SARO-TOILET-V2 defaults: ToiletV2=%d ToiletV2Haze=%d Density=%.2f Glow=%.2f Start=%.0f"),
   V2Val, HazeVal, HazeDens, HazeGlow, HazeStart));

  // V2 haze sphere (500 cm unit radius * 0.23 scale = 1.15 m) centred inside the restroom
  const double HazeMidX = (RoomX0 + RoomX1) * .5, HazeMidZ = (RoomZ0 + RoomZ1) * .5;
  Check(FMath::IsNearlyEqual(HazeMidX, 3.31, 1e-6) && FMath::IsNearlyEqual(HazeMidZ, 5.84, 1e-6) && InRoom(HazeMidX, HazeMidZ),
   TEXT("SARO-TOILET-V2 haze volume centres inside the restroom under the ceiling tube"));

  // WalkRects and V2 bucket clearance + annex generator move zone (S47FabFactory.cpp lines 174-175, 403-434)
  TArray<FS47Rect> WRZones, WRCols;
  S47SaroToilet::WalkRects(WRZones, WRCols);
  bool bRectsValid = WRZones.Num() >= 2 && WRCols.Num() >= 5;
  for (const FS47Rect& R : WRZones) bRectsValid &= R.MinX < R.MaxX && R.MinZ < R.MaxZ;
  for (const FS47Rect& R : WRCols) bRectsValid &= R.MinX < R.MaxX && R.MinZ < R.MaxZ;

  TArray<FS47Rect> V2Zones, V2Cols;
  V2Zones.Add({ -5.75, 1.75, 4.84, 6.57, TEXT("corridor"), true });
  V2Cols.Add({ .93, 1.77, 6.15, 6.95, TEXT("vending"), true });
  V2Cols.Add({ 1.56, 2.0, 4.8, 5.21, TEXT("corridor:mopBucket"), true });
  AddWalk(V2Zones, V2Cols, ToiletZ, BasinX, true);
  for (FS47Rect& R : V2Zones) if (R.Id == TEXT("saroToilet:threshold")) R.bEnabled = true;
  for (FS47Rect& R : V2Cols) if (R.Id == TEXT("saroToilet:leaf")) R.bEnabled = true;
  const bool bV2PassageOk = PassageBlock(V2Zones, V2Cols, .27, true).IsEmpty() && PassageBlock(V2Zones, V2Cols, .27, false).IsEmpty();
  Check(bRectsValid && bV2PassageOk, TEXT("WalkRects (and V2 mop bucket collider) are well-formed and keep the open doorway passage clear both ways"));

  auto RectOverlaps = [](const FS47Rect& A, const FS47Rect& B)
  {
   return FMath::Min(A.MaxX, B.MaxX) > FMath::Max(A.MinX, B.MinX) + 1e-6
    && FMath::Min(A.MaxZ, B.MaxZ) > FMath::Max(A.MinZ, B.MinZ) + 1e-6;
  };
  constexpr double GenX = 4.3, GenZ0 = 8.4, GenScale = .73;
  const double GenHalfLen = 4.65 * GenScale * .5;
  const bool bSouth = V2Val != 0;
  const double GenZ = bSouth ? GenZ0 + .60 : GenZ0;
  const double PanelZ = bSouth ? 7.45 : 6.3;

  const FS47Rect RestroomOuter{ WallX1, 4.45, 4.80, 7.00, TEXT("annexRestroom"), true };
  const FS47Rect GenPadRect{ GenX - 1.54 * .5, GenX + 1.54 * .5, GenZ - 3.84 * .5, GenZ + 3.84 * .5, TEXT("fabGeneratorPad"), true };
  const FS47Rect GenSetRect{ GenX - 1.27 * GenScale * .5, GenX + 1.27 * GenScale * .5, GenZ - GenHalfLen, GenZ + GenHalfLen, TEXT("genSet"), true };
  const FS47Rect GenWalkRect{ GenX - .48, GenX + .48, GenZ - 1.75, GenZ + 1.75, TEXT("fab:generator"), true };
  const FS47Rect PanelWalkRect{ WallX1, WallX1 + .24, PanelZ - .3, PanelZ + .3, TEXT("fab:panel:generator"), true };

  // Old (V2 == 0) reference boxes would collide with the restroom addition and room
  const FS47Rect OldGenPadRect{ GenX - 1.54 * .5, GenX + 1.54 * .5, GenZ0 - 3.84 * .5, GenZ0 + 3.84 * .5, TEXT("oldGenPad"), true };
  const FS47Rect OldGenSetRect{ GenX - 1.27 * GenScale * .5, GenX + 1.27 * GenScale * .5, GenZ0 - GenHalfLen, GenZ0 + GenHalfLen, TEXT("oldGenSet"), true };
  const FS47Rect OldPanelWalkRect{ WallX1, WallX1 + .24, 6.3 - .3, 6.3 + .3, TEXT("oldPanel"), true };

  bool bClearOfWalkRects = !RectOverlaps(GenPadRect, RestroomOuter) && !RectOverlaps(GenSetRect, RestroomOuter)
   && !RectOverlaps(GenWalkRect, RestroomOuter) && !RectOverlaps(PanelWalkRect, RestroomOuter);
  for (const FS47Rect& R : WRZones)
  {
   bClearOfWalkRects &= !RectOverlaps(GenPadRect, R);
   bClearOfWalkRects &= !RectOverlaps(GenWalkRect, R);
   bClearOfWalkRects &= !RectOverlaps(PanelWalkRect, R);
  }
  for (const FS47Rect& R : V2Cols)
   if (R.Id.StartsWith(TEXT("saroToilet:")))
   {
    bClearOfWalkRects &= !RectOverlaps(GenPadRect, R);
    bClearOfWalkRects &= !RectOverlaps(GenSetRect, R);
    bClearOfWalkRects &= !RectOverlaps(GenWalkRect, R);
    bClearOfWalkRects &= !RectOverlaps(PanelWalkRect, R);
   }
  const bool bLaneClear = GenWalkRect.MinX - PanelWalkRect.MaxX >= 2. * .27;
  const bool bOldCollided = RectOverlaps(OldGenPadRect, RestroomOuter) && RectOverlaps(OldGenSetRect, RestroomOuter) && RectOverlaps(OldPanelWalkRect, WRZones[0]);
  Check(bSouth && bClearOfWalkRects && bLaneClear && bOldCollided,
   *FString::Printf(TEXT("SARO-TOILET-V2 generator move (bSouth=1, GenZ=%.2f, PanelZ=%.2f) clears WalkRects and keeps %.2f m lane (old GenZ0=%.2f collided)"),
    GenZ, PanelZ, GenWalkRect.MinX - PanelWalkRect.MaxX, GenZ0));
 }
 return bOk;
}
}

bool S47SaroToilet::Contains(const US47Main* M, const FVector& P) { return S47SaroToiletLocal::ContainsImpl(M, P); }
bool S47SaroToilet::HiddenNow(const US47Main* M) { return S47SaroToiletLocal::HiddenNowImpl(M); }
bool S47SaroToilet::MusicNear(const US47Main* M) { return S47SaroToiletLocal::MusicNearImpl(M); }
void S47SaroToilet::Update(US47Main* M, double Dt) { S47SaroToiletLocal::UpdateImpl(M, Dt); }
bool S47SaroToilet::SelfTest(TArray<FString>& Lines) { return S47SaroToiletLocal::SelfTestImpl(Lines); }
void S47SaroToilet::WalkRects(TArray<FS47Rect>& Zones, TArray<FS47Rect>& Cols) { S47SaroToiletLocal::AddWalk(Zones, Cols, S47SaroToiletLocal::ToiletZ, S47SaroToiletLocal::BasinX); }
