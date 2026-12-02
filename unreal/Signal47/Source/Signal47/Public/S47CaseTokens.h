#pragma once
#include "CoreMinimal.h"
class FS47FreeformSession;

// CASE-TOKENS-20261202 (TODO PLAN-CHECK-4, HELHETLIG_LOKKE_2026-11-09 punkt 7: "Adgangene får noe som leser dem"). A concluded case
// grants an access token (FS47FreeformCases::FCaseDef::Access); until now only access.fieldlogger and access.lostHours were read.
// Four more now open something the game already has, each told on the case's telex and shown on the survey sheet until used:
//
//   access.nightwatch   DISAGREEING RECORDS    the deputy at the Caliche substation shows the county's night log, one night and the
//                                              hours on it (a new topic in his Freeform talk); a place called in goes on the map.
//   access.visitors     VISITORS AROUND THE BASE  Eloy Baca has seen something on SARO's road and tells it once (his visit's tale),
//                                              as it was (the case's hidden cause).
//   access.sameminute   THE SAME MINUTE        the co-op's line recorder on pole 31-B at the remote feeder can be read there once a
//                                              day: what the line felt last night, and when.
//   access.rakedGround  THE RAKED GROUND       the range's recovery team after a big night comes a day later (FS47Visitors), so the
//                                              ground stays as the night left it one day more; the place is on the map meanwhile.
//
// access.emptyPost and access.printedMinute: the plan names no consequence (Tom's to decide); they stay unread.
// An assessment's token (a mystery line) acts once its reply is in, since the reply is what tells of it. Nothing new is saved: the
// tokens, the replies, the findings, Baca's told tales and the military's start are saved already.
//
//   s47.case.Tokens  1 as above; 0 exactly as before (no telex line, no topic, no recorder, no held day, no marks). Read live.
namespace S47CaseTokens
{
 inline const TCHAR* const NightWatch=TEXT("access.nightwatch");
 inline const TCHAR* const Visitors=TEXT("access.visitors");
 inline const TCHAR* const SameMinute=TEXT("access.sameminute");
 inline const TCHAR* const RakedGround=TEXT("access.rakedGround");
 inline const TCHAR* const BacaWitnessKey=TEXT("witness:visitors"); // FS47Visitors::BacaTold; its finding is "baca_witness_visitors"
 SIGNAL47_API bool On();
 // Pure: the case line whose conclusion grants Access (-1: none).
 SIGNAL47_API int32 LineOf(const FString& Access);
 // Pure: whether a token acts, from the switch, the token held, and for an assessment whether its reply has come.
 SIGNAL47_API bool LiveFor(bool bOn,bool bHeld,bool bMystery,bool bReplied);
 SIGNAL47_API bool Live(const FS47FreeformSession& F,const FString& Access);
 // Pure: the paragraph the case's telex (records reply or assessment reply) adds, and the toast's sentence; empty for a token
 // with no consequence.
 SIGNAL47_API FString TelexLine(const FString& Access);
 SIGNAL47_API FString ToastLine(const FString& Access);
 // Pure: a clock as the county writes it, minutes down to fives ("01:40"); never the canon number.
 SIGNAL47_API FString ClockWords(double Clock);
 struct FLogEntry{double Clock=0;FString Kind,Title;bool bPatrol=false;};
 // Pure: the night log's lines for one night, in clock order (past midnight after the evening).
 SIGNAL47_API TArray<FString> NightLogLines(TArray<FLogEntry> Entries,bool bLastNight);
 // Pure: what Eloy Baca saw on SARO's road, by the visitors' case's hidden cause (0 wind, 1 people, 2 not accounted for).
 SIGNAL47_API FString BacaWitness(int32 Truth);
 // Pure: pole 31-B's recorder for last night: a dip at the feeder itself (bFeeder), a flutter from a night's event elsewhere, or steady.
 SIGNAL47_API FString PoleReading(bool bAny,bool bFeeder,double Clock);
 // Pure: the military's held start (a day after first light), and whether a visit's start is a held one.
 SIGNAL47_API double HeldStart(double Start);
 SIGNAL47_API bool IsHeld(int32 Night,double Start);
 // Pure: a held team still to come (not looked at, not gone, before its start): its place is reserved meanwhile.
 SIGNAL47_API bool HeldPending(int32 Night,double Start,double Now,bool bLooked,bool bGone);
 // Pure: what the pickers skip for it (the place while pending, else nothing).
 SIGNAL47_API TArray<FString> HeldSkip(const FString& PendingPlace);
 // The session's: the place a held team is due at, as a skip list (empty with the switch off or none pending).
 SIGNAL47_API TArray<FString> HeldTonight(const FS47FreeformSession& F);
 // Pure: the words shown for it (the toast when it is held, the pole's use label, the night log's head, the marks).
 SIGNAL47_API FString HeldToast(const FString& Title);
 SIGNAL47_API FString PoleLabel();
 SIGNAL47_API FString NightLogHead();
 SIGNAL47_API TArray<FString> MarkTexts();
 // The session: the deputy's night log (records it once a day, puts a place called in on the map) and the pole's recorder (once a day).
 SIGNAL47_API TArray<FString> ReadNightLog(FS47FreeformSession& F);
 SIGNAL47_API FString ReadPole(FS47FreeformSession& F);
 SIGNAL47_API bool PoleReadToday(const FS47FreeformSession& F);
 // The survey sheet's marks for tokens not yet used: an FS47EventPlaces id and the pencilled words.
 struct FMark{FString Key,Place,Text;};
 SIGNAL47_API TArray<FMark> Marks(const FS47FreeformSession& F);
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
