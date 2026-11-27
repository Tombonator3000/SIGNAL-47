#include "S47Holdings.h"
#include "S47TextCritic.h"
#include "S47Script.h"

// INVENTORY-VIEW-20261114: see S47Holdings.h and KRITIKK_20261114.md («Inventaret – slik det er kodet»).
namespace S47HoldingsLocal
{
 using S47Holdings::EWhere;
 struct FRow{const TCHAR* Id;EWhere Where;const TCHAR* Title;const TCHAR* Note;};
 const TCHAR* const StockNote=TEXT("Usable delivered stock. Parcels still in transit are listed separately.");
 // The table, in the order the page shows each group. Title and Note: for the lines Gather makes itself (stock, the case, the
 // truck's load); a thing the caller brings has its own.
 const FRow Rows[]={
  // ON ME: the notebook and what is in the pockets and the hands
  {TEXT("notebook"),EWhere::OnMe,TEXT("Notebook"),nullptr},
  {TEXT("jacket"),EWhere::OnMe,TEXT("SARO jacket"),nullptr},
  {TEXT("papers"),EWhere::OnMe,TEXT("Papers"),nullptr},
  {TEXT("station_keys"),EWhere::OnMe,TEXT("Station keys"),nullptr},
  {TEXT("camera"),EWhere::OnMe,TEXT("Field camera"),nullptr},
  {TEXT("kit:film"),EWhere::OnMe,TEXT("Fast film and a better lens"),nullptr},
  {TEXT("kit:night_camera"),EWhere::OnMe,TEXT("Image intensifier"),nullptr},
  {TEXT("kit:zoom_lens"),EWhere::OnMe,TEXT("135 mm telephoto"),nullptr}, // CAMERA-UPGRADES-20261116
  {TEXT("kit:flash"),EWhere::OnMe,TEXT("Flash unit"),nullptr},
  {TEXT("flashlight"),EWhere::OnMe,TEXT("Flashlight"),nullptr},
  {TEXT("kit:lamp_6v"),EWhere::OnMe,TEXT("Six-volt hand lamp"),nullptr}, // FLASHLIGHT-20261124 (S47Flashlight.h)
  {TEXT("walkie"),EWhere::OnMe,TEXT("Field radio"),nullptr},
  {TEXT("geiger"),EWhere::OnMe,TEXT("Geiger counter"),nullptr},
  {TEXT("kit:magnetometer"),EWhere::OnMe,TEXT("Survey magnetometer"),nullptr},
  {TEXT("recorder"),EWhere::OnMe,TEXT("Field recorder"),nullptr},
  {TEXT("kit:field_recorder"),EWhere::OnMe,TEXT("Better field recorder"),nullptr},
  {TEXT("stones"),EWhere::OnMe,TEXT("Stones"),nullptr},
  {TEXT("cigarettes"),EWhere::OnMe,TEXT("Cigarettes"),nullptr},
  {TEXT("lighter"),EWhere::OnMe,TEXT("Lighter"),nullptr},
  {TEXT("nickel"),EWhere::OnMe,TEXT("A nickel"),nullptr},
  {TEXT("reel"),EWhere::OnMe,TEXT("Reel 047"),nullptr},
  {TEXT("parcel"),EWhere::OnMe,TEXT("Paid parcel"),nullptr},
  {TEXT("left"),EWhere::OnMe,TEXT("Not on me"),S47TextCritic::T(TEXT("What was on me when I was carried off lies where it happened, until I fetch it. After a few days somebody hands it in at SARO."),TEXT("What was on me when I was taken lies where it happened, until I fetch it. After a few days somebody hands it in at SARO."))},
  // FIELD CASE: the sample case and what goes with it
  {TEXT("jars"),EWhere::FieldCase,TEXT("Sample jars"),nullptr},
  {TEXT("bags"),EWhere::FieldCase,TEXT("Sample bags"),TEXT("For plants, hair and fluid, so a jar stays empty for soil.")},
  {TEXT("casts_setting"),EWhere::FieldCase,TEXT("Setting casts"),TEXT("White plaster in the print. Twenty minutes to set; rain on it before then spoils it. Lift it into the case once it has set.")},
  {TEXT("casts"),EWhere::FieldCase,TEXT("Plaster casts"),TEXT("Lifted and wrapped in the case. They go on the shelving in parts storage, in the east wing.")},
  {TEXT("plaster"),EWhere::FieldCase,TEXT("Casting plaster"),TEXT("Plaster of Paris and a can of water. The use key on a fresh print pours a cast. Caliche Feed & Seed sells a bag for two casts.")},
  {TEXT("flagging"),EWhere::FieldCase,TEXT("Flagging tape"),S47TextCritic::T(TEXT("A strip is tied where a sample is collected at a place, once a place, and the place goes on the survey sheet as flagged."),TEXT("A strip is tied where a sample is taken at a place, once a place, and the place goes on the survey sheet as flagged."))},
  {TEXT("gloves"),EWhere::FieldCase,TEXT("Work gloves"),TEXT("Leather. For the wet samples; without them it is bare hands.")},
  {TEXT("jar"),EWhere::FieldCase,TEXT("Empty jars"),nullptr}, // (the stock of empty jars: said in the jars' line and AT SARO)
  // IN THE TRUCK: its keys, its tank, what rides in it and what is fitted to it
  {TEXT("truck_keys"),EWhere::Truck,TEXT("Truck keys"),nullptr},
  {TEXT("vehicle_fuel"),EWhere::Truck,TEXT("Vehicle fuel"),nullptr},
  {TEXT("load"),EWhere::Truck,TEXT("In the truck"),TEXT("Behind the seat and in the bed. The cargo rack on the back of the parked truck shows the same.")},
  {TEXT("spare"),EWhere::Truck,TEXT("Spare wheel"),nullptr},
  {TEXT("water"),EWhere::Truck,TEXT("Cans of radiator water"),nullptr},
  {TEXT("rope"),EWhere::Truck,TEXT("Tow rope and come-along"),nullptr},
  {TEXT("wire"),EWhere::Truck,TEXT("Fence wire"),nullptr},
  {TEXT("thermos"),EWhere::Truck,TEXT("Thermos"),nullptr},
  {TEXT("parcel_loaded"),EWhere::Truck,TEXT("Paid parcel"),nullptr},
  {TEXT("kit:truck_tires"),EWhere::Truck,TEXT("Mud-and-sand tires"),nullptr},
  {TEXT("kit:truck_rack"),EWhere::Truck,TEXT("Bed rack and tie-downs"),nullptr},
  {TEXT("kit:truck_tank"),EWhere::Truck,TEXT("Auxiliary tank"),nullptr},
  {TEXT("kit:truck_engine"),EWhere::Truck,TEXT("Engine rebuild"),nullptr},
  {TEXT("kit:truck_lamps"),EWhere::Truck,TEXT("Driving lamps"),nullptr},
  {TEXT("kit:truck_lightbar"),EWhere::Truck,TEXT("Roof light bar"),nullptr},
  {TEXT("kit:truck_worklights"),EWhere::Truck,TEXT("Work lights"),nullptr}, // ECON-FOLLOW-20261122 (S47EconFollow.h)
  {TEXT("kit:truck_winch"),EWhere::Truck,TEXT("Bumper winch"),nullptr},
  {TEXT("kit:spotlight"),EWhere::Truck,TEXT("Hand spotlight"),nullptr},
  {TEXT("kit:rdf"),EWhere::Truck,TEXT("Direction finder loop"),nullptr},
  {TEXT("kit:cot"),EWhere::Truck,TEXT("Field cot"),nullptr},
  // AT SARO: the budget, the stores, the bench and the shelf
  {TEXT("budget"),EWhere::Saro,TEXT("Operating budget"),nullptr},
  {TEXT("jars_bench"),EWhere::Saro,TEXT("Jars for the bench"),TEXT("Brought in and not read yet. Put them in the sample holder at the GENERAL TEST LAB bench in the east wing; the courier takes them on to Dr. Ward.")},
  {TEXT("casts_in"),EWhere::Saro,TEXT("Casts to shelve"),TEXT("Brought in with the case. They go on the galvanised shelving in parts storage, in the east wing.")},
  {TEXT("casts_shelf"),EWhere::Saro,TEXT("Casts on the shelf"),TEXT("On the galvanised shelving in parts storage, in the east wing.")},
  {TEXT("jars_spare"),EWhere::Saro,TEXT("Empty jars in stores"),TEXT("They refill the sample case. Caliche Feed & Seed sells them by the carton of six.")},
  {TEXT("fuse"),EWhere::Saro,TEXT("Control fuses"),StockNote},
  {TEXT("relay"),EWhere::Saro,TEXT("Compatible relays"),StockNote},
  {TEXT("donor"),EWhere::Saro,TEXT("Donor controllers"),StockNote},
  {TEXT("drive_motor"),EWhere::Saro,TEXT("Antenna drive motors"),StockNote},
  {TEXT("splice_kit"),EWhere::Saro,TEXT("Feed-cable splices"),StockNote},
  {TEXT("tubes"),EWhere::Saro,TEXT("Fluorescent tubes"),StockNote},
  {TEXT("fuel"),EWhere::Saro,TEXT("Fuel cans"),StockNote},
  {TEXT("film"),EWhere::Saro,TEXT("Film stock"),StockNote},
  {TEXT("trail_camera"),EWhere::Saro,TEXT("Trail camera"),StockNote}, // TRAIL-CAM-20261114
  {TEXT("trail_film"),EWhere::Saro,TEXT("Trail camera film"),StockNote},
  {TEXT("recorder_donor"),EWhere::Saro,TEXT("Used field recorders"),StockNote},
  {TEXT("cell"),EWhere::Saro,TEXT("Dry cells"),StockNote},
  {TEXT("foil"),EWhere::Saro,TEXT("Shielding foil"),StockNote},
  {TEXT("battery"),EWhere::Saro,TEXT("Batteries"),StockNote},
  {TEXT("salt"),EWhere::Saro,TEXT("Salt lick blocks"),StockNote},
  {TEXT("feed"),EWhere::Saro,TEXT("Sacks of range cubes"),StockNote},
  {TEXT("fragment"),EWhere::Saro,TEXT("Field samples"),TEXT("Retained samples for physical workbench comparison.")},
  {TEXT("archived_fragment"),EWhere::Saro,TEXT("Archived samples"),TEXT("Sealed material retained after comparison.")},
  {TEXT("kit:geiger_tube"),EWhere::Saro,TEXT("Geiger-Muller tube"),nullptr},
  {TEXT("kit:lamp_parts"),EWhere::Saro,TEXT("Hand lamp reflector and cell holder"),nullptr}, // FLASHLIGHT-20261124
  {TEXT("fieldlogger"),EWhere::Saro,TEXT("Field logger"),nullptr},
  {TEXT("kit:logger2"),EWhere::Saro,TEXT("Second field logger"),nullptr},
  {TEXT("kit:alarm"),EWhere::Saro,TEXT("Yard lights and alarm horn"),nullptr},
  {TEXT("kit:array_alarm"),EWhere::Saro,TEXT("Trip wires along the antenna field"),nullptr},
  {TEXT("kit:transfer"),EWhere::Saro,TEXT("Automatic transfer switch"),nullptr},
  {TEXT("generator"),EWhere::Saro,TEXT("Backup generator"),nullptr},
  {TEXT("cup"),EWhere::Saro,TEXT("Coffee mug"),nullptr},
 };
 const FRow* Find(const FString& Id)
 {
  for(const FRow& R:Rows)if(Id==R.Id)return &R;
  return nullptr;
 }
 // Stock that Gather says by itself, a line each (the truck's load and the jars are said together).
 bool OwnLine(const FString& Id)
 {
  const FRow* R=Find(Id);
  return R&&R->Note&&!Id.StartsWith(TEXT("kit:"))&&Id!=TEXT("jar")&&Id!=TEXT("spare")&&Id!=TEXT("water")&&Id!=TEXT("rope")&&Id!=TEXT("wire")
   &&Id!=TEXT("load")&&Id!=TEXT("left")&&!Id.StartsWith(TEXT("jars"))&&!Id.StartsWith(TEXT("casts"));
 }
 FString Plural(int32 N,const TCHAR* One,const TCHAR* Many){return FString::Printf(TEXT("%d %s"),N,N==1?One:Many);}
 // At most Most of them, then "and N more".
 FString Several(const TArray<FString>& Parts,int32 Most=3)
 {
  if(Parts.Num()<=Most)return FString::Join(Parts,TEXT("; "));
  TArray<FString> Head(Parts.GetData(),Most);
  return FString::Join(Head,TEXT("; "))+FString::Printf(TEXT(" and %d more"),Parts.Num()-Most);
 }
 FString JarPart(const S47Holdings::FJar& J)
 {
  TArray<FString> P={S47Holdings::JarWhat(J.Kind,J.Trace)};
  if(!J.Place.IsEmpty())P.Add(J.Place);
  if(J.Night>0)P.Add(FString::Printf(TEXT("night %d"),J.Night));
  return FString::Join(P,TEXT(", "));
 }
 FString CastPart(const S47Holdings::FCast& C)
 {
  TArray<FString> P={S47Cast::Label(C.Shape)};
  if(!C.Place.IsEmpty())P.Add(C.Place);
  if(C.Night>0)P.Add(FString::Printf(TEXT("night %d"),C.Night));
  return FString::Join(P,TEXT(", "));
 }
 FString JarNote(const TArray<S47Holdings::FJar>& Jars,const TCHAR* Lead)
 {
  FString Out=Lead;
  for(const S47Holdings::FJar& J:Jars)
   Out+=FString::Printf(TEXT(" Jar %d: %s%s%s."),J.N,*S47Samples::Label(J.Kind,J.Trace),J.Place.IsEmpty()?TEXT(""):*(TEXT(", ")+J.Place),J.Night>0?*FString::Printf(TEXT(", night %d"),J.Night):TEXT(""));
  return Out;
 }
}

