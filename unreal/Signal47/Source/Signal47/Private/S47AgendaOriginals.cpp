#include "S47Freeform.h"
#include "S47AlienAgenda.h"
#include "S47Attention.h"
#include "S47Audio.h"
#include "S47EncounterSound.h"
#include "S47FieldRadio.h"
#include "S47FreeformCases.h"
#include "S47Happenings.h"
#include "S47Main.h"
#include "S47SaroSave.h"
#include "S47Taken.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"

// AGENDA-W3W4-20261125 (Docs/Design/World/ALIEN_AGENDA.md, rule 4: «Originalene spilleren beholder på stasjonen, er det de kommer for i
// uke 3 og 4»; TODO ALIEN-AGENDA-20261124 steps 4 and 5). The session's part; the rules are S47AlienAgenda's (OriginalsOn, RetrieveOn).
// Nothing new to do: the binder the player files at, the sabotage and the visit at SARO (FS47Attention) as they are, the attention as the
// one number it is. Week three (Listener): an original kept at the station is what a hand at SARO goes through; week four (Retrieve):
// one left out of its sleeve is gone from the station. Never while the player is in the records room, never deleted unsaid: the job and
// its pages stay in the binder (the sleeve empty), the notebook says it, FS47Predecessor no longer counts it as kept.

namespace
{
 // The player in SARO's records room (the binder's room: FS47FreeformSession::NearBinder's rectangle).
 bool InRecords(const US47Main* M)
 {
  if(!M||!M->Web||!M->Web->IsLoaded()||!M->Player||!M->World||M->World->Area!=TEXT("saro")||M->Web->Area()!=TEXT("saro")||M->World->bDriving)return false;
  return M->Web->Rect(TEXT("annex.zone.records")).Contains(M->Player->Pos);
 }
 bool AtSaro(const US47Main* M){return M&&M->Web&&M->World&&M->Web->Area()==TEXT("saro")&&M->World->Area==TEXT("saro");}
}

bool FS47FreeformSession::AgendaKeptKind(const FJob& J){return J.Routed==2&&J.Stage==EJobStage::Filed&&J.GoneNight<=0;}
int32 FS47FreeformSession::AgendaKept() const
{
 int32 N=0;for(const FJob& J:Work)N+=AgendaKeptKind(J)?1:0;
 return N;
}
FString FS47FreeformSession::AgendaPullOne(int32 Night)
{
 TArray<int32> In;
 for(int32 I=0;I<Work.Num();++I)if(AgendaKeptKind(Work[I])&&Work[I].OutNight<=0)In.Add(I);
 if(In.IsEmpty()||Night<=0)return FString();
 FJob& J=Work[In[S47AlienAgenda::PickOriginal(JobSeed,Night,In.Num())]];
 J.OutNight=Night;J.bOutSeen=false;
 return J.Id;
}
int32 FS47FreeformSession::AgendaCollect(int32 Night,double NightHour,bool bOccasion)
{
 int32 N=0;
 for(FJob& J:Work)if(AgendaKeptKind(J)&&J.OutNight>0&&S47AlienAgenda::CollectDue(J.OutNight,Night,NightHour,bOccasion)){J.GoneNight=Night;J.bGoneSeen=false;++N;}
 return N;
}
TArray<FString> FS47FreeformSession::AgendaPutBack()
{
 TArray<FString> Ids;
 for(FJob& J:Work)if(AgendaKeptKind(J)&&J.OutNight>0){J.OutNight=0;J.bOutSeen=false;Ids.Add(J.Id);}
 if(!Ids.IsEmpty()){UE_LOG(LogTemp,Display,TEXT("S47: agenda originals: put back in the binder: %s"),*FString::Join(Ids,TEXT(", ")));if(M)M->RequestAutosave();}
 return Ids;
}
FString FS47FreeformSession::AgendaSleeveWords(const FJob& J)
{
 if(J.Routed!=2)return FString();
 if(J.GoneNight>0)return TEXT(" / SLEEVE EMPTY");
 if(J.OutNight>0&&J.Stage==EJobStage::Filed)return TEXT(" / OUT OF ITS SLEEVE");
 return FString();
}

