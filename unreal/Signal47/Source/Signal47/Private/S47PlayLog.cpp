#include "S47PlayLog.h"
#include "S47Drive.h"
#include "S47FieldCamera.h"
#include "S47Flashlight.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47Gamepad.h"
#include "S47HUD.h"
#include "S47Inter.h"
#include "S47Keys.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47World.h"
#include "HAL/CriticalSection.h"
#include "HAL/PlatformFileManager.h"
#include "HAL/PlatformTime.h"
#include "Misc/CommandLine.h"
#include "Misc/CoreDelegates.h"
#include "Misc/OutputDevice.h"
#include "Misc/OutputDeviceRedirector.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "UObject/UObjectGlobals.h"
#include "Widgets/SWidget.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47Play,Log,All);

namespace S47PlayLogLocal
{
 // The log's own lines worth a line here (what the Director starts, the time away, saves, purchases, errors). Any thread may
 // write the log, so they wait here for the game thread (Step), and are dropped there unless this is a Freeform night.
 class FListen:public FOutputDevice
 {
 public:
  FCriticalSection Lock;
  TArray<TPair<FString,FString>> Pending; // kind, text
  TArray<TPair<double,FString>> Lately;   // seconds, "category: text"
  virtual bool CanBeUsedOnAnyThread() const override{return true;}
  virtual bool CanBeUsedOnMultipleThreads() const override{return true;}
  virtual void Serialize(const TCHAR* V,ELogVerbosity::Type Verbosity,const FName& Category) override
  {
   static const FName Own(TEXT("LogS47Play"));
   if(!V||Category==Own)return;
   // D76-RECEIVER: the last few lines of any kind, with their time, for what a long frame had in it (HITCH, Step)
   {
    FScopeLock Hold(&Lock);
    if(Lately.Num()>=6)Lately.RemoveAt(0,1,EAllowShrinking::No);
    Lately.Emplace(FPlatformTime::Seconds(),Category.ToString()+TEXT(": ")+FString(FMath::Min(FCString::Strlen(V),140),V));
   }
   const ELogVerbosity::Type Level=ELogVerbosity::Type(Verbosity&ELogVerbosity::VerbosityMask);
   const TCHAR* Kind=nullptr;FString Text;
   if(Level!=ELogVerbosity::NoLogging&&Level<=ELogVerbosity::Error){Kind=TEXT("ERROR");Text=FString::Printf(TEXT("%s: %s"),*Category.ToString(),V);}
   else if(FCString::Strncmp(V,TEXT("S47"),3)==0&&FCString::Strstr(V,TEXT("FAIL"))&&!FCString::Strstr(V,TEXT("S47 PLAY"))){Kind=TEXT("ERROR");Text=V;}
   else if(FCString::Strncmp(V,TEXT("S47: "),5)==0)
   {
    const TCHAR* S=V+5;
    auto Starts=[S](const TCHAR* P){return FCString::Strncmp(S,P,FCString::Strlen(P))==0;};
    if(Starts(TEXT("Freeform event "))&&FCString::Strstr(S,TEXT(" variant")))
    {
     // "Freeform event <id> variant<n> day<n>": only the name
     FString Rest(S+15);int32 Sp=INDEX_NONE;if(Rest.FindChar(TEXT(' '),Sp))Rest.LeftInline(Sp);
     Kind=TEXT("EVENT");Text=Rest;
    }
    else if(Starts(TEXT("the time away: taken"))||Starts(TEXT("the time away: back at"))){Kind=TEXT("TAKEN");Text=S+15;}
    else if(Starts(TEXT("saved "))){Kind=TEXT("SAVE");Text=S;}
    else if(Starts(TEXT("loaded "))){Kind=TEXT("LOAD");Text=S;}
    else if(Starts(TEXT("opening bought: "))||Starts(TEXT("town: paid "))||Starts(TEXT("motel room "))){Kind=TEXT("BUY");Text=S;}
   }
   if(!Kind)return;
   FScopeLock Hold(&Lock);
   if(Pending.Num()<200)Pending.Emplace(Kind,MoveTemp(Text));
  }
 };

