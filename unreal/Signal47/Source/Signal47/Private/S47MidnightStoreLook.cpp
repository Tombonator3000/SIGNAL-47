#include "S47MidnightStoreLook.h"

#include "Components/RectLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Math/RotationMatrix.h"
#include "S47Audio.h"
#include "S47Main.h"
#include "S47MidnightDressing.h"
#include "S47MidnightStation.h"
#include "S47Three.h"
#include "S47Web.h"

namespace
{
	const FVector Till(7981.11,6.55,2070.31);
	const FVector Bag(7980.70,6.49,2069.88);
	const FVector Tube(7980.93,8.42,2070.16);
	const TCHAR* HumKey=TEXT("midnight:till-ballast");
	// CALICHE-SOUNDS-20261208 (s47.caliche.Sounds): the west-wall cooler's compressor, on top of the cabinet, on the shop's power
	const FVector CoolerTop(7973.75,7.65,2069.70);
	const TCHAR* CoolerKey=TEXT("midnight:cooler-hum");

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
	constexpr double HousingW=.30, HousingH=.12, HousingD=.09, HeadR=.04, HeadL=.06, HeadTilt=30.;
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
	void Ballast(US47Main* M)
	{
		if (!M->Audio) return;
		const FString Sound=M->Audio->Recorded(TEXT("hum"));
		if (!Sound.IsEmpty()) M->Audio->LoopSfx(HumKey,Sound,FS47Sound{.Gain=.095f,.At=Tube,.Lp=1150.f});
		const FString Cooler=FS47MidnightStation::SoundsOn() ? M->Audio->Recorded(TEXT("coolerhum")) : FString();
		if (!Cooler.IsEmpty()) M->Audio->LoopSfx(CoolerKey,Cooler,FS47Sound{.Gain=.11f,.At=CoolerTop});
	}
}

void FS47MidnightStoreLook::Start(US47Main* M)
{
	auto* World=M->Web.Get();
	if (!World) return;
	auto* Mesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
	auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque"));
	if(Mesh && Base)
	{
		auto* Lens=UMaterialInstanceDynamic::Create(Base,World);
		Lens->SetVectorParameterValue(TEXT("Color"),FLinearColor(.12f,.006f,.003f));
		Lens->SetVectorParameterValue(TEXT("Emissive"),FLinearColor(1.f,.10f,.04f));
		Lens->SetScalarParameterValue(TEXT("EmissivePower"),0.f);
		EmergencyLens=Lens;
		for(const auto& Lamp:EmergencyRoute) AddEmergencyLamp(World,Lamp,Mesh,Lens,EmergencyFixtures);
		BuildUnits(World,Mesh,Base,Lens);
	}
	Ballast(M);
}

FS47MidnightStoreLook::FS47MidnightStoreLook()=default;
FS47MidnightStoreLook::~FS47MidnightStoreLook()=default;

void FS47MidnightStoreLook::BuildUnits(AS47Web* World,UStaticMesh* Cube,UMaterialInterface* Base,UMaterialInstanceDynamic* Lens)
{
	using namespace S47MidnightDressing;
	EmergencySwap=MakeUnique<FSwap>(EPart::Emergency);
	EmergencySwap->Begin(World,TEXT("road"));
	auto* Cylinder=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	UStaticMesh* Modelled=ModelledUnit ? S47MidnightDressing::Mesh(ModelledUnit) : nullptr;
	if(!Cylinder && !Modelled) return;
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
		const int32 G=EmergencySwap->Group();
		// the d319 parts of this lamp: its lens cube and its cone (AddEmergencyLamp adds them in that order)
		for(int32 K:{I*2,I*2+1}) if(EmergencyFixtures.IsValidIndex(K)) EmergencySwap->Old(G,EmergencyFixtures[K].Get());
		const FVector N(U.Out.X,0.,U.Out.Y), T(U.Out.Y,0.,-U.Out.X);
		const FRotator Square=FRotationMatrix::MakeFromXY(S47Three::DirToUE(T),S47Three::DirToUE(N)).Rotator();
		TArray<UStaticMeshComponent*> Made;
		if(Modelled)
		{
			const FVector Lo=UnitPoint(U,-.20,0.,-.14), Hi=UnitPoint(U,.20,.14,.14);
			const FBox3 Box{FMath::Min(Lo.X,Hi.X),FMath::Max(Lo.X,Hi.X),Lo.Y,Hi.Y,FMath::Min(Lo.Z,Hi.Z),FMath::Max(Lo.Z,Hi.Z)};
			if(auto* C=Place(World,Modelled,Box,U.Out.X,U.Out.Y,EFit::Fit)) Made.Add(C);
		}
		else
		{
			// the housing (a pressed steel box), two vent slots and the charge lamp on its face, the conduit up the wall to the ceiling
			Made.Add(UnitPart(World,Cube,Housing,UnitPoint(U,0.,HousingD*.5,0.),Square,FVector(HousingW,HousingD,HousingH)));
			for(double Up:{-.018,-.034}) Made.Add(UnitPart(World,Cube,Slot,UnitPoint(U,-.04,HousingD+.001,Up),Square,FVector(.15,.003,.006)));
			Made.Add(UnitPart(World,Cube,Charge,UnitPoint(U,.105,HousingD+.003,-.025),Square,FVector(.012,.006,.012)));
			const double Rise=U.Ceiling-(U.Wall.Y+HousingH*.5);
			if(Rise>.02) Made.Add(UnitPart(World,Cube,Pipe,UnitPoint(U,-.12,.016,HousingH*.5+Rise*.5),Square,FVector(.024,.024,Rise)));
			// two lamp heads on the housing's top, tilted out and down, each with its red lens (the lens material glows at a power cut)
			const FVector Aim=(N*FMath::Cos(FMath::DegreesToRadians(HeadTilt))-FVector(0.,FMath::Sin(FMath::DegreesToRadians(HeadTilt)),0.)).GetSafeNormal();
			const FRotator Head=FRotationMatrix::MakeFromZ(S47Three::DirToUE(Aim)).Rotator();
			for(double Side:{-.085,.085})
			{
				const FVector Centre=UnitPoint(U,Side,.055,HousingH*.5+HeadR);
				Made.Add(UnitPart(World,Cylinder,Housing,Centre,Head,FVector(HeadR*2.,HeadR*2.,HeadL)));
				Made.Add(UnitPart(World,Cylinder,Lens,Centre+Aim*(HeadL*.5+.002),Head,FVector(HeadR*1.7,HeadR*1.7,.004)));
			}
		}
		for(auto* C:Made) { UnitParts.Add(C); EmergencySwap->New(G,C); }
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
		UnitParts.Add(Light);
		UnitLights.Add(Light);
		EmergencySwap->New(G,Light);
	}
	EmergencySwap->Step();
	UE_LOG(LogTemp,Display,TEXT("S47: backrooms 3a: %d emergency units on their walls (%s), %d lights"),UnitLights.Num(),Modelled ? ModelledUnit : TEXT("code-built housing, heads, lenses, charge lamp, conduit"),UnitLights.Num());
}

