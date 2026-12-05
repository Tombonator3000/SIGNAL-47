#include "S47Photo86.h"

#include "Engine/PostProcessVolume.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/PackageName.h"
#include "S47Look86.h"
#include "S47Web.h"
#include "UObject/WeakObjectPtrTemplates.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47Photo86, Log, All);

// PHOTO86-20261120: see S47Photo86.h. A named namespace (unity builds).
namespace S47Photo86Local
{
	TAutoConsoleVariable<float> CvOn(TEXT("s47.look.Photo86"), 1.f,
		TEXT("PHOTO86: the day grade toward the 1986 film photographs, 0..1 (1: on, the default; 0: the picture exactly as before). It is never drawn at night."));
	TAutoConsoleVariable<FString> CvDev(TEXT("s47.look.Photo86.Dev"), TEXT(""),
		TEXT("PHOTO86: try values without a rebuild, e.g. \"Sat=1.3,Tone2=.42,SkyTintR=.6,Grain=.2\" (the names of FS47Photo86::FTable)."));

	// (round 2, measured at 11:00: with 3 the garage's median luminance goes .118 -> .157 and the diner's .21 -> .25 against the photographs'
	// .22 and .29; outdoors the shadows rise by about .01-.03. Leak .05 added about .01 more indoors and Haze .35 changed the far
	// mountains and the sky by under .01: both stay neutral by default.)
	TAutoConsoleVariable<float> CvBounce(TEXT("s47.look.Photo86.Bounce"), 3.f,
		TEXT("PHOTO86: by day, the sun's and the sky light's indirect lighting times this (default 3; 1: as before). Follows the day grade's amount; nothing at night."));
	TAutoConsoleVariable<float> CvLeak(TEXT("s47.look.Photo86.Leak"), 0.f,
		TEXT("PHOTO86: by day, Lumen's skylight leaking into rooms (0: as before). Follows the day grade's amount; nothing at night."));
	TAutoConsoleVariable<float> CvHaze(TEXT("s47.look.Photo86.Haze"), 1.f,
		TEXT("PHOTO86: by day, the height fog's density times this, 0..1 (1: as before; never more fog). Follows the day grade's amount; nothing at night."));
	TAutoConsoleVariable<int32> CvNoEdgeHalo(TEXT("s47.look.NoEdgeHalo"), 1,
		TEXT("NOEDGEHALO: 1 (default) aligns the picture with scene depth. 0 uses the legacy scene buffer mapping."));
	TAutoConsoleVariable<int32> CvEdgeAlignAllDay(TEXT("s47.look.EdgeAlignAllDay"), 1,
		TEXT("N-93: keep viewport alignment active after dusk. 0 follows the Photo86 day grade amount as in d278. Requires s47.look.NoEdgeHalo."));

	// PLAY-1126-13 (Tom's playtest, 26 Nov 2026: beige "double exposure" ghosts of lamp posts, roof edges and the mountains' edge in Bodycam
	// by day): M_Photo86 split sky from land by the depth under the pixel, but Bodycam's picture is bent by its barrel lens (M_WebTone)
	// before the grade, so land was graded as sky and sky as land along every silhouette. M_Photo86Body (make_photo86.py with
	// S47_P86_NAME=M_Photo86Body) reads the depth where the lens took the pixel from.
	TAutoConsoleVariable<int32> CvBodyBend(TEXT("s47.look.Photo86.BodyBend"), 1,
		TEXT("PLAY-1126-13: 1 (default): in Bodycam the day grade's sky/land split follows the barrel lens (M_Photo86Body), so no ghost outlines ")
		TEXT("stand beside lamp posts, roofs and the mountains by day; 0: M_Photo86 as in 0.9.224. Other picture modes and the night are the same either way."));

