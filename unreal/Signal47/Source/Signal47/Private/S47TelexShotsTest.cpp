#include "S47FreeformTest.h"
#include "S47TelexMachine.h"
#include "S47Main.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47Flow.h"
#include "S47Obj.h"
#include "S47Startup.h"
#include "S47Three.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "Misc/Paths.h"

// TELEX-V2-20261124, -S47TelexShots: the control room's telex checked as it stands (S47TelexMachine::WorldCheck: the Story's sheet put
// away, the new machine in the old boxes' place, as many paper pieces as the papers waiting ask for, nothing else of the room inside
// its box; a wrong one fails the run after the pictures) and shot for a look from the operator's approach: 2 m in front of it and
// close at 0.8 m, with nothing waiting, with one paper and with three (s47.look.TelexV2Test, the look only: nothing is queued), and
// the old boxes (s47.look.TelexV2 0) with one paper from both places. Pictures in Saved/FreeformTest (the full path is in the log,
// "S47 telex shot dir"): telex-<v2-0|v2-1|v2-3|old-1>-<approach|close>.png. Both switches are put back and the game quits after the
// last picture.
//   -S47Freeform -S47Relaunched -S47TelexShots -UserDir=/tmp/<isolated dir> -unattended
void FS47FreeformTest::StepTelexShots(double Dt)
{
 Age+=FMath::Min(Dt,.2);if(Hold>0){Hold-=Dt;return;}
 if(Age>120){Finish(false,FString::Printf(TEXT("telex shots exceeded the time bound at stage %d"),Stage));return;}
 if(!M||!M->Flow||M->Flow->bStarting||S47Startup::Blocking()||!M->Freeform||!M->Freeform->Active()||!M->Web||!M->Web->IsLoaded()||!M->Player||!M->UI||!M->World)return;
 auto& F=*M->Freeform;
 static IConsoleVariable* const Look=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.look.TelexV2"));
 static IConsoleVariable* const Papers=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.look.TelexV2Test"));
 struct FMode{const TCHAR* Name;int32 Look,Papers;};
 static const FMode Modes[]={{TEXT("v2-0"),1,0},{TEXT("v2-1"),1,1},{TEXT("v2-3"),1,3},{TEXT("old-1"),0,1}};
 static const TCHAR* const Views[]={TEXT("approach"),TEXT("close")};
 constexpr int32 ViewCount=int32(UE_ARRAY_COUNT(Views)),ShotCount=ViewCount*int32(UE_ARRAY_COUNT(Modes));
 auto Report=[](const TArray<FString>& Lines){bool Good=true;for(const FString& L:Lines){UE_LOG(LogTemp,Display,TEXT("S47 telex check: %s"),*L);Good&=!L.StartsWith(TEXT("FAIL"));}return Good;};
 if(Stage==0)
 {
  if(Age<4)return;M->UI->Close(true);if(F.Director)F.Director->Stop();
  if(!Check(Look&&Papers,TEXT("the telex's switches exist")))return;
  if(!Check(M->Web->Obj(TEXT("room.objs.telex")).IsValid(),TEXT("the control room has its telex")))return;
  Look->Set(1,ECVF_SetByCode);Papers->Set(0,ECVF_SetByCode);ServiceTrial=0;
  UE_LOG(LogTemp,Display,TEXT("S47 telex shot dir: %s"),*FPaths::ConvertRelativePathToFull(Root));
  Go(10,1.);return;
 }
 if(Stage>=10&&Stage<10+ShotCount*2)
 {
  const int32 Index=(Stage-10)/2,Mode=Index/ViewCount,View=Index%ViewCount;
  // the machine's group, the operator in front of it at -z: 2 m off, or 0.8 m; the eye on the tear bar
  const FVector Home=M->Web->Obj(TEXT("room.objs.telex")).WorldPosition();
  const FVector Target=Home+FVector(0,.90,-.03);
  const FVector2D Stand(Home.X,Home.Z-(View==0?2.:.8));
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
   Look->Set(Modes[Mode].Look,ECVF_SetByCode);Papers->Set(Modes[Mode].Papers,ECVF_SetByCode);
   Aim();Go(Stage+1,View==0?1.6:1.);return;
  }
  if(View==0)
  {
   // a wrong look is told at the end, after the pictures that show it (ServiceTrial is this run's count of failed looks)
   TArray<FString> Lines;bool Good=S47TelexMachine::WorldCheck(M->Web.Get(),Modes[Mode].Look!=0,Modes[Mode].Papers,Lines);Good&=Report(Lines);
   if(!Good)++ServiceTrial;
  }
  Aim();M->UI->ClearToasts();
  const FString Name=FString::Printf(TEXT("telex-%s-%s"),Modes[Mode].Name,Views[View]);
  UE_LOG(LogTemp,Display,TEXT("S47 telex shot: %s from (%.2f %.2f) at (%.3f %.3f %.3f) -> %s/%s.png"),*Name,Stand.X,Stand.Y,Target.X,Target.Y,Target.Z,*FPaths::ConvertRelativePathToFull(Root),*Name);
  Shot(Name);Go(Stage+1,.8);return; // the picture is written on the next frame
 }
 Look->Set(1,ECVF_SetByCode);Papers->Set(-1,ECVF_SetByCode);
 if(Check(ServiceTrial==0,TEXT("the telex stands as it should in every look: no sheet by itself, the paper as long as the papers waiting, s47.look.TelexV2 0 the old boxes (the S47 telex check lines)")))
  Finish(true,FString::Printf(TEXT("telex: checked and shot, %d pictures."),ShotCount));
 FPlatformMisc::RequestExit(false);
}
