// SCEN-WATERTANK-20261121: «The water tank on the old grade», scenario F (S47MissionTank.h).
#include "S47MissionTank.h"
#include "S47MissionAlderete.h"
#include "S47MissionMine.h"
#include "S47AlienKinds.h"
#include "S47Ambience.h"
#include "S47Audio.h"
#include "S47CreatureClips.h"
#include "S47Dossier.h"
#include "S47EventPlaces.h"
#include "S47FarmSite.h"
#include "S47FieldRadio.h"
#include "S47Flashlight.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47Happenings.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47OpenLand.h"
#include "S47NightRhythm.h"
#include "S47Rhythm.h"
#include "S47Places.h"
#include "S47Radio.h"
#include "S47Script.h"
#include "S47Taken.h"
#include "S47Tape.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "HAL/IConsoleManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47MissionTank,Log,All);

namespace S47MTank
{
 TAutoConsoleVariable<int32> CvTank(TEXT("s47.scen.WaterTank"),1,TEXT("Scenario F, the water tank on the old grade (ALIEN_SCENARIOS_20261121): 1 a planned mission on night 15 to 17 by the seed (to 21), from 21:00 a bearing toward the tank (or the Baca windmill, or the San Isidro cemetery), the rim looked at, and after 03:00 the Tall One sitting at the rim: lamp on it first and it freezes. Its visit asks the rhythm (one danger a night) and any taking the gate. 0 never opens it."));
 constexpr uint32 SaltPlace=0x54414e4bu;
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
 const TCHAR* const SigKey=TEXT("tank_signature");
 // The words, in one place (the self-test reads them all).
 namespace Say
 {
  FString Where(const FString& P)
  {
   if(P==TEXT("windmill"))return TEXT("the Baca windmill");
   if(P==TEXT("cemetery"))return TEXT("the San Isidro cemetery");
   return TEXT("the water tank on the old grade");
  }
  FString Rim(const FString& P){return P==TEXT("windmill")?TEXT("the windmill's stock tank"):P==TEXT("cemetery")?TEXT("the cemetery wall"):TEXT("the tank's rim");}
  FString RowSignal(const FString& P){return FString::Printf(TEXT("Slow low pulses on the log, toward %s. Get near it and listen, or wait for the SARO log (no field credit)"),*Where(P));}
  FString RowPlace(const FString& P){return FString::Printf(TEXT("%s: the fix points there. Look it over, any hour"),*Where(P));}
  FString RowWait(const FString& P){return FString::Printf(TEXT("%s: be there after three, on foot, with the lamp"),*Where(P));}
  const TCHAR* RowWaitUp=TEXT("Something is there. Lamp on it first. Then back off");
  const TCHAR* RowReport=TEXT("SARO: hand in the water tank report");
  FString Opens(const FString& P,bool bTally)
  {
   FString T=FString::Printf(TEXT("SARO LOG / A slow low pulse under the noise, a few to the minute, and a creak like metal working. The bearing runs out to %s. Marked on your map."),*Where(P));
   if(bTally&&P==TEXT("tank"))T+=TEXT(" The same tank the ranch tally book keeps naming, with clock times after dark.");
   return T;
  }
  const TCHAR* DaleOpens=TEXT("That slow low one on your log. If you go out for it, go after three, and take the big lamp. Whatever you find, the lamp goes on it first. Not the camera. The lamp.");
  FString Follow(const FString& P){return FString::Printf(TEXT("The walkie catches it here: a slow deep pulse, a breath of hiss, a creak. The fix closes on %s. Circled on your map."),*Where(P));}
  FString Log(const FString& At,const FString& P){return FString::Printf(TEXT("SARO LOG / %s: the slow pulses again, steady. The fix closes on %s. Circled on your map. No field credit."),*At,*Where(P));}
  FString RimWords(const FString& P)
  {
   if(P==TEXT("tank"))return TEXT("No prints at the rim, not one, in any direction, and the dust round it is soft enough to take a bird's. The water has a skin on it, unbroken. Whatever keeps this tank does not drink from it.");
   return FString::Printf(TEXT("No prints by %s, in any direction, though the dust would take them. Nothing has stood here. It feels as if something has."),*Rim(P));
  }
  const TCHAR* RimLater=TEXT(" Come back after three.");
  const TCHAR* Geiger=TEXT("Held over the rim, the counter climbs and stays up, half as much again as the ground a few steps off.");
  const TCHAR* Pulse=TEXT("A deep pulse, more in the ground than in the air. Out past the tank, metal creaks.");
  const TCHAR* Birds=TEXT("Birds go up out of the dark all at once, close, and away. Then nothing.");
  const TCHAR* Still=TEXT("The wind has stopped. The creak has not.");
  FString Sat(const FString& P){return FString::Printf(TEXT("Something long is sitting at %s, folded up, its knees higher than its head. It is facing me."),*Rim(P));}
  const TCHAR* Rise=TEXT("It shifts its weight. Then it is standing, taller than anything out here, and it comes.");
  const TCHAR* RiseLamp=TEXT("The lamp. Put the lamp on it.");
  const TCHAR* Froze=TEXT("It stopped dead in the lamp, in the middle of a step.");
  const TCHAR* Shh=TEXT("It lifted one long finger to where a mouth would be.");
  const TCHAR* Lesson=TEXT("Lamp on it first. It stops. Then back off.");
  const TCHAR* Nothing=TEXT("Nothing comes out of the dark. The creak stops. Tonight it is only a tank.");
  const TCHAR* Refused=TEXT("The pulses fade under the hiss. Whatever keeps the tank is not coming out tonight.");
  const TCHAR* Left=TEXT("You leave the tank behind. The creak goes on without you.");
  const TCHAR* Dawn=TEXT("First light on the grade. The tank is only a tank.");
  const TCHAR* Lapsed=TEXT("SARO LOG / The slow pulses toward the old grade are gone from the log.");
  FString SatRecord(const FString& At,const FString& P,double Metres)
  {
   return FString::Printf(TEXT("At %s, at %s: something long sitting at %s, %s off, folded up with its knees above its head. It did not move while I stood off. It was facing me the whole time."),*At,*Where(P),*Rim(P),
    Metres>=45?TEXT("well"):TEXT("not far"));
  }
  FString RoseRecord(const FString& At){return FString::Printf(TEXT(" At %s I came nearer and it shifted its weight, a sound I felt more than heard, and stood. It came toward me, slow."),*At);}
  FString FrozeRecord(const FString& At){return FString::Printf(TEXT(" At %s my lamp found it and it stopped dead, in the middle of a step, and held like that in the light."),*At);}
  const TCHAR* ShhRecord=TEXT(" It lifted one long finger to where a mouth would be, and held it there.");
  FString BackedRecord(const FString& At){return FString::Printf(TEXT("At %s, out on the grade: I kept the lamp on it and backed away, and it did not come. Lamp on it first. It stops. Then back off."),*At);}
  FString TapeRecord(const FString& At){return FString::Printf(TEXT("At %s, the field recorder running out at the tank: on the tape a slow deep pulse, a breath of hiss and a creak, louder than it was in the air."),*At);}
  const TCHAR* Prints=TEXT("By daylight, round the place: long narrow prints in the dust, deep at the toe, a stride of nearly four feet. They come in off the grade and go back out onto it. Not one at the rim.");
  FString Report(int32 Night,bool bFull,const FString& Follow,bool bSat,bool bFroze,bool bPhoto,bool bBacked,bool bTaken,bool bPrints,const FString& P)
  {
   FString T=FString::Printf(TEXT("FIELD REPORT / %s / NIGHT %d\nSTATUS: %s\n"),*Where(P).ToUpper(),Night,bFull?TEXT("COMPLETE"):TEXT("PROVISIONAL"));
   T+=FString::Printf(TEXT("Signal: slow low pulses with a creak on the log, traced to %s. %s\n"),*Where(P),*Follow);
   T+=TEXT("Place: no prints at the rim. The water undisturbed.\n");
   if(bSat)T+=TEXT("After 03:00: a tall figure sitting at the rim, still, facing the observer.\n");
   if(bFroze)T+=TEXT("Under the lamp it stopped and held still.\n");
   if(bBacked)T+=TEXT("The observer backed off under the lamp; it did not follow.\n");
   if(bPhoto)T+=TEXT("Photographed. Register the frame at OPS.\n");
   if(bTaken)T+=TEXT("Contact. Time unaccounted for. The observer came to at SARO.\n");
   if(bPrints)T+=TEXT("By daylight: long narrow prints, a stride of nearly four feet.\n");
   T+=bFull?TEXT("Filed."):TEXT("Filed provisional. Another night after three would settle it.");
   return T;
  }
  const TCHAR* FiledFull=TEXT("Field report filed: the water tank.");
  const TCHAR* FiledPart=TEXT("Field report filed provisional: the water tank. Another night after three would settle it.");
 }
}

