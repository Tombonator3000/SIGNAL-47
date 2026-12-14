// NATURE-20261201: see S47Nature.h.
#include "S47Nature.h"
#include "S47Mesas.h"
#include "S47Web.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/CoreDelegates.h"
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
	bool bSetDirty = true;   // s47.nature.Set was set (its callback): parsed again on the next read, not on every one
	TAutoConsoleVariable<FString> CvSet(TEXT("s47.nature.Set"), TEXT(""),
		TEXT("NATURE-20261201 tuning over the built-in values: \"Name=v;Name=r,g,b;R:Name=v;M:Name=v\" (R: the range only, M: the mesas only). Also PlainGain=r,g,b, PlainDusk=v, HazeGain=v, HazeTint=r,g,b, FillK=v."),
		FConsoleVariableDelegate::CreateLambda([](IConsoleVariable*) { bSetDirty = true; }), ECVF_Default);

	const TCHAR* const RangePath = TEXT("/Game/Nature/M_S47_NatureRange.M_S47_NatureRange");
	const TCHAR* const MesaPath = TEXT("/Game/Nature/M_S47_NatureMesa.M_S47_NatureMesa");
	const TCHAR* const MeshPath = TEXT("/Game/Nature/SM_S47_NatureRange.SM_S47_NatureRange");
	const TCHAR* const CreosotePath = TEXT("/Game/Nature/T_Nature_CreosoteDusty.T_Nature_CreosoteDusty");
	// The built-in values: rounds 1-8 of NATURE-20261201 (round 8: the creosote's dusty atlas takes a near neutral BushTint, the dusk's fill and plain lifted), tuned against the frames (TARGETS.md). Anything in s47.nature.Set goes over these.
	// Round 12-20 (NATURE3-20261202): less saturated soil by day (DayNColSat .34; .5 at dusk, where less read as snow on far ridges), lighter shade sides (NShadeWarmK .5 -> .3), dark juniper speckle in groups (NJun*), by day a brighter range
	// soil (DayNSoilTint), a lifted sunlit side (DaySunLift) and a wider, darker, blockier talus (DayTalus*, NTalusBlk); a brighter, warmer dusk
	// (FillFogK 30 with NFillLit less orange, PlainDusk -1.4 in a warm brown), the dusk's fill kept further off far land (NFillFar .08, the mesas .15).
	const TCHAR* const Defaults = TEXT("NColSat=.5;DayNColSat=.34;NColContrast=.8;NFootNoise=.3;NPatch=.2;NRedAmt=.7;NRedTint=1.12,.86,.74;NAlluvAmt=.8;NAlluvTint=1.04,.97,.88;")
		TEXT("NCavity=.9;NApronK=.82;NShadowK=1;NSunSky=7;NPenumbra=.02;NBias=3;NHazeAbsorb=1;NFlat=.05;NBedsK=2;NShadeWarm=.95,.78,.65;NShadeWarmK=.3;")
		TEXT("NHazeDesat=.7;NHazeNear=1.15,1.0,.85;NHazeFar=.85,.95,1.3;NFillShade=.3,.24,.34;NBandK=.95;NBandM=22;M:NBandK=0;M:NHazeDesat=.35;M:NHazeAbsorb=.8;")
		TEXT("R:NSoilTint=1.75,1.25,1.0;R:DayNSoilTint=3.3,2.25,1.8;R:NRockTint=1.45,1.42,1.4;M:NRockTint=.92,.76,.7;M:NSoilTint=1.2,1.0,.85;")
		TEXT("PlainGain=1,1,1;PlainCrust=1,1,1;PlainDusk=-1.4;PlainDuskTint=1.2,1.05,.45;SaroOchre=.16;YardGain=.62,.58,.6;BushTint=1.7,1.25,1.6;")
		TEXT("HazeMost=.8;HazeGain=15;HazeTint=1.05,1.0,1.15;HazeDusk=-.65;HazeNight=.1;FillK=0;FillFogK=30;M:FillFogK=38;NFillLit=1.0,.95,.85;NFillFar=.08;M:NFillFar=.15;")
		TEXT("NTalusK=.85;NTalusTop=45;NTalusTint=.9,.8,.68;DayTalusK=1;DayTalusTop=110;DayTalusTint=.75,.62,.52;NTalusBlk=1;DaySunLift=1.25,1.18,1.1;NNearGate=.5;")
		TEXT("NJunColor=.005,.006,.004;NJunK=3;NJunCell=5;NJunR=.95;NJunDrain=1.5;NJunGrpBig=1;NJunGrpLo=.6;NJunGrpHi=.66;NJunHaze=.4;NJunPx=.5;NJunEdge=.6;")
		TEXT("NJunPxC=3;NJunRim=1;NJunHigh=.5;NJunNorth=.5;NJunMin=.8;ChollaTint=.38,.42,.62;")
		// (round 18: by day softer cast shadow and warmer shade, the far ranges less blue and bright)
		TEXT("DayNSunSky=4.5;DayNShadeWarm=1.05,.92,.8;DayNHazeFar=.8,.85,1.0;R:DayNHazeDesat=.8;")
		// Round 21-30 (NATURE4-20261202), over the above: junipers as clumps of uneven, softer, dark olive shrubs on the lower slopes and in the
		// drainages, not an even pepper (NJunJit, NJunSzV, NJunLobe, NJunClump over 1 for bare ground between, NJunDrain, NJunHigh 1, NJunSoft;
		// lighter at dusk, DuskNJunColor); less of the hills' camouflage blotches (NPatch); at dusk the sunlit faces less red and less saturated
		// (DuskSunLift, DuskNLitSat, the haze gating them less, DuskNNearGate) and more of the sky's fill (FillFogK, NFillShade, NFillLit), the
		// pale caprock less (DuskNCapK); by day a lifted shade side (DayNShadeWarm/K), a less red sun lift (DaySunLift), the range's soil less
		// saturated (DayNColSat), a darker grey-brown talus (DayTalusTint); the SARO yard toward the desert's own soil by day (YardGain,
		// SaroOchre, SaroTint, SaroSoft, SaroDustK, less of the dust's round stamps SaroDustOp; StationGain keeps round 20's YardGain on the station's sand), less lifted at dusk (YardDusk).
		TEXT("NJunJit=.9;NJunSzV=1;NJunLobe=1;NJunClump=2.5;NJunDrain=3;NJunHigh=1;NJunR=1.4;NJunK=5.5;NJunPx=.6;NJunMin=.5;NJunSoft=.3;")
		TEXT("NJunColor=.01,.011,.006;DuskNJunColor=.05,.04,.03;NPatch=.1;NLitSat=1;DuskNLitSat=.65;DuskNNearGate=.2;DuskSunLift=.45,.43,.48;")
		TEXT("M:DuskSunLift=.42,.4,.45;FillFogK=46;M:FillFogK=44;NFillLit=.8,.75,.7;NFillShade=.6,.45,.4;M:NFillShade=.7,.52,.46;NCapK=.6;DuskNCapK=.2;")
		TEXT("DayNShadeWarm=1.6,1.38,1.15;NShadeWarmK=.3;DayNShadeWarmK=.7;DaySunLift=1.3,1.24,1.14;R:DayNColSat=.3;DayTalusTint=.7,.64,.58;")
		TEXT("YardGain=.85,.68,.68;StationGain=.62,.58,.6;YardDusk=.5;SaroOchre=.27;SaroTint=1,1.4,2.9;SaroDustK=.45;SaroDustOp=.2")
		// Round 32 (NATURE5-20261202, Tom's yard sheet): the yard's earth patches off their 7 m grid (SaroJit of a cell, radius SaroRadLo..Hi),
		// laid on the land's own height where it rolls south of the yard (SaroFollow), thinning out over SaroFringe m past the old edge; the
		// redder patches thinner (SaroBOp) and none of them in the small row along the paving (SaroSmallB 0, SaroSmallJit); the dust tongues
		// long along the edge (SaroTongue) and a thin veil of the same dust 4-8 m wide from the tar into the yard (SaroVeil). All read by
		// S47SaroHeroDress through SaroYard, which gives its own old value while off.
		// SaroSoft 5 -> 1.4: the decal's Soft is where its disc starts to fall off (FS47SaroHero: .15 x SaroSoft), so 5 made every disc
		// a hard rim at three quarters of its radius; 1.4 fades each from a fifth out (.6 left the dusk yard pale and blotched, r33).
		// The diamonds themselves were the decal's outline noise (a value noise on a world grid) cut by its threshold Break: SaroBreak and
		// SaroBBreak 0 take that threshold away; its second octave also tints the colour, so its cells are kept small (SaroSize,
		// SaroBSize, SaroVeilSize: at 12 m they were diamonds of their own, r35). Crumbs thinner (SaroCrumb), dust less bright at dusk (SaroDustDusk) and its outline on a
		// slightly coarser noise (SaroDustSize; Break .5 made them round dots, r35).
		TEXT(";SaroSoft=1.4;SaroJit=.42;SaroRadLo=1;SaroRadHi=1.4;SaroFollow=1;SaroFringe=9;SaroBOp=.6;SaroSmallB=0;SaroSmallJit=.4;SaroTongue=1;SaroVeil=.3;SaroBreak=0;SaroSize=120;SaroBBreak=0;SaroBSize=100;SaroVeilBreak=.3;SaroCrumb=.35;SaroDustDusk=.55;SaroDustBreak=1;SaroDustSize=80;SaroVeilSize=120;SaroTongueLong=1.7;SaroTongueThin=.7;SaroSpillLong=2.2;SaroSpillThin=.4;SaroSpillOp=.55")
		// Round 39-42: by day the shade side a little lighter (DayNShadeWarmK .7 -> 1: sun/shade 8.1 -> 7.7, the target). Brighter mesas
		// at dusk (M:FillFogK 60, M:NFillFar .5: mesa .014 -> .025 against .040) lit the hwy-south-end land against its sky 1.75 -> 2.08
		// (snow.py) and were left out.
		TEXT(";DayNShadeWarmK=1")
		// Round 45 (NATURE7-20261202): the mesas lighter at dusk in their own albedo only (M:DuskNRockTint, M:DuskNSoilTint; the sky's fill
		// and the far land untouched): mesa face Y .021 -> .038 in the same session (target .040); more (2.0 rock) made the far caprock ghostly.
		TEXT(";M:DuskNRockTint=1.5,1.45,1.45;M:DuskNSoilTint=1.9,1.7,1.5")
		// and by day the junipers softer and less black, so they are shrubs and not punched spots (NJunSoft .3 -> .5, NJunColor, NJunPx
		// .6 -> .5; r45 trial at .6/.03/.45 took the dark share in hwy-ne 2.2 -> .4 %, these lie between).
		TEXT(";NJunSoft=.5;NJunColor=.02,.02,.012;NJunPx=.5");

	struct FValue { int32 Target = 0; bool bVector = false; FLinearColor V = FLinearColor::Black; };   // Target: 0 both, 1 range, 2 mesas
	// The built-in values and s47.nature.Set, parsed once per change of the cvar (not per call, not per world)
	struct FParsed
	{
		FString Raw = TEXT("\x1");   // the cvar's text last parsed
		uint32 Stamp = 0;            // bumped whenever the values change (GroundStamp)
		TMap<FName, FValue> Values;
		TArray<TPair<FName, FValue>> Toned[2];   // what Tone writes on the range's (0) and the mesas' (1) MID, the target's own over the shared
		TArray<TOptional<FValue>> DayToned[2];   // round 12: per Toned entry, its Day<Name> (what the sun's full gives), if one is set
		TArray<TOptional<FValue>> DuskToned[2];  // round 21: per Toned entry, its Dusk<Name> (what the dusk's full gives), if one is set
		TSet<FName> Owned[2];                    // all Tone writes there, so Copy leaves those alone
		FLinearColor PlainGain = FLinearColor::White, PlainCrust = FLinearColor::White, YardGain = FLinearColor::White, StationGain = FLinearColor::White, SaroTint = FLinearColor::White, BushTint = FLinearColor::White, PlainDuskTint = FLinearColor::White, ChollaTint = FLinearColor::White;
		float PlainDusk = 0, SaroOchre = 1, YardDusk = 0, SaroSoft = 1, SaroDustK = 1, SaroDustOp = 1;
	};
	struct FState
	{
		TWeakObjectPtr<AS47Web> World;
		TStrongObjectPtr<UMaterialInstanceDynamic> Range, Mesa;
		TWeakObjectPtr<UStaticMeshComponent> RangeC, MesaC;
		TStrongObjectPtr<UStaticMesh> Mesh, OldMesh;   // the sharpened range (Tools/nature/sharpen_range.py) and the one it stands in for
		bool bTried = false, bOnRange = false, bOnMesa = false;
		double Next = 0;
		// the world's directional lights and height fogs, found once and kept (Light): found again on a new world, a lost one, or every 5 s
		TWeakObjectPtr<UWorld> LightWorld;
		TArray<TWeakObjectPtr<UDirectionalLightComponent>> Suns;
		TArray<TWeakObjectPtr<UExponentialHeightFogComponent>> Fogs;
		double NextScan = 0;
		FVector SunW = FVector::UpVector;
		FLinearColor Air = FLinearColor::Black, FogLight = FLinearColor::Black;
		float SunE = 0;
		double NextLog = 0;
		FString Note = TEXT("not made");
	};
	FState& State() { static FState S; return S; }
	bool CommandLineOff() { static const bool bOff = FParse::Param(FCommandLine::Get(), TEXT("S47NatureOff")); return bOff; }

	FParsed& Parsed() { static FParsed P; return P; }

	// (a number as a whole: "1e-3" and "-.65" are, "abc" and "1.2x" are not)
	bool Number(const FString& Text, float& Out)
	{
		const TCHAR* C = *Text;
		if (*C == '+' || *C == '-') ++C;
		int32 Digits = 0;
		while (FChar::IsDigit(*C)) { ++C; ++Digits; }
		if (*C == '.') { ++C; while (FChar::IsDigit(*C)) { ++C; ++Digits; } }
		if (!Digits) return false;
		if (*C == 'e' || *C == 'E')
		{
			++C;
			if (*C == '+' || *C == '-') ++C;
			if (!FChar::IsDigit(*C)) return false;
			while (FChar::IsDigit(*C)) ++C;
		}
		if (*C != 0) return false;
		Out = FCString::Atof(*Text);
		return FMath::IsFinite(Out);
	}

	// Only when s47.nature.Set was set and its text is new: everything else reads what was parsed.
	const FParsed& Parse()
	{
		FParsed& P = Parsed();
		if (!bSetDirty) return P;
		bSetDirty = false;
		const FString Raw = CvSet.GetValueOnGameThread();
		if (Raw == P.Raw) return P;
		P.Raw = Raw;
		++P.Stamp;
		P.Values.Reset();
		TArray<FString> Items;
		(FString(Defaults) + TEXT(";") + Raw).ParseIntoArray(Items, TEXT(";"), true);
		for (FString Item : Items)
		{
			Item.TrimStartAndEndInline();
			if (Item.IsEmpty()) continue;
			const FString Whole = Item;
			FValue V;
			if (Item.StartsWith(TEXT("R:"))) { V.Target = 1; Item.RightChopInline(2); }
			else if (Item.StartsWith(TEXT("M:"))) { V.Target = 2; Item.RightChopInline(2); }
			FString Name, Rest;
			if (!Item.Split(TEXT("="), &Name, &Rest) || Name.TrimStartAndEnd().IsEmpty())
			{
				UE_LOG(LogS47Nature, Warning, TEXT("S47: nature: s47.nature.Set item '%s' left out: not Name=value"), *Whole);
				continue;
			}
			TArray<FString> Parts;
			Rest.ReplaceInline(TEXT("/"), TEXT(","));   // (r/g/b as well: -ExecCmds splits its commands at commas)
			Rest.ParseIntoArray(Parts, TEXT(","), true);
			if (Parts.Num() != 1 && Parts.Num() != 3)
			{
				UE_LOG(LogS47Nature, Warning, TEXT("S47: nature: s47.nature.Set item '%s' left out: %d values (1 or 3)"), *Whole, Parts.Num());
				continue;
			}
			float F[3] = { 0, 0, 0 };
			bool bNumbers = true;
			for (int32 I = 0; I < Parts.Num(); ++I) bNumbers &= Number(Parts[I].TrimStartAndEnd(), F[I]);
			if (!bNumbers)
			{
				UE_LOG(LogS47Nature, Warning, TEXT("S47: nature: s47.nature.Set item '%s' left out: not a number"), *Whole);
				continue;
			}
			if (Parts.Num() == 3) { V.bVector = true; V.V = FLinearColor(F[0], F[1], F[2], 1.f); }
			else V.V = FLinearColor(F[0], 0.f, 0.f, 0.f);
			const FName Key(*(Name.TrimStartAndEnd() + (V.Target == 1 ? TEXT("@R") : V.Target == 2 ? TEXT("@M") : TEXT(""))));
			P.Values.Add(Key, V);
		}
		// what Tone writes on each MID: the shared entries, the target's own over them, less what is not a material parameter
		for (int32 T = 0; T < 2; ++T)
		{
			const TCHAR* Suffix = T == 0 ? TEXT("@R") : TEXT("@M");
			TMap<FName, FValue> Mine;
			for (const auto& Pair : P.Values) if (!Pair.Key.ToString().Contains(TEXT("@"))) Mine.Add(Pair.Key, Pair.Value);
			for (const auto& Pair : P.Values)
			{
				const FString Key = Pair.Key.ToString();
				if (Key.EndsWith(Suffix)) Mine.Add(FName(*Key.LeftChop(2)), Pair.Value);
			}
			P.Toned[T].Reset();
			P.Owned[T].Reset();
			for (const auto& Pair : Mine)
			{
				const FString Key = Pair.Key.ToString();
				if (Key.StartsWith(TEXT("Plain")) || Key.StartsWith(TEXT("Yard")) || Key.StartsWith(TEXT("Station")) || Key.StartsWith(TEXT("Bush")) || Key.StartsWith(TEXT("Saro")) || Key.StartsWith(TEXT("HazeGain")) || Key.StartsWith(TEXT("HazeDusk")) || Key.StartsWith(TEXT("HazeNight")) || Key.StartsWith(TEXT("HazeTint")) || Key.StartsWith(TEXT("FillK")) || Key.StartsWith(TEXT("FillFogK")) || Key.StartsWith(TEXT("FillDayE")) || Key.StartsWith(TEXT("FillNightE")) || Key.StartsWith(TEXT("Day")) || Key.StartsWith(TEXT("Dusk")) || Key.StartsWith(TEXT("Cholla"))) continue;
				// (round 12: these by the sun's light, in Tone, not as they stand)
				if (Key == TEXT("NTalusK") || Key == TEXT("NTalusTop") || Key == TEXT("NTalusTint")) { P.Owned[T].Add(Pair.Key); continue; }
				P.Toned[T].Emplace(Pair.Key, Pair.Value);
				P.Owned[T].Add(Pair.Key);
			}
			// (round 12: Day<Name>, the target's own over the shared, lerped to by the sun's light in Tone: e.g. DayNSoilTint)
			P.DayToned[T].Reset();
			for (const TPair<FName, FValue>& Pair : P.Toned[T])
			{
				const FString DayName = TEXT("Day") + Pair.Key.ToString();
				const FValue* D = P.Values.Find(FName(*(DayName + Suffix)));
				if (!D) D = P.Values.Find(FName(*DayName));
				P.DayToned[T].Add(D && D->bVector == Pair.Value.bVector ? TOptional<FValue>(*D) : TOptional<FValue>());
			}
			// (round 21: Dusk<Name> the same way, by the dusk's share: e.g. DuskNLitSat)
			P.DuskToned[T].Reset();
			for (const TPair<FName, FValue>& Pair : P.Toned[T])
			{
				const FString DuskName = TEXT("Dusk") + Pair.Key.ToString();
				const FValue* D = P.Values.Find(FName(*(DuskName + Suffix)));
				if (!D) D = P.Values.Find(FName(*DuskName));
				P.DuskToned[T].Add(D && D->bVector == Pair.Value.bVector ? TOptional<FValue>(*D) : TOptional<FValue>());
			}
			for (const TCHAR* Own : { TEXT("NSunL"), TEXT("NSunW"), TEXT("NHazeLight"), TEXT("NFill"), TEXT("NSunLift") }) P.Owned[T].Add(FName(Own));
		}
		const auto Vec = [&P](const TCHAR* Name, const FLinearColor& Or) { const FValue* V = P.Values.Find(FName(Name)); return V && V->bVector ? V->V : Or; };
		const auto Sca = [&P](const TCHAR* Name, float Or) { const FValue* V = P.Values.Find(FName(Name)); return V ? V->V.R : Or; };
		P.PlainGain = Vec(TEXT("PlainGain"), FLinearColor::White);
		P.PlainCrust = Vec(TEXT("PlainCrust"), FLinearColor::White);
		P.YardGain = Vec(TEXT("YardGain"), FLinearColor::White);
		P.StationGain = Vec(TEXT("StationGain"), FLinearColor::White);
		P.YardDusk = Sca(TEXT("YardDusk"), 0.f);
		P.BushTint = Vec(TEXT("BushTint"), FLinearColor::White);
		P.PlainDusk = Sca(TEXT("PlainDusk"), 0.f);
		P.PlainDuskTint = Vec(TEXT("PlainDuskTint"), FLinearColor::White);
		P.SaroOchre = Sca(TEXT("SaroOchre"), 1.f);
		P.SaroTint = Vec(TEXT("SaroTint"), FLinearColor::White);
		P.SaroSoft = Sca(TEXT("SaroSoft"), 1.f);
		P.SaroDustK = Sca(TEXT("SaroDustK"), 1.f);
		P.SaroDustOp = Sca(TEXT("SaroDustOp"), 1.f);
		P.ChollaTint = Vec(TEXT("ChollaTint"), FLinearColor::White);
		UE_LOG(LogS47Nature, Display, TEXT("S47: nature: %d values (s47.nature.Set '%s')"), P.Values.Num(), *Raw);
		return P;
	}
	float Scalar(const FParsed& P, const TCHAR* Name, float Or)
	{
		const FValue* V = P.Values.Find(FName(Name));
		return V ? V->V.R : Or;
	}
	FLinearColor Vector(const FParsed& P, const TCHAR* Name, const FLinearColor& Or)
	{
		const FValue* V = P.Values.Find(FName(Name));
		return V && V->bVector ? V->V : Or;
	}
	// (written only when it differs: an unchanged MID sends nothing to the render thread)
	void SetS(UMaterialInstanceDynamic* To, FName Name, float V)
	{
		float Was = 0;
		if (!To->GetScalarParameterValue(Name, Was) || FMath::Abs(Was - V) > 1e-5f) To->SetScalarParameterValue(Name, V);
	}
	void SetV(UMaterialInstanceDynamic* To, FName Name, const FLinearColor& V)
	{
		FLinearColor Was;
		if (!To->GetVectorParameterValue(Name, Was) || !Was.Equals(V, 1e-5f)) To->SetVectorParameterValue(Name, V);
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

	// Whatever the source has set (tint, haze, gravel: everyone who tones the range's or the mesas' own MID), on ours as well; not what
	// Tone writes there (HazeMost and the palette), which would otherwise flip between the two every time.
	void Copy(UMaterialInstanceDynamic* From, UMaterialInstanceDynamic* To, const TSet<FName>& Owned)
	{
		if (!From || !To) return;
		for (const FScalarParameterValue& P : From->ScalarParameterValues)
		{
			if (Owned.Contains(P.ParameterInfo.Name)) continue;
			float Was = 0;
			if (!To->GetScalarParameterValue(P.ParameterInfo, Was) || FMath::Abs(Was - P.ParameterValue) > 1e-5f) To->SetScalarParameterValueByInfo(P.ParameterInfo, P.ParameterValue);
		}
		for (const FVectorParameterValue& P : From->VectorParameterValues)
		{
			if (Owned.Contains(P.ParameterInfo.Name)) continue;
			FLinearColor Was;
			if (!To->GetVectorParameterValue(P.ParameterInfo, Was) || !Was.Equals(P.ParameterValue, 1e-5f)) To->SetVectorParameterValueByInfo(P.ParameterInfo, P.ParameterValue);
		}
	}

	// The light that lights the land now: the strongest directional light in this world (the sun, the dusk's blue, a moon), and the
	// air's own light, from all of them, for the haze.
	void Light(UWorld* World, FState& S)
	{
		// the lights and fogs are looked for over every object only now and then; between, the ones found are read
		const double Now = FPlatformTime::Seconds();
		bool bScan = S.LightWorld.Get() != World || Now >= S.NextScan;
		for (const auto& Weak : S.Suns) bScan |= !Weak.IsValid();
		for (const auto& Weak : S.Fogs) bScan |= !Weak.IsValid();
		if (bScan)
		{
			S.LightWorld = World;
			S.NextScan = Now + 5;
			S.Suns.Reset();
			S.Fogs.Reset();
			for (TObjectIterator<UDirectionalLightComponent> It; It; ++It) if (It->GetWorld() == World) S.Suns.Add(*It);
			for (TObjectIterator<UExponentialHeightFogComponent> It; It; ++It) if (It->GetWorld() == World) S.Fogs.Add(*It);
		}
		const UDirectionalLightComponent* Best = nullptr;
		float BestE = 0;
		FLinearColor Air = FLinearColor::Black;
		for (const auto& Weak : S.Suns)
		{
			const UDirectionalLightComponent* D = Weak.Get();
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
		for (const auto& Weak : S.Fogs)
		{
			const UExponentialHeightFogComponent* F = Weak.Get();
			if (!F || F->GetWorld() != World || !F->IsRegistered() || !F->IsVisible() || F->FogDensity <= Most) continue;
			Most = F->FogDensity;
			S.FogLight = F->FogInscatteringLuminance;
		}
		if (Now >= S.NextLog)
		{
			S.NextLog = Now + 20;
			UE_LOG(LogS47Nature, Display, TEXT("S47: nature light: sun %.2f %.2f %.2f E %.3f, lights %.3f %.3f %.3f, fog %.4f %.4f %.4f"), S.SunW.X, S.SunW.Y, S.SunW.Z, S.SunE,
				S.Air.R, S.Air.G, S.Air.B, S.FogLight.R, S.FogLight.G, S.FogLight.B);
		}
	}

	void Tone(const FState& S, const FParsed& P, UMaterialInstanceDynamic* To, int32 Target, const UStaticMeshComponent* Frame)
	{
		if (!To) return;
		// round 12: by day (the sun's E over 1, full at 4: as SaroOchre) a value with a Day<Name> goes to that; at dusk and night it is its own
		const float DayK = FMath::RoundToFloat(FMath::Clamp((S.SunE - 1.f) / 3.f, 0.f, 1.f) * 20.f) / 20.f;
		const int32 Ti = Target == 1 ? 0 : 1;
		// the dusk's share: the sun's light under DuskE (lux of the strongest light), and not yet the night's moon under NightE
		const float DayE = Scalar(P, TEXT("FillDayE"), 4.f), NightE = Scalar(P, TEXT("FillNightE"), .1f);
		const float Dusk = FMath::Clamp((DayE - S.SunE) / FMath::Max(DayE * .75f, .01f), 0.f, 1.f) * FMath::Clamp((S.SunE - NightE) / FMath::Max(NightE * 4.f, .01f), 0.f, 1.f);
		// (round 21: a Dusk<Name> by that share, rounded as DayK so the MID is not written every frame of the fade)
		const float DuskK = FMath::RoundToFloat(Dusk * 20.f) / 20.f;
		for (int32 I = 0; I < P.Toned[Ti].Num(); ++I)
		{
			const TPair<FName, FValue>& Pair = P.Toned[Ti][I];
			const TOptional<FValue>& Day = P.DayToned[Ti][I];
			const TOptional<FValue>& DuskV = P.DuskToned[Ti][I];
			const FLinearColor Base = DuskV.IsSet() ? FMath::Lerp(Pair.Value.V, DuskV->V, DuskK) : Pair.Value.V;
			const FLinearColor V = Day.IsSet() ? FMath::Lerp(Base, Day->V, DayK) : Base;
			if (Pair.Value.bVector) SetV(To, Pair.Key, V);
			else SetS(To, Pair.Key, V.R);
		}
		// the sun in the mesh's own axes (X is the map's u, Y its v, Z up) and in the world's
		const FVector SunL = Frame ? Frame->GetComponentTransform().InverseTransformVectorNoScale(S.SunW).GetSafeNormal() : FVector::UpVector;
		SetV(To, TEXT("NSunL"), FLinearColor(float(SunL.X), float(SunL.Y), float(SunL.Z), 0.f));
		SetV(To, TEXT("NSunW"), FLinearColor(float(S.SunW.X), float(S.SunW.Y), float(S.SunW.Z), 0.f));
		// the air's light: the fog's own inscattering (as the engine adds it over the plain), toned toward the far ranges' blue-violet
		const FLinearColor Tint = Vector(P, TEXT("HazeTint"), FLinearColor(1.f, 1.f, 1.f));
		const float Gain = Scalar(P, TEXT("HazeGain"), 1.f);
		// (round 5: at dusk the far ranges stand in the afterglow's air, lighter than the land: HazeDusk more of it then)
		// (round 9: at night, under the moon, the fog's inscattering stays near its dusk level and the far ranges stood in a blue glow over
		// the old look's black silhouettes at 21:00: only HazeNight of it once the strongest light is under NightE)
		const float Lit = FMath::Clamp((S.SunE - NightE) / FMath::Max(NightE * 2.f, .01f), 0.f, 1.f);
		const FLinearColor Air = S.FogLight * Tint * Gain * (1.f + Scalar(P, TEXT("HazeDusk"), 0.f) * Dusk) * FMath::Lerp(Scalar(P, TEXT("HazeNight"), 1.f), 1.f, Lit);
		SetV(To, TEXT("NHazeLight"), FLinearColor(Air.R, Air.G, Air.B, 0.f));
		// and the sky's fill on the land itself: a share of the same light, white, on the land's own colour
		const float FillK = Scalar(P, Target == 1 ? TEXT("FillK@R") : TEXT("FillK@M"), Scalar(P, TEXT("FillK"), .1f));
		// (and a share of the air's own light: at dusk the sun is gone and the sky is what lights the land)
		const float FillFogK = Scalar(P, Target == 1 ? TEXT("FillFogK@R") : TEXT("FillFogK@M"), Scalar(P, TEXT("FillFogK"), 0.f));
		const FLinearColor Fill = S.Air * (FillK / UE_PI) + S.FogLight * (FillFogK * Dusk);
		SetV(To, TEXT("NFill"), FLinearColor(Fill.R, Fill.G, Fill.B, 0.f));
		// round 12: by day the talus wider and plainer and the sunlit side lifted; at dusk and night as round 11 (round 10's wide apron read pale
		// lavender in the afterglow)
		const FString Own = Target == 1 ? TEXT("@R") : TEXT("@M");
		const auto TS = [&P, &Own](const TCHAR* Name, float Or) { return Scalar(P, *(FString(Name) + Own), Scalar(P, Name, Or)); };
		const auto TV = [&P, &Own](const TCHAR* Name, const FLinearColor& Or) { return Vector(P, *(FString(Name) + Own), Vector(P, Name, Or)); };
		SetS(To, TEXT("NTalusK"), FMath::Lerp(TS(TEXT("NTalusK"), .85f), TS(TEXT("DayTalusK"), .85f), DayK));
		SetS(To, TEXT("NTalusTop"), FMath::Lerp(TS(TEXT("NTalusTop"), 45.f), TS(TEXT("DayTalusTop"), 45.f), DayK));
		const FLinearColor Tal = FMath::Lerp(TV(TEXT("NTalusTint"), FLinearColor(.9f, .8f, .68f)), TV(TEXT("DayTalusTint"), FLinearColor(.9f, .8f, .68f)), DayK);
		SetV(To, TEXT("NTalusTint"), FLinearColor(Tal.R, Tal.G, Tal.B, 1.f));
		// (round 21: and at dusk its own, DuskSunLift: the lit face less red, so the hills do not glow over the sky)
		const FLinearColor DuskLift = FMath::Lerp(FLinearColor::White, TV(TEXT("DuskSunLift"), FLinearColor::White), DuskK);
		const FLinearColor Lift = FMath::Lerp(DuskLift, TV(TEXT("DaySunLift"), FLinearColor::White), DayK);
		SetV(To, TEXT("NSunLift"), FLinearColor(Lift.R, Lift.G, Lift.B, 1.f));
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
	// (the light is read while on, with or without the range: SaroOchre goes by the sun's E at SARO either way)
	const double Now = FPlatformTime::Seconds();
	const bool bLight = On() && Now >= S.Next;
	if (bLight) { S.Next = Now + .25; L::Light(W->GetWorld(), S); }
	// the sharpened range's mesh in place of the old one while on (same frame, UVs and foot), the old one back when off
	if (Range && Range->Mobility != EComponentMobility::Static)
	{
		UStaticMesh* Have = Range->GetStaticMesh();
		if (S.bOnRange && S.Mesh && Have != S.Mesh.Get()) { S.OldMesh.Reset(Have); Range->SetStaticMesh(S.Mesh.Get()); }
		else if (!S.bOnRange && S.OldMesh && Have == S.Mesh.Get()) Range->SetStaticMesh(S.OldMesh.Get());
	}
	if (!bWant || !bLight) return;
	const L::FParsed& P = L::Parse();
	L::Copy(RangeMid, S.Range.Get(), P.Owned[0]);
	L::Copy(MesaOwn ? MesaOwn : RangeMid, S.Mesa.Get(), P.Owned[1]);
	L::Tone(S, P, S.Range.Get(), 1, Range);
	L::Tone(S, P, S.Mesa.Get(), 2, Range);   // (the mesas stand in the range's frame, with its transform)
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

UMaterialInterface* S47Nature::MesaMaterial(const AS47Web* W)
{
	const S47NatureLocal::FState& S = S47NatureLocal::State();
	return W && S.World.Get() == W && S.bOnRange && On() ? S.Mesa.Get() : nullptr;
}

UMaterialInstanceDynamic* S47Nature::AirSource()
{
	const S47NatureLocal::FState& S = S47NatureLocal::State();
	return S.bOnRange && On() ? S.Range.Get() : nullptr;
}

FLinearColor S47Nature::GroundGain(float Day)
{
	if (!On()) return FLinearColor::White;
	const S47NatureLocal::FParsed& P = S47NatureLocal::Parse();
	// dusk: the plain dimmed most half way between day and night (Day .5), as the sky goes, not the night's own level
	const float Dusk = P.PlainDusk * 4.f * Day * (1.f - Day);
	// (negative: the dusk's ground lifted, as the sky still lights it; round 9: the lift in the afterglow's warm, PlainDuskTint, so a lifted
	// plain under the violet sky reads as warm earth and not as snow)
	const float D = FMath::Clamp(Dusk, -2.f, .9f);
	const FLinearColor Lift = D < 0.f ? FLinearColor::White + P.PlainDuskTint * -D : FLinearColor::White * (1.f - D);
	return FMath::Lerp(FLinearColor::White, P.PlainGain, Day) * Lift;
}

FLinearColor S47Nature::YardGain(float Day)
{
	if (!On()) return FLinearColor::White;
	const S47NatureLocal::FParsed& P = S47NatureLocal::Parse();
	// (round 21: at dusk the yard's sand less of the plain's dusk lift, YardDusk at the most half way: lifted, the bare corridor read as pale
	// frost patches between the yard's darker ochre decals)
	const float Dusk = FMath::Clamp(P.YardDusk * 4.f * Day * (1.f - Day), 0.f, .9f);
	return FMath::Lerp(FLinearColor::White, P.YardGain, Day) * (1.f - Dusk);
}

FLinearColor S47Nature::StationGain(float Day)
{
	if (!On()) return FLinearColor::White;
	return FMath::Lerp(FLinearColor::White, S47NatureLocal::Parse().StationGain, Day);
}

FLinearColor S47Nature::CrustGain(float Day)
{
	if (!On()) return FLinearColor::White;
	return FMath::Lerp(FLinearColor::White, S47NatureLocal::Parse().PlainCrust, Day);
}

float S47Nature::SaroOchre()
{
	namespace L = S47NatureLocal;
	if (!On()) return 1.f;
	const L::FParsed& P = L::Parse();
	// by day only (round 6): at dusk the decals' own warm ochre is what keeps the yard sand and not grey (sun E: day about 11, 18:50 under 1)
	const float Sun = FMath::Clamp((L::State().SunE - 1.f) / 3.f, 0.f, 1.f);
	return FMath::Lerp(1.f, FMath::Clamp(P.SaroOchre, .1f, 3.f), FMath::RoundToFloat(Sun * 20.f) / 20.f);
}

FLinearColor S47Nature::SaroTint()
{
	namespace L = S47NatureLocal;
	if (!On()) return FLinearColor::White;
	// by day only, as SaroOchre: at dusk the decals' own warm ochre keeps the yard sand and not grey (round 6)
	const float Sun = FMath::Clamp((L::State().SunE - 1.f) / 3.f, 0.f, 1.f);
	return FMath::Lerp(FLinearColor::White, L::Parse().SaroTint, FMath::RoundToFloat(Sun * 20.f) / 20.f);
}

FLinearColor S47Nature::SaroDustTint()
{
	return FMath::Lerp(FLinearColor::White, SaroTint(), On() ? FMath::Clamp(S47NatureLocal::Parse().SaroDustK, 0.f, 1.f) : 0.f);
}

float S47Nature::SaroDustOpacity()
{
	namespace L = S47NatureLocal;
	if (!On()) return 1.f;
	const float Sun = FMath::Clamp((L::State().SunE - 1.f) / 3.f, 0.f, 1.f);
	// (round 32: at dusk and night SaroDustDusk, 1 in the old values: the pale dust under the violet sky read as a frosty rim round the lots)
	return FMath::Lerp(FMath::Clamp(Scalar(L::Parse(), TEXT("SaroDustDusk"), 1.f), 0.f, 1.f), FMath::Clamp(L::Parse().SaroDustOp, 0.f, 1.f), FMath::RoundToFloat(Sun * 20.f) / 20.f);
}

float S47Nature::SaroYard(const TCHAR* Name, float Off)
{
	return On() ? S47NatureLocal::Scalar(S47NatureLocal::Parse(), Name, Off) : Off;
}

float S47Nature::SaroSoft()
{
	return On() ? FMath::Clamp(S47NatureLocal::Parse().SaroSoft, .2f, 8.f) : 1.f;
}
FVector S47Nature::BushTint()
{
	if (!On()) return FVector::OneVector;
	const FLinearColor C = S47NatureLocal::Parse().BushTint;
	return FVector(C.R, C.G, C.B);
}

UTexture* S47Nature::CreosoteMap()
{
	// (looked for once: not imported is a null for good, the creosote's own atlas)
	static TStrongObjectPtr<UTexture> Tex;
	static bool bTried = false;
	if (!On()) return nullptr;
	if (!bTried)
	{
		bTried = true;
		// (let go before the engine shuts down: a strong pointer in a static outlives the object system)
		FCoreDelegates::OnEnginePreExit.AddLambda([]() { Tex.Reset(); });
		if (FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(FString(S47NatureLocal::CreosotePath))))
			Tex.Reset(LoadObject<UTexture>(nullptr, S47NatureLocal::CreosotePath, nullptr, LOAD_NoWarn | LOAD_Quiet));
		UE_LOG(LogS47Nature, Display, TEXT("S47: nature: creosote's dusty atlas %s"), Tex ? TEXT("loaded") : TEXT("not imported"));
	}
	return Tex.Get();
}

FVector S47Nature::ChollaTint()
{
	if (!On()) return FVector::OneVector;
	const FLinearColor C = S47NatureLocal::Parse().ChollaTint;
	return FVector(C.R, C.G, C.B);
}

uint32 S47Nature::BushStamp()
{
	const FVector B = BushTint(), Ch = ChollaTint();
	return HashCombine(HashCombine(GetTypeHash(B.X), HashCombine(GetTypeHash(B.Y), GetTypeHash(B.Z))), HashCombine(GetTypeHash(Ch.X), HashCombine(GetTypeHash(Ch.Y), GetTypeHash(Ch.Z))));
}

uint32 S47Nature::GroundStamp()
{
	// (never 0: the callers start from 0)
	return S47NatureLocal::Parse().Stamp * 2u + (On() ? 1u : 0u);
}

void S47Nature::Report(const AS47Web*, TArray<FString>& Lines)
{
	const S47NatureLocal::FState& S = S47NatureLocal::State();
	Lines.Add(FString::Printf(TEXT("nature: %s, range %s, mesas %s, sun %.2f %.2f %.2f (E %.2f) (s47.look.Nature %d)"), *S.Note, S.bOnRange ? TEXT("on") : TEXT("off"),
		S.bOnMesa ? TEXT("on") : TEXT("off"), S.SunW.X, S.SunW.Y, S.SunW.Z, S.SunE, S47NatureLocal::CvNature.GetValueOnGameThread()));
}

#if WITH_EDITOR
namespace S47PieCleanup
{
void ReleaseNature(AS47Web* Web)
{
 auto& State = S47NatureLocal::State();
 if (State.World.Get(true) == Web) State = S47NatureLocal::FState();
}
}
#endif
