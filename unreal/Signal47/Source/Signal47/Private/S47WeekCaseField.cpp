#include "S47WeekCaseField.h"
#include "S47DreadHaunt.h" // DREAD-SETS-20261202 (s47.horror.SetsQuiet)
#include "S47Attention.h"
#include "S47Audio.h"
#include "S47CaseShot.h"
#include "S47CaseTokens.h"
#include "S47DishArray.h"
#include "S47Drive.h"
#include "S47Feedback.h"
#include "S47FieldRadio.h"
#include "S47Flashlight.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47FreeformCases.h"
#include "S47FreeformDirector.h"
#include "S47FreeformWorld.h"
#include "S47FarmSite.h"
#include "S47Happenings.h"
#include "S47HighwayUfo.h"
#include "S47Keys.h"
#include "S47LoudSlots.h"
#include "S47NightTally.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47NightRhythm.h"
#include "S47NightTiers.h"
#include "S47Omen.h"
#include "S47PaleBody.h"
#include "S47Rhythm.h"
#include "S47Rumble.h"
#include "S47SaroNight.h"
#include "S47SaroPower.h"
#include "S47SaroSave.h"
#include "S47Script.h"
#include "S47ScriptPlayer.h"
#include "S47ShedSound.h"
#include "S47Sneak.h"
#include "S47Stress.h"
#include "S47SpineBeats.h"
#include "S47Taken.h"
#include "S47Three.h"
#include "S47TripoCreature.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47WeekCaseChurch.h"
#include "S47WeekCasePost.h"
#include "S47World.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "CoreGlobals.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UObject/GarbageCollection.h"
#include "UObject/UObjectIterator.h"
#include <limits>

DEFINE_LOG_CATEGORY_STATIC(LogS47WeekField,Log,All);

// WEEK4-CASE-20261202: the week's case in week four, on SARO's antenna field. See S47WeekCaseField.h. The machine is the shed's
// (FS47WeekCase::StepState); the hours are the church's (by the tiers); here are its place, the power, the figure and its words.
static constexpr int32 WeekCase4Default=1;
static TAutoConsoleVariable<int32> CVarWeekCase4(TEXT("s47.week.Case4"),WeekCase4Default,TEXT("WEEK4-CASE-20261202 (UKESAKER §2, week four): 1 the week's case in week four on SARO's antenna field (night 26 when free, else one of 23 to 28 from the seed, never on the big night's round 3): after one the array's red lamps die dish by dish toward the station and the station's power goes, something tall stands between the dishes, walks toward the buildings and searches the field (low and dark), the power comes back at the far cabinet with its green battery light and one dish stays pointing high; ways out A to E as the shed's. 0 = as before: week four has no case."),ECVF_Default);

// HORROR-SETS-20261202 (the horror critique of FELT-0212, 9 and 10: S47WeekCaseField.h)
static TAutoConsoleVariable<int32> CVarCase4Pace(TEXT("s47.week.Case4Pace"),1,TEXT("HORROR-SETS-20261202: 1 week four's case has no metronome: the looks come after seeded gaps of 14 to 34 s (the whole within 10% of before), the array dies at 0.5 to 1.1 s a dish unevenly with a relay's clack at each, walking in toward the player, the figure's breath stops 2 s before each look, and a thought about what happens only when the player is not facing it (the search's only at the first look); 0 as WEEK4-CASE (a look every 22 s, the array gone in 0.24 s steps, every beat said)."),ECVF_Default);
static TAutoConsoleVariable<int32> CVarCase4Felt(TEXT("s47.week.Case4Felt"),1,TEXT("HORROR-SETS-20261202: 1 week four's case is felt on the pad: a tick with each relay's clack (stronger the nearer), a low rumble of 1.2 s as the station's power is cut, found: a thump, the view shaken and a start, passed over: one held heartbeat; 0 none of it."),ECVF_Default);

namespace S47Hap
{
 bool Clean(const FString& Text);
 FString ClockText(double Clock);
}
namespace S47WeekField
{
 constexpr uint32 SaltNight=0x57463431u,SaltAuto=0x57463432u,SaltLen=0x57463433u,SaltLook=0x57463434u,SaltGap=0x57463435u,SaltDark=0x57463436u,SaltFit=0x57463437u;
 const TCHAR* const OmenId=TEXT("weekcase:field");
 const TCHAR* const ShotTag=TEXT("field");
 FVector BreachShotAt(const FVector& Fig){return Fig+FVector(0,2.,0);}
 FVector LightShotAt(bool bPlaced,const FVector& Fig,const FVector& Look){return bPlaced?Fig+FVector(0,2.,0):Look+FVector(0,1.,0);}
 bool MayOfferBreachShot(bool bPlaced,const US47Main* Main){return bPlaced&&Main&&Main->Web&&Main->Web->Area()==TEXT("saro");}
 bool MayOfferLightShot(bool bHere,bool bOut,double DistM){return bHere&&bOut&&DistM<S47FieldCase::LookReach*1.5;}
 // Tom's voice rule (2 Dec): only his recorded takes in his name (Narrative/DaleVoice/catalog.json, the bank's "walkie" clips).
 struct FTake { const TCHAR* Id; const TCHAR* Text; };
 const FTake Takes[]={
  {TEXT("FF_WEEK_NightCall"),TEXT("It's there again. Same bearing.")},
  {TEXT("FF_WALKIE_hail"),TEXT("SARO night, this is Dale. Come in.")},
  {TEXT("FF_WEEK_HailAgain"),TEXT("SARO night. Pick up. My needle is doing it again.")},
  {TEXT("FF_WEEK_HailGiveUp"),TEXT("Fine. Do not answer. Out.")},
  {TEXT("FF_WALKIE_place_machine_3"),TEXT("A machine is a machine. You check the power, you check the log, and you do not panic. Out.")},
  {TEXT("FF_EVENT_attention_hint_dale_2"),TEXT("If one comes close, kill the lamp and hold still. The small ones look right past you. Over.")},
  {TEXT("FF_BIG_DaleLast"),TEXT("Leave the array where it is until I have read the encoders myself. And if you go out there, you go by daylight, and you take the walkie. Out.")},
  {TEXT("FF_WALKIE_lights_week4"),TEXT("Lights. I know. Log it. Out.")},
  {TEXT("FF_WALKIE_hours"),TEXT("You sound wrong. Both times are in the log? Good. Tonight you stay in the building. Dale out.")}};
 const TCHAR* Take(const TCHAR* Id){for(const FTake& T:Takes)if(FCString::Strcmp(T.Id,Id)==0)return T.Text;return TEXT("");}
 // The morning before: where and when, never what (paper at SARO).
 const TCHAR* const HookNote=TEXT("OPS LOG / A typed line under the night's entries: \"Field post noise logger and the array chart: a jump in the same minute, just after one, the last two nights. Line crew says the feeder is clean. Expected again tomorrow night.\"");
 const TCHAR* const SlipCard=TEXT("ANTENNA FIELD / After 01:00 / Keep the station lit.");
 const TCHAR* const NightDesk=TEXT("WALKIE / From the set on the desk, a voice, flat: \"It's there again. Same bearing.\"");
 const TCHAR* const NoteA=TEXT("OPS LOG / Feeder fault after one, cleared by the county crew before dawn. Nobody on the ground at SARO. One dish of the array was found standing on 026, high, with no command on the console.");
 const TCHAR* const NoteB=TEXT("OPS LOG / The station truck left SARO in the dark after the feeder fault. The array chart has a jump a few minutes after.");
 const TCHAR* const NoteC=TEXT("OPS LOG / Feeder fault after one. The operator was out on the antenna field through it. The array chart has a jump in the same minute.");
 const TCHAR* const NoteD=TEXT("OPS LOG / The operator left the station on foot in the dark after the feeder fault, and came back by daylight.");
 const TCHAR* const NoteE=TEXT("OPS LOG / The station log for last night has a gap of several hours, from the antenna field on.");
 const TCHAR* const FindingA=TEXT("SARO's own antenna field, as the log has it: the power gone after one, nobody on the ground, and in the morning one dish standing on 026, pointing high, with nothing on the console to say why. I was not there.");
 const TCHAR* const NightRecord=TEXT("The antenna field after one: the red lamps on the dishes went out one after another, from the far end toward the station, and then the station's own power with them.");
 const TCHAR* const NightToast=TEXT("The array lamps, going out toward you, one after another. Note the minute.");
 const TCHAR* const SeenRecord=TEXT("Between the dishes on SARO's own field, in the dark after the power went: something tall, standing quite still, facing the station.");
 const TCHAR* const SeenToast=TEXT("Something tall, between the dishes. Facing the station.");
 const TCHAR* const PowerRecord=TEXT("I brought the power back at the far cabinet on the field, on its own battery. The relays came back across the array, and one dish did not come back with the rest: it stood on 026, pointing high, following nothing I could see.");
 const TCHAR* const PowerToast=TEXT("Power back. One dish stays on 026, pointing high.");
 const TCHAR* const TraceB=TEXT("The station in the mirror as I drove off: dark, every lamp out, and the array black against the stars. The chart logged a jump a few minutes after.");
 const TCHAR* const TraceC=TEXT("I was out on the antenna field while it looked between the dishes, low with the lamp off. The array chart logged the same minute.");
 const TCHAR* const TraceD=TEXT("Walking away from SARO in the dark: the station black behind me, and once, far back among the dishes, a light sweeping. I came back by daylight.");
 const TCHAR* const TraceE=TEXT("The antenna field: I came to by the fence at first light, my things beside me, and hours of the night I cannot account for.");
 const TCHAR* const LowStill=TEXT("Low. Still. No lamp.");
 FString Dale(const FString& Text){return FString(TEXT("DALE"))+TEXT(": ")+Text;}
 FString Key(const TCHAR* What,int32 Night){return FString::Printf(TEXT("weekcase_field_%s_d%d"),What,Night);}
 double Pace(const US47Main* M){return M&&M->Freeform&&M->Freeform->Director?FMath::Max(1.,M->Freeform->Director->TestPaceNow()):1.;}
 double DayHour(double NightHour){return FMath::Fmod(NightHour,24.);}
 const TCHAR* const Looks[]={TEXT("S-02"),TEXT("S-03"),TEXT("S-04"),TEXT("S-05"),TEXT("S-08")};
 const FLinearColor Cold(.82f,.88f,1.f),Pilot(.25f,1.f,.35f);
 // Where the tall one walks to in phase two: the station's north edge (the control room stands about the origin, the field north of it).
 const FVector2D Edge(4.,-26.);
 // The dish that stands wrong: on 026, high.
 constexpr double HighAz=26.,HighEl=80.;
 // Cabinet reset UX state (keyed by instance so header stays untouched).
 struct FCabinetUxState { bool bHalfThought=false,bWasHolding=false; };
 TMap<const FS47WeekCaseField*,FCabinetUxState>& CabinetUxMap(){static TMap<const FS47WeekCaseField*,FCabinetUxState> Map;return Map;}
 int32 CabinetProgressPct(double WorkDone,double WorkNeed)
 {
  if(!FMath::IsFinite(WorkDone)||!FMath::IsFinite(WorkNeed)||WorkNeed<=0.)return 0;
  return FMath::Clamp(FMath::RoundToInt32(100.*WorkDone/WorkNeed),0,99);
 }
 FString CabinetPromptText(double WorkDone,double WorkNeed,bool bHolding)
 {
  const int32 Pct=CabinetProgressPct(WorkDone,WorkNeed);
  return bHolding
   ?FString::Printf(TEXT("S-08 relay cabinet / holding breaker (%d%%)"),Pct)
   :FString::Printf(TEXT("S-08 relay cabinet / hold to reset breaker (%d%%)"),Pct);
 }
 double CabinetWorkDelta(double Dt,bool bHolding){return Dt<=0.?0.:Dt*(bHolding?1.75:1.0);}
 struct FPowerCutRefs
 {
  US47Main* Main=nullptr;
  double& OutDarkT;
  int32& OutDarkDone;
  int32 DarkCount=0;
  bool& bOutLampsPending;
  bool& bOutFieldDark;
  bool& bOutCut;
  bool& bOutOurFault;
  double& OutGreenIn;
 };
 void ActivatePowerCut(const FPowerCutRefs& R)
 {
  if(!R.Main||!R.Main->Freeform)return;
  R.bOutLampsPending=false;
  R.OutDarkT=-1;
  R.OutDarkDone=R.DarkCount;
  if(FS47DishArray* Arr=IsValid(R.Main->SaroNight)&&R.Main->SaroNight->Dishes?R.Main->SaroNight->Dishes.Get():nullptr;Arr&&!R.bOutFieldDark)
  {
   Arr->FieldLights(TOptional<double>(0.));
   R.bOutFieldDark=true;
  }
  auto* F=R.Main->Freeform.Get();
  if(!F->PowerFault())
  {
   F->SetPowerFault(true);
   R.bOutOurFault=true;
   // The county's crew gets to it in the end (as after a passage), so nobody is left without a way on.
   F->SetPowerFaultUntil(F->Clock()+FS47FreeformSession::SkyFaultMinutes*60.);
  }
  R.bOutCut=true;
  R.OutGreenIn=6.;
 }
}

// ---------------------------------------------------------------- the pure part
bool S47FieldCase::On(){return CVarWeekCase4.GetValueOnAnyThread()!=0;}
TConstArrayView<const TCHAR*> S47FieldCase::LookDishes(){return MakeArrayView(S47WeekField::Looks);}
TArray<int32> S47FieldCase::LookOrder(int32 Seed)
{
 TArray<int32> Left;for(int32 I=0;I<LookDishes().Num();++I)Left.Add(I);
 TArray<int32> Out;int32 K=0;
 while(Left.Num())
 {
  const int32 Pick=FMath::Clamp(int32(FS47NightRhythm::Roll(Seed,100+K,S47WeekField::SaltLook)*Left.Num()),0,Left.Num()-1);
  Out.Add(Left[Pick]);Left.RemoveAt(Pick);++K;
 }
 return Out;
}
double S47FieldCase::LookTime(int32 I){return FirstLook+LookGap*double(FMath::Max(0,I));}
double S47FieldCase::GiveUpTime(){return LookTime(LookDishes().Num()-1)+GiveUpAfter;}
// HORROR-SETS-20261202 (s47.week.Case4Pace, Case4Felt)
bool S47FieldCase::Pace(){return CVarCase4Pace.GetValueOnAnyThread()!=0;}
bool S47FieldCase::Felt(){return CVarCase4Felt.GetValueOnAnyThread()!=0;}
TArray<double> S47FieldCase::LookTimes(int32 Seed){return LookTimesFor(Seed,Pace());}
TArray<double> S47FieldCase::LookTimesFor(int32 Seed,bool bPace)
{
 const int32 N=LookDishes().Num();
 TArray<double> Out;
 if(N<=0)return Out;
 if(!bPace){for(int32 I=0;I<N;++I)Out.Add(LookTime(I));return Out;}
 // the gaps: drawn, then fitted to a seeded whole within PaceSpread of the old one, each kept within GapLo to GapHi
 const int32 G=N-1;
 TArray<double> Gap;
 for(int32 I=0;I<G;++I)Gap.Add(GapLo+(GapHi-GapLo)*double(FS47NightRhythm::Roll(Seed,200+I,S47WeekField::SaltGap)));
 const double Want=LookGap*double(G)*(1.+PaceSpread*.8*(2.*double(FS47NightRhythm::Roll(Seed,300,S47WeekField::SaltFit))-1.));
 for(int32 Pass=0;Pass<16&&G>0;++Pass)
 {
  double Sum=0;for(const double V:Gap)Sum+=V;
  const double Diff=Want-Sum;
  if(FMath::Abs(Diff)<1e-6)break;
  int32 Free=0;for(const double V:Gap)Free+=Diff>0?(V<GapHi?1:0):(V>GapLo?1:0);
  if(Free==0)break;
  for(double& V:Gap)if(Diff>0?V<GapHi:V>GapLo)V=FMath::Clamp(V+Diff/double(Free),GapLo,GapHi);
 }
 // never a metronome: the longest and the shortest at least GapSpreadMin apart (the whole kept)
 if(G>=2)
 {
  int32 Hi=0,Lo=0;for(int32 I=1;I<G;++I){if(Gap[I]>Gap[Hi])Hi=I;if(Gap[I]<Gap[Lo])Lo=I;}
  const double Need=GapSpreadMin-(Gap[Hi]-Gap[Lo]);
  if(Need>0&&Hi!=Lo){const double Step=FMath::Min3(Need*.5+.01,GapHi-Gap[Hi],Gap[Lo]-GapLo);Gap[Hi]+=Step;Gap[Lo]-=Step;}
  else if(Need>0){Gap[0]=FMath::Min(GapHi,Gap[0]+GapSpreadMin*.5);Gap[G-1]=FMath::Max(GapLo,Gap[G-1]-GapSpreadMin*.5);}
 }
 double T=FirstLook;Out.Add(T);
 for(const double V:Gap){T+=V;Out.Add(T);}
 return Out;
}
TArray<double> S47FieldCase::DarkTimes(int32 Seed,int32 N,bool bPace)
{
 TArray<double> Out;
 double T=0;
 for(int32 I=0;I<=FMath::Max(0,N);++I)
 {
  if(!bPace){Out.Add(DarkStep*double(I));continue;}
  Out.Add(T);
  // uneven: mostly a steady creep, now and then two quick ones or a long hold
  const double R=double(FS47NightRhythm::Roll(Seed,400+I,S47WeekField::SaltDark));
  T+=DarkLo+(DarkHi-DarkLo)*(R<.2?R*.5:R>.85?1.:R);
 }
 return Out;
}
bool S47FieldCase::BreathMay(double Age,double NextLookAt,bool bPace){return !bPace||NextLookAt<0||NextLookAt-Age>HushBefore;}
bool S47FieldCase::SayThought(bool bPace,bool bFacing,bool bSeen){return !bPace||(!bFacing&&!bSeen);}
float S47FieldCase::ClackTick(double Dist)
{
 if(!FMath::IsFinite(Dist)||Dist<0||Dist>ClackReach)return 0.f;
 return float(FMath::Lerp(.55,.08,FMath::Clamp(Dist/ClackReach,0.,1.)));
}
bool S47FieldCase::LookFinds(double Dist,bool bOutdoors,bool bLowDark,bool bLamp)
{
 if(!bOutdoors||Dist<0)return false;
 if(bLamp&&Dist<=LampReach)return true;
 if(bLowDark)return false;
 return Dist<=LookReach;
}
const TCHAR* S47FieldCase::ThoughtSeenCab(){return TEXT("The light is on the truck. On me. Drive, or get out and run.");}
bool S47FieldCase::LookFindsCab(double Dist,bool bRunning){return Dist>=0&&Dist<=(bRunning?LampReach:LookReach);}
bool S47FieldCase::CabTakes(){return FS47WeekCase::MayTakeInCab(4);}
double S47FieldCase::WorkNeeded(bool bLamp){return bLamp?12.:20.;}
TArray<int32> S47FieldCase::DarkOrder(const TArray<FVector2D>& Dishes)
{
 TArray<int32> Idx;for(int32 I=0;I<Dishes.Num();++I)Idx.Add(I);
 Idx.Sort([&Dishes](int32 A,int32 B){const double DA=Dishes[A].Size(),DB=Dishes[B].Size();return DA!=DB?DA>DB:A<B;});
 return Idx;
}
const TCHAR* S47FieldCase::ThoughtLampsGo(){return TEXT("The array. The red lamps are going out, one dish after another. Toward me.");}
const TCHAR* S47FieldCase::ThoughtStation(){return TEXT("And now the station. Every light.");}
const TCHAR* S47FieldCase::ThoughtGreen(){return TEXT("One green light, out at the far cabinet. It has its own battery. The breaker is there.");}
const TCHAR* S47FieldCase::ThoughtFigure(){return TEXT("Something is standing between the dishes. Tall. Facing the station.");}
const TCHAR* S47FieldCase::ThoughtTurns(){return TEXT("It turned its head. Toward the lamp.");}
const TCHAR* S47FieldCase::ThoughtWalks(){return TEXT("It is walking. Slowly, toward the buildings.");}
const TCHAR* S47FieldCase::ThoughtSearch(){return TEXT("It is looking between the dishes. Low, lamp off. Or inside, now.");}
const TCHAR* S47FieldCase::ThoughtCabinet(){return TEXT("The cabinet. Hold the breaker in. Hold it.");}
const TCHAR* S47FieldCase::ThoughtPowerBack(){return TEXT("There. The relays, all the way back across the field. The station comes up.");}
const TCHAR* S47FieldCase::ThoughtDish(){return TEXT("One dish has not come back with the rest. It points high. Zero two six.");}
const TCHAR* S47FieldCase::ThoughtSeen(){return TEXT("It has me. Inside, or away from it. Now.");}
const TCHAR* S47FieldCase::ThoughtPassed(){return TEXT("The light went right over me. And on.");}
const TCHAR* S47FieldCase::ThoughtGaveUp(){return TEXT("Quiet. The light has gone out among the dishes.");}

