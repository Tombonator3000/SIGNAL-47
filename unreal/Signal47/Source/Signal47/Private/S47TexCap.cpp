#include "S47TexCap.h"

#include "Containers/Ticker.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureDefines.h"
#include "HAL/IConsoleManager.h"
#include "Misc/DelayedAutoRegister.h"
#include "DeviceProfiles/DeviceProfile.h"
#include "DeviceProfiles/DeviceProfileManager.h"
#include "Engine/TextureLODSettings.h"
#include "UObject/UObjectGlobals.h"
#include "UObject/WeakObjectPtrTemplates.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47TexCap, Log, All);

// D203-20261124 (TOWN-MEASURE: 9 textures at 8192 in game, 6 of them town-side; the cash register alone 171 MB): 1 by default (4096 below Ultra)
static TAutoConsoleVariable<int32> CVarTex8kBias(TEXT("s47.perf.Tex8kBias"), 1,
	TEXT("D203: textures whose top mip is above 4096 (the 8192 imports by name: cash register BC/N/ORM, heavy truck base colour, smoke flipbook) hold back this many top mips below Ultra (1, default: 8192 -> 4096); Ultra and the sky keep their full size. 0: every texture at its full size, as before."),
	ECVF_Default);

namespace
{
	bool GUltra = false;
	// what each changed texture had before (put back when the cap is lifted)
	TMap<TWeakObjectPtr<UTexture2D>, int32>& Held() { static TMap<TWeakObjectPtr<UTexture2D>, int32> H; return H; }
	FTSTicker::FDelegateHandle GTicker;
	// D203: the textures imported at 8192 that are in Content (TOWN-MEASURE 24 Nov; the waitress's two went with the MetaHumans; the
	// sky T_S47_DaySky is a never-streamed Skybox and stays)
	TArrayView<const TCHAR* const> KnownPaths()
	{
		static const TCHAR* const P[] = {
			TEXT("/Game/Licensed/CosmosShop/CoffeeShop/Textures/T_CashRegister_BC.T_CashRegister_BC"),
			TEXT("/Game/Licensed/CosmosShop/CoffeeShop/Textures/T_CashRegister_N.T_CashRegister_N"),
			TEXT("/Game/Licensed/CosmosShop/CoffeeShop/Textures/T_CashRegister_ORM.T_CashRegister_ORM"),
			TEXT("/Game/Licensed/TripoFleet/heavy_truck/Materials/Textures/T_M_TripoFleet_heavy_truck_00_base_color.T_M_TripoFleet_heavy_truck_00_base_color"),
			TEXT("/Game/Rocket/Masters/VFX_MaterialTextures/T_NS1_Smoke_8x8.T_NS1_Smoke_8x8"),
		};
		return P;
	}
}

int32 S47TexCap::WantedHold(int32 Bias, int32 Width, int32 Height, int32 Group, bool bUltra, bool bStreamable)
{
	if (Bias <= 0 || bUltra || !bStreamable || Group == TEXTUREGROUP_Skybox) return 0;
	if (FMath::Max(Width, Height) <= 4096) return 0;
	// never below 4096 on the long side for these (a bias of 2 on an 8192 is 2048)
	const int32 Room = int32(FMath::FloorLog2(uint32(FMath::Max(Width, Height)))) - 12;
	return FMath::Clamp(Bias, 0, FMath::Max(Room, 0));
}

void S47TexCap::SetUltra(bool bUltra)
{
	if (GUltra == bUltra) return;
	GUltra = bUltra;
	ApplyNow();
}

int32 S47TexCap::ApplyNow()
{
	if (!IsInGameThread() || GIsEditor) return 0;
	const int32 Bias = CVarTex8kBias.GetValueOnGameThread();
	int32 Changed = 0;
	// the ones changed before: back, when they no longer should be held
	for (auto It = Held().CreateIterator(); It; ++It)
	{
		UTexture2D* T = It->Key.Get();
		if (!T) { It.RemoveCurrent(); continue; }
		if (WantedHold(Bias, T->GetSizeX(), T->GetSizeY(), T->LODGroup, GUltra, T->IsStreamable()) == 0)
		{
			T->NumCinematicMipLevels = It->Value; It.RemoveCurrent(); ++Changed;
		}
	}
	if (Bias > 0 && !GUltra)
	{
		// the known 8192 imports only (looked up by name when loaded; nothing loaded for it, no walk over every object)
		for (const TCHAR* Path : KnownPaths())
		{
			UTexture2D* T = FindObject<UTexture2D>(nullptr, Path);
			if (!T || !T->GetPlatformData()) continue;
			const int32 W = T->GetSizeX(), H = T->GetSizeY();
			const int32 Want = WantedHold(Bias, W, H, T->LODGroup, false, T->IsStreamable());
			const TWeakObjectPtr<UTexture2D> Key(T);
			const int32* Was = Held().Find(Key);
			const int32 Base = Was ? *Was : T->NumCinematicMipLevels;
			if (Want <= 0 || T->NumCinematicMipLevels == Base + Want) continue;
			if (!Was) Held().Add(Key, Base);
			T->NumCinematicMipLevels = Base + Want;
			++Changed;
			UE_LOG(LogS47TexCap, Display, TEXT("S47: texture cap: %s %dx%d held back %d mip%s (s47.perf.Tex8kBias)"), *T->GetPathName(), W, H, Want, Want == 1 ? TEXT("") : TEXT("s"));
		}
	}
	return Changed;
}

