#include "S47MidnightBackrooms.h"

#include "Components/RectLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Math/RotationMatrix.h"
#include "S47Main.h"
#include "S47MidnightDressing.h"
#include "S47Three.h"
#include "S47Web.h"

// BACKROOMS-3A E2 (Tom 8 Dec: models and look the same in every mode): the five battery emergency lights belong to the station's rooms,
// so FS47MidnightBackrooms builds them wherever it is built (Night Shift, Freeform/SARO's Caliche rear, Dead Air's store rooms), not
// FS47MidnightStoreLook (Night Shift only). The d319 lens cube and red cone per lamp, and (s47.look.GasModels.Emergency) the wall unit
// that stands in for them. Power drives them: on mains the cones are off and the unit's charge lamp glows; at a cut the cones and the
// lens glow. A mode that never cuts the power shows mains. FS47MidnightStoreLook::SetPower and PowerMatches forward here.
namespace S47BackroomEmergency
{
	struct FEmergencyLamp
	{
		FVector Source, Target;
		float Lumens, Reach;
	};
	const FEmergencyLamp EmergencyRoute[]={
		// Existing entrance light, then the sales aisle, the internal ramp and the breaker in the service bay.
		{{7982.56,7.66,2067.38},{7980.55,5.87,2068.62},22.f,255.f},
		{{7980.40,8.19,2074.98},{7979.95,5.46,2076.58},30.f,270.f},
		{{7975.47,8.17,2077.35},{7975.46,5.80,2077.96},35.f,275.f},
		{{7975.55,8.43,2079.18},{7977.36,6.16,2080.00},28.f,270.f},
		{{7981.72,8.54,2080.26},{7982.24,7.35,2080.20},16.f,190.f},
	};
	constexpr int32 FixtureCount=UE_ARRAY_COUNT(EmergencyRoute)*2;
	constexpr float BatteryGlow=1.15f;

	// BACKROOMS-3A (s47.look.GasModels.Emergency; ROM.md L-01..L-05): each lamp as a 1986 battery unit on a wall instead of a red cube
	// 0.4 m off it (and one in mid air over the bay's stair). Wall: the unit's back on the wall's face at its housing's middle; Out:
	// the wall's normal into the room; Ceiling: where its conduit goes up to. The cone aims at the same target as before.
	struct FEmergencyUnit
	{
		FVector Wall;
		FVector2D Out;
		double Ceiling;
	};
	const FEmergencyUnit EmergencyUnits[]={
		{{7982.82,7.80,2067.20},{-1.,0.},8.55},		// L-01 inside, over the entrance door (the east wall's inner face)
		{{7980.40,7.90,2077.78},{0.,-1.},8.55},		// L-02 the north wall over the sales aisle
		{{7975.47,8.02,2077.78},{0.,-1.},8.55},		// L-03 over the stair opening to the bay (Tom's photo 2)
		{{7975.55,8.60,2078.22},{0.,1.},10.30},		// L-04 the bay's south wall over the stair's run (it hung in mid air)
		{{7982.40,8.75,2080.20},{-1.,0.},10.30},	// L-05 the bay's east wall over the breaker
	};
	static_assert(UE_ARRAY_COUNT(EmergencyUnits)==UE_ARRAY_COUNT(EmergencyRoute));
	// Wave 5's modelled unit (the emergency light with its EXIT sign, being modelled): put its package here and it stands on the same
	// anchor and switch in place of the code-built housing, heads and conduit (fitted into a 0.40 x 0.28 x 0.14 m box on the wall).
	const TCHAR* const ModelledUnit=nullptr;
	// The unit's parts in its own frame (metres): across the wall, out of it, up from the housing's middle
	constexpr double UnitHousingW=.30, UnitHousingH=.12, UnitHousingD=.09, UnitHeadR=.04, UnitHeadL=.06, UnitHeadTilt=30.;
	FVector UnitPoint(const FEmergencyUnit& U,double Across,double Out,double Up)
	{
		const FVector N(U.Out.X,0.,U.Out.Y), T(U.Out.Y,0.,-U.Out.X);
		return U.Wall+T*Across+N*Out+FVector(0.,Up,0.);
	}
	FVector UnitSource(const FEmergencyUnit& U) { return UnitPoint(U,0.,.13,.075); }

