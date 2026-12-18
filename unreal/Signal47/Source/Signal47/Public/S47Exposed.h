#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"

// SCEN-CE5-20261121 (ALIEN_SCENARIOS_20261121, scenario H «Lys som teller»; DECISIONS, Tom 21 November: «Når spilleren svarer lysene
// med lykta (H), blir natta mer utsatt; ingen bortføring direkte», and at 07:xx: «må ha litt mer skummelt, noe som faktisk synes og gir
// uhygge»). Two pure parts; the world's part is S47ExposedPlay.cpp, the game test S47ExposedTest.cpp.
//
// FS47Ce5Lights: the one who shines (Cosmic, the prop glimpse_cosmic, which the camera claims as strange.cosmic) at the playa east of the
// Baca lease (or Saucer Rock, or the array), weeks three and four, nights 15 to 30, from ten at night, on the seed's nights. It stands in
// its own light with three small lights over it that count: the receiver's pips in groups (2, 3, 5) while it stands. Its phases:
//   1 forewarning  the pips in groups on the walkie and the radio near the place
//   2 the one      it stands in its own light, the first time FirstStandM from the player (at the place when the player is farther)
//   3 the answer   the flashlight switched on and off 2 to 6 times while it is seen (S47CloseEncounter's FSignalCount): its lights go
//                  dark and bright the same count, and it takes one step nearer (StepM, never within MinM). The first answer is the
//                  night's CE-5 (FS47FreeformSession::AnswerLights, sure: it always answers), paid once, and the night becomes exposed
//                  (FS47Exposed, below). Nobody is taken by it.
//   4 the rest     photographed and not answered, it blinks out after StareSeconds seen (the claim is the camera's); come at, it is
//                  gone before NearM; the field recorder running while it stands is TAPE; leave it and its light goes out behind you.
// Records: ce5_seen_d<N> (Shining SHAPE), ce5_tape_d<N> (Shining TAPE), ce5_out_d<N>. s47.scen.CE5 (1): 0 turns it off.
//
// FS47Exposed: the exposed night (s47.scen.Exposed, 1; saved "exposed"). Started by the answer; until 06:00 of that night:
//   attention  at least AttentionFloor for the night's kind and the one number, and it does not fall (FS47Attention::Hold)
//   in play    the figures' night draw x DrawBoost and their wait x WaitScale (S47AlienInPlay::FGate::bExposed); the rhythm's rest
//              after a meeting x RestScale (FS47Rhythm::Ended)
//   unchanged  near contact before 22, the night's one dangerous meeting (two from night 22), no taking before night 5
//              (FS47Taken::Gate), the star sky; photographs are hot frames as before (attention over the warning)
//   signs      the dishes turn one by one to the player, the radio and the walkie beep the pattern, Dale on the walkie, NOW's row
//              EXPOSED / until dawn, the notebook's page (exposed_d<N>), the morning sheet's lines (FS47NightLog::Note)
// and the dread ladder, each step seen, each at most once and in order, each in its window (From, Until; a step that can no longer
// come is skipped: asleep through it, only the morning's traces are left):
//   1 echo     right after: a light inside the dark control room blinks the pattern back (away from SARO: the truck's cab lamp)
//   2 lights   ~22-23: the truck's headlights switch on by themselves and blink the pattern; cattle stand in a ring round the player
//   3 beam     ~23-00: a tall figure at the edge of the lamp's beam, gone when the lamp swings onto it, nearer the next time
//   4 prints   ~00-01: fresh prints come in the dust round the player standing, circling (indoors: a knock in the pattern)
//   5 roof     ~01-02: a figure on the control room's roof against the stars, gone when lit (away: on the truck's cab)
//   6 peak     ~02-04: something tall 15-25 m off in the lamp turns its head to the player; the night's one dangerous meeting
//              (only while the night has one left: FS47Rhythm's limit), its taking only through FS47Taken::Gate
//   7 morning  06:00 to noon: prints round the truck and a ring in the dust where the player stood
class SIGNAL47_API FS47Ce5Lights
{
public:
 static constexpr int32 FirstNight=15,LastNight=30;
 static constexpr double FromHour=22.,UntilHour=29.5;
 static constexpr float NightShare=.35f;
 static constexpr double AppearM=380,FirstStandM=40,StepM=8,MinM=16,SeenM=260,NearM=8,LeaveM=650;
 static constexpr double StareSeconds=25,UnseenSeconds=240,ComeBackSeconds=30,PipEvery=14,TapeSeconds=3;
 static const TCHAR* const Places[3];
 static bool Enabled(); // s47.scen.CE5
 static FString PlaceFor(int32 Seed);
 static bool NightOpen(int32 Night){return Night>=FirstNight&&Night<=LastNight;}
 static bool HourOpen(double NightHour){return NightHour>=FromHour&&NightHour<UntilHour;}
 static bool ItsNight(int32 Seed,int32 Night); // the seed's NightShare of 15 to 30, always one of 15 to 17
 static double StandoffFor(int32 Answers);    // FirstStandM, one StepM nearer an answer, never within MinM
 // SCEN-SNEAK-20261201 (s47.scen.Sneak): come at crouched with the lamp off (FIn::SeenK), it is gone only nearer (NearM by the share:
 // about 5 m, not 8), a closer frame; a share of 1 (standing, lit, the rule off): NearM to the bit.
 static double NearFor(double SeenK);
 enum class EPhase : uint8 { Off, Waiting, Shining, Gone, Done };
 enum class EGone : uint8 { None, Stared, Approached, Left, Unseen, Ground };
 static const TCHAR* PhaseName(EPhase P);
 static const TCHAR* GoneName(EGone G);
 struct FIn
 {
  int32 Seed=0,Night=0;double Hour=0;
  bool bLive=false,bForced=false;
  double PlaceM=1e9,FigureM=1e9;
  bool bOutside=false,bGroundFree=true,bSeen=false,bRecording=false;
  int32 Flashes=0; // a flashlight pattern that has just ended (S47CloseEncounter::FSignalCount), while it stands
  double SeenK=1;  // SCEN-SNEAK-20261201: how plainly it makes out the body on foot (S47Sneak::ScenSeen; 1 standing, lit, in the cab, or s47.scen.Sneak 0)
 };
 struct FOut
 {
  bool bAppear=false,bSeenNow=false;
  int32 Answer=0;bool bFirstAnswer=false; // the pattern answered (its lights blink it back), and whether it is tonight's first
  EGone Gone=EGone::None;
  bool bPip=false,bTape=false;
 };
 FOut Step(double Dt,const FIn& In);
 EPhase Phase() const{return P;}
 bool Up() const{return bUp;}
 int32 Answers() const{return AnswersTonight;}
 int32 AnsweredNight() const{return AnswerNight;}
 int32 Seen() const{return SeenCount;}
 S47J::FObj Save() const;
 void Load(const S47J::FObj& O);
 void Reset(){*this=FS47Ce5Lights();}
 static FString PlaceWords(const FString& PlaceId);
 static FString SeenRecord(const FString& PlaceId,const FString& Clock,double Metres);
 static FString TapeRecord(const FString& Clock);
 static FString OutRecord(const FString& Clock,EGone Why);
 static bool SelfTest(TArray<FString>& Lines);
private:
 EPhase P=EPhase::Off;
 int32 StepNight=0,AnswersTonight=0,AnswerNight=0,SeenCount=0,TapedNight=0;
 double UpFor=0,SeenFor=0,UnseenFor=0,Cool=0,PipT=0,TapeFor=0;
 bool bUp=false,bSeenTonight=false;
 void Down(FOut& O,EGone Why);
};

