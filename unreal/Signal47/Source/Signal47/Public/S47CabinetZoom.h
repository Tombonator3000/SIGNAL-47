#pragma once
#include "CoreMinimal.h"
#include "Templates/SharedPointer.h"
#include "Containers/Ticker.h"
#include "UObject/WeakObjectPtrTemplates.h"
#include "S47Walker.h"

struct FGeometry;

// CABINET-ZOOM-20261127 (TOM-1127-11, Tom: «zoome inn på skapet, åpnes så kommer opp fikse skjermen (samme zoom inn og overlay som pc
// inne på saro) som er tilpasset sikringskapet»): a repair by hand at an array cabinet (S47ArrayMiniWorld.cpp) takes the camera in to
// the cabinet's open face as using a PC at SARO takes it to the glass (SS47ScreenView: 0.6 s, eased in and out), and the photograph of
// the job is laid on that face where it stands on the screen, not in a box over the field. Esc (or the job done, or another panel)
// takes the camera back the same way. s47.array.CabinetZoom 1 (default); 0 the framed box low in the view as before.

// The face the photograph goes on, three.js terms (metres, y up): its middle, the way out of it toward the one standing at it, its size,
// and how close the eye may come (the S-03 panel stands back in its cabinet).
struct FS47CabinetFace
{
	FString Dish;
	FVector Centre = FVector::ZeroVector, Out = FVector::ZeroVector;
	double Width = 0, Height = 0, MinDist = .15;
};

class SIGNAL47_API FS47CabinetZoom : public TSharedFromThis<FS47CabinetZoom>
{
public:
	static bool On(); // s47.array.CabinetZoom
	static constexpr float StepSecs = .6f;  // as SS47ScreenView's way to the glass and back
	static constexpr float ShowAt = .7f;    // the photograph is laid on once the camera is this far in (it rides the rest of the way)
	static constexpr double FillW = .66, FillH = .62; // how much of the view the photograph takes at most (the strip under it)
	static constexpr double Aspect = 900. / 480.;     // the photograph's (S47ArrayMini::CanvasW / CanvasH)
	~FS47CabinetZoom();
	// The camera in to the face from where the walker's eye is. Holds: whether the job's panel is still up (false: back out). Out: once
	// the camera is back after Leave or Holds going false. False (and why): nothing taken. Started again while live: on to the new face.
	bool Start(AS47Walker* W, const FS47CabinetFace& InFace, TFunction<bool()> InHolds, TFunction<void()> InOut, FString& Why);
	void Leave() { if (bLive && !bEnding) bLeaving = true; }
	bool Live() const { return bLive && !bEnding; }
	bool Leaving() const { return bLeaving; }
	bool Shown() const { return Live() && !bLeaving && T >= ShowAt; }
	bool Holding(const FString& Dish) const { return Live() && !bLeaving && Face.Dish == Dish; }
	// where the photograph lies on the screen, in G's own units (G covers the game's viewport); false while it is not laid on
	bool Rect(const FGeometry& G, FBox2D& Out) const;
	// the photograph's size on a face of this size (metres), and the eye's distance for it to fill FillW / FillH of a view whose
	// projection scales are ScaleX, ScaleY (1 / tan of the half angles)
	static FVector2D PhotoOn(double Width, double Height);
	static double Distance(const FVector2D& Photo, double ScaleX, double ScaleY, double MinDist);
	static bool SelfTest(TArray<FString>& Lines);

private:
	struct FEye { FVector Eye = FVector::ZeroVector; double Yaw = 0, Pitch = 0; };
	bool Frame(FS47View& Out);
	bool Step(float Dt, uint32 ForGen); // its own tick (the core ticker): the way in and back, and the end, whether or not the walker asks
	void Fit();
	void End();
	TWeakObjectPtr<AS47Walker> Walker;
	TFunction<bool(double, const FVector2D&, const FVector2D&, FS47View&)> Before;
	TFunction<bool()> Holds;
	TFunction<void()> OnOut;
	FS47CabinetFace Face;
	FVector2D Photo = FVector2D::ZeroVector;
	FEye From, To;
	float T = 0.f;
	uint32 Gen = 0; // which start the ticker steps (one left from a zoom ended and started again the same frame does nothing)
	FTSTicker::FDelegateHandle Ticking;
	bool bLive = false, bLeaving = false, bEnding = false;
};
