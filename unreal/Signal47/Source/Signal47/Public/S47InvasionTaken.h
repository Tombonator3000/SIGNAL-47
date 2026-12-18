#pragma once
#include "CoreMinimal.h"

class US47Main;
class AS47Walker;
class FS47UfoPresentation;
class SWidget;
class SS47AwayOverlay;
class SS47InvasionTakenScreen;
struct FS47InvasionTakenSound;

// INVASION-ABDUCTION (Tom 16 Nov: «Til INVASION: når død, så blir man bortført og får bortføringsanimasjonene og svever mot
// UFO-en.»). At no health in INVASION the round's card waits while the player is taken, a short piece of what Freeform's time away
// (S47Abduction.h) does at its light, built from the same parts:
//   the fall     the time round the player goes slow (the bodies and the sparks, never the clock of the night), the craft comes
//                down out of the dark straight over them (FS47UfoPresentation, Freeform's own craft and its shadowed beam), and its
//                light strikes; the eyes go up into it
//   the lift     the eye rises off the ground towards the craft, turning slowly, the view breathing in and out; below, they have
//                all stopped where they stood, and look up (FS47DevWaves leans them back by LookUp)
//   the sound    Freeform's pressure bed and its low tone (37, 52.5, 74 Hz), the beep of 02:13, and a whine over them that climbs;
//                at the end everything is cut at once
//   the picture  the white light from above (SS47AwayOverlay, the time away's own), and over it the tape coming apart: tracking
//                bands, a rolling bar, snow, then white and snow (gentler with Calm flashes: no flicker at all)
//   then         the card (FS47DevWaves' own, restyled elsewhere); the view stays held up there, the white going to a dark snow,
//                until the next round puts the player back (End)
// The player has no control while it runs (no walk, no look, no trigger); ESC is the game's own pause, which holds the sequence
// where it is, and leaving INVASION from it ends it at once and gives everything back. Nothing of it is saved, and nothing of
// Freeform's time away (its count, its spots, its save) is touched.
class SIGNAL47_API FS47InvasionTaken
{
public:
 // ---- the plan (pure, tested) ----
 static constexpr double Seconds=6.2;      // from no health to the card
 static constexpr double FallEnd=.9, LiftEnd=5.2, WhiteFrom=4.3, WhiteFull=5.6;
 static constexpr double SlowTo=.22;       // how slow the world round the player goes
 static constexpr double RiseM=17.;        // how far up the eye is carried
 static constexpr double CraftHighM=46., CraftLowM=27., CraftWidthM=15.;
 struct FPlan
 {
  double TimeK=1;          // the world's pace round the player (1 as it was .. SlowTo)
  double Rise=0;           // metres the eye is over its height
  double Pitch=0;          // radians, up positive, added over the look the player had
  double Spin=0;           // radians of turn about up, added over the look
  double FovK=1;           // times the field of view (the distortion)
  double CraftK=0;         // 0 high in the dark .. 1 down over the player
  double Beam=0, NearWhite=0;
  double Light=0;          // the white light from above on the screen
  double Tape=0;           // how badly the tape is coming apart (0..1)
  double White=0;          // the white over everything at the end
  double Sound=0;          // the pressure's level (0..1)
  double Whine=0;          // the climbing whine's pitch, 0..1
  double LookUp=0;         // degrees they lean back to look up
  bool bCard=false;        // the card may come
 };
 static FPlan PlanAt(double T);

 explicit FS47InvasionTaken(US47Main* InM) : M(InM) {}
 ~FS47InvasionTaken();
 // Each step of INVASION while it runs (bDead: the round is at no health). Begins the sequence the first step at no health,
 // and is true while the card must wait.
 bool Step(double Dt, bool bDead, AS47Walker* W);
 // The sequence is on (from no health until End): the view is held up there.
 bool Busy() const { return bBegun; }
 // The card must still wait (taken, the white not yet whole).
 bool Holding() const { return bBegun && !bCardSaid; }
 // The world's pace round the player now (1 when not taken).
 double TimeK() const { return bBegun ? Plan.TimeK : 1.; }
 // How far they lean back to look up now (degrees; 0 when not taken).
 double LookUp() const { return bBegun ? Plan.LookUp : 0.; }
 // Over: the view, the legs, the screen and the sound given back (a new round, or INVASION left).
 void End();
 static bool SelfTest(TArray<FString>& Lines);

private:
 US47Main* M=nullptr;
 TWeakObjectPtr<AS47Walker> Walker;
 bool bBegun=false, bCardSaid=false, bCutDone=false;
 double T=0, After=0;
 FPlan Plan;
 // what is given back
 double Eye0=1.62, Move0=1, Yaw0=0, Pitch0=0;
 // the view the layer renders while taken
 double ViewYaw=0, ViewPitch=0;
 float ViewFov=1.f;
 bool bLayer=false, bUnderHud=false;
 TFunction<bool(double, double&, double&, float&)> PrevLayer;
 const void* PrevLayerOwner=nullptr; // GLANCE-20261130: AS47Walker::ViewLayerOwner, given back with the layer
 FVector Feet=FVector::ZeroVector;
 TUniquePtr<FS47UfoPresentation> Craft;
 TSharedPtr<SWidget> Screen;
 TSharedPtr<SS47AwayOverlay> Light;
 TSharedPtr<SS47InvasionTakenScreen> Tape;
 TSharedPtr<FS47InvasionTakenSound> Sound;
 void Begin(AS47Walker* W);
 void Apply(double Dt, AS47Walker* W);
 void SoundOn();
 void SoundStep();
 void SoundCut();
};
