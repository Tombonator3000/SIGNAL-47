#include "S47Moths.h"

#include "HAL/IConsoleManager.h"
#include "NiagaraComponent.h"
#include "S47Fx.h"
#include "S47Three.h"
#include "S47Weather.h"

const TCHAR* const S47Moths::System = TEXT("/Game/Signal47/FX/NS_S47_Insects.NS_S47_Insects");

// A named namespace, not an anonymous one: unity builds put several files in one translation unit.
namespace S47MothsLocal
{
	// The light the specks catch: pale, a little warm, low. s47.insects.Gain scales it live for tuning against the fixed exposure.
	const FLinearColor Tint(1.f, .84f, .62f, 1.f);
	TAutoConsoleVariable<float> CVarInsectGain(TEXT("s47.insects.Gain"), 1.5f, TEXT("GAS-STATION-LIFT-01: the moth swarms' (canopy and lamps) and motes' brightness, times (1.5 default)."));
	const FName UCount(TEXT("User.Count")), UMotes(TEXT("User.Motes")), UExtent(TEXT("User.Extent")), UWind(TEXT("User.Wind")), UTint(TEXT("User.Tint"));
}
namespace SML = S47MothsLocal;

UNiagaraComponent* S47Moths::Attach(AS47Web* W, USceneComponent* Parent, const FVector& AtUE, const FVector& Extent, const TCHAR* Name)
{
	UNiagaraComponent* C = S47Fx::Make(W, Parent, System, Name);
	if (!C) return nullptr; // Make has said why
	C->SetWorldLocation(AtUE);
	C->SetVariableVec3(SML::UExtent, Extent);
	C->SetVariableLinearColor(SML::UTint, SML::Tint);
	C->SetVariableFloat(SML::UCount, 0.f);
	C->SetVariableFloat(SML::UMotes, 0.f);
	C->SetVariableVec3(SML::UWind, FVector::ZeroVector);
	return C;
}

void S47Moths::Drive(UNiagaraComponent* C, const FS47StationInsects::FIn& In, double Share)
{
	if (!C) return;
	C->SetVariableFloat(SML::UCount, float(FS47StationInsects::InsectRate(In) * Share));
	C->SetVariableFloat(SML::UMotes, float(FS47StationInsects::MoteRate(In) * Share));
	// The wind in the box's own terms (three's x east, z south), slow enough to read as drift, not streaks.
	const S47Weather::FLive& Live = S47Weather::Live();
	const double WindCmS = FS47StationInsects::WindCmS;
	const FVector Blow = Live.bOn ? S47Three::DirToUE(FVector(Live.DirX, 0, Live.DirZ)).GetSafeNormal2D() * (In.Wind * WindCmS) : FVector::ZeroVector;
	C->SetVariableVec3(SML::UWind, C->GetComponentTransform().InverseTransformVectorNoScale(Blow).GetClampedToMaxSize(WindCmS));
	C->SetVariableLinearColor(SML::UTint, SML::Tint * (SML::CVarInsectGain.GetValueOnGameThread() * float(FMath::Clamp(In.Lit, 0., 1.))));
}

// A sodium lamp's swarm hangs in a box 3 m across and 1.4 m deep under its bowl, a porch light's 1.4 m across and 0.9 m deep. Their
// counts: the canopy's 48 a second over its 16 x 4.5 m tube field, a street lamp about a quarter of that (some 45 about at once), a
// porch light a tenth (some 18): denser round one bulb than under the long tubes, as they are.
FVector S47Moths::LampExtent(bool bBig) { return bBig ? FVector(150, 150, 140) : FVector(70, 70, 90); }
double S47Moths::LampShare(bool bBig) { return bBig ? .25 : .1; }

bool S47Moths::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&](bool bCond, const TCHAR* What) { Lines.Add(FString::Printf(TEXT("%s moths: %s"), bCond ? TEXT("PASS") : TEXT("FAIL"), What)); bOk &= bCond; };
	const FS47StationInsects::FIn Night;
	FS47StationInsects::FIn Shower = Night; Shower.Rain = .6;
	FS47StationInsects::FIn Day = Night; Day.Moth = 0;
	const double Street = FS47StationInsects::InsectRate(Night) * LampShare(true), Porch = FS47StationInsects::InsectRate(Night) * LampShare(false);
	Check(Street > 0 && Street < FS47StationInsects::MaxRate && Porch > 0 && Porch < Street, TEXT("a street lamp has fewer than the canopy, a porch light fewer still"));
	Check(FS47StationInsects::InsectRate(Shower) * LampShare(true) == 0 && FS47StationInsects::InsectRate(Day) * LampShare(true) == 0, TEXT("the lamps' moths keep the canopy's rule: none in rain or by day"));
	Check(LampExtent(false).X < LampExtent(true).X && LampExtent(true).X < 225, TEXT("a lamp's box is smaller than the tube field"));
	return bOk;
}