	UStaticMeshComponent* UnitPart(AS47Web* World,UStaticMesh* Mesh,UMaterialInterface* Material,const FVector& At,const FRotator& Rotation,const FVector& Scale)
	{
		auto* Part=NewObject<UStaticMeshComponent>(World);
		World->AddInstanceComponent(Part);
		Part->SetupAttachment(World->GetRootComponent());
		Part->SetMobility(EComponentMobility::Movable);
		Part->SetStaticMesh(Mesh);
		Part->SetMaterial(0,Material);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetCastShadow(false);
		Part->bAffectDistanceFieldLighting=false;
		Part->SetWorldLocationAndRotation(S47Three::ToUE(At),Rotation);
		Part->SetWorldScale3D(Scale);
		Part->RegisterComponent();
		return Part;
	}
	UMaterialInstanceDynamic* UnitPaint(UMaterialInterface* Base,AS47Web* World,const FLinearColor& Colour,float Roughness)
	{
		auto* Mid=UMaterialInstanceDynamic::Create(Base,World);
		Mid->SetVectorParameterValue(TEXT("Color"),Colour);
		Mid->SetScalarParameterValue(TEXT("Roughness"),Roughness);
		return Mid;
	}

	template<class T> T* BatteryPart(AS47Web* World,const FVector& At)
	{
		auto* Part=NewObject<T>(World);
		World->AddInstanceComponent(Part);
		Part->SetupAttachment(World->GetRootComponent());
		Part->SetMobility(EComponentMobility::Movable);
		Part->SetWorldLocation(S47Three::ToUE(At));
		Part->SetVisibility(false);
		return Part;
	}

	void AddEmergencyLamp(AS47Web* World,const FEmergencyLamp& Lamp,UStaticMesh* LensMesh,
		UMaterialInterface* LensMaterial,TArray<TWeakObjectPtr<USceneComponent>>& Fixtures)
	{
		auto* Lens=BatteryPart<UStaticMeshComponent>(World,Lamp.Source);
		Lens->SetStaticMesh(LensMesh);
		Lens->SetMaterial(0,LensMaterial);
		Lens->SetVisibility(true);
		Lens->SetWorldScale3D(FVector(.095,.045,.028));
		Lens->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Lens->SetCastShadow(false);
		Lens->bAffectDynamicIndirectLighting=false;
		Lens->bAffectDistanceFieldLighting=false;
		Lens->RegisterComponent();
		Fixtures.Add(Lens);

		auto* Light=BatteryPart<URectLightComponent>(World,Lamp.Source-FVector(0.,.03,0.));
		Light->SetWorldRotation(S47Three::DirToUE(Lamp.Target-Lamp.Source).Rotation());
		Light->SetIntensityUnits(ELightUnits::Lumens);
		Light->SetIntensity(Lamp.Lumens);
		Light->SetLightColor(FLinearColor(1.f,.065f,.031f));
		Light->SetAttenuationRadius(Lamp.Reach);
		Light->SetSourceWidth(8.f);
		Light->SetSourceHeight(4.f);
		Light->SetBarnDoorAngle(70.f);
		Light->SetCastShadows(true);
		Light->SetVolumetricScatteringIntensity(.12f);
		Light->RegisterComponent();
		Fixtures.Add(Light);
	}
}

