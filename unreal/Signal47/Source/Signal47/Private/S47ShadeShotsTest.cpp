#include "S47FreeformTest.h"
#include "S47Flashlight.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47FreeformWorld.h"
#include "S47Happenings.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47RoadGlimpse.h"
#include "S47Startup.h"
#include "S47Three.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "Components/SpotLightComponent.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"

// SHADE-SHOTS-20261203, -S47ShadeShots=<dir>: the new Shadow Man (s47.cryptid.NewShade, SM_Tripo_shadow_man_v2) in the game's own night
// light, shot unattended. Night 9 (figure_near's second week; -S47ShadeShotsNight=<n>) at 23:30 with the real sky and fog, out in SARO's
// yard where figure_near stands him for a player on foot: the player 16 m out from the array's S-02/S-03 pair toward the buildings,
// looking out past the pair (turned -S47ShadeShotsTurn=<deg>, 25 by default, so that the cabinets are off to one side). The body is the
// game's own prop through FS47Happenings::DevShadeAt (figure_near's "shade": its parts, paint, scale and PoseProp's yaw to the player, his
// front to the camera as StepFigure turns him), on the ground under him (US47Night::SaroFloorAt). Four pictures:
//   shade_12m.png         12 m off, the lamp off
//   shade_6m_edge.png     6 m off, the lamp on and the view turned so that he stands at .9 of the beam's half angle (the spill's edge)
//   shade_6m_lit.png      6 m off, the lamp on him
//   shade_old_6m_edge.png as shade_6m_edge with s47.cryptid.NewShade 0. The shade prop keeps the body it was made with for the session,
//                         so this one is the shadow crossing's prop (glimpse_shadow, the same ShadePiece), made only now, after the cvar
//                         is 0: ShadePath() is then ShadePathFor(false,...), the old body painted 0x0c0c0e. The shade prop is hidden.
// Checks in result.json: the new mesh is the one drawn, his height from the drawn bounds is about 196 cm, the old mesh is the one drawn in
// the fourth. Every picture has a "S47: shade shots: <file>" line; the run ends "S47: shade shots: done N pictures" and quits. The Director's
// draws are hushed and the ground cleared first. Nothing of normal play: DevShadeAt refuses without this flag, the profile must be a /tmp UserDir.
//   -S47Freeform -S47Relaunched -S47ShadeShots=/tmp/s47-shade/shots -UserDir=/tmp/s47-shade -unattended -NoCrashDialog -windowed -ResX=2560 -ResY=1440
namespace S47ShadeShotsLocal
{
 constexpr double SsNearM=6,SsFarM=12,SsChestM=1.3,SsEdgeK=.9,SsTallCm=196,SsTallSlack=.08;
 struct FSsRun
 {
  int32 Pictures=0,Night=9;
  double TurnDeg=25,EdgeDeg=0;
  FVector Stand=FVector::ZeroVector;   // the player's feet (three-space)
  FVector Out=FVector(0,0,1);          // the way he stands from the player, level
  FString Dir,NewMesh,OldMesh;
  double NewTallM=0,OldTallM=0;
  FString NewShadeWas;                 // s47.cryptid.NewShade as the run found it, put back at the end (empty: not read yet)
 };
 const TCHAR* const SsFiles[]={TEXT("shade_12m"),TEXT("shade_6m_edge"),TEXT("shade_6m_lit"),TEXT("shade_old_6m_edge")};
 FSsRun SsRun;
 // Three-space: the eye of the player as placed.
 FVector SsEye(const AS47Walker& P){return FVector(P.Pos.X,P.FloorY+P.Eye,P.Pos.Z);}
 // The player's view along Look (three's yaw and pitch, as the tests aim it).
 void SsAim(AS47Walker& P,const FVector& Look)
 {
  P.Yaw=FMath::Atan2(-Look.X,-Look.Z);P.Pitch=FMath::Atan2(Look.Y,FVector2D(Look.X,Look.Z).Size());
 }
}

