#pragma once
#include "CoreMinimal.h"

class US47Main;
class US47FieldCamera;
class UWorld;
struct FS47OmenSource;

// CRYPTID-QUIET-20261203 (Tom 3 December: «Kanskje vi skal samle betegne disse som cryptids»; TOTAL-PAKKE 7.3-7.5 and 8 items 5, 6, 8,
// 10). The cryptids (S47AlienAgenda::IsCryptid: the Shadow Man, Red Hill, the grade and the little one in the hay door, the pump, the
// siege, the haul road, and with this switch the figure that comes nearer on foot and the woman by the road) are one family with one
// sense of their own, the opposite of the Hive's mark: the mark is one too many, a cryptid is one too few. Near one (a while before it
// shows, and as long as it is there) nothing can be read: the Omen's readers read nothing, the ordinary causes too (the lamp steady, the
// walkie without its floor, the dash bulbs quiet, the compass still); the radio plays clean, no hiss and no bare carrier, the squelch
// stays shut; the dogs do not bark and the crickets stop; the room's own echo goes (where SARO's rooms and the barn have one); the clocks
// agree (no clock running ahead starts here); no text (nothing felt is written down, nothing of the crew's starts with its words). And
// in the photograph where one stood the frame is one less: a black, unexposed patch, as a light leak's opposite (FieldCamera's print).
// The Hive keeps off its ground: where the quiet is, none of the crew's events starts and none of the crew takes anybody (the Plaza on
// night 29 is the one place the crew will not come). What the quiet means moves over the month (Meaning): new and wrong on night 4 (a
// quiet with nothing in it, LoneWindow), a figure's herald in weeks two and three, the place the lights go round in week four, and on
// nights 29 and 30 both the refuge and him. s47.cryptid.Quiet (1): 0 exactly as before (no quiet, figure_near's bodies by the seed).
//
// s47.cryptid.Arc (0, Tom's yes pending): the month's cryptid nights trimmed to the design's (7.5): Red Hill only on night 10, the grade only
// on night 21, the woman by the road once in week three (HitchNight), the Shadow Man on nights 22 to 27 by his draw and on night 29 only
// standing, from 03:00 (no chase, no lost time), the pump, the siege and the haul road after night 30 only. 0: as now.
namespace S47Cryptid
{
 inline constexpr double QuietM=250;        // nothing of the quiet beyond this (times ReachK of the night)
 inline constexpr double FullShare=.55;     // full within this share of the reach, smooth between
 inline constexpr double QuietFrom=.35;     // from this strength on it is quiet (Quiet(): the squelch, the dogs, the hush, the ordinary)
 inline constexpr double HoldSeconds=1.5;   // a hold lapses after this long of play without being said again
 inline constexpr double PhotoM=140;        // a body farther than this from the lens leaves no patch
 inline constexpr int32 LoneNight=4;        // the quiet with nothing in it (7.5): this night, after 22:00, 60 to 90 s, never at SARO
 inline constexpr double LoneFromHour=22.5,LoneSpanHours=3.,LoneMinS=60,LoneMaxS=90;
 // the Arc's nights
 inline constexpr int32 ArcRedHill=10,ArcGrade=21,ArcGradeFrom=15,ArcHitchFrom=15,ArcHitchTo=21,ArcShadowLast=27,StandNight=29;
 inline constexpr double StandFromHour=27.; // FS47Happenings::NightHour: 27 is 03:00

 inline constexpr const TCHAR* HushId=TEXT("script:cryptid_quiet"); // the Omen's hush near one (never missed, nothing but the night's sounds read it)
 // FBody: At is where its body stands (the photo's patch); FYield: the crew keeps off; FSoft: only a gentle quiet (the dogs and the crickets
 // hush, QuietAt and Hush()), never Here(), the Omen's readers, the radio, the echo, nor a refusal (night 1's hay door)
 enum EFlag : uint8 { FNone=0, FBody=1, FYield=2, FSoft=4 };
 inline constexpr double QuietTo=.25;       // Quiet() lets go only below this (hysteresis: no flicker of the hush at the quiet's edge)
 inline constexpr double FallPerSecond=.4;  // the strength at the player eases down this fast (it comes up at once)
 enum class EMeaning : uint8 { First, New, Herald, Around, Refuge, After };

 SIGNAL47_API bool On();    // s47.cryptid.Quiet
 SIGNAL47_API bool ArcOn(); // s47.cryptid.Arc
 SIGNAL47_API bool ShadeOn(); // s47.cryptid.FigureShade (0, Tom's yes pending): figure_near the Shadow Man's body; it and the woman by the road cryptids
 SIGNAL47_API EMeaning Meaning(int32 Night);
 SIGNAL47_API const TCHAR* MeaningName(EMeaning E);
 SIGNAL47_API double ReachK(int32 Night);   // the quiet's reach by the month: narrow on the first nights, wider round the Plaza in week four
 SIGNAL47_API double Falloff(double Metres,double Reach);

