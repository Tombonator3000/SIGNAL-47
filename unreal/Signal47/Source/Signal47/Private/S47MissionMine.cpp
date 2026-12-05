// MISSION-ESPERANZA-20261116: «The cold air at the Esperanza mine» (S47MissionMine.h).
#include "S47MissionMine.h"
#include "S47MissionAlderete.h"
#include "S47Main.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47Places.h"
#include "S47OpenLand.h"
#include "S47SaroKnows.h"
#include "S47Web.h"
#include "S47World.h"
#include "S47Walker.h"
#include "S47UI.h"
#include "S47Audio.h"
#include "S47FieldRadio.h"
#include "S47Happenings.h"
#include "S47Predecessor.h"
#include "S47Script.h"
#include "S47Dossier.h"
#include "HAL/IConsoleManager.h"

// TOMTEST-20261125 (Tom, 0.9.208, day 5 09:26: "was at the mine with the fix point, and now what? nothing happens?"): every scene of a
// mission starts only at night (FS47MissionScene::bNightOnly), and the row said "Go and look" with no word of the hour, so a visit by
// day had nothing at all. 1: the mouth (the draught, the boards) comes by day too, and says to come back after dark for the watch; the
// watch's row says so by day; the watch itself stays the night's. 0 = old (the mouth at night only, the rows as before).
static TAutoConsoleVariable<int32> CVarS47MissionMineDay(TEXT("s47.mission.MineDay"),1,TEXT("TOMTEST-20261125: 1 the Esperanza mine's mouth (draught, boards) comes by day as well and says to come back after dark for the watch; the watch's row says so by day. 0 = old: nothing at the mine by day."),ECVF_Default);

DEFINE_LOG_CATEGORY_STATIC(LogS47MissionMine,Log,All);

namespace S47MMine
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
 constexpr double WatchSeconds=22;
 // The words, in one place (the self-test reads them all).
 namespace Say
 {
  const TCHAR* RowSignal=TEXT("Line shack: listen there for a fix on the ticks in threes, or wait for the SARO log (no field credit)");
  const TCHAR* RowMine=TEXT("Esperanza mine: the fix points at the adit on the west side. Go and look");
  const TCHAR* RowWatch=TEXT("Esperanza mine: watch the adit from a little way off, out of its draught");
  const TCHAR* RowWatchUp=TEXT("Esperanza mine: something in the adit. Stay where you are and watch");
  const TCHAR* RowReport=TEXT("SARO: hand in the Esperanza field report");
  const TCHAR* Opens=TEXT("SARO LOG / Ticks in threes off the main beam, low on the west side, toward the line shack. A fix there would say where they point. Marked on your map.");
  const TCHAR* DaleOpens=TEXT("Your log has ticks out west again. Threes. Go out to the line shack and listen, if you want the pay. Not further than you have to.");
  const TCHAR* Shack=TEXT("At the line shack the walkie picks up the ticks, three and a gap, three and a gap. The fix points on west, to the Esperanza mine. Circled on your map. Nothing more to do at the shack.");
  // R9A-20261117 (paper-play critic 9): back at a line shack looked at on an earlier day (place_shack's day before today's: never the
  // look of this same visit), its door-frame tally has moved on by one; the shack's own words then say four (FS47Places::ShackFinding)
  FString ShackWords(bool bSeenBefore){return FString(Shack)+(bSeenBefore?FS47Places::ShackTallyUp():TEXT(""));}
  // Pure: seen on an earlier day. FoundDay: the finding's day (0: an older save's finding with no day, kept before), -1: not found.
  bool SeenBefore(int32 FoundDay,int32 Today){return FoundDay>=0&&FoundDay<Today;}
  FString Log(const FString& At){return FString::Printf(TEXT("SARO LOG / %s: ticks in threes, twice. The fix points on west, to the Esperanza mine. Circled on your map. No field credit."),*At);}
  const TCHAR* Mouth=TEXT("Cold air comes out of the adit, steady as a fan. The boards are stacked neat beside it, the way somebody left them. Watch it from a little way off, out of the draught.");
  const TCHAR* MouthFile=TEXT(" April's file put a bearing on this hillside.");
  const TCHAR* MouthDay=TEXT(" By daylight there is nothing more to it. Come back after dark and watch it from a little way off.");
  const TCHAR* RowWatchDay=TEXT("Esperanza mine: come back after dark and watch the adit from a little way off, out of its draught");
  const TCHAR* Hum=TEXT("A hum from the adit, low, more in the ground than in the air.");
  const TCHAR* Breath=TEXT("Three breaths of cold air out of the adit, a second apart. The brush in front of it lies down and gets up again.");
  const TCHAR* Light=TEXT("Deep in the adit, a light. Three times. Then dark, and the air stops.");
  const TCHAR* Done=TEXT("The mine is quiet. Nothing comes out. You can go.");
  const TCHAR* Left=TEXT("You leave the adit behind. The cold air keeps coming.");
  const TCHAR* Dawn=TEXT("First light. The adit is only a hole in a hill.");
  FString Report(int32 Night,const FString& Follow,bool bWatched,bool bFile,const FString& Boards=FString())
  {
   FString T=FString::Printf(TEXT("FIELD REPORT / ESPERANZA MINE / NIGHT %d\nSTATUS: COMPLETE\n"),Night);
   T+=FString::Printf(TEXT("Signal: ticks in threes on the log, traced from the line shack to the Esperanza mine. %s\n"),*Follow);
   T+=TEXT("Mine: a steady draught out of the adit, colder than the night. The boards stacked by the mouth.\n");
   if(bWatched)T+=TEXT("Watched from off the mouth: a hum, three breaths of air, a light deep in the adit in threes. Nothing came out.\n");
   if(bFile)T+=TEXT("The mine lies on the bearing in April's night file, copy 2.\n");
   T+=Boards; // LOOP-R5A-20261117: the pencil on the boards, when it was found
   T+=TEXT("Filed. Not entered: not alone, not at night.");
   return T;
  }
  const TCHAR* Filed=TEXT("Field report filed: Esperanza mine.");
 }
}

