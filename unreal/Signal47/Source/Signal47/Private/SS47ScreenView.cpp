#include "SS47ScreenView.h"
#include "S47Kit.h"
#include "S47MidnightTerminal.h"

#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/Application/SlateUser.h"
#include "GameFramework/PlayerController.h"
#include "Input/HittestGrid.h"
#include "Layout/ArrangedWidget.h"
#include "Layout/WidgetPath.h"
#include "RenderingThread.h"
#include "SceneView.h"
#include "S47Keys.h"
#include "S47Theme.h"
#include "S47Three.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "Slate/WidgetRenderer.h"
#include "SS47Widgets.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SVirtualWindow.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	constexpr float StepSecs = 0.6f;    // the camera's way to the glass and back
	constexpr float Fill = 0.86f;       // how much of the view's height the glass takes
	constexpr int32 VirtualSlot = 4;    // the screens' virtual user (Unreal's widget interaction uses 0)
	int32 ActiveWorldScreens = 0;
	int32 SettledWorldScreens = 0; // SCREEN-TALL-20261117
	enum ERoute { RMove, RDown, RUp, RDouble, RWheel };

	// a direction in Unreal's space as the walker's yaw and pitch (three.js: the camera looks down -z,
	// Euler YXZ; S47Flow's title camera aims the same way)
	void Aim(const FVector& Dir, double& Yaw, double& Pitch)
	{
		const FVector D(Dir.X, Dir.Z, Dir.Y);
		Yaw = FMath::Atan2(-D.X, -D.Z);
		Pitch = FMath::Atan2(D.Y, FMath::Sqrt(D.X * D.X + D.Z * D.Z));
	}

	// a point on the glass's plane as the picture's pixels (0, 0 its top left)
	FVector2D Pixel(const FVector& P, const FVector& Centre, const FVector& Right, const FVector& Up, const FVector2D& Size)
	{
		const FVector Q = P - Centre;
		return FVector2D((FVector::DotProduct(Q, Right) / Size.X + 0.5) * SS47ScreenView::PicW, (0.5 - FVector::DotProduct(Q, Up) / Size.Y) * SS47ScreenView::PicH);
	}

	float Ease(float T) { return T * T * (3.f - 2.f * T); }
}

bool SS47ScreenView::AnyWorldScreenActive(){return ActiveWorldScreens>0;}
bool SS47ScreenView::AnyWorldScreenSettled(){return SettledWorldScreens>0;}
void SS47ScreenView::CountSettled(bool bOn){if(bOn==bCountedSettled)return;bCountedSettled=bOn;SettledWorldScreens+=bOn?1:-1;}
bool SS47ScreenView::PictureContains(const FVector2D& P)
{
	if(!FMath::IsFinite(P.X)||!FMath::IsFinite(P.Y))return false;
	const FVector2D Half(PicW*(.5-ApertureInset),PicH*(.5-ApertureInset));
	const double Radius=FMath::Min(PicW,PicH)*ApertureRadius;
	const FVector2D D(FMath::Abs(P.X-PicW*.5)-(Half.X-Radius),FMath::Abs(P.Y-PicH*.5)-(Half.Y-Radius));
	return FMath::Sqrt(FMath::Square(FMath::Max(0.,D.X))+FMath::Square(FMath::Max(0.,D.Y)))+FMath::Min(FMath::Max(D.X,D.Y),0.)<=Radius;
}

bool SS47ScreenView::ReadablePictureVisible() const
{
	return bReadablePicture && T>=1.f && !bLeaving && DrawFrames>0;
}

bool SS47ScreenView::RasterContains(const FVector2D& Px) const
{
	return PictureContains(Px/RasterSize*FVector2D(PicW,PicH));
}

void SS47ScreenView::FitEyeToViewport()
{
	if(!Walker.IsValid()||!GEngine||!GEngine->GameViewport)return;
	// Match the projection actually used by this local player's viewport. UE's
	// axis constraint can change its effective vertical FOV in a wide window;
	// deriving distance from the walker's nominal FOV then shrinks the CRT.
	double Dist=0;
	APlayerController* PC=Walker->GetWorld()?Walker->GetWorld()->GetFirstPlayerController():nullptr;
	ULocalPlayer* Player=PC?PC->GetLocalPlayer():nullptr;
	FSceneViewProjectionData Projection;
	if(Player&&GEngine->GameViewport->Viewport&&Player->GetProjectionData(GEngine->GameViewport->Viewport,Projection)&&Projection.IsPerspectiveProjection()&&Projection.IsValidViewRectangle())
	{
		const double ScaleX=FMath::Abs(Projection.ProjectionMatrix.M[0][0]),ScaleY=FMath::Abs(Projection.ProjectionMatrix.M[1][1]);
		if(FMath::IsFinite(ScaleX)&&FMath::IsFinite(ScaleY)&&ScaleX>1e-4&&ScaleY>1e-4)
			Dist=FMath::Max(Size.Y*ScaleY/(2*Fill),Size.X*ScaleX/(2*.94));
	}
	if(!FMath::IsFinite(Dist)||Dist<=0)
	{
		// Initial startup/headless fallback only; normal screen views use the
		// same native projection as pointer deprojection, refreshed every tick.
		FVector2D VP(16,9);GEngine->GameViewport->GetViewportSize(VP);
		const double TanV=FMath::Tan(FMath::DegreesToRadians(FMath::Clamp(double(Walker->Fov),10.,160.)*.5)),Aspect=FMath::Max(.1,VP.X/FMath::Max(1.,VP.Y));
		Dist=FMath::Max(Size.Y/Fill*.5/TanV,Size.X/.94*.5/(TanV*Aspect));
	}
	To.Eye=S47Three::ToThree(Centre+Normal*Dist);Aim(-Normal,To.Yaw,To.Pitch);
}