// ---------------------------------------------------------------- the plan
bool FS47WeekCaseField::SpineNight(int32 Night)
{
 for(const S47SpineBeats::FBeat& B:S47SpineBeats::All())if(B.Night==Night)return true;
 return false;
}
int32 FS47WeekCaseField::PlanNight(int32 Seed,int32 BigNight,int32 AvoidNight,int32 MinNight)
{
 const int32 Lo=FMath::Max(FirstNight,MinNight);
 const auto Never=[&](int32 N){return N==AvoidNight||N==BigFixed||(BigNight>0&&N==BigNight);};
 // The story's night first (UFOHistorie30/07: night 26), when it is free.
 if(PreferNight>=Lo&&PreferNight<=LastNight&&!Never(PreferNight)&&!SpineNight(PreferNight))return PreferNight;
 TArray<int32> Best,Clear,NotOn;
 for(int32 N=Lo;N<=LastNight;++N)
 {
  if(Never(N))continue;
  NotOn.Add(N);
  if(BigNight>0&&FMath::Abs(N-BigNight)<BigClear)continue;
  Clear.Add(N);
  if(!SpineNight(N))Best.Add(N);
 }
 const TArray<int32>& From=Best.Num()?Best:Clear.Num()?Clear:NotOn;
 if(From.IsEmpty())return 0;
 return From[FMath::Clamp(int32(FS47NightRhythm::Roll(Seed,FirstNight,S47WeekField::SaltNight)*From.Num()),0,From.Num()-1)];
}
FS47WeekCase::FPlan FS47WeekCaseField::PlanFor(int32 Seed,int32 Night)
{
 FS47WeekCase::FPlan P;
 P.Night=Night;
 const int32 N=FMath::Max(1,Night);
 P.ArriveAt=FMath::Max(FieldHour,S47NightTiers::GlimpseHour(N));
 // Phase one is the dark and the crossing: long enough that its own wait ends after Story's minute at the usual pace.
 const double Wait=(FS47WeekCase::AfterStory-P.ArriveAt)*3600./UsualRate;
 P.Phase1Auto=FMath::Clamp(Wait+40.*double(FS47NightRhythm::Roll(Seed,N,S47WeekField::SaltAuto)),FS47WeekCase::Phase1Min,FS47WeekCase::Phase1Cap-120.);
 P.Phase2Len=80.+20.*double(FS47NightRhythm::Roll(Seed,N,S47WeekField::SaltLen));
 P.Rhythm=0;
 P.CallAt=P.ArriveAt-.5;P.CallUntil=P.ArriveAt+.5;
 return P;
}
int32 FS47WeekCaseField::AnchorFor(int32 PlannedNight,int32 Night)
{
 if(PlannedNight>0)return PlannedNight-2;
 return Night>LastNight?-1:0;
}
bool FS47WeekCaseField::TierLets(double NightHour,double InRate,const FS47WeekCase::FPlan& P,int32 Night)
{
 const double R=FMath::Clamp(InRate,0.,600.);
 const double Breach=NightHour+FMath::Clamp(P.Phase2Len,30.,150.)*R/3600.;
 return S47NightTiers::Allows(ES47Allowed::Full,S47WeekField::DayHour(FMath::Min(Breach,31.9)),Night);
}
S47J::FObj FS47WeekCaseField::SaveState(const FS47WeekCase::FState& St,int32 InPlanned)
{
 S47J::FObj O=FS47WeekCase::SaveState(St);
 if(InPlanned<=0&&St.Phase!=EPhase::Done)return O;
 if(!O.IsValid())O=S47J::New();
 if(!O->HasField(TEXT("phase")))S47J::Set(O,TEXT("phase"),FS47WeekCase::PhaseName(FS47WeekCase::SavedPhase(St)));
 if(InPlanned>0)S47J::Set(O,TEXT("plan"),InPlanned);
 return O;
}
void FS47WeekCaseField::LoadState(const S47J::FObj& O,FS47WeekCase::FState& St,int32& OutPlanned)
{
 St=FS47WeekCase::LoadState(O);OutPlanned=0;
 if(!O.IsValid())return;
 OutPlanned=FMath::Clamp(S47J::Int(O,TEXT("plan")),0,LastNight);
}

// ---------------------------------------------------------------- asked by everyone else
bool FS47WeekCaseField::Holds(const US47Main* M)
{
 const FS47FreeformSession* F=M&&M->IsFreeform()&&M->Freeform?M->Freeform.Get():nullptr;
 return F&&F->WeekField&&F->WeekField->HoldsGround();
}
bool FS47WeekCaseField::HoldsPlace(const US47Main* M)
{
 const FS47FreeformSession* F=M&&M->IsFreeform()&&M->Freeform?M->Freeform.Get():nullptr;
 return F&&F->WeekField&&F->WeekField->HoldsPlace();
}
bool FS47WeekCaseField::NightHolds(const US47Main* M)
{
 const FS47FreeformSession* F=M&&M->IsFreeform()&&M->Freeform?M->Freeform.Get():nullptr;
 if(!F||!F->WeekField)return false;
 const double Clock=F->Clock();
 return F->WeekField->NightHolds(FS47FreeformSession::NightOf(Clock),FS47Happenings::NightHour(Clock));
}
bool FS47WeekCaseField::TakeHere() const
{
 bool bOut=false;
 return TakeHereState(S47FieldCase::On(),S.Phase,AtField(&bOut)&&bOut);
}

// ---------------------------------------------------------------- in the game
FS47WeekCaseField::~FS47WeekCaseField(){Stop();}
void FS47WeekCaseField::Begin(const S47J::FObj& Saved)
{
 Stop();
 Loaded=Saved;
 LoadState(Saved,S,Planned);
 bDevBefore=false;DaleLines.Reset();DaleOwns=EDale::None;LastClock=-1;TryIn=0;Paced=0;HookSince=-1;SaidIn=0;bHailed=false;bOnGround=false;
 bRestored=false;bCut=false;bOurFault=false;
 if(Saved.IsValid())UE_LOG(LogS47WeekField,Display,TEXT("S47: week four case: loaded %s"),*StateText());
}
void FS47WeekCaseField::Stop(){Clean(TEXT("stop"));}
S47J::FObj FS47WeekCaseField::Save() const
{
 if(!S47FieldCase::On())return Loaded;
 return SaveState(S,Planned);
}
FString FS47WeekCaseField::StateText() const
{
 return FString::Printf(TEXT("%s, night %d (planned %d), outcome %s%s%s%s%s"),FS47WeekCase::PhaseName(S.Phase),S.CaseNight,Planned,FS47WeekCase::OutcomeName(S.Outcome),
  S.bForced?TEXT(", F10"):TEXT(""),S.bHeldForStory?TEXT(", held by the tiers or Story's minute"):TEXT(""),bCut?(bRestored?TEXT(", power back"):TEXT(", power out")):TEXT(""),S47FieldCase::On()?TEXT(""):TEXT(", s47.week.Case4 0"))
  +(S.Phase==EPhase::Phase3?FString::Printf(TEXT("; look %d of %d"),NextLook,Order.Num()):FString());
}
int32 FS47WeekCaseField::BigWeekFour() const
{
 const FS47Happenings* H=M&&M->Freeform?M->Freeform->Happenings.Get():nullptr;
 if(!H)return 0;
 if(H->BigAhead()==BigRound)return H->BigPlan().Night;
 if(H->BigAhead()==BigRound+1&&H->BigLatest()>0)return H->BigLatest();
 return 0;
}
int32 FS47WeekCaseField::OtherCaseNight() const
{
 const FS47FreeformSession* F=M?M->Freeform.Get():nullptr;
 if(!F)return 0;
 if(F->WeekPost&&F->WeekPost->Phase()!=EPhase::Done&&F->WeekPost->PostNow().Night>=FirstNight)return F->WeekPost->PostNow().Night;
 return 0;
}
bool FS47WeekCaseField::HeldTonight(int32 Night) const
{
 const FS47FreeformSession* F=M?M->Freeform.Get():nullptr;
 if(!F)return false;
 if(F->Happenings&&F->Happenings->SpineHeldPlaces(Night).Contains(PlaceId))return true;
 return S47CaseTokens::HeldTonight(*F).Contains(PlaceId);
}
bool FS47WeekCaseField::Recheck(int32 Night)
{
 if(S.bForced||(S.Phase!=EPhase::Hook&&S.Phase!=EPhase::Day&&S.Phase!=EPhase::Night))return true;
 auto* F=M->Freeform.Get();
 if(Planned<=0)
 {
  Planned=PlanNight(F->Seed(),BigWeekFour(),OtherCaseNight(),Night+1);
  if(Planned>0)UE_LOG(LogS47WeekField,Display,TEXT("S47: week four case: planned for night %d (week four's big night %d)"),Planned,BigWeekFour());
  return true;
 }
 const int32 Big=BigWeekFour(),Other=OtherCaseNight();
 const bool bBigOn=Big>0&&Big==Planned;
 const bool bHeld=Night==Planned&&HeldTonight(Night);
 if(!bBigOn&&!bHeld)return true;
 if(S.Phase==EPhase::Night||S.bSlip){UE_LOG(LogS47WeekField,Display,TEXT("S47: week four case: night %d is taken (%s): let go"),Planned,bBigOn?TEXT("the big night"):TEXT("held"));return false;}
 const int32 Moved=PlanNight(F->Seed(),Big,Other,FMath::Max(Night+1,Planned+(bHeld?1:0)));
 if(Moved<=0||Moved==Planned){UE_LOG(LogS47WeekField,Display,TEXT("S47: week four case: no night is left: let go"));return false;}
 UE_LOG(LogS47WeekField,Display,TEXT("S47: week four case: moves from night %d to %d"),Planned,Moved);
 Planned=Moved;S.CaseNight=Moved;S.Phase=EPhase::Hook;S.bDaleHook=S.bSlip=S.bNightCall=false;HookSince=-1;M->RequestAutosave();
 return true;
}

// At SARO (its scene, inside the station's reach), on foot or in the truck; bOutdoors: not inside the station's walls.
bool FS47WeekCaseField::AtField(bool* bOutdoors) const
{
 if(bOutdoors)*bOutdoors=false;
 if(!M||!M->Web||!M->Player||M->Web->Area()!=TEXT("saro"))return false;
 FVector At=M->Player->Pos;
 const bool bDriving=M->World&&M->World->bDriving;
 if(bDriving)if(const FS47DriveController* D=M->World->CabDrive())At=D->Pos;
 if(!FS47SaroPower::SaroAt(At.X,At.Z))return false;
 if(bOutdoors)*bOutdoors=!bDriving&&!S47SaroSave::InStation(M);
 return true;
}
int32 FS47WeekCaseField::DishIndex(const TCHAR* Id) const
{
 if(!M||!M->Web)return -1;
 for(int32 I=0;I<M->Web->DishCount();++I)if(M->Web->DishId(I)==Id)return I;
 return -1;
}
FVector FS47WeekCaseField::Ground(double X,double Z) const
{
 return FVector(X,M&&M->Web?US47Night::SaroFloorAt(M->Web.Get(),X,Z):0.,Z);
}
FVector FS47WeekCaseField::DishGround(int32 I) const
{
 if(!M||!M->Web||I<0)return FVector::ZeroVector;
 return Ground(M->Web->DishX(I),M->Web->DishZ(I));
}
FVector FS47WeekCaseField::CabAt() const
{
 if(!M||!M->World||!M->World->bDriving)return FVector::ZeroVector;
 const FS47DriveController* D=M->World->CabDrive();
 return D?D->Pos:FVector::ZeroVector;
}
FVector FS47WeekCaseField::GoalCabinet() const
{
 const FS47FreeformSession* F=M?M->Freeform.Get():nullptr;
 if(F&&F->Field){const FVector C=F->Field->CabinetPoint(S47FieldCase::GoalDish);if(!C.IsNearlyZero())return C;}
 const int32 I=DishIndex(S47FieldCase::GoalDish);
 return I>=0?DishGround(I)+FVector(4.,0.,4.):FVector::ZeroVector;
}

FS47WeekCase::FIn FS47WeekCaseField::ReadIn(double Dt,const FS47WeekCase::FPlan& P)
{
 FS47WeekCase::FIn In;
 auto* F=M->Freeform.Get();
 const double Clock=F->Clock();
 In.Night=FS47FreeformSession::NightOf(Clock);In.Hour=FS47Happenings::NightHour(Clock);
 const bool bHeld=F->Held()||M->ModalOpen();
 In.Dt=bHeld?0.:Dt*S47WeekField::Pace(M);
 if(LastClock>=0&&Dt>0&&!bHeld){const double R=(Clock-LastClock)/Dt;if(R>0&&R<900)Rate=FMath::Lerp(Rate,R,.1);}
 LastClock=Clock;In.Rate=Rate;
 In.BigNight=S.bForced?FMath::Max(1,S.CaseNight-2):AnchorFor(Planned,In.Night);
 In.bLive=F->RulesLive()&&!F->InTutorial()&&!(M->Flow&&M->Flow->bDevRun);
 In.bDriving=M->World&&M->World->bDriving;
 In.bAtFarm=AtField();
 {
  const FName Busy=M->Rhythm?M->Rhythm->ReadNow().Busy:NAME_None;
  In.bGroundFree=(Busy.IsNone()||Busy==FName(TEXT("week_case")))&&!(F->Director&&F->Director->OtherDramatic()&&F->Director->EventPlace()==PlaceId)&&!(F->Taken&&F->Taken->Busy())
   &&!(F->FarmSite&&F->FarmSite->VisitWantsGround())&&!(M->HighwayUfo&&M->HighwayUfo->Busy())&&!(F->Happenings&&F->Happenings->BigLive());
 }
 In.bAtSaro=FS47FieldRadio::InSaroBuilding(M);
 In.bTaken=F->Taken&&(F->Taken->Stage()==FS47Taken::EStage::Lift||F->Taken->Stage()==FS47Taken::EStage::Away);
 In.bTierOk=TierLets(In.Hour,Rate,P,In.Night);
 In.bSearchGaveUp=S.Phase==EPhase::Phase3&&bGaveUp;
 return In;
}

