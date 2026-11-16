#pragma once
#include "CoreMinimal.h"
#include "S47AlienKinds.h"
#include "S47CreatureClips.h"

// ALIEN-AI-20261116 (Tom 16 November: «Vi må utvikle AI-en så den blir smartere og bruker mer av animasjonene» and «Fiende-AI-en må
// også kunne brukes i normalt spill»). One brain for the figures, apart from any body or world: what a body perceives goes in (FSense,
// only what it could see or hear: the player's lamp, how dark it stands, a shot, the player's gun down), its state and what it wants
// come out (FIntent: a heading, a pace, how low it keeps, a clip to play, whether it may touch). The owner moves the body, steers it
// round what stands in the way, and draws it.
//
// Two uses. INVASION (the wave shooter, S47DevWaves) lets it come for the player, each kind its own way: the small ones from cover to
// cover, the Pale One round the side in a weave, the Tall One standing in the dark until the gun goes down, the crab low and fast, the
// Nordics in a group that closes round, the Cosmic one that is not where you looked. FREEFORM (behind -S47AlienAI until it is tried)
// never lets it touch: it watches, keeps low, slips away and is gone (Tom's rule: frighten, never catch or kill without warning).
//
// The death is here too: a real clip where the model has one (FS47ClipBank: Fall), else a collapse in code (the knees go, it goes over,
// lies, and only then thins away); never simply gone. -S47AlienAIDebug draws each one's state and goal over its head.
namespace S47AlienAI
{
 enum class EKind : uint8 { Small, Pale, Tall, Crab, Nordic, Cosmic, Num };
 enum class EState : uint8 { Lurk, Watch, Stalk, Flank, Cover, Ambush, Encircle, Rush, Attack, Recoil, Flee, Vanish, Dead, Num };
 enum class EUse : uint8 { Invasion, Freeform };
 // How the kind is drawn: a skinned Tripo body with clips, the Pale One on all fours, or a figure baked in a pose (no rig).
 enum class EBody : uint8 { Skinned, Crab, Statue };

 struct FProfile
 {
  const TCHAR* Name;
  EBody Body;
  double Height, Radius;   // metres
  double Pace;             // times the wave's speed
  int32 Health, Score;
  double SightM, HearM;    // a lit player is seen this far (a dark one at DarkSight of it), a shot heard this far
  double Zig;              // how much it weaves (0..1)
  double Flank;            // how far round it goes while far (radians)
  double Cover;            // how readily it goes from cover to cover (0..1)
  double Ambush;           // how long it will stand in the dark and wait (seconds; 0: never)
  double Group;            // how much it keeps with its own and closes round together (0..1)
  double Low;              // how low it runs (0..1)
  double RushM;            // from this near it comes straight in
  ES47Clip Death, Hit, Attack, Watch;
 };
 inline constexpr double DarkSight=.45, LungeTimes=1.12, TouchReach=1.1, WatchKeepM=9., FreeformNearM=7.;
 SIGNAL47_API const FProfile& Profile(EKind K);
 SIGNAL47_API EKind FromAlienKind(ES47AlienKind K);
 SIGNAL47_API const TCHAR* KindName(EKind K);
 SIGNAL47_API const TCHAR* StateName(EState S);

 // What the body knows this step (metres, radians in the three-space ground plane: atan2(dz, dx)).
 struct FSense
 {
  double Dist=100;          // to the player
  double Face=0;            // the heading to the player
  double PlayerLook=0;      // how squarely the player looks at it: 0 away .. 1 straight at it
  double Light=0;           // how lit it stands: 0 dark .. 1 in the lamp's cone
  double PlayerLit=1;       // how plain the player is to see: 1 with the lamp on, less in the dark
  double Noise=0;           // the player's noise now (a shot 1), 0..1
  bool bReloading=false;    // the player's gun is down (a reload, or empty)
  bool bCanSee=true;        // nothing stands between it and the player
  int32 Allies=0;           // of its own kind out, alive and within 14 m
  int32 Index=0;            // its place among its own (spreads a group round)
  double HealthK=1;         // what is left of it
  bool bStruck=false;       // hit this step
  bool bCover=false;        // something to stand behind towards the player (a car, a house, a rock), CoverHeading/CoverDist away
  double CoverHeading=0, CoverDist=0;
 };
 struct FBrain
 {
  EState State=EState::Lurk;
  double StateT=0, Aware=0, Clock=0, Seed=0, Wait=0, LookedAt=0, ActLeft=0, LastHeading=0;
  ES47Clip Act=ES47Clip::Num;
  int32 Serial=0;
  bool bBlink=false;        // a Cosmic one asks to be put somewhere else (the owner moves it and clears this)
  FVector2D Goal=FVector2D::ZeroVector; // where it heads, relative to the body, metres (for the debug view)
 };
 struct FIntent
 {
  double Heading=0;         // radians
  double Pace=0;            // 0 stands .. 1 its pace .. LungeTimes
  bool bRun=false;          // the run rather than the walk
  bool bMayHurt=false;      // close, and coming for the player (never in Freeform)
  double Low=0;             // 0 upright .. 1 as low as it goes
  double Shown=1;           // 0 vanished .. 1 there
  ES47Clip Act=ES47Clip::Num, Stand=ES47Clip::Num;
 };
 SIGNAL47_API void Begin(FBrain& B, EKind K, int32 Serial, EUse Use);
 SIGNAL47_API FIntent Think(FBrain& B, EKind K, const FSense& S, EUse Use, double Dt);
 // In Freeform it may never touch, whatever comes in (the self-test drives it at the player).
 SIGNAL47_API bool MayEverHurt(EUse Use);

 // ---- the death ----
 // A collapse in code, T seconds after it was shot down, for a kind with no fall clip (and the lying and the fade after a clip):
 // the knees go (Kneel), it goes over backward with its weight and a twist to Side (-1 or 1), gives once as it lands, lies, then
 // sinks and thins away. Pitch, Roll degrees; Sink metres; Thin 1 whole .. 0 gone.
 struct FCollapse { double Pitch=0, Roll=0, Sink=0, Bend=0, Thin=1; bool bDown=false, bLying=false, bGone=false; };
 inline constexpr double KneelSeconds=.32, OverSeconds=.5, LieSeconds=2.4, FadeSeconds=1.3;
 SIGNAL47_API FCollapse CollapseAt(EKind K, double T, double Side);
 // When a clip-fall of ClipSeconds ends, the lying and the fade that follow it (Pitch stays 0: the clip lays it down).
 SIGNAL47_API FCollapse AfterClipAt(double T, double ClipSeconds);
 SIGNAL47_API double DeathSeconds(double ClipSeconds=0);

 // ---- switches ----
 SIGNAL47_API bool FreeformOn();  // -S47AlienAI: Freeform's figures may use the brain (non-violent)
 SIGNAL47_API bool DebugOn();     // -S47AlienAIDebug: the state and goal over each head
 SIGNAL47_API FString DebugLine(EKind K, const FBrain& B, const FIntent& I);
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
