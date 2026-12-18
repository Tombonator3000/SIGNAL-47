#pragma once
#include "CoreMinimal.h"

class US47Main;

// SARO-TOILET-20261116 (Tom 16 November: «Få ferdig doen på SARO, og la det være et sted man kan gjemme seg.»). The restroom at the
// corridor's east end (Annex.ts: the door x 1.96..2.0, z 5.22..6.18, «RESTROOMS», locked with Dale's note since d36) was a door on the
// outer wall with nothing behind it. It is a room now: a single restroom built on against the annex's east wall (x 2.3..4.45,
// z 4.8..7.0, between the control room and the yard pocket; no lane of the grey errand crosses it), its floor level with the corridor.
// The old leaf, handle, sign and the wall faces in the doorway are cut from the export's batches (g313, g341, g346, g349, g351, node
// 534), the wall is drawn again round a real opening, and the leaf is the project's own SM_Office_Door on a hinge, with a thumb-turn
// bolt inside. In it: a toilet, a wall basin with a mirror over it, a switch by the door for the tube on the ceiling, an extract fan
// in the east wall that runs while SARO has power, tiles on the floor and the walls to 1.4 m.
//
// The hiding place, as the game's sneak rules count it (S47Sneak.h): inside with the door shut, bolted and dark (the tube off and no lamp
// in the hand), AS47Walker::Sneak() is 2, as under a table: what looks for the player sees them from three metres, hears them from
// one, its interest grows slowly. Shut and only bolted, or only dark, it is 1 (as crouching). Open or unbolted and lit, nothing. The
// walls block sight (Visibility), the room counts as indoors (the acoustic space, the annex interior drawn).
//
// What it hears and sees from in there: the corridor's light lies in the gap under the door as a strip on the threshold and the tiles,
// broken by the feet of whatever stands or passes outside; the visitor's steps come muffled through the leaf. A light on in the
// restroom shows the other way, a line on the corridor floor.
//
// The visit: on a night the small grey ones are on their round of SARO (S47GreyErrand::Active), a player in the shut restroom may
// have one of them come in by the fire exit and down the corridor. At the door it stops or goes past (StopChance: rarer dark and
// still). Stopped, it listens, tries the handle (the latch, the leaf rattling in its frame), waits and goes back out the way it came.
// Never through a bolted door. Unbolted, the trying is the warning: the latch turns slowly for TrySeconds, and only then does the
// leaf come open a hand's width; lit or in its view, it has seen the player and runs; dark and out of the crack's view, it looks a
// moment, pulls the door to and goes. Nothing here can hurt the player or keep them in. Rule bent on purpose (Tom 14 Nov, «spenning
// slår faste regler»): an unbolted door is not safe, but it always warns first.
//
// Music: with the player in there and the visit under way, the score's sneak pool (S47Score::SneakCue), the uneasy piece.
//
// Dev: -S47SaroToiletVisit forces a visit (the door stopped at) as soon as the player is shut in, no errand needed.
// -S47SaroToiletTest[=<dir>] (with -S47Freeform): in, shut, bolted, dark, a forced visit that stops, tries and goes, then out again;
// four pictures (default <Saved>/SaroToiletTest) and "S47: saro toilet test PASS|FAIL ..." lines, then the game exits.
struct FS47Rect;

namespace S47SaroToilet
{
 // The room (scene metres, SARO's frame) and the door.
 inline constexpr double RoomX0=2.32,RoomX1=4.30,RoomZ0=4.83,RoomZ1=6.85;
 inline constexpr double DoorZ0=5.22,DoorZ1=6.18,DoorTop=2.10,WallX0=2.0,WallX1=2.3;
 inline constexpr double HingeX=2.075,HingeZ=6.165,LeafWidth=.93,LeafHeight=2.07,LeafDepth=.045;
 inline constexpr double TrySeconds=3.2,PeekK=.12;

 // ---- the rules, pure (tested) ----
 // How low the player counts (AS47Walker::CoverK, read by Sneak()): 2 hidden, 1 as crouching, 0 not at all.
 SIGNAL47_API double CoverOf(bool bInside,bool bShut,bool bBolted,bool bDark);
 // Chance that a visit stops at the door rather than going past: lit (the tube or a lamp: the line under the door shows), dark,
 // dark and still.
 SIGNAL47_API double StopChance(bool bLit,bool bStill);
 // How long it stands and listens after trying the handle, and whether it tries again.
 // LOOP-R4C (the horror critic): from night FeetFrom it stands there longer, WaitLongDark in the dark, WaitLongLit with the light on,
 // and its feet are in the line of light under the door the whole time (a faint one from the corridor even when that is dark).
 inline constexpr int32 FeetFrom=4;
 inline constexpr double WaitLongDark=12.,WaitLongLit=20.,FeetLineK=.6;
 SIGNAL47_API double WaitSeconds(bool bLit,bool bStill,int32 Night=0);
 SIGNAL47_API bool TriesAgain(bool bLit,bool bMoved);
 // After the handle has been tried: bolted, it never opens; unbolted, the leaf comes open a crack (the try was the warning).
 enum class EAfterTry : uint8 { Wait, Peek };
 SIGNAL47_API EAfterTry AfterTry(bool bBolted);
 // Seen through the crack: lit, a lamp on, or standing where the gap looks.
 SIGNAL47_API bool SeenThroughCrack(bool bLit,double X,double Z);
 // The sneak pool: in there, shut, and the visit under way within this many metres of the door.
 SIGNAL47_API bool NearForMusic(bool bInside,bool bShut,bool bVisit,double VisitDist);
 // How much of the corridor's light under the door a pair of feet at (X, Z) takes from the strip at StripZ (0 none, 1 all).
 SIGNAL47_API double FootShade(double StripZ,double FeetX,double FeetZ);
 // LOOP-R10B (the critic: the hide was the grey errand's only): a meeting live at SARO (a door visit, the yard's hunt) also comes
 // down the corridor to a player bolted in here, in the full tier's hours (from 02:00); once a night, as the errand's.
 SIGNAL47_API bool MeetingComes(bool bDoorVisit,bool bYardHunt,bool bBolted,bool bFullHours);
 // Which visit begins now, if any, for a player shut in there InsideFor seconds: forced (-S47SaroToiletVisit, after 2 s), the grey
 // errand's night (after 12 s, its own dice), else a live meeting's (MeetingComes, after 4 s). The errand's night keeps its own rule:
 // a meeting does not come in on it. bDone: this night has had its one.
 enum class EVisitWhy : uint8 { None, Forced, Errand, Meeting };
 SIGNAL47_API EVisitWhy VisitWhy(bool bForce,double InsideFor,bool bDone,bool bNight,bool bErrand,bool bMeeting);

 // ---- the game ----
 SIGNAL47_API void Update(US47Main* M,double Dt);
 // In the restroom or its doorway (the acoustic space, the annex interior drawn).
 SIGNAL47_API bool Contains(const US47Main* M,const FVector& P);
 // For the score: the sneak pool's place now.
 SIGNAL47_API bool MusicNear(const US47Main* M);
 // Hidden by the rule above now (F10, tests).
 SIGNAL47_API bool HiddenNow(const US47Main* M);
 // PLAY-1127-D: the restroom's walk rects and colliders as Update adds them to SARO's walk (the fixtures as with s47.look.ToiletV2 0;
 // the threshold and the open leaf off, as while the door is shut), for other modules' self tests
 SIGNAL47_API void WalkRects(TArray<FS47Rect>& Zones,TArray<FS47Rect>& Cols);
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
