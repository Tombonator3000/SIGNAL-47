#include "S47Freeform.h"
#include "S47Crosstalk.h"
#include "S47TextCritic.h"
#include "S47LoopLedger.h"
#include "HAL/PlatformTime.h"
#include "S47EventPlaces.h"
#include "S47FieldSources.h"
#include "S47Flow.h"
#include "S47FreeformDirector.h"
#include "S47FreeformObservation.h"
#include "S47Happenings.h"
#include "S47Main.h"
#include "S47MessageQueue.h"
#include "S47Witness.h"
#include "S47Audio.h"
#include "S47FieldRadio.h"
#include "S47FreeformCases.h"
#include "S47FreeformJobs.h"
#include "S47Inter.h"
#include "S47Places.h"
#include "S47PointOut.h"
#include "S47Three.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "S47Taken.h"
#include "S47NightTiers.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

// FIELD-SOURCES-20261114 trinn 1: the session's part of the field's sources (S47FieldSources.h). Nothing in trinn 1 decides anything:
// it only names the source the game already knows a thing is about. Trinn 2 (below): the extra pulse's three causes, what each one
// leaves for the player to find and how it ends, and the late card held for field work.

bool FS47FreeformSession::SourcesLive() const
{
 return RulesLive();
}
FString FS47FreeformSession::SourceFor(int32 Night,const FString& Event,const FString& Place,double X,double Z)
{
 if(!SourcesLive()||Night<=0||Event.IsEmpty())return FString();
 FString Where=Place;
 // Tonight's lead keeps the event place's id it was drawn with (its source was made then; this finds it).
 if(Happenings){const FS47Happenings::FLead& L=Happenings->Lead();if(L.IsSet()&&L.Night==Night&&L.Kind==Event)Where=L.Place;}
 bool bNew=false;
 const FString Id=FieldSources.Ensure(Night,Event,Where,X,Z,WorldClock,-1,&bNew);
 if(bNew)UE_LOG(LogTemp,Display,TEXT("S47: field source %s: %s at %s (%.0f %.0f), night %d, named when it was first met"),*Id,*Event,*Where,X,Z,Night);
 return Id;
}
FString FS47FreeformSession::SourceOutTonight()
{
 if(!SourcesLive()||!Happenings||!M)return FString();
 const int32 Night=NightOf(WorldClock);
 FString Event,Title;double X=0,Z=0;bool bAhead=false;
 if(!Happenings->OutTonight(Night,Event,Title,X,Z,bAhead))return FString();
 return SourceFor(Night,Event,Title,X,Z);
}
FString FS47FreeformSession::SourceNear(double X,double Z,double AtClock) const
{
 if(!SourcesLive()||!FMath::IsFinite(AtClock))return FString();
 return FieldSources.Near(NightOf(AtClock),X,Z);
}
FString FS47FreeformSession::SourceHere() const
{
 FVector2D At;
 if(!EventPlaces||!EventPlaces->PlayerRoad(At))return FString();
 return SourceNear(At.X,At.Y,WorldClock);
}
void FS47FreeformSession::SourceLink(const FString& Id,const FString& What,const FString& Ref,double At)
{
 if(Id.IsEmpty()||!SourcesLive())return;
 FieldSources.Link(Id,What,Ref,At<0?WorldClock:At);
}

bool FS47FreeformSession::FieldSourcesSelfTest(TArray<FString>& Lines)
{
 bool bOk=true;
 const auto Check=[&bOk,&Lines](bool bGood,const TCHAR* Name){bOk&=bGood;Lines.Add(FString(bGood?TEXT("PASS "):TEXT("FAIL "))+TEXT("FIELD-SOURCES: ")+Name);};
 { // an older save, and the session's own
  FS47FreeformSession Old(nullptr);Old.Begin(nullptr);
  const S47J::FObj Was=S47J::Read(S47J::Write(Old.Save()));
  Check(Old.FieldSources.IsEmpty()&&!Was->HasField(TEXT("sources")),TEXT("a new game has an empty register and its save no \"sources\""));
  FS47FreeformSession Back(nullptr);Back.Begin(Was);
  Check(Back.FieldSources.IsEmpty()&&!Back.Save()->HasField(TEXT("sources"))&&Back.SourceFor(3,TEXT("landing"),TEXT("x"),0,0).IsEmpty()&&Back.SourceNear(0,0,3*86400.).IsEmpty(),
   TEXT("a save without \"sources\" reads as an empty register, writes none, and outside Freeform's rules nothing is named"));
  Old.Stop();Back.Stop();
 }
 { // the session's lookups (pure: no world, so not DecideTake, AfterRegistered, LeadSource or the Story-night gate; those need the
   // engine and are for the Freeform regressions): SourceFor finds a night's source by its kind, whatever title it is asked under
  FS47FreeformSession S(nullptr);S.Begin(nullptr);S.TestLiveRules();
  const double From=(3-1)*86400.+25.4*3600.;
  bool bNew=false;
  const FString Lead=S.FieldSources.Ensure(3,TEXT("landing"),TEXT("wash_north"),812.5,-1440,From,From+1.5*3600.,&bNew);
  const FString Take=S.SourceFor(3,TEXT("landing"),TEXT("The dry wash"),812.5,-1440);   // as StartAcquisition asks it (SourceOutTonight)
  const FString Bearing=S.SourceFor(3,TEXT("landing"),TEXT("The dry wash"),812.5,-1440);// as FS47Places::AfterRegistered asks it
  S.SourceLink(Take,TEXT("signal"),TEXT("FF-D0003-J2"),From-900);S.SourceLink(Bearing,TEXT("bearing"),TEXT("The dry wash"),From-600);
  Check(bNew&&Lead==TEXT("src.n3.1")&&Take==Lead&&Bearing==Lead&&S.FieldSources.All().Num()==1&&S.FieldSources.Find(Lead)->Place==TEXT("wash_north")&&S.FieldSources.Find(Lead)->Links.Num()==2,
   TEXT("SourceFor (what the take and the bearing ask) finds the night's source of a kind by its kind, under any title, and links to it"));
  const FString Here=S.SourceNear(900,-1380,From+600),Far=S.SourceNear(900+800,-1380,From+600),Next=S.SourceNear(900,-1380,From+86400.);
  Check(Here==Lead&&Far.IsEmpty()&&Next.IsEmpty(),TEXT("SourceNear (what photographs, observations and statements ask): within reach the same night; elsewhere or the next night not"));
  FS47FreeformSession Back(nullptr);Back.Begin(S47J::Read(S47J::Write(S.Save())));Back.TestLiveRules();
  bool bAgain=true;
  Check(Back.FieldSources.All().Num()==1&&Back.FieldSources.Find(Lead)&&Back.FieldSources.Find(Lead)->Links.Num()==2&&Back.FieldSources.Ensure(3,TEXT("landing"),TEXT("elsewhere"),0,0,-1,-1,&bAgain)==Lead&&!bAgain
   &&Back.SourceFor(3,TEXT("landing"),TEXT("The dry wash"),0,0)==Lead&&Back.FieldSources.Find(Lead)->X==812.5,
   TEXT("over a Continue the session keeps its sources and links, and the night's source is found again, not drawn anew"));
  S.Stop();Back.Stop();
 }
 { // SourceId on the records, each an optional key
  FS47FreeformObservation O;O.Id=TEXT("observer.day3.1");O.Event=TEXT("observer");O.Place=TEXT("array service area");O.Bearing=TEXT("NE");O.Day=3;O.Clock=3*86400.;
  FS47FreeformObservation Plain,Tied;const bool bPlain=FS47FreeformObservation::Read(O.Save(),Plain)&&!O.Save()->HasField(TEXT("src"))&&Plain.SourceId.IsEmpty();
  O.SourceId=TEXT("src.n3.1");const bool bTied=FS47FreeformObservation::Read(S47J::Read(S47J::Write(O.Save())),Tied)&&Tied.SourceId==O.SourceId;
  FS47Witness W;FS47Witness::FRec R;R.Id=TEXT("cb-wash");R.Who=TEXT("A driver on the CB");R.PlaceId=TEXT("windmill");R.Text=TEXT("Lights over the windmill.");R.Clock=3*86400.;
  const bool bAdd=W.Add(R);R.Id=TEXT("cb-wash-2");R.SourceId=TEXT("src.n3.1");W.Add(R);
  FS47Witness Wb;Wb.Load(S47J::Read(S47J::Write(W.Save())));
  const bool bWit=bAdd&&Wb.Records().Num()==2&&Wb.Records()[0].SourceId.IsEmpty()&&Wb.Records()[1].SourceId==TEXT("src.n3.1");
  FS47FreeformDirector D(nullptr);D.Begin(nullptr);auto Ds=S47J::Read(S47J::Write(D.Save()));
  {
   TArray<TSharedPtr<FJsonValue>> Cs;
   auto C=S47J::New();S47J::Set(C,TEXT("id"),TEXT("strange.scorch.n3"));S47J::Set(C,TEXT("photo"),TEXT("album4"));S47J::Set(C,TEXT("title"),TEXT("a scorched ring"));S47J::Set(C,TEXT("quality"),.3);
   auto C2=S47J::Clone(C);S47J::Set(C2,TEXT("id"),TEXT("strange.cattle.n3"));S47J::Set(C2,TEXT("src"),TEXT("src.n3.1"));
   Cs.Add(MakeShared<FJsonValueObject>(C));Cs.Add(MakeShared<FJsonValueObject>(C2));Ds->SetArrayField(TEXT("photoClaims"),Cs);
  }
  FS47FreeformDirector Db(nullptr);Db.Begin(Ds);FS47FreeformDirector Dc(nullptr);Dc.Begin(S47J::Read(S47J::Write(Db.Save())));
  const auto& Pc=Dc.PhotoClaims();
  const bool bClaims=Pc.Num()==2&&Pc[0].SourceId.IsEmpty()&&Pc[1].SourceId==TEXT("src.n3.1");
  Check(bPlain&&bTied&&bWit&&bClaims,TEXT("observations, witness statements and photograph claims keep a SourceId over a save; without one they read and write as before"));
 }
 return bOk;
}

