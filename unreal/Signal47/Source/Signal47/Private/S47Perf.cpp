#include "S47Perf.h"

#include "HAL/IConsoleManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47Perf, Log, All);

namespace
{
	// One engine variable a cut sets: its value with the cut on, for the tier (Shadows / IndirectLighting / Fog read from the settings).
	// bTier: the tier sets this variable itself in ApplyGraphicsSettings (a cut turned off is then undone by the tier, not given back here).
	struct FSet { const TCHAR* Name; TFunction<float(const FS47GraphicsSettings&)> Value; bool bTier = false; };
	struct FCut
	{
		const TCHAR* Name;          // s47.perf.<Name>
		const TCHAR* Help;
		TFunction<bool(const FS47GraphicsSettings&)> Applies; // the tiers the cut is for
		TArray<FSet> Sets;
	};

	TFunction<void()> GReapply;
	bool GApplying = false;
	// Engine values as they were before a cut first set them (for the ones the tier does not set itself).
	TMap<FString, FString> GOriginal;

	// GPU-FPS-20261126 cuts. Measured ms are in ~/scratch-bm/gpu-fps-20261126/REPORT.md.
	const TArray<FCut>& Cuts()
	{
		static const TArray<FCut> List = {
			// Nanite tessellation (r.Nanite.Tessellation=1 in DefaultEngine.ini) dices displaced surfaces to 2-pixel micropolygons.
			// MEASURED on 0.9.214, High at 2560x1440 (60 % render scale), night: NaniteVisBuffer 0.6-1.9 ms less and GPU 0.5-1.9 ms less
			// in every view (street north 30.4 -> 28.6 ms, cab 36.5 -> 34.9, yard 22.2 -> 20.9); pictures at full size the same within the
			// run-to-run noise (pairs in ~/scratch-bm/gpu-fps-20261126/pairs/dice4). Only below 100 % render scale (the measured case):
			// there 4 internal pixels are still under 7 output pixels; Ultra (100 %) is not measured with it and keeps 2.
			{ TEXT("NaniteDice"), TEXT("GPU-FPS-20261126: 1 = Nanite tessellation dices to 4 internal pixels (r.Nanite.DicingRate 4) below 100 % render scale; 0 = 2 as before (default 1, Tom 26 Nov)"),
				[](const FS47GraphicsSettings& G) { return G.RenderScale < 100; },
				{ { TEXT("r.Nanite.DicingRate"), [](const FS47GraphicsSettings&) { return 4.f; } } } },
			// GPU-FPS-20261126 follow-up (~/scratch-bm/gpu-fps-20261126/mirror-lite): the VSM shadow depths are ~80 shadow maps a frame at SARO
			// (25-32 lights with virtual shadow maps: the moon's clipmap and the shadowed lamps, 6 faces each) with only ~14 pages to draw:
			// the cost is culling, and the second (HZB) occlusion pass costs more than it saves. MEASURED in editor -game, High 2560x1440 60 %,
			// 02:15, static views: ShadowDepths -0.95 ms (control), -0.83 (yard), -1.31 (street north); GPU -0.9..-1.6 ms; pictures the same
			// within run-to-run noise (pairs-hzb0). NOT measured while driving (many fresh pages a frame, where HZB culling pays most).
			{ TEXT("ShadowNoHZB"), TEXT("GPU-FPS-20261126: 1 = no HZB occlusion pass for Nanite virtual shadow maps (r.Shadow.Virtual.UseHZB 0); 0 = 1 as before (default 1, Tom 26 Nov)"),
				[](const FS47GraphicsSettings& G) { return G.Shadows > 0; },
				{ { TEXT("r.Shadow.Virtual.UseHZB"), [](const FS47GraphicsSettings&) { return 0.f; } } } },
		};
		return List;
	}

