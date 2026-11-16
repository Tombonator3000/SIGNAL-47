#include "S47Freeform.h"
#include "S47Audio.h"
#include "S47EventPlaces.h"
#include "S47FieldPay.h"
#include "S47FieldSamples.h"
#include "S47FieldSources.h"
#include "S47FreeformDirector.h"
#include "S47Happenings.h"
#include "S47Mail.h"
#include "S47Main.h"
#include "S47Openings.h"
#include "S47Places.h"
#include "S47Story.h"
#include "S47UI.h"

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
 if(Paid>0&&M&&M->UI)M->UI->Toast(FString::Printf(TEXT("The first %s on file: Dr. Ward's office adds $%d, outside the field allowance."),*FirstKindTitle(Key),Paid),5);
 return Paid;
}
int32 FS47FreeformSession::EarnOutside(int32 Amount,const TCHAR* Kind)
{
 if(Amount<=0)return 0;
 PayAs=EPayAs::Outside;Earn(Amount);PayAs=EPayAs::Desk;
 UE_LOG(LogTemp,Display,TEXT("S47: outside the allowance: %s $%d"),Kind?Kind:TEXT("?"),Amount);
 return Amount;
}
FString FS47FreeformSession::AllowanceLine() const
{
 return FString::Printf(TEXT("Allowance $%d of $%d left this week."),SideLeftThisWeek(),int32(SideCap));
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
 if(Was.Total()<=0)return false;
 const FString Text=MorningSheetText(Was);
 RecordEvidence(FString::Printf(TEXT("morning-sheet-%d"),Was.Night),Text);
 if(M&&M->UI)M->UI->Toast(FString::Printf(TEXT("08:00. Night %d paid $%d: cards $%d, field $%d, Ward $%d%s. The sheet is in your notebook."),Was.Night,Was.Total(),Was.Desk,Was.Field+Was.Outside,Was.Ward,
  Was.Held>0?*FString::Printf(TEXT(", $%d held against credit"),Was.Held):TEXT("")),7);
 UE_LOG(LogTemp,Display,TEXT("S47: morning sheet night %d: desk %d field %d ward %d outside %d held %d"),Was.Night,Was.Desk,Was.Field,Was.Ward,Was.Outside,Was.Held);
 return true;
}