void FS47WeekCaseField::Step(double Dt)
{
 if(!S47FieldCase::On())
 {
  // Review 2 Dec: switched off mid-case: nothing of it stays in the world (no dark array, no cut of its own, no figure).
  if(bOnGround||bFigShown||bOmen||bFieldDark||!BeaconWas.IsEmpty()||(bOurFault&&!bRestored)||(Green.IsValid()&&Green->IsVisible()))TurnOff();
  return;
 }
 if(!M||!M->IsFreeform()||!M->Freeform||!M->Freeform->Active())return;
 auto* F=M->Freeform.Get();
 Paced+=Dt;
 const int32 Night=FS47FreeformSession::NightOf(F->Clock());
 if(S.Phase==EPhase::Hook&&!S.bForced&&Night>LastNight)
 {
  S.Phase=EPhase::Done;
  UE_LOG(LogS47WeekField,Display,TEXT("S47: week four case: this game is past night %d: none"),LastNight);
  return;
 }
 const double D=F->Held()||M->ModalOpen()?0.:Dt;
 if(S.Phase!=EPhase::Done)
 {
  if(!Recheck(Night)){S.Phase=EPhase::Done;S.bHeldForStory=false;Clean(TEXT("let go before it began"));M->RequestAutosave();return;}
  const FS47WeekCase::FPlan P=PlanFor(F->Seed(),S.bForced?S.CaseNight:Planned);
  const EPhase Was=S.Phase;
  const FS47WeekCase::FIn In=ReadIn(Dt,P);
  const FS47WeekCase::FOut O=FS47WeekCase::StepState(S,P,In);
  if(S.Phase!=Was)UE_LOG(LogS47WeekField,Display,TEXT("S47: week four case: %s -> %s (%s) at %s, night %d"),FS47WeekCase::PhaseName(Was),FS47WeekCase::PhaseName(S.Phase),*O.Why,*S47Hap::ClockText(F->Clock()),In.Night);
  Apply(O,Was);
  if(S47NightTally::OneTallyOn())
  {
   if(HoldsGround())
   {
    const int32 TallyNight=FS47FreeformSession::NightOf(F->Clock());
    S47LoudSlots::TookOwn(S47LoudSlots::ESys::Spine,TallyNight,TEXT("weekcase:field"));
    S47NightTally::Keep(S47LoudSlots::ESys::Spine,TallyNight,TEXT("weekcase:field"),true,S47NightTally::HoldS(S47LoudSlots::ESys::Spine));
   }
   else if(S47NightTally::Owns(S47LoudSlots::ESys::Spine,TEXT("weekcase:field")))
    S47NightTally::End(S47LoudSlots::ESys::Spine,TEXT("weekcase:field"),TEXT("off the ground"));
  }
  StepDale();
  StepHail();
  StepGround(D);
 }
 else StepDale();
 StepPower(D);
}

void FS47WeekCaseField::Keep(const FString& Id,const FString& Text,const FString& Toast)
{
 auto* F=M->Freeform.Get();
 if(F->HasFinding(Id))return;
 F->RecordEvidence(Id,Text);
 if(M->UI&&!Toast.IsEmpty())M->UI->Toast(Toast,6);
 UE_LOG(LogS47WeekField,Display,TEXT("S47: week four case: kept %s"),*Id);
 M->RequestAutosave();
}

void FS47WeekCaseField::Apply(const FS47WeekCase::FOut& O,EPhase Was)
{
 auto* F=M->Freeform.Get();
 if(O.bDaleHook&&Paced>=TryIn)SayHook();
 if(O.bSlip&&Paced>=TryIn)GiveSlip();
 if(O.bNightCall&&Paced>=TryIn)SayNightCall();
 if(O.bBegan)
 {
  bOnGround=true;bHailed=false;SeenFor=-1;bGaveUp=false;bTakeTried=false;NextLook=0;bFigureSaid=false;bTurnSaid=false;bSearchSaid=false;bWorkSaid=false;WorkT=0;BreathIn=4;
  S47WeekField::CabinetUxMap().Remove(this);
  Order=S47FieldCase::LookOrder(F->Seed()+S.CaseNight);
  LookAtT=S47FieldCase::LookTimes(F->Seed()+S.CaseNight); // HORROR-SETS-20261202 (s47.week.Case4Pace)
  bLampsPending=false;bSawDark=false;
  if(M->Rhythm){M->Rhythm->Began(TEXT("week_case"));bRhythmBegan=true;}
  if(!bScriptsHeld){bScriptsHeld=true;FS47ScriptPlayer::Hold(TEXT("week_case_field"),true);}
  // The dark comes over the field from the far end: each dish's red lamp out in turn, a relay's clack out there with it.
  DarkSeq.Reset();BeaconWas.Reset();DarkDone=0;DarkT=0;
  {
   TArray<FVector2D> At;
   if(M->Web)for(int32 I=0;I<M->Web->DishCount();++I)At.Add(FVector2D(M->Web->DishX(I),M->Web->DishZ(I)));
   DarkSeq=S47FieldCase::DarkOrder(At);
   DarkAtT=S47FieldCase::DarkTimes(F->Seed()+S.CaseNight,DarkSeq.Num(),S47FieldCase::Pace());
   FS47DishArray* Arr=IsValid(M->SaroNight)&&M->SaroNight->Dishes?M->SaroNight->Dishes.Get():nullptr;
   const bool bPowerOwns=IsValid(M->SaroNight)&&M->SaroNight->Power&&M->SaroNight->Power->Out();
   if(Arr&&!bPowerOwns)for(int32 I=0;I<Arr->BeaconCount();++I)BeaconWas.Add(Arr->BeaconBase(I));
  }
  // (HORROR-SETS-20261202, s47.week.Case4Pace: said half way, and only if the player has not been looking at it)
  if(S47FieldCase::Pace())bLampsPending=true;
  else if(M->UI)M->UI->Thought(S47FieldCase::ThoughtLampsGo(),5.f);
  const FString Id=S47WeekField::Key(TEXT("night"),S.CaseNight);
  if(!F->HasFinding(Id))
  {
   Keep(Id,S47WeekField::NightRecord,S47WeekField::NightToast);
   if(F->RulesLive()&&!S.bForced)
   {
    const int32 Paid=F->EarnSide(FS47FreeformSession::FieldRecordPay,TEXT("field record"));
    if(const FString L=S47Feedback::RecordPayLine(Paid,true);!L.IsEmpty()&&M->UI)M->UI->Toast(L,3.5f);
   }
  }
  PlaceFigure();
  UE_LOG(LogS47WeekField,Display,TEXT("S47: week four case: phase one on the field, %s: the array goes dark (%d dishes)"),*S47Hap::ClockText(F->Clock()),DarkSeq.Num());
 }
 if(O.bEscalated)
 {
  if(M->UI&&S47FieldCase::SayThought(S47FieldCase::Pace(),bFigPlaced&&Facing(FigAt+FVector(0,2.,0)),false))M->UI->Thought(S47FieldCase::ThoughtWalks(),4.5f);
  if(bFigPlaced)S47ShedSound::Play(M,S47ShedSound::EKind::Heavy,FigAt+FVector(0,1.,0),.8f,.9f,int32(Paced)%4,0.f);
  UE_LOG(LogS47WeekField,Display,TEXT("S47: week four case: phase two at %s: it walks toward the buildings"),*S47Hap::ClockText(F->Clock()));
 }
 if(O.bBreach)
 {
  NextLook=0;bGaveUp=false;SeenFor=-1;bTakeTried=false;BreathIn=4;
  if(bCabShook&&M->World)M->World->CabShake=0;
  bCabShook=false;
  if(M->Audio&&bFigPlaced){FS47Sound B;B.Gain=.35f;B.At=FigAt+FVector(0,2.,0);B.Dur=1.8f;M->Audio->Sfx(TEXT("alienRadio"),B);}
  if(bFigPlaced)S47ShedSound::Play(M,S47ShedSound::EKind::Breath,FigAt+FVector(0,2.,0),.9f,.85f,int32(Paced)%4,0.f);
  if(M->UI&&!S47FieldCase::Pace())M->UI->Thought(S47FieldCase::ThoughtSearch(),5.f); // (Case4Pace: at the first look, StepLooks)
  if(S47WeekField::MayOfferBreachShot(bFigPlaced,M))S47CaseShot::Offer(M,S47CaseShot::EKind::Door,S47WeekField::BreachShotAt(FigAt),S.CaseNight,S47WeekField::ShotTag); // CASE-SHOT-20261204 (N-11)
  UE_LOG(LogS47WeekField,Display,TEXT("S47: week four case: phase three at %s: it looks through the field, %d looks"),*S47Hap::ClockText(F->Clock()),Order.Num());
 }
 if(O.bOver)
 {
  Clean(TEXT("over"));
  UE_LOG(LogS47WeekField,Display,TEXT("S47: week four case: over, way out %s%s"),FS47WeekCase::OutcomeName(S.Outcome),S.bSettled?TEXT(""):TEXT(" (until the player leaves)"));
 }
 // Through the search and still standing out there: close work, outside the allowance.
 const bool bSawIt=(O.bOver||O.bSettled)&&(Was==EPhase::Phase3||Was==EPhase::Out)&&S.Outcome!=EOutcome::E&&S.Outcome!=EOutcome::None;
 if(bSawIt&&!F->HasFinding(S47WeekField::Key(TEXT("seen"),S.CaseNight)))Keep(S47WeekField::Key(TEXT("seen"),S.CaseNight),S47WeekField::SeenRecord,S47WeekField::SeenToast);
 if(bSawIt&&F->RulesLive()&&!S.bForced&&O.bSettled&&S.Outcome==EOutcome::C)
 {
  F->EarnOutside(FS47FreeformSession::CloseWorkPay,TEXT("close work"));
  if(M->UI)M->UI->Toast(FString::Printf(TEXT("+$%d for working close. Not part of your field pay."),int32(FS47FreeformSession::CloseWorkPay)),4);
 }
 if(O.bSettled)UE_LOG(LogS47WeekField,Display,TEXT("S47: week four case: way out %s"),FS47WeekCase::OutcomeName(S.Outcome));
 if(O.bMorning&&Paced>=TryIn)Morning();
 if(O.bDone){UE_LOG(LogS47WeekField,Display,TEXT("S47: week four case: done, way out %s"),FS47WeekCase::OutcomeName(S.Outcome));M->RequestAutosave();}
}

// HORROR-SETS-20261202: the looks' times as drawn when it began (s47.week.Case4Pace), else the old ones
double FS47WeekCaseField::LookTimeOf(int32 I) const{return LookAtT.IsValidIndex(I)?LookAtT[I]:S47FieldCase::LookTime(I);}
double FS47WeekCaseField::GiveUpAt() const{return LookAtT.Num()?LookAtT.Last()+S47FieldCase::GiveUpAfter:S47FieldCase::GiveUpTime();}
// The player's view on a point (three-space): within the cone (Cos of its half angle). No line of sight asked.
bool FS47WeekCaseField::Facing(const FVector& AtThree,double Cos) const
{
 if(!M||!M->Player)return false;
 const FVector Eye=S47Three::ToThree(M->Player->EyeUE()),Fwd3=(S47Three::ToThree(M->Player->EyeUE()+M->Player->ForwardUE()*100.)-Eye).GetSafeNormal();
 const FVector To=AtThree-Eye;const double D=To.Size();
 return D>1.&&FVector::DotProduct(Fwd3,To/D)>Cos;
}

// What is seen and heard on the field while the case holds it. A menu or a paper holds it (Dt 0).
void FS47WeekCaseField::StepGround(double Dt)
{
 if(!HoldsGround()){if(bOmen||bFigShown)Clean(TEXT("off the ground"));return;}
 StepDark(Dt);
 if(M->Omen&&bFigPlaced)
 {
  FS47OmenSource Src;Src.Id=S47WeekField::OmenId;Src.At=FigAt+FVector(0,1.5,0);Src.Reach=120;
  Src.Severity=S.Phase==EPhase::Phase1?.25:S.Phase==EPhase::Phase2?.55:.85;
  M->Omen->Post(Src,1.);bOmen=true;
 }
 StepFigure(Dt);
 if(S.Phase==EPhase::Phase3)StepLooks(Dt);
}

// Phase one's first seconds: the array's red lamps out from the far end toward the station, a relay out there with each; the field's
// floods half way; then the station's own power (the feeder fault's sag and cut, its hum dying), and the green pilot at the far cabinet.
void FS47WeekCaseField::StepDark(double Dt)
{
 if(DarkT<0)
 {
  if(GreenIn>=0&&(GreenIn-=Dt)<=0){GreenIn=-1;if(M->UI&&!bRestored)M->UI->Thought(S47FieldCase::ThoughtGreen(),5.5f);}
  return;
 }
 DarkT+=Dt;
 FS47DishArray* Arr=IsValid(M->SaroNight)&&M->SaroNight->Dishes?M->SaroNight->Dishes.Get():nullptr;
 const auto DarkAt=[this](int32 I){return DarkAtT.IsValidIndex(I)?DarkAtT[I]:S47FieldCase::DarkStep*double(I);};
 const bool bPace=S47FieldCase::Pace();
 while(DarkDone<DarkSeq.Num()&&DarkT>=DarkAt(DarkDone))
 {
  const int32 I=DarkSeq[DarkDone++];
  // (review 2 Dec: the dish's own lamp by its id, not by the web's order: the two lists need not be the same length or order)
  const int32 Bc=Arr&&M->Web?Arr->IndexOf(M->Web->DishId(I)):-1;
  const bool bLamp=Arr&&Bc>=0&&Bc<Arr->BeaconCount()&&BeaconWas.IsValidIndex(Bc);
  if(bLamp)Arr->SetBeaconBase(Bc,FLinearColor::Black);
  const FVector ClkAt=bLamp?Arr->BeaconAt(Bc):DishGround(I)+FVector(0,3.,0);
  // (HORROR-SETS-20261202, s47.week.Case4Pace: a clack at every dish, the gaps uneven, walking in toward the station)
  if(M->Audio&&(bPace||DarkDone%2==1||DarkDone>=DarkSeq.Num()-3))
  {
   FS47Sound Clk;Clk.Gain=.55f;Clk.Rate=.75f+.05f*float(DarkDone%4);Clk.At=ClkAt;
   M->Audio->Sfx(TEXT("rack_switch"),Clk);
   // HORROR-SETS-20261202 (s47.week.Case4Felt): each relay on the pad, harder the nearer it comes
   if(S47FieldCase::Felt()&&M->Player)
   {
    const float K=S47FieldCase::ClackTick(FVector::Dist(M->Player->Pos,ClkAt));
    if(K>0)S47Rumble::Pulse(M,K,.06f,S47Rumble::Tick);
   }
  }
  if(bPace&&!bSawDark&&Facing(ClkAt,.6))bSawDark=true;
  if(Arr&&!bFieldDark&&DarkDone*2>=DarkSeq.Num()){Arr->FieldLights(TOptional<double>(0.));bFieldDark=true;}
  // (Case4Pace) the lamps' thought half way, only for a player who has not been watching them go
  if(bLampsPending&&DarkDone*2>=DarkSeq.Num())
  {
   bLampsPending=false;
   if(M->UI&&S47FieldCase::SayThought(bPace,false,bSawDark))M->UI->Thought(S47FieldCase::ThoughtLampsGo(),5.f);
  }
 }
 // (Case4Pace, no array to watch: the lamps' thought all the same, once)
 if(bLampsPending&&DarkSeq.IsEmpty()){bLampsPending=false;if(M->UI)M->UI->Thought(S47FieldCase::ThoughtLampsGo(),5.f);}
 if(DarkDone<DarkSeq.Num()||DarkT<DarkAt(DarkSeq.Num())+S47FieldCase::CutAfter)return;
 // The station now: the lamps' own colours back (the cut keeps what they are and takes all of it down), and the feeder fault.
 GiveBeacons();
 S47WeekField::ActivatePowerCut({M,DarkT,DarkDone,DarkSeq.Num(),bLampsPending,bFieldDark,bCut,bOurFault,GreenIn});
 {
  // (Case4Pace) inside the station, or facing it, the player sees it go: nothing said
  bool bOutNow=false;const bool bAt=AtField(&bOutNow);
  const bool bSees=(bAt&&!bOutNow)||Facing(Ground(0.,0.)+FVector(0,3.,0),.4);
  if(M->UI&&S47FieldCase::SayThought(bPace,bSees,false))M->UI->Thought(S47FieldCase::ThoughtStation(),3.5f);
 }
 if(S47FieldCase::Felt())S47Rumble::Pulse(M,.7f,1.2f,S47Rumble::Low); // HORROR-SETS-20261202 (s47.week.Case4Felt): the cut, in the floor
 if(M->Audio){FS47Sound Th;Th.Gain=.6f;Th.Rate=.65f;M->Audio->Sfx(TEXT("thudSoft"),Th);M->Audio->Beep(55.f,1.2f,.05f,0.f,TEXT("sine"));}
 UE_LOG(LogS47WeekField,Display,TEXT("S47: week four case: the array is dark; the station's power goes%s"),bOurFault?TEXT(""):TEXT(" (a fault was already on)"));
}
void FS47WeekCaseField::GiveBackPower()
{
 if(!IsValid(M))return;
 if(bOurFault&&!bRestored&&M->Freeform&&M->Freeform->PowerFault())M->Freeform->SetPowerFault(false);
 if(bFieldDark&&IsValid(M->SaroNight)&&M->SaroNight->Dishes)M->SaroNight->Dishes->FieldLights(TOptional<double>());
 if(UPointLightComponent* G=Green.Get()){G->SetIntensity(0.f);G->SetVisibility(false);}
 bFieldDark=false;bCut=false;bOurFault=false;DishIn=-1;GreenIn=-1;
 S47WeekField::CabinetUxMap().Remove(this);
}
void FS47WeekCaseField::TurnOff()
{
 Clean(TEXT("s47.week.Case4 0"));
 GiveBackPower();
 DaleLines.Reset();DaleOwns=EDale::None;
 if(S.Phase==EPhase::Phase1||S.Phase==EPhase::Phase2||S.Phase==EPhase::Phase3)S.Phase=EPhase::Night; // (on again: the night waiting, as a Continue)
 UE_LOG(LogS47WeekField,Display,TEXT("S47: week four case: s47.week.Case4 0 mid-case: given back (%s)"),*StateText());
}
void FS47WeekCaseField::GiveBeacons()
{
 FS47DishArray* Arr=M&&IsValid(M->SaroNight)&&M->SaroNight->Dishes?M->SaroNight->Dishes.Get():nullptr;
 if(Arr)for(int32 I=0;I<BeaconWas.Num()&&I<Arr->BeaconCount();++I)Arr->SetBeaconBase(I,BeaconWas[I]);
 BeaconWas.Reset();
}

