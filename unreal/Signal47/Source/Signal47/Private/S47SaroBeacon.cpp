// SARO-BEACON-20261204: SARO's red obstruction lamps as a landmark and a tell (S47SaroBeacon.h).
#include "S47SaroBeacon.h"
#include "S47DishArray.h"
#include "S47FarmWorld.h"
#include "S47Main.h"
#include "S47Omen.h"
#include "S47PassCurve.h"
#include "S47SaroNight.h"
#include "S47SaroPower.h"
#include "S47Three.h"
#include "S47Web.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include <limits>

DEFINE_LOG_CATEGORY_STATIC(LogS47SaroBeacon, Log, All);

namespace S47SaroBeaconLocal
{
	TAutoConsoleVariable<int32> CvOn(TEXT("s47.look.SaroBeacon"), 1,
		TEXT("SARO-BEACON-20261204 (N-06): 1 two red obstruction lamps over SARO's array (a slow flasher on the tallest dish's rim, a steady lamp on the next), seen as points out to 4-5 km from the highway and the town; a craft passing over SARO dims them with the yard lamps and drops them dark, and they come back out of step for a few minutes. 0: none of it (exactly as before). Read each frame."));
	TAutoConsoleVariable<float> CvGain(TEXT("s47.look.SaroBeacon.Gain"), 5.f,
		TEXT("SARO-BEACON-20261204: the lamps' unlit red brightness at full (the title's red lamps have 5). 0..20."));
	TAutoConsoleVariable<float> CvSize(TEXT("s47.look.SaroBeacon.Size"), 1.f,
		TEXT("SARO-BEACON-20261204: the lamps' far size times this (1: about .09 degrees across, two or three pixels at 4 km). 0.25..4."));
	TAutoConsoleVariable<float> CvLumens(TEXT("s47.look.SaroBeacon.Lumens"), 500.f,
		TEXT("SARO-BEACON-20261204: the flasher's red point light at full near the array, lumens (the steady lamp's a third of it; 0: no lights)."));
	TAutoConsoleVariable<int32> CvHalo(TEXT("s47.look.SaroBeacon.Halo"), 1,
		TEXT("SARO-BEACON-20261205 (N-50): 1 each red lamp gets a dimmer, larger disc round it that grows with distance (none within 250 m, full from 1.5 km), so the lamps read as a slow red blink with a halo at 2 km; the same close up. 0: the bare point as before."));
	FAutoConsoleCommand CmdPass(TEXT("s47.look.SaroBeaconPass"), TEXT("SARO-BEACON-20261204: a made-up craft passes straight over SARO's flasher (about 30 s): the red lamps dim, drop dark and come back out of step."),
		FConsoleCommandDelegate::CreateLambda([] { S47SaroBeacon::DevPass(); }));

	constexpr double DevSide = 30., DevSpeed = 18., DevStart = 6., DevEnd = 30.;

	double Smooth(double A, double B, double X) { const double T = FMath::Clamp((X - A) / (B - A), 0., 1.); return T * T * (3. - 2. * T); }
	// a steady pseudo-random 0..1 for a whole number (the steady lamp's chatter, the same each run)
	double Hash01(int64 N) { return FMath::Frac(FMath::Abs(FMath::Sin(double(N) * 12.9898 + 4.1414) * 43758.5453)); }

	struct FGame
	{
		TWeakObjectPtr<AS47Web> Web;
		TWeakObjectPtr<UStaticMeshComponent> Lamp[2];
		TWeakObjectPtr<UMaterialInstanceDynamic> Mid[2];
		TWeakObjectPtr<UStaticMeshComponent> Halo[2];
		TWeakObjectPtr<UMaterialInstanceDynamic> HaloMid[2];
		float HaloKey[2] = { -1.f, -1.f };
		TWeakObjectPtr<UPointLightComponent> Light[2];
		int32 Dish[2] = { -1, -1 };
		FVector SaroAt[2] = { FVector::ZeroVector, FVector::ZeroVector }; // SARO's terms, three metres
		bool bPlaced = false, bMissing = false, bSaid = false;
		float Key[2] = { -1.f, -1.f };
		S47SaroBeacon::FRelay Relay;
		double K = 0, T = 0, DevT = -1, Peak = 0;
		FString PassId;
	};
	FGame& G() { static FGame S; return S; }

