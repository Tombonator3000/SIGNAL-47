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
		D->SetScalarParameterValue(TEXT("SkyKeep"), float(P.SkyKeep));
		D->SetScalarParameterValue(TEXT("GrainBlack"), float(P.GrainBlack));
	}
	// LOOK86-B: a material built before SkyKeep (make_look.py) would grade the star sky; the look then draws nothing
	bool KeepsSky(const UMaterialInterface* M)
	{
		float V = 0;
		return M && M->GetScalarParameterValue(FName(TEXT("SkyKeep")), V);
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
		&& TempK == O.TempK && SkyKeep == O.SkyKeep && GrainBlack == O.GrainBlack && Gamma == O.Gamma && Gain == O.Gain && OffsetShadows == O.OffsetShadows && GainHighlights == O.GainHighlights;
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

double FS47Look86::Exposure(double Day)
{
	const FTable& T = Table();
	return SL86::Smooth(T.ExposureFrom, T.ExposureTo, FMath::IsFinite(Day) ? Day : 0.0);
}

FVector FS47Look86::Tint(const FVector& Gain)
{
	const double L = SL86::Lum(Gain);
	return L > 1e-6 ? Gain / L : FVector::OneVector;
}

FS47Look86::FParams FS47Look86::Params(const FStrength& S, double Day)
{
	const FTable& T = Table();
	const double Master = FMath::Clamp(S.Master, 0.0, 1.0);
	const double G = Master * FMath::Clamp(S.Grade, 0.0, 1.0), F = Master * FMath::Clamp(S.Film, 0.0, 1.0), L = Master * FMath::Clamp(S.Lens, 0.0, 1.0);
	const double DayK = FMath::Clamp(FMath::IsFinite(Day) ? Day : 0.0, 0.0, 1.0), X = Exposure(DayK);
	FParams P;
	if (G > 0)
	{
		const FVector One = FVector::OneVector;
		const FVector ShadowN = Tint(T.ShadowGain), MidN = Tint(T.MidGain), HighN = Tint(T.HighGain) * T.HighLift;
		P.Saturation = FMath::Lerp(1.0, T.Saturation, G);
		P.TempK = FMath::Lerp(T.NeutralTemp, TempAt(DayK), G);
		// M_StationLook multiplies Gain everywhere, then GainHighlights in the brightest part on top. The base is the shadow gain at
		// night (cool) and the midtone gain by day (warm), at luminance 1, with the white balance; the highlights end at the highlight
		// gain without the white balance, so the night's cool never reaches the lamps and windows
		P.Gain = SL86::Lerp(One, SL86::Lerp(ShadowN, MidN, DayK), G) * WhiteBalance(P.TempK);
		P.GainHighlights = SL86::Lerp(One, HighN, G) / P.Gain;
		P.Gamma = FVector(FMath::Lerp(1.0, T.ShadowGamma, G * X));
		// By day: the shadow gain against the midtones as M_StationLook's dark-weighted offset (weight 3 * (1 - 1.6 lum)), matched at
		// ShadowRef, gone above lum .625, and the guide's lifted black on top. At night none: the dark keeps its level.
		P.OffsetShadows = ((ShadowN / MidN - One) * (T.ShadowRef / (3 * (1 - 1.6 * T.ShadowRef))) + FVector(T.BlackLift)) * (G * X);
	}
	if (F > 0)
	{
		// Unreal's slope against the default the game leaves in place, as M_StationLook's pivot contrast after M_WebTone's curve, by
		// day: black rises a little and white comes down a little (a print's soft toe and shoulder). At night 1: round the pivot it
		// greys the black and dims the lamps. (LOOK86-B: the first pass cancelled the black's rise with a negative offset, which
		// with the halved grade left the picture all but unchanged.)
		P.Contrast = FMath::Lerp(1.0, T.Slope / T.EngineSlope, F * X);
		// (Toe and Shoulder: no control after the tone pass; they stay in the table for the day M_WebTone's curve takes parameters)
	}
	if (L > 0)
	{
		P.Vignette = T.Vignette * L * X;
		P.Grain = T.Grain * T.GrainDraw * L;
		P.GrainBlack = 0;
		// (Fringe: not drawn, M_StationLook has no chromatic aberration and Unreal's is in the replaced tonemapper)
	}
	if (!P.IsNeutral()) P.SkyKeep = 1; // the star sky is never graded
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
	if (!SL86::Mid.IsValid() && !SL86::KeepsSky(Mat))
	{
		if (!SL86::bMissingSaid)
		{
			SL86::bMissingSaid = true;
			UE_LOG(LogS47Look86, Warning, TEXT("S47: Look86 asked for but %s %s: nothing drawn (the star sky is never graded; rebuild with Tools/stationlook/make_look.sh)"),
				SL86::MaterialPath, Mat ? TEXT("has no SkyKeep") : TEXT("is missing"));
		}
		if (V && V->bEnabled) { FS47Look86::Apply(V->Settings, SL86::Mid.Get(), false); V->bEnabled = false; }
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
		if (!SL86::KeepsSky(Mat)) return;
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
		UE_LOG(LogS47Look86, Display, TEXT("S47: Look86 values sat %.3f contrast %.4f gamma %.3f gain %.4f %.4f %.4f highlights %.4f %.4f %.4f offset %.5f %.5f %.5f vignette %.2f grain %.2f temp %.0f K sky kept %.0f"),
			P.Saturation, P.Contrast, P.Gamma.X, P.Gain.X, P.Gain.Y, P.Gain.Z, P.GainHighlights.X, P.GainHighlights.Y, P.GainHighlights.Z,
			P.OffsetShadows.X, P.OffsetShadows.Y, P.OffsetShadows.Z, P.Vignette, P.Grain, P.TempK, P.SkyKeep);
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

void FS47Look86::SetOption(int32 Tier)
{
	static int32 Last = -1;
	Tier = FMath::Clamp(Tier, 0, 2);
	if (Tier == Last || (Last < 0 && Tier == 0)) { Last = Tier; return; }
	Last = Tier;
	SetMaster(Tier == 0 ? 0.0 : Tier == 1 ? 0.5 : 1.0);
}

double FS47Look86::DrawnMaster() { return SL86::Drawn; }
uint64 FS47Look86::ChangedFrame() { return SL86::Changed; }
double FS47Look86::LastDaylight() { return SL86::Daylight; }
double FS47Look86::LastSunDeg() { return SL86::SunDeg; }

namespace S47Look86Local
{
	// The raw bytes of a settings struct with its blendables (an array that owns a heap pointer) zeroed: two snapshots of the same
	// struct are equal when nothing but the blendables was written (padding included, as the bytes are the struct's own)
	TArray<uint8> Bytes(const FPostProcessSettings& S)
	{
		TArray<uint8> B;
		B.SetNumUninitialized(int32(sizeof(FPostProcessSettings)));
		FMemory::Memcpy(B.GetData(), static_cast<const void*>(&S), sizeof(FPostProcessSettings));
		const SIZE_T At = SIZE_T(reinterpret_cast<const uint8*>(&S.WeightedBlendables) - reinterpret_cast<const uint8*>(&S));
		FMemory::Memzero(B.GetData() + At, sizeof(S.WeightedBlendables));
		return B;
	}
	double Chroma(const FVector& C) { return C.GetMax() - C.GetMin(); }
}

bool FS47Look86::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&](bool bPass, const TCHAR* What, const FString& Got = FString())
	{
		Lines.Add(bPass ? FString::Printf(TEXT("ok  look86: %s%s%s"), What, Got.IsEmpty() ? TEXT("") : TEXT(" "), *Got) : FString::Printf(TEXT("FAIL look86: %s %s"), What, *Got));
		bOk &= bPass;
	};
	auto U = [](const FVector& C) { return FString::Printf(TEXT("%.1f %.1f %.1f"), C.X * 255, C.Y * 255, C.Z * 255); };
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
	Check(P0.IsNeutral() && P0.SkyKeep == 0 && FMemory::Memcmp(Before.GetData(), static_cast<const void*>(&S), sizeof(FPostProcessSettings)) == 0,
		TEXT("strength 0: neutral parameters and the settings struct byte for byte as before (flags, values, blendables)"));
	FStrength NoGroups; NoGroups.Master = 1; NoGroups.Grade = NoGroups.Film = NoGroups.Lens = 0;
	Check(Params(NoGroups, .5).IsNeutral(), TEXT("master 1 with every group at 0 is neutral (and so off)"));
	// ---- strength 1: exactly the listed values ----
	FStrength Full; Full.Master = 1;
	const FParams PD = Params(Full, 1), PN = Params(Full, 0);
	const FVector WbD = WhiteBalance(T.TempDay), WbN = WhiteBalance(T.TempNight);
	const FVector ShadowN = Tint(T.ShadowGain), MidN = Tint(T.MidGain), HighN = Tint(T.HighGain) * T.HighLift;
	const FVector TintOff = (ShadowN / MidN - One) * (T.ShadowRef / (3 * (1 - 1.6 * T.ShadowRef)));
	Check(FMath::IsNearlyEqual(SL86::Lum(ShadowN), 1, 1e-12) && FMath::IsNearlyEqual(SL86::Lum(MidN), 1, 1e-12) && Exposure(0) == 0 && Exposure(1) == 1 && Exposure(.2) == 0,
		TEXT("the gains are drawn at luminance 1; the level moves are 0 at night (sun factor up to .3) and 1 in full sun"));
	Check(FMath::IsNearlyEqual(PD.Saturation, .90, 1e-12) && PN.Saturation == PD.Saturation && PD.Gamma.Equals(FVector(1.04), 1e-12) && PN.Gamma == One
		&& FMath::IsNearlyEqual(PD.Contrast, .85 / .88, 1e-12) && PN.Contrast == 1 && FMath::IsNearlyEqual(PD.Vignette, .12, 1e-12) && PN.Vignette == 0
		&& FMath::IsNearlyEqual(PD.Grain, .25 * 1.8, 1e-12) && PN.Grain == PD.Grain && PD.GrainBlack == 0 && PD.GrainSize == 1,
		TEXT("strength 1: saturation .90 always; by day shadow gamma 1.04, slope .85 against .88, vignette .12 (at night 1, 1, 0); grain .45, none on pure black"));
	Check(PD.SkyKeep == 1 && PN.SkyKeep == 1 && P0.GrainBlack == 1, TEXT("on: M_StationLook's SkyKeep is 1 (the star sky passes through untouched); off leaves GrainBlack at the material's 1"));
	Check(FMath::IsNearlyEqual(PD.TempK, 6800, 1e-9) && FMath::IsNearlyEqual(PN.TempK, 5600, 1e-9) && SL86::Near(PD.Gain, MidN * WbD, 1e-12) && SL86::Near(PN.Gain, ShadowN * WbN, 1e-12),
		TEXT("strength 1: 6800 K on the midtone gain in full day, 5600 K on the shadow gain at night"));
	Check(SL86::Near(PD.Gain * PD.GainHighlights, HighN, 1e-12) && SL86::Near(PN.Gain * PN.GainHighlights, HighN, 1e-12),
		TEXT("strength 1: the highlights end at (1.03, 1.01, .94) at luminance 1.02, day and night, without the white balance"));
	Check(SL86::Near(PD.OffsetShadows, TintOff + FVector(T.BlackLift), 1e-12) && PN.OffsetShadows == FVector::ZeroVector,
		TEXT("strength 1: by day the dark offset is the shadow gain at the reference level plus the lifted black; at night none"));
	{
		// what the gain-as-offset does at the reference level, against a true gain there (the material's own arithmetic)
		FParams G; G.OffsetShadows = TintOff;
		const FVector Ref = Shade(G, FVector(T.ShadowRef)), Want = FVector(T.ShadowRef) * (ShadowN / MidN);
		Check(Ref.Equals(Want, 1e-9), TEXT("the shadow offset equals the shadow gain at the reference level"), Ref.ToString());
	}
	// ---- visible, within taste, and the night keeps its levels (LOOK86-B: the first pass moved the centre 1-3 /255; a draft of
	//      this one greyed and darkened the night) ----
	{
		double Signed = 0, Worst = 0, MovedN = 0, MovedD = 0;
		for (int32 I = 0; I <= 32; ++I)
		{
			const double X = I / 32.0;
			const FVector N = Shade(PN, FVector(X)), D = Shade(PD, FVector(X));
			Signed += SL86::Lum(N) - X; Worst = FMath::Max(Worst, FMath::Abs(SL86::Lum(N) - X));
			MovedN += (FMath::Abs(N.X - X) + FMath::Abs(N.Y - X) + FMath::Abs(N.Z - X)) / 3;
			MovedD += (FMath::Abs(D.X - X) + FMath::Abs(D.Y - X) + FMath::Abs(D.Z - X)) / 3;
		}
		Signed = Signed / 33 * 255; Worst *= 255; MovedN = MovedN / 33 * 255; MovedD = MovedD / 33 * 255;
		const FVector BlackN = Shade(PN, FVector::ZeroVector);
		Check(BlackN == FVector::ZeroVector && FMath::Abs(Signed) <= 1.5 && Worst <= 6,
			TEXT("night: black stays black and a grey ramp keeps its luminance (mean within 1.5 /255, worst step 6)"),
			FString::Printf(TEXT("black %s, mean %+.2f, worst %.2f /255"), *U(BlackN), Signed, Worst));
		Check(MovedN >= 3 && MovedD >= 3 && MovedN <= 12 && MovedD <= 12, TEXT("the colour moves visibly: a grey ramp's channels 3..12 /255 on average, night and day"),
			FString::Printf(TEXT("night %.1f, day %.1f /255"), MovedN, MovedD));
		const FVector ShadowNt = Shade(PN, FVector(.15)), WhiteNt = Shade(PN, One), Lamp = Shade(PN, FVector(.95, .75, .45));
		Check(ShadowNt.Z - ShadowNt.X >= 3 / 255.0 && WhiteNt.X - WhiteNt.Z >= 6 / 255.0 && SL86::Lum(Lamp) >= SL86::Lum(FVector(.95, .75, .45)) - .5 / 255,
			TEXT("night: cool shadows (blue 3 /255 over red at .15), warm lamps (red 6 over blue at white) and a warm lamp not dimmer"),
			FString::Printf(TEXT("shadow %s, white %s, lamp %s"), *U(ShadowNt), *U(WhiteNt), *U(Lamp)));
		const FVector BlackD = Shade(PD, FVector::ZeroVector), ShadowD = Shade(PD, FVector(.15)), HighD = Shade(PD, FVector(.85));
		Check(BlackD.GetMin() >= 3 / 255.0 && BlackD.GetMax() <= 16 / 255.0 && BlackD.Z - BlackD.X >= 4 / 255.0,
			TEXT("day: black lifted to a cool blue-grey (each channel 3..16 /255, blue at least 4 over red)"), U(BlackD));
		const double Split = (ShadowD.Z - ShadowD.X) - (HighD.Z - HighD.X);
		Check(Split >= 10 / 255.0, TEXT("day: cool shadows against warm highlights, blue-minus-red split at least 10 /255"),
			FString::Printf(TEXT("%.1f /255 (shadow %s, highlight %s)"), Split * 255, *U(ShadowD), *U(HighD)));
		const FVector GreyD = Shade(PD, FVector(.5)), GreyN = Shade(PN, FVector(.5)), WhiteD = Shade(PD, One);
		Check(WhiteD.GetMin() >= .90 && WhiteNt.GetMin() >= .92 && GreyD.GetMin() > .45 && GreyD.GetMax() < .56 && GreyN.GetMin() > .45 && GreyN.GetMax() < .58,
			TEXT("white and mid grey stay near themselves (CRT text and paper keep their contrast)"),
			FString::Printf(TEXT("white day %s night %s, grey day %s night %s"), *U(WhiteD), *U(WhiteNt), *U(GreyD), *U(GreyN)));
		const FVector Patch(.6, .4, .3);
		const double Ratio = SL86::Chroma(Shade(PD, Patch)) / SL86::Chroma(Patch);
		Check(Ratio >= .80 && Ratio <= .95, TEXT("day: a coloured patch loses 5..20 % of its colour"), FString::Printf(TEXT("%.3f"), Ratio));
		const double Corner = SL86::Lum(Shade(PD, FVector(.5), 1)) / SL86::Lum(Shade(PD, FVector(.5))), CornerN = SL86::Lum(Shade(PN, FVector(.5), 1)) / SL86::Lum(Shade(PN, FVector(.5)));
		Check(Corner >= .82 && Corner <= .95 && CornerN == 1, TEXT("the vignette takes the corners down 5..18 % by day and not at all at night"),
			FString::Printf(TEXT("day %.3f night %.3f"), Corner, CornerN));
		// make_look.py: (n + n2 - 1) / 2 has an RMS of 1/sqrt(24); times Grain * .09 * (.35 + .65 (1 - lum)), 1 near black
		const double GrainRms = PD.Grain * .09 / FMath::Sqrt(24.0) * 255;
		Check(GrainRms >= 1.5 && GrainRms <= 4, TEXT("grain in the dark 1.5..4 /255 RMS (visible at 100 %, gentle)"), FString::Printf(TEXT("%.2f /255"), GrainRms));
	}
	{
		// Apply writes the blendable and nothing else: every other byte compared, and the comparison shown able to fail
		FPostProcessSettings A;
		A.bOverride_FilmSlope = true; A.FilmSlope = .9f;
		A.bOverride_VignetteIntensity = true; A.VignetteIntensity = .1f;
		A.WeightedBlendables.Array.Add(FWeightedBlendable(1.f, Other));
		const TArray<uint8> Was = SL86::Bytes(A);
		Apply(A, Ours, true);
		Apply(A, Ours, true);
		const bool bOne = A.WeightedBlendables.Array.Num() == 2 && A.WeightedBlendables.Array[1].Object == Ours && A.WeightedBlendables.Array[1].Weight == 1.f;
		const bool bNoEngine = SL86::Bytes(A) == Was;
		// the comparison can fail: a white balance written into the same struct is caught, then put back
		const bool bWasWb = A.bOverride_WhiteTemp; const float WasWb = A.WhiteTemp;
		A.bOverride_WhiteTemp = true; A.WhiteTemp = WasWb + 500.f;
		const bool bCanFail = SL86::Bytes(A) != Was;
		A.bOverride_WhiteTemp = bWasWb; A.WhiteTemp = WasWb;
		Apply(A, Ours, false);
		Check(bOne && bNoEngine && bCanFail && A.WeightedBlendables.Array.Num() == 1 && A.WeightedBlendables.Array[0].Object == Other && SL86::Bytes(A) == Was,
			TEXT("on adds the look's blendable once (weight 1) and writes no other byte of the settings (a written white balance is caught); off removes only it"),
			FString::Printf(TEXT("once %d untouched %d check can fail %d"), bOne, bNoEngine, bCanFail));
	}
	// ---- the groups isolate (by day, where every group draws) ----
	FStrength Gr; Gr.Master = 1; Gr.Film = Gr.Lens = 0;
	FStrength Fi; Fi.Master = 1; Fi.Grade = Fi.Lens = 0;
	FStrength Le; Le.Master = 1; Le.Grade = Le.Film = 0;
	const FParams PG = Params(Gr, 1), PF = Params(Fi, 1), PL = Params(Le, 1);
	Check(PG.Contrast == 1 && PG.Vignette == 0 && PG.Grain == 0 && PG.GrainBlack == 1 && PG.Saturation == PD.Saturation && PG.Gain == PD.Gain && PG.GainHighlights == PD.GainHighlights
		&& PG.Gamma == PD.Gamma && SL86::Near(PG.OffsetShadows, TintOff + FVector(T.BlackLift), 1e-12),
		TEXT("grade alone: saturation, gains, gamma, white balance, the shadow tint and the lifted black; no contrast, vignette or grain"));
	Check(PF.Contrast == PD.Contrast && PF.Saturation == 1 && PF.Gain == One && PF.GainHighlights == One && PF.Gamma == One && PF.Vignette == 0 && PF.Grain == 0 && PF.TempK == T.NeutralTemp
		&& PF.OffsetShadows == FVector::ZeroVector,
		TEXT("film alone: the slope's contrast; nothing else"));
	Check(PL.Vignette == PD.Vignette && PL.Grain == PD.Grain && PL.Contrast == 1 && PL.Saturation == 1 && PL.Gain == One && PL.GainHighlights == One && PL.Gamma == One && PL.OffsetShadows == FVector::ZeroVector,
		TEXT("lens alone: vignette and grain only"));
	FStrength Half; Half.Master = .5;
	const FParams PH = Params(Half, 1);
	Check(FMath::IsNearlyEqual(PH.Saturation, .95, 1e-12) && FMath::IsNearlyEqual(PH.Vignette, .06, 1e-12) && FMath::IsNearlyEqual(PH.TempK, 6650, 1e-9),
		TEXT("master .5: halfway from the engine's values"));
	// ---- the white balance follows the sun ----
	bool bRises = true, bCools = true;
	double LastT = -1, LastB = 1e9;
	for (int32 I = 0; I <= 20; ++I)
	{
		const double Day = I / 20.0, K = Params(Full, Day).TempK, B = Params(Full, Day).Gain.Z;
		bRises &= K > LastT; bCools &= B < LastB; LastT = K; LastB = B;
	}
	Check(bRises && bCools && TempAt(-1) == T.TempNight && TempAt(2) == T.TempDay, TEXT("temperature rises with the sun factor from 5600 to 6800 K (night bluer, day warmer), clamped"));
	Check(WhiteBalance(6500).Equals(One, 1e-6) && WbN.Z > 1 && WbN.X < 1 && WbD.X > 1 && WbD.Z < 1,
		TEXT("white balance: 6500 K neutral, lower cooler, higher warmer (Unreal's sense)"),
		FString::Printf(TEXT("5600 K %.4f %.4f %.4f, 6800 K %.4f %.4f %.4f"), WbN.X, WbN.Y, WbN.Z, WbD.X, WbD.Y, WbD.Z));
	UMaterialInterface* Mat = SL86::Material();
	const bool bSky = SL86::KeepsSky(Mat);
	Lines.Add(FString::Printf(TEXT("%s look86: %s"), bSky ? TEXT("ok  ") : TEXT("INFO"),
		bSky ? TEXT("M_StationLook is here with SkyKeep: the look can draw")
			 : Mat ? TEXT("M_StationLook has no SkyKeep (rebuild: Tools/stationlook/make_look.sh): the look draws nothing")
				   : TEXT("M_StationLook is not here: the look would draw nothing")));
	return bOk;
}
