// MISSION-SAUCER-20261116: «The ring at Saucer Rock» (S47MissionRock.h).
#include "S47MissionRock.h"
#include "S47MissionMine.h"
#include "S47MissionAlderete.h"
#include "S47Main.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47Places.h"
#include "S47OpenLand.h"
#include "S47Predecessor.h"
#include "S47Web.h"
#include "S47World.h"
#include "S47Walker.h"
#include "S47UI.h"
#include "S47Audio.h"
#include "S47FieldRadio.h"
#include "S47Omen.h"
#include "S47Night.h"
#include "S47Flashlight.h"
#include "S47Script.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47MissionRock,Log,All);

namespace S47MRock
{
 const FString Saro(TEXT("saro"));
 const FVector2D SaroRoad(31,-281);
 double NightHour(double Clock){const double H=FMath::Fmod(FMath::Max(0.,Clock),86400.)/3600.;return H<12?H+24:H;}
 bool IsNight(double Clock){const double H=FMath::Fmod(FMath::Max(0.,Clock),86400.)/3600.;return H>=19||H<6;}
 FString Clock(double At)
 {
  const int32 S=int32(FMath::Fmod(FMath::Max(0.,At),86400.));int32 H=S/3600,Mi=(S/60)%60;
  if(Mi==47)Mi=48; // (never a clock that prints 47)
  return FString::Printf(TEXT("%02d:%02d"),H,Mi);
 }
 // The reading's beats, seconds into it.
 constexpr double BNeedle=1.5,BHush=6,BSand=11,BDown=17;
 namespace Say
 {
  const TCHAR* RowSignal=TEXT("Cairn on the rise: take the magnetometer up there for a heading on the slow swing, or wait for the SARO log (no field credit)");
  const TCHAR* RowRock=TEXT("Saucer Rock: the needle leans out there. Go and look at the ring of stones");
  const TCHAR* RowReading=TEXT("Saucer Rock: take a magnetometer reading from the edge of the ring. Do not step inside it");
  const TCHAR* RowReadingUp=TEXT("Saucer Rock: hold the magnetometer still and stay where you are");
  const TCHAR* RowReport=TEXT("SARO: hand in the Saucer Rock field report");
  const TCHAR* Opens=TEXT("SARO LOG / A slow swing on the main beam, south and west, the same shape three times. A magnetometer on the cairn would give it a heading. Marked on your map.");
  const TCHAR* DaleOpens=TEXT("That swing on your log. You've got the survey needle now, so take it up to the cairn and see where it leans. Look, don't touch. There's pay in it.");
  const TCHAR* Cairn=TEXT("MAGNETOMETER / On the cairn the needle does not settle on the post. It leans south-southwest and stays there, toward Saucer Rock. Circled on your map. Nothing more to do at the cairn.");
  FString Log(const FString& At){return FString::Printf(TEXT("SARO LOG / %s: the slow swing again, three times. Somebody at the plotter puts it on Saucer Rock. Circled on your map. No field credit."),*At);}
  const TCHAR* Ring=TEXT("The ring of stones round the foot of the rock, the sand inside swept smooth. Nothing has crossed it, not a lizard. Under one stone, a strip of orange survey flagging, pinned flat.");
  const TCHAR* RingTag=TEXT(" The same flagging as the stake off the track that was on nobody's job.");
  const TCHAR* RingNext=TEXT(" Take a reading from the edge of the ring, a few steps off the rock.");
  const TCHAR* Needle=TEXT("MAGNETOMETER / The needle leaves the rock. It settles on the middle of the ring, where there is nothing.");
  const TCHAR* Hush=TEXT("The crickets stop. All of them at once, out to the road.");
  const TCHAR* Sand=TEXT("Inside the ring the swept sand moves. A circle of it, slow, the way water moves when something is set down in it.");
  const TCHAR* Down=TEXT("MAGNETOMETER / Hard over, then nothing. The needle points straight down and stays there.");
  const TCHAR* Done=TEXT("The crickets start again, a few at a time. The sand is smooth. The reading is on the card.");
  const TCHAR* Left=TEXT("You step back from the ring. The needle swings home to the rock.");
  const TCHAR* Dawn=TEXT("First light. A rock, a ring of stones, cans.");
  const TCHAR* NoTool=TEXT("Without the magnetometer there is nothing here to read.");
  // LOOP-R6B-20261116 (sekvenstest 3): once, the night it would open but for the needle
  const TCHAR* NoToolDale=TEXT("There's something on your log tonight, a slow swing, south and west. But without a survey magnetometer there's no line to it. Stores has one.");
  const TCHAR* NoToolOps=TEXT("SARO LOG / A slow swing on the main beam, south and west. Without a survey magnetometer there is no line to it. The stores list at OPS has one.");
  FString Report(int32 Night,const FString& Follow,bool bRead,bool bTag)
  {
   FString T=FString::Printf(TEXT("FIELD REPORT / SAUCER ROCK / NIGHT %d\nSTATUS: COMPLETE\n"),Night);
   T+=FString::Printf(TEXT("Signal: a slow swing on the main beam, three times, put on Saucer Rock. %s\n"),*Follow);
   T+=TEXT("Site: a ring of stones round the foot of the rock, the sand inside swept. Orange survey flagging under one stone.\n");
   if(bRead)T+=TEXT("Magnetometer from the edge of the ring: the needle off the rock onto the middle of the ring, then straight down. The insects stopped during the reading. The sand inside the ring moved. Nothing was seen.\n");
   if(bTag)T+=TEXT("The flagging matches the stake off the track.\n");
   T+=TEXT("Filed. The ring was not entered.");
   return T;
  }
  const TCHAR* Filed=TEXT("Field report filed: Saucer Rock.");
  FString ReportPaid(int32 Paid){return FString::Printf(TEXT("$%d outside the field allowance."),Paid);}
 }
}

