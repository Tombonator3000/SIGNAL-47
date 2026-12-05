#include "S47Freeform.h"
#include "S47TextFix.h"
#include "S47PhotoOwn.h"
#include "S47ArcadeWakes.h"
#include "S47M1Follow.h"
#include "S47Album.h"
#include "S47Audio.h"
#include "S47EventPlaces.h"
#include "S47FieldLife.h"
#include "S47FieldPay.h"
#include "S47FieldSamples.h"
#include "S47FieldSources.h"
#include "S47FreeformDirector.h"
#include "S47Happenings.h"
#include "S47LoopLedger.h"
#include "S47Mail.h"
#include "S47Main.h"
#include "S47MissionMine.h"
#include "S47Openings.h"
#include "S47Places.h"
#include "S47Story.h"
#include "S47TonightNote.h"
#include "S47Three.h"
#include "S47UI.h"
#include "S47Web.h"

// LOOP-R2A-20261116 (Tom: «iterer gameplay-loopen til AAA», runde 2 del A). What the field pays and when it is said: the first of each
// kind of source outside the week's allowance, the pay's own sound and toast, the morning sheet at 08:00, the catalog opened by field
// work said once, and NOW's TONIGHT row. See S47Freeform.h («LOOP-R2A-20261116»).

// ---------- the first of its kind ----------
FString FS47FreeformSession::FirstKindKey(const FString& SourceKind,const FString& Type)
{
 if(Type==TEXT("logger"))return TEXT("logger");
 if(Type.StartsWith(TEXT("sample-")))return TEXT("jar");
 if(SourceKind==TEXT("landing"))return TEXT("landing");
 if(SourceKind==TEXT("carcass"))return TEXT("carcass");
 if(SourceKind==TEXT("stranded_rv"))return TEXT("rv");
 return FString();
}
FString FS47FreeformSession::FirstKindTitle(const FString& Key)
{
 if(Key==TEXT("landing"))return TEXT("landing site");
 if(Key==TEXT("carcass"))return TEXT("carcass");
 if(Key==TEXT("rv"))return TEXT("stranded camper");
 if(Key==TEXT("jar"))return TEXT("sample to Dr. Ward");
 if(Key==TEXT("logger"))return TEXT("field recording");
 return TEXT("field record");
}
FString FS47FreeformSession::FirstKindOf(const FString& Ref,const FString& Type) const
{
 const FS47FieldSources::FSource* Src=FieldSources.Find(Ref);
 return FirstKindKey(Src?Src->Kind:FString(),Type);
}
int32 FS47FreeformSession::PayFirstKind(const FString& Ref,const FString& Type)
{
 const FString Key=FirstKindOf(Ref,Type);
 if(Key.IsEmpty()||FieldPay.HasFirst(Key)||!FieldPay.NoteFirst(Key))return 0;
 UE_LOG(LogTemp,Display,TEXT("S47: first of its kind: %s (%s / %s), $%d outside the allowance"),*Key,*Ref,*Type,int32(FirstKindPay));
 const int32 Paid=EarnOutside(FirstKindPay,TEXT("first of its kind"));
 // FEEL-TIERS-20261117: a milestone, the card and lock_confirm (S47Feedback)
 if(Paid>0&&SlipNote(FString::Printf(TEXT("+$%d first %s on file"),Paid,*FirstKindTitle(Key))))bSlipMilestone=true; // LOOP-LEDGER-20261120: a line on the slip
 else if(Paid>0&&M)Milestone(FString::Printf(TEXT("FIRST %s ON FILE"),*FirstKindTitle(Key).ToUpper()),FString::Printf(TEXT("Dr. Ward's office adds $%d"),Paid),TEXT("outside the field allowance"));
 return Paid;
}
int32 FS47FreeformSession::PayWeekKind(const FString& Ref,const FString& Type)
{
 // ECON-R3-20261117 (foreløpig): from week 2, each kind of source delivered for the first time that week pays WeekKindPay, so that the
 // second week does not fall away once every first of its kind is paid. Counted from FieldPay's rows (the one just noted is among them).
 const int32 Week=FS47FieldPay::WeekOf(DayNumber);
 const FString Key=FirstKindOf(Ref,Type);
 if(Week<2||Key.IsEmpty()||!SourcesLive())return 0;
 int32 Same=0;
 for(const FS47FieldPay::FPaid& P:FieldPay.All())if(P.Week==Week&&FirstKindOf(P.Ref,P.Type)==Key)++Same;
 if(Same!=1)return 0;
 const int32 Paid=EarnOutside(WeekKindPay,TEXT("new kind this week"));
 if(Paid>0&&SlipNote(FString::Printf(TEXT("+$%d the week's first %s"),Paid,*FirstKindTitle(Key))))bSlipMilestone=true; // LOOP-LEDGER-20261120
 else if(Paid>0&&M)Milestone(FString::Printf(TEXT("THE WEEK'S FIRST %s"),*FirstKindTitle(Key).ToUpper()),FString::Printf(TEXT("Dr. Ward's office adds $%d"),Paid),TEXT("outside the field allowance"));
 return Paid;
}
int32 FS47FreeformSession::EarnOutside(int32 Amount,const TCHAR* Kind)
{
 if(Amount<=0)return 0;
 PayAs=EPayAs::Outside;Earn(Amount);PayAs=EPayAs::Desk;
 UE_LOG(LogTemp,Display,TEXT("S47: outside the allowance: %s $%d"),Kind?Kind:TEXT("?"),Amount);
 return Amount;
}
FString FS47FreeformSession::CapUsedLine()
{
 return FString::Printf(TEXT("Allowance $%d of $%d used this week. Resets Monday."),SideCapNow(),SideCapNow());
}
FString FS47FreeformSession::AllowanceLine() const
{
 if(S47PhotoOwn::PayText()&&SideLeftThisWeek()<=0)return CapUsedLine(); // PLAY-1126-11
 return FString::Printf(TEXT("Allowance $%d of $%d left this week."),SideLeftThisWeek(),SideCapNow());
}

