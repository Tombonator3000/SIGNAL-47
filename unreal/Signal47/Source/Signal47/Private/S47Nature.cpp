// NATURE-20261201: see S47Nature.h.
#include "S47Nature.h"
#include "S47Mesas.h"
#include "S47Web.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UObjectIterator.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47Nature, Log, All);

namespace S47NatureLocal
{
	TAutoConsoleVariable<int32> CvNature(TEXT("s47.look.Nature"), 1,
		TEXT("NATURE-20261201: 1 one palette for the range, the mesas and the plain, their shadow on themselves and the air's own light on the far ranges (/Game/Nature, S47Nature.h); 0 exactly as before. At once, either way."),
		ECVF_Default);
	TAutoConsoleVariable<FString> CvSet(TEXT("s47.nature.Set"), TEXT(""),
		TEXT("NATURE-20261201 tuning over the built-in values: \"Name=v;Name=r,g,b;R:Name=v;M:Name=v\" (R: the range only, M: the mesas only). Also PlainGain=r,g,b, PlainDusk=v, HazeGain=v, HazeTint=r,g,b, FillK=v."),
		ECVF_Default);

	const TCHAR* const RangePath = TEXT("/Game/Nature/M_S47_NatureRange.M_S47_NatureRange");
	const TCHAR* const MesaPath = TEXT("/Game/Nature/M_S47_NatureMesa.M_S47_NatureMesa");
	const TCHAR* const MeshPath = TEXT("/Game/Nature/SM_S47_NatureRange.SM_S47_NatureRange");
	// The built-in values: rounds 1-6 of NATURE-20261201, tuned against the frames (TARGETS.md). Anything in s47.nature.Set goes over these.
	const TCHAR* const Defaults = TEXT("NColSat=.5;NColContrast=.8;NFootNoise=.3;NPatch=.2;NRedAmt=.7;NRedTint=1.12,.86,.74;NAlluvAmt=.8;NAlluvTint=1.04,.97,.88;")
		TEXT("NCavity=.9;NApronK=.82;NShadowK=1;NSunSky=7;NPenumbra=.02;NBias=3;NHazeAbsorb=1;NFlat=.05;NBedsK=2;NShadeWarm=.95,.78,.65;NShadeWarmK=.5;")
		TEXT("NHazeDesat=.7;NHazeNear=1.15,1.0,.85;NHazeFar=.85,.95,1.3;NFillShade=.3,.24,.34;NBandK=.65;NBandM=22;M:NBandK=0;M:NHazeDesat=.35;M:NHazeAbsorb=.8;")
		TEXT("R:NSoilTint=1.75,1.25,1.0;R:NRockTint=1.45,1.42,1.4;M:NRockTint=.92,.76,.7;M:NSoilTint=1.2,1.0,.85;")
		TEXT("PlainGain=1,1,1;PlainCrust=1,1,1;PlainDusk=0;SaroOchre=.16;YardGain=.62,.58,.6;BushTint=1.1,.85,2.2;")
		TEXT("HazeMost=.8;HazeGain=15;HazeTint=1.05,1.0,1.15;HazeDusk=-.65;FillK=0;FillFogK=22");

	struct FValue { int32 Target = 0; bool bVector = false; FLinearColor V = FLinearColor::Black; };   // Target: 0 both, 1 range, 2 mesas
	struct FState
	{
		TWeakObjectPtr<AS47Web> World;
		TStrongObjectPtr<UMaterialInstanceDynamic> Range, Mesa;
		TWeakObjectPtr<UStaticMeshComponent> RangeC, MesaC;
		TStrongObjectPtr<UStaticMesh> Mesh, OldMesh;   // the sharpened range (Tools/nature/sharpen_range.py) and the one it stands in for
		bool bTried = false, bOnRange = false, bOnMesa = false;
		double Next = 0;
		FString Parsed = TEXT("\x1");
		TMap<FName, FValue> Values;
		FVector SunW = FVector::UpVector;
		FLinearColor Air = FLinearColor::Black, FogLight = FLinearColor::Black;
		float SunE = 0;
		double NextLog = 0;
		FString Note = TEXT("not made");
	};
	FState& State() { static FState S; return S; }
	bool CommandLineOff() { static const bool bOff = FParse::Param(FCommandLine::Get(), TEXT("S47NatureOff")); return bOff; }

