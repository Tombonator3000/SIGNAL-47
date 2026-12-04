#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"

// SCEN-CATTLEGUARD-20261121 (ALIEN_SCENARIOS_20261121, scenario B «Veikanten ved ferista»; Tom 21 November: one scenario for each of
// them, on the farm's pattern). The road's low one at the cattle guard on the highway (the seed's place: road:cattle_guard most games,
// else road:turnoff or road:pullout_south), week one, nights 3 to 7, from midnight to two: a glimpse, never contact. Built of what is
// there: the road glimpse (S47RoadGlimpse, its crawler body and its prints in fours), the truck's trouble (the lamps' soft blink), the
// truck radio and 1420's caller, the happenings' props and sites, the dossier (S47Dossier), the photo claims (strange.crawler) and the
// attention (FS47Attention). Its phases, on the farm's template:
//   1 forewarning  from night 3, 1420's caller in the evening («something on the cattle guard»); on the drive there a dead coyote on the
//                  shoulder at the place and cattle along the fence all turned to the road (from dusk); in the hour, coyotes across the
//                  road ahead of the truck, running from its side; nearer, the truck radio's hiss goes to a double beat like a heart,
//                  louder as the truck comes on, and the lamps sag for half a second.
//   2 the glimpse  60 to 120 m ahead, at the place, something low and pale on four crosses in the lights, slower than a road glimpse,
//                  stops low on the crown turned to the truck, and is off the far shoulder before the truck can come up (lit 1.5 s at
//                  the least at highway speeds). Never near: it is gone within 45 m (S47RoadGlimpse::GoneWithinM).
//   3 choices      photograph it in the lights (the claim strange.crawler: SHAPE in the low one's file); stop and walk the shoulder with
//                  the lamp (the prints in fours: GROUND; a pale strand caught on the fence wire); drive on (the prints are there the
//                  next day, until eight in the evening); sit with the engine running near the place (the beat swells; from night 5
//                  their attention rises, the low one's own); record it (the field recorder running in the cab while the beat plays:
//                  TAPE).
//   4 consequences the night records (cattle_guard_*_d<N>, road_glimpse_d<N>, road_tracks_d<N>), the dossier's tags (Low: SHAPE, GROUND,
//                  ANIMALS, TAPE), the claim paid through OPS as any strange frame, the attention (never before night 5).
// It never breaks the month's rules: no danger at all (no danger event is started, no visit is drawn, nothing is counted as met), so
// nights 1 to 4 stay without danger, the night's one danger is not spent, and nothing comes near before 22 (its hours are 24 to 26).
// s47.scen.CattleGuard (1): 0 turns it off; the road glimpse is as before. Pure: no world. FS47Happenings (S47CattleGuardPlay.cpp)
// measures, draws and keeps; -S47CattleGuardTest (S47CattleGuardTest.cpp) forces a night and logs each phase with a picture.
class SIGNAL47_API FS47CattleGuard
{
public:
 static constexpr int32 FirstNight=3,LastNight=7,AttentionFrom=5;
 static constexpr double FromHour=24.,UntilHour=26.;          // the night's hours (FS47Happenings::NightHour: 24 is midnight)
 static constexpr double SignsFrom=19.6,SignsUntil=29.5;      // the dead coyote and the turned cattle, from dusk to half past five
 static constexpr double CallerFrom=20.,CallerUntil=23.75;    // 1420's caller, the evenings from night 3, until heard
 static constexpr double CoyotesAtM=380,CoyoteAheadM=90;      // the coyotes cross CoyoteAheadM ahead of the truck when it is this far from the place
 static constexpr double OmenFromM=560,DipAtM=300;            // the radio's beat from this far ahead; the lamps sag once at DipAtM
 static constexpr double CrossMaxM=120,CrossMinM=60; // approach to the marked crossing
 static constexpr double Slow=1.6;                            // its crossing's time against the road glimpse's low one
 static constexpr double LitAtLeast=1.5;                      // seconds in the lights, enough for a photograph
 // SCEN-READABLE-20261121 (Tom, 21 November: «A deer. It was a deer.»): it runs out keeping pace with the truck PaceM ahead, in the
 // near throw of the lights, stops on the crown turned to the truck until the truck is LookEndM off (LookFor), its eyes and its
 // hide catching the lights (Sheen times the far beam), and goes off the far shoulder Bolt times as fast.
 // NearM: cutoff for this scenario once the truck closes in. The pacing distance is 48 m.
 static constexpr double PaceM=48,LookEndM=38,Bolt=3.5,Sheen=6,NearM=26,SheenGlow=.3;
 static double LookFor(double Speed);
 static constexpr double IdleNearM=110,IdleSeconds=20;        // the engine running this near the place, this long, after it crossed
 static constexpr double AfterHours=1.5;                      // what it left is watched for this long after the crossing
 static constexpr double TapeSeconds=3;                       // the recorder running this long while the beat plays
 // SNEAK-REST-20261204 (s47.scen.SneakRest; FIn::SeenK): out of the cab by the idling truck, crouched with the lamp off at a creep, the
 // beat swells after IdleSeconds over the share (S47Sneak::ScenNoticeDt: about 33 s, not 20). A share of 1: IdleSeconds to the bit.
 static double SwellAfter(double SeenK);
 static const TCHAR* const Places[3];
 // The game's place for it (the seed's: the cattle guard in about three of five games), and the road-local side (+1 east, -1 west)
 // it comes from. Fixed for the game, so that the dead coyote and the cattle are where it comes.
 static FString PlaceFor(int32 Seed);
 static double SideFor(int32 Seed);
 static bool Enabled(); // s47.scen.CattleGuard
 static bool NightOpen(int32 Night){return Night>=FirstNight&&Night<=LastNight;}
 static bool HourOpen(double NightHour){return NightHour>=FromHour&&NightHour<UntilHour;}
 static bool SignsHour(double NightHour){return NightHour>=SignsFrom&&NightHour<SignsUntil;}
 static bool CallerHour(double NightHour){return NightHour>=CallerFrom&&NightHour<CallerUntil;}
 // How far ahead of the place it starts so it reaches the crown at the marked crossing.
 static double StartAtM(double Speed);
 // Points of attention for sitting there with the engine running: none before AttentionFrom, then 3 to 6 by Roll.
 static int32 AttentionFor(int32 Night,float Roll);
 // The coyotes' road-local x at Age (from Side*12 to -Side*12, 9 m/s), and whether they are still on their way.
 static double CoyoteX(double Side,double Age,bool* bOn=nullptr);

