#include "S47Attention.h"
#include "S47AlienAgenda.h"
#include "S47Audio.h"
#include "S47AlienKinds.h"
#include "S47DevEvents.h"
#include "S47DoorLoop.h"
#include "S47Dossier.h"
#include "S47EventPlaces.h"
#include "S47EventScript.h"
#include "S47FarmSite.h"
#include "S47FieldCamera.h"
#include "S47FieldRadio.h"
#include "S47Flashlight.h"
#include "S47Freeform.h"
#include "S47LoopLedger.h"
#include "S47FreeformDirector.h"
#include "S47FreeformWorld.h"
#include "S47Main.h"
#include "S47Flow.h"
#include "S47TextFix.h"
#include "S47Night.h"
#include "S47NightRhythm.h"
#include "S47NightTiers.h"
#include "S47Omen.h"
#include "S47OpenLand.h"
#include "S47OutsideLight.h"
#include "S47Rhythm.h"
#include "S47SaroSave.h"
#include "S47ScriptPlayer.h"
#include "S47Seen.h"
#include "S47SkyVisitors.h"
#include "S47Taken.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "S47WeekCurve.h"
#include "S47Hive.h"
#include "S47SpineWeek1.h"
#include "S47Happenings.h"
#include "S47Rumble.h"
#include "S47Script.h"
#include "S47Stress.h"
#include "S47DreadBlink.h"
#include "HAL/IConsoleManager.h"
#include "Misc/ScopeExit.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47Attention,Log,All);

// N1110 (N1110-1, N1110-2): see S47Attention.h. The scripts it plays are Content/Director/Events/attention_*.json.

namespace S47AttentionLocal
{
 TAutoConsoleVariable<int32> CvFelt(TEXT("s47.attention.Felt"),1,TEXT("FELT-0212 (Tom 2 Dec; audit 2): 1 attention earned out there by the player's own deeds (a long look, the lamp on one, closing in, going back, a photograph) is felt at that place in three steps before any warning: a hiss on the set and the night dipping; the lamp browning out, the wind and crickets dropping, the breath and a rumble; a far sound, the view starting. When the warning, sabotage or visit comes, it names the place it was earned: a thought and a field record, \"It followed me back from <place>.\" 0: as before (only the one-second ambience dip)."));
 const TCHAR* const OutThere=TEXT("out there"); // FELT-0212: a deed far from any place on the list
 // FELT-0212 (s47.hive.PlaceMemory; six-map F): going back into fresh marks counts across nights at a place of the land the player has
 // been at on earlier nights: Times (tonight's) and one more for each earlier night past the first, at most two more. 0: tonight's alone.
 int32 ReturnTimes(int32 Times,int32 PriorNights,bool bOn){return Times+(bOn?FMath::Clamp(PriorNights-1,0,2):0);}
 int32 PriorNightsAt(const FS47FreeformSession* F,const FString& Area,const FVector& At,int32 Night)
 {
  if(!F||!F->EventPlaces||!S47Hive::PlaceMemoryOn())return 0;
  double Rx=0,Rz=0;
  if(!S47OpenLand::RoadOf(Area,At.X,At.Z,Rx,Rz))return 0;
  const FS47EventPlace* P=F->EventPlaces->NearestTo(FVector2D(Rx,Rz),80.);
  return P&&P->Region==TEXT("land")?S47Hive::PlaceNightsBefore(P->Id,Night):0;
 }
 int32 LiveNight=0; // HORROR-MORE-20261130: the night FS47Attention::Step last ran on (LiveLift)
 const TCHAR* const SabNames[]={TEXT("none"),TEXT("relay"),TEXT("mains"),TEXT("lamp"),TEXT("truck")};
 const TCHAR* const HintRule=TEXT("attention_hint_dale");
 const TCHAR* const HintNeutral=TEXT("attention_hint_dale_neutral"); // N1110 (pace, critic 2): the day-3 hint, with no lights named
 const TCHAR* const HintVisit=TEXT("attention_hint_visit");
 const TCHAR* const TellId=TEXT("attention_tell"); // N1110 (pace): a one-second dip of the ambience
 const TCHAR* const HintKey=TEXT("attention_rule"); // the field record Dale's word keeps (attention_hint_dale.json)
 const TCHAR* const VisitId=TEXT("attention_visit");
 const TCHAR* const VisitHeld=TEXT("attention_visit_held");
 const TCHAR* const VisitEscaped=TEXT("attention_visit_escaped");
 const TCHAR* const FeederTrace=TEXT("attention_sab_feeder"); // POWER-CHOICE-20261112: at the panel, with the lockout the sabotage left
 const TCHAR* const FeederPlace=TEXT("feeder"); // its place on the list (FS47EventPlaces, PT-FEEDER-20261109)
 // A sabotage on the mains: a short sag, then out long enough that the standby generator matters.
 constexpr double SabSag=20,SabOut=150;
 // Marks are walked into within this, and left beyond the second (so a step out and back is not a return).
 constexpr double MarksIn=15,MarksOut=40;
 FS47FreeformSession* Session(US47Main* M){return M?M->Freeform.Get():nullptr;}
 FS47Flashlight* Lamp(US47Main* M){return M&&M->Night?M->Night->Flashlight.Get():nullptr;}
 // ATTENTION-KINDS-20261114: the kinds' names in the save, and a visit meaning harm: its scripts, and when its signs come (seconds in;
 // the steps on the roof, something at the window, then ScaryCutAt the mains). The script's beats are timed to the same seconds.
 const TCHAR* const KindNames[]={TEXT("small"),TEXT("low"),TEXT("tall"),TEXT("lights")};
 const TCHAR* const VisitLow=TEXT("attention_visit_low");
 const TCHAR* const VisitTall=TEXT("attention_visit_tall");
 constexpr double RoofAt=4,WindowAt=14;
}

// ---------- the rule ----------

int32 FS47Attention::TierOf(double Score){return Score>=VisitAt?3:Score>=SabotageAt?2:Score>=WarnAt?1:0;}
int32 FS47Attention::TierAt(double Score,int32 Night){return TierOf(Score-S47WeekCurve::HorrorLift(Night));}
double FS47Attention::LiveLift(){return S47WeekCurve::HorrorLift(S47AttentionLocal::LiveNight);}
int32 FS47Attention::Tier() const{return TierAt(Value,FallNight);}
double FS47Attention::Fall(double Score,double GameSeconds){return Fall(Score,GameSeconds,FallPerDay);}
double FS47Attention::Fall(double Score,double GameSeconds,double PerDay){return FMath::Clamp(Score-FMath::Max(0.,PerDay)*FMath::Max(0.,GameSeconds)/86400.,0.,Top);}
double FS47Attention::FallPerDayOn(int32 Night){return S47WeekCurve::AttentionFallPerDay(Night,FallPerDay);}
double FS47Attention::FloorOn(int32 Night){return S47WeekCurve::AttentionFloor(Night);}
void FS47Attention::FallBy(double GameSeconds)
{
 const double PerDay=FallPerDayOn(FallNight);
 Value=Fall(Value,GameSeconds,PerDay);for(double& K:Kinds)K=Fall(K,GameSeconds,PerDay);CapKinds();
 for(auto It=EarnedBy.CreateIterator();It;++It){It.Value()=FMath::Min(Fall(It.Value(),GameSeconds,PerDay),Value);if(It.Value()<=0)It.RemoveCurrent();} // FELT-0212
}
// LOOP-ATTN-20261124: the night starts from the week's floor, and the number does not fall under it while the rules run (the one
// number: the kinds keep their own, so who comes and whether meaning harm is still the player's doing). Nothing in week 1.
void FS47Attention::StepFloor(int32 Night)
{
 const double Floor=FloorOn(Night);
 if(!(Floor>Value))return;
 const double Was=Value;
 Value=FMath::Min(Floor,Top);
 if(FloorNight!=Night)
 {
  FloorNight=Night;
  UE_LOG(LogS47Attention,Display,TEXT("S47: attention: the week's floor %.0f (night %d, week %d, s47.loop.WeekAttention), was %.1f"),Value,Night,S47NightTiers::WeekOf(Night),Was);
 }
}
double FS47Attention::StareGain(double HeldFor,double Dt,bool bCamera)
{
 const double Grace=bCamera?CameraGrace:StareGrace;
 return HeldFor<=Grace||Dt<=0?0.:(bCamera?CameraPerSec:StarePerSec)*FMath::Min(Dt,HeldFor-Grace);
}
double FS47Attention::ReturnGain(int32 Times){return Times<=1?0.:ReturnAgain*FMath::Min(Times-1,2);}
double FS47Attention::PhotoGain(double Quality){return PhotoBase+PhotoClose*FMath::Clamp(Quality,0.,1.);}
bool FS47Attention::WarnHours(double Hour){return Hour>=18||Hour<5.5;}
bool FS47Attention::SabotageHours(double Hour){return Hour>=23.5||Hour<5;}
bool FS47Attention::VisitHours(double Hour,int32 Night,bool bEarly)
{
 const double H=S47NightTiers::NightHour(Hour);
 return H>=(bEarly?24.:S47NightTiers::FullHour(Night))&&H<29.5;
}
bool FS47Attention::VisitMay(int32 Day,int32 Night,int32 LastVisitNight){return Day>=FirstDay&&(LastVisitNight<=0||Night>=LastVisitNight+2);}
FS47Attention::EOutcome FS47Attention::OutcomeFor(bool bAtSaro,bool bInside,bool bPower)
{
 return !bAtSaro?EOutcome::Gone:bInside&&bPower?EOutcome::Held:bInside?EOutcome::Flood:EOutcome::Over;
}
double FS47Attention::AfterVisit(EOutcome O,bool bTaken,double Score)
{
 // Nobody home: it is still about. Held off with the lights: it leaves them be a while. Got away from the light, less so.
 if(O==EOutcome::Gone)return FMath::Clamp(Score-15,0.,Top);
 if(O==EOutcome::Held)return FMath::Min(Score,40.);
 return FMath::Min(Score,bTaken?15.:45.);
}
// FELT-0212 (s47.attention.Felt): see S47Attention.h.
bool FS47Attention::FeltOn(){return S47AttentionLocal::CvFelt.GetValueOnGameThread()!=0;}
int32 FS47Attention::FeltStep(double SiteGain){return !FMath::IsFinite(SiteGain)?0:SiteGain>=FeltAt3?3:SiteGain>=FeltAt2?2:SiteGain>=FeltAt1?1:0;}
int32 FS47Attention::FeltStepScaled(double SiteGain,double AtScale){return FMath::IsFinite(AtScale)&&AtScale>0?FeltStep(SiteGain/AtScale):FeltStep(SiteGain);}
FString FS47Attention::FollowedLine(const FString& Place){return FString::Printf(TEXT("It followed me back from %s."),Place.IsEmpty()?S47AttentionLocal::OutThere:*Place);}
FString FS47Attention::TieBackPlace(const TMap<FString,double>& By)
{
 FString Best;double Most=TieBackMin-1e-9;
 for(const auto& Kv:By)if(Kv.Value>Most||(Kv.Value==Most&&!Best.IsEmpty()&&Kv.Key<Best)){Most=Kv.Value;Best=Kv.Key;}
 return Best;
}
const TCHAR* FS47Attention::SabName(ESab K){return S47AttentionLocal::SabNames[FMath::Clamp(int32(K),0,4)];}
FS47Attention::ESab FS47Attention::SabFrom(const FString& Name)
{
 for(int32 I=1;I<5;++I)if(Name==S47AttentionLocal::SabNames[I])return ESab(I);
 return ESab::None;
}
FS47Attention::ESab FS47Attention::PickSab(bool bAtSaro,int32 Seed,int32 Turn,ESab Last,TFunctionRef<bool(ESab)> Can)
{
 static const ESab Here[]={ESab::Relay,ESab::Mains,ESab::Lamp},Away[]={ESab::Truck,ESab::Lamp};
 const ESab* L=bAtSaro?Here:Away;const int32 N=bAtSaro?3:2;
 ESab Ok[3];int32 Count=0;
 for(int32 I=0;I<N;++I)if(L[I]!=Last&&Can(L[I]))Ok[Count++]=L[I];
 if(Count==0)return ESab::None;
 return Ok[FMath::Min(Count-1,int32(FS47NightRhythm::Roll(Seed,FMath::Max(0,Turn),0x53414254u)*Count))];
}
bool FS47Attention::SabVariantB(int32 Seed,int32 Night){return FS47NightRhythm::Roll(Seed,Night,0x53414256u)<.5f;}
FString FS47Attention::SabScript(ESab K,bool bB){return FString(TEXT("attention_sab_"))+SabName(K)+(bB?TEXT("_b"):TEXT(""));}
const TArray<FString>& FS47Attention::WarnScripts()
{
 static const TArray<FString> L={TEXT("attention_warn_tv"),TEXT("attention_warn_call"),TEXT("attention_warn_dog"),TEXT("attention_warn_lights"),TEXT("attention_warn_thought")};
 return L;
}

// ---------- ATTENTION-KINDS-20261114: the number per kind ----------

const TCHAR* FS47Attention::KindName(EKind K){return K<EKind::Num?S47AttentionLocal::KindNames[int32(K)]:TEXT("");}
FS47Attention::EKind FS47Attention::KindFrom(const FString& Name)
{
 for(int32 I=0;I<KindN;++I)if(Name==S47AttentionLocal::KindNames[I])return EKind(I);
 return EKind::Num;
}
FS47Attention::EKind FS47Attention::KindOfDossier(int32 DossierKind)
{
 switch(S47Dossier::EKind(DossierKind))
 {
 case S47Dossier::EKind::Small:return EKind::Small;
 case S47Dossier::EKind::Low:return EKind::Low;
 case S47Dossier::EKind::Tall:return EKind::Tall;
 case S47Dossier::EKind::Silver:case S47Dossier::EKind::Shining:return EKind::Lights;
 // SCEN-DOSSIER-JN-20261122: the five after the month count where their photographs counted before they had kinds of their own (the
 // small ones' group, the tall figure's), and where their scenarios put their own deeds (FS47Haulroad's Mind: the small ones)
 case S47Dossier::EKind::Visor:case S47Dossier::EKind::Claws:case S47Dossier::EKind::Siege:case S47Dossier::EKind::Haul:return EKind::Small;
 case S47Dossier::EKind::RedMist:return EKind::Tall;
 default:return EKind::Num;
 }
}
FS47Attention::EKind FS47Attention::KindOfAlien(int32 AlienKind)
{
 switch(ES47AlienKind(AlienKind))
 {
 case ES47AlienKind::Roswell:return EKind::Small;
 case ES47AlienKind::Pale:return EKind::Low;
 case ES47AlienKind::Tall:return EKind::Tall;
 case ES47AlienKind::Nordic:case ES47AlienKind::Cosmic:return EKind::Lights;
 default:return EKind::Num;
 }
}
FS47Attention::EKind FS47Attention::KindOfSource(const FString& SourceId,int32 VisitWho)
{
 // The site's marks are its visitor's; a body is what the dossier knows it for; a light out there is the lights'.
 if(SourceId==TEXT("marks"))return KindOfDossier(int32(S47Dossier::KindOfVisit(VisitWho)));
 const S47Dossier::EKind D=S47Dossier::KindOfOmen(SourceId,VisitWho);
 if(D!=S47Dossier::EKind::None)return KindOfDossier(int32(D));
 static const TCHAR* const Lit[]={TEXT("ring"),TEXT("highway"),TEXT("night:landing"),TEXT("night:car_light"),TEXT("night:car_dies"),TEXT("night:horizon_figure"),
  TEXT("director:close_pass"),TEXT("director:farm_lights"),TEXT("director:town_lights"),TEXT("director:response_lights"),TEXT("director:flyover")};
 for(const TCHAR* L:Lit)if(SourceId==L)return EKind::Lights;
 return SourceId.StartsWith(TEXT("orb:"))?EKind::Lights:EKind::Num;
}
FS47Attention::EKind FS47Attention::LeadOf(const double* Of)
{
 // In the order a tie goes: the milder first.
 static const EKind Order[]={EKind::Small,EKind::Lights,EKind::Low,EKind::Tall};
 EKind Best=EKind::Num;double Most=LeadMin-1e-9;
 if(!Of)return Best;
 for(EKind K:Order)if(Of[int32(K)]>Most){Most=Of[int32(K)];Best=K;}
 return Best;
}
FS47Attention::FVisitor FS47Attention::VisitorFor(const double* Of,double Total,bool bMay,double NightHour)
{
 FVisitor V;V.Lead=LeadOf(Of);
 // The low one or the tall one, provoked over and over: it comes meaning harm, if the night's one danger is still to be had.
 if((V.Lead==EKind::Low||V.Lead==EKind::Tall)&&bMay&&Of[int32(V.Lead)]>=ProvokedAt)
 {
  if(V.Lead==EKind::Tall&&NightHour<27){V.Who=-1;return V;} // its hour is three in the morning
  V.Who=V.Lead==EKind::Low?1:2;V.bScary=true;return V;
 }
 // Nobody in particular: as before, whatever the night has had (FS47Taken's own gate holds the light). The small ones come
 // curious; they come besides the night's danger, and so do the others when it is spent.
 V.Who=V.Lead==EKind::Num?(Total>=95?2:0):!bMay||V.Lead==EKind::Small?0:Total>=95?2:0;
 return V;
}
FString FS47Attention::VisitScript(const FVisitor& V)
{
 using namespace S47AttentionLocal;
 return !V.bScary?FString(VisitId):V.Who==1?FString(VisitLow):FString(VisitTall);
}
FS47Attention::ESab FS47Attention::PickSabFor(EKind Lead,bool bAtSaro,int32 Seed,int32 Turn,ESab Last,TFunctionRef<bool(ESab)> Can)
{
 // The small ones tamper with what can be carried or opened (the lamp, the truck), which first by the seed; the tall one the mains.
 ESab Pref[2]={ESab::None,ESab::None};
 if(Lead==EKind::Small)
 {
  const bool bLampFirst=FS47NightRhythm::Roll(Seed,FMath::Max(0,Turn),0x5341424bu)<.5f;
  Pref[0]=bLampFirst?ESab::Lamp:ESab::Truck;Pref[1]=bLampFirst?ESab::Truck:ESab::Lamp;
 }
 else if(Lead==EKind::Tall&&bAtSaro)Pref[0]=ESab::Mains;
 for(ESab P:Pref)if(P!=ESab::None&&P!=Last&&Can(P))return P;
 return PickSab(bAtSaro,Seed,Turn,Last,Can);
}

