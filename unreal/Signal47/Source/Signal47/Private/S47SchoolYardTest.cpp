#include "S47SchoolYardTest.h"
#include "S47SchoolYard.h"
#include "S47FarmSite.h"
#include "S47Flashlight.h"
#include "Components/SpotLightComponent.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47Glimpses.h"
#include "S47Happenings.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47OpenLand.h"
#include "S47Props.h"
#include "S47RoswellGroup.h"
#include "S47Startup.h"
#include "S47Taken.h"
#include "S47Walker.h"
#include "S47UI.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/Texture.h"
#include "UObject/Package.h"
#include "Materials/MaterialInstanceDynamic.h"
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

// SCEN-SCHOOLYARD-20261121 (S47SchoolYardTest.h).
FS47SchoolYardTest::FS47SchoolYardTest(US47Main* Main):M(Main)
{
 bEnabled=FParse::Param(FCommandLine::Get(),TEXT("S47SchoolYardTest"));
 FParse::Value(FCommandLine::Get(),TEXT("S47SchoolYardPlace="),Place);
 int32 N=9;if(FParse::Value(FCommandLine::Get(),TEXT("S47SchoolYardNight="),N))Night=FMath::Clamp(N,FS47SchoolYard::FirstNight,FS47SchoolYard::LastNight);
}
bool FS47SchoolYardTest::Check(bool Good,const FString& Text)
{
 ++Checks;auto O=S47J::New();S47J::Set(O,TEXT("passed"),Good);S47J::Set(O,TEXT("check"),Text);Evidence.Add(MakeShared<FJsonValueObject>(O));
 if(Good){UE_LOG(LogTemp,Display,TEXT("S47: school yard test PASS: %s"),*Text);}
 else {UE_LOG(LogTemp,Error,TEXT("S47: school yard test FAIL: %s"),*Text);Finish(false,Text);}
 return Good;
}
void FS47SchoolYardTest::Shot(const TCHAR* Name)
{
 if(Stage==7&&M&&M->Night&&M->Night->Flashlight)
 {
  const auto& L=*M->Night->Flashlight;
  UE_LOG(LogTemp,Display,TEXT("S47: school beam %s level %.3f intensity %.3f"),Name,L.Intensity(),L.Light()?L.Light()->Intensity:0.f);
 }
 if(M&&M->UI)M->UI->ClearToasts();
 FScreenshotRequest::RequestScreenshot(Root/(FString(Name)+TEXT(".png")),true,false);
 UE_LOG(LogTemp,Display,TEXT("S47: school yard test picture %s"),Name);
}
void FS47SchoolYardTest::Finish(bool Good,const FString& Why)
{
 if(bDone)return;bDone=true;
 const bool bPartial=FParse::Param(FCommandLine::Get(),TEXT("S47SchoolYardSignsOnly"));
 const TCHAR* Status=!Good?TEXT("FAIL"):bPartial?TEXT("PARTIAL"):TEXT("PASS");
 UE_LOG(LogTemp,Display,TEXT("S47: school yard test %s: %s (stage %d)"),Status,*Why,Stage);
 auto O=S47J::New();S47J::Set(O,TEXT("status"),FString(Status));S47J::Set(O,TEXT("partial"),bPartial);S47J::Set(O,TEXT("reason"),Why);S47J::Set(O,TEXT("checks"),Checks);
 S47J::Set(O,TEXT("night"),Night);S47J::Set(O,TEXT("place"),M&&M->Freeform&&M->Freeform->Happenings?M->Freeform->Happenings->SchoolYardPlace():Place);
 S47J::Set(O,TEXT("nearest_m"),NearestM);S47J::Set(O,TEXT("far_shot_m"),FarShotM);S47J::Set(O,TEXT("near_shot_m"),NearShotM);
 S47J::Set(O,TEXT("nearest_out_m"),NearestOutM);S47J::Set(O,TEXT("small_drawn"),bSawSmall);S47J::Set(O,TEXT("lamp_refilled"),bLampRefilled); // SCHOOL-STAGE7-20261122
 if(M&&M->Player){M->Player->TestMove.Reset();M->Player->bTestRun=false;}
 S47J::Set(O,TEXT("phases"),Phases);O->SetArrayField(TEXT("evidence"),Evidence);
 if(M&&M->Freeform&&M->Freeform->Happenings){S47J::Set(O,TEXT("state"),M->Freeform->Happenings->SchoolYard().Save());S47J::Set(O,TEXT("group"),M->Freeform->Happenings->SchoolYardGroup());}
 S47J::Set(O,TEXT("method"),TEXT("Freeform with a /tmp profile; the clock moved to the day and the evening of the night, its scenario forced by DevSchoolYard (night open, visit past the near-contact refusals only); the player placed on foot by the test, the lamp turned on and off by it; every picture taken with the ordinary screenshot request."));
 S47J::Set(O,TEXT("limits"),TEXT("A fixture, not human play: placing and turning are scripted; the field recorder and the 1420 caller are left to the self-test; the pictures are not judged by the test, and wind is held still."));
 if(!Root.IsEmpty())FFileHelper::SaveStringToFile(S47J::Write(O,true),*(Root/TEXT("result.json")));
 FPlatformMisc::RequestExitWithStatus(false,Good?0:1);
}
bool FS47SchoolYardTest::StandAt(double X,double Z,double LX,double LZ,double LY)
{
 if(!M||!M->Player||!M->Web||!M->World)return false;
 US47World& W=*M->World;
 // On foot in the town: the area of the leg that has this ground (the road's land is walked as "diner").
 const FString Leg=S47OpenLand::LegFor(TEXT("road"),X,Z);
 const FString Want=Leg==TEXT("road")?FString(TEXT("diner")):Leg;
 if(W.bDriving)W.StopDriving();
 if(W.Area!=Want){if(Want==TEXT("diner"))W.PlaceTruck(Want);W.Enter(Want);return false;}
 if(!M->Web->IsLoaded())return false;
 const FVector Spot=S47OpenLand::FromRoad(Leg,X,Z),Target=S47OpenLand::FromRoad(Leg,LX,LZ);
 AS47Walker& P=*M->Player;
 P.bHeadMotion=false;P.Place(Spot.X,Spot.Z,0);P.SettleOnFloor();
 double TY=P.FloorY;if(P.Floor){const double Fl=P.Floor(Target.X,Target.Z);if(FMath::IsFinite(Fl))TY=Fl;}
 // SCHOOL-STAGE7-20261122: Player.floor is the land, and inside the school's ground cut that lies 2.8 m under the apron laid over it
 // (S47SchoolYardPlay.cpp, SCHOOLYARD-APRON-20261122): stage 5's look at the yard by the south wall went down into the concrete. The floor
 // laid over the land there is what the eye meets, as the yard's things stand on it (only up, at most 6 m).
 {const double Laid=AS47Props::FloorAt(Target.X,Target.Z,TY);if(FMath::IsFinite(Laid)&&Laid>TY+.05&&Laid<TY+6.)TY=Laid;}
 const double DX=LX-X,DZ=LZ-Z,DY=TY+LY-(P.FloorY+P.Eye);
 P.Yaw=S47OpenLand::Turned(TEXT("road"),Leg,FMath::Atan2(-DX,-DZ));P.Pitch=FMath::Clamp(FMath::Atan2(DY,FVector2D(DX,DZ).Size()),-1.3,1.3);
 return true;
}
void FS47SchoolYardTest::LookAt(const FVector& T)
{
 if(!M||!M->Player)return;
 const FVector Eye(M->Player->Pos.X,M->Player->FloorY+M->Player->Eye,M->Player->Pos.Z);
 const FVector D=T-Eye;
 M->Player->Yaw=FMath::Atan2(-D.X,-D.Z);M->Player->Pitch=FMath::Clamp(FMath::Atan2(D.Y,FVector2D(D.X,D.Z).Size()),-1.2,1.2);
}
void FS47SchoolYardTest::Lamp(bool bOn)
{
 if(M&&M->Night&&M->Night->Flashlight){M->Night->Flashlight->bHave=true;M->Night->Flashlight->bOn=bOn;}
}
void FS47SchoolYardTest::KeepLampLit()
{
 // SCHOOL-STAGE7-20261122 (the d179 test: «The flashlight goes hot in your hand and dies» six seconds into the visit, the night's gear roll
 // near something, S47Outfit): Lamp(true) put bOn back on a dead cell, so the small ones' pictures were to be «under the lit lamp» with no
 // light in it. A fresh cell, as a player swaps in a spare, once said.
 FS47Flashlight* L=M&&M->Night?M->Night->Flashlight.Get():nullptr;
 if(!L)return;
 if(L->Dead())
 {
  L->Refill();
  if(!bLampRefilled)UE_LOG(LogTemp,Display,TEXT("S47: school yard test: the lamp's cell gave out near the visit (the gear's roll); a fresh one put in, so that the pictures are under a lit lamp"));
  bLampRefilled=true;
 }
 L->bHave=true;L->bOn=true;
}
void FS47SchoolYardTest::Step(double Dt)
{
 (void)Dt;
 if(!bEnabled||bDone)return;
 const double Now=FPlatformTime::Seconds();
 if(Started==0)
 {
  Started=Now;FString User;FParse::Value(FCommandLine::Get(),TEXT("UserDir="),User);
  Root=FPaths::ProjectSavedDir()/TEXT("SchoolYardTest");IFileManager::Get().MakeDirectory(*Root,true);
  if(!User.StartsWith(TEXT("/tmp/"))){Finish(false,TEXT("explicit temporary UserDir required"));return;}
  for(const TCHAR* Name:{TEXT("01-prints-by-day.png"),TEXT("02-chalk-drawings.png"),TEXT("03-swing-by-itself.png"),TEXT("04-bell-clapper.png"),TEXT("05-small-ones-in-the-yard.png"),TEXT("06-small-one-close-lit.png")})
   if(IFileManager::Get().FileExists(*(Root/Name))){Finish(false,TEXT("fresh school yard profile required"));return;}
 }
 if(Now-Started>540){Finish(false,TEXT("bounded school yard test timed out at stage ")+FString::FromInt(Stage));return;}
 if(!M||!M->Flow||!M->Freeform||!M->Freeform->Active()||!M->Freeform->Happenings||!M->World||!M->Web||!M->Web->IsLoaded()||!M->Player||M->Flow->bStarting||S47Startup::Blocking())return;
 auto& F=*M->Freeform;auto& H=*F.Happenings;
 {
  const FString P=FS47SchoolYard::PhaseName(H.SchoolYard().Phase());
  if(P!=LastPhase)
  {
   LastPhase=P;Phases.Add(P);
   UE_LOG(LogTemp,Display,TEXT("S47: school yard test phase %s at %.1f s, night %d %02d:%02d"),*P,Now-Started,FS47FreeformSession::NightOf(F.Clock()),int32(FMath::Fmod(F.Clock(),86400.)/3600.),int32(FMath::Fmod(F.Clock(),3600.)/60.));
  }
 }
 FS47FarmSite* Site=F.FarmSite.Get();
 const double DayStart=(Night-1)*86400.;
 double Sx=0,Sz=0,Cx=0,Cz=0,Bx=0,Bz=0,Rx=0,Rz=0,Lx=0,Lz=0;
 const bool bSwing=H.SchoolYardPoint(0,Sx,Sz),bChalk=H.SchoolYardPoint(1,Cx,Cz),bLamp=H.SchoolYardPoint(2,Lx,Lz),bBell=H.SchoolYardPoint(3,Bx,Bz),bPrints=H.SchoolYardPoint(4,Rx,Rz);
 const FString D=FString::Printf(TEXT("_d%d"),Night);
 const bool bYard=FS47SchoolYard::HasYard(H.SchoolYardPlace());
 if(Stage==0)
 {
  if(Now-Started<3)return;
  if(!Check(M->IsFreeform(),TEXT("a Freeform run")))return;
  if(!Check(FS47SchoolYard::Enabled(),TEXT("s47.scen.SchoolYard is on")))return;
  F.TestLiveRules();
  if(F.Director)F.Director->TestHush(true); // the authored sequence alone
  H.DevSchoolYard(Place.IsEmpty()?FString(TEXT("school")):Place,true);
  const double Target=DayStart+10*3600.; // ten in the morning of the night's day
  if(!Check(Target>F.Clock()&&F.TestAdvance(Target-F.Clock())&&FS47FreeformSession::NightOf(F.Clock())==Night,FString::Printf(TEXT("the clock moved to the day of night %d at 10:00"),Night)))return;
  if(!Check(H.SchoolYardPoint(1,Cx,Cz)&&H.SchoolYardPoint(4,Rx,Rz),TEXT("the scenario's place has its ground: ")+H.SchoolYardPlace()))return;
  UE_LOG(LogTemp,Display,TEXT("S47: school yard test: night %d, place %s, chalk at %.0f %.0f, prints at %.0f %.0f, swing %s"),Night,*H.SchoolYardPlace(),Cx,Cz,Rx,Rz,bSwing?TEXT("there"):TEXT("none here"));
  Stage=1;At=Now;return;
 }
 if(Stage==1)
 {
  // By day: the prints in the sand, close, looking down at them.
  if(!bPrints){Finish(false,TEXT("no place for the prints"));return;}
  // (the sight to the sand can be shut by the fence or the wall on one side: it tries another side every four seconds)
  static const double Side[6][2]={{2.2,1.6},{-2.2,-1.6},{2.2,-1.6},{-2.2,1.6},{0.,3.},{0.,-3.}};
  const int32 Try=FMath::Min(5,int32((Now-At)/4.));
  if(!StandAt(Rx+Side[Try][0],Rz+Side[Try][1],Rx,Rz,0.)){if(Now-At>30)Finish(false,TEXT("could not stand in the yard"));return;}
  Lamp(false);
  if(!F.HasFinding(FString::Printf(TEXT("school_yard_prints%s"),*D))){if(Now-At>26)Finish(false,TEXT("the prints in the sand were not found by day within 25 s (six sides tried)"));return;}
  if(Now-At<3.||++LitFrames<6)return;
  LitFrames=0;
  Shot(TEXT("01-prints-by-day"));
  Check(H.SchoolYard().Phase()==FS47SchoolYard::EPhase::Signs,TEXT("by day the prints stand and are found (phase signs)"));
  // Requests are read back at the end of the frame. Hold the morning until it has been drawn.
  Stage=10;return;
 }
 if(Stage==10)
 {
  if(FScreenshotRequest::IsScreenshotRequested())return;
  const double Target=DayStart+21*3600.+40*60.;
  if(!Check(Target>F.Clock()&&F.TestAdvance(Target-F.Clock()),TEXT("the clock moved to 21:40")))return;
  Stage=2;At=Now;return;
 }
 if(Stage==2)
 {
  // Start outside the swing stop radius, on the playground side of the wall.
  // The old opening position intersected the school. Let the camera settle after each move.
  if(!bChalk){Finish(false,TEXT("no place for the drawings"));return;}
  static const double CSide[6][2]={{6.5,4.8},{5.7,3.8},{5.,5.6},{-5.,-5.6},{0.,7.},{7.,0.}};
  const int32 CTry=FMath::Min(5,int32((Now-At)/4.));
  if(CTry!=LitId){LitId=CTry;LitFrames=0;}
  if(!StandAt(Cx+CSide[CTry][0],Cz+CSide[CTry][1],Cx,Cz,0.)){if(Now-At>30)Finish(false,TEXT("could not stand by the drawings"));return;}
  // SCHOOLYARD-APRON-20261122: StandAt aims at the land (Player.floor), and under the drawings the land is the school's ground cut, 2.8 m
  // under the apron they lie on: look at them where the game draws them (as a player does), not 23 degrees under them.
  {FVector ChalkW;if(H.SchoolYardWorldAt(1,ChalkW))LookAt(ChalkW);}
  Lamp(false);
  if(!F.HasFinding(FString::Printf(TEXT("school_yard_chalk%s"),*D))){if(Now-At>26)Finish(false,TEXT("the chalk drawings were not found by 21:40 (six sides tried)"));return;}
  if(Now-At<3.||++LitFrames<8)return;
  LitId=INDEX_NONE;LitFrames=0;
  if(FParse::Param(FCommandLine::Get(),TEXT("S47SchoolChalkAudit")))
  {
   TArray<FS47Happenings::FPhotoSubject> Subjects;
   H.PhotoSubjects(Subjects);
   int32 Cards=0;
   for(const auto& Subject:Subjects)if(Subject.Kind==TEXT("sy_chalk"))
   {
    for(const UPrimitiveComponent* Part:Subject.Parts)
    {
     auto* Mid=Cast<UMaterialInstanceDynamic>(Part->GetMaterial(0));
     UTexture* Map=nullptr;
     const FString Pkg=FString::Printf(TEXT("/Game/CodexArt/Chalk/T_Chalk_%d"),Cards+1);
     if(!Mid||!Mid->GetTextureParameterValue(FMaterialParameterInfo(TEXT("Map")),Map)||!Map||
        Map->GetOutermost()->GetName()!=Pkg)
     {Finish(false,TEXT("unexpected chalk card texture"));return;}
     ++Cards;
     UE_LOG(LogTemp,Display,TEXT("S47: school chalk card %d %s at %s"),Cards,*Pkg,*Part->GetComponentLocation().ToCompactString());
    }
   }
   if(Cards!=4){Finish(false,TEXT("expected four visible chalk cards"));return;}
  }
  Shot(TEXT("02-chalk-drawings"));
  Check(F.HasFinding(FString::Printf(TEXT("school_yard_chalk%s"),*D))&&H.SchoolYard().Runs()<=1,TEXT("the chalk drawings stand on the asphalt, found close (record kept), and the swing has not been cut"));
  Stage=bYard&&bSwing?3:5;At=Now;return;
 }
 if(Stage==3)
 {
  // The swing in the middle of the three, moving in no wind: from the side, 12 m off, the lamp off, the seat in the middle of the picture.
  if(!StandAt(Sx+.5,Sz+12.,Sx,Sz,1.0)){if(Now-At>30)Finish(false,TEXT("could not stand off the swing"));return;}
  Lamp(false);
  const double Late=DayStart+21*3600.+50*60.;
  if(F.Clock()<Late)F.TestAdvance(Late-F.Clock());
  if(H.SchoolYard().Runs()<1){if(Now-At>40)Finish(false,TEXT("the swing did not begin to move"));return;}
  if(!bShotSwing&&Now-At>9){Shot(TEXT("03-swing-by-itself"));bShotSwing=true;}
  if(!bShotSwing||FScreenshotRequest::IsScreenshotRequested())return;
  if(!Check(F.HasFinding(FString::Printf(TEXT("school_yard_swing%s"),*D)),TEXT("the swing seen going with nobody on it is in the notebook")))return;
  Stage=4;At=Now;return;
 }
 if(Stage==4)
 {
  // The bell: close to the post, the clapper struck, three at a time.
  const double Late=DayStart+22*3600.+10*60.;
  if(F.Clock()<Late)F.TestAdvance(Late-F.Clock());
  if(!bBell){Finish(false,TEXT("no place for the bell"));return;}
  if(!StandAt(Bx-4.,Bz+3.,Bx,Bz,2.1)){if(Now-At>30)Finish(false,TEXT("could not stand by the bell"));return;}
  if(H.SchoolYard().Bells()<1){if(Now-At>60)Finish(false,TEXT("the bell's clapper did not strike"));return;}
  if(!bShotBell){Shot(TEXT("04-bell-clapper"));bShotBell=true;return;}
  if(FScreenshotRequest::IsScreenshotRequested()||(H.SchoolYard().Bells()<2&&Now-At<40))return;
  if(!Check(F.HasFinding(FString::Printf(TEXT("school_yard_bell%s"),*D)),TEXT("the bell's taps heard near are in the notebook")))return;
  Stage=5;At=Now;return;
 }
 if(Stage==5)
 {
  if(FParse::Param(FCommandLine::Get(),TEXT("S47SchoolYardSignsOnly")))
  {
   if(FScreenshotRequest::IsScreenshotRequested())return;
   if(Checks!=9){Finish(false,TEXT("the signs route requires the school swing and bell"));return;}
   for(const TCHAR* Name:{TEXT("01-prints-by-day.png"),TEXT("02-chalk-drawings.png"),TEXT("03-swing-by-itself.png"),TEXT("04-bell-clapper.png")})
    if(IFileManager::Get().FileSize(*(Root/Name))<=0){Finish(false,TEXT("missing signs picture"));return;}
   Finish(true,TEXT("prints, chalk, swing and bell only. Visit and danger checks omitted."));return;
  }
  // The visit: after 22:30, on foot in the yard, the lamp on, until the small ones come out of cover.
  const double Target=DayStart+22*3600.+40*60.;
  if(F.Clock()<Target&&!F.TestAdvance(Target-F.Clock())){Finish(false,TEXT("the clock would not move to 22:40"));return;}
  if(!bChalk){Finish(false,TEXT("no place to stand for the visit"));return;}
  // Twelve steps off the drawings, toward the playground, looking at the yard's middle.
  if(!StandAt(Cx-9.,Cz+5.,Cx-1.,Cz-2.,1.0)){if(Now-At>30)Finish(false,TEXT("could not stand in the yard for the visit"));return;}
  Lamp(true);
  if(M->Night&&M->Night->Flashlight)M->Night->Flashlight->Refill();
  Stage=6;At=Now;return;
 }
 if(Stage==6)
 {
  // The marks and the planned visit, then the small ones (two to four) out of cover.
  KeepLampLit();
  if(H.SchoolYard().ArmedOn()!=Night){if(Now-At>40)Finish(false,TEXT("the marks were not laid for the visit within 40 s (not out of doors, on foot, near, the ground free?)"));return;}
  if(!Site||!Site->PlanBegun()){if(Now-At>200)Finish(false,TEXT("the planned visit did not begin within 200 s"));return;}
  Stage=7;At=Now;return;
 }
 if(Stage==7)
 {
  // Screenshot requests share one viewport slot. Keep the lamp on until the
  // preceding frame has been captured, including when the first sight is close.
  KeepLampLit();
  if(FScreenshotRequest::IsScreenshotRequested())return;
  if(bShotNear){Lamp(false);At=Now;Stage=8;return;}
  auto G=M->Night?M->Night->Glimpses:TSharedPtr<FS47Glimpses>();
  if(!G){Finish(false,TEXT("no glimpses"));return;}
  // SCHOOL-STAGE7-20261122 (the d179 test: «the visit ended (1) and the small ones were never in view», three of them out, two staring at the
  // player from 10.2 and 16.6 m, the visit's own «seen 1»): FView::Distance is how far a body has walked (FS47RoswellBrain::DistanceTravelled),
  // not how far it is from the player. The «nearest» was the one that had walked least, and one standing still (their freeze) never came to the
  // 7 m the picture asked for; and «never in view» was only the last frame, with them gone. The distance is the player's own on the ground now
  // (as FS47Happenings::AwayFrom); the player looks at the nearest drawn one, or turns to the nearest of them when none is drawn yet (as one
  // turns to steps in the dark); the pictures still want it drawn and within 8 to 25 m, under a lamp that is lit.
  const FVector Me=M->Player->Pos;
  const auto Away=[&Me](const FS47RoswellGroup::FView& V){return FVector2D::Distance(FVector2D(V.Pos.X,V.Pos.Z),FVector2D(Me.X,Me.Z));};
  const TArray<FS47RoswellGroup::FView> Views=G->Individuals();
  const FS47RoswellGroup::FView* Nearest=nullptr;const FS47RoswellGroup::FView* Drawn=nullptr;
  double NearM=1e9,DrawnM=1e9;
  for(const FS47RoswellGroup::FView& V:Views)
  {
   const double Dm=Away(V);
   if(Dm<NearM){NearM=Dm;Nearest=&V;}
   if(V.bRendered&&Dm<DrawnM){DrawnM=Dm;Drawn=&V;}
  }
  if(Nearest)NearestOutM=FMath::Min(NearestOutM,NearM);
  if(Drawn){bSawSmall=true;NearestM=FMath::Min(NearestM,DrawnM);}
  if(const FS47RoswellGroup::FView* Look=Drawn?Drawn:Nearest)LookAt(Look->Pos+FVector(0,.6,0));
  // where they are, every five seconds while out (a failed visit says whether they were behind the school's walls or only off the screen)
  if(Nearest&&Now-ViewsSaid>5)
  {
   ViewsSaid=Now;
   UE_LOG(LogTemp,Display,TEXT("S47: school yard test: %d out, the nearest %.1f m off at %s (%s, state %d, walked %.1f m), the nearest drawn %s"),Views.Num(),NearM,*Nearest->Pos.ToCompactString(),
    Nearest->bRendered?TEXT("drawn"):TEXT("not drawn"),int32(Nearest->State),Nearest->Distance,Drawn?*FString::Printf(TEXT("%.1f m"),DrawnM):TEXT("none"));
  }
  if(Site&&Site->PlanEnded()>0)
  {
   // Over before the near picture: stage 9 rejects an incomplete pair after the dark interval; without it, what was seen and how near.
   if(bShotFar){Lamp(false);At=Now;Stage=8;return;}
   const FString Drew=bSawSmall?FString::Printf(TEXT("one drawn on screen at %.1f m at the nearest"),NearestM):FString(TEXT("none ever drawn on screen"));
   Finish(false,FString::Printf(TEXT("the visit ended (%d) before a picture of the small ones within %.0f to %.0f m: %s, the nearest of them %.1f m off"),Site->PlanEnded(),FS47SchoolYard::SmallMinM,FS47SchoolYard::SmallMaxM,*Drew,NearestOutM));
   return;
  }
  if(!Drawn){LitFrames=0;if(Now-At>150)Finish(false,FString::Printf(TEXT("no small one drawn on screen within 150 s of the visit's beginning (%d out, the nearest %.1f m off)"),Views.Num(),NearestOutM));return;}
  const FS47Flashlight* L=M->Night?M->Night->Flashlight.Get():nullptr;
  const bool bLit=L&&L->bOn&&!L->Dead()&&L->Intensity()>=32.&&L->Light()&&L->Light()->IsVisible()&&L->Light()->Intensity>0;
  if(!bLit){LitFrames=0;if(Now-At>150)Finish(false,TEXT("no stable light on the visitor"));return;}
  // The full lamp reads 64. Wait through a dip or an actual cut without changing the flicker.
  // Let the view and beam settle on the same rendered body before each shot.
  if(LitId!=Drawn->Id){LitId=Drawn->Id;LitFrames=0;}
  ++LitFrames;
  if(!bShotFar&&LitFrames>=10&&DrawnM<=FS47SchoolYard::SmallMaxM&&DrawnM>=FS47SchoolYard::SmallMinM)
  {
   if(Views.Num()!=H.SchoolYardGroup()||Views.Num()!=FS47SchoolYard::GroupFor(F.Seed(),Night))
   {Finish(false,TEXT("the active group does not match the visit"));return;}
   TSet<int32> Ids;
   for(const auto& V:Views)
   {
    if(V.Id<=0||Ids.Contains(V.Id)){Finish(false,TEXT("invalid visit identity"));return;}
    Ids.Add(V.Id);
    UE_LOG(LogTemp,Display,TEXT("S47: school yard present id %d"),V.Id);
   }
   LitFrames=0;
   Shot(TEXT("05-small-ones-in-the-yard"));bShotFar=true;FarShotM=DrawnM;
   Check(Drawn->bRendered&&bLit,FString::Printf(TEXT("the small ones are plain in the yard: %d out, the nearest drawn %.1f m off, under the lit lamp (%.0f to %.0f m wanted)"),Views.Num(),DrawnM,FS47SchoolYard::SmallMinM,FS47SchoolYard::SmallMaxM));
   return;
  }
  if(bShotFar&&!bShotNear&&LitFrames>=18&&DrawnM<=14.)
  {
   Shot(TEXT("06-small-one-close-lit"));bShotNear=true;NearShotM=DrawnM;return;
  }
  if(bShotFar&&Now-At>60)
  {
   Lamp(false);At=Now;Stage=8;return;
  }
  if(Now-At>150)Finish(false,FString::Printf(TEXT("the small ones did not come within %.0f m while the lamp was on them (the nearest drawn %.1f m off)"),FS47SchoolYard::SmallMaxM,NearestM));
  return;
 }
 if(Stage==8)
 {
  // Lamp off, standing still: they go by, or search; wait for the visit's end.
  if(!Site||Site->PlanEnded()==0){if(Now-At>120&&!(F.Taken&&F.Taken->Busy()))Finish(false,TEXT("the visit did not end within 120 s of standing still in the dark"));if(!(F.Taken&&F.Taken->Busy()))return;}
  Stage=9;At=Now;return;
 }
 if(Stage==9)
 {
  if(Now-At<1.2)return;
  const auto Saved=[this](const TCHAR* Name){return IFileManager::Get().FileSize(*(Root/Name))>0;};
  if(!Check(bShotFar&&Saved(TEXT("05-small-ones-in-the-yard.png"))&&
    bShotNear&&NearShotM>0.&&NearShotM<=14.&&Saved(TEXT("06-small-one-close-lit.png")),
    TEXT("the yard and close pictures were saved in distinct frames")))return;
  if(!Check(H.SchoolYardGroup()==FS47SchoolYard::GroupFor(F.Seed(),Night),FString::Printf(TEXT("a group came: %d (wanted %d)"),H.SchoolYardGroup(),FS47SchoolYard::GroupFor(F.Seed(),Night))))return;
  if(!Check(H.DangersMet()<=1,FString::Printf(TEXT("no more than the night's one danger came of it (%d met)"),H.DangersMet())))return;
  if(!Check(Phases.Contains(TEXT("signs"))&&Phases.Contains(TEXT("marks")),TEXT("the phases came: ")+FString::Join(Phases,TEXT(" > "))))return;
  Finish(true,TEXT("the schoolyard's phases, its pictures and its visit checked"));
 }
}
