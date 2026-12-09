#include "S47FxLift.h"
#include "S47Fx.h"
#include "S47SkyFlicker.h"
#include "S47Web.h"
#include "Components/LocalFogVolumeComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "NiagaraComponent.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Misc/App.h"
#include "CoreGlobals.h"
#include "UObject/GarbageCollection.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47FxLift, Log, All);

// FX-LIFT-SKY-20261125 (S47FxLift.h).
namespace S47FxLiftLocal
{
	TAutoConsoleVariable<int32> CvSky(TEXT("s47.fx.SkyGlow"), 1, TEXT("FX-LIFT: 1 gives every sky and formation light an NS_S47_Glow (core, halo, slow rays; motes and a weak hazed point light when near), as the drone lights; 0 the sprites alone, as before."));
	TAutoConsoleVariable<int32> CvUfo(TEXT("s47.fx.UfoLift"), 1, TEXT("FX-LIFT: 1 lifts the craft (highway UFO, close passes, abduction, cow lift, taken): NS_S47_Ufo at its belly, dust in its cone, a volumetric light cone, Lumen bounce on the ground, dust and sparks on arrival and leaving; 0 the old look."));
	TAutoConsoleVariable<int32> CvBig(TEXT("s47.fx.BigNightLift"), 1, TEXT("FX-LIFT: 1 gives the big night's head, points, foot and flash an NS_S47_Glow, a hazed lamp at its foot when near and ground dust; 0 the old look."));
	TAutoConsoleVariable<int32> CvFogReach(TEXT("s47.fx.FogReach"), 1, TEXT("FX-LIFT: 1 lets a lifted light near the eye ask the volumetric fog to reach out to it (at most 320 m, only while it is up); 0 never."));
	TAutoConsoleVariable<float> CvSkySize(TEXT("s47.fx.SkyGlowSize"), 1.f, TEXT("FX-LIFT: a sky light's glow size on its halo sprite's size (.5 to 4; FX-LIFT-R2: round 1 sized it on the tiny core, so its halo and rays hid inside the core)."));
	TAutoConsoleVariable<int32> CvSkySprite(TEXT("s47.fx.SkyGlowSprite"), 1, TEXT("FX-LIFT-R2: 1 the sky light's own sprite keeps its halo and glare streaks whole under the glow (Tom: the lights should look like the drone lights, core, halo and rays, not less); 0 round 1: its halo to a third and its streaks gone."));
	TAutoConsoleVariable<float> CvUfoAir(TEXT("s47.fx.UfoAir"), .035f, TEXT("FX-LIFT-R2: the craft's beam stands in a soft pocket of air this dense (radial extinction per metre at its middle; round 1 had none and the night air is too thin for the cone to show); 0 none."));
	TAutoConsoleVariable<float> CvUfoDust(TEXT("s47.fx.UfoBeamDust"), .35f, TEXT("FX-LIFT-R2: the dust in the craft's cone, its share (round 1's 1 read as a stack of pink balls down the beam)."));
	TAutoConsoleVariable<float> CvSkyGain(TEXT("s47.fx.SkyGlowGain"), 1.f, TEXT("FX-LIFT: a sky light's glow brightness, times this (0 to 4)."));
	double Smooth(double E0, double E1, double X)
	{
		if (!FMath::IsFinite(X)) return 0;
		const double K = FMath::Clamp((X - E0) / FMath::Max(1e-6, E1 - E0), 0.0, 1.0);
		return K * K * (3 - 2 * K);
	}
	double Pick(S47FxPass::ETier T, double Low, double Medium, double High) { return T == S47FxPass::ETier::Low ? Low : T == S47FxPass::ETier::Medium ? Medium : High; }
	bool Live(const UObject* O) { return IsValid(O) && !O->HasAnyFlags(RF_BeginDestroyed | RF_FinishDestroyed); }
	bool CanTouch(const AS47Web* W)
	{
		return !IsEngineExitRequested() && !IsGarbageCollecting() && Live(W) && !W->IsActorBeingDestroyed() && IsValid(W->GetWorld()) && !W->GetWorld()->bIsTearingDown;
	}
	float AskedCm = 0.f;
	uint64 AskedFrame = 0;
	constexpr uint64 AskFrames = 30;
	UPointLightComponent* NewPoint(AS47Web* W, const TCHAR* Name, float Scatter)
	{
		auto* L = NewObject<UPointLightComponent>(W, MakeUniqueObjectName(W, UPointLightComponent::StaticClass(), FName(Name)));
		L->SetupAttachment(W->GetRootComponent()); L->SetMobility(EComponentMobility::Movable);
		L->SetIntensityUnits(ELightUnits::Candelas); L->SetUseInverseSquaredFalloff(true); L->SetIntensity(0);
		L->SetAttenuationRadius(15000); L->SetSourceRadius(120); L->SetSoftSourceRadius(300);
		// no shadow: the one shadow of each effect is its owner's (the presentation's ground light, the strange lights' budget)
		L->SetCastShadows(false); L->SetCastVolumetricShadow(false);
		// over 1.01, so the night haze's beam pass leaves it alone (S47Atmos::StepBeams); Lumen bounces it
		L->SetVolumetricScatteringIntensity(Scatter); L->SetIndirectLightingIntensity(1.f); L->SetSpecularScale(.3f);
		L->SetVisibility(false); L->RegisterComponent();
		return L;
	}
	void Off(UNiagaraComponent* C) { if (C && C->IsActive()) C->DeactivateImmediate(); }
	void On(UNiagaraComponent* C) { if (C && !C->IsActive()) C->Activate(true); }
	void Dark(ULightComponent* L) { if (L && L->IsVisible()) { L->SetIntensity(0); L->SetVisibility(false); } }
}
namespace SFL = S47FxLiftLocal;