// ---------- the session's ----------

void FS47Attention::Begin(const S47J::FObj& Saved)
{
 Value=FMath::Clamp(S47J::Num(Saved,TEXT("score")),0.,Top);LastClock=-1;HoldUntil=-1;HoldFloor=0;HoldKind=EKind::Num; // (SCEN-CE5-20261121)
 WarnNight=S47J::Int(Saved,TEXT("warnNight"));WarnCount=S47J::Int(Saved,TEXT("warns"));
 SabNight=S47J::Int(Saved,TEXT("sabNight"));SabCount=S47J::Int(Saved,TEXT("sabs"));Sab=SabFrom(S47J::Str(Saved,TEXT("sab")));LastSab=SabFrom(S47J::Str(Saved,TEXT("lastSab")));
 Spine16=FMath::Clamp(S47J::Int(Saved,TEXT("spine16")),0,2); // TOM-1127-22 (optional)
 VisitNight=S47J::Int(Saved,TEXT("visitNight"));VisitCount=S47J::Int(Saved,TEXT("visits"));
 bLookedFull=S47J::Bool(Saved,TEXT("lookedBack"));LookedWeek=S47J::Int(Saved,TEXT("lookedBackWeek"));FallNight=FloorNight=0; // LOOP-ATTN-20261124 (optional)
 // ATTENTION-KINDS-20261114: optional; an older save's are nothing.
 {const S47J::FObj Kn=S47J::Obj(Saved,TEXT("kinds"));for(int32 I=0;I<KindN;++I)Kinds[I]=FMath::Clamp(S47J::Num(Kn,S47AttentionLocal::KindNames[I]),0.,Top);CapKinds();}
 bScary=false;VisitLead=EKind::Num;SignsDone=0;
 if(Shafts)Shafts->Hide();
 ShaftT=-1;ShaftLiftT=-1;ShaftAir=0;bShaftTried=false; // T16-14
 Tracked.Reset();Claims.Reset();
 for(const FString& Id:S47J::Strs(Saved,TEXT("tracked")))Tracked.Add(Id);
 for(const FString& Id:S47J::Strs(Saved,TEXT("claims")))Claims.Add(Id);
 // An older save, or one from before anything counted: what is already recorded is not counted again on the first step.
 bBaseline=S47J::Has(Saved,TEXT("score"));
 MarkNight=FeederNight=GenNight=0;GenFor=0;
 bDev=bTruckArmed=false;WarnWait=SabWait=VisitWait=StareFor=VisitT=0;ChaseDist=-1;SpareIn=-1;LearnNight=0;TellNight=0;bHintSaid=false;Visit=EVisit::None;Who=0;TakenBefore=0;
 Returns.Reset();NearMarks.Reset();ReturnNight=0;
 // FELT-0212 (optional; an older save has none)
 EarnedBy.Reset();SitePlace.Reset();SiteGain=SiteTellWait=SiteAsk=0;SiteStep=SiteNight=TiedNight=0;bOnSiteDeed=false;TieLine.Reset();TieIn=-1;
 SitePlan=S47Felt::FPlan();HushStepIn=-1;FeltSaid.Reset(); // HORROR-LADDER-20261202 (optional "feltSaid")
 for(const FString& Said:S47J::Strs(Saved,TEXT("feltSaid")))if(!Said.IsEmpty())FeltSaid.Add(Said);
 {const S47J::FObj Er=S47J::Obj(Saved,TEXT("earned"));if(Er.IsValid())for(const auto& Kv:Er->Values){const FString Name(Kv.Key);const double P=FMath::Clamp(S47J::Num(Er,*Name),0.,Top);if(P>0)EarnedBy.Add(Name,P);}}
}

void FS47Attention::Stop()
{
 // A visit under way is not kept: its sky cut and its light are the session's and FS47Taken's, which stop with it.
 Visit=EVisit::None;VisitT=0;bTruckArmed=false;SpareIn=-1;bScary=false;SignsDone=0;
 // (T16-14: the held visit's look in at the windows, and what it holds of the renderer, given back)
 if(Shafts){Shafts->Stop();Shafts.Reset();}
 ShaftT=-1;ShaftLiftT=-1;ShaftAir=0;bShaftTried=false;
}

S47J::FObj FS47Attention::Save() const
{
 const S47J::FObj O=S47J::New();
 if(Value<=0&&WarnCount==0&&SabCount==0&&VisitCount==0&&Sab==ESab::None&&!bLookedFull&&LookedWeek==0)
 {
  // HORROR-LADDER-20261202: the teaching lines said are kept even with nothing else to keep
  if(FeltSaid.Num()){TArray<FString> Fs=FeltSaid.Array();Fs.Sort();S47J::Set(O,TEXT("feltSaid"),Fs);}
  return O;
 }
 S47J::Set(O,TEXT("score"),FMath::RoundToDouble(Value*100.)/100.);
 if(WarnCount){S47J::Set(O,TEXT("warnNight"),WarnNight);S47J::Set(O,TEXT("warns"),WarnCount);}
 if(SabCount){S47J::Set(O,TEXT("sabNight"),SabNight);S47J::Set(O,TEXT("sabs"),SabCount);}
 if(Spine16>0)S47J::Set(O,TEXT("spine16"),Spine16); // TOM-1127-22
 if(LastSab!=ESab::None)S47J::Set(O,TEXT("lastSab"),SabName(LastSab));
 if(Sab!=ESab::None&&Sab!=ESab::Truck)S47J::Set(O,TEXT("sab"),SabName(Sab)); // the truck's is not saved (S47World's bKeyStall is not)
 if(VisitCount){S47J::Set(O,TEXT("visitNight"),VisitNight);S47J::Set(O,TEXT("visits"),VisitCount);}
 if(bLookedFull)S47J::Set(O,TEXT("lookedBack"),true); // LOOP-ATTN-20261124
 if(LookedWeek>0)S47J::Set(O,TEXT("lookedBackWeek"),LookedWeek);
 {
  // ATTENTION-KINDS-20261114: only the kinds that have any.
  const S47J::FObj Kn=S47J::New();
  for(int32 I=0;I<KindN;++I)if(Kinds[I]>0)S47J::Set(Kn,S47AttentionLocal::KindNames[I],FMath::RoundToDouble(Kinds[I]*100.)/100.);
  if(Kn->Values.Num())S47J::Set(O,TEXT("kinds"),Kn);
 }
 if(EarnedBy.Num()) // FELT-0212
 {
  const S47J::FObj Er=S47J::New();
  for(const auto& Kv:EarnedBy)if(Kv.Value>0)S47J::Set(Er,*Kv.Key,FMath::RoundToDouble(Kv.Value*100.)/100.);
  if(Er->Values.Num())S47J::Set(O,TEXT("earned"),Er);
 }
 if(FeltSaid.Num()){TArray<FString> Fs=FeltSaid.Array();Fs.Sort();S47J::Set(O,TEXT("feltSaid"),Fs);} // HORROR-LADDER-20261202
 TArray<FString> T=Tracked.Array();T.Sort();if(T.Num())S47J::Set(O,TEXT("tracked"),T);
 TArray<FString> C=Claims.Array();C.Sort();if(C.Num())S47J::Set(O,TEXT("claims"),C);
 return O;
}

bool FS47Attention::Live() const
{
 const FS47FreeformSession* F=S47AttentionLocal::Session(M);
 return F&&F->Active()&&(F->RulesLive()||bDev);
}

bool FS47Attention::AtSaro() const
{
 return M&&M->Web&&M->Web->Area()==TEXT("saro")&&M->World&&M->World->Area==TEXT("saro")&&!M->World->bDriving;
}

void FS47Attention::Add(double Points,const TCHAR* Why,EKind Kind)
{
 if(!(Points>0))return;
 S47Hive::NoteDeed(Why,Points); // HIVE-20261125: what the player does, for the hive's memory (nothing with s47.alien.Hive 0)
 const int32 Was=TierAt(Value,FallNight);
 Value=FMath::Clamp(Value+Points,0.,Top);
 if(Kind<EKind::Num)Kinds[int32(Kind)]=FMath::Clamp(Kinds[int32(Kind)]+Points,0.,Value); // ATTENTION-KINDS-20261114
 // FELT-0212: the player's own deed out there counts for where they are, to be felt there and named later
 if(bOnSiteDeed&&FeltOn()){SiteGain+=Points;double& E=EarnedBy.FindOrAdd(SitePlace.IsEmpty()?FString(S47AttentionLocal::OutThere):SitePlace);E=FMath::Min(E+Points,Value);}
 if(Points>=1||TierAt(Value,FallNight)!=Was)UE_LOG(LogS47Attention,Display,TEXT("S47: attention +%.1f (%s%s%s), now %.1f"),Points,Why,Kind<EKind::Num?TEXT("; "):TEXT(""),KindName(Kind),Value);
}

FString FS47Attention::Status() const
{
 static const TCHAR* const Tiers[]={TEXT("calm"),TEXT("warnings"),TEXT("sabotage"),TEXT("a visit")};
 const EKind L=Lead();
 return FString::Printf(TEXT("attention %.0f (%s); small %.0f, low %.0f, tall %.0f, lights %.0f (%s leads); sabotage now: %s; %s%s; warned %d, sabotaged %d, visits %d"),Value,Tiers[TierAt(Value,FallNight)],
  Kinds[0],Kinds[1],Kinds[2],Kinds[3],L<EKind::Num?KindName(L):TEXT("nobody"),SabName(Sab),
  Visit==EVisit::None?TEXT("no visit under way"):Visit==EVisit::Coming?TEXT("a visit coming"):TEXT("the light is looking"),Visit!=EVisit::None&&bScary?TEXT(" (meaning harm)"):TEXT(""),WarnCount,SabCount,VisitCount);
}

void FS47Attention::TakeBaseline()
{
 const FS47FreeformSession* F=S47AttentionLocal::Session(M);
 if(!F)return;
 for(const auto& J:F->Jobs())if(J.bAnomaly&&uint8(J.Stage)>=uint8(FS47FreeformSession::EJobStage::Recorded))Tracked.Add(J.Id);
 if(F->Director)for(const auto& C:F->Director->PhotoClaims())Claims.Add(C.Id);
}

void FS47Attention::Hold(double Floor,EKind Kind,double UntilClock)
{
 HoldUntil=FMath::Max(HoldUntil,UntilClock);HoldFloor=FMath::Clamp(Floor,0.,Top);HoldKind=Kind;
 ApplyHold();
}
void FS47Attention::ApplyHold()
{
 Value=FMath::Max(Value,HoldFloor);
 if(HoldKind<EKind::Num)Kinds[int32(HoldKind)]=FMath::Max(Kinds[int32(HoldKind)],HoldFloor);
 CapKinds();
}
void FS47Attention::Step(double Dt)
{
 FS47FreeformSession* F=S47AttentionLocal::Session(M);
 if(!F||!F->Active()||!FMath::IsFinite(Dt)||Dt<=0)return;
 if(!bLinesAdded)AddDevLines();
 StepShafts(Dt); // T16-14: the held visit's light, and its lift after the visit is over
 // It falls by the game's clock: a rest or a wait falls it as much as the hours it skips.
 const double Clock=F->Clock();
 FallNight=FS47FreeformSession::NightOf(Clock); // LOOP-ATTN-20261124: the fall at this night's week's rate
 // SCEN-CE5-20261121: an exposed night: nothing falls until its end (a rest across it falls only what is after it).
 if(LastClock>=0&&Clock>LastClock){const double From=FMath::Max(LastClock,HoldUntil);if(Clock>From)FallBy(Clock-From);}
 LastClock=Clock;
 if(Clock<HoldUntil)ApplyHold();
 if(!Live())return;
 if(!bBaseline){bBaseline=true;TakeBaseline();}
 const double Hour=FMath::Fmod(FMath::Max(0.,Clock),86400.)/3600.;
 const int32 Night=FS47FreeformSession::NightOf(Clock),Day=F->Day();
 S47AttentionLocal::LiveNight=Night; // HORROR-MORE-20261130 (LiveLift)
 StepFloor(Night); // LOOP-ATTN-20261124
 // FELT-0212: the place the cost was earned at, named a few seconds after the cost's own first beat
 if(TieIn>=0&&(TieIn-=Dt)<0){TieIn=-1;if(M->UI&&!TieLine.IsEmpty())M->UI->Thought(TieLine,5.f,true);TieLine.Reset();}
 if(Visit!=EVisit::None){HushStepIn=-1;StepVisit(Dt);return;} // HORROR-LADDER-20261202: a hush's pending step is dropped while a visit runs
 Gains(Dt);
 StepFelt(Dt,Night,Hour);
 StepSabotage(Dt,Hour,Night,Day);
 StepWarn(Dt,Hour,Night);
 StepTell(Hour,Night);
 StepHint(Hour,Day);
 StepVisitDraw(Dt,Hour,Night,Day);
}