const FS47MissionDef& FS47MissionRock::Def()
{
 static const FS47MissionDef D=[]
 {
  using namespace S47MRock::Say;
  FS47MissionDef Out;Out.Id=TEXT("saucer");Out.Title=TEXT("The ring at Saucer Rock");Out.FirstPhase=TEXT("signal");
  Out.Phases={
   {TEXT("signal"),RowSignal,TEXT("cairn"),TEXT("a heading with the magnetometer")},
   {TEXT("rock"),RowRock,TEXT("rock"),TEXT("the needle leans here")},
   {TEXT("reading"),RowReading,TEXT("edge"),TEXT("read the ring from here")},
   {TEXT("report"),RowReport,TEXT("saro"),TEXT("hand in the report")},
   {TEXT("done"),FString(),FString(),FString()}};
  const auto Add=[&Out](const TCHAR* Id,TArray<FString> Phases,const TCHAR* Anchor,double Radius,double Leave,double Seconds,bool bDramatic,const TCHAR* Then)->FS47MissionScene&
  {FS47MissionScene S;S.Id=Id;S.Phases=MoveTemp(Phases);S.Anchor=Anchor;S.Radius=Radius;S.Leave=Leave;S.Seconds=Seconds;S.bDramatic=bDramatic;S.Then=Then;return Out.Scenes.Add_GetRef(MoveTemp(S));};
  Add(TEXT("followup_cairn"),{TEXT("signal")},TEXT("cairn"),30,120,5,false,TEXT("rock")).bOnce=true;
  Add(TEXT("followup_log"),{TEXT("signal")},TEXT("saro"),60,160,1,false,TEXT("rock")).bOnce=true;
  Add(TEXT("ring"),{TEXT("rock")},TEXT("rock"),25,90,4,false,TEXT("reading")).bOnce=true;
  Add(TEXT("reading"),{TEXT("reading")},TEXT("edge"),9,40,ReadSeconds,true,TEXT("report"));
  Out.LastPhase=TEXT("done");
  Out.Places={{TEXT("cairn"),{TEXT("followup")}},{TEXT("saucer_rock"),{TEXT("ring"),TEXT("reading")}}};
  return Out;
 }();
 return D;
}

void FS47MissionRock::Begin(const S47J::FObj& Saved){St.Load(Saved,Def());bOn=true;bReportArmed=false;Beat=0;DaleIn=0;}
void FS47MissionRock::Stop(){bOn=false;St.Active.Empty();St.Pending.Empty();Beat=0;DaleIn=0;}

