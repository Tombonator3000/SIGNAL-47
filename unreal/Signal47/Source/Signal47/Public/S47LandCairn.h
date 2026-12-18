#pragma once
#include "CoreMinimal.h"

class US47Main;

// LAND-PLACES-CAIRN-20261114 (→ M6, M1; Tom: the four land places modelled from reference packs, the cairn after the windmill, the line
// shack and the mine). The cairn on the rise as a model of its own (/Game/LandPlaces/Cairn, made by Tools/landplaces/cairn): a dry-stacked
// cairn of pale limestone and dark basalt, nine courses with real gaps between the stones (the wind whistles in them after the printed
// minute), 1.30 m to the top of its flat capstone and 1.12 m across the foot, on a low trampled rise of gravel; a weathered post wedged
// into its top courses behind the capstone, 2.0 m at its top and leaning, a tin tag nailed on it stamped SURVEY STA. / DO NOT DISTURB /
// 1961 (round 2; the finding's "post in the top", the ledger's sketch; no 47); eight loose stones of the ring's size at its foot.
// Under the capstone (notched round the post) a recess in the top two courses (0.24 m across, 0.23 m deep, open to the front as a niche) holds Reyes's coffee can, its lid taped down, once
// his last page is due (book_cairn).
// FS47Places keeps the place, its finding, its panel rows and every hook; its four basic shapes are hidden while the model is drawn
// (and stay as they were when the assets are not in the build). The model tells S47LandPlaceFixes what it is (its round solid), so the
// lights and marks go by it; Reyes's tag and a ring laid round it already follow the cairn where it stands today (S47LandPlaceFixes).
// The cairn DRIFTS (FS47Places::Drifts): the model is never cached at a spot; it stands wherever FS47Places::Stand says, each time.
// What moves is moved here, by code (the animation rule: mechanical motion):
//   the capstone  lifted off by the player (ff:cairn:top) and set down beside the cairn, or set back; "Open the can" in the place's
//                 panel lifts it too.
//   the can       there (with its label and lid) from the day Reyes's page is due; with the capstone off it is the page's own use
//                 (ff:cairn:can: open it, read the notebook); once read its lid is put back loosely, askew.
//   the loose     the eight loose stones at its foot are the ones the night lays out in a ring (cairn_stones): gone from the foot while
//   stones        the ring is out.
// Walking and driving: one walk box inside the stack ("landplace:cairn:m0"), one truck circle inside it (it stands 1.3 m: the driver sees
// it); the footing and the loose stones are walked over. All there only while the model is drawn. -S47LandCairnOff: the cairn as it
// was before (the basic shapes; the before pictures and the fallback's own test).
namespace S47LandCairn
{
 // The model's own measures (Tools/landplaces/cairn/build_cairn.py writes them to contract.json "placing_m"): metres, x east, y NORTH,
 // z up, the cairn's middle on the ground at the origin, its front toward -y.
 inline constexpr double Top=1.23,CapT=.07,CapX=0,CapY=-.05;                    // the top course's top (the capstone rests on it)
 inline constexpr double Floor=1.0,RecessR=.12,CanR=.08,CanH=.2,LidZ=Floor+.196;  // the recess's floor, its clear radius, the can
 inline constexpr double AsideX=.80,AsideY=-.40,AsideZ=.035,AsideYaw=35,AsideTilt=14;   // the capstone set down beside it (Blender: about z, then x)
 inline constexpr double Z0=-.15,FootingR=1.95,StackMidR=.416,RBase=.56;         // the base course's foot; the gravel's reach; the stack's narrowest outer radius
 inline constexpr double WalkHalf=.30,TruckR=.45,Height=1.30;
 inline constexpr double FaceAz=26;                                             // the front faces the SARO array (the finding)
 inline constexpr double Yaw=FaceAz-180;                                        // Unreal yaw of the model (built facing south)
 inline constexpr double TagX=4,TagZ=3;                                         // Reyes's tag (S47PredecessorText tag_cairn)

 // Every mesh of the model is in the build, and -S47LandCairnOff is not given.
 SIGNAL47_API bool Available();
 // Each frame (US47Main): builds, seats, follows and moves the model.
 SIGNAL47_API void Update(US47Main* M,double Dt);

 // ---- pure parts (the self-test holds them) ----
 // A model point (metres, x east, y north) as a place offset (x east, z south) once the model is turned by Yaw.
 SIGNAL47_API FVector2D ToPlace(double Mx,double My);
 // The highest of the ground heights under the stack's foot (the stack stands on it; its base course goes .15 m into the rest).
 SIGNAL47_API double Seat(TConstArrayView<double> Ground);
 // Where the capstone is at K (0 on the cairn, 1 set down beside it): its pivot (its bottom middle) in the model's Unreal frame (cm:
 // x east, y = -north, z up) and its turn.
 SIGNAL47_API FTransform CapAt(double K);
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);

 // ---- for the pictures and the tests ----
 SIGNAL47_API bool Audit(US47Main* M,TArray<FString>& Lines,bool bTrace);
 // The capstone held off or on, the can shown and the loose stones shown, whatever the trail and the night say (bOn false: the game's own,
 // except that bCan still shows the can: the picture of the top stone lifted by E).
 SIGNAL47_API void DevPose(bool bOn,bool bLifted,bool bCan,bool bLoose);
 // How far the capstone is off (0 on, 1 set down beside it).
 SIGNAL47_API double CapOff();
 // SCEN-CAIRN-20261121 (S47Cairn.h): the top stone back on the cairn at once, as it was found (the morning after it was left off).
 SIGNAL47_API void SetBack();
}