const TCHAR* const FS47MissionTank::Places[3]={TEXT("tank"),TEXT("windmill"),TEXT("cemetery")};

bool FS47MissionTank::Enabled(){return S47MTank::CvTank.GetValueOnGameThread()!=0;}

FString FS47MissionTank::PlaceFor(int32 Seed)
{
 // The doc's place first: the tank in three games of five, the windmill or the cemetery in one each.
 const float R=FS47NightRhythm::Roll(Seed,1,S47MTank::SaltPlace);
 return Places[R<.6f?0:R<.8f?1:2];
}
FString FS47MissionTank::PlaceId() const
{
 if(!DevPlace.IsEmpty())return DevPlace;
 return M&&M->Freeform?PlaceFor(M->Freeform->Seed()):FString(Places[0]);
}
FVector2D FS47MissionTank::SitAt(const FVector2D& Place,const FVector2D& Player,const FString& InPlace)
{
 // Beside the rim, square to the line from the player and a little past the middle: in the clear past the tank's side, never behind it.
 const FVector2D To=Place-Player;const double D=To.Size();
 const FVector2D Dir=D>1?To/D:FVector2D(1,0),Side(-Dir.Y,Dir.X);
 return Place+Side*RimOff(InPlace)+Dir*.8;
}

const FS47MissionDef& FS47MissionTank::Def()
{
 static const FS47MissionDef D=[]
 {
  using namespace S47MTank::Say;
  FS47MissionDef Out;Out.Id=TEXT("watertank");Out.Title=TEXT("The water tank on the old grade");Out.FirstPhase=TEXT("signal");
  // (the rows name the seed's place: Rows() words them; the marks are the place's)
  Out.Phases={
   {TEXT("signal"),FString(),TEXT("place"),TEXT("listen near here")},
   {TEXT("place"),FString(),TEXT("place"),TEXT("the fix points here")},
   {TEXT("wait"),FString(),TEXT("place"),TEXT("after three")},
   {TEXT("report"),RowReport,TEXT("saro"),TEXT("hand in the report")},
   {TEXT("done"),FString(),FString(),FString()}};
  const auto Add=[&Out](const TCHAR* Id,TArray<FString> Phases,const TCHAR* Anchor,double Radius,double Leave,double Seconds,bool bDramatic,const TCHAR* Then)->FS47MissionScene&
  {FS47MissionScene S;S.Id=Id;S.Phases=MoveTemp(Phases);S.Anchor=Anchor;S.Radius=Radius;S.Leave=Leave;S.Seconds=Seconds;S.bDramatic=bDramatic;S.Then=Then;return Out.Scenes.Add_GetRef(MoveTemp(S));};
  Add(TEXT("followup_field"),{TEXT("signal")},TEXT("place"),FollowM,FollowM+160,6,false,TEXT("place")).bOnce=true;
  Add(TEXT("followup_log"),{TEXT("signal")},TEXT("saro"),60,160,1,false,TEXT("place")).bOnce=true;
  {FS47MissionScene& S=Add(TEXT("rim"),{TEXT("place")},TEXT("place"),RimM,60,5,false,TEXT("wait"));S.bOnce=true;S.bNightOnly=false;}
  // The wait's forewarning: on foot near the place after three; its end starts the visit (the owner's, StartVisit).
  Add(TEXT("watch"),{TEXT("wait")},TEXT("place"),WatchM,WatchM*2,ForewarnSeconds,true,TEXT(""));
  // By daylight after a visit: the prints round the place (a record, nothing more).
  {FS47MissionScene& S=Add(TEXT("prints"),{TEXT("wait"),TEXT("report"),TEXT("done")},TEXT("place"),12,40,3,false,TEXT(""));S.bOnce=true;S.bNightOnly=false;S.Needs={TEXT("visit")};}
  Out.LastPhase=TEXT("done");
  return Out;
 }();
 return D;
}

void FS47MissionTank::Begin(const S47J::FObj& Saved){St.Load(Saved,Def());bOn=true;bReportArmed=false;Beat=0;bVisit=false;PendingVisitNight=0;bSig=false;SigAt=0;}
void FS47MissionTank::Stop(){bOn=false;St.Active.Empty();St.Pending.Empty();Beat=0;bVisit=false;Signature(false,0,0);}

