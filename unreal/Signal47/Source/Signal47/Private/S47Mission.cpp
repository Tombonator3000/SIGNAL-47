// MISSION-ALDERETE-20261115: the frame for planned scenes (S47Mission.h).
#include "S47Mission.h"

S47J::FObj FS47MissionEvidence::Save() const
{
 auto O=S47J::New();S47J::Set(O,TEXT("id"),Id);S47J::Set(O,TEXT("kind"),Kind);S47J::Set(O,TEXT("night"),Night);S47J::Set(O,TEXT("clock"),Clock);
 if(!Event.IsEmpty())S47J::Set(O,TEXT("event"),Event);if(!PhotoId.IsEmpty())S47J::Set(O,TEXT("photo"),PhotoId);if(!Where.IsEmpty())S47J::Set(O,TEXT("where"),Where);
 if(!Note.IsEmpty())S47J::Set(O,TEXT("note"),Note);if(Quality>0)S47J::Set(O,TEXT("quality"),Quality);
 return O;
}
bool FS47MissionEvidence::Read(const S47J::FObj& O,FS47MissionEvidence& Out)
{
 if(!O)return false;FS47MissionEvidence E;
 E.Id=S47J::Str(O,TEXT("id")).Left(64);E.Kind=S47J::Str(O,TEXT("kind")).Left(32);E.Event=S47J::Str(O,TEXT("event")).Left(96);E.PhotoId=S47J::Str(O,TEXT("photo")).Left(160);
 E.Where=S47J::Str(O,TEXT("where")).Left(32);E.Note=S47J::Str(O,TEXT("note")).Left(400);E.Night=FMath::Clamp(S47J::Int(O,TEXT("night")),0,100000);
 E.Clock=S47J::Num(O,TEXT("clock"),-1);E.Quality=S47J::Num(O,TEXT("quality"));
 if(E.Id.IsEmpty()||!FMath::IsFinite(E.Clock)||!FMath::IsFinite(E.Quality)||E.Quality<0||E.Quality>1)return false;
 Out=E;return true;
}