	void Parse(FState& S)
	{
		const FString Want = FString(Defaults) + TEXT(";") + CvSet.GetValueOnGameThread();
		if (Want == S.Parsed) return;
		S.Parsed = Want;
		S.Values.Reset();
		TArray<FString> Items;
		Want.ParseIntoArray(Items, TEXT(";"), true);
		for (FString Item : Items)
		{
			Item.TrimStartAndEndInline();
			FValue V;
			if (Item.StartsWith(TEXT("R:"))) { V.Target = 1; Item.RightChopInline(2); }
			else if (Item.StartsWith(TEXT("M:"))) { V.Target = 2; Item.RightChopInline(2); }
			FString Name, Rest;
			if (!Item.Split(TEXT("="), &Name, &Rest)) continue;
			TArray<FString> Parts;
			Rest.ReplaceInline(TEXT("/"), TEXT(","));   // (r/g/b as well: -ExecCmds splits its commands at commas)
			Rest.ParseIntoArray(Parts, TEXT(","), true);
			if (Parts.Num() == 3) { V.bVector = true; V.V = FLinearColor(FCString::Atof(*Parts[0]), FCString::Atof(*Parts[1]), FCString::Atof(*Parts[2]), 1.f); }
			else if (Parts.Num() == 1) V.V = FLinearColor(FCString::Atof(*Parts[0]), 0.f, 0.f, 0.f);
			else continue;
			const FName Key(*(Name.TrimStartAndEnd() + (V.Target == 1 ? TEXT("@R") : V.Target == 2 ? TEXT("@M") : TEXT(""))));
			S.Values.Add(Key, V);
		}
	}
	float Scalar(const FState& S, const TCHAR* Name, float Or)
	{
		const FValue* V = S.Values.Find(FName(Name));
		return V ? V->V.R : Or;
	}
	FLinearColor Vector(const FState& S, const TCHAR* Name, const FLinearColor& Or)
	{
		const FValue* V = S.Values.Find(FName(Name));
		return V && V->bVector ? V->V : Or;
	}