void FS47FreeformTest::StepShadeShots(double Dt)
{
 using namespace S47ShadeShotsLocal;
 Age+=FMath::Min(Dt,.2);
 static IConsoleVariable* const CvNew=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.cryptid.NewShade"));
 const auto End=[&](bool bGood,const FString& Why)
 {
  if(CvNew&&!SsRun.NewShadeWas.IsEmpty())CvNew->Set(*SsRun.NewShadeWas,ECVF_SetByCode);
  if(M&&M->Freeform&&M->Freeform->Happenings)M->Freeform->Happenings->DevShadeHide();
  if(M&&M->Night&&M->Night->Flashlight)M->Night->Flashlight->bOn=false;
  UE_LOG(LogTemp,Display,TEXT("S47: shade shots: done %d pictures"),SsRun.Pictures);
  Finish(bGood,Why);FPlatformMisc::RequestExit(false);
 };
 if(Age>420){End(false,FString::Printf(TEXT("shade shots exceeded the time bound at stage %d (%d pictures)"),Stage,SsRun.Pictures));return;}
 if(!M||!M->Flow||M->Flow->bStarting||S47Startup::Blocking()||!M->Freeform||!M->Freeform->Active()||!M->Web||!M->Web->IsLoaded()||!M->Player||!M->UI||!M->World||!M->Night)return;
 if(Hold>0){Hold-=Dt;return;}
 auto& F=*M->Freeform;
 AS47Walker& P=*M->Player;
 FS47Flashlight* const Lamp=M->Night->Flashlight.Get();
 // Where he stands at Dist from the player along the run's way, on the ground there.
 const auto FootAt=[&](double Dist)
 {
  FVector Foot=SsRun.Stand+SsRun.Out*Dist;
  Foot.Y=US47Night::SaroFloorAt(M->Web.Get(),Foot.X,Foot.Z);
  return Foot;
 };
 // The body stood at Dist, facing the player's eye; its mesh and height read back from what is drawn.
 const auto Stand=[&](double Dist,bool bOld,FString& Mesh,double& TallM)
 {
  const FVector Foot=FootAt(Dist);
  const bool bShown=F.Happenings&&F.Happenings->DevShadeAt(Foot,SsEye(P),bOld,Mesh,TallM);
  UE_LOG(LogTemp,Display,TEXT("S47: shade shots: the %s body at %.1f m (%.2f, %.2f, %.2f), shown %d, mesh %s, %.1f cm tall"),bOld?TEXT("old"):TEXT("new"),Dist,Foot.X,Foot.Y,Foot.Z,bShown?1:0,*Mesh,TallM*100.);
  return bShown;
 };
 // The view on his chest at Dist, turned by OffDeg about the vertical (positive: he stands to the left of the middle).
 const auto Look=[&](double Dist,double OffDeg)
 {
  const FVector Chest=FootAt(Dist)+FVector(0,SsChestM,0);
  const FVector To=Chest-SsEye(P);
  SsAim(P,To.RotateAngleAxis(OffDeg,FVector(0,1,0)));
 };
 const auto Shoot=[&](const FString& Name,double Dist)
 {
  Shot(Name);++SsRun.Pictures;
  // The angle between the lamp's own axis and his chest, against its spill's half angle (UE space).
  double OffAxis=-1,Half=-1;
  if(Lamp)if(const USpotLightComponent* L=Lamp->Light())
  {
   const FVector Chest=S47Three::ToUE(FootAt(Dist)+FVector(0,SsChestM,0));
   OffAxis=FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(L->GetForwardVector(),(Chest-L->GetComponentLocation()).GetSafeNormal()),-1.,1.)));
   Half=L->OuterConeAngle;
  }
  const double Clock=F.Clock();
  UE_LOG(LogTemp,Display,TEXT("S47: shade shots: %s.png night %d %02d:%02d, figure %.1f m, lamp on %d, %.1f deg off the lamp's axis (half angle %.1f), s47.cryptid.NewShade %d, ground %s -> %s/%s.png"),
   *Name,FS47FreeformSession::NightOf(Clock),int32(FMath::Fmod(Clock,86400.)/3600.),int32(FMath::Fmod(Clock,3600.)/60.),Dist,Lamp&&Lamp->bOn?1:0,OffAxis,Half,CvNew?CvNew->GetInt():-1,
   F.Happenings&&!F.Happenings->Ground().IsEmpty()?*F.Happenings->Ground():TEXT("clear"),*SsRun.Dir,*Name);
 };
 const auto Tall=[&](double TallM,const TCHAR* Which)
 {
  return Check(FMath::Abs(TallM*100.-SsTallCm)<=SsTallCm*SsTallSlack,FString::Printf(TEXT("the %s body stands about %.0f cm tall from its drawn bounds (%.1f cm)"),Which,SsTallCm,TallM*100.));
 };
 // ---- 0: the folder, SARO, the night at 23:30, the Director hushed ----
 if(Stage==0)
 {
  if(Age<4)return;
  FString ShotsDir;FParse::Value(FCommandLine::Get(),TEXT("S47ShadeShots="),ShotsDir);
  if(!Check(!ShotsDir.IsEmpty(),TEXT("-S47ShadeShots=<dir> names a folder for the pictures"))){End(false,TEXT("no picture folder"));return;}
  Root=FPaths::ConvertRelativePathToFull(ShotsDir);IFileManager::Get().MakeDirectory(*Root,true);SsRun=FSsRun();SsRun.Dir=Root;
  FParse::Value(FCommandLine::Get(),TEXT("S47ShadeShotsNight="),SsRun.Night);SsRun.Night=FMath::Clamp(SsRun.Night,1,30);
  FParse::Value(FCommandLine::Get(),TEXT("S47ShadeShotsTurn="),SsRun.TurnDeg);
  if(!Check(FParse::Param(FCommandLine::Get(),TEXT("S47Freeform")),TEXT("-S47Freeform is on the command line (the FAB props are missing without it)"))){End(false,TEXT("no -S47Freeform"));return;}
  if(!Check(CvNew!=nullptr,TEXT("s47.cryptid.NewShade exists"))){End(false,TEXT("no s47.cryptid.NewShade"));return;}
  SsRun.NewShadeWas=CvNew->GetString();CvNew->Set(1,ECVF_SetByCode);
  if(!Check(F.Happenings.IsValid()&&F.Director.IsValid()&&F.Field.IsValid()&&Lamp!=nullptr,TEXT("the happenings, the Director, the field and the lamp are there"))){End(false,TEXT("missing systems"));return;}
  M->UI->Close(true);F.Director->Stop();F.Director->TestHush(true);
  if(M->World->bDriving)M->World->StopDriving();
  if(M->World->Area!=TEXT("saro"))M->World->Enter(TEXT("saro"));
  const double Want=double(SsRun.Night-1)*86400.+23.5*3600.;
  if(Want>F.Clock())F.TestAdvance(Want-F.Clock());
  UE_LOG(LogTemp,Display,TEXT("S47 shade shot dir: %s"),*Root);
  Go(1,1.);return;
 }
 // ---- 1: the player out in the yard, the ground cleared, the new body 12 m off, the lamp off ----
 if(Stage==1)
 {
  const double Clock=F.Clock(),Hour=FMath::Fmod(Clock,86400.)/3600.;
  if(!Check(FS47FreeformSession::NightOf(Clock)==SsRun.Night&&Hour>23.4&&Hour<23.9,FString::Printf(TEXT("the clock on night %d at about 23:30 (night %d, %.2f h)"),SsRun.Night,FS47FreeformSession::NightOf(Clock),Hour))){End(false,TEXT("the clock"));return;}
  if(!Check(M->Web->Area()==TEXT("saro"),TEXT("at SARO"))){End(false,TEXT("not at SARO"));return;}
  const FVector S02=F.Field->CabinetPoint(TEXT("S-02")),S03=F.Field->CabinetPoint(TEXT("S-03"));
  if(!Check(!S02.IsNearlyZero()&&!S03.IsNearlyZero(),TEXT("S-02's and S-03's cabinets are in the world"))){End(false,TEXT("no cabinets"));return;}
  F.Happenings->DevClear(true);
  const FVector Mid=(S02+S03)*.5;
  const FVector Back=FVector(-Mid.X,0,-Mid.Z).GetSafeNormal(); // toward the buildings (SARO's middle is the origin)
  const FVector From=Mid+Back*16.;
  P.TestMove.Reset();P.Place(From.X,From.Z,0);P.SettleOnFloor();
  SsRun.Stand=FVector(P.Pos.X,P.FloorY,P.Pos.Z);
  SsRun.Out=(-Back).RotateAngleAxis(SsRun.TurnDeg,FVector(0,1,0)).GetSafeNormal();
  Lamp->bHave=true;Lamp->bOn=false;
  if(!Check(Stand(SsFarM,false,SsRun.NewMesh,SsRun.NewTallM),TEXT("the shade prop is made and shown 12 m off"))){End(false,TEXT("no shade prop"));return;}
  if(!Check(SsRun.NewMesh==S47RoadGlimpse::NewShadePath,FString::Printf(TEXT("the new mesh is the one drawn (%s)"),*SsRun.NewMesh))){End(false,TEXT("not the new mesh"));return;}
  Look(SsFarM,0);
  UE_LOG(LogTemp,Display,TEXT("S47: shade shots: the player at (%.2f, %.2f, %.2f), looking out %.0f deg from the array pair"),SsRun.Stand.X,SsRun.Stand.Y,SsRun.Stand.Z,SsRun.TurnDeg);
  Go(2,5.);return; // (the rift he comes in by has gone; the eye has taken the dark)
 }
 if(Stage==2){Shoot(TEXT("shade_12m"),SsFarM);Go(3,.5);return;}
 // ---- 3: 6 m off, the lamp on, he at the spill's edge ----
 if(Stage==3)
 {
  FString Mesh;double TallM=0;
  if(!Check(Stand(SsNearM,false,Mesh,TallM)&&Mesh==S47RoadGlimpse::NewShadePath,TEXT("the new body stands 6 m off"))){End(false,TEXT("the 6 m pose"));return;}
  Lamp->bOn=true;
  float Cd=0,Range=0,Cone=0;FS47Flashlight::BeamFor(FS47Flashlight::FlashlightOn(),Lamp->Grade,Cd,Range,Cone);
  if(const USpotLightComponent* L=Lamp->Light())if(L->OuterConeAngle>1.f)Cone=L->OuterConeAngle;
  SsRun.EdgeDeg=double(Cone)*SsEdgeK;
  Look(SsNearM,SsRun.EdgeDeg);
  Go(4,3.);return; // (the lamp's sway settled on the still view)
 }
 if(Stage==4){if(!Check(Lamp->bOn,TEXT("the lamp is still on for shade_6m_edge"))){End(false,TEXT("the lamp went off"));return;}Shoot(TEXT("shade_6m_edge"),SsNearM);Go(5,.5);return;}
 // ---- 5: the lamp on him ----
 if(Stage==5){Look(SsNearM,0);Go(6,2.5);return;}
 if(Stage==6){if(!Check(Lamp->bOn,TEXT("the lamp is still on for shade_6m_lit"))){End(false,TEXT("the lamp went off"));return;}Shoot(TEXT("shade_6m_lit"),SsNearM);Go(7,.5);return;}
 // ---- 7: the old body (s47.cryptid.NewShade 0), as shot 2 ----
 if(Stage==7)
 {
  CvNew->Set(0,ECVF_SetByCode);
  if(!Check(Stand(SsNearM,true,SsRun.OldMesh,SsRun.OldTallM),TEXT("the shadow crossing's prop is made and shown 6 m off with s47.cryptid.NewShade 0"))){End(false,TEXT("no old prop"));return;}
  if(!Check(SsRun.OldMesh==S47RoadGlimpse::OldShadePath,FString::Printf(TEXT("the old path is the one drawn for shot 4 (%s)"),*SsRun.OldMesh))){End(false,TEXT("not the old mesh"));return;}
  UE_LOG(LogTemp,Display,TEXT("S47: shade shots: the old body %.1f cm tall from its drawn bounds"),SsRun.OldTallM*100.);
  Lamp->bOn=true;
  Look(SsNearM,SsRun.EdgeDeg);
  Go(8,4.);return;
 }
 if(Stage==8){if(!Check(Lamp->bOn,TEXT("the lamp is still on for shade_old_6m_edge"))){End(false,TEXT("the lamp went off"));return;}Shoot(TEXT("shade_old_6m_edge"),SsNearM);Go(9,.5);return;}
 if(Stage==9)
 {
  // the four pictures on disk (a screenshot lands a frame or two after it is asked for: up to 3 s)
  int32 Landed=0;
  for(const TCHAR* File:SsFiles)if(IFileManager::Get().FileSize(*(Root/(FString(File)+TEXT(".png"))))>0)++Landed;
  if(Landed<int32(UE_ARRAY_COUNT(SsFiles))&&Age-At<3)return;
  for(const TCHAR* File:SsFiles)
  {
   const FString Png=Root/(FString(File)+TEXT(".png"));
   const int64 Bytes=IFileManager::Get().FileSize(*Png);
   if(!Check(Bytes>0,FString::Printf(TEXT("%s.png is on disk (%lld bytes)"),File,Bytes))){End(false,FString::Printf(TEXT("%s.png is missing"),File));return;}
  }
  // (the heights last, so that a body of another size is still pictured)
  if(!Tall(SsRun.NewTallM,TEXT("new"))){End(false,TEXT("the new body's height"));return;}
  if(!Tall(SsRun.OldTallM,TEXT("old"))){End(false,TEXT("the old body's height"));return;}
  End(true,FString::Printf(TEXT("shade shots: %d pictures of the Shadow Man at SARO on night %d at 23:30 (new %.1f cm, old %.1f cm)"),SsRun.Pictures,SsRun.Night,SsRun.NewTallM*100.,SsRun.OldTallM*100.));
  return;
 }
}