// ---- FIELD-SOURCES-20261114 trinn 2: the extra pulse's three causes (S47FieldSources.h), the late card held for field work ----
namespace S47PulseLocal
{
 using ECause=FS47FieldSources::ECause;
 // The walkie near the rig: how far it is heard (road-local metres), and its words by how near. Never what it is.
 constexpr double RadioReach=900,RadioNear=150,RadioMid=450;
 FString RadioLine(double Metres)
 {
  return Metres<RadioNear?FString(TEXT("the ticks are loud and clean now, one a second, and a hum under them that comes and goes."))
   :Metres<RadioMid?FString(TEXT("the ticks come through the hiss, one a second, steady as a clock."))
   :FString(TEXT("under the hiss, a dry tick, then another. About a second apart."));
 }
 // The next one after this many seconds: nearer, more often.
 double RadioEvery(double Metres){return 12.+FMath::Clamp(Metres,0.,RadioReach)/30.;}
 // The click under the printer, heard within this many metres of it (three-space), every PatchEvery seconds.
 constexpr double PatchHeard=6,PatchEvery=3.2;
 FString HeldWords(){return TEXT("You're out on something. Leave the night watch, it keeps till half past six. Same pay. Go on.");}
 FString HeldNote(){return S47TextCritic::T(TEXT("NIGHT WATCH / HELD WHILE YOU ARE OUT ON FIELD WORK. IT STAYS OPEN UNTIL 06:30 AT THE FULL RATE."),TEXT("NIGHT WATCH / HELD WHILE YOU ARE OUT ON FIELD WORK. IT CAN BE TAKEN UNTIL 06:30 AT THE FULL RATE."));}
}

