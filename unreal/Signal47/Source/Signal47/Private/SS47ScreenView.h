#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "Input/Reply.h"
#include "S47Walker.h"
#include "Styling/SlateBrush.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/WeakObjectPtrTemplates.h"
#include "Widgets/SCompoundWidget.h"

class AS47Web;
class AS47Walker;
class FSlateVirtualUserHandle;
class FWidgetPath;
class FWidgetRenderer;
class SImage;
class SVirtualWindow;
class UTextureRenderTarget2D;

// Using one of the station's screens (the receiver console on the centre CRT, the operations
// terminal on the west desk's): the camera goes up to the glass in 0.6 s, the screen's picture is
// drawn on the CRT in the room (its material shows a render target this draws into, at 1280 x 960)
// and the mouse and the keys go to it. The pointer's ray from the camera meets the glass, and the
// point it meets is where the screen's widgets are told the pointer is: they live in a window of
// their own that Slate knows (a virtual window) and get their events as a virtual user's, as
// Unreal drives its widget components. Esc, a click off the glass (and E where nothing is typed)
// step back; the modal closes when the camera is back. Without the room (no such screen in the
// export, no walker) the content stands over the game in the web version's beige bezel instead.
// (THE BLACK MAP draws its room's screens into render targets the same way, BlackMapRoom.cpp.)
// A further physical CRT can supply its own active glass material; SARO screens use the web scene.
struct FS47MountedCrt
{
	FVector Centre, Across, Up;
	FVector2D Size;
	TFunction<void(UTextureRenderTarget2D*)> SetPicture;
};

class SS47ScreenView : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SS47ScreenView) : _Screen(1), _Web(nullptr), _Walker(nullptr), _bUseLeaves(true), _bReadablePicture(false) {}
		SLATE_ARGUMENT(TOptional<FS47MountedCrt>, MountedGlass)
		SLATE_ARGUMENT(int32, Screen)             // AS47Web's CRTs: 0 left, 1 centre, 2 right, 3 ops
		SLATE_ARGUMENT(AS47Web*, Web)
		SLATE_ARGUMENT(AS47Walker*, Walker)
		SLATE_ARGUMENT(bool, bUseLeaves)          // E steps back too (not where E is typed)
		SLATE_ARGUMENT(bool, bReadablePicture)    // show the same CRT page directly after the camera reaches the glass
		SLATE_ARGUMENT(TFunction<void()>, OnLeft) // the camera is back: close the modal
	SLATE_END_ARGS()
	void Construct(const FArguments& InArgs);
	virtual ~SS47ScreenView() override;

	/** What the screen shows, and the widget that has the keys first. bOwnKeyRow (RX-LOOK-20261113): the content has its own row
	 *  of keys (the receiver's frame), so the glass's line of hints is left out and the content has its height. */
	void SetScreen(const TSharedRef<SWidget>& Content, const TSharedPtr<SWidget>& KeysTo, bool bOwnKeyRow = false, TFunction<void()> PageBack = {});
	/** The content's room on the glass (Slate units) with and without the line of hints, for a screen that sizes itself to it. */
	static constexpr float HintRoom = 32.f;
	static float ContentHigh(bool bOwnKeyRow) { return Units * .75f * (1.f - 2.f * ContentInset) - (bOwnKeyRow ? 0.f : HintRoom); }
	/** Step back from the screen (the content's own close). */
	void Leave();
	bool OnGlass() const { return bWorld; }
#if !UE_BUILD_SHIPPING
	bool TypeAtForTest(const SWidget& Field,const FString& Value);