// The power: the green pilot over the far cabinet while it is out, the work there, and the field's floods back with the light. Runs
// also after the ground is let go (Out, and later), as long as the cut is the case's.
void FS47WeekCaseField::StepPower(double Dt)
{
 if(!M||!M->Freeform)return;
 auto* F=M->Freeform.Get();
 const bool bLit=F->HasPowerForReactiveLight();
 // (HORROR-SETS-20261202: not while the dark is still coming over the field; the floods stay out until the cut or the restore)
 if(bFieldDark&&bLit&&DarkT<0&&IsValid(M->SaroNight)&&M->SaroNight->Dishes){M->SaroNight->Dishes->FieldLights(TOptional<double>());bFieldDark=false;}
 if(DishIn>=0&&(DishIn-=Dt)<=0){DishIn=-1;PointDishHigh();if(M->UI&&!bDishSaid){bDishSaid=true;M->UI->Thought(S47FieldCase::ThoughtDish(),5.5f);}}
 const bool bWant=bCut&&bOurFault&&!bRestored&&F->PowerFault()&&(HoldsGround()||(S.Phase==EPhase::Out&&!S.bSettled));
 UPointLightComponent* L=Green.Get();
 if(!bWant)
 {
  if(L&&L->IsVisible()){L->SetIntensity(0.f);L->SetVisibility(false);}
  if(bCut&&!bRestored&&bOurFault&&!F->PowerFault()){bRestored=true;UE_LOG(LogS47WeekField,Display,TEXT("S47: week four case: the feeder came back by another hand"));}
  return;
 }
 const FVector Cab=GoalCabinet();
 if(Cab.IsNearlyZero()||!M->Web)return;
 if(!L||L->GetOwner()!=M->Web.Get())
 {
  AS47Web* Web=M->Web.Get();
  L=NewObject<UPointLightComponent>(Web,TEXT("S47WeekFieldPilot"));
  L->SetupAttachment(Web->GetRootComponent());L->SetMobility(EComponentMobility::Movable);
  L->SetIntensityUnits(ELightUnits::Lumens);L->SetIntensity(0.f);L->SetLightColor(S47WeekField::Pilot);
  L->SetAttenuationRadius(900.f);L->SetCastShadows(false);L->RegisterComponent();Green=L;
 }
 L->SetWorldLocation(S47Three::ToUE(Cab+FVector(0,2.1,0)));
 // A slow battery pilot: on most of the time, never quite out, plain from across the dark field.
 const double Ph=FMath::Frac(Paced*.5);
 L->SetIntensity(float(Ph<.7?260.:90.));L->SetVisibility(true);
 // The work at the cabinet: held within reach, on foot (standing near still advances; holding Use/A/LMB boosts it with HUD feedback).
 if(Dt<=0||!M->Player||(M->World&&M->World->bDriving))return;
 const double Dist=FVector2D::Distance(FVector2D(M->Player->Pos.X,M->Player->Pos.Z),FVector2D(Cab.X,Cab.Z));
 if(Dist>S47FieldCase::CabinetReach)return;
 const bool bLampOn=M->Night&&M->Night->Flashlight&&M->Night->Flashlight->Intensity()>0;
 const double Need=S47FieldCase::WorkNeeded(bLampOn);
 const APlayerController* PC=M->Web->GetWorld()?M->Web->GetWorld()->GetFirstPlayerController():nullptr;
 const bool bHoldingUse=PC&&(S47Keys::Down(PC,TEXT("use"))||PC->IsInputKeyDown(EKeys::LeftMouseButton));
 S47WeekField::FCabinetUxState& Ux=S47WeekField::CabinetUxMap().FindOrAdd(this);
 if(bHoldingUse&&!Ux.bWasHolding)TickIn=0.;
 Ux.bWasHolding=bHoldingUse;
 if(!bWorkSaid&&M->UI){bWorkSaid=true;M->UI->Thought(S47FieldCase::ThoughtCabinet(),4.f);}
 WorkT+=S47WeekField::CabinetWorkDelta(Dt,bHoldingUse);
 if(WorkT>=Need*.5&&!Ux.bHalfThought){Ux.bHalfThought=true;if(M->UI)M->UI->Thought(TEXT("Halfway. The relays are catching."),3.f);}
 if((TickIn-=Dt)<=0&&M->Audio){TickIn=bHoldingUse?1.0:1.6;FS47Sound Tk;Tk.Gain=bHoldingUse?.45f:.35f;Tk.Rate=bHoldingUse?1.35f:1.2f;Tk.At=Cab+FVector(0,1.,0);M->Audio->Sfx(TEXT("rack_switch"),Tk);}
 if(M->UI&&WorkT<Need)M->UI->Prompt(S47WeekField::CabinetPromptText(WorkT,Need,bHoldingUse));
 if(WorkT>=Need)RestorePower(TEXT("held at the far cabinet"));
}
void FS47WeekCaseField::RestorePower(const TCHAR* Why)
{
 auto* F=M->Freeform.Get();
 if(bRestored)return;
 bRestored=true;
 if(bOurFault&&F->PowerFault())F->SetPowerFault(false); // (review 2 Dec: never a fault the case did not cause)
 // The relays back across the field, from the station outward this time.
 if(M->Audio&&M->Web)
  for(int32 K=0;K<6;++K)
  {
   const int32 I=DarkSeq.IsValidIndex(DarkSeq.Num()-1-K*3)?DarkSeq[DarkSeq.Num()-1-K*3]:-1;
   FS47Sound Clk;Clk.Gain=.5f;Clk.Rate=.85f+.05f*float(K);Clk.When=.25f*float(K);if(I>=0)Clk.At=DishGround(I)+FVector(0,3.,0);
   M->Audio->Sfx(TEXT("rack_switch"),Clk);
  }
 if(M->UI)M->UI->Thought(S47FieldCase::ThoughtPowerBack(),4.5f);
 DishIn=4.;
 const FString Id=S47WeekField::Key(TEXT("power"),S.CaseNight);
 if(!F->HasFinding(Id))
 {
  Keep(Id,S47WeekField::PowerRecord,S47WeekField::PowerToast);
  if(F->RulesLive()&&!S.bForced)
  {
   const int32 Paid=F->EarnSide(FS47FreeformSession::FieldRecordPay,TEXT("field record"));
   if(const FString L=S47Feedback::RecordPayLine(Paid,true);!L.IsEmpty()&&M->UI)M->UI->Toast(L,3.5f);
  }
 }
 UE_LOG(LogS47WeekField,Display,TEXT("S47: week four case: the power is back (%s)"),Why);
}
// One dish does not come back with the rest: the far cabinet's, on 026, high.
void FS47WeekCaseField::PointDishHigh()
{
 const int32 I=DishIndex(S47FieldCase::GoalDish);
 if(I<0||!M->Web)return;
 M->Web->PointDish(I,S47WeekField::HighAz,S47WeekField::HighEl,5.);
 UE_LOG(LogS47WeekField,Display,TEXT("S47: week four case: %s turns to %.0f, %.0f high"),S47FieldCase::GoalDish,S47WeekField::HighAz,S47WeekField::HighEl);
}

// Where it stands: between the two dishes, a little off the line between them, facing the station.
void FS47WeekCaseField::PlaceFigure()
{
 const int32 A=DishIndex(S47FieldCase::StandA),B=DishIndex(S47FieldCase::StandB);
 FVector2D P;
 if(A>=0&&B>=0)
 {
  const FVector2D PA(M->Web->DishX(A),M->Web->DishZ(A)),PB(M->Web->DishX(B),M->Web->DishZ(B));
  const FVector2D Mid=(PA+PB)*.5,Along=(PB-PA).GetSafeNormal(),Side(-Along.Y,Along.X);
  P=Mid+Side*5.;
 }
 else
 {
  const FVector Cab=GoalCabinet();
  P=Cab.IsNearlyZero()?FVector2D(25.,-92.):FVector2D(Cab.X,Cab.Z)*.6;
 }
 FigAt=Ground(P.X,P.Y);FigYaw=FMath::Atan2(-P.Y,-P.X);FigClock=0;FigSweep=0;bFigPlaced=true;
 FigLook=FigAt;
}
void FS47WeekCaseField::ShowFigure(bool bShow,bool bLight)
{
 if(!M||!M->Web)return;
 if(bShow&&!Body){Body=MakeShared<FS47PaleBody>();Body->CreatureAsset=S47KindBody::Tall;Body->Style=ES47PaleStyle::Tall;}
 if(bShow&&Body&&!Body->bBuilt&&!Body->bFailed)Body->Build(M->Web.Get(),TEXT("#root"),TEXT("WeekFieldTall"));
 if(Body&&Body->bBuilt)Body->Apply(bShow,FigAt,FigYaw,FigYaw,0,0,FigClock,FS47PaleBody::EPose::Walk);
 bFigShown=bShow&&Body&&Body->bBuilt;
 USpotLightComponent* L=Lamp.Get();
 if(!bShow||!bLight){if(L&&L->IsVisible()){L->SetIntensity(0.f);L->SetVisibility(false);}return;}
 if(!L||L->GetOwner()!=M->Web.Get())
 {
  AS47Web* Web=M->Web.Get();
  L=NewObject<USpotLightComponent>(Web,TEXT("S47WeekFieldLight"));
  L->SetupAttachment(Web->GetRootComponent());L->SetMobility(EComponentMobility::Movable);
  L->SetIntensityUnits(ELightUnits::Lumens);L->SetIntensity(0.f);L->SetLightColor(S47WeekField::Cold);
  L->SetAttenuationRadius(3200.f);L->SetCastShadows(true);L->SetCastVolumetricShadow(true);L->SetVolumetricScatteringIntensity(1.6f);
  L->RegisterComponent();Lamp=L;
 }
 const FVector Fwd(FMath::Cos(FigYaw),0,FMath::Sin(FigYaw)),Across(-FMath::Sin(FigYaw),0,FMath::Cos(FigYaw));
 const FVector From=FigAt+FVector(0,2.5,0)+Fwd*.35;
 const FVector Aim=(S.Phase==EPhase::Phase3?FigLook:FigAt+Fwd*8.)+Across*(FMath::Sin(FigSweep*.9)*2.4)+FVector(0,.2,0);
 L->SetWorldLocation(S47Three::ToUE(From));
 L->SetWorldRotation((S47Three::ToUE(Aim)-S47Three::ToUE(From)).Rotation());
 L->SetOuterConeAngle(17.f);L->SetInnerConeAngle(7.f);
 L->SetIntensity(9000.f);L->SetVisibility(true);
}

// The figure: standing (phase one, after the dark), walking to the buildings (two), going from look to look (three).
void FS47WeekCaseField::StepFigure(double Dt)
{
 if(!bFigPlaced)PlaceFigure();
 FigClock+=Dt;FigSweep+=Dt;
 const bool bStanding=S.Phase==EPhase::Phase1;
 const bool bShow=!bStanding||(DarkT<0&&bCut);
 if(S.Phase==EPhase::Phase2&&Dt>0)
 {
  const FVector Goal=Ground(S47WeekField::Edge.X,S47WeekField::Edge.Y);
  const FVector2D To(Goal.X-FigAt.X,Goal.Z-FigAt.Z);
  if(To.Size()>2.){const FVector2D Step=To.GetSafeNormal()*FMath::Min(To.Size(),.55*Dt);FigAt=Ground(FigAt.X+Step.X,FigAt.Z+Step.Y);FigYaw=FMath::Atan2(To.Y,To.X);}
 }
 ShowFigure(bShow,S.Phase!=EPhase::Phase1);
 if(!bShow||!M->Player)return;
 // Seen: in front of the player out there, within a long look, with nothing in between.
 bool bOut=false;
 if(!AtField(&bOut))return;
 const FVector Eye=S47Three::ToThree(M->Player->EyeUE()),Fwd3=(S47Three::ToThree(M->Player->EyeUE()+M->Player->ForwardUE()*100.)-Eye).GetSafeNormal();
 const FVector To=FigAt+FVector(0,2.,0)-Eye;const double Dist=To.Size();
 const bool bFacing=Dist>1.&&FVector::DotProduct(Fwd3,To/Dist)>.86;
 bool bClear=false;
 if(bFacing&&Dist<160.&&M->Web)
 {
  FCollisionQueryParams Q(SCENE_QUERY_STAT(S47WeekFieldSee),true);
  if(Body)for(const auto& Part:Body->All)if(auto* C=Part.Get())Q.AddIgnoredComponent(C);
  FHitResult Hit;UWorld* W=M->Web->GetWorld();
  bClear=W&&!W->LineTraceSingleByChannel(Hit,M->Player->EyeUE(),S47Three::ToUE(FigAt+FVector(0,2.,0)),ECC_Visibility,Q);
 }
 if(bClear&&!bFigureSaid&&bStanding)
 {
  bFigureSaid=true;
  if(M->UI&&S47FieldCase::SayThought(S47FieldCase::Pace(),true,true))M->UI->Thought(S47FieldCase::ThoughtFigure(),5.f); // (Case4Pace: seen, not said)
  Keep(S47WeekField::Key(TEXT("seen"),S.CaseNight),S47WeekField::SeenRecord,FString());
  S47ShedSound::Play(M,S47ShedSound::EKind::Heavy,FigAt+FVector(0,1.,0),.6f,.85f,int32(Paced)%4,0.f);
  UE_LOG(LogS47WeekField,Display,TEXT("S47: week four case: the figure seen between the dishes at %.0f m"),Dist);
 }
 // A lamp on it, near: it turns its head to the lamp (and they mark the station a little more).
 const bool bLampOn=M->Night&&M->Night->Flashlight&&M->Night->Flashlight->Intensity()>0;
 if(bClear&&bLampOn&&Dist<30.&&!bTurnSaid)
 {
  bTurnSaid=true;FigYaw=FMath::Atan2(Eye.Z-FigAt.Z,Eye.X-FigAt.X);
  if(M->UI&&S47FieldCase::SayThought(S47FieldCase::Pace(),true,true))M->UI->Thought(S47FieldCase::ThoughtTurns(),4.f); // (Case4Pace: seen, not said)
  S47ShedSound::Play(M,S47ShedSound::EKind::Breath,FigAt+FVector(0,2.,0),.8f,.8f,int32(Paced)%4,0.f);
  if(M->Freeform->Attention&&!S.bForced)M->Freeform->Attention->Add(3.,TEXT("a lamp on the one between the dishes"));
 }
}

