#include "S47Freeform.h"
#include "S47LoopLedger.h"
#include "S47FreeformTerminal.h"
#include "S47Album.h"
#include "S47Dossier.h"
#include "S47EventPlaces.h"
#include "S47FieldCamera.h"
#include "S47FieldPay.h"
#include "S47FieldQuestions.h"
#include "S47FieldSamples.h"
#include "S47FieldSources.h"
#include "S47FreeformDirector.h"
#include "S47FreeformWorld.h"
#include "S47Happenings.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47Nosebleed.h"
#include "S47RadioTips.h"
#include "S47SaroSave.h"
#include "S47Taken.h"
#include "S47UI.h"
#include "S47UfoTropes.h"
#include "S47Witness.h"
#include "S47World.h"
#include "S47StrikeField.h"
#include "S47Story.h"

// FIELD-SOURCES-20261114 trinn 3: the session's part of field money by source, samples as evidence, the photograph rule and the
// phenomenon's entry in the dossier. See S47FieldPay.h, S47FieldSamples.h, S47Dossier.h («trinn 3») and KRITIKK_20261114.md
// («Trinn 3 – slik det er kodet»). Story nights never come here (RulesLive, SourcesLive).

namespace S47FieldEvidenceLocal
{
 // What a source's kind left among the night's records (FS47Happenings::NightKeys): it happened, not only planned.
 FString RecordPrefix(const FString& Kind)
 {
  if(Kind==TEXT("landing"))return TEXT("landing_");
  if(Kind==TEXT("carcass"))return TEXT("carcass_d");
  if(Kind==TEXT("missing_person"))return TEXT("missing_d");
  if(Kind==TEXT("stranded_rv"))return TEXT("rv_d");
  if(Kind==TEXT("cb_stranded"))return TEXT("cb_");
  return Kind+TEXT("_");
 }
 const TCHAR* const BloodWords=TEXT("dried blood under my nose");
 const TCHAR* const FogRecord=TEXT("The camera came through the light with me. Whatever was on the roll since it last went in the tank is fogged: not an original any more.");
}

bool FS47FreeformSession::CloseWork(double From,double Until,double TakenAt,bool bNearBeing)
{
 if(bNearBeing)return true;
 if(From<0||TakenAt<0||!FMath::IsFinite(TakenAt))return false;
 const double End=Until>=From?Until:From+CloseWorkWindow;
 return TakenAt>=From-60&&TakenAt<=End;
}
int32 FS47FreeformSession::EarnFieldFor(int32 Offer,const TCHAR* Kind,const FString& Ref,const FString& Type,EFieldPay* OutWhy,double TakenAt,bool bNearBeing)
{
 if(OutWhy)*OutWhy=EFieldPay::Paid;
 // STANDING-20261124 (s47.econ.EvidenceStanding): the land's evidence other than a photograph (a jar, a logger tape or a slip's recording,
 // a plaster cast) pays half the offer and goes in Dr. Ward's file by it (RecordMarks), paid or capped. A photograph's pay and grade
 // are its caller's (ClaimReward); a mission's report, reading or follow-up, a settled cause, a witness, the array's take keep their
 // published pay and are no evidence of this kind (bAsIs: none of this).
 const bool bAsIs=!(Type.StartsWith(TEXT("sample"))||Type==TEXT("logger")||Type==TEXT("recording")||Type==TEXT("cast"));
 LastStandingOffered=LastStandingCounted=0;
 const int32 Amount=bAsIs?Offer:EvidencePay(Offer);
 if(Amount<=0)return 0;
 const auto Standing=[this,bAsIs,Offer]{if(!bAsIs)NoteStanding(RecordMarks(Offer));};
 const int32 Week=FS47FieldPay::WeekOf(DayNumber);
 const auto Said=[OutWhy,Amount](int32 Paid){if(OutWhy&&Paid<Amount)*OutWhy=EFieldPay::Capped;return Paid;};
 if(!SourcesLive()||!FS47FieldPay::Sound(Ref,Type))
 {
  const int32 Paid=EarnSide(Amount,Kind);Standing();
  if(SourcesLive())FieldPay.Plain(Week,Amount,Paid);
  // LOOP-R4C: close work could only be had at a field source; a frame got near the being (or good, or flashed from near:
  // FS47FreeformDirector::CloseShot) away from one is close work too
  if(bNearBeing&&SourcesLive())
  {
   EarnOutside(CloseWorkPay,TEXT("close work"));
   if(!SlipNote(FString::Printf(TEXT("+$%d close work"),int32(CloseWorkPay)))&&M&&M->UI)M->UI->Toast(FString::Printf(TEXT("+$%d close work, outside the field allowance."),int32(CloseWorkPay)),4); // LOOP-LEDGER-20261120
  }
  return Said(Paid);
 }
 if(FieldPay.Has(Ref,Type))
 {
  FieldPay.Refused(Week);
  if(OutWhy)*OutWhy=EFieldPay::Before;
  UE_LOG(LogTemp,Display,TEXT("S47: field pay %s for %s / %s: $%d offered, paid before, $0"),Kind?Kind:TEXT("?"),*Ref,*Type,Amount);
  return 0;
 }
 // ECON-R3-20261117 (foreløpig): risk pays, outside the cap: evidence got while the source was live, or near the being
 const FS47FieldSources::FSource* Src=FieldSources.Find(Ref);
 const bool bClose=Src&&CloseWork(Src->From,Src->Until,TakenAt,bNearBeing);
 CloseTail=bClose?int32(CloseWorkPay):0;
 const int32 Paid=EarnSide(Amount,Kind);
 CloseTail=0;Standing();
 const uint8 AskedBefore=S47FieldQuestions::On()?S47FieldQuestions::Answered(FieldPay.All(),Ref):uint8(0); // FELT-0212: what the place answered before
 FieldPay.Note(Ref,Type,Kind?Kind:TEXT(""),Amount,Paid,Week,WorldClock);
 if(bClose)
 {
  EarnOutside(CloseWorkPay,TEXT("close work"));
  if(!SlipNote(FString::Printf(TEXT("+$%d close work"),int32(CloseWorkPay)))&&Paid<=0&&M&&M->UI)M->UI->Toast(FString::Printf(TEXT("+$%d close work, outside the field allowance."),int32(CloseWorkPay)),4); // LOOP-LEDGER-20261120
 }
 // LOOP-R2A-20261116: the first of each kind of source, outside the allowance (also when it is used up); ECON-R3: else the week's new kind
 if(PayFirstKind(Ref,Type)<=0)PayWeekKind(Ref,Type);
 // FELT-0212 (s47.field.Questions): a place answering its 2nd or 3rd question is felt and paid outside the allowance; the slip lists them
 if(S47FieldQuestions::On())S47FieldQuestions::Settle(*this,M,Ref,AskedBefore);
 UE_LOG(LogTemp,Display,TEXT("S47: field pay %s for %s / %s: $%d of $%d offered; %s"),Kind?Kind:TEXT("?"),*Ref,*Type,Paid,Amount,*FieldPay.SourceLine(Ref));
 UE_LOG(LogTemp,Display,TEXT("S47: %s"),*FieldPay.WeekLine(Week,SideCapNow(),SideWeek==Week?SidePaid:-1));
 return Said(Paid);
}
FString FS47FreeformSession::FieldPayLine(int32 Paid,EFieldPay Why)
{
 if(Paid>0)return Why==EFieldPay::Capped?FString::Printf(TEXT("$%d from the field allowance, all that is left of it this week."),Paid):FString::Printf(TEXT("$%d from the field allowance."),Paid);
 return Why==EFieldPay::Before?FString(TEXT("Paid for before: no field credit this time.")):FString(TEXT("Field allowance used up this week: no payment."));
}
FString FS47FreeformSession::PayRecording(const FString& Ref,const TCHAR* Kind,int32 Amount)
{
 EFieldPay Why=EFieldPay::Paid;
 const int32 Paid=EarnFieldFor(Amount,Kind,Ref,TEXT("logger"),&Why);
 UE_LOG(LogTemp,Display,TEXT("S47: recording %s (%s): $%d of $%d"),*Ref,Kind?Kind:TEXT("?"),Paid,Amount);
 const FString Standing=StandingNow(); // STANDING-20261124 (s47.econ.EvidenceStanding)
 return Standing.IsEmpty()?FieldPayLine(Paid,Why):FieldPayLine(Paid,Why)+TEXT(" ")+Standing;
}
FString FS47FreeformSession::WardDueRow() const
{
 int32 Jars=0;double Due=-1;
 for(const FS47FieldSamples::FSample& S:Samples.All())if(S.ReadAt>=0&&S.WardDue>=0&&S.WardAt<0){++Jars;Due=Due<0?S.WardDue:FMath::Min(Due,S.WardDue);}
 if(Jars==0)return FString();
 const int32 Hour=FMath::Clamp(int32(FMath::Fmod(FMath::Max(0.,Due),86400.)/3600.),0,23);
 const int32 Pay=EvidencePay(S47Samples::WardPay); // STANDING-20261124: half with s47.econ.EvidenceStanding
 return Jars==1?FString::Printf(TEXT("Ward's reply due %02d:00: $%d"),Hour,Pay):FString::Printf(TEXT("Ward's replies due %02d:00: $%d each, %d jars"),Hour,Pay,Jars);
}
FString FS47FreeformSession::PaidBeforeLine(const TCHAR* What)
{
 return FString::Printf(TEXT("A %s from this place and night was paid for before: this one goes in the file, not in the allowance."),What?What:TEXT("record"));
}
FString FS47FreeformSession::FogRefusal(){return TEXT("OPS: The negative of this frame went through the light and is fogged. A print without its original cannot be registered.");}
TArray<FString> FS47FreeformSession::FieldEvidenceWords()
{
 return {S47FieldEvidenceLocal::FogRecord,FogRefusal(),PaidBeforeLine(TEXT("photograph")),PaidBeforeLine(TEXT("statement")),
  TEXT("OPS registered the field photograph. ")+PaidBeforeLine(TEXT("photograph")),TEXT("Your photograph backs up a statement. ")+PaidBeforeLine(TEXT("statement")),
  TEXT("On the roll. A photograph of this place and night is already paid; this one goes in the file."),TEXT("Not from the cab."),TEXT("My papers are as I left them. The back of the camera is warm to the touch.")};
}

