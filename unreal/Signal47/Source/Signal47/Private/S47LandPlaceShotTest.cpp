#include "S47FreeformTest.h"
#include "S47Main.h"
#include "S47Freeform.h"
#include "S47Flow.h"
#include "S47LandWindmill.h"
#include "S47LandLineShack.h"
#include "S47LandMine.h"
#include "S47LandCairn.h"
#include "S47Inter.h"
#include "S47Flashlight.h"
#include "S47Night.h"
#include "S47Legs.h"
#include "S47OpenLand.h"
#include "S47Three.h"
#include "S47Places.h"
#include "S47Sky.h"
#include "S47Startup.h"
#include "S47UI.h"
#include "S47Weather.h"
#include "S47Web.h"
#include "S47Walker.h"
#include "S47World.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"

// LAND-PLACES-20261114, -S47LandPlaceShotTest=windmill: a place out on the land as a player sees it, for the pictures of a model's
// critique rounds: from 6 m, 40 m, 300 m and 1 km along a compass line from it (-S47LandPlaceAz=<degrees>, 195: from the south-
// south-west; the two far ones along -S47LandPlaceFarAz=, 285, where the land lets it stand against the sky), and its close-ups, at each hour of -S47LandPlaceHours=<h,h,...> (13,18.6,25: day, dusk (the game's sun sets at 18:27) and one in the night, when the
// moon is put up for the picture if the date's own is down). -S47ShotDir=<dir> takes the PNGs, named <view>-<hhmm>.png. With
// -S47LandMillOff the same views show the place as it was before its model. The run also holds the model's seat: its pieces against
// the drawn ground under them (S47LandWindmill::Audit). Pictures for a look; the seat is a check.
// LAND-PLACES-LINESHACK-20261114, -S47LandPlaceShotTest=line_shack: the line shack the same way (its own views, the line from the
// west-south-west, 250, unless -S47LandPlaceAz= says otherwise; -S47LandShackOff for the before pictures), its seat
// (S47LandLineShack::Audit), then its door pushed open and pulled to by E as a player does, and the lamp lit and let go out.
namespace S47LandPlaceShotLocal
{
 // Eye and target from the place's middle, metres (x east, z south; the target's y over its ground). Along: metres out on the line.
 struct FView{const TCHAR* Name;double Along,EX,EZ,TX,TY,TZ;float Fov;int32 Pose;int32 When;};   // Pose: 0 as the game has it, 1 lid open with the page, 2 lid wired shut, 3 across the tank toward the moon. When: 0 always, 1 by day, 2 by night
 const FView Views[]={
  {TEXT("d0006"),6,0,0,.9,1.5,0,70,0,0},
  {TEXT("d0040"),40,0,0,1.5,4.9,0,70,0,0},
  {TEXT("d0300"),300,0,0,0,5.2,0,70,0,0},
  {TEXT("d1000"),1000,0,0,0,5.2,0,70,0,0},
  {TEXT("c1-lid-open-page"),0,.28,1.62,0,.22,.27,55,1,0},
  {TEXT("c2-tank-water"),0,3.1,2.75,3.5,.52,.35,62,0,0},
  {TEXT("c3-pier"),0,-2.35,2.95,-1.25,.2,1.25,40,0,1},
  {TEXT("c4-head"),0,-2.4,7.2,0,9.6,-.2,22,0,1},
  {TEXT("c5-up-the-tower"),0,-3.6,4.8,0,6.2,0,80,0,1},
  {TEXT("c6-lid-wired"),0,.35,1.5,0,.5,.45,42,2,1},
  {TEXT("c7-water-moon"),0,0,0,0,.47,0,50,3,2},
 };
 constexpr int32 ViewCount=UE_ARRAY_COUNT(Views);
 // -S47LandPlaceShotTest=farmmill: the farm's windmill (road 146, 214; its tank 4.7 m east and 3.8 m north of it), the same way.
 // LAND-PLACES-MINE-20261114, -S47LandPlaceShotTest=mine: the Esperanza mine, its portal facing east (the place's middle is in the cut,
 // 0.8 m in front of the portal; the adit runs west). Its line comes from the east-north-east, the way the player comes (-S47LandPlaceAz
 // and -S47LandPlaceFarAz still win).
 const FView MineViews[]={
  {TEXT("mine-d0006"),6,0,0,-.8,1.4,0,70,0,0},
  {TEXT("mine-d0040"),40,0,0,-1.5,2.2,0,70,0,0},
  {TEXT("mine-d0300"),300,0,0,-2,2.5,0,70,0,0},
  {TEXT("mine-d1000"),1000,0,0,-2,2.5,0,70,0,0},
  {TEXT("mine-c1-portal-sign"),0,4.2,.6,-.8,1.7,0,58,0,0},
  {TEXT("mine-c2-into-the-mouth"),0,.4,.1,-4.2,.2,0,70,0,0},
  {TEXT("mine-c3-down-the-winze"),0,-1.9,.05,-3.2,-.25,0,75,0,0},
  {TEXT("mine-c4-stack"),0,3.4,3.6,.7,.3,1.85,55,0,1},
  {TEXT("mine-c5-car-shed"),0,7.5,1.2,3.4,.7,-2.6,62,0,1},
  {TEXT("mine-c6-hill-from-the-south"),0,-2.5,10,-3.,1.8,0,70,0,1},
  {TEXT("mine-c7-from-reyes-tag"),0,-3.5,-4.5,-.8,1.2,0,70,0,0},
  // runde 4, only with the mountain (When 3; Pose 4: the flashlight on). Model (x, y in) is place (-y, -x): the drift runs west.
  // (runde 5: the mountain 110 m wide and 30-35 m high: the targets higher and further in, the near one wider)
  {TEXT("mine-m0040-mountain"),40,0,0,-16,13,0,80,0,3},
  {TEXT("mine-m0120-mountain"),120,0,0,-18,10,0,55,0,3},
  {TEXT("mine-m0300-mountain"),300,0,0,-18,9,0,40,0,3},
  {TEXT("mine-i1-into-the-drift-lamp"),0,-2,0,-14,1.2,0,70,4,3},
  {TEXT("mine-i2-drift-out-to-the-mouth"),0,-13,0,0,1.3,0,70,0,3},
  {TEXT("mine-i3-room-lamp"),0,-15.8,.2,-21.5,1.,-.5,75,4,3},
  {TEXT("mine-i4-down-the-winze-lamp"),0,-17.6,-1.6,-19.1,-.6,-1.6,70,4,3},
  {TEXT("mine-i5-car-and-caved-drift-lamp"),0,-19,-.2,-18.2,.8,3,75,4,3},
  {TEXT("mine-i6-room-no-lamp"),0,-15.8,.2,-21.5,1.,-.5,75,0,3},
 };
 const FView MineWinzeWalk={TEXT("mine-winze-walk"),0,-16.6,-1.3,-19.1,.2,-1.3,70,4,3};   // (model x 1.3: clear of the stull post at 1.8)
 const FView FarmViews[]={
  {TEXT("farm-d0006"),6,0,0,1.5,1.6,-1,70,0,0},
  {TEXT("farm-d0040"),40,0,0,2,4.9,-1,70,0,0},
  {TEXT("farm-tank"),0,2.2,1.2,4.7,.5,-3.8,70,0,0},
  {TEXT("farm-head"),0,-2.4,7.2,0,9.6,-.2,22,0,0},
 };
 // -S47LandPlaceShotTest=line_shack (the place "shack", road 440, 930; its front, the door and the window, faces west). Pose: 0 as the
 // game has it, 1 the door open and the page behind the calendar, 2 the door open and the lamp lit, 3 the door ajar as it is found.
 const FView ShackViews[]={
  {TEXT("shack-d0006"),6,0,0,-.6,1.4,0,70,3,0},
  {TEXT("shack-d0040"),40,0,0,0,1.5,0,70,3,0},
  {TEXT("shack-d0300"),300,0,0,0,1.4,0,70,0,0},
  {TEXT("shack-d1000"),1000,0,0,0,1.4,0,70,0,0},
  {TEXT("shack-c1-door-ajar"),0,-5.0,-2.6,-2.4,1.3,-.85,55,3,0},
  {TEXT("shack-c2-tally"),0,-2.35,-1.15,-2.35,1.62,-.45,45,1,0},
  {TEXT("shack-c3-inside"),0,-3.6,-.85,1.0,.9,.3,75,1,0},
  {TEXT("shack-c4-calendar"),0,-1.4,-.55,-1.4,1.55,-1.69,50,1,0},
  {TEXT("shack-c5-back-door"),0,1.1,5.5,1.1,1.1,1.8,60,0,0},
  {TEXT("shack-c6-stones"),0,-4.2,3.6,-2.4,.3,1.8,45,0,1},
  {TEXT("shack-c7-lamp-window"),0,-16,.75,-2.4,1.375,.75,35,2,2},
 };
 // LAND-PLACES-CAIRN-20261114, -S47LandPlaceShotTest=cairn: the cairn on the rise (where it stands today: it drifts), its front facing
 // the array (az 26). Its line comes from the array's side, the far ones from the farm's (az 64) unless -S47LandPlaceAz/-FarAz say
 // otherwise. Pose: 0 as the game has it, 1 the top stone off and the can shown, 2 the loose stones gone (the ring is out).
 const FView CairnViews[]={
  {TEXT("cairn-d0006"),6,0,0,0,.9,0,70,0,0},
  {TEXT("cairn-d0040"),40,0,0,0,1.,0,70,0,0},
  {TEXT("cairn-d0300"),300,0,0,0,1.,0,70,0,0},
  {TEXT("cairn-d1000"),1000,0,0,0,1.,0,70,0,0},
  {TEXT("cairn-c1-front"),0,.96,-1.98,0,.75,0,62,0,0},
  {TEXT("cairn-c2-top-off-can"),0,.53,-1.08,-.02,1.05,.04,55,1,0},
  {TEXT("cairn-c3-stones-gaps"),0,1.65,.55,0,.6,0,45,0,1},
  {TEXT("cairn-c4-post-tag"),0,.96,-1.98,-.19,1.62,.18,28,0,1},
  {TEXT("cairn-c5-from-reyes-tag"),0,4,3,0,.8,0,60,0,0},
  {TEXT("cairn-c6-foot-ring-out"),0,-1.6,1.9,0,.3,0,55,2,1},
 };
 const FView CairnUseTop={TEXT("cairn-use-top"),0,.88,-1.8,0,1.28,0,55,0,0};
 const FView ShackUseDoor={TEXT("shack-use-door"),0,-3.9,-.4,-2.685,1.2,-.91,60,0,0};
}

