#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
enum class ES47AlienKind : uint8;

// SCEN-CAIRN-20261121 (ALIEN_SCENARIOS_20261121, scenario E «Mannen på varden»; Tom 21 November: one scenario for each of them, on
// the farm's pattern). The silver man at the cairn on the rise (the seed's place: the cairn in most games, else the motel's lot or the
// highway pull-off north of SARO), weeks two and three, nights 8 to 21, from seven in the evening. A breather: never near, never
// dangerous, never a taking. Built of what is there: the man's own body (S47RoadGlimpse's "nordic", the prop glimpse_nordic, which the
// camera already claims as strange.nordic: FS47FreeformDirector::StrangeGroupOf), his chord (S47AlienKinds' Nordic signature: pure
// chords in true intervals that slowly go out of tune), the receiver's unusual take (it carries his chord on his nights: TakeKind), the
// field recorder (S47Tape), the cairn's top stone (S47LandCairn, ff:cairn:top), the dossier (Silver: SHAPE and TAPE; his file stops at
// MARKS, as Tom decided) and the attention (FS47Attention). His nights are the seed's (HisNight): not every night, at least one early.
// Its phases, on the farm's template:
//   1 forewarning  on his nights the receiver's unusual take is his chord (TakeKind); in the truck near the place the car radio falls
//                  into the same chord; the first time out there he stands off toward the place, dead still, pale.
//   2 signs        none of an animal's and none on the ground: where he stood the dust is undisturbed (that is the sign).
//   3 the man      he stands still, pale in the dark (Pale). Looked at, he holds a breath (HoldSeconds) and is gone; looked away from,
//                  he is gone too. Each time he comes back nearer (StandoffFor: 75 m, then 62, 52, 45), never within MinM (40 m); come
//                  at him and he is gone before that.
//   4 choices      photograph him (the claim strange.nordic: SHAPE on film); record (the field recorder running while he stands or
//                  the chord plays: TAPE; the receiver's take heard at the reel: TAPE, by the take's own rule); approach (gone; where
//                  he stood nothing, a record); move the cairn's top stone off and leave it (the next morning it is back on, set as it
//                  was: the only physical sign); leave him be (the night goes easier: their attention falls as an hour's quiet would).
//   5 consequences the night records (cairn_man_d<N>, cairn_near_d<N>, cairn_chord_d<N>, cairn_tape_d<N>, cairn_stone_d<N>,
//                  cairn_righted_d<N>), the dossier's tags (Silver SHAPE, TAPE), the photo claim through OPS as any strange frame.
// It never breaks the month's rules: no danger event is started, nothing is counted as met, nothing comes near (40 m at the least), so
// nights 1 to 4 (it is not even open before night 8), the night's one danger and the abduction gate are untouched.
// s47.scen.Cairn (1): 0 turns it off; the receiver's take and the figures are as before. Pure: no world. FS47Happenings
// (S47CairnPlay.cpp) measures, draws and keeps; -S47CairnTest (S47CairnTest.cpp) forces a night and logs each phase with pictures.
class SIGNAL47_API FS47Cairn
{
public:
 static constexpr int32 FirstNight=8,LastNight=21;
 static constexpr double FromHour=19.,UntilHour=29.5;       // the night's hours (FS47Happenings::NightHour: 24 is midnight)
 static constexpr float NightShare=.4f;                     // of the open nights, about this many are his (and one of 8 to 10 always)
 static constexpr double MinM=40;                           // never nearer the player than this
 static constexpr double AppearM=420;                       // he comes only when the player is this near the place
 static constexpr double SeenM=300;                         // seen by his own pale this far (FS47Happenings::SeenLit, LitOwn)
 static constexpr double HoldSeconds=4;                     // looked at, he holds this long (a photograph's while) and is gone
 static constexpr double LookAwaySeconds=.6;                // looked at and then away from this long: gone
 static constexpr double UnseenSeconds=200;                 // standing unseen this long, he goes (not counted)
 static constexpr double ComeBackSeconds=25;                // between one time and the next on a night
 static constexpr int32 MostPerNight=4;
 static constexpr double ChordM=260;                        // the car radio falls into his chord this near the place
 static constexpr double TapeSeconds=3;                     // the recorder running this long while he stands or the chord plays
 static constexpr double LeaveM=600;                        // seen, and then this far from the place: left be
 static constexpr double EaseSeconds=3600;                  // their attention falls as an hour's quiet would, once a night
 static constexpr double StoneAwayM=30,RightedAfter=29.5;   // the top stone left off from this far; set back from half past five
 static const TCHAR* const Places[3];
 static bool Enabled(); // s47.scen.Cairn
 // PHOTO-SNEAK-20261130 (Gruppe 2, 5; s47.sneak.CairnClose, 1): a player crouched with the lamp off (S47Sneak::LowAndDark, FIn's
 // bLowDark) may come to LowMinM before he goes (MinM otherwise) and he holds LowHoldSeconds looked at (HoldSeconds). His standoff
 // when he comes is as before. 0: as before.
 static constexpr double LowMinM=30,LowHoldSeconds=6;
 static bool SneakClose();
 static double MinFor(bool bLowDark,bool bRule){return bRule&&bLowDark?LowMinM:MinM;}
 static double HoldFor(bool bLowDark,bool bRule){return bRule&&bLowDark?LowHoldSeconds:HoldSeconds;}
 // SCEN-READABLE-20261121: his pale. A moonlight on him alone (the body's lighting channel, as the road glimpse's far beam): PaleCd at
 // PaleM from him, high on the player's side, times s47.scen.CairnPale (0: unlit as before). The ground and the sky are untouched.
 // PaleGlow: and his own pale, an unlit sheen added over his body (FS47Happenings::PropSheen), what reads at 75 m in the dark.
 static constexpr double PaleCd=900,PaleM=9,PaleGlow=.22;
 static double Pale();
 static FString PlaceFor(int32 Seed);
 static bool NightOpen(int32 Night){return Night>=FirstNight&&Night<=LastNight;}
 static bool HourOpen(double NightHour){return NightHour>=FromHour&&NightHour<UntilHour;}
 // His nights: the seed's draw, NightShare of the open nights and always one of nights 8 to 10.
 static bool HisNight(int32 Seed,int32 Night);
 // The receiver's unusual take on his nights carries his chord (s47.scen.Cairn on); otherwise the night's lean (S47AlienKinds::NightLean).
 static ES47AlienKind TakeKind(int32 Seed,int32 Night,ES47AlienKind Lean);
 // How far from the player he stands, the Sightings-th time he has been seen: far at first, nearer each time, never within MinM.
 static double StandoffFor(int32 Sightings);
 // Where he stands (road-local x, z): StandoffFor(Sightings) from the player on the line to the place (past it when the player is
 // nearer than that): nearer each time, never within MinM.
 static FVector2D StandAt(const FVector2D& Player,const FVector2D& Place,int32 Sightings);

