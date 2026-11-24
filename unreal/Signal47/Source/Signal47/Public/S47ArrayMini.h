#pragma once
#include "CoreMinimal.h"
class US47Audio;

// ARRAY-MINI-20261120 (Tom, 20 Nov: "lag minigame av at man fikser arrays, så det ikke bare er å trykke en knapp"). The repair at an
// open junction box as five small jobs done by hand, 20 to 60 s each, instead of a timed button. Pure rules here (no world): the world
// (S47ArrayMiniWorld.cpp) draws the open box, plays the sounds and spends the parts. s47.array.MiniGames 1 (default); 0 is the timed
// buttons of ARRAY-WORK as before.
//
//   FUSE    six holders. The continuity tester's lamp lights on a good fuse and stays dark on a blown one. Pull the blown ones by hand,
//           push new ones in. Pulling a good, live fuse arcs: a flash, a bang, four seconds lost.
//   RELAY   the branch breaker OFF first (working on a live socket arcs). Unclip the burnt relay, pull it, take a new one, turn it until
//           its key notch faces the socket's, push it in, breaker ON: the clack.
//   SPLICE  four colour-coded wire ends on each side, some with a stripe. Join each pair by colour and crimp the joint, then power on. A
//           wrong pair shows there: sparks, the dish judders the wrong way, the wrong joints are cut out again.
//   MOTOR   four bolts undone in cross order (the bolt opposite next; the wrong order binds the motor on its studs and they go back
//           tight), the old motor out, the hand crank turned until the shaft key stands at the slot, the new motor seated, bolted in
//           cross order again.
//   PEAK    after the movement test: the azimuth trim dragged until the signal meter's needle and the tone peak, held in the narrow
//           green band for two seconds.
//
// A canvas of CanvasW x CanvasH units; everything the hand can touch is a hot spot (a box on it with an id). The mouse presses a spot;
// the keyboard walks the spots (left/right) and presses the chosen one (space, enter, E); R or the wheel turns the relay; in PEAK
// left/right trims. Nothing here is saved: a job left half done starts again (the parts already fitted stay fitted, the world counts them).
//
// Round 2 (Tom, 20 Nov: match the GPT 1986 photo): s47.array.MiniLook 1 (default) draws the jobs on a photograph of the open cabinet,
// with the hot spots where the parts are on it (PhotoView: the piece of the photo a job looks at, the canvas laid over it); 0 is the
// drawn box of round 1. The rules are the same in both; only where the spots lie differs (FGame::bPhoto).
namespace S47ArrayMini
{
 SIGNAL47_API bool On(); // s47.array.MiniGames
 SIGNAL47_API bool Photo(); // s47.array.MiniLook
 enum class EGame : uint8 { None, Fuse, Relay, Splice, Motor, Peak };
 SIGNAL47_API EGame GameFor(const FString& Item); // fuse, relay, splice_kit, drive_motor
 SIGNAL47_API const TCHAR* Title(EGame G);
 SIGNAL47_API const TCHAR* Keys(EGame G); // the one line of help under the box
 constexpr double CanvasW=900,CanvasH=480;
 // the photo look: the meter's place on the canvas (its picture is drawn MeterH high from MeterX,MeterY)
 constexpr double MeterX=98,MeterY=20,MeterH=440;
 SIGNAL47_API FBox2D PhotoView(EGame G); // in the photo's pixels (1672 x 941), the canvas's shape
 constexpr double ArcLock=4.0,BindLock=2.0,ClunkLock=1.2,SpliceLock=3.0,PeakHold=2.0,PeakBand=.022,CrankRate=150,CrankTap=3,KeyWindow=10;

 enum class EKey : uint8 { Left, Right, Act, Turn };
 // What an action asks of the world. Sound: Name is one of Make's, at Gain and Rate. Tone: PEAK's tick, Rate the signal 0 to 1.
 // Fail: something went wrong (bLoud: an arc, heard across the field). Judder: the dish jerks the wrong way. Fit: a part went in.
 enum class EEvent : uint8 { Sound, Tone, Fit, Fail, Judder, Done, Step }; // Step: a step of the short job done (QUICK-REPAIR)
 struct FEvent { EEvent Kind=EEvent::Sound; FString Name; float Gain=1.f,Rate=1.f; bool bLoud=false; double Seconds=0; }; // Seconds: what a Fail costs
 struct FHot { FBox2D Box=FBox2D(ForceInit); int32 Id=0; bool bHold=false; };
 struct FSpark { FVector2D At=FVector2D::ZeroVector,Vel=FVector2D::ZeroVector; double Life=0; };