// ---------- the photograph rule ----------
int32 FS47FreeformSession::FogFrames(const TArray<FString>& ShotIds)
{
 int32 Made=0;
 for(const FString& Id:ShotIds)if(!Id.IsEmpty()&&FoggedShots.Num()<512&&!FoggedShots.Contains(Id)){FoggedShots.Add(Id);++Made;}
 if(Made>0)
 {
  RecordEvidence(FString::Printf(TEXT("fogged-%d-%d"),DayNumber,int32(FMath::Max(0.,WorldClock))),S47FieldEvidenceLocal::FogRecord);
  UE_LOG(LogTemp,Display,TEXT("S47: photograph rule: %d frames on the roll in the camera fogged in the light (not secured)"),Made);
  SyncFog();
 }
 return Made;
}
void FS47FreeformSession::SyncFog()
{
 if(!Director)return;
 // review: a claim whose print was fogged falls back to a secured print of the same claim first
 if(M&&M->Night&&M->Night->Album)Director->SecureClaims(M->Night->Album->Shots(),FoggedShots);
 for(const FS47FreeformDirector::FPhotoClaim& Claim:Director->PhotoClaims())
  if(Unknowns.HasTag(Claim.Id))Unknowns.SetLost(Claim.Id,!Claim.PhotoId.IsEmpty()&&FoggedShots.Contains(Claim.PhotoId));
}