bool FS47MissionTank::AnchorAt(const FString& A,FVector2D& Out) const
{
 if(A==TEXT("saro")){Out=S47MTank::SaroRoad;return true;}
 if(A!=TEXT("place"))return false;
 const FString Id=PlaceId();
 // The land's places drift a little (FS47Places::Stand): where they stand today; the cemetery is an event place in town.
 if(const FS47Places::FDef* D=FS47Places::Def(Id))
 {
  double X=D->X,Z=D->Z;if(M&&M->Freeform&&M->Freeform->Places)M->Freeform->Places->Spot(Id,X,Z);
  Out=FVector2D(X,Z);return true;
 }
 if(M&&M->Freeform&&M->Freeform->EventPlaces)if(const FS47EventPlace* P=M->Freeform->EventPlaces->Find(Id)){Out=FVector2D(P->X,P->Z);return true;}
 return false;
}
bool FS47MissionTank::RoadPos(FVector2D& Out) const
{
 if(!M||!M->Player||!M->Web)return false;double X=0,Z=0;
 if(!S47OpenLand::RoadOf(M->Web->Area(),M->Player->Pos.X,M->Player->Pos.Z,X,Z))return false;
 Out=FVector2D(X,Z);return true;
}
bool FS47MissionTank::Near(const FString& A,double R) const
{
 FVector2D P,At;if(!RoadPos(P)||!AnchorAt(A,At))return false;
 if(A==TEXT("saro")&&M->Web->Area()!=S47MTank::Saro)return false;
 return FVector2D::Distance(P,At)<=R;
}
bool FS47MissionTank::InSaroRoom() const
{
 return M&&M->Web&&M->Player&&M->Web->Area()==S47MTank::Saro&&M->Web->Rect(TEXT("room.bounds")).Contains(M->Player->Pos)&&!M->Player->OnRoof(); // (LADDERS-20261126: not on its roof)
}
bool FS47MissionTank::Daylight() const
{
 if(!M||!M->Freeform)return false;const double H=FMath::Fmod(FMath::Max(0.,M->Freeform->Clock()),86400.)/3600.;return H>=6.3&&H<19.;
}

void FS47MissionTank::Step(double Dt)
{
 if(!bOn||!M||!M->Freeform||!M->Freeform->Active()||!FMath::IsFinite(Dt)||Dt<0)return;
 // s47.scen.WaterTank 0: it never opens, and one already open lies still (no rows, no mark, no scene)
 if(!Enabled()&&!bDevForced){Signature(false,0,0);return;}
 auto& Fs=*M->Freeform;
 const double Clock=Fs.Clock();const double NH=S47MTank::NightHour(Clock);
 FS47MissionFacts F;F.Clock=Clock;F.Night=FS47FreeformSession::NightOf(Clock);F.bNight=S47MTank::IsNight(Clock);
 F.bDriving=M->World&&M->World->bDriving;
 F.bOpen=bDevForced||(Enabled()&&!Fs.InTutorial()&&Fs.RulesLive()&&Opens(Fs.Seed(),F.Night,NH));
 F.bBusy=Fs.Director&&Fs.Director->OtherDramaticHere(); // MISSION-WAIT-PLACE-20261117
 F.Near=[this](const FString& A,double R){return Near(A,R);};
 F.Gate=[this,NH,Night=F.Night](const FS47MissionScene& Sc)->bool
 {
  if(Sc.Id==TEXT("followup_log"))return LogGate(NH,Night,int32(St.Var(TEXT("openNight"),Night)));
  if(Sc.Id==TEXT("watch"))return (bDevForced||(Night>=FirstNight&&Night<=LastNight))&&WaitHour(NH)&&!bVisit&&PendingVisitNight!=Night&&St.Var(TEXT("refused"))!=Night;
  if(Sc.Id==TEXT("prints"))return Daylight();
  return true;
 };
 // The nights run out: closed as it stands (a report still to hand in waits for it).
 if(!bDevForced&&!St.Phase.IsEmpty()&&F.Night>LastNight&&(St.Phase==TEXT("signal")||St.Phase==TEXT("place")||St.Phase==TEXT("wait"))&&!bVisit&&St.Active.IsEmpty())
 {
  UE_LOG(LogS47MissionTank,Display,TEXT("S47 mission watertank: the nights are over at phase %s (night %d), closed"),*St.Phase,F.Night);
  St.Phase=TEXT("done");St.Vars.Add(TEXT("lapsed"),F.Night);Toast(S47MTank::Say::Lapsed,6);M->RequestAutosave();
 }
 const FString PhaseWas=St.Phase;
 FString Sc;const ES47MissionStep R=S47Mission::Step(Def(),St,F,Dt,Sc);
 if(PhaseWas.IsEmpty()&&!St.Phase.IsEmpty())
 {
  St.Vars.Add(TEXT("openNight"),F.Night);
  UE_LOG(LogS47MissionTank,Display,TEXT("S47 mission watertank: opens (night %d, %s) at %s"),F.Night,*S47MTank::Clock(Clock),*PlaceId());
  Toast(S47MTank::Say::Opens(PlaceId(),Fs.HasFinding(TEXT("place_kitchen"))),9);
  if(M->Audio)for(int32 I=0;I<3;++I)M->Audio->Beep(46.f,1.1f,.12f,float(I)*1.6f,TEXT("sine"));
  FVector2D At;
  if(M->FieldRadio&&M->FieldRadio->HearsDale()&&AnchorAt(TEXT("place"),At))M->FieldRadio->Message(FString(TEXT("DALE: "))+S47MTank::Say::DaleOpens);
  if(Fs.Places&&FS47Places::Def(PlaceId()))Fs.Places->Hear(PlaceId());
 }
 switch(R)
 {
 case ES47MissionStep::Started:Begun(Sc);break;
 case ES47MissionStep::Ended:Ended(Sc,true);break;
 case ES47MissionStep::Interrupted:
  if(Sc==TEXT("watch"))Toast(F.bNight?S47MTank::Say::Left:S47MTank::Say::Dawn,5);
  Ended(Sc,false);break;
 default:break;
 }
 if(St.Active==TEXT("watch"))Forewarn(Dt);
 // The signature on the walkie and the car radio near the place, while the signal leads there and the wait holds it.
 {
  FVector2D P,At;const bool bWhere=RoadPos(P)&&AnchorAt(TEXT("place"),At);const double D=bWhere?FVector2D::Distance(P,At):1e9;
  const bool bLead=St.Phase==TEXT("signal")||(St.Phase==TEXT("wait")&&WaitHour(NH));
  const bool bHear=bLead&&D<FollowM&&((M->FieldRadio&&M->FieldRadio->HearsDale())||(F.bDriving&&M->CarRadio&&M->CarRadio->Live()));
  Signature(bHear||St.Active==TEXT("watch"),Dt,St.Active==TEXT("watch")?.6f:float(FMath::Clamp(.25+.5*(FollowM-D)/FollowM,.25,.75)));
 }
 // A completed warning can wait for another event's ground slot or rest without replaying.
 if(PendingVisitNight)
 {
  if(PendingVisitNight!=F.Night||!WaitHour(NH)||F.bDriving||!Near(TEXT("place"),WatchM*2))
   PendingVisitNight=0;
  else if(!M->ModalOpen())StartVisit();
 }
 if(bVisit)StepVisit();
 Signs();
 Report();
 if(St.Phase!=PhaseWas){UE_LOG(LogS47MissionTank,Display,TEXT("S47 mission watertank: phase %s -> %s"),*PhaseWas,*St.Phase);M->RequestAutosave();}
}

