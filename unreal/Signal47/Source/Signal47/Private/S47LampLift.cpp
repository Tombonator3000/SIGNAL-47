#include "S47LampLift.h"
#include "S47SaroHero.h"

#include "Components/LocalFogVolumeComponent.h"
#include "Components/LocalLightComponent.h"
#include "Components/MaterialBillboardComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "NiagaraComponent.h"
#include "S47Atmos.h"
#include "S47FxPass.h"
#include "S47Graphics.h"
#include "S47Props.h"
#include "S47SaroLight.h"
#include "S47Web.h"
#include "S47TownLevel.h"
#include "UObject/UObjectIterator.h"
#include "UObject/WeakObjectPtrTemplates.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47LampLift, Log, All);

// LAMP-LIFT-20261125: see S47LampLift.h.
namespace S47LampLiftLocal
{
	TAutoConsoleVariable<int32> CvOn(TEXT("s47.look.LampLift"), 1,
		TEXT("LAMP-LIFT-20261125 (Tom 25 Nov: the lamps look glued on, «a weak cone of fog in the light»): 1 the practical lamps near the eye scatter in the night air (a soft cone under a street head, a ball round a wall pack), their heads get a soft halo, the police bar flashes onto the ground and the air, the headlights' beams show; the global fog and the star sky untouched. 0: exactly as before."));
	TAutoConsoleVariable<int32> CvGas(TEXT("s47.look.LampLiftGas"), 1,
		TEXT("LAMP-LIFT: 1 the gas station's canopy lights take part, the air only (its look is signed off: no halo, no light changed but its scattering); 0 the canopy as before. Needs s47.look.LampLift."));
	TAutoConsoleVariable<float> CvReach(TEXT("s47.look.LampLiftReach"), 60.f,
		TEXT("LAMP-LIFT: metres from the eye within which a lamp scatters more (faded over the last 15 m)."));
	TAutoConsoleVariable<int32> CvMax(TEXT("s47.look.LampLiftMax"), 24,
		TEXT("LAMP-LIFT: at most this many lamps lifted at once, the nearest first."));
	TAutoConsoleVariable<float> CvEvery(TEXT("s47.look.LampLiftEvery"), .25f,
		TEXT("LAMP-LIFT: seconds between the lamps' distance checks (the light list is found again every 2 s)."));
	TAutoConsoleVariable<float> CvStreet(TEXT("s47.look.LampLiftStreet"), 3.f,
		TEXT("LAMP-LIFT: a street or yard cobra head's volumetric scattering in the reach at night (it had 0 since M6; no volumetric shadow)."));
	TAutoConsoleVariable<float> CvWall(TEXT("s47.look.LampLiftWall"), 3.f,
		TEXT("LAMP-LIFT: a wall pack's, porch's or yard lamp's volumetric scattering in the reach at night (they had .3 to .6)."));
	TAutoConsoleVariable<float> CvGasMul(TEXT("s47.look.LampLiftGasMul"), 5.f,
		TEXT("LAMP-LIFT: the canopy lights' own scattering (their 'haze' in town.json, .2 to .6) times this, with s47.look.LampLiftGas."));
	TAutoConsoleVariable<float> CvBar(TEXT("s47.look.LampLiftBar"), 6.f,
		TEXT("LAMP-LIFT: the police light bar's beams' volumetric scattering (1.2 before; its lamps without a beam get half)."));
	TAutoConsoleVariable<float> CvHead(TEXT("s47.look.LampLiftHead"), 3.f,
		TEXT("LAMP-LIFT: the sheriff's and the deputy's cars' headlights' volumetric scattering in the reach at night (0 before)."));
	TAutoConsoleVariable<float> CvHeadGain(TEXT("s47.look.LampLiftHeadGain"), 3.f,
		TEXT("LAMP-LIFT: the truck's headlights' volumetric scattering times this (.8 without the night haze before: 1.2)."));
	TAutoConsoleVariable<float> CvHalo(TEXT("s47.look.LampLiftHalo"), 0.f,
		TEXT("LAMP-LIFT: a cobra head's halo near the lamp, its centre's share of the bowl's glow, at least what it has (.04 before; 0 keeps it: FX-LIFT-R2, round 1's .12 read as a large flat orange disc; the lit air round the head is its glow now)."));
	TAutoConsoleVariable<float> CvHaloSize(TEXT("s47.look.LampLiftHaloSize"), 1.f,
		TEXT("LAMP-LIFT: a cobra head's halo wider by this (1.1 m before)."));
	TAutoConsoleVariable<float> CvWallHalo(TEXT("s47.look.LampLiftWallHalo"), 0.f,
		TEXT("LAMP-LIFT: a wall pack's, station lamp's or porch's own halo, its centre's share of the lens's glow (0: none)."));
	TAutoConsoleVariable<float> CvWallHaloSize(TEXT("s47.look.LampLiftWallHaloSize"), .55f,
		TEXT("LAMP-LIFT: that halo's width in metres."));
	TAutoConsoleVariable<float> CvHaloReach(TEXT("s47.look.LampLiftHaloReach"), 220.f,
		TEXT("LAMP-LIFT: metres from the eye within which a wall lamp's halo is drawn."));
	TAutoConsoleVariable<float> CvBarHalo(TEXT("s47.look.LampLiftBarHalo"), .05f,
		TEXT("LAMP-LIFT: the police bar's lens halo, its centre's share of the lens's flash."));
	TAutoConsoleVariable<float> CvBarHaloSize(TEXT("s47.look.LampLiftBarHaloSize"), .9f,
		TEXT("LAMP-LIFT: the police bar's lens halo's width in metres."));
	TAutoConsoleVariable<int32> CvMotes(TEXT("s47.look.LampLiftMotes"), 3,
		TEXT("LAMP-LIFT: dust motes drifting in the cones of this many of the nearest street and yard heads (NS_S47_BeamDust, the flashlight's, at its Low count); 0 none."));
	TAutoConsoleVariable<float> CvMoteReach(TEXT("s47.look.LampLiftMoteReach"), 30.f,
		TEXT("LAMP-LIFT: metres from the eye within which a head's cone has motes."));
	TAutoConsoleVariable<float> CvMoteK(TEXT("s47.look.LampLiftMoteK"), .45f,
		TEXT("LAMP-LIFT: the motes' strength (0 to 1: their tint's opacity is .55 of it)."));
	TAutoConsoleVariable<float> CvBarWash(TEXT("s47.look.LampLiftBarWash"), 160.f,
		TEXT("LAMP-LIFT: candelas of the low shadowless wash under each half of the police bar at a full flash (the car and the ground round it go red and blue); 0 none."));

