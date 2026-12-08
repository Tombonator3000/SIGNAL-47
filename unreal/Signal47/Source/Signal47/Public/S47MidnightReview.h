#pragma once

#include "CoreMinimal.h"
#include "S47MidnightRetail.h"

// An observation taken when a visitor enters. The next visitor sees subsequent shop work.
struct FS47MidnightReview
{
	int32 Shelf[FS47MidnightRetail::RowCount]{}, Reserve[FS47MidnightRetail::RowCount]{};
	bool bApronClean=false, bAisleClear=false, bCounterClear=false;
	bool bBlood=false; // S2 GORE (s47.caliche.Gore): the counter needs cleanup because of blood; only the comment changes
	bool bBinSeen=false; // BINPILE (s47.caliche.BinPile): limbs over the yard bin's rim seen on the way in (the apron needs cleanup); the comment
	FString Sign;
	int32 Units() const;
	int32 Hygiene() const;
	int32 StarsInTenths() const;
	FString Screen() const;
	FString Comment() const;
};
