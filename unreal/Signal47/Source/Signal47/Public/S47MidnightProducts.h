#pragma once

#include "CoreMinimal.h"

// These values are sent to the other county clerk. Append new IDs.
enum class ES47Product : uint8
{
	Coffee, Crackers, Batteries, RoadAtlas, WorkGloves, MotorOil, Cola, LampFuse,
	Postcards, HoseTape, Peanuts, FlashlightBulb, SparkPlug, OrangeSoda, MintGum, SunflowerSeeds,
	SaroControlFuse, SaroFilm, SaroRelay, SaroFoil,
	Count, None = 255
};

struct FS47SaleProduct
{
	const TCHAR* Name;
	int32 Cents;
	const TCHAR* Mesh;
	FVector SizeCm;
	bool bLayFlat = false;
};

struct FS47CheckoutLine
{
	ES47Product Product;
	bool bBagged = false;
};

namespace S47Products
{
	inline constexpr ES47Product CountySupplies[] = {
		ES47Product::SaroControlFuse, ES47Product::SaroFilm, ES47Product::SaroRelay, ES47Product::SaroFoil
	};
	inline constexpr ES47Product Backstock[] = {ES47Product::Cola, ES47Product::Crackers, ES47Product::Batteries};

	const FS47SaleProduct& Get(ES47Product Product);
	int32 StockRow(ES47Product Product);
	constexpr ES47Product Decode(int32 Id)
	{
		return Id >= 0 && Id < int32(ES47Product::Count) ? ES47Product(Id) : ES47Product::None;
	}
	constexpr int32 Encode(ES47Product Product)
	{
		return Product == ES47Product::None ? INDEX_NONE : int32(Product);
	}
}
