#include "S47FreeformTest.h"
#include "S47FeederLook.h"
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

// FEEDER-V2-20261124, -S47FeederShots: the feeder's isolation switch at the CALICHE FEEDER cabinet (S47FeederLook.h) walked through the
// real work with the real uses (FS47FreeformWorld::Use, "ff:feeder") and shot at each look from 2 m and from 1 m in front of it:
//   feeder-closed-day     13:00, a sound feeder: the door shut
//   feeder-open-day       a feeder fault, measured (stage 2): the door open, the handle ON, the needles and the red lamp trembling
//   feeder-old-day        the same with s47.look.FeederV2 0, from 2 m only: the old boxes (and the lever's one-metre cube), for comparison
//   feeder-open-night     23:00, the same: the caged lamp and the pilots
//   feeder-arc-night      the switch thrown open (stage 3) with the arc held at its peak (s47.look.FeederArcHold 1)
//   feeder-isolated-night the arc gone: the handle OFF, the green lamp, the needles on their pegs
//   feeder-closed-night   a fuse fitted and the three-second test passed: shut again under its lamp
// each as <name>-2m.png and <name>-1m.png in Saved/FreeformTest (the full path is in the log, "S47 feeder shot dir"). What the enclosure
// shows is read back from its own parts at each look (FS47FreeformWorld::FeederLookSnapshot; "S47 feeder look check" lines); a wrong one
// fails the run after the pictures. The switches are put back and the game quits after the last picture.
//   -S47Freeform -S47Relaunched -S47FeederShots -UserDir=/tmp/<isolated dir> -unattended
void FS47FreeformTest::StepFeederShots(double Dt)
{
 Age+=FMath::Min(Dt,.2);if(Hold>0){Hold-=Dt;return;}
 if(Age>300){Finish(false,FString::Printf(TEXT("feeder shots exceeded the time bound at stage %d"),Stage));return;}
 if(!M||!M->Flow||M->Flow->bStarting||S47Startup::Blocking()||!M->Freeform||!M->Freeform->Active()||!M->Freeform->Field||!M->Web||!M->Web->IsLoaded()||!M->Player||!M->UI||!M->World)return;
 auto& F=*M->Freeform;FS47FreeformWorld& W=*F.Field;
 static IConsoleVariable* const Look=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.look.FeederV2"));
 static IConsoleVariable* const ArcHold=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.look.FeederArcHold"));
 static const TCHAR* const Names[]={TEXT("closed-day"),TEXT("open-day"),TEXT("old-day"),TEXT("open-night"),TEXT("arc-night"),TEXT("isolated-night"),TEXT("closed-night")};
 constexpr int32 SetCount=int32(UE_ARRAY_COUNT(Names));
 const FVector Target(S47FeederLook::AtX,S47FeederLook::AtY+.05,S47FeederLook::AtZ);
 auto ToHour=[&](double Hour){const double Want=FMath::Fmod(Hour*3600.,86400.),Now=FMath::Fmod(F.Clock(),86400.);F.TestAdvance(FMath::Fmod(Want-Now+86400.,86400.));};
 auto Aim=[&](int32 View)
 {
  // 2 m and 1 m in front of the rim, a hand's breadth to the left of its middle
  const FVector2D Stand=View==0?FVector2D(Target.X+.10,Target.Z-2.0):FVector2D(Target.X+.05,Target.Z-1.0);
  M->Player->Place(Stand.X,Stand.Y,0);
  const double Dx=Target.X-M->Player->Pos.X,Dz=Target.Z-M->Player->Pos.Z;
  M->Player->Yaw=FMath::Atan2(-Dx,-Dz);
  M->Player->Pitch=FMath::Clamp(FMath::Atan2(Target.Y-(M->Player->FloorY+M->Player->Eye),FMath::Sqrt(Dx*Dx+Dz*Dz)),-1.2,1.2);
 };
 auto Look1=[&](bool Good,const FString& What){UE_LOG(LogTemp,Display,TEXT("S47 feeder look check: %s %s"),Good?TEXT("ok "):TEXT("FAIL"),*What);if(!Good)++ServiceTrial;};
 if(Stage==0)
 {
  if(Age<4)return;M->UI->Close(true);if(F.Director)F.Director->Stop();
  if(!Check(Look&&ArcHold,TEXT("the feeder look's switches exist")))return;
  Look->Set(1,ECVF_SetByCode);ArcHold->Set(0,ECVF_SetByCode);ServiceTrial=0;ServiceBefore=0;
  UE_LOG(LogTemp,Display,TEXT("S47 feeder shot dir: %s"),*FPaths::ConvertRelativePathToFull(Root));
  ToHour(13);M->World->Enter(TEXT("road"));Go(1,3.);return;
 }
 if(Stage==1)
 {
  if(M->World->bBusy)return;
  Aim(0);
  if(!Check(W.FeederLookSnapshot().bMade,TEXT("the isolation switch's enclosure was made")))return;
  Go(10,2.);return;
 }
 // each set: a stage that brings the look about (and waits for it), then the picture from 2 m, then from 1 m
 if(Stage>=10&&Stage<10+SetCount*3)
 {
  const int32 Which=(Stage-10)/3,Pass=(Stage-10)%3;
  const auto S=W.FeederLookSnapshot();
  if(Pass==0)
  {
   M->UI->Close(true);Aim(0);
   double Wait=1.6;
   switch(Which)
   {
   case 0:break;
   case 1:
    // a real feeder fault, then the first use: measured, the enclosure opened
    if(ServiceBefore==0){F.SetPowerFault(true);ServiceBefore=1;return;}
    if(!F.PowerFault()||W.FeederStage()<1)return;
    if(W.FeederStage()==1)W.Use(TEXT("ff:feeder"));
    if(!Check(W.FeederStage()==2,TEXT("the first use at the feeder measures it (stage 2)")))return;
    break;
   case 2:Look->Set(0,ECVF_SetByCode);break;
   case 3:Look->Set(1,ECVF_SetByCode);ToHour(23);Wait=5.;break;
   case 4:
    ArcHold->Set(1,ECVF_SetByCode);
    if(W.FeederStage()==2)W.Use(TEXT("ff:feeder"));
    if(!Check(W.FeederStage()==3&&W.FeederIsolated(),TEXT("the second use opens the isolation switch (stage 3)")))return;
    break;
   case 5:ArcHold->Set(0,ECVF_SetByCode);break;
   default:
    // a fuse from stock, fitted, the three-second test run and passed
    if(W.FeederStage()==3){W.AddItem(TEXT("fuse"));W.Use(TEXT("ff:feeder"));W.Use(TEXT("ff:feeder"));return;}
    if(F.PowerFault()||S.DoorDeg>.5)return;
    Wait=2.5;break;
   }
   Go(Stage+1,Wait);return;
  }
  const int32 View=Pass-1;const bool bStand=At!=Stage;
  if(Which==2&&View==1){Go(Stage+1);return;} // the old look from 2 m only
  if(bStand&&View==0)
  {
   // what the enclosure shows now, read from its parts
   const FString Seen=FString::Printf(TEXT("%s: door %.0f, handle %.0f, volts %.0f, amps %.0f degrees, red %.2f green %.2f, cage %.1f lm, arc %.1f lm, stage %d"),Names[Which],S.DoorDeg,S.HandleDeg,S.VoltsDeg,S.AmpsDeg,S.Red,S.Green,S.CageLumens,S.ArcLumens,W.FeederStage());
   const double Mark=S47FeederLook::NeedleAngle(S47FeederLook::VoltsNormal);
   switch(Which)
   {
   case 0:Look1(S.bShown&&S.bOldHidden&&S.DoorDeg<.5&&S.HandleDeg>44&&S.Red>.9f&&S.Green<.1f&&FMath::Abs(S.VoltsDeg-Mark)<3&&S.CageLumens==0,TEXT("shut and sound by day, the old boxes hidden, the caged lamp off / ")+Seen);break;
   case 1:Look1(S.bShown&&S.DoorDeg>S47FeederLook::DoorOpenDeg-1&&S.HandleDeg>44&&S.Red>.3f&&S.VoltsDeg<Mark-5,TEXT("measured: the door open on its hinges, the handle ON, the voltmeter under its mark / ")+Seen);break;
   case 2:Look1(!S.bShown&&!S.bOldHidden,TEXT("s47.look.FeederV2 0: the enclosure put away, the old boxes back / ")+Seen);break;
   case 3:Look1(S.bShown&&S.bOldHidden&&S.DoorDeg>S47FeederLook::DoorOpenDeg-1&&S.CageLumens>1&&S.CageLumens<=40,TEXT("at night: the caged lamp lit on its photocell, at most 40 lm / ")+Seen);break;
   case 4:Look1(S.HandleDeg<-44&&S.Green>.9f&&S.Red<.1f&&S.ArcLumens>1&&S.ArcLumens<=60,TEXT("the switch open: the handle OFF, green for red, the arc at its peak (held), at most 60 lm / ")+Seen);break;
   case 5:Look1(S.HandleDeg<-44&&S.ArcLumens==0&&S.VoltsDeg<-S47FeederLook::NeedleDeg+3&&S.AmpsDeg<-S47FeederLook::NeedleDeg+3,TEXT("isolated: no arc, both needles on their pegs / ")+Seen);break;
   default:Look1(!F.PowerFault()&&S.DoorDeg<.5&&S.HandleDeg>44&&S.Red>.9f&&FMath::Abs(S.VoltsDeg-Mark)<3,TEXT("fuse fitted and the test passed: shut again, the handle ON, the needles settled at their marks / ")+Seen);break;
   }
  }
  Aim(View);M->UI->ClearToasts();
  // stand first, shoot on the next pass: the view has to be drawn from the new place
  if(bStand){At=Stage;Hold=View==0?.3:.9;return;}
  const FString Name=FString::Printf(TEXT("feeder-%s-%s"),Names[Which],View==0?TEXT("2m"):TEXT("1m"));
  UE_LOG(LogTemp,Display,TEXT("S47 feeder shot: %s -> %s/%s.png"),*Name,*FPaths::ConvertRelativePathToFull(Root),*Name);
  Shot(Name);Go(Stage+1,.8);return; // the picture is written on the next frame
 }
 Look->Set(1,ECVF_SetByCode);ArcHold->Set(0,ECVF_SetByCode);
 if(Check(ServiceTrial==0,TEXT("the isolation switch showed the feeder's state at every look (the S47 feeder look check lines)")))
  Finish(true,FString::Printf(TEXT("feeder look: checked and shot, %d pictures."),SetCount*2-1));
 FPlatformMisc::RequestExit(false);
}