#endif
	/** OPS-READ-20261117: a paper read from this screen lies over it (FS47ScreenUnder). Parked, it lets go of the pointer and its held
	 *  buttons and takes no keys; back from under the paper, its leave keys wait a moment (a held key's repeat, the key that put the
	 *  paper down) before they step back. */
	void SetParked(bool bOn);
	bool Parked() const { return bParked; }
	/** A leave key now steps back (not a repeat, not in the moment after a paper was put down). */
	bool LeaveKeyCounts(const FKeyEvent& E) const;
	/** The widget the screen gives its keys to (on the glass the screen keeps the focus and passes the keys on). */
	TSharedPtr<SWidget> KeyTarget() const { return KeysTo.Pin(); }
 uint64 RenderedFrames() const { return DrawFrames; }
	/** Shared by the physical material mask and pointer hit testing (normalised glass UVs). */
	static constexpr float ApertureInset = .035f, ApertureRadius = .06f;
	// D48-20261110 (Tom: the picture sat small in the glass, a wide dark margin round it): the content's margin inside the
	// picture, as a share of its width (and of its height; the picture is 4:3). Just outside the tube's masked rim
	// (ApertureInset), with the header's first letters and the hint line clear of the rounded corners. Was .075.
	static constexpr float ContentInset = .042f;
	static bool PictureContains(const FVector2D& Pixel);
	static bool AnyWorldScreenActive();
	/** SCREEN-TALL-20261117: a screen in the room has the camera at its glass and stays there (not on the way up or back, no paper over it). */
	static bool AnyWorldScreenSettled();
	/** The camera's turn towards the glass, the glass's pixels and the steps' easing. */
	static bool SelfTest(TArray<FString>& Lines);

	virtual void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime) override;
	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnFocusReceived(const FGeometry& MyGeometry, const FFocusEvent& InFocusEvent) override;
	virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FReply OnKeyUp(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FReply OnAnalogValueChanged(const FGeometry& G, const FAnalogInputEvent& E) override;
	virtual FReply OnKeyChar(const FGeometry& MyGeometry, const FCharacterEvent& InCharacterEvent) override;
	virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseButtonUp(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseButtonDoubleClick(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseMove(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseWheel(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FCursorReply OnCursorQuery(const FGeometry& MyGeometry, const FPointerEvent& CursorEvent) const override;

	static constexpr int32 PicW = 1280, PicH = 960; // the picture's pixels (4:3, as the glass)
	static constexpr float Units = 1200.f;          // its width in Slate units (S47Theme's 1000 mockup px)

private:
	struct FEye { FVector Eye = FVector::ZeroVector; double Yaw = 0, Pitch = 0; };
	uint64 DrawFrames=0;
	int64 RefocusAfter = -1; // a new page's key target: given the keys once the picture has been drawn after this frame (-1: none waiting)
	// PT159-INPUT-20261121: the key that had the keys on the page before (its place among KeepKeys keys), for the same page built again
	int32 KeepKey = -1, KeepKeys = 0;
	bool Refocus() const { return RefocusAfter >= 0 && int64(DrawFrames) > RefocusAfter; }
 int32 Screen = 1;
	TFunction<void(UTextureRenderTarget2D*)> MountedPicture;
	void BindPicture(UTextureRenderTarget2D* Picture);
	TWeakObjectPtr<AS47Web> Web;
	TWeakObjectPtr<AS47Walker> Walker;
	bool bUseLeaves = true, bWorld = false, bLeaving = false, bLeft = false, bStarted = false, bForwarding = false, bKeysLogged = false;
	bool bCountedActive = false;
	bool bCountedSettled = false;
	void CountSettled(bool bOn);
	bool bParked = false;
	double LeaveGraceUntil = 0; // (SetParked(false)): until then, or a key's release, a leave key does nothing
	TFunction<void()> OnLeft;
	TFunction<void()> OnPageBack;
	// the glass: its centre, the way it faces (to the eye), its right and up as the picture runs, its size (cm)
	FVector Centre = FVector::ZeroVector, Normal = FVector::ForwardVector, Right = FVector::RightVector, Up = FVector::UpVector;
	FVector2D Size = FVector2D(37, 28);
	FEye From, To;
	float T = 0.f; // 0 the walker's eye, 1 at the glass
	TFunction<bool(double, const FVector2D&, const FVector2D&, FS47View&)> Before; // the walker's override before this
	TSharedPtr<SVirtualWindow> Window;
	TSharedPtr<SWidget> Content;
	TWeakPtr<SWidget> KeysTo;
	TSharedPtr<FSlateVirtualUserHandle> User;
	FWidgetRenderer* Renderer = nullptr;
	TStrongObjectPtr<UTextureRenderTarget2D> Target;
	FVector2D RasterSize = FVector2D(PicW, PicH);
	FSlateBrush ReadableBrush;
	TSharedPtr<SImage> ReadableImage;
	bool bReadablePicture = false;
	FVector2D Last = FVector2D(-1, -1);
	TSet<FKey> Held;
	// D48-20261110 (D46-21): the real pointer kept inside the window while a screen is on the glass, and the virtual pointer carried along
	// while the glass moves under it
	bool bLocked = false, bGlassMoving = false;
	uint8 PrevLock = 0;
	void HoldPointer();
	void ReleasePointer();

	FEye Now() const;
	void Finish();
	bool KeysInside() const;
	void FocusInside();
	void FitEyeToViewport();
	bool ReadablePictureVisible() const;
	bool RasterContains(const FVector2D& Px) const;
	/** The pointer on the glass, in the picture's pixels; false off the glass (or no ray). */
	bool ToPicture(const FGeometry& G, const FVector2D& ScreenPos, FVector2D& Px) const;
	FWidgetPath PathAt(const FVector2D& Px) const;
	FReply Route(const FGeometry& G, const FPointerEvent& E, int32 Kind);
};