// ---------- the pay's sound and the morning sheet ----------
void FS47FreeformSession::PaySound()
{
 // short: the desk stamp and the slip (the click and a paper), never stacked when several pays fall in one moment
 if(!M||!IsValid(M->Audio))return;
 const double Now=FPlatformTime::Seconds();if(Now-PaySoundAt<.6)return;PaySoundAt=Now;
 FS47Sound Stamp;Stamp.Gain=.35f;Stamp.Rate=.8f;M->Audio->Sfx(TEXT("click"),Stamp);
 FS47Sound Slip;Slip.Gain=.3f;Slip.When=.09f;M->Audio->Sfx(TEXT("paper1"),Slip);
}
FString FS47FreeformSession::MorningSheetText(const FNightPay& P)
{
 FString T=FString::Printf(TEXT("MORNING SHEET / NIGHT %d\n"),FMath::Max(1,P.Night));
 T+=FString::Printf(TEXT("Cards at OPS: $%d\nField allowance: $%d\nDr. Ward's replies: $%d\nOutside the allowance: $%d\n"),P.Desk,P.Field,P.Ward,P.Outside);
 if(P.Held>0)T+=FString::Printf(TEXT("Held against credit first: $%d\n"),P.Held);
 T+=FString::Printf(TEXT("The night paid $%d in all."),P.Total());
 return T;
}
bool FS47FreeformSession::StepMorningSheet()
{
 if(NightPay.Night<=0||NightOf(WorldClock)<=NightPay.Night)return false;
 const FNightPay Was=NightPay;NightPay=FNightPay();
 // LOOP-WEEK1-20261120: the big night's outcome on its own morning's sheet, which then prints whatever the night paid
 const FString Big=BigNightSheet(Was.Night);
 const FString Follow=S47M1Follow::SheetLines(*this,Was.Night); // M1-FOLLOW-20261122: the printer's line in the night
 const FString Arcade=S47ArcadeWakes::SheetLines(*this,Was.Night); // ARCADE-WAKES-20261122: the diner's owner on the phone about her machine
 if(Was.Total()<=0&&Big.IsEmpty()&&Follow.IsEmpty()&&Arcade.IsEmpty())return false;
 // LOOP-LEDGER-20261120: the truck's wear so far this week on the sheet too, not first on the weekly sheet
 const FString Wear=S47LoopLedger::On()&&Care?S47LoopLedger::WearSoFarLine(Care->WeekDriven()/1000.):FString();
 const FString Text=MorningSheetText(Was)+(Big.IsEmpty()?FString():TEXT("\n")+Big)+(Wear.IsEmpty()?FString():TEXT("\n")+Wear)+(Follow.IsEmpty()?FString():TEXT("\n")+Follow)+(Arcade.IsEmpty()?FString():TEXT("\n")+Arcade);
 RecordEvidence(FString::Printf(TEXT("morning-sheet-%d"),Was.Night),Text);
 // ARCADE-WAKES review: a night that paid nothing, printed for the diner's call: the printer runs it, no pay stamp, and the toast names the
 // call, not $0 (with the cvar at 0 Arcade is empty: as before)
 const bool bCallOnly=Was.Total()<=0&&!Arcade.IsEmpty();
 // FEEL-TIERS-20261117: a phase (S47Feedback): the printer runs the sheet for a second, the pay stamp, the rack and the chip
 if(M&&M->Audio){FS47Sound O{.Gain=.4f,.Dur=1.f};if(M->Web){const FVector P=M->Web->PropLocation(TEXT("printer"));if(!P.IsNearlyZero())O.At=S47Three::ToThree(P);}M->Audio->Sfx(TEXT("printer"),O);if(!bCallOnly){PaySoundAt=-1e9;PaySound();}} // LOOP-R7A-20261117: heard at the printer
 if(M)TierSound(S47Feedback::TierOf(S47Feedback::EEvent::MorningSheet));
 // PLAY-1127-C: standby came off the cash at the wait's end; the toast says so, so the cash rise matches
 const FString StbyNote=(SlipTruth()&&!bCallOnly&&LastStandby>0&&WorldClock-LastStandbyClock<7200.)?FString::Printf(TEXT(" Standby $%d for mains and heating came off the cash."),LastStandby):FString();
 if(M&&M->UI)M->UI->Toast((bCallOnly?S47ArcadeWakes::SheetToast(Was.Night):FString::Printf(TEXT("08:00. Night %d paid $%d: cards $%d, field $%d, Ward $%d%s. The sheet is in your notebook."),Was.Night,Was.Total(),Was.Desk,Was.Field+Was.Outside,Was.Ward,
  Was.Held>0?*FString::Printf(TEXT(", $%d held against supply credit"),Was.Held):TEXT("")))+(Big.IsEmpty()?FString():TEXT(" ")+Big.Left(Big.Find(TEXT("\n"))))+(Wear.IsEmpty()?FString():TEXT(" ")+Wear)+StbyNote,Big.IsEmpty()?7:10);
 UE_LOG(LogTemp,Display,TEXT("S47: morning sheet night %d: desk %d field %d ward %d outside %d held %d"),Was.Night,Was.Desk,Was.Field,Was.Ward,Was.Outside,Was.Held);
 return true;
}

// ---------- LOOP-LEDGER-20261120: one registration, one stamped pay slip ----------
bool FS47FreeformSession::OpenSlip()
{
 if(SlipDepth>0||!S47LoopLedger::On()||!RulesLive())return false;
 SlipDepth=1;SlipLines.Reset();SlipPaid=SlipHeld=0;bSlipMilestone=false;
 return true;
}
bool FS47FreeformSession::SlipNote(const FString& Line)
{
 if(SlipDepth<=0)return false;
 if(!Line.IsEmpty()&&SlipLines.Num()<12)SlipLines.Add(Line);
 return true;
}
FString FS47FreeformSession::CloseSlip(const FString& Title,const FString& Tail,bool bAllowance)
{
 if(SlipDepth<=0)return FString();
 SlipDepth=0;
 const FString Allowance=bAllowance?AllowanceLine():FString();
 const FString Text=S47LoopLedger::SlipText(Title,SlipLines,SlipPaid,SlipHeld,Tail.IsEmpty()?Allowance:Allowance.IsEmpty()?Tail:Tail+TEXT(" ")+Allowance,bLabRegister?TEXT("DARKROOM"):bCounterRegister?TEXT("FILM COUNTER"):TEXT("OPS")); // LOOP-DESK-20261120: stamped where it was registered (PHOTO-LOOP-20261122: the film counter too)
 SlipLines.Reset();LastSlip=Text;
 // the desk stamp, heavier than a pay's click; a first of its kind on it rings as a milestone does (S47Feedback)
 if(M&&IsValid(M->Audio))M->Audio->Sfx(TEXT("thudSoft"),FS47Sound{.Gain=.55f,.Rate=1.3f});
 if(bSlipMilestone)TierSound(S47Feedback::ETier::Milestone);
 else{PaySoundAt=-1e9;PaySound();}
 bSlipMilestone=false;
 if(M&&M->UI)M->UI->Toast(Text,7);
 UE_LOG(LogTemp,Display,TEXT("S47: pay slip: %s"),*Text);
 return Text;
}

