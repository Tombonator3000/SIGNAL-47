#include "S47Taken.h"
#include "S47AlienAgenda.h"
#include "S47CloseEncounter.h"
#include "S47Cryptid.h"
#include "S47AlienVoice.h"
#include "S47DirectorCam.h"
#include "S47DevWaves.h"
#include "S47Rhythm.h"
#include "S47Sneak.h"
#include "S47CalicheAccess.h"
#include "S47FarmSite.h"
#include "S47FarmHouse.h"
#include "S47IndoorDread.h"
#include "S47Aftermath.h"
#include "S47Dread30.h"
#include "S47Places.h"
#include "S47OpenLand.h"
#include "S47LeftGear.h"
#include "S47Ambience.h"
#include "S47Main.h"
#include "S47Web.h"
#include "S47World.h"
#include "S47Audio.h"
#include "S47Album.h"
#include "S47FieldCamera.h"
#include "S47UI.h"
#include "S47Three.h"
#include "S47Story.h"
#include "S47Freeform.h"
#include "S47Happenings.h"
#include "S47FreeformDirector.h"
#include "S47ScriptPlayer.h"
#include "S47FieldRadio.h"
#include "S47Night.h"
#include "S47Flashlight.h"
#include "S47WeekCurve.h"
#include "S47WeekCase.h"
#include "S47WeekCaseChurch.h"
#include "S47WeekCaseField.h"
#include "S47TakenWake.h"
#include "S47TakenBill.h"
#include "S47TownAnchors.h"
#include "S47Predecessor.h"
#include "S47Calm.h"
#include "S47Truck.h"
#include "S47Tape.h"
#include "S47Hive.h"
#include "S47UfoPresentation.h"
#include "S47OutsideLight.h"
#include "S47FloodProbe.h"
#include "SS47AwayOverlay.h"
#include "Components/SpotLightComponent.h"
#include "Components/PointLightComponent.h"
#include "S47Flow.h"
#include "S47Keys.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "CollisionQueryParams.h"
#include "CoreGlobals.h"
#include "HAL/IConsoleManager.h"
#include "UObject/GarbageCollection.h"

namespace
{
 constexpr double DreadSeconds=13,FloodSeconds=20,TakenAfter=5,LiftSeconds=6.5;
 // FF-FARM-MISSING-TIME-01: coming to on the ground in town: still this long, then up to the eye's height by GetUpSeconds.
 constexpr double GetUpStill=.8,GetUpSeconds=3.4;
 const FS47TakenTerms RoswellTerms{35,70,true,0,0,false,FLinearColor(1.f,.60f,.24f),0};
 const FS47TakenTerms CrabTerms{120,240,false,150,300,false,FLinearColor(1.f,.36f,.12f),1};
 const FS47TakenTerms TallTerms{300,420,true,0,0,true,FLinearColor(.80f,.84f,1.f),2};
 const FS47TakenTerms ShadeTerms{45,110,false,0,0,false,FLinearColor(.02f,.02f,.03f),0}; // SCEN-SHADOWMAN-20261121
 const FS47TakenTerms GradeTerms{60,120,true,0,0,false,FLinearColor(1.f,.42f,.20f),0}; // SCEN-GRADE-20261122
 const FS47TakenTerms RidgeTerms{90,150,true,0,0,false,FLinearColor(1.f,.16f,.08f),0}; // SCEN-REDHILL-20261122
 // PROOF-1 (24 Nov, 0.9.196: takings on nights 14, 16 and 17 sent the next operator on day 18): after a taking the gate stays shut
 // this many nights, so the warning has time to be read and acted on. 0 = as before: any open night may take again.
 // TOM-1127-23 (Tom 27 Nov, 30-nattershistorien runde 2): two nights, not four (taken on night T: shut T and T+1, open T+2), so more
 // nights of the month carry real stakes; 4 = the PROOF-1 rest (shut T to T+3).
 TAutoConsoleVariable<int32> CVarS47MarkMoved(TEXT("s47.dread.MarkMoved"),1,TEXT("N-34 (night shift 4-5 Dec): from the second taking, the player's own pencil mark on the notebook map that stands nearest the place is carried to where they were taken, with its number; nothing is added or rubbed out, and it is kept over a Continue. 0 = the marks stay as drawn, as before."),ECVF_Default);
 TAutoConsoleVariable<int32> CVarS47TakenRest(TEXT("s47.loop.TakenRest"),2,TEXT("Nights the gate stays shut after a taking, the taking's own night counted (TOM-1127-23: 2; 4 = the PROOF-1 rest; 0 = old: no rest)"),ECVF_Default);
 bool RestRefuses(int32 Rest,int32 LastNight,int32 Night){return Rest>0&&LastNight>0&&Night>=LastNight&&Night-LastNight<Rest;}
 // PROOF-W4-20261125 (proof30 of 0.9.208, night 22: the gate opened at 01:08, the light stood over the farm yard until "lifted" at 04:15
 // and the waking came at 06:00; 20 real seconds, five hours of the clock, every other event refused "slot_taken:taken"). The stages age
 // by real seconds (Dread 13, Flood up to 28, Lift 6.5) while F10's natural run turns the clock some 900 times faster: at the wheel a
 // taking holds the night for minutes, in the run for hours, and the taking nights (17: felt 6, 22: felt 5) starved. As the Director's
 // events, the highway passage and the sky's cut already do (FLERNATT-LENGRE-20261120, TestEventPace; 1 in a real game): at the night's pace.
 TAutoConsoleVariable<int32> CVarS47TakenAgeAtPace(TEXT("s47.taken.AgeAtPace"),1,TEXT("PROOF-W4-20261125: a taking's stages age at the natural run's pace (the Director's TestEventPace; always 1 in a real game, so nothing changes at the wheel). 0 = real seconds, as before (in F10's x60 run a taking held the night for hours)."),ECVF_Default);
 double AgePace(bool bOn,double TestPace){return bOn&&FMath::IsFinite(TestPace)?FMath::Clamp(TestPace,1.,60.):1.;}
 // PROOF-W4-20261125 (proof30 of 0.9.208: the third stretch on night 22, the next operator on day 23, Ward's day-30 assessment never
 // reached). Ward's letters after the first and the second stretch both say "Stay in the building after dark if you can", but from night
 // 15 a door visit or the lit room can take the player indoors, so her advice did not hold for the one that ends the post. With the next
 // stretch the last (TimesTaken one short of FS47Predecessor::TakenTooOften, her assessment still open), the gate refuses a taking under
 // a roof or on SARO's ground (not AwayOutdoorsNow); out in the county it may still come, and the rule (three, then somebody else) stands.
 TAutoConsoleVariable<int32> CVarS47LastStretchOut(TEXT("s47.loop.LastStretchOut"),1,TEXT("PROOF-W4-20261125: when the next stretch of lost time would be the one that gives the post to somebody else, no taking under a roof or at SARO's ground: Ward's 'stay in the building after dark' holds for it; out in the county it may still come. Default 1 (Tom 26 Nov); 0 = as before (indoors too from night 15)."),ECVF_Default);
 bool LastStretchRefuses(bool bOn,int32 Taken,int32 TooOften,bool bAssessOpen,bool bAway){return bOn&&bAssessOpen&&TooOften>0&&Taken+1>=TooOften&&!bAway;}
 FString ClockText(double Seconds)
 {
  const int32 S=int32(FMath::Fmod(Seconds,86400.));
  return FString::Printf(TEXT("%02d:%02d"),S/3600,(S/60)%60);
 }
 // Being taken at the end of a door visit, a site visit or a presence in the yard is that meeting, already counted and asked for
 // (FS47Rhythm::Began). Anything else that would begin a taking asks the night's rules first: one dangerous meeting a night.
 bool SameMeeting(US47Main* M)
 {
  auto* F=M?M->Freeform.Get():nullptr;if(!F)return false;
  // And a night event's light watching over the player (the light over the truck, FS47Happenings::HoldsTaking).
  return (F->IndoorDread&&F->IndoorDread->DoorActive())||(F->FarmSite&&F->FarmSite->VisitWantsGround())||(F->Director&&F->Director->ActiveEvent()==TEXT("service_presence"))||(F->Happenings&&F->Happenings->HoldsTaking());
 }
 // A Director event that brings the light (the empty car) holds the ground for it: that is its own, not another meeting's.
 // CRIT6-20261109: a director script does not go on over a taking: its figure, its turn of the view and its hold on the array go.
 void StopScript(US47Main* M)
 {
  if(M&&M->Freeform&&M->Freeform->Scripts)M->Freeform->Scripts->StopRun(TEXT("taken"));
 }
 bool RulesAllow(US47Main* M)
 {
  if(!M||!M->Rhythm||SameMeeting(M))return true;
  const auto* F=M->Freeform.Get();
  const FName Within=F&&F->Director&&!F->Director->ActiveEvent().IsEmpty()?FName(*F->Director->ActiveEvent()):FName();
  return M->Rhythm->Allow(TEXT("taken"),Within);
 }
}

const FS47TakenTerms& FS47Taken::Terms(ES47Taker Who){return Who==ES47Taker::Crab?CrabTerms:Who==ES47Taker::Tall?TallTerms:Who==ES47Taker::Shade?ShadeTerms:Who==ES47Taker::Grade?GradeTerms:Who==ES47Taker::Ridge?RidgeTerms:RoswellTerms;} // (SCEN-GRADE-20261122: Grade) (SCEN-REDHILL-20261122: Ridge)

FS47Taken::~FS47Taken(){Stop();}

FVector FS47Taken::Feet() const{return M&&M->Player?FVector(M->Player->Pos.X,M->Player->FloorY,M->Player->Pos.Z):FVector::ZeroVector;}

bool FS47Taken::Indoors() const
{
 if(!M||!M->Player||!M->Web||!M->Web->GetWorld())return false;
 const FVector Eye=Feet()+FVector(0,1.6,0);FHitResult Hit;FCollisionQueryParams Q(SCENE_QUERY_STAT(S47TakenRoof),true);
 return M->Web->GetWorld()->LineTraceSingleByChannel(Hit,S47Three::ToUE(Eye),S47Three::ToUE(Eye+FVector(0,9,0)),ECC_Visibility,Q);
}

