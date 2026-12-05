#pragma once

#include "CoreMinimal.h"
#include "S47PhotoOwn.h"

class US47Main;
class FS47FieldChase;

// CAMERA-UPGRADES-20261116 (Tom 16. november: «kjøpe oppgraderinger til fotokamera, eks. zoomlinse, blits (men hvis blits er slått på,
// er man øyeblikkelig oppdaget av aliens og de jakter på spilleren)»). Two pieces of kit for the field camera (US47FieldCamera), each a
// FS47Openings offer kept by name in the save, so an older save simply has neither:
//
//   zoom_lens  a 135 mm telephoto (a used Vivitar-type screw-mount lens) on a special order from the Western Surplus catalog, with the
//              catalog's wait (FS47Mail::SpecialRounds). Mounted on the camera as it comes. With the camera raised the zoom key (right
//              mouse, LT) holds it at full length and the wheel steps it between 50 and 135 mm. The view narrows to the lens's field,
//              the aim slows (TurnScale) and shakes a little (Shake). The photograph is the lens's field as well, so what is far stands
//              bigger in the frame and grades as nearer (the Director's quality is its size in the frame), and the album names
//              things up to Reach times as far.
//   flash      an electronic flash unit on the hot shoe, bought over the film counter at the Caliche gas station (Caliche Drug's
//              photo agency). F with the camera raised arms it or puts it off (the viewfinder says which). Armed, each free frame
//              fires it: a point light at the lens for that one exposure (and a moment on screen), so the near dark comes out, and
//              the light rule of the print is milder (DarkThreshold). And it gives the player away: any of them out at a visit
//              within SeenM with a clear line to the lens knows where the player is at once and hunts (FS47FarmSite::FlashSeen),
//              with its own voice (FS47InvasionVoices) and a thought. One standing in the flash's cone (INVASION's cone,
//              S47InvasionExtras::FlashDaze) is held a moment by it first.
namespace S47CameraKit
{
 inline const TCHAR* const ZoomLensId = TEXT("zoom_lens");
 inline const TCHAR* const FlashId = TEXT("flash");
 // The standard lens is 50 mm; the long one 135 mm.
 inline constexpr double StandardMm = 50, LongMm = 135, MaxZoom = LongMm / StandardMm, WheelStep = .34;
 // How far the flash lights (metres, the light's reach) and how far it is seen by them with a clear line (metres).
 inline constexpr double FlashLightM = 16, SeenM = 70, FlashCandela = 60000, FlashScreenSeconds = .18;
 // The album names things this many times as far through the long lens at full length (the default 120 m, FS47Subject::Max).
 SIGNAL47_API double Reach(double Zoom);
 // The vertical field of view (degrees) of the photograph and the viewfinder at Zoom (1: the standard lens's Standard).
 SIGNAL47_API double LensFov(double Standard, double Zoom);
 // Zoom as the camera may have it: 1 without the lens, 1 .. MaxZoom with it.
 SIGNAL47_API double ClampZoom(double Zoom, bool bLens);
 // Where the zoom goes this step: held at full length while the zoom key is down, else Wheel steps (+ in, - out) on Set; eased.
 SIGNAL47_API double StepZoom(double Now, double& Set, bool bHeld, int32 Wheel, bool bLens, double Dt);
 // How fast the aim turns at Zoom (1 at the standard lens, slower the longer), and the hand's shake (degrees of yaw and pitch at T).
 SIGNAL47_API double TurnScale(double Zoom);
 SIGNAL47_API FVector2D Shake(double Zoom, double T);
 // N-62 (s47.body.Aftershake, S47Body.h): with the hands' floor after a meeting (Floor, 0 to S47Body::MostFloor) a tremor on top, at the
 // standard lens too and more through the long one. Floor 0: exactly Shake(Zoom, T) as before. The two-argument one reads S47Body::Shake().
 SIGNAL47_API FVector2D Shake(double Zoom, double T, double Floor);
 SIGNAL47_API int32 FocalMm(double Zoom);
 // The light rule of a print (FS47FreeformDirector::Photo): a body or mark must read above this mean; fast film and a flash lower it.
 SIGNAL47_API double DarkThreshold(bool bFastFilm, bool bFlashLit);
 // LOOP-R2A-20261116: the first arming's words, and what a flash-lit figure adds at OPS (as the fast film does)
 // PHOTO-OWN-20261120: the pay is no longer in the line (s47.photo.LateTitle 1); it is still paid, and on the receipt at OPS
 inline const TCHAR* FirstArmLine() { return S47PhotoOwn::FirstArmLine(S47PhotoOwn::LateTitle()); }
 inline constexpr int32 FlashFigurePay = 5;
 // A flash fired from Eye (three metres) facing Yaw (the walker's) is seen by a body at At: a clear line and within SeenM.
 SIGNAL47_API bool GivesAway(const FVector& Eye, const FVector& At, bool bClear);
 // Seconds the flash holds a body at At before it comes (INVASION's cone: S47InvasionExtras::FlashDaze); 0 outside the cone.
 SIGNAL47_API double Held(const FVector& Eye, double Yaw, const FVector& At);
 // A body's chase (FS47FieldChase) at a flash: when it gives the player away, the chase has them at Feet and hunts (the sign is the
 // flash itself; the take still waits FS47FieldChase::TakeAfterSign). True: it hunts now.
 // LOOP-R3C-20261116: a flash during a hunt already on only tells it where the player is now (FS47FieldChase::Know): no new start,
 // the sign's clock runs on, so the take is not put off by every flash (Known).
 enum class EFlashChase : uint8 { None, Began, Known };
 SIGNAL47_API EFlashChase FlashChase(FS47FieldChase& Chase, const FVector& Eye, const FVector& BodyAt, const FVector& Feet, bool bClear);
 // The voice and the words when one of them has seen the flash (Who: FS47FarmSite's 0 small, 1 the low one, 2 the tall one).
 SIGNAL47_API FString SeenThought(int32 Who);
 SIGNAL47_API void Voice(US47Main* M, int32 Who, const FVector& At);
 // LOOP-R10A (3, the critic: the game's first voice was the flash's, at full level and in front). The first time in a game one of them
 // would speak at the flash it does not; it speaks once it is behind or well off to the side and fifteen metres or more away
 // (S47InvasionVoice::FreeformFirstMay), at Freeform's level, within FirstWaitSeconds of the flash (game seconds: about ninety of
 // play at the night's rate, and held still when the night is); then the game has had its first
 // voice (DiscoveredSaid FirstVoiceKey, saved). Lapsed (the body gone, never behind): the next encounter is the first again.
 inline const TCHAR* const FirstVoiceKey = TEXT("first_voice");
 inline constexpr double FirstWaitSeconds = 25 * 60;
 // How squarely a player facing Yaw (the walker's) at Ear looks at From: 0 away or to the side .. 1 straight at it (as INVASION's
 // PlayerLook). And whether the first voice may come from there now.
 SIGNAL47_API double LookAt(double Yaw, const FVector& Ear, const FVector& From);
 SIGNAL47_API bool FirstVoiceMay(double Dist, double Look);
 // Every frame (US47Phones::LookStep): the held first voice, said once it may be. bMayNow: in play, no panel, no cinematic (the
 // abduction is asked here). Begin of a game (FS47FreeformSession::Begin) forgets one held from another.
 SIGNAL47_API void StepFirstVoice(US47Main* M, bool bMayNow);
 SIGNAL47_API void ForgetFirstVoice();
 // The rule itself, which Voice and StepFirstVoice ask (and the self-test): HoldFirst at the flash (true: held, say nothing now; the
 // game's first already had: false). FirstStep each frame at the game's Clock with where it is now (no Mouth: not out): Wait, Say
 // (and the hold is over) or Lapse (its time gone: the next encounter is the first). Who: the held one's kind, -1 none.
 enum class EFirst : uint8 { None, Wait, Say, Lapse };
 SIGNAL47_API bool HoldFirst(bool bFirstHad, int32 Who, double Clock);
 SIGNAL47_API EFirst FirstStep(double Clock, bool bMayNow, const TOptional<FVector>& Mouth, const FVector& Ear, double Yaw, double& OutDist, double& OutLook);
 SIGNAL47_API int32 FirstHeldWho();

 // ---- in the game ----
 // Freeform with the piece in hand.
 SIGNAL47_API bool HasLens(const US47Main* M);
 SIGNAL47_API bool HasFlash(const US47Main* M);
 // F with the camera raised: arm or put off the flash. False: no flash in hand (the key is the flashlight's as before).
 SIGNAL47_API bool ToggleFlash(US47Main* M);
 // The flash went off at a free frame from the camera's place: the screen's moment, the sound, and whoever sees it.
 SIGNAL47_API void Fired(US47Main* M);
 // The viewfinder's line for the lens and the flash ("135 MM / FLASH ON (F)"), empty without either.
 SIGNAL47_API FString ViewfinderLine(const US47Main* M);
 // The notebook's kit page: the camera's pieces, each a name and its state.
 SIGNAL47_API TArray<TPair<FString, FString>> KitLines(const US47Main* M);

 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
