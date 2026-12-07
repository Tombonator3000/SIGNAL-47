#include "S47MidnightProducts.h"

namespace S47Products
{
	namespace
	{
#define CALICHE_MESH(Name) TEXT("/Game/CalicheService/Goods/SM_CalicheGoods_" Name)
		const FS47SaleProduct Products[] = {
			{TEXT("Coffee"), 55, TEXT("/Game/Free/Office/retro_office_props/StaticMeshes/retro_office_props_Cup"), {9,10,12}},
			{TEXT("Chile crackers"), 79, CALICHE_MESH("ChileCrackers"), {11,6,15}},
			{TEXT("AA batteries"), 235, CALICHE_MESH("AABatteries"), {9,3,8}, true},
			{TEXT("Road atlas"), 325, CALICHE_MESH("RoadAtlas"), {23,17,1.5}},
			{TEXT("Work gloves"), 495, CALICHE_MESH("WorkGloves"), {15,12,2.8}},
			{TEXT("Motor oil"), 149, CALICHE_MESH("MotorOil"), {11,11,17}},
			{TEXT("Cola"), 65, CALICHE_MESH("Cola"), {7,7,12}},
			{TEXT("Lamp fuse"), 125, CALICHE_MESH("LampFuse"), {9,5,3.5}},
			{TEXT("Postcards"), 80, CALICHE_MESH("Postcards"), {15,10,1.5}},
			{TEXT("Cooling hose tape"), 175, CALICHE_MESH("HoseTape"), {11,11,3.5}},
			{TEXT("Peanuts"), 49, CALICHE_MESH("Peanuts"), {9,4,13}},
			{TEXT("Flashlight bulb"), 110, CALICHE_MESH("FlashlightBulb"), {7,6,6.5}},
			{TEXT("Spark plug"), 129, CALICHE_MESH("SparkPlug"), {9.8,3.8,2.05}},
			{TEXT("Orange soda"), 65, CALICHE_MESH("OrangeSoda"), {7,7,12}},
			{TEXT("Mint gum"), 35, CALICHE_MESH("MintGum"), {7.9,2.83,1.3}},
			{TEXT("Sunflower seeds"), 59, CALICHE_MESH("SunflowerSeeds"), {10,4,13}},
			{TEXT("SARO control fuse"), 500, CALICHE_MESH("SaroControlFuse"), {9.4,4.3,1.9}},
			{TEXT("35 mm film"), 1000, CALICHE_MESH("SaroFilm"), {4.2,4.1,6.1}},
			{TEXT("SARO cabinet relay"), 2500, CALICHE_MESH("SaroRelay"), {7.5,5.4,4.3}},
			{TEXT("Aluminium foil roll"), 300, CALICHE_MESH("SaroFoil"), {18,4,4.2}},
		};
#undef CALICHE_MESH
		static_assert(UE_ARRAY_COUNT(Products) == int32(ES47Product::Count));
	}
	const FS47SaleProduct& Get(ES47Product Product)
	{
		check(int32(Product) < UE_ARRAY_COUNT(Products));
		return Products[int32(Product)];
	}
	int32 StockRow(ES47Product Product)
	{
		return MakeArrayView(Backstock).Find(Product);
	}
}