void FS47MidnightStoreLook::SetPower(US47Main* M,bool bPowered)
{
	if(auto* Lens=EmergencyLens.Get()) Lens->SetScalarParameterValue(TEXT("EmissivePower"),bPowered ? 0.f : BatteryGlow);
	for(const auto& Part:EmergencyFixtures)
		if(auto* Light=Cast<URectLightComponent>(Part.Get())) Light->SetVisibility(!bPowered);
	// BACKROOMS-3A: the units' cones as the cubes', the charge lamp lit on mains (whichever the switch shows; the other is hidden in game)
	for(const auto& Part:UnitLights) if(Part.IsValid()) Part->SetVisibility(!bPowered);
	if(auto* Charge=ChargeLamp.Get()) Charge->SetScalarParameterValue(TEXT("EmissivePower"),bPowered ? 2.5f : 0.f);
	if (!M->Audio) return;
	M->Audio->Stop(HumKey,.08f);
	M->Audio->Stop(CoolerKey,.6f); // (the compressor runs down; Ballast starts it again with the power)
	if (bPowered)
	{
		M->Audio->Sfx(M->Audio->Recorded(TEXT("contactor"),TEXT("switch")),FS47Sound{.Gain=.34f,.At=Tube});
		Ballast(M);
	}
}

void FS47MidnightStoreLook::BagSound(US47Main* M) const
{
	if (M->Audio) M->Audio->Sfx(TEXT("paper0"),FS47Sound{.Gain=.33f,.Rate=1.12f,.At=Bag,.When=.12f});
}

void FS47MidnightStoreLook::SaleSound(US47Main* M) const
{
	if (!M->Audio) return;
	M->Audio->Sfx(M->Audio->Or(TEXT("small_switch"),TEXT("click")),FS47Sound{.Gain=.58f,.Rate=.82f,.At=Till});
	M->Audio->Sfx(TEXT("paper1"),FS47Sound{.Gain=.40f,.Rate=1.08f,.At=Till,.When=.15f});
	// CALICHE-SOUNDS-20261208 (s47.caliche.Sounds): the register's keys, its drawer bell and the drawer running out
	const FString Bell=FS47MidnightStation::SoundsOn() ? M->Audio->Recorded(TEXT("tillbell")) : FString();
	if (!Bell.IsEmpty()) { M->Audio->Sfx(Bell,FS47Sound{.Gain=.5f,.At=Till}); UE_LOG(LogTemp,Display,TEXT("S47 Midnight: till drawer bell")); }
}

bool FS47MidnightStoreLook::PowerMatches(bool bPowered) const
{
	// (the visible flag, not IsVisible: BACKROOMS-3A hides one of the two sets in game, and both follow the power)
	return EmergencyFixtures.Num()==FixtureCount &&
		!EmergencyFixtures.ContainsByPredicate([bPowered](const TWeakObjectPtr<USceneComponent>& Part)
		{
			return !Part.IsValid() || Part->GetVisibleFlag()!=(Part->IsA<UStaticMeshComponent>() || !bPowered);
		}) &&
		!UnitLights.ContainsByPredicate([bPowered](const TWeakObjectPtr<USceneComponent>& Part) { return !Part.IsValid() || Part->GetVisibleFlag()==bPowered; });
}

void FS47MidnightStoreLook::Stop(US47Main* M)
{
	if (IsValid(M) && M->Audio) { M->Audio->Stop(HumKey,.05f); M->Audio->Stop(CoolerKey,.05f); }
	if(EmergencySwap) { EmergencySwap->End(); EmergencySwap.Reset(); }
	for(const auto& Part:EmergencyFixtures) if(Part.IsValid()) Part->DestroyComponent();
	for(const auto& Part:UnitParts) if(Part.IsValid()) Part->DestroyComponent();
	EmergencyFixtures.Reset();
	UnitParts.Reset();
	UnitLights.Reset();
	EmergencyLens.Reset();
	ChargeLamp.Reset();
}
