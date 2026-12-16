// LIGHT-ROOMS-20261203: see S47NightLights.h.
#include "S47NightLights.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "UObject/UObjectIterator.h"
#endif
#include "S47AnchorRegistry.h"
#include "S47Aftermath.h"
#include "S47Atmos.h"
#include "S47Audio.h"
#include "S47Dread30.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47FreeformTerrain.h"
#include "S47Happenings.h"
#include "S47Main.h"
#include "S47Omen.h"
#include "S47RoadTerrain.h"
#include "S47Three.h"
#include "S47Web.h"
#include "S47TownLevel.h"
#include "S47WorldLayer.h"
#include "S47Props.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Engine/PostProcessVolume.h"
#include "S47MotelV2.h"
#include "S47World.h"

#include "Components/RectLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/LevelStreamingDynamic.h"
#include "Engine/StaticMesh.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "S47IndoorDread.h"
#include "S47NightOperator.h"
#include "UObject/StrongObjectPtr.h"

namespace S47NightLightsLocal
{
	TAutoConsoleVariable<int32> CvPools(TEXT("s47.look.NightPools"), 1, TEXT("LIGHT-ROOMS-20261203 (light audit 3): indoors at night the ceiling lights make pools under their fittings: 70 % of their reach, the barn door from 70 to 50 degrees and about half the Lumen bounce (0.52 to 0.25), eased in with the dusk; corners and doorways stay dark. Desk lamps and screens as before (papers and screens readable). 0: as before."));
	TAutoConsoleVariable<int32> CvTired(TEXT("s47.look.TiredTubes"), 1, TEXT("LIGHT-ROOMS-20261203 (light audit 4): one fluorescent tube in each room is tired: it stutters now and then (one to three dips, never over three a second), sometimes sags, strikes slowly after a switch-on and buzzes; more often as something comes near (FS47Omen). With Flashing images: SLOW FADES a slow sag and a slow strike, never a blink. 0: as before."));
	TAutoConsoleVariable<int32> CvDoorLeak(TEXT("s47.look.DoorLeak"), 1, TEXT("LIGHT-ROOMS-20261203 (light audit 5): a line of light under a shut door when the room behind it is lit (a glowing strip and a small unshadowed rect light over the floor), at most six doors within 12 m; it breaks while something stands or passes on the other side. 0: as before (nothing)."));
	TAutoConsoleVariable<int32> CvShadowFirst(TEXT("s47.alien.ShadowFirst"), 1, TEXT("LIGHT-ROOMS-20261203 (light audit 7): a pale body coming toward the player out of their view casts its shadow up to 0.75 m ahead of itself (a shadow-only twin on its own pose), so the shadow comes round a corner first; in view the body casts its own as before. 0: as before."));
	TAutoConsoleVariable<int32> CvLampsDie(TEXT("s47.lamps.ApproachDie"), 1, TEXT("LIGHT-ROOMS-20261203 (light audit 10): a rare beat of the dread ledger (LampsDie, from night 12, 22:00-05:00): out in SARO's yard or at the field station, the lamps go out one by one toward the player, the farthest first; half a minute of nothing; then they strike again slowly as they were. Never the gas station, never a barred night. 0: as before (the ledger never plans it)."));

	TAutoConsoleVariable<int32> CvTubesLie(TEXT("s47.lamps.TubesLie"), 1, TEXT("HORROR-CRIT3-20261203 (horror critique 3, change 6): 1 a tired tube's stutter does not follow the threat (no rule to learn): each tube has its own bad spells, about one 40 s window in four, as hard as when something was near before, at any time; when something is near it may stand quite still. 0: as before (more often as something comes near, FS47Omen)."));
	uint32 Mix(uint32 H)
	{
		H ^= H >> 16; H *= 0x85ebca6bu; H ^= H >> 13; H *= 0xc2b2ae35u; H ^= H >> 16;
		return H;
	}
	double Unit(uint32 H, int32 Shift) { return double((H >> Shift) & 0xffffu) / 65536.0; }
	double Smooth(double X) { X = FMath::Clamp(X, 0.0, 1.0); return X * X * (3.0 - 2.0 * X); }

	struct FBuzz { float Level = 0.f; double At = -100.0; };
	TMap<FString, FBuzz>& Buzzes() { static TMap<FString, FBuzz> M; return M; }
}

bool S47NightLights::PoolsOn() { return S47NightLightsLocal::CvPools.GetValueOnGameThread() != 0; }
bool S47NightLights::TiredOn() { return S47NightLightsLocal::CvTired.GetValueOnGameThread() != 0; }
bool S47NightLights::DoorLeakOn() { return S47NightLightsLocal::CvDoorLeak.GetValueOnGameThread() != 0; }
bool S47NightLights::ShadowFirstOn() { return S47NightLightsLocal::CvShadowFirst.GetValueOnGameThread() != 0; }
bool S47NightLights::LampsDieOn() { return S47NightLightsLocal::CvLampsDie.GetValueOnAnyThread() != 0; }

// ---------- NightPools ----------

float S47NightLights::PoolNight(float SkyDawn, bool bOn)
{
	if (!bOn) return 0.f;
	// (in 64 steps: the dusk moves it a step at a time, so the lights' reach and barn door are not set anew every frame)
	return FMath::RoundToFloat((1.f - FMath::Clamp(SkyDawn, 0.f, 1.f)) * 64.f) / 64.f;
}
float S47NightLights::PoolBounce(float Night) { return FMath::Lerp(1.f, BounceAtNight, FMath::Clamp(Night, 0.f, 1.f)); }
float S47NightLights::PoolReach(float Night) { return FMath::Lerp(1.f, ReachAtNight, FMath::Clamp(Night, 0.f, 1.f)); }
float S47NightLights::PoolBarn(float Base, float Night) { return FMath::Lerp(Base, FMath::Min(Base, BarnAtNight), FMath::Clamp(Night, 0.f, 1.f)); }

// ---------- TiredTubes ----------

