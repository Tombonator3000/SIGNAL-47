#include "S47GearEdge.h"
#include "S47Freeform.h"
#include "S47FreeformObservation.h"
#include "S47Openings.h"
#include "HAL/IConsoleManager.h"

// GEAR-EDGE-20261124: see S47GearEdge.h.
namespace S47GearEdgeLocal
{
 TAutoConsoleVariable<int32> CvEdge(TEXT("s47.gear.Edge"),1,TEXT("GEAR-EDGE-20261124 (Tom: each piece of gear makes the job some percent easier): the table in S47GearEdge.cpp acts (the magnetometer's smaller circle, the counter's way, the alarm's reach, fewer flat tires, ...) and the stores list and the bought line say it with the number. 1 on, 0 exactly as before. Read live."));
 TAutoConsoleVariable<int32> CvParcel(TEXT("s47.loop.ParcelToDepot"),1,TEXT("GEAR-EDGE-20261124 (analysis 24 November, point 7): a mail parcel the carrier brings is left at GARAGE RECEIVING and unpacked into SARO's stock at once (its gear signed for); no carry from the mailbox. Letters still come to the box. 1 on, 0 as before. Read at each mail round."));
 TAutoConsoleVariable<int32> CvWeek2(TEXT("s47.loop.KitFromWeek2"),1,TEXT("GEAR-EDGE-20261124 (analysis 24 November, point 8): the second field logger, the trail camera and its film, plaster, sample jars and flagging are not sold before day 8, so week 1 has a short list. What a save already holds stays. 1 on, 0 as before. Read live."));

 // GEAR-EDGE-20261124: the table. Tune Percent here; the words follow it (Fraction). Typical 10 to 25 percent, stacking capped.
 const TArray<S47GearEdge::FEdge>& Rows()
 {
  static const TArray<S47GearEdge::FEdge> T={
   // id                   eases                                                   %    new   says
   {TEXT("magnetometer"),  TEXT("the bearing circle to search (its radius)"),       20, true, TEXT("With the needle along, a bearing's circle on your map is about %s smaller, and what it points at is still inside it.")},
   {TEXT("geiger_tube"),   TEXT("how soon the built counter says it climbs, and which way"),20,true,TEXT("Built and held up, the counter says it is climbing about %s sooner, and which way the count is stronger.")},
   {TEXT("spotlight"),     TEXT("how far from the cab a bearing circle counts as reached"),20,true,TEXT("Lit from the cab, it reaches a bearing's circle from about %s farther out than its edge.")},
   {TEXT("alarm"),         TEXT("the alarm's reach round the station (earlier warning)"),20,true,TEXT("Its reach is about %s more than that, so the horn goes a little sooner.")},
   {TEXT("array_alarm"),   TEXT("the chance a visit knocks the trip wires out"),    25, true, TEXT("Staked low and doubled, the wires are knocked out about %s less often.")},
   {TEXT("truck_tires"),   TEXT("the chance of a flat tire off the blacktop"),      25, true, TEXT("About %s fewer flat tires off the blacktop.")},
   {TEXT("truck_lamps"),   TEXT("the chance of a flat tire after dark"),            10, true, TEXT("After dark you see the rocks in time: about %s fewer flat tires.")},
   {TEXT("truck_lightbar"),TEXT("the chance of a flat tire after dark"),            10, true, TEXT("After dark you see the rocks in time: about %s fewer flat tires.")},
   {TEXT("truck_rack"),    TEXT("minutes to dig out or change a wheel"),            15, true, TEXT("The spade and the jack ride to hand: digging out or changing a wheel takes about %s less time.")},
   {TEXT("truck_worklights"),TEXT("minutes to dig out or change a wheel after dark"),15,true, TEXT("After dark, digging out or changing a wheel in their light takes about %s less time.")},
   {TEXT("truck_engine"),  TEXT("radiator water used a mile"),                      15, true, TEXT("It runs cooler: the radiator uses about %s less water.")},
   // the item's own effect, as it was (said by its own words; the percent is its size)
   {TEXT("truck_tank"),    TEXT("miles between pumps (6 units of fuel instead of 4)"),50,false,nullptr},
   {TEXT("truck_winch"),   TEXT("minutes to get out of sand or mud (6 instead of 25)"),76,false,nullptr},
   {TEXT("field_recorder"),TEXT("how far the tape hears (140 m instead of 70)"),     100,false,nullptr},
   {TEXT("zoom_lens"),     TEXT("how far off a photograph names a thing (2.7 times)"),170,false,nullptr},
   {TEXT("film"),          TEXT("the light a print needs (mean 8 instead of 15), $5 a registered incident"),47,false,TEXT("A print comes out in about half the light the plain film needs.")},
   {TEXT("night_camera"),  TEXT("what the film sees at night (exposure 3.6 instead of 1.9)"),89,false,TEXT("At night the film takes in nearly twice the light.")},
   {TEXT("flash"),         TEXT("the light a print needs (mean 5 instead of 15), and it gives you away"),67,false,nullptr},
   {TEXT("cot"),           TEXT("the drive back to SARO or the motel's price"),     0,  false,nullptr},
   {TEXT("logger2"),       TEXT("opens the two-site test on VISITORS AROUND THE BASE"),0,false,nullptr},
   {TEXT("transfer"),      TEXT("the walk to the generator when the feeder fails"), 0,  false,nullptr},
   {TEXT("rdf"),           TEXT("hears which way a transmitter is, within two miles"),0,false,nullptr},
   // FLASHLIGHT-20261124 (s47.light.Flashlight, S47Flashlight.h): the item's own effect, said by its own words; on the list only with that switch on
   {TEXT("lamp_6v"),       TEXT("how far the hand light reaches (100 m instead of 45), how wide (30 degrees instead of 22), and a cell's burn (1.6 times)"),100,false,nullptr},
   {TEXT("lamp_parts"),    TEXT("a cell's burn in the six-volt hand lamp once its second pack is built at the bench (2.1 times the flashlight's instead of 1.6)"),30,false,nullptr},
  };
  return T;
 }
 double FracFor(const TCHAR* Id,bool bOn)
 {
  if(!bOn||!Id)return 0;
  const S47GearEdge::FEdge* E=S47GearEdge::Of(Id);
  return E&&E->bNew?FMath::Clamp(E->Percent,0,90)/100.:0.;
 }
 FString WordsFor(const FString& Id,bool bOn)
 {
  const S47GearEdge::FEdge* E=bOn?S47GearEdge::Of(Id):nullptr;
  if(!E||!E->Says)return FString();
  return FString(E->Says).Replace(TEXT("%s"),*S47GearEdge::Fraction(E->Percent));
 }
}
void S47GearEdge::ShrinkRing(double ToX,double ToZ,double& X,double& Z,double& R,double Scale)
{
 // the homothety about the target: the circle Scale times as big, the target where it was against it (inside, if it was)
 X=ToX+(X-ToX)*Scale;Z=ToZ+(Z-ToZ)*Scale;R*=Scale;
}

