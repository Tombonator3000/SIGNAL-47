#include "S47Atmos.h"
#include "HAL/IConsoleManager.h"

namespace
{
	constexpr float DefaultStartCm = 1000.f;
	TAutoConsoleVariable<int32> CvStartOwner(TEXT("s47.fog.StartOwner"), 1,
		TEXT("Use one owner for the global local-fog start distance. 0 uses the old independent writers for visual comparisons."));

	struct FClaimKey
	{
		FName Source;
		const void* Instance;

		bool operator==(const FClaimKey& Other) const { return Source == Other.Source && Instance == Other.Instance; }
		friend uint32 GetTypeHash(const FClaimKey& Key) { return HashCombine(GetTypeHash(Key.Source), PointerHash(Key.Instance)); }
	};

	TMap<FClaimKey, float> Claims;
	TOptional<float> Applied;
	float Baseline = DefaultStartCm;
	bool bRestoreGameOverride = false;
	const FName OwnerTag(TEXT("S47FogStart"));

	IConsoleVariable* StartCVar()
	{
		static IConsoleVariable* const Variable = IConsoleManager::Get().FindConsoleVariable(TEXT("r.LocalFogVolume.GlobalStartDistance"));
		return Variable;
	}

	void Restore()
	{
		if (!Applied.IsSet()) return;
		if (IConsoleVariable* Start = StartCVar())
		{
			const bool bStillOurs = (Start->GetFlags() & ECVF_SetByMask) == ECVF_SetByGameOverride
				&& FMath::IsNearlyEqual(Start->GetFloat(), Applied.GetValue());
			Start->Unset(ECVF_SetByGameOverride, OwnerTag);
			if (bStillOurs && bRestoreGameOverride) Start->Set(Baseline, ECVF_SetByGameOverride);
		}
		Applied.Reset();
	}
}

bool S47Atmos::StartOwnerOn()
{
	if (CvStartOwner.GetValueOnGameThread() != 0) return true;
	ResetStart();
	return false;
}

void S47Atmos::ClaimStart(const TCHAR* Key, float Cm, const void* Instance)
{
	const FClaimKey Claim{FName(Key), Instance};
	if (FMath::IsFinite(Cm) && Cm >= 0.f) Claims.Add(Claim, Cm);
	else Claims.Remove(Claim);
}

void S47Atmos::ReleaseStart(const TCHAR* Key, const void* Instance)
{
	Claims.Remove({FName(Key), Instance});
}

float S47Atmos::StartFromClaims(const TArray<float>& Distances)
{
	float Start = DefaultStartCm;
	for (const float Cm : Distances)
		if (FMath::IsFinite(Cm) && Cm >= 0.f) Start = FMath::Min(Start, Cm);
	return Start;
}

void S47Atmos::StepStart()
{
	if (!StartOwnerOn()) return;
	IConsoleVariable* Start = StartCVar();
	if (!Start) return;
	if (Claims.IsEmpty())
	{
		Restore();
		return;
	}

	const auto Priority = EConsoleVariableFlags(Start->GetFlags() & ECVF_SetByMask);
	if (Priority > ECVF_SetByGameOverride) return;
	if (!Applied.IsSet())
	{
		Baseline = Start->GetFloat();
		bRestoreGameOverride = Priority == ECVF_SetByGameOverride;
	}
	float Want = Baseline;
	for (const auto& Claim : Claims)
		Want = FMath::Min(Want, Claim.Value);
	if (FMath::IsNearlyEqual(Want, Baseline))
	{
		Restore();
		return;
	}
	if (!Applied.IsSet() || !FMath::IsNearlyEqual(Start->GetFloat(), Want))
	{
		Start->Set(Want, ECVF_SetByGameOverride, OwnerTag);
		Applied = Want;
	}
}

void S47Atmos::ResetStart()
{
	Claims.Reset();
	Restore();
}
