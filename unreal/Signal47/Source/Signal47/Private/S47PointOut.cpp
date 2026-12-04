#include "S47PointOut.h"
#include "S47Freeform.h"
#include "S47FreeformCases.h"
#include "S47Places.h"
#include "S47NightLine.h"
#include "S47Radio.h"
#include "S47Dossier.h"
#include "S47RadioTips.h"
#include "S47EventPlaces.h"
#include "S47Happenings.h"
#include "S47CaseTokens.h"
#include "S47Crosstalk.h"
#include "HAL/IConsoleManager.h"

// PLAN-CHECK-5 / P3: see S47PointOut.h.
namespace S47PointOutLocal
{
 TAutoConsoleVariable<int32> CvPointOut(TEXT("s47.case.PointOut"),1,TEXT("PLAN-CHECK-5 / P3: OUT ON THE LAND points out one place a day (a thing moved there since yesterday, yesterday's bearing, a place heard of, else one nobody has named), pencilled on the map and said on the case board and NOW; out there the night watch is held (the tested board's magnetometer control is read there only). A 1420 caller's statement backed up by a registered photograph is confirmed by Earl in his next turn, with his recorded words only, and the town's trust is one up. 1 on, 0 exactly as before. Read live."));
 TAutoConsoleVariable<int32> CvSpineFirst(TEXT("s47.case.SpineFirst"),1,TEXT("N-27: one pointer a night. On a night the beat table holds a place all night (not the displayed row), OUT ON THE LAND points at that place when its control can be read there (and no mission holds it), else it stands aside tonight; a pick already shown that morning is kept when the place does not fit; it never points somewhere else beside the spine's place. Tonight's lure still goes first. 1 on, 0 exactly as before. Read live."));
 const TCHAR* const Mark=TEXT("-AT-");
 // the event places' catalogue, as a pure table (no world): the titles a place is said by
 const FS47EventPlaces& Catalogue(){static const FS47EventPlaces C(nullptr);return C;}
}

bool S47PointOut::On(){return S47PointOutLocal::CvPointOut.GetValueOnGameThread()!=0;}

