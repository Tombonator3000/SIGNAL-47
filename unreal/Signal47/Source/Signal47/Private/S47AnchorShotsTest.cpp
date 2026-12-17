#include "S47FreeformTest.h"
#include "S47CountyMap.h"
#include "S47ArrayShot.h"
#include "UnrealClient.h"
#include "S47FieldRadio.h"
#include "S47SaroAnchors.h"
#if PLATFORM_LINUX
#include <sys/stat.h>
#endif
#include "S47NightBudget.h"
#include "S47NightShape.h"
#include "S47NightTally.h"
#include "S47Json.h"
#include "S47LoudSlots.h"
#include "S47TownAnchors.h"
#include "S47AnchorRegistry.h"
#include "S47AnchorActs.h"
#include "S47GroundCover.h"
#include "S47WindowWarn.h"
#include "S47WorldLayer.h"
#include "Engine/Level.h"
#include "Engine/TargetPoint.h"
#include "Components/SceneComponent.h"
#include "Misc/ScopeExit.h"
#include "S47DuskOrb.h"
#include "S47EventPlaces.h"
#include "S47FarmAnchors.h"
#include "S47FarmSite.h"
#include "S47Flashlight.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47WeekCaseChurch.h"
#include "S47WeekCaseField.h"
#include "S47NightRhythm.h"
#include "S47FreeformDirector.h"
#include "S47Gaze.h"
#include "S47Happenings.h"
#include "S47HUD.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47OpenLand.h"
#include "S47Startup.h"
#include "S47Three.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "Components/PoseableMeshComponent.h"
#include "CollisionQueryParams.h"
#include "Engine/World.h"
#include "HAL/CriticalSection.h"
#include "HAL/FileManager.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/OutputDevice.h"
#include "Misc/OutputDeviceRedirector.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Misc/ScopeLock.h"
#include "UObject/UObjectIterator.h"
#include "IImageWrapper.h"
#include "IImageWrapperModule.h"
#include "Modules/ModuleManager.h"

// ANCHOR-SHOTS-20261203, -S47AnchorShots=<dir>: the two farm anchors of d250 (S47FarmAnchors.h; NattForNatt PLAN.md items 1 and 2) proven
// unattended, since a GUI playtest could not reach the farm. Freeform, night 8, at the Alderete place:
//   A  farm:mesa_light. 22:30. The player on the yard's Seat at a point verified outdoors (ANCHOR-FIX4: not in the house nor under a
//      roof, 4 m round it too, ground under the feet, a clear line to where the lights hold; the nearest such on rings round the Seat),
//      facing away from the mesa. farm_lights by the director's own scheduler (TestLightsTonight, then its next tick:
//      StartPendingNightChoice, Eligible unforced, the place draw, which on the Seat may pick the farm (ANCHOR-YARD-20261203), Start,
//      Apply and its LoudSlots claim); town lights or nothing in 10 s: logged, and F10's path (ForceAt, "farm") labelled FORCED. Then: "the lights are in place" -> 8 s facing away -> a1_away.png (lights out of
//      view) -> the view on the Stage, held 3 s -> a2_stage.png -> the rise -> a3_rise.png; expected "S47: gaze farm:mesa_light seen".
//   B  farm:lamp_edge (ANCHOR-FIX2-20261203: at the pool's real edge, LampEdgeNow, out of view, 70 degrees off it, found by turning the
//      view and the lamp to it; its body turned 80 degrees off the player). 23:15
//      (the barn the lights armed has had its turn). The farm armed by its own ArmFarm, the player on foot 6 m from the marks with the lamp on (on the Seat), the kind set to the Pale One by TestRollWho(0) (through PickWho, as F10's "as in
//      play" entry does; the director hushed, TestHush, so none of its own events shuts the visit's quiet gate); the visit then comes
//      by its own gates (dark, quiet, their hours, 12 s dwell, the rhythm). Not come (the arm's dice, or a gate): F10's TestReadyVisit (FORCED), then TestVisit(1) (FORCED, the player counted noticed). At the lamp's edge:
//      looked at 1.5 s -> b1_watched.png (it must stand still), looked away 4 s, looked back -> b2_lookback.png (its head turned: the
//      crab rig's "head" bone measured in component space, 20 degrees or more wanted, best effort); then away until its gaze line.
// <dir>/anchor-shots.txt: each step PASS/FAIL/SKIP (UNVERIFIED where the test cannot measure), distances, and every anchor/gaze line the
// log carried. s47.anchor.Farm 0: SKIP, nothing started. s47.gaze.Log 0: the gaze steps SKIP. Ends "S47: anchor shots done" and quits.
//   C  (optional, ANCHOR-SARO-20261203: -S47AnchorShotsC after B, -S47AnchorShotsC=only alone) saro:ctrl_window (S47SaroAnchors.h). Night 8,
//      the player on the control room's window Seat in the building, facing away from the glass; the low lights' visit through its
//      normal path in play (the spine's own call, SpineVisit: SpineVisitRefusal, Eligible unforced, Start, Apply), else (refused, or a
//      visit its seed put away from the first spot, which the anchor never takes) F10's ForceAt at "home" (FORCED, labelled). Then: the anchor's hold line -> c1_away.png (the light out of view) -> the view on it through the glass, held
//      3 s -> c2_look.png -> "the lights play on (seen" -> "S47: gaze saro:ctrl_window seen". s47.anchor.Saro 0: C is SKIP.
//   D  (optional, ANCHOR-SHOTS-D-20261203: -S47AnchorShotsD after the rest, -S47AnchorShotsD=only alone) saro:ctrl_window on night 1's
//      live turn at 00:41 (S47SaroAnchors::HoldDishAct, ANCHOR-SARO-MORE). The game restarted from its own state at night 1 00:30 (as
//      S47FirstHourTest does: the clock, no first shift, live rules, at SARO), the player on the control room's window Seat facing away
//      from the dishes; the clock in hops of at most four minutes to 00:41, so FirstDay's own path (Fate Live, TurnFirstArray) reaches the
//      turn. Refused (the turn already on record, busy, a big night, no hold line within 45 s past 00:41): FORCED, labelled: the test asks
//      HoldDishAct itself each frame and, let go, turns the dishes on remote with PointDish. Then: "the array turn waits for the view" ->
//      d1_away.png (the dishes out of view, still held) -> the view on the dishes, held 3 s -> d2_look.png (the dishes turning) -> "the
//      array turn plays now" -> "S47: gaze saro:ctrl_window[:dish] seen". Each step checks the player is in the building, in the control
//      room (indoors is right here); the two pictures' mean luminance read back from the files (not black: over AsLumaMin of 255).
//      s47.anchor.Saro 0: D is SKIP.
// Nothing of normal play: the hook needs this flag and a /tmp UserDir; no player-facing text.
//   -S47Freeform -S47Relaunched -S47AnchorShots=/tmp/s47-anchor/shots -UserDir=/tmp/s47-anchor -unattended -NoCrashDialog -windowed -ResX=2560 -ResY=1440 -log
//   D alone: the same with -S47AnchorShotsD=only
//   T  (optional, ANCHOR-TOWN-20261204: -S47AnchorShotsT after the rest, -S47AnchorShotsT=only alone) Caliche's six anchors (S47TownAnchors.h),
//      each from its Seat on its own night at its own hour by the clock (TestAdvance, forward only): town:church_tower night 11 23:15,
//      town:church_side_door 12 22:30, town:gas_forecourt 17 22:30, town:diner_window 17 23:00, town:room6_window 22 23:30, town:plaza_marquee
//      29 23:00. In the anchor's area (road, diner, saro), the player put on the Seat and checked there (indoors as the Seat is), facing away
//      from the Stage; the act by its own gates and the night's loud book (no "shows" line in 15 s: FORCED, the book switched off for that
//      anchor, labelled); then tN_away.png, the view on what is shown held 3 s, tN_look.png, and its gaze line ("S47: gaze <id> seen"
//      wanted). The church's two yield while the week-two case holds the church: UNVERIFIED, said so. On night 29 the refuge line too.
//      s47.anchor.Town 0: T is SKIP.
//   T alone: -S47AnchorShotsT=only
//   Add -S47SaroAnchorMoveTest to -S47AnchorShotsC=only to move and restore the live SARO points before C.
//   Add -S47TownAnchorMoveTest to T alone to probe the live points and restore them before the pictures.
namespace S47AnchorShotsLocal
{
 constexpr int32 AsNight=8;
 constexpr double AsHourA=22.5,AsHourB=23.25;
 // The lines of the log this test reads back (the game writes them; the test only listens)
 struct FAsTap final:public FOutputDevice
 {
  FCriticalSection Lock;
  TArray<FString> Lines;
  bool bDirectTown=false;
  virtual void Serialize(const TCHAR* V,ELogVerbosity::Type,const FName&) override
  {
   if(!V||FCString::Strstr(V,TEXT("anchor shots")))return;
   if(bDirectTown)
   {
    if(FCString::Strncmp(V,TEXT("S47: anchor "),12)==0||FCString::Strncmp(V,TEXT("S47: gaze "),10)==0
       ||FCString::Strncmp(V,TEXT("S47: night budget "),18)==0)
    {FScopeLock L(&Lock);Lines.Add(FString(V).Left(400));}
    return;
   }
   static const TCHAR* const Keep[]={TEXT("S47: first day: "),TEXT("S47: anchor "),TEXT("S47: gaze "),TEXT("S47: Freeform event "),TEXT("S47: site visit begins"),TEXT("S47: event place farm_lights"),TEXT("S47: spine lights"),TEXT("S47: farm lights")};
   for(const TCHAR* K:Keep)if(FCString::Strstr(V,K)){FScopeLock L(&Lock);Lines.Add(FString(V).Left(400));return;}
  }
  virtual bool CanBeUsedOnAnyThread() const override{return true;}
  int32 Num(){FScopeLock L(&Lock);return Lines.Num();}
  // The first line from index From on with Sub in it; empty: none yet
  FString Find(const TCHAR* Sub,int32 From)
  {
   FScopeLock L(&Lock);
   for(int32 I=FMath::Max(0,From);I<Lines.Num();++I)if(bDirectTown?Lines[I].StartsWith(Sub):Lines[I].Contains(Sub))return Lines[I];
   return FString();
  }
  TArray<FString> Copy(){FScopeLock L(&Lock);return Lines;}
 };
 struct FAsStep{FString Name,Verdict,Detail;};
 struct FAsRun
 {
  FAsTap* Tap=nullptr; // (kept alive if the run never reaches its end: GLog may still hold it at exit)
  TArray<FAsStep> Steps;
  TArray<FString> Notes,Files;
  FString ModeA=TEXT("not started"),ModeB=TEXT("not started");
  int32 CMode=0; // ANCHOR-SARO-20261203: 0 no part C, 1 after B, 2 C alone
  FString ModeC=TEXT("not started");
  int32 DMode=0; // ANCHOR-SHOTS-D-20261203: 0 no part D, 1 after the rest, 2 D alone
  FString ModeD=TEXT("not started");
  int32 TMode=0; // ANCHOR-TOWN-20261204: 0 no part T, 1 after the rest, 2 T alone
  FString ModeT=TEXT("not started");
  FVector PlazaStart=FVector::ZeroVector;
  double PlazaLook=-1;
  int32 TI=0;bool bTForced=false,bTEnter=false;
  bool bDForced=false,bDTurned=false; // FORCED: the test asks the hold itself; the dishes turned by it
  double DPastAt=-1,DHopAt=-1; // the age the clock passed 00:41 at; the last hop
  bool bSkip=false,bGazeLog=true;
  int32 TapFrom=0;
  // A
  FVector2D StandRoad=FVector2D::ZeroVector;
  FVector StageScene=FVector::ZeroVector;
  bool bInPlace=false,bRose=false;
  // B
  FVector EdgeFeet=FVector::ZeroVector;
  FQuat Head0=FQuat::Identity;
  bool bHead0=false;
  int32 Tries=0;
 };
 FAsRun AsRun;
 constexpr double AsDHour=24.5;     // night 1, 00:30
 // ANCHOR-TOWN-20261204: part T's six, in the clock's order (forward only): the anchor, its night, the hour of day, its area
 struct FAsTownRow{S47TownAnchors::EAnchor K;int32 Night;double Hour;const TCHAR* Area;};
 const FAsTownRow AsTown[]={
  {S47TownAnchors::EAnchor::ChurchTower,11,23.25,TEXT("road")},
  {S47TownAnchors::EAnchor::ChurchSideDoor,12,22.5,TEXT("road")},
  {S47TownAnchors::EAnchor::GasForecourt,17,22.5,TEXT("road")},
  {S47TownAnchors::EAnchor::DinerWindow,17,23.,TEXT("diner")},
  {S47TownAnchors::EAnchor::Room6Window,22,23.5,TEXT("saro")},
  {S47TownAnchors::EAnchor::PlazaMarquee,29,23.,TEXT("road")},
 };
 const FAsTownRow BudgetOnly[]={
  {S47TownAnchors::EAnchor::ChurchTower,11,1.5,TEXT("road")},
  {S47TownAnchors::EAnchor::ChurchSideDoor,12,22.05,TEXT("road")},
  {S47TownAnchors::EAnchor::Room6Window,22,1.5,TEXT("saro")},
  {S47TownAnchors::EAnchor::DinerWindow,17,23.,TEXT("diner")},
 };
 const FAsTownRow PlazaOnly[]={
  {S47TownAnchors::EAnchor::PlazaMarquee,22,23.,TEXT("road")},
  {S47TownAnchors::EAnchor::PlazaMarquee,24,23.,TEXT("road")},
  {S47TownAnchors::EAnchor::PlazaMarquee,29,23.,TEXT("road")},
 };
 constexpr double AsLumaMin=4.;     // a picture's mean luminance (0..255) under this is black
 // The mean luminance (Rec. 709, 0..255) of a PNG on disk, sampled over some 20000 pixels; false with Why when it cannot be read
 bool AsLuma(const FString& File,double& Out,FString& Why)
 {
  TArray<uint8> Bytes;
  if(!FFileHelper::LoadFileToArray(Bytes,*File,FILEREAD_Silent)){Why=TEXT("no file (yet)");return false;}
  IImageWrapperModule& Mod=FModuleManager::LoadModuleChecked<IImageWrapperModule>(TEXT("ImageWrapper"));
  const TSharedPtr<IImageWrapper> Wr=Mod.CreateImageWrapper(EImageFormat::PNG);
  TArray<uint8> Raw;
  if(!Wr.IsValid()||!Wr->SetCompressed(Bytes.GetData(),Bytes.Num())||!Wr->GetRaw(ERGBFormat::BGRA,8,Raw)||Raw.Num()<4){Why=TEXT("not a PNG that decodes");return false;}
  const int64 Px=Raw.Num()/4,Step=FMath::Max<int64>(1,Px/20000);
  double Sum=0;int64 N=0;
  for(int64 I=0;I<Px;I+=Step){const uint8* B=&Raw[I*4];Sum+=.0722*B[0]+.7152*B[1]+.2126*B[2];++N;}
  Out=N>0?Sum/N:0.;
  return true;
 }
 void AsStep(const FString& Name,const TCHAR* Verdict,const FString& Detail)
 {
  AsRun.Steps.Add({Name,Verdict,Detail});
  UE_LOG(LogTemp,Display,TEXT("S47: anchor shots: %s %s: %s"),Verdict,*Name,*Detail);
 }
 void AsNote(const FString& Text){AsRun.Notes.Add(Text);UE_LOG(LogTemp,Display,TEXT("S47: anchor shots: %s"),*Text);}
 // An actual runtime target point, not a synthetic registry entry. No rescan between reads.
 bool AsMovePoint(US47Main* M,S47TownAnchors::EAnchor K,bool bSeat)
 {
  using S47TownAnchors::FAnchor;
  const TCHAR* Kind=bSeat?TEXT("seat"):TEXT("stage");
  const TCHAR* Id=S47TownAnchors::Def(K).Id;
  const FString Name=FString::Printf(TEXT("T move %s %s"),Id,Kind);
  const auto Point=[&]() -> ATargetPoint*
  {
   const FS47AnchorEntry* E=FS47AnchorRegistry::Get().Find(TEXT("town"),FName(Kind),FName(Id+5));
   return E&&E->Source==S47AnchorRegistry::ESource::LiveActor?Cast<ATargetPoint>(E->Actor.Get()):nullptr;
  };
  ATargetPoint* A=Point();
  USceneComponent* C=IsValid(A)?A->GetRootComponent():nullptr;
  if(!IsValid(C)||!C->IsRegistered()||C->GetAttachParent()||A->GetWorld()!=M->Web->GetWorld())
  {
   AsStep(Name,TEXT("FAIL"),TEXT("missing live unattached target point in this game world"));return false;
  }
  const FTransform Saved=A->GetActorTransform();
  const EComponentMobility::Type Mobility=C->GetMobility();
  const FAnchor Before=S47TownAnchors::Get(K); // copies: Get returns a reference into the session cache
  const FVector Local=S47Three::ToThree(Saved.GetLocation());
  const FVector Projected=S47OpenLand::FromRoad(M->Web->Area(),bSeat?Before.SeatX:Before.StageX,bSeat?Before.SeatZ:Before.StageZ);
  if(!FVector2D(Local.X,Local.Z).Equals(FVector2D(Projected.X,Projected.Z),.0001))
  {
   AsStep(Name,TEXT("FAIL"),TEXT("target point and gameplay anchor disagree in this area's coordinate frame"));return false;
  }
  FVector Scene;
  if(!S47TownAnchors::StageScene(M,K,Scene))
  {
   AsStep(Name,TEXT("FAIL"),TEXT("no Stage in the current area"));return false;
  }
  const auto Matches=[&](const FAnchor& V,const FVector& Delta)
  {
   return FVector(V.SeatX,V.SeatZ,V.SeatM).Equals(FVector(Before.SeatX+Delta.X,Before.SeatZ+Delta.Y,Before.SeatM),.0001)
       && FVector(V.StageX,V.StageZ,V.StageUp).Equals(FVector(Before.StageX,Before.StageZ,Before.StageUp+Delta.Z),.0001);
  };
  const FVector Cm=bSeat?FVector(125,-75,0):FVector(0,0,40);
  const FVector Destination=Saved.GetLocation()+Cm;
  bool bMoved=false,bRead=false,bScene=false;
  {
   ON_SCOPE_EXIT
   {
    if(IsValid(A)&&IsValid(C))
    {
     A->SetActorTransform(Saved,false,nullptr,ETeleportType::TeleportPhysics);
     if(C->GetMobility()!=Mobility)C->SetMobility(Mobility);
    }
   };
   if(Mobility!=EComponentMobility::Movable)C->SetMobility(EComponentMobility::Movable);
   bMoved=A->SetActorLocation(Destination,false,nullptr,ETeleportType::TeleportPhysics)&&A->GetActorLocation().Equals(Destination,.001);
   const FAnchor During=S47TownAnchors::Get(K);
   bRead=Matches(During,Cm/100.);
   // The floor probe depends on the Seat direction, so check the vertical delta with the Seat at rest.
   FVector Shifted;
   bScene=bSeat||(S47TownAnchors::StageScene(M,K,Shifted)&&Shifted.Equals(Scene+FVector(0,.4,0),.0001));
  }
  FVector Restored;
  const bool bBack=IsValid(A)&&IsValid(C)&&Point()==A&&A->GetRootComponent()==C&&C->IsRegistered()&&C->GetMobility()==Mobility
   &&A->GetActorTransform().Equals(Saved,.001)&&Matches(S47TownAnchors::Get(K),FVector::ZeroVector)
   &&S47TownAnchors::StageScene(M,K,Restored)&&Restored.Equals(Scene,.0001);
  const bool bOk=bMoved&&bRead&&bScene&&bBack;
  AsStep(Name,bOk?TEXT("PASS"):TEXT("FAIL"),FString::Printf(TEXT("UE delta cm %s, moved %d, Get %d, StageScene %s, restored %d"),
   *Cm.ToString(),int32(bMoved),int32(bRead),bSeat?TEXT("checked on restore"):bScene?TEXT("+0.40 m"):TEXT("FAIL"),int32(bBack)));
  return bOk;
 }
 // Standalone game only. Move one live point at a time without refreshing the
 // registry. Check both halves, the actual Stage and the print's glass offset.
 bool AsMoveSaroPoint(US47Main* M,S47SaroAnchors::EAnchor K,bool bSeat)
 {
  using namespace S47SaroAnchors;
  const TCHAR* Kind=bSeat?TEXT("seat"):TEXT("stage");
  const TCHAR* Id=Def(K).Id;
  const FString Name=FString::Printf(TEXT("C move %s %s"),Id,Kind);
  const auto Point=[&]() -> ATargetPoint*
  {
   const auto* E=FS47AnchorRegistry::Get().Find(TEXT("saro"),FName(Kind),FName(Id+5));
   return E&&E->Source==S47AnchorRegistry::ESource::LiveActor?Cast<ATargetPoint>(E->Actor.Get()):nullptr;
  };
  ULevel* Saro=M->Web->SaroLayer?M->Web->SaroLayer->Get():nullptr;
  const FName Key(*FString::Printf(TEXT("S47Anchor.saro.%s.%s"),Kind,Id+5));
  int32 Copies=0;
  for(const ULevel* L:M->Web->GetWorld()->GetLevels())
   if(IsValid(L)&&L->bIsVisible)
    for(const AActor* Candidate:L->Actors)
     if(IsValid(Candidate))for(const FName T:Candidate->Tags)if(T==Key)++Copies;
  ATargetPoint* A=Point();
  USceneComponent* C=IsValid(A)?A->GetRootComponent():nullptr;
  if(!IsValid(C)||!C->IsRegistered()||C->GetAttachParent()||A->GetWorld()!=M->Web->GetWorld()
    ||!Saro||A->GetLevel()!=Saro||Copies!=1||!A->ActorHasTag(Key))
  {
   AsStep(Name,TEXT("FAIL"),TEXT("expected one live target in the bound observatory"));return false;
  }
  const FTransform Saved=A->GetActorTransform();
  const EComponentMobility::Type Mobility=C->GetMobility();
  const FAnchor Before=Get(K);
  const FVector Local=S47Three::ToThree(Saved.GetLocation());
  const FVector Seat(Before.SeatX,Before.SeatM,Before.SeatZ);
  const bool bPrint=K==EAnchor::CtrlGlassHigh;
  const auto CheckPrint=[&](const FVector& At)
  {
   if(!bPrint)return true;
   FVector Printed;
   if(!S47AnchorActs::StageScene(M,S47AnchorActs::EAct::Handprint,Printed))return false;
   const double PaneY=M->Player->FloorY+At.Y-S47GroundCover::SaroLand(At.X,At.Z);
   const double PaneZ=FS47WindowWarn::GlassZ-.05+At.Z-Def(K).StageZ;
   return Printed.Equals(FVector(At.X,PaneY,PaneZ),.0001);
  };
  FVector Scene;
  if(!StageScene(M,K,Scene)||!Before.bLiveSeat||!Before.bLiveStage||Before.bFromMarks
    ||(bSeat ? !FVector2D(Seat.X,Seat.Z).Equals(FVector2D(Local.X,Local.Z),.0001):!Scene.Equals(Local,.0001))
    ||!CheckPrint(Scene))
  {
   AsStep(Name,TEXT("FAIL"),TEXT("SARO gameplay position does not match its target"));return false;
  }
  const auto Matches=[&](const FVector& Delta)
  {
   const FAnchor Now=Get(K);
   const FVector StageDelta=bSeat?FVector::ZeroVector:Delta;
   const FVector SeatDelta=bSeat?Delta:FVector::ZeroVector;
   FVector At;
   return Now.bLiveSeat&&Now.bLiveStage&&!Now.bFromMarks
    &&FVector(Now.SeatX,Now.SeatM,Now.SeatZ).Equals(Seat+SeatDelta,.0001)
    &&FVector(Now.StageX,Now.LiveStageY,Now.StageZ).Equals(Scene+StageDelta,.0001)
    &&StageScene(M,K,At)&&At.Equals(Scene+StageDelta,.0001)
    &&CheckPrint(At);
  };
  const FVector Cm=bSeat?FVector(125,-75,0):FVector(35,20,40);
  const FVector Destination=Saved.GetLocation()+Cm;
  bool bMoved=false,bRead=false;
  {
   ON_SCOPE_EXIT
   {
    if(IsValid(A)&&IsValid(C))
    {
     A->SetActorTransform(Saved,false,nullptr,ETeleportType::TeleportPhysics);
     if(C->GetMobility()!=Mobility)C->SetMobility(Mobility);
    }
   };
   if(Mobility!=EComponentMobility::Movable)C->SetMobility(EComponentMobility::Movable);
   bMoved=A->SetActorLocation(Destination,false,nullptr,ETeleportType::TeleportPhysics)&&A->GetActorLocation().Equals(Destination,.001);
   bRead=Matches(S47Three::ToThree(Cm));
  }
  const bool bBack=IsValid(A)&&IsValid(C)&&Point()==A&&A->GetRootComponent()==C&&C->IsRegistered()&&C->GetMobility()==Mobility
   &&A->GetActorTransform().Equals(Saved,.001)&&Matches(FVector::ZeroVector);
  const bool bOk=bMoved&&bRead&&bBack;
  AsStep(Name,bOk?TEXT("PASS"):TEXT("FAIL"),FString::Printf(TEXT("UE delta cm %s, moved %d, gameplay %d, restored %d"),
   *Cm.ToString(),int32(bMoved),int32(bRead),int32(bBack)));
  return bOk;
 }
 // the player's view on a point (three-space)
 void AsAim(AS47Walker* P,const FVector& Target)
 {
  const FVector D=Target-FVector(P->Pos.X,P->FloorY+P->Eye,P->Pos.Z);
  P->Yaw=FMath::Atan2(-D.X,-D.Z);P->Pitch=FMath::Atan2(D.Y,FVector2D(D.X,D.Z).Size());
 }
 double AsOff(AS47Walker* P,const FVector& Target){return S47Gaze::OffDeg(P->EyeUE(),P->ForwardUE(),S47Three::ToUE(Target));}
 // ANCHOR-FIX6-20261203 (run 5: every A0 sight line stopped "by N149, 6.6 m from the eye", N149 being SARO's control-room shell,
 // 12.6 x 3.2 x 9.6 m at the station): EyeUE/ForwardUE are the camera component's, moved only in the walker's Tick, so in the same
 // tick as a Place they are still where the player was (the control room). Right after a Place: the eye and the view from Pos, FloorY,
 // Eye, Yaw and Pitch (AsAim's terms) instead.
 FVector AsEyeNow(const AS47Walker* P){return S47Three::ToUE(FVector(P->Pos.X,P->FloorY+P->Eye,P->Pos.Z));}
 FVector AsFwdNow(const AS47Walker* P)
 {
  const FVector Eye3(P->Pos.X,P->FloorY+P->Eye,P->Pos.Z);
  const FVector Fwd3(-FMath::Sin(P->Yaw)*FMath::Cos(P->Pitch),FMath::Sin(P->Pitch),-FMath::Cos(P->Yaw)*FMath::Cos(P->Pitch));
  return (S47Three::ToUE(Eye3+Fwd3)-S47Three::ToUE(Eye3)).GetSafeNormal();
 }
 double AsOffNow(const AS47Walker* P,const FVector& Target){return S47Gaze::OffDeg(AsEyeNow(P),AsFwdNow(P),S47Three::ToUE(Target));}
 double AsFlat(const FVector& A,const FVector& B){return FVector2D::Distance(FVector2D(A.X,A.Z),FVector2D(B.X,B.Z));}
 // The crab rig's "head" bone (S47CrabMotion.cpp) on the body standing at FeetUE, in component space: best effort, false when none is found
 bool AsHead(const UWorld* W,const FVector& FeetUE,FQuat& Out)
 {
  for(TObjectIterator<UPoseableMeshComponent> It;It;++It)
  {
   UPoseableMeshComponent* C=*It;
   if(!IsValid(C)||C->GetWorld()!=W||!C->IsVisible()||FVector::Dist(C->GetComponentLocation(),FeetUE)>400.)continue;
   if(C->GetBoneIndex(FName(TEXT("head")))==INDEX_NONE)continue;
   Out=C->GetBoneRotationByName(FName(TEXT("head")),EBoneSpaces::ComponentSpace).Quaternion();
   return true;
  }
  return false;
 }
}