namespace S47TakenCase
{
 TAutoConsoleVariable<int32> CVarS47WeekCaseEarlyTake(TEXT("s47.loop.WeekCaseEarlyTake"),1,
  TEXT("WEEKCASE-E-20261127 (Tom 27 Nov: ignore the week curve's night-8 gate for the week case's outcome E): while the week's case holds the ground, a taking is let by s47.loop.WeekCurveGates' night-8 and roof gates (never before night 5 or outside the hours); all other takings keep the gate. 0 = as before."),ECVF_Default);
}
bool FS47Taken::WeekCaseEarlyOn(){return S47TakenCase::CVarS47WeekCaseEarlyTake.GetValueOnAnyThread()!=0;}
bool FS47Taken::CaseTakeHere(const FS47FreeformSession* F) const
{
 if(!WeekCaseEarlyOn())return false;
 if(GateCaseOverride.IsSet())return GateCaseOverride.GetValue();
 if(F&&F->WeekCase.IsValid()&&F->WeekCase->HoldsGround()&&F->WeekCase->PlayerAtSite(M))return true; // only at the case's own place (the shed's yard)
 // PLAN-CHECK-3 (s47.week.Case2): the week-two case's search, with the player inside the church's walls (its roof would refuse it)
 if(S47ChurchCase::On()&&F&&F->WeekChurch.IsValid()&&F->WeekChurch->TakeHere())return true;
 // WEEK4-CASE-20261202 (s47.week.Case4): the week-four case's search, with the player out in the open at SARO (its roof rule would refuse it)
 return F&&FS47WeekCaseField::TakeHook(F->WeekField.Get());
}
bool FS47Taken::RefugeRefuses(bool bOn,int32 Night,bool bMarqueeUp,bool bInCinema){return bOn&&Night==S47TownAnchors::RefugeNight&&bMarqueeUp&&bInCinema;}
bool FS47Taken::RefugeHere() const
{
 if(GateRefugeOverride.IsSet())return GateRefugeOverride.GetValue();
 if(GateSession||!M||!M->Freeform||!M->Freeform->RulesLive()||!S47TownAnchors::Refuge29On())return false; // (a test's session: the town's refuge is the game's own)
 const int32 Night=FS47FreeformSession::NightOf(M->Freeform->Clock());
 if(Night!=S47TownAnchors::RefugeNight)return false; // (the live checks only on its night)
 return RefugeRefuses(true,Night,S47TownAnchors::RefugeUp(M),S47TownAnchors::InRefuge(M));
}
bool FS47Taken::Gate(bool bForced)
{
 // N-52 (s47.town.Refuge29): night 29, inside the cinema under the marquee's light: nobody is taken (asked first: no other gate's line or relief)
 if(!bForced&&RefugeHere())
 {
  ++GateAsked;++GateRefused;
  const int32 Night=M&&M->Freeform?FS47FreeformSession::NightOf(M->Freeform->Clock()):S47TownAnchors::RefugeNight;
  if(GateRefugeNight!=Night){GateRefugeNight=Night;UE_LOG(LogTemp,Display,TEXT("S47: taken: no taking in the refuge (night %d, the marquee's light up); the meeting ends without it"),Night);}
  return false;
 }
 const bool bCase=!bForced&&CaseTakeHere(GateSession?GateSession:M?M->Freeform.Get():nullptr); // WEEKCASE-E-20261127
 // WEEK-CURVE-20261122 (s47.loop.WeekCurveGates, 1 by default): not under a roof or at SARO before night 15 (never an F10 or test start, nor the week case's own taking)
 if(!bForced&&!bCase&&S47WeekCurve::RoofRefuses(M,GateSession?GateSession:M?M->Freeform.Get():nullptr)){++GateAsked;++GateRefused;return false;}
 ++GateAsked;
 const FS47FreeformSession* F=GateSession?GateSession:M?M->Freeform.Get():nullptr;
 if(bForced||!F||!F->RulesLive()){if(bForced)UE_LOG(LogTemp,Display,TEXT("S47: taken: gate bypassed (forced, F10 or test)"));return true;}
 const double C=F->Clock();
 if(F->Aftermath&&RestRefuses(CVarS47TakenRest.GetValueOnGameThread(),F->Aftermath->TakenOn(),FS47FreeformSession::NightOf(C)))
 {
  ++GateRefused;
  const int32 Night=FS47FreeformSession::NightOf(C);
  if(GateRestNight!=Night){GateRestNight=Night;UE_LOG(LogTemp,Display,TEXT("S47: taken: not yet, rest after the taking on night %d (night %d, %.2f h, s47.loop.TakenRest); the meeting ends without it"),F->Aftermath->TakenOn(),Night,FS47Happenings::NightHour(C));}
  return false;
 }
 // PROOF-W4-20261125 (s47.loop.LastStretchOut): the stretch that would end the post is not had in the building or at SARO.
 if(!GateSession&&M&&M->Web&&M->Player)
 {
  const bool bAssessOpen=!F->Predecessor.IsValid()||F->Predecessor->Result()==FS47Predecessor::EOutcome::None;
  if(LastStretchRefuses(CVarS47LastStretchOut.GetValueOnGameThread()!=0,F->TimesTaken(),FS47Predecessor::TakenTooOften,bAssessOpen,F->AwayOutdoorsNow()))
  {
   ++GateRefused;
   const int32 Night=FS47FreeformSession::NightOf(C);
   if(GateLastNight!=Night)
   {
    GateLastNight=Night;FS47Calm::OweRelief(); // as a refusal by the week's gates: the meeting ends as a scare, the night's relief owed
    UE_LOG(LogTemp,Display,TEXT("S47: taken: not in the building or at SARO, the next would be the last stretch (night %d, %.2f h, taken %d, s47.loop.LastStretchOut); the meeting ends without it"),Night,FS47Happenings::NightHour(C),F->TimesTaken());
   }
   return false;
  }
 }
 if(S47CloseEncounter::TakingMay(F->Seed(),FS47FreeformSession::NightOf(C),FS47Happenings::NightHour(C),bCase))
 {
  const int32 Night=FS47FreeformSession::NightOf(C);
  if(GateOpenNight!=Night){GateOpenNight=Night;UE_LOG(LogTemp,Display,TEXT("S47: taken: gate open (night %d, %.2f h)"),Night,FS47Happenings::NightHour(C));} // PROOF-1: the 30-night report checks every taking was asked at the gate; once per window, callers ask every tick
  return true;
 }
 ++GateRefused;
 S47WeekCurve::CountyRefused(M,F,C); // WEEK-CURVE-20261122: before night 8 with the gates on, the night's relief is owed
 UE_LOG(LogTemp,Display,TEXT("S47: taken: not tonight, not at this hour (night %d, %.2f h); the meeting ends without it"),FS47FreeformSession::NightOf(C),FS47Happenings::NightHour(C));
 return false;
}
bool FS47Taken::CrewAwayRefuses(ES47Taker Who,bool bForced)
{
 const FS47FreeformSession* F=GateSession?GateSession:M?M->Freeform.Get():nullptr;
 if(bForced||!F||!F->RulesLive())return false;
 const int32 Night=FS47FreeformSession::NightOf(F->Clock());
 // N-52 (s47.town.Refuge29): nobody, crew or not, in the refuge (Gate asks first; this for a caller that asks only here)
 if(RefugeHere())
 {
  ++GateRefused;
  if(GateRefugeNight!=Night){GateRefugeNight=Night;UE_LOG(LogTemp,Display,TEXT("S47: taken: no taking in the refuge (night %d, the marquee's light up); the meeting ends without it"),Night);}
  return true;
 }
 if(S47AlienAgenda::IsCryptid(Who))return false;
 // CRYPTID-QUIET-20261203 (S47Cryptid): where a cryptid holds the ground the crew keeps off it and takes nobody (the Plaza on night 29)
 if(S47Cryptid::Yields())
 {
  ++GateRefused;
  UE_LOG(LogTemp,Display,TEXT("S47: taken: not the crew, something not theirs holds this ground (night %d, s47.cryptid.Quiet); the meeting ends without it"),Night);
  return true;
 }
 if(!S47AlienAgenda::CrewAway(Night))return false;
 ++GateRefused;
 UE_LOG(LogTemp,Display,TEXT("S47: taken: not the crew, they have gone (night %d, s47.alien.Agenda); the meeting ends without it"),Night);
 return true;
}
bool FS47Taken::Begin(ES47Taker Who,const FString& Title,bool bOnlyDread,bool bForced)
{
 if(Now==EStage::None&&!Gate(bForced))return false; // CLOSE-ENCOUNTERS-20261118
 if(Now==EStage::None&&CrewAwayRefuses(Who,bForced))return false; // ALIEN-AGENDA-20261124: after night 30's leaving the crew takes no one (only rarer: the gate was asked first)
 if((S47DirectorCam::On(M)||FS47DevWaves::On(M)))return false; // DIRECTOR-MODE-01: nobody is taken while the director's camera flies
 if(Busy()||!M||!M->Player||!M->Freeform||(M->World&&M->World->bDriving))return false;
 if(!RulesAllow(M))return false;
 if(M->Rhythm)M->Rhythm->Began(TEXT("taken"));
 StopScript(M);
 Taker=Who;Place=Title;Age=0;InLight=0;SafeClock=M->Freeform->Clock();bDoorDone=false;
 bOutdoors=!Indoors();
 UE_LOG(LogTemp,Display,TEXT("S47: taken begins, %s, %s"),bOutdoors?TEXT("in the open"):TEXT("under a roof"),*Title); GateOpenNight=-1;
 if(!bOutdoors||bOnlyDread)
 {
  Now=EStage::Dread;StepIn=.6;TalkIn=3.5;StepAt=Feet()+FVector(-3,3.4,1);
  FS47Happenings::TellOther(M,TEXT("taken"),Title); // M1-MEASURE-20261113: a taking is always at the player
  return true;
 }
 const bool bFlood=StartFlood();
 if(bFlood)FS47Happenings::TellOther(M,TEXT("taken"),Title); // M1-MEASURE-20261113
 return bFlood;
}