const FS47MissionDef& FS47MissionMine::Def()
{
 static const FS47MissionDef D=[]
 {
  using namespace S47MMine::Say;
  FS47MissionDef Out;Out.Id=TEXT("esperanza");Out.Title=TEXT("The cold air at the Esperanza mine");Out.FirstPhase=TEXT("signal");
  Out.Phases={
   {TEXT("signal"),RowSignal,TEXT("shack"),TEXT("listen for a fix")},
   {TEXT("mine"),RowMine,TEXT("mine"),TEXT("the fix points here")},
   {TEXT("watch"),RowWatch,TEXT("vantage"),TEXT("watch the adit from here")},
   {TEXT("report"),RowReport,TEXT("saro"),TEXT("hand in the report")},
   {TEXT("done"),FString(),FString(),FString()}};
  const auto Add=[&Out](const TCHAR* Id,TArray<FString> Phases,const TCHAR* Anchor,double Radius,double Leave,double Seconds,bool bDramatic,const TCHAR* Then)->FS47MissionScene&
  {FS47MissionScene S;S.Id=Id;S.Phases=MoveTemp(Phases);S.Anchor=Anchor;S.Radius=Radius;S.Leave=Leave;S.Seconds=Seconds;S.bDramatic=bDramatic;S.Then=Then;return Out.Scenes.Add_GetRef(MoveTemp(S));};
  Add(TEXT("followup_shack"),{TEXT("signal")},TEXT("shack"),40,140,5,false,TEXT("mine")).bOnce=true;
  Add(TEXT("followup_log"),{TEXT("signal")},TEXT("saro"),60,160,1,false,TEXT("mine")).bOnce=true;
  {FS47MissionScene& MouthSc=Add(TEXT("mouth"),{TEXT("mine")},TEXT("mine"),25,90,4,false,TEXT("watch"));MouthSc.bOnce=true;MouthSc.bNightOnly=false;} // (TOMTEST-20261125: by day too; s47.mission.MineDay 0 holds it to the night in the Gate)
  Add(TEXT("watch"),{TEXT("watch")},TEXT("vantage"),9,45,S47MMine::WatchSeconds,true,TEXT("report"));
  Out.LastPhase=TEXT("done");
  Out.Places={{TEXT("shack"),{TEXT("followup")}},{TEXT("mine"),{TEXT("mouth"),TEXT("watch")}}};
  return Out;
 }();
 return D;
}

void FS47MissionMine::Begin(const S47J::FObj& Saved){St.Load(Saved,Def());bOn=true;bReportArmed=false;Beat=0;RetryOpeningIn=0;}
void FS47MissionMine::Stop(){bOn=false;St.Active.Empty();St.Pending.Empty();Beat=0;}

