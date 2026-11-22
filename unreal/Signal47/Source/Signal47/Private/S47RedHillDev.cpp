#include "S47DevFreeform.h"
#include "S47DevEvents.h"
#include "S47Flashlight.h"
#include "S47Freeform.h"
#include "S47Happenings.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47OpenLand.h"
#include "S47RedHill.h"
#include "S47Walker.h"
#include "S47Web.h"

// SCEN-REDHILL-20261122 (S47RedHill.h): scenario M from F10, in the after-the-month group. Each line goes to the scenario's place (the seed's)
// at its hour and forces its night there (FS47Happenings::DevRedHill: its night whatever the night's number; the dangerous branches still ask
// the night's danger count and the taking's gate). The next F10 line puts it away (FS47Happenings::DevClear). Nothing here is saved.
namespace S47RedHillDevLocal
{
 const TCHAR* const Group=TEXT("Scenarios after night 30 (J-N)");
 const FVector2D Yard(7,19); // SARO's yard in SARO's terms (S47HapDev::Yard)
}

void FS47DevFreeform::AddRedHill(FS47DevEvents& E)
{
 using namespace S47RedHillDevLocal;
 // On foot Metres down the stripe's line from the top (negative: past the top), at an hour window (clock hours), the lamp as asked; then.
 const auto GoDown=[this](double Metres,double From,double To,bool bLamp,TFunction<void(const FVector2D& Top)> Then)
 {
  auto* F=Session();
  if(!F||!F->Happenings||!M->World){Tell(false,TEXT("Freeform only"));return;}
  double Tx=0,Tz=0;
  if(!F->Happenings->RedHillTopAt(Tx,Tz)){Tell(false,TEXT("the red light's place is not in this world: ")+F->Happenings->RedHillPlace());return;}
  const FVector2D Top(Tx,Tz),At=Top+FS47RedHill::StripeDir(F->Seed(),Top)*Metres;
  const FString Leg=S47OpenLand::LegFor(TEXT("road"),At.X,At.Y);
  const FVector Spot=S47OpenLand::FromRoad(Leg,At.X,At.Y);
  FStage S;S.From=From;S.To=To;S.Area=Leg==TEXT("road")?FString(TEXT("diner")):Leg;S.Where=[Spot]{return FVector2D(Spot.X,Spot.Z);};
  Go(S,[this,Top,bLamp,Then]
  {
   if(M->Night&&M->Night->Flashlight){M->Night->Flashlight->bHave=true;M->Night->Flashlight->bOn=bLamp;}
   if(M->Player)M->Player->SettleOnFloor();
   Then(Top);
  });
 };
 const auto LookTop=[this](const FVector2D& Top,double Up)
 {
  auto* F=Session();FVector W;
  if(F&&F->Happenings&&F->Happenings->DevWorldOf(Top.X,Top.Y,W))AimAt(W+FVector(0,Up,0));
 };
 E.AddFreeform(Group,TEXT("M, the red light: the red point on the ridge from SARO's yard (22:30)"),
  TEXT("its night forced; outdoors far off a red point pulses on the high ground, two beats two seconds apart; the record when seen"),[this]
 {
  FStage S;S.From=22.5;S.To=2.9;S.Area=TEXT("saro");S.Where=[]{return Yard;};S.Yaw=UE_DOUBLE_PI;
  Go(S,[this]
  {
   auto* F=Session();if(!F||!F->Happenings){Tell(false,TEXT("Freeform only"));return;}
   F->Happenings->DevRedHill(FString(),false);
   After(1.,[this]
   {
    auto* G=Session();FVector W;
    if(G&&G->Happenings&&G->Happenings->RedHillFarAt(W)){AimAt(W);Tell(true,TEXT("The red point on the ridge. Look at it a moment: it is kept as a record."),7);}
    else Tell(false,TEXT("no red point drawn: s47.scen.RedHill 0, under a roof, or its place not in this world"));
   });
  });
 });
 E.AddFreeform(Group,TEXT("M, the red light: at the foot of the slope, 90 m below the top (23:00)"),
  TEXT("on foot on the stripe's line, looking up: it goes round the top in its red mist; raise the camera for its outline"),[this,GoDown,LookTop]
 {
  GoDown(90,23.,2.9,false,[this,LookTop](const FVector2D& Top)
  {
   if(auto* F=Session())if(F->Happenings)F->Happenings->DevRedHill(FString(),false);
   LookTop(Top,2.6);
   Tell(true,TEXT("At the foot. Up in the mist it goes round the top; every twelve seconds it stops and looks."),7);
  });
 });
 E.AddFreeform(Group,TEXT("M, the red light: in the mist, 12 m from the top, the lamp on (23:30)"),
  TEXT("the sickness rises: out of the mist within 40 s or down (lost time, the night's danger); the lamp sags, the counter climbs"),[this,GoDown,LookTop]
 {
  GoDown(12,23.5,2.9,true,[this,LookTop](const FVector2D& Top)
  {
   if(auto* F=Session())if(F->Happenings)F->Happenings->DevRedHill(FString(),false);
   LookTop(Top,2.6);
   Tell(true,TEXT("In the red mist. Walk down out of it before forty seconds, or stay."),7);
  });
 });
 E.AddFreeform(Group,TEXT("M, the red light: in the middle of the mist, 3.5 m from the top (23:30)"),
  TEXT("nine seconds in the middle: a 1.5 s warning, then taken (through the gate and the night's danger), or it goes on round"),[this,GoDown,LookTop]
 {
  GoDown(3.5,23.5,2.9,false,[this,LookTop](const FVector2D& Top)
  {
   if(auto* F=Session())if(F->Happenings)F->Happenings->DevRedHill(FString(),false);
   LookTop(Top,2.6);
   Tell(true,TEXT("In the middle of the mist. Stay nine seconds, or step out."),7);
  });
 });
 E.AddFreeform(Group,TEXT("M, the red light: the stripe by daylight, the morning after (07:30)"),
  TEXT("the line of dead grass up the slope, laid the night before; walk up beside it for the daylight record"),[this,GoDown,LookTop]
 {
  GoDown(70,7.5,9.,false,[this,LookTop](const FVector2D& Top)
  {
   auto* F=Session();if(!F||!F->Happenings)return;
   F->Happenings->DevRedHill(FString(),false,FS47FreeformSession::NightOf(F->Clock()));
   LookTop(Top,0);
   Tell(true,TEXT("The morning after. The stripe runs up the slope to the top."),7);
  });
 });
}