bool FS47Taken::BeginOver(ES47Taker Who,const FString& Title,const FVector& Over,bool bForced)
{
 if(Now==EStage::None&&!Gate(bForced))return false; // CLOSE-ENCOUNTERS-20261118
 if(Now==EStage::None&&CrewAwayRefuses(Who,bForced))return false; // ALIEN-AGENDA-20261124: after night 30's leaving the crew takes no one (only rarer: the gate was asked first)
 if((S47DirectorCam::On(M)||FS47DevWaves::On(M)))return false; // DIRECTOR-MODE-01
 if(Busy()||!M||!M->Player||!M->Freeform||(M->World&&M->World->bDriving)||Indoors())return false;
 if(!RulesAllow(M))return false;
 if(M->Rhythm)M->Rhythm->Began(TEXT("taken"));
 StopScript(M);
 Taker=Who;Place=Title;Age=0;InLight=0;SafeClock=M->Freeform->Clock();bDoorDone=false;
 bOutdoors=true;bSpill=false;bOverPlace=true;
 From=Over+FVector(0,26,0);Aim=Over+FVector(0,.6,0);
 Now=EStage::Flood;FloodFeet=Feet();FloodArea=M->Web?M->Web->Area():FString();
 if(M->Audio)
 {
  M->Audio->Sfx(TEXT("thudSoft"),FS47Sound{.Gain=.7f,.Rate=.5f,.At=Over});
  M->Audio->Sfx(TEXT("alienRadio"),FS47Sound{.Gain=.55f,.Rate=.7f,.At=Over});
 }
 UE_LOG(LogTemp,Display,TEXT("S47: taken: a light stands over %s"),*Title);
 FS47Happenings::TellOther(M,TEXT("taken"),Title); // M1-MEASURE-20261113
 return true;
}

bool FS47Taken::TakeNow(ES47Taker Who,const FString& Title,bool bForced)
{
 // CLOSE-ENCOUNTERS-20261118: from nothing (a body reaching the player) it asks the gate; once begun, Begin or BeginOver asked it.
 if(Now==EStage::None&&!Gate(bForced))return false;
 if(Now==EStage::None&&(S47DirectorCam::On(M)||FS47DevWaves::On(M)))return false; // DIRECTOR-MODE-01: not from nothing (director mode is never entered with one under way)
 if(!M||!M->Player||!M->Freeform)return false;
 if(Now==EStage::Lift||Now==EStage::Away)return false;
 Taker=Who;Place=Title;
 // Reached by a body: the end of a meeting the rules already let begin (a site or field visit), so it is not asked again.
 if(Now==EStage::None){SafeClock=M->Freeform->Clock();if(M->Rhythm)M->Rhythm->Began(TEXT("taken"));StopScript(M);}
 FS47Happenings::TellOther(M,TEXT("taken"),Title); // M1-MEASURE-20261113: once a night by the place, however it was begun
 bOutdoors=!Indoors();
 if(!Terms(Who).bLift){Now=EStage::Away;Age=0;HideLight();White(TOptional<double>());if(M->UI)M->UI->Fade(true);M->Audio->Sfx(TEXT("thudSoft"),FS47Sound{.Gain=.9f});return true;}
 // In a shut room, where no light can reach: it comes straight down on them all the same, once they are held.
 if(Now!=EStage::Flood&&!ChooseLight()){From=Feet()+FVector(0,14,0);Aim=Feet()+FVector(0,1.25,0);}
 Lift();return true;
}

bool FS47Taken::ChooseLight()
{
 if(!M||!M->Player||!M->Web||!M->Web->GetWorld())return false;
 const FVector Chest=Feet()+FVector(0,1.25,0);
 bSpill=false;
 if(bOutdoors){From=Feet()+FVector(0,24,0);Aim=Chest;return true;}
 // The way the light can actually get in: a window or a door, seen from out there. Walls give it its shape.
 for(const double Dist:{16.,24.,10.})for(int32 I=0;I<16;++I)
 {
  const double A=I*UE_DOUBLE_PI/8+.2;
  for(const double Up:{7.,4.,2.})
  {
   const FVector Try=Chest+FVector(FMath::Cos(A)*Dist,Up,FMath::Sin(A)*Dist);
   const FVector Save=From;From=Try;
   if(LightReaches(Chest)){Aim=Chest;return true;}
   From=Save;
  }
 }
 // Nothing reaches them where they stand: then it fills the room next door, seen through the doorway, and they are
 // safe only as long as they stay out of it.
 const FVector Eye=Feet()+FVector(0,1.6,0);
 for(const double Near:{4.,6.,8.,2.5})for(int32 J=0;J<12;++J)
 {
  const double B=J*UE_DOUBLE_PI/6;
  const FVector Spot2=Chest+FVector(FMath::Cos(B)*Near,0,FMath::Sin(B)*Near);
  FHitResult See;FCollisionQueryParams Q(SCENE_QUERY_STAT(S47TakenSpill),true);
  if(M->Web->GetWorld()->LineTraceSingleByChannel(See,S47Three::ToUE(Eye),S47Three::ToUE(Spot2),ECC_Visibility,Q))continue;
  for(int32 I=0;I<16;++I)
  {
   const double A=I*UE_DOUBLE_PI/8+.2;
   for(const double Up:{4.,2.})
   {
    From=Spot2+FVector(FMath::Cos(A)*16,Up,FMath::Sin(A)*16);
    if(LightReaches(Spot2)){Aim=Spot2;bSpill=true;return true;}
   }
  }
 }
 return false;
}

bool FS47Taken::LightReaches(const FVector& Chest) const
{
 if(!M||!M->Web||!M->Web->GetWorld())return false;
 FHitResult Hit;FCollisionQueryParams Q(SCENE_QUERY_STAT(S47TakenLight),true);
 const FVector A=S47Three::ToUE(From),B=S47Three::ToUE(Chest);
 UWorld* World=M->Web->GetWorld();
 if(World->LineTraceSingleByChannel(Hit,A,B,ECC_Visibility,Q)&&Hit.Distance<=FVector::Dist(A,B)-30.)return false;
 // And back: a ceiling or a roof with one face lets a ray from above go through it. The light then stood in the attic of the
 // Plaza and lit its whole interior.
 FHitResult Back;
 return !World->LineTraceSingleByChannel(Back,B,A,ECC_Visibility,Q)||Back.Distance>FVector::Dist(A,B)-30.;
}

bool FS47Taken::StartFlood()
{
 if(!ChooseLight())
 {
  // No way in for it, wherever it looks: the walls hold, this time.
  UE_LOG(LogTemp,Display,TEXT("S47: taken: no window for the light to come through"));
  Now=EStage::None;return false;
 }
 Now=EStage::Flood;Age=0;InLight=0;bOverPlace=false;FloodFeet=Feet();FloodArea=M->Web?M->Web->Area():FString();
 if(M->Audio)
 {
  M->Audio->Sfx(TEXT("thudSoft"),FS47Sound{.Gain=1.f,.Rate=.5f});
  // ALIEN-VOICES-20261118 (CE-4): in the light, the almost-voice, from where it comes; the old alienRadio only if it cannot play
  if(!S47AlienVoice::Moment(M->Audio,ES47Appearance::Contact,From,1.))M->Audio->Sfx(TEXT("alienRadio"),FS47Sound{.Gain=.75f,.Rate=.7f,.At=From});
 }
 UE_LOG(LogTemp,Display,TEXT("S47: taken: the light comes on from %s"),*From.ToCompactString());
 return true;
}

FLinearColor FS47Taken::LightColor(double Time) const
{
 // Never quite one colour: it drifts through its own range, each kind in its own.
 static const FLinearColor Warm[3]={FLinearColor(1.f,.55f,.18f),FLinearColor(1.f,.82f,.45f),FLinearColor(1.f,.28f,.22f)};
 static const FLinearColor Cold[3]={FLinearColor(.82f,.86f,1.f),FLinearColor(.62f,.46f,1.f),FLinearColor(.45f,.95f,.95f)};
 static const FLinearColor Sick[3]={FLinearColor(1.f,.32f,.10f),FLinearColor(.72f,1.f,.30f),FLinearColor(1.f,.70f,.2f)};
 const FLinearColor* P=Taker==ES47Taker::Tall?Cold:Taker==ES47Taker::Crab?Sick:Warm;
 const double U=FMath::Fmod(Time/2.6,3.);const int32 A=FMath::FloorToInt(U);const double F=U-A;
 return FLinearColor::LerpUsingHSV(P[A%3],P[(A+1)%3],float(F*F*(3-2*F)));
}

double FS47Taken::Pulse(double Time) const
{
 // A steady glare broken by bursts of strobe. With calm flashes chosen, it only breathes.
 const bool bCalm=M&&M->Flow&&M->Flow->bCalmFlash;
 const double Breath=.86+.14*FMath::Sin(Time*2.3);
 if(bCalm||Time<2.2)return Breath;
 const double Into=FMath::Fmod(Time-2.2,4.3);
 if(Into<1.15)return FMath::Fmod(Into*11.,1.)<.5?1.25:.06;
 return Breath;
}

void FS47Taken::StepMist(double Dt)
{
 if(!M||!M->Web||!M->Player)return;
 const bool bWant=Now==EStage::Dread||Now==EStage::Flood||Now==EStage::Lift;
 MistK=FMath::FInterpConstantTo(MistK,bWant?1.:0.,Dt,bWant?.16:.3);
 if(MistK<=0&&!Rig)return;
 if(!Rig)Rig=MakeShared<FS47OutsideLight>(M);
 // A mist comes in round them, low at first, and it takes the colour of whatever is shining through it. Under a roof it is
 // thin and pale: the room's own haze is there too, and the shafts take the light's colour from the light.
 const FLinearColor Albedo=!bOutdoors?FLinearColor(.9f,.9f,.92f):Now==EStage::Flood||Now==EStage::Lift?LightColor(Age):FLinearColor(.82f,.8f,.76f);
 Rig->SetAir(MistK,Feet()+FVector(0,1.1,0),Albedo,!bOutdoors);
}