bool S47FxLift::SkyGlowKeepsSprite() { return SFL::CvSkySprite.GetValueOnGameThread() != 0; }
bool S47FxLift::SkyGlowOn() { return SFL::CvSky.GetValueOnGameThread() != 0; }
bool S47FxLift::UfoLiftOn() { return SFL::CvUfo.GetValueOnGameThread() != 0; }
bool S47FxLift::BigNightLiftOn() { return SFL::CvBig.GetValueOnGameThread() != 0; }

int32 S47FxLift::Flip(const TCHAR* Cvar)
{
	IConsoleVariable* V = Cvar ? IConsoleManager::Get().FindConsoleVariable(Cvar) : nullptr;
	if (!V) return -1;
	const int32 Now = V->GetInt() != 0 ? 0 : 1;
	V->Set(Now, ECVF_SetByConsole);
	UE_LOG(LogS47FxLift, Display, TEXT("S47: fx lift %s %d"), Cvar, Now);
	return Now;
}

double S47FxLift::NearK(double DistM)
{
	if (!FMath::IsFinite(DistM) || DistM < 0) return 0;
	return 1.0 - SFL::Smooth(NearFullM, NearM, DistM);
}

S47FxLift::FGlow S47FxLift::SkyGlow(double CoreSizeCm, double Lum, double DistM, bool bLowFx, bool bCalm)
{
	FGlow G;
	if (!(CoreSizeCm > 0) || !(Lum > 0) || !FMath::IsFinite(CoreSizeCm) || !FMath::IsFinite(Lum) || !FMath::IsFinite(DistM)) return G;
	const double SizeK = FMath::Clamp(double(SFL::CvSkySize.GetValueOnAnyThread(true)), .5, 4.0);
	const double Gain = FMath::Clamp(double(SFL::CvSkyGain.GetValueOnAnyThread(true)), 0.0, 4.0);
	G.SizeCm = FMath::Clamp(CoreSizeCm * SizeK, 20.0, 2e6);
	// the sprite's core is drawn at about four times the light's level (DressLight's Power); the glow's brightness one at full show, as
	// the strange lights' (CoreGlow): a quarter of the core's brightest channel
	// ACES + BM_SOG Bloom (BloomThreshold ~1.14): clamp sky-glow brightness to 0.55 so NS_S47_Glow (~22x core) avoids harsh whiteout halos while keeping >0.5.
	G.Brightness = FMath::Clamp(Lum * 4.5 * Gain, 0.0, .55);
	G.Rays = bLowFx ? 2 : 3;
	G.Motes = 6.0 * (1.0 - SFL::Smooth(MotesM * .6, MotesM, DistM)) * FMath::Min(1.0, G.Brightness);
	G.Glint = 0;
	if (bCalm) G.Motes *= .5;
	return G;
}

void S47FxLift::SplitSize(double WantCm, double& OutSizeCm, double& OutScale)
{
	const double W = FMath::IsFinite(WantCm) ? FMath::Max(1.0, WantCm) : 1.0;
	OutSizeCm = FMath::Min(MaxCoreCm, W);
	OutScale = W > MaxCoreCm ? W / MaxCoreCm : 1.0;
}

