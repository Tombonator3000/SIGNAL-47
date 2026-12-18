#pragma once
#include "CoreMinimal.h"

// T16-POWER-20261124 (T16-17 point 7, Tom 22 November: «en bortføring koster tid og penger (en tapt natt, reparasjoner), ikke utstyr»).
// Freeform only. Being taken already cost the time (FS47Taken::Apply moves the clock, S47TakenWake's week lengths) and the night's pay
// (FS47FreeformSession::TakenCosts: the day's cards at half rate, the windows that went by, the array let go). What it did not cost was a
// repair: now the light leaves a bill. Close to the truck (in the cab, standing within TruckNearM of it, or the tall one driving it
// home), the truck's electrics: the battery flat and the lamps burnt in their sockets. Away from it, what they carried: the flashlight's
// cell and the recorder's heads. Nothing is lost or taken away; the gear stays theirs and works. The fee goes into the session's
// repairs (BreakGear's pot, under the approved RepairCap, so the worst week stays as ECON-TUNE21 measured it) on the next weekly sheet,
// where it has its own line (REPAIRS AFTER THE LOST HOURS); the morning note says it with the rest of the costs, and the waking toast
// says the sum. s47.taken.RepairBill: 1 (default) on, 0 as before (no bill, no line). Saved by the session as "takenRepairs" and
// "takenRepairWhat"; an older save has neither (nothing from a taking on its sheet).
namespace S47TakenBill
{
 SIGNAL47_API bool On();
 inline constexpr double TruckNearM=40;
 // The fee for the week the taking fell in (1-based; week 1 and 2 alike, since no taking comes in week 1): the truck dearer than the
 // hand gear, both rising with the weeks as the takings grow longer.
 SIGNAL47_API int32 Fee(bool bTruck,int32 Week);
 // The truck counts as in the light: driven home by it, driven at the time, or standing within TruckNearM (metres, on the ground).
 SIGNAL47_API bool TruckInLight(bool bHome,bool bDriving,bool bTruckHere,double TruckMetres);
 // The sheet's word for what was repaired ("TRUCK BATTERY AND LAMPS", "FLASHLIGHT AND RECORDER").
 SIGNAL47_API const TCHAR* SheetWhat(bool bTruck);
 // The morning note's sentence, with a leading space; empty when Fee is 0 (the week's repairs already at their cap).
 SIGNAL47_API FString NoteLine(bool bTruck,int32 Fee);
 // The waking toast's few words, with a leading space; empty for 0.
 SIGNAL47_API FString ToastLine(int32 Fee);
 // The weekly sheet's repair lines for a week with Total due, of which Taken came from a taking (What: SheetWhat's word). Old shape
 // (one field line) when Taken is 0.
 SIGNAL47_API FString SheetLines(int32 Total,int32 Taken,const FString& What);
 // PROOF-W4-20261125 (proof30 of 0.9.208, week 4: two takings put $12 on the sheet on top of the full $70 upkeep, and the hours they
 // took cost about $21 of the desk's pay; the week closed at -$2, under the $0-150 band of 9 November and ECON-TUNE21). s47.taken.RepairWaive
 // (1; 0 = as before): when what the week's nights paid (WeekPay) does not cover the week's charges (Charges, before anything carried),
 // Dr. Ward signs off the repairs after the lost hours (Taken, the taking's part of the repairs): the whole of it, on its own line. The
 // field's repairs, the upkeep and the rest of the sheet stay; ECON-TUNE21's values are not touched. Waived returns what is signed off.
 SIGNAL47_API bool WaiveOn();
 SIGNAL47_API int32 Waived(bool bOn,int32 Taken,int32 WeekPay,int32 Charges);
 SIGNAL47_API FString WaivedLine(int32 Amount);
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