 // hot spot ids
 constexpr int32 FuseTester=10,FuseHand=11,FuseNew=12;          // FUSE: 0 to 5 the holders
 constexpr int32 RelayBreaker=0,RelayTray=10;                   // RELAY: 1.. the sockets
 constexpr int32 SpliceJoint=8,SplicePower=12;                  // SPLICE: 0 to 3 left ends, 4 to 7 right ends, 8 to 11 the joint of left end 0 to 3
 constexpr int32 MotorBody=4,MotorCrank=5;                      // MOTOR: 0 to 3 the bolts, clockwise from top left
 constexpr int32 PeakTrack=0;                                   // PEAK

 class SIGNAL47_API FGame
 {
 public:
  // Units: the parts this job fits (FUSE: the blown fuses, RELAY: the burnt relays; SPLICE and MOTOR one; PEAK none). bPart false: the
  // job takes no part (a cut feed twisted back). bLoose: RELAY's burnt relay already hangs unclipped (pulled by a hand).
  void Begin(EGame InGame,int32 InUnits,uint32 InSeed,bool bPart=true,bool bLoose=false,bool bInPhoto=false);
  // The world's side of a part going in: true when one was in the pouch and is now spent. Unset: always true.
  TFunction<bool()> TakePart;

  // ---- input ----
  void Down(const FVector2D& P); // the pointer pressed at a canvas point
  void Move(const FVector2D& P);
  void Up();
  void Key(EKey K,bool bDown);
  void Tick(double Dt);
  // The next right thing, done through Down/Up/Key as a hand would (for the tests). False when there is nothing left to do.
  bool Auto();

  // ---- QUICK-REPAIR-20261124 (Tom, 24 Nov: "combine the mini-game with the simplification"): the short job ----
  // Steps>0 (s47.loop.RepairSteps): the job is Steps actions on the drawn box, each a real step of the work on this part
  // (S47ArrayWork::HandStep: the motor's bolts out, the motor lifted out, the new one seated on its key, bolted and reconnected; the
  // fuses tested, the dead ones pulled, new ones pushed home, the row tested; the relay's breaker off, the burnt one pulled, the new one
  // seated, breaker on; the cut feed stripped, twisted by colour, crimped, powered). Only the spot the next step is done on answers;
  // nothing goes wrong and nothing is spent here (the world spends the part as the swap time runs) and the box never finishes by
  // itself: the world closes it when the work is in. bWorking (the world sets it each frame) holds the hands while the step's share of
  // the swap time runs, WorkK its progress 0..1. Each step done is an EEvent::Step. BeginShort after Begin: Done steps already done
  // (a job resumed after Esc or Continue), the box drawn as they left it.
  void BeginShort(int32 InSteps,int32 Done);
  int32 Steps=0,StepsDone=0;bool bWorking=false;double WorkK=0;
  bool ShortAll() const { return Steps>0&&StepsDone>=Steps; }
  int32 ShortPhase(int32 Step) const; // 0..3: which of the four real steps the Step-th action is
  TArray<int32> ShortSpots() const;   // the spots the next step is done on