S47FxLift::FCone S47FxLift::UfoCone(double BeamDistM, double Opacity, double Beam, double NearWhite, double SpeedMs, bool bLowFx, bool bFog)
{
	FCone C;
	const double K = FMath::Clamp(Opacity, 0.0, 1.0) * FMath::Clamp(Beam, 0.0, 1.0);
	if (K <= .001 || !FMath::IsFinite(BeamDistM)) return C;
	const double D = FMath::Clamp(BeamDistM, 2.0, 120.0), Nw = FMath::Clamp(NearWhite, 0.0, 1.0);
	// a fifth to a quarter of the presentation's ground light (which keeps the shadow and lights the ground): this one is for the air
	C.Candela = K * FMath::Min(40000.0, D * D * (2.0 + 5.0 * Nw));
	// fast passes (over 20 m/s) give the temporal volumetric fog nothing to smear; the presentation's haze planes carry those
	const double S = FMath::IsFinite(SpeedMs) ? FMath::Max(0.0, SpeedMs) : 0.0;
	C.Scatter = bFog && !bLowFx ? 6.0 * (1.0 - SFL::Smooth(6.0, 20.0, S)) : 0.0;
	return C;
}

double S47FxLift::Kick(double Since)
{
	if (!FMath::IsFinite(Since) || Since < 0 || Since > 4.0) return 0;
	return FMath::Exp(-Since / 1.1) * (1.0 - SFL::Smooth(3.0, 4.0, Since));
}

S47FxPass::FSmoke S47FxLift::UfoDust(double RadiusM, double KickK, double Beam, S47FxPass::ETier T, const FLinearColor& Light)
{
	S47FxPass::FSmoke S;
	const double K = FMath::Clamp(KickK, 0.0, 1.0), B = FMath::Clamp(Beam, 0.0, 1.0);
	S.Rate = float(SFL::Pick(T, 2, 4, 7) * B + SFL::Pick(T, 10, 20, 34) * K);
	const double R = FMath::Clamp(RadiusM, 1.0, 20.0) * 100.0;
	S.Velocity = FVector(0, 0, 30 + 140 * K); S.Rise = float(40 + 60 * K); S.Spread = float(R * .6); S.Size = 70; S.Grow = float(380 + 200 * K); S.Life = 3.2f;
	// sand-grey, a little of the craft's light in it
	const FLinearColor Sand(.50f, .44f, .36f, 1.f);
	S.Color = FMath::Lerp(Sand, Light, .25f); S.Color.A = float(.14 + .2 * K);
	return S;
}

S47FxPass::FSmoke S47FxLift::BigDust(double Near, double FootK, S47FxPass::ETier T, const FLinearColor& Light)
{
	S47FxPass::FSmoke S;
	const double K = FMath::Clamp(Near, 0.0, 1.0) * FMath::Clamp(FootK, 0.0, 1.0);
	if (K <= .01) { S.Rate = 0; return S; }
	S.Rate = float(SFL::Pick(T, 3, 5, 8) * K); S.Velocity = FVector(0, 0, 60); S.Rise = 120; S.Spread = 1500; S.Size = 400; S.Grow = 2200; S.Life = 6.f;
	S.Color = FMath::Lerp(FLinearColor(.45f, .42f, .38f, 1.f), Light, .4f); S.Color.A = float(.12 * K);
	return S;
}

void S47FxLift::AskFogReach(double DistM)
{
	if (SFL::CvFogReach.GetValueOnGameThread() == 0 || !FMath::IsFinite(DistM)) return;
	const float Cm = float(FMath::Clamp(DistM, 0.0, MaxFogReachM) * 100.0);
	if (SFL::AskedFrame != GFrameCounter) { SFL::AskedFrame = GFrameCounter; SFL::AskedCm = Cm; }
	else SFL::AskedCm = FMath::Max(SFL::AskedCm, Cm);
}

float S47FxLift::FogReachCm()
{
	if (SFL::CvFogReach.GetValueOnGameThread() == 0 || GFrameCounter > SFL::AskedFrame + SFL::AskFrames) return 0.f;
	return SFL::AskedCm;
}