	void Make(AS47Web* W, FState& S)
	{
		S.bTried = true;
		const auto Load = [](const TCHAR* Path) -> UMaterialInterface*
		{
			if (!FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(FString(Path)))) return nullptr;
			return LoadObject<UMaterialInterface>(nullptr, Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
		};
		UMaterialInterface* RangeM = Load(RangePath);
		UMaterialInterface* MesaM = Load(MesaPath);
		if (!RangeM) { S.Note = TEXT("/Game/Nature is not imported: the range and the mesas as before"); UE_LOG(LogS47Nature, Display, TEXT("S47: nature: %s"), *S.Note); return; }
		S.Range.Reset(UMaterialInstanceDynamic::Create(RangeM, W));
		if (MesaM) S.Mesa.Reset(UMaterialInstanceDynamic::Create(MesaM, W));
		if (FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(FString(MeshPath))))
			S.Mesh.Reset(LoadObject<UStaticMesh>(nullptr, MeshPath, nullptr, LOAD_NoWarn | LOAD_Quiet));
		for (UMaterialInstanceDynamic* M : { S.Range.Get(), S.Mesa.Get() }) if (M) M->SetForceMipLevelsToBeResident(true, true, -1.f);
		S.Note = FString::Printf(TEXT("made: range %s, mesas %s, sharpened range %s"), S.Range ? TEXT("yes") : TEXT("no"), S.Mesa ? TEXT("yes") : TEXT("no"), S.Mesh ? TEXT("yes") : TEXT("no"));
		UE_LOG(LogS47Nature, Display, TEXT("S47: nature %s"), *S.Note);
	}

	// Whatever the source has set (tint, haze, gravel: everyone who tones the range's or the mesas' own MID), on ours as well.
	void Copy(UMaterialInstanceDynamic* From, UMaterialInstanceDynamic* To)
	{
		if (!From || !To) return;
		for (const FScalarParameterValue& P : From->ScalarParameterValues)
		{
			float Was = 0;
			if (!To->GetScalarParameterValue(P.ParameterInfo, Was) || FMath::Abs(Was - P.ParameterValue) > 1e-5f) To->SetScalarParameterValueByInfo(P.ParameterInfo, P.ParameterValue);
		}
		for (const FVectorParameterValue& P : From->VectorParameterValues)
		{
			FLinearColor Was;
			if (!To->GetVectorParameterValue(P.ParameterInfo, Was) || !Was.Equals(P.ParameterValue, 1e-5f)) To->SetVectorParameterValueByInfo(P.ParameterInfo, P.ParameterValue);
		}
	}

	// The light that lights the land now: the strongest directional light in this world (the sun, the dusk's blue, a moon), and the
	// air's own light, from all of them, for the haze.
	void Light(UWorld* World, FState& S)
	{
		const UDirectionalLightComponent* Best = nullptr;
		float BestE = 0;
		FLinearColor Air = FLinearColor::Black;
		for (TObjectIterator<UDirectionalLightComponent> It; It; ++It)
		{
			const UDirectionalLightComponent* D = *It;
			if (!D || D->GetWorld() != World || !D->IsRegistered() || !D->IsVisible() || !D->bAffectsWorld) continue;
			const FLinearColor C = D->GetLightColor() * D->Intensity;
			const float E = C.GetLuminance();
			const FVector ToSun = -D->GetComponentTransform().GetUnitAxis(EAxis::X);
			Air += C * float(.25 + .75 * FMath::Max(0.0, ToSun.Z));
			if (E > BestE) { BestE = E; Best = D; }
		}
		S.SunE = BestE;
		S.Air = Air;
		if (Best) S.SunW = -Best->GetComponentTransform().GetUnitAxis(EAxis::X);
		// the air's own light is the fog's: what the engine adds over the plain's distance, so the ranges and the plain go into one air
		S.FogLight = FLinearColor::Black;
		float Most = -1;
		for (TObjectIterator<UExponentialHeightFogComponent> It; It; ++It)
		{
			const UExponentialHeightFogComponent* F = *It;
			if (!F || F->GetWorld() != World || !F->IsRegistered() || !F->IsVisible() || F->FogDensity <= Most) continue;
			Most = F->FogDensity;
			S.FogLight = F->FogInscatteringLuminance;
		}
		const double Now = FPlatformTime::Seconds();
		if (Now >= S.NextLog)
		{
			S.NextLog = Now + 20;
			UE_LOG(LogS47Nature, Display, TEXT("S47: nature light: sun %.2f %.2f %.2f E %.3f, lights %.3f %.3f %.3f, fog %.4f %.4f %.4f"), S.SunW.X, S.SunW.Y, S.SunW.Z, S.SunE,
				S.Air.R, S.Air.G, S.Air.B, S.FogLight.R, S.FogLight.G, S.FogLight.B);
		}
	}

	void Tone(FState& S, UMaterialInstanceDynamic* To, int32 Target, const UStaticMeshComponent* Frame)
	{
		if (!To) return;
		const TCHAR* Suffix = Target == 1 ? TEXT("@R") : TEXT("@M");
		TMap<FName, FValue> Mine;
		for (const auto& Pair : S.Values)
		{
			const FString Key = Pair.Key.ToString();
			if (Key.Contains(TEXT("@"))) { if (Key.EndsWith(Suffix)) Mine.Add(FName(*Key.LeftChop(2)), Pair.Value); }
			else if (!Mine.Contains(Pair.Key)) Mine.Add(Pair.Key, Pair.Value);
		}
		// the target's own entries go over the shared ones
		for (const auto& Pair : S.Values)
		{
			const FString Key = Pair.Key.ToString();
			if (Key.EndsWith(Suffix)) Mine.Add(FName(*Key.LeftChop(2)), Pair.Value);
		}
		for (const auto& Pair : Mine)
		{
			const FString Key = Pair.Key.ToString();
			if (Key.StartsWith(TEXT("Plain")) || Key.StartsWith(TEXT("Yard")) || Key.StartsWith(TEXT("Bush")) || Key.StartsWith(TEXT("SaroOchre")) || Key.StartsWith(TEXT("HazeGain")) || Key.StartsWith(TEXT("HazeDusk")) || Key.StartsWith(TEXT("HazeTint")) || Key.StartsWith(TEXT("FillK")) || Key.StartsWith(TEXT("FillFogK")) || Key.StartsWith(TEXT("FillDayE")) || Key.StartsWith(TEXT("FillNightE"))) continue;
			if (Pair.Value.bVector) To->SetVectorParameterValue(Pair.Key, Pair.Value.V);
			else To->SetScalarParameterValue(Pair.Key, Pair.Value.V.R);
		}
		// the sun in the mesh's own axes (X is the map's u, Y its v, Z up) and in the world's
		const FVector SunL = Frame ? Frame->GetComponentTransform().InverseTransformVectorNoScale(S.SunW).GetSafeNormal() : FVector::UpVector;
		To->SetVectorParameterValue(TEXT("NSunL"), FLinearColor(float(SunL.X), float(SunL.Y), float(SunL.Z), 0.f));
		To->SetVectorParameterValue(TEXT("NSunW"), FLinearColor(float(S.SunW.X), float(S.SunW.Y), float(S.SunW.Z), 0.f));
		// the air's light: the fog's own inscattering (as the engine adds it over the plain), toned toward the far ranges' blue-violet
		const FLinearColor Tint = Vector(S, TEXT("HazeTint"), FLinearColor(1.f, 1.f, 1.f));
		const float Gain = Scalar(S, TEXT("HazeGain"), 1.f);
		// the dusk's share: the sun's light under DuskE (lux of the strongest light), and not yet the night's moon under NightE
		const float DayE = Scalar(S, TEXT("FillDayE"), 4.f), NightE = Scalar(S, TEXT("FillNightE"), .1f);
		const float Dusk = FMath::Clamp((DayE - S.SunE) / FMath::Max(DayE * .75f, .01f), 0.f, 1.f) * FMath::Clamp((S.SunE - NightE) / FMath::Max(NightE * 4.f, .01f), 0.f, 1.f);
		// (round 5: at dusk the far ranges stand in the afterglow's air, lighter than the land: HazeDusk more of it then)
		const FLinearColor Air = S.FogLight * Tint * Gain * (1.f + Scalar(S, TEXT("HazeDusk"), 0.f) * Dusk);
		To->SetVectorParameterValue(TEXT("NHazeLight"), FLinearColor(Air.R, Air.G, Air.B, 0.f));
		// and the sky's fill on the land itself: a share of the same light, white, on the land's own colour
		const float FillK = Scalar(S, Target == 1 ? TEXT("FillK@R") : TEXT("FillK@M"), Scalar(S, TEXT("FillK"), .1f));
		// (and a share of the air's own light: at dusk the sun is gone and the sky is what lights the land)
		const float FillFogK = Scalar(S, Target == 1 ? TEXT("FillFogK@R") : TEXT("FillFogK@M"), Scalar(S, TEXT("FillFogK"), 0.f));
		const FLinearColor Fill = S.Air * (FillK / UE_PI) + S.FogLight * (FillFogK * Dusk);
		To->SetVectorParameterValue(TEXT("NFill"), FLinearColor(Fill.R, Fill.G, Fill.B, 0.f));
	}
}

