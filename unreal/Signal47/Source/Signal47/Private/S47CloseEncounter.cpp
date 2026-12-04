// CLOSE-ENCOUNTERS-20261118 (S47CloseEncounter.h; Docs/Design/Director/NAERKONTAKT-GRADER.md): Hynek's kinds over the night's own
// records, the month's gates for the dangerous ones, and CE-5, the player answering them.
#include "S47CloseEncounter.h"
#include "S47TextCritic.h"
#include "S47Attention.h"
#include "S47FieldRadio.h"
#include "S47Freeform.h"
#include "S47Happenings.h"
#include "S47Drive.h"
#include "S47Main.h"
#include "S47Openings.h"
#include "S47NightRhythm.h"
#include "S47NightTiers.h"
#include "S47Rhythm.h"
#include "S47WeekCurve.h"
#include "S47Taken.h"
#include "S47WeekCase.h"
#include "HAL/IConsoleManager.h"
#include "S47Truck.h"

namespace S47CloseEncounter
{
namespace
{
 // Every kind of night record (FS47Happenings::NightFindingKinds) has a row: a new kind fails the self-test until it is decided.
 // Hynek: CE-1 seen close, nothing else; CE-2 it leaves physical effects (the engine, the lights, the animals, the ground, the counter);
 // CE-3 beings seen with it; CE-4 the witness taken. A far light, a sound, a call or a figure with no craft is not a close encounter.
 const TPair<const TCHAR*,EKind> Rows[]={
  {TEXT("landing_seen"),EKind::CE1},{TEXT("dish_lights"),EKind::CE1},
  {TEXT("car_dies"),EKind::CE2},{TEXT("clock_ahead"),EKind::CE2},{TEXT("cattle_ring"),EKind::CE2},{TEXT("blackout"),EKind::CE2},
  {TEXT("car_light"),EKind::CE2},{TEXT("geiger_landing"),EKind::CE2},{TEXT("geiger_trace"),EKind::CE2},{TEXT("geiger_sample"),EKind::CE2},
  {TEXT("lights_trace_bignight"),EKind::CE2},{TEXT("big_felt"),EKind::CE2},{TEXT("trough_birds"),EKind::CE2},
  {TEXT("figure_near"),EKind::CE3},{TEXT("eyes_window"),EKind::CE3},
  {TEXT("taken"),EKind::CE4},
  {TEXT("reply"),EKind::CE5},{TEXT("lights_back"),EKind::CE5},{TEXT("walkie_back"),EKind::CE5},
  // not close encounters: far off, heard, told, or nothing seen with it
  {TEXT("landing_logged"),EKind::None},{TEXT("cb_echo"),EKind::None},{TEXT("cb_empty"),EKind::None},{TEXT("cb_wrong"),EKind::None},
  {TEXT("hitcher"),EKind::None},{TEXT("rv"),EKind::None},{TEXT("carcass"),EKind::None},{TEXT("house_lit"),EKind::None},
  {TEXT("horizon_figure"),EKind::None},{TEXT("beam_figure"),EKind::None},{TEXT("road_glimpse"),EKind::None},{TEXT("road_tracks"),EKind::None},
  {TEXT("cinema_film"),EKind::None},{TEXT("room6_tv"),EKind::None},{TEXT("array_burst"),EKind::None},{TEXT("hood_warm"),EKind::None},
  {TEXT("truck_tracks"),EKind::None},{TEXT("animals_flee"),EKind::None},{TEXT("dust_devil"),EKind::None},{TEXT("missing"),EKind::None},
  {TEXT("dogs_hush"),EKind::None},{TEXT("phone_empty"),EKind::None},{TEXT("answer"),EKind::None},
  {TEXT("windmill_knock"),EKind::None},{TEXT("school_swing"),EKind::None},{TEXT("mine_knock"),EKind::None},{TEXT("bay_door"),EKind::None},
  {TEXT("cemetery_lamp"),EKind::None},{TEXT("shack_lamp"),EKind::None},{TEXT("road_flare"),EKind::None},{TEXT("cairn_stones"),EKind::None},
  // M1-REACH-20261121: humour's notes and the AM caller's: a pink car, a song, a small man, a tall one in the lights, a caller who has it wrong
  {TEXT("humor_car"),EKind::None},{TEXT("humor_singer"),EKind::None},{TEXT("humor_crossing"),EKind::None},{TEXT("humor_pump"),EKind::None},{TEXT("am_caller"),EKind::None},
  // ARCADE-WAKES-20261122: the diner's arcade cabinet waking by itself, nothing seen with it (as room 6's TV): no close encounter
  {TEXT("arcade_wakes"),EKind::None},
  // PHOTO-LOOP-20261122 (S47DriveOut.cpp): two lights by a far gate, a pickup backing a stock trailer: no close encounter
  {TEXT("drive_out"),EKind::None}};
 const TPair<const TCHAR*,EKind>* RowOf(const FString& Kind)
 {
  for(const auto& R:Rows)if(Kind==R.Key)return &R;
  return nullptr;
 }
 const TCHAR* const Count[]={TEXT("no"),TEXT("one"),TEXT("two"),TEXT("three"),TEXT("four"),TEXT("five"),TEXT("six")};
 const TCHAR* Times(int32 N){return Count[FMath::Clamp(N,0,6)];}
 // SPOTLIGHT-CE5-20261118 (the self-tests): the truck spotlight switched on and off Toggles times, .4 s apart, then left off past
 // SignalGap, through the same lamp test and count StepSignal uses. bShines: owned and fitted to the truck being driven, engine on.
 // Early: a pattern given before the pause (never should be).
 int32 SpotPattern(bool bShines,bool bAims,int32 Toggles,int32* Early=nullptr)
 {
  FSignalCount C;C.Reset(false);double T=0;int32 Got=0;
  for(int32 I=0;I<Toggles;++I){Got+=C.Step(SignalLamp(false,bShines,bAims),T);T+=.4;Got+=C.Step(SignalLamp(false,false,bAims),T);T+=.4;}
  if(Early)*Early=Got;
  T+=SignalGap+.1;
  return Got+C.Step(SignalLamp(false,false,bAims),T);
 }
}

const TCHAR* Label(EKind K)
{
 switch(K){case EKind::CE1:return TEXT("CE-1");case EKind::CE2:return TEXT("CE-2");case EKind::CE3:return TEXT("CE-3");case EKind::CE4:return TEXT("CE-4");case EKind::CE5:return S47TextCritic::T(TEXT("CONTACT"),TEXT("CE-5"));default:return TEXT("");}
}
const TCHAR* Definition(EKind K)
{
 switch(K)
 {
 case EKind::CE1:return TEXT("A close encounter of the first kind: something seen up close, within a few hundred feet, that left nothing behind.");
 case EKind::CE2:return TEXT("A close encounter of the second kind: it left physical effects, on the ground, on animals, or on engines, lights and radios.");
 case EKind::CE3:return TEXT("A close encounter of the third kind: someone, or something alive, was seen with it.");
 case EKind::CE4:return S47TextCritic::T(TEXT("A close encounter of the fourth kind: the witness was lost for a while, and there is time missing."),TEXT("A close encounter of the fourth kind: the witness was taken, and there is time missing."));
 case EKind::CE5:return S47TextCritic::T(TEXT("The witness signalled first, and something answered. Not on any scale yet."),TEXT("A close encounter of the fifth kind: the witness signalled first, and something answered."));
 default:return TEXT("");
 }
}
FString RecordLine(EKind K){return K==EKind::None?FString():FString::Printf(TEXT("%s. %s"),Label(K),Definition(K));}
EKind OfKind(const FString& Kind){const auto* R=RowOf(Kind);return R?R->Value:EKind::None;}
bool Decided(const FString& Kind){return RowOf(Kind)!=nullptr;}
EKind OfRecord(const FString& Id)
{
 if(Id.StartsWith(TEXT("taken-")))return EKind::CE4;
 if(FS47Happenings::IsNightFinding(Id))return OfKind(FS47Happenings::NightFindingKind(Id));
 // FS47FarmSite's records: a body that came to the lights' marks (the visit, the dent in the idling truck) was seen with them; the
 // marks themselves (pressed ground, haze) are their physical traces. A door tried at SARO in the small hours: someone at it.
 if(Id.EndsWith(TEXT("_visit"))||Id.EndsWith(TEXT("_dent"))||Id.StartsWith(TEXT("door-visit-")))return EKind::CE3;
 // ROCK-LANDING-20261205 (S47RockLanding): the craft at the rock with three in its light: someone was seen with it
 if(Id.StartsWith(TEXT("lights_trace_rock_d")))return EKind::CE3;
 if(Id==TEXT("farm_trace")||Id.StartsWith(TEXT("lights_trace_"))||Id.StartsWith(TEXT("field_night")))return EKind::CE2;
 // SCEN-ARRAYORBS-20261121: the lights over the dishes photographed from the ground among them (S47ArrayOrbs.h): seen close, nothing left
 if(Id.StartsWith(TEXT("array_orbs_seen_d")))return EKind::CE1;
 return EKind::None;
}
EKind OfEvent(const FString& Id)
{
 if(Id==TEXT("landing")||Id==TEXT("dish_lights"))return EKind::CE1;
 if(Id==TEXT("car_dies")||Id==TEXT("cattle_ring")||Id==TEXT("town_blackout")||Id==TEXT("car_light")||Id==TEXT("big_night")||Id==TEXT("trough_birds"))return EKind::CE2;
 if(Id==TEXT("figure_near")||Id==TEXT("eyes_window"))return EKind::CE3;
 return EKind::None;
}
bool CanTake(const FString& Id){return Id==TEXT("car_light")||Id==TEXT("figure_near");}

bool KindMay(EKind K,int32 Night,double H)
{
 if(K==EKind::None)return false;
 if(K==EKind::CE1)return true;
 // CE-2 from the first night: the truck's electrics dying under a passing (Levelland) is the first night's own; the ground's traces,
 // the cattle and the counter come from night CE2From by their own draws (director.json from_day).
 if(K==EKind::CE2)return Night>=1;
 return Night>=LateNight&&H>=LateHour&&H<LateUntil;
}
float TakingShare(int32 Night)
{
 if(Night<LateNight)return 0.f;
 const int32 W=S47NightTiers::WeekOf(Night);
 return W<=1?.25f:W==2?.35f:W==3?.45f:.55f;
}
bool TakingNight(int32 Seed,int32 Night){return Night>=LateNight&&FS47NightRhythm::Roll(Seed,Night,0x43453454u)<TakingShare(Night);}
bool EarlyTaking(int32 Seed,int32 Night){return FS47NightRhythm::Roll(Seed,Night,0x43453445u)<EarlyShare;}
bool TakingMay(int32 Seed,int32 Night,double H,bool bWeekCase)
{
 // WEEK-CURVE-20261122: with s47.loop.WeekCurveGates from night 8 (CountyTakeFrom). WEEKCASE-E-20261127 (s47.loop.WeekCaseEarlyTake):
 // the week case's own taking (FS47Taken::Gate, case on the ground) is let by that night gate and keeps only LateNight and the hours.
 if(Night<(bWeekCase?LateNight:S47WeekCurve::TakeFrom(LateNight))||H>=LateUntil)return false;
 if(H>=LateHour)return true;
 return TakingNight(Seed,Night)&&EarlyTaking(Seed,Night);
}
bool LightTakes(int32 Seed,int32 Night,double H,bool bProvoked,bool bWeekCase){return TakingMay(Seed,Night,H,bWeekCase)&&(bProvoked||TakingNight(Seed,Night));}

bool ReplyMay(int32 Night,double H,bool bTried,FString* Why)
{
 const auto No=[Why](const TCHAR* W){if(Why)*Why=W;return false;};
 if(Night<LateNight)return No(TEXT("Not yet. The calibration line is for the morning checks this week."));
 if(H<LateHour||H>=LateUntil)return No(TEXT("Only late at night, from 22:00."));
 if(bTried)return No(TEXT("Once a night is plenty."));
 return true;
}
float ReplyChance(int32 Night)
{
 if(Night<LateNight)return 0.f;
 const int32 W=S47NightTiers::WeekOf(Night);
 return W<=1?.3f:W==2?.4f:W==3?.5f:.55f;
}
bool AntennaAnswers(int32 Seed,int32 Night){return Night>=LateNight&&FS47NightRhythm::Roll(Seed,Night,0x43453541u)<ReplyChance(Night);}
bool LightsAnswer(int32 Seed,int32 Night){return Night>=LateNight&&FS47NightRhythm::Roll(Seed,Night,0x4345354cu)<FMath::Min(1.f,ReplyChance(Night)+.1f);}
bool WalkieAnswers(int32 Seed,int32 Night){return Night>=LateNight&&FS47NightRhythm::Roll(Seed,Night,0x43453557u)<ReplyChance(Night);}
bool SpotAims(const FVector& From,const FVector& Ahead,const FVector& At)
{
 const FVector Flat(Ahead.X,0,Ahead.Z),To(At.X-From.X,0,At.Z-From.Z);
 if(Flat.IsNearlyZero()||To.Size()<1.)return false;
 const double Cos=FVector::DotProduct(Flat.GetSafeNormal(),To.GetSafeNormal());
 return Cos>0&&Cos>=FMath::Cos(FMath::DegreesToRadians(SpotAimDeg));
}
void FSignalCount::Track(bool bFlashlight,bool bSpotLit,int32 Switches)
{
 const bool bSwitched=Switches!=SpotSwitches;SpotSwitches=Switches;
 if(bSpotLit&&!bSpotWas&&!bSwitched&&!bFlashlight)bWas=true;
 bSpotWas=bSpotLit;
}
int32 FSignalCount::Blinked(const FHeadBlink& H)
{
 if(H.Blinks<0){HeadBlinks=-1;return 0;}  // nobody driving: the next truck's count is taken as it is
 const int32 New=HeadBlinks>=0&&H.Blinks>HeadBlinks?H.Blinks-HeadBlinks:0;
 HeadBlinks=H.Blinks;
 return H.bAims?New:0;
}
FHeadBlink HeadBlinkOf(const FS47Truck* Driven,const FVector& At)
{
 FHeadBlink H;
 if(Driven){H.Blinks=Driven->Blinks();H.bAims=Driven->AimsAt(At);}
 return H;
}
int32 SignalStep(FSignalCount& C,bool bFlashlight,const FS47TruckLamp* Spot,const FVector& At,bool bLights,double T,const FHeadBlink& Heads)
{
 const bool bShines=Spot&&Spot->Shining();
 const bool bAims=bShines&&Spot->Aims(At);
 C.Track(bFlashlight,bShines&&bAims,Spot?Spot->Switches():0);
 const int32 Blinked=C.Blinked(Heads); // HEADLIGHT-BLINK-20261122: taken every step, so a blink made with no lights there never counts later
 const bool bLamp=SignalLamp(bFlashlight,bShines,bAims);
 if(!bLights){C.Reset(bLamp);return 0;}
 if(Blinked>0){C.Flashes+=Blinked;C.Last=T;}
 return C.Step(bLamp,T);
}
int32 FSignalCount::Step(bool bLamp,double T)
{
 if(bLamp&&!bWas){++Flashes;Last=T;}
 bWas=bLamp;
 if(Flashes>0&&T-Last>SignalGap)
 {
  const int32 N=Flashes;Flashes=0;
  return N<SignalMin?0:FMath::Min(N,SignalMax); // a lamp switched on once is not a signal
 }
 return 0;
}
FString WalkieKey(int32 Night){return FString::Printf(TEXT("walkie_back_d%d"),Night);}
FString WalkieNoneKey(int32 Night){return FString::Printf(TEXT("walkie_none_d%d"),Night);}
FString ReplyKey(int32 Night){return FString::Printf(TEXT("reply_d%d"),Night);}
FString ReplyNoneKey(int32 Night){return FString::Printf(TEXT("reply_none_d%d"),Night);}
FString LightsKey(int32 Night){return FString::Printf(TEXT("lights_back_d%d"),Night);}
FString LightsNoneKey(int32 Night){return FString::Printf(TEXT("lights_none_d%d"),Night);}
// VOICE: dale_ce5_warn (Dale's designed voice, never a clone; take in the bank dale, found by id or exact text, walkie)
const TCHAR* DaleWarn(){return TEXT("Hey. Whatever you just did, don't do it again. You don't wave at a thing like that. You don't know what you're saying yes to.");}
int32 PayBonus(EKind K)
{
 switch(K){case EKind::CE2:return 1;case EKind::CE3:return 3;case EKind::CE4:return 4;case EKind::CE5:return 4;default:return 0;}
}

FNight DrawNight(const FS47Rhythm& R,int32 Seed,int32 Night)
{
 FNight N;N.bCalm=FS47NightRhythm::Quiet(Seed,Night);
 TMap<FString,double> Plan;
 FS47Happenings::DrawPlain(&R,Seed,Night,N.bCalm,true,Plan);
 // The slot as PlanTonight has it (FS47FreeformSession::BodyStartHour: nobody taken yet; FS47Rhythm::SlotAtLeast: the week owes one).
 const FS47RhythmWeek Week=R.Data().Week(Night);
 const double Start=FS47NightRhythm::StartHour(Seed,Night,0);
 const float AtLeast=FS47Rhythm::SlotOwed(Seed,Night,[&R](int32 X){return R.Data().Week(X).Danger;},[Seed](int32 X){return FS47NightRhythm::Quiet(Seed,X);})?1.f:0.f;
 const double At=FS47Rhythm::DangerSlotHour(Seed,Night,Week.Danger,Start,N.bCalm,AtLeast);
 const double Out=FS47Rhythm::DangerSlotHour(Seed,Night,Week.Danger,S47NightTiers::AwayStartHour(Start,Night)-24.,N.bCalm,AtLeast,
  S47NightTiers::CountyOpen(Night)?FMath::Min(26.,S47NightTiers::AwayFullHour(Night)):26.);
 FS47Happenings::DrawShapes(&R,Seed,Night,At,Out,false,Plan);
 const bool bTakes=TakingNight(Seed,Night);
 for(const auto& KV:Plan)
 {
  const EKind K=OfEvent(KV.Key);
  if(K!=EKind::None)N.bKinds[uint8(K)]=true;
  const bool bLate=K>=EKind::CE3||CanTake(KV.Key);
  if(bLate&&(N.EarliestLate<0||KV.Value<N.EarliestLate))N.EarliestLate=KV.Value;
  if(CanTake(KV.Key)&&bTakes&&TakingMay(Seed,Night,KV.Value))N.bKinds[uint8(EKind::CE4)]=true;
 }
 N.bKinds[uint8(EKind::CE5)]=ReplyMay(Night,23.,false);
 return N;
}

bool SelfTest(TArray<FString>& Lines)
{
 bool OK=true;const auto Check=[&](bool B,const FString& Why){OK&=B;Lines.Add(FString::Printf(TEXT("%s close encounters: %s"),B?TEXT("PASS"):TEXT("FAIL"),*Why));};
 {
  FString Undecided;for(const FString& K:FS47Happenings::NightFindingKinds())if(!Decided(K))Undecided+=K+TEXT(" ");
  Check(Undecided.IsEmpty()&&FS47Happenings::NightFindingKinds().Contains(TEXT("reply"))&&FS47Happenings::NightFindingKinds().Contains(TEXT("lights_back")),
   TEXT("every kind of night record has a decided kind on Hynek's scale")+(Undecided.IsEmpty()?FString():TEXT(" (none for: ")+Undecided.TrimEnd()+TEXT(")")));
 }
 Check(OfRecord(TEXT("landing_seen_d4"))==EKind::CE1&&OfRecord(TEXT("dish_lights_d6"))==EKind::CE1&&OfRecord(TEXT("car_dies_d2"))==EKind::CE2&&OfRecord(TEXT("clock_ahead_d2"))==EKind::CE2
  &&OfRecord(TEXT("cattle_ring_d3"))==EKind::CE2&&OfRecord(TEXT("blackout_d18"))==EKind::CE2&&OfRecord(TEXT("geiger_landing_3"))==EKind::CE2&&OfRecord(TEXT("lights_trace_bignight_d2"))==EKind::CE2
  &&OfRecord(TEXT("farm_trace"))==EKind::CE2&&OfRecord(TEXT("lights_trace_feeder"))==EKind::CE2&&OfRecord(TEXT("field_night6"))==EKind::CE2
  &&OfRecord(TEXT("figure_near_d11"))==EKind::CE3&&OfRecord(TEXT("eyes_window_d7"))==EKind::CE3&&OfRecord(TEXT("farm_trace_visit"))==EKind::CE3&&OfRecord(TEXT("field_night6_visit"))==EKind::CE3&&OfRecord(TEXT("door-visit-9"))==EKind::CE3
  &&OfRecord(TEXT("taken-12-90000"))==EKind::CE4&&OfRecord(TEXT("reply_d6"))==EKind::CE5&&OfRecord(TEXT("lights_back_d8"))==EKind::CE5&&OfRecord(TEXT("walkie_back_d7"))==EKind::CE5&&OfRecord(TEXT("walkie_none_d7"))==EKind::None
  &&OfRecord(TEXT("reply_none_d6"))==EKind::None&&OfRecord(TEXT("lights_none_d6"))==EKind::None&&OfRecord(TEXT("horizon_figure_d3"))==EKind::None&&OfRecord(TEXT("road_glimpse_d2"))==EKind::None
  &&OfRecord(TEXT("hitcher_d12"))==EKind::None&&OfRecord(TEXT("landing_logged_d4"))==EKind::None&&OfRecord(TEXT("array_burst_d1"))==EKind::None&&OfRecord(TEXT("door-marks-4"))==EKind::None,
  TEXT("the existing records map as the design's table: the lights seen close CE-1; the truck's electrics, the clock, the cattle, the blackout, the counter, the marks CE-2; the figure near, the eyes at the window, a visit CE-3; being taken CE-4; an answer CE-5; a far light, a glimpse, a voice or a silence nothing"));
 {
  bool bWords=true;
  for(const EKind K:{EKind::CE1,EKind::CE2,EKind::CE3,EKind::CE4,EKind::CE5})
  {const FString L=RecordLine(K);bWords&=L.StartsWith(Label(K))&&(L.Contains(TEXT(" kind: "))||(K==EKind::CE5&&S47TextCritic::On()))&&!L.Contains(TEXT("47"))&&L.Len()<160;}
  bWords&=RecordLine(EKind::None).IsEmpty()&&RecordLine(EKind::CE2).Contains(TEXT("second kind"))&&RecordLine(EKind::CE4).Contains(S47TextCritic::On()?TEXT("lost for a while"):TEXT("taken"));
  const FString Dale=DaleWarn();
  bWords&=!Dale.IsEmpty()&&!Dale.Contains(TEXT("Close Encounters"))&&!Dale.Contains(TEXT("47"));
  Check(bWords,TEXT("each kind has one plain line for the field record (its label, its kind, no station number), and Dale has his word against answering them"));
 }
 Check(PayBonus(EKind::None)==0&&PayBonus(EKind::CE1)==0&&PayBonus(EKind::CE1)<=PayBonus(EKind::CE2)&&PayBonus(EKind::CE2)<PayBonus(EKind::CE3)&&PayBonus(EKind::CE3)<=PayBonus(EKind::CE4)&&PayBonus(EKind::CE5)>=PayBonus(EKind::CE3)
  &&FS47FreeformSession::FieldRecordPay+PayBonus(EKind::CE4)<FS47FreeformSession::SideCap,TEXT("a higher kind is worth a little more at OPS, never a week's field allowance in one record"));
 {
  // SPOTLIGHT-CE5-20261118: the truck spotlight flashed at their lights is the flashlight's signal: aimed within SpotAimDeg across the
  // ground and ahead; counted the same (two to six, one is nothing, more is six); nothing when it is not shining (not owned, not on
  // the truck being driven) or points away.
  const FVector From(0,1.9,0),Ahead(0,0,-1);
  const bool bAim=SpotAims(From,Ahead,FVector(10,26,-60))&&SpotAims(From,Ahead,FVector(0,40,-30))&&!SpotAims(From,Ahead,FVector(60,26,-60))
   &&!SpotAims(From,Ahead,FVector(4,26,60))&&!SpotAims(From,FVector::ZeroVector,FVector(0,26,-60));
  int32 Early=0,Early9=0;
  const int32 Three=SpotPattern(true,true,3,&Early),One=SpotPattern(true,true,1),Nine=SpotPattern(true,true,9,&Early9);
  const int32 NotOwned=SpotPattern(false,true,3),Away=SpotPattern(true,false,3);
  FSignalCount Torch;Torch.Reset(false);int32 TorchN=0;double T=0;
  for(int32 I=0;I<3;++I){TorchN+=Torch.Step(SignalLamp(true,false,false),T);T+=.4;TorchN+=Torch.Step(SignalLamp(false,false,false),T);T+=.4;}
  TorchN+=Torch.Step(false,T+SignalGap+.1);
  Check(bAim&&Three==3&&One==0&&Nine==SignalMax&&Early==0&&Early9==0&&NotOwned==0&&Away==0&&TorchN==Three,
   FString::Printf(TEXT("the truck spotlight's light signal: aimed within %.0f degrees and ahead (%d); three flashes a pattern of %d, one nothing (%d), nine counted as %d, none before the pause (%d); not shining %d, aimed away %d; the flashlight's three the same (%d)"),
    SpotAimDeg,bAim,Three,One,Nine,Early+Early9,NotOwned,Away,TorchN));
 }
 {
  // SPOTLIGHT-CE5-20261118 (review): a real truck lamp on a real cab (FS47DriveController on a flat test road), through SignalStep as
  // StepSignal runs it: F toggles count; the lamp lit again by itself (the engine stalled and restarted, the cab left and entered
  // again with it left on) is no flash; not owned, aimed away, or no lights there, nothing.
  struct FFlat:IS47DriveArea{virtual FS47Surface Surface(double,double) const override{return {ES47SurfaceKind::Gravel,1,30,.8};}} Area;
  FS47DriveController D(nullptr,&Area);D.Place(FVector::ZeroVector,0);D.bEngine=true;
  FS47TruckLamp::FTestTruck Truck;Truck.Cab=&D;Truck.bKit=true;Truck.bDriving=true;
  const FVector Lights=D.Pos+FVector(8,26,-60);
  struct FRun
  {
   FS47TruckLamp Lamp{nullptr};FSignalCount C;double T=0;int32 Got=0,Early=0;FVector At;bool bLights=true;
   void Frames(int32 N){for(int32 I=0;I<N;++I){Early+=SignalStep(C,false,&Lamp,At,bLights,T);T+=.1;}}
   int32 End(){T+=SignalGap+.2;Got=Early+SignalStep(C,false,&Lamp,At,bLights,T);return Got;}
  };
  const auto Start=[&](FRun& R){R.Lamp.TestTruck=&Truck;R.At=Lights;R.C.Reset(false);};
  // three F flashes from the cab
  FRun A;Start(A);
  const bool bLit=A.Lamp.Toggle()&&A.Lamp.Shining()&&A.Lamp.Aims(Lights);A.Frames(3);A.Lamp.Toggle();A.Frames(3);
  for(int32 I=0;I<2;++I){A.Lamp.Toggle();A.Frames(3);A.Lamp.Toggle();A.Frames(3);}
  const int32 Early3=A.Early,Three=A.End();
  // two F flashes, with a stall and a cab re-entry in the first one: still two
  FRun B;Start(B);
  B.Lamp.Toggle();B.Frames(3);
  D.bEngine=false;B.Frames(1);const bool bDark=!B.Lamp.Shining();D.bEngine=true;B.Frames(1);
  Truck.bDriving=false;B.Frames(1);const bool bOut=!B.Lamp.Shining();Truck.bDriving=true;B.Frames(1);
  B.Lamp.Toggle();B.Frames(3);B.Lamp.Toggle();B.Frames(3);B.Lamp.Toggle();B.Frames(3);
  const int32 Two=B.End();
  // swung onto the lights with it already on: no flash either; then two F flashes are two
  FRun S;Start(S);D.Place(FVector::ZeroVector,UE_DOUBLE_PI);S.Lamp.Toggle();S.Frames(3);
  const bool bAway=S.Lamp.Shining()&&!S.Lamp.Aims(Lights);
  D.Place(FVector::ZeroVector,0);S.Frames(3);
  for(int32 I=0;I<2;++I){S.Lamp.Toggle();S.Frames(3);S.Lamp.Toggle();S.Frames(3);}
  S.Lamp.Toggle();S.Frames(3);
  const int32 Swung=S.End();
  // aimed away the whole time
  FRun W;Start(W);D.Place(FVector::ZeroVector,UE_DOUBLE_PI);
  for(int32 I=0;I<3;++I){W.Lamp.Toggle();W.Frames(3);W.Lamp.Toggle();W.Frames(3);}
  const int32 Away=W.End();D.Place(FVector::ZeroVector,0);
  // no lights there
  FRun L;Start(L);L.bLights=false;
  for(int32 I=0;I<3;++I){L.Lamp.Toggle();L.Frames(3);L.Lamp.Toggle();L.Frames(3);}
  const int32 NoLights=L.End();
  // not owned: F does nothing and nothing counts
  Truck.bKit=false;FRun K;Start(K);bool bToggled=false;
  for(int32 I=0;I<3;++I){bToggled|=K.Lamp.Toggle();K.Frames(3);bToggled|=K.Lamp.Toggle();K.Frames(3);}
  const int32 NotOwned=K.End();Truck.bKit=true;
  Check(bLit&&Early3==0&&Three==3&&bDark&&bOut&&Two==2&&bAway&&Swung==2&&Away==0&&NoLights==0&&!bToggled&&NotOwned==0,
   FString::Printf(TEXT("the truck spotlight through the light signal's step on a test cab: three F flashes %d (none early: %d); a stall and a cab re-entry with it left on are no flash (two F flashes count %d); swung onto the lights already lit no flash (%d); aimed away %d, no lights %d, not owned %d"),
    Three,Early3==0,Two,Swung,Away,NoLights,NotOwned));
 }
 // HEADLIGHT-BLINK-20261122: the headlights blinked from the cab (FS47Truck::Blink, F without the spotlight) through the same step: each
 // aimed blink is one flash; the count met on getting in, blinks aimed away, made with no lights there, or a truck left and taken
 // again count nothing; and only a lit pair on a running engine, nothing holding the truck, blinks at all (FS47Truck::BlinkMay)
 {
  const FVector At(0,40,-60);
  struct FHeads{FSignalCount C;double T=0;int32 Got=0;
   void Frames(int32 N,const FHeadBlink& H,bool bLights=true){for(int32 I=0;I<N;++I){Got+=SignalStep(C,false,nullptr,FVector(0,40,-60),bLights,T,H);T+=.1;}}
   int32 End(const FHeadBlink& H){T+=SignalGap+.2;Got+=SignalStep(C,false,nullptr,FVector(0,40,-60),true,T,H);return Got;}};
  const auto Aimed=[](int32 N){FHeadBlink H;H.Blinks=N;H.bAims=true;return H;};
  // getting in with 7 blinks behind it, then three aimed blinks: three
  FHeads A;A.Frames(3,Aimed(7));for(int32 I=8;I<=10;++I)A.Frames(5,Aimed(I));
  const int32 Three=A.End(Aimed(10));
  // the same three pointed away: none
  FHeads W;FHeadBlink Off=Aimed(0);Off.bAims=false;W.Frames(2,Off);for(int32 I=1;I<=3;++I){Off.Blinks=I;W.Frames(5,Off);}
  const int32 Away=W.End(Off);
  // three blinks with no lights there, then the lights: still none
  FHeads L;L.Frames(2,Aimed(0),false);for(int32 I=1;I<=3;++I)L.Frames(5,Aimed(I),false);L.Frames(3,Aimed(3));
  const int32 NoLights=L.End(Aimed(3));
  // out of the truck (nobody driving) and into another copy with more on it: nothing; then two blinks: two
  FHeads O;O.Frames(2,Aimed(2));O.Frames(3,FHeadBlink());O.Frames(3,Aimed(5));O.Frames(5,Aimed(6));O.Frames(5,Aimed(7));
  const int32 Two=O.End(Aimed(7));
  const bool bGates=FS47Truck::BlinkMay(true,true,1.,true,true,false,false)&&!FS47Truck::BlinkMay(false,true,1.,true,true,false,false)
   &&!FS47Truck::BlinkMay(true,false,1.,true,true,false,false)&&!FS47Truck::BlinkMay(true,true,.3,true,true,false,false)
   &&!FS47Truck::BlinkMay(true,true,1.,false,true,false,false)&&!FS47Truck::BlinkMay(true,true,1.,true,false,false,false)
   &&!FS47Truck::BlinkMay(true,true,1.,true,true,true,false)&&!FS47Truck::BlinkMay(true,true,1.,true,true,false,true);
  Check(Three==3&&Away==0&&NoLights==0&&Two==2&&bGates&&FS47Truck::BlinkDark>.2&&FS47Truck::BlinkDark<.5&&!At.IsZero(),
   FString::Printf(TEXT("the headlights blinked from the cab through the light signal's step: three aimed blinks %d (the count met on getting in not counted), aimed away %d, no lights %d, out and into another copy then two %d; only a lit pair (half or more) on a running engine with nothing holding it blinks: %s; dark %.1f s"),
    Three,Away,NoLights,Two,bGates?TEXT("yes"):TEXT("no"),FS47Truck::BlinkDark));
 }
 // The gates by themselves.
 Check(!TakingMay(1,4,25.)&&TakingMay(1,S47WeekCurve::TakeFrom(LateNight),22.)&&(!S47WeekCurve::Gates()||!TakingMay(1,S47WeekCurve::CountyTakeFrom-1,23.))&&TakingMay(1,20,27.)&&!TakingMay(1,20,30.5)&&!LightTakes(1,4,25.,true)&&LightTakes(1,S47WeekCurve::TakeFrom(LateNight)+1,23.,true) // (WEEK-CURVE-20261122: with s47.loop.WeekCurveGates from night 8)
  &&!ReplyMay(4,23.,false)&&!ReplyMay(5,21.5,false)&&!ReplyMay(6,23.,true)&&ReplyMay(5,22.5,false)&&KindMay(EKind::CE1,1,20.)&&!KindMay(EKind::CE3,9,21.)&&!KindMay(EKind::None,9,23.),
  TEXT("CE-3, CE-4 and CE-5 only from night 5 and from 22:00; a provoked night opens the light's taking; once a night for an answer"));
 {
  // The shares, over many games: no taking night and no answer before night 5; taking nights rare, rising by the week; answers sometimes.
  int32 Early=0,TakeN=0,TakeW1=0,TakeW4=0,NW1=0,NW4=0,Ans=0,Lit=0,N=0,Walk=0,WalkOwn=0;
  for(int32 Seed=1;Seed<=400;++Seed)for(int32 Night=1;Night<=30;++Night)
  {
   if(Night<LateNight){Early+=TakingNight(Seed,Night)||AntennaAnswers(Seed,Night)||LightsAnswer(Seed,Night)||WalkieAnswers(Seed,Night);continue;}
   ++N;TakeN+=TakingNight(Seed,Night);Ans+=AntennaAnswers(Seed,Night);Lit+=LightsAnswer(Seed,Night);Walk+=WalkieAnswers(Seed,Night);
   WalkOwn+=WalkieAnswers(Seed,Night)!=AntennaAnswers(Seed,Night)||WalkieAnswers(Seed,Night)!=LightsAnswer(Seed,Night);
   if(S47NightTiers::WeekOf(Night)==1){++NW1;TakeW1+=TakingNight(Seed,Night);}
   if(S47NightTiers::WeekOf(Night)==4){++NW4;TakeW4+=TakingNight(Seed,Night);}
  }
  const float T=float(TakeN)/N,A=float(Ans)/N,L=float(Lit)/N,T1=float(TakeW1)/FMath::Max(1,NW1),T4=float(TakeW4)/FMath::Max(1,NW4);
  // Before 22:00: never on nights 1 to 4; on the share EarlyShare of taking nights (about one in five), and on no other night.
  int32 EarlyNights=0,EarlyOk=0,TakeNights=0,EarlyBad=0;
  for(int32 Seed=1;Seed<=400;++Seed)for(int32 Night=1;Night<=30;++Night)
  {
   bool bAny=false;for(double H=19.;H<22.;H+=.25)bAny|=TakingMay(Seed,Night,H);
   if(Night<S47WeekCurve::TakeFrom(LateNight)){EarlyBad+=bAny;for(double H=22.;H<30.;H+=.5)EarlyBad+=TakingMay(Seed,Night,H);continue;}
   if(bAny&&!TakingNight(Seed,Night))++EarlyBad;
   if(TakingNight(Seed,Night)){++TakeNights;EarlyOk+=bAny;}
   EarlyNights+=bAny;
  }
  const float E=float(EarlyOk)/FMath::Max(1,TakeNights),EAll=float(EarlyNights)/FMath::Max(1,N);
  Check(EarlyBad==0&&E>.1f&&E<.28f&&EAll<.15f,FString::Printf(TEXT("a taking before 22:00 is rare: on %.2f of taking nights (%.2f of all nights from night 5), never on nights 1 to 4 at any hour, never off a taking night (%d wrong)"),E,EAll,EarlyBad));
  const float Wk=float(Walk)/N;
  Check(Early==0&&T>.25f&&T<.6f&&T1<T4&&A>.3f&&A<.65f&&L>A&&Wk>.3f&&Wk<.65f&&WalkOwn>N/5,FString::Printf(TEXT("from night 5 a taking night %.2f of nights (week one %.2f, week four %.2f), the calibration line answers %.2f, the lights %.2f, channel 3 %.2f on its own draw; nothing before night 5"),T,T1,T4,A,L,Wk));
 }
 {
  // The planner's own draw (FS47Happenings::DrawPlain and DrawShapes, the embedded director rules) over 30 nights of 48 games: what each
  // night can be met as. CE-1 and CE-2 common, CE-3 later and rarer, CE-4 the rarest; nothing of CE-3 or CE-4 before night 5 or 22:00;
  // a calm night none of them.
  FS47Rhythm R(nullptr);R.UseEmbedded();
  int32 Nights=0,Late=0,Kinds[6]={0,0,0,0,0,0},LateKinds[6]={0,0,0,0,0,0},Bad=0,CalmBad=0;double Earliest=99;
  for(int32 Seed=1;Seed<=48;++Seed)for(int32 Night=1;Night<=30;++Night)
  {
   const FNight D=DrawNight(R,Seed,Night);++Nights;
   for(int32 K=1;K<=4;++K)Kinds[K]+=D.bKinds[K];
   if(Night>=LateNight){++Late;for(int32 K=1;K<=4;++K)LateKinds[K]+=D.bKinds[K];}
   if(D.EarliestLate>=0){Earliest=FMath::Min(Earliest,D.EarliestLate);Bad+=Night<LateNight||D.EarliestLate<LateHour;}
   if(Night<LateNight)Bad+=D.bKinds[3]||D.bKinds[4]||D.bKinds[5];
   if(D.bCalm)CalmBad+=D.bKinds[3]||D.bKinds[4];
  }
  const auto Share=[](int32 A,int32 B){return B>0?float(A)/B:0.f;};
  const float C1=Share(Kinds[1],Nights),C2=Share(Kinds[2],Nights),C3=Share(LateKinds[3],Late),C4=Share(LateKinds[4],Late);
  Check(Bad==0&&CalmBad==0&&C1>.15f&&C2>.3f&&C3>.03f&&C3<.8f&&C4>0.f&&C4<C3&&C4<C1&&C4<C2&&C3<C2,
   FString::Printf(TEXT("the planner's month (48 games, 30 nights): CE-1 %.2f, CE-2 %.2f of nights; from night 5 CE-3 %.2f, CE-4 %.2f; the earliest CE-3/CE-4 shape at %s; none before night 5 or 22:00 (%d wrong), none on a calm night (%d)"),
    C1,C2,C3,C4,Earliest<99?*FString::Printf(TEXT("%.2f h"),Earliest):TEXT("none"),Bad,CalmBad));
  // Week four's county slot at dark (19:30): a CE-3/CE-4 shape held to 22:00, and the build-up's hour (FirstAt, PlanTonight's LeadHour)
  // the earliest hour really planned, so that the dogs and the animals lead to something.
  int32 Planned=0,LeadBad=0;
  for(int32 Seed=1;Seed<=300;++Seed)
  {
   TMap<FString,double> P;double First=19.5;
   if(!FS47Happenings::DrawShapes(&R,Seed,24,26.,19.5,true,P,&First))continue;
   ++Planned;double Min=99;bool bEarlyShape=false;
   for(const auto& KV:P){Min=FMath::Min(Min,KV.Value);if((OfEvent(KV.Key)>=EKind::CE3||CanTake(KV.Key))&&KV.Value<LateHour)bEarlyShape=true;}
   const bool bOnlyLate=!P.Contains(TEXT("hitchhiker"))&&!P.Contains(TEXT("cb_echo"));
   LeadBad+=bEarlyShape||First!=Min||FMath::Min(26.,First)!=Min||(bOnlyLate&&First<LateHour);
  }
  Check(Planned>0&&LeadBad==0,FString::Printf(TEXT("a shape held to 22:00 moves the night's build-up with it: the leads point at the earliest shape really planned (%d nights, %d wrong)"),Planned,LeadBad));
 }
 return OK;
}
}