	// FX-LIFT-R2-20261125: the lit air itself. Round 1's pictures showed no cone under any lamp: the night's height fog is far too thin
	// (about .004) for any scattering to read, whatever the lamp's own. So the nearest lamps get a small local fog volume of their own,
	// voxelised into the volumetric fog and lit by nothing but that lamp's scattering (no emissive): the cone stands where the spot
	// shines (the volume is a sphere down the beam, from just over the head to the ground), the sky away from the lamps untouched.
	TAutoConsoleVariable<int32> CvAir(TEXT("s47.look.LampLiftAir"), 8,
		TEXT("FX-LIFT-R2: this many of the nearest lit lamps (street heads, wall packs, the canopy, the police bars, the cars' and the truck's headlights) get a soft pocket of air in their light, so the cone shows; 0 none (round 1)."));
	TAutoConsoleVariable<float> CvAirK(TEXT("s47.look.LampLiftAirK"), .03f,
		TEXT("FX-LIFT-R2: a lamp pocket's radial extinction per metre at its centre (thins to 0 at its rim); with the lamp's own scattering this is how much the cone shows."));
	TAutoConsoleVariable<float> CvAirReach(TEXT("s47.look.LampLiftAirReach"), 60.f,
		TEXT("FX-LIFT-R2: metres from the eye within which a lamp has its pocket (faded over the last 10 m)."));
	TAutoConsoleVariable<float> CvAirSize(TEXT("s47.look.LampLiftAirSize"), 1.f,
		TEXT("FX-LIFT-R2: the pockets' size, times (a street head's is 4.5 m round, a wall pack's 2.5, a headlight's 11, the canopy's as wide as its roof)."));
	TAutoConsoleVariable<float> CvAirPhase(TEXT("s47.look.LampLiftAirPhase"), .45f,
		TEXT("FX-LIFT-R2: the pockets' phase g (forward scattering: the cone brightest looking toward the lamp)."));
	// TOMTEST-20261125 (Tom, 0.9.208 at night): «car headlights must not have the fog effect while driving, only when standing still»;
	// and at the Alderete farm the yard's flood by the barn drew a big solid white ball of lit air ("for mye og må justeres ned").
	TAutoConsoleVariable<int32> CvAirCarStill(TEXT("s47.look.LampLiftAirCarStill"), 1,
		TEXT("TOMTEST-20261125: 1 a headlight's pocket of air, and its lift in scattering (the truck's s47.look.LampLiftHeadGain, the patrol cars' s47.look.LampLiftHead), fade out while its car moves and back in when it stands; 0 as before (always on)."));
	TAutoConsoleVariable<float> CvAirCarStillSpeed(TEXT("s47.look.LampLiftAirCarStillSpeed"), 1.5f,
		TEXT("TOMTEST-20261125: m/s over which a car counts as moving (it counts as standing again under .6 of it)."));
	TAutoConsoleVariable<float> CvAirCarStillFade(TEXT("s47.look.LampLiftAirCarStillFade"), .5f,
		TEXT("TOMTEST-20261125: seconds the headlights' air takes to fade out as the car moves off, and back in as it stops."));
	TAutoConsoleVariable<int32> CvAirFlat(TEXT("s47.look.LampLiftAirFlat"), 1,
		TEXT("TOMTEST-20261125: 1 a bare bulb's (point lamp's) and the farm's lamps' pockets sink so their top stands only s47.look.LampLiftAirTop over the lamp (no ball round the bulb), no pocket's centre over its lamp, a point lamp's pocket no denser than s47.look.LampLiftAirPointMax, and the farm's lamps on their own lower shares (s47.look.LampLiftAirFarm, s47.look.LampLiftFarm); 0 as before."));
	TAutoConsoleVariable<float> CvAirTop(TEXT("s47.look.LampLiftAirTop"), .5f,
		TEXT("TOMTEST-20261125: metres a sunk pocket's top stands over its lamp (s47.look.LampLiftAirFlat)."));
	TAutoConsoleVariable<float> CvAirPointMax(TEXT("s47.look.LampLiftAirPointMax"), .03f,
		TEXT("TOMTEST-20261125: a point lamp's pocket's radial extinction at most this per metre (s47.look.LampLiftAirFlat; a wall lamp's was .09)."));
	TAutoConsoleVariable<float> CvAirFarm(TEXT("s47.look.LampLiftAirFarm"), .25f,
		TEXT("TOMTEST-20261125: the farm's lamps' (the yard's 950 cd flood, the barn's bulb, the house lamp) share of s47.look.LampLiftAirK (they had a wall pack's 3; s47.look.LampLiftAirFlat)."));
	TAutoConsoleVariable<float> CvFarm(TEXT("s47.look.LampLiftFarm"), 1.5f,
		TEXT("TOMTEST-20261125: the farm's lamps' volumetric scattering in the reach at night, at most (a wall lamp's s47.look.LampLiftWall before; s47.look.LampLiftAirFlat)."));
	// FX-LOOSE-20261125 (2): Caliche's Main Street showed no change at the sweep's camera: most of its heads stand beyond the 60 m reach,
	// and only the 8 nearest lamps had pockets, some of them behind the eye. The town's street heads reach further, and lamps the camera
	// looks at go first (the count cap kept).
	TAutoConsoleVariable<float> CvAirTownReach(TEXT("s47.look.LampLiftAirTownReach"), 120.f,
		TEXT("FX-LOOSE-20261125: metres from the eye within which Caliche's street heads (S47Exterior_Caliche*) are lifted and have their pocket of air (the other lamps keep s47.look.LampLiftReach and s47.look.LampLiftAirReach); 0 as before."));
	TAutoConsoleVariable<int32> CvAirView(TEXT("s47.look.LampLiftAirView"), 1,
		TEXT("FX-LOOSE-20261125: 1 the pockets of air go first to the lamps whose pocket is in the camera's view cone (nearest first), then to those behind; the count cap s47.look.LampLiftAir kept. 0 as before (nearest first)."));
	TAutoConsoleVariable<float> CvAirViewCone(TEXT("s47.look.LampLiftAirViewCone"), 65.f,
		TEXT("FX-LOOSE-20261125: the half-angle in degrees of the view cone s47.look.LampLiftAirView prefers (the pocket's own radius widens it)."));
	// FX-LOOSE-20261125 (3): the pockets were tuned on High only. A local fog volume is voxelised into the volumetric fog only while that
	// is on: with r.VolumetricFog 0 (Low, Very Low: Fog Off) or r.LocalFogVolume.RenderIntoVolumetricFog 0 the engine draws it in its own
	// pass, where a pocket's dense height mode (8 per metre) is a solid ball. So: none at all there, made or drawn; fewer with the reduced
	// effects (Medium); and each pocket's density clamped per fog tier.
	TAutoConsoleVariable<int32> CvAirTier(TEXT("s47.look.LampLiftAirTier"), 1,
		TEXT("FX-LOOSE-20261125: 1 the pockets of air follow the graphics level: none without volumetric fog (Fog Off, r.VolumetricFog 0, or local fog volumes not rendered into it), at most s47.look.LampLiftAirReduced with Effects reduced (Medium), their density clamped per fog tier. 0 as before (only the menu's Fog Off hides them)."));
	TAutoConsoleVariable<int32> CvAirReduced(TEXT("s47.look.LampLiftAirReduced"), 4,
		TEXT("FX-LOOSE-20261125: at most this many pockets of air with the graphics menu's Effects reduced (Medium) (s47.look.LampLiftAirTier)."));
	// FX-LOOSE-20261125 (review): with the view first and more lamps in reach than the cap, turning the camera handed the pockets to other
	// lamps at every check, and a pocket's density was set at once: one near the cone's edge popped. A lamp that has a pocket keeps it
	// until another beats it clearly, and a pocket fades in and out when its lamp gains or loses it.
	TAutoConsoleVariable<int32> CvAirHold(TEXT("s47.look.LampLiftAirHold"), 1,
		TEXT("FX-LOOSE-20261125: 1 a lamp that has a pocket of air keeps it until another beats it clearly (counted 20 % nearer, its view cone 15 degrees wider), and keeps its own slot; 0 as before (the order at each check)."));
	TAutoConsoleVariable<float> CvAirFade(TEXT("s47.look.LampLiftAirFade"), .4f,
		TEXT("FX-LOOSE-20261125: seconds a pocket of air takes to fade in when its lamp gains it and out when it loses it (a new lamp takes a slot once it has faded out); 0 at once, as before."));
	bool FlatOn() { return CvAirFlat.GetValueOnGameThread() != 0; }
	bool CarStillOn() { return CvAirCarStill.GetValueOnGameThread() != 0; }
	bool IsFarmLamp(const FString& Name) { return Name.StartsWith(TEXT("S47FarmLight")); }
	// a headlight's car moving or standing: its position over a tenth of a second at least, each frame; Still 1 standing, 0 moving
	struct FMove { FVector Last = FVector::ZeroVector; bool bHas = false, bMoving = false; float Still = 1.f, AccD = 0.f, AccT = 0.f; double SeenAt = 0; };
	TMap<TWeakObjectPtr<ULocalLightComponent>, FMove> Moves;
	double MovesAt = -1;
	float TruckStill = 1.f; // the truck's headlights' (their scattering is the truck's own, S47LampLift::HeadScatter)
	// pure: a car's moving state from its speed (m/s), with the step down under .6 of the limit
	bool MovingNow(bool bWas, float SpeedMs, float LimitMs) { return bWas ? SpeedMs > LimitMs * .6f : SpeedMs > LimitMs; }
	float StillOf(const ULocalLightComponent* L)
	{
		if (!L || !CarStillOn()) return 1.f;
		const FMove* Mv = Moves.Find(TWeakObjectPtr<ULocalLightComponent>(const_cast<ULocalLightComponent*>(L)));
		return Mv ? Mv->Still : 1.f;
	}
	void WatchMove(ULocalLightComponent* L, double Now) { if (L && CarStillOn()) Moves.FindOrAdd(L).SeenAt = Now; }
	void StepMoves(double Now)
	{
		const double Dt = MovesAt < 0 || Now < MovesAt ? 0.0 : FMath::Min(Now - MovesAt, 1.0);
		MovesAt = Now;
		if (!CarStillOn()) { Moves.Reset(); TruckStill = 1.f; return; }
		const float Limit = FMath::Max(.1f, CvAirCarStillSpeed.GetValueOnGameThread());
		const float Rate = 1.f / FMath::Max(.05f, CvAirCarStillFade.GetValueOnGameThread());
		float Truck = 1.f;
		for (auto It = Moves.CreateIterator(); It; ++It)
		{
			ULocalLightComponent* L = It->Key.Get();
			if (!L || Now - It->Value.SeenAt > 3.0) { It.RemoveCurrent(); continue; }
			FMove& Mv = It->Value;
			const FVector P = L->GetComponentLocation();
			if (!Mv.bHas) { Mv.bHas = true; Mv.Last = P; continue; }
			Mv.AccD += float(FVector::Dist(P, Mv.Last)) / 100.f; Mv.AccT += float(Dt); Mv.Last = P;
			if (Mv.AccT >= .1f) { Mv.bMoving = MovingNow(Mv.bMoving, Mv.AccD / Mv.AccT, Limit); Mv.AccD = Mv.AccT = 0.f; }
			Mv.Still = FMath::FInterpConstantTo(Mv.Still, Mv.bMoving ? 0.f : 1.f, float(Dt), Rate);
			if (L->ComponentHasTag(S47Atmos::BeamTag)) Truck = FMath::Min(Truck, Mv.Still);
		}
		TruckStill = Truck;
	}
	// (K the pocket's fade, 0 to 1, toward Target: 1 while its lamp has it, 0 once it lost it; FX-LOOSE-20261125)
	struct FAir { TWeakObjectPtr<ULocalFogVolumeComponent> F; TWeakObjectPtr<ULocalLightComponent> L; float Ext0 = 0.f; float K = 0.f, Target = 0.f; bool bHead = false; };
	TArray<FAir> Airs;
	int32 AirsNow = 0;
	double FadedAt = -1;
	// a pocket's density with its fade and a headlight's car's stillness, each frame (the pockets are placed a few times a second)
	void ShowAir(FAir& A, float Still)
	{
		ULocalFogVolumeComponent* F = A.F.Get();
		if (!F) return;
		const ULocalLightComponent* L = A.L.Get();
		const bool bTamed = A.bHead && L && L->ComponentHasTag(S47Atmos::BeamTag) && S47Atmos::GroundHeadTamed();
		const float Ext = bTamed ? 0.f : A.Ext0 * A.K * Still;
		if (!FMath::IsNearlyEqual(F->RadialFogExtinction, Ext, .0005f)) F->SetRadialFogExtinction(Ext);
		const bool bShow = !bTamed && A.K > .001f && !(A.bHead && Still <= .01f);
		if (F->IsVisible() != bShow) F->SetVisibility(bShow);
	}
	// whether a lamp has a pocket now (not one fading out)
	bool HeldNow(const ULocalLightComponent* L)
	{
		for (const FAir& A : Airs) if (A.Target > 0.f && A.L.Get() == L) return true;
		return false;
	}
	// each frame: every pocket fades toward its target; one faded out is free for another lamp
	void FadeAirs(double Now)
	{
		const float Dt = FadedAt < 0 || Now < FadedAt ? 0.f : float(FMath::Min(Now - FadedAt, 1.0));
		FadedAt = Now;
		const float FadeS = FMath::Max(0.f, CvAirFade.GetValueOnGameThread());
		for (FAir& A : Airs)
		{
			A.K = S47LampLift::AirFadeStep(A.K, A.Target, Dt, FadeS);
			if (A.Target <= 0.f && A.K <= 0.f) A.L.Reset();
			ShowAir(A, A.bHead ? StillOf(A.L.Get()) : 1.f);
		}
	}
	struct FAirWant { ULocalLightComponent* L; S47LampLift::EKind Kind; float Dist; float Reach = 0.f; bool bView = true; float Rank = 0.f; };
	// the pockets' tier as the graphics have it (FX-LOOSE-20261125: S47LampLift::AirTierFor), the last one asked (logs)
	S47LampLift::FAirTier TierNow;
	int32 TierFog = -1, TierEffects = -1;
	float AirRadiusM(S47LampLift::EKind K)
	{
		switch (K)
		{
		case S47LampLift::EKind::Street: return 4.5f;
		case S47LampLift::EKind::Gas: return 7.f;
		case S47LampLift::EKind::Bar: return 4.f;
		case S47LampLift::EKind::Head: return 11.f;
		default: return 2.5f;
		}
	}
	// each kind's share of s47.look.LampLiftAirK (round-2 pictures: a 700 cd yard head's cone glares at the full value, a 35 cd wall pack
	// shows nothing at it; the canopy's and the headlights' pockets are wide)
	float AirShare(S47LampLift::EKind K)
	{
		switch (K)
		{
		case S47LampLift::EKind::Street: return .35f;
		case S47LampLift::EKind::Wall: return 3.f;
		case S47LampLift::EKind::Gas: return .35f;
		case S47LampLift::EKind::Bar: return 2.f;
		case S47LampLift::EKind::Head: return .8f;
		default: return 1.f;
		}
	}
	void HideAir()
	{
		for (FAir& A : Airs)
		{
			A.K = A.Target = 0.f; A.L.Reset();
			if (ULocalFogVolumeComponent* F = A.F.Get(); F && F->IsVisible()) F->SetVisibility(false);
		}
		AirsNow = 0;
	}
	void StepAir(UWorld* World, const FVector& EyeUE, float Night, TArray<FAirWant>& Wants, const S47LampLift::FAirTier& Tier)
	{
		const int32 Want = FMath::Min(FMath::Clamp(CvAir.GetValueOnGameThread(), 0, 16), Tier.MaxCount);
		AirsNow = 0;
		if (Want <= 0 || Night <= .01f) { HideAir(); return; }
		// (FX-LOOSE-20261125: those in the camera's view first when s47.look.LampLiftAirView; each by its own reach, town heads further; a lamp
		// that has a pocket counted 20 % nearer with s47.look.LampLiftAirHold)
		const bool bHold = CvAirHold.GetValueOnGameThread() != 0;
		for (FAirWant& W : Wants) W.Rank = S47LampLift::AirRank(W.Dist, HeldNow(W.L), bHold);
		Wants.Sort([](const FAirWant& A, const FAirWant& B) { return A.bView != B.bView ? A.bView : A.Rank < B.Rank; });
		TArray<const FAirWant*> Picks;
		for (const FAirWant& W : Wants)
		{
			if (Picks.Num() >= Want) break;
			if (W.Dist > W.Reach || !W.L || !W.L->IsVisible() || W.L->Intensity <= 0.f) continue;
			Picks.Add(&W);
		}
		// each picked lamp keeps its own slot; a new one takes a slot that has faded out (or a new slot, up to twice the count: the ones
		// fading out still hold theirs), else it waits for the next check
		TArray<int32> SlotOf; SlotOf.Init(INDEX_NONE, Picks.Num());
		TArray<bool> Taken; Taken.Init(false, Airs.Num());
		for (int32 P = 0; P < Picks.Num(); ++P)
			for (int32 I = 0; I < Airs.Num(); ++I) if (!Taken[I] && Airs[I].L.Get() == Picks[P]->L) { SlotOf[P] = I; Taken[I] = true; break; }
		const int32 MaxSlots = FMath::Min(32, Want * 2);
		for (int32 P = 0; P < Picks.Num(); ++P)
		{
			if (SlotOf[P] != INDEX_NONE) continue;
			for (int32 I = 0; I < Airs.Num(); ++I)
				if (!Taken[I] && (!Airs[I].L.IsValid() || (Airs[I].Target <= 0.f && Airs[I].K <= .001f))) { SlotOf[P] = I; Taken[I] = true; break; }
			if (SlotOf[P] == INDEX_NONE && Airs.Num() < MaxSlots) { SlotOf[P] = Airs.AddDefaulted(); Taken.Add(true); }
		}
		AActor* Owner = nullptr;
		const float K0 = FMath::Max(0.f, CvAirK.GetValueOnGameThread()), SizeK = FMath::Clamp(CvAirSize.GetValueOnGameThread(), .25f, 4.f);
		int32 Used = 0;
		for (int32 I = 0; I < Airs.Num(); ++I) if (!Taken[I]) Airs[I].Target = 0.f; // (lost its lamp: fades out where it stands)
		for (int32 P = 0; P < Picks.Num(); ++P)
		{
			const int32 Slot = SlotOf[P];
			if (Slot == INDEX_NONE) continue;
			const FAirWant& W = *Picks[P];
			const float Reach = W.Reach;
			ULocalLightComponent* L = W.L;
			ULocalFogVolumeComponent* F = Airs[Slot].F.Get();
			if (!F)
			{
				if (!Owner) if (TActorIterator<AS47Web> It(World); It) Owner = *It;
				if (!Owner) break;
				F = NewObject<ULocalFogVolumeComponent>(Owner, MakeUniqueObjectName(Owner, ULocalFogVolumeComponent::StaticClass(), FName(*FString::Printf(TEXT("S47LampLiftAir%d"), Slot))));
				F->SetupAttachment(Owner->GetRootComponent());
				F->RegisterComponent();
				F->SetFogEmissive(FLinearColor::Black);
				F->SetFogAlbedo(FLinearColor(.75f, .75f, .78f));
				// (Unreal combines the two modes as coverages, 1 - (1 - Tr)(1 - Th): a height mode of 0 makes the whole volume empty, which
				// is what round 2's first pass drew. A flat, dense height mode covers all of it, so the radial mode alone sets the density.)
				F->SetHeightFogExtinction(8.f); F->SetHeightFogFalloff(1.f); F->SetHeightFogOffset(1.f); // (its top at the sphere's top: at least 8 everywhere in it)
				F->SetVisibility(false);
				Airs[Slot].F = F;
			}
			float R = AirRadiusM(W.Kind) * SizeK;
			const bool bFlat = FlatOn(), bFarm = bFlat && IsFarmLamp(L->GetName());
			// down the beam: a spot's centre sits .6 of the radius along its direction (a street head's sphere then reaches from a little
			// over the head to about the ground); a point lamp's, and a turning police beam's, round the lamp itself
			const USpotLightComponent* Sp = Cast<USpotLightComponent>(L);
			FVector Centre = L->GetComponentLocation() + (Sp && W.Kind != S47LampLift::EKind::Bar ? Sp->GetForwardVector() * (R * 100.f * .6f) : FVector::ZeroVector);
			// a headlight's: sunk so its top stands only 3 m over the lamp (round 2: a whole sphere ahead of the truck read as a lit dome over the road)
			if (W.Kind == S47LampLift::EKind::Head) Centre.Z -= FMath::Max(0.f, R - 3.f) * 100.f;
			// TOMTEST-20261125: a bare bulb's and the farm's lamps' sunk too, their top just over the lamp (a sphere round the bulb read as a
			// solid white ball by the barn); and no pocket but the police bar's (it turns round its lamp) centred over its lamp
			if (bFlat && W.Kind != S47LampLift::EKind::Head && W.Kind != S47LampLift::EKind::Gas && W.Kind != S47LampLift::EKind::Bar)
			{
				const float LampZ = float(L->GetComponentLocation().Z);
				if (!Sp || bFarm) Centre.Z = FMath::Min(float(Centre.Z), LampZ + (FMath::Max(0.f, CvAirTop.GetValueOnGameThread()) - R) * 100.f);
				Centre.Z = FMath::Min(float(Centre.Z), LampZ);
			}
			// the canopy: one wide pocket under the whole roof, its top at the tubes (round 2: one on a tube read as a glare spot)
			if (W.Kind == S47LampLift::EKind::Gas)
				if (const UStaticMeshComponent* Canopy = AS47Props::PlacedMesh(TEXT("gasCanopyTubes")))
				{
					const FBoxSphereBounds B = Canopy->Bounds;
					R = FMath::Clamp(float(FMath::Max(B.BoxExtent.X, B.BoxExtent.Y)) / 100.f * 1.05f, 4.f, 14.f) * SizeK;
					Centre = FVector(B.Origin.X, B.Origin.Y, B.Origin.Z - B.BoxExtent.Z - R * 100.f * .55f);
				}
			F->SetWorldLocation(Centre);
			F->SetWorldScale3D(FVector(R / 5.f)); // (a local fog volume's unit sphere is 5 m round)
			F->SetFogPhaseG(FMath::Clamp(CvAirPhase.GetValueOnGameThread(), 0.f, .95f));
			const float Fade = float(FMath::Clamp((Reach - W.Dist) / 1000.f, 0.f, 1.f));
			float Ext = K0 * (bFarm ? FMath::Max(0.f, CvAirFarm.GetValueOnGameThread()) : AirShare(W.Kind)) * Night * Fade;
			if (bFlat && !Sp) Ext = FMath::Min(Ext, FMath::Max(0.f, CvAirPointMax.GetValueOnGameThread()));
			Ext = FMath::Min(Ext, Tier.MaxExt); // (FX-LOOSE-20261125: the fog tier's ceiling; High's own values are under it)
			FAir& A = Airs[Slot];
			if (A.L.Get() != L) A.K = 0.f; // (a new lamp in this slot fades in from nothing)
			A.L = L; A.Ext0 = Ext; A.bHead = W.Kind == S47LampLift::EKind::Head; A.Target = 1.f;
			if (CvAirFade.GetValueOnGameThread() <= 0.f) A.K = 1.f; // (s47.look.LampLiftAirFade 0: at once, as before)
			ShowAir(A, A.bHead ? StillOf(L) : 1.f);
			++Used;
		}
		AirsNow = Used;
	}