bool FS47MissionMine::AnchorAt(const FString& A,FVector2D& Out) const
{
 if(A==TEXT("saro")){Out=S47MMine::SaroRoad;return true;}
 const bool bVantage=A==TEXT("vantage");
 const FString Place=bVantage?FString(TEXT("mine")):A;
 const FS47Places::FDef* D=FS47Places::Def(Place);if(!D)return false;
 double X=D->X,Z=D->Z;
 if(M&&M->Freeform&&M->Freeform->Places)M->Freeform->Places->Spot(Place,X,Z);
 Out=FVector2D(X,Z)+(bVantage?VantageOff():FVector2D::ZeroVector);
 return true;
}
bool FS47MissionMine::RoadPos(FVector2D& Out) const
{
 if(!M||!M->Player||!M->Web)return false;double X=0,Z=0;
 if(!S47OpenLand::RoadOf(M->Web->Area(),M->Player->Pos.X,M->Player->Pos.Z,X,Z))return false;
 Out=FVector2D(X,Z);return true;
}
bool FS47MissionMine::Near(const FString& A,double R) const
{
 FVector2D P,At;if(!RoadPos(P)||!AnchorAt(A,At))return false;
 if(A==TEXT("saro")&&M->Web->Area()!=S47MMine::Saro)return false;
 return FVector2D::Distance(P,At)<=R;
}
bool FS47MissionMine::InSaroRoom() const
{
 return M&&M->Web&&M->Player&&M->Web->Area()==S47MMine::Saro&&M->Web->Rect(TEXT("room.bounds")).Contains(M->Player->Pos);
}

bool FS47MissionMine::LogGate(double Clock,int32 Night,int32 OpenedNight)
{
 return S47MMine::NightHour(Clock)>=(Night<=OpenedNight?LogFirstNight:LogLater);
}

