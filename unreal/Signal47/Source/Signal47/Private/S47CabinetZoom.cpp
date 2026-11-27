#include "S47CabinetZoom.h"
#include "S47Three.h"
#include "S47Walker.h"

#include "Containers/Ticker.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Layout/Geometry.h"
#include "SceneView.h"

// CABINET-ZOOM-20261127 (S47CabinetZoom.h): the camera in to an array cabinet's face for a repair by hand, and the photograph laid on it.

namespace S47CabinetZoomLocal
{
	TAutoConsoleVariable<int32> CvCabinetZoom(TEXT("s47.array.CabinetZoom"), 1,
		TEXT("Array repair by hand (TOM-1127-11): 1 the camera goes in to the cabinet's open face, as at a SARO PC, and the job's photograph is laid on it, its step and keys in a strip under it; 0 the framed box low in the view as before."));
	float Ease(float K) { K = FMath::Clamp(K, 0.f, 1.f); return K * K * (3.f - 2.f * K); }
	// the walker's yaw and pitch looking along D (three.js terms: S47CameraMoment::LookAt)
	void Aim(const FVector& D, double& Yaw, double& Pitch)
	{
		const FVector N = D.GetSafeNormal();
		if (N.IsNearlyZero()) return;
		Pitch = FMath::Asin(FMath::Clamp(N.Y, -1., 1.));
		Yaw = FMath::Atan2(-N.X, -N.Z);
	}
	// the projection's scales as the local player's viewport has them (SS47ScreenView::FitEyeToViewport); the walker's field of view else
	bool Scales(AS47Walker* W, double& X, double& Y)
	{
		X = Y = 0;
		if (!W || !GEngine || !GEngine->GameViewport) return false;
		APlayerController* PC = W->GetWorld() ? W->GetWorld()->GetFirstPlayerController() : nullptr;
		ULocalPlayer* Player = PC ? PC->GetLocalPlayer() : nullptr;
		FSceneViewProjectionData Projection;
		if (Player && GEngine->GameViewport->Viewport && Player->GetProjectionData(GEngine->GameViewport->Viewport, Projection) && Projection.IsPerspectiveProjection() && Projection.IsValidViewRectangle())
		{
			X = FMath::Abs(Projection.ProjectionMatrix.M[0][0]); Y = FMath::Abs(Projection.ProjectionMatrix.M[1][1]);
			if (FMath::IsFinite(X) && FMath::IsFinite(Y) && X > 1e-4 && Y > 1e-4) return true;
		}
		FVector2D VP(16, 9); GEngine->GameViewport->GetViewportSize(VP);
		const double TanV = FMath::Tan(FMath::DegreesToRadians(FMath::Clamp(double(W->Fov), 10., 160.) * .5)), A = FMath::Max(.1, VP.X / FMath::Max(1., VP.Y));
		Y = 1. / FMath::Max(1e-4, TanV); X = Y / A;
		return true;
	}
}

bool FS47CabinetZoom::On() { return S47CabinetZoomLocal::CvCabinetZoom.GetValueOnGameThread() != 0; }

FVector2D FS47CabinetZoom::PhotoOn(double Width, double Height)
{
	// across the face (a little in from its edges), unless the face is too low for it
	const double W = FMath::Max(0., FMath::Min(Width * .96, Height * .96 * Aspect));
	return FVector2D(W, W / Aspect);
}

double FS47CabinetZoom::Distance(const FVector2D& P, double ScaleX, double ScaleY, double MinDist)
{
	const double D = FMath::Max(P.X * ScaleX / (2 * FillW), P.Y * ScaleY / (2 * FillH));
	return FMath::Max(FMath::IsFinite(D) ? D : 0., MinDist);
}

FS47CabinetZoom::~FS47CabinetZoom()
{
	// (gone with the world while it held the camera: the walker has its eyes, or the truck's hook, back)
	if (Ticking.IsValid()) FTSTicker::GetCoreTicker().RemoveTicker(Ticking);
	if (bLive) if (AS47Walker* W = Walker.Get()) W->CameraOverride = Before;
}

