#include "S47LoopLedger.h"
#include "HAL/IConsoleManager.h"
#include "S47ArrayWear.h"
#include "S47Attention.h"
#include "S47Dossier.h"
#include "S47Freeform.h"
#include "S47NightTiers.h"

// LOOP-LEDGER-20261120: see S47LoopLedger.h. The words and the numbers here; the hooks where the costs and pays already are.
// (Not the Caliche Ledger, the town's paper: S47Ledger.)
namespace S47LoopLedgerLocal
{
 TAutoConsoleVariable<int32> CVarLoopLedger(TEXT("s47.loop.Ledger"),1,TEXT("LOOP-LEDGER-20261120: the player sees what things cost and earned (darkroom, truck wear, one pay slip, the night card's choice, careful takes, hot frames). 1 on, 0 as before."));
 TAutoConsoleVariable<int32> CVarLookedBackOnce(TEXT("s47.loop.LookedBackOnce"),1,TEXT("LOOP-ATTN-20261124 (proof30: 'THEY LOOKED BACK' came as new on ten nights): the full notebook line once a game (from night 2), later warnings the burst and flicker and at most one short line a week. 0 = the full line every warning night."));
 TAutoConsoleVariable<int32> CVarArrayPulls(TEXT("s47.loop.ArrayPulls"),1,TEXT("LOOP-ARRAYPULLS-20261124: a take that leaned toward a branch that is out names that branch's fault and parts on its packet, a careful take rings the nearest place on that line with a question mark when none is found there, and the branch-out toast and the slow-receiver thought come once a week. 1 on, 0 as before."));
 FString PartWords(const FString& Item,int32 Count)
 {
  const TCHAR* One=Item==TEXT("fuse")?TEXT("fuse"):Item==TEXT("relay")?TEXT("relay"):Item==TEXT("splice_kit")?TEXT("splice kit"):Item==TEXT("drive_motor")?TEXT("drive motor"):nullptr;
  if(!One)return FString();
  return FString::Printf(TEXT("%d %s%s"),FMath::Max(1,Count),One,Count>1?TEXT("s"):TEXT(""));
 }
 uint32 Mix(uint32 V){V^=V>>16;V*=0x7feb352du;V^=V>>15;V*=0x846ca68bu;return V^(V>>16);}
 FString CareWho(bool bHandFix,bool bTight)
 {
  return bHandFix&&bTight?FString(TEXT("HAND FIX / MARKS TIGHT")):bHandFix?FString(TEXT("HAND FIX")):bTight?FString(TEXT("MARKS TIGHT")):FString();
 }
}
static_assert(S47LoopLedger::HotAt==FS47Attention::WarnAt,"the hot frame starts with the first warning");

bool S47LoopLedger::On(){return S47LoopLedgerLocal::CVarLoopLedger.GetValueOnAnyThread()!=0;}

