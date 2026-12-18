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
	bool bTestOn = true;
	constexpr float ReachM = 60.f, EveryS = .25f;
	constexpr int32 MaxLamps = 24;
	constexpr float StreetScatter = 3.f, WallScatter = 3.f, GasMul = 5.f, BarScatterV = 6.f, HeadScatterV = 3.f, HeadGain = 3.f;
	constexpr float HaloShareV = 0.f, WallHaloV = 0.f, WallHaloSizeV = .55f, HaloReachM = 220.f;
	constexpr float BarHaloV = .05f, BarHaloSizeV = .9f, BarWashV = 160.f;
	constexpr int32 MotesCount = 3;
	constexpr float MoteReachM = 30.f, MoteKV = .45f;
	constexpr int32 AirCount = 8, AirReduced = 4;
	constexpr float AirKV = .03f, AirReachM = 60.f, AirSizeV = 1.f, AirPhaseV = .45f;
	constexpr float AirCarStillSpeed = 1.5f, AirCarStillFade = .5f;
	constexpr float AirTopM = .5f, AirPointMax = .03f, AirFarmK = .25f, FarmMax = 1.5f;
	constexpr float AirTownReachM = 120.f, AirViewConeDeg = 65.f, AirFadeS = .4f;

	constexpr bool FlatOn() { return true; }
	constexpr bool CarStillOn() { return true; }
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
		constexpr float Limit = AirCarStillSpeed;
		constexpr float Rate = 1.f / AirCarStillFade;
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
		constexpr float FadeS = AirFadeS;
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
		const int32 Want = FMath::Min(AirCount, Tier.MaxCount);
		AirsNow = 0;
		if (Want <= 0 || Night <= .01f) { HideAir(); return; }
		constexpr bool bHold = true;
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
		constexpr float K0 = AirKV, SizeK = AirSizeV;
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
				if (!Sp || bFarm) Centre.Z = FMath::Min(float(Centre.Z), LampZ + (AirTopM - R) * 100.f);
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
			F->SetFogPhaseG(AirPhaseV);
			const float Fade = float(FMath::Clamp((Reach - W.Dist) / 1000.f, 0.f, 1.f));
			float Ext = K0 * (bFarm ? AirFarmK : AirShare(W.Kind)) * Night * Fade;
			if (bFlat && !Sp) Ext = FMath::Min(Ext, AirPointMax);
			Ext = FMath::Min(Ext, Tier.MaxExt); // (FX-LOOSE-20261125: the fog tier's ceiling; High's own values are under it)
			FAir& A = Airs[Slot];
			if (A.L.Get() != L) A.K = 0.f; // (a new lamp in this slot fades in from nothing)
			A.L = L; A.Ext0 = Ext; A.bHead = W.Kind == S47LampLift::EKind::Head; A.Target = 1.f;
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
		return F.bFarm ? FMath::Max(Orig, FMath::Min(T, FarmMax)) : T;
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
		H.Size = WallHaloSizeV; H.SizeY = H.Size;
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
		constexpr float Share = WallHaloV;
		constexpr float Reach = HaloReachM * 100.f;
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
				float Size = WallHaloSizeV;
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
		constexpr int32 Want = MotesCount;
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
		constexpr float Reach = MoteReachM * 100.f;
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
			S47FxPass::Apply(N, S47FxPass::BeamFrame(Len, Rad, MoteKV * Night * Fade, 0, FVector(18, 6, -2), S47FxPass::ETier::Low, S->GetLightColor()));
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

