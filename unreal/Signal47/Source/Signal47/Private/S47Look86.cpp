#include "S47Look86.h"

#include "Engine/PostProcessVolume.h"
#include "Engine/Scene.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"
#include "S47Web.h"
#include "UObject/Package.h"
#include "UObject/WeakObjectPtrTemplates.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47Look86, Log, All);

// LOOK86-20261117: see S47Look86.h. A named namespace, not an anonymous one: unity builds put several files in one translation unit.
namespace S47Look86Local
{
	TAutoConsoleVariable<float> CvMaster(TEXT("s47.Look86"), 0.f,
		TEXT("LOOK86: the 1986 film look for testing, 0..1 (0: off, the picture exactly as before). -S47Look86 starts it at 1."));
	TAutoConsoleVariable<float> CvGrade(TEXT("s47.Look86.Grade"), 1.f, TEXT("LOOK86: the grade group (saturation, shadow/mid/highlight gain, white balance by the sun), 0..1."));
	TAutoConsoleVariable<float> CvFilm(TEXT("s47.Look86.Film"), 1.f, TEXT("LOOK86: the film group (tone curve slope as a contrast trim after M_WebTone), 0..1."));
	TAutoConsoleVariable<float> CvLens(TEXT("s47.Look86.Lens"), 1.f, TEXT("LOOK86: the lens group (vignette, film grain), 0..1."));

	const TCHAR* MaterialPath = TEXT("/Game/Signal47/Look/M_StationLook.M_StationLook");
	TWeakObjectPtr<APostProcessVolume> Volume;
	TWeakObjectPtr<UMaterialInstanceDynamic> Mid;
	FS47Look86::FParams LastSet;
	bool bHaveLast = false, bSwitchRead = false, bMissingSaid = false, bOnSaid = false;
	double Drawn = 0, Daylight = 0, SunDeg = 0;
	uint64 Changed = 0;

	double Unit(float V) { return FMath::IsFinite(V) ? FMath::Clamp(double(V), 0.0, 1.0) : 0.0; }
	FVector Lerp(const FVector& A, const FVector& B, double K) { return A + (B - A) * K; }
	double Smooth(double A, double B, double X) { const double T = FMath::Clamp((X - A) / (B - A), 0.0, 1.0); return T * T * (3 - 2 * T); }
	double Lum(const FVector& C) { return C.X * .299 + C.Y * .587 + C.Z * .114; } // make_look.py's weights
	FVector Sat(const FVector& C) { return FVector(FMath::Clamp(C.X, 0.0, 1.0), FMath::Clamp(C.Y, 0.0, 1.0), FMath::Clamp(C.Z, 0.0, 1.0)); }
	bool Near(const FVector& A, const FVector& B, double E) { return A.Equals(B, E); }

	UMaterialInterface* Material()
	{
		if (!FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(FString(MaterialPath)))) return nullptr;
		return LoadObject<UMaterialInterface>(nullptr, MaterialPath, nullptr, LOAD_NoWarn | LOAD_Quiet);
	}
	void Write(UMaterialInstanceDynamic* D, const FS47Look86::FParams& P)
	{
		D->SetScalarParameterValue(TEXT("Saturation"), float(P.Saturation));
		D->SetScalarParameterValue(TEXT("Contrast"), float(P.Contrast));
		D->SetVectorParameterValue(TEXT("Gamma"), FLinearColor(P.Gamma));
		D->SetVectorParameterValue(TEXT("Gain"), FLinearColor(P.Gain));
		D->SetVectorParameterValue(TEXT("OffsetShadows"), FLinearColor(P.OffsetShadows));
		D->SetVectorParameterValue(TEXT("GainHighlights"), FLinearColor(P.GainHighlights));
		D->SetScalarParameterValue(TEXT("Grain"), float(P.Grain));
		D->SetScalarParameterValue(TEXT("GrainSize"), float(P.GrainSize));
		D->SetScalarParameterValue(TEXT("Vignette"), float(P.Vignette));
	}
}
namespace SL86 = S47Look86Local;

const FS47Look86::FTable& FS47Look86::Table()
{
	static const FTable T;
	return T;
}

FS47Look86::FStrength FS47Look86::Strength()
{
	FStrength S;
	S.Master = SL86::Unit(SL86::CvMaster.GetValueOnGameThread());
	S.Grade = SL86::Unit(SL86::CvGrade.GetValueOnGameThread());
	S.Film = SL86::Unit(SL86::CvFilm.GetValueOnGameThread());
	S.Lens = SL86::Unit(SL86::CvLens.GetValueOnGameThread());
	return S;
}