	const TCHAR* MaterialPath = TEXT("/Game/Signal47/Look/M_Photo86.M_Photo86");
	const TCHAR* BodyMaterialPath = TEXT("/Game/Signal47/Look/M_Photo86Body.M_Photo86Body");
	int32 MidBody = -1; // which of the two the instance was made from (-1: none yet)
	bool bBodyMissingSaid = false;
	TWeakObjectPtr<APostProcessVolume> Volume;
	TWeakObjectPtr<UMaterialInstanceDynamic> Mid;
	double DrawnAmount = 0, WrittenAmount = -1;
	FString WrittenDev;
	int32 WrittenEdge = -1;
	bool bMissingSaid = false, bWritten = false;

	float EdgeAlignFor(bool bEnabled, bool bAllDay, double GradeAmount)
	{
		if (!bEnabled) return 0.f;
		return bAllDay ? 1.f : float(FMath::Clamp(GradeAmount, 0.0, 1.0));
	}

	UMaterialInterface* Load(const TCHAR* Path)
	{
		if (!FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(FString(Path)))) return nullptr;
		return LoadObject<UMaterialInterface>(nullptr, Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
	}
	// bBody: the lens-aware copy asked for; bIsBody: it is what came back (M_Photo86 when the copy is not there)
	UMaterialInterface* Material(bool bBody, bool& bIsBody)
	{
		bIsBody = false;
		if (bBody)
		{
			if (UMaterialInterface* M = Load(BodyMaterialPath)) { bIsBody = true; return M; }
			if (!bBodyMissingSaid) { bBodyMissingSaid = true; UE_LOG(LogS47Photo86, Warning, TEXT("S47: Photo86: %s is missing, the day grade is drawn through M_Photo86 (Bodycam keeps its ghost outlines by day)"), BodyMaterialPath); }
		}
		return Load(MaterialPath);
	}
	void Off(APostProcessVolume* V)
	{
		if (V && V->bEnabled)
		{
			FS47Look86::Apply(V->Settings, Mid.Get(), false);
			V->bEnabled = false;
		}
		if (DrawnAmount != 0)
		{
			DrawnAmount = 0;
			UE_LOG(LogS47Photo86, Display, TEXT("S47: Photo86 off (amount 0: the picture is not drawn through M_Photo86)"));
		}
	}
}
namespace SP86 = S47Photo86Local;

FS47Photo86::FTable FS47Photo86::Table()
{
	FTable T;
	const FString Dev = SP86::CvDev.GetValueOnGameThread();
	if (Dev.IsEmpty()) return T;
	TArray<FString> Parts;
	Dev.ParseIntoArray(Parts, TEXT(","));
	for (const FString& Part : Parts)
	{
		FString Key, Value;
		if (!Part.Split(TEXT("="), &Key, &Value)) continue;
		Key.TrimStartAndEndInline();
		const double V = FCString::Atod(*Value);
		if (Key == TEXT("GainR")) T.Gain.X = V; else if (Key == TEXT("GainG")) T.Gain.Y = V; else if (Key == TEXT("GainB")) T.Gain.Z = V;
		else if (Key == TEXT("Tone0")) T.Tone[0] = V; else if (Key == TEXT("Tone1")) T.Tone[1] = V; else if (Key == TEXT("Tone2")) T.Tone[2] = V;
		else if (Key == TEXT("Tone3")) T.Tone[3] = V; else if (Key == TEXT("Tone4")) T.Tone[4] = V;
		else if (Key == TEXT("Sat")) T.Saturation = V; else if (Key == TEXT("SkyGamma")) T.SkyGamma = V; else if (Key == TEXT("SkySat")) T.SkySaturation = V;
		else if (Key == TEXT("SkyTintR")) T.SkyTint.X = V; else if (Key == TEXT("SkyTintG")) T.SkyTint.Y = V; else if (Key == TEXT("SkyTintB")) T.SkyTint.Z = V;
		else if (Key == TEXT("GreenHue")) T.GreenHue = V; else if (Key == TEXT("GreenSat")) T.GreenSaturation = V; else if (Key == TEXT("GreenGain")) T.GreenGain = V;
		else if (Key == TEXT("Grain")) T.Grain = V; else if (Key == TEXT("FadeFrom")) T.FadeFrom = V; else if (Key == TEXT("FadeTo")) T.FadeTo = V;
	}
	return T;
}

