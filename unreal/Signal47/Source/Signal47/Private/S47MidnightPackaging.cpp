#include "S47MidnightPackaging.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace S47MidnightPackaging
{
	namespace
	{
		const FName PrintMaterial(TEXT("M_CalicheGoods_Print"));
	}

	void Print(UStaticMeshComponent* Item, ES47Product Product)
	{
		if (!Item || !Item->GetStaticMesh() || Product == ES47Product::Coffee) return;
		// Preserve each mesh's metal, paper and plastic slots. Only the printed ink varies by SKU.
		for (int32 Slot=0; Slot<Item->GetNumMaterials(); ++Slot)
		{
			auto* Material=Item->GetMaterial(Slot);
			if (!Material || Material->GetFName()!=PrintMaterial) continue;
			auto* Ink=Item->CreateDynamicMaterialInstance(Slot,Material);
			if (Ink) Ink->SetScalarParameterValue(TEXT("StockLine"),float(Product));
		}
	}
#if !UE_BUILD_SHIPPING
	bool HasPrint(UStaticMeshComponent* Item, ES47Product Product)
	{
		if (!Item) return false;
		for (int32 Slot=0; Slot<Item->GetNumMaterials(); ++Slot)
		{
			auto* Ink=Cast<UMaterialInstanceDynamic>(Item->GetMaterial(Slot));
			if (Ink && Ink->GetMaterial() && Ink->GetMaterial()->GetFName()==PrintMaterial)
				return FMath::IsNearlyEqual(Ink->K2_GetScalarParameterValue(TEXT("StockLine")),float(Product));
		}
		return false;
	}
#endif
}