int32 FS47FreeformSession::FogTheRoll()
{
 if(bFogDone)return LastFogCount;
 bFogDone=true;LastFogCount=0;
 if(!M||!SourcesLive()||S47SaroSave::InStation(M)||!M->FieldCamera||!M->FieldCamera->bHave||!M->Night||!M->Night->Album)return 0;
 TArray<FString> OnRoll;
 for(const FS47AlbumShot& Shot:M->Night->Album->Shots())if(Shot.LabStage==0&&!Shot.bUnavailable&&!Shot.IsAway()&&!Shot.bInTrail)OnRoll.Add(Shot.Id); // (film at the town lab is not in the camera: it cannot fog; nor is the trail camera's roll out at its post, TRAIL-CAM-20261114)
 FogFrames(OnRoll);
 LastFogCount=OnRoll.Num();
 return LastFogCount;
}
// ---------- samples ----------
FString FS47FreeformSession::SourcePlaceTitle(const FS47FieldSources::FSource& Source) const
{
 if(EventPlaces&&!Source.Place.IsEmpty())
 {
  const FString Title=EventPlaces->TitleOf(Source.Place);
  if(!Title.IsEmpty()&&Title!=TEXT("somewhere out there"))return Title;
 }
 return Source.Place;
}
// N-73: what the blood of a nosebleed is paid under: what the taking's own blood jar is paid under (its source, else the taking's key), so the
// taking's jar and a bleed's jar are one piece of evidence for Dr. Ward whatever source either was taken at (FS47FieldPay: once a source and a
// kind). The taking is the newest one at or before the bleed. Any other ref, or s47.body.Nosebleed 0, is its own.
FString FS47FreeformSession::BloodPayRef(const FString& Ref) const
{
 if(!S47Nosebleed::On()||!S47Nosebleed::IsKey(Ref))return Ref;
 const double At=S47Nosebleed::ClockOf(Ref);FString Best;double BestAt=-1;
 for(const TPair<FString,FString>& Kept:Findings)
 {
  if(!Kept.Key.StartsWith(TEXT("taken-")))continue;
  FString Day,Clk;if(!Kept.Key.RightChop(6).Split(TEXT("-"),&Day,&Clk))continue;
  const double T=FCString::Atod(*Clk);
  if(T<=At&&T>BestAt){Best=Kept.Key;BestAt=T;}
 }
 if(Best.IsEmpty())return Ref;
 for(const FS47FieldSamples::FSample& J:Samples.All())if(J.Ref==Best&&J.Kind==S47Samples::EKind::Blood&&!J.SourceId.IsEmpty())return J.SourceId;
 return Best;
}
int32 FS47FreeformSession::TakeSampleAt(double X,double Z,FString& Words)
{
 using namespace S47Samples;
 Words.Reset();
 if(!SourcesLive()||!FMath::IsFinite(X)||!FMath::IsFinite(Z))return 0;
 if(Samples.Free()<=0){Words=FullToast();return 0;}
 // TOWN-SHOPS-20261114: a jar taken is one used (it goes on to Dr. Ward): the case is refilled from the station's stock of empty jars
 // A bag does instead for plants, hair and fluid where there are bags (it saves a jar); without gloves a wet one is a thought, not a stop.
 const bool bStock=Field&&Field->StockLive();
 bool bNoJar=false;
 const double Now=WorldClock;const int32 Night=NightOf(Now);
 struct FCand{ETrace Trace;FString Ref,Source,Place;double Away=0;bool bHair=false;};
 TArray<FCand> Cands;
 // The blood under the nose, for a few hours after being taken from the field (FS47Taken's record of it: "taken-<day>-<clock>").
 {
  FString Best;double BestAt=-1;
  for(const TPair<FString,FString>& Kept:Findings)
  {
   if(!Kept.Key.StartsWith(TEXT("taken-"))||!Kept.Value.Contains(S47FieldEvidenceLocal::BloodWords))continue;
   FString Day,At;if(!Kept.Key.RightChop(6).Split(TEXT("-"),&Day,&At))continue;
   const double Safe=FCString::Atod(*At);
   if(Now-Safe>=0&&Now-Safe<=BloodFor&&Safe>BestAt){Best=Kept.Key;BestAt=Safe;}
  }
  if(!Best.IsEmpty())
  {
   const FString Src=SourceNear(X,Z,Now);const FS47FieldSources::FSource* S=FieldSources.Find(Src);
   Cands.Add({ETrace::Taken,Best,Src,S?SourcePlaceTitle(*S):FString(TEXT("where I came to")),-1});
  }
  // N-88 (s47.body.HairOut): the hair where the head lay, for HairFor after the taking: a candidate of its own, tried after every other
  // (Away is huge), only the hair (the blood has its own, within BloodFor).
  if(S47Samples::HairOn())
  {
   FString HairKey;double HairAt=-1;
   for(const TPair<FString,FString>& Kept:Findings)
   {
    if(!Kept.Key.StartsWith(TEXT("taken-"))||!Kept.Value.Contains(S47FieldEvidenceLocal::BloodWords))continue;
    FString Day,At;if(!Kept.Key.RightChop(6).Split(TEXT("-"),&Day,&At))continue;
    const double Safe=FCString::Atod(*At);
    if(HairFresh(Now-Safe)&&Safe>HairAt){HairKey=Kept.Key;HairAt=Safe;}
   }
   if(!HairKey.IsEmpty())
   {
    const FString Src=SourceNear(X,Z,Now);const FS47FieldSources::FSource* S=FieldSources.Find(Src);
    FCand H{ETrace::Taken,HairKey,Src,S?SourcePlaceTitle(*S):FString(TEXT("where I came to")),1e12};H.bHair=true;Cands.Add(H);
   }
  }
  // N-73 (s47.body.Nosebleed): the nose bleeding again, for an hour (BleedFor). Its own jar, but the same blood in Dr. Ward's file:
  // WardReplies pays it under the taking's key (BloodPayRef), so a second jar of it never pays twice.
  FString Bleed;double BleedAt=-1;
  for(const TPair<FString,FString>& Kept:Findings)
  {
   if(!S47Nosebleed::IsKey(Kept.Key)||!Kept.Value.Contains(S47FieldEvidenceLocal::BloodWords))continue;
   const double At=S47Nosebleed::ClockOf(Kept.Key);
   if(Now-At>=0&&Now-At<=S47Nosebleed::BleedFor&&At>BleedAt){Bleed=Kept.Key;BleedAt=At;}
  }
  if(!Bleed.IsEmpty()&&S47Nosebleed::On())
  {
   const FString Src=SourceNear(X,Z,Now);const FS47FieldSources::FSource* S=FieldSources.Find(Src);
   Cands.Add({ETrace::Taken,Bleed,Src,S?SourcePlaceTitle(*S):FString(TEXT("where I stood")),-1});
  }
 }
 // The ground of a field source of tonight or last night, within reach of its place, once it began and while it is fresh: there
 // only where it happened (a link realised, or the night's own record of it).
 for(const FS47FieldSources::FSource& S:FieldSources.All())
 {
  if(S.Night!=Night&&S.Night!=Night-1)continue;
  const double Away=FVector2D::Distance(FVector2D(S.X,S.Z),FVector2D(X,Z));
  if(Away>ReachM)continue;
  const double Began=S.From>=0?S.From:-1;
  if(Began>=0&&(Now<Began||Now>Began+FreshFor))continue;
  bool bHappened=S.Links.ContainsByPredicate([](const FS47FieldSources::FLink& L){return L.bRealised;});
  if(!bHappened)
  {
   const FString Prefix=S47FieldEvidenceLocal::RecordPrefix(S.Kind);
   for(const TPair<FString,int32>& Day:FindingDays)if(Day.Key.StartsWith(Prefix)&&Day.Value>=S.Night){bHappened=true;break;}
  }
  if(!bHappened)continue;
  Cands.Add({TraceFor(S.Kind,S.Cause),S.Id,S.Id,SourcePlaceTitle(S),Away});
 }
 // STRIKE-FIELD-20261116: on Tafoya Flat, a fulgurite (its fused sand, then the scorched brush round it) or a fresh burn (the brush)
 if(StrikeField){FString Ref;double Away=0;bool bGlass=false;if(StrikeField->SampleHere(X,Z,4,Ref,Away,bGlass))Cands.Add({ETrace::Strike,Ref,StrikeField->SourceId(),S47StrikeField::Title(),Away});}
 Cands.Sort([](const FCand& A,const FCand& B){return A.Away<B.Away;});
 for(const FCand& C:Cands)for(const EKind K:KindsAt(C.Trace))
 {
  if(Samples.Has(C.Ref,K))continue;
  if(C.Trace==ETrace::Taken&&(K==EKind::Hair)!=C.bHair)continue; // N-88: hair only from its own candidate, and it takes nothing else
  if(C.Trace==ETrace::Strike&&K==EKind::Soil&&!C.Ref.StartsWith(TEXT("fulg.")))continue; // a burn without glass in it: the brush only
  const bool bBag=bStock&&Baggable(K)&&Field->InventoryCount(TEXT("bags"))>0;
  if(bStock&&!bBag&&Field->InventoryCount(TEXT("jar"))<=0){bNoJar=true;continue;}
  const int32 Jar=Samples.Take(K,C.Trace,C.Ref,C.Source,C.Place,X,Z,Now,Night);
  if(Jar<=0)continue;
  if(bStock)Field->UseFieldSupply(bBag?TEXT("bags"):TEXT("jar"));
  if(C.Trace==ETrace::Strike&&StrikeField)StrikeField->Sampled(C.Ref,K==EKind::Soil);
  RecordEvidence(FString::Printf(TEXT("sample.jar%d"),Jar),JarLine(Jar,K,C.Trace,C.Place,Now));
  UE_LOG(LogTemp,Display,TEXT("S47: sample kit: jar %d, %s (%s) at %.0f %.0f, source %s"),Jar,KindId(K),TraceId(C.Trace),X,Z,C.Source.IsEmpty()?TEXT("none"):*C.Source);
  Words=TookToast(Jar,K,C.Trace);
  if(bBag)Words+=BagNote();
  if(bStock&&(K==EKind::Fluid||K==EKind::Blood)&&Field->InventoryCount(TEXT("gloves"))<=0)Words+=BareHandsNote();
  if(bStock&&!C.Source.IsEmpty())Words+=Field->TieFlagging(X,Z,C.Place); // a strip of flagging at the place, onto the map, once a place
  TierSound(S47Feedback::TierOf(S47Feedback::EEvent::SampleJar)); // FEEL-TIERS-20261117: the jar is a receipt, heard
  Changed();
  return Jar;
 }
 if(const int32 Sleeve=TakeSleeveSample(X,Z,Words);Sleeve>0)return Sleeve; // GEIGER-USE-20261114: the sleeve the counter read
 if(Words.Equals(NoJarToast()))bNoJar=true; // the sleeve wanted a jar the station has none of
 Words=bNoJar?NoJarToast():Cands.IsEmpty()?NothingToast():AllTakenToast();
 return 0;
}
// GEIGER-USE-20261114 (S47GeigerSurvey.h): after coming to, the counter held to the sleeve read over background (FS47Happenings'
// record of it); for a few hours a swab of it goes in a jar, tied to the source where it happened when there is one.
int32 FS47FreeformSession::TakeSleeveSample(double X,double Z,FString& Words)
{
 using namespace S47Samples;
 if(!Happenings||!SourcesLive()||Samples.Free()<=0)return 0;
 const FString Ref=Happenings->SleeveRecord(WorldClock);
 if(Ref.IsEmpty()||Samples.Has(Ref,EKind::Fluid))return 0;
 const FString Src=SourceNear(X,Z,WorldClock);const FS47FieldSources::FSource* S=FieldSources.Find(Src);
 const FString Place=S?SourcePlaceTitle(*S):FString(TEXT("where I came to"));
 // TOWN-SHOPS-20261114 (merge): the swab goes in a bag where there are bags, else in an empty jar from the station's stock.
 const bool bStock=Field&&Field->StockLive();
 const bool bBag=bStock&&Baggable(EKind::Fluid)&&Field->InventoryCount(TEXT("bags"))>0;
 if(bStock&&!bBag&&Field->InventoryCount(TEXT("jar"))<=0){Words=NoJarToast();return 0;}
 const int32 Jar=Samples.TakeSleeve(Ref,Src,Place,X,Z,WorldClock,NightOf(WorldClock));
 if(Jar<=0)return 0;
 if(bStock)Field->UseFieldSupply(bBag?TEXT("bags"):TEXT("jar"));
 RecordEvidence(FString::Printf(TEXT("sample.jar%d"),Jar),JarLine(Jar,EKind::Fluid,ETrace::Taken,Place,WorldClock));
 UE_LOG(LogTemp,Display,TEXT("S47: sample kit: jar %d, the sleeve (%s), source %s"),Jar,*Ref,Src.IsEmpty()?TEXT("none"):*Src);
 Words=TookToast(Jar,EKind::Fluid,ETrace::Taken);
 if(bBag)Words+=BagNote();
 if(bStock&&Field->InventoryCount(TEXT("gloves"))<=0)Words+=BareHandsNote();
 Changed();
 return Jar;
}
int32 FS47FreeformSession::JarsForBench()
{
 Samples.BringIn();
 int32 N=0;for(const FS47FieldSamples::FSample& S:Samples.All())N+=S.bIn&&S.ReadAt<0?1:0;
 return N;
}
int32 FS47FreeformSession::NextJarForBench()
{
 Samples.BringIn();
 const FS47FieldSamples::FSample* S=Samples.NextToRead();
 return S?S->Jar:0;
}
bool FS47FreeformSession::ReadNextSample(FString& Words)
{
 const int32 Jar=NextJarForBench();
 if(Jar<=0){Words=S47Samples::NoneToReadToast();return false;}
 return ReadJar(Jar,Words);
}
bool FS47FreeformSession::ReadJar(int32 Jar,FString& Words)
{
 using namespace S47Samples;
 FS47FieldSamples::FSample* S=Samples.Find(Jar);
 if(!S||!S->bIn||S->ReadAt>=0){Words=NoneToReadToast();return false;}
 S->ReadAt=WorldClock;S->WardDue=WardDue(WorldClock);
 int32 Var=S->Jar;
 if(S->Kind==EKind::Hair&&S->Trace==ETrace::Taken)
 {
  // N-88: the one measurement of the player a night can hold (N-74's gate): cut on a free night, which takes the night; else shed
  const int32 ReadNight=NightOf(WorldClock);
  S->bCut=HairIsCut(HairOn(),S47UfoTropes::StudyTaken(ReadNight));
  if(S->bCut)S47UfoTropes::NoteWatched(ReadNight,TEXT("hair"));
  Var=S->bCut?1:0;
  UE_LOG(LogTemp,Display,TEXT("S47: samples: hair from the operator (jar %d, %s)"),S->Jar,S->bCut?TEXT("cut"):TEXT("shed"));
 }
 RecordEvidence(FString::Printf(TEXT("sample-read.jar%d"),S->Jar),BenchText(S->Jar,S->Kind,S->Trace,Var));
 UE_LOG(LogTemp,Display,TEXT("S47: sample jar %d read at the TEST LAB; Dr. Ward's reply due at %.0f"),S->Jar,S->WardDue);
 // the bench's own short printout, then that it goes on (the whole reading is in the notebook's records)
 Words=FString::Printf(TEXT("TEST LAB / JAR %d / %s: %s %s"),S->Jar,*S47Samples::Label(S->Kind,S->Trace).ToUpper(),*BenchShort(S->Kind,S->Trace,Var),*BenchToast(S->Jar));
 Changed();
 return true;
}
int32 FS47FreeformSession::WardReplies()
{
 using namespace S47Samples;
 int32 Made=0;
 for(const int32 Jar:Samples.WardDueBy(WorldClock))
 {
  FS47FieldSamples::FSample* S=Samples.Find(Jar);if(!S)continue;
  // LOOP-R2A-20261116: a full telex does not lose her reply: it waits, unpaid, until the machine has room (the next look)
  if(TelexSheets.Num()>=MostTelex){UE_LOG(LogTemp,Display,TEXT("S47: Dr. Ward's reply on jar %d waits: the telex is full"),Jar);break;}
  // N-73: a bleed's blood is paid under what the taking's blood is paid under, before any source of its own (BloodPayRef)
  const FString Ref=(S47Nosebleed::On()&&S47Nosebleed::IsKey(S->Ref))?BloodPayRef(S->Ref):S->SourceId.IsEmpty()?S->Ref:S->SourceId,Type=PayType(S->Kind);
  int32 Code=0;
  if(SourcesLive()&&FieldPaidFor(Ref,Type)){FieldPay.Refused(FS47FieldPay::WeekOf(DayNumber));Code=-1;S->Paid=0;}
  else{const int32 Paid=EarnFieldFor(WardPay,TEXT("sample to Dr. Ward"),Ref,Type,nullptr,S->At);S->Paid=Paid;Code=Paid>0?Paid:-2;}
  S->WardAt=WorldClock;
  const FString Standing=Code==-1?FString():StandingNow(); // STANDING-20261124 (s47.econ.EvidenceStanding): her file, under her reply
  const int32 WardVar=S->Kind==EKind::Hair&&S->Trace==ETrace::Taken?(S->bCut?1:0):Jar; // N-88: the hair's reading, not the jar's number
  const FString Page=WardText(Jar,S->Kind,S->Trace,WardVar,Code)+(Standing.IsEmpty()?FString():TEXT("\n")+Standing);
  QueueTelex(FString::Printf(TEXT("telex-sample-%d"),Jar),FString::Printf(TEXT("Dr. Ward's office: jar %d"),Jar),TEXT("TELEX / READ"),Page);
  RecordEvidence(FString::Printf(TEXT("sample-ward.jar%d"),Jar),Page);
  UE_LOG(LogTemp,Display,TEXT("S47: Dr. Ward's reply on jar %d (%s), paid %d"),Jar,*Ref,S->Paid);
  ++Made;
 }
 if(Made>0)Changed();
 return Made;
}
bool FS47FreeformSession::UseSampleKit()
{
 if(!M||!SourcesLive())return false;
 FString Words;
 // trinn 3 (Tom): the jars are read at the bench in the east wing, in its sample holder, not with the key anywhere at SARO
 if(S47SaroSave::InStation(M)){const int32 Waiting=JarsForBench();Words=Waiting>0?S47Samples::AtBenchToast():S47Samples::NoneToReadToast();}
 else if(M->World&&M->World->bDriving)Words=TEXT("Not from the cab.");
 else
 {
  FVector2D At;
  if(!EventPlaces||!EventPlaces->PlayerRoad(At))Words=S47Samples::NothingToast();
  else TakeSampleAt(At.X,At.Y,Words);
 }
 if(M->UI&&!Words.IsEmpty())M->UI->Toast(Words,5.f);
 return true;
}

