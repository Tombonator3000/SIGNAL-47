#pragma once
#include "CoreMinimal.h"

class US47Main;
class FS47FreeformSession;

// FELT-0212 (Tom, 2 December: «mye skjer, men merkes ikke»), slice D: results change the world. See ~/scratch-bm/felt-20261202/six-map.md
// (D) and audit.md (8, 12).
//
// When a field source's night closes (the morning after, FS47FreeformSession::NightOf past its night), it is classified once:
//   Documented  two or more of the questions answered there (S47FieldQuestions: WHAT, WHERE, WHEN, TOUCHED)
//   Thin        one question, or only looked at
//   Explained   an ordinary thing found and accounted for (S47Ordinary: a radiosonde, a spent flare, a stock trailer)
//   Missed      nobody went, though the station knew of it (a bearing, a call, a place heard of)
//   Taken       the player lost hours that night, having gone out to it
// and the night's best one carries exactly ONE consequence, delivered the next time the player comes back to SARO or into Caliche
// (having been away since it was decided):
//   Earl     (Documented) queued for Earl on 1420 (FS47RadioTips::Confirm, his recorded rx_sheriff line); SARO's phone says he will
//            read it; heard in the truck, or his note at the lobby, or (still waiting three hours on) his note at SARO
//   Witness  (Thin, Taken) the statement given about that place is revised (FS47Witness::FRec::Revised) and a townsperson tells it on
//            the next talk (FS47Townsfolk::Gossip); arriving in town they wave the player over; a second arrival, or a day and a half at
//            SARO, has it said anyway
//   Access   (Explained) the owner of the ordinary thing leaves word: his back gate is open; a new place pencilled on the map (Hear)
//   Rake     (Missed) the marks at the place are raked over: tine marks on the ground there for KeepNights, seen for a thought and a
//            record; the notebook says so on the return
// Every consequence writes a notebook record that says what caused it ("Because you documented ..."), a toast or a talk line when it
// lands, and a sound (paper, the phone, the telex). Saved on the source (FS47FieldSources::FSource Out, Cq, CqState, CqAt: "out").
// The week cases' ways out A to E (FS47WeekCase::CloseCase, all four cases) go through the same dispatcher (CaseOutcome):
//   A town talk (nobody from the station came)   B Earl on 1420 (the array logged it)   C access (the deputy's gate)
//   D town talk (somebody saw you walk home)     E town talk (your truck stood empty, lights on)
//
// Audit item 12 (s47.field.StandingTells): town trust (FS47FreeformSession::TownTrust) and Dr. Ward's points (StandingCounted / 5) rising
// are felt: trust, a townsperson's lifted hand on the next arrival in Caliche and a line in their talk; Ward, a short telex chatter and a
// stamp at SARO ("acknowledged, stamped and filed"). No numbers.
//
//   s47.field.Outcomes        1 the above; 0 nothing classified, nothing queued, the week cases as before. Read live.
//   s47.field.StandingTells   1 trust and Ward felt; 0 silent as before. Read live.
//   s47.field.AwayOnRoad      (FELT-GAPS-20261205) 1 on the road leg's land (walked as the diner's area) the player is home only within
//                             DinerHomeM of the diner or near the town's places, so a place out on the road leg is away; 0 the whole
//                             area is home, as before. Read live.
namespace S47FieldOutcome
{
 enum class EOut : uint8 { None, Documented, Thin, Explained, Missed, Taken };
 enum class ECq : uint8 { None, Earl, Witness, Access, Rake };
 // CqState
 inline constexpr int32 StateNone=0,StateWaiting=1,StateLanded=2,StateWithEarl=3;
 inline constexpr int32 KeepNights=6;       // the rake lies this many nights after its night
 inline constexpr int32 OldNights=2;        // a source closed more than this many nights ago (an older save) is classified quietly
 inline constexpr double EarlNoteAfter=3*3600.,WitnessAfter=36*3600.;
 inline constexpr double RakeDrawM=160.,RakeSeenM=16.,RakeSeenSecs=1.2,TownM=120.;
 inline constexpr double DinerHomeM=300.; // FELT-GAPS-20261205 (s47.field.AwayOnRoad): the road leg's land counts as home only this near the diner
 inline constexpr const TCHAR* EarlPrefix=TEXT("fo:");

 SIGNAL47_API bool On();
 SIGNAL47_API bool TellsOn();
 struct SIGNAL47_API FTestHold{bool bPrev=true;explicit FTestHold(bool bOn);~FTestHold();};