void SS47ScreenView::Construct(const FArguments& InArgs)
{
	Screen = InArgs._Screen;
	Web = InArgs._Web;
	Walker = InArgs._Walker;
	bUseLeaves = InArgs._bUseLeaves;
	bReadablePicture = InArgs._bReadablePicture;
	if (bReadablePicture) RasterSize = FVector2D(1920,1440);
	OnLeft = InArgs._OnLeft;
	FVector Across;
	bWorld = Web.IsValid() && Walker.IsValid() && FSlateApplication::IsInitialized() && GEngine && GEngine->GameViewport;
	if (bWorld && InArgs._MountedGlass.IsSet())
	{
		const FS47MountedCrt& Glass=InArgs._MountedGlass.GetValue();
		Centre=Glass.Centre; Up=Glass.Up; Across=Glass.Across; Size=Glass.Size;
		MountedPicture=Glass.SetPicture;
		bWorld=bool(MountedPicture);
	}
	else if(bWorld) bWorld=Web->CrtGlass(Screen,Centre,Up,Across,Size);
	if (bWorld)
	{
		// the glass faces the eye; its right is the eye's right looking at it
		const FVector Eye = Walker->EyeUE();
		Normal = FVector::CrossProduct(Across, Up).GetSafeNormal();
		if (MountedPicture)
			Normal=-Normal; // The physical display fixes left/right even if the player approaches the case from the side.
		else if (FVector::DotProduct(Normal, Eye - Centre) < 0) Normal = -Normal;
		Right = FVector::CrossProduct(Normal, Up).GetSafeNormal();
		// close enough that the glass fills most of the view (the walker's vertical field of view)
		FitEyeToViewport();
		Target.Reset(FWidgetRenderer::CreateTargetFor(RasterSize, TF_Bilinear, true));
		bWorld = Target.IsValid();
		if (bWorld)
		{
			// opaque: the screen's material takes the picture's colour whatever its alpha says
			Target->ClearColor = FLinearColor::Black;
			Target->UpdateResourceImmediate(true);
		}
	}
	if (bWorld)
	{
		// linear out: the target is sRGB and does the encoding itself (Slate's own gamma on top of it
		// lifted the dark phosphor to a grey green)
		Renderer = new FWidgetRenderer(false);
		Window = SNew(SVirtualWindow).Size(RasterSize);
		Window->SetIsFocusable(true);
		FSlateApplication::Get().RegisterVirtualWindow(Window.ToSharedRef());
		User = FSlateApplication::Get().FindOrCreateVirtualUser(VirtualSlot);
		++ActiveWorldScreens;bCountedActive=true;
	}
}

void SS47ScreenView::BindPicture(UTextureRenderTarget2D* Picture)
{
	if (MountedPicture) MountedPicture(Picture);
	else if (AS47Web* Wb=Web.Get()) Wb->SetCrtPicture(Screen,Picture);
}

SS47ScreenView::~SS47ScreenView()
{
	ReleasePointer();
	if(bCountedActive){--ActiveWorldScreens;bCountedActive=false;}
	CountSettled(false);
	if (!bWorld) return;
	if (bStarted && !bLeft)
	{
		// closed from elsewhere (another view opened over it): the walker has its eyes back at once
		if (AS47Walker* W = Walker.Get()) W->CameraOverride = Before;
		BindPicture(nullptr);
	}
	if (FSlateApplication::IsInitialized() && Window.IsValid()) FSlateApplication::Get().UnregisterVirtualWindow(Window.ToSharedRef());
	User.Reset();
	if (Renderer) BeginCleanup(Renderer);
	Renderer = nullptr;
}