bool S47FxLift::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&](bool bCond, const FString& What) { Lines.Add(FString::Printf(TEXT("%s fx lift: %s"), bCond ? TEXT("PASS") : TEXT("FAIL"), *What)); bOk &= bCond; };
	Check(NearK(10) == 1 && NearK(NearM + 1) == 0 && NearK(220) > 0 && NearK(220) < 1 && NearK(-1) == 0, TEXT("the near light: full close, gone past 300 m"));
	const FGlow Far = SkyGlow(900, 4, 3000, false, false), Near = SkyGlow(900, 4, 120, false, false), Low = SkyGlow(900, 4, 120, true, true), None = SkyGlow(0, 4, 100, false, false);
	Check(Far.SizeCm >= 900 && Far.Brightness > .5 && Far.Brightness <= 1.6 && Far.Motes == 0 && Near.Motes > 0 && Far.Rays == 3 && Low.Rays == 2 && Low.Motes < Near.Motes && None.Brightness == 0,
		TEXT("a sky light's glow: sized from its sprite (FX-LIFT-R2: its halo), bounded, slow rays, motes only near, fewer on Low and with Calm flashes"));
	double Sz = 0, Sc = 0; SplitSize(5000, Sz, Sc);
	double Sz2 = 0, Sc2 = 0; SplitSize(100, Sz2, Sc2);
	Check(Sz == MaxCoreCm && FMath::IsNearlyEqual(Sz * Sc, 5000.0) && Sz2 == 100 && Sc2 == 1, TEXT("a glow's size: the system's under its bounds, the rest the component's scale"));
	const FCone Slow = UfoCone(15, 1, 1, 0, 2, false, true), Fast = UfoCone(15, 1, 1, 0, 40, false, true), Dark = UfoCone(15, 1, 0, 0, 2, false, true), NoFog = UfoCone(15, 1, 1, 0, 2, false, false);
	Check(Slow.Candela > 0 && Slow.Scatter > 1.01 && Fast.Scatter == 0 && Dark.Candela == 0 && NoFog.Scatter == 0 && UfoCone(1e4, 1, 1, 1, 0, false, true).Candela <= 40000,
		TEXT("the craft's cone: lit in the air when slow, not when fast, none with the beam off or Fog Off, bounded"));
	Check(Kick(0) == 1 && Kick(-1) == 0 && Kick(5) == 0 && Kick(1) < 1 && Kick(1) > 0, TEXT("the arrival's kick: at once, gone in four seconds"));
	const S47FxPass::FSmoke D0 = UfoDust(4, 0, 0, S47FxPass::ETier::High, FLinearColor::White), D1 = UfoDust(4, 1, 1, S47FxPass::ETier::High, FLinearColor::White), DL = UfoDust(4, 1, 1, S47FxPass::ETier::Low, FLinearColor::White);
	Check(D0.Rate == 0 && D1.Rate > 0 && DL.Rate < D1.Rate && D1.Spread <= 1200, TEXT("the craft's dust: none without beam or kick, fewer on Low, spread bounded"));
	Check(BigDust(0, 1, S47FxPass::ETier::High, FLinearColor::White).Rate == 0 && BigDust(1, 1, S47FxPass::ETier::High, FLinearColor::White).Rate > 0, TEXT("the big night's dust: only near"));
	return bOk;
}

// ---------- the glow pool ----------

FS47FxGlowPool::~FS47FxGlowPool()
{
	if (!SFL::CanTouch(Web.Get())) return;
	for (FRig& R : Rigs) if (UNiagaraComponent* C = R.Fx.Get()) C->DestroyComponent();
	for (auto& L : Lamps) if (UPointLightComponent* P = L.Get()) P->DestroyComponent();
}

bool FS47FxGlowPool::Build(AS47Web* W, int32 Count, int32 Lights, const TCHAR* Name)
{
	if (bReady && Web.Get() == W) return true;
	if (bTried && Web.Get() == W) return false;
	bTried = true; bReady = false; Rigs.Reset(); Lamps.Reset(); Web = W;
	if (!SFL::CanTouch(W) || !S47FxPass::Has(S47FxPass::Glow)) return false;
	USceneComponent* Root = W->GetRootComponent();
	for (int32 I = 0; I < FMath::Clamp(Count, 0, S47FxLift::MaxGlows); ++I)
	{
		FRig R; R.Fx = S47FxPass::Make(W, Root, S47FxPass::Glow, *FString::Printf(TEXT("%s%d"), Name, I));
		if (R.Fx.IsValid()) Rigs.Add(R);
	}
	for (int32 I = 0; I < FMath::Clamp(Lights, 0, S47FxLift::MaxNearLights); ++I) Lamps.Add(SFL::NewPoint(W, *FString::Printf(TEXT("%sLamp"), Name), 3.f));
	bReady = Rigs.Num() > 0;
	UE_LOG(LogS47FxLift, Display, TEXT("S47: fx lift %s: %d glows, %d near lights"), Name, Rigs.Num(), Lamps.Num());
	return bReady;
}

void FS47FxGlowPool::SetFlicker(bool bOn, double Time, const FVector& EyeUE)
{
	bFlicker = bOn && bReady && S47SkyFlicker::On();
	FlickTime = Time; FlickEye = EyeUE;
	if (bFlicker && S47SkyFlicker::FlareOn() && Web.IsValid())
	{
		if (!Flare) Flare = MakeShared<FS47SkyFlare>();
		if (!Flare->Ready()) Flare->Build(Web.Get(), Rigs.Num(), TEXT("S47SkyGlow"));
	}
}

void FS47FxGlowPool::Begin()
{
	for (FRig& R : Rigs) R.bUsed = false;
	Wants.Reset();
	if (Flare && Flare->Ready()) Flare->Begin(FlickEye);
}