S47PointOut::FPick S47PointOut::Choose(const TArray<FString>& Moved,const TArray<TPair<FString,double>>& Bearings,const TArray<FString>& Heard,const FString& Unknown,uint32 Turn)
{
 FPick P;
 if(!Moved.IsEmpty()){P.Place=Moved[int32(Turn%uint32(Moved.Num()))];P.Why=EWhy::Moved;return P;}
 if(!Bearings.IsEmpty()){P.Place=Bearings.Last().Key;P.Why=EWhy::Bearing;P.Az=Bearings.Last().Value;return P;}
 if(!Heard.IsEmpty()){P.Place=Heard[int32(Turn%uint32(Heard.Num()))];P.Why=EWhy::Heard;return P;}
 if(!Unknown.IsEmpty()){P.Place=Unknown;P.Why=EWhy::Unknown;}
 return P;
}
FString S47PointOut::Pack(const FPick& P)
{
 if(P.Place.IsEmpty())return FString();
 return FString::Printf(TEXT("%s;%d;%d"),*P.Place,int32(P.Why),P.Az>=0?int32(FS47Places::Whole(P.Az)):-1);
}
S47PointOut::FPick S47PointOut::Unpack(const FString& Packed)
{
 FPick P;TArray<FString> Parts;Packed.ParseIntoArray(Parts,TEXT(";"),false);
 if(Parts.IsEmpty()||Parts[0].IsEmpty())return P;
 P.Place=Parts[0].Left(48);
 const int32 Why=Parts.Num()>1?FCString::Atoi(*Parts[1]):int32(EWhy::Heard);
 P.Why=Why>=int32(EWhy::Moved)&&Why<=int32(EWhy::Tonight)?EWhy(Why):EWhy::Heard;
 const int32 Az=Parts.Num()>2?FCString::Atoi(*Parts[2]):-1;
 P.Az=(P.Why==EWhy::Bearing||P.Why==EWhy::Tonight)&&Az>=0&&Az<360?double(Az):-1.;
 if(P.Why==EWhy::Bearing&&P.Az<0)P.Why=EWhy::Heard;
 return P;
}
FString S47PointOut::Tag(const FString& PlanId,const FPick& P)
{
 const FString Packed=Pack(P);
 return Packed.IsEmpty()?PlanId:PlanId+S47PointOutLocal::Mark+Packed;
}
S47PointOut::FPick S47PointOut::PickOf(const FString& PlanId)
{
 const int32 At=PlanId.Find(S47PointOutLocal::Mark,ESearchCase::CaseSensitive);
 return At==INDEX_NONE?FPick():Unpack(PlanId.Mid(At+4));
}
FString S47PointOut::PlaceOf(const FString& PlanId){return PickOf(PlanId).Place;}
FString S47PointOut::Shown(const FString& PlanId)
{
 const int32 At=PlanId.Find(S47PointOutLocal::Mark,ESearchCase::CaseSensitive);
 return At==INDEX_NONE?PlanId:PlanId.Left(At);
}
bool S47PointOut::Answers(const FString& FindingId,const FString& Place)
{
 return !Place.IsEmpty()&&FindingId==TEXT("place_")+Place+TEXT("_needle");
}
FString S47PointOut::TitleFor(const FString& Place)
{
 // never FS47Places' own title (it names Saucer Rock): the event places' title, which says where
 const FS47EventPlace* E=Place.IsEmpty()?nullptr:S47PointOutLocal::Catalogue().Find(Place);
 return E&&!E->Title.IsEmpty()?E->Title:FString(TEXT("a place out on the land"));
}
bool S47PointOut::Fits(const FString& Place)
{
 const FS47Places::FDef* D=FS47Places::Def(Place);
 return D&&!FS47Places::AtSaro(D->Id)&&D->Needle&&D->Needle[0]&&S47PointOutLocal::Catalogue().Find(Place)!=nullptr;
}
FString S47PointOut::CardLine(const FPick& P,const FString& Title,double BackBy,bool bControl)
{
 if(P.Place.IsEmpty())return FString();
 FString Why;
 switch(P.Why)
 {
 case EWhy::Moved:Why=TEXT(": something there has been moved since yesterday.");break;
 case EWhy::Bearing:Why=FString::Printf(TEXT(", on yesterday's bearing (%03d degrees from the station)."),int32(FS47Places::Whole(P.Az)));break;
 case EWhy::Unknown:Why=TEXT(": nobody has named it to you yet. It is pencilled on your map.");break;
 case EWhy::Tonight:Why=P.Az>=0?FString::Printf(TEXT(", on tonight's bearing (%03d degrees from the station)."),int32(FS47Places::Whole(P.Az))):FString(TEXT(", on tonight's bearing from the station."));break;
 case EWhy::Heard:default:Why=TEXT(": you have heard of it and not been out there yet.");break;
 }
 FString Line=TEXT("The case points out ")+Title+Why;
 Line+=bControl?TEXT(" Read the magnetometer there; a reading anywhere else stays a record."):TEXT(" Bring in what you find there.");
 // the night watch's hour on paper (never one of Story's clocks), and what going out does to it
 if(BackBy>=0)Line+=FString::Printf(TEXT(" Back by %s for the night watch, or stay out: while you are out there it is held until 06:30 at the full rate."),*FS47Places::SlipClock(BackBy));
 return Line;
}
FString S47PointOut::ElsewhereLine(const FString& Title)
{
 return FString::Printf(TEXT("Kept as a record. The case's magnetometer control is read at %s, nowhere else."),*Title);
}

bool S47PointOut::LureFirst(bool bOn,bool bLure,const FString& LurePlace,double Az,bool bFits,FPick& OutPick)
{
 OutPick=FPick();
 if(!bOn||!bLure)return false;
 if(!LurePlace.IsEmpty()&&bFits){OutPick.Place=LurePlace;OutPick.Why=EWhy::Tonight;OutPick.Az=FMath::IsFinite(Az)&&Az>=0&&Az<360?Az:-1.;}
 return true;
}
bool S47PointOut::Repoint(bool bOn,bool bLureDecides,const FString& Kept,const FString& LurePlace){return bOn&&bLureDecides&&Unpack(Kept).Place!=LurePlace;}
bool S47PointOut::LureNow(const FS47FreeformSession& F,FPick& OutPick)
{
 OutPick=FPick();
 if(!S47Crosstalk::HookWaitsOn())return false;
 FName Hook;FString Place;bool bCaught=false,bOpen=false;
 if(!F.CrosstalkLureTonight(F.Day(),Hook,Place,bCaught,bOpen))return false;
 // the circle's degrees as pencilled tonight (the caught one's or the wide one's)
 double Az=-1;
 if(F.Places&&!Place.IsEmpty())for(const FS47Places::FBearing& B:F.Places->Bearings())if(B.Day==F.Day()&&B.Why==FS47Places::NoteCrosstalk&&B.Target==Place)Az=B.Az;
 return LureFirst(true,true,Place,Az,Fits(Place),OutPick);
}