	// a wall lamp's halo: M_WebGlow (additive, unlit, Color x Brightness, 1 at the centre to 0 at the rim) facing the camera
	struct FHalo
	{
		TWeakObjectPtr<UMaterialBillboardComponent> B;
		TWeakObjectPtr<UMaterialInstanceDynamic> Mid;
		float Peak = 0.f, Size = 0.f, SizeY = 0.f;
	};
	struct FLift { float Orig = 0.f, Set = 0.f; S47LampLift::EKind Kind = S47LampLift::EKind::None; float Dist = 0.f, K = 0.f; bool bPoint = false, bFarm = false; };
	// what a lifted lamp is lifted to (TOMTEST-20261125: the farm's lamps no higher than s47.look.LampLiftFarm, never under what they had)
	float LiftTarget(const FLift& F, float Orig)
	{
		const float T = S47LampLift::TargetFor(F.Kind, Orig, F.bPoint);
		return F.bFarm ? FMath::Max(Orig, FMath::Min(T, FMath::Max(0.f, CvFarm.GetValueOnGameThread()))) : T;
	}
	TWeakObjectPtr<UWorld> ForWorld;
	TArray<TWeakObjectPtr<ULocalLightComponent>> Known;
	TSet<TWeakObjectPtr<ULocalLightComponent>> GasLights;
	TMap<TWeakObjectPtr<ULocalLightComponent>, FLift> Lifts;
	TMap<TWeakObjectPtr<ULocalLightComponent>, FHalo> Halos;
	double KnownAt = -100, CheckedAt = -100;
	bool bSaid = false;
	int32 HalosNow = 0;
	// the motes: a few NS_S47_BeamDust components made once and moved to the nearest heads
	TArray<TWeakObjectPtr<UNiagaraComponent>> Motes;
	TWeakObjectPtr<UMaterialInterface> GlowBase;
	bool bGlowTried = false;