double FS47Photo86::AmountAt(double Daylight)
{
	const FTable T = Table();
	const float On = SP86::CvOn.GetValueOnGameThread();
	const double Master = FMath::IsFinite(On) ? FMath::Clamp(double(On), 0.0, 1.0) : 0.0;
	if (!(Master > 0) || !FMath::IsFinite(Daylight) || !(T.FadeTo > T.FadeFrom)) return 0;
	const double K = FMath::Clamp((Daylight - T.FadeFrom) / (T.FadeTo - T.FadeFrom), 0.0, 1.0);
	return Master * K * K * (3 - 2 * K);
}

double FS47Photo86::Drawn() { return SP86::DrawnAmount; }

float FS47Photo86::Bounce()
{
	const float V = SP86::CvBounce.GetValueOnGameThread();
	return FMath::IsFinite(V) ? FMath::Lerp(1.f, FMath::Clamp(V, 0.f, 8.f), float(SP86::DrawnAmount)) : 1.f;
}

float FS47Photo86::Leak()
{
	const float V = SP86::CvLeak.GetValueOnGameThread();
	return FMath::IsFinite(V) ? FMath::Clamp(V, 0.f, 1.f) * float(SP86::DrawnAmount) : 0.f;
}

float FS47Photo86::Haze()
{
	const float V = SP86::CvHaze.GetValueOnGameThread();
	return FMath::IsFinite(V) ? FMath::Lerp(1.f, FMath::Clamp(V, 0.f, 1.f), float(SP86::DrawnAmount)) : 1.f;
}

float FS47Photo86::EdgeAlign()
{
	return SP86::EdgeAlignFor(SP86::CvNoEdgeHalo.GetValueOnGameThread() > 0,
		SP86::CvEdgeAlignAllDay.GetValueOnGameThread() > 0, SP86::DrawnAmount);
}

bool FS47Photo86::EdgeAlignSelfTest(TArray<FString>& Lines)
{
	const bool bPass = SP86::EdgeAlignFor(true, true, 0.0) == 1.f
		&& SP86::EdgeAlignFor(true, true, .5) == 1.f
		&& SP86::EdgeAlignFor(true, false, 0.0) == 0.f
		&& SP86::EdgeAlignFor(true, false, .5) == .5f
		&& SP86::EdgeAlignFor(true, false, 1.0) == 1.f
		&& SP86::EdgeAlignFor(false, true, 1.0) == 0.f
		&& SP86::EdgeAlignFor(false, false, 1.0) == 0.f;
	Lines.Add(FString::Printf(TEXT("%s photo86: N-93 alignment works at night and dusk, preserves d278 in comparison mode, and honours NoEdgeHalo 0"),
		bPass ? TEXT("ok  ") : TEXT("FAIL")));
	return bPass;
}