void FS47FreeformSession::StepAgendaOriginals(double Dt)
{
 const bool bLive=M&&RulesLive()&&!InTutorial()&&S47AlienAgenda::OriginalsOn();
 const int32 Kept=bLive?AgendaKept():0;
 S47AlienAgenda::SetKeptHere(bLive&&S47AlienAgenda::RetrieveOn()?Kept:0);
 if(!bLive||!FMath::IsFinite(Dt)||Dt<=0)return;
 const double Clock=WorldClock,Hour=FS47Happenings::NightHour(Clock);
 const int32 Night=NightOf(Clock);
 // 1 the draw: a station that keeps them is more interesting to them, a little each night hour (the clock's own: a rest skips it)
 const double Step=AgLastClock>=0?Clock-AgLastClock:0.;AgLastClock=Clock;
 if(Attention&&Kept>0&&Step>0&&Step<=600.)
 {
  const double Points=S47AlienAgenda::KeptDraw(Night,Hour,Kept)*Step/3600.;
  if(Points>0)Attention->Add(Points,TEXT("originals kept at the station"));
 }
 // 2 a hand at SARO: a sabotage there (the dish's relay, the mains) or a visit there that was not held off with the lights on
 bool bHand=false;const TCHAR* Why=TEXT("");
 if(Attention)
 {
  const int32 V=Attention->Visits(),S=Attention->Sabotages();
  if(AgSeenVisits<0||V<AgSeenVisits)
  {
   AgSeenVisits=V;
   for(const FJob& J:Work)if(AgendaKeptKind(J))AgPullNight=FMath::Max(AgPullNight,J.OutNight); // a Continue: not twice a night
  }
  else if(V>AgSeenVisits&&!Attention->Visiting())
  {
   AgSeenVisits=V;
   if(Attention->LastVisitOutcome()!=FS47Attention::EOutcome::Held){bHand=true;Why=TEXT("a visit at SARO");}
   else UE_LOG(LogTemp,Display,TEXT("S47: agenda originals: the visit was held off with the lights on; the binder is untouched"));
  }
  if(AgSeenSabs<0||S<AgSeenSabs)AgSeenSabs=S;
  else if(S>AgSeenSabs)
  {
   AgSeenSabs=S;
   const FS47Attention::ESab K=Attention->Sabotage();
   if(K==FS47Attention::ESab::Relay||K==FS47Attention::ESab::Mains){bHand=true;Why=TEXT("a sabotage at SARO");}
  }
 }
 const bool bInRecords=InRecords(M);
 const bool bBusy=Taken&&Taken->Busy();
 if(bHand&&!bInRecords&&S47AlienAgenda::OriginalsSought(Night))
 {
  // Week four: one left out since an earlier night goes with this hand; else (and in week three) one comes out of its sleeve.
  const int32 Gone=AgendaCollect(Night,Hour,true);
  if(Gone>0){UE_LOG(LogTemp,Display,TEXT("S47: agenda originals: %d left out of the binder gone with %s, night %d"),Gone,Why,Night);}
  else if(AgPullNight!=Night)
  {
   const FString Id=AgendaPullOne(Night);
   if(!Id.IsEmpty()){AgPullNight=Night;bAgCue=false;UE_LOG(LogTemp,Display,TEXT("S47: agenda originals: %s out of its sleeve after %s, night %d (%s)"),*Id,Why,Night,S47AlienAgenda::PhaseName(S47AlienAgenda::Phase(Night)));}
  }
  if(Gone>0||AgPullNight==Night)M->RequestAutosave();
 }
 AgTryT-=Dt;if(AgTryT>0)return;
 AgTryT=1.;
 // 3 week four: one left out of its sleeve is gone at the dawn after it lay out a day (never with the player in the room)
 if(!bInRecords&&!bBusy)
 {
  const int32 Gone=AgendaCollect(Night,Hour,false);
  if(Gone>0)
  {
   bAgCue=false;
   UE_LOG(LogTemp,Display,TEXT("S47: agenda originals: %d left out of the binder gone by night %d, %.2f h"),Gone,Night,Hour);
   if(AtSaro(M)&&M->Audio)M->Audio->Play(TEXT("door_creak1"),.1f,M->Web->PropLocation(TEXT("binder")),.5f); // somewhere in the annex
   M->RequestAutosave();
  }
 }
 // 4 seen: a cue on coming into the station, then the room itself says which
 bool bUnseen=false;for(const FJob& J:Work)if(J.Routed==2&&((J.OutNight>0&&!J.bOutSeen&&J.GoneNight<=0)||(J.GoneNight>0&&!J.bGoneSeen)))bUnseen=true;
 if(!bUnseen||bBusy||!M->UI)return;
 if(!bInRecords)
 {
  if(!bAgCue&&S47SaroSave::InStation(M)){bAgCue=true;M->UI->Toast(TEXT("Somebody has been at the binder in the records room."),6);}
  return;
 }
 const FString When=FString::Printf(TEXT("Night %d, %s."),Night,*FS47FreeformCases::Clock(Clock));
 bool bSaid=false;
 for(FJob& J:Work)
 {
  if(J.Routed!=2)continue;
  if(J.GoneNight>0&&!J.bGoneSeen)
  {
   J.bGoneSeen=true;J.bOutSeen=true;
   if(!bSaid){M->UI->Toast(FString::Printf(TEXT("The sleeve for original %s is empty. It is gone from the station."),*J.Id),7);M->UI->Thought(TEXT("They came back for it."),4.5f);}
   RecordEvidence(FString::Printf(TEXT("originals_gone_%s"),*J.Id),FString::Printf(TEXT("%s The sleeve for original %s is empty. Gone from the station."),*When,*J.Id));
   bSaid=true;
  }
  else if(J.GoneNight<=0&&J.OutNight>0&&!J.bOutSeen)
  {
   J.bOutSeen=true;
   if(!bSaid){M->UI->Toast(FString::Printf(TEXT("Original %s is out of its sleeve. Open the binder to put it back."),*J.Id),7);M->UI->Thought(TEXT("Somebody went through the originals."),4.5f);}
   RecordEvidence(FString::Printf(TEXT("originals_out_%s_d%d"),*J.Id,J.OutNight),FString::Printf(TEXT("%s Original %s was out of its sleeve in the records room.%s"),*When,*J.Id,
    S47AlienAgenda::RetrieveOn()?TEXT(" Left out, it may not be here tomorrow."):TEXT("")));
   bSaid=true;
  }
 }
 if(!bSaid)return;
 // theatrical, and a consequence: the creak at the binder, the soft hit, a little more of their attention
 if(M->Audio)M->Audio->Play(TEXT("door_creak0"),.14f,M->Web->PropLocation(TEXT("binder")),.68f);
 if(M->FieldRadio)M->FieldRadio->Scare(int32(FS47EncounterSound::EScare::Soft),.55);
 if(Attention)Attention->Add(2.,TEXT("the originals gone through"));
 M->RequestAutosave();
}