bool S47Mission::HandOver(FS47MissionState& S,const FS47MissionDef& Def,int32 Night,bool bDo)
{
 if(S.Phase.IsEmpty()||Def.LastPhase.IsEmpty()||S.Phase==Def.LastPhase||!S.Active.IsEmpty()||!S.Pending.IsEmpty()||Night<1)return false;
 if(!bDo)return true;
 S.Phase=Def.LastPhase;S.ReportLevel=FMath::Max(1,S.ReportLevel);S.ReportNight=Night;S.Vars.Add(TEXT("handedOver"),Night);
 return true;
}
bool FS47MissionState::Has(const FString& Id) const
{
 if(Id.IsEmpty())return false;
 if(Seen.Contains(Id)||Find(Id))return true;
 const double* V=Vars.Find(Id);return V&&*V!=0;
}
const FS47MissionEvidence* FS47MissionState::Find(const FString& Id) const
{
 return Evidence.FindByPredicate([&Id](const FS47MissionEvidence& E){return E.Id==Id;});
}
bool FS47MissionState::Note(const FS47MissionEvidence& E)
{
 if(E.Id.IsEmpty())return false;
 if(FS47MissionEvidence* Had=Evidence.FindByPredicate([&E](const FS47MissionEvidence& X){return X.Id==E.Id;}))
 {
  if(Had->PhotoId.IsEmpty()&&!E.PhotoId.IsEmpty()){Had->PhotoId=E.PhotoId;Had->Quality=E.Quality;}
  return false;
 }
 if(Evidence.Num()>=MaxEvidence)return false;
 Evidence.Add(E);return true;
}
bool FS47MissionState::Credit(const FString& EventId)
{
 if(EventId.IsEmpty()||Credited.Contains(EventId))return false;
 Credited.Add(EventId);return true;
}
S47J::FObj FS47MissionState::Save() const
{
 auto O=S47J::New();S47J::Set(O,TEXT("v"),1);S47J::Set(O,TEXT("phase"),Phase);
 auto SeenO=S47J::New();for(const auto& P:Seen)S47J::Set(SeenO,*P.Key,P.Value);S47J::Set(O,TEXT("seen"),SeenO);
 TArray<TSharedPtr<FJsonValue>> Ev;for(const FS47MissionEvidence& E:Evidence)Ev.Add(MakeShared<FJsonValueObject>(E.Save()));O->SetArrayField(TEXT("evidence"),Ev);
 TArray<FString> Cr=Credited.Array();Cr.Sort();S47J::Set(O,TEXT("credited"),Cr);
 auto VarsO=S47J::New();for(const auto& P:Vars)S47J::Set(VarsO,*P.Key,P.Value);S47J::Set(O,TEXT("vars"),VarsO);
 if(ReportLevel>0){S47J::Set(O,TEXT("report"),ReportLevel);S47J::Set(O,TEXT("reportNight"),ReportNight);}
 return O;
}
void FS47MissionState::Load(const S47J::FObj& O,const FS47MissionDef& Def)
{
 Reset();
 if(!O||S47J::Int(O,TEXT("v"))!=1)return;
 const FString P=S47J::Str(O,TEXT("phase"));if(Def.Phase(P))Phase=P;
 if(const auto SeenO=S47J::Obj(O,TEXT("seen")))for(const auto& Pair:SeenO->Values)
 {
  const FString Key(*Pair.Key);double N=0;if(Def.Scene(Key)&&Pair.Value.IsValid()&&Pair.Value->TryGetNumber(N)&&FMath::IsFinite(N))Seen.Add(Key,FMath::Clamp(int32(N),0,100000));
 }
 for(const auto& V:S47J::Arr(O,TEXT("evidence")))
 {
  const S47J::FObj* E=nullptr;FS47MissionEvidence Read;
  if(V.IsValid()&&V->TryGetObject(E)&&E&&FS47MissionEvidence::Read(*E,Read))Note(Read);
 }
 for(const FString& C:S47J::Strs(O,TEXT("credited")))if(!C.IsEmpty()&&C.Len()<=96&&Credited.Num()<64)Credited.Add(C);
 if(const auto VarsO=S47J::Obj(O,TEXT("vars")))for(const auto& Pair:VarsO->Values)
 {
  const FString Key(*Pair.Key);double N=0;if(Key.Len()<=48&&Vars.Num()<64&&Pair.Value.IsValid()&&Pair.Value->TryGetNumber(N)&&FMath::IsFinite(N))Vars.Add(Key,N);
 }
 ReportLevel=FMath::Clamp(S47J::Int(O,TEXT("report")),0,2);ReportNight=FMath::Max(0,S47J::Int(O,TEXT("reportNight")));
}

