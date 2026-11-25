#include "S47Openings.h"
#include "S47GearEdge.h"
#include "S47SaroClip.h"
#include "S47LoopWeek1.h"
#include "S47EconFollow.h"
#include "S47PhotoOwn.h"
#include "S47Audio.h"
#include "S47CloseEncounter.h"
#include "S47Drive.h"
#include "S47FarmSite.h"
#include "S47Flow.h"
#include "S47Flashlight.h"
#include "S47Freeform.h"
#include "S47FreeformWorld.h"
#include "S47Glimpses.h"
#include "S47Inter.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47Three.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "S47Attention.h"
#include "S47Weather.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "HAL/IConsoleManager.h"
#include "Misc/PackageName.h"
#include "CoreGlobals.h"
#include "UObject/GarbageCollection.h"

namespace S47OpeningsLocal
{
 // ECON-FOLLOW-20261122 (S47EconFollow.h): every offer there is, the two of ECON-FOLLOW last (Def finds them, so that a save keeps one
 // bought whatever the switches say), and the list as it stands for the switches (Defs, DefsFor: each on it only while its switch is on).
 const TArray<FS47KitOffer>& All();
 bool IsWinch(const FS47KitOffer& O){return O.Id&&FCString::Strcmp(O.Id,TEXT("truck_winch"))==0;}
 bool IsWorkLights(const FS47KitOffer& O){return O.Id&&FCString::Strcmp(O.Id,TEXT("truck_worklights"))==0;}
 // FLASHLIGHT-20261124: the two hand-lamp offers stand on the list only while s47.light.Flashlight is on
 bool IsHandLamp(const FS47KitOffer& O){return O.Id&&FS47Openings::HandLamp(O.Id);}
 TArray<FS47KitOffer> ListFor(bool bWinch,bool bWorkLights,bool bLamps)
 {
  TArray<FS47KitOffer> Out;
  for(const FS47KitOffer& O:All())if((bWinch||!IsWinch(O))&&(bWorkLights||!IsWorkLights(O))&&(bLamps||!IsHandLamp(O)))Out.Add(O);
  return Out;
 }
}
const TArray<FS47KitOffer>& FS47Openings::Defs(){return DefsFor(S47EconFollow::Winch(),S47EconFollow::WorkLights());}
const TArray<FS47KitOffer>& FS47Openings::DefsFor(bool bWinch,bool bWorkLights)
{
 // (made once each: asked every frame by some). FLASHLIGHT-20261124: and with the hand lamps or without them, as s47.light.Flashlight stands
 using S47OpeningsLocal::ListFor;
 static const TArray<FS47KitOffer> Lists[8]={ListFor(false,false,false),ListFor(true,false,false),ListFor(false,true,false),ListFor(true,true,false),
  ListFor(false,false,true),ListFor(true,false,true),ListFor(false,true,true),ListFor(true,true,true)};
 return Lists[(bWinch?1:0)|(bWorkLights?2:0)|(HandLampsListed()?4:0)];
}
bool FS47Openings::HandLamp(const FString& Id){return Id==TEXT("lamp_6v")||Id==TEXT("lamp_parts");}
bool FS47Openings::HandLampsListed(){return FS47Flashlight::FlashlightOn();}
const TArray<FS47KitOffer>& S47OpeningsLocal::All()
{
 static const TArray<FS47KitOffer> Table={
  // SPOTLIGHT-ROLE-20261118 (Tom, 18 November): the spotlight is for looking, the lamps and the bar below are for driving.
  {TEXT("spotlight"),TEXT("Hand spotlight on the roll bar"),35,TEXT("one branch of the array back in service, so the stores will talk to you"),TEXT("Aim it with F from the cab. For searching a field, a barn door or the sky; not for the road. It throws light a long way, and it can be seen from a long way off.")},
  {TEXT("cot"),TEXT("Field cot in the truck"),20,TEXT("any field record kept"),TEXT("Sleep out at any place on your map. There is no door out there, and you will not sleep through much.")},
  {TEXT("magnetometer"),TEXT("Survey magnetometer, used"),40,TEXT("a place found out on the land, or marks at a site kept as a record"),TEXT("On foot, the needle pulls toward marks, gear and places you haven't checked yet, and it gives a reading on what you find. It can't tell you what they are.")},
  {TEXT("logger2"),TEXT("Second field logger and contact pickups"),45,TEXT("THE REPEATED INTERVAL concluded, with the first logger on loan"),TEXT("Makes the two-site test on VISITORS AROUND THE BASE possible: the roof and a field post at the same minute.")},
  {TEXT("film"),TEXT("Fast film and a better lens"),30,TEXT("a photograph with a figure in it"),TEXT("One extra roll, fast enough for poor light, and $5 more for each registered incident.")},
  // GEIGER-20261108: not a counter yet, a part of one. The player builds it at the bench (FS47Workshop "geiger", S47Happenings.h).
  {TEXT("geiger_tube"),TEXT("Geiger-Muller tube and a meter movement"),25,TEXT("any field record kept: a place, marks, or scorched ground"),TEXT("Parts, not a counter. Build one at the CALIBRATION / REPAIR bench: a recorder housing, a lead and a dry cell. On foot it ticks; over burned or pressed ground it ticks faster.")},
  {TEXT("alarm"),TEXT("Yard lights and alarm horn"),60,TEXT("the county on speaking terms with the station"),TEXT("Goes off when anything comes within fifty yards of the station. It warns you and stops nothing. Sometimes it goes dead in the middle of an alarm; a fuse at its box fixes it.")},
  // M7 (C): two dear ones late in the month (S47OpeningsLocal::Late), so that a careful budget has something worth saving for in weeks 3
  // and 4. FS47FreeformSession::KitWaits opens them from day 15 (the county's surplus sale).
  {TEXT("transfer"),TEXT("Automatic transfer switch for the backup generator"),90,TEXT("the county's surplus sale, from day 15"),TEXT("When the feeder fails, it throws the backup generator in by itself, from its own tank or a can in stock. You hear it clunk over from anywhere in the building."),3},
  {TEXT("array_alarm"),TEXT("Trip wires along the antenna field"),110,TEXT("the yard alarm fitted, and the county's surplus sale from day 15"),TEXT("Wires the yard alarm out along the dishes: the horn goes for anything among the antennas, not only at the yard. It still stops nothing, and out there it is easier to knock out."),3},
  // M7 (Tom, 9 November): the truck you have, made better, not a new one (FS47Outfit). Felt in the driving and in what it carries.
 // CHAIN-2-20261109: from week 2 each waits for something brought in from the field as well (FS47FreeformSession::KitWaits).
  {TEXT("truck_tires"),TEXT("Mud-and-sand tires for the truck"),45,TEXT("a week on the job (day 8), when the county signs for tires, and a field record kept out on the land"),TEXT("More grip and more speed on gravel and dirt, and the wheels dig in half as fast in sand. The blacktop is no different."),2},
  {TEXT("truck_rack"),TEXT("Bed rack and tie-downs for the truck"),40,TEXT("a week on the job (day 8) and something brought back from out on the land"),TEXT("A parcel from the counters can be more than twice as big: twenty items in the rack instead of eight."),2},
  {TEXT("truck_tank"),TEXT("Auxiliary tank behind the cab"),55,TEXT("a week on the job (day 8) and a field record kept out on the land"),TEXT("Six units of fuel instead of four: about 72 km between pumps instead of 48. A full fill costs more."),2},
  // JEEP2-LAMPS-20261118 (Tom, 18 November): the truck's extra lamps are bought here and only then fitted (FS47Outfit::LampsFor,
  // FS47Truck::SetAuxLamps: the modelled parts SM_Jeep2_DrivingLamps and SM_Jeep2_RoofBar). They burn with the headlights.
  {TEXT("truck_lamps"),TEXT("Driving lamps for the truck"),40,TEXT("a week on the job (day 8) and a field record kept out on the land"),TEXT("For driving. Two lamps on the front bumper. With the headlights on they light the road and both verges just ahead of the truck, low and wide."),2},
  {TEXT("truck_lightbar"),TEXT("Roof light bar for the truck"),75,TEXT("a week on the job (day 8) and a field record kept out on the land"),TEXT("For driving. Four lamps on the roll bar. With the headlights on you see about twice as far down the road."),2},
  {TEXT("truck_engine"),TEXT("Engine rebuild with a four-barrel carburetor"),75,TEXT("a week on the job (day 8) and two kinds of record kept out on the land at night"),TEXT("The truck pulls harder from a stand and runs faster on every road, and drinks about a tenth more fuel."),2},
  // and field gear that opens the night: what a better ear and a better eye can bring back
  {TEXT("field_recorder"),TEXT("Better field recorder and a gun microphone"),60,TEXT("a week on the job (day 8) and a cassette recorded out in the field"),TEXT("The tape hears twice as far, 140 m instead of 70, and catches what is out there from farther off. The cassettes cost the same."),2},
  {TEXT("night_camera"),TEXT("Image intensifier for the field camera"),85,TEXT("a week on the job (day 8) and the fast film in hand"),TEXT("Surplus night glass on the lens: the film sees far more in the dark than your eye does. It won't invent anything; it only shows what was really there."),2},
  // CAMERA-UPGRADES-20261116 (Tom 16 November; S47CameraKit.h): the field camera's two upgrades, small personal pieces outside the
  // month's money model. The long lens by mail (Western Surplus, a used 135 mm), the flash over the film counter in Caliche.
  {TEXT("zoom_lens"),TEXT("135 mm telephoto lens for the field camera"),55,TEXT("nothing: it is on the Western Surplus catalog"),TEXT("Raised, hold the zoom key (right mouse) for the full 135 mm, or step it with the wheel. Far things stand nearly three times as big in the frame and count from much farther off. The aim is slower and the hand shakes.")},
  {TEXT("flash"),TEXT("Electronic flash unit for the field camera"),32,TEXT("nothing: it is at the film counter in Caliche"),TEXT("F with the camera raised arms it. It lights the dark near you for the picture. The light carries a long way: anything out there with a line to you sees it go off, and knows exactly where you are.")} /* PHOTO-OWN-20261120: WhatOf has the old words */,
  // FLASHLIGHT-20261124 (Tom, 24 November: a better flashlight to buy or make; S47Flashlight.h): by the register at the Caliche gas
  // station with the dry cells, paid over the counter (InTown); the parts as the Geiger tube's, built at the bench (FS47Workshop
  // "lamp_pack"). Small personal pieces outside the month's money model, as the camera's. Only while s47.light.Flashlight is on.
  {TEXT("lamp_6v"),TEXT("Six-volt hand lamp, sealed beam"),18,TEXT("nothing: it is by the register at the Caliche gas station"),TEXT("A square lantern battery under a sealed-beam head and a pistol grip. Its beam reaches about twice as far as the two-cell flashlight and lights a wider path, and a cell lasts most of a night instead of half. It takes the same dry cells. Anything out there sees it as well as any lamp.")},
  {TEXT("lamp_parts"),TEXT("Spare reflector and a second cell holder"),6,TEXT("the six-volt hand lamp in hand"),TEXT("Parts, not a lamp. At the CALIBRATION / REPAIR bench, with an antenna lead, two dry cells and a strip of foil, they make a second cell pack for the six-volt hand lamp: it then burns about a whole night.")},
  {TEXT("rdf"),TEXT("Radio direction finder loop for the truck"),120,TEXT("the county's surplus sale, from day 15, and three kinds of night record from out on the land, or a field time that matched the array to the minute"),TEXT("A loop antenna on the cab roof. At night, sitting in the cab, you can turn it toward anything transmitting within about two miles and hear which direction it's coming from. It can't tell you what is sending."),3},
  // ECON-FOLLOW-20261122 (TODO ECON-FOLLOW-20261109 points 3 and 4; S47EconFollow.h): the truck's own two more, each behind its switch
  // (s47.econ.FollowWorkLights, s47.econ.FollowWinch). The work lights as cheap as the driving lamps; the winch the month's dear buy for
  // the truck, a careful week's whole saldo, at the county's surplus sale with the other late ones.
  {TEXT("truck_worklights"),TEXT("Work lights on the roll bar"),35,TEXT("a week on the job (day 8) and a field record kept out on the land"),TEXT("Four flood lamps that light the ground all round the truck, about thirty feet out, parked or driving. Switched in the cab with the work-lights key. Anything out there can see them from a long way off, and knows where the truck is."),2},
  {TEXT("truck_winch"),TEXT("Electric winch on the front bumper"),95,TEXT("the county's surplus sale, from day 15, and a field record kept out on the land"),TEXT("Stuck in sand or in mud, the truck pulls itself out: the cable to a fence post or a rock, about six minutes, no spade and no tow. Run it from the cargo rack. The motor whines, and in the dark it carries."),3},
 };
 return Table;
}
const FS47KitOffer* FS47Openings::Def(const FString& Id){return S47OpeningsLocal::All().FindByPredicate([&](const FS47KitOffer& O){return Id==O.Id;});}
// LOOP-WEEK1-20261120 (s47.loop.Week1): the driving lamps and the better field recorder from day 4, their field gates as before; their
// Week stays 2, so the catalog's own model (the self-test below) counts them where it did.
int32 FS47Openings::FirstDay(const FString& Id){return FirstDayFor(Id,S47LoopWeek1::On());}
int32 FS47Openings::FirstDayFor(const FString& Id,bool bWeek1)
{
 const auto* O=Def(Id);if(!O)return 1;
 if(bWeek1&&S47LoopWeek1::EarlyKit(Id))return S47LoopWeek1::EarlyKitDay;
 const int32 Day=(FMath::Max(1,O->Week)-1)*7+1;
 return S47GearEdge::KitFromWeek2()&&S47GearEdge::HeldToWeek2(Id)?FMath::Max(Day,S47GearEdge::Week2Day):Day; // GEAR-EDGE-20261124 (s47.loop.KitFromWeek2): the logger from day 8
}
const TCHAR* FS47Openings::WaitsFor(const FS47KitOffer& O,bool bWeek1)
{
 if(bWeek1&&O.Id&&FCString::Strcmp(O.Id,TEXT("truck_lamps"))==0)return TEXT("four days on the job (day 4) and a field record kept out on the land");
 if(bWeek1&&O.Id&&FCString::Strcmp(O.Id,TEXT("field_recorder"))==0)return TEXT("four days on the job (day 4) and a cassette recorded out in the field");
 return O.Waits;
}
const TCHAR* FS47Openings::WaitsOf(const FS47KitOffer& O){return WaitsFor(O,S47LoopWeek1::On());}
const TCHAR* FS47Openings::Kind(const FString& Id)
{
 // D45-20261110: the truck and what rides on it, the gear carried on foot, and what is fitted at the station
 if(Id==TEXT("spotlight")||Id==TEXT("cot")||Id==TEXT("rdf")||Id.StartsWith(TEXT("truck_")))return TEXT("TRUCK");
 if(Id==TEXT("alarm")||Id==TEXT("transfer")||Id==TEXT("array_alarm"))return TEXT("STATION");
 return Def(Id)?TEXT("FIELD"):TEXT("");
}
bool FS47Openings::ByMail(const FString& Id)
{
 return Id==TEXT("magnetometer")||Id==TEXT("film")||Id==TEXT("field_recorder")||Id==TEXT("night_camera")||Id==TEXT("zoom_lens");
}
bool FS47Openings::InTown(const FString& Id){return Id==TEXT("flash")||HandLamp(Id);} // FLASHLIGHT-20261124: the hand lamps by the register
// PHOTO-OWN-20261120: what an offer says of itself; the flash's without its pay unless s47.photo.LateTitle is 0
// C4A-SECURITY-LIGHTS-20261122: the yard alarm's as it is with s47.saro.SecurityLights on: what the floods do, and what they cost
namespace S47OpeningsLocal
{
 // T16-POWER-20261124 (T16-17 point 1: what the money buys says what it opens): the winch's words name the two waters whose churned mud
 // bogs the truck (FS47TruckCare::MudAt, the same switch as the winch). s47.econ.WinchSaysWhere 1; 0 the old words.
 TAutoConsoleVariable<int32> CvWinchWhere(TEXT("s47.econ.WinchSaysWhere"),1,TEXT("T16-POWER-20261124: the winch's stores-list words name where it is wanted: the mud round the stock tank on the old grade and the salt lick's trough. 1 on, 0 the old words."));
 const TCHAR* const WinchWhereWhat=TEXT("Stuck in sand or in mud, the truck pulls itself out: the cable to a fence post or a rock, about six minutes, no spade and no tow. Run it from the cargo rack. The ground round the stock tank on the old grade and the salt lick's trough is churned to mud now; without the winch a truck bogged there is a long dig with the spade, or the county's tow. The motor whines, and in the dark it carries.");
 const TCHAR* const AlarmFloodsWhat=TEXT("Floodlights high on the station's walls, each on its own motion sensor, and an alarm horn over the control room's service door. After dark the floods throw a hard white light on whatever moves in the yard, you too, and they can be seen from a long way off; a switch at the alarm box puts them out. The horn goes for anything within fifty yards of the station. It warns you and stops nothing. Sometimes it goes dead in the middle of an alarm; a fuse at its box fixes it.");
}
const TCHAR* FS47Openings::WhatOf(const FS47KitOffer& O)
{
 if(O.Id&&FCString::Strcmp(O.Id,TEXT("flash"))==0)return S47PhotoOwn::FlashBlurb(S47PhotoOwn::LateTitle());
 if(O.Id&&FCString::Strcmp(O.Id,TEXT("alarm"))==0&&FS47YardAlarm::Lights())return S47OpeningsLocal::AlarmFloodsWhat;
 if(S47OpeningsLocal::IsWinch(O)&&S47OpeningsLocal::CvWinchWhere.GetValueOnAnyThread()!=0)return S47OpeningsLocal::WinchWhereWhat; // T16-POWER-20261124
 return O.What;
}
bool FS47Openings::CameraKit(const FString& Id){return Id==TEXT("zoom_lens")||Id==TEXT("flash");}
namespace S47OpeningsLocal
{
 // The late, dear ones (from day 15): what a full budget in weeks 3 and 4 can go on.
 bool Late(const FString& Id){const auto* O=FS47Openings::Def(Id);return O&&O->Week>=3;}
 // The trip wires along the antenna field: this close to a dish counts as among them.
 constexpr double DishReach=14;
 constexpr float ArrayKnockedOutChance=.45f;
 // GEAR-EDGE-20261124 (s47.gear.Edge): the yard alarm reaches a fifth farther (earlier warning), the trip wires are knocked out a quarter
 // less often (S47GearEdge's table; 0: Reach and ArrayKnockedOutChance as they were)
 double AlarmReach(){return FS47YardAlarm::Reach*(1.+S47GearEdge::Frac(TEXT("alarm")));}
 float ArrayOutChance(){return ArrayKnockedOutChance*float(1.-S47GearEdge::Frac(TEXT("array_alarm")));}
}
bool FS47Openings::SelfTest(TArray<FString>& Lines)
{
 bool OK=true;
 const auto Check=[&](bool B,const TCHAR* Why){OK&=B;Lines.Add(FString::Printf(TEXT("%s openings: %s"),B?TEXT("PASS"):TEXT("FAIL"),Why));};
 {
  // SPOTLIGHT-ROLE-20261118: the spotlight is for looking, the two lamp sets for the road
  const auto* S=Def(TEXT("spotlight"));const auto* L=Def(TEXT("truck_lamps"));const auto* B=Def(TEXT("truck_lightbar"));
  Check(S&&L&&B&&S->Price==35&&S->Week<=1&&FString(S->What).Contains(TEXT("Aim it"))&&FString(S->What).Contains(TEXT("not for the road"))
   &&FString(L->What).StartsWith(TEXT("For driving"))&&FString(B->What).StartsWith(TEXT("For driving")),TEXT("SPOTLIGHT-ROLE: the $35 hand spotlight is aimed for looking, not for the road; the driving lamps and the light bar say they are for driving"));
 }
 // ECON-FOLLOW-20261122: the M7 money model below is the list as it was (both ECON-FOLLOW switches off); the two of ECON-FOLLOW are
 // S47EconFollow::SelfTest's, with the list as the switches leave it
 const TArray<FS47KitOffer>& Base=DefsFor(false,false);
 TSet<FString> Ids;bool bWords=true;int32 Total=0,LateTotal=0,LateCount=0,Cheapest=1000000,MidTotal=0,MidCount=0,MidDearest=0,MidCheapest=1000000,EarlyDearest=0;
 for(const auto& O:Base)
 {
  Ids.Add(O.Id);bWords&=O.Price>0&&FCString::Strlen(O.Waits)>3&&FCString::Strlen(O.What)>10;
  if(CameraKit(O.Id)||HandLamp(O.Id))continue; // CAMERA-UPGRADES-20261116: small personal pieces, outside the month's money model (checked below); FLASHLIGHT-20261124 the hand lamps too
  if(S47OpeningsLocal::Late(O.Id)){LateTotal+=O.Price;++LateCount;Cheapest=FMath::Min(Cheapest,O.Price);}
  else if(O.Week==2){MidTotal+=O.Price;++MidCount;MidDearest=FMath::Max(MidDearest,O.Price);MidCheapest=FMath::Min(MidCheapest,O.Price);}
  else{Total+=O.Price;EarlyDearest=FMath::Max(EarlyDearest,O.Price);}
 }
 {
  bool bAll=true;TSet<FString> Every;for(const auto& O:DefsFor(true,true)){Every.Add(O.Id);const FS47KitOffer* D=Def(O.Id);bAll&=O.Price>0&&FCString::Strlen(O.Waits)>3&&FCString::Strlen(O.What)>10&&D&&D->Price==O.Price&&D->Week==O.Week;}
  Check(Ids.Num()==Base.Num()&&bWords&&bAll&&Every.Num()==DefsFor(true,true).Num(),TEXT("each has a price, what it waits for, and what it does"));
 }
 // D45-20261110: each stands on OPS SUPPLIES under one of three kinds
 {
  int32 Trucks=0,Fields=0,Stations=0;
  for(const auto& O:Base){const FString K=Kind(O.Id);Trucks+=K==TEXT("TRUCK")?1:0;Fields+=K==TEXT("FIELD")?1:0;Stations+=K==TEXT("STATION")?1:0;}
  int32 Follow=0;for(const auto& O:DefsFor(true,true))Follow+=(!Base.ContainsByPredicate([&O](const FS47KitOffer& B){return FCString::Strcmp(B.Id,O.Id)==0;})&&FString(Kind(O.Id))==TEXT("TRUCK"))?1:0;
  const int32 Lamps=HandLampsListed()?2:0; // FLASHLIGHT-20261124
  Check(Trucks+Fields+Stations==Base.Num()&&Trucks==9&&Fields==8+Lamps&&Stations==3&&Follow==2&&FString(Kind(TEXT("nothing"))).IsEmpty(),TEXT("D45: each offer is tagged TRUCK, FIELD or STATION (ECON-FOLLOW's two more are TRUCK)"));
 }
 Check(Total<=300,TEXT("all the early ones together are about five days' full pay"));
 // M7 (C): the money model for days 1 to 30 leaves $150 to $300 a week unspent in weeks 3 and 4 on two or three cards an evening.
 // M7 (Tom, 9 November, E's model): prices step up by the week; two cards an evening cannot buy all of it in a month.
 Check(LateCount==3&&Cheapest>=90&&LateTotal>=300&&LateTotal<=360,TEXT("M7: three dear late ones from day 15, $90 and up"));
 Check(MidCount==8&&MidCheapest>=40&&MidDearest<=Cheapest&&MidDearest>EarlyDearest&&MidTotal>=400&&MidTotal<=500,TEXT("M7: eight from week 2 (the truck with its two lamp sets, and the better field gear), dearer together than the early ones and each cheaper than the late"));
 Check(FirstDay(TEXT("truck_engine"))==8&&FirstDay(TEXT("rdf"))==15&&FirstDay(TEXT("cot"))==1,TEXT("M7: week 2 opens on day 8, week 3 on day 15"));
 {
  // TOWN-SHOPS-20261114: the operator's own field gear by mail; the station's parts (the Geiger tube), the truck and the station stay at OPS
  int32 Mail=0;bool bOwn=true;for(const auto& O:DefsFor(true,true))if(ByMail(O.Id)){++Mail;bOwn&=FString(Kind(O.Id))==TEXT("FIELD");}
  {const auto* Z=Def(TEXT("zoom_lens"));const auto* F=Def(TEXT("flash"));
   Check(Z&&F&&Z->Price>=40&&Z->Price<=70&&F->Price>=20&&F->Price<=40&&Z->Week==1&&F->Week==1&&InTown(TEXT("flash"))&&!ByMail(TEXT("flash"))&&!InTown(TEXT("zoom_lens"))&&CameraKit(TEXT("flash"))&&!CameraKit(TEXT("film")),
    TEXT("CAMERA-UPGRADES: the long lens ($40-70) by mail and the flash ($20-40) at the film counter, from the first week"));}
  Check(Mail==5&&bOwn&&!ByMail(TEXT("geiger_tube"))&&!ByMail(TEXT("logger2"))&&!ByMail(TEXT("truck_rack"))&&!ByMail(TEXT("alarm")),TEXT("TOWN-SHOPS: five pieces of personal field gear (with the long lens) come by mail, not from OPS; the Geiger tube, the logger, the truck and the station stay"));
 }
 { // FLASHLIGHT-20261124 (s47.light.Flashlight): the two hand-lamp offers, by the register in Caliche, cheap, on the list only with the switch on
  const auto* H=Def(TEXT("lamp_6v"));const auto* P=Def(TEXT("lamp_parts"));
  const auto Listed=[](const TCHAR* Id){return Defs().ContainsByPredicate([Id](const FS47KitOffer& O){return FCString::Strcmp(O.Id,Id)==0;});};
  Check(H&&P&&H->Price>=12&&H->Price<=25&&P->Price<H->Price&&P->Price<=10&&H->Week==1&&P->Week==1&&InTown(TEXT("lamp_6v"))&&InTown(TEXT("lamp_parts"))&&!ByMail(TEXT("lamp_6v"))
   &&FString(Kind(TEXT("lamp_6v")))==TEXT("FIELD")&&HandLamp(TEXT("lamp_parts"))&&!HandLamp(TEXT("flash"))&&Listed(TEXT("lamp_6v"))==HandLampsListed()&&Listed(TEXT("lamp_parts"))==HandLampsListed(),
   TEXT("FLASHLIGHT: the six-volt hand lamp ($12-25) and its pack's parts (up to $10) by the register in Caliche, on the list only with s47.light.Flashlight on"));
 }
 if(HandLampsListed())
 { // FLASHLIGHT-20261124: the lamp over the register from day one, its parts only after it, neither from OPS; both kept by a Continue
  FS47FreeformSession S(nullptr);S.Begin(nullptr);
  const bool bPartsWait=!S.KitWaits(TEXT("lamp_parts")).IsEmpty()&&!S.BuyKitAtCounter(TEXT("lamp_parts"));
  const int32 Cash=S.Budget();
  const bool bLamp=S.KitWaits(TEXT("lamp_6v")).IsEmpty()&&!S.BuyKit(TEXT("lamp_6v"))&&S.BuyKitAtCounter(TEXT("lamp_6v"))&&S.HasKit(TEXT("lamp_6v"))&&S.Budget()==Cash-Def(TEXT("lamp_6v"))->Price&&!S.BuyKitAtCounter(TEXT("lamp_6v"));
  const bool bParts=S.KitWaits(TEXT("lamp_parts")).IsEmpty()&&S.BuyKitAtCounter(TEXT("lamp_parts"))&&S.HasKit(TEXT("lamp_parts"));
  FS47FreeformSession Again(nullptr);Again.Begin(S47J::Read(S47J::Write(S.Save())));
  Check(bPartsWait&&bLamp&&bParts&&Again.HasKit(TEXT("lamp_6v"))&&Again.HasKit(TEXT("lamp_parts")),
   TEXT("FLASHLIGHT: the six-volt lamp is paid over the register from the first day, once; its parts only after it; OPS sells neither; both survive a Continue"));
 }
 bool bTruck=true;for(const TCHAR* Truck:{TEXT("truck_tires"),TEXT("truck_rack"),TEXT("truck_tank"),TEXT("truck_engine"),TEXT("truck_lamps"),TEXT("truck_lightbar")})bTruck&=Def(Truck)!=nullptr;
 {const auto* L=Def(TEXT("truck_lamps"));const auto* B=Def(TEXT("truck_lightbar"));
  Check(L&&B&&L->Price==40&&B->Price==75&&L->Week==2&&B->Week==2&&FString(Kind(TEXT("truck_lamps")))==TEXT("TRUCK")&&!ByMail(TEXT("truck_lightbar")),TEXT("JEEP2-LAMPS: the driving lamps ($40) and the roof light bar ($75) are truck upgrades from week 2, at OPS"));}
 Check(bTruck,TEXT("M7: the truck's own upgrades are on the stores list"));
 { // T16-POWER-20261124 (s47.econ.WinchSaysWhere): the winch says where it is wanted, and keeps what it always said
  const FS47KitOffer* W=Def(TEXT("truck_winch"));const FString Said=W?FString(WhatOf(*W)):FString();
  const bool bOn=S47OpeningsLocal::CvWinchWhere.GetValueOnAnyThread()!=0;
  Check(W&&(bOn?Said.Contains(TEXT("stock tank"))&&Said.Contains(TEXT("trough"))&&Said.Contains(TEXT("six minutes"))&&Said.Contains(TEXT("whines")):Said==FString(W->What)),
   TEXT("T16-POWER: the winch's stores-list words name the mud round the stock tank and the trough it is wanted for (s47.econ.WinchSaysWhere)"));
 }
 return OK;
}