// ---------- the phenomenon's entry ----------
FString FS47FreeformSession::SourceEntry(const FString& SourceId) const
{
 using S47Dossier::ERow;
 const FS47FieldSources::FSource* S=FieldSources.Find(SourceId);
 if(!S)return FString();
 TArray<FString> Rows;
 const auto Add=[&Rows](ERow What,const FString& Said){Rows.AddUnique(S47Dossier::EntryRow(What,Said));};
 for(const FS47FieldSources::FLink& L:S->Links)
 {
  if(!L.bRealised)continue;
  if(L.What==TEXT("signal"))Add(ERow::Signal,TEXT("ON THE RECEIVER / JOB ")+L.Ref.ToUpper());
  else if(L.What==TEXT("bearing"))Add(ERow::Bearing,TEXT("THE ARRAY POINTED THERE"));
  else if(L.What==TEXT("light"))Add(ERow::Light,TEXT("SEEN OVER THE PLACE"));
  else if(L.What==TEXT("trace"))Add(ERow::Trace,TEXT("MARKS LOGGED"));
  else if(L.What==TEXT("body"))Add(ERow::Trace,TEXT("SOMETHING LEFT LYING THERE"));
  else if(L.What==TEXT("observation"))Add(ERow::Seen,TEXT("LOGGED AS AN OBSERVATION"));
  else if(L.What==TEXT("witness"))
  {
   FString Who=TEXT("ON RECORD");
   if(Tips){if(const FS47Witness::FRec* R=Tips->Witness().Records().FindByPredicate([&L](const FS47Witness::FRec& One){return One.Id==L.Ref;}))Who=R->Who.ToUpper();}
   Add(ERow::Statement,Who);
  }
  else if(L.What==TEXT("photo"))
  {
   const FS47FreeformDirector::FPhotoClaim* C=Director?Director->PhotoClaims().FindByPredicate([&L](const FS47FreeformDirector::FPhotoClaim& One){return One.Id==L.Ref;}):nullptr;
   if(!C||C->PhotoId.IsEmpty())Add(ERow::Photo,TEXT("THE FRAME IS NOT IN THE ALBUM"));
   else Add(ERow::Photo,FString::Printf(TEXT("ORIGINAL %s / %s"),*C->PhotoId,FoggedShots.Contains(C->PhotoId)?TEXT("FOGGED IN THE LIGHT, NOT SECURED"):C->bPaid?TEXT("REGISTERED AT OPS"):TEXT("NOT YET REGISTERED AT OPS")));
  }
 }
 for(const FS47FieldSamples::FSample* J:Samples.OfSource(SourceId))
 {
  const FString Stage=J->WardAt>=0?TEXT("DR. WARD'S REPLY IN"):J->ReadAt>=0?TEXT("READ AT SARO, WITH DR. WARD"):J->bIn?TEXT("AT SARO"):TEXT("CARRIED");
  Add(ERow::Sample,FString::Printf(TEXT("JAR %d / %s / %s"),J->Jar,*S47Samples::Label(J->Kind,J->Trace).ToUpper(),*Stage));
 }
 // PLASTER-CAST-20261114: its casts and where each is
 for(const FS47PlasterCasts::FCast* C:Casts.OfSource(SourceId))
 {
  const TCHAR* Stage=C->Stage==S47Cast::EStage::Shelved?TEXT("ON THE SHELF AT SARO"):C->Stage==S47Cast::EStage::AtSaro?TEXT("AT SARO"):C->Stage==S47Cast::EStage::Carried?TEXT("CARRIED"):TEXT("SETTING IN THE GROUND");
  // COW-TRACKS-20261122: a hoof cast is filed as ordinary livestock, the control beside whatever else this place had that night
  if(S47Cast::Controls(C->Shape))Add(ERow::Cast,FString::Printf(TEXT("CAST %d / %s / %s / %s"),C->N,*S47Cast::Label(C->Shape).ToUpper(),*S47Cast::ControlRow(),Stage));
  else Add(ERow::Cast,FString::Printf(TEXT("CAST %d / %s / %s"),C->N,*S47Cast::Label(C->Shape).ToUpper(),Stage));
 }
 if(Rows.IsEmpty())return FString();
 return S47Dossier::EntryHead(S->Night,SourcePlaceTitle(*S))+TEXT("\n")+FString::Join(Rows,TEXT("\n"));
}

// ---------- every frame ----------
void FS47FreeformSession::FieldEvidenceStep()
{
 if(!M||!RulesLive())return;
 // the kit's own key, once (through the session, as the counter's: FS47Happenings)
 if(!bSampleKey)
 {
  bSampleKey=true;
  if(!M->Keys.ContainsByPredicate([](const US47Main::FKeyHandler& K){return K.Action==FName(TEXT("sample"));}))
  {
   US47Main* Owner=M;
   M->OnAction(TEXT("sample"),[Owner]{return IsValid(Owner)&&Owner->IsFreeform()&&Owner->Freeform&&Owner->Freeform->UseSampleKit();});
  }
 }
 // the light on the roll: taken from the field with the camera, every frame not yet in the tank is fogged (once a taking)
 if(Taken&&(Taken->Stage()==FS47Taken::EStage::Lift||Taken->Stage()==FS47Taken::EStage::Away))FogTheRoll();
 else if((!Taken||Taken->Stage()==FS47Taken::EStage::None)&&bFogDone){bFogDone=false;LastFogCount=0;}
 if(FMath::Abs(WorldClock-FieldEvidenceLast)<30.)return;
 FieldEvidenceLast=WorldClock;
 const int32 Week=FS47FieldPay::WeekOf(DayNumber);
 // what the week cost: the frames exposed on the roll, and the fuel the truck burned (refuelling is not counted)
 if(M->Night&&M->Night->Album)
 {
  int32 Frames=0;for(const FS47AlbumShot& Shot:M->Night->Album->Shots())Frames+=Shot.LabStage>=0&&!Shot.bInTrail&&!Shot.Id.StartsWith(TEXT("trail"))?1:0; // (TRAIL-CAM-20261114: the trail camera's roll is its own film, paid at the counter)
  if(FieldFramesSeen>=0&&Frames>FieldFramesSeen)FieldPay.Film(Week,Frames-FieldFramesSeen,(Frames-FieldFramesSeen)*FS47FreeformWorld::ShopPrice(TEXT("film"))/36.);
  FieldFramesSeen=Frames;
 }
 if(Field)
 {
  const double Fuel=Field->VehicleFuel(),PerDollar=Field->FuelPerDollar();
  if(FieldFuelSeen>=0&&Fuel<FieldFuelSeen&&PerDollar>0)FieldPay.Fuel(Week,FieldFuelSeen-Fuel,(FieldFuelSeen-Fuel)/PerDollar);
  FieldFuelSeen=Fuel;
 }
 if(S47SaroSave::InStation(M))Samples.BringIn();
 WardReplies();
 // the week's line in the log once it is over (Tom measures what a field week costs against what it paid)
 if(FieldWeekLogged>0&&Week!=FieldWeekLogged)UE_LOG(LogTemp,Display,TEXT("S47: week over: %s"),*FieldPay.WeekLine(FieldWeekLogged,SideCapNow(),SideWeek==FieldWeekLogged?SidePaid:-1));
 FieldWeekLogged=Week;
}