	void HideAll(FGame& S)
	{
		for (int32 I = 0; I < 2; ++I)
		{
			if (UStaticMeshComponent* C = S.Lamp[I].Get()) if (C->IsVisible()) C->SetVisibility(false);
			if (UStaticMeshComponent* H = S.Halo[I].Get()) if (H->IsVisible()) H->SetVisibility(false);
			if (UPointLightComponent* L = S.Light[I].Get()) if (L->IsVisible()) L->SetVisibility(false);
		}
	}
	void DestroyAll(FGame& S)
	{
		for (int32 I = 0; I < 2; ++I)
		{
			if (UStaticMeshComponent* C = S.Lamp[I].Get()) C->DestroyComponent();
			if (UPointLightComponent* L = S.Light[I].Get()) L->DestroyComponent();
			if (UStaticMeshComponent* H = S.Halo[I].Get()) H->DestroyComponent();
			S.Halo[I].Reset(); S.HaloMid[I].Reset(); S.HaloKey[I] = -1.f;
			S.Lamp[I].Reset(); S.Mid[I].Reset(); S.Light[I].Reset(); S.Key[I] = -1.f; S.Dish[I] = -1;
		}
		S.bPlaced = false; S.bSaid = false;
	}
	// the areas the lamps are drawn in, and SARO's place there (as SARO-FAR: the road's and the town's areas have the station's ground at
	// the road-local place; the heights alike)
	bool AreaAt(const FString& Area, const FVector& Saro, FVector& Out)
	{
		if (Area == TEXT("saro")) { Out = Saro; return true; }
		if (Area == TEXT("road") || Area == TEXT("diner")) { Out = S47FarmWorld::RoadToArea(Area, Saro + FVector(24, 0, -300)); return true; }
		return false;
	}
	// the tallest dish (by its scale: the rim's top moves as it points) and the next tallest at least SteadyApartM from it
	void Pick(FGame& S, const FS47DishArray& D)
	{
		S.Dish[0] = S.Dish[1] = -1;
		for (int32 I = 0; I < D.Dishes.Num(); ++I) if (S.Dish[0] < 0 || D.Dishes[I].Scale > D.Dishes[S.Dish[0]].Scale) S.Dish[0] = I;
		if (S.Dish[0] < 0) return;
		const FS47Dish& A = D.Dishes[S.Dish[0]];
		for (int32 I = 0; I < D.Dishes.Num(); ++I)
		{
			if (I == S.Dish[0] || FVector2D(D.Dishes[I].X - A.X, D.Dishes[I].Z - A.Z).Size() < S47SaroBeacon::SteadyApartM) continue;
			if (S.Dish[1] < 0 || D.Dishes[I].Scale > D.Dishes[S.Dish[1]].Scale) S.Dish[1] = I;
		}
		if (S.Dish[1] < 0) S.Dish[1] = S.Dish[0]; // (one dish only: the steady lamp on its feed, below)
	}
	FVector LampOn(const FGame& S, const FS47DishArray& D, int32 Which)
	{
		const int32 I = S.Dish[Which];
		if (!D.Dishes.IsValidIndex(I)) return FVector::ZeroVector;
		const double Sc = D.Dishes[I].Scale;
		if (Which == 1 && S.Dish[1] == S.Dish[0]) return D.BeaconAt(I) + FVector(0, .6 * Sc, 0);
		return D.RimTopAt(I) + FVector(0, .25 * Sc, 0);
	}
	// bAdd: the additive unlit material (the halos: they only add light, nothing behind them is hidden, so no star is covered); else opaque
	UStaticMeshComponent* MakeLamp(AS47Web* W, int32 I, TWeakObjectPtr<UMaterialInstanceDynamic>& Mid, bool bAdd = false)
	{
		UStaticMesh* Ball = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
		UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, bAdd ? TEXT("/Game/Web/Base/M_Web_Unlit_Add.M_Web_Unlit_Add") : TEXT("/Game/Web/Base/M_Web_Unlit_Opaque.M_Web_Unlit_Opaque"));
		if (!Ball || !Base || !W->GetRootComponent()) return nullptr;
		UMaterialInstanceDynamic* D = UMaterialInstanceDynamic::Create(Base, W);
		// unlit, as the title's red lamps (S47Flow MENU-SHOTS): its colour is its light
		D->SetVectorParameterValue(TEXT("Color"), FLinearColor::Black); D->SetScalarParameterValue(TEXT("UseMap"), 0.f);
		D->SetScalarParameterValue(TEXT("UseInstanceColor"), 0.f); D->SetScalarParameterValue(TEXT("Untonemapped"), 0.f);
		if (bAdd) D->SetScalarParameterValue(TEXT("Opacity"), 1.f); // (M_Web_Unlit_Add reads "Color" as its light, as S47Sky's moon and the dish haze set it)
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(W, *FString::Printf(TEXT("S47SaroBeacon%d"), I));
		C->SetupAttachment(W->GetRootComponent()); C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(Ball); C->SetMaterial(0, D);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCollisionResponseToAllChannels(ECR_Ignore); C->SetGenerateOverlapEvents(false); C->SetCanEverAffectNavigation(false);
		C->SetCastShadow(false); C->bAffectDistanceFieldLighting = false; C->bAffectDynamicIndirectLighting = false; C->bVisibleInReflectionCaptures = false; C->bVisibleInRealTimeSkyCaptures = false;
		C->SetVisibility(false); C->RegisterComponent();
		Mid = D;
		return C;
	}
	UPointLightComponent* MakeLight(AS47Web* W, int32 I)
	{
		if (!W->GetRootComponent()) return nullptr;
		UPointLightComponent* L = NewObject<UPointLightComponent>(W, *FString::Printf(TEXT("S47SaroBeaconLight%d"), I));
		L->SetupAttachment(W->GetRootComponent()); L->SetMobility(EComponentMobility::Movable);
		L->SetIntensityUnits(ELightUnits::Lumens); L->SetLightColor(FLinearColor(1.f, .08f, .04f));
		L->SetAttenuationRadius(2500.f); L->SetSourceRadius(15.f); L->SetCastShadows(false); L->SetVolumetricScatteringIntensity(0.f);
		L->SetIntensity(0.f); L->SetVisibility(false); L->RegisterComponent();
		return L;
	}
}