void SS47ScreenView::SetScreen(const TSharedRef<SWidget>& InContent, const TSharedPtr<SWidget>& InKeysTo, bool bOwnKeyRow, TFunction<void()> PageBack)
{
	OnPageBack=MoveTemp(PageBack);
	S47_USING_THEME
	// PT159-INPUT-20261121: a page built again in the same shape (a row picked, a key pressed) keeps the keys on the same key
	const bool bRefocusFallback = !bWorld && FSlateApplication::IsInitialized() && (HasKeyboardFocus() || HasFocusedDescendants());
	KeepKey = -1; KeepKeys = 0;
	if (bWorld && Content.IsValid() && User.IsValid() && FSlateApplication::IsInitialized() && KeysInside())
	{
		const TSharedPtr<SWidget> Had = FSlateApplication::Get().GetUserFocusedWidget(User->GetUserIndex());
		const TArray<TSharedRef<SWidget>> Old = S47Kit::KeysIn(Content.ToSharedRef());
		for (int32 I = 0; Had.IsValid() && I < Old.Num(); ++I) if (Old[I] == Had) { KeepKey = I; KeepKeys = Old.Num(); break; }
	}
	Content = InContent;
	const TSharedPtr<SWidget> WasKeys = KeysTo.Pin();
	KeysTo = InKeysTo.IsValid() ? InKeysTo : TSharedPtr<SWidget>(InContent);
	// OPS-RECORDS-FIX-20261115: a page built again on the glass (a tab, a pick) gives the keys to its new target once it has been
	// laid out (drawn once). Before, the keys stayed where they were while the focus was anywhere in the window, and a first page
	// whose target takes no focus (the frame's SOverlay) left the focus on the window itself: the pad's D-pad never reached the
	// new page's list (Tom plays with the pad on the TV).
	if (bWorld && KeysTo.Pin() != WasKeys) RefocusAfter = int64(DrawFrames);
	// the way back, as the menus show their keys (.keys)
	const TSharedRef<SWidget> Hints = KeyHints({ { TEXT("ESC"), TEXT("BACK"), [this] { Leave(); } } });
	if (bWorld)
	{
		// Controls and instructions live inside the same physical aperture. The
		// outer image is masked by the world material, never a second HUD bezel.
		// D48-20261110: the content out to ContentInset of the picture (was 7.5 %), the hint line stepped in from the corner
		// RX-LOOK-20261113: a screen with its own row of keys (the receiver's frame) has the whole height
		const float Scan=bReadablePicture ? 0.f : .22f;
		if (bOwnKeyRow) Window->SetContent(SNew(SS47CrtGlass).Scan(Scan)[SNew(SBox).Padding(FMargin(Units*ContentInset,Units*.75f*ContentInset))[InContent]]);
		else Window->SetContent(SNew(SS47CrtGlass).Scan(Scan)
		 [SNew(SBox).Padding(FMargin(Units*ContentInset,Units*.75f*ContentInset))
		  [SNew(SVerticalBox)
		   +SVerticalBox::Slot().FillHeight(1)[InContent]
		   // R8A-20261117 (the terminal critic: the key line was too faint and small to read on the glass): full phosphor, 20
		   +SVerticalBox::Slot().AutoHeight().Padding(FMargin(14,8,4,6))
		    [SNew(STextBlock).Text(FText::FromString(TEXT("ESC / RETURN TO ROOM     CLICK / SELECT     SCROLL / PAGE"))).Font(S47Style::Mono(20)).ColorAndOpacity(Css(0x8cffa4,1.f))]]]);
		if (bReadablePicture && !ReadableImage)
		{
			ReadableBrush.SetResourceObject(Target.Get());
			ReadableBrush.ImageSize=RasterSize;
			ReadableBrush.DrawAs=ESlateBrushDrawType::Image;
			// Keep a single interactive Slate tree. At the end of the camera move this picture
			// bypasses the curved mesh, scene resolution, bloom and temporal reconstruction.
			ChildSlot[SNew(SOverlay)
				.Visibility_Lambda([this]{return ReadablePictureVisible()? EVisibility::HitTestInvisible : EVisibility::Hidden;})
				+SOverlay::Slot()[SNew(SBorder).BorderImage(White()).BorderBackgroundColor(Css(0x020306,.64f))]
				+SOverlay::Slot().Padding(FMargin(16,12))
				[SNew(SScaleBox).Stretch(EStretch::ScaleToFit)
				 [SNew(SBox).WidthOverride(Units).HeightOverride(Units*.75f)
				  [SAssignNew(ReadableImage,SImage).Image(&ReadableBrush)]]]];
		}
		else if (!bReadablePicture) ChildSlot[SNew(SBox)];
		return;
	}
	// .overlay { background: rgba(2,3,6,.72) } and the .crt in its bezel, 960 px wide
	ChildSlot
	[
		SNew(SOverlay)
		+ SOverlay::Slot()[SNew(SBorder).BorderImage(White()).BorderBackgroundColor(Css(0x020306, 0.72f))]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(Px(960) + 2 * Px(16))[SNew(SS47CrtGlass).bBezel(true)[InContent]]
		]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0, 0, 0, Px(26))[Hints]
	];
	if (bRefocusFallback)
		FSlateApplication::Get().SetKeyboardFocus(S47Kit::FocusTargetIn(KeysTo.Pin().ToSharedRef()),EFocusCause::Navigation);
}

void SS47ScreenView::SetParked(bool bOn)
{
	if (bParked == bOn) return;
	bParked = bOn;
	if (bOn)
	{
		// the button that opened the paper is let go on the glass as well, and the real pointer is free for the paper
		Held.Reset();
		if (FSlateApplication::IsInitialized())
		{
			if (User.IsValid()) FSlateApplication::Get().ReleaseAllPointerCapture(User->GetUserIndex());
			if (HasMouseCapture()) FSlateApplication::Get().ReleaseAllPointerCapture();
		}
		LeaveGraceUntil = 0;
	}
	else LeaveGraceUntil = FPlatformTime::Seconds() + .6;
}