	TArray<TUniquePtr<FAutoConsoleVariable>>& Vars()
	{
		static TArray<TUniquePtr<FAutoConsoleVariable>> V;
		if (V.IsEmpty())
			for (const FCut& C : Cuts())
			{
				V.Add(MakeUnique<FAutoConsoleVariable>(*FString::Printf(TEXT("s47.perf.%s"), C.Name), 1, C.Help, ECVF_Default));
				(*V.Last())->OnChangedDelegate().AddLambda([](IConsoleVariable*)
				{
					if (!GApplying && GReapply) GReapply();
				});
			}
		return V;
	}
	// The variables exist from module start, so -dpcvars and the console find them.
	struct FRegister { FRegister() { Vars(); } } GRegister;

	IConsoleVariable* FindEngine(const TCHAR* Name)
	{
		static TMap<FString, IConsoleVariable*> Cache;
		const FString Key(Name);
		if (IConsoleVariable** Found = Cache.Find(Key)) return *Found;
		IConsoleVariable* Var = IConsoleManager::Get().FindConsoleVariable(Name);
		if (Var) Cache.Add(Key, Var);
		return Var;
	}

	void SetEngine(const TCHAR* Name, float Value)
	{
		IConsoleVariable* V = FindEngine(Name);
		if (!V) { UE_LOG(LogS47Perf, Warning, TEXT("S47: perf: engine variable missing: %s"), Name); return; }
		
		if (V->GetFloat() != Value || (V->GetFlags() & ECVF_SetByMask) < ECVF_SetByGameOverride)
			V->Set(*FString::SanitizeFloat(Value), ECVF_SetByGameOverride);
	}
}

void S47Perf::SetReapply(TFunction<void()> Reapply) { GReapply = MoveTemp(Reapply); }

FString S47Perf::Apply(const FS47GraphicsSettings& G)
{
	TGuardValue<bool> Guard(GApplying, true);
	const TArray<FCut>& List = Cuts();
	TArray<TUniquePtr<FAutoConsoleVariable>>& V = Vars();
	TSet<FString> Touched;
	FString Text;
	for (int32 I = 0; I < List.Num(); ++I)
	{
		const FCut& C = List[I];
		const bool On = (*V[I])->GetInt() != 0 && C.Applies(G);
		if (!On) continue;
		for (const FSet& S : C.Sets) { const float X = S.Value(G); if (!S.bTier && !GOriginal.Contains(S.Name)) if (IConsoleVariable* E = FindEngine(S.Name)) GOriginal.Add(S.Name, E->GetString()); SetEngine(S.Name, X); Touched.Add(S.Name); Text += FString::Printf(TEXT(" %s=%g"), S.Name, X); }
	}
	// A cut turned off: give back what the tier does not set itself (ApplyGraphicsSettings has already set its own just before this).
	for (auto It = GOriginal.CreateIterator(); It; ++It)
	{
		if (Touched.Contains(It.Key())) continue;
		if (IConsoleVariable* E = FindEngine(*It.Key()))
			if (E->GetString() != It.Value()) E->Set(*It.Value(), ECVF_SetByGameOverride);
	}
	if (!Text.IsEmpty()) UE_LOG(LogS47Perf, Display, TEXT("S47: perf cuts on:%s"), *Text);
	return Text;
}

bool S47Perf::SelfTest(TArray<FString>& Out)
{
	bool Ok = true;
	auto Check = [&](bool Pass, const FString& Name) { Ok &= Pass; Out.Add(FString(Pass ? TEXT("ok  perf: ") : TEXT("FAIL perf: ")) + Name); };
	for (const FCut& C : Cuts())
	{
		IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(*FString::Printf(TEXT("s47.perf.%s"), C.Name));
		Check(V && V->GetInt() == 1, FString::Printf(TEXT("s47.perf.%s exists and is 1 (on, Tom 26 Nov) by default"), C.Name));
		for (const FSet& S : C.Sets) Check(IConsoleManager::Get().FindConsoleVariable(S.Name) != nullptr, FString::Printf(TEXT("%s: engine variable %s exists"), C.Name, S.Name));
	}
	return Ok;
}