// ---------- the catalog opened ----------
bool FS47FreeformSession::KitOpenedByField(const FString& Id)
{
 for(const TCHAR* F:{TEXT("cot"),TEXT("magnetometer"),TEXT("film"),TEXT("geiger_tube"),TEXT("truck_tires"),TEXT("truck_rack"),TEXT("truck_tank"),TEXT("truck_engine"),TEXT("truck_lamps"),TEXT("truck_lightbar"),TEXT("field_recorder"),TEXT("night_camera"),TEXT("rdf"),TEXT("truck_worklights"),TEXT("truck_winch")}) // (ECON-FOLLOW-20261122: the last two)
  if(Id==F)return true;
 return false;
}
FString FS47FreeformSession::NewOnCatalogLine(const FString& Title,int32 Price,bool bField)
{
 return FString::Printf(TEXT("NEW ON THE CATALOG: %s, $%d%s"),*Title,Price,bField?TEXT(" - your field record opened it."):TEXT("."));
}
FString FS47FreeformSession::CatalogDigestToast(int32 Count,const FString& Title,int32 Price)
{
 if(Count<=1)return FString::Printf(TEXT("NEW ON THE CATALOG: %s, $%d. The Western Surplus flyer comes with the mail."),*Title,Price);
 return FString::Printf(TEXT("NEW ON THE CATALOG: %d items. The Western Surplus flyer comes with the mail."),Count);
}
int32 FS47FreeformSession::StepKitOpenings()
{
 TArray<FString> Now;
 for(const FS47KitOffer& O:FS47Openings::Defs())if(!HasKit(O.Id)&&KitWaits(O.Id).IsEmpty())Now.Add(O.Id);
 if(!bKitOpenedKnown){bKitOpenedKnown=true;for(const FString& Id:Now)KitOpened.Add(Id);return 0;} // a new game or an older save: no word for what is open already
 int32 Said=0,FirstPrice=0;FString FirstTitle;
 const bool bMail=Mail&&Mail->Live(),bDigest=bMail&&FS47Mail::CatalogDigest();
 for(const FString& Id:Now)
 {
  if(KitOpened.Contains(Id)||KitOpened.Num()>=64)continue;
  KitOpened.Add(Id);
  const FS47KitOffer* O=FS47Openings::Def(Id);if(!O)continue;
  const FString Line=NewOnCatalogLine(O->Title,KitPrice(Id),KitOpenedByField(Id));
  RecordEvidence(TEXT("catalog-open.")+Id,Line);
  // CATALOG-DIGEST-20261124: with the post running, the items go on one flyer and the toast is one line a day (below)
  if(M&&M->UI&&!bDigest)M->UI->Toast(Line,6);
  if(bMail)Mail->PostCatalogNews(Id,KitPrice(Id),KitOpenedByField(Id));
  UE_LOG(LogTemp,Display,TEXT("S47: catalog: %s opened, said once"),*Id);
  if(Said==0){FirstTitle=O->Title;FirstPrice=KitPrice(Id);}
  ++Said;
 }
 if(Said>0&&bDigest&&CatalogToastDay!=Day())
 {
  CatalogToastDay=Day();
  if(M&&M->UI)M->UI->Toast(CatalogDigestToast(Said,FirstTitle,FirstPrice),7);
 }
 if(Said>0)Changed();
 return Said;
}

// ---------- NOW: tonight's one goal ----------
FString FS47FreeformSession::FieldOpensNext() const
{
 if(FieldRecordKept())return FString();
 for(const TCHAR* Id:{TEXT("magnetometer"),TEXT("geiger_tube"),TEXT("truck_tires"),TEXT("truck_rack"),TEXT("truck_tank")})
 {
  if(HasKit(Id)||KitWaits(Id).IsEmpty()||DayNumber<FS47Openings::FirstDay(Id))continue;
  if(const FS47KitOffer* O=FS47Openings::Def(Id))
  {
   // MANUS-20261129: the catalog's ", used" (second-hand) read as a stray word in a task row; the row names the thing only
   FString Name=FString(O->Title).ToLower();int32 Comma=INDEX_NONE;
   if(S47Manus1On()&&Name.FindChar(TCHAR(','),Comma))Name.LeftInline(Comma);
   return Name;
  }
 }
 return FString();
}
FString FS47FreeformSession::TonightRow(FString* OutWhat) const
{
 if(OutWhat)OutWhat->Reset();
 if(!RulesLive())return FString();
 if(const FErrand Lead=MainFieldLead();Lead.IsSet())
 {
  if(OutWhat)*OutWhat=Lead.Full;
  return Lead.Full;
 }
 FVector2D Me;const bool bMe=EventPlaces&&EventPlaces->PlayerRoad(Me);
 const auto Far=[&](double X,double Z)->FString
 {
  if(!bMe||!FMath::IsFinite(X)||!FMath::IsFinite(Z))return FString();
  const double Mi=FVector2D(X-Me.X,Z-Me.Y).Size()/1609.34;
  return Mi<.1?FString(TEXT("here")):FString::Printf(TEXT("%.1f mi"),Mi);
 };
 FString What,Dist,MissionPay;bool bField=true,bMission=false;
 const bool bShackWaits=LineShackWaitsForLanding();
 if(Director)for(const TPair<FString,bool>& Row:Director->MissionRows())if(!Row.Value&&!(bShackWaits&&FS47MissionMine::IsLineShackRow(Row.Key)))
 {
  What=Row.Key;double X=0,Z=0;FString T;if(Director->MissionMark(X,Z,T))Dist=Far(X,Z);
  bMission=true;MissionPay=Director->MissionGives();break;
 }
 if(What.IsEmpty()&&Happenings)
 {
  FString Pl,Ti;double At=0;int32 N=0;bool bDone=false;
  if(Happenings->BurstLead(Clock(),Pl,Ti,At,N)&&!Happenings->BurstRow(Clock(),bDone).IsEmpty()&&!bDone)
  {What=Ti.IsEmpty()?FString(TEXT("the burst's place")):Ti;if(const FS47Places::FDef* D=FS47Places::Def(Pl))Dist=Far(D->X,D->Z);}
 }
 if(What.IsEmpty()&&Places)for(const TPair<FString,bool>& Slip:Places->SlipRows(Clock()))if(!Slip.Value){What=Slip.Key;break;}
 if(What.IsEmpty()){What=WardDueRow();bField=false;}
 if(What.IsEmpty())return FString();
 if(OutWhat)*OutWhat=What;
 FString Gives;
 // LOOP-R3A-20261116: the mission says what it pays itself (the windmill is field pay from the week's allowance, no first of its kind)
 if(bMission){Gives=MissionPay;const FString Opens=FieldOpensNext();if(!Opens.IsEmpty())Gives+=(Gives.IsEmpty()?TEXT("opens "):TEXT(" + opens "))+Opens;}
 else if(bField)
 {
  const int32 Left=5-FieldPay.FirstsPaid().Num();
  Gives=Left>0?FString::Printf(TEXT("$%d the first of its kind"),int32(FirstKindPay)):FString::Printf(TEXT("$%d allowance left"),SideLeftThisWeek());
  const FString Opens=FieldOpensNext();if(!Opens.IsEmpty())Gives+=TEXT(" + opens ")+Opens;
 }
 return TEXT("TONIGHT / ")+What+(Dist.IsEmpty()?FString():TEXT(", ")+Dist)+(Gives.IsEmpty()?FString():TEXT(" / ")+Gives);
}

