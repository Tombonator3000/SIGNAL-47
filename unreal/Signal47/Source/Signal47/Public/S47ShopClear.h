#pragma once
#include "CoreMinimal.h"

class FS47FreeformSession;

// SHOP-CLEAR-20261125 (Tom, playing 0.9.208 on 25 November: "the shopping system is far too messy. It must be simpler to see and
// understand, and you must actually see how much money you have. Money must also be easy to check in TAB.")
//
//   s47.ui.ShopClear 1 (default) CALICHE / SHOP COUNTER as a plain price list (FS47FreeformWorld::OpenShopClear, S47ShopClear.cpp):
//                      CASH $N (and OWED $N while a requisition stands) at the right of the heading, outside the scrolling list and
//                      live; one-line notices at the top only when they matter (counter closed, a parcel out, hands full, the parcel on
//                      the counter, tank empty, feeder fault), each said once; each corner a compact table, item | price | tag, the
//                      tag saying in a word or two where it goes (TO POUCH, TO PARCEL, IN HAND) or why not now ("need $1 more",
//                      "parcel out", "closed", "rack full", "stock full"); what is owned in one dim line per corner ("You have: ...");
//                      one short line per corner; the item's words, the corner's long notes and the attendant's quotes in one line at
//                      the panel's foot for the selected or hovered row. The row pressed keeps the keys after the list is rebuilt.
//                      Prices, what is sold, when and how (Purchase, BuyToPouch, BuyKitAtCounter, the requisitions) are not changed.
//                    0 the old panel exactly.
//   s47.ui.TabCash 1 (default) the notebook (TAB) carries CASH $N (OWED $N) across its top, and the week so far: what the nights paid
//                      (their morning sheets) and the station upkeep the next weekly sheet asks for, with its day. 0 as before.
//
// Nothing is saved by it; every save loads as before.
namespace S47ShopClear
{
 SIGNAL47_API bool On();
 SIGNAL47_API bool TabCash();

 // why a row cannot be had now, in Purchase's own order
 enum class EBlock : uint8 { None, Closed, Hands, ParcelOut, StockFull, RackFull, Short, Waits, UsedToday, Owed, Issued, Shelf };
 // The row's tag and its tone (1 green, -1 orange, 0 dim). Ready: the word for a row that can be had ("TO POUCH", "TO PARCEL",
 // "IN HAND", "ON CREDIT", "COLLECT"). Short: dollars missing (EBlock::Short). Waits: what it wants first (EBlock::Waits).
 SIGNAL47_API FString Tag(EBlock Block, const FString& Ready, int32 Short, const FString& Waits, int32& OutTone);
 // "photographic film / 36 exposures": the name ("photographic film") and the rest ("36 exposures"; empty without " / ")
 SIGNAL47_API FString NamePart(const FString& Title);
 SIGNAL47_API FString RestPart(const FString& Title);
 SIGNAL47_API FString CashText(int32 Cash); // "CASH $3"
 SIGNAL47_API FString OwedText(int32 Owed); // "OWED $10"; empty at 0
 // TAB: the week so far, once as the notebook opens ("WEEK 1 / NIGHTS PAID $40 / UPKEEP $25 ON DAY 8"); empty with TabCash off
 SIGNAL47_API FString WeekText(const FS47FreeformSession& S);
 // a short line on what a counter supply is for; empty when its name says it all
 SIGNAL47_API FString SupplyWords(const FString& Id);
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