namespace SSB = S47SaroBeaconLocal;

bool S47SaroBeacon::On() { return SSB::CvOn.GetValueOnGameThread() != 0; }
bool S47SaroBeacon::HaloOn() { return SSB::CvHalo.GetValueOnGameThread() != 0; }
double S47SaroBeacon::HaloAmount(double DistM)
{
	if (!HaloOn() || !FMath::IsFinite(DistM)) return 0.;
	return SSB::Smooth(HaloNearM, HaloFarM, DistM);
}

double S47SaroBeacon::FlashShape(double P)
{
	if (!FMath::IsFinite(P)) return 0;
	P = FMath::Frac(P);
	return P < .06 ? P / .06 : P < .30 ? 1. : P < .36 ? 1. - (P - .30) / .06 : 0.;
}

double S47SaroBeacon::OutOfStep(const FRelay& R)
{
	return R.Since < 0 || R.bDead ? 0. : 1. - SSB::Smooth(.5 * RecoverS, RecoverS, R.Since);
}

double S47SaroBeacon::PeriodAt(const FRelay& R)
{
	const double O = OutOfStep(R);
	// (the flasher's timer warming up: quicker at first, wandering, back to PeriodS as it settles)
	return PeriodS * (1. + O * (.4 * FMath::Sin(R.Since * .7) - .3));
}

