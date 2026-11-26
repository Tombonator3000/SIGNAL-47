// WORLD-04 (Bilde16, 26 November): -S47World04Probe=/tmp/dir (a developer Freeform run, -UserDir under /tmp). The corridor's view of the
// records front (the dado field under the safety poster, x -3.4..-0.94, z 6.585) at 21:30, 23:30 and 23:49, then a real Rest to 08:00
// (FS47FreeformSession::WaitUntil, as the case board's Rest) and the same views again. Each picture is logged with the wall watch
// (S47SaroWallWatch) and every primitive whose bounds reach that field: shown, hidden in game, drawn in the last half second
// (WasRecentlyRendered), mesh and LOD. Pictures w04-<when>-<view>.png. Nothing is saved; the game quits when done.
#include "S47DevFreeform.h"
#include "S47Freeform.h"
#include "S47Main.h"
#include "S47SaroWallWatch.h"
#include "S47Three.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "HAL/FileManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47World04, Log, All);

namespace
{
 struct FW04View { const TCHAR* Name; double X, Z; FVector Aim; };
 const FW04View W04Views[] = {
  { TEXT("bilde16"), .55, 5.35, FVector(-2.3, .7, 6.585) },
  { TEXT("front"), -2.2, 5.15, FVector(-2.2, .6, 6.585) },
  { TEXT("west"), -4.4, 5.5, FVector(-1.9, .6, 6.585) } };

 void LogField(US47Main* M, const FString& Shot)
 {
  AS47Web* W = M && M->Web ? M->Web.Get() : nullptr;
  if (!W) return;
  S47SaroWallWatch::Mark(M, *Shot);
  // The field in three.js metres and a margin: the dado (y 0..1.2) of the records front and what stands behind it.
  const FBox Field(FVector(-3.45, .02, 6.45), FVector(-.9, 1.18, 6.95));
  TArray<UPrimitiveComponent*> Prims; W->GetComponents(Prims);
  int32 Count = 0;
  for (UPrimitiveComponent* P : Prims)
  {
   if (!P || !P->IsRegistered()) continue;
   const FBox B = P->Bounds.GetBox();
   FBox T(ForceInit); for (int32 I = 0; I < 8; ++I) T += S47Three::ToThree(FVector(I & 1 ? B.Max.X : B.Min.X, I & 2 ? B.Max.Y : B.Min.Y, I & 4 ? B.Max.Z : B.Min.Z));
   if (!T.Intersect(Field) || T.GetExtent().GetMax() > 40) continue;
   const UStaticMeshComponent* S = Cast<UStaticMeshComponent>(P);
   UE_LOG(LogS47World04, Display, TEXT("S47: W04 %s prim %s visible %d hiddenInGame %d drawn %d mesh %s forcedLod %d mats %d box (%.2f %.2f %.2f)-(%.2f %.2f %.2f)"),
    *Shot, *P->GetName(), P->IsVisible(), P->bHiddenInGame, P->WasRecentlyRendered(.5f), S && S->GetStaticMesh() ? *S->GetStaticMesh()->GetName() : TEXT("-"),
    S ? S->ForcedLodModel : -1, P->GetNumMaterials(), T.Min.X, T.Min.Y, T.Min.Z, T.Max.X, T.Max.Y, T.Max.Z);
   ++Count;
  }
  UE_LOG(LogS47World04, Display, TEXT("S47: W04 %s: %d primitives at the field; area %s, annex interior %d, office root %d, modal %d"), *Shot, Count, *W->Area(),
   W->Obj(TEXT("annex.interior")).Shown(), W->Obj(TEXT("annex.group")).Find(TEXT("operations:room")).Shown(), M->ModalOpen());
 }
}