void FS47MidnightBackrooms::BuildEmergency()
{
	using namespace S47BackroomEmergency;
	namespace SD=S47MidnightDressing;
	auto* World=M.IsValid() ? M->Web.Get() : nullptr;
	if(!World) return;
	auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
	auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque"));
	if(!Cube || !Base) return;
	auto* Lens=UMaterialInstanceDynamic::Create(Base,World);
	Lens->SetVectorParameterValue(TEXT("Color"),FLinearColor(.12f,.006f,.003f));
	Lens->SetVectorParameterValue(TEXT("Emissive"),FLinearColor(1.f,.10f,.04f));
	Lens->SetScalarParameterValue(TEXT("EmissivePower"),0.f);
	EmergencyLens=Lens;
	for(const auto& Lamp:EmergencyRoute) AddEmergencyLamp(World,Lamp,Cube,Lens,EmergencyFixtures);
	EmergencySwap.Begin(World,TEXT("road"));

	auto* Cylinder=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	UStaticMesh* Modelled=ModelledUnit ? SD::Mesh(ModelledUnit) : nullptr;
	if(!Cylinder && !Modelled) { SetEmergency(HasPower); return; }
	auto* Housing=UnitPaint(Base,World,FLinearColor(.56f,.54f,.48f),.55f);
	auto* Pipe=UnitPaint(Base,World,FLinearColor(.22f,.23f,.23f),.4f);
	auto* Slot=UnitPaint(Base,World,FLinearColor(.02f,.02f,.02f),.7f);
	auto* Charge=UnitPaint(Base,World,FLinearColor(.25f,.015f,.008f),.3f);
	Charge->SetVectorParameterValue(TEXT("Emissive"),FLinearColor(1.f,.08f,.03f));
	Charge->SetScalarParameterValue(TEXT("EmissivePower"),2.5f);
	ChargeLamp=Charge;
	for(int32 I=0;I<UE_ARRAY_COUNT(EmergencyUnits);++I)
	{
		const FEmergencyUnit& U=EmergencyUnits[I];
		const FEmergencyLamp& Lamp=EmergencyRoute[I];
		const int32 G=EmergencySwap.Group();
		// the d319 parts of this lamp: its lens cube and its cone (AddEmergencyLamp adds them in that order)
		for(int32 K:{I*2,I*2+1}) if(EmergencyFixtures.IsValidIndex(K)) EmergencySwap.Old(G,EmergencyFixtures[K].Get());
		const FVector N(U.Out.X,0.,U.Out.Y), T(U.Out.Y,0.,-U.Out.X);
		const FRotator Square=FRotationMatrix::MakeFromXY(S47Three::DirToUE(T),S47Three::DirToUE(N)).Rotator();
		TArray<UStaticMeshComponent*> Made;
		if(Modelled)
		{
			const FVector Lo=UnitPoint(U,-.20,0.,-.14), Hi=UnitPoint(U,.20,.14,.14);
			const SD::FBox3 Box{FMath::Min(Lo.X,Hi.X),FMath::Max(Lo.X,Hi.X),Lo.Y,Hi.Y,FMath::Min(Lo.Z,Hi.Z),FMath::Max(Lo.Z,Hi.Z)};
			if(auto* C=SD::Place(World,Modelled,Box,U.Out.X,U.Out.Y,SD::EFit::Fit)) Made.Add(C);
		}
		else
		{
			// the housing (a pressed steel box), two vent slots and the charge lamp on its face, the conduit up the wall to the ceiling
			Made.Add(UnitPart(World,Cube,Housing,UnitPoint(U,0.,UnitHousingD*.5,0.),Square,FVector(UnitHousingW,UnitHousingD,UnitHousingH)));
			for(double Up:{-.018,-.034}) Made.Add(UnitPart(World,Cube,Slot,UnitPoint(U,-.04,UnitHousingD+.001,Up),Square,FVector(.15,.003,.006)));
			Made.Add(UnitPart(World,Cube,Charge,UnitPoint(U,.105,UnitHousingD+.003,-.025),Square,FVector(.012,.006,.012)));
			const double Rise=U.Ceiling-(U.Wall.Y+UnitHousingH*.5);
			if(Rise>.02) Made.Add(UnitPart(World,Cube,Pipe,UnitPoint(U,-.12,.016,UnitHousingH*.5+Rise*.5),Square,FVector(.024,.024,Rise)));
			// two lamp heads on the housing's top, tilted out and down, each with its red lens (the lens material glows at a power cut)
			const FVector Aim=(N*FMath::Cos(FMath::DegreesToRadians(UnitHeadTilt))-FVector(0.,FMath::Sin(FMath::DegreesToRadians(UnitHeadTilt)),0.)).GetSafeNormal();
			const FRotator Head=FRotationMatrix::MakeFromZ(S47Three::DirToUE(Aim)).Rotator();
			for(double Side:{-.085,.085})
			{
				const FVector Centre=UnitPoint(U,Side,.055,UnitHousingH*.5+UnitHeadR);
				Made.Add(UnitPart(World,Cylinder,Housing,Centre,Head,FVector(UnitHeadR*2.,UnitHeadR*2.,UnitHeadL)));
				Made.Add(UnitPart(World,Cylinder,Lens,Centre+Aim*(UnitHeadL*.5+.002),Head,FVector(UnitHeadR*1.7,UnitHeadR*1.7,.004)));
			}
		}
		for(auto* C:Made) { EmergencyParts.Add(C); EmergencySwap.New(G,C); }
		if(Made.IsEmpty()) continue;
		// the cone from the unit's heads to the same target, as AddEmergencyLamp's
		const FVector Source=UnitSource(U);
		auto* Light=BatteryPart<URectLightComponent>(World,Source);
		Light->SetWorldRotation(S47Three::DirToUE(Lamp.Target-Source).Rotation());
		Light->SetIntensityUnits(ELightUnits::Lumens);
		Light->SetIntensity(Lamp.Lumens);
		Light->SetLightColor(FLinearColor(1.f,.065f,.031f));
		Light->SetAttenuationRadius(Lamp.Reach);
		Light->SetSourceWidth(8.f);
		Light->SetSourceHeight(4.f);
		Light->SetBarnDoorAngle(70.f);
		Light->SetCastShadows(true);
		Light->SetVolumetricScatteringIntensity(.12f);
		Light->RegisterComponent();
		EmergencyParts.Add(Light);
		EmergencyLights.Add(Light);
		EmergencySwap.New(G,Light);
	}
	EmergencySwap.Step();
	UE_LOG(LogTemp,Display,TEXT("S47: backrooms 3a: %d emergency units on their walls (%s), %d lights"),EmergencyLights.Num(),Modelled ? ModelledUnit : TEXT("code-built housing, heads, lenses, charge lamp, conduit"),EmergencyLights.Num());
	SetEmergency(HasPower);
}