int32 S47SaroBeacon::StepRelay(FRelay& R, double K, double Dt)
{
	if (!FMath::IsFinite(Dt) || Dt < 0) Dt = 0;
	if (!FMath::IsFinite(K)) K = 0;
	int32 Said = 0;
	if (!R.bDead && K > DropK) { R.bDead = true; R.Since = -1; ++R.Drops; Said = 1; }
	else if (R.bDead && K <= .001) { R.bDead = false; R.Since = 0; R.Ph = .4; Said = -1; } // (the flasher's timer restarts dark)
	else if (R.Since >= 0) { R.Since += Dt; if (R.Since > RecoverS) R.Since = -1; }
	if (!R.bDead) R.Ph = FMath::Frac(R.Ph + Dt / FMath::Max(.5, PeriodAt(R)));
	return Said;
}

S47SaroBeacon::FLevels S47SaroBeacon::LevelsOf(const FRelay& R, double K, double T, double Floor)
{
	FLevels L;
	if (R.bDead) return L;
	const double Scale = S47PassCurve::LampScale(FMath::IsFinite(K) ? K : 0., T, Floor);
	L.Flash = FlashShape(R.Ph) * Scale;
	L.Steady = Scale;
	if (R.Since >= 0)
	{
		if (R.Since < FlashBackS) L.Flash = 0;
		if (R.Since < SteadyBackS) L.Steady = 0;
		else
		{
			// the steady lamp's relay chatters: in quarter-second slots, out in some, a little low in others, fewer as it settles
			const double O = OutOfStep(R);
			const int64 Slot = int64(FMath::FloorToDouble(R.Since * 4.));
			const double H = SSB::Hash01(Slot);
			if (H < .4 * O) L.Steady = 0;
			else L.Steady *= 1. - .3 * O * SSB::Hash01(Slot + 7919);
		}
	}
	return L;
}

void S47SaroBeacon::DevPass()
{
	SSB::G().DevT = 0;
	UE_LOG(LogS47SaroBeacon, Display, TEXT("S47: beacon dev pass: a made-up craft over SARO's flasher, about %.0f s"), SSB::DevEnd);
}

FString S47SaroBeacon::DevState()
{
	const SSB::FGame& S = SSB::G();
	return FString::Printf(TEXT("beacon %s: K %.2f, %s, out of step %.0f%%, drops %d%s"), On() ? TEXT("on") : TEXT("off (s47.look.SaroBeacon 0)"), S.K,
		S.Relay.bDead ? TEXT("dark (relay dropped)") : S.Relay.Since >= 0 ? *FString::Printf(TEXT("back %.0f s ago"), S.Relay.Since) : TEXT("lit in step"),
		100. * OutOfStep(S.Relay), S.Relay.Drops, S.bPlaced ? TEXT("") : TEXT(", not placed"));
}

FVector S47SaroBeacon::FlasherAt(const FString& Area)
{
	const SSB::FGame& S = SSB::G();
	FVector Out = FVector::ZeroVector;
	if (!On() || !S.bPlaced || !SSB::AreaAt(Area, S.SaroAt[0], Out)) return FVector::ZeroVector;
	return Out;
}