void FS47MissionMine::Step(double Dt,int32 AldLevel,int32 AldNight)
{
 if(!bOn||!M||!M->Freeform||!M->Freeform->Active()||!FMath::IsFinite(Dt)||Dt<0)return;
 const double Clock=M->Freeform->Clock();
 FS47MissionFacts F;F.Clock=Clock;F.Night=FS47FreeformSession::NightOf(Clock);F.bNight=S47MMine::IsNight(Clock);
 F.bDriving=M->World&&M->World->bDriving;
 F.bOpen=!M->Freeform->InTutorial()&&Opens(M->Freeform->Seed(),F.Night,S47MMine::NightHour(Clock),AldLevel,AldNight);
 F.bBusy=M->Freeform->Director&&M->Freeform->Director->OtherDramaticHere(); // MISSION-WAIT-PLACE-20261117
 F.Near=[this](const FString& A,double R){return Near(A,R);};
 F.Gate=[this,Clock,Night=F.Night](const FS47MissionScene& Sc)->bool
 {
  if(Sc.Id==TEXT("followup_log"))return LogGate(Clock,Night,int32(St.Var(TEXT("openNight"),Night)));
  if(Sc.Id==TEXT("mouth")&&CVarS47MissionMineDay.GetValueOnGameThread()==0&&!S47MMine::IsNight(Clock))return false; // (old: the night's only)
  return true;
 };
 const FString PhaseWas=St.Phase;
 FString Sc;const ES47MissionStep R=S47Mission::Step(Def(),St,F,Dt,Sc);
 if(PhaseWas.IsEmpty()&&!St.Phase.IsEmpty())
 {
  St.Vars.Add(TEXT("openNight"),F.Night);
  UE_LOG(LogS47MissionMine,Display,TEXT("S47 mission esperanza: opens (night %d, %s; Alderete's report night %d)"),F.Night,*S47MMine::Clock(Clock),AldNight);
  auto& Session=*M->Freeform;
  const bool bTaskOpen=Session.Predecessor&&Session.Predecessor->TaskOpen(Clock);
  const bool bLandingFirst=F.Night==3&&Session.Happenings&&Session.Happenings->LandingRumorDue(Clock);
  if(bLandingFirst)St.Vars.Add(TEXT("landingFirst"),1);
  if(bTaskOpen||bLandingFirst)Toast(TEXT("SIDE LEAD / Ticks in threes toward the line shack. The field fix pays. Marked on your map."),8);
  else Toast(S47MMine::Say::Opens,8);
 }
 TryOpeningCall(Dt,F);
 switch(R)
 {
 case ES47MissionStep::Started:Begun(Sc);break;
 case ES47MissionStep::Ended:Ended(Sc,true);break;
 case ES47MissionStep::Interrupted:
  if(Sc==TEXT("watch"))Toast(F.bNight?S47MMine::Say::Left:S47MMine::Say::Dawn,5);
  Ended(Sc,false);break;
 default:break;
 }
 if(St.Active==TEXT("watch"))Scene();
 Report();
 if(St.Phase!=PhaseWas){UE_LOG(LogS47MissionMine,Display,TEXT("S47 mission esperanza: phase %s -> %s"),*PhaseWas,*St.Phase);M->RequestAutosave();}
}
bool FS47MissionMine::IsLineShackRow(const FString& Row){return Row==S47MMine::Say::RowSignal;}
bool FS47MissionMine::LandingOwnsOpening(int32 Night) const
{
 return bOn&&St.Phase==TEXT("signal")&&St.Var(TEXT("openNight"))==Night&&St.Has(TEXT("landingFirst"))&&!St.Has(TEXT("openingHeard"));
}
void FS47MissionMine::TryOpeningCall(double Dt,const FS47MissionFacts& F)
{
 if(!F.bNight||St.Phase!=TEXT("signal")||!St.Active.IsEmpty()||St.Has(TEXT("openingHeard"))||!M->FieldRadio)return;
 RetryOpeningIn-=Dt;
 if(RetryOpeningIn>0)return;
 RetryOpeningIn=2;
 auto& Session=*M->Freeform;
 if(Session.Predecessor&&Session.Predecessor->Ask().Kind==TEXT("shack"))
 {
  // Older saves can retain the delivered shack task after the queue released it.
  St.Vars.Add(TEXT("openingHeard"),1);
  M->RequestAutosave();
  return;
 }
 if(Session.Predecessor&&Session.Predecessor->TaskOpen(F.Clock))return;
 if(LandingOwnsOpening(F.Night)&&Session.Happenings&&Session.Happenings->LandingRumorDue(F.Clock))return;
 FVector2D Shack;
 if(!AnchorAt(TEXT("shack"),Shack))return;
 auto Ask=FS47Predecessor::AskAt(M,TEXT("shack"),TEXT("shack"),true,Shack.X,Shack.Y,40);
 Ask.Title=TEXT("the line shack");Ask.bFieldLead=true;
 const TWeakObjectPtr<US47Main> Main=M;
 const double OpenNight=St.Var(TEXT("openNight"));
 M->FieldRadio->TryLeadMessage(FString(TEXT("DALE: "))+S47MMine::Say::DaleOpens,[Main,OpenNight,Ask]
 {
  if(!Main.IsValid()||!Main->Freeform||!Main->Freeform->Director)return;
  const FS47Missions* Missions=Main->Freeform->Director->Mission();
  FS47MissionMine* Mine=Missions?Missions->Mine():nullptr;
  if(!Mine||!Mine->bOn||Mine->St.Phase!=TEXT("signal")||Mine->St.Var(TEXT("openNight"))!=OpenNight||Mine->St.Has(TEXT("openingHeard")))return;
  Mine->St.Vars.Add(TEXT("openingHeard"),1);
  FS47Predecessor::NoteAsk(Main.Get(),Ask);
  Main->RequestAutosave();
 });
}
void FS47MissionMine::Begun(const FString& Sc)
{
 UE_LOG(LogS47MissionMine,Display,TEXT("S47 mission esperanza: scene %s starts at %s"),*Sc,*S47MMine::Clock(M->Freeform->Clock()));
 Beat=0;
 if((Sc==TEXT("followup_shack")||Sc==TEXT("followup_log"))&&M->Audio)
 {
  for(int32 I=0;I<3;++I)M->Audio->Beep(2100.f,.012f,.05f,.4f+I*.35f);
  for(int32 I=0;I<3;++I)M->Audio->Beep(2100.f,.012f,.05f,2.0f+I*.35f);
 }
 M->RequestAutosave();
}
void FS47MissionMine::Ended(const FString& Sc,bool bWhole)
{
 const double Now=M->Freeform->Clock();const int32 Night=FS47FreeformSession::NightOf(Now);
 UE_LOG(LogS47MissionMine,Display,TEXT("S47 mission esperanza: scene %s %s at %s (phase %s)"),*Sc,bWhole?TEXT("ends"):TEXT("interrupted"),*S47MMine::Clock(Now),*St.Phase);
 if(!bWhole){Beat=0;return;}
 if(Sc==TEXT("followup_shack")||Sc==TEXT("followup_log"))
 {
  const bool bField=Sc==TEXT("followup_shack");
  FS47MissionEvidence E;E.Id=TEXT("followup");E.Kind=bField?TEXT("field"):TEXT("log");E.Night=Night;E.Clock=Now;E.Where=bField?TEXT("shack"):TEXT("saro");St.Note(E);
  const FString Words=bField?S47MMine::Say::ShackWords(S47MMine::Say::SeenBefore(M->Freeform->HasFinding(TEXT("place_shack"))?M->Freeform->FindingDay(TEXT("place_shack")):-1,M->Freeform->Day())):S47MMine::Say::Log(S47MMine::Clock(Now));
  Toast(Words,8);Record(TEXT("esperanza-followup"),Words);
 }
 if(Sc==TEXT("mouth"))
 {
  const bool bFile=M->Freeform->SaroKnows&&M->Freeform->SaroKnows->State().BearingDay>0;
  const bool bDay=!S47MMine::IsNight(Now)&&CVarS47MissionMineDay.GetValueOnGameThread()!=0;
  const FString Words=FString(S47MMine::Say::Mouth)+(bFile?S47MMine::Say::MouthFile:TEXT(""))+(bDay?S47MMine::Say::MouthDay:TEXT(""));
  Toast(Words,8);Record(TEXT("esperanza-mouth"),Words);
 }
 if(Sc==TEXT("watch")){Toast(S47MMine::Say::Done,5);FS47MissionEvidence E;E.Id=TEXT("watched");E.Kind=TEXT("field");E.Night=Night;E.Clock=Now;E.Where=TEXT("vantage");St.Note(E);}
 Beat=0;M->RequestAutosave();
}
void FS47MissionMine::Scene()
{
 const double T=St.ActiveAge;
 FVector2D Mine;const bool bAt=AnchorAt(TEXT("mine"),Mine);
 const auto Low=[this](float Hz,float Gain,float Len){if(M->Audio)M->Audio->Beep(Hz,Len,Gain);};
 if(Beat<1&&T>=2){Beat=1;Low(70.f,.05f,2.5f);Toast(S47MMine::Say::Hum,5);}
 if(Beat<2&&T>=8){Beat=2;if(M->Audio)for(int32 I=0;I<3;++I)M->Audio->Beep(110.f,.4f,.04f,float(I));Toast(S47MMine::Say::Breath,6);}
 if(Beat<3&&T>=14){Beat=3;Toast(S47MMine::Say::Light,6);UE_LOG(LogS47MissionMine,Display,TEXT("S47 mission esperanza: the light in the adit (%s)"),bAt?TEXT("at the mine"):TEXT("?"));}
}
void FS47MissionMine::Report()
{
 if(!InSaroRoom()){bReportArmed=true;return;} // as Alderete's: coming back in files it, being loaded in does not
 if(!bReportArmed||!St.Active.IsEmpty()||St.Phase!=TEXT("report"))return;
 const double Now=M->Freeform->Clock();const int32 Night=FS47FreeformSession::NightOf(Now);
 const FS47MissionEvidence* F=St.Find(TEXT("followup"));
 const FString Follow=!F?FString(TEXT("No fix on file.")):F->Kind==TEXT("field")?FString::Printf(TEXT("Fix measured in the field at the line shack, %s."),*S47MMine::Clock(F->Clock))
  :FString::Printf(TEXT("Fix in the SARO log, %s. No field credit."),*S47MMine::Clock(F->Clock));
 const bool bFile=M->Freeform->SaroKnows&&M->Freeform->SaroKnows->State().BearingDay>0;
 const FString Boards=M->Freeform->SaroKnows&&M->Freeform->SaroKnows->MineFound()?FS47SaroKnows::MineReportLine(M->Freeform->SaroKnows->BackBearing()):FString(); // LOOP-R5A-20261117
 {const bool bNew=!M->Freeform->HasFinding(TEXT("esperanza-report"));Record(TEXT("esperanza-report"),S47MMine::Say::Report(Night,Follow,St.Find(TEXT("watched"))!=nullptr,bFile,Boards));if(bNew)M->Freeform->MissionFiled(TEXT("The Esperanza report"));} // FEEL-TIERS-20261117
 St.ReportLevel=2;St.ReportNight=Night;St.Phase=TEXT("done");
 FString Pay;
 if(St.Credit(TEXT("mission.esperanza.report")))
 {
  FS47FreeformSession::EFieldPay Why=FS47FreeformSession::EFieldPay::Paid;
  const int32 Paid=M->Freeform->EarnFieldFor(ReportPay,TEXT("field report"),TEXT("mission.esperanza"),TEXT("report"),&Why);
  Pay=TEXT(" ")+FS47FreeformSession::FieldPayLine(Paid,Why);
 }
 Toast(FString(S47MMine::Say::Filed)+Pay,7);
 UE_LOG(LogS47MissionMine,Display,TEXT("S47 mission esperanza: report filed, night %d"),Night);
 M->RequestAutosave();
}
bool FS47MissionMine::HoldsSlot() const
{
 if(!bOn||!M||!M->Freeform||St.Active.IsEmpty())return false;
 FS47MissionFacts F;F.bDriving=M->World&&M->World->bDriving;F.Near=[this](const FString& A,double R){return Near(A,R);};
 return S47Mission::HoldsSlot(Def(),St,F);
}
void FS47MissionMine::EndForRest()
{
 if(St.Active.IsEmpty()||!M||!M->Freeform)return;
 const FString Was=St.Active;S47Mission::End(Def(),St,false,FS47FreeformSession::NightOf(M->Freeform->Clock()));Ended(Was,false);
}
TArray<TPair<FString,bool>> FS47MissionMine::Rows() const
{
 TArray<TPair<FString,bool>> Out;
 if(!bOn||St.Phase.IsEmpty())return Out;
 if(St.Active==TEXT("watch")){Out.Add({S47MMine::Say::RowWatchUp,false});return Out;}
 if(St.Phase==TEXT("watch")&&M&&M->Freeform&&!S47MMine::IsNight(M->Freeform->Clock())&&CVarS47MissionMineDay.GetValueOnGameThread()!=0){Out.Add({S47MMine::Say::RowWatchDay,false});return Out;} // TOMTEST-20261125
 if(const FS47MissionPhase* P=Def().Phase(St.Phase))if(!P->Row.IsEmpty())Out.Add({P->Row,false});
 return Out;
}
bool FS47MissionMine::Mark(double& X,double& Z,FString& Text) const
{
 if(!bOn||St.Phase.IsEmpty())return false;
 const FS47MissionPhase* P=Def().Phase(St.Phase);if(!P||P->Mark.IsEmpty())return false;
 FVector2D At;if(!AnchorAt(P->Mark,At))return false;
 X=At.X;Z=At.Y;Text=P->MarkText;return true;
}
TArray<FString> FS47MissionMine::HeldPlaces(int32 Night) const{return bOn?S47Mission::HeldPlaces(Def(),St,Night):TArray<FString>();}
void FS47MissionMine::Toast(const FString& Text,double Secs) const{if(M&&M->UI)M->UI->Toast(Text,float(Secs));}
void FS47MissionMine::Record(const FString& Key,const FString& Text) const{if(M&&M->Freeform&&!M->Freeform->HasFinding(Key))M->Freeform->RecordEvidence(Key,Text);}