void FS47MissionTank::Signature(bool bOnNow,double Dt,float Level)
{
 if(!bOnNow||!M||!M->Audio||!M->Freeform)
 {
  if(bSig){bSig=false;S47AlienKinds::Hush(S47MTank::SigKey);SigAt=0;}
  return;
 }
 if(SigAt<S47AlienKinds::SignalFrom||SigAt>=S47AlienKinds::SignalFrom+S47AlienKinds::SignalSeconds-.1)SigAt=S47AlienKinds::SignalFrom;
 S47AlienKinds::Follow(M->Audio,S47MTank::SigKey,true,SigAt,ES47AlienKind::Tall,uint32(M->Freeform->Seed())^0x54414c4cu,Level>.5f?.6f:.4f);
 SigAt+=FMath::IsFinite(Dt)?FMath::Clamp(Dt,0.,.25):0.;
 if(!bSig){bSig=true;UE_LOG(LogS47MissionTank,Display,TEXT("S47 mission watertank: the signature on the radio (level %.2f)"),Level);}
}

void FS47MissionTank::Begun(const FString& Sc)
{
 UE_LOG(LogS47MissionTank,Display,TEXT("S47 mission watertank: scene %s starts at %s"),*Sc,*S47MTank::Clock(M->Freeform->Clock()));
 Beat=0;
 if(Sc==TEXT("followup_log")&&M->Audio)for(int32 I=0;I<3;++I)M->Audio->Beep(52.f,.9f,.08f,.3f+I*1.4f,TEXT("sine"));
 M->RequestAutosave();
}
void FS47MissionTank::Ended(const FString& Sc,bool bWhole)
{
 auto& Fs=*M->Freeform;
 const double Now=Fs.Clock();const int32 Night=FS47FreeformSession::NightOf(Now);
 UE_LOG(LogS47MissionTank,Display,TEXT("S47 mission watertank: scene %s %s at %s (phase %s)"),*Sc,bWhole?TEXT("ends"):TEXT("interrupted"),*S47MTank::Clock(Now),*St.Phase);
 if(!bWhole){Beat=0;return;}
 const FString P=PlaceId();
 if(Sc==TEXT("followup_field")||Sc==TEXT("followup_log"))
 {
  const bool bField=Sc==TEXT("followup_field");
  FS47MissionEvidence E;E.Id=TEXT("followup");E.Kind=bField?TEXT("field"):TEXT("log");E.Night=Night;E.Clock=Now;E.Where=bField?P:FString(TEXT("saro"));St.Note(E);
  const FString Words=bField?S47MTank::Say::Follow(P):S47MTank::Say::Log(S47MTank::Clock(Now),P);
  Toast(Words,8);Record(TEXT("watertank-followup"),Words);
  if(Fs.Places&&FS47Places::Def(P))Fs.Places->Hear(P);
 }
 if(Sc==TEXT("rim"))
 {
  const bool bLater=!WaitHour(S47MTank::NightHour(Now));
  const FString Words=S47MTank::Say::RimWords(P)+(bLater?S47MTank::Say::RimLater:TEXT(""));
  Toast(Words,8);
  if(Record(TEXT("watertank-rim"),S47MTank::Say::RimWords(P)))Fs.TagEvidence(TEXT("watertank-rim"),S47Dossier::EKind::Tall,S47Dossier::EType::Ground,Night);
 }
 if(Sc==TEXT("watch"))PendingVisitNight=Night;
 if(Sc==TEXT("prints"))
 {
  if(Record(TEXT("watertank-prints"),S47MTank::Say::Prints))
  {
   Fs.TagEvidence(TEXT("watertank-prints"),S47Dossier::EKind::Tall,S47Dossier::EType::Ground,Night);
   Toast(S47MTank::Say::Prints,8);
  }
 }
 Beat=0;M->RequestAutosave();
}

void FS47MissionTank::Forewarn(double Dt)
{
 // Theatrical and plain: a pulse in the ground and the creak, the birds all at once, the wind gone. Then the visit (Ended: StartVisit).
 const double T=St.ActiveAge;
 if(Beat<1&&T>=.2)
 {
  Beat=1;
  if(M->Audio){M->Audio->Beep(38.f,2.2f,.22f,0,TEXT("sine"));M->Audio->Beep(57.f,1.4f,.08f,.1f,TEXT("sine"));}
  Toast(S47MTank::Say::Pulse,5);
  UE_LOG(LogS47MissionTank,Display,TEXT("S47 mission watertank: forewarning, the pulse and the creak"));
 }
 if(Beat<2&&T>=3.4)
 {
  Beat=2;
  if(M->Audio)for(int32 I=0;I<9;++I)M->Audio->Beep(2400.f+I*170.f,.035f,.03f,float(I)*.07f,TEXT("square"));
  Toast(S47MTank::Say::Birds,5);
  // ANIMALS: the birds go up for this one (its file's box)
  if(Record(TEXT("watertank-birds"),FString::Printf(TEXT("At %s, at %s: birds went up out of the dark all at once, close, and were gone."),*S47MTank::Clock(M->Freeform->Clock()),*S47MTank::Say::Where(PlaceId()))))
   M->Freeform->TagEvidence(TEXT("watertank-birds"),S47Dossier::EKind::Tall,S47Dossier::EType::Animals,FS47FreeformSession::NightOf(M->Freeform->Clock()));
  UE_LOG(LogS47MissionTank,Display,TEXT("S47 mission watertank: forewarning, the birds"));
 }
 if(Beat<3&&T>=6.5){Beat=3;Toast(S47MTank::Say::Still,4);if(M->Audio&&M->Audio->Night.IsValid())M->Audio->Night->Hush(6,.05,.8,3);}
 // The recorder running through it keeps the signature (TAPE), once.
 if(!bTaped&&M->Freeform->Tape&&M->Freeform->Tape->Recording()&&T>=2)
 {
  bTaped=true;const FString K=TEXT("watertank-tape");
  if(Record(K,S47MTank::Say::TapeRecord(S47MTank::Clock(M->Freeform->Clock()))))M->Freeform->TagEvidence(K,S47Dossier::EKind::Tall,S47Dossier::EType::Tape,FS47FreeformSession::NightOf(M->Freeform->Clock()));
 }
}