// Phase three: one look at each look dish in the seed's order, the body walking so as to be there on time. Low and dark in the open is
// not found; a lamp is found from further; inside the station's walls nobody is. Seen: inside or away within the grace, or taken.
void FS47WeekCaseField::StepLooks(double Dt)
{
 if(Order.IsEmpty()||!M->Player)return;
 auto* F=M->Freeform.Get();
 bool bOut=false;const bool bHere=AtField(&bOut);
 const bool bLampOn=M->Night&&M->Night->Flashlight&&M->Night->Flashlight->Intensity()>0;
 const bool bLowDark=S47Sneak::LowAndDark(M->Player->Sneak(),bLampOn);
 const int32 Var=int32(Paced*3.)%4;
 const auto LookAt=[this](int32 Which)->FVector
 {
  const TConstArrayView<const TCHAR*> L=S47FieldCase::LookDishes();
  if(!L.IsValidIndex(Which))return FigAt;
  if(FCString::Strcmp(L[Which],S47FieldCase::GoalDish)==0){const FVector C=GoalCabinet();if(!C.IsNearlyZero())return C;}
  const int32 I=DishIndex(L[Which]);
  return I>=0?DishGround(I)+FVector(3.,0.,3.):FigAt;
 };
 // the body on its way to the next look, to be there on time
 if(Dt>0&&NextLook<Order.Num())
 {
  const FVector Goal=LookAt(Order[NextLook]);
  const FVector2D To(Goal.X-FigAt.X,Goal.Z-FigAt.Z);
  const double Left=FMath::Max(1.,LookTimeOf(NextLook)-S.Age);
  if(To.Size()>1.5){const double Sp=FMath::Clamp(To.Size()/Left,.6,3.2);const FVector2D Stp=To.GetSafeNormal()*FMath::Min(To.Size(),Sp*Dt);FigAt=Ground(FigAt.X+Stp.X,FigAt.Z+Stp.Y);FigYaw=FMath::Atan2(To.Y,To.X);}
  FigLook=Goal;
 }
 if(bHere&&bOut&&bLowDark&&!bSearchSaid&&M->UI){bSearchSaid=true;M->UI->Thought(S47WeekField::LowStill,3.f);}
 // Review 2 Dec: the truck at SARO is no free hiding place. Where the player sits in it, the looks measure from the truck.
 const FVector Cab=CabAt();const bool bInCab=bHere&&!Cab.IsNearlyZero();
 const FVector2D Me=bInCab?FVector2D(Cab.X,Cab.Z):FVector2D(M->Player->Pos.X,M->Player->Pos.Z);
 const auto StopShake=[this]{if(bCabShook&&M->World)M->World->CabShake=0;bCabShook=false;};
 if(SeenFor>=0)
 {
  SeenFor+=Dt;
  const double Away=FVector2D::Distance(Me,FVector2D(FigAt.X,FigAt.Z));
  if(bInCab)
  {
   // Found in the cab: it comes to the truck, its light floods the cab, and the truck rocks (as the shed's cab rule has it).
   const FVector2D To(Cab.X-FigAt.X,Cab.Z-FigAt.Z);
   if(Dt>0&&To.Size()>4.){const FVector2D Stp=To.GetSafeNormal()*FMath::Min(To.Size()-4.,2.4*Dt);FigAt=Ground(FigAt.X+Stp.X,FigAt.Z+Stp.Y);}
   FigYaw=FMath::Atan2(To.Y,To.X);FigLook=Cab;
   if(M->World&&To.Size()<12.){M->World->CabShake=FMath::Max(M->World->CabShake,.8);bCabShook=true;}
  }
  if(!bHere||(!bOut&&!bInCab)||Away>S47FieldCase::EscapeM){SeenFor=-1;StopShake();UE_LOG(LogS47WeekField,Display,TEXT("S47: week four case: seen, and inside or away in time"));}
  else if(SeenFor>=S47FieldCase::SeenGrace&&!bTakeTried)
  {
   bTakeTried=true;
   // In the cab: from week two on the cab may take (FS47WeekCase::MayTakeInCab): pulled out where the truck stands, then taken.
   bool bTook=false;
   if(bInCab&&S47FieldCase::CabTakes()&&M->World&&M->World->CanGetOut(true)&&M->World->GetOutHere(true))
    UE_LOG(LogS47WeekField,Display,TEXT("S47: week four case: pulled out of the cab"));
   StopShake();
   if(!(M->World&&M->World->bDriving)&&F->Taken&&F->Taken->TakeNow(ES47Taker::Tall,TEXT("the antenna field"))){bTook=true;UE_LOG(LogS47WeekField,Display,TEXT("S47: week four case: seen %s and taken"),bInCab?TEXT("in the cab"):TEXT("on the field"));}
   if(!bTook){bGaveUp=true;SeenFor=-1;if(M->UI)M->UI->Thought(S47SetsQuiet::Say(S47FieldCase::ThoughtGaveUp()),4.f);S47SetsQuiet::AllClear(M,FigAt,false,false); /* DREAD-SETS: its steps off among the dishes, the crickets back */UE_LOG(LogS47WeekField,Display,TEXT("S47: week four case: seen, the taking refused: it goes back"));}
  }
  return;
 }
 if(bGaveUp)return;
 BreathIn-=Dt;
 // (HORROR-SETS-20261202, s47.week.Case4Pace: the breath stops before each look; held, it comes after)
 if(BreathIn<=0&&S47FieldCase::BreathMay(S.Age,NextLook<Order.Num()?LookTimeOf(NextLook):-1.,S47FieldCase::Pace())){S47ShedSound::Play(M,S47ShedSound::EKind::Breath,FigAt+FVector(0,2.,0),.7f,.85f,Var,0.f);BreathIn=5.+4.*FMath::Frac(Paced*.41);}
 if(NextLook<Order.Num()&&S.Age>=LookTimeOf(NextLook))
 {
  const bool bFirstLook=NextLook==0;
  const int32 Looked=Order[NextLook++];
  const FVector At=LookAt(Looked);
  const bool bPace=S47FieldCase::Pace(),bFelt=S47FieldCase::Felt();
  // (Case4Pace) the search said once, at its first look, to a player not facing it
  if(bPace&&bFirstLook&&M->UI&&S47FieldCase::SayThought(true,Facing(At+FVector(0,1.,0)),false))M->UI->Thought(S47FieldCase::ThoughtSearch(),5.f);
  S47ShedSound::Play(M,S47ShedSound::EKind::Heavy,At+FVector(0,1.,0),.85f,.9f,Var,0.f);
  if(M->Omen){FS47OmenSource Src;Src.Id=S47WeekField::OmenId;Src.At=At;Src.Reach=50;Src.Severity=1.;M->Omen->Post(Src,1.);}
  const double Dist=FVector2D::Distance(Me,FVector2D(At.X,At.Z));
  const FS47DriveController* Dr=bInCab&&M->World?M->World->CabDrive():nullptr;
  const bool bFound=bInCab?S47FieldCase::LookFindsCab(Dist,Dr&&Dr->bEngine):S47FieldCase::LookFinds(bHere?Dist:-1.,bOut,bLowDark,bLampOn);
  UE_LOG(LogS47WeekField,Display,TEXT("S47: week four case: look %d at %s: the player %.0f m off%s, %s"),NextLook,S47FieldCase::LookDishes()[Looked],Dist,bOut?TEXT(" in the open"):TEXT(""),bFound?TEXT("found"):TEXT("not found"));
  if(bFound)
  {
   SeenFor=0;if(M->UI)M->UI->Thought(S47SetsQuiet::Say(bInCab?S47FieldCase::ThoughtSeenCab():S47FieldCase::ThoughtSeen()),4.5f);if(M->Audio){FS47Sound B;B.Gain=.4f;B.At=FigAt+FVector(0,2.,0);B.Dur=1.2f;M->Audio->Sfx(TEXT("alienRadio"),B);}
   // HORROR-SETS-20261202 (s47.week.Case4Felt): found is a blow
   if(bFelt){S47Rumble::Pulse(M,.9f,.4f,S47Rumble::Thump);S47Felt::Shake(M,.35);if(M->Stress)M->Stress->Startle(.6);}
   return;
  }
  if(S47WeekField::MayOfferLightShot(bHere,bOut,Dist))
  {
   S47CaseShot::Offer(M,S47CaseShot::EKind::Light,S47WeekField::LightShotAt(bFigPlaced,FigAt,At),S.CaseNight,S47WeekField::ShotTag); // CASE-SHOT-20261204 (N-11): its light over the place the player is in
   if(M->UI&&S47FieldCase::SayThought(bPace,Facing(At+FVector(0,1.,0)),false))M->UI->Thought(S47SetsQuiet::Say(S47FieldCase::ThoughtPassed()),4.f);
   if(bFelt)S47Rumble::Pulse(M,.6f,.9f,S47Rumble::Heartbeat); // passed over: one held heartbeat
  }
 }
 if(NextLook>=Order.Num()&&S.Age>=GiveUpAt())
 {
  bGaveUp=true;
  if(M->UI&&S47FieldCase::SayThought(S47FieldCase::Pace(),Facing(FigAt+FVector(0,2.,0)),false))M->UI->Thought(S47SetsQuiet::Say(S47FieldCase::ThoughtGaveUp()),4.f);S47SetsQuiet::AllClear(M,FigAt,false,false); /* DREAD-SETS: its steps off among the dishes, the crickets back */
  UE_LOG(LogS47WeekField,Display,TEXT("S47: week four case: the search gave up after %d looks"),Order.Num());
 }
}

void FS47WeekCaseField::Clean(const TCHAR* Why)
{
 const bool bWorld=!IsEngineExitRequested()&&!GExitPurge&&!IsGarbageCollecting()&&IsValid(M);
 if(bOmen&&bWorld&&M->Omen){FS47OmenSource Src;Src.Id=S47WeekField::OmenId;Src.At=FigAt;M->Omen->Post(Src,0.);}
 bOmen=false;
 if(bWorld&&!BeaconWas.IsEmpty())GiveBeacons();
 BeaconWas.Reset();DarkT=-1;
 LookAtT.Reset();DarkAtT.Reset();bLampsPending=false;bSawDark=false; // HORROR-SETS-20261202
 if(bWorld&&Body&&Body->bBuilt)Body->Apply(false,FigAt,FigYaw,FigYaw,0,0,FigClock,FS47PaleBody::EPose::Walk);
 bFigShown=false;bFigPlaced=false;
 if(bWorld)if(USpotLightComponent* L=Lamp.Get()){L->SetIntensity(0.f);L->SetVisibility(false);}
 if(FCString::Strcmp(Why,TEXT("stop"))==0)
 {
  if(bWorld)if(UPointLightComponent* G=Green.Get()){G->SetIntensity(0.f);G->SetVisibility(false);}
  if(bWorld&&bFieldDark&&IsValid(M->SaroNight)&&M->SaroNight->Dishes)M->SaroNight->Dishes->FieldLights(TOptional<double>());
  bFieldDark=false;bCut=false;DishIn=-1;GreenIn=-1;
 }
 if(bScriptsHeld){bScriptsHeld=false;FS47ScriptPlayer::Hold(TEXT("week_case_field"),false);}
 if(bRhythmBegan&&bWorld&&M->Rhythm)M->Rhythm->Ended(TEXT("week_case"),true);
 if(bCabShook&&bWorld&&M->World)M->World->CabShake=0;
 bCabShook=false;
 bRhythmBegan=false;bOnGround=false;SeenFor=-1;
 S47NightTally::End(S47LoudSlots::ESys::Spine,TEXT("weekcase:field"),Why);
 S47WeekField::CabinetUxMap().Remove(this);
 if(bWorld&&FCString::Strcmp(Why,TEXT("stop"))!=0)UE_LOG(LogS47WeekField,Display,TEXT("S47: week four case: cleaned up (%s)"),Why);
}

// ---------------------------------------------------------------- Dale, the card, the morning (as the church's)
bool FS47WeekCaseField::Dale(const TArray<FString>& Lines,EDale Who)
{
 if(!M->FieldRadio.IsValid()||!M->FieldRadio->HearsDale()||!DaleLines.IsEmpty())return false;
 for(const FString& L:Lines)DaleLines.Add(S47WeekField::Dale(L));
 DaleOwns=Who;SaidIn=Paced+.5;DaleUntil=Paced+240;
 return true;
}
void FS47WeekCaseField::DaleHeard(EDale Who)
{
 switch(Who)
 {
 case EDale::Night:S.bNightCall=true;UE_LOG(LogS47WeekField,Display,TEXT("S47: week four case: the call heard on the walkie"));break;
 case EDale::Morning:MorningDone();break;
 default:break;
 }
}
void FS47WeekCaseField::StepDale()
{
 if(!DaleLines.IsEmpty()&&Paced>DaleUntil)
 {
  UE_LOG(LogS47WeekField,Display,TEXT("S47: week four case: %d of Dale's lines not heard, let go"),DaleLines.Num());
  DaleLines.Reset();DaleOwns=EDale::None;TryIn=0;
 }
 if(DaleLines.IsEmpty()||Paced<SaidIn||!M->FieldRadio.IsValid()||M->ModalOpen())return;
 if(M->FieldRadio->DaleSpeaking()||M->FieldRadio->Hailing()){SaidIn=Paced+.5;return;}
 const FString Line=DaleLines[0];
 if(M->FieldRadio->Message(Line))
 {
  DaleLines.RemoveAt(0);
  SaidIn=Paced+FMath::Clamp(3.+double(Line.Len()-6)/18.,6.,11.)+.5;
  if(DaleLines.IsEmpty()){const EDale Who=DaleOwns;DaleOwns=EDale::None;DaleHeard(Who);}
 }
 else SaidIn=Paced+3;
}
void FS47WeekCaseField::SayHook()
{
 TryIn=Paced+2;
 if(HookSince<0){HookSince=Paced;return;}
 if(Paced-HookSince<20||M->ModalOpen()||(M->FieldRadio.IsValid()&&(M->FieldRadio->DaleSpeaking()||M->FieldRadio->Hailing())))return;
 if(FS47FieldRadio::InSaroBuilding(M)&&M->UI)
 {
  M->UI->Toast(S47WeekField::HookNote,10);
  S.bDaleHook=true;UE_LOG(LogS47WeekField,Display,TEXT("S47: week four case: the hook, a line in the night log at SARO"));M->RequestAutosave();
 }
}
void FS47WeekCaseField::GiveSlip()
{
 TryIn=Paced+5;
 if(!FS47FieldRadio::InSaroBuilding(M)||!M->UI)return;
 M->UI->Toast(S47WeekField::SlipCard,8);
 S.bSlip=true;UE_LOG(LogS47WeekField,Display,TEXT("S47: week four case: the evening's card at SARO"));
}
void FS47WeekCaseField::SayNightCall()
{
 TryIn=Paced+3;
 if(M->ModalOpen()||DaleOwns==EDale::Night)return;
 if(Dale({S47WeekField::Take(TEXT("FF_WEEK_NightCall"))},EDale::Night)){UE_LOG(LogS47WeekField,Display,TEXT("S47: week four case: the call, Dale on the walkie"));return;}
 if(FS47FieldRadio::InSaroBuilding(M)&&M->UI){M->UI->Toast(S47WeekField::NightDesk,7);S.bNightCall=true;UE_LOG(LogS47WeekField,Display,TEXT("S47: week four case: the call from the desk set"));}
}
void FS47WeekCaseField::Morning()
{
 TryIn=Paced+3;
 if(M->ModalOpen()||DaleOwns==EDale::Morning)return;
 const TArray<FString> Lines=MorningLines(S.Outcome);
 if(!Lines.IsEmpty()&&Dale(Lines,EDale::Morning))return;
 if(!FS47FieldRadio::InSaroBuilding(M)||!M->UI)return;
 if(const FString Note=MorningNote(S.Outcome);!Note.IsEmpty())M->UI->Toast(Note,11);
 MorningDone();
}
void FS47WeekCaseField::MorningDone()
{
 auto* F=M->Freeform.Get();
 if(S.Outcome==EOutcome::A&&F)Keep(S47WeekField::Key(TEXT("a"),S.CaseNight),S47WeekField::FindingA,FString());
 if(F&&FS47WeekCase::OutcomeTracesOn()&&!TraceText(S.Outcome).IsEmpty())Keep(TraceKey(S.Outcome,S.CaseNight),TraceText(S.Outcome),FString());
 // By daylight, whatever way out: the far dish stands on 026, pointing high (what the night left on the field).
 PointDishHigh();
 if(!S.bMorning)FS47WeekCase::CloseCase(M,S.Outcome,S.CaseNight,TEXT("The antenna field"),TEXT("SARO's antenna field"),TEXT("field"));
 S.bMorning=true;
 UE_LOG(LogS47WeekField,Display,TEXT("S47: week four case: the morning after, way out %s"),FS47WeekCase::OutcomeName(S.Outcome));
 M->RequestAutosave();
}
void FS47WeekCaseField::StepHail()
{
 if(bHailed||!HoldsGround()||!M->FieldRadio.IsValid()||M->ModalOpen())return;
 const bool bDue=(S.Phase==EPhase::Phase1&&S.Age>=60.)||S.Phase==EPhase::Phase2;
 if(!bDue||!DaleLines.IsEmpty()||M->FieldRadio->DaleSpeaking()||M->FieldRadio->Hailing()||!M->FieldRadio->Owned())return;
 FS47FieldRadio::FHail H;H.First=S47WeekField::Take(TEXT("FF_WALKIE_hail"));H.Again=S47WeekField::Take(TEXT("FF_WEEK_HailAgain"));H.GiveUp=S47WeekField::Take(TEXT("FF_WEEK_HailGiveUp"));
 const TWeakPtr<uint8> A=Alive;
 bHailed=true;
 if(M->FieldRadio->Hail(H,[this,A]
  {
   if(!A.IsValid())return;
   UE_LOG(LogS47WeekField,Display,TEXT("S47: week four case: Dale answered: his help"));
   Dale(HelpLines(),EDale::Help);
  },[A]{if(A.IsValid())UE_LOG(LogS47WeekField,Display,TEXT("S47: week four case: Dale's hail not answered"));}))
  UE_LOG(LogS47WeekField,Display,TEXT("S47: week four case: Dale hails on the walkie"));
}