	double Smooth(double A, double B, double X) { const double K = FMath::Clamp((X - A) / (B - A), 0.0, 1.0); return K * K * (3 - 2 * K); }
	const TCHAR* KindName(S47LampLift::EKind K)
	{
		switch (K)
		{
		case S47LampLift::EKind::Street: return TEXT("street");
		case S47LampLift::EKind::Wall: return TEXT("wall");
		case S47LampLift::EKind::Gas: return TEXT("gas");
		case S47LampLift::EKind::Bar: return TEXT("bar");
		case S47LampLift::EKind::Head: return TEXT("head");
		default: return TEXT("none");
		}
	}
	// The halo's own lamps: SARO's wall packs and lab door, the station lamps, the motel's porches (S47ExteriorLighting's spots, whose
	// lens has no glow of its own: an authored lens is a flat lit face), not the cobra heads (they have theirs, S47StreetLamps).
	bool WantsHalo(const ULocalLightComponent* L, S47LampLift::EKind K)
	{
		return K == S47LampLift::EKind::Wall && L->GetName().StartsWith(TEXT("S47Exterior_")) && L->IntensityUnits == ELightUnits::Candelas;
	}

	void GiveBack(ULocalLightComponent* L, const FLift& F)
	{
		if (L && FMath::IsNearlyEqual(L->VolumetricScatteringIntensity, F.Set, .002f) && !FMath::IsNearlyEqual(F.Orig, F.Set, .0005f)) L->SetVolumetricScatteringIntensity(F.Orig);
	}
	void GiveAllBack()
	{
		for (const auto& P : Lifts) GiveBack(P.Key.Get(), P.Value);
		if (Lifts.Num()) UE_LOG(LogS47LampLift, Display, TEXT("S47: lamp lift: %d lights given back their scattering"), Lifts.Num());
		Lifts.Reset();
		for (const auto& H : Halos) if (UMaterialBillboardComponent* B = H.Value.B.Get()) if (B->GetVisibleFlag()) B->SetVisibility(false);
		HalosNow = 0;
		HideAir();
	}

	void FindLights(UWorld* World)
	{
		Known.Reset();
		for (TObjectIterator<ULocalLightComponent> It; It; ++It)
			if (It->GetWorld() == World && !It->IsTemplate() && It->IsRegistered()) Known.Add(*It);
		GasLights.Reset();
		if (UStaticMeshComponent* Canopy = AS47Props::PlacedMesh(TEXT("gasCanopyTubes")))
			if (Canopy->GetWorld() == World)
				for (USceneComponent* K : Canopy->GetAttachChildren()) if (ULocalLightComponent* L = Cast<ULocalLightComponent>(K)) GasLights.Add(L);
	}

