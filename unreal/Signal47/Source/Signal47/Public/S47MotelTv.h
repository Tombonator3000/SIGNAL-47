#pragma once

#include "CoreMinimal.h"
#include "S47Docs.h"
#include "S47Obj.h"
#include "S47Seen.h"
#include "S47TvProgramme.h"
#include "UObject/StrongObjectPtr.h"

class US47Main;
class UTexture2D;
class UTextureRenderTarget2D;
class ASceneCapture2D;
class UPointLightComponent;
class UMaterialInstanceDynamic;
class FS47GainNode;

// story/motelTv.ts: the office television's 47 seconds of carrier and actual view of tonight's lot.
struct FS47MotelTvIn
{
	bool bOk = false, bSaro = false, bHere = false, bTruckOnLot = false;
	FS47Cam Cam;
	double Clock = 0;
	TOptional<bool> May;
	double Unrest = 0;
	/** TV-CHANNEL-20261110, Freeform: what is on the air near the set (0 to 1): its picture rolls and tears and its sound wavers
	 *  as they do under the story's unrest. */
	double Jam = 0;
};
struct FS47MotelTvDeps
{
	TFunction<FS47Obj()> Truck;
	TFunction<void(const FS47Doc&)> File;
	TFunction<TOptional<FS47Doc>()> Document;
	TFunction<void(const FS47Doc&)> Open;
	TFunction<void(const FString&)> Note;
	TFunction<void(const FString&, double)> Toast;
	TFunction<void()> Save;
};

class SIGNAL47_API FS47MotelTv
{
public:
	FS47MotelTv(US47Main* InM, FS47MotelTvDeps InD);
	~FS47MotelTv();
	FString Mode = TEXT("card");
	/** The actual lot picture, as a JPEG data URL (canvas.toDataURL). */
	FString FrameUrl;
	bool Busy() const { return Mode != TEXT("card"); }
	bool bWaiting = false;
	/** MOTEL-REAL-20261108: the test card, its snow and thin tone instead of the late film. TV-SCHEDULE-20261109: set each frame by
	 *  the station's hours (FS47TvProgramme::OnAir) in both modes; without the local frame pack the card shows at every hour. */
	bool bCardOnly = false;
	/** TV-CHANNEL-20261110: in Freeform the set is on the one channel (S47Main sets these each frame): the programme through the
	 *  broadcast day, the station's sign-off (the flag and the anthem), the card, then snow. The story leaves bChannel false. */
	bool bChannel = false;
	FS47TvProgramme::EAir Air = FS47TvProgramme::EAir::Programme;
	bool Snowing() const { return bChannel && Air == FS47TvProgramme::EAir::Snow && Mode == TEXT("card"); }
	/** The 320 x 240 test card: Round 15's blank card when staged (WebData/art), otherwise the colour bars (the other sets use it). */
	static TArray<FColor> CardPicture();
	bool ShowsFilm() const { return !bCardOnly && Programme.Available(); }
	int32 Slips = 0;
	bool Heard() const { return Busy() && Dist < 30; }
	void Update(double Dt, const FS47MotelTvIn& S);
	void Silence();
	void Reset();
	void Refile(const FString& Url = FString());
	void Now();
	/** The late broadcast's picture and sound now (the tests' logs). */
	FString ProgrammeState() const { return Programme.Available() ? Programme.Describe() : FString(TEXT("none")); }
	static bool SelfTest(TArray<FString>& Lines);
private:
	US47Main* M = nullptr;
	FS47MotelTvDeps D;
	double T = 0, Dwell = 0, NotBefore = 0, PaintT = 0;
	TArray<FColor> Card, Shot;
	// the late broadcast (local footage, when staged): its clock goes on whatever the set shows
	FS47TvProgramme Programme;
	int32 PaintedFrame = -1;
	bool bWasFilm = false;
	double PaintDt = 1.0 / 15;
	FVector TvAt = FVector::ZeroVector;
	double FrameClock = 0;
	bool bCanWitness = false;
	struct FSnd { TSharedPtr<FS47GainNode> Tone, Hum; double HumK = 1; TSharedPtr<FS47GainNode> Hiss, Whine; TFunction<void()> Stop; double HissK = 1; TSharedPtr<class FS47TvSnow> Snow; }; // (HissK: FIX10-7, the bed's lift; Snow: TV-SNOW-20261127)
	TOptional<FSnd> Snd;
	FLinearColor Light;
	TWeakObjectPtr<ASceneCapture2D> Capture;
	TWeakObjectPtr<UPointLightComponent> Top;
	TStrongObjectPtr<UTextureRenderTarget2D> Target;
	TStrongObjectPtr<UTexture2D> Tube;
	TWeakObjectPtr<UMaterialInstanceDynamic> ScreenMat;
	bool bWarmed = false;
	double Unrest = 0;
	// TOMTEST-20261125 (s47.motel.TvSteady): the unrest's waver in the set's sound, drawn again a few times a second, not every frame
	double WaverHeld = 1, WaverAt = -1;
	double WaverNow(double U, double AudioNow);
	struct FRoll { double Y = 0, V = 0; };
	TOptional<FRoll> Roll;
	double Dist = TNumericLimits<double>::Max();
	FS47Obj Tv;
	FVector CaptureAt = FVector::ZeroVector;

	double Last() const;
	void Carrier();
	void Missed(double Clock);
	void ShowFrame(const FS47MotelTvIn& S, double InDist);
	void Witness(const FS47MotelTvIn& S, double InDist);
	bool InView(const FS47Cam& Cam) const;
	void Aim();
	void Warm();
	bool Shoot();
	void Paint(double InT);
	void Sound(double InDist);
	void Broadcast(double Dt, const FS47MotelTvIn& S, double InDist);
	void Click();
	void BindScreen();
	bool Seen(const FString& Key) const;
	void Toast(const FString& Text, double Secs) const;
	static FS47Doc FrameDocument(const FString& Image, const FString& Time);
	static TArray<FColor> TestCard();
};