void FS47FxGlowPool::Put(int32 Slot, const FVector& AtUE, const FLinearColor& Color, const S47FxLift::FGlow& G, double Phase, double DistM, double LampK, bool bLowFx, bool bCalm)
{
	if (!bReady || !Rigs.IsValidIndex(Slot) || AtUE.ContainsNaN() || G.Brightness <= 0) return;
	FRig& R = Rigs[Slot];
	UNiagaraComponent* C = R.Fx.Get(); if (!C) return;
	R.bUsed = true;
	SFL::On(C);
	// SKY-FLICKER-20261125: the light's role (by its colour and slot), the air's twinkle and shimmer, the flare layer
	S47FxLift::FGlow GF = G;
	FVector DrawUE = AtUE;
	FLinearColor Col = Color;
	double Source = 1;
	if (bFlicker)
	{
		const int32 Seed = Slot * 7 + 3;
		const S47SkyFlicker::FFlick FL = S47SkyFlicker::Eval(S47SkyFlicker::RoleOf(Color, Seed, true), Seed, FlickTime, DistM, S47SkyFlicker::ElevationDeg(FlickEye, AtUE), bCalm, S47SkyFlicker::Knobs());
		const double FlashK = FMath::Min(FL.Flare, 1.0);
		GF.Brightness = FMath::Clamp(G.Brightness * FL.Bright, 0.0, 3.0);
		GF.SizeCm = G.SizeCm * (1.0 + .3 * FlashK);
		GF.Rays = FMath::Min(6.0, G.Rays + 2.0 * FlashK);
		GF.Glint = FMath::Min(1.0, G.Glint + .5 * FlashK);
		DrawUE = AtUE + S47SkyFlicker::WobbleOffset(FL.Wobble, FVector::Dist(AtUE, FlickEye), FlickEye, AtUE);
		Col = Color * FL.Tint; Col.A = Color.A;
		Source = FL.Source;
		if (Flare && Flare->Ready()) Flare->Put(Slot, DrawUE, Color, GF.SizeCm, FL, DistM, FlickTime, bLowFx, bCalm);
	}
	C->SetWorldLocation(DrawUE);
	double Size = 0, Scale = 1; S47FxLift::SplitSize(GF.SizeCm, Size, Scale);
	if (!FMath::IsNearlyEqual(C->GetComponentScale().X, Scale, Scale * 1e-3)) C->SetWorldScale3D(FVector(Scale));
	C->SetVariableLinearColor(TEXT("User.OrbColor"), Col);
	C->SetVariableFloat(TEXT("User.Size"), float(Size));
	C->SetVariableFloat(TEXT("User.Brightness"), float(GF.Brightness));
	C->SetVariableFloat(TEXT("User.Phase"), float(Phase));
	S47FxPass::Apply(C, S47FxPass::GlowExtra(GF.Rays, GF.Motes, GF.Glint, bLowFx, bCalm));
	if (LampK > 0 && !Lamps.IsEmpty())
	{
		FWant Wn; Wn.At = AtUE; Wn.Color = Color; Wn.Dist = DistM; Wn.K = FMath::Clamp(LampK, 0.0, 50.0) * FMath::Min(1.0, G.Brightness) * Source;
		Wants.Add(Wn);
	}
}

void FS47FxGlowPool::End()
{
	if (!bReady || !SFL::CanTouch(Web.Get())) return;
	for (FRig& R : Rigs) if (!R.bUsed) SFL::Off(R.Fx.Get());
	if (Flare && Flare->Ready()) Flare->End();
	Wants.Sort([](const FWant& A, const FWant& B) { return A.Dist < B.Dist; });
	for (int32 I = 0; I < Lamps.Num(); ++I)
	{
		UPointLightComponent* L = Lamps[I].Get(); if (!L) continue;
		if (!Wants.IsValidIndex(I) || Wants[I].K <= .001) { SFL::Dark(L); continue; }
		const FWant& Wn = Wants[I];
		L->SetWorldLocation(Wn.At); L->SetLightColor(Wn.Color);
		L->SetAttenuationRadius(float(FMath::Clamp(Wn.Dist * 1.1, 150.0, S47FxLift::MaxFogReachM) * 100.0));
		L->SetIntensity(float(S47FxLift::NearCandela * Wn.K));
		if (!L->IsVisible()) L->SetVisibility(true);
		S47FxLift::AskFogReach(Wn.Dist + 40.0);
	}
	Wants.Reset();
}

void FS47FxGlowPool::Hide()
{
	Wants.Reset();
	if (!SFL::CanTouch(Web.Get())) return;
	for (FRig& R : Rigs) { R.bUsed = false; SFL::Off(R.Fx.Get()); }
	for (auto& L : Lamps) SFL::Dark(L.Get());
	if (Flare) Flare->Hide();
}