bool S47Nature::On() { return S47NatureLocal::CvNature.GetValueOnGameThread() != 0 && !S47NatureLocal::CommandLineOff(); }

void S47Nature::Reconcile(AS47Web* W, UStaticMeshComponent* Range, UMaterialInstanceDynamic* RangeMid)
{
	namespace L = S47NatureLocal;
	if (!W) return;
	L::FState& S = L::State();
	if (S.World.Get() != W) { S = L::FState(); S.World = W; }
	const bool bWant = On() && Range;
	if (bWant && !S.bTried) L::Make(W, S);
	S.RangeC = Range;
	// the mesas: ours on them while on, their own back when off (S47Mesas sets its own once, when made)
	UStaticMeshComponent* MesaC = S47Mesas::Component();
	UMaterialInstanceDynamic* MesaOwn = S47Mesas::OwnMid();
	const bool bMesa = bWant && MesaC && S.Mesa;
	if (MesaC && bMesa != S.bOnMesa)
	{
		S.bOnMesa = bMesa;
		MesaC->SetMaterial(0, bMesa ? static_cast<UMaterialInterface*>(S.Mesa.Get()) : static_cast<UMaterialInterface*>(MesaOwn));
	}
	else if (MesaC && bMesa && MesaC->GetMaterial(0) != S.Mesa.Get()) MesaC->SetMaterial(0, S.Mesa.Get());
	S.bOnRange = bWant && S.Range;
	// the sharpened range's mesh in place of the old one while on (same frame, UVs and foot), the old one back when off
	if (Range)
	{
		UStaticMesh* Have = Range->GetStaticMesh();
		if (S.bOnRange && S.Mesh && Have != S.Mesh.Get()) { S.OldMesh.Reset(Have); Range->SetStaticMesh(S.Mesh.Get()); }
		else if (!S.bOnRange && S.OldMesh && Have == S.Mesh.Get()) Range->SetStaticMesh(S.OldMesh.Get());
	}
	if (!bWant) return;
	const double Now = FPlatformTime::Seconds();
	if (Now < S.Next) return;
	S.Next = Now + .25;
	L::Parse(S);
	L::Light(W->GetWorld(), S);
	L::Copy(RangeMid, S.Range.Get());
	L::Copy(MesaOwn, S.Mesa.Get());
	L::Tone(S, S.Range.Get(), 1, Range);
	L::Tone(S, S.Mesa.Get(), 2, Range);   // (the mesas stand in the range's frame, with its transform)
}

