#include "S47FxPass.h"
#include "Misc/App.h"
#include "S47Fx.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "S47Flow.h"
#include "S47Main.h"
#include "S47Web.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "NiagaraEmitter.h"
#include "NiagaraEmitterHandle.h"
#include "NiagaraScript.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47FxPass, Log, All);

// NIAGARA-PASS-20261116 (S47FxPass.h).
namespace S47FxPassLocal
{
	using namespace S47FxPass;
	FParam F(const TCHAR* N, double V) { FParam P; P.Name = FName(N); P.Kind = FParam::EKind::Float; P.V = FVector4(V, 0, 0, 0); return P; }
	FParam I(const TCHAR* N, int32 V) { FParam P; P.Name = FName(N); P.Kind = FParam::EKind::Int; P.V = FVector4(V, 0, 0, 0); return P; }
	FParam V3(const TCHAR* N, const FVector& V) { FParam P; P.Name = FName(N); P.Kind = FParam::EKind::Vec3; P.V = FVector4(V.X, V.Y, V.Z, 0); return P; }
	FParam Col(const TCHAR* N, const FLinearColor& C) { FParam P; P.Name = FName(N); P.Kind = FParam::EKind::Color; P.V = FVector4(C.R, C.G, C.B, C.A); return P; }
	double Pick(ETier T, double Low, double Medium, double High) { return T == ETier::Low ? Low : T == ETier::Medium ? Medium : High; }
}
namespace SFP = S47FxPassLocal;

S47FxPass::ETier S47FxPass::TierOf(const FString& Quality, int32 Effects, int32 Detail)
{
	if (Quality == TEXT("low") || Detail <= 0) return ETier::Low;
	return Effects <= 0 ? ETier::Medium : ETier::High;
}

S47FxPass::ETier S47FxPass::Tier(const US47Main* M)
{
	if (!M || !M->Flow) return ETier::High;
	return TierOf(M->Flow->Quality, M->Flow->Graphics.Effects, M->Flow->Graphics.Detail);
}

double S47FxPass::Share(ETier T) { return SFP::Pick(T, .35, .65, 1.0); }

#if WITH_EDITOR && WITH_EDITORONLY_DATA
// Read the original object only. A cached miss must remain a miss even if background work finishes.
void S47FxPass::AuditRain(bool bFirst, UNiagaraSystem* Loaded)
{
	const TCHAR* Line = FCommandLine::Get();
	if (!IsInGameThread() || !FParse::Param(Line, TEXT("S47RainShaderAudit")) ||
		!FParse::Param(Line, TEXT("S47ArrivalDecalAudit")) || !FParse::Param(Line, TEXT("S47SaroDecalAudit"))) return;
	static TWeakObjectPtr<UNiagaraSystem> Initial;
	if (bFirst) Initial = Loaded;
	const UNiagaraSystem* S = Initial.Get();
	const FNiagaraEmitterHandle* H = nullptr;
	int32 Matches = 0;
	if (S) for (const FNiagaraEmitterHandle& Item : S->GetEmitterHandles())
		if (Item.GetName() == TEXT("StreaksGPU")) { ++Matches; H = &Item; }
	const FVersionedNiagaraEmitterData* E = Matches == 1 ? H->GetEmitterData() : nullptr;
	const UNiagaraScript* Script = E ? E->GetGPUComputeScript() : nullptr;
	const auto* Resource = Script ? Script->GetRenderThreadScript() : nullptr;
	const int32 Errors = Resource ? Resource->GetCompileErrors().Num() : -1;
	const TCHAR* State = !S ? (bFirst ? TEXT("unloaded") : TEXT("unavailable")) :
		Matches != 1 ? TEXT("handle") : !H->GetIsEnabled() ? TEXT("disabled") :
		!E ? TEXT("emitter") : E->SimTarget != ENiagaraSimTarget::GPUComputeSim ? TEXT("target") :
		!E->IsAllowedByScalability() ? TEXT("scalability") :
		!E->SpawnScriptProps.Script || !E->UpdateScriptProps.Script ? TEXT("spawn_update") :
		!Script ? TEXT("script") : !Resource ? TEXT("resource") :
		Script->IsScriptCompilationPending(true) ? TEXT("pending") :
		Script->DidScriptCompilationSucceed(true) ? TEXT("compiled") :
		Errors > 0 ? TEXT("errors") : TEXT("incomplete");
	UE_LOG(LogS47FxPass, Display, TEXT("S47 rain shader phase=%s matches=%d state=%s errors=%d outstanding=%d"),
		bFirst ? TEXT("load") : TEXT("sweep"), Matches, State, Errors, S ? int32(S->HasOutstandingCompilationRequests(true)) : -1);
}
#endif

