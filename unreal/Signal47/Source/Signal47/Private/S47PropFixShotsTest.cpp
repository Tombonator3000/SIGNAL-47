#include "S47FreeformTest.h"
#include "S47Main.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47Flow.h"
#include "S47PropFix.h"
#include "S47Startup.h"
#include "S47Three.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "Misc/Paths.h"

// PROP-FIX-20261124, -S47PropFixShots: Tom's four pictures of 0.9.203 taken again in the control room, each as it stood
// (s47.look.PropFix 0) and with the fix (1): the cabinets on the west wall (the carton, the pail, the radio, the poster and the
// shelf), the tape shelf and the old cabinet, the RECEIVER desk with its printout, the ARRAY desk, and (PROP-FIX-R2-20261125) the
// radio with the calendar over it, straight on from 2 m. After the pictures the prop walk
// (S47PropFix::Walk) writes its lines to the log for both placements: "S47: prop clash", "S47: prop float", "S47: prop cover".
// Pictures in Saved/FreeformTest (the full path is in the log, "S47 prop fix shot dir"): prop-fix-<before|after>-<radio-box|
// records|receiver-desk|array-desk|radio-calendar>.png. The switch is put back to 1 and the game quits after the last picture.
//   -S47Freeform -S47Relaunched -S47PropFixShots -UserDir=/tmp/<isolated dir> -unattended
void FS47FreeformTest::StepPropFixShots(double Dt)
{
 Age+=FMath::Min(Dt,.2);if(Hold>0){Hold-=Dt;return;}
 if(Age>150){Finish(false,FString::Printf(TEXT("prop fix shots exceeded the time bound at stage %d"),Stage));return;}
 if(!M||!M->Flow||M->Flow->bStarting||S47Startup::Blocking()||!M->Freeform||!M->Freeform->Active()||!M->Web||!M->Web->IsLoaded()||!M->Player||!M->UI||!M->World)return;
 auto& F=*M->Freeform;
 static IConsoleVariable* const Fix=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.look.PropFix"));
 static const TCHAR* const Modes[]={TEXT("before"),TEXT("after")};
 static const TCHAR* const Views[]={TEXT("radio-box"),TEXT("records"),TEXT("receiver-desk"),TEXT("array-desk"),TEXT("radio-calendar")};
 constexpr int32 ViewCount=int32(UE_ARRAY_COUNT(Views)),ShotCount=ViewCount*int32(UE_ARRAY_COUNT(Modes));
 if(Stage==0)
 {
  if(Age<4)return;M->UI->Close(true);if(F.Director)F.Director->Stop();
  if(!Check(Fix!=nullptr,TEXT("s47.look.PropFix exists")))return;
  Fix->Set(0,ECVF_SetByCode);
  UE_LOG(LogTemp,Display,TEXT("S47 prop fix shot dir: %s"),*FPaths::ConvertRelativePathToFull(Root));
  ServiceTrial=0;Go(10,1.5);return;
 }
 if(Stage>=10&&Stage<10+ShotCount*2)
 {
  const int32 Index=(Stage-10)/2,Mode=Index/ViewCount,View=Index%ViewCount;
  const FVector Crt=S47Three::ToThree(M->Web->PropLocation(TEXT("crtLeft")));
  // where Tom stood (x, z) and what he looked at (three metres)
  const FVector2D Stand=View==0?FVector2D(-4.15,-.55):View==1?FVector2D(-3.4,-.9):View==2?FVector2D(-.35,-2.2):View==3?FVector2D(Crt.X+.9,Crt.Z+1.5):FVector2D(-3.9,-1.35);
  const FVector Target=View==0?FVector(-5.75,1.55,-.55):View==1?FVector(-5.6,1.5,-3.0):View==2?FVector(-.45,.55,-3.5):View==3?Crt+FVector(.9,-.25,.25):FVector(-5.85,1.75,-1.32);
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
   Fix->Set(Mode,ECVF_SetByCode);
   Aim();Go(Stage+1,View==0?2.5:1.);return;
  }
  // the room stands as the switch says before a picture of it is taken (or the log has said what would not move)
  if(!S47PropFix::Settled(M)){Aim();return;}
  if(View==0)
  {
   TArray<FString> Lines;const int32 Found=S47PropFix::Walk(M,Lines);
   UE_LOG(LogTemp,Display,TEXT("S47 prop fix walk %s: %d findings"),Modes[Mode],Found);
   // with the fix, nothing measured on the west wall may still be in another or in the air
   if(Mode==1)for(const FString& L:Lines)if(L.Contains(TEXT("lunch pail"))||L.Contains(TEXT("over node 163")))++ServiceTrial;
  }
  Aim();M->UI->ClearToasts();
  const FString Name=FString::Printf(TEXT("prop-fix-%s-%s"),Modes[Mode],Views[View]);
  UE_LOG(LogTemp,Display,TEXT("S47 prop fix shot: %s from (%.2f %.2f) at (%.3f %.3f %.3f) -> %s/%s.png"),*Name,Stand.X,Stand.Y,Target.X,Target.Y,Target.Z,*FPaths::ConvertRelativePathToFull(Root),*Name);
  Shot(Name);Go(Stage+1,.8);return; // the picture is written on the next frame
 }
 Fix->Set(1,ECVF_SetByCode);
 if(Check(ServiceTrial==0,TEXT("with s47.look.PropFix 1 the walk finds the lunch pail in nothing and nothing over the LISTEN poster (the S47: prop lines)")))
  Finish(true,FString::Printf(TEXT("prop fix: %d pictures, before and after, and the prop walk in the log."),ShotCount));
 FPlatformMisc::RequestExit(false);
}