bool SS47ScreenView::LeaveKeyCounts(const FKeyEvent& E) const
{
	return !bParked && !E.IsRepeat() && FPlatformTime::Seconds() >= LeaveGraceUntil;
}

void SS47ScreenView::Leave()
{
	if (bLeft) return;
	if (bWorld && bStarted)
	{
		bLeaving = true;
		CountSettled(false); // (the moment the step back begins)
		return;
	}
	Finish();
}

void SS47ScreenView::Finish()
{
	if (bLeft) return;
	bLeft = true;
	ReleasePointer();
	if(bCountedActive){--ActiveWorldScreens;bCountedActive=false;}
	CountSettled(false);
	if (bStarted)
	{
		if (AS47Walker* W = Walker.Get()) W->CameraOverride = Before;
		BindPicture(nullptr);
	}
	const TSharedRef<SWidget> Keep = AsShared();
	if (OnLeft) OnLeft();
}

SS47ScreenView::FEye SS47ScreenView::Now() const
{
	const double E = Ease(T);
	FEye V;
	V.Eye = FMath::Lerp(From.Eye, To.Eye, E);
	V.Yaw = From.Yaw + FMath::FindDeltaAngleRadians(From.Yaw, To.Yaw) * E;
	V.Pitch = FMath::Lerp(From.Pitch, To.Pitch, E);
	return V;
}

void SS47ScreenView::Tick(const FGeometry& G, const double InCurrentTime, const float Dt)
{
	SCompoundWidget::Tick(G, InCurrentTime, Dt);
	if (!bWorld || bLeft) return;
	AS47Walker* W = Walker.Get();
	AS47Web* Wb = Web.Get();
	if (!W || !Wb || !Content.IsValid()) { Finish(); return; }
	FitEyeToViewport();
	if (!bStarted)
	{
		// from where the walker's eye is now; the walker's camera is this view's until it is back
		bStarted = true;
		From.Eye = S47Three::ToThree(W->EyeUE());
		From.Yaw = W->Yaw;
		From.Pitch = W->Pitch;
		Before = W->CameraOverride;
		const TWeakPtr<SS47ScreenView> Self = StaticCastSharedRef<SS47ScreenView>(AsShared());
		W->CameraOverride = [Self](double, const FVector2D&, const FVector2D&, FS47View& Out)
		{
			const TSharedPtr<SS47ScreenView> V = Self.Pin();
			if (!V.IsValid()) return false;
			const FEye E = V->Now();
			Out.Eye = E.Eye;
			Out.Yaw = E.Yaw;
			Out.Pitch = E.Pitch;
			Out.Roll = 0;
			return true;
		};
		BindPicture(Target.Get());
		UE_LOG(LogTemp, Display, TEXT("S47: screen %d in use on the glass (%.0f x %.0f cm)"), Screen, Size.X, Size.Y);
	}
	T = bLeaving ? FMath::Max(0.f, T - Dt / StepSecs) : FMath::Min(1.f, T + Dt / StepSecs);
	CountSettled(!bLeaving && !bParked && T >= 1.f);
	HoldPointer();
	// D48-20261110 (D46-21): while the camera is still going up to the glass or back, the glass slides under a pointer that sends no
	// move of its own, so the screen kept showing the pointer where the glass had been (the sky plot's reticle stood off from the
	// hand). Carry the virtual pointer to where the real one now meets the glass, every frame it moves, and once more as it stops.
	const bool bMovingNow = bLeaving || T < 1.f;
	if ((bMovingNow || bGlassMoving) && Held.IsEmpty() && FSlateApplication::IsInitialized())
	{
		const FVector2D Cursor = FSlateApplication::Get().GetCursorPos();
		const FPointerEvent Carry(0, 0, Cursor, Cursor, TSet<FKey>(), FKey(), 0.f, FSlateApplication::Get().GetModifierKeys());
		Route(G, Carry, RMove);
	}
	bGlassMoving = bMovingNow;
	// opening the modal gave every user (this one too) the modal's focus: the keys go to the screen
	if (!KeysInside() || Refocus()) FocusInside();
	Renderer->DrawWindow(Target.Get(), Window->GetHittestGrid(), Window.ToSharedRef(), RasterSize.X / Units, RasterSize, Dt);
 ++DrawFrames;
	if (bLeaving && T <= 0.f) Finish();
}

// D48-20261110 (D46-21): the pointer over the sky plot has no cursor of its own (the plot draws a reticle), and a UI-only modal
// leaves the real pointer free (DoNotLock): it slid out past the window's edge or to the other monitor with nothing to see where it
// went, and the reticle stopped following. While a screen is on the glass the pointer stays inside the game's viewport.
void SS47ScreenView::HoldPointer()
{
	UGameViewportClient* Vp = GEngine ? GEngine->GameViewport : nullptr;
	if (!Vp || bLeft) return;
	if (!bLocked) { PrevLock = uint8(Vp->GetMouseLockMode()); bLocked = true; }
	// (a new input mode set by the menus under it puts the lock back to what it was; asked again each frame, it logs only on a change)
	if (Vp->GetMouseLockMode() != EMouseLockMode::LockAlways) Vp->SetMouseLockMode(EMouseLockMode::LockAlways);
}

