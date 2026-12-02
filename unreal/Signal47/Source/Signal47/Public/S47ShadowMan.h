#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
#include "S47AlienAgenda.h"

// SCEN-SHADOWMAN-20261121 (ALIEN_SCENARIOS_20261121, scenario I «Plaza etter siste forestilling»; DECISIONS, Tom 21 November: one scenario
// for each of them, the order shuffled by the seed within each week's danger level; «Skyggemannen kan gi tapt tid eller jakt»). The Shadow
// Man (the prop `shade`, Tom's Tripo figure: a darker-than-dark silhouette) in the Plaza cinema's auditorium, week four, nights 22 to 30,
// from one in the morning. A random site visit on the frame of the cairn man's (S47Cairn.h), built of what is there: the Plaza's own contract
// (Config/TownRemodel/cinema.json: the hall, its rows, the screen, the projection port, the exit lamps), the town module's hooks (the
// projector run by itself, the marquee's flicker, the blackout: S47TownRemodel), the shade body, FS47Taken (the Shade taker: dark at once, an
// hour or so lost, they come to where they stood; asked through FS47Taken::Gate) and the night's danger count (FS47FreeformDirector). What
// the player sees, in order:
//   1 forewarning  from night 22 the projectionist's word on the CB or Dale's walkie («somebody in row F after the last show»). After one
//                  in the morning, with the player near the Plaza (OmenM): the projector starts by itself in the shut, empty house (the
//                  hall's beam on a blank white frame that flickers, the fan through the doors), the marquee's tubes stutter and drop
//                  their letters, and in the dark a row of seats creaks, one after the other, as if somebody walked along it.
//   2 the figure   in the hall, with the player at its back or in the foyer door and the beam flickering out and back (the cut): a black
//                  man-shape stands in the front row against the lit screen (StepAt 0, 8 to 9 m from the hall's back door, never in the
//                  dark with nothing behind him). He does not move while he is looked at, in the view's edge too, in the finder and at zoom
//                  (the camera is the one view, Observed). A moment looked away from (LookAwaySeconds) and he is one row nearer, in the lane
//                  or the aisle, turned to the player. Never within MinM, never through a shut door, never a touch.
//   3 choices      watch: kept in view and stood still for WatchSeconds (the beam goes ragged, a breath that is not yours, the frame goes
//                  black): time goes, FS47Taken::Gate permitting and the night's danger count not spent: TakeNow(Shade), they come to where
//                  they stood, 45 to 110 minutes on. Backing out toward the door with the eyes on him gets out whole, nothing counted.
//                  run: turn and go (away faster than RunMps, looking away) and he follows only while unseen (ChaseMps): the chase, counted
//                  as the night's dangerous meeting; the door out ends it (he does not go through it), turning to look stops him where he
//                  is; caught (CaughtM) is the lights going out, a breath at the shoulder, and the hall empty when they come back.
//                  light: the lamp held on him (LightDeg, LightSeconds) and he steps back, row by row, into the dark of the screen, and is gone.
//   4 consequences the night's records (shadow_man_d<N>, shadow_near_d<N>, shadow_lost_d<N>, shadow_chase_d<N>, shadow_light_d<N>); the lost
//                  hours are FS47Taken's own (taken-<day>-<clock>, the note, the clock, the gear). No dossier file: his is the one that stays
//                  empty («no classification»). One visit a night at most; the second nights are the seed's.
// It never starts a danger by itself before it is asked: the dangerous branches (the chase, the lost time) need the night's danger count
// (Rhythm's week limit) and the taking gate; otherwise he simply stands, nearer each time, and goes at last.
// s47.scen.ShadowMan (1): 0 turns it off (nothing starts, an open one stops where it is). Pure: no world. FS47Happenings
// (S47ShadowManPlay.cpp) measures, draws and keeps; -S47ShadowManTest (S47ShadowManTest.cpp) forces night 23 and takes the pictures.
class SIGNAL47_API FS47ShadowMan
{
public:
 static constexpr int32 FirstNight=22,LastNight=30;
 static constexpr double FromHour=25.,UntilHour=29.5;       // the night's hours (FS47Happenings::NightHour: 24 is midnight): from 01:00 to 05:30
 static constexpr float NightShare=.5f;                     // of the open nights, about this many are his (and one of 22 to 24 always)
 static constexpr double OmenM=300;                         // the forewarning runs while the player is this near the Plaza (and a little more: hysteresis)
 static constexpr double OmenSeconds=9;                     // the projector has run this long before he can stand
 static constexpr double CreakFrom=2.5,CreakEvery=.34;      // the row creaks, seat by seat, from this second of the forewarning
 static constexpr int32 CreakSeats=6;
 static constexpr double MarqueeFrom=1.2,MarqueeEvery=13;   // the marquee's tubes stutter from this second, then this often
 static constexpr double MinM=3.5;                          // a step never brings him nearer than this
 static constexpr double LookAwaySeconds=.7;                // unseen this long: one step nearer (once for each time looked away)
 static constexpr double WatchSeconds=11;                   // looked at and stood still this long: the time goes
 static constexpr double StillMps=.45;                      // the player's walk slower than this is stood still
 static constexpr double RunMps=2.1,RunSeconds=.7;          // away from him faster than this, looking away, this long: a chase
 static constexpr double ChaseMps=3.2,CaughtM=2.2,ChaseMax=40; // unseen he closes this fast; this near is caught; the chase ends after this long
 static constexpr double LightDeg=15,LightM=24,LightSeconds=.5; // the lamp on him (within this of the view's middle, this near), this long
 static constexpr double BackMps=1.5,BackM=6.5,BackMax=8;   // stepping back from the lamp: this fast, this far (along the wall, off the screen), then gone
 static constexpr double OutM=1.0;                         // the player once in the hall and this far past its back wall is out (a door shut behind him)
 static constexpr double HallBackX=-10.125,HallFrontX=-20.875,HallY=7.375; // the contract's hall rect (cinema.json rooms.hall), local metres
 static constexpr int32 MostSteps=7;
 static constexpr double ScreenX=-20.546;
 static bool Enabled(); // s47.scen.ShadowMan
 // SNEAK-PLAZA-20261201 (TODO «Sniking for alle skapningsmøter»; s47.scen.Sneak's shared rule, S47Sneak::ScenSeen): a player low, with
 // the lamp off and at no more than a creep is made out less plainly (FIn::Lowness, bLampOn, bSneakRule; the creep is his own measure of
 // the player's walk, with hysteresis: CreepInMps, CreepOutMps). Noticed later: the first step of a look away counts at that share (about
 // 1.2 s, not 0.7; the later ones keep their 6 s in real time), and where a standing player's step would have come he holds his breath
 // (FOut::bHush, once a look away, never within HushGap of a step: a breath at his own place). Low and dark his head does not turn after
 // the player (Facing()); made out plainly it comes round at FaceTurnRad. In the chase only a player stood still, low and dark is helped:
 // he closes slower (never under ChaseLowMps) and catches only nearer (CaughtFor); a creeping player is chased as before. Never invisible:
 // lit, standing, faster than a creep or s47.scen.SneakPlaza 0 (or s47.scen.Sneak 0): exactly as before. The watch, the lamp on him and
 // the door are unchanged.
 static bool SneakOn(); // s47.scen.SneakPlaza
 static constexpr double FaceTurnRad=4.;                    // made out plainly, his head comes round to the player this fast (rad/s); low and dark: not at all
 static constexpr double CreepInMps=1.05,CreepOutMps=1.35;  // his measure of a creep: under the first it is one, over the second it is not (S47Sneak::ScenCreepMps 1.2)
 static constexpr double ChaseLowMps=1.6;                   // the chase on a player stood still, low and dark, never slower than this
 static constexpr double HushGap=.2;                        // the held breath never this near a step (s)
 static double CaughtFor(double SeenK);                     // CaughtM by the share (S47Sneak::ScenNearM); 1: CaughtM to the bit
 // SNEAK-STAGED-20261202 (s47.scen.SneakStaged with the two above; FIn::bHideRule): in the chase a player who drops low and dark among the
 // rows is hidden: he goes on to where he last made them out (not to where they are), and hidden HideSeconds with him no nearer than
 // HideKeepM he has lost them (FOut::bLostTrack): he steps back into the dark of the screen and is gone (EGone::Hidden). His look rule is
 // kept: looked at he does not move either way; within HideKeepM, or caught (CaughtFor, the true distance), hiding is no use.
 static constexpr double HideSeconds=3,HideKeepM=2.5;
 // AGENDA2-20261124: and every night after the month (S47AlienAgenda::CryptidsAfter; s47.alien.Agenda 0: not), oftener in the gap
 static bool NightOpen(int32 Night){return (Night>=FirstNight&&Night<=LastNight)||S47AlienAgenda::CryptidsAfter(Night);}
 static bool HourOpen(double NightHour){return NightHour>=FromHour&&NightHour<UntilHour;}
 // His nights: the seed's draw, NightShare of the open nights and always one of 22 to 24; in the gap the share raised
 // (S47AlienAgenda::CryptidShare).
 static bool HisNight(int32 Seed,int32 Night);
 // The place: the Plaza's hall (the doc's other two, the station's east wing and the motel's rooms, are not staged: ALIEN_SCENARIOS note).
 static FString PlaceFor(int32 Seed);
 // Where he stands the Step-th time (0 to MostSteps): local metres (x depth into the building, negative; y across), the lane in front of
 // the front row at first, one row nearer each step, drawn in to the aisle. The side of the aisle is the seed's.
 static FVector2D StepAt(int32 Seed,int32 Step);
 static bool InHall(const FVector2D& P){return P.X<=HallBackX+.05&&P.X>=HallFrontX&&FMath::Abs(P.Y)<=HallY;}
 // The seat the Index-th creak is at (row F, the front row, along its length).
 static FVector2D CreakAt(int32 Index);