 struct FState
 {
  bool bInstalled=false,bOff=false;
  FListen* Listen=nullptr;
  IFileHandle* File=nullptr;
  FString Path;
  S47PlayLog::FGate Gate;
  TArray<FString> Recent;       // the last five lines (kind and text), for a mark
  int32 Marks=0,Written=0;
  TWeakObjectPtr<US47Main> Bound; // the main whose keys have the mark's handler
  // what Step watches
  bool bWatching=false,bDriving=false,bEngine=true,bDead=false;
  int32 Cash=0,Loan=0;
  FString Area,Panel,Feedback,LastToast;
  const SWidget* Modal=nullptr;
  double Clock=0,TakenAt=-1e9,LastToastAt=-1e9;
  bool bQuiet=false;            // the mark's own toast is not a line
  // D76-RECEIVER: long frames (HITCH)
  double StepAt=0,HitchAt=-1e9;
  int32 WrittenAtStep=0;
  int32 Collections=0; // garbage collections since the last step (the delegate runs on the game thread)
 };
 FState& St(){static FState S;return S;}

 FString Hm(double Clock)
 {
  const double Day=FMath::Fmod(FMath::Max(0.,Clock),86400.);
  return FString::Printf(TEXT("%02d:%02d"),int32(Day/3600.),int32(FMath::Fmod(Day,3600.)/60.));
 }
 FString PanelOf(US47Main* M)
 {
  const TSharedPtr<SWidget> W=M&&M->Hud?M->Hud->ModalWidget():nullptr;
  return W.IsValid()?W->GetTypeAsString():FString();
 }
 bool LongKind(const TCHAR* Kind)
 {
  for(const TCHAR* K:{TEXT("TOAST"),TEXT("ALERT"),TEXT("THOUGHT"),TEXT("LOOK"),TEXT("ERROR")})if(FCString::Strcmp(Kind,K)==0)return true;
  return false;
 }
 bool On(US47Main* M)
 {
  return M&&S47PlayLog::Allowed(M->IsFreeform(),M->Freeform.IsValid()&&M->Freeform->Active(),M->Flow&&M->Flow->StoryNight(),M->Mode==US47Main::EMode::Title,St().bOff);
 }
 void Close()
 {
  FState& S=St();
  if(S.Listen&&GLog)GLog->RemoveOutputDevice(S.Listen);
  if(S.File){S.File->Flush();delete S.File;S.File=nullptr;}
 }
 void Install()
 {
  FState& S=St();
  if(S.bInstalled)return;
  S.bInstalled=true;
  S.bOff=FParse::Param(FCommandLine::Get(),TEXT("S47NoPlayLog"));
  if(S.bOff){UE_LOG(LogS47Play,Display,TEXT("S47: play log off (-S47NoPlayLog)"));return;}
  S.Listen=new FListen();
  if(GLog)GLog->AddOutputDevice(S.Listen);
  FCoreDelegates::OnEnginePreExit.AddStatic(&Close);
  FCoreUObjectDelegates::GetPostGarbageCollect().AddLambda([]{++St().Collections;});
 }
 void Write(const FString& Line)
 {
  FState& S=St();
  if(!S.File&&S.Path.IsEmpty())
  {
   S.Path=FPaths::Combine(FPaths::ProjectLogDir(),S47PlayLog::FileName(FDateTime::Now()));
   IPlatformFile& Pf=FPlatformFileManager::Get().GetPlatformFile();
   Pf.CreateDirectoryTree(*FPaths::ProjectLogDir());
   S.File=Pf.OpenWrite(*S.Path,true,false);
   UE_LOG(LogS47Play,Display,TEXT("S47: play log %s%s"),*S.Path,S.File?TEXT(""):TEXT(" could not be opened"));
  }
  if(S.File)
  {
   const FTCHARToUTF8 U(*(Line+TEXT("\n")));
   // D76-RECEIVER (Tom, d76: the receiver PC stuttered while searching): a write only. Flush() here was an fdatasync on the game
   // thread for every line, 7 to 10 ms each in d76's log (more while the disk is busy), and a receiver step writes two or three
   // lines in one frame. A written line is with the system at once and outlives a crash of the game; the file is flushed on close.
   S.File->Write(reinterpret_cast<const uint8*>(U.Get()),U.Length());
  }
 }
}