bool FS47MissionRock::HasTool() const{return M&&M->Freeform&&M->Freeform->HasKit(Tool());}
bool FS47MissionRock::AnchorAt(const FString& A,FVector2D& Out) const
{
 if(A==TEXT("saro")){Out=S47MRock::SaroRoad;return true;}
 const bool bEdge=A==TEXT("edge");
 const FString Place=bEdge||A==TEXT("rock")?FString(TEXT("saucer_rock")):A;
 const FS47Places::FDef* D=FS47Places::Def(Place);if(!D)return false;
 double X=D->X,Z=D->Z;
 if(M&&M->Freeform&&M->Freeform->Places)M->Freeform->Places->Spot(Place,X,Z);
 Out=FVector2D(X,Z)+(bEdge?EdgeOff():FVector2D::ZeroVector);
 return true;
}
bool FS47MissionRock::RoadPos(FVector2D& Out) const
{
 if(!M||!M->Player||!M->Web)return false;double X=0,Z=0;
 if(!S47OpenLand::RoadOf(M->Web->Area(),M->Player->Pos.X,M->Player->Pos.Z,X,Z))return false;
 Out=FVector2D(X,Z);return true;
}
bool FS47MissionRock::Near(const FString& A,double R) const
{
 FVector2D P,At;if(!RoadPos(P)||!AnchorAt(A,At))return false;
 if(A==TEXT("saro")&&M->Web->Area()!=S47MRock::Saro)return false;
 return FVector2D::Distance(P,At)<=R;
}
bool FS47MissionRock::InSaroRoom() const
{
 return M&&M->Web&&M->Player&&M->Web->Area()==S47MRock::Saro&&M->Web->Rect(TEXT("room.bounds")).Contains(M->Player->Pos)&&!M->Player->OnRoof(); // (LADDERS-20261126: not on its roof)
}
bool FS47MissionRock::LogGate(double Clock,int32 Night,int32 OpenedNight)
{
 return S47MRock::NightHour(Clock)>=(Night<=OpenedNight?LogFirstNight:LogLater);
}

