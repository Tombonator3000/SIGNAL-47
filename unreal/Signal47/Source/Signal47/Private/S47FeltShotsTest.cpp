#include "S47FreeformTest.h"
#include "S47Album.h"
#include "S47Crosstalk.h"
#include "S47EventPlaces.h"
#include "S47FarmSite.h"
#include "S47FieldCamera.h"
#include "S47FieldOutcome.h"
#include "S47FieldQuestions.h"
#include "S47FieldSources.h"
#include "S47Flashlight.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47FreeformWorld.h"
#include "S47Happenings.h"
#include "S47HiveAuthor.h"
#include "S47HUD.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47Omen.h"
#include "S47OpenLand.h"
#include "S47PhotoLoop.h"
#include "S47Places.h"
#include "S47Seen.h"
#include "S47PlasterCast.h"
#include "S47Startup.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "SS47Widgets.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"

// FELT-SHOTS-20261204 (N-13, ~/scratch-bm/night-20261204/RANKING.md), -S47FeltShots=<dir>: FELT-0212's parts (felt-20261202/six-map.md
// A, B, D, E and the arrival) shot unattended in the game, since nobody had seen them in an installed build. Developer path only: nothing
// here runs without the flag, and every state is set by the game's own functions (the job card's own action, the places' own bearings,
// the session's own cast, the camera raised as C raises it), never by drawing UI. Seven pictures, in the order the run takes them:
//   felt1_arrival       week 2, the first night (9 to 13) the OPS / DAILY WORK job card is offered: taken by its own row action
//                       (S47Crosstalk::FakeJobTaken: tonight's lure caught, its bearing circled), the player set on foot where the carrier
//                       pointed, inside FollowM: the session's CROSSTALK step feels the arrival itself ("S47: crosstalk felt: ... the player
//                       reached ..." in the log, ArrivalFelt; quiet by s47.signal.ArrivalQuiet: the carrier keyed in the ears, no words).
//   felt2_cast          the clock on past TraceAfterS: the act not come, the step leaves the trace's marks there (FS47FarmSite::Arm; if the
//                       act came and left none, the trace's own Arm is called as the step does it, logged as such); plaster poured in the
//                       nearest print by FS47FreeformSession::PourCast, the clock on past its cure: set white in the print, "set" said.
//   felt3_viewfinder    the field camera raised (US47FieldCamera::Raise, as C does) on a figure 20 m off (FS47Happenings::
//                       FirstHourFigure, the game's own strange thing on film), held still: rangefinder closing, STEADY, light meter.
//   felt4_needlefix     an unfound place of the land pointed at from SARO (FS47Places::PointAt, the slip), the player standing still at it
//                       with the magnetometer: the dial's needle locks and the fix is paid and pencilled (S47NeedleInstrument's Fix).
//   felt5_pencil_map    the notebook's map with the needle's pencil cross.
//   felt6_crossing_map  CROSSTALK crossing from two nights: a wedge from SARO toward that place the first night (FS47Places::
//                       CrosstalkWedge), the truck's line the next (the direction finder's own sequence of FS47Outfit: CrosstalkLine with
//                       bTruck, its toast, S47Crosstalk::CrossFelt), the map open on the crossing "crossed, day N / day M".
//   felt7_outcome       the first night closed: the cast's source classified (S47FieldOutcome), the player home (SARO, or Caliche for a
//                       witness) after being away: its one consequence lands (toast, phone or paper).
// Each picture has "S47: felt shots: <file> ... state: ..., confirmed 0|1"; the run ends "S47: felt shots N/7" (N: pictures whose state the
// game confirmed) and quits. Changed switches are given back. The profile must be a /tmp UserDir.
//   -S47Freeform -S47Relaunched -S47FeltShots=/tmp/s47-felt/shots -UserDir=/tmp/s47-felt -unattended -NoCrashDialog -windowed -ResX=2560 -ResY=1440 -log
namespace S47FeltShotsLocal
{
 const TCHAR* const FsCvars[]={TEXT("s47.photo.LiveFocus"),TEXT("s47.photo.HoldSteady"),TEXT("s47.field.Needle"),TEXT("s47.field.NeedleFix"),TEXT("s47.field.Questions"),
  TEXT("s47.field.CastFeel"),TEXT("s47.field.Outcomes"),TEXT("s47.signal.CrosstalkCross"),TEXT("s47.signal.ArrivalFelt"),TEXT("s47.hive.FakeJob")};
 constexpr int32 FsCvarCount=int32(UE_ARRAY_COUNT(FsCvars));
 constexpr int32 FsFirstNight=9,FsTries=5,FsWant=7;
 struct FFsRun
 {
  FString Dir;
  int32 Taken=0,Confirmed=0;TArray<FString> Files;
  int32 Was[FsCvarCount]={};bool bHad[FsCvarCount]={};
  int32 Night=FsFirstNight,Tries=0,NightA=0,DayA=0;
  // L: where the caught carrier pointed (its circle's place); P: the unfound place the needle, the wedge and the crossing are about
  FString L,P,PTitle;double LX=0,LZ=0,PX=0,PZ=0;bool bLure=false,bL=false,bP=false,bSlip=false,bWedge=false;
  int32 CastN=0;FString CastSrc;bool bCastSet=false,bTraceMarks=false,bTraceFallback=false,bToMarks=false;
  bool bSubject=false;S47PhotoLoop::FGradeIn Live;
  int32 MarksBefore=0;bool bFix=false;
  double FromX=0,FromZ=0;bool bFrom=false,bCrossed=false;int32 WedgeDay=0;FS47Places::EXLine Line=FS47Places::EXLine::None;
  FString Home;int32 CqStateWas=-1;bool bLanded=false;
 };
 FFsRun FsRun;
 void FsAim(AS47Walker* P,const FVector& At)
 {
  const FVector D=At-FVector(P->Pos.X,P->FloorY+P->Eye,P->Pos.Z);
  P->Yaw=FMath::Atan2(-D.X,-D.Z);P->Pitch=FMath::Clamp(FMath::Atan2(D.Y,FVector2D(D.X,D.Z).Size()),-1.3,1.3);
 }
 // On foot at road-local (X, Z), looking toward road-local (LX, LZ): the area of the leg that has this ground (the road's land is walked
 // as "diner", as the grade test and the land place shots do). False while the area is still being entered.
 bool FsStandAt(US47Main* M,double X,double Z,double LX,double LZ)
 {
  if(!M||!M->Player||!M->Web||!M->World)return false;
  US47World& W=*M->World;
  const FString Leg=S47OpenLand::LegFor(TEXT("road"),X,Z);
  const FString Want=Leg==TEXT("road")?FString(TEXT("diner")):Leg;
  if(W.bDriving)W.StopDriving();
  if(W.Area!=Want){if(Want==TEXT("diner"))W.PlaceTruck(Want);W.Enter(Want);return false;}
  if(!M->Web->IsLoaded())return false;
  const FVector Spot=S47OpenLand::FromRoad(Leg,X,Z);
  AS47Walker& P=*M->Player;
  P.bHeadMotion=false;P.Place(Spot.X,Spot.Z,0);P.SettleOnFloor();
  P.Yaw=S47OpenLand::Turned(TEXT("road"),Leg,FMath::Atan2(-(LX-X),-(LZ-Z)));P.Pitch=-.04;
  return true;
 }
 double FsFloor(AS47Walker* P,double X,double Z)
 {
  if(P->Floor){const double Y=P->Floor(X,Z);if(FMath::IsFinite(Y))return Y;}
  return P->FloorY;
 }
}