bool FS47CabinetZoom::Start(AS47Walker* W, const FS47CabinetFace& InFace, TFunction<bool()> InHolds, TFunction<void()> InOut, FString& Why)
{
	if (!W) { Why = TEXT("no walker"); return false; }
	if (InFace.Out.IsNearlyZero() || InFace.Width < .1 || InFace.Height < .1 || InFace.Centre.ContainsNaN()) { Why = TEXT("no face to go to"); return false; }
	if (bLive && !bEnding && Walker.Get() == W)
	{
		// the next job on a box while the camera is there, or on its way back: in again from where it is
		Face = InFace; Holds = MoveTemp(InHolds); OnOut = MoveTemp(InOut); bLeaving = false; Fit();
		return true;
	}
	if (bLive) End();
	if (W->bCameraHeld) { Why = TEXT("the camera is held by something else"); return false; }
	Walker = W; Face = InFace; Holds = MoveTemp(InHolds); OnOut = MoveTemp(InOut);
	From.Eye = S47Three::ToThree(W->EyeUE()); From.Yaw = W->Yaw; From.Pitch = W->Pitch;
	Fit();
	T = 0.f; bLive = true; bLeaving = false; bEnding = false;
	Before = W->CameraOverride;
	const TWeakPtr<FS47CabinetZoom> Wk = AsShared();
	W->CameraOverride = [Wk](double, const FVector2D&, const FVector2D&, FS47View& Out)
	{
		const TSharedPtr<FS47CabinetZoom> Self = Wk.Pin();
		return Self.IsValid() && Self->Frame(Out);
	};
	// the way in and back stepped on its own tick: it ends even if the walker's hook is not asked (another hook over it, no walker tick)
	const uint32 MyGen = ++Gen;
	Ticking = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Wk, MyGen](float Dt)
	{
		const TSharedPtr<FS47CabinetZoom> Self = Wk.Pin();
		return Self.IsValid() && Self->Step(Dt, MyGen);
	}), 0.f);
	UE_LOG(LogTemp, Display, TEXT("S47: cabinet zoom: in to %s, the photograph %.2f x %.2f m on its face from %.2f m"), *Face.Dish, Photo.X, Photo.Y, FVector::Dist(To.Eye, Face.Centre));
	return true;
}

void FS47CabinetZoom::Fit()
{
	Photo = PhotoOn(Face.Width, Face.Height);
	double X = 0, Y = 0;
	S47CabinetZoomLocal::Scales(Walker.Get(), X, Y);
	To.Eye = Face.Centre + Face.Out.GetSafeNormal() * Distance(Photo, X, Y, Face.MinDist);
	S47CabinetZoomLocal::Aim(-Face.Out, To.Yaw, To.Pitch);
}

bool FS47CabinetZoom::Step(float Dt, uint32 ForGen)
{
	if (ForGen != Gen || !bLive) return false; // (a ticker of a zoom already ended: it goes)
	if (!Walker.IsValid()) { End(); return false; }
	if (!bLeaving && Holds && !Holds()) bLeaving = true;
	// (a hitch of a frame does not jump the camera: at most a tenth of a second a step)
	const float D = FMath::Clamp(Dt, 0.f, .1f) / StepSecs;
	T = bLeaving ? FMath::Max(0.f, T - D) : FMath::Min(1.f, T + D);
	if (bLeaving && T <= 0.f) { End(); return false; } // back: the walker's own view again (the eased curve ends where it was)
	return true;
}

bool FS47CabinetZoom::Frame(FS47View& Out)
{
	AS47Walker* W = Walker.Get();
	if (!bLive || bEnding || !W) return false;
	Fit(); // (the projection as it is now: the window may have changed)
	const double E = S47CabinetZoomLocal::Ease(T);
	Out.Eye = FMath::Lerp(From.Eye, To.Eye, E);
	Out.Yaw = From.Yaw + FMath::FindDeltaAngleRadians(From.Yaw, To.Yaw) * E;
	Out.Pitch = FMath::Lerp(From.Pitch, To.Pitch, E);
	Out.Roll = 0;
	return true;
}

void FS47CabinetZoom::End()
{
	if (!bLive) return;
	// (from the ticker, never from inside the walker's call to the hook being replaced here)
	if (Ticking.IsValid()) { FTSTicker::GetCoreTicker().RemoveTicker(Ticking); Ticking.Reset(); }
	++Gen;
	if (AS47Walker* W = Walker.Get()) W->CameraOverride = Before;
	Before = nullptr;
	bLive = bLeaving = bEnding = false; T = 0.f;
	UE_LOG(LogTemp, Display, TEXT("S47: cabinet zoom: back from %s"), *Face.Dish);
	const TFunction<void()> Then = MoveTemp(OnOut);
	OnOut = nullptr; Holds = nullptr;
	if (Then) Then();
}