FString S47LoopLedger::DarkroomCounterNote()
{
 return FString::Printf(TEXT("Film here, and developing: exposed film goes to the lab in Socorro on the afternoon bus, the prints back here at noon the next day, $3 a roll and nothing more. SARO's own darkroom is quicker, but its chemicals go on the weekly sheet: $%d a print, at most $%d a week."),
  int32(FS47FreeformSession::FilmPerPrint),int32(FS47FreeformSession::FilmCap));
}
FString S47LoopLedger::ChemicalsLine(int32 PrintsThisWeek)
{
 const int32 Per=FS47FreeformSession::FilmPerPrint,Cap=FS47FreeformSession::FilmCap,N=FMath::Max(1,PrintsThisWeek);
 if((N-1)*Per>=Cap)return FString::Printf(TEXT("CHEMICALS / This week's are already at the $%d most: this print adds nothing to the weekly sheet."),Cap);
 return FString::Printf(TEXT("CHEMICALS / -$%d on the weekly sheet. This week %d %s, $%d of the $%d most."),Per,N,N==1?TEXT("print"):TEXT("prints"),FMath::Min(Cap,N*Per),Cap);
}
int32 S47LoopLedger::TripWear(double WeekKm,double TripKm)
{
 if(!FMath::IsFinite(WeekKm)||!FMath::IsFinite(TripKm)||TripKm<=0)return 0;
 return FMath::Max(0,FS47FreeformSession::WearFor(WeekKm)-FS47FreeformSession::WearFor(FMath::Max(0.,WeekKm-TripKm)));
}
FString S47LoopLedger::KmWords(double Km)
{
 int32 N=FMath::IsFinite(Km)?FMath::Max(0,int32(FMath::RoundToDouble(FMath::Min(Km,1e6)))):0;
 if(FString::FromInt(N).Contains(TEXT("47")))--N; // (the station's number is never printed by chance)
 return FString::FromInt(N);
}
FString S47LoopLedger::TripLine(double TripKm,double WeekKm)
{
 const int32 Cap=FS47FreeformSession::WearCap,Week=FS47FreeformSession::WearFor(WeekKm),Trip=TripWear(WeekKm,TripKm);
 const FString Tail=Week>=Cap?FString::Printf(TEXT("The week's wear is at the $%d most: more driving costs nothing until the sheet."),Cap)
  :FString::Printf(TEXT("Week so far %s km, $%d of the $%d most."),*KmWords(WeekKm),Week,Cap);
 return FString::Printf(TEXT("TRUCK / %s km this trip: tires, oil and wear $%d on the weekly sheet. %s"),*KmWords(TripKm),Trip,*Tail);
}
FString S47LoopLedger::WearSoFarLine(double WeekKm)
{
 return FString::Printf(TEXT("Truck wear so far this week: %s km, $%d on the weekly sheet (at most $%d)."),*KmWords(WeekKm),FS47FreeformSession::WearFor(WeekKm),int32(FS47FreeformSession::WearCap));
}
FString S47LoopLedger::SlipText(const FString& Title,const TArray<FString>& Parts,int32 Paid,int32 Held,const FString& Tail,const TCHAR* Where)
{
 FString T=FString::Printf(TEXT("%s PAY SLIP / %s / PAID $%d"),Where,*Title,FMath::Max(0,Paid));
 for(const FString& L:Parts)if(!L.IsEmpty())T+=TEXT(" / ")+L;
 if(Held>0)T+=FString::Printf(TEXT(" / $%d of it held against credit first"),Held);
 if(!Tail.IsEmpty())T+=TEXT(" / ")+Tail;
 return T;
}
FString S47LoopLedger::PulsarControl()
{
 // LOOP-SIMPLE-20261124 (s47.loop.DeckDecides): the station keeps the take by itself; the reel deck decides
 if(FS47FreeformSession::DeckDecides())return TEXT("Pulsar timing against the 1.18791 s reference. A routine take goes straight to OPS. If the receiver says ANOMALY DETECTED: the take is kept by itself; at the reel deck mark the extra ticks and press RETAIN.");
 return TEXT("Pulsar timing against the 1.18791 s reference. A routine take goes straight to OPS. If the receiver says ANOMALY DETECTED: RETAIN TAKE on the RECORD tab, then mark the extra ticks at the reel deck.");
}
FString S47LoopLedger::ReferenceControl()
{
 if(FS47FreeformSession::DeckDecides())return TEXT("A routine take goes straight to OPS. If the receiver says ANOMALY DETECTED: the take and its reference are kept by themselves; compare them at the reel deck, mark what differs and press RETAIN."); // LOOP-SIMPLE-20261124
 return TEXT("A routine take goes straight to OPS. If the receiver says ANOMALY DETECTED: RETAIN TAKE on the RECORD tab (the original is kept), then compare it with the station reference at the reel deck and mark what differs.");
}
FString S47LoopLedger::NightCardLine(int32 Source,int32 Day)
{
 if(Source==3)return FString::Printf(TEXT("VIRGO A / $%d MORE THAN THE PLAIN RATE. A FAINT SOURCE: %sTHE NIGHT'S ODD TAKE LANDS ON THIS CARD MORE OFTEN. LONGER AT THE SCREEN: MORE TIRING."),VirgoPay,
  Day<VirgoFrom?*FString::Printf(TEXT("FROM NIGHT %d "),VirgoFrom):TEXT(""));
 if(Source==2)return TEXT("HYDROGEN DRIFT / THE PLAIN RATE. A QUIET SURVEY: THE NIGHT'S ODD TAKE SELDOM LANDS ON IT. NO EXTRA HOURS AT THE SCREEN.");
 return FString();
}
FString S47LoopLedger::NightCardButton(bool bVirgo)
{
 return bVirgo?FString::Printf(TEXT("Third job: Virgo A (+$%d, odder takes, more tiring)"),VirgoPay):FString(TEXT("Third job: hydrogen drift (plain rate, quiet)"));
}
int32 S47LoopLedger::VirgoPayFor(int32 Slot,int32 Source,int32 CaseTest){return On()&&Slot==2&&Source==3&&CaseTest<0?VirgoPay:0;}
double S47LoopLedger::VirgoHoursFor(int32 Slot,int32 Source,int32 CaseTest){return On()&&Slot==2&&Source==3&&CaseTest<0?VirgoDeskHours:0.;}
int32 S47LoopLedger::VirgoCarrier(int32 Seed,int32 Day,int32 Base)
{
 if(Base==2)return 2;
 const uint32 V=S47LoopLedgerLocal::Mix(uint32(Seed)*0x9E3779B1u^S47LoopLedgerLocal::Mix(uint32(Day)+0x5649524fu));
 return (V&8u)?2:1;
}
FString S47LoopLedger::CareSection(bool bHandFix,bool bTight,const FString& PlaceTitle,bool bGuess)
{
 const FString Who=S47LoopLedgerLocal::CareWho(bHandFix,bTight);
 if(Who.IsEmpty())return FString();
 FString T=Who+TEXT("\nNO BEARING COULD BE FIXED TONIGHT, BUT THE CAREFUL WORK IS ON FILE.");
 T+=PlaceTitle.IsEmpty()?FString(TEXT("\nTHERE IS NO PLACE ON YOUR MAP TO RING YET."))
  :bGuess?FString::Printf(TEXT("\nTHE PLOTTER PENCILLED A RING AND A QUESTION MARK ROUND %s, THE NEAREST PLACE OF THE LAND TO THE LINE THIS TAKE LEANED ON. NOBODY HAS LOOKED THERE YET. GO BEFORE NOON."),*PlaceTitle.ToUpper())
  :FString::Printf(TEXT("\nTHE PLOTTER PENCILLED A RING ROUND %s, THE NEAREST PLACE YOU HAVE FOUND TO WHERE THIS TAKE LEANED. LOOK THERE AGAIN BEFORE NOON."),*PlaceTitle.ToUpper());
 return T;
}
FString S47LoopLedger::CareToast(bool bHandFix,bool bTight,const FString& PlaceTitle,bool bGuess)
{
 const FString Who=S47LoopLedgerLocal::CareWho(bHandFix,bTight);
 if(Who.IsEmpty())return FString();
 return PlaceTitle.IsEmpty()?FString::Printf(TEXT("Packet collected. %s: no bearing tonight, but the careful work is on file."),*Who)
  :bGuess?FString::Printf(TEXT("Packet collected. %s: no bearing tonight, but a ring and a question mark are pencilled round %s on your map."),*Who,*PlaceTitle)
  :FString::Printf(TEXT("Packet collected. %s: no bearing tonight, but a ring is pencilled round %s on your map."),*Who,*PlaceTitle);
}
bool S47LoopLedger::ArrayPulls(){return S47LoopLedgerLocal::CVarArrayPulls.GetValueOnAnyThread()!=0;}
bool S47LoopLedger::WeekDue(bool bOn,int32 Night,int32 SaidWeek){return !bOn||WeekOf(Night)!=SaidWeek;}
bool S47LoopLedger::DeafToastDue(bool bOn,bool bNamed,int32 Night,int32 SaidWeek){return !(bOn&&bNamed)||WeekDue(true,Night,SaidWeek);}
FString S47LoopLedger::BranchFault(const FString& BranchId)
{
 const FS47ArrayWear::FBranch* B=FS47ArrayWear::Branch(BranchId);
 if(!B||!B->Title||!B->Fault||!*B->Fault)return FString();
 FString Fault=FString(B->Fault).TrimEnd();Fault.RemoveFromEnd(TEXT("."));
 if(Fault.Len()>1)Fault=Fault.Left(1).ToLower()+Fault.Mid(1);
 TArray<FString> Parts;for(const auto& Need:B->Needs){const FString P=S47LoopLedgerLocal::PartWords(Need.Item?FString(Need.Item):FString(),Need.Count);if(!P.IsEmpty())Parts.Add(P);}
 return FString(B->Title)+TEXT(": ")+Fault+(Parts.IsEmpty()?FString():TEXT("; parts ")+FString::Join(Parts,TEXT(", ")));
}
FString S47LoopLedger::DeafSection(const FString& BranchId,const FString& Sky)
{
 const FS47ArrayWear::FBranch* B=FS47ArrayWear::Branch(BranchId);const FString Fault=BranchFault(BranchId);
 if(!B||Fault.IsEmpty())return FString();
 FString T=FString::Printf(TEXT("NO BEARING / THE TAKE LEANED OFF TOWARD %s, AND NO ANTENNA THAT WAY IS WORKING.\n%s.\nARRAY (LEFT PC) / MAINTENANCE HAS THE WORK ORDER. MENDED, THE %s FIXES BEARINGS THAT WAY"),
  *(Sky.IsEmpty()?FString(TEXT("ITS SIDE OF THE SKY")):Sky.ToUpper()),*Fault.ToUpper(),B->Title);
 if(B->Gives&&*B->Gives)T+=TEXT(", AND GIVES ")+FString(B->Gives).ToUpper();
 return T+TEXT(".");
}
FString S47LoopLedger::DeafTail(const FString& BranchId)
{
 const FString Fault=BranchFault(BranchId);
 return Fault.IsEmpty()?FString():FString::Printf(TEXT(" NO BEARING / %s. MAINTENANCE has it; mended, it gives the bearing."),*Fault);
}
FString S47LoopLedger::CareRow(const FString& Where)
{
 return FString::Printf(TEXT("CAREFUL TAKE / A ring pencilled round a place you know, %s. Look again before noon."),*Where);
}
FString S47LoopLedger::LookedBackLine()
{
 return FString::Printf(TEXT("They looked back. Something out there has noticed the long looks and the photographs. From now on a frame of them is a hot frame: OPS pays $%d more for it, and it draws them closer."),HotFramePay);
}
FString S47LoopLedger::LookedBackToast()
{
 return FString::Printf(TEXT("NOTEBOOK / Pencilled: THEY LOOKED BACK. A frame of them now pays $%d more at OPS, and draws them closer."),HotFramePay);
}
bool S47LoopLedger::LookedBackOnce(){return S47LoopLedgerLocal::CVarLookedBackOnce.GetValueOnAnyThread()!=0;}
S47LoopLedger::ELookedBack S47LoopLedger::LookedBackSay(bool bOnce,int32 Night,bool bFullSaid,int32 SaidWeek)
{
 if(!bOnce)return ELookedBack::Full;
 if(Night<2)return ELookedBack::None;
 if(!bFullSaid)return ELookedBack::Full;
 const int32 W=S47NightTiers::WeekOf(Night);
 return W<2||SaidWeek>=W?ELookedBack::None:ELookedBack::Short;
}
FString S47LoopLedger::LookedBackShort(int32 Week)
{
 switch(Week)
 {
 case 2:return TEXT("They look longer now.");
 case 3:return TEXT("They look longer now, and from closer.");
 case 4:return TEXT("They do not look away any more.");
 default:return FString();
 }
}
FString S47LoopLedger::LookedBackShortToast(int32 Week)
{
 const FString L=LookedBackShort(Week);
 return L.IsEmpty()?FString():TEXT("THEY LOOKED BACK / ")+L;
}
int32 S47LoopLedger::LookedBackOldNight(const FString& Id)
{
 const FString Pre=FString(LookedBackKey())+TEXT("-");
 if(!Id.StartsWith(Pre))return 0;
 const FString Tail=Id.Mid(Pre.Len());
 return !Tail.IsEmpty()&&Tail.IsNumeric()&&!Tail.Contains(TEXT("."))&&!Tail.Contains(TEXT("-"))?FMath::Max(0,FCString::Atoi(*Tail)):0;
}
// HORROR-MORE-20261130: from HotAt above s47.horror.AttentionFloor's own part of tonight's floor (FS47Attention::LiveLift; 0 with it off)
bool S47LoopLedger::HotFrame(double Attention){return On()&&FMath::IsFinite(Attention)&&Attention>=HotAt+FS47Attention::LiveLift();}
FString S47LoopLedger::HotShutterTail(){return FString::Printf(TEXT(" HOT FRAME: they are watching. +$%d at OPS."),HotFramePay);}