void FS47FreeformTest::StepLandPlaceShots(double Dt)
{
 using namespace S47LandPlaceShotLocal;
 Age+=FMath::Min(Dt,.2);if(Hold>0){Hold-=Dt;return;}
 if(Age>520){FS47Sky::DevMoon=FS47Sky::FDevMoon();Finish(false,FString::Printf(TEXT("land place shots exceeded the time bound at stage %d"),Stage));return;}
 if(!M||!M->Flow||M->Flow->bStarting||S47Startup::Blocking()||!M->Freeform||!M->Freeform->Active()||!M->Web||!M->Web->IsLoaded()||!M->Player||!M->UI||!M->World||!M->Freeform->Places)return;
 auto& F=*M->Freeform;US47World& W=*M->World;
 static FString Dir;static TArray<double> Hours;static double LineAz=195,FarAz=285;static bool bSeatHeld=false,bSeatGood=true;
 static FString Which;if(Which.IsEmpty())FParse::Value(FCommandLine::Get(),TEXT("S47LandPlaceShotTest="),Which);
 const bool bFarm=Which==TEXT("farmmill"),bShack=Which==TEXT("line_shack"),bMine=Which==TEXT("mine"),bCairn=Which==TEXT("cairn");
 const TCHAR* const PlaceId=bShack?TEXT("shack"):bMine?TEXT("mine"):bCairn?TEXT("cairn"):TEXT("windmill");
 if(Dir.IsEmpty())
 {
  if(!FParse::Value(FCommandLine::Get(),TEXT("S47ShotDir="),Dir))Dir=Root/TEXT("landplace");
  IFileManager::Get().MakeDirectory(*Dir,true);
  FString List;if(!FParse::Value(FCommandLine::Get(),TEXT("S47LandPlaceHours="),List,false))List=TEXT("13,18.6,25");
  TArray<FString> Bits;List.ParseIntoArray(Bits,TEXT(","));for(const FString& B:Bits)Hours.Add(FCString::Atod(*B));
  if(bShack)LineAz=250;
  if(bMine){LineAz=70;FarAz=60;}   // (the mine: from the highway's side)
  if(bCairn){LineAz=S47LandCairn::FaceAz;FarAz=64;}   // (the cairn: its front from the array's side; far off from the farm's)
  FParse::Value(FCommandLine::Get(),TEXT("S47LandPlaceAz="),LineAz);
  FParse::Value(FCommandLine::Get(),TEXT("S47LandPlaceFarAz="),FarAz);
 }
 double Mx=146,Mz=214;if(!bFarm&&!F.Places->Spot(PlaceId,Mx,Mz))return;
 const FView* const Set=bShack?ShackViews:bMine?MineViews:bCairn?CairnViews:bFarm?FarmViews:Views;
 const int32 SetCount=bShack?int32(UE_ARRAY_COUNT(ShackViews)):bMine?int32(UE_ARRAY_COUNT(MineViews)):bCairn?int32(UE_ARRAY_COUNT(CairnViews)):bFarm?int32(UE_ARRAY_COUNT(FarmViews)):ViewCount;
 auto ToHour=[&](double Hour){const double Want=FMath::Fmod(Hour*3600.,86400.),Now=FMath::Fmod(F.Clock(),86400.);F.TestAdvance(FMath::Fmod(Want-Now+86400.,86400.));};
 auto Pose=[&](const FView& V)
 {
  if(W.bDriving)W.StopDriving();
  const double Rad=FMath::DegreesToRadians(V.Along>=300?FarAz:LineAz);   // (the far ones from where the land lets it stand against the sky)
  double EX=V.Along>0?FMath::Sin(Rad)*V.Along:V.EX,EZ=V.Along>0?-FMath::Cos(Rad)*V.Along:V.EZ,TX=V.TX,TZ=V.TZ;
  if(!bShack&&V.Pose==3)
  {
   // across the tank's water toward the moon, from where its light comes off the water into the eye
   const S47Weather::FMoon Mo=S47Weather::Moon(F.Date(),FMath::Fmod(F.Clock(),86400.));
   const double MoonAz=FMath::DegreesToRadians(FS47Sky::DevMoon.bOn?FS47Sky::DevMoon.Az:Mo.Az),MoonEl=FMath::Clamp(FS47Sky::DevMoon.bOn?FS47Sky::DevMoon.El:Mo.El,12.,60.);
   const FVector2D To(FMath::Sin(MoonAz),-FMath::Cos(MoonAz)),Tank(S47LandWindmill::TankX,S47LandWindmill::TankZ);
   const FVector2D Eye=Tank-To*FMath::Min(3.4,(1.62-S47LandWindmill::WaterY)/FMath::Tan(FMath::DegreesToRadians(MoonEl))),Look=Tank+To*1.2;
   EX=Eye.X;EZ=Eye.Y;TX=Look.X;TZ=Look.Y;
  }
  // on foot on the land: the area of the leg that has this ground (the road's land is walked as the area "diner", US47World::WalkOver)
  const FString Leg=S47OpenLand::LegFor(TEXT("road"),Mx+EX,Mz+EZ);
  const FString Want=Leg==TEXT("road")?FString(TEXT("diner")):Leg;
  if(W.Area!=Want){if(Want==TEXT("diner"))W.PlaceTruck(Want);W.Enter(Want);}
  const FVector Spot=S47OpenLand::FromRoad(Leg,Mx+EX,Mz+EZ);
  AS47Walker& P=*M->Player;
  P.bHeadMotion=false;P.Place(Spot.X,Spot.Z,0);P.SettleOnFloor();
  FVector Stand;bool bOnGround=false;const double PlaceY=!bFarm&&F.Places->Stand(PlaceId,Stand,bOnGround)?Stand.Y:P.FloorY;
  const double DX=TX-EX,DZ=TZ-EZ,DY=PlaceY+V.TY-(P.FloorY+P.Eye);
  P.Yaw=S47OpenLand::Turned(TEXT("road"),Leg,FMath::Atan2(-DX,-DZ));P.Pitch=FMath::Clamp(FMath::Atan2(DY,FVector2D(DX,DZ).Size()),-1.3,1.3);P.Fov=V.Fov;
  // the mine's views inside the mountain: the flashlight on (Pose 4) or off, as the player has it
  if(bMine&&M->Night&&M->Night->Flashlight.IsValid()){FS47Flashlight& L=*M->Night->Flashlight;if(V.Pose==4){L.bHave=true;L.bOn=true;L.Refill();}else L.bOn=false;}
  if(bShack)S47LandLineShack::DevPose(V.Pose!=0,V.Pose==3?S47LandLineShack::DoorAjar:S47LandLineShack::DoorOpen,V.Pose==2?1.f:0.f,V.Pose==1);
  else if(bCairn)S47LandCairn::DevPose(V.Pose!=0,V.Pose==1,V.Pose==1,V.Pose!=2);
  else if(!bMine)S47LandWindmill::DevPose(V.Pose==1||V.Pose==2,V.Pose==1,V.Pose==1,V.Pose==2);
 };
 // what the eye's ray finds to use, as the game picks it
 auto Picked=[&]
 {
  const AS47Walker& P=*M->Player;
  const FVector Dir(-FMath::Sin(P.Yaw)*FMath::Cos(P.Pitch),FMath::Sin(P.Pitch),-FMath::Cos(P.Yaw)*FMath::Cos(P.Pitch));
  return IsValid(M->Inter)?M->Inter->Pick(P.EyeUE(),S47Three::DirToUE(Dir),6):FString();
 };
 // Stages 9000 on: the Baca mill used as a player uses it (after the pictures).
 if(Stage>=9000)
 {
  const auto Done=[&]
  {
   FS47Sky::DevMoon=FS47Sky::FDevMoon();S47LandWindmill::DevPose(false,false,false,false);S47LandLineShack::DevPose(false,0,0.f,false);S47LandCairn::DevPose(false,false,false,true);
   if(!Check(bSeatGood,bCairn?TEXT("the cairn's model is placed and seated on the drawn ground (or the old shapes are shown)"):bShack?TEXT("the line shack's model is placed and seated on the drawn ground (or the old shapes are shown)"):bMine?TEXT("the mine's model is placed and seated on the drawn ground (or the old shapes are shown)"):TEXT("the windmill's model is placed and seated on the drawn ground (or the old shapes are shown)")))return;
   Finish(true,FString::Printf(TEXT("land place %s: %d views at %d hours in %s"),*Which,SetCount,Hours.Num(),*Dir));
  };
  if(bShack)
  {
   // the line shack used as a player uses it: E on the ajar door pushes it open and pulls it to; the lamp lit, then let go out
   if(!S47LandLineShack::Available()){Done();return;}
   if(Stage==9000){S47LandLineShack::DevPose(false,0,0.f,false);Pose(ShackUseDoor);Go(9001,2.5);return;}
   if(Stage==9001)
   {
    const FString Id=Picked();
    UE_LOG(LogTemp,Display,TEXT("S47 land place shots: at the shack's door the eye finds %s: %s"),*Id,*M->Inter->LabelOf(Id));
    if(!Check(Id==TEXT("ff:shack:door")&&M->Inter->LabelOf(Id).Contains(TEXT("push it open")),TEXT("aimed at the ajar door, E offers to push it open")))return;
    M->Inter->UseId(Id);Go(9002,1.6);return;
   }
   if(Stage==9002)
   {
    if(!Check(S47LandLineShack::DoorOpenK()>.95&&M->Inter->LabelOf(TEXT("ff:shack:door")).Contains(TEXT("pull it to")),TEXT("used, the door stands open and E offers to pull it to")))return;
    FScreenshotRequest::RequestScreenshot(Dir/TEXT("shack-f1-door-pushed-open.png"),false,false);
    Go(9003,.8);return;
   }
   if(Stage==9003){M->Inter->UseId(TEXT("ff:shack:door"));Go(9004,1.6);return;}
   if(Stage==9004){if(!Check(S47LandLineShack::DoorOpenK()<.05,TEXT("used again, the door is pulled to")))return;S47LandLineShack::Lamp(1.f);Go(9005,.2);return;}
   if(Stage==9005){if(!Check(S47LandLineShack::LampNow()>.9,TEXT("shack_lamp's step lights the lantern")))return;Go(9006,1.5);return;}
   if(!Check(S47LandLineShack::LampNow()<.05,TEXT("with no more steps from shack_lamp the lantern goes out by itself")))return;
   Done();return;
  }
  if(bCairn)
  {
   // the cairn used as a player uses it: E on the top stone lifts it off and sets it down beside the cairn, and E sets it back
   if(!S47LandCairn::Available()){Done();return;}
   if(Stage==9000){S47LandCairn::DevPose(false,false,true,true);Pose(CairnUseTop);S47LandCairn::DevPose(false,false,true,true);Go(9001,2.5);return;}   // (the can shown, the top stone the player's: f1 shows the can in its niche)
   if(Stage==9001)
   {
    const FString Id=Picked();
    UE_LOG(LogTemp,Display,TEXT("S47 land place shots: at the cairn's top the eye finds %s: %s"),*Id,*M->Inter->LabelOf(Id));
    if(!Check(Id==TEXT("ff:cairn:top")&&M->Inter->LabelOf(Id).Contains(TEXT("lift it off")),TEXT("aimed at the top stone, E offers to lift it off")))return;
    M->Inter->UseId(Id);Go(9002,1.6);return;
   }
   if(Stage==9002)
   {
    if(!Check(S47LandCairn::CapOff()>.95&&M->Inter->LabelOf(TEXT("ff:cairn:top")).Contains(TEXT("set it back")),TEXT("used, the top stone is off beside the cairn and E offers to set it back")))return;
    FScreenshotRequest::RequestScreenshot(Dir/TEXT("cairn-f1-top-stone-lifted.png"),false,false);
    Go(9003,.8);return;
   }
   if(Stage==9003){M->Inter->UseId(TEXT("ff:cairn:top"));Go(9004,1.6);return;}
   if(!Check(S47LandCairn::CapOff()<.05,TEXT("used again, the top stone is set back")))return;
   Done();return;
  }
  if(bMine)
  {
   // the mine used as a player uses it: E at the portal is the place's own look; walked into the mouth, the plank stops the walker
   // before the winze (S47LandMine's walk boxes)
   if(!S47LandMine::Available()){Done();return;}
   if(Stage==9000){Pose(MineViews[4]);Go(9001,2.5);return;}
   if(Stage==9001)
   {
    const FString Id=Picked();
    UE_LOG(LogTemp,Display,TEXT("S47 land place shots: at the portal the eye finds %s: %s"),*Id,*M->Inter->LabelOf(Id));
    if(!Check(Id==FS47Places::UseId(TEXT("mine"))&&!M->Inter->LabelOf(Id).IsEmpty(),TEXT("aimed at the portal, E is the place's own look (ff:place:mine)")))return;
    Pose(MineViews[5]);Go(9002,2.5);return;
   }
   const bool bCave=S47LandMine::CaveShown();
   const S47LandMine::FCaveMeasures Cv=S47LandMine::Cave();
   if(Stage==9002)
   {
    // walk straight in (west) as far as the walker goes, from the cut in front of the portal
    AS47Walker& P=*M->Player;
    const double FromX=P.Pos.X;
    for(int32 K=0;K<(bCave?1000:400);++K)P.MoveBy(-.025,0);   // (10 m asked for, 25 m in the mountain, in small steps through the walk boxes)
    const double In=FromX-P.Pos.X;
    UE_LOG(LogTemp,Display,TEXT("S47 land place shots: walked into the mouth %.2f m (from %.2f to %.2f), floor %.2f"),In,FromX,P.Pos.X,P.FloorY);
    if(bCave)
    {
     // round 4: through the drift into the room, stopped by its back wall (the walk zone's end, a walker's width short of it)
     const double Want=Cv.RoomY1-.27+.4;   // (from 0.4 m in front of the place's middle, model y -0.4)
     if(!Check(In>10.&&FMath::Abs(In-Want)<.35,FString::Printf(TEXT("the mountain: a walker goes in through the drift into the room, %.2f m in (over 10), and is stopped at its back wall (%.2f expected)"),In,Want)))return;
     if(M->Night&&M->Night->Flashlight.IsValid()){M->Night->Flashlight->bHave=true;M->Night->Flashlight->bOn=true;}
     P.Yaw+=PI;   // (turned round: the room and the way out in the lamp)
     Go(9003,1.2);return;
    }
    if(!Check(In>1.2&&In<S47LandMine::PlankY-S47LandMine::P0+.4+.6,FString::Printf(TEXT("a walker goes in under the cap and is stopped at the plank before the winze (%.2f m in)"),In)))return;
    FScreenshotRequest::RequestScreenshot(Dir/TEXT("mine-f1-at-the-plank.png"),false,false);
    Go(9003,1.);return;
   }
   if(bCave&&Stage==9003){FScreenshotRequest::RequestScreenshot(Dir/TEXT("mine-f1-at-the-back-of-the-room-lamp.png"),false,false);Pose(MineWinzeWalk);Go(9004,2.5);return;}
   if(bCave&&Stage==9004)
   {
    // and up to the winze from the room's middle: the plank's box stops the walker before the hole
    AS47Walker& P=*M->Player;
    const double FromX=P.Pos.X;
    for(int32 K=0;K<200;++K)P.MoveBy(-.025,0);
    const double In=FromX-P.Pos.X,ModelY=-MineWinzeWalk.EX+In;
    UE_LOG(LogTemp,Display,TEXT("S47 land place shots: walked to the winze %.2f m, to model y %.2f (its hole from %.2f)"),In,ModelY,Cv.WinzeY0);
    if(!Check(In>.6&&ModelY<Cv.WinzeY0-.2&&ModelY>Cv.PlankY-.6,FString::Printf(TEXT("the mountain: walking at the winze, the walker stops at the plank (model y %.2f, the hole from %.2f): one looks down it, never falls in"),ModelY,Cv.WinzeY0)))return;
    P.Pitch=-.75;
    Go(9005,1.);return;
   }
   if(bCave&&Stage==9005){FScreenshotRequest::RequestScreenshot(Dir/TEXT("mine-f2-at-the-winze-lamp.png"),false,false);Go(9006,1.);return;}
   if(M->Night&&M->Night->Flashlight.IsValid())M->Night->Flashlight->bOn=false;
   Done();return;
  }
  if(bFarm||!S47LandWindmill::Available()){Done();return;}
  if(Stage==9000){S47LandWindmill::DevPose(false,false,false,false);Pose(Views[9]);S47LandWindmill::DevPose(false,false,false,false);Go(9001,2.5);return;}
  if(Stage==9001)
  {
   const FString Id=Picked();
   UE_LOG(LogTemp,Display,TEXT("S47 land place shots: at the housing the eye finds %s: %s"),*Id,*M->Inter->LabelOf(Id));
   if(!Check(Id==TEXT("ff:mill:lid")&&M->Inter->LabelOf(Id).Contains(TEXT("lift the lid")),TEXT("aimed at the pump housing, E offers to lift its lid")))return;
   M->Inter->UseId(Id);Go(9002,1.6);return;
  }
  if(Stage==9002)
  {
   if(!Check(S47LandWindmill::LidOpen()>.95&&M->Inter->LabelOf(TEXT("ff:mill:lid")).Contains(TEXT("shut the lid")),TEXT("used, the lid stands open and E offers to shut it")))return;
   FScreenshotRequest::RequestScreenshot(Dir/TEXT("f1-lid-lifted-by-hand.png"),false,false);
   Go(9003,.8);return;
  }
  if(Stage==9003){M->Inter->UseId(TEXT("ff:mill:lid"));Go(9004,1.6);return;}
  if(Stage==9004){if(!Check(S47LandWindmill::LidOpen()<.05,TEXT("used again, the lid is shut")))return;Pose(Views[5]);S47LandWindmill::DevPose(false,false,false,false);Go(9005,2.5);return;}
  if(Stage==9005)
  {
   const FString Id=Picked();
   UE_LOG(LogTemp,Display,TEXT("S47 land place shots: at the tank the eye finds %s: %s"),*Id,*M->Inter->LabelOf(Id));
   if(!Check(Id==FS47Places::UseId(TEXT("windmill"))&&!M->Inter->LabelOf(Id).IsEmpty(),TEXT("aimed at the tank, E is the place's own look (ff:place:windmill)")))return;
   S47LandWindmill::Knock(false);Go(9006,1.4);return;
  }
  if(Stage==9006)
  {
   if(!Check(S47LandWindmill::WheelRateNow()>60,FString::Printf(TEXT("at a knock of the night's windmill_knock the wheel turns (%.0f degrees a second) and the rod with it"),S47LandWindmill::WheelRateNow())))return;
   S47LandWindmill::KnockEnd();Go(9007,3.5);return;
  }
  if(!Check(S47LandWindmill::WheelRateNow()==0,TEXT("when it stops the wheel stands still")))return;
  Done();return;
 }
 // Stage 0: begin; 1000*H: the hour H is set; 1000*H+10*I: view I posed; +1: shot.
 if(Stage==0){if(Age<3)return;M->UI->Close(true);Go(1000,.1);return;}
 const int32 H=Stage/1000-1,Rest=Stage%1000;
 if(H>=Hours.Num()){Go(9000,.1);return;}
 const double Hour=Hours[H];const bool bDay=FMath::Fmod(Hour,24.)>=7&&FMath::Fmod(Hour,24.)<17.5,bNoon=FMath::Fmod(Hour,24.)>=6&&FMath::Fmod(Hour,24.)<19;
 if(Rest==0)
 {
  ToHour(Hour);
  if(!bDay&&FMath::Fmod(Hour,24.)<6)
  {
   // a night picture wants a moon: the date's own if it is up, else one put there for the picture (F10's knob; the stars are not touched)
   const S47Weather::FMoon Mo=S47Weather::Moon(F.Date(),FMath::Fmod(Hour,24.)*3600.);
   if(Mo.El<12||Mo.Lit<.3){FS47Sky::DevMoon.bOn=true;FS47Sky::DevMoon.Az=150;FS47Sky::DevMoon.El=42;FS47Sky::DevMoon.Lit=.8;}
   UE_LOG(LogTemp,Display,TEXT("S47 land place shots: the moon at %.1f h: elevation %.0f, lit %.2f%s"),Hour,Mo.El,Mo.Lit,FS47Sky::DevMoon.bOn?TEXT("; one put up for the picture (az 150, el 42, lit .8)"):TEXT(""));
  }
  Go(Stage+2,8.);return;
 }
 const int32 View=(Rest-2)/10;
 if(View>=SetCount){Go((H+2)*1000,.2);return;}
 const FView& V=Set[View];
 if((V.When==1&&!bDay)||(V.When==2&&bNoon)||(V.When==3&&!(bMine&&S47LandMine::CaveShown()))){Go(Stage+10,.02);return;}
 // posed twice: the first lands in the area as it comes up, the second on its floor
 if(Rest%10==2){Pose(V);Go(Stage+1,1.2);return;}
 if(Rest%10==3){Pose(V);Go(Stage+8,V.Along>=300?3.5:2.5);return;}
 if(!bSeatHeld&&View==0)
 {
  // the player stands at it: the place has measured its ground, and the model has followed
  bSeatHeld=true;
  TArray<FString> Lines;const bool bGood=bFarm||(bShack?S47LandLineShack::Audit(M,Lines,true):bCairn?S47LandCairn::Audit(M,Lines,true):bMine?S47LandMine::Audit(M,Lines,true):S47LandWindmill::Audit(M,Lines,true));
  for(const FString& L:Lines)UE_LOG(LogTemp,Display,TEXT("S47 land place shots: %s"),*L);
  bSeatGood=bGood;   // (held at the end: the pictures are taken either way)
 }
 const int32 Hh=int32(FMath::Fmod(Hour,24.)),Mm=int32(FMath::RoundToDouble(FMath::Frac(Hour)*60.));
 const FString Name=FString::Printf(TEXT("%s-%02d%02d"),V.Name,Hh,Mm);
 FScreenshotRequest::RequestScreenshot(Dir/(Name+TEXT(".png")),false,false);
 UE_LOG(LogTemp,Display,TEXT("S47 land place shot %s at %.1f,%.1f floor %.2f yaw %.2f pitch %.2f area %s"),*Name,M->Player->Pos.X,M->Player->Pos.Z,M->Player->FloorY,M->Player->Yaw,M->Player->Pitch,*W.Area);
 Go(Stage+1,.7);
}