FString S47PlayLog::Line(const FString& Real,int32 Day,double Clock,const FString& Area,double X,double Z,const TCHAR* Kind,const FString& What)
{
 FString W=What.Replace(TEXT("\r"),TEXT("")).Replace(TEXT("\n"),TEXT(" / ")).TrimStartAndEnd();
 if(W.Len()>400)W=W.Left(397)+TEXT("...");
 return FString::Printf(TEXT("%s | dag %d %s | %s (%.0f %.0f) | %s | %s"),*Real,Day,*S47PlayLogLocal::Hm(Clock),Area.IsEmpty()?TEXT("?"):*Area,X,Z,Kind,*W);
}

FString S47PlayLog::FileName(const FDateTime& At)
{
 return FString::Printf(TEXT("S47Play-%04d-%02d-%02d_%02d%02d.log"),At.GetYear(),At.GetMonth(),At.GetDay(),At.GetHour(),At.GetMinute());
}

bool S47PlayLog::Allowed(bool bFreeform,bool bActive,bool bStoryNight,bool bTitle,bool bOff)
{
 return !bOff&&bFreeform&&bActive&&!bStoryNight&&!bTitle;
}

FString S47PlayLog::HitchText(double Ms,const FString& Panel,int32 Collections,int32 PlayLines,const TArray<FString>& Logged)
{
 return FString::Printf(TEXT("%.0f ms | panel %s | gc %d | play lines %d | log: %s"),Ms,Panel.IsEmpty()?TEXT("none"):*Panel,Collections,PlayLines,
  Logged.IsEmpty()?TEXT("-"):*FString::Join(Logged,TEXT(" // ")));
}

bool S47PlayLog::FGate::Pass(const TCHAR* Kind,const FString& What,double NowReal)
{
 const double Window=S47PlayLogLocal::LongKind(Kind)?10.:1.;
 const FString K=FString(Kind)+TEXT("|")+What;
 if(const double* At=Seen.Find(K);At&&NowReal-*At<Window)return false;
 if(Seen.Num()>512)for(auto It=Seen.CreateIterator();It;++It)if(NowReal-It.Value()>10.)It.RemoveCurrent();
 Seen.Add(K,NowReal);
 return true;
}

void S47PlayLog::Note(US47Main* M,const TCHAR* Kind,const FString& What)
{
 using namespace S47PlayLogLocal;
 FState& S=St();
 if(!IsInGameThread()||!Kind||!On(M))return;
 const bool bToast=FCString::Strcmp(Kind,TEXT("TOAST"))==0||FCString::Strcmp(Kind,TEXT("ALERT"))==0;
 if(bToast){S.LastToast=What;S.LastToastAt=FPlatformTime::Seconds();if(S.bQuiet)return;}
 if(FCString::Strcmp(Kind,TEXT("MARK"))!=0&&!S.Gate.Pass(Kind,What,FPlatformTime::Seconds()))return;
 const FVector P=M->Player?M->Player->Pos:FVector::ZeroVector;
 const FString L=Line(FDateTime::Now().ToString(TEXT("%H:%M:%S")),M->Freeform->Day(),M->Freeform->Clock(),M->World?M->World->Area:FString(),P.X,P.Z,Kind,What);
 Write(L);
 ++S.Written;
 UE_LOG(LogS47Play,Display,TEXT("S47 PLAY: %s"),*L);
 if(FCString::Strcmp(Kind,TEXT("MARK"))!=0){S.Recent.Add(FString::Printf(TEXT("%s %s"),Kind,*What.Left(120)));if(S.Recent.Num()>5)S.Recent.RemoveAt(0);}
}

void S47PlayLog::Key(US47Main* M,FName Action,const FKey& Pressed)
{
 static const FName Skip[]={TEXT("use"),TEXT("mark"),TEXT("forward"),TEXT("back"),TEXT("left"),TEXT("right"),TEXT("run")};
 for(const FName& N:Skip)if(Action==N)return; // (a use is its own line, AS47HUD::Use; the mark writes its own)
 if(!S47PlayLogLocal::On(M))return;
 const S47Keys::FAction* A=Action.IsNone()?nullptr:S47Keys::Find(Action);
 FString What=FString::Printf(TEXT("%s [%s]"),A?*A->Label:*(Action.IsNone()?Pressed.GetFName().ToString():Action.ToString()),*S47Keys::Short(Pressed));
 if(Action==TEXT("camera")&&M->FieldCamera)What+=M->FieldCamera->bRaised?TEXT(" raised"):TEXT(" lowered");
 else if(Action==TEXT("shutter"))What+=TEXT(" photo taken");
 else if(Action==TEXT("light")&&M->Night&&M->Night->Flashlight)What+=M->Night->Flashlight->bOn?TEXT(" on"):TEXT(" off");
 Note(M,TEXT("KEY"),What);
}

