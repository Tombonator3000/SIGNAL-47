#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
#include "S47EarlyJN.h"

// The drawn parts and the world's timers of scenario N (S47HaulroadPlay.cpp), held by FS47Happenings.
struct FS47HaulWorld;

// SCEN-HAULROAD-20261122 (ALIEN_SCENARIOS_20261121, scenario N «Veien for lastebilene»; Tom 21 November: one scenario for each of them, the
// five Tripo figures after the month, with folders of their own). The low, bristly ones with the flat faces and the heavy forearms (Tom's
// Tripo figure "petare", the static glimpse S47Tripo5) on the highway south of Caliche, nights 36 to 46, from ten at night to three. Its
// three places are the doc's: the pull-off south of Caliche (road:pullout_south, the meeting), the plains south of town (land:far_south, the
// dark side they come out of) and the east wash (land:wash_east, where their prints lead: holes in the cut bank). A random visit on the
// frame of the cairn man's and the shadow man's (S47Cairn.h, S47ShadowMan.h), built of what is there: the CB and Dale's walkie
// (FS47Happenings::Tip), the truck's trouble (a stall that catches again), the jackrabbits (the rabbits prop), the CB's dead keying through
// the dash, the field recorder, the lamp and the headlights (FS47Happenings::SeenLit), the danger count of the night (FS47FreeformDirector),
// FS47Taken (the small ones' terms, 35 to 70 minutes, asked through its gate), the attention, the dossier and the map. What the player meets:
//   1 forewarning  from night 36, a trucker on nineteen in the evening («little hairy things on the road», once a game, Dale passes the gist
//                  on). On their nights in their hours, nearing the place: the CB keys by itself (short broken presses, no voice, louder
//                  as the truck comes on); the engine quits dead at speed and catches again (once); jackrabbits bolt off the shoulder all
//                  at once ahead (once).
//   2 the meeting  two or three of them on the shoulder, standing like children, their eyes shining back in the lights (eyeshine: two
//                  dots each, bright in a beam, faint out of it). The rule that is theirs: they feel movement. Anything moving near them
//                  (on foot or the truck) and they run low for the brush; kept still (StillSeconds), they come back out one by one, each
//                  time nearer (StepM). Going at one, they all run (the bolt, toward the wash: the prints).
//   3 choices      stay in the truck: safe; the boldest gets up on the hood, crouched at the glass with its eyes to the driver's (HoodSeconds,
//                  a thump and claws on the metal), and leaves prints on the hood. Out with the lamp: they run, but the boldest holds
//                  its ground a few seconds (BoldStays); the lamp on it close is its flat face (SHAPE), and where they stood the prints
//                  (GROUND). Follow the prints of the bolt: they go off together toward the east wash (GROUND and a bearing on the map),
//                  and at the wash the holes in the bank (GROUND, a pin). Stand still out there with the night's room for a danger: the
//                  boldest comes right up, takes hold of the trouser leg and lifts (the eye goes up and jerks, the player held a few
//                  seconds), then lets go: the night's dangerous meeting. Go for the boldest once it has come right up of itself
//                  (only then near enough; SCEN-N-FIX4-20261122: at one that did not come up, however near, it is a walk at them and
//                  they all run, as the doc's «rører spilleren seg mot én, løper alle»): it heaves
//                  the player up instead and drops him: no time lost, their attention +6, the night's dangerous meeting. Taken: only
//                  through FS47Taken::Gate (nights 22 on; this is 36 on), only when their attention is at the provoked level, the lift
//                  that does not let go: the small ones' terms, 35 to 70 minutes.
//   4 consequences the night records (haulroad_*_d<N>), the dossier's tags (SCEN-DOSSIER-JN-20261122: its own kind, the one on the haul
//                  road, as the camera's claim of "glimpse_petare" is, strange.haul; s47.dossier.Later 0: the small ones'), the photo claim through OPS,
//                  the attention, the map's bearing and pin, the hood's prints, the leavings until the next evening (the morning page).
// It never breaks the month's rules: no danger without the night's count (the lift and the lunge ask for it; without room they never come
// within HoldM), every taking through the gate, nothing before 22:00, one meeting a night.
// SCEN-JN-EARLY-20261122 (Tom 22 November, s47.scen.EarlyJN 1): also two or three of week four's nights (22 to 30), the seed's, shared with
// L's and never where one of A to I is (S47EarlyJN.h); the trucker's word the evening of the first open night (22). The lift, the lunge and
// the taking keep their rules (the night's danger count, two from night 22; a taking only from night 22 and through the gate). After night
// 30 as before.
// s47.scen.Haulroad (1): 0 turns it off (nothing starts; an open meeting stops where it is, as before). s47.scen.HaulroadEyes (1): the
// eyeshine's strength. Pure: no world. FS47Happenings (S47HaulroadPlay.cpp) measures, draws and keeps; -S47HaulroadTest
// (S47HaulroadTest.cpp) forces night 36 and drives the meeting and its choices; F10 "Scenarios" (S47HaulroadDev.cpp) starts it.
class SIGNAL47_API FS47Haulroad
{
public:
 static constexpr int32 FirstNight=36,LastNight=46;
 static constexpr double FromHour=22.,UntilHour=27.;          // the night's hours (FS47Happenings::NightHour: 24 is midnight): 22:00 to 03:00
 static constexpr double TipFrom=20.,TipUntil=23.75;          // the trucker on nineteen, the evenings of the open nights, until heard
 static constexpr float NightShare=.45f;                      // of the open nights, about this many are theirs (and one of 36 to 38 always)
 static constexpr int32 MaxFigures=3;
 // The way there, road metres from the player (or the cab) to the place.
 static constexpr double CbM=650;          // the CB keys by itself from this near
 static constexpr double StallM=330;       // the engine quits and catches, once a night, at speed
 static constexpr double StallMps=4;
 static constexpr double FleeM=210;        // the jackrabbits bolt off the shoulder ahead, once a night
 static constexpr double ComeM=170;        // they stand on the shoulder once the player is this near
 static constexpr double LeaveM=480;       // the meeting under way and the player this far off: they are gone
 // The meeting.
 static constexpr double NearMoveM=40;     // movement this near any of them sends them to cover
 static constexpr double MoveMps=.45;      // faster than this is moving (the walk, or the truck)
 static constexpr double StillSeconds=2.2; // kept still this long, they come back out
 static constexpr double ComeEvery=.7;     // one after another
 static constexpr double StepM=4;          // each time out, this much nearer the player
 static constexpr double HoldM=5;          // never nearer the player than this without the night's room for a danger
 static constexpr double GrabM=1.3;        // with the room, the boldest comes this near (out of the truck)
 static constexpr double GrabWait=1.6;     // at GrabM with the player still this long: it takes hold and lifts
 static constexpr double ReachM=2.8;       // going at one this near that came up of itself (FFig::bCame) is going for it (with the night's room: the lunge)
 static constexpr double ScareMps=.8;      // toward the nearest this fast: within ReachM going for it, within ScareM they all run
 static constexpr double ScareM=18;
 // SCEN-SNEAK-20261201 (s47.scen.Sneak): a body crouched with the lamp off at a creep they feel moving from nearer (S47Sneak::ScenSeen's
 // share of NearMoveM and ScareM: 24 m and 11 m), so a player may creep up for their faces; standing, lit or the rule off as before.
 static double MoveNearFor(double SeenK);
 static double ScareFor(double SeenK);
 static constexpr double SettleSeconds=.2; // moving this long, not at them: a movement (they go for cover)
 static constexpr double DashMps=6.5,CreepMps=2.2,BoltMps=7.5,BoltSeconds=3.4;
 static constexpr double CoverM=7;         // cover is this much further from the player than where it stood
 static constexpr double CoverSink=.38;    // in cover it is low in the brush: its eyes this much nearer the ground
 static constexpr double BoldStays=6;      // out of the truck in the middle of it: the boldest holds its ground this long
 static constexpr double LampM=26,LampHold=1.4; // the lamp on one this near: its face; held on it this long, it goes to cover
 static constexpr double HoodM=4;          // in the cab, stopped: the boldest this near the hood gets up on it
 static constexpr double HoodNearM=1.6;    // (it comes to the fender this near the hood's middle, outside the truck's width)
 static constexpr double HoodSeconds=7;
 static constexpr double AfterSeconds=26;  // held off at their nearest (or after the hood) this long, they go
 static constexpr double MeetMax=240;      // a meeting is over after this long whatever happens
 static constexpr double LiftUp=.45,LiftHeld=.9,LiftDrop=.18,LiftDown=2.6; // the grab: the eye up, held, down, then held a little
 static constexpr double LungeUp=.35,LungeHeld=.3,LungeDown=1.2;          // the lunge: heaved up, dropped
 static constexpr double LiftEyeM=.32,LungeEyeM=.42;          // how far the eye goes up
 static constexpr int32 LungeAttention=6,GrabAttention=2;
 static constexpr double TapeSeconds=3;
 // What is left: their prints where they stood, the trail of the bolt (TrailPrints, TrailM long toward the den), until the next evening.
 static constexpr int32 TrailPrints=14;
 static constexpr double TrailM=34,TrailFoundM=5,DenFoundM=12,FoundM=4.5;
 static const TCHAR* const Places[3];
 static bool Enabled(); // s47.scen.Haulroad
 static double Eyes();  // s47.scen.HaulroadEyes (0 to 4)
 // Its nights' window: FirstNight to LastNight, and with s47.scen.EarlyJN week four as well (bEarly: either mode, for the self-test).
 static bool NightOpen(int32 Night){return NightOpen(Night,S47EarlyJN::Early());}
 static bool NightOpen(int32 Night,bool bEarly){return (Night>=FirstNight&&Night<=LastNight)||(bEarly&&S47EarlyJN::InWeek(ES47Jn::Haulroad,Night));}
 static bool HourOpen(double NightHour){return NightHour>=FromHour&&NightHour<UntilHour;}
 static bool TipHour(double NightHour){return NightHour>=TipFrom&&NightHour<TipUntil;}
 // Their nights: the seed's draw, NightShare of the open nights and always one of 36 to 38; in week four (bEarly) S47EarlyJN's of it.
 static bool TheirNight(int32 Seed,int32 Night){return TheirNight(Seed,Night,S47EarlyJN::Early());}
 static bool TheirNight(int32 Seed,int32 Night,bool bEarly);
 // How many come tonight: two or three, the seed's.
 static int32 CountFor(int32 Seed,int32 Night);
 // The dark side of the highway at the place: +1 east, -1 west (the pull-off's own side).
 static double SideOf(const FVector2D& Place){return Place.X<0?-1.:1.;}
 // The reflector post at the pull-off's edge (its hair), road-local.
 static FVector2D PostFor(const FVector2D& Place){return Place+FVector2D(-SideOf(Place)*4.,7.);}
 // Where the Index-th stands first, road-local: on the shoulder between the blacktop and the pull-off, in the lights' throw.
 static FVector2D SpotFor(int32 Seed,int32 Night,int32 Index,const FVector2D& Place);
 // From A toward B, Metres along (never past B).
 static FVector2D Toward(const FVector2D& A,const FVector2D& B,double Metres);
 // A map bearing: degrees from north, clockwise (road-local: x east, z south).
 static double Az(const FVector2D& From,const FVector2D& To);
 // The I-th print of the bolt's trail from Start toward Den (left and right in turn); its yaw (Three's, the way it goes) in OutYaw.
 static FVector2D TrailPoint(const FVector2D& Start,const FVector2D& Den,int32 I,double* OutYaw=nullptr);
 // The clock the night's leavings are gone by: the next evening at eight.
 static double LeavingsUntil(int32 Night){return Night*86400.+20*3600.;}
 // A smooth step the camera's lift rides on.
 static double Ease(double T){T=FMath::Clamp(T,0.,1.);return T*T*(3-2*T);}

