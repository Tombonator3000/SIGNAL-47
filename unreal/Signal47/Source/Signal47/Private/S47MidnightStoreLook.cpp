#include "S47MidnightStoreLook.h"

#include "Components/RectLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "S47Audio.h"
#include "S47Main.h"
#include "S47Props.h"
#include "S47Three.h"
#include "S47Web.h"

namespace
{
	const FVector Till(7981.11,6.55,2070.31);
	const FVector Bag(7980.70,6.49,2069.88);
	const FVector Tube(7980.93,8.42,2070.16);
	const TCHAR* HumKey=TEXT("midnight:till-ballast");

	URectLightComponent* Practical(AS47Web* World,const FVector& Source,const FVector& Target,
		const FLinearColor& Colour,float Lumens,float Reach,float Width,float Height)
	{
		auto* Light=NewObject<URectLightComponent>(World);
		World->AddInstanceComponent(Light);
		Light->SetupAttachment(World->GetRootComponent());
		Light->SetMobility(EComponentMobility::Movable);
		Light->SetIntensityUnits(ELightUnits::Lumens);
		Light->SetIntensity(Lumens);
		Light->SetLightColor(Colour);
		Light->SetAttenuationRadius(Reach);
		Light->SetSourceWidth(Width);
		Light->SetSourceHeight(Height);
		Light->SetBarnDoorAngle(70.f);
		Light->SetCastShadows(true);
		Light->SetVolumetricScatteringIntensity(.12f);
		Light->SetWorldLocationAndRotation(S47Three::ToUE(Source),S47Three::DirToUE(Target-Source).Rotation());
		Light->RegisterComponent();
		return Light;
	}
	void Ballast(US47Main* M)
	{
		if (!M->Audio) return;
		const FString Sound=M->Audio->Recorded(TEXT("hum"));
		if (!Sound.IsEmpty()) M->Audio->LoopSfx(HumKey,Sound,FS47Sound{.Gain=.095f,.At=Tube,.Lp=1150.f});
	}
}

void FS47MidnightStoreLook::Start(US47Main* M)
{
	auto* World=M->Web.Get();
	if (!World) return;
	if(auto* Building=AS47Props::PlacedMesh(TEXT("gasStation")))
	{
		const int32 Slot=Building->GetMaterialIndex(TEXT("M_WoodPanel"));
		auto* Paint=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Signal47/FX/M_CalicheShopWalls.M_CalicheShopWalls"));
		if(Paint && Slot!=INDEX_NONE)
		{
			PanelSlot=Slot; PanelMesh=Building; AppliedPaint=Paint;
			if(Building->OverrideMaterials.IsValidIndex(Slot)) PriorWallOverride.Reset(Building->OverrideMaterials[Slot].Get());
			Building->SetMaterial(Slot,Paint);
		}
	}
	if (auto* Housing=AS47Props::PlacedMesh(TEXT("gasInsideTubes")))
	{
		TArray<USceneComponent*> Parts;
		Housing->GetChildrenComponents(true,Parts);
		for (auto* Part:Parts)
		{
			auto* Light=Cast<URectLightComponent>(Part);
			if (!Light || Light->GetForwardVector().Z>-.70) continue;
			const FVector At=S47Three::ToThree(Light->GetComponentLocation());
			if (At.X<7973.2 || At.X>7982.80 || At.Z<2066.2 || At.Z>2077.78) continue;
			Tubes.Add({Light,Light->LightColor});
			// Cool green phosphor in the grocery aisles; the existing amber forecourt and cooler keep their lamps.
			const FLinearColor Phosphor=At.Z>2073.3 ? FLinearColor(.72f,.95f,.70f) : FLinearColor(.83f,1.f,.74f);
			Light->SetLightColor(Phosphor);
		}
	}
	// The cashier works under one strip mounted above the register. Aim it at the belt and keep the existing ceiling tubes as the driver's key light.
	CounterLight=Practical(World,Tube,FVector(7980.60,6.49,2070.41),FLinearColor(.91f,1.f,.84f),26.f,240.f,92.f,10.f);
	// Battery lamp just above the street entrance, aimed along the way to the service shutter.
	DoorLight=Practical(World,FVector(7982.56,7.66,2067.38),FVector(7980.55,5.87,2068.62),FLinearColor(1.f,.33f,.08f),95.f,355.f,19.f,8.f);
	DoorLight->SetVisibility(false);
	Ballast(M);
}

void FS47MidnightStoreLook::SetPower(US47Main* M,bool bPowered)
{
	if (CounterLight.IsValid()) CounterLight->SetVisibility(bPowered);
	if (DoorLight.IsValid()) DoorLight->SetVisibility(!bPowered);
	if (!M->Audio) return;
	M->Audio->Stop(HumKey,.08f);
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
}

bool FS47MidnightStoreLook::PowerMatches(bool bPowered) const
{
	return Tubes.Num()>=3 && CounterLight.IsValid() && DoorLight.IsValid()
		&& CounterLight->IsVisible()==bPowered && DoorLight->IsVisible()!=bPowered;
}

void FS47MidnightStoreLook::Stop(US47Main* M)
{
	if (IsValid(M) && M->Audio) M->Audio->Stop(HumKey,.05f);
	for (const FTube& TubeLight:Tubes)
		if (TubeLight.Light.IsValid()) TubeLight.Light->SetLightFColor(TubeLight.Original);
	Tubes.Reset();
	if(PanelMesh.IsValid() && PanelSlot!=INDEX_NONE && PanelMesh->GetMaterial(PanelSlot)==AppliedPaint.Get())
		PanelMesh->SetMaterial(PanelSlot,PriorWallOverride.Get());
	PanelMesh.Reset(); AppliedPaint.Reset(); PriorWallOverride.Reset(); PanelSlot=INDEX_NONE;
	if (CounterLight.IsValid()) CounterLight->DestroyComponent();
	if (DoorLight.IsValid()) DoorLight->DestroyComponent();
}
