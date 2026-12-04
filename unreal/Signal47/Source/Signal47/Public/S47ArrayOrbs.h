#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"

// SCEN-ARRAYORBS-20261121 (ALIEN_SCENARIOS_20261121, scenario A «Kulene over antennene»; Tom 21 November: one scenario for each of
// them, on the farm's pattern). The low lights over the dishes (the Director's dusk_orb visit, S47DuskOrb), week one, nights 2 to 7,
// 18:30 to 23:15, with the close pass (close_pass) as the last of it from night 5 after 22. No contact, no danger. The game's place is
// the seed's: the array (S-02 and S-03) in most games, else the SARO yard, else the flat north of the station (land:flat_north: the
// Director's low lights over that place in place of the visit, the rest of the scenario as at the array). Built of what is there: the
// dusk orb's visits, flight, flight from a person and their hum (S47DuskOrb, S47OrbBuzz), the low-light rig for the one over the
// truck (S47StrangeLight), the array PC's dish status and the cabinets' pilots (FS47FreeformWorld), the field recorder (FS47Tape),
// 1420's program (FS47Station), the morning finds (FS47DuskOrb::LeaveFor), the bearing slip (FS47Places::PointAt), the photo claims
// (FS47FreeformDirector's dusk_orb claim), the field record's CE-1 line (S47CloseEncounter) and the attention (FS47Attention, Lights).
// Its phases, on the farm's template:
//   1 forewarning  the lights at dusk over S-02 and S-03, seen from the control room; S-02 and S-03 drop out on the receiver (the PC's
//                  status says NO SIGNAL for a second or so) and the cabinets' pilots go dark in step; from the night after the first,
//                  Earl on 1420 in the evening: «lights over the dishes».
//   2 the event    the visit (one to three lights, their own flight). The third evening is plainly different: four lights, one of them
//                  standing still over the truck in the yard. From night 5 after 22, once, the close pass goes over the station.
//   3 choices      go out and photograph them with the antennas in the frame (the dusk_orb claim, paid at OPS; the record
//                  array_orbs_seen_d<N>: CE-1); walk right up to one (it goes straight up, the hum stops dead: array_orbs_close_d<N>,
//                  "they keep their distance"; from night 5 their attention rises, Lights); record at the cabinet with the field recorder
//                  (the drop-outs click in the cabinet: array_orbs_tape_d<N>, the pattern, and a bearing toward the Alderete place or the
//                  windmill); stay inside (the morning log shows the holes: array_orbs_log_d<N> at seven).
//   4 consequences the records above; no dossier file (the lights have none); the morning after the first visit S-03's feed insulators
//                  are scorched and a bolt has a green sheen (found on foot at S-03's cabinet: array_orbs_scorch_d<N>).
// It never breaks the month's rules: nothing here is dangerous, nothing is counted as the night's danger, nothing comes near the player
// (they leave when a person is within FS47DuskOrb::FleeRange), the star sky is not touched (the lights are point lights and glows).
// s47.scen.ArrayOrbs (1): 0 turns it off; the dusk orb is exactly as before. Pure: no world. FS47FreeformDirector (S47ArrayOrbsPlay.cpp)
// measures and draws; -S47ArrayOrbsTest (S47ArrayOrbsTest.cpp) forces the night and logs each phase with a picture.
class SIGNAL47_API FS47ArrayOrbs
{
public:
 static constexpr int32 FirstNight=2,LastNight=7,PassFromNight=5,ChangeEvening=3,AttentionFrom=5;
 static constexpr double FromHour=18.5,UntilHour=23.25,PassFromHour=22.;  // hours of the day (the evening: no wrap)
 static constexpr double CallerFrom=19.,CallerUntil=23.;                    // Earl's line, the evenings after the first visit
 static constexpr double CabinetNearM=6.;                                   // the recorder this near S-02's or S-03's cabinet
 static constexpr int32 TapeDrops=3;                                        // drop-outs on the tape for the pattern
 static constexpr double TruckUp=4.2;                                       // the one over the truck, metres over its roof line
 static constexpr float PassChance=.5f;                                     // a night's draw for the close pass, once it may come
 static constexpr double LogHour=7.;                                        // the morning log is printed at seven
 static const TCHAR* const Places[3];
 static bool Enabled(); // s47.scen.ArrayOrbs
 // M1-ORBS-NIGHT-20261122: s47.m1.OrbsNight (1): a forewarning leads to a visit the same evening (the owed visit below), and the
 // Director's older dusk lights keep off the night before the scenario's first (night 1's evening appointment, around nine, stays). 0 = as before.
 static bool OrbsNight();
 static constexpr double OwedFromHour=19.,OwedSpanHours=2.5; // the owed visit's hour is drawn in 19:00 to 21:30 (a visit lasts 5 min at most, the window shuts 23:15)
 static double OwedHour(int32 GameSeed,int32 Night);
 // The Director's own dusk visit (its schedule, not the scenario's) is held on this night: the one before the scenario's first.
 static bool HoldsOldDusk(int32 Night){return Night<FirstNight;}
 static FString PlaceFor(int32 Seed); // the array in about seven games of ten, the yard in two, the flat north in one
 static bool NightOpen(int32 Night){return Night>=FirstNight&&Night<=LastNight;}
 static bool HourOpen(double HourOfDay){return HourOfDay>=FromHour&&HourOfDay<UntilHour;}
 static bool PassOpen(int32 Night,double HourOfDay){return Night>=PassFromNight&&Night<=LastNight&&HourOfDay>=PassFromHour&&HourOfDay<UntilHour;}
 static bool CallerHour(double HourOfDay){return HourOfDay>=CallerFrom&&HourOfDay<CallerUntil;}
 // The receiver's drop-out at Age seconds into a visit of this seed: 0 none, 1 S-02, 2 S-03. Short (0.7 to 1.6 s), every 6 to 13 s,
 // the two dishes by turns with now and then the same one twice; none in the first four seconds. Pure of age and seed: a Continue
 // finds the same pattern, and the pilots and the PC agree with the tape.
 static int32 DropoutAt(double Age,int32 Seed);
 static const TCHAR* DishOf(int32 Drop){return Drop==1?TEXT("S-02"):Drop==2?TEXT("S-03"):TEXT("");}
 // How many lights in the visit's flight (the Director's own count, at most three) and whether a fourth stands over the truck.
 static bool OverTruck(int32 Evening){return Evening>=ChangeEvening;}
 static int32 FlightLights(int32 Evening,int32 DirectorLights){return Evening>=ChangeEvening?3:FMath::Clamp(DirectorLights,1,3);}
 // The one over the truck: still, a slow bob, over the truck's roof (three-space metres from the truck's position).
 static FVector TruckOffset(double Age){return FVector(.15*FMath::Sin(Age*.7),TruckUp+.12*FMath::Sin(Age*1.9),.15*FMath::Cos(Age*.6));}
 // The tape's bearing: toward the Alderete place or the windmill, by the seed.
 static FString NextTarget(int32 Seed);
 // SNEAK-REST-20261204 (s47.scen.SneakRest with s47.scen.Sneak): how near a person comes before the scenario's lights go up, by how
 // plainly they make the person out (S47Sneak::RestSeen; crouched with the lamp off at a creep: 0.6 of FS47DuskOrb::FleeRange, 4.2 m, so
 // a photograph from under them; 1: FleeRange to the bit). The Director's own dusk visits keep FleeRange.
 static double FleeAt(double SeenK);
 static int32 AttentionFor(int32 Night,float Roll){return Night<AttentionFrom?0:FMath::Clamp(2+int32(FMath::Clamp(Roll,0.f,.999f)*3.f),2,4);}

