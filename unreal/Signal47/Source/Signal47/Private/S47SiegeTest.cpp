#include "S47SiegeTest.h"
#include "S47Siege.h"
#include "S47Album.h"
#include "S47Attention.h"
#include "S47Drive.h"
#include "S47EventPlaces.h"
#include "S47FieldCamera.h"
#include "S47Flashlight.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47Happenings.h"
#include "S47Inter.h"
#include "S47LandLineShack.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47OpenLand.h"
#include "S47Places.h"
#include "S47Rhythm.h"
#include "S47RoadTerrain.h"
#include "S47Startup.h"
#include "S47Taken.h"
#include "S47TownSites.h"
#include "S47Truck.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformTime.h"
#include "UnrealClient.h"

// SCEN-SIEGE-20261122 (S47SiegeTest.h).
FS47SiegeTest::FS47SiegeTest(US47Main* Main):M(Main)
{
 bEnabled=FParse::Param(FCommandLine::Get(),TEXT("S47SiegeTest"));
 int32 N=35;if(FParse::Value(FCommandLine::Get(),TEXT("S47SiegeNight="),N))Night=FMath::Clamp(N,FS47Siege::FirstNight,FS47Siege::LastNight);
 Path=TEXT("flash");FParse::Value(FCommandLine::Get(),TEXT("S47SiegePath="),Path);
 if(Path!=TEXT("dawn")&&Path!=TEXT("out")&&Path!=TEXT("shut"))Path=TEXT("flash");
 Place=TEXT("baca");FParse::Value(FCommandLine::Get(),TEXT("S47SiegePlace="),Place);
 if(Place!=TEXT("h08")&&Place!=TEXT("shack"))Place=TEXT("baca");
 if(Path==TEXT("shut"))Place=TEXT("shack");
 bRoom=Path==TEXT("shut");
}
bool FS47SiegeTest::Check(bool Good,const FString& Text)
{
 ++Checks;auto O=S47J::New();S47J::Set(O,TEXT("passed"),Good);S47J::Set(O,TEXT("check"),Text);S47J::Set(O,TEXT("stage"),Stage);Evidence.Add(MakeShared<FJsonValueObject>(O));
 if(Good){UE_LOG(LogTemp,Display,TEXT("S47: siege test PASS: %s"),*Text);}
 else{UE_LOG(LogTemp,Error,TEXT("S47: siege test FAIL: %s"),*Text);Finish(false,Text);}
 return Good;
}
void FS47SiegeTest::Shot(const TCHAR* Name)
{
 FScreenshotRequest::RequestScreenshot(Root/(FString(Name)+TEXT(".png")),true,false);
 UE_LOG(LogTemp,Display,TEXT("S47: siege test picture %s"),Name);
}
void FS47SiegeTest::Finish(bool Good,const FString& Why)
{
 if(bDone)return;bDone=true;
 UE_LOG(LogTemp,Display,TEXT("S47: siege test %s: %s (stage %d)"),Good?TEXT("PASS"):TEXT("FAIL"),*Why,Stage);
 if(M&&M->World)M->World->TestInput=nullptr;
 auto O=S47J::New();S47J::Set(O,TEXT("status"),Good?TEXT("PASS"):TEXT("FAIL"));S47J::Set(O,TEXT("reason"),Why);S47J::Set(O,TEXT("stage"),Stage);S47J::Set(O,TEXT("checks"),Checks);
 S47J::Set(O,TEXT("night"),Night);S47J::Set(O,TEXT("place"),Place);S47J::Set(O,TEXT("path"),Path);S47J::Set(O,TEXT("phases"),Phases);O->SetArrayField(TEXT("evidence"),Evidence);
 if(M&&M->Freeform&&M->Freeform->Happenings)S47J::Set(O,TEXT("state"),M->Freeform->Happenings->Siege().Save());
 S47J::Set(O,TEXT("method"),TEXT("Freeform with a /tmp profile; the clock moved to the night's 22:40 (01:05 in the shack), the scenario forced by DevSiege; the truck put down at the place and held braked, the driver's head turned by the test (SetLook), the flash bought and a frame exposed by the test, the key turned off; for the shack the player placed in its room and its shutters used by the test."));
 S47J::Set(O,TEXT("limits"),TEXT("A fixture, not human play: the truck's placing, the head's turning and the shutters' use are scripted; the pictures are not judged; without Tom's private figure the bodies are not drawn and only the state is checked."));
 if(!Root.IsEmpty())FFileHelper::SaveStringToFile(S47J::Write(O,true),*(Root/TEXT("result.json")));
 FPlatformMisc::RequestExitWithStatus(false,Good?0:1);
}
bool FS47SiegeTest::TruckSpot(double& X,double& Z,double& Heading) const
{
 if(!M||!M->Freeform||!M->Freeform->EventPlaces)return false;
 if(Place==TEXT("baca"))
 {
  // In front of the porch, facing the house: its roof's edge and the hood through the windshield.
  const S47TownSites::FSite* S=S47TownSites::Find(TEXT("baca"));if(!S)return false;
  const FVector2D R=S47TownSites::ToRoad(*S,-8.,18.);X=R.X;Z=R.Y;Heading=0;return true;
 }
 if(Place==TEXT("shack"))
 {
  double Sx=440,Sz=930;if(M->Freeform->Places)M->Freeform->Places->Spot(TEXT("shack"),Sx,Sz);
  X=Sx-11;Z=Sz+1;Heading=-UE_DOUBLE_PI/2;return true; // west of it, facing east: its window and door in the lights
 }
 const FS47EventPlace* P=M->Freeform->EventPlaces->Find(TEXT("h08"));if(!P)return false;
 X=P->X+9;Z=P->Z;Heading=UE_DOUBLE_PI/2;return true; // east of the trailer, facing it (west)
}
void FS47SiegeTest::LookAt(const FVector& Target)
{
 if(!M||!M->World||!M->Player)return;
 if(FS47DriveController* D=M->World->CabDrive())
 {
  const FS47Truck* T=M->World->CabTruck();if(!T)return;
  const FVector L=T->WorldToLocal(Target)-T->DriverEye;
  D->SetLook(FMath::Clamp(FMath::Atan2(-L.X,-L.Z),-1.9,1.9),FMath::Clamp(FMath::Atan2(L.Y,FVector2D(L.X,L.Z).Size()),-1.,1.));
  return;
 }
 AS47Walker& P=*M->Player;
 const FVector Dv=Target-FVector(P.Pos.X,P.FloorY+P.Eye,P.Pos.Z);
 P.Yaw=FMath::Atan2(-Dv.X,-Dv.Z);P.Pitch=FMath::Clamp(FMath::Atan2(Dv.Y,FVector2D(Dv.X,Dv.Z).Size()),-1.3,1.3);
}
bool FS47SiegeTest::StandAt(double X,double Z,double LX,double LZ,double LY)
{
 // (as FS47CairnTest::StandAt: on foot on the land, the road's land walked as "diner")
 if(!M||!M->Player||!M->Web||!M->World)return false;
 US47World& W=*M->World;
 const FString Leg=S47OpenLand::LegFor(TEXT("road"),X,Z);
 const FString Want=Leg==TEXT("road")?FString(TEXT("diner")):Leg;
 if(W.bDriving)W.StopDriving();
 if(W.Area!=Want){if(Want==TEXT("diner"))W.PlaceTruck(Want);W.Enter(Want);return false;}
 if(!M->Web->IsLoaded())return false;
 const FVector Spot=S47OpenLand::FromRoad(Leg,X,Z),Target=S47OpenLand::FromRoad(Leg,LX,LZ);
 AS47Walker& P=*M->Player;
 P.bHeadMotion=false;P.Place(Spot.X,Spot.Z,0);P.SettleOnFloor();
 double TY=P.FloorY;if(P.Floor){const double Fl=P.Floor(Target.X,Target.Z);if(FMath::IsFinite(Fl))TY=Fl;}
 const double DX=LX-X,DZ=LZ-Z,DY=TY+LY-(P.FloorY+P.Eye);
 P.Yaw=S47OpenLand::Turned(TEXT("road"),Leg,FMath::Atan2(-DX,-DZ));P.Pitch=FMath::Clamp(FMath::Atan2(DY,FVector2D(DX,DZ).Size()),-1.3,1.3);
 return true;
}
int32 FS47SiegeTest::VisibleFigure(bool bRoofToo) const
{
 if(!M||!M->Freeform||!M->Freeform->Happenings)return -1;
 const FS47Happenings& H=*M->Freeform->Happenings;
 for(int32 S=0;S<FS47Siege::MostShown;++S)
 {
  const int32 J=H.Siege().UpAt(S);
  if(J<0||(J==FS47Siege::RoofSlot&&!bRoofToo))continue;
  if(H.SiegeShelter()==FS47Siege::EShelter::Cab&&J==3)continue; // the tailgate: heard, never seen from the seat
  if(H.Siege().Floating(S)>=0)continue;
  FVector Foot,Look;if(H.SiegeOpening(J,Foot,Look))return S;
 }
 return -1;
}
void FS47SiegeTest::Step(double Dt)
{
 if(!bEnabled||bDone)return;
 const double Now=FPlatformTime::Seconds();
 if(Started==0)
 {
  Started=Now;FString User;FParse::Value(FCommandLine::Get(),TEXT("UserDir="),User);
  Root=FPaths::ProjectSavedDir()/TEXT("SiegeTest");IFileManager::Get().MakeDirectory(*Root,true);
  if(!User.StartsWith(TEXT("/tmp/"))){Finish(false,TEXT("explicit temporary UserDir required"));return;}
 }
 if(Now-Started>540){Finish(false,TEXT("bounded siege test timed out at stage ")+FString::FromInt(Stage));return;}
 if(!M||!M->Flow||!M->Freeform||!M->Freeform->Active()||!M->Freeform->Happenings||!M->World||!M->Web||!M->Web->IsLoaded()||!M->Player||M->Flow->bStarting||S47Startup::Blocking())return;
 auto& F=*M->Freeform;auto& H=*F.Happenings;const FS47Siege& S=H.Siege();
 {
  const FString P=FS47Siege::PhaseName(S.Phase());
  if(P!=LastPhase)
  {
   LastPhase=P;Phases.Add(P);
   UE_LOG(LogTemp,Display,TEXT("S47: siege test phase %s at %.1f s, night %d %02d:%02d, %d up"),*P,Now-Started,FS47FreeformSession::NightOf(F.Clock()),int32(FMath::Fmod(F.Clock(),86400.)/3600.),int32(FMath::Fmod(F.Clock(),3600.)/60.),S.Shown());
  }
 }
 const bool bCabPath=!bRoom;
 // Before the siege holds the ground, nothing of the night's own may take it (the other scenario tests keep the night to themselves).
 if(Stage>=1&&Stage<=3&&!S.On()&&H.EventOn())H.DevClear(false);
 if(Stage==0)
 {
  if(Now-Started<3)return;
  if(!Check(M->IsFreeform(),TEXT("a Freeform run")))return;
  F.TestLiveRules();
  if(F.Director)F.Director->Stop();
  // The night's 22:40 (night N's midnight is N*86400 on the world clock); in the shack 01:05, its roof's full tier.
  const double Target=bRoom?Night*86400.+65*60.:Night*86400.-80*60.;
  if(!Check(Target>F.Clock()&&F.TestAdvance(Target-F.Clock())&&FS47FreeformSession::NightOf(F.Clock())==Night,FString::Printf(TEXT("the clock moved to night %d at %s"),Night,bRoom?TEXT("01:05"):TEXT("22:40"))))return;
  H.DevSiege(Place);
  if(!Check(H.SiegePlace()==Place&&F.EventPlaces&&F.EventPlaces->Find(Place),TEXT("the siege's place is in the catalogue: ")+Place))return;
  if(F.Attention)AttentionBefore=F.Attention->Score();
  UE_LOG(LogTemp,Display,TEXT("S47: siege test: night %d, place %s, path %s"),Night,*Place,*Path);
  Stage=1;At=Now;return;
 }
 if(Stage==1)
 {
  if(bCabPath)
  {
   // The truck put down at the place, the player at the wheel, held braked.
   double X=0,Z=0,Heading=0;
   if(!Check(TruckSpot(X,Z,Heading),TEXT("a spot for the truck at the place")))return;
   const FString Leg=S47OpenLand::LegFor(TEXT("road"),X,Z);
   if(!Check(Leg==TEXT("road"),TEXT("the place is on the road's leg")))return;
   FS47TripOpts O;O.AtPos=FVector(8000+X,S47RoadTerrain::SurfaceY(X,Z),Z);O.AtHeading=Heading;O.Leg=TEXT("road");
   M->World->StartTrip(TEXT("road"),TEXT("diner"),O);
   M->World->TestInput=[this]{FS47DriveIn I;const FS47DriveController* Dc=M&&M->World?M->World->CabDrive():nullptr;I.Throttle=Dc&&Dc->Speed>.05?-1:0;return I;};
   UE_LOG(LogTemp,Display,TEXT("S47: siege test: the truck at %.0f %.0f, heading %.2f"),X,Z,Heading);
   Stage=2;At=Now;return;
  }
  // In the shack's room, looking at its window.
  double Sx=440,Sz=930;if(F.Places)F.Places->Spot(TEXT("shack"),Sx,Sz);
  if(!Check(S47LandLineShack::Available(),TEXT("the line shack's model is in this build (its room)")))return;
  if(!StandAt(Sx+.4,Sz-.2,Sx-S47LandLineShack::HalfX,Sz+S47LandLineShack::WinZ,1.2)){if(Now-At>40)Finish(false,TEXT("could not stand in the line shack"));return;}
  Stage=2;At=Now;return;
 }
 if(Stage==2)
 {
  if(bCabPath)
  {
   const FS47DriveController* Dc=M->World->CabDrive();
   if(!Dc||FMath::Abs(Dc->Speed)>.1){if(Now-At>25)Finish(false,TEXT("the truck did not stand at the place"));return;}
  }
  else if(H.SiegeShelter()!=FS47Siege::EShelter::Room){if(Now-At>10)Finish(false,TEXT("standing in the shack, it is not taken for its room"));return;}
  Check(true,bCabPath?TEXT("the truck stands at the place, the player at the wheel"):TEXT("the player stands in the line shack's room"));
  Stage=3;At=Now;return;
 }
 if(Stage==3)
 {
  if(!S.On()){if(Now-At>40)Finish(false,TEXT("the siege did not begin within 40 s in the shelter (the tiers, the night's count, the ground?)"));return;}
  DangerAtBegin=F.Director?F.Director->DangerTonight():0;
  if(!Check(DangerAtBegin>=1&&S.Began()==Night&&S.Count()>=2,FString::Printf(TEXT("the siege begins (%d of them), counted as tonight's dangerous meeting (%d tonight)"),S.Count(),DangerAtBegin)))return;
  Shot(TEXT("01-begin"));
  Stage=4;At=Now;return;
 }
 if(Stage==4)
 {
  // A figure at an opening that can be seen from inside (a window of the shelter first; Baca's roof after a while).
  const int32 Slot=VisibleFigure(Now-At>25);
  if(Slot<0){if(Now-At>45)Finish(false,TEXT("no figure came to an opening that can be looked at within 45 s"));return;}
  SeenSlot=Slot;SeenAt=S.UpAt(Slot);
  FVector Foot,Look;H.SiegeOpening(SeenAt,Foot,Look);LookAt(Look);LookFixed=Look;
  UE_LOG(LogTemp,Display,TEXT("S47: siege test: one %s (slot %d): turning to it"),*FS47Siege::OpeningWords(H.SiegeShelter(),SeenAt),Slot);
  Stage=5;At=Now;return;
 }
 if(Stage==5)
 {
  LookAt(LookFixed);
  // (it went on round the shelter before it was seen, as an unseen one does: turn to the next one)
  if(S.SeenNight()!=Night&&S.UpAt(SeenSlot)!=SeenAt){Stage=4;At=Now;return;}
  if(S.SeenNight()!=Night){if(Now-At>4)Finish(false,TEXT("turned to it, it was not seen"));return;}
  if(Now-At<2.5){if(S.UpAt(SeenSlot)!=SeenAt){Check(false,TEXT("looked at, it moved"));}return;}
  if(!Check(S.UpAt(SeenSlot)==SeenAt&&F.HasFinding(Key(TEXT("window"))),FString::Printf(TEXT("seen %s, it does not move while looked at; the record is kept"),*FS47Siege::OpeningWords(H.SiegeShelter(),SeenAt))))return;
  Shot(TEXT("02-window"));
  // Look away: at the other side (in the cab the other window, or the driver's for the hood and the roof; in the shack across the room).
  const bool bCab=H.SiegeShelter()==FS47Siege::EShelter::Cab;
  const int32 Away=bCab?(SeenAt==0?1:0):(SeenAt==2?0:2);
  FVector Foot,Look;
  if(H.SiegeOpening(Away,Foot,Look))LookFixed=Look;else LookFixed=FVector(M->Player->Pos.X,M->Player->FloorY+1.5,M->Player->Pos.Z)+FVector(20,0,0);
  SwapsBefore=S.Swaps();
  Stage=6;At=Now;return;
 }
 if(Stage==6)
 {
  LookAt(LookFixed);
  if(S.UpAt(SeenSlot)==SeenAt||S.Swaps()<=SwapsBefore){if(Now-At>5)Finish(false,TEXT("looked away from, it was not at another opening within 5 s"));return;}
  if(!Check(S.UpAt(SeenSlot)!=SeenAt,FString::Printf(TEXT("looked away from, it is %s now (the window-change rule)"),*FS47Siege::OpeningWords(H.SiegeShelter(),FMath::Max(0,S.UpAt(SeenSlot))))))return;
  {FVector Foot,Look;if(S.UpAt(SeenSlot)>=0&&H.SiegeOpening(S.UpAt(SeenSlot),Foot,Look)&&!(H.SiegeShelter()==FS47Siege::EShelter::Cab&&S.UpAt(SeenSlot)==3))LookFixed=Look;}
  Stage=7;At=Now;return;
 }
 if(Stage==7)
 {
  // The picture of where it went; then the path's own stages (flash 20, dawn 30, out 40, shut 50).
  LookAt(LookFixed);
  if(Now-At<1.2)return;
  Shot(TEXT("03-other-window"));
  Stage=Path==TEXT("dawn")?30:Path==TEXT("out")?40:Path==TEXT("shut")?50:20;At=Now;return;
 }
 // ---- flash: a lit frame of one, then the key off and still ----
 if(Path==TEXT("flash"))
 {
  if(Stage==20)
  {
   // (the one over the hood first: the truck's lights are on it too, a flash or not)
   int32 Slot=VisibleFigure(false);
   for(int32 Sl=0;Sl<FS47Siege::MostShown;++Sl)if(S.UpAt(Sl)==2&&S.Floating(Sl)<0)Slot=Sl;
   if(Slot<0){if(Now-At>40)Finish(false,TEXT("no figure at a window for the photograph within 40 s"));return;}
   FVector Foot,Look;H.SiegeOpening(S.UpAt(Slot),Foot,Look);LookAt(Look);LookFixed=Look;
   F.TestGiveKit(TEXT("flash"));
   if(M->FieldCamera){M->FieldCamera->bHave=true;M->FieldCamera->bFlashOn=true;}
   CountBefore=S.Count();
   Stage=21;At=Now;return;
  }
  if(Stage==21)
  {
   LookAt(LookFixed);
   if(Now-At<.6)return;
   if(!Check(M->FieldCamera&&M->Night&&M->Night->Album,TEXT("the field camera and the album are here")))return;
   M->FieldCamera->Raise(true);M->FieldCamera->Sync();const FS47AlbumShot Photo=M->Night->Album->Expose();M->FieldCamera->Raise(false);if(M->UI)M->UI->Viewfinder(false);
   UE_LOG(LogTemp,Display,TEXT("S47: siege test: the frame %s, flash %d"),*Photo.Id,Photo.bFlash?1:0);
   Stage=22;At=Now;return;
  }
  if(Stage==22)
  {
   LookAt(LookFixed);
   if(!F.HasFinding(Key(TEXT("shape")))||S.Count()<=CountBefore){if(Now-At>4)Finish(false,TEXT("the lit photograph was not taken for one of them (no SHAPE, nobody more)"));return;}
   if(!Check(S.ShapeNight()==Night&&S.Count()==FMath::Min(CountBefore+1,FS47Siege::MostCount),FString::Printf(TEXT("a lit photograph: SHAPE kept, the one seen lit up, another comes (%d to %d)"),CountBefore,S.Count())))return;
   Shot(TEXT("04-flash"));
   Stage=23;At=Now;return;
  }
  if(Stage==23)
  {
   if(S.Shown()<2){if(Now-At>25)Finish(false,TEXT("after the flash, not two of them at once within 25 s"));return;}
   const int32 Slot=VisibleFigure(true);
   if(Slot>=0){FVector Foot,Look;H.SiegeOpening(S.UpAt(Slot),Foot,Look);LookAt(Look);}
   Check(true,TEXT("two of them at the shelter at once"));
   Stage=24;At=Now;return;
  }
  if(Stage==24)
  {
   if(Now-At<1.)return;
   Shot(TEXT("05-two"));
   // The key off: the engine and its lights out. The head held where it is: still.
   if(!Check(M->World->CabIgnition()&&M->World->CabTruck()&&M->World->CabTruck()->Beam()<.05,TEXT("the key off: the engine and the lights out")))return;
   if(M->Night&&M->Night->Flashlight)M->Night->Flashlight->bOn=false;
   LookFixed=M->World->CabTruck()->LocalToWorld(M->World->CabTruck()->DriverEye+FVector(0,-.1,-6));
   Stage=25;At=Now;return;
  }
  if(Stage==25)
  {
   LookAt(LookFixed);
   if(S.Ended()!=Night){if(Now-At>FS47Siege::StillSeconds+10)Finish(false,TEXT("dark and still, they did not go by"));return;}
   // At Baca's his kitchen lamp is the light in the other room; elsewhere they go by (or to the trailer's own lamp, if it is lit).
   const bool bWent=Place==TEXT("baca")?S.How()==FS47Siege::EEnd::Lured:(S.How()==FS47Siege::EEnd::Passed||S.How()==FS47Siege::EEnd::Lured);
   if(!Check(bWent&&F.HasFinding(Key(TEXT("end")))&&S.Shown()==0,FString::Printf(TEXT("lights out and still: they %s, the record kept"),S.How()==FS47Siege::EEnd::Lured?TEXT("went to the light in the other room"):TEXT("went by"))))return;
   Stage=26;At=Now;return;
  }
  if(Stage==26)
  {
   // At Baca's: they at his lit kitchen window.
   if(Place==TEXT("baca"))if(const S47TownSites::FSite* Si=S47TownSites::Find(TEXT("baca"))){const FVector2D Kw=S47TownSites::ToRoad(*Si,-11.3,4.6);FVector At3;if(H.DevWorldOf(Kw.X,Kw.Y,At3))LookAt(At3+FVector(0,1.,0));}
   if(Now-At<1.5)return;
   Shot(TEXT("06-lured"));
   Stage=90;At=Now;return;
  }
 }
 // ---- dawn: they are gone at 04:00; by day the prints ----
 if(Path==TEXT("dawn"))
 {
  if(Stage==30)
  {
   const double Target=Night*86400.+4*3600.+30.;
   if(!Check(Target>F.Clock()&&F.TestAdvance(Target-F.Clock()),TEXT("the clock moved to 04:00")))return;
   Stage=31;At=Now;return;
  }
  if(Stage==31)
  {
   if(S.Ended()!=Night){if(Now-At>6)Finish(false,TEXT("at 04:00 the siege was not over"));return;}
   // Spent: the count at the rhythm's own limit for the day (FS47Rhythm::May's, two from night 22), not merely no lower than at the begin.
   const int32 Tonight=F.Director?F.Director->DangerTonight():0;
   const int32 Limit=M->Rhythm?M->Rhythm->Data().DangerLimit(F.Day(),M->Rhythm->Data().AssessNow()):1;
   if(!Check(S.How()==FS47Siege::EEnd::Dawn&&S.Shown()==0&&Tonight>=DangerAtBegin&&(Limit<0||Tonight>=Limit),FString::Printf(TEXT("stayed in the truck till 04:00: they are gone, the night's danger spent (%d counted, the night's limit %d)"),Tonight,Limit)))return;
   Stage=32;At=Now;return;
  }
  if(Stage==32)
  {
   // The morning: 09:30, out of the truck, by the driver's door.
   const double Target=Night*86400.+9.5*3600.;
   if(!Check(Target>F.Clock()&&F.TestAdvance(Target-F.Clock()),TEXT("the clock moved to 09:30")))return;
   M->World->TestInput=nullptr;M->World->CabGetOut();
   Stage=33;At=Now;return;
  }
  if(Stage==33)
  {
   if(M->World->bDriving){if(Now-At>6)Finish(false,TEXT("could not get out of the truck"));return;}
   // Look down at the nearest place one of them stood.
   FVector Best=FVector::ZeroVector;double BestM=1e9;
   for(int32 J=0;J<FS47Siege::MostOpen;++J){FVector2D R;FVector W3;if(S.StoodPoint(J,R)&&H.DevWorldOf(R.X,R.Y,W3)){const double D=FVector2D::Distance(FVector2D(W3.X,W3.Z),FVector2D(M->Player->Pos.X,M->Player->Pos.Z));if(D<BestM){BestM=D;Best=W3;}}}
   if(!Check(BestM<20,FString::Printf(TEXT("the places they stood are kept (the nearest %.1f m)"),BestM)))return;
   if(BestM>3.){AS47Walker& P=*M->Player;const FVector Dir=(FVector(P.Pos.X,0,P.Pos.Z)-FVector(Best.X,0,Best.Z)).GetSafeNormal();P.Place(Best.X+Dir.X*1.6,Best.Z+Dir.Z*1.6,P.Yaw);P.SettleOnFloor();}
   LookFixed=Best;
   Stage=34;At=Now;return;
  }
  if(Stage==34)
  {
   LookAt(LookFixed);
   if(!F.HasFinding(FString::Printf(TEXT("siege_prints_d%d"),Night))){if(Now-At>10)Finish(false,TEXT("the prints in the dust were not found by daylight"));return;}
   Check(true,TEXT("by daylight the small clawed prints where they stood"));
   Shot(TEXT("06-prints"));
   Stage=90;At=Now;return;
  }
 }
 // ---- out: out alone, the taking; on the porch ----
 if(Path==TEXT("out"))
 {
  if(Stage==40)
  {
   M->World->TestInput=nullptr;M->World->CabGetOut(); // (the engine left as it is: running)
   Clock0=F.Clock();
   Stage=41;At=Now;return;
  }
  if(Stage==41)
  {
   if(M->World->bDriving){if(Now-At>6)Finish(false,TEXT("could not get out of the truck"));return;}
   if(F.Taken&&F.Taken->Busy()){Check(S.How()==FS47Siege::EEnd::Taken,TEXT("out alone: the gate asked and the taking begins"));Clock0=F.Clock();Stage=42;At=Now;return;}
   if(S.OutFor()>FS47Siege::OutSeconds*.5&&!bShotOut){FVector Fig;if(H.SiegeFigure(0,Fig)){LookAt(Fig+FVector(0,.8,0));Shot(TEXT("05-out"));bShotOut=true;}}
   if(Now-At>25)Finish(false,TEXT("out alone near the place, nothing came for the player within 25 s"));
   return;
  }
  if(Stage==42)
  {
   if(F.Taken&&F.Taken->Busy()){if(Now-At>160)Finish(false,TEXT("the taking did not end"));return;}
   Stage=43;At=Now;return;
  }
  if(Stage==43)
  {
   // (a moment for the world to set them down on the porch)
   if(Now-At<1.5)return;
   const double LostMin=(F.Clock()-Clock0)/60.;
   FVector2D Porch(0,0);
   if(const S47TownSites::FSite* Si=Place==TEXT("baca")?S47TownSites::Find(TEXT("baca")):nullptr)Porch=S47TownSites::ToRoad(*Si,-8.,5.2);
   double Px=0,Pz=0;S47OpenLand::RoadOf(M->Web->Area(),M->Player->Pos.X,M->Player->Pos.Z,Px,Pz);
   const double PorchM=Place==TEXT("baca")?FVector2D::Distance(FVector2D(Px,Pz),Porch):0.;
   if(!Check(LostMin>=34.&&LostMin<=80.&&F.HasFinding(Key(TEXT("end"))),FString::Printf(TEXT("the time went: %.0f minutes on the clock (the small ones' 35 to 70), the record kept"),LostMin)))return;
   if(!Check(PorchM<4.,FString::Printf(TEXT("they come to on the porch (%.1f m from it)"),PorchM)))return;
   if(!Check(F.Director&&F.Director->DangerTonight()==DangerAtBegin,TEXT("the taking is the siege's own meeting: the night's danger counted once")))return;
   Shot(TEXT("06-porch"));
   Stage=90;At=Now;return;
  }
 }
 // ---- shut: the window boarded, the door pulled to, the back door barred: only the roof, then nothing ----
 if(Path==TEXT("shut"))
 {
  if(Stage==50)
  {
   H.SiegeSetShut(0,true);H.SiegeSetShut(2,true);DoorTries=0;
   Stage=51;At=Now;return;
  }
  if(Stage==51)
  {
   // The door: the model's own, pulled to by its use (pushed open and pulled to by turns).
   if(!H.SiegeShut(1)&&DoorTries<3&&Now-At>=1.3*DoorTries){if(FS47Interactable* I=M->Inter?M->Inter->Get(TEXT("ff:shack:door")):nullptr)if(I->Use)I->Use();++DoorTries;}
   if(!(H.SiegeShut(0)&&H.SiegeShut(1)&&H.SiegeShut(2))){if(Now-At>8)Finish(false,FString::Printf(TEXT("not every opening shut within 8 s (window %d, door %d, back door %d)"),H.SiegeShut(0)?1:0,H.SiegeShut(1)?1:0,H.SiegeShut(2)?1:0));return;}
   Check(Now-At>=2.4,FString::Printf(TEXT("the window boarded, the door to and the back door barred, each in its own time (%.1f s)"),Now-At));
   Shot(TEXT("04-shut"));
   Stage=52;At=Now;return;
  }
  if(Stage==52)
  {
   if(S.Shown()>0&&Now-At>1.){Check(false,TEXT("every opening shut, one is still at one"));return;}
   if(S.Ended()!=Night){if(Now-At>FS47Siege::SealedSeconds+12)Finish(false,TEXT("all shut, they did not go"));return;}
   if(!Check(S.How()==FS47Siege::EEnd::Sealed,TEXT("all shut: only the roof, and then they go")))return;
   Stage=90;At=Now;return;
  }
 }
 if(Stage==90)
 {
  if(Now-At<.8)return;
  if(!Check(Phases.Contains(TEXT("siege"))||Phases.Contains(TEXT("edge")),TEXT("the phases came: ")+FString::Join(Phases,TEXT(" > "))))return;
  if(Path!=TEXT("out")&&!Check(!(F.Taken&&F.Taken->Busy()),TEXT("nobody taken on this path")))return;
  if(Path!=TEXT("dawn")&&!Check(F.Director&&F.Director->DangerTonight()==DangerAtBegin,FString::Printf(TEXT("the night's danger counted once (%d)"),F.Director?F.Director->DangerTonight():-1)))return;
  const double After=F.Attention?F.Attention->Score():0.;
  UE_LOG(LogTemp,Display,TEXT("S47: siege test: attention %.1f -> %.1f"),AttentionBefore,After);
  Finish(true,FString::Printf(TEXT("the siege's forewarning, the window-change rule and the %s path checked at %s"),*Path,*Place));
 }
}