float S47NightLights::StutterLevel(double T, uint32 Seed, double Danger, bool bCalm)
{
	using namespace S47NightLightsLocal;
	if (T < 0) return 1.f;
	Danger = FMath::Clamp(Danger, 0.0, 1.0);
	const int64 Slot = int64(FMath::FloorToDouble(T / SlotSecs));
	const double U = T - double(Slot) * SlotSecs;
	const uint32 H = Mix(Seed * 2654435761u ^ Mix(uint32(Slot) * 0x9e3779b1u + 0x7135u));
	// one slot in sixteen calm, one in two near danger
	if (Unit(H, 0) >= FMath::Lerp(.06, .5, Danger)) return 1.f;
	const int32 Kind = int32((H >> 16) & 3u);
	const double Off = .12 + .1 * Unit(H, 4);
	if (bCalm || Kind == 3)
	{
		// a sag: down and back up over most of a second, as a hard-pressed ballast does (with calm flashes this is all it ever does)
		const double X = (U - Off) / .9;
		if (X <= 0 || X >= 1) return 1.f;
		const double Depth = bCalm ? .25 + .15 * Unit(H, 8) : .35 + .2 * Unit(H, 8);
		return float(1.0 - Depth * FMath::Sin(PI * X));
	}
	int32 Dips = 1 + int32((H >> 20) % 3u);
	if (Danger > .6) Dips = FMath::Min(3, Dips + 1);
	for (int32 I = 0; I < Dips; ++I)
	{
		const uint32 D = Mix(H + uint32(I) * 0x51edu);
		const double Start = Off + I * MinDipGap, Len = .04 + .05 * Unit(D, 0);
		if (U >= Start && U < Start + Len) return float(.12 + .38 * Unit(D, 16));
	}
	return 1.f;
}

bool S47NightLights::TubesLieOn() { return S47NightLightsLocal::CvTubesLie.GetValueOnGameThread() != 0; }

double S47NightLights::LieDanger(double T, uint32 Seed)
{
	using namespace S47NightLightsLocal;
	if (!FMath::IsFinite(T) || T < 0) return 0.0;
	const int64 Win = int64(FMath::FloorToDouble(T / LieWindow));
	const uint32 H = Mix(Seed * 0x27d4eb2du ^ Mix(uint32(Win) * 0x165667b1u + 0x4c1eu));
	if (Unit(H, 0) >= .25) return 0.0;
	// a spell: eased in over the window's first fifth, out over its last
	const double U = (T - double(Win) * LieWindow) / LieWindow;
	const double Env = Smooth(U / .2) * Smooth((1.0 - U) / .2);
	return (.65 + .35 * Unit(H, 16)) * Env;
}

double S47NightLights::TubeDanger(bool bLie, double T, uint32 Seed, double Real)
{
	return bLie ? LieDanger(T, Seed) : FMath::Clamp(FMath::IsFinite(Real) ? Real : 0.0, 0.0, 1.0);
}

double S47NightLights::IgniteSecs(uint32 Seed, double Danger)
{
	return 1.4 + 1.2 * S47NightLightsLocal::Unit(S47NightLightsLocal::Mix(Seed ^ 0x16a1u), 0) + 1.2 * FMath::Clamp(Danger, 0.0, 1.0);
}

float S47NightLights::IgniteLevel(double T, uint32 Seed, double Danger, bool bCalm)
{
	using namespace S47NightLightsLocal;
	const double Len = IgniteSecs(Seed, Danger);
	if (T >= Len) return 1.f;
	if (T < 0) return 0.f;
	if (bCalm) return float(Smooth(T / Len));
	// the starter tries every 0.45 s or so (weak blinks, under three a second), then the tube holds dim and warms over its last second
	const double Warm = Len - 1.0;
	if (T >= Warm) return float(.35 + .65 * Smooth(T - Warm));
	const int32 Try = int32(T / .45);
	const double In = T - Try * .45;
	const uint32 H = Mix(Seed + uint32(Try) * 0x2f1u);
	if (In >= .08 && In < .08 + .06) return float(.3 + .3 * Unit(H, 0));
	return 0.f;
}

float S47NightLights::FTiredTube::Apply(double Now, float RawK, float ShownK, uint32 Seed, double Danger, bool bCalm)
{
	const bool bNowOn = RawK > 1e-4f;
	Buzz = 0.f;
	if (!bInit) { bInit = true; bOn = bNowOn; Changed = Now - 100.0; IgniteAt = -100.0; }
	if (bNowOn != bOn)
	{
		const double Held = Now - Changed;
		bOn = bNowOn; Changed = Now;
		if (bNowOn && Held >= .6) IgniteAt = Now; // a real switch-on (not an authored flicker): the slow strike
	}
	if (!bNowOn) return ShownK;
	const double Ti = Now - IgniteAt;
	if (Ti >= 0 && Ti < IgniteSecs(Seed, Danger))
	{
		const float L = IgniteLevel(Ti, Seed, Danger, bCalm);
		Buzz = .6f * (1.f - L);
		return RawK * L;
	}
	const float S = StutterLevel(Now, Seed, Danger, bCalm);
	Buzz = 1.f - S;
	return ShownK * S;
}

void S47NightLights::NoteBuzz(const TCHAR* Room, float Buzz, double)
{
	if (!Room) return;
	S47NightLightsLocal::FBuzz& B = S47NightLightsLocal::Buzzes().FindOrAdd(FString(Room));
	B.Level = Buzz; B.At = FPlatformTime::Seconds();
}
float S47NightLights::RoomBuzz(const FString& Room, double)
{
	const S47NightLightsLocal::FBuzz* B = S47NightLightsLocal::Buzzes().Find(Room);
	return B && FPlatformTime::Seconds() - B->At < .5 ? FMath::Clamp(B->Level, 0.f, 1.f) : 0.f;
}

// ---------- DoorLeak ----------

float S47NightLights::LeakLevel(float LitFar, float LitNear)
{
	return FMath::Clamp((LitFar - .6f * LitNear) * 1.4f, 0.f, 1.f);
}
float S47NightLights::LeakBreak(double DistM, double T, bool bCalm)
{
	if (DistM >= BreakReach) return 1.f;
	const double X = 1.0 - FMath::Max(0.0, DistM) / BreakReach;
	if (bCalm) return float(FMath::Clamp(1.0 - X * .8, .2, 1.0)); // (calm flashes: no waver, it dims with the distance alone)
	const double Legs = .5 + .5 * FMath::Sin(T * 2.0 * PI * 1.6); // feet crossing the line, under two a second
	return float(FMath::Clamp(1.0 - X * (.7 + .25 * Legs), .03, 1.0));
}

// ---------- ShadowFirst ----------