 enum class EPhase : uint8 { Off, Waiting, Signs, Omen, Crossing, After, Done };
 static const TCHAR* PhaseName(EPhase P);
 struct FIn
 {
  int32 Night=0;double Hour=0;       // the night and its hour (19 to 30)
  bool bLive=false;                  // the night's rules are live (a real game, or the test), not the first shift, the switch on
  bool bDriving=false;double Speed=0;// at the wheel on the highway, and how fast
  double AheadM=-1e9;                // road metres from the truck to the place, the way it goes (negative: behind, or not on the highway)
  bool bGroundFree=true;             // nothing else holds the ground (the crossing is one of the happenings)
  bool bIdleNear=false;              // the engine running, the truck stopped within IdleNearM of the place (in it or out of it)
  bool bRecording=false;             // the field recorder running in the cab or near the truck
  double SeenK=1;                    // SNEAK-REST-20261204: how plainly it makes out the person by the idling truck (S47Sneak::RestSeen;
                                     // 1 in the cab, standing, lit, faster than a creep, or s47.scen.SneakRest 0: as before)
 };
 // What to do now; each one-shot true once.
 struct FOut
 {
  bool bSigns=false;   // the dead coyote and the cattle turned to the road stand there
  bool bCoyotes=false; // once: the coyotes across the road ahead
  double Beat=0;       // the radio's double beat, 0 to 1 (0: none)
  bool bDip=false;     // once: the lamps sag for half a second
  bool bCross=false;   // once: the crossing, now, AheadM ahead
  bool bSwell=false;   // once: the beat swells (the engine running near the place after)
  int32 Attention=0;   // once: points to add (the low one's)
  bool bTape=false;    // once: the beat is on the tape
  double LateS=0;      // with bSwell: the real seconds it took, when a body low and dark made it come later (0: as before)
 };
 FOut Step(double Dt,const FIn& In,float Roll);
 // The crossing ended (FS47Happenings road_glimpse) at this hour of the night: seen or not. Seen, the scenario is done for the
 // game; unseen, its prints are still there and it may come again another night of the week. Refused: the happenings could not start
 // it (the rhythm, the lights): it may be asked again while the truck is still short of the place.
 void Crossed(bool bSeen,int32 InNight,double Hour);
 void CrossRefused(){bCrossAsked=false;}
 // The caller was heard on 1420 (once a game).
 void CallerHeard(int32 Night){CallerNight=Night;}
 bool CallerDue(int32 Night,double Hour) const{return CallerNight==0&&NightOpen(Night)&&CallerHour(Hour);}
 EPhase Phase() const{return P;}
 int32 Done() const{return DoneNight;}
 int32 Caller() const{return CallerNight;}
 bool CoyotesSeen() const{return bCoyotesSeen;}
 void SawCoyotes(){bCoyotesSeen=true;}
 bool Idled() const{return bIdled;}
 bool Taped() const{return bTaped;}
 int32 CrossNight() const{return CrossedNight;}
 double CrossHour() const{return CrossedAt;}
 bool CrossAsked() const{return bCrossAsked;}
 S47J::FObj Save() const;
 void Load(const S47J::FObj& O);
 void Reset(){*this=FS47CattleGuard();}
 // What the player keeps (no kind named, nothing explained, the clock as "00:40").
 static FString CallerLine(const FString& PlaceId);
 static FString PlaceWords(const FString& PlaceId); // "the cattle guard on the highway"
 static FString SignsRecord(const FString& PlaceId,const FString& Clock);
 static FString CoyotesRecord(const FString& Clock);
 static FString BeatRecord(const FString& Clock,bool bSwelled);
 static FString IdleRecord(const FString& PlaceId,const FString& Clock);
 static FString StrandRecord(const FString& Clock,bool bDay);
 static FString TapeRecord(const FString& Clock);
 static bool SelfTest(TArray<FString>& Lines);
private:
 EPhase P=EPhase::Off;
 int32 StepNight=0,DoneNight=0,CallerNight=0,CrossedNight=0;
 double CrossedAt=-1,IdleFor=0,TapeFor=0,IdleReal=0;
 bool bCoyotes=false,bDipped=false,bCrossAsked=false,bIdled=false,bTaped=false,bCoyotesSeen=false,bSwelled=false;
};