void SS47ScreenView::ReleasePointer()
{
	if (!bLocked) return;
	bLocked = false;
	if (UGameViewportClient* Vp = GEngine ? GEngine->GameViewport : nullptr) Vp->SetMouseLockMode(EMouseLockMode(PrevLock));
}

bool SS47ScreenView::KeysInside() const
{
	if (!User.IsValid() || !Window.IsValid() || !FSlateApplication::IsInitialized()) return false;
	for (TSharedPtr<SWidget> F = FSlateApplication::Get().GetUserFocusedWidget(User->GetUserIndex()); F.IsValid(); F = F->GetParentWidget())
	{
		if (F == Window) return true;
	}
	return false;
}

void SS47ScreenView::FocusInside()
{
	if (!User.IsValid() || !FSlateApplication::IsInitialized()) return;
	TSharedPtr<SWidget> K = KeysTo.Pin();
	if (!K.IsValid()) K = Content;
	if (!K.IsValid()) return;
	RefocusAfter = -1;
	// PT159-INPUT-20261121 (playtest of 0.9.159, OPS: Down, Enter, the D-pad and A did nothing, only a click did): a page whose key
	// target takes no keys itself (the terminal's frame) left them on the glass's window, where nothing answers them. The keys now go
	// to the page's own key: the one that had them before when the page was built again in the same shape, else its default key
	// (S47Kit::DefaultFocus: the first primary key, else the first key), shown with Slate's focus frame. From there the arrows and
	// the D-pad move between the keys and Enter, Space and A press them (SButton's accept), as a click does.
	EFocusCause Cause = EFocusCause::SetDirectly;
	if (!K->SupportsKeyboardFocus())
	{
		const TArray<TSharedRef<SWidget>> Keys = S47Kit::KeysIn(K.ToSharedRef());
		const TSharedPtr<SWidget> Key = KeepKey >= 0 && Keys.Num() == KeepKeys && Keys.IsValidIndex(KeepKey) ? TSharedPtr<SWidget>(Keys[KeepKey]) : S47Kit::DefaultFocus(K.ToSharedRef());
		if (Key.IsValid()) { K = Key; Cause = EFocusCause::Navigation; }
	}
	FSlateApplication::Get().SetUserFocus(User->GetUserIndex(), K, Cause);
	if (!bKeysLogged) UE_LOG(LogTemp, Display, TEXT("S47: screen %d keys to %s (%s)"), Screen, *K->GetTypeAsString(), KeysInside() ? TEXT("on the glass") : TEXT("NOT on the glass"));
	bKeysLogged = true;
}

FReply SS47ScreenView::OnFocusReceived(const FGeometry& MyGeometry, const FFocusEvent& InFocusEvent)
{
	// over the game (no glass): the content has the keys itself
	if (!bWorld)
	{
		const TSharedPtr<SWidget> K = KeysTo.Pin();
		if (K.IsValid()) return FReply::Handled().SetUserFocus(S47Kit::FocusTargetIn(K.ToSharedRef()), EFocusCause::Navigation);
	}
	return FReply::Handled();
}

bool SS47ScreenView::ToPicture(const FGeometry& G, const FVector2D& ScreenPos, FVector2D& Px) const
{
	if (ReadablePictureVisible() && ReadableImage)
	{
		const FGeometry& Image=ReadableImage->GetCachedGeometry();
		const FVector2D Extent=Image.GetLocalSize();
		if (Extent.X>0. && Extent.Y>0.)
		{
			Px=Image.AbsoluteToLocal(ScreenPos)/Extent*RasterSize;
			return true;
		}
	}
	const AS47Walker* W = Walker.Get();
	APlayerController* PC = W && W->GetWorld() ? W->GetWorld()->GetFirstPlayerController() : nullptr;
	if (!PC || !GEngine || !GEngine->GameViewport) return false;
	FVector2D VP;
	GEngine->GameViewport->GetViewportSize(VP);
	const FVector2D L = G.AbsoluteToLocal(ScreenPos), S = G.GetLocalSize();
	if (S.X <= 0 || S.Y <= 0) return false;
	FVector O, D;
	if (!PC->DeprojectScreenPositionToWorld(L.X / S.X * VP.X, L.Y / S.Y * VP.Y, O, D)) return false;
	const double Den = FVector::DotProduct(D, Normal);
	if (Den > -1e-6) return false;
	const double K = FVector::DotProduct(Centre - O, Normal) / Den;
	if (K <= 0) return false;
	Px = Pixel(O + D * K, Centre, Right, Up, Size)/FVector2D(PicW,PicH)*RasterSize;
	return true;
}