bool S47LoopLedger::SelfTest(TArray<FString>& Lines)
{
 bool bOk=true;
 const auto Check=[&bOk,&Lines](bool bGood,const FString& Name){bOk&=bGood;Lines.Add(FString(bGood?TEXT("PASS "):TEXT("FAIL "))+TEXT("LOOP-LEDGER: ")+Name);};
 using FSession=FS47FreeformSession;
 const bool bOn=On();
 { // 1: the darkroom's words agree with the weekly sheet (WeekCosts: FilmPerPrint a print, FilmCap a week)
  const FString Note=DarkroomCounterNote();
  Check(Note.Contains(FString::Printf(TEXT("$%d a print, at most $%d a week"),int32(FSession::FilmPerPrint),int32(FSession::FilmCap)))&&!Note.Contains(TEXT("free"))&&Note.Contains(TEXT("$3 a roll and nothing more")),
   TEXT("the film counter says the darkroom's chemicals cost $2 a print, at most $10 a week, on the weekly sheet (it said free)"));
  Check(ChemicalsLine(1).Contains(TEXT("-$2 on the weekly sheet"))&&ChemicalsLine(3).Contains(TEXT("$6 of the $10"))&&ChemicalsLine(5).Contains(TEXT("$10 of the $10"))
   &&ChemicalsLine(6).Contains(TEXT("adds nothing"))&&ChemicalsLine(0)==ChemicalsLine(1)&&S47Dossier::LintWords({ChemicalsLine(1),ChemicalsLine(6),Note}).IsEmpty(),
   TEXT("the wet bench says -$2 chemicals as a print is collected, the week's running sum, and nothing more past the $10"));
 }
 { // 2: the trip's wear is what the week's sheet charges for it (WearFor of the week's kilometres, a step each 2 km)
  bool bSum=true;
  for(int32 A=0;A<=60;++A)for(int32 B=0;B<=20;++B)
  {
   const double First=A*.75,Second=B*1.25; // two trips, one after the other, in the same week (binary fractions: the sums are exact)
   bSum&=TripWear(First,First)+TripWear(First+Second,Second)==FSession::WearFor(First+Second);
  }
  Check(bSum&&TripWear(1.9,1.9)==0&&TripWear(4.,4.)==2*FSession::WearPerTwoKm&&TripWear(200,10)==0&&TripWear(10,-3)==0&&TripWear(FMath::Sqrt(-1.),2)==0,
   TEXT("each trip's wear adds up to the week's (WearFor): nothing under 2 km, $1 a 2 km, nothing past the $15 cap"));
  const FString Line=TripLine(12.4,18.2),Capped=TripLine(5,40);
  Check(Line.StartsWith(TEXT("TRUCK / 12 km this trip"))&&Line.Contains(FString::Printf(TEXT("$%d on the weekly sheet"),TripWear(18.2,12.4)))&&Line.Contains(TEXT("Week so far 18 km, $9 of the $15 most."))
   &&Capped.Contains(TEXT("at the $15 most"))&&WearSoFarLine(18.2).Contains(TEXT("18 km, $9"))&&KmWords(47.2)==TEXT("46")&&KmWords(147)==TEXT("146")&&KmWords(-2)==TEXT("0")
   &&S47Dossier::LintWords({Line,Capped,WearSoFarLine(18.2)}).IsEmpty(),
   TEXT("getting out at SARO says the trip's km and its wear on the sheet, and the week's; the morning sheet says the week's; never prints 47"));
 }
 { // 3: one slip, a line for each part
  const FString T=SlipText(TEXT("FIELD PHOTOGRAPH"),{TEXT("$20 photo credit"),FString(),TEXT("+$10 close work"),TEXT("+$15 first landing site on file")},45,0,TEXT("Allowance $26 of $60 left this week."));
  Check(T==TEXT("OPS PAY SLIP / FIELD PHOTOGRAPH / PAID $45 / $20 photo credit / +$10 close work / +$15 first landing site on file / Allowance $26 of $60 left this week.")
   &&SlipText(TEXT("X"),{},8,3,FString())==TEXT("OPS PAY SLIP / X / PAID $8 / $3 of it held against credit first")
   &&SlipText(TEXT("X"),{},8,0,FString(),TEXT("DARKROOM"))==TEXT("DARKROOM PAY SLIP / X / PAID $8"),
   TEXT("one stamped pay slip: the total first, then each part of the pay, what was held against credit, the allowance left"));
 }
 { // 4: the cards' words never ask a routine take for RETAIN TAKE
  Check(PulsarControl().Contains(TEXT("A routine take goes straight to OPS"))&&PulsarControl().Contains(FS47FreeformSession::DeckDecides()?TEXT("If the receiver says ANOMALY DETECTED: the take is kept by itself"):TEXT("If the receiver says ANOMALY DETECTED: RETAIN TAKE"))
   &&ReferenceControl().Contains(TEXT("A routine take goes straight to OPS"))&&!PulsarControl().StartsWith(TEXT("RETAIN")),
   TEXT("the pulsar card and the reference cards say RETAIN TAKE only for a take with ANOMALY DETECTED (RETAIN refuses a routine one)"));
 }
 { // 5: the night card's choice is real and said
  bool bSame=true,bBase=true;int32 Night=0,Days=0;
  for(int32 Seed=1;Seed<=60;++Seed)for(int32 Day=1;Day<=30;++Day)
  {
   const int32 V=VirgoCarrier(Seed,Day,1);bSame&=V==VirgoCarrier(Seed,Day,1)&&(V==1||V==2);bBase&=VirgoCarrier(Seed,Day,2)==2;
   Night+=V==2?1:0;++Days;
  }
  const double Share=double(Night)/FMath::Max(1,Days);
  Check(bSame&&bBase&&Share>.35&&Share<.65,FString::Printf(TEXT("a Virgo A card takes the night's odd take on the night card's days and on %.0f%% of the pulsar's, the same every time"),Share*100));
  Check(!bOn||(VirgoPayFor(2,3,-1)==VirgoPay&&VirgoPayFor(2,2,-1)==0&&VirgoPayFor(1,3,-1)==0&&VirgoPayFor(2,3,0)==0&&VirgoHoursFor(2,3,-1)>0&&VirgoHoursFor(2,2,-1)==0),
   TEXT("Virgo A pays $2 more and adds screen hours; hydrogen drift, other cards and case tests as before"));
  Check(NightCardLine(3,9).Contains(TEXT("$2 MORE"))&&NightCardLine(3,9).Contains(TEXT("MORE TIRING"))&&NightCardLine(3,2).Contains(TEXT("FROM NIGHT 5 THE NIGHT'S ODD TAKE"))&&!NightCardLine(3,9).Contains(TEXT("FROM NIGHT"))
   &&NightCardLine(2,9).Contains(TEXT("PLAIN RATE"))&&NightCardLine(1,9).IsEmpty()&&NightCardButton(true).Contains(TEXT("+$2"))&&S47Dossier::LintWords({NightCardLine(3,2),NightCardLine(3,9),NightCardLine(2,9)}).IsEmpty(),
   TEXT("the card and the OPS buttons say the choice openly: Virgo A +$2, odder, more tiring; hydrogen drift the plain rate"));
 }
 { // 6: careful work without a bearing still says so
  const FString Both=CareSection(true,true,TEXT("the windmill")),Hand=CareSection(true,false,FString());
  Check(Both.StartsWith(TEXT("HAND FIX / MARKS TIGHT\n"))&&Both.Contains(TEXT("RING ROUND THE WINDMILL"))&&Hand.StartsWith(TEXT("HAND FIX\n"))&&Hand.Contains(TEXT("NO PLACE ON YOUR MAP"))
   &&CareSection(false,false,TEXT("x")).IsEmpty()&&CareSection(false,true,TEXT("x")).StartsWith(TEXT("MARKS TIGHT"))&&CareToast(true,true,TEXT("the windmill")).Contains(TEXT("ring is pencilled round the windmill"))
   &&S47Dossier::LintWords({Both,Hand,CareToast(true,false,TEXT("the windmill")),CareRow(TEXT("north of SARO"))}).IsEmpty(),
   TEXT("a careful take with no bearing prints HAND FIX / MARKS TIGHT on its packet and says where the ring is pencilled"));
 }
 { // 7: the warning and the hot frame from the same number
  Check(!bOn||(HotFrame(HotAt)&&!HotFrame(HotAt-.01)&&!HotFrame(FMath::Sqrt(-1.))&&HotFrame(100)),TEXT("a photograph pays as a hot frame from the first warning's number (18) up"));
  Check(LookedBackLine().Contains(TEXT("They looked back"))&&LookedBackLine().Contains(TEXT("$5 more"))&&LookedBackToast().Contains(TEXT("THEY LOOKED BACK"))&&HotShutterTail().Contains(TEXT("+$5"))
   &&S47Dossier::LintWords({LookedBackLine(),LookedBackToast(),HotShutterTail()}).IsEmpty(),
   TEXT("the notebook pencils they looked back and says what a hot frame pays, before the player takes one"));
 }
 { // LOOP-ATTN-20261124 (s47.loop.LookedBackOnce): the full line once a game, from night 2; a short line at most once a week after it
  using E=ELookedBack;
  bool bOff=true;for(int32 N=1;N<=30;++N)bOff&=LookedBackSay(false,N,true,4)==E::Full;
  // A game's warnings every night: what is said, by the same rule the warning keeps.
  int32 Full=0,Short=0,FirstFull=0;bool bSaid=false,bOneAWeek=true;int32 SaidWeek=0,PerWeek[5]={0,0,0,0,0};
  for(int32 N=1;N<=30;++N)
  {
   const E Say=LookedBackSay(true,N,bSaid,SaidWeek);const int32 W=S47NightTiers::WeekOf(N);
   if(Say==E::Full){++Full;if(!FirstFull)FirstFull=N;bSaid=true;SaidWeek=W;++PerWeek[W];}
   else if(Say==E::Short){++Short;SaidWeek=W;++PerWeek[W];}
  }
  for(int32 W=1;W<=4;++W)bOneAWeek&=PerWeek[W]<=1;
  Check(bOff&&Full==1&&FirstFull==2&&Short==3&&bOneAWeek&&LookedBackSay(true,1,false,0)==E::None&&LookedBackSay(true,9,false,0)==E::Full&&LookedBackSay(true,9,true,2)==E::None&&LookedBackSay(true,16,true,2)==E::Short,
   TEXT("LOOKED-BACK: the full line once a game, first on night 2 (never night 1), then at most one short line a week from week 2; off, every warning night as before"));
  const FString W2=LookedBackShort(2),W3=LookedBackShort(3),W4=LookedBackShort(4);
  Check(!W2.IsEmpty()&&!W3.IsEmpty()&&!W4.IsEmpty()&&W2!=W3&&W3!=W4&&LookedBackShort(1).IsEmpty()&&LookedBackShort(5).IsEmpty()&&LookedBackShortToast(3).StartsWith(TEXT("THEY LOOKED BACK / "))
   &&W2.Len()<60&&W3.Len()<60&&W4.Len()<60&&S47Dossier::LintWords({W2,W3,W4,LookedBackShortToast(4)}).IsEmpty(),
   TEXT("LOOKED-BACK: the short lines rise with the week (2, 3, 4), short and clean"));
  Check(LookedBackOldNight(TEXT("attention-looked-back-7"))==7&&LookedBackOldNight(TEXT("attention-looked-back-23"))==23&&LookedBackOldNight(LookedBackKey())==0
   &&LookedBackOldNight(TEXT("attention-looked-back-w2"))==0&&LookedBackOldNight(TEXT("attention-rule"))==0&&LookedBackOldNight(TEXT("attention-looked-back-"))==0,
   TEXT("LOOKED-BACK: an older save's per-night record is read as said (its night), the once key and other records are not"));
  }
 { // 8: LOOP-ARRAYPULLS-20261124: a deaf branch names itself, its fault and its parts, and its lines come once a week
  const FString Far=BranchFault(TEXT("far")),Sec=DeafSection(TEXT("far"),TEXT("the south")),Tail=DeafTail(TEXT("far"));
  Check(Far==TEXT("FAR BRANCH: seized drive motor and its relay on the long run out; parts 1 drive motor, 1 relay")
   &&BranchFault(TEXT("west")).Contains(TEXT("2 fuses"))&&BranchFault(TEXT("east")).StartsWith(TEXT("EAST BRANCH: burned-out command relays"))&&BranchFault(TEXT("nowhere")).IsEmpty(),
   TEXT("ARRAY-PULLS: the branch that is out is named with its own fault and parts from the array's table"));
  Check(Sec.StartsWith(TEXT("NO BEARING / THE TAKE LEANED OFF TOWARD THE SOUTH"))&&Sec.Contains(TEXT("SEIZED DRIVE MOTOR"))&&Sec.Contains(TEXT("MAINTENANCE HAS THE WORK ORDER"))&&Sec.Contains(TEXT("27 OF 27"))
   &&Tail.Contains(TEXT("FAR BRANCH: seized drive motor"))&&Tail.Contains(TEXT("MAINTENANCE has it"))&&DeafSection(TEXT("nowhere"),TEXT("x")).IsEmpty()&&DeafTail(TEXT("nowhere")).IsEmpty()
   &&S47Dossier::LintWords({Far,Sec,Tail,BranchFault(TEXT("west")),BranchFault(TEXT("east")),DeafSection(TEXT("west"),TEXT("the west")),DeafSection(TEXT("east"),TEXT("the east"))}).IsEmpty(),
   TEXT("ARRAY-PULLS: the packet says the take leaned toward the south where the FAR BRANCH is out, that MAINTENANCE has it, and what mending gives"));
  Check(WeekOf(1)==1&&WeekOf(7)==1&&WeekOf(8)==2&&WeekOf(14)==2&&WeekOf(15)==3&&WeekOf(0)==1&&WeekOf(30)==5
   &&WeekDue(true,3,0)&&!WeekDue(true,5,1)&&WeekDue(true,8,1)&&!WeekDue(true,14,2)&&WeekDue(false,5,1)&&WeekDue(false,5,0),
   TEXT("ARRAY-PULLS: the branch-out toast and the slow thought once a week of nights (nights 1-7, 8-14 ...); off, every time as before"));
  Check(DeafToastDue(true,true,3,0)&&!DeafToastDue(true,true,5,1)&&DeafToastDue(true,true,8,1)&&DeafToastDue(true,false,5,1)&&DeafToastDue(true,false,14,2)
   &&DeafToastDue(false,true,5,1)&&DeafToastDue(false,false,5,1),
   TEXT("ARRAY-PULLS: the branch-out toast is weekly only when a packet names the branch; with no packet to carry it, every time as before"));
  const FString Guess=CareSection(true,false,TEXT("the line shack"),true),GuessToast=CareToast(true,false,TEXT("the line shack"),true);
  Check(Guess.Contains(TEXT("A RING AND A QUESTION MARK ROUND THE LINE SHACK"))&&!Guess.Contains(TEXT("YOU HAVE FOUND"))&&GuessToast.Contains(TEXT("question mark"))
   &&CareSection(true,false,TEXT("the line shack"))==CareSection(true,false,TEXT("the line shack"),false)&&S47Dossier::LintWords({Guess,GuessToast}).IsEmpty(),
   TEXT("ARRAY-PULLS: a careful take with nothing found that way rings a place not looked at yet, with a question mark, and says so"));
 }
 return bOk;
}