void FS47FreeformSession::StepRewards(double Dt)
{
 if(!RulesLive())return;
 StepMorningSheet();
 StepMidWeekSheet(); // LOOP-WEEK1-20261120: day 5 at 08:00, after the night's own sheet
 KitOpenLook-=Dt;if(KitOpenLook>0)return;KitOpenLook=1.5;
 StepKitOpenings();
}

// ---------- self-tests ----------
bool FS47FreeformSession::RewardsSelfTest(TArray<FString>& Lines)
{
 bool bOk=true;
 const auto Check=[&bOk,&Lines](bool bGood,const TCHAR* Name){bOk&=bGood;Lines.Add(FString(bGood?TEXT("PASS "):TEXT("FAIL "))+TEXT("LOOP-R2A: ")+Name);};
 const double Night3=2*86400.;
 { // 1: the first of each kind once, outside the cap (ECON-R3: $60)
  Check(FirstKindKey(TEXT("landing"),TEXT("photo"))==TEXT("landing")&&FirstKindKey(TEXT("carcass"),TEXT("photo"))==TEXT("carcass")&&FirstKindKey(TEXT("stranded_rv"),TEXT("witness"))==TEXT("rv")
   &&FirstKindKey(FString(),TEXT("sample-ground"))==TEXT("jar")&&FirstKindKey(FString(),TEXT("logger"))==TEXT("logger")&&FirstKindKey(TEXT("dusk_orb"),TEXT("photo")).IsEmpty()&&FirstKindKey(FString(),TEXT("followup")).IsEmpty(),
   TEXT("the five kinds of source: landing, carcass, camper, jar, logger; nothing else"));
  FS47FreeformSession S(nullptr);S.Begin(nullptr);S.TestLiveRules();S.WorldClock=Night3+23*3600.;S.DayNumber=3;
  const FString Src=S.FieldSources.Ensure(3,TEXT("landing"),TEXT("the dry wash"),812,-1440,Night3+22*3600.,Night3+23*3600.);
  const int32 Cash0=S.Budget();
  const int32 A=S.EarnFieldFor(20,TEXT("photo credit"),Src,TEXT("photo")),B=S.EarnFieldFor(20,TEXT("photo credit"),TEXT("src.n4.1"),TEXT("photo"));
  S.SidePaid=SideCapNow();S.SideWeek=1;
  const int32 Cash1=S.Budget();const int32 C=S.EarnFieldFor(6,TEXT("field logger"),TEXT("tape_9"),TEXT("logger"));
  const bool bOutside=C==0&&S.Budget()==Cash1+FirstKindPay&&S.FieldPay.HasFirst(TEXT("logger"));
  const int32 Cash2=S.Budget();const int32 D=S.EarnFieldFor(6,TEXT("field logger"),TEXT("tape_10"),TEXT("logger"));
  Check(A==20&&B==20&&S.Budget()-Cash0==40+2*FirstKindPay&&S.FieldPay.HasFirst(TEXT("landing"))&&bOutside&&D==0&&S.Budget()==Cash2&&S.FirstKindsPaid()==2*FirstKindPay,
   TEXT("the first landing and the first recording pay $15 each outside the $60 allowance, also with the allowance used up; the second pays nothing more"));
  FS47FreeformSession Back(nullptr);Back.Begin(S47J::Read(S47J::Write(S.Save())));Back.TestLiveRules();
  FS47FreeformSession Old(nullptr);Old.Begin(nullptr);
  Check(Back.FieldPay.HasFirst(TEXT("landing"))&&Back.FieldPay.HasFirst(TEXT("logger"))&&!Back.FieldPay.HasFirst(TEXT("jar"))&&Old.FieldPay.FirstsPaid().IsEmpty()&&!Old.Save()->HasField(TEXT("fieldPay")),
   TEXT("what was paid as the first of its kind survives a Continue; an older save has none and writes none"));
  // the truck's wear does not eat it: $1 a two kilometres, at most $15 a week, against $35 + $15 a kind + $25 for the report
  Check(FS47FreeformDirector::FigureClaim(TEXT("strange.pale.n3"))&&!FS47FreeformDirector::FigureClaim(TEXT("strange.cattle.n3"))&&!FS47FreeformDirector::FigureClaim(TEXT("dusk_orb.x")),TEXT("a flash-lit figure (not cattle, not a light) is what pays the flash's $5"));
  // LOOP-R3C-20261116: the wear the week's sheet charges (WearFor, as WeekCosts has it), driven: under 2 km nothing, a step each 2 km,
  // the cap however far; and a week driven to the cap costs less than the field allowance alone pays
  {
   bool bSteps=true;for(int32 K=0;K<=400;++K){const double Km=K*.5;bSteps&=WearFor(Km)==FMath::Min(WearCap,int32(Km/2.)*WearPerTwoKm)&&WearFor(Km)>=WearFor(FMath::Max(0.,Km-.5));}
   const bool bEnds=WearFor(0)==0&&WearFor(1.99)==0&&WearFor(2)==WearPerTwoKm&&WearFor(3.9)==WearPerTwoKm&&WearFor(1e5)==WearCap&&WearFor(-3)==0&&WearFor(FMath::Sqrt(-1.))==0;
   const int32 Long=WearFor(2.*WearCap/FMath::Max(1,WearPerTwoKm)+40);
   Check(bSteps&&bEnds&&Long==WearCap&&Long<SideCap&&Long<FirstKindPay*2+AldereteReportPay,
    *FString::Printf(TEXT("truck wear on the sheet: $%d a 2 km, nothing under 2 km, at most $%d a week however far, under the $%d allowance"),WearPerTwoKm,WearCap,SideCap));
  }
  S.Stop();Back.Stop();Old.Stop();
 }
 { // ECON-R3-20261117: close work, the week's new kind and the town's small change, all outside the allowance
  FS47FreeformSession S(nullptr);S.Begin(nullptr);S.TestLiveRules();S.WorldClock=Night3+23*3600.;S.DayNumber=3;
  const double From=Night3+22*3600.;
  const FString Src=S.FieldSources.Ensure(3,TEXT("landing"),TEXT("the dry wash"),812,-1440,From,-1);
  const FString Carcass=S.FieldSources.Ensure(3,TEXT("carcass"),TEXT("the fence"),300,200,From,-1);
  const bool bRule=CloseWork(From,-1,From+1800,false)&&!CloseWork(From,-1,From+CloseWorkWindow+60,false)&&CloseWork(From,From+7200,From+5400,false)&&CloseWork(-1,-1,-1,true)&&!CloseWork(-1,-1,From,false)&&!CloseWork(From,-1,-1,false);
  const int32 Cash0=S.Budget();
  const int32 Near=S.EarnFieldFor(20,TEXT("photo credit"),Src,TEXT("photo"),nullptr,From+600); // a photograph while it was down
  const int32 CashNear=S.Budget();
  const int32 Late=S.EarnFieldFor(8,TEXT("sample"),Carcass,TEXT("photo"),nullptr,From+5*3600.); // hours later: no close work
  const bool bClose=Near==20&&CashNear==Cash0+20+CloseWorkPay+FirstKindPay&&Late==8&&S.Budget()==CashNear+8+FirstKindPay&&S.SideLeftThisWeek()==SideCapNow()-28;
  const int32 Again=S.EarnFieldFor(20,TEXT("photo credit"),Src,TEXT("photo"),nullptr,From+600);
  const bool bOnce=Again==0&&S.Budget()==CashNear+8+FirstKindPay;
  // week 2: a landing again pays the week's new kind once, a second landing that week does not
  S.WorldClock=9*86400.+23*3600.;S.DayNumber=10;
  const FString Src2=S.FieldSources.Ensure(10,TEXT("landing"),TEXT("the dry wash"),812,-1440,S.WorldClock-7200,-1),Src3=S.FieldSources.Ensure(9,TEXT("landing"),TEXT("the mesa"),100,100,S.WorldClock-93600,-1);
  const int32 W0=S.Budget();const int32 W1=S.EarnFieldFor(20,TEXT("photo credit"),Src2,TEXT("photo"));const int32 WMid=S.Budget();const int32 W2=S.EarnFieldFor(20,TEXT("photo credit"),Src3,TEXT("photo"));
  const bool bWeek=W1==20&&WMid==W0+20+WeekKindPay&&W2==20&&S.Budget()==WMid+20;
  FS47FreeformSession Back(nullptr);Back.Begin(S47J::Read(S47J::Write(S.Save())));Back.TestLiveRules();
  const FString Src4=Back.FieldSources.Ensure(10,TEXT("carcass"),TEXT("the fence"),300,200,Back.WorldClock-7200,-1);
  const int32 B0=Back.Budget();const int32 B1=Back.EarnFieldFor(8,TEXT("photo credit"),Src4,TEXT("photo"));
  const bool bWeekBack=B1==8&&Back.Budget()==B0+8+WeekKindPay;
  // the small change: $3 a day for copies and tips together, outside the allowance, a new day a new $3, kept over a Continue
  const int32 SideBefore=S.SideLeftThisWeek(),O0=S.Budget();
  const int32 O1=S.EarnOdd(2,TEXT("souvenir copy")),O2=S.EarnOdd(5,TEXT("1420 tip")),O3=S.EarnOdd(4,TEXT("souvenir copy"));
  FS47FreeformSession OddBack(nullptr);OddBack.Begin(S47J::Read(S47J::Write(S.Save())));OddBack.TestLiveRules();
  const bool bOddKept=OddBack.OddLeftToday()==0&&OddBack.EarnOdd(3,TEXT("x"))==0;
  OddBack.TestAdvance(86400);
  const bool bOdd=O1==2&&O2==1&&O3==0&&S.Budget()==O0+3&&S.SideLeftThisWeek()==SideBefore&&bOddKept&&OddBack.OddLeftToday()==OddCap&&OddBack.EarnOdd(4,TEXT("x"))==3;
  FS47FreeformSession Fixture(nullptr);Fixture.Begin(nullptr);const int32 F0=Fixture.Budget();
  const bool bFixture=Fixture.EarnOdd(5,TEXT("x"))==5&&Fixture.EarnOdd(5,TEXT("x"))==5&&Fixture.Budget()==F0+10&&Fixture.Budget()-10==StartCash;
  Check(bRule&&bClose&&bOnce,TEXT("ECON-R3: evidence got while the source was live (or the being in reach) pays $10 close work outside the allowance, once; hours later it does not"));
  Check(bWeek&&bWeekBack,TEXT("ECON-R3: from week 2 the week's first landing and first carcass add $10 each outside the allowance, the second of a kind that week nothing; counted from what is saved"));
  Check(bOdd&&bFixture,TEXT("ECON-R3: souvenir copies and 1420 tips pay $3 a day in all, outside the field allowance, kept over a Continue; outside the rules as before"));
  S.Stop();Back.Stop();OddBack.Stop();Fixture.Stop();
 }
 { // 3: the allowance line, the night's tally and the morning sheet at 08:00
  FS47FreeformSession S(nullptr);S.Begin(nullptr);S.TestLiveRules();S.WorldClock=Night3+22*3600.;S.DayNumber=3;
  S.Earn(20);S.EarnSide(8,TEXT("sample to Dr. Ward"));S.EarnSide(6,TEXT("photo credit"));S.EarnOutside(15,TEXT("first"));S.Loan=4;S.Earn(10); // ECON-R3: $6, not $5: $47 left of $60 would print 47 (LintWords)
  const FNightPay P=S.NightPay;
  const bool bLine=S.AllowanceLine()==FString::Printf(TEXT("Allowance $%d of $%d left this week."),SideCapNow()-14,SideCapNow()); // LOOP-SIMPLE-20261124: $120 with s47.econ.EvidenceLeads
  const bool bQuiet=!S.StepMorningSheet();
  S.WorldClock=Night3+32*3600.+30;S.DayNumber=4;
  const bool bSheet=S.StepMorningSheet()&&S.HasFinding(TEXT("morning-sheet-3"))&&S.FindingText(TEXT("morning-sheet-3")).Contains(TEXT("The night paid $59 in all."))&&!S.StepMorningSheet();
  Check(bLine&&P.Night==3&&P.Desk==30&&P.Ward==8&&P.Field==6&&P.Outside==15&&P.Held==4&&bQuiet&&bSheet&&S47Dossier::LintWords({MorningSheetText(P),S.AllowanceLine()}).IsEmpty(),
   TEXT("the night's pay is counted by kind (cards, field, Ward, outside, held credit) and summed once on the morning sheet at 08:00"));
  S.Stop();
 }
 { // SAVE-SAFETY-20261116: the night's pay is kept over a Continue, and fields a newer build wrote survive this build's Save
  FS47FreeformSession S(nullptr);S.Begin(nullptr);S.TestLiveRules();S.WorldClock=Night3+22*3600.;S.DayNumber=3;
  S.Earn(20);S.EarnSide(8,TEXT("sample to Dr. Ward"));S.EarnOutside(15,TEXT("first"));
  const FNightPay P=S.NightPay;
  const S47J::FObj Saved=S47J::Read(S47J::Write(S.Save()));
  S47J::Set(Saved,TEXT("fromANewerBuild"),TEXT("kept"));
  FS47FreeformSession Back(nullptr);Back.Begin(Saved);Back.TestLiveRules();
  const FNightPay Q=Back.NightPay;
  const S47J::FObj Again=Back.Save();
  Back.WorldClock=Night3+32*3600.+30;Back.DayNumber=4;
  const bool bSheet=Back.StepMorningSheet()&&Back.HasFinding(TEXT("morning-sheet-3"));
  Check(Q.Night==P.Night&&Q.Desk==P.Desk&&Q.Ward==P.Ward&&Q.Outside==P.Outside&&Q.Held==P.Held&&bSheet&&S47J::Str(Again,TEXT("fromANewerBuild"))==TEXT("kept")&&Back.UnknownSaved.Contains(TEXT("fromANewerBuild")),
   TEXT("SAVE-SAFETY: the night's pay (nightPay) is saved, so the morning sheet comes after a Continue; a field this build does not know survives its Save"));
  // SAVE-SAFETY-20261117: a known field this build no longer writes (the flash off, no sheets waiting) is not carried over
  const S47J::FObj Stale=S47J::Read(S47J::Write(S.Save()));S47J::Set(Stale,TEXT("camFlash"),true);{TArray<FString> K=S47J::Strs(Stale,TEXT("kit"));K.Remove(TEXT("flash"));S47J::Set(Stale,TEXT("kit"),K);}Stale->SetArrayField(TEXT("caseSheets"),TArray<TSharedPtr<FJsonValue>>{MakeShared<FJsonValueString>(TEXT("x"))});
  S47J::Set(Stale,TEXT("attention"),S47J::New());S47J::Set(Stale,TEXT("answer"),S47J::New()); // LOOP-R6A-20261117: written only when not empty
  FS47FreeformSession Tidy(nullptr);Tidy.Begin(Stale);Tidy.TestLiveRules();const S47J::FObj Tidied=Tidy.Save();
  FString Unlisted;
  for(const S47J::FObj& One:{S.Save(),Again,Tidied})for(const auto& KV:One->Values)if(!ListedSaveKeys().Contains(FString(*KV.Key))&&FString(*KV.Key)!=TEXT("fromANewerBuild"))Unlisted+=FString(*KV.Key)+TEXT(" ");
  if(!Unlisted.IsEmpty())UE_LOG(LogTemp,Warning,TEXT("S47: freeform: Save writes fields not on ListedSaveKeys: %s"),*Unlisted);
  Check(!Tidied->HasField(TEXT("camFlash"))&&!Tidied->HasField(TEXT("caseSheets"))&&!Tidy.UnknownSaved.Contains(TEXT("camFlash"))&&Unlisted.IsEmpty(),
   TEXT("SAVE-SAFETY: known fields are listed, not found by a round trip (camFlash, caseSheets cleared stay cleared); Save writes nothing unlisted"));
  // LOOP-R6A-20261117: the optional fields Save writes only some nights (the dish angles, the visit's attention, the sky's answer) are listed
  // too, so a stale one in the file is never carried over as a newer build's
  Check(ListedSaveKeys().Contains(TEXT("angles"))&&ListedSaveKeys().Contains(TEXT("attention"))&&ListedSaveKeys().Contains(TEXT("answer"))&&!Tidy.UnknownSaved.Contains(TEXT("attention"))&&!Tidy.UnknownSaved.Contains(TEXT("answer")),
   TEXT("SAVE-SAFETY: angles, attention and answer are on ListedSaveKeys; a stale attention or answer is not kept as unknown"));
  S.Stop();Back.Stop();Tidy.Stop();
 }
 { // 3: Dr. Ward's reply waits when the telex is full, and comes when there is room
  FS47FreeformSession S(nullptr);S.Begin(nullptr);S.TestLiveRules();S.WorldClock=Night3+23*3600.;S.DayNumber=3;
  const int32 Jar=S.Samples.Take(S47Samples::EKind::Soil,S47Samples::ETrace::Ordinary,TEXT("src.x"),TEXT("src.x"),TEXT("the dry wash"),0,0,S.WorldClock,3);S.Samples.BringIn();
  FString W;S.ReadJar(Jar,W);
  for(int32 I=0;I<MostTelex;++I)S.QueueTelex(FString::Printf(TEXT("telex-fill-%d"),I),TEXT("Fill"),TEXT("TELEX"),TEXT("PAGE"));
  S.WorldClock=3*86400.+8*3600.+60;S.DayNumber=4;
  const bool bWaits=S.WardReplies()==0&&S.Samples.Find(Jar)->WardAt<0;
  S.TelexSheets.RemoveAt(0);
  const bool bComes=S.WardReplies()==1&&S.OnTelex(FString::Printf(TEXT("telex-sample-%d"),Jar));
  Check(bWaits&&bComes,TEXT("with the telex full Dr. Ward's reply waits (not paid, not lost) and prints once there is room"));
  S.Stop();
 }
 { // 2: the catalog opened by field work, said once; what was open before is not said
  FS47FreeformSession S(nullptr);S.Begin(nullptr);S.TestLiveRules();
  const bool bSeed=S.StepKitOpenings()==0&&!S.KitOpened.Contains(TEXT("magnetometer"));
  S.RecordEvidence(TEXT("place_dry_wash"),TEXT("The dry wash, found."));
  const int32 Said=S.StepKitOpenings();
  const bool bOnce=S.StepKitOpenings()==0&&S.KitOpened.Contains(TEXT("magnetometer"))&&S.HasFinding(TEXT("catalog-open.magnetometer"))
   &&S.FindingText(TEXT("catalog-open.magnetometer"))==NewOnCatalogLine(TEXT("Survey magnetometer, used"),S.KitPrice(TEXT("magnetometer")),true);
  FS47FreeformSession Back(nullptr);Back.Begin(S47J::Read(S47J::Write(S.Save())));Back.TestLiveRules();
  FS47FreeformSession Old(nullptr);Old.Begin(nullptr);
  Check(bSeed&&Said>=1&&bOnce&&Back.StepKitOpenings()==0&&Back.KitOpened.Contains(TEXT("magnetometer"))&&!Old.Save()->HasField(TEXT("kitOpen"))
   &&NewOnCatalogLine(TEXT("X"),40,true)==TEXT("NEW ON THE CATALOG: X, $40 - your field record opened it.")&&S47Dossier::LintWords({NewOnCatalogLine(TEXT("X"),40,true)}).IsEmpty(),
   TEXT("a catalog line the field opened is said once (toast, notebook, mailbox), never again after a Continue"));
  Check(CatalogDigestToast(3,TEXT("X"),40)==TEXT("NEW ON THE CATALOG: 3 items. The Western Surplus flyer comes with the mail.")&&CatalogDigestToast(1,TEXT("X"),40).StartsWith(TEXT("NEW ON THE CATALOG: X, $40."))
   &&S47Dossier::LintWords({CatalogDigestToast(3,TEXT("X"),40),CatalogDigestToast(1,TEXT("X"),40)}).IsEmpty(),
   TEXT("CATALOG-DIGEST: the day's catalog toast is one line: the count and where the flyer is"));
  S.Stop();Back.Stop();Old.Stop();
 }
 if(S47LoopLedger::On())
 { // LOOP-LEDGER-20261120: one registration, one stamped slip, a line for each part; and nothing toasts on its own while it is open
  FS47FreeformSession S(nullptr);S.Begin(nullptr);S.TestLiveRules();S.WorldClock=Night3+23*3600.;S.DayNumber=3;
  const double From=Night3+22*3600.;
  const FString Src=S.FieldSources.Ensure(3,TEXT("landing"),TEXT("the dry wash"),812,-1440,From,-1);
  const int32 Cash0=S.Budget();
  const bool bOpened=S.OpenSlip()&&!S.OpenSlip()&&S.SlipOpen();
  const int32 Credit=S.EarnFieldFor(20,TEXT("photo credit"),Src,TEXT("photo"),nullptr,From+600);
  const int32 Hot=S.EarnOutside(S47LoopLedger::HotFramePay,TEXT("hot frame"));S.SlipNote(TEXT("+$5 hot frame, they were watching"));
  const FString Slip=S.CloseSlip(TEXT("FIELD PHOTOGRAPH"));
  const int32 Paid=S.Budget()-Cash0;
  Check(bOpened&&Credit==20&&Hot==S47LoopLedger::HotFramePay&&Paid==20+CloseWorkPay+FirstKindPay+S47LoopLedger::HotFramePay&&!S.SlipOpen()
   &&Slip.StartsWith(FString::Printf(TEXT("OPS PAY SLIP / FIELD PHOTOGRAPH / PAID $%d / $20 photo credit / +$%d close work / +$%d first landing site on file / +$5 hot frame"),Paid,int32(CloseWorkPay),int32(FirstKindPay)))
   &&Slip.EndsWith(S.AllowanceLine())&&S.CloseSlip(TEXT("X")).IsEmpty(),
   TEXT("LOOP-LEDGER: a registered field photograph is one stamped slip: its total, the photo credit, close work, the first of its kind, the hot frame, the allowance left"));
  // the night card's choice: Virgo A $2 more on the same card, and the night's odd take moved to it on the seed's days
  FS47FreeformSession V(nullptr);V.Begin(nullptr);V.TestLiveRules();V.AddDay(6);
  const int32 P1=V.Work.IndexOfByPredicate([](const FJob& X){return X.Day==6&&X.Slot==1&&X.bGenerated&&X.CaseTest<0;}),P2=V.Work.IndexOfByPredicate([](const FJob& X){return X.Day==6&&X.Slot==2&&X.bGenerated&&X.CaseTest<0;});
  bool bPay=false,bMoved=false;
  if(P1>=0&&P2>=0)
  {
   FJob& N=V.Work[P2];N.Source=2;const int32 Plain=V.JobPay(N);const bool bPlainCarry=V.OddCarries(V.Work[P1])&&!V.OddCarries(N); // day 6: the pulsar, as ever
   N.Source=3;FString Why;const int32 Virgo=V.JobPay(N);V.JobBonus(N,&Why);
   const bool bVirgoNight=S47LoopLedger::VirgoCarrier(V.JobSeed,6,1)==2;
   bPay=Virgo==Plain+S47LoopLedger::VirgoPay&&Why.Contains(TEXT("the Virgo A watch"));
   bMoved=bPlainCarry&&V.OddCarries(N)==bVirgoNight&&V.OddCarries(V.Work[P1])==!bVirgoNight;
  }
  Check(bPay&&bMoved,TEXT("LOOP-LEDGER: the Virgo A night card pays $2 more and, on the seed's nights, takes the night's odd take from the pulsar; hydrogen drift leaves it there"));
  S.Stop();V.Stop();
 }
 if(S47LoopLedger::On())
 { // PT160-LOOPS-20261121 (playtest d160): the hooks themselves, as a night 2 plays them
  // a. a routine card registered at OPS (RegisterComparison) gets one stamped slip: the card's rate, each bonus, no field allowance
  FS47FreeformSession R(nullptr);R.Begin(nullptr);R.Tutorial=0;R.TestLiveRules();R.AddDay(2);R.DayNumber=2;R.WorldClock=86400.+21*3600.;
  const int32 Card=R.Work.IndexOfByPredicate([](const FJob& X){return X.Day==2&&X.Slot==1&&X.bGenerated&&X.CaseTest<0;});
  bool bSlip=false;FString Slip;
  if(Card>=0)
  {
   FJob& J=R.Work[Card];J.Stage=EJobStage::Recorded;J.bAnomaly=false;J.RecordingSoundVersion=2;J.RecordingQuality=.95;J.SkyBy=1;R.Selected=Card;
   const int32 Cash0=R.Budget();TArray<FString> Parts;const int32 Bonus=R.JobBonus(J,nullptr,&Parts);
   const bool bReg=R.RegisterComparison(TEXT("normal"));Slip=R.LastSlip;const int32 Paid=R.Budget()-Cash0;
   bSlip=bReg&&Paid>0&&R.Work[Card].Stage==EJobStage::Filed&&!R.SlipOpen()&&Slip.StartsWith(FString::Printf(TEXT("OPS PAY SLIP / ROUTINE RESULT %s / PAID $%d / $%d the card's rate"),*R.Work[Card].Id,Paid,Paid-Bonus))
    &&Parts.Num()>=1&&Slip.Contains(Parts[0])&&!Slip.Contains(TEXT("llowance"))&&R.Feedback.Contains(TEXT("the pay is on the slip"));
  }
  Check(bSlip,*FString::Printf(TEXT("PT160: a routine card registered at OPS stamps one pay slip, its rate and each bonus on it: \"%s\""),*Slip));
  // b. the night card's choice is on the tonight note's card row from night 2, until the card is begun
  const int32 Third=R.Work.IndexOfByPredicate([](const FJob& X){return X.Day==2&&X.Slot==2&&X.bGenerated&&X.CaseTest<0;});
  bool bChoice=false;
  if(Third>=0)
  {
   R.Work[Third].Source=2;const FString Hi=R.ThirdCardChoice(R.Work[Third]);
   R.Selected=Third;const bool bChose=R.ChooseThird(true);const FString Vi=R.ThirdCardChoice(R.Work[Third]);
   R.Work[Third].Stage=EJobStage::Pointed;const FString Begun=R.ThirdCardChoice(R.Work[Third]);R.Work[Third].Stage=EJobStage::New;
   S47TonightNote::FIn In;In.bFreeform=true;In.Clock=R.WorldClock;S47TonightNote::FIn::FCard C;C.Id=R.Work[Third].Id;C.Source=TEXT("VIR A");C.Up=86400.+25.5*3600.;C.Shut=86400.+28*3600.;C.Pay=10;C.bNightWatch=true;C.Choice=Vi;In.Cards.Add(C);
   const S47TonightNote::FNote N=S47TonightNote::Build(In);
   bChoice=Hi.Contains(TEXT("Virgo A for $2 more"))&&bChose&&Vi.Contains(TEXT("hydrogen drift"))&&Begun.IsEmpty()
    &&N.Lines.ContainsByPredicate([&Vi](const S47TonightNote::FLine& L){return L.What.Contains(TEXT("Night watch card"))&&L.What.EndsWith(Vi);});
  }
  Check(bChoice,TEXT("PT160: from night 2 the night watch card's row says the other survey (Virgo A for $2 more, or hydrogen drift) and that it is chosen at OPS, until the card is begun"));
  R.Stop();
  // c. a print collected at the wet bench says the chemicals on the weekly sheet (BenchChemicals, the bench's own call)
  TArray<FS47AlbumShot> Shots;
  {FS47AlbumShot P;P.Id=TEXT("bench1");P.Clock=22.6*3600.;P.LabStage=3;Shots.Add(P);}
  {FS47AlbumShot P;P.Id=TEXT("town1");P.Clock=23*3600.;P.LabStage=3;P.bTownDev=true;Shots.Add(P);}
  {FS47AlbumShot P;P.Id=TEXT("wet1");P.Clock=23.5*3600.;P.LabStage=1;Shots.Add(P);}
  {FS47AlbumShot P;P.Id=TEXT("extra1");P.Clock=23.2*3600.;P.LabStage=3;P.bExtraFrame=true;Shots.Add(P);} // HORROR-IDEAS-20261106-10
  const FString Chem=BenchChemicals(Shots,TEXT("bench1"),8,true);
  Check(Chem==S47LoopLedger::ChemicalsLine(1)&&Chem.Contains(TEXT("-$2 on the weekly sheet"))&&BenchChemicals(Shots,TEXT("town1"),8,true).IsEmpty()&&BenchChemicals(Shots,TEXT("wet1"),8,true).IsEmpty()
   &&BenchChemicals(Shots,TEXT("bench1"),15,true).IsEmpty()&&BenchChemicals(Shots,TEXT("bench1"),8,false).IsEmpty()&&BenchChemicals(Shots,TEXT("extra1"),8,true).IsEmpty()&&WeekPrintsIn(Shots,1)==1,
   *FString::Printf(TEXT("PT160: the night 1 print collected at the wet bench says \"%s\"; a town print, one still wet, a week already reviewed, the frame nobody exposed: nothing"),*Chem));
 }
 { // 4: NOW's TONIGHT row: Ward's reply when nothing is out there; first in Tasks()
  FS47FreeformSession S(nullptr);S.Begin(nullptr);S.TestLiveRules();S.WorldClock=Night3+23*3600.;S.DayNumber=3;
  const bool bNone=S.TonightRow().IsEmpty();
  const int32 Jar=S.Samples.Take(S47Samples::EKind::Soil,S47Samples::ETrace::Ordinary,TEXT("src.x"),TEXT("src.x"),TEXT("the dry wash"),0,0,S.WorldClock,3);S.Samples.BringIn();
  FString W;S.ReadJar(Jar,W);
  FString What;const FString Row=S.TonightRow(&What);const TArray<FS47Task> T=S.Tasks();
  Check(What==S.WardDueRow()&&!What.IsEmpty(),TEXT("LOOP-R3A: TONIGHT says which row it names, so that Tasks() does not list the mission's row twice"));
  Check(bNone&&Row==TEXT("TONIGHT / ")+S.WardDueRow()&&T.Num()>0&&T[0].Text==Row,TEXT("NOW starts with one TONIGHT row, Ward's reply when nothing in the field is up"));
  S.Stop();
 }
 return bOk;
}
