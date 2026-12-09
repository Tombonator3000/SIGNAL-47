#include "S47Moths.h"

#include "HAL/IConsoleManager.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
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
	TAutoConsoleVariable<float> CVarInsectGain(TEXT("s47.insects.Gain"), 2.15f, TEXT("GAS-STATION-LIFT-01 + D330: the moth swarms' (canopy and lamps) and motes' brightness, times (2.15 default)."));
	// MOTHS-SAME-20261115: the swarms must read at a distance. The sprites grow with the camera's distance (to Far times), the lamps' swarms
	// are denser, and with the lamp lit a few moths near its beam drift into it. All set from code through the existing user parameters
	// and the component's scale: no asset edit. 0 = the old swarms.
	TAutoConsoleVariable<int32> CVarSeen(TEXT("s47.look.MothsSeen"), 1, TEXT("MOTHS-SAME-20261115: 1 (default) makes the moth swarms read at a distance (bigger specks far off, denser at lamps, some drift into the flashlight beam). 0 = the old swarms."));
	bool bBeamOn = false;
	constexpr double GrowFromCm = 550, GrowSpanCm = 2200, GrowFar = 3.0, DenseLamps = 1.75, BeamRangeCm = 2200, BeamCone = .86, BeamPullCmS = 70, BeamBoost = 1.45;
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

void S47Moths::NoteBeam(bool bOn) { SML::bBeamOn = bOn; }

void S47Moths::Drive(UNiagaraComponent* C, const FS47StationInsects::FIn& In, double Share)
{
	if (!C) return;
	// the camera, for the distance growth and the beam (no allocation: a lookup and a few vectors)
	double Grow = 1, Dense = 1, Boost = 1;
	FVector Pull = FVector::ZeroVector;
	if (SML::CVarSeen.GetValueOnGameThread() != 0)
	{
		const UWorld* World = C->GetWorld();
		const APlayerController* Pc = World ? World->GetFirstPlayerController() : nullptr;
		if (Pc && Pc->PlayerCameraManager)
		{
			const FVector Eye = Pc->PlayerCameraManager->GetCameraLocation(), Fwd = Pc->PlayerCameraManager->GetCameraRotation().Vector();
			const FVector At = C->GetComponentLocation();
			const double Dist = FVector::Dist(Eye, At);
			Grow = 1 + (SML::GrowFar - 1) * FMath::Clamp((Dist - SML::GrowFromCm) / SML::GrowSpanCm, 0., 1.);
			Dense = Share < 1. ? SML::DenseLamps : 1.; // the lamps' swarms (the canopy's, Share 1, is already full)
			const FVector To = At - Eye;
			if (SML::bBeamOn && Dist > 1. && Dist < SML::BeamRangeCm && FVector::DotProduct(To / Dist, Fwd) > SML::BeamCone)
			{
				// a few drift into the lit beam: toward its axis, in the box's terms below; and the specks it catches shine
				Boost = SML::BeamBoost;
				const FVector OnAxis = Eye + Fwd * FVector::DotProduct(To, Fwd);
				Pull = (OnAxis - At).GetClampedToMaxSize(SML::BeamPullCmS);
			}
		}
	}
	if (!FMath::IsNearlyEqual(C->GetComponentScale().X, Grow, .02)) C->SetWorldScale3D(FVector(Grow));
	C->SetVariableFloat(SML::UCount, float(FS47StationInsects::InsectRate(In) * Share * Dense * (Grow > 1 ? FMath::Sqrt(Grow) : 1.) * (Pull.IsNearlyZero() ? 1. : 1.25)));
	C->SetVariableFloat(SML::UMotes, float(FS47StationInsects::MoteRate(In) * Share));
	// The wind in the box's own terms (three's x east, z south), slow enough to read as drift, not streaks.
	const S47Weather::FLive& Live = S47Weather::Live();
	const double WindCmS = FS47StationInsects::WindCmS;
	const FVector Blow = Live.bOn ? S47Three::DirToUE(FVector(Live.DirX, 0, Live.DirZ)).GetSafeNormal2D() * (In.Wind * WindCmS) : FVector::ZeroVector;
	C->SetVariableVec3(SML::UWind, C->GetComponentTransform().InverseTransformVectorNoScale(Blow + Pull).GetClampedToMaxSize(WindCmS));
	C->SetVariableLinearColor(SML::UTint, SML::Tint * (SML::CVarInsectGain.GetValueOnGameThread() * float(FMath::Clamp(In.Lit, 0., 1.) * Boost)));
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