void FS47MissionRock::Step(double Dt,int32 MineLevel,int32 MineNight,bool bOtherOpen)
{
 if(!bOn||!M||!M->Freeform||!M->Freeform->Active()||!FMath::IsFinite(Dt)||Dt<0)return;
 const double Clock=M->Freeform->Clock();
 FS47MissionFacts F;F.Clock=Clock;F.Night=FS47FreeformSession::NightOf(Clock);F.bNight=S47MRock::IsNight(Clock);
 F.bDriving=M->World&&M->World->bDriving;
 F.bOpen=!M->Freeform->InTutorial()&&Opens(F.Night,S47MRock::NightHour(Clock),MineLevel,MineNight,bOtherOpen,HasTool());
 F.bBusy=M->Freeform->Director&&M->Freeform->Director->OtherDramaticHere(); // MISSION-WAIT-PLACE-20261117
 F.Near=[this](const FString& A,double R){return Near(A,R);};
 F.Gate=[this,Clock,Night=F.Night](const FS47MissionScene& Sc)->bool
 {
  if(Sc.Id==TEXT("followup_log"))return LogGate(Clock,Night,int32(St.Var(TEXT("openNight"),Night)));
  if(Sc.Id==TEXT("followup_cairn")||Sc.Id==TEXT("reading"))return HasTool(); // the needle is what reads it
  return true;
 };
 // LOOP-R6B-20261116 (sekvenstest 3): the night it would open but for the needle, the word once
 if(St.Phase.IsEmpty()&&!M->Freeform->InTutorial()&&ToolWord(F.Night,S47MRock::NightHour(Clock),MineLevel,MineNight,bOtherOpen,HasTool(),St.Var(TEXT("toolTold"))>0))
 {
  St.Vars.Add(TEXT("toolTold"),F.Night);
  if(M->FieldRadio&&M->FieldRadio->HearsDale())M->FieldRadio->Message(FString(TEXT("DALE: "))+S47MRock::Say::NoToolDale);
  else Toast(S47MRock::Say::NoToolOps,8);
  UE_LOG(LogS47MissionRock,Display,TEXT("S47 mission saucer: no magnetometer on night %d: told once, NEXT points at it"),F.Night);
  M->RequestAutosave();
 }
 const FString PhaseWas=St.Phase;
 FString Sc;const ES47MissionStep R=S47Mission::Step(Def(),St,F,Dt,Sc);
 if(PhaseWas.IsEmpty()&&!St.Phase.IsEmpty())
 {
  St.Vars.Add(TEXT("openNight"),F.Night);
  UE_LOG(LogS47MissionRock,Display,TEXT("S47 mission saucer: opens (night %d, %s; Esperanza's report night %d)"),F.Night,*S47MRock::Clock(Clock),MineNight);
  Toast(S47MRock::Say::Opens,8);
  DaleIn=DaleAfter; // as Alderete's (LOOP-R3A): Dale after the log's toast, never over it
 }
 if(DaleIn>0&&(DaleIn-=Dt)<=0)
 {
  DaleIn=0;
  if(M->FieldRadio&&M->FieldRadio->HearsDale())M->FieldRadio->Message(FString(TEXT("DALE: "))+S47MRock::Say::DaleOpens);
 }
 switch(R)
 {
 case ES47MissionStep::Started:Begun(Sc);break;
 case ES47MissionStep::Ended:Ended(Sc,true);break;
 case ES47MissionStep::Interrupted:
  if(Sc==TEXT("reading"))Toast(F.bNight?S47MRock::Say::Left:S47MRock::Say::Dawn,5);
  Ended(Sc,false);break;
 default:break;
 }
 if(St.Active==TEXT("reading"))Scene();
 Report();
 if(St.Phase!=PhaseWas){UE_LOG(LogS47MissionRock,Display,TEXT("S47 mission saucer: phase %s -> %s"),*PhaseWas,*St.Phase);M->RequestAutosave();}
}
void FS47MissionRock::Begun(const FString& Sc)
{
 UE_LOG(LogS47MissionRock,Display,TEXT("S47 mission saucer: scene %s starts at %s"),*Sc,*S47MRock::Clock(M->Freeform->Clock()));
 Beat=0;
 if((Sc==TEXT("followup_cairn")||Sc==TEXT("followup_log"))&&M->Audio)
 {
  // the slow swing: three long, falling tones (the needle's own beep, slowed)
  for(int32 I=0;I<3;++I)M->Audio->Beep(820.f-I*90.f,.3f,.045f,.4f+I*.9f);
 }
 M->RequestAutosave();
}
void FS47MissionRock::Ended(const FString& Sc,bool bWhole)
{
 const double Now=M->Freeform->Clock();const int32 Night=FS47FreeformSession::NightOf(Now);
 UE_LOG(LogS47MissionRock,Display,TEXT("S47 mission saucer: scene %s %s at %s (phase %s)"),*Sc,bWhole?TEXT("ends"):TEXT("interrupted"),*S47MRock::Clock(Now),*St.Phase);
 if(!bWhole){Beat=0;return;}
 if(Sc==TEXT("followup_cairn")||Sc==TEXT("followup_log"))
 {
  const bool bField=Sc==TEXT("followup_cairn");
  FS47MissionEvidence E;E.Id=TEXT("followup");E.Kind=bField?TEXT("field"):TEXT("log");E.Night=Night;E.Clock=Now;E.Where=bField?TEXT("cairn"):TEXT("saro");St.Note(E);
  const FString Words=bField?FString(S47MRock::Say::Cairn):S47MRock::Say::Log(S47MRock::Clock(Now));
  Toast(Words,8);Record(TEXT("saucer-followup"),Words);
 }
 if(Sc==TEXT("ring"))
 {
  const bool bTag=M->Freeform->Predecessor&&M->Freeform->Predecessor->Found(TEXT("tag_stake"));
  const FString Words=FString(S47MRock::Say::Ring)+(bTag?S47MRock::Say::RingTag:TEXT(""))+S47MRock::Say::RingNext;
  Toast(Words,9);Record(TEXT("saucer-ring"),Words);
 }
 if(Sc==TEXT("reading"))
 {
  FS47MissionEvidence E;E.Id=TEXT("reading");E.Kind=TEXT("field");E.Night=Night;E.Clock=Now;E.Where=TEXT("edge");St.Note(E);
  Record(TEXT("saucer-reading"),FString::Printf(TEXT("Magnetometer at the edge of the ring at Saucer Rock, %s, night %d: off the rock onto the middle of the ring, then straight down. The insects stopped during it, and the swept sand moved."),*S47MRock::Clock(Now),Night));
  FString Pay;
  if(St.Var(TEXT("readingPaid"))<=0&&St.Credit(TEXT("mission.saucer.reading")))
  {
   St.Vars.Add(TEXT("readingPaid"),1);
   FS47FreeformSession::EFieldPay Why=FS47FreeformSession::EFieldPay::Paid;
   const int32 Paid=M->Freeform->EarnFieldFor(ReadingPay,TEXT("magnetometer reading"),TEXT("mission.saucer"),TEXT("reading"),&Why);
   const int32 Close=M->Freeform->EarnOutside(FS47FreeformSession::CloseWorkPay,TEXT("close work"));
   Pay=TEXT(" ")+FS47FreeformSession::FieldPayLine(Paid,Why)+FString::Printf(TEXT(" +$%d close work."),Close);
  }
  Toast(FString(S47MRock::Say::Done)+Pay,7);
 }
 Beat=0;M->RequestAutosave();
}
void FS47MissionRock::Scene()
{
 const double T=St.ActiveAge;
 if(Beat<1&&T>=S47MRock::BNeedle)
 {
  Beat=1;Toast(S47MRock::Say::Needle,5);
  if(M->Audio)for(int32 I=0;I<4;++I)M->Audio->Beep(1040.f,.07f,.05f,float(I)*.6f);
 }
 if(Beat<2&&T>=S47MRock::BHush)
 {
  Beat=2;Toast(S47MRock::Say::Hush,5);
  // The night's own signs (FS47Omen): the crickets, the animals, the lamp and the walkie answer it as they answer everything else.
  if(M->Omen&&M->Player)
  {
   FS47OmenSource S;S.Id=TEXT("mission:saucer");S.Severity=.6;S.bComing=false;S.At=M->Player->Pos+FVector(5,0,3);S.Reach=40;
   M->Omen->Post(S,S47MRock::BDown-S47MRock::BHush+4);
  }
 }
 if(Beat<3&&T>=S47MRock::BSand)
 {
  Beat=3;Toast(S47MRock::Say::Sand,6);
  if(M->Audio)M->Audio->Beep(62.f,3.2f,.06f);
  if(M->Night&&M->Night->Flashlight)M->Night->Flashlight->Flicker(.8,TEXT("mission"));
  UE_LOG(LogS47MissionRock,Display,TEXT("S47 mission saucer: the sand in the ring moves"));
 }
 if(Beat<4&&T>=S47MRock::BDown)
 {
  Beat=4;Toast(S47MRock::Say::Down,5);
  if(M->Audio)M->Audio->Beep(1400.f,.9f,.05f);
 }
}
void FS47MissionRock::Report()
{
 if(!InSaroRoom()){bReportArmed=true;return;} // as Alderete's: coming back in files it, being loaded in does not
 if(!bReportArmed||!St.Active.IsEmpty()||St.Phase!=TEXT("report"))return;
 const double Now=M->Freeform->Clock();const int32 Night=FS47FreeformSession::NightOf(Now);
 const FS47MissionEvidence* F=St.Find(TEXT("followup"));
 const FString Follow=!F?FString(TEXT("No heading on file.")):F->Kind==TEXT("field")?FString::Printf(TEXT("Heading by magnetometer at the cairn, %s."),*S47MRock::Clock(F->Clock))
  :FString::Printf(TEXT("Heading in the SARO log, %s. No field credit."),*S47MRock::Clock(F->Clock));
 const bool bTag=M->Freeform->Predecessor&&M->Freeform->Predecessor->Found(TEXT("tag_stake"));
 {const bool bNew=!M->Freeform->HasFinding(TEXT("saucer-report"));Record(TEXT("saucer-report"),S47MRock::Say::Report(Night,Follow,St.Find(TEXT("reading"))!=nullptr,bTag));if(bNew)M->Freeform->MissionFiled(TEXT("The Saucer Rock report"));} // FEEL-TIERS-20261117
 St.ReportLevel=2;St.ReportNight=Night;St.Phase=TEXT("done");
 FString Pay;
 if(St.Var(TEXT("reportPaid"))<=0){St.Vars.Add(TEXT("reportPaid"),1);Pay=TEXT(" ")+S47MRock::Say::ReportPaid(M->Freeform->EarnOutside(ReportPay,TEXT("Saucer Rock report")));}
 Toast(FString(S47MRock::Say::Filed)+Pay,7);
 UE_LOG(LogS47MissionRock,Display,TEXT("S47 mission saucer: report filed, night %d"),Night);
 M->RequestAutosave();
}
bool FS47MissionRock::HoldsSlot() const
{
 if(!bOn||!M||!M->Freeform||St.Active.IsEmpty())return false;
 FS47MissionFacts F;F.bDriving=M->World&&M->World->bDriving;F.Near=[this](const FString& A,double R){return Near(A,R);};
 return S47Mission::HoldsSlot(Def(),St,F);
}
void FS47MissionRock::EndForRest()
{
 if(St.Active.IsEmpty()||!M||!M->Freeform)return;
 const FString Was=St.Active;S47Mission::End(Def(),St,false,FS47FreeformSession::NightOf(M->Freeform->Clock()));Ended(Was,false);
}
TArray<TPair<FString,bool>> FS47MissionRock::Rows() const
{
 TArray<TPair<FString,bool>> Out;
 if(!bOn||St.Phase.IsEmpty())return Out;
 if(St.Active==TEXT("reading")){Out.Add({S47MRock::Say::RowReadingUp,false});return Out;}
 if(const FS47MissionPhase* P=Def().Phase(St.Phase))if(!P->Row.IsEmpty())Out.Add({P->Row,false});
 return Out;
}
bool FS47MissionRock::Mark(double& X,double& Z,FString& Text) const
{
 if(!bOn||St.Phase.IsEmpty())return false;
 const FS47MissionPhase* P=Def().Phase(St.Phase);if(!P||P->Mark.IsEmpty())return false;
 FVector2D At;if(!AnchorAt(P->Mark,At))return false;
 X=At.X;Z=At.Y;Text=P->MarkText;return true;
}
TArray<FString> FS47MissionRock::HeldPlaces(int32 Night) const{return bOn?S47Mission::HeldPlaces(Def(),St,Night):TArray<FString>();}
void FS47MissionRock::Toast(const FString& Text,double Secs) const{if(M&&M->UI)M->UI->Toast(Text,float(Secs));}
void FS47MissionRock::Record(const FString& Key,const FString& Text) const{if(M&&M->Freeform&&!M->Freeform->HasFinding(Key))M->Freeform->RecordEvidence(Key,Text);}

