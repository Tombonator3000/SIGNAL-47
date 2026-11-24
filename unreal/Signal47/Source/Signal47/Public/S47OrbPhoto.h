#pragma once
#include "CoreMinimal.h"

// ORB-PHOTO-20261125 (s47.orb.PhotoClaim): the low lights' sightings away over the land (FS47SkyVisitors' eyes away, AGENDA2-EYES-AWAY) are
// drawn on a sky point, and a frame of one claimed nothing of its own. With the switch on it is a subject like the other strange lights:
// on screen, within ReachM of the lens and nothing between (FS47SkyVisitors::ClearLine), it is the claim "light over the land"
// (strange.lowlight.n<night>.t<minute it came>: one claim a sighting) in FS47FreeformDirector::TagPhoto. Its distance gives the frame's
// quality (Quality) and the grade's nearness (S47PhotoLoop::GradeNow), where it stands in the frame the centring, and whether it was
// closing on the player the grade's "coming" (Coming: going up or fleeing is never coming). It pays and counts for standing through the
// same claim as every strange light (StrangeBase "lowlight"). Its point is not counted again as a "light in the sky". 0: as before.
namespace S47OrbPhoto
{
 SIGNAL47_API bool On();
 inline const TCHAR* Group(){return TEXT("lowlight");}
 inline constexpr double ReachM=400.,NearestM=12.,ComingMps=.5;
 inline constexpr double EdgeU=.06,EdgeV=.04; // as the Director's other subjects: inside the frame's margins
 // On screen (in front, inside the margins), within ReachM, nothing in the line, drawn. Pure.
 SIGNAL47_API bool InFrame(bool bFront,double U,double V,double DistM,bool bClear,bool bShown);
 // The frame's quality by its distance: .03 at ReachM (just legible) rising to .3 at NearestM; 0 past ReachM. Pure.
 SIGNAL47_API double Quality(double DistM);
 // Coming: closing on the player at ComingMps or more, and neither fleeing nor going up at its end. Pure.
 SIGNAL47_API bool Coming(double ClosingMps,bool bFleeing,bool bLeaving);
 // The claim's tail for one sighting (the game clock it came at, in minutes): ".t<minute>".
 SIGNAL47_API FString ClaimTail(double StartClock);
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
