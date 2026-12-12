#include "S47Blockers.h"
#include "S47Walker.h"
#include "S47Drive.h"
#include "S47Herd.h"
#include "S47Main.h"
#include "S47MesaDinerV2.h"
#include "S47OpenLand.h"
#include "S47PlaylogFixes.h"
#include "S47SaroClip.h"
#include "S47StreetLamps.h"
#include "S47Three.h"
#include "S47TownLayer.h"
#include "S47TownSites.h"
#include "S47Web.h"
#include "S47World.h"
#include "CollisionQueryParams.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Actor.h"
#include "StaticMeshResources.h"

namespace S47Blockers
{
namespace
{
 constexpr double BigSize = 4, Fine = 2;
 struct FDrawn { FBox Box; bool bBig = false; FString Name; };
 // A standing face of a big mesh (a wall, a fence, a post): its corners in three metres. Flat ground never stands.
 struct FFace { FVector3f A, B, C; int32 NameIdx = INDEX_NONE; };
 bool IsUsableBlocker(const FBlocker& Bk)
 {
  return FMath::IsFinite(Bk.MinX) && FMath::IsFinite(Bk.MaxX) && FMath::IsFinite(Bk.MinZ) && FMath::IsFinite(Bk.MaxZ)
   && Bk.MinX <= Bk.MaxX && Bk.MinZ <= Bk.MaxZ
   && FMath::Abs(Bk.MinX) <= 1e5 && FMath::Abs(Bk.MaxX) <= 1e5 && FMath::Abs(Bk.MinZ) <= 1e5 && FMath::Abs(Bk.MaxZ) <= 1e5;
 }
 // Use the render index view only while a matching CPU buffer is retained.
 FIndexArrayView Indices(UStaticMesh* Mesh, int32 NV, bool bExact)
 {
  const FStaticMeshRenderData* RD = Mesh->GetRenderData();
  if (bExact && RD && RD->LODResources.Num() && RD->LODResources[0].IndexBuffer.GetIndexDataSize() && RD->LODResources[0].IndexBuffer.GetNumIndices() && RD->LODResources[0].VertexBuffers.PositionVertexBuffer.GetNumVertices() == uint32(NV))
   return RD->LODResources[0].IndexBuffer.GetArrayView();
  return {};
 }
 // The triangle's shadow on the ground meets the square (separating axes: the square's two, the triangle's three).
 bool Meets(const FVector2D T[3], const FBox2D& Sq)
 {
  const FVector2D C[4] = { Sq.Min, { Sq.Max.X, Sq.Min.Y }, Sq.Max, { Sq.Min.X, Sq.Max.Y } };
  const auto Apart = [&](const FVector2D& Axis)
  {
   double A0 = 1e18, A1 = -1e18, B0 = 1e18, B1 = -1e18;
   for (int32 I = 0; I < 3; ++I) { const double D = FVector2D::DotProduct(T[I], Axis); A0 = FMath::Min(A0, D); A1 = FMath::Max(A1, D); }
   for (int32 I = 0; I < 4; ++I) { const double D = FVector2D::DotProduct(C[I], Axis); B0 = FMath::Min(B0, D); B1 = FMath::Max(B1, D); }
   return A1 < B0 || B1 < A0;
  };
  if (Apart({ 1, 0 }) || Apart({ 0, 1 })) return false;
  for (int32 I = 0; I < 3; ++I) { const FVector2D E = T[(I + 1) % 3] - T[I]; if (!E.IsNearlyZero() && Apart({ -E.Y, E.X })) return false; }
  return true;
 }
 FIntPoint CellOf(double X, double Z, double Size) { return FIntPoint(FMath::FloorToInt(X / Size), FMath::FloorToInt(Z / Size)); }
 // BLOCKERS-20261109: boxes that stand for something drawn which this measure cannot see from where it is taken. SARO's records room:
 // the room's furniture is drawn only while one is near it, and the measure stands in the yard; each box is the web export's own,
 // made by the code that builds the piece (web/src/world/Annex.ts, dressing.ts). Matched by the box itself: the list's indices move.
 struct FKnown { const TCHAR* Area; double MinX, MaxX, MinZ, MaxZ; const TCHAR* What; };
 const FKnown Known[] = {
  { TEXT("saro"), -5.27, -3.65, 9.84, 10.5, TEXT("records room: the three filing cabinets on the south wall (Annex.ts records room)") },
  { TEXT("saro"), -3.32, -1.38, 10.1, 10.5, TEXT("records room: the low bookcase with binders (Annex.ts)") },
  { TEXT("saro"), -1.8, -1.0, 7.5, 8.4, TEXT("records room: the card index cabinet on the east wall (Annex.ts)") },
  { TEXT("saro"), -3.9, -3.4, 9.05, 9.7, TEXT("records room: the folding chair at the table (Annex.ts)") },
  { TEXT("saro"), -4.7, -4.22, 9.48, 9.86, TEXT("records room: the middle cabinet's open drawer (dressing.ts)") },
 };
 const FKnown* KnownOf(const FString& Walk, const FBlocker& B)
 {
  for (const FKnown& K : Known)
   if (Walk == K.Area && FMath::Abs(B.MinX - K.MinX) < .02 && FMath::Abs(B.MaxX - K.MaxX) < .02 && FMath::Abs(B.MinZ - K.MinZ) < .02 && FMath::Abs(B.MaxZ - K.MaxZ) < .02) return &K;
  return nullptr;
 }
 // BLOCKERS-20261109: the others that are known by what they are rather than by their box. A cow's circle in the truck's list is
 // her own (S47Herd: it goes with her, within a step) and round for a long animal, so its edge by her flanks shows bare. A fence
 // line of the open land from SARO's z 100 south (the highway's and the pasture's) is stepped through in Freeform's open land
 // (US47World::OnLand), so it holds no one there. Empty: not known.
 FString KnownWhat(US47Main* M, const FString& Area, const FBlocker& B)
 {
  if (B.Kind == TEXT("drive") && B.bCircle && FMath::Abs((B.MaxX - B.MinX) * .5 - S47Herd::COW_R) < .001 && M->TownLayer)
  {
   const double X = (B.MinX + B.MaxX) * .5, Z = (B.MinZ + B.MaxZ) * .5;
   for (const TSharedPtr<FS47Herd>& H : M->TownLayer->Herds)
    if (H) for (int32 I = 0; I < H->Count(); ++I)
    {
     FVector At;
     if (H->CowAt(I, At) && FMath::Abs(At.X - X) < .01 && FMath::Abs(At.Z - Z) < .01)
      return FString::Printf(TEXT("cow %d's circle in the truck's list (%s herd, S47Herd COW_R %.2f m), where she is"), I, *H->Area, S47Herd::COW_R);
    }
  }
  // MAINST-BLOCKERS-20261126: the old diner's drive boxes (the back strip, two posts) that the export's drive list still holds inside V2's
  // footprint (the same frame that gives today's unnamed walk boxes way, S47MesaDinerV2::Apply). A truck cannot get in past V2's drawn
  // walls, and the bare edge is the one inside the shell, in the kitchen; the box stays as it is (its outer face is the drawn back wall).
  if (B.Kind == TEXT("drive") && Area == TEXT("diner"))
  {
   const FVector Dn = S47MesaDinerV2::RootOrigin();
   if (B.MinX >= Dn.X - 8.05 && B.MaxX <= Dn.X + 2.05 && B.MinZ >= Dn.Z - 9.05 && B.MaxZ <= Dn.Z + 9.05)
    return TEXT("the old diner's drive box inside Mesa Diner V2's footprint: its bare edge is the one inside the drawn shell (nothing outside it)");
  }
  if (B.Kind == TEXT("land") && Area == TEXT("saro") && S47OpenLand::Live()
   && ((B.MinZ >= 100 && (B.MinX == B.MaxX || B.MinZ == B.MaxZ))
    || (S47PlaylogFix::SiteFenceOpen() && S47PlaylogFix::IsRanchFenceBox(B.MinX, B.MaxX, B.MinZ, B.MaxZ))))
   return TEXT("a fence line of MakeLands' Out, stepped through in Freeform's open land (US47World::OnLand); Story's fence (roadProps.ts) holds there");
  // The records room's own dressing (S47RecordsDressing: the clerk's desk, the cartons on the floor and the flat cartons) puts its
  // boxes in SARO's walk list by its own names, records:..., and draws its pieces as children of annex.interior, so they are hidden
  // while the measure stands in the yard, as the Known boxes above are (sweep of 9 November: three of the "5 invisible blockers").
  // Known only while the room is hidden and only where one of its drawn pieces, hidden or not, stands within the blocker's box.
  if (B.Kind == TEXT("walk") && Area == TEXT("saro") && B.Id.StartsWith(TEXT("records:")) && M->Web && !M->Web->Obj(TEXT("annex.interior")).Shown())
  {
   const FBox2D Box(FVector2D(B.MinX - .05, B.MinZ - .05), FVector2D(B.MaxX + .05, B.MaxZ + .05));
   for (int32 K = 0; K < M->Web->PartCount(); ++K)
   {
    const FS47WebNode* N = M->Web->Node(K);
    const UStaticMeshComponent* C = N ? Cast<UStaticMeshComponent>(N->Comp.Get()) : nullptr;
    if (!C || !C->GetStaticMesh() || !N->Name.StartsWith(TEXT("records:"))) continue;
    const FBox U = C->Bounds.GetBox();
    const FVector A = S47Three::ToThree(U.Min), Z = S47Three::ToThree(U.Max);
    const FBox2D Drawn(FVector2D(FMath::Min(A.X, Z.X), FMath::Min(A.Z, Z.Z)), FVector2D(FMath::Max(A.X, Z.X), FMath::Max(A.Z, Z.Z)));
    if (Drawn.Intersect(Box))
     return FString::Printf(TEXT("records room: %s (S47RecordsDressing), drawn with the room's inside, hidden from the yard"), *N->Name);
   }
  }
  return FString();
 }
 // Whether a point of a blocker's edge has others of its kind all round it (5 cm each way): inside them, where nothing walks or drives
 // into it (the strips a big rock is held by, S47RouteNature, meet along their sides).
 bool Inside(const TArray<FBlocker>& All, const FBlocker& Self, const FVector2D& P)
 {
  constexpr double E = .05;
  const FVector2D Round[] = { { E, 0 }, { -E, 0 }, { 0, E }, { 0, -E }, { E, E }, { E, -E }, { -E, E }, { -E, -E } };
  for (const FVector2D& D : Round)
  {
   const FVector2D Q = P + D;
   bool bIn = false;
   for (const FBlocker& O : All)
   {
    if (O.Kind != Self.Kind) continue;
    if (O.bCircle)
    {
     const double R = (O.MaxX - O.MinX) * .5;
     bIn = FVector2D::DistSquared(Q, FVector2D((O.MinX + O.MaxX) * .5, (O.MinZ + O.MaxZ) * .5)) <= R * R;
    }
    else bIn = Q.X >= O.MinX && Q.X <= O.MaxX && Q.Y >= O.MinZ && Q.Y <= O.MaxZ;
    if (bIn) break;
   }
   if (!bIn) return false;
  }
  return true;
 }
 // BLOCKERS-20261109 (temp:*): a turned M4 site is held by strips across x (S47TownSites::Footprint, StripM 1.5 m), a staircase round the
 // turned box that stands out of its real walls by up to one strip. The walker is held by that approximation on purpose, so a temp: box of
 // a site that does not stand square is measured one strip wider. Square sites (and the school's model walls) keep the plain pad.
 double TempStrip(const FBlocker& B)
 {
  TArray<FString> Part;
  if (B.Kind != TEXT("walk") || !B.Id.StartsWith(TEXT("temp:"))) return 0;
  B.Id.ParseIntoArray(Part, TEXT(":"));
  if (Part.Num() < 3) return 0;
  for (const S47TownSites::FSite& Site : S47TownSites::Sites())
  {
   if (Site.Id != Part[1]) continue;
   // temp:<site>:<part>:<k> is a part's strip; its turn is the site's and its own (the walls and the dress take the site's)
   if (Part[2].IsNumeric() && Site.Parts.IsValidIndex(FCString::Atoi(*Part[2]))) return S47TownSites::FootprintStrip(Site, Site.Parts[FCString::Atoi(*Part[2])]);
   S47TownSites::FPart None; return S47TownSites::FootprintStrip(Site, None);
  }
  return 0;
 }
 double DistSqPointSeg2D(const FVector2D& Pt, const FVector2D& S0, const FVector2D& S1)
 {
  const FVector2D D = S1 - S0;
  const double LenSq = D.SizeSquared();
  if (LenSq <= 1e-12) return FVector2D::DistSquared(Pt, S0);
  const double U = FMath::Clamp(FVector2D::DotProduct(Pt - S0, D) / LenSq, 0.0, 1.0);
  return FVector2D::DistSquared(Pt, S0 + D * U);
 }
 double GapFaceToBlocker(const FFace& Face, const FBlocker& Bk)
 {
  const double TriMinX = FMath::Min3(Face.A.X, Face.B.X, Face.C.X), TriMaxX = FMath::Max3(Face.A.X, Face.B.X, Face.C.X);
  const double TriMinZ = FMath::Min3(Face.A.Z, Face.B.Z, Face.C.Z), TriMaxZ = FMath::Max3(Face.A.Z, Face.B.Z, Face.C.Z);
  const double BoundDx = FMath::Max3(TriMinX - Bk.MaxX, Bk.MinX - TriMaxX, 0.0);
  const double BoundDz = FMath::Max3(TriMinZ - Bk.MaxZ, Bk.MinZ - TriMaxZ, 0.0);
  const FVector2D T2[3] = { { Face.A.X, Face.A.Z }, { Face.B.X, Face.B.Z }, { Face.C.X, Face.C.Z } };
  const FBox2D Sq(FVector2D(Bk.MinX, Bk.MinZ), FVector2D(Bk.MaxX, Bk.MaxZ));
  if (BoundDx == 0.0 && BoundDz == 0.0 && Meets(T2, Sq)) return 0.0;
  double BestSq = 1e36;
  for (int32 K = 0; K < 3; ++K)
  {
   const double Dx = FMath::Max3(T2[K].X - Bk.MaxX, Bk.MinX - T2[K].X, 0.0);
   const double Dz = FMath::Max3(T2[K].Y - Bk.MaxZ, Bk.MinZ - T2[K].Y, 0.0);
   BestSq = FMath::Min(BestSq, Dx * Dx + Dz * Dz);
  }
  const FVector2D Corners[4] = { Sq.Min, { Sq.Max.X, Sq.Min.Y }, Sq.Max, { Sq.Min.X, Sq.Max.Y } };
  for (int32 K = 0; K < 4; ++K)
   for (int32 E = 0; E < 3; ++E)
    BestSq = FMath::Min(BestSq, DistSqPointSeg2D(Corners[K], T2[E], T2[(E + 1) % 3]));
  return FMath::Sqrt(BestSq);
 }
 // Only cells touched by actual test squares are indexed. Huge meshes visit the
 // sparse keys, never a world-sized rectangle. Bounds include the full slack.
 struct FProbeCell
 {
  FBox2D Need{ForceInit};
  TArray<int32> Boxes, Triangles;
 };
 struct FProbeGrid
 {
  TMap<FIntPoint, FProbeCell> Cells;
  FBox2D Bounds{ForceInit};
  void Add(const FBox2D& Sq)
  {
   Bounds += Sq;
   const FIntPoint A = CellOf(Sq.Min.X, Sq.Min.Y, Fine), B = CellOf(Sq.Max.X, Sq.Max.Y, Fine);
   for (int32 X = A.X; X <= B.X; ++X) for (int32 Z = A.Y; Z <= B.Y; ++Z)
    Cells.FindOrAdd(FIntPoint(X,Z)).Need += Sq;
  }
  template<class T> bool Visit(const FBox2D& Box, T Fn)
  {
   if (Cells.IsEmpty() || !Bounds.Intersect(Box)) return false;
   const FIntPoint A = CellOf(Box.Min.X, Box.Min.Y, Fine), B = CellOf(Box.Max.X, Box.Max.Y, Fine);
   if ((int64(B.X) - A.X + 1) * (int64(B.Y) - A.Y + 1) > Cells.Num())
   {
    for (auto& Pair : Cells)
     if (Pair.Value.Need.Intersect(Box) && Fn(Pair.Value)) return true;
   }
   else
   {
    for (int32 X = A.X; X <= B.X; ++X) for (int32 Z = A.Y; Z <= B.Y; ++Z)
     if (auto* Bin = Cells.Find(FIntPoint(X,Z)); Bin && Bin->Need.Intersect(Box) && Fn(*Bin)) return true;
   }
   return false;
  }
 };
 // Reports need the nearest thing even outside the probe grid. Stream this
 // separate search only for actual findings, preserving boxes before faces on ties.
 struct FNearest
 {
  double Best = 1e18;
  FString Name;
  bool bFace = false;
  double GapSq(const FBox2D& Box, const FBlocker& B) const
  {
   const double Dx = FMath::Max3(Box.Min.X - B.MaxX, B.MinX - Box.Max.X, 0.0);
   const double Dz = FMath::Max3(Box.Min.Y - B.MaxZ, B.MinZ - Box.Max.Y, 0.0);
   return Dx * Dx + Dz * Dz;
  }
  void Box(const FBox& D, const FString& Label, const FBlocker& B)
  {
   if (D.Max.Y - D.Min.Y < .15) return;
   const double Gap = FMath::Sqrt(GapSq(FBox2D({D.Min.X,D.Min.Z},{D.Max.X,D.Max.Z}), B));
   if (Gap < Best || (bFace && Gap == Best)) { Best = Gap; Name = Label; bFace = false; }
  }
  void Face(const FFace& F, const FBox2D& Bounds, const FString& Label, const FBlocker& B)
  {
   if (GapSq(Bounds, B) >= Best * Best) return;
   const double Gap = GapFaceToBlocker(F, B);
   if (Gap < Best) { Best = Gap; Name = Label; bFace = true; }
  }
  FString Describe() const
  {
   return Name.IsEmpty() ? FString(TEXT("nothing drawn near")) : FString::Printf(TEXT("nearest drawn: %s, %.1f m off"), *Name, Best);
  }
 };
 FBox2D FaceBounds(const FFace& F)
 {
  return FBox2D({FMath::Min3(F.A.X,F.B.X,F.C.X), FMath::Min3(F.A.Z,F.B.Z,F.C.Z)},
                {FMath::Max3(F.A.X,F.B.X,F.C.X), FMath::Max3(F.A.Z,F.B.Z,F.C.Z)});
 }
 FString NearestDrawn(const TArray<FDrawn>& Things, const TArray<FFace>& Faces, const TArray<FString>& FaceNames, const FBlocker& B)
 {
  FNearest Result;
  for (const FDrawn& D : Things) Result.Box(D.Box, D.Name, B);
  for (const FFace& F : Faces) if (FaceNames.IsValidIndex(F.NameIdx)) Result.Face(F, FaceBounds(F), FaceNames[F.NameIdx], B);
  return Result.Describe();
 }
 // A walk area's name for the area the player is in, and its drive leg's.
 FString WalkOf(const FString& Area) { return Area == TEXT("diner") ? FString(TEXT("road")) : Area; }
}

TArray<FBlocker> Run(US47Main* M, double Pad, TArray<FString>& Lines, TArray<FBlocker>* Measured)
{
 if (Measured) Measured->Reset();
 S47SaroClip::Forget();
 constexpr double MeasureReach = 200; // metres from the player: what is drawn round one
 TArray<FBlocker> Out;
 if (!M || !M->Web || !M->World || !M->Web->GetWorld()) { Lines.Add(TEXT("no world")); return Out; }
 AS47Web* W = M->Web;
 UWorld* World = W->GetWorld();
 const FString Area = W->Area(), Walk = WalkOf(Area);
 // ---- the blockers ----
 TArray<FBlocker> All;
 int32 NWalk = 0, NDrive = 0, NLand = 0;
 // (critic round 4: a walk box with no Id was listed as «walk  (…)» and could not be traced: its place in the list stands in)
 {
  const TArray<FS47Rect>& Walks = W->CollidersMutable(Walk);
  for (int32 I = 0; I < Walks.Num(); ++I)
  {
   const FS47Rect& R = Walks[I];
   if (!R.bEnabled) continue;
   const FBlocker Bk{ TEXT("walk"), R.Id.IsEmpty() ? FString::Printf(TEXT("%s#walk%d"), *Walk, I) : R.Id, R.MinX, R.MaxX, R.MinZ, R.MaxZ, false };
   if (!IsUsableBlocker(Bk)) continue; // retired, parked far off (ParkAt) or non-finite
   All.Add(Bk);
   ++NWalk;
  }
 }
 if (IS47DriveArea* Leg = M->World->LegArea(Walk))
  for (int32 I = 0; I < Leg->Obstacles.Num(); ++I)
  {
   const FS47Obstacle& O = Leg->Obstacles[I];
   FBlocker Bk; Bk.Kind = TEXT("drive"); Bk.Id = FString::Printf(TEXT("%s#%d"), *Walk, I); Bk.bCircle = O.bCircle;
   if (O.bCircle) { Bk.MinX = O.X - O.R; Bk.MaxX = O.X + O.R; Bk.MinZ = O.Z - O.R; Bk.MaxZ = O.Z + O.R; }
   else { Bk.MinX = O.MinX; Bk.MaxX = O.MaxX; Bk.MinZ = O.MinZ; Bk.MaxZ = O.MaxZ; }
   if (!IsUsableBlocker(Bk)) continue; // retired, parked far off
   // the same box as a walk collider (Freeform copies them over): once is enough
   bool bSame = false;
   for (const FBlocker& A : All) if (A.Kind == TEXT("walk") && FMath::Abs(A.MinX - Bk.MinX) < .01 && FMath::Abs(A.MaxX - Bk.MaxX) < .01 && FMath::Abs(A.MinZ - Bk.MinZ) < .01 && FMath::Abs(A.MaxZ - Bk.MaxZ) < .01) { bSame = true; break; }
   if (!bSame) { All.Add(Bk); ++NDrive; }
  }
 if (const TArray<FS47Box2>* Land = M->World->LandOut(Area))
  for (int32 I = 0; I < Land->Num(); ++I)
  {
   const FS47Box2& Bx = (*Land)[I];
   const FBlocker Bk{ TEXT("land"), FString::Printf(TEXT("%s#%d"), *Area, I), Bx.MinX, Bx.MaxX, Bx.MinZ, Bx.MaxZ, false };
   if (!IsUsableBlocker(Bk)) continue;
   All.Add(Bk);
   ++NLand;
  }
 // ---- each against what is drawn ----
 int32 Away = 0, Seen = 0;
 TArray<FString> KnownLines, ByBoxLines;
 struct FMeasure { const FBlocker* Bk; double Slack; TArray<FVector2D> Edge; };
 TArray<FMeasure> Measures;
 FProbeGrid Grid;
 FCollisionQueryParams Q(SCENE_QUERY_STAT(S47Blockers), true);
 for (const FBlocker& Bk : All)
 {
  const FBox2D Rect(FVector2D(Bk.MinX - Pad, Bk.MinZ - Pad), FVector2D(Bk.MaxX + Pad, Bk.MaxZ + Pad));
  const FVector2D Mid = Rect.GetCenter();
  // (critic round 4: boxes 1.6-2 km off on Main Street were judged from the substation, where little of the town is drawn)
  if (M->Player && FVector2D::Distance(Mid, FVector2D(M->Player->Pos.X, M->Player->Pos.Z)) > MeasureReach) { ++Away; continue; }
  // The ground (or roof) under its middle: the first visible thing straight down. None: another place's, out of sight now.
  FHitResult Hit; bool bGround = false;
  FCollisionQueryParams Each = Q;
  for (int32 Try = 0; Try < 8; ++Try)
  {
   if (!World->LineTraceSingleByChannel(Hit, S47Three::ToUE(Mid.X, 400, Mid.Y), S47Three::ToUE(Mid.X, -400, Mid.Y), ECC_Visibility, Each)) break;
   UPrimitiveComponent* P = Hit.GetComponent();
   if (P && P->IsVisible() && !P->bHiddenInGame && (!P->GetOwner() || !P->GetOwner()->IsHidden())) { bGround = true; break; }
   Each.AddIgnoredComponent(P);
  }
  if (!bGround) { ++Away; continue; }
  ++Seen;
  const double Slack = Pad + TempStrip(Bk);
  // Round its edge every half metre (the edge is what one walks or drives into): the share with nothing drawn by it.
  TArray<FVector2D> Edge;
  if (Bk.bCircle)
  {
   const double R = (Bk.MaxX - Bk.MinX) / 2;
   const int32 N = FMath::Max(6, FMath::CeilToInt(2 * PI * R / .5));
   for (int32 I = 0; I < N; ++I) Edge.Add(FVector2D(Mid.X + R * FMath::Cos(2 * PI * I / N), Mid.Y + R * FMath::Sin(2 * PI * I / N)));
  }
  else
  {
   const FVector2D C[] = { { Bk.MinX, Bk.MinZ }, { Bk.MaxX, Bk.MinZ }, { Bk.MaxX, Bk.MaxZ }, { Bk.MinX, Bk.MaxZ } };
   for (int32 S = 0; S < 4; ++S)
   {
    const FVector2D A = C[S], B = C[(S + 1) % 4];
    const int32 N = FMath::Max(2, FMath::CeilToInt(FVector2D::Distance(A, B) / .5));
    for (int32 I = 0; I < N; ++I) Edge.Add(A + (B - A) * (double(I) / N));
   }
  }
  for (const FVector2D& P : Edge)
   Grid.Add(FBox2D({P.X-Slack,P.Y-Slack}, {P.X+Slack,P.Y+Slack}));
  Measures.Add({ &Bk, Slack, MoveTemp(Edge) });
 }
 // All remains intact: even unmeasured neighbours count for Inside.
 TArray<FDrawn> Drawn;
 TArray<FFace> Faces;
 TArray<FNearest> Nearest;
 TArray<FString> MeshLines;
 int32 Big = 0, Unread = 0;
 auto Scan = [&](bool bReport)
 {
  // Share positions and the read-only index view across instances, retaining just one mesh.
  UStaticMesh* Cached = nullptr;
  TConstArrayView<FVector3f> Positions;
  FIndexArrayView Ix;
  for (TActorIterator<AActor> It(World); It; ++It)
  {
   if (It->IsHidden()) continue;
   TArray<UStaticMeshComponent*> Comps;
   It->GetComponents<UStaticMeshComponent>(Comps);
   for (UStaticMeshComponent* C : Comps)
   {
    UStaticMesh* Mesh = C ? C->GetStaticMesh() : nullptr;
    if (!Mesh || !C->IsRegistered() || !C->IsVisible() || C->bHiddenInGame || !C->bRenderInMainPass) continue;
    TConstArrayView<FVector3f> CutPos;
    TConstArrayView<uint32> CutIx;
    const bool bCut = S47StreetLamps::CutTriangles(Mesh, CutPos, CutIx);
    const FBox Local = Mesh->GetBoundingBox();
    UInstancedStaticMeshComponent* Instances = Cast<UInstancedStaticMeshComponent>(C);
    const int32 Count = Instances ? Instances->GetInstanceCount() : 1;
    FString Label;
    for (int32 J = 0; J < Count; ++J)
    {
     FTransform T;
     if (!Instances) T = C->GetComponentTransform();
     else if (!Instances->GetInstanceTransform(J, T, true) || !(T.GetScale3D().GetMin() > .01)) continue;
     const FBox U = Local.TransformBy(T);
     FBox Three(ForceInit); Three += S47Three::ToThree(U.Min); Three += S47Three::ToThree(U.Max);
     const bool bBig = bCut || Three.GetSize().X > BigSize || Three.GetSize().Z > BigSize;
     const FBox2D Box({Three.Min.X,Three.Min.Z}, {Three.Max.X,Three.Max.Z});
     // Face coordinates are floats. Include outward rounding at the cell edge.
     const FBox2D Reach = bBig ? Box.ExpandBy(.02) : Box;
     if (bReport)
     {
      bool bNear = false;
      for (int32 I = 0; I < Out.Num(); ++I)
       if (Nearest[I].GapSq(Reach, Out[I]) <= Nearest[I].Best * Nearest[I].Best) { bNear = true; break; }
      if (!bNear) continue;
     }
     else if (!Grid.Visit(Reach, [](FProbeCell&) { return true; })) continue;
     if (bBig)
     {
      if (!bReport) ++Big;
      if (Cached != Mesh)
      {
       S47SaroClip::Forget();
       Cached = Mesh;
       if (bCut)
       {
        Positions = CutPos;
        Ix = FIndexArrayView(CutIx.GetData(), CutIx.Num(), true);
        if (!bReport) MeshLines.Add(FString::Printf(TEXT("  blocker cut %s on %s: %d retained triangles"),
         *Mesh->GetPathName(), *C->GetPathName(), CutIx.Num() / 3));
       }
       else
       {
        bool bExact = false;
        Positions = S47SaroClip::Vertices(Mesh, bExact);
        Ix = Indices(Mesh, Positions.Num(), bExact);
       }
      }
      // A fully cut batch still has its original bounds. It covers no edge and cannot be nearest.
      if (bCut && !Ix.Num()) continue;
     }
     if (bReport && Label.IsEmpty()) Label = C->GetName();
     if (!bBig || !Ix.Num())
     {
      if (bReport)
      {
       for (int32 I = 0; I < Out.Num(); ++I) Nearest[I].Box(Three, Label, Out[I]);
       continue;
      }
      const int32 Index = Drawn.Add({ Three, bBig, FString() });
      if (bBig && Unread < 8) MeshLines.Add(FString::Printf(TEXT("  unread blocker mesh %s on %s"), *Mesh->GetPathName(), *C->GetPathName()));
      Unread += bBig;
      Grid.Visit(Box, [Index](FProbeCell& Bin) { Bin.Boxes.Add(Index); return false; });
      continue;
     }
     const auto& V = Positions;
     for (int32 K = 0; K + 2 < Ix.Num(); K += 3)
     {
      if (FMath::Max3(Ix[K], Ix[K + 1], Ix[K + 2]) >= uint32(V.Num())) break;
      FFace F;
      F.A = FVector3f(S47Three::ToThree(T.TransformPosition(FVector(V[Ix[K]]))));
      F.B = FVector3f(S47Three::ToThree(T.TransformPosition(FVector(V[Ix[K + 1]]))));
      F.C = FVector3f(S47Three::ToThree(T.TransformPosition(FVector(V[Ix[K + 2]]))));
      const FVector3f N = FVector3f::CrossProduct(F.B - F.A, F.C - F.A);
      const float Len = N.Size();
      if (Len < 1e-8f || FMath::Abs(N.Y) / Len > .7f) continue; // flat: ground, a floor, a roof's top
      const FBox2D Bounds = FaceBounds(F);
      if (bReport)
      {
       for (int32 I = 0; I < Out.Num(); ++I) Nearest[I].Face(F, Bounds, Label, Out[I]);
       continue;
      }
      if (!Grid.Bounds.Intersect(Bounds)) continue;
      // Apply the original backdrop rule to the full face BEFORE restricting its grid.
      const FIntPoint A = CellOf(Bounds.Min.X, Bounds.Min.Y, Fine), B = CellOf(Bounds.Max.X, Bounds.Max.Y, Fine);
      if ((int64(B.X)-A.X+1) * (int64(B.Y)-A.Y+1) > 400) continue;
      int32 Index = INDEX_NONE;
      Grid.Visit(Bounds, [&](FProbeCell& Bin)
      {
       if (Index == INDEX_NONE) Index = Faces.Add(F);
       Bin.Triangles.Add(Index);
       return false;
      });
     }
    }
   }
  }
  S47SaroClip::Forget();
 };
 if (!Measures.IsEmpty()) Scan(false);
 TMap<int32, bool> StrungOf;
 for (const FMeasure& Measure : Measures)
 {
  const FBlocker& Bk = *Measure.Bk;
  const double Slack = Measure.Slack;
  const auto& Edge = Measure.Edge;
  // LOOKS-M6-20261125: a thin flat thing (under 0.15 m high, under 5 cm across in plan) with nothing under it within 0.1 m is a wire,
  // a strand or a rail held up in the air (the cemetery's wire fence: three 1 cm strands at 0.30, 0.62 and 0.94 m, the middle one
  // its walk box), drawn and seen, not a decal on the ground. Asked once for each such thing, only when it is the one by a point.
  const auto Strung = [&](int32 I) -> bool
  {
   if (const bool* Was = StrungOf.Find(I)) return *Was;
   const FBox& D = Drawn[I].Box;
   bool bStrung = false;
   if (FMath::Min(D.Max.X - D.Min.X, D.Max.Z - D.Min.Z) < .05)
   {
    const FVector C = D.GetCenter();
    FHitResult Under;
    bStrung = !World->LineTraceSingleByChannel(Under, S47Three::ToUE(C.X, D.Min.Y - .005, C.Z), S47Three::ToUE(C.X, D.Min.Y - .1, C.Z), ECC_Visibility, Q);
   }
   StrungOf.Add(I, bStrung);
   return bStrung;
  };
  // Whatever is drawn standing within Pad of a point: a small thing taller than a decal, or a standing face of a big mesh.
  // 0: nothing; 1: drawn; 2 (LOOKS-M6-20261125): only the whole box of a big mesh whose triangles could not be read stands there
  const auto DrawnAt = [&](double PX, double PZ) -> int32
  {
   const FBox2D Sq(FVector2D(PX - Slack, PZ - Slack), FVector2D(PX + Slack, PZ + Slack));
   bool bByBox = false;
   const FIntPoint GA = CellOf(Sq.Min.X, Sq.Min.Y, Fine), GB = CellOf(Sq.Max.X, Sq.Max.Y, Fine);
   for (int32 GX = GA.X; GX <= GB.X; ++GX) for (int32 GZ = GA.Y; GZ <= GB.Y; ++GZ)
    if (const auto* In = Grid.Cells.Find(FIntPoint(GX, GZ)))
     for (const int32 I : In->Boxes)
     {
      const FBox& D = Drawn[I].Box;
      if (D.Max.X < Sq.Min.X || D.Min.X > Sq.Max.X || D.Max.Z < Sq.Min.Y || D.Min.Z > Sq.Max.Y) continue;
      if (D.Max.Y - D.Min.Y < .15 && !Strung(I)) continue; // a decal or a flat patch on the ground
      if (Drawn[I].bBig) { bByBox = true; continue; }
      return 1;
     }
   const FIntPoint A = CellOf(Sq.Min.X, Sq.Min.Y, Fine), B = CellOf(Sq.Max.X, Sq.Max.Y, Fine);
   for (int32 X = A.X; X <= B.X; ++X) for (int32 Z = A.Y; Z <= B.Y; ++Z)
    if (const auto* In = Grid.Cells.Find(FIntPoint(X, Z)))
     for (const int32 I : In->Triangles)
     {
      const FFace& F = Faces[I];
      const FVector2D T2[3] = { { F.A.X, F.A.Z }, { F.B.X, F.B.Z }, { F.C.X, F.C.Z } };
      if (Meets(T2, Sq)) return 1;
     }
   return bByBox ? 2 : 0;
  };
  int32 Bare = 0, ByBox = 0, Open = Edge.Num();
  FBox2D BareBox(ForceInit);
  // (BLOCKERS-20261109: a point inside others of its kind is no edge one meets, and does not count)
  for (const FVector2D& P : Edge)
  {
   const int32 By = DrawnAt(P.X, P.Y);
   if (By == 1) continue;
   if (Inside(All, Bk, P)) { --Open; continue; }
   if (By == 2) ++ByBox; else { ++Bare; BareBox += P; }
  }
  if (Measured && Open > 0 && ByBox == 0 && Bare * 4 <= Open) Measured->Add(Bk);
  // LOOKS-M6-20261125: passed only because a big mesh's whole box stands for what it draws (a package: no CPU data for its triangles);
  // the editor reads the same mesh face by face. Said, so a pass here is not taken for a measure (the editor run decides these).
  if (Open > 0 && Bare * 4 <= Open && (Bare + ByBox) * 4 > Open)
   ByBoxLines.Add(FString::Printf(TEXT("  not measured here: %s %s (%d%% of its edge only by a big mesh's whole box, its triangles unread)"), *Bk.Kind, *Bk.Id, ByBox * 100 / Open));
  if (Open > 0 && Bare * 4 > Open)
  {
   if (const FKnown* K = KnownOf(Walk, Bk))
   {
    KnownLines.Add(FString::Printf(TEXT("  known: %s %s (%d%% bare here): %s"), *Bk.Kind, *Bk.Id, Bare * 100 / Open, K->What));
    continue;
   }
   if (const FString What = KnownWhat(M, Area, Bk); !What.IsEmpty())
   {
    KnownLines.Add(FString::Printf(TEXT("  known: %s %s (%d%% bare here): %s"), *Bk.Kind, *Bk.Id, Bare * 100 / Open, *What));
    continue;
   }
   FBlocker Found = Bk;
   Found.Id += FString::Printf(TEXT(" (%d%% of its edge bare, at x %.2f..%.2f z %.2f..%.2f; "), Bare * 100 / Open, BareBox.Min.X, BareBox.Max.X, BareBox.Min.Y, BareBox.Max.Y);
   Out.Add(Found);
  }
 }
 const int32 Small = Drawn.Num() - Unread;
 if (!Out.IsEmpty())
 {
  Faces.Empty(); Drawn.Empty(); Grid.Cells.Empty();
  Nearest.SetNum(Out.Num());
  Scan(true);
  for (int32 I = 0; I < Out.Num(); ++I) Out[I].Id += Nearest[I].Describe() + TEXT(")");
 }
 Out.Sort([](const FBlocker& A, const FBlocker& B) { return (A.MaxX - A.MinX) * (A.MaxZ - A.MinZ) > (B.MaxX - B.MinX) * (B.MaxZ - B.MinZ); });
 Lines.Add(FString::Printf(TEXT("Blockers in %s (walk %s): %d walk, %d drive, %d land; %d here, %d with no visible ground under them (other places); %d with nothing drawn within %.2f m, %d more known to stand for something drawn (%d small things, %d big meshes read)%s"),
  *Area, *Walk, NWalk, NDrive, NLand, Seen, Away, Out.Num(), Pad, KnownLines.Num(), Small, Big,
  Unread ? *FString::Printf(TEXT("; INFO %d big meshes only by their whole box (triangles unread: no CPU data), %d blockers not measured here by them"), Unread, ByBoxLines.Num()) : TEXT("")));
 for (const FBlocker& Bk : Out)
  Lines.Add(FString::Printf(TEXT("  %s %s: x %.2f..%.2f z %.2f..%.2f (%.2f x %.2f m%s)"), *Bk.Kind, *Bk.Id, Bk.MinX, Bk.MaxX, Bk.MinZ, Bk.MaxZ, Bk.MaxX - Bk.MinX, Bk.MaxZ - Bk.MinZ, Bk.bCircle ? TEXT(", a circle") : TEXT("")));
 Lines.Append(MeshLines);
 Lines.Append(KnownLines);
 Lines.Append(ByBoxLines);
 return Out;
}

bool SelfTest(TArray<FString>& Lines)
{
 bool bOk = true;
 const auto Check = [&](bool bPass, const TCHAR* Msg)
 {
  Lines.Add(FString::Printf(TEXT("  %s: S47Blockers: %s"), bPass ? TEXT("PASS") : TEXT("FAIL"), Msg));
  bOk &= bPass;
 };
 // 1. Triangle-vs-square separating-axis hit check (Meets).
 const FVector2D Tri[3] = { { 0.0, 0.0 }, { 2.0, 0.0 }, { 1.0, 2.0 } };
 Check(Meets(Tri, FBox2D(FVector2D(0.5, 0.5), FVector2D(1.5, 1.5))), TEXT("Meets hits square inside standing wall triangle"));
 Check(!Meets(Tri, FBox2D(FVector2D(1.6, 1.3), FVector2D(2.5, 2.2))), TEXT("Meets clears diagonal face edge without false box hit"));
 // 2. Usable blocker guard rejects retired off-world (1e9 ParkAt) and inverted/non-finite rects while allowing thin fence lines.
 Check(IsUsableBlocker({ TEXT("land"), TEXT("fence"), 10.0, 10.0, 120.0, 160.0, false }), TEXT("IsUsableBlocker keeps zero-thickness land fence line"));
 Check(!IsUsableBlocker({ TEXT("walk"), TEXT("parked"), 1e9 - 1.0, 1e9 + 1.0, 1e9 - 1.0, 1e9 + 1.0, false }), TEXT("IsUsableBlocker skips retired 1e9 walk collider"));
 Check(!IsUsableBlocker({ TEXT("drive"), TEXT("bad"), 5.0, 2.0, 0.0, 1.0, false }), TEXT("IsUsableBlocker skips inverted collider bounds"));
 // 3. Inside hides interior shared edges between same-kind blockers, never between different kinds.
 const TArray<FBlocker> Stack = {
  { TEXT("walk"), TEXT("a"), 0.0, 2.0, 0.0, 2.0, false },
  { TEXT("walk"), TEXT("b"), 2.0, 4.0, 0.0, 2.0, false },
  { TEXT("drive"), TEXT("c"), 0.0, 4.0, 0.0, 2.0, false }
 };
 Check(Inside(Stack, Stack[0], FVector2D(2.0, 1.0)), TEXT("Inside skips shared interior edge of same-kind blockers"));
 Check(!Inside(Stack, Stack[0], FVector2D(0.0, 1.0)), TEXT("Inside keeps exposed outer walk edge even inside a drive box"));
 // 4. KnownOf matches SARO records-room boxes; NearestDrawn reports standing Faces when no small Drawn prop is near.
 const FBlocker RecCabinet{ TEXT("walk"), TEXT("saro#walk0"), -5.27, -3.65, 9.84, 10.50, false };
 Check(KnownOf(TEXT("saro"), RecCabinet) != nullptr && KnownOf(TEXT("road"), RecCabinet) == nullptr,
  TEXT("KnownOf recognizes SARO records-room furniture in saro only"));
 const TArray<FDrawn> EmptyDrawn;
 const TArray<FString> FaceNameList = { TEXT("MotelShellMesh") };
 const TArray<FFace> WallFaces = { { FVector3f(10.0f, 0.0f, 0.0f), FVector3f(10.0f, 3.0f, 4.0f), FVector3f(10.0f, 0.0f, 4.0f), 0 } };
 const FBlocker NearWall{ TEXT("walk"), TEXT("motel-wall"), 7.0, 8.5, 1.0, 3.0, false };
 const FString NearStr = NearestDrawn(EmptyDrawn, WallFaces, FaceNameList, NearWall);
 Check(NearStr.Contains(TEXT("MotelShellMesh")) && NearStr.Contains(TEXT("1.5 m off")),
  *FString::Printf(TEXT("NearestDrawn measures standing big-mesh Faces when small Drawn list is empty (%s)"), *NearStr));
 // 5. Adjacent 60 cm rock strips hide shared interior edges via Inside while testing exposed outer edges, and moved drive circles miss old poles.
 const TArray<FBlocker> Strips = {
  { TEXT("walk"), TEXT("temp:breather:0:0"), 7930.0, 7930.6, 2142.0, 2148.0, false },
  { TEXT("walk"), TEXT("temp:breather:0:1"), 7930.6, 7931.2, 2142.0, 2148.0, false }
 };
 Check(Inside(Strips, Strips[0], FVector2D(7930.6, 2145.0)) && !Inside(Strips, Strips[0], FVector2D(7930.0, 2145.0)),
  TEXT("Inside hides shared interior seam between adjacent rock strips and tests exposed outer edge"));
 const TArray<FDrawn> PoleDrawn = { { FBox(FVector(-6.9, 0.0, 416.65), FVector(-6.5, 8.0, 417.05)), false, TEXT("PoleMesh") } };
 const FBlocker OldStem{ TEXT("drive"), TEXT("saro#109"), -9.24, -8.76, 416.61, 417.09, true };
 const FString OldNear = NearestDrawn(PoleDrawn, {}, {}, OldStem);
 Check(OldNear.Contains(TEXT("PoleMesh")) && OldNear.Contains(TEXT("1.9 m off")),
  *FString::Printf(TEXT("NearestDrawn reports offset for an un-synced drive stem circle (%s)"), *OldNear));
 // 6. Sparse cells retain slack across boundaries and long strips, even with no player radius.
 FProbeGrid Probe;
 Probe.Add(FBox2D({-3.85,-1.85},{-.15,1.85}));
 Probe.Add(FBox2D({8099.65,2140.0},{8100.35,2140.7}));
 const auto Any = [](FProbeCell&) { return true; };
 const int32 Before = Probe.Cells.Num();
 Check(Probe.Visit(FBox2D({-4.,1.85},{-3.85,2.}), Any)
  && Probe.Visit(FBox2D({8100.,2140.},{8100.,2140.}), Any)
  && !Probe.Visit(FBox2D({0.,0.},{1.,1.}), Any), TEXT("padded edge contact and distant samples survive sparse lookup"));
 Check(Probe.Visit(FBox2D({-100000.,-100000.},{100000.,100000.}), Any)
  && Probe.Cells.Num() == Before, TEXT("a whole-world mesh uses only the measured cells"));
 FNearest Tied;
 Tied.Face(WallFaces[0], FaceBounds(WallFaces[0]), TEXT("wall"), NearWall);
 Tied.Box(FBox(FVector(10,0,1), FVector(12,1,4)), TEXT("post"), NearWall);
 Check(Tied.Name == TEXT("post"), TEXT("nearest report prefers a drawn box over an equally close face"));
 return bOk;
}
}
