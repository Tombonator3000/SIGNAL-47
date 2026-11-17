#pragma once
#include "CoreMinimal.h"
#include "S47FieldSamples.h"
#include "S47PlasterCast.h"

// INVENTORY-VIEW-20261114 (Tom: «forbedre inventory-systemet», trinn 4 i KRITIKK_20261114.md; «Inventaret – slik det er kodet»).
// What the player owns, said where it is: ON ME, FIELD CASE, IN THE TRUCK, AT SARO. Pure: no world, no session, nothing saved. The
// owners keep their own lists as before (FS47FreeformWorld's stock, FS47FieldSamples, FS47PlasterCasts, FS47Outfit/FS47Openings'
// kit, FS47LeftGear, the tape, the camera's roll, the pocket); the notebook's kit page (US47Flow::KitItems) reads them into an
// FInput and Gather sorts them into the groups. An empty group is left out, and nothing is counted that is not there.
namespace S47Holdings
{
 enum class EWhere : int32 { OnMe=0, FieldCase, Truck, Saro, Count, None=-1 };
 SIGNAL47_API const TCHAR* Heading(EWhere Where); // "ON ME", "FIELD CASE", "IN THE TRUCK", "AT SARO"
 // Where a thing is kept, by its id: a stock id of FS47FreeformWorld ("fuse", "jar", "spare"), "kit:<id>" for an FS47Openings
 // offer the session has ("kit:truck_tires"), or one of the kit page's own ("camera", "flashlight", "walkie", "geiger", "stones",
 // "jars", "casts"...). Things not yet in the game have their place too ("cigarettes", "lighter", "thermos"). None: not known.
 SIGNAL47_API EWhere Where(const FString& ItemId);
 SIGNAL47_API int32 Order(const FString& ItemId); // its place in the group (the table's order); unknown ones last
 SIGNAL47_API FString Title(const FString& ItemId); // the kit page's name for it ("Control fuses"); empty when not known
 SIGNAL47_API const TArray<FString>& Ids();       // every id the table knows, in order
 // The short words for what is in a jar ("ring soil", "sleeve swab").
 SIGNAL47_API FString JarWhat(S47Samples::EKind Kind,S47Samples::ETrace Trace);

 // A line on the page. Id: as Where knows it; Name, Line: the name and its short state; Note: what it is and does; bNow: usable
 // now (marked on the page); At: where it is when the thing itself says so (the recorder left on the desk, the parcel in the rack),
 // otherwise Where(Id).
 struct FLine{FString Id,Name,Line,Note;bool bNow=false;EWhere At=EWhere::None;};
 struct FGroup{EWhere Where=EWhere::None;TArray<FLine> Lines;};
 struct FJar{int32 N=0;S47Samples::EKind Kind=S47Samples::EKind::None;S47Samples::ETrace Trace=S47Samples::ETrace::Ordinary;FString Place;int32 Night=0;bool bIn=false,bRead=false;};
 struct FCast{int32 N=0;S47Cast::EShape Shape=S47Cast::EShape::None;S47Cast::EStage Stage=S47Cast::EStage::Setting;FString Place;int32 Night=0;double MinutesLeft=0;};
 struct FInput
 {
  bool bOut=false;            // out on the land (not on SARO's grounds): the field case's things are usable now, the bench's not
  TArray<FLine> Things;       // what the caller has its own line for (the camera, the lamp, the truck keys, the budget...)
  TMap<FString,int32> Stock;  // the station's stock by id (FS47FreeformWorld::InventoryCount)
  TArray<FJar> Jars;          // the sample case's jars (FS47FieldSamples::All)
  int32 CaseSlots=S47Samples::Jars;
  TArray<FCast> Casts;        // FS47PlasterCasts::All
  int32 CastRoom=S47Cast::Carry; // how many more casts the field case takes
  TArray<FString> Left;       // what lies where the player was taken (FS47LeftGear: "the field radio (the dry wash)")
  bool bLampLow=false;        // the lamp carried and low: the dry cells are usable now
  bool bTankLow=false;        // the truck's tank low: the fuel cans are usable now
  TArray<FString> Wanted;     // stock ids a repair under way or the kit's state wants (the next branch's relay, the feeder's fuse,
                              // fuel for a low tank): said under AT SARO even when there are none («Compatible relays: none»)
                              // DISCOVER-20261114: "plaster" here (Freeform's stock live) says under FIELD CASE where it is sold (NoPlasterLine)
 };
 SIGNAL47_API FString NoPlasterLine();
 // PLAYTEST-D74-20261115 (Tom: «Hvor er logger?»): the field logger's first issue, said on the NOW page and the kit page once it is
 // authorized: «Field logger: first issue at PARTS STORAGE, east wing», and what follows (no word of what it will find).
 SIGNAL47_API FString LoggerIssueLine();
 SIGNAL47_API FString LoggerIssueWhy();
 // The kit page's short state: where it is, by its issue, checkout and field post.
 SIGNAL47_API FString LoggerState(bool bIssued,bool bCheckedOut,bool bAtPost); // «No plaster (Caliche Feed & Hardware, 7 AM to 6 PM)»
 SIGNAL47_API TArray<FGroup> Gather(const FInput& In);
 // The jar line, «6 jars: 2 full (ring soil, the windmill, night 4; hair, the dry wash, night 5), 4 empty»; empty when no jar.
 SIGNAL47_API FString JarsLine(const TArray<FJar>& Carried,int32 Empty);
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
