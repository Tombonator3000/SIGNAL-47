#pragma once
#include "CoreMinimal.h"

// LOOP-WEEK1-20261120 (Tom 20 November: «be unreasonably ambitious» with the gameplay loops; the package «Loop C, choices that
// matter in week 1»). Three things woven from what the game has, each said where the player looks, behind one switch
// (s47.loop.Week1, 1 by default; 0 plays as before):
//  1. The big night's outcome (S47BigNight.cpp). At the receiver, START RECORDING while the array stands on it by itself keeps a take
//     of it: an array take on the reel, field money for it, and a bearing slip at the narrowest give or take (FS47Places::BigTakeFix).
//     Outside, the camera's frame of it while it stands is a claim like any strange thing (strange.bigglow.n<night>, the Director's
//     PhotoClaims, paid at OPS). Neither: only the record of what was seen or felt, as before. The morning sheet says which it was
//     and what the other would have given.
//  2. Money inside week 1 (S47Openings.cpp, S47FreeformRewards.cpp): the truck's driving lamps and the better field recorder open on
//     day 4 (their field gates as before), and a mid-week sheet at 08:00 on day 5 shows the running costs, the earnings so far and
//     what the day-8 sheet will leave; a red ACCOUNT LOW stamp when that is below nothing. No price, pay or tariff changes.
//  3. (a comment) the field allowance is $60, not $35 (S47FieldPay.h).
namespace S47LoopWeek1
{
 SIGNAL47_API bool On();
 // The big night's outcome, as the morning sheet has it: the take kept at the receiver, a frame of it on the roll, seen with the
 // player's own eyes, slept through. Pure.
 SIGNAL47_API FString BigSheetText(bool bTake,bool bPhoto,bool bSeen,bool bSlept);
 // The prompt as the array turns (at SARO, or out on the land). Pure.
 SIGNAL47_API FString BigPrompt(bool bAtSaro);
 // What the receiver's take pays (field money, under the week's allowance, once a night of it).
 constexpr int32 BigTakePay=12;
 // The two openings brought forward, and the day they open (their week stays 2 in the catalog's own model).
 constexpr int32 EarlyKitDay=4;
 SIGNAL47_API bool EarlyKit(const FString& Id);
 // The mid-week sheet's day.
 constexpr int32 MidWeekDay=5;
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