	UMaterialBillboardComponent* MakeHalo(ULocalLightComponent* L, FHalo& H)
	{
		if (!bGlowTried) { bGlowTried = true; GlowBase = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Web/Base/M_WebGlow.M_WebGlow")); }
		UMaterialInterface* Base = GlowBase.Get();
		AActor* Owner = L->GetOwner();
		if (!Base || !Owner) return nullptr;
		UMaterialBillboardComponent* B = NewObject<UMaterialBillboardComponent>(Owner, MakeUniqueObjectName(Owner, UMaterialBillboardComponent::StaticClass(), FName(*(TEXT("S47LampLiftHalo_") + L->GetName()))));
		B->SetupAttachment(L); B->SetMobility(EComponentMobility::Movable);
		// (a hand out along the beam: the quad faces the camera and the wall behind a wall pack would cut a halo standing on its lens)
		B->SetRelativeLocation(FVector(10.f, 0.f, 0.f));
		UMaterialInstanceDynamic* D = UMaterialInstanceDynamic::Create(Base, Owner);
		D->SetVectorParameterValue(TEXT("Color"), FLinearColor::Black); D->SetScalarParameterValue(TEXT("Brightness"), 1.f);
		H.Size = FMath::Max(.05f, CvWallHaloSize.GetValueOnGameThread()); H.SizeY = H.Size;
		B->AddElement(D, nullptr, false, H.Size * 50.f, H.Size * 50.f, nullptr);
		B->SetCollisionEnabled(ECollisionEnabled::NoCollision); B->SetCastShadow(false);
		B->bVisibleInRayTracing = false; B->bVisibleInReflectionCaptures = false; B->bVisibleInRealTimeSkyCaptures = false;
		B->SetVisibility(false);
		B->RegisterComponent();
		H.B = B; H.Mid = D;
		return B;
	}

	// Each frame: a wall lamp's halo follows its light (the feed's ramp, a flicker, an outage), from the brightest it has been seen.
	void StepHalos(const FVector& EyeUE, float Night)
	{
		HalosNow = 0;
		const float Share = FMath::Max(0.f, CvWallHalo.GetValueOnGameThread());
		const float Reach = FMath::Max(1.f, CvHaloReach.GetValueOnGameThread()) * 100.f;
		for (auto It = Halos.CreateIterator(); It; ++It)
		{
			ULocalLightComponent* L = It->Key.Get();
			FHalo& H = It->Value;
			UMaterialBillboardComponent* B = H.B.Get();
			if (!L || !B) { if (B) B->DestroyComponent(); It.RemoveCurrent(); continue; }
			const bool bLit = L->IsVisible() && L->Intensity > 0.f;
			if (bLit) H.Peak = FMath::Max(H.Peak, L->Intensity);
			const float K = bLit && H.Peak > 0.f ? L->Intensity / H.Peak : 0.f;
			const float Dist = float(FVector::Dist(EyeUE, L->GetComponentLocation()));
			bool bShow = Share > 0.f && K > .002f && Night > .01f && Dist < Reach && !FS47SaroLight::NoHalo(L); // (SARO-ENTRANCE-20261203: not the canopy's)
			// SARO-ENTRANCE-20261203 (s47.look.SaroLightHaloLens): a SARO wall pack's halo flush at its lens (the light stands 2.5 cm off the
			// lens's centre), small; any other lamp's a hand out along its beam, as made
			float LensSize = 0.f;
			const bool bLens = FS47SaroLight::HaloAtLens(L, LensSize);
			// SARO-HAZE-20261203 (s47.look.SaroLightHaloFace): at a lens, the glow is the lens's flat face as the eye sees it, not a ball
			float FaceX = 0.f, FaceY = 0.f, FaceK = 1.f;
			const bool bFace = bLens && FS47SaroLight::HaloFace(L, EyeUE, LensSize, FaceX, FaceY, FaceK);
			if (bFace && FaceK <= .01f) bShow = false;
			const FVector Rel = bLens ? FVector::ZeroVector : FVector(10.f, 0.f, 0.f);
			if (!B->GetRelativeLocation().Equals(Rel, .1f)) B->SetRelativeLocation(Rel);
			if (bShow)
			{
				// the lens's own glow is 1.5 times the feed in the light's colour (S47ExteriorLighting); the halo a share of it
				const FLinearColor C = L->GetLightColor() * (1.5f * K * Share * Night * (bFace ? FaceK : 1.f));
				if (UMaterialInstanceDynamic* D = H.Mid.Get())
					if (!D->K2_GetVectorParameterValue(TEXT("Color")).Equals(C, .0005f)) D->SetVectorParameterValue(TEXT("Color"), FLinearColor(C.R, C.G, C.B, 1.f));
				float Size = FMath::Max(.05f, CvWallHaloSize.GetValueOnGameThread());
				if (bLens) Size = FMath::Min(Size, LensSize);
				float SizeY = Size;
				if (bFace) { Size = FaceX; SizeY = FaceY; } // (Size across the screen, SizeY up it)
				// SARO-PACK-20261203: the engine's material sprite draws BaseSizeX along the view's up and BaseSizeY along its right
				// (MaterialBillboardComponent.cpp: WorldSizeX * TangentY); with them the other way round the flattened lens halo stood
				// on end, a thin vertical streak under the canopy
				if (B->Elements.Num() && (!FMath::IsNearlyEqual(Size, H.Size, .01f) || !FMath::IsNearlyEqual(SizeY, H.SizeY, .015f)))
				{ B->Elements[0].BaseSizeX = SizeY * 50.f; B->Elements[0].BaseSizeY = Size * 50.f; H.Size = Size; H.SizeY = SizeY; B->UpdateBounds(); B->MarkRenderStateDirty(); }
				++HalosNow;
			}
			if (B->GetVisibleFlag() != bShow) B->SetVisibility(bShow);
		}
	}
}

namespace S47LampLiftLocal
{
	void HideMotes()
	{
		for (const TWeakObjectPtr<UNiagaraComponent>& W : Motes)
			if (UNiagaraComponent* N = W.Get(); N && N->IsActive())
			{ S47FxPass::Apply(N, S47FxPass::BeamFrame(600, 200, 0, 0, FVector::ZeroVector, S47FxPass::ETier::Low, FLinearColor::Black)); N->Deactivate(); }
	}
	// Faint dust in the cones of the nearest heads (Niagara tutorials, Tom 25 Nov: motes in a lamp's cone give the air its depth). The
	// flashlight's own system and contract (S47FxPass::BeamFrame: along the component's X, Length and Radius in cm), at the Low count.
	void StepMotes(UWorld* World, const FVector& EyeUE, float Night, const TArray<TPair<ULocalLightComponent*, float>>& Heads)
	{
		const int32 Want = FMath::Clamp(CvMotes.GetValueOnGameThread(), 0, 8);
		if (Want <= 0 || Night <= .01f || !S47FxPass::Has(S47FxPass::BeamDust)) { HideMotes(); return; }
		AS47Web* Web = nullptr;
		if (TActorIterator<AS47Web> It(World); It) Web = *It;
		if (!Web) return;
		while (Motes.Num() < Want)
		{
			UNiagaraComponent* N = S47FxPass::Make(Web, Web->GetRootComponent(), S47FxPass::BeamDust, *FString::Printf(TEXT("S47LampLiftMotes%d"), Motes.Num()));
			if (!N) break;
			Motes.Add(N);
		}
		const float Reach = FMath::Max(2.f, CvMoteReach.GetValueOnGameThread()) * 100.f;
		int32 Used = 0;
		for (const TPair<ULocalLightComponent*, float>& H : Heads)
		{
			if (Used >= Motes.Num() || H.Value > Reach) break;
			USpotLightComponent* S = Cast<USpotLightComponent>(H.Key);
			UNiagaraComponent* N = Motes[Used].Get();
			if (!S || !N || !S->IsVisible() || S->Intensity <= 0.f) continue;
			// down the cone to about the ground under it (the eye's floor), at most 9 m; as wide as its inner part
			const double Len = FMath::Clamp(S->GetComponentLocation().Z - (EyeUE.Z - 170.0), 300.0, 900.0);
			const double Rad = Len * FMath::Tan(FMath::DegreesToRadians(FMath::Clamp(double(S->OuterConeAngle) * .55, 10.0, 45.0)));
			const float Fade = float(FMath::Clamp((Reach - H.Value) / 500.f, 0.f, 1.f));
			N->SetWorldLocationAndRotation(S->GetComponentLocation(), S->GetComponentRotation());
			S47FxPass::Apply(N, S47FxPass::BeamFrame(Len, Rad, FMath::Clamp(CvMoteK.GetValueOnGameThread(), 0.f, 1.f) * Night * Fade, 0, FVector(18, 6, -2), S47FxPass::ETier::Low, S->GetLightColor()));
			if (!N->IsActive()) N->Activate(true);
			++Used;
		}
		for (int32 I = Used; I < Motes.Num(); ++I)
			if (UNiagaraComponent* N = Motes[I].Get(); N && N->IsActive())
			{ S47FxPass::Apply(N, S47FxPass::BeamFrame(600, 200, 0, 0, FVector::ZeroVector, S47FxPass::ETier::Low, FLinearColor::Black)); N->Deactivate(); }
	}
}

void S47LampLift::ForgetTownLight(ULocalLightComponent* C)
{
 using namespace S47LampLiftLocal;
 FLift Lift;
 if (Lifts.RemoveAndCopyValue(C, Lift)) GiveBack(C, Lift);
}

const FName S47LampLift::HeadTag(TEXT("S47LampLiftHead"));
const FName S47LampLift::BarTag(TEXT("S47LampLiftBar"));

bool S47LampLift::On() { return S47LampLiftLocal::CvOn.GetValueOnGameThread() != 0; }
bool S47LampLift::GasOn() { return On() && S47LampLiftLocal::CvGas.GetValueOnGameThread() != 0; }
float S47LampLift::HaloShare(float Otherwise) { return On() ? FMath::Max(Otherwise, S47LampLiftLocal::CvHalo.GetValueOnAnyThread()) : Otherwise; }
float S47LampLift::HaloSize(float Otherwise) { return On() ? Otherwise * FMath::Clamp(S47LampLiftLocal::CvHaloSize.GetValueOnAnyThread(), .5f, 3.f) : Otherwise; }
// (TOMTEST-20261125: the gain fades to none while the truck moves, s47.look.LampLiftAirCarStill)
float S47LampLift::HeadScatter(float Otherwise)
{
	using namespace S47LampLiftLocal;
	if (!On() || S47Atmos::GroundHeadTamed()) return Otherwise;
	const float Gain = FMath::Clamp(CvHeadGain.GetValueOnGameThread(), 0.f, 4.f);
	return Otherwise * (CarStillOn() ? FMath::Lerp(1.f, Gain, FMath::Clamp(TruckStill, 0.f, 1.f)) : Gain);
}
float S47LampLift::BarScatter(float Otherwise) { return On() ? FMath::Max(Otherwise, FMath::Clamp(S47LampLiftLocal::CvBar.GetValueOnGameThread(), 0.f, 8.f)) : Otherwise; }
float S47LampLift::BarHaloShare() { return On() ? FMath::Max(0.f, S47LampLiftLocal::CvBarHalo.GetValueOnGameThread()) : 0.f; }
float S47LampLift::BarHaloSize() { return FMath::Max(.05f, S47LampLiftLocal::CvBarHaloSize.GetValueOnGameThread()); }
float S47LampLift::BarWash() { return On() ? FMath::Max(0.f, S47LampLiftLocal::CvBarWash.GetValueOnGameThread()) : 0.f; }

S47LampLift::EKind S47LampLift::KindOf(const FString& Name, const TArray<FName>& Tags, bool bGasCanopy, bool bInterior)
{
	for (const FName& T : Tags) { if (T == HeadTag) return EKind::Head; if (T == BarTag) return EKind::Bar; }
	// (the town patrol car's own bar, S47Props' PropBeaconBeam0/1, is lifted by S47Props::UpdateBeacon itself each frame)
	if (Name.StartsWith(TEXT("PropBeaconBeam"))) return EKind::None;
	if (bGasCanopy) return EKind::Gas;
	if (Name.StartsWith(TEXT("S47Exterior_")))
	{
		// S47ExteriorLighting's sodium heads (the highway's, Caliche's, SARO's yard and the motel lot's cobra heads) and its wall packs
		const FString Rest = Name.Mid(12);
		for (const TCHAR* Head : { TEXT("Highway"), TEXT("Caliche"), TEXT("Yard"), TEXT("CourtLot") }) if (Rest.StartsWith(Head)) return EKind::Street;
		return EKind::Wall;
	}
	// the farm's yard light, barn and house lamps; the cemetery's lamp; the trailer court's porch lights (their fog pocket usually owns them)
	for (const TCHAR* W : { TEXT("S47FarmLight"), TEXT("S47CemeteryLampSpot"), TEXT("S47TempLamp_") }) if (Name.StartsWith(W)) return EKind::Wall;
	// the town's rebuilt buildings' outdoor lamps (porches, door lamps); their rooms' lights stay as they are
	if (!bInterior) for (const FName& T : Tags) if (T.ToString().StartsWith(TEXT("S47TownLight_"))) return EKind::Wall;
	return EKind::None;
}

float S47LampLift::TargetFor(EKind Kind, float Orig, bool bPoint)
{
	using namespace S47LampLiftLocal;
	float T = Orig;
	switch (Kind)
	{
	case EKind::Street: T = CvStreet.GetValueOnGameThread(); break;
	case EKind::Wall: T = CvWall.GetValueOnGameThread(); break;
	case EKind::Gas: T = Orig * S47Atmos::GroundGasLiftMul(CvGasMul.GetValueOnGameThread()); break; // (FOG-GAS: less in the ground fog)
	case EKind::Bar: T = CvBar.GetValueOnGameThread() * (bPoint ? .5f : 1.f); break;
	case EKind::Head: T = CvHead.GetValueOnGameThread(); break;
	default: break;
	}
	// never less than it had, and never into the range the night haze's beam pass reads as an effect of its own beyond 8
	return FMath::Clamp(FMath::Max(Orig, T), 0.f, 8.f);
}

S47LampLift::FAirTier S47LampLift::AirTierFor(bool bTierOn, int32 FogTier, int32 Effects, bool bVolumetricFog, bool bIntoVolumetric, int32 Reduced)
{
	FAirTier T;
	// as before: every pocket the count asks for, unclamped (but never with Fog Off)
	if (!bTierOn) { T.MaxCount = FogTier > 0 ? 16 : 0; T.MaxExt = TNumericLimits<float>::Max(); return T; }
	// no volumetric fog to voxelise into: the engine would draw a pocket in its own pass, a solid ball (none made, none drawn)
	if (FogTier <= 0 || !bVolumetricFog || !bIntoVolumetric) { T.MaxCount = 0; T.MaxExt = 0.f; return T; }
	// the menu's Effects reduced (Medium): fewer pockets for the same froxel grid as High (16 px, 64 slices)
	T.MaxCount = Effects <= 0 ? FMath::Clamp(Reduced, 0, 16) : 16;
	// a pocket's radial extinction per metre at most: High's grid (16 px) smears a dense small pocket into a block, so its ceiling is the
	// densest pocket the High pictures had (a wall pack's .03 x 3); Ultra's finer grid (8 px, 96 slices) takes a little more
	T.MaxExt = FogTier >= 2 ? .12f : .09f;
	return T;
}

float S47LampLift::AirFadeStep(float K, float Target, float Dt, float FadeS)
{
	return FadeS <= 0.f ? Target : FMath::FInterpConstantTo(K, Target, Dt, 1.f / FadeS);
}

float S47LampLift::AirRank(float Dist, bool bHeld, bool bHold)
{
	return bHeld && bHold ? Dist * .8f : Dist;
}

float S47LampLift::AirReachFor(EKind Kind, const FString& Name, float BaseM, float TownM)
{
	return Kind == EKind::Street && TownM > 0.f && Name.StartsWith(TEXT("S47Exterior_Caliche")) ? FMath::Max(BaseM, TownM) : BaseM;
}

bool S47LampLift::InView(const FVector& Eye, const FVector& Fwd, const FVector& At, float RadiusCm, float HalfConeDeg)
{
	const FVector D = At - Eye;
	const double Len = D.Size();
	if (Len <= RadiusCm || Fwd.IsNearlyZero()) return true; // (inside the pocket, or no view known: as before)
	const double Off = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(D / Len, Fwd.GetSafeNormal()), -1.0, 1.0)));
	const double Widen = FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(RadiusCm / Len, 0.0, 1.0)));
	return Off - Widen <= HalfConeDeg;
}