void FS47Attention::Gains(double Dt)
{
 using namespace S47AttentionLocal;
 FS47FreeformSession* F=Session(M);
 if(!F)return;
 // The card and the photographs, wherever the player is.
 // ATTENTION-KINDS-20261114: an anomalous take carries the night's visitor (S47AlienKinds::NightLean, as the take's sound has it); an
 // instrument's anomaly (a named phenomenon) or a case test is nobody's.
 const auto CardKind=[F](const FS47FreeformSession::FJob& J)
 {
  if(!J.Phenomenon.IsEmpty()||J.CaseTest>=0)return EKind::Num;
  return KindOfAlien(int32(S47AlienKinds::NightLean(F->Seed(),J.ReferenceClock>0?FS47FreeformSession::NightOf(J.ReferenceClock):J.Day)));
 };
 for(const auto& J:F->Jobs())
 {
  if(!J.bAnomaly||uint8(J.Stage)<uint8(FS47FreeformSession::EJobStage::Recorded)||Tracked.Contains(J.Id))continue;
  const bool bAgain=F->Jobs().ContainsByPredicate([&J,this](const FS47FreeformSession::FJob& K){return K.Id!=J.Id&&K.bAnomaly&&K.Source==J.Source&&Tracked.Contains(K.Id)&&FMath::Abs(K.Day-J.Day)<=RepeatDays;});
  Tracked.Add(J.Id);
  Add(TrackRecorded+(bAgain?TrackAgain:0.),bAgain?TEXT("the same strange source recorded again"):TEXT("a strange source recorded"),CardKind(J));
 }
 if(const FS47FreeformSession::FJob* Now=F->CurrentJob())if(Now->bAnomaly&&Now->Stage==FS47FreeformSession::EJobStage::Integrating&&F->HasPowerForReactiveLight())Add(TrackPerSec*Dt,TEXT("the array held on it"),CardKind(*Now));
 ON_SCOPE_EXIT{bOnSiteDeed=false;}; // FELT-0212
 bOnSiteDeed=!AtSaro()&&!(M->World&&M->World->bDriving); // (a photograph taken out there is a deed done there)
 if(F->Director)for(const auto& C:F->Director->PhotoClaims())if(!Claims.Contains(C.Id))
 {
  Claims.Add(C.Id);
  S47Dossier::EKind DK=S47Dossier::EKind::None;int32 DN=0;
  Add(PhotoGain(C.Quality),TEXT("a photograph of it"),S47Dossier::ClaimKind(C.Id,DK,DN)?KindOfDossier(int32(DK)):EKind::Num);
 }
 bOnSiteDeed=false; // (the generator is not a deed done out there)
 // POWER-CHOICE-20261112: the standby generator is loud. Run in the dark hours it is heard out there, wherever the player is; said once a night at SARO.
 if(F->Field&&F->Field->GeneratorRunning()&&WarnHours(FMath::Fmod(FMath::Max(0.,F->Clock()),86400.)/3600.))
 {
  Add(GenPerSec*Dt,TEXT("the standby generator running in the dark"));
  GenFor+=Dt;
  const int32 GenNow=FS47FreeformSession::NightOf(F->Clock());
  if(GenNight!=GenNow&&GenFor>=GenWordAfter&&AtSaro()&&M->UI&&!M->ModalOpen())
  {
   GenNight=GenNow;
   M->UI->Thought(TEXT("That generator is loud. Out here it carries for miles, and anything out there can hear where I am."),5.f);
  }
 }
 else GenFor=0;
 // Out there, on foot: what the player does about what is near (FS47Omen's sources, the same the gear reads).
 if(!M->Player||!M->Omen||(M->World&&M->World->bDriving)){StareFor=0;ChaseDist=-1;return;}
 const FS47Cam Cam=FS47Cam::Of(M->Player.Get());
 bOnSiteDeed=!AtSaro(); // FELT-0212: from here on, the player's own deeds out there
 const bool bCamera=M->FieldCamera&&M->FieldCamera->bHave&&M->FieldCamera->bRaised;
 const FS47Flashlight* L=Lamp(M);
 const bool bLampOn=L&&L->bHave&&L->bOn&&!L->Dead();
 const FVector Feet(M->Player->Pos.X,M->Player->FloorY,M->Player->Pos.Z);
 const int32 Night=FS47FreeformSession::NightOf(F->Clock());
 if(ReturnNight!=Night){ReturnNight=Night;Returns.Reset();NearMarks.Reset();}
 const FString Area=M->Web?M->Web->Area():FString();
 bool bStare=false,bLit=false;double Nearest=-1;
 // ATTENTION-KINDS-20261114: whose it is, the stared at (a known kind over an unknown one), the lit, the nearest body.
 const int32 SiteWho=F->FarmSite?F->FarmSite->VisitKind():0;
 EKind StareKind=EKind::Num,LitKind=EKind::Num,NearKind=EKind::Num;
 TSet<FString> NearNow;
 for(const FS47OmenSource& S:M->Omen->Sources())
 {
  // Not what this plays itself, not being taken, not a face at a window or a door: those find the player, not the other way.
  if(S.Id.StartsWith(TEXT("event:"))||S.Id.StartsWith(TEXT("script:"))||S.Id==TEXT("taken")||S.Id==TEXT("door")||S.Id==TEXT("peek")||S.Id==TEXT("dev"))continue;
  const double Dist=FVector::Dist(Feet,S.At);
  if(S.bResidual)
  {
   const FString Key=FString::Printf(TEXT("%s@%d,%d"),*Area,FMath::RoundToInt32(S.At.X/10.),FMath::RoundToInt32(S.At.Z/10.));
   if(Dist<=MarksIn||(Dist<=MarksOut&&NearMarks.Contains(Key)))
   {
    NearNow.Add(Key);
    if(!NearMarks.Contains(Key)){int32& Times=Returns.FindOrAdd(Key);++Times;Add(ReturnGain(S47AttentionLocal::ReturnTimes(Times,S47AttentionLocal::PriorNightsAt(F,Area,S.At,Night),S47Hive::PlaceMemoryOn())),TEXT("back in the same fresh marks"),KindOfSource(S.Id,SiteWho));} // FELT-0212: across nights
   }
   continue;
  }
  const bool bBody=S.Id==TEXT("visit")||S.Id.StartsWith(TEXT("body:"));
  const EKind Whose=KindOfSource(S.Id,SiteWho);
  if(bBody)
  {
   if(bLampOn&&Dist<25&&S47Facing(Cam,S.At+FVector(0,1,0),25,10)){bLit=true;if(LitKind==EKind::Num)LitKind=Whose;}
   if(Dist<40&&(Nearest<0||Dist<Nearest)){Nearest=Dist;NearKind=Whose;}
  }
  if(!S.bComing&&S47Facing(Cam,S.At,3000,bCamera?10:14)){bStare=true;if(StareKind==EKind::Num)StareKind=Whose;}
 }
 NearMarks=MoveTemp(NearNow);
 StareFor=bStare?StareFor+Dt:0;
 // N1110 (critic): the first long look of a night is answered once by the gear, weakly and without a word, so the rule can be learned.
 if(LearnNight!=Night&&bStare&&(StareFor>=20||(bCamera&&StareFor>=8)))
 {
  LearnNight=Night;
  FS47OmenSource Src;Src.Id=TEXT("script:attention_learn"); // "script:" is skipped by the gains above: this is not a source to stare at
  Src.At=Feet;Src.Severity=.15;Src.Reach=FS47Omen::ReachFor(Src.Severity);
  M->Omen->Post(Src,1.5);
 }
 Add(StareGain(StareFor,Dt,bCamera),bCamera?TEXT("a long look through the camera"):TEXT("a long look"),StareKind);
 if(bLit)Add(LampPerSec*Dt,TEXT("the flashlight on one of them"),LitKind);
 if(Nearest>=0&&ChaseDist>=0&&(ChaseDist-Nearest)/Dt>ChaseMps)Add(ChasePerSec*Dt,TEXT("closing on one of them"),NearKind);
 ChaseDist=Nearest;
}

bool FS47Attention::Gated(const FString& Id) const
{
 FString Why;
 const bool bOk=S47EventScript::Allows(M,Id,Why);
 if(!bOk)UE_LOG(LogS47Attention,Verbose,TEXT("S47: attention: %s held back: %s"),*Id,*Why);
 return bOk;
}

bool FS47Attention::Play(const FString& Id) const
{
 FS47EventCtx Ctx;
 const FS47FreeformSession* F=S47AttentionLocal::Session(M);
 // The array's cabinet with the fault, for a sound placed there.
 if(F&&F->Field&&F->Field->HasArrayFault())Ctx.Points.Add(TEXT("cabinet"),F->Field->ServicePosition()+FVector(0,1,0));
 const bool bPlayed=S47EventScript::Play(M,Id,Ctx);
 UE_LOG(LogS47Attention,Display,TEXT("S47: attention plays %s%s"),*Id,bPlayed?TEXT(""):TEXT(": no script, a plain line instead"));
 return bPlayed;
}

// LOOP-LEDGER-20261120 (s47.loop.Ledger): the warning louder and plainer, on top of its own script: a burst of static, the lamp and the
// gear flickering as near a sign (FS47Omen, as the first long look's answer is), and the notebook pencils "they looked back" with what a
// hot frame pays from now on (S47LoopLedger::HotFrame: the same number as this warning).
// LOOP-ATTN-20261124 (s47.loop.LookedBackOnce): the full line once a game, from night 2 (was once a night, and came as new on ten
// nights); a later night's warning has the burst and the flicker, and at most one short line a week (S47LoopLedger::LookedBackSay).
void FS47Attention::LoudWarn(int32 Night)
{
 FS47FreeformSession* F=M?M->Freeform.Get():nullptr;
 if(!F)return;
 if(IsValid(M->Audio))
 {
  const FString Burst=M->Audio->Or(TEXT("radio_crackle_short"),TEXT("click"));
  FS47Sound First;First.Gain=.55f;M->Audio->Sfx(Burst,First);
  FS47Sound Again;Again.Gain=.4f;Again.Rate=.85f;Again.When=.35f;M->Audio->Sfx(Burst,Again);
 }
 if(M->Omen&&M->Player)
 {
  FS47OmenSource Src;Src.Id=TEXT("script:attention_warn_loud"); // "script:" is skipped by the gains: not a source to stare at
  Src.At=FVector(M->Player->Pos.X,M->Player->FloorY,M->Player->Pos.Z);Src.Severity=.3;Src.Reach=FS47Omen::ReachFor(Src.Severity);
  M->Omen->Post(Src,2.5);
 }
 if(FS47Flashlight* L=S47AttentionLocal::Lamp(M);L&&L->bHave&&L->bOn)L->FlickerOut(.5);
 const bool bOnce=S47LoopLedger::LookedBackOnce();
 if(!bOnce)
 {
  const FString Key=FString::Printf(TEXT("attention-looked-back-%d"),Night);
  if(F->HasFinding(Key))return;
  F->RecordEvidence(Key,S47LoopLedger::LookedBackLine());
  if(M->UI)M->UI->Toast(S47LoopLedger::LookedBackToast(),6);
  return;
 }
 // An older save said it once a night under the night's key: said, in the week of the last of them.
 if(!bLookedFull)
 {
  if(F->HasFinding(S47LoopLedger::LookedBackKey()))bLookedFull=true;
  for(const FString& Id:F->FindingIdsFrom(0))if(const int32 Old=S47LoopLedger::LookedBackOldNight(Id)){bLookedFull=true;LookedWeek=FMath::Max(LookedWeek,S47NightTiers::WeekOf(Old));}
 }
 const int32 W=S47NightTiers::WeekOf(Night);
 switch(S47LoopLedger::LookedBackSay(true,Night,bLookedFull,LookedWeek))
 {
 case S47LoopLedger::ELookedBack::Full:
  bLookedFull=true;LookedWeek=W;
  F->RecordEvidence(S47LoopLedger::LookedBackKey(),S47LoopLedger::LookedBackLine());
  if(M->UI)M->UI->Toast(S47LoopLedger::LookedBackToast(),6);
  UE_LOG(LogS47Attention,Display,TEXT("S47: attention: they looked back, the full line (night %d, once a game)"),Night);
  break;
 case S47LoopLedger::ELookedBack::Short:
  LookedWeek=W;
  if(M->UI)M->UI->Toast(S47LoopLedger::LookedBackShortToast(W),4.5f);
  UE_LOG(LogS47Attention,Display,TEXT("S47: attention: they looked back, week %d's short line (night %d)"),W,Night);
  break;
 default:break;
 }
}

// HORROR-MORE-20261130 (s47.horror.AttentionFloor): the warnings and the tell are measured above the part of the night's floor that switch
// added (S47WeekCurve::HorrorLift), so the raised floor alone never warns; 0 lift with it off, as before.
double FS47Attention::WarnLevel(int32 Night){return WarnAt+S47WeekCurve::HorrorLift(Night);}
double FS47Attention::TellLevel(int32 Night){return TellAt+S47WeekCurve::HorrorLift(Night);}
double FS47Attention::VisitLevel(int32 Night){return VisitAt+S47WeekCurve::HorrorLift(Night);} // INTEG-FIX-20261201
void FS47Attention::StepWarn(double Dt,double Hour,int32 Night)
{
 if(Value<WarnLevel(Night)||WarnNight==Night||!WarnHours(Hour)){WarnWait=0;return;}
 if((WarnWait+=Dt)<WarnDelay)return;
 WarnWait=0;
 const TArray<FString>& All=WarnScripts();
 for(int32 K=0;K<All.Num();++K)
 {
  const FString& Id=All[(WarnCount+K)%All.Num()];
  if(!Gated(Id))continue;
  // Lights over the station: a slow formation crossing the sky over SARO, as a director script puts one up.
  if(Id==TEXT("attention_warn_lights")&&M->SkyVisitors&&AtSaro())M->SkyVisitors->DevFormation(ES47SkyForm::Circle,0,900.,450.);
  if(!Play(Id)&&M->UI)M->UI->Thought(TEXT("I can't shake the feeling something is looking back."),4.5f);
  if(WarnCount==0&&!bHintSaid){bHintSaid=true;Play(S47AttentionLocal::HintRule);}
  if(S47LoopLedger::On())LoudWarn(Night); // LOOP-LEDGER-20261120
  TieBack(TEXT("The warning came")); // FELT-0212
  WarnNight=Night;++WarnCount;
  return;
 }
}

// N1110 (pace): below the first warning, the night's sound dips for a second and nothing else follows. Once a night, in the warning hours.
void FS47Attention::StepTell(double Hour,int32 Night)
{
 if(Value<TellLevel(Night)||Value>=WarnLevel(Night)||TellNight==Night||!WarnHours(Hour))return;
 TellNight=Night;
 if(Gated(S47AttentionLocal::TellId))Play(S47AttentionLocal::TellId);
}

// FELT-0212 (s47.attention.Felt): where it is earned it is felt (see S47Attention.h). Out there on foot, every half second the place the
// player is at is asked again (the nearest on the list within PlaceNear, else "out there"); a new place, or a new night, is a new stay.
void FS47Attention::StepFelt(double Dt,int32 Night,double Hour)
{
 if(!FeltOn()||!M||!M->Player||(M->World&&M->World->bDriving)||AtSaro()){SiteGain=0;SiteStep=0;SitePlace.Reset();SiteAsk=0;HushStepIn=-1;S47Felt::Release(S47Felt::PlaceOwner);return;}
 // HORROR-LADDER-20261202 (s47.felt.WeekShape, s47.attention.FeltTiers): tonight's shape, and the owner's hours on top
 SitePlan=S47Felt::FeltCapWith(S47Felt::FeltTiersOn(),S47Felt::FeltPlanWith(S47Felt::WeekShapeOn(),Night),Night,Hour);
 // the hush before the last step (s47.felt.OneLadder): when it is over, the step; dropped if a visit took the ladder meanwhile
 if(HushStepIn>=0)
 {
  if((HushStepIn-=Dt)>0)return;
  HushStepIn=-1;
  if(S47Felt::Claim(M,S47Felt::PlaceOwner,3))FeltTell(3);
  return;
 }
 SiteTellWait=FMath::Max(0.,SiteTellWait-Dt);
 if((SiteAsk-=Dt)<=0)
 {
  SiteAsk=.5;
  const FS47FreeformSession* F=S47AttentionLocal::Session(M);
  const FS47EventPlace* P=F&&F->EventPlaces?F->EventPlaces->Nearest(250.):nullptr;
  const FString Here=P&&!P->Title.IsEmpty()?P->Title:FString(S47AttentionLocal::OutThere);
  if(Here!=SitePlace||SiteNight!=Night){SitePlace=Here;SiteNight=Night;SiteGain=0;SiteStep=0;S47Felt::Release(S47Felt::PlaceOwner);}
 }
 const int32 Want=S47Felt::WeekShapeOn()?FeltStepScaled(SiteGain,SitePlan.AtScale):FeltStep(SiteGain);
 if(SiteTellWait>0||Want<=SiteStep)return;
 ++SiteStep;SiteTellWait=FeltGap;
 // HORROR-LADDER-20261202: a step past tonight's last is counted, not felt; a step while a visit owns the ladder is dropped (counted:
 // it does not come in a burst after)
 if(SiteStep>SitePlan.MaxStep){UE_LOG(LogS47Attention,Display,TEXT("S47: attention felt at %s: step %d held back (tonight's last is %d)"),*SitePlace,SiteStep,SitePlan.MaxStep);return;}
 if(!S47Felt::Claim(M,S47Felt::PlaceOwner,SiteStep)){UE_LOG(LogS47Attention,Display,TEXT("S47: attention felt at %s: step %d dropped (the ladder is a visit's)"),*SitePlace,SiteStep);return;}
 // the last step: first the night goes still, then the step
 const double Hush=SiteStep==3?S47Felt::HushSecondsWith(S47Felt::OneLadderOn(),S47Felt::BeatSeed(M,Night,0x50484853u)):0.;
 if(Hush>0)
 {
  if(M->Omen){FS47OmenSource Was;Was.Id=TEXT("script:attention_felt");M->Omen->Post(Was,0.);} // the step before it lets go: nothing on the gear
  S47Felt::Hush(M,Hush+.6);HushStepIn=Hush;
  UE_LOG(LogS47Attention,Display,TEXT("S47: attention felt at %s: the night goes still %.1f s before the last step"),*SitePlace,Hush);
  return;
 }
 FeltTell(SiteStep);
}

