#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
#include "S47EarlyJN.h"

// SCEN-PUMP-20261122 (ALIEN_SCENARIOS_20261121, scenario K «Pumpa ved karet»; DECISIONS, Tom 21 November: «Ja til alt», the five Tripo
// figures after night 30, the player unarmed). The compact one with the deeply wrinkled skin and the big gripping claws (Tom's Tripo figure,
// the static prop glimpse_pascagoula: S47Tripo5, no rig yet) at the water out on the land, nights 33 to 42, from ten in the evening to three.
// There is no river and no jetty in this county: the water is the salt lick's trough (most games) or the stock tank on the old grade. What
// it wants is a thing, not the player: the can of radiator water that rides in the service truck (the truck's kit, "water"). Its place is
// the seed's; where the can belongs, and where it turns up again, is the gas station's service bay in Caliche ("gas"). What the player
// meets, in order:
//   1 forewarning  from night 31 a galvanized bucket in the old house's kitchen that was not there before, moved again each night, its
//                  handle bent flat by something with very big fingers; from night 31 the wet print of a broad hand on the trough's rim;
//                  from night 33 the ranch tally book on the kitchen table names the water twice, the same clock time in two hands.
//   2 the hum      at the water on foot in its hours: a hum like a transformer's that slides up and down (the orbs' electrical hum and a
//                  sliding low tone), the water rippling with no wind (rings on the trough, the tank knocking), the far dogs barking and
//                  cut off, and the night going quiet. Before the county's glimpse tier it is only that (the hint) and fades.
//   3 the meeting  in a cut of the lamp it stands across the water, short and broad, still, staring (StandAt). Then it turns from the
//                  player to the truck (it wants the can). Left alone it is at the truck's side in another cut, the rack rattles, and it is
//                  gone with the can.
//   4 choices      let it have the can (stand aside, the lamp off): it takes it and is gone; the can is gone from the truck's kit (the
//                  truck's care reads it). The lamp on it: it stops, rears and lifts its claws (SHAPE, close), and their attention rises
//                  by three to six; held on it past ClawSeconds (or standing in its way, at the truck) it comes at the player, a step
//                  in each cut of the lamp (the night's dangerous meeting, counted). Run for the truck: the hum rises and the player is
//                  lifted a hand's breadth off the ground, the view held and the legs gone for LiftSeconds (twice at the most; while it
//                  holds the player up it does not step); in the truck or under a roof it is over. Caught: the shared gate (FS47Taken::Gate), and then the time goes (90 to 180 minutes),
//                  and they come to at the water, soaked to the knee. Refused by the gate, it shoves past and is gone with the can.
//   5 consequences the night's records (pump_hum_d<N>, pump_dogs_d<N>, pump_seen_d<N>, pump_took_d<N>, pump_claws_d<N>, pump_came_d<N>,
//                  pump_lift_d<N>, pump_taken_d<N>, pump_tape_d<N>; once a game pump_hand, pump_bucket, pump_tally); the can out of the
//                  truck; the attention; the night's danger; the lost hours (FS47Taken, the note, the gear left).
//   6 the morning  by daylight (or the lamp) where it stood: broad hand prints in the mud and four deep claw grooves (GROUND,
//                  pump_mud_d<N>); from the morning after it took the can, the can by the gas station's bay door, the handle bent, empty
//                  (taken back: the truck's kit has it again, pump_can_d<N>); at SARO's control room the field note of the night
//                  (pump_report_d<N>) with what the player has of it.
// Its own file (Tom: J to N get files of their own; SCEN-DOSSIER-JN-20261122: each box also in the dossier's own kind for it, the clawed
// one, S47Dossier::EKind::Claws, and the camera claims it as strange.claws): SHAPE, GROUND, TAPE and ANIMALS, kept
// here with the night each was first got; the stage is OUTLINE with one kind and MARKS with three kinds from two nights, and stops there.
// It never breaks the month's rules: nothing before night 33 but the signs; it only comes at the player when the county's tier is Full, the
// night's danger count has room (one a night, two from night 22) and it is provoked; a taking only through FS47Taken::Gate.
// SCEN-JN-EARLY-20261122 (Tom 22 November, s47.scen.EarlyJN 1): also two or three of week three's nights (15 to 21), the seed's, never on
// the water tank's nights while F is at the tank (S47EarlyJN.h), the signs from two nights before (13) and the tally book from 15 (in a game
// with such nights only); there it
// comes at the player as the week allows (the night's one danger) and never takes anybody (from night 22 only). After night 30 as before.
// s47.scen.Pump (1): 0 and nothing of it runs or is drawn, exactly as before. Pure: no world. FS47Happenings (S47PumpPlay.cpp) measures,
// draws and keeps; -S47PumpTest (S47PumpTest.cpp) forces a night and drives the meeting and its choices.
class SIGNAL47_API FS47Pump
{
public:
 static constexpr int32 FirstNight=33,LastNight=42;
 static constexpr int32 SignsFrom=31;                         // the bucket and the hand on the rim
 static constexpr int32 TallyFrom=33;                         // the tally book names the water
 static constexpr double FromHour=22.,UntilHour=27.;          // the night's hours (FS47Happenings::NightHour: 24 is midnight): 22:00 to 03:00
 static constexpr float NightShare=.45f;                      // of the open nights, about this many are its own (and one of 33 to 35 always)
 static constexpr double HumSeconds=6;                        // the hum has run this long before it stands (from the glimpse tier)
 static constexpr double DogsAt=2.4;                          // the far dogs bark and are cut off this far into the hum
 static constexpr double HintSeconds=26;                      // before the glimpse tier the hum fades after this long
 static constexpr double StareSeconds=4.5;                    // it stares at the player this long before it turns to what it wants
 static constexpr double NothingSeconds=14;                   // with nothing to take it turns away after this long
 static constexpr double AtTruckAfter=3.6;                    // turned to the truck this long, left alone: it is at the truck's side (a cut)
 static constexpr double TakeSeconds=6.4;                     // and this long: gone with the can
 static constexpr double TruckM=90;                           // the truck within this of the water: the can is in reach
 static constexpr double BlockM=5,LineM=2.2;                  // the player this near the truck (or the line from it to the truck): in its way
 static constexpr double BlockMax=16;                         // in its way this long with no room for it to come: it leaves the can
 static constexpr double LampDeg=14,LampM=30,LampSeconds=.35; // the lamp held on it: within this of the view's middle, this near, this long
 static constexpr double LampOffSeconds=.6;                   // the lamp off it this long: it turns back to what it wanted
 static constexpr double ClawSeconds=2.6;                     // lit, it rears with the claws up this long; still lit after that, it comes
 static constexpr double StepEvery=1.35,StepM=2.4,MinM=1.6;   // coming: a step nearer this often (each a cut of the lamp), never nearer than MinM
 static constexpr double CaughtM=2.25;
 static constexpr double ComeMax=34;                          // coming this long without catching up: it gives up
 static constexpr double RunMps=2.2,RunSeconds=.6,RunM=26;    // away from it this fast this long, this near: running for the truck
 static constexpr double LiftSeconds=3,LiftGap=4.5,LiftM=.09; // the lift: the view held this long, at most MostLifts, this far apart; the eye up this much
 static constexpr int32 MostLifts=2;
 static constexpr double LeaveM=55;                           // the player this far from the water (and from it): it is over
 static constexpr double TapeSeconds=3;                       // the field recorder running through the hum this long: on the tape
 static constexpr double AttentionMin=3,AttentionMax=6;       // the lamp on it: their attention rises by this much (the seed's)
 static constexpr double MinutesMin=90,MinutesMax=180;        // the lost time, when it catches up and the gate lets it
 static constexpr double MorningFrom=30.5;                    // 06:30 on the night's clock: the daylight after a meeting
 static constexpr int32 SignsDays=3;                          // the mud prints keep this many nights after the meeting
 static const TCHAR* const Places[2];                         // "trough", "tank"
 static const TCHAR* const Home;                              // "gas": the service bay the can belongs to
 static const TCHAR* const Thing;                             // "water": the truck's can of radiator water
 static bool Enabled();                                       // s47.scen.Pump
 static FString PlaceFor(int32 Seed);
 static int32 KindOf(const FString& PlaceId){return PlaceId==TEXT("tank")?1:0;}
 // Its nights' window: FirstNight to LastNight, and with s47.scen.EarlyJN week three as well (bEarly: either mode, for the self-test).
 static bool NightOpen(int32 Night){return NightOpen(Night,S47EarlyJN::Early());}
 static bool NightOpen(int32 Night,bool bEarly){return (Night>=FirstNight&&Night<=LastNight)||(bEarly&&S47EarlyJN::InWeek(ES47Jn::Pump,Night));}
 static bool HourOpen(double NightHour){return NightHour>=FromHour&&NightHour<UntilHour;}
 // The signs: from SignsFrom to LastNight; with an early week (bEarly) also from as many nights before week three to its end (13 to 21).
 // The tally book names the water from TallyFrom; with an early week from week three's first night. The game's own (SignsFor, TallyFor):
 // the early week only with s47.scen.EarlyJN and when it has nights of week three this game (EarlyFor), so no sign is left without it.
 static constexpr int32 SignsLead=FirstNight-SignsFrom;
 static bool SignsOpen(int32 Night,bool bEarly){return (Night>=SignsFrom&&Night<=LastNight)||(bEarly&&Night>=S47EarlyJN::WeekFrom(ES47Jn::Pump)-SignsLead&&Night<=S47EarlyJN::WeekTo(ES47Jn::Pump));}
 static bool TallyOpen(int32 Night,bool bEarly){return Night>=TallyFrom||(bEarly&&Night>=S47EarlyJN::WeekFrom(ES47Jn::Pump));}
 static bool EarlyFor(int32 Seed){return S47EarlyJN::Early()&&S47EarlyJN::EarlyMask(ES47Jn::Pump,Seed)!=0;}
 static bool SignsFor(int32 Seed,int32 Night){return SignsOpen(Night,EarlyFor(Seed));}
 static bool TallyFor(int32 Seed,int32 Night){return TallyOpen(Night,EarlyFor(Seed));}
 // Its nights: the seed's draw, NightShare of the open nights and always one of 33 to 35; in week three (bEarly) S47EarlyJN's of it.
 static bool HisNight(int32 Seed,int32 Night){return HisNight(Seed,Night,S47EarlyJN::Early());}
 static bool HisNight(int32 Seed,int32 Night,bool bEarly);
 // The place's own measures: on foot this near the water's middle is at the water; it stands this far past the middle, across from the
 // player (the trough is narrow, the tank seven metres across).
 static double AtWaterM(int32 Kind){return Kind==1?11.:7.;}
 static double FarSideM(int32 Kind){return Kind==1?5.8:2.6;}
 static FVector2D StandAt(const FVector2D& Water,const FVector2D& Player,int32 Kind);
 // At the truck: past it from the player and a little to one side, half hidden by it (road-local).
 static FVector2D TruckSide(const FVector2D& Truck,const FVector2D& Player);
 // In its way: the player near the truck, or near the line from where it stands to the truck.
 static bool InTheWay(const FVector2D& Player,const FVector2D& From,const FVector2D& Truck);
 // A step from At toward the player: StepM nearer, never within MinM.
 static FVector2D StepToward(const FVector2D& At,const FVector2D& Player);
 // SNEAK-STAGED-20261202 (s47.scen.SneakStaged with s47.scen.Sneak; S47Sneak::ScenSeen's share, FIn::SeenK): a player crouched with the lamp
 // off at a creep is made out less plainly. In its way only nearer (InTheWayFor), and once it comes its steps come slower, it catches only
 // nearer (CaughtFor) and it gives up sooner (ComeMax counts faster): the low, dark player can be lost (FOut::bLostLow). 1: as before.
 static bool InTheWayFor(const FVector2D& Player,const FVector2D& From,const FVector2D& Truck,double SeenK);
 static double CaughtFor(double SeenK);
 // The bucket's spot in the kitchen tonight (0 on the table, 1 by the table's corner, 2 by the window's bench), the seed's, never the same
 // two nights running.
 static int32 BucketSpot(int32 Seed,int32 Night);
 // The clock the tally book has twice (minutes after 22:00: 23:10 to 01:50), the seed's.
 static int32 TallyMinutes(int32 Seed);
 static double AttentionFor(int32 Seed,int32 Night);
 // The daylight after a meeting on MetNight: the night's clock (NightHour, 8 to 32) and its night.
 static bool AfterMeet(int32 Night,double NightHour,int32 MetNight){return MetNight>0&&(Night>MetNight||(Night==MetNight&&NightHour>=MorningFrom))&&Night<=MetNight+SignsDays;}
 // The can is back at the bay from the morning after it was taken, until it is found.
 static bool CanAtBay(int32 Night,double NightHour,int32 TookNight,int32 FoundNight){return TookNight>0&&FoundNight<TookNight&&(Night>TookNight||(Night==TookNight&&NightHour>=MorningFrom));}