int32 FS47FxGlowPool::ActiveFx() const { int32 N = 0; for (const FRig& R : Rigs) N += R.Fx.IsValid() && R.Fx->IsActive(); return N; }
int32 FS47FxGlowPool::LitLights() const { int32 N = 0; for (const auto& L : Lamps) N += L.IsValid() && L->IsVisible(); return N; }

// ---------- the craft ----------

FS47FxUfoLift::~FS47FxUfoLift()
{
	if (!SFL::CanTouch(Web.Get())) return;
	for (UNiagaraComponent* C : { Craft.Get(), Dust.Get(), Kicked.Get() }) if (C) C->DestroyComponent();
	if (USpotLightComponent* L = Cone.Get()) L->DestroyComponent();
	if (UPointLightComponent* L = Bounce.Get()) L->DestroyComponent();
	if (ULocalFogVolumeComponent* A = Air.Get()) A->DestroyComponent();
}

bool FS47FxUfoLift::Build(AS47Web* W, const TCHAR* Suffix)
{
	if (bReady && Web.Get() == W) return true;
	if (bTried && Web.Get() == W) return false;
	bTried = true; bReady = false; Web = W;
	if (!SFL::CanTouch(W)) return false;
	USceneComponent* Root = W->GetRootComponent();
	// the craft: NS_S47_Ufo (rim lights, the beam's column, sparks, dust up the beam), else NS_S47_Glow as its belly's glow
	const FString Sx = Suffix ? FString(Suffix) : FString();
	const auto Named = [&Sx](const TCHAR* Base) { return FString(Base) + Sx; };
	Craft = S47FxPass::Make(W, Root, S47FxPass::Ufo, *Named(TEXT("S47UfoLiftCraft")));
	bCraftUfo = Craft.IsValid();
	if (!bCraftUfo) Craft = S47FxPass::Make(W, Root, S47FxPass::Glow, *Named(TEXT("S47UfoLiftGlow")));
	Dust = S47FxPass::Make(W, Root, S47FxPass::BeamDust, *Named(TEXT("S47UfoLiftBeamDust")));
	Kicked = S47FxPass::Make(W, Root, S47FxPass::Smoke, *Named(TEXT("S47UfoLiftGroundDust")));
	auto* L = NewObject<USpotLightComponent>(W, MakeUniqueObjectName(W, USpotLightComponent::StaticClass(), FName(*Named(TEXT("S47UfoLiftCone")))));
	L->SetupAttachment(Root); L->SetMobility(EComponentMobility::Movable);
	L->SetIntensityUnits(ELightUnits::Candelas); L->SetUseInverseSquaredFalloff(true); L->SetIntensity(0);
	L->SetCastShadows(false); L->SetCastVolumetricShadow(false); L->SetIndirectLightingIntensity(0); L->SetSpecularScale(0);
	L->SetVolumetricScatteringIntensity(0); L->SetSourceRadius(40); L->SetVisibility(false); L->RegisterComponent();
	Cone = L;
	UPointLightComponent* B = SFL::NewPoint(W, *Named(TEXT("S47UfoLiftBounce")), 0.f);
	B->SetAttenuationRadius(2500); B->SetSpecularScale(.2f);
	Bounce = B;
	{
		auto* A = NewObject<ULocalFogVolumeComponent>(W, MakeUniqueObjectName(W, ULocalFogVolumeComponent::StaticClass(), FName(*Named(TEXT("S47UfoLiftAir")))));
		A->SetupAttachment(Root); A->RegisterComponent();
		A->SetFogEmissive(FLinearColor::Black); A->SetFogAlbedo(FLinearColor(.75f, .76f, .8f)); A->SetFogPhaseG(.35f);
		// (Unreal adds the two modes as coverages: a flat dense height mode lets the radial one alone set the density)
		A->SetHeightFogExtinction(8.f); A->SetHeightFogFalloff(1.f); A->SetHeightFogOffset(1.f); A->SetRadialFogExtinction(0.f);
		A->SetVisibility(false);
		Air = A;
	}
	bReady = true;
	UE_LOG(LogS47FxLift, Display, TEXT("S47: fx lift craft: %s, beam dust %s, ground dust %s"), bCraftUfo ? TEXT("NS_S47_Ufo") : Craft.IsValid() ? TEXT("NS_S47_Glow") : TEXT("none"),
		Dust.IsValid() ? TEXT("yes") : TEXT("no"), Kicked.IsValid() ? TEXT("yes") : TEXT("no"));
	return true;
}

