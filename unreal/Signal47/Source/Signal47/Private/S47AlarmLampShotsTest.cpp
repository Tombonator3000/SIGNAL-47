#include "S47FreeformTest.h"
#include "S47ArrayAlarmLamp.h"
#include "S47Main.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47FreeformWorld.h"
#include "S47Flow.h"
#include "S47Startup.h"
#include "S47Three.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "Misc/Paths.h"

// ALARM-LAMP-20261124, -S47AlarmLampShots: the array alarm's pilot lamp on the side of the ARRAY PC's monitor, checked against the
// monitor as it stands (FS47FreeformWorld::AlarmLampCheck: the plate on the side face a line trace finds, the lens outside the screen's
// rectangle, the red box really gone; a wrong one fails the run after the pictures) and shot for a look: off, lit (s47.look.ArrayAlarmLampTest 2, the look only: no alarm rings, no
// tone) and the old red box lit (s47.look.ArrayAlarmLamp 0, checked to stand where it stood), each from five places: standing at the
// ARRAY seat, close by, from the RECEIVER seat's side (the bracket, the screws, the cable), from the corridor door and from the
// service yard door. Pictures in Saved/FreeformTest (the full path is in the log, "S47 alarm lamp shot dir"): alarm-lamp-<off|on|old>-
// <seat|close|side|door-south|door-east>.png. Both switches are put back and the game quits after the last picture.
//   -S47Freeform -S47Relaunched -S47AlarmLampShots -UserDir=/tmp/<isolated dir> -unattended
void FS47FreeformTest::StepAlarmLampShots(double Dt)
{
 Age+=FMath::Min(Dt,.2);if(Hold>0){Hold-=Dt;return;}
 if(Age>150){Finish(false,FString::Printf(TEXT("alarm lamp shots exceeded the time bound at stage %d"),Stage));return;}
 if(!M||!M->Flow||M->Flow->bStarting||S47Startup::Blocking()||!M->Freeform||!M->Freeform->Active()||!M->Freeform->Field||!M->Web||!M->Web->IsLoaded()||!M->Player||!M->UI||!M->World)return;
 auto& F=*M->Freeform;FS47FreeformWorld& W=*F.Field;
 static IConsoleVariable* const Lamp=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.look.ArrayAlarmLamp"));
 static IConsoleVariable* const Lit=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.look.ArrayAlarmLampTest"));
 static const TCHAR* const Modes[]={TEXT("off"),TEXT("on"),TEXT("old")};
 static const TCHAR* const Views[]={TEXT("seat"),TEXT("close"),TEXT("side"),TEXT("door-south"),TEXT("door-east")};
 constexpr int32 ViewCount=int32(UE_ARRAY_COUNT(Views)),ShotCount=ViewCount*int32(UE_ARRAY_COUNT(Modes));
 auto Report=[](const TArray<FString>& Lines){bool Good=true;for(const FString& L:Lines){UE_LOG(LogTemp,Display,TEXT("S47 alarm lamp check: %s"),*L);Good&=!L.StartsWith(TEXT("FAIL"));}return Good;};
 if(Stage==0)
 {
  if(Age<4)return;M->UI->Close(true);if(F.Director)F.Director->Stop();
  if(!Check(Lamp&&Lit,TEXT("the lamp's switches exist")))return;
  Lamp->Set(1,ECVF_SetByCode);Lit->Set(0,ECVF_SetByCode);
  UE_LOG(LogTemp,Display,TEXT("S47 alarm lamp shot dir: %s"),*FPaths::ConvertRelativePathToFull(Root));
  Go(1,1.);return;
 }
 if(Stage==1)
 {
  TArray<FString> Lines;bool Good=W.AlarmLampCheck(true,Lines);Good&=Report(Lines);
  if(!Check(!W.AlarmLampAt().IsNearlyZero(),TEXT("the pilot lamp was made")))return;
  // a wrong placement is told at the end, after the pictures that show it (ServiceTrial is this run's count of failed looks)
  ServiceTrial=Good?0:1;
  Go(10,.2);return;
 }
 if(Stage>=10&&Stage<10+ShotCount*2)
 {
  const int32 Index=(Stage-10)/2,Mode=Index/ViewCount,View=Index%ViewCount;
  const FVector L=W.AlarmLampAt(),Crt=S47Three::ToThree(M->Web->PropLocation(TEXT("crtLeft")));
  // where to stand (x, z) and what to look at: the lamp, or for the old look the red box 36 cm over the PC's middle
  const FVector Target=Mode==2?Crt+FVector(0,.36,0):L;
  const FVector2D Stand=View==0?FVector2D(Crt.X-.08,Crt.Z+1.05):View==1?FVector2D(L.X+.30,L.Z+.55):View==2?FVector2D(L.X+.90,L.Z+.25):View==3?FVector2D(-2.4,3.9):FVector2D(5.4,1.6);
  auto Aim=[this,&Stand,&Target]
  {
   M->Player->Place(Stand.X,Stand.Y,0);
   const double Dx=Target.X-M->Player->Pos.X,Dz=Target.Z-M->Player->Pos.Z;
   M->Player->Yaw=FMath::Atan2(-Dx,-Dz);
   M->Player->Pitch=FMath::Clamp(FMath::Atan2(Target.Y-(M->Player->FloorY+M->Player->Eye),FMath::Sqrt(Dx*Dx+Dz*Dz)),-1.2,1.2);
  };
  if((Stage-10)%2==0)
  {
   M->UI->Close(true);
   Lamp->Set(Mode==2?0:1,ECVF_SetByCode);Lit->Set(Mode==0?0:2,ECVF_SetByCode);
   Aim();Go(Stage+1,View==0?1.6:1.);return;
  }
  if(Mode==2&&View==0)
  {
   TArray<FString> Lines;bool Good=W.AlarmLampCheck(false,Lines);Good&=Report(Lines);
   if(!Good)++ServiceTrial;
  }
  Aim();M->UI->ClearToasts();
  const FString Name=FString::Printf(TEXT("alarm-lamp-%s-%s"),Modes[Mode],Views[View]);
  UE_LOG(LogTemp,Display,TEXT("S47 alarm lamp shot: %s from (%.2f %.2f) at (%.3f %.3f %.3f) -> %s/%s.png"),*Name,Stand.X,Stand.Y,Target.X,Target.Y,Target.Z,*FPaths::ConvertRelativePathToFull(Root),*Name);
  Shot(Name);Go(Stage+1,.8);return; // the picture is written on the next frame
 }
 Lamp->Set(1,ECVF_SetByCode);Lit->Set(0,ECVF_SetByCode);
 if(Check(ServiceTrial==0,TEXT("the pilot lamp stands on the ARRAY monitor's side and s47.look.ArrayAlarmLamp 0 gives the red box where it stood (the S47 alarm lamp check lines)")))
  Finish(true,FString::Printf(TEXT("alarm lamp: checked against the monitor and shot, %d pictures."),ShotCount));
 FPlatformMisc::RequestExit(false);
}