TArray<FString> FS47WeekCaseField::MorningLines(EOutcome O)
{
 TArray<FString> L;
 if(O==EOutcome::A)L.Add(S47WeekField::Take(TEXT("FF_BIG_DaleLast")));
 if(O==EOutcome::C)L.Add(S47WeekField::Take(TEXT("FF_WALKIE_lights_week4")));
 if(O==EOutcome::E)L.Add(S47WeekField::Take(TEXT("FF_WALKIE_hours")));
 return L;
}
FString FS47WeekCaseField::MorningNote(EOutcome O)
{
 switch(O)
 {
 case EOutcome::A:return S47WeekField::NoteA;case EOutcome::B:return S47WeekField::NoteB;case EOutcome::C:return S47WeekField::NoteC;
 case EOutcome::D:return S47WeekField::NoteD;case EOutcome::E:return S47WeekField::NoteE;default:return FString();
 }
}
TArray<FString> FS47WeekCaseField::HelpLines(){return {S47WeekField::Take(TEXT("FF_WALKIE_place_machine_3")),S47WeekField::Take(TEXT("FF_EVENT_attention_hint_dale_2"))};}
TArray<FString> FS47WeekCaseField::DaleWords()
{
 TArray<FString> L;
 L.Add(S47WeekField::Take(TEXT("FF_WEEK_NightCall")));L.Add(S47WeekField::Take(TEXT("FF_WALKIE_hail")));L.Add(S47WeekField::Take(TEXT("FF_WEEK_HailAgain")));L.Add(S47WeekField::Take(TEXT("FF_WEEK_HailGiveUp")));
 for(const EOutcome O:{EOutcome::A,EOutcome::B,EOutcome::C,EOutcome::D,EOutcome::E})L.Append(MorningLines(O));
 L.Append(HelpLines());
 return L;
}
TArray<FString> FS47WeekCaseField::TakeTexts(){TArray<FString> L;for(const S47WeekField::FTake& T:S47WeekField::Takes)L.Add(T.Text);return L;}
TArray<FString> FS47WeekCaseField::TakeIds(){TArray<FString> L;for(const S47WeekField::FTake& T:S47WeekField::Takes)L.Add(T.Id);return L;}
FS47WeekCase::FEnding FS47WeekCaseField::EndingFor(EOutcome O)
{
 // As the shed's (FS47WeekCase::EndingFor): the same pay, attention and telex for each way out; the field's own words.
 FS47WeekCase::FEnding E;
 switch(O)
 {
 case EOutcome::A:
  E.Concluded=TEXT("The power went at SARO after one with nobody out on the field, and by morning one dish stood on 026, pointing high, with no command on the console.");
  E.Means=TEXT("Only the log is left. Nothing was seen, so nothing is paid and nothing goes to Dr. Ward.");
  E.Short=TEXT("The field went dark. Nobody was out.");E.bNoPay=true;break;
 case EOutcome::B:
  E.Concluded=TEXT("The array went dark dish by dish, then the station, and I drove off before it came for the buildings. The chart logged a jump.");
  E.Means=TEXT("A log and a dark station, but nobody saw what walked there. Paid as one field record.");
  E.Short=TEXT("I drove off before it walked.");E.Pay=10;break;
 case EOutcome::C:
  E.Concluded=TEXT("I stayed out on the antenna field while it looked between the dishes, and kept low with the lamp off. The array chart logged the same minute.");
  E.Means=TEXT("Seen and logged at once, on our own ground: the best record the station has of it. Paid as close work. They know this station now.");
  E.Short=TEXT("I hid in the field. Same minute on the chart.");E.Pay=15;E.Attention=6;break;
 case EOutcome::D:
  E.Concluded=TEXT("It searched the field and I walked away from SARO in the dark, on foot, and came back by daylight.");
  E.Means=TEXT("Nothing is paid for a night on foot. Walking in the dark drew it nearer to the station.");
  E.Short=TEXT("It searched. I walked off.");E.Attention=10;break;
 case EOutcome::E:
  E.Concluded=TEXT("It found me between the dishes. The next I knew, I was by the fence at first light and hours of the night were gone.");
  E.Means=TEXT("Nothing I can put in a report. Dr. Ward's office wants the missing hours accounted for.");
  E.Short=TEXT("It found me. Hours are gone.");E.bWardTelex=true;break;
 default:break;
 }
 return E;
}
FString FS47WeekCaseField::TraceText(EOutcome O)
{
 switch(O)
 {
 case EOutcome::B:return S47WeekField::TraceB;
 case EOutcome::C:return S47WeekField::TraceC;
 case EOutcome::D:return S47WeekField::TraceD;
 case EOutcome::E:return S47WeekField::TraceE;
 default:return FString();
 }
}
FString FS47WeekCaseField::TraceKey(EOutcome O,int32 Night)
{
 const TCHAR* const Ways[]={TEXT("b"),TEXT("c"),TEXT("d"),TEXT("e")};
 const int32 I=int32(O)-int32(EOutcome::B);
 return I>=0&&I<4?S47WeekField::Key(Ways[I],Night):FString();
}
TArray<FString> FS47WeekCaseField::AllWords()
{
 TArray<FString> All;
 All.Add(S47WeekField::HookNote);All.Add(S47WeekField::SlipCard);All.Add(S47WeekField::NightDesk);All.Add(S47WeekField::FindingA);
 for(const EOutcome O:{EOutcome::A,EOutcome::B,EOutcome::C,EOutcome::D,EOutcome::E})
 {
  All.Add(MorningNote(O));All.Add(TraceText(O));
  const FS47WeekCase::FEnding E=EndingFor(O);All.Add(E.Concluded);All.Add(E.Means);All.Add(E.Short);
 }
 for(const TCHAR* T:{S47WeekField::NightRecord,S47WeekField::NightToast,S47WeekField::SeenRecord,S47WeekField::SeenToast,S47WeekField::PowerRecord,S47WeekField::PowerToast,S47WeekField::LowStill})All.Add(T);
 for(const TCHAR* T:{S47FieldCase::ThoughtLampsGo(),S47FieldCase::ThoughtStation(),S47FieldCase::ThoughtGreen(),S47FieldCase::ThoughtFigure(),S47FieldCase::ThoughtTurns(),S47FieldCase::ThoughtWalks(),
  S47FieldCase::ThoughtSearch(),S47FieldCase::ThoughtCabinet(),S47FieldCase::ThoughtPowerBack(),S47FieldCase::ThoughtDish(),S47FieldCase::ThoughtSeen(),S47FieldCase::ThoughtSeenCab(),S47FieldCase::ThoughtPassed(),S47FieldCase::ThoughtGaveUp()})All.Add(T);
 All.RemoveAll([](const FString& T){return T.IsEmpty();});
 return All;
}

// ---------------------------------------------------------------- F10
bool FS47WeekCaseField::DevStart(FString& Why)
{
 auto* F=M&&M->Freeform?M->Freeform.Get():nullptr;
 if(!F||!F->Active()||!M->IsFreeform()){Why=TEXT("Freeform only");return false;}
 if(!S47FieldCase::On()){Why=TEXT("s47.week.Case4 is 0");return false;}
 if(!bDevBefore){DevBefore=S;DevPlanned=Planned;bDevBefore=true;}
 Clean(TEXT("F10 start"));
 S=FS47WeekCase::FState();S.Phase=EPhase::Night;S.bForced=true;S.bDaleHook=S.bSlip=S.bNightCall=true;
 S.CaseNight=FS47FreeformSession::NightOf(F->Clock());Planned=S.CaseNight;bRestored=false;bCut=false;bOurFault=false;bDishSaid=false;
 Why=TEXT("waiting at SARO: it begins at once (the array goes dark)");
 UE_LOG(LogS47WeekField,Display,TEXT("S47: week four case: F10 start, night %d"),S.CaseNight);
 return true;
}
bool FS47WeekCaseField::DevPhase3(FString& Why)
{
 if(!S47FieldCase::On()){Why=TEXT("s47.week.Case4 is 0");return false;}
 auto* F=M&&M->Freeform?M->Freeform.Get():nullptr;
 if(!F||!F->Active()||!M->IsFreeform()){Why=TEXT("Freeform only");return false;}
 if(!HoldsGround()){Why=TEXT("not on the ground: start it at SARO first");return false;}
 const EPhase Was=S.Phase;
 if(Order.IsEmpty())Order=S47FieldCase::LookOrder(F->Seed()+S.CaseNight);
 if(LookAtT.IsEmpty())LookAtT=S47FieldCase::LookTimes(F->Seed()+S.CaseNight);
 if(!bFigPlaced)PlaceFigure();
 S.Phase=EPhase::Phase3;S.Age=0;S.bHeldForStory=false;S.bDoorBroken=true;S.DoorNight=S.CaseNight;
 // Jumping to phase 3 before DarkT finished must still activate the array/station power cut so DevRestore and the pilot work.
 if(!bCut&&!bRestored)
 {
  GiveBeacons();
  S47WeekField::ActivatePowerCut({M,DarkT,DarkDone,DarkSeq.Num(),bLampsPending,bFieldDark,bCut,bOurFault,GreenIn});
  UE_LOG(LogS47WeekField,Display,TEXT("S47: week four case: phase 3 jump activates the power cut%s"),bOurFault?TEXT(""):TEXT(" (a fault was already on)"));
 }
 FS47WeekCase::FOut O;O.bBreach=true;
 Apply(O,Was);
 Why=TEXT("it looks through the field now: get low and dark, or inside");
 return true;
}
bool FS47WeekCaseField::DevRestore(FString& Why)
{
 if(!M||!M->Freeform){Why=TEXT("Freeform only");return false;}
 if(!bCut||!bOurFault||bRestored){Why=TEXT("the case's own power cut is not on");return false;}
 RestorePower(TEXT("F10"));
 Why=TEXT("the power is back; in a few seconds one dish turns high");
 return true;
}
bool FS47WeekCaseField::DevForce(EOutcome O,FString& Why)
{
 auto* F=M&&M->Freeform?M->Freeform.Get():nullptr;
 if(!F||!F->Active()||!M->IsFreeform()){Why=TEXT("Freeform only");return false;}
 if(!S47FieldCase::On()){Why=TEXT("s47.week.Case4 is 0");return false;}
 if(O==EOutcome::None){Why=TEXT("no way out given");return false;}
 if(!bDevBefore){DevBefore=S;DevPlanned=Planned;bDevBefore=true;}
 Clean(*FString::Printf(TEXT("F10 way out %s"),FS47WeekCase::OutcomeName(O)));
 DaleLines.Reset();DaleOwns=EDale::None;
 S=FS47WeekCase::DevOutState(O,FS47WeekCase::DevCaseNight(F->Clock()));Planned=S.CaseNight;
 const FString Kept=O==EOutcome::A?S47WeekField::Key(TEXT("a"),S.CaseNight):TraceKey(O,S.CaseNight);
 Why=F->HasFinding(Kept)?FString(TEXT("this night's record of it is already kept")):FString();
 UE_LOG(LogS47WeekField,Display,TEXT("S47: week four case: F10 way out %s for night %d; its morning is next"),FS47WeekCase::OutcomeName(O),S.CaseNight);
 return true;
}
void FS47WeekCaseField::DevStop()
{
 Clean(TEXT("F10 stop"));
 // F10 gives the station's power back too, if the cut was the case's.
 GiveBackPower();
 DaleLines.Reset();DaleOwns=EDale::None;
 if(bDevBefore){S=DevBefore;Planned=DevPlanned;}else S=FS47WeekCase::FState();
 if(HoldsGround())S.Phase=EPhase::Night;
 bDevBefore=false;
 UE_LOG(LogS47WeekField,Display,TEXT("S47: week four case: F10 stop: %s"),*StateText());
}