void FS47Taken::ShowLight(double K)
{
 if(!M||!M->Web)return;
 if(!bOutdoors)
 {
  // Gone under a roof from an open-air flood: what was shining there stops.
  if(auto* OldSpot=Spot.Get())OldSpot->SetVisibility(false);
  if(auto* OldFill=Fill.Get())OldFill->SetVisibility(false);
  if(Ufo)Ufo->Hide();
  S47FloodProbe::StopLive(M);
  // One real source out there and nothing else: it cannot come through a wall, and it moves, so what it throws moves.
  if(!Rig)Rig=MakeShared<FS47OutsideLight>(M);
  FS47OutsideLight::FFrame Frame;
  Frame.Aim=Aim;Frame.From=FS47OutsideLight::Swept(From,Aim,Age);Frame.Color=LightColor(Age);Frame.K=K;Frame.Seconds=Age;
  // Only once they are held, in a room with no way in: it comes down on them all the same (TakeNow).
  Frame.bThroughRoof=Now==EStage::Lift&&!LightReaches(Feet()+FVector(0,1.25,0));
  Rig->Show(Frame);
  return;
 }
 auto* L=Spot.Get();
 if(!L)
 {
  L=NewObject<USpotLightComponent>(M->Web.Get(),TEXT("S47TakenFlood"));
  L->SetupAttachment(M->Web->GetRootComponent());L->SetMobility(EComponentMobility::Movable);L->RegisterComponent();
  L->SetIntensityUnits(ELightUnits::Candelas);L->SetCastShadows(true);L->SetVolumetricScatteringIntensity(5.f);
  L->ShadowResolutionScale=4.f;L->SetSourceRadius(55.f);L->SetSoftSourceRadius(90.f);L->MarkRenderStateDirty();L->SetInnerConeAngle(13.f);L->SetOuterConeAngle(24.f);L->SetAttenuationRadius(9000.f);L->SetIndirectLightingIntensity(1.f);
  Spot=L;
 }
 const FLinearColor Col=LightColor(Age);
 L->SetLightColor(Col);
 L->SetWorldLocation(S47Three::ToUE(From));
 L->SetWorldRotation((S47Three::ToUE(Aim)-S47Three::ToUE(From)).Rotation());
 L->SetIntensity(float(9000.*K));L->SetVisibility(K>.001);
 // What the beam throws back: the whole room comes up in it, not just the patch on the wall.
 auto* B=Fill.Get();
 if(!B)
 {
  B=NewObject<UPointLightComponent>(M->Web.Get(),TEXT("S47TakenFill"));
  B->SetupAttachment(M->Web->GetRootComponent());B->SetMobility(EComponentMobility::Movable);B->RegisterComponent();
  B->SetIntensityUnits(ELightUnits::Candelas);B->SetCastShadows(false);B->SetAttenuationRadius(950.f);B->SetVolumetricScatteringIntensity(1.f);
  Fill=B;
 }
 const FVector Toward=(From-Aim).GetSafeNormal();
 B->SetWorldLocation(S47Three::ToUE(Aim+Toward*1.6+FVector(0,.3,0)));
 B->SetLightColor(Col);B->SetIntensity(float((bOutdoors?30.:75.)*K));B->SetVisibility(K>.001);
 if(bOutdoors)
 {
  if(!Ufo)Ufo=MakeUnique<FS47UfoPresentation>(M->Web.Get());
  if(Ufo->Prepare())
  {
   FS47UfoPresentation::FFrame F;F.Position=From;F.GroundTarget=bOverPlace?Aim-FVector(0,1.25,0):Feet();F.Seconds=Age;F.Width=9;F.Opacity=FMath::Min(1.,K);F.Beam=K;F.NearWhite=0;F.bSlowBeam=true;
   Ufo->Show(F);
  }
 }
}

void FS47Taken::HideLight()
{
 if(auto* L=Spot.Get()){L->SetIntensity(0);L->SetVisibility(false);}
 if(auto* B=Fill.Get()){B->SetIntensity(0);B->SetVisibility(false);}
 if(Rig)Rig->Hide();
 if(M&&M->Player)M->Player->MoveScale=1;
 if(M&&M->Audio)M->Audio->HoldRoomTone(1.f,1.2f);
 S47CalicheAccess::SetLampLevel(1);
 if(M&&M->Night&&M->Night->Flashlight)M->Night->Flashlight->Flicker(0,TEXT("taken"));
 if(Ufo)Ufo->Hide();
}

void FS47Taken::White(TOptional<double> K)
{
 if(!bOverlay&&K.IsSet()&&GEngine&&GEngine->GameViewport)
 {
  Overlay=SNew(SS47AwayOverlay);GEngine->GameViewport->AddViewportWidgetContent(Overlay.ToSharedRef(),25);bOverlay=true;
 }
 if(Overlay)Overlay->SetLight(K);
}

void FS47Taken::Lift()
{
 EndRise(); // FF-FARM-MISSING-TIME-01: its hook is not the one to keep under this one
 Now=EStage::Lift;Age=0;
 if(!M||!M->Player)return;
 auto* W=M->Player.Get();
 StartEye=Feet()+FVector(0,W->Eye,0);StartYaw=W->Yaw;StartPitch=W->Pitch;
 BeforeCamera=W->CameraOverride;Hooked=W;bHooked=true;
 const TWeakPtr<bool> Guard=Alive;
 auto Prev=BeforeCamera;
 W->CameraOverride=[this,Guard,Prev](double Dt,const FVector2D& Move,const FVector2D& Look,FS47View& Out)
 {
  if(!Guard.IsValid())return Prev?Prev(Dt,Move,Look,Out):false;
  // Up off the floor, turning over slowly, the head falling back.
  const double T=FMath::Clamp(Age/LiftSeconds,0.,1.),E=T*T*(3-2*T);
  Out.Eye=StartEye+FVector(0,E*(bOutdoors?5.:.9),0);Out.Yaw=StartYaw+E*.5;Out.Pitch=FMath::Lerp(StartPitch,1.2,E);Out.Roll=E*.32;
  return true;
 };
 if(M->Audio)M->Audio->Sfx(TEXT("alienRadio"),FS47Sound{.Gain=.9f,.Rate=.55f});
 UE_LOG(LogTemp,Display,TEXT("S47: taken: lifted"));
}

void FS47Taken::Unhook()
{
 if(bHooked)if(auto* W=Hooked.Get())W->CameraOverride=BeforeCamera;
 BeforeCamera=nullptr;Hooked.Reset();bHooked=false;
}

