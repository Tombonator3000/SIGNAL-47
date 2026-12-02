#pragma once

#include "CoreMinimal.h"
#include "UObject/WeakObjectPtr.h"
#include "S47PhotoLoop.h"

class US47Main;
class US47FieldCamera;
class US47UI;
class US47Audio;
class UPrimitiveComponent;
struct FS47Viewfinder;
struct FS47AlbumShot;

// A shot's rules right now (why the shutter would or would not fire). bNear: the player is at a case
// frame's subject, so a miss there is a refused case frame and never a free one. (Was chapter one's.)
struct FS47ShotCheck { FString Text; bool bOk = false; bool bNear = false; };
// The free frames (core/album.ts): anything, anywhere, once the camera is had. US47Night hands the album's.
struct FS47FreeShots { TFunction<int32()> Left; TFunction<void()> Expose; };

// REFACTOR-G1-20261119: the field camera in hand and the photo lab's wet bench, as Freeform plays them.
// Moved out of US47Chapter1 (which made the camera, the yard and the keys in main.ts's part of its
// constructor) so the Story chapters can go without touching Freeform. US47Main owns it; the HUD makes it
// before the chapters. The camera, the yard and the keys keep their order (the chapters come after).
// Behaviour in Freeform is the chapter's Freeform path, line for line; outside Freeform (the old Story night that
// developer test runs still start) the camera and the bench do nothing, as chapter one's hooks went with it.
class SIGNAL47_API FS47PhotoLab : public TSharedFromThis<FS47PhotoLab>
{
public:
	explicit FS47PhotoLab(US47Main* InM) : M(InM) {}
	// main.ts: the field camera, the yard, the keys (C, Space, Use and a click while it is up, Esc), the
	// pickup and the wet bench, and the lab door's darkroom line. Once, from the HUD setup.
	void Init();
	// The camera up or down (C), and the shutter (Space; Use or a click while it is up).
	void Toggle();
	void Shutter();
	// Freeform, every frame (AS47Story's Freeform tick): the viewfinder while the camera is up.
	void Update(double Dt);
	// After a start or a Continue: the camera where Freeform keeps it, shown unless it is owned (was RestoreEarlyCamera).
	void Restore();
	// Prologue.reset's part for the camera and the yard (was in US47Chapter1::Reset): down, not had, on its bench.
	void Reset();
	// The camera on its bench (Freeform: the photo lab's archive bench) and the archive's pickup proxy.
	void PlaceCamera();
	void ShowCamera(bool bOn);

	// DARKROOM-BENCH-20261122 (-S47DarkroomTest): one press at the wet bench, as the player's E there; true when the waiting print came out developed.
	bool DevBenchPress();
	// FELT-0212 (s47.photo.ShutterFeel, LiveFocus): a free frame just exposed (US47Night's album, after the Director judged it): the shutter's
	// sound and the screen's hold, felt by what the frame caught (S47PhotoLoop::FeelOf), the data back's word and the frame counter turning
	// over in the finder. Both switches 0: the shutter and the black third of a second as before.
	void ShutterFelt(const FS47AlbumShot& Shot, int32 Left);

	FS47FreeShots Free;          // the album's free frames (US47Night)
	TFunction<bool()> Dark;      // SARO has no power (US47SaroNight)

	// (Story's chapter one set its own camera, bench and shutter hooks here; they went with it, STORY-OUT-20261123:
	// outside Freeform the camera and the bench do nothing.)

private:
	US47Main* M = nullptr;
	FS47ShotCheck Status;
	TOptional<FVector> StoryCameraPosition;
	TWeakObjectPtr<UPrimitiveComponent> ArchivePickupProxy;
	uint8 ArchivePickupCollision = 0;
	TOptional<FVector> HandAt; // PHOTO-GRADE-20261124: where the player was last frame with the camera up
	double HandSmooth = 0;
	// FELT-0212 (S47PhotoLoop.h (f)): the live finder as drawn (smoothed here each frame), the last read of the subject (four times a second),
	// how long the frame has been held still on it, the turn of the view, the attention's last window, and seconds since the last frame.
	FS47LiveFinder Live;
	S47PhotoLoop::FPreview Preview;
	bool bLiveSubject = false, bWasSteady = false;
	double LiveAcc = 1, SteadyFor = 0, TurnSmooth = 0, AttnFrom = -1, AttnWin = 0, SinceShot = 99;
	double PriceSmooth = 0, MeterT = 0; // HORROR-SETS-20261202 (s47.photo.MeterLies): the meter's true reading, smoothed, and its clock
	int32 LastBand = 0;
	TOptional<FRotator> TurnAt;
	void StepLive(double Dt, bool bUp);
	void AttentionTell(double Rise);

	US47FieldCamera* Fcam() const;
	US47UI* Ui() const;
	US47Audio* Au() const;
	void Toast(const FString& T, float Secs = 3.2f) const;
	bool InDark(const FString& Text) const;
	bool EarlyCamera() const;
	FS47ShotCheck Check() const;
	void FreeLine(FS47Viewfinder& V) const;
	FString BenchLabel() const;
	void UseWetBench();
	TArray<TPair<FString, FString>> BenchSteps() const;
	bool BenchStepOnce(const FString& Id, int32 Stage, bool bQuiet, FString& OutTook, FString& OutMore, FString* OutWhy = nullptr);
	void BenchDone(const FString& Id, const FString& TankLine);
	void Interactables();
};