namespace S47Mission
{
 double LeaveOf(const FS47MissionScene& Sc){return Sc.Leave>0?Sc.Leave:FMath::Max(40.,Sc.Radius*2);}
 bool SceneOpen(const FS47MissionDef& Def,const FS47MissionState& S,const FS47MissionScene& Sc,const FS47MissionFacts& F)
 {
  if(S.Phase.IsEmpty()||F.bDriving)return false;
  if(Sc.Phases.Num()&&!Sc.Phases.Contains(S.Phase))return false;
  if(Sc.bNightOnly&&!F.bNight)return false;
  if(const int32* Was=S.Seen.Find(Sc.Id)){if(Sc.bOnce)return false;if(Sc.bOncePerNight&&*Was==F.Night)return false;}
  for(const FString& N:Sc.Needs)if(!S.Has(N))return false;
  for(const FString& N:Sc.NotWith)if(S.Has(N))return false;
  return true;
 }
 void End(const FS47MissionDef& Def,FS47MissionState& S,bool bWhole,int32 Night)
 {
  const FS47MissionScene* Sc=Def.Scene(S.Active);
  if(Sc&&(bWhole||Sc->bSeenOnStart))S.Seen.Add(Sc->Id,Night);
  if(Sc&&bWhole&&!Sc->Then.IsEmpty()&&Def.Phase(Sc->Then)&&(Sc->ThenFrom.IsEmpty()||Sc->ThenFrom.Contains(S.Phase)))S.Phase=Sc->Then;
  S.Active.Empty();S.ActiveAge=0;
 }
 bool HoldsSlot(const FS47MissionDef& Def,const FS47MissionState& S,const FS47MissionFacts& F)
 {
  const FS47MissionScene* Sc=Def.Scene(S.Active);
  if(!Sc||!Sc->bDramatic||F.bDriving)return false;
  return Sc->Anchor.IsEmpty()||!F.Near||F.Near(Sc->Anchor,LeaveOf(*Sc));
 }
 bool EventHoldsScene(bool bHoldsPlayer,bool bOwnDramatic,bool bWhereKnown,double DistanceM,double RangeM)
 {
  if(bHoldsPlayer)return true;
  return bOwnDramatic&&bWhereKnown&&FMath::IsFinite(DistanceM)&&DistanceM>=0&&DistanceM<=RangeM;
 }
 TArray<FString> HeldPlaces(const FS47MissionDef& Def,const FS47MissionState& S,int32 Night)
 {
  TArray<FString> Out;
  const bool bOpen=!S.Phase.IsEmpty()&&S.Phase!=Def.LastPhase;
  for(const FS47MissionPlace& P:Def.Places)
  {
   bool bHeld=bOpen;
   for(const FString& By:P.FollowedBy)
   {
    if(bHeld)break;
    const int32* Seen=S.Seen.Find(By);const FS47MissionEvidence* E=S.Find(By);
    bHeld=(Seen&&*Seen==Night)||(E&&E->Night==Night);
   }
   if(bHeld)Out.AddUnique(P.Id);
  }
  return Out;
 }
 ES47MissionStep Step(const FS47MissionDef& Def,FS47MissionState& S,const FS47MissionFacts& F,double Dt,FString& OutScene)
 {
  OutScene.Empty();
  if(S.Phase.IsEmpty()){if(!F.bOpen||!Def.Phase(Def.FirstPhase))return ES47MissionStep::None;S.Phase=Def.FirstPhase;}
  if(!S.Active.IsEmpty())
  {
   const FS47MissionScene* Sc=Def.Scene(S.Active);
   if(!Sc){S.Active.Empty();S.ActiveAge=0;return ES47MissionStep::None;}
   OutScene=Sc->Id;
   const bool bGone=!Sc->Anchor.IsEmpty()&&F.Near&&!F.Near(Sc->Anchor,LeaveOf(*Sc));
   if(F.bDriving||bGone||(Sc->bNightOnly&&!F.bNight)){End(Def,S,false,F.Night);return ES47MissionStep::Interrupted;}
   S.ActiveAge+=FMath::Max(0.,Dt);
   if(S.ActiveAge>=Sc->Seconds){End(Def,S,true,F.Night);return ES47MissionStep::Ended;}
   return ES47MissionStep::None;
  }
  for(const FS47MissionScene& Sc:Def.Scenes)
  {
   if(!SceneOpen(Def,S,Sc,F))continue;
   if(!Sc.Anchor.IsEmpty()&&F.Near&&!F.Near(Sc.Anchor,Sc.Radius))continue;
   if(F.Gate&&!F.Gate(Sc))continue;
   OutScene=Sc.Id;
   if(Sc.bDramatic&&F.bBusy){S.Pending=Sc.Id;return ES47MissionStep::Waiting;}
   S.Pending.Empty();S.Active=Sc.Id;S.ActiveAge=0;
   if(Sc.bSeenOnStart)S.Seen.Add(Sc.Id,F.Night);
   return ES47MissionStep::Started;
  }
  S.Pending.Empty();
  return ES47MissionStep::None;
 }