void FS47MissionTank::StartVisit()
{
 auto& Fs=*M->Freeform;
 const int32 Night=FS47FreeformSession::NightOf(Fs.Clock());
 FVector2D P,At;
 if(!Fs.FarmSite||!M->Web||!RoadPos(P)||!AnchorAt(TEXT("place"),At)){PendingVisitNight=0;UE_LOG(LogS47MissionTank,Warning,TEXT("S47 mission watertank: no visit (no site or no place)"));return;}
 if(M->Rhythm&&Fs.RulesLive())
 {
  FS47RhythmNow Rhythm=M->Rhythm->ReadNow();Rhythm.bNearForced=bDevForced;
  const FS47Verdict Verdict=M->Rhythm->May(TEXT("field_visit"),Rhythm);
  if(!Verdict.bMay&&(Verdict.Why==TEXT("rest")||Verdict.Why==TEXT("spacing")||Verdict.Why.ToString().StartsWith(TEXT("slot_taken:"))))return;
 }
 PendingVisitNight=0;
 const FVector2D Sit=SitAt(At,P,PlaceId());
 const FVector Area=S47OpenLand::FromRoad(M->Web->Area(),Sit.X,Sit.Y);
 const FVector Body(Area.X,M->Player?M->Player->FloorY:Area.Y,Area.Z);
 FS47FarmSite::FPlan Want;Want.Who=2;Want.bSits=true;Want.RiseM=RiseM;
 if(!Fs.FarmSite->PlannedVisit(Want,S47MTank::Say::Where(PlaceId()),Body,bDevForced))
 {
  // The rhythm said no (a danger had tonight, or a taking under way): the wait comes again another night.
  St.Vars.Add(TEXT("refused"),Night);Toast(S47MTank::Say::Refused,6);
  UE_LOG(LogS47MissionTank,Display,TEXT("S47 mission watertank: the visit is refused tonight (night %d): the wait holds for another night"),Night);
  return;
 }
 bVisit=true;bSatOnce=bSatSeen=bRose=bFrozeNow=bFrozeSeen=bBacked=bTakenNow=bShh=false;VisitNight=Night;
 St.Vars.Add(TEXT("visitNight"),Night);
 UE_LOG(LogS47MissionTank,Display,TEXT("S47 mission watertank: the visit begins, the body to sit at %.0f %.0f (road), %.0f m from the player"),Sit.X,Sit.Y,FVector2D::Distance(P,Sit));
 M->RequestAutosave();
}

void FS47MissionTank::StepVisit()
{
 auto& Fs=*M->Freeform;
 FS47FarmSite* Site=Fs.FarmSite.Get();
 const auto Tk=Fs.Taken;
 if(Tk&&(Tk->Stage()==FS47Taken::EStage::Lift||Tk->Stage()==FS47Taken::EStage::Away)&&!bTakenNow)
 {
  bTakenNow=true;UE_LOG(LogS47MissionTank,Display,TEXT("S47 mission watertank: taken at the place (night %d)"),VisitNight);
 }
 if(!Site||!Site->Planned()){VisitOver();return;}
 const FString Now=S47MTank::Clock(Fs.Clock());
 const ES47Clip Clip=Site->VisitClipNow();
 const double To=Site->VisitBodyDistance();
 const FString Key=FString::Printf(TEXT("watertank-sat_d%d"),VisitNight);
 if(Site->PlannedSitting())bSatOnce=true;
 // Sitting, and seen (drawn in the player's view): the sign.
 if(!bSatSeen&&Site->PlannedSitting()&&Site->VisitPhotoBody())
 {
  bSatSeen=true;Note(TEXT("sat"),TEXT("field"),PlaceId());
  Thought(S47MTank::Say::Sat(PlaceId()),5);
  if(Record(Key,S47MTank::Say::SatRecord(Now,PlaceId(),To)))Fs.TagEvidence(Key,S47Dossier::EKind::Tall,S47Dossier::EType::Shape,VisitNight);
  UE_LOG(LogS47MissionTank,Display,TEXT("S47 mission watertank: seen sitting at the rim, %.0f m off"),To);
 }
 // Up: the weight shifted (the low sound), and it comes.
 if(!bRose&&bSatOnce&&Site->BodyOut()&&!Site->PlannedSitting())
 {
  bRose=true;
  if(M->Audio){M->Audio->Beep(34.f,1.6f,.26f,0,TEXT("sine"));M->Audio->Beep(51.f,.7f,.10f,.25f,TEXT("sine"));}
  Toast(S47MTank::Say::Rise,5);
  const bool bLamp=M->Night&&M->Night->Flashlight&&M->Night->Flashlight->bOn;
  if(!bLamp&&!Fs.HasFinding(TEXT("watertank-lesson")))Thought(S47MTank::Say::RiseLamp,4);
  Fs.AppendFinding(Key,S47MTank::Say::RoseRecord(Now));
  UE_LOG(LogS47MissionTank,Display,TEXT("S47 mission watertank: it shifts its weight and rises, %.0f m off (lamp %s)"),To,bLamp?TEXT("on"):TEXT("off"));
 }
 // The lamp on it first: it freezes (FS47FarmSite records rule-tall-froze once in the game; this place keeps its own line).
 if(Clip==ES47Clip::Freeze&&!bFrozeNow)
 {
  bFrozeNow=true;bFrozeSeen=true;Note(TEXT("froze"),TEXT("field"),PlaceId());
  Toast(S47MTank::Say::Froze,4);
  if(!Fs.HasFinding(Key))Record(Key,S47MTank::Say::SatRecord(Now,PlaceId(),To));
  Fs.AppendFinding(Key,S47MTank::Say::FrozeRecord(Now));
  Fs.TagEvidence(Key,S47Dossier::EKind::Tall,S47Dossier::EType::Lamp,VisitNight);
  UE_LOG(LogS47MissionTank,Display,TEXT("S47 mission watertank: it freezes in the lamp, %.0f m off"),To);
 }
 else if(Clip!=ES47Clip::Freeze&&bFrozeNow){bFrozeNow=false;UE_LOG(LogS47MissionTank,Display,TEXT("S47 mission watertank: the freeze ends, %.0f m off"),To);}
 if(Clip==ES47Clip::Shh&&!bShh)
 {
  bShh=true;Thought(S47MTank::Say::Shh,4,true);Fs.AppendFinding(Key,S47MTank::Say::ShhRecord);
  UE_LOG(LogS47MissionTank,Display,TEXT("S47 mission watertank: shh, %.0f m off"),To);
 }
 // Then back off: frozen once, now far enough or in the truck, and not being taken. The habit, said and kept.
 const bool bTruck=M->World&&M->World->bDriving;
 if(bFrozeSeen&&!bBacked&&!(Tk&&Tk->Busy())&&(To>=BackedM||bTruck))
 {
  bBacked=true;Note(TEXT("backed"),TEXT("field"),PlaceId());
  Thought(S47MTank::Say::Lesson,6);
  if(Record(TEXT("watertank-lesson"),S47MTank::Say::BackedRecord(Now)))Fs.TagEvidence(TEXT("watertank-lesson"),S47Dossier::EKind::Tall,S47Dossier::EType::Lamp,VisitNight);
  UE_LOG(LogS47MissionTank,Display,TEXT("S47 mission watertank: backed off after the freeze (%s, %.0f m)"),bTruck?TEXT("in the truck"):TEXT("on foot"),To);
 }
}