 enum class EPhase : uint8 { Off, Waiting, Hum, Stare, Wants, Lit, Coming, Done };
 static const TCHAR* PhaseName(EPhase P);
 enum class EGone : uint8 { None, TookIt, Nothing, Backed, Blocked, Roof, Left, Caught, LetGo, GaveUp, Ground, Hint };
 static const TCHAR* GoneName(EGone G);
 // Its own file's boxes (the dossier's names, its four kinds).
 enum class EBox : uint8 { Shape=0, Ground, Tape, Animals, Count };
 static const TCHAR* BoxName(EBox B);
 struct FIn
 {
  int32 Seed=0,Night=0;double Hour=0;
  bool bLive=false;          // the night's rules are live (a real game, or the test), not the first shift
  bool bForced=false;        // the test's night: its own whatever the draw
  int32 Kind=0;              // 0 the trough, 1 the tank
  bool bGlimpse=false;       // the county's tier lets it be seen (S47NightTiers, AtPlace: Glimpse or Full)
  bool bFull=false;          // and lets it come near (Full)
  bool bDangerOk=false;      // the night's danger count has room (one, two from night 22)
  bool bTakeOk=false;        // FS47Taken::Gate lets a taking begin (asked only when it is about to catch up)
  bool bGroundFree=true;     // nothing else holds the ground (no happening, no taking, no week's case)
  bool bOnFoot=false;        // on foot, out of doors
  bool bRoof=false;          // in the truck or under a roof (or, running, at the truck's door)
  FVector2D Player=FVector2D(1e9,1e9),Water=FVector2D::ZeroVector; // road-local
  bool bTruck=false;FVector2D Truck=FVector2D::ZeroVector; // the truck in this area within TruckM of the water
  bool bThing=false;         // the truck has the can
  bool bSeen=false;          // it is seen now (in view, nothing between, lit)
  bool bLit=false;           // the lamp held on it now
  bool bRecording=false;     // the field recorder running
 double SeenK=1;            // SNEAK-STAGED-20261202: how plainly it makes the player out (S47Sneak::ScenSeen; 1 as before)
 };
 struct FOut
 {
  bool bHumOn=false;         // the hum plays now
  double Hum=0,Pitch=0;      // its level and how far it has slid (0 to 1)
  bool bHumStart=false;      // once a night: the hum begins (its record)
  bool bDogs=false;          // once a night: the far dogs are cut off
  bool bAppear=false;        // it stands at Pos(), in a cut of the lamp
  bool bSeenNow=false;       // once a meeting: it was seen
  bool bTurn=false;          // it turns from the player to the truck
  bool bAtTruck=false;       // in a cut it is at the truck's side (Pos())
  bool bTake=false;          // it is gone with the can (the caller takes it out of the truck)
  bool bClaws=false;         // once a meeting: the lamp on it, it rears with its claws up
  bool bCome=false;          // once a meeting: it comes at the player (the night's dangerous meeting)
  bool bStep=false;          // a step nearer, in a cut
  bool bLift=false;          // a lift begins
  bool bTaken=false;         // caught and the gate allows: the caller takes the player (FS47Taken::TakeNow)
  bool bTape=false;          // once a night: the hum on the field tape
  EGone Gone=EGone::None;    // once: it is gone, and why
 bool bUnsure=false;        // SNEAK-STAGED-20261202: once a meeting: it comes, and cannot make the low, dark player out plainly
 bool bLostLow=false;       // ... it gave up on a player it could not make out (low and dark)
 };
 FOut Step(double Dt,const FIn& In);
 EPhase Phase() const{return P;}
 bool Up() const{return bUp;}
 const FVector2D& Pos() const{return At;}
 // The way it faces: toward the player, or toward the truck once it wants the can (road-local, a point to face).
 bool FacesTruck() const{return bUp&&bWantsTruck;}
 bool Rearing() const{return bUp&&P==EPhase::Lit;}
 bool LiftOn() const{return LiftFor>0&&LiftFor<LiftSeconds;}
 double LiftAge() const{return LiftFor;}
 bool Ran() const{return bRan;}
 int32 Lifts() const{return LiftCount;}
 int32 Sightings() const{return SeenCount;}
 int32 MetNight() const{return MetN;}
 int32 TookNight() const{return TookN;}
 int32 CanFound() const{return CanN;}
 int32 HintNight() const{return HintN;}
 FVector2D Stood() const{return StoodAt;}
 bool Came() const{return CameN>0&&CameN==StepNight;}
 int32 CameNight() const{return CameN;}   // the last night it came at the player
 int32 LiftNight() const{return LiftedN;} // the last night the player was lifted
 // The morning's bookkeeping (the caller's finds).
 void FoundCan(int32 Night){CanN=FMath::Max(CanN,FMath::Max(TookN,Night));}
 bool MudFound(int32 ForNight) const{return MudN>=ForNight&&ForNight>0;}
 void FoundMud(int32 ForNight){MudN=FMath::Max(MudN,ForNight);}
 bool Reported(int32 ForNight) const{return ReportN>=ForNight&&ForNight>0;}
 void Report(int32 ForNight){ReportN=FMath::Max(ReportN,ForNight);}
 bool HandFound() const{return bHand;}
 void FoundHand(){bHand=true;}
 int32 BucketSeen() const{return BucketN;}
 void SawBucket(int32 Night){BucketN=Night;}
 bool TallyRead() const{return bTally;}
 void ReadTally(){bTally=true;}
 // Its own file: a box got on a night (true the first time); its kinds, its stage (0 none, 1 OUTLINE, 2 MARKS: three kinds from two nights).
 bool Box(EBox B,int32 Night);
 bool Has(EBox B) const{return BoxN[int32(B)]>0;}
 int32 BoxNight(EBox B) const{return BoxN[int32(B)];}
 int32 Kinds() const;
 int32 Stage() const;
 static const TCHAR* StageName(int32 Stage){return Stage>=2?TEXT("MARKS"):Stage==1?TEXT("OUTLINE"):TEXT("NOTHING YET");}
 // Tests and F10: the meeting's bookkeeping put as if a meeting on Night had been (and the can taken).
 void DevMet(int32 Night,bool bTook,const FVector2D& StoodHere){MetN=Night;StoodAt=StoodHere;if(bTook)TookN=Night;}
 S47J::FObj Save() const;
 void Load(const S47J::FObj& O);
 void Reset(){*this=FS47Pump();}
 // What the player keeps (nothing named, nothing explained; the clock as "23:40").
 static FString PlaceWords(int32 Kind);
 static FString HumRecord(const FString& Clock,int32 Kind,bool bHint);
 static FString DogsRecord(const FString& Clock);
 static FString SeenRecord(const FString& Clock,int32 Kind,double Metres);
 static FString TurnLine();
 static FString TookRecord(const FString& Clock,bool bShoved);
 static FString ClawsRecord(const FString& Clock,double Metres);
 static FString CameRecord(const FString& Clock);
 static FString LiftRecord(const FString& Clock,int32 Lifts);
 static FString TakenRecord(const FString& Clock,int32 Kind);
 static FString TapeRecord(const FString& Clock);
 static FString HandRecord(const FString& Clock);
 static FString BucketRecord(const FString& Clock,int32 Spot,bool bAgain);
 static FString TallyRecord(int32 Kind,int32 Minutes);
 static FString MudRecord(const FString& Clock,int32 Kind,bool bDay);
 static FString CanRecord(const FString& Clock);
 static FString ReportRecord(int32 Night,int32 Kind,const FS47Pump& S);
 static FString ClockOf(int32 MinutesAfterTen);
 // The drawn things (FS47Happenings's prop kinds "pump_*": the bucket, the hand on the rim, the ripples, the mud, the can at the bay):
 // basic shapes in the prop's own frame (y up, metres; +z the side turned to the player), as FS47Happenings's pieces have them.
 struct FPart{uint8 Shape=0;FVector At=FVector::ZeroVector,Size=FVector(1);double Yaw=0,Pitch=0,Roll=0;uint32 Colour=0;float Glow=0;}; // Shape 0 cube, 1 cylinder, 2 ball
 static TArray<FPart> PartsOf(const FString& Kind);
 static constexpr int32 RippleRings=3,RippleSegs=10;
 static bool SelfTest(TArray<FString>& Lines);
private:
 EPhase P=EPhase::Off;
 int32 StepNight=0,HumCount=0,SeenCount=0,MetN=0,DoneN=0,TookN=0,CanN=0,MudN=0,ReportN=0,BucketN=0,HintN=0,HumN=0,DogsN=0,TapeN=0,CameN=0,LiftedN=0,LiftCount=0;
 int32 BoxN[int32(EBox::Count)]={0,0,0,0};
 double HumFor=0,StareFor=0,WantFor=0,LitFor=0,DarkFor=0,HoldFor=0,ComeFor=0,StepFor=0,BlockFor=0,RunFor=0,LiftFor=0,SinceLift=1e9,TapeFor=0,PitchT=0;
 bool bUp=false,bWantsTruck=false,bAtTruck=false,bClawed=false,bRan=false,bSeenMeet=false,bHand=false,bTally=false,bWasWants=false,bUnsureMeet=false;
 FVector2D At=FVector2D::ZeroVector,StoodAt=FVector2D::ZeroVector,PlayerWas=FVector2D(1e9,1e9);
 void Down(FOut& O,EGone Why,int32 Night);
};
