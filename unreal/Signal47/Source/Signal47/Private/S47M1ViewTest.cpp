#include "S47M1ViewTest.h"
#include "S47EventPlaces.h"
#include "S47FarmHouse.h"
#include "S47Flow.h"
#include "S47OpenLand.h"
#include "S47Freeform.h"
#include "S47RoadTerrain.h"
#include "S47FreeformDirector.h"
#include "S47Happenings.h"
#include "S47Main.h"
#include "S47Startup.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformTime.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "UnrealClient.h"

// D164 (S47M1ViewTest.h).
FS47M1ViewTest::FS47M1ViewTest(US47Main* Main):M(Main){bEnabled=FParse::Param(FCommandLine::Get(),TEXT("S47M1ViewTest"));}
void FS47M1ViewTest::Shot(const TCHAR* Name)
{
 FScreenshotRequest::RequestScreenshot(Root/(FString(Name)+TEXT(".png")),true,false);
 UE_LOG(LogTemp,Display,TEXT("S47: m1 view picture %s"),Name);
}
void FS47M1ViewTest::Finish(bool Good,const FString& Why)
{
 if(bDone)return;bDone=true;
 UE_LOG(LogTemp,Display,TEXT("S47: m1 view test %s: %s"),Good?TEXT("PASS"):TEXT("FAIL"),*Why);
 if(!Root.IsEmpty())FFileHelper::SaveStringToFile(FString::Printf(TEXT("{\"status\":\"%s\",\"reason\":\"%s\"}"),Good?TEXT("PASS"):TEXT("FAIL"),*Why),*(Root/TEXT("result.json")));
 FPlatformMisc::RequestExitWithStatus(false,Good?0:1);
}
void FS47M1ViewTest::Face(const FVector& T,double LyUp)
{
 AS47Walker& P=*M->Player;
 const double Dx=T.X-P.Pos.X,Dz=T.Z-P.Pos.Z,Dy=T.Y+LyUp-(P.FloorY+P.Eye);
 P.Yaw=FMath::Atan2(-Dx,-Dz);P.Pitch=FMath::Clamp(FMath::Atan2(Dy,FMath::Sqrt(Dx*Dx+Dz*Dz)),-1.2,1.2);
}
void FS47M1ViewTest::Step(double Dt)
{
 if(!bEnabled||bDone)return;
 const double Now=FPlatformTime::Seconds();
 if(Started==0)
 {
  Started=Now;FString User;FParse::Value(FCommandLine::Get(),TEXT("UserDir="),User);
  Root=FPaths::ProjectSavedDir()/TEXT("M1ViewTest");IFileManager::Get().MakeDirectory(*Root,true);
  if(!User.StartsWith(TEXT("/tmp/"))){Finish(false,TEXT("explicit temporary UserDir required"));return;}
 }
 if(Now-Started>900){Finish(false,FString::Printf(TEXT("timed out at stage %d"),Stage));return;}
 if(!M||!M->Flow||!M->Freeform||!M->Freeform->Active()||!M->Freeform->Happenings||!M->World||!M->Web||!M->Web->IsLoaded()||!M->Player||M->Flow->bStarting||S47Startup::Blocking())return;
 auto& F=*M->Freeform;auto& H=*F.Happenings;US47World& W=*M->World;AS47Walker& P=*M->Player;
 if(M->UI)M->UI->ClearToasts(); // nothing lies over the view (the toasts covered the crosshair in the first round)
 static IConsoleVariable* const Reach=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.m1.Reach"));
 const FVector House=S47FarmHouse::Point(6,4.4)+FVector(-24,0,300);
 if(Stage==0)
 {
  if(Now-Started<3)return;
  F.TestLiveRules();if(F.Director)F.Director->Stop();
  const double Target=23*86400.+55*60.;
  if(!(Target>F.Clock()&&F.TestAdvance(Target-F.Clock()))){Finish(false,TEXT("clock"));return;}
  Stage=1;At=Now;return;
 }
 // ---- SARO yard
 if(Stage==1)
 {
  if(W.bDriving)W.StopDriving();
  if(W.Area!=TEXT("saro")){W.Enter(TEXT("saro"));At=Now;return;}
  if(Now-At<3)return;
  P.bHeadMotion=false;P.Place(House.X+8,House.Z+10,0);
  Stage=2;At=Now;return;
 }
 if(Stage==2)
 {
  // Baseline for each far sign: looking at where its source will stand. The source is found by forcing and stopping.
  if(Now-At<2)return;
  FString Why;
  static int32 Kind=1;
  if(!H.DevFarSign(Kind,Src,Why)){Finish(false,TEXT("far sign ")+Why);return;}
  H.DevStopFar();
  Face(Src,1.4);
  UE_LOG(LogTemp,Display,TEXT("S47: m1 view: far sign %d source %.0f m from the player"),Kind,FVector2D::Distance(FVector2D(Src.X,Src.Z),FVector2D(P.Pos.X,P.Pos.Z)));
  Stage=3;At=Now;return;
 }
 if(Stage==3)
 {
  if(Now-At<1.5)return;
  Shot(TEXT("E0-cairn-baseline"));
  Stage=4;At=Now;return;
 }
 if(Stage==4)
 {
  if(Now-At<1.5)return;
  FString Why;if(!H.DevFarSign(1,Src,Why)){Finish(false,Why);return;}
  Face(Src,1.4);Stage=5;At=Now;return;
 }
 if(Stage==5)
 {
  if(Now-At<2.5)return;
  Face(Src,1.4);Shot(TEXT("E1-cairn-pale"));Stage=6;At=Now;return;
 }
 if(Stage==6)
 {
  if(Now-At<1.5)return;
  Stage=7;At=Now;return;
 }
 if(Stage==7)
 {
  // tank (F): baseline, then the shape (beat at 5.5 s into the run)
  H.DevStopFar();
  if(Now-At<8)return; // let the cairn's run wind down
  FString Why;if(!H.DevFarSign(2,Src,Why)){Finish(false,Why);return;}
  H.DevStopFar();Face(Src,1.4);Stage=8;At=Now;return;
 }
 if(Stage==8)
 {
  if(Now-At<1.5)return;
  Shot(TEXT("F0-tank-baseline"));
  FString Why;if(!H.DevFarSign(2,Src,Why)){Finish(false,Why);return;}
  Face(Src,1.4);Stage=9;At=Now;return;
 }
 if(Stage==9)
 {
  if(Now-At<7.)return; // shape beat 5.5 s, stands 4.5 s
  Face(Src,1.4);Shot(TEXT("F1-tank-shape"));Stage=10;At=Now;return;
 }
 // ---- the glow
 if(Stage==10)
 {
  if(Now-At<6)return;
  H.DevStopFar();
  FVector Town;const FS47EventPlace* T=F.EventPlaces?F.EventPlaces->Find(TEXT("gas")):nullptr;
  if(!T||!H.DevWorldOf(T->X,T->Z,Town)){Finish(false,TEXT("no town in this area"));return;}
  Src=Town;
  Face(Town,0);P.Pitch=.06; // the horizon a little under the middle, sky above
  if(Reach)Reach->Set(0,ECVF_SetByCode);
  Stage=11;At=Now;return;
 }
 if(Stage==11){if(Now-At<2)return;Shot(TEXT("G0-glow-baseline-reach0-a"));Stage=12;At=Now;return;}
 if(Stage==12){if(Now-At<4)return;Shot(TEXT("G1-glow-baseline-reach0-b"));Stage=13;At=Now;return;}
 if(Stage==13)
 {
  if(Now-At<2)return;
  if(Reach)Reach->Set(1,ECVF_SetByCode);
  FString Why;if(!H.DevGlowOut(Why)){Finish(false,TEXT("glow: ")+Why);return;}
  Stage=14;At=Now;return;
 }
 if(Stage==14){if(Now-At<8)return;P.Pitch=.06;UE_LOG(LogTemp,Display,TEXT("S47: m1 view: now %s"),*H.DevNowId());Shot(TEXT("G2-glow-lit-reach1"));Stage=15;At=Now;return;}
 if(Stage==15)
 {
  if(Now-At<4)return;
  P.Pitch=.06;UE_LOG(LogTemp,Display,TEXT("S47: m1 view: now %s"),*H.DevNowId());Shot(TEXT("G3-glow-lit-reach1-b"));
  Stage=16;At=Now;return;
 }
 // ---- room 6 from the road at about 600 m: on foot on the road's land as the school yard test stands (its leg's area, then its spot)
 const FS47EventPlace* Mo=F.EventPlaces?F.EventPlaces->Find(TEXT("motel")):nullptr;
 const auto StandRoad=[&](double X,double Z,double LX,double LZ,double LY)->bool
 {
  const FString Leg=S47OpenLand::LegFor(TEXT("road"),X,Z);
  const FString Want=Leg==TEXT("road")?FString(TEXT("diner")):Leg;
  if(W.bDriving)W.StopDriving();
  if(W.Area!=Want){if(Want==TEXT("diner"))W.PlaceTruck(Want);W.Enter(Want);return false;}
  if(!M->Web->IsLoaded())return false;
  const FVector Spot=S47OpenLand::FromRoad(Leg,X,Z),Target=S47OpenLand::FromRoad(Leg,LX,LZ);
  P.bHeadMotion=false;P.Place(Spot.X,Spot.Z,0);P.SettleOnFloor();
  double TY=P.FloorY;if(P.Floor){const double Fl=P.Floor(Target.X,Target.Z);if(FMath::IsFinite(Fl))TY=Fl;}
  const double DX=LX-X,DZ=LZ-Z,DY=TY+LY-(P.FloorY+P.Eye);
  P.Yaw=S47OpenLand::Turned(TEXT("road"),Leg,FMath::Atan2(-DX,-DZ));P.Pitch=FMath::Clamp(FMath::Atan2(DY,FVector2D(DX,DZ).Size()),-1.3,1.3);
  return true;
 };
 if(Stage>=16&&!Mo){Finish(false,TEXT("no motel"));return;}
 // As far back along the road as the road's own land reaches (600 m if it does; SARO's leg ends before that).
 double Back=100.;
 if(Mo&&Stage==16){static bool bLogged=false;if(!bLogged){bLogged=true;FString L;for(double K=0.;K<=1200.;K+=100.)L+=FString::Printf(TEXT("%.0f:%s "),K,*S47OpenLand::LegFor(TEXT("road"),Mo->X,Mo->Z-K));UE_LOG(LogTemp,Display,TEXT("S47: m1 view: motel at road %.1f,%.1f; legs back along the road %s"),Mo->X,Mo->Z,*L);}}
 if(Mo)for(double K=600.;K>=100.;K-=50.)if(S47OpenLand::LegFor(TEXT("road"),Mo->X+7.,Mo->Z-K)==TEXT("road")){Back=K;break;}
 if(Stage==16)
 {
  if(Now-At<16)return; // glow event out
  if(!StandRoad(Mo->X+7.,Mo->Z-Back,Mo->X,Mo->Z,2.5)){if(Now-At>90)Finish(false,TEXT("could not stand on the road: ")+W.Area);return;}
  UE_LOG(LogTemp,Display,TEXT("S47: m1 view: on the road land, area %s, %.0f m from the motel"),*M->Web->Area(),Back);
  Stage=17;At=Now;return;
 }
 if(Stage==17)
 {
  StandRoad(Mo->X+7.,Mo->Z-Back,Mo->X,Mo->Z,2.5);
  if(Now-At<3)return;
  Shot(TEXT("R0-room6-baseline"));
  Stage=18;At=Now;return;
 }
 if(Stage==18)
 {
  StandRoad(Mo->X+7.,Mo->Z-Back,Mo->X,Mo->Z,2.5);
  if(Now-At<1.5)return;
  FString Why;
  if(!H.DevStart(TEXT("room6_tv"),TEXT("window"),Why)){Finish(false,TEXT("room6: ")+Why);return;}
  Stage=19;At=Now;return;
 }
 if(Stage==19)
 {
  StandRoad(Mo->X+7.,Mo->Z-Back,Mo->X,Mo->Z,2.5);
  if(Now-At<4)return;
  UE_LOG(LogTemp,Display,TEXT("S47: m1 view: now %s"),*H.DevNowId());
  Shot(TEXT("R1-room6-lit-a"));Stage=20;At=Now;return;
 }
 if(Stage==20){StandRoad(Mo->X+7.,Mo->Z-Back,Mo->X,Mo->Z,2.5);if(Now-At<1.3)return;Shot(TEXT("R2-room6-lit-b"));Stage=21;At=Now;return;}
 if(Stage==21){if(Now-At<2)return;Finish(true,TEXT("pictures taken"));return;}
}