bool S47PointOut::SpineOn(){return S47PointOutLocal::CvSpineFirst.GetValueOnGameThread()!=0;}
bool S47PointOut::SpineFirst(bool bOn,const FString& SpinePlace,bool bFits,FPick& OutPick)
{
 OutPick=FPick();
 if(!bOn||SpinePlace.IsEmpty())return false;
 if(bFits){OutPick.Place=SpinePlace;OutPick.Why=EWhy::Tonight;}
 return true;
}
bool S47PointOut::SpineNow(const FS47FreeformSession& F,FPick& OutPick)
{
 OutPick=FPick();
 if(!SpineOn()||!F.Happenings)return false;
 const int32 Today=F.Day();
 // cached per day (and session, seed): the beat table's place does not move through a night
 static const FS47FreeformSession* CSess=nullptr;static int32 CDay=-1,CSeed=0;static bool CDecides=false;static FPick CPick;
 if(CSess==&F&&CDay==Today&&CSeed==int32(F.Seed())){OutPick=CPick;return CDecides;}
 const auto Keep=[&](bool bD){CSess=&F;CDay=Today;CSeed=int32(F.Seed());CDecides=bD;CPick=OutPick;return bD;};
 TArray<FString> Missions;if(F.EventPlaces)Missions=F.EventPlaces->MissionHeld(Today);
 // the spine's row (its first held place); the first that can take the case, else the first held (the case then stands aside)
 const TArray<FString> Held=F.Happenings->SpineHeldPlaces(Today);
 if(Held.Num()==0)return Keep(false); // no spine place tonight: the case points as before, so the night never has none
 FString Use=Held[0];
 for(const FString& H:Held)if(Fits(H)&&!Missions.Contains(H)){Use=H;break;}
 return Keep(SpineFirst(true,Use,Fits(Use)&&!Missions.Contains(Use),OutPick));
}

