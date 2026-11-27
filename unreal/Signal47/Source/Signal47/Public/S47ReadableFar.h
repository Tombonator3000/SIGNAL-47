#pragma once
#include "CoreMinimal.h"

class US47Main;

// READABLE-FAR-20261127 (Tom's evening of 26 November, TODO PLAY-1126-03, -04 and -05; built on s47.events.WaitForPlayer, S47EventsWait.h).
// Behind s47.events.ReadableFar (1; 0 = the game exactly as before):
//  03 A far version of the lights that stand at a place: the Director's low lights over a place (farm_lights, town_lights), the two
//     lamps of the drive-out's rig by its gate, the Plaza's flickering doors. While the real one is not drawn here (its scene is another
//     area, or it is past the distance it is drawn at), a few unlit, unshadowed glowing points stand where it is, the same colour, sized
//     to stay a few pixels across out to FarM. Drawn by Show (one pool of points per channel, on the web's root, so in every area).
//  04 "Seen" is seen: the drive-out's lamps count as seen within SeenNearM (in a wide cone), or within SeenFarM in view (the place's
//     own cone, nothing in between, lit), never from 900 m.
//  05 Circles that read: a circle never covers SARO (CapRing, as drawn and walked); a live one carries its time ("good till 02:09");
//     the map tells found (grey, ticked), empty (stood in and nothing came of it) and missed (gone cold unlooked) apart (Look); a call's
//     circle is done when its lights were seen, not when it was stood in; a careful take rings a place only when something is there
//     (a place not found yet, or tonight's thing inside the ring), and a pencilled note circle waits while another is open (MayPencil),
//     as Dale's one task at a time.
namespace S47ReadableFar
{
 SIGNAL47_API bool On();
 constexpr double FarM=5000.;      // far points drawn out to this
 // the drive-out's and the Plaza's far points from where their real lamps stop being drawn (S47PhotoLoop::DrawnM, the Plaza's 1500 m),
 // fading in over HandOverM so the two are never drawn together (review 27 Nov, note 3)
 constexpr double FarFromM=1500.;
 constexpr double HandOverM=150.;
 constexpr double SeenNearM=40.;    // seen close by
 constexpr double SeenFarM=400.;    // seen in view at most this far
 constexpr double SeenNearDeg=60.;  // the cone close by
 constexpr double SaroClearM=40.;   // a circle's rim keeps this far off SARO
 constexpr double MinRingM=60.;     // a capped circle is never smaller
 // A far point's diameter in metres at D metres: a few pixels at 1600 wide, never under 1.5 m or over 20 m.
 SIGNAL47_API double FarDiameterM(double D);
 // Its glow (0 to 1) at D: full to three quarters of FarM, gone at FarM.
 SIGNAL47_API double FarGlow(double D);
 // Whether a far point is drawn: switched on, the real one not drawn here, From <= D < FarM.
 SIGNAL47_API bool FarWanted(bool bOn,bool bRealShown,double D,double From=0);
 // The fade-in past From (0 at From, 1 at From+HandOverM); 1 when From is 0.
 SIGNAL47_API double HandIn(double D,double From);
 // Whether the area the player is in is a leg of the land (S47OpenLand::RoadOf knows it): no far point is drawn from any other
 // (Room 6, Roswell, an inside built far off; review 27 Nov, note 2).
 SIGNAL47_API bool OnLeg(const US47Main* M);
 // The drive-out's sight check: the range and cone to ask SeenLit with. Off: Range and Deg as given (900 m, the place's cone).
 SIGNAL47_API void SeenAsk(bool bOn,double Away,double& InOutRange,double& InOutDeg);
 // A circle (X, Z, R; road-local) kept off SARO (Sx, Sz): shrunk to the target's distance from SARO less SaroClearM (never under
 // MinRingM) and moved so that the target (To, when bTo) stays inside. Nothing changes when it is clear already, or with the switch off.
 SIGNAL47_API void CapRing(bool bOn,double Sx,double Sz,bool bTo,double ToX,double ToZ,double& X,double& Z,double& R);
 enum class ELook : uint8 { Open, Found, Empty, Missed };
 // How a circle reads on the map: Found when its job is done (checked); else, its time gone, Empty when it was stood in and Missed
 // when not; Open while live.
 SIGNAL47_API ELook Look(bool bChecked,bool bLive,bool bVisited);
 // The words after a circle's label: ", good till 02:09" live, ", nothing found", ", missed" (Until: SlipClock's words for its end).
 SIGNAL47_API FString LabelTail(ELook L,const FString& Until);
 // A call's circle (FS47Places::NoteCall) is done when its lights were seen (bSeen), not by standing in it; off: by standing in it.
 SIGNAL47_API bool CallChecked(bool bOn,bool bSeen,bool bVisited);
 // A careful take's ring round a place (X, Z, R): only round a place not found yet (bGuess), or when tonight's thing (bRef: RefX,
 // RefZ) is inside it. Off: always.
 SIGNAL47_API bool CareRingReal(bool bOn,bool bGuess,bool bRef,double RefX,double RefZ,double X,double Z,double R);
 // A pencilled note circle (not a call's, not a slip) is put on the map only while no other circle is open on it and Dale has no task
 // out (S47EventsWait's one task at a time). Off: always.
 SIGNAL47_API bool MayPencil(bool bOn,int32 OpenCircles,bool bDaleTaskOut);