void FS47FreeformTest::StepFeltShots(double Dt)
{
 using namespace S47FeltShotsLocal;
 Age+=FMath::Min(Dt,.2);
 const auto GiveBack=[&]()
 {
  if(M&&M->Freeform&&M->Freeform->Happenings)M->Freeform->Happenings->FirstHourFigure(false);
  for(int32 I=0;I<FsCvarCount;++I)if(FsRun.bHad[I])if(IConsoleVariable* Cv=IConsoleManager::Get().FindConsoleVariable(FsCvars[I]))Cv->Set(FsRun.Was[I],ECVF_SetByCode);
 };
 const auto End=[&](bool bGood,const FString& Why)
 {
  GiveBack();
  UE_LOG(LogTemp,Display,TEXT("S47: felt shots %d/%d (%d pictures taken)"),FsRun.Confirmed,FsWant,FsRun.Taken);
  Finish(bGood,Why);FPlatformMisc::RequestExit(false);
 };
 if(Age>600){End(false,FString::Printf(TEXT("felt shots exceeded the time bound at stage %d (%d pictures)"),Stage,FsRun.Taken));return;}
 if(!M||!M->Flow||M->Flow->bStarting||S47Startup::Blocking()||!M->Freeform||!M->Freeform->Active()||!M->Web||!M->Web->IsLoaded()||!M->Player||!M->UI||!M->World||!M->Hud||!M->Freeform->Places)return;
 auto& F=*M->Freeform;
 FS47Places& Pl=*F.Places;
 AS47Walker* P=M->Player;
 if(Hold>0){Hold-=Dt;return;}
 const auto Lamp=[&](bool bOn){if(M->Night&&M->Night->Flashlight){M->Night->Flashlight->bHave=true;M->Night->Flashlight->Refill();M->Night->Flashlight->bOn=bOn;}};
 const auto Shoot=[&](const TCHAR* Name,bool bOk,const FString& State)
 {
  Shot(Name);++FsRun.Taken;FsRun.Confirmed+=bOk?1:0;FsRun.Files.Add(FString(Name)+TEXT(".png"));
  UE_LOG(LogTemp,Display,TEXT("S47: felt shots: %s.png -> %s/%s.png, night %d %s, area %s, state: %s, confirmed %d"),Name,*FsRun.Dir,Name,
   FS47FreeformSession::NightOf(F.Clock()),*S47Crosstalk::ClockWords(F.Clock()),*M->Web->Area(),*State,bOk?1:0);
 };
 const auto Quiet=[&](){M->UI->Close(true);if(M->Hud->HasModal())M->Hud->CloseModal();if(F.Director)F.Director->Stop();};
 const auto Road=[&](FVector2D& Out){Out=FVector2D::ZeroVector;return F.EventPlaces&&F.EventPlaces->PlayerRoad(Out);};

 // ---- 0: the run's folder, the switches, the kit; SARO ----
 if(Stage==0)
 {
  if(Age<4)return;
  FString Dir;FParse::Value(FCommandLine::Get(),TEXT("S47FeltShots="),Dir);
  if(Dir.IsEmpty()){End(false,TEXT("-S47FeltShots=<dir> names a folder for the pictures"));return;}
  if(!Check(M->Flow->bDevRun&&M->Flow->CaseId==0&&M->IsFreeform(),TEXT("temporary developer case 0 required"))){End(false,TEXT("not a developer case 0 run"));return;}
  Root=FPaths::ConvertRelativePathToFull(Dir);IFileManager::Get().MakeDirectory(*Root,true);FsRun=FFsRun();FsRun.Dir=Root;
  Quiet();
  if(M->World->bDriving)M->World->StopDriving();
  if(M->World->Area!=TEXT("saro"))M->World->Enter(TEXT("saro"));
  for(int32 I=0;I<FsCvarCount;++I)if(IConsoleVariable* Cv=IConsoleManager::Get().FindConsoleVariable(FsCvars[I])){FsRun.bHad[I]=true;FsRun.Was[I]=Cv->GetInt();Cv->Set(1,ECVF_SetByCode);}
  F.TestLiveRules(); // (the real rules, as the plaster cast and grade tests ask: the sources, the casts and the outcomes only run under them)
  F.TestGiveKit(TEXT("magnetometer"));
  if(M->FieldCamera)M->FieldCamera->bHave=true;
  if(F.Field&&F.PlasterInStock()<2)F.Field->AddItem(S47Cast::PlasterId,2);
  F.Casts.bSky=false; // (the day's weather is not this test's: a shower would spoil the plaster at random, as -S47PlasterCastTest)
  Lamp(false);
  UE_LOG(LogTemp,Display,TEXT("S47 felt shot dir: %s (plaster %d, magnetometer %d)"),*Root,F.PlasterInStock(),F.HasKit(TEXT("magnetometer"))?1:0);
  Go(10,.5);return;
 }
 // ---- 10, 11: week 2, a night the job card is offered; taken by its own row action ----
 if(Stage==10)
 {
  Quiet();
  const double Want=double(FsRun.Night-1)*86400.+21.*3600.;
  if(Want>F.Clock())F.TestAdvance(Want-F.Clock());
  if(M->World->Area!=TEXT("saro")){if(M->World->bDriving)M->World->StopDriving();M->World->Enter(TEXT("saro"));}
  Go(11,2.);return; // (the hive plans the night as it comes)
 }
 if(Stage==11)
 {
  FString Id,Src,State;
  const bool bRow=S47HiveAuthor::FakeJobRow(F,Id,Src,State);
  UE_LOG(LogTemp,Display,TEXT("S47: felt shots: night %d, the job card %s (%s %s %s)"),FS47FreeformSession::NightOf(F.Clock()),bRow?TEXT("offered"):TEXT("not offered"),*Id,*Src,*State);
  if(bRow)
  {
   S47Crosstalk::FakeJobTaken(F,M); // (OPS / DAILY WORK's row action, as the click runs it)
   for(int32 I=Pl.Bearings().Num()-1;I>=0&&!FsRun.bL;--I)
   {
    const FS47Places::FBearing& B=Pl.Bearings()[I];
    if(B.Why==FS47Places::NoteCrosstalk&&B.Day==F.Day()&&B.bTo){FsRun.L=B.Target;FsRun.LX=B.ToX;FsRun.LZ=B.ToZ;FsRun.bL=FsRun.bLure=true;}
   }
  }
  if(!FsRun.bLure&&++FsRun.Tries<FsTries){++FsRun.Night;Go(10,.2);return;}
  FsRun.NightA=FS47FreeformSession::NightOf(F.Clock());FsRun.DayA=F.Day();
  if(!FsRun.bL)
  {
   // no lure caught on any of the nights: the arrival is shot at an unfound place, unconfirmed
   for(int32 S=0;S<40&&!FsRun.bL;++S){const FString Id2=Pl.NextUnknown(F.Day()*53+S);double X=0,Z=0;if(!Id2.IsEmpty()&&Pl.Spot(Id2,X,Z)&&S47OpenLand::InRim(X,Z)){FsRun.L=Id2;FsRun.LX=X;FsRun.LZ=Z;FsRun.bL=true;}}
   if(!FsRun.bL){End(false,TEXT("no place to go to"));return;}
  }
  UE_LOG(LogTemp,Display,TEXT("S47: felt shots: night %d day %d, the carrier pointed at %s (%.0f %.0f), caught by the job card %d"),FsRun.NightA,FsRun.DayA,*FsRun.L,FsRun.LX,FsRun.LZ,FsRun.bLure?1:0);
  Go(20,.3);return;
 }
 // ---- 20: the needle's place P (unfound), its slip from SARO tonight, and CROSSTALK's wedge toward it ----
 if(Stage==20)
 {
  for(int32 S=0;S<60&&!FsRun.bP;++S)
  {
   const FString Id=Pl.NextUnknown(F.Day()*31+S);double X=0,Z=0;
   if(Id.IsEmpty()||Id==FsRun.L||!Pl.Spot(Id,X,Z)||!S47OpenLand::InRim(X,Z)||FVector2D::Distance(FVector2D(X,Z),FVector2D(FsRun.LX,FsRun.LZ))<400.)continue;
   FsRun.P=Id;FsRun.PX=X;FsRun.PZ=Z;FsRun.bP=true;
  }
  if(!FsRun.bP){End(false,TEXT("no unfound place for the needle"));return;}
  const FS47Places::FDef* D=FS47Places::Def(FsRun.P);FsRun.PTitle=D?FString(D->Title):FsRun.P;
  FsRun.bWedge=Pl.CrosstalkWedge(FsRun.P,FsRun.PX,FsRun.PZ,12.,F.Clock(),F.Day());FsRun.WedgeDay=F.Day();
  FsRun.bSlip=Pl.PointAt(FsRun.P,FsRun.PX,FsRun.PZ);
  UE_LOG(LogTemp,Display,TEXT("S47: felt shots: the needle's place %s (%s, %.0f %.0f): slip from SARO %d, crosstalk wedge day %d %d"),*FsRun.P,*FsRun.PTitle,FsRun.PX,FsRun.PZ,FsRun.bSlip?1:0,FsRun.WedgeDay,FsRun.bWedge?1:0);
  Go(30,.3);return;
 }
 // ---- 30, 31: on foot where the carrier pointed (inside FollowM, 25 m short of it, facing it) ----
 if(Stage==30)
 {
  const FVector2D Saro=[&]{const FS47Places::FBearing* W=Pl.LiveWedge(FsRun.P,F.Clock());return W?FVector2D(W->FromX,W->FromZ):FVector2D(0,0);}();
  FVector2D Back=Saro-FVector2D(FsRun.LX,FsRun.LZ);Back=Back.Size()>1?Back/Back.Size():FVector2D(1,0);
  if(!FsStandAt(M,FsRun.LX+Back.X*25.,FsRun.LZ+Back.Y*25.,FsRun.LX,FsRun.LZ)){if(Age-At>40){End(false,TEXT("could not stand where the carrier pointed"));}return;}
  Lamp(true);
  Go(31,3.);return; // (the CROSSTALK step feels the arrival on its own tick)
 }
 if(Stage==31)
 {
  FVector2D Me;const bool bMe=Road(Me);
  const double Off=bMe?FVector2D::Distance(Me,FVector2D(FsRun.LX,FsRun.LZ)):-1;
  const bool bIn=bMe&&Off<=S47Crosstalk::FollowM;
  Shoot(TEXT("felt1_arrival"),FsRun.bLure&&bIn,FString::Printf(TEXT("the job card's lure caught %d, its circle toward %s, the player %.0f m from where it pointed (FollowM %.0f), arrival felt %d (see 'S47: crosstalk felt' above), lamp on"),
   FsRun.bLure?1:0,*FsRun.L,Off,S47Crosstalk::FollowM,S47Crosstalk::ArrivalFeltOn()?1:0));
  Go(32,.5);return;
 }
 // ---- 32 to 37: its act not come, the trace's marks; plaster in the nearest print, set ----
 if(Stage==32){F.TestAdvance(S47Crosstalk::TraceAfterS+60.);Go(33,2.5);return;}
 if(Stage==33||Stage==34)
 {
  TArray<S47Cast::FGround> Here;S47PlasterCast::GroundHere(M,Here);
  FsRun.bTraceMarks|=F.FarmSite&&F.FarmSite->Armed()&&!F.FarmSite->Raked();
  if(Here.IsEmpty())
  {
   if(Stage==33&&F.FarmSite&&!(F.FarmSite->Armed()&&!F.FarmSite->Raked()))
   {
    // (the act came, or the step left none: the trace's own call, as FS47FreeformSession::StepCrosstalk makes it for "where the carrier pointed")
    const FS47Cam Cam=FS47Cam::Of(P);const FVector Ahead=FVector(Cam.Forward.X,0,Cam.Forward.Z).GetSafeNormal();
    F.FarmSite->Arm(F.Clock(),TEXT("crosstalk"),TEXT("where the carrier pointed"),M->World->Area,FVector(P->Pos.X,P->FloorY,P->Pos.Z)+Ahead*9.);
    FsRun.bTraceFallback=true;
    UE_LOG(LogTemp,Display,TEXT("S47: felt shots: no trace's marks came by themselves; the trace's own FS47FarmSite::Arm called ahead of the player"));
    Go(34,1.5);return;
   }
   if(!FsRun.bToMarks&&F.FarmSite&&F.FarmSite->Armed()){FsRun.bToMarks=true;const FVector C=F.FarmSite->Centre();P->Place(C.X+2.,C.Z+2.,P->Yaw);P->SettleOnFloor();Go(34,1.);return;} // (beside the marks' middle)
   UE_LOG(LogTemp,Display,TEXT("S47: felt shots: no print or mark to cast here (trace marks %d)"),FsRun.bTraceMarks?1:0);
   Shoot(TEXT("felt2_cast"),false,TEXT("no ground to cast in"));
   Go(40,.5);return;
  }
  const S47Cast::FGround G=Here[0];
  // 1.7 m off the print, toward where the player stood, looking down at it
  FVector Off=FVector(P->Pos.X-G.At.X,0,P->Pos.Z-G.At.Z);Off=Off.Size()>.2?Off.GetSafeNormal():FVector(1,0,0);
  P->Place(G.At.X+Off.X*1.7,G.At.Z+Off.Z*1.7,P->Yaw);P->SettleOnFloor();FsAim(P,G.At);
  FVector2D Rd;Road(Rd);
  FString Words;
  FsRun.CastN=F.PourCast(G,M->Web->Area(),Rd.X,Rd.Y,Words);
  UE_LOG(LogTemp,Display,TEXT("S47: felt shots: plaster poured in %s (%s, %s) -> cast %d: %s"),*G.Ref,*G.Kind,S47Cast::ShapeId(G.Shape),FsRun.CastN,*Words);
  if(FsRun.CastN<=0){Shoot(TEXT("felt2_cast"),false,FString(TEXT("the pour refused: "))+Words);Go(40,.5);return;}
  Go(35,.6);return;
 }
 if(Stage==35){F.TestAdvance(S47Cast::CureSeconds+30.);Go(36,1.6);return;} // (set: white in the print, and said, by the casts' own step)
 if(Stage==36)
 {
  const FS47PlasterCasts::FCast* C=F.Casts.Find(FsRun.CastN);
  FsRun.bCastSet=C&&F.Casts.Cured(*C,F.Clock());
  if(C)FsRun.CastSrc=C->SourceId;
  Shoot(TEXT("felt2_cast"),FsRun.bCastSet,FString::Printf(TEXT("cast %d (%s) set in the print, source %s, trace marks %d (the test's Arm %d), CastFeel %d"),
   FsRun.CastN,C?S47Cast::ShapeId(C->Shape):TEXT("-"),*FsRun.CastSrc,FsRun.bTraceMarks?1:0,FsRun.bTraceFallback?1:0,S47FieldQuestions::CastFeel()?1:0));
  Go(37,.5);return;
 }
 if(Stage==37)
 {
  FString Words;const bool bLift=F.LiftCast(FsRun.CastN,Words);
  UE_LOG(LogTemp,Display,TEXT("S47: felt shots: cast %d lifted into the field case %d: %s"),FsRun.CastN,bLift?1:0,*Words);
  Go(40,.3);return;
 }
 // ---- 40 to 42: the viewfinder on a figure 20 m off, held still ----
 if(Stage==40)
 {
  Quiet();
  P->Pitch=0;
  const FVector Fwd(-FMath::Sin(P->Yaw),0,-FMath::Cos(P->Yaw));
  FVector Foot=FVector(P->Pos.X,0,P->Pos.Z)+Fwd*20.;Foot.Y=FsFloor(P,Foot.X,Foot.Z);
  const bool bFig=F.Happenings&&F.Happenings->FirstHourFigure(true,Foot,P->Yaw+PI);
  FsAim(P,Foot+FVector(0,.8,0));
  if(M->Night&&M->Night->Album&&M->Night->Album->Left()<=2)M->Night->Album->AddFilm();
  if(M->FieldCamera){M->FieldCamera->bHave=true;M->FieldCamera->Raise(true);M->FieldCamera->Sync();}
  Lamp(true);
  UE_LOG(LogTemp,Display,TEXT("S47: felt shots: a figure at %.1f %.1f %.1f shown %d, the camera raised %d"),Foot.X,Foot.Y,Foot.Z,bFig?1:0,M->FieldCamera&&M->FieldCamera->bRaised?1:0);
  Go(41,3.4);return; // (the finder reads the subject four times a second; STEADY after SteadyHoldS held still)
 }
 if(Stage==41)
 {
  FsRun.bSubject=F.Director&&F.Director->LiveSubject(FsRun.Live);
  const int32 Band=FsRun.bSubject?S47PhotoLoop::BandOf(FsRun.Live):0;
  const bool bUp=M->FieldCamera&&M->FieldCamera->bRaised;
  // what the finder draws now (SS47Hud's viewfinder, as the photo lab handed it this frame): on, live, its subject, STEADY, the meter
  const SS47Hud* Hw=M->Hud->HudWidget();
  const bool bDrawn=Hw&&Hw->ViewfinderNow().bOn;
  const FS47LiveFinder Lf=Hw?Hw->ViewfinderNow().Live:FS47LiveFinder();
  const bool bMeter=Lf.bOn&&Lf.Price>.01f;
  Shoot(TEXT("felt3_viewfinder"),bUp&&bDrawn&&Lf.bOn&&Lf.bSubject&&Lf.bSteady&&bMeter,FString::Printf(TEXT("camera raised %d, finder drawn %d, live %d, subject %d (director %d at %.1f m, band %d, size %.3f), drawn band %d split %.2f, STEADY %d (needle %.2f), light meter %.2f, frames left %d"),
   bUp?1:0,bDrawn?1:0,Lf.bOn?1:0,Lf.bSubject?1:0,FsRun.bSubject?1:0,FsRun.Live.DistM,Band,FsRun.Live.Size,Lf.Band,Lf.Split,Lf.bSteady?1:0,Lf.Steady,Lf.Price,M->Night&&M->Night->Album?M->Night->Album->Left():-1));
  Go(42,.5);return;
 }
 if(Stage==42)
 {
  if(M->FieldCamera)M->FieldCamera->Raise(false);
  M->UI->Viewfinder(false);
  if(F.Happenings)F.Happenings->FirstHourFigure(false);
  Go(50,.3);return;
 }
 // ---- 50 to 55: the magnetometer at the unfound place the slip points at: still, the needle locks; then the map ----
 if(Stage==50)
 {
  if(!FsStandAt(M,FsRun.PX+1.5,FsRun.PZ+.5,FsRun.PX+40.,FsRun.PZ)){if(Age-At>40){End(false,TEXT("could not stand at the needle's place"));}return;}
  FsRun.MarksBefore=Pl.MapMarks().Num();
  Lamp(true);
  UE_LOG(LogTemp,Display,TEXT("S47: felt shots: standing still at %s with the magnetometer (slip %d, found %d)"),*FsRun.P,FsRun.bSlip?1:0,Pl.Found(FsRun.P)?1:0);
  Go(51,.5);return;
 }
 if(Stage==51)
 {
  const FString Ref=S47NeedleInstrument::OwnRef(FsRun.P,F.Day());
  FsRun.bFix=F.FieldPay.Has(Ref,TEXT("needle"))||F.HasFinding((TEXT("needle-fix.")+Ref).Left(80));
  if(!FsRun.bFix&&Age-At<25)return; // (the fix needs about three seconds of real standing; a hitch starts it again)
  Go(52,.8);return; // (the lock and its toast on screen)
 }
 if(Stage==52)
 {
  Shoot(TEXT("felt4_needlefix"),FsRun.bFix,FString::Printf(TEXT("magnetometer at %s, slip %d, fixed %d (ref %s), NeedleFix %d"),*FsRun.P,FsRun.bSlip?1:0,FsRun.bFix?1:0,*S47NeedleInstrument::OwnRef(FsRun.P,F.Day()),S47FieldQuestions::NeedleFixOn()?1:0));
  Go(53,.6);return;
 }
 if(Stage==53){M->UI->NotebookAt(TEXT("map"));M->Flow->OpenNotebook();Go(54,1.2);return;}
 if(Stage==54)
 {
  const int32 Marks=Pl.MapMarks().Num();
  Shoot(TEXT("felt5_pencil_map"),FsRun.bFix&&Marks>FsRun.MarksBefore,FString::Printf(TEXT("the map, pencil marks %d -> %d"),FsRun.MarksBefore,Marks));
  Go(55,.5);return;
 }
 if(Stage==55)
 {
  M->UI->Close(true);
  // the next night, 20:30: the first night closes (its sources are classified while the player is out here, away)
  const double Want=double(FsRun.NightA)*86400.+20.5*3600.;
  if(Want>F.Clock())F.TestAdvance(Want-F.Clock());
  Go(60,1.5);return;
 }
 // ---- 60 to 62: the truck's line the second night, across SARO's wedge from the first ----
 if(Stage==60)
 {
  if(!FsRun.bFrom)
  {
   const FS47Places::FBearing* W=Pl.LiveWedge(FsRun.P,F.Clock());
   const FVector2D Saro=W?FVector2D(W->FromX,W->FromZ):FVector2D(0,0);
   FVector2D Line=FVector2D(FsRun.PX,FsRun.PZ)-Saro;Line=Line.Size()>1?Line/Line.Size():FVector2D(0,-1);
   const FVector2D Across(-Line.Y,Line.X);
   for(int32 I=0;I<6&&!FsRun.bFrom;++I)
   {
    const double Far=1400.-200.*(I/2);const double Side=(I%2)?-1.:1.;
    const FVector2D C=FVector2D(FsRun.PX,FsRun.PZ)+Across*Side*Far-Line*250.;
    if(S47OpenLand::InRim(C.X,C.Y)){FsRun.FromX=C.X;FsRun.FromZ=C.Y;FsRun.bFrom=true;}
   }
   if(!FsRun.bFrom){FsRun.FromX=FsRun.PX+300.;FsRun.FromZ=FsRun.PZ;FsRun.bFrom=true;}
  }
  if(!FsStandAt(M,FsRun.FromX,FsRun.FromZ,FsRun.PX,FsRun.PZ)){if(Age-At>40){End(false,TEXT("could not stand where the truck's line is taken"));}return;}
  // FS47Outfit's direction finder, as it runs for a caught carrier with a live wedge (its TruckCarrier needs tonight's catch): the line,
  // its toast, and the crossing felt
  const double Az=FS47Places::AzimuthOf(FsRun.FromX,FsRun.FromZ,FsRun.PX,FsRun.PZ);
  FVector2D Cross;int32 WDay=0;
  FsRun.Line=Pl.CrosstalkLine(FsRun.P,FsRun.FromX,FsRun.FromZ,Az,F.Clock(),F.Day(),true,&Cross,&WDay);
  FsRun.bCrossed=FsRun.Line==FS47Places::EXLine::Crossed;
  const double Metres=FVector2D::Distance(FVector2D(FsRun.FromX,FsRun.FromZ),FVector2D(FsRun.PX,FsRun.PZ));
  M->UI->Toast(S47Crosstalk::TruckToast(Metres,FS47Omen::Way(FMath::DegreesToRadians(Az)),FsRun.bCrossed),7);
  if(FsRun.bCrossed)
  {
   const FString Target=FsRun.P;
   const FS47Places::FBearing* C=Pl.Bearings().FindByPredicate([&Target](const FS47Places::FBearing& X){return X.Why==FS47Places::NoteXCross&&X.Target==Target;});
   S47Crosstalk::CrossFelt(M,C?FS47Places::SlipWhere(*C):FString(TEXT("where the lines meet")),WDay,F.Day(),true);
  }
  UE_LOG(LogTemp,Display,TEXT("S47: felt shots: the truck's line from %.0f %.0f at %03.0f toward %s: %s (wedge day %d, day %d, crossing at %.0f %.0f)"),FsRun.FromX,FsRun.FromZ,Az,*FsRun.P,
   FsRun.bCrossed?TEXT("crossed"):FsRun.Line==FS47Places::EXLine::Line?TEXT("a line, not crossed"):TEXT("no line"),WDay,F.Day(),Cross.X,Cross.Y);
  Go(61,1.5);return;
 }
 if(Stage==61){M->UI->NotebookAt(TEXT("map"));M->Flow->OpenNotebook();Go(62,1.2);return;}
 if(Stage==62)
 {
  const TSharedPtr<SWidget> Open=M->Hud->ModalWidget();
  const bool bMap=Open.IsValid()&&Open->GetType()==FName(TEXT("SS47Notebook"))&&M->UI->NbTab==TEXT("map");
  Shoot(TEXT("felt6_crossing_map"),FsRun.bCrossed&&bMap,FString::Printf(TEXT("notebook map open %d, SARO's wedge toward %s day %d (%d), the truck's line day %d: %s, label \"%s\""),bMap?1:0,*FsRun.P,FsRun.WedgeDay,FsRun.bWedge?1:0,F.Day(),
   FsRun.bCrossed?TEXT("crossed"):TEXT("not crossed"),*FS47Places::CrossLabel(FsRun.WedgeDay,F.Day())));
  Go(63,.5);return;
 }
 // ---- 63 to 66: home after being away: the first night's one consequence lands ----
 if(Stage==63)
 {
  M->UI->Close(true);
  const FS47FieldSources::FSource* S=FsRun.CastSrc.IsEmpty()?nullptr:F.FieldSources.Find(FsRun.CastSrc);
  FsRun.CqStateWas=S?S->CqState:-1;
  FsRun.Home=S&&S->Cq==TEXT("witness")?TEXT("diner"):TEXT("saro");
  UE_LOG(LogTemp,Display,TEXT("S47: felt shots: away in %s; the cast's source %s: out %s, carries %s, state %d; all: %s"),*M->Web->Area(),*FsRun.CastSrc,S?*S->Out:TEXT("-"),S?*S->Cq:TEXT("-"),FsRun.CqStateWas,*S47FieldOutcome::StateText(M));
  Go(64,1.5);return;
 }
 if(Stage==64)
 {
  if(M->World->bDriving)M->World->StopDriving();
  if(FsRun.Home==TEXT("diner"))M->World->PlaceTruck(FsRun.Home);
  M->World->Enter(FsRun.Home);
  Go(65,1.);return;
 }
 if(Stage==65)
 {
  // this source's own consequence: from waiting (below 2) to landed (2) or with Earl (3)
  const FS47FieldSources::FSource* S=FsRun.CastSrc.IsEmpty()?nullptr:F.FieldSources.Find(FsRun.CastSrc);
  const int32 Now=S?S->CqState:-1;
  FsRun.bLanded=FsRun.CqStateWas>=0&&FsRun.CqStateWas<S47FieldOutcome::StateLanded&&(Now==S47FieldOutcome::StateLanded||Now==S47FieldOutcome::StateWithEarl);
  if(!FsRun.bLanded&&Age-At<15)return;
  Go(66,.6);return;
 }
 if(Stage==66)
 {
  const FS47FieldSources::FSource* S=FsRun.CastSrc.IsEmpty()?nullptr:F.FieldSources.Find(FsRun.CastSrc);
  Shoot(TEXT("felt7_outcome"),FsRun.bLanded,FString::Printf(TEXT("home in %s, at SARO %d; the cast's source %s %s carries %s, state %d -> %d; landed %d; all: %s"),*M->Web->Area(),F.AtSaroNow()?1:0,*FsRun.CastSrc,
   S?*S->Out:TEXT("-"),S?*S->Cq:TEXT("-"),FsRun.CqStateWas,S?S->CqState:-1,FsRun.bLanded?1:0,*S47FieldOutcome::StateText(M)));
  Go(70,2.5);return; // (the last picture written before the files are looked at)
 }
 if(Stage==70)
 {
  int32 OnDisk=0;
  for(const FString& File:FsRun.Files)
  {
   const int64 Size=IFileManager::Get().FileSize(*(Root/File));
   UE_LOG(LogTemp,Display,TEXT("S47: felt shots: %s on disk, %lld bytes"),*File,(long long)Size);
   OnDisk+=Size>1024?1:0;
  }
  const bool bAll=FsRun.Confirmed==FsWant&&OnDisk==FsWant;
  End(bAll,FString::Printf(TEXT("felt shots: %d of %d pictures confirmed, %d on disk"),FsRun.Confirmed,FsWant,OnDisk));
  return;
 }
}