void S47LampLift::Step(UWorld* World, float Daylight, const FVector& EyeUE, int32 FogTier, bool bAllowed, int32 Effects)
{
	using namespace S47LampLiftLocal;
	if (!World) return;
	if (ForWorld.Get() != World) { Lifts.Reset(); Halos.Reset(); Motes.Reset(); Airs.Reset(); FadedAt = -1; Known.Reset(); GasLights.Reset(); Moves.Reset(); MovesAt = -1; TruckStill = 1.f; KnownAt = CheckedAt = -100; ForWorld = World; }
	// the night as the haze and the pockets have it: in as the dusk deepens, whole by full dark, out before the dawn
	const float Night = 1.f - float(Smooth(.05, .45, FMath::Clamp(double(Daylight), 0.0, 1.0)));
	const bool bOn = On() && bAllowed;
	if (!bOn || Night <= .001f)
	{
		if (Lifts.Num() || HalosNow > 0 || AirsNow > 0) GiveAllBack();
		HideMotes();
		return;
	}
	// the halos follow their lights every frame; the air is asked a few times a second
	StepHalos(EyeUE, Night);
	const double Now = World->GetTimeSeconds();
	// TOMTEST-20261125: the headlights' cars moving or standing, and their pockets with it, every frame
	StepMoves(Now);
	FadeAirs(Now); // (FX-LOOSE-20261125: the pockets' fades and the headlights' stillness, every frame)
	if (Now - CheckedAt < FMath::Max(.05f, CvEvery.GetValueOnGameThread()) && Now >= CheckedAt) return;
	CheckedAt = Now;
	if (Now - KnownAt > 2.0 || Now < KnownAt) { KnownAt = Now; FindLights(World); }
	const float Reach = FMath::Max(5.f, CvReach.GetValueOnGameThread()) * 100.f;
	const float Fade = 1500.f;
	const bool bGas = GasOn();
	// with Fog Off there is no volumetric fog to scatter in: the lights keep what they had (the halos stay: they are not fog)
	const bool bAir = FogTier > 0;
	// FX-LOOSE-20261125: the pockets' tier (count and density) as the graphics have it, the volumetric fog as the renderer has it
	{
		static IConsoleVariable* VolFog = IConsoleManager::Get().FindConsoleVariable(TEXT("r.VolumetricFog"));
		static IConsoleVariable* Into = IConsoleManager::Get().FindConsoleVariable(TEXT("r.LocalFogVolume.RenderIntoVolumetricFog"));
		TierNow = AirTierFor(CvAirTier.GetValueOnGameThread() != 0, FogTier, Effects, !VolFog || VolFog->GetInt() != 0, !Into || Into->GetInt() != 0, CvAirReduced.GetValueOnGameThread());
		TierFog = FogTier; TierEffects = Effects;
	}
	struct FCand { ULocalLightComponent* L; EKind Kind; float Dist; float Reach; };
	TArray<FCand> Cands;
	TArray<FAirWant> AirWants;
	const float AirReachM = FMath::Max(5.f, CvAirReach.GetValueOnGameThread()), TownM = FMath::Max(0.f, CvAirTownReach.GetValueOnGameThread());
	// the camera's view (FX-LOOSE-20261125, s47.look.LampLiftAirView): zero when unknown or off, and then every lamp counts as in view
	FVector ViewFwd = FVector::ZeroVector;
	if (CvAirView.GetValueOnGameThread() != 0)
		if (const APlayerController* Pc = World->GetFirstPlayerController(); Pc && Pc->PlayerCameraManager) ViewFwd = Pc->PlayerCameraManager->GetCameraRotation().Vector();
	const float Cone = FMath::Clamp(CvAirViewCone.GetValueOnGameThread(), 10.f, 180.f), SizeK = FMath::Clamp(CvAirSize.GetValueOnGameThread(), .25f, 4.f);
	const auto WantAir = [&](ULocalLightComponent* L, EKind K)
	{
		if (!bAir || TierNow.MaxCount <= 0 || !L->IsVisible() || L->Intensity <= 0.f) return;
		const FVector At = L->GetComponentLocation();
		const float D = float(FVector::Dist(EyeUE, At));
		const float R = AirReachFor(K, L->GetName(), AirReachM, TownM) * 100.f;
		// (a lamp that has a pocket keeps counting as in view 15 degrees further out: s47.look.LampLiftAirHold)
		const float HoldCone = CvAirHold.GetValueOnGameThread() != 0 && HeldNow(L) ? FMath::Min(180.f, Cone + 15.f) : Cone;
		if (D < R) AirWants.Add({ L, K, D, R, InView(EyeUE, ViewFwd, At, AirRadiusM(K) * SizeK * 100.f, HoldCone) });
	};
	for (const TWeakObjectPtr<ULocalLightComponent>& W : Known)
	{
		ULocalLightComponent* L = W.Get();
		if (!L || FS47TownLevel::ReturnedLight(W)) continue;
		// (the flashlight and the truck's headlights set their own scattering each frame; the truck's, tagged a headlight, get the air)
		if (L->ComponentHasTag(S47Atmos::BeamTag)) { if (L->ComponentHasTag(HeadTag)) { WatchMove(L, Now); if (!S47Atmos::GroundHeadTamed()) WantAir(L, EKind::Head); } continue; }
		// (the town patrol car's bar sets its own scattering: S47Props::UpdateBeacon; it gets the air)
		if (L->GetName().StartsWith(TEXT("PropBeaconBeam"))) { WantAir(L, EKind::Bar); continue; }
		const bool bGasLight = GasLights.Contains(L);
		const EKind K = KindOf(L->GetName(), L->ComponentTags, bGasLight, L->MaxDrawDistance > 0.f);
		if (K == EKind::None || (K == EKind::Gas && !bGas)) continue;
		if (K == EKind::Head) WatchMove(L, Now);
		// SARO-LIGHT-20261203 (s47.look.SaroLight, .SaroLightAirKeyOnly): of SARO's site lamps only the key lamps go into the air (lift and pocket)
		const bool bSaroNoAir = FS47SaroLight::NoAir(L);
		if (!bSaroNoAir && !S47Atmos::OwnsLight(L) && FS47SaroHero::LiftAir(L)) WantAir(L, K); // (SARO-HERO round 8: no air pocket round the highway's heads at SARO)
		// a wall lamp's halo is made the first time it is seen lit at night (and kept for the world)
		if (WantsHalo(L, K) && !Halos.Contains(L) && L->IsVisible() && L->Intensity > 0.f) { FHalo H; if (MakeHalo(L, H)) Halos.Add(L, H); }
		if (!bAir || S47Atmos::OwnsLight(L) || bSaroNoAir) continue; // (a fog pocket's or the haze's beam pass's lamp is theirs; SARO-LIGHT: not a key lamp)
		const float D = float(FVector::Dist(EyeUE, L->GetComponentLocation()));
		// (FX-LOOSE-20261125: a town head with a pocket out to s47.look.LampLiftAirTownReach is lifted that far too: the pocket shows only its scattering)
		const float LiftReach = AirReachFor(K, L->GetName(), Reach / 100.f, TownM) * 100.f;
		if (D < LiftReach) Cands.Add({ L, K, D, LiftReach });
	}
	Cands.Sort([](const FCand& A, const FCand& B) { return A.Dist < B.Dist; });
	{
		TArray<TPair<ULocalLightComponent*, float>> Heads;
		for (const FCand& C : Cands) if (C.Kind == EKind::Street) Heads.Emplace(C.L, C.Dist);
		StepMotes(World, EyeUE, Night, Heads);
	}
	// one pocket for the canopy (its tubes are many lights in one place): only its nearest light keeps a want
	{
		bool bGasAir = false;
		AirWants.Sort([](const FAirWant& A, const FAirWant& B) { return A.Dist < B.Dist; });
		AirWants.RemoveAll([&bGasAir](const FAirWant& A) { if (A.Kind != EKind::Gas) return false; if (bGasAir) return true; bGasAir = true; return false; });
		StepAir(World, EyeUE, Night, AirWants, TierNow);
	}
	if (Cands.Num() > FMath::Max(0, CvMax.GetValueOnGameThread())) Cands.SetNum(FMath::Max(0, CvMax.GetValueOnGameThread()));
	TSet<ULocalLightComponent*> Want;
	for (const FCand& C : Cands)
	{
		ULocalLightComponent* L = C.L;
		Want.Add(L);
		FLift* F = Lifts.Find(L);
		if (!F) { F = &Lifts.Add(L); F->Orig = F->Set = L->VolumetricScatteringIntensity; }
		else if (!FMath::IsNearlyEqual(L->VolumetricScatteringIntensity, F->Set, .002f)) F->Orig = L->VolumetricScatteringIntensity; // its owner set it again
		F->Kind = C.Kind; F->Dist = C.Dist / 100.f;
		// (TOMTEST-20261125: a patrol car's headlights lifted only while it stands, s47.look.LampLiftAirCarStill)
		const float K = Night * float(FMath::Clamp((C.Reach - C.Dist) / Fade, 0.f, 1.f)) * (C.Kind == EKind::Head ? StillOf(L) : 1.f);
		F->K = K; F->bPoint = L->IsA<UPointLightComponent>() && !L->IsA<USpotLightComponent>();
		F->bFarm = FlatOn() && IsFarmLamp(L->GetName());
		const float Set = FMath::Lerp(F->Orig, LiftTarget(*F, F->Orig), K) * FS47SaroHero::LampAir(L); // (SARO-HERO round 8: a wall pack's veil)
		// (a step under .03 is not worth the light's render state; the last of the fade goes all the way)
		if (FMath::Abs(Set - L->VolumetricScatteringIntensity) > .03f || (K >= 1.f && !FMath::IsNearlyEqual(Set, L->VolumetricScatteringIntensity, .002f)))
			L->SetVolumetricScatteringIntensity(Set);
		F->Set = L->VolumetricScatteringIntensity;
	}
	for (auto It = Lifts.CreateIterator(); It; ++It)
	{
		ULocalLightComponent* L = It->Key.Get();
		if (L && Want.Contains(L)) continue;
		GiveBack(L, It->Value);
		It.RemoveCurrent();
	}
	if (!bSaid && Lifts.Num())
	{
		bSaid = true;
		UE_LOG(LogS47LampLift, Display, TEXT("S47: lamp lift on: %d lamps lifted within %.0f m, %d halos (gas %d)"), Lifts.Num(), Reach / 100.f, Halos.Num(), bGas ? 1 : 0);
	}
}