void FS47MissionTank::VisitOver()
{
 bVisit=false;
 auto& Fs=*M->Freeform;
 const bool bPhoto=Photographed(VisitNight);
 if(bTakenNow)Note(TEXT("taken"),TEXT("field"),PlaceId());
 if(bPhoto)Note(TEXT("photo"),TEXT("photo"),PlaceId());
 const int32 Level=FileAs(St.Has(TEXT("photo")),St.Has(TEXT("froze")),St.Has(TEXT("sat")),St.Has(TEXT("taken")));
 UE_LOG(LogS47MissionTank,Display,TEXT("S47 mission watertank: the visit is over (sat %d, rose %d, froze %d, backed %d, photo %d, taken %d): files as %d"),bSatSeen,bRose,bFrozeSeen,bBacked,bPhoto,bTakenNow,Level);
 if(Level>0)
 {
  Note(TEXT("visit"),TEXT("field"),PlaceId());
  if(St.Phase==TEXT("wait"))St.Phase=TEXT("report");
 }
 else if(!bTakenNow)Toast(S47MTank::Say::Nothing,6);
 M->RequestAutosave();
}

bool FS47MissionTank::Photographed(int32 FromNight) const
{
 // The camera's claim on the tall one's body (FS47FreeformDirector: strange.tall.n<night>), on a night this mission had a visit.
 if(!M||!M->Freeform||!M->Freeform->Director||FromNight<=0)return false;
 for(const auto& C:M->Freeform->Director->PhotoClaims())
  for(int32 N=FromNight;N<=FromNight+1;++N)if(C.Id==FString::Printf(TEXT("strange.tall.n%d"),N))return true;
 return false;
}

void FS47MissionTank::Signs()
{
 // GEIGER: the counter held up over the rim, once the place is known (its file's box: the tall one's factor).
 auto& Fs=*M->Freeform;
 if(St.Phase.IsEmpty()||St.Phase==TEXT("signal")||Fs.HasFinding(TEXT("watertank-geiger"))||!Fs.Happenings||!Fs.Happenings->GeigerShown())return;
 if(M->World&&M->World->bDriving)return;
 if(!Near(TEXT("place"),RimOff(PlaceId())+3))return;
 if(Record(TEXT("watertank-geiger"),FString::Printf(TEXT("At %s, at %s: %s"),*S47MTank::Clock(Fs.Clock()),*S47MTank::Say::Where(PlaceId()),S47MTank::Say::Geiger)))
 {
  Fs.TagEvidence(TEXT("watertank-geiger"),S47Dossier::EKind::Tall,S47Dossier::EType::Geiger,FS47FreeformSession::NightOf(Fs.Clock()));
  Toast(S47MTank::Say::Geiger,6);
  UE_LOG(LogS47MissionTank,Display,TEXT("S47 mission watertank: the counter over the rim (x%.1f)"),S47Dossier::GeigerFactor(S47Dossier::EKind::Tall));
 }
}

void FS47MissionTank::Report()
{
 if(!InSaroRoom()){bReportArmed=true;return;} // as Alderete's: coming back in files it, being loaded in does not
 if(!bReportArmed||!St.Active.IsEmpty()||St.Phase!=TEXT("report")||bVisit)return;
 auto& Fs=*M->Freeform;
 const double Now=Fs.Clock();const int32 Night=FS47FreeformSession::NightOf(Now);
 if(!St.Has(TEXT("photo"))&&Photographed(int32(St.Var(TEXT("visitNight")))))Note(TEXT("photo"),TEXT("photo"),PlaceId());
 const int32 Level=FileAs(St.Has(TEXT("photo")),St.Has(TEXT("froze")),St.Has(TEXT("sat")),St.Has(TEXT("taken")));
 const FS47MissionEvidence* Fo=St.Find(TEXT("followup"));
 const FString Follow=!Fo?FString(TEXT("No fix on file.")):Fo->Kind==TEXT("field")?FString::Printf(TEXT("Fix measured in the field, %s."),*S47MTank::Clock(Fo->Clock))
  :FString::Printf(TEXT("Fix in the SARO log, %s. No field credit."),*S47MTank::Clock(Fo->Clock));
 const bool bFull=Level>=2;
 const FString Text=S47MTank::Say::Report(Night,bFull,Follow,St.Has(TEXT("sat")),St.Has(TEXT("froze")),St.Has(TEXT("photo")),St.Has(TEXT("backed")),St.Has(TEXT("taken")),Fs.HasFinding(TEXT("watertank-prints")),PlaceId());
 const FString Key=bFull?FString(TEXT("watertank-report")):FString(TEXT("watertank-report-provisional"));
 {const bool bNew=!Fs.HasFinding(Key);Record(Key,Text);if(bNew&&bFull)Fs.MissionFiled(TEXT("The water tank report"));}
 St.ReportLevel=FMath::Max(St.ReportLevel,bFull?2:1);St.ReportNight=Night;
 FString Pay;
 if(bFull)
 {
  St.Phase=TEXT("done");
  if(St.Credit(TEXT("mission.watertank.report")))
  {
   FS47FreeformSession::EFieldPay Why=FS47FreeformSession::EFieldPay::Paid;
   const int32 Paid=Fs.EarnFieldFor(ReportPay,TEXT("field report"),TEXT("mission.watertank"),TEXT("report"),&Why);
   Pay=TEXT(" ")+FS47FreeformSession::FieldPayLine(Paid,Why);
  }
  Toast(FString(S47MTank::Say::FiledFull)+Pay,7);
 }
 else
 {
  // Provisional: the wait comes again the next night while the nights last; after them it is filed as it stands.
  St.Phase=Night<LastNight||bDevForced?TEXT("wait"):TEXT("done");St.Vars.Add(TEXT("provisional"),Night);
  Toast(S47MTank::Say::FiledPart,7);
 }
 UE_LOG(LogS47MissionTank,Display,TEXT("S47 mission watertank: report filed, night %d, %s%s"),Night,bFull?TEXT("complete"):TEXT("provisional"),*Pay);
 M->RequestAutosave();
}