void FS47Taken::Apply()
{
 if(!M||!M->Freeform||!M->Player)return;
 const bool bOwnTerms=NextTerms.IsSet();
 const FS47TakenTerms T=NextTerms.Get(Terms(Taker));NextTerms.Reset(); // SCEN-PUMP-20261122: a caller's own terms, once
 // FF-FARM-MISSING-TIME-01 (S47TakenWake.h): the night it began counts for the week's length and its waking place; an F10 line's own, once.
 const int32 Night=DevNight>0?DevNight:FS47FreeformSession::NightOf(SafeClock);
 const TOptional<S47TakenWake::EPlace> DevPlace=DevWake.IsSet()?TOptional<S47TakenWake::EPlace>(S47TakenWake::EPlace(FMath::Min<uint8>(DevWake.GetValue(),uint8(S47TakenWake::EPlace::Motel)))):TOptional<S47TakenWake::EPlace>();
 DevWake.Reset();DevNight=0;
 const double Scale=bOwnTerms?1.:S47TakenWake::LengthScale(Taker,Night); // s47.taken.WeekLength: week 2 short, week 4 long
 double Minutes=FMath::FRandRange(float(T.MinMinutes),float(T.MaxMinutes))*Scale;
 // DREAD-HOLE-20261202 (s47.dread.QuietGap, S47Aftermath.h): the first taking says its gap (the lesson); from the second on, nothing does.
 // DREAD-WIRE-20261202 (s47.dread.Ledger): the quiet gap and the gap tape are consequences of the taking itself: never asked of the
 // ledger nor held back by it (its cap, nights, hours), only recorded at the taking (S47Dread30::Record) so the night counts as had.
 const bool bQuiet=FS47Aftermath::QuietFor(FS47Aftermath::QuietGapOn(),M->Freeform->TimesTaken());
 // Once in week three the gap is exactly 47 minutes, last sure clock to the waking (what has gone by since it began counted in).
 // (the ledger's QuietGap variant 1)
 const double Already=FMath::Max(0.,M->Freeform->Clock()-SafeClock);
 // DREAD-QUIET-20261202 (s47.dread.Rhythm): the 47 comes after a dead-quiet night (no signature beat the night before), unless week three
 // is nearly out (from night 20 it takes the first taking it can)
 const bool bExact=bQuiet&&!bOwnTerms&&M->Freeform->Aftermath&&FS47Aftermath::Exact47Due(true,Night,M->Freeform->Aftermath->Exact47Done())&&Already<46*60.
  &&(S47Dread30::CalmEve(Night)||Night>=20);
 if(bExact)Minutes=(47*60.-Already)/60.;
 Seconds=Minutes*60;
 // Once, and whole: the clock, the place and the note together, before anything can be saved in between.
 const FString WasArea=M->Web?M->Web->Area():FString();
 // T16-POWER-20261124 (S47TakenBill.h, s47.taken.RepairBill): whether the truck stood in the light, read before anything moves it
 bool bTruckLit=false;
 {
  const FVector Stood=Feet();const FS47Truck* Tr=M->World?M->World->TruckHere():nullptr;
  bTruckLit=S47TakenBill::TruckInLight(T.bHome,M->World&&M->World->bDriving,Tr!=nullptr,Tr?FVector2D(Tr->Position.X-Stood.X,Tr->Position.Z-Stood.Z).Size():1e9);
 }
 M->Freeform->TakenAway(Seconds);
 FString Costs=M->Freeform->TakenCosts(SafeClock);
 // T16-POWER-20261124: the light's repair on the next sheet, in the note with the rest of what it cost, and in the waking toast (Finish)
 BillFee=M->Freeform->TakenRepair(bTruckLit,S47TakenWake::WeekOf(Night));
 const FString BillNote=S47TakenBill::NoteLine(bTruckLit,BillFee);
 Costs+=BillNote;
 const double WakeClock=M->Freeform->Clock();
 if(bExact&&M->Freeform->Aftermath)M->Freeform->Aftermath->MarkExact47();
 if(bQuiet)S47Dread30::Record(Night,FName(TEXT("QuietGap")),bExact?1:0); // nothing with s47.dread.Ledger 0
 // DREAD-HOLE-20261202 (s47.dread.GapTape): a recorder running through it keeps the hole, written straight onto the running take
 // (FS47Tape::Heard: nothing of it is heard now). From week four, once the mind has learned the player tapes everything, nothing at all.
 int32 GapTapeN=0;bool bTapeErased=false;
 if(FS47Aftermath::GapTapeOn()&&M->Freeform->Tape&&M->Freeform->Tape->Recording())
 {
  FS47Tape& Tape=*M->Freeform->Tape;
  GapTapeN=Tape.RecordingTake();
  TSet<int32> TapedNights;for(const FS47Tape::FTake& Tk:Tape.Takes())if(!Tk.bUnbidden)TapedNights.Add(FS47FreeformSession::NightOf(Tk.Clock));
  TapedNights.Add(Night);
  static IConsoleVariable* const Learn=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.alien.HiveLearn"));
  bTapeErased=FS47Aftermath::TapeErased(true,S47TakenWake::WeekOf(Night),S47Hive::On()&&(!Learn||Learn->GetInt()!=0),TapedNights.Num());
  // Into the take at their places, in order, the take held open to the end of it (FS47Tape::WriteHole); erased, a blank span: nothing
  // kept over it and no hiss on playback. Close to the microphone (at their feet) as loud as it was, the rest as the unplaced are taped.
  TArray<FTapeCue> Cues;GapTapeCues(!bOutdoors,Cues);
  TArray<FS47Tape::FSound> Block;float Span=0;
  for(const FTapeCue& C:Cues)
  {
   FS47Tape::FSound Clip;Clip.At=C.When;Clip.Name=C.Name;Clip.Gain=C.Gain*(C.bAtFeet?1.f:.5f);Clip.Rate=C.Rate;Clip.Lp=C.Lp;
   Block.Add(Clip);Span=FMath::Max(Span,C.When+2.f);
  }
  if(!Tape.WriteHole(Block,Span,bTapeErased))GapTapeN=0; // not enough of the side left: nothing of it on this cassette
  if(GapTapeN>0)S47Dread30::Record(Night,FName(TEXT("GapTape")),bTapeErased?1:0); // DREAD-WIRE-20261202: a consequence (see above)
  UE_LOG(LogTemp,Display,TEXT("S47: dread: the gap on cassette %d (%s, week %d, taped on %d nights)"),GapTapeN,bTapeErased?TEXT("erased"):TEXT("the hole written"),S47TakenWake::WeekOf(Night),TapedNights.Num());
 }
 if(M->Freeform->FarmSite)M->Freeform->FarmSite->SetCalm(WakeClock+3600);
 if(M->Freeform->IndoorDread)M->Freeform->IndoorDread->AfterTaken();
 if(M->Freeform->Aftermath)M->Freeform->Aftermath->AfterTaken(int32(Taker),SafeClock);
 const FVector Before=Feet();
 // N-34 (s47.dread.MarkMoved): from the second taking the player's own pencil mark nearest the place stands where they were taken, with its number;
 // none is added or rubbed out and no rule reads the marks, so no pay or case loses anything. Recorded as the taking's consequence.
 if(CVarS47MarkMoved.GetValueOnGameThread()!=0&&M->Freeform->TimesTaken()>=1&&M->Freeform->Places&&IsValid(M->Web.Get()))
 {
  double Rx=0,Rz=0;
  if(S47OpenLand::RoadOf(M->Web->Area(),Before.X,Before.Z,Rx,Rz)&&S47OpenLand::InRim(Rx,Rz))
  {
   FS47Places& Pl=*M->Freeform->Places;const int32 Mk=Pl.NearestMark(Rx,Rz);
   if(Mk!=INDEX_NONE&&FVector2D::Distance(Pl.MapMarks()[Mk],FVector2D(Rx,Rz))>15.&&Pl.MoveMark(Mk,FVector2D(Rx,Rz)))
   {
    S47Dread30::Record(Night,FName(TEXT("MarkMoved")),S47TakenWake::WeekOf(Night)==3?1:0);
    UE_LOG(LogTemp,Display,TEXT("S47: dread: mark %d moved to where the player was taken (road %.0f %.0f)"),Mk+1,Rx,Rz);
   }
  }
 }
 // N-83 (s47.dread.PlaceGap): where they were taken, in road terms, for the place that keeps minutes (and N-87/N-89's readers)
 if(M->Freeform->Aftermath&&IsValid(M->Web.Get())){double Px=0,Pz=0;if(S47OpenLand::RoadOf(M->Web->Area(),Before.X,Before.Z,Px,Pz))M->Freeform->Aftermath->NoteTakenPlace(Px,Pz,Place);}
 FString Where=TEXT("where I had been standing");
 // FF-FARM-MISSING-TIME-01 (s47.taken.TownWake): taken in Caliche, they come to somewhere else in town by the week. A scenario's own terms
 // (the pump) or its own waking place (the siege's porch, which it puts them on itself) stand; the tall one takes them home as ever.
 S47TakenWake::FWake Wake;
 const bool bSiege=M->Freeform->Happenings&&M->Freeform->Happenings->SiegeTakes();
 const bool bTown=!bOwnTerms&&!bSiege&&!T.bHome&&S47TakenWake::Find(M,Taker,Night,M->Freeform->Seed(),SafeClock,Before,DevPlace,Wake);
 Woke.Empty();RiseKind=0;
 if(T.bHome&&M->World)
 {
  M->World->PlaceTruck(TEXT("saro"));
  if(M->Web->Area()!=TEXT("saro"))M->World->Enter(TEXT("saro"));
  M->Player->Place(9.2,1.2,0);M->Player->Pitch=-.1;
  Where=TEXT("in the yard at SARO. The truck is on its pad and I did not drive it there");
 }
 else if(bTown&&S47TakenWake::Put(M,Wake))
 {
  Where=Wake.Words+Wake.After;Woke=Wake.Words;
  RiseKind=Wake.bOnBack?2:Wake.bLie?1:0;
  // The crab's own, in town as on open ground: the lamp off.
  if(Taker==ES47Taker::Crab&&M->Night&&M->Night->Flashlight)M->Night->Flashlight->bOn=false;
 }
 else if(T.WakeMax>0)
 {
  if(M->Night&&M->Night->Flashlight)M->Night->Flashlight->bOn=false;
  for(int32 I=0;I<40;++I)
  {
   const double A=FMath::FRandRange(0.f,6.283f),D=FMath::FRandRange(float(T.WakeMin),float(T.WakeMax));
   const double X=Before.X+FMath::Cos(A)*D,Z=Before.Z+FMath::Sin(A)*D;
   // Open ground only: not inside a room, a wall or the truck.
   if(!M->Player->OpenLand||!M->Player->OpenLand(X,Z)||!M->Player->Walkable(X,Z))continue;
   if(M->World&&M->World->Indoors(FVector(X,Before.Y+1,Z)))continue;
   bool bClear=true;
   for(const FS47Rect& R:M->Web->Colliders())if(R.bEnabled&&X>R.MinX-.5&&X<R.MaxX+.5&&Z>R.MinZ-.5&&Z<R.MaxZ+.5){bClear=false;break;}
   if(bClear){M->Player->Place(X,Z,A);Where=FString::Printf(TEXT("about %d yards from there, on the ground"),FMath::RoundToInt32(D/10)*10);break;}
  }
 }
 // A frame on the roll that was not taken: no word about it. It is only there in the album, like the others.
 const bool bFrame=M->FieldCamera&&M->FieldCamera->bHave&&M->Night&&M->Night->Album&&M->Night->Album->AddUnbidden(FMath::FRand()<.5f);
 // FIELD-SOURCES-20261114 trinn 3 (review): the roll still in the camera went through the light (FS47FreeformSession::FogTheRoll); the note does not say the film is as left
 const int32 Fogged=M->Freeform?M->Freeform->FogTheRoll():0;
 // After the frame: a frame on the roll is only there if the camera was with them when it was taken. Live games only.
 FString Gone;
 if(M->Freeform->RulesLive()&&M->Freeform->Gear)
 {
  TArray<FString> Names;for(const FString& Item:M->Freeform->Gear->Leave(T.Leaves,WasArea,Before,Place,WakeClock))Names.Add(FS47LeftGear::NameOf(Item));
  if(!Names.IsEmpty())Gone=FString::Printf(TEXT(" My %s %s not on me. It must still be where I stood."),*FString::Join(Names,TEXT(" and ")),Names.Num()>1?TEXT("are"):TEXT("is"));
  // Nothing to go back for: the place is kept, and going back to it in daylight is the case's trace (FS47LeftGear::MarkPlace).
  // Critic round 5: waking up there was the trace, so any filing on THE LOST HOURS counted as carried through.
  else if(!M->Freeform->HasFinding(TEXT("lost_ground")))M->Freeform->Gear->MarkPlace(WasArea,Before,Place,WakeClock);
 }
 const TCHAR* const Mark=Taker==ES47Taker::Crab?TEXT("There is dirt down the front of my jacket and my palms are scraped."):Taker==ES47Taker::Shade?TEXT("My hands are cold to the wrist, and I did not close my eyes."):Taker==ES47Taker::Tall?TEXT("My boots are on and tied, tighter than I tie them."):Taker==ES47Taker::Grade?FS47Grade::ComeToMark():Taker==ES47Taker::Ridge?TEXT("My clothes smell sweet, like hot metal, and there is a rust-coloured film on the backs of my hands."):TEXT("There is dried blood under my nose, and it is not sore.");
 if(!bQuiet)Note=FString::Printf(TEXT("%s. Last time I am sure of: %s. When I next looked: %s, a gap of about %d minutes I cannot account for. I came to %s. %s %s are as I left them.%s%s"),*Place,*ClockText(SafeClock),*ClockText(WakeClock),FMath::RoundToInt32((WakeClock-SafeClock)/60.),*Where,Mark,bFrame||Fogged>0?TEXT("My papers"):TEXT("My film and papers"),*(Gone+(Fogged>0?FString(TEXT(" The back of the camera is warm to the touch.")):FString())),*Costs);
 // DREAD-HOLE-20261202: quiet, the record keeps where they came to and what the body says, never the clock or the windows that went by
 // (the costs still fall, on the sheets): the station's rules still count the taking (its "taken-" key), the gap waits to be measured.
 else Note=FString::Printf(TEXT("%s. I came to %s. %s %s are as I left them.%s%s"),*Place,*Where,Mark,bFrame||Fogged>0?TEXT("My papers"):TEXT("My film and papers"),*(Gone+(Fogged>0?FString(TEXT(" The back of the camera is warm to the touch.")):FString())),*BillNote);
 Note[0]=FChar::ToUpper(Note[0]);
 const FString TakenKey=FString::Printf(TEXT("taken-%d-%d"),M->Freeform->Day(),int32(SafeClock));
 M->Freeform->RecordEvidence(TakenKey,Note);
 // DREAD-HOLE-20261202: the gap kept for a clock to measure (quiet), or for its cassette to be played back (GapTape)
 QuietWhere.Empty();
 if(M->Freeform->Aftermath&&(bQuiet||GapTapeN>0))
 {
  FS47Aftermath::FGap Gap;Gap.Safe=SafeClock;Gap.Wake=WakeClock;Gap.Place=Place;Gap.Record=TakenKey;Gap.TapeN=GapTapeN;Gap.bErased=bTapeErased;Gap.bMeasured=!bQuiet;
  M->Freeform->Aftermath->KeepGap(Gap);
 }
 if(bQuiet)QuietWhere=!Woke.IsEmpty()?Woke:T.bHome?FString(TEXT("in the yard at SARO")):Where.StartsWith(TEXT("about "))?FString(TEXT("on open ground")):FString(TEXT("where you stood"));
 // The rest after it is the data file's (rest_after.taken), not a number of its own.
 if(M->Freeform->Director)M->Freeform->Director->RestFor(M->Rhythm?M->Rhythm->Data().RestTaken:1800.);
 // FF-FARM-MISSING-TIME-01 (s47.taken.WakeSound): coming to is heard, from the dark, wherever it is.
 S47TakenWake::ComeTo(M,Feet());
 UE_LOG(LogTemp,Display,TEXT("S47: taken away for %.0f minutes (night %d, week %d, %.2f of the span), %s"),Minutes,Night,S47TakenWake::WeekOf(Night),Scale,*Where); GateOpenNight=-1;
}

