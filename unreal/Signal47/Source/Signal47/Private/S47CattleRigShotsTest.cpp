#include "S47FreeformTest.h"
#include "S47Main.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47Flow.h"
#include "S47Happenings.h"
#include "S47OpenLand.h"
#include "S47PhotoLoop.h"
#include "S47Places.h"
#include "S47Startup.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "HAL/IConsoleManager.h"
#include "Misc/Paths.h"

// PLAY-1126-08, -S47CattleRigShots: the drive-out's rig (S47DriveOut.cpp) called in at 23:30 with its gate 40 m east of the Baca
// windmill, walked up to and shot as a player would see it, with s47.events.CattleRig2 1 and then 0:
//   cattlerig-new-140m-turned  at 140 m with the back to it for two seconds: it must not have begun (the check), then turned to it
//   cattlerig-new-140m         the moment after it is seen: it has begun backing (the check), the reverse lamps lit
//   cattlerig-new-side-25m     from its left at 25 m in the first pull
//   cattlerig-new-cab-5m       the driver at the wheel through the side window, in the stop between the pulls
//   cattlerig-new-gate-14m     from behind the gate into the reverse lamps, in the second pull
//   cattlerig-new-backed-30m   backed up to the gate, from the front left quarter
//   cattlerig-old-side-30m     s47.events.CattleRig2 0: the drawn rig, for comparison
// in Saved/FreeformTest ("S47 cattle rig shot" lines name each file). The game quits after the last picture.
//   -S47Freeform -S47Relaunched -S47CattleRigShots -UserDir=/tmp/<isolated dir> -unattended
void FS47FreeformTest::StepCattleRigShots(double Dt)
{
 Age+=FMath::Min(Dt,.2);if(Hold>0){Hold-=Dt;return;}
 if(Age>360){Finish(false,FString::Printf(TEXT("cattle rig shots exceeded the time bound at stage %d"),Stage));return;}
 if(!M||!M->Flow||M->Flow->bStarting||S47Startup::Blocking()||!M->Freeform||!M->Freeform->Active()||!M->Web||!M->Web->IsLoaded()||!M->Player||!M->UI||!M->World||!M->Freeform->Places||!M->Freeform->Happenings)return;
 auto& F=*M->Freeform;US47World& W=*M->World;FS47Happenings& H=*F.Happenings;
 static IConsoleVariable* const Rig2=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.events.CattleRig2"));
 static double Gx=0,Gz=0;
 static bool bStage2Placed=false;
 auto ToHour=[&](double Hour){const double Want=FMath::Fmod(Hour*3600.,86400.),Now=FMath::Fmod(F.Clock(),86400.);F.TestAdvance(FMath::Fmod(Want-Now+86400.,86400.));};
 // the rig in road terms: its foot, its nose's way (from the gate) and its left (the driver's side)
 FVector RigAt;double Yaw=0,RigAge=-1;bool bNew=false;
 const bool bRig=H.DevDriveOutRig(RigAt,Yaw,RigAge,bNew);
 const double Off=S47PhotoLoop::RestM+(bNew?S47PhotoLoop::BackOffsetFor(RigAge<0?0.:RigAge,S47PhotoLoop::Rig2BackS,S47PhotoLoop::Rig2BackM):S47PhotoLoop::BackOffset(RigAge<0?0.:RigAge));
 const FVector2D Nose(FMath::Sin(Yaw),FMath::Cos(Yaw)),Left(FMath::Cos(Yaw),-FMath::Sin(Yaw)),Foot=FVector2D(Gx,Gz)+Nose*Off;
 // stand at road From and look at road To, Up metres over the ground there (bAway: the back to it)
 auto Stand=[&](const FVector2D& From,const FVector2D& To,double Up,bool bAway)
 {
  if(W.bDriving)W.StopDriving();
  const FString Leg=S47OpenLand::LegFor(TEXT("road"),From.X,From.Y);
  const FString Want=Leg==TEXT("road")?FString(TEXT("diner")):Leg;
  if(W.Area!=Want){if(Want==TEXT("diner"))W.PlaceTruck(Want);W.Enter(Want);}
  const FVector Spot=S47OpenLand::FromRoad(Leg,From.X,From.Y);
  AS47Walker& P=*M->Player;
  P.bHeadMotion=false;P.Place(Spot.X,Spot.Z,0);P.SettleOnFloor();
  const double DX=To.X-From.X,DZ=To.Y-From.Y;
  P.Yaw=S47OpenLand::Turned(TEXT("road"),Leg,FMath::Atan2(-DX,-DZ)+(bAway?UE_DOUBLE_PI:0.));
  P.Pitch=bAway?0.:FMath::Clamp(FMath::Atan2(Up-P.Eye,FVector2D(DX,DZ).Size()),-1.2,1.2);P.Fov=bAway?70.:FVector2D(DX,DZ).Size()<8?75.:60.;
 };
 auto Take=[&](const TCHAR* Name)
 {
  M->UI->ClearToasts();
  UE_LOG(LogTemp,Display,TEXT("S47 cattle rig shot: %s at rig age %.1f s (%s rig) -> %s/%s.png"),Name,RigAge,bNew?TEXT("new"):TEXT("old"),*FPaths::ConvertRelativePathToFull(Root),Name);
  Shot(Name);
 };
 if(Stage==0)
 {
  if(Age<4)return;M->UI->Close(true);if(F.Director){F.Director->Stop();F.Director->TestHush(true);}F.TestEndFirstShift();F.TestLiveRules();
  bStage2Placed=false;
  if(!Check(Rig2!=nullptr,TEXT("s47.events.CattleRig2 exists")))return;
  double Mx=0,Mz=0;if(!Check(F.Places->Spot(TEXT("windmill"),Mx,Mz),TEXT("the Baca windmill has its place")))return;
  Gx=Mx+40;Gz=Mz;
  Rig2->Set(1,ECVF_SetByCode);ToHour(23.5);
  // somewhere else first (the rig must not see the player before the call)
  Stand(FVector2D(Gx+600,Gz),FVector2D(Gx+700,Gz),1.5,false);
  Go(1,3.);return;
 }
 if(Stage==1)
 {
  FString Why;if(!Check(H.DevDriveOut(Gx,Gz,Why),TEXT("the drive-out's call is heard and its circle given: ")+Why))return;
  Go(2,1.);return;
 }
 if(Stage==2)
 {
  // 140 m out on its left, the back to it: it is drawn and waits
  if(!bRig){if(Age>60){Check(false,TEXT("the rig is drawn when the player is near"));return;}if(!bStage2Placed){Stand(FVector2D(Gx,Gz)+FVector2D(140,0),FVector2D(Gx,Gz),1.2,true);bStage2Placed=true;}Go(2,.25);return;}
  Stand(Foot+Left*140.,Foot,1.2,true);Go(3,2.);return;
 }
 if(Stage==3)
 {
  if(!Check(bRig&&bNew,TEXT("the new rig (the pickup and the stock trailer) is drawn")))return;
  // (the wait proves something only if the sight was asked meanwhile: four times a second, so some six times in these two seconds)
  if(!Check(H.DevDriveOutSightAsks()>=4,FString::Printf(TEXT("the rig asked for the player's sight while it waited (%d times)"),H.DevDriveOutSightAsks())))return;
  if(!Check(RigAge<0,FString::Printf(TEXT("140 m off with the back to it, the rig waits (age %.1f)"),RigAge)))return;
  Take(TEXT("cattlerig-new-140m-turned"));Go(4,.6);return;
 }
 if(Stage==4){Stand(Foot+Left*140.,Foot,1.2,false);Go(5,1.2);return;}
 if(Stage==5)
 {
  if(!Check(RigAge>=0,FString::Printf(TEXT("turned to it at 140 m, it begins backing (age %.1f)"),RigAge)))return;
  Take(TEXT("cattlerig-new-140m"));Go(6,.6);return;
 }
 // each view: stand when its age comes, shoot on the next pass (the view is drawn from the new place first)
 struct FView{const TCHAR* Name;double When;int32 Kind;};
 static const FView Views[]={{TEXT("cattlerig-new-side-25m"),8.,0},{TEXT("cattlerig-new-cab-5m"),23.,1},{TEXT("cattlerig-new-gate-14m"),33.,2},{TEXT("cattlerig-new-backed-30m"),52.,3}};
 constexpr int32 ViewN=int32(UE_ARRAY_COUNT(Views));
 if(Stage>=6&&Stage<6+ViewN*2)
 {
  const FView& V=Views[(Stage-6)/2];
  if(RigAge<V.When)return;
  const FVector2D Cab=Foot+Nose*S47PhotoLoop::Rig2PickupZ,Mid=Foot-Nose*2.5,Gate(Gx,Gz);
  switch(V.Kind)
  {
  case 0:Stand(Mid+Left*25.,Mid,1.2,false);break;
  case 1:Stand(Cab+Left*5.+Nose*.4,Cab+Left*S47PhotoLoop::Rig2SeatX,1.35,false);break;
  case 2:Stand(Gate-Nose*14.,Mid,1.,false);break;
  default:Stand(Foot+Nose*24.+Left*18.,Mid,1.,false);break;
  }
  if((Stage-6)%2==0){Go(Stage+1,.4);return;}
  Take(V.Name);Go(Stage+1,.6);return;
 }
 if(Stage==6+ViewN*2)
 {
  if(!Check(RigAge>=S47PhotoLoop::Rig2BackS,TEXT("the new rig backed all the way to the gate")))return;
  Rig2->Set(0,ECVF_SetByCode);Go(Stage+1,1.);return;
 }
 if(Stage==7+ViewN*2)
 {
  if(!Check(bRig&&!bNew,TEXT("with s47.events.CattleRig2 0 the drawn rig is back")))return;
  const FVector2D Mid=Foot-Nose*2.5;Stand(Mid+Left*30.,Mid,1.2,false);Go(Stage+1,1.);return;
 }
 if(Stage==8+ViewN*2){Take(TEXT("cattlerig-old-side-30m"));Go(Stage+1,.8);return;}
 Rig2->Set(1,ECVF_SetByCode);
 Finish(true,FString::Printf(TEXT("cattle rig: it waited unseen, began when seen, backed to the gate; %d pictures"),ViewN+3));
 FPlatformMisc::RequestExit(false);
}