bool FS47FreeformSession::AgendaOriginalsSelfTest(TArray<FString>& Lines)
{
 bool OK=true;
 const auto Check=[&](bool B,const TCHAR* Why){OK&=B;Lines.Add(FString::Printf(TEXT("%s agenda originals: %s"),B?TEXT("PASS"):TEXT("FAIL"),Why));};
 namespace A=S47AlienAgenda;
 // 1 the weeks: sought in Listener and Retrieve only, never once the crew has gone; nothing with a switch off
 {
  bool B=true;
  for(int32 N=1;N<=70;++N)
  {
   const ES47AgendaPhase P=A::PhaseWith(N,true);
   B&=A::OriginalsSoughtWith(true,true,N)==(P==ES47AgendaPhase::Listener||P==ES47AgendaPhase::Retrieve);
   B&=!A::OriginalsSoughtWith(false,true,N)&&A::KeptDrawWith(false,true,N,25.,3)==0.;
  }
  B&=!A::OriginalsSoughtWith(true,true,14)&&A::OriginalsSoughtWith(true,true,15)&&A::OriginalsSoughtWith(true,true,30)&&!A::OriginalsSoughtWith(true,true,31)&&!A::OriginalsSoughtWith(true,false,52);
  {const A::FTestHold H(0,1);const A::FOriginalsHold O(1,1);B&=!A::OriginalsOn()&&!A::RetrieveOn()&&!A::OriginalsSought(17)&&!A::CollectDue(23,25,24.,true);}
  {const A::FTestHold H(1,1);const A::FOriginalsHold O(0,0);B&=!A::OriginalsOn()&&!A::RetrieveOn()&&A::KeptDraw(17,25.,3)==0.;}
  Check(B,TEXT("sought in weeks three and four (and their weeks after Continue), never in weeks one and two or once the crew has gone; s47.alien.AgendaOriginals, AgendaRetrieve or s47.alien.Agenda 0: nothing"));
 }
 // 2 the draw: a little, by the night hours, at most three counted, well under a sabotage on its own in a night
 {
  double Night=0;for(double H=18.;H<32.;H+=.25)Night+=A::KeptDrawWith(true,true,17,H,9)*.25;
  const bool B=A::KeptDrawWith(true,true,17,25.,0)==0.&&A::KeptDrawWith(true,true,17,25.,3)==A::KeptDrawWith(true,true,17,25.,9)&&A::KeptDrawWith(true,true,17,25.,1)<A::KeptDrawWith(true,true,17,25.,2)
   &&A::KeptDrawWith(true,true,17,12.,3)==0.&&A::KeptDrawWith(true,true,10,25.,3)==0.&&Night>0.&&Night<FS47Attention::SabotageAt-FS47Attention::WarnAt;
  Check(B,TEXT("kept originals draw their attention a little in the night hours (more for two than one, three at most), nothing by day or in weeks one and two, a night's worth well under a sabotage"));
 }
 // 3 week four: one left out is gone only at the next hand or the dawn after, in the dark hours; the leaving night at its own dawn
 {
  const auto D=[](int32 Out,int32 N,double H,bool bHand){return A::CollectDueWith(true,true,Out,N,H,bHand);};
  bool B=!D(23,23,25.,true)&&!D(23,23,29.2,false)&&!D(23,24,24.,false)&&D(23,24,24.,true)&&D(23,24,29.2,false)&&D(23,25,23.5,false);
  B&=!D(23,24,20.,true)&&!D(23,25,12.,false)&&!D(23,25,29.8,false)&&!D(0,25,24.,true)&&!D(25,24,24.,true);
  B&=D(30,30,29.2,false)&&!D(29,29,29.2,false)&&!D(17,18,29.2,true)&&!D(30,31,24.,true)&&D(17,23,24.,false);
  B&=!A::CollectDueWith(false,true,23,25,24.,true)&&!A::CollectDueWith(true,false,52,53,29.2,true)&&A::CollectDueWith(true,true,57,58,24.,true);
  Check(B,TEXT("retrieve: an original left out of its sleeve since an earlier night is gone at the next hand at SARO or the dawn after, never the night it came out (but the leaving night's dawn), never by day or in the evening, never in week three, never once the crew has gone, never with s47.alien.AgendaRetrieve 0"));
 }
 // 4 the pick and the weight on the visits at SARO
 {
  bool B=A::PickOriginal(5,17,0)==0&&A::PickOriginal(5,17,1)==0;int32 Seen[3]={};
  for(int32 Sd=1;Sd<=300;++Sd){const int32 P=A::PickOriginal(Sd,19,3);B&=P>=0&&P<3&&P==A::PickOriginal(Sd,19,3);if(P>=0&&P<3)++Seen[P];}
  B&=Seen[0]>40&&Seen[1]>40&&Seen[2]>40;
  B&=A::KeptAtSaroK(0)==1.f&&A::KeptAtSaroK(1)>1.f&&A::KeptAtSaroK(3)>A::KeptAtSaroK(2)&&A::KeptAtSaroK(9)==A::KeptAtSaroK(3)&&A::KeptAtSaroK(3)<=1.5f;
  const int32 Was=A::KeptHere();
  {const A::FTestHold H(1,1);const A::FOriginalsHold O(1,1);A::SetKeptHere(3);
   B&=A::EventWeight(TEXT("door_visit"),25)>A::EventWeightWith(true,true,TEXT("door_visit"),25)&&A::EventWeight(TEXT("door_visit"),17)==A::EventWeightWith(true,true,TEXT("door_visit"),17)&&A::EventWeight(TEXT("landing"),25)==A::EventWeightWith(true,true,TEXT("landing"),25);
   A::SetKeptHere(0);B&=A::EventWeight(TEXT("door_visit"),25)==A::EventWeightWith(true,true,TEXT("door_visit"),25);}
  {const A::FTestHold H(1,1);const A::FOriginalsHold O(1,0);A::SetKeptHere(3);B&=A::EventWeight(TEXT("door_visit"),25)==A::EventWeightWith(true,true,TEXT("door_visit"),25);}
  {const A::FTestHold H(0,1);A::SetKeptHere(3);B&=A::EventWeight(TEXT("door_visit"),25)==1.f;}
  A::SetKeptHere(Was);
  Check(B,TEXT("the hand takes one of them by the seed and the night, each in turn; in week four the visits at SARO weigh a little more while originals are kept there (nothing else, never with a switch off)"));
 }
 // 5 the session: out of its sleeve, back in it, gone; kept counted, sent-up ones never touched; Save and Continue; an older save
 {
  const A::FTestHold H(1,1);const A::FOriginalsHold O(1,1);
  FS47FreeformSession S(nullptr);S.Begin(nullptr);S.Tutorial=0;S.Work.Reset();
  const auto Add=[&S](const TCHAR* Id,int32 Routed){FJob J;J.Id=Id;J.Day=16;J.Stage=EJobStage::Filed;J.bPrinted=true;J.bPaid=true;J.bAnomaly=true;J.Routed=Routed;S.Work.Add(J);};
  Add(TEXT("D16-1"),2);Add(TEXT("D16-2"),1);Add(TEXT("D17-1"),2);
  bool B=S.AgendaKept()==2;
  const FString First=S.AgendaPullOne(17),Second=S.AgendaPullOne(18),None=S.AgendaPullOne(19);
  B&=!First.IsEmpty()&&!Second.IsEmpty()&&First!=Second&&None.IsEmpty()&&First!=TEXT("D16-2")&&Second!=TEXT("D16-2")&&S.AgendaKept()==2;
  B&=AgendaSleeveWords(S.Work[0])==TEXT(" / OUT OF ITS SLEEVE")&&AgendaSleeveWords(S.Work[1]).IsEmpty();
  B&=S.AgendaCollect(18,29.2,true)==0; // week three: never gone
  const TArray<FString> Back=S.AgendaPutBack();
  B&=Back.Num()==2&&S.Work[0].OutNight==0&&S.Work[2].OutNight==0&&S.AgendaPutBack().IsEmpty();
  const FString Out=S.AgendaPullOne(23);
  B&=S.AgendaCollect(23,26.,true)==0&&S.AgendaCollect(24,26.,true)==1&&S.AgendaKept()==1;
  const FJob* Gone=S.Work.FindByPredicate([&Out](const FJob& J){return J.Id==Out;});
  B&=Gone&&Gone->GoneNight==24&&AgendaSleeveWords(*Gone)==TEXT(" / SLEEVE EMPTY")&&S.AgendaPullOne(25)!=Out;
  FS47FreeformSession R(nullptr);R.Begin(S47J::Read(S47J::Write(S.Save())));
  int32 RGone=0,ROut=0;for(const FJob& J:R.Work){RGone+=J.GoneNight>0?1:0;ROut+=J.OutNight>0&&J.GoneNight<=0?1:0;}
  B&=R.AgendaKept()==1&&RGone==1&&ROut==1;
  // REVIEW4-20261125: the night of the last pull is kept through Save and Continue (put back the same night: no second pull); an older save: 0
  {
   FS47FreeformSession P(nullptr);P.Begin(nullptr);P.Tutorial=0;P.Work=S.Work;P.AgPullNight=25;
   FS47FreeformSession PB(nullptr);PB.Begin(S47J::Read(S47J::Write(P.Save())));
   B&=PB.AgPullNight==25;
   P.AgPullNight=0;FS47FreeformSession P0(nullptr);P0.Begin(S47J::Read(S47J::Write(P.Save())));
   B&=P0.AgPullNight==0;
   P.Stop();PB.Stop();P0.Stop();
  }
  // an older save: no keys, every kept one in its sleeve and here
  FS47FreeformSession Old(nullptr);Old.Begin(nullptr);Old.Tutorial=0;Old.Work.Reset();
  {FJob J;J.Id=TEXT("D20-1");J.Day=20;J.Stage=EJobStage::Filed;J.bPrinted=true;J.bPaid=true;J.Routed=2;Old.Work.Add(J);}
  const S47J::FObj Saved=Old.Save();
  FS47FreeformSession OldBack(nullptr);OldBack.Begin(S47J::Read(S47J::Write(Saved)));
  B&=OldBack.Work.Num()==1&&OldBack.Work[0].OutNight==0&&OldBack.Work[0].GoneNight==0&&OldBack.AgendaKept()==1&&AgendaSleeveWords(OldBack.Work[0]).IsEmpty();
  // the words the player reads: short, plain, never the forbidden one
  for(const TCHAR* Said:{TEXT("Somebody has been at the binder in the records room."),TEXT("They came back for it."),TEXT("Somebody went through the originals."),TEXT(" Left out, it may not be here tomorrow."),TEXT(" / SLEEVE EMPTY"),TEXT(" / OUT OF ITS SLEEVE")})
   B&=!FString(Said).Contains(TEXT("taken"))&&FString(Said).Len()<=60;
  S.Stop();R.Stop();Old.Stop();OldBack.Stop();
  Check(B,TEXT("the session: a hand takes a kept original out of its sleeve (never one sent up), the binder puts it back, in week four one left out is gone and no longer counted as kept; it survives Save and Continue; an older save has every original in its sleeve"));
 }
 return OK;
}
