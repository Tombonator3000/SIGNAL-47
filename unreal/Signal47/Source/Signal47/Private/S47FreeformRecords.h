#pragma once
#include "CoreMinimal.h"

// OPS-RECORDS-20261115 (Tom 15 November, d74: «OPS findings må redesignes så den utnytter plassen bedre»): what the OPS / RECORDS list
// reads out of a retained record for its columns, from what is kept already (the record's own words, its key, its day). Pure: no
// world, no session, no Slate. Nothing here is saved, and nothing says what a record means: the evidence line says what kind of
// record it is and what it can be set beside, never what it shows.
namespace S47Records
{
 // "09:47": the first clock in the record's words; empty for none.
 FString TimeOf(const FString& Text);
 // The record's first sentence (the first line, when that is only a heading in capitals), its leading "At 09:47" left to TIME.
 FString TitleOf(const FString& Text);
 // "the windmill on the Baca lease" -> "WINDMILL", "STATION 01" -> "STATION 01".
 FString ShortPlace(const FString& Title);
 struct FPlaceName { FString Id,Title; };
 // Where the record says it was: the longest place title in its words, else a place's short name, else a word of the land or the
 // station (OutId empty then). False when it names nowhere.
 bool PlaceOf(const FString& Key,const FString& Text,const TArray<FPlaceName>& Places,FString& OutId,FString& OutTitle,FString& OutShort);
 // The kind of record ("SIGHTING", "INSTRUMENT RECORD", ...) and, in OutUse, what it can be set beside.
 FString EvidenceOf(const FString& Key,const FString& Text,FString& OutUse);
 // A night's order: 08:00 first, 07:59 the next morning last; -1 for no time.
 int32 NightMinutes(const FString& Time);
 bool SelfTest(TArray<FString>& Lines);
}