void S47PlayLog::Use(US47Main* M,const FString& Id)
{
 if(!S47PlayLogLocal::On(M))return;
 const FString Label=M->Inter?M->Inter->LabelOf(Id):FString();
 Note(M,TEXT("USE"),Label.IsEmpty()?Id:FString::Printf(TEXT("%s \"%s\""),*Id,*Label));
}

bool S47PlayLog::Mark(US47Main* M)
{
 using namespace S47PlayLogLocal;
 FState& S=St();
 if(!On(M))return false;
 const int32 N=++S.Marks;
 const FDateTime Now=FDateTime::Now();
 const FString Shot=FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("Screenshots"),FString::Printf(TEXT("S47Mark-%d-%s.png"),N,*Now.ToString(TEXT("%Y%m%d_%H%M%S"))));
 FScreenshotRequest::RequestScreenshot(Shot,true,false);
 const FString Panel=PanelOf(M);
 const bool bDriving=M->World&&M->World->bDriving;
 Note(M,TEXT("MARK"),FString::Printf(TEXT("#%d | panel %s | %s | cash $%d loan $%d | shot %s | last: %s"),N,Panel.IsEmpty()?TEXT("none"):*Panel,
  bDriving?TEXT("driving"):TEXT("on foot"),M->Freeform->Budget(),M->Freeform->Debt(),*FPaths::GetCleanFilename(Shot),S.Recent.IsEmpty()?TEXT("-"):*FString::Join(S.Recent,TEXT(" // "))));
 if(M->UI){TGuardValue<bool> Quiet(S.bQuiet,true);M->UI->Toast(FString::Printf(TEXT("Marked (#%d)"),N),2.f);}
 return true;
}