// ---------- the truck's spotlight
void FS47TruckLamp::Stop()
{
 bOn=false;
 if(!IsEngineExitRequested()&&!IsGarbageCollecting())if(auto* L=Lamp.Get())L->SetVisibility(false);
}
bool FS47TruckLamp::Kit() const{return TestTruck?TestTruck->bKit:M&&M->Freeform&&M->Freeform->HasKit(TEXT("spotlight"));}
bool FS47TruckLamp::Driven() const{return TestTruck?TestTruck->bDriving:M&&M->World&&M->World->bDriving;}
const FS47DriveController* FS47TruckLamp::Cab() const{return TestTruck?TestTruck->Cab:M&&M->World?M->World->CabDrive():nullptr;}
bool FS47TruckLamp::Toggle()
{
 if(!Kit()||!Driven())return false;
 bOn=!bOn;++Toggles;
 if(M&&M->Audio)M->Audio->Sfx(TEXT("click"),FS47Sound{.Gain=.5f});
 UE_LOG(LogTemp,Display,TEXT("S47: truck spotlight %s"),bOn?TEXT("on"):TEXT("off"));
 return true;
}
bool FS47TruckLamp::Shining() const
{
 if(!bOn||!Kit()||!Driven())return false;
 const auto* D=Cab();
 return D&&D->bEngine;
}
bool FS47TruckLamp::Aims(const FVector& At) const
{
 const auto* D=Cab();
 if(!D)return false;
 return S47CloseEncounter::SpotAims(D->Pos+FVector(0,1.9,0),FVector(-FMath::Sin(D->Heading),0,-FMath::Cos(D->Heading)),At);
}
void FS47TruckLamp::Step(double Dt)
{
 static_cast<void>(Dt);
 if(!M||!M->Freeform||!M->Web||!M->World)return;
 auto* D=M->World->CabDrive();
 const bool bShow=bOn&&M->World->bDriving&&D&&D->bEngine;
 auto* L=Lamp.Get();
 if(!L&&bShow)
 {
  L=NewObject<USpotLightComponent>(M->Web.Get(),TEXT("S47TruckSpot"));L->SetupAttachment(M->Web->GetRootComponent());L->SetMobility(EComponentMobility::Movable);L->RegisterComponent();
  L->SetIntensityUnits(ELightUnits::Candelas);L->SetLightColor(FLinearColor(1,.93f,.78f));L->SetInnerConeAngle(5);L->SetOuterConeAngle(11);L->SetAttenuationRadius(22000);L->SetCastShadows(true);L->SetVolumetricScatteringIntensity(.6f);
  Lamp=L;
 }
 if(!L)return;
 L->SetVisibility(bShow);if(!bShow){L->SetIntensity(0);return;}
 const FVector Forward=FVector(-FMath::Sin(D->Heading),0,-FMath::Cos(D->Heading));
 L->SetWorldLocation(S47Three::ToUE(D->Pos+FVector(0,1.9,0)+Forward*.4));
 L->SetWorldRotation(S47Three::DirToUE(Forward+FVector(0,-.03,0)).Rotation());
 L->SetIntensity(90000.f);
 // Only in the dark does it count against them.
 const double Hour=FMath::Fmod(M->Freeform->Clock(),86400.)/3600.;
 if((Hour>=19||Hour<6)&&LitNight!=M->Freeform->Day()){LitNight=M->Freeform->Day();UE_LOG(LogTemp,Display,TEXT("S47: truck spotlight lit on night %d: the night's draws lean their way"),LitNight);}
}

