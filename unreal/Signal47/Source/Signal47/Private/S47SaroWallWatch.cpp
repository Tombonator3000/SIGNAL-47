#include "S47SaroWallWatch.h"
#include "S47Main.h"
#include "S47Web.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "HAL/IConsoleManager.h"
#include "S47PlayLog.h"

// WORLD-04 (N1110): see the header.
namespace
{
 struct FPiece
 {
  FString Name, Mesh;
  // WORLD-04 (22 November): the nearest node, itself or one over it, whose own flag hides it ("" when none): the culprit by name.
  FString HiddenBy;
  bool bExists = false, bNode = false, bShown = false, bVisible = false, bHidden = false, bRegistered = false, bRender = false;
  int32 Triangles = 0, Materials = 0, NullMaterials = 0, Radius = 0;
  FString Line() const
  {
   if (!bExists) return Name + TEXT(": absent");
   return FString::Printf(TEXT("%s: node %d shown %d visible %d hiddenInGame %d registered %d render %d tris %d materials %d null %d radius %dcm mesh %s%s"),
    *Name, bNode, bShown, bVisible, bHidden, bRegistered, bRender, Triangles, Materials, NullMaterials, Radius, *Mesh,
    HiddenBy.IsEmpty() ? TEXT("") : *FString::Printf(TEXT(" hiddenBy %s"), *HiddenBy));
  }
  bool Same(const FPiece& O) const { return Line() == O.Line(); }
 };
 struct FSnap { FString Area; TArray<FPiece> Pieces; };
 TMap<TWeakObjectPtr<US47Main>, FSnap> Before;

 FSnap Take(US47Main* M)
 {
  FSnap S;
  AS47Web* W = M ? M->Web.Get() : nullptr;
  if (!W || !W->IsLoaded()) return S;
  S.Area = W->Area();
  const FS47Obj Annex = W->Obj(TEXT("annex.group"));
  // WORLD-04 (22 November): the operations room's own root too: the room's lower paint and both records partitions (Bilde16's hole)
  // hang from it, the corridor finishes over the dado do not (FS47Office::Apply against FS47SaroRooms::Step).
  for (const TCHAR* Key : {TEXT("office:authoredRoom"), TEXT("saro:rooms:corridorFinishes"), TEXT("office:partitionRecordsWest"), TEXT("office:partitionRecords"), TEXT("operations:room")})
  {
   FPiece P; P.Name = Key;
   const FS47Obj Obj = Annex ? Annex.Find(Key) : FS47Obj();
   const FS47WebNode* N = Obj ? W->Node(Obj.I) : nullptr;
   P.bExists = N != nullptr;
   if (N)
   {
    P.bNode = N->bVis; P.bShown = Obj.Shown();
    for (int32 I = Obj.I, Depth = 0; Depth < 64; ++Depth)
    {
     const FS47WebNode* Up = W->Node(I);
     if (!Up) break;
     if (!Up->bVis) { P.HiddenBy = Up->Name.IsEmpty() ? FString::Printf(TEXT("N%d"), I) : Up->Name; break; }
     I = Up->Parent;
    }
    if (auto* C = Cast<UStaticMeshComponent>(N->Comp.Get()))
    {
     P.bVisible = C->IsVisible(); P.bHidden = C->bHiddenInGame; P.bRegistered = C->IsRegistered(); P.bRender = C->IsRenderStateCreated();
     P.Radius = int32(C->Bounds.SphereRadius); P.Materials = C->GetNumMaterials();
     for (int32 I = 0; I < P.Materials; ++I) if (!C->GetMaterial(I)) ++P.NullMaterials;
     if (const UStaticMesh* Mesh = C->GetStaticMesh()) { P.Mesh = Mesh->GetName(); P.Triangles = Mesh->GetNumTriangles(0); }
    }
   }
   S.Pieces.Add(P);
  }
  return S;
 }
 // WORLD-04 (Bilde16, 1 November 23:49): the finishes over the dado drawn while the room's lower paint or a records partition behind
 // it is not, at SARO: the hole Tom saw. Empty when not so, otherwise what is missing and what hides it.
 FString Hole(const FSnap& S)
 {
  const FPiece* Finish = S.Pieces.FindByPredicate([](const FPiece& P) { return P.Name == TEXT("saro:rooms:corridorFinishes"); });
  if (S.Area != TEXT("saro") || !Finish || !Finish->bExists || !Finish->bShown) return FString();
  FString Out;
  for (const FPiece& P : S.Pieces)
   if (P.bExists && P.Name != Finish->Name && P.Name != TEXT("operations:room") && !P.bShown)
    Out += FString::Printf(TEXT("%s (hidden by %s) "), *P.Name, P.HiddenBy.IsEmpty() ? TEXT("its component") : *P.HiddenBy);
  return Out;
 }
 // WORLD-04 guard (26 November): s47.fix.World04.
 TAutoConsoleVariable<int32> CVarWorld04(TEXT("s47.fix.World04"), 1,
  TEXT("WORLD-04 (Bilde16): 1 (the default): at SARO, while the corridor finishes over the dado are drawn, the office's walls that hang from operations:room (office:authoredRoom with the records front's lower paint, both records partitions) must be drawn too; a hole held for half a second is logged as a warning with what hides it and shown again. 0: as before (only the watch around Rest and F10 SARO wall check)."));
 // (FWallGuard, not FGuard: S47RoadTerrain::FGuard is in scope by `using namespace` in files of the same unity chunk.)
 struct FWallGuard { double Wait = 0; FString Seen; int32 Healed = 0; TMap<FString, double> Warned; };
 TMap<TWeakObjectPtr<US47Main>, FWallGuard> Guards;
 // The pieces a hole is made of: not shown, or shown with the component itself hidden.
 FString GuardHole(const FSnap& S)
 {
  FString Out = Hole(S);
  const FPiece* Finish = S.Pieces.FindByPredicate([](const FPiece& P) { return P.Name == TEXT("saro:rooms:corridorFinishes"); });
  if (S.Area != TEXT("saro") || !Finish || !Finish->bExists || !Finish->bShown) return Out;
  for (const FPiece& P : S.Pieces)
   // Only a real, registered static mesh with triangles: a piece not built yet (or not a mesh) has bVisible false for good and no heal.
   if (P.bExists && P.bShown && P.bRegistered && P.Triangles > 0 && P.Name != Finish->Name && P.Name != TEXT("operations:room") && (!P.bVisible || P.bHidden))
    Out += FString::Printf(TEXT("%s (component visible %d hiddenInGame %d) "), *P.Name, P.bVisible, P.bHidden);
  return Out;
 }
 // Empty when nothing changed, otherwise what.
 FString Diff(const FSnap& A, const FSnap& B)
 {
  FString Out;
  for (int32 I = 0; I < A.Pieces.Num() && I < B.Pieces.Num(); ++I)
   if (!A.Pieces[I].Same(B.Pieces[I])) Out += FString::Printf(TEXT("[%s] -> [%s] "), *A.Pieces[I].Line(), *B.Pieces[I].Line());
  return Out;
 }
}