// ---------------------------------------------------------------- self-test
bool FS47WeekCaseField::SelfTest(TArray<FString>& Lines)
{
 using FState=FS47WeekCase::FState;using FIn=FS47WeekCase::FIn;using FOut=FS47WeekCase::FOut;
 bool OK=true;
 const auto Check=[&](bool B,const FString& Why){OK&=B;Lines.Add(FString::Printf(TEXT("%s week four case: %s"),B?TEXT("PASS"):TEXT("FAIL"),*Why));};
 IConsoleVariable* Var=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.week.Case4"));
 Check(WeekCase4Default==1&&Var!=nullptr&&S47FieldCase::On()==(Var&&Var->GetInt()!=0),FString::Printf(TEXT("s47.week.Case4 is registered, 1 by default, and the case reads it (now %d)"),Var?Var->GetInt():-1));
 // The plan: night 26 when free; else inside 23 to 28, never on the big night or the fixed 25, off the spine's nights where it can be.
 {
  bool bIn=true,bOff=true,bSpine=true,bAvoid=true,bSame=true,bShift=true,bPrefer=true;int32 NPlanned=0;
  for(int32 Seed=1;Seed<=500;++Seed)
   for(const int32 Big:{0,23,24,25,26,27,28})
    for(const int32 Avoid:{0,23,26,27})
    {
     const int32 N=PlanNight(Seed,Big,Avoid);
     if(N<=0){bIn=false;continue;}
     ++NPlanned;
     bIn&=N>=FirstNight&&N<=LastNight;bOff&=N!=BigFixed&&(Big<=0||N!=Big);bAvoid&=N!=Avoid;
     bool bAnyFree=false;for(int32 K=FirstNight;K<=LastNight;++K)bAnyFree|=K!=Avoid&&K!=BigFixed&&K!=Big&&!SpineNight(K);
     bSpine&=!bAnyFree||!SpineNight(N);
     bPrefer&=(Big==PreferNight||Avoid==PreferNight)||N==PreferNight;
     bSame&=N==PlanNight(Seed,Big,Avoid);
     const int32 Moved=PlanNight(Seed,Big,Avoid,N+1);
     bShift&=Moved==0||(Moved>N&&Moved<=LastNight&&Moved!=BigFixed);
    }
  Check(bIn&&NPlanned>0,TEXT("over 500 seeds the case night always falls in nights 23 to 28"));
  Check(bOff&&!SpineNight(26)&&SpineNight(25),TEXT("never on the big night's round 3 (fixed on 25, or wherever it lands), nor on the spine's night 25"));
  Check(bPrefer,TEXT("night 26 (the story's) whenever it is free"));
  Check(bAvoid&&bSpine,TEXT("never on another week case's night, and off the spine's nights whenever another is free"));
  Check(bSame&&bShift,TEXT("the same seed plans the same night, and a shift is always later, inside the window and off 25"));
  Check(AnchorFor(26,24)==24&&AnchorFor(0,LastNight+1)<0&&AnchorFor(0,20)==0,TEXT("the anchor is two nights before; a game past night 28 with none planned has none"));
  const FS47WeekCase::FPlan P=PlanFor(7,26);
  Check(P.ArriveAt>=FieldHour&&FMath::IsNearlyEqual(P.CallAt,P.ArriveAt-.5)&&P.Phase1Auto>=FS47WeekCase::Phase1Min&&P.Phase1Auto<FS47WeekCase::Phase1Cap&&P.Phase2Len>=80.&&P.Phase2Len<=100.,
   FString::Printf(TEXT("its hour is one o'clock or the tiers' glimpse hour (%.2f), the call half an hour before, phase one long enough for the crossing (%.0f s)"),P.ArriveAt,P.Phase1Auto));
 }
 // The phases: hook the morning before, its day, the card, the call, arrival at SARO, phase one, two (by the tiers), the search, then C.
 {
  const int32 Night=26;const FS47WeekCase::FPlan P=PlanFor(3,Night);const int32 Anchor=AnchorFor(Night,24);
  const auto At=[Anchor](int32 N,double H){FIn In;In.Night=N;In.Hour=H;In.BigNight=Anchor;In.Rate=14.67;In.Dt=0;return In;};
  FState St;
  FOut O=FS47WeekCase::StepState(St,P,At(25,9.));
  const bool bHook=O.bDaleHook&&St.Phase==EPhase::Hook&&St.CaseNight==Night;St.bDaleHook=true;
  O=FS47WeekCase::StepState(St,P,At(26,9.));const bool bDay=St.Phase==EPhase::Day;
  O=FS47WeekCase::StepState(St,P,At(26,20.));const bool bSlip=O.bSlip;St.bSlip=true;
  O=FS47WeekCase::StepState(St,P,At(26,P.CallAt+.01));const bool bNight=St.Phase==EPhase::Night;
  O=FS47WeekCase::StepState(St,P,At(26,P.CallAt+.02));const bool bCall=O.bNightCall;St.bNightCall=true;
  FIn Early=At(26,P.ArriveAt-.05);Early.bAtFarm=true;O=FS47WeekCase::StepState(St,P,Early);const bool bWaits=!O.bBegan;
  FIn Busy=At(26,P.ArriveAt+.05);Busy.bAtFarm=true;Busy.bGroundFree=false;O=FS47WeekCase::StepState(St,P,Busy);const bool bWaitsGround=!O.bBegan&&St.Phase==EPhase::Night;
  FIn Arrive=At(26,P.ArriveAt+.05);Arrive.bAtFarm=true;Arrive.bTierOk=TierLets(Arrive.Hour,14.67,P,Night);O=FS47WeekCase::StepState(St,P,Arrive);
  const bool bBegan=O.bBegan&&St.Phase==EPhase::Phase1;
  Check(bHook&&bDay&&bSlip&&bNight&&bCall&&bWaits&&bWaitsGround&&bBegan,TEXT("hook the morning before, its day, the card, the call; it waits for one o'clock at SARO and for free ground, then begins"));
  FIn Run=Arrive;Run.Dt=1;FOut Any;
  for(int32 T=0;T<1400&&St.Phase==EPhase::Phase1;++T){Run.Hour+=Run.Rate/3600.;Run.bTierOk=TierLets(Run.Hour,Run.Rate,P,Night);O=FS47WeekCase::StepState(St,P,Run);Any.bEscalated|=O.bEscalated;}
  const bool bTwo=Any.bEscalated&&St.Phase==EPhase::Phase2&&Run.Hour>=FS47WeekCase::AfterStory-.01;
  for(int32 T=0;T<200&&St.Phase==EPhase::Phase2;++T){Run.Hour+=Run.Rate/3600.;O=FS47WeekCase::StepState(St,P,Run);Any.bBreach|=O.bBreach;}
  const bool bThree=Any.bBreach&&St.Phase==EPhase::Phase3;
  FIn Gave=Run;Gave.bSearchGaveUp=true;O=FS47WeekCase::StepState(St,P,Gave);
  const bool bGave=St.Phase==EPhase::Out&&!St.bSettled&&St.Outcome==EOutcome::C;
  FIn Car=Run;Car.bAtFarm=false;Car.bDriving=true;O=FS47WeekCase::StepState(St,P,Car);
  const bool bC=St.Outcome==EOutcome::C&&St.bSettled;
  FIn Saro=At(27,10.);Saro.bAtSaro=true;O=FS47WeekCase::StepState(St,P,Saro);const bool bMorning=O.bMorning;
  St.bMorning=true;FS47WeekCase::StepState(St,P,Saro);
  Check(bTwo&&bThree,TEXT("phase two only after Story's minute and the crossing's few minutes, then the search"));
  Check(bGave&&bC&&bMorning&&St.Phase==EPhase::Done,TEXT("the search gives up (C, open), driving off settles C, its morning at the station, then done"));
 }
 // The ways out A to E, with their records and closing words.
 {
  const int32 Night=26;const FS47WeekCase::FPlan P=PlanFor(5,Night);
  const auto GroundSt=[&](EPhase Ph){FState G;G.Phase=Ph;G.CaseNight=Night;G.bNightCall=G.bSlip=G.bDaleHook=true;return G;};
  FIn In;In.Night=Night;In.Hour=27.;In.BigNight=Night-2;In.Rate=14.67;In.Dt=1;In.bAtFarm=true;
  FState A=GroundSt(EPhase::Night);FIn Late=In;Late.bAtFarm=false;Late.Hour=FS47WeekCase::ArriveBy;FS47WeekCase::StepState(A,P,Late);
  FState B=GroundSt(EPhase::Phase1);FIn Gone=In;Gone.bAtFarm=false;FS47WeekCase::StepState(B,P,Gone);
  FState D=GroundSt(EPhase::Phase3);FS47WeekCase::StepState(D,P,Gone);
  FState E=GroundSt(EPhase::Phase3);FIn Taken=In;Taken.bTaken=true;FS47WeekCase::StepState(E,P,Taken);
  FState C=GroundSt(EPhase::Phase3);FIn Drove=Gone;Drove.bDriving=true;FS47WeekCase::StepState(C,P,Drove);
  Check(A.Outcome==EOutcome::A&&B.Outcome==EOutcome::B&&C.Outcome==EOutcome::C&&D.Outcome==EOutcome::D&&E.Outcome==EOutcome::E,
   TEXT("A never out by four, B left SARO before the search, C drove after it, D on foot after it, E taken"));
  bool bEach=true;TSet<FString> Keys;
  for(const TCHAR* K:{TEXT("a"),TEXT("night"),TEXT("seen"),TEXT("power")})Keys.Add(S47WeekField::Key(K,Night));
  for(const EOutcome O:{EOutcome::A,EOutcome::B,EOutcome::C,EOutcome::D,EOutcome::E})
  {
   const FS47WeekCase::FEnding En=EndingFor(O),Shed=FS47WeekCase::EndingFor(O,TEXT("x"));
   bEach&=!MorningNote(O).IsEmpty()&&!En.Concluded.IsEmpty()&&!En.Means.IsEmpty()&&!En.Short.IsEmpty()&&En.Short.Len()<60
    &&En.Pay==Shed.Pay&&En.bNoPay==Shed.bNoPay&&En.bWardTelex==Shed.bWardTelex&&FMath::IsNearlyEqual(En.Attention,Shed.Attention);
  }
  for(const EOutcome O:{EOutcome::B,EOutcome::C,EOutcome::D,EOutcome::E})
  {
   const FString K=TraceKey(O,Night);
   bEach&=!TraceText(O).IsEmpty()&&!Keys.Contains(K)&&FS47FreeformCases::LineForFinding(K)==FS47FreeformCases::LandLine&&!FS47Happenings::IsNightFinding(K);
   Keys.Add(K);
  }
  bEach&=TraceText(EOutcome::A).IsEmpty()&&TraceKey(EOutcome::A,Night).IsEmpty()&&EndingFor(EOutcome::None).Concluded.IsEmpty();
  Check(bEach,TEXT("every way out has its note, B to E a record of their own, and each closes in the field's own words with the shed's pay, attention and telex"));
  Check(TakeHereState(true,EPhase::Phase3,true)&&!TakeHereState(false,EPhase::Phase3,true)&&!TakeHereState(true,EPhase::Phase2,true)&&!TakeHereState(true,EPhase::Phase3,false)&&!TakeHereState(true,EPhase::Out,true),
   TEXT("a taking at SARO is the case's own only in phase three with the player out in the open, and never with s47.week.Case4 0"));
 }
 // The field: the dark from the far end inward, the looks, the work at the cabinet.
 {
  const TArray<FVector2D> Dishes={{-48,-66},{10,-42},{20,-146},{-60,-420},{44,-96}};
  const TArray<int32> Dk=S47FieldCase::DarkOrder(Dishes);
  bool bFar=Dk.Num()==Dishes.Num()&&Dk[0]==3&&Dk.Last()==1;
  for(int32 I=1;I<Dk.Num();++I)bFar&=Dishes[Dk[I-1]].Size()>=Dishes[Dk[I]].Size();
  Check(bFar,TEXT("the array's lamps die from the far end of the field toward the station"));
  // (review 2 Dec: the real array's count, from the running game's web; without one, the manifest's 27 is not assumed)
  int32 NDish=-1;
  for(TObjectIterator<US47Main> It;It;++It)if(IsValid(*It)&&It->Web){NDish=It->Web->DishCount();break;}
  if(NDish>0&&!S47FieldCase::Pace())Check(S47FieldCase::DarkStep*double(NDish)+S47FieldCase::CutAfter<10.,FString::Printf(TEXT("all %d lamps and then the station go within ten seconds: one beat the player sees whole"),NDish));
  else if(NDish>0)
  {
   const TArray<double> Dt=S47FieldCase::DarkTimes(26,NDish,true);
   Check(Dt.Num()==NDish+1&&Dt.Last()>=S47FieldCase::DarkLo*NDish-1e-6&&Dt.Last()<=S47FieldCase::DarkHi*NDish+1e-6,FString::Printf(TEXT("HORROR-SETS (9): all %d lamps go in %.0f s, a dish every 0.5 to 1.1 s (s47.week.Case4Pace)"),NDish,Dt.Num()?Dt.Last():-1.));
  }
  else Lines.Add(TEXT("SKIP week four case: no array in this run to count the dishes of"));
  Check(S47FieldCase::LookFindsCab(10.,false)&&!S47FieldCase::LookFindsCab(30.,false)&&S47FieldCase::LookFindsCab(30.,true)&&!S47FieldCase::LookFindsCab(60.,true)&&S47FieldCase::CabTakes(),
   TEXT("the truck is no hiding place: a look finds it near, a running engine from further, and in week four the cab may take"));
  bool bOrder=true;TSet<int32> Firsts;
  for(int32 Seed=1;Seed<=200;++Seed)
  {
   const TArray<int32> L=S47FieldCase::LookOrder(Seed);
   TSet<int32> Seen;for(const int32 V:L)Seen.Add(V);
   bOrder&=L.Num()==S47FieldCase::LookDishes().Num()&&Seen.Num()==L.Num()&&L==S47FieldCase::LookOrder(Seed);
   if(L.Num())Firsts.Add(L[0]);
  }
  Check(bOrder&&Firsts.Num()>=3,TEXT("every look dish once, in an order the seed draws"));
  const bool bRule=!S47FieldCase::LookFinds(5.,false,false,true)&&!S47FieldCase::LookFinds(5.,true,true,false)&&S47FieldCase::LookFinds(5.,true,false,false)
   &&S47FieldCase::LookFinds(30.,true,false,true)&&!S47FieldCase::LookFinds(30.,true,false,false)&&!S47FieldCase::LookFinds(60.,true,false,true)&&!S47FieldCase::LookFinds(-1.,true,false,true);
  Check(bRule,TEXT("inside the walls never found; low and dark never; standing near, found; a lamp found from further"));
  Check(S47FieldCase::GiveUpTime()<FS47WeekCase::Phase3Cap&&S47FieldCase::LookTime(0)>S47FieldCase::SeenGrace,TEXT("it gives up before phase three's cap, and its first look leaves time to get down"));
  Check(S47FieldCase::WorkNeeded(false)>S47FieldCase::WorkNeeded(true)&&S47FieldCase::WorkNeeded(true)>=8.,TEXT("the breaker is held a while, longer in the dark"));
  {
   const double Need=S47FieldCase::WorkNeeded(true);
   const FString WaitPrompt=S47WeekField::CabinetPromptText(0.,Need,false);
   const FString HoldPrompt=S47WeekField::CabinetPromptText(Need*.5,Need,true);
   Check(S47WeekField::CabinetWorkDelta(1.,false)==1.&&S47WeekField::CabinetWorkDelta(1.,true)>1.
    &&WaitPrompt.Contains(TEXT("S-08"))&&WaitPrompt.Contains(TEXT("0%"))
    &&HoldPrompt.Contains(TEXT("S-08"))&&HoldPrompt.Contains(TEXT("50%"))
    &&S47WeekField::CabinetProgressPct(Need*2.,Need)==99,
    TEXT("S-08 cabinet UX keeps standing progression, boosts on Use/A, and formats live progress percentage"));
  }
 }
 // HORROR-SETS-20261202 (the horror critique, 9 and 10): no metronome; the felt layer
 {
  using namespace S47FieldCase;
  Check(Pace()&&Felt(),TEXT("HORROR-SETS: s47.week.Case4Pace and s47.week.Case4Felt are 1 as shipped"));
  const int32 N=LookDishes().Num();
  const double Old=LookTime(N-1);
  bool bGaps=true,bWhole=true,bFirst=true,bSame=true,bIrregular=true,bCap=true;TSet<int32> Shapes;
  for(int32 Seed=1;Seed<=300;++Seed)
  {
   const TArray<double> T=LookTimesFor(Seed,true);
   bSame&=T==LookTimesFor(Seed,true)&&T.Num()==N;
   if(T.Num()!=N||N<2){bGaps=false;continue;}
   bFirst&=T[0]==FirstLook&&T[0]>SeenGrace;
   double Lo=1e9,Hi=-1e9;
   for(int32 I=1;I<N;++I){const double G=T[I]-T[I-1];bGaps&=G>=GapLo-1e-6&&G<=GapHi+1e-6;Lo=FMath::Min(Lo,G);Hi=FMath::Max(Hi,G);}
   bIrregular&=Hi-Lo>=GapSpreadMin-1e-6;
   bWhole&=FMath::Abs(T.Last()-Old)<=Old*PaceSpread+1e-6;
   bCap&=T.Last()+GiveUpAfter<FS47WeekCase::Phase3Cap;
   Shapes.Add(int32(T[1]-T[0]));
  }
  Check(bSame&&bFirst&&bGaps&&bWhole&&bIrregular&&bCap&&Shapes.Num()>=8,
   FString::Printf(TEXT("HORROR-SETS (9): the looks come after seeded gaps of 14 to 34 s, never even (6 s or more between the longest and shortest), the whole within 10 %% of the old %.0f s, the first still at %.0f s, the giving up before phase three's cap"),Old,FirstLook));
  bool bOld=true;const TArray<double> T0=LookTimesFor(7,false);
  for(int32 I=0;I<N;++I)bOld&=T0.IsValidIndex(I)&&T0[I]==LookTime(I);
  const TArray<double> D0=DarkTimes(7,27,false);bool bDarkOld=D0.Num()==28;
  for(int32 I=0;I<D0.Num();++I)bDarkOld&=D0[I]==DarkStep*double(I);
  Check(bOld&&bDarkOld,TEXT("HORROR-SETS (9): s47.week.Case4Pace 0: a look every 22 s and the lamps in 0.24 s steps, as before"));
  bool bDark=true;TSet<int32> Steps;
  for(int32 Seed=1;Seed<=50;++Seed)
  {
   const TArray<double> D=DarkTimes(Seed,27,true);
   bDark&=D.Num()==28&&D[0]==0.&&D==DarkTimes(Seed,27,true);
   for(int32 I=1;I<D.Num();++I){const double G=D[I]-D[I-1];bDark&=G>=DarkLo-1e-6&&G<=DarkHi+1e-6;Steps.Add(int32(G*20.));}
  }
  Check(bDark&&Steps.Num()>=6,TEXT("HORROR-SETS (9): the array dies at 0.5 to 1.1 s a dish, unevenly (a clack at each, walking in)"));
  Check(BreathMay(10.,30.,true)&&!BreathMay(28.5,30.,true)&&!BreathMay(29.9,30.,true)&&BreathMay(28.5,30.,false)&&BreathMay(50.,-1.,true)&&!BreathMay(std::numeric_limits<double>::quiet_NaN(),30.,true),
   TEXT("HORROR-SETS (9): the figure's breath stops 2 s before each look (s47.week.Case4Pace 0: as before)"));
  Check(SayThought(true,false,false)&&!SayThought(true,true,false)&&!SayThought(true,false,true)&&SayThought(false,true,true),
   TEXT("HORROR-SETS (9): a thought about what happens only to a player not facing it who has not seen it; 0: always, as before"));
  Check(DarkTimes(26,0,true).Num()==1&&ClackTick(5.)>ClackTick(80.)&&ClackTick(80.)>ClackTick(200.)&&ClackTick(200.)>0.f&&ClackTick(ClackReach+1.)==0.f&&ClackTick(-1.)==0.f&&ClackTick(std::numeric_limits<double>::quiet_NaN())==0.f&&ClackTick(0.)<=1.f,
   TEXT("HORROR-SETS (10): each relay's clack ticks on the pad, harder the nearer it comes"));
 }
 // Save and Continue: an older save has none; on the ground it is the night waiting again; done is kept; the key is listed.
 {
  FState St;int32 Pn=0;LoadState(nullptr,St,Pn);
  Check(St.Phase==EPhase::Hook&&Pn==0&&!SaveState(St,0).IsValid(),TEXT("an older save has none and writes none until it is planned"));
  FState G;G.Phase=EPhase::Phase2;G.CaseNight=26;G.bDaleHook=G.bSlip=G.bNightCall=true;
  FState LG;int32 LP=0;LoadState(SaveState(G,26),LG,LP);
  Check(LG.Phase==EPhase::Night&&LG.CaseNight==26&&LP==26&&LG.bDaleHook&&LG.bNightCall&&LG.Outcome==EOutcome::None,TEXT("saved on the ground it is the night waiting again (Continue goes back to SARO's log)"));
  FState Out;Out.Phase=EPhase::Out;Out.Outcome=EOutcome::C;Out.CaseNight=26;Out.bSettled=true;
  FState LO;int32 LOP=0;LoadState(SaveState(Out,26),LO,LOP);
  FState Dn;Dn.Phase=EPhase::Done;FState LD;int32 LDP=0;LoadState(SaveState(Dn,0),LD,LDP);
  FState Hk;Hk.Phase=EPhase::Hook;Hk.CaseNight=26;FState LH;int32 LHP=0;LoadState(SaveState(Hk,26),LH,LHP);
  Check(LO.Phase==EPhase::Out&&LO.Outcome==EOutcome::C&&LOP==26&&LD.Phase==EPhase::Done&&LH.Phase==EPhase::Hook&&LHP==26,TEXT("a way out is kept with its letter, a planned night with its plan, and done stays done"));
  Check(FS47FreeformSession::ListedSaveKeys().Contains(TEXT("weekField")),TEXT("weekField is on the listed save keys"));
  FS47WeekCaseField C(nullptr);
  C.S.Phase=EPhase::Phase2;const bool bGround=!S47FieldCase::On()||(C.HoldsGround()&&!C.HoldsPlace());
  C.S.Phase=EPhase::Night;const bool bNightHeld=!S47FieldCase::On()||(!C.HoldsGround()&&C.HoldsPlace());
  C.S.Phase=EPhase::Done;const bool bDone=!C.HoldsGround()&&!C.HoldsPlace();
  Check(bGround&&bNightHeld&&bDone&&!Holds(nullptr)&&!HoldsPlace(nullptr)&&!NightHolds(nullptr),TEXT("on the ground it holds the ground, from the call SARO, and both let go when done"));
  // s47.week.Case4 0: the old behaviour exactly: nothing held, nothing taken, and a save that came in goes out untouched.
  if(Var)
  {
   const int32 Was=Var->GetInt();const EConsoleVariableFlags By=EConsoleVariableFlags(FMath::Max<uint32>(uint32(Var->GetFlags()&ECVF_SetByMask),uint32(ECVF_SetByCode)));
   const S47J::FObj In=SaveState(G,26);const FString InText=S47J::Write(In);
   Var->Set(TEXT("0"),By);
   FS47WeekCaseField Off(nullptr);Off.S.Phase=EPhase::Phase3;Off.Planned=26;Off.Loaded=In;
   const S47J::FObj OutObj=Off.Save();
   bool bOff=!S47FieldCase::On()&&!Off.HoldsGround()&&!Off.HoldsPlace()&&!Off.NightHolds(26,27.)&&!TakeHereState(S47FieldCase::On(),EPhase::Phase3,true)&&OutObj.IsValid()&&S47J::Write(OutObj)==InText;
   // the hooks elsewhere (FS47Taken::CaseTakeHere, the crosstalk's night, FS47WeekCasePost::HoldsPlace) give the old answers
   bool bHooks=!TakeHook(&Off)&&!CrosstalkHook(&Off,26)&&!PlaceHook(&Off)&&!TakeHook(nullptr)&&!CrosstalkHook(nullptr,26)&&!PlaceHook(nullptr);
   Off.S.Phase=EPhase::Night;bHooks&=!PlaceHook(&Off)&&!CrosstalkHook(&Off,26);
   Var->Set(*FString::FromInt(Was),By);
   // and on again, the same object answers as the case does
   Off.S.Phase=EPhase::Night;const bool bBack=!S47FieldCase::On()||(PlaceHook(&Off)&&CrosstalkHook(&Off,26)&&!CrosstalkHook(&Off,25));
   Check(bOff&&S47FieldCase::On()==(Was!=0),TEXT("s47.week.Case4 0 holds nothing, takes nobody and gives a loaded save back with the same content"));
   Check(bHooks&&bBack,TEXT("s47.week.Case4 0: the taking, crosstalk and held-place hooks answer as before the case; 1: as the case"));
  }
 }
 // Phase/state invariants, TierLets/LookTimeOf/GiveUpAt fallbacks, and DevPhase3/DevStop guards.
 {
  const FS47WeekCase::FPlan PF=PlanFor(7,26);
  const double BreachedAt=FMath::Min(PF.ArriveAt+FMath::Clamp(PF.Phase2Len,30.,150.)*UsualRate/3600.,31.9);
  Check(TierLets(PF.ArriveAt,UsualRate,PF,26)==S47NightTiers::Allows(ES47Allowed::Full,S47WeekField::DayHour(BreachedAt),26)
   &&FMath::IsNearlyEqual(PF.CallUntil,PF.ArriveAt+.5),
   TEXT("field plan call window and TierLets agree with the night tiers"));

  FS47WeekCaseField Dev(nullptr);
  bool bPhases=true;
  for(const EPhase Ph:{EPhase::Hook,EPhase::Day,EPhase::Night,EPhase::Phase1,EPhase::Phase2,EPhase::Phase3,EPhase::Out,EPhase::Done})
  {
   Dev.S=FState();Dev.S.Phase=Ph;Dev.S.CaseNight=26;Dev.S.bSettled=(Ph==EPhase::Out);
   const bool bWantGround=S47FieldCase::On()&&(Ph==EPhase::Phase1||Ph==EPhase::Phase2||Ph==EPhase::Phase3);
   const bool bWantPlace=S47FieldCase::On()&&Ph==EPhase::Night;
   const bool bWantNight=S47FieldCase::On()&&(Ph==EPhase::Day||Ph==EPhase::Night||Ph==EPhase::Phase1||Ph==EPhase::Phase2||Ph==EPhase::Phase3);
   bPhases&=Dev.HoldsGround()==bWantGround&&Dev.HoldsPlace()==bWantPlace&&Dev.NightHolds(26,26.5)==bWantNight;
   if(Ph==EPhase::Day)bPhases&=!Dev.NightHolds(26,18.);
   if(Ph==EPhase::Out){Dev.S.bSettled=false;bPhases&=Dev.NightHolds(26,26.5)==S47FieldCase::On();}
  }
  FString WhyNull;
  Dev.S=FState();Dev.S.Phase=EPhase::Phase1;Dev.S.CaseNight=26;
  const bool bRefusesNull=!Dev.DevStart(WhyNull)&&!WhyNull.IsEmpty()&&!Dev.DevPhase3(WhyNull)&&!WhyNull.IsEmpty()
   &&!Dev.DevRestore(WhyNull)&&!WhyNull.IsEmpty()&&!Dev.DevForce(EOutcome::C,WhyNull)&&!WhyNull.IsEmpty();
  Dev.DevBefore=FState();Dev.DevBefore.Phase=EPhase::Phase2;Dev.DevBefore.CaseNight=24;Dev.DevPlanned=24;Dev.bDevBefore=true;
  Dev.S.Phase=EPhase::Phase3;Dev.S.CaseNight=26;Dev.Planned=26;
  Dev.DevStop();
  const bool bRestored=Dev.Phase()==(S47FieldCase::On()?EPhase::Night:EPhase::Phase2)&&Dev.S.CaseNight==24&&Dev.PlannedNight()==24&&!Dev.bDevBefore;
  const bool bLookFallback=Dev.LookTimeOf(0)==S47FieldCase::LookTime(0)&&Dev.GiveUpAt()==S47FieldCase::GiveUpTime();
  Dev.LookAtT=S47FieldCase::LookTimesFor(7,true);
  const bool bLookDrawn=Dev.LookAtT.Num()>0&&Dev.LookTimeOf(0)==Dev.LookAtT[0]&&Dev.GiveUpAt()==Dev.LookAtT.Last()+S47FieldCase::GiveUpAfter&&Dev.GiveUpAt()<FS47WeekCase::Phase3Cap;
  Check(bPhases&&bRefusesNull&&bRestored&&bLookFallback&&bLookDrawn,
   TEXT("all field phases keep hold/night invariants, dev transitions refuse without Freeform, DevStop restores prior state, and LookTimeOf/GiveUpAt match pace"));
  if(Var)
  {
   const int32 Was=Var->GetInt();const EConsoleVariableFlags By=EConsoleVariableFlags(FMath::Max<uint32>(uint32(Var->GetFlags()&ECVF_SetByMask),uint32(ECVF_SetByCode)));
   Var->Set(TEXT("0"),By);
   FS47WeekCaseField Off(nullptr);Off.S.Phase=EPhase::Phase1;Off.S.CaseNight=26;
   FString WhyOff;
   const bool bDevOff=!Off.DevStart(WhyOff)&&!Off.DevPhase3(WhyOff)&&!Off.DevForce(EOutcome::C,WhyOff);
   Var->Set(*FString::FromInt(Was),By);
   Check(bDevOff,TEXT("s47.week.Case4 0 refuses DevStart, DevPhase3 and DevForce cleanly"));
  }
  if(S47FieldCase::On())
  {
   US47Main* Host=NewObject<US47Main>();
   Host->SessionMode=ES47SessionMode::Freeform;
   Host->Freeform=MakeShared<FS47FreeformSession>(Host);
   Host->Freeform->Begin(nullptr);
   FS47FreeformSession* F=Host->Freeform.Get();
   FS47WeekCaseField* Field=F->WeekField.Get();
   FString Why;
   const bool bStarted=Field&&Field->DevStart(Why);
   if(Field)
   {
    Field->S.Phase=EPhase::Phase1;Field->DarkT=0;Field->DarkDone=0;
   }
   const bool bPhase3=Field&&Field->DevPhase3(Why)&&Field->Phase()==EPhase::Phase3&&Field->bCut&&Field->bOurFault&&!Field->bRestored&&F->PowerFault()&&Field->DarkT<0;
   const bool bRestore=Field&&Field->DevRestore(Why)&&Field->PowerBack()&&!F->PowerFault()&&F->HasFinding(S47WeekField::Key(TEXT("power"),Field->S.CaseNight));
   FString WhyAgain;
   const bool bRepeatRefused=Field&&!Field->DevRestore(WhyAgain)&&!WhyAgain.IsEmpty();
   // Already restored before DevPhase3: must stay restored and not re-cut power.
   const bool bKeepRestored=Field&&Field->DevPhase3(Why)&&Field->PowerBack()&&!F->PowerFault();
   if(Field)Field->DevStop();
   // External power fault already on before DevPhase3: DevPhase3 records bCut without taking ownership or clearing it on DevRestore/DevStop.
   F->SetPowerFault(true);
   const bool bExtStart=Field&&Field->DevStart(Why);
   if(Field)Field->S.Phase=EPhase::Phase1;
   const bool bExtPhase3=Field&&Field->DevPhase3(Why)&&Field->bCut&&!Field->bOurFault&&F->PowerFault();
   FString WhyExt;
   const bool bExtRefused=Field&&!Field->DevRestore(WhyExt)&&!WhyExt.IsEmpty()&&F->PowerFault();
   if(Field)Field->DevStop();
   const bool bExtKept=F->PowerFault();
   F->SetPowerFault(false);
   Host->Freeform->Stop();
   Host->Freeform.Reset();
   Check(bStarted&&bPhase3&&bRestore&&bRepeatRefused&&bKeepRestored&&bExtStart&&bExtPhase3&&bExtRefused&&bExtKept,
    TEXT("DevPhase3 activates the power cut before DarkT finishes so DevRestore succeeds cleanly, without breaking already-restored or external-fault states"));
  }
 }
 // CASE-SHOT-20261204 (N-11) / PLAN-CHECK-2: Week 4 breach and light-sweep camera grabs, truck/indoor exclusion, book parity, and reduced motion.
 {
  const FVector Fig(12.,0.,-40.),Look(15.,0.,-43.);
  const FVector DoorAt=S47WeekField::BreachShotAt(Fig);
  const FVector SweepPlaced=S47WeekField::LightShotAt(true,Fig,Look);
  const FVector SweepFallback=S47WeekField::LightShotAt(false,Fig,Look);
  const bool bAims=DoorAt.Equals(FVector(12.,2.,-40.))&&SweepPlaced.Equals(FVector(12.,2.,-40.))&&SweepFallback.Equals(FVector(15.,1.,-43.));
  const bool bGate=!S47WeekField::MayOfferBreachShot(false,nullptr)&&!S47WeekField::MayOfferBreachShot(true,nullptr)
   &&S47WeekField::MayOfferLightShot(true,true,S47FieldCase::LookReach*1.5-.1)
   &&!S47WeekField::MayOfferLightShot(true,false,5.)&&!S47WeekField::MayOfferLightShot(false,true,5.)
   &&!S47WeekField::MayOfferLightShot(true,true,S47FieldCase::LookReach*1.5);
  S47CaseShot::FBook Book;
  const bool bBookFresh=FCString::Strcmp(S47WeekField::ShotTag,TEXT("field"))==0
   &&S47CaseShot::FreeFor(Book,S47CaseShot::EKind::Door,26,S47WeekField::ShotTag)
   &&S47CaseShot::FreeFor(Book,S47CaseShot::EKind::Light,26,S47WeekField::ShotTag);
  S47CaseShot::Use(Book,S47CaseShot::EKind::Door,26,S47WeekField::ShotTag);
  S47CaseShot::Use(Book,S47CaseShot::EKind::Light,26,S47WeekField::ShotTag);
  const bool bBookUsed=!S47CaseShot::FreeFor(Book,S47CaseShot::EKind::Door,26,S47WeekField::ShotTag)
   &&!S47CaseShot::FreeFor(Book,S47CaseShot::EKind::Light,26,S47WeekField::ShotTag)
   &&S47CaseShot::FreeFor(Book,S47CaseShot::EKind::Door,26,TEXT("post"));
  S47CaseShot::FIn Clear;Clear.DistM=15.;
  const TCHAR* RefuseWhy=TEXT("");
  const bool bClear=S47CaseShot::Decide(Clear,RefuseWhy);
  S47CaseShot::FIn Reduced=Clear;Reduced.bHeadMotion=false;
  const bool bReduced=!S47CaseShot::Decide(Reduced,RefuseWhy);
  S47CaseShot::FIn Driving=Clear;Driving.bDriving=true;
  const bool bDriving=!S47CaseShot::Decide(Driving,RefuseWhy);
  S47CaseShot::FIn NearLight=Clear;NearLight.bLight=true;NearLight.DistM=1.5;
  const bool bNearLight=!S47CaseShot::Decide(NearLight,RefuseWhy);
  const bool bSafeNull=!S47CaseShot::Offer(nullptr,S47CaseShot::EKind::Door,DoorAt,26,S47WeekField::ShotTag)
   &&!S47CaseShot::Offer(nullptr,S47CaseShot::EKind::Light,SweepPlaced,26,S47WeekField::ShotTag);
  Check(bAims&&bGate&&bBookFresh&&bBookUsed&&bClear&&bReduced&&bDriving&&bNearLight&&bSafeNull,
   TEXT("week four case shots aim at the figure/sweep, gate on outdoor/non-truck states, track field book parity, and respect reduced motion"));
 }
 // The words: clean by the happenings' list, the script lint, no names; the hook says where and when, never what.
 {
  FString Bad;
  for(const FString& T:AllWords())
  {
   FString Which;
   if(!S47ChurchCase::WordsClean(T,&Which)||!S47Hap::Clean(T)||!S47Script::LintText(T).IsEmpty()||T.Contains(TEXT("8:15"))||T.Contains(TEXT("Reyes")))Bad+=T.Left(48)+TEXT(" [")+Which+TEXT("] / ");
  }
  Check(Bad.IsEmpty(),TEXT("every line is clean ")+Bad);
  bool bNoWhat=true;
  {const FString L=FString(S47WeekField::HookNote).ToLower();for(const TCHAR* Wd:{TEXT("tall"),TEXT("figure"),TEXT("power"),TEXT("dark"),TEXT("taken"),TEXT("standing"),TEXT("026")})bNoWhat&=!L.Contains(Wd);}
  Check(bNoWhat,TEXT("the hook says where and when, never what"));
  bool bNoHead=true;for(const FString& T:AllWords())bNoHead&=!T.StartsWith(TEXT("DALE"))&&!T.Contains(TEXT(" D.\""));
  Check(bNoHead,TEXT("nothing on paper is captioned or signed in his name"));
 }
 // Tom's voice rule: every line in his name is one of his recorded takes, word for word, and in the bank on the walkie.
 {
  const TArray<FString> Said=DaleWords(),Texts=TakeTexts(),Ids=TakeIds();
  bool bAll=Said.Num()>0;FString Missing;
  for(const FString& T:Said)if(!Texts.Contains(T)){bAll=false;Missing+=T.Left(40)+TEXT(" / ");}
  TSet<FString> Unique;for(const FString& T:Texts)Unique.Add(T);
  Check(bAll&&Unique.Num()==Texts.Num()&&Ids.Num()==Texts.Num(),TEXT("every line in his name is one of the reused takes ")+Missing);
  FString Raw;
  const FString Bank=FPaths::ProjectContentDir()/TEXT("Audio/Raw/voices.json");
  if(FFileHelper::LoadFileToString(Raw,*Bank))
  {
   S47J::FObj Root;const TSharedRef<TJsonReader<>> R=TJsonReaderFactory<>::Create(Raw);
   TMap<FString,FString> Have;
   if(FJsonSerializer::Deserialize(R,Root)&&Root.IsValid())
    for(const TSharedPtr<FJsonValue>& V:S47J::Arr(S47J::Obj(S47J::Obj(Root,TEXT("dale")),TEXT("catalog")),TEXT("clips")))
    {
     const S47J::FObj Clip=V.IsValid()?V->AsObject():nullptr;
     if(Clip.IsValid()&&S47J::Str(Clip,TEXT("channel"))==TEXT("walkie"))Have.Add(S47J::Str(Clip,TEXT("id")),S47J::Str(Clip,TEXT("text")));
    }
   bool bBank=Have.Num()>0;FString Off;
   for(int32 I=0;I<Ids.Num();++I){const FString* T=Have.Find(Ids[I]);if(!T||*T!=Texts[I]){bBank=false;Off+=Ids[I]+TEXT(" ");}}
   Check(bBank,FString::Printf(TEXT("each reused take is in the voice bank on the walkie with these exact words (%d takes) %s"),Have.Num(),*Off));
  }
  else Lines.Add(TEXT("SKIP week four case: voices.json is not here (")+Bank+TEXT("): the reused takes are checked against the list only (verified against the bank on 2 Dec)"));
 }
 return OK;
}
