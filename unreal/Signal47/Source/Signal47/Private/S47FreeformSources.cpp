#include "S47Freeform.h"
#include "S47EventPlaces.h"
#include "S47FieldSources.h"
#include "S47Flow.h"
#include "S47FreeformDirector.h"
#include "S47FreeformObservation.h"
#include "S47Happenings.h"
#include "S47Main.h"
#include "S47Witness.h"

// FIELD-SOURCES-20261114 trinn 1: the session's part of the field's sources (S47FieldSources.h). Nothing here decides anything:
// it only names the source the game already knows a thing is about.

bool FS47FreeformSession::SourcesLive() const
{
 return RulesLive()&&!(M&&M->Flow&&M->Flow->StoryNight());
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