// The place answers, stronger each step: through the gear and the night (FS47Omen, as a sign near: the set's hiss, the lamp, the hush,
// the animals), the breath (FS47Stress), the pad, the view. "script:" so the stare does not count the answer as a source.
void FS47Attention::FeltTell(int32 Step)
{
 if(Step==3)FS47DreadBlink::Near(M,FS47DreadBlink::EWhy::Ladder); // BLACK-MOMENT-20261204 (s47.dread.Blink): the ladder's last step is a near moment
 const FS47Cam Cam=FS47Cam::Of(M->Player.Get());
 const FVector Feet(M->Player->Pos.X,M->Player->FloorY,M->Player->Pos.Z);
 FVector Ahead=FVector(Cam.Forward.X,0,Cam.Forward.Z).GetSafeNormal();if(Ahead.IsNearlyZero())Ahead=FVector(0,0,-1);
 const double Sev=Step==1?.14:Step==2?.28:.42,Far=Step==1?30.:Step==2?24.:60.,For=Step==1?3.:Step==2?6.:9.;
 // HORROR-LADDER-20261202: tonight's shape (SitePlan, set by StepFelt; as before with the switches 0), and the sounds behind a
 // shoulder (s47.felt.OffAxis: 110 to 160 degrees round from where the player looks; 0: ahead of the camera)
 const FS47FreeformSession* F=S47AttentionLocal::Session(M);
 const int32 Night=F?FS47FreeformSession::NightOf(F->Clock()):1;
 const uint32 Seed=S47Felt::BeatSeed(M,Night,0x41545400u+uint32(Step));
 // (s47.felt.OffAxis 0: no sound behind the player at all; the last step's far noise ahead, as before)
 const bool bOffAxis=S47Felt::OffAxisOn(),bNear=Step==3&&SitePlan.bNearBehind&&bOffAxis;
 if(M->Omen)
 {
  FS47OmenSource Src;Src.Id=TEXT("script:attention_felt");Src.At=S47Felt::FeltSoundAt(Feet,Ahead,FMath::Min(Far,30.),Seed);Src.Severity=Sev;Src.Reach=FS47Omen::ReachFor(Sev);
  M->Omen->Post(Src,For);
 }
 FS47Flashlight* L=S47AttentionLocal::Lamp(M);
 const bool bLamp=L&&L->bHave&&L->bOn;
 if(IsValid(M->Audio))
 {
  // the set's hiss swells; then it breaks; then something far off out of the dark (week 4: no hiss, the silence holds, and then one
  // step right behind, on the ground the player stands on)
  if(!bNear)
  {
   FS47Sound Hiss;Hiss.Gain=Step==1?.22f:.38f;Hiss.Rate=Step==1?.8f:.9f;
   M->Audio->Sfx(M->Audio->Or(Step==1?TEXT("radio_crackle_long"):TEXT("radio_crackle_short"),TEXT("click")),Hiss);
  }
  if(Step==2&&SitePlan.bMovingStep2&&bOffAxis)
  {
   // week 3: something out there moves round the player, behind one shoulder and then the other
   const FVector A=S47Felt::FeltSoundAt(Feet,Ahead,14.,Seed),B=S47Felt::FeltSoundAt(Feet,Ahead,13.,Seed^(1u<<7));
   M->Audio->Sfx(S47Felt::StepSoundForWith(bOffAxis,FString(),int32(Seed)),FS47Sound{.Gain=.22f,.Rate=.6f,.At=A});
   M->Audio->Sfx(S47Felt::StepSoundForWith(bOffAxis,FString(),int32(Seed)+1),FS47Sound{.Gain=.2f,.Rate=.58f,.At=B,.When=1.3f});
  }
  if(Step==3&&!bNear&&(SitePlan.bAlienSound||SitePlan.bNearBehind)){FS47Sound Far3;Far3.Gain=.3f;Far3.Rate=.8f;Far3.At=S47Felt::FeltSoundAt(Feet,Ahead,Far,Seed)+FVector(0,1,0);M->Audio->Sfx(TEXT("alienRadio"),Far3);}
  if(bNear)
  {
   // three metres behind, a little off the shoulder: one step, and a breath of the place's noise under it, low
   const FVector Behind=S47Felt::FeltSoundAtWith(bOffAxis,Feet,Ahead,3.,Seed);
   M->Audio->Sfx(S47Felt::StepSoundForWith(bOffAxis,M->Night?M->Night->SurfaceAt():FString(),int32(Seed)),FS47Sound{.Gain=.5f,.Rate=.7f,.At=Behind});
   M->Audio->Sfx(TEXT("alienRadio"),FS47Sound{.Gain=.12f,.Rate=.6f,.At=Behind+FVector(0,1.5,0),.When=.35f,.Lp=900.f});
  }
 }
 if(Step>=2&&bLamp)L->FlickerOut(Step==2?.3:.6);
 if(Step>=2&&M->Stress)M->Stress->Startle(Step==2?.3:bNear?.7:.5);
 S47Rumble::Pulse(M,Step==1?.15f:Step==2?.3f:.55f,Step==1?.3f:Step==2?.45f:.7f,Step==3?S47Rumble::Thump:S47Rumble::Low);
 if(Step==3)S47Felt::Shake(M,bNear?.26:.18);
 if(Step==2)S47Felt::DangerThought(M,bLamp?TEXT("The lamp dipped. I've been at this too long."):TEXT("It's gone quiet. I've been at this too long."),4.f);
 // s47.felt.QuietRules: the look back, not the rule ("Time to go." gone); week 4: no words at all
 if(Step==3&&SitePlan.bWords)S47Felt::DangerThought(M,S47Felt::QuietRulesOn()?TEXT("Something out there is looking back."):TEXT("Something out there is looking back. Time to go."),4.5f);
 UE_LOG(LogS47Attention,Display,TEXT("S47: attention felt at %s: step %d (%.1f earned here, %.1f in all)%s"),*SitePlace,Step,SiteGain,Value,bNear?TEXT(", near behind"):TEXT(""));
}

// The cost lands: once a night, the place most was earned at is named, a few seconds after the cost's own first beat, and kept.
void FS47Attention::TieBack(const TCHAR* What)
{
 FS47FreeformSession* F=S47AttentionLocal::Session(M);
 if(!FeltOn()||!F)return;
 const int32 Night=FS47FreeformSession::NightOf(F->Clock());
 if(TiedNight==Night)return;
 const FString Place=TieBackPlace(EarnedBy);
 if(Place.IsEmpty()||(!AtSaro()&&SitePlace==Place))return; // (not while still standing where it was earned: it has not followed anyone yet)
 TiedNight=Night;
 TieLine=FollowedLine(Place);TieIn=6.;
 const FString Key=FString::Printf(TEXT("attention-followed-%d"),Night);
 if(!F->HasFinding(Key))F->RecordEvidence(Key,FString::Printf(TEXT("%s. %s. %s I stood too long out there, and it came after."),*S47Script::PlayerClock(F->Clock()),What,*TieLine));
 UE_LOG(LogS47Attention,Display,TEXT("S47: attention felt: the cost (%s) named where it was earned: %s (%.1f)"),What,*Place,EarnedBy.FindRef(Place));
}

// N1110 (pace): Dale's word on the stare is said once on day 3 even if nothing has warned yet (it is kept as a field record when said).
void FS47Attention::StepHint(double Hour,int32 Day)
{
 using namespace S47AttentionLocal;
 FS47FreeformSession* F=Session(M);
 if(bHintSaid||Day<HintDay||!F||!WarnHours(Hour))return;
 if(F->HasFinding(HintKey)){bHintSaid=true;return;}
 // N1110 (pace, critic 2): not over another happening, a rest, the wheel or a window, and not at the start of the night or on top of Dale.
 if(!M||!M->World||M->World->bDriving||M->ModalOpen()||M->OneAtATime())return;
 if(F->Director){FS47RhythmNow Now;F->Director->FillRhythm(Now);if(F->Director->Busy()||Now.RestLeft>0)return;}
 const double Clock=F->Clock(),IntoNight=(Hour>=18?Hour-18:Hour+6)*60.;
 const double SinceDale=M->FieldRadio.IsValid()?(Clock-M->FieldRadio->LastDaleAt())/60.:1e9;
 if(!HintQuietEnough(IntoNight,SinceDale)&&!HintForced(Day,Hour))return; // N1110 (pace, critic 3)
 if(!Gated(HintNeutral))return;
 bHintSaid=true;
 Play(HintNeutral);
}

bool FS47Attention::CanSab(ESab K) const
{
 using namespace S47AttentionLocal;
 const FS47FreeformSession* F=Session(M);
 if(!F)return false;
 const FS47Flashlight* L=Lamp(M);
 switch(K)
 {
 case ESab::Relay:return F->Field&&!F->Field->HasArrayFault()&&!F->PowerFault();
 case ESab::Mains:return !F->SkyCutLive()&&!F->PowerFault();
 case ESab::Lamp:return L&&L->bHave&&L->bDrains&&L->BatteryLevel()>.3&&((F->Field&&F->Field->InventoryCount(TEXT("cell"))>0)||AtSaro()); // N1110 (critic): never with no way to put it right
 case ESab::Truck:return M->World&&!M->World->bDriving&&!M->World->bKeyStall&&!M->World->Trouble.WantsKey();
 default:return false;
 }
}

bool FS47Attention::SabOver() const
{
 using namespace S47AttentionLocal;
 const FS47FreeformSession* F=Session(M);
 if(!F)return true;
 const FS47Flashlight* L=Lamp(M);
 switch(Sab)
 {
 case ESab::Relay:return !F->Field||!F->Field->HasArrayFault();
 case ESab::Mains:return !F->SkyCutLive()&&!F->PowerFault(); // POWER-CHOICE-20261112: the lockout it leaves is still its own
 case ESab::Lamp:return !L||!L->bHave||L->BatteryLevel()>=.5;
 case ESab::Truck:return !bTruckArmed&&!(M->World&&M->World->Trouble.WantsKey());
 default:return true;
 }
}

bool FS47Attention::FeederFault() const
{
 const FS47FreeformSession* F=S47AttentionLocal::Session(M);
 return F&&FeederSabotaged(Sab,F->PowerFault(),F->SkyCutLive());
}

bool FS47Attention::DoSabotage(bool bForced,ESab Want)
{
 using namespace S47AttentionLocal;
 FS47FreeformSession* F=Session(M);
 if(!F||Sab!=ESab::None)return false;
 const ESab K=Want!=ESab::None?(CanSab(Want)?Want:ESab::None):PickSabFor(Lead(),AtSaro(),F->Seed(),SabCount,LastSab,[this](ESab X){return CanSab(X);}); // ATTENTION-KINDS-20261114
 bool bDone=false;
 switch(K)
 {
 case ESab::Relay:bDone=F->Field&&F->Field->SabotageDish();break; // ARRAY-WORK-20261120: sparks, a trace at the cabinet, the alarm
 case ESab::Mains:F->SkyCutBegin(SabSag,SabOut);bDone=F->SkyCutLive();break;
 case ESab::Lamp:if(FS47Flashlight* L=Lamp(M)){L->SetBattery(FMath::Min(L->BatteryLevel(),.06));bDone=true;if(F->Field&&F->Field->InventoryCount(TEXT("cell"))>0)SpareIn=6.;}break; // N1110 (critic): with a spare, a word on how
 case ESab::Truck:M->World->bKeyStall=true;bTruckArmed=true;bDone=true;break;
 default:break;
 }
 if(!bDone)return false;
 Sab=LastSab=K;++SabCount;bSabB=SabVariantB(F->Seed(),FS47FreeformSession::NightOf(F->Clock())); // N1110 (critic, sabvar)
 UE_LOG(LogS47Attention,Display,TEXT("S47: attention %.0f: sabotage, %s%s (%s leads)"),Value,SabName(K),bForced?TEXT(" (F10)"):TEXT(""),Lead()<EKind::Num?KindName(Lead()):TEXT("nobody"));
 // The truck's trace waits for the player to be at the wheel (StepSabotage).
 if(K!=ESab::Truck)Play(SabScript(K,bSabB));
 if(SabCount==1)Play(HintVisit);
 TieBack(TEXT("Something got at the equipment")); // FELT-0212
 if(FeltOn())S47Rumble::Pulse(M,.35f,.4f,S47Rumble::Thump);
 return true;
}

void FS47Attention::StepSabotage(double Dt,double Hour,int32 Night,int32 Day)
{
 // N1110 (critic): the thought about the spare cell, after the script's own lines.
 if(SpareIn>=0&&(SpareIn-=Dt)<0){SpareIn=-1;if(Sab==ESab::Lamp&&M->UI)M->UI->Thought(TEXT("I have a spare cell. Switch the lamp off, then press F."),4.5f);}
 // N1110 (critic): a truck sabotage nobody met by morning is let go on a new night, or no further sabotage could ever come.
 if(Sab==ESab::Truck&&SabNight!=0&&Night>SabNight){UE_LOG(LogS47Attention,Display,TEXT("S47: attention: the truck's trouble from night %d is let go"),SabNight);Sab=ESab::None;bTruckArmed=false;} // (the stall itself stays: it is the truck's own trouble until the key is turned)
 // The truck that wants the key: its trace when the player is at the wheel and it does not start.
 if(Sab==ESab::Truck&&bTruckArmed&&M->World&&!M->World->bKeyStall)
 {
  bTruckArmed=false;
  if(M->World->bDriving&&M->World->Trouble.WantsKey())Play(SabScript(ESab::Truck,bSabB));
 }
 if(Sab!=ESab::None&&SabOver()){UE_LOG(LogS47Attention,Display,TEXT("S47: attention: the %s is put right"),SabName(Sab));Sab=ESab::None;}
 StepFeeder(Night);
 StepSpineSlip(Hour,Night); // TOM-1127-22
 // TOM-1127-22 (s47.spine.Weeks24, S47SpineWeek1.h): night 16 a hand comes whatever the number says: at SARO from 23:30, anyway from 04:00.
 const bool bSpine=Day>=FirstDay&&SabNight!=Night&&Sab==ESab::None&&!S47AlienAgenda::CrewAway(Night)&&S47SpineWeek1::SabotageNow(S47SpineWeek1::WeeksOn(),Night,Hour,AtSaro());
 // TOM-1127-22 review: round 2 of the big night is tonight too: off its hour (S47SpineWeek1::SabHeldForBig), and never over Dale's voice.
 if(bSpine)
 {
  const FS47FreeformSession* Fs=S47AttentionLocal::Session(M);
  const FS47Happenings* Hap=Fs?Fs->Happenings.Get():nullptr;
  if(Hap&&(Hap->SpineSabHeld(Night,Hour)||Hap->SpineVoicesBusy())){SabWait=0;return;}
 }
 if(!bSpine&&(Value<SabotageAt+S47WeekCurve::HorrorLift(Night)||Day<FirstDay||SabNight==Night||Sab!=ESab::None||!SabotageHours(Hour)||S47AlienAgenda::CrewAway(Night))){SabWait=0;return;} // (ALIEN-AGENDA-20261124: no hand once the crew has gone)
 FString Why;
 if(FS47ScriptPlayer::BigEvent(M,Why))return;
 if((SabWait+=Dt)<SabotageDelay)return;
 SabWait=0;
 // TOM-1127-22 review: with nobody at SARO (from 04:00) only the relay: the slip's "equipment" and the alarm fit it, and it is no harsher
 // than what the player would have met at the station.
 const bool bHere=AtSaro();
 if(DoSabotage(false,bSpine&&!bHere?ESab::Relay:ESab::None))
 {
  SabNight=Night;
  if(bSpine){Spine16=bHere?0:1;UE_LOG(LogS47Attention,Display,TEXT("S47: spine night %d: the sabotage, the night's lead%s"),Night,Spine16?TEXT(", nobody at SARO"):TEXT(""));}
 }
}
// TOM-1127-22: night 16's row, and the slip the morning after a sabotage that came to an empty station (read at SARO, nobody talking).
FString FS47Attention::SpineRow(double Clock) const
{
 return S47SpineWeek1::SabotageRow(S47SpineWeek1::WeeksOn(),FS47FreeformSession::NightOf(Clock),FS47Happenings::NightHour(Clock),SabNight==S47SpineWeek1::SabNight);
}
bool FS47Attention::SpineSabPending(int32 Night) const
{
 return S47SpineWeek1::WeeksOn()&&Night==S47SpineWeek1::SabNight&&SabNight!=Night&&!S47AlienAgenda::CrewAway(Night);
}
bool FS47Attention::SpineSabSkipped(double From,double To)
{
 const int32 Night=S47SpineWeek1::SabNight;
 if(!S47SpineWeek1::SabSkipped(S47SpineWeek1::WeeksOn(),From,To)||!SpineSabPending(Night))return false;
 // INTEG-FIX-20261201 (small): the same bar as StepSabotage's (from the first day, none already on); when no hand comes the night is let go, no slip
 const FS47FreeformSession* Fs=S47AttentionLocal::Session(M);
 if(!Fs||Fs->Day()<FirstDay||Sab!=ESab::None||!DoSabotage(false,ESab::Relay))
 {
  SabNight=Night;
  UE_LOG(LogS47Attention,Display,TEXT("S47: spine night %d: the sabotage slept through, but no hand could come; the night is let go, no slip"),Night);
  return false;
 }
 SabNight=Night;Spine16=1;
 UE_LOG(LogS47Attention,Display,TEXT("S47: spine night %d: the sabotage, its window slept through away from SARO; taken on waking"),Night);
 return true;
}
void FS47Attention::StepSpineSlip(double Hour,int32 Night)
{
 if(Spine16!=1||Night!=S47SpineWeek1::SabNight+1||Hour<S47SpineWeek1::SlipHour||Hour>=20.||!S47SpineWeek1::WeeksOn())return;
 if(!M->UI||M->ModalOpen()||!AtSaro()||!FS47FieldRadio::InSaroBuilding(M))return;
 const FS47FreeformSession* Fs=S47AttentionLocal::Session(M);
 if(Fs&&Fs->Happenings&&Fs->Happenings->SpineVoicesBusy())return;
 if(M->FieldRadio.IsValid()&&(M->FieldRadio->DaleSpeaking()||M->FieldRadio->Hailing()))return;
 if(!M->UI->ToastsQuiet())return; // (review: read only when it is really put up)
 Spine16=2;
 M->UI->Toast(S47SpineWeek1::SabotageSlip(),11);
 UE_LOG(LogS47Attention,Display,TEXT("S47: spine night %d: the slip about the sabotage nobody heard read"),S47SpineWeek1::SabNight);
 M->RequestAutosave();
}

