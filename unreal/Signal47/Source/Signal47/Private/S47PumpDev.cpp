#include "S47DevFreeform.h"
#include "S47DevEvents.h"
#include "S47FarmHouseV2.h"
#include "S47FarmWorld.h"
#include "S47Flashlight.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47Happenings.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47Pump.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47PumpDev,Log,All);

// F10 "Scenarios after the month (J to N)", scenario K (SCEN-PUMP-20261122, S47Pump.h): the pump at the water forced at its place and hour
// (FS47Happenings::DevPump, its night past the draw, the night's own rules live), the truck parked by the water with its can of radiator
// water; the signs (the trough's wet hand, the old house's kitchen with its bucket and the tally book); the morning after (the mud where it
// stood, the can at the gas station's bay door). Nothing is saved by the lines themselves.
void FS47DevFreeform::AddPump(FS47DevEvents& E)
{
 static const TCHAR* const Group=TEXT("Scenarios after the month (J to N)");
 // The clock to night N's ClockHour (0 to 24; before noon is after that night's midnight), N its own if it is one of 33 to 42 and the
 // hour is still ahead, else the next; false past its last night.
 const auto ToNight=[this](int32 Want,double ClockHour)->bool
 {
  auto* F=Session();if(!F)return false;
  const int32 Now=FS47FreeformSession::NightOf(F->Clock());
  int32 N=FMath::Max(Want,Now);
  const auto At=[ClockHour](int32 Night){return ClockHour<12?Night*86400.+ClockHour*3600.:Night*86400.-(24.-ClockHour)*3600.;};
  if(At(N)<=F->Clock())++N;
  if(N>FS47Pump::LastNight+FS47Pump::SignsDays)return false;
  F->TestLiveRules();
  return F->TestAdvance(At(N)-F->Clock());
 };
 // The truck put down by the water, off to one side, with its can of radiator water in the kit.
 const auto Truck=[this]
 {
  auto* F=Session();if(!F||!F->Happenings||!M->World)return false;
  double Wx=0,Wz=0;FVector T3;
  if(!F->Happenings->PumpWater(Wx,Wz)||!F->Happenings->DevWorldOf(Wx+12.,Wz+10.,T3))return false;
  auto Pose=S47J::New();S47J::Set(Pose,TEXT("at"),TEXT("diner"));S47J::Set(Pose,TEXT("x"),T3.X);S47J::Set(Pose,TEXT("y"),T3.Y);S47J::Set(Pose,TEXT("z"),T3.Z);S47J::Set(Pose,TEXT("h"),UE_DOUBLE_PI/2);
  M->World->PlaceTruck(TEXT("diner"),Pose);
  if(F->InventoryCount(TEXT("water"))<1)F->AddItem(TEXT("water"),1);
  return true;
 };
 const auto Meet=[this,ToNight,Truck](const FString& Place)
 {
  auto* F=Session();if(!F||!F->Happenings){Tell(false,TEXT("Freeform only"));return;}
  if(!ToNight(34,23.34)||FS47FreeformSession::NightOf(F->Clock())>FS47Pump::LastNight){Tell(false,TEXT("past its last night (42)"));return;}
  F->Happenings->DevPump(Place);
  const FString Id=F->Happenings->PumpPlace();
  ToLandPlace(Id,Id==TEXT("tank")?7.5:4.5,-1,-1,[this,Id,Truck](double X,double Z)
  {
   if(M->Night&&M->Night->Flashlight){M->Night->Flashlight->bHave=true;M->Night->Flashlight->bOn=false;}
   const bool bTruck=Truck();
   if(M->Player)AimAt(FVector(X,M->Player->FloorY+.5,Z));
   UE_LOG(LogS47PumpDev,Display,TEXT("S47: pump dev: at %s, night %d, the truck %s"),*Id,Session()?FS47FreeformSession::NightOf(Session()->Clock()):0,bTruck?TEXT("parked by the water"):TEXT("not moved"));
   Tell(true,FString::Printf(TEXT("At %s, night %d. Wait for the hum. The lamp on it, or let it have the can, or run for the truck."),*FS47Pump::PlaceWords(FS47Pump::KindOf(Id)),
    Session()?FS47FreeformSession::NightOf(Session()->Clock()):0),9);
  });
 };
 E.AddFreeform(Group,TEXT("K. The pump at the trough: night 34, 23:20"),TEXT("on foot at the salt lick's trough, the truck by it with its can; the hum, then the short broad one across the water"),[Meet]{Meet(TEXT("trough"));});
 E.AddFreeform(Group,TEXT("K. The pump at the tank on the old grade: night 34, 23:20"),TEXT("the same at the stock tank: it stands beside the steel, the water knocks inside"),[Meet]{Meet(TEXT("tank"));});
 E.AddFreeform(Group,TEXT("K. The signs: the wet hand on the trough's rim (night 32, 21:30)"),TEXT("at the trough with the lamp on the rim: the print of a broad hand, three fingers and a thumb, the claws' scratches"),[this,ToNight]
 {
  auto* F=Session();if(!F||!F->Happenings){Tell(false,TEXT("Freeform only"));return;}
  if(!ToNight(32,21.5)){Tell(false,TEXT("past its last night"));return;}
  F->Happenings->DevPump(TEXT("trough"));
  ToLandPlace(TEXT("trough"),2.2,-1,-1,[this](double X,double Z)
  {
   if(M->Night&&M->Night->Flashlight){M->Night->Flashlight->bHave=true;M->Night->Flashlight->bOn=true;}
   if(M->Player)AimAt(FVector(X,M->Player->FloorY+.62,Z+.4));
   Tell(true,TEXT("The trough's rim, the lamp on: a wet broad hand."),7);
  });
 });
 E.AddFreeform(Group,TEXT("K. The signs: the old house's kitchen (night 33, 21:30)"),TEXT("by the kitchen table: the galvanized bucket moved, its handle bent flat; the tally book names the water twice"),[this,ToNight]
 {
  auto* F=Session();if(!F||!F->Happenings){Tell(false,TEXT("Freeform only"));return;}
  if(!S47FarmHouseV2::Has()||!S47FarmHouseV2::FurnitureHere()){Tell(false,TEXT("the old house's V2 kitchen is not in this build (its furniture): no bucket, no tally book on the table"));return;}
  if(!ToNight(33,21.5)){Tell(false,TEXT("past its last night"));return;}
  F->Happenings->DevPump(FString());
  const FVector Table=S47FarmWorld::RoadToArea(TEXT("saro"),S47FarmHouseV2::KitchenTable());
  FStage S;S.Area=TEXT("saro");S.Where=[Table]{return FVector2D(Table.X+1.4,Table.Z+.3);};S.Yaw=UE_DOUBLE_PI/2;
  Go(S,[this,Table]
  {
   if(M->Night&&M->Night->Flashlight){M->Night->Flashlight->bHave=true;M->Night->Flashlight->bOn=true;}
   AimAt(Table+FVector(0,.85,0));
   Tell(true,TEXT("The old house's kitchen, the lamp on: the bucket, and the tally book on the table."),7);
  });
 });
 E.AddFreeform(Group,TEXT("K. The morning after: where it stood (night 35, 10:00)"),TEXT("as if it met you at the trough on night 34 and carried off the can: by day the prints and claw grooves in the mud; the can by the gas station's bay door"),[this,ToNight]
 {
  auto* F=Session();if(!F||!F->Happenings){Tell(false,TEXT("Freeform only"));return;}
  if(!ToNight(35,10.)){Tell(false,TEXT("past its last night"));return;}
  F->Happenings->DevPump(TEXT("trough"),FS47FreeformSession::NightOf(F->Clock())-1,true);
  // (DevPump puts where it stood across the water from the south: stand south of that, looking at it)
  ToLandPlace(TEXT("trough"),-5.,-1,-1,[this](double X,double Z)
  {
   if(M->Player)AimAt(FVector(X,M->Player->FloorY,Z-2.6));
   Tell(true,TEXT("Where it stood, by day. The can is by the gas station's bay door in Caliche."),8);
  });
 });
}