float S47LampLift::Scatter(const ULightComponent* L, float Otherwise)
{
	using namespace S47LampLiftLocal;
	// FX-LIFT-R2: AS47Web's exterior lights are given their scattering again every frame (S47Lighting, through S47Atmos::LampScatterFor),
	// which undid round 1's lift on all of SARO's heads and wall packs within the frame; a lifted lamp keeps its lift through that
	const ULocalLightComponent* Local = Cast<ULocalLightComponent>(L);
	FLift* F = Local && On() ? Lifts.Find(TWeakObjectPtr<ULocalLightComponent>(const_cast<ULocalLightComponent*>(Local))) : nullptr;
	if (!F) return Otherwise * FS47SaroHero::LampAir(L);
	F->Orig = Otherwise;
	F->Set = FMath::Lerp(Otherwise, LiftTarget(*F, Otherwise), FMath::Clamp(F->K, 0.f, 1.f)) * FS47SaroHero::LampAir(L);
	return F->Set;
}

int32 S47LampLift::Lifted() { return S47LampLiftLocal::Lifts.Num(); }
int32 S47LampLift::HalosShown() { return S47LampLiftLocal::HalosNow; }
int32 S47LampLift::AirShown() { return S47LampLiftLocal::AirsNow; }

void S47LampLift::LogLifted(const FString& Label)
{
	using namespace S47LampLiftLocal;
	for (const auto& P : Lifts)
		if (const ULocalLightComponent* L = P.Key.Get())
			UE_LOG(LogS47LampLift, Display, TEXT("S47: lamp lift %s: %s (%s) %.0f m, scatter %.2f (had %.2f), volshadow %d, intensity %.1f"), *Label, *L->GetName(), KindName(P.Value.Kind),
				P.Value.Dist, L->VolumetricScatteringIntensity, P.Value.Orig, L->bCastVolumetricShadow ? 1 : 0, L->Intensity);
	for (int32 I = 0; I < Airs.Num(); ++I)
		if (const ULocalFogVolumeComponent* F = Airs[I].F.Get(); F && F->IsVisible())
			UE_LOG(LogS47LampLift, Display, TEXT("S47: lamp lift %s: air %d at %s, %.1f m round, extinction %.3f, fade %.2f toward %.0f, lamp %s"), *Label, I, *F->GetComponentLocation().ToCompactString(), F->GetComponentScale().X * 5.f, F->RadialFogExtinction,
				Airs[I].K, Airs[I].Target, Airs[I].L.IsValid() ? *Airs[I].L->GetName() : TEXT("-"));
	UE_LOG(LogS47LampLift, Display, TEXT("S47: lamp lift %s: %d lifted, %d halos drawn, %d air pockets (switch %d, gas %d; pockets at most %d, extinction at most %.3f, fog tier %d, effects %d, town reach %.0f m, view first %d)"), *Label, Lifts.Num(), HalosNow, AirsNow, On() ? 1 : 0, GasOn() ? 1 : 0,
		TierNow.MaxCount, TierNow.MaxExt > 1e6f ? -1.f : TierNow.MaxExt, TierFog, TierEffects, CvAirTownReach.GetValueOnGameThread(), CvAirView.GetValueOnGameThread());
}