#if !UE_BUILD_SHIPPING
bool SS47ScreenView::TypeAtForTest(const SWidget& Field,const FString& Value)
{
	auto* W=Walker.Get();
	auto* PC=W && W->GetWorld() ? W->GetWorld()->GetFirstPlayerController() : nullptr;
	if(!PC || !Window || !bWorld || bLeaving || T<1.) return false;
	const FGeometry& Box=Field.GetCachedGeometry();
	FVector2D PixelPoint=Box.LocalToAbsolute(Box.GetLocalSize()*.5);
	if(!PathAt(PixelPoint).ContainsWidget(&Field)) return false;
	const FGeometry& Geometry=GetCachedGeometry();
	FVector2D Absolute;
	if(ReadablePictureVisible() && ReadableImage)
	{
		const FGeometry& Image=ReadableImage->GetCachedGeometry();
		Absolute=Image.LocalToAbsolute(PixelPoint/RasterSize*Image.GetLocalSize());
	}
	else
	{
		const FVector PlanePoint=Centre+Right*((PixelPoint.X/RasterSize.X-.5)*Size.X)+Up*((.5-PixelPoint.Y/RasterSize.Y)*Size.Y);
		FVector2D InViewport,ViewportSize;
		if(!PC->ProjectWorldLocationToScreen(PlanePoint,InViewport)) return false;
		GEngine->GameViewport->GetViewportSize(ViewportSize);
		Absolute=Geometry.LocalToAbsolute(InViewport/ViewportSize*Geometry.GetLocalSize());
	}
	FVector2D Hit;
	if(!ToPicture(Geometry,Absolute,Hit) || !PathAt(Hit).ContainsWidget(&Field)) return false;
	auto& App=FSlateApplication::Get();
	const auto Mods=App.GetModifierKeys();
	const TSet<FKey> Down={EKeys::LeftMouseButton},None;
	App.SetCursorPos(Absolute);
	App.ProcessMouseButtonDownEvent(nullptr,FPointerEvent(0,Absolute,Absolute,Down,EKeys::LeftMouseButton,0,Mods));
	App.ProcessMouseButtonUpEvent(FPointerEvent(0,Absolute,Absolute,None,EKeys::LeftMouseButton,0,Mods));
	for(TCHAR C:Value)
	{
		const FKey Key=C==' ' ? EKeys::SpaceBar : FKey(FName(*FString::Chr(FChar::ToUpper(C))));
		App.ProcessKeyDownEvent(FKeyEvent(Key,Mods,0,false,C,0));
		App.ProcessKeyCharEvent(FCharacterEvent(C,Mods,0,false));
		App.ProcessKeyUpEvent(FKeyEvent(Key,Mods,0,false,C,0));
	}
	return true;
}
#endif

FWidgetPath SS47ScreenView::PathAt(const FVector2D& Px) const
{
	TArray<FWidgetAndPointer> Hits = Window->GetHittestGrid().GetBubblePath(Px, 0.f, false, INDEX_NONE);
	const FVirtualPointerPosition V(Px, Last.X > -1 ? Last : Px);
	for (FWidgetAndPointer& H : Hits) H.SetPointerPosition(V);
	return FWidgetPath(Hits);
}

FReply SS47ScreenView::Route(const FGeometry& G, const FPointerEvent& E, int32 Kind)
{
	if (bParked) return FReply::Handled().ReleaseMouseCapture();
	if (!bWorld || !bStarted || bLeft || !User.IsValid()) return FReply::Unhandled();
	FVector2D Px=-RasterSize;
	const bool bRay = ToPicture(G, E.GetScreenSpacePosition(), Px);
	const bool bOn = bRay && !bLeaving && RasterContains(Px);
	// a click off the glass steps back (.overlay: a click on the backdrop closes)
	if (Kind == RDown && !bOn && Held.IsEmpty())
	{
		Leave();
		return FReply::Handled();
	}
	if (Kind == RDown || Kind == RDouble) Held.Add(E.GetEffectingButton());
	else if (Kind == RUp) Held.Remove(E.GetEffectingButton());
	const bool bButton = Kind == RDown || Kind == RUp || Kind == RDouble;
	const FPointerEvent V(User->GetUserIndex(), 0, Px, Last.X > -1 ? Last : Px, Held, bButton ? E.GetEffectingButton() : FKey(), Kind == RWheel ? E.GetWheelDelta() : 0.f, E.GetModifierKeys());
	const FWidgetPath Path = bOn ? PathAt(Px) : FWidgetPath();
	Last = Px;
	FSlateApplication& App = FSlateApplication::Get();
	bForwarding = true;
	switch (Kind)
	{
	case RMove: App.RoutePointerMoveEvent(Path, V, false); break;
	case RDown: App.RoutePointerDownEvent(Path, V); break;
	case RUp: App.RoutePointerUpEvent(Path, V); break;
	case RDouble: App.RoutePointerDoubleClickEvent(Path, V); break;
	default: App.RouteMouseWheelOrGestureEvent(Path, V, nullptr); break;
	}
	bForwarding = false;
	// OPS-READ-20261117: the click opened a paper over the screen (SetParked): it keeps neither the pointer nor the button
	if (bParked) return FReply::Handled().ReleaseMouseCapture();
	// the real pointer stays with the screen while a button is held (a drag that leaves the window)
	if (Kind == RDown || Kind == RDouble) return FReply::Handled().CaptureMouse(SharedThis(this));
	if (Kind == RUp && Held.IsEmpty()) return FReply::Handled().ReleaseMouseCapture();
	return FReply::Handled();
}

