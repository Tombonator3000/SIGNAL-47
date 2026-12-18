#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"

// SCEN-SCHOOLYARD-20261121 (ALIEN_SCENARIOS_20261121, scenario D «Skolegården»; DECISIONS, Tom 21 November: one scenario for each
// of them, A, B, E and H as random site visits; the creatures' order shuffled by the seed within each week's danger level). The small
// ones (Roswell Grey, 2 to 4 of them) in the schoolyard at Caliche (the seed's place: the school most games, else the cemetery behind the
// church or the trailer past the cook's house), week two. A random site visit on the farm's template, not a mission: the nights are the
// small ones' own in week two (S47AlienKinds::WeekKind says which three or four of nights 8 to 14 are theirs; the low one's, which
// FS47Arroyo has, are the others), and the visit is the site visit's own (FS47FarmSite::Arm and Plan, kind 0), so the bodies, their
// clips, the lamp and noise attention, the stillness rule (the finding rule-still-held), the thrown can, the flash, the roof that ends
// a visit, the dogs and FS47Taken's gate are all as they are everywhere else. What the player sees, in order:
//   1 the day      on the day that leads into one of their nights, by daylight, small bare prints in the sand under the monkey bars at the
//                  school, a ring of them going in and none coming out (GROUND). In the evening 1420's caller tells of small faces at the
//                  fence (once a game, from 20:00 until heard).
//   2 the dusk     from 21:00, children's chalk drawings on the asphalt of the yard that were not there at dusk (the yard lamp is lit, and
//                  they show white in it): a row of figures with heads too big and two dark ovals for eyes, holding hands, a swing drawn
//                  beside them with nobody in it (SHAPE). From 21:30 the swing in the middle of the three moves by itself in no wind,
//                  slow and even, creaking at each end (still nights only), and stops dead when the lamp is on it or the player is within
//                  a few steps (FS47SchoolYard::SwingStopM). From 22:00 the clapper of the school bell on its post at the steps taps three
//                  times, no hand and no rope: a pause, and again. Nothing here is a child; no child is shown.
//   3 the visit    from 22:00, on foot out of doors within ArmM of the place: the marks and a planned site visit (kind 0). Its own warning
//                  first (the hush, the radio's noise, the dogs that bark and stop all at once, the truck that will not start), then two to
//                  four of the small ones come out of cover into the yard (the lamp lights them at 8 to 25 m), stop, turn their heads,
//                  look round the corner of the building, go to what is new (the truck, the lamp, a thrown can) and, after 38 s of it, begin
//                  to look for the player. It asks what every visit asks: the rhythm's one dangerous meeting a night and the near-contact
//                  rules (nothing near before 22; in town SARO's hours: glimpses from midnight, the full hour from two), and FS47Taken's gate
//                  for any taking. Never earlier than week two, never more than one visit a night.
//   4 the choices  lamp off and stand still (they go by; the finding LAMP); throw something to draw them off; get under a roof (the
//                  school's two stairs and doors: the visit is over); a flash photograph (they begin to look for the player); be taken
//                  (35 to 70 minutes). All the site visit's own.
//   5 the after    the night's records (school_yard_prints_d<N>, school_yard_chalk_d<N>, school_yard_swing_d<N>, school_yard_bell_d<N>,
//                  school_yard_tape_d<N>, school_yard_visit_d<N>), the dossier's tags (Small: SHAPE, TAPE, GROUND, and ANIMALS from the dogs),
//                  and the prints at the fence line to where the player stood, until the next evening.
// It never breaks the month's rules: its forewarnings are nothing dangerous (no danger event, nothing counted as met, nothing near);
// only the visit is, and it asks the rhythm for it like every other. s47.scen.SchoolYard (1): 0 turns it off; the school_swing
// happening and the plain site visits are as before. Pure: no world. FS47Happenings (S47SchoolYardPlay.cpp) measures, draws and keeps;
// -S47SchoolYardTest (S47SchoolYardTest.cpp) forces night 9 and logs each phase with pictures where the small ones are plain.
class SIGNAL47_API FS47SchoolYard
{
public:
 static constexpr int32 FirstNight=8,LastNight=14;            // week two (S47AlienKinds::BandOf); the doc's «8 to 12» before the seed's shuffle
 static constexpr double NightEnd=29.5;                        // the night's hours (FS47Happenings::NightHour: 24 is midnight)
 static constexpr double PrintsFrom=8.,PrintsUntil=19.6;      // the day's prints, by daylight
 static constexpr double CallerFrom=20.,CallerUntil=23.75;    // 1420's caller, the evenings, until heard
 static constexpr double ChalkFrom=21.,SwingFrom=21.5,BellFrom=22.,VisitFrom=22.;
 static constexpr double ChalkSeenM=14,PrintsFoundM=4.5;      // the drawings read from this far (lamp), the prints are found this near
 static constexpr double OmenM=140,ArmM=95;                   // the swing and the bell start with the player this near the place; the visit is armed this near
 static constexpr double SwingStopM=8,SwingLampM=40;          // the swing stops dead for a player within SwingStopM, or the lamp on it from SwingLampM
 // SNEAK-REST-20261204 (s47.scen.SneakRest with s47.scen.Sneak; FIn::SeenK): the swing stops for a step this near, by how plainly
 // the yard makes the player out (S47Sneak::ScenNearM; crouched with the lamp off at a creep 0.6 of SwingStopM, 4.8 m; 1: SwingStopM to the bit).
 static double SwingStopAt(double SeenK);
 static constexpr double SwingRunSeconds=48,SwingGapSeconds=60,SwingRampIn=3.5,SwingRampOut=7;
 static constexpr int32 SwingRuns=3;                          // at most this many runs a night
 static constexpr double SwingPeriod=2.76;                    // the pendulum of a chain 1.9 m long
 static constexpr double SwingMaxRad=.52;                     // the farthest it swings, about 30 degrees
 static constexpr double BellGapSeconds=70,BellFirstSeconds=6;
 static constexpr int32 BellTaps=3;
 static constexpr double TapeSeconds=3;                       // the recorder running this long while the swing creaks or the bell taps
 static constexpr double RetryHours=.4;                       // a visit that never showed may be armed again after this long
 static constexpr double ArmCoolSeconds=8;                    // a refused arming is asked again after this long
 static constexpr double SmallMinM=8,SmallMaxM=25;            // how near the small ones are meant to be seen (the test's pictures)
 // The school's own, in the site's local metres (S47TownSites: x east, z south before the site is turned; the playground x -28 to -6,
 // z 15 to 30: swings at x -20, z 22 on a bar 6.2 m long, monkey bars x -25.5 to -22.5, z 24 to 27).
 static constexpr double SwingLocalX=-20,SwingLocalZ=22,SwingPivotUp=2.47;
 static constexpr double ChalkLocalX=-17,ChalkLocalZ=15.6;
 static constexpr double LampLocalX=-12.5,LampLocalZ=14.5;
 static constexpr double BellLocalX=-21.4,BellLocalZ=4.6,BellUp=2.15;
 static constexpr double PrintsLocalX=-24,PrintsLocalZ=25.5;
 static const TCHAR* const Places[3];
 static bool Enabled(); // s47.scen.SchoolYard
 // The game's place (the seed's): the school in about three games of five, the cemetery or the trailer in one each.
 static FString PlaceFor(int32 Seed);
 static bool HasYard(const FString& PlaceId){return PlaceId==TEXT("school");} // the swing, the bell, the lamp and the sand are the school's
 // One of the small ones' nights in week two (S47AlienKinds::WeekKind), or a test's forced night (ForcedNight over 0).
 static bool SmallNight(int32 Seed,int32 Night,int32 ForcedNight=0);
 // How many of them come: 2 to 4, by the seed and the night.
 static int32 GroupFor(int32 Seed,int32 Night);
 static bool PrintsHour(double NightHour){return NightHour>=PrintsFrom&&NightHour<PrintsUntil;}
 static bool CallerHour(double NightHour){return NightHour>=CallerFrom&&NightHour<CallerUntil;}
 static bool EveningHour(double NightHour,double From){return NightHour>=From&&NightHour<NightEnd;}
 // The swing: its pendulum angle (radians, the way of its swing) at Age seconds into a run, and the run's envelope, 0 to 1: up over
 // SwingRampIn, held, down over SwingRampOut at the end of Run seconds.
 static double SwingAngle(double Age,double Envelope);
 static double SwingEnvelope(double Age,double Run);
 // The bell's taps in a burst: seconds from the burst's start to each.
 static double TapAt(int32 Tap);
 // The sand's prints and the drawings' places on the ground (offsets in metres from their middle): for the props and the test.
 static FVector2D PrintAt(int32 Index,double* OutYaw=nullptr);
 static constexpr int32 PrintCount=10;