 struct FPoint { FVector At=FVector::ZeroVector; FLinearColor Colour=FLinearColor::White; double Glow=1.; };
 // The far points of one channel this frame, in the current area's terms (S47Three's, metres, y up); empty hides them. A channel not
 // shown for a second is hidden.
 SIGNAL47_API void Show(US47Main* M,const TCHAR* Channel,const TArray<FPoint>& Points);
 SIGNAL47_API int32 Shown(const TCHAR* Channel);
 // The ground in the current area's terms under a road-local point (FS47Happenings::WorldOf's rule, without the player's floor).
 SIGNAL47_API bool GroundHere(const US47Main* M,double RoadX,double RoadZ,FVector& Out);
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
 // A picture run of its own, only with -S47ReadableFarShot=<dir> (and a /tmp UserDir): a developer Freeform at 22:00, the low lights
 // forced over the farm, the player put into the road's area and turned toward them; far-on.png with the switch on, far-off.png with
 // it off, then the game ends. "S47: readable far shot PASS/FAIL" in the log.
 SIGNAL47_API void StartShot(US47Main* M);
}

// CIRCLE-FEEDBACK-20261127 (Tom 27 Nov, TODO TOM-1127-12: «burde spilleren få mer tilbakemelding når de kommer til en rød sirkel?»).
// Behind s47.events.CircleFeedback (1; 0 = as before). Inside a live circle that is not done the magnetometer's needle and beep aim at
// what the circle points at (its To), on the needle's own ramp; the toast on entering says what to look for (LookFor); Dale says one
// recorded line on the walkie then, when he can be heard (DaleLine: a take of the dale bank, FF_WALKIE_place_place_1); the trip's end
// says what came of it (TripToast).
namespace S47CircleFeedback
{
 SIGNAL47_API bool On();
 // What the circle's paper said to look for. Why: FS47Places' Note kinds (empty: a slip); bPlace: it points at a place of the land,
 // bFound: that place is found already.
 SIGNAL47_API FString LookFor(const FString& Why,bool bPlace,bool bFound);
 // The entry toast: inside it, or reached by the spotlight.
 SIGNAL47_API FString EntryToast(const FString& Why,bool bPlace,bool bFound,bool bSpotlight);
 SIGNAL47_API const TCHAR* DaleLine();
 // The trip's end: found or not.
 SIGNAL47_API FString TripToast(bool bFound);
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
