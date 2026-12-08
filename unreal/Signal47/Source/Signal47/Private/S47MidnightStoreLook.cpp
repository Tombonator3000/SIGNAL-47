#include "S47MidnightStoreLook.h"

#include "Components/RectLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "S47Audio.h"
#include "S47Main.h"
#include "S47MidnightStation.h"
#include "S47Three.h"
#include "S47Web.h"
#include "S47Walker.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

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
	TAutoConsoleVariable<int32> CVarCalicheLampBodies(TEXT("s47.caliche.LampBodies"),1,
		TEXT("Night Shift, Tom 8 Dec: 1 the red emergency lenses on the battery route have a box and a rod up to the ceiling (one with its ceiling more than 0.45 m above is lifted to it); 0: the bare lenses of d319. Read when the shift starts."));
	constexpr float BatteryGlow=1.15f;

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
	}
	Ballast(M);
}

void FS47MidnightStoreLook::FitBodies(US47Main* M)
{
	auto* World=M ? M->Web.Get() : nullptr;
	if(!World || !World->GetWorld() || CVarCalicheLampBodies.GetValueOnGameThread()==0 || EmergencyFixtures.Num()!=FixtureCount) return;
	auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
	auto* Rod=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque"));
	if(!Cube || !Rod || !Base) return;
	auto* Paint=UMaterialInstanceDynamic::Create(Base,World);
	Paint->SetVectorParameterValue(TEXT("Color"),FLinearColor(.50f,.48f,.43f));
	Paint->SetVectorParameterValue(TEXT("Emissive"),FLinearColor::Black);
	Paint->SetScalarParameterValue(TEXT("EmissivePower"),0.f);
	auto Body=[&](UStaticMesh* Mesh,const FVector& At,const FVector& Scale)
	{
		auto* C=BatteryPart<UStaticMeshComponent>(World,S47Three::ToThree(At));
		C->SetStaticMesh(Mesh); C->SetMaterial(0,Paint); C->SetVisibility(true);
		C->SetWorldScale3D(Scale); C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->RegisterComponent();
		LampBodies.Add(C);
	};
	FCollisionQueryParams Q(SCENE_QUERY_STAT(MidnightLampCeiling),true);
	if(M->Player) Q.AddIgnoredActor(M->Player.Get());
	int32 Lifted=0, Rods=0, Bare=0;
	for(int32 I=0;I+1<EmergencyFixtures.Num();I+=2)
	{
		USceneComponent* Lens=EmergencyFixtures[I].Get();
		USceneComponent* Light=EmergencyFixtures[I+1].Get();
		if(!Lens) continue;
		FVector At=Lens->GetComponentLocation();
		FHitResult Hit;
		const bool bCeiling=World->GetWorld()->LineTraceSingleByChannel(Hit,At+FVector(0,0,2.),At+FVector(0,0,CeilingSearchCm),ECC_Visibility,Q);
		double Gap=bCeiling ? Hit.Distance+2. : -1.;
		if(bCeiling && Gap>RodMaxCm)
		{
			// Nothing within reach above it: it goes up under the ceiling with its light (the doorway lens of Tom's picture)
			const FVector Up(0,0,Gap-UnderCeilingCm);
			Lens->AddWorldOffset(Up); if(Light) Light->AddWorldOffset(Up);
			At+=Up; Gap=UnderCeilingCm; ++Lifted;
		}
		// the battery box on top of the lens, 16 x 9 x 6 cm, and a rod to the ceiling above it
		Body(Cube,At+FVector(0,0,4.2),FVector(.16,.09,.06));
		const double Top=At.Z+7.2;
		if(bCeiling && At.Z+Gap-Top>1.)
		{
			const double Len=At.Z+Gap-Top;
			Body(Rod,FVector(At.X,At.Y,Top+Len*.5),FVector(.016,.016,Len/100.));
			++Rods;
		}
		if(!bCeiling) ++Bare;
	}
	UE_LOG(LogTemp,Display,TEXT("S47 Midnight: emergency lamps fitted: %d boxes, %d rods, %d lifted under the ceiling, %d with no ceiling found"),FixtureCount/2,Rods,Lifted,Bare);
}

void FS47MidnightStoreLook::SetPower(US47Main* M,bool bPowered)
{
	if(auto* Lens=EmergencyLens.Get()) Lens->SetScalarParameterValue(TEXT("EmissivePower"),bPowered ? 0.f : BatteryGlow);
	for(const auto& Part:EmergencyFixtures)
		if(auto* Light=Cast<URectLightComponent>(Part.Get())) Light->SetVisibility(!bPowered);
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
	return EmergencyFixtures.Num()==FixtureCount &&
		!EmergencyFixtures.ContainsByPredicate([bPowered](const TWeakObjectPtr<USceneComponent>& Part)
		{
			return !Part.IsValid() || Part->IsVisible()!=(Part->IsA<UStaticMeshComponent>() || !bPowered);
		});
}

void FS47MidnightStoreLook::Stop(US47Main* M)
{
	if (IsValid(M) && M->Audio) { M->Audio->Stop(HumKey,.05f); M->Audio->Stop(CoolerKey,.05f); }
	for(const auto& Part:EmergencyFixtures) if(Part.IsValid()) Part->DestroyComponent();
	EmergencyFixtures.Reset();
	for(const auto& Part:LampBodies) if(Part.IsValid()) Part->DestroyComponent(); // PLAY-1208
	LampBodies.Reset();
	EmergencyLens.Reset();
}