// POWER-CHOICE-20261112 (see the header): while the feeder's lockout is this sabotage's, the remote feeder is a place they have been at.
void FS47Attention::StepFeeder(int32 Night)
{
 using namespace S47AttentionLocal;
 FS47FreeformSession* F=Session(M);
 if(!F||!FeederFault())return;
 // The marks, once a night, as the lights leave them anywhere: what comes to them, and when, is the lights site's and the night's.
 if(MarkNight!=Night){MarkNight=Night;ArmFeeder();}
 // The trace, the first time the player is on foot at the panel tonight.
 if(FeederNight==Night||!F->Field||!M->Web||M->Web->Area()!=TEXT("road")||!M->Player||!M->World||M->World->bDriving||M->ModalOpen())return;
 const FVector Panel=F->Field->InteractionPoint(TEXT("ff:feeder"));
 if(Panel.IsZero()||FVector2D(M->Player->Pos.X-Panel.X,M->Player->Pos.Z-Panel.Z).Size()>FeederNear)return;
 FeederNight=Night;
 UE_LOG(LogS47Attention,Display,TEXT("S47: attention: the player is at the feeder they opened (night %d)"),Night);
 if(!Play(FeederTrace)&&M->UI)M->UI->Thought(TEXT("Nobody trips a feeder like that. The fuse is black from the inside."),5.f);
}

bool FS47Attention::ArmFeeder()
{
 using namespace S47AttentionLocal;
 FS47FreeformSession* F=Session(M);
 if(!F||!F->FarmSite||!F->EventPlaces||!F->Director)return false;
 // Marks standing already (somewhere else tonight, or these after a Continue) are left as they are: one site at a time.
 if((F->FarmSite->Armed()&&!F->FarmSite->Raked())||F->FarmSite->FieldVisit()||F->FarmSite->VisitWantsGround())
 {
  UE_LOG(LogS47Attention,Display,TEXT("S47: attention: marks already stand at %s; none put at the feeder"),*F->FarmSite->PlaceId());
  return false;
 }
 const FS47EventPlace* P=F->EventPlaces->Find(FeederPlace);
 const FVector At=P?F->Director->LightPlacePoint(FeederPlace):FVector::ZeroVector;
 if(!P||At.IsZero()){UE_LOG(LogS47Attention,Display,TEXT("S47: attention: the feeder is not on the place list yet; no marks at it"));return false;}
 F->FarmSite->Arm(F->Clock(),P->Id,P->Title,FS47EventPlaces::AreaOf(*P),At);
 UE_LOG(LogS47Attention,Display,TEXT("S47: attention: marks at the feeder they opened (%s)"),*P->Title);
 return true;
}

void FS47Attention::StepVisitDraw(double Dt,double Hour,int32 Night,int32 Day)
{
 using namespace S47AttentionLocal;
 const FS47FreeformSession* F=Session(M);
 if(!F||Value<VisitLevel(Night)||!VisitMay(Day,Night,VisitNight)||!AtSaro()||S47AlienAgenda::CrewAway(Night)){VisitWait=0;return;} // (ALIEN-AGENDA-20261124: nobody comes once the crew has gone)
 const FS47EventScript* S=S47EventScript::Find(VisitId);
 if(!VisitHours(Hour,Night,S&&S->Gates.bEarly)){VisitWait=0;return;}
 FString Why;
 if(FS47ScriptPlayer::BigEvent(M,Why)||(F->Taken&&F->Taken->Busy())||F->BigThingToday()||!Gated(VisitId))return; // N1110 (pace, critic 3): one big thing a night
 // ATTENTION-KINDS-20261114: who would come; the tall one, meaning harm, waits for its hour.
 const FVisitor Comer=VisitorFor(Kinds,Value,DangerFree(),S47NightTiers::NightHour(Hour));
 if(Comer.Who<0){VisitWait=0;return;}
 if((VisitWait+=Dt)<VisitDelay)return;
 VisitWait=0;
 // N1110 (N1110-6): inside with the power on, the visit may come as the door loop instead (S47DoorLoop.h); it is spent the same way.
 // ATTENTION-KINDS-20261114: never one meaning harm: its signs come first, always (BeginVisit, StepScarySigns).
 if(!Comer.bScary&&F->DoorLoop&&F->DoorLoop->TakeVisit())
 {
  VisitNight=Night;++VisitCount;Value=AfterVisit(EOutcome::Held,false,Value);
  if(Comer.Lead<EKind::Num)Kinds[int32(Comer.Lead)]=AfterVisit(EOutcome::Held,false,Kinds[int32(Comer.Lead)]);
  CapKinds();
  UE_LOG(LogS47Attention,Display,TEXT("S47: attention: the visit comes as the door loop, now %.0f"),Value);
  return;
 }
 BeginVisit();
}

bool FS47Attention::DangerFree() const
{
 // ATTENTION-KINDS-20261114: the night's one danger (Tom 14 November, point 2) is still to be had: nothing big today, no danger counted
 // tonight by the rhythm, nobody being taken. FS47Taken keeps its own gate besides.
 const FS47FreeformSession* F=S47AttentionLocal::Session(M);
 return F&&!F->BigThingToday()&&!(F->Director&&F->Director->DangerTonight()>0)&&!(F->Taken&&F->Taken->Busy());
}

void FS47Attention::BeginVisit(bool bChoose)
{
 using namespace S47AttentionLocal;
 FS47FreeformSession* F=Session(M);
 if(!F||Visit!=EVisit::None)return;
 // ATTENTION-KINDS-20261114: who comes. The draw waits for the tall one's hour; only a developer's start gets here before it.
 const double Hour=FMath::Fmod(FMath::Max(0.,F->Clock()),86400.)/3600.;
 FVisitor V;
 if(bChoose)V=VisitorFor(Kinds,Value,DangerFree(),S47NightTiers::NightHour(Hour));
 else V.Who=Value>=95?2:0;
 if(V.Who<0){V.Who=2;V.bScary=true;}
 Visit=EVisit::Coming;VisitT=0;VisitNight=FS47FreeformSession::NightOf(F->Clock());TakenBefore=F->TimesTaken();Who=V.Who;
 bScary=V.bScary;VisitLead=V.Lead;SignsDone=0;bShaftTried=false;
 TieBack(TEXT("Something came to the station")); // FELT-0212
 if(FeltOn())S47Rumble::Pulse(M,.5f,1.2f,S47Rumble::Low); // (the station's own floor, as the mains sag)
 UE_LOG(LogS47Attention,Display,TEXT("S47: attention %.0f: a visit at SARO, %s%s"),Value,Who==1?TEXT("the low one"):Who==2?TEXT("the tall one"):TEXT("the small ones"),bScary?TEXT(", meaning harm: its signs first"):TEXT(""));
 if(bScary)
 {
  // Its signs first (StepScarySigns): the steps on the roof, something at the window, then the mains.
  const FString Id=VisitScript(V);
  if(!(Gated(Id)&&Play(Id))&&!Play(VisitId)&&M->UI)M->UI->Thought(TEXT("Something is on the roof."),4.5f);
  return;
 }
 if(!Play(VisitId)&&M->UI)M->UI->Thought(TEXT("Something is right over the station."),4.5f);
 // It comes as the mains go: the sag's own lines point at the standby generator (FS47FreeformSession::StepSky).
 F->SkyCutBegin(VisitSag,VisitOut);
}

// ATTENTION-KINDS-20261114: a visit meaning harm shows itself before it looks: over the roof, at the window, then the mains. The gear
// answers each (FS47Omen; "script:" so the stare does not count it), and the script's lines say what it is.
void FS47Attention::StepScarySigns()
{
 using namespace S47AttentionLocal;
 FS47FreeformSession* F=Session(M);
 if(!F)return;
 const auto Sign=[this](const TCHAR* Id,const FVector& At,double Sev,double Secs)
 {
  if(!M->Omen)return;
  FS47OmenSource Src;Src.Id=Id;Src.At=At;Src.Severity=Sev;Src.Reach=FS47Omen::ReachFor(Sev);
  M->Omen->Post(Src,Secs);
 };
 const FVector Feet=M->Player?FVector(M->Player->Pos.X,M->Player->FloorY,M->Player->Pos.Z):FVector::ZeroVector;
 if(SignsDone==0&&VisitT>=RoofAt){SignsDone=1;if(M->Player)Sign(TEXT("script:attention_roof"),Feet+FVector(-2,3.4,1),.35,8);}
 if(SignsDone==1&&VisitT>=WindowAt)
 {
  SignsDone=2;
  if(M->Player)Sign(TEXT("script:attention_window"),Feet+FVector(-FMath::Sin(M->Player->Yaw)*4,Who==2?2.2:.8,-FMath::Cos(M->Player->Yaw)*4),.55,6);
 }
 if(SignsDone==2&&VisitT>=ScaryCutAt)
 {
  SignsDone=3;
  UE_LOG(LogS47Attention,Display,TEXT("S47: attention: the mains go (%s)"),Who==1?TEXT("the low one"):TEXT("the tall one"));
  F->SkyCutBegin(VisitSag,VisitOut);
 }
}

void FS47Attention::StepVisit(double Dt)
{
 using namespace S47AttentionLocal;
 FS47FreeformSession* F=Session(M);
 if(!F)return;
 VisitT+=Dt;
 if(Visit==EVisit::Coming)
 {
  if(bScary)StepScarySigns();
  if(VisitT<(bScary?ScaryLook:VisitLook))return;
  // T16-14: while it looks in at the windows, where the player is is asked four times a second (the station's zones go by name)
  if(ShaftT>=0&&ShaftLiftT<0&&ShaftT<ShaftsFor&&ShaftT<ShaftCheck)return;
  if(ShaftT>=0)ShaftCheck=ShaftT+.25;
  const bool bAt=AtSaro();
  const EOutcome O=OutcomeFor(bAt,bAt&&S47SaroSave::InStation(M),F->HasPowerForReactiveLight());
  // T16-14 (s47.look.OutsideShafts): held off with the lights on, it looks in at the windows first; gone out to it, or the power gone
  // while it looks, it is that outcome at once.
  if(O==EOutcome::Held&&ShaftsLook())return;
  if(O!=EOutcome::Held&&ShaftT>=0&&ShaftLiftT<0)EndShafts();
  if(O==EOutcome::Gone){EndVisit(O,false);return;}
  if(O==EOutcome::Held){Play(VisitHeld);EndVisit(O,false);return;}
  const ES47Taker T=Who==2?ES47Taker::Tall:Who==1?ES47Taker::Crab:ES47Taker::Roswell; // ATTENTION-KINDS-20261114: the low one is the crab's body
  bool bBegun=false;
  if(F->Taken&&M->Player)
   bBegun=O==EOutcome::Flood?F->Taken->Begin(T,TEXT("the station")):F->Taken->BeginOver(T,TEXT("the yard at SARO"),FVector(M->Player->Pos.X,M->Player->FloorY,M->Player->Pos.Z));
  // The night's rules let no second danger in, or the light has no way to them: it holds, and goes.
  if(!bBegun){Play(VisitHeld);EndVisit(EOutcome::Held,false);return;}
  Visit=EVisit::Taking;
  return;
 }
 // N1110 (N1110-7): the door loop's chase, if the player ran for a door from the light, is still this visit.
 if(((F->Taken&&F->Taken->Busy())||(F->DoorLoop&&F->DoorLoop->Chasing()))&&VisitT<600)return;
 const bool bTaken=F->TimesTaken()>TakenBefore;
 if(!bTaken)Play(VisitEscaped);
 EndVisit(EOutcome::Flood,bTaken);
}

void FS47Attention::EndVisit(EOutcome O,bool bTaken)
{
 Value=AfterVisit(O,bTaken,Value);Visit=EVisit::None;VisitT=0;++VisitCount;LastOutcome=O; // (AGENDA-W3W4-20261125: LastVisitOutcome)
 // ATTENTION-KINDS-20261114: the one who came falls as the one number does; none stays above it.
 if(VisitLead<EKind::Num)Kinds[int32(VisitLead)]=AfterVisit(O,bTaken,Kinds[int32(VisitLead)]);
 CapKinds();bScary=false;VisitLead=EKind::Num;SignsDone=0;
 static const TCHAR* const Names[]={TEXT("nobody at the station"),TEXT("held off with the lights on"),TEXT("the light through the windows"),TEXT("the light over the yard")};
 UE_LOG(LogS47Attention,Display,TEXT("S47: attention: the visit is over (%s%s), now %.0f (small %.0f, low %.0f, tall %.0f, lights %.0f)"),Names[int32(O)],bTaken?TEXT(", the player went with it"):TEXT(""),Value,Kinds[0],Kinds[1],Kinds[2],Kinds[3]);
}

// ---------- T16-14: the held visit's look in at the windows ----------

double FS47Attention::ShaftsK(double T,double LiftT)
{
 if(T<0)return 0;
 // On in a breath, a steady glare that breathes (never a strobe: nothing to escape here, the lamps hold it), and out as it lifts.
 const double In=FMath::SmoothStep(0.,ShaftsIn,T);
 const double Breath=.86+.14*FMath::Sin(T*2.3);
 const double Out=LiftT<0?1.:1.-FMath::SmoothStep(0.,ShaftsLift,LiftT);
 return In*Breath*Out;
}

bool FS47Attention::ShaftsLook()
{
 if(ShaftT<0)
 {
  if(bShaftTried)return false;
  bShaftTried=true;
  return BeginShafts();
 }
 if(ShaftLiftT>=0)return false;
 if(ShaftT<ShaftsFor)return true;
 // It goes: the held visit's own script says so (attention_visit_held), as it lifts (StepShafts).
 ShaftLiftT=0;
 return false;
}

bool FS47Attention::BeginShafts()
{
 using namespace S47AttentionLocal;
 const FS47FreeformSession* F=Session(M);
 if(FS47OutsideLight::OutsideShafts()<=0.f||!F||!M->Player||!M->Web)return false;
 // Another massive light in already (F10's, the door loop's chase), or the light at them already: never two.
 if(FS47OutsideLight::AnyShown()||(F->Taken&&F->Taken->Busy())||(F->DoorLoop&&F->DoorLoop->Chasing()))return false;
 const FVector Chest(M->Player->Pos.X,M->Player->FloorY+1.25,M->Player->Pos.Z);
 FVector Way;
 if(!FS47OutsideLight::FindWayIn(M,Chest,Way)){UE_LOG(LogS47Attention,Display,TEXT("S47: attention: held off with the lights on; no window lets its light reach the player, so it only holds (T16-14)"));return false;}
 if(!Shafts)Shafts=MakeShared<FS47OutsideLight>(M);
 ShaftFrom=Way;ShaftFoundAt=Chest;ShaftT=0;ShaftLiftT=-1;ShaftAir=0;ShaftFind=2;ShaftCheck=.25;
 // It settles over the station: a weight on the roof, and the gear feels it from where it hangs ("script:": not a source to stare at).
 if(M->Audio){FS47Sound S;S.Gain=.7f;S.Rate=.45f;S.At=Chest+FVector(0,3.4,0);M->Audio->Sfx(TEXT("thudSoft"),S);}
 if(M->Omen){FS47OmenSource Src;Src.Id=TEXT("script:attention_held_light");Src.At=Way;Src.Severity=.45;Src.Reach=FS47Omen::ReachFor(.45);M->Omen->Post(Src,ShaftsFor);}
 UE_LOG(LogS47Attention,Display,TEXT("S47: attention: held off with the lights on; it looks in at the windows first, from %s (T16-14)"),*Way.ToCompactString());
 return true;
}

void FS47Attention::StepShafts(double Dt)
{
 if(ShaftT<0)return;
 ShaftT+=Dt;
 if(ShaftLiftT>=0)ShaftLiftT+=Dt;
 // A visit that ended some other way takes its light with it, and so does a taking begun by anything else (its own light comes in);
 // the lift runs out by itself.
 const FS47FreeformSession* F=S47AttentionLocal::Session(M);
 if((Visit==EVisit::None&&ShaftLiftT<0)||ShaftLiftT>=ShaftsLift||ShaftT>ShaftsFor+ShaftsLift+10||!Shafts||!M||!M->Player||(F&&F->Taken&&F->Taken->Busy())){EndShafts();return;}
 const FVector Chest(M->Player->Pos.X,M->Player->FloorY+1.25,M->Player->Pos.Z);
 // Walked on into another room: a window of that one, if any (no oftener than every two seconds); else the old way stands, and the
 // walls keep it out.
 if(ShaftLiftT<0&&ShaftT>=ShaftFind&&FVector::Dist(Chest,ShaftFoundAt)>5.)
 {
  ShaftFind=ShaftT+2.;
  FVector Way;
  if(FS47OutsideLight::FindWayIn(M,Chest,Way)){ShaftFrom=Way;ShaftFoundAt=Chest;}
 }
 const float Strength=FS47OutsideLight::OutsideShafts();
 // Who came: the light is theirs (FS47Taken's terms), drifting a little toward white as it breathes.
 const ES47Taker T=Who==2?ES47Taker::Tall:Who==1?ES47Taker::Crab:ES47Taker::Roswell;
 const FLinearColor Own=FS47Taken::Terms(T).Light;
 // As it lifts it goes up and away: the patches slide up the walls and the shafts steepen until the roof cuts them off.
 const double Rise=ShaftLiftT<0?0.:FMath::Square(FMath::SmoothStep(0.,ShaftsLift,ShaftLiftT));
 const FVector From=ShaftFrom+FVector(0,16.*Rise,0);
 FS47OutsideLight::FFrame Frame;
 Frame.Aim=Chest;Frame.From=FS47OutsideLight::Swept(From,Chest,ShaftT);
 Frame.Color=FS47OutsideLight::ColdFor(Chest,FMath::Lerp(Own,FLinearColor(.95f,.96f,1.f),float(.35+.2*FMath::Sin(ShaftT*.7))));
 Frame.K=ShaftsK(ShaftT,ShaftLiftT)*Strength;Frame.Seconds=ShaftT;Frame.bKeepLamps=true;
 Shafts->Show(Frame);
 // The air it shows in: thin and pale round them, over the rooms' own haze (as when being taken under a roof).
 ShaftAir=FMath::FInterpConstantTo(ShaftAir,ShaftLiftT<0?1.:0.,Dt,ShaftLiftT<0?.6:.3);
 Shafts->SetAir(ShaftAir*FMath::Min(1.f,Strength),Chest-FVector(0,.15,0),FLinearColor(.9f,.9f,.92f),true);
}