// ---------------------------------------------------------------- CE-5 in the session
namespace S47CloseEncounterPlay
{
 // The first try in a game: Dale's word against it (on the walkie when the player has it, else as a line on the screen).
 // False: nobody to say it on (the session shows it as a line instead).
 bool DaleOnce(US47Main* M)
 {
  if(!(M&&M->FieldRadio.IsValid()&&M->FieldRadio->Owned()))return false;
  // His own word, not a stranger's report: straight on his channel (Report would wrap it in relay_pre/relay_post).
  return M->FieldRadio->Message(TEXT("DALE: ")+FString(S47CloseEncounter::DaleWarn()));
 }
 FString DaleLine(){return FString(TEXT("Dale, on the walkie: \""))+S47CloseEncounter::DaleWarn()+TEXT("\"");}
 bool AnyTry(const TMap<FString,FString>& Findings)
 {
  for(const auto& KV:Findings)
   if(KV.Key.StartsWith(TEXT("reply_d"))||KV.Key.StartsWith(TEXT("reply_none_d"))||KV.Key.StartsWith(TEXT("lights_back_d"))||KV.Key.StartsWith(TEXT("lights_none_d"))
    ||KV.Key.StartsWith(TEXT("walkie_back_d"))||KV.Key.StartsWith(TEXT("walkie_none_d")))return true;
  return false;
 }
}
bool FS47FreeformSession::TriedReplyTonight() const
{
 using namespace S47CloseEncounter;
 const int32 N=NightOf(WorldClock);
 return HasFinding(ReplyKey(N))||HasFinding(ReplyNoneKey(N))||HasFinding(LightsKey(N))||HasFinding(LightsNoneKey(N))||HasFinding(WalkieKey(N))||HasFinding(WalkieNoneKey(N));
}
bool FS47FreeformSession::Provoked() const
{
 return TriedReplyTonight()||(Attention.IsValid()&&Attention->Score()>=FS47Attention::VisitLevel(NightOf(WorldClock))); // INTEG-FIX-20261201: above the raised floor, as the attention's own visit
}
FString FS47FreeformSession::ReplyWhy() const
{
 const FJob* J=CurrentJob();
 if(!J||!J->bAnomaly||!(J->bAudioReviewed||J->Stage>=EJobStage::Registered))return TEXT("Retain an unusual take first: only that can go back out.");
 FString Why;
 if(!S47CloseEncounter::ReplyMay(NightOf(WorldClock),FS47Happenings::NightHour(WorldClock),TriedReplyTonight(),&Why))return Why;
 return FString();
}
bool FS47FreeformSession::SendBackTake()
{
 using namespace S47CloseEncounter;
 const FString Why=ReplyWhy();
 if(!Why.IsEmpty()){Changed(Why);return false;}
 const int32 Night=NightOf(WorldClock);
 const bool bFirst=!S47CloseEncounterPlay::AnyTry(Findings);
 const FString At=FS47Happenings::PlaceClock(WorldClock);
 if(Attention.IsValid())Attention->Add(ReplyAttention,TEXT("a take sent back out to them"),FS47Attention::EKind::Lights);
 if(AntennaAnswers(JobSeed,Night))
 {
  SendBackClock=WorldClock; // WALKIE-CE5-20261118: channel 3 hears this answer again for a while (AnswerWalkie's Echo); a silence opens nothing
  RecordEvidence(ReplyKey(Night),FString::Printf(TEXT("At %s I sent the retained take back out on the calibration line, on the frequency it came in on. Four minutes later the receiver caught it again: the same ticks in the same spacing, only slower, as if copied out by hand. OPS logged it as a reply."),*At));
  const int32 Paid=EarnSide(FieldRecordPay+PayBonus(EKind::CE5),TEXT("field record"));
  Changed(FString::Printf(TEXT("Something answered on the calibration line. Logged at OPS%s."),Paid>0?*FString::Printf(TEXT(", $%d field allowance"),Paid):TEXT("; this week's field allowance is used up")));
 }
 else
 {
  RecordEvidence(ReplyNoneKey(Night),FString::Printf(TEXT("At %s I sent the retained take back out on the calibration line, on the frequency it came in on. I listened for ten minutes. Only the hiss came back."),*At));
  Changed(TEXT("Sent. Only the hiss came back."));
 }
 if(bFirst&&!S47CloseEncounterPlay::DaleOnce(M))Changed(S47CloseEncounterPlay::DaleLine());
 return true;
}
bool FS47FreeformSession::AnswerLights(int32 Flashes,const FString& Place,bool bSure)
{
 using namespace S47CloseEncounter;
 const int32 Night=NightOf(WorldClock);
 if(Flashes<SignalMin||!ReplyMay(Night,FS47Happenings::NightHour(WorldClock),TriedReplyTonight()))return false;
 const bool bFirst=!S47CloseEncounterPlay::AnyTry(Findings);
 const FString At=FS47Happenings::PlaceClock(WorldClock);
 const int32 N=FMath::Min(Flashes,SignalMax);
 if(Attention.IsValid())Attention->Add(ReplyAttention,TEXT("the lamp flashed at their lights"),FS47Attention::EKind::Lights);
 const bool bBack=bSure||LightsAnswer(JobSeed,Night);
 if(bBack)
 {
  RecordEvidence(LightsKey(Night),FString::Printf(TEXT("At %s, at %s, I flashed my lamp at the lights %s times. They went dark and bright %s times, the same count, and then burned on as before."),*At,*Place,S47CloseEncounter::Times(N),S47CloseEncounter::Times(N)));
  const int32 Paid=EarnSide(FieldRecordPay+PayBonus(EKind::CE5),TEXT("field record"));
  Changed(FString::Printf(TEXT("The lights flashed it back. %s"),Paid>0?*FString::Printf(TEXT("Field record, $%d."),Paid):TEXT("Field record; this week's allowance is used up.")));
 }
 else RecordEvidence(LightsNoneKey(Night),FString::Printf(TEXT("At %s, at %s, I flashed my lamp at the lights %s times. Nothing changed in them."),*At,*Place,S47CloseEncounter::Times(N)));
 if(bFirst&&!S47CloseEncounterPlay::DaleOnce(M))Changed(S47CloseEncounterPlay::DaleLine());
 return bBack;
}
bool FS47FreeformSession::WalkieListens(bool bLights) const
{
 // (SendBackClock is set only by a SEND BACK that was answered, and only tonight's answer counts)
 return bLights||(WorldClock>=SendBackClock&&WorldClock-SendBackClock<=S47CloseEncounter::SendBackWindow&&HasFinding(S47CloseEncounter::ReplyKey(NightOf(WorldClock))));
}
FS47FreeformSession::EWalkieBack FS47FreeformSession::AnswerWalkie(int32 Keys,const FString& Place,bool bLights)
{
 using namespace S47CloseEncounter;
 const int32 Night=NightOf(WorldClock);
 if(Keys<SignalMin)return EWalkieBack::NotNow; // one key is a call, not a pattern
 // After a SEND BACK the calibration line answered: the same answer on nobody's channel, nothing new kept.
 if(WalkieListens(false)&&HasFinding(ReplyKey(Night)))return EWalkieBack::Echo;
 if(!bLights||!ReplyMay(Night,FS47Happenings::NightHour(WorldClock),TriedReplyTonight()))return EWalkieBack::NotNow;
 const bool bFirst=!S47CloseEncounterPlay::AnyTry(Findings);
 const FString At=FS47Happenings::PlaceClock(WorldClock);
 const int32 N=FMath::Min(Keys,SignalMax);
 if(Attention.IsValid())Attention->Add(ReplyAttention,TEXT("the walkie keyed at their lights on channel 3"),FS47Attention::EKind::Lights);
 const bool bBack=WalkieAnswers(JobSeed,Night);
 if(bBack)
 {
  RecordEvidence(WalkieKey(Night),FString::Printf(TEXT("At %s, at %s, I keyed the walkie %s times on channel 3, nobody's. A carrier came up on it and clicked %s times in the same spacing, with something like a voice under the hiss, and dropped."),*At,*Place,S47CloseEncounter::Times(N),S47CloseEncounter::Times(N)));
  const int32 Paid=EarnSide(FieldRecordPay+PayBonus(EKind::CE5),TEXT("field record"));
  Changed(FString::Printf(TEXT("Something on channel 3 clicked it back. %s"),Paid>0?*FString::Printf(TEXT("Field record, $%d."),Paid):TEXT("Field record; this week's allowance is used up.")));
 }
 else RecordEvidence(WalkieNoneKey(Night),FString::Printf(TEXT("At %s, at %s, I keyed the walkie %s times on channel 3, nobody's. Only the squelch came back."),*At,*Place,S47CloseEncounter::Times(N)));
 if(bFirst&&!S47CloseEncounterPlay::DaleOnce(M))Changed(S47CloseEncounterPlay::DaleLine());
 return bBack?EWalkieBack::Answer:EWalkieBack::Silence;
}
bool FS47FreeformSession::CloseEncounterSelfTest(TArray<FString>& Lines)
{
 using namespace S47CloseEncounter;
 bool OK=true;const auto Check=[&](bool B,const FString& Why){OK&=B;Lines.Add(FString::Printf(TEXT("%s freeform close encounters: %s"),B?TEXT("PASS"):TEXT("FAIL"),*Why));};
 const auto At=[](int32 Night,double ClockHour){return (Night-1)*86400.+8*3600.+(ClockHour<8?ClockHour+24-8:ClockHour-8)*3600.;};
 {
  // Night 4, 23:30: refused, nothing kept. Night 6, 23:30: once, an answer or a silence as the seed has it, their attention up,
  // the night provoked; a second try that night refused; the record a CE-5 field record only when it answered.
  FS47FreeformSession S(nullptr);S.Begin(nullptr);S.Tutorial=0;S.TestLiveRules();
  S.WorldClock=At(4,23.5);S.DayNumber=4;
  const bool bEarly=!S.AnswerLights(3,TEXT("the dishes"))&&!S.TriedReplyTonight()&&!S.HasFinding(LightsKey(4))&&!S.HasFinding(LightsNoneKey(4));
  S.WorldClock=At(6,23.5);S.DayNumber=6;S.SideWeek=1;S.SidePaid=0;
  const int32 Cash0=S.Budget();const double Att0=S.Attention.IsValid()?S.Attention->Score():0;
  const bool bOne=!S.AnswerLights(1,TEXT("the dishes"))&&!S.TriedReplyTonight(); // one flash is a lamp switched on, not a signal
  const bool bBack=S.AnswerLights(3,TEXT("the dishes"));
  const bool bAsSeed=bBack==LightsAnswer(S.Seed(),6)&&(bBack?S.HasFinding(LightsKey(6))&&FieldRecordKey(LightsKey(6))&&S.Budget()==Cash0+FieldRecordPay+PayBonus(EKind::CE5)
   :S.HasFinding(LightsNoneKey(6))&&!FieldRecordKey(LightsNoneKey(6))&&S.Budget()==Cash0);
  const bool bAtt=!S.Attention.IsValid()||S.Attention->Score()>=FMath::Min(FS47Attention::Top,Att0+ReplyAttention)-.01;
  const bool bOnce=S.TriedReplyTonight()&&S.Provoked()&&!S.AnswerLights(4,TEXT("the dishes"))&&!S.ReplyWhy().IsEmpty();
  Check(bEarly&&bOne&&bAsSeed&&bAtt&&bOnce&&OfRecord(LightsKey(6))==EKind::CE5,
   FString::Printf(TEXT("the light signal: refused on night 4; on night 6 at 23:30 one flash is nothing, three are a signal, %s as the seed has it, paid once only when answered, their attention up, the night provoked, once a night"),bBack?TEXT("flashed back"):TEXT("unanswered")));
  S.Stop();
 }
 {
  // WALKIE-CE5-20261118 (Tom: «Kanal 3: 5. grad også svarer»): the walkie keyed on channel 3 at their lights. Refused on night 4; on
  // night 6 at 23:30 nothing without the lights, one key is a call, three keys a pattern: an answer or a silence as its own seed has
  // it, paid once only when answered, their attention up, the night provoked and used: a fourth try and the lamp both refused.
  using EB=EWalkieBack;
  FS47FreeformSession S(nullptr);S.Begin(nullptr);S.Tutorial=0;S.TestLiveRules();
  S.WorldClock=At(4,23.5);S.DayNumber=4;
  const bool bEarly=S.AnswerWalkie(3,TEXT("the dishes"),true)==EB::NotNow&&!S.TriedReplyTonight();
  S.WorldClock=At(6,23.5);S.DayNumber=6;S.SideWeek=1;S.SidePaid=0;
  const int32 Cash0=S.Budget();const double Att0=S.Attention.IsValid()?S.Attention->Score():0;
  const bool bNoLights=!S.WalkieListens(false)&&S.WalkieListens(true)&&S.AnswerWalkie(3,TEXT("the dishes"),false)==EB::NotNow&&!S.TriedReplyTonight();
  const bool bOne=S.AnswerWalkie(1,TEXT("the dishes"),true)==EB::NotNow&&!S.TriedReplyTonight();
  const EB Back=S.AnswerWalkie(3,TEXT("the dishes"),true);
  const bool bBack=Back==EB::Answer;
  const bool bAsSeed=(Back==EB::Answer||Back==EB::Silence)&&bBack==WalkieAnswers(S.Seed(),6)&&(bBack?S.HasFinding(WalkieKey(6))&&FieldRecordKey(WalkieKey(6))&&S.Budget()==Cash0+FieldRecordPay+PayBonus(EKind::CE5)
   :S.HasFinding(WalkieNoneKey(6))&&!FieldRecordKey(WalkieNoneKey(6))&&S.Budget()==Cash0);
  const bool bAtt=!S.Attention.IsValid()||S.Attention->Score()>=FMath::Min(FS47Attention::Top,Att0+ReplyAttention)-.01;
  const bool bOnce=S.TriedReplyTonight()&&S.Provoked()&&S.AnswerWalkie(4,TEXT("the dishes"),true)==EB::NotNow&&!S.AnswerLights(3,TEXT("the dishes"))&&S.Budget()==(bBack?Cash0+FieldRecordPay+PayBonus(EKind::CE5):Cash0);
  // The light signal first uses the night for the walkie too.
  S.WorldClock=At(8,23.5);S.DayNumber=8;
  S.AnswerLights(3,TEXT("the dishes"));
  const bool bShared=S.TriedReplyTonight()&&S.AnswerWalkie(3,TEXT("the dishes"),true)==EB::NotNow&&!S.HasFinding(WalkieKey(8))&&!S.HasFinding(WalkieNoneKey(8));
  // After a SEND BACK the calibration line answered: channel 3 hears it again for SendBackWindow, nothing new kept; after a silent
  // one, or past the window, only the set's ordinary reply.
  S.WorldClock=At(9,23.);S.DayNumber=9;
  S.RecordEvidence(ReplyKey(9),TEXT("(self-test: the calibration line answered)"));S.SendBackClock=S.WorldClock;S.WorldClock+=120;
  const int32 Cash9=S.Budget();
  const bool bEcho=S.WalkieListens(false)&&S.AnswerWalkie(3,FString(),false)==EB::Echo&&S.Budget()==Cash9&&!S.HasFinding(WalkieKey(9))&&!S.HasFinding(WalkieNoneKey(9));
  S.WorldClock=S.SendBackClock+SendBackWindow+60;
  const bool bWindow=!S.WalkieListens(false)&&S.AnswerWalkie(3,FString(),false)==EB::NotNow;
  S.WorldClock=At(10,23.);S.DayNumber=10;
  S.RecordEvidence(ReplyNoneKey(10),TEXT("(self-test: only the hiss)"));S.SendBackClock=S.WorldClock;S.WorldClock+=60;
  const bool bSilentSend=!S.WalkieListens(false)&&S.AnswerWalkie(3,FString(),false)==EB::NotNow&&!S.HasFinding(WalkieKey(10));
  Check(bEarly&&bNoLights&&bOne&&bAsSeed&&bAtt&&bOnce&&bShared&&bEcho&&bWindow&&bSilentSend&&OfRecord(WalkieKey(6))==EKind::CE5&&OfRecord(WalkieNoneKey(6))==EKind::None,
   FString::Printf(TEXT("channel 3: refused on night 4 (%d); on night 6 nothing without their lights (%d), one key a call (%d), three a pattern %s as its seed has it (%d), attention up (%d), once a night (%d); the lamp's try uses it too (%d); a SEND BACK's answer heard again on 3 for %.0f min, nothing new kept (%d), not after (%d), a silent one opens no window (%d)"),
    bEarly,bNoLights,bOne,bBack?TEXT("clicked back"):TEXT("unanswered"),bAsSeed,bAtt,bOnce,bShared,SendBackWindow/60.,bEcho,bWindow,bSilentSend));
  S.Stop();
 }
 {
  // SPOTLIGHT-CE5-20261118: a pattern flashed with the truck spotlight goes through the light signal's gates (AnswerLights), tonight's
  // one try: refused on night 4 and before 22:00; on night 6 at 23:30 once, as the lights' seed has it, attention up; then the night
  // is used for a second spotlight pattern and for channel 3 alike. Not owned or aimed away there is no pattern to ask with.
  FS47FreeformSession S(nullptr);S.Begin(nullptr);S.Tutorial=0;S.TestLiveRules();
  const int32 N=S47CloseEncounter::SpotPattern(true,true,3);
  S.WorldClock=At(4,23.5);S.DayNumber=4;
  const bool bEarly=N==3&&!S.AnswerLights(N,TEXT("the dishes"))&&!S.TriedReplyTonight();
  S.WorldClock=At(6,21.);S.DayNumber=6;S.SideWeek=1;S.SidePaid=0;
  const bool bEvening=!S.AnswerLights(N,TEXT("the dishes"))&&!S.TriedReplyTonight();
  S.WorldClock=At(6,23.5);
  const int32 Cash0=S.Budget();const double Att0=S.Attention.IsValid()?S.Attention->Score():0;
  const bool bBack=S.AnswerLights(N,TEXT("the dishes"));
  const bool bAsSeed=S.TriedReplyTonight()&&bBack==LightsAnswer(S.Seed(),6)&&(bBack?S.HasFinding(LightsKey(6))&&S.Budget()==Cash0+FieldRecordPay+PayBonus(EKind::CE5):S.HasFinding(LightsNoneKey(6))&&S.Budget()==Cash0);
  const bool bAtt=!S.Attention.IsValid()||S.Attention->Score()>=FMath::Min(FS47Attention::Top,Att0+ReplyAttention)-.01;
  const int32 Cash1=S.Budget();
  const bool bOnce=!S.AnswerLights(S47CloseEncounter::SpotPattern(true,true,4),TEXT("the dishes"))&&S.AnswerWalkie(3,TEXT("the dishes"),true)==EWalkieBack::NotNow&&S.Budget()==Cash1;
  const bool bNone=S47CloseEncounter::SpotPattern(false,true,3)==0&&S47CloseEncounter::SpotPattern(true,false,3)==0;
  Check(bEarly&&bEvening&&bAsSeed&&bAtt&&bOnce&&bNone,FString::Printf(TEXT("the truck spotlight's pattern asks the light signal's gates: refused on night 4 (%d) and at 21:00 (%d); on night 6 at 23:30 %s as the seed has it (%d), attention up (%d), once a night with channel 3 (%d); nothing to ask with unowned or aimed away (%d)"),
   bEarly,bEvening,bBack?TEXT("flashed back"):TEXT("unanswered"),bAsSeed,bAtt,bOnce,bNone));
  S.Stop();
 }
 {
  // SEND BACK on the reel deck: nothing without a retained unusual take; with one, the antenna's answer as the seed has it.
  FS47FreeformSession S(nullptr);S.Begin(nullptr);S.Tutorial=0;S.TestLiveRules();
  S.WorldClock=At(7,22.25);S.DayNumber=7;
  const bool bNoTake=!S.ReplyWhy().IsEmpty()&&!S.SendBackTake()&&!S.TriedReplyTonight();
  Check(bNoTake,TEXT("SEND BACK waits for a retained unusual take, and keeps nothing when refused"));
  S.Stop();
 }
 {
  // Every way into a taking asks the one gate (FS47Taken::Gate): on night 4 at 23:30 Begin, BeginOver and TakeNow are each refused by
  // it; a forced (F10) start is not. On night 6 at 23:30 the gate lets each through (they stop later, on the missing world).
  FS47FreeformSession S(nullptr);S.Begin(nullptr);S.Tutorial=0;S.TestLiveRules();
  FS47Taken Tk(nullptr);Tk.GateSession=&S;
  S.WorldClock=At(4,23.5);S.DayNumber=4;
  Tk.Begin(ES47Taker::Roswell,TEXT("a test"));Tk.BeginOver(ES47Taker::Roswell,TEXT("a test"),FVector::ZeroVector);Tk.TakeNow(ES47Taker::Tall,TEXT("a test"));
  const bool bEarly=Tk.GateAsked==3&&Tk.GateRefused==3;
  Tk.BeginOver(ES47Taker::Roswell,TEXT("a test"),FVector::ZeroVector,true);Tk.TakeNow(ES47Taker::Tall,TEXT("a test"),true);
  const bool bForced=Tk.GateAsked==5&&Tk.GateRefused==3;
  // WEEK-CURVE-20261122: with s47.loop.WeekCurveGates a test's session (no world: under a roof, as far as it knows) opens from night 15.
  const int32 OpenN=S47WeekCurve::Gates()?S47WeekCurve::RoofTakeFrom+1:6;
  S.WorldClock=At(OpenN,23.5);S.DayNumber=OpenN;
  Tk.Begin(ES47Taker::Roswell,TEXT("a test"));Tk.BeginOver(ES47Taker::Roswell,TEXT("a test"),FVector::ZeroVector);Tk.TakeNow(ES47Taker::Tall,TEXT("a test"));
  const bool bLate=Tk.GateAsked==8&&Tk.GateRefused==3;
  // At 20:00 on that night only an early taking night's gate opens.
  S.WorldClock=At(OpenN,20.);
  Tk.Begin(ES47Taker::Roswell,TEXT("a test"));
  const bool bEvening=(Tk.GateRefused==3)==TakingMay(S.Seed(),OpenN,20.);
  Check(bEarly&&bForced&&bLate&&bEvening,FString::Printf(TEXT("every taking path (Begin, BeginOver, TakeNow) asks the one gate: refused on night 4, open on night 6 at 23:30, at 20:00 only on an early taking night; F10's forced start passes (asked %d, refused %d)"),Tk.GateAsked,Tk.GateRefused));
  // WEEKCASE-E-20261127: night 5 at 23:30. A generic taking is refused by the night-8 gate (gates on); the week case's own passes with
  // s47.loop.WeekCaseEarlyTake 1 and is refused with 0; night 4 stays shut for it.
  {
   IConsoleVariable* CV=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.loop.WeekCaseEarlyTake"));const int32 WasCv=CV?CV->GetInt():1;
   S.WorldClock=At(LateNight,23.5);S.DayNumber=LateNight;
   const auto Ask=[&](bool bCaseOn){Tk.GateCaseOverride=bCaseOn;const int32 R=Tk.GateRefused;Tk.Begin(ES47Taker::Roswell,TEXT("a test"));return Tk.GateRefused==R;}; // true: let through
   const bool bGatesOn=S47WeekCurve::Gates();
   if(CV)CV->Set(TEXT("1"),ECVF_SetByCode);
   const bool bGeneric=Ask(false)==!bGatesOn;
   const bool bCaseYes=Ask(true);
   if(CV)CV->Set(TEXT("0"),ECVF_SetByCode);
   const bool bGenericOff=Ask(false)==!bGatesOn;
   const bool bCaseOff=Ask(true)==!bGatesOn;
   if(CV)CV->Set(TEXT("1"),ECVF_SetByCode);
   S.WorldClock=At(LateNight-1,23.5);S.DayNumber=LateNight-1;
   const bool bBefore=!Ask(true);
   if(CV)CV->Set(*FString::FromInt(WasCv),ECVF_SetByCode);
   Tk.GateCaseOverride.Reset();
   // At the shed (the door's own spot) passes, elsewhere (three reaches away, the SARO fence, the road) does not: CaseTakeHere's place test.
   const FVector Door=FS47WeekCase::ShedDoor();
   const bool bSite=FS47WeekCase::WithinSite(Door)&&FS47WeekCase::WithinSite(Door+FVector(FS47WeekCase::FarmReach*.5,0,0))
    &&!FS47WeekCase::WithinSite(Door+FVector(FS47WeekCase::FarmReach*3.,0,0))&&!FS47WeekCase::WithinSite(Door+FVector(0,0,FS47WeekCase::FarmReach*3.));
   Check(bSite,TEXT("the week case's place: at the shed's door is the case's site, three reaches away is elsewhere (the case's taking passes the gate only there)"));
   Check(bGeneric&&bCaseYes&&bGenericOff&&bCaseOff&&bBefore,FString::Printf(TEXT("the week case's own taking passes the night-8 gate on night 5 with s47.loop.WeekCaseEarlyTake 1; a generic one, and both with 0, do not (gates %d: generic %d, case %d, off %d/%d, night 4 shut %d)"),bGatesOn,bGeneric,bCaseYes,bGenericOff,bCaseOff,bBefore));
  }
  Tk.GateSession=nullptr;S.Stop();
 }
 {
  // CE-5 pays once: the answer is the paid record, and a photograph of it is not a second claim (no subject to show for it at OPS).
  const FVector2D Mid(.5,.5);const TArray<TPair<FString,FVector2D>> Lander={{NightReadTarget,Mid},{FString(NightTarget)+TEXT("lander"),Mid}};
  Check(!NightSubjectShown(LightsKey(6),Lander)&&!NightSubjectShown(ReplyKey(6),Lander)&&NightSubjectShown(TEXT("dish_lights_d6"),Lander),
   TEXT("an answer to the player's signal is paid once, as its record: a photograph of the lights pays for the lights' own record, never the answer again"));
 }
 return OK;
}
