// LIGHT-EYE-20261203: see S47NightLook.h.
#include "S47NightLook.h"
#include "S47Body.h" // N-91 (s47.body.Budget)

#include "Camera/PlayerCameraManager.h"
#include "Components/LocalLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/Scene.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/PackageName.h"
#include "S47Aftermath.h"
#include "S47Atmos.h"
#include "S47Cryptid.h"
#include "S47DevWaves.h"
#include "S47EyeAdapt.h"
#include "S47Freeform.h"
#include "S47Happenings.h"
#include "S47IndoorAudio.h"
#include "S47Main.h"
#include "S47NightRhythm.h"
#include "Components/PostProcessComponent.h"
#include "EngineUtils.h"
#include "S47Look86.h"
#include "S47Omen.h"
#include "S47Photo86.h"
#include "S47StationLook.h"
#include "S47Sky.h"
#include "S47RoomTone.h"
#include "S47Web.h"
#include "S47World.h"
#include "UObject/UObjectIterator.h"
#include "UObject/WeakObjectPtrTemplates.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47NightLook, Log, All);

// A named namespace, not an anonymous one: unity builds put several files in one translation unit.
namespace S47NightLookLocal
{
	TAutoConsoleVariable<int32> CvEyeAdapt(TEXT("s47.look.EyeAdapt"), 1,
		TEXT("LIGHT-EYE-20261203 (light/shadow audit item 2): 1 (default) the eyes adapt at night: out of a lit room into the dark the scene starts about 1.5 EV darker and comes back over about 6 s; ")
		TEXT("into a lit room out of the dark it is over-exposed toward white for about a second. Drawn after the tone pass with the sky kept (M_StationLook SkyKeep): the star sky and the camera's exposure are untouched. 0: none, exactly as before."));
	TAutoConsoleVariable<int32> CvLightEyes(TEXT("s47.body.LightEyes"), 1,
		TEXT("N-85: after a taking (that night and the two after) or while the hands still shake, the eyes take three times as long in the dark (18 s for 6), start darker and are dazzled more. 0 = the old tune."));
	double ScarShown = 0; bool bScarSaid = false;
	TAutoConsoleVariable<float> CvDarkSecs(TEXT("s47.look.EyeAdapt.DarkSecs"), 6.f, TEXT("LIGHT-EYE-20261203: seconds the eyes take to open in the dark (4 to 8 the aim)."));
	TAutoConsoleVariable<float> CvDarkEv(TEXT("s47.look.EyeAdapt.DarkEv"), 1.5f, TEXT("LIGHT-EYE-20261203: how much darker the scene starts out of a lit room, EV (0 to 3)."));
	TAutoConsoleVariable<float> CvGlareSecs(TEXT("s47.look.EyeAdapt.GlareSecs"), 1.f, TEXT("LIGHT-EYE-20261203: seconds the dazzle lasts into a lit room."));
	TAutoConsoleVariable<float> CvGlareEv(TEXT("s47.look.EyeAdapt.GlareEv"), 1.f, TEXT("LIGHT-EYE-20261203: how much brighter the scene starts into a lit room out of the dark, EV (0 to 2)."));
	TAutoConsoleVariable<int32> CvDarkGrain(TEXT("s47.look.DarkGrain"), 1,
		TEXT("LIGHT-EYE-20261203 (light/shadow audit item 8): 1 (default) at night a fine film grain (none on pure black), a light vignette (no bloom by default: s47.look.DarkGrain.Bloom), ")
		TEXT("drawn after the tone pass with the sky kept; by day nothing. The colour decisions are untouched. 0: none, exactly as before."));
	TAutoConsoleVariable<float> CvGrain(TEXT("s47.look.DarkGrain.Grain"), .22f, TEXT("LIGHT-EYE-20261203: M_StationLook's grain at full night (Look86's full is .45)."));
	TAutoConsoleVariable<float> CvVignette(TEXT("s47.look.DarkGrain.Vignette"), .08f, TEXT("LIGHT-EYE-20261203: M_StationLook's vignette at full night (strong per unit: Look86 uses .12 by day)."));
	TAutoConsoleVariable<float> CvBloom(TEXT("s47.look.DarkGrain.Bloom"), 0.f, TEXT("LIGHT-EYE-20261203: the engine's Gaussian bloom at full night, 0 by default: the engine's bloom is drawn before M_StationLook's SkyKeep and gives the moon and the bright stars a halo (Tom: never change the star sky). For pictures only."));
	TAutoConsoleVariable<float> CvBloomThreshold(TEXT("s47.look.DarkGrain.BloomThreshold"), 2.f, TEXT("LIGHT-EYE-20261203: the night bloom's threshold in scene light before M_WebTone (lit walls stay well under 2, lamps' emitters far over; the bodycam's is 2.5)."));