void FS47Taken::Finish()
{
 Now=EStage::None;Age=0;InLight=0;bOverPlace=false;HideLight();White(TOptional<double>());Unhook();
 if(M&&M->UI)
 {
  M->UI->Fade(false);
  // FF-FARM-MISSING-TIME-01: woken somewhere else in town, the place first.
  const FString Came=Woke.IsEmpty()?FString():TEXT("You come to ")+Woke+TEXT(". ");
  // DREAD-HOLE-20261202 (s47.dread.QuietGap): from the second taking, where they come to and nothing else
  if(Seconds>0&&M->Freeform&&!QuietWhere.IsEmpty())M->UI->Toast(QuietToast(QuietWhere,S47TakenBill::ToastLine(BillFee)),BillFee<=0?5:8);
  else if(Seconds>0&&M->Freeform)M->UI->Toast(FString::Printf(TEXT("%s%s by your watch.%s Noted in your field records (%s)."),*Came,*ClockText(M->Freeform->Clock()),*S47TakenBill::ToastLine(BillFee),*S47Keys::Said(TEXT("notebook"))),Came.IsEmpty()&&BillFee<=0?7:9); // T16-POWER-20261124: the repair's sum
 }
 Seconds=0;BillFee=0;QuietWhere.Empty();
 BeginRise(); // FF-FARM-MISSING-TIME-01: on the ground in town, getting up (nothing when Apply found none)
 if(M)M->RequestAutosave();
}

void FS47Taken::BeginRise()
{
 const uint8 Kind=RiseKind;RiseKind=0;
 if(!Kind||!M||!M->Player)return;
 EndRise();
 AS47Walker* W=M->Player.Get();
 bRising=true;bRiseOnBack=Kind==2;RiseAge=0;
 RiseBefore=W->CameraOverride;RiseHooked=W;
 const TWeakPtr<bool> Guard=Alive;
 auto Prev=RiseBefore;
 W->CameraOverride=[this,Guard,Prev](double Dt,const FVector2D& Move,const FVector2D& Look,FS47View& Out)
 {
  if(!Guard.IsValid()||!bRising)return Prev?Prev(Dt,Move,Look,Out):false;
  const AS47Walker* P=RiseHooked.Get();
  if(!P)return Prev?Prev(Dt,Move,Look,Out):false;
  // Still a moment on the ground (on the side, the room tipped over; or on the back, the sky over the graves), then up to the eye's own
  // height, the head righting itself, to the walker's own view: given back there, nothing jumps.
  const double U=FMath::Clamp((RiseAge-GetUpStill)/(GetUpSeconds-GetUpStill),0.,1.),E=U*U*(3-2*U);
  Out.Eye=FVector(P->Pos.X,P->FloorY+FMath::Lerp(bRiseOnBack?.25:.3,P->Eye,E),P->Pos.Z);
  Out.Yaw=P->Yaw+(1-E)*(bRiseOnBack?0.:.35);
  Out.Pitch=FMath::Lerp(bRiseOnBack?1.05:-.12,P->Pitch,E);
  Out.Roll=(1-E)*(bRiseOnBack?.08:1.3);
  return true;
 };
 UE_LOG(LogTemp,Display,TEXT("S47: taken: coming to on the ground (%s), getting up over %.1f s"),bRiseOnBack?TEXT("on the back"):TEXT("on the side"),GetUpSeconds);
}

void FS47Taken::EndRise()
{
 if(!bRising)return;
 bRising=false;RiseAge=0;
 if(AS47Walker* W=RiseHooked.Get())W->CameraOverride=RiseBefore;
 RiseBefore=nullptr;RiseHooked.Reset();
}

void FS47Taken::GiveUp()
{
 if(Now==EStage::Dread||Now==EStage::Flood)
 {
  // Out of it with the roof still over them: that room will know them again, later.
  if(Now==EStage::Flood&&!bOutdoors&&M&&M->Freeform&&M->Freeform->IndoorDread&&!FloodArea.IsEmpty())M->Freeform->IndoorDread->SurvivedFlood(FloodFeet,FloodArea,int32(Taker),Place);
  Now=EStage::None;Age=0;InLight=0;bOverPlace=false;HideLight();UE_LOG(LogTemp,Display,TEXT("S47: taken: the light goes out"));
 }
}

void FS47Taken::Stop()
{
 const bool bLive=!IsEngineExitRequested()&&!IsGarbageCollecting()&&IsValid(M)&&!M->HasAnyFlags(RF_BeginDestroyed|RF_FinishDestroyed);
 Alive=MakeShared<bool>(true);
 Now=EStage::None;Age=0;Seconds=0;bOverPlace=false;
 RiseKind=0;DevWake.Reset();DevNight=0; // FF-FARM-MISSING-TIME-01
 QuietWhere.Empty(); // DREAD-HOLE-20261202
 if(bLive)
 {
  EndRise();Unhook();HideLight();White(TOptional<double>());
  if(auto* L=Spot.Get())L->DestroyComponent();
  if(auto* B=Fill.Get())B->DestroyComponent();
  if(Rig)Rig->Stop();
  if(Overlay&&GEngine&&GEngine->GameViewport)GEngine->GameViewport->RemoveViewportWidgetContent(Overlay.ToSharedRef());
  if(Ufo)Ufo->Hide();
 }
 Ufo.Reset();Overlay.Reset();bOverlay=false;Spot.Reset();Fill.Reset();Rig.Reset();MistK=0;
 bRising=false;RiseBefore=nullptr;RiseHooked.Reset();
}

