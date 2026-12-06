#include "S47MidnightPackaging.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace S47MidnightPackaging
{
	namespace
	{
		const FName PrintMaterial(TEXT("M_CalicheGoods_Print"));
		const TCHAR* const Meshes[] = {
			TEXT("/Game/Free/Office/retro_office_props/StaticMeshes/retro_office_props_Cup"),
			TEXT("/Game/CalicheService/Goods/SM_CalicheGoods_ChileCrackers"),
			TEXT("/Game/CalicheService/Goods/SM_CalicheGoods_AABatteries"),
			TEXT("/Game/CalicheService/Goods/SM_CalicheGoods_RoadAtlas"),
			TEXT("/Game/CalicheService/Goods/SM_CalicheGoods_WorkGloves"),
			TEXT("/Game/CalicheService/Goods/SM_CalicheGoods_MotorOil"),
			TEXT("/Game/CalicheService/Goods/SM_CalicheGoods_Cola"),
			TEXT("/Game/CalicheService/Goods/SM_CalicheGoods_LampFuse"),
			TEXT("/Game/CalicheService/Goods/SM_CalicheGoods_Postcards"),
			TEXT("/Game/CalicheService/Goods/SM_CalicheGoods_HoseTape"),
			TEXT("/Game/CalicheService/Goods/SM_CalicheGoods_Peanuts"),
			TEXT("/Game/CalicheService/Goods/SM_CalicheGoods_FlashlightBulb"),
		};
	}

	const TCHAR* MeshPath(int32 StockLine)
	{
		return StockLine >= 0 && StockLine < UE_ARRAY_COUNT(Meshes) ? Meshes[StockLine] : nullptr;
	}

	void Print(UStaticMeshComponent* Item, int32 StockLine)
	{
		if (!Item || !Item->GetStaticMesh() || StockLine < 1 || !MeshPath(StockLine)) return;
		// Preserve each mesh's metal, paper and plastic slots. Only the printed ink varies by SKU.
		for (int32 Slot=0; Slot<Item->GetNumMaterials(); ++Slot)
		{
			auto* Material=Item->GetMaterial(Slot);
			if (!Material || Material->GetFName()!=PrintMaterial) continue;
			auto* Ink=Item->CreateDynamicMaterialInstance(Slot,Material);
			if (Ink) Ink->SetScalarParameterValue(TEXT("StockLine"),float(StockLine));
		}
	}
#if !UE_BUILD_SHIPPING
	bool HasPrint(UStaticMeshComponent* Item, int32 StockLine)
	{
		if (!Item) return false;
		for (int32 Slot=0; Slot<Item->GetNumMaterials(); ++Slot)
		{
			auto* Ink=Cast<UMaterialInstanceDynamic>(Item->GetMaterial(Slot));
			if (Ink && Ink->GetMaterial() && Ink->GetMaterial()->GetFName()==PrintMaterial)
				return FMath::IsNearlyEqual(Ink->K2_GetScalarParameterValue(TEXT("StockLine")),float(StockLine));
		}
		return false;
	}
#endif
}
