#include "S47LampLift.h"

#include "Components/LocalFogVolumeComponent.h"
#include "Components/LocalLightComponent.h"
#include "Components/MaterialBillboardComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "NiagaraComponent.h"
#include "S47Atmos.h"
#include "S47FxPass.h"
#include "S47Props.h"
#include "S47Web.h"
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
	TAutoConsoleVariable<float> CvWallHalo(TEXT("s47.look.LampLiftWallHalo"), .35f,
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
	struct FAir { TWeakObjectPtr<ULocalFogVolumeComponent> F; TWeakObjectPtr<ULocalLightComponent> L; float Ext0 = 0.f; bool bHead = false; };
	TArray<FAir> Airs;
	int32 AirsNow = 0;
	// a headlight pocket's density with its car's stillness, each frame (the pockets are placed a few times a second)
	void ShowAir(FAir& A, float Still)
	{
		ULocalFogVolumeComponent* F = A.F.Get();
		if (!F) return;
		const float Ext = A.Ext0 * Still;
		if (!FMath::IsNearlyEqual(F->RadialFogExtinction, Ext, .0005f)) F->SetRadialFogExtinction(Ext);
		const bool bShow = !(A.bHead && Still <= .01f);
		if (F->IsVisible() != bShow) F->SetVisibility(bShow);
	}
	struct FAirWant { ULocalLightComponent* L; S47LampLift::EKind Kind; float Dist; };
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
		for (FAir& A : Airs) if (ULocalFogVolumeComponent* F = A.F.Get(); F && F->IsVisible()) F->SetVisibility(false);
		AirsNow = 0;
	}
	void StepAir(UWorld* World, const FVector& EyeUE, float Night, TArray<FAirWant>& Wants)
	{
		const int32 Want = FMath::Clamp(CvAir.GetValueOnGameThread(), 0, 16);
		AirsNow = 0;
		if (Want <= 0 || Night <= .01f) { HideAir(); return; }
		Wants.Sort([](const FAirWant& A, const FAirWant& B) { return A.Dist < B.Dist; });
		AActor* Owner = nullptr;
		const float Reach = FMath::Max(5.f, CvAirReach.GetValueOnGameThread()) * 100.f;
		const float K0 = FMath::Max(0.f, CvAirK.GetValueOnGameThread()), SizeK = FMath::Clamp(CvAirSize.GetValueOnGameThread(), .25f, 4.f);
		int32 Used = 0;
		for (const FAirWant& W : Wants)
		{
			if (Used >= Want || W.Dist > Reach) break;
			ULocalLightComponent* L = W.L;
			if (!L || !L->IsVisible() || L->Intensity <= 0.f) continue;
			if (!Airs.IsValidIndex(Used)) Airs.SetNum(Used + 1);
			ULocalFogVolumeComponent* F = Airs[Used].F.Get();
			if (!F)
			{
				if (!Owner) if (TActorIterator<AS47Web> It(World); It) Owner = *It;
				if (!Owner) break;
				F = NewObject<ULocalFogVolumeComponent>(Owner, MakeUniqueObjectName(Owner, ULocalFogVolumeComponent::StaticClass(), FName(*FString::Printf(TEXT("S47LampLiftAir%d"), Used))));
				F->SetupAttachment(Owner->GetRootComponent());
				F->RegisterComponent();
				F->SetFogEmissive(FLinearColor::Black);
				F->SetFogAlbedo(FLinearColor(.75f, .75f, .78f));
				// (Unreal combines the two modes as coverages, 1 - (1 - Tr)(1 - Th): a height mode of 0 makes the whole volume empty, which
				// is what round 2's first pass drew. A flat, dense height mode covers all of it, so the radial mode alone sets the density.)
				F->SetHeightFogExtinction(8.f); F->SetHeightFogFalloff(1.f); F->SetHeightFogOffset(1.f); // (its top at the sphere's top: at least 8 everywhere in it)
				Airs[Used].F = F;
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
			FAir& A = Airs[Used];
			A.L = L; A.Ext0 = Ext; A.bHead = W.Kind == S47LampLift::EKind::Head;
			ShowAir(A, A.bHead ? StillOf(L) : 1.f);
			++Used;
		}
		for (int32 I = Used; I < Airs.Num(); ++I) if (ULocalFogVolumeComponent* F = Airs[I].F.Get(); F && F->IsVisible()) F->SetVisibility(false);
		AirsNow = Used;
	}

	// a wall lamp's halo: M_WebGlow (additive, unlit, Color x Brightness, 1 at the centre to 0 at the rim) facing the camera
	struct FHalo
	{
		TWeakObjectPtr<UMaterialBillboardComponent> B;
		TWeakObjectPtr<UMaterialInstanceDynamic> Mid;
		float Peak = 0.f, Size = 0.f;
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
		H.Size = FMath::Max(.05f, CvWallHaloSize.GetValueOnGameThread());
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
			const bool bShow = Share > 0.f && K > .002f && Night > .01f && Dist < Reach;
			if (bShow)
			{
				// the lens's own glow is 1.5 times the feed in the light's colour (S47ExteriorLighting); the halo a share of it
				const FLinearColor C = L->GetLightColor() * (1.5f * K * Share * Night);
				if (UMaterialInstanceDynamic* D = H.Mid.Get())
					if (!D->K2_GetVectorParameterValue(TEXT("Color")).Equals(C, .0005f)) D->SetVectorParameterValue(TEXT("Color"), FLinearColor(C.R, C.G, C.B, 1.f));
				const float Size = FMath::Max(.05f, CvWallHaloSize.GetValueOnGameThread());
				if (B->Elements.Num() && !FMath::IsNearlyEqual(Size, H.Size, .01f)) { B->Elements[0].BaseSizeX = B->Elements[0].BaseSizeY = Size * 50.f; H.Size = Size; B->UpdateBounds(); B->MarkRenderStateDirty(); }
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
	if (!On()) return Otherwise;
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
	case EKind::Gas: T = Orig * CvGasMul.GetValueOnGameThread(); break;
	case EKind::Bar: T = CvBar.GetValueOnGameThread() * (bPoint ? .5f : 1.f); break;
	case EKind::Head: T = CvHead.GetValueOnGameThread(); break;
	default: break;
	}
	// never less than it had, and never into the range the night haze's beam pass reads as an effect of its own beyond 8
	return FMath::Clamp(FMath::Max(Orig, T), 0.f, 8.f);
}

void S47LampLift::Step(UWorld* World, float Daylight, const FVector& EyeUE, int32 FogTier, bool bAllowed)
{
	using namespace S47LampLiftLocal;
	if (!World) return;
	if (ForWorld.Get() != World) { Lifts.Reset(); Halos.Reset(); Motes.Reset(); Airs.Reset(); Known.Reset(); GasLights.Reset(); Moves.Reset(); MovesAt = -1; TruckStill = 1.f; KnownAt = CheckedAt = -100; ForWorld = World; }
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
	if (CarStillOn()) for (int32 I = 0; I < AirsNow && I < Airs.Num(); ++I) if (Airs[I].bHead) ShowAir(Airs[I], StillOf(Airs[I].L.Get()));
	if (Now - CheckedAt < FMath::Max(.05f, CvEvery.GetValueOnGameThread()) && Now >= CheckedAt) return;
	CheckedAt = Now;
	if (Now - KnownAt > 2.0 || Now < KnownAt) { KnownAt = Now; FindLights(World); }
	const float Reach = FMath::Max(5.f, CvReach.GetValueOnGameThread()) * 100.f;
	const float Fade = 1500.f;
	const bool bGas = GasOn();
	// with Fog Off there is no volumetric fog to scatter in: the lights keep what they had (the halos stay: they are not fog)
	const bool bAir = FogTier > 0;
	struct FCand { ULocalLightComponent* L; EKind Kind; float Dist; };
	TArray<FCand> Cands;
	TArray<FAirWant> AirWants;
	const float AirReach = FMath::Max(5.f, CvAirReach.GetValueOnGameThread()) * 100.f;
	const auto WantAir = [&](ULocalLightComponent* L, EKind K)
	{
		if (!bAir || !L->IsVisible() || L->Intensity <= 0.f) return;
		const float D = float(FVector::Dist(EyeUE, L->GetComponentLocation()));
		if (D < AirReach) AirWants.Add({ L, K, D });
	};
	for (const TWeakObjectPtr<ULocalLightComponent>& W : Known)
	{
		ULocalLightComponent* L = W.Get();
		if (!L) continue;
		// (the flashlight and the truck's headlights set their own scattering each frame; the truck's, tagged a headlight, get the air)
		if (L->ComponentHasTag(S47Atmos::BeamTag)) { if (L->ComponentHasTag(HeadTag)) { WatchMove(L, Now); WantAir(L, EKind::Head); } continue; }
		// (the town patrol car's bar sets its own scattering: S47Props::UpdateBeacon; it gets the air)
		if (L->GetName().StartsWith(TEXT("PropBeaconBeam"))) { WantAir(L, EKind::Bar); continue; }
		const bool bGasLight = GasLights.Contains(L);
		const EKind K = KindOf(L->GetName(), L->ComponentTags, bGasLight, L->MaxDrawDistance > 0.f);
		if (K == EKind::None || (K == EKind::Gas && !bGas)) continue;
		if (K == EKind::Head) WatchMove(L, Now);
		if (!S47Atmos::OwnsLight(L)) WantAir(L, K);
		// a wall lamp's halo is made the first time it is seen lit at night (and kept for the world)
		if (WantsHalo(L, K) && !Halos.Contains(L) && L->IsVisible() && L->Intensity > 0.f) { FHalo H; if (MakeHalo(L, H)) Halos.Add(L, H); }
		if (!bAir || S47Atmos::OwnsLight(L)) continue; // (a fog pocket's or the haze's beam pass's lamp is theirs)
		const float D = float(FVector::Dist(EyeUE, L->GetComponentLocation()));
		if (D < Reach) Cands.Add({ L, K, D });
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
		StepAir(World, EyeUE, Night, AirWants);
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
		const float K = Night * float(FMath::Clamp((Reach - C.Dist) / Fade, 0.f, 1.f)) * (C.Kind == EKind::Head ? StillOf(L) : 1.f);
		F->K = K; F->bPoint = L->IsA<UPointLightComponent>() && !L->IsA<USpotLightComponent>();
		F->bFarm = FlatOn() && IsFarmLamp(L->GetName());
		const float Set = FMath::Lerp(F->Orig, LiftTarget(*F, F->Orig), K);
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
	if (!F) return Otherwise;
	F->Orig = Otherwise;
	F->Set = FMath::Lerp(Otherwise, LiftTarget(*F, Otherwise), FMath::Clamp(F->K, 0.f, 1.f));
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
	for (int32 I = 0; I < AirsNow && I < Airs.Num(); ++I)
		if (const ULocalFogVolumeComponent* F = Airs[I].F.Get())
			UE_LOG(LogS47LampLift, Display, TEXT("S47: lamp lift %s: air %d at %s, %.1f m round, extinction %.3f"), *Label, I, *F->GetComponentLocation().ToCompactString(), F->GetComponentScale().X * 5.f, F->RadialFogExtinction);
	UE_LOG(LogS47LampLift, Display, TEXT("S47: lamp lift %s: %d lifted, %d halos drawn, %d air pockets (switch %d, gas %d)"), *Label, Lifts.Num(), HalosNow, AirsNow, On() ? 1 : 0, GasOn() ? 1 : 0);
}

bool S47LampLift::SelfTest(TArray<FString>& Lines)
{
	using namespace S47LampLiftLocal;
	bool bOk = true;
	const auto Check = [&](bool V, const TCHAR* Text) { Lines.Add(FString::Printf(TEXT("%s lamp lift: %s"), V ? TEXT("PASS") : TEXT("FAIL"), Text)); bOk &= V; };
	const TArray<FName> None;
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
	Check(TargetFor(EKind::Street, 0.f, false) > 1.f && TargetFor(EKind::Wall, 7.5f, true) == 7.5f && TargetFor(EKind::Bar, 1.2f, true) < TargetFor(EKind::Bar, 1.2f, false)
		&& TargetFor(EKind::None, .6f, false) == .6f, TEXT("a lamp is lifted, never lowered; a bar's point lamp gets half its beams'"));
	return bOk;
}
