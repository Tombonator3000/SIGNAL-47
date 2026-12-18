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
		const TCHAR* Name;          // burned-in cut id
		TFunction<bool(const FS47GraphicsSettings&)> Applies; // the tiers the cut is for
		TArray<FSet> Sets;
	};

	// Engine values as they were before a cut first set them (for the ones the tier does not set itself).
	TMap<FString, FString> GOriginal;

	// GPU-FPS-20261126 cuts (s47.perf.NaniteDice and s47.perf.ShadowNoHZB burned in at 1).
	const TArray<FCut>& Cuts()
	{
		static const TArray<FCut> List = {
			{ TEXT("NaniteDice"),
				[](const FS47GraphicsSettings& G) { return G.RenderScale < 100; },
				{ { TEXT("r.Nanite.DicingRate"), [](const FS47GraphicsSettings&) { return 4.f; } } } },
			{ TEXT("ShadowNoHZB"),
				[](const FS47GraphicsSettings& G) { return G.Shadows > 0; },
				{ { TEXT("r.Shadow.Virtual.UseHZB"), [](const FS47GraphicsSettings&) { return 0.f; } } } },
		};
		return List;
	}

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

void S47Perf::SetReapply(TFunction<void()>) {}

FString S47Perf::Apply(const FS47GraphicsSettings& G)
{
	const TArray<FCut>& List = Cuts();
	TSet<FString> Touched;
	FString Text;
	for (const FCut& C : List)
	{
		if (!C.Applies(G)) continue;
		for (const FSet& S : C.Sets) { const float X = S.Value(G); if (!S.bTier && !GOriginal.Contains(S.Name)) if (IConsoleVariable* E = FindEngine(S.Name)) GOriginal.Add(S.Name, E->GetString()); SetEngine(S.Name, X); Touched.Add(S.Name); Text += FString::Printf(TEXT(" %s=%g"), S.Name, X); }
	}
	// A cut turned off for this tier: give back what the tier does not set itself (ApplyGraphicsSettings has already set its own just before this).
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
		for (const FSet& S : C.Sets) Check(IConsoleManager::Get().FindConsoleVariable(S.Name) != nullptr, FString::Printf(TEXT("%s: engine variable %s exists"), C.Name, S.Name));
	}
	return Ok;
}