 // ---- pure ----
 struct FFacts{int32 Questions=0;bool bLooked=false,bKnown=false,bExplained=false,bTaken=false,bOrdinary=false,bSkip=false;};
 SIGNAL47_API EOut Classify(const FFacts& F);
 SIGNAL47_API ECq ConsequenceOf(EOut O,bool bKnown);
 SIGNAL47_API int32 Priority(EOut O); // the night's one consequence goes to the highest
 SIGNAL47_API ECq CaseConsequence(int32 Outcome); // 1 A .. 5 E
 SIGNAL47_API const TCHAR* OutName(EOut O);
 SIGNAL47_API EOut OutOf(const FString& Name);
 SIGNAL47_API const TCHAR* CqName(ECq C);
 SIGNAL47_API ECq CqOf(const FString& Name);
 // Whether a waiting consequence lands now: home (SARO or Caliche) and away at some point after it was decided (LastAway, the clock).
 SIGNAL47_API bool Due(double DecidedAt,double LastAway,bool bHome);
 // The words. Place: the place's title. Salt picks among a few.
 SIGNAL47_API FString Because(ECq C,EOut O,const FString& Place,const FString& Extra=FString());
 SIGNAL47_API FString CaseBecause(int32 Outcome,const FString& Place);
 SIGNAL47_API FString Revision(EOut O,const FString& Place,uint32 Salt);
 SIGNAL47_API FString RelayLine(const FString& Who,const FString& Place,const FString& Revised); // a townsperson passing on a witness
 SIGNAL47_API FString FirstHandLine(EOut O,const FString& Place,uint32 Salt);           // a townsperson who saw it themselves
 SIGNAL47_API FString CaseTownLine(int32 Outcome,const FString& Place);
 SIGNAL47_API FString NudgeToast(const FString& Called,const FString& Place);
 SIGNAL47_API FString EarlPhoneToast(bool bInTown);
 SIGNAL47_API FString EarlToast(const FString& Place);
 SIGNAL47_API FString EarlNoteText(const FString& Place,bool bAtSaro);
 SIGNAL47_API FString AccessToast(const FString& NewPlace,bool bFromCase,bool bInTown);
 SIGNAL47_API FString RakeToast(const FString& Place);
 SIGNAL47_API FString RakeThought();
 SIGNAL47_API FString RakeRecord(const FString& Place);
 SIGNAL47_API FString TrustToast(const FString& Called);
 SIGNAL47_API FString TrustLine(int32 Turn);
 SIGNAL47_API FString WardToast();
 SIGNAL47_API TArray<FString> Words(); // every word above (the lint)

 // ---- the session ----
 // Every frame from FS47RadioTips::Step (Freeform's own rules, not held).
 SIGNAL47_API void Step(US47Main* M,double Dt);
 // FS47WeekCase::CloseCase: a week case's way out (Key "shed", "post", "church", "field"; Outcome 1 A .. 5 E; Place in words).
 SIGNAL47_API void CaseOutcome(US47Main* M,const TCHAR* Key,int32 Night,int32 Outcome,const FString& Place);
 // The same on a session (no world): false with the switch off or one already. CloseNights: what Step does when nights close (the
 // sources of nights before the clock's classified), how many were; 0 with the switch off.
 SIGNAL47_API bool AddCase(FS47FreeformSession& F,const TCHAR* Key,int32 Night,int32 Outcome,const FString& Place);
 SIGNAL47_API int32 CloseNights(FS47FreeformSession& F);
 // 1420: the confirm queue's ids for these ("fo:<source or case id>").
 inline bool IsEarlId(const FString& Id){return Id.StartsWith(EarlPrefix);}
 // Earl said it (bHeard: on the air in the truck; else his note at the lobby, which EarlNote words).
 SIGNAL47_API void EarlSaid(US47Main* M,const FString& Id,bool bHeard);
 SIGNAL47_API FString EarlNote(US47Main* M,const FString& Id);
 // FS47Townsfolk's talk: what Who may tell now (key "fo:...", text without the speaker), and that one was told.
 struct FTownLine{FString Key,Text;};
 SIGNAL47_API TArray<FTownLine> TownLinesFor(const US47Main* M,const FString& Who);
 SIGNAL47_API void TownSaid(US47Main* M,const FString& Key,const FString& Who);
 // For the log and the F10 menu.
 SIGNAL47_API FString StateText(const US47Main* M);
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