bool FS47Look86::FParams::IsNeutral() const
{
	return Saturation == 1 && Contrast == 1 && Grain == 0 && Vignette == 0 && Gamma == FVector::OneVector && Gain == FVector::OneVector
		&& OffsetShadows == FVector::ZeroVector && GainHighlights == FVector::OneVector;
}

bool FS47Look86::FParams::operator==(const FParams& O) const
{
	return Saturation == O.Saturation && Contrast == O.Contrast && Grain == O.Grain && GrainSize == O.GrainSize && Vignette == O.Vignette
		&& TempK == O.TempK && Gamma == O.Gamma && Gain == O.Gain && OffsetShadows == O.OffsetShadows && GainHighlights == O.GainHighlights;
}

double FS47Look86::TempAt(double Day)
{
	const FTable& T = Table();
	return FMath::Lerp(T.TempNight, T.TempDay, FMath::Clamp(FMath::IsFinite(Day) ? Day : 0.0, 0.0, 1.0));
}

FVector FS47Look86::WhiteBalance(double TempK)
{
	// Unreal's WhiteTemp is the light that is to come out white: the picture is multiplied by white(6500) / white(T) in linear Rec.709
	// (a lower temperature cools the picture, a higher one warms it). Kept at luminance 1 so it tints and does not brighten, and taken
	// to display space (the look runs after the tone pass) with the 2.2 power.
	const FLinearColor N = FLinearColor::MakeFromColorTemperature(float(Table().NeutralTemp));
	const FLinearColor C = FLinearColor::MakeFromColorTemperature(float(FMath::Clamp(TempK, 1000.0, 15000.0)));
	FVector R(N.R / FMath::Max(C.R, 1e-6f), N.G / FMath::Max(C.G, 1e-6f), N.B / FMath::Max(C.B, 1e-6f));
	R /= R.X * .2126 + R.Y * .7152 + R.Z * .0722;
	return FVector(FMath::Pow(R.X, 1 / 2.2), FMath::Pow(R.Y, 1 / 2.2), FMath::Pow(R.Z, 1 / 2.2));
}

FS47Look86::FParams FS47Look86::Params(const FStrength& S, double Day)
{
	const FTable& T = Table();
	const double Master = FMath::Clamp(S.Master, 0.0, 1.0);
	const double G = Master * FMath::Clamp(S.Grade, 0.0, 1.0), F = Master * FMath::Clamp(S.Film, 0.0, 1.0), L = Master * FMath::Clamp(S.Lens, 0.0, 1.0);
	FParams P;
	if (G > 0)
	{
		const FVector One = FVector::OneVector;
		const FVector MidK = SL86::Lerp(One, T.MidGain, G), HighK = SL86::Lerp(One, T.HighGain, G), ShadowK = SL86::Lerp(One, T.ShadowGain, G);
		P.Saturation = FMath::Lerp(1.0, T.Saturation, G);
		P.TempK = FMath::Lerp(T.NeutralTemp, TempAt(Day), G);
		// M_StationLook multiplies Gain everywhere, then GainHighlights in the brightest part on top: the midtone gain and the white
		// balance are the base, the highlights get the rest of their own gain
		P.Gain = MidK * WhiteBalance(P.TempK);
		P.GainHighlights = HighK / MidK;
		P.Gamma = FVector(FMath::Lerp(1.0, T.ShadowGamma, G));
		// The shadow gain as M_StationLook's dark-weighted offset (weight 3 * (1 - 1.6 lum)), matched at ShadowRef: the same change as a
		// gain there, gone above lum .625, and at black at most the blue channel's +2/255 (the others go below zero and clip)
		P.OffsetShadows = (ShadowK / MidK - One) * (T.ShadowRef / (3 * (1 - 1.6 * T.ShadowRef)));
	}
	if (F > 0)
	{
		// Unreal's slope against the default the game leaves in place, as M_StationLook's pivot contrast after M_WebTone's curve; an equal
		// offset in the dark keeps black at black (the pivot alone would lift it), as Unreal's toe does with a lower slope
		P.Contrast = FMath::Lerp(1.0, T.Slope / T.EngineSlope, F);
		P.OffsetShadows -= FVector(T.Pivot * (1 - P.Contrast) / (3 * P.Contrast));
		// (Toe and Shoulder: no control after the tone pass; they stay in the table for the day M_WebTone's curve takes parameters)
	}
	if (L > 0)
	{
		P.Vignette = T.Vignette * L;
		P.Grain = T.Grain * L;
		// (Fringe: not drawn, M_StationLook has no chromatic aberration and Unreal's is in the replaced tonemapper)
	}
	return P;
}