 bool SelfTest(TArray<FString>& Lines)
 {
  bool bAll=true;
  const auto Check=[&](bool b,const TCHAR* What){bAll&=b;Lines.Add(FString::Printf(TEXT("%s S47Mission: %s"),b?TEXT("PASS"):TEXT("FAIL"),What));};
  FS47MissionDef D;D.Id=TEXT("test");D.FirstPhase=TEXT("a");
  D.Phases={{TEXT("a"),TEXT("row a"),TEXT("m"),TEXT("here")},{TEXT("b"),TEXT("row b"),FString(),FString()},{TEXT("c"),FString(),FString(),FString()}};
  {FS47MissionScene S;S.Id=TEXT("cue");S.Phases={TEXT("a")};S.Anchor=TEXT("p");S.Radius=10;S.Seconds=2;S.bDramatic=false;S.bOnce=true;S.Then=TEXT("b");D.Scenes.Add(S);}
  {FS47MissionScene S;S.Id=TEXT("big");S.Phases={TEXT("a"),TEXT("b")};S.Anchor=TEXT("p");S.Radius=10;S.Leave=30;S.Seconds=5;S.Then=TEXT("c");D.Scenes.Add(S);}
  {FS47MissionScene S;S.Id=TEXT("house");S.Phases={TEXT("b"),TEXT("c")};S.Seconds=3;S.bOnce=true;S.bSeenOnStart=true;S.Then=TEXT("b");S.ThenFrom={TEXT("a")};S.Needs={TEXT("note")};D.Scenes.Add(S);}
  double Dist=100;bool bGate=true;
  FS47MissionFacts F;F.bNight=true;F.Night=1;F.Near=[&Dist](const FString&,double R){return Dist<=R;};F.Gate=[&bGate](const FS47MissionScene&){return bGate;};
  FS47MissionState St;FString Sc;
  Check(Step(D,St,F,.1,Sc)==ES47MissionStep::None&&St.Phase.IsEmpty(),TEXT("nothing opens before the facts allow it"));
  F.bOpen=true;Step(D,St,F,.1,Sc);Check(St.Phase==TEXT("a")&&St.Active.IsEmpty(),TEXT("opens on its first phase; nothing starts away from the place"));
  Dist=5;Check(Step(D,St,F,.1,Sc)==ES47MissionStep::Started&&St.Active==TEXT("cue"),TEXT("the first open scene starts at its place"));
  Step(D,St,F,1,Sc);Check(Step(D,St,F,1.1,Sc)==ES47MissionStep::Ended&&St.Phase==TEXT("b")&&St.Has(TEXT("cue")),TEXT("ends whole at its time: seen, and its next phase"));
  F.bBusy=true;Check(Step(D,St,F,.1,Sc)==ES47MissionStep::Waiting&&St.Active.IsEmpty()&&St.Pending==TEXT("big")&&!HoldsSlot(D,St,F),TEXT("a dramatic scene waits while another dramatic event has the place"));
  F.bBusy=false;Check(Step(D,St,F,.1,Sc)==ES47MissionStep::Started&&St.Active==TEXT("big")&&St.Pending.IsEmpty()&&HoldsSlot(D,St,F),TEXT("and starts when the place is free, holding it"));
  F.bDriving=true;Check(!HoldsSlot(D,St,F),TEXT("never holds the place while the player drives"));
  // MISSION-WAIT-PLACE-20261117: the dusk orb at the array (~575 m from the farm) no longer holds the barn; one at the scene does
  Check(!EventHoldsScene(false,true,true,575)&&!EventHoldsScene(false,true,false,0)&&!EventHoldsScene(false,false,true,10)&&!EventHoldsScene(false,true,true,TNumericLimits<double>::Max()),TEXT("an event at another place (far, or in another area) does not hold a planned scene"));
  Check(EventHoldsScene(false,true,true,30)&&EventHoldsScene(false,true,true,HoldRangeM)&&EventHoldsScene(true,false,false,0)&&HoldRangeM>=100&&HoldRangeM<=400,TEXT("one at the same place holds it, and so does a danger holding the player anywhere"));
  Check(Step(D,St,F,.1,Sc)==ES47MissionStep::Interrupted&&St.Active.IsEmpty()&&!St.Has(TEXT("big"))&&St.Phase==TEXT("b"),TEXT("driving off interrupts it, not seen, the phase kept"));
  F.bDriving=false;Step(D,St,F,.1,Sc);Dist=31;Check(!HoldsSlot(D,St,F)&&Step(D,St,F,.1,Sc)==ES47MissionStep::Interrupted&&!St.Has(TEXT("big")),TEXT("going away interrupts it and frees the place"));
  Dist=5;Step(D,St,F,.1,Sc);F.bNight=false;Check(Step(D,St,F,.1,Sc)==ES47MissionStep::Interrupted&&St.Active.IsEmpty()&&St.Phase==TEXT("b"),TEXT("dawn ends what is under way, the phase and notes kept"));
  // The save mid-scene: what is under way does not come back with a load.
  F.bNight=true;Step(D,St,F,.1,Sc);
  FS47MissionEvidence E;E.Id=TEXT("note");E.Kind=TEXT("note");E.Night=1;E.Clock=80000;St.Note(E);St.Vars.Add(TEXT("x"),2);
  Check(!St.Note(E)&&St.Evidence.Num()==1,TEXT("the first record of an evidence id is kept, never two"));
  FS47MissionState Back;Back.Load(S47J::Read(S47J::Write(St.Save())),D);
  Check(Back.Phase==TEXT("b")&&Back.Active.IsEmpty()&&Back.Has(TEXT("cue"))&&Back.Find(TEXT("note"))&&Back.Find(TEXT("note"))->Clock==80000&&Back.Var(TEXT("x"))==2,TEXT("the save keeps phase, scenes seen, evidence and flags; never what was under way"));
  // Seen once a night, again on the next.
  End(D,St,true,1);Check(St.Phase==TEXT("c")&&St.Seen.FindRef(TEXT("big"))==1,TEXT("a whole scene moves to its next phase"));
  F.bNight=true;Step(D,St,F,.1,Sc);Check(St.Active==TEXT("house"),TEXT("a scene that needs evidence starts once it is registered"));
  End(D,St,false,1);Check(St.Has(TEXT("house"))&&St.Phase==TEXT("c"),TEXT("seen on start: an interrupted house scene counts, and its next phase is only from where it says"));
  St.Phase=TEXT("b");Step(D,St,F,.1,Sc);Check(St.Active.IsEmpty(),TEXT("once in the mission: the house is not played again, and the barn not twice a night"));
  F.Night=2;Check(Step(D,St,F,.1,Sc)==ES47MissionStep::Started&&St.Active==TEXT("big"),TEXT("the next night the barn may come again"));
  // One credit an event id.
  Check(St.Credit(TEXT("alderete.barn"))&&!St.Credit(TEXT("alderete.barn"))&&St.Credit(TEXT("other")),TEXT("a photograph's event id is credited once"));
  FS47MissionState Older;Older.Load(S47J::Read(TEXT("{\"v\":1,\"phase\":\"nowhere\",\"seen\":{\"ghost\":1,\"cue\":1}}")),D);
  Check(Older.Phase.IsEmpty()&&!Older.Has(TEXT("ghost"))&&Older.Has(TEXT("cue")),TEXT("an unknown phase or scene in a save is dropped, never invented"));
  FS47MissionState Back2;Back2.Load(S47J::Read(S47J::Write(St.Save())),D);Check(!Back2.Credit(TEXT("alderete.barn")),TEXT("a credit survives the save"));
  // MISSION-PLACES-20261116: its places are held while it is open, and the rest of the night of their follow-up once it is over.
  {
   FS47MissionDef P=D;P.LastPhase=TEXT("c");P.Places={{TEXT("mill"),{TEXT("note")}},{TEXT("yard"),{TEXT("big")}}};
   FS47MissionState Q;Check(HeldPlaces(P,Q,1).IsEmpty(),TEXT("places: none held before it opens"));
   Q.Phase=TEXT("a");Check(HeldPlaces(P,Q,1).Num()==2,TEXT("places: all held while it is open"));
   Q.Phase=TEXT("c");Q.Note(E);Q.Seen.Add(TEXT("big"),2);
   const TArray<FString> N1=HeldPlaces(P,Q,1),N2=HeldPlaces(P,Q,2),N3=HeldPlaces(P,Q,3);
   Check(N1==TArray<FString>{TEXT("mill")}&&N2==TArray<FString>{TEXT("yard")}&&N3.IsEmpty(),TEXT("places: once over, only where it was followed up that night"));
  }
  // ERRAND-AGES-20261124: Ward's office takes it over: over, provisional, nothing under way, once
  {
   FS47MissionDef P=D;P.LastPhase=TEXT("c");
   FS47MissionState Q;
   const bool bNone=!HandOver(Q,P,4);
   Q.Phase=TEXT("a");Q.Active=TEXT("big");const bool bBusy=!HandOver(Q,P,4)&&Q.Phase==TEXT("a");
   Q.Active.Empty();const bool bAsk=HandOver(Q,P,4,false)&&Q.Phase==TEXT("a")&&Q.ReportNight==0;
   const bool bDone=HandOver(Q,P,4)&&Q.Phase==TEXT("c")&&Q.ReportLevel==1&&Q.ReportNight==4&&Q.Var(TEXT("handedOver"))==4;
   const bool bOnce=!HandOver(Q,P,5)&&Q.ReportNight==4;
   FS47MissionState Full;Full.Phase=TEXT("b");Full.ReportLevel=2;HandOver(Full,P,6);
   Check(bNone&&bBusy&&bAsk&&bDone&&bOnce&&Full.ReportLevel==2,TEXT("ERRAND-AGES: Ward's office takes over an open mission once (over, provisional, the night kept), never one not open, under way or over"));
  }
  return bAll;
 }
}