 enum class EPhase : uint8 { Off, Waiting, Omen, Standing, Watched, Gone, Done };
 static const TCHAR* PhaseName(EPhase P);
 enum class EGone : uint8 { None, Held, LookedAway, Approached, Unseen, Ground };
 static const TCHAR* GoneName(EGone G);
 struct FIn
 {
  int32 Seed=0,Night=0;double Hour=0;
  bool bLive=false;          // the night's rules are live (a real game, or the test), not the first shift
  bool bForced=false;        // the test's night: his whatever the draw
  double PlaceM=1e9;         // road metres from the player to the place
  double FigureM=1e9;        // from the player to where he stands (when he stands)
  bool bOutside=false;       // on foot outdoors or in the truck (not inside a building)
  bool bGroundFree=true;     // nothing else holds the ground (no happening under way, no week's case)
  bool bSpotInView=false;    // where he would stand is in the player's view now (he comes only unseen)
  bool bSeen=false;          // he is seen now (in view, lit or against the sky, nothing in between)
  bool bRadioNear=false;     // in the truck with its radio on, within ChordM of the place
  bool bRecording=false;     // the field recorder running
  bool bLowDark=false;       // PHOTO-SNEAK-20261130: on foot, crouched with the lamp off
 };
 struct FOut
 {
  bool bAppear=false;        // once: he stands now, at StandAt (StandoffFor(Sightings()))
  bool bSeenNow=false;       // once a time: he was seen (the record, the dossier's SHAPE)
  EGone Gone=EGone::None;    // once: he is gone, and why
  double Chord=0;            // his chord on the car radio, 0 to 1
  bool bTape=false;          // once a night: he is on the field tape
  bool bEase=false;          // once a night: seen, then left be
 };
 FOut Step(double Dt,const FIn& In);
 // The cairn's top stone: off (CapOff over .5) or on, the player's distance from the cairn, the night's hour. Returns true once when it
 // was left off (the record), and Righted() true once when it is set back the next morning (the player away and not looking).
 bool StoneStep(int32 Night,double Hour,bool bOff,double CairnM,bool bCairnInView);
 bool RightNow() const{return bRightDue;}
 void Righted(int32 Night){RightedNight=Night;bRightDue=false;}
 EPhase Phase() const{return P;}
 bool Up() const{return bUp;}
 int32 Sightings() const{return SeenCount;}
 int32 FirstSeen() const{return FirstSeenNight;}
 int32 Tonight() const{return Times;}
 bool Taped() const{return TapedNight>0;}
 int32 StoneNight() const{return StoneOffNight;}
 int32 RightedOn() const{return RightedNight;}
 bool Approached() const{return bApproached;}
 S47J::FObj Save() const;
 void Load(const S47J::FObj& O);
 void Reset(){*this=FS47Cairn();}
 // What the player keeps (no kind named, nothing explained, the clock as "20:40").
 static FString PlaceWords(const FString& PlaceId);
 static FString SeenRecord(const FString& PlaceId,const FString& Clock,int32 Sightings,double Metres);
 static FString NearRecord(const FString& Clock,bool bDay);
 static FString ChordRecord(const FString& Clock);
 static FString TapeRecord(const FString& Clock);
 static FString StoneRecord(const FString& Clock);
 static FString RightedRecord(const FString& Clock);
 static bool SelfTest(TArray<FString>& Lines);
private:
 EPhase P=EPhase::Off;
 int32 StepNight=0,Times=0,SeenCount=0,FirstSeenNight=0,TapedNight=0,EasedNight=0,StoneOffNight=0,RightedNight=0;
 double UpFor=0,WatchFor=0,AwayFor=0,Cool=0,TapeFor=0;
 bool bUp=false,bWatched=false,bApproached=false,bSeenTonight=false,bStoneOff=false,bRightDue=false;
 void Down(FOut& O,EGone Why);
};