 enum class EPhase : uint8 { Off, Waiting, Signs, Omen, Marks, Visit, After, Done };
 static const TCHAR* PhaseName(EPhase P);
 struct FIn
 {
  int32 Seed=0,Night=0;double Hour=0;  // the night and its hour (8 to 30)
  bool bLive=false;                    // the night's rules are live (a real game, or the test), not the first shift, the switch on
  bool bForced=false;                  // the test's night: theirs whatever the draw
  bool bYard=false;                    // the place is the school (the swing, the bell, the lamp and the sand are there)
  double PlaceM=1e9;                   // road metres from the player to the place
  double SwingM=1e9;                   // from the player to the swing's seat
  bool bOutside=false,bOnFoot=false;   // out of doors (not in a building), and not in the truck
  bool bGroundFree=true;               // nothing else holds the ground (no happening under way, no week's case, no other visit)
  bool bStill=true;                    // no wind to move a swing (FS47Happenings::PlaceStill)
  bool bLampOnSwing=false;             // the lit lamp on the swing, within SwingLampM
  bool bVisitOn=false;                 // the planned visit is under way (begun, not ended)
  bool bRecording=false;               // the field recorder running
  double SeenK=1;                      // SNEAK-REST-20261204: how plainly the yard makes the player out (S47Sneak::RestSeen; 1 as before)
 };
 struct FOut
 {
  bool bPrints=false;      // the sand's prints stand (by daylight on the day; after the visit until the next evening)
  bool bChalk=false;       // the drawings stand on the asphalt
  bool bLamp=false;        // the yard lamp is lit
  double Swing=0;          // the swing's envelope, 0 to 1 (0: it hangs still)
  bool bSwingStart=false;  // once a run: it begins (the creak)
  bool bSwingCut=false;    // once a night: it was stopped (the lamp, or a step too near)
  bool bBell=false;        // each tap: the clapper strikes now
  bool bArm=false;         // once: arm the marks and plan the visit
  bool bTape=false;        // once a night: the swing's creak or the bell is on the tape
  bool bSeenLate=false;    // once a night: SNEAK-REST, the swing goes on with the player low and dark within SwingStopM
 };
 FOut Step(double Dt,const FIn& In);
 // The world armed the marks and planned the visit (bArm was asked), or could not: asked again after ArmCoolSeconds.
 void Armed(int32 InNight){ArmedNight=InNight;}
 void ArmRefused(){bArmAsked=false;ArmCool=ArmCoolSeconds;}
 // The visit ended. Outcome as FS47FarmSite::PlanEnded: 1 it went with nothing taken, 2 the player was taken, 3 it gave up (never for
 // this one), 4 it ended before a body showed. At the night's hour. Seen: a body was in the player's view at some time. A visit that
 // showed is the night's one; one that never showed lets the marks be laid again after RetryHours.
 void Visited(int32 Outcome,bool bSeen,int32 InNight,double Hour);
 // The caller was heard on 1420 (once a game).
 void CallerHeard(int32 InNight){CallerNight=InNight;}
 bool CallerDue(int32 Seed,int32 InNight,double Hour,int32 ForcedNight=0) const
 {return CallerNight==0&&SmallNight(Seed,InNight,ForcedNight)&&CallerHour(Hour);}
 EPhase Phase() const{return P;}
 int32 Caller() const{return CallerNight;}
 int32 ArmedOn() const{return ArmedNight;}
 int32 VisitOn() const{return VisitNight;}
 int32 Outcome() const{return VisitOutcome;}
 bool Seen() const{return bVisitSeen;}
 bool Cut() const{return CutNight>0;}
 int32 Bells() const{return BellsTonight;}
 int32 Runs() const{return RunsTonight;}
 bool Taped() const{return TapedNight>0;}
 // This night's own: the swing stays to itself, as the plain school_swing happening does not (it waits for the scenario's nights).
 static bool HoldsPlain(int32 Seed,int32 InNight){return SmallNight(Seed,InNight);}
 S47J::FObj Save() const;
 void Load(const S47J::FObj& O);
 void Reset(){*this=FS47SchoolYard();}
 // What the player keeps (no kind named, nothing explained, the clock as "21:40"). Every one passes Plain().
 static FString PlaceWords(const FString& PlaceId);
 static FString CallerLine(const FString& PlaceId);
 static FString PrintsRecord(const FString& PlaceId,bool bAfter);
 static FString ChalkRecord(const FString& PlaceId,const FString& Clock);
 static FString SwingRecord(const FString& Clock,bool bWent);
 static FString BellRecord(const FString& Clock);
 static FString TapeRecord(const FString& Clock);
 static FString VisitRecord(const FString& PlaceId,const FString& Clock,int32 Count,int32 Outcome);
 static bool Plain(const FString& Text);
 static bool SelfTest(TArray<FString>& Lines);
private:
 EPhase P=EPhase::Off;
 int32 LateNight=0,StepNight=0,CallerNight=0,ArmedNight=0,VisitNight=0,VisitOutcome=0,CutNight=0,TapedNight=0,RunsTonight=0,BellsTonight=0,BurstTap=BellTaps;
 double SwingAge=-1,SwingGap=0,BellClock=0,BellBurst=-1,TapeFor=0,ArmCool=0,ArmAfter=0;
 bool bArmAsked=false,bVisitSeen=false,bBellWaiting=true;
};