void FS47FreeformTest::StepAnchorShots(double Dt)
{
 using namespace S47AnchorShotsLocal;
 Age+=FMath::Min(Dt,.2);
 const bool Plaza=FParse::Param(FCommandLine::Get(),TEXT("S47PlazaQuickTest"));
 FString BudgetCase,SeedArg;
 const bool BudgetRun=FParse::Value(FCommandLine::Get(),TEXT("S47TownBudget="),BudgetCase);
 const bool StrictTown=Plaza||BudgetRun;
 if(BudgetRun)FParse::Value(FCommandLine::Get(),TEXT("S47TownSeed="),SeedArg);
 const int32 TownSeed=FCString::Atoi(*SeedArg);
 const bool bProbe=BudgetRun&&FParse::Param(FCommandLine::Get(),TEXT("S47TownMidnightProbe"));
 const int32 BudgetIndex=BudgetCase==TEXT("T1")?0:BudgetCase==TEXT("T2")?1:BudgetCase==TEXT("T4")?3:2;
 // ---- the end: the summary file, the log tap let go, one verdict ----
 const auto End=[&](const FString& Why)
 {
  bool bAll=true;int32 Passed=0;
  FString Out=FString::Printf(TEXT("SIGNAL / 47 anchor shots (ANCHOR-SHOTS-20261203), night %d, s47.anchor.Farm %d, s47.gaze.Log %d\nA mesa light: %s\nB lamp edge: %s\n\n"),
   AsNight,S47FarmAnchors::On()?1:0,S47Gaze::LogOn()?1:0,*AsRun.ModeA,*AsRun.ModeB);
  if(AsRun.CMode!=0)Out+=FString::Printf(TEXT("C control room window (s47.anchor.Saro %d): %s\n\n"),S47SaroAnchors::On()?1:0,*AsRun.ModeC);
  if(AsRun.DMode!=0)Out+=FString::Printf(TEXT("D night 1's turn at 00:41 from the window (s47.anchor.Saro %d): %s\n\n"),S47SaroAnchors::On()?1:0,*AsRun.ModeD);
  if(AsRun.TMode!=0)Out+=FString::Printf(TEXT("T Caliche's six anchors (s47.anchor.Town %d): %s\n\n"),S47TownAnchors::On()?1:0,*AsRun.ModeT);
  if(StrictTown)
  {
   Out=BudgetRun?FString::Printf(TEXT("PARTIAL %s seed %d: one live attempt. Clock advanced, walker placed, view steered. Review both frames.\n"),*BudgetCase,TownSeed):TEXT("PARTIAL Plaza only: 22/24/29 at 23:00. Clock advanced, walker placed, director hushed, view steered. No forced grants. Review all six frames.\n");
   bool Images=AsRun.Files.Num()==(BudgetRun?2:6)&&!FScreenshotRequest::IsScreenshotRequested();
   for(const FString& Name:AsRun.Files)
   {
    double L=0.;FString Reason;
    const bool Read=AsLuma(Root/Name,L,Reason);
    Out+=FString::Printf(TEXT("%s mean %.2f %s\n"),*Name,L,*Reason);
    Images&=Read&&L>=AsLumaMin;
   }
   if(BudgetRun)
   {
    if(!Images||AsRun.TI!=1||AsRun.Steps.Num()!=5||AsRun.bSkip||AsRun.bTForced)
     AsStep(TEXT("live coverage"),TEXT("FAIL"),TEXT("one live attempt, five checks and two readable non-black frames required"));
   }
   else if(!Images||AsRun.TI!=3||AsRun.Steps.Num()!=16||AsRun.bSkip)
    AsStep(TEXT("Plaza coverage"),TEXT("FAIL"),TEXT("expected three nights, 16 checks and six readable non-black frames"));
   for(FAsStep& S:AsRun.Steps)if(S.Verdict!=TEXT("PASS"))S.Verdict=TEXT("FAIL");
  }
  for(const FAsStep& S:AsRun.Steps)
  {
   Out+=FString::Printf(TEXT("%-10s %s: %s\n"),*S.Verdict,*S.Name,*S.Detail);
   bAll&=S.Verdict!=TEXT("FAIL");Passed+=S.Verdict==TEXT("PASS")?1:0;
   ++Checks;auto O=S47J::New();S47J::Set(O,TEXT("check"),S.Name+TEXT(": ")+S.Detail);S47J::Set(O,TEXT("pass"),S.Verdict!=TEXT("FAIL"));S47J::Set(O,TEXT("verdict"),S.Verdict);Evidence.Add(MakeShared<FJsonValueObject>(O));
  }
  Out+=TEXT("\npictures:\n");for(const FString& F:AsRun.Files)Out+=FString::Printf(TEXT("  %s %lld bytes\n"),*F,(long long)IFileManager::Get().FileSize(*(Root/F)));
  Out+=TEXT("\nnotes:\n");for(const FString& N:AsRun.Notes)Out+=TEXT("  ")+N+TEXT("\n");
  Out+=TEXT("\nanchor and gaze lines in the log:\n");
  if(AsRun.Tap)for(const FString& L:AsRun.Tap->Copy())Out+=TEXT("  ")+L+TEXT("\n");
  const TCHAR* Result=StrictTown?(bAll?TEXT("PARTIAL"):TEXT("FAIL")):AsRun.bSkip?TEXT("SKIP"):bAll?TEXT("PASS"):TEXT("FAIL");
  Out+=FString::Printf(TEXT("\nresult: %s (%s)\n"),Result,*Why);
  if(!Root.IsEmpty()&&!FFileHelper::SaveStringToFile(Out,*(Root/TEXT("anchor-shots.txt")))&&StrictTown)bAll=false;
  if(AsRun.Tap&&GLog){GLog->RemoveOutputDevice(AsRun.Tap);delete AsRun.Tap;AsRun.Tap=nullptr;}
  if(M&&M->Player)M->Player->Pitch=0;
  if(BudgetRun){Finish(bAll,bAll?Why:Why+TEXT(" (see anchor-shots.txt)"));return;}
  if(M&&M->Freeform&&M->Freeform->Director)M->Freeform->Director->TestHush(false);
  if(Plaza)
  {
   UE_LOG(LogTemp,Display,TEXT("S47: anchor shots Plaza only 22/24/29 (%d steps passed, %s)"),Passed,bAll?TEXT("PARTIAL"):TEXT("FAIL"));
   Finish(bAll,FString::Printf(TEXT("Plaza only: %s (%s)"),bAll?TEXT("PARTIAL"):TEXT("FAIL"),*Why));
   return;
  }
  UE_LOG(LogTemp,Display,TEXT("S47: anchor shots done (%d steps passed, %s)"),Passed,AsRun.bSkip?TEXT("SKIP"):bAll?TEXT("PASS"):TEXT("FAIL"));
  Finish(bAll,FString::Printf(TEXT("anchor shots: %s (%s)"),AsRun.bSkip?TEXT("SKIP"):bAll?TEXT("every step held"):TEXT("a step failed"),*Why));
  FPlatformMisc::RequestExit(false);
 };
 const double Bound=(AsRun.CMode==1?660.:480.)+(AsRun.DMode!=0?300.:0.)+(AsRun.TMode!=0?540.:0.); // (ANCHOR-SHOTS-D: a restart and the clock to 00:41; T: six anchors)
 if(Age>Bound){AsStep(TEXT("time bound"),TEXT("FAIL"),FString::Printf(TEXT("%.0f s passed at stage %d"),Bound,Stage));End(TEXT("time bound"));return;}
 if(!M||!M->Flow||M->Flow->bStarting||S47Startup::Blocking()||!M->Freeform||!M->Freeform->Active()||!M->Web||!M->Web->IsLoaded()||!M->Player||!M->UI||!M->World||!M->Hud||!M->Freeform->FarmSite||!M->Freeform->Director)return;
 if(Hold>0){Hold-=Dt;return;}
 auto& F=*M->Freeform;
 FS47FreeformDirector& D=*F.Director;
 FS47FarmSite& Site=*F.FarmSite;
 AS47Walker* P=M->Player;
 const FVector Feet(P->Pos.X,P->FloorY,P->Pos.Z);
 const auto Lamp=[&](bool bOn){if(M->Night&&M->Night->Flashlight){M->Night->Flashlight->bHave=true;M->Night->Flashlight->Refill();M->Night->Flashlight->bOn=bOn;}};
 const auto Shoot=[&](const FString& Name,const FString& What)
 {
  Shot(Name);AsRun.Files.Add(Name+TEXT(".png"));
  UE_LOG(LogTemp,Display,TEXT("S47: anchor shots: %s.png, %s -> %s/%s.png"),*Name,*What,*Root,*Name);
 };
 const auto AsIn=[&](){return S47FarmAnchors::PlayerIndoors(M);}; // (ANCHOR-FIX4: every A picture must be outdoors)
 const auto Clear=[&](){M->UI->Close(true);if(M->Hud->HasModal())M->Hud->CloseModal();};
 const auto ToClock=[&](double Hour)->bool
 {
  const double Want=double(AsNight-1)*86400.+Hour*3600.;
  if(Want>F.Clock())F.TestAdvance(Want-F.Clock());
  return FS47FreeformSession::NightOf(F.Clock())==AsNight;
 };
 const auto Heard=[&](const TCHAR* Sub){return AsRun.Tap?AsRun.Tap->Find(Sub,AsRun.TapFrom):FString();};
 const auto Mark=[&](){AsRun.TapFrom=AsRun.Tap?AsRun.Tap->Num():0;};
 const int32 Night=FS47FreeformSession::NightOf(F.Clock());
 const double HourNow=FMath::Fmod(F.Clock(),86400.)/3600.;

 // ---- 0: the folder, the switches, the log tap, the night ----
 if(Stage==0)
 {
  if(Age<4)return;
  FString Dir;FParse::Value(FCommandLine::Get(),TEXT("S47AnchorShots="),Dir);
  AsRun=FAsRun();
  if(Dir.IsEmpty()){AsStep(TEXT("setup"),TEXT("FAIL"),TEXT("-S47AnchorShots=<dir> names a folder"));End(TEXT("no folder"));return;}
  if(StrictTown)
  {
   FString User,Only;
   FParse::Value(FCommandLine::Get(),TEXT("UserDir="),User);
   FPaths::NormalizeDirectoryName(User);
   const FString Base=FPaths::GetPath(User);
   UWorld* World=M->Web->GetWorld();
   if(!Base.StartsWith(BudgetRun?TEXT("/tmp/s47-budget-"):TEXT("/tmp/s47-plaza-"),ESearchCase::CaseSensitive)||FPaths::GetPath(Base)!=TEXT("/tmp")
      ||User!=(Base/TEXT("run"))||Dir!=(Base/TEXT("shots"))||IFileManager::Get().DirectoryExists(*Dir)
      ||!World||World->WorldType!=EWorldType::Game||(!S47CountyMap::IsCountyE(World)&&World->GetOutermost()->GetName()!=S47CountyMap::Main)
      ||!M->Flow->bDevRun||!S47TownAnchors::On()||!S47Gaze::LogOn()||!S47LoudSlots::On()
      ||(BudgetRun&&(Plaza||M->Flow->CaseId!=0||D.IsHushed()||F.Day()!=1||F.Clock()>=19*3600.||M->World->Area!=TEXT("saro")
         ||TownSeed<1||SeedArg!=FString::FromInt(TownSeed)||!S47NightBudget::On()||!S47NightShape::On()||!S47NightTally::OneTallyOn()))
      ||!FParse::Value(FCommandLine::Get(),TEXT("S47AnchorShotsT="),Only)||Only!=TEXT("only"))
   {
    if(BudgetRun){AsStep(TEXT("live setup"),TEXT("FAIL"),TEXT("require fresh /tmp/s47-budget-*/run and sibling shots, Main case 0 and enabled gates"));End(TEXT("invalid town setup"));return;}
    AsStep(TEXT("Plaza setup"),TEXT("FAIL"),TEXT("requires fresh /tmp/s47-plaza-*/run and sibling shots, Main, town-only, gaze and loud slots"));
    End(TEXT("invalid Plaza setup"));return;
   }
  }
#if PLATFORM_LINUX
  if(BudgetRun&&::mkdir(TCHAR_TO_UTF8(*Dir),0700)!=0)
  {AsStep(TEXT("live setup"),TEXT("FAIL"),TEXT("cannot create exclusive shots directory"));End(TEXT("unsafe shots"));return;}
#endif
  Root=FPaths::ConvertRelativePathToFull(Dir);if(!BudgetRun)IFileManager::Get().MakeDirectory(*Root,true);
  AsRun.Tap=new FAsTap();AsRun.Tap->bDirectTown=BudgetRun;if(GLog)GLog->AddOutputDevice(AsRun.Tap);
  UE_LOG(LogTemp,Display,TEXT("S47: anchor shots dir: %s"),*Root);
  {
   FString CArg;
   AsRun.CMode=FParse::Value(FCommandLine::Get(),TEXT("S47AnchorShotsC="),CArg)&&CArg==TEXT("only")?2:FParse::Param(FCommandLine::Get(),TEXT("S47AnchorShotsC"))?1:0;
   FString DArg;
   AsRun.DMode=FParse::Value(FCommandLine::Get(),TEXT("S47AnchorShotsD="),DArg)&&DArg==TEXT("only")?2:FParse::Param(FCommandLine::Get(),TEXT("S47AnchorShotsD"))?1:0;
   FString TArg;
   AsRun.TMode=FParse::Value(FCommandLine::Get(),TEXT("S47AnchorShotsT="),TArg)&&TArg==TEXT("only")?2:FParse::Param(FCommandLine::Get(),TEXT("S47AnchorShotsT"))?1:0;
  }
  if(FParse::Param(FCommandLine::Get(),TEXT("S47SaroAnchorMoveTest")))
  {
   UWorld* World=M->Web->GetWorld();
   if(AsRun.CMode!=2||AsRun.DMode||AsRun.TMode||!World||World->WorldType!=EWorldType::Game||!M->Flow->bDevRun||!S47SaroAnchors::On())
   {
    AsStep(TEXT("C move setup"),TEXT("FAIL"),TEXT("requires -S47AnchorShotsC=only, standalone developer run and enabled SARO anchors"));
    End(TEXT("SARO move prerequisites"));return;
   }
  }
  if(FParse::Param(FCommandLine::Get(),TEXT("S47TownAnchorMoveTest")))
  {
   UWorld* World=M->Web->GetWorld();
   if(AsRun.TMode!=2||!World||World->WorldType!=EWorldType::Game||!M->Flow->bDevRun||!S47TownAnchors::On())
   {
    AsStep(TEXT("T move setup"),TEXT("FAIL"),TEXT("requires -S47AnchorShotsT=only, standalone developer run and enabled town anchors"));
    End(TEXT("town move prerequisites"));return;
   }
  }
  if(AsRun.TMode==2)
  {
   // ANCHOR-TOWN-20261204: T alone, A to D not run
   AsRun.ModeA=AsRun.ModeB=TEXT("not run (-S47AnchorShotsT=only)");
   if(AsRun.CMode!=0||AsRun.DMode!=0){AsRun.CMode=AsRun.DMode=0;AsNote(TEXT("-S47AnchorShotsT=only: parts C and D not run"));}
   AsRun.bGazeLog=S47Gaze::LogOn();
   if(BudgetRun)
   {
    int32 Church=0,Field=0;
    if(bProbe)
    {
     if(F.Seed()!=485430||TownSeed!=485430||!F.WeekChurch||!F.WeekField||!F.RulesLive()||S47NightTally::Seed(0)!=TownSeed||RestorePatch)
     {AsStep(TEXT("live setup"),TEXT("FAIL"),TEXT("seed must come from new game"));End(TEXT("new game seed"));return;}
     Church=F.WeekChurch->PlannedNight();Field=F.WeekField->PlannedNight();
    }
    else
    {
     RestorePatch=[TownSeed](const S47J::FObj& State)
     {
      if(auto Session=S47J::Obj(State,TEXT("freeform")))S47J::Set(Session,TEXT("jobSeed"),TownSeed);
     };
    }
    if(!Restore(TEXT("town-seed")))
    {
     if(AsRun.Tap&&GLog){GLog->RemoveOutputDevice(AsRun.Tap);delete AsRun.Tap;AsRun.Tap=nullptr;}
     return;
    }
    if(bProbe&&(!M->Freeform||M->Freeform->Seed()!=TownSeed||!M->Freeform->WeekChurch||!M->Freeform->WeekField
       ||M->Freeform->WeekChurch->PlannedNight()!=Church||M->Freeform->WeekField->PlannedNight()!=Field
       ||!M->Freeform->RulesLive()||Church!=9||Field!=26||S47NightTally::Seed(0)!=TownSeed))
    {AsStep(TEXT("live setup"),TEXT("FAIL"),TEXT("restored seed or plans"));End(TEXT("restored plans"));return;}
    if(bProbe)
    {
     // A separate upper bound. No changes to Tonight(), no live claims or queued events.
     const FAsTownRow& Row=BudgetOnly[BudgetIndex];
     const int32 N=Row.Night;
     const S47TownAnchors::FDef& Def=S47TownAnchors::Def(Row.K);
     int32 Eligible=0;
     for(int32 Sample=1;Sample<=1024;++Sample)
     {
      const int32 Plan=FS47WeekCaseChurch::PlanNight(Sample,0);
      S47LoudSlots::FNight Local;
      Local.Begin(N-1,S47LoudSlots::Slots(N-1),nullptr,Plan==N-1);
      Local.Begin(N,S47LoudSlots::Slots(N),nullptr,Plan==N);
      const bool Calm=S47NightBudget::Calm(FS47NightRhythm::Quiet(Sample,N),N,Plan==N,Local.bAfterOwn);
      Local.UseBudget(S47NightBudget::BudgetFor(N,Calm));
      if(S47TownAnchors::OpenOn(Def,N,0.)&&Local.May(S47LoudSlots::ESys::Glimpse,Def.Id,24.,false))++Eligible;
     }
     AsNote(FString::Printf(TEXT("conditional budget ceiling %s initial church plan only seeds 1..1024 eligible %d, no other claims"),*BudgetCase,Eligible));
    }
    if(bProbe)AsNote(FString::Printf(TEXT("searched probe restored seed %d church %d field %d, clock skip only, not frequency"),TownSeed,Church,Field));
    Go(100,2.);return;
   }
   Go(FParse::Param(FCommandLine::Get(),TEXT("S47TownAnchorMoveTest"))?120:100,.5);return;
  }
  if(AsRun.DMode==2)
  {
   // ANCHOR-SHOTS-D-20261203: D alone, A, B and C not run
   AsRun.ModeA=AsRun.ModeB=TEXT("not run (-S47AnchorShotsD=only)");
   if(AsRun.CMode!=0){AsRun.CMode=0;AsNote(TEXT("-S47AnchorShotsD=only: part C not run"));}
   AsRun.bGazeLog=S47Gaze::LogOn();
   Go(80,.5);return;
  }
  if(AsRun.CMode==2)
  {
   // ANCHOR-SARO-20261203: C alone, A and B not run
   AsRun.ModeA=AsRun.ModeB=TEXT("not run (-S47AnchorShotsC=only)");
   AsRun.bGazeLog=S47Gaze::LogOn();
   Clear();Lamp(false);
   if(M->World->bDriving)M->World->StopDriving();
   if(M->World->Area!=TEXT("saro"))M->World->Enter(TEXT("saro"));
   if(!ToClock(AsHourA)){AsStep(TEXT("setup"),TEXT("FAIL"),TEXT("the clock did not reach night 8"));End(TEXT("the clock"));return;}
   Go(60,1.);return;
  }
  if(!S47FarmAnchors::On())
  {
   AsRun.bSkip=true;AsRun.ModeA=AsRun.ModeB=TEXT("SKIP (s47.anchor.Farm 0)");
   AsStep(TEXT("A mesa light"),TEXT("SKIP"),TEXT("s47.anchor.Farm is 0: the anchors are off, nothing started"));
   AsStep(TEXT("B lamp edge"),TEXT("SKIP"),TEXT("s47.anchor.Farm is 0: the anchors are off, nothing started"));
   End(TEXT("s47.anchor.Farm 0"));return;
  }
  AsRun.bGazeLog=S47Gaze::LogOn();
  if(!AsRun.bGazeLog)AsNote(TEXT("s47.gaze.Log is 0: no gaze lines will be written; the gaze steps are SKIP"));
  Clear();Lamp(false);
  if(M->World->bDriving)M->World->StopDriving();
  if(M->World->Area!=TEXT("saro"))M->World->Enter(TEXT("saro"));
  const bool bClock=ToClock(AsHourA);
  AsNote(FString::Printf(TEXT("clock night %d %.2f h (wanted night %d %.2f h), seed %d, day %d"),FS47FreeformSession::NightOf(F.Clock()),FMath::Fmod(F.Clock(),86400.)/3600.,AsNight,AsHourA,F.Seed(),F.Day()));
  if(!bClock){AsStep(TEXT("setup"),TEXT("FAIL"),TEXT("the clock did not reach night 8"));End(TEXT("the clock"));return;}
  Go(10,1.);return;
 }

 // ======== A: farm:mesa_light ========
 // ---- 10: the player on the Seat, facing away from the mesa ----
 if(Stage==10)
 {
  Clear();
  if(M->World->bDriving)M->World->StopDriving();
  if(D.Busy()){AsNote(FString::Printf(TEXT("A: the director had %s under way; ended for the test (CancelForTest)"),*D.ActiveEvent()));D.CancelForTest();}
  const S47FarmAnchors::FAnchor A=S47FarmAnchors::Get(S47FarmAnchors::EAnchor::MesaLight);
  const FVector2D SeatC(A.SeatX,A.SeatZ);
  // ANCHOR-FIX4-20261203 (run 3 stood the player inside the farmhouse): a point of the Seat verified outdoors. Rings round the Seat's
  // middle, nearest first: not indoors there nor 4 m round it (S47FarmAnchors::IndoorsAt: the house's walls, a roof over the eye), the
  // ground under the feet, and a clear sight line (S47Gaze::ClearTo) from the eye to where the lights will hold (MesaHoldTarget).
  AsRun.StageScene=S47OpenLand::FromRoad(M->Web->Area(),A.StageX,A.StageZ);
  bool bFound=false;int32 Tried=0;FString Found;
  int32 NIn=0,NRound=0,NGround=0,NSight=0; // (ANCHOR-FIX5: why each point was refused)
  TArray<FString> Blocks; // the first few sight lines refused, with what stopped them
  for(int32 Ring=0;Ring<=20&&!bFound;++Ring)
  {
   const double Rad=Ring*4.;
   const int32 Spokes=Ring==0?1:16;
   for(int32 Sp=0;Sp<Spokes&&!bFound;++Sp)
   {
    const double Ang=Sp*2.*UE_DOUBLE_PI/Spokes;
    const FVector2D Cand=SeatC+FVector2D(FMath::Cos(Ang),FMath::Sin(Ang))*Rad;
    if(!S47FarmAnchors::OnSeat(A,Cand.X,Cand.Y))continue;
    ++Tried;
    const FVector CandScene=S47OpenLand::FromRoad(M->Web->Area(),Cand.X,Cand.Y);
    P->Place(CandScene.X,CandScene.Z,P->Yaw);
    const FVector CFeet(P->Pos.X,P->FloorY,P->Pos.Z);
    if(S47FarmAnchors::PlayerIndoors(M)){++NIn;continue;}
    bool bRound=false;
    for(const FVector& Off:{FVector(4,0,0),FVector(-4,0,0),FVector(0,0,4),FVector(0,0,-4)})bRound|=S47FarmAnchors::IndoorsAt(M,CFeet+Off);
    if(bRound){++NRound;continue;}
    FHitResult GHit;FCollisionQueryParams GQ(SCENE_QUERY_STAT(S47AnchorShotsGround),true);
    const bool bGround=M->Web->GetWorld()&&M->Web->GetWorld()->LineTraceSingleByChannel(GHit,S47Three::ToUE(CFeet+FVector(0,2,0)),S47Three::ToUE(CFeet-FVector(0,4,0)),ECC_Visibility,GQ);
    if(!bGround){++NGround;continue;}
    FVector HoldAt=FVector::ZeroVector;
    S47Gaze::FBlock Bk;
    if(!S47FarmAnchors::MesaHoldTarget(M,HoldAt)||!S47Gaze::ClearToWhy(M->Web,AsEyeNow(P),S47Three::ToUE(HoldAt),TArrayView<UPrimitiveComponent* const>(),500.,&Bk))
    {
     ++NSight;
     if(Blocks.Num()<6)Blocks.Add(FString::Printf(TEXT("ring %.0f m spoke %d: hold %.0f m up over the feet, %.0f m off; stopped in the %s pass by %s, %.1f m from the eye"),
      Rad,Sp,HoldAt.Y-CFeet.Y,AsFlat(HoldAt,CFeet),*Bk.Pass,*Bk.What,Bk.FromEyeM));
     continue;
    }
    bFound=true;AsRun.StandRoad=Cand;
    Found=FString::Printf(TEXT("ring %.0f m, spoke %d; ground %s"),Rad,Sp,GHit.GetComponent()?*GHit.GetComponent()->GetName():TEXT("?"));
   }
  }
  AsNote(FString::Printf(TEXT("A0: %d points of the Seat tried: %d indoors, %d indoors 4 m round, %d no ground, %d sight blocked"),Tried,NIn,NRound,NGround,NSight));
  for(const FString& Bl:Blocks)AsNote(TEXT("A0 sight: ")+Bl);
  if(!bFound)
  {
   AsStep(TEXT("A0 on the Seat, outdoors"),TEXT("FAIL"),FString::Printf(TEXT("no point of the Seat (%d tried) is outdoors with the ground under it and a clear line to where the lights hold"),Tried));
   Go(30,.5);return;
  }
  const FVector Stand=S47OpenLand::FromRoad(M->Web->Area(),AsRun.StandRoad.X,AsRun.StandRoad.Y);
  P->Place(Stand.X,Stand.Z,P->Yaw);
  const FVector Here(P->Pos.X,P->FloorY,P->Pos.Z);
  AsAim(P,Here+FVector(Here.X-AsRun.StageScene.X,0,Here.Z-AsRun.StageScene.Z).GetSafeNormal()*50.+FVector(0,P->Eye,0)); // away from the mesa, level
  double Rx=0,Rz=0;const bool bRoad=S47OpenLand::RoadOf(M->Web->Area(),P->Pos.X,P->Pos.Z,Rx,Rz);
  const bool bSeat=bRoad&&S47FarmAnchors::OnSeat(A,Rx,Rz);
  const bool bIn=S47FarmAnchors::PlayerIndoors(M);
  AsStep(TEXT("A0 on the Seat, outdoors"),bSeat&&!bIn?TEXT("PASS"):TEXT("FAIL"),FString::Printf(TEXT("road %.1f %.1f, %.1f m from the Seat's middle (radius %.0f, %s), indoors %d, %s (%d points tried), area %s, stage road %.0f %.0f, facing away from it (%.0f deg off)"),
   Rx,Rz,FVector2D::Distance(FVector2D(Rx,Rz),SeatC),A.SeatM,A.bFromMarks?TEXT("from the marks"):TEXT("the farm's own geometry"),bIn?1:0,*Found,Tried,*M->Web->Area(),A.StageX,A.StageZ,AsOffNow(P,AsRun.StageScene)));
  if(bIn){Go(30,.5);return;}
  Go(11,1.);return;
 }
 // ---- 11: farm_lights, unforced first ----
 if(Stage==11)
 {
  // the director's own scheduler: tonight a night for lights at its next tick (TestLightsTonight); it throws farm or town and draws
  // the place itself (ANCHOR-YARD-20261203: from the yard's Seat the farm may be drawn); every gate of Eligible (unforced) holds
  Mark();
  if(D.Busy()){AsNote(FString::Printf(TEXT("A: the director had %s under way; ended for the test (CancelForTest)"),*D.ActiveEvent()));D.CancelForTest();}
  D.TestLightsTonight();
  AsNote(FString::Printf(TEXT("A: TestLightsTonight at %.2f h: the scheduler may start lights at its next tick (preview farm_lights place: '%s')"),HourNow,*D.PreviewPlace(TEXT("farm_lights"))));
  Go(111,0);return;
 }
 if(Stage==111)
 {
  bool bStarted=false;
  if(D.ActiveEvent()==TEXT("farm_lights"))
  {
   bStarted=true;
   AsRun.ModeA=FString::Printf(TEXT("natural (the director's scheduler: StartPendingNightChoice, Eligible unforced, PickLightPlace, Start, Apply and LoudSlots; over %s)"),*D.EventPlace());
  }
  else if(!D.ActiveEvent().IsEmpty()||Age-At>10)
  {
   AsNote(FString::Printf(TEXT("A: the scheduler gave %s in %.1f s (busy %d, held %d, first shift %d, save block '%s', hour %.2f, lights drawn for night %d); FORCED follows"),
    D.ActiveEvent().IsEmpty()?TEXT("nothing"):*D.ActiveEvent(),Age-At,D.Busy()?1:0,F.Held()?1:0,F.InTutorial()?1:0,*M->Flow->FreeformSaveBlock(),HourNow,D.LightsDrawnNight()));
   if(D.Busy())D.CancelForTest();
   bStarted=D.ForceAt(TEXT("farm_lights"),TEXT("farm"));
   AsRun.ModeA=bStarted?FString(TEXT("FORCED (F10's ForceAt farm_lights at farm: Start forced; Apply and LoudSlots as in play)")):FString(TEXT("FORCED start refused too"));
   AsNote(FString::Printf(TEXT("A: FORCED ForceAt(farm_lights, farm): %s"),bStarted?TEXT("started"):TEXT("refused")));
  }
  else return;
  if(!bStarted||D.ActiveEvent()!=TEXT("farm_lights"))
  {
   AsStep(TEXT("A1 farm_lights started"),TEXT("FAIL"),FString::Printf(TEXT("%s; event now '%s'"),*AsRun.ModeA,*D.ActiveEvent()));
   Go(30,.5);return;
  }
  AsStep(TEXT("A1 farm_lights started"),TEXT("PASS"),FString::Printf(TEXT("%s, over %s, its first place %.0f m off"),*AsRun.ModeA,*D.EventPlace(),AsFlat(D.EventAnchor(),Feet)));
  if(AsRun.ModeA.StartsWith(TEXT("natural")))
  {
   const FString Yard=Heard(TEXT("the lights come to the yard's own sky"));
   AsStep(TEXT("A1b the draw chose the yard's own sky"),!Yard.IsEmpty()&&D.EventPlace()==TEXT("farm")?TEXT("PASS"):TEXT("FAIL"),Yard.IsEmpty()?FString::Printf(TEXT("no yard line; place %s"),*D.EventPlace()):Yard.TrimStartAndEnd());
  }
  Go(12,0);return;
 }
 // ---- 12: until "the lights are in place" ----
 if(Stage==12)
 {
  const FString Line=Heard(TEXT("the lights are in place"));
  if(Line.IsEmpty())
  {
   if(D.ActiveEvent()!=TEXT("farm_lights")||Age-At>40)
   {
    AsStep(TEXT("A2 lights in place"),TEXT("FAIL"),FString::Printf(TEXT("no 'the lights are in place' in %.0f s (event '%s', lights %.0f m off, engaged line: %s)"),Age-At,*D.ActiveEvent(),AsFlat(D.EventAnchor(),Feet),
     Heard(TEXT("toward the mesa")).IsEmpty()?TEXT("none"):TEXT("seen")));
    if(D.ActiveEvent()==TEXT("farm_lights"))D.CancelForTest();
    Go(30,.5);return;
   }
   return;
  }
  AsRun.bInPlace=true;
  AsStep(TEXT("A2 lights in place"),!AsIn()?TEXT("PASS"):TEXT("FAIL"),FString::Printf(TEXT("%.1f m off flat, %.1f m up over the player's feet, after %.1f s, indoors %d"),AsFlat(D.EventAnchor(),Feet),D.EventAnchor().Y-Feet.Y,Age-At,AsIn()?1:0));
  Go(13,8.);return; // (they fade in over 12 s of the act; still well inside its 20 s wait)
 }
 // ---- 13: a1_away, the lights behind the player ----
 if(Stage==13)
 {
  const double Off=AsOff(P,D.EventAnchor());
  const bool bOut=Off>S47Gaze::GlanceDeg;
  Shoot(TEXT("a1_away"),FString::Printf(TEXT("lights %.0f deg off the view, %.0f m"),Off,AsFlat(D.EventAnchor(),Feet)));
  AsStep(TEXT("A3 a1_away: lights out of view"),bOut&&!AsIn()?TEXT("PASS"):TEXT("FAIL"),FString::Printf(TEXT("%.0f deg off the view (more than %.0f wanted), %.1f m off, indoors %d"),Off,S47Gaze::GlanceDeg,AsFlat(D.EventAnchor(),Feet),AsIn()?1:0));
  Go(14,.3);return;
 }
 // ---- 14, 15: the view on the Stage, held 3 s; a2_stage ----
 if(Stage==14){AsAim(P,D.EventAnchor());Go(15,0);return;}
 if(Stage==15)
 {
  if(Age-At<3.){AsAim(P,D.EventAnchor());return;}
  const double Off=AsOff(P,D.EventAnchor());
  Shoot(TEXT("a2_stage"),FString::Printf(TEXT("lights %.1f deg off the view, %.0f m"),Off,AsFlat(D.EventAnchor(),Feet)));
  AsStep(TEXT("A4 a2_stage: looking at the lights 3 s"),Off<=S47Gaze::SeenDeg&&!AsIn()?TEXT("PASS"):TEXT("FAIL"),FString::Printf(TEXT("%.1f deg off the view, %.1f m off flat; risen already: %s; indoors %d"),Off,AsFlat(D.EventAnchor(),Feet),Heard(TEXT("the lights go up")).IsEmpty()?TEXT("no"):TEXT("yes"),AsIn()?1:0));
  Go(16,.3);return;
 }
 // ---- 16: until they go up (the view kept on them) ----
 if(Stage==16)
 {
  const FString Line=Heard(TEXT("the lights go up"));
  if(Line.IsEmpty())
  {
   if(D.ActiveEvent()!=TEXT("farm_lights")||Age-At>25){AsStep(TEXT("A5 the rise"),TEXT("FAIL"),FString::Printf(TEXT("no 'the lights go up' in %.0f s (event '%s')"),Age-At,*D.ActiveEvent()));Go(19,0);return;}
   AsAim(P,D.EventAnchor());return;
  }
  AsRun.bRose=true;
  const bool bSeen=Line.Contains(TEXT("(seen"));
  AsStep(TEXT("A5 the rise"),bSeen&&!AsIn()?TEXT("PASS"):TEXT("FAIL"),FString::Printf(TEXT("%s; indoors %d"),*Line.TrimStartAndEnd(),AsIn()?1:0));
  Go(17,.5);return;
 }
 if(Stage==17){AsAim(P,D.EventAnchor()+FVector(0,18,0));Go(18,0);return;} // (half a second up: the lowest some 10 m over where they hung)
 if(Stage==18){Shoot(TEXT("a3_rise"),TEXT("the lights going straight up"));AsStep(TEXT("A5b a3_rise outdoors"),!AsIn()?TEXT("PASS"):TEXT("FAIL"),FString::Printf(TEXT("indoors %d"),AsIn()?1:0));Go(19,.5);return;}
 // ---- 19: the gaze line and the act's end ----
 if(Stage==19)
 {
  const FString Gz=Heard(TEXT("S47: gaze farm:mesa_light"));
  if((Gz.IsEmpty()||D.ActiveEvent()==TEXT("farm_lights"))&&Age-At<10)return;
  if(!AsRun.bGazeLog)AsStep(TEXT("A6 gaze line"),TEXT("SKIP"),TEXT("s47.gaze.Log 0"));
  else AsStep(TEXT("A6 gaze line 'S47: gaze farm:mesa_light seen'"),Gz.Contains(TEXT("S47: gaze farm:mesa_light seen"))?TEXT("PASS"):TEXT("FAIL"),Gz.IsEmpty()?FString(TEXT("no gaze line for farm:mesa_light")):Gz.TrimStartAndEnd());
  AsNote(FString::Printf(TEXT("A: the act %s; event now '%s'"),D.ActiveEvent().IsEmpty()?TEXT("finished"):TEXT("still under way"),*D.ActiveEvent()));
  Go(30,1.);return;
 }

 // ======== B: farm:lamp_edge ========
 // ---- 30: the act gone, a later hour (the barn the lights armed has its turn first) ----
 if(Stage==30)
 {
  Clear();
  if(D.Busy()){AsNote(FString::Printf(TEXT("B: the director had %s under way; ended for the test (CancelForTest)"),*D.ActiveEvent()));D.CancelForTest();}
  if(M->World->bDriving)M->World->StopDriving();
  if(!ToClock(AsHourB)){AsStep(TEXT("B setup"),TEXT("FAIL"),TEXT("the clock left night 8"));End(TEXT("the clock"));return;}
  D.TestHush(true); // (the director starts nothing of its own on top of the visit: its quiet gate; the visit's own gates are untouched)
  AsNote(TEXT("B: the director hushed (TestHush) so that none of its own events closes the visit's quiet gate"));
  Go(31,1.5);return;
 }
 // ---- 31: the farm armed by its own ArmFarm, the player 6 m from the marks with the lamp lit; the kind the Pale One ----
 if(Stage==31)
 {
  Clear();
  if(D.Busy()){AsNote(FString::Printf(TEXT("B: %s under way again; ended (CancelForTest)"),*D.ActiveEvent()));D.CancelForTest();}
  Site.ArmFarm(F.Clock());
  const FVector C=Site.Centre();
  P->Place(C.X+6,C.Z+6,P->Yaw);
  AsAim(P,C);Lamp(true);
  const S47FarmAnchors::FAnchor E=S47FarmAnchors::Get(S47FarmAnchors::EAnchor::LampEdge);
  double Rx=0,Rz=0;const bool bRoad=S47OpenLand::RoadOf(M->Web->Area(),P->Pos.X,P->Pos.Z,Rx,Rz);
  const bool bSeat=bRoad&&S47FarmAnchors::OnSeat(E,Rx,Rz);
  AsStep(TEXT("B0 on the Seat, lamp on"),bSeat&&M->Night&&M->Night->Flashlight&&M->Night->Flashlight->bOn?TEXT("PASS"):TEXT("FAIL"),FString::Printf(TEXT("road %.1f %.1f, %.1f m from the Seat's middle (radius %.0f), %.1f m from the marks, place %s, night %d %.2f h, their hours %d"),
   Rx,Rz,FVector2D::Distance(FVector2D(Rx,Rz),FVector2D(E.SeatX,E.SeatZ)),E.SeatM,AsFlat(C,FVector(P->Pos.X,P->FloorY,P->Pos.Z)),*Site.PlaceId(),Night,HourNow,F.TheirHoursNow(F.Clock(),F.AwayOutdoorsNow())?1:0));
  Site.TestRollWho(0.f); // (the kind only: a roll of 0 is the Pale One at every place, FS47FarmSite::PickWho; F10's "as in play")
  Mark();AsRun.Tries=0;
  if(Site.VisitStage()==0)AsRun.ModeB=TEXT("natural (ArmFarm, then the visit's own gates: dark, quiet, their hours, 12 s dwell, the rhythm; kind by TestRollWho(0))");
  else
  {
   AsNote(FString::Printf(TEXT("B: the arm's own dice left nothing to come (visit stage %d); FORCED: TestReadyVisit"),Site.VisitStage()));
   Site.TestReadyVisit();AsRun.Tries=1;
   AsRun.ModeB=TEXT("FORCED (F10's TestReadyVisit after ArmFarm: past the arm's dice and the near-contact refusals; the dwell and the rest as in play; kind by TestRollWho(0))");
  }
  Go(32,0);return;
 }
 // ---- 32: until the visit has begun ----
 if(Stage==32)
 {
  if(Site.VisitStage()>=1&&Site.VisitStage()<=3)
  {
   AsStep(TEXT("B1 the visit"),Site.VisitKind()==1?TEXT("PASS"):TEXT("FAIL"),FString::Printf(TEXT("%s; kind %d (1 the Pale One), %s"),*AsRun.ModeB,Site.VisitKind(),*Heard(TEXT("site visit begins")).TrimStartAndEnd()));
   if(Site.VisitKind()!=1){Go(50,.5);return;}
   Go(33,0);return;
  }
  // the dwell is 12 s at most 55 m off: keep the player where they are, looking at the marks
  if(Age-At<30)return;
  if(AsRun.Tries==0)
  {
   AsNote(FString::Printf(TEXT("B: no visit in 30 s by its own gates (stage %d, director '%s', their hours %d, hushed %d); FORCED: TestReadyVisit"),Site.VisitStage(),*D.ActiveEvent(),F.TheirHoursNow(F.Clock(),F.AwayOutdoorsNow())?1:0,Site.VisitHushed()?1:0));
   Site.TestRollWho(0.f);Site.TestReadyVisit();AsRun.Tries=1;
   AsRun.ModeB=TEXT("FORCED (F10's TestReadyVisit: past the near-contact refusals; the dwell and the rest as in play; kind by TestRollWho(0))");
   Go(32,0);return;
  }
  if(AsRun.Tries==1)
  {
   AsNote(FString::Printf(TEXT("B: still no visit (stage %d); FORCED: TestVisit(1)"),Site.VisitStage()));
   Site.TestVisit(1);AsRun.Tries=2;
   AsRun.ModeB=TEXT("FORCED (TestVisit(1): a visit now past the dice and the dwell, the player counted noticed)");
   Go(32,0);return;
  }
  AsStep(TEXT("B1 the visit"),TEXT("FAIL"),FString::Printf(TEXT("no visit began, forced or not (stage %d)"),Site.VisitStage()));
  Go(50,.2);return;
 }
 // ---- 33: until it stands at the lamp's edge ----
 if(Stage==33)
 {
  const FString Line=Heard(TEXT("stands at the edge of the lamp"));
  const FString Drop=Heard(TEXT("farm:lamp_edge: dropped"));
  if(Line.IsEmpty())
  {
   if(!Drop.IsEmpty()||!(Site.VisitStage()>=1&&Site.VisitStage()<=3)||Age-At>45)
   {
    AsStep(TEXT("B2 at the lamp's edge"),TEXT("FAIL"),FString::Printf(TEXT("not begun in %.0f s (visit stage %d, body out %d, %s)"),Age-At,Site.VisitStage(),Site.VisitBodyEye().IsSet()?1:0,Drop.IsEmpty()?TEXT("no drop line"):*Drop.TrimStartAndEnd()));
    Go(50,.2);return;
   }
   return;
  }
  AsRun.EdgeFeet=Site.BodyFeetNow();
  {
   // ANCHOR-FIX2-20261203: where the lamp's pool ends now (S47FarmAnchors::LampEdgeNow), give or take its step across and the ground
   FVector EdgeAimNow=FVector::ZeroVector;bool bEdgeLitNow=false;
   const double EdgeWant=S47FarmAnchors::LampEdgeNow(M,EdgeAimNow,bEdgeLitNow);
   const double EdgeGot=AsFlat(AsRun.EdgeFeet,Feet);
   AsStep(TEXT("B2 at the lamp's edge"),FMath::Abs(EdgeGot-EdgeWant)<=1.5?TEXT("PASS"):TEXT("FAIL"),FString::Printf(TEXT("%.1f m from the player (the pool's edge %.1f m, lamp %s, 1.5 m allowed); %s"),EdgeGot,EdgeWant,bEdgeLitNow?TEXT("lit"):TEXT("off"),*Line.TrimStartAndEnd()));
  }
  AsAim(P,AsRun.EdgeFeet+FVector(0,.45,0)); // (it stood out of view; the view, and the lamp with it, swept to it)
  Go(34,1.5);return; // (held on it: S47Gaze's "seen" is 1 s within 15 degrees)
 }
 // ---- 34: b1_watched; it must not have moved ----
 if(Stage==34)
 {
  const FVector Now=Site.BodyFeetNow();
  const double Moved=FVector::Dist(Now,AsRun.EdgeFeet);
  const double Off=AsOff(P,Now+FVector(0,.45,0));
  AsRun.bHead0=AsHead(M->Web->GetWorld(),S47Three::ToUE(Now),AsRun.Head0);
  Shoot(TEXT("b1_watched"),FString::Printf(TEXT("the Pale One %.1f m off, %.1f deg off the view, moved %.3f m"),AsFlat(Now,Feet),Off,Moved));
  AsStep(TEXT("B3 b1_watched: still while watched"),Moved<.05?TEXT("PASS"):TEXT("FAIL"),FString::Printf(TEXT("moved %.3f m in 1.5 s looked at (%.1f deg off the view), %.1f m off"),Moved,Off,AsFlat(Now,Feet)));
  AsRun.EdgeFeet=Now;
  Go(35,.3);return;
 }
 // ---- 35, 36: looked away 4 s, then back ----
 if(Stage==35){AsAim(P,Feet-(AsRun.EdgeFeet-Feet)+FVector(0,P->Eye,0));Go(36,4.);return;}
 if(Stage==36)
 {
  const double Off=AsOff(P,AsRun.EdgeFeet+FVector(0,.45,0));
  AsNote(FString::Printf(TEXT("B: looked away 4 s, the Pale One %.0f deg off the view; moved %.3f m meanwhile"),Off,FVector::Dist(Site.BodyFeetNow(),AsRun.EdgeFeet)));
  AsAim(P,Site.BodyFeetNow()+FVector(0,.45,0));Go(37,0);return;
 }
 if(Stage==37)
 {
  const FVector Now=Site.BodyFeetNow();
  Shoot(TEXT("b2_lookback"),FString::Printf(TEXT("looked back after 4 s away, the Pale One %.1f m off"),AsFlat(Now,Feet)));
  Go(38,.3);return;
 }
 // ---- 38: the head, the watcher; then away until its gaze line ----
 if(Stage==38)
 {
  const FVector Now=Site.BodyFeetNow();
  FQuat Head1=FQuat::Identity;const bool bHead1=AsHead(M->Web->GetWorld(),S47Three::ToUE(Now),Head1);
  if(AsRun.bHead0&&bHead1)
  {
   const double Turn=FMath::RadiansToDegrees(AsRun.Head0.AngularDistance(Head1));
   AsStep(TEXT("B4 b2_lookback: head turned while unwatched"),Turn>=20.?TEXT("PASS"):TEXT("FAIL"),FString::Printf(TEXT("the 'head' bone turned %.1f deg (component space) between b1 and b2; body moved %.3f m"),Turn,FVector::Dist(Now,AsRun.EdgeFeet)));
  }
  else AsStep(TEXT("B4 b2_lookback: head turned while unwatched"),TEXT("UNVERIFIED"),TEXT("no posed mesh with a 'head' bone found at the body: see the two pictures"));
  if(const S47Gaze::FWatcher* W=S47Gaze::Find(TEXT("farm:lamp_edge")))
   AsNote(FString::Printf(TEXT("B: watcher farm:lamp_edge now: %s, %.2f s within %.0f deg, glance %d, dist %.1f m, active %d"),S47Gaze::VerdictName(W->Verdict()),W->Secs,S47Gaze::SeenDeg,W->bGlance?1:0,W->Dist,W->bActive?1:0));
  else AsNote(TEXT("B: no watcher farm:lamp_edge open"));
  AsAim(P,Feet-(Now-Feet)+FVector(0,P->Eye,0)); // away again: it lets go only unwatched, after LampWaitS
  Go(39,0);return;
 }
 if(Stage==39)
 {
  const FString Gz=Heard(TEXT("S47: gaze farm:lamp_edge"));
  if(Gz.IsEmpty()&&Age-At<S47FarmAnchors::LampWaitS+8.&&Site.VisitStage()>=1&&Site.VisitStage()<=3)return;
  if(!AsRun.bGazeLog)AsStep(TEXT("B5 gaze verdict"),TEXT("SKIP"),TEXT("s47.gaze.Log 0"));
  else AsStep(TEXT("B5 gaze verdict"),Gz.IsEmpty()?TEXT("FAIL"):TEXT("PASS"),Gz.IsEmpty()?FString::Printf(TEXT("no gaze line for farm:lamp_edge in %.0f s"),Age-At):Gz.TrimStartAndEnd());
  const FString Left=Heard(TEXT("leaves the lamp's edge"));
  if(!Left.IsEmpty())AsNote(TEXT("B: ")+Left.TrimStartAndEnd());
  Go(50,.5);return;
 }
 if(Stage==50){Lamp(false);if(AsRun.CMode==1){Go(60,.5);return;}if(AsRun.DMode==1){Go(80,.5);return;}if(AsRun.TMode==1){Go(100,.5);return;}End(TEXT("both anchors run"));return;}

 // ======== C: saro:ctrl_window (ANCHOR-SARO-20261203, optional) ========
 // ---- 60: the player in the control room on the window Seat, facing away from the glass ----
 if(Stage==60)
 {
  if(FParse::Param(FCommandLine::Get(),TEXT("S47SaroAnchorMoveTest")))
  {
   if(M->World->bBusy)return;
   if(M->World->Area!=TEXT("saro")||M->Web->Area()!=TEXT("saro"))
   {
    AsStep(TEXT("C move area"),TEXT("FAIL"),TEXT("not in SARO"));End(TEXT("SARO move area"));return;
   }
   for(const auto& Row:S47SaroAnchors::All())
    if(!AsMoveSaroPoint(M,Row.Kind,true)||!AsMoveSaroPoint(M,Row.Kind,false))
    {
     End(TEXT("SARO movement or restoration failed"));return;
    }
  }
  Clear();Lamp(false);
  D.TestHush(false);
  if(!S47SaroAnchors::On())
  {
   AsRun.ModeC=TEXT("SKIP (s47.anchor.Saro 0)");
   AsStep(TEXT("C control room window"),TEXT("SKIP"),TEXT("s47.anchor.Saro is 0: the station's anchors are off, nothing started"));
   End(TEXT("s47.anchor.Saro 0"));return;
  }
  if(M->World->bDriving)M->World->StopDriving();
  if(M->World->Area!=TEXT("saro"))M->World->Enter(TEXT("saro"));
  if(D.Busy()){AsNote(FString::Printf(TEXT("C: the director had %s under way; ended for the test (CancelForTest)"),*D.ActiveEvent()));D.CancelForTest();}
  const S47SaroAnchors::FAnchor A=S47SaroAnchors::Get(S47SaroAnchors::EAnchor::CtrlWindow);
  P->Place(A.SeatX,A.SeatZ,P->Yaw);
  const FVector Here(P->Pos.X,P->FloorY,P->Pos.Z);
  AsAim(P,Here+FVector(0,P->Eye,10)); // away from the north glass, level
  const bool bIn=FS47FieldRadio::InSaroBuilding(M),bRoom=FS47ArrayShot::InControlRoom(P->Pos),bSeat=S47SaroAnchors::OnSeat(A,P->Pos.X,P->Pos.Z);
  AsStep(TEXT("C0 on the window Seat"),bIn&&bRoom&&bSeat?TEXT("PASS"):TEXT("FAIL"),FString::Printf(TEXT("scene %.2f %.2f (Seat %.2f %.2f r %.1f, %s), in the building %d, in the control room %d, night %d %.2f h"),
   P->Pos.X,P->Pos.Z,A.SeatX,A.SeatZ,A.SeatM,A.bLiveSeat?TEXT("live Seat"):A.bSeatFromMarks?TEXT("from the marks"):TEXT("the station's own geometry"),bIn?1:0,bRoom?1:0,Night,HourNow));
  if(!(bIn&&bRoom&&bSeat)){End(TEXT("C: not on the Seat"));return;}
  Go(61,1.);return;
 }
 // ---- 61: the low lights' visit through its normal path, else FORCED ----
 if(Stage==61)
 {
  Mark();
  if(D.Busy())D.CancelForTest();
  const TCHAR* Why=D.SpineVisitRefusal(TEXT("dusk_orb"),FString());
  bool bStarted=!Why&&D.SpineVisit(TEXT("dusk_orb"),FString());
  // the window anchor takes only a visit at the station's own first spot (S47SaroAnchors HomeNearM); the visit's seed may put it elsewhere
  const bool bHomeVisit=bStarted&&FVector2D::Distance(FVector2D(D.EventAnchor().X,D.EventAnchor().Z),FVector2D(FS47DuskOrb::HomeX,FS47DuskOrb::HomeZ))<=S47SaroAnchors::HomeNearM;
  if(bStarted&&bHomeVisit)AsRun.ModeC=TEXT("natural (SpineVisit, the spine's own call: SpineVisitRefusal none, Eligible unforced, Start, Apply as in play; at the first spot)");
  else
  {
   if(bStarted)AsNote(FString::Printf(TEXT("C: SpineVisit(dusk_orb) started a visit away from the first spot (%s), which the anchor does not take; ended, FORCED follows"),*D.EventAnchor().ToString()));
   else AsNote(FString::Printf(TEXT("C: SpineVisit(dusk_orb) refused (%s); FORCED follows"),Why?Why:TEXT("Eligible or Start")));
   if(D.Busy())D.CancelForTest();
   bStarted=D.ForceAt(TEXT("dusk_orb"),TEXT("home"));
   AsRun.ModeC=bStarted?FString(TEXT("FORCED (F10's ForceAt dusk_orb at home, the first spot: Start forced; Apply and the anchor as in play)")):FString(TEXT("FORCED start refused too"));
  }
  if(!bStarted||D.ActiveEvent()!=TEXT("dusk_orb"))
  {
   AsStep(TEXT("C1 dusk_orb started"),TEXT("FAIL"),FString::Printf(TEXT("%s; event now '%s'"),*AsRun.ModeC,*D.ActiveEvent()));
   End(TEXT("C: no visit"));return;
  }
  AsStep(TEXT("C1 dusk_orb started"),TEXT("PASS"),FString::Printf(TEXT("%s; the first light %.0f m off"),*AsRun.ModeC,AsFlat(D.OrbAt(0),Feet)));
  Go(62,0);return;
 }
 // ---- 62: until the anchor holds the visit ----
 if(Stage==62)
 {
  const FString Line=Heard(TEXT("anchor saro:ctrl_window: the low lights hold"));
  if(Line.IsEmpty())
  {
   if(D.ActiveEvent()!=TEXT("dusk_orb")||Age-At>12)
   {
    AsStep(TEXT("C2 the anchor holds the visit"),TEXT("FAIL"),FString::Printf(TEXT("no hold line in %.0f s (event '%s', holding %s, in the control room %d)"),Age-At,*D.ActiveEvent(),
     S47SaroAnchors::HoldingNow()?S47SaroAnchors::HoldingNow():TEXT("none"),FS47ArrayShot::InControlRoom(P->Pos)?1:0));
    if(D.ActiveEvent()==TEXT("dusk_orb"))D.CancelForTest();
    End(TEXT("C: no hold"));return;
   }
   return;
  }
  FVector Stage3=FVector::ZeroVector;S47SaroAnchors::StageScene(M,S47SaroAnchors::EAnchor::CtrlWindow,Stage3);
  AsStep(TEXT("C2 the anchor holds the visit"),TEXT("PASS"),FString::Printf(TEXT("%s; the first light %.1f m from the Stage"),*Line.TrimStartAndEnd(),FVector::Dist(D.OrbAt(0),Stage3)));
  Go(63,5.);return; // (faded in by the held age; well inside the 20 s wait)
 }
 // ---- 63: c1_away, before looking ----
 if(Stage==63)
 {
  const double Off=AsOff(P,D.OrbAt(0));
  Shoot(TEXT("c1_away"),FString::Printf(TEXT("the light %.0f deg off the view, %.0f m, before looking"),Off,AsFlat(D.OrbAt(0),Feet)));
  AsStep(TEXT("C3 c1_away: the light out of view, held"),Off>S47Gaze::GlanceDeg&&S47SaroAnchors::HoldingNow()?TEXT("PASS"):TEXT("FAIL"),
   FString::Printf(TEXT("%.0f deg off the view (more than %.0f wanted), holding %s"),Off,S47Gaze::GlanceDeg,S47SaroAnchors::HoldingNow()?S47SaroAnchors::HoldingNow():TEXT("none")));
  Go(64,.3);return;
 }
 // ---- 64, 65: the view on it through the glass, held 3 s; c2_look ----
 if(Stage==64){AsAim(P,D.OrbAt(0));Go(65,0);return;}
 if(Stage==65)
 {
  if(Age-At<3.){AsAim(P,D.OrbAt(0));return;}
  const double Off=AsOff(P,D.OrbAt(0));
  Shoot(TEXT("c2_look"),FString::Printf(TEXT("the light %.1f deg off the view, %.0f m, through the glass"),Off,AsFlat(D.OrbAt(0),Feet)));
  AsStep(TEXT("C4 c2_look: looking at it 3 s"),Off<=S47Gaze::SeenDeg?TEXT("PASS"):TEXT("FAIL"),FString::Printf(TEXT("%.1f deg off the view, %.1f m off flat; played on already: %s"),Off,AsFlat(D.OrbAt(0),Feet),
   Heard(TEXT("saro:ctrl_window: the lights play on")).IsEmpty()?TEXT("no"):TEXT("yes")));
  if(const S47Gaze::FWatcher* W=S47Gaze::Find(TEXT("saro:ctrl_window")))AsNote(FString::Printf(TEXT("C: watcher %.2f s within %.0f deg, glance %d"),W->Secs,S47Gaze::SeenDeg,W->bGlance?1:0));
  Go(66,0);return;
 }
 // ---- 66: until it plays on (the view kept on it) ----
 if(Stage==66)
 {
  const FString Line=Heard(TEXT("saro:ctrl_window: the lights play on"));
  if(Line.IsEmpty())
  {
   if(D.ActiveEvent()!=TEXT("dusk_orb")||Age-At>25){AsStep(TEXT("C5 it plays on, seen"),TEXT("FAIL"),FString::Printf(TEXT("no play-on line in %.0f s (event '%s')"),Age-At,*D.ActiveEvent()));Go(67,0);return;}
   AsAim(P,D.OrbAt(0));return;
  }
  AsStep(TEXT("C5 it plays on, seen"),Line.Contains(TEXT("(seen"))?TEXT("PASS"):TEXT("FAIL"),Line.TrimStartAndEnd());
  Go(67,.3);return;
 }
 // ---- 67: the gaze line ----
 if(Stage==67)
 {
  const FString Gz=Heard(TEXT("S47: gaze saro:ctrl_window"));
  if(Gz.IsEmpty()&&Age-At<10)return;
  if(!AsRun.bGazeLog)AsStep(TEXT("C6 gaze line"),TEXT("SKIP"),TEXT("s47.gaze.Log 0"));
  else AsStep(TEXT("C6 gaze line 'S47: gaze saro:ctrl_window seen'"),Gz.Contains(TEXT("S47: gaze saro:ctrl_window seen"))?TEXT("PASS"):TEXT("FAIL"),Gz.IsEmpty()?FString(TEXT("no gaze line for saro:ctrl_window")):Gz.TrimStartAndEnd());
  if(D.ActiveEvent()==TEXT("dusk_orb"))D.CancelForTest();
  if(AsRun.DMode==1){Go(80,.5);return;}
  if(AsRun.TMode==1){Go(100,.5);return;}
  End(AsRun.CMode==2?TEXT("the window anchor run"):TEXT("the three anchors run"));return;
 }
 // ======== D: saro:ctrl_window on night 1's turn at 00:41 (ANCHOR-SHOTS-D-20261203, optional) ========
 const auto DishAt=[&](int32 I)->FVector
 {
  return FVector(M->Web->DishX(I),9.,M->Web->DishZ(I)); // (the anchor's own points, DISH-SIGHT-20261203: 9 m up, the dishes' roots at y 0)
 };
 // the nearest to the view of the first, the middle and the last dish (degrees; -1 none)
 const auto DishOff=[&]()->double
 {
  const int32 C=M->Web->DishCount();double Best=-1;
  for(const int32 I:{0,C/2,C-1}){if(I<0||I>=C)continue;const double O=AsOff(P,DishAt(I));if(O>=0&&(Best<0||O<Best))Best=O;}
  return Best;
 };
 const auto InRoomNow=[&](bool& bIn,bool& bRoom){bIn=FS47FieldRadio::InSaroBuilding(M);bRoom=FS47ArrayShot::InControlRoom(P->Pos);return bIn&&bRoom;};
 // FORCED: the test asks the hold itself each frame; let go, it turns the dishes on remote (as the live turn does, with PointDish)
 if(Stage>=80&&AsRun.bDForced&&!AsRun.bDTurned&&!S47SaroAnchors::HoldDishAct(M,S47SaroAnchors::EDishAct::FirstTurn))
 {
  AsRun.bDTurned=true;int32 Turned=0;
  for(int32 I=0;I<M->Web->DishCount();++I){if(!M->Web->DishRemoteAvailable(I))continue;if(M->Web->PointDish(I,FMath::Fmod(M->Web->DishAz(I)+120.,360.),4.,3.5))++Turned;}
  AsNote(FString::Printf(TEXT("D: FORCED: the hold let go; the test turned %d dishes on remote (PointDish, 120 degrees, 4 up, 3.5 deg/s)"),Turned));
 }
 // ---- 80: the game restarted from its own state at night 1, 00:30, at SARO ----
 if(Stage==80)
 {
  Clear();Lamp(false);D.TestHush(false);
  if(!S47SaroAnchors::On())
  {
   AsRun.ModeD=TEXT("SKIP (s47.anchor.Saro 0)");
   AsStep(TEXT("D night 1's turn"),TEXT("SKIP"),TEXT("s47.anchor.Saro is 0: the station's anchors are off, nothing started"));
   End(TEXT("s47.anchor.Saro 0"));return;
  }
  if(D.Busy())D.CancelForTest();
  S47J::FObj Save=M->Flow->GameState();
  const S47J::FObj FO=S47J::Obj(Save,TEXT("freeform"));
  if(!FO.IsValid()){AsStep(TEXT("D0 night 1 at 00:30"),TEXT("FAIL"),TEXT("no freeform in the game's state"));End(TEXT("D: no state"));return;}
  S47J::Set(FO,TEXT("tutorial"),0);S47J::Set(FO,TEXT("clock"),AsDHour*3600.); // (hours from midnight before day 1: night 1 runs 8 to 32)
  if(const S47J::FObj Dir=S47J::Obj(FO,TEXT("director")))Dir->RemoveField(TEXT("missions"));
  S47J::Set(Save,TEXT("area"),TEXT("saro"));
  FFileHelper::SaveStringToFile(S47J::Write(Save,true),*(Root/TEXT("fixture-night1-0030.json")));
  US47Flow::FStart Start;Start.bDev=true;Start.State=Save;M->Flow->StartGame(Start);
  AsNote(TEXT("D: the game restarted from its own state at night 1 00:30, at SARO, the first shift over (as S47FirstHourTest)"));
  Go(81,3.);return;
 }
 // ---- 81: the player on the control room's window Seat, facing away from the dishes ----
 if(Stage==81)
 {
  if(M->Mode!=US47Main::EMode::Play||M->World->bBusy){if(Age-At>40){AsStep(TEXT("D0 night 1 at 00:30"),TEXT("FAIL"),TEXT("the restarted game did not come into play in 40 s"));End(TEXT("D: no game"));}return;}
  Clear();
  if(M->World->bDriving)M->World->StopDriving();
  if(M->World->Area!=TEXT("saro")){if(Age-At>40){AsStep(TEXT("D0 night 1 at 00:30"),TEXT("FAIL"),TEXT("not at SARO"));End(TEXT("D: not at SARO"));return;}M->World->Enter(TEXT("saro"));return;}
  const double H=F.Clock()/3600.;
  F.TestLiveRules();F.TestEndFirstShift();D.TestHush(true);
  const S47SaroAnchors::FAnchor A=S47SaroAnchors::Get(S47SaroAnchors::EAnchor::CtrlWindow);
  P->Place(A.SeatX,A.SeatZ,P->Yaw);
  AsAim(P,FVector(P->Pos.X,P->FloorY+P->Eye,P->Pos.Z+10)); // away from the north glass and the dishes, level
  bool bIn=false,bRoom=false;InRoomNow(bIn,bRoom);
  const bool bSeat=S47SaroAnchors::OnSeat(A,P->Pos.X,P->Pos.Z),bClock=Night==1&&H<FS47Happenings::FirstTurnHour;
  const bool bOnRecord=F.HasFinding(FS47Happenings::FirstTurnKey);
  AsStep(TEXT("D0 on the window Seat, night 1 before 00:41"),bIn&&bRoom&&bSeat&&bClock?TEXT("PASS"):TEXT("FAIL"),FString::Printf(TEXT("scene %.2f %.2f (Seat %.2f %.2f r %.1f), in the building %d, in the control room %d (expected: indoors is right here), night %d %.2f h, the turn on record already %d, dishes %d"),
   P->Pos.X,P->Pos.Z,A.SeatX,A.SeatZ,A.SeatM,bIn?1:0,bRoom?1:0,Night,H,bOnRecord?1:0,M->Web->DishCount()));
  if(!(bIn&&bRoom&&bSeat&&bClock)||M->Web->DishCount()<=0){End(TEXT("D: not on the Seat at night 1"));return;}
  Mark();AsRun.DPastAt=-1;AsRun.DHopAt=Age;
  if(bOnRecord)
  {
   AsRun.bDForced=true;
   AsRun.ModeD=TEXT("FORCED (the turn already on record in this state: FirstDay never turns it again; the test asks HoldDishAct itself and turns the dishes)");
   AsNote(TEXT("D: ")+AsRun.ModeD);
  }
  else AsRun.ModeD=TEXT("natural (FirstDay's own path: the clock to 00:41, Fate Live, the hold asked by TurnFirstArray's call site)");
  Go(82,1.);return;
 }
 // ---- 82: the clock to 00:41 in hops of at most four minutes, until the hold line ----
 if(Stage==82)
 {
  AsAim(P,FVector(P->Pos.X,P->FloorY+P->Eye,P->Pos.Z+10));
  const FString HoldL=Heard(TEXT("the array turn waits for the view"));
  if(!HoldL.IsEmpty())
  {
   bool bIn=false,bRoom=false;InRoomNow(bIn,bRoom);
   AsStep(TEXT("D1 the turn waits for the view"),bIn&&bRoom?TEXT("PASS"):TEXT("FAIL"),FString::Printf(TEXT("%s; %s; in the building %d, in the control room %d"),*HoldL.TrimStartAndEnd(),*AsRun.ModeD,bIn?1:0,bRoom?1:0));
   Go(84,2.);return;
  }
  const FString AtOnce=Heard(TEXT("the array turn plays at once")),Turned=Heard(TEXT("dishes on remote turn to"));
  if(!AtOnce.IsEmpty()||(!Turned.IsEmpty()&&!AsRun.bDForced))
  {
   AsStep(TEXT("D1 the turn waits for the view"),TEXT("FAIL"),FString::Printf(TEXT("the turn came without a hold: %s (%.0f deg off the dishes)"),*(AtOnce.IsEmpty()?Turned:AtOnce).TrimStartAndEnd(),DishOff()));
   End(TEXT("D: no hold"));return;
  }
  const double H=F.Clock()/3600.,Want=FS47Happenings::FirstTurnHour+1./60.;
  if(H<Want)
  {
   if(Age-AsRun.DHopAt>=.5){F.TestAdvance((FMath::Min(Want,H+4./60.)-H)*3600.);AsRun.DHopAt=Age;} // (under FirstDay's half-hour jump: not "slept through")
   return;
  }
  if(AsRun.DPastAt<0)AsRun.DPastAt=Age;
  if(!AsRun.bDForced&&Age-AsRun.DPastAt>45)
  {
   AsRun.bDForced=true;
   AsRun.ModeD=TEXT("FORCED (FirstDay's path did not reach the turn in 45 s past 00:41: busy, a big night or the fate; the test asks HoldDishAct itself and turns the dishes)");
   AsNote(FString::Printf(TEXT("D: %s; the turn on record %d, %.2f h"),*AsRun.ModeD,F.HasFinding(FS47Happenings::FirstTurnKey)?1:0,H));
   AsRun.DPastAt=Age;return;
  }
  if(AsRun.bDForced&&Age-AsRun.DPastAt>15)
  {
   AsStep(TEXT("D1 the turn waits for the view"),TEXT("FAIL"),FString::Printf(TEXT("no hold line, forced or not (%s; %.0f deg off the dishes)"),*AsRun.ModeD,DishOff()));
   End(TEXT("D: no hold"));return;
  }
  return;
 }
 // ---- 84: d1_away, still held ----
 if(Stage==84)
 {
  const double Off=DishOff();
  bool bIn=false,bRoom=false;InRoomNow(bIn,bRoom);
  const bool bHeld=Heard(TEXT("the array turn is let go")).IsEmpty()&&Heard(TEXT("the array turn plays now")).IsEmpty();
  Shoot(TEXT("d1_away"),FString::Printf(TEXT("the dishes %.0f deg off the view, the turn held"),Off));
  AsStep(TEXT("D2 d1_away: the dishes out of view, held"),Off>S47Gaze::GlanceDeg&&bHeld&&bIn&&bRoom?TEXT("PASS"):TEXT("FAIL"),
   FString::Printf(TEXT("%.0f deg off the view (more than %.0f wanted), still held %d, dishes moving %d, in the control room %d"),Off,S47Gaze::GlanceDeg,bHeld?1:0,M->Web->DishesMoving()?1:0,bRoom?1:0));
  Go(85,.3);return;
 }
 // ---- 85, 86: the view on the dishes through the glass, held 3 s; d2_look ----
 if(Stage==85){AsAim(P,DishAt(M->Web->DishCount()/2));Go(86,0);return;}
 if(Stage==86)
 {
  if(Age-At<3.){AsAim(P,DishAt(M->Web->DishCount()/2));return;}
  const double Off=DishOff();
  bool bIn=false,bRoom=false;InRoomNow(bIn,bRoom);
  const bool bMoving=M->Web->DishesMoving();
  Shoot(TEXT("d2_look"),FString::Printf(TEXT("the dishes %.1f deg off the view through the glass, turning %d"),Off,bMoving?1:0));
  const FString Let=Heard(TEXT("the array turn is let go"));
  AsStep(TEXT("D3 d2_look: looking at the dishes 3 s, turning"),Off>=0&&Off<=S47Gaze::SeenDeg&&bMoving&&bIn&&bRoom?TEXT("PASS"):TEXT("FAIL"),
   FString::Printf(TEXT("%.1f deg off the view, dishes moving %d, in the control room %d; %s"),Off,bMoving?1:0,bRoom?1:0,Let.IsEmpty()?TEXT("no let-go line yet"):*Let.TrimStartAndEnd()));
  Go(87,0);return;
 }
 // ---- 87: "plays now" ----
 if(Stage==87)
 {
  AsAim(P,DishAt(M->Web->DishCount()/2));
  const FString Line=Heard(TEXT("the array turn plays now"));
  if(Line.IsEmpty()&&Age-At<8.)return;
  AsStep(TEXT("D4 the turn plays now"),Line.IsEmpty()?TEXT("FAIL"):TEXT("PASS"),Line.IsEmpty()?FString(TEXT("no 'the array turn plays now' line in 8 s")):Line.TrimStartAndEnd());
  Go(88,0);return;
 }
 // ---- 88: the gaze line (saro:ctrl_window, or saro:ctrl_window:dish while a low lights' hold had the anchor) ----
 if(Stage==88)
 {
  AsAim(P,DishAt(M->Web->DishCount()/2));
  const FString Gz=Heard(TEXT("S47: gaze saro:ctrl_window"));
  if(Gz.IsEmpty()&&Age-At<S47SaroAnchors::DishWatchS+10.)return;
  if(!AsRun.bGazeLog)AsStep(TEXT("D5 gaze line"),TEXT("SKIP"),TEXT("s47.gaze.Log 0"));
  else AsStep(TEXT("D5 gaze line 'S47: gaze saro:ctrl_window[:dish] seen'"),Gz.Contains(TEXT(" seen"))?TEXT("PASS"):TEXT("FAIL"),Gz.IsEmpty()?FString(TEXT("no gaze line for saro:ctrl_window")):Gz.TrimStartAndEnd());
  Go(89,1.);return;
 }
 // ---- 89: the two pictures not black (their mean luminance read back from the files) ----
 if(Stage==89)
 {
  bool bWait=false;
  TArray<FString> Lines;
  for(const TCHAR* Name:{TEXT("d1_away"),TEXT("d2_look")})
  {
   double L=0;FString Why;
   if(AsLuma(Root/(FString(Name)+TEXT(".png")),L,Why))Lines.Add(FString::Printf(TEXT("%s %s mean luminance %.1f of 255 (black under %.0f)"),L>AsLumaMin?TEXT("PASS"):TEXT("FAIL"),Name,L,AsLumaMin));
   else if(Age-At<8.)bWait=true;
   else Lines.Add(FString::Printf(TEXT("UNVERIFIED %s: %s"),Name,*Why));
  }
  if(bWait)return;
  for(const FString& L:Lines)
  {
   FString V,Rest;L.Split(TEXT(" "),&V,&Rest);
   AsStep(TEXT("D6 not black"),V==TEXT("PASS")?TEXT("PASS"):V==TEXT("FAIL")?TEXT("FAIL"):TEXT("UNVERIFIED"),Rest);
  }
  if(AsRun.TMode==1){Go(100,.5);return;}
  End(AsRun.DMode==2?TEXT("night 1's turn from the window run"):TEXT("the anchors and night 1's turn run"));return;
 }
 // ======== T: Caliche's anchors (ANCHOR-TOWN-20261204, optional) ========
 if(Stage<100||Stage>=200)return;
 // Both checks and their restoration gates must pass before T takes its first picture.
 if(Stage==120||Stage==121)
 {
  const bool bMotel=Stage==120;
  const TCHAR* Area=bMotel?TEXT("saro"):TEXT("road");
  if(Age-At>40.)
  {
   AsStep(TEXT("T move area"),TEXT("FAIL"),FString::Printf(TEXT("could not enter %s in 40 s"),Area));
   End(TEXT("town move area"));return;
  }
  if(M->World->bBusy)return;
  if(M->World->Area!=Area||M->Web->Area()!=Area)
  {
   if(!AsRun.bTEnter){AsRun.bTEnter=true;M->World->Enter(Area);}
   return;
  }
  const auto K=bMotel?S47TownAnchors::EAnchor::Room6Window:S47TownAnchors::EAnchor::ChurchTower;
  if(!AsMovePoint(M,K,true)||!AsMovePoint(M,K,false))
  {
   End(TEXT("town target movement or restoration failed"));return;
  }
  AsRun.bTEnter=false;
  Go(bMotel?121:100,.5);return;
 }
 // ---- 100: the switch ----
 if(Stage==100)
 {
  Clear();Lamp(false);
  if(!S47TownAnchors::On())
  {
   AsRun.ModeT=TEXT("SKIP (s47.anchor.Town 0)");
   AsStep(TEXT("T the town's anchors"),TEXT("SKIP"),TEXT("s47.anchor.Town is 0: the town's anchors are off, nothing started"));
   End(TEXT("s47.anchor.Town 0"));return;
  }
  AsRun.ModeT=TEXT("natural (each Seat on its night at its hour by the clock; the anchor's own gates and the night's loud book; only the view is turned by the test)");
  AsRun.TI=0;AsRun.bTEnter=false;AsRun.bTForced=false;
  Go(101,.5);return;
 }
 const int32 TCount=BudgetRun?1:Plaza?UE_ARRAY_COUNT(PlazaOnly):UE_ARRAY_COUNT(AsTown);
 if(AsRun.TI>=TCount)
 {
  if(BudgetRun)
  {
   bool Completed=AsRun.Steps.Num()==5;
   for(const auto& StepResult:AsRun.Steps)Completed&=StepResult.Verdict==TEXT("PASS");
   End(Completed?TEXT("town live observation complete"):TEXT("incomplete observation"));return;
  }
  S47LoudSlots::SetForTest(-1);D.TestHush(false);
  if(Plaza){End(TEXT("three scripted Plaza nights, manual visual review required"));return;}
  End(AsRun.TMode==2?TEXT("the town's anchors run"):TEXT("the anchors and the town's run"));return;
 }
 FAsTownRow TR=BudgetRun?BudgetOnly[BudgetIndex]:Plaza?PlazaOnly[AsRun.TI]:AsTown[AsRun.TI];
 if(bProbe)TR.Hour=0.; // The original three observation times stay unchanged without this flag.
 const S47TownAnchors::FDef& TD=S47TownAnchors::Def(TR.K);
 const FString Tag=BudgetRun?BudgetCase+TEXT(" ")+TD.Id:Plaza?FString::Printf(TEXT("Plaza%d %s"),TR.Night,TD.Id):FString::Printf(TEXT("T%d %s"),AsRun.TI+1,TD.Id);
 if(BudgetRun&&(F.Seed()!=TownSeed||D.IsHushed()||AsRun.bTForced||!S47LoudSlots::On()||!S47Gaze::LogOn()||!S47TownAnchors::On()
    ||!S47NightBudget::On()||!S47NightShape::On()||!S47NightTally::OneTallyOn()
    ||(Stage>=102&&(Night!=TR.Night||!S47TownAnchors::OpenOn(TD,Night,HourNow)||M->World->bBusy||M->World->Area!=TR.Area
       ||M->Web->Area()!=TR.Area||F.InTutorial()||!F.RulesLive()||S47NightTally::Seed(0)!=TownSeed
       ||S47LoudSlots::Tonight().Night!=Night||!S47LoudSlots::Tonight().bPoints))))
 {
  AsStep(Tag,TEXT("FAIL"),TEXT("live context, seed, area or night changed"));End(TEXT("invalid live context"));return;
 }
 if(Plaza&&Stage>=102&&(Night!=TR.Night||HourNow<23.||HourNow>=24.||M->World->Area!=TR.Area||M->Web->Area()!=TR.Area
    ||!S47Gaze::LogOn()||!S47LoudSlots::On()||AsRun.bTForced))
 {
  AsStep(Tag,TEXT("FAIL"),TEXT("night, area or live switches changed"));End(TEXT("Plaza context"));return;
 }
 const auto TNext=[&](){if(AsRun.bTForced)S47LoudSlots::SetForTest(-1);AsRun.bTForced=false;AsRun.bTEnter=false;++AsRun.TI;Go(101,1.);};
 const auto TLine=[&](const TCHAR* After)->FString{return Heard(*(FString(TEXT("S47: anchor "))+TD.Id+After));};
 // what is shown now (else the Stage; else ahead)
 const auto TStage=[&]()->FVector
 {
  FVector V;
  if(S47TownAnchors::ShownAt(V))return V;
  if(S47TownAnchors::StageScene(M,TR.K,V))return V;
  return FVector(P->Pos.X,P->FloorY+P->Eye,P->Pos.Z-10);
 };
 const auto TAway=[&]()
 {
  const FVector St=TStage(),Eye(P->Pos.X,P->FloorY+P->Eye,P->Pos.Z);
  const FVector Flat=FVector(St.X-Eye.X,0,St.Z-Eye.Z).GetSafeNormal();
  AsAim(P,Eye-(Flat.IsNearlyZero()?FVector(0,0,1):Flat)*10.);
 };
 // ---- 101: the area and the clock (forward only) ----
 if(Stage==101)
 {
  if(!BudgetRun){Clear();Lamp(false);D.TestHush(true);}
  F.TestLiveRules();F.TestEndFirstShift();
  if(M->World->bDriving){M->World->StopDriving();return;}
  if(M->World->bBusy){if(Age-At>40){AsStep(Tag+TEXT(" 0 its area"),TEXT("FAIL"),TEXT("the world stayed busy 40 s"));TNext();}return;}
  if(M->World->Area!=TR.Area)
  {
   if(!AsRun.bTEnter){AsRun.bTEnter=true;M->World->Enter(TR.Area);return;}
   if(Age-At>40){AsStep(Tag+TEXT(" 0 its area"),TEXT("FAIL"),FString::Printf(TEXT("not in %s in 40 s (in %s)"),TR.Area,*M->World->Area));TNext();}
   return;
  }
  // Establish the preceding night in the actual loud book before the jump (bAfterOwn).
  if(BudgetRun)
  {
   const double Previous=double(TR.Night-2)*86400.+21.*3600.;
   if(F.Clock()<Previous)
   {
    if(!F.TestAdvance(Previous-F.Clock())){AsStep(Tag,TEXT("FAIL"),TEXT("previous clock"));End(TEXT("clock"));return;}
    Go(101,2.);return;
   }
   if(S47LoudSlots::Tonight().Night!=TR.Night-1||!S47LoudSlots::Tonight().bPoints)
   {AsStep(Tag,TEXT("FAIL"),TEXT("preceding night not prepared"));End(TEXT("clock"));return;}
   AsNote(TEXT("previous: ")+S47LoudSlots::Readout());
  }
  const double H=S47TownAnchors::NightHourOf(TR.Hour);
  const double Want=double(TR.Night-1)*86400.+H*3600.;
  if(StrictTown)
  {
   // Do not advance while standing on the previous Seat. The next act could start before Mark().
   if(AsRun.TI==0)AsRun.PlazaStart=P->Pos;
   else P->Place(AsRun.PlazaStart.X,AsRun.PlazaStart.Z,P->Yaw);
   double X=0,Z=0;
   if(M->Web->Area()!=TR.Area||!S47OpenLand::RoadOf(TR.Area,P->Pos.X,P->Pos.Z,X,Z)
      ||S47TownAnchors::OnSeat(S47TownAnchors::Get(TR.K),X,Z)||S47TownAnchors::HoldingNow()
      ||F.Clock()>=Want||!F.TestAdvance(Want-F.Clock())||!FMath::IsNearlyEqual(F.Clock(),Want,.01))
   {
    AsStep(Tag,TEXT("FAIL"),BudgetRun?TEXT("expected idle off-seat start and exact clock"):TEXT("expected idle off-seat road start and exact advance to 23:00"));End(TEXT("Plaza clock"));return;
   }
  }
  else if(F.Clock()<Want)F.TestAdvance(Want-F.Clock());
  const int32 NightT=FS47FreeformSession::NightOf(F.Clock());
  const double HourT=FMath::Fmod(F.Clock(),86400.)/3600.;
  AsNote(FString::Printf(TEXT("%s: night %d %.2f h (wanted night %d %.2f h), in %s, seed %d"),*Tag,NightT,HourT,TR.Night,TR.Hour,*M->World->Area,F.Seed()));
  if(NightT!=TR.Night||!S47TownAnchors::OpenOn(TD,NightT,HourT))
  {
   AsStep(Tag+TEXT(" 0 its night and hour"),TEXT("FAIL"),FString::Printf(TEXT("night %d %.2f h: not open (the clock went past it, or the table moved)"),NightT,HourT));
   TNext();return;
  }
  Go(102,2.);return;
 }
 // ---- 102: on the Seat, facing away from the Stage ----
 if(Stage==102)
 {
  Clear();
  const S47TownAnchors::FAnchor& TA=S47TownAnchors::Get(TR.K);
  if(BudgetRun)
  {
   const auto BudgetEvents=AsRun.Tap->Copy();
   int32 ExpectedNight=Night-1;
   for(const FString& Line:BudgetEvents)
   {
    if(!Line.EndsWith(TEXT(" spent on the night's own"))||!Line.Contains(TEXT(" points"))||!Line.Contains(TEXT(", at most ")))continue;
    const FString Prev=FString::Printf(TEXT("S47: night budget %d: "),Night-1);
    const FString Current=FString::Printf(TEXT("S47: night budget %d: "),Night);
    if(!Line.StartsWith(Prev)&&!Line.StartsWith(Current))continue;
    if(ExpectedNight>Night||!Line.StartsWith(ExpectedNight==Night?Current:Prev))
    {AsStep(Tag,TEXT("FAIL"),TEXT("repeated or out-of-order live budgets"));End(TEXT("budget setup"));return;}
    ++ExpectedNight;
   }
   if(ExpectedNight!=Night+1)
   {AsStep(Tag,TEXT("FAIL"),TEXT("missing direct budgets before Seat"));End(TEXT("budget setup"));return;}
   AsNote(TEXT("before Seat: ")+S47LoudSlots::Readout());
   if(S47LoudSlots::Tonight().Refused.Contains(FString(TEXT("glimpse:"))+TD.Id))
   {AsStep(Tag,TEXT("FAIL"),TEXT("previous refusal"));End(TEXT("stale refusal"));return;}
   for(const auto& Record:S47Gaze::Records())if(Record.Night==Night&&Record.Id==TD.Id)
   {AsStep(Tag,TEXT("FAIL"),TEXT("existing gaze"));End(TEXT("stale record"));return;}
  }
  if(StrictTown&&(!TA.bLiveSeat||!TA.bLiveStage||S47TownAnchors::HoldingNow()||S47LoudSlots::Had(S47LoudSlots::ESys::Glimpse,Night,TD.Id)))
  {
   AsStep(Tag,TEXT("FAIL"),TEXT("missing live points or existing claim"));End(TEXT("Plaza reset"));return;
  }
  const FVector Seat=S47OpenLand::FromRoad(M->Web->Area(),TA.SeatX,TA.SeatZ);
  P->Place(Seat.X,Seat.Z,P->Yaw);
  TAway();
  double Rx=0,Rz=0;
  const bool bOnRoad=S47OpenLand::RoadOf(M->Web->Area(),P->Pos.X,P->Pos.Z,Rx,Rz);
  const bool bSeat=bOnRoad&&S47TownAnchors::OnSeat(TA,Rx,Rz);
  const bool bIn=S47FarmAnchors::IndoorsAt(M,FVector(P->Pos.X,P->FloorY,P->Pos.Z));
  const bool bFree=S47TownAnchors::Free(TR.K,F.Seed(),Night);
  AsStep(Tag+TEXT(" 0 on its Seat"),bSeat&&bIn==TD.bSeatIndoors&&bFree?TEXT("PASS"):TEXT("FAIL"),FString::Printf(TEXT("road %.1f %.1f (Seat %.1f %.1f r %.0f), indoors %d (wanted %d), free tonight %d, %s"),
   Rx,Rz,TA.SeatX,TA.SeatZ,TA.SeatM,bIn?1:0,TD.bSeatIndoors?1:0,bFree?1:0,TA.bLiveSeat?TEXT("live Seat"):TA.bFromMarks?TEXT("from the marks"):TEXT("the table")));
  if(!(bSeat&&bIn==TD.bSeatIndoors&&bFree)){TNext();return;}
  if(StrictTown)AsRun.PlazaLook=-1.;
  Mark();Go(103,0);return;
 }
 // ---- 103: until it shows (looking away; the bell and the window show at once) ----
 if(Stage==103)
 {
  TAway();
  if(BudgetRun&&!TLine(TEXT(": waits on its Seat, the night's loud book says not now")).IsEmpty())
  {
   AsStep(Tag,TEXT("FAIL"),TEXT("live gate refused: ")+S47LoudSlots::Readout());
   End(S47LoudSlots::Tonight().Refused.Contains(FString(TEXT("glimpse:"))+TD.Id)?
    TEXT("night budget refused: points or count cap including reservations"):TEXT("night shape or active act refused"));return;
  }
  const FString Shows=TLine(TEXT(": shows"));
  if(!Shows.IsEmpty())
  {
   AsStep(Tag+TEXT(" 1 it shows"),TEXT("PASS"),FString::Printf(TEXT("%s; %s"),*Shows.TrimStartAndEnd(),AsRun.bTForced?TEXT("FORCED: the loud book off"):TEXT("natural")));
   Go(104,1.);return;
  }
  const FString Yield=TLine(TEXT(": yields"));
  if(!Yield.IsEmpty()){AsStep(Tag+TEXT(" 1 it shows"),TEXT("UNVERIFIED"),Yield.TrimStartAndEnd());TNext();return;}
  if(!StrictTown&&!AsRun.bTForced&&Age-At>15)
  {
   AsRun.bTForced=true;S47LoudSlots::SetForTest(0);
   const FString Waits=TLine(TEXT(": waits"));
   AsNote(FString::Printf(TEXT("%s: FORCED: no show in 15 s (%s); the night's loud book off for this anchor (S47LoudSlots::SetForTest 0)"),*Tag,Waits.IsEmpty()?TEXT("no line"):*Waits.TrimStartAndEnd()));
  }
  if(Age-At>30)
  {
   const FString Any=TLine(TEXT(":"));
   AsStep(Tag+TEXT(" 1 it shows"),TEXT("FAIL"),FString::Printf(TEXT("no 'shows' line in 30 s; %s"),Any.IsEmpty()?TEXT("no line of this anchor"):*Any.TrimStartAndEnd()));
   TNext();return;
  }
  return;
 }
 if(StrictTown&&(Stage==104||Stage==105))
 {
  FVector AtNow;
  const TCHAR* Holding=S47TownAnchors::HoldingNow();
  if(!Holding||FCString::Strcmp(Holding,TD.Id)!=0||!S47TownAnchors::ShownAt(AtNow)
     ||!S47LoudSlots::Had(S47LoudSlots::ESys::Glimpse,Night,TD.Id)||S47TownAnchors::Free(TR.K,F.Seed(),Night))
  {
   AsStep(Tag,TEXT("FAIL"),TEXT("live Plaza show, spent anchor and actual slot required"));End(TEXT("Plaza observation"));return;
  }
 }
 // ---- 104: tN_away ----
 if(Stage==104)
 {
  TAway();
  const double Off=AsOff(P,TStage());
  if(StrictTown&&(Off<=S47Gaze::GlanceDeg||FScreenshotRequest::IsScreenshotRequested()))
  {
   AsStep(Tag,TEXT("FAIL"),TEXT("unexpected sight or pending screenshot"));End(TEXT("Plaza image"));return;
  }
  Shoot(BudgetRun?BudgetCase+TEXT("_away"):Plaza?FString::Printf(TEXT("plaza%d_away"),Night):FString::Printf(TEXT("t%d_away"),AsRun.TI+1),FString::Printf(TEXT("%s, what it shows %.0f deg off the view"),TD.Id,Off));
  Go(105,.3);return;
 }
 // ---- 105: the view on what is shown, held 3 s; tN_look ----
 if(Stage==105)
 {
  AsAim(P,TStage());
  if(StrictTown&&AsRun.PlazaLook<0.)AsRun.PlazaLook=Age;
  if(Age-(StrictTown?AsRun.PlazaLook:At)<3.)return;
  const double Off=AsOff(P,TStage());
  if(StrictTown&&(FScreenshotRequest::IsScreenshotRequested()))
  {
   AsStep(Tag,TEXT("FAIL"),TEXT("unexpected sight or pending screenshot"));End(TEXT("Plaza image"));return;
  }
  Shoot(BudgetRun?BudgetCase+TEXT("_look"):Plaza?FString::Printf(TEXT("plaza%d_look"),Night):FString::Printf(TEXT("t%d_look"),AsRun.TI+1),FString::Printf(TEXT("%s, %.1f deg off the view"),TD.Id,Off));
  AsStep(Tag+TEXT(" 2 looked at 3 s"),Off>=0&&Off<=S47Gaze::SeenDeg?TEXT("PASS"):TEXT("FAIL"),FString::Printf(TEXT("%.1f deg off the view (%.0f wanted), %s"),Off,S47Gaze::SeenDeg,S47TownAnchors::HoldingNow()?TEXT("still up"):TEXT("already over")));
  Go(106,0);return;
 }
 // ---- 106: its gaze line, its end; on night 29 the refuge ----
 if(Stage==106)
 {
  AsAim(P,TStage());
  const FString Gz=Heard(*(FString(TEXT("S47: gaze "))+TD.Id));
  const FString Over=TLine(TEXT(": over"));
  if((Gz.IsEmpty()||Over.IsEmpty())&&Age-At<TD.WaitS+S47TownAnchors::GoS+10.)return;
  if(StrictTown)
  {
   const auto Records=S47Gaze::Records().FilterByPredicate([&](const S47Gaze::FRecord& R){return R.Night==Night&&R.Id==TD.Id;});
   if(Records.Num()!=1||Records[0].Verdict!=S47Gaze::EVerdict::Seen||Records[0].Secs<S47Gaze::SeenSecs)
   {
    AsStep(Tag,TEXT("FAIL"),TEXT("expected one real seen record for this night"));End(TEXT("Plaza observation"));return;
   }
  }
  if(BudgetRun)
  {
   const auto& Book=S47LoudSlots::Tonight();
   const FString Key=FString(TEXT("glimpse:"))+TD.Id;
   const int32 Slot=Book.SpentKeys.IndexOfByKey(Key);
   const FString Action=TR.K==S47TownAnchors::EAnchor::Room6Window?
    TLine(TEXT(": the shadow glides across the window (looked at,")):TLine(TEXT(": goes (seen after "));
   const FString Prefix=FString(TEXT("S47: anchor "))+TD.Id;
   const auto Lines=AsRun.Tap->Copy();
   int32 Show=-1,Move=-1,Gone=-1,Seen=-1,Hits=0;
   for(int32 I=AsRun.TapFrom;I<Lines.Num();++I)
   {
    if(Lines[I].StartsWith(Prefix+TEXT(": shows"))){Show=I;++Hits;}
    if(!Action.IsEmpty()&&Lines[I]==Action){Move=I;++Hits;}
    if(Lines[I].StartsWith(Prefix+TEXT(": over"))){Gone=I;++Hits;}
    if(Lines[I].StartsWith(FString(TEXT("S47: gaze "))+TD.Id+TEXT(" "))){Seen=I;++Hits;}
   }
   AsNote(TEXT("after observation: ")+S47LoudSlots::Readout());
   const int32 Cost=S47NightBudget::CostOf(S47LoudSlots::ESys::Glimpse,TD.Id).Points;
   int64 Charged=0;TSet<FString> ChargedKeys;
   if(Book.SpentKeys.Num()!=Book.SpentPts.Num())
   {AsStep(Tag,TEXT("FAIL"),TEXT("unpaired spending entries"));End(TEXT("budget audit"));return;}
   for(int32 I=0;I<Book.SpentKeys.Num();++I)
   {
    const auto& Item=Book.SpentKeys[I];
    if(ChargedKeys.Contains(Item)||Book.SpentPts[I]<0)
    {AsStep(Tag,TEXT("FAIL"),TEXT("duplicate or invalid spend"));End(TEXT("budget audit"));return;}
    ChargedKeys.Add(Item);
    if(!Book.ReportKeys.Contains(Item))Charged+=Book.SpentPts[I];
   }
   if(Charged!=Book.Spent||Book.Spent<Cost||Cost!=((BudgetIndex==0||TR.K==S47TownAnchors::EAnchor::DinerWindow)?1:2))
   {AsStep(Tag,TEXT("FAIL"),TEXT("non-report total or town cost mismatch"));End(TEXT("budget audit"));return;}
   if(Hits!=4||Show<0||Move<=Show||Gone<=Move||Seen<=Gone||!Gz.Contains(TEXT(" seen "))||!Over.Contains(TEXT("over (gone; seen after "))
      ||S47TownAnchors::HoldingNow()||Book.Refused.Contains(Key)||!Book.Granted.Contains(Key)||Book.ExemptKeys.Contains(Key)||Book.ReportKeys.Contains(Key)
      ||Book.PendingSight.Contains(Key)||!Book.SpentPts.IsValidIndex(Slot)||Book.SpentPts[Slot]!=Cost)
   {AsStep(Tag,TEXT("FAIL"),TEXT("expected one ordered observation and real non-exempt spend"));End(TEXT("live observation"));return;}
  }
  if(Plaza&&(!Gz.Contains(TEXT("town:plaza_marquee seen "))||!Over.Contains(TEXT("over (gone; seen after "))
     ||S47TownAnchors::HoldingNow()||TLine(TEXT(": goes (seen after ")).IsEmpty()
     ||(Night!=29&&!TLine(TEXT(": night 29,")).IsEmpty())))
  {
   AsStep(Tag,TEXT("FAIL"),TEXT("missing fresh seen/gone sequence or stale refuge"));End(TEXT("Plaza gaze"));return;
  }
  if(!AsRun.bGazeLog)AsStep(Tag+TEXT(" 3 gaze line"),TEXT("SKIP"),TEXT("s47.gaze.Log 0"));
  else AsStep(Tag+TEXT(" 3 gaze line 'seen'"),Gz.Contains(TEXT(" seen"))?TEXT("PASS"):TEXT("FAIL"),Gz.IsEmpty()?FString(TEXT("no gaze line")):Gz.TrimStartAndEnd());
  AsStep(Tag+TEXT(" 4 it is over"),Over.IsEmpty()?TEXT("FAIL"):TEXT("PASS"),Over.IsEmpty()?FString(TEXT("no 'over' line")):Over.TrimStartAndEnd());
  if(TR.K==S47TownAnchors::EAnchor::PlazaMarquee&&TR.Night==S47TownAnchors::RefugeNight)
  {
   const FString Ref=TLine(TEXT(": night 29, the marquee's light is up"));
   bool bLightOk=!Ref.IsEmpty();
   if(Plaza)
   {
    double StageY=0.,LampY=0.;
    FVector Actual;
    bLightOk=bLightOk&&Ref.Contains(TEXT(", ground 1, "))&&Ref.Contains(TEXT(", registered 1, visible 1"))
     &&FParse::Value(*Ref,TEXT("stage "),StageY)&&FParse::Value(*Ref,TEXT("lamp "),LampY)
     &&S47TownAnchors::StageScene(M,TR.K,Actual)&&FMath::IsNearlyEqual(StageY,Actual.Y,.002)
     &&FMath::IsNearlyEqual(LampY,StageY-.8,.002);
   }
   AsStep(Tag+TEXT(" 5 night 29's refuge light"),bLightOk?TEXT("PASS"):TEXT("FAIL"),Ref.IsEmpty()?FString(TEXT("no refuge line")):Ref.TrimStartAndEnd());
  }
  TNext();return;
 }
}