bool FS47MissionTank::HoldsSlot() const
{
 if(!bOn||!M||!M->Freeform||St.Active.IsEmpty())return false;
 FS47MissionFacts F;F.bDriving=M->World&&M->World->bDriving;F.Near=[this](const FString& A,double R){return Near(A,R);};
 return S47Mission::HoldsSlot(Def(),St,F);
}
void FS47MissionTank::EndForRest()
{
 PendingVisitNight=0;
 if(St.Active.IsEmpty()||!M||!M->Freeform)return;
 const FString Was=St.Active;S47Mission::End(Def(),St,false,FS47FreeformSession::NightOf(M->Freeform->Clock()));Ended(Was,false);
}
TArray<TPair<FString,bool>> FS47MissionTank::Rows() const
{
 TArray<TPair<FString,bool>> Out;
 if(!bOn||St.Phase.IsEmpty()||St.Phase==TEXT("done")||(!Enabled()&&!bDevForced))return Out;
 const FString P=PlaceId();
 if(bVisit||St.Active==TEXT("watch")){Out.Add({S47MTank::Say::RowWaitUp,false});return Out;}
 if(St.Phase==TEXT("signal"))Out.Add({S47MTank::Say::RowSignal(P),false});
 else if(St.Phase==TEXT("place"))Out.Add({S47MTank::Say::RowPlace(P),false});
 else if(St.Phase==TEXT("wait"))Out.Add({S47MTank::Say::RowWait(P),false});
 else if(St.Phase==TEXT("report"))Out.Add({S47MTank::Say::RowReport,false});
 return Out;
}
FString FS47MissionTank::Gives() const
{
 if(!bOn||St.Phase.IsEmpty()||St.Phase==TEXT("done")||St.Credited.Contains(TEXT("mission.watertank.report")))return FString();
 return FString::Printf(TEXT("$%d for the full report"),ReportPay);
}
bool FS47MissionTank::Mark(double& X,double& Z,FString& Text) const
{
 if(!bOn||St.Phase.IsEmpty()||(!Enabled()&&!bDevForced))return false;
 const FS47MissionPhase* P=Def().Phase(St.Phase);if(!P||P->Mark.IsEmpty())return false;
 FVector2D At;if(!AnchorAt(P->Mark,At))return false;
 X=At.X;Z=At.Y;Text=P->MarkText;return true;
}
TArray<FString> FS47MissionTank::HeldPlaces(int32 Night) const
{
 // MISSION-PLACES-20261116: its place is held from random events while it is open, and the night it was there after.
 TArray<FString> Out;if(!bOn||St.Phase.IsEmpty())return Out;
 const bool bOpen=St.Phase!=Def().LastPhase;
 const int32* Rim=St.Seen.Find(TEXT("rim"));const int32* Watch=St.Seen.Find(TEXT("watch"));
 if(bOpen||(Rim&&*Rim==Night)||(Watch&&*Watch==Night))Out.Add(PlaceId());
 return Out;
}
void FS47MissionTank::Toast(const FString& Text,double Secs) const{if(M&&M->UI)M->UI->Toast(Text,float(Secs));}
void FS47MissionTank::Thought(const FString& Text,double Secs,bool bOnce) const{if(M&&M->UI)M->UI->Thought(Text,float(Secs),bOnce);}
bool FS47MissionTank::Record(const FString& Key,const FString& Text) const
{
 if(!M||!M->Freeform||M->Freeform->HasFinding(Key))return false;
 M->Freeform->RecordEvidence(Key,Text);return M->Freeform->HasFinding(Key);
}
void FS47MissionTank::Note(const TCHAR* Id,const TCHAR* Kind,const FString& Where)
{
 if(!M||!M->Freeform)return;
 FS47MissionEvidence E;E.Id=Id;E.Kind=Kind;E.Night=FS47FreeformSession::NightOf(M->Freeform->Clock());E.Clock=M->Freeform->Clock();E.Where=Where.Left(32);St.Note(E);
}