	TAutoConsoleVariable<int32> CvFloorDip(TEXT("s47.night.FloorDip"), 1,
		TEXT("LIGHT-EYE-20261203 (Tom 2 Dec 22:30 «Ja senk mørket ved fiender»; audit item 9): 1 (default) while something real is near (FS47Omen::LevelThreat: no script or dread cue, by how near) Freeform's night floor ")
		TEXT("(s47.night.Floor) sinks toward s47.night.FloorDip.To over about 4 s and comes back over about 10 s after: the moonlight in the land fades. The star sky, the sky fill and the fog are untouched. 0: exactly Tom's 16 Nov floor."));
	TAutoConsoleVariable<float> CvFloorDipTo(TEXT("s47.night.FloorDip.To"), 1.f, TEXT("LIGHT-EYE-20261203: the floor at the dip's deepest (1: no lift at a half moon, about as before 16 Nov; s47.night.Floor is 1.8)."));
	TAutoConsoleVariable<float> CvFloorDipIn(TEXT("s47.night.FloorDip.InSecs"), 4.f, TEXT("LIGHT-EYE-20261203: seconds the dark takes to come down (3 to 6 the aim)."));
	TAutoConsoleVariable<float> CvFloorDipOut(TEXT("s47.night.FloorDip.OutSecs"), 10.f, TEXT("LIGHT-EYE-20261203: seconds the moonlight takes to come back after."));
	TAutoConsoleVariable<int32> CvFloorDipLies(TEXT("s47.night.FloorDipLies"), 1,
		TEXT("FLOORDIP-LIES-20261203 (Tom 3 Dec 08:45 «FloorDip lies»): 1 (default) the night floor (s47.night.FloorDip) also dips now and then with nothing there, so the dark never surely means an enemy: ")
		TEXT("none in week one, about one a night in week two, two in week three, two or three in week four; only after 22:00, 8 to 25 s each, from the game's seed (the same night plays the same), with a real dip's depth and ease. ")
		TEXT("Never during a real dip, a cryptid's quiet, INVASION, night 29 in the cinema refuge, or under SARO's roofs. No sound, no HUD, the Omen never hears of it. 0: exactly as before (only real dips)."));
	double DipK = 0, DipShown = 0;
	bool bDipSaid = false;
	// FLOORDIP-LIES-20261203: a real dip (from its first want until the floor is back) holds false ones off; the window last said (logs)
	bool bRealDip = false;
	double FalseSaidHour = -1;
	// the night's false windows, drawn once a night (no work each frame)
	TArray<S47NightLook::FFalseDip> LieDips;
	int32 LieSeed = 0, LieNight = -1;
	constexpr uint32 SaltLieN = 0x4c49454eu, SaltLieAt = 0x4c494541u, SaltLieLen = 0x4c49454cu, SaltLieLvl = 0x4c49454bu;
	constexpr double LieFromHour = 22.25, LieToHour = 28.75, LieMinS = 8, LieMaxS = 25, LieLevelLo = .45, LieLevelHi = .9;
	// the night's clock runs 11 hours in 45 played minutes (FS47FreeformSession::AdvanceClock): a dip's played seconds as the clock's hours
	constexpr double LieHoursPerSec = 11.0 / 2700.0;

	const TCHAR* MaterialPath = TEXT("/Game/Signal47/Look/M_StationLook.M_StationLook");
	constexpr double SkyKeep = 1000;            // as the gas station's: the sky dome is kept down to a weight of 1/2000
	constexpr double ScanEvery = .25, ScanMetres = 8;
	// the lamps near the player, gathered from all of them only when the player has moved CacheMove metres or every CacheSecs
	constexpr double CacheMetres = 15, CacheMove = 5, CacheSecs = 5;
	TArray<TWeakObjectPtr<ULocalLightComponent>> Near;
	FVector NearAt = FVector(1e12);
	double NearAtTime = -100;
	TWeakObjectPtr<UWorld> NearWorld;
	// another look on the same material or the day grade, weighed at the eye (the night's material steps aside: no stacking)
	double OtherWeight = 0;

	TWeakObjectPtr<APostProcessVolume> Volume;
	TWeakObjectPtr<UMaterialInstanceDynamic> Mid;
	bool bMissingSaid = false, bOnSaid = false, bLitKnown = false;
	S47EyeAdapt::FEye Eye;
	double Want = -1, Ev = 0, RoomLit = 1, Lux = 0, ScanAt = -100, LastLitSaid = -1;
	S47NightLook::FLook Now, LastSet;
	bool bHaveLast = false;

	double Unit(double V) { return FMath::Clamp(FMath::IsFinite(V) ? V : 0.0, 0.0, 1.0); }
	double Smooth(double A, double B, double X) { const double T = FMath::Clamp((X - A) / (B - A), 0.0, 1.0); return T * T * (3 - 2 * T); }