S47PointOut::FPick S47PointOut::PickFor(const FS47FreeformSession& F)
{
 if(!F.Places)return FPick();
 // HOOK-WAITS-20261203 (s47.hive.HookWaits): tonight's lure first, and it holds the pick (none when its place cannot take the case)
 if(FPick Lure;LureNow(F,Lure))return Lure;
 // N-27 (s47.case.SpineFirst): then the spine's row; one pointer a night
 if(FPick Spine;SpineNow(F,Spine))return Spine;
 const FS47Places& P=*F.Places;const int32 Today=F.Day();
 // never a place held tonight: a spine beat's, a recovery team's still to come, a planned mission's
 TArray<FString> Held;
 if(F.Happenings)Held.Append(F.Happenings->SpineHeldPlaces(Today));
 for(const FString& H:S47CaseTokens::HeldTonight(F))Held.AddUnique(H);
 if(F.EventPlaces)for(const FString& H:F.EventPlaces->MissionHeld(Today))Held.AddUnique(H);
 const auto Open=[&Held](const FString& Id){return Fits(Id)&&!Held.Contains(Id);};
 TArray<FString> Moved,Heard;TArray<TPair<FString,double>> Bearings;
 for(const FS47Places::FDef& D:FS47Places::Defs())
 {
  if(!Open(D.Id))continue;
  // a thing moved since yesterday, at a place the player has found (FS47Places::DriftOf, what the world itself shifts)
  if(Today>1&&FS47Places::Drifts(D.Id)&&P.Found(D.Id)&&FVector2D::Distance(FS47Places::DriftOf(D.Id,F.Seed(),Today),FS47Places::DriftOf(D.Id,F.Seed(),Today-1))>MovedM)Moved.Add(D.Id);
  if(P.Heard(D.Id)&&!P.Found(D.Id))Heard.Add(D.Id);
 }
 for(const FS47Places::FBearing& B:P.Bearings())if(B.Day==Today-1&&!B.bCar&&Open(B.Target))Bearings.Add(TPair<FString,double>(B.Target,B.Az));
 FString Unknown;for(int32 Try=0;Try<6&&Unknown.IsEmpty();++Try){Unknown=P.NextUnknown(Today*11+8+Try*7919);if(!Open(Unknown))Unknown.Empty();}
 return Choose(Moved,Bearings,Heard,Unknown,uint32(Today)*2654435761u^uint32(F.Seed()));
}
S47PointOut::FPick S47PointOut::PlannedPick(const FS47FreeformSession& F)
{
 if(!On())return FPick();
 const auto* C=F.CaseFile().Get(FS47FreeformCases::LandLine);if(!C||!C->bOpen||C->bConcluded)return FPick();
 // a planned control carries its own place (the tested board); the simple board's question its day's
 if(C->Planned==FS47FreeformCases::LandNeedle)if(const FPick P=PickOf(C->PlannedJob);!P.Place.IsEmpty())return P;
 if(FS47FreeformSession::SimpleCasesOn())return !F.CasesHeld()&&C->PointedDay==F.Day()?Unpack(C->Pointed):FPick();
 return FPick();
}
FString S47PointOut::PlannedPlace(const FS47FreeformSession& F){return PlannedPick(F).Place;}
FString S47PointOut::PlannedLine(const FS47FreeformSession& F)
{
 const FPick P=PlannedPick(F);if(P.Place.IsEmpty())return FString();
 double Up=0,Suggested=0;const bool bWatch=F.NightWatchOpen(Up,Suggested);
 return CardLine(P,TitleFor(P.Place),bWatch?Up*3600.:-1.,!FS47FreeformSession::SimpleCasesOn());
}
void FS47FreeformSession::StepPointOut()
{
 if(!S47PointOut::On()||!SimpleCasesOn()||CasesHeld())return;
 constexpr int32 Line=FS47FreeformCases::LandLine;
 const auto* C=Cases.Get(Line);if(!C||!C->bOpen||C->bConcluded)return;
 // once a day: today's pick is kept (and saved), so the place does not wander as the day's places are heard of; HOOK-WAITS-20261203
 // (s47.hive.HookWaits): but tonight's lure, once caught or circled wide, takes it over and holds it (one night, one place)
 if(C->PointedDay==DayNumber)
 {
  S47PointOut::FPick Lure;
  const bool bLure=S47PointOut::LureNow(*this,Lure);
  if(bLure)
  {
   if(!S47PointOut::Repoint(bLure,bLure,C->Pointed,Lure.Place))return;
   UE_LOG(LogTemp,Display,TEXT("S47: hook waits: OUT ON THE LAND gives today's place over to tonight's lure (%s)"),Lure.Place.IsEmpty()?TEXT("none: its place cannot take the case"):*Lure.Place);
  }
  else
  {
   S47PointOut::FPick Spine;
   const bool bSpine=S47PointOut::SpineNow(*this,Spine);
   // a pick already shown is kept when the spine's place does not fit (stands aside): only a fitting place takes it over
   if(Spine.Place.IsEmpty()||!S47PointOut::Repoint(bSpine,bSpine,C->Pointed,Spine.Place))return;
   UE_LOG(LogTemp,Display,TEXT("S47: point out: OUT ON THE LAND gives today's place over to the night's row (%s)"),Spine.Place.IsEmpty()?TEXT("none: its place cannot take the case"):*Spine.Place);
  }
 }
 const S47PointOut::FPick P=S47PointOut::PickFor(*this);
 Cases.SetPointed(Line,S47PointOut::Pack(P),DayNumber);
 if(P.Place.IsEmpty())return;
 if(Places&&!Places->Found(P.Place))Places->Hear(P.Place);
 UE_LOG(LogTemp,Display,TEXT("S47: OUT ON THE LAND points out %s today (day %d, why %d)"),*P.Place,DayNumber,int32(P.Why));
 Changed(FString(FS47FreeformCases::Def(Line).Title)+TEXT(" / ")+S47PointOut::PlannedLine(*this));
}

bool S47PointOut::OnAir(const FString& Who){return Who.Contains(TEXT("1420"));}
const TCHAR* S47PointOut::OnAirText()
{
 // The Night Line's rx_sheriff, word for word (its clip, NL_rx_sheriff, is in the radiohost bank): the self-test holds the two together.
 return TEXT("The sheriff's office called to say thank you to whoever's keeping that log out at the observatory. I don't know what that means. I'm passing it on.");
}
FString S47PointOut::ToastText(const FString& Who,const FString& Title)
{
 FString W=Who;if(!W.IsEmpty())W[0]=FChar::ToLower(W[0]);
 return FString::Printf(TEXT("1420 / Earl passes on the county's thanks for the station's log. Your photograph of %s backed up %s."),*Title,*W);
}
FString S47PointOut::LogText(const FString& Who,const FString& Title,bool bHeard)
{
 FString W=Who;if(!W.IsEmpty())W[0]=FChar::ToLower(W[0]);
 const FString Said=FString::Printf(TEXT("\"%s\""),OnAirText());
 const FString Why=FString::Printf(TEXT("Your registered photograph of %s backed up what %s said on his programme. The station was right, and the town has heard it."),*Title,*W);
 return bHeard?TEXT("1420, Earl on the air: ")+Said+TEXT("\n")+Why:TEXT("Earl's note: read this on the air for you. ")+Said+TEXT("\n")+Why;
}