bool FS47MissionMine::SelfTest(TArray<FString>& Lines)
{
 bool bAll=true;
 const auto Check=[&](bool b,const FString& What){bAll&=b;Lines.Add(FString::Printf(TEXT("%s S47MissionMine: MISSION-ESPERANZA-20261116 %s"),b?TEXT("PASS"):TEXT("FAIL"),*What));};
 const FS47MissionDef& D=Def();
 {
  bool bLinks=D.Phase(D.FirstPhase)!=nullptr&&D.Phase(D.LastPhase)!=nullptr;
  for(const FS47MissionScene& S:D.Scenes){for(const FString& P:S.Phases)bLinks&=D.Phase(P)!=nullptr;bLinks&=S.Then.IsEmpty()||D.Phase(S.Then)!=nullptr;}
  bool bPlaces=FS47Places::Def(TEXT("mine"))&&FS47Places::Def(TEXT("shack"))&&FCString::Strcmp(FS47SaroKnows::BearingPlace,TEXT("mine"))==0;
  for(const FS47MissionPlace& P:D.Places)bPlaces&=FS47Places::Def(P.Id)!=nullptr;
  Check(bLinks&&bPlaces&&D.Id!=FS47Missions::Def().Id,TEXT("its own name; every scene's phases are its own; signal, place, vantage, report at the shack and the Esperanza mine, the place April's file points at"));
 }
 { // the prerequisite: Alderete's report filed, the night after it, night 3 to 5 by the seed at the earliest, from 20:00
  bool bGate=true,bRange=true;
  for(int32 Seed=-30;Seed<=30;++Seed)
  {
   const int32 N0=OpenNight(Seed);bRange&=N0>=3&&N0<=5;
   bGate&=!Opens(Seed,N0,22,0,0)&&!Opens(Seed,N0+2,22,0,0);      // no report: never
   bGate&=!Opens(Seed,N0-1,22,1,1)&&Opens(Seed,N0,22,1,1)&&Opens(Seed,N0,22,2,1); // too early, then on its night
   bGate&=!Opens(Seed,N0,22,1,N0)&&Opens(Seed,N0+1,22,1,N0);    // not the night the report is filed, the next
   bGate&=!Opens(Seed,N0,19.5,1,1)&&Opens(Seed,N0,25,1,1)&&!Opens(Seed,N0,31,1,1); // the night's hours from 20:00
  }
  Check(bGate&&bRange,TEXT("it opens only after Alderete's report is filed (provisional or complete), the night after it, on night 3 to 5 by the seed at the earliest, from 20:00"));
 }
 { // a whole run on the data, in order: closed, opened, the fix at the shack, the mine, the vantage (interrupted once), the report
  FS47MissionState S;FS47MissionFacts F;F.bOpen=false;F.bNight=true;F.Night=4;FString Where=TEXT("road");
  F.Near=[&Where](const FString& A,double){return A==Where;};
  FString Sc;
  S47Mission::Step(D,S,F,.1,Sc);bool b=S.Phase.IsEmpty();
  F.bOpen=true;S47Mission::Step(D,S,F,.1,Sc);b&=S.Phase==TEXT("signal");
  Where=TEXT("mine");S47Mission::Step(D,S,F,.1,Sc);b&=S.Active.IsEmpty()&&S.Phase==TEXT("signal"); // out of order: nothing
  Where=TEXT("shack");S47Mission::Step(D,S,F,.1,Sc);b&=S.Active==TEXT("followup_shack");S47Mission::Step(D,S,F,6,Sc);b&=S.Phase==TEXT("mine");
  Where=TEXT("vantage");S47Mission::Step(D,S,F,.1,Sc);b&=S.Active.IsEmpty(); // the vantage before the mouth: nothing
  Where=TEXT("mine");S47Mission::Step(D,S,F,.1,Sc);b&=S.Active==TEXT("mouth");S47Mission::Step(D,S,F,5,Sc);b&=S.Phase==TEXT("watch");
  Where=TEXT("vantage");F.bBusy=true;b&=S47Mission::Step(D,S,F,.1,Sc)==ES47MissionStep::Waiting;F.bBusy=false;
  S47Mission::Step(D,S,F,.1,Sc);b&=S.Active==TEXT("watch");
  Where=TEXT("road");b&=S47Mission::Step(D,S,F,.1,Sc)==ES47MissionStep::Interrupted&&S.Phase==TEXT("watch");
  Where=TEXT("vantage");S47Mission::Step(D,S,F,.1,Sc);b&=S.Active==TEXT("watch");S47Mission::Step(D,S,F,S47MMine::WatchSeconds+1,Sc);b&=S.Phase==TEXT("report");
  const FS47MissionState Back=[&]{FS47MissionState X;X.Load(S47J::Read(S47J::Write(S.Save())),D);return X;}();
  b&=Back.Phase==TEXT("report")&&Back.Has(TEXT("followup_shack"))&&Back.Var(TEXT("openNight"),-1)==-1;
  const TArray<FString> Held=S47Mission::HeldPlaces(D,S,4);b&=Held.Contains(TEXT("mine"))&&Held.Contains(TEXT("shack"));
  S.Phase=TEXT("done");b&=S47Mission::HeldPlaces(D,S,5).IsEmpty()&&S47Mission::HeldPlaces(D,S,4).Contains(TEXT("mine"));
  Check(b,TEXT("in order only: opens, the fix at the shack, the mouth, the vantage (it waits for a dramatic event, is interrupted by leaving and comes again), then the report; kept over a save; the mine and the shack held from random events while open and the night it was there"));
 }
 { // the log instead of the shack: from 02:00 the night it opened (the gate's hours), later nights 21:00
  FS47MissionState S;FS47MissionFacts F;F.bOpen=F.bNight=true;F.Night=4;F.Near=[](const FString& A,double){return A==TEXT("saro");};
  // LOOP-R3C-20261116: the game's own gate (LogGate, on the clock and the night it opened), not a stand-in
  const double Day=86400.;double Clock=3*Day+23*3600.; // night 4: 23:00, then 02:30 the next morning
  F.Gate=[&](const FS47MissionScene& Sc){return Sc.Id!=TEXT("followup_log")||LogGate(Clock,F.Night,4);};
  FString Sc;S47Mission::Step(D,S,F,.1,Sc);S47Mission::Step(D,S,F,.1,Sc);bool b=S.Active.IsEmpty()&&S.Phase==TEXT("signal");
  Clock=4*Day+2.5*3600.;S47Mission::Step(D,S,F,.1,Sc);S47Mission::Step(D,S,F,2,Sc);b&=S.Phase==TEXT("mine")&&S.Has(TEXT("followup_log"))&&!S.Has(TEXT("followup_shack"));
  // a later night: from 21:00, not before; the night it opened, 01:59 is still too early
  const bool bLater=!LogGate(5*Day+20.5*3600.,5,4)&&LogGate(5*Day+21.25*3600.,5,4)&&LogGate(6*Day+1*3600.,5,4)&&!LogGate(4*Day+1.98*3600.,4,4)&&!LogGate(3*Day+23.9*3600.,4,4);
  Check(b&&bLater,TEXT("a player who stays at SARO gets the fix in the log, not before 02:00 the night it opened, from 21:00 on later nights (the game's gate)"));
 }
 { // the words
  using namespace S47MMine::Say;
  TArray<FString> All;
  for(const TCHAR* W:{RowSignal,RowMine,RowWatch,RowWatchUp,RowReport,S47MMine::Say::Opens,DaleOpens,Shack,Mouth,Hum,Breath,Light,Done,Left,Dawn,Filed,RowWatchDay})All.Add(W);
  All.Add(FString(Mouth)+MouthDay);
  All.Add(Log(TEXT("02:10")));All.Add(FString(Mouth)+MouthFile);All.Add(ShackWords(true));All.Add(S47MMine::Say::Report(4,TEXT("Fix."),true,true));
  bool bLint=true;FString Why;
  for(const FString& T:All)
  {
   if(const FString L=S47Script::LintText(T);!L.IsEmpty()){bLint=false;Why=L;}
   for(const TCHAR* W:{TEXT("Reyes"),TEXT("47"),TEXT("alien"),TEXT("UFO"),TEXT("taken"),TEXT("government")})if(T.Contains(W))bLint=false,Why=W;
  }
  Check(bLint,Why.IsEmpty()?FString(TEXT("every word keeps to Freeform's limits: no name for the one before, no 47, nothing said of what it is")):TEXT("a word over the line: ")+Why);
  const FS47Places::FDef* ShackDef=FS47Places::Def(TEXT("shack"));
  Check(ShackWords(false)==Shack&&ShackWords(true).StartsWith(Shack)&&ShackWords(true).Contains(TEXT("door frame"))&&ShackDef&&FString(ShackDef->Finding).Contains(TEXT("tally on the door frame"))&&FString(ShackDef->Finding).Contains(TEXT("stops at three"))
   &&S47Dossier::LintWords({ShackWords(true),FS47Places::ShackFinding(true)}).IsEmpty()&&SeenBefore(2,3)&&SeenBefore(0,3)&&!SeenBefore(3,3)&&!SeenBefore(-1,3)
   &&FS47Places::ShackFinding(true).Contains(TEXT("has four now"))&&!FS47Places::ShackFinding(true).Contains(TEXT("stops at three"))&&FS47Places::ShackFinding(false)==ShackDef->Finding,
   TEXT("R9A 9: at a line shack looked at on an earlier day (never this same visit), the tally on its door frame is up by one, and the shack then says four"));
 }
 return bAll;
}