	UMaterialInterface* Material()
	{
		if (!FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(FString(MaterialPath)))) return nullptr;
		UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, MaterialPath, nullptr, LOAD_NoWarn | LOAD_Quiet);
		float Keep = 0;
		return M && M->GetScalarParameterValue(FName(TEXT("SkyKeep")), Keep) ? M : nullptr;   // (one without SkyKeep would grade the sky)
	}
	void Write(UMaterialInstanceDynamic* D, const S47NightLook::FLook& L)
	{
		// a neutral grade but for the scene's gain, the grain and the vignette (S47Look86's parameter names)
		D->SetScalarParameterValue(TEXT("Saturation"), 1.f);
		D->SetScalarParameterValue(TEXT("Contrast"), 1.f);
		D->SetVectorParameterValue(TEXT("Gamma"), FLinearColor(1.f, 1.f, 1.f));
		D->SetVectorParameterValue(TEXT("Gain"), FLinearColor(float(L.Gain), float(L.Gain), float(L.Gain)));
		D->SetVectorParameterValue(TEXT("OffsetShadows"), FLinearColor(0.f, 0.f, 0.f));
		D->SetVectorParameterValue(TEXT("GainHighlights"), FLinearColor(1.f, 1.f, 1.f));
		D->SetScalarParameterValue(TEXT("Grain"), float(L.Grain));
		D->SetScalarParameterValue(TEXT("GrainSize"), 1.f);
		D->SetScalarParameterValue(TEXT("Vignette"), float(L.Vignette));
		D->SetScalarParameterValue(TEXT("GrainBlack"), 0.f);      // no grain on pure black (it would lift it)
		D->SetScalarParameterValue(TEXT("SkyKeep"), float(SkyKeep));
	}
	void RemoveEntry(APostProcessVolume* V)
	{
		if (!V) return;
		if (UMaterialInstanceDynamic* D = Mid.Get())
			V->Settings.WeightedBlendables.Array.RemoveAll([D](const FWeightedBlendable& B) { return B.Object == D; });
		V->Settings.bOverride_BloomIntensity = V->Settings.bOverride_BloomMethod = V->Settings.bOverride_BloomThreshold = false;
	}
	void Off(APostProcessVolume* V)
	{
		if (V && V->bEnabled) { RemoveEntry(V); V->bEnabled = false; }
		bHaveLast = false;
	}

	// The lamps near the eye, as illuminance at the eye (lux, estimated, no traces): every lit local light within ScanMetres and its
	// reach, the beams (the flashlight, the headlights) left out. Their own units taken to candelas.
	void Gather(UWorld* World, const FVector& EyeUE, double Clock)
	{
		Near.Reset(); NearAt = EyeUE; NearAtTime = Clock; NearWorld = World;
		for (TObjectIterator<ULocalLightComponent> It; It; ++It)
		{
			ULocalLightComponent* L = *It;
			if (!L || L->GetWorld() != World || L->IsTemplate() || L->ComponentHasTag(S47Atmos::BeamTag)) continue;
			if (FVector::Dist(L->GetComponentLocation(), EyeUE) <= CacheMetres * 100.0) Near.Add(L);
		}
	}
	double LampLux(UWorld* World, const FVector& EyeUE, double Clock)
	{
		if (NearWorld.Get() != World || FVector::Dist(NearAt, EyeUE) > CacheMove * 100.0 || Clock - NearAtTime > CacheSecs || Clock < NearAtTime) Gather(World, EyeUE, Clock);
		double Sum = 0;
		for (const TWeakObjectPtr<ULocalLightComponent>& W : Near)
		{
			const ULocalLightComponent* L = W.Get();
			if (!L || !L->IsVisible() || L->Intensity <= 0.f) continue;
			const double D = FVector::Dist(L->GetComponentLocation(), EyeUE);
			if (D > FMath::Min(double(L->AttenuationRadius), ScanMetres * 100.0)) continue;
			const USpotLightComponent* Sp = Cast<USpotLightComponent>(L);
			const float Cos = Sp ? FMath::Cos(FMath::DegreesToRadians(FMath::Clamp(Sp->OuterConeAngle, 1.f, 89.f))) : -1.f;
			const double Cd = double(L->Intensity) * double(ULocalLightComponent::GetUnitsConversionFactor(L->IntensityUnits, ELightUnits::Candelas, Cos));
			const double M = FMath::Max(.75, D / 100.0);
			if (FMath::IsFinite(Cd) && Cd > 0) Sum += Cd / (M * M);
		}
		return Sum;
	}

	bool IsStationLook(const UObject* O, const UObject* Mine)
	{
		const UMaterialInterface* Mat = Cast<UMaterialInterface>(O);
		if (!Mat || O == Mine) return false;
		const UMaterial* Base = Mat->GetMaterial();
		return Base && Base->GetName() == TEXT("M_StationLook");
	}
	double LookWeightOf(const FPostProcessSettings& S, const UObject* Mine)
	{
		double Most = 0;
		for (const FWeightedBlendable& B : S.WeightedBlendables.Array)
			if (B.Weight > 0 && IsStationLook(B.Object.Get(), Mine)) Most = FMath::Max(Most, double(FMath::Min(B.Weight, 1.f)));
		return Most;
	}
	// The strongest other look at the eye: the gas station's shop and forecourt, the town's room trims (bounded components), Look86 (an
	// unbound volume), each on M_StationLook, weighed as the engine does (FS47StationLook::EngineWeight); and the day grade (Photo86).
	double OtherLookAt(UWorld* World, const FVector& EyeUE, const APostProcessVolume* MineV, const UObject* Mine)
	{
		double Most = FMath::Clamp(FS47Photo86::Drawn(), 0.0, 1.0);
		if (FS47Look86::Strength().Master > 0) Most = 1;
		for (TObjectIterator<UPostProcessComponent> It; It && Most < 1; ++It)
		{
			UPostProcessComponent* P = *It;
			if (!P || P->GetWorld() != World || P->IsTemplate() || !P->bEnabled) continue;
			const double K = LookWeightOf(P->Settings, Mine);
			if (K > 0) Most = FMath::Max(Most, K * FS47StationLook::EngineWeight(P, EyeUE));
		}
		for (TActorIterator<APostProcessVolume> It(World); It && Most < 1; ++It)
		{
			APostProcessVolume* V = *It;
			if (!V || V == MineV || !V->bEnabled) continue;
			const double K = LookWeightOf(V->Settings, Mine);
			if (K <= 0) continue;
			double W = FMath::Clamp(double(V->BlendWeight), 0.0, 1.0);
			if (!V->bUnbound)
			{
				float D = 0.f;
				V->EncompassesPoint(EyeUE, 0.f, &D);
				W = FS47StationLook::EngineWeightAt(W, V->BlendRadius, D);
			}
			Most = FMath::Max(Most, K * W);
		}
		return FMath::Clamp(Most, 0.0, 1.0);
	}
}
namespace SNLK = S47NightLookLocal;

double S47NightLook::NightOf(double Daylight)
{
	return 1.0 - SNLK::Smooth(.05, .45, SNLK::Unit(Daylight));
}

S47NightLook::FLook S47NightLook::LookFor(double InEv, double GlareEv, bool bGrain, double Night, double Grain, double Vignette, double Bloom)
{
	FLook L;
	const double N = SNLK::Unit(Night);
	if (FMath::IsFinite(InEv) && InEv != 0)
	{
		L.Gain = S47EyeAdapt::DisplayGain(InEv);
		// (the dazzle is the gain toward white alone, through SkyKeep; no bloom: the engine's would reach the sky)
		(void)GlareEv;
	}
	if (bGrain && N > 0)
	{
		L.Grain = FMath::Max(0.0, FMath::IsFinite(Grain) ? Grain : 0.0) * N;
		L.Vignette = FMath::Clamp(FMath::IsFinite(Vignette) ? Vignette : 0.0, 0.0, .5) * N;
		L.Bloom += FMath::Clamp(FMath::IsFinite(Bloom) ? Bloom : 0.0, 0.0, 1.0) * N;
	}
	return L;
}

double S47NightLook::RoomLitFrom(double Lux)
{
	// a lamp in the room puts several lux at the eye; a screen's glow or a lamp through a wall a little; the dark nothing
	return SNLK::Smooth(2.0, 10.0, FMath::IsFinite(Lux) ? Lux : 0.0);
}