FS47FieldSources::ECause FS47FreeformSession::PulseCauseRule(FS47FieldSources::ECause Drawn,int32 Night,bool bFirst)
{
 using ECause=FS47FieldSources::ECause;
 if(bFirst)return ECause::Transmitter;
 return Drawn==ECause::Equipment&&Night<EquipmentFromNight?ECause::Transmitter:Drawn;
}
FS47FieldSources::ECause FS47FreeformSession::PulseCauseFor(int32 Night,bool bFirst) const
{
 using ECause=FS47FieldSources::ECause;
 if(TestCause!=ECause::None)return TestCause;
 if(const ECause Forced=FS47FieldSources::ForcedCause();Forced!=ECause::None)return Forced;
 // LOOP-R1-20261116 (Tom: «gameplay loop er viktigst»): the first pulse is always a transmitter out on the land, so the first one
 // sends the player out on a trip (THE REPEATED INTERVAL's hidden cause follows it, PulseSourceFor); the station's own cable, which
 // gives no trip, is drawn from night 3 at the earliest (a transmitter in its place before that).
 return PulseCauseRule(FS47FieldSources::DrawCause(JobSeed,Night),Night,bFirst);
}
const FS47FieldSources::FSource* FS47FreeformSession::PulseStanding(const FJob& J) const
{
 if(!SourcesLive()||J.CaseTest>=0||J.Slot!=1)return nullptr;
 const int32 Night=NightOf(WorldClock);
 for(const FS47FieldSources::FSource& S:FieldSources.All())
 {
  if(!FS47FieldSources::Stands(S,Night))continue;
  if(J.SourceId==S.Id)return &S;
  // once a night: not when another take tonight has it already (the one that made it, or one decided or recorded tonight)
  const bool bTonight=Work.ContainsByPredicate([&](const FJob& X){return &X!=&J&&X.SourceId==S.Id&&((X.Stage==EJobStage::Pointed&&X.TakeDecided==1)||(X.Stage>EJobStage::Pointed&&X.ReferenceClock>0&&NightOf(X.ReferenceClock)==Night));});
  if(!bTonight)return &S;
 }
 return nullptr;
}
FString FS47FreeformSession::PulseSourceFor(const FJob& J,bool& bInOut)
{
 using ECause=FS47FieldSources::ECause;
 if(!SourcesLive())return bInOut?SourceOutTonight():FString(); // trinn 1, as it was
 if(J.CaseTest>=0){bInOut=false;return FString();}
 if(const FS47FieldSources::FSource* S=PulseStanding(J)){bInOut=false;return S->Id;}
 const bool bFirst=FirstPulseDue(J);
 if(!bFirst&&!bInOut)return FString();
 const int32 Night=NightOf(WorldClock);
 // a pulse of tonight already made (asked again, or after a Continue): its cause holds
 if(const FS47FieldSources::FSource* Had=FieldSources.FindFor(Night,FS47FieldSources::PulseKind)){bInOut=false;return Had->Id;}
 const ECause Cause=PulseCauseFor(Night,bFirst);
 if(bFirst&&Cause!=FS47FieldSources::CauseFromCase(Cases.Get(0)?Cases.Get(0)->Truth:2))Cases.FollowCause(0,FS47FieldSources::CaseTruthOf(Cause));
 // HIVE-PLACES-20261201 (s47.hive.JobLeak): from week two, some nights, the extra pulse is one of tonight's acts leaking (never the first
 // pulse, never the station's own cable): its source stands at the act's place, cause unknown (no rig, no patch), marked as the leak
 if(!bFirst&&Cause!=ECause::Equipment)
 {
  FName LeakAct;int32 LeakSlot=-1;FString LeakPlace;double Lx=0,Lz=0;
  if(CrosstalkLeakFor(Night,LeakAct,LeakSlot,LeakPlace,Lx,Lz))
  {
   bInOut=false;bool bLeakNew=false;
   const FString LeakId=FieldSources.Ensure(Night,FS47FieldSources::PulseKind,LeakPlace,Lx,Lz,WorldClock,-1,&bLeakNew);
   FieldSources.SetCause(LeakId,ECause::Unknown);FieldSources.SetSignature(LeakId,S47Crosstalk::LeakSignature(LeakAct,LeakSlot));
   if(bLeakNew)UE_LOG(LogTemp,Display,TEXT("S47: extra pulse on %s: source %s is the hive's leak of %s (slot %d) at %s (%.0f %.0f), night %d"),*J.Id,*LeakId,*LeakAct.ToString(),LeakSlot,*LeakPlace,Lx,Lz,Night);
   return LeakId;
  }
 }
 if(Cause==ECause::Unknown&&bInOut)
 {
  // the ute-avvik as it is: the night's lead, its traces, marks and lights
  const FString Lead=SourceOutTonight();FieldSources.SetCause(Lead,ECause::Unknown);
  UE_LOG(LogTemp,Display,TEXT("S47: extra pulse on %s: what is out tonight (%s)"),*J.Id,*Lead);
  return Lead;
 }
 bInOut=false;
 FString Avoid;if(Happenings&&Happenings->Lead().IsSet()&&Happenings->Lead().Night==Night)Avoid=Happenings->Lead().Place;
 if(Avoid.IsEmpty()&&Night<=2)Avoid=FS47Places::ArcPlace(JobSeed); // the first days' windmill has its own traces
 double X=0,Z=0;
 const FString Place=FS47Places::PulsePlace(Places.Get(),Cause,JobSeed,Night,Avoid,X,Z);
 if(Place.IsEmpty())return FString();
 bool bNew=false;
 const FString Id=FieldSources.Ensure(Night,FS47FieldSources::PulseKind,Place,X,Z,WorldClock,-1,&bNew);
 FieldSources.SetCause(Id,Cause);
 if(bNew)UE_LOG(LogTemp,Display,TEXT("S47: extra pulse on %s: source %s, %s, at %s (%.0f %.0f), night %d%s"),*J.Id,*Id,FS47FieldSources::CauseName(Cause),*Place,X,Z,Night,bFirst?TEXT(", the first pulse"):TEXT(""));
 if(bNew&&Cause==ECause::Equipment)SideLogCircle(Night);
 return Id;
}
bool FS47FreeformSession::SideLogCircle(int32 Night)
{
 // LOOP-R2-SIDE-20261116 (critic, round 2: «Equipment-netter trenger feltmål»): the station's own cable gives no bearing and keeps the
 // player at the rack; the same night the side log has a faint return off the main beam, and its circle is pencilled on the map with a
 // NOW row (FS47Places::NoteCircle, NoteSide): tonight's lead when it stands at one of the land's places, else where tomorrow's trace
 // will be, else a place not looked at. It spends none of the night's pointing-out. Once a day.
 if(!Places||Places->HasNote(FS47Places::NoteSide,DayNumber))return false;
 const FString Lead=Happenings&&Happenings->Lead().IsSet()&&Happenings->Lead().Night==Night?Happenings->Lead().Place:FString();
 const FString To=FS47Places::SidePlace(Places.Get(),JobSeed,Night,Lead);
 const FS47Places::FDef* D=FS47Places::Def(To);if(!D)return false;
 double X=D->X,Z=D->Z;Places->Spot(To,X,Z);
 if(!Places->NoteCircle(FS47Places::NoteSide,To,X,Z,WorldClock,DayNumber,SideLogSpread,FS47Places::ColdAt(WorldClock)-WorldClock))return false;
 UE_LOG(LogTemp,Display,TEXT("S47: side log: the cable's night has a field circle toward %s (night %d%s)"),*To,Night,To==Lead?TEXT(", tonight's lead"):TEXT(""));
 if(M&&M->UI)M->UI->Toast(SideLogToast(),7);
 Changed();
 return true;
}
bool FS47FreeformSession::PulseRigAt(const FString& PlaceId) const
{
 if(!SourcesLive()||PlaceId.IsEmpty())return false;
 const int32 Night=NightOf(WorldClock);
 return FieldSources.All().ContainsByPredicate([&](const FS47FieldSources::FSource& S){return S.Place==PlaceId&&FS47FieldSources::CauseOf(S.Cause)==FS47FieldSources::ECause::Transmitter&&FS47FieldSources::Stands(S,Night);});
}
bool FS47FreeformSession::PulsePatchLoose() const
{
 if(!SourcesLive())return false;
 const int32 Night=NightOf(WorldClock);
 return FieldSources.All().ContainsByPredicate([Night](const FS47FieldSources::FSource& S){return FS47FieldSources::CauseOf(S.Cause)==FS47FieldSources::ECause::Equipment&&FS47FieldSources::Stands(S,Night);});
}
bool FS47FreeformSession::SettlePulse(FS47FieldSources::ECause Cause,const FString& Words,const FString& PlaceId)
{
 SettledSaid.Reset(); // DISCOVER-20261114: no line left over from an earlier call
 if(!SourcesLive())return false;
 const int32 Night=NightOf(WorldClock);
 // the one the player has in hand: its place (the rig's), or for the cable the one at the rack
 const FS47FieldSources::FSource* S=FieldSources.All().FindByPredicate([&](const FS47FieldSources::FSource& X){return FS47FieldSources::CauseOf(X.Cause)==Cause&&FS47FieldSources::Stands(X,Night)&&(PlaceId.IsEmpty()||X.Place==PlaceId);});
 if(!S)return false;
 const FString Id=S->Id;
 if(!FieldSources.Settle(Id,WorldClock))return false;
 SourceLink(Id,TEXT("trace"),Cause==FS47FieldSources::ECause::Equipment?TEXT("the feed cable"):TEXT("the rig"));
 // DISCOVER-20261114: a cause put right pays once a source, as the kind "settled" (EarnFieldFor: under the week's cap), and OPS's line
 // goes on the record and, through TakeSettledLine, on the finder's toast (FS47Places::UseRig, the lead under the printer)
 EFieldPay Why=EFieldPay::Paid;
 const int32 Paid=EarnFieldFor(SettledPay,TEXT("cause settled"),Id,TEXT("settled"),&Why);
 SettledSaid=SettledLine(Cause,Paid>0?Paid:Why==EFieldPay::Before?-1:-2);
 // a record of the station's own: what was found, in plain words (never what it was), and when (never "pulse-review", which opens line 0)
 RecordEvidence(FString::Printf(TEXT("pulse-%s-d%d"),Cause==FS47FieldSources::ECause::Equipment?TEXT("cable"):TEXT("rig"),DayNumber),Words+TEXT(" ")+SettledSaid);
 UE_LOG(LogTemp,Display,TEXT("S47: extra pulse source %s (%s) settled by the player"),*Id,FS47FieldSources::CauseName(Cause));
 Changed();
 return true;
}
FString FS47FreeformSession::PulsePacketLine(const FJob& J) const
{
 if(!SourcesLive()||J.SourceId.IsEmpty())return FString();
 const FS47FieldSources::FSource* S=FieldSources.Find(J.SourceId);
 if(!S||S->Kind!=FS47FieldSources::PulseKind)return FString();
 // HIVE-PLACES-20261201: the hive's leak, how it was keyed (its act's pattern), never what it is
 {
  FName Act;int32 Slot=-1;
  if(S47Crosstalk::LeakOf(S->Signature,Act,Slot))
  {
   ES47HivePattern P=ES47HivePattern::Survey;
   for(const FS47HiveEmission& E:S47Hive::TonightEmissions())if(E.Night==S->Night&&!E.bLure&&E.ActId==Act){P=E.Pattern;break;}
   return S47Crosstalk::LeakPacketLine(P);
  }
 }
 switch(FS47FieldSources::CauseOf(S->Cause))
 {
  case FS47FieldSources::ECause::Equipment:return TEXT("OFF-BEAM BEARING: NONE GIVEN\nTHE EXTRA TICKS REACH ALL THREE ARMS IN THE SAME INSTANT, WHEREVER THE DISHES POINT.");
  case FS47FieldSources::ECause::Transmitter:return FieldSources.Pointed(S->Id)?FString(TEXT("OFF-BEAM BEARING: AS ON THE EARLIER SLIP\nTHE EXTRA TICKS ARE STILL ON THE TAKE.")):FString();
  default:return FString();
 }
}
bool FS47FreeformSession::AtSaroNow() const{return M&&M->Web&&M->Web->Area()==TEXT("saro");}
bool FS47FreeformSession::AwayOutdoorsNow() const
{
 if(!M||!M->Web||!M->Player)return false;
 const bool bDriving=M->World&&M->World->bDriving;
 const FString Area=M->Web->Area();const FVector2D Pos(M->Player->Pos.X,M->Player->Pos.Z);const double Now=FPlatformTime::Seconds();
 if(AwayCacheFresh(Now,AwayCacheAt,Area==AwayCacheArea,bDriving==bAwayCacheDriving,FVector2D::Distance(Pos,AwayCachePos)))return bAwayCache;
 // By the area and where in it first; the roof's trace only when that leaves it open (on foot, out of SARO's ground).
 bAwayCache=S47NightTiers::AwayOutdoors(Area,Pos.X,Pos.Y,bDriving,[this]{return Taken&&Taken->Indoors();});
 AwayCacheAt=Now;AwayCacheArea=Area;AwayCachePos=Pos;bAwayCacheDriving=bDriving;
 return bAwayCache;
}
bool FS47FreeformSession::FieldWorkHolds() const
{
 if(!SourcesLive())return false;
 const int32 Night=NightOf(WorldClock);
 // TestPlace: 0 at SARO, 1 away 1 km off the source, 2 out at it, 3 away 3 km off
 bool bAway=TestPlace>=1;FVector2D At(0,0);bool bAt=false;
 if(TestPlace<0){bAway=!AtSaroNow();bAt=EventPlaces&&EventPlaces->PlayerRoad(At);}
 // PLAN-CHECK-5 / P3 (s47.case.PointOut): out at the place the case points out is field work too; the trip stands in for the card
 if(const FString Pointed=S47PointOut::PlannedPlace(*this);!Pointed.IsEmpty()&&bAway)
 {
  double Px=0,Pz=0;
  const double Metres=TestPlace>=0?(TestPlace==2?100.:TestPlace==1?1000.:TestPlace==3?3000.:-1.):bAt&&Places&&Places->Spot(Pointed,Px,Pz)?FVector2D::Distance(At,FVector2D(Px,Pz)):-1.;
  if(S47PointOut::Holds(Metres))return true;
 }
 for(const FS47FieldSources::FSource& S:FieldSources.All())
 {
  const double Metres=TestPlace>=0?(TestPlace==2?100.:TestPlace==1?1000.:TestPlace==3?3000.:-1.):bAt?FVector2D::Distance(At,FVector2D(S.X,S.Z)):-1.;
  if(FS47FieldSources::HoldsFieldWork(S,Night,Metres,bAway))return true;
 }
 return false;
}
void FS47FreeformSession::StepPulse(double Dt)
{
 using namespace S47PulseLocal;
 StepPulseCauseTest(Dt);
 if(!SourcesLive()||!FMath::IsFinite(Dt)||Dt<=0)return;
 const int32 Night=NightOf(WorldClock);
 // LATE-CARD (Tom 14 November, point 3): tonight's night watch, not begun, held once field work is under way in its window
 {
  const double Shift=FS47FreeformJobs::ShiftClock(FMath::Fmod(WorldClock,SecondsInDay));
  // back at SARO before it would have shut: the hold is let go, the card is there to be done as ever
  if(Shift<NightWatchCloses&&(TestPlace>=0?TestPlace==0:AtSaroNow()))
   for(FJob& J:Work)if(J.bHeldLate&&J.Stage==EJobStage::New){J.bHeldLate=false;UE_LOG(LogTemp,Display,TEXT("S47: night watch %s: back at SARO before 04:00, no longer held"),*J.Id);Changed();}
  FJob* Card=Work.FindByPredicate([&](const FJob& J){return NightWatch(J)&&J.Stage==EJobStage::New&&!J.bHeldLate&&J.Day>=DayNumber-1&&Shift>=EveningUp(J)&&Shift<NightWatchCloses;});
  if(Card&&!(TestPlace>=0?TestPlace==0:AtSaroNow())&&FieldWorkHolds())
  {
   Card->bHeldLate=true;
   UE_LOG(LogTemp,Display,TEXT("S47: night watch %s held for field work until 06:30 (night %d)"),*Card->Id,Night);
   // LOOP-R13B-20261117: not while Dale's bench is empty before the big night (HearsDaleNow); the toast says it alone then
   const bool bDale=M&&M->FieldRadio&&M->FieldRadio->HearsDaleNow()&&M->FieldRadio->Message(TEXT("DALE: ")+HeldWords());
   if(M&&M->UI)M->UI->Toast(HeldNote(),bDale?6:8);
   Changed();
  }
 }
 if(!M||!M->Player)return;
 // the walkie near the rig: ticks under the hiss, louder closer (whatever channel it is on: the set hears what keys close by)
 const FS47FieldSources::FSource* Rig=FieldSources.All().FindByPredicate([Night](const FS47FieldSources::FSource& S){return FS47FieldSources::CauseOf(S.Cause)==FS47FieldSources::ECause::Transmitter&&FS47FieldSources::Stands(S,Night);});
 FVector2D At(0,0);
 if(Rig&&M->FieldRadio&&M->FieldRadio->Owned()&&!M->FieldRadio->LeftOut()&&EventPlaces&&EventPlaces->PlayerRoad(At)&&FVector2D::Distance(At,FVector2D(Rig->X,Rig->Z))<=RadioReach)
 {
  const double Metres=FVector2D::Distance(At,FVector2D(Rig->X,Rig->Z));
  PulseRadioIn-=Dt;PulseRadioSaid+=Dt;
  if(PulseRadioIn<=0)
  {
   PulseRadioIn=RadioEvery(Metres);
   const float Gain=float(FMath::Lerp(.09,.025,FMath::Clamp(Metres/RadioReach,0.,1.)));
   if(M->Audio)for(int32 K=0;K<4;++K)M->Audio->Beep(2100.f,.012f,Gain,float(K*1.07));
   // TEXT-CALM-20261115 (Tom, d74: «"Ticks come through" for ofte»): the ticks are heard every time; in words only with the set up in
   // hand, when they are nearer or further than the last time they were said, and not twice in thirty seconds
   const int32 Band=S47TickText::WalkieBand(Metres,RadioNear,RadioMid);
   if(M->UI&&S47TickText::WalkieSays(M->FieldRadio->UpInView(),Band,PulseRadioBand,PulseRadioSaid))
   {
    M->UI->Toast(FS47FieldRadio::Head(M->FieldRadio->Channel())+TEXT(": ")+RadioLine(Metres),5);
    PulseRadioBand=Band;PulseRadioSaid=0;
   }
   const FS47FieldSources::FSource& Src=*Rig;
   const FS47Places::FDef* D=FS47Places::Def(Src.Place);
   const FString Key=TEXT("pulse-walkie-")+Src.Id.Replace(TEXT("."),TEXT("-"));
   if(!HasFinding(Key))
   {
    RecordEvidence(Key,FString::Printf(TEXT("Out toward %s, the walkie picked up dry ticks under the hiss, about a second apart, on every channel. They grew louder the nearer I got."),D?D->Title:TEXT("the land")));
    SourceLink(Src.Id,TEXT("signal"),TEXT("walkie"));
   }
   UE_LOG(LogTemp,Display,TEXT("S47: walkie: the rig's ticks at %.0f m (source %s)"),Metres,*Src.Id);
  }
 }
 else{PulseRadioIn=FMath::Min(PulseRadioIn,4.);PulseRadioBand=-1;PulseRadioSaid+=Dt;} // out of its reach: coming in again is a change
 // the click under the printer, in time with nothing the room does
 if(PulsePatchLoose()&&M->Web&&M->Web->Area()==TEXT("saro"))
 {
  const FVector Printer=M->Web->PropLocation(TEXT("printer"));
  const FVector Cable=Printer+FVector(0,0,-30);
  const double Metres=(S47Three::ToThree(Cable)-M->Player->Pos).Size();
  if(!Printer.IsNearlyZero()&&Metres<=PatchHeard)
  {
   PulsePatchIn-=Dt;
   if(PulsePatchIn<=0){PulsePatchIn=PatchEvery;if(M->Audio)M->Audio->Play(TEXT("small_switch"),float(.06+.16*(1.-Metres/PatchHeard)),Cable,1.35f);}
  }
  else PulsePatchIn=FMath::Min(PulsePatchIn,1.);
 }
}