bool S47PointOut::SelfTest(TArray<FString>& Lines)
{
 bool OK=true;
 const auto Check=[&](bool B,const TCHAR* Why){OK&=B;Lines.Add(FString::Printf(TEXT("%s point out: %s"),B?TEXT("PASS"):TEXT("FAIL"),Why));};
 {
  // the plan's order: moved, yesterday's bearing (the newest), heard of, unknown
  const TArray<TPair<FString,double>> Two={TPair<FString,double>(TEXT("mine"),100.),TPair<FString,double>(TEXT("tank"),200.)};
  const FPick A=Choose({TEXT("stake")},Two,{TEXT("shack")},TEXT("cow"));
  const FPick B=Choose({},Two,{TEXT("shack")},TEXT("cow"));
  const FPick C=Choose({},{},{TEXT("shack"),TEXT("mine")},TEXT("cow"));
  const FPick D=Choose({},{},{},TEXT("cow"));
  const FPick E=Choose({},{},{},FString());
  const FPick G=Choose({},{},{TEXT("shack"),TEXT("mine")},TEXT("cow"),1);const FPick K=Choose({TEXT("stake"),TEXT("cairn")},{},{},FString(),3);
  Check(A.Place==TEXT("stake")&&A.Why==EWhy::Moved&&B.Place==TEXT("tank")&&B.Why==EWhy::Bearing&&B.Az==200.&&C.Place==TEXT("shack")&&C.Why==EWhy::Heard
   &&D.Place==TEXT("cow")&&D.Why==EWhy::Unknown&&E.Place.IsEmpty()&&E.Why==EWhy::None&&G.Place==TEXT("mine")&&K.Place==TEXT("cairn"),
   TEXT("the place in the plan's order: a thing moved, yesterday's newest bearing, a place heard of, else one nobody has named; the day turns which"));
 }
 {
  // the pick rides on the plan id (a save and Continue keep the plan id as it is), and the board shows the id without it
  FPick P;P.Place=TEXT("tank");P.Why=EWhy::Bearing;P.Az=147.2;
  const FString Id=Tag(TEXT("FIELD-D0012-CASE9-T2"),P);const FPick Back=PickOf(Id);
  bool bTag=Back.Place==TEXT("tank")&&Back.Why==EWhy::Bearing&&Back.Az==148.&&Shown(Id)==TEXT("FIELD-D0012-CASE9-T2")&&PlaceOf(Id)==TEXT("tank");
  bTag&=PlaceOf(TEXT("FIELD-D0012-CASE9-T2")).IsEmpty()&&Shown(TEXT("FIELD-D0001-CASE9-T3-TAPE0"))==TEXT("FIELD-D0001-CASE9-T3-TAPE0")&&Tag(TEXT("X"),FPick())==TEXT("X");
  bTag&=Unpack(TEXT("mine")).Place==TEXT("mine")&&Unpack(TEXT("mine")).Why==EWhy::Heard&&Unpack(TEXT("mine;2;-1")).Why==EWhy::Heard&&Unpack(FString()).Place.IsEmpty();
  Check(bTag,TEXT("the pick is kept on the plan id and read back (its degrees never 47); an id without one, and an older save's, read as they were"));
  // HOOK-WAITS-20261203 (s47.hive.HookWaits): tonight's lure first, and it holds the day's pick; 0 (or no lure): the plan's order as before
  {
   FPick HwL,HwN,HwBad,HwOff,HwGone;
   bool bLure=LureFirst(true,true,TEXT("tank"),212.4,true,HwL)&&HwL.Place==TEXT("tank")&&HwL.Why==EWhy::Tonight&&HwL.Az>212.&&HwL.Az<213.;
   bLure&=LureFirst(true,true,TEXT("tank"),-1.,true,HwN)&&HwN.Az<0&&HwN.Why==EWhy::Tonight;
   bLure&=LureFirst(true,true,TEXT("motel"),90.,false,HwBad)&&HwBad.Place.IsEmpty()&&LureFirst(true,true,FString(),90.,true,HwGone)&&HwGone.Place.IsEmpty();
   bLure&=!LureFirst(false,true,TEXT("tank"),212.,true,HwOff)&&HwOff.Place.IsEmpty()&&!LureFirst(true,false,TEXT("tank"),212.,true,HwOff);
   // N-27: the spine's row first (after the lure); a place that cannot take the case, or an empty one, and the case stands aside
   {
    FPick SpL,SpBad,SpOff,SpNone;
    bool bSp=SpineFirst(true,TEXT("tank"),true,SpL)&&SpL.Place==TEXT("tank")&&SpL.Why==EWhy::Tonight;
    bSp&=SpineFirst(true,TEXT("saro"),false,SpBad)&&SpBad.Place.IsEmpty();
    bSp&=!SpineFirst(false,TEXT("tank"),true,SpOff)&&SpOff.Place.IsEmpty()&&!SpineFirst(true,FString(),true,SpNone)&&SpNone.Place.IsEmpty();
    Check(bSp,TEXT("N-27: on a spine night the case points at the spine's place when it fits, else stands aside; no spine place or 0: the plan's order"));
   }
   // the kept pick is taken over once, then held by its place: the circle's degrees moving never takes it again; no lure, or 0: never
   const FString HwMorning=Pack(Choose({},{},{TEXT("shack")},TEXT("cow")));
   FPick HwMoved=HwL;HwMoved.Az=230.;
   bLure&=Repoint(true,true,HwMorning,HwL.Place)&&!Repoint(true,true,Pack(HwL),HwL.Place)&&!Repoint(true,true,Pack(HwMoved),HwL.Place)
    &&Repoint(true,true,HwMorning,HwBad.Place)&&!Repoint(true,true,FString(),HwBad.Place)&&!Repoint(false,false,HwMorning,HwL.Place)&&!Repoint(true,false,HwMorning,HwL.Place);
   // kept and read back as tonight's, its degrees never 47; an unknown why past it reads as heard of, as before
   FPick HwL47=HwL;HwL47.Az=47.;
   const FPick HwBack=Unpack(Pack(HwL)),HwBack47=Unpack(Pack(HwL47));
   bLure&=HwBack.Place==TEXT("tank")&&HwBack.Why==EWhy::Tonight&&HwBack.Az==212.&&HwBack47.Az==48.&&Unpack(TEXT("tank;6;100")).Why==EWhy::Heard&&Unpack(TEXT("tank;5;-1")).Az<0;
   bLure&=CardLine(HwL,TEXT("the water tank on the old grade"),-1).Contains(TEXT("tonight's bearing (212 degrees"))&&CardLine(HwN,TEXT("x"),-1).Contains(TEXT("tonight's bearing from the station."))
    &&!CardLine(HwL,TEXT("x"),-1).Contains(TEXT("yesterday"));
   Check(bLure,TEXT("hook waits: tonight's caught or wide lure comes before the plan's order and holds the day's pick (none when its place cannot take the case: one place a night); 0 or no lure: as before"));
  }
  Check(Answers(TEXT("place_tank_needle"),TEXT("tank"))&&!Answers(TEXT("place_mine_needle"),TEXT("tank"))&&!Answers(TEXT("place_tank"),TEXT("tank"))&&!Answers(TEXT("place__needle"),FString()),
   TEXT("only the magnetometer read at the pointed place answers the control"));
  Check(Holds(0)&&Holds(HoldM)&&!Holds(HoldM+1)&&!Holds(-1),TEXT("the night watch is held within a kilometre of the place, not further, not when unknown"));
  Check(Fits(TEXT("tank"))&&!Fits(TEXT("motel"))&&!Fits(TEXT("kitchen"))&&!Fits(TEXT("nowhere"))&&!Fits(FString()),TEXT("a place out on the land, never one at SARO or none"));
 }
 {
  // the simple board's day pick is saved with the question and survives a Continue; an older save has none; closed, it goes
  FS47FreeformCases Cases;Cases.Reset(1986);
  FPick P;P.Place=TEXT("windmill");P.Why=EWhy::Moved;
  bool bSaved=!Cases.SetPointed(FS47FreeformCases::LandLine,Pack(P),9)&&Cases.Open(FS47FreeformCases::LandLine,9,20*3600.)&&Cases.SetPointed(FS47FreeformCases::LandLine,Pack(P),9);
  FS47FreeformCases Back;Back.Load(S47J::Read(S47J::Write(Cases.Save())),1986);
  const auto* C=Back.Get(FS47FreeformCases::LandLine);
  bSaved&=C&&C->PointedDay==9&&Unpack(C->Pointed).Place==TEXT("windmill")&&Unpack(C->Pointed).Why==EWhy::Moved&&S47J::Write(Back.Save())==S47J::Write(Cases.Save());
  FS47FreeformCases None;None.Reset(1986);None.Open(FS47FreeformCases::LandLine,9,20*3600.);
  FS47FreeformCases NoneBack;NoneBack.Load(S47J::Read(S47J::Write(None.Save())),1986);
  bSaved&=!S47J::Write(None.Save()).Contains(TEXT("pointed"))&&NoneBack.Get(FS47FreeformCases::LandLine)->Pointed.IsEmpty()&&NoneBack.Get(FS47FreeformCases::LandLine)->PointedDay==0;
  Check(bSaved,TEXT("the day's pointed place is saved with the open question and read back the same; a save without one writes nothing new"));
  Check(FS47FreeformCases::Def(FS47FreeformCases::LandLine).Tests[FS47FreeformCases::LandNeedle].Condition==FS47FreeformCases::ECondition::PointedOut
   &&FS47FreeformCases::FieldCondition(FS47FreeformCases::ECondition::PointedOut)&&FS47FreeformCases::FieldCondition(FS47FreeformCases::ECondition::FieldWork)&&!FS47FreeformCases::FieldCondition(FS47FreeformCases::ECondition::Generator)
   &&FS47FreeformCases::Offered(FS47FreeformCases::LandLine,FS47FreeformCases::LandNeedle),
   TEXT("the land's magnetometer control is a pointed-out control, field work as before, still offered"));
 }
 {
  // the words: plain, the clock never one of Story's, no word the happenings and week case keep out
  FPick M;M.Place=TEXT("stake");M.Why=EWhy::Moved;FPick B;B.Place=TEXT("tank");B.Why=EWhy::Bearing;B.Az=47;FPick H;H.Place=TEXT("shack");H.Why=EWhy::Heard;FPick U;U.Place=TEXT("cow");U.Why=EWhy::Unknown;
  FPick T;T.Place=TEXT("tank");T.Why=EWhy::Tonight;T.Az=147;
  TArray<FString> All;
  for(const FPick& P:{M,B,H,U,T})for(const bool bCtl:{false,true}){All.Add(CardLine(P,TEXT("the water tank on the old grade"),20*3600.+15*60.,bCtl));All.Add(CardLine(P,TEXT("the line shack"),25.*3600.+47*60.,bCtl));}
  All.Add(ElsewhereLine(TEXT("the line shack")));All.Add(ToastText(TEXT("A man calling 1420"),TEXT("the line shack")).Replace(TEXT("1420"),TEXT("")));
  All.Add(LogText(TEXT("A caller on 1420"),TEXT("the line shack"),true).Replace(TEXT("1420"),TEXT("")));All.Add(LogText(TEXT("A caller on 1420"),TEXT("the line shack"),false).Replace(TEXT("1420"),TEXT("")));
  bool bClean=CardLine(FPick(),TEXT("x"),-1).IsEmpty()&&CardLine(B,TEXT("the water tank on the old grade"),-1).Contains(TEXT("048 degrees"))&&!CardLine(B,TEXT("x"),-1).Contains(TEXT("night watch"));
  bClean&=All[1].Contains(TEXT("Back by 01:48"))&&All[0].Contains(TEXT("Back by 20:16"))&&All[2].Contains(TEXT("Read the magnetometer there"))&&All[0].Contains(TEXT("Bring in what you find there"));
  static const TCHAR* const Whole[]={TEXT("dale"),TEXT("grey"),TEXT("jeep"),TEXT("ford"),TEXT("colour")};
  static const TCHAR* const Part[]={TEXT("47"),TEXT("alien"),TEXT("ufo"),TEXT("saucer"),TEXT("abduct"),TEXT("silhouette"),TEXT("cable"),TEXT("thermos"),TEXT("the event"),TEXT("8:15"),TEXT("8.15")};
  FString Bad;
  for(const FString& Text:All)
  {
   const FString L=Text.ToLower();
   for(const TCHAR* W:Part)if(L.Contains(W))Bad+=FString(W)+TEXT(" in: ")+Text.Left(60)+TEXT("; ");
   TArray<FString> Words;FString Plain=L;for(TCHAR& Ch:Plain)if(!FChar::IsAlpha(Ch))Ch=TEXT(' ');Plain.ParseIntoArrayWS(Words);
   for(const TCHAR* W:Whole)if(Words.Contains(W))Bad+=FString(W)+TEXT(" in: ")+Text.Left(60)+TEXT("; ");
  }
  // every place the control can point at, by its real title, in every way the case can say it
  int32 Fitting=0;
  for(const FS47Places::FDef& Pl:FS47Places::Defs())if(Fits(Pl.Id))
  {
   ++Fitting;const FString Title=TitleFor(Pl.Id);All.Add(Title);
   for(const FPick& P0:{M,B,H,U,T}){FPick P1=P0;P1.Place=Pl.Id;for(const bool bCtl:{false,true})All.Add(CardLine(P1,Title,23*3600.,bCtl));}
   All.Add(ElsewhereLine(Title));All.Add(ToastText(TEXT("A man calling 1420"),Title).Replace(TEXT("1420"),TEXT("")));All.Add(LogText(TEXT("A caller on 1420"),Title,true).Replace(TEXT("1420"),TEXT("")));
  }
  bClean&=Fitting>=6&&Fits(TEXT("saucer_rock"))==(TitleFor(TEXT("saucer_rock"))!=TEXT("a place out on the land"))&&!TitleFor(TEXT("saucer_rock")).ToLower().Contains(TEXT("saucer"));
  const FString Lint=S47Dossier::LintWords(All);
  Check(bClean&&Bad.IsEmpty()&&Lint.IsEmpty(),TEXT("the case's and Earl's words: plain, the night watch's clock never 08:15, 20:15 or 47, no word the happenings keep out"));
  if(!Bad.IsEmpty()||!Lint.IsEmpty())Lines.Add(TEXT("FAIL point out: ")+(Bad+Lint).Left(400));
 }
 {
  // Earl's on-air words are a recording he has: exactly the Night Line's rx_sheriff (NL_rx_sheriff); only 1420's statements count
  FS47NightLineIn In;In.Night=5;In.Seed=1986;In.SheriffTrust=2;
  bool bSame=false;
  for(const TSharedPtr<FS47RadioSeg>& Seg:S47NightLine::Hour(In,22))if(Seg)for(const FS47RadioLine& L:Seg->Lines)bSame|=L.Who==TEXT("host")&&L.At(22*3600.)==OnAirText();
  Check(bSame,TEXT("Earl's confirmation is word for word the Night Line's recorded rx_sheriff, said by the host: no new voiced line"));
  // waiting and said confirmations survive a Continue; each statement once; an older save has none
  FS47RadioTips Tips(nullptr);Tips.Begin(S47J::Read(TEXT("{\"confirm\":[{\"id\":\"am07\",\"at\":72000}],\"confirmed\":1}")));
  bool bKept=Tips.ConfirmWaiting().Num()==1&&Tips.ConfirmWaiting()[0].Id==TEXT("am07")&&Tips.ConfirmWaiting()[0].At==72000.&&Tips.Confirmed()==1;
  bKept&=!On()||(!Tips.Confirm(TEXT("am07"))&&Tips.Confirm(TEXT("back-mine3"))&&Tips.ConfirmWaiting().Num()==2);
  FS47RadioTips Again(nullptr);Again.Begin(S47J::Read(S47J::Write(Tips.Save())));
  bKept&=S47J::Write(Again.Save())==S47J::Write(Tips.Save())&&Again.Confirmed()==1;
  FS47RadioTips Old(nullptr);Old.Begin(nullptr);bKept&=Old.ConfirmWaiting().IsEmpty()&&Old.Confirmed()==0&&Old.Save()->Values.Num()==0;
  Check(bKept,TEXT("confirmations waiting for Earl and those he said survive a Continue, each statement once; an older save has none"));
  // the queue: two waiting, taken in order and copied out (nothing refers into the queue); the note only after an hour with no turn
  {
   using FC=FS47RadioTips::FConfirm;TArray<FC> Q;FC A;A.Id=TEXT("am07");A.At=72000;FC B2;B2.Id=TEXT("back-mine3");B2.At=73000;Q.Add(A);Q.Add(B2);
   FString Id;bool bPop=!FS47RadioTips::PopConfirm(Q,72000+1800,FS47RadioTips::NoteAfter,Id)&&Q.Num()==2;
   bPop&=FS47RadioTips::PopConfirm(Q,72000+3600,FS47RadioTips::NoteAfter,Id)&&Id==TEXT("am07")&&Q.Num()==1&&Q[0].Id==TEXT("back-mine3");
   bPop&=!FS47RadioTips::PopConfirm(Q,72000+3600,FS47RadioTips::NoteAfter,Id)&&FS47RadioTips::PopConfirm(Q,TNumericLimits<double>::Max(),0.,Id)&&Id==TEXT("back-mine3")&&Q.IsEmpty();
   bPop&=!FS47RadioTips::PopConfirm(Q,TNumericLimits<double>::Max(),0.,Id);
   Check(bPop,TEXT("two confirmations are said in order, each taken off the queue whole; Earl's note waits an hour for his turn"));
  }
  Check(OnAir(TEXT("A caller on 1420"))&&OnAir(TEXT("A woman calling 1420"))&&!OnAir(TEXT("A driver on the CB"))&&!OnAir(FString()),TEXT("only what was said on 1420 is confirmed on 1420"));
 }
 return OK;
}