bool S47LampLift::SelfTest(TArray<FString>& Lines)
{
	using namespace S47LampLiftLocal;
	bool bOk = true;
	const auto Check = [&](bool V, const TCHAR* Text) { Lines.Add(FString::Printf(TEXT("%s lamp lift: %s"), V ? TEXT("PASS") : TEXT("FAIL"), Text)); bOk &= V; };
	const TArray<FName> None;
	// integration review (1 Dec, s47.look.LampsAllNoPocket): a head whose cone of glows is held gets no pocket, wherever the eye is; held
	// half a second, or two of a slow caller's steps; with the look off every lamp gets its pocket; the highway head near SARO as before
	Check(FS47SaroHero::ConeHeld(10., 10.4, .016) && !FS47SaroHero::ConeHeld(10., 10.6, .016) && FS47SaroHero::ConeHeld(10., 11.9, 1.) && !FS47SaroHero::ConeHeld(10., 12.1, 1.)
		&& !FS47SaroHero::ConeHeld(-1., 10., 0.) && !FS47SaroHero::ConeHeld(10., 9., 0.) && !FS47SaroHero::ConeHeld(10., 40.1, 1000.)
		&& !FS47SaroHero::LiftAirFor(1.f, true, 0.f, false, 0.f) && FS47SaroHero::LiftAirFor(1.f, false, 0.f, true, 1.f) && FS47SaroHero::LiftAirFor(0.f, true, 1.f, true, 1.f)
		&& !FS47SaroHero::LiftAirFor(1.f, false, 1.f, true, 1.f) && FS47SaroHero::LiftAirFor(1.f, false, 1.f, true, 0.f) && FS47SaroHero::LiftAirFor(1.f, false, 1.f, false, 1.f),
		TEXT("a head with its cone of glows held (half a second, or two of a slow caller's steps) gets no fog pocket, wherever the eye is; the look off, every lamp its pocket; SARO's highway heads near as before"));
	Check(KindOf(TEXT("S47Exterior_Yard02"), None, false, false) == EKind::Street && KindOf(TEXT("S47Exterior_Caliche04"), None, false, false) == EKind::Street
		&& KindOf(TEXT("S47Exterior_Highway03"), None, false, false) == EKind::Street && KindOf(TEXT("S47Exterior_CourtLot01"), None, false, false) == EKind::Street,
		TEXT("the cobra heads (highway, Caliche, SARO's yard, the motel lot) are street heads"));
	Check(KindOf(TEXT("S47Exterior_WestSouth"), None, false, false) == EKind::Wall && KindOf(TEXT("S47Exterior_CourtPorch03"), None, false, false) == EKind::Wall
		&& KindOf(TEXT("S47FarmLightYardLight"), None, false, false) == EKind::Wall, TEXT("wall packs, porches and the farm's yard light are wall lamps"));
	Check(KindOf(TEXT("PropBeaconBeam0"), None, false, false) == EKind::None && KindOf(TEXT("PointLightComponent_3"), { BarTag }, false, false) == EKind::Bar
		&& KindOf(TEXT("SpotLightComponent_7"), { HeadTag }, false, false) == EKind::Head, TEXT("the highway patrol's bar and the patrol cars' headlights by tag (the town car's bar is S47Props' own)"));
	Check(KindOf(TEXT("PropLit3_0"), None, true, false) == EKind::Gas && KindOf(TEXT("PropLit3_0"), None, false, false) == EKind::None,
		TEXT("the canopy's lights only as the canopy's"));
	Check(KindOf(TEXT("RectLightComponent_2"), { FName(TEXT("S47TownLight_feed_porch_door")) }, false, false) == EKind::Wall
		&& KindOf(TEXT("RectLightComponent_2"), { FName(TEXT("S47TownLight_feed_office_a")) }, false, true) == EKind::None
		&& KindOf(TEXT("S47NeonSpill_diner"), None, false, false) == EKind::None, TEXT("a town building's outdoor lamp lifts, its rooms' lights and the neon do not"));
	{
		// TOMTEST-20261125: the farm's lamps known by name and lifted less; a car moving over the limit, standing again under .6 of it
		FLift Farm; Farm.Kind = EKind::Wall; Farm.bFarm = true; FLift Wall; Wall.Kind = EKind::Wall;
		const float Cap = FMath::Max(0.f, CvFarm.GetValueOnGameThread());
		Check(IsFarmLamp(TEXT("S47FarmLightYardLight")) && IsFarmLamp(TEXT("S47FarmLightBarnLight")) && !IsFarmLamp(TEXT("S47Exterior_WestSouth"))
			&& LiftTarget(Farm, 0.f) <= FMath::Max(Cap, 0.f) + .001f && LiftTarget(Farm, 2.f) >= 2.f && LiftTarget(Wall, 0.f) == TargetFor(EKind::Wall, 0.f, false),
			TEXT("the farm's lamps lifted no higher than s47.look.LampLiftFarm, never lowered; a wall pack as before"));
		Check(!MovingNow(false, 1.f, 1.5f) && MovingNow(false, 2.f, 1.5f) && MovingNow(true, 1.f, 1.5f) && !MovingNow(true, .8f, 1.5f),
			TEXT("a headlight's car moves over 1.5 m/s and stands again under .9 m/s (no flutter)"));
	}
	{
		// FX-LOOSE-20261125 (3): the pockets per graphics level, from the menu's own presets: none without volumetric fog (Very Low, Low:
		// Fog Off), fewer with reduced effects (Medium), High as tuned (every default pocket, none clamped), Ultra no thinner than High
		const auto TierOf = [](const TCHAR* Id, bool bVol = true, bool bInto = true)
		{
			const FS47GraphicsSettings G = FS47GraphicsSettings::ForPreset(Id);
			return AirTierFor(true, G.Fog, G.Effects, bVol && G.Fog > 0, bInto, 4);
		};
		const FAirTier VeryLow = TierOf(TEXT("verylow")), Low = TierOf(TEXT("low")), Medium = TierOf(TEXT("medium")), High = TierOf(TEXT("high")), Ultra = TierOf(TEXT("ultra"));
		// the densest pocket the defaults ask (a wall pack's share of s47.look.LampLiftAirK) and the defaults' count
		const float Densest = .03f * 3.f;
		Check(VeryLow.MaxCount == 0 && Low.MaxCount == 0 && VeryLow.MaxExt == 0.f && Low.MaxExt == 0.f,
			TEXT("Very Low and Low (Fog Off): no pocket of air made or drawn (a local fog volume outside the volumetric fog is a solid ball)"));
		Check(Medium.MaxCount == 4 && Medium.MaxExt <= .09f + 1e-6f && High.MaxCount >= 8 && High.MaxExt >= Densest - 1e-6f && High.MaxExt <= .09f + 1e-6f
			&& Ultra.MaxCount >= High.MaxCount && Ultra.MaxExt >= High.MaxExt && Ultra.MaxExt <= .12f + 1e-6f,
			TEXT("the pocket density clamped per level: Medium 4 pockets at High's ceiling (.09/m), High as tuned (8, none clamped), Ultra up to .12/m"));
		Check(TierOf(TEXT("high"), false).MaxCount == 0 && TierOf(TEXT("ultra"), true, false).MaxCount == 0,
			TEXT("High with r.VolumetricFog 0, or Ultra with local fog volumes kept out of the volumetric fog: no pockets"));
		const FAirTier Old = AirTierFor(false, 1, 0, false, false, 4), OldOff = AirTierFor(false, 0, 1, true, true, 4);
		Check(Old.MaxCount == 16 && Old.MaxExt > 1.f && OldOff.MaxCount == 0, TEXT("s47.look.LampLiftAirTier 0: as before (only Fog Off hides them, nothing clamped)"));
		Check(FMath::Min(1.f * 3.f, High.MaxExt) <= .09f + 1e-6f && FMath::Min(1.f * 3.f, Medium.MaxExt) <= .09f + 1e-6f && FMath::Min(1.f * 3.f, Ultra.MaxExt) <= .12f + 1e-6f,
			TEXT("s47.look.LampLiftAirK turned up to 1 still gives no denser pocket than the level's ceiling"));
	}
	{
		// FX-LOOSE-20261125 (2): Caliche's heads reach further; the view cone prefers what the camera sees
		Check(AirReachFor(EKind::Street, TEXT("S47Exterior_Caliche07"), 60.f, 120.f) == 120.f && AirReachFor(EKind::Street, TEXT("S47Exterior_Yard02"), 60.f, 120.f) == 60.f
			&& AirReachFor(EKind::Wall, TEXT("S47Exterior_CalicheWall"), 60.f, 120.f) == 60.f && AirReachFor(EKind::Street, TEXT("S47Exterior_Caliche07"), 60.f, 0.f) == 60.f
			&& AirReachFor(EKind::Street, TEXT("S47Exterior_Caliche07"), 150.f, 120.f) == 150.f,
			TEXT("Caliche's street heads reach s47.look.LampLiftAirTownReach (120 m), the other lamps 60 m; 0 as before"));
		// (review: no handing pockets about at each check, no popping)
		Check(FMath::IsNearlyEqual(AirFadeStep(0.f, 1.f, .2f, .4f), .5f, .001f) && AirFadeStep(.5f, 1.f, .3f, .4f) == 1.f && FMath::IsNearlyEqual(AirFadeStep(1.f, 0.f, .1f, .4f), .75f, .001f)
			&& AirFadeStep(1.f, 0.f, .1f, 0.f) == 0.f && AirFadeStep(0.f, 1.f, 0.f, .4f) == 0.f,
			TEXT("a pocket fades in and out over s47.look.LampLiftAirFade (.4 s), at once with 0"));
		Check(AirRank(50.f, true, true) < AirRank(45.f, false, true) && AirRank(35.f, false, true) < AirRank(50.f, true, true) && AirRank(45.f, false, false) < AirRank(50.f, true, false),
			TEXT("a lamp with a pocket keeps it against one a little nearer (45 m against its 50), not against one clearly nearer (35); s47.look.LampLiftAirHold 0 as before"));
		const FVector Eye = FVector::ZeroVector, Fwd(1, 0, 0);
		Check(InView(Eye, Fwd, FVector(5000, 800, 300), 450.f, 65.f) && !InView(Eye, Fwd, FVector(-3000, 0, 400), 450.f, 65.f)
			&& InView(Eye, Fwd, FVector(-300, 0, 200), 450.f, 65.f) && InView(Eye, FVector::ZeroVector, FVector(-3000, 0, 0), 450.f, 65.f)
			&& InView(Eye, Fwd, FVector(300, 1500, 0), 1100.f, 65.f) && !InView(Eye, Fwd, FVector(300, 1500, 0), 100.f, 65.f),
			TEXT("a pocket ahead is in view, one behind is not unless the eye is in it; a wide pocket off to the side reaches into the cone"));
	}
	Check(TargetFor(EKind::Street, 0.f, false) > 1.f && TargetFor(EKind::Wall, 7.5f, true) == 7.5f && TargetFor(EKind::Bar, 1.2f, true) < TargetFor(EKind::Bar, 1.2f, false)
		&& TargetFor(EKind::None, .6f, false) == .6f, TEXT("a lamp is lifted, never lowered; a bar's point lamp gets half its beams'"));
	return bOk;
}
