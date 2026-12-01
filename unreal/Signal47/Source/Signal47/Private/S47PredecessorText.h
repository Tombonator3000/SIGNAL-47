#pragma once
#include "CoreMinimal.h"

// Everything Freeform says about the operator before you, and about Ward's review, kept here so it can be read through in one go.
// The line it keeps to (Tom, 7 November): only the outside. That Reyes had the nights, was gone from 14 April, that Mara Ortiz is gone
// too, that the originals are gone, and that something does not add up. FS47Predecessor::SelfTest refuses words from the far side.
namespace S47PredecessorText
{
 struct FDocDef{const TCHAR* Id;const TCHAR* Title;const TCHAR* Kind;const TCHAR* Stamp;const TCHAR* Page;const TCHAR* Summary;const TCHAR* Next;};
 // A SARO survey marker Reyes left beside a place. Offset in metres from the place's own centre, x east, z south.
 struct FTagDef{const TCHAR* Place;const TCHAR* Doc;double OffX,OffZ;};
 // Filed among the sheets of a case: it comes to light when that case opens.
 struct FCaseNote{const TCHAR* CaseTitle;const TCHAR* Doc;};
 struct FSay{const TCHAR* Who;const TCHAR* Line;};
 struct FTopic{const TCHAR* Id;const TCHAR* Label;const TCHAR* Needs;const TCHAR* Hears;const TCHAR* Note;TArray<FSay> Says;};
 struct FPerson{const TCHAR* Id;const TCHAR* Title;TArray<FSay> First;TArray<FTopic> Topics;};
 const TArray<FDocDef>& Docs();
 const FDocDef* Doc(const FString& Id);
 const TArray<FTagDef>& Tags();
 const TArray<FCaseNote>& CaseNotes();
 // T16-17 (→ M3/M7, "the Reyes trail ends in a letter"): Reyes's own pocket notebook, the pages left at places Reyes kept going back
 // to, one leading to the next through the month (S47PredecessorBook.cpp). Doc: its paper in Docs(). Where: the place (FS47Places) whose
 // panel has it, "binder" (April's binder in the records room) or "post" (by post, through Ward's office). After: the paper that has
 // to be read first (null: none). FromDay: the first day of the game it can be found, counted from the day the trail opens. Find:
 // what the place shows while it is there; Take: the button. The trail ends with the deputy (his talk "book"), never with what happened.
 struct FBookStep{const TCHAR* Doc;const TCHAR* Where;const TCHAR* After;int32 FromDay;const TCHAR* Find;const TCHAR* Take;};
 const TArray<FBookStep>& Book();
 const FBookStep* BookStep(const FString& Doc);
 const TArray<FPerson>& People();
 // What Dale says over the walkie, unasked. Each once, at most one a day. Needs as for a topic; empty: from the day given.
 struct FBark{const TCHAR* Id;const TCHAR* Needs;int32 FromDay;const TCHAR* Line;};
 const TArray<FBark>& Barks();
 // WALKIE-USE-20261108: what Dale says on the walkie when the player calls him, his hail when he calls the player, and how he passes
 // on what the county rang through to his bench (CB-WALKIE-20261108). Short and angry, his own words: fiction, nobody's quotes.
 struct FWalkieLine{const TCHAR* Id;const TCHAR* Line;};
 const TArray<FWalkieLine>& WalkieLines();
 // The line with that id; empty if there is none.
 FString WalkieLine(const TCHAR* Id);
 // DALEHINT-20261117 (Tom: «la Dale komme med noe lurt / et hint» when the player calls him from the place he sent them to): his word
 // at the place, by what he asked (Kind: FS47Predecessor::FDaleAsk) and, where it matters, the place's id or region ("farm",
 // "caliche"). Where to look, what to listen for, what the gear does there: never what it is, never a mission's way through.
 struct FAskLine{const TCHAR* Kind;const TCHAR* Place;const TCHAR* Line;};
 const TArray<FAskLine>& AskLines();
 // One of the lines for this ask (those for its place or region first, else its kind's), Pick choosing among them. Empty: none.
 FString AskLine(const FString& Kind,const FString& Place,const FString& Region,int32 Pick);
 const FPerson* Person(const FString& Id);
 FString Letter(bool bOlderGame,const FString& Dated,const FString& Assess);
 // LOOP-R3A-20261116: how she assesses the station, the sheet in Monday's post after the new game's short first letter
 FString RulesSheet(const FString& Dated,const FString& Assess);
 // WARD-LETTER-20261124: the two as they read before s47.ward.LetterV2 (what 0 gives)
 FString LetterV1(bool bOlderGame,const FString& Dated,const FString& Assess);
 FString RulesSheetV1(const FString& Dated,const FString& Assess);
 // Ward's Monday sheet. Her remark follows what the assessment will go by (FS47Predecessor::Points), not the count of cards, and it
 // names the hours in the log nobody can account for.
 // Land: kinds of record kept from the land at night (FS47FreeformSession::NightRecordKinds), which count too.
 // M7: bWouldStay: the assessment today would keep the station (FS47Predecessor::Decide), the only time she praises the week.
 // Levers: her word on each other thing she reads (Levers below). Reprieved: the times taken at "Not yet" (FS47Predecessor's
 // TakenAtReprieve). From three stretches of lost time she says what she has already done about it only once "Not yet" answered
 // that count; noticed and not yet acted on, only that she meant it.
 // CHAIN-2-20261109: FieldCases, of those carried through, the ones with something brought in from out on the land
 // (FS47Predecessor::FTally::Field), a line of its own every week; under 0 (older callers, tests): as many as Concluded.
 FString WeekNote(int32 Week,int32 Filed,int32 Concluded,int32 Dishes,int32 Clean,int32 Arrears,int32 DaysLeft,const FString& Assess,int32 Points,int32 PointsNeeded,int32 Taken,int32 Land=0,bool bWouldStay=false,const FString& Levers=FString(),int32 Reprieved=0,int32 FieldCases=-1);
 // From this much carried on the sheet she names its limit (FS47FreeformSession::ArrearsCap) in her own words.
 constexpr int32 CarriedWarn=40;
 // One sentence of hers per thing the assessment reads besides the numbers on the sheet, no figures but money: the night sheets,
 // the tapes, the weekly reports, the photographs, a filing with nothing behind it, and the limit of the carried line.
 FString Levers(bool bLogsCount,bool bTapesCount,int32 TrustPoints,bool bPhotosCount,int32 Guessed,int32 Arrears,int32 Cap);
 // EVIDENCE-DOSSIER-20261113: her one line on the operator's files of the unknown, from the first that reaches MARKS (Files: how many
 // have; 0: nothing said). What she reads is that they are kept apart, never what any of them is. It follows Levers (a leading space).
 FString Apart(int32 Files,bool bTied=false); // FELT-WEEK1-REST (6): bTied, one find ties two of them
 // EVIDENCE-DOSSIER slice 3: her line on the files filed, each to itself (Kinds: FS47Dossier::KindsFiled), when they count for a point
 // (two and more); empty below. That the archive work counts, never what any of it is. A leading space.
 FString Archived(int32 Kinds);
 // The Monday sheet after KEPT OPEN: shorter, and nothing to win.
 FString KeptNote(int32 Week,int32 Filed,int32 Dishes,int32 Arrears,const FString& FiscalEnd,int32 Taken,const FString& Levers);
 // What the Stays letter says of what was found (M7): wagon 23, the deputy's file, the routed pay, Ortiz's thermos sent on. Only the
 // outside; empty if none.
 // bBook: Reyes's notebook given to the deputy (T16-17).
 FString Followed(bool bWagon,bool bDeputy,bool bPayReturned,bool bThermos=false,bool bBook=false);
 // STORY-REST-20261201 (STORY_ANALYSE T3, s47.story.Rest1201): Dr. Ward on what was found of Reyes (wagon 23, the notebook with the
 // deputy) and that it counts toward the month; bClosed, in a closing letter: it counted, and was not enough by itself. A leading
 // space (it follows Levers); empty if neither. BeforeSign puts a sentence in a letter before its "\n\nWard" (as it is, if none).
 FString ReyesCounted(bool bWagon,bool bBook,bool bClosed);
 FString BeforeSign(const FString& Letter,const FString& Sentence);
 FString Stays(const FString& Dated,int32 Filed,int32 Concluded,int32 Dishes,int32 Arrears,bool bKnowsMuch,const FString& FoundOut=FString());
 // Day 25 (LOOP-R11A-20261117; was 22): the county's inspector writes ahead of the assessment, about the one thing he will look at first.
 // Weakest: 0 cases, 1 the array, 2 the work, 3 the carried line, 4 readable records, 5 nothing he can find.
 FString Inspector(const FString& Dated,const FString& Assess,int32 Weakest);
 FString KnowsEnough(const FString& Dated,int32 Filed,int32 Concluded,int32 Dishes,int32 Arrears,const FString& CloseOn);
 FString WhatYouKnow();
 FString ClosedOriginals(const FString& Dated,int32 Filed,int32 Concluded,int32 Dishes,int32 Arrears,int32 Originals,int32 Photos,const FString& CloseOn);
 FString ClosedNothing(const FString& Dated,int32 Filed,int32 Concluded,int32 Dishes,int32 Arrears,const FString& CloseOn);
 // After the second stretch of lost time: one more, and somebody else has the nights. LOOP-GONE-LEGIBLE-20261113 (→ M7): and after the
 // first (Taken 1, the letter "ward-hours"): once, and what three times would do. HoursSaid: the same in one line of hers, for the phone
 // and the notebook's DR. WARD box (Taken 1 or 2; empty otherwise, so nothing is said after the third).
 FString TakenWarning(const FString& Dated,int32 Taken);
 FString HoursSaid(int32 Taken);
 // The morning the closing order takes effect.
 FString ClosedNow(const FString& Dated);
 FString NextOperator(const FString& Dated,const FString& YourLast,int32 Originals,int32 Photos,int32 Filed);
}