namespace S47SaroWallWatch
{
 void Guard(US47Main* Main, double Dt)
 {
  if (!Main || CVarWorld04.GetValueOnGameThread() == 0) return;
  FWallGuard& G = Guards.FindOrAdd(TWeakObjectPtr<US47Main>(Main));
  G.Wait -= Dt;
  if (G.Wait > 0) return;
  G.Wait = .5;
  AS47Web* W = Main->Web.Get();
  if (!W || !W->IsLoaded() || Main->Mode != US47Main::EMode::Play || W->Area() != TEXT("saro")) { G.Seen.Reset(); return; }
  const FSnap Now = Take(Main);
  const FString H = Now.Pieces.IsEmpty() ? FString() : GuardHole(Now);
  if (H.IsEmpty()) { G.Seen.Reset(); return; }
  // One look may fall between two steps that set the same frame's visibility; a hole held across two looks half a second apart is one.
  if (G.Seen.IsEmpty()) { G.Seen = H; return; }
  G.Seen.Reset();
  ++G.Healed;
  // At most one warning a minute per piece: a hole that keeps coming back is said once a minute, and always shown again.
  bool bDue = false;
  for (const FPiece& P : Now.Pieces)
   if (H.Contains(P.Name + TEXT(" ")))
   {
    double& Last = G.Warned.FindOrAdd(P.Name, -1e9);
    if (Main->T - Last >= 60) { Last = Main->T; bDue = true; }
   }
  if (bDue)
  {
   UE_LOG(LogTemp, Warning, TEXT("S47: SARO wall watch: WORLD-04's hole held at SARO (shown again, %d so far): the corridor finishes drawn without %s"), G.Healed, *H);
   S47PlayLog::Note(Main, TEXT("WORLD04"), H);
   for (const FPiece& P : Now.Pieces) UE_LOG(LogTemp, Display, TEXT("S47: SARO wall watch hole (area %s) %s"), *Now.Area, *P.Line());
  }
  const FS47Obj Annex = W->Obj(TEXT("annex.group"));
  for (const FPiece& P : Now.Pieces)
  {
   if (!P.bExists || P.Name == TEXT("saro:rooms:corridorFinishes")) continue;
   const FS47Obj Obj = Annex ? Annex.Find(P.Name) : FS47Obj();
   if (!Obj) continue;
   // Only the office's own nodes (the piece itself or operations:room over it) are shown again; anything higher hides the finishes too.
   if (!P.bShown && (P.HiddenBy == P.Name || P.HiddenBy == TEXT("operations:room")))
   {
    const FS47Obj By = P.HiddenBy == P.Name ? Obj : Annex.Find(TEXT("operations:room"));
    if (By) W->SetVisible(By.I, true);
   }
   if (const FS47WebNode* N = W->Node(Obj.I))
    if (auto* C = Cast<UPrimitiveComponent>(N->Comp.Get()))
     if (P.Name != TEXT("operations:room") && Obj.Shown() && (C->bHiddenInGame || !C->IsVisible())) { C->SetHiddenInGame(false); C->SetVisibility(true); }
  }
 }
 void Mark(US47Main* Main, const TCHAR* Phase)
 {
  if (!Main) return;
  const FSnap Now = Take(Main);
  if (Now.Pieces.IsEmpty()) return;
  for (const FPiece& P : Now.Pieces) UE_LOG(LogTemp, Display, TEXT("S47: SARO wall watch %s (area %s) %s"), Phase, *Now.Area, *P.Line());
  if (const FString Missing = Hole(Now); !Missing.IsEmpty())
   UE_LOG(LogTemp, Warning, TEXT("S47: SARO wall watch %s: WORLD-04's hole: the corridor finishes drawn without %s"), Phase, *Missing);
  const TWeakObjectPtr<US47Main> Key(Main);
  if (FCString::Strcmp(Phase, TEXT("before rest")) == 0) { Before.FindOrAdd(Key) = Now; return; }
  if (const FSnap* Was = Before.Find(Key))
  {
   const FString D = Diff(*Was, Now);
   if (!D.IsEmpty()) UE_LOG(LogTemp, Warning, TEXT("S47: SARO wall watch: the office walls changed across Rest: %s"), *D);
   Before.Remove(Key);
  }
 }