void FS47Taken::Step(double Dt)
{
 if(!M||!M->Player||!M->Freeform||!M->Audio||Dt<=0)return;
 // PROOF-W4-20261125 (s47.taken.AgeAtPace): at the natural run's pace, in pieces of a quarter second (as the highway passage), so that
 // every stage still sees each of its moments; at the wheel the pace is 1 and this is one piece of Dt, as before.
 const double TakenPace=Now==EStage::None?1.:AgePace(CVarS47TakenAgeAtPace.GetValueOnGameThread()!=0,M->Freeform->Director?M->Freeform->Director->TestPaceNow():1.);
 if(TakenPace<=1.){StepPiece(Dt);return;}
 double Left=Dt*TakenPace;
 while(Left>1e-9){const double Piece=FMath::Min(Left,.25);StepPiece(Piece);Left-=Piece;if(Now==EStage::None)break;}
}
void FS47Taken::StepPiece(double Dt)
{
 if(!M||!M->Player||!M->Freeform||!M->Audio||Dt<=0)return;
 StepMist(Dt);
 // FF-FARM-MISSING-TIME-01: getting up off the ground in town, held with the game behind a menu; anything new under way ends it.
 if(bRising){if(Now!=EStage::None)EndRise();else if(!(M->bPausedByMenu||M->ModalOpen())&&(RiseAge+=Dt)>=GetUpSeconds)EndRise();}
 if(Now==EStage::None)return;
 if(M->Freeform->Dead()){GiveUp();return;}
 // Held with the game: a menu or a panel is no time spent in the light.
 if(M->bPausedByMenu||M->ModalOpen())return;
 Age+=Dt;
 if(M->Night&&M->Night->Flashlight)M->Night->Flashlight->Flicker(Now==EStage::Dread?.3+.45*FMath::Abs(FMath::Sin(Age*1.7)):Now==EStage::Flood?.85:0.,TEXT("taken"));
 if(Now==EStage::Dread)M->Audio->HoldRoomTone(.15f,.8f);
 // The night outside stops too, wherever it began from; a stretch at a time, so it comes back by itself.
 if(Now==EStage::Dread||Now==EStage::Flood)
 {
  HushIn-=Dt;
  if(HushIn<=0&&M->Audio->Night.IsValid()){HushIn=3;M->Audio->Night->Hush(5,.05,.8,3);}
 }
 else HushIn=0;
 if(Now==EStage::Dread)
 {
  // The room's own lamp is failing.
  S47CalicheAccess::SetLampLevel(.55+.45*FMath::Sin(Age*7.3)*FMath::Sin(Age*2.1));
  // Someone on the roof, going over and back. Then something said, not quite language.
  StepIn-=Dt;
  if(StepIn<=0)
  {
   StepIn=FMath::FRandRange(.55f,1.3f);
   const FVector Over=Feet()+FVector(0,3.4,0);
   StepAt+=(Over+FVector(FMath::Sin(Age*.6)*4,0,FMath::Cos(Age*.43)*4)-StepAt)*.3;
   M->Audio->Sfx(TEXT("stepConcrete0"),FS47Sound{.Gain=.8f,.Rate=FMath::FRandRange(.72f,.92f),.At=StepAt});
  }
  TalkIn-=Dt;
  if(TalkIn<=0)
  {
   TalkIn=FMath::FRandRange(5.f,8.f);
   if(M->FieldRadio)M->FieldRadio->Talk(StepAt+FVector(1.5,-1,1));
  }
  // A door in the house moves, with nobody at it. A shut one comes open: one standing open may be the one a visit just left.
  if(!bDoorDone&&Age>=6.5)
  {
   bDoorDone=true;
   if(M->Freeform->HouseDoors&&M->Web->Area()==TEXT("saro"))
   {
    double Best=11;int32 Door=INDEX_NONE;
    for(const auto& Plan:S47FarmHouse::DoorPlans())
    {
     const int32 I=M->Freeform->HouseDoors->IndexOf(Plan.Name);if(I==INDEX_NONE||M->Freeform->HouseDoors->IsOpen(I))continue;
     const FVector P=Plan.From+FVector(-24,0,300);
     const double D=FVector2D::Distance(FVector2D(P.X,P.Z),FVector2D(M->Player->Pos.X,M->Player->Pos.Z));
     if(D<Best&&D>1.4){Best=D;Door=I;}
    }
    if(Door!=INDEX_NONE)M->Freeform->HouseDoors->Use(Door);
   }
   else if(M->Web->Area()==TEXT("diner")||M->Web->Area()==TEXT("road"))S47CalicheAccess::MoveNearestDoor(Feet(),11);
  }
  if(Age>=DreadSeconds&&!StartFlood())GiveUp();
  return;
 }
 if(Now==EStage::Flood)
 {
  // Over a place first (BeginOver): faint and standing still, for as long as the warning takes. Otherwise Lit is Age.
  const double Lit=Age-(bOverPlace?OverWarnSeconds:0.);
  const double K=Lit<0?.05:Pulse(Lit)*FMath::Clamp(Lit/.18,0.,1.)*(1-FMath::SmoothStep(FloodSeconds-1.2,FloodSeconds,Lit));
  // SNEAK-20261108: a crouching chest is lower, under a sill sooner, and the light comes on to it a little slower (S47Sneak.h).
  const double LowK=M->Player?M->Player->Sneak():0.;
  const FVector Chest=Feet()+FVector(0,S47Sneak::ChestHeight(LowK),0);
  // It looks for them at walking pace, so a shadow or a wall is a real way out.
  S47CalicheAccess::SetLampLevel(0);
  // From where it stands just now: under a roof it drifts, and being in the light is being in what is seen.
  const FVector Base=From;
  if(!bOutdoors)From=FS47OutsideLight::Swept(From,Aim,Age);
  const bool bReach=LightReaches(Chest);
  From=Base;
  if(Lit>=0&&(bReach||!bSpill))Aim=FMath::VInterpConstantTo(Aim,Chest,Dt,1.5*S47Sneak::TrackPace(LowK));
  ShowLight(K);
  const bool bCaught=Lit>=0&&FVector::Dist(Aim,Chest)<1.6&&bReach;
  InLight=bCaught?InLight+Dt:FMath::Max(0.,InLight-Dt*.6);
  // The legs go: the longer in it, the harder to leave it.
  M->Player->MoveScale=FMath::Lerp(1.,.22,FMath::Clamp(InLight/TakenAfter,0.,1.));
  if(InLight>=TakenAfter){M->Player->MoveScale=1;Lift();return;}
  if(Lit>=FloodSeconds||(M->World&&M->World->bDriving))GiveUp();
  return;
 }
 if(Now==EStage::Lift)
 {
  ShowLight(1+Age*.4);
  White(FMath::SmoothStep(LiftSeconds*.45,LiftSeconds,Age));
  if(Age>=LiftSeconds)
  {
   Now=EStage::Away;Age=0;HideLight();
   if(M->UI)M->UI->Fade(true);
  }
  return;
 }
 if(Now==EStage::Away)
 {
  // Sound and picture gone; the time passes out here, once. Nothing to walk with till it is back.
  M->Player->MoveScale=0;
  if(Seconds<=0&&Age>=.5)
  {
   White(TOptional<double>());Unhook();Apply();
  }
  if(Age>=3.)Finish();
 }
}

void FS47Taken::GapTapeCues(bool bIndoors,TArray<FTapeCue>& Out)
{
 Out.Reset();
 // the wind first, as it was; then the night stops (nothing at all for a few seconds of tape)
 Out.Add({0.f,TEXT("gust"),.75f,1.f,0.f,false});
 Out.Add({.4f,TEXT("wind"),.6f,1.f,0.f,false});
 // the call, from above and far off; a carrier held on one note, long
 Out.Add({7.5f,TEXT("alienRadio"),.55f,.55f,2600.f,false});
 Out.Add({10.5f,TEXT("drone_52"),.6f,1.f,0.f,false});
 Out.Add({14.f,TEXT("drone_52"),.5f,1.f,0.f,false});
 // somebody breathing slowly, close to the microphone, as in sleep
 for(int32 K=0;K<4;++K)Out.Add({18.f+K*3.2f,K%2?TEXT("shedbreath1"):TEXT("shedbreath0"),.32f,.62f,1300.f,true});
 // and footsteps, walking, right where they stood still
 for(int32 K=0;K<14;++K)Out.Add({31.f+K*.58f,bIndoors?(K%2?TEXT("stepConcrete1"):TEXT("stepConcrete0")):(K%2?TEXT("stepGravel1"):TEXT("stepGravel2")),.8f,.92f+.02f*(K%3),0.f,true});
}

// SLEEP-TAPE-20261205 (N-35): the recorder on the hall dresser while the player slept (FS47Tape::AfterSleep). Only the hole's sounds.
void FS47Taken::SleepTapeCues(int32 Variant,TArray<FTapeCue>& Out)
{
 Out.Reset();
 // somebody breathing slowly, right at the microphone, as in sleep (the hole's breath: slowed, the top gone)
 const auto Breath=[&Out](float From,float Gain){for(int32 K=0;K<4;++K)Out.Add({From+K*3.4f,K%2?TEXT("shedbreath1"):TEXT("shedbreath0"),Gain+.03f*K,.62f,1300.f,true});};
 // footsteps on concrete coming nearer: faint and dull far off, full and clear at the microphone, and then they stop there
 const auto Steps=[&Out](float From){for(int32 K=0;K<12;++K)Out.Add({From+K*.62f,K%2?TEXT("stepConcrete1"):TEXT("stepConcrete0"),.12f+.07f*K,.92f+.02f*(K%3),K<11?700.f+K*280.f:0.f,true});};
 if(Variant%2==0){Breath(1.f,.32f);Steps(14.5f);}
 else{Steps(1.f);Breath(10.5f,.34f);}
}

float FS47Taken::SleepTapeSpan(const TArray<FTapeCue>& Cues)
{
 return Cues.IsEmpty()?0.f:Cues.Last().When+2.5f; // a little of the hall after the last of it, then the take ends
}

FString FS47Taken::QuietToast(const FString& Where,const FString& Bill)
{
 return FString::Printf(TEXT("You come to %s.%s"),*Where,*Bill);
}