 enum class EPhase : uint8 { Off, Waiting, Omen, Standing, Watched, Chase, Back, Done };
 static const TCHAR* PhaseName(EPhase P);
 enum class EGone : uint8 { None, Light, Escaped, Caught, Lost, BackedOut, Held, Ground, Left, Hidden };
 static const TCHAR* GoneName(EGone G);
 struct FIn
 {
  int32 Seed=0,Night=0;double Hour=0;
  bool bLive=false;          // the night's rules are live (a real game, or the test), not the first shift
  bool bForced=false;        // the test's night: his whatever the draw
  bool bPlace=false;         // the Plaza stands in this world and the player is on its ground (area, not driving)
  double PlaceM=1e9;         // metres from the player to the Plaza's door
  FVector2D Player=FVector2D(1e9,1e9); // the player, the Plaza's local metres
  bool bInHall=false;        // the player is in the hall
  bool bNearHall=false;      // in the hall or at its back door (the foyer's end), where he can be put up unseen
  bool bObserved=false;      // he is in the player's view now (the edge, the finder and zoom as well), nothing solid between
  bool bLit=false;           // the lamp is on, held on him, near
  bool bGroundFree=true;     // nothing else holds the ground (no happening under way, no taking, no week's case)
  bool bDangerOk=false;      // the night's danger count has room and the week allows it
  bool bTakeOk=false;        // FS47Taken::Gate lets a taking begin now (asked only when it is wanted)
  double Lowness=0;          // SNEAK-PLAZA-20261201: AS47Walker::Sneak() (0 standing, 1 crouched, 2 under cover)
  bool bLampOn=false;        // ... the lamp is on at all (it shows where the player is, on him or not)
  bool bSneakRule=false;     // ... s47.scen.Sneak and s47.scen.SneakPlaza both 1 (false: as before, to the bit)
 bool bHideRule=false;      // SNEAK-STAGED-20261202: and s47.scen.SneakStaged 1: hiding in the chase counts (false: as before)
 };
 struct FOut
 {
  bool bProjector=false;     // the projector is run by itself now (the forewarning and all that follows)
  int32 Creak=-1;            // once per seat: a seat creaks (the index, 0 to CreakSeats-1)
  bool bMarquee=false;       // once in a while: the marquee's tubes stutter
  bool bAppear=false;        // once: he stands, at StepAt (Step()), the beam flickering out and back over it (bCut)
  bool bCut=false;           // the beam flickers out and back now (a cut the figure moves under)
  bool bStep=false;          // once a time looked away from: one nearer, at Pos()
  bool bSeenNow=false;       // once a visit: he was looked at
  bool bBreath=false;        // the breath that is not yours (once, the watch's last seconds)
  bool bRagged=false;        // the watch's middle: the beam goes ragged
  bool bChase=false;         // once: the chase begins (the night's dangerous meeting)
  bool bBack=false;          // once: the lamp is on him, he steps back
  bool bTake=false;          // once: the time goes (the caller takes with FS47Taken::TakeNow, the gate asked)
  bool bCaught=false;        // once: the chase has caught up (the lights go, a breath at the shoulder)
  bool bHush=false;          // SNEAK-PLAZA-20261201: once a look away: a standing player would have had him a row nearer by now; low
                             // and dark, he holds (a breath at his own place, his face still on where the player was)
 bool bLostTrack=false;     // SNEAK-STAGED-20261202: once: in the chase he lost the player hidden among the rows; he steps back and goes
  EGone Gone=EGone::None;    // once: he is gone, and why
 };
 FOut Step(double Dt,const FIn& In);
 EPhase Phase() const{return P;}
 bool Up() const{return bUp;}
 const FVector2D& Pos() const{return At;}
 int32 StepNow() const{return StepIdx;}
 int32 Seen() const{return SeenCount;}
 int32 DoneNight() const{return DoneN;}
 int32 LostNight() const{return LostN;}
 int32 ChaseNight() const{return ChaseN;}
 int32 LightNight() const{return LightN;}
 int32 NearNight() const{return NearN;}
 double WatchedFor() const{return WatchFor;}
 FVector2D Facing() const{return FVector2D(FMath::Cos(FaceRad),FMath::Sin(FaceRad));} // SNEAK-PLAZA-20261201: the local way his head faces (unit)
 bool FacingSet() const{return bFaceSet;}
 double SeenShare() const{return SeenK;}              // ... how plainly he makes the player out now (S47Sneak::ScenSeen; 1 as before)
 // The night's visit is over for good (nothing more tonight).
 void EndTonight(int32 Night){DoneN=Night;}
 S47J::FObj Save() const;
 void Load(const S47J::FObj& O);
 void Reset(){*this=FS47ShadowMan();}
 // What the player keeps (no kind named, nothing explained, the clock as "01:20").
 static FString SeenRecord(const FString& Clock);
 static FString NearRecord(const FString& Clock,int32 Steps);
 static FString LostRecord(const FString& Clock);
 static FString ChaseRecord(const FString& Clock,bool bCaught);
 static FString HiddenRecord(const FString& Clock); // SNEAK-STAGED-20261202
 static FString LightRecord(const FString& Clock);
 static FString TipLine();
 static FString TipJournal();
 static bool SelfTest(TArray<FString>& Lines);
private:
 EPhase P=EPhase::Off;
 int32 StepNight=0,StepIdx=0,SeenCount=0,DoneN=0,LostN=0,ChaseN=0,LightN=0,NearN=0,CreakNext=0,MovesTonight=0;
 double OmenFor=0,UpFor=0,UnseenFor=0,WatchFor=0,RunFor=0,LitFor=0,ChaseFor=0,BackLeft=0,NextMarquee=0,StepAfter=0,AwayFor=0,BackFor=0;
 bool bUp=false,bObservedWas=false,bRagged=false,bBreathed=false,bSeenVisit=false,bEntered=false;
 FVector2D At=FVector2D::ZeroVector,PlayerWas=FVector2D(1e9,1e9);
 double Speed=0,AwayMps=0;
 double FaceRad=0;bool bFaceSet=false; // SNEAK-PLAZA-20261201
 double SeenK=1,LagFor=0,SinceStep=1e9;bool bHushed=false,bCreep=true,bPacedStep=true;
 double HideFor=0;FVector2D LastMade=FVector2D(1e9,1e9);bool bHidAway=false; // SNEAK-STAGED-20261202
 void Down(FOut& O,EGone Why);
};