// -S47PulseCauseTest: the same extra pulse with each of the three causes, through the live session, the land's places and the
// packet's bearing. Developer-driven: the days are advanced, the night's pointing-out reset and the take set up by hand; what is
// measured is what the cause makes of it (its source and place, the rig drawn, the bearing or none, the pulse standing, the end of it).
void FS47FreeformSession::StepPulseCauseTest(double Dt)
{
 using ECause=FS47FieldSources::ECause;
 if(PulseTestStage==-1)
 {
#if !UE_BUILD_SHIPPING
  PulseTestStage=FParse::Param(FCommandLine::Get(),TEXT("S47PulseCauseTest"))?0:-2;
#else
  PulseTestStage=-2;
#endif
 }
 if(PulseTestStage<0||PulseTestStage>=9)return;
 PulseTestAge+=Dt;
 if(PulseTestStage==0)
 {
  if(PulseTestAge>120&&(!M||!M->Web||!M->Web->IsLoaded()||!Places||!Director))
  {UE_LOG(LogTemp,Display,TEXT("S47: pulse cause test FAIL: no loaded world, places or director after 120 seconds (needs a Freeform game)"));PulseTestStage=9;FPlatformMisc::RequestExitWithStatus(false,1);return;}
  if(PulseTestAge<4||!M||!M->Web||!M->Web->IsLoaded()||!Places||!Director)return;
  if(!SourcesLive())TestLiveRules(); // a command-line run is a developer run: the test asks for the real rules itself
  if(!SourcesLive()){UE_LOG(LogTemp,Display,TEXT("S47: pulse cause test FAIL: needs a Freeform game with its own rules (not Story, not a developer fixture)"));PulseTestStage=9;FPlatformMisc::RequestExitWithStatus(false,1);return;}
  TestAdvance(4*86400.); // past the first nights' authored line and the first big night
  PulseTestStage=1;return;
 }
 bool bAll=true;
 for(const ECause Cause:{ECause::Equipment,ECause::Transmitter,ECause::Unknown})
 {
  TArray<FString> Why;
  const auto Need=[&Why](bool bGood,const TCHAR* What){if(!bGood)Why.Add(What);};
  TestAdvance(86400.);LapseUntakenCards();
  const int32 Night=NightOf(WorldClock);
  Director->PointNight=0;Director->PointCount=0;
  FJob* J=Work.FindByPredicate([this](const FJob& X){return X.Day==DayNumber&&X.Slot==1&&X.CaseTest<0;});
  if(!J){UE_LOG(LogTemp,Display,TEXT("S47: pulse cause test %s FAIL: no pulsar card on day %d"),FS47FieldSources::CauseName(Cause),DayNumber);bAll=false;continue;}
  TestCause=Cause;
  bool bOut=true;const FString Id=PulseSourceFor(*J,bOut);
  const FS47FieldSources::FSource* S=FieldSources.Find(Id);
  if(Cause==ECause::Unknown)
  {
   Need(bOut,TEXT("the unknown stays what is out tonight"));
   Need(!FieldSources.FindFor(Night,FS47FieldSources::PulseKind),TEXT("the unknown makes no pulse source of its own"));
   Need(!S||FS47FieldSources::CauseOf(S->Cause)==ECause::Unknown,TEXT("the night's lead has the cause unknown"));
  }
  else
  {
   Need(S&&S->Kind==FS47FieldSources::PulseKind&&FS47FieldSources::CauseOf(S->Cause)==Cause&&!bOut,TEXT("its own source with its cause"));
   Need(!S||Cause!=ECause::Equipment||S->Place==FS47Places::PatchPlace,TEXT("the equipment is at the rack"));
   Need(!S||Cause!=ECause::Transmitter||FS47Places::RigFits(S->Place),TEXT("the rig is at a place on the land"));
  }
  // the pulse's take is recorded and registered: its packet's bearing
  if(J){J->SourceId=Id;J->bTakeOut=bOut;J->Stage=EJobStage::Integrating;J->bAnomaly=true;J->ReferenceClock=WorldClock;}
  FS47Places::FTake Take;Take.Job=J->Id;Take.bTicks=true;Take.bOut=bOut;Take.SourceId=Id;
  const bool bGave=Places->AfterRegistered(true,&Take);
  if(Cause==ECause::Equipment){Need(!bGave&&!PulsePacketLine(*J).IsEmpty(),TEXT("no bearing, and the packet says the ticks reach every arm at once"));}
  if(Cause==ECause::Transmitter)
  {
   Need(bGave&&Places->HeldFor(J->Id)&&FieldSources.Pointed(Id),TEXT("the packet's bearing points at the rig"));
   FS47Places::FTake Again=Take;Again.Job=J->Id+TEXT("-again");
   Need(!Places->AfterRegistered(true,&Again),TEXT("a second take of the same source gets no second bearing"));
  }
  // the rig drawn where it stands, nowhere else
  Places->Step(.02);
  bool bRigElsewhere=false;for(const FS47Places::FDef& D:FS47Places::Defs())bRigElsewhere|=Places->RigShown(D.Id)&&!(Cause==ECause::Transmitter&&S&&S->Place==D.Id);
  Need(!bRigElsewhere,TEXT("no rig at any other place"));
  if(Cause==ECause::Transmitter&&S)Need(Places->RigShown(S->Place),TEXT("the rig is drawn at its place"));
  // standing on the next pulsar card until it is settled; the unknown is one-off
  FJob Next=*J;Next.Id=J->Id+TEXT("-next");Next.SourceId.Empty();Next.Stage=EJobStage::Pointed;Next.TakeDecided=-1;Next.bAnomaly=false;
  J->ReferenceClock=WorldClock-86400.; // as if the maker were last night's
  const bool bStands=PulseStanding(Next)!=nullptr;
  Need(bStands==FS47FieldSources::Local(Cause),TEXT("a local cause stands on the next pulsar card, the unknown does not"));
  if(Cause==ECause::Equipment)
  {
   Places->Step(.02);
   if(M->Inter&&M->Inter->Get(TEXT("ff:pulse-patch")))M->Inter->UseId(TEXT("ff:pulse-patch"));else{SettlePulse(Cause,TEXT("(the cause test: the cable seated by hand)"));TakeSettledLine();} // (no toast: OPS's line is dropped)
   Need(!PulsePatchLoose(),TEXT("seated, the cable is no longer loose"));
  }
  if(Cause==ECause::Transmitter&&S)
  {
   // TOM-SLIP-20261117: the slip that pointed at the rig is done with once it is unclipped (ticked on the notebook, off the map);
   // first the control: its circle is on the map while the rig stands
   auto RigCircle=[this,Id]{FS47MapView View;Places->FillMap(View);bool bOn=false;
    for(const FS47Places::FBearing& B:Places->Bearings())if(B.SourceId==Id&&B.bRing)
     for(const FS47MapMark& Mk:View.Marks)bOn|=Mk.Kind==TEXT("slip_circle")&&Mk.At.IsSet()&&FMath::IsNearlyEqual(Mk.At->T,B.RingX,1.)&&FMath::IsNearlyEqual(Mk.At->M,B.RingZ,1.);
    return bOn;};
   Need(RigCircle(),TEXT("while the rig stands, its bearing slip's circle is on the map"));
   const FString Place=S->Place;Places->UseRig(Place);Places->Step(.02);Need(!PulseRigAt(Place)&&!Places->RigShown(Place),TEXT("unclipped, the rig is gone"));
   Need(!RigCircle(),TEXT("unclipped, the rig's bearing slip has no circle left on the map"));
  }
  if(FS47FieldSources::Local(Cause))Need(PulseStanding(Next)==nullptr,TEXT("settled, the next take is clean"));
  J->Stage=EJobStage::Filed;J->bPaid=true;
  TestCause=ECause::None;
  const bool bGood=Why.IsEmpty();bAll&=bGood;
  UE_LOG(LogTemp,Display,TEXT("S47: pulse cause test %s %s%s%s"),FS47FieldSources::CauseName(Cause),bGood?TEXT("PASS"):TEXT("FAIL"),bGood?TEXT(""):TEXT(": "),*FString::Join(Why,TEXT("; ")));
 }
 PulseTestStage=9;
 UE_LOG(LogTemp,Display,TEXT("S47: pulse cause test %s"),bAll?TEXT("PASS"):TEXT("FAIL"));
 FPlatformMisc::RequestExitWithStatus(false,bAll?0:1);
}