double S47NightLights::InViewWeight(double Cos) { return S47NightLightsLocal::Smooth((Cos - .342) / (.707 - .342)); }
double S47NightLights::LeadFor(double Speed, double Toward, double InView, double DistM)
{
	if (Speed < .3 || Toward <= .2 || DistM > 25.0) return 0.0;
	return LeadMetres * FMath::Clamp((Speed - .3) / .9, 0.0, 1.0) * FMath::Clamp((Toward - .2) / .5, 0.0, 1.0) * (1.0 - FMath::Clamp(InView, 0.0, 1.0));
}

// ---------- LampsDie ----------

S47NightLights::FLampsPlan S47NightLights::PlanFor(int32 Count, int32 Seed, int32 Night, int32 Variant)
{
	using namespace S47NightLightsLocal;
	FLampsPlan P;
	const uint32 H = Mix(uint32(Seed) * 2654435761u ^ Mix(uint32(Night) * 40503u ^ 0x1a3d5u));
	P.Count = FMath::Max(0, Count);
	P.Gap = .9 + .6 * Unit(H, 0);
	P.Hold = 22.0 + 14.0 * Unit(H, 16);
	P.BackGap = 1.2 + .8 * Unit(Mix(H), 0);
	P.Variant = FMath::Clamp(Variant, 0, 1);
	return P;
}
double S47NightLights::LampsOutAt(const FLampsPlan& P) { return FMath::Max(0, P.Count - 1) * P.Gap + .6; }
namespace S47NightLightsLocal
{
	double BackAt(const S47NightLights::FLampsPlan& P, int32 Rank)
	{
		const int32 BackRank = P.Count - 1 - Rank; // the nearest comes back first
		const double From = S47NightLights::LampsOutAt(P) + P.Hold;
		if (P.Variant == 1) return BackRank == 0 ? From : From + 6.0 + (BackRank - 1) * P.BackGap; // the nearest alone, a while
		return From + BackRank * P.BackGap;
	}
}
double S47NightLights::LampsSecs(const FLampsPlan& P)
{
	return P.Count <= 0 ? 0.0 : S47NightLightsLocal::BackAt(P, 0) + 5.0;
}
float S47NightLights::LampLevel(const FLampsPlan& P, int32 Rank, double T, bool bCalm)
{
	using namespace S47NightLightsLocal;
	if (Rank < 0 || Rank >= P.Count || T < 0) return 1.f;
	const double Back = BackAt(P, Rank);
	if (T >= Back)
	{
		// mercury and sodium strike again slowly: a dull glow that comes up over five seconds
		const double Y = T - Back;
		return Y >= 5.0 ? 1.f : float(.08 + .92 * Smooth(Y / 5.0));
	}
	const double X = T - Rank * P.Gap;
	if (X < 0) return 1.f;
	if (bCalm) return X < .6 ? float(1.0 - X / .6) : 0.f;
	if (X < .12) return float(1.0 - 3.75 * X); // it sags
	if (X < .2) return .9f;                     // catches once
	if (X < .45) return float(.9 * (1.0 - (X - .2) / .25));
	return 0.f;
}
bool S47NightLights::OwnGate(int32 Seed, int32 Night, double Hour, int32 TakenOn, int32 LastNight, bool bLedger, bool bLightsTonight)
{
	if (Night < MinNight || Hour < 22.0 || Hour >= 29.0 || LastNight == Night || bLightsTonight) return false;
	if (S47Dread30::FLedger::NightBarred(Night, TakenOn, FName(TEXT("LampsDie")))) return false;
	return bLedger || S47NightLightsLocal::Mix(uint32(Seed) * 0x9e3779b1u ^ uint32(Night) * 0x85ebu ^ 0x1a3du) % 6u == 0u;
}

// ---------- the scene ----------

struct FS47NightLightsState
{
	struct FStrip
	{
		TWeakObjectPtr<UStaticMeshComponent> Mesh;
		TWeakObjectPtr<URectLightComponent> Light;
		TWeakObjectPtr<UMaterialInstanceDynamic> Mid;
		float Shown = -1.f;
	};
	TArray<FStrip> Strips;
	bool bStripsFailed = false;
	// the strip's material and mesh, held for this world's web (review: no function-static UObject pointers)
	TStrongObjectPtr<UMaterialInterface> StripBase;
	TStrongObjectPtr<UStaticMesh> StripCube;
	// the lamps' beat
	bool bRunning = false, bRecorded = false;
	double Start = 0, LastNow = -1, Settle = 0;
	S47NightLights::FLampsPlan Plan;
	TArray<int32> Order; // ExteriorLights' indices, the farthest first
	TArray<float> K;     // by ExteriorLights' index
	int32 Night = 0, Variant = 0, LastNight = 0;
	FString Area;
	double NextAsk = 0;                // the ledger is asked about once a second while waiting (AskEvery)
	TArray<TPair<double, int32>> Lit;  // reused each frame (no allocation while waiting)
	// a beat broken off by the web going away (EndPlay, or destroyed) gives its night's slot back
	void ReleaseHold()
	{
		if (bRunning)
		{
			if (!bRecorded) S47Dread30::Release(FName(TEXT("LampsDie")));
			else S47Dread30::End(FName(TEXT("LampsDie")), TEXT("lamps restored"));
		}
		bRunning = false;
	}
	~FS47NightLightsState() { ReleaseHold(); }
};

namespace S47Station01Fix { void ReturnBaked(AS47Web* Web,const FS47WorldLayer* Layer); }
namespace S47FarmWorld { void ReturnBakedMaterials(AS47Web* Web,const FS47WorldLayer* Layer); }

namespace S47PieCleanup
{
 void ReleaseSession(AS47Web* Web);
 void ReleaseGates(AS47Web* Web);
 void ReleaseNature(AS47Web* Web);
 void ReleaseYard(AS47Web* Web);
}

