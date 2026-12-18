#pragma once
#include "CoreMinimal.h"

class US47Main;

// WARD-BEST-PHOTO-20261122 (Tom 22 November on PHOTO-OWN-20261120: «La kameraet ligge i foto lab. Ward kommenter beste bilde»; the
// proposal is Docs/Research/Gameplay/FOTO_BONUS_VURDERING_2026-11-20.md, point 2). The camera stays where it is, in the photo lab. When
// Dr. Ward's office reads the weekly report (FS47WardReport), her reply reads the week's best developed print as a scientist would:
// which frame of which night, what is in it in plain observational words (never what it is, never a case's answer), what makes it good
// or weak by what the game already measures (its size in the frame, the flash, a light that is only a spot, an enlargement's grain),
// what she wants next time (nearer, a scale in the frame, a second frame from another side), and one thing the game already lets the
// player do (the photo desk at OPS, the enlarger, the return to the same viewpoint, the same ground on another night). A good print (close
// work) also raises her trust by one, the trust her assessment already counts (FS47WardReport::PointsFor). A week with no developed print
// gets one dry line toward the photo lab.
//
//   s47.photo.WardReads  1: as above; 0: the reply as before (no paragraph, nothing to trust).
//
// Nothing here is saved; the report keeps what was read (FS47WardReport::FReport::Photo, PhotoRead). The pure rules below take
// everything as arguments, so the self-test holds them whatever the console says.
namespace S47WardPhoto
{
 SIGNAL47_API bool On();

 // One developed print of the week, as the station already knows it.
 struct FPrint
 {
  FString Id;               // the album's ("free12@93780", "trail2@...", "trip1@...", "enl1@...")
  double Clock=0;           // when it was exposed
  int32 Night=0;            // FS47FreeformSession::NightOf(Clock)
  // What it shows: a photograph claim's id ("strange.prints.n9", "farm_lights.day3.7", "mission.alderete.barn", "highway-ufo...."),
  // or "night:" and a night record's drawn kind ("night:rabbits"); empty: nothing the station records.
  FString Subject;
  FString Title;            // the claim's title ("lights in formation"), for the sky's two readings
  double Quality=0;         // the claim's size in the frame, 0 to 1 (FS47FreeformDirector's TaggedQuality)
  bool bClaimPhoto=false;   // the claim's own photograph (its best frame), not an older frame of it
  bool bClose=false;        // close work (FS47FreeformDirector::CloseShot)
  bool bFlash=false;        // the flash fired for it
  bool bEnlarged=false;     // made at the enlarger, or brought out by the developing (FoundOnPrint)
  bool bEmpty=false;        // nothing came out (the album's EmptyCaption, the Director's dark frames)
  bool bPlaced=false;       // a place of the land in the frame too (FS47Places::FramePlace)
  bool bRegistrable=false;  // OPS could register it now (an unpaid claim's photograph, or a field record due)
  bool bNegative=false;     // its negative is kept, for the enlarger
  bool bControlOpen=false;  // a light at dusk whose return to the same viewpoint is not planned yet (PlanPhotoControl)
  FString PlaceTitle;       // the place in it as the land names it; empty: none (or a name that would say too much)
  int32 Grade=-1;           // PHOTO-GRADE-20261124: the grade on its back (S47PhotoLoop::GradeFaint .. GradeClose); -1 none (an older frame, the setting off)
  bool bFieldDetail=false;   // descriptive only, no change to ranking, trust or claims
 };

 // What the week's prints are ranked by: a claim's photograph by its size in the frame, close work and a place in the frame on top;
 // below any claim a night record's subject, then a print with nothing the station records, and last one that came up black. Pure.
 inline constexpr double NightScore=.02,OrdinaryScore=.001,CloseBonus=.25,PlacedBonus=.1,SmallQ=.08;
 // PHOTO-GRADE-20261124: a graded claim's photograph ranks GradeBonus a grade higher, and is good work from CLEAR (and only then).
 inline constexpr double GradeBonus=.06;
 SIGNAL47_API double Score(const FPrint& P);
 // The index of the best print, ties to the newest (the later clock; then the later in the list). INDEX_NONE for none. Pure.
 SIGNAL47_API int32 Best(const TArray<FPrint>& Prints);
 // A print she counts as good work: close (or placed and clear), with something in it the station records; never a night record's,
 // an enlargement, a frame with nothing, or a slip's landmark. Pure.
 SIGNAL47_API bool Good(const FPrint& P);
 // A subject in plain words, lower case, no full stop ("a line of prints in the soft ground at the road's shoulder"). Pure.
 SIGNAL47_API FString Seen(const FString& Subject,const FString& Title=FString());
 // A light on the print is a spot of silver: it says where, not what. Pure.
 SIGNAL47_API bool Lamp(const FString& Subject);
 // "frame 12"; "trail camera frame 2", "trip camera frame 1", "an enlargement"; "a frame" where the number would print 47. Pure.
 SIGNAL47_API FString Frame(const FString& Id);
 // Her paragraph on P; with P null her one line for a week with none (bFilmWaiting: film of the week exposed and not developed). Pure.
 SIGNAL47_API FString Read(const FPrint* P,bool bFilmWaiting);
 // Every subject Seen has its own words for, for the self-test.
 SIGNAL47_API TArray<FString> Subjects();

 // The week's developed prints from the running game: nights First to Last, available, not fogged, out of the camera. bFilmWaiting:
 // a frame of those nights still exposed film (on the roll, in town, in the trail camera).
 SIGNAL47_API TArray<FPrint> Gather(US47Main* M,int32 First,int32 Last,bool& bFilmWaiting);

 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