void S47SaroBeacon::Step(AS47Web* W, double Daylight, const FVector& EyeUE)
{
	SSB::FGame& S = SSB::G();
	if (!On() || !W || !W->GetWorld())
	{
		// (the switch 0: nothing made; what was made is hidden and the pass forgotten)
		SSB::HideAll(S); S.K = 0; S.DevT = -1; S.Relay = FRelay();
		return;
	}
	if (S.Web.Get() != W) { SSB::DestroyAll(S); S.Web = W; S.Relay = FRelay(); S.K = 0; S.bMissing = false; }
	US47Main* M = US47Main::Get(W);
	FS47DishArray* D = M && M->SaroNight && M->SaroNight->Dishes.IsValid() ? M->SaroNight->Dishes.Get() : nullptr;
	const FString Area = W->Area();
	FVector Probe;
	if (!M || !M->IsFreeform() || !D || D->Dishes.Num() == 0 || !SSB::AreaAt(Area, FVector::ZeroVector, Probe)) { SSB::HideAll(S); return; }
	double Dt = W->GetWorld()->GetDeltaSeconds();
	if (!FMath::IsFinite(Dt) || Dt < 0) Dt = 0;
	Dt = FMath::Min(Dt, .25);
	S.T += Dt;
	if (S.Dish[0] < 0 || !D->Dishes.IsValidIndex(S.Dish[0]) || !D->Dishes.IsValidIndex(S.Dish[1])) SSB::Pick(S, *D);
	if (S.Dish[0] < 0) { SSB::HideAll(S); return; }
	FVector At[2];
	for (int32 I = 0; I < 2; ++I) { S.SaroAt[I] = SSB::LampOn(S, *D, I); SSB::AreaAt(Area, S.SaroAt[I], At[I]); }
	S.bPlaced = true;
	if (!S.bSaid)
	{
		S.bSaid = true;
		UE_LOG(LogS47SaroBeacon, Display, TEXT("S47: SARO beacons: flasher on %s's rim (scale %.2f) at %s, steady on %s %s at %s, %.0f m apart (three, SARO's terms)"),
			*D->Dishes[S.Dish[0]].Id, D->Dishes[S.Dish[0]].Scale, *S.SaroAt[0].ToString(), *D->Dishes[S.Dish[1]].Id, S.Dish[1] == S.Dish[0] ? TEXT("feed") : TEXT("rim"),
			*S.SaroAt[1].ToString(), FVector::Dist(S.SaroAt[0], S.SaroAt[1]));
	}

	// the pass: a real craft (the omen's, in the area the player is in) over either lamp, on the pass curve's own distance rule
	const FVector Eye = S47Three::ToThree(EyeUE);
	double Target = 0;
	FString Best;
	if (M->Omen)
		for (const FS47OmenSource& Src : M->Omen->Sources())
		{
			if (!S47PassCurve::IsCraftSource(Src.Id)) continue;
			for (int32 I = 0; I < 2; ++I)
			{
				const double Tk = S47PassCurve::TargetFor(FVector2D(Src.At.X - At[I].X, Src.At.Z - At[I].Z).Size());
				if (Tk > Target) { Target = Tk; Best = Src.Id; }
			}
		}
	// (the yard's own curve while the eye is among the yard's lamps: they go down together)
	if (Area == TEXT("saro") && FVector2D(Eye.X - At[0].X, Eye.Z - At[0].Z).Size() < S47PassCurve::TaperToM + 150.)
	{
		const double Yard = S47PassCurve::CurrentK();
		if (Yard > Target) { Target = Yard; Best = TEXT("yard curve"); }
	}
	if (S.DevT >= 0)
	{
		S.DevT += Dt;
		if (S.DevT > SSB::DevEnd) S.DevT = -1;
		else
		{
			const double Along = SSB::DevSpeed * (S.DevT - SSB::DevStart);
			const double Tk = S47PassCurve::TargetFor(FMath::Sqrt(SSB::DevSide * SSB::DevSide + Along * Along));
			if (Tk > Target) { Target = Tk; Best = TEXT("dev:beacon"); }
		}
	}
	S.K = S47PassCurve::NextK(true, S.K, Target, Dt);
	if (S.K > S.Peak) { S.Peak = S.K; if (!Best.IsEmpty()) S.PassId = Best; }
	const int32 Said = StepRelay(S.Relay, S.K, Dt);
	if (Said > 0)
	{
		UE_LOG(LogS47SaroBeacon, Display, TEXT("S47: beacon dark for pass (near %.1f, %s, the eye %.0f m from the flasher, in %s)"), S.K, S.PassId.IsEmpty() ? TEXT("?") : *S.PassId,
			FVector2D(Eye.X - At[0].X, Eye.Z - At[0].Z).Size(), *Area);
	}
	else if (Said < 0)
	{
		UE_LOG(LogS47SaroBeacon, Display, TEXT("S47: beacon back after pass (%s, peak %.2f): flasher in %.1f s, steady in %.1f s, out of step for %.0f s"), S.PassId.IsEmpty() ? TEXT("?") : *S.PassId, S.Peak, FlashBackS, SteadyBackS, RecoverS);
		S.Peak = 0; S.PassId.Reset();
	}
	if (S.K <= 0 && !S.Relay.bDead) { S.Peak = 0; S.PassId.Reset(); }

	// dusk to dawn (the yard's photocell curve) and with SARO's power
	const double Night = 1. - SSB::Smooth(.05, .45, FMath::Clamp(Daylight, 0., 1.));
	double Power = 1;
	if (M->SaroNight->Power.IsValid() && M->SaroNight->Power->Out()) Power = FMath::Clamp(M->SaroNight->Power->Inner, 0., 1.);
	const FLevels Lv = LevelsOf(S.Relay, S.K, S.T, S47PassCurve::Floor());
	const double Level[2] = { Lv.Flash * Night * Power, Lv.Steady * Night * Power };
	if (Night * Power <= .002 && !S.Lamp[0].IsValid()) return; // (nothing made by day)

	FVector Cam = EyeUE;
	if (const APlayerController* PC = W->GetWorld()->GetFirstPlayerController()) if (PC->PlayerCameraManager) Cam = PC->PlayerCameraManager->GetCameraLocation();
	const float Gain = FMath::Clamp(SSB::CvGain.GetValueOnGameThread(), 0.f, 20.f);
	const double Size = FMath::Clamp(double(SSB::CvSize.GetValueOnGameThread()), .25, 4.);
	const float Lumens = FMath::Max(0.f, SSB::CvLumens.GetValueOnGameThread());
	for (int32 I = 0; I < 2; ++I)
	{
		if (!S.Lamp[I].IsValid() && !S.bMissing)
		{
			S.Lamp[I] = SSB::MakeLamp(W, I, S.Mid[I]);
			if (!S.Lamp[I].IsValid()) { S.bMissing = true; UE_LOG(LogS47SaroBeacon, Warning, TEXT("S47: SARO beacons: the sphere or the unlit material did not load")); }
		}
		if (!S.Halo[I].IsValid() && S.Lamp[I].IsValid() && HaloOn()) S.Halo[I] = SSB::MakeLamp(W, I + 2, S.HaloMid[I], true);
		UStaticMeshComponent* C = S.Lamp[I].Get();
		UStaticMeshComponent* Ha = S.Halo[I].Get();
		const FVector AtUE = S47Three::ToUE(At[I]);
		const double DistM = FVector::Dist(Cam, AtUE) / 100.;
		const bool bLit = Level[I] > .002 && Gain > 0;
		if (C)
		{
			if (C->IsVisible() != bLit) C->SetVisibility(bLit);
			if (bLit)
			{
				C->SetWorldLocationAndRotation(AtUE, FQuat::Identity);
				C->SetWorldScale3D(FVector(FMath::Max(LensM, DistM * SizeK * Size)));
				const float Key = float(Level[I]) * Gain;
				if (FMath::Abs(Key - S.Key[I]) > .002f)
					if (UMaterialInstanceDynamic* Mid = S.Mid[I].Get()) { S.Key[I] = Key; Mid->SetVectorParameterValue(TEXT("Color"), FLinearColor(1.f, .07f, .035f) * Key); }
			}
		}
		// N-50: the halo, a dimmer and larger disc on the same centre (the lamp is nearer the eye, so it draws over it); far off only
		const double HaloA = bLit ? HaloAmount(DistM) : 0.;
		if (Ha)
		{
			const bool bHalo = HaloA > .01;
			if (Ha->IsVisible() != bHalo) Ha->SetVisibility(bHalo);
			if (bHalo)
			{
				// (centred a halo-radius behind the lamp along the eye's line, so its near face is behind the lamp's: the lamp draws over it)
				const double HS = FMath::Max(LensM, DistM * SizeK * Size) * HaloK * HaloA;
				Ha->SetWorldLocation(AtUE + (AtUE - Cam).GetSafeNormal() * (50. * HS));
				Ha->SetWorldScale3D(FVector(HS));
				const float HKey = float(Level[I]) * Gain * float(HaloDim);
				if (FMath::Abs(HKey - S.HaloKey[I]) > .002f)
					if (UMaterialInstanceDynamic* HM = S.HaloMid[I].Get()) { S.HaloKey[I] = HKey; HM->SetVectorParameterValue(TEXT("Color"), FLinearColor(1.f, .07f, .035f) * HKey); }
			}
		}
		// the near red light on the dish (SARO's area, the eye within LightReachM): two at most, no shadow, nothing in the air
		const bool bNear = Area == TEXT("saro") && FVector2D(Eye.X - At[I].X, Eye.Z - At[I].Z).Size() < LightReachM && Lumens > 0 && bLit;
		if (bNear && !S.Light[I].IsValid()) S.Light[I] = SSB::MakeLight(W, I);
		if (UPointLightComponent* L = S.Light[I].Get())
		{
			if (L->IsVisible() != bNear) L->SetVisibility(bNear);
			if (bNear)
			{
				L->SetWorldLocation(AtUE + FVector(0, 0, 60.));
				L->SetIntensity(float(Level[I]) * Lumens * (I == 0 ? 1.f : .33f));
			}
		}
	}
}