// every 3 s while the cap is on (or was): five lookups by name, for the textures loaded since
static FDelayedAutoRegisterHelper GS47TexCapStart(EDelayedRegisterRunPhase::EndOfEngineInit, []
{
	if (GIsEditor || GTicker.IsValid()) return;
	GTicker = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([](float) { if (CVarTex8kBias.GetValueOnGameThread() > 0 || Held().Num()) S47TexCap::ApplyNow(); return true; }), 3.f);
});

bool S47TexCap::SelfTest(TArray<FString>& Out)
{
	bool bOk = true;
	auto Check = [&](const TCHAR* Name, bool bPass) { Out.Add(FString::Printf(TEXT("%s texcap: %s"), bPass ? TEXT("ok  ") : TEXT("FAIL"), Name)); bOk &= bPass; };
	Check(TEXT("Tex8kBias 0: nothing held back (as before)"), WantedHold(0, 8192, 8192, TEXTUREGROUP_World, false, true) == 0);
	Check(TEXT("Tex8kBias 1: an 8192 texture streams at 4096 below Ultra (World, WorldNormalMap, Character)"),
		WantedHold(1, 8192, 8192, TEXTUREGROUP_World, false, true) == 1 && WantedHold(1, 8192, 8192, TEXTUREGROUP_WorldNormalMap, false, true) == 1
		&& WantedHold(1, 8192, 8192, TEXTUREGROUP_Character, false, true) == 1);
	Check(TEXT("Tex8kBias 1: Ultra keeps 8192"), WantedHold(1, 8192, 8192, TEXTUREGROUP_World, true, true) == 0);
	Check(TEXT("Tex8kBias 1: the sky (Skybox, 8192x4096, never streamed) is left alone"), WantedHold(1, 8192, 4096, TEXTUREGROUP_Skybox, false, false) == 0
		&& WantedHold(1, 8192, 4096, TEXTUREGROUP_Skybox, false, true) == 0);
	Check(TEXT("Tex8kBias 1: 4096 and smaller untouched; a non-streamed texture untouched"), WantedHold(1, 4096, 4096, TEXTUREGROUP_World, false, true) == 0
		&& WantedHold(1, 8192, 8192, TEXTUREGROUP_World, false, false) == 0);
	Check(TEXT("Tex8kBias 3: never below 4096 on the long side"), WantedHold(3, 8192, 8192, TEXTUREGROUP_World, false, true) == 1
		&& WantedHold(3, 16384, 16384, TEXTUREGROUP_World, false, true) == 2);
	// the route itself, against the engine: the bias the streamer reads (UTexture::GetCachedLODBias = CalculateLODBias(true)) counts
	// NumCinematicMipLevels in a cooked build too (UE 5.8.4 TextureLODSettings.cpp: added outside the !RequiresCookedData block), and
	// FStreamingRenderAsset::UpdateDynamicData takes it back off only for a texture forced resident with bUseCinematicMipLevels
	if (UDeviceProfile* Profile = UDeviceProfileManager::Get().GetActiveProfile())
		if (const UTextureLODSettings* LOD = Profile->GetTextureLODSettings())
		{
			const int32 B0 = LOD->CalculateLODBias(8192, 8192, 0, 0, TEXTUREGROUP_World, 0, 0, TMGS_SimpleAverage, false, true);
			const int32 B1 = LOD->CalculateLODBias(8192, 8192, 0, 0, TEXTUREGROUP_World, 0, 1, TMGS_SimpleAverage, false, true);
			Out.Add(FString::Printf(TEXT("%s texcap: the engine's streaming bias rises by one with one cinematic mip (8192 World: %d -> %d)"), B1 == B0 + 1 ? TEXT("ok  ") : TEXT("FAIL"), B0, B1));
			bOk &= B1 == B0 + 1;
		}
	Check(TEXT("s47.perf.Tex8kBias defaults to 1 (8192 imports at 4096 below Ultra)"), CVarTex8kBias->GetInt() == 1 || (CVarTex8kBias->GetFlags() & ECVF_SetByMask) > ECVF_SetByConstructor);
	return bOk;
}