bool S47Nature::IsNatureMesh(const UStaticMesh* Mesh)
{
	const S47NatureLocal::FState& S = S47NatureLocal::State();
	return Mesh && S.Mesh.Get() == Mesh;
}

UMaterialInterface* S47Nature::RangeMaterial(const AS47Web* W)
{
	const S47NatureLocal::FState& S = S47NatureLocal::State();
	return W && S.World.Get() == W && S.bOnRange && On() ? S.Range.Get() : nullptr;
}

UMaterialInstanceDynamic* S47Nature::AirSource()
{
	const S47NatureLocal::FState& S = S47NatureLocal::State();
	return S.bOnRange && On() ? S.Range.Get() : nullptr;
}

FLinearColor S47Nature::GroundGain(float Day)
{
	namespace L = S47NatureLocal;
	if (!On()) return FLinearColor::White;
	L::FState& S = L::State();
	L::Parse(S);
	const FLinearColor Gain = L::Vector(S, TEXT("PlainGain"), FLinearColor::White);
	// dusk: the plain dimmed most half way between day and night (Day .5), as the sky goes, not the night's own level
	const float Dusk = L::Scalar(S, TEXT("PlainDusk"), 0.f) * 4.f * Day * (1.f - Day);
	// (negative: the dusk's ground lifted, as the sky still lights it)
	return FMath::Lerp(FLinearColor::White, Gain, Day) * (1.f - FMath::Clamp(Dusk, -2.f, .9f));
}

FLinearColor S47Nature::YardGain(float Day)
{
	namespace L = S47NatureLocal;
	if (!On()) return FLinearColor::White;
	L::FState& S = L::State();
	L::Parse(S);
	return FMath::Lerp(FLinearColor::White, L::Vector(S, TEXT("YardGain"), FLinearColor::White), Day);
}

FLinearColor S47Nature::CrustGain(float Day)
{
	namespace L = S47NatureLocal;
	if (!On()) return FLinearColor::White;
	L::FState& S = L::State();
	L::Parse(S);
	return FMath::Lerp(FLinearColor::White, L::Vector(S, TEXT("PlainCrust"), FLinearColor::White), Day);
}

float S47Nature::SaroOchre()
{
	namespace L = S47NatureLocal;
	if (!On()) return 1.f;
	L::FState& S = L::State();
	L::Parse(S);
	// by day only (round 6): at dusk the decals' own warm ochre is what keeps the yard sand and not grey (sun E: day about 11, 18:50 under 1)
	const float Sun = FMath::Clamp((S.SunE - 1.f) / 3.f, 0.f, 1.f);
	return FMath::Lerp(1.f, FMath::Clamp(L::Scalar(S, TEXT("SaroOchre"), 1.f), .1f, 3.f), FMath::RoundToFloat(Sun * 20.f) / 20.f);
}

FVector S47Nature::BushTint()
{
	namespace L = S47NatureLocal;
	if (!On()) return FVector::OneVector;
	L::FState& S = L::State();
	L::Parse(S);
	const FLinearColor C = L::Vector(S, TEXT("BushTint"), FLinearColor::White);
	return FVector(C.R, C.G, C.B);
}

uint32 S47Nature::BushStamp()
{
	const FVector B = BushTint();
	return HashCombine(GetTypeHash(B.X), HashCombine(GetTypeHash(B.Y), GetTypeHash(B.Z)));
}

uint32 S47Nature::GroundStamp()
{
	namespace L = S47NatureLocal;
	L::FState& S = L::State();
	L::Parse(S);
	return HashCombine(GetTypeHash(On()), GetTypeHash(S.Parsed));
}

void S47Nature::Report(const AS47Web*, TArray<FString>& Lines)
{
	const S47NatureLocal::FState& S = S47NatureLocal::State();
	Lines.Add(FString::Printf(TEXT("nature: %s, range %s, mesas %s, sun %.2f %.2f %.2f (E %.2f) (s47.look.Nature %d)"), *S.Note, S.bOnRange ? TEXT("on") : TEXT("off"),
		S.bOnMesa ? TEXT("on") : TEXT("off"), S.SunW.X, S.SunW.Y, S.SunW.Z, S.SunE, S47NatureLocal::CvNature.GetValueOnGameThread()));
}