void FS47Attention::EndShafts()
{
 if(Shafts){Shafts->Hide();Shafts->SetAir(0,FVector::ZeroVector,FLinearColor::White,true);}
 ShaftT=-1;ShaftLiftT=-1;ShaftAir=0;
}

void FS47Attention::AddDevLines()
{
 bLinesAdded=true;
 if(!M||!M->DevEvents)return;
 static const TCHAR* const Group=TEXT("Attention (N1110)");
 US47Main* Main=M;
 const auto Have=[Main](const FString& Label){return Main->DevEvents->Events().ContainsByPredicate([&Label](const FS47DevEvents::FEvent& E){return E.Group==Group&&E.Label==Label;});};
 const auto Line=[&](const TCHAR* Label,const TCHAR* Note,TFunction<FString(FS47Attention&)> Fn)
 {
  if(Have(Label))return;
  Main->DevEvents->AddFreeform(Group,Label,Note,[Main,Fn]
  {
   FS47Attention* A=Main->Freeform&&Main->Freeform->Attention?Main->Freeform->Attention.Get():nullptr;
   const FString Said=A?Fn(*A):FString(TEXT("Freeform only"));
   UE_LOG(LogTemp,Display,TEXT("S47: developer event %s"),*Said);
   if(Main->UI&&(!S47TextFixOn()||(Main->Flow&&Main->Flow->bDevRun)))Main->UI->Toast(TEXT("Developer event: ")+Said,5);
  });
 };
 Line(TEXT("Where the attention stands"),TEXT("the hidden number, its tier, the sabotage and the visit"),[](FS47Attention& A){return A.Status();});
 Line(TEXT("Attention: calm (0)"),TEXT("nothing more comes of it"),[](FS47Attention& A){A.bDev=true;A.Value=0;return A.Status();});
 Line(TEXT("Attention: warnings (30)"),TEXT("a warning in about a minute, in its hours, whatever was warned tonight"),[](FS47Attention& A){A.bDev=true;A.Value=FMath::Max(A.Value,30.);A.WarnNight=0;A.WarnWait=WarnDelay;return A.Status();});
 Line(TEXT("Attention: sabotage now"),TEXT("one piece of equipment, now, past the hour (one at a time)"),[](FS47Attention& A){A.bDev=true;A.Value=FMath::Max(A.Value,55.);const bool bDone=A.DoSabotage(true);if(bDone&&A.M&&A.M->Freeform)A.SabNight=FS47FreeformSession::NightOf(A.M->Freeform->Clock());return bDone?A.Status():FString(TEXT("nothing to sabotage here now, or one is still out: "))+A.Status();});
 // POWER-CHOICE-20261112: the transformer's one, with its 20 s sag and 150 s outage before the feeder locks out and the marks go out to it.
 Line(TEXT("Attention: sabotage the mains now (feeder lockout)"),TEXT("at SARO: the sag, the mains out about three minutes, then the feeder locks out with marks at it"),[](FS47Attention& A){A.bDev=true;A.Value=FMath::Max(A.Value,55.);const bool bDone=A.DoSabotage(true,ESab::Mains);if(bDone&&A.M&&A.M->Freeform)A.SabNight=FS47FreeformSession::NightOf(A.M->Freeform->Clock());return bDone?A.Status():FString(TEXT("the mains cannot be taken now (a fault or a cut already, or one still out): "))+A.Status();});
 Line(TEXT("Attention: a visit (80)"),TEXT("a visit at SARO in half a minute once its hours and the rules allow"),[](FS47Attention& A){A.bDev=true;A.Value=FMath::Max(A.Value,80.);A.VisitNight=0;return A.Status();});
 // ATTENTION-KINDS-20261114: a visit's level with one kind provoked, so the draw picks it (the tall one from three in the morning).
 const auto Provoke=[](FS47Attention& A,EKind K){A.bDev=true;A.Value=FMath::Max(A.Value,80.);A.Kinds[int32(K)]=FMath::Max(A.Kinds[int32(K)],45.);A.VisitNight=0;return A.Status();};
 Line(TEXT("Attention: the small ones bothered (80)"),TEXT("a visit at SARO by the small ones, curious; sabotage the lamp or the truck"),[Provoke](FS47Attention& A){return Provoke(A,EKind::Small);});
 Line(TEXT("Attention: the low one provoked (80)"),TEXT("a visit meaning harm: steps on the roof, something low at the window, the mains, then the light"),[Provoke](FS47Attention& A){return Provoke(A,EKind::Low);});
 Line(TEXT("Attention: the tall one provoked (80)"),TEXT("as the low one's, from three in the morning; sabotage the mains"),[Provoke](FS47Attention& A){return Provoke(A,EKind::Tall);});
 Line(TEXT("Attention: a visit now (at SARO)"),TEXT("past the hour and the dice; at SARO, not driving"),[](FS47Attention& A){A.bDev=true;A.Value=FMath::Max(A.Value,80.);if(!A.AtSaro())return FString(TEXT("at SARO only"));A.BeginVisit();return A.Status();});
}

// ---------- the self-test ----------

