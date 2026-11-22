#include "S47DevFreeform.h"
#include "S47DevEvents.h"
#include "S47Drive.h"
#include "S47Flashlight.h"
#include "S47Freeform.h"
#include "S47Happenings.h"
#include "S47Haulroad.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47RoadTerrain.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47HaulroadDev,Log,All);

// F10 "Scenarios" (SCEN-HAULROAD-20261122, S47Haulroad.h): scenario N, the road for the trucks, forced on the game's own next open night (36 to
// 46) at its hour: in the truck coming down the highway, on foot at the pull-off, by day at their holes in the east wash; and back to its
// own draw. The forcing is FS47Happenings::DevHaulroad (the test's); nothing here is saved beyond what the scenario keeps.
namespace S47HaulroadDevLocal
{
 // The scenario's night at Hour (the night's hours: 24 is midnight, 34 ten the next morning): this game's night when it is one of 36 to
 // 46 and the hour is still ahead, else the next of them. False past night 46.
 bool ToNight(FS47FreeformSession& F,double Hour,int32& OutNight)
 {
  for(int32 N=FMath::Max(FS47Haulroad::FirstNight,FS47FreeformSession::NightOf(F.Clock()));N<=FS47Haulroad::LastNight;++N)
  {
   const double Target=N*86400.+(Hour-24.)*3600.;
   if(Target<F.Clock())continue;
   if(Target>F.Clock())F.TestAdvance(Target-F.Clock());
   OutNight=N;return true;
  }
  return false;
 }
}

void FS47DevFreeform::AddHaulroad(FS47DevEvents& E)
{
 using namespace S47HaulroadDevLocal;
 static const TCHAR* const G=TEXT("Scenarios");
 // Forced and at its hour, then the line's own.
 const auto Force=[this](double Hour,bool bMet,TFunction<void(int32)> Then)
 {
  FS47FreeformSession* F=Session();
  if(!F||!F->Happenings||!M->World||!M->Web||!M->Player){Tell(false,TEXT("Freeform only"));return;}
  ClearRunning();
  int32 N=0;
  if(!ToNight(*F,Hour,N)){Tell(false,TEXT("Past night 46: the road's nights are over in this game."));return;}
  F->Happenings->DevHaulroad(true,bMet);
  UE_LOG(LogS47HaulroadDev,Display,TEXT("S47: F10 haulroad: night %d at %.1f, forced%s"),N,FMath::Fmod(Hour,24.),bMet?TEXT(", met once"):TEXT(""));
  Then(N);
 };
 E.AddFreeform(G,TEXT("N, road south of Caliche: in the truck, 23:00"),TEXT("its next night (36 to 46) forced; southbound on the highway 600 m short of the pull-off: the CB keys, the engine quits and catches, jackrabbits, their eyes in the lights; stop and wait, or get out"),[this,Force]
 {
  Force(23.,false,[this](int32 N)
  {
   FVector2D Pl;
   if(!Session()->Happenings->HaulroadAt(0,Pl)){Tell(false,TEXT("the pull-off south of Caliche is not on the list of places"));return;}
   if(M->World->bDriving)M->World->StopDriving();
   const double X=-1.8,Z=Pl.Y-600.;
   FS47TripOpts O;O.AtPos=FVector(8000+X,S47RoadTerrain::SurfaceY(X,Z),Z);O.AtHeading=UE_DOUBLE_PI;O.Leg=TEXT("road");
   M->World->StartTrip(TEXT("road"),TEXT("diner"),O);
   Tell(true,FString::Printf(TEXT("Night %d, 23:00. Drive south: the pull-off is 600 m ahead on the left. Stop near it and wait, or get out with the lamp."),N),9);
  });
 });
 E.AddFreeform(G,TEXT("N, road south of Caliche: on foot at the pull-off, 23:30"),TEXT("its next night forced; 20 m up the shoulder, the lamp in hand and off: keep still and they come nearer, move and they run for the brush, go at one and they all run"),[this,Force]
 {
  Force(23.5,false,[this](int32 N)
  {
   ToPlace(FS47Haulroad::Places[0],-20,-1,-1,[this,N]
   {
    FVector2D Pl;FVector Look;
    if(Session()&&Session()->Happenings&&Session()->Happenings->HaulroadAt(0,Pl)&&Session()->Happenings->DevWorldOf(Pl.X,Pl.Y,Look))AimAt(Look+FVector(0,.6,0));
    if(M->Night&&M->Night->Flashlight){M->Night->Flashlight->bHave=true;M->Night->Flashlight->bOn=false;}
    Tell(true,FString::Printf(TEXT("Night %d, 23:30, on foot by the pull-off south of Caliche. Keep still."),N),8);
   });
  });
 });
 E.AddFreeform(G,TEXT("N, road south of Caliche: their holes in the east wash, 10:00"),TEXT("forced as if they had been met once; by day 10 m from the holes in the wash's bank where their prints lead (E: nothing, walk up to them)"),[this,Force]
 {
  Force(34.,true,[this](int32 N)
  {
   ToPlace(FS47Haulroad::Places[2],10,-1,-1,[this,N]
   {
    FVector2D Den;FVector Look;
    if(Session()&&Session()->Happenings&&Session()->Happenings->HaulroadAt(1,Den)&&Session()->Happenings->DevWorldOf(Den.X,Den.Y,Look))AimAt(Look+FVector(0,.3,0));
    Tell(true,FString::Printf(TEXT("The morning after night %d, at the dry wash past the line shack."),N),7);
   });
  });
 });
 E.AddFreeform(G,TEXT("N, road south of Caliche: back to its own draw"),TEXT("the forcing off; the scenario's state as a new game's"),[this]
 {
  FS47FreeformSession* F=Session();
  if(!F||!F->Happenings){Tell(false,TEXT("Freeform only"));return;}
  F->Happenings->DevHaulroad(false);
  Tell(true,TEXT("The road for the trucks keeps to its own nights again."),5);
 });
}