bool S47NightLook::HorrorRoom(const FString& ProbeRoom, const FString& VerbRoom)
{
	if (VerbRoom == TEXT("records") || VerbRoom == TEXT("barn") || ProbeRoom == TEXT("eastwing")) return true;
	using S47RoomTone::EBuilding;
	const EBuilding B = S47RoomTone::ForRoom(ProbeRoom);
	return B == EBuilding::Barn || B == EBuilding::Church || B == EBuilding::Cinema || B == EBuilding::Alderete || B == EBuilding::Shed;
}

double S47NightLook::DipWanted(bool bOn, bool bFreeform, double Night, double LevelReal)
{
	if (!bOn || !bFreeform) return 0;
	// a faint sign far off does nothing; the dip deepens as it comes near and is whole close by
	return SNLK::Unit(Night) * SNLK::Smooth(.1, .8, SNLK::Unit(LevelReal));
}

double S47NightLook::DipStep(double& K, double Want, double Dt, double InSecs, double OutSecs)
{
	Want = SNLK::Unit(Want);
	K = SNLK::Unit(K);
	if (FMath::IsFinite(Dt) && Dt > 0 && Dt <= .5)
	{
		if (Want > K) K = FMath::Min(Want, K + Dt / FMath::Max(.5, InSecs));
		else if (Want < K) K = FMath::Max(Want, K - Dt / FMath::Max(.5, OutSecs));
	}
	return S47EyeAdapt::Ease(K);
}

double S47NightLook::DipNow() { return SNLK::DipShown; }

int32 S47NightLook::FalseDipCount(int32 Seed, int32 Night)
{
	if (Night < 1) return 0;
	const int32 Week = FMath::Clamp((Night - 1) / 7 + 1, 1, 4);   // nights after the month count as week four
	if (Week <= 1) return 0;
	if (Week == 2) return 1;
	if (Week == 3) return 2;
	return 2 + (FS47NightRhythm::Roll(Seed, Night, SNLK::SaltLieN) < .5f ? 1 : 0);
}

void S47NightLook::FalseDips(int32 Seed, int32 Night, TArray<FFalseDip>& Out)
{
	Out.Reset();
	const int32 N = FalseDipCount(Seed, Night);
	if (N <= 0) return;
	// one in each even share of 22:15 to 04:45, never two together; where in its share, how long and how deep from the seed
	const double Share = (SNLK::LieToHour - SNLK::LieFromHour) / N;
	for (int32 I = 0; I < N; ++I)
	{
		const uint32 Salt = uint32(I) * 0x9e3779b9u;
		FFalseDip D;
		D.Secs = SNLK::LieMinS + double(FS47NightRhythm::Roll(Seed, Night, SNLK::SaltLieLen ^ Salt)) * (SNLK::LieMaxS - SNLK::LieMinS);
		D.FromHour = SNLK::LieFromHour + I * Share + double(FS47NightRhythm::Roll(Seed, Night, SNLK::SaltLieAt ^ Salt)) * FMath::Max(0.0, Share - D.Secs * SNLK::LieHoursPerSec);
		D.Level = SNLK::LieLevelLo + double(FS47NightRhythm::Roll(Seed, Night, SNLK::SaltLieLvl ^ Salt)) * (SNLK::LieLevelHi - SNLK::LieLevelLo);
		Out.Add(D);
	}
}

double S47NightLook::FalseDipWanted(bool bLies, bool bFreeform, double Night, int32 Seed, int32 NightNo, double NightHour, bool bBlocked)
{
	if (!bLies || !bFreeform || bBlocked || !FMath::IsFinite(NightHour) || NightHour < 22.0) return 0;
	TArray<FFalseDip> Dips;
	FalseDips(Seed, NightNo, Dips);
	return FalseDipWantedIn(true, true, Night, Dips, NightHour, false);
}

double S47NightLook::FalseDipWantedIn(bool bLies, bool bFreeform, double Night, const TArray<FFalseDip>& Dips, double NightHour, bool bBlocked)
{
	if (!bLies || !bFreeform || bBlocked || !FMath::IsFinite(NightHour) || NightHour < 22.0) return 0;
	for (const FFalseDip& D : Dips)
		if (NightHour >= D.FromHour && NightHour < D.FromHour + D.Secs * SNLK::LieHoursPerSec) return DipWanted(true, true, Night, D.Level);   // a real one's curve
	return 0;
}

bool S47NightLook::FalseDipBlocked(bool bRealDip, bool bHush, bool bInvasion, bool bUnderSaro, bool bCinema29)
{
	return bRealDip || bHush || bInvasion || bUnderSaro || bCinema29;
}

double S47NightLook::ScarNow() { return SNLK::ScarShown; }
double S47NightLook::EvNow() { return SNLK::Ev; }
S47NightLook::FLook S47NightLook::LookNow() { return SNLK::Now; }
double S47NightLook::RoomLitNow() { return SNLK::RoomLit; }