FVector FS47Look86::Shade(const FParams& P, const FVector& In, double VignetteMask)
{
	// make_look.py's HLSL line by line (the grain left out; VignetteMask is its smoothstep(0.3, 0.95, length(v) * 1.7), 0 at the centre)
	FVector C = SL86::Sat(In) * P.Gain;
	C = FVector(FMath::Pow(FMath::Max(C.X, 0.0), 1 / FMath::Max(P.Gamma.X, .05)), FMath::Pow(FMath::Max(C.Y, 0.0), 1 / FMath::Max(P.Gamma.Y, .05)),
		FMath::Pow(FMath::Max(C.Z, 0.0), 1 / FMath::Max(P.Gamma.Z, .05)));
	double L = SL86::Lum(C);
	C += P.OffsetShadows * 3 * FMath::Clamp(1 - L * 1.6, 0.0, 1.0);
	const double Hi = SL86::Smooth(.55, 1, L);
	C = SL86::Lerp(C, C * P.GainHighlights, Hi);
	C = SL86::Lerp(FVector(Table().Pivot), C, P.Contrast);
	L = SL86::Lum(C);
	C = SL86::Lerp(FVector(L), C, P.Saturation);
	C *= 1 - P.Vignette * FMath::Clamp(VignetteMask, 0.0, 1.0);
	return SL86::Sat(C);
}

void FS47Look86::Apply(FPostProcessSettings& S, UObject* Blendable, bool bOn)
{
	if (!Blendable) return;
	TArray<FWeightedBlendable>& A = S.WeightedBlendables.Array;
	const int32 At = A.IndexOfByPredicate([Blendable](const FWeightedBlendable& B) { return B.Object == Blendable; });
	if (!bOn)
	{
		if (At != INDEX_NONE) A.RemoveAt(At);
		return;
	}
	if (At == INDEX_NONE) A.Add(FWeightedBlendable(1.f, Blendable));
	else if (A[At].Weight != 1.f) A[At].Weight = 1.f;
}

void FS47Look86::Step(AS47Web* W, double Day, double SunY)
{
	SL86::Daylight = Day;
	SL86::SunDeg = FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(SunY, -1.0, 1.0)));
	if (!SL86::bSwitchRead)
	{
		SL86::bSwitchRead = true;
		if (FParse::Param(FCommandLine::Get(), TEXT("S47Look86"))) SL86::CvMaster.AsVariable()->Set(1.f, ECVF_SetByCommandline);
	}
	UWorld* World = W ? W->GetWorld() : nullptr;
	if (!World) return;
	const FStrength S = Strength();
	const FParams P = Params(S, Day);
	const bool bOn = S.Master > 0 && !P.IsNeutral();
	APostProcessVolume* V = SL86::Volume.Get();
	if (V && V->GetWorld() != World) V = nullptr;
	if (!bOn)
	{
		// off: never spawned, or disabled with its entry removed (the game's own volume is never touched)
		if (V && V->bEnabled)
		{
			FS47Look86::Apply(V->Settings, SL86::Mid.Get(), false);
			V->bEnabled = false;
		}
		if (SL86::Drawn != 0) { SL86::Drawn = 0; SL86::Changed = GFrameCounter; UE_LOG(LogS47Look86, Display, TEXT("S47: Look86 off")); }
		return;
	}
	UMaterialInterface* Mat = SL86::Mid.IsValid() ? nullptr : SL86::Material();
	if (!SL86::Mid.IsValid() && !Mat)
	{
		if (!SL86::bMissingSaid) { SL86::bMissingSaid = true; UE_LOG(LogS47Look86, Warning, TEXT("S47: Look86 asked for but %s is missing: nothing drawn"), SL86::MaterialPath); }
		return;
	}
	if (!V)
	{
		FActorSpawnParameters SP;
		SP.ObjectFlags |= RF_Transient;
		V = World->SpawnActor<APostProcessVolume>(APostProcessVolume::StaticClass(), FTransform::Identity, SP);
		if (!V) return;
		V->bUnbound = true;
		V->Priority = 1.f;       // above the game's global volume (0), below the gas station's shop (10); it sets no field of its own
		V->BlendWeight = 1.f;
		SL86::Volume = V;
		SL86::Mid.Reset();
	}
	UMaterialInstanceDynamic* D = SL86::Mid.Get();
	if (!D || D->GetOuter() != V)
	{
		if (!Mat) Mat = SL86::Material();
		if (!Mat) return;
		D = UMaterialInstanceDynamic::Create(Mat, V); // held by the volume's blendable while on
		SL86::Mid = D;
		SL86::bHaveLast = false;
	}
	if (!SL86::bHaveLast || !(P == SL86::LastSet)) { SL86::Write(D, P); SL86::LastSet = P; SL86::bHaveLast = true; }
	FS47Look86::Apply(V->Settings, D, true);
	V->bEnabled = true;
	if (SL86::Drawn != S.Master)
	{
		SL86::Drawn = S.Master; SL86::Changed = GFrameCounter;
		UE_LOG(LogS47Look86, Display, TEXT("S47: Look86 %.2f (grade %.2f film %.2f lens %.2f) through M_StationLook after M_WebTone; toe, shoulder and fringe not drawn"),
			S.Master, S.Grade, S.Film, S.Lens);
	}
	if (!SL86::bOnSaid)
	{
		SL86::bOnSaid = true;
		UE_LOG(LogS47Look86, Display, TEXT("S47: Look86 values sat %.3f contrast %.4f gamma %.3f gain %.4f %.4f %.4f highlights %.4f %.4f %.4f offset %.5f %.5f %.5f vignette %.2f grain %.2f temp %.0f K"),
			P.Saturation, P.Contrast, P.Gamma.X, P.Gain.X, P.Gain.Y, P.Gain.Z, P.GainHighlights.X, P.GainHighlights.Y, P.GainHighlights.Z,
			P.OffsetShadows.X, P.OffsetShadows.Y, P.OffsetShadows.Z, P.Vignette, P.Grain, P.TempK);
	}
}

