#include "S47MidnightTerminal.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/StrongObjectPtr.h"

TOptional<FS47MountedCrt> S47MidnightTerminal::Glass(UStaticMeshComponent* Model)
{
	if (!Model || !Model->GetStaticMesh()) return {};
	const int32 Slot=Model->GetMaterialIndex(TEXT("display"));
	auto* Parent=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Signal47/FX/M_CalicheTerminalLive.M_CalicheTerminalLive"));
	if(Slot==INDEX_NONE || !Parent) return {};

	// Positions on the actual 3278 display expressed in fractions of the full model's
	// bounding box, so its fitted cabinet scale, placement and rotation stay authoritative.
	const FBox Bounds=Model->GetStaticMesh()->GetBoundingBox();
	const auto At=[&](const FVector& Fraction)
	{
		return Model->GetComponentTransform().TransformPosition(Bounds.Min+Bounds.GetSize()*Fraction);
	};
	FS47MountedCrt Glass;
	Glass.Centre=At({.71704,.41779,.67237});
	const FVector Horizontal=At({.69273,.11368,.67135})-At({.69273,.72189,.67135});
	const FVector Vertical=At({.68734,.41779,.92888})-At({.69812,.41779,.41381});
	Glass.Across=Horizontal.GetSafeNormal();
	Glass.Up=Vertical.GetSafeNormal();
	Glass.Size={Horizontal.Size(),Vertical.Size()};
	auto* Live=UMaterialInstanceDynamic::Create(Parent,Model);
	if(!Live || Glass.Size.GetMin()<1.) return {};
	Live->SetVectorParameterValue(TEXT("Centre"),FLinearColor(Glass.Centre.X,Glass.Centre.Y,Glass.Centre.Z,1));
	Live->SetVectorParameterValue(TEXT("Across"),FLinearColor(Glass.Across.X,Glass.Across.Y,Glass.Across.Z,Glass.Size.X));
	Live->SetVectorParameterValue(TEXT("Up"),FLinearColor(Glass.Up.X,Glass.Up.Y,Glass.Up.Z,Glass.Size.Y));

	// Keep dynamic overrides alive while off the model. Returning to a blacked-out display
	// leaves the outage's own replacement in place.
	struct FBinding
	{
		TWeakObjectPtr<UStaticMeshComponent> Model;
		TStrongObjectPtr<UMaterialInstanceDynamic> Live;
		TStrongObjectPtr<UMaterialInterface> Prior;
		int32 Slot=INDEX_NONE;
	};
	auto Binding=MakeShared<FBinding>();
	Binding->Model=Model; Binding->Slot=Slot; Binding->Live.Reset(Live);
	if(Model->OverrideMaterials.IsValidIndex(Slot)) Binding->Prior.Reset(Model->OverrideMaterials[Slot].Get());
	Glass.SetPicture=[Binding](UTextureRenderTarget2D* Picture)
	{
		auto* Object=Binding->Model.Get();
		if(!Object) return;
		if(Picture)
		{
			Binding->Live->SetTextureParameterValue(TEXT("Picture"),Picture);
			Object->SetMaterial(Binding->Slot,Binding->Live.Get());
		}
		else if(Object->GetMaterial(Binding->Slot)==Binding->Live.Get())
			Object->SetMaterial(Binding->Slot,Binding->Prior.Get());
	};
	return Glass;
}
