#pragma once
#include "CoreMinimal.h"

// LOOP-LEDGER-20261120 (Tom: carte blanche on the gameplay loops, «vær urimelig ambisiøs»; package Loop B: the player sees what things
// cost and what they earned). Nothing new to do: the existing costs and pays are said where they happen, and two existing choices are
// made real. Not the Caliche Ledger, the town's paper (S47Ledger). The console variable s47.loop.Ledger (1, the default; 0: as before) switches all of it:
//  1. the darkroom: the counter's note says what the weekly sheet charges ($2 of chemicals a print, at most $10 a week; the town lab's
//     $3 a roll is all a town roll costs), and the wet bench says "-$2 chemicals" as a print is collected;
//  2. the truck: getting out at SARO says the trip's kilometres and what they put on the weekly sheet; the morning sheet says the week's;
//  3. one registered field photograph (or field record) gives ONE stamped pay slip, a line for each part of the pay, not two or three
//     toasts (FS47FreeformSession::OpenSlip, SlipNote, CloseSlip);
//  4. the pulsar card and the night card no longer ask for RETAIN TAKE on a routine take (RETAIN refuses one): only if extra ticks show;
//  5. the night card's choice, said on the card and the OPS buttons: Virgo A pays $2 more, the night's odd take lands on it more often
//     (from day VirgoFrom; before day 15 the night card never had it), and it is longer at the screen (more fatigue); hydrogen drift
//     is the plain rate. The night's one odd take is moved, never added: what is out there tonight decides as before;
//  6. a careful take (a sky fix by hand, marks tight round the ticks) that gets no bearing that night still prints HAND FIX / MARKS TIGHT
//     on its packet, stamped, and pencils a ring round the nearest place the player has found (the bearings' own ladder, SpreadFor);
//  7. the attention warnings are louder (a burst of static, the lamp flickers, the notebook pencils "they looked back"), and from
//     HotAt a photograph taken pays HotFramePay more at OPS as a hot frame, outside the allowance, so the risk is taken knowingly.
namespace S47LoopLedger
{
 bool On();
 constexpr int32 VirgoPay=2;          // the Virgo A card's extra, in its bonus (JobBonus)
 constexpr double VirgoDeskHours=.75; // its extra screen hours (FS47Fatigue::Desk) as it is registered
 constexpr int32 VirgoFrom=5;         // from this day the night's odd take may land on a Virgo A card (the first four nights keep their pulsar)
 constexpr int32 HotFramePay=5;       // a hot frame's extra at OPS, outside the field allowance
 constexpr double HotAt=18;           // FS47Attention::WarnAt: the first warning and the hot frame from the same number
 // ---- pure: the words and the numbers ----
 FString DarkroomCounterNote();
 FString ChemicalsLine(int32 PrintsThisWeek);
 // What a trip of TripKm put on the sheet, the week's driving WeekKm with it (WearFor is by the week, a step each 2 km).
 int32 TripWear(double WeekKm,double TripKm);
 FString TripLine(double TripKm,double WeekKm);
 FString WearSoFarLine(double WeekKm);
 FString KmWords(double Km); // whole kilometres, never printing 47
 FString SlipText(const FString& Title,const TArray<FString>& Parts,int32 Paid,int32 Held,const FString& Tail,const TCHAR* Where=TEXT("OPS")); // Where: the desk that stamped it (OPS, or DARKROOM for s47.loop.Desk's bench)
 FString PulsarControl();
 FString ReferenceControl();
 FString NightCardLine(int32 Source,int32 Day); // the night card's choice, on the card (2 hydrogen drift, 3 Virgo A)
 FString NightCardButton(bool bVirgo);
 int32 VirgoPayFor(int32 Slot,int32 Source,int32 CaseTest);
 double VirgoHoursFor(int32 Slot,int32 Source,int32 CaseTest);
 // The day's carrier of the night's odd take (FS47FreeformSession::OddCarrier: 1 the pulsar, 2 the night card) with a Virgo A card that
 // day: the night card on Base 2, else on half the days by the seed (the same every time).
 int32 VirgoCarrier(int32 Seed,int32 Day,int32 Base);
 FString CareSection(bool bHandFix,bool bTight,const FString& PlaceTitle);
 FString CareToast(bool bHandFix,bool bTight,const FString& PlaceTitle);
 FString CareRow(const FString& Where);
 FString LookedBackLine();
 FString LookedBackToast();
 // LOOP-ATTN-20261124 (s47.loop.LookedBackOnce, 1 by default; proof30 of 0.9.193: the full line came as new on ten nights, its key was
 // the night's). The full notebook line once a game, from night 2 (FS47Attention keeps that it was said, "lookedBack" in its save; an
 // older save that has any "attention-looked-back-<night>" record has said it). On a later night's warning the burst and the flicker
 // as before, and at most one short line a week, rising with the week (LookedBackShort). 0: the full line on every warning night.
 bool LookedBackOnce();
 enum class ELookedBack : uint8 { None, Full, Short };
 // What tonight's warning says (pure): bFullSaid, the full line said already; SaidWeek, the week either line was last said (0: none).
 ELookedBack LookedBackSay(bool bOnce,int32 Night,bool bFullSaid,int32 SaidWeek);
 FString LookedBackShort(int32 Week); // weeks 2 to 4; "" for any other
 FString LookedBackShortToast(int32 Week);
 // The night of an older save's per-night record ("attention-looked-back-<night>"); 0 for any other id.
 int32 LookedBackOldNight(const FString& Id);
 inline const TCHAR* LookedBackKey(){return TEXT("attention-looked-back");}
 bool HotFrame(double Attention);
 FString HotShutterTail();
 bool SelfTest(TArray<FString>& Lines);
}