void FS47FxUfoLift::Frame(const FFrame& F)
{
	if (!bReady || !SFL::CanTouch(Web.Get()) || F.BellyUE.ContainsNaN() || F.GroundUE.ContainsNaN()) { Hide(); return; }
	using namespace S47FxLift;
	const double Op = FMath::Clamp(F.Opacity, 0.0, 1.0), Bm = FMath::Clamp(F.Beam, 0.0, 1.0);
	if (Op <= .001) { Hide(); return; }
	// its own clock: the owner's seconds (they hold still with the game), else the frame's
	double Dt = bHad && F.Seconds > LastSeconds ? F.Seconds - LastSeconds : FApp::GetDeltaTime();
	Dt = FMath::Clamp(Dt, 1e-3, .25);
	if (bHad) Speed = FMath::Lerp(Speed, FVector::Dist(F.BellyUE, LastBelly) / 100.0 / Dt, FMath::Clamp(Dt * 4.0, 0.0, 1.0));
	// the kick: on arrival (its show or its beam coming up) and on leaving (its show going down)
	const bool bArrive = (!bHad && Op > .05) || (LastOpacity < .3 && Op >= .3) || (LastBeam < .3 && Bm >= .3);
	const bool bLeave = bHad && LastOpacity >= .6 && Op < .6;
	if (bArrive || bLeave) KickAt = F.Seconds;
	const double KickK = F.bCalm ? .4 * Kick(F.Seconds - KickAt) : Kick(F.Seconds - KickAt);
	LastOpacity = Op; LastBeam = Bm; LastBelly = F.BellyUE; LastSeconds = F.Seconds; bHad = true; bShown = true;

	const FVector Down = F.GroundUE - F.BellyUE;
	const double DistCm = FMath::Max(100.0, Down.Size());
	const FVector Aim = Down.IsNearlyZero() ? FVector::DownVector : Down.GetSafeNormal();
	if (UNiagaraComponent* C = Craft.Get())
	{
		SFL::On(C);
		if (bCraftUfo)
		{
			// local -Z down the beam to the ground (import_invasion.py)
			C->SetWorldLocationAndRotation(F.BellyUE, FRotationMatrix::MakeFromZ(-Aim).Rotator());
			S47FxPass::FParams P = S47FxPass::UfoFrame(F.WidthM * 45., DistCm, Bm, F.bCalm ? F.Seconds * .1 : F.Seconds * .5, Op, F.Tier, F.bCalm);
			for (S47FxPass::FParam& X : P)
			{
				if (X.Name == FName(TEXT("User.Color"))) X.V = FVector4(F.Lamp.R, F.Lamp.G, F.Lamp.B, 1.f);
				else if (X.Name == FName(TEXT("User.Sparks"))) X.V.X = FMath::Max(X.V.X, KickK * SFL::Pick(F.Tier, 12, 24, 40));
				else if (X.Name == FName(TEXT("User.Lights")) && F.bIndoor) X.V.X = 0; // TAKE-FX: no rim indoors
			}
			S47FxPass::Apply(C, P);
		}
		else
		{
			C->SetWorldLocation(F.BellyUE);
			double Size = 0, Scale = 1; SplitSize(F.WidthM * 35., Size, Scale);
			if (!FMath::IsNearlyEqual(C->GetComponentScale().X, Scale, Scale * 1e-3)) C->SetWorldScale3D(FVector(Scale));
			C->SetVariableLinearColor(TEXT("User.OrbColor"), F.Lamp);
			C->SetVariableFloat(TEXT("User.Size"), float(Size));
			C->SetVariableFloat(TEXT("User.Brightness"), float(Op * (.6 + .6 * F.NearWhite + .5 * KickK)));
			C->SetVariableFloat(TEXT("User.Phase"), float(F.bCalm ? 0. : F.Seconds * .35));
			S47FxPass::Apply(C, S47FxPass::GlowExtra(2, 6 * KickK, 0, F.bLowFx, F.bCalm));
		}
	}
	// dust hanging in the cone (local +X along it; its bounds hold about 40 m)
	if (UNiagaraComponent* C = Dust.Get())
	{
		if (Bm * Op > .05)
		{
			const double Len = FMath::Min(DistCm, 3800.0);
			const double Rad = Len * FMath::Tan(FMath::DegreesToRadians(FMath::Clamp(F.OuterDeg, 2.0, 55.0)));
			C->SetWorldLocationAndRotation(F.BellyUE, Aim.Rotation());
			S47FxPass::Apply(C, S47FxPass::BeamFrame(Len, Rad, Bm * Op * FMath::Clamp(SFL::CvUfoDust.GetValueOnGameThread(), 0.f, 1.f), (.3 + .7 * KickK) * FMath::Clamp(SFL::CvUfoDust.GetValueOnGameThread(), 0.f, 1.f), FVector(20, 10, 0), F.Tier, F.Light));
			SFL::On(C);
		}
		else if (C->IsActive()) S47FxPass::Apply(C, S47FxPass::BeamFrame(1400, 500, 0, 0, FVector::ZeroVector, F.Tier, FLinearColor::Black));
	}
	// the ground under it: a little dust while the beam is down, a ring of it thrown up on arrival and leaving
	if (UNiagaraComponent* C = Kicked.Get())
	{
		const S47FxPass::FSmoke S = UfoDust(F.RadiusM, KickK, Bm * Op, F.Tier, F.Light);
		if (S.Rate > .01f) { C->SetWorldLocation(F.GroundUE + FVector(0, 0, 30)); S47FxPass::Apply(C, S47FxPass::SmokeFrame(S)); SFL::On(C); }
		else if (C->IsActive()) { S47FxPass::FSmoke Z = S; Z.Rate = 0; S47FxPass::Apply(C, S47FxPass::SmokeFrame(Z)); }
	}
	// the cone that stands in the air, no shadow (the presentation's ground light keeps the one)
	const FCone K = UfoCone(DistCm / 100.0, Op, Bm, F.NearWhite, Speed, F.bLowFx, F.bFog);
	LastScatter = K.Scatter;
	if (USpotLightComponent* L = Cone.Get())
	{
		if (K.Candela > .001 && K.Scatter > 0 && !F.bIndoor)
		{
			const float Outer = float(FMath::Clamp(F.OuterDeg * 1.05, 3.0, 58.0));
			L->SetWorldLocationAndRotation(F.BellyUE, Aim.Rotation());
			L->SetInnerConeAngle(Outer * .4f); L->SetOuterConeAngle(Outer);
			L->SetAttenuationRadius(float(DistCm + F.RadiusM * 200.0));
			L->SetLightColor(F.Light); L->SetIntensity(float(K.Candela)); L->SetVolumetricScatteringIntensity(float(K.Scatter));
			if (!L->IsVisible()) L->SetVisibility(true);
		}
		else SFL::Dark(L);
	}
	// FX-LIFT-R2: the air the cone stands in, a sphere round the beam's middle as wide as the beam is long (the sky over the craft is never in it)
	if (ULocalFogVolumeComponent* A = Air.Get())
	{
		const float Ext = float(FMath::Max(0.f, SFL::CvUfoAir.GetValueOnGameThread()) * Op * Bm);
		if (K.Scatter > 0 && Ext > .0005f && !F.bIndoor)
		{
			const double R = FMath::Clamp(DistCm * .55, 400.0, 3000.0);
			A->SetWorldLocation(F.BellyUE + Aim * (DistCm * .55));
			A->SetWorldScale3D(FVector(R / 500.0));
			if (!FMath::IsNearlyEqual(A->RadialFogExtinction, Ext, .0005f)) A->SetRadialFogExtinction(Ext);
			if (!A->IsVisible()) A->SetVisibility(true);
		}
		else if (A->IsVisible()) A->SetVisibility(false);
	}
	// a fill a metre and a half over the lit ground, which Lumen bounces onto the road, the car and the brush
	if (UPointLightComponent* L = Bounce.Get())
	{
		const double Cd = Op * Bm * (40.0 + 80.0 * F.NearWhite) * (1.0 + .8 * KickK);
		if (Cd > .01 && !F.bIndoor)
		{
			L->SetWorldLocation(F.GroundUE + FVector(0, 0, 150)); L->SetLightColor(F.Light);
			L->SetAttenuationRadius(float(FMath::Clamp(F.RadiusM * 250.0, 800.0, 4000.0))); L->SetIntensity(float(Cd));
			if (!L->IsVisible()) L->SetVisibility(true);
		}
		else SFL::Dark(L);
	}
	if (Bm * Op > .05) AskFogReach(FVector::Dist(F.EyeUE, F.GroundUE) / 100.0 + 25.0);
}

void FS47FxUfoLift::Hide()
{
	bShown = bHad = false; LastOpacity = LastBeam = 0; Speed = 0; LastScatter = 0; KickAt = -1e9; LastSeconds = -1;
	if (!SFL::CanTouch(Web.Get())) return;
	for (UNiagaraComponent* C : { Craft.Get(), Dust.Get(), Kicked.Get() }) SFL::Off(C);
	SFL::Dark(Cone.Get()); SFL::Dark(Bounce.Get());
	if (ULocalFogVolumeComponent* A = Air.Get(); A && A->IsVisible()) A->SetVisibility(false);
}

int32 FS47FxUfoLift::ActiveFx() const
{
	int32 N = 0;
	for (const TWeakObjectPtr<UNiagaraComponent>& C : { Craft, Dust, Kicked }) N += C.IsValid() && C->IsActive();
	return N;
}