void FS47DevFreeform::StepWorld04(double Dt)
{
 if (!bW04Init)
 {
  bW04Init = true;
  FParse::Value(FCommandLine::Get(), TEXT("S47World04Probe="), W04Dir);
  FString User; FParse::Value(FCommandLine::Get(), TEXT("UserDir="), User);
  if (!W04Dir.IsEmpty() && (!W04Dir.StartsWith(TEXT("/tmp/")) || !User.StartsWith(TEXT("/tmp/")))) { UE_LOG(LogS47World04, Error, TEXT("S47: W04 probe needs /tmp")); W04Dir.Empty(); }
 }
 if (W04Dir.IsEmpty()) return;
 // A sheet or panel holds the dev waits; nobody plays this run.
 if (M->Mode == US47Main::EMode::Play && M->ModalOpen() && M->UI) M->UI->Close(true);
 if (bW04Busy) return;
 auto* F = Session();
 if (!F || !DevRun() || !M->Web || !M->Web->IsLoaded() || M->Mode != US47Main::EMode::Play || !M->Player) return;
 // Wait for the period pass's cut room (the late swap that spoilt the first native test) or a minute.
 W04Wait += Dt;
 const FS47Obj Room = M->Web->Obj(TEXT("annex.group")).Find(TEXT("office:authoredRoom"));
 const FS47WebNode* RN = Room ? M->Web->Node(Room.I) : nullptr;
 const UStaticMeshComponent* RC = RN ? Cast<UStaticMeshComponent>(RN->Comp.Get()) : nullptr;
 const bool bCut = RC && RC->GetStaticMesh() && RC->GetStaticMesh()->GetName().StartsWith(TEXT("S47LegacyCut"));
 if (W04Step == 0 && !bCut && W04Wait < 60) return;
 static const double Hours[] = { 21.5, 23.5, 23.82 };
 const int32 Views = UE_ARRAY_COUNT(W04Views), Clocks = UE_ARRAY_COUNT(Hours);
 const int32 Total = (Clocks + 1) * Views;
 if (W04Step >= Total && !bW04Sim)
 {
  // The hole made by hand (the three pieces hidden in game, as nothing in the game does today): s47.fix.World04 1 must log it and
  // show them again within a second; 0 leaves it. Pictures sim-hole (0.2 s) and sim-later (2.5 s), from the bilde16 view.
  bW04Sim = true; bW04Busy = true;
  const FS47Obj Annex = M->Web->Obj(TEXT("annex.group"));
  for (const TCHAR* Key : { TEXT("office:authoredRoom"), TEXT("office:partitionRecordsWest"), TEXT("office:partitionRecords") })
   if (const FS47WebNode* N = M->Web->Node(Annex.Find(Key).I)) if (auto* C = Cast<UPrimitiveComponent>(N->Comp.Get())) C->SetHiddenInGame(true);
  UE_LOG(LogS47World04, Display, TEXT("S47: W04 sim: office:authoredRoom and both records partitions hidden in game by the probe"));
  const FString Dir = W04Dir;
  After(.2, [this, Dir]
  {
   LogField(M, TEXT("sim-hole")); FScreenshotRequest::RequestScreenshot(Dir / TEXT("w04-sim-hole.png"), true, false);
   After(2.3, [this, Dir] { LogField(M, TEXT("sim-later")); FScreenshotRequest::RequestScreenshot(Dir / TEXT("w04-sim-later.png"), true, false); After(1, [this] { bW04Busy = false; }); });
  });
  return;
 }
 if (W04Step >= Total)
 {
  UE_LOG(LogS47World04, Display, TEXT("S47: W04 probe DONE %d pictures"), Total);
  bW04Busy = true; After(2, [] { FPlatformMisc::RequestExitWithStatus(false, 0); });
  return;
 }
 const int32 Clock = W04Step / Views, View = W04Step % Views;
 if (Clock == Clocks && View == 0 && !bW04Rested)
 {
  // The real Rest: to the next 08:00, as the case board's Rest does it.
  const double Now = F->Clock(), Day = FMath::Fmod(Now, 86400.);
  double Target = Now - Day + 8 * 3600.; if (Target <= Now) Target += 86400.;
  if (M->UI) M->UI->Close(true);
  const bool bOk = F->WaitUntil(Target);
  UE_LOG(LogS47World04, Display, TEXT("S47: W04 rest from %.0f to %.0f: %s"), Now, Target, bOk ? TEXT("rested") : TEXT("REFUSED"));
  if (!bOk) F->TestAdvance(Target - Now);
  bW04Rested = true;
 }
 if (Clock == 2 && View == 0 && !bW04Away)
 {
  // Tom's evening went out on the land and back (Bilde16's session): SARO's area hidden and shown again before the 23:49 views.
  bW04Away = true; bW04Busy = true;
  FStage Out; Out.Area = TEXT("diner"); Out.Where = [] { return FVector2D(7995, 2250); };
  Go(Out, [this] { UE_LOG(LogS47World04, Display, TEXT("S47: W04 away in %s"), *M->Web->Area()); After(3, [this] { bW04Busy = false; }); });
  return;
 }
 const FW04View& V = W04Views[View];
 const FString When = Clock < Clocks ? FString::Printf(TEXT("%02d%02d"), int32(Hours[Clock]), int32(FMath::Fmod(Hours[Clock], 1.) * 60 + .5)) : FString(TEXT("afterrest"));
 const FString Shot = When + TEXT("-") + V.Name;
 FStage S; S.Area = TEXT("saro");
 if (Clock < Clocks) { S.From = Hours[Clock]; S.To = Hours[Clock] + .1; }
 const double X = V.X, Z = V.Z; S.Where = [X, Z] { return FVector2D(X, Z); };
 bW04Busy = true;
 UE_LOG(LogS47World04, Display, TEXT("S47: W04 %s: walkable %d"), *Shot, M->Player->Walkable(X, Z));
 const FVector Aim = V.Aim; const FString Dir = W04Dir;
 Go(S, [this, Aim, Shot, Dir]
 {
  AimAt(Aim);
  After(2.5, [this, Shot, Dir]
  {
   auto* F2 = Session();
   UE_LOG(LogS47World04, Display, TEXT("S47: W04 %s clock %.0f eye (%.2f %.2f %.2f)"), *Shot, F2 ? F2->Clock() : -1., M->Player->Pos.X, M->Player->FloorY + M->Player->Eye, M->Player->Pos.Z);
   LogField(M, Shot);
   IFileManager::Get().MakeDirectory(*Dir, true);
   FScreenshotRequest::RequestScreenshot(Dir / (TEXT("w04-") + Shot + TEXT(".png")), true, false);
   After(1.0, [this] { ++W04Step; bW04Busy = false; });
  });
 });
}