void S47NightLook::Step(AS47Web* W, double Daylight)
{
	UWorld* World = W ? W->GetWorld() : nullptr;
	if (!World) return;
	const double Dt = World->GetDeltaSeconds();
	const bool bFinale = W->Area() == TEXT("roswell");
	const double Night = bFinale ? 0.0 : NightOf(Daylight);
	US47Main* M = US47Main::Get(W);
	// where the player is: out in the open (the yard, the cab) or under a roof, read unsmoothed so a door is a door
	const bool bOpen = !M || M->Space == TEXT("yard") || (M->World && M->World->bDriving);
	FVector EyeUE = FVector::ZeroVector;
	if (APlayerController* PC = World->GetFirstPlayerController()) if (PC->PlayerCameraManager) EyeUE = PC->PlayerCameraManager->GetCameraLocation();

	// ---- item 2: the eyes ----
	const bool bAdapt = SNLK::CvEyeAdapt.GetValueOnGameThread() != 0;
	if (bAdapt)
	{
		// the room's lamps, looked at four times a second while under a roof at night
		const double Clock = World->GetRealTimeSeconds();
		if (!bOpen && Night > 0 && (Clock - SNLK::ScanAt >= SNLK::ScanEvery || Clock < SNLK::ScanAt || !SNLK::bLitKnown))
		{
			SNLK::ScanAt = Clock; SNLK::bLitKnown = true;
			SNLK::Lux = SNLK::LampLux(World, EyeUE, Clock);
			SNLK::RoomLit = RoomLitFrom(SNLK::Lux);
			if (SNLK::LastLitSaid < 0 || (SNLK::LastLitSaid >= .5) != (SNLK::RoomLit >= .5))
			{
				SNLK::LastLitSaid = SNLK::RoomLit;
				UE_LOG(LogS47NightLook, Display, TEXT("S47: eye adapt: the room is %s (%.1f lux at the eye from its lamps)"), SNLK::RoomLit >= .5 ? TEXT("lit") : TEXT("dark"), SNLK::Lux);
			}
		}
		const double Raw = S47EyeAdapt::DarkWanted(Night, bOpen ? 1.0 : 0.0, SNLK::RoomLit);
		// a quarter of a second through the door, so the step is not a cut
		SNLK::Want = SNLK::Want < 0 || !FMath::IsFinite(Dt) || Dt > .5 ? Raw : SNLK::Want + (Raw - SNLK::Want) * (1 - FMath::Exp(-FMath::Max(0.0, Dt) / .25));
		S47EyeAdapt::FTune T;
		T.DarkSecs = FMath::Clamp(double(SNLK::CvDarkSecs.GetValueOnGameThread()), .5, 20.0);
		T.DarkEv = FMath::Clamp(double(SNLK::CvDarkEv.GetValueOnGameThread()), 0.0, 3.0);
		T.GlareSecs = FMath::Clamp(double(SNLK::CvGlareSecs.GetValueOnGameThread()), .2, 5.0);
		T.GlareEv = FMath::Clamp(double(SNLK::CvGlareEv.GetValueOnGameThread()), 0.0, 2.0);
		// N-85: the dark after the light (read only from Aftermath: the taking's night and the hands' floor)
		double Scar = 0;
		if (SNLK::CvLightEyes.GetValueOnGameThread() != 0 && M && M->IsFreeform() && !bFinale && M->Freeform.IsValid() && M->Freeform->Aftermath.IsValid())
		{
			const FS47Aftermath& Af = *M->Freeform->Aftermath;
			const int32 EyeNight = FS47FreeformSession::NightOf(M->Freeform->Clock());
			// N-91 (s47.body.Budget): the taking's part is T+1's channel (and its own night's); the hands' part stays
			Scar = S47EyeAdapt::ScarOf(S47Body::ChannelOn(S47Body::EChannel::Eyes, Af.TakenOn(), EyeNight) ? Af.TakenOn() : 0, EyeNight, Af.BodyFloor());
			T = S47EyeAdapt::Scarred(T, Scar);
		}
		SNLK::ScarShown = Scar;
		if (Scar > 0 && !SNLK::bScarSaid && Night > 0)
		{
			SNLK::bScarSaid = true;
			UE_LOG(LogS47NightLook, Display, TEXT("S47: eye adapt: the dark after (scar %.1f, %.0f s)"), Scar, T.DarkSecs);
		}
		else if (Scar <= 0) SNLK::bScarSaid = false;
		SNLK::Ev = S47EyeAdapt::Step(SNLK::Eye, SNLK::Want, Dt, T);
	}
	else { SNLK::Eye = S47EyeAdapt::FEye(); SNLK::Want = -1; SNLK::Ev = 0; SNLK::bLitKnown = false; SNLK::RoomLit = 1; }

	// ---- item 9: the night floor sinks while something real is near (S47Sky.h FloorDipNow, read by FreeformNightLift) ----
	{
		const bool bDip = SNLK::CvFloorDip.GetValueOnGameThread() != 0;
		const bool bFree = M && M->IsFreeform() && !bFinale;
		const double Real = bFree && M->Omen.IsValid() ? M->Omen->LevelThreat() : 0.0;   // (a creature or an encounter: no "script:" nor "dread:" cue)
		if (!bDip) { SNLK::DipK = 0; SNLK::DipShown = 0; FS47Sky::FloorDipNow = 0; SNLK::bRealDip = false; }
		else
		{
			const double RealWant = DipWanted(true, bFree, Night, Real);
			// FLOORDIP-LIES-20261203: now and then the same dark with nothing there (s47.night.FloorDipLies). Only the floor hears of it.
			if (RealWant > 0) SNLK::bRealDip = true;
			else if (SNLK::DipK <= 0) SNLK::bRealDip = false;
			double LieWant = 0;
			const bool bLies = SNLK::CvFloorDipLies.GetValueOnGameThread() != 0;
			if (bLies && bFree && M->Freeform.IsValid() && Night > 0 && !M->Freeform->Held())
			{
				const FS47FreeformSession& F = *M->Freeform;
				const double Clock = F.Clock();
				const int32 NightNo = FS47FreeformSession::NightOf(Clock);
				const double Hour = FS47Happenings::NightHour(Clock);
				if (NightNo != SNLK::LieNight || F.Seed() != SNLK::LieSeed)
				{
					SNLK::LieNight = NightNo; SNLK::LieSeed = F.Seed();
					FalseDips(SNLK::LieSeed, SNLK::LieNight, SNLK::LieDips);
				}
				// only while a window is open are the blocks asked (the area's name, the room's probe)
				const double Open = FalseDipWantedIn(true, true, Night, SNLK::LieDips, Hour, false);
				if (Open > 0)
				{
					const bool bInvasion = FS47DevWaves::On(M) || FS47Sky::InvasionLift != 1.0;   // INVASION running (its stage holds its own lift)
					const bool bUnderSaro = !bOpen && W->Area() == TEXT("saro");
					const bool bCinema29 = NightNo == S47Cryptid::StandNight
						&& (S47Cryptid::Yields() || S47RoomTone::ForRoom(S47IndoorAudio::LastProbe().Room) == S47RoomTone::EBuilding::Cinema);
					LieWant = FalseDipBlocked(SNLK::bRealDip, S47Cryptid::Hush(), bInvasion, bUnderSaro, bCinema29) ? 0.0 : Open;
				}
				if (LieWant > 0 && FMath::Abs(Hour - SNLK::FalseSaidHour) > .25)
				{
					SNLK::FalseSaidHour = Hour;
					UE_LOG(LogS47NightLook, Display, TEXT("S47: night floor dips with nothing there (s47.night.FloorDipLies): night %d at %.2f h, want %.2f"), NightNo, Hour, LieWant);
				}
			}
			SNLK::DipShown = DipStep(SNLK::DipK, FMath::Max(RealWant, LieWant), Dt,
				SNLK::CvFloorDipIn.GetValueOnGameThread(), SNLK::CvFloorDipOut.GetValueOnGameThread());
			FS47Sky::FloorDipNow = SNLK::DipShown;
			FS47Sky::FloorDipTo = FMath::Clamp(double(SNLK::CvFloorDipTo.GetValueOnGameThread()), 0.0, 9.0);
			if (!SNLK::bDipSaid && SNLK::DipShown > .5)
			{
				SNLK::bDipSaid = true;
				UE_LOG(LogS47NightLook, Display, TEXT("S47: night floor dips (something real near: omen %.2f): floor toward %.2f"), Real, FS47Sky::FloorDipTo);
			}
		}
	}

	// ---- item 6: the air in the horror places (S47Atmos) ----
	{
		const S47IndoorAudio::FProbe& Probe = S47IndoorAudio::LastProbe();
		const bool bHorror = !bOpen && M && HorrorRoom(Probe.Room, S47IndoorAudio::VerbRoom(M, Probe));
		S47Atmos::StepHorrorPocket(World, Night, bOpen ? 1.0 : 0.0, bHorror, EyeUE, W->GetGraphicsSettings().Fog, !bFinale, Dt);
	}

	// ---- item 8 and the eyes' gain: the volume ----
	const bool bGrain = SNLK::CvDarkGrain.GetValueOnGameThread() != 0;
	SNLK::Now = LookFor(SNLK::Ev, SNLK::CvGlareEv.GetValueOnGameThread(), bGrain, Night, SNLK::CvGrain.GetValueOnGameThread(),
		SNLK::CvVignette.GetValueOnGameThread(), SNLK::CvBloom.GetValueOnGameThread());
	APostProcessVolume* V = SNLK::Volume.Get();
	if (V && V->GetWorld() != World) V = nullptr;
	if ((!bAdapt && !bGrain) || SNLK::Now.IsNeutral()) { SNLK::Off(V); return; }
	if (!V)
	{
		FActorSpawnParameters SP;
		SP.ObjectFlags |= RF_Transient;
		V = World->SpawnActor<APostProcessVolume>(APostProcessVolume::StaticClass(), FTransform::Identity, SP);
		if (!V) return;
		// unbound (the whole world, no bounds to weigh: a bounded code-made volume needs a collision body, pp-volume-needs-body), over
		// the global volume (0), under Photo86 (.5), Look86 (1) and the station's and the town's room volumes (10, 11), which win
		V->bUnbound = true;
		V->Priority = .25f;
		V->BlendWeight = 1.f;
		V->bEnabled = false;
		SNLK::Volume = V;
		SNLK::Mid.Reset();
		SNLK::bHaveLast = false;
	}
	UMaterialInstanceDynamic* D = SNLK::Mid.Get();
	if (!D || D->GetOuter() != V)
	{
		if (UMaterialInterface* Mat = SNLK::Material())
		{
			D = UMaterialInstanceDynamic::Create(Mat, V); // held by the volume's blendable while drawn
			SNLK::Mid = D;
			SNLK::bHaveLast = false;
		}
		else if (!SNLK::bMissingSaid)
		{
			SNLK::bMissingSaid = true;
			UE_LOG(LogS47NightLook, Warning, TEXT("S47: night look: %s missing or without SkyKeep: the eyes' gain and the grain are not drawn (the bloom is)"), SNLK::MaterialPath);
		}
	}
	// another look at the eye (the gas station, a town room's trim, Look86, the day grade): the night's material steps aside, weighed
	// as that look is, four times a second (the materials' parameters would otherwise blend into one another)
	{
		const double Clock = World->GetRealTimeSeconds();
		static double OtherAt = -100;
		if (Clock - OtherAt >= SNLK::ScanEvery || Clock < OtherAt) { OtherAt = Clock; SNLK::OtherWeight = SNLK::OtherLookAt(World, EyeUE, V, D); }
	}
	const float Share = float(1.0 - SNLK::OtherWeight);
	const bool bMat = D && Share > .01f && (SNLK::Now.Gain != 1 || SNLK::Now.Grain > 0 || SNLK::Now.Vignette > 0);
	if (D)
	{
		TArray<FWeightedBlendable>& A = V->Settings.WeightedBlendables.Array;
		const int32 At = A.IndexOfByPredicate([D](const FWeightedBlendable& B) { return B.Object == D; });
		if (bMat && At == INDEX_NONE) A.Add(FWeightedBlendable(Share, D));
		else if (bMat && A[At].Weight != Share) A[At].Weight = Share;
		else if (!bMat && At != INDEX_NONE) A.RemoveAt(At);
		const FLook& L = SNLK::Now;
		const FLook& P = SNLK::LastSet;
		if (bMat && (!SNLK::bHaveLast || FMath::Abs(L.Gain - P.Gain) > .002 || FMath::Abs(L.Grain - P.Grain) > .002 || FMath::Abs(L.Vignette - P.Vignette) > .002))
		{
			SNLK::Write(D, L); SNLK::LastSet = L; SNLK::bHaveLast = true;
		}
	}
	FPostProcessSettings& S = V->Settings;
	const bool bBloom = SNLK::Now.Bloom > 0 && Share > .01f;
	S.bOverride_BloomIntensity = S.bOverride_BloomMethod = S.bOverride_BloomThreshold = bBloom;
	if (bBloom)
	{
		S.BloomMethod = BM_SOG;   // Gaussian, no convolution (the colour design's rule)
		S.BloomIntensity = float(SNLK::Now.Bloom);
		S.BloomThreshold = FMath::Max(0.f, SNLK::CvBloomThreshold.GetValueOnGameThread());
	}
	V->bEnabled = bMat || bBloom;
	if (!SNLK::bOnSaid && V->bEnabled)
	{
		SNLK::bOnSaid = true;
		UE_LOG(LogS47NightLook, Display, TEXT("S47: night look on (eye adapt %d, dark grain %d): gain %.3f grain %.3f vignette %.3f bloom %.3f, through M_StationLook with SkyKeep %.0f%s"),
			bAdapt ? 1 : 0, bGrain ? 1 : 0, SNLK::Now.Gain, SNLK::Now.Grain, SNLK::Now.Vignette, SNLK::Now.Bloom, SNLK::SkyKeep, D ? TEXT("") : TEXT(" (no material: bloom only)"));
	}
}