void FS47Photo86::Step(AS47Web* W, double Daylight)
{
	UWorld* World = W ? W->GetWorld() : nullptr;
	if (!World) return;
	APostProcessVolume* V = SP86::Volume.Get();
	if (V && V->GetWorld() != World) V = nullptr;
	const double Amount = AmountAt(Daylight);
	if (!(Amount > 0)) { SP86::Off(V); return; }
	// PLAY-1126-13: the switch flipped: the instance is made again from the other material
	const bool bWantBody = SP86::CvBodyBend.GetValueOnGameThread() > 0;
	if (SP86::Mid.IsValid() && SP86::MidBody >= 0 && (SP86::MidBody > 0) != bWantBody && !(bWantBody && SP86::bBodyMissingSaid))
	{
		if (V) FS47Look86::Apply(V->Settings, SP86::Mid.Get(), false);
		SP86::Mid.Reset();
	}
	bool bIsBody = false;
	UMaterialInterface* Mat = SP86::Mid.IsValid() ? nullptr : SP86::Material(bWantBody, bIsBody);
	if (!SP86::Mid.IsValid() && !Mat)
	{
		if (!SP86::bMissingSaid)
		{
			SP86::bMissingSaid = true;
			UE_LOG(LogS47Photo86, Warning, TEXT("S47: Photo86 is on but %s is missing: nothing drawn (build it with Tools/photo86/make_photo86.sh)"), SP86::MaterialPath);
		}
		SP86::Off(V);
		return;
	}
	if (!V)
	{
		FActorSpawnParameters SP;
		SP.ObjectFlags |= RF_Transient;
		V = World->SpawnActor<APostProcessVolume>(APostProcessVolume::StaticClass(), FTransform::Identity, SP);
		if (!V) return;
		V->bUnbound = true;
		V->Priority = .5f;       // above the game's global volume (0), below Look86's (1); it sets no field of its own
		V->BlendWeight = 1.f;
		SP86::Volume = V;
		SP86::Mid.Reset();
	}
	UMaterialInstanceDynamic* D = SP86::Mid.Get();
	if (!D || D->GetOuter() != V)
	{
		if (!Mat) Mat = SP86::Material(bWantBody, bIsBody);
		if (!Mat) return;
		D = UMaterialInstanceDynamic::Create(Mat, V); // held by the volume's blendable while on
		SP86::Mid = D;
		SP86::MidBody = bIsBody ? 1 : 0;
		D->SetScalarParameterValue(TEXT("BodyBend"), bIsBody ? 1.f : 0.f);
		UE_LOG(LogS47Photo86, Display, TEXT("S47: Photo86 drawn through %s (s47.look.Photo86.BodyBend %d)"), *Mat->GetName(), bWantBody ? 1 : 0);
		SP86::bWritten = false;
	}
	const FString Dev = SP86::CvDev.GetValueOnGameThread();
	const int32 Edge = SP86::CvNoEdgeHalo.GetValueOnGameThread() > 0 ? 1 : 0;
	if (!SP86::bWritten || SP86::WrittenAmount != Amount || SP86::WrittenDev != Dev || SP86::WrittenEdge != Edge)
	{
		const FTable T = Table();
		D->SetScalarParameterValue(TEXT("Amount"), float(Amount));
		D->SetVectorParameterValue(TEXT("Gain"), FLinearColor(T.Gain));
		D->SetVectorParameterValue(TEXT("ToneA"), FLinearColor(float(T.Tone[0]), float(T.Tone[1]), float(T.Tone[2]), 1.f));
		D->SetVectorParameterValue(TEXT("ToneB"), FLinearColor(float(T.Tone[3]), float(T.Tone[4]), 0.f, 1.f));
		D->SetScalarParameterValue(TEXT("Saturation"), float(T.Saturation));
		D->SetScalarParameterValue(TEXT("SkyGamma"), float(T.SkyGamma));
		D->SetScalarParameterValue(TEXT("SkySaturation"), float(T.SkySaturation));
		D->SetVectorParameterValue(TEXT("SkyTint"), FLinearColor(T.SkyTint));
		D->SetScalarParameterValue(TEXT("GreenHue"), float(T.GreenHue));
		D->SetScalarParameterValue(TEXT("GreenSaturation"), float(T.GreenSaturation));
		D->SetScalarParameterValue(TEXT("GreenGain"), float(T.GreenGain));
		D->SetScalarParameterValue(TEXT("Grain"), float(T.Grain));
		if (!SP86::bWritten || SP86::WrittenDev != Dev || SP86::WrittenEdge != Edge || (SP86::WrittenAmount < 1) != (Amount < 1))
			UE_LOG(LogS47Photo86, Display, TEXT("S47: Photo86 amount %.3f at daylight %.3f (sat %.2f tone %.3f %.3f %.3f %.3f %.3f grain %.2f noEdgeHalo %d dev \"%s\") through M_Photo86 after M_WebTone"),
				Amount, Daylight, T.Saturation, T.Tone[0], T.Tone[1], T.Tone[2], T.Tone[3], T.Tone[4], T.Grain, Edge, *Dev);
		SP86::bWritten = true; SP86::WrittenAmount = Amount; SP86::WrittenDev = Dev; SP86::WrittenEdge = Edge;
	}
	FS47Look86::Apply(V->Settings, D, true);
	V->bEnabled = true;
	SP86::DrawnAmount = Amount;
}