namespace S47Holdings
{
const TCHAR* Heading(EWhere Where)
{
 switch(Where)
 {
  case EWhere::OnMe:return TEXT("ON ME");
  case EWhere::FieldCase:return TEXT("FIELD CASE");
  case EWhere::Truck:return TEXT("IN THE TRUCK");
  case EWhere::Saro:return TEXT("AT SARO");
  default:return TEXT("");
 }
}
EWhere Where(const FString& ItemId){const auto* R=S47HoldingsLocal::Find(ItemId);return R?R->Where:EWhere::None;}
int32 Order(const FString& ItemId)
{
 int32 I=0;
 for(const auto& R:S47HoldingsLocal::Rows){if(ItemId==R.Id)return I;++I;}
 return I;
}
FString Title(const FString& ItemId){const auto* R=S47HoldingsLocal::Find(ItemId);return R?FString(R->Title):FString();}
const TArray<FString>& Ids()
{
 static const TArray<FString> All=[]{TArray<FString> Out;for(const auto& R:S47HoldingsLocal::Rows)Out.Add(R.Id);return Out;}();
 return All;
}
FString JarWhat(S47Samples::EKind Kind,S47Samples::ETrace Trace)
{
 using namespace S47Samples;
 static const TCHAR* const Short[5][5]={
  // ordinary, ring, carcass, marked, taken
  {TEXT("soil"),TEXT("ring soil"),TEXT("soil under the carcass"),TEXT("marked soil"),TEXT("soil")},
  {TEXT("plants"),TEXT("scorched plants"),TEXT("plants by the carcass"),TEXT("bent plants"),TEXT("plants")},
  {TEXT("hair"),TEXT("hair"),TEXT("hide hair"),TEXT("hair"),TEXT("hair")},
  {TEXT("residue"),TEXT("ring residue"),TEXT("carcass fluid"),TEXT("residue"),TEXT("sleeve swab")},
  {TEXT("blood"),TEXT("blood"),TEXT("blood"),TEXT("blood"),TEXT("my blood")}};
 const int32 K=int32(Kind),T=int32(Trace);
 if(Trace==ETrace::Strike)return Kind==EKind::Soil?TEXT("fused sand"):Kind==EKind::Plant?TEXT("scorched brush"):TEXT("a sample"); // STRIKE-FIELD-20261116
 return K>=0&&K<5&&T>=0&&T<5?FString(Short[K][T]):FString(TEXT("a sample"));
}
FString JarsLine(const TArray<FJar>& Carried,int32 Empty)
{
 using namespace S47HoldingsLocal;
 Empty=FMath::Max(0,Empty);
 const int32 Total=Carried.Num()+Empty;
 if(Total<=0)return FString();
 if(Carried.IsEmpty())return Plural(Empty,TEXT("empty jar"),TEXT("empty jars"));
 TArray<FString> Parts;for(const FJar& J:Carried)Parts.Add(JarPart(J));
 FString Out=FString::Printf(TEXT("%s: %d full (%s)"),*Plural(Total,TEXT("jar"),TEXT("jars")),Carried.Num(),*Several(Parts));
 if(Empty>0)Out+=FString::Printf(TEXT(", %d empty"),Empty);
 return Out;
}
FString NoPlasterLine(){return TEXT("No plaster (Caliche Feed & Seed, 7 AM to 6 PM)");}
FString LoggerIssueLine(){return TEXT("Field logger: take it at CALIBRATION / REPAIR, east wing");}
FString LoggerIssueWhy(){return TEXT("Four steps. Take the field logger at CALIBRATION / REPAIR in the east wing. Walk to a SARO field post marked on your map. Set the logger there; it tunes itself and records for two hours. Fetch it and lay it on the bench; the tape is read there.");}
FString LoggerState(bool bIssued,bool bCheckedOut,bool bAtPost)
{
 if(!bIssued)return TEXT("Waiting at CALIBRATION / REPAIR, east wing");
 if(bAtPost)return TEXT("Recording at its field post");
 return bCheckedOut?TEXT("Out with you"):TEXT("At CALIBRATION / REPAIR");
}

TArray<FGroup> Gather(const FInput& In)
{
 using namespace S47HoldingsLocal;
 TArray<FLine> All=In.Things;
 auto Stock=[&In](const TCHAR* Id){return FMath::Max(0,In.Stock.FindRef(Id));};
 auto Add=[&All](const TCHAR* Id,const FString& Line,bool bNow,const FString& Note=FString())
 {
  const FRow* R=Find(Id);
  FLine L;L.Id=Id;L.Name=R?R->Title:Id;L.Line=Line;L.Note=!Note.IsEmpty()?Note:R&&R->Note?FString(R->Note):FString();L.bNow=bNow;
  All.Add(L);
 };
 // The sample case: the jars in it, full and empty (as many empty as the station's stock fills it with), and those brought in.
 {
  TArray<FJar> Carried,Bench;
  for(const FJar& J:In.Jars){if(!J.bIn)Carried.Add(J);else if(!J.bRead)Bench.Add(J);}
  const int32 Room=FMath::Max(0,In.CaseSlots-Carried.Num());
  const int32 Empty=FMath::Min(Room,Stock(TEXT("jar")));
  if(const FString Line=JarsLine(Carried,Empty);!Line.IsEmpty())
   Add(TEXT("jars"),Line,In.bOut&&Empty>0,JarNote(Carried,TEXT("The station's sample case: screw-top jars, a trowel, swabs and labels. The sample key takes what the ground here holds.")));
  if(Bench.Num())
  {
   TArray<FString> Parts;for(const FJar& J:Bench)Parts.Add(FString::Printf(TEXT("jar %d (%s)"),J.N,*JarPart(J)));
   Add(TEXT("jars_bench"),FString::Printf(TEXT("%d to read: %s"),Bench.Num(),*Several(Parts)),!In.bOut,JarNote(Bench,Find(TEXT("jars_bench"))->Note));
  }
  if(const int32 Spare=Stock(TEXT("jar"))-Empty;Spare>0)Add(TEXT("jars_spare"),Plural(Spare,TEXT("empty jar"),TEXT("empty jars")),false);
 }
 // The casts: setting in the print, in the case, brought in, on the shelf (a spoilt one is nothing to have).
 {
  TArray<FString> Setting,Case,Brought,Shelf;bool bSet=false;
  for(const FCast& C:In.Casts)
  {
   switch(C.Stage)
   {
    case S47Cast::EStage::Setting:
    {
     const bool bReady=C.MinutesLeft<=0;bSet|=bReady;
     Setting.Add(FString::Printf(TEXT("cast %d (%s): %s"),C.N,*CastPart(C),bReady?TEXT("set, lift it"):*FString::Printf(TEXT("%d min to set"),FMath::Max(1,FMath::CeilToInt32(C.MinutesLeft)))));
     break;
    }
    case S47Cast::EStage::Carried:Case.Add(CastPart(C));break;
    case S47Cast::EStage::AtSaro:Brought.Add(FString::Printf(TEXT("cast %d (%s)"),C.N,*CastPart(C)));break;
    case S47Cast::EStage::Shelved:Shelf.Add(CastPart(C));break;
    default:break;
   }
  }
  if(Setting.Num())Add(TEXT("casts_setting"),Several(Setting),bSet);
  if(Case.Num())Add(TEXT("casts"),FString::Printf(TEXT("%s in the case (%s)"),*Plural(Case.Num(),TEXT("cast"),TEXT("casts")),*Several(Case)),false);
  if(Brought.Num())Add(TEXT("casts_in"),Several(Brought),!In.bOut);
  if(Shelf.Num())Add(TEXT("casts_shelf"),FString::Printf(TEXT("%d: %s"),Shelf.Num(),*Several(Shelf)),false);
 }
 // The field case's supplies.
 if(const int32 N=Stock(TEXT("plaster")))Add(TEXT("plaster"),FString::Printf(TEXT("enough for %s"),*Plural(N,TEXT("cast"),TEXT("casts"))),In.bOut&&In.CastRoom>0);
 else if(In.Wanted.Contains(TEXT("plaster")))Add(TEXT("plaster"),NoPlasterLine(),false); // DISCOVER-20261114: where a bag is had
 if(const int32 N=Stock(TEXT("bags")))Add(TEXT("bags"),Plural(N,TEXT("bag"),TEXT("bags")),In.bOut);
 if(const int32 N=Stock(TEXT("flagging")))Add(TEXT("flagging"),Plural(N,TEXT("roll"),TEXT("rolls")),In.bOut);
 if(const int32 N=Stock(TEXT("gloves")))Add(TEXT("gloves"),Plural(N,TEXT("pair"),TEXT("pairs")),false);
 // The truck's own load, what it has: the tools behind the seat always ride in it.
 {
  // (the reader: what is missing of what it should carry is said on the line itself, not only in the note)
  TArray<FString> Load;
  if(const int32 N=Stock(TEXT("spare")))Load.Add(N==1?FString(TEXT("spare wheel")):Plural(N,TEXT("spare wheel"),TEXT("spare wheels")));
  else Load.Add(TEXT("no spare wheel"));
  if(const int32 N=Stock(TEXT("water")))Load.Add(Plural(N,TEXT("can of water"),TEXT("cans of water")));
  else Load.Add(TEXT("no water"));
  if(const int32 N=Stock(TEXT("rope")))Load.Add(N==1?FString(TEXT("tow rope")):Plural(N,TEXT("tow rope"),TEXT("tow ropes")));
  if(const int32 N=Stock(TEXT("wire")))Load.Add(Plural(N,TEXT("roll of fence wire"),TEXT("rolls of fence wire")));
  Load.Add(TEXT("spade, jack and wheel brace"));
  if(!All.ContainsByPredicate([](const FLine& L){return L.Id==TEXT("load");}))Add(TEXT("load"),FString::Join(Load,TEXT(", ")),false);
  else for(FLine& L:All)if(L.Id==TEXT("load")&&L.Line.IsEmpty())L.Line=FString::Join(Load,TEXT(", "));
 }
 // The stores: a line for each thing there is, none for what is not.
 for(const FRow& R:Rows)
 {
  if(!OwnLine(R.Id)||R.Where!=EWhere::Saro)continue;
  const int32 N=Stock(R.Id);
  if(N<=0)
  {
   // none of it, but a repair or the kit wants it: the missing part is said («Compatible relays: none»)
   if(In.Wanted.Contains(R.Id))Add(R.Id,TEXT("none"),false);
   continue;
  }
  const bool bNow=(FCString::Strcmp(R.Id,TEXT("cell"))==0&&In.bLampLow)||(FCString::Strcmp(R.Id,TEXT("fuel"))==0&&In.bTankLow);
  Add(R.Id,FString::FromInt(N),bNow);
 }
 // What lies where the player was taken.
 if(In.Left.Num())Add(TEXT("left"),FString::Join(In.Left,TEXT(", ")),false);

 // Into the groups, each in the table's order (a stable sort keeps the caller's order among equals); an unknown id is kept, on me.
 TArray<FGroup> Out;
 for(int32 G=0;G<int32(EWhere::Count);++G)
 {
  FGroup Group;Group.Where=EWhere(G);
  for(const FLine& L:All)
  {
   EWhere At=L.At!=EWhere::None?L.At:Where(L.Id);
   if(At==EWhere::None)At=EWhere::OnMe;
   if(At==Group.Where&&!L.Name.IsEmpty())Group.Lines.Add(L);
  }
  Group.Lines.StableSort([](const FLine& A,const FLine& B){return Order(A.Id)<Order(B.Id);});
  if(Group.Lines.Num())Out.Add(MoveTemp(Group));
 }
 return Out;
}

bool SelfTest(TArray<FString>& Lines)
{
 bool bOk=true;
 const auto Check=[&bOk,&Lines](bool bGood,const TCHAR* Name,const FString& Got=FString())
 {
  bOk&=bGood;Lines.Add(FString(bGood?TEXT("PASS "):TEXT("FAIL "))+TEXT("INVENTORY-VIEW: ")+Name+(bGood||Got.IsEmpty()?FString():TEXT(" / ")+Got));
 };
 auto Group=[](const TArray<FGroup>& Gs,EWhere W)->const FGroup*{return Gs.FindByPredicate([W](const FGroup& G){return G.Where==W;});};
 auto LineOf=[](const FGroup* G,const TCHAR* Id)->const FLine*{return G?G->Lines.FindByPredicate([Id](const FLine& L){return L.Id==Id;}):nullptr;};
 { // the table: every id once, each in one of the four places
  TSet<FString> Seen;bool bOnce=true,bPlaced=true;
  for(const FString& Id:Ids()){bOnce&=!Seen.Contains(Id);Seen.Add(Id);bPlaced&=Where(Id)!=EWhere::None&&!Title(Id).IsEmpty();}
  Check(bOnce&&bPlaced,TEXT("the table: every id once, a place and a name each"));
  Check(Where(TEXT("stones"))==EWhere::OnMe&&Where(TEXT("plaster"))==EWhere::FieldCase&&Where(TEXT("kit:truck_tires"))==EWhere::Truck&&Where(TEXT("fuse"))==EWhere::Saro
   &&Where(TEXT("thermos"))==EWhere::Truck&&Where(TEXT("cigarettes"))==EWhere::OnMe&&Where(TEXT("flying carpet"))==EWhere::None,TEXT("Where: the pocket, the case, the truck, the stores; unknown is none"));
 }
 { // nothing owned: no group at all but the truck's tools; no counter for what is not there
  FInput In;
  const TArray<FGroup> Gs=Gather(In);
  Check(Gs.Num()==1&&Gs[0].Where==EWhere::Truck&&Gs[0].Lines.Num()==1&&Gs[0].Lines[0].Line==TEXT("no spare wheel, no water, spade, jack and wheel brace"),TEXT("empty lists: the truck's tools, and the wheel and water it lacks said on the line"),Gs.Num()?Gs[0].Lines[0].Line:FString());
  In.Stock.Add(TEXT("fuse"),0);In.Stock.Add(TEXT("jar"),0);In.Stock.Add(TEXT("plaster"),0);
  const TArray<FGroup> Zero=Gather(In);
  Check(!Group(Zero,EWhere::Saro)&&!Group(Zero,EWhere::FieldCase),TEXT("a stock of nought is not a line"));
  In.Wanted={TEXT("relay"),TEXT("fuse")};
  const TArray<FGroup> Want=Gather(In);
  const FLine* Relay=LineOf(Group(Want,EWhere::Saro),TEXT("relay"));
  Check(Relay&&Relay->Name==TEXT("Compatible relays")&&Relay->Line==TEXT("none")&&LineOf(Group(Want,EWhere::Saro),TEXT("fuse"))&&!LineOf(Group(Want,EWhere::Saro),TEXT("donor")),
   TEXT("what a repair wants and there is none of is said: «Compatible relays: none»"));
  // DISCOVER-20261114: with Freeform's stock live, no plaster is said under FIELD CASE with where and when it is sold
  Check(!LineOf(Group(Want,EWhere::FieldCase),TEXT("plaster")),TEXT("DISCOVER: no plaster line unless the caller asks for it"));
  In.Wanted.Add(TEXT("plaster"));
  const TArray<FGroup> NoneGs=Gather(In);
  const FLine* None=LineOf(Group(NoneGs,EWhere::FieldCase),TEXT("plaster"));
  Check(None&&None->Line==NoPlasterLine()&&!None->bNow&&!LineOf(Group(NoneGs,EWhere::Saro),TEXT("plaster")),TEXT("DISCOVER: «No plaster (Caliche Feed & Seed, 7 AM to 6 PM)» under FIELD CASE"),None?None->Line:FString());
  In.Stock.Add(TEXT("plaster"),1);
  const TArray<FGroup> SomeGs=Gather(In);
  const FLine* Some=LineOf(Group(SomeGs,EWhere::FieldCase),TEXT("plaster"));
  Check(Some&&Some->Line==TEXT("enough for 1 cast"),TEXT("DISCOVER: with plaster in the case its line is as before"),Some?Some->Line:FString());
 }
 { // the case and the stores, full
  using namespace S47Samples;
  FInput In;In.bOut=true;
  In.Stock.Add(TEXT("jar"),9);In.Stock.Add(TEXT("plaster"),3);In.Stock.Add(TEXT("fuse"),2);In.Stock.Add(TEXT("spare"),1);In.Stock.Add(TEXT("water"),2);In.Stock.Add(TEXT("gloves"),1);
  FJar A;A.N=1;A.Kind=EKind::Soil;A.Trace=ETrace::Ring;A.Place=TEXT("the windmill");A.Night=4;
  FJar B;B.N=2;B.Kind=EKind::Hair;B.Trace=ETrace::Carcass;B.Place=TEXT("the dry wash");B.Night=5;
  FJar C;C.N=3;C.Kind=EKind::Soil;C.Trace=ETrace::Ordinary;C.Place=TEXT("the tank");C.Night=3;C.bIn=true;
  FJar D=C;D.N=5;D.bRead=true;
  In.Jars={A,B,C,D};
  FCast Wet;Wet.N=1;Wet.Shape=S47Cast::EShape::Small;Wet.Place=TEXT("the shoulder");Wet.Night=5;Wet.MinutesLeft=12.2;
  FCast Up=Wet;Up.N=2;Up.Stage=S47Cast::EStage::Shelved;
  In.Casts={Wet,Up};
  FLine Stones;Stones.Id=TEXT("stones");Stones.Name=TEXT("Stones");Stones.Line=TEXT("Jacket pocket");Stones.bNow=true;
  FLine Recorder;Recorder.Id=TEXT("recorder");Recorder.Name=TEXT("Field recorder");Recorder.At=EWhere::Saro;
  FLine Camera;Camera.Id=TEXT("camera");Camera.Name=TEXT("Field camera");
  In.Things={Stones,Recorder,Camera};
  const TArray<FGroup> Gs=Gather(In);
  Check(Gs.Num()==4&&Gs[0].Where==EWhere::OnMe&&Gs[1].Where==EWhere::FieldCase&&Gs[2].Where==EWhere::Truck&&Gs[3].Where==EWhere::Saro,TEXT("four groups, in the page's order"));
  const FLine* Jars=LineOf(Group(Gs,EWhere::FieldCase),TEXT("jars"));
  Check(Jars&&Jars->Line==TEXT("6 jars: 2 full (ring soil, the windmill, night 4; hide hair, the dry wash, night 5), 4 empty")&&Jars->bNow,TEXT("the jars' line: full with what and where, the empty filled from stock"),Jars?Jars->Line:FString());
  const FLine* Spare=LineOf(Group(Gs,EWhere::Saro),TEXT("jars_spare"));
  Check(Spare&&Spare->Line==TEXT("5 empty jars"),TEXT("the empty jars the case has no room for are at SARO"),Spare?Spare->Line:FString());
  const FLine* Bench=LineOf(Group(Gs,EWhere::Saro),TEXT("jars_bench"));
  Check(Bench&&Bench->Line.StartsWith(TEXT("1 to read: jar 3"))&&!Bench->bNow,TEXT("a jar brought in waits at the bench, a jar read is gone on to Dr. Ward; not usable out on the land"));
  const FLine* Wets=LineOf(Group(Gs,EWhere::FieldCase),TEXT("casts_setting"));
  Check(Wets&&Wets->Line==TEXT("cast 1 (small narrow print, the shoulder, night 5): 13 min to set")&&!Wets->bNow,TEXT("a setting cast, with its minutes"),Wets?Wets->Line:FString());
  Check(LineOf(Group(Gs,EWhere::Saro),TEXT("casts_shelf"))&&LineOf(Group(Gs,EWhere::FieldCase),TEXT("plaster"))&&LineOf(Group(Gs,EWhere::FieldCase),TEXT("plaster"))->Line==TEXT("enough for 3 casts")
   &&LineOf(Group(Gs,EWhere::FieldCase),TEXT("plaster"))->bNow,TEXT("the shelf at SARO, the plaster in the case and usable out there"));
  const FLine* Load=LineOf(Group(Gs,EWhere::Truck),TEXT("load"));
  Check(Load&&Load->Line==TEXT("spare wheel, 2 cans of water, spade, jack and wheel brace"),TEXT("the truck's load, what it has"),Load?Load->Line:FString());
  Check(LineOf(Group(Gs,EWhere::Saro),TEXT("recorder"))&&!LineOf(Group(Gs,EWhere::OnMe),TEXT("recorder")),TEXT("a thing that says where it is goes there (the recorder on the desk)"));
  Check(Group(Gs,EWhere::OnMe)->Lines.Num()==2&&Group(Gs,EWhere::OnMe)->Lines[0].Id==TEXT("camera")&&Group(Gs,EWhere::OnMe)->Lines[1].Id==TEXT("stones"),TEXT("in the table's order: the camera before the stones"));
  Check(LineOf(Group(Gs,EWhere::Saro),TEXT("fuse"))&&LineOf(Group(Gs,EWhere::Saro),TEXT("fuse"))->Line==TEXT("2")&&!LineOf(Group(Gs,EWhere::Saro),TEXT("relay")),TEXT("the stores: what there is, nothing for what is not"));
  In.bOut=false;
  const TArray<FGroup> Home=Gather(In);
  Check(LineOf(Group(Home,EWhere::Saro),TEXT("jars_bench"))->bNow&&!LineOf(Group(Home,EWhere::FieldCase),TEXT("jars"))->bNow,TEXT("at SARO the bench is usable now, the case not"));
  In.Jars={A,B,A,B,A,B};
  Check(LineOf(Group(Gather(In),EWhere::FieldCase),TEXT("jars"))->Line.EndsWith(TEXT(" and 3 more)")),TEXT("six full: three said, and the rest counted"));
  In.Stock.Add(TEXT("jar"),0);In.Jars.Reset();In.Casts.Reset();In.Stock.Add(TEXT("plaster"),0);In.Stock.Add(TEXT("gloves"),0);
  Check(!Group(Gather(In),EWhere::FieldCase),TEXT("an empty case is no group"));
 }
 { // PLAYTEST-D74-20261115: the logger's lines say where, pass the lint, and give nothing away
  bool bLint=true;
  for(const FString& L:{LoggerIssueLine(),LoggerIssueWhy(),LoggerState(false,false,false),LoggerState(true,false,false),LoggerState(true,true,false),LoggerState(true,true,true)})bLint&=S47Script::LintText(L).IsEmpty()&&!L.Contains(TEXT("anomal"))&&!L.Contains(TEXT("signal"));
  Check(bLint&&LoggerIssueLine().Contains(TEXT("CALIBRATION / REPAIR"))&&LoggerIssueLine().Contains(TEXT("east wing"))&&LoggerIssueWhy().Contains(TEXT("field post marked on your map"))&&LoggerState(true,false,false).Contains(TEXT("CALIBRATION")),TEXT("field logger: first issue at PARTS STORAGE, then the bench; lint clean"));
 }
 return bOk;
}
}
