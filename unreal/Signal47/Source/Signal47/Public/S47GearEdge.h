#pragma once
#include "CoreMinimal.h"
class FS47FreeformSession;
struct FS47KitOffer;

// GEAR-EDGE-20261124 (Tom, 24 November: "gear must give advantages / make the job easier: each thing makes it some percent easier for the
// player. Walkie and flickering gear are the baseline help."). One table (Table below, S47GearEdge.cpp) says, for every piece of gear
// and truck upgrade there is to buy or build, what it eases, by how many percent, and the words the stores list and the "bought" line
// say of it. Each acts on a number the game already has; nothing hurts or repels anything; the walkie's hiss and the gear's flicker
// stay free for everyone and are not in it.
//
//   s47.gear.Edge          1 the table's percents act and are said; 0 exactly as before (no percent, the old words).
//   s47.loop.ParcelToDepot 1 a mail parcel the carrier brings is left at GARAGE RECEIVING and unpacked into SARO's stock (gear signed
//                          for) instead of on the mailbox; letters still come to the box. 0 as before.
//   s47.loop.KitFromWeek2  1 the second field logger (OPS), the trail camera and its film, plaster, sample jars and flagging (the Feed &
//                          Seed) are not sold before day 8, so week 1 has a short list; what a save already holds stays. 0 as before.
//
// Percents stack by addition and are capped (FlatCeiling, HandsCeiling). Where a row's bNew is false the advantage is the item's own
// effect as it already was; the row says its size so Tom can see it beside the rest, and changes nothing.
namespace S47GearEdge
{
 struct FEdge
 {
  const TCHAR* Id;      // the FS47Openings offer's id
  const TCHAR* Eases;   // what it makes easier, for the table
  int32 Percent;        // how much (0: a capability, no percent)
  bool bNew;            // true: GEAR-EDGE adds it (behind s47.gear.Edge); false: the item's own effect as it was
  const TCHAR* Says;    // the stores list's and the bought line's sentence; %s is the percent in words ("a fifth"); null: its own words say it
 };
 SIGNAL47_API const TArray<FEdge>& Table();
 SIGNAL47_API const FEdge* Of(const FString& Id);
 SIGNAL47_API bool On();
 SIGNAL47_API bool ParcelToDepot();
 SIGNAL47_API bool KitFromWeek2();
 // The row's fraction (Percent/100) while s47.gear.Edge is on and the row is new; else 0. The caller knows the gear is there.
 SIGNAL47_API double Frac(const TCHAR* Id);
 // The same only while F holds it (F may be null: 0).
 SIGNAL47_API double Held(const FS47FreeformSession* F,const TCHAR* Id);
 // Stacked cuts are capped: a flat tire's chance (tires, driving lamps, light bar) and the hands' work (rack, work lights).
 inline constexpr double FlatCeiling=.4,HandsCeiling=.3;
 SIGNAL47_API double Capped(double Sum,double Ceiling);
 // The hours the lamps and the work lights count as dark (as S47EconFollow's): 18:00 to 06:00.
 SIGNAL47_API bool Dark(double Clock);
 // What a flat tire's chance is multiplied by, and the dig's and the wheel's minutes (1: as before).
 SIGNAL47_API double FlatK(const FS47FreeformSession* F);
 SIGNAL47_API double HandsK(const FS47FreeformSession* F);
 // "a fifth", "a quarter", "half": a percent as 1986 plain words.
 SIGNAL47_API FString Fraction(int32 Percent);
 // The row's sentence with its number (empty when the switch is off or the row has none).
 SIGNAL47_API FString Words(const FString& Id);
 // What the stores list, the catalog and the bought line say of an offer: FS47Openings::WhatOf, then Words.
 SIGNAL47_API FString ShopWords(const FS47KitOffer& O);
 // The magnetometer's circle: Scale times as big about the target (ToX, ToZ), so a target inside stays inside.
 SIGNAL47_API void ShrinkRing(double ToX,double ToZ,double& X,double& Z,double& R,double Scale);
 // "north-east": which way To lies from From (three-space, x east, z south), for the counter's climb.
 SIGNAL47_API FString WayWord(const FVector& From,const FVector& To);
 // KitFromWeek2: the day they open, and whether Id waits for it on Day.
 inline constexpr int32 Week2Day=8;
 SIGNAL47_API bool HeldToWeek2(const FString& Id);
 SIGNAL47_API bool HeldBack(const FString& Id,int32 Day);
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