void S47PlayLog::Step(US47Main* M,double Dt)
{
 using namespace S47PlayLogLocal;
 (void)Dt;
 FState& S=St();
 Install();
 if(S.bOff||!M)return;
 // D76-RECEIVER: the time since the last step is the frame just gone, with what it had in it
 const double NowS=FPlatformTime::Seconds(),From=S.StepAt;
 const double Frame=From>0?NowS-From:0.;
 S.StepAt=NowS;
 const int32 Gc=S.Collections,PlayLines=S.Written-S.WrittenAtStep;
 S.Collections=0;S.WrittenAtStep=S.Written;
 if(S.Bound.Get()!=M)
 {
  S.Bound=M;
  const TWeakObjectPtr<US47Main> W=M;
  if(!M->Keys.ContainsByPredicate([](const US47Main::FKeyHandler& K){return K.Action==FName(TEXT("mark"));}))
   M->OnAction(TEXT("mark"),[W]{return W.IsValid()&&Mark(W.Get());},true);
 }
 TArray<TPair<FString,FString>> Got;
 if(S.Listen){FScopeLock Hold(&S.Listen->Lock);Got=MoveTemp(S.Listen->Pending);S.Listen->Pending.Reset();}
 if(!On(M)){S.bWatching=false;return;}
 for(const TPair<FString,FString>& P:Got)
 {
  if(P.Key==TEXT("TAKEN"))S.TakenAt=FPlatformTime::Seconds();
  if(P.Key==TEXT("LOAD"))S.bWatching=false; // the state jumps: watch from here again
  Note(M,*P.Key,P.Value);
 }
 FS47FreeformSession& F=*M->Freeform;
 const FString Area=M->World?M->World->Area:FString();
 const bool bDriving=M->World&&M->World->bDriving;
 const FS47DriveController* Drive=bDriving&&M->World?M->World->CabDrive():nullptr;
 const bool bEngine=Drive?Drive->bEngine:true;
 const TSharedPtr<SWidget> Modal=M->Hud?M->Hud->ModalWidget():nullptr;
 if(!S.bWatching||M->Mode!=US47Main::EMode::Play)
 {
  S.bWatching=M->Mode==US47Main::EMode::Play;
  S.Cash=F.Budget();S.Loan=F.Debt();S.Area=Area;S.bDriving=bDriving;S.bEngine=bEngine;S.Clock=F.Clock();S.bDead=F.Dead();
  S.Modal=Modal.Get();S.Panel=PanelOf(M);S.Feedback=F.FeedbackText();
  return;
 }
 if(Frame>S47PlayLog::HitchSeconds&&!M->bPausedByMenu&&NowS-S.HitchAt>=1.)
 {
  S.HitchAt=NowS;
  TArray<FString> Had;
  if(S.Listen){FScopeLock Hold(&S.Listen->Lock);for(const TPair<double,FString>& L:S.Listen->Lately)if(L.Key>=From)Had.Add(L.Value);}
  Note(M,TEXT("HITCH"),HitchText(Frame*1000.,PanelOf(M),Gc,PlayLines,Had));
 }
 // panels
 if(Modal.Get()!=S.Modal)
 {
  const FString Now=PanelOf(M);
  Note(M,TEXT("PANEL"),S.Panel.IsEmpty()?TEXT("open ")+Now:Now.IsEmpty()?TEXT("closed ")+S.Panel:S.Panel+TEXT(" -> ")+Now);
  S.Modal=Modal.Get();S.Panel=Now;
 }
 // the money, and why (the toast or the feedback that came with it, else the panel it was in)
 if(F.Budget()!=S.Cash||F.Debt()!=S.Loan)
 {
  FString Why;
  if(FPlatformTime::Seconds()-S.LastToastAt<1.5)Why=S.LastToast;
  else if(F.FeedbackText()!=S.Feedback&&!F.FeedbackText().IsEmpty())Why=F.FeedbackText();
  else Why=S.Panel.IsEmpty()?TEXT("-"):TEXT("in ")+S.Panel;
  Note(M,TEXT("CASH"),FString::Printf(TEXT("%+d -> $%d (loan $%d) | %s"),F.Budget()-S.Cash,F.Budget(),F.Debt(),*Why));
  S.Cash=F.Budget();S.Loan=F.Debt();
 }
 S.Feedback=F.FeedbackText();
 if(Area!=S.Area){Note(M,TEXT("AREA"),S.Area+TEXT(" -> ")+Area);S.Area=Area;}
 if(bDriving!=S.bDriving){Note(M,TEXT("CAR"),bDriving?(M->World->bCommuteVehicle?TEXT("in (own car)"):TEXT("in (truck)")):TEXT("out"));S.bDriving=bDriving;S.bEngine=bEngine;}
 else if(bDriving&&bEngine!=S.bEngine){Note(M,TEXT("CAR"),bEngine?TEXT("engine started"):TEXT("engine off"));S.bEngine=bEngine;}
 // a rest or lost time: the clock past ten minutes in one frame
 const double Clock=F.Clock();
 if(Clock-S.Clock>600.)
 {
  const bool bTaken=FPlatformTime::Seconds()-S.TakenAt<60.;
  const TCHAR* Where=F.LastRest()==FS47FreeformSession::ERest::Motel?TEXT("motel"):F.LastRest()==FS47FreeformSession::ERest::Field?TEXT("field"):TEXT("station");
  Note(M,bTaken?TEXT("LOST"):TEXT("REST"),FString::Printf(TEXT("%s %s -> dag %d %s (%.0f min)%s"),bTaken?TEXT("lost time"):TEXT("rest/sleep"),*Hm(S.Clock),F.Day(),*Hm(Clock),(Clock-S.Clock)/60.,
   bTaken?TEXT(""):*FString::Printf(TEXT(", last rest at the %s"),Where)));
 }
 S.Clock=Clock;
 if(F.Dead()&&!S.bDead)Note(M,TEXT("DEATH"),TEXT("contact: the run is lost (load the last save)"));
 S.bDead=F.Dead();
}