// ---------- the save ----------
void FS47FreeformSession::SaveFieldEvidence(const S47J::FObj& Record) const
{
 if(const S47J::FObj Pay=FieldPay.Save();Pay.IsValid())S47J::Set(Record,TEXT("fieldPay"),Pay);
 if(const S47J::FObj Jars=Samples.Save();Jars.IsValid())S47J::Set(Record,TEXT("samples"),Jars);
 if(const S47J::FObj Cs=Casts.Save();Cs.IsValid())S47J::Set(Record,TEXT("casts"),Cs); // PLASTER-CAST-20261114
 if(const S47J::FObj Gt=S47GreyErrand::SaveTraces(GreyTraces);Gt.IsValid())S47J::Set(Record,TEXT("greyTraces"),Gt); // GREY-TRACES-20261115
 if(!FoggedShots.IsEmpty()){TArray<FString> Ids=FoggedShots.Array();Ids.Sort();S47J::Set(Record,TEXT("fogged"),Ids);}
 // SAVE-SAFETY-20261116: the night's pay for the morning sheet (optional; absent in an older save: counted from the load on)
 if(NightPay.Night>0){const auto P=S47J::New();S47J::Set(P,TEXT("night"),NightPay.Night);S47J::Set(P,TEXT("desk"),NightPay.Desk);S47J::Set(P,TEXT("field"),NightPay.Field);S47J::Set(P,TEXT("ward"),NightPay.Ward);S47J::Set(P,TEXT("outside"),NightPay.Outside);S47J::Set(P,TEXT("held"),NightPay.Held);S47J::Set(Record,TEXT("nightPay"),P);}
 if(bKitOpenedKnown&&!KitOpened.IsEmpty()){TArray<FString> Ids=KitOpened.Array();Ids.Sort();S47J::Set(Record,TEXT("kitOpen"),Ids);} // LOOP-R2A-20261116 (optional)
}
void FS47FreeformSession::LoadFieldEvidence(const S47J::FObj& Saved)
{
 FieldPay.Reset();Samples.Reset();FoggedShots.Reset();Casts.Reset();GreyTraces.Reset();
 FieldWeekLogged=0;FieldFramesSeen=-1;FieldFuelSeen=-1;FieldEvidenceLast=-1e9;bFogDone=false;
 KitOpened.Reset();bKitOpenedKnown=false;KitOpenLook=0;NightPay=FNightPay();PayAs=EPayAs::Desk; // LOOP-R2A-20261116
 if(!Saved.IsValid())return;
 if(const S47J::FObj P=S47J::Obj(Saved,TEXT("nightPay"));P.IsValid())
 {
  auto Amount=[&P](const TCHAR* K){return FMath::Clamp(S47J::Int(P,K),0,100000);};
  NightPay.Night=FMath::Clamp(S47J::Int(P,TEXT("night")),0,100000);NightPay.Desk=Amount(TEXT("desk"));NightPay.Field=Amount(TEXT("field"));
  NightPay.Ward=Amount(TEXT("ward"));NightPay.Outside=Amount(TEXT("outside"));NightPay.Held=Amount(TEXT("held"));
 }
 if(Saved->HasField(TEXT("kitOpen"))){bKitOpenedKnown=true;for(const FString& Id:S47J::Strs(Saved,TEXT("kitOpen")))if(!Id.IsEmpty()&&KitOpened.Num()<64)KitOpened.Add(Id.Left(32));}
 FieldPay.Load(S47J::Obj(Saved,TEXT("fieldPay")));
 Samples.Load(S47J::Obj(Saved,TEXT("samples")));
 Casts.Load(S47J::Obj(Saved,TEXT("casts"))); // PLASTER-CAST-20261114
 GreyTraces=S47GreyErrand::LoadTraces(S47J::Obj(Saved,TEXT("greyTraces"))); // GREY-TRACES-20261115 (absent in an older save: none)
 for(const FString& Id:S47J::Strs(Saved,TEXT("fogged")))if(!Id.IsEmpty()&&FoggedShots.Num()<512)FoggedShots.Add(Id.Left(64));
}