bool FS47FreeformSession::PulseCauseSelfTest(TArray<FString>& Lines)
{
 using ECause=FS47FieldSources::ECause;
 bool bOk=true;
 const auto Check=[&bOk,&Lines](bool bGood,const TCHAR* Name){bOk&=bGood;Lines.Add(FString(bGood?TEXT("PASS "):TEXT("FAIL "))+TEXT("FIELD-SOURCES trinn 2: ")+Name);};
 const ECause Forced=FS47FieldSources::ForcedCause();
 { // the first pulse's cause: the case's hidden cause, or the flag's (and the case follows it)
  FS47FreeformSession S(nullptr);S.Begin(nullptr);S.TestLiveRules();S.TestFirstPulse();S.Tutorial=0;
  FJob& First=S.Work[1];
  const ECause Want=Forced!=ECause::None?Forced:ECause::Transmitter; // LOOP-R1-20261116: the first pulse is always the transmitter
  bool bOut=false;const FString Id=S.PulseSourceFor(First,bOut);
  const FS47FieldSources::FSource* Src=S.FieldSources.Find(Id);
  const bool bMade=Want==ECause::Unknown?(Src&&Src->Place==FS47Places::ArcPlace(S.JobSeed)):Src!=nullptr;
  Check(bMade&&Src&&FS47FieldSources::CauseOf(Src->Cause)==Want&&!bOut&&S.Cases.Get(0)->Truth==FS47FieldSources::CaseTruthOf(Want)&&S.PulseSourceFor(First,bOut)==Id,
   TEXT("the first pulse has its source with the case's hidden cause (or -S47PulseCause's, and the case follows), the same when asked again"));
  for(const ECause C:{ECause::Equipment,ECause::Transmitter,ECause::Unknown})
  {
   FS47FreeformSession T(nullptr);T.Begin(nullptr);T.TestLiveRules();T.TestFirstPulse();T.Tutorial=0;T.TestCause=C;
   bool bO=false;const FString I=T.PulseSourceFor(T.Work[1],bO);const FS47FieldSources::FSource* X=T.FieldSources.Find(I);
   const bool bPlace=X&&(C==ECause::Equipment?X->Place==FS47Places::PatchPlace:C==ECause::Transmitter?FS47Places::RigFits(X->Place)&&X->Place!=FS47Places::ArcPlace(T.JobSeed):X->Place==FS47Places::ArcPlace(T.JobSeed));
   Check(bPlace&&T.Cases.Get(0)->Truth==FS47FieldSources::CaseTruthOf(C),C==ECause::Equipment?TEXT("forced equipment: the rack, and the case's hidden cause is the feeder"):C==ECause::Transmitter?TEXT("forced transmitter: a place on the land (not the first days' windmill), the case's cause the local transmitter"):TEXT("forced unknown: the first night's line, the case's cause the sky"));
   T.Stop();
  }
  S.Stop();
 }
 { // LOOP-R2-SIDE-20261116: a night of the station's own cable has a field row on NOW; the others get none from it
  bool bSide=true,bOthers=true;
  for(const ECause C:{ECause::Equipment,ECause::Transmitter,ECause::Unknown})
  {
   FS47FreeformSession T(nullptr);T.Begin(nullptr);T.TestLiveRules();T.TestFirstPulse();T.Tutorial=0;T.TestCause=C;
   bool bO=false;T.PulseSourceFor(T.Work[1],bO);
   const TArray<TPair<FString,bool>> Rows=T.Places->SlipRows(T.WorldClock+60);
   const bool bRow=Rows.ContainsByPredicate([](const TPair<FString,bool>& R){return R.Key.StartsWith(TEXT("SIDE LOG / "))&&!R.Value;});
   if(C==ECause::Equipment)
   {
    const FS47Places::FBearing* B=T.Places->Bearings().FindByPredicate([](const FS47Places::FBearing& X){return X.Why==FS47Places::NoteSide;});
    bSide&=bRow&&B&&B->bRing&&FS47Places::Def(B->Target)&&!FS47Places::AtSaro(B->Target)&&!T.SideLogCircle(1);
    bOthers&=!T.Places->SlipRows(FS47Places::ColdAt(T.WorldClock)+60).ContainsByPredicate([](const TPair<FString,bool>& R){return R.Key.StartsWith(TEXT("SIDE LOG / "));});
    // over a Continue the circle is kept, and asked again the night's pulse makes no second one
    FS47FreeformSession Back(nullptr);Back.Begin(S47J::Read(S47J::Write(T.Save())));Back.TestLiveRules();
    bSide&=Back.Places->HasNote(FS47Places::NoteSide,T.DayNumber)&&!Back.SideLogCircle(1);
    Back.Stop();
   }
   else bOthers&=!bRow;
   T.Stop();
  }
  Check(bSide&&bOthers,TEXT("LOOP-R2-SIDE: a night of the station's own cable pencils one field circle with a NOW row (SIDE LOG), at a place on the land, once, gone by noon, kept over a save; a transmitter's or the unknown's night gets none"));
 }
 { // LOOP-R1-20261116: the first pulse always gives a trip; the station's own cable never before night 3
  const auto R=[](ECause D,int32 N,bool bF){return FS47FreeformSession::PulseCauseRule(D,N,bF);};
  Check(R(ECause::Equipment,1,true)==ECause::Transmitter&&R(ECause::Unknown,1,true)==ECause::Transmitter&&R(ECause::Equipment,2,false)==ECause::Transmitter
   &&R(ECause::Equipment,EquipmentFromNight,false)==ECause::Equipment&&R(ECause::Unknown,2,false)==ECause::Unknown&&R(ECause::Transmitter,1,false)==ECause::Transmitter,
   TEXT("the first pulse is always a transmitter out on the land; equipment is drawn from night 3 at the earliest (a transmitter before)"));
  FS47FreeformSession S(nullptr);S.Begin(nullptr);S.TestLiveRules();S.TestFirstPulse();S.Tutorial=0;
  bool bOut=false;const FString Id=S.PulseSourceFor(S.Work[1],bOut);const FS47FieldSources::FSource* Src=S.FieldSources.Find(Id);
  if(Forced==ECause::None)Check(Src&&FS47FieldSources::CauseOf(Src->Cause)==ECause::Transmitter&&FS47Places::RigFits(Src->Place)&&S.Cases.Get(0)->Truth==FS47FieldSources::CaseTruthOf(ECause::Transmitter),
   TEXT("a new game's first pulse: a rig on the land, and THE REPEATED INTERVAL's hidden cause the local transmitter"));
  S.Stop();
 }
 { // a local cause stands on the next pulsar card until settled, once a night; the unknown never
  for(const ECause C:{ECause::Equipment,ECause::Transmitter,ECause::Unknown})
  {
   FS47FreeformSession S(nullptr);S.Begin(nullptr);S.TestLiveRules();S.TestFirstPulse();S.Tutorial=0;S.TestCause=C;
   FJob& First=S.Work[1];bool bOut=false;First.SourceId=S.PulseSourceFor(First,bOut);First.Stage=EJobStage::Recorded;First.bAnomaly=true;First.ReferenceClock=S.WorldClock;
   const FString Place=S.FieldSources.Find(First.SourceId)?S.FieldSources.Find(First.SourceId)->Place:FString();
   const bool bRig=S.PulseRigAt(Place)==(C==ECause::Transmitter)&&S.PulsePatchLoose()==(C==ECause::Equipment);
   S.TestAdvance(86400.);
   FJob* Next=S.Work.FindByPredicate([](const FJob& J){return J.Day==2&&J.Slot==1&&J.CaseTest<0;});
   FString Phen;bool bOutThere=true;
   const bool bOdd=Next&&S.TakeAnomalous(*Next,Phen,bOutThere);
   const bool bStands=Next&&(S.PulseStanding(*Next)!=nullptr)==FS47FieldSources::Local(C)&&bOdd==FS47FieldSources::Local(C)&&!bOutThere&&Phen.IsEmpty();
   bool bSecond=true;
   if(Next&&FS47FieldSources::Local(C))
   {
    Next->Stage=EJobStage::Pointed;S.DecideTake(*Next);
    FJob Other=*Next;Other.Id=TEXT("FF-OTHER");Other.SourceId.Empty();Other.TakeDecided=-1;
    bSecond=Next->SourceId==First.SourceId&&!Next->bTakeOut&&S.PulseStanding(Other)==nullptr;
    S.SettlePulse(C,TEXT("(self-test)"));S.TakeSettledLine();Next->SourceId.Empty();Next->TakeDecided=-1;Next->Stage=EJobStage::New;
   }
   const bool bClean=!Next||S.PulseStanding(*Next)==nullptr;
   const FString Line=Next?S.PulsePacketLine(First):FString();
   const bool bPacket=C==ECause::Equipment?Line.Contains(TEXT("ALL THREE ARMS")):Line.IsEmpty();
   Check(bRig&&bStands&&bSecond&&bClean&&bPacket,C==ECause::Equipment?TEXT("equipment: the cable is loose, the pulse stands on the next card (once a night) until it is seated, and the packet says it reaches every arm at once")
    :C==ECause::Transmitter?TEXT("transmitter: the rig stands at its place, the pulse on the next card (once a night) until it is unclipped"):TEXT("unknown: no rig, no loose cable, nothing stands on the next card"));
   S.Stop();
  }
 }
 { // the night's cap holds one bearing per source: the per-source rule in the session (the slip itself needs the world: the cause test)
  FS47FreeformSession S(nullptr);S.Begin(nullptr);S.TestLiveRules();
  const FString Lead=S.FieldSources.Ensure(5,TEXT("landing"),TEXT("wash_north"),812,-1440,4*86400.+26*3600.);
  const bool bFresh=!S.FieldSources.Pointed(Lead);S.SourceLink(Lead,TEXT("bearing"),TEXT("The dry wash"));
  Check(bFresh&&S.FieldSources.Pointed(Lead),TEXT("a source's bearing is its one (FS47Places and OutThereTonight ask Pointed)"));
  S.Stop();
 }
 { // the late card: held for field work, and only then; held, it pays as one on time
  const auto Run=[](int32 Where,bool bSource,bool& bOutHeld,bool& bOutUpLate,bool& bOutShutAfter,int32& OutPay,int32& OutOnTime)
  {
   FS47FreeformSession S(nullptr);S.Begin(nullptr);S.TestLiveRules();S.TestEveningGate();S.Tutorial=0;S.TestAdvance(86400.); // day 2, 08:00
   FJob* W=S.Work.FindByPredicate([](const FJob& J){return J.Day==2&&NightWatch(J);});
   if(!W){bOutHeld=bOutUpLate=bOutShutAfter=false;OutPay=OutOnTime=-1;S.Stop();return;}
   const FString WId=W->Id;
   S.WorldClock=86400.+26*3600.; // 02:00 on day 2's shift
   if(bSource){const FString Id=S.FieldSources.Ensure(2,FS47FieldSources::PulseKind,TEXT("shack"),440,930,S.WorldClock-1800);S.FieldSources.SetCause(Id,ECause::Transmitter);S.SourceLink(Id,TEXT("bearing"),TEXT("the line shack"));}
   S.TestFieldPlace(Where);S.StepPulse(.05);
   FJob* Card=S.Work.FindByPredicate([&WId](const FJob& J){return J.Id==WId;});
   bOutHeld=Card&&Card->bHeldLate;
   S.TestFieldPlace(0);S.WorldClock=86400.+28.5*3600.; // 04:30, back at SARO
   bOutUpLate=Card&&!S.EveningGated(*Card);
   S.WorldClock=86400.+30.75*3600.; // 06:45
   bOutShutAfter=Card&&S.EveningGated(*Card);
   S.WorldClock=86400.+29*3600.;
   OutPay=Card?S.JobPay(*Card):-1;
   OutOnTime=PayAfterDays(0)+OnTimeBonus+(Card?S47LoopLedger::VirgoPayFor(Card->Slot,Card->Source,Card->CaseTest):0); // a card filed the shift it was due, and on time (LOOP-LEDGER-20261120: a Virgo A watch's $2 too)
   const S47J::FObj Saved=S47J::Read(S47J::Write(S.Save()));
   FS47FreeformSession B(nullptr);B.Begin(Saved);
   const FJob* Back=B.Work.FindByPredicate([&WId](const FJob& J){return J.Id==WId;});
   bOutHeld&=!Card||!Back||Back->bHeldLate==Card->bHeldLate;
   S.Stop();B.Stop();
  };
  bool bHeld=false,bUp=false,bShut=false;int32 Pay=0,OnTime=0;
  Run(2,true,bHeld,bUp,bShut,Pay,OnTime);
  const bool bNearOk=bHeld&&bUp&&bShut&&Pay==OnTime&&Pay>0;
  Run(1,true,bHeld,bUp,bShut,Pay,OnTime);
  const bool bAwayOk=bHeld&&bUp;
  Run(0,true,bHeld,bUp,bShut,Pay,OnTime);
  const bool bHomeOk=!bHeld&&!bUp;
  Run(3,true,bHeld,bUp,bShut,Pay,OnTime);
  const bool bFarOk=!bHeld&&!bUp;
  Run(2,false,bHeld,bUp,bShut,Pay,OnTime);
  const bool bNoneOk=!bHeld&&!bUp;
  bool bLetGo=false;
  { // held out at the source, back at SARO by 03:00: let go, and shut at 04:00 as ever
   FS47FreeformSession S(nullptr);S.Begin(nullptr);S.TestLiveRules();S.TestEveningGate();S.Tutorial=0;S.TestAdvance(86400.);
   S.WorldClock=86400.+26*3600.;
   const FString Id=S.FieldSources.Ensure(2,FS47FieldSources::PulseKind,TEXT("shack"),440,930,S.WorldClock-1800);S.FieldSources.SetCause(Id,ECause::Transmitter);
   S.TestFieldPlace(2);S.StepPulse(.05);
   FJob* W=S.Work.FindByPredicate([](const FJob& J){return J.Day==2&&NightWatch(J);});
   const bool bWas=W&&W->bHeldLate;
   S.WorldClock=86400.+27*3600.;S.TestFieldPlace(0);S.StepPulse(.05);
   const bool bGone=W&&!W->bHeldLate;
   S.WorldClock=86400.+28.5*3600.;
   bLetGo=bWas&&bGone&&W&&S.EveningGated(*W);
   S.Stop();
  }
  Check(bNearOk&&bAwayOk&&bHomeOk&&bFarOk&&bNoneOk&&bLetGo,TEXT("LATE-CARD: the night watch is held past 04:00 (to 06:30, kept over a save, paid as on time) when field work holds it, and only then: out at the source or on the way (1 km), not 3 km off, not at SARO, not with no source; back at SARO before 04:00 the hold is let go"));
 }
 return bOk;
}
