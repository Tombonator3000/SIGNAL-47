// Opt-in player-height views of the arrival work. This is a camera fixture, not a driving test.
#include "S47Web.h"
#include "S47SaroArrival.h"
#include "S47Flow.h"
#include "S47Main.h"
#include "S47Startup.h"
#include "S47Story.h"
#include "S47Warmup.h"
#include "S47Freeform.h"
#include "S47Sky.h"
#include "S47WorldLife.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47World.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformFileManager.h"
#include "GenericPlatform/GenericPlatformFile.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "TimerManager.h"
#include "UnrealClient.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47ArrivalViews, Log, All);

bool AS47Web::AuditSaroArrival(TArray<FString>& Lines) const
{
 return SaroArrival && SaroArrival->Audit(Lines);
}

void AS47Web::BeginSaroArrivalViews()
{
 const bool SurfaceViews=FParse::Param(FCommandLine::Get(),TEXT("S47SaroSurfaceViews"));
 if(!SurfaceViews&&!FParse::Param(FCommandLine::Get(),TEXT("S47SaroViews")))return;
 struct FState
 {
  bool Done=false,Placed=false,Held=false,MenuWasPaused=false,StoryWasPaused=false;
  int32 Index=0,LastLight=INDEX_NONE;
  double Since=0,Hold=2;
  uint64 PlacedFrame=0;
  FString Shots;
 };
 const auto P=MakeShared<FState>();FParse::Value(FCommandLine::Get(),TEXT("S47SaroShots="),P->Shots);
 const TWeakObjectPtr<AS47Web> Self=this;FTimerHandle Timer;
 GetWorldTimerManager().SetTimer(Timer,[Self,P,SurfaceViews] {
  if(P->Done)return;
  AS47Web* W=Self.Get();US47Main* M=W?US47Main::Get(W):nullptr;
  if(!M||!M->Flow||!M->Story||!M->World||!M->Player||S47Startup::Blocking()||M->Flow->bStarting||M->World->bBusy||M->Mode!=US47Main::EMode::Play)return;
  // BILDEPROVER-AVSLUTT-20261115: the tour ends the game itself once the last PNG is complete (signature and IEND, as S47ProductionViews
  // checks it), at most 10 s after the request, also on failure (no file to wait for). -S47SaroViewsNoExit keeps the game open.
  const bool bNoExit=FParse::Param(FCommandLine::Get(),TEXT("S47SaroViewsNoExit"));
  const auto QuitSoon=[W,M,P,bNoExit](int32 Code,const FString& Last){
   if(P->Held)
   {
    M->bPausedByMenu=P->MenuWasPaused;
    M->Story->SetPaused(P->StoryWasPaused);
    P->Held=false;
   }
   if(bNoExit)return;
   const TSharedRef<FTimerHandle> Handle=MakeShared<FTimerHandle>();const TSharedRef<int32> Waits=MakeShared<int32>(0);
   W->GetWorldTimerManager().SetTimer(*Handle,[Code,Last,Waits]{
    bool bWritten=Last.IsEmpty();
    if(!bWritten)
    {
     TUniquePtr<IFileHandle> File(FPlatformFileManager::Get().GetPlatformFile().OpenRead(*Last,true));
     static const uint8 Signature[]={137,80,78,71,13,10,26,10};
     static const uint8 End[]={0,0,0,0,73,69,78,68,174,66,96,130};
     uint8 Header[8],Tail[12];
     bWritten=File&&File->Size()>=20&&File->Read(Header,sizeof(Header))&&File->Seek(File->Size()-sizeof(Tail))&&File->Read(Tail,sizeof(Tail))
      &&FMemory::Memcmp(Header,Signature,sizeof(Header))==0&&FMemory::Memcmp(Tail,End,sizeof(Tail))==0;
    }
    if(bWritten||++*Waits>40)FPlatformMisc::RequestExitWithStatus(false,Code);
   },.25f,true);
  };
  auto Fail=[P,QuitSoon](const TCHAR* Why){P->Done=true;UE_LOG(LogS47ArrivalViews,Error,TEXT("S47: SARO arrival views FAIL: %s"),Why);QuitSoon(1,FString());};
  FString UserDir;
  if(!M->Flow->bDevRun||M->Flow->CaseId!=0||!FParse::Value(FCommandLine::Get(),TEXT("UserDir="),UserDir)||
   !FPaths::IsUnderDirectory(FPaths::ConvertRelativePathToFull(M->Flow->Saves.Dir),FPaths::ConvertRelativePathToFull(UserDir))||P->Shots.IsEmpty())
  {Fail(TEXT("requires isolated unsaved developer profile and S47SaroShots"));return;}
  struct FView {const TCHAR* Name;FVector Foot,Target;};
  static const FView ArrivalViews[]={
   {TEXT("arrival"),FVector(-22.8,0,27),FVector(-11,1,14.8)},
   {TEXT("sign"),FVector(-11.3,0,20.8),FVector(-7.3,.9,15.5)},
   {TEXT("visitor-sign"),FVector(-15.8,0,13.8),FVector(-15.8,.85,10.85)},
   {TEXT("entrance"),FVector(-14,0,8.2),FVector(-6.7,1.25,5.7)},
   {TEXT("entrance-close"),FVector(-9.9,0,5.7),FVector(-6.25,1.35,5.7)},
   {TEXT("windows"),FVector(-4,0,-8),FVector(0,1.8,-3.45)},
   {TEXT("room"),FVector(2.3,0,1.75),FVector(.2,1.5,-3.45)}};
  static const FView SurfaceShots[]={
   {TEXT("approach"),FVector(-22.8,0,27),FVector(-1,-.5,23)},
   {TEXT("visitor-path"),FVector(-17.5,0,10),FVector(-8,-.3,5.7)},
   {TEXT("service-road"),FVector(-1,0,24.5),FVector(19,-.3,15)},
   {TEXT("ramp-side"),FVector(5.5,0,17.4),FVector(10,-.3,14.4)},
   {TEXT("staff-parking"),FVector(36,0,23),FVector(28,-.4,8)}};
  const FView* Views=SurfaceViews?SurfaceShots:ArrivalViews;
  const int32 ViewCount=SurfaceViews?UE_ARRAY_COUNT(SurfaceShots):UE_ARRAY_COUNT(ArrivalViews);
  static const TCHAR* Lights[]={TEXT("day"),TEXT("dusk"),TEXT("night")};
  static const double Clocks[]={-8.5*3600,-4.5*3600,-2*3600};
  const int32 View=P->Index%ViewCount,Light=P->Index/ViewCount;
  const double Now=FPlatformTime::Seconds();
  const bool Free=M->IsFreeform();
  if(P->Held&&!Free){Fail(TEXT("session changed during Freeform capture"));return;}
  if(Free&&(S47Warmup::Blocking()||!M->UI||M->UI->Faded()))
  {
   P->Since=Now;P->PlacedFrame=GFrameCounter;return;
  }
  // Without dusk stretch the sky reaches night by 19:07. Use the production fixture's 18:30 dusk.
  const double Target=Light==1 ? 18.5*3600. : 86400.+Clocks[Light];
  if(!P->Placed)
  {
   if(M->World->Area!=TEXT("saro")||M->World->bDriving){Fail(TEXT("start at SARO, on foot"));return;}
   const auto& V=Views[View];
   if(!M->Player->Walkable(V.Foot.X,V.Foot.Z)){Fail(TEXT("view fixture is outside walkable SARO"));return;}
   P->Hold=Free&&P->LastLight!=Light ? 5. : 2.;
   if(!Free)M->Story->SetClock(Clocks[Light]);
   else if(P->LastLight!=Light)
   {
    if(!M->Freeform){Fail(TEXT("missing Freeform session"));return;}
    if(!P->Held)
    {
     P->MenuWasPaused=M->bPausedByMenu;
     P->StoryWasPaused=M->Story->IsPaused();
     P->Held=true;
    }
    M->bPausedByMenu=true;
    M->Story->SetPaused(true);
    double Advance=Target-FMath::Fmod(M->Freeform->Clock(),86400.);
    if(Advance<0)Advance+=86400.;
    if(!M->Freeform->TestAdvance(Advance)){Fail(TEXT("cannot advance Freeform clock"));return;}
    P->LastLight=Light;
   }
   M->Player->Place(V.Foot.X,V.Foot.Z,0);
   const FVector D=V.Target-FVector(V.Foot.X,M->Player->FloorY+M->Player->Eye,V.Foot.Z);
   M->Player->Yaw=FMath::Atan2(-D.X,-D.Z);M->Player->Pitch=FMath::Atan2(D.Y,FMath::Sqrt(D.X*D.X+D.Z*D.Z));
   P->Placed=true;P->Since=Now;P->PlacedFrame=GFrameCounter;return;
  }
  if(Now-P->Since<P->Hold||(Free&&GFrameCounter-P->PlacedFrame<30))return;
  TArray<FString> Lines;const bool Ok=W->AuditSaroArrival(Lines);
  if(P->Index==0)for(const FString& Line:Lines)UE_LOG(LogS47ArrivalViews,Display,TEXT("S47: arrival %s"),*Line);
  if(!Ok){Fail(TEXT("native arrival geometry/collision audit"));return;}
  IFileManager::Get().MakeDirectory(*P->Shots,true);
  const FString Name=FString(Lights[Light])+TEXT("-")+Views[View].Name;
  if(Free)
  {
   if(!P->Held||!M->bPausedByMenu||!M->Story->IsPaused()||!M->Freeform||!M->Life||!M->Life->Sky)
   {Fail(TEXT("Freeform clock or sky unavailable"));return;}
   const double Session=FMath::Fmod(M->Freeform->Clock(),86400.);
   const double Story=M->Story->Clock(),Sky=M->Life->Sky->ClockOfDay,Daylight=M->Life->Sky->Daylight();
   const bool Lit=Light==0 ? Daylight>.99 : Light==1 ? Daylight>0.&&Daylight<1. : Daylight>=0.&&Daylight<.01;
   UE_LOG(LogS47ArrivalViews,Display,TEXT("S47: arrival clock %s session=%.2f story=%.2f sky=%.2f daylight=%.5f frames=%llu"),
    *Name,Session,Story,Sky,Daylight,GFrameCounter-P->PlacedFrame);
   if(!Lit||!FMath::IsNearlyEqual(Session,Target,1.)||!FMath::IsNearlyEqual(Story,Target,1.)||!FMath::IsNearlyEqual(Sky,Target,1.))
   {Fail(TEXT("Freeform capture clock or daylight mismatch"));return;}
  }
  const FString File=P->Shots/(Name+TEXT(".png"));
  if(IFileManager::Get().FileExists(*File)){Fail(TEXT("refusing to overwrite view evidence"));return;}
  // Camera setup/parking toasts obscure the lot in short developer fixtures; retain the HUD.
  if(M->UI)M->UI->ClearToasts();
  FScreenshotRequest::RequestScreenshot(File,true,false);
  UE_LOG(LogS47ArrivalViews,Display,TEXT("S47: SARO arrival view %s floor=%.4f eye=%.4f clock=%.3f; camera fixture"),*Name,M->Player->FloorY,M->Player->FloorY+M->Player->Eye,M->Story->Clock());
  ++P->Index;P->Placed=false;
  if(P->Index==ViewCount*(SurfaceViews?1:UE_ARRAY_COUNT(Lights)))
  {
   P->Done=true;UE_LOG(LogS47ArrivalViews,Display,TEXT("S47: SARO arrival views PASS %d player-height fixtures; driving and input checked separately"),P->Index);
   QuitSoon(0,File);
  }
 },.1f,true);
}