 enum class EPhase : uint8 { Off, Waiting, Omen, Watching, Hood, Lift, Bolt, Done };
 static const TCHAR* PhaseName(EPhase P);
 enum class EEnd : uint8 { None, Bolted, Lifted, Lunged, Taken, Left, Ground };
 static const TCHAR* EndName(EEnd E);
 struct FIn
 {
  int32 Seed=0,Night=0;double Hour=0;
  bool bLive=false;          // the night's rules are live (a real game, or the test), not the first shift
  bool bForced=false;        // the test's or F10's night: theirs whatever the draw
  bool bWhere=false;         // the player is on the land's frame (road-local is known)
  FVector2D Player=FVector2D::ZeroVector,Place=FVector2D::ZeroVector,Den=FVector2D::ZeroVector; // road-local
  bool bInTruck=false;       // in the cab
  double TruckMps=0;         // the cab's speed
  bool bOutside=false;       // out of doors (on foot outdoors, or in the cab)
  bool bGroundFree=true;     // nothing else holds the ground
  bool bHood=false;FVector2D Hood=FVector2D::ZeroVector; // in the cab: the front of the hood, road-local
  int32 LitFig=-1;           // the lamp held on this one (within LampM, in its cone, a clear line)
  uint8 SeenMask=0;          // these are seen now (bit per figure: in view, lit, a clear line)
  bool bDangerOk=false;      // the night's danger count has room and close contact is allowed now
  bool bProvoked=false;      // their attention at the provoked level (FS47Attention::ProvokedAt)
  bool bTakeOk=false;        // FS47Taken::Gate said yes (asked only while TakeWanted())
  bool bRecording=false;     // the field recorder running in the cab or by the truck
  bool bCbNear=false;        // the CB at hand (the cab)
  // SCEN-SNEAK-20261201 (s47.scen.Sneak): what their eyes take in of the body on foot (S47Sneak::ScenSeen, with the pace they feel):
  // how low it keeps (AS47Walker::Sneak; 0 in the cab), a lamp lit, and the rule (bSneak: s47.scen.Sneak; false: as before).
  double Lowness=0;bool bLampLit=false,bSneak=false;
 };
 struct FOut
 {
  double Cb=0;               // the CB's dead keying, 0 to 1
  bool bStall=false;         // once a night: the engine quits and catches
  bool bFlee=false;          // once a night: the jackrabbits off the shoulder
  bool bAppear=false;        // once a night: they stand on the shoulder
  bool bSeen=false;          // once a night: seen
  int32 Face=-1;             // once a night: the lamp on this one close (its face)
  bool bHide=false;          // they go for cover
  bool bComeOut=false;       // one comes back out
  bool bHoodUp=false,bHoodOff=false; // the boldest on the hood, and off it
  bool bGrab=false;          // it takes hold and lifts (the night's danger)
  bool bLunge=false;         // went for one: heaved up and dropped (the night's danger, attention)
  bool bLetGo=false;         // the lift or the lunge is over: the player down
  bool bTake=false;          // the lift that does not let go: the caller takes (FS47Taken::TakeNow), the gate asked
  bool bBolt=false;          // they all run (the trail is laid from BoltFrom())
  bool bTape=false;          // once a night: the keying on the field tape
  EEnd End=EEnd::None;       // once: the meeting is over, and how
 };
 FOut Step(double Dt,const FIn& In);
 EPhase Phase() const{return P;}
 bool Active() const{return P==EPhase::Watching||P==EPhase::Hood||P==EPhase::Lift||P==EPhase::Bolt;}
 int32 Count() const{return Figs;}
 bool Up(int32 I) const;            // drawn: standing, moving, on the hood or running
 bool InCover(int32 I) const;       // low in the brush (not drawn, its eyes may catch a light)
 bool OnHood(int32 I) const{return I==0&&P==EPhase::Hood;}
 FVector2D Pos(int32 I) const;
 // The player's lift now (0 to 1, times LiftEyeM or LungeEyeM), whether held where they stand, and the lift's own height.
 double LiftK() const;
 double LiftEye() const{return bLungeLift?LungeEyeM:LiftEyeM;}
 bool Held() const;
 // The gate is asked only now: the boldest at the player's leg, the player still, provoked, the night's room for it.
 bool TakeWanted() const{return bTakeWanted;}
 FVector2D BoltFrom() const{return BoltAt;}
 // How the last meeting ended (None while one is under way or none yet tonight), and whether their run was from the player going at
 // them (within ScareM at ScareMps: the walk at them), not of themselves (AfterSeconds, MeetMax, the hood, the lift let go).
 EEnd LastEnd() const{return EndWas;}
 bool BoltScared() const{return bScared;}
 // The game's leavings and finds.
 int32 Met() const{return MetCount;}
 int32 FirstMet() const{return FirstMetNight;}
 int32 TipNight() const{return TipN;}
 void TipHeard(int32 Night){TipN=Night;}
 bool TipDue(int32 Night,double Hour) const{return TipN==0&&NightOpen(Night)&&TipHour(Hour);}
 int32 StoodNight() const{return StoodN;}
 int32 Stood() const{return StoodCount;}
 FVector2D StoodAt(int32 I) const{return I>=0&&I<StoodCount?StoodSpot[I]:FVector2D::ZeroVector;}
 int32 TrailNight() const{return TrailN;}
 FVector2D TrailStart() const{return TrailAt;}
 int32 HoodNight() const{return HoodN;}
 int32 DoneNight() const{return DoneN;}
 int32 LiftNight() const{return LiftN;}
 int32 LungeNight() const{return LungeN;}
 int32 TakenNight() const{return TakenN;}
 int32 FaceNight() const{return FaceN;}
 int32 TapeNight() const{return TapeN;}
 // Found (each once; the night it was found): the prints where they stood, the hood's, the trail followed, the hair, the den.
 int32 PrintsFound=0,HoodFound=0,TrailFound=0,HairFound=0,DenFound=0;
 // A leaving is there now (the clock), and the den once they have been met.
 bool StoodNow(double Clock) const{return StoodN>0&&Clock<LeavingsUntil(StoodN);}
 bool TrailNow(double Clock) const{return TrailN>0&&Clock<LeavingsUntil(TrailN);}
 bool HoodNow(double Clock) const{return HoodN>0&&Clock<LeavingsUntil(HoodN);}
 bool DenThere() const{return MetCount>0;}
 // The meeting is over for good tonight (F10, a refusal elsewhere).
 void EndTonight(int32 Night){DoneN=Night;}
 // F10: as if they had been met once (their holes in the wash and the post's hair are there).
 void DevMet(int32 Night){if(MetCount==0)MetCount=1;if(FirstMetNight==0)FirstMetNight=Night;}
 // A meeting under way is saved over (review 22 Nov): after a Continue that night's meeting is done, and their prints lead off from where
 // they were, as Finish has it; it is never begun a second time the same night.
 S47J::FObj Save() const;
 void Load(const S47J::FObj& O);
 void Reset(){*this=FS47Haulroad();}
 // What the player keeps (no kind named, nothing explained, the clock as "23:40").
 static FString TipLine();
 static FString TipPassed();
 static FString CbRecord(const FString& Clock);
 static FString EngineRecord(const FString& Clock);
 static FString AnimalsRecord(const FString& Clock);
 static FString SeenRecord(const FString& Clock,int32 Count,bool bInTruck);
 static FString FaceRecord(const FString& Clock);
 static FString HoodRecord(const FString& Clock);
 static FString HoodPrintsRecord(const FString& Clock,bool bDay);
 static FString PrintsRecord(const FString& Clock,bool bDay);
 static FString HairRecord(const FString& Clock);
 static FString TrailRecord(const FString& Clock,const FString& Way,bool bDay);
 static FString DenRecord(const FString& Clock);
 static FString LiftRecord(const FString& Clock);
 static FString LungeRecord(const FString& Clock);
 static FString TapeRecord(const FString& Clock);
 static bool SelfTest(TArray<FString>& Lines);
private:
 struct FFig
 {
  FVector2D At=FVector2D::ZeroVector,Goal=FVector2D::ZeroVector;
  double Standoff=0,Speed=0,Gone=0;
  bool bOut=false,bCover=false,bMoving=false,bBolting=false,bAway=false;
  // SCEN-N-FIX4-20261122: it came up to the player of itself, to within ReachM (the kept-still approach: only the boldest, only with the
  // night's room). Only then is going at it going for it (the lunge); at one where it stood, or held its ground, it is a walk at them.
  bool bCame=false;
 };
 FFig Fig[MaxFigures];
 EPhase P=EPhase::Off;
 int32 Figs=0,StepNight=0,DoneN=0,MetCount=0,FirstMetNight=0,TipN=0,StoodN=0,StoodCount=0,TrailN=0,HoodN=0,LiftN=0,LungeN=0,TakenN=0,FaceN=0,TapeN=0,SeenN=0;
 FVector2D StoodSpot[MaxFigures]={FVector2D::ZeroVector,FVector2D::ZeroVector,FVector2D::ZeroVector};
 FVector2D TrailAt=FVector2D::ZeroVector,BoltAt=FVector2D::ZeroVector,PlayerWas=FVector2D::ZeroVector;
 double MeetFor=0,StillFor=0,ComeNext=0,HeldFor=0,LitFor=0,BoldFor=0,HoodFor=0,AfterFor=0,LiftT=0,GrabFor=0,TapeFor=0,BoltFor=0,PlayerMps=0,TowardMps=0,NearestWas=-1,MoveFor=0;
 FVector2D Vel=FVector2D::ZeroVector; // the player's own velocity on the ground, smoothed (road-local m/s)
 bool bStalled=false,bFled=false,bHoodDone=false,bWasInTruck=false,bPlayerWas=false,bLungeLift=false,bTakeWanted=false,bLitOne=false,bScared=false;
 EEnd EndWas=EEnd::None;
 int32 NearIdx=-1,LiftIdx=0,TurnIdx=0;
 bool bLiftOn=false,bCabWas=false;
 EEnd BoltWhy=EEnd::Bolted;
 void Appear(const FIn& In,FOut& O);
 void HideAll(const FIn& In,int32 Except);
 void SendToCover(const FIn& In,int32 I);
 void StartBolt(const FIn& In,FOut& O,bool bAtThem=false);
 void Finish(FOut& O,EEnd Why,int32 Night);
 void Move(FFig& F,double Dt);
};
