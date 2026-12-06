#include "S47MidnightPackaging.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace S47MidnightPackaging
{
	void Print(UStaticMeshComponent* Item, int32 StockLine)
	{
		// The ceramic coffee mug already carries its own print.
		if (!Item || !Item->GetStaticMesh() || StockLine < 1 || StockLine > 11) return;
		static TWeakObjectPtr<UMaterialInterface> Base;
		if (!Base.IsValid())
			Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Signal47/FX/M_CalicheShopPackages.M_CalicheShopPackages"));
		if (!Base.IsValid()) return;
		auto* Label = UMaterialInstanceDynamic::Create(Base.Get(),Item);
		const FBox Local = Item->GetStaticMesh()->GetBoundingBox();
		Label->SetVectorParameterValue(TEXT("BoundsMin"), FLinearColor(Local.Min));
		Label->SetVectorParameterValue(TEXT("BoundsSpan"), FLinearColor(Local.GetSize()));
		Label->SetScalarParameterValue(TEXT("StockLine"), StockLine);
		// Printing is on the purchased mesh. Its pivot, interaction, focus mask and journey into the bag all stay together.
		for (int32 Slot=0; Slot<Item->GetNumMaterials(); ++Slot) Item->SetMaterial(Slot,Label);
	}
#if !UE_BUILD_SHIPPING
	bool HasPrint(UStaticMeshComponent* Item, int32 StockLine)
	{
		auto* Label=Item ? Cast<UMaterialInstanceDynamic>(Item->GetMaterial(0)) : nullptr;
		return Label && Label->GetMaterial() && Label->GetMaterial()->GetFName()==TEXT("M_CalicheShopPackages")
			&& FMath::IsNearlyEqual(Label->K2_GetScalarParameterValue(TEXT("StockLine")),float(StockLine));
	}
#endif
}