class SIGNAL47_API FS47Exposed
{
public:
 static constexpr double AttentionFloor=50,DrawBoost=1.5,WaitScale=.5,RestScale=.5;
 static constexpr double EndHour=30.;      // 06:00 on the night's clock (FS47Happenings::NightHour)
 static constexpr double GapMinutes=12.;   // between two steps of the ladder, on the night's clock
 static constexpr int32 Steps=7;
 static constexpr int32 PeakFromNight=5;   // the peak's danger: never before night 5, as every danger
 static bool Enabled(); // s47.scen.Exposed
 static const TCHAR* StepName(int32 Step);
 static double FromHour(int32 Step);  // the step's own first hour (1: at once)
 static double UntilHour(int32 Step); // its own last hour (a late answer pushes it on: Window)
 // The window step S has now: from its own hour or GapMinutes after the last step, until its own last hour or a while after it
 // opened, whichever is later. Steps 1 to 6 end at 06:00 whatever.
 void Window(int32 S,double& From,double& Until) const;
 // A new exposed night: Night, the night hour of the answer, the pattern's count, the night's kind (FS47Attention::EKind as an int).
 void Start(int32 Night,double Hour,int32 Pattern,int32 Kind);
 bool On(int32 Night,double Hour) const{return Night>0&&Night==ExNight&&Hour<EndHour;}
 bool Tonight(int32 Night) const{return Night>0&&Night==ExNight;}
 // The step due now, 0 when none: in order, each once; one whose window has gone by is skipped first (Skipped).
 int32 Due(int32 Night,double Hour);
 void Done(int32 S,double Hour);
 void Skip(int32 S);
 bool IsDone(int32 S) const{return S>=1&&S<=Steps&&(DoneMask&(1u<<S))!=0;}
 bool IsSkipped(int32 S) const{return S>=1&&S<=Steps&&(SkipMask&(1u<<S))!=0;}
 int32 DoneCount() const;
 // The peak may come: from PeakFromNight, while the night has its dangerous meeting left (Limit: FS47RhythmData::DangerLimit).
 static bool PeakMay(int32 Night,int32 DangerTonight,int32 Limit){return Night>=PeakFromNight&&(Limit<0||DangerTonight<Limit);}
 // The figures in play on an exposed night (S47AlienInPlay): the chance and the wait.
 static double Boosted(double Chance){return FMath::Clamp(Chance*DrawBoost,0.,1.);}
 int32 Night() const{return ExNight;}
 int32 Pattern() const{return FMath::Clamp(Pat,2,6);}
 int32 Kind() const{return KindI;}
 double StartedAt() const{return StartHour;}
 // Where the player stood when the prints came (road-local), for the morning's ring; and how the peak ended (0 none, 1 escaped,
 // 2 taken, 3 gone by itself, 4 it kept off: the night's danger was spent).
 bool bStood=false;double StoodX=0,StoodZ=0;
 int32 PeakEnd=0;
 // The morning's traces seen (the record kept once).
 bool bMorningSeen=false;
 S47J::FObj Save() const;
 void Load(const S47J::FObj& O);
 void Reset(){*this=FS47Exposed();}
 // What the player keeps (no kind named, nothing explained).
 static FString PageText(const FString& Clock,const FString& Place,int32 Pattern);
 static FString StepLine(int32 Step,const FString& Clock,int32 Variant=0);
 static FString PeakLine(int32 End,const FString& Clock);
 static FString NowRow(){return TEXT("EXPOSED / until dawn. You answered them. Stay inside with the lights on, or keep the lamp up.");}
 static const TCHAR* DaleLine(){return TEXT("You signalled them? Get inside and stay there.");}
 static bool SelfTest(TArray<FString>& Lines);
private:
 int32 ExNight=0,Pat=3,KindI=4;
 double StartHour=0,LastAt=0;
 uint32 DoneMask=0,SkipMask=0;
};