bool S47SaroBeacon::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&Lines, &bOk](bool b, const FString& What) { Lines.Add(FString::Printf(TEXT("%s saro beacon: %s"), b ? TEXT("PASS") : TEXT("FAIL"), *What)); bOk &= b; };
	const double Fl = S47PassCurve::LampFloor;
	// runs a relay for Secs at K, counting the flasher's rises and the share of time it and the steady lamp are lit
	struct FRun { int32 Flashes = 0; double FlashLit = 0, SteadyLit = 0, SteadyMin = 1, SteadyMax = 0; };
	auto Run = [Fl](FRelay& R, double K, double Secs, double T0 = 0)
	{
		FRun Out;
		const double Dt = 1. / 60.;
		const int32 N = FMath::RoundToInt(Secs / Dt);
		bool bWas = LevelsOf(R, K, T0, Fl).Flash > .5;
		for (int32 I = 0; I < N; ++I)
		{
			StepRelay(R, K, Dt);
			const FLevels L = LevelsOf(R, K, T0 + I * Dt, Fl);
			const bool bNow = L.Flash > .5;
			Out.Flashes += bNow && !bWas; bWas = bNow;
			Out.FlashLit += (L.Flash > .5 ? Dt : 0) / Secs; Out.SteadyLit += (L.Steady > .5 ? Dt : 0) / Secs;
			Out.SteadyMin = FMath::Min(Out.SteadyMin, L.Steady); Out.SteadyMax = FMath::Max(Out.SteadyMax, L.Steady);
		}
		return Out;
	};
	// 1: in step: 30 to 40 flashes a minute, about a third lit, the steady lamp exactly steady
	{
		FRelay R;
		const FRun A = Run(R, 0, 60);
		Check(A.Flashes >= 30 && A.Flashes <= 40 && A.FlashLit > .25 && A.FlashLit < .4 && A.SteadyMin == 1 && A.SteadyMax == 1 && FlashShape(.2) == 1 && FlashShape(.5) == 0,
			FString::Printf(TEXT("in step: %d flashes a minute, lit %.0f%% of the time, the steady lamp at 1 throughout"), A.Flashes, 100 * A.FlashLit));
	}
	// 2: a pass below the drop dims both on the pass curve's own scale (the yard lamps' too)
	{
		FRelay R;
		bool bSame = true;
		for (double T = 0; T < 5; T += .05) { const FLevels L = LevelsOf(R, .25, T, Fl); bSame &= FMath::IsNearlyEqual(L.Steady, S47PassCurve::LampScale(.25, T, Fl), 1e-12) && L.Steady < 1 && L.Steady > 0; }
		Check(bSame && !R.bDead && StepRelay(R, .3, .1) == 0 && !R.bDead, TEXT("a pass under K .35 dims both lamps by LampScale, the relay holds"));
	}
	// 3: past the drop both go dark and stay dark while the craft is near; back when it has gone (K 0)
	{
		FRelay R;
		const int32 Drop = StepRelay(R, .5, .1);
		const FLevels Dark = LevelsOf(R, .5, 1, Fl);
		const int32 Still = StepRelay(R, .2, .1);
		const FLevels StillDark = LevelsOf(R, .2, 1, Fl);
		const int32 Back = StepRelay(R, 0, .1);
		Check(Drop == 1 && R.Drops == 1 && Dark.Flash == 0 && Dark.Steady == 0 && Still == 0 && StillDark.Flash == 0 && StillDark.Steady == 0 && Back == -1 && !R.bDead && R.Since == 0,
			TEXT("past K .35 the relay drops: both dark until K is back to 0, then they come back"));
	}
	// 4: back out of step: both dark at first, the flasher before the steady lamp, then the flasher's rate off and the steady lamp chattering
	{
		FRelay R;
		StepRelay(R, .5, .1); StepRelay(R, 0, .1);
		const FRun First = Run(R, 0, FlashBackS - .2);       // (both dark)
		const FRun Between = Run(R, 0, SteadyBackS - FlashBackS); // (the flasher back, the steady lamp still dark)
		const FRun Off = Run(R, 0, 60);                      // (out of step: the first minute after)
		Check(First.Flashes == 0 && First.SteadyMax == 0 && Between.Flashes >= 1 && Between.SteadyMax == 0,
			FString::Printf(TEXT("coming back: dark %.1f s, the flasher first (%d flashes), the steady lamp at %.1f s"), FlashBackS, Between.Flashes, SteadyBackS));
		Check((Off.Flashes < 30 || Off.Flashes > 40) && Off.SteadyMin == 0 && Off.SteadyLit > .3 && Off.SteadyLit < .95,
			FString::Printf(TEXT("out of step in the first minute: %d flashes, the steady lamp lit %.0f%% of it, out at times"), Off.Flashes, 100 * Off.SteadyLit));
		const FRun Late = Run(R, 0, RecoverS);
		const FRun Again = Run(R, 0, 60);
		Check(R.Since < 0 && PeriodAt(R) == PeriodS && Again.Flashes >= 30 && Again.Flashes <= 40 && Again.SteadyMin == 1 && Late.Flashes > 0,
			FString::Printf(TEXT("in step again after %.0f s: %d flashes a minute, the steady lamp steady"), RecoverS, Again.Flashes));
	}
	// 6: the halo: none close up, full far off, smooth, nothing for a bad distance
	{
		const bool bHalo = HaloOn();
		Check(!bHalo || (HaloAmount(100) == 0 && HaloAmount(HaloNearM) == 0 && HaloAmount(2000) == 1 && HaloAmount(900) > 0 && HaloAmount(900) < 1 && HaloAmount(std::numeric_limits<double>::quiet_NaN()) == 0),
			TEXT("halo: none within 250 m, full from 1.5 km, smooth between, bad distance 0"));
		Check(bHalo || HaloAmount(2000) == 0, TEXT("halo off (s47.look.SaroBeacon.Halo 0): no halo at any distance"));
	}
	// 5: bad numbers
	{
		FRelay R;
		const int32 A = StepRelay(R, std::numeric_limits<double>::quiet_NaN(), .1);
		const double Ph = R.Ph;
		StepRelay(R, 0, -1);
		const FLevels L = LevelsOf(R, std::numeric_limits<double>::quiet_NaN(), 0, Fl);
		Check(A == 0 && !R.bDead && R.Ph == Ph && L.Steady == 1 && FlashShape(std::numeric_limits<double>::quiet_NaN()) == 0, TEXT("a bad K drops nothing, a bad step moves nothing"));
	}
	return bOk;
}
