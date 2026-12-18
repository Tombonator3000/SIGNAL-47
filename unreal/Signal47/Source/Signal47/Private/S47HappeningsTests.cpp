#include "S47HappeningsInternal.h"

bool FS47Happenings::UneaseRulesSelfTest(TArray<FString>& Lines)
{
 bool OK=true;
 const auto Check=[&](bool B,const TCHAR* What){OK&=B;Lines.Add(FString::Printf(TEXT("%s happenings unease: %s"),B?TEXT("PASS"):TEXT("FAIL"),What));};
 bool bCap=true;
 for(int32 Night=1;Night<=31;++Night)for(const float Many:{0.f,.5f,.8f,1.f})
 {
  const int32 W=UneaseWantFor(Night,Many,false),C=UneaseWantFor(Night,Many,true);
  // WEEK-CURVE-20261122 (s47.loop.WeekCurve): two a night in the first week, a calm night's one (S47WeekCurve's own test has the ladder)
  bCap&=W>=1&&W<=UneaseMost&&C>=1&&C<=UneaseMostCalm&&C<=W&&(S47WeekCurve::On()?(Night>=8||(W==2&&C==1)):(Night>=8||W==1));
 }
 Check(bCap&&UneaseWantFor(25,1.f,false)==3&&UneaseWantFor(25,1.f,true)==2&&UneaseWantFor(9,0.f,false)==2,S47WeekCurve::On()?TEXT("URO.md with the week curve: two a night in the first week (a calm night one), never more than three, two on a calm night later")
  :TEXT("URO.md: one a night in the first week, never more than three (it was four in the fourth week), two on a calm night"));
 const double Clock=5*86400.+23*3600.;
 FString Why;
 Check(UneaseMayCome(6,0,false,0,-1e9,Clock)&&UneaseMayCome(6,2,false,4,-1e9,Clock)&&!UneaseMayCome(6,3,false,0,-1e9,Clock,&Why)&&!Why.IsEmpty()&&!UneaseMayCome(6,2,true,0,-1e9,Clock),
  TEXT("the night's cap holds for the night's own, the reserve and the floor alike, and is lower on a calm night"));
 Check(!UneaseMayCome(6,0,false,5,-1e9,Clock)&&UneaseMayCome(6,0,false,6,-1e9,Clock)&&UneaseMayCome(1,0,false,0,-1e9,Clock),
  TEXT("never the same piece two nights running (within a night, never two alike as before)"));
 Check(!UneaseMayCome(6,1,false,0,Clock-20*60.,Clock)&&UneaseMayCome(6,1,false,0,Clock-UneaseGapS,Clock)&&!UneaseMayCome(6,1,false,0,Clock-UneaseGapS+1,Clock),
  TEXT("two pieces of unease are never within three quarters of an hour of each other"));
 {
  FS47Happenings A(nullptr);A.Begin(nullptr);A.UneaseClock=Clock;
  FS47Happenings B(nullptr);B.Begin(S47J::Read(S47J::Write(A.Save())));
  FS47Happenings C(nullptr);C.Begin(nullptr);FS47Happenings D(nullptr);D.Begin(S47J::Read(S47J::Write(C.Save())));
  Check(FMath::IsNearlyEqual(B.UneaseClock,Clock)&&D.UneaseClock<0&&!C.Save()->HasField(TEXT("uneaseClock")),TEXT("the last piece's clock survives a Continue; an older save has none and writes none"));
 }
 // UNEASE-WARN-20261117: the forewarnings.
 {
  TMap<FString,double> P;P.Add(TEXT("figure_near"),26.5);P.Add(TEXT("landing"),24.2);P.Add(TEXT("eyes_window"),27.);P.Add(TEXT("car_dies"),23.);
  const TMap<FString,int32> NoFrom;const TSet<FString> NoDone;const TMap<int32,int32> NoLast;const TArray<FString> NoOnce;const TArray<int32> NoTonight;
  bool bSame=true,bFirst=true,bLead=true,bKnown=true,bFrom=true,bToday=true;int32 Some=0,Tries=0;int32 Week1=0,Week1Tries=0;
  TMap<FString,int32> Later;Later.Add(TEXT("figure_near"),99);Later.Add(TEXT("landing"),99);Later.Add(TEXT("eyes_window"),99);
  TSet<FString> Came;Came.Add(TEXT("figure_near"));Came.Add(TEXT("landing"));Came.Add(TEXT("eyes_window"));
  for(int32 Sd=1;Sd<=60;++Sd)for(int32 Night=1;Night<=31;++Night)
  {
   const FUneaseWarn W=DrawUneaseWarn(Sd,Night,P,NoFrom,NoDone,NoLast,NoOnce,NoTonight),W2=DrawUneaseWarn(Sd,Night,P,NoFrom,NoDone,NoLast,NoOnce,NoTonight);
   bSame&=W.Event==W2.Event&&W.At==W2.At&&W.Pieces==W2.Pieces;
   if(Night==1)bFirst&=!W.IsSet();
   if(Night>=8){++Tries;Some+=W.IsSet()?1:0;}
   else if(Night>=2){++Week1Tries;Week1+=W.IsSet()?1:0;}
   if(W.IsSet())
   {
    const double Ahead=(W.EventAt-W.At)*60.;
    bLead&=Ahead>=UneaseWarnLeadMin-1e-6&&Ahead<=UneaseWarnLeadMax+1e-6&&P.Contains(W.Event)&&FMath::IsNearlyEqual(P[W.Event],W.EventAt);
    for(const int32 I:W.Pieces)bKnown&=UneaseWarnRow(W.Event).Contains(I)&&FloorUneaseFits(I);
   }
   bFrom&=!DrawUneaseWarn(Sd,Night,P,Later,NoDone,NoLast,NoOnce,NoTonight).IsSet();
   bToday&=!DrawUneaseWarn(Sd,Night,P,NoFrom,Came,NoLast,NoOnce,NoTonight).IsSet();
  }
  Check(bSame&&bFirst&&Week1>Week1Tries/10&&Week1<Week1Tries*7/20,*FString::Printf(TEXT("a forewarning is the seed's alone, never on the first night, and rarer in the first week (%d of %d nights 2 to 7)"),Week1,Week1Tries));
  Check(bLead&&bKnown&&Some>Tries/5&&Some<Tries*3/5,*FString::Printf(TEXT("a forewarning comes 10 to 25 minutes ahead of a drawn event, with a piece of its row, now and then (%d of %d nights from the second week)"),Some,Tries));
  Check(bFrom&&bToday,TEXT("never a forewarning of what cannot come tonight (its from_day later, or come already today)"));
  // Its pieces each fit the event's own places (one at least can be had where the event can), and none is the strong once-a-game two.
  bool bFits=true;
  for(const S47Hap::FUneaseWarnRow& R:S47Hap::UneaseWarnRows)
  {
   uint32 Any=0;const TArray<int32> Row=UneaseWarnRow(R.Event);
   for(const int32 I:Row){Any|=FloorUneaseWhere(I);bFits&=I!=2&&I!=19&&FloorUneaseFits(I);}
   bFits&=!Row.IsEmpty()&&(Any&NeedMask(R.Event))!=0;
  }
  Check(bFits,TEXT("each forewarning's row has unease that can be had where its event comes, never your name or the note"));
  // The budget: one of the night's own, never past the cap or tonight's want, and the gap between two holds for it too.
  bool bCapW=true;
  for(int32 Night=2;Night<=31;++Night)for(const bool bCalm:{false,true})for(int32 Want=1;Want<=UneaseMost;++Want)for(int32 Done=0;Done<=UneaseMost;++Done)
   if(UneaseWarnRoom(Night,Want,Done,bCalm,0,-1e9,Clock))bCapW&=Done+1<=Want&&Done+1<=(bCalm?UneaseMostCalm:UneaseMost);
  Check(bCapW&&!UneaseWarnRoom(9,2,1,false,0,Clock-20*60.,Clock)&&UneaseWarnRoom(9,2,1,false,0,Clock-UneaseGapS,Clock)&&!UneaseWarnRoom(9,1,1,false,0,-1e9,Clock),
   TEXT("a forewarning is one of the night's unease: never past tonight's want or the cap, and never within the gap"));
  // A piece last night, or tonight already, is not its: with both of a row's spent the event is not forewarned.
  TMap<FString,double> One;One.Add(TEXT("figure_near"),26.5);
  bool bSpent=true;
  for(int32 Sd=1;Sd<=60;++Sd)for(int32 Night=8;Night<=20;++Night)
  {
   TMap<int32,int32> Ln;Ln.Add(4,Night-1);
   const FUneaseWarn W=DrawUneaseWarn(Sd,Night,One,NoFrom,NoDone,Ln,NoOnce,{3});
   bSpent&=!W.IsSet();
   const FUneaseWarn W1=DrawUneaseWarn(Sd,Night,One,NoFrom,NoDone,Ln,NoOnce,NoTonight);
   bSpent&=!W1.IsSet()||W1.Pieces==TArray<int32>({3});
  }
  Check(bSpent,TEXT("a forewarning never uses last night's piece or one come tonight"));
  // The hold and its release (UneaseWarnStep): event at 26.5, forewarning from 26.2.
  using ES=EUneaseWarnStep;
  const auto St=[](double H,bool bIn=true,bool bCame=false,bool bSpent=false,double Gap=0){return UneaseWarnStep(true,H,26.2,bIn,26.5,bCame,bSpent,Gap>0?Gap:H);};
  Check(St(25.)==ES::None&&St(25.5)==ES::Wait&&St(26.1)==ES::Wait&&St(26.25)==ES::Try&&St(26.5-UneaseWarnCloseH)==ES::LetGo&&UneaseWarnStep(false,26.25,26.2,true,26.5,false,false,26.25)==ES::None,
   TEXT("a forewarning holds the night's unease only in the three quarters of an hour before it, and is tried from its hour to five minutes before what it warns of"));
  Check(St(26.25,false)==ES::LetGo&&St(25.6,true,true)==ES::LetGo&&St(25.6,true,false,true)==ES::LetGo&&St(25.6,true,false,false,26.45)==ES::LetGo&&St(25.6,true,false,false,26.3)==ES::Wait,
   TEXT("the hold is let go at once when what it warns of has left the plan or come, tonight's unease is spent, or the last piece's gap outlasts its window"));
  Check(UneaseWarnHeld(ES::Wait)&&UneaseWarnHeld(ES::Try)&&!UneaseWarnHeld(ES::None)&&!UneaseWarnHeld(ES::LetGo),
   TEXT("while a forewarning holds, the night's own unease does not come"));
  Check(!FloorUneaseHeld(true,true,false)&&FloorUneaseHeld(true,true,true)&&FloorUneaseHeld(true,false,false)&&!FloorUneaseHeld(false,true,true),
   TEXT("the floor always wins: open on an unnoticed night its unease is never held for a forewarning"));
  {
   TMap<FString,double> Late;Late.Add(TEXT("figure_near"),FloorUntil-.2);Late.Add(TEXT("landing"),29.7);
   bool bLate=true;
   for(int32 Sd=1;Sd<=60;++Sd)for(int32 Night=2;Night<=31;++Night)bLate&=!DrawUneaseWarn(Sd,Night,Late,NoFrom,NoDone,NoLast,NoOnce,NoTonight).IsSet();
   Check(bLate,TEXT("never a forewarning of an event later than a quarter of an hour before the floor closes"));
  }
  {
   FS47Happenings A(nullptr);A.Begin(nullptr);A.UneaseWarnedNight=9;
   FS47Happenings B(nullptr);B.Begin(S47J::Read(S47J::Write(A.Save())));
   FS47Happenings C(nullptr);C.Begin(nullptr);
   Check(B.UneaseWarnedNight==9&&C.UneaseWarnedNight==0&&!C.Save()->HasField(TEXT("uneaseWarned"))&&!C.UneaseWarn.IsSet(),TEXT("a forewarning that came tonight survives a Continue and is not drawn again"));
  }
 }
 return OK;
}
// ---------------------------------------------------------------- self-test
// M1-FLOOR-20261112: the night's floor by itself (FloorOpen, FloorOrder, the rhythm's Loosens), a night walked minute by minute.
bool FS47Happenings::FloorSelfTest(TArray<FString>& Lines)
{
 bool OK=true;
 const auto Check=[&](bool B,const TCHAR* Why){OK&=B;Lines.Add(FString::Printf(TEXT("%s happenings floor: %s"),B?TEXT("PASS"):TEXT("FAIL"),Why));};
 const uint32 SaroIn=S47Hap::NeedIndoors|S47Hap::NeedSaro,InTruck=S47Hap::NeedDrive,OnFoot=S47Hap::NeedFoot,InTown=S47Hap::NeedFoot|S47Hap::NeedTown;
 const auto FitsHere=[](const FString& Id,uint32 Where){for(const S47HapFloor::FFit& Fit:S47HapFloor::Fits)if(Id==Fit.Id&&(Where&Fit.Where)==Fit.Where)return true;return false;};
 Check(!FloorOpen(25.99,5,false,0,false)&&FloorOpen(26.,5,false,0,false)&&FloorOpen(29.4,5,false,0,false)&&!FloorOpen(29.5,5,false,0,false),TEXT("it opens at 02:00 on the night's clock (M1-FLOOR-20261113: was 03:00) and closes at half past five"));
 Check(!FloorOpen(27.5,5,true,0,false)&&!FloorOpen(27.5,5,false,5,false)&&FloorOpen(27.5,5,false,4,false)&&!FloorOpen(27.5,5,false,0,true)&&FloorOpen(27.5,1,false,0,false)==S47WeekCurve::On()&&FloorWakeRule(true,false,false,1,0,false,false,0.,false)<0,
  TEXT("not on a night with something noticed, not twice in a night, not on an authored night (Story, the big night), nor the first unless the week curve is on (WEEK-CURVE-20261122), and the first night's wakes nobody"));
 Check(FloorFrom>=S47NightTiers::FullHour(2)&&FloorFrom>=S47NightTiers::FullHour(S47NightTiers::LateFromNight),TEXT("it never opens before the night's full tier, in any week"));
 // Where the player is decides what it offers; nothing in it is a danger, a scare at the window or in the beam, humour or the crossing.
 {
  bool bClean=true,bHeardFirst=true,bSmall=true;
  for(const uint32 Sit:{SaroIn,InTruck,OnFoot,InTown,S47Hap::NeedFoot|S47Hap::NeedSaro,S47Hap::NeedFoot|S47Hap::NeedMotel})for(const bool bCalm:{false,true})for(int32 Night=2;Night<=9;++Night)
  {
   bool bSeenYet=false;
   for(const FString& Id:FloorOrder(Sit,bCalm,47,Night))
   {
    bClean&=!IsDanger(Id)&&FitsHere(Id,Sit)&&Id!=TEXT("eyes_window")&&Id!=TEXT("beam_figure")&&Id!=TEXT("humor")&&Id!=TEXT("road_glimpse")&&Id!=TEXT("landing");
    if(!FloorHeard(Id))bSeenYet=true;else bHeardFirst&=!bSeenYet;
    if(bCalm)bSmall&=(NeedMask(Id)&S47Hap::NeedSmall)!=0;
   }
  }
  Check(bClean,TEXT("what the floor offers fits where the player is, and is never a danger, a scare, humour or something far off"));
  Check(bHeardFirst,TEXT("what is heard or felt at the player as it starts comes before what must be seen"));
  Check(bSmall,TEXT("on a calm night only the small ones"));
  const TArray<FString> Saro=FloorOrder(SaroIn,false,47,5),Cab=FloorOrder(InTruck,false,47,5),Out=FloorOrder(OnFoot,false,47,5),Town=FloorOrder(InTown,false,47,5);
  Check(Saro.Contains(TEXT("array_burst"))&&!Saro.Contains(TEXT("car_dies"))&&Cab.Contains(TEXT("car_dies"))&&Cab.Contains(TEXT("cb_stranded"))&&!Cab.Contains(TEXT("array_burst"))
   &&Out.Contains(TEXT("animals_flee"))&&Out.Contains(TEXT("dogs_hush"))&&!Out.Contains(TEXT("cb_stranded"))&&Town.Contains(TEXT("town_blackout"))&&Town.Contains(TEXT("phone_empty")),
   TEXT("indoors at SARO the array, in the truck its electrics and the CB, on foot the animals, in Caliche its lamps and the phone"));
  Check(FloorOrder(SaroIn,true,47,5).IsEmpty()&&FloorUneaseFits(1)&&FloorUneaseFits(9)&&!FloorUneaseFits(2)&&!FloorUneaseFits(19)&&!FloorUneaseFits(11)&&!FloorUneaseFits(12)&&!FloorUneaseFits(14),
   TEXT("a calm night indoors at SARO falls to a piece of unease at the player (knocks, the hum), never your name, the note, or one that waits for a moment"));
 }
 // A night walked minute by minute from seven to six: nothing noticed by two gets exactly one offer, at two, that fits the place;
 // something noticed at 01:10 gets none.
 {
  int32 Nights=0,Once=0,Never=0;bool bFits=true;
  const uint32 Places[]={SaroIn,InTruck,OnFoot,InTown};
  for(const int32 Seed:{1,47,123456})for(int32 Night=2;Night<=30;++Night)
  {
   const uint32 Sit=Places[(Seed+Night)%4];
   const bool bCalm=FS47NightRhythm::Quiet(Seed,Night);
   int32 Offers=0,Done=0,Later=0,LaterDone=0;double First=-1;
   for(int32 Minute=19*60;Minute<30*60;++Minute)
   {
    const double Hr=Minute/60.;
    if(FloorOpen(Hr,Night,false,Done,false))
    {
     ++Offers;Done=Night;if(First<0)First=Hr;
     const TArray<FString> Order=FloorOrder(Sit,bCalm,Seed,Night);
     // The first of tonight's order where it is (the world's own refusals aside), or a piece of unease.
     bFits&=Order.IsEmpty()||FitsHere(Order[0],Sit);
    }
    if(FloorOpen(Hr,Night,Minute>=25*60+10,LaterDone,false)){++Later;LaterDone=Night;}
   }
   ++Nights;
   Once+=Offers==1&&FMath::IsNearlyEqual(First,FloorFrom)?1:0;
   Never+=Later==0?1:0;
  }
  Check(Once==Nights&&bFits,TEXT("a night with nothing noticed by 02:00 gets exactly one floor offer, at 02:00, that fits where the player is"));
  Check(Never==Nights,TEXT("a night with something noticed (01:10) gets no floor offer"));
 }
 // What the rhythm gives way on, and what it never does.
 Check(FS47Rhythm::Loosens(TEXT("cooldown"))&&FS47Rhythm::Loosens(TEXT("budget"))&&FS47Rhythm::Loosens(TEXT("not_drawn_tonight"))
  &&!FS47Rhythm::Loosens(TEXT("tier"))&&!FS47Rhythm::Loosens(TEXT("outside_hours"))&&!FS47Rhythm::Loosens(TEXT("rest"))&&!FS47Rhythm::Loosens(TEXT("spacing"))
  &&!FS47Rhythm::Loosens(TEXT("slot_taken:peek"))&&!FS47Rhythm::Loosens(TEXT("danger_night"))&&!FS47Rhythm::Loosens(TEXT("not_here"))&&!FS47Rhythm::Loosens(TEXT("tutorial")),
  TEXT("the rhythm loosens only its cooldowns, budgets and draws: never the tier, the hours, the rest, the spacing or what holds the ground"));
 // M1-FLOOR-20261113 (the third natural tour of 13 November: nights 4, 7, 10 and 15 with nothing noticed). Wherever the player is,
 // on every night of the month from the second, something the floor has that is heard or felt at the player as it starts may come
 // there from two to four, by its own hours, tier and first day as the embedded rules have them, asked loosened as the floor asks
 // them. A calm night keeps to the small ones and the unease, and has its own there too; only a parked cab with the radio off has
 // nothing small to hear (the song on the radio wants it on), and waits for the player to drive, step out or turn it on.
 {
  FS47Rhythm Rules47(nullptr);Rules47.UseEmbedded();
  const auto MayAt=[&Rules47](const TCHAR* Id,int32 Night,double NightHr)
  {
   FS47RhythmNow Asked;Asked.Day=Night;Asked.Clock=(Night-1)*86400.+NightHr*3600.;
   return Rules47.May(FName(Id),Asked,nullptr,true).bMay;
  };
  struct FFloorPlace{const TCHAR* Name;uint32 Sit;bool bSpeed,bRadio;};
  const FFloorPlace FloorPlaces[]={{TEXT("indoors at SARO"),SaroIn,false,false},{TEXT("parked in the truck"),InTruck,false,false},{TEXT("driving"),InTruck,true,false},
   {TEXT("on foot in the field"),OnFoot,false,false},{TEXT("on foot in SARO's yard"),S47Hap::NeedFoot|S47Hap::NeedSaro,false,false},{TEXT("on foot in Caliche"),InTown,false,false},
   {TEXT("indoors at the motel"),S47Hap::NeedIndoors|S47Hap::NeedMotel,false,false},{TEXT("parked, the radio on"),InTruck,false,true}};
  // The first of what may come there at that hour, heard as it starts: the floor's events (car_dies only at speed), then its unease
  // (the radio's song only with the radio on).
  const auto HeardHere=[&](const FFloorPlace& Pl,bool bCalm,int32 Night,double NightHr)->FString
  {
   for(const FString& Id:FloorOrder(Pl.Sit,bCalm,47,Night))
   {
    if(!FloorHeard(Id)||(Id==TEXT("car_dies")&&!Pl.bSpeed))continue;
    if(MayAt(*Id,Night,NightHr))return Id;
   }
   for(int32 I=0;I<UneaseCount();++I)
   {
    const uint32 Need=FloorUneaseWhere(I);
    if(Need==0||(Pl.Sit&Need)!=Need||(I==6&&!Pl.bRadio))continue;
    if(MayAt(TEXT("unease"),Night,NightHr))return FString::Printf(TEXT("unease %d"),I+1);
   }
   return FString();
  };
  for(const bool bCalm:{false,true})for(const FFloorPlace& Pl:FloorPlaces)
  {
   const bool bGap=bCalm&&Pl.Sit==InTruck&&!Pl.bSpeed&&!Pl.bRadio;
   FString Missing;
   for(int32 Night=2;Night<=30&&Missing.IsEmpty();++Night)
   {
    for(const double NightHr:{FloorFrom,26.75,27.5,27.95})
    {
     if(HeardHere(Pl,bCalm,Night,NightHr).IsEmpty())
     {
      Missing=FString::Printf(TEXT("night %d %02d:%02d"),Night,int32(NightHr)-24,int32(FMath::Fmod(NightHr,1.)*60.+.5));
      break;
     }
    }
   }
   if(bGap)
   {
    Check(!Missing.IsEmpty(),TEXT("a calm night parked in the cab with the radio off has nothing small to hear: the floor waits for the player (known, said here)"));
   }
   else
   {
    const FString Line=FString::Printf(TEXT("%s night, %s: something heard at the player fits every night from the second, from 02:00 to 04:00%s"),bCalm?TEXT("a calm"):TEXT("an ordinary"),Pl.Name,Missing.IsEmpty()?TEXT(""):*(TEXT(" (none at ")+Missing+TEXT(")")));
    Check(Missing.IsEmpty(),*Line);
   }
  }
  // The week's gate (M7): what is held to a later week is not what it falls to before that day.
  Check(!MayAt(TEXT("town_blackout"),10,27.)&&MayAt(TEXT("town_blackout"),18,27.)&&!MayAt(TEXT("missing_person"),3,27.)&&MayAt(TEXT("missing_person"),4,27.)&&MayAt(TEXT("cb_stranded"),2,27.95)&&!MayAt(TEXT("cb_stranded"),2,28.),
   TEXT("asked as the floor asks: Caliche's blackout from day 18, the missing man from day 4, the stranded driver until 04:00"));
  // The tiers hold the floor too: a glimpse not before midnight, and nothing the floor offers is a full meeting or a danger.
  bool bTiers=true;
  for(const S47HapFloor::FFit& Fit:S47HapFloor::Fits)
  {
   if(const FS47RhythmEvent* E=Rules47.Data().Find(FName(Fit.Id)))bTiers&=E->Tier!=ES47Allowed::Full&&E->Level!=ES47RhythmLevel::Danger;
  }
  Check(bTiers&&!MayAt(TEXT("horizon_figure"),5,23.5)&&MayAt(TEXT("horizon_figure"),5,26.),TEXT("the floor offers hints and glimpses only, each in its own tier (the figure on the rise not before midnight)"));
 }
 // FLOOR-DANGER-20261117 (Tom, 17 Nov: the reserve may be calm, unsettling or dangerous; week 1 stays without danger). The week's
 // danger from the embedded file decides, once a night by the seed, whether the floor asks a danger first; each is still asked by
 // its own first day (TryEvent), and refused, the night falls to the calm order as before.
 {
  FS47Rhythm RulesD(nullptr);RulesD.UseEmbedded();
  const FS47RhythmData& DD=RulesD.Data();
  const auto FirstGoes=[&DD](const TArray<FString>& Order,int32 Day,const TArray<FString>& Refused)->FString
  {
   // As StepFloor walks it: the dangers ahead, then the rest; the first day held as TryEvent holds it, the world's refusals given.
   for(const FString& Id:Order)
   {
    if(Refused.Contains(Id))continue;
    if(const FS47RhythmEvent* Ev=DD.Find(FName(*Id)))if(Day<Ev->FromDay)continue;
    return Id;
   }
   return FString();
  };
  bool bWeekOne=true,bNeverDanger=true;
  for(int32 Day=1;Day<=4;++Day)bWeekOne&=DD.Week(Day).Danger<=0.f;
  for(const int32 Seed:{1,47,123456})for(int32 Night=2;Night<=30;++Night)
  {
   const float Wd=DD.Week(Night).Danger;
   const bool bLean=FloorLeansDanger(Wd,false,Seed,Night);
   if(Wd<=0.f)
   {
    bNeverDanger&=!bLean;
    for(const uint32 Sit:{SaroIn,InTruck,OnFoot,InTown})for(const FString& Id:FloorOrder(Sit,false,Seed,Night,bLean,true))bNeverDanger&=!IsDanger(Id);
   }
   bNeverDanger&=!FloorLeansDanger(Wd,true,Seed,Night)&&!FloorLeansDanger(0.f,false,Seed,Night);
  }
  Check(bWeekOne&&bNeverDanger,TEXT("a day with the week's danger at 0 (days 1-4), or a calm night, never has a danger from the floor"));
  // A spread of rolls at danger .5: about half the nights lean, not all and not none.
  int32 Half=0;for(int32 Night=1;Night<=400;++Night)Half+=FloorLeansDanger(.5f,false,47,Night)?1:0;
  Check(Half>120&&Half<280,*FString::Printf(TEXT("at danger 0.5 about half the nights lean dangerous (%d of 400)"),Half));
  // Driving, from day 3, a night that leans dangerous: the light over the cab comes first (the woman by the road waits for day 12,
  // the voice for a wrong answer on the CB); on foot the figure, from day 10.
  bool bCab=true,bFoot=true,bAhead=true,bFall=true;
  for(const int32 Seed:{1,47,123456})for(int32 Day=3;Day<=30;++Day)
  {
   const TArray<FString> Cab=FloorOrder(InTruck,false,Seed,Day,true,false);
   bCab&=FirstGoes(Cab,Day,{})==TEXT("car_light")||(Day>=12&&FirstGoes(Cab,Day,{})==TEXT("hitchhiker"));
   bCab&=!Cab.Contains(TEXT("cb_echo"))&&FloorOrder(InTruck,false,Seed,Day,true,true).Contains(TEXT("cb_echo"))&&!Cab.Contains(TEXT("figure_near"));
   const TArray<FString> Out=FloorOrder(OnFoot,false,Seed,Day,true,true);
   bFoot&=Day>=10?FirstGoes(Out,Day,{})==TEXT("figure_near"):!IsDanger(FirstGoes(Out,Day,{}));
   bFoot&=!Out.Contains(TEXT("car_light"))&&!Out.Contains(TEXT("hitchhiker"))&&!Out.Contains(TEXT("cb_echo"));
   // The dangers stand ahead of everything else, and are dropped on a calm night.
   for(const uint32 Sit:{InTruck,OnFoot,InTown,SaroIn})
   {
    const TArray<FString> Lean=FloorOrder(Sit,false,Seed,Day,true,true),Plain=FloorOrder(Sit,false,Seed,Day);
    int32 K=0;while(K<Lean.Num()&&IsDanger(Lean[K]))++K;
    bool bRestPlain=Lean.Num()-K==Plain.Num();
    for(int32 J=0;bRestPlain&&J<Plain.Num();++J)bRestPlain&=Lean[K+J]==Plain[J];
    bAhead&=bRestPlain&&FloorOrder(Sit,true,Seed,Day,true,true)==FloorOrder(Sit,true,Seed,Day);
    // Every danger refused (the rhythm, no highway, today already): the first to go is the calm order's own.
    TArray<FString> AllDanger;for(const FString& Id:Lean)if(IsDanger(Id))AllDanger.Add(Id);
    bFall&=FirstGoes(Lean,Day,AllDanger)==FirstGoes(Plain,Day,{});
   }
  }
  Check(bCab,TEXT("driving from day 3 on a night that leans dangerous, the floor starts with the light over the cab (the woman from day 12; the CB's voice only when armed)"));
  Check(bFoot,TEXT("on foot the figure on the open ground comes first from day 10, and nothing of the truck's"));
  Check(bAhead,TEXT("the dangers stand ahead of the calm order, which is otherwise unchanged; a calm night has none"));
  Check(bFall,TEXT("a danger refused falls back to the calm order: the same first event as a night that does not lean"));
  Check(FCString::Strcmp(FloorKind(TEXT("car_light")),TEXT("dangerous"))==0&&FCString::Strcmp(FloorKind(TEXT("dogs_hush")),TEXT("calm"))==0&&FloorHeard(TEXT("car_light"))&&!FloorHeard(TEXT("figure_near")),
   TEXT("the floor's log names the kind: dangerous or calm (unease: unsettling)"));
 }
 // FLOOR-SLEEP-20261117: a sleep over a night with nothing noticed is broken for the floor at 02:00 and up to twenty minutes; what
 // FloorWakeRule asks is FloorOpen at the floor's first hour (noticed, the first night, authored, already had: no wake).
 {
  const double Mid=5*86400.,Hr=3600.;
  bool bAtTwo=true,bInside=true;
  for(const int32 Seed:{1,47,123456})for(int32 Night=2;Night<=30;++Night)
  {
   const double MidN=Night*86400.;
   const double At=FloorWakeAt(MidN-2*Hr,MidN+8*Hr,MidN,Night,true,Seed);
   bAtTwo&=At>=MidN+2*Hr&&At<=MidN+2*Hr+20*60;
   const double Late=FloorWakeAt(MidN+3*Hr,MidN+8*Hr,MidN,Night,true,Seed);
   bInside&=Late>=MidN+3*Hr+600&&Late<=MidN+3*Hr+1800;
  }
  Check(bAtTwo,TEXT("asleep before two with nothing noticed: woken between 02:00 and 02:20 for the floor"));
  Check(bInside,TEXT("asleep inside the floor's hours with nothing noticed: woken ten to thirty minutes later"));
  Check(FloorWakeAt(Mid-2*Hr,Mid+8*Hr,Mid,5,false,47)<0&&FloorWakeAt(Mid-2*Hr,Mid+8*Hr,Mid,1,true,47)<0&&FloorWakeAt(Mid+5.6*Hr,Mid+8*Hr,Mid,5,true,47)<0
   &&FloorWakeAt(Mid-2*Hr,Mid+1.5*Hr,Mid,5,true,47)<0&&FloorWakeAt(Mid+5.1*Hr,Mid+8*Hr,Mid,5,true,47)<0,
   TEXT("no wake for it when the floor does not want one, on the first night, asleep after half past five, up before two, or too late to offer"));
  // FLOOR-SLEEP-20261117 (review): what the sleep asks, by itself (FloorWakeRule, which FloorWakeFrom feeds from the game).
  const auto Rule=[](bool bLive,bool bTut,bool bNoticed,int32 Night,int32 Done,bool bOwns,bool bLiveBig,double BigH){return FloorWakeRule(bLive,bTut,bNoticed,Night,Done,bOwns,bLiveBig,BigH,false);};
  Check(Rule(true,false,false,5,0,false,false,0.)==FloorFrom&&Rule(true,false,false,5,4,false,false,0.)==FloorFrom
   &&Rule(false,false,false,5,0,false,false,0.)<0&&Rule(true,true,false,5,0,false,false,0.)<0
   &&Rule(true,false,true,5,0,false,false,0.)<0&&Rule(true,false,false,1,0,false,false,0.)<0&&Rule(true,false,false,5,5,false,false,0.)<0,
   TEXT("what the sleep asks (FloorWakeRule): the night's rules off, the first shift, something noticed, the first night or a floor already had wakes nobody"));
  // CALM-SLEEP-20261117 (Tom, 17 November: «Rolige netter skal få være i fred»): a calm night wakes nobody for the floor, whatever else
  // holds, on any night and on the big night's own; a night that is not calm as before.
  {
   bool bCalmPeace=true;
   for(int32 Night=2;Night<=30;++Night)bCalmPeace&=FloorWakeRule(true,false,false,Night,0,false,false,0.,true)<0&&FloorWakeRule(true,false,false,Night,0,true,false,26.1,true)<0
    &&FloorWakeRule(true,false,false,Night,0,false,false,0.,false)==FloorFrom;
   Check(bCalmPeace,TEXT("a calm night is left in peace: no sleep broken for its floor (station, cot or motel); other nights woken from 02:00 as before"));
  }
  // FLOOR-BIG-20261117 (review): on the big night's own night, asleep, from its cut as StepFloor has it; never while it is under way.
  Check(FMath::IsNearlyEqual(Rule(true,false,false,2,0,true,false,26.1),27.1)&&FMath::IsNearlyEqual(Rule(true,false,false,3,0,true,false,27.6),28.5)
   &&FMath::IsNearlyEqual(Rule(true,false,false,3,0,true,false,0.),27.5)&&Rule(true,false,false,3,0,true,true,26.1)<0&&Rule(true,false,false,3,0,false,true,26.1)<0
   &&Rule(true,false,true,3,0,true,false,26.1)<0,
   TEXT("the big night's night wakes a sleeper for the floor from an hour past its hour (03:30 unknown, 04:30 at most), never while it is on or once it came"));
  bool bCut=true;
  for(const int32 Seed:{1,47,123456})for(int32 Night=2;Night<=30;++Night)
  {
   const double MidN=Night*86400.;
   const double At=FloorWakeAt(MidN-2*Hr,MidN+8*Hr,MidN,Night,true,Seed,27.1),Last=FloorWakeAt(MidN-2*Hr,MidN+8*Hr,MidN,Night,true,Seed,28.5);
   bCut&=At>=MidN+3.1*Hr-1&&At<=MidN+3.1*Hr+20*60+1&&Last>=MidN+4.5*Hr-1&&Last<=MidN+4.5*Hr+20*60+1&&FloorWakeAt(MidN+5.1*Hr,MidN+8*Hr,MidN,Night,true,Seed,28.5)<0;
   bCut&=FloorWakeAt(MidN-2*Hr,MidN+8*Hr,MidN,Night,true,Seed)==FloorWakeAt(MidN-2*Hr,MidN+8*Hr,MidN,Night,true,Seed,FloorFrom);
  }
  Check(bCut,TEXT("asleep over the big night's night that never came: woken up to twenty minutes after its cut, not past a quarter past five"));
 }
 // FLOOR-DANGER-20261117 (review): StepFloor's own wiring (FloorLeansTonight), read from the embedded rules: days 1-4 never lean,
 // and from day 5 some nights do.
 {
  FS47Rhythm RulesW(nullptr);RulesW.UseEmbedded();
  bool bEarlyNone=true,bLaterSome=false,bSame=true;
  for(const int32 Seed:{1,47,123456})for(int32 Night=1;Night<=30;++Night)
  {
   const bool bLean=FloorLeansTonight(RulesW.Data(),false,Seed,Night);
   if(Night<=4)bEarlyNone&=!bLean;else bLaterSome|=bLean;
   bSame&=bLean==FloorLeansDanger(RulesW.Data().Week(Night).Danger,false,Seed,Night)&&!FloorLeansTonight(RulesW.Data(),true,Seed,Night);
  }
  Check(bEarlyNone&&bLaterSome&&bSame,TEXT("from the embedded rules: no night of days 1-4 leans dangerous, some from day 5 do, a calm night never"));
 }
 // FLOOR-MOTEL-20261117: woken at the motel for the floor, something of the floor's fits there: on foot by the lot (the open door of
 // room 6, steps, the dog cut off, the laugh far out, the birds) or under its roof (the tap, the hum stopping).
 {
  const uint32 MotelOut=S47Hap::NeedMotel|S47Hap::NeedFoot,MotelIn=S47Hap::NeedMotel|S47Hap::NeedIndoors;
  int32 UneaseOut=0,UneaseIn=0;
  for(int32 I=0;I<UneaseCount();++I)
  {
   const uint32 W=FloorUneaseWhere(I);if(!W)continue;
   UneaseOut+=(MotelOut&W)==W?1:0;UneaseIn+=(MotelIn&W)==W?1:0;
  }
  Check(FloorOrder(MotelOut,false,47,20).Contains(TEXT("room6_tv"))&&FloorOrder(MotelIn,false,47,20).Contains(TEXT("room6_tv"))&&UneaseOut>=3&&UneaseIn>=2,
   *FString::Printf(TEXT("at the motel the floor has room 6's door and unease to offer (%d out by the lot, %d under its roof)"),UneaseOut,UneaseIn));
 }
 // FLOOR-BIG-20261117: the big night owns its night for the floor only until an hour past its hour (at most 04:30; 03:30 unknown).
 Check(FloorBigHolds(true,false,26.5,26.1)&&!FloorBigHolds(true,false,27.11,26.1)&&FloorBigHolds(true,false,28.4,27.6)&&!FloorBigHolds(true,false,28.5,27.6)
  &&FloorBigHolds(true,false,27.4,0.)&&!FloorBigHolds(true,false,27.5,0.)&&FloorBigHolds(true,true,29.,26.1)&&!FloorBigHolds(false,false,26.5,26.1)
  &&FloorOpen(28.6,2,false,0,FloorBigHolds(true,false,28.6,27.6))&&!FloorOpen(26.5,2,false,0,FloorBigHolds(true,false,26.5,26.1)),
  TEXT("the big night's night is shut to the floor until it has had its hour; not come by then, the floor may open; under way it holds"));
 // Saved: a Continue after the floor does not offer it again, nor after something was noticed; an older save has neither.
 {
  FS47Happenings A(nullptr);A.Begin(nullptr);A.FloorNight=6;A.NoticedNight=5;
  FS47Happenings B(nullptr);B.Begin(S47J::Read(S47J::Write(A.Save())));
  FS47Happenings C(nullptr);C.Begin(nullptr);FS47Happenings D(nullptr);D.Begin(S47J::Read(S47J::Write(C.Save())));
  Check(B.FloorNight==6&&B.NoticedNight==5&&D.FloorNight==0&&D.NoticedNight==0,TEXT("the floor's night and the last night noticed survive a Continue; an older save has neither"));
 }
 return OK;
}
FString FS47Happenings::BurstFree(const TArray<FString>& Ways,const TArray<FString>& Held)
{
 for(const FString& W:Ways)if(!W.IsEmpty()&&!Held.Contains(W))return W;
 return FString();
}
bool FS47Happenings::SelfTest(TArray<FString>& Lines)
{
 bool OK=true;
 const auto Check=[&](bool B,const FString& Why){OK&=B;Lines.Add(FString::Printf(TEXT("%s happenings: %s"),B?TEXT("PASS"):TEXT("FAIL"),*Why));};
 OK&=FS47GeigerSurvey::SelfTest(Lines); // GEIGER-USE-20261114: the counter as a tool (pure)
 {
  // SUBSTITUTE-20261127 (PLAY-1127-A, Tom's night 2): carcass (too_early_day), dust_devil (outside_hours) and cairn_stones (rest) in the
  // seed's order: the old swap took carcass, which could never start; now the first the rhythm lets start after a moment, or none.
  const TArray<FString> Order={TEXT("carcass"),TEXT("dust_devil"),TEXT("cairn_stones")};
  TMap<FString,FString> Rule={{TEXT("carcass"),TEXT("too_early_day")},{TEXT("dust_devil"),TEXT("outside_hours")},{TEXT("cairn_stones"),TEXT("rest")}};
  const auto Ans=[&Rule](const FString& A){return Rule.FindRef(A);};
  const auto NoSkip=[](const FString&){return false;};
  const FString Pick=PickStandIn(Order,0xFFFFFFFFu,NoSkip,Ans);
  const FString Skipped=PickStandIn(Order,0xFFFFFFFFu,[](const FString& A){return A==TEXT("cairn_stones");},Ans);
  Rule.Add(TEXT("cairn_stones"),TEXT("cooldown"));
  const FString NoneLeft=PickStandIn(Order,0xFFFFFFFFu,NoSkip,Ans);
  Rule.Add(TEXT("dust_devil"),FString());
  const FString Free=PickStandIn(Order,0xFFFFFFFFu,NoSkip,Ans);
  Check(Pick==TEXT("cairn_stones")&&Skipped.IsEmpty()&&NoneLeft.IsEmpty()&&Free==TEXT("dust_devil")&&PickStandIn(Order,0u,NoSkip,Ans).IsEmpty(),
   FString::Printf(TEXT("SUBSTITUTE: a stand-in only the rhythm lets start now or after a moment (%s, %s, %s, %s); none: the draw keeps its place"),*Pick,*Skipped,*NoneLeft,*Free));
 }
 {
  // HORROR-MORE-20261130 (s47.horror.StandInPlace, s47.horror.DrawWindow): in the SARO building's control room the coarse bits let a
  // dish_lights, a figure on the rise and an eyes_window stand in; sitting in the truck parked in SARO's yard they let the eyes, the dogs and the
  // lights in too (NeedSaro) and each Begin refused them there. The dry gate keeps only what its own start allows where the player is.
  FPlaceNow Room;Room.bOutdoors=false;Room.bSaroArea=true;Room.bSaroBuilding=true;Room.bBurstVia=true;
  FPlaceNow Cab;Cab.bDrive=true;Cab.bOutdoors=true;Cab.bSaroArea=true;Cab.bCb=true;Cab.bCall=true;Cab.bCounty=true;
  FPlaceNow Foot;Foot.bOutdoors=true;Foot.bLand=true;
  FPlaceNow Lamp=Foot;Lamp.bLamp=true;
  const bool bRoom=PlaceGate(TEXT("eyes_window"),Room).IsEmpty()&&PlaceGate(TEXT("dish_lights"),Room).IsEmpty()&&PlaceGate(TEXT("array_burst"),Room).IsEmpty()&&PlaceGate(TEXT("horizon_figure"),Room).IsEmpty()
   &&PlaceGate(TEXT("dogs_hush"),Room)==TEXT("not outside")&&PlaceGate(TEXT("car_dies"),Room)==TEXT("not driving")&&PlaceGate(TEXT("beam_figure"),Room).StartsWith(TEXT("not out on foot"));
  const bool bCab=PlaceGate(TEXT("eyes_window"),Cab)==TEXT("not looking out of a SARO window")&&PlaceGate(TEXT("dish_lights"),Cab)==TEXT("not at SARO with a view of the dishes")
   &&PlaceGate(TEXT("car_dies"),Cab)==TEXT("not at speed")&&PlaceGate(TEXT("cb_echo"),Cab).IsEmpty()&&PlaceGate(TEXT("missing_person"),Cab).IsEmpty()&&PlaceGate(TEXT("array_burst"),Cab)==TEXT("not in the SARO building");
  const bool bFoot=PlaceGate(TEXT("beam_figure"),Foot)==TEXT("not out on foot with the flashlight on")&&PlaceGate(TEXT("beam_figure"),Lamp).IsEmpty()&&PlaceGate(TEXT("cattle_ring"),Foot).IsEmpty()
   &&PlaceGate(TEXT("cb_stranded"),Foot).StartsWith(TEXT("nothing to hear it on"))&&PlaceGate(TEXT("house_lit"),Foot).IsEmpty()&&PlaceGate(TEXT("carcass"),Foot).IsEmpty();
  // every gate's words are a place refusal (PlaceRefusal), so the redraw reads them as one
  bool bWords=true;
  for(const TCHAR* Id:{TEXT("car_dies"),TEXT("car_light"),TEXT("cattle_ring"),TEXT("dogs_hush"),TEXT("animals_flee"),TEXT("horizon_figure"),TEXT("eyes_window"),TEXT("dish_lights"),TEXT("array_burst"),TEXT("phone_empty")})
   for(const FPlaceNow* P:{&Room,&Cab,&Foot}){const FString W=PlaceGate(Id,*P);bWords&=W.IsEmpty()||PlaceRefusal(W);}
  // the stand-in is the first that passes both: with the gate as Skip, in the room the dogs and the car go by and the eyes are picked
  const TArray<FString> Order={TEXT("dogs_hush"),TEXT("car_dies"),TEXT("eyes_window")};
  const FString InRoom=PickStandIn(Order,0xFFFFFFFFu,[&Room](const FString& A){return !PlaceGate(A,Room).IsEmpty();},[](const FString&){return FString();});
  Check(bRoom&&bCab&&bFoot&&bWords&&InRoom==TEXT("eyes_window")&&StandInPlace(),
   FString::Printf(TEXT("HORROR-MORE StandInPlace: a stand-in only where its own start would not refuse the place (room: %s); the gate says the Begin's words; switch %d"),*InRoom,StandInPlace()?1:0));
  Check(DrawWindowWith(true)==3.&&DrawWindowWith(false)==1.5&&DrawWindow()==DrawWindowWith(true)
   &&S47Hap::DueAt(22.+2.9,22.,22.+DrawWindowWith(true))&&!S47Hap::DueAt(22.+2.9,22.,22.+DrawWindowWith(false))&&S47Hap::DueAt(29.,27.,27.+DrawWindowWith(true))&&!S47Hap::DueAt(30.,29.,29.+DrawWindowWith(true)),
   TEXT("HORROR-MORE DrawWindow: a draw keeps its window three hours (1 hour and a half with s47.horror.DrawWindow 0), never past the night's end"));
 }
 // PLAYTEST-D74-20261115: the rabbits are three hares on the ground, bounding, and the thought comes after they have gone by.
 {
  const TArray<S47Hap::FPiece> Hare=S47Hap::RabbitParts();
  bool bAbove=true;double Top=0;
  for(const S47Hap::FPiece& Pc:Hare){bAbove&=Pc.At.Y-Pc.Size.Y*.5>=-.01;Top=FMath::Max(Top,Pc.At.Y+Pc.Size.Y*.5);}
  int32 Lands=0;bool bUp=true;
  for(double T=0;T<2.;T+=1./60){Lands+=S47Hap::HareLanded(T,T+1./60,0)?1:0;bUp&=S47Hap::HareHop(T,1)>=0&&S47Hap::HareHop(T,1)<=S47Hap::HareLift+1e-9;}
  const double Closest=(22.-7.*.6)/S47Hap::HareSpeed;
  Check(Hare.Num()==S47Hap::Hares*S47Hap::HarePieces&&bAbove&&Top<.6&&bUp&&Lands>=5&&Lands<=7&&Closest+1.<3.6,
   FString::Printf(TEXT("animals_flee: %d jackrabbits on the ground (top %.2f m), %d landings in 2 s each heard, closest at %.1f s, the thought at 3.6 s"),S47Hap::Hares,Top,Lands,Closest));
 }
 // MISSION-PLACES-20261116 (Tom, d76): the burst and every drawn event keep off the Alderete mission's places while it is open, and off
 // the windmill the rest of the night its second fix came; with nowhere else to point, the burst waits.
 {
  const FS47MissionDef& D=FS47Missions::Def();
  FS47MissionState St;St.Phase=TEXT("barn");
  FS47MissionEvidence Fix;Fix.Id=TEXT("followup");Fix.Kind=TEXT("field");Fix.Night=1;Fix.Clock=19.35*3600;St.Note(Fix);
  const TArray<FString> Held=S47Mission::HeldPlaces(D,St,1);
  const bool bHolds=Held.Contains(TEXT("windmill"))&&Held.Contains(TEXT("farm"))&&Held.Contains(TEXT("barn"))&&Held.Contains(TEXT("oldhouse"));
  Check(bHolds&&BurstFree({TEXT("windmill")},Held).IsEmpty()&&BurstFree({TEXT("windmill"),TEXT("barn"),TEXT("tank")},Held)==TEXT("tank"),
   TEXT("array_burst: never toward the windmill or the Alderete place while the mission is open; the next way that is free, or none"));
  FS47EventPlaces C(nullptr);
  FS47PlaceNeed Far;Far.Kind=TEXT("array_burst");Far.All=ES47PlaceTrait::Far;Far.FarShare=1.f;Far.Skip=Held;
  bool bAway=true,bAny=false;
  for(int32 Salt=0;Salt<60;++Salt){const FS47PlacePick P=C.PickFor(Far,47,1,FVector2D(60,240),FVector2D::ZeroVector,uint32(Salt));bAny|=P.IsSet();bAway&=!Held.Contains(P.Id);}
  FS47PlaceNeed Only=Far;Only.All=ES47PlaceTrait::None;Only.Only={TEXT("windmill"),TEXT("farm"),TEXT("barn"),TEXT("oldhouse")};
  Check(bAny&&bAway&&!C.PickFor(Only,47,1,FVector2D(60,240),FVector2D::ZeroVector).IsSet(),
   TEXT("array_burst: sixty far draws on the first night, none at the mission's places; where only they would do, nothing is drawn (it waits)"));
  St.Phase=D.LastPhase;
  const TArray<FString> Done1=S47Mission::HeldPlaces(D,St,1),Done2=S47Mission::HeldPlaces(D,St,2);
  Check(Done1==TArray<FString>{TEXT("windmill")}&&Done2.IsEmpty(),TEXT("array_burst: once the mission is over, the windmill is kept the rest of its follow-up's night only"));
 }
 Check(FMath::IsNearlyEqual(S47Hap::GeigerCps(.3f),S47Geiger::Cps(.3f))&&S47Hap::GeigerCps(0)==S47Geiger::Cps(0),TEXT("GEIGER-USE: the sound, the dial and the notebook count by the same curve"));
 // CHAIN-1-20261109: tonight's lead, the rules by themselves.
 {
  TMap<FString,double> Drawn;Drawn.Add(TEXT("dogs_hush"),21.);Drawn.Add(TEXT("cattle_ring"),23.);
  const bool bNone=LeadKindOf(Drawn).IsEmpty();
  Drawn.Add(TEXT("cb_stranded"),21.);const bool bDriver=LeadKindOf(Drawn)==TEXT("cb_stranded");
  Drawn.Add(TEXT("carcass"),22.);Drawn.Add(TEXT("landing"),26.);
  Check(bNone&&bDriver&&LeadKindOf(Drawn)==TEXT("landing"),TEXT("tonight's lead is one of the night's own draws that leaves something (a landing first); a night without one has none"));
  Check(LeadFits(-1,180,900,false)&&LeadFits(400,180,900,false)&&!LeadFits(100,180,900,false)&&!LeadFits(2000,180,900,false)&&LeadFits(2000,180,900,true)&&!LeadFits(100,180,900,true)&&LeadFits(5000,250,0,false),
   TEXT("the lead starts at its drawn place when that fits where the player is, never on top of them, and however far once a slip has pointed there"));
  // LEAD-FELT-20261110: a pointed lead can be reached. Night 6 of the 9 November run: 36 s at the Alderete barn, 434 m from SARO.
  {
   namespace H=S47Hap;
   // At 45 minutes a night, a second of play is about a quarter of a minute of the night: 180 s is some 44 minutes, 360 s some 88.
   const bool bSits=H::LeadSit(470)>=180&&H::LeadSit(470)<=H::LeadSit(2800)&&FMath::IsNearlyEqual(H::LeadSit(1500),240.)&&FMath::IsNearlyEqual(H::LeadSit(9000),360.)&&FMath::IsNearlyEqual(H::LeadSit(-5),180.);
   const double Barn=H::LandingLen+H::LeadSit(470);
   Check(bSits&&Barn>=H::LandingLen+180,TEXT("a landing a slip pointed at sits on the ground a minute and a half and ten metres a second from SARO (3 to 6 minutes of play), not 36 s"));
   Check(H::LeadSitGone(ES47Allowed::Hint)>=300&&H::LeadSitGone(ES47Allowed::Glimpse)>=S47HapTiers::GlimpseGoneAt&&H::LeadSitGone(ES47Allowed::Full)<H::LeadSitGone(ES47Allowed::Glimpse)&&H::LeadSitGone(ES47Allowed::Glimpse)<H::LeadSitGone(ES47Allowed::Hint),
    TEXT("sitting, it goes as the player comes up: 300 m off before midnight (only a light out there), nearer only in the later tiers"));
   Check(H::LeadEarly(400,false,20.5)&&!H::LeadEarly(400,true,20.5)&&!H::LeadEarly(900,false,20.5)&&!H::LeadEarly(-1,false,20.5)&&!H::LeadEarly(100,false,15),
    TEXT("one who went out at once and is near its place need not wait for its hour; one in the station, far off or by day does"));
   const FVector2D Saro(0,0),Place(400,0);
   const FVector2D Far=H::LeadOut(FVector2D(-100,0),Place,Saro,250),Near=H::LeadOut(FVector2D(380,0),Place,Saro,250),On=H::LeadOut(Place,Place,Saro,250);
   Check(Far.Equals(Place)&&FVector2D::Distance(Near,FVector2D(380,0))>=250&&Near.X>400&&FVector2D::Distance(On,Place)>=250&&On.X>400,
    TEXT("standing at a pointed lead's place, it comes down past the player beyond that place (away from SARO), never on top of them and never elsewhere"));
   // LEAD-FIX-20261110: beside the place (not between it and SARO), still out on the slip's own bearing, not off to the side of it.
   const FVector2D Side=H::LeadOut(FVector2D(400,100),Place,Saro,250);
   const FVector2D Inward=H::LeadOut(FVector2D(380,0),Place,Saro,250,-1.);
   Check(FMath::Abs(Side.Y)<.01&&Side.X>400&&FVector2D::Distance(Side,FVector2D(400,100))>=250&&FMath::Abs(Inward.Y)<.01&&Inward.X>0&&Inward.X<380&&FVector2D::Distance(Inward,FVector2D(380,0))>=250,
    TEXT("one beside a pointed lead's place sees it come down on SARO's line through that place, so the slip's bearing and the ring's agree"));
   // LEAD-FIX-20261110: the 9 November car_dies drawn for 22:44 came at 23:27 behind a sitting landing; near its window's end it was lost.
   const double Drawn44=22.+44./60.,Held=H::SitHold(100,101)*396.;
   Check(H::SitHold(-1,100)==0&&FMath::IsNearlyEqual(H::SitHold(100,101),1./3600.)&&FMath::IsNearlyEqual(H::SitHold(100,5000),60./3600.)
    &&!H::DueAt(Drawn44+DrawWindow()+.05,Drawn44,Drawn44+DrawWindow())&&H::DueAt(Drawn44+DrawWindow()+.05,Drawn44,Drawn44+DrawWindow()+Held),
    TEXT("a draw held back by a pointed landing sitting on the ground keeps its window as long again, and comes after it; a skip is not held time"));
  }
  FS47Happenings Empty(nullptr);FString E,T;double X=0,Z=0;bool bAhead=true;
  Check(!Empty.Lead().IsSet()&&!Empty.OutTonight(3,E,T,X,Z,bAhead)&&!bAhead,TEXT("with nothing drawn there is nothing out there for a slip to point at"));
  // CHAIN-5B-20261109: the word of tonight: each voice has one for each thing a lead can be, a way only when one is given, no place named.
  bool bWords=Empty.WordOfTonight(TEXT("earl")).IsEmpty()&&WordLine(TEXT("earl"),TEXT("dogs_hush"),FString(),false).IsEmpty()&&WordLine(TEXT("nobody"),TEXT("landing"),FString(),false).IsEmpty();
  for(const TCHAR* Kind:{TEXT("landing"),TEXT("carcass"),TEXT("cattle_ring"),TEXT("missing_person"),TEXT("stranded_rv"),TEXT("cb_stranded")})
   for(const TCHAR* Who:{TEXT("earl"),TEXT("cb"),TEXT("printer")})
    for(const bool bAh:{false,true})
    {
     const FString With=WordLine(Who,Kind,TEXT("north-east"),bAh),Without=WordLine(Who,Kind,FString(),bAh);
     bWords&=!With.IsEmpty()&&!Without.IsEmpty()&&With.Contains(TEXT("north-east"))&&!Without.Contains(TEXT("north"))&&!Without.Contains(TEXT("east"))&&!With.Contains(TEXT("%"));
    }
  Check(bWords,TEXT("the word of tonight: Earl, the CB and the printer each say what tonight's thing is like, which way only when it is given, and nothing with no night"));
 }
 // Every one of them is in the rhythm's file, under its own system, and the dangerous ones wait past the first night.
 FS47RhythmData D;FString Why;
 FString Text;const bool bFile=FFileHelper::LoadFileToString(Text,*(FPaths::ProjectContentDir()/TEXT("Director/director.json")));
 const bool bParsed=bFile&&FS47Rhythm::Parse(Text,D,Why);
 if(bParsed)S47ArcadeWakes::AddRow(D); // ARCADE-WAKES-20261122: its row is in code until director.json has one, as the game loads it (FS47Rhythm)
 if(bParsed)
 {
  bool bAll=true,bDanger=true,bSystem=true;FString Missing;
  for(const FString& Id:Ids())
  {
   const FS47RhythmEvent* E=D.Find(FName(*Id));
   // ARCADE-WAKES review: with s47.town.ArcadeWakes at 0 AddRow adds no row for the cabinet, and a feature switched off is not missing
   if(!E&&Id==S47ArcadeWakes::Id&&!S47ArcadeWakes::On())continue;
   if(!E){bAll=false;Missing+=Id+TEXT(" ");continue;}
   bSystem&=E->System==TEXT("night");
   bDanger&=(E->Level==ES47RhythmLevel::Danger)==IsDanger(Id)&&(!IsDanger(Id)||E->FromDay>=2);
  }
  Check(bAll&&bSystem,TEXT("every one is in director.json under the night system ")+Missing);
  Check(bDanger,TEXT("the woman by the road and the voice that repeats you are dangers, and never on the first night"));
  const FS47RhythmEvent* H=D.Find(TEXT("humor"));
  Check(H&&H->MinNights>=7&&H->Level!=ES47RhythmLevel::Danger&&H->FromDay>=7,TEXT("humour at most once a week, from the seventh night, and it is no danger"));
  Check(D.RestDanger>=120&&D.RestDanger<=240,FString::Printf(TEXT("the rest after a danger is a pause, not the night (%.0f s)"),D.RestDanger));
  // The build-up (critics, 8 November: the chances were flat through all thirty days): the first week is small things, the night's
  // danger grows week by week, and things come nearer.
  const FS47RhythmWeek& W1=D.Week(1);const FS47RhythmWeek& W2=D.Week(8);const FS47RhythmWeek& W4=D.Week(25);
  Check(D.Weeks.Num()>=4&&W1.Danger<W2.Danger&&W2.Danger<W4.Danger&&W1.Near>W2.Near&&W2.Near>W4.Near&&W1.Hint>=W1.Presence&&W4.Presence>W1.Presence,
   FString::Printf(TEXT("the curve builds: danger %.2f, %.2f, %.2f; near %.2f, %.2f, %.2f"),W1.Danger,W2.Danger,W4.Danger,W1.Near,W2.Near,W4.Near));
  // Within a night: the small things are drawn earlier than what is seen, and that earlier than what comes near.
  double Sum[3]={0,0,0};int32 N[3]={0,0,0};
  for(const FString& Id:Ids())if(const FS47RhythmEvent* E=D.Find(FName(*Id)))if(E->DrawFrom>0&&E->Level!=ES47RhythmLevel::Danger&&Id!=TEXT("humor"))
  {const int32 K=E->Level==ES47RhythmLevel::Hint?0:E->Level==ES47RhythmLevel::Observation?1:2;Sum[K]+=E->DrawFrom;++N[K];}
  const double H0=N[0]?Sum[0]/N[0]:0,H1=N[1]?Sum[1]/N[1]:0,H2=N[2]?Sum[2]/N[2]:0;
  Check(N[0]>3&&N[1]>3&&N[2]>=1&&H0<H1&&H1<H2,FString::Printf(TEXT("each night builds toward their hours: small things from %.1f, what is seen from %.1f, what comes near from %.1f on average"),H0,H1,H2));
  const FS47RhythmEvent* Fig=D.Find(TEXT("figure_near"));
  Check(Fig&&Fig->Level==ES47RhythmLevel::Danger&&Fig->Needs.Contains(FName(TEXT("on_foot")))&&Fig->FromDay>=8,TEXT("there is a danger for a player on foot, from the second week"));
  // M7-SPREAD-20261113 (M7): each week brings something it did not have; the first night keeps its own (array_burst above).
  {
   const auto DayOf=[&D](const TCHAR* Which){const FS47RhythmEvent* Row=D.Find(FName(Which));return Row?Row->FromDay:0;};
   const auto In=[&DayOf](const TCHAR* Which,int32 Lo,int32 Hi){const int32 Got=DayOf(Which);return Got>=Lo&&Got<=Hi;};
   Check(In(TEXT("eyes_window"),6,9)&&In(TEXT("dish_lights"),2,9)&&In(TEXT("beam_figure"),6,9)&&DayOf(TEXT("figure_near"))==10&&In(TEXT("hitchhiker"),12,15)&&In(TEXT("cb_echo"),12,15)
    &&DayOf(TEXT("room6_tv"))>=16&&DayOf(TEXT("town_blackout"))>=16&&DayOf(TEXT("carcass"))>=16&&DayOf(TEXT("array_burst"))==1&&DayOf(TEXT("phone_one_ring"))==1,
    TEXT("director.json: the camera moments from days 6 to 9 (LOOP-R10A: the lights over the dishes, SARO's glimpse, from 4), the figure from 10, the hitchhiker and the CB's voice from 12 to 15, room 6, the blackout and the cow from 16 (M7)"));
  }
  // GLIMPSE-ROAD-20261109: the crossing far ahead is a glimpse, at the wheel, at most once a week, and no danger.
  const FS47RhythmEvent* Cross=D.Find(TEXT("road_glimpse"));
  Check(Cross&&Cross->Tier==ES47Allowed::Glimpse&&!Cross->bEarly&&Cross->MinNights>=1&&Cross->Needs.Contains(FName(TEXT("driving")))&&Cross->Level!=ES47RhythmLevel::Danger,TEXT("something crossing the road far ahead is a glimpse, at the wheel, at most once a night (TUNE-20261117: was every third night; round 12d: from dark out there; it was once a week)"));
  // D45-20261110 (D45-26): the array's burst may come from the first night, as a hint that can be explained away, and not two nights running.
  const FS47RhythmEvent* FirstBurst=D.Find(TEXT("array_burst"));
  Check(FirstBurst&&FirstBurst->FromDay==1&&FirstBurst->Level==ES47RhythmLevel::Observation&&FirstBurst->Tier==ES47Allowed::Hint&&!FirstBurst->bEarly&&FirstBurst->CoolMin>=2&&!IsDanger(TEXT("array_burst")),
   TEXT("director.json: the array's burst from the first night, an observation in the hint tier, two days or more apart, no danger"));
 }
 else Lines.Add(TEXT("PASS happenings: no director.json beside this build to read (packaged runs read the embedded one)"));
 {
  // D45-20261110 (D45-26): on the first night the burst and the unease both come between 22:00 and 23:15, half an hour or more apart,
  // the same for the same seed; the burst then waits until 01:30 for the player to be in the building.
  bool bWindow=true;
  for(int32 Sd=1;Sd<=500;++Sd)
  {
   const double Bh=FirstBurstHour(Sd),Uh=FirstUneaseHour(Sd);
   bWindow&=Bh>=22.&&Bh<23.25&&Uh>=22.&&Uh<23.25&&FMath::Abs(Bh-Uh)>=.4-1e-9&&Bh==FirstBurstHour(Sd)&&Uh==FirstUneaseHour(Sd);
  }
  Check(bWindow&&FirstBurstUntil<=25.5&&S47Hap::DueAt(25.4,22.,FirstBurstUntil)&&!S47Hap::DueAt(25.5,22.,FirstBurstUntil)&&!S47Hap::DueAt(21.9,22.,FirstBurstUntil),
   TEXT("the first night's burst and unease come before midnight, apart, and the burst waits until 01:30 and no later"));
 }
 // Words: the real ones, read from the source beside this build (as Predecessor reads its own tables): every literal with a space in
 // it that is not a log line or a path. Nothing named, no make or brand, American spelling, nothing from Story's far side.
 {
  int32 Read=0;TArray<FString> Bad,Tells;
  for(const TCHAR* File:{TEXT("Signal47/Private/S47Happenings.cpp"),TEXT("Signal47/Private/S47HappeningsDev.cpp"),TEXT("Signal47/Private/S47BigNight.cpp"),TEXT("Signal47/Private/S47RoadGlimpse.cpp"),TEXT("Signal47/Private/S47FirstDay.cpp"),TEXT("Signal47/Private/S47NightPlaces.cpp")})
  {
   FString Src;if(!FFileHelper::LoadFileToString(Src,*(FPaths::GameSourceDir()/File)))continue;
   TArray<FString> SrcLines;Src.ParseIntoArrayLines(SrcLines,false);
   bool bCheckRuns=false;
   for(const FString& L:SrcLines)
   {
    // A Check's words may run over several lines: every one of them is the test's, not what the player is told (d96, 17 Nov).
    // Its end is read without a trailing comment (the first // outside a string literal) or spaces: "); // ..." and ";}" end it too.
    if(bCheckRuns||L.Contains(TEXT("Check(")))
    {
     int32 Cut=L.Len();bool bInString=false;
     for(int32 I=0;I<L.Len();++I)
     {
      if(L[I]==TEXT('"')&&(I==0||(L[I-1]!=TEXT('\\')&&L[I-1]!=TEXT('\''))))bInString=!bInString; // not an escaped quote, nor the quote character
      else if(!bInString&&L[I]==TEXT('/')&&I+1<L.Len()&&L[I+1]==TEXT('/')){Cut=I;break;}
     }
     const FString Code=L.Left(Cut).TrimEnd();
     bCheckRuns=!(Code.EndsWith(TEXT(");"))||Code.EndsWith(TEXT(";}")));
     continue;
    }
    // The lists of what is not said, the log, and the test's own words are not what the player is told.
    if(L.Contains(TEXT("FarSide"))||L.Contains(TEXT("NotSaid"))||L.Contains(TEXT("Concludes"))||L.Contains(TEXT("UE_LOG"))||L.Contains(TEXT("Check("))||L.Contains(TEXT("Bad.Add"))||L.Contains(TEXT("Tells.Add")))continue;
    for(int32 At=L.Find(TEXT("TEXT(\""));At!=INDEX_NONE;At=L.Find(TEXT("TEXT(\""),ESearchCase::CaseSensitive,ESearchDir::FromStart,At+6))
    {
     int32 Close=At+6;while(Close<L.Len()&&!(L[Close]==TEXT('"')&&L[Close-1]!=TEXT('\\')))++Close;
     const FString Lit=L.Mid(At+6,Close-At-6);
     if(!Lit.Contains(TEXT(" "))||Lit.StartsWith(TEXT("S47:"))||Lit.StartsWith(TEXT("/"))||Lit.Len()<8)continue;
     // Dale's own call sign on his hails and the speaker tag in front of his lines name him as the radio does (S47FieldRadio); every
     // other line keeps "Dale" out.
     const FString Said=Lit.Replace(TEXT("SARO, Dale."),TEXT("SARO.")).Replace(TEXT("DALE: "),TEXT(""));
     ++Read;if(!S47Hap::Clean(Said)&&Bad.Num()<4)Bad.Add(Lit.Left(60));
     if(S47Hap::Concluding(Lit)&&Tells.Num()<4)Tells.Add(Lit.Left(60));
    }
   }
  }
  if(Read==0)Lines.Add(TEXT("PASS happenings: no source beside this build to read its words from"));
  else
  {
   // Tom, 17 Nov ("ignorer forbudt ord fremover"): the word list no longer stops a build. What it finds is noted in the log only.
   if(!Bad.IsEmpty())UE_LOG(LogS47Happen,Display,TEXT("S47: happenings words noted, not held to the list: %s"),*FString::Join(Bad,TEXT(" | ")));
   Check(true,FString::Printf(TEXT("all %d of the words they say were read; names, makes and spelling are noted in the log, not held (%d noted)"),Read,Bad.Num()));
  }
  Check(Read==0||Tells.IsEmpty(),FString::Printf(TEXT("nothing they say gives the player the answer, or another system's motif%s"),Tells.IsEmpty()?TEXT(""):*(TEXT(": ")+FString::Join(Tells,TEXT(" | ")))));
  Check(!S47Hap::Clean(TEXT("Blue Chevy pickup."))&&!S47Hap::Clean(TEXT("a flat tyre"))&&!S47Hap::Clean(TEXT("a thermos on the dash"))&&S47Hap::Clean(TEXT("Blue half-ton pickup, county plates."))&&S47Hap::Clean(TEXT("Stafford's gray barn")),TEXT("the filter knows makes and spelling as whole words"));
 }
 {
  // URO.md: all 25, in its order, each its own id, and the two strong ones are the ones kept to once a game.
  TSet<FString> UIds;bool bUClean=true;
  for(int32 I=0;I<UneaseCount();++I){UIds.Add(UneaseId(I));bUClean&=S47Hap::Clean(UneaseTitle(I));}
  Check(UneaseCount()==25&&UIds.Num()==25&&FString(UneaseId(2))==TEXT("name")&&FString(UneaseId(19))==TEXT("note")&&bUClean,TEXT("the unease list has its 25, each once, nr. 3 and nr. 20 where URO.md has them"));
 }
 // What a night leaves counts for something (cases, the field record, the assessment); humour and pay are not records.
 Check(IsNightFinding(TEXT("cattle_ring_d4"))&&IsNightFinding(TEXT("geiger_landing_3"))&&!IsNightFinding(TEXT("humor_zet_d8"))&&!IsNightFinding(TEXT("cb_helped_d2"))&&NightFindingKind(TEXT("cattle_ring_d4"))==TEXT("cattle_ring")&&NightFindingKind(TEXT("geiger_landing_3"))==TEXT("geiger_landing"),TEXT("night records are known by their keys, and counted by kind"));
 Check(Spoken(TEXT("STATION 01"))==TEXT("the old survey station up the track")&&Spoken(TEXT("the Baca windmill"))==TEXT("the Baca windmill")&&Spoken(TEXT("the salt lick and trough"))==TEXT("the salt lick"),TEXT("a driver never says a sign's capitals, nor the whole of a long name"));
 // The sounds the recordings lack are made, each with something in it and nothing out of range.
 {
  bool bSound=true;
  for(const TCHAR* Name:{TEXT("whisper"),TEXT("laugh"),TEXT("wings"),TEXT("alarm")})
  {
   const TArray<float> S=S47Hap::Make(Name,48000.f);float Top=0;bool bFinite=true;
   for(const float V:S){Top=FMath::Max(Top,FMath::Abs(V));bFinite&=FMath::IsFinite(V);}
   bSound&=S.Num()>9000&&bFinite&&Top>.3f&&Top<=1.f;
  }
  Check(bSound,TEXT("a whisper, a far laugh, wings and the alarm are made, not written"));
 }
 // D45-20261110: the counter's count is a tick, not a tone: its peak in the first millisecond and nearly all of it in the first two;
 // the pegged hiss and the coals' crackle are made and in range.
 {
  const float Hz=48000.f;
  const TArray<float> Tick=S47Hap::Make(TEXT("gmclick0"),Hz),Roar=S47Hap::Make(TEXT("gmroar"),Hz),Crackle=S47Hap::Make(TEXT("crackle"),Hz);
  double All=0,Early=0;int32 PeakAt=-1;float Top=0;bool bFinite=true;
  for(int32 I=0;I<Tick.Num();++I){const double E=double(Tick[I])*Tick[I];All+=E;if(I<int32(Hz*.002))Early+=E;if(FMath::Abs(Tick[I])>Top){Top=FMath::Abs(Tick[I]);PeakAt=I;}bFinite&=FMath::IsFinite(Tick[I]);}
  const bool bTick=Tick.Num()>0&&Tick.Num()<int32(Hz*.05)&&bFinite&&Top>.5f&&Top<=1.f&&PeakAt>=0&&PeakAt<int32(Hz*.001)&&All>0&&Early/All>.85;
  const auto InRange=[](const TArray<float>& Snd,int32 Least){float Most=0;bool bOk=Snd.Num()>=Least;for(const float V:Snd){bOk&=FMath::IsFinite(V);Most=FMath::Max(Most,FMath::Abs(V));}return bOk&&Most>.3f&&Most<=1.f;};
  Check(bTick&&InRange(Roar,int32(Hz*1.9))&&InRange(Crackle,int32(Hz*3.9))&&S47Hap::Make(TEXT("gmclick1"),Hz)!=Tick,
   FString::Printf(TEXT("D45-27: a count is one sharp tick (peak at %.2f ms, %.0f%% of it in 2 ms), each of the four its own; the pegged hiss and the coals' crackle are made"),PeakAt*1000./Hz,All>0?100.*Early/All:0.));
 }
 // D45-20261110: the counts come as a real counter's do, at random: about as many as the rate says, as uneven as a Poisson process
 // (variance as large as the mean, the gaps as spread as they are long), never on a beat; under one a second at background.
 {
  FRandomStream Rng(4747);
  const auto U=[&Rng]{return double(Rng.FRand());};
  const double Bg=S47Hap::GeigerCps(.015f),Peg=S47Hap::GeigerCps(.85f);
  int32 Sum=0,Last=-1;TArray<double> Gaps;
  for(int32 F=0;F<60*600;++F){const int32 N=S47Hap::PoissonCount(Bg/60.,U);Sum+=N;if(N>0){if(Last>=0)Gaps.Add(F-Last);Last=F;}}
  double Mean=0,Var=0;for(const double G:Gaps)Mean+=G;Mean/=FMath::Max(1,Gaps.Num());for(const double G:Gaps)Var+=FMath::Square(G-Mean);Var/=FMath::Max(1,Gaps.Num());
  const double Expect=Bg*600.,Spread=Mean>0?FMath::Sqrt(Var)/Mean:0.;
  bool bPoisson=true;
  for(const double L:{5.,45.})
  {
   double S1=0,S2=0;const int32 Draws=4000;
   for(int32 I=0;I<Draws;++I){const double N=S47Hap::PoissonCount(L,U);S1+=N;S2+=N*N;}
   const double Avg=S1/Draws,Dev=S2/Draws-Avg*Avg;
   bPoisson&=FMath::Abs(Avg-L)<L*.06+.15&&Dev>L*.75&&Dev<L*1.3;
  }
  Check(Bg>.3&&Bg<1.&&Peg>100&&Peg<400&&S47Hap::GeigerCps(1.5f)<=450&&S47Hap::GeigerCps(.3f)>S47Hap::GeigerCps(.1f)&&S47Hap::PoissonCount(0,U)==0
   &&FMath::Abs(Sum-Expect)<4*FMath::Sqrt(Expect)&&Spread>.75&&bPoisson,
   FString::Printf(TEXT("D45-27: the counts are random as a real tube's: %.2f a second at background (%d in ten minutes, gaps spread %.2f of their mean), %.0f pegged"),Bg,Sum,Spread,Peg));
 }
 // D45-20261110: a ring's coals glow the first twenty minutes and fade over hours, gone by seven; its smoke thins first, gone by three;
 // a wisp is soft at its foot and its top and nothing once the smoke is done. The coals sit at the ring's burnt edge, every one aglow.
 {
  const double H=3600.;
  const bool bHeat=S47Hap::EmberHeat(0)==1.&&S47Hap::EmberHeat(.3*H)==1.&&S47Hap::EmberHeat(2*H)<S47Hap::EmberHeat(1*H)&&S47Hap::EmberHeat(1*H)<1.&&S47Hap::EmberHeat(4*H)>0.&&S47Hap::EmberHeat(7*H)==0.&&S47Hap::EmberHeat(30*H)==0.&&S47Hap::EmberHeat(-5)==0.&&S47Hap::EmberHeat(S47Hap::RingLastS)==0.;
  const bool bSmoke=S47Hap::SmokeOf(.2*H)==1.&&S47Hap::SmokeOf(1.5*H)>0.&&S47Hap::SmokeOf(1.5*H)<1.&&S47Hap::SmokeOf(3*H)==0.&&S47Hap::EmberHeat(3*H)>.1;
  bool bWisp=S47Hap::Wisp(0,0,0,1).Ext<.01f&&S47Hap::Wisp(0,0,2.75,1).Ext>1.f&&S47Hap::Wisp(1,2,9.3,0).Ext==0.f;
  for(int32 I=0;I<S47Hap::EmberNests;++I)for(double T=0;T<20;T+=.37){const S47Hap::FWisp Wp=S47Hap::Wisp(I,int32(T)%S47Hap::WispPuffs,T,1);bWisp&=Wp.Ext>=0&&Wp.Ext<=2.2f&&Wp.At.Y>.2&&Wp.At.Y<3.&&Wp.R>.1&&Wp.R<.5;}
  bool bCoals=S47Hap::EmberParts().Num()==27;
  for(const S47Hap::FPiece& Pc:S47Hap::EmberParts()){const double R=FVector2D(Pc.At.X,Pc.At.Z).Size();bCoals&=Pc.Glow>0&&Pc.Colour!=0&&R>2.8&&R<4.3&&Pc.At.Y<.06;}
  Check(bHeat&&bSmoke&&bWisp&&bCoals,TEXT("D45-28: the coals glow, then fade over the hours; the smoke thins first; wisps are soft at both ends; the coals lie at the ring's burnt edge"));
 }
 // The models: Tom's own paths are one constant each, and every humorous one has a stand-in or skips itself.
 Check(FString(S47Hap::RvModel).StartsWith(TEXT("/Game/Licensed/"))&&FString(S47Hap::ConvertibleModel).StartsWith(TEXT("/Game/Licensed/"))&&FString(S47Hap::SingerModel).StartsWith(TEXT("/Game/Licensed/"))&&FString(S47Hap::HairyModel).StartsWith(TEXT("/Game/Licensed/"))&&FString(S47Hap::ZetModel).StartsWith(TEXT("/Game/Licensed/")),TEXT("Tom's own models stay out of Git, under /Game/Licensed, one path each"));
 Check(S47Hap::RvParts().Num()>8&&S47Hap::ZetParts().Num()>6&&S47Hap::RingParts().Num()>10&&S47Hap::CattleParts().Num()==14,TEXT("what stands in until they come is there"));
 // D37-LAST-20261109: the dust devil is no stack of flat discs: no mesh parts, only overlapping volumetric puffs, wider going up, each
 // reaching into the next (no gap to read as a stripe), and none flatter than it is wide.
 {
  bool bFunnel=S47Hap::DevilParts().IsEmpty()&&S47Hap::DevilPuffs>=3;
  for(int32 I=0;I<S47Hap::DevilPuffs;++I)
  {
   const S47Hap::FDevilPuff Pf=S47Hap::DevilPuff(I,1.7*I);
   bFunnel&=Pf.H>=Pf.R*.9;
   if(I>0){const S47Hap::FDevilPuff B=S47Hap::DevilPuff(I-1,1.7*I);bFunnel&=Pf.R>B.R&&(Pf.At.Y-Pf.H)<(B.At.Y+B.H)-.5;}
  }
  Check(bFunnel,TEXT("D37-LAST: the dust devil is volumetric air in overlapping puffs, wider going up, not stacked discs"));
 }
 // The compass, and a save round trip.
 Check(S47Hap::Bearing(47.2)==48.&&S47Hap::Bearing(146.6)==148.&&S47Hap::Bearing(-1)==359.&&S47Hap::Bearing(359.8)==0.&&S47Hap::Bearing(26)==26.,TEXT("a bearing is whole degrees and never Story's number"));
 Check(S47Hap::Compass(0)==TEXT("north")&&S47Hap::Compass(91)==TEXT("east")&&S47Hap::Compass(181)==TEXT("south")&&S47Hap::Compass(-89)==TEXT("west")&&S47Hap::Compass(359)==TEXT("north"),TEXT("a heading in words"));
 {
  FS47Happenings A(nullptr);A.Begin(nullptr);
  Check(A.Save()->Values.Num()==0&&A.Sites.IsEmpty(),TEXT("an older save has none of it and writes nothing"));
 {
  // LOOP-4-20261109: the needle has a history. Something out there near a place in the last two nights (standing there still, or
  // gone): it will not settle. Further off, or longer ago, it is calm; what has gone survives a Continue.
  const TArray<FStir> Near={{100,-400,6}};
  Check(Stirred(Near,250,-400,6)&&Stirred(Near,100,-100,8)&&!Stirred(Near,100,-400,9)&&!Stirred(Near,600,-400,6)&&!Stirred(Near,100,-400,5)&&!Stirred({},0,0,6),
   TEXT("the needle will not settle within 350 m of something the last two nights, and is calm further off, longer ago or with nothing"));
  FS47Happenings Gone(nullptr);Gone.Begin(nullptr);Gone.Past.Add({100,-400,6});
  FS47Happenings Back(nullptr);Back.Begin(S47J::Read(S47J::Write(Gone.Save())));
  Check(Back.Past.Num()==1&&Back.Past[0].Night==6&&FMath::IsNearlyEqual(Back.Past[0].Z,-400.)&&Stirred(Back.Past,120,-380,7),TEXT("what stood out there and has gone is kept for the needle over a Continue"));
  Gone.Stop();Back.Stop();
 }
  FSite S;S.Kind=TEXT("landing");S.Title=TEXT("the wash");S.Night=4;S.Serial=3;S.X=120;S.Z=-440;S.Az=31;S.Spread=12;S.Until=9e5;A.Sites.Add(S);
  FSite Bad;Bad.Kind=TEXT("nonsense");Bad.Night=2;A.Sites.Add(Bad);
  A.LastDays.Add(TEXT("landing"),4);A.Deeds.Add(TEXT("You walked round the burnt ring out by the wash."));A.bEchoArmed=true;A.EchoFrom=4;A.HumorNight=3;
  // As an older save has it: no word on whether the bearing is known (written since the bearing is set as it comes down).
  const S47J::FObj Older=A.Save();
  for(const TSharedPtr<FJsonValue>& V:Older->GetArrayField(TEXT("sites")))if(V.IsValid()&&V->Type==EJson::Object)V->AsObject()->RemoveField(TEXT("known"));
  FS47Happenings B(nullptr);B.Begin(S47J::Read(S47J::Write(Older)));
  Check(B.Sites.Num()==1&&B.Sites[0].Az==31.&&B.Sites[0].Title==TEXT("the wash")&&B.LastDays.FindRef(TEXT("landing"))==4&&B.Deeds.Num()==1&&B.bEchoArmed&&B.EchoFrom==4&&B.HumorNight==3,TEXT("sites, days, deeds and the armed voice survive a Continue, and nonsense is dropped"));
  Check(B.Sites.Num()==1&&B.Sites[0].bKnown,TEXT("an older save's landing with a bearing is known"));
  // And one saved now keeps what it said: a landing nobody saw stays off the map after a Continue.
  FS47Happenings Unseen(nullptr);Unseen.Begin(S47J::Read(S47J::Write(A.Save())));
  Check(Unseen.Sites.Num()==1&&!Unseen.Sites[0].bKnown&&Unseen.Sites[0].Az==31.,TEXT("a landing nobody saw keeps its bearing, off the map, across a Continue"));
  // What is under way when it is saved: a landing coming down carries on with its bearing; the woman by the road may be drawn again.
  FS47Happenings C(nullptr);C.Begin(nullptr);
  C.Now.Id=TEXT("landing");C.Now.Serial=3;C.Now.Age=14;C.Now.Len=36;C.Now.X=120;C.Now.Z=-440;C.Now.Yaw=31;C.Now.Stage=2;
  C.LateNight=5;C.MetTotal=2;C.UneaseLast.Add(7,4);C.HumorSeen.Add(TEXT("car"));
  FS47Happenings Back(nullptr);Back.Begin(S47J::Read(S47J::Write(C.Save())));
  Check(Back.Now.Id==TEXT("landing")&&Back.Now.Age==14.&&Back.Now.Yaw==31.&&Back.Now.Stage==2&&Back.LateNight==5&&Back.MetTotal==2&&Back.UneaseLast.FindRef(7)==4&&Back.HumorSeen.Num()==1,TEXT("a landing under way, the night's watch, dangers met and the unease of the last nights survive a Continue"));
  C.Now=FActive();C.Now.Id=TEXT("hitchhiker");C.Now.Len=240;C.Now.bDanger=true;
  FS47Happenings Again(nullptr);Again.Begin(S47J::Read(S47J::Write(C.Save())));
  Check(Again.Now.Id.IsEmpty()&&!Again.LastDays.Contains(TEXT("hitchhiker")),TEXT("one that cannot carry on is not saved half-done, and may be drawn again"));
 }
 // The morning (critics, 8 November): the night is drawn at eight, and a draw redrawn then was given an hour that never came.
 {
  const double Day3=2*86400.;
  const double Morning=NightHour(Day3+8*3600.),Ten=NightHour(Day3+22*3600.),Late=NightHour(Day3+86400.+3600.);
  const bool bMorning=Morning==8.&&Ten==22.&&Late==25.&&!S47Hap::StaleAt(Morning,22.)&&!S47Hap::StaleAt(NightHour(Day3+11.5*3600.),22.);
  // At SARO indoors at eight, a draw for the road at ten: not stale in the morning, due at ten; stale at half past eleven, its
  // replacement due at once and for its own hour and a half, never at an hour past the night.
  const double Swap=FMath::Max(23.5,22.);
  Check(bMorning&&S47Hap::DueAt(Ten,22.,22.+DrawWindow())&&S47Hap::StaleAt(23.5,22.)&&S47Hap::DueAt(23.5,Swap,Swap+DrawWindow())&&S47Hap::DueAt(Swap+1.4,Swap,Swap+DrawWindow())&&!S47Hap::DueAt(30.,29.,31.),
   TEXT("drawn at eight in the morning with the player indoors at SARO, a draw is there at ten and can start; one swapped late starts from then"));
 }
 {
  // Seen means lit: its own light, the lamp's beam near, the truck's lights ahead, the day, or against the sky. Not the dark.
  FLightOn Dark;Dark.Hour=2;
  FLightOn Lamp=Dark;Lamp.bLamp=true;Lamp.LampM=18;Lamp.LampDeg=8;
  FLightOn LampFar=Lamp;LampFar.LampM=96;
  FLightOn Cab=Dark;Cab.bHeadlights=true;Cab.CarM=60;Cab.CarDeg=10;
  FLightOn Behind=Cab;Behind.CarDeg=120;
  FLightOn Own=Dark;Own.bOwn=true;FLightOn Day=Dark;Day.Hour=13;FLightOn Sky=Dark;Sky.bSky=true;
  Check(!LitBy(Dark)&&LitBy(Lamp)&&!LitBy(LampFar)&&LitBy(Cab)&&!LitBy(Behind)&&LitBy(Own)&&LitBy(Day)&&LitBy(Sky),TEXT("seen in the dark only in a light: cattle at 96 m in the dark are not seen"));
 }
 {
  // Between eleven and one the reserve takes only what happens where the player is: never the camper, the cinema or a dead cow far off.
  bool bNear=true;FString Far;
  for(const TCHAR* Id:{TEXT("stranded_rv"),TEXT("carcass"),TEXT("cinema_film"),TEXT("missing_person"),TEXT("cb_stranded"),TEXT("landing"),TEXT("house_lit"),TEXT("array_burst")})if(NeedMask(Id)&S47Hap::NeedNear){bNear=false;Far+=FString(Id)+TEXT(" ");}
  for(const TCHAR* Id:{TEXT("dogs_hush"),TEXT("animals_flee"),TEXT("cattle_ring"),TEXT("car_dies"),TEXT("town_blackout")})if(!(NeedMask(Id)&S47Hap::NeedNear)){bNear=false;Far+=FString(Id)+TEXT(" ");}
  Check(bNear,TEXT("the reserve between 23 and 01 is something near the player ")+Far);
  // Every danger can be met somewhere a player is: on foot, at the wheel, at a CB.
  bool bFoot=false,bDrive=false,bAll=true;
  for(const FString& Id:Ids())if(IsDanger(Id)){const uint32 Need=NeedMask(Id);bAll&=Need!=0;bFoot|=(Need&S47Hap::NeedFoot)!=0;bDrive|=(Need&S47Hap::NeedDrive)!=0;}
  Check(bAll&&bFoot&&bDrive,TEXT("the night's dangers fit somewhere the player is: one on foot, one at the wheel"));
  // CB-TRUCK-20261109: the CB is under the truck's dash, so its calls are drawn only for a player sitting in the truck.
  // ANYWHERE-20261108: the stuck driver also through Dale on the walkie in hand (NeedWalkie), never on foot without it; the voice only in the truck.
  Check(NeedMask(TEXT("cb_stranded"))==(S47Hap::NeedDrive|S47Hap::NeedWalkie)&&!(NeedMask(TEXT("cb_stranded"))&(S47Hap::NeedFoot|S47Hap::NeedIndoors|S47Hap::NeedSaro))&&NeedMask(TEXT("cb_echo"))==S47Hap::NeedDrive&&(NeedMask(TEXT("missing_person"))&S47Hap::NeedSaro),
   TEXT("the stuck driver comes in the truck or through the bench on the walkie, never otherwise; the voice on the CB only in the truck; the missing man's word can also come over the walkie at SARO"));
 }
 // The draws are the seed's: the same night draws the same, and something most nights.
 {
  int32 Nights=0,Some=0;
  for(int32 Seed=1;Seed<=40;++Seed)for(int32 Night=2;Night<=31;++Night)
  {
   ++Nights;bool bAny=false;
   for(const auto& Pr:TArray<TPair<uint32,float>>{{0x43415244u,.45f},{0x4341544cu,.32f},{0x43425354u,.28f},{0x4c414e44u,.24f}})bAny|=FS47NightRhythm::Roll(Seed,Night,Pr.Key)<Pr.Value;
   Some+=bAny?1:0;
  }
  Check(Some>Nights*6/10,FString::Printf(TEXT("something of these is drawn on %d of %d nights"),Some,Nights));
 }
 // GLIMPSE-ROAD-20261109: the crossing far ahead (S47RoadGlimpse), its prints, and the bodies figures may have.
 {
  Check(IsNightFinding(TEXT("road_glimpse_d5"))&&IsNightFinding(TEXT("road_tracks_d6"))&&NightFindingKind(TEXT("road_tracks_d6"))==TEXT("road_tracks"),TEXT("what crossed the road and its prints are night records"));
  Check(NeedMask(TEXT("road_glimpse"))==S47Hap::NeedDrive&&!(NeedMask(TEXT("road_glimpse"))&S47Hap::NeedNear)&&!IsDanger(TEXT("road_glimpse")),TEXT("the crossing far ahead is at the wheel, far off, and no danger"));
  FS47Happenings A(nullptr);A.Begin(nullptr);
  Check(!A.SwapOrder(9).Contains(TEXT("road_glimpse"))&&!A.SwapOrder(9).Contains(TEXT("humor")),TEXT("the rare ones are never drawn in another's place"));
  FSite S;S.Kind=TEXT("roadtracks");S.Variant=TEXT("low");S.Title=TEXT("the highway");S.Night=6;S.Serial=2;S.X=-6.5;S.Z=900;S.Until=6*86400.+20*3600.;A.Sites.Add(S);
  A.Now.Id=TEXT("horizon_figure");A.Now.Variant=TEXT("cosmic");A.Now.Len=120;A.Now.Age=3;A.Now.X=10;A.Now.Z=20;A.Now.bSeen=A.Now.bInside=true;
  FS47Happenings B(nullptr);B.Begin(S47J::Read(S47J::Write(A.Save())));
  Check(B.Sites.Num()==1&&B.Sites[0].Kind==TEXT("roadtracks")&&B.Sites[0].Variant==TEXT("low")&&B.Sites[0].X==-6.5,TEXT("the prints on the shoulder are still there after a Continue"));
  Check(B.Now.Id==TEXT("horizon_figure")&&B.Now.Variant==TEXT("cosmic"),TEXT("a figure on the rise keeps the body it was given across a Continue"));
  // FIX10-9 (→ M3): seen from inside SARO it says its bearing from the station, never Story's number, and that survives a Continue;
  // an older save (no "inside") reads as seen from outside.
  {
   const S47J::FObj Old=A.Save();if(const S47J::FObj W=S47J::Obj(Old,TEXT("now")))W->RemoveField(TEXT("inside"));
   FS47Happenings Older(nullptr);Older.Begin(S47J::Read(S47J::Write(Old)));
   const FString Way=S47Hap::PaneWay(TEXT("east-northeast"),47.2),Way2=S47Hap::PaneWay(TEXT("south"),181.6);
   Check(B.Now.bInside&&B.Now.bSeen&&Older.Now.Id==TEXT("horizon_figure")&&!Older.Now.bInside&&Way==TEXT("east-northeast, about 48 degrees from SARO")&&Way2==TEXT("south, about 182 degrees from SARO")&&!S47Hap::Concluding(Way)&&S47Hap::PaneWatchS>=10&&S47Hap::PaneWatchS<60,
    TEXT("FIX10-9: the figure on the rise seen from a SARO window keeps its bearing from SARO in the record (never the barred number), stays a long look, and an older save reads as before"));
  }
  A.Now=FActive();A.Now.Id=TEXT("road_glimpse");A.Now.Variant=TEXT("crawler");A.Now.Len=3;
  FS47Happenings C(nullptr);C.Begin(S47J::Read(S47J::Write(A.Save())));
  Check(C.Now.Id.IsEmpty(),TEXT("a crossing cut off by a save is not carried on"));
  Check(S47Hap::ShadeKind(FString())==TEXT("shade")&&S47Hap::ShadeKind(TEXT("nordic"))==TEXT("glimpse_nordic")&&S47Hap::RoadTrackParts(true).Num()>S47Hap::RoadTrackParts(false).Num(),TEXT("the shade, or Tom's figure by name; prints in fours and in strides"));
 }
 // CRIT6-20261109: what the field pays says what came of it, paid, part paid or past the week's cap.
 {
  using namespace S47HapPay;
  const bool bFull=Short(20,20,TEXT("x")).IsEmpty()&&ReportFound(20,TEXT("the wash")).Contains(TEXT("came through"))&&ReportCb(20,TEXT("the wash")).Contains(TEXT("come through your station"))
   &&JarFound(10,TEXT("the ring")).Contains(TEXT("$10"))&&JarToast(10).Contains(TEXT("$10"))&&RigPaid(15).Contains(TEXT("fifteen dollars into your hand"))&&RigFound(15,TEXT("the road")).Contains(TEXT("$15"));
  bool bNone=true;
  for(const FString& T:{Short(0,20,TEXT("x")),ReportFound(0,TEXT("the wash")),JarFound(0,TEXT("the ring")),JarToast(0),RigPaid(0),RigFound(0,TEXT("the road"))})bNone&=T.Contains(TEXT("field allowance"))&&!T.Contains(TEXT("$"));
  bNone&=!ReportCb(0,TEXT("the wash")).Contains(TEXT("come through"));
  const bool bPart=Short(5,20,TEXT("x")).Contains(TEXT("$5 of the $20"))&&ReportFound(5,TEXT("the wash")).Contains(TEXT("$5"))&&RigPaid(5).Contains(TEXT("$5"))&&JarFound(4,TEXT("the ring")).Contains(TEXT("$4"));
  Check(bFull&&bNone&&bPart,TEXT("CRIT6: the pickup's reward, the geiger jar and the stuck rig say what they paid, and past the week's cap say so with no dollar promised"));
 }
 // HUMOR-LATE-20261203 (s47.happen.HumorLate): the humorous ones only in week one and after night 30; never drawn on nights 8 to 30
 {
  bool bRule=true;
  for(int32 Night=1;Night<=45;++Night)bRule&=S47HumorLate::AllowedWith(true,Night)==(Night<=7||Night>30)&&S47HumorLate::AllowedWith(false,Night);
  const bool bHumorOn=S47HumorLate::On();
  int32 InMonth=0,Outside=0;
  for(int32 HumorSeed=1;HumorSeed<=60;++HumorSeed)for(int32 Night=1;Night<=40;++Night)
  {
   TMap<FString,double> HumorPlan;
   DrawPlain(nullptr,HumorSeed,Night,false,false,HumorPlan);
   if(!HumorPlan.Contains(TEXT("humor")))continue;
   if(Night>=8&&Night<=30)++InMonth;else ++Outside;
  }
  Check(bRule&&(!bHumorOn||(InMonth==0&&Outside>0)),FString::Printf(TEXT("humour only in week one and after night 30 with s47.happen.HumorLate (%d drawn on nights 8-30, %d outside)"),InMonth,Outside));
 }
 OK&=S47RoadGlimpse::SelfTest(Lines);
 // SHADE-NEW-20261203: the hairy one's stand-in is the old shade's figure whatever s47.cryptid.NewShade says; the new one is the shade's only.
 Check(FCString::Strcmp(S47Hap::HairyStandIn,S47RoadGlimpse::OldShadePath)==0&&FCString::Strcmp(S47Hap::HairyStandIn,S47RoadGlimpse::NewShadePath)!=0,
  TEXT("the hairy one's stand-in keeps the old figure; the new Shadow Man is the shade's alone"));
 // The shade's part as Prop builds it for "shade" and "glimpse_shadow": the old figure painted near black, the new one unpainted (its own
 // charcoal material), both whole size at the prop's pivot.
 {
  const S47Hap::FPiece Old=S47Hap::ShadePiece(S47RoadGlimpse::OldShadePath),New=S47Hap::ShadePiece(S47RoadGlimpse::NewShadePath);
  Check(Old.Mesh==S47RoadGlimpse::OldShadePath&&Old.Colour==0x0c0c0eu&&New.Mesh==S47RoadGlimpse::NewShadePath&&New.Colour==0u&&Old.Glow==0&&New.Glow==0
   &&Old.Size==FVector(1)&&New.Size==FVector(1)&&!Old.bHit&&!New.bHit,
   TEXT("the shade's part: the old figure painted 0c0c0e, the new one in its own material, neither glowing"));
 }
 OK&=S47FigureRig::SelfTest(Lines); // (RIG-NORDIC-COSMIC-20261122: the Nordic's and the Cosmic one's clips by name, the turn, the gait, the fallback)
 OK&=FS47Grade::SelfTest(Lines); // SCEN-GRADE-20261122
 OK&=S47FigureLife::SelfTest(Lines); // FIGURE-LIFE-20261122: J to N given life by code (s47.scen.Life)
 OK&=FS47CattleGuard::SelfTest(Lines); // SCEN-CATTLEGUARD-20261121
 OK&=FS47Siege::SelfTest(Lines); // SCEN-SIEGE-20261122
 OK&=FS47Pump::SelfTest(Lines); // SCEN-PUMP-20261122
 OK&=FS47Cairn::SelfTest(Lines); // SCEN-CAIRN-20261121
 OK&=FS47SchoolYard::SelfTest(Lines); // SCEN-SCHOOLYARD-20261121
 OK&=FS47FarSigns::SelfTest(Lines); // M1-FARSIGNS-20261121
 OK&=FS47ShadowMan::SelfTest(Lines); // SCEN-SHADOWMAN-20261121
 OK&=FS47Haulroad::SelfTest(Lines); // SCEN-HAULROAD-20261122
 OK&=FS47Exposed::SelfTest(Lines); // SCEN-CE5-20261121
 OK&=FS47RedHill::SelfTest(Lines); // SCEN-REDHILL-20261122
 OK&=S47EarlyJN::SelfTest(Lines); // SCEN-JN-EARLY-20261122: J to N woven into weeks two to four (s47.scen.EarlyJN)
 OK&=S47Cryptid::SelfTest(Lines); // CRYPTID-QUIET-20261203: the cryptids' quiet, the photograph's one less, s47.cryptid.Arc
 // M7: the first big night's plan, its save and its words (S47BigNight.cpp).
 OK&=BigSelfTest(Lines);
 // D46-20261110 (D46-3): the first day's script (S47FirstDay.cpp).
 OK&=FirstDaySelfTest(Lines);
 // M1-FLOOR-20261112: the night's floor.
 OK&=FloorSelfTest(Lines);
 // UNEASE-20261114: URO.md's caps, gap and no repeat on the next night; NIGHT31-PLACES-20261114: the nine at their places.
 OK&=UneaseRulesSelfTest(Lines);
 OK&=PlaceSelfTest(Lines);
 OK&=ReachSelfTest(Lines); // M1-REACH-20261121 (S47M1Reach.cpp)
 OK&=S47ArcadeWakes::SelfTest(Lines); // ARCADE-WAKES-20261122
 OK&=S47WeekCurve::SelfTest(Lines); // WEEK-CURVE-20261122: the week-by-week rise (S47WeekCurve.h)
 // ANYWHERE-20261108: a landing is drawn from the shared place list to open ground out on the land, the same for the same seed and
 // night, at more than a few places over a month; and a call from out there (a landing called in, a driver stuck) reaches the player
 // only where it can be heard: the CB in the truck, or Dale on the walkie in hand. On foot without the walkie: not tonight.
 {
  FS47EventPlaces Catalogue(nullptr);
  double SaroX=0,SaroZ=0;S47OpenLand::RoadOf(TEXT("saro"),9,0,SaroX,SaroZ);
  const FVector2D Saro(SaroX,SaroZ);
  bool bFits=true,bSame=true,bLand=false;TSet<FString> Seen;FString Bad;
  for(const double K:{1.,.6,.3})for(int32 Seed:{47,1986,7})for(int32 Night=2;Night<=29;++Night)
  {
   const FS47PlaceNeed N=S47Hap::LandingNeed(K);
   const FS47PlacePick A=Catalogue.PickFor(N,Seed,Night,Saro,FVector2D::ZeroVector,0x4c454144u),B=Catalogue.PickFor(N,Seed,Night,Saro,FVector2D::ZeroVector,0x4c454144u);
   bSame&=A.Id==B.Id;
   const FS47EventPlace* P=Catalogue.Find(A.Id);
   const bool bOk=P&&P->HasAny(N.Any)&&!P->HasAny(N.Not)&&A.DistanceM>=N.MinM-1e-6&&A.DistanceM<=N.MaxM+1e-6;
   if(!bOk&&!Bad.Contains(A.Id))Bad+=(A.Id.IsEmpty()?FString(TEXT("(none)")):A.Id)+TEXT(" ");
   bFits&=bOk;
   if(P){Seen.Add(P->Id);bLand|=P->Region==TEXT("land");}
  }
  Check(bFits&&bSame&&bLand&&Seen.Num()>=4,FString::Printf(TEXT("ANYWHERE: a landing is drawn by the seed to open ground from the shared list, never town, SARO, indoors or where people live, the same twice, at %d places over a month %s"),Seen.Num(),*Bad));
  // The floor and the swap offer the stuck driver on foot only with Dale audible on the walkie; a landing under a roof likewise.
  {
   const uint32 Foot=S47Hap::NeedFoot,Roof=S47Hap::NeedIndoors,Walk=S47Hap::NeedWalkie;
   const TArray<FString> Bare=FloorOrder(Foot,false,47,5),Talk=FloorOrder(Foot|Walk,false,47,5),RoofTalk=FloorOrder(Roof|S47Hap::NeedSaro|Walk,false,47,5);
   Check(!Bare.Contains(TEXT("cb_stranded"))&&Talk.Contains(TEXT("cb_stranded"))&&RoofTalk.Contains(TEXT("cb_stranded"))&&!FloorOrder(Roof,false,47,5).Contains(TEXT("cb_stranded"))
    &&!(NeedMask(TEXT("landing"))&Roof)&&(NeedMask(TEXT("landing"))&Walk)&&!FloorOrder(Foot|Walk,true,47,5).Contains(TEXT("cb_stranded")),
    TEXT("ANYWHERE: on foot or under a roof the stuck driver is offered only with the bench on the walkie, never on a calm night; a landing under a roof only so"));
  }
  // Nothing goes on the map for a call until it is heard (CallMarks, after OnHeard): a landing's bearing wide and off the true line,
  // the same for the same roll; none at SARO with the night's pointing-out spent; a truck by being heard of; never twice, never one found.
  {
   FS47Happenings H(nullptr);H.Begin(nullptr);
   FSite L;L.Kind=TEXT("landing");L.Night=4;L.Serial=9;L.X=SaroX+600;L.Z=SaroZ-600;L.Az=S47Hap::Bearing(FS47Places::AzimuthOf(SaroX,SaroZ,L.X,L.Z));L.Spread=4;
   FSite T;T.Kind=TEXT("truck");T.Night=4;T.Serial=11;T.X=SaroX-900;T.Z=SaroZ+300;
   H.Sites={L,T};
   const auto Shown=[&H](int32& Sectors,int32& Pins){FS47MapView V;H.FillMap(V);Sectors=V.Sectors.Num();Pins=V.Pins.Num();};
   int32 Sec0=0,Pin0=0;Shown(Sec0,Pin0);
   const double TrueAz=FS47Places::AzimuthOf(SaroX,SaroZ,L.X,L.Z);
   FSite A=L,B=L,C=L,Mid=L,Spent=L,Found=L,Late=L,LateRig=T;Found.bFound=true;
   const bool bA=CallMarks(A,true,CallPins(true,false,false),Saro,.9f,CallSpread),bB=CallMarks(B,true,true,Saro,.9f,CallSpread),bC=CallMarks(C,true,true,Saro,.1f,CallSpread);
   const bool bMid=CallMarks(Mid,true,true,Saro,.5f,CallSpread);
   const bool bSpent=CallMarks(Spent,true,CallPins(true,true,false),Saro,.9f,CallSpread),bAgain=CallMarks(A,true,true,Saro,.2f,CallSpread),bFound=CallMarks(Found,true,true,Saro,.9f,CallSpread);
   const bool bLate=CallMarks(Late,false,true,Saro,.9f,CallSpread),bLateRig=CallMarks(LateRig,false,true,Saro,.9f,CallSpread);
   const auto OffOf=[TrueAz](const FSite& X){return FMath::Abs(FMath::Fmod(X.Az-TrueAz+540.,360.)-180.);};
   const double Off=OffOf(A),OffMid=OffOf(Mid);
   // Rounded to a whole degree (and a degree on past Story's number): within a degree and a half of the drawn offset.
   const bool bOffs=Off>=CallMinOff-1.5&&Off<=CallSpread*.5+1.5&&OffMid>=CallMinOff-1.5&&FMath::Abs(CallOffset(.5f,30))>=CallMinOff&&FMath::Abs(CallOffset(0.f,30))<=15&&FMath::Abs(CallOffset(1.f,30))<=15&&FMath::Abs(CallOffset(.5f,4))>=CallMinOff;
   H.Sites[0]=A;const bool bTruck=CallMarks(H.Sites[1],true,true,Saro,.5f,CallSpread)&&H.Sites[1].bHeard;
   int32 Sec1=0,Pin1=0;Shown(Sec1,Pin1);
   Check(Sec0==0&&Pin0==0&&bA&&A.bKnown&&A.bHeard&&A.Spread>=CallSpread&&A.Az==B.Az&&A.Az!=C.Az&&bMid&&bOffs&&!bSpent&&!Spent.bKnown&&Spent.bHeard&&!bAgain&&!bFound&&!Found.bHeard&&bTruck&&Sec1==1&&Pin1==1
    &&!bLate&&Late.bHeard&&!Late.bKnown&&!bLateRig&&LateRig.bDone,
    FString::Printf(TEXT("ANYWHERE: a call puts nothing on the map until heard; heard, a landing's bearing is wide (%.0f) and %.0f (at the middle roll %.0f) degrees off the true line by the seed; at SARO with the pointing-out spent only heard; a truck by being heard; heard after its night nothing on the map and the driver let go"),A.Spread,Off,OffMid));
  }
  {
   const double Offered=2*86400.+20*3600.;
   FS47Happenings H(nullptr);H.Begin(nullptr);
   FSite Ring;Ring.Kind=TEXT("landing");Ring.Place=TEXT("windmill");Ring.Title=TEXT("Baca windmill");
   Ring.Night=2;Ring.Serial=17;Ring.Az=32;Ring.Spread=10;Ring.Until=Offered+4*3600.;
   H.Sites.Add(Ring);
   FS47MapView Unheard;H.FillMap(Unheard);
   const bool bWaiting=!H.LandingRumorDue(Offered-1)&&H.LandingRumorDue(Offered)
    &&!H.LandingRumorDue(Offered+3*3600.)&&!H.Sites[0].bHeard&&Unheard.Sectors.IsEmpty();
   const uint32 OldGen=H.CallGen;
   FS47Happenings Back(nullptr);Back.Begin(S47J::Read(S47J::Write(H.Save())));
   Back.RumorHeard(17,OldGen,Offered);
   const bool bRetry=Back.LandingRumorDue(Offered)&&!Back.Sites[0].bHeard;
   Back.RumorHeard(17,Back.CallGen,Offered+60);
   FS47Happenings Heard(nullptr);Heard.Begin(S47J::Read(S47J::Write(Back.Save())));
   FS47MapView Map;Heard.FillMap(Map);
   const bool bDelivered=!Heard.LandingRumorDue(Offered)&&Heard.LandingRumorLead(Offered)==Ring.Title
    &&Heard.Sites.Num()==1&&Heard.Sites[0].bHeard&&Map.Sectors.Num()==1&&Map.Sectors[0].Az==Ring.Az&&Map.Pins.IsEmpty();
   Check(bWaiting&&bRetry&&bDelivered,TEXT("FREEFORM NIGHT 3: rumor leaves the map empty until delivered, retries after Continue, then saves the same bearing"));
  }
  // TOM-BURST-20261117: what the burst's toast calls «on your map» is a red circle round its place, framed when the sheet opens, from the
  // burst until the noon after, ticked once its mark is found; never before the burst, gone at noon.
  {
   const double At=86400.+4*60.,Tx=SaroX-130,Tz=SaroZ+950;
   S47FieldMap::FSlipCircle C,Before,Noon,Done,Off;
   const bool bC=S47HapBurstCircle(SaroX,SaroZ,Tx,Tz,1,At,At+60,false,C),bBefore=S47HapBurstCircle(SaroX,SaroZ,Tx,Tz,1,At,At-1,false,Before);
   const bool bNoon=S47HapBurstCircle(SaroX,SaroZ,Tx,Tz,1,At,BurstNoon(At),false,Noon),bDone=S47HapBurstCircle(SaroX,SaroZ,Tx,Tz,1,At,BurstNoon(At)-1,true,Done,BurstNoon(At)-3600.);
   const bool bOff=S47HapBurstCircle(SaroX,SaroZ,std::numeric_limits<double>::quiet_NaN(),Tz,1,At,At+60,false,Off);
   const double In=FVector2D::Distance(FVector2D(C.X,C.Z),FVector2D(Tx,Tz));
   FS47MapView V;if(bC)S47FieldMap::AddSlipCircle(V,C);
   const TArray<S47FieldMap::FSlipCircle> Back=S47FieldMap::SlipCircles(V);
   Check(bC&&!bBefore&&!bNoon&&bDone&&Done.bChecked&&!C.bChecked&&!bOff&&C.R>0&&In>1&&In<C.R*.5&&C.Label==TEXT("Night 1 array, 00:04")&&S47FieldMap::IsBurstCircle(C)&&C.Where.EndsWith(TEXT("of SARO"))
    &&Back.Num()==1&&Back[0].Label==C.Label&&FMath::IsNearlyEqual(Back[0].R,C.R),
    FString::Printf(TEXT("TOM-BURST: the burst's «on your map» is a red circle round its place (%.0f m in, %s), until the noon after, ticked once found"),In,*C.Where));
  }
  // MAP-DONE-CIRCLES-20261124: a burst's mark found after 08:00 stays a grey ring past the noon to the next 08:00, then none; one found
  // in the night goes at that morning's 08:00; with no time kept, from the burst's own; not found, gone at the noon as before
  if(S47FieldMap::DoneCirclesOn())
  {
   const double At=86400.+23*3600.+60.,Tx=SaroX-130,Tz=SaroZ+950,Found=2*86400.+10*3600.,Next=3*86400.+8*3600.;
   S47FieldMap::FSlipCircle G;
   const bool bLate=S47HapBurstCircle(SaroX,SaroZ,Tx,Tz,1,At,2*86400.+14*3600.,true,G,Found)&&G.bChecked&&S47HapBurstCircle(SaroX,SaroZ,Tx,Tz,1,At,Next-1,true,G,Found)
    &&!S47HapBurstCircle(SaroX,SaroZ,Tx,Tz,1,At,Next,true,G,Found);
   const bool bNight=S47HapBurstCircle(SaroX,SaroZ,Tx,Tz,1,At,2*86400.+7*3600.,true,G,2*86400.+3600.)&&!S47HapBurstCircle(SaroX,SaroZ,Tx,Tz,1,At,2*86400.+8*3600.,true,G,2*86400.+3600.)
    &&!S47HapBurstCircle(SaroX,SaroZ,Tx,Tz,1,At,2*86400.+9*3600.,true,G);
   const bool bRed=S47HapBurstCircle(SaroX,SaroZ,Tx,Tz,1,At,2*86400.+11*3600.,false,G)&&!G.bChecked&&!S47HapBurstCircle(SaroX,SaroZ,Tx,Tz,1,At,2*86400.+12*3600.,false,G);
   FS47Happenings Keep(nullptr);Keep.Begin(nullptr);FSite B;B.Kind=TEXT("burst");B.Night=1;Keep.Sites.Add(B);Keep.BurstMarkFound(1,Found);Keep.BurstMarkFound(1,Found+60);
   const bool bKept=Keep.Sites.Last().MarkAt==Found;
   Check(bLate&&bNight&&bRed&&bKept,TEXT("MAP-DONE-CIRCLES: a burst circle found after 08:00 stays grey to the next 08:00, one found in the night goes at its 08:00, unfound red until noon; the found time kept once"));
  }
  // Through the call itself: the site is on the list before the call goes, so a call heard at once (Dale free: Report delivers at
  // once) finds it; a call from an earlier session is let go; a driver whose call never came is let go and does not hold the next.
  {
   FS47Happenings H(nullptr);H.Begin(nullptr);
   FSite T;T.Kind=TEXT("truck");T.Night=0;T.Serial=21;
   H.PostCall(MoveTemp(T),[](TFunction<void()> Heard){if(Heard)Heard();});
   const FSite* Got=H.SiteOf(TEXT("truck"));
   const bool bAtOnce=Got&&Got->Serial==21&&Got->bHeard&&!H.CallsDue.Contains(21);
   FSite U;U.Kind=TEXT("truck");U.Night=0;U.Serial=22;
   TFunction<void()> Kept;H.PostCall(MoveTemp(U),[&Kept](TFunction<void()> Heard){Kept=MoveTemp(Heard);});
   const bool bWaits=H.SiteOf(TEXT("truck"))&&!H.SiteOf(TEXT("truck"))->bHeard&&H.CallsDue.Contains(22);
   const TArray<FSite> Before=H.Sites;
   H.Begin(nullptr);H.Sites=Before; // a Continue: the same sites, a new session
   if(Kept)Kept();
   const bool bStale=!H.Sites.Last().bHeard;
   H.StepCalls();
   const bool bLetGo=H.Sites.Last().bDone&&!H.Sites[0].bDone;
   const double Due=5;FSite W;W.Kind=TEXT("truck");
   const bool bLapse=!CallLapsed(W,&Due,4)&&CallLapsed(W,&Due,6)&&CallLapsed(W,nullptr,0)&&!CallLapsed(H.Sites[0],nullptr,0);
   Check(bAtOnce&&bWaits&&bStale&&bLetGo&&bLapse,TEXT("ANYWHERE: a call heard at once finds its site and marks it; one still waiting marks nothing; one from an earlier session is let go; a driver never heard of is let go, a heard one kept"));
  }
 }
 // M1-MEASURE-20261113: the other systems' encounters in the summary, behind the fields the tour reads.
 {
  FS47Happenings H(nullptr);H.Tally.Night=4;H.Tally.NStarted=2;H.Tally.NNoticed=1;
  const FString Bare=H.SummaryText();
  Check(Bare.StartsWith(TEXT("S47: happenings night 4 summary: 2 started, 1 noticed, "))&&Bare.EndsWith(TEXT(", other noticed: 0, all noticed: 1")),TEXT("M1 measure: the summary keeps its first fields as they were; nothing from the others says 0, and the whole is the happenings' own"));
  H.OtherNoticed(TEXT("visit"),TEXT("farm"));H.OtherNoticed(TEXT("visit"),TEXT("farm"));H.OtherNoticed(TEXT("taken"),TEXT("the yard"));H.OtherNoticed(TEXT("visit"),TEXT("field"));H.OtherNoticed(TEXT(""),TEXT("x"));
  const FString Met=H.SummaryText();
  Check(Met.StartsWith(TEXT("S47: happenings night 4 summary: 2 started, 1 noticed, "))&&Met.EndsWith(TEXT(", other noticed: 3 (visit 2, taken 1), all noticed: 4"))&&H.Tally.NNoticed==1,
   FString::Printf(TEXT("M1 measure: each other encounter counts once a night by its key, by kind in the order met, and the happenings' own count is untouched (%s)"),*Met.Mid(Met.Find(TEXT("other noticed")))));
  H.CloseTally(5);
  Check(H.Tally.Night==5&&H.Tally.NOther==0&&H.Tally.Other.IsEmpty()&&H.Tally.OtherKeys.IsEmpty(),TEXT("M1 measure: a new night starts the others' count afresh"));
  H.OtherNoticed(TEXT("visit"),TEXT("farm"));
  FS47Happenings::TellOther(nullptr,TEXT("visit"),TEXT("farm"));
  Check(H.Tally.NOther==1,TEXT("M1 measure: the same place counts again on another night; told without a game, nothing is counted"));
 }
 // M1-WHEREIAM-20261122: a refusal for the place is told from one for the rhythm, the hour or the day; the redraw picks what fits where
 // the player is (not what was refused, not what is already planned), and gives nothing when nothing fits.
 {
  const uint32 Desk=S47Hap::NeedIndoors|S47Hap::NeedSaro;
  const TArray<FString> Order={TEXT("car_dies"),TEXT("eyes_window"),TEXT("dish_lights"),TEXT("horizon_figure")};
  TSet<FString> None,Skip;Skip.Add(TEXT("eyes_window"));
  const FString AtDesk=PickRedraw(Order,Desk,None),AtDesk2=PickRedraw(Order,Desk,Skip);
  Check(PlaceRefusal(TEXT("not driving"))&&PlaceRefusal(TEXT("not in the SARO building"))&&PlaceRefusal(TEXT("not at SARO with a view of the dishes"))&&PlaceRefusal(TEXT("not outside"))
   &&!PlaceRefusal(TEXT("the rhythm says not now"))&&!PlaceRefusal(TEXT("too_early_day"))&&!PlaceRefusal(TEXT("not the script's hours"))&&!PlaceRefusal(TEXT("the planned mission holds its place tonight")),
   TEXT("M1-WHEREIAM: only refusals about where the player is are redrawn; the rhythm, the hour and the day stand"));
  Check(!AtDesk.IsEmpty()&&(NeedMask(AtDesk)&Desk)&&!IsDanger(AtDesk)&&AtDesk2!=AtDesk&&(AtDesk2.IsEmpty()||(NeedMask(AtDesk2)&Desk))&&PickRedraw(Order,0,None).IsEmpty(),
   FString::Printf(TEXT("M1-WHEREIAM: at the desk the redraw gives something that can happen there (%s, then %s), skips what is taken, and nothing for nowhere"),*AtDesk,*AtDesk2));
 // M1-LULL-20261122: 75 game minutes, the night's hours only, two fills a night; at the desk something small can be had (unease heard indoors).
 {
  int32 AtDeskUnease=0;for(int32 I=0;I<25;++I)if(I!=2&&I!=19&&(FloorUneaseWhere(I)&Desk))++AtDeskUnease;
  Check(!LullDue(1.,25.,0)&&!LullDue(26.2,25.,0)&&LullDue(26.25,25.,0)&&LullDue(29.4,26.,0)&&!LullDue(29.6,26.,0)&&!LullDue(19.5,19.,0)&&LullDue(20.25,19.,1)&&!LullDue(28.,20.,2)&&!LullDue(23.,-1.,0)&&!LullDue(24.,25.,0),
   TEXT("M1-LULL: due after 75 game minutes of nothing noticed, between 19:00 and 05:30, under two fills a night; not before, not past 05:30, not with no start counted"));
  Check(AtDeskUnease>=3&&LullMinutes==75.&&LullMax==2,FString::Printf(TEXT("M1-LULL: at the desk %d pieces of unease can be had (a printer line, a knock, the radio), at most two fills a night"),AtDeskUnease));
  FS47Happenings H(nullptr);H.LullNoticed();H.StepLull();
  Check(H.LullCount==0&&H.LullLastH<0&&H.LullNight==0,TEXT("M1-LULL: without a game nothing is noticed and nothing is filled; Begin has the state clean"));
 }
 // TAPE-LULL-20261124 (T16-17 (15)): the tape's fill. Due after 12 minutes of tape with nothing noticed, counted from the later of the
 // recording's start and the last notice; once a night, one over the lull's most; only on tonight's draw; not on night 1, not without a
 // recording, not outside 19:00-05:30; the chance rises by the week and never falls.
 {
  const bool bDue=TapeLullDue(5,22.25,21.,22.,0,2,0,.1f)&&TapeLullDue(5,27.,20.,26.7,2,2,0,.1f);           // 15 min into the tape; and after the lull's two
  const bool bWait=!TapeLullDue(5,22.15,21.,22.,0,2,0,.1f)&&!TapeLullDue(5,22.25,22.1,22.,0,2,0,.1f);      // 9 min of tape; a notice 9 min ago
  const bool bOnce=!TapeLullDue(5,22.25,21.,22.,0,2,1,.1f)&&!TapeLullDue(5,22.25,21.,22.,3,2,0,.1f);        // the night's one spent; already one over
  const bool bGate=!TapeLullDue(1,22.25,21.,22.,0,2,0,0.f)&&!TapeLullDue(5,22.25,21.,-1.,0,2,0,.1f)&&!TapeLullDue(5,29.6,26.,29.,0,2,0,.1f)
   &&!TapeLullDue(5,18.9,18.,18.5,0,2,0,.1f)&&!TapeLullDue(5,22.25,21.,22.,0,2,0,.5f)&&TapeLullDue(9,22.25,21.,22.,0,2,0,.5f);
  bool bRise=TapeLullChance(1)==0.f;float Prev=0.f;
  for(int32 N=1;N<=31;++N){const float C=TapeLullChance(N);bRise&=C>=Prev&&C<1.f;Prev=C;}
  bRise&=TapeLullChance(2)==.5f&&TapeLullChance(8)==.7f&&TapeLullChance(15)==.85f;
  // over 30 nights of a few seeds, the draw lets the tape's fill in on most nights from week 2, about half in week 1
  int32 W1=0,W2=0,N1=0,N2=0;
  for(const int32 Seed:{0,1,47,-1,12345})for(int32 N=2;N<=14;++N){const bool bIn=FS47NightRhythm::Roll(Seed,N,SaltTapeLull)<TapeLullChance(N);if(N<8){++N1;W1+=bIn;}else{++N2;W2+=bIn;}}
  const bool bDraw=W1>0&&W1<N1&&W2*N1>W1*N2;
  FS47Happenings H(nullptr);H.StepLull();
  const bool bClean=H.TapeLullDone==0&&H.TapeFromH<0&&H.TapeLullNight==0;
  // review: the tape's unease is heard only; every heard piece can be had somewhere, the shadow under the door, the lamps and the birds not
  bool bHeard=!UneaseHeard(13)&&!UneaseHeard(22)&&!UneaseHeard(24)&&!UneaseHeard(2)&&!UneaseHeard(19)&&!UneaseHeard(-1)&&!UneaseHeard(UneaseCount());
  for(int32 I=0;I<UneaseCount();++I)if(UneaseHeard(I))bHeard&=FloorUneaseFits(I);
  Check(bHeard&&bDue&&bWait&&bOnce&&bGate&&bRise&&bDraw&&bClean&&TapeLullMinutes==12.&&TapeLullMost==1,
   FString::Printf(TEXT("TAPE-LULL: a fill after 12 min of tape with nothing noticed (from the take's own start), heard unease only, once a night, one over the lull's most, on night 2+ in 19:00-05:30 only; the draw %d/%d in week 1, %d/%d in week 2; nothing without a game"),W1,N1,W2,N2));
 }
 }
 // LOOP-R10A (1): a desk-stayer on a seeded slot night. The lead is drawn as PlanTonight draws it (DangerLead, BigLead) and the night
 // stepped a minute at a time indoors at SARO through StepLeadIndoors itself: the crickets stop at -1.1 h, the fence taps at -0.55 h,
 // each at its own hour, never the hour late the old swap took (StaleAt). Halfway, a Continue (saved, loaded, the plan drawn again):
 // what was heard is not heard again (LastDays), what was still to come still comes.
 {
  const uint32 Desk=S47Hap::NeedIndoors|S47Hap::NeedSaro;
  int32 Nights=0,Right=0,Replayed=0;double Worst=0;FString Seen;
  const auto Walk=[&](double Slot,int32 Night,bool bBig)
  {
   const auto Draw=[&](FS47Happenings& Into){Into.Plan.Reset();Into.Leads.Reset();if(bBig){BigLead(Into.Plan,Slot);Into.Leads.Add(TEXT("dogs_hush"));Into.Leads.Add(TEXT("animals_flee"));}else DangerLead(Into.Plan,Into.Leads,Slot,Night);};
   TUniquePtr<FS47Happenings> Hp=MakeUnique<FS47Happenings>(nullptr);Hp->Begin(nullptr);Draw(*Hp);
   TMap<FString,double> Swapped;TMap<FString,FString> Alt;bool bLoaded=false;
   for(double H=19.;H<29.5;H+=1./60.)
   {
    FString Got,Lead;
    if(Hp->StepLeadIndoors(H,Desk,Night,Night,&Got,&Lead))
    {
     if(Swapped.Contains(Lead))++Replayed;
     Swapped.Add(Lead,H-Slot);Alt.Add(Lead,Got);
    }
    if(!bLoaded&&Swapped.Contains(TEXT("dogs_hush"))&&H-Slot>-.9)
    {
     bLoaded=true;
     TUniquePtr<FS47Happenings> Back=MakeUnique<FS47Happenings>(nullptr);Back->Begin(S47J::Read(S47J::Write(Hp->Save())));Draw(*Back);
     Hp=MoveTemp(Back);
    }
   }
   const double Dogs=Swapped.FindRef(TEXT("dogs_hush")),Animals=Swapped.FindRef(TEXT("animals_flee"));
   Worst=FMath::Max(Worst,FMath::Max(FMath::Abs(Dogs+BigDogsLead),FMath::Abs(Animals+BigAnimalsLead)));
   if(Seen.IsEmpty())Seen=FString::Printf(TEXT("%s at %+.2f h, %s at %+.2f h"),*Alt.FindRef(TEXT("dogs_hush")),Dogs,*Alt.FindRef(TEXT("animals_flee")),Animals);
   return bLoaded&&Swapped.Num()==2&&Alt.FindRef(TEXT("dogs_hush"))==TEXT("night_hush")&&Alt.FindRef(TEXT("animals_flee"))==TEXT("fence_tap")&&FMath::Abs(Dogs+BigDogsLead)<1.5/60.&&FMath::Abs(Animals+BigAnimalsLead)<1.5/60.;
  };
  for(int32 Seed=1;Seed<=50;++Seed)for(int32 Night=4;Night<=7;++Night)
  {
   const double Slot=FS47Rhythm::DangerSlotHour(Seed,Night,1.f,FS47NightRhythm::StartHour(Seed,Night),false);
   if(Slot<=0)continue;
   ++Nights;Right+=Walk(Slot,Night,false)?1:0;
  }
  ++Nights;Right+=Walk(26.5,3,true)?1:0;
  const bool bOut=LeadIndoorAlt(TEXT("dogs_hush"),24.,24.,S47Hap::NeedFoot)==nullptr&&LeadIndoorAlt(TEXT("animals_flee"),23.,24.,Desk)==nullptr&&LeadIndoorAlt(TEXT("animals_flee"),25.,24.,Desk)==nullptr
   &&FCString::Strcmp(LeadIndoorAlt(TEXT("animals_flee"),24.,24.,S47Hap::NeedIndoors),TEXT("roof_tick"))==0&&S47SmallHints::Is(TEXT("night_hush"))&&S47SmallHints::Is(TEXT("fence_tap"));
  Check(Right==Nights&&Replayed==0&&Nights>150&&bOut,FString::Printf(TEXT("LOOP-R10A: at the desk on %d of %d seeded slot nights (and the big night) the lead is heard at its own hour: %s (worst %.1f min off), a Continue between the two replays nothing (%d); out on foot the dogs themselves, before its hour nothing, an hour on the old swap"),Right,Nights,*Seen,Worst*60.,Replayed));
  {
  // DARK-OUT-20261117: with an outdoor shape planned at the county's slot hour, the dogs, the animals and the cues come before it, every seed.
  int32 DarkNights=0,DarkBefore=0;
  for(int32 DarkSeed=1;DarkSeed<=200;++DarkSeed)for(int32 DarkNight=2;DarkNight<=28;++DarkNight)
  {
   const double DarkStart=FS47NightRhythm::StartHour(DarkSeed,DarkNight);
   const double SlotSaro=FS47Rhythm::DangerSlotHour(DarkSeed,DarkNight,1.f,DarkStart,false),SlotOut=FS47Rhythm::DangerSlotHour(DarkSeed,DarkNight,1.f,S47NightTiers::AwayStartHour(DarkStart,DarkNight)-24.,false);
   if(SlotSaro<=0)continue;
   ++DarkNights;
   const double LeadTo=LeadHour(SlotSaro,SlotOut,true);
   TMap<FString,double> LeadPlan;TSet<FString> LeadSet;DangerLead(LeadPlan,LeadSet,LeadTo,DarkNight);
   const double DogsAt=LeadPlan.FindRef(TEXT("dogs_hush")),CueAt=LeadTo-20./60.;
   DarkBefore+=SlotOut>0&&DogsAt<SlotOut&&CueAt<SlotOut&&LeadTo<=SlotSaro&&(DarkNight<4||LeadPlan.FindRef(TEXT("animals_flee"))<SlotOut)&&LeadHour(SlotSaro,SlotOut,false)==SlotSaro?1:0;
  }
  Check(DarkNights>2000&&DarkBefore==DarkNights,FString::Printf(TEXT("DARK-OUT: the build-up comes before the outdoor shape at the county's hour on %d of %d seeded slot nights (the indoor slot alone keeps its own)"),DarkBefore,DarkNights));
  }
  {
  // LOOP-R13A (3): the build-up follows the player. Drawn at the slot's SARO hour; out in the county with an outdoor shape planned it
  // moves to the county's sooner hour (dogs, animals, the cues), and back for what is still ahead when the player comes in again.
  const double Saro=26.5,Out=24.6;
  TMap<FString,double> P;TSet<FString> L;DangerLead(P,L,Saro,5);
  TArray<FCue> C;{FCue Far;Far.Hour=Saro-.5;Far.Before=.5;C.Add(Far);FCue Free;Free.Hour=25.;C.Add(Free);}
  const bool bWhere=LeadWhere(Saro,Out,false)==Saro&&LeadWhere(Saro,Out,true)==Out&&LeadWhere(Saro,-1,true)==Saro&&LeadWhere(Saro,27.,true)==Saro;
  MoveLeads(P,L,C,23.,LeadWhere(Saro,Out,true));
  const bool bMovedOut=FMath::IsNearlyEqual(P.FindRef(TEXT("dogs_hush")),Out-BigDogsLead)&&FMath::IsNearlyEqual(P.FindRef(TEXT("animals_flee")),Out-BigAnimalsLead)
   &&FMath::IsNearlyEqual(C[0].Hour,Out-.5)&&FMath::IsNearlyEqual(C[1].Hour,25.);
  MoveLeads(P,L,C,23.8,LeadWhere(Saro,Out,false));
  const bool bBack=FMath::IsNearlyEqual(P.FindRef(TEXT("dogs_hush")),Out-BigDogsLead)&&FMath::IsNearlyEqual(P.FindRef(TEXT("animals_flee")),Saro-BigAnimalsLead)&&FMath::IsNearlyEqual(C.Last().Hour,Saro-.5);
  TMap<FString,double> Late;TSet<FString> LateL;DangerLead(Late,LateL,Saro,5);MoveLeads(Late,LateL,C,24.3,Out);
  const bool bNow=FMath::IsNearlyEqual(Late.FindRef(TEXT("dogs_hush")),24.3)&&FMath::IsNearlyEqual(Late.FindRef(TEXT("animals_flee")),24.3);
  Check(bWhere&&bMovedOut&&bBack&&bNow,FString::Printf(TEXT("LOOP-R13A: the leads follow the player: at the desk the slot's SARO hour, out there the county's (dogs %.2f, animals %.2f), back in what is still ahead goes back, what has come stays, late out it comes at once (%d%d%d%d)"),
   Out-BigDogsLead,Out-BigAnimalsLead,int32(bWhere),int32(bMovedOut),int32(bBack),int32(bNow)));
  }
  {
  // LOOP-R13A (10): the barn's own roof does not end its visit; before SARO's full hour the light stops at its door, nothing taken.
  const bool bBarn=FS47FarmSite::RoofEnds(.25,3,true,false,false)&&!FS47FarmSite::RoofEnds(.25,3,true,false,true)&&!FS47FarmSite::RoofEnds(2.5,3,true,false,false)
   &&FS47FarmSite::BarnStopsTake(.25,3,true)&&!FS47FarmSite::BarnStopsTake(2.5,3,true)&&!FS47FarmSite::BarnStopsTake(.25,3,false)&&!FS47FarmSite::BarnStopsTake(1.5,22,true);
  Check(bBarn,TEXT("LOOP-R13A: under the barn's own roof the visit goes on; any other roof before two ends it; a take in the barn waits for SARO's full hour (01:00 in week four), until then the visit ends at its door"));
  // LOOP-R13A (11): week one's owed slot out on foot: the field draw waits for its county hour, then comes; never when taken, indoors or held.
  const bool bOwe=FS47FarmSite::OwedField(24.5,24.8,true,false,true,false)==1&&FS47FarmSite::OwedField(25.,24.8,true,false,true,false)==2
   &&FS47FarmSite::OwedField(25.,24.8,true,true,true,false)==0&&FS47FarmSite::OwedField(25.,24.8,true,false,false,false)==0&&FS47FarmSite::OwedField(25.,24.8,true,false,true,true)==0
   &&FS47FarmSite::OwedField(25.,24.8,false,false,true,false)==0&&FS47FarmSite::OwedField(25.,-1,true,false,true,false)==0&&FS47FarmSite::OwedField(29.2,24.8,true,false,true,false)==0
   &&FS47FarmSite::OwedTakesSlot(1)&&FS47FarmSite::OwedTakesSlot(2)&&!FS47FarmSite::OwedTakesSlot(0)
   &&FS47FreeformSession::AwayCacheFresh(10.1,10.,true,true,.5)&&!FS47FreeformSession::AwayCacheFresh(10.3,10.,true,true,.5)&&!FS47FreeformSession::AwayCacheFresh(10.1,10.,false,true,.5)
   &&!FS47FreeformSession::AwayCacheFresh(10.1,10.,true,false,.5)&&!FS47FreeformSession::AwayCacheFresh(10.1,10.,true,true,3.)&&!FS47FreeformSession::AwayCacheFresh(10.1,-1,true,true,0.);
  int32 Owed=0,OwedEarly=0,SaroEarly=0;
  for(int32 OweSeed=1;OweSeed<=200;++OweSeed)for(int32 OweNight:{6,7})
  {
   const double Start=FS47NightRhythm::StartHour(OweSeed,OweNight);
   const double Here=FS47Rhythm::DangerSlotHour(OweSeed,OweNight,0.f,Start,false,1.f),Out=FS47Rhythm::DangerSlotHour(OweSeed,OweNight,0.f,S47NightTiers::AwayStartHour(Start,OweNight)-24.,false,1.f,FMath::Min(26.,S47NightTiers::AwayFullHour(OweNight)));
   if(Here<=0||Out<=0)continue;
   ++Owed;OwedEarly+=Out>=S47NightTiers::AwayFullHour(OweNight)-1e-9&&Out<26.?1:0;SaroEarly+=Here<26.?1:0;
  }
  Check(bOwe&&Owed==400&&OwedEarly>0&&SaroEarly==0,FString::Printf(TEXT("LOOP-R13A: the owed danger out on foot waits for its county hour and comes then (%d of %d owed slots before two out there, never before midnight; at SARO none before two)"),OwedEarly,Owed));
  }
 }
 {
  FS47Happenings SH(nullptr);SH.Begin(nullptr);
  FString WhyPlay,WhyMiss;
  const bool bNoPlay=SH.DevSpinePlayLead(WhyPlay);
  const bool bNoMiss=SH.DevSpineTriggerMiss(WhyMiss);
  Check(SH.SpineStatusLine()==TEXT("SPINE     no active session")&&!bNoPlay&&!bNoMiss&&!WhyPlay.IsEmpty()&&!WhyMiss.IsEmpty(),
   TEXT("SPINE: SpineStatusLine and DevSpine helpers handle inactive session cleanly"));
 }
 return OK;
}