// ---------- the yard alarm
namespace S47OpeningsLocal
{
 // C4A-SECURITY-LIGHTS-20261122 (S47Openings.h)
 static TAutoConsoleVariable<int32> CVarSecurityLights(TEXT("s47.saro.SecurityLights"),1,
  TEXT("C4A-SECURITY-LIGHTS-20261122: 1 (default) the yard alarm's floodlights on motion sensors over SARO's yard (they light what moves, the player too, ")
  TEXT("and draw attention from week 2) and its horn inside the control room; 0 as before: three warm lamps while the horn sounds everywhere."),ECVF_Default);
 static TAutoConsoleVariable<float> CVarSecurityLightsCd(TEXT("s47.saro.SecurityLightsCd"),8000.f,
  TEXT("C4A-SECURITY-LIGHTS-20261122: each flood head's light, candela (a pair of 150 W PAR38 floods; the walk's sodium heads are 700). 0: they click but give no light."),ECVF_Default);
 // The heads, in SARO's three metres on S47SaroClip's walls: the control room 3.2 m high (x -6.3..6.3, z -4.8..4.8; the service door in
 // its east wall at z 1.1..2.1, the window band in its north wall to 2.75 m), the photo lab 3.0 m (x 12.6..19.2, z -6..1, its door in the
 // west wall at z -1.7..-0.7), the annex 2.8 m (its east wall at x 2.3, z 4.8..10.8, the generator's pocket beyond it). Each is set out and
 // down at the yard: the walk outside the service door is lit from both sides, so a figure there throws two shadows.
 const FS47YardAlarm::FHead Heads[FS47YardAlarm::HeadN]={
  {TEXT("service door"),FVector(6.46,2.95,.4),FVector(1,0,0),FVector(10.5,0,2.5),3.2},
  {TEXT("photo lab west"),FVector(12.44,2.75,.5),FVector(-1,0,0),FVector(8.5,0,1.5),3.0},
  {TEXT("annex east"),FVector(2.46,2.55,9.8),FVector(1,0,0),FVector(9.0,0,11.0),2.8},
  {TEXT("control room north"),FVector(0,2.95,-4.96),FVector(0,0,-1),FVector(0,0,-9.0),3.2},
  {TEXT("photo lab south"),FVector(18.4,2.75,1.16),FVector(0,0,1),FVector(17.5,0,6.0),3.0},
 };
 // the horn: inside the control room, on the east wall over the service door (the wall's inner face at x 6.0, the door's head at 2.12)
 const FVector HornPoint(5.94,2.42,1.6);
 // a quartz-halogen white beside the walk's sodium
 const FLinearColor Halogen(1.f,.95f,.86f);
 constexpr float LensGlow=24.f;
 // GEAR-MODELS-20261115: the floodlight model (ArtSource/Gear20261122, Tools/gear/import_gear.py) for the heads, where this build has it.
 // Its pivot is the wall mount: the wall plate's back face at x 0 and centred on it, pointing +X, Z up; Unreal has the Blender build at
 // (x, -y, z) in cm (README there), so its two lenses' middle is 18.4 cm out from the wall and 13.5 cm over the mount. Each head's At
 // stands 16 cm out from its wall (the old plate's back on the wall's face).
 static TAutoConsoleVariable<int32> CVarFloodModel(TEXT("s47.saro.FloodModel"),1,
  TEXT("GEAR-MODELS-20261115: 1 (default) the yard floods' heads are the Gear20261122 floodlight (twin lamps on a junction box, a wall plate and arm) ")
  TEXT("where this build has /Game/Gear20261122; 0, or a build without it: the boxes as before. Read when SARO's floods are built."),ECVF_Default);
 const TCHAR* const FloodModelPackage=TEXT("/Game/Gear20261122/Floodlight/SM_Floodlight");
 const FVector FloodLensMidCm(18.4,0,13.5);
 constexpr double FloodWallOff=.16,FloodLightOut=.06;
 UStaticMesh* FloodMesh()
 {
  if(!CVarFloodModel.GetValueOnGameThread()||!FPackageName::DoesPackageExist(FloodModelPackage))return nullptr;
  UStaticMesh* Mesh=LoadObject<UStaticMesh>(nullptr,*(FString(FloodModelPackage)+TEXT(".")+FPackageName::GetShortName(FloodModelPackage)),nullptr,LOAD_NoWarn|LOAD_Quiet);
  return IsValid(Mesh)?Mesh:nullptr;
 }
 // the player moving this far between two looks (SenseEvery) is movement to a sensor (about 0.6 m/s)
 constexpr double PlayerStirs=.12;
 // SARO's four roofs, their walls' outer faces and their tops (S47SaroClip's wall table; the self-test holds them to it). The heads'
 // cones run on through them (the photo lab's west head's across the control room and into the annex, the service door's across
 // the photo lab and on into the east wing), and a sensor sees through no wall: what stands under one of them is not in the yard.
 struct FRoof{double X0,X1,Z0,Z1,Top;};
 constexpr int32 RoofN=4;
 constexpr FRoof Roofs[RoofN]={
  {-6.3,6.3,-4.8,4.8,3.2},  // the control room
  {-6.3,2.3,4.8,10.8,2.8},  // the annex (its north wall the control room's south)
  {12.6,19.2,-6.0,1.0,3.0}, // the photo lab
  {20.6,38.6,-5.5,5.5,3.6}, // the east wing
 };
 // A head's cone alone (pure): in front of its wall, within FloodThrow, inside nine tenths of its outer cone; walls not asked.
 bool InCone(const FS47YardAlarm::FHead& H,const FVector& At)
 {
  const FVector D=At-H.At;const double Dist=D.Size();
  if(Dist<.3||Dist>FS47YardAlarm::FloodThrow)return false;
  const FVector Way=D/Dist;
  if(FVector::DotProduct(Way,H.Out)<.05)return false; // behind or along its own wall
  return FVector::DotProduct(Way,(H.Aim-H.At).GetSafeNormal())>=FMath::Cos(FMath::DegreesToRadians(FS47YardAlarm::FloodOuter*.9));
 }
}
bool FS47YardAlarm::Lights(){return S47OpeningsLocal::CVarSecurityLights.GetValueOnGameThread()!=0;}
const FS47YardAlarm::FHead& FS47YardAlarm::Head(int32 I){return S47OpeningsLocal::Heads[FMath::Clamp(I,0,HeadN-1)];}
FVector FS47YardAlarm::BellAt(){return S47OpeningsLocal::HornPoint;}
bool FS47YardAlarm::PhotocellDark(double Hour)
{
 const double H=FMath::Fmod(FMath::Fmod(Hour,24.)+24.,24.);
 return H<6.25||H>=18.25;
}
bool FS47YardAlarm::InYard(const FVector& At)
{
 for(const S47OpeningsLocal::FRoof& R:S47OpeningsLocal::Roofs)if(At.X>R.X0&&At.X<R.X1&&At.Z>R.Z0&&At.Z<R.Z1&&At.Y<R.Top)return false;
 return true;
}
bool FS47YardAlarm::InThrow(int32 I,const FVector& At)
{
 if(I<0||I>=HeadN)return false;
 // the sensors see the yard and the light falls on the yard: nobody moving or standing indoors is sensed or lit (SenseYard, SightWith)
 return S47OpeningsLocal::InCone(Head(I),At)&&InYard(At);
}
double FS47YardAlarm::DrawFor(int32 Night,int32 Draws){return Night>=DrawFrom&&Draws<DrawsPerNight?FloodDraw:0.;}
bool FS47YardAlarm::Floodlit(const FVector& At) const
{
 for(int32 I=0;I<HeadN;++I)if(Floods[I].bOn&&InThrow(I,At))return true;
 return false;
}
int32 FS47YardAlarm::LitHeads() const
{
 int32 N=0;for(const FFlood& Fl:Floods)N+=Fl.bOn?1:0;return N;
}
double FS47YardAlarm::SightWith(const US47Main* Main,const FVector& Feet,double Sight)
{
 if(!Main||!Main->Freeform||!Main->Freeform->YardAlarm||!Lights())return Sight;
 if(FS47FreeformSession::NightOf(Main->Freeform->Clock())<DrawFrom)return Sight; // week 1 has no danger
 return Main->Freeform->YardAlarm->Floodlit(Feet+FVector(0,1.,0))?FMath::Max(Sight,S47Weather::SightMoonMost):Sight;
}
void FS47YardAlarm::Begin(const S47J::FObj& Saved)
{
 Stop();Life=MakeShared<uint8>(0);bDead=Saved.IsValid()&&S47J::Bool(Saved,TEXT("dead"));bNear=false;RingLeft=HornIn=0;
 // C4A-SECURITY-LIGHTS-20261122: the floods' switch (an older save: on); tonight's draws and the sensors start again
 bFloodsOff=Saved.IsValid()&&S47J::Bool(Saved,TEXT("floodsOff"));DrawNight=DrawsTonight=0;SenseIn=0;bPlayerSensed=false;BellNode.Reset();
 if(M&&IsValid(M->Web.Get())&&Scene.Get()!=M->Web.Get())
 {
  bBuilt=false;Lamps.Reset();Box=FS47Obj();
  bFloodsBuilt=false;bHousingsHidden=false;Housings.Reset();Bell=FS47Obj();for(FFlood& Fl:Floods){Fl.Light.Reset();Fl.Lens.Reset();}
 }
}
void FS47YardAlarm::Stop()
{
 Life.Reset();RingLeft=0;BellNode.Reset();
 for(FFlood& Fl:Floods){Fl.bOn=false;Fl.OnIn=-1;Fl.Hold=0;}
 if(IsEngineExitRequested()||IsGarbageCollecting())return;
 for(auto& L:Lamps)if(auto* C=L.Get())C->SetVisibility(false);
 for(FFlood& Fl:Floods)
 {
  if(auto* L=Fl.Light.Get()){L->SetIntensity(0);L->SetVisibility(false);}
  if(auto* D=Fl.Lens.Get())D->SetScalarParameterValue(TEXT("EmissivePower"),0);
 }
}
S47J::FObj FS47YardAlarm::Save() const
{
 auto O=S47J::New();if(bDead)S47J::Set(O,TEXT("dead"),true);if(bFloodsOff)S47J::Set(O,TEXT("floodsOff"),true);return O;
}
bool FS47YardAlarm::Build()
{
 if(bBuilt)return true;
 if(!M||!IsValid(M->Web.Get())||!M->Web->IsLoaded()||M->Web->Area()!=TEXT("saro")||!IsValid(M->Inter)||!M->Freeform||!M->Freeform->Field)return false;
 const int32 Parent=M->Web->Handle(TEXT("ext.group"));if(Parent<0)return false;
 // A grey box on the wall by the service door, and three lamps over the yard.
 Box=M->Freeform->Field->StageBox(TEXT("S47YardAlarmBox"),FVector(11.2,1.5,-.2),FVector(.4,.55,.16),0x6f736e,Parent);if(!Box)return false;
 for(const FVector& At:{FVector(9,5,-6),FVector(14,5,8),FVector(-4,5,10)})
 {
  auto* L=NewObject<UPointLightComponent>(M->Web.Get());L->SetupAttachment(M->Web->GetRootComponent());L->SetMobility(EComponentMobility::Movable);L->RegisterComponent();
  L->SetLightColor(FLinearColor(1,.82f,.55f));L->SetAttenuationRadius(3500);L->SetCastShadows(false);L->SetIntensity(0);L->SetVisibility(false);L->SetWorldLocation(S47Three::ToUE(At));Lamps.Add(L);
 }
 Scene=M->Web;
 const TWeakPtr<uint8> Guard=Life;
 FS47Interactable I;I.Id=TEXT("ff:alarm");I.Object=Box;I.Range=2.4;
 I.Label=[this,Guard]
 {
  if(!Guard.IsValid()||!M->Freeform||!M->Freeform->HasKit(TEXT("alarm")))return FString();
  if(bDead)return FString(TEXT("Yard alarm / dead. Fit a fuse"));
  // C4A-SECURITY-LIGHTS-20261122: the floods' switch is here
  if(!Lights())return FString(TEXT("Yard alarm / armed"));
  return bFloodsOff?FString(TEXT("Yard alarm / armed, floods off. Switch them on")):FString(TEXT("Yard alarm / armed, floods on. Switch them off"));
 };
 I.Use=[this,Guard]{if(Guard.IsValid())UseBox();};I.Examine=I.Label;
 M->Inter->Add(I);M->Web->MarkUsable(Box.I,I.Id);
 bBuilt=true;return true;
}
void FS47YardAlarm::Mend()
{
 if(!bDead||!M||!M->Freeform)return;
 // PARTS-COUNTER-20261125 (s47.loop.PartsAtHand): a fuse in the parcel at hand (carried, set down, the truck parked close) comes out of it
 FS47FreeformWorld* const Fw=M->Freeform->Field.Get();
 const FString Pulled=Fw?Fw->PullParts(TEXT("fuse"),1):FString();
 if(!M->Freeform->Consume(TEXT("fuse"))){if(M->UI)M->UI->Toast(S47PartsAtHand::On()&&Fw?FString::Printf(TEXT("It needs a fuse, none at hand (%s). %s"),*Fw->PartsHave(TEXT("fuse"),true),*Fw->PartsSource(TEXT("fuse"),FString(),true)):FString(TEXT("It needs a fuse, and you have none on you.")),5);return;}
 bDead=false;if(M->Audio)M->Audio->Sfx(TEXT("click"),FS47Sound{.Gain=.5f});
 if(M->UI)M->UI->Toast(Pulled.IsEmpty()?FString(TEXT("New fuse. The yard alarm's lamp comes back on.")):Pulled+TEXT(" New fuse. The yard alarm's lamp comes back on."),4);
 UE_LOG(LogTemp,Display,TEXT("S47: yard alarm mended"));M->RequestAutosave();
}
void FS47YardAlarm::UseBox()
{
 // dead, it wants a fuse (as before); armed, with the floods, E switches them (C4A-SECURITY-LIGHTS-20261122)
 if(bDead||!Lights()){Mend();return;}
 if(!M||!M->Freeform)return;
 bFloodsOff=!bFloodsOff;
 if(M->Audio)M->Audio->Sfx(M->Audio->Or(TEXT("rack_switch"),TEXT("switch")),FS47Sound{.Gain=.5f,.Rate=1.1f});
 if(M->UI)M->UI->Toast(bFloodsOff?TEXT("Floods off. The horn still goes for anything near the station; you will not see what it was.")
  :TEXT("Floods on. After dark they light whatever moves in the yard, you too, and they can be seen from a long way off."),5);
 UE_LOG(LogTemp,Display,TEXT("S47: yard floods switched %s at the alarm box"),bFloodsOff?TEXT("off"):TEXT("on"));
 M->RequestAutosave();
}
bool FS47YardAlarm::BuildFloods()
{
 if(bFloodsBuilt)return true;
 if(!bBuilt||!M||!IsValid(M->Web.Get())||M->Web->Area()!=TEXT("saro")||!M->Freeform||!M->Freeform->Field)return false;
 AS47Web* W=M->Web.Get();
 const int32 Parent=W->Handle(TEXT("ext.group"));
 const FS47WebNode* Node=W->Node(Parent);
 // (the node array grows as parts are adopted below: the parent's component is taken once, here)
 USceneComponent* Holder=Node?Node->Comp.Get():nullptr;
 auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque"));
 auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
 if(Parent<0||!Holder||!Base||!Cube)return false;
 bFloodsBuilt=true;
 // the horn over the service door, inside the control room: a small red-painted can on the wall
 Bell=M->Freeform->Field->StageBox(TEXT("S47YardAlarmHorn"),S47OpeningsLocal::HornPoint,FVector(.1,.14,.22),0x8a1c14,Parent);
 // (GEAR-MODELS-20261115: the master's metal is "Metallic", and it has no EmissivePower (read 22 Nov, as import_gear.py does): the lens is
 // dark in its Emissive colour until SetFlood lights it, where it was lit all the time)
 const auto Mat=[W,Base](const FLinearColor& Colour,float Rough,bool bLens)
 {
  UMaterialInstanceDynamic* D=UMaterialInstanceDynamic::Create(Base,W);
  D->SetVectorParameterValue(TEXT("Color"),Colour);D->SetScalarParameterValue(TEXT("Roughness"),Rough);D->SetScalarParameterValue(TEXT("NativeLighting"),1);
  D->SetScalarParameterValue(TEXT("Metallic"),bLens?0.f:.35f);
  if(bLens)D->SetVectorParameterValue(TEXT("Emissive"),FLinearColor::Black);
  return D;
 };
 UStaticMesh* Model=S47OpeningsLocal::FloodMesh();
 UMaterialInstanceDynamic* Galv=Model?nullptr:Mat(FLinearColor(.42f,.43f,.41f),.55f,false);
 UMaterialInstanceDynamic* Can=Model?nullptr:Mat(FLinearColor(.08f,.08f,.075f),.5f,false);
 int32 Made=0;
 const auto Part=[&](const TCHAR* What,int32 Index,const FVector& At,const FQuat& Turn,const FVector& Size,UMaterialInstanceDynamic* D)
 {
  const FString Name=FString::Printf(TEXT("S47YardFlood%s%d"),What,Index);
  auto* C=NewObject<UStaticMeshComponent>(W,MakeUniqueObjectName(W,UStaticMeshComponent::StaticClass(),FName(*Name)));
  C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(Cube);C->SetMaterial(0,D);
  C->SetupAttachment(Holder);
  C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCollisionResponseToAllChannels(ECR_Ignore);
  // the light sits in front of the lens: the housing never shades its own light
  C->SetCastShadow(false);
  C->RegisterComponent();
  C->SetWorldLocationAndRotation(S47Three::ToUE(At),Turn);C->SetWorldScale3D(Size); // a 1 m cube: its scale is the size in metres (x along Turn)
  W->AdoptNode(C,Parent,TEXT("yardFlood:")+Name);
  Housings.Add(C);++Made;
 };
 for(int32 I=0;I<HeadN;++I)
 {
  const FHead& H=Head(I);
  const FVector Dir=(H.Aim-H.At).GetSafeNormal();
  const FQuat Wall=S47Three::DirToUE(H.Out).Rotation().Quaternion(),Face=S47Three::DirToUE(Dir).Rotation().Quaternion();
  UMaterialInstanceDynamic* Lens=nullptr;
  FVector LightAt=H.At+Dir*.16;
  if(Model)
  {
   // GEAR-MODELS-20261115: the floodlight model on the wall's face, pointing out of it (its heads cast at 8 degrees down, 4 apart: the beam
   // keeps its aim at the yard, H.Aim); its two lenses share one instance, dark until SetFlood lights it. The light 6 cm in front of them.
   const FVector Mount=H.At-H.Out*S47OpeningsLocal::FloodWallOff;
   const FQuat Out=FRotationMatrix::MakeFromXZ(S47Three::DirToUE(H.Out),FVector::UpVector).ToQuat();
   const FString Name=FString::Printf(TEXT("S47YardFloodModel%d"),I);
   auto* C=NewObject<UStaticMeshComponent>(W,MakeUniqueObjectName(W,UStaticMeshComponent::StaticClass(),FName(*Name)));
   C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(Model);C->SetupAttachment(Holder);
   C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCollisionResponseToAllChannels(ECR_Ignore);
   C->SetCastShadow(false); // (as the boxes: the housing never shades its own light)
   C->RegisterComponent();
   C->SetWorldLocationAndRotation(S47Three::ToUE(Mount),Out);C->SetWorldScale3D(FVector::OneVector);
   for(const TCHAR* Slot:{TEXT("LampFace_01"),TEXT("LampFace_02")})
   {
    const int32 Ix=C->GetMaterialIndex(Slot);
    if(Ix==INDEX_NONE)continue;
    if(!Lens)Lens=C->CreateDynamicMaterialInstance(Ix);else C->SetMaterial(Ix,Lens);
   }
   if(Lens)Lens->SetVectorParameterValue(TEXT("Emissive"),FLinearColor::Black);
   W->AdoptNode(C,Parent,TEXT("yardFlood:")+Name);
   Housings.Add(C);++Made;
   LightAt=S47Three::ToThree(S47Three::ToUE(Mount)+Out.RotateVector(S47OpeningsLocal::FloodLensMidCm))+Dir*S47OpeningsLocal::FloodLightOut;
  }
  else
  {
   // a galvanised plate on the wall's face, an arm out of it, and two lamp cans on a short bar, set at the yard
   Part(TEXT("Plate"),I,H.At-H.Out*.14,Wall,FVector(.04,.30,.13),Galv);
   Part(TEXT("Arm"),I,H.At-H.Out*.07,Wall,FVector(.11,.05,.05),Galv);
   const FVector Along=FVector::CrossProduct(H.Out,FVector(0,1,0)).GetSafeNormal();
   Part(TEXT("Bar"),I,H.At,Face,FVector(.05,.34,.04),Galv);
   Lens=Mat(FLinearColor(.86f,.85f,.8f),.2f,true);
   for(const double Side:{-1.,1.})
   {
    const FVector CanAt=H.At+Along*(Side*.11)+Dir*.03;
    Part(TEXT("Can"),I,CanAt,Face,FVector(.15,.13,.13),Can);
    Part(TEXT("Lens"),I,CanAt+Dir*.077,Face,FVector(.008,.11,.11),Lens);
   }
  }
  auto* L=NewObject<USpotLightComponent>(W,MakeUniqueObjectName(W,USpotLightComponent::StaticClass(),FName(*FString::Printf(TEXT("S47YardFloodLight%d"),I))));
  L->SetupAttachment(W->GetRootComponent());L->SetMobility(EComponentMobility::Movable);
  L->SetIntensityUnits(ELightUnits::Candelas);L->SetIntensity(0);L->SetLightColor(S47OpeningsLocal::Halogen);
  L->SetInnerConeAngle(float(FloodInner));L->SetOuterConeAngle(float(FloodOuter));L->SetAttenuationRadius(float(FloodReachCm));
  // a small hard source: crisp, long shadows across the yard
  L->SetSourceRadius(4.f);L->SetSoftSourceRadius(0.f);L->SetCastShadows(true);
  // nothing in the fog and no volumetric shadow: the light stays on the ground and the walls, and the night sky stays as it is
  L->SetCastVolumetricShadow(false);L->SetVolumetricScatteringIntensity(0.f);
  L->SetVisibility(false);L->RegisterComponent();
  L->SetWorldLocationAndRotation(S47Three::ToUE(LightAt),S47Three::DirToUE(Dir).Rotation());
  Floods[I].Light=L;Floods[I].Lens=Lens;
 }
 UE_LOG(LogTemp,Display,TEXT("S47: yard floods: %d heads on SARO's walls (%d parts, %s), the horn over the service door at %s"),HeadN,Made,
  Model?S47OpeningsLocal::FloodModelPackage:TEXT("boxes"),*S47OpeningsLocal::HornPoint.ToCompactString());
 return true;
}
void FS47YardAlarm::Clack(int32 I,bool bOn) const
{
 if(!M||!M->Audio||I<0||I>=HeadN)return;
 // a relay at the head (the rack's switch, slowed) and the lamp can's knock as it strikes, out in the yard: on the outdoor bus, so it is
 // not heard indoors (S47IndoorAudio); going out, only a lighter click
 FS47Sound R;R.At=Head(I).At;R.Dest=TEXT("outdoor");R.Gain=bOn?.9f:.4f;R.Rate=bOn?.62f:.95f;
 M->Audio->Sfx(M->Audio->Or(TEXT("rack_switch"),TEXT("switch")),R);
 if(bOn){FS47Sound K=R;K.Gain=.4f;K.Rate=1.4f;K.When=.03f;M->Audio->Sfx(TEXT("thudSoft"),K);}
}
void FS47YardAlarm::SetFlood(int32 I,bool bOn)
{
 if(I<0||I>=HeadN)return;
 FFlood& Fl=Floods[I];
 const bool bWasDark=LitHeads()==0;
 Fl.bOn=bOn;Fl.OnIn=-1;if(!bOn)Fl.Hold=0;
 if(auto* L=Fl.Light.Get()){L->SetIntensity(bOn?FMath::Max(0.f,S47OpeningsLocal::CVarSecurityLightsCd.GetValueOnGameThread()):0.f);L->SetVisibility(bOn);}
 // (GEAR-MODELS-20261115: the master has no EmissivePower: the glow is the lens's Emissive colour, black when off)
 if(auto* D=Fl.Lens.Get())D->SetVectorParameterValue(TEXT("Emissive"),bOn?S47OpeningsLocal::Halogen*S47OpeningsLocal::LensGlow:FLinearColor::Black);
 if(!bOn||!bWasDark||!M||!M->Freeform)return;
 // the yard lit up from dark: it is seen from far off (from week 2, a few times a night)
 FS47FreeformSession& F=*M->Freeform;
 const int32 Night=FS47FreeformSession::NightOf(F.Clock());
 if(DrawNight!=Night){DrawNight=Night;DrawsTonight=0;}
 const double Draw=DrawFor(Night,DrawsTonight);
 UE_LOG(LogTemp,Display,TEXT("S47: yard floods on at the %s head (night %d)%s"),Head(I).Name,Night,Draw>0?TEXT(": the light carries, attention"):TEXT(""));
 if(Draw>0&&F.Attention){++DrawsTonight;F.Attention->Add(Draw,TEXT("the yard floods lit"));}
}
void FS47YardAlarm::FloodsOut()
{
 for(int32 I=0;I<HeadN;++I)
 {
  FFlood& Fl=Floods[I];
  const bool bWas=Fl.bOn;
  Fl.OnIn=-1;Fl.Hold=0;
  if(bWas)SetFlood(I,false);
 }
}
bool FS47YardAlarm::SenseYard(bool& bOutYard,bool bMay)
{
 bOutYard=false;
 if(!M||!M->Web||M->Web->Area()!=TEXT("saro")||!M->Freeform)return false;
 // what moves out there, at a chest's height: the small ones (one copy of their list a look) and a visit's body
 TArray<FVector,TInlineAllocator<8>> Moving;
 if(M->Night&&M->Night->Glimpses)for(const auto& G:M->Night->Glimpses->Individuals())Moving.Add(G.Pos+FVector(0,.9,0));
 if(M->Freeform->FarmSite)if(const auto Eye=M->Freeform->FarmSite->VisitBodyEye())Moving.Add(*Eye);
 // the horn: anything within its reach of the station, as before (never the player)
 const FVector2D Station(9,0);
 for(const FVector& B:Moving)if(FVector2D::Distance(FVector2D(B.X,B.Z),Station)<S47OpeningsLocal::AlarmReach()){bOutYard=true;break;}
 // the floods' sensors see movement: theirs, and the player's on foot or at the wheel while the player stirs (stood still, it goes out)
 if(M->Player)
 {
  const FVector Chest(M->Player->Pos.X,M->Player->FloorY+1.2,M->Player->Pos.Z);
  if(bPlayerSensed&&FVector::Dist(Chest,PlayerSensedAt)>S47OpeningsLocal::PlayerStirs)Moving.Add(Chest);
  PlayerSensedAt=Chest;bPlayerSensed=true;
 }
 if(!bMay)return true;
 int32 Stagger=0;
 for(int32 I=0;I<HeadN;++I)
 {
  bool bMoves=false;for(const FVector& B:Moving)if(InThrow(I,B)){bMoves=true;break;}
  if(!bMoves)continue;
  FFlood& Fl=Floods[I];Fl.Hold=FloodHold;
  if(!Fl.bOn&&Fl.OnIn<0){Fl.OnIn=OnDelay+OnStagger*Stagger++;Clack(I,true);}
 }
 return true;
}
void FS47YardAlarm::StepFloods(double Dt,bool bMay)
{
 if(!bMay)
 {
  // the photocell, the power, the switch, the box put out, or away from SARO: dark at once, without a click
  bool bAny=false;for(const FFlood& Fl:Floods)bAny|=Fl.bOn||Fl.OnIn>=0;
  if(bAny)FloodsOut();
  return;
 }
 for(int32 I=0;I<HeadN;++I)
 {
  FFlood& Fl=Floods[I];
  if(Fl.OnIn>=0){Fl.OnIn-=Dt;if(Fl.OnIn<0)SetFlood(I,true);}
  else if(Fl.bOn){Fl.Hold-=Dt;if(Fl.Hold<=0){SetFlood(I,false);Clack(I,false);}}
 }
}
void FS47YardAlarm::Horn()
{
 if(!M||!M->Audio)return;
 // C4A-SECURITY-LIGHTS-20261122: the same two tones, from the horn over the service door inside: heard through the building, full
 // within BellRef (one placed node for the whole alarm). Without the floods, or without a sound graph for it, as before: everywhere.
 if(Lights()&&!BellNode.IsValid())BellNode=M->Audio->Spatial(BellAt(),float(BellRef));
 if(!Lights()||!BellNode.IsValid()){M->Audio->Beep(420.f,.5f,.16f);M->Audio->Beep(560.f,.4f,.12f,.5f);return;}
 M->Audio->Beep(420.f,.5f,.3f,0.f,TEXT("square"),BellNode);M->Audio->Beep(560.f,.4f,.22f,.5f,TEXT("square"),BellNode);
}
namespace S47OpeningsLocal
{
 // M7 (C): the trip wires along the antenna field ("array_alarm"): a figure this close to any dish.
 bool AmongDishes(const US47Main* M)
 {
  if(!M||!M->Web||M->Web->Area()!=TEXT("saro")||!M->Night||!M->Night->Glimpses)return false;
  for(const auto& I:M->Night->Glimpses->Individuals())
   for(int32 D=0;D<M->Web->DishCount();++D)if(FVector2D::Distance(FVector2D(I.Pos.X,I.Pos.Z),FVector2D(M->Web->DishX(D),M->Web->DishZ(D)))<DishReach)return true;
  return false;
 }
}
bool FS47YardAlarm::BodyNear() const
{
 if(!M||!M->Web||M->Web->Area()!=TEXT("saro")||!M->Freeform)return false;
 const FVector2D Station(9,0);
 if(M->Night&&M->Night->Glimpses)for(const auto& I:M->Night->Glimpses->Individuals())if(FVector2D::Distance(FVector2D(I.Pos.X,I.Pos.Z),Station)<S47OpeningsLocal::AlarmReach())return true;
 if(M->Freeform->FarmSite)if(const auto Eye=M->Freeform->FarmSite->VisitBodyEye())if(FVector2D::Distance(FVector2D(Eye->X,Eye->Z),Station)<S47OpeningsLocal::AlarmReach())return true;
 return false;
}
void FS47YardAlarm::Show()
{
 // (the three warm lamps are the old alarm's: with the floods they stay dark)
 const bool bRing=RingLeft>0&&!bDead&&!Lights();
 for(auto& L:Lamps)if(auto* C=L.Get()){C->SetVisibility(bRing);C->SetIntensity(bRing?6000.f:0.f);}
}
void FS47YardAlarm::Step(double Dt)
{
 if(!M||!M->Freeform)return;
 auto& F=*M->Freeform;
 if(!F.HasKit(TEXT("alarm")))return;
 if(!Build())return;
 // C4A-SECURITY-LIGHTS-20261122: the floods (built once at SARO; with the switch off, put away)
 const bool bFloodsOn=Lights();
 const bool bAtSaro=M->Web&&M->Web->Area()==TEXT("saro");
 if(bFloodsOn)BuildFloods();
 // with s47.saro.SecurityLights 0 the heads are put away (every frame: the area's own showing must not bring them back), and shown
 // again at SARO when it is 1 again
 if(!bFloodsOn&&bFloodsBuilt){FloodsOut();bHousingsHidden=true;for(const auto& Part:Housings)if(auto* C=Part.Get())C->SetVisibility(false);}
 else if(bFloodsOn&&bHousingsHidden&&bAtSaro&&bFloodsBuilt){bHousingsHidden=false;for(const auto& Part:Housings)if(auto* C=Part.Get())C->SetVisibility(true);}
 const double Hour=FMath::Fmod(FMath::Max(0.,F.Clock()),86400.)/3600.;
 // put out, they burn until the horn stops (as the old lamps did)
 const bool bMay=bFloodsOn&&bFloodsBuilt&&bAtSaro&&FloodsMay(PhotocellDark(Hour),F.HasPowerForReactiveLight(),bDead&&RingLeft<=0,bFloodsOff);
 // what has come: as before every frame; with the floods a few times a second (the figures' list is a copy each time)
 bool bSensed=true,bYard=false;
 if(bFloodsOn){SenseIn-=Dt;bSensed=SenseIn<=0||bTestTrip;if(bSensed){SenseIn=SenseEvery;SenseYard(bYard,bMay);}}
 else bYard=BodyNear();
 const bool bField=bSensed&&!bYard&&F.HasKit(TEXT("array_alarm"))&&S47OpeningsLocal::AmongDishes(M);
 const bool bHere=bYard||bField;
 const bool bForced=bTestTrip;
 const bool bTrip=(bSensed&&bHere&&!bNear)||bForced;
 if(bSensed)bNear=bHere;
 bTestTrip=false;
 // a test's trip is felt by every head (F10: as if something crossed the whole yard)
 if(bForced&&bMay)for(int32 I=0,Stagger=0;I<HeadN;++I){FFlood& Fl=Floods[I];Fl.Hold=FloodHold;if(!Fl.bOn&&Fl.OnIn<0){Fl.OnIn=OnDelay+OnStagger*Stagger++;Clack(I,true);}}
 if(bTrip&&!bDead&&F.HasPowerForReactiveLight())
 {
  RingLeft=RingSeconds;HornIn=0;BellNode.Reset(); // (the horn's placed node made again for each alarm, on the sound graph there is now)
  const int32 S=int32(FMath::Fmod(F.Clock(),86400.));
  F.RecordEvidence(FString::Printf(TEXT("alarm-day%d"),F.Day()),bField?FString::Printf(TEXT("The trip wires along the antenna field set the yard alarm off at %02d:%02d. Something was out among the dishes. It does not say what."),S/3600,(S/60)%60)
   :FString::Printf(TEXT("The yard alarm went off at %02d:%02d. Something was within its reach. It does not say what."),S/3600,(S/60)%60));
  if(M->UI)M->UI->Toast(bField?TEXT("The yard alarm is going off. The trip wires, out by the dishes."):TEXT("The yard alarm is going off."),5);
  UE_LOG(LogTemp,Display,TEXT("S47: yard alarm trips at %02d:%02d (%s)"),S/3600,(S/60)%60,bField?TEXT("antenna field"):TEXT("yard"));
  const float Roll=TestRoll>=0?TestRoll:FMath::FRand();TestRoll=-1;
  if(Roll<(bField?S47OpeningsLocal::ArrayOutChance():KnockedOutChance)) // GEAR-EDGE-20261124
  {
   // Not at once: it gets a few seconds out first, which is worse.
   RingLeft=FMath::Min(RingLeft,5.);bDead=true;
   UE_LOG(LogTemp,Display,TEXT("S47: yard alarm will be put out"));
  }
  M->RequestAutosave();
 }
 if(RingLeft>0)
 {
  RingLeft-=Dt;HornIn-=Dt;
  if(HornIn<=0&&M->Audio){HornIn=1.1;Horn();}
  if(!bFloodsOn)for(auto& L:Lamps)if(auto* C=L.Get()){C->SetVisibility(true);C->SetIntensity(6000.f);}
  if(RingLeft<=0){if(bDead&&M->UI)M->UI->Toast(TEXT("The horn stops in the middle of a note. The yard lights are out."),5);Show();}
 }
 if(bFloodsOn)StepFloods(Dt,bMay);
}
bool FS47YardAlarm::SelfTest(TArray<FString>& Lines)
{
 bool OK=true;
 const auto Check=[&](bool B,const TCHAR* Why){OK&=B;Lines.Add(FString::Printf(TEXT("%s yard alarm: %s"),B?TEXT("PASS"):TEXT("FAIL"),Why));};
 FS47YardAlarm A(nullptr);A.Begin(nullptr);Check(!A.Dead()&&A.Save()->Values.Num()==0,TEXT("an older save has none, and an alarm in order writes nothing"));
 auto O=S47J::New();S47J::Set(O,TEXT("dead"),true);FS47YardAlarm B(nullptr);B.Begin(S47J::Read(S47J::Write(O)));Check(B.Dead()&&S47J::Bool(B.Save(),TEXT("dead")),TEXT("put out stays put out after a Continue"));
 // ---- C4A-SECURITY-LIGHTS-20261122 ----
 {
  auto Off=S47J::New();S47J::Set(Off,TEXT("floodsOff"),true);FS47YardAlarm Switched(nullptr);Switched.Begin(S47J::Read(S47J::Write(Off)));
  Check(!A.FloodsOff()&&!A.Save()->HasField(TEXT("floodsOff"))&&Switched.FloodsOff()&&S47J::Bool(Switched.Save(),TEXT("floodsOff"))&&!Switched.Dead(),
   TEXT("C4A: the floods' switch is kept over a Continue; an older save has them on, and on writes nothing"));
 }
 Check(PhotocellDark(22)&&PhotocellDark(2)&&PhotocellDark(6.1)&&!PhotocellDark(6.5)&&!PhotocellDark(12)&&!PhotocellDark(18)&&PhotocellDark(18.5)&&PhotocellDark(26)&&!PhotocellDark(-12),
  TEXT("C4A: the photocell: dark from 18:15 to 06:15, nothing by day"));
 Check(FloodsMay(true,true,false,false)&&!FloodsMay(false,true,false,false)&&!FloodsMay(true,false,false,false)&&!FloodsMay(true,true,true,false)&&!FloodsMay(true,true,false,true),
  TEXT("C4A: the floods burn only after dark, on station power, with the alarm alive and not switched off at its box"));
 {
  bool bWalls=true,bAims=true,bOwn=true,bBehind=true,bFar=true;
  for(int32 I=0;I<HeadN;++I)
  {
   const FHead& H=Head(I);
   const FVector Dir=(H.Aim-H.At).GetSafeNormal();
   bWalls&=H.At.Y>2.2&&H.At.Y+.1<H.WallTop&&FMath::IsNearlyEqual(H.Out.Size(),1.,1e-6)&&FMath::Abs(H.Out.Y)<1e-6;
   bAims&=FVector::DotProduct(Dir,H.Out)>.2&&H.Aim.Y<H.At.Y-2;
   bOwn&=InThrow(I,FVector(H.Aim.X,1.,H.Aim.Z));
   bBehind&=!S47OpeningsLocal::InCone(H,H.At-H.Out*3.+FVector(0,-1.5,0)); // (the cone itself: behind a wall is indoors too, InYard)
   bFar&=!S47OpeningsLocal::InCone(H,H.At+Dir*(FloodThrow+1.));
  }
  Check(bWalls&&bAims,TEXT("C4A: five flood heads high on SARO's walls (over 2.2 m, under each wall's top), each set out and down at the yard"));
  Check(bOwn&&bBehind&&bFar,TEXT("C4A: a figure standing where a head is set is in its light; nothing behind its wall or past its throw is"));
 }
 Check(InThrow(0,FVector(9.5,1,1.6))&&InThrow(1,FVector(9.5,1,1.6))&&InThrow(2,FVector(5,1,10))&&InThrow(2,FVector(9.8,1,8))&&InThrow(4,FVector(16,1,3))&&InThrow(3,FVector(0,1,-7)),
  TEXT("C4A: the walk outside the service door is lit from both sides (two shadows), the generator's pocket and the truck pad from the annex, the way to the east wing from the lab, the north windows from over them"));
 {
  // indoors is not the yard: the photo lab west head's cone runs across the control room and into the annex, the service door's
  // across the photo lab and on into the east wing, the photo lab south's into the wing's corner; in there no head senses or lights
  const FVector Room(3,1.2,0),Annex(1,1.2,6),Lab(15,1.2,0),Wing(22,1.2,0),WingCorner(21,1.2,5);
  const bool bCones=S47OpeningsLocal::InCone(Head(1),Room)&&S47OpeningsLocal::InCone(Head(1),Annex)&&S47OpeningsLocal::InCone(Head(0),Lab)
   &&S47OpeningsLocal::InCone(Head(0),Wing)&&S47OpeningsLocal::InCone(Head(4),WingCorner);
  bool bNone=true;for(const FVector& P:{Room,Annex,Lab,Wing,WingCorner}){bNone&=!InYard(P);for(int32 I=0;I<HeadN;++I)bNone&=!InThrow(I,P);}
  // out on the walk by the door, and up on a roof, is under the sky
  const bool bOut=InYard(FVector(9.5,1,1.6))&&InYard(FVector(6.4,1.2,1.6))&&InYard(FVector(3,3.6,0));
  Check(bCones&&bNone&&bOut,TEXT("C4A: walking inside the control room, the annex, the photo lab or the east wing trips no flood and is lit by none, though a head's cone runs on through them"));
 }
 {
  // the roofs stand where S47SaroClip's walls do: every wall under one of them, and each just its walls' reach and height
  TArray<TPair<FString,FBox>> Slabs;S47SaroClip::Walls(Slabs);
  FBox Spans[S47OpeningsLocal::RoofN];for(FBox& Sp:Spans)Sp=FBox(ForceInit);
  bool bRoofs=Slabs.Num()>0;
  for(const auto& W:Slabs)
  {
   // SARO-TOILET-V2-20261125: the restroom's own inner walls stand under the restroom's ceiling, not one of the yard's roofs
   if(W.Key.StartsWith(TEXT("toilet ")))continue;
   int32 In=-1;
   for(int32 R=0;R<S47OpeningsLocal::RoofN&&In<0;++R)
   {
    const S47OpeningsLocal::FRoof& F=S47OpeningsLocal::Roofs[R];
    if(W.Value.Min.X>F.X0-.01&&W.Value.Max.X<F.X1+.01&&W.Value.Min.Z>F.Z0-.01&&W.Value.Max.Z<F.Z1+.01)In=R;
   }
   bRoofs&=In>=0;if(In>=0)Spans[In]+=W.Value;
  }
  for(int32 R=0;R<S47OpeningsLocal::RoofN;++R)
  {
   const S47OpeningsLocal::FRoof& F=S47OpeningsLocal::Roofs[R];const FBox& S=Spans[R];
   bRoofs&=S.IsValid&&FMath::IsNearlyEqual(S.Min.X,F.X0,.01)&&FMath::IsNearlyEqual(S.Max.X,F.X1,.01)&&FMath::IsNearlyEqual(S.Min.Z,F.Z0,.01)
    &&FMath::IsNearlyEqual(S.Max.Z,F.Z1,.01)&&FMath::IsNearlyEqual(S.Max.Y,F.Top,.01);
  }
  Check(bRoofs,TEXT("C4A: the yard's four roofs are S47SaroClip's buildings, wall for wall"));
 }
 {
  const FVector H=BellAt();
  Check(H.X>5.5&&H.X+.05<6.0&&H.Z>1.1&&H.Z<2.1&&H.Y-.07>2.12&&H.Y+.07<3.2,TEXT("C4A: the horn is inside the control room, on the east wall over the service door"));
 }
 Check(DrawFor(1,0)==0&&DrawFor(DrawFrom-1,0)==0&&DrawFor(DrawFrom,0)==FloodDraw&&DrawFor(DrawFrom+9,DrawsPerNight-1)==FloodDraw&&DrawFor(DrawFrom,DrawsPerNight)==0
  &&DrawFrom==8&&FloodDraw*DrawsPerNight<FS47Attention::WarnAt,
  TEXT("C4A: the lit yard draws them only from week 2 (week 1 has no danger), a few times a night, never on its own as far as a warning"));
 Check(SightWith(nullptr,FVector::ZeroVector,.9)==.9&&S47Weather::SightMoonMost>=1.,TEXT("C4A: without a lit throw the sight is as it was; in one, as a full moon shows"));
 {
  // the lamps' rhythm, without a world: the clack, the light a beat later, held while things move, out after; dark at once when it may not burn
  FS47YardAlarm T(nullptr);T.Begin(nullptr);
  const FVector Walk(9.5,1,1.6);
  T.Floods[0].Hold=FloodHold;T.Floods[0].OnIn=OnDelay;
  T.StepFloods(.05,true);const bool bWait=!T.Floods[0].bOn&&!T.Floodlit(Walk);
  T.StepFloods(.1,true);const bool bLit=T.Floods[0].bOn&&T.LitHeads()==1&&T.Floodlit(Walk)&&!T.Floodlit(FVector(0,1,-7));
  T.StepFloods(FloodHold-1.,true);const bool bHeld=T.Floods[0].bOn;
  T.StepFloods(2.,true);const bool bGone=!T.Floods[0].bOn&&!T.Floodlit(Walk);
  T.Floods[3].Hold=FloodHold;T.Floods[3].OnIn=0;T.StepFloods(.01,true);const bool bNorth=T.Floodlit(FVector(0,1,-7));
  // the photo lab west head lit: the walk is in its light, the control room behind the service door's wall is not
  T.Floods[1].Hold=FloodHold;T.Floods[1].OnIn=0;T.StepFloods(.01,true);const bool bIndoorsDark=T.Floods[1].bOn&&T.Floodlit(Walk)&&!T.Floodlit(FVector(3,1.2,0))&&!T.Floodlit(FVector(1,1.2,6));
  T.StepFloods(.01,false);
  Check(bWait&&bLit&&bHeld&&bGone&&bNorth&&bIndoorsDark&&T.LitHeads()==0,TEXT("C4A: a clack, then the light a beat later; it holds while something moves and goes out after; dark at once by day or without power; never lit indoors"));
 }
 {
  // the catalogue: $40-60 inside the month's money, and the words say that it shows something came, never what
  const auto* Def=FS47Openings::Def(TEXT("alarm"));const FString What=Def?FString(FS47Openings::WhatOf(*Def)):FString();
  bool bNoNames=true;for(const TCHAR* Name:{TEXT("alien"),TEXT("small one"),TEXT("tall"),TEXT("pale"),TEXT("crawler"),TEXT("Roswell")})bNoNames&=!What.Contains(Name);
  Check(Def&&Def->Price>=40&&Def->Price<=60&&Def->Week<=1&&bNoNames&&(Lights()?What==S47OpeningsLocal::AlarmFloodsWhat&&What.Contains(TEXT("long way off")):What==Def->What),
   TEXT("C4A: the yard lights and horn cost $40-60 from week 1, and the catalogue says what the floods show and cost, never what came"));
 }
 return OK;
}