bool FS47Look86::Toggle()
{
	const bool bOn = Strength().Master <= 0;
	SetMaster(bOn ? 1.0 : 0.0);
	return bOn;
}

void FS47Look86::SetMaster(double V)
{
	SL86::CvMaster.AsVariable()->Set(float(FMath::Clamp(V, 0.0, 1.0)), ECVF_SetByConsole);
}

double FS47Look86::DrawnMaster() { return SL86::Drawn; }
uint64 FS47Look86::ChangedFrame() { return SL86::Changed; }
double FS47Look86::LastDaylight() { return SL86::Daylight; }
double FS47Look86::LastSunDeg() { return SL86::SunDeg; }

bool FS47Look86::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&](bool bPass, const TCHAR* What, const FString& Got = FString())
	{
		Lines.Add(bPass ? FString::Printf(TEXT("ok  look86: %s%s%s"), What, Got.IsEmpty() ? TEXT("") : TEXT(" "), *Got) : FString::Printf(TEXT("FAIL look86: %s %s"), What, *Got));
		bOk &= bPass;
	};
	const FTable& T = Table();
	const FVector One = FVector::OneVector;
	// ---- strength 0 leaves a settings struct exactly as it was ----
	UObject* Ours = GetTransientPackage();          // stand-ins for the look's material and some other blendable; never drawn
	UObject* Other = UObject::StaticClass();
	FPostProcessSettings S;
	S.bOverride_ColorSaturation = true; S.ColorSaturation = FVector4(.7, .7, .7, 1);
	S.bOverride_AutoExposureBias = true; S.AutoExposureBias = .25f;
	S.WeightedBlendables.Array.Add(FWeightedBlendable(1.f, Other));
	TArray<uint8> Before;
	Before.SetNumUninitialized(int32(sizeof(FPostProcessSettings)));
	FMemory::Memcpy(Before.GetData(), static_cast<const void*>(&S), sizeof(FPostProcessSettings));
	FStrength Off; Off.Master = 0;
	const FParams P0 = Params(Off, .5);
	Apply(S, Ours, Off.Master > 0 && !P0.IsNeutral());
	Check(P0.IsNeutral() && FMemory::Memcmp(Before.GetData(), static_cast<const void*>(&S), sizeof(FPostProcessSettings)) == 0,
		TEXT("strength 0: neutral parameters and the settings struct byte for byte as before (flags, values, blendables)"));
	FStrength NoGroups; NoGroups.Master = 1; NoGroups.Grade = NoGroups.Film = NoGroups.Lens = 0;
	Check(Params(NoGroups, .5).IsNeutral(), TEXT("master 1 with every group at 0 is neutral (and so off)"));
	// ---- strength 1: exactly the listed values ----
	FStrength Full; Full.Master = 1;
	const FParams PD = Params(Full, 1), PN = Params(Full, 0);
	const FVector WbD = WhiteBalance(T.TempDay), WbN = WhiteBalance(T.TempNight);
	const FVector WantOffset = (T.ShadowGain / T.MidGain - One) * (T.ShadowRef / (3 * (1 - 1.6 * T.ShadowRef)))
		- FVector(T.Pivot * (1 - T.Slope / T.EngineSlope) / (3 * T.Slope / T.EngineSlope));
	Check(FMath::IsNearlyEqual(PD.Saturation, .92, 1e-12) && PD.Gamma.Equals(FVector(1.02), 1e-12) && FMath::IsNearlyEqual(PD.Contrast, .85 / .88, 1e-12)
		&& FMath::IsNearlyEqual(PD.Vignette, .30, 1e-12) && FMath::IsNearlyEqual(PD.Grain, .12, 1e-12) && PD.GrainSize == 1,
		TEXT("strength 1: saturation .92, shadow gamma 1.02, slope .85 against .88, vignette .30, grain .12"));
	Check(FMath::IsNearlyEqual(PD.TempK, 6700, 1e-9) && FMath::IsNearlyEqual(PN.TempK, 5700, 1e-9) && SL86::Near(PD.Gain, T.MidGain * WbD, 1e-12) && SL86::Near(PN.Gain, T.MidGain * WbN, 1e-12),
		TEXT("strength 1: white balance 6700 K in full day, 5700 K at night, on the midtone gain (1.015, 1, .98)"));
	Check(SL86::Near(PD.Gain * PD.GainHighlights, T.HighGain * WbD, 1e-12) && SL86::Near(PD.GainHighlights, T.HighGain / T.MidGain, 1e-12),
		TEXT("strength 1: the highlights end at (1.02, 1.005, .96) times the white balance"));
	Check(SL86::Near(PD.OffsetShadows, WantOffset, 1e-12) && SL86::Near(PN.OffsetShadows, PD.OffsetShadows, 1e-15),
		TEXT("strength 1: the shadow tint matches the gain (.97, .99, 1.04) at the reference shadow level, with black held by the film offset"));
	{
		// what the gain-as-offset does at the reference level, against a true gain there (the material's own arithmetic)
		FParams G; G.OffsetShadows = (T.ShadowGain / T.MidGain - One) * (T.ShadowRef / (3 * (1 - 1.6 * T.ShadowRef)));
		const FVector Ref = Shade(G, FVector(T.ShadowRef)), Want = FVector(T.ShadowRef) * (T.ShadowGain / T.MidGain);
		Check(Ref.Equals(Want, 1e-9), TEXT("the shadow offset equals the shadow gain at the reference level"), Ref.ToString());
	}
	{
		const FVector Black = Shade(PN, FVector::ZeroVector), White = Shade(PN, One), Grey = Shade(PD, FVector(.5)), Paper = Shade(PD, FVector(.85, .82, .74));
		const FVector Corner = Shade(PN, One, 1);
		Check(Black.GetMax() <= 2.5 / 255, TEXT("black stays black (at most 2/255 in any channel)"), FString::Printf(TEXT("night black %.1f %.1f %.1f /255"), Black.X * 255, Black.Y * 255, Black.Z * 255));
		Check(White.GetMin() > .93 && Grey.GetMin() > .45 && Grey.GetMax() < .55, TEXT("white and mid grey stay near themselves (CRT text and paper keep their contrast)"),
			FString::Printf(TEXT("night white %.1f %.1f %.1f, day grey %.1f %.1f %.1f, day paper %.1f %.1f %.1f /255; white in a corner %.1f %.1f %.1f"),
				White.X * 255, White.Y * 255, White.Z * 255, Grey.X * 255, Grey.Y * 255, Grey.Z * 255, Paper.X * 255, Paper.Y * 255, Paper.Z * 255,
				Corner.X * 255, Corner.Y * 255, Corner.Z * 255));
	}
	{
		FPostProcessSettings A, Fresh;
		A.WeightedBlendables.Array.Add(FWeightedBlendable(1.f, Other));
		Apply(A, Ours, true);
		Apply(A, Ours, true);
		const bool bOne = A.WeightedBlendables.Array.Num() == 2 && A.WeightedBlendables.Array[1].Object == Ours && A.WeightedBlendables.Array[1].Weight == 1.f;
		const bool bNoEngine = !A.bOverride_ColorSaturation && !A.bOverride_WhiteTemp && !A.bOverride_FilmSlope && !A.bOverride_FilmToe && !A.bOverride_FilmShoulder
			&& !A.bOverride_FilmGrainIntensity && !A.bOverride_VignetteIntensity && !A.bOverride_SceneFringeIntensity && !A.bOverride_ColorGainShadows
			&& A.WhiteTemp == Fresh.WhiteTemp && A.FilmSlope == Fresh.FilmSlope && A.VignetteIntensity == Fresh.VignetteIntensity;
		Apply(A, Ours, false);
		Check(bOne && bNoEngine && A.WeightedBlendables.Array.Num() == 1 && A.WeightedBlendables.Array[0].Object == Other,
			TEXT("on adds the look's blendable once (weight 1) and no Unreal grading field (not drawn under M_WebTone); off removes only it"));
	}
	// ---- the groups isolate ----
	FStrength Gr; Gr.Master = 1; Gr.Film = Gr.Lens = 0;
	FStrength Fi; Fi.Master = 1; Fi.Grade = Fi.Lens = 0;
	FStrength Le; Le.Master = 1; Le.Grade = Le.Film = 0;
	const FParams PG = Params(Gr, 1), PF = Params(Fi, 1), PL = Params(Le, 1);
	Check(PG.Contrast == 1 && PG.Vignette == 0 && PG.Grain == 0 && PG.Saturation == PD.Saturation && PG.Gain == PD.Gain && PG.GainHighlights == PD.GainHighlights && PG.Gamma == PD.Gamma
		&& SL86::Near(PG.OffsetShadows, (T.ShadowGain / T.MidGain - One) * (T.ShadowRef / (3 * (1 - 1.6 * T.ShadowRef))), 1e-12),
		TEXT("grade alone: saturation, gains, gamma, white balance and the shadow tint; no contrast, vignette or grain"));
	Check(PF.Contrast == PD.Contrast && PF.Saturation == 1 && PF.Gain == One && PF.GainHighlights == One && PF.Gamma == One && PF.Vignette == 0 && PF.Grain == 0 && PF.TempK == T.NeutralTemp
		&& PF.OffsetShadows.X == PF.OffsetShadows.Z && PF.OffsetShadows.X < 0,
		TEXT("film alone: the slope's contrast and its black hold; nothing else"));
	Check(PL.Vignette == PD.Vignette && PL.Grain == PD.Grain && PL.Contrast == 1 && PL.Saturation == 1 && PL.Gain == One && PL.GainHighlights == One && PL.Gamma == One && PL.OffsetShadows == FVector::ZeroVector,
		TEXT("lens alone: vignette and grain only"));
	FStrength Half; Half.Master = .5;
	const FParams PH = Params(Half, 1);
	Check(FMath::IsNearlyEqual(PH.Saturation, .96, 1e-12) && FMath::IsNearlyEqual(PH.Vignette, .15, 1e-12) && FMath::IsNearlyEqual(PH.TempK, 6600, 1e-9),
		TEXT("master .5: halfway from the engine's values"));
	// ---- the white balance follows the sun ----
	bool bRises = true, bCools = true;
	double LastT = -1, LastB = 1e9;
	for (int32 I = 0; I <= 20; ++I)
	{
		const double Day = I / 20.0, K = Params(Full, Day).TempK, B = Params(Full, Day).Gain.Z;
		bRises &= K > LastT; bCools &= B < LastB; LastT = K; LastB = B;
	}
	Check(bRises && bCools && TempAt(-1) == T.TempNight && TempAt(2) == T.TempDay, TEXT("temperature rises with the sun factor from 5700 to 6700 K (night bluer, day warmer), clamped"));
	Check(WhiteBalance(6500).Equals(One, 1e-6) && WbN.Z > 1 && WbN.X < 1 && WbD.X > 1 && WbD.Z < 1,
		TEXT("white balance: 6500 K neutral, lower cooler, higher warmer (Unreal's sense)"),
		FString::Printf(TEXT("5700 K %.4f %.4f %.4f, 6700 K %.4f %.4f %.4f"), WbN.X, WbN.Y, WbN.Z, WbD.X, WbD.Y, WbD.Z));
	const bool bMat = SL86::Material() != nullptr;
	Lines.Add(FString::Printf(TEXT("%s look86: %s"), bMat ? TEXT("ok  ") : TEXT("INFO"), bMat ? TEXT("M_StationLook is here: the look can draw") : TEXT("M_StationLook is not here: the look would draw nothing")));
	return bOk;
}
