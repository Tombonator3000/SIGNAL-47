#include "S47DevFreeform.h"
#include "S47DevEvents.h"
#include "S47Drive.h"
#include "S47EventPlaces.h"
#include "S47Freeform.h"
#include "S47Happenings.h"
#include "S47LandLineShack.h"
#include "S47Main.h"
#include "S47OpenLand.h"
#include "S47Places.h"
#include "S47RoadTerrain.h"
#include "S47Siege.h"
#include "S47TownSites.h"
#include "S47Walker.h"
#include "S47World.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47SiegeDev,Log,All);

// F10, "Scenarios J to N (after night 30)": scenario L, the siege at the Baca place (SCEN-SIEGE-20261122, S47Siege.h). Each line forces the
// siege's night where it is told (FS47Happenings::DevSiege, as the game test does: the night a siege's, its rules live), moves the clock to
// its hour and puts the player in its shelter: the truck standing in front of the place, or the line shack's room. What then comes is the
// scenario's own, with every rule asked (the tiers, the night's count, the taking's gate). Nothing here is saved in a developer run.
void FS47DevFreeform::AddSiege(FS47DevEvents& E)
{
 static const TCHAR* const G=TEXT("Scenarios J to N (after night 30)");
 // The night (34 to 45: the one it is if it is one of them, else 35) at this clock hour of it (22.67 is 22:40; past midnight 25 and on).
 const auto ToNight=[this](double NightHour)->int32
 {
  auto* F=Session();if(!F)return 0;
  int32 N=FMath::Clamp(FS47FreeformSession::NightOf(F->Clock()),FS47Siege::FirstNight,FS47Siege::LastNight);
  if(FS47FreeformSession::NightOf(F->Clock())<FS47Siege::FirstNight)N=FS47Siege::FirstNight+1;
  double Target=N*86400.+(NightHour-24.)*3600.;
  while(Target<=F->Clock()&&N<FS47Siege::LastNight){++N;Target+=86400.;}
  if(Target>F->Clock())F->TestAdvance(Target-F->Clock());
  return FS47FreeformSession::NightOf(F->Clock());
 };
 // The truck put down in front of the place, facing it, the player at the wheel (as -S47SiegeTest does).
 const auto InTruck=[this,ToNight](const FString& Place,double NightHour)
 {
  auto* F=Session();if(!F||!F->Happenings||!F->EventPlaces||!M->World){Tell(false,TEXT("Freeform only"));return;}
  double X=0,Z=0,Heading=0;
  if(Place==TEXT("baca")){const S47TownSites::FSite* S=S47TownSites::Find(TEXT("baca"));if(!S){Tell(false,TEXT("the Baca place is not in this world"));return;}const FVector2D R=S47TownSites::ToRoad(*S,-8.,18.);X=R.X;Z=R.Y;}
  else if(Place==TEXT("shack")){double Sx=440,Sz=930;if(F->Places)F->Places->Spot(TEXT("shack"),Sx,Sz);X=Sx-11;Z=Sz+1;Heading=-UE_DOUBLE_PI/2;}
  else{const FS47EventPlace* P=F->EventPlaces->Find(Place);if(!P){Tell(false,Place+TEXT(" is not on the list of places"));return;}X=P->X+9;Z=P->Z;Heading=UE_DOUBLE_PI/2;}
  ClearRunning();
  if(M->World->bDriving)M->World->StopDriving();
  const int32 N=ToNight(NightHour);
  F->Happenings->DevSiege(Place);
  FS47TripOpts O;O.AtPos=FVector(8000+X,S47RoadTerrain::SurfaceY(X,Z),Z);O.AtHeading=Heading;O.Leg=TEXT("road");
  M->World->StartTrip(TEXT("road"),TEXT("diner"),O);
  UE_LOG(LogS47SiegeDev,Display,TEXT("S47: F10 siege: in the truck at %s, night %d"),*Place,N);
  Tell(true,FString::Printf(TEXT("Night %d, in the truck at %s. Sit still a few seconds: they come where you are not looking."),N,*FS47Siege::PlaceWords(Place)),9);
 };
 E.AddFreeform(G,TEXT("Siege at the Baca place: in the truck, 22:40"),TEXT("night 35 or the one it is (34 to 45); the truck in front of his porch, facing the house; his roof, the hood, the two windows"),[InTruck]{InTruck(TEXT("baca"),22.67);});
 E.AddFreeform(G,TEXT("Siege at the Baca place: the last half hour, 03:31"),TEXT("in the truck at Baca's; everything comes sooner until 04:00, then they are gone (stay: dawn)"),[InTruck]{InTruck(TEXT("baca"),27.52);});
 E.AddFreeform(G,TEXT("Siege at the trailer in town: in the truck, 22:40"),TEXT("the seed's town place for it; no shotgun there, no other light: lights out and still and they go by"),[InTruck]{InTruck(TEXT("h08"),22.67);});
 E.AddFreeform(G,TEXT("Siege at the line shack: in the truck, 22:40"),TEXT("west of the shack, facing it; get out and go in to shutter it (its room's own hour is from 01:00)"),[InTruck]{InTruck(TEXT("shack"),22.67);});
 E.AddFreeform(G,TEXT("Siege at the line shack: in its room, 01:05"),TEXT("on foot in the one room: the window, the doorway and the back door; board the window, pull the door to, bar the back door"),[this,ToNight]
 {
  auto* F=Session();if(!F||!F->Happenings){Tell(false,TEXT("Freeform only"));return;}
  if(!S47LandLineShack::Available()){Tell(false,TEXT("the line shack's model is not in this build: it has no room"));return;}
  double Sx=440,Sz=930;if(F->Places)F->Places->Spot(TEXT("shack"),Sx,Sz);
  const int32 N=ToNight(25.08);
  F->Happenings->DevSiege(TEXT("shack"));
  const FString Leg=S47OpenLand::LegFor(TEXT("road"),Sx,Sz);
  const FVector At=S47OpenLand::FromRoad(Leg,Sx+.4,Sz-.2);
  FStage Stage;Stage.Area=Leg==TEXT("road")?FString(TEXT("diner")):Leg;Stage.Where=[At]{return FVector2D(At.X,At.Z);};Stage.Yaw=S47OpenLand::Turned(TEXT("road"),Leg,UE_DOUBLE_PI/2);
  Go(Stage,[this,N]{Tell(true,FString::Printf(TEXT("Night %d, 01:05, in the line shack. The board leans under the window, the plank by the back door."),N),9);});
 });
 E.AddFreeform(G,TEXT("Siege: Baca's call, the evening of it (20:30)"),TEXT("the second call, with more words, on the CB in the truck or from Dale on the walkie"),[this,ToNight]
 {
  auto* F=Session();if(!F||!F->Happenings){Tell(false,TEXT("Freeform only"));return;}
  const int32 N=ToNight(20.5);
  F->Happenings->DevSiege(TEXT("baca"));
  Tell(true,FString::Printf(TEXT("Night %d, 20:30: Baca calls within a minute or two (the CB in the truck, or Dale)."),N),8);
 });
 E.AddFreeform(G,TEXT("Siege: as before (not forced)"),TEXT("the night and the place the game's own again; the siege state of this session cleared"),[this]
 {
  auto* F=Session();if(!F||!F->Happenings){Tell(false,TEXT("Freeform only"));return;}
  F->Happenings->DevSiegeOff();Tell(true,TEXT("The siege is the game's own again."),6);
 });
}