FReply SS47ScreenView::OnMouseButtonDown(const FGeometry& G, const FPointerEvent& E)
{
	if (!bWorld)
	{
		// over the game: a click beside the screen closes it (the screen keeps its own clicks)
		Leave();
		return FReply::Handled();
	}
	return Route(G, E, RDown);
}

FReply SS47ScreenView::OnMouseButtonUp(const FGeometry& G, const FPointerEvent& E) { return Route(G, E, RUp); }
FReply SS47ScreenView::OnMouseButtonDoubleClick(const FGeometry& G, const FPointerEvent& E) { return bWorld ? Route(G, E, RDouble) : FReply::Unhandled(); }
FReply SS47ScreenView::OnMouseMove(const FGeometry& G, const FPointerEvent& E) { return Route(G, E, RMove); }
FReply SS47ScreenView::OnMouseWheel(const FGeometry& G, const FPointerEvent& E) { return Route(G, E, RWheel); }

FCursorReply SS47ScreenView::OnCursorQuery(const FGeometry& G, const FPointerEvent& E) const
{
	if (!bWorld || !bStarted || bLeft || !Window.IsValid()) return FCursorReply::Unhandled();
	FVector2D Px;
	if (!ToPicture(G, E.GetScreenSpacePosition(), Px) || !RasterContains(Px)) return FCursorReply::Cursor(EMouseCursor::Default);
	// what the widget under the pointer on the glass would show
	const FWidgetPath Path = PathAt(Px);
	const FPointerEvent V(User.IsValid() ? User->GetUserIndex() : 0, 0, Px, Px, TSet<FKey>(), FKey(), 0.f, E.GetModifierKeys());
	for (int32 i = Path.Widgets.Num() - 1; i >= 0; --i)
	{
		const FArrangedWidget& A = Path.Widgets[i];
		const FCursorReply R = A.Widget->OnCursorQuery(A.Geometry, V);
		if (R.IsEventHandled()) return R;
	}
	return FCursorReply::Cursor(EMouseCursor::Default);
}

FReply SS47ScreenView::OnKeyDown(const FGeometry& G, const FKeyEvent& E)
{
	if (bForwarding) return FReply::Unhandled();
	const FKey K = E.GetKey();
	// (use's other key, Enter, and Space press the key chosen on the screen)
	if (bParked) return FReply::Unhandled(); // (OPS-READ-20261117: the paper over it has the keys)
	if (K == EKeys::Escape || K == EKeys::Gamepad_FaceButton_Right || (bUseLeaves && !K.IsGamepadKey() && S47Keys::Is(TEXT("use"), K) && K != EKeys::Enter && K != EKeys::SpaceBar))
	{
		if (LeaveKeyCounts(E))
		{
			if (auto Back=OnPageBack) Back();
			else Leave();
		}
		return FReply::Handled();
	}
	if (!bWorld) return FReply::Unhandled();
	if (bLeaving || !User.IsValid()) return FReply::Handled();
	if (!KeysInside() || Refocus()) FocusInside();
	bForwarding = true;
	FSlateApplication::Get().ProcessKeyDownEvent(FKeyEvent(K, E.GetModifierKeys(), User->GetUserIndex(), E.IsRepeat(), E.GetCharacter(), E.GetKeyCode()));
	bForwarding = false;
	return FReply::Handled();
}

FReply SS47ScreenView::OnKeyUp(const FGeometry& G, const FKeyEvent& E)
{
	if (bParked) return FReply::Unhandled();
	LeaveGraceUntil = 0; // (the key that put the paper down is up)
	if (bForwarding || !bWorld || !User.IsValid()) return FReply::Unhandled();
	bForwarding = true;
	FSlateApplication::Get().ProcessKeyUpEvent(FKeyEvent(E.GetKey(), E.GetModifierKeys(), User->GetUserIndex(), E.IsRepeat(), E.GetCharacter(), E.GetKeyCode()));
	bForwarding = false;
	return FReply::Handled();
}

FReply SS47ScreenView::OnAnalogValueChanged(const FGeometry& G, const FAnalogInputEvent& E)
{
	if (!bWorld) return SCompoundWidget::OnAnalogValueChanged(G,E);
	if (bForwarding || bParked) return FReply::Unhandled();
	if (bLeaving || !User.IsValid()) return FReply::Handled();
	if (E.GetKey()!=EKeys::Gamepad_LeftX && E.GetKey()!=EKeys::Gamepad_LeftY) return FReply::Unhandled();
	if (!KeysInside() || Refocus()) FocusInside();
	// Route both deflection and release to the same Slate user as the buttons on the glass.
	TGuardValue<bool> Forward(bForwarding,true);
	FSlateApplication::Get().ProcessAnalogInputEvent(FAnalogInputEvent(E.GetKey(),E.GetModifierKeys(),
		E.GetInputDeviceId(),E.IsRepeat(),E.GetCharacter(),E.GetKeyCode(),E.GetAnalogValue(),User->GetUserIndex()));
	return FReply::Handled();
}