bool S47PlayLog::SelfTest(TArray<FString>& Lines)
{
 bool bOk=true;
 auto Check=[&](bool bPass,const TCHAR* What){Lines.Add(FString::Printf(TEXT("%s playlog: %s"),bPass?TEXT("ok  "):TEXT("FAIL"),What));bOk&=bPass;};
 Check(Line(TEXT("23:14:05"),3,86400.*2+5400,TEXT("saro"),12.4,-39.6,TEXT("USE"),TEXT("ff:parcel \"Pick up\""))==TEXT("23:14:05 | dag 3 01:30 | saro (12 -40) | USE | ff:parcel \"Pick up\""),TEXT("the line's format"));
 Check(Line(TEXT("08:00:00"),1,8*3600,FString(),0,0,TEXT("TOAST"),TEXT("one\ntwo"))==TEXT("08:00:00 | dag 1 08:00 | ? (0 0) | TOAST | one / two"),TEXT("no area, a text on two lines on one"));
 Check(Line(TEXT("x"),1,0,TEXT("a"),0,0,TEXT("K"),FString::ChrN(900,'z')).Len()<450,TEXT("a long text is cut"));
 const FString Name=FileName(FDateTime(2026,11,15,23,4,9));
 Check(Name==TEXT("S47Play-2026-11-15_2304.log"),TEXT("the file's name"));
 Check(FPaths::Combine(FPaths::ProjectLogDir(),Name).EndsWith(TEXT("Logs/S47Play-2026-11-15_2304.log")),TEXT("the file is in Saved/Logs"));
 FGate G;
 Check(G.Pass(TEXT("KEY"),TEXT("a"),0)&&!G.Pass(TEXT("KEY"),TEXT("a"),.5)&&G.Pass(TEXT("KEY"),TEXT("b"),.5)&&G.Pass(TEXT("USE"),TEXT("a"),.6)&&G.Pass(TEXT("KEY"),TEXT("a"),1.2),TEXT("the same line within 1 s once"));
 Check(G.Pass(TEXT("TOAST"),TEXT("t"),0)&&!G.Pass(TEXT("TOAST"),TEXT("t"),5)&&G.Pass(TEXT("TOAST"),TEXT("u"),5)&&G.Pass(TEXT("TOAST"),TEXT("t"),10.5)&&G.Pass(TEXT("THOUGHT"),TEXT("t"),10.6)&&!G.Pass(TEXT("THOUGHT"),TEXT("t"),19),TEXT("a toast or a thought once per text in 10 s"));
 Check(HitchText(83.4,TEXT("SS47ScreenView"),1,3,{TEXT("LogS47Saves: S47: saved 2:auto:0")})==TEXT("83 ms | panel SS47ScreenView | gc 1 | play lines 3 | log: LogS47Saves: S47: saved 2:auto:0")
  &&HitchText(51,FString(),0,0,{})==TEXT("51 ms | panel none | gc 0 | play lines 0 | log: -")&&HitchSeconds==.05,TEXT("a frame over 50 ms is a HITCH line with what it had in it"));
 Check(Allowed(true,true,false,false,false),TEXT("a Freeform night logs"));
 Check(!Allowed(false,false,false,false,false)&&!Allowed(true,true,true,false,false)&&!Allowed(false,true,false,false,false),TEXT("Story (and a Story night on Freeform) logs nothing"));
 Check(!Allowed(true,true,false,false,true)&&!Allowed(true,true,false,true,false)&&!Allowed(true,false,false,false,false),TEXT("-S47NoPlayLog, the title and a stopped session log nothing"));
 {
  // a Story game's main: Note and Mark leave the log as it was
  US47Main* Story=NewObject<US47Main>(GetTransientPackage());
  Story->SessionMode=ES47SessionMode::Story;
  const int32 Was=S47PlayLogLocal::St().Written,Marks=S47PlayLogLocal::St().Marks;
  Note(Story,TEXT("KEY"),TEXT("self-test"));Key(Story,TEXT("light"),EKeys::F);
  Check(!Mark(Story)&&S47PlayLogLocal::St().Written==Was&&S47PlayLogLocal::St().Marks==Marks,TEXT("Story writes no line and takes no mark"));
 }
 const S47Keys::FAction* MarkKey=S47Keys::Find(TEXT("mark"));const S47Keys::FAction* DirectorKey=S47Keys::Find(TEXT("director"));
 Check(MarkKey&&MarkKey->Default[0]==EKeys::F8&&!MarkKey->Default[1].IsValid()&&!S47Gamepad::Key(TEXT("mark")).IsValid()&&DirectorKey&&DirectorKey->Default[0]!=EKeys::F8,TEXT("F8 is the mark by default, on no button of the pad"));
 return bOk;
}
