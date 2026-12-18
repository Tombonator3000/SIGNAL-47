#pragma once
#include "CoreMinimal.h"

// FEEDER-V2-20261124 (Tom, 24 Nov, 0.9.203, at the CALICHE FEEDER cabinet: "the graphics at the substation are unfinished; more must be
// made of opening and switching, lights etc."). What stood there: the feeder lever (a 3.5 x 18 x 4 cm box, FreeformFeederLever) was turned
// with FS47Obj::SetRotX, which lays a run-time part's scale back to 1, so it stood as a one-metre orange cube on the cabinet's corner; and
// the panel on two posts beside it was the test fixture of the old Story follow-up (T02, never open any more: FS47Substation::
// FollowupAvailable is false), its windows and handles plain cubes.
//
// s47.look.FeederV2 1 (default): a 1986 fused isolation switch in its own steel enclosure on the cabinet's front, low on the right, built
// from engine shapes and the substation's own materials: a hinged door (louvres, DANGER / HIGH VOLTAGE, an operating plate, a hasp and
// padlock, a quarter-turn latch) that swings open on its hinges; inside it a dead-front panel with a voltmeter and an ammeter whose needles
// show the feeder as the game has it, a red (line on) and a green (open) pilot lamp, the operating handle in its slot between ON and OFF,
// three porcelain fuse carriers in their clips and a key interlock; a fuse stick and the operating order on the door's inside; a caged lamp
// on a photocell over it. The T02 fixture, the three old feeder boxes and the old lever on the cabinet are put away (hidden in game: their
// nodes, colliders and use boxes stand as they stood). 0: all as before.
//
// The work itself is FS47FreeformWorld::FeederUse and is not touched: the same four uses in the same order (measure, open the switch,
// replace the fuse, run the test), the same prompts, the same three-second test. Only what is seen and heard at each of them is new.
//
// All of it reads from Look(): the game's own feeder state (the fault, the stage 0-5, the test's seconds) to what the enclosure shows.
namespace S47FeederLook
{
 SIGNAL47_API bool On();           // s47.look.FeederV2
 SIGNAL47_API void SetForTest(bool bEnabled);
 SIGNAL47_API bool PlainPaint();   // s47.look.FeederPlainPaint: flat colours in place of the substation's own materials
 SIGNAL47_API float LampLumens();  // s47.look.FeederLampLight: the caged lamp's point light, lumens
 SIGNAL47_API float ArcLumens();   // s47.look.FeederArcLight: the arc's point light at its peak, lumens
 SIGNAL47_API int32 ArcHold();     // s47.look.FeederArcHold: 1 holds the arc at its peak while the switch stands open (pictures)

 // the enclosure, centimetres: across, tall, deep (the rim to the cabinet's door); where it stands in three.js metres (the middle of its rim)
 constexpr double BoxW = 52, BoxH = 88, BoxD = 16.4, Wall = 1.2, DoorThick = 2.2, PanelBack = 11;
 constexpr double AtX = 7884.65, AtY = -.225, AtZ = 527.105;
 constexpr double DoorOpenDeg = 118, HandleDeg = 45, NeedleDeg = 45;
 constexpr double VoltsNormal = .80, AmpsNormal = .42, VoltsFault = .55, AmpsFault = .50;
 constexpr double ArcSeconds = .10;
 constexpr float ArcEmissive = 1.8f, LampEmissive = .9f, BulbEmissive = 1.1f, PilotLumens = 2.5f;

 struct FLook
 {
  bool bOldProps = false;   // FeederV2 0: the old boxes show and the enclosure is put away
  bool bDoorOpen = false;
  bool bHandleOn = true;    // the switch closed
  bool bFuseBlown = false;  // the middle carrier sooty
  float Red = 1, Green = 0; // the pilot lamps, 0 to 1
  float Volts = 0, Amps = 0;// the needles' targets, 0 to 1 of the scale
  float Tremble = 0;        // 0 steady, 1 an unstable feeder (the needles and the red lamp)
 };
 // bPeek: the door held open a few seconds after a look at a sound feeder ("Check normal feeder supply")
 SIGNAL47_API FLook Look(bool bV2, bool bFault, int32 Stage, double TestSeconds, bool bPeek);
 SIGNAL47_API double HandleAngle(double OnK);        // degrees over level: +45 ON, -45 OFF
 SIGNAL47_API double DoorAngle(double OpenK);        // degrees from shut
 SIGNAL47_API double NeedleAngle(double Fraction);   // degrees from upright, to the right: -45 at zero, +45 at full scale, pegged a little past either
 SIGNAL47_API double Tremble(double T);              // -1 to 1, deterministic
 SIGNAL47_API float ArcLevel(double T, bool bCalm);  // 0 to 1 over ArcSeconds, 0 outside it
 SIGNAL47_API double FusePull(double T);             // centimetres out of the clips over the change (1 s)
 SIGNAL47_API bool FuseAway(double T);               // the carrier out of sight while the new one is taken up
 SIGNAL47_API FLinearColor GripColour(double OnK);   // the handle's grip: red closed, black open
 SIGNAL47_API bool Photocell(double Daylight, bool bWasOn);
 SIGNAL47_API bool CvarDefaults();                 // the two lights' switches stand at or under their bounds (40 and 60 lm)
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
