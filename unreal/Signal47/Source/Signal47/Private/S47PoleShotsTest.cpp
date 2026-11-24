#include "S47FreeformTest.h"
#include "S47HighwayPower.h"
#include "S47Main.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47Flow.h"
#include "S47OpenLand.h"
#include "S47Startup.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "HAL/FileManager.h"
#include "Math/RandomStream.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

// POLE-FIX-20261124, -S47PoleShots: the roadside power poles after the fix (S47HighwayPower, s47.look.PoleFix). The trafo lamp pole by the
// STATION 01 sign (Tom's pole-1935.jpg) from the highway at 15 m and from its foot, and two other poles of the line picked at random
// (-S47PoleShotsSeed=<n> picks the same two again; the seed is in the log), each from the road at 15 m and from its foot; all by day
// (13:00) and at night (22:00, the lamp lit). At each hour every pole's foot is measured against the drawn ground under it
// (S47HighwayPower::AuditLive: "S47 pole shots: PASS/FAIL pole seat (live) ..."); a pole more than 5 cm off fails the run after the
// pictures. Pictures in Saved/FreeformTest/poles (the full path is in the log, "S47 pole shot dir"), or -S47ShotDir=<dir>:
// pole-<trafo|a|b>-<road|foot>-<hhmm>.png. The game quits after the last picture.
//   -S47Freeform -S47Relaunched -S47PoleShots -UserDir=/tmp/<isolated dir> -unattended
namespace S47PoleShotsLocal
{
 struct FView{FString Name;FVector2D Stand;FVector Target;float Fov=70;};
 const double Hours[]={13.,22.};
}