void AS47Web::EndPlay(const EEndPlayReason::Type Reason)
{
 // OpenLevel tears down the old world while the game instance survives.
 // Unroot its session before LoadMap verifies that the world can be collected.
 const bool bReleaseWorld = Reason == EEndPlayReason::LevelTransition
     || (Reason == EEndPlayReason::EndPlayInEditor && GetWorld() && GetWorld()->WorldType == EWorldType::PIE);
 if (bReleaseWorld) S47PieCleanup::ReleaseSession(this);
	S47Station01Fix::ReturnBaked(this,OutpostsLayer.Get());
	S47FarmWorld::ReturnBakedMaterials(this,OutpostsLayer.Get());
	if (TownLevel) { TownLevel->Unload(); TownLevel.Reset(); }
	if (CountyRadio) { CountyRadio->Unload(); CountyRadio.Reset(); }
	if (CountyFuel) { CountyFuel->Unload(); CountyFuel.Reset(); }
	if (NightLightsState) NightLightsState->ReleaseHold(); // LIGHT-ROOMS-20261203
	if (SaroLayer) { SaroLayer->Unload(); SaroLayer.Reset(); }
	if (ArtLayer) { ArtLayer->Unload(); ArtLayer.Reset(); }
	if (TerrainRoadsRoad) TerrainRoadsRoad->OnLevelShown.RemoveDynamic(this, &AS47Web::OnSublevelShown);
	if (OutpostsMain) OutpostsMain->OnLevelShown.RemoveDynamic(this, &AS47Web::OnSublevelShown);
	TerrainRoadsRoad = nullptr;
	if (MotelV2) MotelV2->ReturnBakedGlows();
	OutpostsMain = nullptr;
	S47FreeformTerrain::ReturnBakedMaterials(this, RoadLayer.Get());
	if (RoadLayer) { RoadLayer->Unload(); RoadLayer.Reset(); }
	if (OutpostsLayer) { OutpostsLayer->Unload(); OutpostsLayer.Reset(); }
	// All three transformed projections are private instances.
	for (TObjectPtr<ULevelStreamingDynamic>* TerrainSublevel : { &TerrainRoadsSaro, &TerrainRoadsStation01, &OutpostsFarmSaro })
	{
		if (*TerrainSublevel)
		{
			(*TerrainSublevel)->OnLevelShown.RemoveDynamic(this, &AS47Web::OnSublevelShown);
			FS47WorldLayer::Retire(TerrainSublevel->Get());
			*TerrainSublevel = nullptr;
		}
	}
	bTerrainRoadsBaked = false;
	DetachedBakedTerrainNodes.Reset();
	bOutpostsBaked = false;
	DetachedBakedOutpostsNodes.Reset();
	AppliedOutpostsScopeKey.Reset();
	FS47AnchorRegistry::Get().ClearLiveWorld(GetWorld());
	FS47AnchorRegistry::Get().DetachWorldHooks(GetWorld());
	S47Atmos::ResetStart();
	S47RoadTerrain::SetLivingRoads(false);
	// Removing Web alone leaves the world alive. Level teardown already owns normal shutdown.
	if (Reason == EEndPlayReason::Destroyed && GetWorld() && !GetWorld()->bIsTearingDown)
	{
		const auto Owned = Children; // Destroy removes the actor from Children.
		for (AActor* Child : Owned)
		{
			if (!IsValid(Child) || Child->GetOwner() != this || Child->HasAnyFlags(RF_WasLoaded)
				|| Child->GetLevel() != GetLevel()) continue;
			if (Child == LightingPost.Get() || (IsValid(LightingFog) && Child == LightingFog->GetOwner())
				|| (Child->GetClass() == AS47Props::StaticClass() && Child->ActorHasTag(TEXT("S47WebRuntimeProps"))))
				Child->Destroy();
		}
	}
 if (bReleaseWorld)
 {
  S47PieCleanup::ReleaseGates(this);
  S47PieCleanup::ReleaseNature(this);
  S47PieCleanup::ReleaseYard(this);
  HighwayRanch.Reset();
  FreeformTerrain.Reset();
#if WITH_DEV_AUTOMATION_TESTS
  if (Reason == EEndPlayReason::LevelTransition && FParse::Param(FCommandLine::Get(), TEXT("S47CountyTravelTest")))
  {
   int32 Retained = 0;
   for (TObjectIterator<UObject> It; It; ++It)
   {
    if (It->GetRefCount() <= 0 || !It->IsIn(GetWorld())) continue;
    if (++Retained <= 12)
    {
     UE_LOG(LogTemp, Display, TEXT("S47 travel: strong reference %s"), *It->GetPathName());
    }
   }
   UE_LOG(LogTemp, Display, TEXT("S47 travel: %d strong objects in outgoing world at Web shutdown"), Retained);
  }
#endif
  if (Reason == EEndPlayReason::LevelTransition)
  { UE_LOG(LogTemp, Display, TEXT("S47 travel: released Web resources before world cleanup")); }
  else
  { UE_LOG(LogTemp, Display, TEXT("S47 PIE: released Web resources before world cleanup")); }
 }
 Super::EndPlay(Reason);
}

void AS47Web::UpdateNightLights()
{
	if (!NightLightsState) NightLightsState = MakeShared<FS47NightLightsState>();
	FS47NightLightsState& S = *NightLightsState;
	const double Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
	UpdateDoorLeak(S, Now);
	UpdateLampsDie(S, Now);
	S.LastNow = Now;
}

void AS47Web::LitSaroLamps(TArray<FVector>& Out) const
{
	Out.Reset();
	const int32 Site = FloodSet(TEXT("site")), Field = FloodSet(TEXT("field"));
	for (const FExteriorLight& P : ExteriorLights)
		if (P.Set >= 0 && (P.Set == Site || P.Set == Field) && P.bWasOn && P.LastK >= .05f && P.Light.IsValid()) Out.Add(P.At);
}

float AS47Web::NightLampK(int32 ExteriorIndex) const
{
	return NightLightsState && NightLightsState->K.IsValidIndex(ExteriorIndex) ? NightLightsState->K[ExteriorIndex] : 1.f;
}

