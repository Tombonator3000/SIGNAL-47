#pragma once
#include "CoreMinimal.h"
#include "S47AlienKinds.h"
#include "S47CreatureClips.h"
#include "S47Stare.h"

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
// ALIEN-INPLAY-20261120: in normal play too, from night 5, by their attention and the near-contact rules (S47AlienInPlay.h,
// s47.alien.InPlay); -S47AlienAI still adds F10's watchers.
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
 // LOOP-R4C (the horror critic, 16 November): from night BoldFrom a Freeform watcher looked at too long no longer runs. It freezes
 // FreezeSeconds, and while the player looks away it creeps in, to BoldKeepM; it moves only while not looked at, and runs only from
 // BoldNearM. Bends the rule «they run when they are seen» (Docs/Active/DECISIONS.md). LOOP-R10B: the rule's numbers and steps are
 // S47Stare's, shared with the real Freeform bodies (FS47RoswellBrain); these are the same numbers under their old names.
 inline constexpr int32 BoldFrom=S47Stare::BoldFrom;
 inline constexpr double BoldKeepM=S47Stare::KeepM, BoldNearM=S47Stare::NearM, FreezeSeconds=S47Stare::FreezeSeconds, LookAwayBelow=S47Stare::LookAwayBelow;
 SIGNAL47_API const FProfile& Profile(EKind K);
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
  double PlayerLowness=0;  // S47Sneak scale: standing, crouching, then under cover
  double Noise=0;           // the player's noise now (a shot 1), 0..1
  bool bReloading=false;    // the player's gun is down (a reload, or empty)
  bool bCanSee=true;        // nothing stands between it and the player
  int32 Allies=0;           // of its own kind out, alive and within 14 m
  int32 Index=0;            // its place among its own (spreads a group round)
  double HealthK=1;         // what is left of it
  bool bStruck=false;       // hit this step
  bool bCover=false;        // something to stand behind towards the player (a car, a house, a rock), CoverHeading/CoverDist away
  double CoverHeading=0, CoverDist=0;
  int32 Night=0;            // LOOP-R4C: Freeform's night (0: not known, as before)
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
 // ALIEN-AI-RISK-20261120: where the owner's true reading of the player (Real: distance, heading, the look) becomes what the body
 // may go on. Mem is the body's own (where it last perceived the player), Body and Player their places on the ground (three-space
 // x and z), BodyYaw the way it faces. In Freeform, a player neither seen nor heard is where it last perceived him, and it cannot
 // tell whether he looks at it; in INVASION it gets the true reading (they came for him). Held by S47AlienAIRisk's test.
 struct FKnown { FVector2D At=FVector2D::ZeroVector; bool bHas=false; };
 SIGNAL47_API double SightRange(EKind K, const FSense& S);
 SIGNAL47_API bool Perceives(EKind K, const FSense& S);
 SIGNAL47_API FSense Observed(FKnown& Mem, EKind K, const FSense& Real, const FVector2D& Body, const FVector2D& Player, double BodyYaw, EUse Use);
 // ALIEN-AI-CONTRACT-20261122 (S47Observe.h): the one named exception to the observation contract. INVASION's figures came for the
 // player and are given where he is, seen or not: Real, the owner's true reading, as it stands. Observed calls it for INVASION and
 // nothing else may: every other brain knows the player only by what it saw, heard or was told.
 SIGNAL47_API FSense InvasionTrueReading(const FSense& Real);
 SIGNAL47_API FIntent Think(FBrain& B, EKind K, const FSense& S, EUse Use, double Dt);
 // In Freeform it may never touch, whatever comes in (the self-test drives it at the player).
 SIGNAL47_API bool MayEverHurt(EUse Use);

 // ---- the death ----
 // A collapse in code, T seconds after it was shot down, for a kind with no fall clip (and the lying and the fade after a clip):
 // the knees go (Kneel), it goes over backward with its weight and a twist to Side (-1 or 1), gives once as it lands, lies, then
 // sinks and thins away. Pitch, Roll degrees; Sink metres; Thin 1 whole .. 0 gone.
 // Fold (PLAY-1126-14, CrumpleAt only): how far the torso has folded over the knees, 0 .. 1.
 struct FCollapse { double Pitch=0, Roll=0, Sink=0, Bend=0, Thin=1, Fold=0; bool bDown=false, bLying=false, bGone=false; };
 inline constexpr double KneelSeconds=.32, OverSeconds=.5, LieSeconds=2.4, FadeSeconds=1.3;
 SIGNAL47_API FCollapse CollapseAt(EKind K, double T, double Side);
 // When a clip-fall of ClipSeconds ends, the lying and the fade that follow it (Pitch stays 0: the clip lays it down).
 SIGNAL47_API FCollapse AfterClipAt(double T, double ClipSeconds);
 // PLAY-1126-14 (s47.invasion.Anim2): a skinned figure with no fall clip crumples instead of tipping over whole: the knees go first
 // (Bend, CrumpleKneesSeconds), then the torso folds over them (Fold, faster as it goes), all in CrumpleSeconds; a small sag to Side
 // (Roll) and nothing else turns the root (Pitch stays 0). It then lies and fades as the others do. FS47TripoCreature::Crumple poses it.
 inline constexpr double CrumpleSeconds=.6, CrumpleKneesSeconds=.3;
 SIGNAL47_API FCollapse CrumpleAt(double T, double Side);
 SIGNAL47_API double DeathSeconds(double ClipSeconds=0);

 // ---- INVASION-R2 (Tom 16 Nov, d77: «Nordic og Cosmic mangler animasjoner», «fiender spawner bak spilleren inne i et rom i
 // garasjen», «problemer med å gå gjennom dører») ----
 // The Cosmic one does not fall: it flickers (never more than three dark beats a second, none with calm flashes), rises a little,
 // flares and comes apart into its own light. Flicker 1 shown .. 0 a dark beat; Glow how bright its light stands (1 its own).
 struct FDissolve { double Shown=1, Rise=0, Glow=1, Thin=1, Spin=0; bool bGone=false; };
 inline constexpr double DissolveSeconds=2.6;
 SIGNAL47_API FDissolve DissolveAt(double T, bool bCalm);
 // The figures baked in a pose (no rig in this build) are moved as a whole, so that the motion reads as meant:
 //   Nordic   a calm walk: the step's rise and fall, the weight going from foot to foot (a sway and a roll), leaning into the pace;
 //            standing, it breathes and turns its whole front to the player (it has no neck of its own to turn)
 //   Cosmic   it never walks: it floats a hand over the ground, rises and sinks slowly, turns slowly about itself, tilts into
 //            where it glides, and its light breathes
 // Yaw, Pitch, Roll degrees over its heading; Up metres; Side metres to its right; Squash its height times (1 whole).
 struct FFigurePose { double Up=0, Side=0, Yaw=0, Pitch=0, Roll=0, Squash=1, Glow=1; };
 SIGNAL47_API FFigurePose FigurePose(EKind K, double Clock, double Travelled, double Speed, double FaceOff);
 // The Nordic's fall (it folds: the knees, then over), as the collapse's squash of its height.
 SIGNAL47_API double CrumpleSquash(const FCollapse& C);

 // ---- where one may come out (INVASION: never near, never where the player looks, never in the room the player is in) ----
 inline constexpr double SpawnMinM=25., SpawnConeCos=.34; // the player's view and its edges: 70 degrees each way of ahead
 struct FSpawnSpot { double Dist=0; double LookCos=-1; bool bIndoors=false; bool bSeen=false; bool bWalkable=true; };
 // Strict 0: all of it; 1: also on ground the walker cannot stand on; never nearer, in view, seen, or under a roof.
 SIGNAL47_API bool SpawnOk(const FSpawnSpot& S, double MinM, int32 Tier);

 // ---- rooms and doors (the alien's way through the buildings) ----
 // Rooms are boxes in the ground plane (three metres, x and z); one not in any room is out. A portal is an opening between two
 // rooms (or a room and out): its middle, the way through (unit, from A to B) and its half width. Before and After are the
 // points the body walks to, PortalStepM before and after the opening.
 struct FRoom { FBox2D Box; FString Id; };
 struct FPortal { FVector2D Mid=FVector2D::ZeroVector, Through=FVector2D(1,0); double Half=.45; int32 A=-1, B=-1; FString Id; };
 inline constexpr double PortalStepM=1.1;
 SIGNAL47_API int32 RoomAt(const TArray<FRoom>& Rooms, const FVector2D& P);
 // Which rooms each portal joins (A behind it, B ahead of it); a portal with the same room on both sides joins nothing.
 SIGNAL47_API void LinkPortals(TArray<FPortal>& Portals, const TArray<FRoom>& Rooms);
 // The portals to pass, in order, from room From to room To (-1: out); empty when the same room or no way.
 SIGNAL47_API bool Route(const TArray<FPortal>& Portals, int32 From, int32 To, TArray<int32>& Out);
 // Where to walk to next through portal P from room From: its near side, then (once there) its far side.
 SIGNAL47_API FVector2D PortalPoint(const FPortal& P, int32 From, bool bFar);
 // Stuck: wanting to go but no nearer in StuckSeconds: first a step aside (Side), then, still stuck, on to the next point (Skip).
 enum class EStuck : uint8 { None, Side, Skip };
 struct FStuck { FVector2D Mark=FVector2D::ZeroVector; double Since=0; int32 Tries=0; };
 inline constexpr double StuckSeconds=1.4, StuckMoveM=.35;
 SIGNAL47_API EStuck StepStuck(FStuck& S, const FVector2D& At, bool bWants, double Dt);

 // ---- switches ----
 SIGNAL47_API bool FreeformOn();  // -S47AlienAI: Freeform's figures may use the brain (non-violent)
 SIGNAL47_API bool DebugOn();     // -S47AlienAIDebug: the state and goal over each head
 SIGNAL47_API FString DebugLine(EKind K, const FBrain& B, const FIntent& I);
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