bool FS47Taken::SelfTest(TArray<FString>& Lines)
{
 bool OK=true;
 const auto Check=[&](bool B,const TCHAR* Why){OK&=B;Lines.Add(FString::Printf(TEXT("%s taken: %s"),B?TEXT("PASS"):TEXT("FAIL"),Why));};
 const auto& R=Terms(ES47Taker::Roswell);const auto& C=Terms(ES47Taker::Crab);const auto& T=Terms(ES47Taker::Tall);
 Check(R.MaxMinutes<=C.MinMinutes&&C.MaxMinutes<=T.MinMinutes,TEXT("each kind of taker costs more time than the one before"));
 Check(!RestRefuses(4,0,9)&&RestRefuses(4,14,14)&&RestRefuses(4,14,17)&&!RestRefuses(4,14,18)&&!RestRefuses(0,14,15)&&!RestRefuses(4,14,13),TEXT("PROOF-1: after a taking the gate rests four nights with s47.loop.TakenRest 4 (0 = no rest, as before)"));
 Check(RestRefuses(2,14,14)&&RestRefuses(2,14,15)&&!RestRefuses(2,14,16)&&!RestRefuses(2,14,13)&&!RestRefuses(2,0,1),
  TEXT("TOM-1127-23: by default (s47.loop.TakenRest 2) the gate rests two nights after a taking: shut on its night and the next, open the night after"));
 // N-52 (s47.town.Refuge29): the cinema keeps the player on night 29
 Check(RefugeRefuses(true,29,true,true),TEXT("N-52: night 29, the marquee's light up, inside the cinema: the refuge refuses the taking"));
 Check(!RefugeRefuses(true,28,true,true)&&!RefugeRefuses(true,29,false,true)&&!RefugeRefuses(true,29,true,false)&&!RefugeRefuses(true,30,true,true),
  TEXT("N-52: night 28 or 30, the marquee's light down, or outside the cinema: no refuge (the normal rules)"));
 Check(!RefugeRefuses(false,29,true,true),TEXT("N-52: s47.town.Refuge29 0: never a refuge (as before)"));
 {
  FS47Taken Probe(nullptr);Probe.GateRefugeOverride=true;
  const bool bShut=!Probe.Gate(false)&&Probe.GateRefused==1;
  const bool bCrew=Probe.CrewAwayRefuses(ES47Taker::Roswell,false)==false; // (no session: CrewAway has nothing to refuse with; Gate is the one asked first)
  const bool bForced=Probe.Gate(true)&&!Probe.CrewAwayRefuses(ES47Taker::Roswell,true);
  Check(bShut&&bCrew&&bForced,TEXT("N-52: in the refuge the gate refuses, and a forced taking (F10, a test) still goes through"));
 }
 Check(R.bLift&&!C.bLift&&T.bLift,TEXT("the crab takes in the dark, the others in the light"));
 Check(R.WakeMax==0&&!R.bHome&&C.WakeMin>=100&&!C.bHome&&T.bHome,TEXT("each comes to in its own place"));
 Check(R.Leaves==0&&C.Leaves==1&&T.Leaves==2,TEXT("the further off they wake, the more stays behind"));
 {const auto& Sh=Terms(ES47Taker::Shade);Check(!Sh.bLift&&Sh.WakeMax==0&&!Sh.bHome&&Sh.Leaves==0&&Sh.MinMinutes>=R.MinMinutes&&Sh.MaxMinutes<=C.MaxMinutes,TEXT("the one in the dark takes an hour or so, at once, and they come to where they stood"));} // SCEN-SHADOWMAN-20261121
 {const auto& Gr=Terms(ES47Taker::Grade);Check(Gr.bLift&&Gr.WakeMax==0&&!Gr.bHome&&Gr.Leaves==0&&Gr.MinMinutes>=R.MinMinutes&&Gr.MaxMinutes<=C.MaxMinutes&&FCString::Strlen(FS47Grade::ComeToMark())>0&&!FString(FS47Grade::ComeToMark()).Contains(TEXT("blood")),TEXT("the short one on the grade lifts them in its warm light for an hour or two, they come to where they stood, and the morning note is its own"));} // SCEN-GRADE-20261122
 {const auto& Rg=Terms(ES47Taker::Ridge);Check(Rg.bLift&&Rg.WakeMax==0&&!Rg.bHome&&Rg.Leaves==0&&Rg.MinMinutes==90&&Rg.MaxMinutes==150&&Rg.Light.R>.9f&&Rg.Light.G<.3f,TEXT("the one in the red mist lifts them in a red light, an hour and a half to two and a half, and they come to where they stood"));} // SCEN-REDHILL-20261122
 // Who comes where, from the visit's own dice: each kind can be drawn at each place, only in its hours.
 {
  int32 Farm[3]={0,0,0},Town[3]={0,0,0},Early[3]={0,0,0};
  for(int32 I=0;I<1000;++I)
  {
   const float Roll=(I+.5f)/1000.f;
   ++Farm[FS47FarmSite::PickWho(TEXT("farm"),4.,Roll)];++Town[FS47FarmSite::PickWho(TEXT("cinema"),4.,Roll)];++Early[FS47FarmSite::PickWho(TEXT("farm"),2.5,Roll)];
  }
  Check(Farm[0]>0&&Farm[1]>0&&Farm[2]>0&&Town[0]>0&&Town[1]>0&&Town[2]>0,TEXT("all three kinds can come, at the farm and in town"));
  Check(Farm[1]>Town[1]&&Town[0]>Farm[0],TEXT("the crab keeps to open ground, town is mostly the small ones"));
  Check(Early[2]==0&&Early[0]>0&&Early[1]>0,TEXT("the tall one keeps to the last of the night"));
 }
 {
  int32 Open[3]={0,0,0};for(int32 I=0;I<1000;++I)++Open[FS47FarmSite::PickWho(TEXT("field"),4.,(I+.5f)/1000.f)];
  Check(Open[0]>0&&Open[1]>Open[0]&&Open[2]>0,TEXT("out in the open it is mostly the crab, and the others can come"));
  Check(FS47FarmSite::OutOnFoot(TEXT("road"),900,false,false)&&FS47FarmSite::OutOnFoot(TEXT("saro"),300,false,false)&&!FS47FarmSite::OutOnFoot(TEXT("saro"),100,false,false)&&!FS47FarmSite::OutOnFoot(TEXT("road"),900,true,false)&&!FS47FarmSite::OutOnFoot(TEXT("road"),900,false,true)&&!FS47FarmSite::OutOnFoot(TEXT("room6"),900,false,false),TEXT("a field visit wants someone on foot, under no roof, away from the station"));
 }
 const double Night2=86400.+19*3600.;
 Check(!FS47FarmSite::TheirHours(Night2)&&!FS47FarmSite::TheirHours(Night2+4.5*3600.)&&FS47FarmSite::TheirHours(Night2+7.5*3600.)&&!FS47FarmSite::TheirHours(Night2+12*3600.),TEXT("no body before about two in the morning, none after six"));
 // VISIT-DAWN-20261113 (play39 m1tour2): a field visit begun at 03:52 on night 9 held the ground to 20:19 the next evening and took the player then.
 {
  const double Begun=8*86400.+3*3600.+52*60.,SixThen=8*86400.+6*3600.,TookAt=9*86400.+20*3600.+19*60.;
  const double By=FS47FarmSite::VisitDeadline(Begun);
  Check(By==SixThen&&By<TookAt&&!FS47FarmSite::TheirHours(By)&&FS47FarmSite::TheirHours(By-60),TEXT("a visit begun at 03:52 is over by six that morning, as their hours end"));
  Check(FS47FarmSite::VisitDeadline(8*86400.+5*3600.+59*60.)==SixThen,TEXT("a visit begun a minute before six is over at six"));
  Check(FS47FarmSite::VisitDeadline(8*86400.+23*3600.)==9*86400.+2*3600.&&FS47FarmSite::VisitDeadline(8*86400.+14*3600.)==8*86400.+17*3600.,TEXT("begun at any other hour (a test's), a visit lasts at most three hours of the clock"));
  bool bBounded=true;
  for(int32 Min=0;Min<24*60;Min+=7){const double At=8*86400.+Min*60.,Until=FS47FarmSite::VisitDeadline(At);bBounded&=Until>At&&Until<=At+FS47FarmSite::MaxVisitHours*3600.&&(FS47FarmSite::ByDaylight(At)||!FS47FarmSite::ByDaylight(Until-1));}
  Check(bBounded,TEXT("whenever it begins, a visit ends within three hours, and one begun in the dark never runs on into the daylight"));
 }
 OK&=FS47IndoorDread::SelfTest(Lines);
 OK&=FS47Aftermath::SelfTest(Lines);
 OK&=S47TakenWake::SelfTest(Lines); // FF-FARM-MISSING-TIME-01
 OK&=S47TakenBill::SelfTest(Lines); // T16-POWER-20261124
 // DREAD-HOLE-20261202
 {
  TArray<FTapeCue> Out,In;GapTapeCues(false,Out);GapTapeCues(true,In);
  bool bInside=Out.Num()==In.Num()&&Out.Num()>=10,bOrder=true,bSilence=true,bSteps=false,bBreath=false;
  for(int32 I=0;I<Out.Num();++I)
  {
   bInside&=Out[I].When>=0&&Out[I].When<FS47Tape::SideSeconds;
   if(I>0)bOrder&=Out[I].When>=Out[I-1].When;
   bSilence&=Out[I].When<1.f||Out[I].When>=6.f; // the night stops: nothing between the wind and the call
   bSteps|=FString(Out[I].Name).StartsWith(TEXT("stepGravel"))&&Out[I].bAtFeet&&FString(In[I].Name).StartsWith(TEXT("stepConcrete"));
   bBreath|=FString(Out[I].Name).StartsWith(TEXT("shedbreath"))&&Out[I].Rate<.8f;
  }
  Check(bInside&&bOrder&&bSilence&&bSteps&&bBreath&&FString(Out[0].Name)==TEXT("gust")&&FString(Out.Last().Name).StartsWith(TEXT("step")),
   TEXT("DREAD-HOLE: the hole on tape is wind, a silence, a call, a held tone, slow breathing and footsteps where they stood, inside one side of the cassette"));
  const FString Q=QuietToast(TEXT("where you stood"),FString());
  Check(Q==TEXT("You come to where you stood.")&&!Q.Contains(TEXT(":"))&&!Q.Contains(TEXT("record")),TEXT("DREAD-HOLE: a quiet waking says where, never the clock or the records"));
 }
 // SLEEP-TAPE-20261205 (N-35): the sleep's take is the hole's own sounds, in order, inside one side, breath then steps (variant 1 the other way)
 {
  bool bOk=true;
  for(int32 V=0;V<2;++V)
  {
   TArray<FTapeCue> Cs;SleepTapeCues(V,Cs);
   const float Span=SleepTapeSpan(Cs);
   bool bBreath=false,bSteps=false,bNear=true;float LastStep=-1;int32 FirstBreath=-1,FirstStep=-1;
   bOk&=Cs.Num()==16&&Span>=FS47Tape::MinHole&&Span<FS47Tape::SideSeconds;
   for(int32 I=0;I<Cs.Num();++I)
   {
    const FString N(Cs[I].Name);
    bOk&=Cs[I].bAtFeet&&Cs[I].When>=0&&Cs[I].When<Span&&(I==0||Cs[I].When>=Cs[I-1].When);
    if(N.StartsWith(TEXT("shedbreath"))){bBreath=true;if(FirstBreath<0)FirstBreath=I;}
    else if(N.StartsWith(TEXT("stepConcrete"))){bSteps=true;if(FirstStep<0)FirstStep=I;bNear&=Cs[I].Gain>LastStep;LastStep=Cs[I].Gain;}
    else bOk=false; // nothing but the hole's breath and the concrete steps
   }
   bOk&=bBreath&&bSteps&&bNear&&(V==0?FirstBreath<FirstStep:FirstStep<FirstBreath);
  }
  Check(bOk,TEXT("SLEEP-TAPE: the sleep's take is the hole's breathing at the microphone and steps on concrete coming nearer (the other way round the second time), inside one side"));
 }
 // PROOF-W4-20261125
 Check(AgePace(true,60.)==60.&&AgePace(true,1.)==1.&&AgePace(true,.2)==1.&&AgePace(true,500.)==60.&&AgePace(false,60.)==1.,TEXT("PROOF-W4: a taking ages at the natural run's pace, never under real seconds, never over x60; at the wheel (pace 1) and with s47.taken.AgeAtPace 0 by real seconds"));
 {
  const int32 TooMany=FS47Predecessor::TakenTooOften;
  Check(!LastStretchRefuses(true,TooMany-2,TooMany,true,false)&&LastStretchRefuses(true,TooMany-1,TooMany,true,false)&&!LastStretchRefuses(true,TooMany-1,TooMany,true,true)&&LastStretchRefuses(true,TooMany,TooMany,true,false)
   &&!LastStretchRefuses(true,TooMany-1,TooMany,false,false)&&!LastStretchRefuses(false,TooMany-1,TooMany,true,false),
   TEXT("PROOF-W4: with the next stretch the last, no taking in the building or at SARO, out in the county as before; not before, not once her assessment is decided, not with s47.loop.LastStretchOut 0"));
 }
 return OK;
}
