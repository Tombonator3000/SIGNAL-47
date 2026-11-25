#include "S47Freeform.h"
#include "S47AlienAgenda.h"
#include "S47Attention.h"
#include "S47Audio.h"
#include "S47EncounterSound.h"
#include "S47FieldRadio.h"
#include "S47FreeformCases.h"
#include "S47Happenings.h"
#include "S47Main.h"
#include "S47Predecessor.h"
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
// ORIGINALS-BACK-20261125 (Tom 25 Nov: the loss is for a while, and the ending is never lost to it alone; s47.alien.AgendaReturn): one
// gone comes back (S47AlienAgenda::ReturnDue: the next dawn, or at once once the crew has gone or on night 30), found on the floor of the
// records room by the binder: a cue on entering the station, then the id, a notebook line, back in its sleeve and counted as kept again.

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
 for(int32 I=0;I<Work.Num();++I)if(AgendaKeptKind(Work[I])&&Work[I].OutNight<=0&&(Work[I].BackNight<=0||Work[I].bBackSeen))In.Add(I); // not one still on the floor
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
int32 FS47FreeformSession::AgendaReturn(int32 Night,double NightHour)
{
 int32 N=0;
 for(FJob& J:Work)if(J.Routed==2&&J.GoneNight>0&&S47AlienAgenda::ReturnDue(J.GoneNight,Night,NightHour))
 {
  UE_LOG(LogTemp,Display,TEXT("S47: agenda originals: %s back at the station (gone night %d, back night %d, %.2f h)"),*J.Id,J.GoneNight,Night,NightHour);
  J.GoneNight=0;J.OutNight=0;J.bOutSeen=J.bGoneSeen=false;J.BackNight=FMath::Max(1,Night);J.bBackSeen=false;++N;
 }
 return N;
}
bool FS47FreeformSession::AgendaAway(const FJob& J) const
{
 if(J.Routed!=2||J.GoneNight<=0)return false;
 return !S47AlienAgenda::ReturnDue(J.GoneNight,NightOf(WorldClock),FS47Happenings::NightHour(WorldClock)); // due but not yet stepped: back already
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
 if(J.BackNight>0&&!J.bBackSeen)return TEXT(" / ON THE FLOOR BY THE BINDER"); // ORIGINALS-BACK-20261125
 return FString();
}

