#pragma once
#include "CoreMinimal.h"

// FIGURE-LIFE-20261122 (master plan 22 November, lane B4: «J to N get life by code (Flatwoods hover, visor light, sway) under the animation
// rule»; the animation rule, Tom 12 November: mechanical motion by code, locomotion only from real motion retargeted, a later step). Tom's
// five static Tripo figures (S47Tripo5) in scenarios J to N stood as cut-outs: posed where the scenario put them, still. This is the life
// laid over that pose by code, nothing else of the scenario changed:
//   the breath     a scale pulse of BreathMin to BreathMax (the seed's, per figure) every BreathMinS to BreathMaxS seconds, mostly across
//                  the chest and a little in height, quicker in than out; no two figures in step (each its own amplitude, period, phase)
//   the sway       a slow lean about the feet, fore and aft and side to side on two periods that never meet, under a degree or so
//   the turn       to its interest (the scenario's own target: the player, the truck, the eye at a window) never faster than its TurnDegPerS,
//                  and a slow drift of the look about it; one step never longer than StepMax (the d173 lesson: a hitch never swings it round)
//   the hover      the one that hovers (Flatwoods, M) bobs slowly HoverMin to HoverMax over what the scenario already floats it at
//   the glide      a move between two points (Pascagoula's step in a cut of the lamp, Petare's dash for the brush) is followed by the drawn
//                  feet critically damped: it sets off from still and comes to rest, never a pop, leaning a little into the way it goes; a
//                  jump farther than CutM in one step is a cut (the truck's side, a window to another) and is drawn there at once
//   its light      FPose::Breath and FPose::Clock for a light of its own: the visor's glint (J) swells and wavers, the face's red light (M)
//                  swells with the breath, the eyeshine (N) blinks as S47EyeGlint's dots do (S47EyeGlint::BlinkK)
// Worked out at most Hz times a second per figure, in the scenario's own tick, only while the figure is shown and the eye is within NearM;
// farther off, hidden, or with s47.scen.Life 0, the scenario draws it exactly as before (FLife is not stepped: no cost). Between two steps a
// figure that stands is not posed again; one that moves (the scenario's own motion, or a glide) is drawn where it is now, as before.
// Pure: no world. The drawing is FS47Happenings::PoseLife and the scenarios' own (S47GradePlay, S47PumpPlay, S47SiegePlay, S47RedHillPlay,
// S47HaulroadPlay). Nothing of it is saved: a figure begins again from its still pose whenever it is shown (the life comes up over WakeS).
namespace S47FigureLife
{
 enum class EKind : uint8 { Quarouble, Pascagoula, Kelly, Flatwoods, Petare, Count };
 inline constexpr double BreathMin=.005,BreathMax=.015;  // the breath's pulse each way, a share of the size
 inline constexpr double BreathMinS=3.,BreathMaxS=5.;    // its period
 inline constexpr double HoverMin=.03,HoverMax=.06;      // a hoverer's own bob each way, metres
 inline constexpr double Hz=30.;                          // worked out at most this often
 inline constexpr double StepMax=.5;                      // one step never covers more than this (d173: TurnToward's half second)
 inline constexpr double NearM=120.;                      // alive with the eye this near; farther, drawn as before
 inline constexpr double WakeS=1.5;                       // shown, the life comes up from still over this long (never a pop)
 struct FTune
 {
  double SwayDeg=.8,SwayS=7.;          // the sway each way about the feet, and its period (each figure's own, .8 to 1.25 of it)
  double WanderDeg=1.5,WanderS=11.;    // the slow drift of its look about its interest
  double TurnDegPerS=30.;              // the turn to its interest, at most this fast
  bool bHover=false;double HoverS=7.;  // a hoverer's own bob (HoverMin to HoverMax, the seed's), its period
  double GlideW=0;                     // the drawn feet follow, critically damped, this stiff (rad/s); 0: drawn where the scenario has it
  double CutM=1.;                      // farther than this in one step: a cut, drawn there at once and facing its interest
  double LeanDegPerMps=0,LeanMaxDeg=0; // the lean into the way it goes
  double BreathUp=.4;                  // the share of the breath that is height (the rest across)
 };
 SIGNAL47_API const FTune& TuneOf(EKind K);
 SIGNAL47_API bool Enabled(); // s47.scen.Life
 // Alive now: the switch (Enabled, read once a frame by the caller), the figure shown, the eye within NearM. Otherwise the caller draws it
 // exactly as before and calls FLife::Reset.
 inline bool Live(bool bSwitch,bool bShown,double EyeM){return bSwitch&&bShown&&FMath::IsFinite(EyeM)&&EyeM<NearM;}
 // A seed for one figure: the game's, the kind's and its slot (two at the siege, three on the haul road), so that none is in step.
 SIGNAL47_API uint32 SeedFor(int32 GameSeed,EKind K,int32 Slot);
 // The turn toward Want (radians) by at most DegPerS for Dt, Dt held to StepMax (FS47Grade::TurnToward's rule).
 SIGNAL47_API double TurnToward(double Yaw,double Want,double Dt,double DegPerS);
 // The turn about the up axis (three-space: y up), and the figure's turn with a tilt over it (as FS47Happenings::PoseProp turns).
 inline FQuat Ry(double Yaw){return FQuat(FVector(0,1,0),Yaw);}
 struct FPose
 {
  FVector Foot=FVector::ZeroVector; // drawn here (three-space, metres)
  double Yaw=0;
  FQuat Tilt=FQuat::Identity;       // the sway, the lean and the scenario's own tilt, about the feet
  FVector Scale=FVector(1);         // the breath (y up), about the feet
  double Breath=0;                  // the breath now, -1 to 1 (0 at rest)
  double Clock=0;                   // its own seconds since it was shown
  FQuat Turn() const{return Tilt*Ry(Yaw);}
  // A point of the figure's own frame (x across, y up, z toward its face) where it is drawn now.
  FVector On(const FVector& Local) const{return Foot+Turn().RotateVector(Local*Scale);}
 };
 class SIGNAL47_API FLife
 {
 public:
  // The figure's kind and seed; set again only when either changes (the seed's numbers are worked out then, not each frame).
  void Use(EKind K,uint32 InSeed);
  bool Ready() const{return bInit;}
  // Hidden, far or switched off: the next Step starts it again where the scenario has it, still, facing its interest.
  void Reset(){bInit=false;Last=0;}
  // One frame: where the scenario has its feet (three-space), the way it wants to face, the scenario's own tilt (a rear, a jolt; identity).
  // True when the pose changed and the caller should pose it now; between life steps a standing figure is not posed again.
  bool Step(double Dt,const FVector& Foot,double WantYaw,const FQuat& Tilt=FQuat::Identity);
  const FPose& Pose() const{return Out;}
  double Stepped() const{return Last;}          // the seconds the life step of this frame covered (0: none this frame)
  int32 Steps() const{return Count;}
  double Speed() const{return FMath::Sqrt(Vel.X*Vel.X+Vel.Z*Vel.Z);} // the drawn feet's speed over the ground (three-space x, z), m/s
  double Yaw() const{return YawNow;}             // the capped turn (without the drift of the look)
  double Lean() const{return LeanNow;}           // degrees
  // The seed's numbers (the self-test reads them).
  double BreathAmp() const{return BAmp;}
  double BreathPeriod() const{return BPer;}
  double BreathPhase() const{return BPh;}
  double HoverAmp() const{return HAmp;}
  const FTune& Tune() const{return T;}
 private:
  FTune T;EKind Kind=EKind::Count;uint32 Seed=0;bool bSet=false;
  double BAmp=.01,BPer=4,BPh=0,SPer=7,SPh=0,SPh2=0,WPer=11,WPh=0,HAmp=0,HPer=7,HPh=0;
  bool bInit=false;
  FVector Pos=FVector::ZeroVector,Vel=FVector::ZeroVector,Base=FVector::ZeroVector;
  FQuat BaseTilt=FQuat::Identity;
  double YawNow=0,Acc=0,Clock=0,Last=0,LeanNow=0;
  int32 Count=0;
  // The life's own offsets at the last step (held between steps).
  double HoverNow=0,WanderNow=0,BreathNow=0,PitchNow=0,RollNow=0;
  FPose Out;
  void Compose(const FVector& Feet);
 };
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