void AS47Web::UpdateDoorLeak(FS47NightLightsState& S, double Now)
{
	using namespace S47NightLights;
	auto HideFrom = [&S](int32 From)
	{
		for (int32 I = From; I < S.Strips.Num(); ++I)
		{
			FS47NightLightsState::FStrip& St = S.Strips[I];
			if (St.Shown == 0.f) continue;
			if (UStaticMeshComponent* M = St.Mesh.Get()) M->SetVisibility(false);
			if (URectLightComponent* L = St.Light.Get()) L->SetVisibility(false);
			St.Shown = 0.f;
		}
	};
	const float Night = 1.f - FMath::Clamp(SkyDawn, 0.f, 1.f);
	// (not in Caliche's "diner" area: the gas station stands 65 m up the road from the diner and is signed off)
	if (!DoorLeakOn() || Night < .3f || CurrentArea == TEXT("diner")) { HideFrom(0); return; }
	const FVector Eye3 = S47Three::ToThree(Eye);
	// how lit a point is (three-space), 0..1, by the room lights that reach it
	auto LitAt = [this](const FVector& P3)
	{
		const FVector At = S47Three::ToUE(P3);
		float Best = 0.f;
		auto Take = [&](const ULocalLightComponent* L, float Frac)
		{
			if (!L || !L->IsVisible() || Frac <= 0.f) return;
			const float R = FMath::Max(1.f, L->AttenuationRadius);
			const float D = float(FVector::Dist(L->GetComponentLocation(), At));
			if (D >= R) return;
			const float F = 1.f - D / R;
			Best = FMath::Max(Best, FMath::Min(1.f, Frac) * F * F * 1.6f);
		};
		for (const FFixtureLight& P : FixtureLights) if (const URectLightComponent* L = P.Light.Get()) Take(L, L->Intensity / FMath::Max(1.f, P.Lumens));
		for (const FPoolLight& P : PoolLights) if (const UPointLightComponent* L = P.Light.Get())
		{
			if (!FloodSets.IsValidIndex(P.Set)) continue;
			const FString& Key = FloodSets[P.Set].Key;
			if (Key == TEXT("annex") || Key == TEXT("lab") || Key == TEXT("hut") || Key == TEXT("cab") || Key == TEXT("motel") || Key == TEXT("diner"))
				Take(L, L->Intensity > 0.f ? 1.f : 0.f);
		}
		for (const FLabLight& P : LabLights) if (const ULocalLightComponent* L = P.Light.Get()) Take(L, L->Intensity > 0.f ? 1.f : 0.f);
		return FMath::Min(1.f, Best);
	};
	struct FCand { FVector C, N, Wide; double Width = 0, Thin = 0, FloorY = 0, Dist = 0; float Level = 0; FVector Far; };
	TArray<FCand> Cands;
	for (const FDoor& D : Doors)
	{
		if (D.Area != CurrentArea || D.bOpen || D.K > .02 || D.T0 >= 0) continue;
		const FS47WebItem* I = Item(D.Inter);
		if (!I || !I->bBox) continue;
		const FVector Mn = I->Min.ComponentMin(I->Max), Mx = I->Min.ComponentMax(I->Max), E = Mx - Mn;
		const bool bAlongX = E.X >= E.Z; // the leaf's width along three x, its thickness along z (or the other way)
		const double Wide = bAlongX ? E.X : E.Z, Thin = bAlongX ? E.Z : E.X;
		if (Thin > .35 || Wide < .6 || Wide > 2.4 || E.Y < 1.5) continue;
		FCand Cd;
		Cd.C = (Mn + Mx) * .5; Cd.FloorY = Mn.Y; Cd.Width = Wide; Cd.Thin = Thin;
		Cd.Dist = FVector::Dist2D(FVector(Eye3.X, Eye3.Z, 0), FVector(Cd.C.X, Cd.C.Z, 0));
		if (Cd.Dist > DoorNear) continue;
		const FVector N = bAlongX ? FVector(0, 0, 1) : FVector(1, 0, 0);
		const double Side = FVector::DotProduct(Eye3 - Cd.C, N);
		if (FMath::Abs(Side) < .1) continue; // standing in the doorway
		Cd.N = N * (Side > 0 ? 1.0 : -1.0); // toward the player
		Cd.Wide = bAlongX ? FVector(1, 0, 0) : FVector(0, 0, 1);
		const FVector Up(0, Cd.FloorY + 1.0 - Cd.C.Y, 0);
		Cd.Far = Cd.C - Cd.N * .9 + Up;
		Cd.Level = LeakLevel(LitAt(Cd.Far), LitAt(Cd.C + Cd.N * .9 + Up));
		if (Cd.Level <= .01f) continue;
		Cands.Add(Cd);
	}
	Cands.Sort([](const FCand& A, const FCand& B) { return A.Dist < B.Dist; });
	if (Cands.Num() > MaxDoors) Cands.SetNum(MaxDoors);
	// something on the other side: what the night's signs put there (a visit, a door tried, a body), not what is left behind
	const US47Main* Main = US47Main::Get(this);
	const TArray<FS47OmenSource>* Sources = Main && Main->IsFreeform() && Main->Omen ? &Main->Omen->Sources() : nullptr;
	const float Fade = FMath::Clamp((Night - .3f) / .4f, 0.f, 1.f);
	if (!S.StripBase.IsValid() && !Cands.IsEmpty()) S.StripBase.Reset(LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque")));
	if (!S.StripCube.IsValid() && !Cands.IsEmpty()) S.StripCube.Reset(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
	UMaterialInterface* Base = S.StripBase.Get();
	UStaticMesh* Cube = S.StripCube.Get();
	const bool bCalm = Main && Main->Flow && Main->Flow->bCalmFlash;
	for (int32 I = 0; I < Cands.Num(); ++I)
	{
		const FCand& Cd = Cands[I];
		if (!S.Strips.IsValidIndex(I))
		{
			if (S.bStripsFailed || !Base || !Cube) break;
			FS47NightLightsState::FStrip St;
			UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(this, *FString::Printf(TEXT("S47DoorLeak_%d"), I));
			M->SetupAttachment(GetRootComponent()); M->SetMobility(EComponentMobility::Movable); M->SetStaticMesh(Cube);
			M->SetCollisionEnabled(ECollisionEnabled::NoCollision); M->SetCastShadow(false); M->SetCanEverAffectNavigation(false);
			M->SetVisibleInRayTracing(false);
			UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(Base, this);
			Mid->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.02f, 0.02f, 0.02f));
			Mid->SetScalarParameterValue(TEXT("Roughness"), 1.f);
			M->SetMaterial(0, Mid); KeepMids.Add(Mid);
			M->SetVisibility(false); M->RegisterComponent();
			URectLightComponent* L = NewObject<URectLightComponent>(this, *FString::Printf(TEXT("S47DoorLeakLight_%d"), I));
			L->SetupAttachment(GetRootComponent()); L->SetMobility(EComponentMobility::Movable);
			L->SetIntensityUnits(ELightUnits::Lumens); L->SetIntensity(0.f);
			L->SetAttenuationRadius(220.f); L->SetCastShadows(false); L->SetVolumetricScatteringIntensity(0.f);
			L->SetIndirectLightingIntensity(0.f); L->SetBarnDoorAngle(80.f); L->SetBarnDoorLength(4.f);
			L->SetVisibility(false); L->RegisterComponent();
			St.Mesh = M; St.Light = L; St.Mid = Mid;
			S.Strips.Add(St);
			if (!M || !L) { S.bStripsFailed = true; break; }
		}
		FS47NightLightsState::FStrip& St = S.Strips[I];
		UStaticMeshComponent* M = St.Mesh.Get();
		URectLightComponent* L = St.Light.Get();
		if (!M || !L) continue;
		float Break = 1.f;
		if (Sources) for (const FS47OmenSource& Src : *Sources)
		{
			if (Src.bResidual || Src.bHushOnly) continue;
			Break = FMath::Min(Break, LeakBreak(FVector::Dist2D(FVector(Src.At.X, Src.At.Z, 0), FVector(Cd.Far.X, Cd.Far.Z, 0)), Now, bCalm));
		}
		const float Level = Cd.Level * Fade * Break;
		// the strip: the leaf's width less its edges, a centimetre high, out of the leaf's face on the player's side at the floor
		const FVector At3 = FVector(Cd.C.X, Cd.FloorY + .006, Cd.C.Z) + Cd.N * (Cd.Thin * .5 + .004);
		const FVector Size3 = Cd.Wide * (Cd.Width * .9) + Cd.N * .008 + FVector(0, .012, 0);
		M->SetWorldLocationAndRotation(S47Three::ToUE(At3), FRotator::ZeroRotator);
		M->SetWorldScale3D(S47Three::DirToUE(Size3).GetAbs()); // the engine cube is a metre: its scale is metres
		// the light: from the strip fanned out over the floor on the player's side
		const FVector Out = S47Three::DirToUE(Cd.N * .87 + FVector(0, -.5, 0)).GetSafeNormal();
		L->SetWorldLocationAndRotation(S47Three::ToUE(At3 + Cd.N * .01), FRotationMatrix::MakeFromXY(Out, S47Three::DirToUE(Cd.Wide)).Rotator());
		L->SetSourceWidth(float(Cd.Width * 90.0)); L->SetSourceHeight(1.f);
		if (!FMath::IsNearlyEqual(St.Shown, Level, .004f))
		{
			const FLinearColor Warm = S47Three::Hex(0xffe8c8);
			if (UMaterialInstanceDynamic* Mid = St.Mid.Get()) Mid->SetVectorParameterValue(TEXT("Emissive"), Warm * (4.f * Level));
			L->SetLightColor(Warm); L->SetIntensity(9.f * Level);
			M->SetVisibility(Level > .01f); L->SetVisibility(Level > .01f);
			St.Shown = Level;
		}
	}
	HideFrom(Cands.Num());
}