const TArray<S47GearEdge::FEdge>& S47GearEdge::Table(){return S47GearEdgeLocal::Rows();}
const S47GearEdge::FEdge* S47GearEdge::Of(const FString& Id){return Table().FindByPredicate([&Id](const FEdge& E){return Id==E.Id;});}
bool S47GearEdge::On(){return S47GearEdgeLocal::CvEdge.GetValueOnAnyThread()!=0;}
bool S47GearEdge::ParcelToDepot(){return S47GearEdgeLocal::CvParcel.GetValueOnAnyThread()!=0;}
bool S47GearEdge::KitFromWeek2(){return S47GearEdgeLocal::CvWeek2.GetValueOnAnyThread()!=0;}
double S47GearEdge::Frac(const TCHAR* Id){return S47GearEdgeLocal::FracFor(Id,On());}
double S47GearEdge::Held(const FS47FreeformSession* F,const TCHAR* Id){return F&&Id&&F->HasKit(Id)?Frac(Id):0.;}
double S47GearEdge::Capped(double Sum,double Ceiling){return FMath::Clamp(Sum,0.,FMath::Max(0.,Ceiling));}
bool S47GearEdge::Dark(double Clock){const double H=FMath::Fmod(FMath::Max(0.,Clock),86400.)/3600.;return H>=18||H<6;}
double S47GearEdge::FlatK(const FS47FreeformSession* F)
{
 if(!F)return 1;
 double Sum=Held(F,TEXT("truck_tires"));
 if(Dark(F->Clock()))Sum+=Held(F,TEXT("truck_lamps"))+Held(F,TEXT("truck_lightbar"));
 return 1.-Capped(Sum,FlatCeiling);
}
double S47GearEdge::HandsK(const FS47FreeformSession* F)
{
 if(!F)return 1;
 double Sum=Held(F,TEXT("truck_rack"));
 if(Dark(F->Clock()))Sum+=Held(F,TEXT("truck_worklights"));
 return 1.-Capped(Sum,HandsCeiling);
}
FString S47GearEdge::Fraction(int32 Percent)
{
 struct FWord{double P;const TCHAR* W;};
 static const FWord Words[]={{10,TEXT("a tenth")},{12.5,TEXT("an eighth")},{16.7,TEXT("a sixth")},{20,TEXT("a fifth")},{25,TEXT("a quarter")},{33.3,TEXT("a third")},{40,TEXT("two fifths")},{50,TEXT("half")},{66.7,TEXT("two thirds")},{75,TEXT("three quarters")}};
 if(Percent<=0)return FString();
 if(Percent<8||Percent>85)return FString::Printf(TEXT("%d percent"),Percent);
 const FWord* Best=&Words[0];
 for(const FWord& W:Words)if(FMath::Abs(W.P-Percent)<FMath::Abs(Best->P-Percent))Best=&W;
 return Best->W;
}
FString S47GearEdge::Words(const FString& Id){return S47GearEdgeLocal::WordsFor(Id,On());}
FString S47GearEdge::ShopWords(const FS47KitOffer& O)
{
 const FString What=FS47Openings::WhatOf(O);
 const FString Edge=O.Id?Words(O.Id):FString();
 return Edge.IsEmpty()?What:What+TEXT(" ")+Edge;
}
FString S47GearEdge::WayWord(const FVector& From,const FVector& To)
{
 const FString D=FS47FreeformObservation::Direction(From,To);
 return D==TEXT("N")?TEXT("north"):D==TEXT("NE")?TEXT("north-east"):D==TEXT("E")?TEXT("east"):D==TEXT("SE")?TEXT("south-east")
  :D==TEXT("S")?TEXT("south"):D==TEXT("SW")?TEXT("south-west"):D==TEXT("W")?TEXT("west"):D==TEXT("NW")?TEXT("north-west"):TEXT("right here");
}
bool S47GearEdge::HeldToWeek2(const FString& Id)
{
 return Id==TEXT("logger2")||Id==TEXT("trail_camera")||Id==TEXT("trail_film")||Id==TEXT("plaster")||Id==TEXT("jar")||Id==TEXT("flagging");
}
bool S47GearEdge::HeldBack(const FString& Id,int32 Day){return KitFromWeek2()&&Day<Week2Day&&HeldToWeek2(Id);}
bool S47GearEdge::SelfTest(TArray<FString>& Lines)
{
 namespace L=S47GearEdgeLocal;
 bool OK=true;
 const auto Check=[&](bool B,const TCHAR* Why){OK&=B;Lines.Add(FString::Printf(TEXT("%s gear edge: %s"),B?TEXT("PASS"):TEXT("FAIL"),Why));};
 {
  // every offer there is has its row, once, and every row is an offer
  bool bAll=true;for(const FS47KitOffer& O:FS47Openings::DefsFor(true,true))bAll&=Of(O.Id)!=nullptr;
  // (FLASHLIGHT-20261124: the hand lamps' rows count only while s47.light.Flashlight puts them on the list)
  TSet<FString> Ids;bool bReal=true;int32 Listed=0;for(const FEdge& E:Table()){Ids.Add(E.Id);bReal&=FS47Openings::Def(E.Id)!=nullptr&&FCString::Strlen(E.Eases)>8;Listed+=FS47Openings::HandLamp(E.Id)&&!FS47Openings::HandLampsListed()?0:1;}
  Check(bAll&&bReal&&Ids.Num()==Table().Num()&&Listed==FS47Openings::DefsFor(true,true).Num(),TEXT("one row for each piece of gear and truck upgrade on the stores list, none twice, none that is not sold"));
 }
 {
  // the new ones modest (10 to 25 percent) and each said with its number; the old ones change nothing
  bool bModest=true;int32 New=0;for(const FEdge& E:Table())if(E.bNew){++New;bModest&=E.Percent>=10&&E.Percent<=25&&E.Says&&FString(E.Says).Contains(TEXT("%s"))&&!FString(E.Says).Contains(TEXT("$"));}
  bool bOld=true;for(const FEdge& E:Table())if(!E.bNew)bOld&=L::FracFor(E.Id,true)==0&&(!E.Says||!FString(E.Says).Contains(TEXT("%s")));
  Check(bModest&&bOld&&New>=10,TEXT("ten or more new advantages, each 10 to 25 percent and said in words; the item's own effects add nothing"));
 }
 {
  // FLASHLIGHT-20261124: the hand lamps are in the table as their own effects (the beam and the burn, S47Flashlight), with no percent added
  const FEdge* H=Of(TEXT("lamp_6v"));const FEdge* P=Of(TEXT("lamp_parts"));
  Check(H&&P&&!H->bNew&&!P->bNew&&H->Percent>0&&P->Percent>0&&L::FracFor(TEXT("lamp_6v"),true)==0&&L::FracFor(TEXT("lamp_parts"),true)==0&&!H->Says&&!P->Says,
   TEXT("the six-volt hand lamp and its bench pack are in the table with their own sizes, and Edge adds nothing to them"));
 }
 Check(FMath::IsNearlyEqual(L::FracFor(TEXT("magnetometer"),true),.2)&&L::FracFor(TEXT("magnetometer"),false)==0&&L::FracFor(TEXT("nothing"),true)==0&&L::FracFor(TEXT("cot"),true)==0,
  TEXT("s47.gear.Edge 0 is as before: no percent anywhere"));
 Check(FMath::IsNearlyEqual(Capped(.25+.1+.1,FlatCeiling),.4)&&FMath::IsNearlyEqual(Capped(.15+.15,HandsCeiling),.3)&&Capped(-1,FlatCeiling)==0&&FlatK(nullptr)==1&&HandsK(nullptr)==1,
  TEXT("stacked by addition, capped: tires and both lamp sets cut a flat by two fifths at most"));
 Check(Fraction(20)==TEXT("a fifth")&&Fraction(25)==TEXT("a quarter")&&Fraction(15)==TEXT("a sixth")&&Fraction(10)==TEXT("a tenth")&&Fraction(50)==TEXT("half")&&Fraction(0).IsEmpty(),
  TEXT("a percent said as plain words: a fifth, a quarter, a sixth, a tenth, half"));
 {
  const FString Magnet=L::WordsFor(TEXT("magnetometer"),true);
  const auto* Flash=FS47Openings::Def(TEXT("flash"));
  Check(Magnet.Contains(TEXT("about a fifth smaller"))&&L::WordsFor(TEXT("magnetometer"),false).IsEmpty()&&L::WordsFor(TEXT("cot"),true).IsEmpty()&&Flash&&(On()?ShopWords(*Flash)==FString(FS47Openings::WhatOf(*Flash)):true),
   TEXT("the stores list says what the money buys with its number; nothing added with the switch off or where the item's words say it"));
 }
 {
  // the magnetometer's circle: smaller about its target, the target still inside
  double X=100,Z=0,R=240;const double ToX=100+R*.45,ToZ=0;
  ShrinkRing(ToX,ToZ,X,Z,R,1-.2);
  Check(FMath::IsNearlyEqual(R,192.)&&FVector2D::Distance(FVector2D(X,Z),FVector2D(ToX,ToZ))<R,TEXT("the needle's circle is a fifth smaller and still has its target inside"));
 }
 Check(WayWord(FVector::ZeroVector,FVector(0,0,-10))==TEXT("north")&&WayWord(FVector::ZeroVector,FVector(10,0,0))==TEXT("east")&&WayWord(FVector::ZeroVector,FVector(10,0,10))==TEXT("south-east"),
  TEXT("the counter's way in words: north, east, south-east"));
 Check(Dark(2*3600.)&&Dark(86400.+20*3600.)&&!Dark(12*3600.),TEXT("the lamps and the work lights count after dark, 18:00 to 06:00"));
 Check(HeldToWeek2(TEXT("jar"))&&HeldToWeek2(TEXT("plaster"))&&HeldToWeek2(TEXT("flagging"))&&HeldToWeek2(TEXT("trail_camera"))&&HeldToWeek2(TEXT("logger2"))&&!HeldToWeek2(TEXT("cot"))&&!HeldToWeek2(TEXT("fuse"))&&!HeldToWeek2(TEXT("bags"))
  &&(!KitFromWeek2()||(HeldBack(TEXT("jar"),1)&&HeldBack(TEXT("logger2"),7)&&!HeldBack(TEXT("jar"),Week2Day)))&&!HeldBack(TEXT("fuse"),1),
  TEXT("KitFromWeek2: the logger, the trail camera, plaster, jars and flagging wait for day 8; fuses and the rest do not"));
 return OK;
}