 enum class EPhase : uint8 { Off, Waiting, Forewarning, Visit, After, Done };
 static const TCHAR* PhaseName(EPhase P);
 struct FIn
 {
  int32 Night=0;double Hour=0,Clock=0; // the night (FS47FreeformSession::NightOf), the hour of the day, the session clock
  bool bLive=false;                    // a real game's rules (or the test's), the switch on, not the first shift
  bool bVisit=false;double Age=0;int32 Seed=0; // a scenario visit is up, its age and seed
  bool bFled=false;                    // the lights have gone up from a person
  bool bOutside=false;                 // the player is out on SARO's ground (not under a roof, not at the wheel)
  bool bAtSaro=false;                  // the player is in SARO's area
  bool bNearCabinet=false,bRecording=false; // the field recorder runs within CabinetNearM of S-02's or S-03's cabinet
  bool bGroundFree=true;               // nothing else holds the Director's place (for the close pass)
  int32 GameSeed=0;                    // the game's seed (the owed visit's hour)
 };
 struct FOut
 {
  int32 Drop=0;          // the dish dropping out now (DropoutAt), 0 none
  bool bDropStart=false; // once a drop-out: it began this step
  bool bCaller=false;    // Earl's line is due (CallerAired when it is on the air)
  bool bClose=false;     // once a game: someone walked up to them and they went up
  int32 Attention=0;     // with bClose: points (Lights), none before AttentionFrom
  bool bTape=false;      // once a game: the drop-out pattern is on the tape
  bool bLog=false;       // once: the morning log after a visit nobody went out to
  bool bPass=false;      // once a game: ask the Director for the close pass now
  bool bOwed=false;      // M1-ORBS-NIGHT-20261122: the forewarning has run to its hour with no visit yet and the player is at SARO: start tonight's visit now
 };
 FOut Step(double Dt,const FIn& In,float Roll);
 // A scenario visit began (the Director's Start): its evening's number, 1 the first. Once a night: a second visit the same night
 // keeps the night's number.
 int32 VisitBegan(int32 Night,double Clock);
 // It ended: photographed, and whether the player was out on the ground at any time while it was up. True: leave the morning's
 // scorch at S-03 (the first visit that had drop-outs, once a game).
 bool VisitEnded(int32 Night,double Clock,bool bWasOut);
 void CallerAired(int32 Night){CallerNight=Night;}
 void PassStarted(int32 Night){PassNight=Night;}
 void PassRefused(int32 Night){PassTriedNight=Night;}
 int32 Evenings() const{return Evening;}
 int32 LastVisitNight() const{return VisitNight;}
 bool VisitUp() const{return bUp;}
 int32 Caller() const{return CallerNight;}
 int32 Pass() const{return PassNight;}
 bool Closed() const{return bClosed;}
 bool Taped() const{return bTaped;}
 int32 Scorched() const{return ScorchNight;}
 double LogDue() const{return LogClock;}
 // The visit the morning log shows: from, until (session clocks) and its drop-outs.
 double LogFrom() const{return LogFromClock;}
 double LogUntil() const{return LogUntilClock;}
 int32 LogDrops() const{return LogDropCount;}
 int32 VisitDropCount() const{return VisitDrops;}
 EPhase Phase() const{return P;}
 S47J::FObj Save() const;
 void Load(const S47J::FObj& O);
 void Reset(){*this=FS47ArrayOrbs();}
 void TestEvenings(int32 N){Evening=FMath::Clamp(N,0,100);}
 // What the player keeps (no kind named, nothing explained; Clock as "20:41").
 static FString CallerLine();
 static FString SeenRecord(const FString& Clock,const FString& Where,int32 Lights,bool bTruck);
 static FString CloseRecord(const FString& Clock);
 static FString TapeRecord(const FString& Clock,int32 Drops,const FString& Toward);
 static FString LogRecord(const FString& From,const FString& Until,int32 Drops);
 static FString ScorchRecord();
 static FString PlaceWords(const FString& PlaceId);
 static bool SelfTest(TArray<FString>& Lines);
private:
 EPhase P=EPhase::Off;
 int32 Evening=0,VisitNight=0,CallerNight=0,PassNight=0,PassTriedNight=0,ScorchNight=0,LogNight=0,StepNight=0;
 int32 VisitDrops=0,TapeHeard=0,LastDrop=0;
 double LogClock=-1,VisitFrom=-1,LogFromClock=-1,LogUntilClock=-1;
 int32 LogDropCount=0;
 bool bUp=false,bClosed=false,bTaped=false,bWasFled=false,bLogDone=false;
};