bool S47NightLook::SelfTest(TArray<FString>& Lines)
{
	bool bOk = S47EyeAdapt::SelfTest(Lines);
	auto Check = [&](bool bCond, const TCHAR* What) { Lines.Add(FString::Printf(TEXT("%s night look: %s"), bCond ? TEXT("ok") : TEXT("FAIL"), What)); bOk &= bCond; };
	Check(NightOf(1) == 0 && NightOf(.45) == 0 && NightOf(.05) == 1 && NightOf(0) == 1 && NightOf(.25) > 0 && NightOf(.25) < 1, TEXT("the night's share follows the daylight (LIGHT-EYE)"));
	const FLook Day = LookFor(0, 1, true, NightOf(1), .22, .08, .1), Dark = LookFor(0, 1, true, NightOf(0), .22, .08, .1);
	Check(Day.IsNeutral() && Dark.Grain > .2 && Dark.Vignette > 0 && Dark.Bloom > 0 && Dark.Bloom <= .1 && Dark.Gain == 1,
		TEXT("grain, vignette and soft bloom only at night; by day nothing (LIGHT-EYE)"));
	Check(LookFor(0, 1, false, 1, .22, .08, .1).IsNeutral(), TEXT("s47.look.DarkGrain 0 with the eyes adapted: nothing drawn (LIGHT-EYE)"));
	const FLook Opening = LookFor(-1.5, 1, false, 1, .22, .08, .1), Dazzled = LookFor(1, 1, false, 1, .22, .08, .1);
	Check(Opening.Gain < .7 && Opening.Bloom == 0 && Dazzled.Gain > 1.3 && Dazzled.Bloom == 0 && Opening.Grain == 0
		&& LookFor(0, 1, true, 1, .22, .08, 0).Bloom == 0 && SNLK::CvBloom.GetValueOnAnyThread() == 0.f,
		TEXT("the eyes: darker while opening, toward white while dazzled through the gain alone; no bloom by default (it would reach the star sky) (LIGHT-EYE)"));
	Check(RoomLitFrom(0) == 0 && RoomLitFrom(1) == 0 && RoomLitFrom(30) == 1 && RoomLitFrom(6) > 0 && RoomLitFrom(6) < 1, TEXT("a room is lit by its lamps, not by a glow (LIGHT-EYE)"));
	Check(HorrorRoom(TEXT("barn"), TEXT("barn")) && HorrorRoom(TEXT("saro"), TEXT("records")) && HorrorRoom(TEXT("Church"), TEXT("")) && HorrorRoom(TEXT("eastwing"), TEXT(""))
		&& !HorrorRoom(TEXT("gas_shop"), TEXT("")) && !HorrorRoom(TEXT("diner"), TEXT("")) && !HorrorRoom(TEXT(""), TEXT("")) && !HorrorRoom(TEXT("saro"), TEXT("control")),
		TEXT("the air holds the beam in the barn, the church, records and the east wing; never the gas station, the diner, the control room or outside (LIGHT-EYE)"));
	// item 9: the floor dips only with real danger, bounded, and comes back
	{
		Check(DipWanted(true, true, 1, 0) == 0 && DipWanted(true, true, 1, .05) == 0 && DipWanted(false, true, 1, 1) == 0 && DipWanted(true, false, 1, 1) == 0
			&& DipWanted(true, true, 0, 1) == 0 && DipWanted(true, true, 1, 1) == 1 && DipWanted(true, true, 1, .45) > 0 && DipWanted(true, true, 1, .45) < 1,
			TEXT("floor dip: only with something real near at night in Freeform, deeper the nearer; never with the switch off (LIGHT-EYE)"));
		double K = 0, Shown = 0, At2 = 0, At6 = 0, Most = 0;
		for (int32 I = 1; I <= 360; ++I) { Shown = DipStep(K, 1, 1.0 / 60, 4, 10); Most = FMath::Max(Most, Shown); if (I == 120) At2 = Shown; if (I == 360) At6 = Shown; }
		double Back5 = 0, Back11 = 1;
		for (int32 I = 1; I <= 660; ++I) { Shown = DipStep(K, 0, 1.0 / 60, 4, 10); if (I == 300) Back5 = Shown; if (I == 660) Back11 = Shown; }
		Check(At2 > .3 && At2 < .7 && At6 == 1 && Most <= 1 && Back5 > .3 && Back11 == 0,
			TEXT("floor dip: down over about 4 s, bounded, back over about 10 s after the danger passes (LIGHT-EYE)"));
		const double Fl = 1.8;
		Check(FS47Sky::DippedFloor(Fl, 0, 1) == Fl && FS47Sky::DippedFloor(Fl, 1, 1) == 1 && FMath::IsNearlyEqual(FS47Sky::DippedFloor(Fl, .5, 1), 1.4, 1e-9) && FS47Sky::DippedFloor(Fl, 1, 5) == Fl
			&& FS47Sky::DippedFloor(Fl, 2, 1) == 1, TEXT("floor dip: Tom's floor at 0, the dip's floor at 1, never lighter than his (LIGHT-EYE)"));
	}
	// FLOORDIP-LIES-20261203: the dark lies now and then, from the seed, after 22:00, never in week one, never in a quiet, off at 0
	{
		IConsoleVariable* LiesVar = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.night.FloorDipLies"));
		Check(LiesVar != nullptr && LiesVar->GetDefaultValue() == TEXT("1"),
			TEXT("floor dip lies: s47.night.FloorDipLies exists and is 1 by default (whatever it is set to now) (FLOORDIP-LIES)"));
		// each block alone holds a false dip off; none: it dips
		Check(!FalseDipBlocked(false, false, false, false, false) && FalseDipBlocked(true, false, false, false, false) && FalseDipBlocked(false, true, false, false, false)
			&& FalseDipBlocked(false, false, true, false, false) && FalseDipBlocked(false, false, false, true, false) && FalseDipBlocked(false, false, false, false, true),
			TEXT("floor dip lies: a real dip, a cryptid's quiet (Hush), INVASION, SARO's roofs and night 29's cinema each hold it off (FLOORDIP-LIES)"));
		// not vacuous: the hour a week-three window dips gives nothing in week one, nor with the switch off, nor blocked
		{
			bool bReal = true;
			int32 Tried = 0;
			for (int32 Seed = 1; Seed <= 10; ++Seed)
			{
				TArray<FFalseDip> W3;
				FalseDips(Seed, 17, W3);
				for (const FFalseDip& D : W3)
				{
					const double Mid = D.FromHour + .5 * D.Secs * SNLK::LieHoursPerSec;
					++Tried;
					bReal &= FalseDipWanted(true, true, 1, Seed, 17, Mid, false) > 0;
					bReal &= FalseDipWantedIn(true, true, 1, W3, Mid, false) > 0 && FalseDipWantedIn(false, true, 1, W3, Mid, false) == 0
						&& FalseDipWanted(false, true, 1, Seed, 17, Mid, false) == 0
						&& FalseDipWanted(true, true, 1, Seed, 17, Mid, FalseDipBlocked(false, true, false, false, false)) == 0;
					for (int32 Nt = 1; Nt <= 7; ++Nt) bReal &= FalseDipWanted(true, true, 1, Seed, Nt, Mid, false) == 0 && FalseDipCount(Seed, Nt) == 0;
				}
			}
			Check(bReal && Tried == 20, TEXT("floor dip lies: a window that dips with the switch on gives none with it off, none blocked, none at that hour in week one (FLOORDIP-LIES)"));
		}
		bool bSame = true, bCount = true, bWhen = true, bWeekOne = true, bBlock = true, bOff = true, bSome = true;
		int32 Week4Two = 0, Week4Three = 0;
		for (int32 Seed = 1; Seed <= 40; ++Seed)
			for (int32 Nt = 1; Nt <= 30; ++Nt)
			{
				TArray<FFalseDip> A, B;
				FalseDips(Seed, Nt, A); FalseDips(Seed, Nt, B);
				bSame &= A.Num() == B.Num();
				for (int32 I = 0; I < A.Num() && I < B.Num(); ++I) bSame &= A[I].FromHour == B[I].FromHour && A[I].Secs == B[I].Secs && A[I].Level == B[I].Level;
				const int32 Week = FMath::Clamp((Nt - 1) / 7 + 1, 1, 4), Num = A.Num();
				bCount &= Week == 1 ? Num == 0 : Week == 2 ? Num == 1 : Week == 3 ? Num == 2 : Num >= 2 && Num <= 3;
				if (Week == 4) { Week4Two += Num == 2 ? 1 : 0; Week4Three += Num == 3 ? 1 : 0; }
				bWeekOne &= Week > 1 || (FalseDipWanted(true, true, 1, Seed, Nt, 23.0, false) == 0 && FalseDipWanted(true, true, 1, Seed, Nt, 26.5, false) == 0);
				double Last = 0;
				for (const FFalseDip& D : A)
				{
					bWhen &= D.FromHour >= 22.0 && D.FromHour >= Last && D.Secs >= 8 && D.Secs <= 25 && D.FromHour + D.Secs * SNLK::LieHoursPerSec <= 29.0;
					const double Before = D.FromHour - .01, Mid = D.FromHour + .5 * D.Secs * SNLK::LieHoursPerSec;
					const double In = FalseDipWanted(true, true, 1, Seed, Nt, Mid, false);
					bSome &= In > 0 && In <= 1 && (Before < Last || FalseDipWanted(true, true, 1, Seed, Nt, Before, false) == 0);
					Last = D.FromHour + D.Secs * SNLK::LieHoursPerSec;
					bBlock &= FalseDipWanted(true, true, 1, Seed, Nt, Mid, true) == 0;          // a cryptid's quiet (Hush), a real dip, INVASION, the refuge
					bOff &= FalseDipWanted(false, true, 1, Seed, Nt, Mid, false) == 0 && FalseDipWanted(true, false, 1, Seed, Nt, Mid, false) == 0
						&& FalseDipWanted(true, true, 0, Seed, Nt, Mid, false) == 0;
				}
				for (double Hr = 18; Hr < 22; Hr += 1.0 / 60) bWhen &= FalseDipWanted(true, true, 1, Seed, Nt, Hr, false) == 0;
			}
		Check(bSame, TEXT("floor dip lies: the same seed and night give the same windows (FLOORDIP-LIES)"));
		Check(bCount && Week4Two > 0 && Week4Three > 0, *FString::Printf(TEXT("floor dip lies: none in week one, 1 a night in week two, 2 in week three, 2 or 3 in week four (%d/%d) (FLOORDIP-LIES)"), Week4Two, Week4Three));
		Check(bWhen && bWeekOne, TEXT("floor dip lies: never before 22:00 nor in week one; 8 to 25 s each, one after another, over by 05:00 (FLOORDIP-LIES)"));
		Check(bSome && bBlock, TEXT("floor dip lies: a real dip's depth in its window, none while blocked (Hush, a real dip, INVASION, the refuge) (FLOORDIP-LIES)"));
		Check(bOff, TEXT("floor dip lies: s47.night.FloorDipLies 0, outside Freeform or by day: none (FLOORDIP-LIES)"));
	}
	bOk &= S47Atmos::HorrorPocketSelfTest(Lines);
	return bOk;
}