void FS47FreeformTest::StepPoleShots(double Dt)
{
 using namespace S47PoleShotsLocal;
 Age+=FMath::Min(Dt,.2);if(Hold>0){Hold-=Dt;return;}
 if(Age>360){Finish(false,FString::Printf(TEXT("pole shots exceeded the time bound at stage %d"),Stage));FPlatformMisc::RequestExit(false);return;}
 if(!M||!M->Flow||M->Flow->bStarting||S47Startup::Blocking()||!M->Freeform||!M->Freeform->Active()||!M->Web||!M->Web->IsLoaded()||!M->Player||!M->UI||!M->World)return;
 auto& F=*M->Freeform;US47World& W=*M->World;AS47Walker& P=*M->Player;
 static FString Dir;static TArray<FView> Views;
 if(Stage==0)
 {
  if(Age<4)return;
  M->UI->Close(true);if(F.Director)F.Director->Stop();
  if(!FParse::Value(FCommandLine::Get(),TEXT("S47ShotDir="),Dir))Dir=Root/TEXT("poles");
  IFileManager::Get().MakeDirectory(*Dir,true);
  UE_LOG(LogTemp,Display,TEXT("S47 pole shot dir: %s"),*FPaths::ConvertRelativePathToFull(Dir));
  const TArray<S47HighwayPower::FPole> Poles=S47HighwayPower::BuiltPoles(M->Web);
  const S47HighwayPower::FPole* Trafo=Poles.FindByPredicate([](const S47HighwayPower::FPole& Q){return Q.Id.StartsWith(TEXT("trafo"));});
  if(!Check(Trafo!=nullptr,TEXT("the trafo lamp pole by the STATION 01 sign is one of the roadside line's (s47.look.PoleFix 1)")))return;
  // two others along the highway, not SARO's lot, the trafo pole's own neighbour or the motel's
  TArray<int32> Pick;
  for(int32 I=0;I<Poles.Num();++I)
  {
   const S47HighwayPower::FPole& Q=Poles[I];
   if(!Q.Id.StartsWith(TEXT("main"))||!Q.SeatAllowed.IsEmpty()||FMath::Abs(Q.Foot.Z-Trafo->Foot.Z)<80||Q.Foot.Z<-200||Q.Foot.Z>2600)continue;
   Pick.Add(I);
  }
  if(!Check(Pick.Num()>=2,TEXT("two other roadside poles to show")))return;
  int32 Seed=int32(FDateTime::Now().GetTicks()%100000);FParse::Value(FCommandLine::Get(),TEXT("S47PoleShotsSeed="),Seed);
  FRandomStream R(Seed);const int32 A=Pick[R.RandRange(0,Pick.Num()-1)];Pick.Remove(A);const int32 B=Pick[R.RandRange(0,Pick.Num()-1)];
  UE_LOG(LogTemp,Display,TEXT("S47 pole shots: seed %d: the trafo lamp pole %s at (%.2f %.3f %.2f); a = %s, b = %s"),Seed,*Trafo->Id,Trafo->Foot.X,Trafo->Foot.Y,Trafo->Foot.Z,*Poles[A].Id,*Poles[B].Id);
  auto Pair=[&](const FString& Tag,const FVector& Foot)
  {
   // from the highway's near lane, 15 m off (across to the lane, the rest along it), the whole pole and its foot in the frame
   const double Lane=Foot.X>0?3.:-2.,Along=FMath::Sqrt(FMath::Max(0.,225.-FMath::Square(Foot.X-Lane)));
   const FVector2D Stand(Lane,Foot.Z+Along);
   Views.Add({FString::Printf(TEXT("pole-%s-road"),*Tag),Stand,Foot+FVector(0,4.5,0),70.f});
   // at its foot: 3 m off on the road's side, looking at where it goes into the ground
   const double Side=Foot.X>0?-1.:1.;
   Views.Add({FString::Printf(TEXT("pole-%s-foot"),*Tag),FVector2D(Foot.X+Side*2.5,Foot.Z+1.6),Foot+FVector(0,.15,0),60.f});
  };
  Pair(TEXT("trafo"),Trafo->Foot);Pair(TEXT("a"),Poles[A].Foot);Pair(TEXT("b"),Poles[B].Foot);
  ServiceTrial=0;Go(1000,.1);return;
 }
 auto Pose=[&](const FView& V)
 {
  if(W.bDriving)W.StopDriving();
  // on foot on the land: the road's land is walked as the area "diner" (US47World::WalkOver)
  const FString Leg=S47OpenLand::LegFor(TEXT("road"),V.Stand.X,V.Stand.Y);
  const FString Want=Leg==TEXT("road")?FString(TEXT("diner")):Leg;
  if(W.Area!=Want){if(Want==TEXT("diner"))W.PlaceTruck(Want);W.Enter(Want);}
  const FVector Spot=S47OpenLand::FromRoad(Leg,V.Stand.X,V.Stand.Y);
  P.bHeadMotion=false;P.Place(Spot.X,Spot.Z,0);P.SettleOnFloor();
  const double DX=V.Target.X-V.Stand.X,DZ=V.Target.Z-V.Stand.Y,DY=V.Target.Y-(P.FloorY+P.Eye);
  P.Yaw=S47OpenLand::Turned(TEXT("road"),Leg,FMath::Atan2(-DX,-DZ));P.Pitch=FMath::Clamp(FMath::Atan2(DY,FVector2D(DX,DZ).Size()),-1.3,1.3);P.Fov=V.Fov;
 };
 // Stage 1000*(H+1): the hour set; +2+10*I: view I posed (twice: the area comes up, then its floor), +10*I+11: shot.
 const int32 H=Stage/1000-1,Rest=Stage%1000;
 if(H>=int32(UE_ARRAY_COUNT(Hours)))
 {
  P.bHeadMotion=true;P.Fov=70.f;
  if(Check(ServiceTrial==0,TEXT("every roadside pole's foot within 5 cm of the drawn ground under it (the S47 pole shots seat lines)")))
   Finish(true,FString::Printf(TEXT("pole shots: %d pictures in %s"),Views.Num()*int32(UE_ARRAY_COUNT(Hours)),*Dir));
  FPlatformMisc::RequestExit(false);return;
 }
 const double Hour=Hours[H];
 if(Rest==0)
 {
  const double Want=FMath::Fmod(Hour*3600.,86400.),Now=FMath::Fmod(F.Clock(),86400.);F.TestAdvance(FMath::Fmod(Want-Now+86400.,86400.));
  Go(Stage+2,8.);return;
 }
 const int32 View=(Rest-2)/10;
 if(View>=Views.Num()){Go((H+2)*1000,.2);return;}
 const FView& V=Views[View];
 if(Rest%10==2){Pose(V);Go(Stage+1,1.2);return;}
 if(Rest%10==3)
 {
  Pose(V);
  if(View==0)
  {
   // the player is at the line now: every pole's foot against the ground this area draws under it
   TArray<FString> Lines;const bool bGood=S47HighwayPower::AuditLive(M->Web,Lines);
   for(const FString& L:Lines)UE_LOG(LogTemp,Display,TEXT("S47 pole shots: %s"),*L);
   if(!bGood)++ServiceTrial;
  }
  Go(Stage+8,2.5);return;
 }
 M->UI->ClearToasts();
 const int32 Hh=int32(FMath::Fmod(Hour,24.)),Mm=int32(FMath::RoundToDouble(FMath::Frac(Hour)*60.));
 const FString Name=FString::Printf(TEXT("%s-%02d%02d"),*V.Name,Hh,Mm);
 FScreenshotRequest::RequestScreenshot(Dir/(Name+TEXT(".png")),false,false);
 UE_LOG(LogTemp,Display,TEXT("S47 pole shot %s from road (%.1f %.1f) at (%.2f %.2f %.2f) area %s floor %.2f -> %s/%s.png"),*Name,V.Stand.X,V.Stand.Y,V.Target.X,V.Target.Y,V.Target.Z,*W.Area,P.FloorY,*FPaths::ConvertRelativePathToFull(Dir),*Name);
 Go(Stage+1,.8); // the picture is written on the next frame; then the next view (Rest%10==2)
}
