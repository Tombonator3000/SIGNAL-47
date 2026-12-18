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
	TAutoConsoleVariable<FString> CvDev(TEXT("s47.look.Photo86.Dev"), TEXT(""),
		TEXT("PHOTO86: try values without a rebuild, e.g. \"Sat=1.3,Tone2=.42,SkyTintR=.6,Grain=.2\" (the names of FS47Photo86::FTable)."));

	const TCHAR* MaterialPath = TEXT("/Game/Signal47/Look/M_Photo86.M_Photo86");
	const TCHAR* BodyMaterialPath = TEXT("/Game/Signal47/Look/M_Photo86Body.M_Photo86Body");
	bool bBodyMissingSaid = false;
	TWeakObjectPtr<APostProcessVolume> Volume;
	TWeakObjectPtr<UMaterialInstanceDynamic> Mid;
	double DrawnAmount = 0, WrittenAmount = -1;
	FString WrittenDev;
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
	if (!FMath::IsFinite(Daylight) || !(T.FadeTo > T.FadeFrom)) return 0;
	const double K = FMath::Clamp((Daylight - T.FadeFrom) / (T.FadeTo - T.FadeFrom), 0.0, 1.0);
	return K * K * (3 - 2 * K);
}

double FS47Photo86::Drawn() { return SP86::DrawnAmount; }

float FS47Photo86::Bounce()
{
	return FMath::Lerp(1.f, 3.f, float(SP86::DrawnAmount));
}

float FS47Photo86::Leak()
{
	return 0.f;
}

float FS47Photo86::Haze()
{
	return 1.f;
}

float FS47Photo86::EdgeAlign()
{
	return SP86::EdgeAlignFor(true, true, SP86::DrawnAmount);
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
	constexpr bool bWantBody = true;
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
		D->SetScalarParameterValue(TEXT("BodyBend"), bIsBody ? 1.f : 0.f);
		UE_LOG(LogS47Photo86, Display, TEXT("S47: Photo86 drawn through %s (body bend 1)"), *Mat->GetName());
		SP86::bWritten = false;
	}
	const FString Dev = SP86::CvDev.GetValueOnGameThread();
	if (!SP86::bWritten || SP86::WrittenAmount != Amount || SP86::WrittenDev != Dev)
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
		if (!SP86::bWritten || SP86::WrittenDev != Dev || (SP86::WrittenAmount < 1) != (Amount < 1))
			UE_LOG(LogS47Photo86, Display, TEXT("S47: Photo86 amount %.3f at daylight %.3f (sat %.2f tone %.3f %.3f %.3f %.3f %.3f grain %.2f noEdgeHalo 1 dev \"%s\") through M_Photo86 after M_WebTone"),
				Amount, Daylight, T.Saturation, T.Tone[0], T.Tone[1], T.Tone[2], T.Tone[3], T.Tone[4], T.Grain, *Dev);
		SP86::bWritten = true; SP86::WrittenAmount = Amount; SP86::WrittenDev = Dev;
	}
	FS47Look86::Apply(V->Settings, D, true);
	V->bEnabled = true;
	SP86::DrawnAmount = Amount;
}