bool FS47Attention::SelfTest(TArray<FString>& Lines)
{
 bool OK=true;
 const auto Check=[&](bool B,const FString& Why){OK&=B;Lines.Add(FString::Printf(TEXT("%s attention: %s"),B?TEXT("PASS"):TEXT("FAIL"),*Why));};
 Check(TierOf(0)==0&&TierOf(WarnAt-.1)==0&&TierOf(WarnAt)==1&&TierOf(SabotageAt)==2&&TierOf(VisitAt)==3&&TierOf(Top)==3&&WarnAt<SabotageAt&&SabotageAt<VisitAt&&VisitAt<Top,TEXT("warnings, then sabotage, then a visit, in that order"));
 // The curve: it falls slowly, over days.
 Check(FMath::IsNearlyEqual(Fall(80,86400.),80.-FallPerDay)&&Fall(10,2*86400.)==0&&Fall(50,-5)==50,TEXT("it falls by itself, FallPerDay a game day, never below nothing"));
 Check(Fall(VisitAt,2*86400.)>WarnAt&&Fall(Top,7*86400.)<WarnAt&&Fall(WarnAt+FallPerDay*.5,86400.)<WarnAt,TEXT("from a visit's level it still warns two days on, a quiet week is calm again, and a calm day cools a warning level below it"));
 // LOOP-ATTN-20261124 (s47.loop.WeekAttention): week 1 falls and starts as before; then the desk player's card a night climbs the ladder.
 {
  Check(FMath::IsNearlyEqual(Fall(80,86400.,5.),75.)&&Fall(80,86400.,-3.)==80.&&Fall(80,86400.,FallPerDay)==Fall(80,86400.)&&FallPerDayOn(0)==FallPerDay&&FloorOn(0)==0.
   &&[]{bool B=true;for(int32 N=1;N<=7;++N)B&=FallPerDayOn(N)==FallPerDay&&FloorOn(N)==S47WeekCurve::HorrorFloorWith(S47WeekCurve::HorrorFloor(),N,0.)&&(N>=5||FloorOn(N)==0.);return B;}(),
   TEXT("WEEK-ATTENTION: week 1 falls FallPerDay a day from nothing, whatever the switch (HORROR-MORE-20261130: from night 5 from s47.horror.AttentionFloor's 18 when it is on)"));
  // A game at the desk: Gain a night (ten: one strange card recorded again), a day's fall at the week's rate, the night from the floor,
  // a visit's level spent as a held visit (AfterVisit) and at most one in two nights (VisitMay).
  struct FRun{int32 Warn2=0,Sab=0,Visit=0,TopW1=0;double W1[8]={};};
  const auto DeskRun=[](bool bOn,double Gain){
   FRun R;double V=0;int32 Last=0;
   for(int32 N=1;N<=30;++N)
   {
    V=Fall(V,86400.,S47WeekCurve::AttentionFallWith(bOn,N,FallPerDay));V=FMath::Max(V,S47WeekCurve::AttentionFloorWith(bOn,N));V=FMath::Min(Top,V+Gain);
    if(N<=7){R.W1[N]=V;R.TopW1=FMath::Max(R.TopW1,TierOf(V));}
    if(N>=8&&!R.Warn2&&TierOf(V)>=1)R.Warn2=N;
    if(!R.Sab&&TierOf(V)>=2)R.Sab=N;
    if(TierOf(V)>=3&&VisitMay(N,N,Last)){if(!R.Visit)R.Visit=N;Last=N;V=AfterVisit(EOutcome::Held,false,V);}
   }
   return R;
  };
  const FRun On=DeskRun(true,10.),Off=DeskRun(false,10.),Idle=DeskRun(true,0.),OffIdle=DeskRun(false,0.);
  bool bSameW1=true;for(int32 N=1;N<=7;++N)bSameW1&=On.W1[N]==Off.W1[N]&&Idle.W1[N]==OffIdle.W1[N];
  Check(bSameW1&&On.TopW1==0&&On.Warn2>=8&&On.Warn2<=14&&On.Sab>=15&&On.Sab<=21&&On.Visit>=22&&Off.Warn2==0&&Off.Sab==0&&Off.Visit==0,
   FString::Printf(TEXT("WEEK-ATTENTION: a card a night warns in week 2 (night %d), reaches sabotage in week 3 (night %d) and a visit in week 4 (night %d); week 1 the same as before; off, calm every night after week 1"),On.Warn2,On.Sab,On.Visit));
  Check(Idle.Sab==0&&Idle.Visit==0&&Idle.Warn2>=15&&OffIdle.Warn2==0,
   FString::Printf(TEXT("WEEK-ATTENTION: with nothing done the floor alone warns from week 3 (night %d), never sabotage or a visit"),Idle.Warn2));
  FS47Attention A(nullptr);A.Begin(S47J::FObj());
  A.Value=50;A.Kinds[1]=30;A.FallNight=16;A.FallBy(86400.);
  const double Rate=FallPerDayOn(16);
  A.Value=0;A.StepFloor(3);const double W1Floor=A.Value;A.StepFloor(16);const double W3Floor=A.Value;A.Kinds[1]=0;A.Value=1;A.StepFloor(16);
  Check(W1Floor==0.&&W3Floor==FloorOn(16)&&A.Value==FMath::Max(1.,FloorOn(16))&&A.KindScore(EKind::Low)==0.&&Rate<=FallPerDay,
   TEXT("WEEK-ATTENTION: the night starts from its week's floor (none in week 1), the one number only; the kinds keep their own"));
 }
 // HORROR-MORE-20261130 (s47.horror.AttentionFloor): the floor alone never reaches the warnings or the tell on any night (week floor on
 // or off); a card a night above it (Gain 10, as DeskRun) still warns in week 2 as before; the levels are WarnAt and TellAt with it off.
 {
  bool bQuiet=true,bOffSame=true;int32 Warn2=0;double V=0;
  for(int32 N=1;N<=30;++N)
  {
   for(const bool bWk:{false,true})
   {
    const double Floor=S47WeekCurve::HorrorFloorWith(true,N,S47WeekCurve::AttentionFloorWith(bWk,N)),Lift=S47WeekCurve::HorrorLiftWith(true,bWk,N);
    const double Base=S47WeekCurve::AttentionFloorWith(bWk,N);
    // as before, the week floor alone warns where it did (week 3 on, with it on); the switch's part adds nothing to that
    bQuiet&=(Floor<WarnAt+Lift)==(Base<WarnAt)&&(Floor<TellAt+Lift)==(Base<TellAt);
    bOffSame&=S47WeekCurve::HorrorLiftWith(false,bWk,N)==0.;
   }
   V=Fall(V,86400.,S47WeekCurve::AttentionFallWith(true,N,FallPerDay));V=FMath::Max(V,S47WeekCurve::HorrorFloorWith(true,N,S47WeekCurve::AttentionFloorWith(true,N)));V=FMath::Min(Top,V+10.);
   if(N>=8&&!Warn2&&V>=WarnAt+S47WeekCurve::HorrorLiftWith(true,true,N))Warn2=N;
  }
  Check(bQuiet&&bOffSame&&Warn2>=8&&Warn2<=14&&WarnLevel(3)==WarnAt&&TellLevel(3)==TellAt&&WarnLevel(5)==WarnAt+S47WeekCurve::HorrorLift(5)
   &&VisitLevel(3)==VisitAt&&VisitLevel(5)==VisitAt+S47WeekCurve::HorrorLift(5)&&VisitLevel(16)>=VisitAt&&(S47WeekCurve::HorrorFloor()||VisitLevel(5)==VisitAt),
   FString::Printf(TEXT("HORROR-MORE AttentionFloor: the raised floor alone never warns or tells (measured above its own lift); a card a night still warns in week 2 (night %d); off, WarnAt and TellAt; the visit above it too (INTEG-FIX-20261201)"),Warn2));
 }
 // HORROR-MORE-20261130 (review): the raised floor alone is never a tier up, a hot frame, provocation or sabotage: each is measured above
 // the switch's own part (TierAt, LiveLift); with the switch off nothing moves.
 {
  bool bSame=true;
  for(int32 N=1;N<=30;++N)for(const bool bWk:{false,true})
  {
   const double Base=S47WeekCurve::AttentionFloorWith(bWk,N),Lift=S47WeekCurve::HorrorLiftWith(true,bWk,N),Floor=Base+Lift;
   bSame&=TierOf(Floor-Lift)==TierOf(Base)&&(Floor-Lift>=ProvokedAt)==(Base>=ProvokedAt)&&(Floor-Lift>=SabotageAt)==(Base>=SabotageAt)&&(Floor-Lift>=S47LoopLedger::HotAt)==(Base>=S47LoopLedger::HotAt)
    &&FMath::IsNearlyEqual(Floor,S47WeekCurve::HorrorFloorWith(true,N,Base));
  }
  const int32 WasNight=S47AttentionLocal::LiveNight;
  S47AttentionLocal::LiveNight=5;
  const double Lift5=LiveLift();const bool bHot5=S47LoopLedger::HotFrame(WarnAt),bHotEarned=S47LoopLedger::HotFrame(WarnAt+Lift5);
  const int32 Tier5=TierAt(WarnAt,5);
  S47AttentionLocal::LiveNight=WasNight;
  const bool bOn=S47WeekCurve::HorrorFloor();
  Check(bSame&&Lift5==(bOn?WarnAt:0.)&&Tier5==(bOn?0:1)&&TierAt(WarnAt+Lift5,5)==1&&(!S47LoopLedger::On()||(bHot5==!bOn&&bHotEarned))&&TierAt(SabotageAt,16)==TierOf(SabotageAt)-(S47WeekCurve::HorrorLift(16)>0.?1:0),
   FString::Printf(TEXT("HORROR-MORE AttentionFloor: the raised floor alone is no warning tier, hot frame, provocation or sabotage (night 5: lift %.0f, a score of 18 is tier %d); above it they come as before (s47.horror.AttentionFloor %d)"),Lift5,Tier5,bOn?1:0));
 }
 // A look costs nothing; a long one does, more through the camera.
 const auto Look=[](double Seconds,bool bCamera){double Sum=0,Held=0;for(double T=0;T<Seconds-1e-9;T+=.05){Held+=.05;Sum+=StareGain(Held,.05,bCamera);}return Sum;};
 Check(Look(3,false)==0&&Look(1.5,true)==0,TEXT("a glance, even through the camera, adds nothing"));
 Check(FMath::IsNearlyEqual(Look(30,false),StarePerSec*(30-StareGrace),.01)&&FMath::IsNearlyEqual(Look(30,true),CameraPerSec*(30-CameraGrace),.01)&&Look(30,true)>2*Look(30,false),TEXT("half a minute held on a light adds, through the camera more than twice as much"));
 Check(ReturnGain(1)==0&&ReturnGain(2)==ReturnAgain&&ReturnGain(3)==2*ReturnAgain&&ReturnGain(6)==2*ReturnAgain,TEXT("the first walk into fresh marks is the job; going back again is not"));
 { // FELT-0212 (s47.hive.PlaceMemory): at a place visited on earlier nights the first walk into fresh marks already counts; off as before
  using S47AttentionLocal::ReturnTimes;
  Check(ReturnGain(ReturnTimes(1,0,true))==0&&ReturnGain(ReturnTimes(1,1,true))==0&&ReturnGain(ReturnTimes(1,2,true))==ReturnAgain&&ReturnGain(ReturnTimes(1,5,true))==2*ReturnAgain
   &&ReturnGain(ReturnTimes(1,5,false))==0&&ReturnGain(ReturnTimes(2,5,false))==ReturnAgain,TEXT("FELT place memory: going back into fresh marks counts the earlier nights at that place (capped as ever); s47.hive.PlaceMemory 0: tonight's alone"));
 }
 Check(PhotoGain(0)==PhotoBase&&PhotoGain(1)==PhotoBase+PhotoClose&&PhotoGain(5)==PhotoGain(1),TEXT("a photograph adds, more when it fills the print"));
 // An ordinary night of work stays calm; a night of bothering them comes to a visit.
 {
  // N1110 (pace): with the first warning at 18 a light night (one strange card, two photographs, short looks, one walk into marks) stays calm,
  // and a busy one (two cards) may meet the first warning, but never sabotage.
  const double Light=TrackRecorded+2*PhotoGain(.5)+4*Look(3,true)+Look(10,false)+ReturnGain(1);
  const double Work=Light+TrackRecorded;
  Check(Light<WarnAt&&Work<SabotageAt,FString::Printf(TEXT("a light night (one strange card, two photographs, short looks, one walk into marks) stays calm: %.1f; a busy one only warns: %.1f"),Light,Work));
  Check(TellAt>0&&TellAt<WarnAt&&WarnAt==18&&HintDay==3,TEXT("the tell comes below the first warning (12 before 18), and Dale's word is due on day 3"));
  const double Pester=TrackRecorded+2*(TrackRecorded+TrackAgain)+Look(60,true)+10*LampPerSec+2*PhotoGain(.95)+ReturnGain(2)+ReturnGain(3);
  Check(Pester>=VisitAt,FString::Printf(TEXT("a night of bothering them (the same source three times, a minute through the camera, the lamp on one, close photographs, back in the marks) comes to a visit: %.1f"),Pester));
  const double Watch=Look(90,false);
  Check(Watch>=WarnAt-10&&Watch<SabotageAt,FString::Printf(TEXT("a long watch with the eyes alone comes near the warnings, not to sabotage: %.1f"),Watch));
 }
 // The hours of each tier.
 Check(WarnHours(18.5)&&WarnHours(4)&&!WarnHours(12)&&!WarnHours(6),TEXT("warnings from 18:00 to 05:30"));
 Check(SabotageHours(23.5)&&SabotageHours(3)&&!SabotageHours(22)&&!SabotageHours(20)&&!SabotageHours(5.5),TEXT("sabotage from 23:30 to 05:00 (evenings stay deniable)"));
 Check(!VisitHours(23,3,false)&&!VisitHours(1.5,3,false)&&VisitHours(2.5,3,false)&&VisitHours(5,3,false)&&!VisitHours(6,3,false),TEXT("a visit only in the full tier, after two, before half past five"));
 Check(VisitHours(1,3,true)&&!VisitHours(23,3,true)&&VisitHours(1.5,S47NightTiers::LateFromNight,false),TEXT("the authored escalation from midnight, and the late nights' earlier full tier"));
 Check(!VisitMay(1,1,0)&&VisitMay(2,2,0)&&!VisitMay(3,3,2)&&VisitMay(4,4,2),TEXT("no visit on the first day, at most one in two nights"));
 // The visit: what saves the player is what the game already has.
 Check(OutcomeFor(false,false,false)==EOutcome::Gone&&OutcomeFor(true,true,true)==EOutcome::Held&&OutcomeFor(true,true,false)==EOutcome::Flood&&OutcomeFor(true,false,true)==EOutcome::Over,TEXT("away it finds nobody; inside with power it holds; inside in the dark the light looks in; in the yard it stands over them"));
 // T16-14: the held visit's look in at the windows comes on, holds while the lamps hold, and is gone when it has lifted.
 Check(ShaftsK(-1,-1)==0&&ShaftsK(0,-1)==0&&ShaftsK(ShaftsIn,-1)>.7&&ShaftsK(ShaftsFor,-1)>.7&&ShaftsK(ShaftsFor+ShaftsLift,ShaftsLift)<1e-6&&ShaftsK(ShaftsFor+1,1)<ShaftsK(ShaftsFor,-1)&&ShaftsIn<ShaftsFor&&ShaftsFor+ShaftsLift<VisitOut-VisitLook,
  TEXT("T16-14: a held visit's light at the windows comes on, holds, and is out once it has lifted, well inside the mains' outage"));
 Check(AfterVisit(EOutcome::Held,false,90)<VisitAt&&AfterVisit(EOutcome::Flood,true,90)<AfterVisit(EOutcome::Held,false,90)&&AfterVisit(EOutcome::Flood,false,90)<VisitAt&&AfterVisit(EOutcome::Gone,false,80)<80&&AfterVisit(EOutcome::Held,false,20)==20,TEXT("after a visit it falls below a visit, lowest when the player went with it, never up"));
 // Sabotage: one kind at a time, in turn, only what can be done.
 {
  const auto All=[](ESab){return true;};
  const auto NoRelay=[](ESab K){return K!=ESab::Relay;};
  const auto Nothing=[](ESab){return false;};
  // N1110 (critic, sabvar): drawn from the seed, not in strict turn; never the kind before; every kind reachable; the same for the same game.
  {
   int32 Seen[5]={0,0,0,0,0},Seen2[5]={0,0,0,0,0};bool bRepeat=false,bNoTruck=true,bSame=true,bAwayOnly=true,bPass=true;
   for(int32 Seed=1;Seed<=40;++Seed)
   {
    ESab LastH=ESab::None,LastA=ESab::None;
    for(int32 T=0;T<30;++T)
    {
     const ESab H=PickSab(true,Seed,T,LastH,All),A=PickSab(false,Seed,T,LastA,All);
     bRepeat|=H==LastH||A==LastA;bNoTruck&=H!=ESab::Truck&&H!=ESab::None;bAwayOnly&=(A==ESab::Truck||A==ESab::Lamp);bSame&=H==PickSab(true,Seed,T,LastH,All);
     ++Seen[int32(H)];++Seen2[int32(A)];LastH=H;LastA=A;
     bPass&=PickSab(true,Seed,T,H,NoRelay)!=ESab::Relay&&PickSab(true,Seed,T,H,NoRelay)!=H;
    }
   }
   Check(!bRepeat&&bNoTruck&&bAwayOnly&&bSame&&bPass,TEXT("N1110 (sabvar): over 40 games of 30 sabotages the kind never repeats the one before, the truck is never the station's, and the same game draws the same"));
   Check(Seen[int32(ESab::Relay)]>100&&Seen[int32(ESab::Mains)]>100&&Seen[int32(ESab::Lamp)]>100&&Seen2[int32(ESab::Truck)]>100&&Seen2[int32(ESab::Lamp)]>100,TEXT("N1110 (sabvar): every kind comes up (at SARO the relay, the mains and the lamp; away the truck and the lamp), none starved"));
   bool bOnly=PickSab(false,3,0,ESab::Truck,All)==ESab::Lamp&&PickSab(false,3,0,ESab::Lamp,All)==ESab::Truck&&PickSab(false,3,0,ESab::Lamp,[](ESab K){return K==ESab::Lamp;})==ESab::None&&PickSab(true,3,0,ESab::None,Nothing)==ESab::None&&PickSab(true,3,0,ESab::Mains,[](ESab K){return K==ESab::Mains;})==ESab::None;
   Check(bOnly&&PickSab(true,3,0,ESab::None,NoRelay)!=ESab::Relay,TEXT("N1110 (sabvar): what cannot be done is passed over, the one before is not drawn again even if it is all that can be done, and nothing when nothing can"));
   int32 B=0;for(int32 N=1;N<=200;++N)B+=SabVariantB(7,N);
   Check(B>60&&B<140&&SabVariantB(7,5)==SabVariantB(7,5)&&SabScript(ESab::Relay,false)==TEXT("attention_sab_relay")&&SabScript(ESab::Truck,true)==TEXT("attention_sab_truck_b"),FString::Printf(TEXT("N1110 (sabvar): the wording is drawn per night, both about half the time (%d of 200 on b), and named attention_sab_<kind>[_b]"),B));
  }
  // POWER-CHOICE-20261112: the transformer's fault, and the generator's noise against the county crew's hours.
  Check(FeederSabotaged(ESab::Mains,true,false)&&!FeederSabotaged(ESab::Mains,true,true)&&!FeederSabotaged(ESab::Mains,false,false)&&!FeederSabotaged(ESab::Relay,true,false)&&!FeederSabotaged(ESab::None,true,false),
   TEXT("POWER-CHOICE: a feeder fault is the sabotage's only once the mains it took have locked out, and only the mains'"));
  {
   const double DarkHour=45.*60./11.; // seconds of play in a game hour of the dark (11 hours in 45 minutes)
   const double ToCrew=GenPerSec*DarkHour*FS47FreeformSession::SkyFaultMinutes/60.,AllNight=GenPerSec*DarkHour*11.;
   Check(ToCrew>=10&&SabotageAt+ToCrew<VisitAt&&SabotageAt+AllNight>=VisitAt&&WarnHours(23.5)&&WarnHours(3)&&!WarnHours(12),
    FString::Printf(TEXT("POWER-CHOICE: the generator is heard in the dark: run until the county crew comes it adds %.1f (from the sabotage's level near a visit, not to one by itself); a whole night of it, %.1f, brings one"),ToCrew,AllNight));
  }
  bool bNames=true;for(ESab K:{ESab::Relay,ESab::Mains,ESab::Lamp,ESab::Truck})bNames&=SabFrom(SabName(K))==K;
  Check(bNames&&SabFrom(TEXT("printer"))==ESab::None,TEXT("each kind keeps its name in the save"));
 }
 // ATTENTION-KINDS-20261114: the number per kind.
 {
  using namespace S47AttentionLocal;
  // Whose a deed is: the sources the game knows a kind for, the photographs', the take's.
  Check(KindOfSource(TEXT("visit"),0)==EKind::Small&&KindOfSource(TEXT("visit"),1)==EKind::Low&&KindOfSource(TEXT("visit"),2)==EKind::Tall&&KindOfSource(TEXT("body:3"),2)==EKind::Small
   &&KindOfSource(TEXT("marks"),1)==EKind::Low&&KindOfSource(TEXT("ring"),0)==EKind::Lights&&KindOfSource(TEXT("director:farm_lights"),0)==EKind::Lights&&KindOfSource(TEXT("orb:2"),0)==EKind::Lights
   &&KindOfSource(TEXT("director:observer"),0)==EKind::Num&&KindOfSource(TEXT("night:hitchhiker"),0)==EKind::Num,
   TEXT("KINDS: a body is the kind the dossier knows, the site's marks its visitor's, a light out there the lights', a figure nobody knows nobody's"));
  Check(KindOfDossier(int32(S47Dossier::KindOfGroup(TEXT("pale"))))==EKind::Low&&KindOfDossier(int32(S47Dossier::KindOfGroup(TEXT("tall"))))==EKind::Tall&&KindOfDossier(int32(S47Dossier::KindOfGroup(TEXT("roswell"))))==EKind::Small
   &&KindOfDossier(int32(S47Dossier::KindOfGroup(TEXT("cosmic"))))==EKind::Lights&&KindOfDossier(int32(S47Dossier::EKind::None))==EKind::Num
   &&KindOfDossier(int32(S47Dossier::KindOfGroup(TEXT("visor"))))==EKind::Small&&KindOfDossier(int32(S47Dossier::KindOfGroup(TEXT("redmist"))))==EKind::Tall&&KindOfDossier(int32(S47Dossier::EKind::Haul))==EKind::Small
   &&KindOfAlien(int32(ES47AlienKind::Pale))==EKind::Low&&KindOfAlien(int32(ES47AlienKind::Tall))==EKind::Tall&&KindOfAlien(int32(ES47AlienKind::Roswell))==EKind::Small&&KindOfAlien(int32(ES47AlienKind::Nordic))==EKind::Lights,
   TEXT("KINDS: a photograph is its group's kind, a take the night's visitor's (the pale one is the low one, the far two are the lights)"));
  bool bNames=true;for(int32 I=0;I<KindN;++I)bNames&=KindFrom(KindName(EKind(I)))==EKind(I);
  Check(bNames&&KindFrom(TEXT("grey"))==EKind::Num&&FString(KindName(EKind::Num)).IsEmpty(),TEXT("KINDS: each kind keeps its name in the save"));
  // Provoking one kind lifts it only; a deed of nobody's lifts only the one number; all fall as the one does.
  FS47Attention A(nullptr);A.Begin(S47J::FObj());
  for(int32 I=0;I<20;++I)A.Add(LampPerSec,TEXT("test: the lamp on the low one"),EKind::Low);
  A.Add(PhotoGain(1),TEXT("test: a photograph of the low one"),EKind::Low);
  A.Add(GenPerSec*100,TEXT("test: the generator"));
  const double Low=LampPerSec*20+PhotoGain(1);
  Check(FMath::IsNearlyEqual(A.KindScore(EKind::Low),Low)&&A.KindScore(EKind::Small)==0&&A.KindScore(EKind::Tall)==0&&A.KindScore(EKind::Lights)==0&&FMath::IsNearlyEqual(A.Score(),Low+GenPerSec*100)&&A.Lead()==EKind::Low,
   FString::Printf(TEXT("KINDS: the lamp and a photograph on the low one lift the low one's only (%.1f), the generator only the one number (%.1f)"),A.KindScore(EKind::Low),A.Score()));
  A.FallBy(86400.);
  Check(FMath::IsNearlyEqual(A.KindScore(EKind::Low),FMath::Max(0.,Low-FallPerDay))&&FMath::IsNearlyEqual(A.Score(),Fall(Low+GenPerSec*100,86400.))&&A.KindScore(EKind::Low)<=A.Score(),TEXT("KINDS: a kind's number falls as the one number does, never above it"));
  // Who comes.
  const auto Of=[](double S,double L,double T,double Li){static double K[KindN];K[0]=S;K[1]=L;K[2]=T;K[3]=Li;return K;};
  const FVisitor VL=VisitorFor(Of(5,40,10,10),80,true,27.5),VT=VisitorFor(Of(5,10,40,10),80,true,27.5),VS=VisitorFor(Of(40,10,10,5),80,true,27.5);
  Check(VL.Who==1&&VL.bScary&&VL.Lead==EKind::Low&&VT.Who==2&&VT.bScary&&VS.Who==0&&!VS.bScary&&VS.Lead==EKind::Small&&VisitScript(VL)==VisitLow&&VisitScript(VT)==VisitTall&&VisitScript(VS)==VisitId,
   TEXT("KINDS: the low one provoked comes meaning harm as the crab's body, the tall one as the tall one, the small ones curious, each with its own script"));
  const FVisitor VWait=VisitorFor(Of(0,10,40,0),80,true,26.5),VMild=VisitorFor(Of(0,20,5,0),80,true,28),VNone=VisitorFor(Of(0,0,0,0),80,true,28),VOld=VisitorFor(Of(0,0,0,0),96,true,28),VLit=VisitorFor(Of(0,0,0,40),80,true,28);
  Check(VWait.Who<0&&!VMild.bScary&&VMild.Who==0&&VNone.Who==0&&!VNone.bScary&&VNone.Lead==EKind::Num&&VOld.Who==2&&!VOld.bScary&&VLit.Who==0&&!VLit.bScary,
   TEXT("KINDS: the tall one waits for three; below ProvokedAt nobody means harm; nobody leading (an older save) comes as before; the lights bring the light as before"));
  Check(LeadOf(Of(10,10,10,10))==EKind::Small&&LeadOf(Of(0,10,10,10))==EKind::Lights&&LeadOf(Of(0,10,10,0))==EKind::Low&&LeadOf(Of(4,4,4,4))==EKind::Num&&LeadOf(nullptr)==EKind::Num,TEXT("KINDS: a tie goes to the milder, and below LeadMin nobody leads"));
  // The limit: never over the night's one danger; signs to read, and the way out the same.
  bool bHeld=true;for(double L=0;L<=Top;L+=5)for(double T=0;T<=Top;T+=5){const FVisitor V=VisitorFor(Of(0,L,T,0),Top,false,28);bHeld&=!V.bScary&&(V.Who==0||V.Lead==EKind::Num);}
  const FVisitor VOldSpent=VisitorFor(Of(0,0,0,0),96,false,28);bHeld&=VOldSpent.Who==2&&!VOldSpent.bScary;
  Check(bHeld,TEXT("KINDS: with the night's danger had, nobody comes meaning harm, however provoked: the small ones, who come besides it (nobody leading: as before)"));
  Check(RoofAt>0&&RoofAt<WindowAt&&WindowAt+6<=ScaryCutAt&&ScaryLook==ScaryCutAt+VisitLook&&ScaryLook<=VisitOut&&OutcomeFor(true,true,true)==EOutcome::Held,
   TEXT("KINDS: a visit meaning harm shows the roof, then the window, then the mains, and looks only after the sag; inside with power it still holds"));
  // The visit falls who came; the save keeps the kinds, optional.
  A.TestSet(90);A.Kinds[1]=60;A.Kinds[0]=20;A.Visit=EVisit::Coming;A.bScary=true;A.VisitLead=EKind::Low;A.EndVisit(EOutcome::Held,false);
  Check(A.Score()==40&&A.KindScore(EKind::Low)==40&&A.KindScore(EKind::Small)==20&&!A.Visiting()&&!A.bScary,TEXT("KINDS: after a visit the one who came falls with the one number; the others stay, none above it"));
  A.Kinds[2]=12.5;
  FS47Attention B(nullptr);B.Begin(S47J::Read(S47J::Write(A.Save())));
  Check(B.KindScore(EKind::Low)==40&&B.KindScore(EKind::Small)==20&&B.KindScore(EKind::Tall)==12.5&&B.KindScore(EKind::Lights)==0&&S47J::Has(A.Save(),TEXT("kinds"))&&!S47J::Has(S47J::Obj(A.Save(),TEXT("kinds")),TEXT("lights")),TEXT("KINDS: the kinds come back from the save, and only those that have any are written"));
  const S47J::FObj Old=S47J::New();S47J::Set(Old,TEXT("score"),70.);
  FS47Attention C(nullptr);C.Begin(Old);
  bool bZero=true;for(int32 I=0;I<KindN;++I)bZero&=C.KindScore(EKind(I))==0;
  Check(bZero&&C.Score()==70&&C.Lead()==EKind::Num&&!S47J::Has(C.Save(),TEXT("kinds")),TEXT("KINDS: an older save reads as before: its kinds are nothing, and none is written"));
  // Sabotage by who leads.
  {
   const auto All=[](ESab){return true;};
   bool bSmall=true,bTall=true,bOther=true,bBoth[2]={false,false};
   for(int32 Seed=1;Seed<=30;++Seed)for(int32 T=0;T<6;++T)
   {
    const ESab Sm=PickSabFor(EKind::Small,true,Seed,T,ESab::None,All);bSmall&=Sm==ESab::Lamp||Sm==ESab::Truck;bBoth[Sm==ESab::Lamp?0:1]=true;
    bSmall&=PickSabFor(EKind::Small,false,Seed,T,ESab::Lamp,All)==ESab::Truck;
    bTall&=PickSabFor(EKind::Tall,true,Seed,T,ESab::Relay,All)==ESab::Mains&&PickSabFor(EKind::Tall,true,Seed,T,ESab::Mains,All)!=ESab::Mains;
    bOther&=PickSabFor(EKind::Low,true,Seed,T,ESab::None,All)==PickSab(true,Seed,T,ESab::None,All)&&PickSabFor(EKind::Num,false,Seed,T,ESab::Truck,All)==PickSab(false,Seed,T,ESab::Truck,All);
   }
   const bool bCan=PickSabFor(EKind::Small,true,3,0,ESab::None,[](ESab K){return K==ESab::Relay;})==ESab::Relay&&PickSabFor(EKind::Tall,true,3,0,ESab::None,[](ESab K){return K!=ESab::Mains;})!=ESab::Mains;
   Check(bSmall&&bBoth[0]&&bBoth[1]&&bTall&&bOther&&bCan,TEXT("KINDS: the small ones tamper with the lamp or the truck, the tall one takes the mains, the rest draw as before; never the kind before, never what cannot be done"));
  }
 }
 // The save: optional keys, and the same back.
 {
  FS47Attention A(nullptr);A.Begin(S47J::FObj());
  Check(A.Value==0&&A.Save()->Values.Num()==0&&!A.bBaseline,TEXT("an older save starts at nothing, and nothing is written while nothing has happened"));
  A.Value=63.25;A.WarnCount=2;A.WarnNight=5;A.SabCount=1;A.SabNight=5;A.Sab=ESab::Relay;A.VisitCount=1;A.VisitNight=4;A.Tracked.Add(TEXT("j-3-1"));A.Claims.Add(TEXT("strange.body.n5"));
  FS47Attention B(nullptr);B.Begin(S47J::Read(S47J::Write(A.Save())));
  Check(FMath::IsNearlyEqual(B.Value,63.25)&&B.WarnCount==2&&B.WarnNight==5&&B.SabCount==1&&B.Sab==ESab::Relay&&B.VisitCount==1&&B.VisitNight==4&&B.Tracked.Contains(TEXT("j-3-1"))&&B.Claims.Contains(TEXT("strange.body.n5"))&&B.bBaseline,TEXT("what it has counted and done comes back from the save"));
  A.Sab=ESab::Truck;FS47Attention C(nullptr);C.Begin(A.Save());
  Check(C.Sab==ESab::None,TEXT("the truck's sabotage is not saved, as the stall it arms is not"));
  // LOOP-ATTN-20261124: "they looked back" said, and the week of its last line, come back; an older save has neither.
  A.bLookedFull=true;A.LookedWeek=3;FS47Attention D(nullptr);D.Begin(S47J::Read(S47J::Write(A.Save())));
  FS47Attention E(nullptr);E.bLookedFull=true;E.LookedWeek=0;FS47Attention G(nullptr);G.Begin(S47J::Read(S47J::Write(E.Save())));
  Check(D.bLookedFull&&D.LookedWeek==3&&!B.bLookedFull&&B.LookedWeek==0&&G.bLookedFull&&!C.bLookedFull,TEXT("LOOKED-BACK: whether the full line was said and the week of the last line come back from the save; an older save starts with neither (its per-night records are read at the next warning)"));
 }
 // The scripts it plays: there, and clean (the spoiler rules and the word never said to the player).
 {
  TArray<FString> Ids=WarnScripts();
  Ids.Append({S47AttentionLocal::TellId,S47AttentionLocal::HintRule,S47AttentionLocal::HintNeutral,S47AttentionLocal::HintVisit,S47AttentionLocal::VisitId,S47AttentionLocal::VisitHeld,S47AttentionLocal::VisitEscaped});
  Ids.Append({S47AttentionLocal::VisitLow,S47AttentionLocal::VisitTall}); // ATTENTION-KINDS-20261114
  for(ESab K:{ESab::Relay,ESab::Mains,ESab::Lamp,ESab::Truck}){Ids.Add(SabScript(K,false));Ids.Add(SabScript(K,true));} // N1110 (sabvar): both wordings
  Ids.Add(S47AttentionLocal::FeederTrace); // POWER-CHOICE-20261112
  int32 Found=0;bool bClean=true;FString First;
  for(const FString& Id:Ids)
  {
   const FS47EventScript* S=S47EventScript::Find(Id);if(!S)continue;
   ++Found;const TArray<FString> E=S47EventScript::Lint(*S);
   if(E.Num()){bClean=false;if(First.IsEmpty())First=Id+TEXT(": ")+E[0];}
  }
  if(Found==0)Lines.Add(TEXT("NOTE attention: no attention_* event scripts beside this build: plain lines play instead"));
  else Check(bClean&&Found==Ids.Num(),FString::Printf(TEXT("all %d of its event scripts are there and clean%s"),Ids.Num(),First.IsEmpty()?TEXT(""):*(TEXT(": ")+First)));
  // N1110 (critic): the mains' tubes come when they return; Dale's word 10 s after the warning's; the dog's quiet; the lights over SARO only.
  {
   const FS47EventScript* Mn=S47EventScript::Find(TEXT("attention_sab_mains"));
   const FS47EventScript* Hn=S47EventScript::Find(S47AttentionLocal::HintRule);
   const FS47EventScript* Dg=S47EventScript::Find(TEXT("attention_warn_dog"));
   const FS47EventScript* Li=S47EventScript::Find(TEXT("attention_warn_lights"));
   if(Mn)
   {
    bool bAfter=true;int32 Tubes=0;
    for(const FS47Beat& B:Mn->Beats)if(B.Do==ES47Beat::Tube){++Tubes;bAfter&=B.At>S47AttentionLocal::SabSag+S47AttentionLocal::SabOut;}
    Check(Tubes==1&&bAfter,TEXT("the mains' tube beat comes after the outage, not in the dark"));
   }
   {
    // N1110 (attfix): every sabotage that darkens the ceiling points at the shop counter that sells the tubes back, and the lowering rule is said.
    bool bShop=true;int32 Sabs=0;
    TSet<FString> Words;
    for(const TCHAR* Id:{TEXT("attention_sab_relay"),TEXT("attention_sab_lamp"),TEXT("attention_sab_truck"),TEXT("attention_sab_mains"),TEXT("attention_sab_relay_b"),TEXT("attention_sab_lamp_b"),TEXT("attention_sab_truck_b"),TEXT("attention_sab_mains_b")})
     if(const FS47EventScript* Sb=S47EventScript::Find(Id)){++Sabs;bShop&=Sb->Beats.ContainsByPredicate([](const FS47Beat& B){return B.Do==ES47Beat::Thought&&B.Text.Contains(TEXT("shop counter"))&&B.Text.Contains(TEXT("pair"));});for(const FS47Beat& B:Sb->Beats)if(B.Do==ES47Beat::Thought)Words.Add(B.Text);}
    if(Sabs==8)Check(Words.Num()==16,TEXT("N1110 (sabvar): the eight sabotage scripts (two wordings of four kinds) have sixteen different thoughts"));
    const FS47EventScript* Hv=S47EventScript::Find(S47AttentionLocal::HintVisit);
    if(Sabs>0)Check(bShop,TEXT("N1110 (attfix): each sabotage's thought names the shop counter that sells the tubes in pairs"));
    if(Hv)Check(Hv->Beats.ContainsByPredicate([](const FS47Beat& B){return B.Do==ES47Beat::Line&&B.Text.Contains(TEXT("lose interest"));}),TEXT("N1110 (attfix): Dale says how it is lowered: leave the lights alone a day or two"));
   }
   {
    const FS47EventScript* Nt=S47EventScript::Find(S47AttentionLocal::HintNeutral);
    if(Nt)Check(Nt->Beats.Num()==4&&Nt->Beats[0].Do==ES47Beat::Line&&!Nt->Beats[0].Text.Contains(TEXT("light"))&&Nt->Beats[2].At-Nt->Beats[0].At>=16&&Nt->Beats[2].Text.Contains(TEXT("hold still")),TEXT("N1110 (pace, critic 2): the neutral hint names no lights, and the lamp line comes 16 s after it"));
    Check(!HintForced(2,3)&&!HintForced(3,1.9)&&!HintForced(3,20)&&HintForced(3,2)&&HintForced(3,5)&&!HintForced(3,5.6)&&HintForced(4,19),TEXT("N1110 (pace, critic 3): the day-3 hint cannot be skipped: after 02:00 on day 3, and at the first quiet moment from day 4"));
    Check(!HintQuietEnough(9,99)&&!HintQuietEnough(99,9)&&HintQuietEnough(10,10),TEXT("N1110 (pace, critic 2): the hint waits ten game minutes after the night's start and after Dale's last line"));
   }
   // POWER-CHOICE-20261112: at the feeder the night goes still before anything is said, the trace is kept, and no tube is spent there.
   if(const FS47EventScript* Fd=S47EventScript::Find(S47AttentionLocal::FeederTrace))
    Check(Fd->Beats.Num()>0&&Fd->Beats[0].Do==ES47Beat::Silence&&Fd->Beats.ContainsByPredicate([](const FS47Beat& B){return B.Do==ES47Beat::Evidence&&B.Key.StartsWith(TEXT("attention_feeder_d"));})&&!Fd->Beats.ContainsByPredicate([](const FS47Beat& B){return B.Do==ES47Beat::Tube||B.Do==ES47Beat::CameraSnap;}),
     TEXT("POWER-CHOICE: the feeder's trace starts in silence, keeps its record, and spends no tube and snaps no camera"));
   if(Hn)Check(Hn->Beats.Num()>0&&Hn->Beats[0].At>=10,TEXT("Dale's hint comes 10 s or more after the warning starts"));
   if(Hn)Check(Hn->Beats.ContainsByPredicate([](const FS47Beat& B){return B.Do==ES47Beat::Line&&B.Text.Contains(TEXT("hold still"));}),TEXT("N1110 (pace): Dale's word gives the rule once: kill the lamp and hold still"));
   if(Dg)Check(Dg->Beats.ContainsByPredicate([](const FS47Beat& B){return B.Do==ES47Beat::Silence;}),TEXT("the dog warning goes quiet"));
   const FS47EventScript* Tl=S47EventScript::Find(S47AttentionLocal::TellId);
   if(Tl)Check(Tl->Beats.Num()==2&&Tl->Beats[0].Do==ES47Beat::Silence&&Tl->Beats[0].Secs<=1.5&&Tl->Beats[1].Do==ES47Beat::Sound&&Tl->Beats[1].Name.StartsWith(TEXT("dog"))&&Tl->Beats[1].At>=Tl->Beats[0].Secs&&Tl->Beats[1].Gain<=.06&&Tl->Beats[1].Stop>0&&Tl->Beats[1].Stop<=.8,TEXT("the tell is one second of the night's sound dipping, then a very faint far dog for under a second (N1110 pace, critic 3), and nothing else"));
   if(Li)Check(Li->Gates.Areas.Contains(TEXT("saro")),TEXT("the lights over the station are SARO's only"));
  }
  const FS47EventScript* V=S47EventScript::Find(S47AttentionLocal::VisitId);
  if(V)Check(V->Gates.bTier&&V->Gates.Tier==ES47Allowed::Full&&!V->Gates.bEarly,TEXT("the visit's script keeps to the full tier (no early escalation as shipped)"));
  // ATTENTION-KINDS-20261114: a visit meaning harm starts in silence, says the roof before the window and both before the mains go, keeps
  // to the full tier at SARO, and spends no tube.
  for(const TCHAR* Id:{S47AttentionLocal::VisitLow,S47AttentionLocal::VisitTall})if(const FS47EventScript* Sc=S47EventScript::Find(Id))
  {
   double Roof=-1,Window=-1;
   for(const FS47Beat& B:Sc->Beats)if(B.Do==ES47Beat::Thought){if(Roof<0&&B.Text.Contains(TEXT("roof")))Roof=B.At;if(Window<0&&B.Text.Contains(TEXT("window")))Window=B.At;}
   Check(Sc->Beats.Num()>0&&Sc->Beats[0].Do==ES47Beat::Silence&&Roof>=S47AttentionLocal::RoofAt&&Window>=S47AttentionLocal::WindowAt&&Roof<Window&&Window<ScaryCutAt&&Sc->Gates.bTier&&Sc->Gates.Tier==ES47Allowed::Full&&!Sc->Gates.bEarly&&Sc->Gates.Areas.Contains(TEXT("saro"))
    &&!Sc->Beats.ContainsByPredicate([](const FS47Beat& B){return B.Do==ES47Beat::Tube||B.Do==ES47Beat::CameraSnap;}),
    FString::Printf(TEXT("KINDS: %s starts in silence, says the roof (%.0f s) before the window (%.0f s) before the mains (%.0f s), in the full tier at SARO"),Id,Roof,Window,ScaryCutAt));
  }
 }
 // FELT-0212 (s47.attention.Felt): what was earned where is kept with the save (optional), falls with the number, and an older save has none
 {
  FS47Attention A(nullptr);A.Begin(S47J::FObj());
  A.TestSet(30);A.EarnedBy.Add(TEXT("the Alderete place"),6.);A.EarnedBy.Add(TEXT("out there"),1.);
  FS47Attention B(nullptr);B.Begin(A.Save());
  FS47Attention Old(nullptr);const S47J::FObj OldSave=A.Save();OldSave->RemoveField(TEXT("earned"));Old.Begin(OldSave);
  const double Was=B.EarnedBy.FindRef(TEXT("the Alderete place"));const int32 Places=B.EarnedBy.Num();
  const FString Named=TieBackPlace(B.EarnedBy);
  B.FallNight=1;B.FallBy(6*3600.);
  Check(Was==6.&&Places==2&&Named==TEXT("the Alderete place")&&Old.EarnedBy.Num()==0&&Old.Score()==A.Score()&&B.EarnedBy.FindRef(TEXT("the Alderete place"))<Was&&B.EarnedBy.FindRef(TEXT("out there"))<1.,
   TEXT("FELT: the places it was earned at come back from the save and fall as it does; an older save loads as before with none"));
  FS47Attention Calm(nullptr);Calm.Begin(S47J::FObj());
  Check(!S47J::Has(Calm.Save(),TEXT("earned"))&&Calm.FeltSteps()==0,TEXT("FELT: nothing earned, nothing written"));
 }
 return OK;
}