// ---------- self-tests ----------
bool FS47FreeformSession::FieldEvidenceSelfTest(TArray<FString>& Lines)
{
 using namespace S47Samples;
 bool bOk=FS47FieldPay::SelfTest(Lines)&FS47FieldSamples::SelfTest(Lines)&PlasterCastSelfTest(Lines)&DiscoverSelfTest(Lines)&RewardsSelfTest(Lines)&S47LoopLedger::SelfTest(Lines)&S47Feedback::SelfTest(Lines)&S47FreeformTerminal::RefusalSelfTest(Lines); // FEEL-TIERS-20261117: S47Feedback, the refused key // LOOP-R2A-20261116: RewardsSelfTest // PLASTER-CAST-20261114, DISCOVER-20261114
 const auto Check=[&bOk,&Lines](bool bGood,const TCHAR* Name){bOk&=bGood;Lines.Add(FString(bGood?TEXT("PASS "):TEXT("FAIL "))+TEXT("FIELD-SOURCES trinn 3: ")+Name);};
 const double Night3=2*86400.;
 bOk&=S47FieldQuestions::SelfTest(Lines); // FELT-0212: each tool its question, the moment at a place's 2nd and 3rd
 { // field money once a source and a kind, under the week's cap; outside the rules as before; over a Continue
  const FSwitchScope OldCap(TEXT("s47.econ.EvidenceLeads"),0); // LOOP-SIMPLE-20261124: the $60 cap's own arithmetic
  const FSwitchScope NoQuestions(TEXT("s47.field.Questions"),0); // FELT-0212: this sum is the allowance's own (a photo and a jar at one place)
  FS47FreeformSession S(nullptr);S.Begin(nullptr);S.TestLiveRules();
  const int32 Cash0=S.Budget();
  const int32 A=S.EarnFieldFor(20,TEXT("photo credit"),TEXT("src.n3.1"),TEXT("photo")),B=S.EarnFieldFor(20,TEXT("photo credit"),TEXT("src.n3.1"),TEXT("photo"));
  const int32 C=S.EarnFieldFor(8,TEXT("sample"),TEXT("src.n3.1"),TEXT("sample-ground")),D=S.EarnFieldFor(20,TEXT("photo credit"),TEXT("src.n4.1"),TEXT("photo"));
  const int32 E=S.EarnFieldFor(5,TEXT("plain"),FString(),TEXT("photo"));
  EFieldPay WhyB=EFieldPay::Paid,WhyF=EFieldPay::Paid;
  S.EarnFieldFor(20,TEXT("photo credit"),TEXT("src.n3.1"),TEXT("photo"),&WhyB);S.EarnFieldFor(20,TEXT("photo credit"),TEXT("src.n5.1"),TEXT("photo"),&WhyF);
  Check(WhyB==EFieldPay::Before&&WhyF==EFieldPay::Capped&&S.FieldPay.WeekLine(1,SideCap,S.SidePaid).Contains(TEXT("$60 field money in all")),
   TEXT("review: a refusal says why: paid before for that place and night, or the week's cap; the week's line has all field money"));
  Check(A==20&&B==0&&C==8&&D==20&&E==5&&S.Budget()==Cash0+SideCap+FirstKindPay&&S.FieldPay.HasFirst(TEXT("jar"))&&S.FieldPay.WeekRow(1)->Refused==2&&S.FieldPay.PaidFor(TEXT("src.n3.1"))==28,
   TEXT("a source and a kind of evidence pay once, under the week's $60 cap (ECON-R3); another source pays; money with no source goes through the cap as before; the first jar adds $15 outside it (LOOP-R2A)"));
  FS47FreeformSession Back(nullptr);Back.Begin(S47J::Read(S47J::Write(S.Save())));Back.TestLiveRules();
  Back.TestAdvance(7*86400.);
  Check(Back.FieldPaidFor(TEXT("src.n3.1"),TEXT("photo"))&&Back.EarnFieldFor(20,TEXT("photo credit"),TEXT("src.n3.1"),TEXT("photo"))==0&&Back.EarnFieldFor(20,TEXT("photo credit"),TEXT("src.n9.1"),TEXT("photo"))==20,
   TEXT("what a source has paid survives a Continue and a new week: never twice, while the new week's cap pays a new source"));
  FS47FreeformSession Fixture(nullptr);Fixture.Begin(nullptr);const int32 F0=Fixture.Budget();
  Check(Fixture.EarnFieldFor(20,TEXT("x"),TEXT("src.n3.1"),TEXT("photo"))==20&&Fixture.EarnFieldFor(20,TEXT("x"),TEXT("src.n3.1"),TEXT("photo"))==20&&Fixture.Budget()==F0+40&&!Fixture.Save()->HasField(TEXT("fieldPay")),
   TEXT("outside Freeform's rules (a fixture, a Story night) field money is paid as before and nothing is kept by source"));
  S.Stop();Back.Stop();Fixture.Stop();
 }
 { // LOOP-R1-20261116: a recording pays once a tape; the toast says the sum, or that the week is used up; NOW has Ward's reply
  FS47FreeformSession S(nullptr);S.Begin(nullptr);S.TestLiveRules();
  const int32 Cash0=S.Budget();
  const FString A=S.PayRecording(TEXT("fieldlogger01.tape1"),TEXT("field logger"),LoggerPay),B=S.PayRecording(TEXT("fieldlogger01.tape1"),TEXT("field logger"),LoggerPay);
  const FString C=S.PayRecording(TEXT("tape_2"),TEXT("cassette"),TapePay);
  Check(A==FString::Printf(TEXT("$%d from the field allowance."),LoggerPay)&&B.Contains(TEXT("Paid for before"))&&C.StartsWith(TEXT("$"))&&S.Budget()==Cash0+LoggerPay+TapePay+FirstKindPay&&S.FieldPaidFor(TEXT("tape_2"),TEXT("logger")),
   TEXT("LOOP-R1: a field logger's tape and a cassette pay once each (type logger), under the week's cap; the first recording adds $15 outside it (LOOP-R2A)"));
  S.SidePaid=SideCapNow();S.SideWeek=1;
  Check(S.PayRecording(TEXT("fieldlogger01.tape3"),TEXT("field logger"),LoggerPay)==TEXT("Field allowance used up this week: no payment.")&&FieldPayLine(4,EFieldPay::Capped).Contains(TEXT("$4")),
   TEXT("LOOP-R1: the week's allowance used up is said, never a silent $0"));
  Check(HeldLine(20,12)==TEXT("Pay $20 ($12 went to supply credit).")&&S47Dossier::LintWords({HeldLine(20,12),A,B,FieldPayLine(0,EFieldPay::Paid),FieldPayLine(4,EFieldPay::Capped),FirstShiftRowText(),FString::Printf(TEXT("Ward's reply due 08:00: $%d"),WardPay)}).IsEmpty(),
   TEXT("LOOP-R1: the words for pay held by supply credit, field allowance, Ward's reply and the first shift pass the lint"));
  {FS47FreeformSession P(nullptr);P.Begin(nullptr);P.Loan=15;P.Earn(20);const int32 H1=P.LastHeld;P.Earn(20);
   Check(H1==15&&P.LastHeld==0&&P.Debt()==0,TEXT("LOOP-R1: what of a pay went to supply credit is known (and toasted), and nothing once the credit is cleared"));P.Stop();}
  // Ward's reply: a jar read at 23:00 is answered at 08:00; NOW says so until it is printed
  S.WorldClock=Night3+23*3600.;S.DayNumber=3;
  const bool bNone=S.WardDueRow().IsEmpty();
  FS47FieldSamples::FSample* J=nullptr;
  {const int32 Jar=S.Samples.Take(EKind::Soil,ETrace::Ordinary,TEXT("src.x"),TEXT("src.x"),TEXT("the dry wash"),0,0,S.WorldClock,3);S.Samples.BringIn();J=S.Samples.Find(Jar);}
  FString Words;const bool bRead=J&&S.ReadJar(J->Jar,Words);
  const FString Row=S.WardDueRow();
  if(J)J->WardAt=S.WorldClock+9*3600.;
  Check(bNone&&bRead&&Row==FString::Printf(TEXT("Ward's reply due 08:00: $%d"),WardPay)&&S.WardDueRow().IsEmpty(),TEXT("LOOP-R1: NOW says when Dr. Ward's reply on a jar is due and what it pays, until it comes"));
  S.Stop();
 }
 { // N-73 (s47.body.Nosebleed): the nose bleeding again is a sample for an hour, and the blood is paid once with the taking's
  const FSwitchScope NoQuestions(TEXT("s47.field.Questions"),0);
  const FSwitchScope NoHair(TEXT("s47.body.HairOut"),0); // (N-88 has its own block below: here the taking gives blood only, as before)
  const double Now=Night3+23*3600.;
  FString Words;
  {
   // the taking at Now, its blood taken within 8 h (BloodFor); the bleed a night later, its blood taken within the hour: two jars
   const double Tk=Now,Bl=Now+86400.+1800.;
   const FString TakenKey=FString::Printf(TEXT("taken-3-%d"),int32(Tk)),BleedKey=S47Nosebleed::Key(4,Bl);
   FS47FreeformSession S(nullptr);S.Begin(nullptr);S.TestLiveRules();S.DayNumber=3;
   S.WorldClock=Tk+3600.;
   S.RecordEvidence(TakenKey,TEXT("Out by the wash. There is dried blood under my nose, and it is not sore."));
   const int32 J1=S.TakeSampleAt(0,0,Words);
   S.WorldClock=Bl+600.;S.DayNumber=4;
   S.RecordEvidence(BleedKey,S47Nosebleed::Line());
   const int32 J2=S.TakeSampleAt(0,0,Words);const int32 J3=S.TakeSampleAt(0,0,Words);
   const FS47FieldSamples::FSample* A=S.Samples.Find(J1);const FS47FieldSamples::FSample* B=S.Samples.Find(J2);
   Check(J1>0&&J2>0&&J3==0&&A&&B&&A->Kind==EKind::Blood&&B->Kind==EKind::Blood&&A->Ref==TakenKey&&B->Ref==BleedKey,
    TEXT("N-73: a taking within 8 h gives the first blood jar, a bleed on a later night within the hour the second"));
   Check(S.BloodPayRef(BleedKey)==TakenKey&&S.BloodPayRef(TEXT("sample.jar1"))==TEXT("sample.jar1")&&S.BloodPayRef(TakenKey)==TakenKey,TEXT("N-73: with no source its pay ref is the taking's key; other refs are their own"));
   S.WorldClock=4*86400.+2*3600.;S.JarsForBench();S.ReadJar(J1,Words);S.ReadJar(J2,Words);
   S.WorldClock=4*86400.+8*3600.+60;S.DayNumber=5;
   S.WardReplies();
   const FS47FieldSamples::FSample* PA=S.Samples.Find(J1);const FS47FieldSamples::FSample* PB=S.Samples.Find(J2);
   Check(PA&&PB&&PA->WardAt>=0&&PB->WardAt>=0&&((PA->Paid>0)!=(PB->Paid>0)),TEXT("N-73: Dr. Ward pays the pair of blood jars once, never twice"));
   S.Stop();
  }
  {
   // the leak: the bleed jar has a source of its own, other than the taking jar's: still one piece of evidence
   const double Tk=Now,Bl=Now+86400.+1800.;
   const FString TakenKey=FString::Printf(TEXT("taken-3-%d"),int32(Tk)),BleedKey=S47Nosebleed::Key(4,Bl);
   FS47FreeformSession S(nullptr);S.Begin(nullptr);S.TestLiveRules();S.DayNumber=4;S.WorldClock=Bl+600.;
   S.RecordEvidence(TakenKey,TEXT("Out by the wash. There is dried blood under my nose, and it is not sore."));
   S.RecordEvidence(BleedKey,S47Nosebleed::Line());
   const int32 J1=S.Samples.Take(EKind::Blood,ETrace::Taken,TakenKey,TEXT("src.x"),TEXT("the dry wash"),0,0,Tk+3600.,3);
   const int32 J2=S.Samples.Take(EKind::Blood,ETrace::Taken,BleedKey,TEXT("src.y"),TEXT("the dry wash"),0,0,Bl+600.,4);
   S.WorldClock=4*86400.+2*3600.;S.JarsForBench();S.ReadJar(J1,Words);S.ReadJar(J2,Words);
   Check(S.BloodPayRef(BleedKey)==TEXT("src.x"),TEXT("N-73: a bleed jar is paid under what the taking's jar is paid under (its source), before any source of its own"));
   S.WorldClock=4*86400.+8*3600.+60;S.DayNumber=5;
   S.WardReplies();
   const FS47FieldSamples::FSample* PA=S.Samples.Find(J1);const FS47FieldSamples::FSample* PB=S.Samples.Find(J2);
   Check(J1>0&&J2>0&&PA&&PB&&PA->WardAt>=0&&PB->WardAt>=0&&((PA->Paid>0)!=(PB->Paid>0)),TEXT("N-73: with a source on each jar the pair still pays once"));
   {
    const FSwitchScope Off(TEXT("s47.body.Nosebleed"),0);
    Check(S.BloodPayRef(BleedKey)==BleedKey,TEXT("N-73: with s47.body.Nosebleed 0 no pay ref is changed"));
   }
   S.Stop();
  }
  FS47FreeformSession L(nullptr);L.Begin(nullptr);L.TestLiveRules();L.DayNumber=3;
  L.RecordEvidence(S47Nosebleed::Key(3,Now-600),S47Nosebleed::Line());
  L.WorldClock=Now-600+S47Nosebleed::BleedFor+60;const int32 Late=L.TakeSampleAt(0,0,Words);
  L.WorldClock=Now-600+S47Nosebleed::BleedFor-60;const int32 InTime=L.TakeSampleAt(0,0,Words);
  Check(Late==0&&InTime>0,TEXT("N-73: the bleed's blood can be taken for an hour, not after"));
  L.Stop();
  FS47FreeformSession O(nullptr);O.Begin(nullptr);O.TestLiveRules();O.DayNumber=3;
  O.RecordEvidence(S47Nosebleed::Key(3,Now-600),S47Nosebleed::Line());O.WorldClock=Now;
  {const FSwitchScope Off(TEXT("s47.body.Nosebleed"),0);Check(O.TakeSampleAt(0,0,Words)==0,TEXT("N-73: with s47.body.Nosebleed 0 the bleed is no sample"));}
  O.Stop();
 }
 { // N-88 (s47.body.HairOut): the hair where the head lay, for 60 h; cut or shed at the bench through N-74's one-per-night gate
  const FSwitchScope NoQuestions(TEXT("s47.field.Questions"),0);
  const FSwitchScope On(TEXT("s47.body.HairOut"),1);
  const S47J::FObj KeepBook=S47UfoTropes::SaveRetrace();
  const double Tk=Night3+23*3600.;
  const FString TakenKey=FString::Printf(TEXT("taken-3-%d"),int32(Tk));
  FString Words;
  FS47FreeformSession S(nullptr);S.Begin(nullptr);S.TestLiveRules();S.DayNumber=3;
  S.WorldClock=Tk+3600.;
  S.RecordEvidence(TakenKey,TEXT("Out by the wash. There is dried blood under my nose, and it is not sore."));
  const int32 Blood=S.TakeSampleAt(0,0,Words);
  S.WorldClock=Tk+20*3600.; // the blood is gone from under the nose (8 h), the hair is not (60 h)
  const int32 Hair=S.TakeSampleAt(0,0,Words),Again=S.TakeSampleAt(0,0,Words);
  const FS47FieldSamples::FSample* HS=S.Samples.Find(Hair);
  Check(Blood>0&&Hair>0&&Again==0&&HS&&HS->Kind==EKind::Hair&&HS->Trace==ETrace::Taken&&HS->Ref==TakenKey&&S.Samples.Find(Blood)->Kind==EKind::Blood,TEXT("N-88: after a taking the blood goes first, and after 8 h the hair is still a jar of its own, once"));
  S.WorldClock=Tk+59*3600.;FS47FreeformSession Late(nullptr);Late.Begin(nullptr);Late.TestLiveRules();Late.DayNumber=5;Late.WorldClock=Tk+59*3600.;
  Late.RecordEvidence(TakenKey,TEXT("Out by the wash. There is dried blood under my nose, and it is not sore."));
  const bool bIn59=Late.TakeSampleAt(0,0,Words)>0;
  FS47FreeformSession Gone(nullptr);Gone.Begin(nullptr);Gone.TestLiveRules();Gone.DayNumber=6;Gone.WorldClock=Tk+61*3600.;
  Gone.RecordEvidence(TakenKey,TEXT("Out by the wash. There is dried blood under my nose, and it is not sore."));
  Check(bIn59&&Gone.TakeSampleAt(0,0,Words)==0,TEXT("N-88: hair 59 h after the taking is a sample, 61 h after there is none"));
  S.WorldClock=Tk+21*3600.;S.JarsForBench();
  const int32 ReadNight=NightOf(S.WorldClock);
  const bool bWantCut=HairIsCut(HairOn(),S47UfoTropes::StudyTaken(ReadNight));
  S.ReadJar(Hair,Words);
  HS=S.Samples.Find(Hair);
  Check(HS&&HS->bCut==bWantCut&&(!bWantCut||!S47UfoTropes::OneGateOn()||S47UfoTropes::StudyTaken(ReadNight))&&S.FindingText(FString::Printf(TEXT("sample-read.jar%d"),Hair)).Contains(bWantCut?TEXT("Cut, not fallen out"):TEXT("Shed at the root")),
   TEXT("N-88: the bench reads the hair cut on a night free for a study and takes the night, else shed (the one-per-night gate)"));
  // a night already had gives the usual reading, and the gate's own switch decides it: the bench never reads two cuts on one night
  S47UfoTropes::NoteWatched(ReadNight,TEXT("self-test"));
  FS47FieldSamples Two;const int32 T1=Two.Take(EKind::Hair,ETrace::Taken,TEXT("taken-3-9"),FString(),TEXT("x"),0,0,Tk,3);
  FS47FreeformSession G(nullptr);G.Begin(nullptr);G.TestLiveRules();G.DayNumber=3;G.WorldClock=Tk+22*3600.;G.Samples=Two;G.JarsForBench();
  G.ReadJar(T1,Words);
  const FS47FieldSamples::FSample* GS=G.Samples.Find(T1);
  Check(GS&&GS->bCut==HairIsCut(HairOn(),S47UfoTropes::StudyTaken(ReadNight))&&(S47UfoTropes::OneGateOn()?!GS->bCut:true),TEXT("N-88: on a night already had (N-74) the hair reads shed"));
  const int32 HairWakeNight=3;
  Check(HairWakeDue(true,HairWakeNight,HairWakeNight+1,0,6*3600.)&&HairWakeDue(true,HairWakeNight,HairWakeNight+2,0,6*3600.)&&!HairWakeDue(true,HairWakeNight,HairWakeNight+3,0,6*3600.)&&!HairWakeDue(true,HairWakeNight,HairWakeNight,0,6*3600.)
   &&!HairWakeDue(true,HairWakeNight,HairWakeNight+1,HairWakeNight,6*3600.)&&!HairWakeDue(true,HairWakeNight,HairWakeNight+1,0,600.)&&!HairWakeDue(false,HairWakeNight,HairWakeNight+1,0,6*3600.)&&!HairWakeDue(true,0,2,0,6*3600.),
   TEXT("N-88: the wake line comes once per taking, after a real sleep, night +1 or +2, and not with the switch at 0"));
  S47UfoTropes::LoadRetrace(KeepBook);
  S.Stop();Late.Stop();Gone.Stop();G.Stop();
 }
 { // LOOP-R1-20261116: the first shift holds the night only until 19:00; NOW says so from 16:00 (LOOP-R3A-20261116, was 18:00)
  FS47FreeformSession S(nullptr);S.Begin(nullptr);S.Tutorial=2;S.WorldClock=15*3600.;
  const bool bQuiet=S.FirstShiftRow().IsEmpty()&&!S.StepFirstShiftDeadline();
  S.WorldClock=16*3600.+60;const bool bSaid=S.FirstShiftRow()==FirstShiftRowText()&&FString(FirstShiftRowText()).Contains(TEXT("by 19:00"))&&S.Tasks().ContainsByPredicate([](const FS47Task& T){return T.Text==FirstShiftRowText();});
  const bool bHeld=!S.StepFirstShiftDeadline()&&S.InTutorial();
  S.WorldClock=19*3600.;const bool bClosed=S.StepFirstShiftDeadline()&&!S.InTutorial()&&S.HasFinding(TEXT("first-shift"))&&S.FirstShiftRow().IsEmpty()&&!S.StepFirstShiftDeadline();
  Check(bQuiet&&bSaid&&bHeld&&bClosed,TEXT("LOOP-R1: NOW says the first shift holds tonight's work from 16:00 (by 19:00), and at 19:00 it is closed as it stands"));
  S.Stop();
 }
 { // samples: the ground of a source that happened, once a kind; blood after the taking; the bench, Dr. Ward and her pay
  FS47FreeformSession S(nullptr);S.Begin(nullptr);S.TestLiveRules();
  S.WorldClock=Night3+23*3600.;S.DayNumber=3;
  const double From=Night3+22*3600.;
  const FString Src=S.FieldSources.Ensure(3,TEXT("landing"),TEXT("the dry wash"),812,-1440,From,From+3600);
  FString Words;
  const bool bNotYet=S.TakeSampleAt(820,-1440,Words)==0&&Words==NothingToast(); // planned, nothing of it kept yet
  S.RecordEvidence(TEXT("landing_seen_d3"),TEXT("At 22:10 lights came down out on the land."));
  const bool bFar=S.TakeSampleAt(812+200,-1440,Words)==0&&Words==NothingToast();
  const int32 J1=S.TakeSampleAt(820,-1440,Words),J2=S.TakeSampleAt(820,-1440,Words),J3=S.TakeSampleAt(820,-1440,Words),J4=S.TakeSampleAt(820,-1440,Words);
  const FS47FieldSamples::FSample* First=S.Samples.Find(J1);
  Check(bNotYet&&bFar&&J1==1&&J2==2&&J3==3&&J4==0&&Words==AllTakenToast()&&First&&First->Kind==EKind::Soil&&First->Trace==ETrace::Ring&&First->SourceId==Src&&First->Place==TEXT("the dry wash")
   &&S.HasFinding(TEXT("sample.jar1"))&&S.FindingText(TEXT("sample.jar1")).Contains(TEXT("SOIL FROM INSIDE THE RING / THE DRY WASH / 23:00")),
   TEXT("the sample kit takes from a source's ground only once it happened, near its place: soil, scorched plants, residue, a jar each, with where, when and from what"));
  // the blood under the nose, after being taken from the field (FS47Taken's record), for a few hours
  S.RecordEvidence(FString::Printf(TEXT("taken-3-%d"),int32(Night3+23*3600.-1800)),TEXT("Out by the wash. There is dried blood under my nose, and it is not sore."));
  const int32 Blood=S.TakeSampleAt(820,-1440,Words);
  const FS47FieldSamples::FSample* B=S.Samples.Find(Blood);
  Check(Blood==4&&B&&B->Kind==EKind::Blood&&B->Ref.StartsWith(TEXT("taken-3-"))&&B->SourceId==Src,TEXT("after being taken, the dried blood under the nose is a sample of its own, tied to the source where it happened"));
  // at SARO: the bench reads each, Dr. Ward replies the next morning and pays once a source and a kind of sample
  // at the TEST LAB bench in the east wing (FS47FreeformWorld::AnalyzeJar runs it; here the session's part): the jars in turn, each read once
  const bool bBench=S.JarsForBench()==4&&S.NextJarForBench()==1&&S.ReadJar(2,Words);
  const bool bRead=S.ReadJar(1,Words)&&Words.StartsWith(TEXT("TEST LAB / JAR 1 / SOIL FROM INSIDE THE RING: "))&&Words.EndsWith(BenchToast(1))&&!S.ReadJar(1,Words)&&S.HasFinding(TEXT("sample-read.jar1"))&&S.HasFinding(TEXT("sample-read.jar2"))
   &&S.NextJarForBench()==3&&S.ReadNextSample(Words)&&S.ReadNextSample(Words)&&!S.ReadNextSample(Words)&&Words==NoneToReadToast()&&S.JarsForBench()==0&&S47Dossier::LintWords(TArray<FString>{AtBenchToast()}).IsEmpty();
  const int32 Cash=S.Budget();
  const bool bEarly=S.WardReplies()==0;
  S.WorldClock=3*86400.+8*3600.+60;S.DayNumber=4;
  const int32 Replies=S.WardReplies();
  const FS47FieldSamples::FSample* Soil=S.Samples.Find(1);const FS47FieldSamples::FSample* Plant=S.Samples.Find(2);const FS47FieldSamples::FSample* Res=S.Samples.Find(3);
  Check(bBench&&bRead&&bEarly&&Replies==4&&Soil->Paid==WardPay&&Plant->Paid==0&&Res->Paid==WardPay&&S.Samples.Find(Blood)->Paid==WardPay&&S.Budget()==Cash+3*WardPay+FirstKindPay+3*CloseWorkPay
   &&S.FindingText(TEXT("sample-ward.jar2")).Contains(TEXT("already paid"))&&S.TelexQueue().ContainsByPredicate([](const FTelexSheet& T){return T.DocId==TEXT("telex-sample-1");}),
   TEXT("the TEST LAB reads each jar at SARO; Dr. Ward's reply comes on the telex the next morning and pays once for the place's ground, residue and blood (and $15 once for the first jar, LOOP-R2A; $10 each for close work, taken while the landing was live, ECON-R3)"));
  bool bWords=true;
  for(int32 Jar=1;Jar<=4;++Jar)for(const TCHAR* K:{TEXT("sample.jar"),TEXT("sample-read.jar"),TEXT("sample-ward.jar")})
   {const FString T=S.FindingText(FString(K)+FString::FromInt(Jar)).ToLower();bWords&=!T.IsEmpty()&&!T.Contains(TEXT("alien"))&&!T.Contains(TEXT("ufo"));}
  Check(bWords,TEXT("no jar, reading or reply says alien or UFO"));
  // a Continue keeps the jars as they are; an older save has none
  FS47FreeformSession Back(nullptr);Back.Begin(S47J::Read(S47J::Write(S.Save())));
  FS47FreeformSession Old(nullptr);Old.Begin(nullptr);
  Check(Back.Samples.All().Num()==4&&Back.Samples.Find(1)->WardAt>=0&&Back.FieldPaidFor(Src,TEXT("sample-ground"))&&Old.Samples.IsEmpty()&&!Old.Save()->HasField(TEXT("samples"))&&!Old.Save()->HasField(TEXT("fogged")),
   TEXT("the jars and what they paid survive a Continue; a new game, as an older save, has no jar and writes none"));
  // the phenomenon's entry: what came from that place and night, in the file that holds a find from it
  S.FieldSources.Link(Src,TEXT("signal"),TEXT("FF-D0003-J2"),From-900);S.FieldSources.Link(Src,TEXT("bearing"),TEXT("The dry wash"),From-600);S.FieldSources.Link(Src,TEXT("bearing"),TEXT("The dry wash 2"),From-500);
  const FString Entry=S.SourceEntry(Src);
  const FVector2D Wash(812,-1440);
  S.TagEvidenceAt(TEXT("ts-ground"),S47Dossier::EKind::Low,S47Dossier::EType::Ground,3,23,&Wash);
  TArray<S47Binder::FUnknownIn> Sheets=S.BinderSource().Unknowns;Sheets.RemoveAll([](const S47Binder::FUnknownIn& X){return X.Number<1;}); // (STUDY-20261205: the player's own files only)
  const int32 Bearings=[&Entry]{int32 N=0;FString Rest=Entry;int32 At=0;while((At=Rest.Find(TEXT("THE ARRAY POINTED THERE")))!=INDEX_NONE){++N;Rest=Rest.Mid(At+5);}return N;}();
  Check(Entry.StartsWith(TEXT("NIGHT 03 / THE DRY WASH"))&&Entry.Contains(TEXT("ON THE RECEIVER / JOB FF-D0003-J2"))&&Bearings==1&&Entry.Contains(TEXT("JAR 1 / SOIL FROM INSIDE THE RING / DR. WARD'S REPLY IN"))
   &&Entry.Contains(TEXT("DRIED BLOOD"))&&S.Unknowns.SourceOf(TEXT("ts-ground"))==Src&&Sheets.Num()==1&&Sheets[0].Body.Contains(S47Dossier::EntryHeading())&&Sheets[0].Body.Contains(TEXT("JAR 3"))
   &&S.SourceEntry(TEXT("src.n9.9")).IsEmpty()&&S47Dossier::LintWords(TArray<FString>{Entry}).IsEmpty(),
   TEXT("one entry a source in the file a find of it went into: the signal, the bearing once, the samples and how far each has come; no counter, never what it is"));
  S.Stop();Back.Stop();Old.Stop();
 }
 { // the photograph rule: frames on the roll in the camera when taken from the field are fogged; a secured one counts; over a Continue
  FS47FreeformSession S(nullptr);S.Begin(nullptr);S.TestLiveRules();
  S.Unknowns.Tag(TEXT("strange.pale.n3"),S47Dossier::EKind::Low,S47Dossier::EType::Shape,3);
  const bool bFog=S.FogFrames(TArray<FString>{TEXT("album12"),TEXT("album13")})==2&&S.FogFrames(TArray<FString>{TEXT("album12")})==0&&S.PhotoFogged(TEXT("album12"))&&!S.PhotoFogged(TEXT("album9"));
  S.Unknowns.SetLost(TEXT("strange.pale.n3"),true); // as SyncFog does for a claim on album12 (no Director in a pure session's claims here)
  const S47Dossier::FFile File=S.Unknowns.Files()[0];
  FS47FreeformSession Back(nullptr);Back.Begin(S47J::Read(S47J::Write(S.Save())));
  TArray<S47Binder::FUnknownIn> Sheets=Back.BinderSource().Unknowns;Sheets.RemoveAll([](const S47Binder::FUnknownIn& X){return X.Number<1;}); // (STUDY-20261205)
  Check(bFog&&File.Photos.IsEmpty()&&File.Lost.Num()==1&&File.Boxes[0].How==TEXT("seen")&&Back.PhotoFogged(TEXT("album13"))&&Back.Unknowns.IsLost(TEXT("strange.pale.n3"))&&Sheets.Num()==1&&Sheets[0].Body.Contains(TEXT("SHAPE     SEEN")),
   TEXT("a frame fogged in the light is no original: its claim stays in the file as seen, not on film, also after a Continue"));
  S.Stop();Back.Stop();
 }
 { // review: the claim's print against the light: a secured print (in the tank or further) is never swapped for one on the roll; a
   // fogged print gives way to a secured one of the same claim (SyncFog's SecureClaims); OPS counts a print only developed and not fogged
  FS47AlbumShot Roll,Tank,Old,Fogged;
  Roll.Id=TEXT("album20");Roll.LabStage=0;Roll.Clock=Night3+23*3600.;
  Tank.Id=TEXT("album12");Tank.LabStage=1;Tank.Clock=Night3+22*3600.;
  Old.Id=TEXT("album11");Old.LabStage=3;Old.Clock=Night3+21*3600.;
  Fogged.Id=TEXT("album21");Fogged.LabStage=0;
  for(FS47AlbumShot* Shot:{&Roll,&Tank,&Old,&Fogged})Shot->Targets.Add(TPair<FString,FVector2D>(TEXT("freeform:strange.pale.n3"),FVector2D(.5,.5)));
  const bool bSwap=!FS47FreeformDirector::MaySwap(&Tank,false,.1,.9)&&!FS47FreeformDirector::MaySwap(&Old,false,.1,.9)&&FS47FreeformDirector::MaySwap(&Roll,false,.1,.2)
   &&!FS47FreeformDirector::MaySwap(&Roll,false,.3,.2)&&FS47FreeformDirector::MaySwap(&Tank,true,.9,.1)&&FS47FreeformDirector::MaySwap(nullptr,false,.9,.1);
  const bool bCounts=FS47FreeformDirector::ShotCounts(Old,false)&&!FS47FreeformDirector::ShotCounts(Old,true)&&!FS47FreeformDirector::ShotCounts(Roll,false)
   &&FS47FreeformDirector::Secured(Tank,false)&&!FS47FreeformDirector::Secured(Roll,false)&&!FS47FreeformDirector::Secured(Tank,true);
  // a claim on album21 (on the roll when the light came): fogged, then it falls back to the latest secured print of the same claim
  FS47FreeformSession S(nullptr);S.Begin(nullptr);S.TestLiveRules();
  {
   const S47J::FObj Ds=S47J::Read(S47J::Write(S.Director->Save()));
   TArray<TSharedPtr<FJsonValue>> Cs;auto C=S47J::New();
   S47J::Set(C,TEXT("id"),TEXT("strange.pale.n3"));S47J::Set(C,TEXT("photo"),TEXT("album21"));S47J::Set(C,TEXT("title"),TEXT("low shape"));S47J::Set(C,TEXT("quality"),.3);S47J::Set(C,TEXT("src"),TEXT("src.n3.1"));
   Cs.Add(MakeShared<FJsonValueObject>(C));Ds->SetArrayField(TEXT("photoClaims"),Cs);S.Director->Begin(Ds);
  }
  S.Unknowns.Tag(TEXT("strange.pale.n3"),S47Dossier::EKind::Low,S47Dossier::EType::Shape,3);
  S.FogFrames(TArray<FString>{TEXT("album21"),TEXT("album20")});
  const bool bLostFirst=S.Unknowns.IsLost(TEXT("strange.pale.n3"))&&S.Director->PhotoClaims()[0].PhotoId==TEXT("album21");
  const int32 Fell=S.Director->SecureClaims(TArray<FS47AlbumShot>{Roll,Tank,Old,Fogged},S.FoggedShots);
  S.SyncFog();
  const bool bBack=Fell==1&&S.Director->PhotoClaims()[0].PhotoId==TEXT("album12")&&!S.Unknowns.IsLost(TEXT("strange.pale.n3"))&&S.Director->PhotoClaims()[0].Reward==FS47FreeformDirector::ClaimReward(S.Director->PhotoClaims()[0])
   &&S.Director->SecureClaims(TArray<FS47AlbumShot>{Roll,Tank,Old,Fogged},S.FoggedShots)==0;
  Check(bSwap&&bCounts&&bLostFirst&&bBack,TEXT("review: a secured print is never swapped for one on the roll; a fogged print falls back to the claim's secured print, and the file has it on film again; OPS counts only a developed, unfogged print"));
  S.Stop();
 }
 { // review: every word of trinn 3's own, by Freeform's checks
  const FString Why=S47Dossier::LintWords(FieldEvidenceWords());
  Check(Why.IsEmpty(),TEXT("review: OPS's refusals, the paid-before lines and the fogged roll's record pass Freeform's word checks"));
  if(!Why.IsEmpty())Lines.Add(TEXT("     ")+Why);
 }
 return bOk;
}
