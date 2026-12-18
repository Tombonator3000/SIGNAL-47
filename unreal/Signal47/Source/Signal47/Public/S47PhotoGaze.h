#pragma once

#include "CoreMinimal.h"
#include "S47Gaze.h"

class AS47Web;
class US47FieldCamera;
struct FS47AlbumShot;
class UPrimitiveComponent;

// PHOTO-GAZE-20261203 (Docs/Design/World/NattForNatt/PLAN.md item 7, «Fotoet beviser blikket»; KRITIKK.md 4: "the camera does not force
// the gaze: a photo of the direction counts"; LAERDOM_ANDRE_SPILL.md, «Bildet som utløser og som valg»). A frame taken while a watched
// thing stands (an anchor's: farm:mesa_light, farm:lamp_edge; a place happening's lit thing, place:<id>) AND lies within the camera's own
// frame with a clear line from the lens (S47Gaze::Sees and ClearTo, from the photo camera's place, its view and its lens's field; not
// the walker's eye), on a legible frame (one the Director graded: with s47.photo.Grade 0 none is, and none is marked), is a "seen"
// photograph of that thing: its id is kept on the frame (FS47AlbumShot::GazeSeen, saved as "gz", only when
// set; an older save has none), its grade goes one step up (S47PhotoLoop's FAINT .. CLOSE, never past CLOSE),
// and the developed print says so (SEEN after the grade, and SeenBackLine under it). That night's gaze verdict for the thing is "seen"
// (S47Gaze::PhotoSeen) and the log has "S47: gaze <id> photo seen". A frame pointed the right way without the thing in the frame, or
// with the line to it blocked, gets nothing.
//
// Who stands: each watcher's own place says so once a frame (Stands): its points in Unreal's terms, how far it may be seen, what of
// itself a line may pass, and whether the player is indoors (an outdoor anchor is never seen from inside). A thing not said for
// StaleFrames frames is gone.
//
// s47.photo.GazeProof (1): as above. 0: nothing kept, nothing lifted, nothing shown; exactly as before.
namespace S47PhotoGaze
{
	SIGNAL47_API bool On(); // s47.photo.GazeProof
	inline constexpr uint64 StaleFrames = 3;
	inline constexpr double FrameMargin = .02; // the print's edge: a point this near it is not in the frame

	// ---- who stands now (once a frame from the watcher's place; nothing with the setting off) ----
	SIGNAL47_API void Stands(const FString& Id, int32 Night, TArrayView<const FVector> PointsUE, double RangeUE, double SlackUE,
		TArrayView<UPrimitiveComponent* const> Ignore, bool bIndoors, bool bOwnTarget = false);
	// Same sight as Seen, without stamping the log or the album.
	SIGNAL47_API bool InSight(const AS47Web* Web, const US47FieldCamera& F, const FString& Id);
	// A dark background can hide a legible field subject from the whole-frame meter.
	SIGNAL47_API bool FieldDetail(const FS47AlbumShot& Shot);
	SIGNAL47_API FString PrintCaption(const FS47AlbumShot& Shot);
	inline constexpr const TCHAR* FieldCaption = TEXT("Something shows against the dark.");
	inline FString FieldKey(const FString& Id) { return FString(TEXT("field-manifest:")) + Id; }

	// Retire only this source when its scene changes, without discarding a proven photo.
	SIGNAL47_API void Withdraw(const FString& Id);

	// ---- the pure rules ----
	// Where a point (Unreal's terms) lands on the photograph from EyeUE looking along Rot with a vertical field VFovDeg and the frame's
	// Aspect (as US47FieldCamera::Project): in the frame, inside FrameMargin of its edges, and in front.
	SIGNAL47_API bool InFrame(const FVector& EyeUE, const FRotator& Rot, double VFovDeg, double Aspect, const FVector& AtUE);
	// Half the frame's diagonal (degrees): every point in the frame is within it of the view.
	SIGNAL47_API double FrameConeDeg(double VFovDeg, double Aspect);
	// The best sight of a thing's points from the lens: S47Gaze::Sees within the frame's cone and Range, a point counting only when it is
	// in the frame (InFrame) and Clear. bClear: the photograph shows it.
	SIGNAL47_API S47Gaze::FSight Proves(const FVector& EyeUE, const FRotator& Rot, double VFovDeg, double Aspect, TArrayView<const FVector> PointsUE,
		double RangeUE, S47Gaze::FClear Clear);
	// The grade a seen frame gets: one step up, never past CLOSE; ungraded (or not seen, or bRule off) as it was.
	SIGNAL47_API int32 LiftFor(int32 Grade, bool bSeen, bool bRule);
	inline int32 Lift(int32 Grade, bool bSeen) { return LiftFor(Grade, bSeen, On()); }

	// ---- at the shutter (FS47Album::Expose, the player's own free frame, rendered and graded: a legible one) ----
	// The thing this frame shows (the clearest nearest the middle), or empty. A thing shown: its watcher's verdict that night is seen
	// (S47Gaze::PhotoSeen) and the log line is written.
	SIGNAL47_API FString Seen(const AS47Web* Web, const US47FieldCamera& F, TArrayView<const TPair<FString, FVector2D>> Targets = {});

	// ---- the words on the developed print ----
	inline constexpr const TCHAR* SeenWord = TEXT("SEEN");
	SIGNAL47_API FString BackTail(const FString& GazeSeen);   // " / SEEN" after the place and time (and the grade); empty when not
	SIGNAL47_API FString SeenBackLine(const FString& GazeSeen); // under the grade's line; empty when not

	// Lines "ok/FAIL photo gaze: ..." (in frame and clear: seen; out of the frame: not; blocked: not; the lift; the switch at 0).
	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