 FString Check(US47Main* Main)
 {
  const FSnap Now = Take(Main);
  if (Now.Pieces.IsEmpty()) return TEXT("SARO walls: the world is not loaded");
  Mark(Main, TEXT("F10 check"));
  FString Bad;
  for (const FPiece& P : Now.Pieces)
   if (P.bExists && P.bNode && P.Name != TEXT("operations:room") && (!P.bVisible || P.bHidden || !P.bRegistered || !P.bRender || P.Triangles == 0 || P.NullMaterials > 0)) Bad += P.Name + TEXT(" ");
  FString Why;
  const bool bTest = SelfTest(Why);
  return (Bad.IsEmpty() ? FString(TEXT("SARO walls: every piece that should draw does")) : TEXT("SARO walls: NOT drawing: ") + Bad) + (bTest ? TEXT("; self-test ok") : TEXT("; self-test FAILED: ") + Why);
 }

 bool SelfTest(FString& Why)
 {
  FSnap A; FPiece P; P.Name = TEXT("office:authoredRoom"); P.bExists = P.bNode = P.bShown = P.bVisible = P.bRegistered = P.bRender = true; P.Triangles = 100; P.Materials = 3;
  A.Pieces.Add(P);
  FSnap B = A;
  if (!Diff(A, B).IsEmpty()) { Why = TEXT("equal snapshots differ"); return false; }
  B.Pieces[0].bVisible = false;
  if (Diff(A, B).IsEmpty()) { Why = TEXT("a hidden room was not noticed"); return false; }
  B = A; B.Pieces[0].Triangles = 40;
  if (Diff(A, B).IsEmpty()) { Why = TEXT("a mesh swap was not noticed"); return false; }
  // WORLD-04: the finishes shown and the room's paint under a hidden root is the hole, named by what hides it; all shown is none.
  FSnap H; H.Area = TEXT("saro");
  FPiece Fin; Fin.Name = TEXT("saro:rooms:corridorFinishes"); Fin.bExists = Fin.bNode = Fin.bShown = true; H.Pieces.Add(Fin);
  FPiece Room = P; Room.bShown = false; Room.HiddenBy = TEXT("operations:room"); H.Pieces.Add(Room);
  if (!Hole(H).Contains(TEXT("hidden by operations:room"))) { Why = TEXT("the finishes without the room's paint were not called the hole"); return false; }
  H.Pieces[1].bShown = true; H.Pieces[1].HiddenBy.Reset();
  if (!Hole(H).IsEmpty()) { Why = TEXT("a whole wall was called a hole"); return false; }
  H.Area = TEXT("road"); H.Pieces[1].bShown = false;
  if (!Hole(H).IsEmpty()) { Why = TEXT("SARO hidden with its area was called a hole"); return false; }
  // s47.fix.World04's guard: a piece shown by its node but hidden in game (or not visible) at SARO is a hole too; a whole wall is not.
  H.Area = TEXT("saro"); H.Pieces[1].bShown = true; H.Pieces[1].bVisible = true; H.Pieces[1].bHidden = true;
  if (!GuardHole(H).Contains(TEXT("hiddenInGame 1"))) { Why = TEXT("a piece hidden in game under shown finishes was not called the hole"); return false; }
  H.Pieces[1].bHidden = false;
  if (!GuardHole(H).IsEmpty()) { Why = TEXT("the guard called a whole wall a hole"); return false; }
  H.Pieces[1].bVisible = false; H.Pieces[1].bRegistered = false;
  if (!GuardHole(H).IsEmpty()) { Why = TEXT("the guard called a piece not registered yet a hole"); return false; }
  H.Pieces[1].bRegistered = true; H.Pieces[1].Triangles = 0;
  if (!GuardHole(H).IsEmpty()) { Why = TEXT("the guard called a piece without a mesh a hole"); return false; }
  return true;
 }
}