bool FS47CabinetZoom::Rect(const FGeometry& G, FBox2D& Out) const
{
	if (!Shown()) return false;
	AS47Walker* W = Walker.Get();
	APlayerController* PC = W && W->GetWorld() ? W->GetWorld()->GetFirstPlayerController() : nullptr;
	if (!PC || !GEngine || !GEngine->GameViewport) return false;
	FVector2D VP(0, 0); GEngine->GameViewport->GetViewportSize(VP);
	const FVector2D L(G.GetLocalSize());
	if (VP.X < 1 || VP.Y < 1 || L.X < 1 || L.Y < 1) return false;
	// the photograph's four corners on the face, where the camera sees them (the modal covers the viewport: its units are the pixels
	// scaled, as SS47ScreenView maps the pointer back)
	const FVector Up(0, 1, 0), Right = FVector::CrossProduct(-Face.Out, Up).GetSafeNormal();
	FBox2D B(ForceInit);
	for (int32 K = 0; K < 4; ++K)
	{
		const FVector P = Face.Centre + Right * ((K & 1) ? .5 : -.5) * Photo.X + Up * ((K & 2) ? .5 : -.5) * Photo.Y;
		FVector2D S;
		if (!PC->ProjectWorldLocationToScreen(S47Three::ToUE(P), S, false)) return false;
		B += FVector2D(S.X / VP.X * L.X, S.Y / VP.Y * L.Y);
	}
	if (!B.bIsValid || B.GetSize().X < 8 || B.GetSize().Y < 8) return false;
	Out = B;
	return true;
}

bool FS47CabinetZoom::SelfTest(TArray<FString>& Lines)
{
	bool bAll = true;
	const auto Check = [&](bool bOk, const FString& What) { bAll &= bOk; Lines.Add(FString(bOk ? TEXT("PASS ") : TEXT("FAIL ")) + TEXT("cabinet zoom: ") + What); };
	const FVector2D Wide = PhotoOn(.54, .80), Low = PhotoOn(1.2, .30);
	Check(FMath::IsNearlyEqual(Wide.X, .54 * .96) && FMath::IsNearlyEqual(Wide.X / Wide.Y, Aspect), TEXT("on the S-03 panel (0.54 x 0.80) the photograph goes across it, at its own shape"));
	Check(FMath::IsNearlyEqual(Low.Y, .30 * .96) && FMath::IsNearlyEqual(Low.X / Low.Y, Aspect), TEXT("on a low wide face it is as high as the face lets it be"));
	// 70 degrees vertical, 16:9: the photograph takes FillW of the width, and never comes nearer than the face allows
	const double Sy = 1. / FMath::Tan(FMath::DegreesToRadians(35.)), Sx = Sy / (16. / 9.);
	const double D = Distance(Wide, Sx, Sy, .1);
	const double Fx = Wide.X * Sx / (2 * D), Fy = Wide.Y * Sy / (2 * D);
	Check(Fx <= FillW + 1e-9 && Fy <= FillH + 1e-9 && (FMath::IsNearlyEqual(Fx, FillW, 1e-6) || FMath::IsNearlyEqual(Fy, FillH, 1e-6)), TEXT("the eye stands where the photograph fills as much of the view as it may, the strip under it clear"));
	Check(Distance(Wide, Sx, Sy, .9) == .9 && Distance(FVector2D::ZeroVector, Sx, Sy, .15) == .15, TEXT("the eye never nearer than the face allows (the S-03 panel stands back in its box)"));
	double Yaw = 9, Pitch = 9;
	S47CabinetZoomLocal::Aim(FVector(1, 0, 0), Yaw, Pitch);
	Check(FMath::IsNearlyEqual(Yaw, -UE_DOUBLE_PI / 2, 1e-9) && FMath::IsNearlyEqual(Pitch, 0., 1e-9), TEXT("into S-03's face (it looks out to -x) the eye looks east, level"));
	Check(S47CabinetZoomLocal::Ease(0.f) == 0.f && S47CabinetZoomLocal::Ease(1.f) == 1.f && FMath::IsNearlyEqual(S47CabinetZoomLocal::Ease(.5f), .5f), TEXT("the way in and back eases as at the SARO screens"));
	return bAll;
}