void AS47Web::UpdateLampsDie(FS47NightLightsState& S, double Now)
{
	using namespace S47NightLights;
	if (S.K.Num() != ExteriorLights.Num()) S.K.Init(1.f, ExteriorLights.Num());
	const FName Beat(TEXT("LampsDie"));
	auto End = [&S]
	{
		for (float& V : S.K) V = 1.f;
		S.ReleaseHold(); // broken off before it had happened: the night's slot back
		S.Order.Reset();
	};
	// it happened: in the ledger's memory, which is saved with the game even with s47.dread.Ledger 0, so a load never plays it again
	auto Happened = [&S, &Beat]
	{
		if (S47Dread30::On()) S47Dread30::Record(S.Night, Beat, S.Variant);
		else { S47Dread30::Live().Did(S.Night, Beat, S.Variant); }
		S.bRecorded = true;
	};
	US47Main* Main = US47Main::Get(this);
	FS47FreeformSession* F = Main && Main->IsFreeform() ? Main->Freeform.Get() : nullptr;
	if (!LampsDieOn() || !F || !F->Active())
	{
		if (S.bRunning) End();
		S.Settle = 0;
		return;
	}
	const bool bCalm = Main->Flow && Main->Flow->bCalmFlash;
	if (S.bRunning)
	{
		const double T = Now - S.Start, Before = S.LastNow - S.Start;
		if (CurrentArea != S.Area || T > LampsSecs(S.Plan) + 1.0)
		{
			if (CurrentArea == S.Area && !S.bRecorded) Happened();
			End();
			return;
		}
		for (int32 R = 0; R < S.Order.Num(); ++R)
		{
			if (!S.K.IsValidIndex(S.Order[R])) continue;
			S.K[S.Order[R]] = LampLevel(S.Plan, R, T, bCalm);
			// each one goes with the contactor's clack out there (an existing sound, far and dull)
			const double Out = R * S.Plan.Gap + .12;
			if (Before < Out && T >= Out && Main->Audio && ExteriorLights.IsValidIndex(S.Order[R]))
			{
				FS47Sound O; O.Gain = .55f; O.Rate = .7f; O.Lp = 2200.f; O.At = ExteriorLights[S.Order[R]].At;
				Main->Audio->Sfx(TEXT("switch"), O);
				// RUMBLE: lampsdie 0.2 0.12
			}
		}
		if (!S.bRecorded && T >= LampsOutAt(S.Plan)) Happened();
		if (T >= LampsSecs(S.Plan)) End();
		return;
	}
	// waiting for its moment: out in the yard (SARO's site lamps or the field station's, never the town's, the motel's or the gas
	// station's), on foot, at least three lamps lit about the player and one of them near, for SettleSecs
	const int32 Site = FloodSet(TEXT("site")), Field = FloodSet(TEXT("field"));
	const FVector Camera = S47Three::ToThree(Eye);
	TArray<TPair<double, int32>>& Lit = S.Lit;
	Lit.Reset();
	double Nearest = 1e9;
	for (int32 I = 0; I < ExteriorLights.Num(); ++I)
	{
		const FExteriorLight& P = ExteriorLights[I];
		if ((P.Set != Site && P.Set != Field) || P.Set < 0 || !P.bWasOn || P.LastK < .05f || !P.Light.IsValid()) continue;
		const double D = FVector::Dist(Camera, P.At);
		if (D > LampReach) continue;
		Lit.Add({ D, I }); Nearest = FMath::Min(Nearest, D);
	}
	const bool bInPlace = Lit.Num() >= MinLamps && Nearest < NearestWithin && Main->World && !Main->World->bDriving && !F->InTutorial();
	if (!bInPlace) { S.Settle = 0; return; }
	S.Settle += S.LastNow >= 0 ? FMath::Clamp(Now - S.LastNow, 0.0, .5) : 0.0;
	if (S.Settle < SettleSecs || Now < S.NextAsk) return;
	S.NextAsk = Now + AskEvery;
	const int32 Night = FS47FreeformSession::NightOf(F->Clock());
	const double Hour = FS47Happenings::NightHour(F->Clock());
	const int32 TakenOn = F->Aftermath ? F->Aftermath->TakenOn() : 0;
	const bool bLedger = S47Dread30::On();
	int32 Variant = Night % 2;
	// not twice a night (this session, or before a load: the ledger's memory), and never on the night the lights failed toward the player
	bool bHadTonight = S.LastNight == Night;
	for (const S47Dread30::FDone& X : S47Dread30::Live().Done) bHadTonight |= X.Night == Night && X.Beat == Beat;
	const FS47NightOperator* Op = F->IndoorDread ? F->IndoorDread->NightOp() : nullptr;
	const bool bLightsTonight = Op && (Op->LightsRunning() || Op->LightsNight() == Night);
	if (!S47Dread30::Allow(OwnGate(F->Seed(), Night, Hour, TakenOn, bHadTonight ? Night : 0, bLedger, bLightsTonight), bLedger, [&] { return S47Dread30::Want(*F, Beat, Variant); })) return;
	Lit.Sort([](const TPair<double, int32>& A, const TPair<double, int32>& B) { return A.Key > B.Key; });
	if (Lit.Num() > 8) Lit.RemoveAt(0, Lit.Num() - 8); // the eight about the player; the farthest of them first
	S.Order.Reset();
	for (const TPair<double, int32>& L : Lit) S.Order.Add(L.Value);
	S.Variant = FMath::Max(0, Variant);
	S.Plan = PlanFor(S.Order.Num(), F->Seed(), Night, S.Variant % 2);
	S.Night = Night; S.LastNight = Night; S.Area = CurrentArea;
	S.Start = Now; S.bRunning = true; S.bRecorded = false; S.Settle = 0;
	S47Dread30::Reserve(Beat);
	UE_LOG(LogTemp, Display, TEXT("S47: lamps die toward the player: %d lamps, night %d, variant %d, %.1f s apart, dark %.0f s"), S.Order.Num(), Night, S.Variant, S.Plan.Gap, S.Plan.Hold);
}