  // ---- state, read by the drawing and the tests ----
  EGame Game=EGame::None;
  int32 Units=0,Fitted=0,Fails=0,Sel=0,Held=-1,Hover=-1;
  bool bDone=false,bNeedsPart=true,bNoPart=false,bPhoto=false;
  double Age=0,Lock=0,Flash=0,Shake=0,DoneFor=0,Judder=0;
  FVector2D FailAt=FVector2D::ZeroVector; // where the last arc jumped (canvas)
  FString Line;       // what the hand just learned, or what to do
  int32 Tone=0;       // Line's tone: 0 plain, 1 good, -1 bad
  TArray<FEvent> Events;
  TArray<FSpark> Sparks;
  TArray<FHot> Hots() const;
  FBox2D BoxOf(int32 Id) const;
  bool Done() const { return bDone; }
  // FUSE
  uint8 Fuse[6]={0,0,0,0,0,0}; // 0 good, 1 blown, 2 empty holder, 3 new
  int32 Tool=1;                // 0 the bare hand (pull), 1 the tester, 2 a new fuse
  int32 LampAt=-1;double Lamp=0;bool bLampLit=false;
  uint8 Known[6]={0,0,0,0,0,0}; // what the tester has said of each: 0 not touched, 1 good, 2 dead (a chalk mark under it)
  // RELAY
  bool bBreaker=true,bHand=false;int32 HandRot=0;
  uint8 Sock[3]={0,0,0};       // 0 burnt and clipped, 1 unclipped, 2 empty socket, 3 new, seated and pulled in (counted), 4 new and seated, the breaker still off (not counted yet)
  uint8 SockKey[3]={0,0,0};    // where each socket's key is: quarter turns
  // SPLICE
  uint8 WireL[4]={0,0,0,0},WireR[4]={0,0,0,0}; // colour ids (ColourOf)
  int32 Join[4]={-1,-1,-1,-1};  // the right end each left end is twisted to
  bool Crimp[4]={false,false,false,false};
  int32 PickL=-1;
  // MOTOR
  int32 Phase=0;               // 0 undo the bolts, 1 lift the old motor out, 2 crank and seat, 3 bolt down
  bool Bolt[4]={false,false,false,false}; // done in this phase
  int32 BoltOrder[4]={-1,-1,-1,-1},BoltCount=0;
  double Shaft=0;              // degrees from the slot
  double Bind=0;
  // PEAK
  double Trim=.5,Peak=.5,HoldFor=0,ToneIn=0,Wobble=0;
  int32 Nudge=0;               // -1, 0, 1 while a key is held
  double Signal() const;       // 0 to 1 at the trim
  bool InBand() const;
  FVector2D TrackPoint(double T) const; // the canvas point of the trim at T (0 to 1)
  static FLinearColor ColourOf(int32 Wire,bool& bStripe);
  static bool CrossOk(const int32* Order,int32 Count); // MOTOR: the order so far is a cross order
 private:
  uint32 Rng=1;
  double Rand();
  int32 RandInt(int32 N);
  void Act(int32 Id);
  void Say(const FString& Text,int32 InTone=0){Line=Text;Tone=InTone;}
  void Sound(const TCHAR* Name,float Gain=1.f,float Rate=1.f){FEvent E;E.Name=Name;E.Gain=Gain;E.Rate=Rate;Events.Add(E);}
  void Fail(bool bLoud,double LockFor,const FString& Text,const FVector2D& At);
  void Finish(const FString& Text);
  bool Take();
  void ActFuse(int32 Id);
  void ActRelay(int32 Id);
  void ActSplice(int32 Id);
  void ActMotor(int32 Id);
  void TrimTo(double X);
  void Press(int32 Id); // (Auto) Down and Up at the middle of a spot
  void ActShort(int32 Id);
  void ShortState(int32 Real); // the box as that real step leaves it
  FString ShortPrompt() const;
 };

 // ---- the sounds, made (and exported with -S47ExportSounds) ----
 // "tester" the continuity tester's buzz, "dead" its dull click on a blown fuse, "pull" a fuse or relay out of its clips, "push" one
 // pressed home, "breaker" the branch breaker thrown, "clack" a relay pulling in, "clip" a retaining clip sprung, "clunk" a part that
 // will not seat, "twist" two wire ends twisted, "crimp" the crimping pliers, "ratchet" a bolt on the ratchet, "bind" the motor binding
 // on its studs, "crank" one click of the hand crank, "heave" the motor lifted, "lock" PEAK held: two rising tones.
 SIGNAL47_API const TArray<const TCHAR*>& SoundNames();
 SIGNAL47_API TArray<float> Make(const FString& Name,float Hz);
 SIGNAL47_API FString Synth(US47Audio* A,const TCHAR* Name); // the buffer's key ("arm:<name>"), made once on that audio

 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