 // What is out (the systems that put it there say so each frame they have it; each hold lapses on its own).
 SIGNAL47_API void Hold(const TCHAR* Key,const FVector& At,uint8 Flags);
 SIGNAL47_API void Let(const TCHAR* Key);
 // The strength of the quiet at a place (three-space), 0 to 1, with the night's reach; 0 with the switch off.
 SIGNAL47_API double QuietAt(const FVector& At);
 SIGNAL47_API double QuietAtWith(const FVector& At,int32 Night,uint8 NeedFlags=FNone,uint8 SkipFlags=FSoft);
 // Where the bodies stand now (FBody holds), for the photograph.
 SIGNAL47_API int32 Bodies(TArray<FVector>& Out);
 // HIVE-NEXT-20261203: the nearest hold whose quiet reaches At (the cattle turn their backs to it); false: none.
 SIGNAL47_API bool Nearest(const FVector& At,FVector& Out);

 // At the player, as Frame left it: 0 to 1, and quiet or not (QuietFrom); Yields: the crew keeps off here.
 SIGNAL47_API double Here();
 SIGNAL47_API bool Quiet();
 SIGNAL47_API bool Yields();
 SIGNAL47_API bool Hush(); // Quiet(), or a gentle one (FSoft): the night's sounds hush
 // Each frame of play (FS47Omen::Step; M null: nothing is near). Reads the night's own ground (figure_near, the woman by the road), the
 // hay door's figure, night 4's lone quiet, and moves the room's echo with it.
 SIGNAL47_API void Frame(US47Main* M,double Dt);
 SIGNAL47_API void ResetSession();

 // The Omen's sources as near one they are (pure): each scaled down by the strength, and from QuietFrom a hush only the night's sounds hear.
 SIGNAL47_API void Quieten(TArray<FS47OmenSource>& In,const FVector& Eye,double Strength,bool bHush);
 // Pure: the next strength at the player (up at once, down FallPerSecond) and the quiet's latch (on at QuietFrom, off under QuietTo).
 SIGNAL47_API double Ease(double Was,double Want,double Dt);
 SIGNAL47_API bool Latch(bool bWas,double K);
 // FS47Happenings::StartEvent: never refused by the quiet (a big night, the night's spine lead, a circled promise kept)
 SIGNAL47_API void ExemptNext(bool bOn);
 // Night 4's quiet with nothing in it: its start (FS47Happenings::NightHour) and its length (seconds), from the seed.
 SIGNAL47_API bool LoneWindow(int32 Seed,int32 Night,double& OutFromHour,double& OutSeconds);
 SIGNAL47_API bool LoneNow(int32 Seed,int32 Night,double NightHour);
 // FS47Happenings::StartEvent: nothing of the crew's starts in the quiet (the Hive yields; no clock runs ahead), and with the Arc the
 // woman by the road only on her night.
 SIGNAL47_API bool Refuses(const FString& Id,int32 Seed,int32 Night,double Strength,FString& Why);
 // figure_near's body: the Shadow Man's (empty: the shade) unless F10 asks for one by name.
 SIGNAL47_API bool NearIsShade(const FString& Want);

 // The Arc.
 SIGNAL47_API int32 HitchNight(int32 Seed);
 SIGNAL47_API bool ShadowArcNight(int32 Night,bool& bOut); // true: the Arc decides this night (bOut his or not)
 SIGNAL47_API bool ShadowStandOnly(int32 Night);

 // The photograph's one less (pure): a black, unexposed patch over the figure's box (U the middle, VTop/VFoot its top and its feet, 0 to
 // 1 from the top left), a little wider than it, the edge soft and a touch uneven as a film fault's. False: nothing of it in the frame.
 SIGNAL47_API bool Gap(TArray<FColor>& Px,int32 W,int32 H,double U,double VTop,double VFoot,uint32 Seed);
 // The photograph's occlusion: the lens sees the figure's chest (UE units; nothing hit short of BodyClearCm of it). Null world: seen.
 inline constexpr double BodyClearCm=120;
 SIGNAL47_API bool LensSees(UWorld* World,const FVector& LensUE,const FVector& ChestUE);
 // HIVE-NEXT-20261203: what the patch blacks out is not photographed. Covers (pure): a subject (three-space, its middle) stands within the
 // patch of a body at Foot (CoverM round it, up to its height and a little over). PhotoHides: the camera's frame had a patch drawn over
 // the subject (the same tests as the patch: s47.cryptid.Quiet, a body out, near enough, in front, the lens sees it); defined with the
 // patch in S47FieldCamera.cpp.
 inline constexpr double CoverM=2.5,CoverUpM=2.6;
 SIGNAL47_API bool Covers(const FVector& Foot,const FVector& Subject);
 SIGNAL47_API bool PhotoHides(const US47FieldCamera& Cam,UWorld* World,const FVector& Subject);

 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);

 // For the self-tests only: while one lives, the switches read these (-1: the cvar).
 struct SIGNAL47_API FTestHold
 {
  FTestHold(int32 bQuiet,int32 bArc,int32 bShade=-1);
  ~FTestHold();
  int32 WasQuiet,WasArc,WasShade;
 };
}