FString FS47MissionRock::ToolNext(int32 Price,const FString& Waits)
{
 return FString::Printf(TEXT("NEXT / SURVEY MAGNETOMETER, $%d. THE SLOW SWING ON THE LOG HAS NO LINE WITHOUT IT. %s"),Price,
  Waits.IsEmpty()?TEXT("ON THE STORES LIST AT OPS."):*(TEXT("WAITS FOR ")+Waits.ToUpper()+TEXT(".")));
}
bool FS47MissionRock::SelfTest(TArray<FString>& Lines)
{
 bool bAll=true;
 const auto Check=[&](bool b,const FString& What){bAll&=b;Lines.Add(FString::Printf(TEXT("%s S47MissionRock: MISSION-SAUCER-20261116 %s"),b?TEXT("PASS"):TEXT("FAIL"),*What));};
 const FS47MissionDef& D=Def();
 {
  bool bLinks=D.Phase(D.FirstPhase)!=nullptr&&D.Phase(D.LastPhase)!=nullptr;
  for(const FS47MissionScene& S:D.Scenes){for(const FString& P:S.Phases)bLinks&=D.Phase(P)!=nullptr;bLinks&=S.Then.IsEmpty()||D.Phase(S.Then)!=nullptr;}
  bool bPlaces=FS47Places::Def(TEXT("saucer_rock"))&&FS47Places::Def(TEXT("cairn"));
  for(const FS47MissionPlace& P:D.Places)bPlaces&=FS47Places::Def(P.Id)!=nullptr;
  Check(bLinks&&bPlaces&&D.Id!=FS47Missions::Def().Id&&D.Id!=FS47MissionMine::Def().Id,TEXT("its own name; signal, place, vantage, report at the cairn and Saucer Rock"));
 }
 { // the prerequisites: the Esperanza report, the night after it, night 9 or later, from 20:00, the magnetometer, no other mission open
  bool b=true;
  for(int32 MN=3;MN<=12;++MN)
  {
   const int32 N=FMath::Max(FirstNight,MN+1);
   b&=Opens(N,22,2,MN,false,true)&&Opens(N,22,1,MN,false,true);
   b&=!Opens(N,22,0,0,false,true);                 // no report: never
   b&=!Opens(N,22,2,MN,false,false);               // no magnetometer: never
   b&=!Opens(N,22,2,MN,true,true);                 // another mission open: waits
   b&=!Opens(MN,22,2,MN,false,true);               // not the night the report is filed
   b&=!Opens(N,19.5,2,MN,false,true)&&Opens(N,25,2,MN,false,true)&&!Opens(N,31,2,MN,false,true);
  }
  b&=!Opens(8,22,2,4,false,true)&&Opens(9,22,2,4,false,true);
  Check(b,TEXT("it opens only with the Esperanza report filed, the night after it, night 9 or later, from 20:00, with the magnetometer owned and no other mission open"));
 }
 { // a whole run on the data, in order, with the tool as the gate; kept over a save; paid once
  FS47MissionState S;FS47MissionFacts F;F.bOpen=false;F.bNight=true;F.Night=10;FString Where=TEXT("road");bool bTool=true;
  F.Near=[&Where](const FString& A,double){return A==Where;};
  F.Gate=[&bTool](const FS47MissionScene& Sc){return (Sc.Id!=TEXT("followup_cairn")&&Sc.Id!=TEXT("reading"))||bTool;};
  FString Sc;
  S47Mission::Step(D,S,F,.1,Sc);bool b=S.Phase.IsEmpty();
  F.bOpen=Opens(10,22,2,5,false,false);S47Mission::Step(D,S,F,.1,Sc);b&=S.Phase.IsEmpty(); // no magnetometer: not opened
  F.bOpen=Opens(10,22,2,5,false,true);S47Mission::Step(D,S,F,.1,Sc);b&=S.Phase==TEXT("signal");
  Where=TEXT("rock");S47Mission::Step(D,S,F,.1,Sc);b&=S.Active.IsEmpty()&&S.Phase==TEXT("signal"); // out of order: nothing
  Where=TEXT("cairn");bTool=false;S47Mission::Step(D,S,F,.1,Sc);b&=S.Active.IsEmpty(); // the tool is the gate
  bTool=true;S47Mission::Step(D,S,F,.1,Sc);b&=S.Active==TEXT("followup_cairn");S47Mission::Step(D,S,F,6,Sc);b&=S.Phase==TEXT("rock");
  Where=TEXT("edge");S47Mission::Step(D,S,F,.1,Sc);b&=S.Active.IsEmpty(); // the edge before the ring: nothing
  Where=TEXT("rock");S47Mission::Step(D,S,F,.1,Sc);b&=S.Active==TEXT("ring");S47Mission::Step(D,S,F,5,Sc);b&=S.Phase==TEXT("reading");
  Where=TEXT("edge");F.bBusy=true;b&=S47Mission::Step(D,S,F,.1,Sc)==ES47MissionStep::Waiting;F.bBusy=false;
  S47Mission::Step(D,S,F,.1,Sc);b&=S.Active==TEXT("reading");
  Where=TEXT("road");b&=S47Mission::Step(D,S,F,.1,Sc)==ES47MissionStep::Interrupted&&S.Phase==TEXT("reading");
  Where=TEXT("edge");S47Mission::Step(D,S,F,.1,Sc);b&=S.Active==TEXT("reading");S47Mission::Step(D,S,F,ReadSeconds+1,Sc);b&=S.Phase==TEXT("report");
  // paid once: the credit is taken the first time only, and is kept over a save
  const bool bFirst=S.Credit(TEXT("mission.saucer.reading"));const bool bAgain=S.Credit(TEXT("mission.saucer.reading"));
  S.Vars.Add(TEXT("readingPaid"),1);
  const FS47MissionState Back=[&]{FS47MissionState X;X.Load(S47J::Read(S47J::Write(S.Save())),D);return X;}();
  b&=bFirst&&!bAgain&&!Back.Credited.IsEmpty()&&!FS47MissionState(Back).Credit(TEXT("mission.saucer.reading"))&&Back.Var(TEXT("readingPaid"))>0;
  b&=Back.Phase==TEXT("report")&&Back.Has(TEXT("followup_cairn"))&&Back.Has(TEXT("ring"))&&Back.Has(TEXT("reading"));
  const TArray<FString> Held=S47Mission::HeldPlaces(D,S,10);b&=Held.Contains(TEXT("saucer_rock"))&&Held.Contains(TEXT("cairn"));
  Check(b,TEXT("in order only, the magnetometer as the gate: opens, the heading at the cairn, the ring, the reading at the edge (it waits for a dramatic event, is interrupted by leaving and comes again), then the report; paid once; kept over a save; its places held"));
 }
 { // LOOP-R6B-20261116 (sekvenstest 3): without the needle, the word once and NEXT toward it
  bool b=ToolWord(10,22,2,5,false,false,false)&&!ToolWord(10,22,2,5,false,false,true)&&!ToolWord(10,22,2,5,false,true,false)&&!ToolWord(8,22,2,5,false,false,false)&&!ToolWord(10,22,0,0,false,false,false)&&!ToolWord(10,22,2,5,true,false,false);
  FS47MissionState S;S.Vars.Add(TEXT("toolTold"),10);
  FS47MissionState Back;Back.Load(S47J::Read(S47J::Write(S.Save())),Def());b&=Back.Phase.IsEmpty()&&Back.Var(TEXT("toolTold"))==10;
  const FString Next=ToolNext(40,FString());
  b&=Next.StartsWith(TEXT("NEXT / SURVEY MAGNETOMETER, $40."))&&ToolNext(40,TEXT("a record")).EndsWith(TEXT("WAITS FOR A RECORD."))&&FString(S47MRock::Say::NoToolDale).Contains(TEXT("without a survey magnetometer there's no line to it"));
  b&=S47Script::LintText(S47MRock::Say::NoToolDale).IsEmpty()&&S47Script::LintText(S47MRock::Say::NoToolOps).IsEmpty()&&S47Script::LintText(Next).IsEmpty();
  Check(b,TEXT("LOOP-R6B 3: from night 9 with Esperanza filed and no magnetometer, Dale or OPS says it once (kept over a save, unopened), and NEXT names the magnetometer with its price"));
 }
 { // the log instead of the cairn
  const double Day=86400.;
  const bool b=!LogGate(9*Day+23*3600.,10,10)&&LogGate(10*Day+2.5*3600.,10,10)&&!LogGate(11*Day+20.5*3600.,11,10)&&LogGate(11*Day+21.25*3600.,11,10);
  Check(b,TEXT("a player who stays at SARO gets the heading in the log, from 02:00 the night it opened, from 21:00 later"));
 }
 { // the round-3 economy
  Check(ReadingPay==15&&ReportPay==FS47FreeformSession::AldereteReportPay&&FS47FreeformSession::CloseWorkPay==10&&S47MRock::Say::ReportPaid(ReportPay).Contains(TEXT("$25")),
   TEXT("the reading $15 from the field allowance with $10 close work, the report $25 outside it, as Alderete's"));
 }
 { // the words
  using namespace S47MRock::Say;
  TArray<FString> All;
  for(const TCHAR* W:{RowSignal,RowRock,RowReading,RowReadingUp,RowReport,S47MRock::Say::Opens,DaleOpens,Cairn,Ring,RingTag,RingNext,Needle,Hush,Sand,Down,Done,Left,Dawn,NoTool,Filed})All.Add(W);
  All.Add(Log(TEXT("02:10")));All.Add(S47MRock::Say::Report(10,TEXT("Heading."),true,true));All.Add(ReportPaid(25));
  bool bLint=true;FString Why;
  for(const FString& T:All)
  {
   if(const FString L=S47Script::LintText(T);!L.IsEmpty()){bLint=false;Why=L;}
   for(const TCHAR* W:{TEXT("Reyes"),TEXT("47"),TEXT("alien"),TEXT("UFO"),TEXT("taken"),TEXT("government")})if(T.Contains(W))bLint=false,Why=W;
  }
  Check(bLint,Why.IsEmpty()?FString(TEXT("every word keeps to Freeform's limits: no name for the one before, no 47, nothing said of what it is")):TEXT("a word over the line: ")+Why);
 }
 return bAll;
}
