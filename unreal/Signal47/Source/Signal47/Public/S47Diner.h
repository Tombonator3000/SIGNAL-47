#pragma once

#include "CoreMinimal.h"
#include "S47Obj.h"
#include "S47Neon.h"

class US47Main;
class UTexture;
class UMaterialInstanceDynamic;

// world/Diner.ts: the exported place, its people, proxies and changing light.
class SIGNAL47_API FS47Diner
{
public:
	explicit FS47Diner(US47Main* InM);
	FS47Obj Group, Interior;
	FS47Obj Obj(const FString& Id) const;
	FS47Obj Proxy(const FString& Id) const;
	bool bSignLit = true;
	double Dawn = 0;
	void SetSurfaceArt(UTexture* Booth, UTexture* Wall);
	void SetSignLit(bool bOn);
	void SetDawn(double K);
	void SetNear(double W);
	// Diner.ts shine/neon: copies of the driven headlights and sign lamps in another flood set.
	void Shine(int32 Src, const TArray<int32>& Slots, double K);
	void Neon(int32 Out, const TArray<int32>& Slots, double Reach, double K);
	void Update(double Dt, double T);
	// NEON-20261119: Freeform's step for the sign alone (its tubes, colour and halos; Story's Update does it there). bHere: in the
	// diner's or the road's area. With s47.neon 0 it does nothing but put the sign back once as Freeform had it.
	void NeonStep(double T, bool bHere);
	static bool SelfTest(TArray<FString>& Lines);
private:
	US47Main* M = nullptr;
	int32 Flood = -1;
	double Near = 1;
	struct FAuthoredGlow { TWeakObjectPtr<UMaterialInstanceDynamic> Mid; FLinearColor Base; int32 Kind = 0; };
	TArray<FAuthoredGlow> AuthoredGlows;
	// NEON-20261119: the sign's red and cyan halos (the flood pools 0 and 1 are their spill already) and their tubes' level now
	S47Neon::FSign NeonHalo[2];
	double NeonTube[2] = { 1, 1 };
	bool bNeonStepped = false;
	void DriveNeonHalos();
	void SignGlows(bool bNeon);
	void BindAuthoredLighting();
	void ApplyAuthoredLighting();
};