// ---------- the catalog opened ----------
bool FS47FreeformSession::KitOpenedByField(const FString& Id)
{
 for(const TCHAR* F:{TEXT("cot"),TEXT("magnetometer"),TEXT("film"),TEXT("geiger_tube"),TEXT("truck_tires"),TEXT("truck_rack"),TEXT("truck_tank"),TEXT("truck_engine"),TEXT("field_recorder"),TEXT("night_camera"),TEXT("rdf")})
  if(Id==F)return true;
 return false;
}
FString FS47FreeformSession::NewOnCatalogLine(const FString& Title,int32 Price,bool bField)
{
 return FString::Printf(TEXT("NEW ON THE CATALOG: %s, $%d%s"),*Title,Price,bField?TEXT(" - your field record opened it."):TEXT("."));
}
int32 FS47FreeformSession::StepKitOpenings()
{
 TArray<FString> Now;
 for(const FS47KitOffer& O:FS47Openings::Defs())if(!HasKit(O.Id)&&KitWaits(O.Id).IsEmpty())Now.Add(O.Id);
 if(!bKitOpenedKnown){bKitOpenedKnown=true;for(const FString& Id:Now)KitOpened.Add(Id);return 0;} // a new game or an older save: no word for what is open already
 int32 Said=0;
 for(const FString& Id:Now)
 {
  if(KitOpened.Contains(Id)||KitOpened.Num()>=64)continue;
  KitOpened.Add(Id);
  const FS47KitOffer* O=FS47Openings::Def(Id);if(!O)continue;
  const FString Line=NewOnCatalogLine(O->Title,KitPrice(Id),KitOpenedByField(Id));
  RecordEvidence(TEXT("catalog-open.")+Id,Line);
  if(M&&M->UI)M->UI->Toast(Line,6);
  if(Mail&&Mail->Live()){FS47Mail::FPiece P;P.Id=TEXT("catalog-new:")+Id;P.Kind=TEXT("letter");P.Ref=FString::Printf(TEXT("Western Surplus: new on the catalog, %s"),O->Title);P.Text=Line;Mail->Post(P);}
  UE_LOG(LogTemp,Display,TEXT("S47: catalog: %s opened, said once"),*Id);
  ++Said;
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
  if(const FS47KitOffer* O=FS47Openings::Def(Id))return FString(O->Title).ToLower();
 }
 return FString();
}
FString FS47FreeformSession::TonightRow() const
{
 if(!RulesLive())return FString();
 FVector2D Me;const bool bMe=EventPlaces&&EventPlaces->PlayerRoad(Me);
 const auto Far=[&](double X,double Z)->FString
 {
  if(!bMe||!FMath::IsFinite(X)||!FMath::IsFinite(Z))return FString();
  const double Mi=FVector2D(X-Me.X,Z-Me.Y).Size()/1609.34;
  return Mi<.1?FString(TEXT("here")):FString::Printf(TEXT("%.1f mi"),Mi);
 };
 FString What,Dist;bool bField=true;
 if(Director)for(const TPair<FString,bool>& Row:Director->MissionRows())if(!Row.Value)
 {
  What=Row.Key;double X=0,Z=0;FString T;if(Director->MissionMark(X,Z,T))Dist=Far(X,Z);break;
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
 FString Gives;
 if(bField)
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
 KitOpenLook-=Dt;if(KitOpenLook>0)return;KitOpenLook=1.5;
 StepKitOpenings();
}

// ---------- self-tests ----------
bool FS47FreeformSession::RewardsSelfTest(TArray<FString>& Lines)
{
 bool bOk=true;
 const auto Check=[&bOk,&Lines](bool bGood,const TCHAR* Name){bOk&=bGood;Lines.Add(FString(bGood?TEXT("PASS "):TEXT("FAIL "))+TEXT("LOOP-R2A: ")+Name);};
 const double Night3=2*86400.;
 { // 1: the first of each kind once, outside the cap; the cap stays $35
  Check(FirstKindKey(TEXT("landing"),TEXT("photo"))==TEXT("landing")&&FirstKindKey(TEXT("carcass"),TEXT("photo"))==TEXT("carcass")&&FirstKindKey(TEXT("stranded_rv"),TEXT("witness"))==TEXT("rv")
   &&FirstKindKey(FString(),TEXT("sample-ground"))==TEXT("jar")&&FirstKindKey(FString(),TEXT("logger"))==TEXT("logger")&&FirstKindKey(TEXT("dusk_orb"),TEXT("photo")).IsEmpty()&&FirstKindKey(FString(),TEXT("followup")).IsEmpty(),
   TEXT("the five kinds of source: landing, carcass, camper, jar, logger; nothing else"));
  FS47FreeformSession S(nullptr);S.Begin(nullptr);S.TestLiveRules();S.WorldClock=Night3+23*3600.;S.DayNumber=3;
  const FString Src=S.FieldSources.Ensure(3,TEXT("landing"),TEXT("the dry wash"),812,-1440,Night3+22*3600.,Night3+23*3600.);
  const int32 Cash0=S.Budget();
  const int32 A=S.EarnFieldFor(20,TEXT("photo credit"),Src,TEXT("photo")),B=S.EarnFieldFor(20,TEXT("photo credit"),TEXT("src.n4.1"),TEXT("photo"));
  S.SidePaid=SideCap;S.SideWeek=1;
  const int32 Cash1=S.Budget();const int32 C=S.EarnFieldFor(6,TEXT("field logger"),TEXT("tape_9"),TEXT("logger"));
  const bool bOutside=C==0&&S.Budget()==Cash1+FirstKindPay&&S.FieldPay.HasFirst(TEXT("logger"));
  const int32 Cash2=S.Budget();const int32 D=S.EarnFieldFor(6,TEXT("field logger"),TEXT("tape_10"),TEXT("logger"));
  Check(A==20&&B==15&&S.Budget()-Cash0==35+2*FirstKindPay&&S.FieldPay.HasFirst(TEXT("landing"))&&bOutside&&D==0&&S.Budget()==Cash2&&S.FirstKindsPaid()==2*FirstKindPay,
   TEXT("the first landing and the first recording pay $15 each outside the $35 allowance, also with the allowance used up; the second pays nothing more"));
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
 { // 3: the allowance line, the night's tally and the morning sheet at 08:00
  FS47FreeformSession S(nullptr);S.Begin(nullptr);S.TestLiveRules();S.WorldClock=Night3+22*3600.;S.DayNumber=3;
  S.Earn(20);S.EarnSide(8,TEXT("sample to Dr. Ward"));S.EarnSide(5,TEXT("photo credit"));S.EarnOutside(15,TEXT("first"));S.Loan=4;S.Earn(10);
  const FNightPay P=S.NightPay;
  const bool bLine=S.AllowanceLine()==FString::Printf(TEXT("Allowance $%d of $35 left this week."),35-13);
  const bool bQuiet=!S.StepMorningSheet();
  S.WorldClock=Night3+32*3600.+30;S.DayNumber=4;
  const bool bSheet=S.StepMorningSheet()&&S.HasFinding(TEXT("morning-sheet-3"))&&S.FindingText(TEXT("morning-sheet-3")).Contains(TEXT("The night paid $58 in all."))&&!S.StepMorningSheet();
  Check(bLine&&P.Night==3&&P.Desk==30&&P.Ward==8&&P.Field==5&&P.Outside==15&&P.Held==4&&bQuiet&&bSheet&&S47Dossier::LintWords({MorningSheetText(P),S.AllowanceLine()}).IsEmpty(),
   TEXT("the night's pay is counted by kind (cards, field, Ward, outside, held credit) and summed once on the morning sheet at 08:00"));
  S.Stop();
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
  S.Stop();Back.Stop();Old.Stop();
 }
 { // 4: NOW's TONIGHT row: Ward's reply when nothing is out there; first in Tasks()
  FS47FreeformSession S(nullptr);S.Begin(nullptr);S.TestLiveRules();S.WorldClock=Night3+23*3600.;S.DayNumber=3;
  const bool bNone=S.TonightRow().IsEmpty();
  const int32 Jar=S.Samples.Take(S47Samples::EKind::Soil,S47Samples::ETrace::Ordinary,TEXT("src.x"),TEXT("src.x"),TEXT("the dry wash"),0,0,S.WorldClock,3);S.Samples.BringIn();
  FString W;S.ReadJar(Jar,W);
  const FString Row=S.TonightRow();const TArray<FS47Task> T=S.Tasks();
  Check(bNone&&Row==TEXT("TONIGHT / ")+S.WardDueRow()&&T.Num()>0&&T[0].Text==Row,TEXT("NOW starts with one TONIGHT row, Ward's reply when nothing in the field is up"));
  S.Stop();
 }
 return bOk;
}