// ---------- self test ----------

bool S47NightLights::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&](bool b, const FString& What) { Lines.Add(FString::Printf(TEXT("%s night lights: %s"), b ? TEXT("PASS") : TEXT("FAIL"), *What)); bOk &= b; };

	// NightPools
	Check(PoolNight(0.f, false) == 0.f && PoolNight(.5f, false) == 0.f && PoolBounce(0.f) == 1.f && PoolReach(0.f) == 1.f && PoolBarn(70.f, 0.f) == 70.f,
		TEXT("s47.look.NightPools 0 (and by day): bounce, reach and barn door exactly as built"));
	Check(PoolNight(0.f, true) == 1.f && PoolNight(1.f, true) == 0.f && FMath::IsNearlyEqual(.52f * PoolBounce(1.f), .25f, .005f) && FMath::IsNearlyEqual(PoolReach(1.f), .7f)
		&& FMath::IsNearlyEqual(PoolBarn(70.f, 1.f), 50.f) && FMath::IsNearlyEqual(PoolBarn(40.f, 1.f), 40.f),
		TEXT("at night the bounce 0.52 -> 0.25, the reach 70 %, the barn door 70 -> 50 degrees (never wider than built)"));

	// TiredTubes: never over three dips a second, more near danger, a calm sag never a blink
	{
		bool bRate = true, bCalmSmooth = true, bCalmShallow = true;
		int32 Calm0 = 0, Near1 = 0;
		for (uint32 Seed : { 3u, 77u, 9001u })
		{
			for (int32 Pass = 0; Pass < 2; ++Pass)
			{
				const double Danger = Pass ? 1.0 : 0.0;
				double LastStart = -10;
				bool bWasDown = false;
				for (double T = 0; T < 600.0; T += 1.0 / 240.0)
				{
					const float L = StutterLevel(T, Seed, Danger, false);
					const bool bDown = L < .6f;
					if (bDown && !bWasDown)
					{
						if (T - LastStart < MinDipGap - .01) bRate = false;
						LastStart = T;
						(Pass ? Near1 : Calm0) += 1;
					}
					bWasDown = bDown;
				}
				float Prev = StutterLevel(0, Seed, Danger, true);
				for (double T = 0; T < 300.0; T += 1.0 / 60.0)
				{
					const float L = StutterLevel(T, Seed, Danger, true);
					bCalmSmooth &= FMath::Abs(L - Prev) < .06f;
					bCalmShallow &= L >= .59f;
					Prev = L;
				}
			}
		}
		Check(bRate, TEXT("a tired tube's dips are at least 0.34 s apart: never over three a second"));
		Check(Calm0 >= 3 * 10 && Near1 > Calm0 * 2, FString::Printf(TEXT("it stutters now and then when all is quiet (%d dips in 30 min) and far more often near danger (%d)"), Calm0, Near1));
		Check(bCalmSmooth && bCalmShallow, TEXT("Flashing images: SLOW FADES: a tired tube only sags, slowly, never below 60 %"));
		bool bIgn = true, bIgnCalm = true;
		for (uint32 Seed : { 5u, 61u })
		{
			const double Len = IgniteSecs(Seed, .5);
			bIgn &= Len >= 1.4 && Len <= 3.8 && IgniteLevel(Len, Seed, .5, false) == 1.f && IgniteLevel(.01, Seed, .5, false) == 0.f;
			float Prev = 0.f;
			for (double T = 0; T <= Len; T += 1.0 / 60.0) { const float L = IgniteLevel(T, Seed, .5, true); bIgnCalm &= L >= Prev - 1e-4f; Prev = L; }
		}
		Check(bIgn && bIgnCalm, TEXT("a tired tube strikes slowly (1.4-3.8 s, dark then weak blinks then a dim warm-up); with calm flashes one smooth rise"));
		// HORROR-CRIT3-20261203 (s47.lamps.TubesLie): the stutter is no meter: the same with the threat at 0 or 1; it has spells of its own
		{
			bool bDeaf = true; int32 Spell = 0, Still = 0, Steps = 0; float LieDips = 0, QuietDips = 0;
			for (uint32 Seed : { 3u, 77u, 9001u })
				for (double T = 0; T < 1800.0; T += 0.25)
				{
					const double D0 = TubeDanger(true, T, Seed, 0.0), D1 = TubeDanger(true, T, Seed, 1.0);
					bDeaf &= D0 == D1 && D0 >= 0.0 && D0 <= 1.0;
					Spell += D0 > .6 ? 1 : 0; Still += D0 == 0.0 ? 1 : 0; ++Steps;
					LieDips += StutterLevel(T, Seed, D0, false) < .6f ? 1.f : 0.f; QuietDips += StutterLevel(T, Seed, 0.0, false) < .6f ? 1.f : 0.f;
				}
			const IConsoleVariable* LieCv = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.lamps.TubesLie"));
			Check(bDeaf && Spell > Steps / 40 && Still > Steps / 2 && LieDips > QuietDips && TubeDanger(false, 5.0, 3u, .7) == .7 && LieCv && LieCv->GetInt() == 1,
				FString::Printf(TEXT("tubes lie: the stutter never reads the threat (the same at 0 and 1); bad spells of its own (%d of %d steps), mostly still (%d); s47.lamps.TubesLie default 1, 0 the threat as before"), Spell, Steps, Still));
		}
		FTiredTube Tube;
		const float First = Tube.Apply(10.0, 1.f, 1.f, 7u, 0.0, false);
		Tube.Apply(11.0, 0.f, 0.f, 7u, 0.0, false);
		const float Strike = Tube.Apply(12.0, 1.f, 1.f, 7u, 0.0, false);
		const float Done = Tube.Apply(12.0 + IgniteSecs(7u, 0.0) + .01, 1.f, .8f, 7u, 0.0, false);
		Check(First > .1f && Strike == 0.f && Done <= .8f, TEXT("a tired tube: lit at first sight (no strike on a load), dark at the start of a strike after a second off, then the ordinary level with its stutter"));
	}

	// DoorLeak
	Check(LeakLevel(0.f, 0.f) == 0.f && LeakLevel(1.f, 0.f) == 1.f && LeakLevel(.5f, 1.f) == 0.f && LeakBreak(5.0, 0.0) == 1.f && LeakBreak(0.0, .3) < .35f
		&& FMath::IsNearlyEqual(LeakBreak(.9, .1, true), LeakBreak(.9, .4, true)) && LeakBreak(0.0, .3, true) >= .2f,
		TEXT("a line under a door only when the far side is lit and the near side is darker; it all but goes while something stands behind it"));

	// ShadowFirst
	Check(LeadFor(1.5, 1.0, 1.0, 5.0) == 0.0 && LeadFor(1.5, -1.0, 0.0, 5.0) == 0.0 && LeadFor(.1, 1.0, 0.0, 5.0) == 0.0 && LeadFor(1.5, 1.0, 0.0, 40.0) == 0.0
		&& FMath::IsNearlyEqual(LeadFor(1.5, 1.0, 0.0, 5.0), LeadMetres) && InViewWeight(1.0) == 1.0 && InViewWeight(0.0) == 0.0,
		TEXT("the shadow leads only a body coming toward the player out of view (in view, going away, standing, far: none)"));

	// LampsDie
	{
		const FLampsPlan P = PlanFor(5, 1234, 14, 0), P1 = PlanFor(5, 1234, 14, 1);
		bool bOrder = true, bBack = true, bCalmFade = true;
		for (int32 R = 0; R + 1 < P.Count; ++R)
		{
			const double T = R * P.Gap + .5; // the R-th is out, the next is still on
			bOrder &= LampLevel(P, R, T, false) == 0.f && LampLevel(P, R + 1, T, false) == 1.f;
		}
		for (int32 R = 0; R < P.Count; ++R) bOrder &= LampLevel(P, R, LampsOutAt(P), false) == 0.f && LampLevel(P, R, -1.0, false) == 1.f;
		for (int32 R = 0; R < P.Count; ++R) bBack &= LampLevel(P, R, LampsSecs(P) + .01, false) == 1.f && LampLevel(P1, R, LampsSecs(P1) + .01, false) == 1.f;
		bBack &= LampLevel(P1, P1.Count - 1, LampsOutAt(P1) + P1.Hold + 5.5, false) == 1.f && LampLevel(P1, 0, LampsOutAt(P1) + P1.Hold + 5.5, false) == 0.f;
		float Prev = 1.f;
		for (double T = 0; T < .7; T += 1.0 / 60.0) { const float L = LampLevel(P, 0, T, true); bCalmFade &= L <= Prev + 1e-4f; Prev = L; }
		Check(bOrder, TEXT("the yard lamps go out one by one, the farthest first, and all are out together"));
		Check(bBack && P.Hold >= 22.0 && P.Hold <= 36.0, TEXT("after 22-36 s of nothing they strike again slowly and are as they were (variant 1: the nearest alone first)"));
		Check(bCalmFade, TEXT("with calm flashes a lamp fades out, never catches"));
		int32 Drawn = 0;
		bool bGates = true;
		for (int32 Seed = 1; Seed <= 300; ++Seed) Drawn += OwnGate(Seed, 14, 23.0, 0, 0, false) ? 1 : 0;
		bGates &= !OwnGate(1, 25, 23.0, 0, 0, true) && !OwnGate(1, 27, 23.0, 0, 0, true) && !OwnGate(1, 14, 23.0, 14, 0, true) && !OwnGate(1, 15, 23.0, 14, 0, true)
			&& !OwnGate(1, 14, 21.5, 0, 0, true) && !OwnGate(1, 11, 23.0, 0, 0, true) && !OwnGate(1, 14, 23.0, 0, 14, true) && OwnGate(1, 14, 23.0, 0, 0, true)
			&& !OwnGate(1, 14, 23.0, 0, 0, true, true);
		Check(bGates && Drawn > 25 && Drawn < 90, FString::Printf(TEXT("the lamps' own gates: from night 12, 22:00-05:00, never 25, 27, a taking's night or the night after, once a night; ledger off: one night in six (%d of 300)"), Drawn));
		const S47Dread30::FDef* Def = S47Dread30::DefOf(FName(TEXT("LampsDie")));
		Check(Def && Def->MustWeeks == 0 && !Def->bConsequence && Def->MinNight == MinNight && S47Dread30::BeatOn(FName(TEXT("LampsDie"))) == LampsDieOn(),
			TEXT("LampsDie is a free beat of the dread ledger, in the build exactly while s47.lamps.ApproachDie is on (0: never planned)"));
	}
	return bOk;
}