void FS47MidnightBackrooms::SetEmergency(bool bPowered)
{
	using namespace S47BackroomEmergency;
	if(auto* Lens=EmergencyLens.Get()) Lens->SetScalarParameterValue(TEXT("EmissivePower"),bPowered ? 0.f : BatteryGlow);
	for(const auto& Part:EmergencyFixtures)
		if(auto* Light=Cast<URectLightComponent>(Part.Get())) Light->SetVisibility(!bPowered);
	// the units' cones as the cubes', the charge lamp lit on mains (whichever the switch shows; the other is hidden in game)
	for(const auto& Part:EmergencyLights) if(Part.IsValid()) Part->SetVisibility(!bPowered);
	if(auto* Charge=ChargeLamp.Get()) Charge->SetScalarParameterValue(TEXT("EmissivePower"),bPowered ? 2.5f : 0.f);
}

bool FS47MidnightBackrooms::EmergencyMatches(bool bPowered) const
{
	using namespace S47BackroomEmergency;
	// (the visible flag, not IsVisible: the swap hides one of the two sets in game, and both follow the power)
	return EmergencyFixtures.Num()==FixtureCount &&
		!EmergencyFixtures.ContainsByPredicate([bPowered](const TWeakObjectPtr<USceneComponent>& Part)
		{
			return !Part.IsValid() || Part->GetVisibleFlag()!=(Part->IsA<UStaticMeshComponent>() || !bPowered);
		}) &&
		!EmergencyLights.ContainsByPredicate([bPowered](const TWeakObjectPtr<USceneComponent>& Part) { return !Part.IsValid() || Part->GetVisibleFlag()==bPowered; });
}

int32 FS47MidnightBackrooms::EmergencyUnitCount() const { return EmergencyLights.Num(); }

void FS47MidnightBackrooms::StopEmergency()
{
	EmergencySwap.End();
	for(const auto& Part:EmergencyFixtures) if(Part.IsValid()) Part->DestroyComponent();
	for(const auto& Part:EmergencyParts) if(Part.IsValid()) Part->DestroyComponent();
	EmergencyFixtures.Reset();
	EmergencyParts.Reset();
	EmergencyLights.Reset();
	EmergencyLens.Reset();
	ChargeLamp.Reset();
}