FReply SS47ScreenView::OnKeyChar(const FGeometry& G, const FCharacterEvent& E)
{
	if (bParked) return FReply::Unhandled();
	if (bForwarding || !bWorld || bLeaving || !User.IsValid()) return FReply::Unhandled();
	bForwarding = true;
	FSlateApplication::Get().ProcessKeyCharEvent(FCharacterEvent(E.GetCharacter(), E.GetModifierKeys(), User->GetUserIndex(), E.IsRepeat()));
	bForwarding = false;
	return FReply::Handled();
}

bool SS47ScreenView::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&](bool bPass, const FString& What) { Lines.Add(FString::Printf(TEXT("%s screen view: %s"), bPass ? TEXT("ok  ") : TEXT("FAIL"), *What)); bOk &= bPass; };
	// the walker's yaw and pitch from a direction turn its camera that way
	for (const FVector& Dir : { FVector(1, 0, 0), FVector(0, -1, 0), FVector(-0.3, 0.9, -0.2).GetSafeNormal(), FVector(0.2, 0.1, 0.97).GetSafeNormal() })
	{
		double Yaw = 0, Pitch = 0;
		Aim(Dir, Yaw, Pitch);
		const FVector Got = S47Three::CameraRotation(Yaw, Pitch).Vector();
		Check(FVector::DotProduct(Got, Dir) > 0.9999, FString::Printf(TEXT("aim at (%.2f, %.2f, %.2f) looks along (%.2f, %.2f, %.2f)"), Dir.X, Dir.Y, Dir.Z, Got.X, Got.Y, Got.Z));
	}
	// the glass's centre is the picture's middle, its top right corner the picture's (PicW, 0)
	const FVector C(100, 200, 90), R(0, -1, 0), U(0, 0, 1);
	const FVector2D S(37, 28);
	const FVector2D Mid = Pixel(C, C, R, U, S), Corner = Pixel(C + R * S.X / 2 + U * S.Y / 2, C, R, U, S);
	Check(Mid.Equals(FVector2D(PicW / 2, PicH / 2), 0.01) && Corner.Equals(FVector2D(PicW, 0), 0.01), FString::Printf(TEXT("glass to pixels: middle %s, top right %s"), *Mid.ToString(), *Corner.ToString()));
	Check(PictureContains(Mid)&&!PictureContains(FVector2D(0,0))&&!PictureContains(FVector2D(PicW*ApertureInset,PicH*ApertureInset)),TEXT("rounded glass accepts centre and rejects the clipped corner/background"));
	// D48-20261110: the content's first header letters (12 units in and down from its corner, as Frame pads them) and its left
	// edge at mid height are on the glass; the masked rim outside the content never is
	const double InX=ContentInset+12./Units,InY=ContentInset+12./(Units*.75);
	Check(ContentInset>ApertureInset&&PictureContains(FVector2D(PicW*InX,PicH*InY))&&PictureContains(FVector2D(PicW*(ContentInset+.002),PicH*.5))&&!PictureContains(FVector2D(PicW*.01,PicH*.5)),
		FString::Printf(TEXT("content margin %.1f %% is hittable to its corner (%.0f, %.0f px); outer bezel is never a hidden control"),ContentInset*100,PicW*InX,PicH*InY));
	int32 Left = 0;
	const TSharedRef<SS47ScreenView> Fallback = SNew(SS47ScreenView).OnLeft([&Left] { ++Left; });
	const auto Key = [](const FKey& K) { return FKeyEvent(K, FModifierKeysState(), 0, false, 0, 0); };
	Check(!Fallback->OnKeyDown(FGeometry(), Key(EKeys::Gamepad_FaceButton_Bottom)).IsEventHandled() && Left == 0, TEXT("A stays available to fallback screen content, never use-to-leave"));
	Fallback->OnKeyDown(FGeometry(), Key(EKeys::Gamepad_FaceButton_Right));
	Check(Fallback->OnKeyDown(FGeometry(), Key(EKeys::Gamepad_FaceButton_Right)).IsEventHandled() && Left == 1, TEXT("B leaves a fallback screen exactly once"));
	if (FSlateApplication::IsInitialized())
	{
		const auto First=S47Kit::Button(TEXT("Show on-screen keys"),[]{});
		Fallback->SetScreen(S47Kit::Col({First}),nullptr);
		Check(Fallback->OnFocusReceived(FGeometry(),FFocusEvent(EFocusCause::Navigation,0)).GetUserFocusRecepient()==First,
			TEXT("fallback CRT gives focus to a usable program key"));
		Check(S47MidnightTerminal::ControlsSelfTest(),TEXT("Caliche county keyboard accepts a name, space and account punctuation with A and submits the existing search field"));
	}
	bOk &= SS47Document::SelfTest(Lines);
	bOk &= SS47Ops::SelfTest(Lines);
	bOk &= S47WidgetInput::SelfTest(Lines);
	Check(Ease(0.f) == 0.f && Ease(1.f) == 1.f && FMath::IsNearlyEqual(Ease(0.5f), 0.5f), TEXT("the steps ease in and out"));
	Check(S47Theme::GrabCursor(false) != EMouseCursor::None && S47Theme::GrabCursor(true) != EMouseCursor::None, TEXT("the case board's grab cursor is one that shows"));
	return bOk;
}