bool S47FxPass::Has(const TCHAR* Path)
{
	if (!Path || S47Fx::Off()) return false;
	static TMap<FString, bool> Known;
	if (const bool* B = Known.Find(Path)) return *B;
	UNiagaraSystem* S = LoadObject<UNiagaraSystem>(nullptr, Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
#if WITH_EDITOR
	// Uncooked Niagara can defer the first compile until activation. Has gates Make,
	// so do not cache a pending script as a missing asset for the entire session.
	if (S && IsInGameThread() && FApp::CanEverRender() && !IsRunningCommandlet() && S->HasOutstandingCompilationRequests(false) && !S->IsValid())
	{
		S->WaitForCompilationComplete(false, false);
	}
#endif
	const bool bHas = S && S->IsValid();
#if WITH_EDITOR && WITH_EDITORONLY_DATA
	if (FCString::Strcmp(Path, Rain) == 0) AuditRain(true, S);
#endif
	Known.Add(Path, bHas);
	UE_LOG(LogS47FxPass, Display, TEXT("S47: fx pass %s %s"), Path, bHas ? TEXT("present") : TEXT("absent; its owner draws as before"));
	// D209-TESTFIX: why a system that loads is not valid (NS_S47_Rain and NS_S47_Glow in -game runs of the editor build): its system
	// scripts' compile state and each enabled emitter's (CPU/GPU, valid, allowed by scalability), as UNiagaraSystem::IsValidInternal reads them
	if (S && !bHas)
	{
		const auto Scr = [](const UNiagaraScript* X) -> FString
		{
			if (!X) return TEXT("none");
			return X->IsScriptCompilationPending(false) ? TEXT("pending") : X->DidScriptCompilationSucceed(false) ? TEXT("ok") : TEXT("not compiled");
		};
		FString Em;
		for (const FNiagaraEmitterHandle& H : S->GetEmitterHandles())
		{
			const FVersionedNiagaraEmitterData* D = H.GetEmitterData();
			Em += FString::Printf(TEXT(" [%s %s%s]"), *H.GetName().ToString(), !H.GetIsEnabled() ? TEXT("disabled") : !D ? TEXT("no data")
				: D->SimTarget == ENiagaraSimTarget::GPUComputeSim ? TEXT("gpu") : TEXT("cpu"),
				H.GetIsEnabled() && D ? (D->IsValid() ? TEXT(" valid") : D->IsAllowedByScalability() ? TEXT(" INVALID") : TEXT(" invalid, cut by scalability")) : TEXT(""));
		}
		UE_LOG(LogS47FxPass, Warning, TEXT("S47: fx pass %s invalid: system spawn %s, update %s, %d emitters:%s"), Path,
			*Scr(S->GetSystemSpawnScript()), *Scr(S->GetSystemUpdateScript()), S->GetEmitterHandles().Num(), *Em);
	}
	else if (!S) UE_LOG(LogS47FxPass, Warning, TEXT("S47: fx pass %s did not load"), Path);
	return bHas;
}

UNiagaraComponent* S47FxPass::Make(AS47Web* W, USceneComponent* Parent, const TCHAR* Path, const TCHAR* Name)
{
	if (!W || !Parent || !Has(Path)) return nullptr;
	UNiagaraComponent* C = S47Fx::Make(W, Parent, Path, Name);
	if (C) { C->SetWorldRotation(FRotator::ZeroRotator); C->SetWorldScale3D(FVector::OneVector); }
	return C;
}

const TArray<FString>& S47FxPass::Users(const TCHAR* Path)
{
	// The same names, in the same order, as the import scripts' *_USERS lists (Tools/fx/check_contract.py reads these lines).
	static const TMap<FString, TArray<FString>> Table = {
		{ Strike, { TEXT("Top"), TEXT("Seed"), TEXT("Lit"), TEXT("Width"), TEXT("Branches"), TEXT("Color"), TEXT("Embers"), TEXT("Smoke") } },
		{ Rain, { TEXT("Rate"), TEXT("RateGPU"), TEXT("Splash"), TEXT("Extent"), TEXT("Fall"), TEXT("Wind"), TEXT("GroundZ"), TEXT("Tint") } },
		{ Glow, { TEXT("OrbColor"), TEXT("Size"), TEXT("Brightness"), TEXT("Phase"), TEXT("Rays"), TEXT("Motes"), TEXT("Glint") } },
		{ BeamDust, { TEXT("Length"), TEXT("Radius"), TEXT("Rate"), TEXT("Tint"), TEXT("Wind"), TEXT("Glint") } },
		{ Rift, { TEXT("Height"), TEXT("Radius"), TEXT("Color"), TEXT("Strength"), TEXT("Mode"), TEXT("Glints"), TEXT("Dust") } },
		{ DustDevil, { TEXT("Height"), TEXT("Radius"), TEXT("Top"), TEXT("Spin"), TEXT("Rate"), TEXT("Skirt"), TEXT("Lean"), TEXT("Tint") } },
		{ Smoke, { TEXT("Rate"), TEXT("Velocity"), TEXT("Rise"), TEXT("Spread"), TEXT("Size"), TEXT("Grow"), TEXT("Life"), TEXT("Color") } },
		{ Cosmic, { TEXT("Color"), TEXT("Size"), TEXT("Pulse"), TEXT("Motes"), TEXT("Strength") } },
		{ Ufo, { TEXT("Color"), TEXT("Radius"), TEXT("Beam"), TEXT("BeamK"), TEXT("Spin"), TEXT("Sparks"), TEXT("Lights"), TEXT("Strength") } },
	};
	static const TArray<FString> None;
	const TArray<FString>* L = Path ? Table.Find(Path) : nullptr;
	return L ? *L : None;
}

void S47FxPass::Apply(UNiagaraComponent* C, const FParams& P)
{
	if (!C) return;
	for (const FParam& X : P)
		switch (X.Kind)
		{
		case FParam::EKind::Int: C->SetVariableInt(X.Name, int32(X.V.X)); break;
		case FParam::EKind::Vec3: C->SetVariableVec3(X.Name, FVector(X.V.X, X.V.Y, X.V.Z)); break;
		case FParam::EKind::Color: C->SetVariableLinearColor(X.Name, FLinearColor(float(X.V.X), float(X.V.Y), float(X.V.Z), float(X.V.W))); break;
		default: C->SetVariableFloat(X.Name, float(X.V.X)); break;
		}
}

// ---------- the strike ----------

int32 S47FxPass::StrikeEmbers(ETier T, double Power, bool bCalm)
{
	const double N = SFP::Pick(T, 18, 36, 72) * FMath::Clamp(Power, .3, 1.5) * (bCalm ? .5 : 1.0);
	return FMath::Clamp(FMath::RoundToInt(N), 0, 110);
}
int32 S47FxPass::StrikeSmoke(ETier T) { return int32(SFP::Pick(T, 2, 4, 8)); }
int32 S47FxPass::StrikeBranches(ETier T, int32 Planned) { return FMath::Clamp(Planned, 0, T == ETier::Low ? 1 : 3); }
double S47FxPass::StrikeWidthCm(double DistM, double Lit)
{
	// FS47StrikeField's cylinders: radius max(.25 m, dist * .0014) * (.6 + .4 lit); the ribbon is the diameter, and its sheath
	// (M_S47_FxBolt's soft outer part) wants about two and a half times the core.
	return 2.5 * 200.0 * FMath::Max(.25, FMath::Max(0.0, DistM) * .0014) * (.6 + .4 * FMath::Clamp(Lit, 0.0, 1.0));
}

S47FxPass::FParams S47FxPass::StrikeStart(const FVector& TopLocalCm, uint32 Shape, int32 Branches, double Power, ETier T, bool bCalm)
{
	using namespace SFP;
	// violet-white as the cylinders' material was (2.6, 2.5, 3.4); a little lower, since the ribbon's core adds its own heat
	const double P = FMath::Clamp(Power, .3, 1.5);
	return { V3(TEXT("User.Top"), TopLocalCm), F(TEXT("User.Seed"), double(Shape % 9973u) * .37 + 1.0), F(TEXT("User.Lit"), 0),
		F(TEXT("User.Branches"), StrikeBranches(T, Branches)), Col(TEXT("User.Color"), FLinearColor(2.2f, 2.1f, 2.9f, 1.f) * float(.8 + .2 * P)),
		I(TEXT("User.Embers"), StrikeEmbers(T, P, bCalm)), I(TEXT("User.Smoke"), StrikeSmoke(T)) };
}

S47FxPass::FParams S47FxPass::StrikeFrame(double Lit, double WidthCm)
{
	return { SFP::F(TEXT("User.Lit"), FMath::Clamp(Lit, 0.0, 1.5)), SFP::F(TEXT("User.Width"), FMath::Clamp(WidthCm, 10.0, 6000.0)) };
}

// ---------- INVASION-20261116: the Cosmic one and the craft ----------

S47FxPass::FParams S47FxPass::CosmicFrame(double SizeCm, double Pulse, double Strength, ETier T, bool bCalm)
{
	using namespace SFP;
	const double K = FMath::Clamp(Strength, 0.0, 1.0);
	return { Col(TEXT("User.Color"), FLinearColor(.45f, .95f, 1.f, 1.f)), F(TEXT("User.Size"), FMath::Clamp(SizeCm, 50.0, 600.0)),
		F(TEXT("User.Pulse"), FMath::Clamp(Pulse, 0.0, 1.0) * (bCalm ? .5 : 1.0)), F(TEXT("User.Motes"), K > 0 ? Pick(T, 5, 9, 16) * (bCalm ? .5 : 1.0) : 0.0),
		F(TEXT("User.Strength"), K) };
}

S47FxPass::FParams S47FxPass::UfoFrame(double RadiusCm, double BeamCm, double BeamK, double Spin, double Strength, ETier T, bool bCalm)
{
	using namespace SFP;
	const double K = FMath::Clamp(Strength, 0.0, 1.0);
	return { Col(TEXT("User.Color"), FLinearColor(.75f, .9f, 1.f, 1.f)), F(TEXT("User.Radius"), FMath::Clamp(RadiusCm, 100.0, 2000.0)),
		F(TEXT("User.Beam"), FMath::Clamp(BeamCm, 0.0, 6000.0)), F(TEXT("User.BeamK"), FMath::Clamp(BeamK, 0.0, 1.0) * K), F(TEXT("User.Spin"), Spin),
		F(TEXT("User.Sparks"), K > 0 && BeamK > .05 ? Pick(T, 8, 16, 30) * (bCalm ? .4 : 1.0) : 0.0), F(TEXT("User.Lights"), T == ETier::Low ? 6 : 12),
		F(TEXT("User.Strength"), K) };
}

// ---------- the rain ----------

S47FxPass::FRain S47FxPass::RainRates(double RainK, ETier T)
{
	FRain R;
	const double K = FMath::Clamp(RainK, 0.0, 1.0);
	if (K <= .02) return R;
	const double Streaks = SFP::Pick(T, 700, 1500, 4200) * K;
	(T == ETier::High ? R.Gpu : R.Cpu) = float(Streaks);
	R.Splash = float(SFP::Pick(T, 60, 140, 320) * K);
	return R;
}

S47FxPass::FParams S47FxPass::RainFrame(const FRain& R, const FVector& WindCmS, double Lit, double Fade)
{
	using namespace SFP;
	// Lit: how much light there is to catch (the night is dark; a flash or the headlights make it show)
	const float A = float(FMath::Clamp(.18 + .5 * Lit, .18, .7) * FMath::Clamp(Fade, 0.0, 1.0));
	return { F(TEXT("User.Rate"), R.Cpu), F(TEXT("User.RateGPU"), R.Gpu), F(TEXT("User.Splash"), R.Splash),
		V3(TEXT("User.Wind"), WindCmS.GetClampedToMaxSize(900)), Col(TEXT("User.Tint"), FLinearColor(.55f, .6f, .7f, A)) };
}

S47FxPass::FParams S47FxPass::RainBox(const FVector& ExtentCm)
{
	return { SFP::V3(TEXT("User.Extent"), FVector(FMath::Clamp(ExtentCm.X, 50.0, 3000.0), FMath::Clamp(ExtentCm.Y, 50.0, 3000.0), FMath::Clamp(ExtentCm.Z, 200.0, 2000.0))) };
}

// ---------- the glow, the beam, the rift ----------

S47FxPass::FParams S47FxPass::GlowExtra(double Rays, double Motes, double Glint, bool bLowFx, bool bCalm)
{
	using namespace SFP;
	return { F(TEXT("User.Rays"), FMath::Clamp(bLowFx ? FMath::Min(Rays, 2.0) : Rays, 0.0, 6.0)),
		F(TEXT("User.Motes"), FMath::Clamp(Motes * (bLowFx ? .4 : 1.0), 0.0, 40.0)),
		F(TEXT("User.Glint"), bCalm ? 0.0 : FMath::Clamp(Glint, 0.0, 1.0)) };
}

S47FxPass::FParams S47FxPass::BeamFrame(double LengthCm, double RadiusCm, double K, double Sand, const FVector& WindCmS, ETier T, const FLinearColor& Light)
{
	using namespace SFP;
	const double Kk = FMath::Clamp(K, 0.0, 1.0), S = FMath::Clamp(Sand, 0.0, 1.0);
	const double Rate = Kk <= .01 ? 0.0 : SFP::Pick(T, 4, 8, 14) * (1 + 2.5 * S);
	return { F(TEXT("User.Length"), LengthCm), F(TEXT("User.Radius"), RadiusCm), F(TEXT("User.Rate"), Rate),
		Col(TEXT("User.Tint"), FLinearColor(Light.R, Light.G, Light.B, float(.55 * Kk))), V3(TEXT("User.Wind"), WindCmS.GetClampedToMaxSize(400)),
		F(TEXT("User.Glint"), 0) };
}

S47FxPass::FParams S47FxPass::RiftFire(bool bAppear, double HeightCm, ETier T, bool bCalm)
{
	using namespace SFP;
	return { F(TEXT("User.Height"), FMath::Clamp(HeightCm, 80.0, 500.0)), F(TEXT("User.Radius"), FMath::Clamp(HeightCm * .33, 40.0, 160.0)),
		Col(TEXT("User.Color"), FLinearColor(.55f, .74f, 1.f, 1.f)), F(TEXT("User.Strength"), bCalm ? .45 : 1.0), F(TEXT("User.Mode"), bAppear ? 1.0 : -1.0),
		I(TEXT("User.Glints"), int32(SFP::Pick(T, 14, 28, 48))), I(TEXT("User.Dust"), int32(SFP::Pick(T, 4, 8, 14))) };
}

S47FxPass::FParams S47FxPass::DevilFrame(double Show, double Spin, const FVector& LeanCm, ETier T)
{
	using namespace SFP;
	const double K = FMath::Clamp(Show, 0.0, 1.0);
	return { F(TEXT("User.Spin"), Spin), F(TEXT("User.Rate"), SFP::Pick(T, 14, 26, 44) * K), F(TEXT("User.Skirt"), SFP::Pick(T, 3, 5, 8) * K),
		V3(TEXT("User.Lean"), LeanCm), F(TEXT("User.Height"), 1400), F(TEXT("User.Radius"), 100), F(TEXT("User.Top"), 380),
		Col(TEXT("User.Tint"), FLinearColor(.56f, .47f, .35f, .34f)) };
}

// ---------- smoke ----------

S47FxPass::FSmoke S47FxPass::Exhaust(double SpeedMs, ETier T)
{
	FSmoke S;
	S.Rate = float((5 + .5 * FMath::Min(FMath::Abs(SpeedMs), 30.0)) * SFP::Pick(T, .5, .75, 1.0));
	S.Rise = 22; S.Spread = 14; S.Size = 8; S.Grow = 90; S.Life = 1.6f; S.Color = FLinearColor(.10f, .10f, .10f, .16f);
	return S;
}

S47FxPass::FSmoke S47FxPass::Gravel(double SpeedMs, bool bLoose, const FVector& BackUE, ETier T)
{
	FSmoke S;
	const double K = bLoose ? FMath::Clamp((FMath::Abs(SpeedMs) - 1.5) / 12.0, 0.0, 1.0) : 0.0;
	S.Rate = float(SFP::Pick(T, 10, 20, 34) * K);
	S.Velocity = BackUE.GetSafeNormal() * (120 + 160 * K); S.Rise = 30; S.Spread = 70; S.Size = 60; S.Grow = 420; S.Life = 3.2f;
	S.Color = FLinearColor(.50f, .42f, .32f, float(.30 * FMath::Max(K, .2)));
	return S;
}

S47FxPass::FSmoke S47FxPass::Transformer(bool bFault, ETier T)
{
	FSmoke S;
	S.Rate = bFault ? float(SFP::Pick(T, 3, 5, 8)) : 0.f;
	S.Velocity = FVector(0, 0, 30); S.Rise = 60; S.Spread = 25; S.Size = 40; S.Grow = 320; S.Life = 5.f; S.Color = FLinearColor(.07f, .07f, .07f, .35f);
	return S;
}

S47FxPass::FSmoke S47FxPass::Diesel(double Puff, bool bRunning, ETier T)
{
	FSmoke S;
	const double K = FMath::Clamp(Puff, 0.0, 1.0);
	if (K <= 0 && !bRunning) { S.Rate = 0; return S; }
	if (K <= 0)
	{
		// the haze: a set working steadily, a thin grey breath off the stack
		S.Rate = float(SFP::Pick(T, 2, 3, 5)); S.Velocity = FVector(0, 0, 70); S.Rise = 40; S.Spread = 10; S.Size = 10; S.Grow = 150; S.Life = 2.2f;
		S.Color = FLinearColor(.14f, .14f, .14f, .12f);
		return S;
	}
	// the puff: unburnt fuel on a cold start, black and thick, thrown up hard and spreading as it climbs
	S.Rate = float(SFP::Pick(T, 14, 24, 40) * K); S.Velocity = FVector(0, 0, 90 + 160 * K); S.Rise = 70; S.Spread = 30; S.Size = float(24 + 14 * K); S.Grow = 380; S.Life = 3.4f;
	S.Color = FLinearColor(.035f, .035f, .035f, float(.30 + .32 * K));
	return S;
}

S47FxPass::FParams S47FxPass::SmokeFrame(const FSmoke& S)
{
	using namespace SFP;
	return { F(TEXT("User.Rate"), FMath::Max(0.f, S.Rate)), V3(TEXT("User.Velocity"), S.Velocity), F(TEXT("User.Rise"), S.Rise), F(TEXT("User.Spread"), S.Spread),
		F(TEXT("User.Size"), S.Size), F(TEXT("User.Grow"), S.Grow), F(TEXT("User.Life"), FMath::Max(.2f, S.Life)), Col(TEXT("User.Color"), S.Color) };
}

// ---------- the self-test ----------

bool S47FxPass::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&](bool bCond, const FString& What) { Lines.Add(FString::Printf(TEXT("%s fx pass: %s"), bCond ? TEXT("PASS") : TEXT("FAIL"), *What)); bOk &= bCond; };
	// every name a list writes is one its system has, of the kind the script made it
	auto Fits = [](const TCHAR* Path, const FParams& P)
	{
		const TArray<FString>& U = Users(Path);
		if (U.IsEmpty()) return false;
		for (const FParam& X : P)
		{
			const FString N = X.Name.ToString();
			if (!N.StartsWith(TEXT("User.")) || !U.Contains(N.Mid(5))) return false;
			if (!FMath::IsFinite(X.V.X) || !FMath::IsFinite(X.V.Y) || !FMath::IsFinite(X.V.Z) || !FMath::IsFinite(X.V.W)) return false;
		}
		return true;
	};
	auto Get = [](const FParams& P, const TCHAR* N) { for (const FParam& X : P) if (X.Name == FName(N)) return X.V; return FVector4(-1, -1, -1, -1); };
	const ETier L = ETier::Low, Md = ETier::Medium, H = ETier::High;
	Check(TierOf(TEXT("low"), 1, 1) == L && TierOf(TEXT("high"), 1, 0) == L && TierOf(TEXT("high"), 0, 1) == Md && TierOf(TEXT("high"), 1, 1) == H && TierOf(TEXT("ultra"), 1, 2) == H,
		TEXT("the tier: the Low preset or reduced detail Low, reduced effects Medium, full effects High"));
	Check(Share(L) < Share(Md) && Share(Md) < Share(H) && FMath::IsNearlyEqual(Share(H), 1.0), TEXT("Low draws fewest, High all"));
	for (const TCHAR* P : { Strike, Rain, Glow, BeamDust, Rift, DustDevil, Smoke }) Check(Users(P).Num() >= 6, FString::Printf(TEXT("%s has its contract"), P));
	Check(Users(TEXT("/Game/Nothing.Nothing")).IsEmpty(), TEXT("an unknown system has no parameters"));
	// the strike
	const FParams S0 = StrikeStart(FVector(1200, -800, 130000), 0xbeefu, 5, 1.0, H, false);
	Check(Fits(Strike, S0) && Fits(Strike, StrikeFrame(.6, 300)), TEXT("the strike writes only NS_S47_Strike's parameters"));
	Check(Get(S0, TEXT("User.Top")).Z == 130000 && Get(S0, TEXT("User.Lit")).X == 0 && Get(S0, TEXT("User.Branches")).X == 3,
		TEXT("the strike starts dark, its top where the cloud is, at most three branches"));
	Check(StrikeEmbers(L, 1, false) < StrikeEmbers(Md, 1, false) && StrikeEmbers(Md, 1, false) < StrikeEmbers(H, 1, false) && StrikeEmbers(H, 1, true) < StrikeEmbers(H, 1, false)
		&& StrikeBranches(L, 3) == 1 && StrikeSmoke(L) < StrikeSmoke(H), TEXT("embers, steam and branches scale with the tier; Calm flashes throws fewer"));
	Check(StrikeWidthCm(4000, 1) > StrikeWidthCm(200, 1) && StrikeWidthCm(10, 1) >= 125 && StrikeWidthCm(100, .1) < StrikeWidthCm(100, 1),
		TEXT("the channel stays a line of light far off and narrows as it dims"));
	Check(FMath::IsNearlyEqual(Get(StrikeFrame(9, 1e9), TEXT("User.Lit")).X, 1.5) && Get(StrikeFrame(9, 1e9), TEXT("User.Width")).X <= 6000, TEXT("the frame's light and width are bounded"));
	// the rain
	const FRain R0 = RainRates(0, H), RL = RainRates(.8, L), RM = RainRates(.8, Md), RH = RainRates(.8, H);
	Check(R0.Cpu == 0 && R0.Gpu == 0 && R0.Splash == 0, TEXT("no rain, no particles"));
	Check(RL.Gpu == 0 && RM.Gpu == 0 && RH.Cpu == 0 && RL.Cpu < RM.Cpu && RM.Cpu < RH.Gpu && RL.Splash < RH.Splash,
		TEXT("Low and Medium rain on the CPU, High on the GPU, more of it at each step"));
	Check(Fits(Rain, RainFrame(RH, FVector(5000, 0, 0), 1)) && Get(RainFrame(RH, FVector(5000, 0, 0), 1), TEXT("User.Wind")).X <= 900.001, TEXT("the rain writes only NS_S47_Rain's parameters, wind bounded"));
	Check(Fits(Rain, RainBox(FVector(1e5, 10, 1400))) && Get(RainBox(FVector(1e5, 10, 1400)), TEXT("User.Extent")).X == 3000 && Get(RainBox(FVector(1e5, 10, 1400)), TEXT("User.Extent")).Y == 50
		&& Get(RainFrame(RH, FVector::ZeroVector, 1, 0), TEXT("User.Tint")).W == 0 && Get(RainFrame(RH, FVector::ZeroVector, 1), TEXT("User.Tint")).W == Get(RainFrame(RH, FVector::ZeroVector, 1, 1), TEXT("User.Tint")).W,
		TEXT("RAIN-INDOOR: the rain's box is its own parameter, bounded; a fade of 0 hides the streaks, none leaves the tint as it was"));
	// the glow, beam, rift, devil, smoke
	const FParams G0 = GlowExtra(5, 10, .8, true, true);
	Check(Fits(Glow, G0) && Get(G0, TEXT("User.Rays")).X == 2 && FMath::IsNearlyEqual(Get(G0, TEXT("User.Motes")).X, 4.0) && Get(G0, TEXT("User.Glint")).X == 0,
		TEXT("the glow: fewer rays and motes on reduced effects, no glint with Calm flashes"));
	for (const TCHAR* N : { TEXT("OrbColor"), TEXT("Size"), TEXT("Brightness"), TEXT("Phase") }) Check(Users(Glow).Contains(N), FString::Printf(TEXT("NS_S47_Glow takes NS_S47_Orb's %s"), N));
	const FParams B0 = BeamFrame(1400, 520, 0, 0, FVector::ZeroVector, H, FLinearColor::White), B1 = BeamFrame(1400, 520, 1, 0, FVector::ZeroVector, L, FLinearColor::White);
	Check(Fits(BeamDust, B1) && Get(B0, TEXT("User.Rate")).X == 0 && Get(B1, TEXT("User.Rate")).X > 0 && Get(B1, TEXT("User.Rate")).X < Get(BeamFrame(1400, 520, 1, 0, FVector::ZeroVector, H, FLinearColor::White), TEXT("User.Rate")).X,
		TEXT("beam dust: none with the lamp off, more on High"));
	const FParams F1 = RiftFire(true, 260, H, false), F2 = RiftFire(false, 260, L, true);
	Check(Fits(Rift, F1) && Get(F1, TEXT("User.Mode")).X == 1 && Get(F2, TEXT("User.Mode")).X == -1 && Get(F2, TEXT("User.Glints")).X < Get(F1, TEXT("User.Glints")).X && Get(F2, TEXT("User.Strength")).X < 1,
		TEXT("the rift: in when it comes, out when it goes, smaller on Low and with Calm flashes"));
	Check(Fits(DustDevil, DevilFrame(1, 3, FVector(200, 0, 0), Md)) && Get(DevilFrame(0, 3, FVector::ZeroVector, H), TEXT("User.Rate")).X == 0, TEXT("the dust devil writes its own parameters; at the end of its life none"));
	const FSmoke Ex = Exhaust(20, H), Gs = Gravel(15, true, FVector(1, 0, 0), H), Ga = Gravel(15, false, FVector(1, 0, 0), H), Tf = Transformer(false, H);
	Check(Fits(Smoke, SmokeFrame(Ex)) && Fits(Smoke, SmokeFrame(Gs)) && Ex.Rate > 0 && Gs.Rate > 0 && Ga.Rate == 0 && Tf.Rate == 0 && Transformer(true, L).Rate < Transformer(true, H).Rate,
		TEXT("smoke: exhaust while driving, dust only on dirt, the transformer only in a fault, fewer on Low"));
	{
		// GENERATOR-20261120: the standby diesel's stack: a black puff thicker and darker than its haze, nothing when it stands
		const FSmoke Puff = Diesel(1, true, H), Haze = Diesel(0, true, H), Still = Diesel(0, false, H), PuffLow = Diesel(1, true, L);
		Check(Fits(Smoke, SmokeFrame(Puff)) && Fits(Smoke, SmokeFrame(Haze)) && Puff.Rate > Haze.Rate * 4 && Puff.Color.A > Haze.Color.A * 2 && Puff.Color.R < Haze.Color.R
			&& Still.Rate == 0 && Haze.Rate > 0 && PuffLow.Rate < Puff.Rate && Diesel(.5, true, H).Rate < Puff.Rate,
			TEXT("smoke: the generator's start throws a black puff, it hazes thin while it runs and stands without any, fewer on Low"));
	}
	// INVASION-20261116
	const FParams C1 = CosmicFrame(230, .5, 1, H, false), C0 = CosmicFrame(230, .5, 0, H, false);
	Check(Fits(Cosmic, C1) && Get(C1, TEXT("User.Motes")).X > 0 && Get(C0, TEXT("User.Motes")).X == 0 && Get(CosmicFrame(230, 1, 1, L, true), TEXT("User.Motes")).X < Get(C1, TEXT("User.Motes")).X,
		TEXT("the Cosmic one writes only NS_S47_Cosmic's parameters; none shed when it is gone, fewer on Low and with Calm flashes"));
	const FParams U1 = UfoFrame(900, 4500, 1, .3, 1, H, false), U0 = UfoFrame(900, 4500, 0, .3, 1, H, false);
	Check(Fits(Ufo, U1) && Get(U1, TEXT("User.Sparks")).X > 0 && Get(U0, TEXT("User.Sparks")).X == 0 && Get(UfoFrame(900, 9e9, 1, 0, 1, L, true), TEXT("User.Beam")).X <= 6000,
		TEXT("the craft writes only NS_S47_Ufo's parameters; no sparks with the beam off, the beam bounded"));
	return bOk;
}