void FS47FreeformSession::StepAgendaOriginals(double Dt)
{
 const bool bRules=M&&RulesLive()&&!InTutorial();
 const bool bLive=bRules&&S47AlienAgenda::OriginalsOn();
 const int32 Kept=bLive?AgendaKept():0;
 S47AlienAgenda::SetKeptHere(bLive&&S47AlienAgenda::RetrieveOn()?Kept:0);
 // ORIGINALS-BACK-20261125: the return and what is seen of it go on with the agenda's switches off too (one gone is never stranded)
 if(!bRules||!FMath::IsFinite(Dt)||Dt<=0)return;
 const double Clock=WorldClock,Hour=FS47Happenings::NightHour(Clock);
 const int32 Night=NightOf(Clock);
 // 1 the draw: a station that keeps them is more interesting to them, a little each night hour (the clock's own: a rest skips it)
 const double Step=AgLastClock>=0?Clock-AgLastClock:0.;AgLastClock=Clock;
 if(bLive&&Attention&&Kept>0&&Step>0&&Step<=600.)
 {
  const double Points=S47AlienAgenda::KeptDraw(Night,Hour,Kept)*Step/3600.;
  if(Points>0)Attention->Add(Points,TEXT("originals kept at the station"));
 }
 // 2 a hand at SARO: a sabotage there (the dish's relay, the mains) or a visit there that was not held off with the lights on
 bool bHand=false;const TCHAR* Why=TEXT("");
 if(bLive&&Attention)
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
 if(bLive&&!bInRecords&&!bBusy)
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
 // 3b ORIGINALS-BACK-20261125: one gone is back when its return is due, never with the player in the records room or in a taking,
 // but on night 30 (before Dr. Ward's day) whatever: it lies on the floor by the binder till seen
 if(S47AlienAgenda::ReturnOn()&&((!bInRecords&&!bBusy)||Night==S47AlienAgenda::LastNight))
 {
  const int32 Back=AgendaReturn(Night,Hour);
  if(Back>0)
  {
   bAgCue=false;
   if(AtSaro(M)&&M->Audio&&!bInRecords)M->Audio->Play(TEXT("door_creak1"),.08f,M->Web->PropLocation(TEXT("binder")),.45f); // somewhere in the annex
   M->RequestAutosave();
  }
 }
 // 4 seen: a cue on coming into the station, then the room itself says which
 bool bUnseen=false;for(const FJob& J:Work)if(J.Routed==2&&((J.OutNight>0&&!J.bOutSeen&&J.GoneNight<=0)||(J.GoneNight>0&&!J.bGoneSeen)||(J.GoneNight<=0&&J.BackNight>0&&!J.bBackSeen)))bUnseen=true;
 if(!bUnseen||bBusy||!M->UI)return;
 if(!bInRecords)
 {
  if(!bAgCue&&S47SaroSave::InStation(M)){bAgCue=true;M->UI->Toast(TEXT("Somebody has been at the binder in the records room."),6);}
  return;
 }
 const FString When=FString::Printf(TEXT("Night %d, %s."),Night,*FS47FreeformCases::Clock(Clock));
 bool bSaid=false,bHandSaid=false; // bHandSaid: a gone or an out one said (the attention); one back alone: the creak and the hit only
 for(FJob& J:Work)
 {
  if(J.Routed!=2)continue;
  if(J.GoneNight>0&&!J.bGoneSeen)
  {
   J.bGoneSeen=true;J.bOutSeen=true;
   if(!bSaid){M->UI->Toast(FString::Printf(TEXT("The sleeve for original %s is empty. It is gone from the station."),*J.Id),7);M->UI->Thought(TEXT("They came back for it."),4.5f);}
   RecordEvidence(FString::Printf(TEXT("originals_gone_%s_d%d"),*J.Id,J.GoneNight),FString::Printf(TEXT("%s The sleeve for original %s is empty. Gone from the station."),*When,*J.Id));
   bSaid=bHandSaid=true;
  }
  else if(J.GoneNight<=0&&J.BackNight>0&&!J.bBackSeen)
  {
   // ORIGINALS-BACK-20261125: back, on the floor by the binder; picked up, in its sleeve again (it counts as kept from its return)
   J.bBackSeen=true;
   if(!bSaid){M->UI->Toast(FString::Printf(TEXT("Original %s is back. It was on the floor by the binder."),*J.Id),7);M->UI->Thought(TEXT("They brought it back."),4.5f);}
   RecordEvidence(FString::Printf(TEXT("originals_back_%s_d%d"),*J.Id,J.BackNight),FString::Printf(TEXT("%s Original %s was back, on the floor of the records room by the binder. In its sleeve again."),*When,*J.Id));
   bSaid=true;
  }
  else if(J.GoneNight<=0&&J.OutNight>0&&!J.bOutSeen)
  {
   J.bOutSeen=true;
   if(!bSaid){M->UI->Toast(FString::Printf(TEXT("Original %s is out of its sleeve. Open the binder to put it back."),*J.Id),7);M->UI->Thought(TEXT("Somebody went through the originals."),4.5f);}
   RecordEvidence(FString::Printf(TEXT("originals_out_%s_d%d"),*J.Id,J.OutNight),FString::Printf(TEXT("%s Original %s was out of its sleeve in the records room.%s"),*When,*J.Id,
    S47AlienAgenda::RetrieveOn()?TEXT(" Left out, it may not be here tomorrow."):TEXT("")));
   bSaid=bHandSaid=true;
  }
 }
 if(!bSaid)return;
 // theatrical, and a consequence: the creak at the binder, the soft hit, a little more of their attention
 if(M->Audio)M->Audio->Play(TEXT("door_creak0"),.14f,M->Web->PropLocation(TEXT("binder")),.68f);
 if(M->FieldRadio)M->FieldRadio->Scare(int32(FS47EncounterSound::EScare::Soft),.55);
 if(Attention&&bHandSaid)Attention->Add(2.,TEXT("the originals gone through"));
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

 bool bStepSaid=false; // D211-DIAG: the first sub-check that fails is named by its line
 // 5 the session: out of its sleeve, back in it, gone; kept counted, sent-up ones never touched; Save and Continue; an older save
 {
  const A::FTestHold H(1,1);const A::FOriginalsHold O(1,1);
  FS47FreeformSession S(nullptr);S.Begin(nullptr);S.Tutorial=0;S.Work.Reset();
  const auto Add=[&S](const TCHAR* Id,int32 Routed){FJob J;J.Id=Id;J.Day=16;J.Stage=EJobStage::Filed;J.bPrinted=true;J.bPaid=true;J.bAnomaly=true;J.Routed=Routed;S.Work.Add(J);};
  Add(TEXT("D16-1"),2);Add(TEXT("D16-2"),1);Add(TEXT("D17-1"),2);
  bool B=S.AgendaKept()==2;
 if(!B&&!bStepSaid){bStepSaid=true;Lines.Add(TEXT("FAIL agenda originals: first false at line 273"));}
  const FString First=S.AgendaPullOne(17),Second=S.AgendaPullOne(18),None=S.AgendaPullOne(19);
  B&=!First.IsEmpty()&&!Second.IsEmpty()&&First!=Second&&None.IsEmpty()&&First!=TEXT("D16-2")&&Second!=TEXT("D16-2")&&S.AgendaKept()==2;
 if(!B&&!bStepSaid){bStepSaid=true;Lines.Add(TEXT("FAIL agenda originals: first false at line 275"));}
  B&=AgendaSleeveWords(S.Work[0])==TEXT(" / OUT OF ITS SLEEVE")&&AgendaSleeveWords(S.Work[1]).IsEmpty();
 if(!B&&!bStepSaid){bStepSaid=true;Lines.Add(TEXT("FAIL agenda originals: first false at line 276"));}
  B&=S.AgendaCollect(18,29.2,true)==0; // week three: never gone
  const TArray<FString> Back=S.AgendaPutBack();
  B&=Back.Num()==2&&S.Work[0].OutNight==0&&S.Work[2].OutNight==0&&S.AgendaPutBack().IsEmpty();
 if(!B&&!bStepSaid){bStepSaid=true;Lines.Add(TEXT("FAIL agenda originals: first false at line 279"));}
  const FString Out=S.AgendaPullOne(23);
  B&=S.AgendaCollect(23,26.,true)==0&&S.AgendaCollect(24,26.,true)==1&&S.AgendaKept()==1;
 if(!B&&!bStepSaid){bStepSaid=true;Lines.Add(TEXT("FAIL agenda originals: first false at line 281"));}
  const FJob* Gone=S.Work.FindByPredicate([&Out](const FJob& J){return J.Id==Out;});
  B&=Gone&&Gone->GoneNight==24&&AgendaSleeveWords(*Gone)==TEXT(" / SLEEVE EMPTY")&&S.AgendaPullOne(25)!=Out;
 if(!B&&!bStepSaid){bStepSaid=true;Lines.Add(TEXT("FAIL agenda originals: first false at line 283"));}
  FS47FreeformSession R(nullptr);R.Begin(S47J::Read(S47J::Write(S.Save())));
  int32 RGone=0,ROut=0;for(const FJob& J:R.Work){RGone+=J.GoneNight>0?1:0;ROut+=J.OutNight>0&&J.GoneNight<=0?1:0;}
  B&=R.AgendaKept()==1&&RGone==1&&ROut==1;
 if(!B&&!bStepSaid){bStepSaid=true;Lines.Add(TEXT("FAIL agenda originals: first false at line 286"));}
  // REVIEW4-20261125: the night of the last pull is kept through Save and Continue (put back the same night: no second pull); an older save: 0
  {
   FS47FreeformSession P(nullptr);P.Begin(nullptr);P.Tutorial=0;P.Work=S.Work;P.AgPullNight=25;
   FS47FreeformSession PB(nullptr);PB.Begin(S47J::Read(S47J::Write(P.Save())));
   B&=PB.AgPullNight==25;
 if(!B&&!bStepSaid){bStepSaid=true;Lines.Add(TEXT("FAIL agenda originals: first false at line 291"));}
   P.AgPullNight=0;FS47FreeformSession P0(nullptr);P0.Begin(S47J::Read(S47J::Write(P.Save())));
   B&=P0.AgPullNight==0;
 if(!B&&!bStepSaid){bStepSaid=true;Lines.Add(TEXT("FAIL agenda originals: first false at line 293"));}
   P.Stop();PB.Stop();P0.Stop();
  }
  // an older save: no keys, every kept one in its sleeve and here
  FS47FreeformSession Old(nullptr);Old.Begin(nullptr);Old.Tutorial=0;Old.Work.Reset();
  {FJob J;J.Id=TEXT("D20-1");J.Day=20;J.Stage=EJobStage::Filed;J.bPrinted=true;J.bPaid=true;J.Routed=2;Old.Work.Add(J);}
  const S47J::FObj Saved=Old.Save();
  FS47FreeformSession OldBack(nullptr);OldBack.Begin(S47J::Read(S47J::Write(Saved)));
  const FJob* OB=OldBack.Work.FindByPredicate([](const FJob& J){return J.Id==TEXT("D20-1");}); // (a load may also issue the day's own cards)
  B&=OB&&OB->OutNight==0&&OB->GoneNight==0&&OldBack.AgendaKept()==1&&AgendaSleeveWords(*OB).IsEmpty();
 if(!B&&!bStepSaid){bStepSaid=true;Lines.Add(TEXT("FAIL agenda originals: first false at line 301"));}
 if(!B)Lines.Add(FString::Printf(TEXT("FAIL agenda originals: an older save back: %d jobs (ids %s), out %d, gone %d, kept %d, routed %d, stage %d, words '%s'"),OldBack.Work.Num(),*FString::JoinBy(OldBack.Work,TEXT(","),[](const FJob& J){return J.Id;}),OldBack.Work.Num()?OldBack.Work[0].OutNight:-1,OldBack.Work.Num()?OldBack.Work[0].GoneNight:-1,OldBack.AgendaKept(),OldBack.Work.Num()?OldBack.Work[0].Routed:-1,OldBack.Work.Num()?(int32)OldBack.Work[0].Stage:-1,OldBack.Work.Num()?*AgendaSleeveWords(OldBack.Work[0]):TEXT("")));
  // the words the player reads: short, plain, never the forbidden one
  for(const TCHAR* Said:{TEXT("Somebody has been at the binder in the records room."),TEXT("They came back for it."),TEXT("Somebody went through the originals."),TEXT(" Left out, it may not be here tomorrow."),TEXT(" / SLEEVE EMPTY"),TEXT(" / OUT OF ITS SLEEVE")})
   B&=!FString(Said).Contains(TEXT("taken"))&&FString(Said).Len()<=60;
 if(!B&&!bStepSaid){bStepSaid=true;Lines.Add(TEXT("FAIL agenda originals: first false at line 304"));}
  S.Stop();R.Stop();Old.Stop();OldBack.Stop();
  Check(B,TEXT("the session: a hand takes a kept original out of its sleeve (never one sent up), the binder puts it back, in week four one left out is gone and no longer counted as kept; it survives Save and Continue; an older save has every original in its sleeve"));
 }
 // 6 ORIGINALS-BACK-20261125: the return, pure: the next dawn, at once once the crew has gone or on night 30, two nights on at the latest
 {
  const auto R=[](int32 G,int32 N,double H){return A::ReturnDueWith(true,true,G,N,H);};
  bool B=!R(24,24,29.4)&&!R(24,25,26.)&&!R(24,25,8.)&&R(24,25,29.2)&&R(24,26,8.)&&R(24,26,12.);
 if(!B&&!bStepSaid){bStepSaid=true;Lines.Add(TEXT("FAIL agenda originals: first false at line 311"));}
  B&=R(29,30,8.)&&!R(30,30,29.4)&&R(30,31,8.)&&!R(57,58,26.)&&R(57,58,29.2)&&R(63,64,8.);
 if(!B&&!bStepSaid){bStepSaid=true;Lines.Add(TEXT("FAIL agenda originals: first false at line 312"));}
  B&=!A::ReturnDueWith(false,true,24,40,12.)&&!R(0,25,29.2)&&!R(24,25,std::numeric_limits<double>::quiet_NaN());
 if(!B&&!bStepSaid){bStepSaid=true;Lines.Add(TEXT("FAIL agenda originals: first false at line 313"));}
  for(int32 G=22;G<=29;++G)B&=R(G,FS47Predecessor::FirstAssess,8.); // every one gone in the first Retrieve is back by Dr. Ward's day
  {const A::FOriginalsHold O(1,1,0);B&=!A::ReturnOn()&&!A::ReturnDue(24,26,12.);}
  {const A::FTestHold H(0,1);const A::FOriginalsHold O(0,0,1);B&=A::ReturnOn()&&A::ReturnDue(24,26,12.);} // not gated by the agenda
  Check(B,TEXT("return: one gone comes back at the dawn of the night after, at once once the crew has gone or on night 30, two nights on at the latest, never the night it went; all are back by Dr. Ward's day; s47.alien.AgendaReturn 0: never"));
 }
 // 7 the session: gone, away from the tally, through Save and Continue mid-absence, back on the floor, kept again; cvar 0 for good
 {
  const A::FTestHold H(1,1);const A::FOriginalsHold O(1,1,1);
  const auto At=[](int32 N,double Hr){return double(N-1)*SecondsInDay+Hr*3600.;};
  FS47FreeformSession S(nullptr);S.Begin(nullptr);S.Tutorial=0;S.Work.Reset();
  for(const TCHAR* Id:{TEXT("D23-1"),TEXT("D23-2")}){FJob J;J.Id=Id;J.Day=23;J.Stage=EJobStage::Filed;J.bPrinted=true;J.bPaid=true;J.bAnomaly=true;J.Routed=2;S.Work.Add(J);}
  S.Work[0].OutNight=23;
  bool B=S.AgendaCollect(24,29.2,false)==1&&S.Work[0].GoneNight==24&&S.AgendaKept()==1;
 if(!B&&!bStepSaid){bStepSaid=true;Lines.Add(TEXT("FAIL agenda originals: first false at line 326"));}
  S.WorldClock=At(24,29.3);B&=S.AgendaAway(S.Work[0])&&!S.AgendaAway(S.Work[1])&&S.AgendaReturn(24,29.3)==0;
 if(!B&&!bStepSaid){bStepSaid=true;Lines.Add(TEXT("FAIL agenda originals: first false at line 327"));}
  S.WorldClock=At(25,29.2);B&=!S.AgendaAway(S.Work[0]); // due: counted again even before the step has it back
  S.WorldClock=At(25,20.);
  FS47FreeformSession C(nullptr);C.Begin(S47J::Read(S47J::Write(S.Save()))); // Save and Continue mid-absence: the goneNight is the schedule
  const auto Find=[](FS47FreeformSession& X,const TCHAR* Id){return X.Work.FindByPredicate([Id](const FJob& J){return J.Id==Id;});};
  FJob* CG=Find(C,TEXT("D23-1"));
  B&=CG&&CG->GoneNight==24&&CG->BackNight==0&&C.AgendaKept()==1&&C.AgendaAway(*CG)&&C.AgendaReturn(25,26.)==0;
 if(!B&&!bStepSaid){bStepSaid=true;Lines.Add(TEXT("FAIL agenda originals: first false at line 333"));}
  {const A::FOriginalsHold O0(1,1,0);B&=C.AgendaReturn(26,12.)==0&&CG&&CG->GoneNight==24&&C.AgendaKept()==1;C.WorldClock=At(27,12.);B&=CG&&C.AgendaAway(*CG);C.WorldClock=At(25,20.);} // 0: gone for good
  B&=C.AgendaReturn(25,29.2)==1&&CG&&CG->GoneNight==0&&CG->OutNight==0&&CG->BackNight==25&&!CG->bBackSeen&&C.AgendaKept()==2&&!C.AgendaAway(*CG);
 if(!B&&!bStepSaid){bStepSaid=true;Lines.Add(TEXT("FAIL agenda originals: first false at line 335"));}
  B&=CG&&AgendaSleeveWords(*CG)==TEXT(" / ON THE FLOOR BY THE BINDER")&&C.AgendaPullOne(26)==TEXT("D23-2")&&C.AgendaPullOne(27).IsEmpty(); // not one on the floor
  FS47FreeformSession CB(nullptr);CB.Begin(S47J::Read(S47J::Write(C.Save())));
  const FJob* BG=Find(CB,TEXT("D23-1"));
  B&=BG&&BG->BackNight==25&&!BG->bBackSeen&&BG->GoneNight==0&&CB.AgendaKept()==2;
 if(!B&&!bStepSaid){bStepSaid=true;Lines.Add(TEXT("FAIL agenda originals: first false at line 339"));}
  if(CG){CG->bBackSeen=true;B&=AgendaSleeveWords(*CG).IsEmpty();}
  for(const TCHAR* Said:{TEXT("They brought it back."),TEXT(" / ON THE FLOOR BY THE BINDER")})B&=!FString(Said).Contains(TEXT("taken"))&&FString(Said).Len()<=60;
  B&=!FString(TEXT("Original D23-1 is back. It was on the floor by the binder.")).Contains(TEXT("taken"));
 if(!B&&!bStepSaid){bStepSaid=true;Lines.Add(TEXT("FAIL agenda originals: first false at line 342"));}
  S.Stop();C.Stop();CB.Stop();
  Check(B,TEXT("the session: one gone is not counted as kept, survives Save and Continue with its return to come, is back on the floor by the binder at its dawn and counted as kept again (saved), never pulled again from the floor; s47.alien.AgendaReturn 0 keeps it gone"));
 }
 return OK;
}