bool FS47MissionTank::SelfTest(TArray<FString>& Lines)
{
 bool bAll=true;
 const auto Check=[&](bool b,const FString& What){bAll&=b;Lines.Add(FString::Printf(TEXT("%s S47MissionTank: SCEN-WATERTANK-20261121 %s"),b?TEXT("PASS"):TEXT("FAIL"),*What));};
 const FS47MissionDef& D=Def();
 {
  bool bLinks=D.Phase(D.FirstPhase)!=nullptr&&D.Phase(D.LastPhase)!=nullptr;
  for(const FS47MissionScene& S:D.Scenes){for(const FString& P:S.Phases)bLinks&=D.Phase(P)!=nullptr;bLinks&=S.Then.IsEmpty()||D.Phase(S.Then)!=nullptr;}
  const FS47Places::FDef* Kitchen=FS47Places::Def(TEXT("kitchen"));
  const bool bPlaces=FS47Places::Def(TEXT("tank"))&&FS47Places::Def(TEXT("windmill"))&&Kitchen&&FString(Kitchen->Finding).Contains(TEXT("tank"));
  Check(bLinks&&bPlaces&&D.Id!=FS47Missions::Def().Id&&D.Id!=FS47MissionMine::Def().Id,TEXT("its own name; every scene's phases are its own; the tank and the windmill are places, and the kitchen's tally book names the tank"));
 }
 { // the place is the seed's: the tank the most, the others each
  int32 T=0,W=0,C=0;bool bSame=true;
  for(int32 Seed=1;Seed<=500;++Seed){const FString P=PlaceFor(Seed);T+=P==Places[0];W+=P==Places[1];C+=P==Places[2];bSame&=P==PlaceFor(Seed);}
  Check(T>W&&T>C&&W>50&&C>50&&T+W+C==500&&bSame,FString::Printf(TEXT("the place is the seed's: the tank %d, the windmill %d, the cemetery %d of 500"),T,W,C));
 }
 { // week three: opens night 15 to 17 by the seed, from 21:00, never after 21; the wait from 03:00 only
  bool bGate=true,bRange=true;
  for(int32 Seed=-30;Seed<=30;++Seed)
  {
   const int32 N0=OpenNight(Seed);bRange&=N0>=15&&N0<=17;
   bGate&=!Opens(Seed,N0-1,22)&&Opens(Seed,N0,22)&&Opens(Seed,N0+1,25)&&!Opens(Seed,N0,20.5)&&!Opens(Seed,N0,30.5)&&!Opens(Seed,LastNight+1,22);
   for(int32 N=1;N<FirstNight;++N)bGate&=!Opens(Seed,N,22);
  }
  bool bHours=true;for(double H=18;H<32;H+=.05)bHours&=WaitHour(H)==(H>=27&&H<UntilHour);
  Check(bGate&&bRange&&bHours,TEXT("it opens on night 15 to 17 by the seed from 21:00 (never before night 15, never after 21); the wait is from 03:00 to dawn"));
 }
 { // a whole run on the data, in order: closed, opened, the fix near the place, the rim, the wait (interrupted, then whole)
  FS47MissionState S;FS47MissionFacts F;F.bOpen=false;F.bNight=true;F.Night=16;FString Where=TEXT("road");
  F.Near=[&Where](const FString& A,double){return A==Where;};
  FString Sc;
  S47Mission::Step(D,S,F,.1,Sc);bool b=S.Phase.IsEmpty();
  F.bOpen=true;S47Mission::Step(D,S,F,.1,Sc);b&=S.Phase==TEXT("signal");
  Where=TEXT("place");S47Mission::Step(D,S,F,.1,Sc);b&=S.Active==TEXT("followup_field");S47Mission::Step(D,S,F,7,Sc);b&=S.Phase==TEXT("place");
  S47Mission::Step(D,S,F,.1,Sc);b&=S.Active==TEXT("rim");S47Mission::Step(D,S,F,6,Sc);b&=S.Phase==TEXT("wait");
  F.bBusy=true;b&=S47Mission::Step(D,S,F,.1,Sc)==ES47MissionStep::Waiting;F.bBusy=false;
  S47Mission::Step(D,S,F,.1,Sc);b&=S.Active==TEXT("watch");
  F.bDriving=true;b&=S47Mission::Step(D,S,F,.1,Sc)==ES47MissionStep::Interrupted&&S.Phase==TEXT("wait")&&!S.Has(TEXT("watch"));F.bDriving=false;
  S47Mission::Step(D,S,F,.1,Sc);b&=S.Active==TEXT("watch");b&=S47Mission::Step(D,S,F,ForewarnSeconds+1,Sc)==ES47MissionStep::Ended&&S.Phase==TEXT("wait");
  S47Mission::Step(D,S,F,.1,Sc);b&=S.Active.IsEmpty(); // once a night
  F.Night=17;S47Mission::Step(D,S,F,.1,Sc);b&=S.Active==TEXT("watch");
  FS47MissionState Back;Back.Load(S47J::Read(S47J::Write(S.Save())),D);b&=Back.Phase==TEXT("wait")&&Back.Active.IsEmpty()&&Back.Has(TEXT("rim"));
  Check(b,TEXT("in order only: opens, the fix near the place, the rim, then the wait's forewarning (it waits for a dramatic event, driving off interrupts it, once a night); kept over a save, never what was under way"));
 }
 { // the prints only after a visit; the log's fix from 23:00 the night it opened, 21:00 later
  FS47MissionState S;S.Phase=TEXT("wait");FS47MissionFacts F;F.bNight=false;F.Night=17;F.Near=[](const FString& A,double){return A==TEXT("place");};
  FString Sc;S47Mission::Step(D,S,F,.1,Sc);bool b=S.Active.IsEmpty();
  FS47MissionEvidence E;E.Id=TEXT("visit");E.Kind=TEXT("field");E.Night=16;E.Clock=16*86400.+3.5*3600;S.Note(E);
  S47Mission::Step(D,S,F,.1,Sc);b&=S.Active==TEXT("prints");
  const bool bLog=!LogGate(22.9,16,16)&&LogGate(23.1,16,16)&&!LogGate(20.9,17,16)&&LogGate(21.1,17,16);
  Check(b&&bLog,TEXT("by daylight the prints come only after a visit; the SARO log's fix from 23:00 the night it opened, from 21:00 after"));
 }
 { // what the report files; where it sits
  const bool bFile=FileAs(true,false,false,false)==2&&FileAs(false,true,true,false)==2&&FileAs(false,false,true,false)==1&&FileAs(false,false,false,true)==1&&FileAs(false,false,false,false)==0;
  bool bSit=true;
  for(int32 K=0;K<24;++K)
  {
   const double A=2*PI*K/24;const FVector2D Pl(-190,1010),Pp=Pl+FVector2D(FMath::Cos(A),FMath::Sin(A))*55;
   const FVector2D S=SitAt(Pl,Pp,TEXT("tank"));const FVector2D Dir=(Pl-Pp).GetSafeNormal();
   const double Side=FMath::Abs(FVector2D::CrossProduct(Dir,S-Pl));
   bSit&=FMath::IsNearlyEqual(Side,RimOff(TEXT("tank")),.01)&&FVector2D::Distance(S,Pp)>50&&FVector2D::Distance(S,Pp)<60;
  }
  Check(bFile&&bSit&&RiseM>=FS47FarmSite::PlannedRiseMin&&RiseM<25&&RiseM<WatchM&&WatchM<=70&&BackedM>RiseM,TEXT("complete with a photograph or the freeze, provisional with only the sitting or a taking; it sits beside the rim in the clear, 25 to 60 m off as the wait begins, and rises nearer than 17 m (seen sitting inside the lamp's reach)"));
 }
 { // the words
  namespace Sy=S47MTank::Say;
  TArray<FString> All;
  for(const TCHAR* P:Places)
  {
   All.Add(Sy::RowSignal(P));All.Add(Sy::RowPlace(P));All.Add(Sy::RowWait(P));All.Add(Sy::Opens(P,true));All.Add(Sy::Follow(P));All.Add(Sy::Log(TEXT("23:10"),P));All.Add(Sy::RimWords(P));All.Add(Sy::Sat(P));All.Add(Sy::SatRecord(TEXT("03:20"),P,50));
   All.Add(Sy::Report(16,true,TEXT("Fix."),true,true,true,true,false,true,P));All.Add(Sy::Report(16,false,TEXT("Fix."),true,false,false,false,true,false,P));
  }
  for(const TCHAR* W:{Sy::RowWaitUp,Sy::RowReport,Sy::DaleOpens,Sy::RimLater,Sy::Geiger,Sy::Pulse,Sy::Birds,Sy::Still,Sy::Rise,Sy::RiseLamp,Sy::Froze,Sy::Shh,Sy::Lesson,Sy::Nothing,Sy::Refused,Sy::Left,Sy::Dawn,Sy::Lapsed,Sy::ShhRecord,Sy::Prints,Sy::FiledFull,Sy::FiledPart})All.Add(W);
  All.Add(Sy::RoseRecord(TEXT("03:22")));All.Add(Sy::FrozeRecord(TEXT("03:23")));All.Add(Sy::BackedRecord(TEXT("03:24")));All.Add(Sy::TapeRecord(TEXT("03:21")));
  bool bLint=true;FString Why;
  for(const FString& T:All)
  {
   if(const FString L=S47Script::LintText(T);!L.IsEmpty()){bLint=false;Why=L;}
   const FString Low=T.ToLower();
   for(const TCHAR* W:{TEXT("reyes"),TEXT("47"),TEXT("alien"),TEXT("ufo"),TEXT("taken"),TEXT("government"),TEXT("creature"),TEXT("visitor"),TEXT("abduct"),TEXT("tall one")})if(Low.Contains(W)){bLint=false;Why=W;}
  }
  if(!S47Dossier::LintWords(All).IsEmpty()){bLint=false;Why=S47Dossier::LintWords(All);}
  Check(bLint&&FString(Sy::Lesson)==TEXT("Lamp on it first. It stops. Then back off.")&&Sy::Opens(TEXT("tank"),true).Contains(TEXT("tally book"))&&!Sy::Opens(TEXT("windmill"),true).Contains(TEXT("tally book")),
   Why.IsEmpty()?FString(TEXT("every word keeps to Freeform's limits (no name for it, no 47, nothing said of what it is); the lesson is the doc's; the tally book is said only of the tank")):TEXT("a word over the line: ")+Why);
  Check(S47MTank::Clock(3*3600.+47*60.)==TEXT("03:48"),TEXT("a clock never prints 47"));
 }
 return bAll;
}