bool S47LampLift::On() { return S47LampLiftLocal::bTestOn; }
void S47LampLift::SetForTest(bool bEnabled) { S47LampLiftLocal::bTestOn = bEnabled; }
bool S47LampLift::GasOn() { return On(); }
float S47LampLift::HaloShare(float Otherwise) { return On() ? FMath::Max(Otherwise, S47LampLiftLocal::HaloShareV) : Otherwise; }
float S47LampLift::HaloSize(float Otherwise) { return Otherwise; }
float S47LampLift::HeadScatter(float Otherwise)
{
	using namespace S47LampLiftLocal;
	if (!On() || S47Atmos::GroundHeadTamed()) return Otherwise;
	return Otherwise * FMath::Lerp(1.f, HeadGain, FMath::Clamp(TruckStill, 0.f, 1.f));
}
float S47LampLift::BarScatter(float Otherwise) { return On() ? FMath::Max(Otherwise, S47LampLiftLocal::BarScatterV) : Otherwise; }
float S47LampLift::BarHaloShare() { return On() ? S47LampLiftLocal::BarHaloV : 0.f; }
float S47LampLift::BarHaloSize() { return S47LampLiftLocal::BarHaloSizeV; }
float S47LampLift::BarWash() { return On() ? S47LampLiftLocal::BarWashV : 0.f; }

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
	case EKind::Street: T = StreetScatter; break;
	case EKind::Wall: T = WallScatter; break;
	case EKind::Gas: T = Orig * S47Atmos::GroundGasLiftMul(GasMul); break; // (FOG-GAS: less in the ground fog)
	case EKind::Bar: T = BarScatterV * (bPoint ? .5f : 1.f); break;
	case EKind::Head: T = HeadScatterV; break;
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
	if (Now - CheckedAt < EveryS && Now >= CheckedAt) return;
	CheckedAt = Now;
	if (Now - KnownAt > 2.0 || Now < KnownAt) { KnownAt = Now; FindLights(World); }
	constexpr float Reach = ReachM * 100.f;
	const float Fade = 1500.f;
	const bool bGas = GasOn();
	// with Fog Off there is no volumetric fog to scatter in: the lights keep what they had (the halos stay: they are not fog)
	const bool bAir = FogTier > 0;
	// FX-LOOSE-20261125: the pockets' tier (count and density) as the graphics have it, the volumetric fog as the renderer has it
	{
		static IConsoleVariable* VolFog = IConsoleManager::Get().FindConsoleVariable(TEXT("r.VolumetricFog"));
		static IConsoleVariable* Into = IConsoleManager::Get().FindConsoleVariable(TEXT("r.LocalFogVolume.RenderIntoVolumetricFog"));
		TierNow = AirTierFor(true, FogTier, Effects, !VolFog || VolFog->GetInt() != 0, !Into || Into->GetInt() != 0, AirReduced);
		TierFog = FogTier; TierEffects = Effects;
	}
	struct FCand { ULocalLightComponent* L; EKind Kind; float Dist; float Reach; };
	TArray<FCand> Cands;
	TArray<FAirWant> AirWants;
	constexpr float TownM = AirTownReachM;
	// the camera's view (FX-LOOSE-20261125): zero when unknown, and then every lamp counts as in view
	FVector ViewFwd = FVector::ZeroVector;
	if (const APlayerController* Pc = World->GetFirstPlayerController(); Pc && Pc->PlayerCameraManager) ViewFwd = Pc->PlayerCameraManager->GetCameraRotation().Vector();
	constexpr float Cone = AirViewConeDeg, SizeK = AirSizeV;
	const auto WantAir = [&](ULocalLightComponent* L, EKind K)
	{
		if (!bAir || TierNow.MaxCount <= 0 || !L->IsVisible() || L->Intensity <= 0.f) return;
		const FVector At = L->GetComponentLocation();
		const float D = float(FVector::Dist(EyeUE, At));
		const float R = AirReachFor(K, L->GetName(), AirReachM, TownM) * 100.f;
		// (a lamp that has a pocket keeps counting as in view 15 degrees further out)
		const float HoldCone = HeldNow(L) ? FMath::Min(180.f, Cone + 15.f) : Cone;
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
	if (Cands.Num() > MaxLamps) Cands.SetNum(MaxLamps);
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
		TierNow.MaxCount, TierNow.MaxExt > 1e6f ? -1.f : TierNow.MaxExt, TierFog, TierEffects, AirTownReachM, 1);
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
		constexpr float Cap = FarmMax;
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
